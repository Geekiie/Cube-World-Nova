#pragma once
#include "cube/Inventory.h"

namespace cube { namespace travel {
// Each of the two physical belt loops shows the same glass as its item in the
// bag. Peers need only two bits per loop, not the contents of the backpack.
enum class Bottle : unsigned char { Empty, Life, Cactus, Mana };
inline Bottle glass(const Item &item) {
    if (item.category!=ItemCategoryConsumable) return Bottle::Empty;
    switch (item.id) {
    case ConsumableLifePotion: return Bottle::Life;
    case ConsumableCactusPotion: case ConsumableVigorTonic: return Bottle::Cactus;
    case ConsumableManaPotion: case ConsumableFocusDraught: return Bottle::Mana;
    default: return Bottle::Empty;
    }
}

inline unsigned beltGlass(const Inventory &bag) {
    if (bag.m_inventoryTabs.size()<=InventoryTabGeneral) return 0;
    int kinds[4]{};
    for (const auto &stack:bag.m_inventoryTabs[InventoryTabGeneral]) {
        const int k=int(glass(stack.item));
        if (k && stack.quantity>0) kinds[k]=stack.quantity>1 || kinds[k]>0 ? 2 : 1;
    }
    unsigned first=0,second=0;
    for (unsigned k=1;k<=3;++k) {
        if (!kinds[k]) continue;
        if (!first) first=k;
        else { second=k;break; }
    }
    if (!second && kinds[first]>1) second=first;
    return first|(second<<2);
}
} }
