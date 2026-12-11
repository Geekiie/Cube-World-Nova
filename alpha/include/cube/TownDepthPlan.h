#pragma once
#include "cube/WollayLands.h"
#include <array>
#include <utility>

namespace cube { namespace town_depths {
constexpr int ThemeCount = 6;
constexpr int MaxFloors = 14;
static_assert(MaxFloors <= 16 && 10 * MaxFloors <= 256, "Depth tags and reserved spawn slots must fit");

struct Plan {
    int count = 0;
    int salt = 0;
    std::array<unsigned char,MaxFloors> themes{};
    int world = 0; // 2.2.20: the world's own seed (World::getSeed); set by TownDepths' recordPlan
};

// 2.2.20 (the player: "I've generated 3 separate worlds ... I've gotten the glowworm grotto LITERALLY EVERY TIME"): the
// salt of a town's floor-theme deal (deep_floors::townKey). The living worlds' starter town stands on the same
// column in every world (Alpha forces the spawn region's town to StartX/StartY), so the deal varied only with
// salt, the 15-bit generation seed (MSVC rand() % 100000 after srand(seed)), and the player's two worlds (8675308 and
// 2147483647, the clamp of an overlong seed) both drew Glowworm Grotto for floor 1. The deal now also mixes the
// world's whole seed, so the first floor follows the seed and the town over the eight tier-0 biomes.
inline int dealSalt(const Plan &plan) {
    unsigned h = unsigned(plan.salt) * 0x9e3779b1u ^ (unsigned(plan.world) + 0x632be5abu + (unsigned(plan.salt) << 6));
    h ^= h >> 16; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16;
    return int(h);
}

inline Plan makePlan(int seed, const wollay::TownPlan &town, bool legacy) {
    Plan plan;
    plan.salt=seed;
    if (legacy) {
        plan.count = ThemeCount;
        for (int i=0; i<plan.count; ++i) plan.themes[i] = static_cast<unsigned char>(i);
        return plan;
    }
    // These intervals are the generated half-widths of compact settlements in townPlan().
    // A larger footprint in a given tier always receives at least as many floors.
    struct Band { int first, last, minimumExtent, extentCount; };
    constexpr Band bands[] = {{3,5,118,12}, {6,9,164,25}, {10,MaxFloors,257,36}, {4,7,141,15}};
    const auto &band = bands[town.size];
    unsigned key = wollay::landHash(unsigned(seed)^0xa64e69d1u,town.cx,town.cy);
    const int choices = band.last-band.first+1;
    plan.count = band.first + (town.compact
        ? (wollay::innerExtent(town)-band.minimumExtent)*choices/band.extentCount
        : int(key%unsigned(choices)));

    // Deal a shuffled set of all gallery families before repeating one.
    for (int start=0; start<plan.count; start+=ThemeCount) {
        std::array<unsigned char,ThemeCount> deck = {0,1,2,3,4,5};
        for (int i=ThemeCount-1; i>0; --i) {
            key = wollay::landHash(key,start,i);
            std::swap(deck[i],deck[key%unsigned(i+1)]);
        }
        if (start && deck[0]==plan.themes[start-1]) std::swap(deck[0],deck[1]);
        for (int i=0; i<ThemeCount && start+i<plan.count; ++i) plan.themes[start+i]=deck[i];
    }
    return plan;
}
}} // namespace cube::town_depths
