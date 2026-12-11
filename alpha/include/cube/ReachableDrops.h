#pragma once
// 2.2.18 (the player: "I'm in the dungeon and I still can't pick up the items that come out of chests
// because they fill into it out of reach. Or they get stuck in something and my body is too big to
// get in and grab it. Fix this."). 2.2.17 put a chest's pieces on a floor cell (solid under it, two
// open cells over it) on the opener's side, in sight; three ways were left:
// - a cell is not a body: a piece could go into a slot between two rock teeth or under a ledge,
//   seen from where the chest was opened but nowhere the traveller can stand near enough to it;
// - failing every spot it went to the opener's "feet" and fell from there to the first block under
//   them: a traveller standing on the chest (or a crate, a table) dropped it through the object, onto
//   the floor inside the chest's box (World::dropReservedItem rests a drop on the first block);
// - Alpha's drops from a broken vase or a killed creature (World.cpp, an offset of up to a block)
//   still landed in walls, in a chest's box, or inside a block.
// Now (living worlds):
// - spill(): each piece pops out toward the opener onto a spot the opener's own body fits standing
//   on (World::isBlocked with the body's box, objects too, and ground under it), off the chest's box,
//   within 3.3 blocks of the opener and reachable (below); else beside the opener on the same terms;
//   else straight into the opener's bag (WorldUpdate.cpp), else on the opener's own footing.
// - settle(): any drop that would rest inside a block or inside a chest's box moves to the nearest
//   open floor (World::dropReservedItem).
// - reachable(): a pickup within reach is allowed when a thin obstacle (one block: a lip, a rail, a
//   tooth of rock, a chest's rim) blocks the sight line, as long as the piece itself lies in the open
//   (WorldUpdate.cpp InteractionPickUp and GameController.cpp's hover, the same rule).
// No rand() draw added or moved; nothing sent or saved changes shape.
#include "cube/Creature.h"
#include "cube/World.h"
#include "cube/WorldDimensions.h"
#include "cube/Zone.h"
#include <algorithm>
#include <cmath>

