#pragma once
#include "cube/WollayLands.h"
#include "cube/WollayPower.h"

namespace cube {
namespace wollay {
inline int encounterLevel(int seed, int x, int y, unsigned variation, bool compact=false,bool living=false)
{
    if (living) {
        // 2.2.9: difficulty belongs to the region (16,384 blocks, Alpha's region), not to each
        // land. Every creature of a region sits in one band of four levels; the next ring of
        // regions out from the start is seven levels harder. The home country is 1-4, then 8-11, 15-18...
        (void)seed;
        static constexpr int RegionBlocks=16384;
        auto regionOf=[](int v){ return v>=0 ? v/RegionBlocks : -1-((-1-v)/RegionBlocks); };
        // The first town stands near a corner where four regions meet, so those four regions
        // together are the home country (ring 0) and the rings count out from that block of four.
        auto ring=[&](int v,int starter) {
            const int r=regionOf(v),home=regionOf(starter);
            const bool lowSide=starter-home*RegionBlocks<RegionBlocks/2;
            const int lo=lowSide?home-1:home,hi=lowSide?home:home+1;
            return r<lo?lo-r:r>hi?r-hi:0;
        };
        int dx=ring(x,StarterX);
        int dy=ring(y,StarterY);
        int rings=largest(dx,dy)+((dx<dy ? dx:dy)/2);
        if (rings>70) rings=70;
        return 1 + rings*7 + int(variation%4);
    }
    int power = landAt(seed, x, y,compact).power + int(variation % 3) - 1;
    if (power < 1) power = 1;
    if (power > 20) power = 20;
    int low = firstLevelForPower(power);
    int high = power == 20 ? low + 100 : firstLevelForPower(power + 1) - 1;
    return low + int((variation / 3) % unsigned(high - low + 1));
}
}
}
