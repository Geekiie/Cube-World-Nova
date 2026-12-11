#pragma once
#include "cube/WollayLands.h"
#include <algorithm>
#include <cmath>

namespace cube::legends {
constexpr int HighlandRoost=0x44520001;
// A roost keeps this far from any settlement footprint and from the world's
// starting place. A road keeps RoadClearance blocks clear of its verge: more
// than a roosting dragon's spawn reach (96, wyrm 164) plus its chase leash.
constexpr int TownClearance=1024;
constexpr int ArrivalClearance=2048;
constexpr double RoadClearance=232.;
constexpr float ChaseRadius=64.f;
constexpr float HuntRadius=56.f;
struct RoadReach {
    double ax,ay,bx,by,width;
    bool close(int x,int y) const {
        const double ux=bx-ax,uy=by-ay,dx=x-ax,dy=y-ay,den=ux*ux+uy*uy;
        const double t=den?std::clamp((dx*ux+dy*uy)/den,0.,1.):0.;
        return std::hypot(dx-t*ux,dy-t*uy)<=width+RoadClearance;
    }
};

// Select at most one of the old spawn slots across both species per province.
// The unoccupied border keeps nests in adjacent provinces well apart.
inline bool dragonTerritory(unsigned seed,int zx,int zy,bool legendary) {
    const int px=zx/16,py=zy/16;
    const unsigned province=wollay::landHash(seed^0xd272152bu,px,py);
    if(province%3 || (((province>>8)&1)!=0)!=legendary)return false;
    unsigned best=0;int winnerX=-1,winnerY=-1;
    for(int i=2;i<14;++i)for(int j=2;j<14;++j) {
        const int x=px*16+i,y=py*16+j;
        const unsigned slot=wollay::landHash(legendary?seed+191u:seed^0x4d6771u,x,y);
        if(legendary?slot%103!=3:slot%12!=0)continue;
        const unsigned priority=wollay::landHash(province,x,y);
        if(winnerX<0 || priority>best){winnerX=x;winnerY=y;best=priority;}
    }
    return zx==winnerX && zy==winnerY;
}
inline bool clearOfTown(int x,int y,int cx,int cy,int extent) {
    const int dx=(std::max)(0,std::abs(x-cx)-extent);
    const int dy=(std::max)(0,std::abs(y-cy)-extent);
    return double(dx)*dx+double(dy)*dy>TownClearance*TownClearance;
}
inline float dragonAirWeight(unsigned time) {
    const float minute=float(time%86400000u)/60000.f;
    const float t=std::clamp(minute<720.f?(300.f-minute)/2.f:(minute-1140.f)/2.f,0.f,1.f);
    return t*t*(3.f-2.f*t);
}
}
