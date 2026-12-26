#pragma once
// Revision 7 (2.2.8): continuous river and brook water.
//
// Alpha fills a river column to the five-block terrace below its own ground (RiverTerrace.h).
// Wherever the ground's height lies in the top quarter or the bottom tenth of a terrace the
// column stays dry, so a channel crossing gently sloping country (LandRelief valleys, the
// starter brooks, the seat confluence arms) showed long dry ramps between pools.
//
// Here every channel column holds water. The surface is the lowest wild ground of the channel
// and its banks on a world-aligned four-block lattice within twelve blocks, floored to a
// whole block, and never above the column's own ground. Moving one block along a channel
// moves the twelve-block window by one block, so the surface falls in single-block steps
// (small waterfalls where the bed drops faster) and stays level across the channel. The
// lattice is sampled without a zone (terrainHeight/riverDistance with nullptr), so two zones
// that share a seam compute identical surfaces, in any load order and on host and client.
// Depth grows from one block at the bank to four at the channel's spine.
#include "cube/World.h"
#include "cube/RiverSection.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <vector>

namespace cube::river {
constexpr int Lattice=4,Window=12;
// Lattice points closer than this river-field value count as channel or bank (the channel
// itself is under .02; .03 reaches about half a channel width beyond the water's edge).
constexpr float BankField=.03f;

inline bool continuous(const World &w) {
    return w.m_livingGeography && w.m_marketTerritories>=7 && w.shownWorld();
}

// The wild ground at a lattice point of a channel or its bank, or NaN elsewhere.
inline float latticeGround(World &w,int lx,int ly) {
    struct Memo {
        const World *world=nullptr;int seed=0;
        std::unordered_map<std::uint64_t,float> values;
    };
    thread_local Memo memo;
    if(memo.world!=&w || memo.seed!=w.m_generationSeed || memo.values.size()>(1u<<17)) {
        memo.world=&w;memo.seed=w.m_generationSeed;memo.values.clear();
    }
    const std::uint64_t key=(std::uint64_t(std::uint32_t(lx))<<32)|std::uint32_t(ly);
    const auto it=memo.values.find(key);
    if(it!=memo.values.end())return it->second;
    const int x=lx*Lattice,y=ly*Lattice;
    float ground=std::numeric_limits<float>::quiet_NaN();
    if(x>=0 && y>=0 && w.riverDistance(x,y,nullptr)<BankField)
        ground=w.terrainHeight(x,y,nullptr);
    memo.values.emplace(key,ground);
    return ground;
}

// The terrace of a channel column: water at the floored low ground, one block deep at the bank
// (edge 0) and four at the spine (edge .75 and more).
inline Terrace surfaceOf(float own,float low,float edge) {
    return recessedSection(own,low,edge);
}
// The water surface, bed and depth of a channel column whose river edge (1 - 50 * field) is
// `edge` (>= 0) and whose own ground is `ground`.
inline Terrace channel(World &w,int x,int y,float ground,float edge) {
    float low=ground;
    const int lx0=(x-Window+Lattice-1)/Lattice,lx1=(x+Window)/Lattice;
    const int ly0=(y-Window+Lattice-1)/Lattice,ly1=(y+Window)/Lattice;
    for(int ly=ly0;ly<=ly1;++ly)for(int lx=lx0;lx<=lx1;++lx) {
        const float g=latticeGround(w,lx,ly);
        if(g==g)low=(std::min)(low,poolSample(ground,g,x-lx*Lattice,y-ly*Lattice,Window));
    }
    return surfaceOf(ground,low,edge);
}
// One zone's lattice, read lazily: the river pass asks for every channel column of a zone.
struct ChannelGrid {
    World &w;int lx0,ly0,size;
    std::vector<float> ground;std::vector<unsigned char> known;
    ReachMap banks;std::vector<float> native;
    void surveyBanks(int bx,int by) {
        const int width=256+2*BankPad;
        native.resize(256*256);
        banks.survey(width,[&](int sx,int sy){
            const int x=sx-BankPad,y=sy-BankPad;
            const float edge=bx+x<0 || by+y<0?-1.f:1.f-w.riverDistance(bx+x,by+y,nullptr)*50.f;
            if(x>=0 && x<256 && y>=0 && y<256)native[y*256+x]=edge;
            return edge;
        });
    }
    // Patch 700 (the player: "There's a random cliff edge here that looks really ugly. Make sure the
    // terrain generation doesn't make these random fall-offs", "I see how it happened. A river
    // went through"): a river keeps its water level across the channel, so on a hillside its uphill
    // side was dug straight down to that level and left as a sheer wall of bare soil wherever the
    // wall stood more than seven blocks (the old bank rule skipped those). Every channel column's
    // water level now spreads outward at one block of height for each block of distance (the same
    // chamfer as the bank survey, in thirds of a block); the river pass lays any taller soil bank
    // back to that line, out to 21 blocks from the water. Pure functions of the seed, sampled
    // without a zone, so both sides of a seam agree.
    std::vector<int> laid;
    static constexpr int Unlaid=1<<28;
    void surveyLaid(int bx,int by) {
        const int side=banks.side;
        laid.assign(size_t(side)*size_t(side),Unlaid);
        bool any=false;
        for(int sy=0;sy<side;++sy)for(int sx=0;sx<side;++sx) {
            if(banks.distance[sy*side+sx])continue;
            const auto t=channel(bx+sx-BankPad,by+sy-BankPad,1.e9f,0.f);
            if(t.water>100000)continue; // no surveyed ground within the window
            laid[size_t(sy)*size_t(side)+size_t(sx)]=3*t.water;any=true;
        }
        if(!any){laid.clear();return;}
        auto relax=[&](int i,int j,int d){if(laid[j]+d<laid[i])laid[i]=laid[j]+d;};
        for(int y=0;y<side;++y)for(int x=0;x<side;++x) {
            int i=y*side+x;if(x)relax(i,i-1,3);if(!y)continue;
            relax(i,i-side,3);if(x)relax(i,i-side-1,4);if(x+1<side)relax(i,i-side+1,4);
        }
        for(int y=side-1;y>=0;--y)for(int x=side-1;x>=0;--x) {
            int i=y*side+x;if(x+1<side)relax(i,i+1,3);if(y+1>=side)continue;
            relax(i,i+side,3);if(x)relax(i,i+side-1,4);if(x+1<side)relax(i,i+side+1,4);
        }
    }
    // The highest ground a laid-back bank allows at a column (the old bank rule's own line: one
    // above the water at the bank's foot, seven blocks out, then a block up for each block on),
    // or Unlaid where no channel is near.
    int laidLevel(int x,int y)const {
        if(laid.empty())return Unlaid;
        const int v=laid[size_t((y&255)+BankPad)*size_t(banks.side)+size_t((x&255)+BankPad)];
        return v>=Unlaid/2?Unlaid:(v-3*BankReach)/3+1;
    }
    int distanceAt(int x,int y)const{return banks.distance[((y&255)+BankPad)*banks.side+(x&255)+BankPad];}
    float edgeAt(int x,int y)const {
        const int lx=x&255,ly=y&255;
        return bankBlend(native[ly*256+lx],banks.distance[(ly+BankPad)*banks.side+lx+BankPad]);
    }
    ChannelGrid(World &world,int baseX,int baseY):w(world),
        lx0((baseX-Window)/Lattice-1),ly0((baseY-Window)/Lattice-1),size((256+2*Window)/Lattice+4),
        ground(size_t(size)*size_t(size),0.f),known(size_t(size)*size_t(size),0) {}
    float at(int lx,int ly) {
        const int i=lx-lx0,j=ly-ly0;
        if(i<0 || j<0 || i>=size || j>=size)return latticeGround(w,lx,ly);
        const size_t k=size_t(i)+size_t(j)*size_t(size);
        if(!known[k]){ground[k]=latticeGround(w,lx,ly);known[k]=1;}
        return ground[k];
    }
    Terrace channel(int x,int y,float own,float edge) {
        float low=own;
        const int ax=(x-Window+Lattice-1)/Lattice,bx=(x+Window)/Lattice;
        const int ay=(y-Window+Lattice-1)/Lattice,by=(y+Window)/Lattice;
        for(int ly=ay;ly<=by;++ly)for(int lx=ax;lx<=bx;++lx) {
            const float g=at(lx,ly);
            if(g==g)low=(std::min)(low,poolSample(own,g,x-lx*Lattice,y-ly*Lattice,Window));
        }
        return surfaceOf(own,low,edge);
    }
};
// The same for a column given only its position (the quay survey and other later readers).
inline Terrace channelAt(World &w,int x,int y,float &edge) {
    const float original=1.f-w.riverDistance(x,y,nullptr)*50.f;
    int distance=original>=0.f?0:3*BankReach;
    if(distance)for(int dy=-BankReach;dy<=BankReach;++dy)for(int dx=-BankReach;dx<=BankReach;++dx) {
        const int d=bankDistance(dx,dy);
        if(d<distance && w.riverDistance(x+dx,y+dy,nullptr)*50.f<=1.f)distance=d;
    }
    edge=bankBlend(original,distance);
    return channel(w,x,y,w.terrainHeight(x,y,nullptr),(std::max)(0.f,edge));
}
}
