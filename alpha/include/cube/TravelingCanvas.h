#pragma once
#include "cube/Creature.h"
#include <algorithm>
#include <cmath>

namespace cube::wollay {
bool wagonCover(World &,const plasma::Vector<3,Fixed> &point);
bool wagonBodyBlocks(const Creature &,const plasma::Vector<3,Fixed> &before,const plasma::Vector<3,Fixed> &after,
                     const plasma::Vector<3,float> &size);
Creature *nearWagon(World &,const plasma::Vector<3,Fixed> &point);
}

namespace cube::canvas {
using Point=plasma::Vector<3,Fixed>;
using Vec=plasma::Vector<3,float>;
constexpr int CleatSound=0x5552;
constexpr float WheelRadius=.70f, Rail=-.15f, Throw=2.12f;
inline float yaw(const Creature::EntityData &e) {return e.buildingModel*(360.f/256.f);}
inline float unroll(const Creature::EntityData &e) {return (e.interactionState>>5)/7.f;}
inline float wheel(const Creature::EntityData &e) {return (e.interactionState&31)*(360.f/32.f);}
inline unsigned char headingByte(float a) {return static_cast<unsigned char>(int(std::lround(a*(256.f/360.f)))&255);}

struct Frame {
    float c,s;
    explicit Frame(const Creature::EntityData &e) {
        const float a=yaw(e)*.01745329252f;c=std::cos(a);s=std::sin(a);
    }
    Vec local(const Vec &v) const {return {v[0]*c+v[1]*s,v[1]*c-v[0]*s,v[2]};}
    Vec world(float x,float y,float z) const {return {x*c-y*s,x*s+y*c,z};}
};
inline float roof(const Vec &p,float open) {
    // Coordinates in blocks relative to Una's feet. The main roof stays on
    // the galley and only the hinged serving canvas extends over the lane.
    if(p[0]>=Rail && p[0]<=2.45f && p[1]>=-4.05f && p[1]<=.05f)
        return 3.0f+(1.f-(std::min)(1.f,std::abs(p[0]-1.15f)/1.3f))*.35f;
    if(open>0.f && p[0]<Rail && p[0]>=Rail-Throw*open && p[1]>=-3.65f && p[1]<=.02f)
        return 2.99f-(Rail-p[0])*.13f;
    return -1.f;
}
inline bool body(const Vec &p,float reach,float halfHeight) {
    // Deck, low service side and enclosed bunk. Leave the dry standing strip
    // outside the counter and the approach to Una's feet fully open.
    return p[0]+reach>.12f && p[0]-reach<2.17f && p[1]+reach>-3.76f && p[1]-reach<-.77f &&
           p[2]+halfHeight>.98f && p[2]-halfHeight<1.72f;
}
}
