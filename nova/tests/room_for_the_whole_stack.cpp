#include "cube/Creature.h"
#include "cube/Serializer.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace cube;
static void check(bool ok,const char *msg){if(!ok){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
int main(){
    Inventory bag; Item ore;ore.category=ItemCategoryMaterial;ore.id=MaterialItemNugget;ore.material=ItemMaterialIron;ore.level=1;
    const int cap=(std::numeric_limits<int>::max)();
    bag.add(ore);auto &slots=bag.m_inventoryTabs[InventoryTabMaterials];slots.resize(3);slots[0].quantity=cap-2;slots[2]=slots[0];slots[2].quantity=cap-1;
    ore.level=7;bag.add(ore);
    check(slots[0].quantity==cap && slots[2].quantity==cap && slots[1].quantity==4,"overflow retained in first free place");
    ItemStack cursor=slots[1];cursor.quantity=9;check(slots[0].takeFrom(cursor)==0 && cursor.quantity==9,"full bag stack");
    slots[2].quantity=cap-4;check(slots[2].takeFrom(cursor)==4 && cursor.quantity==5,"partial drag");
    cursor.item.material=ItemMaterialGold;check(slots[1].takeFrom(cursor)==0,"different material");
    ItemStack clear;check(clear.takeFrom(cursor,2)==2 && cursor.quantity==3 && clear.item==cursor.item,"bounded transfer");
    bag.add(slots[1].item,9);check(bag.m_inventoryTabs[9].front().quantity==1,"pickup with aliased item");
    Item coin;coin.category=ItemCategoryCoin;coin.material=ItemMaterialGold;coin.level=(std::numeric_limits<short>::max)();
    check(!bag.fitsPurse(coin,cap),"overflow-safe multi-purchase cap");
    std::puts("PASS: full and partial stacks, first empty place, exact identity, aliased pickup and purse cap.");
}