// Hostile settlements in the wild (WildCamps.h, notes229/enemy-camps.md). Included once, at the
// end of Fieldcraft.cpp, which already links the world, zone, spawn and update types.
//
// Generation is a pure function of the seed and the zone's own terrain: the same blocks, objects
// and spawns on the client and the host, laid after every other actor of the zone. No rand() is
// drawn while choosing or laying the camp; only the chest's stock and the people's gear draw it
// (revision-7 zones only, after every older draw of the zone).
#include "cube/WildCamps.h"
#include "cube/CombatBehavior.h"
#include "cube/CombatMoves.h"
#include "cube/SmokeCover.h"
#include "CanopyWatch.h"
#include "cube/LookAtPlayerBehavior.h"
#include "cube/RandomWalkBehavior.h"
#include "cube/WollayDifficulty.h"
#include "cube/WollayCrown.h"
#include <cmath>
#include <set>
#include <vector>

namespace cube { namespace wildcamps {
namespace {
using Pos = plasma::Vector<3, Fixed>;
using Vec = plasma::Vector<3, float>;
using Tone = plasma::Vector<3, unsigned char>;
constexpr unsigned Salt = 0x77636d70u; // "wcmp"
constexpr float Pi = 3.14159265f;
constexpr int NoGround = -100000, WetGround = -100001, Trunk = -100002, Built = -100003;
constexpr int ChestTabs = 5;  // WorldGeneration's ChestInventoryTabCount
constexpr int RestDays = 2, ChiefRestDays = 5;
constexpr int LongRest = 2000000000; // a spawn timer that does not run out while the rest lasts
const int DX[4] = {1, 0, -1, 0}, DY[4] = {0, 1, 0, -1};

bool hosted(World &w) { return w.m_livingGeography && w.m_marketTerritories >= 7 && w.shownWorld(); }
unsigned mix(unsigned a, int x, int y) { return wollay::landHash(a ^ Salt, x, y); }
bool valid(int g) { return g > -90000; }
bool natural(int t) { return t == BlockGrass || t == BlockGround || t == BlockSand || t == BlockSnow || t == BlockRock; }
bool humanoid(int race)
{
    return race <= RaceUndeadFemale || (race >= RaceVulpinMale && race <= RacePlumekinFemale) || race == RaceGnoll || race == RacePolarGnoll || race == RaceGnobold ||
           race == RaceNomadMale || race == RaceNomadFemale || race == RaceSkeleton;
}

// ---- Factions ----
struct Folk {
    const wchar_t *place;
    const char *chiefName; short chiefRace; unsigned char chiefClass; float chiefScale;
    const char *name[2]; short race[2]; // the main folk and the second (every third member)
    const char *captiveName; short captiveRace;
    unsigned char members, captiveIn4, radius;
};
const Folk factions[FactionCount] = {
    {L"a goblin camp", "Goblin Chief", RaceGoblinMale, ClassWarrior, 1.3f,
     {"Goblin", "Goblin"}, {RaceGoblinMale, RaceGoblinFemale}, "Captive Farmer", RaceHumanMale, 6, 2, 14},
    {L"an orc war camp", "Ogre Warlord", RaceOgre, 0, 1.12f,
     {"Orc Raider", "Orc Raider"}, {RaceOrcMale, RaceOrcFemale}, "Captive Miner", RaceDwarfMale, 6, 2, 15},
    {L"a gnoll den", "Gnoll Packlord", RaceGnoll, ClassWarrior, 1.3f,
     {"Gnoll", "Gnobold"}, {RaceGnoll, RaceGnobold}, "Captive Drover", RaceHumanFemale, 6, 2, 14},
    {L"a lizardfolk village", "Lizard Shaman", RaceLizardmanMale, ClassMage, 1.25f,
     {"Lizardfolk", "Frogfolk"}, {RaceLizardmanMale, RaceFrogmanMale}, "Captive Herbalist", RaceElfFemale, 6, 2, 14},
    {L"a barrow ruin", "Barrow Lich", RaceLich, 0, 1.f,
     {"Skeleton", "Zombie"}, {RaceSkeleton, RaceZombie}, "Captive Pilgrim", RaceHumanMale, 6, 1, 13},
    {L"a troll lair", "Troll Elder", RaceDarkTroll, 0, 1.1f,
     {"Troll", "Goblin Thrall"}, {RaceTroll, RaceGoblinMale}, "Captive Shepherd", RaceHumanFemale, 4, 2, 12},
    {L"a frost lodge", "Yeti Chieftain", RaceYeti, 0, 1.12f,
     {"Frost Gnoll", "Frost Gnoll"}, {RacePolarGnoll, RacePolarGnoll}, "Captive Trapper", RaceDwarfMale, 6, 2, 15},
    {L"a dune raiders' camp", "Sand Khan", RaceNomadMale, ClassWarrior, 1.25f,
     {"Dune Raider", "Dune Raider"}, {RaceNomadMale, RaceNomadFemale}, "Captive Merchant", RaceHumanMale, 6, 2, 14},
    {L"an insect hive", "Hive Warden", RaceInsectGuard, 0, 1.25f,
     {"Insectoid", "Hive Hornet"}, {RaceInsectoid, RaceHornet}, "Captive Scout", RaceElfMale, 6, 1, 14},
};

// The faction of a camp at a column: by the land's biome, then the climate (blended, so the
// lookup and the generator agree), then a hash.
int factionAt(World &w, int x, int y, unsigned h)
{
    const auto land = wollay::landAt(w.m_generationSeed, x, y, w.m_compactSettlements, w.m_livingGeography);
    const float heat = w.blendedTemperature(x, y), damp = w.blendedHumidity(x, y);
    switch (land.biome) {
    case wollay::Swamp: return h % 5 < 4 ? Lizard : Troll;
    case wollay::Mushroom: return h % 4 < 3 ? Hive : Goblin;
    case wollay::DeadLands: return h % 3 < 2 ? Undead : Orc;
    case wollay::Savanna:
        if (damp < .4f && h % 3 == 0) return Desert;
        return h % 5 < 3 ? Gnoll : h % 5 == 3 ? Goblin : Orc;
    default: break;
    }
    if (heat < .3f) return Frost;
    if (damp < .4f && heat > .5f) return Desert;
    const unsigned r = h % 20;
    return r < 9 ? Goblin : r < 14 ? Orc : r < 17 ? Troll : Gnoll;
}

// ---- Ground ----
// The natural ground under a column of this zone: the top natural block with only air or
// foliage above it. Water, a trunk or anything built answers its own code.
int groundAt(World &w, Zone &z, int x, int y)
{
    if (x < 0 || y < 0 || x / 256 != z.m_position[0] || y / 256 != z.m_position[1]) return NoGround;
    Field *f = w.getField(x, y, &z);
    if (!f) return NoGround;
    for (int i = f->m_size - 1; i >= 0; --i) {
        const Block &b = f->m_blocks[i];
        const int t = b.blockType();
        if (t == BlockAir || t == BlockLeaves) continue;
        if (t == BlockWater || t == BlockWet) return WetGround;
        if (t == BlockTree) return Trunk;
        if (!natural(t) || b.isInterior()) return Built;
        return f->m_baseZ + i;
    }
    return NoGround;
}
bool roadBlockAt(World &w, Zone &z, int x, int y)
{
    if (x < 0 || y < 0 || x / 256 != z.m_position[0] || y / 256 != z.m_position[1]) return false;
    Field *f = w.getField(x, y, &z);
    if (!f) return false;
    for (int i = f->m_size - 1, seen = 0; i >= 0 && seen < 8; --i) {
        const int t = f->m_blocks[i].blockType();
        if (t == BlockAir) continue;
        if (t == BlockRoad) return true;
        ++seen;
    }
    return false;
}

Block mat(const Tone &t, int x, int y, int h, int amp = 6)
{
    const unsigned k = wollay::landHash(0x6d617431u, x * 7 + h * 131, y);
    const int j = amp > 0 ? int(k % unsigned(2 * amp + 1)) - amp : 0;
    auto c = [&](int v) { return (unsigned char)(std::max)(0, (std::min)(255, v + j)); };
    return Block(Tone(c(t[0]), c(t[1]), c(t[2])), BlockBuilding);
}

// ---- The camp being laid ----
struct Camp {
    World &w; Zone &z;
    int cx = 0, cy = 0, faction = 0, band = 1, R = 14, H = 22;
    unsigned key = 0;
    float gate = 0.f;
    std::vector<int> g0;              // the natural ground before anything was laid
    std::vector<unsigned char> used;  // 1 a structure, 2 kept clear (the fire, the gate path)
    int chiefX = 0, chiefY = 0, chiefZ = NoGround;
    int cageX = 0, cageY = 0, cageZ = NoGround, cageDoor = 0;
    int towerX = 0, towerY = 0, towerZ = NoGround;
    int firstObject = 0;
    Camp(World &world, Zone &zone) : w(world), z(zone) {}

