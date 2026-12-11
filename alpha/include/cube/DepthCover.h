#pragma once
// 2.2.9: the surface cover over a town's underground floors (TownDepths.cpp carveFloors).
// The player on 2.2.8: "a bunch of the dungeon land spawned overworld". The first floor lies 72
// under the town and its vaults rise to 62 over a floor's bed, so wherever the real ground
// beyond the town fell lower (a valley, river gorge, lake or road cut) a floor's rock shell
// and roof came up through it. support() even raised columns above their own ground, and
// the 2.2.6 guard only held where a column stored open air.
//
// Every carved column now keeps its surface as generated from Cover blocks under its sky
// (the lowest open height within two columns: a first open block, or the top of the stored
// ground) upward. Nothing a floor writes above the stored top survives. A floor whose roof
// reaches into the cover is roofed lower there; one left with less than three blocks of
// headroom under that roof is filled.
#include "cube/Field.h"
#include <algorithm>
#include <vector>

namespace cube { namespace depth_cover {
constexpr int Cover = 10;
constexpr int Unbounded = 1 << 30;
struct Pristine { int base = 0, top = 0, limit = 0; bool on = false; };
// A column's lowest open height as generated (opening: its first non-solid block, or Unbounded).
inline int openHeight(const Field &f, int opening)
{
    int s = opening;
    if (f.m_size > 0) s = (std::min)(s, f.m_baseZ + f.m_size);
    return s;
}
// Remembers a column before the floors are carved into it. sky: the lowest open height round it.
inline Pristine keep(const Field &field, int sky, std::vector<Block> &kept)
{
    Pristine p;
    kept.clear();
    if (sky >= Unbounded || field.m_size <= 0) return p;
    p.on = true; p.base = field.m_baseZ; p.top = field.m_baseZ + field.m_size; p.limit = sky - Cover;
    for (int h = (std::max)(p.limit, p.base); h < p.top; ++h) kept.push_back(field.m_blocks[h - p.base]);
    return p;
}
// After the floors are carved: the cover and everything over it as generated; shell(h) is the
// rock for a height under the column's old base (which read as solid rock before).
template <class Shell> void seal(Field &field, const Pristine &p, const std::vector<Block> &kept, Shell shell)
{
    if (!p.on) return;
    if (field.m_baseZ + field.m_size > p.top) field.resize((std::max)(0, p.top - field.m_baseZ), 0);
    const int from = (std::max)(p.limit, p.base);
    for (int h = p.limit; h < p.top; ++h) {
        if (h < field.m_baseZ || h >= field.m_baseZ + field.m_size) continue;
        field.m_blocks[h - field.m_baseZ] = h < p.base ? shell(h) : kept[std::size_t(h - from)];
    }
    // A floor left with less than three blocks of headroom under its new roof is filled.
    const int roof = (std::min)(p.limit, field.m_baseZ + field.m_size) - 1;
    if (roof < field.m_baseZ || field.m_blocks[roof - field.m_baseZ].isSolid()) return;
    int g = roof;
    while (g >= field.m_baseZ && !field.m_blocks[g - field.m_baseZ].isSolid()) --g;
    if (roof - g >= 3) return;
    for (int h = (std::max)(field.m_baseZ, g + 1); h <= roof; ++h) field.m_blocks[h - field.m_baseZ] = shell(h);
}
}} // namespace cube::depth_cover
