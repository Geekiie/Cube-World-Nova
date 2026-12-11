#pragma once
#define NOVA_STILLWATER_FREEBOARD 1
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cube { namespace stillwater {
constexpr unsigned char hull=0xb8;
constexpr int shoreY=-36, berth=17, dockStart=24;
// The model is seven voxels tall. Its level-three planks end half a
// block above the hull origin. Pier and water surface both end at base+1.
constexpr float deckFreeboard=.5f;
constexpr float hullAboveBase=.5f+deckFreeboard;
constexpr int wait=6500, voyage=12500, half=wait+voyage, circuit=2*half;

inline long long key(int townX,int townY,int floor) {
    return static_cast<long long>((std::uint64_t{0x62}<<56) |
           ((std::uint64_t(townX)&0xffffffu)<<28) | ((std::uint64_t(townY)&0xffffffu)<<4) |
           (unsigned(floor)&15u));
}
inline int advance(int phase,int ms) {
    return (phase+std::max(0,ms)%circuit)%circuit;
}
inline float run(int phase) {
    const float t=std::clamp(float(phase%half-wait)/float(voyage),0.f,1.f);
    const float along=t*t*(3.f-2.f*t);
    return phase<half?along:1.f-along;
}
// 2.2.8: a ferry's timetable from the length of its crossing. The cup's punt (34 blocks)
// keeps the old one exactly; a lake crossing on a land (FerryRoute.inl) waits longer at
// each pier for boarding and crosses at a steady 4.5 blocks a second.
struct Timing {int wait,voyage,half,circuit;};
inline Timing timing(float length) {
    if(length<=40.f)return {stillwater::wait,stillwater::voyage,half,circuit};
    const int crossing=std::clamp(int(length/4.5f*1000.f),14000,70000),pause=14000;
    return {pause,crossing,pause+crossing,2*(pause+crossing)};
}
inline int advance(int phase,int ms,const Timing &t) {
    return (std::max(0,phase)%t.circuit+std::max(0,ms)%t.circuit)%t.circuit;
}
inline float run(int phase,const Timing &t) {
    const float u=std::clamp(float(phase%t.half-t.wait)/float(t.voyage),0.f,1.f);
    const float along=u*u*(3.f-2.f*u);
    return phase<t.half?along:1.f-along;
}
inline bool dock(int x,int y) {
    return std::abs(x)>=dockStart && std::abs(x)<=29 && std::abs(y-shoreY)<=3;
}
inline bool channel(int x,int y) {
    return std::abs(x)<dockStart && std::abs(y-shoreY)<=4;
}
// Steps around the old rock face run back to the original walking circuit.
inline bool approach(int x,int y) {
    int side=std::abs(x);
    return (side>=26 && side<=29 && y>=shoreY && y<=-24) ||
           (side>=26 && side<=40 && std::abs(y+24)<=1) ||
           (side>=38 && side<=40 && y>=-24 && y<=0) ||
           (x<0 && side>=38 && side<=45 && y>=-1 && y<=1) ||
           (x<0 && side>=43 && side<=45 && y>=0 && y<=28);
}
inline bool overhead(int x,int y) {
    return std::abs(x)<=28 && y==shoreY-4;
}
inline bool protectedSpace(int x,int y) {
    return dock(x,y) || approach(x,y) || channel(x,y) || overhead(x,y);
}
}}
