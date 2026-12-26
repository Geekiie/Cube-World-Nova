#pragma once
#include "cube/CreatureIds.h"
#include "cube/Fixed.h"
#include "cube/RaceIds.h"
#include <algorithm>
#include <cmath>

namespace cube::crab_strike {
// Only the large hostile blue shell uses these joints. Small shore crabs,
// friendly pets and player stabs retain their original motion and reach.
template<class Entity> inline bool large(const Entity &e) {
    return e.hostilityType==HostilityEnemy && e.race==RaceSeaCrab && e.appearance.size[0]>=2.4f;
}
inline bool jab(int a) {return a==AbilityLeftStab || a==AbilityRightStab;}

// Horizontal centre distance at which to plant the feet. The old pursuit
// stopped at twice the width, out beyond even a fully extended claw.
inline float approach(float width,float targetWidth) {
    return .96f*width+.40f*targetWidth;
}
struct Claw {
    float side,forward,z,radius,halfDepth;
    // Based on the same yaw convention as WorldUpdate's rotateZ and the tell.
    float dx(float fx,float fy)const{return forward*fx+side*fy;}
    float dy(float fx,float fy)const{return forward*fy-side*fx;}
    bool touches(float deltaZ,float targetHeight)const {
        return std::abs(deltaZ)<.5f*targetHeight+halfDepth;
    }
};
// The special snap uses both arms along its committed bearing. It and the
// basic jab share vertical clearance and line of sight at pincer height.
inline float depth(float width) {return (std::min)(.82f,.37f+.08f*width);}
inline float snapHeight(float height) {return 1.10f-height*.5f;}
template<class Entity> inline Claw snap(const Entity &e) {
    return {0.f,0.f,snapHeight(e.appearance.size[2]),0.f,depth(e.appearance.size[0])};
}
template<class World> inline bool clear(World &world,const Claw &claw,
        plasma::Vector<3,Fixed> origin,plasma::Vector<3,Fixed> target,float targetHeight,float range) {
    origin[2]+=Fixed(claw.z);
    const float delta=float(origin[2]-target[2]);
    if(!claw.touches(delta,targetHeight))return false;
    const float body=(std::max)(0.f,targetHeight*.5f-.12f);
    target[2]+=Fixed(std::clamp(delta,-body,body));
    return world.inRange(origin,target,true,range);
}
template<class Entity> inline Claw contact(const Entity &e,int a) {
    const auto &aim=e.attackRotation;
    const float width=e.appearance.size[0],half=.5f*e.appearance.size[2];
    // A player at the crab's feet takes a short inward pinch. On a step
    // follow the aimed torso within a narrow band above the crab's footing.
    const float fore=std::clamp(std::hypot(aim[0],aim[1]),.48f*width,.94f*width);
    const float height=std::clamp(half+aim[2],.72f,1.55f);
    return {(a==AbilityLeftStab?-.13f:.13f)*width,fore,height-half,
            .46f*width+.20f,depth(width)};
}

struct Motion {float draw,hit,recoil;};
inline Motion motion(float time,float windup,float strike,float duration) {
    const auto ease=[&](float a,float b) {
        const float t=std::clamp((time-a)/(std::max)(1.f,b-a),0.f,1.f);
        return t*t*(3.f-2.f*t);
    };
    // The native hit window is the last 100 ms before mid-strike, bounded
    // by anticipation. Hold the claw low through that entire interval.
    const float end=windup+.5f*strike,land=(std::max)(windup,end-100.f);
    const float drive=ease(land*.58f,land);
    const float release=ease(end,duration);
    return {ease(0.f,land*.55f)*(1.f-drive),drive*(1.f-release),4.f*release*(1.f-release)};
}
} // namespace cube::crab_strike
