#include "cube/Creature.h"
#include "cube/Serializer.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace cube;
static void check(bool ok,const char *msg){if(!ok){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
int main(){
    Inventory bag;ItemStack stack;stack.item.category=ItemCategoryMaterial;stack.item.id=MaterialItemNugget;stack.item.material=ItemMaterialIron;stack.quantity=7;
    check(bag.clickStack(stack,true) && stack.quantity==3 && bag.m_cursor.quantity==4,"odd split");
    ItemStack empty;check(bag.clickStack(empty,true) && empty.quantity==1 && bag.m_cursor.quantity==3,"deal one");
    check(bag.clickStack(empty,true) && empty.quantity==2 && bag.m_cursor.quantity==2,"add one");
    ItemStack gold=empty;gold.item.material=ItemMaterialGold;check(!bag.clickStack(gold,true) && bag.m_cursor.quantity==2,"unlike pile");
    check(bag.clickStack(stack,false) && stack.quantity==5 && !bag.m_cursor.quantity,"ordinary merge");
    check(bag.clickStack(gold,false) && !gold.quantity && bag.m_cursor.quantity==2,"ordinary lift");
    check(bag.clickStack(stack,false) && stack.item.material==ItemMaterialGold && bag.m_cursor.quantity==5,"ordinary exchange");
    std::puts("PASS: odd splits, one-at-a-time placement, refused mixed metals and ordinary bag exchange.");
}