// The overworld places (WildPlaces.h): which zone holds one, which of the fifty it is, and how the
// shape drawn by the kit (WildPlaceKit.inl and the two shape files) becomes blocks, lights, growth,
// chests and foes in the zone.
#include "cube/WildPlaces.h"
#include "CanopyWatch.h"
#include "cube/CaveFoliage.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include "cube/RoadSurface.h"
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
#include <cstdlib>
#include <vector>

#include "WildPlaceKit.inl"
#include "WildPlaceShapesA.inl"
#include "WildPlaceShapesB.inl"
#include "WildPlaceKinds.inl"

namespace cube { namespace wildplaces {
namespace {
namespace ws = wildshape;
using Point = plasma::Vector<3, Fixed>;
using Color = plasma::Vector<3, unsigned char>;
using wollay::WardPoint;

// One open wild zone in this many holds a place.
constexpr unsigned OneIn = 10;
constexpr int R = ws::Grid::R;

unsigned mix(unsigned seed, int a, int b) { return wollay::landHash(seed ^ 0x57504c43u, a, b); }

// The same frame as the landmarks': turn 0 has +v on +y.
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

// Clear of the Crown, its procession and the starter lane (as the landmarks and the ancient gates).
bool openCountry(const World &w, int x, int y)
{
    static thread_local int seed = 0;
    static thread_local wollay::CrownPlan crown{};
    if (seed != w.m_generationSeed || !crown.key) { crown = wollay::crownPlan(w.m_generationSeed, true); seed = w.m_generationSeed; }
    return !wollay::crownCivicGround(x, y) && !voices::occupiesProcession(crown, x, y) &&
           !(std::abs(y - wollay::WorldMidpoint) < 420 && x > wollay::StarterX - 600);
}
// No town, castle, ruin, portal, island, cave or lake record of the zone's own region reaches the site.
// (Only that region is read: it is always loaded while its zone is built, on the host and the client alike.)
bool clearOfStructures(World &w, int x, int y, int margin)
{
    const int rx = x / BlocksPerSceneryRecord, ry = y / BlocksPerSceneryRecord;
    for (int i = -1; i <= 1; ++i)
        for (int j = -1; j <= 1; ++j) {
            if (rx + i < 0 || ry + j < 0 || (rx + i) / 8 != rx / 8 || (ry + j) / 8 != ry / 8) continue;
            const Region::Record *r = w.getRecord(rx + i, ry + j);
            if (!r || r->kind == Region::Record::SceneryNone) continue;
            const float dx = float(int(r->center[0]) - x), dy = float(int(r->center[1]) - y);
            float reach = 0.f;
            if (r->kind == Region::Record::SceneryCity) reach = r->radius + 300.f + float(margin);
            else if (r->kind == Region::Record::SceneryCastle || r->kind == Region::Record::SceneryRuins ||
                     r->kind == Region::Record::SceneryPortal || r->kind == Region::Record::SceneryIsland ||
                     r->kind == Region::Record::SceneryCave || r->kind == Region::Record::SceneryLake)
                reach = (std::max)(r->radius, 60.f) + float(margin);
            if (reach > 0.f && dx * dx + dy * dy < reach * reach) return false;
        }
    return true;
}
bool river(World &w, int x, int y) { return 1.f - w.riverDistance(x, y, nullptr) * 50.f > -.6f; }

// The natural top of each of the zone's columns (trees and leaves are not ground), read once before
// any block of the place is set.
struct Column { int top = 0; unsigned char type = 0; bool wet = false; Color color{0, 0, 0}; };
struct ZoneGround {
    World &w;
    Zone &z;
    std::vector<Column> memo = std::vector<Column>(BlocksPerZone * BlocksPerZone);
    std::vector<unsigned char> known = std::vector<unsigned char>(BlocksPerZone * BlocksPerZone, 0);
    const Column &at(int x, int y)
    {
        const size_t i = size_t(x % BlocksPerZone) + size_t(y % BlocksPerZone) * BlocksPerZone;
        Column &c = memo[i];
        if (known[i]) return c;
        known[i] = 1;
        auto *field = w.getField(x, y, &z);
        if (!field) return c;
        for (int h = field->m_baseZ + field->m_size - 1; h >= field->m_baseZ; --h) {
            const Block b = w.getBlock(x, y, h, &z);
            const int t = b.blockType();
            if (t == BlockAir || t == BlockLeaves || t == BlockTree) continue;
            if (t == BlockWater) { c.wet = true; continue; }
            c.top = h; c.type = static_cast<unsigned char>(t); c.color = b.color;
            break;
        }
        return c;
    }
    void level(int x, int y, int top) { memo[size_t(x % BlocksPerZone) + size_t(y % BlocksPerZone) * BlocksPerZone].top = top; }
};
bool groundType(int t) { return t == BlockGrass || t == BlockSand || t == BlockSnow || t == BlockGround || t == BlockRock || t == BlockWet; }

// Whole stock trees that touch the footprint go (trunk and canopy together, so nothing is left hanging).
void clearTrees(World &w, Zone &z, const std::vector<unsigned char> &cols, int cx, int cy)
{
    const int ox = z.m_position[0] * BlocksPerZone, oy = z.m_position[1] * BlocksPerZone;
    std::vector<std::array<int, 3>> open;
    auto tree = [&](int x, int y, int h) {
        if (x < ox || y < oy || x >= ox + BlocksPerZone || y >= oy + BlocksPerZone) return false;
        // (A wood's crowns touch one another: the felling stops a little way past the site.)
        if (std::abs(x - cx) > R + 14 || std::abs(y - cy) > R + 14) return false;
        const int t = w.getBlock(x, y, h, &z).blockType();
        return t == BlockTree || t == BlockLeaves;
    };
    for (int ly = 0; ly < BlocksPerZone; ++ly)
        for (int lx = 0; lx < BlocksPerZone; ++lx) {
            if (!cols[size_t(lx) + size_t(ly) * BlocksPerZone]) continue;
            auto *field = w.getField(ox + lx, oy + ly, &z);
            if (!field) continue;
            for (int h = field->m_baseZ; h < field->m_baseZ + field->m_size; ++h)
                if (tree(ox + lx, oy + ly, h)) open.push_back({ox + lx, oy + ly, h});
        }
    const Block air(Color(0, 0, 0), BlockAir);
    int removed = 0;
    while (!open.empty() && removed < 160000) {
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
// Ground plants now inside a block, or left in the air, go; spawns and pickups inside a block rise to
// the first air above.
void settle(World &w, Zone &z, const std::vector<unsigned char> &cols)
{
    const int ox = z.m_position[0] * BlocksPerZone, oy = z.m_position[1] * BlocksPerZone;
    auto touched = [&](int x, int y) {
        const int lx = x - ox, ly = y - oy;
        return lx >= 0 && ly >= 0 && lx < BlocksPerZone && ly < BlocksPerZone && cols[size_t(lx) + size_t(ly) * BlocksPerZone];
    };
    for (auto it = z.m_plants.begin(); it != z.m_plants.end();) {
        const int x = int(it->position[0]), y = int(it->position[1]), h = int(std::floor(float(it->position[2])));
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

// What a chest holds: a weapon of the zone's level whose rarity is the chest's standing (a wayside box,
// a store, the master's hoard) and some coin, all from the key.
void stock(Zone::Object &chest, unsigned key, int level, int standing)
{
    static const unsigned char ids[] = {WeaponSword, WeaponAxe, WeaponMace, WeaponLongsword, WeaponGreatsword, WeaponBow, WeaponStaff, WeaponWand};
    const int pick = int(key % 8u);
    Item item;
    item.category = ItemCategoryWeapon;
    item.id = ids[pick];
    item.material = static_cast<unsigned char>(pick >= 5 ? ItemMaterialWood : ItemMaterialIron);
    item.rarity = static_cast<unsigned char>(standing >= 2 ? ItemRarityPurple : standing == 1 ? ItemRarityBlue : ItemRarityGreen);
    item.level = static_cast<short>((std::max)(1, level + (standing >= 2 ? 1 : 0)));
    item.modifier = key;
    chest.inventory.add(item);
    Item coin;
    coin.category = ItemCategoryCoin; coin.id = CoinCoin;
    coin.material = static_cast<unsigned char>(standing >= 2 ? ItemMaterialGold : ItemMaterialSilver);
    coin.level = static_cast<short>(standing >= 2 ? 1 + (std::max)(1, level) / 8 : 2 + (std::max)(1, level) / 3 + standing * 2);
    chest.inventory.add(coin);
}

void plant(Zone &z, const Point &at, int growth, unsigned q, bool under)
{
    namespace CF = cave_foliage;
    Zone::Plant p;
    p.position = at;
    p.rotation = float(q % 360u);
    p.daylight = under ? 200.f : 255.f;
    p.scale = .085f + .03f * float((q >> 9) % 8u) / 7.f;
    auto cave = [&](int look, int kind) {
        const auto &g = CF::growth[look * CF::Kinds + kind];
        p.type = PlantCaveGrowth + look * CF::Kinds + kind;
        p.scale = g.scale * (.84f + .32f * float((q >> 21) % 64u) / 63.f);
        if (g.sway) p.flags |= 1 << PlantFlagSway;
        if (g.glow) p.flags |= 1 << PlantFlagEmissive;
    };
    switch (growth) {
    case ws::Grass: p.type = ((q >> 4) & 1u) ? int(PlantGrass) : int(PlantGrass2); p.flags |= 1 << PlantFlagSway; break;
    case ws::Flower: {
        static const int kinds[] = {PlantFlowers, PlantFlowers2, PlantMeadowPoppy, PlantMeadowBell, PlantCornflower, PlantTulipsColorful};
        p.type = kinds[(q >> 4) % 6u];
        break;
    }
    case ws::Fern: cave(0, 2); break;                          // the Overgrown Caverns' fern
    case ws::Shroom: cave(3, 1 + int((q >> 4) & 1u)); break;   // the Mushroom Meadow's caps
    case ws::Reed: p.type = PlantReed; p.flags |= 1 << PlantFlagSway; break;
    case ws::Vine: p.type = PlantLiana; p.flags &= ~(1u << PlantFlagNeedsSupport); break;
    case ws::Web: p.type = ((q >> 4) & 1u) ? int(PlantCobwebs) : int(PlantCobwebs2); p.flags &= ~(1u << PlantFlagNeedsSupport); break;
    case ws::Scrub: p.type = ((q >> 4) & 1u) ? int(PlantDesertFlower01) : int(PlantDesertFlower02); break;
    case ws::Lily: p.type = ((q >> 4) & 1u) ? int(PlantWaterLily01) : int(PlantWaterLily02); p.flags &= ~(1u << PlantFlagNeedsSupport); break;
    default: p.type = PlantTorchYellow; p.flags = 1 << PlantFlagEmissive; p.scale = .10f; p.color = {1.f, .8f, .45f}; break;
    }
    z.m_plants.push_back(p);
}

const wchar_t *const details[ws::LayoutCount] = {
    L"Pillared halls under the hill", L"A cavern round a lake of fire", L"Caves that glow", L"An old cistern, still full",
    L"Galleries round a dark well", L"A mine somebody left in a hurry", L"A foundry under the ground", L"A stepped tomb",
    L"A sinkhole with a way down", L"A ruined keep, not empty", L"A hollow giant", L"A wreck, picked over",
    L"A spire of crystal", L"A village off the ground", L"A manor going under", L"The bones of something vast", L"A maze",
};

} // namespace

unsigned siteKey(const World &w, int zx, int zy, int &cx, int &cy)
{
    const unsigned pick = mix(unsigned(w.m_generationSeed), zx, zy);
    // (The hidden test harness can ask for a site in every zone, so that each kind can be looked at near at hand.)
    if (harnessKind.load() < 0 && pick % OneIn) return 0;
    const unsigned key = wollay::landHash(pick ^ 0x9e3779b9u, zx * 7 + 1, zy * 13 + 5) | 1u;
    cx = zx * BlocksPerZone + 72 + int((key >> 8) % 113u); cy = zy * BlocksPerZone + 72 + int((key >> 16) % 113u);
    return key;
}

bool candidate(const World &w, int zoneX, int zoneY, int &x, int &y) { return active(w) && siteKey(w, zoneX, zoneY, x, y) != 0; }

void build(World &w, Zone &z, int level)
{
    if (!active(w)) return;
    const int zx = z.m_position[0], zy = z.m_position[1];
    int cx = 0, cy = 0;
    const unsigned key = siteKey(w, zx, zy, cx, cy);
    if (!key) return;
    // Anything else of its own in the zone keeps it; the place simply is not there.
    // (Why a picked zone stands empty is kept as -2 less the reason, for the test harness's "where".)
    enum { Taken, Structures, Road, Fixtures, Wet, River, NoField, Steep };
    auto refuse = [&z](int why) { z.m_wildPlace = -2 - why; };
    if (z.cell.kind != Region::Cell::StructureNone || z.m_ancientSite >= 0 || z.m_skyFloor || z.m_skyFeature.kind != sky::Site::None ||
        z.m_voiceSite >= 0 || z.m_scarBasin > 0 || z.m_sleepingHill.heart >= 0 || z.m_landmark >= 0) return refuse(Taken);
    const int ox = zx * BlocksPerZone, oy = zy * BlocksPerZone;
    ZoneGround ground{w, z};
    // The site: the key's own spot, or the first of five more in the zone that is open country, off the roads,
    // clear of whatever was already built (wanderers and beasts are only moved off the walls), dry, off the
    // river and not a cliff.
    int base = 0, why = Taken;
    auto fits = [&](int x, int y) {
        if (!openCountry(w, x, y) || !clearOfStructures(w, x, y, 90)) return int(Structures);
        if (w.roadNetworkDistance(x, y) < 80.f * .0002f) return int(Road);
        for (const auto &o : z.m_objects)
            if (std::abs(int(o.position[0]) - x) <= R + 6 && std::abs(int(o.position[1]) - y) <= R + 6) return int(Fixtures);
        int low = INT_MAX, high = INT_MIN, samples[25], count = 0;
        for (int a = -48; a <= 48; a += 12)
            for (int b = -48; b <= 48; b += 12) {
                const Column &c = ground.at(x + a, y + b);
                if (c.wet || c.top <= 3) return int(Wet);
                if ((a % 24) == 0 && (b % 24) == 0) { if (river(w, x + a, y + b)) return int(River); samples[count++] = c.top; }
                low = (std::min)(low, c.top); high = (std::max)(high, c.top);
            }
        if (high - low > 56) return int(Steep);
        std::sort(samples, samples + count);
        base = samples[count / 2];
        return -1;
    };
    for (int attempt = 0;; ++attempt) {
        why = fits(cx, cy);
        if (why < 0) break;
        if (attempt == 5) return refuse(why);
        const unsigned again = ws::hash3(key, attempt, zx, zy);
        cx = ox + 72 + int((again >> 4) % 113u); cy = oy + 72 + int((again >> 14) % 113u);
    }
    const Frame f{cx, cy, int((key >> 26) & 3u)};

    const Column centre = ground.at(cx, cy);
    const auto *field = w.getField(cx, cy, &z);
    if (!field) return refuse(NoField);
    const int land = int(wollay::landAt(w.m_generationSeed, cx, cy, w.m_compactSettlements, w.m_livingGeography).biome);
    int country = int(roadsurf::classify(centre.type, field->temperature, field->humidity, field->firelands, land));
    int index = int((key >> 3) % unsigned(ws::KindsPerBiome));
    // (The hidden test harness can ask for one kind everywhere, to look at each in the game.)
    const int asked = harnessKind.load();
    if (asked >= 0 && asked < ws::Biomes * ws::KindsPerBiome) { country = asked / ws::KindsPerBiome; index = asked % ws::KindsPerBiome; }
    const ws::Kind &kind = ws::kindOf(country, index);

    // The site is levelled, as the ground under a town is: flat at the base across its middle and easing
    // out to the land as it lies by the edge of the box, in each column's own turf, sand or snow.
    std::vector<unsigned char> cols(BlocksPerZone * BlocksPerZone, 0);
    const Block open(Color(0, 0, 0), BlockAir);
    for (int u = -R; u <= R; ++u)
        for (int v = -R; v <= R; ++v) {
            const WardPoint q = f.at(u, v);
            const Column c = ground.at(q.u, q.v);
            if (c.wet || !groundType(c.type)) continue;
            const float a = float(u) / float(R), b = float(v) / float(R);
            float t = std::clamp((std::sqrt(std::sqrt(a * a * a * a + b * b * b * b)) - .76f) / .22f, 0.f, 1.f);
            t = t * t * (3.f - 2.f * t);
            const int target = base + int(std::lround(float(c.top - base) * t));
            if (target == c.top) continue;
            const Block turf(c.color, c.type);
            if (target < c.top) {
                for (int h = target + 1; h <= c.top; ++h) w.setBlock(q.u, q.v, h, open, &z);
                w.setBlock(q.u, q.v, target, turf, &z);
            } else for (int h = c.top + 1; h <= target; ++h) w.setBlock(q.u, q.v, h, turf, &z);
            ground.level(q.u, q.v, target);
            if (target < c.top || target > c.top + 1) cols[size_t(q.u - ox) + size_t(q.v - oy) * BlocksPerZone] = 1;
        }

    ws::Grid g;
    g.key = key;
    for (int u = -R; u <= R; ++u)
        for (int v = -R; v <= R; ++v) {
            const WardPoint q = f.at(u, v);
            g.ground[size_t(u + R) * ws::Grid::W + size_t(v + R)] = static_cast<short>(std::clamp(ground.at(q.u, q.v).top - base, -120, 120));
        }
    // The place's turf, sand or snow is the country's own.
    ws::Theme theme = kind.theme;
    if (groundType(centre.type)) theme.moss = ws::Rgb{centre.color[0], centre.color[1], centre.color[2]};
    ws::draw(kind.layout, g, theme);

    for (int u = -R; u <= R; ++u)
        for (int v = -R; v <= R; ++v) {
            bool any = false;
            for (int h = ws::Grid::Lo; h <= ws::Grid::Hi && !any; ++h) any = g.type(u, v, h) != ws::Keep;
            if (!any) continue;
            const WardPoint q = f.at(u, v);
            cols[size_t(q.u - ox) + size_t(q.v - oy) * BlocksPerZone] = 1;
        }
    clearTrees(w, z, cols, cx, cy);

    const Block air(Color(0, 0, 0), BlockAir), dryAir(Color(0, 0, 0), static_cast<unsigned char>(BlockAir | (1 << BlockFlagInterior)));
    auto alike = [](int a, int b) { return std::abs(a - b) <= 7; };
    for (int u = -R; u <= R; ++u)
        for (int v = -R; v <= R; ++v) {
            const WardPoint q = f.at(u, v);
            const Column &col = ground.at(q.u, q.v);
            for (int h = ws::Grid::Lo; h <= ws::Grid::Hi; ++h) {
                const unsigned cell = g.cells[ws::Grid::at(u, v, h)];
                const int type = int(cell >> 24);
                if (type == ws::Keep) continue;
                const int zh = base + h;
                if (type == ws::Air) {
                    // (Open air at or under the sea's level would fill with water unless it is marked as a room's.)
                    if (zh <= 0) w.setBlock(q.u, q.v, zh, dryAir, &z);
                    else if (zh <= col.top || w.getBlock(q.u, q.v, zh, &z).blockType() != BlockAir) w.setBlock(q.u, q.v, zh, air, &z);
                    continue;
                }
                Color c(static_cast<unsigned char>(cell >> 16), static_cast<unsigned char>(cell >> 8), static_cast<unsigned char>(cell));
                int block = BlockBuilding;
                switch (type) {
                case ws::Rock: block = BlockRock; break;
                case ws::Earth: block = BlockGround; break;
                case ws::Turf: block = BlockGrass; break;
                case ws::Sand: block = BlockSand; break;
                case ws::Snow: block = BlockSnow; break;
                case ws::Leaf: block = BlockLeaves; break;
                case ws::Trunk: block = BlockTree; break;
                case ws::Water: block = BlockWater; break;
                case ws::Glow: block = 13 | (1 << BlockFlagInterior); break;
                default: break;
                }
                // Ground the place laid at the surface in the country's colour is that column's own ground.
                if ((type == ws::Turf || type == ws::Sand || type == ws::Snow || type == ws::Rock) && groundType(col.type) && zh >= col.top - 6 &&
                    alike(c[0], theme.moss.r) && alike(c[1], theme.moss.g) && alike(c[2], theme.moss.b) && g.open(u, v, h + 1)) {
                    c = col.color; block = col.type;
                }
                w.setBlock(q.u, q.v, zh, Block(c, static_cast<unsigned char>(block)), &z);
            }
        }
    settle(w, z, cols);

    const int firstObject = int(z.m_objects.size()), firstSpawn = int(z.m_spawns.size());
    int chests = 0;
    for (const auto &p : g.features) {
        const WardPoint q = f.at(p.u, p.v);
        if (q.u < ox || q.v < oy || q.u >= ox + BlocksPerZone || q.v >= oy + BlocksPerZone) continue;
        const int zh = base + p.h;
        const Point at(Fixed(q.u) + .5f, Fixed(q.v) + .5f, Fixed(zh));
        const bool under = zh < ground.at(q.u, q.v).top - 1;
        const unsigned roll = ws::hash3(key, q.u, q.v, zh);
        if (p.what == ws::Lamp) {
            Zone::Plant light;
            light.type = PlantLantern02;
            light.flags = (1 << PlantFlagEmissive) | (under ? 1 << PlantFlagUndergroundLamp : 0);
            light.rotation = 0; light.scale = .10f; light.daylight = 255.f;
            light.position = at;
            light.color = {float(p.c.r) / 255.f, float(p.c.g) / 255.f, float(p.c.b) / 255.f};
            z.m_plants.push_back(light);
        } else if (p.what == ws::Plant) {
            plant(z, at, p.arg, roll, under);
        } else if (p.what == ws::Chest) {
            Zone::Object chest;
            chest.type = StaticObjectChest;
            chest.rotation = (f.turn + 2) & 3;
            chest.position = at;
            chest.size = plasma::Vector<3, float>(3.f, 2.f, 2.f);
            chest.active = StaticObjectStockedChest;
            chest.inventory.m_inventoryTabs.resize(5);
            stock(chest, key * 2246822519u + unsigned(++chests) * 40503u, level, p.arg);
            z.m_objects.push_back(chest);
        } else if (p.what == ws::Foe || p.what == ws::Boss) {
            const bool boss = p.what == ws::Boss;
            auto *s = new Spawn;
            s->position = Point(at[0], at[1], at[2] + .15f);
            s->race = boss ? kind.boss : kind.foes[std::clamp(p.arg, 0, 2)];
            s->level = (std::max)(1, level + (boss ? 2 : p.arg == 2 ? 1 : 0));
            s->hostilityType = HostilityEnemy; s->classType = 0; s->spawnRadius = 64.f;
            s->rotation = float(roll % 360u);
            if (p.perch) {
                const auto fire = f.at(0, 14);
                s->rotation = float(std::atan2(double(q.u - fire.u), double(fire.v - q.v)) * 57.2957795);
                wildcamps::canopyLookout(*s);
            }
            if (boss) { s->rarity = ItemRarityPurple; s->setName(kind.bossName); }
            else if (p.arg == 2) s->rarity = ItemRarityGreen;
            z.m_spawns.push_back(s);
        }
    }
    if (int(z.m_objects.size()) > firstObject) z.m_wildPlaceFirstObject = firstObject;   // Serializer::loadZone
    if (int(z.m_spawns.size()) > firstSpawn) z.m_wildPlaceFirstSpawn = firstSpawn;
    z.m_wildPlace = country * ws::KindsPerBiome + index;
    z.m_wildPlaceX = cx; z.m_wildPlaceY = cy; z.m_wildPlaceTurn = f.turn; z.m_wildPlaceBase = base;
    z.m_wildPlaceKey = key;
}

void illuminate(const Zone &z, Field &field, int x, int y)
{
    if (z.m_wildPlace < 0) return;
    if (std::abs(x - z.m_wildPlaceX) > R || std::abs(y - z.m_wildPlaceY) > R) return;
    constexpr int Least = 144;
    const int lo = (std::max)(0, z.m_wildPlaceBase + ws::Grid::Lo - 1 - field.m_baseZ);
    const int hi = (std::min)(field.m_size, z.m_wildPlaceBase + ws::Grid::Hi + 1 - field.m_baseZ);
    for (int i = lo; i < hi; ++i) {
        Block &open = field.m_blocks[i];
        const int type = open.blockType();
        if ((type == BlockAir || type == BlockWater) && open.color[0] < Least) open.color[0] = Least;
    }
}

bool place(World &w, const Point &position, std::wstring &title, std::wstring &detail)
{
    if (!active(w)) return false;
    const int x = int(position[0]), y = int(position[1]), h = int(position[2]);
    Zone *z = w.zone(x / BlocksPerZone, y / BlocksPerZone);
    if (!z || z->m_wildPlace < 0 || z->m_wildPlace >= ws::Biomes * ws::KindsPerBiome) return false;
    const Frame f{z->m_wildPlaceX, z->m_wildPlaceY, z->m_wildPlaceTurn};
    const WardPoint q = f.local(x - z->m_wildPlaceX, y - z->m_wildPlaceY);
    if (std::abs(q.u) > R - 4 || std::abs(q.v) > R - 4 || h < z->m_wildPlaceBase + ws::Grid::Lo - 2 || h > z->m_wildPlaceBase + ws::Grid::Hi) return false;
    const ws::Kind &kind = ws::kindOf(z->m_wildPlace / ws::KindsPerBiome, z->m_wildPlace % ws::KindsPerBiome);
    const std::string name = ws::titleOf(kind, z->m_wildPlaceKey);
    title.assign(name.begin(), name.end());
    detail = details[std::clamp(kind.layout, 0, int(ws::LayoutCount) - 1)];
    return true;
}

} } // namespace cube::wildplaces