    int side() const { return 2 * H + 1; }
    bool local(int x, int y) const { return std::abs(x - cx) <= H && std::abs(y - cy) <= H; }
    int index(int x, int y) const { return (x - cx + H) + (y - cy + H) * side(); }
    int ground(int x, int y) const { return local(x, y) ? g0[index(x, y)] : NoGround; }
    bool open(int x, int y) const { return local(x, y) && !used[index(x, y)] && valid(g0[index(x, y)]); }
    void claim(int x, int y, unsigned char v = 1) { if (local(x, y) && !used[index(x, y)]) used[index(x, y)] = v; }
    void survey()
    {
        g0.assign(side() * side(), NoGround);
        used.assign(side() * side(), 0);
        for (int y = cy - H; y <= cy + H; ++y)
            for (int x = cx - H; x <= cx + H; ++x) g0[index(x, y)] = groundAt(w, z, x, y);
    }
    // Every column of a box free and natural; lo/hi its ground.
    bool fits(int x0, int y0, int x1, int y1, int &lo, int &hi) const
    {
        lo = 1 << 20; hi = -(1 << 20);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                if (!open(x, y)) return false;
                lo = (std::min)(lo, ground(x, y)); hi = (std::max)(hi, ground(x, y));
            }
        return true;
    }
    bool fitsDisc(int x, int y, int r, int &lo, int &hi) const
    {
        lo = 1 << 20; hi = -(1 << 20);
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx) {
                if (dx * dx + dy * dy > r * r + r) continue;
                if (!open(x + dx, y + dy)) return false;
                lo = (std::min)(lo, ground(x + dx, y + dy)); hi = (std::max)(hi, ground(x + dx, y + dy));
            }
        return true;
    }
    void claimBox(int x0, int y0, int x1, int y1) { for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) claim(x, y); }
    void claimDisc(int x, int y, int r, unsigned char v = 1)
    {
        for (int dy = -r; dy <= r; ++dy) for (int dx = -r; dx <= r; ++dx) if (dx * dx + dy * dy <= r * r + r) claim(x + dx, y + dy, v);
    }
    // A block into air or foliage (or, for air, out of foliage only).
    void put(int x, int y, int h, const Block &b)
    {
        if (x < 0 || y < 0 || x / 256 != z.m_position[0] || y / 256 != z.m_position[1] || h < 1) return;
        const int t = w.getBlock(x, y, h, &z).blockType();
        if (b.blockType() == BlockAir) { if (t == BlockLeaves) w.setBlock(x, y, h, b, &z); return; }
        if (t == BlockAir || t == BlockLeaves) w.setBlock(x, y, h, b, &z);
    }
    // Clears foliage, or a block this camp laid, to air (doorways, interiors).
    void cut(int x, int y, int h)
    {
        if (x < 0 || y < 0 || x / 256 != z.m_position[0] || y / 256 != z.m_position[1]) return;
        const int t = w.getBlock(x, y, h, &z).blockType();
        if (t == BlockLeaves || t == BlockBuilding) w.setBlock(x, y, h, Block(), &z);
    }
    // Fills a column from its natural ground up to base with a footing.
    void footing(int x, int y, int base, const Tone &t)
    {
        const int g = ground(x, y);
        if (!valid(g)) return;
        for (int h = g + 1; h <= base; ++h) put(x, y, h, mat(t, x, y, h, 5));
    }
    unsigned hash(int a, int b) const { return mix(key, a, b); }
    int px(float angle, float d) const { return cx + int(std::lround(std::cos(angle) * d)); }
    int py(float angle, float d) const { return cy + int(std::lround(std::sin(angle) * d)); }
    // The quarter direction (0 +x, 1 +y, 2 -x, 3 -y) from a column toward the camp's centre.
    int toward(int x, int y) const
    {
        const int dx = cx - x, dy = cy - y;
        if (std::abs(dx) >= std::abs(dy)) return dx >= 0 ? 0 : 2;
        return dy >= 0 ? 1 : 3;
    }
    // Where something can stand on a column: the lowest solid block from low up with three
    // open blocks above it.
    int stand(int x, int y, int low) const
    {
        for (int h = low - 2; h < low + 16; ++h)
            if (w.getBlock(x, y, h, &z).isSolid() && !w.getBlock(x, y, h + 1, &z).isSolid() &&
                !w.getBlock(x, y, h + 2, &z).isSolid() && !w.getBlock(x, y, h + 3, &z).isSolid()) return h;
        return NoGround;
    }

    // ---- Alpha objects ----
    bool object(int type, Vec size, float x, float y, int rotation, bool mark = true)
    {
        const int ix = int(x), iy = int(y);
        if (!local(ix, iy) || !valid(ground(ix, iy))) return false;
        const int hx = int(std::ceil(size[0] * .5f)), hy = int(std::ceil(size[1] * .5f));
        if (mark) {
            int lo, hi;
            if (!fits(ix - hx, iy - hy, ix + hx, iy + hy, lo, hi) || hi - lo > 1) return false;
        }
        Zone::Object o;
        o.type = type; o.size = size; o.rotation = rotation & 3;
        o.position = Pos(Fixed(x), Fixed(y), Fixed(ground(ix, iy) + 1));
        if (!w.settleObject(o, &z, true)) return false;
        if (int(o.position[2]) > ground(ix, iy) + 6) return false;
        z.m_objects.push_back(o);
        if (mark) claimBox(ix - hx, iy - hy, ix + hx, iy + hy);
        return true;
    }
    bool clutter(int x, int y, unsigned h)
    {
        if (!open(x, y)) return false;
        switch (h % 4) {
        case 0: return object(StaticObjectBarrel, Vec(2.f, 2.f, 2.f), x + .5f, y + .5f, int(h >> 4));
        case 1: return object(StaticObjectCrate, Vec(1.5f, 1.5f, 1.5f), x + .5f, y + .5f, int(h >> 4));
        case 2: return object(StaticObjectSack, Vec(1.5f, 1.5f, 1.4f), x + .5f, y + .5f, int(h >> 4));
        default: return object(StaticObjectOpenCrate, Vec(1.5f, 1.5f, .75f), x + .5f, y + .5f, int(h >> 4));
        }
    }

