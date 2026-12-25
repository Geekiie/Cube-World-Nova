#pragma once
#include "cube/Creature.h"
#include "cube/RaceIds.h"
#include "cube/VigilCombatPlan.h"
#include "cube/VigilRoster.h"
#include "cube/World.h"
#include <algorithm>
#include <cmath>
#ifndef CUBE_SERVER
#include "cube/Sprite.h"
#include "cube/BodyVoxelPose.h"
#endif

namespace cube::vigil::head {
using V=plasma::Vector<3,float>;
using P=plasma::Vector<3,Fixed>;
inline bool wyvern(const World &w,const Creature &c) {
    const int t=c.m_entityData.questZone[2];
    return w.m_vigil && marked(t) && kind(t)==47;
}
// Attached companions share locomotion. Pose and projectile tests must
// agree on their offset in the local frame, before the model is scaled.
inline V perch(const Creature &c) {
    const auto &e=c.m_entityData;
    const int actor=kind(e.questZone[2]);
    if(actor==19 && e.speechExpression==1)return V(0,-4.8f,9.2f-.5f*e.appearance.size[2]);
    if(actor==169 && e.speechExpression>=2)return V(0,-1.25f,4.38f-.5f*e.appearance.size[2]);
    return V(0,0,0);
}
inline P center(const Creature &c,bool drawn=false) {
    const auto &e=c.m_entityData;
    const auto local=perch(c);
    if(!local[2])return e.position;
    const float yaw=(drawn?c.m_drawnRotation[2]:e.rotation[2])*.01745329252f;
    return e.position+P(V(-std::sin(yaw)*local[1],std::cos(yaw)*local[1],local[2]));
}
inline bool specialRig(const World &w,const Creature &c) {
    const auto &e=c.m_entityData;
    if(!w.m_vigil || !marked(e.questZone[2]))return false;
    return (e.race==RaceDragon && foe(e.questZone[2])) ||
        (kind(e.questZone[2])==169 && e.speechExpression>=2);
}
// Only the ridge dragon uses the native long tail volume. A custom
// drake's socket is measured in the same 11.2-unit frame as its skull.
struct Reach {
    P cheek,snout,throat;
    float unit;
    explicit Reach(const Creature &c,bool drawn=false) {
        const auto &e=c.m_entityData;
        unit=e.appearance.size[0]/11.2f;
        const float yaw=(drawn?c.m_drawnRotation[2]:e.rotation[2])*.01745329252f;
        float ahead=e.appearance.headPosition[1],up=e.appearance.headPosition[2],turn=0.f;
        const float progress=e.interactionState/160.f;
        const float load=(std::min)(1.f,progress*1.6f);
        const float hit=(std::max)(0.f,1.f-std::abs(progress-1.f)*3.35f);
        const auto pose=Pose(e.buildingModel);
        if(pose==Pose::Breath) {
            ahead+=.1f*load+1.6f*hit;
            up+=1.1f*load-2.35f*hit;
            turn=-.4f*hit;
        } else if(e.xp==fight::Bite && pose!=Pose::Idle)ahead+=2.1f*hit;
        const auto socket=center(c,drawn)+P(V(-std::sin(yaw),std::cos(yaw),0.f)*((std::min)(5.f,ahead)*unit));
        const V face(-std::sin(yaw+turn),std::cos(yaw+turn),0.f);
        cheek=socket+P((face*(ahead-5.f)+V(0,0,up))*unit);
        snout=cheek+P(face*(4.85f*unit));
        throat=socket+P(0,0,1.5f*unit);
    }
    bool touches(World &w,const P &point,float radius) const {
        auto part=[&](const P &pos,float size) {
            const float reach=radius+unit*size;
            return V(pos-point).squaredLength()<=reach*reach && w.inRange(point,pos,true,reach+.02f);
        };
        return part(cheek,4.35f) || part(snout,3.15f) || part(throat,3.55f);
    }
};
// Use only the rotated body for this rig. The overworld dragon's long
// forward/tail volumes would accept arrows well beyond the visible snout.
inline bool torso(const Creature &c,const P &at,float radius,bool drawn=false) {
    const auto &e=c.m_entityData;
    const auto &size=e.appearance.size;
    const V d(at-center(c,drawn));
    const float yaw=(drawn?c.m_drawnRotation[2]:e.rotation[2])*.01745329252f;
    const float ca=std::cos(yaw),sa=std::sin(yaw);
    return std::abs(d[0]*ca+d[1]*sa)<size[0]*.5f+radius &&
           std::abs(-d[0]*sa+d[1]*ca)<size[1]*.5f+radius &&
           std::abs(d[2])<size[2]*.5f+radius;
}
inline bool contact(World &w,const Creature &c,const P &p,float radius) {
    return c.m_entityData.race==RaceDragon && specialRig(w,c) && Reach(c,w.m_client).touches(w,p,radius);
}
inline bool visible(World &w,const Creature &c,const P &from,float reach=95.f) {
    if(!wyvern(w,c))return false;
    const Reach r(c,w.m_client);
    return w.inRange(from,r.cheek,true,reach) || w.inRange(from,r.snout,true,reach);
}

#ifdef CUBE_SERVER
// The disposable host can observe the actual native collision substep.
// The pointer stays null on a listening server.
struct ShotTrace {
    long long source=0,target=0;
    P impact{};
    int ms=0;
    bool skull=false,body=false;
    int samples=0,blockedMs=0;
    bool solid=false;
    float firstStride=0.f,firstSweep=0.f,firstBack=0.f,legacyRange=0.f,legacyBack=0.f;
};
inline thread_local ShotTrace *watch=nullptr;
#endif

// Clip in the piece's authored voxel coordinates, then visit exactly the
// cells crossed by the segment. Empty gaps between feathers or between
// the legs of a giant leave a clear camera, even inside a large rig.
template<class Solid>
inline bool occupied(const V &eye,const V &end,int width,int depth,int height,Solid solid) {
    const V d=end-eye;
    const int n[]{width,depth,height};
    float lo=0.f,hi=1.f;
    if(!(d.squaredLength()>1e-8f))return false;
    for(int axis=0;axis<3;++axis) {
        if(n[axis]<=0 || !std::isfinite(d[axis]) || !std::isfinite(eye[axis]))return false;
        if(std::abs(d[axis])<1e-6f) {
            if(eye[axis]<0.f || eye[axis]>=n[axis])return false;
            continue;
        }
        const float a=-eye[axis]/d[axis],b=(n[axis]-eye[axis])/d[axis];
        lo=(std::max)(lo,(std::min)(a,b));
        hi=(std::min)(hi,(std::max)(a,b));
        if(hi<=lo)return false;
    }
    int pos[3],step[3];
    float next[3],stride[3];
    for(int axis=0;axis<3;++axis) {
        pos[axis]=int(std::clamp(eye[axis]+lo*d[axis],0.f,float(n[axis]-1)));
        step[axis]=d[axis]<0.f?-1:1;
        const float edge=float(pos[axis]+int(step[axis]>0));
        if(std::abs(d[axis])<1e-6f)next[axis]=stride[axis]=2.f;
        else {
            next[axis]=(edge-eye[axis])/d[axis];
            stride[axis]=std::abs(1.f/d[axis]);
        }
    }
    for(;;) {
        const float edge=(std::min)({next[0],next[1],next[2]});
        if(edge>lo && solid(pos[0],pos[1],pos[2]))return true;
        if(edge>=hi)return false;
        for(int axis=0;axis<3;++axis)if(next[axis]<=edge) {
            pos[axis]+=step[axis];
            if(pos[axis]<0 || pos[axis]>=n[axis])return false;
            next[axis]+=stride[axis];
        }
        lo=edge;
    }
}
inline float opacity(unsigned mask) {
    if(mask&1u)return .26f;
    const int hits=int((mask>>1)&1)+int((mask>>2)&1)+int((mask>>3)&1)+int((mask>>4)&1);
    return hits>=3?.28f:hits==2?.45f:hits==1?.69f:1.f;
}
#ifndef CUBE_SERVER
// Use the last submitted pose, in the capture's own precision frame.
// Stop at the front of the traveler. A foe beyond the focus stays solid.
// This affects only opacity. Camera boom, body collision and aim are unchanged.
inline float foreground(const P &camera,const Creature &hero,const Creature &actor) {
    const auto &e=actor.m_entityData;
    const auto &size=e.appearance.size;
    const auto &rig=actor.m_animationState.m_bodyVoxels;
    if(rig.parts.empty() || e.hp<=0.f || e.hostilityType!=HostilityEnemy ||
       (size[0]<2.1f && size[2]<3.4f) || !foe(e.questZone[2]))return 1.f;
    const V toHero(hero.m_drawnPosition-camera);
    const float boom=toHero.length();
    const float reach=boom+size[0]*4.f+6.f;
    if(!(boom>.85f) || V(actor.m_drawnPosition-hero.m_drawnPosition).squaredLength()>reach*reach)return 1.f;
    const auto &body=hero.m_entityData.appearance.size;
    const V eye(float(camera[0]+rig.originX),float(camera[1]+rig.originY),float(camera[2]));
    const V aim=eye+toHero*(1.f-(std::min)(body[0]*.45f,boom*.34f)/boom);
    V side(toHero[1],-toHero[0],0.f);
    if(side.squaredLength()<.001f)side=V(1.f,0.f,0.f);
    side.normalize();side*=body[0]*.31f;
    const V targets[]{aim,aim+V(0.f,0.f,.29f*body[2]),aim-V(0.f,0.f,.23f*body[2]),
                      aim+side,aim-side};
    unsigned mask=0;
    for(const auto &part:rig.parts) {
        auto *sprite=part.sprite;
        if(!sprite || !sprite->m_voxels)continue;
        auto inverse=part.transform;
        if(!inverse.invert())continue;
        const V begin=inverse*eye;
        for(int ray=0;ray<5;++ray) {
            if(mask&(1u<<ray))continue;
            if(occupied(begin,inverse*targets[ray],sprite->sizeX(),sprite->sizeY(),sprite->sizeZ(),
                        [&](int x,int y,int z){return !sprite->isEmpty(&sprite->voxel(x,y,z),false);})) {
                mask|=1u<<ray;
                if(!ray)return opacity(mask);
            }
        }
    }
    return opacity(mask);
}
#endif
}
