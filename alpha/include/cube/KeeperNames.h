#pragma once
#include <string>
namespace cube::keeper_names {
inline unsigned siteCode(int x,int y) {
    unsigned h=unsigned(x/2048)*0x85ebca6bu ^ unsigned(y/2048)*0xc2b2ae35u;
    h^=h>>16;return (h^(h>>8))&255u;
}
inline std::string name(unsigned seed,unsigned site) {
    static constexpr const char *first[]={"Vael","Mora","Tor","Isha","Syr","Oro","Dra","Nym","Rhu","An","Khar","Bel","Ves","Sola","Fen","Tal"};
    static constexpr const char *last[]={"dren","veth","kesh","rion","vara","mund","thys","lorn","neth","dras","wyn","vorn","sair","mir","reth","gorn"};
    unsigned h=site^(seed^(seed>>11));
    return std::string(first[h&15u])+last[(h>>4)&15u];
}
}
