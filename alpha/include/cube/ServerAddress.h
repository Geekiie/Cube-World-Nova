#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
#include "cube/BytesIO.h"
#include "cube/Database.h"
#include "cube/JoinCode.h"
#include <string>

namespace cube::server_address {
constexpr unsigned short Port=12345;
inline constexpr char LastKey[]="nova/network/v1/last-host";
// code: the join code this address was read from (JoinCode.h); it is what the player sees and what is
// remembered, so a friend's code stays a code in the box.
struct Address {std::string host;unsigned short port=Port;std::string code;};
inline std::string display(const Address &a) {
    if(!a.code.empty())return a.code;
    return a.port==Port?a.host:a.host+":"+std::to_string(a.port);
}
inline bool parse(const std::string &raw,Address &out) {
    {
        std::uint32_t ip=0;std::uint16_t port=0;Address coded;
        if(join_code::read(raw,ip,port,&coded.code)) {
            coded.host=std::to_string(ip>>24)+"."+std::to_string((ip>>16)&255u)+"."+std::to_string((ip>>8)&255u)+"."+std::to_string(ip&255u);
            coded.port=port;out=std::move(coded);return true;
        }
    }
    const auto first=raw.find_first_not_of(" \t\r\n"),last=raw.find_last_not_of(" \t\r\n");
    if(first==std::string::npos || last-first+1>260)return false;
    const auto text=raw.substr(first,last-first+1);
    const auto colon=text.find(':');
    Address next;next.host=text.substr(0,colon);
    if(next.host.empty() || next.host.size()>254)return false;
    size_t label=0;
    for(char &ch:next.host) {
        if(ch=='.') {
            if(!label || label>63)return false;
            label=0;continue;
        }
        if(ch>='A' && ch<='Z')ch=char(ch+('a'-'A'));
        if(!(ch>='a' && ch<='z') && !(ch>='0' && ch<='9') && ch!='-' && ch!='_')return false;
        if(++label>63)return false;
    }
    if(colon!=std::string::npos) {
        const auto service=text.substr(colon+1);
        if(service.empty() || service.size()>5)return false;
        unsigned port=0;
        for(char ch:service){if(ch<'0' || ch>'9')return false;port=10*port+unsigned(ch-'0');}
        if(!port || port>65535u)return false;
        next.port=static_cast<unsigned short>(port);
    }
    out=std::move(next);return true;
}
inline std::string last(Database &db) {
    BytesIO b;bool found=false;
    if(!db.readOptional(LastKey,b,found) || !found || b.size()<1 || b.size()>260)return {};
    Address a;return parse(std::string(b.m_data.begin(),b.m_data.end()),a)?display(a):std::string{};
}
inline bool remember(Database &db,const Address &address) {
    const auto value=display(address);
    return db.write(LastKey,value.data(),int(value.size()));
}
template<class Attempt> SOCKET firstUsable(const addrinfo *list,Attempt attempt) {
    for(auto *entry=list;entry;entry=entry->ai_next) {
        const SOCKET socket=attempt(*entry);
        if(socket!=INVALID_SOCKET)return socket;
    }
    return INVALID_SOCKET;
}
inline SOCKET dial(const Address &address,bool &resolved) {
    addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;hints.ai_protocol=IPPROTO_TCP;
    addrinfo *list=nullptr;
    resolved=getaddrinfo(address.host.c_str(),std::to_string(address.port).c_str(),&hints,&list)==0;
    if(!resolved)return INVALID_SOCKET;
    const auto end=GetTickCount64()+8000;
    const auto connected=firstUsable(list,[end](const addrinfo &entry) {
        const auto now=GetTickCount64();
        if(now>=end)return INVALID_SOCKET;
        const SOCKET peer=socket(entry.ai_family,entry.ai_socktype,entry.ai_protocol);
        if(peer==INVALID_SOCKET)return peer;
        u_long async=1;bool ok=ioctlsocket(peer,FIONBIO,&async)==0;
        if(ok && ::connect(peer,entry.ai_addr,static_cast<int>(entry.ai_addrlen))==SOCKET_ERROR) {
            ok=false;
            if(WSAGetLastError()==WSAEWOULDBLOCK) {
                const auto wait=entry.ai_next?(std::min)(end-now,2500ull):end-now;
                timeval time{long(wait/1000),long((wait%1000)*1000)};
                fd_set write,error;FD_ZERO(&write);FD_ZERO(&error);FD_SET(peer,&write);FD_SET(peer,&error);
                int status=0,length=sizeof(status);
                ok=select(0,nullptr,&write,&error,&time)>0 && FD_ISSET(peer,&write) &&
                   getsockopt(peer,SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&status),&length)==0 && status==0;
            }
        }
        async=0;
        if(ok && ioctlsocket(peer,FIONBIO,&async)==0)return peer;
        closesocket(peer);return INVALID_SOCKET;
    });
    freeaddrinfo(list);return connected;
}
}
