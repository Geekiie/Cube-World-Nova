#pragma once
// 2.2.20 (the player: "It doesn't show the continent youre in in the world selection"): the world list's
// preview model is the continent round the traveler's last place in that world, built from the world's
// seed alone (no save, no chart, no map file).
//
// Before, the preview was the voxel model of the one map tile under the traveler, read back from the
// traveler's own chart in Save/map_<name>.db ("last-preview", written only when leaving the world to the
// menu or closing the game). Any of these left the left half of the card empty: another character's chart
// (charts are per traveler: the player's two worlds were played by two characters), a world never left through
// the menu, the traveler underground (the tile under a cavern floor is never "visited", so the row holds
// no model), and a world created and not yet played. And it was one 256-block zone, never a continent.
//
// The land is the one terrainProfile lays (revision-7 living worlds: SeaCountry.h's continent field over
// Alpha's region land share, the same test as sea::crossesSea; older worlds: Alpha's region land share
// alone), sampled every 384 blocks over 56 x 56 cells (21.5 km), with the generation seed World::setup
// draws (MSVC rand() after srand(seed), % 100000). The landmass the traveler stands on (or the nearest
// within 1.5 km) is flood-filled and raised with beaches, lowlands, uplands and peaks; other lands stay
// low and grey-green, the sea is blue (lighter in the shallows), and a gold pin marks the traveler.
#include "cube/SeaCountry.h"
#include "cube/Sprite.h"
#include "cube/WorldDimensions.h"
#include <algorithm>
#include <cstdlib>
#include <vector>

namespace cube { namespace continent {

constexpr int Cells = 56, Spacing = 384;

// World::setup: srand(seed); m_generationSeed = rand() % 100000 (MSVC's rand).
inline int generationSeed(int seed)
{
    const unsigned state = unsigned(seed) * 214013u + 2531011u;
    return int(((state >> 16) & 0x7fffu) % 100000u);
}

struct Cell { bool land = false; float lift = 0.f; };

inline Cell sample(int generation, int x, int y, bool seas)
{
    Cell c;
    constexpr int low = int(BlocksPerRegion), high = int(BlocksPerWorld) - int(BlocksPerRegion);
    x = (std::max)(low, (std::min)(high, x));
    y = (std::max)(low, (std::min)(high, y));
    float share = sea::alphaLandShare(generation, x, y);
    if (!seas) {
        c.land = share > .5f;
        c.lift = share - .5f;
        return c;
    }
    sea::Column k = sea::column(generation, x, y);
    float base = 0.f;
    sea::home(k, base, share);
    const float d = sea::Line - k.c;
    c.land = d <= 0.f || (d > .02f && k.island > .08f);
    c.lift = d <= 0.f ? -d : .02f;
    return c;
}

// The preview model (owned by the caller), or null without a device. seas: a revision-7 living world.
inline Sprite *build(IDirect3DDevice9 *device, int seed, int centerX, int centerY, bool seas, bool travelerPin)
{
    const int generation = generationSeed(seed);
    const int n = Cells;
    std::vector<Cell> grid(size_t(n) * n);
    auto at = [&](int i, int j) -> Cell & { return grid[size_t(j) * n + i]; };
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i)
            at(i, j) = sample(generation, centerX + (i - n / 2) * Spacing, centerY + (j - n / 2) * Spacing, seas);
    // The traveler's landmass: from the middle cell, or the nearest land cell within four.
    std::vector<unsigned char> mine(size_t(n) * n, 0);
    int si = -1, sj = -1, best = 1 << 30;
    for (int dj = -4; dj <= 4; ++dj)
        for (int di = -4; di <= 4; ++di) {
            const int i = n / 2 + di, j = n / 2 + dj;
            if (at(i, j).land && di * di + dj * dj < best) { best = di * di + dj * dj; si = i; sj = j; }
        }
    if (si >= 0) {
        std::vector<int> stack{sj * n + si};
        mine[size_t(sj) * n + si] = 1;
        while (!stack.empty()) {
            const int c = stack.back(); stack.pop_back();
            const int i = c % n, j = c / n;
            const int ni[4] = {i - 1, i + 1, i, i}, nj[4] = {j, j, j - 1, j + 1};
            for (int k = 0; k < 4; ++k) {
                if (ni[k] < 0 || nj[k] < 0 || ni[k] >= n || nj[k] >= n) continue;
                const size_t q = size_t(nj[k]) * n + ni[k];
                if (mine[q] || !grid[q].land) continue;
                mine[q] = 1;
                stack.push_back(nj[k] * n + ni[k]);
            }
        }
    }
    // Distance to the other kind (land to sea, sea to land), up to 3 cells: beaches and shallows.
    auto edge = [&](int i, int j) {
        const bool land = at(i, j).land;
        for (int r = 1; r <= 3; ++r)
            for (int dj = -r; dj <= r; ++dj)
                for (int di = -r; di <= r; ++di) {
                    if ((std::max)(std::abs(di), std::abs(dj)) != r) continue;
                    const int a = i + di, b = j + dj;
                    if (a < 0 || b < 0 || a >= n || b >= n) continue;
                    if (at(a, b).land != land) return r;
                }
        return 4;
    };
    if (!device) return nullptr;
    // Keep the fine differences between ridges. The old min(5, lift * 16) cut
    // every cell above .3125 to a single plane, even far from the snow line.
    auto terrainHeight = [seas](const Cell &c) {
        return 2 + int((std::max)(0.f, c.lift) * (seas ? 13.f : 9.f) + .5f);
    };
    int tallest = 2;
    for (size_t q = 0; q < grid.size(); ++q)
        if (mine[q]) tallest = (std::max)(tallest, terrainHeight(grid[q]));
    const int pinRoom = tallest + 2;
    Sprite *sprite = new Sprite(device, false);
    sprite->resize(n, n, pinRoom);
    typedef plasma::Vector<3, unsigned char> Rgb;
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const Cell &c = at(i, j);
            const int e = edge(i, j);
            int h = 1;
            Rgb color;
            if (!c.land) {
                const int t = 4 - e; // 3 by the coast .. 0 far out
                color = Rgb((unsigned char)(34 + 14 * t), (unsigned char)(78 + 22 * t), (unsigned char)(148 + 18 * t));
            } else if (!mine[size_t(j) * n + i]) {
                h = 2;
                color = Rgb(104, 122, 104);
            } else {
                h = terrainHeight(c);
                if (e == 1 && h <= 3) { color = Rgb(203, 187, 135); h = 2; }
                else if (h >= 11) color = Rgb(142, 157, 168);
                else if (h >= 9) color = Rgb(116, 129, 127);
                else if (h >= 7) color = Rgb(102, 128, 92);
                else if (h >= 4) color = Rgb(79, 139, 72);
                else color = Rgb(100, 161, 80);
            }
            for (int z = 0; z < h; ++z) sprite->voxel(i, j, z) = color;
            if (h >= 11) {
                // Snow is a cap. The exposed cliff below keeps its rock colour.
                const int frost = (std::min)(18, (h - 11) * 4);
                sprite->voxel(i, j, h - 1) = Rgb(156 + frost, 177 + frost, 189 + frost);
            }
        }
    // The traveler: a gold pin over the middle.
    for (int z = 0; travelerPin && z < pinRoom; ++z)
        if (sprite->voxel(n / 2, n / 2, z) == Sprite::s_emptyVoxel) {
            for (int k = z; k < z + 2; ++k) sprite->voxel(n / 2, n / 2, k) = Rgb(250, 214, 96);
            break;
        }
    sprite->updateMesh();
    return sprite;
}

}} // namespace cube::continent
