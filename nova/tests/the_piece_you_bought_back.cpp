#include "cube/Creature.h"
#include "cube/Serializer.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace cube;
static void check(bool ok,const char *msg){if(!ok){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
#include "cube/PackEquipment.h"
int main(){
    Creature wearer(3);auto &bag=wearer.m_inventory;
    Item old;old.category=ItemCategoryLamp;old.level=9;old.modifier=26;old.rarity=ItemRarityPurple;
    wearer.m_entityData.equipment.lamp=old;
    ItemStack bought;bought.item=old;bought.item.modifier=72;bought.quantity=2;
    check(pack_equipment::equip(wearer,bought,true) && bought.quantity==1,"quick equip only one");
    auto &gear=bag.m_inventoryTabs[InventoryTabEquipment];check(gear.size()==1 && gear.front().item==old && gear.front().quantity==1,"quick equip keeps old grade");
    ItemStack sale;sale.item=old;sale.quantity=1;check(wearer.canStowStack(sale),"buyback admitted");
    bag.stowOne(old);check(gear.size()==2 && gear.back().quantity==1 && gear.back().item==old,"single exact buyback");
    ItemStack food;food.item.category=ItemCategoryPetFood;food.item.level=1;food.quantity=1;
    check(wearer.canStowStack(food),"one pet treat");bag.m_cursor=food;check(!wearer.canStowStack(food),"cursor included in capacity");
    std::puts("PASS: single exact buyback and quick-equip returns, preserved grade and modifier, occupied pet-food limit.");
}