    // ---- Voxel pieces ----
    // A round hut: a wall ring with a doorway toward the centre and a hollow cone roof.
    bool roundHut(int x, int y, int r, int wallH, const Tone &wall, const Tone &roof, const Tone &floor, bool skull)
    {
        int lo, hi;
        if (!fitsDisc(x, y, r + 1, lo, hi) || hi - lo > 3) return false;
        const int base = hi;
        claimDisc(x, y, r + 1);
        const float ax = float(cx - x), ay = float(cy - y), al = std::sqrt(ax * ax + ay * ay) + .001f;
        for (int dy = -r - 1; dy <= r + 1; ++dy)
            for (int dx = -r - 1; dx <= r + 1; ++dx) {
                const float d = std::sqrt(float(dx * dx + dy * dy));
                if (d > r + .5f) continue;
                const int X = x + dx, Y = y + dy;
                footing(X, Y, base - 1, Tone(104, 92, 76));
                if (d <= r - .5f) put(X, Y, base, mat(floor, X, Y, base, 4)); else footing(X, Y, base, Tone(104, 92, 76));
                const bool ring = d > r - .5f;
                const bool door = ring && (dx * ax + dy * ay) / ((d + .001f) * al) > .82f;
                for (int h = base + 1; h <= base + wallH + r + 2; ++h) {
                    if (h <= base + wallH) {
                        if (ring && !(door && h <= base + 3)) put(X, Y, h, mat(wall, X, Y, h, 7));
                        else cut(X, Y, h);
                    } else cut(X, Y, h);
                }
            }
        // The roof: rings stepping in one block a layer, one block beyond the wall.
        for (int k = 0;; ++k) {
            const float rr = float(r) + 1.2f - float(k);
            const int h = base + wallH + 1 + k;
            if (rr < .7f) { put(x, y, h, mat(roof, x, y, h, 6)); break; }
            for (int dy = -r - 2; dy <= r + 2; ++dy)
                for (int dx = -r - 2; dx <= r + 2; ++dx) {
                    const float d = std::sqrt(float(dx * dx + dy * dy));
                    if (d > rr || d <= rr - 1.25f) continue;
                    put(x + dx, y + dy, h, mat(roof, x + dx, y + dy, h, 8));
                }
        }
        if (skull) {
            // A skull over the doorway, set into the wall head.
            const int sx = x + int(std::lround(ax / al * r)), sy = y + int(std::lround(ay / al * r));
            put(sx, sy, base + wallH, Block(Tone(226, 220, 200), BlockBuilding));
        }
        lastBase = base;
        return true;
    }
    // A hide tent of poles: a hollow cone from the ground, poles crossing above the smoke hole.
    bool tipi(int x, int y, int r, const Tone &hide, const Tone &pole)
    {
        int lo, hi;
        if (!fitsDisc(x, y, r, lo, hi) || hi - lo > 2) return false;
        const int base = hi;
        claimDisc(x, y, r);
        const float ax = float(cx - x), ay = float(cy - y), al = std::sqrt(ax * ax + ay * ay) + .001f;
        const int top = base + 2 * r + 1;
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx) {
                const float d = std::sqrt(float(dx * dx + dy * dy));
                if (d > r + .5f) continue;
                const int X = x + dx, Y = y + dy;
                footing(X, Y, base, Tone(110, 96, 78));
                for (int h = base + 1; h <= top + 1; ++h) {
                    const float shell = float(r) + .5f - float(h - base - 1) * .5f;
                    const bool wallHere = d <= shell && d > shell - 1.15f;
                    const bool door = (dx * ax + dy * ay) / ((d + .001f) * al) > .8f && h <= base + 3 && d > .5f;
                    if (wallHere && !door) put(X, Y, h, mat((h - base) % 4 == 0 ? pole : hide, X, Y, h, 7));
                    else if (d < shell) cut(X, Y, h);
                }
            }
        // Poles through the smoke hole.
        for (int k = 1; k <= 2; ++k) {
            put(x + k, y, top + k - 1, mat(pole, x + k, y, top + k, 4));
            put(x - k, y, top + k - 1, mat(pole, x - k, y, top + k, 4));
            put(x, y + k, top + k - 1, mat(pole, x, y + k, top + k, 4));
        }
        put(x, y, top, mat(pole, x, y, top, 4));
        lastBase = base;
        return true;
    }
    // An oriented box frame: local u along `dir`, v across. Columns (u, v) to world.
    int ux(int x, int dir, int u, int v) const { return x + DX[dir] * u - DY[dir] * v; }
    int uy(int y, int dir, int u, int v) const { return y + DY[dir] * u + DX[dir] * v; }
    // A raised hut on four stilts with plank floor, reed walls, a thatched hip roof and steps.
    bool stiltHut(int x, int y, int half, const Tone &post, const Tone &wall, const Tone &roof)
    {
        const int dir = toward(x, y);
        int lo, hi;
        if (!fits(x - half - 1, y - half - 1, x + half + 1, y + half + 1, lo, hi) || hi - lo > 3) return false;
        // The steps run out from the door, three blocks.
        for (int s = 1; s <= 4; ++s) if (!open(ux(x, dir, half + s, 0), uy(y, dir, half + s, 0))) return false;
        const int base = hi + 3;
        claimBox(x - half - 1, y - half - 1, x + half + 1, y + half + 1);
        for (int v = -half; v <= half; ++v)
            for (int u = -half; u <= half; ++u) {
                const int X = ux(x, dir, u, v), Y = uy(y, dir, u, v);
                const bool corner = std::abs(u) == half && std::abs(v) == half;
                if (corner) footing(X, Y, base + 3, post);
                put(X, Y, base, mat(Tone(128, 98, 64), X, Y, base, 5));
                const bool edge = std::abs(u) == half || std::abs(v) == half;
                for (int h = base + 1; h <= base + 3; ++h) {
                    if (corner) continue;
                    if (edge && !(u == half && v == 0)) put(X, Y, h, mat(wall, X, Y, h, 8));
                    else cut(X, Y, h);
                }
            }
        // The hip roof: each layer a band two blocks wide stepping in, the first resting on the
        // wall heads and overhanging them by one.
        for (int k = 0; k <= half + 1; ++k) {
            const int e = half + 1 - k, h = base + 4 + k;
            for (int v = -e; v <= e; ++v)
                for (int u = -e; u <= e; ++u) {
                    const int ring = (std::max)(std::abs(u), std::abs(v));
                    if (ring != e && ring != e - 1) continue;
                    put(ux(x, dir, u, v), uy(y, dir, u, v), h, mat(roof, ux(x, dir, u, v), uy(y, dir, u, v), h, 8));
                }
        }
        for (int s = 1; s <= 3; ++s) {
            const int X = ux(x, dir, half + s, 0), Y = uy(y, dir, half + s, 0);
            const int h = (std::max)(ground(X, Y) + 1, base + 1 - s);
            footing(X, Y, h, Tone(118, 90, 60));
            claim(X, Y);
        }
        lastBase = base;
        return true;
    }
    // A long hall of logs gabled along its length, its door at the end toward the centre.
    bool longhouse(int x, int y, int halfU, int halfV, const Tone &logs, const Tone &roof, const Tone &cap, bool arch)
    {
        const int dir = toward(x, y);
        int lo = 1 << 20, hi = -(1 << 20);
        for (int v = -halfV - 1; v <= halfV + 1; ++v)
            for (int u = -halfU - 1; u <= halfU + (arch ? 2 : 1); ++u) {
                const int X = ux(x, dir, u, v), Y = uy(y, dir, u, v);
                if (arch && u > halfU + 1 && std::abs(v) != 2) continue;
                if (!open(X, Y)) return false;
                lo = (std::min)(lo, ground(X, Y)); hi = (std::max)(hi, ground(X, Y));
            }
        if (hi - lo > 3) return false;
        const int base = hi, wallH = 4;
        for (int v = -halfV - 1; v <= halfV + 1; ++v)
            for (int u = -halfU - 1; u <= halfU + 1; ++u) claim(ux(x, dir, u, v), uy(y, dir, u, v));
        for (int v = -halfV; v <= halfV; ++v)
            for (int u = -halfU; u <= halfU; ++u) {
                const int X = ux(x, dir, u, v), Y = uy(y, dir, u, v);
                footing(X, Y, base, Tone(96, 86, 72));
                const bool edge = std::abs(u) == halfU || std::abs(v) == halfV;
                const bool door = u == halfU && std::abs(v) <= 1;
                for (int h = base + 1; h <= base + wallH + halfV + 2; ++h) {
                    if (h <= base + wallH && edge && !(door && h <= base + 3))
                        put(X, Y, h, mat((h - base) % 2 ? logs : Tone(logs[0] - 14, logs[1] - 12, logs[2] - 10), X, Y, h, 5));
                    else if (std::abs(v) < halfV + 1 - (h - base - wallH) || h <= base + wallH) cut(X, Y, h);
                }
            }
        // The gable roof: each layer one row in, the ends closed, the ridge capped.
        for (int k = 0; k <= halfV + 1; ++k) {
            const int e = halfV + 1 - k, h = base + wallH + k;
            for (int u = -halfU - 1; u <= halfU + 1; ++u)
                for (int s = -1; s <= 1; s += 2) {
                    const int v = s * e;
                    const int X = ux(x, dir, u, v), Y = uy(y, dir, u, v);
                    put(X, Y, h, mat(k >= halfV - 0 ? cap : roof, X, Y, h, 6));
                    if (e == 0) break;
                }
            if (k > 0)
                for (int s = -1; s <= 1; s += 2)
                    for (int v = -e + 1; v <= e - 1; ++v) {
                        const int u = s * halfU;
                        put(ux(x, dir, u, v), uy(y, dir, u, v), h, mat(logs, ux(x, dir, u, v), uy(y, dir, u, v), h, 5));
                    }
        }
        if (arch) {
            // Tusks over the door: two curved white columns meeting above it.
            const Tone bone(228, 222, 204);
            for (int s = -1; s <= 1; s += 2) {
                const int X = ux(x, dir, halfU + 2, 2 * s), Y = uy(y, dir, halfU + 2, 2 * s);
                const int g = ground(X, Y);
                if (!valid(g)) continue;
                for (int h = g + 1; h <= base + 4; ++h) put(X, Y, h, mat(bone, X, Y, h, 3));
                const int ix = ux(x, dir, halfU + 2, s), iy = uy(y, dir, halfU + 2, s);
                put(ix, iy, base + 4, mat(bone, ix, iy, base + 4, 3));
                put(ix, iy, base + 5, mat(bone, ix, iy, base + 5, 3));
                claim(X, Y);
            }
            put(ux(x, dir, halfU + 2, 0), uy(y, dir, halfU + 2, 0), base + 5, mat(bone, x, y, base + 5, 3));
        }
        lastBase = base;
        lastDir = dir;
        return true;
    }
    // A small stone crypt: rubble walls, a flat broken roof, a doorway toward the centre.
    bool crypt(int x, int y, int half, const Tone &stone)
    {
        const int dir = toward(x, y);
        int lo, hi;
        if (!fits(x - half - 1, y - half - 1, x + half + 1, y + half + 1, lo, hi) || hi - lo > 3) return false;
        const int base = hi;
        claimBox(x - half - 1, y - half - 1, x + half + 1, y + half + 1);
        for (int v = -half; v <= half; ++v)
            for (int u = -half; u <= half; ++u) {
                const int X = ux(x, dir, u, v), Y = uy(y, dir, u, v);
                footing(X, Y, base, stone);
                const bool edge = std::abs(u) == half || std::abs(v) == half;
                const bool door = u == half && v == 0;
                const unsigned k = hash(X, Y);
                const int roofGap = (k % 5 == 0 && !edge) ? 1 : 0; // fallen slabs
                for (int h = base + 1; h <= base + 5; ++h) {
                    if (h <= base + 4 && edge && !(door && h <= base + 3))
                        put(X, Y, h, mat((k >> (h & 7)) % 4 == 0 ? Tone(84, 98, 70) : stone, X, Y, h, 8));
                    else if (h == base + 5 && !roofGap) put(X, Y, h, mat(stone, X, Y, h, 6));
                    else cut(X, Y, h);
                }
            }
        lastBase = base;
        lastDir = dir;
        return true;
    }
    // A dome of resin with a hollow and a tunnel mouth toward the centre.
    bool mound(int x, int y, int r, int tall, const Tone &resin, const Tone &streak)
    {
        int lo, hi;
        if (!fitsDisc(x, y, r, lo, hi) || hi - lo > 2) return false;
        const int base = hi;
        claimDisc(x, y, r);
        const float ax = float(cx - x), ay = float(cy - y), al = std::sqrt(ax * ax + ay * ay) + .001f;
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx) {
                const float d2 = float(dx * dx + dy * dy), d = std::sqrt(d2);
                if (d > r + .5f) continue;
                const int X = x + dx, Y = y + dy;
                footing(X, Y, base, resin);
                const float outer = float(tall) * (1.f - d2 / float((r + .5f) * (r + .5f)));
                const float inner = float(tall - 2) * (1.f - d2 / float((r - .5f) * (r - .5f)));
                const bool mouth = (dx * ax + dy * ay) / ((d + .001f) * al) > .75f && d > r - 2.f;
                for (int h = base + 1; h <= base + tall + 1; ++h) {
                    const float above = float(h - base);
                    if (above <= outer && !(above <= inner) && !(mouth && h <= base + 3))
                        put(X, Y, h, mat((hash(X * 3 + h, Y) % 5) == 0 ? streak : resin, X, Y, h, 8));
                    else cut(X, Y, h);
                }
            }
        lastBase = base;
        return true;
    }
    // A thin resin spire.
    bool spire(int x, int y, int tall, const Tone &resin)
    {
        int lo, hi;
        if (!fits(x - 1, y - 1, x + 1, y + 1, lo, hi) || hi - lo > 2) return false;
        claimBox(x - 1, y - 1, x + 1, y + 1);
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                const int X = x + dx, Y = y + dy, g = ground(X, Y);
                const int h1 = dx == 0 && dy == 0 ? lo + tall : (dx == 0 || dy == 0) ? lo + tall / 2 : lo + 1;
                for (int h = g + 1; h <= h1; ++h) put(X, Y, h, mat(resin, X, Y, h, 9));
            }
        return true;
    }
    // A rough boulder half sunk into the ground.
    bool boulder(int x, int y, int r, const Tone &rock)
    {
        int lo, hi;
        if (!fitsDisc(x, y, r, lo, hi)) return false;
        claimDisc(x, y, r);
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx) {
                const float d2 = float(dx * dx + dy * dy);
                if (d2 > (r + .4f) * (r + .4f)) continue;
                const int X = x + dx, Y = y + dy, g = ground(X, Y);
                const float tall = std::sqrt((r + .5f) * (r + .5f) - d2) * 1.15f + float(hash(X, Y) % 2);
                for (int h = g + 1; h <= lo + int(tall); ++h) put(X, Y, h, mat(rock, X, Y, h, 10));
            }
        return true;
    }
    // Four poles under a striped cloth, its valance hanging on alternate columns.
    bool canopy(int x, int y, int half, const Tone &a, const Tone &b, const Tone &pole)
    {
        int lo, hi;
        if (!fits(x - half, y - half, x + half, y + half, lo, hi) || hi - lo > 2) return false;
        claimBox(x - half, y - half, x + half, y + half);
        const int roofZ = hi + 5;
        for (int s = 0; s < 4; ++s) {
            const int X = x + (s & 1 ? half : -half), Y = y + (s & 2 ? half : -half);
            for (int h = ground(X, Y) + 1; h < roofZ; ++h) put(X, Y, h, mat(pole, X, Y, h, 4));
        }
        for (int dy = -half; dy <= half; ++dy)
            for (int dx = -half; dx <= half; ++dx) {
                const int X = x + dx, Y = y + dy;
                const Tone &t = ((dx + half) / 2) % 2 ? b : a;
                put(X, Y, roofZ, mat(t, X, Y, roofZ, 4));
                const bool edge = std::abs(dx) == half || std::abs(dy) == half;
                if (edge && (dx + dy) % 2 == 0 && !(std::abs(dx) == half && std::abs(dy) == half))
                    put(X, Y, roofZ - 1, mat(t, X, Y, roofZ - 1, 4));
                for (int h = ground(X, Y) + 1; h < roofZ - 1; ++h) if (!(std::abs(dx) == half && std::abs(dy) == half)) cut(X, Y, h);
            }
        lastBase = hi;
        return true;
    }
    // A cage of lashed poles round a 3x3 floor; the door face toward the centre is three
    // columns of cross-barred slats under a lintel.
    bool cage(int x, int y, const Tone &post, const Tone &slat, const Tone &door)
    {
        int lo, hi;
        if (!fits(x - 2, y - 2, x + 2, y + 2, lo, hi) || hi - lo > 2) return false;
        const int dir = toward(x, y);
        claimBox(x - 2, y - 2, x + 2, y + 2);
        const int base = hi;
        for (int v = -2; v <= 2; ++v)
            for (int u = -2; u <= 2; ++u) {
                const int X = ux(x, dir, u, v), Y = uy(y, dir, u, v);
                footing(X, Y, base, Tone(92, 80, 66));
                const bool edge = std::abs(u) == 2 || std::abs(v) == 2;
                const bool corner = std::abs(u) == 2 && std::abs(v) == 2;
                const bool doorFace = u == 2 && !corner;
                for (int h = base + 1; h <= base + 5; ++h) {
                    if (h == base + 5) { put(X, Y, h, mat(edge ? post : slat, X, Y, h, 4)); continue; }
                    if (!edge) { cut(X, Y, h); continue; }
                    if (corner || h == base + 4) put(X, Y, h, mat(post, X, Y, h, 4));
                    else if (doorFace) put(X, Y, h, mat(door, X, Y, h, 3));
                    else if (h > base + 1 && ((u + v) & 1)) cut(X, Y, h); // gaps between the slats
                    else put(X, Y, h, mat(slat, X, Y, h, 5));
                }
            }
        cageX = x; cageY = y; cageZ = base; cageDoor = dir;
        return true;
    }
    // A watch tower: four posts, a planked platform with a rail and a little roof.
    bool tower(int x, int y, const Tone &post, const Tone &plank, const Tone &roof)
    {
        int lo, hi;
        if (!fits(x - 1, y - 1, x + 1, y + 1, lo, hi) || hi - lo > 3) return false;
        claimBox(x - 1, y - 1, x + 1, y + 1);
        const int deck = hi + 6, front = toward(x, y);
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                const int X = x + dx, Y = y + dy;
                const bool corner = dx != 0 && dy != 0;
                if (corner) for (int h = ground(X, Y) + 1; h < deck; ++h) put(X, Y, h, mat(post, X, Y, h, 4));
                else for (int h = ground(X, Y) + 1; h < deck; ++h) cut(X, Y, h);
                put(X, Y, deck, mat(plank, X, Y, deck, 5));
                // The two rear posts carry the roof. Keep the firing side open:
                // an arrow from a goblin's chest must clear the deck on a downhill shot.
                const bool back = dx * DX[front] + dy * DY[front] < 0;
                for (int h = deck + 1; h <= deck + 3; ++h) {
                    if (back && (corner || h == deck + 1)) put(X, Y, h, mat(post, X, Y, h, 4));
                    else cut(X, Y, h);
                }
                put(X, Y, deck + 4, mat(roof, X, Y, deck + 4, 6));
            }
        towerX = x + DX[front]; towerY = y + DY[front]; towerZ = deck;
        return true;
    }
    bool totem(int x, int y, int tall, const Tone &wood, const Tone &paint, const Tone &skull)
    {
        if (!open(x, y)) return false;
        const int g = ground(x, y);
        claim(x, y);
        for (int h = g + 1; h <= g + tall; ++h) put(x, y, h, mat((h - g) % 3 == 0 ? paint : wood, x, y, h, 5));
        const int dir = toward(x, y), sx = -DY[dir], sy = DX[dir];
        put(x + sx, y + sy, g + tall - 2, mat(wood, x, y, g + tall - 2, 4));
        put(x - sx, y - sy, g + tall - 2, mat(wood, x, y, g + tall - 2, 4));
        put(x, y, g + tall + 1, Block(skull, BlockBuilding));
        put(x + sx, y + sy, g + tall + 1, mat(Tone(skull[0] - 30, skull[1] - 30, skull[2] - 34), x, y, g + tall + 1, 3));
        put(x - sx, y - sy, g + tall + 1, mat(Tone(skull[0] - 30, skull[1] - 30, skull[2] - 34), x, y, g + tall + 1, 3));
        return true;
    }
    // Two posts and a crossbar with hides (or fish, or cloth) hanging from it.
    bool rack(int x, int y, const Tone &wood, const Tone &hang)
    {
        const int dir = (toward(x, y) + 1) & 3;
        for (int s = -1; s <= 1; ++s) if (!open(x + DX[dir] * s, y + DY[dir] * s)) return false;
        int top = -(1 << 20);
        for (int s = -1; s <= 1; s += 2) top = (std::max)(top, ground(x + DX[dir] * s, y + DY[dir] * s) + 3);
        for (int s = -1; s <= 1; ++s) {
            const int X = x + DX[dir] * s, Y = y + DY[dir] * s;
            claim(X, Y);
            if (s) for (int h = ground(X, Y) + 1; h <= top; ++h) put(X, Y, h, mat(wood, X, Y, h, 4));
            else put(X, Y, top, mat(wood, X, Y, top, 4));
            if (s == 0 && top - 1 > ground(X, Y)) put(X, Y, top - 1, mat(hang, X, Y, top - 1, 8));
        }
        return true;
    }
    bool bones(int x, int y, const Tone &bone)
    {
        if (!open(x, y) || !open(x + 1, y)) return false;
        const int g = ground(x, y), g1 = ground(x + 1, y);
        if (std::abs(g - g1) > 0) return false;
        claim(x, y); claim(x + 1, y);
        put(x, y, g + 1, mat(bone, x, y, g + 1, 8));
        put(x + 1, y, g1 + 1, mat(bone, x + 1, y, g1 + 1, 8));
        if (hash(x, y) % 2) put(x, y, g + 2, mat(bone, x, y, g + 2, 8));
        return true;
    }
    bool banner(int x, int y, const Tone &pole, const Tone &cloth)
    {
        if (!open(x, y)) return false;
        const int g = ground(x, y), dir = (toward(x, y) + 1) & 3;
        claim(x, y);
        for (int h = g + 1; h <= g + 8; ++h) put(x, y, h, mat(pole, x, y, h, 4));
        for (int h = g + 5; h <= g + 7; ++h) put(x + DX[dir], y + DY[dir], h, mat(cloth, x, y, h, 6));
        put(x + 2 * DX[dir], y + 2 * DY[dir], g + 7, mat(cloth, x, y, g + 7, 6));
        return true;
    }
    // A log to sit on, lying on the ground across the radius.
    bool seat(int x, int y, const Tone &bark)
    {
        const int dir = (toward(x, y) + 1) & 3;
        for (int s = -1; s <= 1; ++s) if (!open(x + DX[dir] * s, y + DY[dir] * s)) return false;
        const int g = ground(x, y);
        for (int s = -1; s <= 1; ++s) if (ground(x + DX[dir] * s, y + DY[dir] * s) != g) return false;
        for (int s = -1; s <= 1; ++s) {
            const int X = x + DX[dir] * s, Y = y + DY[dir] * s;
            claim(X, Y);
            put(X, Y, g + 1, mat(bark, X, Y, g + 1, 5));
        }
        return true;
    }
    // A cauldron of dark iron on its fire stones.
    bool cookpot(int x, int y)
    {
        int lo, hi;
        if (!fits(x - 1, y - 1, x + 1, y + 1, lo, hi) || hi != lo) return false;
        claimBox(x - 1, y - 1, x + 1, y + 1);
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                const int X = x + dx, Y = y + dy;
                if (dx == 0 && dy == 0) { put(X, Y, lo + 1, mat(Tone(40, 38, 40), X, Y, lo + 1, 3)); put(X, Y, lo + 2, Block(Tone(110, 82, 50), BlockBuilding)); continue; }
                put(X, Y, lo + 1, mat(Tone(48, 46, 50), X, Y, lo + 1, 4));
                put(X, Y, lo + 2, mat(Tone(56, 54, 58), X, Y, lo + 2, 4));
            }
        return true;
    }
    // The outer ring, column by column on its own ground, open at the gate.
    template <class F> void ring(float radius, float gateHalf, F &&column)
    {
        const int r = int(std::ceil(radius)) + 1;
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx) {
                const float d = std::sqrt(float(dx * dx + dy * dy));
                if (d <= radius - .5f || d > radius + .5f) continue;
                float off = std::atan2(float(dy), float(dx)) - gate;
                while (off > Pi) off -= 2.f * Pi;
                while (off < -Pi) off += 2.f * Pi;
                const int X = cx + dx, Y = cy + dy;
                if (std::abs(off) * radius < gateHalf || !open(X, Y)) continue;
                claim(X, Y);
                column(X, Y, ground(X, Y), off);
            }
    }
    int lastBase = NoGround, lastDir = 0;
};

