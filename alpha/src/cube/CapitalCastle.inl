// The capital's grand precincts (WollayLands.h grandPrecinct): the citadel, and the exchange, arena and
// college. Included by CityQuarters.inl inside namespace city_quarters, after SettlementWorks.inl (they
// are drawn with the same Yard).
//
// The player, 2026-12-06: "Expand the grand capital cities even more so there's a big castle in the middle on
// a hill." Patch 702 raised a castle on the 37 x 55 hall lot. The player, 2026-12-07: "That's just a single
// cramped castle. There's no interesting structures or anything. It's all just simple houses of
// different shapes. That castle is wimpy as shit and it's super small. I wanted a whole ass grand
// kingdom. Like absolutely massive." Patch 705: the capital keeps four precincts clear in every plan of
// the town, and this file raises on them the buildings of GrandCitadel.inl and GrandLandmarks.inl, which
// are plain functions of a yard's frame (the offline viewer in .nova-work/kingdom-preview draws the
// same source). Here are only the game's own hooks: the people, the hanging lights, the clearing of the
// lot. Every column is a pure function of the plan, so the zones a precinct straddles agree. No rand()
// draw and no chest.

namespace {
// Someone of the court or the household. `still` holds their post, facing the yard's front.
Spawn *courtSpawn(const Yard &y, int kind, int race, int a, int b, int k, const char *name, bool still) {
    const Ctx &c = y.c;
    // Patch 731 (the player, 2026-12-10: the king and queen "should be named ... King X/Queen X"): the two on the
    // thrones carry the names of this capital's own king and queen (RoyalNames.h).
    std::string royal;
    if (kind == Monarch) {
        const bool queen = race == RaceHumanFemale;
        royal = queen ? royal_names::queenTitle(unsigned(c.w.getSeed()), c.t.cx, c.t.cy) : royal_names::kingTitle(unsigned(c.w.getSeed()), c.t.cx, c.t.cy);
        name = royal.c_str();
    }
    Spawn *p = spawn(c, kind, race, y.x(a, b), y.y(a, b), y.g + k, 1, HostilityFriendlyNpc, name);
    if (p && still) {
        p->m_behavior = new PostBehavior;
        const int dx = y.x(a, b + 1) - y.x(a, b), dy = y.y(a, b + 1) - y.y(a, b);
        p->rotation = std::atan2(float(-dx), float(dy)) * 57.29578f;
    } else if (p && kind == Courtier) p->m_behavior = new StrollBehavior(5.f);   // patch 731: keeps to their part of the hall
    return p;
}
// A chandelier hung under the ceiling at k.
void chandelier(const Yard &y, int a, int b, int ceiling) {
    if (!y.owns(a, b)) return;
    Zone::Plant p;
    p.type = PlantChandelier;
    p.position = {Fixed(y.x(a, b)) + .5f, Fixed(y.y(a, b)) + .5f, Fixed(float(y.g + ceiling) - 2.7f)};
    p.scale = .1f; p.rotation = 0.f; p.daylight = 255.f; p.flags = 1u << PlantFlagEmissive;
    p.color = plasma::Vector<3, float>(.81f, .59f, .36f);
    y.c.z.m_plants.push_back(p);
}
// Patch 744 (the player, 2026-12-11: "All blacksmiths should have that station"): a customization bench
// (CustomizationBench.h) in a yard's smithy, its working face toward (da, db); a capital's adapts gear as
// its ward forge's does. A new fixed object among older ones, so it takes no slot on disk
// (TownFixtureSlots.h): a zone saved before it keeps every other object's state.
void smithBench(const Yard &y, int a, int b, int k, int da, int db) {
    if (!y.owns(a, b)) return;
    y.c.z.m_shopSlots.moved(int(y.c.z.m_objects.size()), false, true);
    y.object(StaticObjectCustomizationBench, a, b, k, 1.8f, 1.8f, 1.2f, da, db);
    y.c.z.m_objects.back().unused38 = ::cube::bench::Tag | ::cube::bench::AdaptFlag;
}
void horse(const Yard &y, int a, int b, int k) {
    Spawn *p = spawn(y.c, Livestock, RaceHorse, y.x(a, b), y.y(a, b), y.g + k, 1, HostilityPet, nullptr);
    if (p) { int low = 1, high = 1; raceLevelRange(RaceHorse, low, high); p->level = low; }
}
} // namespace

#include "GrandCapitalParts.inl"
#include "GrandCitadel.inl"
#include "GrandLandmarks.inl"
#include "GrandWonders.inl"
#include "GrandWonderCourts.inl"

