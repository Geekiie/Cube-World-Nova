#pragma once

#include "cube/Inventory.h"
#include "cube/WollayResidents.h"

namespace cube::wollay::crossings {
enum Trade { Slate, Reeds, Grain, Caps, Timber };

// Both peers generate the same shelf. Keep the old material IDs beside the
// finished products so a returning merchant can convert only unsold raw lots.
struct Product {
    int previous,category,id,material;
    Item make(int level) const {
        Item item;
        item.category=static_cast<unsigned char>(category);
        item.id=static_cast<unsigned char>(id);
        item.material=static_cast<unsigned char>(material);
        item.level=static_cast<short>(category==ItemCategoryConsumable?std::clamp(level,1,32000):1);
        return item;
    }
};
constexpr Product products[][2]={
    {{MaterialItemNugget,ItemCategoryMaterial,MaterialItemCube,ItemMaterialCopper},
     {-1,ItemCategoryMaterial,MaterialItemCube,ItemMaterialIron}},
    {{-1,ItemCategoryMaterial,MaterialItemWaterFlask,0},
     {MaterialItemFiber,ItemCategoryMaterial,MaterialItemYarn,ItemMaterialLinen}},
    {{-1,ItemCategoryMaterial,MaterialItemPumpkin,0},
     {-1,ItemCategoryMaterial,MaterialItemOnionSlice,0}},
    {{MaterialItemMushroom,ItemCategoryConsumable,ConsumableMushroomSpit,0},
     {MaterialItemShimmerMushroom,ItemCategoryConsumable,ConsumableGlowcapBroth,0}},
    {{MaterialItemLog,ItemCategoryMaterial,MaterialItemCube,ItemMaterialWood},
     {MaterialItemFiber,ItemCategoryMaterial,MaterialItemYarn,ItemMaterialLinen}}
};
inline void stock(Inventory &inventory,int kind,int level) {
    for(int i=0;i<2;++i) {
        ItemStack lot;
        lot.quantity=i?2:4;
        lot.item=products[kind][i].make(level);
        inventory.stowStack(lot,0);
    }
}

inline void finishLots(Inventory &inventory,int tag,int level) {
    if((tag&0xffff0000)!=CrossworkTag || (tag&1) || inventory.m_inventoryTabs.empty())return;
    const int kind=(tag>>8)&255;
    if(kind>Timber)return;
    for(auto &lot:inventory.m_inventoryTabs.front()) {
        if(lot.quantity<=0 || lot.item.category!=ItemCategoryMaterial)continue;
        for(const auto &product:products[kind]) {
            if(lot.item.id!=product.previous)continue;
            lot.item=product.make(level);
            break;
        }
    }
}
}
