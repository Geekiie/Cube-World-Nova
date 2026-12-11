#pragma once
#include <algorithm>
#include <cmath>

namespace cube { namespace legends { namespace sounding {
constexpr float BodyHeight=3.9f;
constexpr float WarningSeconds=2.65f;
constexpr float StrokeSeconds=.95f;
constexpr float DiveSeconds=3.8f;
constexpr float RestSeconds=42.f;

inline float ease(float t) {
    t=(std::max)(0.f,(std::min)(1.f,t));
    return t*t*(3.f-2.f*t);
}
inline bool swept(float x,float y,float z,float stepX,float stepY) {
    if(z< -1.35f || z>3.9f)return false;
    const float stride=stepX*stepX+stepY*stepY;
    const float t=stride>.0001f?(std::max)(0.f,(std::min)(1.f,(x*stepX+y*stepY)/stride)):0.f;
    x-=t*stepX;y-=t*stepY;
    return x*x+y*y<=2.45f*2.45f;
}
} } }
