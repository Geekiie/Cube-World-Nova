#pragma once
#include "cube/Creature.h"
#include "cube/TownGuildGoods.h"
#include <algorithm>
#include "cube/CreatureIds.h"
#include "cube/Interaction.h"
#include "cube/LivingLegacy.h"
#include "cube/WollayCrown.h"
#include <cstring>

namespace cube { namespace shopping {
// Wild plants, deposits, and creature drops belong to gathering and hunting. Farm produce,
// cut blocks, spun yarn, glassware, and prepared food can still be traded at a counter.
inline bool gatheredStock(const Item &item) {
    if(item.category!=ItemCategoryMaterial)return false;
    if((item.id>=guild::FirstGather && item.id<guild::FirstTrophy+guild::TrophyCount) || item.id==194)return true;
    switch(item.id) {
    case MaterialItemNugget: case MaterialItemLog: case MaterialItemFiber: case MaterialItemCobweb:
    case MaterialItemHair: case MaterialItemHorn: case MaterialItemFeather: case MaterialItemClaw:
    case MaterialItemCrystal: case MaterialItemSpirit: case MaterialItemMushroom: case MaterialItemShimmerMushroom:
    case MaterialItemGinsengRoot: case MaterialItemHeartflower: case MaterialItemPricklyPear:
    case MaterialItemFrozenHeartflower: case MaterialItemSoulflower: case MaterialItemSnowBerry:return true;
    default:return false;
    }
}
inline void retailStock(Inventory &inventory) {
    for(auto &shelf:inventory.m_inventoryTabs)
        shelf.erase(std::remove_if(shelf.begin(),shelf.end(),[](const ItemStack &s){return gatheredStock(s.item);}),shelf.end());
}
// Retain the resident's profession throughout an alarm. The host replicates their
// flight posture even for civilians who never acquire a combat target.
inline bool takingCover(const Creature &resident) {
    return resident.m_entityData.hostilityType==HostilityFriendlyNpc &&
        (resident.m_entityData.binaryToggles.fastMovement || resident.m_opponentId);
}
inline bool canServe(const Creature &customer, const Creature &seller)
{
    const auto role = seller.m_entityData.classType;
    const bool vendor = role == ClassItemVendor || role == ClassWeaponVendor || role == ClassArmorVendor ||
        (legacy::memorial(seller) == legacy::Retired && legacy::livelihood(seller) != legacy::Mentor);
    return vendor && !takingCover(seller) && !wollay::crownCounterClosed(seller.m_entityData.questZone[2]) && &customer != &seller && customer.m_entityData.hostilityType == HostilityPlayer &&
        customer.m_entityData.hp > 0 && seller.m_entityData.hp > 0 &&
        plasma::Vector<3,float>(seller.m_entityData.position - customer.m_entityData.position).squaredLength() < 25.f;
}

// Preserve the full generated/dynamic actor ID in the existing fixed-size interaction payload.
inline Interaction browse(long long id)
{
    Interaction action;
    action.type = InteractionBrowseShop;
    std::memcpy(&action.position[0], &id, sizeof(id));
    return action;
}
inline long long sellerId(const Interaction &action)
{
    long long id;
    std::memcpy(&id, &action.position[0], sizeof(id));
    return id;
}
} }
