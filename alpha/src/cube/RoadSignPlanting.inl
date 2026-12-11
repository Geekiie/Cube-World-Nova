// Cart-road signposts (revision 7 worlds), included by WorldGeneration.cpp.
//
// Every post comes from the cart roads themselves (OrdinaryRoads.h routes), never from
// street coordinates, so it follows any town layout: a post stands just outside each town
// gate a road leaves by, naming the home town and the one or two nearest towns that road
// leads to; longer roads carry an "approach" post about 250 blocks out from each town and
// one halfway along, naming both ends. Each arm points along the road toward its town.
// The post is a prop a little taller than a traveler, drawn by the client with the names
// lettered on its arms (RoadSignModel.inl); generation only picks a clear spot of natural
// ground beside the verge and keeps a small record (Zone::m_roadSigns) of it. Pure geometry of the routes plus the zone's own finished
// terrain, so client and host plant identical posts.
namespace roadsign {

constexpr double GateOut = 34.0;   // blocks from the gate along the road
constexpr double Approach = 250.0; // blocks from a town for the approach posts

struct Lead { int rx = 0, ry = 0; unsigned seed = 0; double distance = 0, dx = 0, dy = 0; bool home = false; };
// route/s/dir (2.2.9): the road the anchor lies on, its distance along it, and which way along
// the road (+1 or -1) the site's ux,uy points, so a post can be kept off a bridge.
struct Site { double ax = 0, ay = 0, ux = 1, uy = 0, width = 4.2; bool gate = false; std::vector<Lead> leads;
              int route = -1; double s = 0; int dir = 1; };

// Arc length along a route's points.
struct Walk {
    const roads::Route &road;
    std::vector<double> at;
    explicit Walk(const roads::Route &r) : road(r), at(r.points.size(), 0.0) {
        for (size_t i = 1; i < r.points.size(); ++i) at[i] = at[i - 1] + roads::length(r.points[i - 1], r.points[i]);
    }
    double total() const { return at.empty() ? 0.0 : at.back(); }
    void point(double s, double &x, double &y, double &ux, double &uy) const {
        const size_t n = road.points.size();
        s = std::clamp(s, 0.0, total());
        size_t i = 1;
        while (i + 1 < n && at[i] < s) ++i;
        const auto &a = road.points[i - 1], &b = road.points[i];
        const double span = at[i] - at[i - 1];
        const double t = span > 1e-6 ? (s - at[i - 1]) / span : 0.0;
        x = a.x + (b.x - a.x) * t;
        y = a.y + (b.y - a.y) * t;
        ux = b.x - a.x; uy = b.y - a.y;
        const double len = std::hypot(ux, uy);
        if (len > 1e-6) { ux /= len; uy /= len; } else { ux = 1; uy = 0; }
    }
    // The road's grade at s (the height its surface block is laid at).
    double grade(double s) const {
        const size_t n = road.points.size();
        s = std::clamp(s, 0.0, total());
        size_t i = 1;
        while (i + 1 < n && at[i] < s) ++i;
        const double span = at[i] - at[i - 1];
        const double t = span > 1e-6 ? (s - at[i - 1]) / span : 0.0;
        return road.points[i - 1].z + (road.points[i].z - road.points[i - 1].z) * t;
    }
    // The bridge span (from, to along the road) lying within pad of s, if any.
    bool spanNear(double s, double pad, double &from, double &to) const {
        const size_t n = road.points.size();
        for (size_t k = 0; k + 1 < n;) {
            if (!road.points[k].span) { ++k; continue; }
            size_t e = k;
            while (e + 1 < n && road.points[e].span) ++e;
            if (s >= at[k] - pad && s <= at[e] + pad) { from = at[k]; to = at[e]; return true; }
            k = e;
        }
        return false;
    }
};
// 2.2.9 (the player: "The road sign also appeared at the bottom of the bridge rather than at the
// entrance to the bridge on the hill"): a post stands beside the road on its approach, never
// beside a span, where the only ground is the valley floor under the deck.
constexpr double SpanClear = 10.0;

// 0 north (-y), clockwise in eighths, as the game's other compass words.
inline int compass(double dx, double dy) {
    return (int(std::lround(std::atan2(dx, -dy) * 4.0 / 3.141592653589793)) + 8) % 8;
}

inline Lead towardEnd(const Walk &w, double s, double ahead, const roads::Town &town, double distance) {
    double x, y, ux, uy, fx, fy, fu, fv;
    w.point(s, x, y, ux, uy);
    w.point(s + ahead, fx, fy, fu, fv);
    return {town.rx, town.ry, unsigned(town.nameSeed), distance, fx - x, fy - y, false};
}

inline void addLead(Site &site, const Lead &lead) {
    for (auto &known : site.leads)
        if (known.rx == lead.rx && known.ry == lead.ry) {
            if (lead.distance < known.distance) known = lead;
            return;
        }
    site.leads.push_back(lead);
}

inline std::vector<Site> sites(const std::vector<roads::Route> &routes) {
    std::vector<Site> out;
    std::map<std::pair<long, long>, size_t> gates;
    for (size_t ri = 0; ri < routes.size(); ++ri) {
        const auto &r = routes[ri];
        if (r.points.size() < 4) continue;
        const Walk w(r);
        const double total = w.total();
        if (total < 3 * GateOut) continue;
        for (int end = 0; end < 2; ++end) {
            const auto &home = end ? r.b : r.a;
            const auto &distant = end ? r.a : r.b;
            const auto &gate = end ? r.points.back() : r.points.front();
            const auto &next = end ? r.points[r.points.size() - 2] : r.points[1];
            double ux = next.x - gate.x, uy = next.y - gate.y;
            const double len = std::hypot(ux, uy);
            if (len < .5) continue;
            ux /= len; uy /= len;
            // Every road through one gate shares this anchor, so their arms join one post.
            const double s = end ? total - GateOut : GateOut;
            const Lead away = towardEnd(w, s, end ? -110.0 : 110.0, distant, total - GateOut + distant.plan.extent);
            Lead in{home.rx, home.ry, unsigned(home.nameSeed), GateOut + home.plan.extent, -ux, -uy, true};
            const std::pair<long, long> key{std::lround(gate.x), std::lround(gate.y)};
            auto found = gates.find(key);
            if (found == gates.end()) {
                Site site;
                site.ax = gate.x + ux * GateOut; site.ay = gate.y + uy * GateOut;
                site.ux = ux; site.uy = uy; site.width = r.width; site.gate = true;
                site.route = int(ri); site.s = s; site.dir = end ? -1 : 1;
                site.leads.push_back(away);
                site.leads.push_back(in);
                gates.emplace(key, out.size());
                out.push_back(std::move(site));
            } else {
                addLead(out[found->second], away);
            }
        }
        // Approach posts on the open road, and one halfway along a long road.
        if (total < 2 * Approach + 220) continue;
        std::vector<double> marks{Approach, total - Approach};
        if (total > 1500) marks.push_back(total * .5);
        for (double s : marks) {
            Site site;
            double ux, uy;
            w.point(s, site.ax, site.ay, ux, uy);
            site.ux = ux; site.uy = uy; site.width = r.width;
            site.route = int(ri); site.s = s; site.dir = 1;
            site.leads.push_back(towardEnd(w, s, -70.0, r.a, s + r.a.plan.extent));
            site.leads.push_back(towardEnd(w, s, 70.0, r.b, total - s + r.b.plan.extent));
            out.push_back(std::move(site));
        }
    }
    // The nearest two towns ahead first, then the town the post belongs to.
    for (auto &site : out) {
        std::stable_sort(site.leads.begin(), site.leads.end(), [](const Lead &a, const Lead &b) {
            if (a.home != b.home) return !a.home;
            return a.distance < b.distance;
        });
        std::vector<Lead> kept;
        for (const auto &lead : site.leads)
            if (!lead.home && kept.size() < 2) kept.push_back(lead);
        for (const auto &lead : site.leads)
            if (lead.home && kept.size() < size_t(MaximumArms)) kept.push_back(lead);
        site.leads.swap(kept);
    }
    return out;
}

inline int floorBlock(double v) { return int(std::floor(v)); }
inline int margin(int block) { const int m = ((block % 256) + 256) % 256; return (std::min)(m, 255 - m); }

inline bool naturalGround(int type) {
    return type == BlockGrass || type == BlockGround || type == BlockSand || type == BlockSnow ||
           type == BlockRock || type == BlockSolid;
}

// The ground block of a column in this zone, or -1.
inline int groundAt(World &w, Zone &zone, int x, int y) {
    Field *field = w.getField(x, y, &zone);
    if (!field || field->m_size <= 0) return -1;
    int z = field->m_baseZ + field->m_size - 1;
    while (z >= field->m_baseZ && !w.getBlock(x, y, z, &zone).isSolid()) --z;
    return z >= field->m_baseZ ? z : -1;
}

inline bool open(World &w, Zone &zone, int x, int y, int z) {
    const Block &block = w.getBlock(x, y, z, &zone);
    return (block.type & BlockTypeMask) == BlockAir && !(block.type & (1 << BlockFlagInterior));
}

// Plants every post whose anchor falls in this zone. A post near a zone edge slides along
// its road until post and arms lie inside one zone, so exactly one zone ever plants it.
inline void plant(World &w, Zone &zone, const std::vector<roads::Route> &routes) {
    if (routes.empty()) return;
    const int baseX = zone.m_position[0] * 256, baseY = zone.m_position[1] * 256;
    for (const auto &site : sites(routes)) {
        if (site.leads.empty()) continue;
        static constexpr double gateSlides[] = {0, 12, 24, 36, 48};
        static constexpr double roadSlides[] = {0, 12, -12, 24, -24, 36, -36};
        const double *slides = site.gate ? gateSlides : roadSlides;
        const int slideCount = site.gate ? 5 : 7;
        // An anchor on or beside a bridge span moves along the road to the nearer approach
        // (a gate post to the town side when there is room, else beyond the span).
        const Walk *walk = nullptr;
        std::vector<Walk> held;
        double baseX0 = site.ax, baseY0 = site.ay, ux = site.ux, uy = site.uy, along = site.s;
        if (site.route >= 0 && size_t(site.route) < routes.size()) {
            held.emplace_back(routes[size_t(site.route)]);
            walk = &held.front();
            double from = 0, to = 0;
            if (walk->spanNear(along, SpanClear, from, to)) {
                const double before = from - SpanClear - 2, after = to + SpanClear + 2;
                double toward = 0;
                if (site.gate) toward = (site.dir > 0 ? before >= 14.0 : after <= walk->total() - 14.0) ? (site.dir > 0 ? before : after)
                                                                                                         : (site.dir > 0 ? after : before);
                else toward = along - before <= after - along ? before : after;
                along = std::clamp(toward, 0.0, walk->total());
                double fx, fy;
                walk->point(along, baseX0, baseY0, fx, fy);
                ux = fx * site.dir; uy = fy * site.dir;
            }
        }
        double ax = 0, ay = 0, slideAt = along;
        bool chosen = false;
        for (int i = 0; i < slideCount && !chosen; ++i) {
            ax = baseX0 + ux * slides[i];
            ay = baseY0 + uy * slides[i];
            slideAt = along + site.dir * slides[i];
            double from = 0, to = 0;
            chosen = margin(floorBlock(ax)) >= 16 && margin(floorBlock(ay)) >= 16 &&
                     !(walk && walk->spanNear(slideAt, SpanClear, from, to));
        }
        // The post's foot stays within a few blocks of the road surface it stands beside.
        const int roadZ = walk ? int(std::lround(walk->grade(slideAt))) : 0;
        if (!chosen || floorBlock(ax) / 256 != zone.m_position[0] || floorBlock(ay) / 256 != zone.m_position[1]) continue;
        const int count = (std::min)(int(site.leads.size()), MaximumArms);
        float armX[MaximumArms], armY[MaximumArms];
        for (int i = 0; i < count; ++i) {
            const double len = std::hypot(site.leads[i].dx, site.leads[i].dy);
            armX[i] = len > 1e-6 ? float(site.leads[i].dx / len) : 0.f;
            armY[i] = len > 1e-6 ? float(site.leads[i].dy / len) : -1.f;
        }
        const double nx = -uy, ny = ux;
        bool placed = false;
        int px = 0, py = 0, pz = 0;
        for (int side : {1, -1}) for (double off : {3.5, 5.0, 6.5}) for (double step : {0.0, 4.0, -4.0}) {
            if (placed) break;
            const double d = site.width + off;
            px = floorBlock(ax + nx * side * d + ux * step);
            py = floorBlock(ay + ny * side * d + uy * step);
            if (px - baseX < 6 || px - baseX > 249 || py - baseY < 6 || py - baseY > 249) continue;
            pz = groundAt(w, zone, px, py);
            if (pz < 2 || !naturalGround(w.getBlock(px, py, pz, &zone).blockType())) continue;
            if (walk && std::abs(pz - roadZ) > 3) continue; // a valley floor or a ledge, not the roadside
            bool fits = true;
            for (int a = -1; a <= 1 && fits; ++a) for (int b = -1; b <= 1 && fits; ++b) {
                const int g = groundAt(w, zone, px + a, py + b);
                fits = g >= 0 && std::abs(g - pz) <= 1;
            }
            for (int h = 1; h <= 4 && fits; ++h) fits = open(w, zone, px, py, pz + h);
            // The arms sweep up to about four blocks out between one and three blocks up.
            for (int i = 0; i < count && fits; ++i)
                for (int k = 1; k <= 4 && fits; ++k)
                    for (int h = 2; h <= 3 && fits; ++h)
                        fits = open(w, zone, floorBlock(px + .5 + armX[i] * k), floorBlock(py + .5 + armY[i] * k), pz + h);
            placed = fits;
        }
        if (!placed) continue;
        // A prop, not blocks: the client draws the post and its lettered arms (RoadSignModel.inl).
        Post post;
        post.x = px; post.y = py; post.z = pz; post.count = count;
        for (int i = 0; i < count; ++i) {
            const auto &lead = site.leads[i];
            auto &arm = post.arms[i];
            arm.recordX = lead.rx; arm.recordY = lead.ry; arm.seed = lead.seed;
            arm.distance = int(std::lround(lead.distance));
            arm.direction = compass(lead.dx, lead.dy);
            arm.dx = armX[i]; arm.dy = armY[i];
        }
        zone.m_roadSigns.push_back(post);
    }
}

// The approach anchors on the roads leaving the town of record (rx, ry), from the routes
// this world has already surveyed (any zone generated near the town surveys all of them).
struct Approachway { double x, y, ux, uy, width; };
inline std::vector<Approachway> approaches(const World &w, int rx, int ry) {
    std::vector<roads::Route> mine;
    {
        std::lock_guard<std::mutex> hold(roads::routeLock());
        for (const auto &entry : roads::routeBook()) {
            if (entry.first.owner != std::uintptr_t(&w)) continue;
            const auto &r = entry.second;
            if ((r.a.rx == rx && r.a.ry == ry) || (r.b.rx == rx && r.b.ry == ry)) mine.push_back(r);
        }
    }
    std::vector<Approachway> out;
    for (const auto &r : mine) {
        const Walk walk(r);
        const double total = walk.total();
        if (total < Approach + 120) continue;
        const bool fromA = r.a.rx == rx && r.a.ry == ry;
        Approachway a{};
        walk.point(fromA ? Approach : total - Approach, a.x, a.y, a.ux, a.uy);
        a.width = r.width;
        out.push_back(a);
    }
    std::sort(out.begin(), out.end(), [](const Approachway &a, const Approachway &b) {
        return std::tie(a.x, a.y) < std::tie(b.x, b.y);
    });
    return out;
}
}
