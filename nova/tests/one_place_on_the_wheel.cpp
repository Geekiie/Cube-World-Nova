#include "cube/QuickBelt.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    Inventory bag;bag.m_inventoryTabs.resize(4);ItemStack a;a.quantity=3;a.item.category=ItemCategoryConsumable;a.item.id=1;a.item.level=3;
    auto b=a;b.item.flags=1;auto c=a;c.item.id=2;auto late=a;late.item.level=20;auto empty=a;empty.quantity=0;
    bag.m_inventoryTabs[0]={empty,b,a};bag.m_inventoryTabs[1]={a,c,b,late};
    auto slots=belt::choices(bag,4);check(slots.size()==3 && slots[0]==belt::Slot(0,1) && slots[1]==belt::Slot(0,2) &&
        slots[2]==belt::Slot(1,1),"one row in first-stock order and exact hash collision");
    bag.m_inventoryTabs[0][1].quantity=0;slots=belt::choices(bag,4);
    check(slots.size()==3 && slots[0]==belt::Slot(0,2) && slots[2]==belt::Slot(1,2),"depletion changes representative");
    int n=0;check(belt::find(bag,4,a.item,&n)==slots.front() && n==6,"all matching portions");
    check(belt::choices(bag,2).empty() && belt::choices(bag,20).size()==4,"eligibility");
    std::puts("PASS: One provision per wheel position, stable order, variant collision, depletion, stock counts and eligibility passed.");
}
