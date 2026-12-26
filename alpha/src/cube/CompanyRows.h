#pragma once
#include "CompassLayout.h"
#include "BuffTray.h"
#include "cube/PartyRoster.h"
namespace cube::party_roster {
struct Entry {Creature *actor;compass::Row seat;};
inline std::vector<Entry> layout(World &world,Creature *self,int width,int height) {
    auto list=members(world,self);
    std::vector<Entry> result;
    if(!self || list.empty())return result;
    const int first=world.creatureByID(self->m_companionId)?compass::petSeat(width).y+compass::PetBottom+43:163;
    height-=buff_tray::reserve;
    for(int i=0;i<int(list.size());++i) {
        auto *owner=list[i];
        result.push_back({owner,compass::party(height,i,int(list.size()),false,first)});
        if(owner->m_entityData.hostilityType!=HostilityPlayer)continue;
        auto *pet=world.creatureByID(owner->m_companionId);
        auto owned=[&](Creature *p) {
            return p && p->m_entityData.ownerId==owner->m_id &&
                   p->m_entityData.hostilityType==HostilityPet && !guild::contractedId(p->m_id);
        };
        if(!owned(pet)){
            pet=nullptr;
            for(auto &it:world.m_creatures)if(owned(it.second)){pet=it.second;break;}
        }
        if(pet)result.push_back({pet,compass::party(height,i,int(list.size()),true,first)});
    }
    return result;
}
}
