#pragma once
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/WollayGoods.h"

namespace cube { namespace pack_equipment {
// Primary and alternate clicks keep Alpha's hand selection. Consume the chosen
// stack before returning gear: that return may reuse the slot or grow its tab.
inline bool equip(Creature &wearer,ItemStack &stack,bool primary)
{
    if(stack.quantity<=0)return false;
    const Item item=stack.item;
    auto &body=wearer.m_entityData;
    auto &gear=body.equipment;
    Item *slot=nullptr,*clear=nullptr;
    switch(item.category) {
    case ItemCategoryWeapon: {
        const bool shield=item.id==WeaponShield || item.id==WeaponArrows;
        const bool bow=primary && (item.id==WeaponBow || item.id==WeaponCrossbow);
        const bool offHand=shield || bow || (!primary && !item.isTwoHanded());
        slot=offHand?&gear.weaponLeft:&gear.weaponRight;
        if(offHand && (bow || gear.weaponRight.isTwoHanded()))clear=&gear.weaponRight;
        if(!offHand && (item.isTwoHanded() || gear.weaponLeft.isTwoHanded()))clear=&gear.weaponLeft;
        break;
    }
    case ItemCategoryPetFood:
        if(item==gear.pet)return false;
        [[fallthrough]];
    case ItemCategoryPet: slot=&gear.pet;break;
    case ItemCategoryHeadgear:
        if(!wollay::fitsHead(item.id,body.race))return false;
        slot=&gear.head;break;
    case ItemCategoryChest: slot=&gear.chest;break;
    case ItemCategoryHands: slot=&gear.hands;break;
    case ItemCategoryFeet: slot=&gear.feet;break;
    case ItemCategoryShoulder: slot=&gear.shoulder;break;
    case ItemCategoryRing: slot=primary?&gear.ringRight:&gear.ringLeft;break;
    case ItemCategoryNeck: slot=&gear.neck;break;
    case ItemCategorySpecial: slot=&gear.special;body.currentAbility=AbilityNone;break;
    case ItemCategoryLamp: slot=&gear.lamp;break;
    default:return false;
    }
    stack.removeOne();
    if(clear){wearer.m_inventory.stowOne(*clear);*clear=Item();}
    wearer.m_inventory.stowOne(*slot);
    *slot=item;
    return true;
}
}}
