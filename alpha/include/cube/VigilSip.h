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
// The host spends a charge once. The local drinker consumes that receipt on
// the same ability clock as a regular potion. Repeated frames cannot pay out
// twice and a cancelled swallow cannot be resumed with another item.
inline bool advanceSip(const Creature::EntityData &e,int &remaining,int id,int &before) {
    if(remaining<=0)return false;
    const bool blue=id==goods::Azure;
    if((!blue && id!=goods::Cordial) || e.hp<=0 || e.stunTime>0 || e.rollTime>0 ||
       e.currentAbility!=AbilityDrink || !flask(e.actionItem,blue)) {
        remaining=0;
        return false;
    }
    const int duration=e.actionItem.cooldown();
    before=duration-remaining;
    if(e.timeSinceAbility<before) {
        remaining=0;
        return false;
    }
    remaining=(std::max)(0,duration-e.timeSinceAbility);
    return true;
}
// Whole-bottle totals, before the normal potion bonuses and 200 ms shares.
// Azure replaces the mana potion's dose and must not grant its extra HP.
struct FlaskDose { float hp,mp; };
inline FlaskDose flaskDose(bool blue,unsigned strength,float maxHP) {
    strength=(std::min)(10u,strength);
    return blue ? FlaskDose{0.f,.70f+.03f*strength} :
                  FlaskDose{maxHP*(.46f+.033f*strength),0.f};
}
}
