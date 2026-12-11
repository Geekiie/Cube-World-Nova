// Pure route rules from the production cave carving and glider thermals.
#include "cube/WollayHeights.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main() {
    using namespace cube::heights;
    constexpr int seeds[]={2015,2017,763429};
    for(int seed:seeds) {
        int count=0;
        for(int x=32768;x<32772;++x) for(int y=32768;y<32772;++y)
            count+=skyZone(seed,x,y);
        assert(count==1);
    }
    for(int i=0;i<5;++i) {
        const auto s=islands[i];
        const int x=s.u-s.r-5;
        assert(thermal(x,s.v,i?islands[i-1].h:0)==i);
        assert(thermal(x,s.v,s.h+8)==i);
        assert(thermal(x,s.v,s.h+14)==-1);
        assert(thermal(x,s.v+10,s.h)==-1);
        if(i) {
            const auto prev=islands[i-1];
            const float distance=std::hypot(float(x-prev.u),float(s.v-prev.v))-prev.r;
            assert(distance<24.f);
        }
    }
    constexpr int floor=-60;
    assert(shaftFloor(floor,0)==floor);
    assert(shaftFloor(floor,56)==tunnelFloor(floor,212));
    for(int u=212;u>51;--u)
        assert(tunnelFloor(floor,u)-tunnelFloor(floor,u-1)<=1 && roomWidth(u)>=3);
    for(int b=0;b<4;++b) {
        assert(roomAt(rooms[b])==b && roomWidth(rooms[b])>10);
        if(b) assert(tunnelFloor(floor,rooms[b])<tunnelFloor(floor,rooms[b-1]));
    }
    std::puts("PASS five thermal columns, seeded coverage, four connected descending biomes and walkable step sizes");
}
