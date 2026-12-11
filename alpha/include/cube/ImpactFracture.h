#pragma once
#include "cube/WollaySky.h"
#include <cmath>
#include <utility>

namespace cube { namespace sky { namespace fracture {
struct Section {
    int floor=0,roof=0;
    bool open() const { return roof>floor; }
};
constexpr int OreU=28,OreV=24;
inline int sign(int axis){return (axis&255)<128?1:-1;}
inline bool oval(int x,int y,int cx,int cy,int a,int b) {
    const int dx=x-cx,dy=y-cy;
    return dx*dx*b*b+dy*dy*a*a<=a*a*b*b;
}
inline Section section(int u,int v) {
    // A double-width stair follows the strike down to the first glass gallery.
    if(u>=2 && u<=31 && std::abs(v)<=2) {
        int step=-(u-2)/2;
        return {step,u<=4?4:step+6};
    }
    if(oval(u,v,29,4,8,7)) {
        int base=-14-(std::max)(0,v-5)/3;
        return {base,base+9+(7-std::abs(u-29))/3};
    }
    // The eastern rift and the miners' shoulder make separate dry traversals.
    if(v>=8 && v<=24 && std::abs(u-30)<=2) {
        int step=-15-(v-8)/2;
        return {step,step+7};
    }
    if(v>=5 && v<=23 && std::abs(u-(27-(v-5)))<=2) {
        int step=-14-(v-5)/2;
        return {step,step+6};
    }
    if(oval(u,v,21,25,15,10)) {
        int rise=(std::max)(0,20-v)/2;
        int base=-23+rise;
        return {base,base+10+(12-(std::min)(12,std::abs(u-21)))/3};
    }
    return {};
}
inline bool glassRib(int u,int v,int height) {
    for(const auto center:{std::pair<int,int>{17,24},{23,29},{32,21},{31,6}}) {
        const int peak=center.second==6?6:9;
        const int width=(peak-height+3)/3;
        const int du=u-center.first-(height/4),dv=v-center.second;
        if(height>0 && height<=peak && du*du+dv*dv<=width*width)return true;
    }
    return false;
}
inline bool hot(int u,int v) {
    return u>=15 && u<=23 && std::abs(v-(27+(u-18)/3))<=1;
}
inline bool occupies(const Feature &f,int x,int y,int z) {
    const int dx=x-f.x,dy=y-f.y,h=z-f.z;
    if(std::abs(dx)<=3 && dy>=-2 && dy<=2 && h>=1 && h<=5)return true;
    if(!f.fracture)return false;
    auto c=section(dx*sign(f.x),dy*sign(f.y));
    return c.open() && h>c.floor && h<c.roof+2;
}
} } }
