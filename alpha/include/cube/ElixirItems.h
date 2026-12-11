#pragma once
// Patch 748: the brewed potions (the player: "add antidote potions to the game you can drink to cure poison and be
// immune for a few minutes. Add other kinds of buff and resistance potions too. make sure they all have their
// own unique models and crafting recipes that make sense").
//
// Eight potions, each a new identity on Alpha's life potion (Item::modifier = Mark + kind, as the Mushroom
// Woods' goods are), each with its own bottle model (zz-nova-fieldcraft/models/elixir-*.cub), its own colour
// and a recipe of two things the world already grows or drops and a filled flask, brewed at a campfire:
//
//   Antidote          birch polypore, roadside vervain     ends poison; no poison takes hold        3 min
//   Fireward Potion   frozen heartflower, snow berry       fire and hot ground hurt half as much    4 min
//   Frostward Potion  prickly pear, ginseng root           frost hurts half as much, no slows       4 min
//   Ironhide Potion   elm carapace, amber resin            armor +30%                               4 min
//   Spellward Potion  soulflower, springwater gel          resistance +30%                          4 min
//   Might Potion      greywolf sinew, ginseng root         damage +12%                              4 min
//   Swiftness Potion  wind nettle, larkspur seed           run 12% faster                           4 min
//   Hawkeye Potion    marsh saffron, carrot                critical chance +8%                      4 min
//
// A recipe is learnt the first time its key ingredient (the first of the two) is in the bag (RecipeLore.h),
// or from the apothecary's written lesson; the apothecary also keeps a few bottles (SettlementCounters.inl).
// This header is the item side only (it needs no Creature); what a drunk potion does is in Elixirs.h.
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/Formula.h"
#include "cube/TownGuildGoods.h"
#include "Nova.h"
#include <string>

