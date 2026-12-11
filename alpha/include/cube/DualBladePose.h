#pragma once
#include "plasma/Vector.h"
#include <algorithm>
#include <cmath>

namespace cube { namespace dual_blades {
using V=plasma::Vector<3,float>;
enum Cut { Across, Diagonal, Thrust, Finish, Wheel, Flurry };
struct Wrist { V position, rotation; };
struct Frame { Wrist right,left; float torso,turn,step; };
inline float ease(float t) { t=(std::clamp)(t,0.f,1.f);return t*t*(3.f-2.f*t); }
inline Wrist blend(const Wrist &a,const Wrist &b,float t) {
    return {a.position+(b.position-a.position)*t,a.rotation+(b.rotation-a.rotation)*t};
}
// Forward from a low outside guard. +Z is the blade, +Y the cutting edge in the Alpha weapon mesh.
inline Wrist wrist(float side,float across,float ahead,float height,float yaw,float elevation) {
    return {{side*across,ahead,height},{0.f,side*(90.f-elevation),side*(90.f+yaw)}};
}
inline Frame sample(Cut cut,bool left,float time,float wind,float strike,float duration) {
    float charge=ease(time/(std::max)(1.f,wind));
    float slice=(std::clamp)((time-wind)/(std::max)(1.f,strike),0.f,1.f);
    float settle=ease((time-wind-strike)/(std::max)(1.f,duration-wind-strike));
    if(cut==Flurry && time>=wind && time<wind+strike) {
        // Three separate contacts. Each wrist returns by the end of its beat so the other can pass.
        const float beats=slice*3.f;const int n=(std::min)(2,int(beats));
        left=(n==1);
        const float t=beats-n;
        charge=n==0?1.f:ease(t/.22f);
        slice=n==0?ease(t/.64f):ease((t-.22f)/.44f);
        settle=ease((t-.66f)/.34f);
    } else if(cut==Flurry && time>=wind+strike)settle=1.f;
    const float side=left?-1.f:1.f;
    const Wrist ready=wrist(side,5.2f,3.3f,-2.8f,-22.f,3.f);
    const Wrist waiting=wrist(-side,5.2f,3.3f,-2.8f,-22.f,3.f);
    const bool point=cut==Thrust,falling=cut==Diagonal || cut==Finish;
    const Wrist drawn=wrist(side,point?4.3f:6.0f,point?2.8f:3.6f,falling?.2f:-2.4f,
                            point?-6.f:-70.f,falling?9.f:2.f);
    const Wrist through=wrist(side,point?3.2f:1.2f,point?9.4f:7.3f,falling?-3.6f:-2.0f,
                              point?2.f:56.f,falling?-9.f:-2.f);
    const Wrist guard=wrist(-side,5.8f,2.3f,-3.8f,-38.f,1.f);
    const float impact=ease(slice);
    const Wrist active=blend(blend(blend(ready,drawn,charge),through,impact),ready,settle);
    const Wrist spare=blend(waiting,guard,charge*(1.f-settle));
    const float torso=side*((-12.f*charge)*(1.f-impact)+18.f*impact)*(1.f-settle);
    const float turn=cut==Wheel?side*360.f*impact:0.f;
    return {left?spare:active,left?active:spare,torso,turn,impact*(1.f-settle)};
}
}}
