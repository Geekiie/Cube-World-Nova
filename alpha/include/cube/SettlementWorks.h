#pragma once
// Settlement works (revision 7 organic towns): the buildings and yards a town keeps besides its
// houses, shops and squares, so two places of one size no longer look alike.
//
// The player: "Expand the grand capital cities even more so there's a big castle in the middle on a hill.
// Add a lot more different kinds of structures to the game for all levels of villages and cities so
// there's more visual interest and it stops everything from feeling the same." / "make it so cities
// also have farms with live-stock animals in them for immersion. This would be different to the pet
// district and would be close to where they have the crop/farm section."
//
// Every town picks a few works from its tier's list in a seeded order and stands each on open ground
// that nothing else uses: off the streets, lots, door paths, alleys, quarter pieces, civic lots,
// water, walls, gates and the shared crop fields. A hamlet or village pens its stock beside its crop
// fields; an open market town at its edge; a walled city inside its wall where a pocket is left and
// otherwise in the lee of the wall beyond the outer lane, with a second farm for a seat. The capital's
// castle keeps the civic hall's lot (CapitalCastle.inl), which every other plan already leaves alone.
//
// Pure functions of the plan and its links, cached per town like the lots, so every zone, the client
// and the host agree. Nothing here moves a street, a lot or a house: the works only take what was left.
// SettlementWorks.inl builds them (CityQuarters.inl furnish, after every older object and spawn).
#include "cube/OrganicTown.h"
#include "cube/FarmPlots.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <mutex>
#include <vector>

