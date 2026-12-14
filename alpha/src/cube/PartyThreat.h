#pragma once
#include "cube/World.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"

namespace cube::boss_hud {
// Bit 15 in the replicated appearance word is a display hint. Only the
// outgoing copy receives it. No protocol, AI targeting or save changes.
constexpr unsigned short partyThreat = 1u << 15;
inline bool playerSide(World &w,Creature *actor) {
    if (!actor) return false;
    const auto &e=actor->m_entityData;
    if(e.hostilityType==HostilityPlayer)return e.hp>0;
    if(!e.ownerId || (e.hostilityType!=HostilityPet && e.hostilityType!=HostilityFriendlyNpc))return false;
    const auto *owner=w.creatureByID(e.ownerId);
    return owner && owner->m_entityData.hostilityType==HostilityPlayer && owner->m_entityData.hp>0;
}
inline bool engaged(World &w,Creature &enemy) {
    if(enemy.m_entityData.hostilityType!=HostilityEnemy || enemy.m_entityData.hp<=0)return false;
    for(const auto &threat:enemy.m_aggro)
        if(threat.second>0.f && playerSide(w,w.creatureByID(threat.first)))return true;
    return false;
}
inline void snapshot(World &w,Creature &actor,Creature::EntityData &copy) {
    copy=actor.m_entityData;
    if(copy.hostilityType!=HostilityEnemy)return;
    copy.appearance.appearanceFlags &= ~partyThreat;
    if(engaged(w,actor))copy.appearance.appearanceFlags |= partyThreat;
}
}
