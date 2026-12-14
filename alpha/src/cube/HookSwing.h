#pragma once
#include <algorithm>
#include <cmath>

namespace cube::hook_swing {
constexpr unsigned Detach=32;
struct Rope {
    float length=0.f;
    // The ordinary movement pass already applied gravity. A slack line exerts
    // no force. When taut, remove only outward speed, retaining the swing.
    template<class Vec>
    void constrain(Vec to,Vec &v,float dt,bool reel) {
        const float d=to.length();
        if(!(d>.01f) || dt<=0.f)return;
        if(length<=0.f)length=d;
        to/=d;
        const float rate=reel?std::min(13.f,std::max(0.f,(length-1.f)/dt)):0.f;
        length-=rate*dt;
        const float radial=to.dot(v);
        const float error=d-length;
        const float needed=error<0.f?error/dt:rate+std::min(6.f,8.f*std::max(0.f,error-rate*dt));
        if(radial<needed)v+=to*(needed-radial);
    }
};
// Only the locally controlled traveler integrates the rope. Remote travelers
// already receive the resulting motion through their ordinary snapshots.
inline Rope rope;
inline bool winding=false;
inline int releasedMs=0;
}
