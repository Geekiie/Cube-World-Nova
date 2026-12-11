#pragma once
// Hosting without router setup. A home router that speaks UPnP (most do, out of the box) opens a port
// for a program on the home network that asks it to: this finds the router (SSDP), reads its
// description, asks for the outside address and for "outside TCP port P -> this PC, port P"
// (WANIPConnection AddPortMapping), and takes the mapping away again when hosting stops.
// A router that does not answer UPnP is asked the same by NAT-PMP (RFC 6886: Apple's routers and
// others), a few bytes over UDP to the default gateway.
//
// Only the home network is spoken to: the router's description and control addresses must be
// private IPv4 literals. NOVA_NO_PORT_MAPPING=1 skips all of it (a host who forwards a port by hand),
// as does a loopback-only server; NOVA_IGD_LOCATION names a description URL directly instead of
// searching (the tests' pretend router on this PC).
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace cube::port_mapping {
struct Mapping {
    bool open = false;             // the router forwards externalPort to this PC
    std::uint32_t externalIp = 0;  // the router's outside address, host byte order; 0 when unknown
    std::uint16_t externalPort = 0;
    std::uint16_t internalPort = 0;
    std::uint32_t lanIp = 0;       // this PC's address on the router's network, host byte order
    unsigned lease = 0;            // seconds the router keeps the mapping without a renewal; 0: until removed
    std::string control;           // UPnP: the router's control URL and service type, for renewing and removing
    std::string service;
    std::uint32_t gateway = 0;     // NAT-PMP: the router's address (and port) when that is how the mapping was made
    std::uint16_t gatewayPort = 0;
    std::string note;              // why there is no mapping, in plain words
};

// 10/8, 172.16/12, 192.168/16 and link-local: where a home router lives.
inline bool homeAddress(std::uint32_t ip)
{
    return (ip >> 24) == 10 || (ip >> 20) == 0xac1 || (ip >> 16) == 0xc0a8 || (ip >> 16) == 0xa9fe;
}
// An address a friend elsewhere can reach: not private, not carrier NAT (100.64/10), not special.
inline bool publicAddress(std::uint32_t ip)
{
    const unsigned top = ip >> 24;
    return ip && !homeAddress(ip) && top != 0 && top != 127 && top < 224 && (ip >> 22) != (0x64400000u >> 22);
}
inline std::string dotted(std::uint32_t ip)
{
    return std::to_string(ip >> 24) + "." + std::to_string((ip >> 16) & 255u) + "." + std::to_string((ip >> 8) & 255u) + "." +
           std::to_string(ip & 255u);
}

namespace detail {
struct Url {
    std::uint32_t ip = 0;
    std::uint16_t port = 80;
    std::string path = "/";
    std::string authority() const { return dotted(ip) + ":" + std::to_string(port); }
};
inline bool allowed(std::uint32_t ip)
{
    // Loopback only for the named test location.
    return homeAddress(ip) || ((ip >> 24) == 127 && std::getenv("NOVA_IGD_LOCATION"));
}
inline bool parseUrl(const std::string &text, Url &out)
{
    if (text.size() < 8 || _strnicmp(text.c_str(), "http://", 7) != 0)
        return false;
    const auto slash = text.find('/', 7);
    std::string host = text.substr(7, slash == std::string::npos ? std::string::npos : slash - 7);
    Url url;
    const auto colon = host.find(':');
    if (colon != std::string::npos) {
        const int port = std::atoi(host.c_str() + colon + 1);
        if (port <= 0 || port > 65535)
            return false;
        url.port = std::uint16_t(port);
        host.resize(colon);
    }
    in_addr address{};
    if (inet_pton(AF_INET, host.c_str(), &address) != 1)
        return false;
    url.ip = ntohl(address.s_addr);
    if (!allowed(url.ip))
        return false;
    if (slash != std::string::npos)
        url.path = text.substr(slash);
    out = url;
    return true;
}
inline std::string lower(std::string text)
{
    for (char &ch : text)
        if (ch >= 'A' && ch <= 'Z')
            ch = char(ch - 'A' + 'a');
    return text;
}
// The text of the first <name>...</name>, or empty.
inline std::string tag(const std::string &xml, const std::string &name, size_t from = 0)
{
    const auto start = xml.find("<" + name + ">", from);
    if (start == std::string::npos)
        return {};
    const auto begin = start + name.size() + 2;
    const auto end = xml.find("</" + name + ">", begin);
    if (end == std::string::npos)
        return {};
    auto first = begin, last = end;
    while (first < last && (xml[first] == ' ' || xml[first] == '\r' || xml[first] == '\n' || xml[first] == '\t'))
        ++first;
    while (last > first && (xml[last - 1] == ' ' || xml[last - 1] == '\r' || xml[last - 1] == '\n' || xml[last - 1] == '\t'))
        --last;
    return xml.substr(first, last - first);
}
inline SOCKET dial(const Url &url, std::uint32_t *localIp)
{
    const SOCKET peer = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (peer == INVALID_SOCKET)
        return peer;
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(url.port);
    to.sin_addr.s_addr = htonl(url.ip);
    u_long async = 1;
    bool ok = ioctlsocket(peer, FIONBIO, &async) == 0;
    if (ok && ::connect(peer, reinterpret_cast<sockaddr *>(&to), sizeof(to)) == SOCKET_ERROR) {
        ok = false;
        if (WSAGetLastError() == WSAEWOULDBLOCK) {
            timeval time{3, 0};
            fd_set write, error;
            FD_ZERO(&write);
            FD_ZERO(&error);
            FD_SET(peer, &write);
            FD_SET(peer, &error);
            ok = select(0, nullptr, &write, &error, &time) > 0 && FD_ISSET(peer, &write);
        }
    }
    async = 0;
    if (!ok || ioctlsocket(peer, FIONBIO, &async) != 0) {
        closesocket(peer);
        return INVALID_SOCKET;
    }
    DWORD wait = 4000;
    setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<char *>(&wait), sizeof(wait));
    setsockopt(peer, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<char *>(&wait), sizeof(wait));
    if (localIp) {
        sockaddr_in mine{};
        int length = sizeof(mine);
        if (getsockname(peer, reinterpret_cast<sockaddr *>(&mine), &length) == 0)
            *localIp = ntohl(mine.sin_addr.s_addr);
    }
    return peer;
}
// One HTTP/1.1 exchange. status is 0 when the router did not answer with HTTP.
inline bool exchange(const Url &url, const std::string &request, int &status, std::string &body, std::uint32_t *localIp = nullptr)
{
    enum { Most = 256 * 1024 };
    status = 0;
    body.clear();
    const SOCKET peer = dial(url, localIp);
    if (peer == INVALID_SOCKET)
        return false;
    size_t sent = 0;
    while (sent < request.size()) {
        const int n = send(peer, request.data() + sent, int(request.size() - sent), 0);
        if (n <= 0) {
            closesocket(peer);
            return false;
        }
        sent += size_t(n);
    }
    std::string reply;
    size_t headerEnd = std::string::npos, wanted = std::string::npos;
    bool chunked = false;
    char buffer[4096];
    while (reply.size() < Most) {
        if (headerEnd != std::string::npos && wanted != std::string::npos && reply.size() - headerEnd >= wanted)
            break;
        if (headerEnd != std::string::npos && chunked && reply.find("\r\n0\r\n", headerEnd - 2) != std::string::npos)
            break;
        const int n = recv(peer, buffer, sizeof(buffer), 0);
        if (n <= 0)
            break;
        reply.append(buffer, size_t(n));
        if (headerEnd == std::string::npos) {
            const auto end = reply.find("\r\n\r\n");
            if (end == std::string::npos)
                continue;
            headerEnd = end + 4;
            const std::string head = lower(reply.substr(0, headerEnd));
            const auto length = head.find("\r\ncontent-length:");
            if (length != std::string::npos)
                wanted = size_t(std::strtoul(head.c_str() + length + 17, nullptr, 10));
            chunked = head.find("\r\ntransfer-encoding: chunked") != std::string::npos ||
                      head.find("\r\ntransfer-encoding:chunked") != std::string::npos;
        }
    }
    closesocket(peer);
    if (headerEnd == std::string::npos || reply.size() < 12 || reply.compare(0, 5, "HTTP/") != 0)
        return false;
    status = std::atoi(reply.c_str() + 9);
    std::string rest = reply.substr(headerEnd);
    if (chunked) {
        size_t at = 0;
        while (at < rest.size()) {
            const auto lineEnd = rest.find("\r\n", at);
            if (lineEnd == std::string::npos)
                break;
            const size_t size = size_t(std::strtoul(rest.c_str() + at, nullptr, 16));
            if (!size || lineEnd + 2 + size > rest.size())
                break;
            body.append(rest, lineEnd + 2, size);
            at = lineEnd + 2 + size + 2;
        }
    } else {
        body = std::move(rest);
    }
    return status != 0;
}
// The description URLs of the routers that answer a search from each of this PC's addresses.
inline std::vector<std::string> search()
{
    std::vector<std::string> found;
    if (const char *named = std::getenv("NOVA_IGD_LOCATION")) {
        found.push_back(named);
        return found;
    }
    static const char *const Targets[] = {"urn:schemas-upnp-org:device:InternetGatewayDevice:1",
                                          "urn:schemas-upnp-org:service:WANIPConnection:1",
                                          "urn:schemas-upnp-org:service:WANIPConnection:2",
                                          "urn:schemas-upnp-org:service:WANPPPConnection:1"};
    std::vector<SOCKET> sockets;
    char name[256] = {};
    addrinfo hints{}, *list = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    if (gethostname(name, sizeof(name) - 1) != 0 || getaddrinfo(name, nullptr, &hints, &list) != 0)
        list = nullptr;
    sockaddr_in group{};
    group.sin_family = AF_INET;
    group.sin_port = htons(1900);
    inet_pton(AF_INET, "239.255.255.250", &group.sin_addr);
    for (auto *entry = list; entry && sockets.size() < FD_SETSIZE; entry = entry->ai_next) {
        sockaddr_in from = *reinterpret_cast<sockaddr_in *>(entry->ai_addr);
        if (!homeAddress(ntohl(from.sin_addr.s_addr)))
            continue;
        from.sin_port = 0;
        const SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (s == INVALID_SOCKET)
            continue;
        DWORD hops = 2;
        if (bind(s, reinterpret_cast<sockaddr *>(&from), sizeof(from)) != 0 ||
            setsockopt(s, IPPROTO_IP, IP_MULTICAST_IF, reinterpret_cast<char *>(&from.sin_addr), sizeof(from.sin_addr)) != 0) {
            closesocket(s);
            continue;
        }
        setsockopt(s, IPPROTO_IP, IP_MULTICAST_TTL, reinterpret_cast<char *>(&hops), sizeof(hops));
        for (const char *target : Targets) {
            const std::string ask = std::string("M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 1\r\nST: ") +
                                    target + "\r\n\r\n";
            sendto(s, ask.data(), int(ask.size()), 0, reinterpret_cast<sockaddr *>(&group), sizeof(group));
        }
        sockets.push_back(s);
    }
    if (list)
        freeaddrinfo(list);
    // Windows lets the answers to a multicast question in for three seconds; the wait stays inside that.
    const ULONGLONG end = GetTickCount64() + 2400;
    ULONGLONG settle = 0;
    while (!sockets.empty()) {
        const ULONGLONG now = GetTickCount64();
        const ULONGLONG until = settle ? (std::min)(end, settle) : end;
        if (now >= until)
            break;
        fd_set read;
        FD_ZERO(&read);
        for (SOCKET s : sockets)
            FD_SET(s, &read);
        const ULONGLONG wait = until - now;
        timeval time{long(wait / 1000), long((wait % 1000) * 1000)};
        if (select(0, &read, nullptr, nullptr, &time) <= 0)
            break;
        for (SOCKET s : sockets) {
            if (!FD_ISSET(s, &read))
                continue;
            char buffer[2048];
            const int n = recv(s, buffer, sizeof(buffer) - 1, 0);
            if (n <= 0)
                continue;
            const std::string answer(buffer, size_t(n));
            const std::string low = lower(answer);
            const auto at = low.find("\r\nlocation:");
            if (at == std::string::npos)
                continue;
            auto first = at + 11;
            while (first < answer.size() && answer[first] == ' ')
                ++first;
            const auto last = answer.find("\r\n", first);
            const std::string location = answer.substr(first, last == std::string::npos ? std::string::npos : last - first);
            bool known = false;
            for (const auto &have : found)
                known = known || have == location;
            if (!known && found.size() < 8)
                found.push_back(location);
            if (!settle)
                settle = GetTickCount64() + 350; // the same router's other answers follow at once
        }
    }
    for (SOCKET s : sockets)
        closesocket(s);
    return found;
}
// The router's WAN connection service: its control URL and type.
inline bool wanService(const std::string &location, Url &control, std::string &type)
{
    Url where;
    if (!parseUrl(location, where))
        return false;
    int status = 0;
    std::string xml;
    const std::string get = "GET " + where.path + " HTTP/1.1\r\nHost: " + where.authority() + "\r\nConnection: close\r\n\r\n";
    if (!exchange(where, get, status, xml) || status != 200)
        return false;
    for (const char *wanted : {"WANIPConnection", "WANPPPConnection"}) {
        size_t at = 0;
        while ((at = xml.find("<service>", at)) != std::string::npos) {
            const auto end = xml.find("</service>", at);
            if (end == std::string::npos)
                break;
            const std::string block = xml.substr(at, end - at);
            at = end;
            const std::string serviceType = tag(block, "serviceType"), path = tag(block, "controlURL");
            if (serviceType.find(wanted) == std::string::npos || path.empty())
                continue;
            Url url = where;
            if (_strnicmp(path.c_str(), "http://", 7) == 0) {
                if (!parseUrl(path, url) || url.ip != where.ip)
                    continue;
            } else {
                url.path = path[0] == '/' ? path : "/" + path;
            }
            control = url;
            type = serviceType;
            return true;
        }
    }
    return false;
}
// One control action. Returns the HTTP status (200 on success; 500 carries a UPnP errorCode in body).
inline int action(const Url &control, const std::string &type, const char *name, const std::string &arguments, std::string &body,
                  std::uint32_t *localIp = nullptr)
{
    const std::string soap = std::string("<?xml version=\"1.0\"?>\r\n<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
                                         "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:") +
                             name + " xmlns:u=\"" + type + "\">" + arguments + "</u:" + name + "></s:Body></s:Envelope>\r\n";
    const std::string post = "POST " + control.path + " HTTP/1.1\r\nHost: " + control.authority() +
                             "\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"" + type + "#" + name +
                             "\"\r\nConnection: close\r\nContent-Length: " + std::to_string(soap.size()) + "\r\n\r\n" + soap;
    int status = 0;
    return exchange(control, post, status, body, localIp) ? status : 0;
}
inline std::string mappingArguments(const Mapping &m, std::uint16_t port, unsigned lease)
{
    return "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(port) +
           "</NewExternalPort><NewProtocol>TCP</NewProtocol><NewInternalPort>" + std::to_string(m.internalPort) +
           "</NewInternalPort><NewInternalClient>" + dotted(m.lanIp) +
           "</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>Cube World Nova</NewPortMappingDescription>"
           "<NewLeaseDuration>" + std::to_string(lease) + "</NewLeaseDuration>";
}
// NAT-PMP. One request and its answer; the router is asked three times, a little longer apart each time.
inline bool pmpExchange(std::uint32_t gateway, std::uint16_t port, const unsigned char *request, int size, unsigned char *answer,
                        int wanted)
{
    const SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET)
        return false;
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(port);
    to.sin_addr.s_addr = htonl(gateway);
    bool got = false;
    for (int attempt = 0; attempt < 3 && !got; ++attempt) {
        if (sendto(s, reinterpret_cast<const char *>(request), size, 0, reinterpret_cast<sockaddr *>(&to), sizeof(to)) != size)
            break;
        fd_set read;
        FD_ZERO(&read);
        FD_SET(s, &read);
        timeval time{0, 250000 << attempt};
        if (select(0, &read, nullptr, nullptr, &time) <= 0)
            continue;
        sockaddr_in from{};
        int length = sizeof(from);
        unsigned char buffer[64];
        const int n = recvfrom(s, reinterpret_cast<char *>(buffer), sizeof(buffer), 0, reinterpret_cast<sockaddr *>(&from), &length);
        // The answer comes from the gateway, repeats the operation with its top bit set, and reports success.
        if (n >= wanted && from.sin_addr.s_addr == to.sin_addr.s_addr && buffer[0] == 0 && buffer[1] == (request[1] | 0x80) &&
            buffer[2] == 0 && buffer[3] == 0) {
            std::memcpy(answer, buffer, size_t(wanted));
            got = true;
        }
    }
    closesocket(s);
    return got;
}
inline bool pmpMap(Mapping &m, std::uint16_t externalPort, unsigned lifetime)
{
    unsigned char request[12] = {0, 2, 0, 0, static_cast<unsigned char>(m.internalPort >> 8), static_cast<unsigned char>(m.internalPort),
                                 static_cast<unsigned char>(externalPort >> 8), static_cast<unsigned char>(externalPort),
                                 static_cast<unsigned char>(lifetime >> 24), static_cast<unsigned char>(lifetime >> 16),
                                 static_cast<unsigned char>(lifetime >> 8), static_cast<unsigned char>(lifetime)};
    unsigned char answer[16];
    if (!pmpExchange(m.gateway, m.gatewayPort, request, sizeof(request), answer, sizeof(answer)))
        return false;
    if (lifetime) {
        m.externalPort = std::uint16_t(answer[10] << 8 | answer[11]);
        m.lease = unsigned(answer[12]) << 24 | unsigned(answer[13]) << 16 | unsigned(answer[14]) << 8 | answer[15];
    }
    return !lifetime || (m.externalPort && m.lease);
}
// The default gateway and this PC's address toward it (NOVA_PMP_TEST=<port>: a pretend one on this PC).
inline bool pmpGateway(std::uint32_t &gateway, std::uint16_t &port, std::uint32_t &lan)
{
    if (const char *test = std::getenv("NOVA_PMP_TEST")) {
        gateway = lan = 0x7f000001u;
        port = std::uint16_t(std::atoi(test));
        return port != 0;
    }
    MIB_IPFORWARDROW route{};
    if (GetBestRoute(htonl(0x08080808u), 0, &route) != NO_ERROR || !route.dwForwardNextHop)
        return false;
    gateway = ntohl(route.dwForwardNextHop);
    port = 5351;
    if (!homeAddress(gateway))
        return false;
    const SOCKET probe = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (probe == INVALID_SOCKET)
        return false;
    sockaddr_in to{}, mine{};
    to.sin_family = AF_INET;
    to.sin_port = htons(port);
    to.sin_addr.s_addr = htonl(gateway);
    int length = sizeof(mine);
    lan = 0;
    if (::connect(probe, reinterpret_cast<sockaddr *>(&to), sizeof(to)) == 0 &&
        getsockname(probe, reinterpret_cast<sockaddr *>(&mine), &length) == 0)
        lan = ntohl(mine.sin_addr.s_addr);
    closesocket(probe);
    return lan != 0;
}
inline bool pmpOpen(Mapping &m)
{
    std::uint32_t gateway = 0, lan = 0;
    std::uint16_t port = 0;
    if (!pmpGateway(gateway, port, lan))
        return false;
    const unsigned char ask[2] = {0, 0};
    unsigned char answer[12];
    if (!pmpExchange(gateway, port, ask, sizeof(ask), answer, sizeof(answer)))
        return false;
    Mapping next = m;
    next.gateway = gateway;
    next.gatewayPort = port;
    next.lanIp = lan;
    next.externalIp = std::uint32_t(answer[8]) << 24 | std::uint32_t(answer[9]) << 16 | std::uint32_t(answer[10]) << 8 | answer[11];
    if (!pmpMap(next, next.internalPort, 7200))
        return false;
    next.open = true;
    next.control.clear();
    next.service.clear();
    next.note.clear();
    m = next;
    return true;
}
inline bool skipped()
{
    // A loopback-only server is unreachable from outside whatever the router does (a named test router still answers).
    const char *off = std::getenv("NOVA_NO_PORT_MAPPING"), *loopback = std::getenv("NOVA_LOOPBACK_ONLY");
    return (off && std::strcmp(off, "1") == 0) ||
           (loopback && std::strcmp(loopback, "1") == 0 && !std::getenv("NOVA_IGD_LOCATION"));
}
}

