#include "cube/BenchPiece.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Creature p(12),other(12);p.m_legacySeal[0]=4;other.m_legacySeal[0]=8;
    Item blade;blade.category=ItemCategoryWeapon;blade.id=WeaponSword;blade.material=ItemMaterialIron;blade.level=9;
    blade.addSpirit(1,2,3,ItemMaterialFireSpirit,3);auto &gear=p.m_entityData.equipment;
    gear.weaponRight=blade;gear.weaponLeft=blade;
    bench::Piece work;check(work.take(p,-1,-1,&gear.weaponLeft) && work.resolve(&p)==&gear.weaponLeft,"exact left hand");
    gear.weaponLeft.spirits[0].level=12;check(!work.resolve(&p) && gear.weaponRight==blade,"unrelated fitting cleared");
    check(work.take(p,-1,-1,&gear.weaponLeft),"new fitting");gear.weaponLeft.addSpirit(2,2,3,ItemMaterialIceSpirit,4);
    work.expected=gear.weaponLeft;check(work.resolve(&p)!=nullptr,"own authorized edit");check(!work.resolve(&other),"other signed character");
    p.m_inventory.add(blade,InventoryTabMaterials);check(work.take(p,InventoryTabMaterials,0,nullptr),"moved bag tab accepted");
    for(int i=0;i<100;++i)p.m_inventory.add(blade,InventoryTabMaterials);
    check(work.resolve(&p)==&p.m_inventory.m_inventoryTabs[InventoryTabMaterials][0].item,"bag reallocation");
    p.m_inventory.m_inventoryTabs[InventoryTabMaterials][0].item.level++;
    check(!work.resolve(&p) && !work.take(p,-1,-1,&other.m_entityData.equipment.weaponLeft),"slot swapped, foreign gear");
    std::puts("PASS: precise worn hand, edits to selected piece, different socket levels, changed traveler, reallocated or replaced bag slot.");
}
