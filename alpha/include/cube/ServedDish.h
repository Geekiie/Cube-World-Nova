#pragma once
// Patch 733 (the player: "The keeper should say that the soup is ready, walk up to you holding it out as an
// item, and then you can grab it"). Client only: the finished dish a village cook holds out to this
// traveler (KitchenCounterView.inl keeps it; Animation.cpp puts it in the cook's hands).
#include "cube/Item.h"
#include <map>

namespace cube { namespace served {
inline std::map<long long, Item> &held() { static std::map<long long, Item> value; return value; }
inline const Item *heldBy(long long creature) {
    const auto &all = held();
    if (all.empty()) return nullptr;
    const auto it = all.find(creature);
    return it == all.end() ? nullptr : &it->second;
}
} }
