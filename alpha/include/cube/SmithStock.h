#pragma once
#include "cube/Inventory.h"

namespace cube::smith_stock {
// Keep the common rack affordable even in high-level towns. Regional stock fills the rest.
inline void commonRack(Inventory &stock)
{
    const int rack[][2]={{WeaponSword,ItemMaterialIron},{WeaponDagger,ItemMaterialIron},
                         {WeaponBow,ItemMaterialWood},{WeaponStaff,ItemMaterialWood}};
    for(const auto &kind:rack) {
        bool stocked=false;
        if(!stock.m_inventoryTabs.empty()) for(const auto &lot:stock.m_inventoryTabs[0]) {
            if(lot.quantity>0 && lot.item.category==ItemCategoryWeapon && lot.item.id==kind[0] &&
               lot.item.level==1 && lot.item.rarity==ItemRarityWhite) { stocked=true; break; }
        }
        if(stocked)continue;
        Item item;
        item.category=ItemCategoryWeapon; item.id=kind[0]; item.material=kind[1];
        item.level=1; item.rarity=ItemRarityWhite; item.modifier=0; item.flags=0;
        stock.add(item,0);
    }
}
}
