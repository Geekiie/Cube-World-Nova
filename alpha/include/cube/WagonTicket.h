#pragma once
#include "cube/World.h"
#include "cube/TravelWays.h"
#include "cube/CreatureIds.h"

namespace cube::wagon_ticket {
enum Action { None,Board,Alight };
inline Action offered(World &w,Creature &p,const travelways::Ride &r) {
    const auto &e=p.m_entityData;
    if(e.hp<=0 || e.stunTime>0)return None;
    if(r.state==travelways::Riding)return (e.flags&travelways::WagonPassenger) && e.currentAbility==AbilitySit?Alight:None;
    if((r.state!=travelways::Waiting && r.state!=travelways::Halted) ||
       (e.flags&(1u<<CreatureFlagInWater)) || e.binaryToggles.gliding || e.currentAbility!=AbilityNone)return None;
    const double dx=double(e.position[0])-r.x,dy=double(e.position[1])-r.y;
    const float feet=float(e.position[2])-e.appearance.size[2]*.5f;
    if(std::abs(dx*r.hx+dy*r.hy)>3.9 || std::abs(dx*r.hy-dy*r.hx)>3.2 || feet<r.z-1.4f || feet>r.z+2.4f)return None;
    const plasma::Vector<3,Fixed> bench{Fixed(r.x),Fixed(r.y),Fixed(r.z+travelways::BenchTop+.35f)};
    if(!w.interactionLine(p.sightPosition(),bench,5.f))return None;
    for(const auto &entry:w.m_creatures) {
        auto *foe=entry.second;
        if(!foe || foe->m_entityData.hostilityType!=HostilityEnemy || foe->m_entityData.hp<=0)continue;
        if(plasma::Vector<3,float>(foe->m_entityData.position-bench).squaredLength()<14.f*14.f)return None;
    }
    return Board;
}
}
