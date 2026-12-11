#pragma once
#include "cube/Creature.h"
#include "cube/World.h"
#include <cstdlib>

namespace cube { namespace wollay {
inline bool restoredArtifact(const Item &item)
{
    return item.category==ItemCategoryMaterial && item.id==MaterialRestoredArtifact;
}

inline bool openArtifact(World &world, Creature &player, int tab, int cell, Item &reward)
{
    auto &inventory=player.m_inventory;
    if (tab<0 || tab>=int(inventory.m_inventoryTabs.size()) || cell<0 ||
        cell>=int(inventory.m_inventoryTabs[tab].size())) return false;
    const auto &source=inventory.m_inventoryTabs[tab][cell];
    if (source.quantity<=0 || !restoredArtifact(source.item)) return false;
    const auto &hero=player.m_entityData;
    reward=std::rand()%2 ? world.randomArmor(hero.level,ItemRarityPurple,hero.classType) :
                          world.randomWeapon(hero.level,ItemRarityPurple,hero.classType);
    reward.flags|=1<<ItemFlagAdapted;
    if (!player.canTakeItem(reward)) return false;
    Inventory next=inventory;
    next.m_inventoryTabs[tab][cell].removeOne();
    next.add(reward);
    inventory.m_inventoryTabs.swap(next.m_inventoryTabs);
    return true;
}

// Deposit the entire order when a quoted specialist service is accepted.
inline bool reclaimSpirits(Inventory &inventory,int tab,int index,int price,int count,Item &spirit)
{
    if (price<1 || inventory.m_copperBalance<price || count<5 || count>10 ||
        tab<0 || tab>=int(inventory.m_inventoryTabs.size()) || index<0 ||
        index>=int(inventory.m_inventoryTabs[tab].size())) return false;
    const auto &stack=inventory.m_inventoryTabs[tab][index];
    if (stack.quantity<=0 || stack.item.category!=ItemCategoryLeftovers || stack.item.material==0) return false;
    spirit=Item();
    spirit.category=ItemCategoryCube;
    spirit.material=stack.item.material;
    Inventory next=inventory;
    next.m_inventoryTabs[tab][index].removeOne();
    for (int i=0; i<count; ++i) next.add(spirit);
    inventory.m_inventoryTabs.swap(next.m_inventoryTabs);
    inventory.m_copperBalance-=price;
    return true;
}
} }
