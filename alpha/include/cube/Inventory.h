// Inventory stores item stacks, known formulas and coin totals.
#pragma once
#include <vector>
#include <algorithm>
#include <limits>
#include "cube/Item.h"

namespace cube {
// Inventory balances and prices are measured in copper.
enum {
    CopperPerSilver = 100,
    CopperPerGold = 10000
};

enum InventoryTab {
    InventoryTabEquipment = 0,
    InventoryTabGeneral = 1,
    InventoryTabMaterials = 2,
    InventoryTabPets = 3,
    InventoryTabQuest = 4 // Patch 733: quest items (QuestItemsTab.h)
};
// Number of entries, not an ID.
enum {
    InventoryTabCount = 5
};

struct ItemStack {
    ItemStack()
        : quantity(0)
    {}

    // Consuming the last item clears its category and subtype only.
    void removeOne()
    {
        --quantity;
        if (quantity <= 0) {
            quantity = 0;
            item.category = ItemCategoryNone;
            item.id = 0;
        }
    }

    // Move like items without overflowing a full stack or discarding the remainder.
    int takeFrom(ItemStack &source, int limit = (std::numeric_limits<int>::max)())
    {
        if (&source == this || source.quantity <= 0 || source.item.category == ItemCategoryNone ||
            quantity < 0 || limit <= 0 || (quantity && (!source.item.isStackable() || !(item == source.item))))
            return 0;
        const int room = (std::numeric_limits<int>::max)() - quantity;
        const int count = (std::min)(room, (std::min)(source.quantity, limit));
        if (count > 0) {
            if (!quantity) item = source.item;
            quantity += count;
            source.quantity -= count;
            if (!source.quantity) source = ItemStack();
        }
        return count;
    }

    int quantity;
    Item item;
};

struct Inventory;
// Patch 750 (the player, of a fever herb a quest asked for lying among the ingredients: "they don't go into the quest
// inventory"): the game names the materials a held quest asks for, and the traveler's pack keeps those with the
// quest items while the quest wants them (GuildMenuView.inl questGoodsTick). Unset on a server.
inline bool (*questGoodsTab)(const Inventory &, const Item &) = nullptr;

struct Inventory {
    Inventory()
        : m_copperBalance(0),
          m_platinumCoins(0)
    {}

    // The inventory tab for an item.
    int itemTab(const Item &item) const
    {
        if (item.category == ItemCategoryMaterial && questGoodsTab && questGoodsTab(*this, item))
            return InventoryTabQuest;
        switch (item.category) {
        case ItemCategoryWeapon:
        case ItemCategoryChest:
        case ItemCategoryHands:
        case ItemCategoryFeet:
        case ItemCategoryShoulder:
        case ItemCategoryNeck:
        case ItemCategoryRing:
        case ItemCategorySpecial:
        case ItemCategoryHeadgear:
        case ItemCategoryLamp:
            return InventoryTabEquipment;
        case ItemCategoryPet:
        case ItemCategoryPetFood:
            return InventoryTabPets;
        case ItemCategoryMaterial:
            return InventoryTabMaterials;
        case ItemCategoryQuestItem:
            return InventoryTabQuest;
        default:
            return InventoryTabGeneral;
        }
    }

    // The pack's ordinary click exchanges stacks. Shift lifts half or deals a single item.
    bool clickStack(ItemStack &slot, bool split)
    {
        if (&slot == &m_cursor || slot.quantity < 0 || m_cursor.quantity < 0) return false;
        if (split) {
            if (!m_cursor.quantity) {
                if (slot.quantity < 2 || !slot.item.isStackable()) return false;
                return m_cursor.takeFrom(slot, slot.quantity / 2 + slot.quantity % 2) > 0;
            }
            return m_cursor.item.isStackable() && slot.takeFrom(m_cursor, 1) > 0;
        }
        if (slot.quantity && m_cursor.quantity && m_cursor.item.isStackable() && slot.item == m_cursor.item)
            return slot.takeFrom(m_cursor) > 0;
        if (!slot.quantity && !m_cursor.quantity) return false;
        std::swap(slot, m_cursor);
        return true;
    }