// ---- Choosing the ground ----
bool siteAt(World &w, Zone &z, Camp &c)
{
    c.survey();
    const int R = c.R;
    // Lizardfolk raise their stilt huts on a dry hummock in the fen; open water may lie just
    // beyond their reed fence. Every other folk keeps well clear of water.
    const bool fen = c.faction == Lizard;
    const int dry = fen ? R + 2 : R + 8;
    int lo = 1 << 20, hi = -(1 << 20), lo6 = 1 << 20, hi6 = -(1 << 20);
    for (int dy = -c.H; dy <= c.H; ++dy)
        for (int dx = -c.H; dx <= c.H; ++dx) {
            const int d2 = dx * dx + dy * dy;
            const int g = c.ground(c.cx + dx, c.cy + dy);
            if (d2 <= dry * dry && g == WetGround) return false;
            if (fen && g == WetGround) continue;
            if (d2 > (R + 3) * (R + 3)) continue;
            if (g == Built || g == NoGround) return false;
            if (g == Trunk) { if (d2 <= 49) return false; continue; }
            lo = (std::min)(lo, g); hi = (std::max)(hi, g);
            if (d2 <= 36) { lo6 = (std::min)(lo6, g); hi6 = (std::max)(hi6, g); }
        }
    if (lo < 4 || hi - lo > 5 || hi6 - lo6 > 2) return false;
    // Water a little farther out, and roads with their verges.
    for (int dy = -(R + 26); dy <= R + 26; dy += 3)
        for (int dx = -(R + 26); dx <= R + 26; dx += 3) {
            const int d2 = dx * dx + dy * dy;
            if (d2 > (R + 26) * (R + 26)) continue;
            if (roadBlockAt(w, z, c.cx + dx, c.cy + dy)) return false;
            if (!fen && d2 > (R + 8) * (R + 8) && d2 <= (R + 18) * (R + 18) && groundAt(w, z, c.cx + dx, c.cy + dy) == WetGround) return false;
        }
    if (wollay::crownCivicGround(c.cx, c.cy)) return false;
    // Nothing else of the zone's: its people, the creatures of other systems (any with a tag)
    // and its objects keep their ground. Alpha's own wild animals may wander through.
    for (const Spawn *s : z.m_spawns) {
        if (s->questZone[2] == 0 && s->hostilityType != HostilityFriendlyNpc) continue;
        const float dx = float(s->position[0]) - float(c.cx), dy = float(s->position[1]) - float(c.cy);
        if (dx * dx + dy * dy < float((R + 12) * (R + 12))) return false;
    }
    for (const auto &o : z.m_objects) {
        const float dx = float(o.position[0]) - float(c.cx), dy = float(o.position[1]) - float(c.cy);
        if (dx * dx + dy * dy < float((R + 6) * (R + 6))) return false;
    }
    return true;
}

