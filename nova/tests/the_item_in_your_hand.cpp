#include "cube/Creature.h"
#include "cube/Serializer.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace cube;
static void check(bool ok,const char *msg){if(!ok){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
int main(){
    Creature hero(1);hero.m_playerData=new Creature::PlayerData;auto &bag=hero.m_inventory;
    auto &hand=bag.m_cursor;hand.quantity=1;hand.item.category=ItemCategoryWeapon;hand.item.id=WeaponSword;
    hand.item.level=18;hand.item.rarity=ItemRarityPurple;hand.item.addSpirit(2,3,4,ItemMaterialFireSpirit,8);
    bag.m_inventoryTabs.resize(1);bag.m_inventoryTabs[0].resize(2);
    bag.m_inventoryTabs[0][1].quantity=1;bag.m_inventoryTabs[0][1].item.category=ItemCategoryRing;
    auto reopen=[](Creature &c,Creature &dest){BytesIO bytes;Serializer(&bytes).saveCreature(&c);bytes.m_offset=0;check(Serializer(&bytes).tryLoadCreature(&dest),"read snapshot");};
    Creature first(2),second(3);reopen(hero,first);reopen(hero,second);
    check(hand.quantity==1 && bag.m_inventoryTabs[0][0].quantity==0 && first.m_inventory.m_cursor.quantity==0,"autosave doesn't move the live item");
    check(first.m_inventory.m_inventoryTabs[0][0].item==hand.item && second.m_inventory.m_inventoryTabs[0].size()==2,"single socketed sword");
    bag.m_inventoryTabs.clear();hand.quantity=73;hand.item=Item();hand.item.category=ItemCategoryMaterial;hand.item.id=MaterialItemNugget;
    reopen(hero,second);auto &stack=second.m_inventory.m_inventoryTabs[InventoryTabMaterials].front();check(stack.quantity==73 && stack.item==hand.item,"missing original tab and full quantity");
    reopen(second,first);check(first.m_inventory.m_inventoryTabs[InventoryTabMaterials].size()==1 && first.m_inventory.m_inventoryTabs[InventoryTabMaterials][0].quantity==73,"cold second save");
    std::puts("PASS: drag-time saves, exact spirit weapon, stable slots, entire supply stack, old missing bag and repeated cold saves.");
}