namespace grand {
// Tame stock that keeps to its yard rectangle (the menagerie's pens, the aviary, a caravanserai's court).
void penned(const Yard &y, int race, int a, int b, int a0, int b0, int a1, int b1) {
    if (!y.owns(a, b)) return;
    Spawn *p = spawn(y.c, Livestock, race, y.x(a, b), y.y(a, b), y.g + 1, 1, HostilityPet, nullptr);
    if (!p) return;
    PenBehavior::Pen pen;
    pen.x0 = (std::min)(y.x(a0, b0), y.x(a1, b1)); pen.x1 = (std::max)(y.x(a0, b0), y.x(a1, b1));
    pen.y0 = (std::min)(y.y(a0, b0), y.y(a1, b1)); pen.y1 = (std::max)(y.y(a0, b0), y.y(a1, b1));
    pen.z = y.g + 1;
    pen.door = {Fixed(y.x(a, b)) + .5f, Fixed(y.y(a, b)) + .5f, Fixed(y.g + 1)};
    pen.bed = pen.door;
    SequentialBehavior *own = new SequentialBehavior();
    own->m_behaviors.push_back(new CombatBehavior(20.0f));
    own->m_behaviors.push_back(new PenBehavior(pen));
    p->m_behavior = own;
    int low = 1, high = 1;
    raceLevelRange(race, low, high);
    p->level = low;
}
} // namespace grand

