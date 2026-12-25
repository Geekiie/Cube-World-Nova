#pragma once
#include "cube/Block.h"
#include "cube/Creature.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace cube::spell_ground {
using Point=plasma::Vector<3,Fixed>;
using Direction=plasma::Vector<3,float>;
template<class W> bool surface(W &w,Point &at,int level,int up=1,int down=1) {
    const int x=int(std::floor(toBlocks(at[0]))),y=int(std::floor(toBlocks(at[1])));
    if(x<0 || y<0 || !w.getField(x,y))return false;
    for(int floor=level+up;floor>=level-down;--floor) {
        // Patch 700 (the player: "I'm pressing it and half the time it doesn't come out"): any open cell over
        // solid ground is a floor, also one holding shallow water or growth; it had to be plain air.
        if(w.getBlock(x,y,floor-1,nullptr).isSolid() &&
           !w.getBlock(x,y,floor,nullptr).isSolid()) {
            at[2]=Fixed(floor)+.45f;return true;
        }
    }
    return false;
}
template<class W> bool footing(W &w,const Creature &c,Point &spot) {
    const auto &e=c.m_entityData;
    const float feet=float(e.position[2])-e.appearance.size[2]*.5f;
    spot=e.position;
    if(!surface(w,spot,int(std::floor(feet)),1,7) || float(spot[2])>feet+1.f)return false;
    return w.interactionLine(e.position,spot,9.f+e.appearance.size[2]*.5f);
}
// Sample between eruptions too. A one-voxel hole breaks the fissure even if
// both of the larger, visible spikes would otherwise land on stone.
template<class W> std::vector<Point> fissure(W &w,const Point &origin,const Direction &flat,
                                             float first,float stride,int count) {
    std::vector<Point> places;
    Point previous=origin;
    float walked=0.f;
    for(int k=0;k<count;++k) {
        const float distance=first+stride*k;
        const int steps=(std::max)(1,int(std::ceil((distance-walked)/.35f)));
        for(int i=1;i<=steps;++i) {
            const float along=walked+(distance-walked)*float(i)/float(steps);
            Point next=origin+Point(flat*along);
            const int level=int(std::floor(float(previous[2])));
            if(!surface(w,next,level,2,3))return places;
            Point high=previous,across=next;
            high[2]=across[2]=(std::max)(next[2],previous[2]);
            high[2]+=Fixed(.3f);across[2]+=Fixed(.3f);
            if(!w.interactionLine(previous,high,4.f) || !w.interactionLine(high,across,1.5f) ||
               !w.interactionLine(across,next,4.f))return places;
            previous=next;
        }
        places.push_back(previous);walked=distance;
    }
    return places;
}
template<class W> bool overhead(W &w,Point target,float rise,Point &start) {
    const int x=int(std::floor(toBlocks(target[0]))),y=int(std::floor(toBlocks(target[1])));
    if(x<0 || y<0 || !w.getField(x,y) ||
       w.getBlock(x,y,int(std::floor(float(target[2]))),nullptr).isSolid())return false;
    const float headroom=w.rayLength(target,Direction(0,0,1),rise,false,true);
    if(headroom<.35f)return false;
    target[2]+=Fixed((std::min)(rise,(std::max)(.18f,headroom-.16f)));
    start=target;return true;
}
}
