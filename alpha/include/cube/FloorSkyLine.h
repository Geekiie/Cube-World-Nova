#pragma once
// 2.2.12 floor skies: where a themed town floor's sky begins (deep_floors::skies, FloorSky.inl). Shared by the
// renderer (FloorSky.inl's clip plane) and the chunk mesher (town_depths::skyHideTable), so both cut the
// same land at the same heights. Render only: nothing here changes a block, collision or the server.
//
// Over the arrival (the grand stair and its Landing on the first floor, the cup and its lift below) the rock
// stays shut; beyond it the cut opens over 45 rows to the theme's sky line (blocks over the floor's datum),
// following the land's shared descent row by row (CavernLandscape.inl landscape::descent).
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cube { namespace floor_sky_line {
constexpr float KeepHeight = 66.f;   // over the datum: above every roof (pitch-10 = 62), nothing is cut
constexpr float Shut = 400.f;        // over the datum: "no cut" over the arrival
inline float ease(float t) { t = (std::min)(1.f, (std::max)(0.f, t)); return t * t * (3.f - 2.f * t); }
// landscape::frontier and landscape::descent, re-stated (CavernRelief.h is not a renderer include).
inline int frontier(bool north, int v) { return north ? v - 44 : -44 - v; }
inline float descent(bool north, int v)
{
    const int e = frontier(north, v);
    return e <= 100 ? 0.f : float(std::lround(24.f * ease(float(e - 100) / 140.f)));
}
// 0 over the arrival, 1 where the sky is fully open. The first floor (top) keeps its rock over the grand
// stair and the Landing (frontier -53..66) and a little round them; a deeper floor over its cup, where the
// lift and the stair camp are (frontier -118..0, the lift's landings at -80 and -8). Each opens over 45 rows.
inline float openness(bool north, int v, bool top)
{
    const int e = frontier(north, v);
    const int behind = top ? -60 : -90, ahead = top ? 70 : 6;   // (Windows reserves near and far)
    return e > ahead ? ease(float(e - ahead) / 45.f) : e < behind ? ease(float(behind - e) / 45.f) : 0.f;
}
// Where the floor above may begin over row v (its lowest ground, -9 under its datum, with the descent).
// Patch 712: level, a linked floor (no shared descent; v counted from its own origin).
inline int above(bool north, int v, bool level = false) { return 72 - 9 - (level ? 0 : int(descent(north, v))); }
// The cut over floor-local row v, in blocks over the floor's datum.
inline float cut(bool north, int v, int line, bool top, bool level = false)
{
    const float open = openness(north, v, top);
    if (open <= 0.f)
        return Shut;
    return -(level ? 0.f : descent(north, v)) + KeepHeight + (float(line) - KeepHeight) * open;
}
// The mesher also leaves out an open cell's own roof (its overhang curving down into the walls) where the
// sky is open enough; the edge wanders a little from column to column so the cave mouth is ragged.
inline bool roofless(bool north, int u, int v, bool top)
{
    unsigned h = unsigned(u / 6) * 0x9e3779b1u ^ unsigned(v / 6) * 0x85ebca6bu;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12;
    return openness(north, v, top) > .35f + .30f * float(h & 1023u) / 1023.f;
}
// The renderer's published state for the mesher: the town and floor under a sky whose overhangs are
// hidden (0: none). 28 bits per coordinate, 4 for the floor, bit 60 set.
inline uint64_t pack(int townX, int townY, int floor)
{
    return uint64_t(uint32_t(townX) & 0xfffffffu) | (uint64_t(uint32_t(townY) & 0xfffffffu) << 28) |
           (uint64_t(uint32_t(floor) & 15u) << 56) | (uint64_t(1) << 60);
}
inline int townX(uint64_t key) { return int(key & 0xfffffffu); }
inline int townY(uint64_t key) { return int((key >> 28) & 0xfffffffu); }
inline int floorOf(uint64_t key) { return int((key >> 56) & 15u); }
// The cut of the chunk being meshed (GameController::updateChunk sets it on the chunk thread for the
// length of one chunk): per column of a Side x Side window from (x0, y0), the absolute heights between
// which the rock is left out (from, until: the floor's own rock up to where the floor above may begin;
// the clip plane hides what stands higher, so the surface and the floors above keep their meshes for
// when the traveler goes back up). The corner shading (GameControllerShading.cpp) lights a face it bares
// as open air.
struct MeshCut {
    enum { Margin = 3, Side = 32 + 2 * Margin };
    const int *from = nullptr, *until = nullptr;
    int x0 = 0, y0 = 0;
    int light = 176;   // the open air's light level for the shading (MinimumBlockLight..255)
    bool hides(int x, int y, int z) const
    {
        const int i = x - x0, j = y - y0;
        return from && i >= 0 && j >= 0 && i < Side && j < Side && z >= from[j * Side + i] && z < until[j * Side + i];
    }
};
inline const MeshCut *&meshCut() { thread_local const MeshCut *cut = nullptr; return cut; }
// Whether a chunk (32-block coordinates) can hold a column of the town's lands (generously: every land
// lies within 320 blocks across and 540 along of its tower).
inline bool covers(uint64_t key, int chunkX, int chunkY)
{
    if (!key)
        return false;
    const int x = chunkX * 32 + 16, y = chunkY * 32 + 16;
    return std::abs(x - townX(key)) <= 380 && std::abs(y - townY(key)) <= 760;   // patch 712: the linked lands' box
}
}}
