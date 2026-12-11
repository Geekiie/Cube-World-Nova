#pragma once
// "Host game": the game starts its own NovaServer beside it, has the home router open the port
// (PortMapping.h), and hands the player a join code (JoinCode.h) to send to friends. The server
// stops, and the port closes, when the host leaves the world or the game.
#include "cube/Clipboard.h"
#include "cube/JoinCode.h"
#include "cube/PortMapping.h"
#include "cube/Server.h"
#include <atomic>
#include <string>
#include <thread>
#include <vector>

namespace cube::hosting {
// What a host passes on: the code, and whether players outside the home network can use it.
struct Invitation {
    std::string code;
    bool internet = false;
    std::wstring note; // one line for the host when internet is false
};

// This PC's address on the network it reaches the internet by (no packet is sent).
inline std::uint32_t localAddress()
{
    const SOCKET probe = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (probe == INVALID_SOCKET)
        return 0;
    sockaddr_in to{}, mine{};
    to.sin_family = AF_INET;
    to.sin_port = htons(9);
    to.sin_addr.s_addr = htonl(0x08080808u);
    int length = sizeof(mine);
    std::uint32_t found = 0;
    if (::connect(probe, reinterpret_cast<sockaddr *>(&to), sizeof(to)) == 0 &&
        getsockname(probe, reinterpret_cast<sockaddr *>(&mine), &length) == 0)
        found = ntohl(mine.sin_addr.s_addr);
    closesocket(probe);
    return found;
}

inline Invitation invitation(const port_mapping::Mapping &m, std::uint16_t port)
{
    Invitation out;
    if (m.open && port_mapping::publicAddress(m.externalIp)) {
        out.code = join_code::make(m.externalIp, m.externalPort);
        out.internet = true;
        return out;
    }
    std::uint32_t lan = m.lanIp ? m.lanIp : localAddress();
    if (!lan)
        lan = 0x7f000001u;
    out.code = join_code::make(lan, port);
    out.note = m.open ? L"Your router sits behind another router, so only players on your own network can join."
                      : L"Your router did not open a port, so only players on your own network can join.";
    return out;
}

struct Session {
    HANDLE process = nullptr; // the server
    HANDLE job = nullptr;     // ends the server with the game, whatever happens to the game
    HANDLE input = nullptr;   // the server's console input: "q" stops it
    port_mapping::Keeper router;
    Invitation invitation;
    std::thread closing;
    int seed = 0;                    // the world the server was started for (patch 724)
    std::string world;
    bool live = false;               // a server was started and not yet told to stop
    bool up = false;                 // ...and it is listening, with an invitation
    std::atomic<bool> cancel{false}; // the game is closing: a start in flight gives up
    std::atomic<bool> ended{true};   // no server of this game is still writing its world (patch 724)
};
inline Session &session()
{
    static Session s;
    return s;
}
inline bool up() { return session().up; }

namespace detail {
inline void end(HANDLE process, HANDLE job, HANDLE input)
{
    if (input) {
        DWORD written = 0;
        WriteFile(input, "q\n", 2, &written, nullptr);
        CloseHandle(input);
    }
    if (process) {
        if (WaitForSingleObject(process, 12000) != WAIT_OBJECT_0)
            TerminateProcess(process, 0);
        WaitForSingleObject(process, 3000);
        CloseHandle(process);
    }
    if (job)
        CloseHandle(job);
}
inline std::wstring folder()
{
    wchar_t path[MAX_PATH * 2] = {};
    const DWORD length = GetModuleFileNameW(nullptr, path, DWORD(sizeof(path) / sizeof(path[0]) - 1));
    std::wstring text(path, length);
    const auto slash = text.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring(L".") : text.substr(0, slash);
}
}

// Stops the server and closes the router's port. wait: return only when both are done (the game's
// exit); otherwise a thread finishes it, and the next start waits for that thread.
inline void stop(bool wait)
{
    auto &s = session();
    s.up = false;
    if (s.live) {
        s.live = false;
        if (s.closing.joinable())
            s.closing.join();
        const HANDLE process = s.process, job = s.job, input = s.input;
        s.process = s.job = s.input = nullptr;
        s.ended = false;
        s.closing = std::thread([&s, process, job, input] {
            detail::end(process, job, input);
            s.ended = true;
            s.router.stop();
        });
    }
    if (wait && s.closing.joinable())
        s.closing.join();
}

// Patch 724: the hosted world is the host's own save now, so the game opens it again (to play on
// alone after leaving, or from the world list) only when the server that held it has gone. The router
// is not waited for.
inline void awaitServerEnd(int milliseconds)
{
    auto &s = session();
    for (int waited = 0; !s.ended && waited < milliseconds; waited += 10)
        Sleep(10);
}

// Starts the server and asks the router for the port. Runs on a worker (it waits for the server's
// world to load). False with a line for the player when no server could be started.
// Patch 724 (the player: "make the host game button a toggle, and then I can click the world I want"): the
// server opens the world the host picked from their own list, by its seed and name, so it is the same
// save (Save/world_<name>.db) the host plays alone. difficulty: a world made this minute, not yet
// saved, takes it (WorldDifficulty.h); -1 for a world that has its own.
inline bool start(std::wstring &error, int seed, const std::string &world, int difficulty)
{
    auto &s = session();
    if (s.closing.joinable())
        s.closing.join();
    if (s.live && s.up && s.seed == seed && s.world == world && WaitForSingleObject(s.process, 0) == WAIT_TIMEOUT)
        return true;
    stop(true);
    s.seed = seed;
    s.world = world;

    const std::wstring folder = detail::folder(), program = folder + L"\\NovaServer.exe";
    if (GetFileAttributesW(program.c_str()) == INVALID_FILE_ATTRIBUTES) {
        error = L"NovaServer.exe is missing from the game's folder.";
        return false;
    }
    const std::wstring eventName = L"NovaHostReady-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount());
    const HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, eventName.c_str());

