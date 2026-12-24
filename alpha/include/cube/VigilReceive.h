#pragma once
#include "cube/SkillTreeWorld.h"
#include "cube/ArenaGames.h"
#include "cube/NovaPostDamage.h"
#include "cube/Venom.h"
#include <algorithm>
#include <cmath>

namespace cube::vigil {
// The receiving player's part of Nova's health path, after ownership,
// parry, block, dodge and mana checks. Only this peer spends its HP.
// Keep observer notifications ahead of the campaign's display clamp.
inline void receiveHealth(World &world,Creature &player,HitPacket &hit,ServerUpdates &updates) {
    auto &e=player.m_entityData;
    if(!(e.hp>0.f)) {
        // The host may already have sent the next simultaneous tick when
        // the first one killed us. No second wound belongs on screen.
        if(world.m_vigil && !hit.attackerId && venom::tick(hit) &&
           hit.hitType==HitTypeDamage && hit.damage>0.f)hit.damage=0.f;
        return;
    }
    if(hit.damage>0.f && !smoke_cover::hidden(player)) {
        const float loss=hit.damage*.25f;
        player.m_stealth-=loss/std::pow(2.f,(e.level-1)*.25f);
        if(player.m_stealth<0.f)player.m_stealth=0.f;
    }
    if(hit.stunTime>0)e.stunTime=(std::max)(hit.stunTime,e.stunTime);
    const float hpBefore=e.hp;
    skill_tree::received(world,player,hit,&updates);
    e.hp-=hit.damage;
    arena::spare(player);
    if(e.hp<0.f)e.hp=0.f;
    if(e.hp>player.maxHP())e.hp=player.maxHP();
    nova::damageApplied(world,player,hit,hpBefore);
    if(world.m_vigil && hit.hitType==HitTypeDamage && hit.damage>0.f)
        hit.damage=(std::max)(0.f,hpBefore-e.hp);
}
} // namespace cube::vigil