namespace cube::reachable_drops {
using P = plasma::Vector<3, Fixed>;
using V = plasma::Vector<3, float>;

constexpr float Reach = 3.3f;           // a spilled piece lies this near the opener's centre at most

inline bool applies(const World &w) { return w.m_livingGeography && w.m_marketTerritories >= 7; }

// Inside a chest's box (with a margin round it), at the piece's height.
inline bool inChest(World &w, const P &at, float margin) {
    const int x = int(at[0]), y = int(at[1]);
    for (int gx = x / 8 - 1; gx <= x / 8 + 1; ++gx)
        for (int gy = y / 8 - 1; gy <= y / 8 + 1; ++gy) {
            auto *cell = w.getCellObjects(gx, gy);
            if (!cell) continue;
            for (const auto &rec : *cell) {
                const Zone::Object *o = rec.object;
                if (!o || o->type != StaticObjectChest) continue;
                float hx = o->size[0] * .5f, hy = o->size[1] * .5f;
                if (o->rotation % 2) std::swap(hx, hy);
                const float dx = std::fabs(float(at[0] - o->position[0])), dy = std::fabs(float(at[1] - o->position[1]));
                const float z = float(at[2] - o->position[2]);
                if (dx < hx + margin && dy < hy + margin && z > -.6f && z < o->size[2] + .6f) return true;
            }
        }
    return false;
}
// A piece resting at `at` (its foot) is in the open: its cell and the one above are open, a
// block under it.
inline bool openFloor(World &w, const P &at) {
    const int x=int(std::floor(toBlocks(at[0]))),y=int(std::floor(toBlocks(at[1]))),z=int(std::floor(toBlocks(at[2])+.01));
    Zone *zone=x>=0 && y>=0?w.zone(x/BlocksPerZone,y/BlocksPerZone):nullptr;
    return zone && !w.getBlock(x,y,z,zone).isSolid() && !w.getBlock(x,y,z+1,zone).isSolid() && w.getBlock(x,y,z-1,zone).isSolid();
}
// The body (a box of this size) stands with its feet at `feet`.
inline bool bodyFits(World &w, const V &body, const P &feet) {
    const P centre = feet + P(V(0.f, 0.f, body[2] * .5f + .03f));
    return !w.isBlocked(centre, body, true) && w.isOnGround(centre, body);
}
// Solid blocks a straight line from a to b crosses (distinct cells, sampled every quarter block).
inline int solidsOnLine(World &w, const P &a, const P &b) {
    const V d(b - a);
    const float len = d.length();
    const int steps = (std::max)(1, int(len / .25f));
    int count = 0, lx = 1 << 30, ly = 0, lz = 0;
    for (int i = 1; i < steps; ++i) {
        const P p = a + P(d * (float(i) / float(steps)));
        const int x = int(std::floor(toBlocks(p[0]))), y = int(std::floor(toBlocks(p[1]))), z = int(std::floor(toBlocks(p[2])));
        if (x == lx && y == ly && z == lz) continue;
        lx = x; ly = y; lz = z;
        if (w.getBlock(x, y, z, 0).isSolid()) ++count;
    }
    return count;
}
// A piece at `item` (its foot) can be taken by someone whose eye is at `sight` and centre at
// `centre` (the distance rule is the caller's).
inline bool reachable(World &w, const P &sight, const P &centre, const P &item) {
    const P lift(0, 0, .18f), high(0, 0, .7f);
    if (w.interactionLine(sight, item + lift, 5.f)) return true;
    if (!applies(w)) return false;
    if (w.interactionLine(sight, item + high, 5.f) || w.interactionLine(centre, item + lift, 5.f)) return true;
    // A thin obstacle: the piece itself in the open, at most one solid block in the way, near.
    if (V(item - centre).squaredLength() > 3.2f * 3.2f) return false;
    const int x = int(std::floor(toBlocks(item[0]))), y = int(std::floor(toBlocks(item[1]))), z = int(std::floor(toBlocks(item[2]) + .18));
    if (w.getBlock(x, y, z, 0).isSolid()) return false;
    return solidsOnLine(w, sight, item + lift) <= 1 || solidsOnLine(w, centre, item + lift) <= 1;
}

// One piece's landing for a stocked chest opened by `opener` (WorldUpdate.cpp). jitterTurn
// (degrees) and jitterReach (blocks) come from Alpha's spread draws. False: nothing fits.
inline bool spill(World &w, const Zone::Object &chest, Creature &opener, float jitterTurn, float jitterReach, P &spot) {
    const auto &e = opener.m_entityData;
    const V body = e.appearance.size;
    const P eye = opener.sightPosition();
    const P feet = e.position - P(V(0.f, 0.f, body[2] * .5f));
    V half = chest.size * .5f;
    if (chest.rotation % 2) std::swap(half[0], half[1]);
    float tx = float(e.position[0] - chest.position[0]), ty = float(e.position[1] - chest.position[1]);
    const float tl = std::sqrt(tx * tx + ty * ty);
    if (tl > .05f) { tx /= tl; ty /= tl; } else { tx = 0.f; ty = -1.f; }
    const int chestFloor = int(std::floor(toBlocks(chest.position[2]) + .01));
    auto good = [&](const P &at) {
        if (!openFloor(w, at) || inChest(w, at, .35f)) return false;
        if (V(at - e.position).squaredLength() > Reach * Reach) return false;
        if (!bodyFits(w, body, at)) return false;
        return reachable(w, eye, e.position, at);
    };
    static const float turns[] = {0.f, 25.f, -25.f, 50.f, -50.f, 75.f, -75.f, 100.f, -100.f, 125.f, -125.f};
    static const float reaches[] = {1.1f, .7f, 1.6f, 2.1f};
    for (float reach : reaches)
        for (float turn : turns) {
            const float a = (turn + jitterTurn) * .0174533f;
            const float dx = tx * std::cos(a) - ty * std::sin(a), dy = tx * std::sin(a) + ty * std::cos(a);
            const float r = reach + jitterReach;
            const Fixed sx=chest.position[0]+dx*(half[0]+r),sy=chest.position[1]+dy*(half[1]+r);
            const int bx=int(std::floor(toBlocks(sx))),by=int(std::floor(toBlocks(sy)));
            if (bx < 0 || by < 0 || !w.zone(bx / BlocksPerZone, by / BlocksPerZone)) continue;
            for (int z = chestFloor + 1; z >= chestFloor - 2; --z) {
                const P at = P(Fixed(sx), Fixed(sy), Fixed(z));
                if (good(at)) { spot = at; return true; }
            }
        }
    // Beside the opener: toward the chest, to either side, or where they stand.
    const float px = -ty, py = tx;
    const float offsets[][2] = {{-.7f, 0.f}, {0.f, .7f}, {0.f, -.7f}, {-.45f, .45f}, {-.45f, -.45f}, {0.f, 0.f}};
    for (const auto &o : offsets) {
        const Fixed sx=e.position[0]+(tx*o[0]+px*o[1]),sy=e.position[1]+(ty*o[0]+py*o[1]);
        for (int dz : {0, 1, -1}) {
            const P at = P(Fixed(sx), Fixed(sy), Fixed(int(std::floor(toBlocks(feet[2]) + .01)) + dz));
            if (openFloor(w, at) && !inChest(w, at, .2f) && reachable(w, eye, e.position, at)) { spot = at; return true; }
        }
    }
    return false;
}

// A drop about to rest at `at` (its foot, after resting on the first block): inside a block or a
// chest's box, it moves to the nearest open floor within three blocks (World::dropReservedItem).
inline void settle(World &w, P &at) {
    if (openFloor(w, at) && !inChest(w, at, .1f)) return;
    const Fixed ox=at[0],oy=at[1];
    const int oz=int(std::floor(toBlocks(at[2])+.01));
    for (float r = .5f; r <= 3.01f; r += .5f)
        for (int k = 0; k < 16; ++k) {
            const float a = float(k) * .3926991f;
            const Fixed sx=ox+std::cos(a)*r,sy=oy+std::sin(a)*r;
            for (int dz : {0, 1, -1, 2, -2, -3}) {
                const P p = P(Fixed(sx), Fixed(sy), Fixed(oz + dz));
                if (openFloor(w, p) && !inChest(w, p, .1f)) { at = p; return; }
            }
        }
}
}
