#pragma once
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/VigilGoods.h"
#include <algorithm>

namespace cube::vigil {
inline bool flask(const Item &item,bool blue) {
    return item.category==ItemCategoryConsumable &&
           item.id==(blue?ConsumableManaPotion:ConsumableLifePotion) &&
           item.modifier==(blue?0x56474632u:0x56474631u);
}
// Each authorized drink has one swallow. A cancelled action cannot use
// the remainder of its countdown on the next potion, or another traveler.
inline bool sip(Creature &p,int ms,int &remaining,int id,unsigned strength) {
    if(remaining<=0)return false;
    auto &e=p.m_entityData;
    const bool blue=id==goods::Ashen;
    if((!blue && id!=goods::Estus) || e.hp<=0 || e.stunTime>0 || e.rollTime>0 ||
       e.currentAbility!=AbilityDrink || !flask(e.actionItem,blue)) {
        remaining=0;
        return false;
    }
    if(ms<=0)return false;
    remaining=(std::max)(0,remaining-ms);
    if(remaining)return false;
    strength=(std::min)(10u,strength);
    if(blue)e.mp=(std::min)(1.f,e.mp+.70f+.03f*strength);
    else e.hp=(std::min)(p.maxHP(),e.hp+p.maxHP()*(.46f+.033f*strength));
    return true;
}
}
