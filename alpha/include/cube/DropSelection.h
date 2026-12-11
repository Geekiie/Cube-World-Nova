#pragma once
#include "cube/Creature.h"
#include "cube/Interaction.h"
#include "cube/Zone.h"

namespace cube::drop_selection {
// The packet already carries the item and its key. This mark distinguishes equal pieces on different floors.
inline short mark(const Zone::ZoneItem &drop) {
    unsigned h=2166136261u;
    for(int i=0;i<3;++i) {
        const auto coordinate=static_cast<unsigned long long>(drop.position[i].raw);
        h=(h^unsigned(coordinate))*16777619u;
        h=(h^unsigned(coordinate>>32))*16777619u;
    }
    return short(2+(h%32765u));
}
inline bool offer(Creature &p,const Zone::ZoneItem &drop) {
    return drop.hiddenTimeRemaining<=0 && drop.availableTo(p.m_id,p.m_entityData.name) &&
           p.canUseFormula(drop.item) && p.canTakeItem(drop.item);
}
inline int resolve(const Zone &z,const Interaction &a) {
    const int slot=a.position[2],stamp=static_cast<unsigned short>(a.unused12a)&0x7fff;
    if(slot<0)return -1;
    auto matches=[&](const Zone::ZoneItem &drop) {
        return a.pickupKey==drop.pickupKey() && a.item==drop.item && (stamp==1 || stamp==mark(drop));
    };
    if(slot<int(z.m_items.size()) && matches(z.m_items[slot]))return slot;
    // An older request only specified its slot. A new request may follow a uniquely identified piece.
    if(stamp<2)return -1;
    int found=-1;
    for(int i=0;i<int(z.m_items.size());++i)if(matches(z.m_items[i])) {
        if(found>=0)return -1;
        found=i;
    }
    return found;
}
}
