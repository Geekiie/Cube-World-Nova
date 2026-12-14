#pragma once
#include "cube/Inventory.h"
#include <algorithm>
#include <vector>

namespace cube::fresh_pickup {
// UI state only. Do not change stack equality, network packets or saves.
inline std::vector<Item> &unseen()
{
    static std::vector<Item> items;
    return items;
}
inline void received(const Item &packet)
{
    const auto stack = Inventory::unpack(packet);
    if (stack.quantity <= 0 || Inventory::currencyUnit(stack.item) ||
        !stack.item.category || stack.item.category == ItemCategoryManaCube) return;
    auto &items = unseen();
    if (std::find(items.begin(), items.end(), stack.item) != items.end()) return;
    if (items.size() >= 256) items.erase(items.begin());
    items.push_back(stack.item);
}
inline bool highlighted(const Item &item, bool hover)
{
    auto &items = unseen();
    auto i = std::find(items.begin(), items.end(), item);
    if (i == items.end()) return false;
    if (hover) items.erase(i);
    return !hover;
}
}
