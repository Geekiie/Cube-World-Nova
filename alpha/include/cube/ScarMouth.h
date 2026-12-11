#pragma once
#include "cube/WollayCrown.h"
#include <algorithm>
#include <cstdlib>

namespace cube::wollay::scar_mouth {
constexpr int Radius=48, StreetTally=128;
enum class Surface { Street, Schist, Split, Bed, Timber, Bronze, Bolt };
struct Column {
    Surface surface=Surface::Street;
    int depth=0;
};

// The sinking street split twice. The south arm died against an old footing.
// The northern arm turned between two rows of houses. The steps to the lift keep their grade.
inline Column column(int dx,int dy,WardPoint local) {
    const int x=std::abs(dx),y=dx<0?-dy:dy;
    if(x<=14 && std::abs(dy)<=7)return {};
    if(x<7 || x>46 || y<4 || y>44)return {};
    if(std::abs(std::abs(local.u)-14)<=4 && std::abs(std::abs(local.v)-14)<=4)return {};
    for(int i=0;i<8;++i) {
        const auto home=houseAt(i);
        if(std::abs(local.u-home.u)<=8 && std::abs(local.v-home.v)<=8)return {};
    }
    int reach=0;
    if(x<=44) {
        const int center=6+(x-7)/4+(x>=22 && x<30?1:0)+(dx<0 && x>=34?-2:0);
        const int width=x>=39?1:x>=29?2:3;
        reach=width+1-std::abs(y-center);
    }
    const int last=dx<0?32:43;
    if(y>=11 && y<=last) {
        const int turned=33+(y-12)/8-(y>27?2:0);
        const int width=y<20?3:y<last-3?2:1;
        reach=(std::max)(reach,width+1-std::abs(x-turned));
    }
    if(reach<=0)return {};
    // These are the original courier's two cross streets and the public radial lanes.
    const bool lane=std::abs(local.u)<=5 || std::abs(local.v)<=5 ||
        std::abs(std::abs(local.v)-8)<=1 || std::abs(std::abs(local.v)-14)<=1 ||
        (std::abs(std::abs(local.u)-22)<=1 && std::abs(local.v)<=28);
    const bool brace=((x==23 || x==29) && y<=17) || ((y==23 || y==30) && x>=30);
    if(lane || brace || courtApproach(local.u,local.v)) {
        if(brace || reach==2)return {Surface::Bronze,0};
        if(reach==1)return {Surface::Bolt,0};
        return {Surface::Timber,0};
    }
    if(reach==1)return {Surface::Schist,0};
    const int depth=(std::min)(3,reach-1);
    return {depth>=2?Surface::Bed:Surface::Split,depth};
}
}
