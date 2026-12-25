#pragma once
#include "cube/PackHunt.h"
#include "cube/WollayEcology.h"
#include "cube/CombatBehavior.h"
#include "cube/World.h"
#include "cube/ServerUpdates.h"
#include "cube/FoeTactics.h"
#include "cube/TownDepths.h"
#include "cube/SmokeCover.h"
#include "cube/VigilRoster.h"
#include <array>

namespace cube::pack_hunt {
inline Rat dungeonRat(const Creature &c) {
    const auto &e=c.m_entityData;
    return e.hostilityType==HostilityEnemy && (e.race==RaceWolf || e.race==RaceBiter) &&
        (town_depths::combatActor(e.questZone[2]) || (e.questZone[2]&~255)==town_depths::SummonMark)
        ? rat(e.name) : Other;
}
inline bool neighbors(const Creature::EntityData &a,const Creature::EntityData &b) {
    const int first=a.questZone[2],second=b.questZone[2];
    if(town_depths::marked(first) || town_depths::marked(second))
        return town_depths::combatActor(first) && town_depths::wildResident(second) &&
            a.questZone[0]==b.questZone[0] && a.questZone[1]==b.questZone[1] &&
            town_depths::floorOf(first)==town_depths::floorOf(second);
    if(vigil::marked(first) || vigil::marked(second))
        return vigil::foe(first) && vigil::foe(second) && vigil::area(first)==vigil::area(second) &&
            !vigil::boss(second) && !vigil::invasion(second);
    return (second&~255)!=town_depths::SummonMark;
}
// A call is one wave. Send direct aggro updates rather than recursively
// invoking World::onAttack and pulling another group around every listener.
inline bool call(World &w,Creature &caller,Creature &quarry,ServerUpdates *out,int haste=0) {
    if(!out || w.m_client || !foe::targetable(caller))return false;
    const unsigned now=unsigned(w.getClock())|1u;
    if(!ready(now,caller.m_foe.packCall))return false;
    const auto &source=caller.m_entityData;
    Creature *target=&quarry;
    if(quarry.m_entityData.hostilityType==HostilityPet && quarry.m_entityData.ownerId)
        target=w.creatureByID(quarry.m_entityData.ownerId);
    if(!target || !foe::targetable(*target) || target->m_entityData.hostilityType!=HostilityPlayer ||
       target->m_awaitingField || target->m_combatAboveTravelers || smoke_cover::hidden(*target))return false;
    caller.m_foe.packCall=now;
    struct Ear {Creature *actor;float gap;};
    std::array<Ear,6> nearby{};
    unsigned count=0;
    for(const auto &entry:w.m_creatures) {
        auto *o=entry.second;
        if(!o || o==&caller || !foe::targetable(*o) || !ready(now,o->m_foe.packCall) ||
           o->m_opponentId)continue;
        const auto &b=o->m_entityData;
        if(b.hostilityType!=HostilityEnemy || b.ownerId || ecology::dormant(b.questZone[2]) ||
           (b.appearance.appearanceFlags&(1<<AppearanceFlagSummoned)))continue;
        const plasma::Vector<3,float> delta(b.position-source.position);
        const float gap=delta.squaredLength();
        if(!audible(delta[0],delta[1],delta[2],CallRadius) || (count==nearby.size() && gap>=nearby.back().gap))continue;
        if(!neighbors(source,b) || tell::bossLike(*o) || o->isPeaceful() || foe::disengaged(*o) ||
           std::any_of(o->m_aggro.begin(),o->m_aggro.end(),[](const auto &e){return e.first && e.second>0.f;}))continue;
        // Only the caller must be audible. The player can be out of
        // sight or behind the listener. No pull through a wall or floor.
        if(w.isHostile(o,&caller) || !w.isHostile(o,target) || town_depths::campTruce(w,o,target) ||
           w.ceilingBetween(b.position,target->m_entityData.position) ||
           !w.inRange(b.position,source.position,true,CallRadius+.25f))continue;
        if(const auto *track=o->m_playerPursuit.find(target->m_id);track && track->escaped)continue;
        if(count<nearby.size())++count;
        unsigned n=count-1;
        while(n && nearby[n-1].gap>gap){nearby[n]=nearby[n-1];--n;}
        nearby[n]={o,gap};
    }
    for(unsigned i=0;i<count;++i) {
        auto &o=*nearby[i].actor;
        auto &mind=o.m_foe;
        mind.packCall=now;
        mind.hasteMs=(std::max)(mind.hasteMs,haste);
        mind.focus=target->m_id;mind.focusLockMs=2600;
        o.clearPath();
        o.m_aggro[target->m_id]=1.f;
        o.m_playerPursuit.landed(target->m_id,unsigned(w.getClock()));
        out->aggro.push_back({o.m_id,target->m_id,1.f,0});
    }
    return true;
}
}
