#pragma once
// 2.2.225 (the player: "In every dungeon biome the enemies are colored like the environment, so they all look the
// same and blend in. Give enemies real color variation that stands out from their surroundings."): a dungeon
// roster creature (not a keeper) is drawn under an accent of its own kind: one of seven hues, chosen per kind
// from those well away from its floor's wall colour, so each kind on a floor reads apart from the walls and
// from its neighbours; each creature then varies a little in shade. Client only, nothing sent or saved: the
// colour is a function of the synced name and id and the biome's design.
#include "cube/DungeonBossRuntime.h"
#include "cube/FloorDesign.h"
#include <cmath>

namespace cube {
namespace foe_contrast {
inline float hueOf(float r, float g, float b)
{
    const float mx = (std::max)({r, g, b}), mn = (std::min)({r, g, b});
    if (mx - mn < 1e-3f) return -1.f; // grey: no hue
    float h;
    if (mx == r) h = std::fmod((g - b) / (mx - mn), 6.f);
    else if (mx == g) h = (b - r) / (mx - mn) + 2.f;
    else h = (r - g) / (mx - mn) + 4.f;
    h *= 60.f;
    return h < 0.f ? h + 360.f : h;
}
inline int lookOfBody(const dungeon_bosses::Body *body)
{
    using namespace dungeon_bosses;
    const Body *first = &foes[0], *end = first + sizeof(foes) / sizeof(foes[0]);
    if (body < first || body >= end) return -1; // a keeper (bosses[]) keeps its own colours
    const int index = int(body - first);
    for (const auto &b : biomes)
        if (index >= b.foeFirst && index < b.foeFirst + b.foeCount) return b.look;
    return -1;
}
// 2.2.226 (the player, again: "a lot of these enemies are still all literally the same color"): the old accent was a pale
// wash at 45%, so a brown beast stayed brown. Each kind now takes one of ten saturated hues at least 60 degrees from
// its floor's wall colour, applied as a recolour that keeps the body's own brightness: the low channels are lifted
// toward the hue, the others pressed down. Every themed floor beast takes it, not only the roster's (TownDepths
// foeTint).
// Patch 701: a kind's hue is dealt by its place on the floor (ordinal: the floor's three beasts 0 to 2, its roster
// kinds from 4), not hashed from its name: two kinds of one floor never share a hue while the floor has hues left,
// and the floor's first kinds stand two hues apart round the wheel (a hash gave neighbours such as orange, gold and
// crimson to one floor's three beasts, which read as one colour again).
// Patch 712: `hue` (when asked for) is the accent's place round the wheel, 0..9. The hide alone is repainted in it
// (FoeSkin.h); r, g, b are then only the creature's own slight shade.
// Patch 729 (the player: "The bright purple turtles and tree enemies in the overgrown caverns is a bit jarring. Like, I
// want contrast, but I want contrast where it makes sense, not just making enemies vibrant colors to stand out for
// the sake of it. Fix all enemies that're like that"): the ten accents were saturated hues round the whole wheel
// (crimson, lime, teal, sky, indigo, violet, rose...), so a turtle's shell came out violet and a walking tree rose.
// They are now ten natural coats, the colours real hides, shells, bark and chitin come in: moss, olive, umber,
// russet, ochre, slate, ash, charcoal, dark bark and sand. A kind still differs from the kinds beside it and from
// its floor: a coloured coat is dealt only when its hue is well away from the walls', and the greys and darks,
// which stand apart by their lightness, may be dealt on any floor. The coats are kept muted (FoeSkin.h paints the
// hide at the coat's own saturation and lightness), so a creature stands out as a creature, not as a paint swatch.
struct Coat { float hue, sat, value; float rgb[3]; };
inline constexpr Coat coats[10] = {
    {95.f, .42f, .96f, {.46f, .58f, .34f}},   // moss green
    {66.f, .44f, .94f, {.56f, .56f, .30f}},   // olive
    {28.f, .50f, .88f, {.56f, .40f, .26f}},   // umber
    {14.f, .55f, .92f, {.66f, .36f, .26f}},   // russet
    {40.f, .50f, 1.04f, {.74f, .60f, .36f}},  // ochre
    {208.f, .20f, .98f, {.48f, .54f, .60f}},  // slate
    {30.f, .06f, 1.06f, {.66f, .64f, .62f}},  // ash grey
    {30.f, .12f, .70f, {.34f, .32f, .30f}},   // charcoal
    {22.f, .46f, .74f, {.42f, .30f, .22f}},   // dark bark
    {42.f, .26f, 1.14f, {.80f, .74f, .60f}},  // sand
};
inline bool accent(int look, int ordinal, unsigned idSeed, float &r, float &g, float &b, int *hue = nullptr)
{
    if (look < 0 || look >= floor_design::Count || ordinal < 0) return false;
    const auto &d = floor_design::designs[look];
    const float wall = hueOf(d.main[0] / 255.f, d.main[1] / 255.f, d.main[2] / 255.f);
    int valid[10], n = 0;
    for (int c = 0; c < 10; ++c) {
        float gap = wall < 0.f ? 180.f : std::fabs(coats[c].hue - wall);
        if (gap > 180.f) gap = 360.f - gap;
        if (coats[c].sat < .25f || coats[c].value < .8f || gap >= 40.f) valid[n++] = c;
    }
    if (!n) return false;
    // every other coat first, then the ones between, from a start that differs by floor
    const int k = ordinal % n, half = (n + 1) / 2;
    const int step = k < half ? 2 * k : 2 * (k - half) + 1;
    const int pick = valid[(int(unsigned(look) * 2654435761u >> 16) % n + step) % n];
    const float shade = 1.f + (float(int(idSeed % 13u)) - 6.f) * .016f;
    if (hue) { *hue = pick; r = g = b = shade; return true; }
    // No hide to repaint: a gentle wash toward the coat (at most a third of the way).
    const float *a = coats[pick].rgb;
    const float lum = .30f * a[0] + .59f * a[1] + .11f * a[2];
    r = (1.f + .33f * (a[0] / lum - 1.f)) * shade;
    g = (1.f + .33f * (a[1] / lum - 1.f)) * shade;
    b = (1.f + .33f * (a[2] / lum - 1.f)) * shade;
    return true;
}
inline bool tint(const dungeon_bosses::Body *body, long long id, float &r, float &g, float &b, int *hue = nullptr)
{
    if (!body) return false;
    const int look = lookOfBody(body);
    if (look < 0) return false;
    int ordinal = 4;
    const int index = int(body - &dungeon_bosses::foes[0]);
    for (const auto &biome : dungeon_bosses::biomes)
        if (index >= biome.foeFirst && index < biome.foeFirst + biome.foeCount) { ordinal = 4 + index - biome.foeFirst; break; }
    const unsigned seed = unsigned(id) * 2246822519u ^ unsigned(id >> 32);
    return accent(look, ordinal, seed, r, g, b, hue);
}
}
}
