#pragma once
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include <algorithm>

namespace cube::way_keepsakes {
constexpr unsigned Mark=0x48574200u;
constexpr int Passage=0x48575031;
inline const wchar_t *name(int kind) {
    static constexpr const wchar_t *names[]={nullptr,L"Sunstone Band",L"Grey Reed Locket",L"Fordstone Ring",L"Hollow Moon Pendant"};
    return kind>=1 && kind<=4?names[kind]:nullptr;
}
inline Item make(int kind,int level) {
    Item item;if(!name(kind))return item;
    const bool ring=kind==1 || kind==3;
    item.category=ring?ItemCategoryRing:ItemCategoryNeck;item.id=0;
    item.material=kind==1?ItemMaterialGold:kind==3?ItemMaterialIron:ItemMaterialSilver;
    item.level=short(std::clamp(level,1,32000));item.rarity=kind==4?ItemRarityPurple:ItemRarityBlue;
    item.modifier=Mark+unsigned(kind);return item;
}
inline const wchar_t *read(const Item &i) {
    const unsigned mod=unsigned(i.modifier);
    if(mod<=Mark || mod>Mark+4)return nullptr;
    const int k=int(mod-Mark);const Item model=make(k,1);
    return i.category==model.category && i.id==model.id && i.material==model.material?name(k):nullptr;
}
}