namespace cube { namespace elixir {
constexpr int Mark = 0x50540000; // 'PT'
constexpr int CarrotId = 222;    // wollay::farm::Carrot (FarmPlots.h; asserted in TownGuildGoods.cpp)
enum Kind { Antidote, Fireward, Frostward, Ironhide, Spellward, Might, Swiftness, Hawkeye, Count };

struct Sort {
    const wchar_t *name, *brief, *lore, *effect, *second;
    const char *model;
    int seconds, copper;
    int key, other;     // material ids: the key ingredient teaches the recipe
    float r, g, b;      // the colour of the draught (the motes round the drinker)
};
inline constexpr Sort sorts[Count] = {
    {L"Antidote", L"Antidote",
     L"A cloudy green draught of polypore and vervain. Bitter enough to make the eyes water.",
     L"Ends poison", L"No poison takes hold", "elixir-antidote.cub", 180, 16,
     guild::FirstGather + 4, guild::FirstGather + 0, .62f, .92f, .55f},
    {L"Fireward Potion", L"Fireward",
     L"A pale blue draught of snow berries and frozen heartflower. The bottle is cold to hold.",
     L"Fire and hot ground deal 50% less", nullptr, "elixir-fireward.cub", 240, 28,
     MaterialItemSnowBerry, MaterialItemFrozenHeartflower, .62f, .84f, 1.f},
    {L"Frostward Potion", L"Frostward",
     L"A deep orange draught of prickly pear and ginseng. It warms the hand through the glass.",
     L"Frost deals 50% less", L"Slows do not take hold", "elixir-frostward.cub", 240, 28,
     MaterialItemPricklyPear, MaterialItemGinsengRoot, 1.f, .62f, .25f},
    {L"Ironhide Potion", L"Ironhide",
     L"A thick brown draught of ground elm carapace bound in resin. It smells of bark and sap.",
     L"Armor +30%", nullptr, "elixir-ironhide.cub", 240, 34,
     guild::FirstTrophy + 11, guild::FirstGather + 1, .74f, .60f, .44f},
    {L"Spellward Potion", L"Spellward",
     L"A violet draught of soulflower in springwater gel. Faint lights drift inside it.",
     L"Resistance +30%", nullptr, "elixir-spellward.cub", 240, 34,
     guild::FirstTrophy + 4, MaterialItemSoulflower, .72f, .50f, 1.f},
    {L"Might Potion", L"Might",
     L"A dark red draught of ginseng and wolf sinew, boiled down strong. It smells of iron.",
     L"Damage +12%", nullptr, "elixir-might.cub", 240, 36,
     guild::FirstTrophy + 0, MaterialItemGinsengRoot, .95f, .30f, .25f},
    {L"Swiftness Potion", L"Swiftness",
     L"A light green draught of wind nettle and larkspur. It fizzes softly against the glass.",
     L"Run 12% faster", nullptr, "elixir-swiftness.cub", 240, 30,
     guild::FirstGather + 3, guild::FirstGather + 2, .55f, 1.f, .75f},
    {L"Hawkeye Potion", L"Hawkeye",
     L"A clear golden draught of carrot and marsh saffron. It catches every bit of light.",
     L"Critical chance +8%", nullptr, "elixir-hawkeye.cub", 240, 36,
     guild::FirstGather + 5, CarrotId, 1.f, .86f, .35f},
};
constexpr float WardShare = .5f, HideScale = 1.3f, MightBonus = .12f, SwiftBonus = .12f, HawkBonus = .08f;

inline Item make(int k)
{
    Item i;
    if (k < 0 || k >= Count) return i;
    i.category = ItemCategoryConsumable;
    i.id = ConsumableLifePotion;
    i.modifier = unsigned(Mark + k);
    return i;
}
// The potion an item is (whatever its level or rarity), or -1.
inline int kind(const Item &i)
{
    if (i.category != ItemCategoryConsumable || i.id != ConsumableLifePotion || i.material != 0) return -1;
    return i.modifier >= unsigned(Mark) && i.modifier < unsigned(Mark + Count) ? int(i.modifier - unsigned(Mark)) : -1;
}
inline const wchar_t *name(const Item &i) { const int k = kind(i); return k >= 0 ? sorts[k].name : nullptr; }
// The tooltip's line of plain description (what the thing is, never what to do with it).
inline const wchar_t *lore(const Item &i) { const int k = kind(i); return k >= 0 ? sorts[k].lore : nullptr; }
// Copper a bottle, or -1 (a potion that restores no health has no price by the native rule).
inline int price(const Item &i) { const int k = kind(i); return k >= 0 ? sorts[k].copper : -1; }
// Model slot of the bottle (bag icon, hand and ground drop), or -1.
inline int model(const Item &i)
{
    const int k = kind(i);
    if (k < 0) return -1;
    static int cache[Count];
    static bool ready = false;
    if (!ready) { for (int &c : cache) c = -2; ready = true; }
    if (cache[k] == -2) cache[k] = nova::modelSlot("zz-nova-fieldcraft", sorts[k].model, -1);
    return cache[k];
}
inline std::wstring lasts(int k)
{
    return k >= 0 && k < Count ? L"Lasts " + std::to_wstring(sorts[k].seconds / 60) + L" min" : std::wstring();
}
// The recipe: the two ingredients and a filled flask, over a campfire (World::findFormula).
inline bool formula(const Item &item, Formula &f)
{
    const int k = kind(item);
    if (k < 0) return false;
    const int parts[3] = {sorts[k].key, sorts[k].other, MaterialItemWaterFlask};
    for (const int id : parts) {
        Ingredient part;
        part.item.category = ItemCategoryMaterial;
        part.item.id = static_cast<unsigned char>(id);
        part.item.level = 1;
        part.quantity = 1;
        f.ingredients.push_back(part);
    }
    f.workstationRequired = WorkstationCampfire;
    return true;
}
// The potion a held material teaches (its recipe's key ingredient), or -1. `from` continues a search: two
// potions may not share a key, but the loop in RecipeLore.h does not rely on that.
inline int taughtBy(const Item &held, int from = 0)
{
    // Nova's own materials (ids from 150) are plain; a marked one of the same id is another thing.
    if (held.category != ItemCategoryMaterial || (held.id >= 150 && held.modifier != 0)) return -1;
    for (int k = (from < 0 ? 0 : from); k < Count; ++k)
        if (int(held.id) == sorts[k].key) return k;
    return -1;
}
} }