// ---- The people ----
// Host behaviour of a camp's people. Members take up a fight together (anyone fighting a
// traveler draws in every other member within 50 blocks), sitters sit by the fire until a
// traveler comes close, the lookout keeps its tower, and a captive waits in its cage.
class CampWay final : public Behavior {
public:
    explicit CampWay(int role) : fight(role == Lookout ? 26.f : 20.f), role(role) {}
    Behavior *clone() override { return new CampWay(role); }
    bool Update(Creature *c, World *w, int ms, ServerUpdates *out) override
    {
        auto &e = c->m_entityData;
        if (!started) { started = true; yaw = e.rotation[2]; }
        if (role == Captive) return captive(*c, *w, ms, *out);
        if (role == Lookout) {
            if (w->m_client) return true;
            const Vec drift(e.position - e.origin);
            // Knockback, destroyed flooring and gravity still work. A dislodged
            // defender fights on foot instead of trying to path up a tree.
            if (drift[2] < -.5f || drift[0]*drift[0] + drift[1]*drift[1] > 4.f)
                return fight.Update(c, w, ms, out);
            return defend(*c, *w, ms, *out);
        }
        tick -= ms;
        bool hot = false;
        if (tick <= 0) { tick = 450; hot = watch(*c, *w, *out); }
        else for (const auto &a : c->m_aggro) if (a.second > 0.f) { hot = true; break; }
        if (role == Sitter && !hot) {
            c->clearPath(); e.acceleration = {0, 0, 0};
            e.currentAbility = AbilitySit; e.rotation[2] = yaw;
            return true;
        }
        if (e.currentAbility == AbilitySit) e.currentAbility = AbilityNone;
        if (fight.Update(c, w, ms, out)) return true;
        if (look.Update(c, w, ms, out)) return true;
        return walk.Update(c, w, ms, out);
    }
    bool lookout() const { return role == Lookout; }
private:
    // The regular Ranger AI strafes and rolls. Keep the bow, attack clock and
    // host projectile code, but choose a clear downhill shot from a fixed post.
    bool defend(Creature &c, World &w, int ms, ServerUpdates &out)
    {
        auto &e = c.m_entityData;
        c.clearPath();
        e.acceleration = {0, 0, 0};
        e.binaryToggles.fastMovement = false;
        reload -= ms;
        tick -= ms;
        if (e.stunTime > 0 || e.rollTime > 0 || tick > 0) return true;
        if (e.currentAbility != AbilityNone) {
            if (e.timeSinceAbility < c.attackDuration()) return true;
            e.currentAbility = AbilityNone;
        }
        tick = 240;
        Creature *target = nullptr;
        float best = -1.f;
        constexpr float reach = 34.f;
        for (auto a = c.m_aggro.begin(); a != c.m_aggro.end();) {
            const Creature *p = w.creatureByID(a->first);
            if (!p || p->m_entityData.hp <= 0 ||
                Vec(p->m_entityData.position - e.position).squaredLength() > reach * reach)
                a = c.m_aggro.erase(a);
            else ++a;
        }
        for (const auto &entry : w.m_creatures) {
            Creature *p = entry.second;
            if (!p || p->m_entityData.hp <= 0 || p->m_combatAboveTravelers) continue;
            const auto &other = p->m_entityData;
            const bool traveler = other.hostilityType == HostilityPlayer;
            if (!traveler && other.hostilityType != HostilityPet) continue;
            const float d2 = Vec(other.position - e.position).squaredLength();
            if (d2 < .01f || d2 > reach * reach || smoke_cover::hidden(*p)) continue;
            const auto a = c.m_aggro.find(p->m_id);
            const float threat = a == c.m_aggro.end() ? 0.f : a->second;
            if (!traveler && threat <= 0.f) continue;
            float notice = reach * combat_moves::detection(c, *p);
            if (p->m_stealth > 0.f) notice *= (std::max)(.1f, 1.f - p->m_stealth);
            if (d2 > notice * notice) continue;
            const float score = threat + 1.f - d2 / (reach * reach);
            if (score > best && w.inRange(e.position, other.position, true, reach)) {
                target = p;
                best = score;
            }
        }
        if (actor(e.questZone[2])) alert(c, w, out, target);
        e.binaryToggles.faceAim = target != nullptr;
        if (!target) {
            c.m_opponentId = 0;
            c.m_aggro.clear();
            return true;
        }
        if (!c.m_opponentId) reload = 420 + int(static_cast<unsigned>(c.m_id) % 3u) * 240;
        c.m_opponentId = target->m_id;
        float &weight = c.m_aggro[target->m_id];
        if (weight <= 0.f) {
            weight = .5f;
            AggroPacket packet;
            packet.creatureId = c.m_id; packet.targetId = target->m_id; packet.aggro = weight;
            out.aggro.push_back(packet);
        }
        Vec aim(target->m_entityData.position - e.position);
        // Arrow speed 100, gravity 7.5. Commit to the line as the bow comes up.
        aim[2] += .000375f * aim.squaredLength();
        e.attackRotation = aim;
        if (reload <= 0 && (e.flags & (1 << CreatureFlagOnGround))) {
            e.charge = 0.f;
            e.currentAbility = AbilityShoot;
            e.timeSinceAbility = 0;
            reload = 1460 + int(static_cast<unsigned>(c.m_id) % 5u) * 90;
        }
        return true;
    }
    // Spreads a fight through the camp and notices a traveler walking in. Returns whether
    // this one is fighting.
    bool watch(Creature &c, World &w, ServerUpdates &out)
    {
        auto &e = c.m_entityData;
        Creature *foe = nullptr;
        float best = 0.f;
        for (const auto &a : c.m_aggro) {
            if (a.second <= best) continue;
            Creature *p = w.creatureByID(a.first);
            if (p && p->m_entityData.hp > 0 &&
                (p->m_entityData.hostilityType == HostilityPlayer || p->m_entityData.hostilityType == HostilityPet)) {
                best = a.second; foe = p;
            }
        }
        if (!foe) {
            const float reach = role == Sitter ? 7.f : 10.f;
            for (const auto &entry : w.m_creatures) {
                Creature *p = entry.second;
                if (!p || p->m_entityData.hostilityType != HostilityPlayer || p->m_entityData.hp <= 0) continue;
                const Vec d(p->m_entityData.position - e.position);
                if (std::abs(d[2]) > 8.f || d[0] * d[0] + d[1] * d[1] > reach * reach) continue;
                foe = p;
                c.m_aggro[p->m_id] = (std::max)(c.m_aggro[p->m_id], .5f);
                break;
            }
        }
        return alert(c, w, out, foe);
    }
    bool alert(Creature &c, World &w, ServerUpdates &out, Creature *foe)
    {
        auto &e = c.m_entityData;
        const int t = e.questZone[2];
        if (!foe) {
            calm += role == Lookout ? 240 : 450;
            if (calm > 20000 && stateOf(t) == Alert) e.questZone[2] = restate(t, Calm);
            return false;
        }
        calm = 0;
        if (stateOf(t) != Alert) e.questZone[2] = restate(t, Alert);
        for (const auto &entry : w.m_creatures) {
            Creature *o = entry.second;
            if (!o || o == &c || o->m_entityData.hp <= 0) continue;
            const int ot = o->m_entityData.questZone[2];
            if (!actor(ot) || roleOf(ot) == Captive) continue;
            if (o->m_entityData.spawnSlot[0] != e.spawnSlot[0] || o->m_entityData.spawnSlot[1] != e.spawnSlot[1]) continue;
            if (Vec(o->m_entityData.position - e.position).squaredLength() > 50.f * 50.f) continue;
            float &aggro = o->m_aggro[foe->m_id];
            if (aggro >= .5f) continue;
            aggro = .5f;
            AggroPacket alert;
            alert.creatureId = o->m_id; alert.targetId = foe->m_id; alert.aggro = aggro;
            out.aggro.push_back(alert);
        }
        return true;
    }
    static bool chiefDown(World &w, Zone &home)
    {
        for (const Spawn *s : home.m_spawns) {
            const int t = s->questZone[2];
            if (!actor(t) || roleOf(t) != Chief) continue;
            const Creature *chief = w.creatureByID(s->creatureId);
            if (chief && chief->m_entityData.hp > 0) return false;
            return s->respawnTimeRemaining > 0 && s->deathDay >= w.m_day;
        }
        return false;
    }
    bool captive(Creature &c, World &w, int ms, ServerUpdates &out)
    {
        auto &e = c.m_entityData;
        const int t = e.questZone[2];
        const int door = auxOf(t) & 3;
        if (stateOf(t) == Thanked) {
            // Out through the door, then away from the camp until out of sight.
            walked += ms;
            Vec dir = walked < 2600 ? Vec(float(DX[door]), float(DY[door]), 0.f) : Vec(e.position - e.origin);
            dir[2] = 0;
            if (dir.squaredLength() < .01f) dir = Vec(float(DX[door]), float(DY[door]), 0.f);
            dir.normalize();
            e.acceleration = dir * 40.f;
            e.rotation[2] = float(std::atan2(double(-dir[0]), double(dir[1])) * 57.2957795);
            return true;
        }
        c.clearPath(); e.acceleration = {0, 0, 0};
        tick -= ms;
        if (tick > 0) return true;
        tick = 700;
        Zone *home = w.zone(e.spawnSlot[0], e.spawnSlot[1]);
        if (!home) return true;
        const int x = int(e.origin[0]), y = int(e.origin[1]), floor = int(e.origin[2]) - 1;
        const int doorX = x + 2 * DX[door], doorY = y + 2 * DY[door];
        auto opened = [&] { return w.getBlock(doorX, doorY, floor + 2, home).blockType() == BlockAir; };
        if (stateOf(t) == Calm) {
            if (!opened() && chiefDown(w, *home)) {
                // The chief carried the key: the door face of the cage falls open.
                for (int k = -1; k <= 1; ++k)
                    for (int h = floor + 1; h <= floor + 3; ++h) {
                        const int X = doorX - DY[door] * k, Y = doorY + DX[door] * k;
                        if (w.getBlock(X, Y, h, home).blockType() != BlockBuilding) continue;
                        Zone::CubeChange change;
                        change.position = {X, Y, h}; change.block = Block(); change.day = -1;
                        w.setBlock(X, Y, h, change.block, home);
                        home->recordBlock(change);
                        out.blocks.push_back(change);
                    }
                home->m_modified = true;
                ServerUpdates::SoundPacket sound;
                sound.position = Vec(float(doorX), float(doorY), float(floor + 2));
                sound.sound = SoundGate;
                out.sounds.push_back(sound);
                ServerUpdates::ParticlePacket dust;
                dust.type = ParticleGlow; dust.count = 10; dust.size = .35f; dust.spread = 1.2f;
                dust.position = Pos(Fixed(doorX) + .5f, Fixed(doorY) + .5f, Fixed(floor + 2));
                dust.color = {.62f, .55f, .45f, .7f}; dust.acceleration = {0, 0, .6f};
                out.particles.push_back(dust);
            }
            if (opened()) e.questZone[2] = restate(t, Freed);
            return true;
        }
        // Freed: thanks the first traveler who comes to the door.
        Creature *rescuer = nullptr;
        for (const auto &entry : w.m_creatures) {
            Creature *p = entry.second;
            if (!p || p->m_entityData.hostilityType != HostilityPlayer || p->m_entityData.hp <= 0) continue;
            if (Vec(p->m_entityData.position - e.position).squaredLength() < 5.f * 5.f) { rescuer = p; break; }
        }
        if (!rescuer) return true;
        std::set<Zone *> changed;
        const int level = (std::max)(1, int(e.level));
        const int coins = 30 * level + int(mix(unsigned(c.m_id), level, 5) % 40);
        Item purse;
        purse.category = ItemCategoryCoin; purse.id = CoinCoin;
        if (coins >= 100) { purse.material = ItemMaterialSilver; purse.level = short(coins / 100);
            w.dropReservedItem(purse, e.position, 0.f, 1.f, &changed, rescuer); }
        purse.material = ItemMaterialCopper; purse.level = short((std::max)(1, coins % 100));
        w.dropReservedItem(purse, e.position, 0.f, 1.f, &changed, rescuer);
        const Item gift = rand() % 2 ? w.randomWeapon(level, ItemRarityGreen, rescuer->m_entityData.classType)
                                     : w.randomArmor(level, ItemRarityGreen, rescuer->m_entityData.classType);
        w.dropReservedItem(gift, e.position, 0.f, 1.f, &changed, rescuer);
        for (Zone *changedZone : changed) changedZone->m_modified = true;
        // Gone for good: the spawn rests for as long as the world lasts.
        const int slot = e.spawnSlot[2];
        if (slot >= 0 && slot < int(home->m_spawns.size())) {
            home->m_spawns[slot]->respawnTimeRemaining = LongRest;
            home->m_spawns[slot]->deathDay = w.m_day + 100000;
            home->m_modified = true;
        }
        e.questZone[2] = restate(t, Thanked);
        c.m_despawnDistance = 6.f;
        walked = 0;
        return true;
    }
    CombatBehavior fight;
    LookAtPlayerBehavior look;
    RandomWalkBehavior walk;
    int role, tick = 0, calm = 0, walked = 0, reload = 0;
    float yaw = 0.f;
    bool started = false;
};

