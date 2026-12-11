#include "cube/Creature.h"
#include "cube/Serializer.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace cube;
static void check(bool ok,const char *msg){if(!ok){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
int main(){
    Inventory bag;bag.m_cursor.quantity=6;bag.m_cursor.item.category=ItemCategoryMaterial;bag.m_cursor.item.id=MaterialItemNugget;
    check(!bag.placeInEmptyWell(InventoryTabPets,8,15,false) && bag.m_inventoryTabs.empty(),"wrong tab");
    check(!bag.placeInEmptyWell(InventoryTabMaterials,15,15,false) && bag.m_inventoryTabs.empty(),"off page");
    check(bag.placeInEmptyWell(InventoryTabMaterials,12,15,true),"single drop");
    auto &slots=bag.m_inventoryTabs[InventoryTabMaterials];check(slots.size()==13 && slots[12].quantity==1 && !slots[11].quantity && bag.m_cursor.quantity==5,"untouched empty wells");
    check(!bag.placeInEmptyWell(InventoryTabMaterials,12,15,false),"stale well occupied");
    check(bag.placeInEmptyWell(InventoryTabMaterials,3,15,false) && slots[3].quantity==5 && !bag.m_cursor.quantity,"whole stack in well");
    check(!bag.placeInEmptyWell(InventoryTabMaterials,14,15,false) && slots.size()==13,"empty hand does not expand");
    std::puts("PASS: visible empty wells, sparse tabs, wrong pack, off-page and stale drops.");
}