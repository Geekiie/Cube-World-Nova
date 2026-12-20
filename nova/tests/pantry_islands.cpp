// Offline regression fixture. No client, server loop, save or external assets.
#include "cube/WollayCrafting.h"
#include "cube/RecipeLore.h"
#include "cube/Region.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace cube;
namespace {
void check(bool ok, const char *message) {
    if (!ok) {
        std::fprintf(stderr, "FAIL %s\n", message);
        std::exit(1);
    }
}
Item material(int id) {
    Item item;
    item.category = ItemCategoryMaterial;
    item.id = static_cast<unsigned char>(id);
    return item;
}
void pantry(World &w) {
    Creature cook(42);
    cook.m_playerData = new Creature::PlayerData;
    w.m_localPlayer = &cook;
    cook.m_entityData.level = 10;
    auto &bag = cook.m_inventory;
    const auto pumpkin = material(MaterialItemPumpkin), onion = material(MaterialItemOnionSlice);
    for (int i = 0; i < 5; ++i) bag.add(pumpkin);
    for (int i = 0; i < 14; ++i) bag.add(onion);
    recipe_lore::learnHeld(cook);
    Item key;
    key.category = ItemCategoryConsumable;
    key.id = ConsumableSavannaHash;
    check(cook.knowsFormula(key), "ingredient teaches Savanna Hash");
    for (int level : {10, 11, 38}) {
        cook.m_entityData.level = level;
        Formula formula;
        check(w.findFormula(key, formula), "Savanna Hash exists");
        const auto book = wollay::recipeForBook(formula);
        check(book.result == key && cook.knowsFormula(book.result), "craft accepts the displayed level");
        check(book.workstationRequired == WorkstationCampfire, "needs a campfire");
        check(wollay::batchesInBag(bag, book) == 5, "five servings available");
    }
    cook.m_entityData.level = 10;
    Formula f;
    check(w.findFormula(key, f), "find at level ten");
    f = wollay::recipeForBook(f);
    Item made;
    bool bonus = false;
    for (int i = 1; i <= 5; ++i) {
        check(wollay::completeRecipe(w, cook, f, made, bonus) == wollay::Crafted && made == key, "craft serving");
        check(wollay::unitsInBag(bag, pumpkin) == 5-i && wollay::unitsInBag(bag, onion) == 14-i &&
              wollay::unitsInBag(bag, key) == i, "ingredient and serving counts");
    }
    check(wollay::completeRecipe(w, cook, f, made, bonus) == wollay::MissingIngredients &&
          wollay::unitsInBag(bag, onion) == 9, "no partial payment with missing pumpkin");
    for (const auto &lesson : recipe_lore::lessons) {
        if (lesson.category != ItemCategoryConsumable) continue;
        Formula other;
        const auto learned = recipe_lore::lessonResult(lesson);
        check(w.findFormula(learned, other) && other.result == learned, "fixed pantry result");
    }
    w.m_localPlayer = nullptr;
    std::puts("PASS learned levels, campfire requirement, five servings and missing ingredient rollback");
}
void islands(World &w) {
    w.setup(2017, "island-test", LayoutSource::PolishHost);
    using Site = Region::Record;
    int wet = 0;
    int generated = 0;
    // Exercise the actual placement rules before setting up controlled deep-water records.
    for (int rx = 504; rx < 512 && generated < 4; ++rx) {
        auto *region = w.generateRegion(rx, 514);
        check(region != nullptr, "generated test region");
        for (const auto &pin : region->m_records) {
            if (pin.kind != Site::SceneryIsland) continue;
            check(w.terrainHeight(int(pin.center[0]), int(pin.center[1]), nullptr) > 3.f, "generated island pin");
            ++generated;
        }
    }
    check(generated > 0, "generated at least one island");
    std::printf("PASS %d naturally generated island markers\n", generated);
    // Sample real ocean beds and install an island record as the flooded-site conversion does.
    for (int rx : {483, 509, 540, 556, 631, 714}) {
        constexpr int ry = 513;
        for (int i = -2; i <= 2; ++i)
            for (int j = -2; j <= 2; ++j) w.generateRegionRecord(rx+i, ry+j);
        auto *region = new Region;
        w.m_regions[rx][ry] = region;
        for (int i = 0; i < 64; ++i) {
            auto &pin = region->m_records[i];
            const int x = rx*16384 + i/8*2048 + 1024, y = ry*16384 + i%8*2048 + 1024;
            pin.center = {Fixed(x), Fixed(y)};
            pin.radius = i%2 ? 512.f : 767.f;
            // Cave uses the same regional lift and noise without the island profile.
            pin.kind = Site::SceneryCave;
            if (w.terrainHeight(x,y,nullptr) >= -5.f) continue;
            const float outside = w.terrainHeight(x+800,y,nullptr);
            pin.kind = Site::SceneryIsland;
            for (int dx : {-32,0,32}) for (int dy : {-32,0,32}) {
                float relief;
                const float h = w.terrainHeight(x+dx,y+dy,nullptr);
                check(h > 3.f, "dry interior around the island pin");
                check(h == w.terrainProfile(x+dx,y+dy,nullptr,&relief,false), "survey agrees with map");
            }
            check(w.terrainHeight(x+800,y,nullptr) == outside, "no lift beyond island footprint");
            ++wet;
        }
    }
    check(wet > 0, "sampled deep water");
    std::printf("PASS dry island centers on %d previously submerged sites\n", wet);
}
}
int main() {
    auto w = std::make_unique<World>(nullptr, false);
    pantry(*w);
    islands(*w);
}