    bool placeInEmptyWell(int tab, int index, int pageEnd, bool split)
    {
        if (m_cursor.quantity <= 0 || m_cursor.item.category == ItemCategoryNone ||
            tab != itemTab(m_cursor.item) || index < 0 || index >= pageEnd ||
            (split && !m_cursor.item.isStackable())) return false;
        if (int(m_inventoryTabs.size()) <= tab) m_inventoryTabs.resize(tab + 1);
        auto &slots = m_inventoryTabs[tab];
        if (index < int(slots.size()) && slots[index].quantity) return false;
        if (index >= int(slots.size())) slots.resize(size_t(index) + 1);
        return clickStack(slots[index], split);
    }

    static ItemStack unpack(const Item &item)
    {
        ItemStack result;
        result.item=item;
        result.quantity=1;
        if (item.category == ItemCategoryCoin || item.category == ItemCategoryPlatinumCoin ||
            item.category == ItemCategoryQuestItem || (item.category == ItemCategoryMaterial && item.id != MaterialItemSpirit) ||
            item.category == ItemCategoryNone || item.category == ItemCategoryManaCube || item.category == ItemCategoryPetFood ||
            item.category == ItemCategoryLamp || item.category == ItemCategorySpecial) {
            result.quantity=item.level;
            result.item.level=1;
        }
        return result;
    }

    static int currencyUnit(const Item &item)
    {
        if(item.category==ItemCategoryPlatinumCoin)return 1;
        if(item.category!=ItemCategoryCoin)return 0;
        if(item.material==ItemMaterialGold)return CopperPerGold;
        if(item.material==ItemMaterialSilver)return CopperPerSilver;
        return item.material==ItemMaterialCopper?1:0;
    }
    static bool creditFits(int balance,long long amount)
    {
        return amount>=0 && amount<=static_cast<long long>((std::numeric_limits<int>::max)())-balance;
    }
    bool fitsPurse(const Item &item,int copies) const
    {
        const int unit=currencyUnit(item);
        if(!unit)return true;
        const int balance=item.category==ItemCategoryPlatinumCoin?m_platinumCoins:m_copperBalance;
        if (copies <= 0 || item.level <= 0) return false;
        const long long room = static_cast<long long>((std::numeric_limits<int>::max)()) - balance;
        return static_cast<long long>(unit) * item.level <= room / copies;
    }

    void add(const Item &item, int tab = -1)
    {
        if (tab == -1)
            tab = itemTab(item);
        if (item.category == ItemCategoryNone || tab<0)
            return;
        ItemStack incoming = unpack(item);
        if (incoming.quantity <= 0) return;
        if (const int unit = currencyUnit(incoming.item)) {
            int &balance = incoming.item.category == ItemCategoryPlatinumCoin ? m_platinumCoins : m_copperBalance;
            const long long value = static_cast<long long>(unit) * incoming.quantity;
            balance = creditFits(balance, value) ? int(balance + value) : (std::numeric_limits<int>::max)();
            return;
        }
        stowStack(incoming, tab);
    }

    // An already-unpacked item keeps its real level, sockets and quantity.
    void stowStack(ItemStack incoming, int tab)
    {
        if (tab < 0 || incoming.quantity <= 0 || incoming.item.category == ItemCategoryNone) return;
        if (int(m_inventoryTabs.size()) <= tab)
            m_inventoryTabs.resize(tab + 1);
        auto &slots = m_inventoryTabs[tab];
        ItemStack *empty = nullptr;
        for (auto &slot : slots) {
            if (!slot.quantity && !empty) empty = &slot;
            if (slot.quantity > 0 && slot.takeFrom(incoming) && !incoming.quantity) return;
        }
        if (empty) *empty = incoming;
        else slots.push_back(incoming);
    }

    void stowOne(const Item &item)
    {
        ItemStack single;
        single.item = item;
        single.quantity = 1;
        stowStack(single, itemTab(item));
    }

    bool exchangeEquipment(Item &worn)
    {
        if (!m_cursor.quantity && worn.category == ItemCategoryNone) return false;
        if (m_cursor.quantity > 1) {
            if (m_cursor.item == worn) return false;
            stowOne(worn);
            worn = m_cursor.item;
            m_cursor.removeOne();
        } else {
            std::swap(worn, m_cursor.item);
            m_cursor.quantity = m_cursor.item.category == ItemCategoryNone ? 0 : 1;
            if (!m_cursor.quantity) m_cursor = ItemStack();
        }
        return true;
    }

    std::vector<std::vector<ItemStack>> m_inventoryTabs;
    // Stack carried by the pointer and exchanged with inventory stacks.
    ItemStack m_cursor;
    int m_copperBalance;
    int m_platinumCoins;
};

}
