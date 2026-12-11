#pragma once

#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ScarThreshold.h"
#include "cube/CreatureIds.h"
#include <cmath>

namespace cube::wollay::ranger {
#define NOVA_RANGER_CAREGIVER_RETICLE 1
constexpr int Site=5, Restraint=1, Traveler=2, Healer=3;

// Keep the two distinct surfaces reached by the same interaction ray.
// Zero denotes a furnishing, which can obscure a body behind it.
struct ReticleHits {
    float firstDistance=-1.f, secondDistance=-1.f;
    long long first=0, second=0;

    void observe(float distance,long long creature) {
        if(distance<0.f)return;
        if(firstDistance<0.f || distance<firstDistance) {
            secondDistance=firstDistance;
            second=first;
            firstDistance=distance;
            first=creature;
        } else if(secondDistance<0.f || distance<secondDistance) {
            secondDistance=distance;
            second=creature;
        }
    }
};
constexpr int RopesCut=1, AnkleSet=2;
enum class Condition { Bound=1, Released, Carried, Healed };
constexpr int poseMode(Condition condition) { return 4+int(condition); }

inline bool standingPoint(World &world,const plasma::Vector<3,Fixed> &around,
                          plasma::Vector<3,Fixed> &result)
{
    constexpr int offsets[][2]={{2,0},{-2,0},{0,2},{0,-2},{2,2},{-2,-2},{2,-2},{-2,2}};
    const int x=int(around[0]),y=int(around[1]),base=int(around[2]);
    for(const auto &spot:offsets) {
        const int nx=x+spot[0],ny=y+spot[1];
        auto *zone=world.zone(nx/256,ny/256);
        if(!zone)continue;
        for(int dz:{0,1,-1,2,-2}) {
            const int z=base+dz;
            const auto &support=world.getBlock(nx,ny,z-1,zone);
            if(!support.isSolid() || support.blockType()==BlockTree || support.blockType()==BlockLeaves)continue;
            if(world.getBlock(nx,ny,z,zone).blockType()!=BlockAir ||
               world.getBlock(nx,ny,z+1,zone).blockType()!=BlockAir ||
               world.getBlock(nx,ny,z+2,zone).blockType()!=BlockAir)continue;
            result={Fixed(nx)+.5f,Fixed(ny)+.5f,Fixed(z)};
            return true;
        }
    }
    return false;
}

using Point=plasma::Vector<3,Fixed>;
using Direction=plasma::Vector<3,float>;
inline Direction facing(const Creature &carrier) {
    const float yaw=carrier.m_entityData.rotation[2]*.01745329252f;
    return {-std::sin(yaw),std::cos(yaw),0.f};
}
inline bool fittedStep(World &w,const Direction &ahead,const Point &sight,Creature &patient,const Point &source,bool toss,Point &result) {
    const auto &size=patient.m_entityData.appearance.size;
    const int px=toBlock(source[0]),py=toBlock(source[1]),base=toBlock(source[2]-Fixed(size[2]*.5f));
    float best=1000.f;bool found=false;
    for(int x=px-4;x<=px+4;++x)for(int y=py-4;y<=py+4;++y){
        if(x<0 || y<0 || x>=BlocksPerWorld || y>=BlocksPerWorld)continue;
        const Fixed cx=Fixed(x)+.5f,cy=Fixed(y)+.5f;
        const float dx=float(cx-source[0]),dy=float(cy-source[1]),radius=dx*dx+dy*dy;
        if(radius<2.f || radius>20.f || (toss && dx*ahead[0]+dy*ahead[1]<1.f))continue;
        auto *zone=w.zone(x/BlocksPerZone,y/BlocksPerZone);if(!zone)continue;
        for(int dz:{0,1,-1,2,-2}) {
            const int bed=base+dz;
            const auto &floor=w.getBlock(x,y,bed,zone);
            if(!floor.isSolid() || floor.blockType()==BlockTree || floor.blockType()==BlockLeaves)continue;
            const float wanted=toss?2.8f:2.f;
            const float tx=dx-wanted*ahead[0],ty=dy-wanted*ahead[1];
            const float score=tx*tx+ty*ty+.6f*std::abs(dz);
            if(score>=best)continue;
            Point place{cx,cy,Fixed(bed+1)+Fixed(size[2]*.5f+.045f)};
            if(w.getBlock(x,y,bed+1,zone).blockType()!=BlockAir ||
               w.getBlock(x,y,toBlock(place[2]+Fixed((std::max)(0.f,size[2]*.5f-.06f))),zone).blockType()!=BlockAir ||
               w.isBlocked(place,size,true) || !w.interactionLine(sight,place,9.f) ||
               scar_threshold::occupied(w,patient,place,size))continue;
            best=score;found=true;result=place;
        }
    }
    return found;
}
inline bool releasePlace(World &w,Creature &carrier,Creature &patient,const Point &source,bool toss,Point &result) {
    return fittedStep(w,facing(carrier),carrier.sightPosition(),patient,source,toss,result);
}
inline bool safelyStanding(World &w,Creature &p,const Point &by) {
    const auto &e=p.m_entityData;const int x=toBlock(e.position[0]),y=toBlock(e.position[1]);
    if(x<0 || x>=BlocksPerWorld || y<0 || y>=BlocksPerWorld)return false;
    auto *zone=w.zone(x/BlocksPerZone,y/BlocksPerZone);if(!zone)return false;
    const int bed=toBlock(e.position[2]-Fixed(e.appearance.size[2]*.5f+.10f));
    return w.getBlock(x,y,bed,zone).isSolid() && w.getBlock(x,y,bed+1,zone).blockType()==BlockAir &&
        !w.isBlocked(e.position,e.appearance.size,true) && w.interactionLine(by,e.position,7.f);
}
// An old saved spawn may still overlap its knot. Once freed, a dropped or
// thrown ranger stays where the carrier left him until the party comes back.
inline void settle(World &world,Creature &patient,Condition state,const Creature *anchor,bool bandaged=false)
{
    if(world.m_client || patient.m_entityData.hp<=0)return;
    auto &body=patient.m_entityData;
    if(state!=Condition::Healed && body.hp>patient.maxHP()*.58f)
        body.hp=patient.maxHP()*.58f;
    if(state==Condition::Healed && bandaged)body.hp=patient.maxHP();
    if(anchor) {
        const auto difference=plasma::Vector<3,float>(body.position-anchor->m_entityData.position);
        const auto &site=anchor->m_entityData.position;
        const float distance=difference.squaredLength();
        const bool needsPlace=(state==Condition::Bound && distance<2.25f) ||
            (state==Condition::Healed && (distance>25.f || distance<1.8f ||
             (std::abs(body.velocity[2])<.35f && !safelyStanding(world,patient,site))));
        Point destination;
        if(needsPlace && fittedStep(world,facing(*anchor),site,patient,site,false,destination)) {
            body.position=destination;
            body.velocity={0,0,0};body.acceleration={0,0,0};
        }
    }
    const int wanted=state==Condition::Bound || state==Condition::Carried ? AbilitySit : AbilityNone;
    if(body.currentAbility!=wanted) {
        body.currentAbility=static_cast<unsigned char>(wanted);
        body.timeSinceAbility=0;
    }
}

inline bool shoulder(World &w,Creature &carrier,Creature &patient) {
    auto &owner=carrier.m_entityData;auto &body=patient.m_entityData;
    if(w.m_client || &carrier==&patient || owner.hp<=0 || body.hp<=0 || carrier.m_awaitingField ||
       carrier.m_downState || owner.hostilityType!=HostilityPlayer)return false;
    const auto ahead=facing(carrier);
    const float shoulder=(std::min)(.4f,(std::max)(0.f,owner.appearance.size[0]*.26f));
    Point dest=owner.position+Point(Fixed(ahead[1]*shoulder),Fixed(-ahead[0]*shoulder),
        Fixed((std::max)(.7f,owner.appearance.size[2]*.5f+body.appearance.size[2]*.4f)));
    const auto delta=Direction(dest-body.position);
    const float length=delta.length();if(length>7.f)return false;
    const int slices=(std::max)(1,int(std::ceil(length/.45f)));
    for(int i=1;i<=slices;++i) {
        const auto at=i==slices?dest:body.position+Point(delta*(float(i)/slices));
        const int x=toBlock(at[0]),y=toBlock(at[1]);
        if(x<0 || y<0 || x>=BlocksPerWorld || y>=BlocksPerWorld || !w.zone(x/BlocksPerZone,y/BlocksPerZone) ||
           w.isBlocked(at,body.appearance.size,true))return false;
    }
    if(length>.05f && !w.interactionLine(body.position,dest,7.f))return false;
    body.position=dest;body.rotation[2]=owner.rotation[2];body.velocity={0,0,0};body.acceleration={0,0,0};
    settle(w,patient,Condition::Carried,nullptr);return true;
}
// A vanished carrier can no longer provide an origin. Start at the patient's last shoulder position.
inline bool recover(World &world,Creature &patient) {
    if(world.m_client || patient.m_entityData.hp<=0)return false;
    auto &e=patient.m_entityData;
    bool settled=safelyStanding(world,patient,e.position) && !scar_threshold::occupied(world,patient,e.position,e.appearance.size);
    if(!settled) {
        Point below=e.position;below[2]-=Fixed(2.3f);
        Point step;
        if(!fittedStep(world,facing(patient),patient.sightPosition(),patient,below,false,step))return false;
        e.position=step;
    }
    settle(world,patient,Condition::Released,nullptr);e.velocity={0,0,0};e.acceleration={0,0,0};
    return true;
}
// Offsets are in the original character's bone space. The seated base pose
// handles the knees and feet; these additions act only on the ranger's upper body.
template<class Frame>
inline void draw(Frame &frame,Condition state,double clock,double sinceHealing)
{
    const float breath=float(std::sin(clock*.0022));
    if(state==Condition::Bound) {
        frame.bodyRotation[0]+=11.f;frame.headRotation[0]+=7.f+1.3f*breath;
        frame.leftRotation[0]-=53.f;frame.rightRotation[0]-=48.f;
        frame.leftOffset[0]+=2.1f;frame.rightOffset[0]-=2.1f;
        frame.leftOffset[1]+=1.f;frame.rightOffset[1]+=1.f;
    } else if(state==Condition::Released) {
        frame.bodyRotation[1]-=8.f;frame.bodyOffset[0]-=.42f;
        frame.rightRotation[0]-=26.f;frame.rightOffset[0]-=1.3f;
        frame.leftRotation[1]+=12.f+1.2f*breath;
    } else if(state==Condition::Carried) {
        frame.bodyRotation[0]+=19.f;frame.headRotation[1]-=16.f;
        frame.leftRotation[0]-=66.f;frame.rightRotation[0]-=73.f;
        frame.leftOffset[1]+=2.1f;frame.rightOffset[1]+=2.4f;
    } else if(sinceHealing>=0 && sinceHealing<2800) {
        const float lift=float(std::sin(3.14159265*sinceHealing/2800));
        frame.rightRotation[0]-=87.f*lift;frame.rightOffset[2]+=4.f*lift;
        frame.rightOffset[0]-=1.4f*lift;frame.headRotation[0]-=7.f*lift;
    }
}
}
