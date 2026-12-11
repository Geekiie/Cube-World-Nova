#pragma once
#include <algorithm>

namespace cube::wollay {
constexpr int fortressWraith=0x51540106;
// The active seal is a floor object. Compare a complete authority step so that
// a slow join or uneven simulation interval cannot skip the physical ward.
inline bool crossesSun(float oldX,float oldY,float oldZ,float x,float y,float z) {
    float dx=x-oldX,dy=y-oldY,dz=z-oldZ;
    float length=dx*dx+dy*dy+dz*dz;
    float k=length>0.f?std::clamp(-(oldX*dx+oldY*dy+oldZ*dz)/length,0.f,1.f):0.f;
    float cx=oldX+k*dx,cy=oldY+k*dy,cz=oldZ+k*dz;
    return cx*cx+cy*cy+cz*cz<12.f;
}
inline float wraithReach(float distance) {
    const float t=std::clamp((7.f-distance)/4.7f,0.f,1.f);
    return t*t*(3.f-2.f*t);
}
}
