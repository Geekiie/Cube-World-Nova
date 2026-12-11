#include "cube/Inventory.h"
#include "cube/ForgeReview.h"
#include "cube/Creature.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Item base;base.category=ItemCategoryWeapon;base.id=WeaponSword;base.material=ItemMaterialIron;base.level=15;
    base.spiritCount=1;base.spirits[0].position={2,3,1};base.spirits[0].material=ItemMaterialFireSpirit;base.spirits[0].level=3;
    auto sibling=base;sibling.spirits[0].level=12;check(base!=sibling && !forge_review::identical(base,sibling),"active cube level differs");
    auto copy=base;copy.spirits[17].level=900;check(copy==base,"inactive slots ignored");
    Creature a(1),b(2);a.m_entityData.equipment.weaponRight=base;b.m_entityData.equipment.weaponRight=sibling;
    check(a.m_entityData.equipment!=b.m_entityData.equipment,"equipped change visible");
    auto named=base;named.category=ItemCategoryPet;auto walking=named;walking.spirits[0].level+=8;
    check(named==walking,"private companion history has separate replication");walking.spirits[0].material++;check(named!=walking,"pet rename visible");
    Item stack=base;stack.category=ItemCategoryCube;stack.level=1;Inventory bag;bag.add(stack);auto stronger=stack;stronger.spirits[0].level++;
    bag.add(stronger);bag.add(stack);const auto &row=bag.m_inventoryTabs[InventoryTabGeneral];check(row.size()==2 && row[0].quantity==2 && row[1].quantity==1,"stack identity");
    copy=base;copy.spiritCount=Item::SpiritCapacity+1;check(copy!=copy,"invalid active count rejected");
    std::puts("PASS: individual cube levels, equipped changes, safe inventory stacking, old inactive words and quiet private pet histories.");
}
