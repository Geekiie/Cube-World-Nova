#pragma once
// Discovery lives in the character's serialized knownFormulas. Equipment,
// remedies and materials use their existing lessons and key items. Meals
// are remembered from a complete batch, including before reaching its level.
// Only the list of recently discovered rows is session-local.
#include "cube/Creature.h"
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/Mycology.h"
#include "cube/ClassKin.h"
#include "cube/StarterKit.h"
#include "cube/ElixirItems.h"
#include "cube/WollayAngling.h"
#include <iterator>
#include <vector>

namespace cube { namespace recipe_lore {

// The native cooking schedule repeats every five levels. Store the first
// eligible level even on a low-level character, just as for regional meals.
struct Staple { unsigned char id, first; };
constexpr Staple staples[] = {
    {ConsumableGinsengSoup, 1}, {ConsumablePineappleSlice, 1},
    {ConsumablePumpkinMuffin, 2}, {ConsumableMushroomSpit, 3}, {ConsumableSnowBerryMash, 4}
};
inline bool food(const Item &i)
{
    if (i.category == ItemCategoryPetFood) return true;
    if (i.category != ItemCategoryConsumable) return false;
    for (auto meal : staples) if (meal.id == i.id) return true;
    return i.id == ConsumableSavannaHash || i.id == ConsumableGlowcapBroth || angling::dishId(i.id);
}

// Regional teachers append candidate patterns when they see a key material.
// Check only this refresh's additions against the *same* normalized bill as
// the crafting button. Never prune a saved recipe when the last stack is spent.
template<class Character, class HasBatch>
void discoverFood(Character &c, size_t previous, HasBatch hasBatch)
{
    auto &book = c.m_playerData->knownFormulas;
    if (book.size() > previous) {
        auto entry = book.begin();
        std::advance(entry, previous);
        while (entry != book.end()) {
            if (food(*entry) && !hasBatch(*entry)) entry = book.erase(entry);
            else ++entry;
        }
    }
    for (auto meal : staples) {
        Item key;
        key.category = ItemCategoryConsumable;
        key.id = meal.id;
        key.level = meal.first;
        if (!c.knowsFormula(key)) {
            if (!hasBatch(key)) continue;
            book.push_back(key);
        }
        const int age = int(c.m_entityData.level) - meal.first;
        if (age >= 5) {
            key.level = static_cast<short>(meal.first + 5 * (age / 5));
            if (!c.knowsFormula(key)) book.push_back(key);
        }
    }
}

struct Lesson { unsigned char category, id, firstKey, lastKey; };
// The first material identifies a candidate. Food still requires the full batch.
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
