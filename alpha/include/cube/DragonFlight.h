#pragma once
#include "cube/World.h"
#include "cube/CreatureIds.h"
#include "cube/WorldDimensions.h"
#include "cube/WollayLegendRoute.h"
#include <algorithm>
#include <cmath>

namespace cube::ridge_dragon {
using V=plasma::Vector<3,float>;
using P=plasma::Vector<3,Fixed>;
constexpr float radians=.01745329252f,degrees=57.29577951f;
inline float smooth(float x) {x=(std::clamp)(x,0.f,1.f);return x*x*(3.f-2.f*x);}
inline float cycle(unsigned time,long long id,int milliseconds) {
    const unsigned span=unsigned(milliseconds)*10u;
    return float((time+unsigned(id&1023)*10u)%span)*6.28318531f/float(span);
}
inline bool crosses(unsigned time,long long id,unsigned elapsedMs,unsigned periodMs,unsigned phaseMs) {
    const unsigned span=periodMs*10u;
    const unsigned now=(time+unsigned(id&1023)*10u+span-phaseMs*10u)%span;
    return now < (std::min)(span,elapsedMs*10u);
}
inline V yaw(V p,float angle) {
    const float c=std::cos(angle*radians),s=std::sin(angle*radians);
    return {c*p[0]-s*p[1],s*p[0]+c*p[1],p[2]};
}
inline V direction(float face,float tilt) {
    const float c=std::cos(tilt*radians);
    return {-std::sin(face*radians)*c,std::cos(face*radians)*c,std::sin(tilt*radians)};
}
inline float support(World &w,const P &at,float scale) {
    const int x=int(at[0]),y=int(at[1]);
    auto *zone=w.zone(x/BlocksPerZone,y/BlocksPerZone);
    if(!zone)return -100000.f;
    const int top=int(std::floor(float(at[2])+.9f*scale+.25f));
    const int low=int(std::floor(float(at[2])-5.1f*scale));
    for(int h=top;h>=low;--h)
        if(w.getBlock(x,y,h,zone).isSolid())return float(h+1);
    return -100000.f;
}
struct Pose {
    P feet;
    float scale=1,heading=0,air=0,thrust=0,settle=0,breath=0,beat=0,stride=0,walk=0;
    float bank=0,pitch=0,chestHeight=0,look=0,headPitch=0,strike=0;
    V collar,skull,nose,tailBase,tailBend,tailJoint,tailTip;
    V body(float x,float y,float z) const {
        const float b=bank*radians,p=pitch*radians;
        const float x1=std::cos(b)*x+std::sin(b)*z,z1=-std::sin(b)*x+std::cos(b)*z;
        return {x1,std::cos(p)*y-std::sin(p)*z1,chestHeight+std::sin(p)*y+std::cos(p)*z1};
    }
    P world(V part) const {return feet+P(yaw(part*scale,heading));}
};
inline Pose pose(World &w,Creature &c,const P &center,float heading,const V &aim) {
    const auto &e=c.m_entityData;
    Pose p;
    p.scale=(std::max)(.18f,e.appearance.size[0]/2.8f);
    p.heading=heading;p.feet=center;p.feet[2]-=Fixed(e.appearance.size[2]*.5f);
    const float floor=support(w,p.feet,p.scale);
    const float gap=(float(p.feet[2])-floor)/p.scale;
    const bool wyrm=e.questZone[2]==(legends::Tag|legends::Dragon);
    float preparation=0.f;
#ifdef NOVA_DRAGON_AIR_WEIGHT
    if(wyrm)preparation=legends::dragonAirWeight(w.m_time);
#endif
    p.air=smooth((gap-.12f)/2.7f);
    p.thrust=(std::clamp)(e.velocity[2]/14.f,0.f,1.f)*(1.f-p.air);
    p.settle=(std::clamp)(-e.velocity[2]/8.f,0.f,1.f);
    p.air=(std::max)(p.air,.23f*(std::max)(preparation,p.thrust));
    p.breath=.5f+.5f*std::cos(cycle(w.m_time,c.m_id,5200));
    p.beat=cycle(w.m_time,c.m_id,1720);
    p.stride=cycle(w.m_time,c.m_id,1260);
    p.walk=(1.f-p.air)*smooth(std::hypot(e.velocity[0],e.velocity[1])/(4.f*p.scale));
    const V localVelocity=yaw(e.velocity,-heading);
    p.bank=wyrm?(std::clamp)(e.rotation[1],-24.f,24.f):p.air*(std::clamp)(-localVelocity[0]*2.4f,-24.f,24.f);
    const bool striking=e.currentAbility==AbilityFireball || e.currentAbility==AbilityBite || e.currentAbility==AbilityForwardRoll;
    if(striking) {
        const float t=(std::clamp)(float(e.timeSinceAbility)/(std::max)(280,c.attackDuration()),0.f,1.f);
        p.strike=std::sin(3.14159265f*t);
    }
    p.pitch=(std::clamp)(wyrm?e.rotation[0]:e.rotation[0]*.26f+e.velocity[2]*.68f,-20.f,24.f)+p.thrust*9.f;
    p.chestHeight=2.21f+.17f*p.breath+.28f*p.air-.25f*p.thrust+.07f*p.walk*std::cos(2*p.stride);
    if(e.hp<=0.f || e.stunTime>0) {
        p.chestHeight-=.70f;p.walk=0;p.thrust=0;p.bank=-12.f;
    }
    p.collar=p.body(0,2.15f,.12f);
    const V localAim=yaw(aim,-heading);
    const bool tracking=(striking || e.binaryToggles.faceAim) && localAim.squaredLength()>.0001f;
    p.look=tracking?(std::clamp)(std::atan2(-localAim[0],localAim[1])*degrees,-69.f,69.f):
        (wyrm?-18.f*(1.f-p.air):0.f)+p.bank*.48f;
    p.headPitch=tracking?(std::clamp)(std::atan2(localAim[2],std::hypot(localAim[0],localAim[1]))*degrees,-45.f,46.f):
        -13.f+17.f*p.air+3.f*p.breath;
    p.skull=p.collar+direction(p.look*.55f,17.f+p.headPitch*.48f)*(1.22f+.32f*p.strike);
    p.nose=p.skull+direction(p.look,p.headPitch)*2.96f;
    p.nose[2]-=.16f;
    p.tailBase=p.body(0,-2.14f,-.08f);
    const float curl=(wyrm?.95f:.31f)*(1.f-p.air)+.022f*p.bank;
    const float sway=std::sin(cycle(w.m_time,c.m_id,3440));
    p.tailBend=p.tailBase+V(.51f*curl+.16f*sway,-1.65f,-.20f);
    p.tailJoint=p.tailBend+V(.93f*curl+.23f*sway,-1.46f,-.22f+.23f*p.air);
    p.tailTip=p.tailJoint+V(1.69f*curl+.36f*sway,-2.08f,.18f+.42f*p.air);
    return p;
}
inline P muzzle(World &w,Creature &c) {
    const auto p=pose(w,c,c.m_entityData.position,c.m_entityData.rotation[2],c.m_entityData.attackRotation);
    return p.world(p.nose);
}
inline P castPoint(World &w,Creature &c) {
    const P from=c.m_entityData.position,to=muzzle(w,c);
    const V d(to-from);
    const int steps=(std::max)(1,int(std::ceil(std::sqrt(d.squaredLength())*3.f)));
    P last=from;
    for(int i=1;i<=steps;++i) {
        const P next=from+P(d*(float(i)/steps));
        if(w.getBlock(int(next[0]),int(next[1]),int(std::floor(float(next[2]))),nullptr).isSolid())break;
        last=next;
    }
    return last;
}
} // namespace cube::ridge_dragon
