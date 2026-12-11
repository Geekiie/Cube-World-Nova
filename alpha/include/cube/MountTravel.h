#pragma once
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/TownGuild.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include "cube/ParticleIds.h"
#include "cube/SkillIds.h"
#include "cube/ServerUpdates.h"
#include <algorithm>
#include <cmath>

namespace cube::mount_travel {
using Point=plasma::Vector<3,Fixed>;
inline bool companion(const Creature &rider,const Creature *pet) {
    if(!pet || pet->m_id!=rider.m_companionId || guild::contractedId(pet->m_id))return false;
    const auto &p=pet->m_entityData;
    const auto &r=rider.m_entityData;
    return r.hp>0.f && r.hostilityType==HostilityPlayer && p.hp>0.f && p.hostilityType==HostilityPet &&
           p.ownerId==rider.m_id && r.equipment.pet.category==ItemCategoryPet && r.equipment.pet.id==p.race;
}
inline bool mount(const Creature &rider,const Creature *pet) {
    return companion(rider,pet) && isPet(pet->m_entityData.race);
}
inline bool canSaddle(World &w,Creature &rider,Creature *pet) {
    const auto &r=rider.m_entityData;
    return mount(rider,pet) && rider.m_ridingStamina>0.f && r.skillLevels[SkillPetRiding]>0 &&
           !r.binaryToggles.climbing && !r.binaryToggles.gliding && r.stunTime<=0 &&
           r.currentAbility!=AbilityRidePet && w.interactionLine(rider.sightPosition(),pet->sightPosition(),6.f);
}
inline bool carries(const Creature *owner,const Creature &pet) {
    return owner && owner->m_entityData.currentAbility==AbilityRidePet && mount(*owner,&pet);
}
// Preserve Alpha's full-speed time cost. Sliding or pushing into a wall spends
// only the fraction of a normal stride that actually made it past collision.
inline float strideCost(const Point &from,const Point &to,float seconds,float speed,float talent) {
    if(seconds<=0.f || speed<=0.f)return 0.f;
    const float dx=float(to[0]-from[0]),dy=float(to[1]-from[1]);
    return (std::min)(seconds,std::sqrt(dx*dx+dy*dy)/speed)*.002f*(1.f-std::clamp(talent,0.f,.8f));
}
inline bool waterline(World &w,const Creature &pet,Point &lip) {
    const auto &e=pet.m_entityData;
    const auto &at=e.position;
    const float foot=float(at[2])-e.appearance.size[2]*.5f;
    float nearest=2.35f*2.35f;
    bool found=false;
    for(int x=int(at[0])-2;x<=int(at[0])+2;++x)for(int y=int(at[1])-2;y<=int(at[1])+2;++y) {
        if(x<0 || y<0 || !w.getField(x,y))continue;
        const float dx=float(Fixed(x)+.5f-at[0]),dy=float(Fixed(y)+.5f-at[1]);
        const float distance=dx*dx+dy*dy;
        if(distance>=nearest)continue;
        const int feet=int(std::floor(foot));
        for(int z=feet;z>=feet-2;--z) {
            if(std::abs(float(z+1)-foot)>1.35f || w.getBlock(x,y,z,nullptr).blockType()!=BlockWater ||
               w.getBlock(x,y,z+1,nullptr).blockType()!=BlockAir)continue;
            Point reach(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z+1)+.08f);
            if(!w.interactionLine(at,reach,4.f))continue;
            lip=reach;nearest=distance;found=true;break;
        }
    }
    return found;
}
inline void recover(World &w,Creature &rider,Creature &pet,bool wet,int ms,ServerUpdates *out) {
    auto &pause=pet.m_shoreDrinkMs;
    if(!companion(rider,&pet)){pause=0;return;}
    auto &r=rider.m_entityData;auto &e=pet.m_entityData;
    if(wet) {
        pause=0;rider.m_ridingStamina=(std::min)(1.f,rider.m_ridingStamina+ms*.00005f);return;
    }
    if(!w.m_livingGeography || ms<=0 || r.currentAbility==AbilityRidePet ||
       !(e.flags&(1u<<CreatureFlagOnGround)) || pet.m_opponentId || rider.m_opponentId ||
       pet.m_bondReturning || e.currentAbility!=AbilityNone || e.stunTime>0 ||
       e.velocity.squaredLength()>.28f || r.velocity.squaredLength()>.28f ||
       plasma::Vector<3,float>(r.position-e.position).squaredLength()>64.f) {pause=0;return;}
    if(pause<0 && rider.m_ridingStamina>=1.f)return;
    pause=(std::max)(0,pause)+(std::min)(ms,1000);
    if(pause<2400)return;
    pause-=2400;
    Point lip;
    if(!waterline(w,pet,lip))return;
    rider.m_ridingStamina=(std::min)(1.f,rider.m_ridingStamina+.12f);
    if(rider.m_ridingStamina>=1.f)pause=-1;
    if(w.m_client)return;
    const auto delta=plasma::Vector<3,float>(lip-e.position);
    e.rotation[2]=std::atan2(-delta[0],delta[1])*57.29578f;
    if(out) {
        ServerUpdates::ParticlePacket ripple;ripple.type=ParticleLitCube;ripple.position=lip;
        ripple.color={.54f,.78f,.86f,.58f};ripple.acceleration={0,0,-.33f};
        ripple.size=.075f;ripple.spread=.16f;ripple.count=2;out->particles.push_back(ripple);
    }
}
}
