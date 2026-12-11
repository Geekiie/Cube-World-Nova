// 2.2.40 world-scale landmarks (WorldLandmarks.h, LandmarkShapes.h, notes2240\landmarks.md).
#include "cube/WorldLandmarks.h"
#include "cube/LandmarkShapes.h"
#include "cube/FossilShore.h"
#include "cube/AncientLayers.h"
#include "cube/Behavior.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/EndlessTower.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include "cube/Spawn.h"
#include "cube/WollayHeights.h"
#include "cube/WollayLands.h"
#include "cube/WollayOldVoices.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <memory>
#include <set>
#include <tuple>
#include <mutex>
#include <vector>

namespace cube { namespace landmarks {
namespace {
using Point = plasma::Vector<3, Fixed>;
using Color = plasma::Vector<3, unsigned char>;
using wollay::WardPoint;
namespace sh = shape;

unsigned mix(unsigned seed, int a, int b) { return wollay::landHash(seed ^ 0x4c4d524bu, a, b); }

const wchar_t *const names[KindCount] = {L"The Elder Tree", L"The Stair to Nowhere", L"The Hanging Keep", L"The Long Span",
                                         L"The Bone Field"};

// ---------------------------------------------------------------------------------------- frame
// The same frame as AncientLayers: +v runs from the approach into the site; turn 0 has it on -y.
struct Frame {
    int cx = 0, cy = 0, turn = 0;
    WardPoint at(int u, int v) const
    {
        switch (turn & 3) {
        case 0: return {cx + u, cy + v};
        case 1: return {cx + v, cy - u};
        case 2: return {cx - u, cy - v};
        default: return {cx - v, cy + u};
        }
    }
    WardPoint local(int dx, int dy) const
    {
        switch (turn & 3) {
        case 0: return {dx, dy};
        case 1: return {-dy, dx};
        case 2: return {-dx, -dy};
        default: return {dy, -dx};
        }
    }
};
// The turn whose approach (local -v) faces the world direction (dx, dy).
int turnToward(int dx, int dy)
{
    if (std::abs(dx) > std::abs(dy)) return dx > 0 ? 3 : 1;
    return dy > 0 ? 2 : 0;
}
bool insideZone(int zx, int zy, WardPoint q, int margin)
{
    const int lu = q.u - zx * BlocksPerZone, lv = q.v - zy * BlocksPerZone;
    return lu >= margin && lv >= margin && lu < BlocksPerZone - margin && lv < BlocksPerZone - margin;
}

// ---------------------------------------------------------------------------------------- layout
// Far out from the starter country, inside the region box the ancient gates also wait for.
constexpr int BoxReach = 9600, NearStart = 3300, FarStart = 9000, Apart = 2000;
// A candidate can lose its zone to an older structure. Keep that news with this
// world's name and seed; the original candidate remains eligible on regeneration.
using MissedSite=std::tuple<std::string,int,int,int>;
std::set<MissedSite> &missedSites() { static std::set<MissedSite> places; return places; }
MissedSite address(const World &w,const Site &s) { return {w.getName(),w.getSeed(),s.x,s.y}; }
std::mutex &layoutLock() { static std::mutex m; return m; }
std::vector<std::unique_ptr<Layout>> &layouts() { static std::vector<std::unique_ptr<Layout>> list; return list; }

bool inBox(int x, int y) { return std::abs(x - wollay::StarterX) <= BoxReach && std::abs(y - wollay::StarterY) <= BoxReach; }
bool regionsReady(World &w)
{
    for (int rx = (wollay::StarterX - BoxReach) / BlocksPerRegion; rx <= (wollay::StarterX + BoxReach) / BlocksPerRegion; ++rx)
        for (int ry = (wollay::StarterY - BoxReach) / BlocksPerRegion; ry <= (wollay::StarterY + BoxReach) / BlocksPerRegion; ++ry)
            if (!w.getRegion(rx, ry)) return false;
    return true;
}
int biomeAt(const World &w, int x, int y)
{
    return int(wollay::landAt(w.m_generationSeed, x, y, w.m_compactSettlements, w.m_livingGeography).biome);
}
// Clear of the Crown, its procession and the starter lane (as the ancient gates).
bool openCountry(const World &w, int x, int y)
{
    static thread_local int seed = 0;
    static thread_local wollay::CrownPlan crown{};
    if (seed != w.m_generationSeed || !crown.key) { crown = wollay::crownPlan(w.m_generationSeed, true); seed = w.m_generationSeed; }
    return !wollay::crownCivicGround(x, y) && !voices::occupiesProcession(crown, x, y) &&
           !(std::abs(y - wollay::WorldMidpoint) < 420 && x > wollay::StarterX - 600);
}
// The zone's region cell is empty and no town, castle, ruin, portal, island, cave or lake record is near.
bool clearOfStructures(World &w, int x, int y, int margin)
{
    const Region::Cell *cell = w.getCell(x / BlocksPerZone, y / BlocksPerZone);
    if (!cell || cell->kind != Region::Cell::StructureNone) return false;
    const int rx = x / BlocksPerSceneryRecord, ry = y / BlocksPerSceneryRecord;
    for (int i = -1; i <= 1; ++i)
        for (int j = -1; j <= 1; ++j) {
            const Region::Record *r = w.getRecord(rx + i, ry + j);
            if (!r) return false;
            if (r->kind == Region::Record::SceneryNone) continue;
            const float dx = float(int(r->center[0]) - x), dy = float(int(r->center[1]) - y);
            float reach = 0.f;
            if (r->kind == Region::Record::SceneryCity) reach = r->radius + 400.f + float(margin);
            else if (r->kind == Region::Record::SceneryCastle || r->kind == Region::Record::SceneryRuins ||
                     r->kind == Region::Record::SceneryPortal || r->kind == Region::Record::SceneryIsland ||
                     r->kind == Region::Record::SceneryCave || r->kind == Region::Record::SceneryLake)
                reach = (std::max)(r->radius, 60.f) + float(margin);
            if (reach > 0.f && dx * dx + dy * dy < reach * reach) return false;
        }
    return true;
}
// A zone that could hold an ordinary old peoples' ruin (AncientLayers.inl ruinAt: the same hash).
bool ancientRuinZone(const World &w, int zx, int zy)
{
    const unsigned seed = (unsigned(w.m_generationSeed) ^ 0x5255494eu) ^ 0x414e4349u;
    return wollay::landHash(seed, zx, zy) % 150u == 0u;
}
float terrain(World &w, int x, int y) { return w.terrainHeight(x, y, nullptr); }
bool river(World &w, int x, int y) { return 1.f - w.riverDistance(x, y, nullptr) * 50.f > -.6f; }

bool spaced(const Layout &l, const World &w, int x, int y)
{
    for (int i = 0; i < l.count; ++i) {
        const float dx = float(l.sites[i].x - x), dy = float(l.sites[i].y - y);
        if (dx * dx + dy * dy < float(Apart) * float(Apart)) return false;
    }
    if (const auto *old = ancients::layout(w)) {
        auto clear = [&](const ancients::Site &s) {
            if (s.kind == ancients::NoSite) return true;
            const float dx = float(s.x - x), dy = float(s.y - y);
            return dx * dx + dy * dy >= 900.f * 900.f;
        };
        for (int k = 0; k < 4; ++k) {
            if (!clear(old->gates[k])) return false;
            for (const auto &s : old->keystones[k]) if (!clear(s)) return false;
        }
    }
    return true;
}

// The world point of a site's local (u, v).
WardPoint worldOf(const Site &s, int u, int v) { return Frame{s.x, s.y, s.turn}.at(u, v); }

// Per kind: does the candidate's country suit, and the site's numbers. Terrain samples only (pure).
bool fitTree(World &w, Site &s, bool loose)
{
    const int biome = biomeAt(w, s.x, s.y);
    if (biome != wollay::Native && !(loose && biome == wollay::Savanna)) return false;
    float lo = 1e9f, hi = -1e9f;
    for (int dx = -24; dx <= 24; dx += 12)
        for (int dy = -24; dy <= 24; dy += 12) {
            const float h = terrain(w, s.x + dx, s.y + dy);
            lo = (std::min)(lo, h); hi = (std::max)(hi, h);
        }
    if (lo < 8.f || hi > 80.f || hi - lo > (loose ? 9.f : 6.f) || river(w, s.x, s.y)) return false;
    s.turn = turnToward(wollay::StarterX - s.x, wollay::StarterY - s.y);
    return true;
}
bool fitStair(World &w, Site &s, bool loose)
{
    if (biomeAt(w, s.x, s.y) == wollay::Swamp) return false;
    s.a = 76 + int(s.key % 17u);
    const int reach = (s.a + 8) / 2;
    for (int t = 0; t < 4; ++t) {
        s.turn = (int(s.key >> 8) + t) & 3;
        float lo = 1e9f, hi = -1e9f;
        bool wet = false;
        for (int v = -reach; v <= reach; v += reach / 4)
            for (int u = -6; u <= 6; u += 6) {
                if (u && v) continue;
                const WardPoint q = worldOf(s, u, v);
                const float h = terrain(w, q.u, q.v);
                lo = (std::min)(lo, h); hi = (std::max)(hi, h);
                if (!u && river(w, q.u, q.v)) wet = true;
            }
        if (!wet && lo >= 8.f && hi - lo <= (loose ? 10.f : 6.f) && insideZone(s.x / BlocksPerZone, s.y / BlocksPerZone, worldOf(s, 0, -reach - 4), 6) &&
            insideZone(s.x / BlocksPerZone, s.y / BlocksPerZone, worldOf(s, 0, reach + 4), 6))
            return true;
    }
    return false;
}
bool fitKeep(World &w, Site &s, bool loose)
{
    if (biomeAt(w, s.x, s.y) == wollay::Swamp) return false;
    const float centre = terrain(w, s.x, s.y);
    float top = centre;
    for (int k = 0; k < 8; ++k) {
        const float a = float(k) * sh::Pi / 4.f;
        top = (std::max)(top, terrain(w, s.x + int(std::cos(a) * 24.f), s.y + int(std::sin(a) * 24.f)));
    }
    // The ridge: the highest of three distances in the four axis directions.
    static const int dirs[4][2] = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}};
    int bestTurn = -1, bestReach = 0;
    float ridge = -1e9f;
    for (int t = 0; t < 4; ++t)
        for (int reach = 64; reach <= 88; reach += 12) {
            const int x = s.x + dirs[t][0] * reach, y = s.y + dirs[t][1] * reach;
            const float h = terrain(w, x, y);
            if (h < 8.f || river(w, x, y) || h <= ridge) continue;
            ridge = h; bestTurn = t; bestReach = reach;
        }
    if (bestTurn < 0 || ridge - centre < (loose ? 0.f : 26.f)) return false;
    s.turn = bestTurn; s.a = bestReach;
    s.base = int(std::ceil((std::max)(top + 38.f, centre + 42.f)));
    s.b = s.base + (s.a + 2) / 3 + 3;
    if (s.base > 210 || s.b - ridge > 72.f) return false;
    const int zx = s.x / BlocksPerZone, zy = s.y / BlocksPerZone;
    for (int u = -30; u <= 30; u += 60)
        for (int v = -34; v <= 34; v += 68) if (!insideZone(zx, zy, worldOf(s, u, v), 2)) return false;
    return insideZone(zx, zy, worldOf(s, 0, -s.a - 8), 4);
}
bool fitSpan(World &w, Site &s, bool loose)
{
    if (biomeAt(w, s.x, s.y) == wollay::Swamp) return false;
    for (int t0 = 0; t0 < 2; ++t0) {
        const int turn = (int(s.key >> 4) + t0) & 1;
        Site line = s;
        line.turn = turn;
        float h[29];
        for (int i = 0; i < 29; ++i) { const WardPoint q = worldOf(line, 0, -112 + 8 * i); h[i] = terrain(w, q.u, q.v); }
        int lowI = 14;
        for (int i = 9; i <= 19; ++i) if (h[i] < h[lowI]) lowI = i;
        float maxA = -1e9f, maxB = -1e9f;
        for (int i = 0; i < lowI; ++i) maxA = (std::max)(maxA, h[i]);
        for (int i = lowI + 1; i < 29; ++i) maxB = (std::max)(maxB, h[i]);
        const int deck = int(std::floor((std::min)(maxA, maxB))) - 1;
        if (deck < 10 || float(deck) - h[lowI] < (loose ? 20.f : 28.f)) continue;
        // The middle moves to the lowest point; the ends are where the land climbs back to the deck.
        const WardPoint mid = worldOf(line, 0, -112 + 8 * lowI);
        line.x = mid.u; line.y = mid.v;
        int a = 0, b = 0;
        for (int v = -4; v >= -sh::SpanReach + 4; v -= 2) { const WardPoint q = worldOf(line, 0, v); if (terrain(w, q.u, q.v) >= deck - 1) { a = v; break; } }
        for (int v = 4; v <= sh::SpanReach - 4; v += 2) { const WardPoint q = worldOf(line, 0, v); if (terrain(w, q.u, q.v) >= deck - 1) { b = v; break; } }
        if (!a || !b || b - a < 50) continue;
        const int zx = s.x / BlocksPerZone, zy = s.y / BlocksPerZone;
        if (mid.u / BlocksPerZone != zx || mid.v / BlocksPerZone != zy) continue;
        if (!insideZone(zx, zy, worldOf(line, 0, a - 8), 2) || !insideZone(zx, zy, worldOf(line, 0, b + 8), 2) ||
            !insideZone(zx, zy, worldOf(line, -12, 0), 2) || !insideZone(zx, zy, worldOf(line, 12, 0), 2))
            continue;
        s.x = line.x; s.y = line.y; s.turn = turn; s.base = deck; s.a = a; s.b = b;
        return true;
    }
    return false;
}
bool fitBones(World &w, Site &s, bool loose)
{
    const int biome = biomeAt(w, s.x, s.y);
    if (biome != wollay::Savanna && biome != wollay::DeadLands && !(loose && biome == wollay::Native)) return false;
    float lo = 1e9f, hi = -1e9f;
    for (int dx = -60; dx <= 60; dx += 30)
        for (int dy = -60; dy <= 60; dy += 30) {
            if (std::abs(dx) == 60 && std::abs(dy) == 60) continue;
            const float h = terrain(w, s.x + dx, s.y + dy);
            lo = (std::min)(lo, h); hi = (std::max)(hi, h);
        }
    if (lo < 8.f || hi - lo > (loose ? 10.f : 6.f) || river(w, s.x, s.y)) return false;
    s.turn = int(s.key >> 12) & 3;
    return true;
}

void compute(World &w, Layout &l)
{
    const unsigned seed = unsigned(w.m_generationSeed);
    static const int order[MaxSites] = {ElderTree, SkyStair, HangingKeep, LongSpan, BoneField, BoneField};
    // The Endless Tower stands alone in its own country.
    const endless_tower::Site tower = endless_tower::site(w);
    auto byTower = [&](int x, int y) {
        const float dx = float(tower.x - x), dy = float(tower.y - y);
        return tower.on && dx * dx + dy * dy < 1500.f * 1500.f;
    };
    for (int slot = 0; slot < MaxSites; ++slot) {
        const int kind = order[slot];
        const unsigned key = mix(seed, slot, 77);
        const float base = float(key % 360u) * sh::Pi / 180.f;
        bool found = false;
        for (int pass = 0; pass < 2 && !found; ++pass)
            for (int i = 0; i < 64 && !found; ++i) {
                const unsigned pick = mix(key, i, pass);
                const float a = base + float(i) * 2.39996f + float(pass) * .37f;
                const float d = float(NearStart) + float(pick % unsigned(FarStart - NearStart));
                const int px = wollay::StarterX + int(std::cos(a) * d), py = wollay::StarterY + int(std::sin(a) * d);
                const int zx = px / BlocksPerZone, zy = py / BlocksPerZone;
                Site s;
                s.kind = kind; s.key = pick * 2654435761u + unsigned(slot);
                s.x = zx * BlocksPerZone + 128 + int((pick >> 8) % 29u) - 14;
                s.y = zy * BlocksPerZone + 128 + int((pick >> 16) % 29u) - 14;
                if (!inBox(s.x, s.y) || !openCountry(w, s.x, s.y) || heights::skyZone(w.m_generationSeed, zx, zy) ||
                    ancientRuinZone(w, zx, zy) || byTower(s.x, s.y) || !spaced(l, w, s.x, s.y) || w.recordInfluence(s.x, s.y) > 0.f ||
                    !clearOfStructures(w, s.x, s.y, 80))
                    continue;
                const bool loose = pass == 1;
                const bool fits = kind == ElderTree ? fitTree(w, s, loose) : kind == SkyStair ? fitStair(w, s, loose) :
                                  kind == HangingKeep ? fitKeep(w, s, loose) : kind == LongSpan ? fitSpan(w, s, loose) : fitBones(w, s, loose);
                if (!fits) continue;
                l.sites[l.count++] = s;
                found = true;
            }
    }
}
void ensureLayout(World &w)
{
    if (layout(w) || !regionsReady(w)) return;
    auto next = std::make_unique<Layout>();
    next->seed = w.m_generationSeed;
    compute(w, *next);
    std::lock_guard<std::mutex> hold(layoutLock());
    for (const auto &l : layouts()) if (l->seed == next->seed) return;
    layouts().push_back(std::move(next));
}

// ---------------------------------------------------------------------------------------- zone
// The top solid ground of a column (trees and leaves are not ground), read once before any block of
// the landmark is set (the shapes ask for the same columns in their dry pass first).
struct ZoneGround {
    World &w;
    Zone &z;
    Frame f;
    std::vector<int> memo = std::vector<int>(BlocksPerZone * BlocksPerZone, INT_MIN);
    int operator()(int u, int v)
    {
        const WardPoint q = f.at(u, v);
        if (q.u / BlocksPerZone != z.m_position[0] || q.v / BlocksPerZone != z.m_position[1])
            return int(w.terrainHeight(q.u, q.v, nullptr));
        int &m = memo[size_t(q.u % BlocksPerZone) + size_t(q.v % BlocksPerZone) * BlocksPerZone];
        if (m != INT_MIN) return m;
        auto *field = w.getField(q.u, q.v, &z);
        m = 0;
        if (!field) return m;
        for (int h = field->m_baseZ + field->m_size - 1; h >= field->m_baseZ; --h) {
            const int t = w.getBlock(q.u, q.v, h, &z).blockType();
            if (t == BlockAir || t == BlockLeaves || t == BlockTree) continue;
            m = h;
            break;
        }
        return m;
    }
};
// The dry pass: which of the zone's columns the landmark touches.
struct Footprint {
    Zone &z;
    Frame f;
    std::vector<unsigned char> cols = std::vector<unsigned char>(BlocksPerZone * BlocksPerZone, 0);
    int count = 0;
    void put(int u, int v, int, int m)
    {
        if (m == sh::Keep) return;
        const WardPoint q = f.at(u, v);
        if (q.u / BlocksPerZone != z.m_position[0] || q.v / BlocksPerZone != z.m_position[1]) return;
        unsigned char &c = cols[size_t(q.u % BlocksPerZone) + size_t(q.v % BlocksPerZone) * BlocksPerZone];
        if (!c) { c = 1; ++count; }
    }
    void feature(int, int, int, int, int) {}
};
// These small eroded shelves occupy natural ground outside the skeleton.
void oldShore(World &w,Zone &zone,const Frame &f,ZoneGround &surface,Footprint &touched,unsigned key) {
    namespace shore=fossil_shore;
    for(int v=shore::South;v<=shore::North;++v)for(int u=shore::West;u<=shore::East;++u) {
        const auto mark=shore::layer(key,u,v);
        if(mark==shore::Turf)continue;
        const auto at=f.at(u,v);
        if(!insideZone(zone.m_position[0],zone.m_position[1],at,2))continue;
        const int h=surface(u,v);
        if(h<2 || std::abs(surface(u+1,v)-h)>2 || std::abs(surface(u,v+1)-h)>2 ||
           std::abs(surface(u-1,v)-h)>2 || std::abs(surface(u,v-1)-h)>2)continue;
        if(!shore::ground(w.getBlock(at.u,at.v,h,&zone).blockType()) ||
           !w.getBlock(at.u,at.v,h-1,&zone).isSolid() ||
           w.getBlock(at.u,at.v,h+1,&zone).blockType()!=BlockAir)continue;
        bool occupied=false;
        if(auto *objects=w.getCellObjects(at.u/8,at.v/8,&zone))for(const auto &entry:*objects) {
            if(!entry.object)continue;
            auto size=entry.object->size;
            if(entry.object->rotation&1)std::swap(size[0],size[1]);
            if(std::abs(float(entry.object->position[0]-Fixed(at.u))-.5f)<=size[0]*.5f+.5f &&
               std::abs(float(entry.object->position[1]-Fixed(at.v))-.5f)<=size[1]*.5f+.5f){occupied=true;break;}
        }
        if(occupied)continue;
        touched.put(u,v,h,sh::Rock);
        const bool pressed=mark==shore::Broad || mark==shore::Small;
        if(pressed)w.setBlock(at.u,at.v,h,Block({0,0,0},BlockAir),&zone);
        w.setBlock(at.u,at.v,h-(pressed?1:0),shore::stone(mark,key,u,v),&zone);
    }
}
struct Placed { int what, u, v, h, arg; };
struct Blocks {
    World &w;
    Zone &z;
    Frame f;
    unsigned key;
    std::vector<Placed> features;
    void put(int u, int v, int h, int m)
    {
        if (m == sh::Keep) return;
        const WardPoint q = f.at(u, v);
        if (q.u / BlocksPerZone != z.m_position[0] || q.v / BlocksPerZone != z.m_position[1]) return;
        if (m == sh::Clear) {
            if (w.getBlock(q.u, q.v, h, &z).blockType() != BlockAir) w.setBlock(q.u, q.v, h, Block(Color(0, 0, 0), BlockAir), &z);
            return;
        }
        const sh::Rgb c = sh::color(m, sh::hash3(key, q.u, q.v, h));
        int type = BlockBuilding;
        if (m == sh::Bark || m == sh::BarkDark) type = BlockTree;
        else if (m == sh::Leaf || m == sh::LeafLight || m == sh::LeafGold) type = BlockLeaves;
        else if (m == sh::Rock || m == sh::RockDark) type = BlockRock;
        else if (m == sh::Dirt) type = BlockGround;
        else if (m == sh::Turf) type = BlockGrass;
        w.setBlock(q.u, q.v, h, Block(Color(c.r, c.g, c.b), static_cast<unsigned char>(type)), &z);
    }
    void feature(int what, int u, int v, int h, int arg) { features.push_back({what, u, v, h, arg}); }
};
template <class S, class G> bool draw(const Site &s, const sh::Site &p, G &ground, S &sink)
{
    switch (s.kind) {
    case ElderTree: sh::tree(p, ground, sink); return true;
    case SkyStair: sh::stair(p, ground, sink); return true;
    case HangingKeep: sh::keep(p, ground, sink); return true;
    case LongSpan: return sh::span(p, ground, sink);
    default: sh::bones(p, ground, sink); return true;
    }
}

// Whole stock trees that touch the footprint go (trunk and canopy together, so nothing is left hanging).
void clearTrees(World &w, Zone &z, const Footprint &fp)
{
    const int ox = z.m_position[0] * BlocksPerZone, oy = z.m_position[1] * BlocksPerZone;
    std::vector<std::array<int, 3>> open;
    auto tree = [&](int x, int y, int h) {
        if (x < ox || y < oy || x >= ox + BlocksPerZone || y >= oy + BlocksPerZone) return false;
        const int t = w.getBlock(x, y, h, &z).blockType();
        return t == BlockTree || t == BlockLeaves;
    };
    for (int ly = 0; ly < BlocksPerZone; ++ly)
        for (int lx = 0; lx < BlocksPerZone; ++lx) {
            if (!fp.cols[size_t(lx) + size_t(ly) * BlocksPerZone]) continue;
            auto *field = w.getField(ox + lx, oy + ly, &z);
            if (!field) continue;
            for (int h = field->m_baseZ; h < field->m_baseZ + field->m_size; ++h)
                if (tree(ox + lx, oy + ly, h)) open.push_back({ox + lx, oy + ly, h});
        }
    const Block air(Color(0, 0, 0), BlockAir);
    int removed = 0;
    while (!open.empty() && removed < 120000) {
        const auto c = open.back();
        open.pop_back();
        if (!tree(c[0], c[1], c[2])) continue;
        w.setBlock(c[0], c[1], c[2], air, &z);
        ++removed;
        static const int steps[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
        for (const auto &d : steps)
            if (tree(c[0] + d[0], c[1] + d[1], c[2] + d[2])) open.push_back({c[0] + d[0], c[1] + d[1], c[2] + d[2]});
    }
}
// Ground plants now inside a block, or left in the air by a cleared tree, go; spawns and pickups inside
// a block rise to the first air above.
void settle(World &w, Zone &z, const Footprint &fp)
{
    const int ox = z.m_position[0] * BlocksPerZone, oy = z.m_position[1] * BlocksPerZone;
    auto touched = [&](int x, int y) {
        const int lx = x - ox, ly = y - oy;
        return lx >= 0 && ly >= 0 && lx < BlocksPerZone && ly < BlocksPerZone && fp.cols[size_t(lx) + size_t(ly) * BlocksPerZone];
    };
    for (auto it = z.m_plants.begin(); it != z.m_plants.end();) {
        const int x = int(it->position[0]), y = int(it->position[1]), h = int(std::floor(float(it->position[2])));
        // (A plant on or in water keeps its place: only bare air under it means its ground went.)
        if (touched(x, y) && (w.getBlock(x, y, h, &z).isSolid() || w.getBlock(x, y, h - 1, &z).blockType() == BlockAir)) it = z.m_plants.erase(it);
        else ++it;
    }
    auto rise = [&](Point &p) {
        const int x = int(p[0]), y = int(p[1]);
        if (!touched(x, y)) return;
        int h = int(std::floor(float(p[2])));
        if (!w.getBlock(x, y, h, &z).isSolid()) return;
        for (int k = 0; k < 140 && w.getBlock(x, y, h, &z).isSolid(); ++k) ++h;
        p[2] = Fixed(h) + .1f;
    };
    for (auto *s : z.m_spawns) rise(s->position);
    for (auto &item : z.m_items) rise(item.position);
}

// A canopy resident keeps to its own place on the Nest Ring: birds circle out and back while awake
// (owls by night), squirrels and the monkey potter about the planks. Host-driven, as the sky rookery.
class Nester final : public Behavior {
public:
    Nester(int x, int y, int h, int kind, unsigned seed) : m_x(x), m_y(y), m_floor(h), m_kind(kind), m_seed(seed) {}
    Behavior *clone() override { return new Nester(m_x, m_y, m_floor, m_kind, m_seed); }
    bool Update(Creature *c, World *world, int ms, ServerUpdates *out) override
    {
        if (!out || world->m_client) return true;
        auto &body = c->m_entityData;
        const int minute = world->m_time / 60000;
        const bool bird = m_kind == sh::Owl || m_kind == sh::Parrot;
        const bool awake = m_kind == sh::Owl ? (minute >= 1080 || minute < 360) : (minute >= 340 && minute < 1140);
        const int period = 24000 + int(m_seed % 7u) * 1000;
        const int cycle = int((unsigned(world->getClock()) + m_seed) % unsigned(period));
        float ox = 0.f, oy = 0.f, rise = 0.f;
        if (awake && bird && cycle > 7000) {
            const float phase = float(cycle - 7000) * sh::Tau / float(period - 7000), reach = 1.f - std::cos(phase);
            const float heading = float(m_seed % 628u) * .01f;
            ox = std::cos(heading) * 3.2f * reach - std::sin(heading) * 2.4f * std::sin(phase);
            oy = std::sin(heading) * 3.2f * reach + std::cos(heading) * 2.4f * std::sin(phase);
            rise = 2.2f * reach;
        } else if (awake && !bird) {
            static const float spots[4][2] = {{0.f, 0.f}, {1.6f, .4f}, {.3f, -1.5f}, {-1.4f, .8f}};
            const int spot = int((unsigned(cycle) * 4u / unsigned(period) + m_seed) % 4u);
            ox = spots[spot][0]; oy = spots[spot][1];
        }
        const Fixed tx = Fixed(m_x) + .5f + ox, ty = Fixed(m_y) + .5f + oy;
        int perch = m_floor;
        if (auto *field = world->getField(int(tx), int(ty)))
            for (int h = m_floor + 4; h >= m_floor - 3; --h)
                if (field->getBlock(h - field->m_baseZ).isSolid()) { perch = h + 1; break; }
        const Point next(tx, ty, Fixed(perch) + body.appearance.size[2] * .5f + .1f + rise);
        const auto delta = plasma::Vector<3, float>(next - body.position);
        const float distance = std::sqrt(delta.squaredLength());
        if (distance > .08f) {
            const float speed = bird ? 4.4f : 2.6f;
            const float step = (std::min)(distance, speed * float((std::min)(ms, 160)) / 1000.f);
            body.position += Point(delta * (step / distance));
            if (std::abs(delta[0]) + std::abs(delta[1]) > .18f) body.rotation[2] = std::atan2(-delta[0], delta[1]) * 57.29578f;
        }
        body.acceleration = {0, 0, 0};
        body.velocity = {0, 0, 0};
        if (awake && bird && cycle >= 7100 && cycle - ms < 7100) {
            ServerUpdates::SoundPacket call;
            call.position = plasma::Vector<3, float>(body.position);
            call.sound = m_kind == sh::Owl ? SoundOwl1 : SoundBird1;
            call.pitch = m_kind == sh::Owl ? .85f : 1.12f;
            call.volume = .22f;
            out->sounds.push_back(call);
        }
        return true;
    }

private:
    int m_x, m_y, m_floor, m_kind;
    unsigned m_seed;
};

// The lone reward: a purple weapon of the zone's level and a few silver coins, all from the key.
Item reward(unsigned key, int level, int which)
{
    static const unsigned char ids[] = {WeaponSword, WeaponAxe, WeaponMace, WeaponLongsword, WeaponGreatsword, WeaponBow, WeaponStaff, WeaponWand};
    const int pick = int(key % 8u);
    Item item;
    item.category = ItemCategoryWeapon;
    item.id = ids[pick];
    item.material = static_cast<unsigned char>(pick >= 5 ? ItemMaterialWood : ItemMaterialIron);
    item.rarity = ItemRarityPurple;
    item.level = static_cast<short>((std::max)(1, level + which));
    item.modifier = key;
    return item;
}
void furnish(World &w, Zone &z, const Site &s, const Frame &f, const std::vector<Placed> &features, int level)
{
    for (const auto &p : features) {
        const WardPoint q = f.at(p.u, p.v);
        if (q.u / BlocksPerZone != z.m_position[0] || q.v / BlocksPerZone != z.m_position[1]) continue;
        const Point at(Fixed(q.u) + .5f, Fixed(q.v) + .5f, Fixed(p.h));
        if (p.what == sh::Lamp) {
            Zone::Plant light;
            light.type = PlantLantern02; light.flags = 1 << PlantFlagEmissive;
            light.rotation = 0; light.scale = .10f; light.daylight = 255.f;
            light.position = at;
            light.color = {1.f, .78f, .45f};
            z.m_plants.push_back(light);
        } else if (p.what == sh::Chest) {
            Zone::Object chest;
            chest.type = StaticObjectChest;
            chest.rotation = (f.turn + 2) & 3;
            chest.position = at;
            chest.size = plasma::Vector<3, float>(3.f, 2.f, 2.f);
            chest.active = StaticObjectStockedChest;
            chest.inventory.m_inventoryTabs.resize(5);
            chest.inventory.add(reward(s.key * 2246822519u + unsigned(p.arg), level, p.arg == sh::KeepReward ? 1 : 0));
            Item silver;
            silver.category = ItemCategoryCoin; silver.id = CoinCoin; silver.material = ItemMaterialSilver;
            silver.level = static_cast<short>(2 + (std::max)(1, level) / 3);
            chest.inventory.add(silver);
            z.m_objects.push_back(chest);
        } else if (p.what == sh::Resident) {
            static const int races[] = {RaceOwl, RaceParrot, RaceSquirrel, RaceMonkey};
            static const char *const titles[] = {"Canopy Owl", "Canopy Parrot", "Bark Squirrel", "Canopy Monkey"};
            const int kind = std::clamp(p.arg, 0, 3);
            auto *spawn = new Spawn;
            spawn->position = Point(at[0], at[1], at[2] + .15f);
            spawn->race = races[kind]; spawn->level = 1; spawn->hostilityType = HostilityFriendlyNpc;
            spawn->setName(titles[kind]);
            spawn->rotation = float(sh::hash3(s.key, q.u, q.v, 5) % 360u);
            spawn->m_behavior = new Nester(q.u, q.v, p.h, kind, sh::hash3(s.key, q.u, q.v, 7));
            spawn->spawnRadius = 165.f;
            z.m_spawns.push_back(spawn);
        }
    }
}
int median(int *values, int count)
{
    std::sort(values, values + count);
    return values[count / 2];
}

} // namespace

const Layout *layout(const World &w)
{
    std::lock_guard<std::mutex> hold(layoutLock());
    for (const auto &l : layouts()) if (l->seed == w.m_generationSeed) return l.get();
    return nullptr;
}

void build(World &w, Zone &z, int level)
{
    if (!active(w)) return;
    ensureLayout(w);
    const Layout *l = layout(w);
    if (!l) return;
    const int zx = z.m_position[0], zy = z.m_position[1];
    const Site *site = nullptr;
    for (int i = 0; i < l->count; ++i)
        if (l->sites[i].x / BlocksPerZone == zx && l->sites[i].y / BlocksPerZone == zy) site = &l->sites[i];
    if (!site) return;
    auto recordSite=[&](bool built) {
        std::lock_guard<std::mutex> hold(layoutLock());
        if(built) missedSites().erase(address(w,*site));
        else missedSites().insert(address(w,*site));
    };
    // Anything else of its own in the zone keeps it; the landmark simply is not there.
    if (z.cell.kind != Region::Cell::StructureNone || z.m_ancientSite >= 0 || z.m_skyFloor || z.m_skyFeature.kind != sky::Site::None ||
        z.m_voiceSite >= 0 || z.m_scarBasin > 0 || z.m_sleepingHill.heart >= 0) {
        recordSite(false); return;
    }
    const Site &s = *site;
    const Frame f{s.x, s.y, s.turn};
    ZoneGround ground{w, z, f};
    sh::Site p;
    p.key = s.key; p.a = s.a; p.b = s.b;
    int samples[9], count = 0;
    switch (s.kind) {
    case ElderTree:
    case BoneField:
        for (int u = -16; u <= 16; u += 16) for (int v = -16; v <= 16; v += 16) samples[count++] = ground(u, v);
        p.base = median(samples, count);
        break;
    case SkyStair: {
        const int v0 = sh::stairFoot(s.a);
        for (int i = 0; i < 9; ++i) samples[count++] = ground(0, v0 + (s.a + 6) * i / 8);
        p.base = median(samples, count);
        break;
    }
    case HangingKeep: {
        // The keel keeps well clear of the valley as the zone actually stands.
        int top = 0;
        for (int u = -28; u <= 28; u += 4)
            for (int v = -28; v <= 28; v += 4) if (u * u + v * v <= 28 * 28) top = (std::max)(top, ground(u, v));
        p.base = (std::max)(s.base, top + 36);
        p.b = p.base + (s.a + 2) / 3 + 3;
        break;
    }
    default: p.base = s.base; break;
    }
    Footprint fp{z, f};
    if (!draw(s, p, ground, fp) || !fp.count) { recordSite(false); return; }
    clearTrees(w, z, fp);
    Blocks blocks{w, z, f, s.key};
    draw(s, p, ground, blocks);
    if(s.kind==BoneField)oldShore(w,z,f,ground,fp,s.key);
    settle(w, z, fp);
    furnish(w, z, s, f, blocks.features, level);
    int a = p.a, b = p.b;
    if (s.kind == LongSpan) sh::spanEnds(p.base, ground, a, b);
    recordSite(true);
    z.m_landmark = s.kind;
    z.m_landmarkX = s.x; z.m_landmarkY = s.y; z.m_landmarkTurn = s.turn;
    z.m_landmarkBase = p.base; z.m_landmarkA = a; z.m_landmarkB = b;
}

bool place(World &w, const Point &position, std::wstring &title, std::wstring &detail, int *kind)
{
    if (!active(w)) return false;
    const int x = int(position[0]), y = int(position[1]), h = int(position[2]);
    Zone *z = w.zone(x / BlocksPerZone, y / BlocksPerZone);
    if (!z || z->m_landmark < 0 || z->m_landmark >= KindCount) return false;
    const Frame f{z->m_landmarkX, z->m_landmarkY, z->m_landmarkTurn};
    const WardPoint q = f.local(x - z->m_landmarkX, y - z->m_landmarkY);
    const int base = z->m_landmarkBase, a = z->m_landmarkA, b = z->m_landmarkB;
    const float d = std::sqrt(float(q.u) * q.u + float(q.v) * q.v);
    const wchar_t *part = nullptr;
    switch (z->m_landmark) {
    case ElderTree:
        if (d > 44.f || h < base - 10 || h > base + sh::TreeLook + 14) return false;
        part = h >= base + sh::TreeLook - 1 && d <= 8.f ? L"The crown lookout" :
               std::abs(h - (base + sh::TreeRing + 1)) <= 3 && d <= 19.f ? L"The Nest Ring" : L"A tree older than any road";
        break;
    case SkyStair: {
        const int v0 = sh::stairFoot(a);
        if (std::abs(q.u) > 9 || q.v < v0 - 8 || q.v > v0 + a + 12 || h > base + a + 16) return false;
        part = h >= base + a ? L"A doorway into the sky" : L"Nobody remembers who built it";
        break;
    }
    case HangingKeep:
        if (d <= 32.f && h >= base - 30 && h <= base + 28) part = L"An abandoned sky fortress";
        else if (std::abs(q.u) <= 10 && std::abs(q.v + a) <= 10 && h <= b + 8) part = L"Where the keep was moored";
        else if (std::abs(q.u - 7) <= 6 && std::abs(q.v - 8) <= 6 && h < base - 24) part = L"The broken anchor";
        else return false;
        break;
    case LongSpan:
        if (std::abs(q.u) > 10 || q.v < a - 8 || q.v > b + 8 || h > base + 14) return false;
        part = h < base - 5 ? L"Beneath the old bridge" : std::abs(q.v) <= 9 ? L"The rope crossing" : L"An old bridge across the valley";
        break;
    default: {
        if (d > 92.f || std::abs(h - base) > 40) return false;
        const float k = sh::BoneScale;
        part = q.u>=fossil_shore::West && q.u<=fossil_shore::East && q.v>=fossil_shore::South &&
               q.v<=fossil_shore::North && fossil_shore::identify(w.getBlock(x,y,int(position[2])-2,nullptr))!=fossil_shore::Turf ?
               L"The old shoreline" : std::abs(q.u) <= int(12.f * k) && q.v <= int(-24.f * k) && q.v >= int(-56.f * k) ? L"The great skull" :
               q.u >= -4 && q.u <= int(30.f * k) && q.v >= int(-26.f * k) && q.v <= int(14.f * k) ? L"Ribs of a beast older than the road" :
               L"Bones older than the road";
        break;
    }
    }
    title = names[z->m_landmark];
    detail = part;
    if (kind) *kind = z->m_landmark;
    return true;
}

std::wstring hearsay(const World &w, int x, int y, unsigned key, unsigned turn)
{
    if (!active(w)) return std::wstring();
    // Faint: only one ask in three turns to the far-off wonders at all.
    if (((key >> 5) + turn) % 3u != 0u) return std::wstring();
    const Layout *l = layout(w);
    if (!l) return std::wstring();
    std::array<const Site *,MaxSites> candidates{};
    int count=0;
    {
        std::lock_guard<std::mutex> hold(layoutLock());
        for (int i=0;i<l->count;++i) {
            const Site &s=l->sites[i];
            const float dx=float(s.x-x),dy=float(s.y-y),d=dx*dx+dy*dy;
            if(d>=600.f*600.f && d<=7500.f*7500.f && !missedSites().count(address(w,s)))
                candidates[count++]=&s;
        }
    }
    if (!count) return std::wstring();
    // Landmarks share the existing rare rumor slot. On subsequent tellings the speaker
    // can remember a different road, even when a nearer landmark is always in range.
    const Site *best=candidates[((key>>12)+turn/3u)%unsigned(count)];
    // Patch 725 (the player: "It said enemies were northwest of me, so I looked at the compass and headed northwest, but it was the opposite direction"): Alpha's compass on the screen reads north at +y and east at +x (measured: looking along +y it shows N, along +x it shows E), so these words had north and south the wrong way round. The words follow the compass now; the sector index is unchanged.
    static const wchar_t *const ways[] = {L"south", L"southeast", L"east", L"northeast", L"north", L"northwest", L"west", L"southwest"};
    const int dx = best->x - x, dy = best->y - y;
    const int way = (int(std::lround(std::atan2(double(dx), double(-dy)) * 4. / 3.141592653589793)) + 8) % 8;
    const float d = std::hypot(float(dx),float(dy));
    const std::wstring span = std::wstring(d < 1200.f ? L"not far" : d < 2600.f ? L"a good walk" : d < 4500.f ? L"a long day's walk" : L"many days' walk") +
                              L" to the " + ways[way];
    static const wchar_t *const told[KindCount][2][2] = {
        {{L"Folk talk of a tree taller than any hill, ", L". Birds live in it like a town."},
         {L"My gran climbed the oldest tree in the world once, ", L". There's a stair round its trunk, she says."}},
        {{L"There's a stone stair, ", L", that climbs into the sky and just stops. Nobody knows who built it."},
         {L"A shepherd swears he saw stairs going up into the clouds, ", L". Says there's a door at the top."}},
        {{L"Hunters say a castle hangs in the air over a valley, ", L". No way up but the wind."},
         {L"There's an old fort floating over the hills, ", L". Its chain snapped long before my time."}},
        {{L"There's a bridge ", L" longer than our whole town. The middle's fallen in; somebody strung a rope across."},
         {L"There's an old bridge over a deep valley, ", L". My father said giants built it."}},
        {{L"Out on the plain, ", L", there are bones bigger than houses. The crows won't land on them."},
         {L"A drover found ribs sticking out of the ground, ", L". Tall as trees, he said. Something died there long ago."}}};
    const auto &line = told[best->kind][(key >> 9) & 1u];
    return std::wstring(line[0]) + span + line[1];
}

} } // namespace cube::landmarks
