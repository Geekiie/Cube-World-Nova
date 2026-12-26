#pragma once
#include <algorithm>
#include <cmath>

// The drowned foundry. +d runs away from the handwheel through the grate.
// A broad staircase splits at the lip. The left shore leads to a sunken
// bell tower, the longer aqueduct spans the lake to the crown of the works.
namespace cube::reservoir {
struct Point {int x,d;};
inline constexpr Point caches[]={{-23,83},{118,82}};
inline constexpr Point groves[]={{-24,59},{-9,105},{35,113},{97,102},{83,43},{126,68}};
inline constexpr Point pipes[]={{14,65},{44,49},{59,93},{75,76},{113,60},{7,88}};
struct Cell {
    bool open=false;
    int floor=0,ceiling=0,water=-999;
    bool road=false;
    int pier=-1;
    int shard=0;
};
inline int drift(int a,int size) {
    int t=(a%size+size)%size;
    return std::abs(t-size/2)-size/4;
}
inline int r2(int x,int d,Point p){return (x-p.x)*(x-p.x)+(d-p.d)*(d-p.d);}
inline int grade(int d){return -3-std::clamp((d-18)/2,0,30);}
inline Cell shape(int x,int d,unsigned seed) {
    if(x< -52 || x>149 || d<17 || d>131)return {};
    if(d<=31) {
        if(std::abs(x)>2+(d-17)/6)return {};
        return {true,grade(d),grade(d)+7,-999,true};
    }
    const int a=int(seed%31),b=int((seed>>9)%29);
    const int w=drift(d+a,29)/2+drift(2*x+d+b,23)/3;
    const int r=drift(x+b,37)/2+drift(x-2*d+a,19)/2;
    const int u=x-46+w,v=d-80+r;
    int relief=100-(u*u+4*v*v)/96;
    // The roof recedes above a chain of offset bowls. Protect the route
    // independently of the rock noise so no seed shears off a landing.
    int shore=std::abs(x)-5;
    auto trace=[&](Point from,Point to,int radius) {
        int dx=to.x-from.x,dd=to.d-from.d;
        float f=std::clamp(float((x-from.x)*dx+(d-from.d)*dd)/(dx*dx+dd*dd),0.f,1.f);
        const float side=x-from.x-dx*f,along=d-from.d-dd*f;
        shore=std::min(shore,int(std::sqrt(side*side+along*along))-radius);
    };
    shore=d<=48?shore:1000;
    trace({0,46},{-26,72},5);
    trace({-26,72},{-23,83},7);
    trace({-23,83},{14,99},4);
    trace({14,99},{40,79},5);
    trace({0,46},{40,79},5);
    trace({40,79},{66,62},4);
    trace({66,62},{97,80},4);
    trace({97,80},{118,82},8);
    trace({40,79},{76,109},5);
    trace({76,109},{118,82},5);
    for(auto p:caches)shore=std::min(shore,int(std::sqrt(float(r2(x,d,p))))-13);
    for(auto p:groves)relief=std::max(relief,42-r2(x,d,p)/6);
    if(relief<0 && shore>4)return {};
    if(d>=66 && (r2(x,d,caches[0])<260 || r2(x,d,caches[1])<260))relief=std::max(relief,70);
    int bank=std::max(0,shore);
    int floor=std::max(-51+std::abs(w)+r/2,grade(d)-bank);
    if(bank>0 && relief<15)floor=std::max(floor,-39+(15-std::max(0,relief))/2);
    int ceiling=std::max(grade(d)+9,-27+std::min(21,relief/3)+w/2);
    ceiling=std::clamp(ceiling,floor+6,-4);
    Cell c{true,floor,ceiling,floor< -40?-40:-999,shore<=0};
    // Immense fluted mineral columns run up into the ceiling. Shorter
    // translucent crystal fans ring them without intruding on the treads.
    if(shore>2) {
        for(int i=0;i<6;++i) {
            const int dist=r2(x,d,pipes[i]);
            if(dist<=64 && c.ceiling-c.floor>11)c.pier=i;
            if(r2(x,d,groves[i])<=35 && (x+2*d+int(seed%11))%3!=0)
                c.shard=std::clamp(11-r2(x,d,groves[i])/3+(w+r)%4,1,15);
        }
    }
    return c;
}
}
