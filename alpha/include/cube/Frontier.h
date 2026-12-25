#pragma once
#include "cube/WorldDimensions.h"
#include <cmath>
#include <atomic>
#include <vector>

namespace cube::wollay {
constexpr int WorldMidpoint = worldBlockCoordinate(0);
constexpr int CrownApproach = 24 * BlocksPerSceneryRecord;
constexpr int StarterX = WorldMidpoint - CrownApproach + 1152;
constexpr int StarterY = WorldMidpoint + 1152;
}

namespace cube::frontier {
constexpr int RegionCount=RegionsPerWorld*RegionsPerWorld;
constexpr int index(int x,int y){return x*RegionsPerWorld+y;}

// The host freezes this set before generating anything on the new build.
// Publish once per world under the region lock. The terrain workers already
// use a process-wide town revision. Atomic words also protect asynchronous
// map readers from a data race during an authority change.
namespace history {
inline std::atomic<unsigned> words[RegionCount/32]{};
inline std::atomic<unsigned> revision{0};
inline std::atomic<bool> empty{true};
}
inline unsigned epoch() { return history::revision.load(std::memory_order_acquire); }
inline bool valid(const std::vector<int> &old) {
    if(old.size()==1 && old[0]==-1)return true;
    int last=-1;
    for(int r:old) {
        if(r<=last || r>=RegionCount)return false;
        last=r;
    }
    return true;
}
// Tail of PacketPolishSeed. A rejected or truncated list never replaces
// the prior authority. Reserve -1 as an explicit all-protected marker.
template<class Buffer> void writeRegions(Buffer &packet,const std::vector<int> &old) {
    const int n=(!valid(old) || (!old.empty() && old.front()<0))?-1:int(old.size());
    packet.write(&n,sizeof(n));
    if(n>0)packet.write(old.data(),n*int(sizeof(int)));
}
template<class Reader> bool readRegions(Reader receive,std::vector<int> &out) {
    int n=0;
    if(!receive(&n,sizeof(n)) || n < -1 || n > RegionCount)return false;
    std::vector<int> ids;
    if(n==-1)ids.push_back(-1);
    if(n>0) {
        ids.resize(n);
        if(!receive(ids.data(),n*int(sizeof(int))) || ids.front()<0 || !valid(ids))return false;
    }
    out.swap(ids);
    return true;
}
inline void publish(const std::vector<int> &old) {
    const bool all=(!old.empty() && old.front()<0) || !valid(old);
    unsigned pos=0;
    for(unsigned i=0;i<RegionCount/32;++i) {
        unsigned word=all?~0u:0u;
        while(!all && pos<old.size() && unsigned(old[pos])/32u==i) {
            word|=1u<<(unsigned(old[pos++])&31u);
        }
        history::words[i].store(word,std::memory_order_relaxed);
    }
    history::empty.store(old.empty(),std::memory_order_release);
    history::revision.fetch_add(1,std::memory_order_release);
}
// Keep a complete footprint off old terrain, including a guard band in the
// adjacent region. The outer edge of the finite map has no saved neighbours.
inline bool available(int blockX,int blockY,int radius=768) {
    if(unsigned(blockX)>=BlocksPerWorld || unsigned(blockY)>=BlocksPerWorld ||
       radius<0 || radius>BlocksPerWorld)return false;
    if(history::empty.load(std::memory_order_acquire))return true;
    const int west=blockX<radius?0:(blockX-radius)/BlocksPerRegion;
    const int east=blockX+radius>=BlocksPerWorld?RegionsPerWorld-1:(blockX+radius)/BlocksPerRegion;
    const int south=blockY<radius?0:(blockY-radius)/BlocksPerRegion;
    const int north=blockY+radius>=BlocksPerWorld?RegionsPerWorld-1:(blockY+radius)/BlocksPerRegion;
    for(int rx=west;rx<=east;++rx)for(int ry=south;ry<=north;++ry) {
        const int n=index(rx,ry);
        if(history::words[n/32].load(std::memory_order_relaxed)&(1u<<(n&31)))return false;
    }
    return true;
}

// Pass absolute world block coordinates. Relative offsets are measured from
// the starter meadow, not the map origin or the most recently visited town.
// Conversion to double precedes subtraction. No signed 32-bit square.
inline int distance(int blockX, int blockY)
{
    const double x = double(blockX) - wollay::StarterX;
    const double y = double(blockY) - wollay::StarterY;
    return int(std::sqrt(x * x + y * y) / BlocksPerRegion);
}
}
