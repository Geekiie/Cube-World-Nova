#pragma once
// 2.2.12 seas and coasts (revision 7 living worlds). The player: "I haven't found a single ocean biome
// yet ... Ocean biomes should be more common so it feels like the world is actual continents,
// but don't go overboard with it."
//
// Alpha's only seas are whole 16,384-block regions whose record height came out negative. A
// living world begins 48 km west of the Crown in a region that Alpha forces to be land, and the
// nearest other region column is about 8 km away, so a traveler practically never met one.
//
// Here a continent field, a pure function of the world seed and the column, lays seas and
// coasts over the land a few thousand blocks across: domain-warped value noise at 7.2 km,
// 2.6 km and 900 m. Where it falls under the sea line the ground is drawn first down to a
// coastal plain a few blocks above the water (beaches, from Alpha's own shore sand under z 15),
// or held high to the very edge on cliff coasts (a slow noise picks which), then into shallows
// and on to a deep floor about a kilometre out. Islands rise from the deep water.
//
// The home country is kept: the Crown square, the west radial to the starter village, the
// starter's own country and every Alpha region column (the region's first town) stay land, and
// any Alpha sea region there is lifted. A seeded bay lies 4.6-7.8 km from the starter, so a
// coast is within reach of the first village without crowding it.
//
// terrainProfile (WorldGeneration.cpp) and crownsurvey::wild (CrownSurvey.h) both call
// column/home/coast, so the Crown roads, towns and terrain agree on every peer. No loaded
// state is read. Older revisions never call it.
#include "cube/Noise.h"
#include "cube/WorldDimensions.h"
#include <algorithm>
#include <atomic>
#include <cmath>

