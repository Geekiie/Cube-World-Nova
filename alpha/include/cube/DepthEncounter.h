#pragma once
#include "cube/DungeonBossRuntime.h"

namespace cube::depth_encounter {
// Deepway actors keep their native model, including Alpha boss species.
// A role is available on every peer even when the species name is empty.
// The tower uses a different summon subtag for its regular occupants.
// RealmLife also assigns scaled trolls and golems to ordinary patrols.
inline constexpr int RealmGuard=0x524c0001;
inline bool managed(int tag)
{
    return town_depths::combatActor(tag) || tag==town_depths::SummonMark || tag==RealmGuard;
}

inline bool boss(const Creature::EntityData &e)
{
    const int tag=e.questZone[2];
    if(town_depths::townSentinel(tag))return true;
    if(!town_depths::wildResident(tag) || (tag&255)!=town_depths::Wanderer || !e.name[0])return false;
    // Only a designated point of interest may draw a tier-two champion.
    // The synchronized 15-character body key and race survive localization.
    const auto *body=dungeon_bosses::bodyOf(e.questZone,e.race,e.name);
    return body && body->tier==2;
}

inline bool bossScore(Creature &c)
{
    const auto &e=c.m_entityData;
    return c.isBoss() || (!managed(e.questZone[2]) && (e.appearance.appearanceFlags & (1<<AppearanceFlagTinted)));
}

// Keep tier-two bodies exclusive to champion posts. Retain the original pick
// when possible so other duties and the authored Glowworm weighting survive.
inline const dungeon_bosses::Body *packFoe(int look,int slot,int n)
{
    namespace d=dungeon_bosses;
    const auto *original=d::foeFor(look,slot,n);
    if(!original || original->tier<2)return original;
    const auto *biome=d::biomeOf(look);
    const d::Body *fallback=nullptr;
    for(int i=0;i<biome->foeCount;++i) {
        const auto &body=d::foes[biome->foeFirst+i];
        if(body.tier>=2)continue;
        if(d::fills(slot,body.role))return &body;
        if(!fallback && body.tier==0)fallback=&body;
    }
    return fallback;
}

// Rotate through the common inhabitants only. Elite leads remain a deliberate
// choice for guarded, late or otherwise dangerous packs.
inline const dungeon_bosses::Body *commonLead(const dungeon_bosses::Biome &biome,unsigned index)
{
    const auto *start=dungeon_bosses::foes+biome.foeFirst;
    unsigned count=0;
    for(int i=0;i<biome.foeCount;++i)if(start[i].tier==0)++count;
    if(!count)return nullptr;
    index%=count;
    for(int i=0;i<biome.foeCount;++i)
        if(start[i].tier==0 && index--==0)return start+i;
    return nullptr;
}
}
