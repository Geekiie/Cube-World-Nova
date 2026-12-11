#pragma once
#include "cube/WollayWard.h"
#include <algorithm>
#include <array>
#include <vector>

namespace cube::wollay {
struct YardStep { int u,v,h; };

// The courts share one flat foundation. Survey ground-level passages first. A
// worker returning from an older rooftop save can descend over an actual edge.
// A worker already on the street never treats a wall as a stair to its roof.
template<class Solid>
std::vector<YardStep> yardWalk(YardStep from,WardPoint target,Solid solid) {
    constexpr int left=-26,right=76,front=-18,back=69;
    constexpr int width=right-left+1,area=width*(back-front+1);
    auto inside=[&](int u,int v){return u>=left && u<=right && v>=front && v<=back;};
    auto cell=[&](int u,int v){return (v-front)*width+u-left;};
    if(!inside(from.u,from.v) || !inside(target.u,target.v) || from.h<0 || from.h>30)return {};
    constexpr WardPoint direction[]={{1,0},{-1,0},{0,1},{0,-1}};
    std::array<short,area> parent;parent.fill(-1);
    std::array<short,area> order;
    std::array<signed char,area> height;
    const int first=cell(from.u,from.v),last=cell(target.u,target.v);
    parent[first]=short(first);height[first]=static_cast<signed char>(from.h);order[0]=short(first);
    int count=1;
    for(int next=0;next<count && parent[last]<0;++next) {
        const int here=order[next],u=left+here%width,v=front+here/width,h=height[here];
        for(const auto dir:direction) {
            const int x=u+dir.u,y=v+dir.v;
            if(!inside(x,y))continue;
            const int index=cell(x,y);
            if(parent[index]>=0)continue;
            // A downhill step must be open from the top of the worker's head to the landing.
            int floor=h;
            if(h && solid(x,y,floor+1))++floor;
            if(solid(x,y,floor+1) || solid(x,y,floor+2) || solid(x,y,floor+3))continue;
            while(floor>0 && !solid(x,y,floor))--floor;
            if(!solid(x,y,floor) || (index==last && floor!=0))continue;
            parent[index]=short(here);height[index]=static_cast<signed char>(floor);
            order[count++]=short(index);
        }
    }
    if(parent[last]<0 || height[last]!=0)return {};
    std::vector<YardStep> route;
    for(int index=last;index!=first;index=parent[index])
        route.push_back({left+index%width,front+index/width,height[index]});
    std::reverse(route.begin(),route.end());
    return route;
}
}
