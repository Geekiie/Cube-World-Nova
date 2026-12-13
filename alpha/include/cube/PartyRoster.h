#pragma once
#include "cube/TownGuild.h"
#include "cube/World.h"
#include "cube/Creature.h"
#include <vector>
namespace cube::party_roster {
inline std::vector<Creature*> members(World &world,Creature *self) {
    std::vector<Creature*> list;
    for(auto &row:world.m_creatures) {
        auto *c=row.second;
        if(c && c!=self && c->m_entityData.hostilityType==HostilityPlayer)list.push_back(c);
    }
    for(auto &row:world.m_creatures) {
        auto *c=row.second;
        if(!c || c==self || c->m_entityData.hp<=0)continue;
        auto &e=c->m_entityData;
        if(!e.ownerId || !((e.hostilityType==HostilityPet && guild::contractedId(c->m_id)) ||
            (e.hostilityType==HostilityFriendlyNpc && (c->m_id>>56)==0x71)))continue;
        auto *owner=world.creatureByID(e.ownerId);
        if(owner && owner->m_entityData.hostilityType==HostilityPlayer)list.push_back(c);
    }
    return list;
}
inline int columns(int width) {return (std::max)(1,(width-470)/220);}
}
