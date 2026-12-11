#pragma once
// 2.2.6 (recipe-discovery): how a traveler comes to know Nova's recipes.
//
// The player (2.2.5): "I don't get why there's crafting recipes for a bunch of random fancy things that I
// should have no knowledge about yet." Before this pass Savanna Hash, Glowcap Broth, Vigor Tonic,
// Focus Draught, the Restored Artifact and the Glow Paste bait were known by every character from
// the first refresh of the crafting window, and every guild pattern up to the character's level was
// known outright (a level-9 character "knew" the Veilweave coat without ever seeing a vesper veil).
//
// Now a new character knows only Alpha's own starting formulas (GameController::learnFormulas:
// pineapple slice, ginseng soup, life potion, filled flask, the class yarn, the four cubes and one
// armour piece and one weapon of the class, more of Alpha's at each level). Every Nova recipe is
// learnt by holding its key ingredient for the first time (this table, the guild trophy, the field
// specimen part, the star relic part, the catch), or by reading a bought Formula (Alpha's own
// formula item, sold by the cook and the apothecary in SettlementCounters.inl). Learning is silent
// (2.2.9: the traveler no longer says what can be made); the newly learnt recipe gets a warm
// outline on its name in the crafting list until the player points at it (InventoryWidget.cpp).
//
// Known recipes are the character's own knownFormulas list (saved per character, Serializer.cpp);
// nothing here is removed from an existing character, so a saved traveler keeps every recipe it
// has known or crafted.
#include "cube/Creature.h"
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/Mycology.h"
#include "cube/ClassKin.h"
#include "cube/StarterKit.h"
#include "cube/ElixirItems.h"
#include <vector>

namespace cube { namespace recipe_lore {

struct Lesson { unsigned char category, id, firstKey, lastKey; };
// The recipe, then the range of material ids whose first holding teaches it.
constexpr Lesson lessons[] = {
    {ItemCategoryConsumable, ConsumableSavannaHash, MaterialItemOnionSlice, MaterialItemOnionSlice},
    {ItemCategoryConsumable, ConsumableGlowcapBroth, MaterialItemShimmerMushroom, MaterialItemShimmerMushroom},
    {ItemCategoryConsumable, ConsumableVigorTonic, MaterialItemFrozenHeartflower, MaterialItemFrozenHeartflower},
    {ItemCategoryConsumable, ConsumableFocusDraught, MaterialItemSoulflower, MaterialItemSoulflower},
    {ItemCategoryMaterial, MaterialRestoredArtifact, MaterialArtifactSeal, MaterialArtifactLens},
};

inline Item lessonResult(const Lesson &l)
{
    Item i;
    i.category = l.category;
    i.id = l.id;
    return i;
}

// Teaches every table recipe whose key material is in the bag. Pure inventory scan, run only when
// the crafting window refreshes (pickup, purchase, craft, window opened), never per frame.
inline void learnHeld(Creature &c)
{
    if (!c.m_playerData) return;
    for (const auto &tab : c.m_inventory.m_inventoryTabs) for (const auto &stack : tab) {
        if (stack.quantity <= 0 || stack.item.category != ItemCategoryMaterial) continue;
        // 2.2.15: the pitch candle, from the first plain log in the bag (StarterKit.h).
        if (starter::candleKey(stack.item) && !c.knowsFormula(starter::candle()))
            c.m_playerData->knownFormulas.push_back(starter::candle());
        // 2.2.8: the Mushroom Woods recipes, each from its key part or forage (Mycology.h recipes).
        if (const int mushroom = mycology::itemIndex(stack.item); mushroom >= 0) {
            for (const auto &r : mycology::recipes) {
                if (r.key != mushroom) continue;
                // 2.2.15: the mantle is taught in this calling's own gear (ClassKin.h).
                const Item result = kin::of(mycology::goods(r.result), c.m_entityData.classType);
                if (!c.knowsFormula(result)) c.m_playerData->knownFormulas.push_back(result);
            }
            continue;
        }
        // Patch 748: a brewed potion, from its key ingredient (ElixirItems.h).
        for (int potion = elixir::taughtBy(stack.item); potion >= 0; potion = elixir::taughtBy(stack.item, potion + 1))
            if (const Item result = elixir::make(potion); !c.knowsFormula(result))
                c.m_playerData->knownFormulas.push_back(result);
        for (const auto &l : lessons) {
            if (stack.item.id < l.firstKey || stack.item.id > l.lastKey) continue;
            const Item result = lessonResult(l);
            if (!c.knowsFormula(result)) c.m_playerData->knownFormulas.push_back(result);
        }
    }
}

// Recipes learnt this session that the player has not yet pointed at in the crafting list.
// Session-only (not saved): the highlight is a cue, the knowledge itself is in knownFormulas.
inline std::vector<Item> &freshList()
{
    static std::vector<Item> list;
    return list;
}
// Level and rarity follow the crafter at the bench (World.cpp benchLevel), so they are not compared.
inline bool sameRecipe(const Item &a, const Item &b)
{
    return a.category == b.category && a.id == b.id && a.material == b.material && a.modifier == b.modifier &&
           a.formulaCategory == b.formulaCategory;
}
inline void markFresh(const Item &recipe)
{
    auto &list = freshList();
    for (const auto &i : list) if (sameRecipe(i, recipe)) return;
    if (list.size() >= 24) list.erase(list.begin());
    list.push_back(recipe);
}
inline bool isFresh(const Item &recipe)
{
    for (const auto &i : freshList()) if (sameRecipe(i, recipe)) return true;
    return false;
}
inline void seen(const Item &recipe)
{
    auto &list = freshList();
    for (auto it = list.begin(); it != list.end(); ++it)
        if (sameRecipe(*it, recipe)) { list.erase(it); return; }
}
inline void forgetFresh() { freshList().clear(); }

} }