// Asks the home router to send outside TCP connections on a port to this PC's internalPort. The same
// port outside when it is free; another when a different device already holds it.
inline Mapping open(std::uint16_t internalPort)
{
    using namespace detail;
    Mapping m;
    m.internalPort = internalPort;
    if (skipped()) {
        m.note = "port mapping is switched off";
        return m;
    }
    const auto locations = search();
    if (locations.empty()) {
        if (!pmpOpen(m))
            m.note = "no router answered (UPnP may be switched off on it)";
        return m;
    }
    m.note = "the router has no port mapping service";
    for (const auto &location : locations) {
        Url control;
        std::string type, body;
        if (!wanService(location, control, type))
            continue;
        std::uint32_t lan = 0;
        if (action(control, type, "GetExternalIPAddress", "", body, &lan) == 200) {
            in_addr outside{};
            if (inet_pton(AF_INET, tag(body, "NewExternalIPAddress").c_str(), &outside) == 1)
                m.externalIp = ntohl(outside.s_addr);
        }
        if (!lan) {
            m.note = "the router did not answer";
            continue;
        }
        m.lanIp = lan;
        m.control = "http://" + control.authority() + control.path;
        m.service = type;
        std::uint16_t ports[4] = {internalPort, 0, 0, 0};
        unsigned seed = GetTickCount() ^ (lan * 2654435761u);
        for (int i = 1; i < 4; ++i) {
            seed = seed * 1664525u + 1013904223u;
            ports[i] = std::uint16_t(20000 + (seed >> 8) % 40000);
        }
        bool samePortOnly = false;
        for (int i = 0; i < 4 && !m.open && !(samePortOnly && i); ++i) {
            for (unsigned lease : {7200u, 0u}) {
                const int status = action(control, type, "AddPortMapping", mappingArguments(m, ports[i], lease), body);
                if (status == 200) {
                    m.open = true;
                    m.externalPort = ports[i];
                    m.lease = lease;
                    m.note.clear();
                    break;
                }
                const int code = std::atoi(tag(body, "errorCode").c_str());
                m.note = status ? "the router refused the port (UPnP error " + std::to_string(code) + ")" : "the router did not answer";
                if (code == 724)
                    samePortOnly = true;
                if (code == 718 || !status)
                    break; // another device holds this port: try the next one
                // Any other refusal of a leased mapping (725: only permanent ones): ask again without a lease.
            }
        }
        if (m.open)
            return m;
    }
    // UPnP answered but gave no port: the router may still grant one by NAT-PMP.
    const std::string why = m.note;
    Mapping other;
    other.internalPort = internalPort;
    if (pmpOpen(other))
        return other;
    m.note = why;
    return m;
}
inline bool renew(const Mapping &m)
{
    using namespace detail;
    if (m.open && m.gateway) {
        Mapping again = m;
        return pmpMap(again, m.externalPort, 7200);
    }
    Url control;
    std::string body;
    return m.open && parseUrl(m.control, control) &&
           action(control, m.service, "AddPortMapping", mappingArguments(m, m.externalPort, m.lease), body) == 200;
}
inline void close(Mapping &m)
{
    using namespace detail;
    Url control;
    std::string body;
    if (m.open && m.gateway)
        pmpMap(m, 0, 0); // a lifetime of zero takes the mapping away
    else if (m.open && parseUrl(m.control, control))
        action(control, m.service, "DeletePortMapping",
               "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(m.externalPort) +
                   "</NewExternalPort><NewProtocol>TCP</NewProtocol>",
               body);
    m.open = false;
}

// Holds a mapping for as long as a host is up: renews a leased one at half its time and removes it at stop.
class Keeper {
public:
    ~Keeper() { stop(); }
    const Mapping &start(std::uint16_t internalPort)
    {
        stop();
        m_mapping = open(internalPort);
        if (m_mapping.open && m_mapping.lease) {
            m_stopping = false;
            m_thread = std::thread([this] {
                std::unique_lock<std::mutex> lock(m_mutex);
                while (!m_wake.wait_for(lock, std::chrono::seconds(m_mapping.lease / 2), [this] { return m_stopping; }))
                    renew(m_mapping);
            });
        }
        return m_mapping;
    }
    void stop()
    {
        if (m_thread.joinable()) {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_stopping = true;
            }
            m_wake.notify_all();
            m_thread.join();
        }
        close(m_mapping);
    }
    const Mapping &mapping() const { return m_mapping; }

private:
    Mapping m_mapping;
    std::thread m_thread;
    std::mutex m_mutex;
    std::condition_variable m_wake;
    bool m_stopping = false;
};
}
