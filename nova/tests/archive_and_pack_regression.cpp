// Console-only checks. With "archive", stdin supplies one compressed character blob.
#include "cube/Creature.h"
#include "cube/Serializer.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <random>
#include <vector>
using namespace cube;

static void require(bool ok, const char *message)
{
    if (!ok) { std::fprintf(stderr, "%s\n", message); std::exit(1); }
}

static void roundTrip(Creature &source, Creature &destination)
{
    BytesIO bytes;
    Serializer(&bytes).saveCreature(&source);
    bytes.m_offset = 0;
    require(Serializer(&bytes).tryLoadCreature(&destination), "Could not reopen a saved character");
}

static void sameCharacter(const Creature &a, const Creature &b)
{
    const auto &x = *a.m_playerData;
    const auto &y = *b.m_playerData;
    require(a.m_entityData.level == b.m_entityData.level && a.m_entityData.xp == b.m_entityData.xp &&
            !std::strcmp(a.m_entityData.name, b.m_entityData.name), "Character identity or experience changed");
    require(x.race == y.race && x.face == y.face && x.haircut == y.haircut && x.gender == y.gender &&
            x.hairColor == y.hairColor, "Character appearance changed");
    require(x.knownFormulas == y.knownFormulas && x.lastWorld == y.lastWorld &&
            x.worldPositions == y.worldPositions && x.exploredLands == y.exploredLands &&
            x.repairedLegacyArrivals == y.repairedLegacyArrivals, "Recipes or world history changed");
    require(a.m_inventory.m_copperBalance == b.m_inventory.m_copperBalance &&
            a.m_inventory.m_platinumCoins == b.m_inventory.m_platinumCoins, "Purse changed");
    const auto &before = a.m_inventory.m_inventoryTabs;
    const auto &after = b.m_inventory.m_inventoryTabs;
    require(before.size() == after.size(), "Pack tab count changed");
    for (size_t t = 0; t < before.size(); ++t) {
        require(before[t].size() == after[t].size(), "Pack size changed");
        for (size_t i = 0; i < before[t].size(); ++i) {
            const auto &old = before[t][i];
            const auto &now = after[t][i];
            require(old.quantity == now.quantity && (!old.quantity || old.item == now.item), "A packed item changed");
        }
    }
    const auto &old = a.m_entityData.equipment;
    const auto &now = b.m_entityData.equipment;
    require(old.head == now.head && old.neck == now.neck && old.chest == now.chest && old.hands == now.hands &&
            old.feet == now.feet && old.shoulder == now.shoulder && old.weaponLeft == now.weaponLeft &&
            old.weaponRight == now.weaponRight && old.ringLeft == now.ringLeft && old.ringRight == now.ringRight &&
            old.special == now.special && old.pet == now.pet && old.lamp == now.lamp, "Worn item changed");
}

static void archive()
{
    _setmode(_fileno(stdin), _O_BINARY);
    BytesIO bytes;
    char chunk[4096]; size_t n;
    while ((n = std::fread(chunk, 1, sizeof(chunk), stdin)) != 0)
        bytes.m_data.insert(bytes.m_data.end(), chunk, chunk + n);
    require(!std::ferror(stdin) && bytes.tryDecompress(), "Could not read compressed slot");
    Creature old(1), saved(2), reopened(3);
    require(Serializer(&bytes).tryLoadCreature(&old), "Archived slot did not load");
    roundTrip(old, saved);
    sameCharacter(old, saved);
    roundTrip(saved, reopened);
    sameCharacter(saved, reopened);
    std::puts("PASS archived character and two cold save cycles");
}

static void pack()
{
    const std::array<int, 4> quantities = {19, 27, 3, 1};
    std::array<Item, 4> pieces;
    for (int i = 0; i < 2; ++i) {
        pieces[i].category = ItemCategoryMaterial;
        pieces[i].id = MaterialItemNugget;
        pieces[i].material = i ? ItemMaterialGold : ItemMaterialIron;
        pieces[i].level = 1;
    }
    pieces[2].category = ItemCategoryLamp;
    pieces[2].level = 2;
    pieces[3] = pieces[2];
    pieces[3].level = 8;
    pieces[3].modifier = 17;
    auto count = [&](const Creature &c) {
        std::array<int, 4> result{};
        auto add = [&](const Item &item, int qty) {
            if (!qty || item.category == ItemCategoryNone) return;
            auto i = std::find(pieces.begin(), pieces.end(), item);
            require(i != pieces.end() && qty > 0, "An item changed identity");
            result[i - pieces.begin()] += qty;
        };
        const auto &bag = c.m_inventory;
        for (const auto &tab : bag.m_inventoryTabs)
            for (const auto &slot : tab) add(slot.item, slot.quantity);
        add(bag.m_cursor.item, bag.m_cursor.quantity);
        add(c.m_entityData.equipment.lamp, 1);
        return result;
    };
    for (unsigned seed = 0; seed < 32; ++seed) {
        std::mt19937 random(seed);
        Creature c(1);
        c.m_playerData = new Creature::PlayerData;
        auto &bag = c.m_inventory;
        bag.m_inventoryTabs.resize(InventoryTabCount);
        for (size_t i = 0; i < pieces.size(); ++i) {
            ItemStack stack;
            stack.item = pieces[i]; stack.quantity = quantities[i];
            bag.stowStack(stack, bag.itemTab(stack.item));
        }
        for (int step = 0; step < 400; ++step) {
            const int tab = bag.m_cursor.quantity ? bag.itemTab(bag.m_cursor.item)
                : (random() % 2 ? InventoryTabEquipment : InventoryTabMaterials);
            auto &slots = bag.m_inventoryTabs[tab];
            const int index = int(random() % 13);
            const bool split = (random() % 2) != 0;
            if (random() % 6 == 0 && (!bag.m_cursor.quantity || bag.m_cursor.item.category == ItemCategoryLamp))
                bag.exchangeEquipment(c.m_entityData.equipment.lamp);
            else if (index >= int(slots.size()))
                bag.placeInEmptyWell(tab, index, 13, split);
            else
                bag.clickStack(slots[index], split);
            require(count(c) == quantities, "A pack operation lost or duplicated items");
            if (step % 37 == 0) {
                Creature restored(2);
                roundTrip(c, restored);
                require(count(restored) == quantities && !restored.m_inventory.m_cursor.quantity,
                        "Save during a sequence lost or duplicated items");
            }
        }
    }
    std::puts("PASS 12800 pack operations across 32 seeds, including 352 mid-sequence saves");
}

int main(int argc, char **argv)
{
    if (argc == 2 && !std::strcmp(argv[1], "archive")) archive();
    else pack();
}
