// 2.2.222g (the player: "The character creation doesn't feel special anymore. I'm just standing in the open.
// Fix that"): the lookout the menu's character stands on is an old stone circle. A round flagged floor
// lies in the hilltop, six weathered standing stones ring it, and the two on the town's side carry a
// lintel, so the character is seen before a stone gate with the town in its opening (the creation
// camera looks from the far side of the character toward the town, MenuBackdrop.h viewYaw). The
// stones are plain blocks laid into the menu world once its lookout is chosen and its zones are
// here; nothing of the menu world is saved, and a named world never has them.
#pragma once
#include "cube/MenuBackdrop.h"
#include "cube/WorldBlocks.h"
#include <cmath>

namespace cube { namespace menu_stage {
enum { Floor = 5, Ring = 8, Reach = 11, Glade = 24 };
inline unsigned grain(int x, int y, int z)
{
    unsigned h = unsigned(x) * 0x9E3779B1u ^ unsigned(y) * 0x85EBCA77u ^ unsigned(z) * 0xC2B2AE3Du;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
    return h;
}
inline Block stone(int x, int y, int z, int base, bool mossy)
{
    const unsigned h = grain(x, y, z);
    const int shade = int(h % 13u) - 6;
    if (mossy && (h >> 8) % 5u < 2u)
        return Block(plasma::Vector<3, unsigned char>((unsigned char)(98 + shade), (unsigned char)(126 + shade), (unsigned char)(82 + shade)), BlockRock);
    return Block(plasma::Vector<3, unsigned char>((unsigned char)(base + shade), (unsigned char)(base - 2 + shade), (unsigned char)(base - 8 + shade)), BlockRock);
}
// The highest block of a column that is ground (not air, water, trunk or foliage).
inline bool groundTop(World &w, int x, int y, int &z)
{
    Field *field = w.getField(x, y);
    if (!field || !field->m_blocks) return false;
    for (int i = field->m_size - 1; i >= 0; --i) {
        const int t = field->m_blocks[i].blockType();
        if (t != BlockAir && t != BlockWater && t != BlockTree && t != BlockLeaves) { z = field->m_baseZ + i; return true; }
    }
    z = field->m_baseZ - 1;
    return true;
}
inline void clearAbove(World &w, int x, int y, int from)
{
    Field *field = w.getField(x, y);
    if (!field) return;
    for (int z = field->m_baseZ + field->m_size - 1; z >= from; --z)
        if (field->m_blocks[z - field->m_baseZ].blockType() != BlockAir) w.destroyBlock(x, y, z);
}
// The world whose circle stands, and the floor's height there.
inline unsigned long long &builtKey() { static unsigned long long key = ~0ull; return key; }
// Lays the circle once. The caller holds the zone lock. True when blocks changed (the chunks round the
// lookout then need a new mesh).
inline bool build(World &w)
{
    if (!menu_backdrop::active(w) || !menu_backdrop::settled(w)) return false;
    const unsigned long long key = menu_backdrop::worldKey(w);
    if (builtKey() == key) return false;
    const menu_backdrop::Site s = menu_backdrop::site(w);
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2)
            if (!w.zone((s.x + i * Glade) / 256, (s.y + j * Glade) / 256)) return false;
    int floor = 0;
    if (!groundTop(w, s.x, s.y, floor) || floor < 2) { builtKey() = key; return false; }
    builtKey() = key;
    // 2026-12-06 (the player: "Grass is floating, it's dark where you put me for character creation"): the
    // floor was cut into the hill at the middle column's height, which left a shaded pit under the
    // trees with the old ground's grass tufts hanging over it. The floor now lies level with the
    // highest ground it covers, standing on a stone plinth where the hill falls away; the tufts over
    // the circle are pulled, and the trees stand back Glade blocks so the sun reaches the stones.
    for (int dx = -Floor - 1; dx <= Floor + 1; ++dx)
        for (int dy = -Floor - 1; dy <= Floor + 1; ++dy) {
            int top = 0;
            if (dx * dx + dy * dy <= (Floor + 1) * (Floor + 1) && groundTop(w, s.x + dx, s.y + dy, top)) floor = (std::max)(floor, top);
        }
    for (int zx = (s.x - Reach - 2) / 256; zx <= (s.x + Reach + 2) / 256; ++zx)
        for (int zy = (s.y - Reach - 2) / 256; zy <= (s.y + Reach + 2) / 256; ++zy)
            if (Zone *zone = w.zone(zx, zy))
                zone->m_plants.remove_if([&](const Zone::Plant &plant) {
                    const float px = float(plant.position[0]) - (float(s.x) + .5f), py = float(plant.position[1]) - (float(s.y) + .5f);
                    return px * px + py * py < float((Reach + 2) * (Reach + 2));
                });
    for (int dx = -Glade; dx <= Glade; ++dx)
        for (int dy = -Glade; dy <= Glade; ++dy) {
            const int r2 = dx * dx + dy * dy;
            int top = 0;
            if (r2 > Reach * Reach && r2 <= Glade * Glade && groundTop(w, s.x + dx, s.y + dy, top)) clearAbove(w, s.x + dx, s.y + dy, top + 1);
        }
    // The floor: flags within Floor blocks, a darker kerb round them; trees over the circle are gone.
    for (int dx = -Reach; dx <= Reach; ++dx)
        for (int dy = -Reach; dy <= Reach; ++dy) {
            const float r = std::sqrt(float(dx * dx + dy * dy));
            if (r > float(Reach)) continue;
            const int x = s.x + dx, y = s.y + dy;
            int top = 0;
            if (!groundTop(w, x, y, top)) continue;
            if (r <= Floor + .4f) {
                clearAbove(w, x, y, floor + 1);
                for (int z = (std::max)(floor - 24, (std::min)(top, floor) + 1); z < floor; ++z) w.setBlock(x, y, z, stone(x, y, z, 118, false), nullptr);
                const bool kerb = r > Floor - .6f, heart = r < 1.6f;
                w.setBlock(x, y, floor, stone(x, y, floor, kerb ? 112 : heart ? 168 : 148, !heart), nullptr);
            } else {
                clearAbove(w, x, y, top + 1); // only trunks and leaves stand above a column's ground
            }
        }
    // The stones: about the town's bearing, a pair for the gate, a pair abeam and a pair behind.
    const float town = std::atan2(float(s.ty - s.y), float(s.tx - s.x));
    static const float turn[6] = {.66f, -.66f, 1.62f, -1.62f, 2.5f, -2.5f};
    static const int rise[6] = {4, 4, 4, 6, 5, 3};
    int gate[2][2] = {};
    for (int k = 0; k < 6; ++k) {
        const float a = town + turn[k];
        const int cx = s.x + int(std::lround(std::cos(a) * Ring)), cy = s.y + int(std::lround(std::sin(a) * Ring));
        if (k < 2) { gate[k][0] = cx; gate[k][1] = cy; }
        for (int ox = 0; ox <= 1; ++ox)
            for (int oy = 0; oy <= 1; ++oy) {
                const int x = cx + ox, y = cy + oy;
                int top = 0;
                if (!groundTop(w, x, y, top)) continue;
                // The gate stones stand square; the others taper and lean with their weathering.
                const int height = k < 2 ? rise[k] : rise[k] - int(grain(x, y, k) % 2u) - (ox && oy ? 1 : 0);
                clearAbove(w, x, y, (std::min)(top, floor) + 1);
                for (int z = (std::max)(floor - 24, (std::min)(top, floor) + 1); z <= floor + height; ++z)
                    w.setBlock(x, y, z, stone(x, y, z, z - floor <= 1 ? 116 : 132, z - floor <= 2), nullptr);
            }
    }
    // The lintel across the gate, a block proud of each stone.
    {
        const int ax = gate[0][0], ay = gate[0][1], bx = gate[1][0], by = gate[1][1];
        const int steps = (std::max)(std::abs(bx - ax), std::abs(by - ay));
        for (int i = -1; i <= steps + 1; ++i) {
            const float t = steps ? float(i) / float(steps) : 0.f;
            const int lx = int(std::lround(ax + (bx - ax) * t)), ly = int(std::lround(ay + (by - ay) * t));
            for (int ox = 0; ox <= 1; ++ox)
                for (int oy = 0; oy <= 1; ++oy)
                    w.setBlock(lx + ox, ly + oy, floor + 5, stone(lx + ox, ly + oy, floor + 5, 136, false), nullptr);
        }
    }
    return true;
}
}}
