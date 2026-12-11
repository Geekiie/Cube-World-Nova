#include "cube/ServerAddress.h"
#include <cstdio>
#include <cstdlib>
namespace net=cube::server_address;
static void check(bool value,const char *message){if(!value){std::fprintf(stderr,"Failed: %s\n",message);std::exit(1);}}
int main() {
    net::Address host;check(net::parse("  CAMP-Host.local:01234 \r\n",host) &&
        host.host=="camp-host.local" && host.port==1234 && net::display(host)=="camp-host.local:1234","DNS, whitespace, port");
    check(net::parse("127.0.0.1:12345",host) && net::display(host)=="127.0.0.1","equivalent default port");
    for(const char *bad:{"","  ","example:","example:0","example:65536","a..b","host:12:34","two words",
                         "https://camp","example:12x","-bad path"})check(!net::parse(bad,host),"reject invalid address");
    check(host.host=="127.0.0.1","a rejected edit preserves the parsed address");
    check(net::parse("Camp.Example:25565",host),"forwarded port");
    cube::Database db;check(db.open("characters.db") && net::last(db).empty(),"no previous host");
    check(net::remember(db,host) && net::last(db)=="camp.example:25565","saved successful destination");
    db.close();check(db.open("characters.db") && net::last(db)=="camp.example:25565","fresh database handle");
    check(db.write(net::LastKey,"broken host",11) && net::last(db).empty(),"damaged remembered address");
    addrinfo a{},b{},c{};a.ai_next=&b;b.ai_next=&c;
    int tried=0;
    const SOCKET chosen=net::firstUsable(&a,[&](const addrinfo &record) {
        ++tried;return &record==&b?SOCKET(17):INVALID_SOCKET;
    });
    check(chosen==17 && tried==2 && net::firstUsable(nullptr,[](const addrinfo &){return SOCKET(19);})==INVALID_SOCKET,
          "fallback to next resolved address without probing beyond the first success");
    std::puts("PASS: launcher-compatible addresses, default and forwarded ports, failed input, persistent join history and resolver candidate fallback without opening a socket.");
}
