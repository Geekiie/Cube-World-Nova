#pragma once
// Great falls (2.2.9, revision 7 living worlds): rare places where a high plateau's stream
// spills over a 40-110 block cliff into a plunge pool, sometimes with a cave behind the sheet.
//
// Sites: one candidate cell in three of the 2048-block grid (2.2.222d: only on a river's channel,
// see evaluate) looks at spots well inside the cell (so a site never reaches another cell); a spot is kept only where the finished wild
// surface (World::wildSurfaceAt, the generator's own) already drops 40-110 blocks across about
// 72 blocks, the high side carries on as a plateau, the low side as a valley, above the sea, off
// roads and away from towns and castles. Typical terrain keeps a few per Alpha region, mostly in
// mountain and cliff country. Pure functions of the seed and region records: host, server and
// every guest find the same sites. Each zone builds its own part (World generation, after the
// furnishings, so every object slot before it is unchanged); the client adds mist and the roar.
#include "cube/World.h"
#include "cube/WollayLands.h"
#include <cmath>
#include <map>
#include <mutex>
#include <vector>

namespace cube::wollay::falls {

constexpr int Cell = BlocksPerSceneryRecord;
constexpr int Reach = 230; // blocks from the site centre any built part reaches (a great cascade's foot)

struct Site {
    bool valid = false;
    int x = 0, y = 0;     // the lip of the falls, on the cliff line
    float du = 1, dv = 0; // unit vector toward the high side
    int top = 0, low = 0; // plateau stream and plunge floor heights
    unsigned key = 0;
    bool cave = false;
    // 2.2.222e (the player: "I meant like an insanely wide, massive slant like the one from that wollay twitter
    // post ... I'm not saying they should all be like that, but I want both"): a great cascade. The
    // river spreads into a sheet of water 50 to 100 blocks wide running down a long slope, from the lip
    // at (x, y) to its foot `length` blocks down the low side, as a smooth slant of one-block falls or as
    // broad terraces. The tall falls (cascade false) keep the cliff.
    bool cascade = false, terraced = false;
    int length = 0;    // blocks from the lip to the foot (cascade)
    int width = 0;     // half the widest breadth (cascade), or half the sheet (tall falls)
    int stepLength = 1; // blocks of each terrace along the slope (terraced cascade)
};

// A smooth wobble in [-1, 1] across a site, from its key.
inline float wobble(unsigned key, float t)
{
    const float f = std::floor(t);
    const float a = float(landHash(key, int(f), 77) % 2001u) / 1000.f - 1.f;
    const float b = float(landHash(key, int(f) + 1, 77) % 2001u) / 1000.f - 1.f;
    const float s = t - f, e = s * s * (3.f - 2.f * s);
    return a + (b - a) * e;
}
// A cascade's half breadth at u (0 at the lip, -length at the foot): narrower where the river
// arrives and leaves, widest down the middle of the slope.
inline float cascadeHalfWidth(const Site &s, float u)
{
    const float t = std::clamp(-u / float((std::max)(1, s.length)), 0.f, 1.f);
    return float(s.width) * (.45f + .55f * std::sin(t * 3.14159265f));
}
// A cascade's water surface at (u, v), whole blocks.
inline int cascadeSurface(const Site &s, float u, float v)
{
    const float drop = float(s.top - s.low);
    const float bend = 3.5f * wobble(s.key, v / 11.f + 40.f);
    const float along = std::clamp(-(u + bend), 0.f, float(s.length));
    if (s.terraced) {
        const int steps = (std::max)(1, s.length / (std::max)(1, s.stepLength));
        const int k = (std::min)(steps, int(along / float(s.stepLength)) + (along > 0.f ? 1 : 0));
        return s.top - int(std::lround(drop * float(k) / float(steps)));
    }
    return s.top - int(std::lround(drop * along / float((std::max)(1, s.length))));
}

inline bool active(World &w) { return w.m_livingGeography && townRevision() >= 7 && w.shownWorld(); }

// The site of one 2048-block cell, or an invalid one. Reads region records: the caller holds
// what World generation holds (or enterRegions on other threads).
// A great cascade at a river column: the land falls 25 to 95 blocks over 110 to 190 blocks
// downhill one way, with the river above the lip and again below the foot (2.2.222e).
inline bool cascadeAt(World &w, int cellX, int cellY, int cx, int cy, unsigned k, Site &s)
{
    static const float dir[8][2] = {{1.f, 0.f}, {.7071f, .7071f}, {0.f, 1.f}, {-.7071f, .7071f},
                                    {-1.f, 0.f}, {-.7071f, -.7071f}, {0.f, -1.f}, {.7071f, -.7071f}};
    // Wollay's April 2017 snowlands clip (the player's reference): a broad river sliding down a steep
    // hillside as one tilted sheet of water into the lake below, a bridge across its top. Steep: the
    // land falls a third to four fifths of the run.
    const int length = 70 + int((k >> 3) % 81u);
    const float here = w.wildSurfaceAt(cx, cy);
    for (int d0 = 0; d0 < 8; ++d0) {
        const int d = (d0 + int(k % 8u)) % 8;
        const float lx = dir[d][0], ly = dir[d][1]; // toward the high side
        const float foot = w.wildSurfaceAt(cx - int(lx * float(length)), cy - int(ly * float(length)));
        const float mid = w.wildSurfaceAt(cx - int(lx * float(length) * .5f), cy - int(ly * float(length) * .5f));
        const float above = w.wildSurfaceAt(cx + int(lx * 30.f), cy + int(ly * 30.f));
        const float drop = here - foot;
        if (drop < 25.f || drop > 95.f || drop < float(length) * .3f || drop > float(length) * .8f ||
            foot < 5.f || here > 225.f) continue;
        if (mid > here + 4.f || mid < foot - 4.f || above < here - 6.f) continue;
        if (w.riverDistance(cx + int(lx * 40.f), cy + int(ly * 40.f), nullptr) >= .04f) continue;
        if (w.riverDistance(cx - int(lx * float(length + 30)), cy - int(ly * float(length + 30)), nullptr) >= .04f) continue;
        const int fx = cx - int(lx * float(length) * .5f), fy = cy - int(ly * float(length) * .5f);
        if (w.roadDistance(fx, fy, nullptr) < .12f) continue;
        // Wholly inside its own cell (each zone builds only its own cell's site).
        const int width = 26 + int((k >> 11) % 22u), margin = width + 34;
        const int footX = cx - int(lx * float(length + 24)), footY = cy - int(ly * float(length + 24));
        const int lipX = cx + int(lx * 24.f), lipY = cy + int(ly * 24.f);
        auto inside = [&](int x, int y) {
            return x - margin >= cellX * Cell && x + margin < (cellX + 1) * Cell &&
                   y - margin >= cellY * Cell && y + margin < (cellY + 1) * Cell;
        };
        if (!inside(footX, footY) || !inside(lipX, lipY)) continue;
        s.valid = true;
        s.cascade = true;
        s.x = cx; s.y = cy;
        s.du = lx; s.dv = ly;
        s.top = int(here);
        s.low = int(foot);
        s.length = length;
        s.width = width;
        s.terraced = (k >> 17) % 4u == 0u; // mostly the smooth slant of the clip; one in four in terraces
        s.stepLength = 8 + int((k >> 19) % 7u);
        s.key = k | 1u;
        s.cave = false;
        return true;
    }
    return false;
}

inline Site evaluate(World &w, int cellX, int cellY)
{
    Site s;
    const unsigned seed = unsigned(w.m_generationSeed);
    const unsigned cell = landHash(seed ^ 0x46414c4cu, cellX, cellY);
    // 2.2.222d: every cell is a candidate; the river rule makes sites rare enough.
    static const float dir[8][2] = {{1.f, 0.f}, {.7071f, .7071f}, {0.f, 1.f}, {-.7071f, .7071f},
                                    {-1.f, 0.f}, {-.7071f, -.7071f}, {0.f, -1.f}, {.7071f, -.7071f}};
    // 2.2.222d (the player: "Waterfalls should only be connected to river systems so there's actually a
    // reason for them to exist, and it should flow into another river or into a lake at the
    // bottom"): a site stands only where a river or brook (World::riverDistance's channel) runs
    // over the drop: the river is there on the plateau above the lip and again in the valley
    // below, so the falls carry a real river down to where it flows on. The cell is scanned on a
    // 24-block grid from a seeded corner; the first channel column that qualifies is the site.
    const int step = 24, span = (Cell - 400) / step;
    const unsigned start = landHash(cell, 7, 41);
    // Half the cells look for a great cascade first, half for a tall falls (each then takes the other
    // kind where its own will not stand).
    const bool cascadeFirst = (cell >> 9) % 2u == 0u;
    const int i0 = int(start % unsigned(span)), j0 = int((start >> 11) % unsigned(span));
    // Patch 697 (the player: "Make the main menu a view of one of those big capital cities in a mountainous
    // area with that huge massive waterfall hill"): in the menu world only, a river that drops 360 to
    // 780 blocks from the starting capital's centre is taken first, and may stand that near the city.
    // Every named world keeps the rule below (no falls within 700 blocks of a city).
    const bool menuWorld = w.m_showcase && w.getName().empty() && !w.m_client;
    for (int n = menuWorld ? -span * span : 0; n < span * span; ++n) {
        const bool beside = n < 0;
        const int m = beside ? n + span * span : n;
        const int i = (i0 + m % span) % span, j = (j0 + m / span) % span;
        const int cx = cellX * Cell + 200 + i * step;
        const int cy = cellY * Cell + 200 + j * step;
        if (beside) {
            const float ex = float(cx - StarterX), ey = float(cy - StarterY), e = ex * ex + ey * ey;
            if (e < 360.f * 360.f || e > 780.f * 780.f) continue;
        }
        if (w.riverDistance(cx, cy, nullptr) >= .02f) continue;
        const unsigned k = landHash(cell, i, j);
        if (w.roadDistance(cx, cy, nullptr) < .12f) continue;
        bool settled = false;
        for (int a = -1; a <= 1 && !settled; ++a) for (int c = -1; c <= 1 && !settled; ++c) {
            const Region::Record *r = w.getRecord(cx / Cell + a, cy / Cell + c);
            if (r && (r->kind == Region::Record::SceneryCity || r->kind == Region::Record::SceneryCastle)) {
                const float ex = float(r->center[0]) - cx, ey = float(r->center[1]) - cy;
                if (ex * ex + ey * ey < 700.f * 700.f) settled = true;
            }
        }
        if (settled && !beside) continue;
        if ((cascadeFirst || beside) && cascadeAt(w, cellX, cellY, cx, cy, k, s)) return s;
        float h[8];
        int best = 0;
        for (int d = 0; d < 8; ++d) {
            h[d] = w.wildSurfaceAt(cx + int(dir[d][0] * 36.f), cy + int(dir[d][1] * 36.f));
            if (h[d] > h[best]) best = d;
        }
        const float high = h[best], low = h[(best + 4) & 7];
        const float drop = high - low;
        if (drop < 30.f || drop > 110.f || low < 4.f || high > 230.f) {
            if (!cascadeFirst && cascadeAt(w, cellX, cellY, cx, cy, k, s)) return s;
            continue;
        }
        const int ux = int(dir[best][0] * 66.f), uy = int(dir[best][1] * 66.f);
        const int dx = int(dir[best][0] * 62.f), dy = int(dir[best][1] * 62.f);
        // The river above and below.
        if (w.riverDistance(cx + ux, cy + uy, nullptr) >= .04f || w.riverDistance(cx - dx, cy - dy, nullptr) >= .04f)
            continue;
        const float plateau = w.wildSurfaceAt(cx + ux, cy + uy);
        const float valley = w.wildSurfaceAt(cx - dx, cy - dy);
        if (plateau < high - 12.f || valley > low + 10.f || valley < 1.f) continue;
        s.valid = true;
        s.x = cx; s.y = cy;
        s.du = dir[best][0]; s.dv = dir[best][1];
        s.top = int(high) + 2;
        s.low = int(low);
        s.key = k | 1u;
        // 2.2.222e (the player: "It also looks super wimpy. It's like super narrow"): a sheet 18 to 32 wide.
        s.width = 9 + int((k >> 13) % 8u);
        // The player: "occasionally have a secret cave dungeon behind waterfalls. Not all the time but
        // sometimes": one site in four.
        s.cave = (k >> 23) % 4u == 0u;
        return s;
    }
    return s;
}

// 2.2.17: one cache for every thread (it was per thread, so the frame evaluated the cells round the
// camera itself, a few hundred surface samples under the region lock, each time the camera entered
// a new cell). Sites are evaluated outside the lock; the zone thread fills it while it generates
// (each zone asks for its own cell) and serves the frame's requests (service, between zones).
struct SiteBook {
    struct Entry { unsigned seed; Site site; };
    std::mutex lock;
    std::map<std::pair<int, int>, Entry> sites;
    std::vector<std::pair<int, int>> wanted; // requested by the frame, evaluated by service()
};
inline SiteBook &siteBook() { static SiteBook book; return book; }
// The cached site of a cell, if known (any thread; never evaluates).
inline bool known(World &w, int cellX, int cellY, Site &out)
{
    auto &book = siteBook();
    std::lock_guard<std::mutex> hold(book.lock);
    auto it = book.sites.find({cellX, cellY});
    if (it == book.sites.end() || it->second.seed != unsigned(w.m_generationSeed)) return false;
    out = it->second.site;
    return true;
}
inline void remember(World &w, int cellX, int cellY, const Site &site)
{
    auto &book = siteBook();
    std::lock_guard<std::mutex> hold(book.lock);
    if (book.sites.size() > 1024) book.sites.clear();
    book.sites[{cellX, cellY}] = SiteBook::Entry{unsigned(w.m_generationSeed), site};
}
// Asks the zone thread to evaluate a cell (the frame's way; at most 32 waiting).
inline void request(int cellX, int cellY)
{
    auto &book = siteBook();
    std::lock_guard<std::mutex> hold(book.lock);
    for (const auto &c : book.wanted) if (c.first == cellX && c.second == cellY) return;
    if (book.wanted.size() < 32) book.wanted.push_back({cellX, cellY});
}
// Whether the records a cell's evaluation reads (the cell and the eight round it) are loaded.
inline bool readable(World &w, int cellX, int cellY)
{
    for (int a = -1; a <= 1; ++a)
        for (int b = -1; b <= 1; ++b)
            if (!w.getRecord(cellX + a, cellY + b)) return false;
    return true;
}
// Generation thread: the sites a frame asked for, at most `budget` evaluations. A cell whose records
// are not loaded yet is dropped (the frame asks again).
inline void service(World &w, int budget = 2)
{
    if (!active(w)) return;
    auto &book = siteBook();
    for (int n = 0; n < budget; ++n) {
        std::pair<int, int> cell;
        {
            std::lock_guard<std::mutex> hold(book.lock);
            if (book.wanted.empty()) return;
            cell = book.wanted.front();
            book.wanted.erase(book.wanted.begin());
        }
        Site s;
        if (known(w, cell.first, cell.second, s) || !readable(w, cell.first, cell.second)) continue;
        remember(w, cell.first, cell.second, evaluate(w, cell.first, cell.second));
    }
}

// The site of a cell, evaluated here when nobody has yet (the generator asks once for each of a
// cell's 64 zones). Callers off the generation thread must hold what it holds (records loaded).
inline Site siteOf(World &w, int cellX, int cellY)
{
    Site s;
    if (known(w, cellX, cellY, s)) return s;
    s = evaluate(w, cellX, cellY);
    remember(w, cellX, cellY, s);
    return s;
}

// Local coordinates of a column: u toward the high side, v across.
inline void local(const Site &s, int x, int y, float &u, float &v)
{
    const float rx = float(x - s.x), ry = float(y - s.y);
    u = rx * s.du + ry * s.dv;
    v = -rx * s.dv + ry * s.du;
}
}