namespace cube { namespace sea {

constexpr int Mid = worldBlockCoordinate(0);
constexpr int StartX = Mid - 24 * BlocksPerSceneryRecord + 1152, StartY = Mid + 1152;
constexpr float Line = -.20f;  // the sea line on the continent field (about 27% of open country)

inline unsigned hash(unsigned seed, int x, int y)
{
    unsigned h = seed ^ (unsigned(x) * 0x9e3779b9u) ^ (unsigned(y) * 0x85ebca6bu);
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu;
    return h ^ (h >> 16);
}
inline float ease(float t) { t = t < 0.f ? 0.f : t > 1.f ? 1.f : t; return t * t * (3.f - 2.f * t); }
// 1 inside `full` blocks, easing to 0 at full+fade.
inline float within(float d, float full, float fade) { return 1.f - ease((d - full) / fade); }

// Alpha's region landscape column (World::generateRegionRecord), replayed from its seeded MSVC
// rand() draws without the height noise. Living worlds start at (StartX, StartY).
inline void regionColumn(int seed, int rx, int ry, int &cx, int &cy)
{
    unsigned state = unsigned(ry * 1024 + seed * 3 + rx + 4234);
    auto draw = [&state]() { state = state * 214013u + 2531011u; return int((state >> 16) & 0x7fffu); };
    const bool atSpawn = rx == StartX / BlocksPerRegion && ry == StartY / BlocksPerRegion;
    if (draw() % 2 && !atSpawn) { draw(); draw(); draw(); draw(); }
    else { draw(); draw(); if (!atSpawn && draw() % 10 == 0) { draw(); draw(); } }
    if (atSpawn) { cx = StartX; cy = StartY; }
    else {
        cy = ry * BlocksPerRegion + draw() % 15360 + 512;
        cx = rx * BlocksPerRegion + 512 + draw() % 15360;
    }
    cx = cx / 2048 * 2048 + 1024; cy = cy / 2048 * 2048 + 1024;
}

struct Column {
    float c = 1.f;       // continent field after the home guard and the bay (sea where c < Line)
    float guard = 0.f;   // 1 in the kept home country
    float cliff = 0.f;   // 1 on a cliff coast
    float plain = 4.f;   // the coastal plain's height above the water
    float island = 0.f;  // island lift field (> 0 raises the deep floor)
};

// The kept home country: 1 inside, easing out.
inline float homeGuard(int seed, int x, int y)
{
    const float fx = float(x), fy = float(y);
    float g = 0.f;
    // The Crown square and its rings (radials end ~6.2 km out).
    const float cheb = (std::max)(std::fabs(fx - float(Mid)), std::fabs(fy - float(Mid)));
    g = (std::max)(g, within(cheb, 6800.f, 1500.f));
    // The west radial from the starter village to the Crown, with the pilgrim courts on it.
    if (x > StartX - 4000 && x < Mid + 2000) {
        const float along = fx < float(StartX) ? float(StartX) - fx : 0.f;
        g = (std::max)(g, within((std::max)(std::fabs(fy - float(Mid)), along), 1000.f, 1200.f));
    }
    // The starter's own country (the meadow reaches 2.9 km).
    const float sx = fx - float(StartX), sy = fy - float(StartY);
    g = (std::max)(g, within(std::sqrt(sx * sx + sy * sy), 3200.f, 1500.f));
    // Every Alpha region column: the region's first town stands there.
    const int rx0 = (x - BlocksPerRegion) / BlocksPerRegion, ry0 = (y - BlocksPerRegion) / BlocksPerRegion;
    for (int rx = rx0; rx <= rx0 + 2; ++rx)
        for (int ry = ry0; ry <= ry0 + 2; ++ry) {
            if (rx < 0 || ry < 0 || rx >= RegionsPerWorld || ry >= RegionsPerWorld) continue;
            int cx, cy;
            regionColumn(seed, rx, ry, cx, cy);
            const float dx = fx - float(cx), dy = fy - float(cy);
            if (std::fabs(dx) > 2000.f || std::fabs(dy) > 2000.f) continue;
            g = (std::max)(g, within(std::sqrt(dx * dx + dy * dy), 1150.f, 700.f));
        }
    return g;
}

// The seeded bay near the starter: 1 at its heart.
inline float homeBay(int seed, int x, int y, float *centreX = nullptr, float *centreY = nullptr)
{
    // West, north-west, south-west, north or south of the first village (east is the Crown road).
    static const float bearings[5][2] = {{-1.f, 0.f}, {-.7071f, -.7071f}, {-.7071f, .7071f}, {0.f, -1.f}, {0.f, 1.f}};
    const auto &b = bearings[hash(unsigned(seed), 3307, 41) % 5u];
    const float bx = float(StartX) + b[0] * 6200.f, by = float(StartY) + b[1] * 6200.f;
    if (centreX) *centreX = bx;
    if (centreY) *centreY = by;
    const float dx = float(x) - bx, dy = float(y) - by;
    return within(std::sqrt(dx * dx + dy * dy), 1500.f, 1700.f);
}

inline Column column(int seed, int x, int y)
{
    Column k;
    const unsigned h = hash(unsigned(seed), 5101, 77);
    const double ox = double(h % 40000u) + 1000.0, oy = double((h >> 16) % 40000u) + 1000.0;
    const double fx = x, fy = y;
    const double wx = noise(ox + fx / 4300.0, oy + fy / 4300.0) * 1300.0;
    const double wy = noise(ox + 913.0 + fx / 4300.0, oy + 577.0 + fy / 4300.0) * 1300.0;
    const double px = fx + wx, py = fy + wy;
    float c = .58f * noise(ox + 311.0 + px / 7200.0, oy + 97.0 + py / 7200.0) +
              .30f * noise(ox + 733.0 + px / 2600.0, oy + 1901.0 + py / 2600.0) +
              .09f * noise(ox + 57.0 + px / 900.0, oy + 3803.0 + py / 900.0);
    k.guard = homeGuard(seed, x, y);
    // The guard holds the field above the sea line and its coastal plain; the bay pulls it under.
    c += k.guard * ((std::max)(c, Line + .11f) - c);
    const float bay = homeBay(seed, x, y) * (1.f - k.guard);
    c += bay * ((std::min)(c, Line - .16f) - c);
    k.c = c;
    k.cliff = ease((noise(ox + 5003.0 + fx / 1700.0, oy + 5011.0 + fy / 1700.0) - .12f) / .30f);
    k.plain = 3.f + 2.5f * float(noise(ox + 7001.0 + fx / 260.0, oy + 7013.0 + fy / 260.0));
    const float isle = .72f * noise(ox + 9001.0 + fx / 640.0, oy + 9013.0 + fy / 640.0) +
                       .28f * noise(ox + 9101.0 + fx / 210.0, oy + 9113.0 + fy / 210.0);
    k.island = isle - .58f;
    return k;
}

// Alpha's sea regions (a negative region height, weighed by landShare) no longer drown 16 km at a
// stroke: their ground is lifted like any land and the continent field, pulled well under the sea
// line there, draws their coasts. They stay the widest oceans, with archipelagos where the field
// peaks. Inside the kept home country they are land outright.
inline void home(Column &k, float &baseHeight, float &landShare)
{
    const float ocean = 1.f - landShare;
    if (!(ocean > 0.f)) return;
    k.c -= .24f * ocean * (1.f - k.guard);
    baseHeight += ocean * ((std::max)(baseHeight, 24.f) - baseHeight);
    landShare = 1.f;
}

// The finished height of a column of ground `height` (before the relief landforms).
inline float coast(const Column &k, float height)
{
    const float d = Line - k.c; // > 0 at sea
    const float landBand = .075f * (1.f - k.cliff) + .007f * k.cliff;
    const float seaBand = .022f * (1.f - k.cliff) + .006f * k.cliff;
    if (d <= -landBand) return height;
    // The land eases down to the coastal plain (a cliff coast keeps its height to the edge).
    const float plain = k.plain - 1.5f * k.cliff;
    float h = height;
    if (height > plain) h = height + (plain - height) * ease((d + landBand) / landBand);
    if (d <= 0.f) return h;
    // Shallows, then the deep floor about a kilometre out.
    const float floor = -4.f - 52.f * ease((d - seaBand) / .20f);
    float bed = h + (floor - h) * ease(d / seaBand);
    // Islands rise from the deeper water.
    if (k.island > 0.f && d > seaBand) {
        const float rise = ease(k.island / .12f) * (-floor + 5.f) + 26.f * ease((k.island - .10f) / .16f);
        bed += rise * ease((d - seaBand) / .05f);
    }
    return bed;
}

// 0 on land, 1 out at sea (the coast's own share), for readers that only need where the sea is.
inline float share(const Column &k) { return ease((Line - k.c) / .02f); }

// The world whose seas the road planner reads (roads::linked has no world). Set by World::setup
// for revision 7 named living worlds, -1 otherwise. Client and host in one process agree.
inline std::atomic<int> &plannedSeed() { static std::atomic<int> seed{-1}; return seed; }

// Alpha's land share at a column (terrainProfile's region weighting, replayed from the seed: the
// region heights of generateRegionRecord at the jittered point), for readers with no world.
inline float alphaLandShare(int seed, int x, int y)
{
    const float px = float(x) + float(noise(y * 0.0005, 3423.0)) * 768.f, py = float(y) + float(noise(x * 0.0005, 23421.0)) * 768.f;
    const int minX = (x - BlocksPerRegion) / BlocksPerRegion, minY = (y - BlocksPerRegion) / BlocksPerRegion;
    float dist[9]; bool wet[9]; int n = 0; float nearest = 0.f;
    for (int i = minX; i <= minX + 2; ++i)
        for (int j = minY; j <= minY + 2; ++j) {
            if (i < 0 || j < 0 || i >= RegionsPerWorld || j >= RegionsPerWorld) continue;
            int cx, cy;
            regionColumn(seed, i, j, cx, cy);
            float base = (noise(i * 1.4 + seed, j * 1.4 + seed + 843.0) + 1.0f) * 100.0f - 70.0f;
            base += noise(i * 4.0 + seed, j * 4.0 + seed + 843.0) * 30.0f;
            const bool atSpawn = i == StartX / BlocksPerRegion && j == StartY / BlocksPerRegion;
            wet[n] = int(base) <= 0 && !atSpawn;
            const float dx = float(cx) - px, dy = float(cy) - py;
            dist[n] = dx * dx + dy * dy;
            if (!n || dist[n] < nearest) nearest = dist[n];
            ++n;
        }
    float weights = 0.f, land = 0.f;
    for (int k = 0; k < n; ++k) {
        float w = 1.f - (std::min)(1.f, (dist[k] - nearest) * 5e-8f);
        w *= w; weights += w; if (!wet[k]) land += w;
    }
    return weights > 0.f ? land / weights : 1.f;
}

// True when the straight line between two towns crosses open sea (more than about 150 blocks of
// it): such towns get no road between them (a ship links them). Remembered per thread.
inline bool crossesSea(int ax, int ay, int bx, int by)
{
    const int seed = plannedSeed().load(std::memory_order_relaxed);
    if (seed < 0) return false;
    if (ax > bx || (ax == bx && ay > by)) { std::swap(ax, bx); std::swap(ay, by); }
    struct Memo { int seed = -1, ax = 0, ay = 0, bx = 0, by = 0; bool sea = false; };
    thread_local Memo memo[64];
    const unsigned slot = hash(unsigned(seed), ax ^ (by * 31), ay ^ (bx * 17)) & 63u;
    Memo &m = memo[slot];
    if (m.seed == seed && m.ax == ax && m.ay == ay && m.bx == bx && m.by == by) return m.sea;
    const double dx = double(bx - ax), dy = double(by - ay), length = std::sqrt(dx * dx + dy * dy);
    const int steps = (std::max)(2, int(length / 48.0));
    int run = 0;
    bool sea = false;
    for (int i = 1; i < steps && !sea; ++i) {
        const double t = double(i) / steps;
        const int x = int(ax + dx * t), y = int(ay + dy * t);
        auto k = column(seed, x, y);
        float base = 0.f, share = alphaLandShare(seed, x, y);
        home(k, base, share);
        if (Line - k.c > .012f && !(k.island > .02f)) { if (++run >= 3) sea = true; }
        else run = 0;
    }
    m = Memo{seed, ax, ay, bx, by, sea};
    return sea;
}

}} // namespace cube::sea
