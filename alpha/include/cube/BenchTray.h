#pragma once
#include "cube/CustomizationBench.h"
#include "cube/Inventory.h"
#include <climits>
namespace cube::bench {
constexpr int TrayPage=20;
inline int lastPage(int count){return count>0?(count-1)/TrayPage:0;}
inline int chosenCell(const std::vector<ItemStack> &tray,const Item &selected) {
    for(int i=0;i<int(tray.size());++i)if(tray[i].item==selected)return i;
    return -1;
}
inline std::vector<ItemStack> tray(const Inventory &bag,const Item *work) {
    Item metal;metal.category=ItemCategoryMaterial;metal.id=MaterialItemCube;if(work)metal.material=work->material;
    std::vector<ItemStack> result;
    for(const auto &tab:bag.m_inventoryTabs)for(const auto &s:tab) {
        if(s.quantity<=0 || (!spirit(s.item) && (!work || s.item!=metal)))continue;
        const int same=chosenCell(result,s.item);
        if(same<0)result.push_back(s);
        else {auto &n=result[same].quantity;n+=(std::min)(INT_MAX-n,s.quantity);}
    }
    std::stable_sort(result.begin(),result.end(),[&](const ItemStack &a,const ItemStack &b){
        if(cube(a.item)!=cube(b.item))return cube(a.item);
        if(work && spiritFits(*work,a.item)!=spiritFits(*work,b.item))return spiritFits(*work,a.item);
        if(a.item.level!=b.item.level)return a.item.level>b.item.level;
        if(a.item.material!=b.item.material)return a.item.material<b.item.material;
        return a.item.level>b.item.level;
    });
    return result;
}
}