    SECURITY_ATTRIBUTES inherit{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE inputRead = nullptr, inputWrite = nullptr;
    if (!ready || !CreatePipe(&inputRead, &inputWrite, &inherit, 0)) {
        if (ready)
            CloseHandle(ready);
        error = L"The server could not be started.";
        return false;
    }
    SetHandleInformation(inputWrite, HANDLE_FLAG_INHERIT, 0);
    CreateDirectoryW((folder + L"\\nova").c_str(), nullptr);
    CreateDirectoryW((folder + L"\\nova\\logs").c_str(), nullptr);
    HANDLE log = CreateFileW((folder + L"\\nova\\logs\\host.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit,
                             CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (log == INVALID_HANDLE_VALUE)
        log = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit, OPEN_EXISTING, 0, nullptr);

    // The game's own environment, plus the two lines that tell the server who started it.
    std::vector<wchar_t> environment;
    if (wchar_t *block = GetEnvironmentStringsW()) {
        const wchar_t *end = block;
        while (*end)
            end += wcslen(end) + 1;
        environment.assign(static_cast<const wchar_t *>(block), end);
        FreeEnvironmentStringsW(block);
    }
    // The name goes as the hexadecimal of its bytes: it is the player's own text, in the game's code page.
    std::wstring worldHex;
    for (const unsigned char c : world) {
        static const wchar_t digits[] = L"0123456789abcdef";
        worldHex.push_back(digits[c >> 4]);
        worldHex.push_back(digits[c & 15]);
    }
    for (const std::wstring &line : {std::wstring(L"NOVA_HOST_MANAGED=1"), L"NOVA_HOST_READY_EVENT=" + eventName,
                                     L"NOVA_HOST_SEED=" + std::to_wstring(seed), L"NOVA_HOST_WORLD_HEX=" + worldHex,
                                     L"NOVA_HOST_DIFFICULTY=" + std::to_wstring(difficulty)}) {
        environment.insert(environment.end(), line.begin(), line.end());
        environment.push_back(0);
    }
    environment.push_back(0);

    // The server inherits its three standard handles and nothing else of the game's.
    HANDLE handles[2] = {inputRead, log};
    SIZE_T attributeBytes = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attributeBytes);
    std::vector<char> attributeStore(attributeBytes);
    auto *attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributeStore.data());
    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = inputRead;
    startup.StartupInfo.hStdOutput = log != INVALID_HANDLE_VALUE ? log : nullptr;
    startup.StartupInfo.hStdError = startup.StartupInfo.hStdOutput;
    PROCESS_INFORMATION started{};
    bool launched = false;
    if (InitializeProcThreadAttributeList(attributes, 1, 0, &attributeBytes)) {
        if (UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, handles,
                                      (log != INVALID_HANDLE_VALUE ? 2 : 1) * sizeof(HANDLE), nullptr, nullptr)) {
            startup.lpAttributeList = attributes;
            std::wstring command = L"\"" + program + L"\"";
            launched = CreateProcessW(program.c_str(), &command[0], nullptr, nullptr, TRUE,
                                      CREATE_NO_WINDOW | CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT | EXTENDED_STARTUPINFO_PRESENT,
                                      environment.data(), folder.c_str(), &startup.StartupInfo, &started) != 0;
        }
        DeleteProcThreadAttributeList(attributes);
    }
    CloseHandle(inputRead);
    if (log != INVALID_HANDLE_VALUE)
        CloseHandle(log);
    if (!launched) {
        CloseHandle(inputWrite);
        CloseHandle(ready);
        error = L"The server could not be started.";
        return false;
    }
    s.job = CreateJobObjectW(nullptr, nullptr);
    if (s.job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(s.job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
        AssignProcessToJobObject(s.job, started.hProcess);
    }
    ResumeThread(started.hThread);
    CloseHandle(started.hThread);
    s.process = started.hProcess;
    s.input = inputWrite;
    s.live = true;

    // The server loads its world before it listens: wait for its signal, or for it to give up.
    const HANDLE either[2] = {ready, s.process};
    DWORD outcome = WAIT_TIMEOUT;
    for (const ULONGLONG end = GetTickCount64() + 240000; outcome == WAIT_TIMEOUT && GetTickCount64() < end && !s.cancel;)
        outcome = WaitForMultipleObjects(2, either, FALSE, 250);
    CloseHandle(ready);
    if (outcome != WAIT_OBJECT_0 || s.cancel) {
        DWORD exitCode = 0;
        const bool ended = outcome == WAIT_OBJECT_0 + 1 && GetExitCodeProcess(s.process, &exitCode);
        error = ended && exitCode == 4 ? L"Another server is already running on this PC. Close it, then host again."
                : ended                ? L"The server stopped while starting. See host.log in the game's nova/logs folder."
                                       : L"The server took too long to start.";
        if (!ended)
            TerminateProcess(s.process, 0);
        stop(true);
        return false;
    }
    s.invitation = invitation(s.router.start(ServerPort), ServerPort);
    s.up = true;
    return true;
}
}
