#pragma once
// Patch 731: where the grand capitals stand.
//
// The player, 2026-12-09, of a capital five minutes' walk from the first town: "THIS SHOULDN'T BE HERE. These
// grand cities are supposed to be like insanely fucking high level, super strong adventurers with strong
// gear, high level dungeons, and shit. This is literally in the very first biome and it's the second town
// you find. These are supposed to be like only 1 every few regions/continents. absolutely not supposed to
// be even close to first region kind of city."
//
// Until now one land in three was a regional seat and every seat was a grand capital: twenty to a region.
// A grand capital is now the one seat of a realm, and a realm is three regions by three (24 x 24 lands,
// about 49,000 blocks a side). Every other seat land keeps its town, as a fortified city. A realm's capital:
//   - lies in the third ring of regions out from the first town's or beyond it, so its country is level 22
//     and up (WollayDifficulty.h), and never in the home country or the two rings round it;
//   - stands on land that is clear of the sea for 860 blocks round, and not on a mountainside;
//   - has no river of the country within GrandClearReach of its square: the city is founded on dry ground
//     and makes no water of its own (TownRiver.inl); a river further out stays where the land sends it and
//     the city's wall keeps to its near bank (OrganicStreets.inl grandShape);
//   - is not in Alpha's fire lands nor in the dead lands, nor within 760 blocks of either;
//   - is, of the first few seat lands that pass, the one whose middle stands highest over the land about
//     it, so the old city crowns a rise.
// All of it is read from the world's generation inputs alone (CrownSurvey.h: the seed's own wild surface and
// river field), never from loaded regions, so every zone, the client and the host name the same land in any
// load order. A realm with no fit land has no capital.
#include "cube/CrownSurvey.h"
#include "cube/WollayLands.h"
#include <map>
#include <mutex>
#include <tuple>
#include <vector>