Spawn *person(Camp &c, int x, int y, int low, int race, int role, int level, const char *name, int aux = 0)
{
    const int h = c.stand(x, y, low);
    if (!valid(h)) return nullptr;
    auto *s = new Spawn;
    s->hostilityType = role == Captive ? HostilityFriendlyNpc : HostilityEnemy;
    s->race = race;
    s->level = (std::max)(1, level);
    s->classType = 0;
    if (role == Chief) s->classType = factions[c.faction].chiefClass;
    else if (role != Captive && humanoid(race)) {
        static const unsigned char classes[] = {ClassWarrior, ClassRanger, ClassWarrior, ClassRogue, ClassMage, ClassWarrior};
        s->classType = role == Lookout ? ClassRanger : classes[c.hash(x, y) % 6];
    }
    s->position = {Fixed(x) + .5f, Fixed(y) + .5f, Fixed(h + 1)};
    s->rotation = float(std::atan2(double(-(c.cx - x)), double(c.cy - y)) * 57.2957795);
    s->spawnRadius = role == Captive ? 64.f : 72.f;
    s->questZone = {0, 0, tag(c.faction, role, Calm, aux)};
    s->setName(name);
    s->m_behavior = new CampWay(role);
    c.z.m_spawns.push_back(s);
    return s;
}

