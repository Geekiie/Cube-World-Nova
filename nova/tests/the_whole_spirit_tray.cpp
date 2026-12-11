#include "cube/BenchTray.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Inventory bag;Item weapon;weapon.category=ItemCategoryWeapon;weapon.level=22;weapon.material=ItemMaterialIron;
    Item metal;metal.category=ItemCategoryMaterial;metal.id=MaterialItemCube;metal.material=weapon.material;bag.add(metal);
    Item selected;for(int lv=1;lv<=42;++lv){Item spirit;spirit.category=ItemCategoryMaterial;spirit.id=MaterialItemSpirit;
        spirit.material=ItemMaterialFireSpirit;spirit.level=lv;bag.add(spirit);if(lv==22){selected=spirit;bag.add(spirit);}}
    auto tray=bench::tray(bag,&weapon);check(tray.size()==43 && tray.front().item==metal && bench::lastPage(43)==2,"three two-row pages");
    int slot=bench::chosenCell(tray,selected);check(slot>0 && tray[slot].quantity==2,"exact grade stock");
    const auto tail=tray.back().item;check(bench::chosenCell(tray,tail)/bench::TrayPage==2,"last three actual cells accessible");
    for(auto &tab:bag.m_inventoryTabs)for(auto &s:tab)if(s.item==selected)s.quantity=0;
    tray=bench::tray(bag,&weapon);check(bench::chosenCell(tray,selected)<0 && bench::chosenCell(tray,tail)>=0,"used-up choice never silently replaced");
    auto empty=bench::tray(bag,nullptr);check(empty.size()==41 && bench::chosenCell(empty,metal)<0,"spirits visible before offering work");
    check(bench::lastPage(20)==0 && bench::lastPage(21)==1 && bench::lastPage(0)==0,"page boundaries");
    std::puts("PASS: three pages of exact spirit levels, original material, grouped owned quantities, last row, changing stock and empty bench.");
}