namespace cube { namespace wollay { namespace grandseat {

constexpr int Realm = 24;      // lands across a realm (three regions)
constexpr int MinRing = 3;     // rings of regions out from the home country

struct Seat { bool any = false; int lx = 0, ly = 0, cx = 0, cy = 0; float rise = 0.f; };

// The ring of regions a column lies in (0: the home country), as encounterLevel counts them.
inline int rings(int x, int y)
{
    static constexpr int RegionBlocks = 16384;
    auto regionOf = [](int v) { return v >= 0 ? v / RegionBlocks : -1 - ((-1 - v) / RegionBlocks); };
    auto ring = [&](int v, int starter) {
        const int r = regionOf(v), home = regionOf(starter);
        const bool lowSide = starter - home * RegionBlocks < RegionBlocks / 2;
        const int lo = lowSide ? home - 1 : home, hi = lowSide ? home : home + 1;
        return r < lo ? lo - r : r > hi ? r - hi : 0;
    };
    const int dx = ring(x, StarterX), dy = ring(y, StarterY);
    return (dx > dy ? dx : dy) + ((dx < dy ? dx : dy) / 2);
}
inline void realmOffset(int seed, int &ox, int &oy)
{
    const unsigned off = landHash(unsigned(seed) ^ 0x6772616eu, 7, 13);
    ox = int(off % unsigned(Realm)); oy = int((off >> 8) % unsigned(Realm));
}
inline int realmOf(int land, int offset) { return floorLand(land + offset, Realm); }
// A living world's town centre of land (lx, ly): the middle of its square of the world, 128 on.
inline int townColumn(int land) { return land * BlocksPerSceneryRecord + BlocksPerSceneryRecord / 2 + 128; }

// Whether Alpha's region (rx, ry) is a fire land (lava country under a red sky), replayed from the seeded
// rand() sequence of World::generateRegionRecord as crownsurvey::regionPoint replays its column.
inline bool fireRegion(const crownsurvey::SeedGround &g, int rx, int ry)
{
    unsigned state = unsigned(ry * 1024 + g.seed * 3 + rx + 4234);
    auto draw = [&state]() { state = state * 214013u + 2531011u; return int((state >> 16) & 0x7fffu); };
    const bool atSpawn = rx == g.spawnX / 16384 && ry == g.spawnY / 16384;
    if (atSpawn || draw() % 2) return false;
    draw(); draw();
    if (draw() % 10) return false;
    return crownsurvey::regionPoint(g, rx, ry).height > 0;   // a sea region is never one
}
// How far the fire lands reach a column, 0 to 1: World::blendedFirelands without its small coordinate warp.
inline float fireShare(const crownsurvey::SeedGround &g, int x, int y)
{
    const int x0 = (x - 16384) / 16384, x1 = (x + 16384) / 16384, y0 = (y - 16384) / 16384, y1 = (y + 16384) / 16384;
    double d[3][3]; bool fire[3][3]; bool any = false; double nearest = 1e30;
    for (int i = x0; i <= x1 && i - x0 < 3; ++i) for (int j = y0; j <= y1 && j - y0 < 3; ++j) {
        const auto p = crownsurvey::regionPoint(g, i, j);
        const double dx = double(p.x) - x, dy = double(p.y) - y;
        d[i - x0][j - y0] = dx * dx + dy * dy;
        nearest = (std::min)(nearest, d[i - x0][j - y0]);
        any = (fire[i - x0][j - y0] = fireRegion(g, i, j)) || any;
    }
    if (!any) return 0.f;
    double weights = 0., value = 0.;
    for (int i = 0; i <= x1 - x0 && i < 3; ++i) for (int j = 0; j <= y1 - y0 && j < 3; ++j) {
        const double weight = 1. - (std::min)(1., (d[i][j] - nearest) * 5e-7);
        weights += weight;
        if (fire[i][j]) value += weight;
    }
    return weights > 0. ? float(value / weights) : 0.f;
}

// Whether a wide capital can stand with its square at (x, y), and how far its middle stands over the land about.
inline bool fit(const crownsurvey::SeedGround &g, int x, int y, float &rise)
{
    const float centre = crownsurvey::wild(g, x, y);
    if (centre < 16.f) return false;
    float about = 0.f, lowest = 1e9f, highest = -1e9f; int n = 0;
    for (int i = 0; i < 16; ++i) {
        const float a = float(i) * .3926991f, ca = std::cos(a), sa = std::sin(a);
        for (int reach : {215, 430, 860}) {
            const float h = crownsurvey::wild(g, x + int(ca * float(reach)), y + int(sa * float(reach)));
            if (h < 5.f) return false;                       // the sea, or ground a tide could reach
            if (reach < 860) { lowest = (std::min)(lowest, h); highest = (std::max)(highest, h); }
            if (reach == 430) { about += h; ++n; }
        }
    }
    if (highest - centre > 80.f || centre - lowest > 70.f) return false;   // a mountainside or a cliff's lip
    // No river of the country through the city's heart. The field is Alpha's own without its record terms
    // (a town lifts it and a road fords it, neither of which is known here), so this errs toward "wet".
    constexpr int R = GrandClearReach;
    for (int pass = 0; pass < 2; ++pass) {
        const int step = pass ? 32 : 96;                      // a coarse look first: most wet land fails it
        for (int dx = -R; dx <= R; dx += step) for (int dy = -R; dy <= R; dy += step) {
            if (dx * dx + dy * dy > R * R) continue;
            if (crownsurvey::riverField(g, x + dx, y + dy) < .065f) return false;
        }
    }
    // Not in the fire lands or the dead lands: a realm's seat among lava and ash under a red sky reads as a
    // ruin, not a capital (the first hidden look at one, 2026-12-09, stood on lava). The country is read at the
    // square and round the wards.
    for (int i = -1; i < 8; ++i) {
        const float a = float(i) * .7853982f;
        const int px = i < 0 ? x : x + int(std::cos(a) * 760.f), py = i < 0 ? y : y + int(std::sin(a) * 760.f);
        if (fireShare(g, px, py) > .02f) return false;
        const Land land = landAt(g.seed, px, py, g.compact, true);
        for (int k = 0; k < land.mixCount; ++k) if (land.mixBiome[k] == DeadLands) return false;
    }
    rise = centre - about / float(n);
    return true;
}

// The one capital of realm (rx, ry) of this world, if it has one.
inline Seat realmSeat(const crownsurvey::SeedGround &g, int rx, int ry)
{
    using Key = std::tuple<int, int, int, int, int>;
    const Key key{g.seed, g.height[0], g.river[0], rx, ry};
    thread_local Key lastKey{0, 0, 0, 1 << 30, 0}; thread_local Seat last;
    if (key == lastKey) return last;
    static std::mutex lock; static std::map<Key, Seat> book;
    {
        std::lock_guard<std::mutex> hold(lock);
        auto it = book.find(key);
        if (it != book.end()) { last = it->second; lastKey = key; return last; }
    }
    int ox, oy;
    realmOffset(g.seed, ox, oy);
    struct Candidate { unsigned order; int lx, ly; };
    std::vector<Candidate> list;
    for (int lx = rx * Realm - ox; lx < (rx + 1) * Realm - ox; ++lx)
        for (int ly = ry * Realm - oy; ly < (ry + 1) * Realm - oy; ++ly) {
            if (lx < 1 || ly < 1) continue;
            Land land{};
            land.x = lx; land.y = ly;
            if (!spacedRegionalSeat(unsigned(g.seed), land)) continue;
            if (rings(townColumn(lx), townColumn(ly)) < MinRing) continue;
            list.push_back({landHash(unsigned(g.seed) ^ 0x63617069u, lx, ly), lx, ly});
        }
    std::sort(list.begin(), list.end(), [](const Candidate &a, const Candidate &b) {
        return a.order != b.order ? a.order < b.order : a.lx != b.lx ? a.lx < b.lx : a.ly < b.ly; });
    Seat out;
    int passed = 0;
    for (const auto &c : list) {
        float rise = 0.f;
        if (!fit(g, townColumn(c.lx), townColumn(c.ly), rise)) continue;
        if (!out.any || rise > out.rise) { out.any = true; out.lx = c.lx; out.ly = c.ly; out.rise = rise;
                                           out.cx = townColumn(c.lx); out.cy = townColumn(c.ly); }
        if (++passed >= 4) break;
    }
    std::lock_guard<std::mutex> hold(lock);
    if (book.size() > 4096) book.clear();
    book[key] = out;
    last = out; lastKey = key;
    return out;
}
// Whether land (lx, ly) holds its realm's capital.
inline bool is(const crownsurvey::SeedGround &g, int lx, int ly)
{
    int ox, oy;
    realmOffset(g.seed, ox, oy);
    const Seat s = realmSeat(g, realmOf(lx, ox), realmOf(ly, oy));
    return s.any && s.lx == lx && s.ly == ly;
}
// The capital nearest a column among the realms within `span` of its own, or one with any false.
inline Seat nearest(const crownsurvey::SeedGround &g, int x, int y, int span = 2)
{
    int ox, oy;
    realmOffset(g.seed, ox, oy);
    const int rx = realmOf(floorLand(x, BlocksPerSceneryRecord), ox), ry = realmOf(floorLand(y, BlocksPerSceneryRecord), oy);
    Seat best; double bestD = 0.;
    for (int i = rx - span; i <= rx + span; ++i) for (int j = ry - span; j <= ry + span; ++j) {
        const Seat s = realmSeat(g, i, j);
        if (!s.any) continue;
        const double d = std::hypot(double(s.cx - x), double(s.cy - y));
        if (!best.any || d < bestD) { best = s; bestD = d; }
    }
    return best;
}

}}}
