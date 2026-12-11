// Patch 707 (the player, 2026-12-07: "That river in the city-east photo looks ugly as shit. Why is it shaped like
// that? Why is it isolated within the kingdom? Shouldn't it be flowing through the land??"): a grand
// capital's water is a river of the country, not a canal shut inside the walls. Included by WollayLands.h
// inside cube::wollay.
//
// The course is a pure function of the town's plan, in plan (u,v). Inside the walls it runs west to east
// along the old canal's line in long easy bends, straight and narrow past the guild and the royal gardens
// and under the main street's bridge, and swells into one lake east of the bridge where the two basins
// used to lie. Sixty blocks beyond the walls on either side an arm takes it on across the land: upstream
// (east) to a spring pond in the hills, downstream (west) to the seat's confluence pool, where the
// outflow and its tributaries already run (SeatConfluence.h), or to a lake of its own where the seat has
// no confluence.
//
// One geometry serves every reader. streetAt marks the wet columns (StreetColumn::channel) for the
// bridge, the water gates and the lot planner; World::riverDistance turns the same gap into the river
// field, so the river pass digs it, fills it and steps its surface exactly as it does every other river,
// inside the walls and out, and the two can never disagree about where the water is.
namespace townriver {
// Patch 711 (the player, 2026-12-07: "why is there ALWAYS a river going through? Shouldn't that just be like
// depending on the landscape??"): a wide capital has its river only where the land has a valley for one.
// The seed's own wild surface is read along the course the river would take and along the land a few hundred
// blocks to either side of it. Where the course lies in a fold of the land (the land beside it stands three
// blocks or more over it) the river runs; where it would have to run along a rise, or climb over hills, the
// capital is a dry one, built on its hill, and that ground is streets and houses like the rest. On level
// country the land gives no answer and the city's own seed decides, so about half of those have one.
// Pure function of the plan and the world's seed; every thread, the client and the host read the same.
struct Lie { bool known = false, river = true; float valley = 0.f, climb = 0.f; unsigned epoch = 0; };
inline Lie lie(const TownPlan &p)
{
    using Key = std::tuple<int, int, unsigned>;
    thread_local Key lastKey{0, 0, 0}; thread_local Lie last;
    const Key key{p.cx, p.cy, p.key};
    const unsigned now = wildEpoch().load();
    if (last.known && key == lastKey && last.epoch == now) return last;
    static std::mutex lock; static std::map<Key, Lie> book;
    {
        std::lock_guard<std::mutex> hold(lock);
        auto it = book.find(key);
        if (it != book.end() && it->second.epoch == now) { last = it->second; lastKey = key; return last; }
    }
    Lie out;
    out.epoch = now;
    const int forced = grandTune("NOVA_GRAND_RIVER", -1);   // hidden test harness: 0 dry, 1 river
    const WildSurface wild = wildSurface().load();
    if (!wild && forced < 0) return out;                     // no world yet: not kept
    if (wild) {
        auto read = [&](int u, int v, float &h) { return wild(p.cx + (p.turn ? v : u), p.cy + (p.turn ? u : v), h); };
        float centre = 0.f, course = 0.f, beside = 0.f, climb = 0.f; int n = 0;
        if (!read(0, -56, centre)) return out;
        for (int u = -720; u <= 720; u += 48) {
            float a = 0.f, b = 0.f, c = 0.f;
            if (!read(u, -56, a) || !read(u, 204, b) || !read(u, -316, c)) return out;
            course += a; beside += (b + c) * .5f; climb += std::fabs(a - centre); ++n;
        }
        out.valley = (beside - course) / float(n);
        out.climb = climb / float(n);
        out.river = out.climb > 16.f ? false : out.valley >= 3.f ? true : out.valley <= -1.5f ? false : ((p.key >> 23) & 1u) != 0;
    }
    if (forced >= 0) out.river = forced != 0;
    out.known = true;
    std::lock_guard<std::mutex> hold(lock);
    if (book.size() > 512) book.clear();
    book[key] = out;
    last = out; lastKey = key;
    return out;
}
// Patch 731 (the player, 2026-12-09: "I feel like you're doing the river going through the town very artificially.
// The world should be generated first, and then the town on top of that area procedurally. Not adding in a
// river just because there's a city there."): no wide capital has a river of its own any more, whatever the
// lie of its land. The country's own rivers run where the land sends them; the city is founded clear of
// them and its wall keeps to their near bank (GrandSeats.h, OrganicStreets.inl grandShape). The hidden test
// harness can still ask for the patch 711 river (NOVA_GRAND_RIVER=1), to compare.
inline bool flows(const TownPlan &p)
{
    if (!grandCapital(p)) return false;
    if (p.extent < GrandExtent) return true;
    static const bool forced = grandTune("NOVA_GRAND_RIVER", -1) > 0;
    return forced;
}
// A wide capital: no canal either, no basins, no level band kept for the water.
inline bool dry(const TownPlan &p) { return grandCapital(p) && p.extent >= GrandExtent && !flows(p); }
// The in-town course runs to u = +-reach (the level ground a capital keeps along its water, levelShare).
// (Patch 709: a wide capital's wall stands 76 blocks or more from the east edge of its square of the world,
// so there the course ends thirty past the frame, in the lake the river rises from.)
inline bool wide(const TownPlan &p) { return p.extent >= GrandExtent; }
inline int reach(const TownPlan &p) { return p.extent + (wide(p) ? 30 : 60); }
constexpr float Centre = -55.5f;
// Wet blocks beyond the core: four of the field's own (fieldOf) and the river pass's seven-block bank.
constexpr int Bank = 11;
inline float bump(float t) { t = std::fabs(t); return t >= 1.f ? 0.f : .5f + .5f * std::cos(3.14159265f * t); }
struct Section { float centre, core; };
inline Section section(const TownPlan &p, int u)
{
    const float phase = float((p.key >> 9) & 63u) * .0997f;
    const float wave = 150.f + float((p.key >> 15) % 50u);
    // Bends of a couple of blocks between the guild's lot and the gardens', a dozen out toward the walls.
    float swell = 2.5f;
    if (u < -125) swell = (std::min)(11.f, 2.5f + float(-125 - u) * .11f);
    else if (u > 124) swell = (std::min)(10.f, 2.5f + float(u - 124) * .1f);
    Section s;
    s.centre = Centre + swell * std::sin(float(u) * 6.2832f / wave + phase) - 24.5f * bump(float(u - 64) / 60.f);
    s.core = 3.f + 21.f * bump(float(u - 64) / 48.f);
    if (wide(p)) {
        // Patch 709: beyond the old city the river swings wider and opens into three more lakes on its way
        // across the town (all inside the level ground kept along its line: canalBand, levelShare).
        const float out = std::clamp((std::fabs(float(u)) - 320.f) / 220.f, 0.f, 1.f);
        const float lake = (std::max)((std::max)(bump(float(u + 440) / 58.f), bump(float(u - 452) / 62.f)), bump(float(u + 690) / 52.f));
        s.centre += out * (11.f * std::sin(float(u) * 6.2832f / (wave * 1.9f) + phase * 1.7f) - 8.f) * (1.f - lake) - 20.f * lake;
        s.core += 19.f * lake;
    }
    return s;
}
// Blocks outside the channel's core at plan (u,v) of the in-town course (negative inside it).
inline float townGap(const TownPlan &p, int u, int v)
{
    const Section s = section(p, u);
    return std::fabs(float(v) - s.centre) - s.core;
}
// The river field (World::riverDistance units) of a gap: 0 in the core, .02 at the field's wet edge.
inline float fieldOf(float gap) { return gap <= 0.f ? 0.f : gap <= 4.f ? gap * .005f : .02f + (gap - 4.f) * .006f; }

// The arms beyond the walls: polylines with a core half-width at every vertex, and a round end.
struct Arms {
    struct Node { float u, v, core; };
    std::vector<Node> west, east;
    float westEnd = 0.f, eastEnd = 0.f;     // the core radius of the pond or lake each arm ends in
    float lo[2] = {0, 0}, hi[2] = {0, 0};   // bounds of both arms with their widest water
    int cx = 0, cy = 0; unsigned key = 0; bool pool = false; float pu = 0, pv = 0;
};
inline Arms buildArms(const TownPlan &p, bool pool, float pu, float pv)
{
    Arms a;
    a.cx = p.cx; a.cy = p.cy; a.key = p.key; a.pool = pool; a.pu = pu; a.pv = pv;
    const int R = reach(p);
    auto unit = [&](int i, int salt) { return float(landHash(p.key ^ 0x72697665u, i, salt) & 0xffffu) / 65535.f; };
    // Upstream, east: a wandering walk of sixteen-block steps that narrows to its spring.
    {
        const Section s0 = section(p, R), s1 = section(p, R - 8);
        float heading = std::atan2(s0.centre - s1.centre, 8.f), u = float(R), v = s0.centre;
        // (A wide capital has no room east of its wall for the walk up to a spring: its river rises
        // from a lake under the wall.)
        const int steps = wide(p) ? 1 : 26;
        a.east.push_back({u, v, s0.core});
        for (int i = 1; i <= steps; ++i) {
            heading = heading * .82f + (unit(i, 1) - .5f) * .62f;
            const float stride = wide(p) ? 4.f : 16.f;
            u += std::cos(heading) * stride; v += std::sin(heading) * stride;
            a.east.push_back({u, v, 3.f - 5.f * float(i) / float(steps)});
        }
        a.eastEnd = wide(p) ? 24.f : 7.f;
    }
    // Downstream, west: a long curve to the confluence pool, or a walk to a lake of its own.
    {
        const Section s0 = section(p, -R), s1 = section(p, -R + 8);
        const float u0 = float(-R), v0 = s0.centre;
        float du = -8.f, dv = s0.centre - s1.centre;
        const float dl = std::hypot(du, dv); du /= dl; dv /= dl;
        if (pool) {
            // Away from the city at the pool: the pool lies on the plan's -u or -v axis.
            const float ou = std::fabs(pu) > std::fabs(pv) ? -1.f : 0.f, ov = ou != 0.f ? 0.f : -1.f;
            float b[4][2] = {{u0, v0}, {u0 + du * 160.f, v0 + dv * 160.f}, {pu - ou * 150.f, pv - ov * 150.f}, {pu, pv}};
            if (wide(p)) {
                // Patch 709: the wide city's wall is close behind. A pool out on the river's own side is a
                // short reach away; one on the -v axis is reached round the outside of the south-west wall.
                if (ou != 0.f) { b[1][0] = u0 - 40.f; b[1][1] = v0; b[2][0] = pu + 40.f; b[2][1] = pv; }
                else { b[1][0] = u0 - 180.f; b[1][1] = v0 - 5.f; b[2][0] = u0 + 100.f; b[2][1] = pv - 10.f; }
            }
            const int n = 44;
            const float sway = unit(0, 2) * 6.2832f;
            for (int i = 0; i <= n; ++i) {
                const float t = float(i) / float(n), m = 1.f - t;
                const float w0 = m * m * m, w1 = 3.f * m * m * t, w2 = 3.f * m * t * t, w3 = t * t * t;
                float u = w0 * b[0][0] + w1 * b[1][0] + w2 * b[2][0] + w3 * b[3][0];
                float v = w0 * b[0][1] + w1 * b[1][1] + w2 * b[2][1] + w3 * b[3][1];
                // A meander across the curve, still at both ends.
                const float tu = 3.f * (m * m * (b[1][0] - b[0][0]) + 2.f * m * t * (b[2][0] - b[1][0]) + t * t * (b[3][0] - b[2][0]));
                const float tv = 3.f * (m * m * (b[1][1] - b[0][1]) + 2.f * m * t * (b[2][1] - b[1][1]) + t * t * (b[3][1] - b[2][1]));
                const float tl = (std::max)(1.f, std::hypot(tu, tv));
                const float bend = 12.f * std::sin(t * 3.14159265f) * std::sin(t * 21.f + sway);
                u += -tv / tl * bend; v += tu / tl * bend;
                a.west.push_back({u, v, 3.f + 4.f * t});
            }
            a.westEnd = 0.f;   // the pool is the confluence's own
        } else {
            float heading = std::atan2(dv, du), u = u0, v = v0;
            const int steps = wide(p) ? 10 : 24;
            a.west.push_back({u, v, s0.core});
            for (int i = 1; i <= steps; ++i) {
                const float home = std::atan2(0.f, -1.f);
                float turn = heading - home;
                while (turn > 3.14159265f) turn -= 6.2831853f;
                while (turn < -3.14159265f) turn += 6.2831853f;
                heading = home + turn * .82f + (unit(i, 3) - .5f) * .62f;
                u += std::cos(heading) * 16.f; v += std::sin(heading) * 16.f;
                a.west.push_back({u, v, 3.f + 3.f * float(i) / float(steps)});
            }
            a.westEnd = 30.f;
        }
    }
    a.lo[0] = a.lo[1] = 1e9f; a.hi[0] = a.hi[1] = -1e9f;
    auto grow = [&](const std::vector<Arms::Node> &arm, float end) {
        for (const auto &n : arm) {
            const float r = (std::max)(n.core, end) + 70.f;
            a.lo[0] = (std::min)(a.lo[0], n.u - r); a.hi[0] = (std::max)(a.hi[0], n.u + r);
            a.lo[1] = (std::min)(a.lo[1], n.v - r); a.hi[1] = (std::max)(a.hi[1], n.v + r);
        }
    };
    grow(a.west, a.westEnd); grow(a.east, a.eastEnd);
    return a;
}
inline const Arms &arms(const TownPlan &p, bool pool, float pu, float pv)
{
    thread_local Arms last;
    if (last.west.empty() || last.cx != p.cx || last.cy != p.cy || last.key != p.key || last.pool != pool ||
        last.pu != pu || last.pv != pv)
        last = buildArms(p, pool, pu, pv);
    return last;
}
inline float armGap(const std::vector<Arms::Node> &arm, float end, float u, float v)
{
    float best = 1e9f;
    for (size_t i = 0; i + 1 < arm.size(); ++i) {
        const auto &a = arm[i], &b = arm[i + 1];
        const float du = b.u - a.u, dv = b.v - a.v, l2 = du * du + dv * dv;
        const float t = l2 > 0.f ? std::clamp(((u - a.u) * du + (v - a.v) * dv) / l2, 0.f, 1.f) : 0.f;
        const float d = std::hypot(u - (a.u + du * t), v - (a.v + dv * t)) - (a.core + (b.core - a.core) * t);
        best = (std::min)(best, d);
    }
    if (end > 0.f && !arm.empty()) best = (std::min)(best, std::hypot(u - arm.back().u, v - arm.back().v) - end);
    return best;
}
// Blocks outside the river's core at plan (u,v), the whole course: 1e9 where it is nowhere near.
inline float gap(const TownPlan &p, bool pool, float pu, float pv, int u, int v)
{
    const int R = reach(p);
    float g = 1e9f;
    if (u >= -R && u <= R) {
        g = townGap(p, u, v);
        if (g < 40.f && u > -R + 40 && u < R - 40) return g;
    }
    const Arms &a = arms(p, pool, pu, pv);
    const float fu = float(u) + .5f, fv = float(v) + .5f;
    if (fu < a.lo[0] || fu > a.hi[0] || fv < a.lo[1] || fv > a.hi[1]) return g;
    return (std::min)(g, (std::min)(armGap(a.west, a.westEnd, fu, fv), armGap(a.east, a.eastEnd, fu, fv)));
}
}