namespace cube::wollay::works {

// Patch 711 (the player, 2026-12-07: "The clock tower is weird when this is supposed to be a fantasy type rpg" /
// "There needs to be more unique structures, not just buildings"): the clock tower is a beacon tower and the
// bandstand a ring of standing stones, in every town; and a wide capital keeps a mage's spire, colossi, a
// floating isle on its chains, rotundas, a dragon's bones, the Warrens' ruined keeps and the Undercity's gate.
enum Kind { Farm, Windmill, Well, Waystone, Schoolhouse, HayBarn, Granary, Apiary, Dovecote, Watchtower, LumberYard,
            Pond, BeaconTower, StoneCircle, Monument, Bathhouse, Greenhouse, Observatory, Cemetery,
            MageSpire, Colossus, SkyIsle, Rotunda, DragonBones, RuinedKeep, UndercityGate, KindCount };
// What the Undercity's builder last did, for the test harness ("column"): the gate's floor, the ground it
// found ten blocks before the gate, and how many columns of its halls it cut and passed over.
struct UnderStat { std::atomic<int> calls{0}, g{0}, top{0}, carved{0}, skipped{0}; };
inline UnderStat &underStat() { static UnderStat s; return s; }
inline const char *kindName(int kind) {
    static const char *names[] = {"farm", "windmill", "well", "waystone", "schoolhouse", "haybarn", "granary", "apiary",
        "dovecote", "watchtower", "lumberyard", "pond", "beacontower", "stonecircle", "monument", "bathhouse",
        "greenhouse", "observatory", "cemetery", "magespire", "colossus", "skyisle", "rotunda", "dragonbones",
        "ruinedkeep", "undercitygate"};
    return kind >= 0 && kind < KindCount ? names[kind] : "";
}
// Livestock a farm keeps.
enum Stock { Cattle, Sheepfold, Piggery, Mixed, Horses, StockCount };

struct Site {
    int kind = Farm;
    int u = 0, v = 0;            // plan centre
    int across = 0, deep = 0;    // half sizes across its front and from front to back
    int dirU = 0, dirV = 1;      // plan direction its front faces (toward its street)
    unsigned seed = 0;
    bool outside = false;        // beyond a walled town's outer lane
    int stock = Cattle;          // farms
    // Local (a across to the right of the front, b toward the front) to plan.
    int pu(int a, int b) const { return u + a * dirV + b * dirU; }
    int pv(int a, int b) const { return v - a * dirU + b * dirV; }
    int halfU() const { return dirU ? deep : across; }
    int halfV() const { return dirU ? across : deep; }
};
struct Plan { std::vector<Site> sites; bool known = false; };

// The capital's citadel and landmarks stand on its grand precincts (WollayLands.h grandPrecinct).
inline bool castled(const TownPlan &p) { return organic::active(p) && p.size == Capital; }

inline void footprint(int kind, int tier, int &across, int &deep) {
    switch (kind) {
    case Farm: across = tier == 0 ? 8 : tier >= 3 ? 12 : 10; deep = tier == 0 ? 6 : tier >= 3 ? 8 : 7; break;
    case Windmill: across = 5; deep = 5; break;
    case Well: across = 2; deep = 2; break;
    case Waystone: across = 2; deep = 2; break;
    case Schoolhouse: across = 5; deep = 8; break;
    case HayBarn: across = 5; deep = 6; break;
    case Granary: across = 3; deep = 3; break;
    case Apiary: across = 4; deep = 3; break;
    case Dovecote: across = 2; deep = 2; break;
    case Watchtower: across = 3; deep = 3; break;
    case LumberYard: across = 5; deep = 4; break;
    case Pond: across = 6; deep = 5; break;
    case BeaconTower: across = 3; deep = 3; break;
    case StoneCircle: across = 4; deep = 4; break;
    case MageSpire: across = 9; deep = 9; break;
    case Colossus: across = 12; deep = 7; break;
    case SkyIsle: across = 12; deep = 12; break;
    case Rotunda: across = 11; deep = 11; break;
    case DragonBones: across = 14; deep = 7; break;
    case RuinedKeep: across = 6; deep = 6; break;
    case UndercityGate: across = 7; deep = 7; break;
    case Monument: across = 3; deep = 3; break;
    case Bathhouse: across = 6; deep = 7; break;
    case Greenhouse: across = 4; deep = 6; break;
    case Observatory: across = 4; deep = 4; break;
    case Cemetery: across = 8; deep = 7; break;
    default: across = deep = 3; break;
    }
}

inline Plan survey(const TownPlan &p) {
    Plan out;
    if (!organic::active(p)) return out;
    const auto &net = organic::net(p);
    const auto &L = organic::lots(p);
    const auto water = organic::links(p);
    const auto &edge = organic::outline(p);
    out.known = net.known && L.known;
    const int tier = organic::tierIndex(p);
    const bool walled = !openMarketTown(p.size);
    constexpr int G = 2;
    const int R = p.extent + (walled ? 56 : 8), N = (2 * R) / G + 1;
    auto idx = [&](int cu, int cv) { return size_t(cu) * size_t(N) + size_t(cv); };
    auto cellOf = [&](int u) { return (u + R) / G; };
    // 0 open ground inside the town, 1 open ground in the lee of a walled town or in an open
    // settlement's own fields past its last houses (where its crops lie), 2 taken.
    std::vector<unsigned char> state(size_t(N) * size_t(N), 2);
    struct Ray { float u, v, du, dv; };
    std::vector<Ray> roads;
    for (const auto &g : edge.gates) {
        if (!g.valid) continue;
        const float s = g.u * g.du + g.v * g.dv < 0 ? -1.f : 1.f;
        roads.push_back({g.u, g.v, g.du * s, g.dv * s});
    }
    auto gateWay = [&](int u, int v) {
        for (const auto &r : roads) {
            const float du = u - r.u, dv = v - r.v, along = du * r.du + dv * r.dv, across = std::fabs(-du * r.dv + dv * r.du);
            if (along > -26.f && along < 150.f && across < 28.f + (std::max)(0.f, along) * .25f) return true;
        }
        return false;
    };
    for (int cu = 0; cu < N; ++cu) for (int cv = 0; cv < N; ++cv) {
        const int u = -R + cu * G, v = -R + cv * G;
        const float o = std::hypot(float(u), float(v)) - edge.radiusAt(float(u), float(v));
        const bool frame = magnitude(v) <= p.extent - 8 && magnitude(u) <= organic::perimeter(p, v) - 8;
        int s = 2;
        if (walled) {
            if (o < -10.f && frame) s = 0;
            else if (o > 15.f && o < 46.f) s = 1;
        } else if (frame) s = o < 5.f ? 0 : 1;
        if (s == 2) continue;
        if (net.nearest(u, v) <= 3.f || organic::civicLot(p, u, v, 5) || water->wet(u, v)) continue;
        if (organic::towerDistance(p, u, v) < 14.f || gateWay(u, v)) continue;
        if (organic::oldWallGap(p, net, u, v) < 7.f) continue;
        // A town's pond garden and a capital's park and tree.
        if (magnitude(u + p.spacing / 2) < 28 && magnitude(v - p.spacing / 2) < 32) continue;
        state[idx(cu, cv)] = (unsigned char)s;
    }
    auto mark = [&](int u0, int v0, int u1, int v1) {
        for (int cu = (std::max)(0, cellOf(u0)); cu <= (std::min)(N - 1, cellOf(u1) + 1); ++cu)
            for (int cv = (std::max)(0, cellOf(v0)); cv <= (std::min)(N - 1, cellOf(v1) + 1); ++cv) state[idx(cu, cv)] = 2;
    };
    for (const auto &l : L.lots) {
        mark(l.lo[0] - 9, l.lo[1] - 9, l.hi[0] + 9, l.hi[1] + 9);   // with its yard, pen and garden beds
        mark((std::min)(l.door.u, l.street.u) - 3, (std::min)(l.door.v, l.street.v) - 3,
             (std::max)(l.door.u, l.street.u) + 3, (std::max)(l.door.v, l.street.v) + 3);
    }
    for (const auto &a : L.alleys) {
        const float len = std::hypot(a.u1 - a.u0, a.v1 - a.v0);
        for (float s = -2.f; s <= len + 20.f; s += 2.f) {   // and its sewer's cistern past the far end
            const float t = len > 0 ? s / len : 0.f;
            const int u = int(std::lround(a.u0 + (a.u1 - a.u0) * t)), v = int(std::lround(a.v0 + (a.v1 - a.v0) * t));
            const int pad = s > len ? 9 : a.half + 5;
            mark(u - pad, v - pad, u + pad, v + pad);
        }
    }
    for (const auto &q : L.pieces) mark(q.u - q.r - 5, q.v - q.r - 5, q.u + q.r + 5, q.v + q.r + 5);
    farm::Fields crops;
    if (farm::designated(p)) {
        crops = farm::fields(p);
        if (crops.half) {
            const int w = 2 * crops.half + 2, d = crops.depth;
            mark(crops.u - w - 4, crops.v - d - 4, crops.u + w + 4, crops.v + d + 4);
            // The farm lane from the fields' gate to its street.
            const int f = crops.front;
            if (crops.turn) mark((std::min)(crops.u, crops.u + crops.turn * crops.track) - 3, crops.v + f * (d + 2) - 3,
                                 (std::max)(crops.u, crops.u + crops.turn * crops.track) + 3, crops.v + f * (d + 2) + 3);
            else mark(crops.u - 3, (std::min)(crops.v + f * d, crops.v + f * (d + crops.track)) - 3,
                      crops.u + 3, (std::max)(crops.v + f * d, crops.v + f * (d + crops.track)) + 3);
        }
    }

    // Free rectangles by a summed table over the taken cells; one table per zone kind, and a third
    // (2) for any open ground, inside or out.
    std::vector<int> sum[3];
    auto tally = [&]() {
        for (int k = 0; k < 3; ++k) {
            sum[k].assign(size_t(N + 1) * size_t(N + 1), 0);
            for (int cu = 0; cu < N; ++cu) for (int cv = 0; cv < N; ++cv)
                sum[k][size_t(cu + 1) * size_t(N + 1) + size_t(cv + 1)] = ((k == 2 ? state[idx(cu, cv)] == 2 : state[idx(cu, cv)] != k) ? 1 : 0) +
                    sum[k][size_t(cu) * size_t(N + 1) + size_t(cv + 1)] + sum[k][size_t(cu + 1) * size_t(N + 1) + size_t(cv)] -
                    sum[k][size_t(cu) * size_t(N + 1) + size_t(cv)];
        }
    };
    auto open = [&](int k, int u0, int v0, int u1, int v1) {
        const int a0 = cellOf(u0), a1 = cellOf(u1) + 1, b0 = cellOf(v0), b1 = cellOf(v1) + 1;
        if (u0 < -R || v0 < -R || a1 >= N || b1 >= N) return false;
        const auto &s = sum[k];
        return s[size_t(a1 + 1) * size_t(N + 1) + size_t(b1 + 1)] - s[size_t(a0) * size_t(N + 1) + size_t(b1 + 1)] -
               s[size_t(a1 + 1) * size_t(N + 1) + size_t(b0)] + s[size_t(a0) * size_t(N + 1) + size_t(b0)] == 0;
    };
    tally();

    // (ringShare: patch 709, a wide capital's works are dealt in rounds, each round to its own band of the city
    // between the square and the wall; below 0 for every other town, where it changes nothing.)
    // (ward, must: patch 711, the ward of a wide capital the work belongs in, and whether it stands nowhere else.)
    auto place = [&](int kind, int zone, unsigned salt, float ringShare = -1.f, int ward = 0, bool must = false) {
        int across = 0, deep = 0;
        footprint(kind, tier, across, deep);
        Site best; float top = -1e9f; bool found = false;
        for (int u = -R + 8; u <= R - 8; u += 4) for (int v = -R + 8; v <= R - 8; v += 4) {
            const int here = state[idx(cellOf(u), cellOf(v))];
            if (zone == 2 ? here == 2 : here != zone) continue;
            for (int turn = 0; turn < 2; ++turn) {
                const int hu = turn ? deep : across, hv = turn ? across : deep;
                if (!open(zone, u - hu - 2, v - hv - 2, u + hu + 2, v + hv + 2)) continue;
                // Its front faces the nearer street; with none in reach, the square.
                int dirU = 0, dirV = 0; float road = 99.f;
                for (int sign : {1, -1}) {
                    float d = 99.f;
                    for (int k = 1; k <= 14 && d > 0.f; k += 2)
                        d = (std::min)(d, net.nearest(u + (turn ? sign * (deep + k) : 0), v + (turn ? 0 : sign * (deep + k))) + float(k));
                    if (d < road) { road = d; dirU = turn ? sign : 0; dirV = turn ? 0 : sign; }
                }
                if (!dirU && !dirV) { if (turn) dirU = u > 0 ? -1 : 1; else dirV = v > 0 ? -1 : 1; }
                const float r = std::hypot(float(u), float(v)), share = r / float(p.extent);
                // The seed's own hillside (the links' wild surface), never the town's cached ground.
                const float rise = std::clamp(water->height(u, v) - water->height(0, 0), -8.f, 8.f);
                float score = (road < 99.f ? -std::fabs(road - 6.f) : -14.f) + float(organic::mix(p.key ^ salt, u, v * 3 + turn) % 97u) * .08f;
                switch (kind) {
                case Farm:
                    if (crops.half) score -= std::hypot(float(u - crops.u), float(v - crops.v)) * .6f;   // beside the crops
                    else if (zone != 1) score += share * 30.f;                                             // else out at the edge
                    break;
                case Windmill: score += share * 14.f + rise * 2.f; break;                                  // on the high ground
                case Observatory: score += rise * 2.f; break;
                case Watchtower: case Cemetery: case LumberYard: case HayBarn: case Apiary: score += share * 12.f; break;
                case Well: case BeaconTower: case Monument: case StoneCircle: case Bathhouse: score -= share * 16.f; break;
                default: break;
                }
                if (ringShare >= 0.f) score -= std::fabs(share - ringShare) * 40.f;
                if (ward && organic::wardAt(p, net, u, v) != ward) { if (must) continue; score -= 30.f; }
                // In the lee of a wall, close under it, where the town's ground still holds.
                if (walled && zone == 1) score -= (r - edge.radiusAt(float(u), float(v))) * .5f;
                // Past an open settlement's houses the hillside is its own: the leveller ground wins.
                if (!walled && here == 1) {
                    float lo = 1e9f, hi = -1e9f;
                    for (int su : {-1, 0, 1}) for (int sv : {-1, 0, 1}) {
                        const float h = water->height(u + su * hu, v + sv * hv);
                        lo = (std::min)(lo, h); hi = (std::max)(hi, h);
                    }
                    if (hi - lo > 7.f) continue;
                    score -= (hi - lo) * 2.5f + 3.f;
                }
                if (score > top) {
                    top = score; found = true;
                    best = Site{kind, u, v, across, deep, dirU, dirV, organic::mix(p.key ^ salt, u * 7 + kind, v), here == 1, 0};
                }
            }
        }
        if (!found) return false;
        out.sites.push_back(best);
        mark(best.u - best.halfU() - 7, best.v - best.halfV() - 7, best.u + best.halfU() + 7, best.v + best.halfV() + 7);
        tally();
        return true;
    };

    // The farms first (they need the most room), then the tier's works in the town's own order.
    const int farms = tier == 4 ? 2 : 1;
    auto ground = state;   // patch 725: the town's ground before any work is placed (the farms' growth below)
    for (int n = 0; n < farms; ++n) {
        const unsigned salt = 0x6661726du + unsigned(n) * 977u;
        // A walled city's first farm keeps inside the wall when a pocket is left; its second lies outside.
        const bool done = walled ? ((n == 0 && place(Farm, 0, salt)) || place(Farm, 1, salt) || (n > 0 && place(Farm, 0, salt)))
                                 : place(Farm, 2, salt);   // an open settlement's: beside its crops, in town or just past it
        if (!done) break;
        auto &f = out.sites.back();
        static const int smallStock[] = {Sheepfold, Piggery, Mixed, Cattle}, largeStock[] = {Cattle, Sheepfold, Horses, Mixed, Piggery};
        f.stock = tier <= 1 ? smallStock[(f.seed >> 5) % 4u] : largeStock[((f.seed >> 5) + unsigned(n)) % 5u];
        // A capital's two farms keep different stock.
        if (n > 0 && f.stock == out.sites[out.sites.size() - 2].stock) f.stock = largeStock[((f.seed >> 5) + unsigned(n) + 1u) % 5u];
    }
    static const int hamlet[] = {Well, Waystone, Windmill, HayBarn, Apiary, Dovecote, LumberYard, Pond};
    static const int village[] = {Windmill, Schoolhouse, Well, HayBarn, Granary, Apiary, Dovecote, Watchtower, LumberYard, Pond, Waystone};
    static const int town[] = {BeaconTower, Schoolhouse, StoneCircle, Granary, Windmill, Monument, Bathhouse, Watchtower, Greenhouse, Cemetery, Well, Pond};
    static const int city[] = {BeaconTower, Observatory, Greenhouse, Monument, Cemetery, Bathhouse, StoneCircle, Granary, Windmill, Schoolhouse, Well, Dovecote};
    const int *list = tier == 0 ? hamlet : tier == 1 ? village : tier == 2 ? town : city;
    const int count = tier == 0 ? 8 : tier == 1 ? 11 : 12;
    const int want = tier == 0 ? 3 : tier == 1 ? 4 : tier == 2 ? 6 : tier == 3 ? 7 : 9;
    std::vector<int> order(list, list + count);
    for (int i = count - 1; i > 0; --i) std::swap(order[size_t(i)], order[size_t(organic::mix(p.key ^ 0x776f726bu, i, count) % unsigned(i + 1))]);
    int placed = 0;
    for (int i = 0; i < count && placed < want; ++i) {
        const int kind = order[size_t(i)];
        const unsigned salt = 0x776b0000u + unsigned(kind) * 131u;
        // A mill, a schoolhouse, a graveyard or a granary may stand outside a wall; the rest keep within.
        const bool either = kind == Windmill || kind == Schoolhouse || kind == Cemetery || kind == Granary;
        // An open settlement's field works (never its square's) may stand out by its fields.
        const bool field = kind == Windmill || kind == HayBarn || kind == Apiary || kind == LumberYard || kind == Watchtower ||
                           kind == Pond || kind == Waystone || kind == Cemetery || kind == Schoolhouse || kind == Granary || kind == Dovecote;
        if (place(kind, 0, salt) || (walled ? either && place(kind, 1, salt) : field && place(kind, 1, salt))) ++placed;
    }
    // Patch 709: a wide capital has ten times the ground and keeps its works the same way all through it: three more
    // rounds of the city's list (clock towers, observatories, bath houses, windmills, schools, monuments, watchtowers),
    // each round in its own band between the old city and the wall.
    if (p.size == Capital && p.extent >= GrandExtent) {
        // Patch 711: the wards' landmarks stand on the pockets the lots kept for them (OrganicTown.h
        // PieceLandmark): the Undercity's gate and the ruined keeps in the Warrens, the mages' spire and a
        // floating isle in the Spire Ward, rotundas, colossi, a dragon's bones, standing stones.
        static const int marks[] = {UndercityGate, MageSpire, Rotunda, DragonBones, Colossus, SkyIsle, RuinedKeep, StoneCircle};
        for (const auto &q : L.pieces) {
            if (q.kind != organic::PieceLandmark || q.work < 0 || q.work >= 8) continue;
            Site s;
            s.kind = marks[q.work]; s.u = q.u; s.v = q.v; s.seed = organic::mix(p.key ^ 0x6c6d6b00u, q.u * 7 + s.kind, q.v);
            footprint(s.kind, tier, s.across, s.deep);
            // Its front faces the nearest street.
            float road = 1e9f; s.dirU = 0; s.dirV = 1;
            static const int axes[4][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};
            for (const auto &ax : axes) {
                float d = 1e9f;
                for (int k = q.r; k <= q.r + 40 && d > 0.f; k += 4) d = (std::min)(d, net.nearest(q.u + ax[0] * k, q.v + ax[1] * k) + float(k));
                if (d < road) { road = d; s.dirU = ax[0]; s.dirV = ax[1]; }
            }
            out.sites.push_back(s);
        }
        // And a few smaller works where their ward would have them.
        struct One { int kind, ward; float band; };
        static const One once[] = {{Observatory, organic::WardArcane, .5f}, {Greenhouse, organic::WardNoble, .5f},
                                   {Bathhouse, organic::WardMerchant, .5f}, {Cemetery, organic::WardWarrens, .8f},
                                   {Watchtower, organic::WardWarrens, .6f}, {StoneCircle, organic::WardCommons, .8f}};
        int n = 0;
        for (const auto &o : once) place(o.kind, 0, 0x776d0000u + unsigned(o.kind) * 131u + unsigned(n++) * 7919u, o.band, o.ward, false);
        static const int outer[] = {BeaconTower, Observatory, Greenhouse, Monument, Bathhouse, StoneCircle, Granary, Windmill,
                                    Schoolhouse, Well, Dovecote, Watchtower, Pond, Cemetery};
        for (int round = 0; round < 3; ++round) {
            const float band = .44f + .2f * float(round);
            for (int i = 0; i < 14; ++i) {
                const int kind = outer[(i + int(p.key >> 4) % 14 + round * 5) % 14];
                place(kind, 0, 0x776c0000u + unsigned(kind) * 131u + unsigned(round) * 7919u, band);
            }
        }
    }
    // Patch 725 (the player, 2026-12-09, a farm's pen: "These animal pens and fencing are way too small for the
    // amount of animals. These need to be way larger"). Each farm keeps the place it always had (so no other
    // work of the town moves) and its yard grows there, over its old ground and out to whichever sides are
    // open, as far as the open ground round it allows: up to twice as wide and twice as deep (33 to 41 blocks across its front, 25 to 29
    // deep), else half as much again, else the old yard. Open ground: nothing of the town's (a house and
    // its yard, a street, the wall, the crops) and no other work with its apron; on an open settlement's
    // hillside no steeper than a work may stand on. SettlementWorks.inl stockFarm sizes the byre and the
    // hen run to the yard.
    {
        std::swap(state, ground);
        tally();
        for (size_t i = 0; i < out.sites.size(); ++i) {
            Site &f = out.sites[i];
            if (f.kind != Farm) continue;
            bool grown = false;
            // Patch 727: Kurdar Village's farm (the player's seed 25235) never grew: it stands in a pocket of open
            // ground below the hamlet's open fields, and its yard could only slide as far as it grew, never far
            // enough to reach them. The larger yard may now stand anywhere within forty blocks of its old place,
            // nearest first, and the slope it may stand on is the same steepness as before: the rise allowed grows
            // with the yard, to ten blocks at most (the yard levels its ground).
            std::vector<std::pair<int, int>> slides;
            for (int a = -40; a <= 40; a += 2) for (int b = -40; b <= 40; b += 2) slides.push_back({a, b});
            std::stable_sort(slides.begin(), slides.end(), [](const std::pair<int, int> &x, const std::pair<int, int> &y) {
                return x.first * x.first + x.second * x.second < y.first * y.first + y.second * y.second;
            });
            const Site old = f;
            auto grow = [&]() {
                for (int step = 2; step >= 1; --step) for (const auto &slide : slides) {
                    Site g = old;
                    g.across += step * 4; g.deep += step * 3;
                    g.u = old.u + slide.first; g.v = old.v + slide.second;
                    const int hu = g.halfU(), hv = g.halfV();
                    if (!open(2, g.u - hu - 2, g.v - hv - 2, g.u + hu + 2, g.v + hv + 2)) continue;
                    bool clear = true;
                    for (size_t j = 0; j < out.sites.size() && clear; ++j) {
                        if (j == i) continue;
                        const Site &o = out.sites[j];
                        clear = g.u + hu + 3 < o.u - o.halfU() - 7 || g.u - hu - 3 > o.u + o.halfU() + 7 ||
                                g.v + hv + 3 < o.v - o.halfV() - 7 || g.v - hv - 3 > o.v + o.halfV() + 7;
                    }
                    if (!clear) continue;
                    if (!walled) {
                        float lo = 1e9f, hi = -1e9f;
                        for (int su : {-1, 0, 1}) for (int sv : {-1, 0, 1}) {
                            const float h = water->height(g.u + su * hu, g.v + sv * hv);
                            lo = (std::min)(lo, h); hi = (std::max)(hi, h);
                        }
                        if (hi - lo > (std::min)(10.f, 7.f * float(g.across + g.deep) / float(old.across + old.deep))) continue;
                    }
                    out.sites[i] = g;
                    return true;
                }
                return false;
            };
            grown = grow();
            // A small work of the farm's own (its hay barn, granary, hives or dovecote) standing on the open ground
            // the yard would grow into trades places with it: the small work takes the old yard's place, which
            // it fits, and the yard grows where the work stood.
            for (size_t j = 0; j < out.sites.size() && !grown; ++j) {
                Site &o = out.sites[j];
                if (j == i || !(o.kind == HayBarn || o.kind == Granary || o.kind == Apiary || o.kind == Dovecote)) continue;
                if (o.across > old.across || o.deep > old.deep) continue;
                const Site keep = o;
                o.u = old.u; o.v = old.v; o.dirU = old.dirU; o.dirV = old.dirV; o.outside = old.outside;
                grown = grow();
                if (!grown) out.sites[j] = keep;
            }
        }
        std::swap(state, ground);
    }
    return out;
}

inline const Plan &plan(const TownPlan &p) {
    thread_local organic::TownId lastId{0, 0, 0, -1, 0};
    thread_local std::shared_ptr<const Plan> last;
    const auto id = organic::townId(p);
    if (last && id == lastId && last->known) return *last;
    static organic::TownCache<Plan> cache;
    std::shared_ptr<const Plan> found;
    {
        std::lock_guard<std::mutex> hold(cache.lock);
        auto it = cache.entries.find(id);
        if (it != cache.entries.end()) found = it->second;
    }
    if (!found || (!found->known && organic::net(p).known)) {
        std::shared_ptr<const Plan> built = std::make_shared<const Plan>(survey(p));
        std::lock_guard<std::mutex> hold(cache.lock);
        if (cache.entries.size() > 256) cache.entries.clear();
        auto &slot = cache.entries[id];
        if (!slot || (!slot->known && built->known)) slot = built;
        found = slot;
    }
    organic::handOver(last, found); lastId = id;
    return *last;
}
}
