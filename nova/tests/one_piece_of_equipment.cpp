#include "cube/Creature.h"
#include "cube/Serializer.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace cube;
static void check(bool ok,const char *msg){if(!ok){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
int main(){
    Inventory bag;
    Item worn;worn.category=ItemCategoryLamp;worn.id=1;worn.level=4;worn.modifier=7;
    const Item old=worn;bag.m_cursor.item=worn;bag.m_cursor.item.modifier=19;bag.m_cursor.quantity=3;
    check(bag.exchangeEquipment(worn) && worn.modifier==19 && bag.m_cursor.quantity==2,"one from bundle");
    auto &left=bag.m_inventoryTabs[InventoryTabEquipment];check(left.size()==1 && left.front().quantity==1 && left.front().item==old,"displaced lamp keeps level and modifier");
    check(!bag.exchangeEquipment(worn) && bag.m_cursor.quantity==2 && left.size()==1,"identical equipped piece");
    bag.m_cursor=ItemStack();check(bag.exchangeEquipment(worn) && bag.m_cursor.quantity==1 && worn.category==ItemCategoryNone,"take worn item");
    check(bag.exchangeEquipment(worn) && !bag.m_cursor.quantity && worn.modifier==19,"return it");
    worn=Item();check(!bag.exchangeEquipment(worn),"empty slot");
    std::puts("PASS: equipment bundle, exact replaced lamp, unchanged same item, take and replace.");
}