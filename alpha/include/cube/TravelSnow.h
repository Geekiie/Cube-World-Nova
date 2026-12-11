#pragma once
#include "cube/Sprite.h"
#include <algorithm>
#include <cmath>
namespace cube::travel_snow {
inline float settle(float prior,int elapsed,bool flurry,bool sheltered,bool nearFire,bool soaked) {
    const float seconds=(std::max)(elapsed,0)*.001f;
    const float rate=soaked?-.75f:nearFire?-.19f:flurry && !sheltered?.054f:sheltered?-.014f:-.026f;
    return (std::clamp)(prior+seconds*rate,0.f,1.f);
}
// Pick upper, outward columns on the garment that was actually loaded. Empty space and attachment colours carry no snow.
inline bool top(Sprite &s,int spot,plasma::Vector<3,int> &at) {
    const int w=s.sizeX(),d=s.sizeY(),h=s.sizeZ();
    if(!s.m_voxels || w<2 || d<2 || h<2 || spot<0 || spot>=4)return false;
    const bool right=(spot&1)!=0;const int px=(w-1)*(right?4:1)/5;
    const int py=(d-1)*(spot<2?1:2)/3;
    for(int i=0;i<3;++i) {
        const int x=std::clamp(px+(i==1?(right?-1:1):0),0,w-1);
        const int y=std::clamp(py+(i==2?(spot<2?1:-1):0),0,d-1);
        for(int z=h-1;z>=h/2;--z)if(!s.isEmpty(&s.voxel(x,y,z),s.m_showMarkers)) {at={x,y,z};return true;}
    }
    return false;
}
}
