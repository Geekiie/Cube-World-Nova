#pragma once
#include "cube/Fixed.h"
#include <algorithm>
#include <cmath>

#define WOLLAY_ROD_POSE 1
namespace cube { namespace angling {
using RodVector = plasma::Vector<3,float>;
enum RodFlags { ShowingRod=1, ReedPole=2, HasFish=4, PayOut=8, ReelIn=16, GlowBait=32, ShowingNet=64, MeshTug=128, SurfaceCork=256, DippedCork=512,
                Biting=1<<15 /* a fish has the bait, cork or not; bits 10-14 hold the cork's rise */ };
constexpr int Measuring=1<<16;
inline unsigned fishMark(long long id) {
    if(!id)return 0;
    const auto bits=static_cast<unsigned long long>(id);
    return 1u+unsigned((bits^(bits>>17)^(bits>>35))%32767u);
}
inline unsigned cueFish(int flags) {return unsigned(flags)>>17;}
struct RodCue {
    long long actor=0;
    int worldSeed=0,age=0,flags=0;
    RodVector aim{0,1,0};
    plasma::Vector<3,Fixed> lure{0,0,0};
    float strain=0;
};
// The original fixed-size rod packet carries the real bait point. Five spare
// flag bits hold the waterline's whole-block rise above that point.
inline float corkLift(const RodCue &cue) {
    if(!(cue.flags&SurfaceCork))return 0;
    const int surface=toBlock(cue.lure[2])+((cue.flags>>10)&31);
    return float(Fixed(surface)+Fixed(.03f)+Fixed((cue.flags&DippedCork)?-.20f:.05f)-cue.lure[2]);
}
inline RodVector bearing(const RodVector &aim,float fallback=0) {
    const float horizontal=std::hypot(aim[0],aim[1]);
    if(horizontal>.001f) return {aim[0]/horizontal,aim[1]/horizontal,0};
    return {-std::sin(fallback*.0174532925f),std::cos(fallback*.0174532925f),0};
}
#define WOLLAY_FLYING_NET 1
inline RodVector netReach(const RodVector &aim,bool trail,float tucked) {
    const float stretch=1.f-(std::clamp)(tucked,0.f,1.f);
    const float reach=.65f+stretch*(trail?5.f:2.85f);
    return bearing(aim)*reach+RodVector(0,0,-.65f+reach*(std::clamp)(aim[2],-.52f,.52f));
}
// The willow mouth is 2.66 blocks wide and 1.68 high. Include the Sky
// Fish's own half-width in the swept test; distances are relative to the
// previous centre so elevation and world-coordinate magnitude stay precise.
inline float sweptNetDistance(const RodVector &aim,const RodVector &motion,const RodVector &fish) {
    const auto forward=bearing(aim);
    const RodVector side(forward[1],-forward[0],0);
    auto mouth=[&](const RodVector &v){
        return RodVector(v.dot(side)/1.62f,v[2]/1.10f,v.dot(forward)/.70f);
    };
    const auto path=mouth(motion),position=mouth(fish);
    const float step=path.squaredLength();
    const float t=step>.0001f?std::clamp(position.dot(path)/step,0.f,1.f):0.f;
    return (position-path*t).squaredLength();
}
inline float netTuck(int elapsed) {
    return (std::clamp)(elapsed/700.f,0.f,1.f);
}
inline float rodYaw(const RodVector &aim,float fallback) {
    const auto forward=bearing(aim,fallback);
    return std::atan2(-forward[0],forward[1])*57.2957795f;
}
inline RodVector castingGrip(const RodVector &aim,float height) {
    const auto front=bearing(aim);
    const RodVector right(front[1],-front[0],0);
    return (front*.17f+right*.19f+RodVector(0,0,.13f))*height;
}
struct RodShape { RodVector butt,grip,ferrule,tip,side; };
inline RodShape rodShape(const RodVector &wrist,const RodCue &cue,float fallback=0) {
    const auto forward=bearing(cue.aim,fallback);
    const RodVector side(forward[1],-forward[0],0);
    const float sweep=(std::max)(0.f,1.f-cue.age/550.f);
    const float bend=std::clamp(cue.strain,0.f,1.35f);
    const float lift=.29f+.47f*cue.aim[2]+sweep*sweep*.95f+bend*.19f;
    RodVector axis=forward+RodVector(0,0,lift);
    axis.normalize();
    const float length=cue.flags&ReedPole?2.85f:2.08f;
    const auto tip=wrist+axis*length-RodVector(0,0,bend*.46f);
    return {wrist-axis*.33f,wrist,wrist+axis*(length*.64f)+RodVector(0,0,.07f+bend*.09f),tip,side};
}
// An exhausted fish can be drawn up over a quay on a short line. Reeling from
// a high cliff or across a wide bank still requires walking down to the water.
inline bool withinLandingReach(const RodVector &tipMinusFish,float line,bool reed) {
    if(tipMinusFish.squaredLength()<16.f) return true;
    const float height=tipMinusFish[2];
    return line<=3.5f && height>=0 && height<=(reed?6.25f:5.f) &&
           std::hypot(tipMinusFish[0],tipMinusFish[1])<2.8f;
}
inline RodVector lineAt(const RodShape &rod,const RodVector &water,const RodCue &cue,float t) {
    const float sag=(cue.flags&HasFish)?.14f:std::clamp(.10f+(water-rod.tip).length()*.028f,.1f,.8f);
    return rod.tip+(water-rod.tip)*t-RodVector(0,0,4.f*t*(1.f-t)*sag);
}
} }
