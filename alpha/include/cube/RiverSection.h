#pragma once
#include "cube/RiverTerrace.h"
#include <cmath>
#include <vector>
namespace cube::river {
// The native noise field identifies the river. Give even its narrowest coherent
// filament a measured bank on each side. Distances use thirds of a voxel.
// Patch 700: the survey reaches 22 blocks past a zone's edge (it was 13), so the laid-back banks
// (RiverChannel.h LaidBanks, 21 blocks from the water) come out the same on both sides of a seam.
constexpr int BankReach=7,BankPad=BankReach+15;
inline int bankDistance(int x,int y) {
    x=std::abs(x);y=std::abs(y);return 3*(std::max)(x,y)+(std::min)(x,y);
}
inline float bankBlend(float native,int distance) {
    if(distance>=3*BankReach)return -1.f;
    return .68f*(1.f-float(distance)/(3*BankReach))+.32f*std::clamp(native,0.f,1.f);
}
struct ReachMap {
    int side=0;std::vector<unsigned char> distance;
    template<class Sample> void survey(int width,Sample sample) {
        side=width;distance.resize(side*side);
        for(int y=0;y<side;++y)for(int x=0;x<side;++x)distance[y*side+x]=sample(x,y)>=0.f?0:63;
        auto relax=[&](int i,int j,int d){distance[i]=static_cast<unsigned char>((std::min)(int(distance[i]),int(distance[j])+d));};
        for(int y=0;y<side;++y)for(int x=0;x<side;++x) {
            int i=y*side+x;if(x)relax(i,i-1,3);if(!y)continue;
            relax(i,i-side,3);if(x)relax(i,i-side-1,4);if(x+1<side)relax(i,i-side+1,4);
        }
        for(int y=side-1;y>=0;--y)for(int x=side-1;x>=0;--x) {
            int i=y*side+x;if(x+1<side)relax(i,i+1,3);if(y+1>=side)continue;
            relax(i,i+side,3);if(x)relax(i,i+side-1,4);if(x+1<side)relax(i,i+side+1,4);
        }
    }
};
inline Terrace recessedSection(float own,float low,float edge) {
    // The first flooded voxel is below the adjoining surface. A terminal
    // estuary can meet sea level without introducing a negative water table.
    const int top=(std::max)(0,int(std::floor((std::min)(own,low)))-2);
    const float cross=std::clamp(edge,0.f,1.f);
    const int layers=1+int(7.f*cross*cross+.35f*cross);
    return {(std::max)(own,float(top)),std::clamp(layers/8.f,.12f,1.f)*.62f,top,top-layers,top-layers+1};
}
}
