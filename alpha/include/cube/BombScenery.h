#pragma once
// Patch 712 (the player, 2026-12-07: "I was really dissapointed that bombs didn't blow up environmental
// stuff. Like I get not being able to blow up the walls, but it should at least blow up trees, 1
// layer of the ground, rocks, etc."). Beside the blocks marked destructible, a bomb's burst clears
// the scenery within about five blocks of it:
// - wood and leaves of a tree (wood only where leaves stand over or beside it, so a timber frame
//   with no crown is left alone);
// - the top layer of natural ground (grass, earth, sand, snow, bare rock);
// - a rock or mound standing up to four blocks above the ground around it, taken down with that
//   layer.
// Walls, cliffs, buildings, roads, ore the bomb is too weak for, ground with water beside it and
// ground with nothing beneath it are left as they are. Air it opens below sea level stays dry
// where the place was dry (the interior flag), as the cave seals do.
#include "cube/Block.h"
#include "cube/ServerUpdates.h"
#include <algorithm>
#include <climits>
#include <vector>

namespace cube { namespace bomb_scenery {
constexpr int Reach = 5;
constexpr int Span = 2 * Reach + 1;
constexpr int Tallest = 4; // a rock or mound this far above the ground around it still goes
inline bool natural(int t) { return t == BlockGrass || t == BlockGround || t == BlockSand || t == BlockSnow || t == BlockRock; }
inline bool wood(int t) { return t == BlockTree || t == BlockLeaves; }

template <class W> bool clear(W &w, const plasma::Vector<3, int> &c, ServerUpdates &out, int day, const Block &air)
{
    bool any = false;
    int shown = 0;
    const auto at = [&](int x, int y, int z) -> const Block & { return w.getBlock(x, y, z, nullptr); };
    const auto dryAir = [&](int x, int y, int z, const Block &b) {
        if (z > 0) return false;
        if (b.isInterior()) return true;
        static const int n[6][3] = {{0, 0, 1}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, -1}};
        for (const auto &d : n) {
            const Block &o = at(x + d[0], y + d[1], z + d[2]);
            if (o.blockType() == BlockAir && o.isInterior()) return true;
        }
        return false;
    };
    const auto take = [&](int x, int y, int z, const Block &b) {
        const Block was = b;
        ServerUpdates::BlockPacket change;
        change.position = plasma::Vector<3, int>(x, y, z);
        change.day = day;
        if (dryAir(x, y, z, was)) {
            change.block = Block(air.color, BlockAir | (1 << BlockFlagInterior));
            w.setBlock(x, y, z, change.block, nullptr);
        } else {
            change.block = air;
            w.destroyBlock(x, y, z);
        }
        out.blocks.push_back(change);
        if ((shown++ & 3) == 0) { // a quarter of the blocks throw debris: a tree's crown is hundreds
            ServerUpdates::ParticlePacket debris;
            debris.position = plasma::Vector<3, Fixed>(plasma::Vector<3, int>(x, y, z));
            debris.size = 0.5f;
            debris.color = plasma::Vector<4, float>(was.color[0] / 255.0f, was.color[1] / 255.0f, was.color[2] / 255.0f, 1.0f);
            debris.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 10.0f);
            debris.count = 3;
            out.particles.push_back(debris);
        }
        any = true;
    };

    // Trees. A column counts as crowned when leaves stand in it from just under the blast to well
    // over it; wood goes where its own column or one within two blocks is crowned.
    constexpr int Wide = Span + 4;
    bool crowned[Wide][Wide] = {};
    for (int i = 0; i < Wide; ++i)
        for (int j = 0; j < Wide; ++j)
            for (int dz = -Reach - 2; dz <= Reach + 30 && !crowned[i][j]; ++dz)
                crowned[i][j] = at(c[0] + i - Reach - 2, c[1] + j - Reach - 2, c[2] + dz).blockType() == BlockLeaves;
    for (int dx = -Reach; dx <= Reach; ++dx)
        for (int dy = -Reach; dy <= Reach; ++dy)
            for (int dz = -Reach; dz <= Reach; ++dz) {
                if (dx * dx + dy * dy + dz * dz >= 30) continue;
                const int x = c[0] + dx, y = c[1] + dy, z = c[2] + dz;
                const Block &b = at(x, y, z);
                const int t = b.blockType();
                if (!wood(t) || b.isDestructible()) continue; // the marked ones went with the burst
                if (t == BlockTree) {
                    bool tree = false;
                    for (int i = dx + Reach; i <= dx + Reach + 4 && !tree; ++i)
                        for (int j = dy + Reach; j <= dy + Reach + 4 && !tree; ++j) tree = crowned[i][j];
                    if (!tree) continue;
                }
                take(x, y, z, b);
            }

    // Ground. Each column's surface is its first natural block with open air over it, looking down
    // from the top of the blast (through a tree's crown, never through a roof or a road).
    int surface[Span][Span];
    std::vector<int> heights;
    for (int dx = -Reach; dx <= Reach; ++dx)
        for (int dy = -Reach; dy <= Reach; ++dy) {
            int &s = surface[dx + Reach][dy + Reach];
            s = INT_MIN;
            if (dx * dx + dy * dy >= 30) continue;
            for (int dz = Reach; dz >= -Reach; --dz) {
                const Block &b = at(c[0] + dx, c[1] + dy, c[2] + dz);
                if (!b.isSolid()) continue;
                const int t = b.blockType();
                if (wood(t)) continue;
                if (at(c[0] + dx, c[1] + dy, c[2] + dz + 1).blockType() != BlockAir) continue; // inside rock, or wet
                if (natural(t) && !b.isDestructible()) s = c[2] + dz;
                break;
            }
            if (s != INT_MIN) heights.push_back(s);
        }
    if (heights.empty()) return any;
    std::nth_element(heights.begin(), heights.begin() + heights.size() / 2, heights.end());
    const int ground = heights[heights.size() / 2];
    for (int dx = -Reach; dx <= Reach; ++dx)
        for (int dy = -Reach; dy <= Reach; ++dy) {
            const int s = surface[dx + Reach][dy + Reach];
            if (s == INT_MIN || s - ground > Tallest) continue;
            const int x = c[0] + dx, y = c[1] + dy, low = (std::min)(s, ground);
            if (!at(x, y, low - 1).isSolid()) continue; // a slab or bridge: nothing under it to stand on
            bool wet = false;
            static const int side[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (int z = low; z <= s && !wet; ++z)
                for (const auto &d : side) wet = wet || at(x + d[0], y + d[1], z).blockType() == BlockWater;
            if (wet) continue;
            for (int z = s; z >= low; --z) {
                const Block &b = at(x, y, z);
                if (!natural(b.blockType()) || b.isDestructible()) break;
                take(x, y, z, b);
            }
        }
    return any;
}
}} // namespace cube::bomb_scenery