// ---- The layouts ----
void lay(Camp &c)
{
    const Folk &F = factions[c.faction];
    const float G = c.gate;
    const int R = c.R;
    // Keep the fire and the way in from the gate clear.
    c.claimDisc(c.cx, c.cy, 3, 2);
    for (int d = 3; d <= R + 3; ++d)
        for (int s = -1; s <= 1; ++s)
            c.claim(c.px(G, float(d)) - int(std::lround(std::sin(G) * s)), c.py(G, float(d)) + int(std::lround(std::cos(G) * s)), 2);
    const Tone wood(98, 70, 46), bark(78, 56, 38), thatch(170, 146, 86), hide(146, 110, 76), bone(226, 218, 198);
    const Tone mud(128, 104, 74), stone(116, 112, 106), dark(66, 62, 66);
    const int fire = c.faction == Undead || c.faction == Hive ? 0 : 1;
    if (fire) c.object(StaticObjectCampfire, Vec(2.4f, 2.4f, .5f), float(c.cx) + .5f, float(c.cy) + .5f, int(c.key & 3), false);
    struct Slot { float a, d; };
    // Dwellings: the chief's across from the gate, then the sides, then the back corners.
    const float chiefD = c.faction == Orc || c.faction == Frost ? 10.f : 8.f; // a long hall sits farther back
    const Slot homes[] = {{G + Pi, chiefD}, {G + Pi * .5f, 8.5f}, {G - Pi * .5f, 8.5f}, {G + Pi * .78f, 9.f}, {G - Pi * .78f, 9.f}};
    int built = 0;
    std::vector<std::pair<int, int>> doors;
    for (int i = 0; i < 5; ++i) {
        const bool chief = i == 0;
        bool ok = false;
        int x = 0, y = 0;
        for (int tryNo = 0; tryNo < 3 && !ok; ++tryNo) {
            const float a = homes[i].a + (tryNo == 0 ? 0.f : tryNo == 1 ? .32f : -.32f);
            x = c.px(a, homes[i].d); y = c.py(a, homes[i].d);
            switch (c.faction) {
            case Goblin: ok = c.roundHut(x, y, chief ? 4 : 3, 4, mud, chief ? hide : thatch, Tone(118, 96, 70), chief); break;
            case Orc:
                ok = chief ? c.longhouse(x, y, 4, 3, Tone(86, 60, 40), Tone(120, 88, 62), Tone(140, 40, 34), false)
                           : c.object(StaticObjectTent, Vec(4.f, 4.f, 3.f), x + .5f, y + .5f, c.toward(x, y));
                if (ok && !chief) c.lastBase = c.ground(x, y);
                break;
            case Gnoll: ok = c.tipi(x, y, chief ? 4 : 3, chief ? Tone(120, 86, 58) : hide, bark); break;
            case Lizard: ok = c.stiltHut(x, y, chief ? 3 : 2, bark, Tone(126, 138, 78), Tone(150, 140, 80)); break;
            case Undead: ok = chief ? c.crypt(x, y, 3, stone) : true; break;
            case Troll: ok = chief ? c.tipi(x, y, 4, Tone(92, 72, 52), wood) : true; break;
            case Frost:
                ok = chief ? c.longhouse(x, y, 5, 3, Tone(92, 68, 46), Tone(150, 128, 104), Tone(238, 242, 246), true)
                           : c.tipi(x, y, 3, Tone(196, 186, 170), bark);
                break;
            case Desert:
                ok = chief ? c.canopy(x, y, 3, Tone(178, 58, 44), Tone(214, 190, 136), wood)
                           : c.object(StaticObjectTent, Vec(4.f, 4.f, 3.f), x + .5f, y + .5f, c.toward(x, y));
                if (ok && !chief) c.lastBase = c.ground(x, y);
                break;
            case Hive: ok = c.mound(x, y, chief ? 4 : 3, chief ? 9 : 7, Tone(190, 136, 54), Tone(92, 118, 60)); break;
            }
        }
        if (!ok) continue;
        if (c.faction == Undead && !chief) {
            // Graves instead of dwellings: three headstones in a row.
            for (int k = -1; k <= 1; ++k) {
                const int gx = x + int(std::lround(-std::sin(homes[i].a) * 2 * k)), gy = y + int(std::lround(std::cos(homes[i].a) * 2 * k));
                if (!c.open(gx, gy)) continue;
                const int g = c.ground(gx, gy);
                c.claim(gx, gy);
                c.put(gx, gy, g + 1, mat(stone, gx, gy, g + 1, 10));
                c.put(gx, gy, g + 2, mat(Tone(132, 128, 122), gx, gy, g + 2, 8));
            }
            continue;
        }
        if (c.faction == Troll && !chief) {
            c.bones(x, y, bone);
            c.object(StaticObjectSleepingMat, Vec(2.f, 2.f, .1f), x + 2.5f, y + .5f, int(c.hash(x, y) & 3));
            continue;
        }
        ++built;
        doors.push_back({c.px(homes[i].a, homes[i].d - (chief ? 5.5f : 4.5f)), c.py(homes[i].a, homes[i].d - (chief ? 5.5f : 4.5f))});
        if (chief) { c.chiefX = x; c.chiefY = y; c.chiefZ = c.lastBase; }
        // Something to sleep on inside, something stored beside.
        if (c.faction != Hive && c.faction != Undead && !(c.faction == Orc && !chief) && !(c.faction == Desert && !chief))
            c.object(StaticObjectSleepingMat, Vec(2.f, 2.f, .1f), x + .5f, y + .5f, int(c.hash(x, y) & 3), false);
        const float side = homes[i].a + (c.hash(i, 9) % 2 ? .55f : -.55f);
        if (c.faction != Hive && c.faction != Undead)
            c.clutter(c.px(side, homes[i].d + .5f), c.py(side, homes[i].d + .5f), c.hash(i, 21));
    }
    // The chest: in the chief's dwelling, against the back wall.
    if (c.faction != Hive && valid(c.chiefZ) && c.z.m_pumpIndex < 0 && c.z.m_countryFirstObject < 0 && c.z.m_travelCampBase < 0) {
        const float back = G + Pi;
        const float bx = float(c.chiefX) + std::cos(back) * 1.6f + .5f, by = float(c.chiefY) + std::sin(back) * 1.6f + .5f;
        Zone::Object chest;
        chest.type = StaticObjectChest; chest.size = Vec(1.5f, 1.f, 1.f);
        chest.rotation = (c.toward(c.chiefX, c.chiefY) + 1) & 3;
        chest.position = Pos(Fixed(bx), Fixed(by), Fixed(c.chiefZ + 1));
        if (c.w.settleObject(chest, &c.z, true) && int(chest.position[2]) <= c.chiefZ + 2) {
            chest.inventory.m_inventoryTabs.resize(ChestTabs);
            const int level = c.band + 2;
            chest.inventory.add(c.w.randomItem(level, ItemRarityGreen));
            chest.inventory.add(c.w.randomItem(level, ItemRarityBlue));
            if (rand() % 3 == 0) chest.inventory.add(c.w.randomItem(level + 1, ItemRarityPurple));
            Item silver;
            silver.category = ItemCategoryCoin; silver.id = CoinCoin; silver.material = ItemMaterialSilver;
            silver.level = short(1 + level / 3);
            chest.inventory.add(silver);
            chest.active = StaticObjectStockedChest;
            c.z.m_objects.push_back(chest);
        }
    }
    // A captive in a cage between the gate and a dwelling.
    const bool keeps = F.captiveIn4 && c.hash(7, 7) % 4 < F.captiveIn4;
    const float cageSide = c.hash(3, 8) % 2 ? 1.f : -1.f;
    if (keeps) {
        Tone post = bark, slat = wood, door = Tone(70, 60, 54);
        if (c.faction == Hive) { post = Tone(150, 110, 44); slat = Tone(196, 160, 82); door = Tone(176, 140, 66); }
        if (c.faction == Undead) { post = dark; slat = Tone(84, 80, 84); door = Tone(58, 56, 62); }
        for (int k = 0; k < 2 && !valid(c.cageZ); ++k) {
            const float a = G + cageSide * (k ? -1.f : 1.f) * Pi * .27f;
            c.cage(c.px(a, 9.f), c.py(a, 9.f), post, slat, door);
        }
    }
    // Lookouts and totems by the gate, and the trappings of each folk.
    const float towerSide = valid(c.cageZ) ? -cageSide : (c.hash(4, 4) % 2 ? 1.f : -1.f);
    if (c.faction == Orc || (c.faction == Goblin && c.hash(5, 5) % 2))
        c.tower(c.px(G + towerSide * Pi * .25f, float(R - 4)), c.py(G + towerSide * Pi * .25f, float(R - 4)), bark, Tone(132, 100, 64), c.faction == Orc ? hide : thatch);
    const float post = 3.2f / float(R - 1);
    for (int s = -1; s <= 1; s += 2) {
        const int x = c.px(G + s * post, float(R - 1)), y = c.py(G + s * post, float(R - 1));
        switch (c.faction) {
        case Goblin: c.totem(x, y, 6, wood, Tone(160, 52, 40), bone); break;
        case Orc: c.banner(x, y, bark, Tone(150, 36, 30)); break;
        case Gnoll: c.totem(x, y, 5, bone, Tone(150, 120, 80), bone); break;
        case Lizard: c.totem(x, y, 6, Tone(92, 112, 64), Tone(176, 150, 70), Tone(120, 150, 96)); break;
        case Undead: c.totem(x, y, 4, stone, dark, bone); break;
        case Frost: c.totem(x, y, 6, Tone(170, 205, 226), Tone(120, 160, 200), bone); break;
        case Desert: c.banner(x, y, wood, Tone(178, 58, 44)); break;
        case Hive: c.spire(x, y, 9, Tone(180, 128, 50)); break;
        case Troll: c.totem(x, y, 5, bark, Tone(110, 40, 34), bone); break;
        }
    }
    // Logs round the fire (the dead keep a ritual ring and an altar instead).
    if (c.faction == Undead) {
        for (int k = 0; k < 10; ++k) {
            const float a = G + float(k) * Pi * .2f;
            const int x = c.px(a, 4.6f), y = c.py(a, 4.6f);
            if (!c.local(x, y) || !valid(c.ground(x, y))) continue;
            c.put(x, y, c.ground(x, y) + 1, mat(dark, x, y, c.ground(x, y) + 1, 6));
        }
        for (int k = -1; k <= 1; ++k) {
            const int x = c.cx + int(std::lround(-std::sin(G) * k)), y = c.cy + int(std::lround(std::cos(G) * k));
            c.put(x, y, c.ground(x, y) + 1, mat(Tone(44, 40, 46), x, y, 1, 4));
        }
    } else if (c.faction == Hive) {
        for (int k = 0; k < 5; ++k) {
            const float a = G + float(k) * Pi * .4f;
            const int x = c.px(a, 1.5f), y = c.py(a, 1.5f);
            if (valid(c.ground(x, y))) c.put(x, y, c.ground(x, y) + 1, Block(Tone(222, 200, 140), BlockBuilding));
        }
    } else {
        for (int k = 0; k < 4; ++k) {
            const float a = G + Pi * .25f + float(k) * Pi * .5f;
            c.seat(c.px(a, 4.5f), c.py(a, 4.5f), bark);
        }
        if (c.faction == Troll || c.faction == Goblin || c.faction == Orc) {
            const float a = G + Pi * .5f + (c.hash(6, 6) % 2 ? .3f : -.3f);
            c.cookpot(c.px(a, 6.5f), c.py(a, 6.5f));
        }
    }
    // Racks, bones and stores scattered among the dwellings.
    for (int k = 0; k < 9; ++k) {
        const unsigned h = c.hash(k, 31);
        const float a = G + .5f + float(h % 628) * .01f, d = 5.f + float((h >> 10) % 7);
        const int x = c.px(a, d), y = c.py(a, d);
        switch (c.faction) {
        case Goblin: (h >> 20) % 2 ? c.rack(x, y, wood, hide) : c.clutter(x, y, h >> 5); break;
        case Orc: (h >> 20) % 3 == 0 ? c.rack(x, y, bark, Tone(120, 120, 128)) : c.clutter(x, y, h >> 5); break;
        case Gnoll: (h >> 20) % 2 ? c.bones(x, y, bone) : c.rack(x, y, bone, hide); break;
        case Lizard: (h >> 20) % 2 ? c.rack(x, y, bark, Tone(150, 168, 170)) : c.clutter(x, y, h >> 5); break;
        case Undead: c.bones(x, y, bone); break;
        case Troll: c.bones(x, y, bone); break;
        case Frost: (h >> 20) % 2 ? c.rack(x, y, bark, Tone(200, 190, 176)) : c.bones(x, y, bone); break;
        case Desert: c.clutter(x, y, h >> 5); break;
        case Hive: (h >> 20) % 2 ? c.spire(x, y, 6 + int((h >> 22) % 4), Tone(190, 136, 54)) : c.bones(x, y, Tone(222, 200, 140)); break;
        }
    }
    // The outer ring.
    switch (c.faction) {
    case Goblin:
        c.ring(float(R), 2.2f, [&](int x, int y, int g, float) {
            const unsigned h = c.hash(x, y);
            if (h % 9 == 0) return; // a post down
            const int top = g + 3 + int(h % 2);
            for (int z = g + 1; z <= top; ++z) c.put(x, y, z, mat(z == top ? Tone(132, 100, 66) : wood, x, y, z, 7));
        });
        break;
    case Orc:
        c.ring(float(R), 2.2f, [&](int x, int y, int g, float off) {
            const unsigned h = c.hash(x, y);
            const bool gatePost = std::abs(off) * float(R) < 3.3f;
            const int top = g + (gatePost ? 7 : 5) + (h % 2);
            for (int z = g + 1; z <= top; ++z) c.put(x, y, z, mat(z == top ? Tone(150, 118, 80) : (z == g + 3 ? bark : wood), x, y, z, 6));
            if (gatePost) c.put(x, y, top + 1, Block(bone, BlockBuilding));
        });
        break;
    case Gnoll:
        c.ring(float(R), 2.2f, [&](int x, int y, int g, float) {
            const unsigned h = c.hash(x, y);
            if (h % 5 == 0) return;
            c.put(x, y, g + 1, mat(Tone(78, 84, 46), x, y, g + 1, 10));
            if (h % 3) c.put(x, y, g + 2, mat(Tone(96, 80, 46), x, y, g + 2, 12));
            if (h % 11 == 0) for (int z = g + 3; z <= g + 4; ++z) c.put(x, y, z, Block(bone, BlockBuilding));
        });
        break;
    case Lizard:
        c.ring(float(R), 2.2f, [&](int x, int y, int g, float) {
            const unsigned h = c.hash(x, y);
            if (h % 5 == 0) return;
            for (int z = g + 1; z <= g + 2 + int(h % 2); ++z) c.put(x, y, z, mat(Tone(126, 138, 78), x, y, z, 12));
        });
        break;
    case Undead:
        // A broken square wall round the barrow.
        for (int s = -(R - 1); s <= R - 1; ++s)
            for (int e = 0; e < 4; ++e) {
                const int dx = e < 2 ? s : (e == 2 ? R - 1 : -(R - 1)), dy = e < 2 ? (e == 0 ? R - 1 : -(R - 1)) : s;
                const int x = c.cx + dx, y = c.cy + dy;
                float off = std::atan2(float(dy), float(dx)) - G;
                while (off > Pi) off -= 2.f * Pi;
                while (off < -Pi) off += 2.f * Pi;
                if (std::abs(off) < .2f || !c.open(x, y)) continue;
                c.claim(x, y);
                const unsigned h = c.hash(x, y);
                const int segment = int(c.hash(dx / 3 + 40, dy / 3 + 40) % 5);
                const bool pier = std::abs(dx) == R - 1 && std::abs(dy) == R - 1;
                const int tall = pier ? 6 + int(h % 2) : segment;
                const int g = c.ground(x, y);
                for (int z = g + 1; z <= g + tall; ++z) c.put(x, y, z, mat((h >> (z & 7)) % 4 == 0 ? Tone(84, 98, 70) : stone, x, y, z, 9));
            }
        break;
    case Troll:
        for (int k = 0; k < 9; ++k) {
            const float a = G + .45f + float(k) * (2.f * Pi - .9f) / 8.f;
            c.boulder(c.px(a, float(R)), c.py(a, float(R)), 2 + int(c.hash(k, 61) % 2), Tone(108, 106, 100));
        }
        break;
    case Frost:
        c.ring(float(R), 2.2f, [&](int x, int y, int g, float off) {
            if (int(std::floor((off + Pi) * 3.f)) % 3 == 1) return; // drift walls with gaps
            for (int z = g + 1; z <= g + 2; ++z) c.put(x, y, z, mat(Tone(226, 236, 244), x, y, z, 6));
        });
        break;
    case Desert:
        c.ring(float(R), 2.2f, [&](int x, int y, int g, float off) {
            const bool pier = std::abs(off) * float(R) < 3.3f;
            const unsigned h = c.hash(x, y);
            if (!pier && h % 7 == 0) return;
            const int top = g + (pier ? 4 : 2);
            for (int z = g + 1; z <= top; ++z) c.put(x, y, z, mat(Tone(198, 164, 112), x, y, z, 7));
        });
        break;
    case Hive:
        for (int k = 0; k < 8; ++k) {
            const float a = G + .5f + float(k) * (2.f * Pi - 1.f) / 7.f;
            c.spire(c.px(a, float(R - 1)), c.py(a, float(R - 1)), 7 + int(c.hash(k, 71) % 5), Tone(176, 126, 50));
        }
        break;
    }
    // Trodden earth round the fire and along the way in; the grass there is gone.
    const Tone trodden = c.faction == Frost ? Tone(196, 198, 202) : c.faction == Desert ? Tone(186, 160, 116) : Tone(116, 96, 68);
    for (int dy = -R; dy <= R; ++dy)
        for (int dx = -R; dx <= R; ++dx) {
            const int x = c.cx + dx, y = c.cy + dy, g = c.ground(x, y);
            if (!valid(g) || c.used[c.index(x, y)] == 1) continue;
            const float d = std::sqrt(float(dx * dx + dy * dy));
            const bool worn = d < 6.5f || c.used[c.index(x, y)] == 2;
            if (!worn || c.hash(x * 5, y) % 3 == 0) continue;
            const int t = c.w.getBlock(x, y, g, &c.z).blockType();
            if (t == BlockGrass || t == BlockSnow) c.w.setBlock(x, y, g, Block(mat(trodden, x, y, g, 6).color, BlockGround), &c.z);
        }
    auto &plants = c.z.m_plants;
    for (auto it = plants.begin(); it != plants.end();) {
        const float dx = float(it->position[0]) - float(c.cx), dy = float(it->position[1]) - float(c.cy);
        if (dx * dx + dy * dy < float((R + 1) * (R + 1))) it = plants.erase(it); else ++it;
    }
    auto &items = c.z.m_items;
    for (auto it = items.begin(); it != items.end();) {
        const float dx = float(it->position[0]) - float(c.cx), dy = float(it->position[1]) - float(c.cy);
        if (it->flags == (1 << ZoneItemFlagGeneratedMaterial) && dx * dx + dy * dy < float((R + 1) * (R + 1))) it = items.erase(it); else ++it;
    }

    // ---- The people, after every other actor of the zone ----
    const int low = c.ground(c.cx, c.cy);
    const int band = c.band;
    if (valid(c.chiefZ)) person(c, c.chiefX, c.chiefY, c.chiefZ, F.chiefRace, Chief, band + 3, F.chiefName);
    else person(c, c.px(G + Pi, 2.5f), c.py(G + Pi, 2.5f), low, F.chiefRace, Chief, band + 3, F.chiefName);
    int count = F.members, placed = 0;
    auto member = [&](int x, int y, int from, int role) {
        if (placed >= count) return;
        const int which = (placed % 3 == 2) ? 1 : 0;
        if (person(c, x, y, from, F.race[which], role, band + int(c.hash(placed, 41) % 3), F.name[which])) ++placed;
    };
    if (valid(c.towerZ)) member(c.towerX, c.towerY, c.towerZ, Lookout);
    if (fire) for (int k = 0; k < 2; ++k) {
        const float a = G + Pi * .25f + float(k) * Pi * .5f;
        member(c.px(a, 3.f), c.py(a, 3.f), low, Sitter);
    }
    for (int s = -1; s <= 1 && placed < count; s += 2) {
        const float a = G + s * .28f;
        const int x = c.px(a, float(R - 3)), y = c.py(a, float(R - 3));
        member(x, y, c.ground(x, y), Guard);
    }
    for (const auto &d : doors) member(d.first, d.second, c.ground(d.first, d.second), Member);
    for (int k = 0; placed < count && k < 8; ++k) {
        const float a = G + float(k) * Pi * .25f + .4f;
        const int x = c.px(a, 6.f), y = c.py(a, 6.f);
        member(x, y, valid(c.ground(x, y)) ? c.ground(x, y) : low, Member);
    }
    if (valid(c.cageZ)) {
        // The captive faces the door it waits behind.
        const int aux = c.cageDoor & 3;
        if (Spawn *s = person(c, c.cageX, c.cageY, c.cageZ, F.captiveRace, Captive, band + 1, F.captiveName, aux))
            s->rotation = float(std::atan2(double(-DX[aux]), double(DY[aux])) * 57.2957795);
    }
}
} // namespace

