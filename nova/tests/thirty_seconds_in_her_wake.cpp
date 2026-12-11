#include "cube/MoonwakeFlight.h"
#include <cstdio>
#include <cstdlib>
using cube::legends::MoonwakeFlight;
static void check(bool v,const char *msg){if(!v){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
int main(){
    MoonwakeFlight a,b;std::array<unsigned char,16> one{},two{};one[0]=1;two[0]=2;
    for(unsigned t=400;t<=29600;t+=400){a.sample(one,t,400,true);a.sample(one,t,400,true);b.sample(two,t,400,true);}
    check(a.held==29600 && b.held==29600,"one credit per traveller and clock");
    a.sample(one,30000,400,false);b.sample(two,30000,400,true);check(a.held==29400 && b.held==30000,"one banked out");
    a.sample(two,30400,400,true);check(a.held==400,"a new seal starts over");
    b.sample(two,36000,400,true);check(b.held==400,"a missed crossing");
    a={};a.sample(one,0xffffff20u,250,true);a.sample(one,0x1au,250,true);check(a.held==500,"clock wrap");
    std::puts("PASS: two independent riders, duplicate frames, a bank away, a different seal, an absence and clock wrap.");
}