namespace {
// The yard of a precinct, its front toward (dirU, dirV); false where this zone holds none of it.
bool precinctYard(const Ctx &c, int which, int dirU, int dirV, Site &s) {
    const wollay::Precinct q = wollay::grandPrecinct(which);
    s.u = (q.u0 + q.u1) / 2; s.v = (q.v0 + q.v1) / 2;
    s.dirU = dirU; s.dirV = dirV;
    s.across = dirU ? (q.v1 - q.v0) / 2 : (q.u1 - q.u0) / 2;
    s.deep = dirU ? (q.u1 - q.u0) / 2 : (q.v1 - q.v0) / 2;
    s.seed = c.hash(s.u, s.v, 0x6b + which);
    const int xa = c.wx(q.u0, q.v0), xb = c.wx(q.u1, q.v1), ya = c.wy(q.u0, q.v0), yb = c.wy(q.u1, q.v1);
    return (std::max)(xa, xb) >= c.bx && (std::min)(xa, xb) < c.bx + 256 && (std::max)(ya, yb) >= c.by && (std::min)(ya, yb) < c.by + 256;
}
// Whatever stood or grew on the precinct comes down to the town's paved floor.
void raze(const Yard &y) {
    const int A = y.s.across, B = y.s.deep;
    y.fell(-A, -B, A, B);
    for (int a = -A; a <= A; ++a) for (int b = -B; b <= B; ++b) {
        if (!y.owns(a, b)) continue;
        Field *f = y.c.w.getField(y.x(a, b), y.y(a, b), &y.c.z);
        if (!f || f->m_size <= 0) continue;
        for (int z = y.g + 1; z < int(f->m_baseZ + f->m_size); ++z) y.c.air(y.x(a, b), y.y(a, b), z);
        for (int z = int(f->m_baseZ + f->m_size); z < y.g; ++z) y.at(a, b, z, Foot);
        y.put(a, b, 0, ((a + b) & 1) ? grand::Flag : grand::FlagDark, BlockRoad);
    }
}

// Patch 731: a wonder's level floor meets the sloping ground about it in steps of one block, `reach` wide, so
// none stands on a ledge or in a pit; and a flagged way runs from its front to the street it faces.
void settle(const Yard &y, int reach) {
    const int A = y.s.across, B = y.s.deep;
    auto soil = [&](int a, int b, int &t) {
        if (!y.owns(a, b)) return false;
        t = y.top(a, b);
        if (t < -1000) return false;
        const int type = y.c.w.getBlock(y.x(a, b), y.y(a, b), t, &y.c.z).blockType();
        return type == BlockGrass || type == BlockGround || type == BlockRoad || type == BlockRock || type == BlockSolid;
    };
    for (int a = -A - reach; a <= A + reach; ++a) for (int b = -B - reach; b <= B + reach; ++b) {
        const int d = (std::max)(magnitude(a) - A, magnitude(b) - B);
        int t = 0;
        if (d < 1 || !soil(a, b, t)) continue;
        const int want = std::clamp(t, y.g - d, y.g + d);
        if (want == t) continue;
        for (int z = want + 1; z <= t; ++z) y.c.air(y.x(a, b), y.y(a, b), z);
        for (int z = t + 1; z < want; ++z) y.at(a, b, z, Foot);
        y.at(a, b, want, ((a + b) & 1) ? grand::Flag : grand::FlagDark, BlockRoad);
    }
    for (int b = B + 1; b <= B + 34; ++b) {
        int t = 0;
        if (y.owns(0, b) && soil(0, b, t) && y.c.w.getBlock(y.x(0, b), y.y(0, b), t, &y.c.z).blockType() == BlockRoad && b > B + reach) break;
        for (int a = -2; a <= 2; ++a) if (soil(a, b, t)) y.at(a, b, t, ((a + b) & 1) ? grand::Flag : grand::FlagDark, BlockRoad);
    }
}

// Patch 731: the capital's wonders (GrandWonders.h), each on the ground OrganicTown.h found it, its front to
// its street. The Sky Harbour's ship rides well out past its tower's ground.
void grandWorks(const Ctx &c) {
    if (!wollay::works::castled(c.t) || c.t.extent < wollay::GrandExtent) return;
    const Rgb accent = wollay::grandRoof(c.t.key);
    for (const auto &q : wollay::organic::lots(c.t).pieces) {
        if (q.kind != wollay::organic::PieceWonder) continue;
        const auto &sp = wollay::grandworks::spec(q.work);
        const int x = c.wx(q.u, q.v), y0 = c.wy(q.u, q.v), reach = (std::max)(sp.across, sp.deep) + 28;
        if (x + reach < c.bx || y0 + reach < c.by || x - reach >= c.bx + 256 || y0 - reach >= c.by + 256) continue;
        Site s;
        s.kind = wollay::works::KindCount + q.work; s.u = q.u; s.v = q.v; s.dirU = q.dirU; s.dirV = q.dirV;
        s.across = sp.across; s.deep = sp.deep; s.seed = c.hash(q.u, q.v, 0x776e + q.work);
        const Yard y(c, s);
        raze(y);
        settle(y, q.work < wollay::grandworks::StreetWorks ? 5 : 3);
        grand::wonder(q.work, y, accent);
        // The kingdom's veterans gather before its great works: two or three at each, on the way to its door.
        if (q.work < wollay::grandworks::StreetWorks) {
            static const char *const names[] = {"Veteran Adventurer", "Dragonslayer", "Knight Errant", "Battle Mage", "Master Ranger",
                                                "Champion of the Realm", "Giant Hunter", "Tomb Delver"};
            static const int races[] = {RaceHumanMale, RaceElfFemale, RaceDwarfMale, RaceOrcFemale, RaceHumanFemale, RaceLizardmanMale,
                                        RaceElfMale, RaceGoblinFemale, RaceOrcMale, RaceDwarfFemale};
            const int count = 2 + int(s.seed % 2u);
            for (int i = 0; i < count; ++i) {
                const unsigned h = c.hash(q.u + i, q.v, 0x7665 + q.work);
                const int a = int(h % 9u) - 4 + (i - 1) * 5, b = sp.deep + 3 + int((h >> 5) % 4u);
                int t = 0;
                if (!y.owns(a, b) || (t = y.top(a, b)) < -1000) continue;
                spawn(c, Veteran, races[(h >> 9) % 10u], y.x(a, b), y.y(a, b), t + 1, 1, HostilityFriendlyNpc, names[(h >> 14) % 8u]);
            }
        }
    }
}

void castle(const Ctx &c) {
    if (!wollay::works::castled(c.t)) return;
    const Rgb accent = wollay::grandRoof(c.t.key);
    Site s;
    if (precinctYard(c, wollay::PrecinctCitadel, 0, -1, s)) {
        const Yard y(c, s);
        raze(y);
        grand::citadel(y, accent);
    }
    // The landmarks, each fronting the street that passes it: the exchange faces the square from the
    // ward quarter, the arena faces it from beyond the canal, the college faces west along its lane.
    if (precinctYard(c, wollay::PrecinctExchange, 0, -1, s)) { const Yard y(c, s); raze(y); grand::exchange(y, accent); }
    if (precinctYard(c, wollay::PrecinctArena, 0, 1, s)) { const Yard y(c, s); raze(y); grand::arena(y, accent); }
    if (precinctYard(c, wollay::PrecinctCollege, -1, 0, s)) { const Yard y(c, s); raze(y); grand::college(y, accent); }
    if (precinctYard(c, wollay::PrecinctGardens, 0, 1, s)) { const Yard y(c, s); raze(y); grand::gardens(y, accent); }
    if (precinctYard(c, wollay::PrecinctTourney, 0, 1, s)) { const Yard y(c, s); raze(y); grand::tourney(y, accent); }
}
} // namespace