// ---- Public ----
void canopyLookout(Spawn &s)
{
    s.m_behavior = new CampWay(Lookout);
}

void armLookout(Spawn &s)
{
    const auto *way = dynamic_cast<const CampWay *>(s.m_behavior);
    if (!way || !way->lookout()) return;
    s.classType = ClassRanger;
    s.appearance.appearanceFlags &= ~(1 << AppearanceFlagTinted);
    s.equipment.weaponLeft = Item();
    auto &bow = s.equipment.weaponRight;
    bow.category = ItemCategoryWeapon;
    bow.id = WeaponBow;
    bow.material = ItemMaterialWood;
    bow.level = s.level;
    s.specialSkills.clear();
}

const wchar_t *placeName(int faction) { return faction >= 0 && faction < FactionCount ? factions[faction].place : L"a camp"; }

const wchar_t *line(int t)
{
    if (!actor(t)) return nullptr;
    const int f = factionOf(t), role = roleOf(t), state = stateOf(t);
    if (role == Captive) {
        if (state == Thanked) return L"I know the way home from here.";
        if (state == Freed) return L"The door's open! Here, it's all I kept hidden from them.";
        static const wchar_t *const waiting[FactionCount] = {
            L"They took me off the cart track. The big one keeps the key on his belt.",
            L"The ogre says I'll dig their pits till I drop. He wears the key.",
            L"The packlord gnaws on the key when he's bored. I've watched him do it.",
            L"The shaman keeps the key in a pouch of frog skins.",
            L"The lich has the key. It doesn't sleep, and neither have I.",
            L"The old troll is keeping me for winter. He sits on the key.",
            L"They mean to trade me north. The yeti has the key.",
            L"The khan has my wagon, my mules and the key to this cage.",
            L"The warden's shell hides the key. Something in the mounds is singing.",
        };
        return waiting[f % FactionCount];
    }
    if (role == Chief && state == Alert) {
        static const wchar_t *const raised[FactionCount] = {
            L"Stranger in the camp! Up, all of you!", L"Blood for the war drum!", L"Fresh meat walked in on its own legs!",
            L"Warm-blood in the reeds! Take it!", L"Another one comes to join the barrow.", L"Supper came to us tonight, lads.",
            L"No fire of yours will warm you here.", L"The dunes keep what they take!", nullptr,
        };
        return raised[f % FactionCount];
    }
    return nullptr;
}

bool plan(World &w, int landX, int landY, Site &site)
{
    if (!hosted(w) || landX < 0 || landY < 0) return false;
    const unsigned h = mix(unsigned(w.m_generationSeed), landX, landY);
    if (h % 5) return false;
    if (wollay::meadowRing(landX, landY)) return false;
    // A town of this land or a neighbour, with its fields and approaches.
    std::vector<const Region::Record *> towns;
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx) {
            const Region::Record *r = w.getRecord(landX + dx, landY + dy);
            if (!r) return false;
            if (r->kind == Region::Record::SceneryCity) towns.push_back(r);
        }
    for (int k = 0; k < 6; ++k) {
        const unsigned g = mix(h, k, 7);
        const int zx = landX * 8 + 1 + int(g % 6), zy = landY * 8 + 1 + int((g >> 8) % 6);
        const Region::Cell *cell = w.getCell(zx, zy);
        if (!cell) return false;
        if (cell->kind != Region::Cell::StructureNone) continue;
        const int x = zx * 256 + 128, y = zy * 256 + 128;
        const long long sx = (long long)x - wollay::StarterX, sy = (long long)y - wollay::StarterY;
        if (sx * sx + sy * sy < 3400ll * 3400ll) return false;
        bool town = false;
        for (const auto *r : towns) {
            const long long tx = (long long)x - int(r->center[0]), ty = (long long)y - int(r->center[1]);
            const long long reach = (long long)r->radius + 560;
            if (tx * tx + ty * ty < reach * reach) town = true;
        }
        if (town || wollay::crownCivicGround(x, y)) continue;
        site.landX = landX; site.landY = landY; site.zoneX = zx; site.zoneY = zy; site.x = x; site.y = y;
        site.faction = factionAt(w, x, y, mix(h, 3, 3));
        site.level = wollay::encounterLevel(w.m_generationSeed, x, y, 0, w.m_compactSettlements, w.m_livingGeography);
        return true;
    }
    return false;
}

bool nearest(World &w, int x, int y, int faction, int reach, Site &best)
{
    if (!hosted(w)) return false;
    reach = (std::min)(reach, 12000);
    const int l0x = (x - reach) / BlocksPerSceneryRecord, l1x = (x + reach) / BlocksPerSceneryRecord;
    const int l0y = (y - reach) / BlocksPerSceneryRecord, l1y = (y + reach) / BlocksPerSceneryRecord;
    long long bestD = (long long)reach * reach + 1;
    bool found = false;
    for (int ly = l0y; ly <= l1y; ++ly)
        for (int lx = l0x; lx <= l1x; ++lx) {
            Site s;
            if (!plan(w, lx, ly, s) || (faction >= 0 && s.faction != faction)) continue;
            const long long dx = (long long)s.x - x, dy = (long long)s.y - y, d = dx * dx + dy * dy;
            if (d < bestD) { bestD = d; best = s; found = true; }
        }
    return found;
}

int standing(World &w, const Site &site, bool *cleared)
{
    if (cleared) *cleared = false;
    Zone *z = w.zone(site.zoneX, site.zoneY);
    if (!z) return -1;
    for (const Spawn *s : z->m_spawns) {
        const int t = s->questZone[2];
        if (!actor(t) || roleOf(t) != Chief) continue;
        if (cleared) {
            const Creature *chief = w.creatureByID(s->creatureId);
            *cleared = !(chief && chief->m_entityData.hp > 0) && s->respawnTimeRemaining > 0 && s->deathDay >= w.m_day;
        }
        return 1;
    }
    return 0;
}

void build(World &w, Zone &z)
{
    if (!hosted(w) || z.cell.kind != Region::Cell::StructureNone) return;
    const int zx = z.m_position[0], zy = z.m_position[1];
    Site site;
    if (!plan(w, zx / 8, zy / 8, site) || site.zoneX != zx || site.zoneY != zy) return;
    Camp c(w, z);
    c.faction = site.faction;
    c.band = site.level;
    c.R = factions[c.faction].radius;
    c.H = c.R + 8;
    c.key = mix(unsigned(w.m_generationSeed), zx, zy);
    // Probe for open, level, dry ground: from a seeded point outward in two rings.
    const int bx = zx * 256, by = zy * 256;
    const int px0 = 72 + int(c.key % 113), py0 = 72 + int((c.key >> 9) % 113);
    static const int probes[][2] = {{0, 0}, {26, 0}, {-26, 0}, {0, 26}, {0, -26}, {22, 22}, {-22, 22}, {22, -22}, {-22, -22},
                                    {52, 0}, {-52, 0}, {0, 52}, {0, -52}, {46, 30}, {-46, 30}, {46, -30}, {-46, -30},
                                    {30, 46}, {-30, 46}, {30, -46}, {-30, -46}};
    const int margin = c.R + 30;
    bool found = false;
    for (const auto &p : probes) {
        c.cx = bx + (std::max)(margin, (std::min)(255 - margin, px0 + p[0]));
        c.cy = by + (std::max)(margin, (std::min)(255 - margin, py0 + p[1]));
        if (siteAt(w, z, c)) { found = true; break; }
    }
    if (!found) return;
    c.gate = float(mix(c.key, 1, 1) % 628) * .01f;
    lay(c);
}

void dress(World &w, Spawn &s)
{
    const int t = s.questZone[2];
    if (!actor(t)) return;
    auto &a = s.appearance;
    a.appearanceFlags &= ~(1 << AppearanceFlagTinted);
    const int role = roleOf(t);
    if (role == Lookout) armLookout(s);
    if (role != Chief) return;
    const Folk &F = factions[factionOf(t) % FactionCount];
    const float f = F.chiefScale;
    a.size *= f;
    a.headScale *= f; a.chestScale *= f; a.handsScale *= f; a.feetScale *= f;
    a.tailScale *= f; a.wingScale *= f; a.shoulderModelScale *= f;
    auto &m = s.multipliers;
    m.hp *= 1.8f; m.armor *= 1.3f; m.damage *= 1.15f;
    s.rarity = ItemRarityBlue;
    // The chief's own: a fine piece and a purse (they fall with him, as everything an enemy
    // carries does).
    s.inventory.add(w.randomItem(s.level, ItemRarityBlue));
    Item purse;
    purse.category = ItemCategoryCoin; purse.id = CoinCoin; purse.material = ItemMaterialSilver;
    purse.level = short(1 + s.level / 4);
    s.inventory.add(purse);
}

void rest(World &w, Zone &z, Spawn &s)
{
    const int t = s.questZone[2];
    if (!actor(t)) return;
    const int role = roleOf(t);
    if (role == Captive) return;
    // Back once the rest's last day has passed (the spawn check holds a spawn with a nonzero
    // timer while its death day is today or later).
    s.respawnTimeRemaining = LongRest;
    s.deathDay = w.m_day + (role == Chief ? ChiefRestDays : RestDays);
    z.m_modified = true;
}

} }
