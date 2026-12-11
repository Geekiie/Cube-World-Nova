#pragma once
#include <algorithm>
#include <cmath>

namespace cube::cavern_traps {

// Coordinates are local to the carved floor, before its alternating X reflection.
struct Crossing {
    int x, y, radiusX, radiusY;
    unsigned warning, second, quiet;
    float low, high;
    int stun, recovery;
    float damage;
};
inline constexpr Crossing crossings[] = {
    {-11,  0, 5,4, 1120,  760, 4800,-1.f, 2.7f,   0,   0,.063f}, // singing fault
    {  9,-21, 6,3, 1050,  700, 5100,-1.f, 2.5f, 420,   0,.071f}, // alternating teeth
    {  3,-22, 7,5, 1250,  780, 5700,-12.f,2.7f,   0,   0,.046f}, // sluice current
    { 13, 23, 6,5, 1530, 1120, 6400,-1.f, 4.0f,   0, 440,.041f}, // spore vents
    { 19,  0, 5,4, 1270,  730, 5400,-1.f, 6.5f,   0,   0,.087f}, // bellows ports
    { -4, 23, 6,3, 1480,  900, 5900,-1.f,10.0f, 300,   0,.093f}  // falling shelves
};

inline bool covers(int kind,int x,int y,int beat,int tier=0) {
    const auto &site=crossings[kind];
    const int dx=x-site.x,dy=y-site.y;
    if(std::abs(dx)>site.radiusX || std::abs(dy)>site.radiusY) return false;
    const int side=beat==0?-1:1;
    // Higher workings carry the same material through other physical tools.
    // One mask drives the inlaid seam, the warning motes and the contact test.
    const int ax=std::abs(dx),ay=std::abs(dy);
    if(tier==1) {
        switch(kind) {
        case 0: return std::abs(ax+ay-(beat?5:2))<=1 && !(dx<0 && dy==0);
        case 1: return std::abs(dx-side*3)<=1 && ay<=2;
        case 2: return dx*side>0 && std::abs(dy-dx*side/2+1)<=1;
        case 3: return (ax-3)*(ax-3)+(dy-side*2)*(dy-side*2)<=3;
        case 4: return std::abs(dy-(dx<0?0:side*2))<=1 && ax<5;
        default:return std::abs(dx-side*2)<=1 && dy>=-2 && dy<=2;
        }
    }
    if(tier==2) {
        switch(kind) {
        case 0: return std::abs(dx-side*dy)<=1 && ax+ay>=2;
        case 1: return std::abs(std::max(ax,ay)-(beat?3:1))==0 && dx*side<3;
        case 2: return ax>1 && ax<6 && dy*side>=0 && std::abs(ax-(2+ay))<=1;
        case 3: return std::abs(dy-side*(ax<3?ax:6-ax))<=1;
        case 4: return dy>=-3 && (dy<0?ax<=1:std::abs(ax-dy-1)<=1) && (dx==0 || dx*side>0);
        default:return beat?(ax<=1 && ay<=3):(std::abs(dy-1)<=1 && ax<6);
        }
    }
    switch(kind) {
    case 0: { // The forks of the fault chime in succession. The ledge between them stays quiet.
        return dx*side>=0 && std::abs(2*dy-dx*side+2)<=2;
    }
    case 1: return std::abs(dy-side*2)<=1 && (dx+site.radiusX)%4!=2;
    case 2: return std::abs(dy-side*2)<=1 && std::abs(dx)<=7-std::abs(dy)/2;
    case 3: { // The pale roots between the two spore circles are dry footing.
        const int a=dx-3*side,b=dy-side;
        return a*a+b*b<=7;
    }
    case 4: return std::abs(dx-side*3)<=1 && std::abs(dy)<=3-std::abs(dx-side*3);
    default: return std::abs(dx-side*3)<=2 && std::abs(dy+side)<=1;
    }
}
inline bool marked(int kind,int x,int y,int tier=0) {
    return covers(kind,x,y,0,tier) || covers(kind,x,y,1,tier);
}
inline bool exposed(int kind,int x,int y,float height,int beat,int tier=0) {
    const auto &site=crossings[kind];
    return height>=site.low && height<=site.high && covers(kind,x,y,beat,tier);
}
inline unsigned period(int kind,int floor) {
    return crossings[kind].quiet-unsigned(std::clamp(floor,0,20))*37u;
}
// Backdate from the current phase. The server may tick across a trigger between frames.
inline bool crossed(unsigned clock,int elapsed,unsigned cycle,unsigned offset,unsigned phase) {
    if(elapsed<=0) return false;
    const unsigned now=(clock%cycle+offset%cycle)%cycle;
    return (now+cycle-phase)%cycle<unsigned(elapsed);
}
}
