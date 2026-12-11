#pragma once
#include "cube/Zone.h"
#include <algorithm>
#include <cmath>

namespace cube::door_ray {
using Point=plasma::Vector<3,Fixed>;
using Direction=plasma::Vector<3,float>;
struct Volume {Point center;Direction half;};

inline bool stops(const Zone::Object &o,bool includeDoors) {
    return o.active && ((includeDoors && (o.type==StaticObjectDoor || o.type==StaticObjectBigDoor)) ||
           o.type==StaticObjectCastleWindow || o.type==StaticObjectWindow ||
           o.type==StaticObjectGate || o.type==StaticObjectStompTrap);
}
inline Volume volume(const Zone::Object &o) {
    Volume v{o.position,o.size*.5f};
    if(o.rotation%2)std::swap(v.half[0],v.half[1]);
    v.center[2]+=Fixed(v.half[2]);
    return v;
}
inline float intercept(const Volume &v,const Point &from,const Direction &direction,float limit) {
    const Direction offset(v.center-from);
    float entry=0.f,exit=limit;
    for(int axis=0;axis<3;++axis) {
        if(std::abs(direction[axis])<.000001f) {
            if(std::abs(offset[axis])>v.half[axis])return limit;
        } else {
            float a=(offset[axis]-v.half[axis])/direction[axis];
            float b=(offset[axis]+v.half[axis])/direction[axis];
            if(a>b)std::swap(a,b);
            entry=(std::max)(entry,a);exit=(std::min)(exit,b);
            if(entry>exit)return limit;
        }
    }
    return entry;
}
}
