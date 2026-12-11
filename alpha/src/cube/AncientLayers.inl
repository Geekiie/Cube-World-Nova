// 2.2.39 ancient civilization layers: ruins, keystones and the four sealed gates (AncientLayers.h,
// notes2239\ancients.md). Included at the end of WollayOldVoices.cpp, which owns the four peoples'
// palettes and voxel helpers (voices::palette, put, point, inside, sound, light, burst).
#include "cube/AncientLayers.h"
#include "cube/WollayLands.h"
#include <cwctype>
#include <memory>
#include <mutex>
#include <vector>

namespace cube { namespace ancients {
namespace {
using Point = plasma::Vector<3, Fixed>;
using Color = plasma::Vector<3, unsigned char>;
using wollay::WardPoint;
constexpr int Engine = voices::Engine, Giants = voices::Giants, Celestial = voices::Celestial, Dwarven = voices::Dwarven;

unsigned mix(unsigned seed, int a, int b) { return wollay::landHash(seed ^ 0x414e4349u, a, b); }

// ---------------------------------------------------------------------------------------- words
const wchar_t *const peoples[] = {L"relay builders", L"caern bearers", L"meridian astronomers", L"sealwrights"};
const wchar_t *const ruinNames[] = {L"The Relay House", L"The Caern Stair", L"The Star Court", L"The Delving Hall"};
const wchar_t *const gateNames[] = {L"The Sealed Relay", L"The Door of the Caern-Kings", L"The Meridian Gate", L"The Deep Door"};
const wchar_t *const hallNames[] = {L"The Heart Engine", L"Hall of the Sleeping King", L"The Star Dome", L"The Sealwright's Forge"};
const char *const themes[] = {"ancient-relay", "ancient-caern", "ancient-meridian", "ancient-sealwright"};
const wchar_t *const pieceNames[4][3] = {
    {L"Relay mainspring", L"Governor wheel", L"Signal lens"},
    {L"Giant's knucklebone", L"Flood-mark tally", L"Ring-shard of the caern-king"},
    {L"Star-metal shard", L"Astrolabe plate", L"Sky-glass eye"},
    {L"Sealwright's punch", L"Ember of the deep forge", L"Deep-key"}};
const wchar_t *const hoardNames[] = {L"Heartspring Pendant", L"Band of the Sleeping King", L"Star Dome Locket",
                                     L"Sealwright's Signet"};
// The myths. 0-2 belong to the relics, 3 is the people's history, 4 the gate's rule, 5 the hall's.
// The same words stand in the Chronicle (monument_studies.lua myths).
const wchar_t *const myths[4][Myths] = {
    {L"The relay builders said the world was wound, not made. Each dawn a spring as long as a river was turned one notch tighter, and the land kept going.",
     L"When the great engine ran too fast the hills shook loose. A wheel of brass weights was set upon it, and it learned to keep time.",
     L"Their towers spoke in light across the dry country. One lens was ground so true it could read a lamp a week's walk away.",
     L"No enemy ended the relay. The rain did, and the patience of rust. The crews sealed their heart engine and walked into the dust.",
     L"Here the crews wound the heart awake: the small wheel first, then the middle, the great wheel last. Out of turn, the teeth slip.",
     L"It still turns, a tooth a year. Someone wound it once more before the door was sealed."},
    {L"A giant counted the years on her fingers until the fingers wore away. They buried her counting-bone under the first caern.",
     L"The bearers carried the high-water stone inland on their backs, so the sea would always know how far it had come, and no farther.",
     L"The last caern-king wore a ring a man could walk through. When he lay down to sleep, his people broke it in three and hid the pieces.",
     L"Every stair they built is too tall for us. They did not build for us. They built so their children could climb to the old ones and sit at their knees.",
     L"Giants knock as they age: with the great fist when young, last with the small one. Knock so, and the old door knows its own.",
     L"He is not dead, the bearers said. He lies down between floods. When the sea comes again he will stand and carry the mark."},
    {L"Some stars fall cold. The astronomers forged them into rails for their instruments, and the rails still point where the stars went.",
     L"On the plate every star has its notch. One notch is empty, for the star they saw go out the night their court was finished.",
     L"They ground an eye from a fallen star's heart and set it in the dome, so the dome could watch the sky while they slept.",
     L"Where they worked longest the stones forgot which way was down. They stay in the air, waiting for the sums to be finished.",
     L"At night the door was opened as the stars are greeted: first where they rise, then where they stand highest, last where they set.",
     L"The dome is open to one patch of sky. Lie on the floor and you see what they saw: one star, and the dark where its neighbour was."},
    {L"A seal is not a lock, the sealwrights said. It is a promise struck into iron, and only the promised may open it.",
     L"The deep forge was lit once and never again. Its last ember was carried up in a clay pot and passed from hand to hand.",
     L"A key that fits no lock above ground. It was cut to turn in a door below the roots of the hills.",
     L"When the halls emptied, one sealwright stayed on the last stair. He is there still, they say, and he does not let the unread pass.",
     L"Every seal is tuned before it is struck: the deepest note first, then the middle, the highest last. A seal struck out of tune will not hold.",
     L"Here the first seal was struck. The anvils are still warm, though no one has worked them since the roots grew over the door."}};

// (east, south): a world offset (dx, dy). Patch 725 (the player: "It said enemies were northwest of me, so I looked at the compass and headed northwest, but it was the opposite direction"): Alpha's compass on the screen reads north at +y and east at +x (measured: looking along +y it shows N, along +x it shows E), so these words had north and south the wrong way round. The words follow the compass now; the sector index is unchanged.
const wchar_t *direction(int east, int south)
{
    static const wchar_t *const ways[] = {L"south", L"southeast", L"east", L"northeast", L"north", L"northwest", L"west", L"southwest"};
    const int index = (int(std::lround(std::atan2(double(east), -double(south)) * 4. / 3.141592653589793)) + 8) % 8;
    return ways[index];
}
std::wstring heading(int east, int south)
{
    const float d = std::sqrt(float(east) * east + float(south) * south);
    const wchar_t *span = d < 700.f ? L"not far" : d < 1800.f ? L"a good walk" : L"a long day's walk";
    return std::wstring(span) + L" to the " + direction(east, south);
}

// ---------------------------------------------------------------------------------------- frame
// A site's local axes: +v runs from the approach into the site; turn 0 has the approach on the south.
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
    // The local axes of a world offset.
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
int turnToward(int dx, int dy)
{
    // The approach faces the given world direction.
    if (std::abs(dx) > std::abs(dy)) return dx > 0 ? 3 : 1;
    return dy > 0 ? 2 : 0;
}

// Gate dimensions per people: facade height, door half-width and height.
constexpr int GateHeight[] = {24, 32, 26, 20};
constexpr int DoorHalf[] = {4, 5, 4, 4};
constexpr int DoorHeight[] = {14, 20, 15, 13};
constexpr int DwarvenSink = 14;
constexpr int SocketV = -14, SealV = -16;
// The puzzle slots in front of the door (Celestial uses compass points instead).
constexpr int SlotU[] = {-13, 13, 0}, SlotV[] = {-18, -18, -22};
const int permutations[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
// The station identity (0 is the first in its people's order) of slot i.
int slotIdentity(unsigned key, int slot) { return permutations[key % 6u][slot]; }
WardPoint slotLocal(const Frame &f, int culture, unsigned key, int slot)
{
    if (culture != Celestial) return {SlotU[slot], SlotV[slot]};
    // The star sockets stand east, south and west of the forecourt's middle, whatever the gate faces.
    static const int east[] = {1, 0, -1}, south[] = {0, 1, 0}; // world dx, dy (north is -y)
    const int id = slotIdentity(key, slot);
    const WardPoint d = f.local(east[id] * 7, south[id] * 7);
    return {d.u, -17 + d.v};
}

// ---------------------------------------------------------------------------------------- layout
constexpr int BoxReach = 9600;
constexpr int RuinOneIn = 150;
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
struct Probe { float low = 1e9f, high = -1e9f, mid = 0.f; bool dry = true; };
Probe probe(World &w, int x, int y, int reach)
{
    Probe p;
    for (int dx = -reach; dx <= reach; dx += reach)
        for (int dy = -reach; dy <= reach; dy += reach) {
            const float h = w.terrainHeight(x + dx, y + dy, nullptr);
            p.low = (std::min)(p.low, h);
            p.high = (std::max)(p.high, h);
            if (!dx && !dy) p.mid = h;
            if ((!dx || !dy) && 1.f - w.riverDistance(x + dx, y + dy, nullptr) * 50.f > -.6f) p.dry = false;
        }
    if (p.low < 5.f) p.dry = false;
    return p;
}
bool suits(int culture, int biome, float h, bool strict)
{
    if (biome == wollay::Swamp) return false;
    switch (culture) {
    case Engine: return biome == wollay::Savanna || biome == wollay::DeadLands || (!strict && h >= 6.f && h <= 44.f);
    case Giants: return biome != wollay::Mushroom && h >= (strict ? 30.f : 16.f);
    case Celestial: return biome == wollay::Mushroom || h >= (strict ? 46.f : 22.f);
    default: return biome != wollay::Mushroom && h >= (strict ? 22.f : 10.f);
    }
}
int biomeAt(const World &w, int x, int y)
{
    return int(wollay::landAt(w.m_generationSeed, x, y, w.m_compactSettlements, w.m_livingGeography).biome);
}
// Clear of the Crown, its procession and the starter lane (pure tests).
bool openCountry(const World &w, int x, int y)
{
    static thread_local int seed = 0;
    static thread_local wollay::CrownPlan crown{};
    if (seed != w.m_generationSeed || !crown.key) { crown = wollay::crownPlan(w.m_generationSeed, true); seed = w.m_generationSeed; }
    const float sx = float(x - wollay::StarterX), sy = float(y - wollay::StarterY);
    return !wollay::crownCivicGround(x, y) && !voices::occupiesProcession(crown, x, y) && sx * sx + sy * sy >= 2400.f * 2400.f &&
           !(std::abs(y - wollay::WorldMidpoint) < 420 && x > wollay::StarterX - 600);
}
// The zone's region cell and the nearby scenery records (towns, dungeons, ruins) leave room.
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
            if (r->kind == Region::Record::SceneryCity) reach = r->radius + 360.f + float(margin);
            else if (r->kind == Region::Record::SceneryCastle || r->kind == Region::Record::SceneryRuins ||
                     r->kind == Region::Record::SceneryPortal || r->kind == Region::Record::SceneryIsland ||
                     r->kind == Region::Record::SceneryCave || r->kind == Region::Record::SceneryLake)
                reach = (std::max)(r->radius, 60.f) + float(margin);
            if (reach > 0.f && dx * dx + dy * dy < reach * reach) return false;
        }
    return true;
}
bool spaced(const Layout &l, int x, int y, int reach)
{
    auto distant = [&](const Site &s) {
        if (s.kind == NoSite) return true;
        const float dx = float(s.x - x), dy = float(s.y - y);
        return dx * dx + dy * dy >= float(reach) * float(reach) && (s.x / BlocksPerZone != x / BlocksPerZone || s.y / BlocksPerZone != y / BlocksPerZone);
    };
    for (int k = 0; k < 4; ++k) {
        if (!distant(l.gates[k])) return false;
        for (const auto &s : l.keystones[k]) if (!distant(s)) return false;
    }
    return true;
}
void compute(World &w, Layout &l)
{
    const unsigned seed = unsigned(w.m_generationSeed);
    const float pi = 3.14159265f;
    for (int k = 0; k < 4; ++k) {
        const unsigned key = mix(seed, k, 77);
        const float base = (45.f + 90.f * float(k) + float(int(key % 41u) - 20)) * pi / 180.f;
        Site &gate = l.gates[k];
        for (int pass = 0; pass < 2 && gate.kind == NoSite; ++pass)
            for (int i = 0; i < 36 && gate.kind == NoSite; ++i) {
                const float a = base + float(int(mix(key, i, pass) % 31u) - 15) * pi / 180.f;
                const float d = 2800.f + 185.f * float(i);
                const int px = wollay::StarterX + int(std::cos(a) * d), py = wollay::StarterY + int(std::sin(a) * d);
                const unsigned jitter = mix(key, px / BlocksPerZone, py / BlocksPerZone);
                const int x = px / BlocksPerZone * BlocksPerZone + 128 + int(jitter % 25u) - 12;
                const int y = py / BlocksPerZone * BlocksPerZone + 128 + int((jitter >> 5) % 25u) - 12;
                if (!inBox(x, y) || !openCountry(w, x, y) || !spaced(l, x, y, 2200)) continue;
                const Probe p = probe(w, x, y, 30);
                if (!p.dry || p.high - p.low > (pass ? 20.f : 14.f) || !suits(k, biomeAt(w, x, y), p.mid, pass == 0)) continue;
                if (!clearOfStructures(w, x, y, 80)) continue;
                gate.kind = GateSite; gate.culture = k; gate.x = x; gate.y = y; gate.key = jitter;
                gate.turn = turnToward(wollay::StarterX - x, wollay::StarterY - y);
            }
        if (gate.kind == NoSite) continue;
        // Three keystone ruins, one for each relic, on the far side of the gate from home and around it.
        const float out = std::atan2(float(gate.y - wollay::StarterY), float(gate.x - wollay::StarterX));
        for (int piece = 0; piece < 3; ++piece) {
            Site &stone = l.keystones[k][piece];
            for (int pass = 0; pass < 2 && stone.kind == NoSite; ++pass)
                for (int i = 0; i < 26 && stone.kind == NoSite; ++i) {
                    const unsigned pick = mix(key ^ 0x6b657973u, piece * 64 + i, pass);
                    const float a = out + float(piece - 1) * 2.1f + float(int(pick % 41u) - 20) * pi / 180.f + (pass ? .5f : 0.f);
                    const float d = 650.f + 70.f * float(i);
                    const int px = gate.x + int(std::cos(a) * d), py = gate.y + int(std::sin(a) * d);
                    const int x = px / BlocksPerZone * BlocksPerZone + 128 + int((pick >> 8) % 81u) - 40;
                    const int y = py / BlocksPerZone * BlocksPerZone + 128 + int((pick >> 16) % 81u) - 40;
                    if (!inBox(x, y) || !openCountry(w, x, y) || !spaced(l, x, y, 500)) continue;
                    const Probe p = probe(w, x, y, 16);
                    if (!p.dry || p.high - p.low > (pass ? 10.f : 7.f) || !suits(k, biomeAt(w, x, y), p.mid, pass == 0)) continue;
                    if (!clearOfStructures(w, x, y, 40)) continue;
                    stone.kind = KeystoneSite; stone.culture = k; stone.piece = piece; stone.x = x; stone.y = y;
                    stone.key = pick; stone.turn = int((pick >> 24) & 3u);
                }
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

// An ordinary ruin of this zone: one wild zone in RuinOneIn, of a people that suits its country.
Site ruinAt(World &w, const Zone &z, const Layout *l)
{
    Site s;
    const int zx = z.m_position[0], zy = z.m_position[1];
    const unsigned key = mix(unsigned(w.m_generationSeed) ^ 0x5255494eu, zx, zy);
    if (key % unsigned(RuinOneIn) || z.cell.kind != Region::Cell::StructureNone) return s;
    const int x = zx * BlocksPerZone + 128 + int((key >> 8) % 121u) - 60, y = zy * BlocksPerZone + 128 + int((key >> 15) % 121u) - 60;
    if (inBox(x, y) && (!l || !spaced(*l, x, y, 400))) return s;
    if (!openCountry(w, x, y) || w.recordInfluence(x, y) > 0.f || z.m_voiceSite >= 0 || z.m_skyFeature.kind != sky::Site::None) return s;
    const float h = w.terrainHeight(x, y, nullptr);
    const int biome = biomeAt(w, x, y);
    int fit[4], count = 0;
    for (int k = 0; k < 4; ++k) if (suits(k, biome, h, true)) fit[count++] = k;
    if (!count) return s;
    s.kind = RuinSite; s.culture = fit[(key >> 22) % unsigned(count)]; s.x = x; s.y = y; s.key = key;
    s.turn = int((key >> 26) & 3u);
    s.piece = (key >> 28) & 1u ? int((key >> 29) % 3u) : -1;
    return s;
}

// ---------------------------------------------------------------------------------------- voxels
enum Fill { Keep, Stonework, Metal, Gold, Glow, Bone, Turf, Hollow, Open };
const Color BoneColor{222, 214, 190}, TurfColor{92, 124, 68};

// The highest solid ground block of a column (trees and leaves are not ground), or -1.
int groundAt(World &w, Zone &z, int x, int y, bool *water = nullptr)
{
    auto *f = w.getField(x, y, &z);
    if (!f) return -1;
    for (int h = f->m_baseZ + f->m_size - 1; h >= f->m_baseZ; --h) {
        const int t = w.getBlock(x, y, h, &z).blockType();
        if (t == BlockAir || t == BlockLeaves || t == BlockTree) continue;
        if (water && (t == BlockWater || t == BlockWet)) *water = true;
        return h;
    }
    return -1;
}

struct Builder {
    World &w;
    Zone &z;
    Frame f;
    int floor = 0, culture = 0;
    unsigned key = 0;
    bool in(WardPoint q) const { return voices::inside(z, q); }
    Color tone(int fill, int u, int v, int h) const
    {
        Color c = fill == Bone ? BoneColor : fill == Turf ? TurfColor : voices::palette[culture][(std::max)(0, (std::min)(3, fill - 1))];
        const int shade = int(wollay::landHash(key, u * 7 + h, v * 5 - h) % 9u) - 4 + (fill == Stonework && h % 4 == 0 ? -8 : 0);
        for (int i = 0; i < 3; ++i) c[i] = static_cast<unsigned char>(std::clamp(int(c[i]) + shade, 0, 255));
        return c;
    }
    Color footing(int u, int v, int h) const
    {
        const int shade = int(wollay::landHash(key, u, v * 3 + h) % 9u);
        return Color(static_cast<unsigned char>(104 + shade), static_cast<unsigned char>(97 + shade), static_cast<unsigned char>(88 + shade));
    }
    void put(int u, int v, int h, int fill)
    {
        if (fill == Keep) return;
        const WardPoint q = f.at(u, v);
        if (!in(q)) return;
        if (fill == Hollow || fill == Open) {
            if (w.getBlock(q.u, q.v, floor + h, &z).blockType() == BlockAir && fill == Open) return;
            voices::put(w, z, q, floor + h, {0, 0, 0}, BlockAir, fill == Hollow);
            return;
        }
        voices::put(w, z, q, floor + h, tone(fill, u, v, h), fill == Glow ? 13 : BlockBuilding, false);
    }
    void color(int u, int v, int h, Color c, int kind = BlockBuilding)
    {
        const WardPoint q = f.at(u, v);
        if (in(q)) voices::put(w, z, q, floor + h, c, kind, false);
    }
    // Level a rectangle: clear what stands above the floor (trees, a hillside), fill down to the
    // ground with footing, and lay the floor course (pave(u, v) gives its fill; Keep keeps the land).
    template <class Pave> void level(int u0, int u1, int v0, int v1, Pave pave, bool clear = true)
    {
        for (int u = u0; u <= u1; ++u)
            for (int v = v0; v <= v1; ++v) {
                const WardPoint q = f.at(u, v);
                if (!in(q)) continue;
                auto *field = w.getField(q.u, q.v, &z);
                if (!field) continue;
                const int ground = groundAt(w, z, q.u, q.v);
                const Block top = ground >= 0 ? w.getBlock(q.u, q.v, ground, &z) : Block();
                if (clear) for (int h = field->m_baseZ + field->m_size - 1; h > floor; --h)
                    if (w.getBlock(q.u, q.v, h, &z).blockType() != BlockAir) voices::put(w, z, q, h, {0, 0, 0}, BlockAir);
                for (int h = (std::max)(ground + 1, floor - 24); h < floor; ++h)
                    voices::put(w, z, q, h, footing(u, v, h), BlockRock);
                const int fill = pave(u, v);
                if (fill != Keep) put(u, v, 0, fill);
                else if (ground != floor) {
                    const int t = top.blockType();
                    voices::put(w, z, q, floor, top.color, t == BlockWater || t == BlockWet || t == BlockAir ? BlockGrass : t);
                }
            }
    }
    void lamp(int u, int v, int h, bool post)
    {
        const WardPoint q = f.at(u, v);
        if (!in(q)) return;
        if (post) { put(u, v, h, Metal); put(u, v, h + 1, Metal); h += 2; }
        Zone::Plant light;
        light.type = PlantLantern02; light.flags = 1 << PlantFlagEmissive;
        light.rotation = 0; light.scale = .10f; light.daylight = 255.f;
        light.position = voices::point(q, floor + h);
        const Color &c = voices::palette[culture][3];
        light.color = {c[0] / 255.f, c[1] / 255.f, c[2] / 255.f};
        z.m_plants.push_back(light);
    }
    int station(int u, int v, int h, int role, int type)
    {
        const WardPoint q = f.at(u, v);
        if (!in(q)) return -1;
        Zone::Object o;
        o.type = type; o.position = voices::point(q, floor + h); o.rotation = (f.turn + 2) & 3;
        o.size = {2.0f, 2.0f, 2.5f};
        o.unused38 = Mark | (culture << 8) | role;
        if (type == StaticObjectLever) o.active = StaticObjectInactive;
        z.m_objects.push_back(o);
        return int(z.m_objects.size()) - 1;
    }
    void furnish(int u, int v, int h, int type)
    {
        const WardPoint q = f.at(u, v);
        if (!in(q)) return;
        Zone::Object o;
        o.type = type; o.position = voices::point(q, floor + h); o.rotation = (f.turn + 2) & 3; o.size = {2.0f, 2.0f, 2.0f};
        z.m_objects.push_back(o);
    }
    void guardian(int u, int v, int h, int race, const char *name, int level, bool elite)
    {
        const WardPoint q = f.at(u, v);
        if (!in(q)) return;
        auto *s = new Spawn;
        s->position = voices::point(q, floor + h); s->race = race; s->level = (std::max)(1, level);
        s->hostilityType = HostilityEnemy; s->classType = 0; s->spawnRadius = 64.f;
        s->rotation = float(((f.turn + 2) & 3) * 90);
        if (elite) s->rarity = ItemRarityBlue;
        s->setName(name);
        z.m_spawns.push_back(s);
    }
    void relic(int u, int v, int h, int piece);
};
Item relicItem(int culture, int piece)
{
    static const unsigned char ids[4][3] = {{MaterialItemNugget, MaterialItemNugget, MaterialItemCrystal},
                                            {MaterialItemClaw, MaterialItemCube, MaterialItemNugget},
                                            {MaterialItemNugget, MaterialItemNugget, MaterialItemOrb},
                                            {MaterialItemNugget, MaterialItemOrb, MaterialItemNugget}};
    static const unsigned char materials[4][3] = {{ItemMaterialGold, ItemMaterialCopper, ItemMaterialSapphire},
                                                  {ItemMaterialBone, ItemMaterialSandstone, ItemMaterialGold},
                                                  {ItemMaterialSilver, ItemMaterialGold, 0},
                                                  {ItemMaterialIron, 0, ItemMaterialIron}};
    Item item;
    item.category = ItemCategoryMaterial;
    item.id = ids[culture & 3][piece % 3];
    item.material = materials[culture & 3][piece % 3];
    item.rarity = ItemRarityBlue;
    item.level = 1;
    item.modifier = RelicMark | unsigned(piece % 3) << 3 | unsigned(culture & 3);
    return item;
}
void Builder::relic(int u, int v, int h, int piece)
{
    const WardPoint q = f.at(u, v);
    if (!in(q) || piece < 0) return;
    Zone::ZoneItem drop;
    drop.item = relicItem(culture, piece);
    drop.position = voices::point(q, floor + h);
    drop.rotation = float(key % 360u);
    drop.flags = 1 << ZoneItemFlagGeneratedMaterial;
    z.m_items.push_back(drop);
}

// ------------------------------------------------------------------------------- the four ruins
int engineRuin(int u, int v, int h, unsigned key)
{
    const int a = std::abs(u), b = std::abs(v);
    if (a == 8 && b <= 5) { // two winding wheels stand against the side walls
        const int d = v * v + (h - 5) * (h - 5);
        if (d >= 9 && d <= 13) return Gold;
        if (d >= 18 && d <= 21 && (v == 0 || h == 5 || std::abs(v) == std::abs(h - 5))) return Gold;
        if (d <= 1) return Metal;
    }
    if ((a == 10 && b <= 8) || (b == 8 && a <= 10)) {
        // The walls stand to a broken top, column by column, never with a stone left hanging.
        const bool pilaster = a == 10 && b % 4 == 0;
        const int top = pilaster ? 8 : 7 - int(wollay::landHash(key ^ 0x57414c4cu, (u + v) / 2, b > a ? v : u) % 5u);
        if (h > top) return Keep;
        if (v == -8 && a <= 1 && h <= 4) return Keep;
        if (v == -8 && a <= 2 && h == 5) return Gold;
        if (pilaster) return Metal;
        return h == 3 ? Gold : Stonework;
    }
    if (h == 1 && a <= 13 && b <= 11 && (a > 10 || b > 8) && wollay::landHash(key ^ 0x52554253u, u, v) % 23u == 0) return Stonework;
    const int r = u * u + (v - 3) * (v - 3); // the cold boiler
    if (r <= 5 && h <= 5) return h == 2 || h == 5 ? Gold : Metal;
    if (r <= 2 && h == 6) return Glow;
    if (u == -5 && v == 4 && h == 1) return Metal;
    return Keep;
}
int giantRuin(int u, int v, int h, unsigned key)
{
    const int a = std::abs(u);
    if (a <= 6 && v >= -11 && v <= 4) { // four steps, each a man's height and a half
        const int step = (v + 11) / 4;
        if (h <= 3 * (step + 1)) return h == 3 * (step + 1) && v == -11 + 4 * step ? Gold : Stonework;
        return Keep;
    }
    if (a <= 6 && v >= 5 && v <= 9 && h <= 12) return Stonework;
    const int top = (key & 1u) ? (u < 0 ? 26 : 19) : (u < 0 ? 19 : 26); // one door post broke long ago
    if (a >= 4 && a <= 6 && v >= 7 && v <= 9 && h > 12 && h <= top) return h == 20 ? Gold : Stonework;
    if (v >= -13 && v <= -12 && u >= 1 && u <= 13 && h <= 2) return u % 4 == 0 ? Gold : Stonework; // the fallen lintel
    const int s = u + 11; // the bones of a giant lie beside the stair
    if (std::abs(s) <= 2 && v >= 7 && v <= 11 && h <= 4) {
        const bool shell = std::abs(s) == 2 || v == 7 || v == 11 || h == 4 || h == 1;
        if (!shell) return Keep;
        if (v == 7 && h == 3 && std::abs(s) == 1) return Keep;
        return Bone;
    }
    if (s == 0 && v >= -8 && v <= 6 && v % 2 == 0 && h == 1) return Bone;
    if (v >= -2 && v <= 4 && v % 2 == 0 && ((std::abs(s) == 3 && h <= 3) || (std::abs(s) <= 2 && h == 4))) return Bone;
    if (v >= -10 && v <= -9 && std::abs(s) <= 2 && h <= 2) return Bone;
    if ((s == -2 || s == 2) && v >= -13 && v <= -11 && h == 1) return Bone;
    return Keep;
}
int celestialRuin(int u, int v, int h, unsigned key)
{
    const int r = u * u + v * v;
    if (h == 1 && r <= 110) return r >= 96 ? Metal : (r >= 36 && r <= 42) ? Glow : (r >= 64 && r <= 70) ? Gold : Stonework;
    static const int pu[] = {9, -9, 0, 6, 6, -6, -6}, pv[] = {0, 0, 9, 6, -6, 6, -6};
    for (int i = 0; i < 7; ++i)
        if (u == pu[i] && v == pv[i]) {
            const int top = 4 + int((key >> (i * 3)) % 6u);
            if (h >= 2 && h <= top) return Stonework;
            if (h == top + 1) return i % 3 == 0 ? Glow : Gold;
        }
    if (!u && !v && h >= 2 && h <= 3) return Stonework;
    if (!v) { const int d = u * u + (h - 7) * (h - 7); if (d >= 9 && d <= 13) return Gold; }
    if (!u) { const int d = v * v + (h - 7) * (h - 7); if (d >= 9 && d <= 13) return Metal; }
    if (!u && !v && h == 7) return Glow;
    for (int i = 0; i < 7; ++i) { // the stones that forgot which way was down
        const unsigned g = wollay::landHash(key ^ 0x464c4f41u, i, 3);
        const int fu = int(g % 19u) - 9, fv = int((g >> 5) % 19u) - 9, fh = 9 + int((g >> 10) % 7u);
        if (u == fu && v == fv && (h == fh || (h == fh + 1 && (g >> 14) & 1u))) return (g >> 15) % 3u == 0 ? Glow : Stonework;
    }
    return Keep;
}
// The delving hall: a portal and stair at the surface, the hall nine blocks under it.
int dwarvenRuin(int u, int v, int h)
{
    const int a = std::abs(u);
    if (v == -10 || v == -11) {
        if (a >= 3 && a <= 4 && h >= 1 && h <= 6) return Stonework;
        if (a <= 4 && h == 7) return Metal;
        if (a <= 4 && h == 6) return a <= 2 ? Gold : Stonework;
        if (a <= 2 && h >= 1 && h <= 5) return Open;
    }
    if (v >= -10 && v <= -1) { // ten steps down, one block each, open to the sky
        const int tread = -(v + 10);
        if (a <= 2) {
            if (h == tread) return Stonework;
            if (h > tread && h <= 5) return Open;
            return Keep;
        }
        if (a == 3 && h >= tread && h <= 0) return Stonework;
    }
    if (v >= -1 && v <= 13 && a <= 9) {
        if (h == -9) return a == 5 ? Metal : Stonework;
        if (h == -2) return Stonework;
        if (h > -9 && h < -2) {
            if (a == 9 || v == 13 || (v == -1 && a >= 3)) return Stonework;
            if ((u == 4 || u == -4) && (v == 4 || v == 8)) return h == -3 ? Metal : Stonework;
            if (v >= 10 && v <= 12 && a <= 2 && h <= -7) return h == -7 && !u && v == 11 ? Glow : Stonework;
            if (v >= 11 && a <= 2 && h >= -4) return Metal;
            return Hollow;
        }
    }
    return Keep;
}
void buildRuin(World &w, Zone &z, const Site &s, int level)
{
    Builder b{w, z, {s.x, s.y, s.turn}, 0, s.culture, s.key};
    // The floor: the middle of nine samples of the actual ground (entrance ground for the delving hall).
    int samples[9], count = 0;
    bool water = false;
    for (int du = -12; du <= 12; du += 12)
        for (int dv = -10; dv <= 10; dv += 10) {
            const WardPoint q = b.f.at(du, dv);
            const int g = b.in(q) ? groundAt(w, z, q.u, q.v, &water) : -1;
            if (g < 0) return;
            samples[count++] = g;
        }
    std::sort(samples, samples + count);
    if (water || (s.kind == RuinSite && samples[8] - samples[0] > 7)) return;
    const int k = s.culture;
    if (k == Dwarven) {
        const WardPoint door = b.f.at(0, -11);
        b.floor = groundAt(w, z, door.u, door.v);
        if (b.floor < 0 || (s.kind == RuinSite && samples[0] < b.floor - 1)) return;
    } else b.floor = samples[4];
    // The site's own fields.
    z.m_ancientSite = s.kind << 8 | k << 4 | (s.piece + 1);
    z.m_ancientX = s.x; z.m_ancientY = s.y; z.m_ancientTurn = s.turn; z.m_ancientFloor = b.floor; z.m_ancientStep = 0;
    const int reach = k == Giants ? 14 : k == Celestial ? 12 : 11;
    const int front = k == Giants ? -13 : k == Dwarven ? -12 : -10, back = k == Giants ? 12 : k == Dwarven ? -9 : 10;
    // A ground footing for the visible courts; the delving hall only flattens its doorstep.
    b.level(-reach, reach, front, back, [&](int u, int v) {
        if (k == Engine) return std::abs(u) <= 10 && std::abs(v) <= 8 ? (u == 0 && v <= 1 ? int(Glow) : int(Stonework)) : int(Keep);
        if (k == Celestial) return u * u + v * v <= 110 ? int(Stonework) : int(Keep);
        if (k == Dwarven) return std::abs(u) <= 4 ? int(Stonework) : int(Keep);
        return int(Keep);
    });
    const int low = k == Dwarven ? -10 : 1, high = k == Giants ? 26 : k == Celestial ? 16 : 9;
    for (int u = -14; u <= 14; ++u)
        for (int v = -13; v <= 13; ++v)
            for (int h = low; h <= high; ++h) {
                const int fill = k == Engine ? engineRuin(u, v, h, s.key) : k == Giants ? giantRuin(u, v, h, s.key) :
                                 k == Celestial ? celestialRuin(u, v, h, s.key) : dwarvenRuin(u, v, h);
                b.put(u, v, h, fill);
            }
    // Inscription, relic and guardians.
    const int floorH = k == Dwarven ? -8 : k == Giants ? 13 : 1;
    if (k == Engine) { b.station(0, 7, 1, Inscription, StaticObjectStoneTable); b.relic(-5, 4, 2, s.piece); }
    else if (k == Giants) { b.station(0, 7, floorH, Inscription, StaticObjectStoneTable); b.relic(-7, 9, 1, s.piece); }
    else if (k == Celestial) { b.station(0, -5, 2, Inscription, StaticObjectStoneTable); b.relic(0, 4, 2, s.piece); }
    else {
        b.station(-6, 11, floorH, Inscription, StaticObjectStoneTable);
        b.relic(5, 11, floorH, s.piece);
        b.furnish(0, 8, floorH, StaticObjectAnvil);
        b.lamp(-7, 2, -8, false); b.lamp(7, 2, -8, false); b.lamp(-7, 11, -8, false); b.lamp(7, 11, -8, false);
    }
    if (k == Engine) { b.lamp(-9, -7, 1, true); b.lamp(9, 6, 1, true); }
    static const int races[] = {RaceGolem, RaceCyclops, RaceSpectrino, RaceEmberGolem};
    static const char *const names[] = {"Brass Sentinel", "Caern Watcher", "Meridian Shade", "Forge Warden"};
    const int gu[][2] = {{3, -3}, {-4, 9}, {4, -4}, {0, -3}}, gv[][2] = {{-4, -2}, {-12, -6}, {-6, -6}, {5, 9}};
    const int gh = k == Dwarven ? -8 : k == Celestial ? 2 : 1;
    b.guardian(gu[k][0], gv[k][0], gh, races[k], names[k], level, false);
    if (s.kind == KeystoneSite) b.guardian(gu[k][1], gv[k][1], gh, races[k], names[k], level, false);
}

// ------------------------------------------------------------------------------ the gate halls
struct GateRecord { int magic = 0x41474101, seated = 0, opened = 0, day = 0; };
std::string gateKey(int k) { return "nova/living-world/ancient-gates/v1/" + std::to_string(k); }
bool readGate(World &w, int k, GateRecord &out)
{
    out = GateRecord();
    if (w.m_client || !w.m_database.isOpen()) return false;
    BytesIO data;
    bool found = false;
    if (!w.m_database.readOptional(gateKey(k), data, found)) return false;
    if (!found) return true;
    if (data.size() != int(sizeof(GateRecord))) return false;
    GateRecord r;
    std::memcpy(&r, data.data(), sizeof(r));
    if (r.magic != GateRecord().magic || (r.seated & ~7) || r.opened < 0 || r.opened > 1) return false;
    out = r;
    return true;
}
bool writeGate(World &w, int k, const GateRecord &r)
{
    return w.m_database.isOpen() && w.m_database.write(gateKey(k), reinterpret_cast<const char *>(&r), int(sizeof(r)));
}
const Block &doorAir()
{
    static const Block air(Color(0, 0, 0), static_cast<unsigned char>(BlockAir | (1 << BlockFlagInterior)));
    return air;
}
Color socketColor(int k, bool lit) { return lit ? voices::palette[k][3] : voices::palette[k][1]; }

// What fills a gate cell (u, v, h above the floor).
int gateShell(int k, int u, int v, int h, bool opened, unsigned key)
{
    const int a = std::abs(u), H = GateHeight[k], dw = DoorHalf[k], dh = DoorHeight[k];
    // Forecourt fittings: the altar of three sockets (the sockets are laid apart) and the puzzle's marks.
    if (v == SocketV && a <= 3 && h <= 2) return h == 2 && a == 3 ? Gold : Stonework;
    if (v >= -8 && v <= -6 && a <= 22) {
        if (a <= dw && h >= 1 && h <= dh) return opened ? Hollow : (u == 0 || (h % 3 == 0 && a % 2 == 0) ? Gold :
                                                       (a <= 1 && std::abs(h - dh / 2) <= 1 ? Glow : Metal));
        if (a == dw + 1 && h <= dh + 1) return Gold; // the door's frame
        if (a <= dw + 1 && h == dh + 1) return Gold;
        int top = H;
        if (k == Celestial && a <= 8) top = H + (8 - a) / 2;
        if (k == Dwarven) top = H + (a % 4 < 2 ? 1 : 0);
        if (k == Giants && a >= 21) top = H - 4;
        if (k == Engine && a == 16) top = H + 5;
        if (h > top) return Keep;
        if (k == Engine) {
            if (a == 16 && h > H - 2) return h >= H + 4 ? Glow : Metal;
            if (a % 7 == 1 && a > dw + 1) return Metal;
            if (h % 6 == 0 || h == H) return Gold;
            const int d = u * u + (h - (dh + 4)) * (h - (dh + 4));
            if (d >= 6 && d <= 12) return Gold;
            if (d < 3) return Glow;
        } else if (k == Giants) {
            if (h == dh + 3 && a <= dw + 3) return Gold;
            if (a == dw + 2 && h <= dh + 2) return Stonework;
        } else if (k == Celestial) {
            if (a % 6 == 0 && a > dw + 1) return Metal;
            if (h == H - 2 && a % 3 == 0) return Glow;
            const int d = u * u + (h - dh) * (h - dh);
            if (d >= 25 && d <= 36 && h > dh) return Gold;
        } else {
            if (h == dh + 3) return Gold;
            if (a % 5 == 0 && a > dw + 1) return h == H - 1 ? Metal : Stonework;
        }
        return Stonework;
    }
    if (a > 20 || v < -5 || v > 26) return Keep;
    const bool interior = a <= 17 && v <= 23 && h >= 1 && h <= H - 4;
    if (!interior) {
        if (h > H) return k == Dwarven && h == H + 1 ? Turf : Keep;
        if (k == Celestial && h >= H - 3) { const int d = u * u + (v - 9) * (v - 9); if (d <= 36) return Open; }
        if (h == H - 3 && a <= 17 && v <= 23 && k == Engine && (u + v) % 6 == 0) return Glow;
        return Stonework;
    }
    // The halls.
    if (k == Engine) {
        const int cv = v - 12, d = u * u + cv * cv;
        if (a <= 1 && std::abs(cv) <= 1) return Metal;
        static const int heights[] = {5, 11, 16}, radii[] = {8, 6, 4};
        for (int i = 0; i < 3; ++i)
            if (h == heights[i]) {
                const int R = radii[i];
                if (d >= (R - 1) * (R - 1) && d <= R * R) return Gold;
                if (d <= R * R && (u == 0 || cv == 0)) return Metal;
                if (d > R * R && d <= (R + 1) * (R + 1) && (u + cv + 40) % 3 == 0) return Gold;
            }
        if (a == 17 && (v + 30) % 6 == 0 && h <= H - 6) return Glow;
        if (v == 21 && a <= 1 && h == 1) return Stonework;
    } else if (k == Giants) {
        if (v >= 11 && v <= 22 && a <= 9) {
            const int step = (v - 11) / 3;
            if (h <= 3 * (step + 1)) return h == 3 * (step + 1) && v == 11 + 3 * step ? Gold : Stonework;
        }
        if (v == 23 && a <= 9 && h <= 12) return Stonework;
        if (v == 23 && a <= 4 && h > 12 && h <= 24) return a == 4 || h == 24 ? Gold : Stonework; // the throne's back
        if (v == 22 && a <= 3 && h >= 13 && h <= 14) return Stonework;
        if (u >= 12 && u <= 13 && v >= 11 && v <= 22 && h <= v - 10) return Stonework; // a stair cut later, for people
        const int s = u + 6;
        if (std::abs(s) <= 3 && v >= 6 && v <= 10 && h <= 5) { // the sleeping king's skull
            const bool shell = std::abs(s) == 3 || v == 6 || v == 10 || h == 5 || h == 1;
            if (!shell || (v == 6 && h == 3 && std::abs(s) == 1)) return Hollow;
            return Bone;
        }
        if (s == 0 && v >= -2 && v <= 5 && h == 1) return Bone;
        if (v >= -1 && v <= 4 && (v + 10) % 2 == 0 && ((std::abs(s) == 4 && h <= 4) || (std::abs(s) <= 3 && h == 5))) return Bone;
        if (v == 3 && u >= -16 && u <= -11 && h == 1) return Bone;
        if (u == 16 && v == 4 && h <= 19) return h == 6 ? Gold : Metal; // a sword leaning on the wall
        if (u == 16 && h == 6 && v >= 2 && v <= 6) return Gold;
        if (u == 16 && v == 4 && h == 20) return Gold;
    } else if (k == Celestial) {
        const int cv = v - 9, d = u * u + cv * cv;
        if (!u && !cv && h <= 4) return Stonework;
        if (!cv) { const int e = u * u + (h - 10) * (h - 10); if (e >= 30 && e <= 42) return Gold; }
        if (!u) { const int e = cv * cv + (h - 10) * (h - 10); if (e >= 30 && e <= 42) return Metal; }
        if (h == 10 && d >= 30 && d <= 42) return Glow;
        if (d + (h - 10) * (h - 10) <= 2) return Glow;
        for (int i = 0; i < 9; ++i) {
            const unsigned g = wollay::landHash(key ^ 0x444f4d45u, i, 9);
            const int fu = int(g % 27u) - 13, fv = int((g >> 5) % 21u) - 1, fh = 6 + int((g >> 10) % 12u);
            const int fd = fu * fu + (fv - 9) * (fv - 9);
            if (fd < 60) continue;
            if (u == fu && v == fv && h == fh) return (g >> 14) % 3u == 0 ? Glow : Stonework;
        }
        if (v == 21 && a <= 1 && h == 1) return Gold;
        if (d <= 36 && h >= 1) return Open;
    } else {
        if (std::abs(u - 11) <= 1 || std::abs(u + 11) <= 1)
            for (int row : {-2, 4, 10, 16})
                if (std::abs(v - row) <= 1) return h == H - 5 ? Metal : Stonework;
        if (v >= 17 && v <= 22 && a <= 5 && h <= 3) return h == 3 && a <= 3 && v >= 18 && v <= 21 ? Glow : Stonework;
        if (v >= 19 && v <= 23 && a <= 4 && h >= 9) return Metal;
    }
    return Hollow;
}
int gateFloor(int k, int u, int v, unsigned key)
{
    const int a = std::abs(u);
    if (v < -8) { // forecourt
        if (k == Engine && a == 0 && v >= SocketV + 1) return Gold;
        if (k == Celestial && (u * u + (v + 17) * (v + 17) == 49 || u * u + (v + 17) * (v + 17) == 50)) return Gold;
        if (k == Dwarven && a == 5) return Metal;
        if ((u + 40) % 8 == 0 || (v + 40) % 8 == 0) return k == Giants ? Metal : Stonework;
        return Stonework;
    }
    if (k == Engine) { const int d = u * u + (v - 12) * (v - 12); if ((a == 0 && v < 10) || (d >= 100 && d <= 110)) return Glow; }
    if (k == Celestial) {
        const int d = u * u + (v - 9) * (v - 9);
        if ((d >= 60 && d <= 70) || (d >= 140 && d <= 155) || (a == 0 && v >= -4)) return Gold;
        for (int i = 0; i < 12; ++i) {
            const unsigned g = wollay::landHash(key ^ 0x53544152u, i, 12);
            if (u == int(g % 31u) - 15 && v == int((g >> 5) % 27u) - 4) return Glow;
        }
    }
    if (k == Dwarven) { if (a == 0 && v >= -5 && v <= 16) return Glow; if (a == 5) return Metal; }
    if (k == Giants && ((u + 40) % 8 == 0 || (v + 40) % 8 == 0)) return Metal;
    return Stonework;
}
void buildGate(World &w, Zone &z, const Site &s, int level)
{
    const int k = s.culture, H = GateHeight[k];
    Builder b{w, z, {s.x, s.y, s.turn}, 0, k, s.key};
    int samples[9], count = 0;
    for (int du = -20; du <= 20; du += 20)
        for (int dv = -20; dv <= 20; dv += 20) {
            const WardPoint q = b.f.at(du, dv);
            const int g = b.in(q) ? groundAt(w, z, q.u, q.v) : -1;
            samples[count++] = (std::max)(g, 4);
        }
    std::sort(samples, samples + count);
    const int ground = samples[4];
    b.floor = k == Dwarven ? ground - DwarvenSink : ground;
    GateRecord state;
    readGate(w, k, state);
    z.m_ancientSite = GateSite << 8 | k << 4;
    z.m_ancientX = s.x; z.m_ancientY = s.y; z.m_ancientTurn = s.turn; z.m_ancientFloor = b.floor; z.m_ancientStep = 0;
    // A star vault or a fallen-star barrow in the footprint gives way to the gate (it no longer turns).
    if (z.m_skyFeature.kind != sky::Site::None && std::abs(z.m_skyFeature.x - s.x) < 60 && std::abs(z.m_skyFeature.y - s.y) < 60) {
        z.m_skyCells.clear();
        z.m_skyFeature.kind = sky::Site::None;
    }
    auto pave = [&](int u, int v) { return gateFloor(k, u, v, s.key); };
    if (k != Dwarven) b.level(-24, 24, -25, 28, pave);
    else {
        // Only the sunken forecourt is dug out; the hall is cut into the hill by its own shell.
        b.level(-18, 18, -26, -9, pave);
        b.level(-20, 20, -8, 26, pave, false);
    }
    if (k == Dwarven) {
        // The sunken forecourt: retaining walls up to the land, and a broad stair down from it.
        for (int u = -24; u <= 24; ++u)
            for (int v = -42; v <= -9; ++v) {
                const int a = std::abs(u);
                for (int h = 1; h <= DwarvenSink + 3; ++h) {
                    if (v >= -26 && a <= 18) { b.put(u, v, h, Open); continue; }
                    if (v >= -26 && a <= 20) { b.put(u, v, h, h <= DwarvenSink + 1 ? Stonework : Keep); continue; }
                    if (v < -26 && a <= 3) {
                        const int step = DwarvenSink - (v + 41);
                        if (h < step) b.put(u, v, h, Stonework);
                        else if (h == step) b.put(u, v, h, Stonework);
                        else b.put(u, v, h, Open);
                        continue;
                    }
                    if (v < -26 && a <= 5 && h <= DwarvenSink + 1) { b.put(u, v, h, Stonework); continue; }
                    if (v == -27 && a <= 20 && h <= DwarvenSink + 1) b.put(u, v, h, Stonework);
                }
            }
    }
    for (int u = -24; u <= 24; ++u)
        for (int v = -25; v <= 28; ++v)
            for (int h = 1; h <= H + 6; ++h) {
                const int fill = gateShell(k, u, v, h, state.opened != 0, s.key);
                if (fill != Keep) b.put(u, v, h, fill);
            }
    // The three sockets of the altar.
    for (int p = 0; p < 3; ++p) {
        const bool lit = (state.seated >> p) & 1;
        b.color(-2 + 2 * p, SocketV, 3, socketColor(k, lit), lit ? 13 : BlockBuilding);
    }
    // Puzzle fittings: winding wheels behind the levers, knocking stones by the rune stones.
    for (int slot = 0; slot < 3; ++slot) {
        const WardPoint at = slotLocal(b.f, k, s.key, slot);
        const int id = slotIdentity(s.key, slot);
        if (k == Engine) {
            const int r = 2 + id;
            for (int du = -r - 1; du <= r + 1; ++du)
                for (int h = 1; h <= 2 * r + 3; ++h) {
                    const int d = du * du + (h - r - 2) * (h - r - 2);
                    const bool ring = d >= r * r - r && d <= r * r + r;
                    const bool tooth = d > r * r + r && d <= (r + 1) * (r + 1) + 1 && (du == 0 || h == r + 2 || std::abs(du) == std::abs(h - r - 2));
                    if (ring || tooth) b.put(at.u + du, at.v + 2, h, Gold);
                    else if (d <= 1) b.put(at.u + du, at.v + 2, h, Metal);
                }
            b.station(at.u, at.v, 1, PuzzleA + slot, StaticObjectLever);
        } else if (k == Giants) {
            const int e = 3 - id; // the great fist is the first
            for (int du = 0; du < e; ++du)
                for (int dv = 0; dv < e; ++dv)
                    for (int h = 1; h <= e; ++h) b.put(at.u + du - e / 2, at.v + 2 + dv, h, Stonework);
            b.station(at.u, at.v, 1, PuzzleA + slot, StaticObjectRuneStone);
        } else if (k == Celestial) {
            b.put(at.u, at.v, 0, Gold);
            b.station(at.u, at.v, 1, PuzzleA + slot, StaticObjectStoneTable);
        } else {
            b.put(at.u, at.v, 0, Metal);
            b.station(at.u, at.v, 1, PuzzleA + slot, StaticObjectAnvil);
        }
    }
    b.station(0, SealV, 1, Seal, StaticObjectStoneTable);
    b.station(-9, -11, 1, GateTablet, StaticObjectStoneTable);
    // The hall's furnishings.
    const int dais = k == Giants ? 13 : k == Dwarven ? 1 : 2;
    const int daisV = k == Giants ? 20 : k == Dwarven ? 14 : 21;
    b.station(0, daisV, dais, Reliquary, StaticObjectStoneTable);
    b.station(k == Giants ? -14 : -12, k == Giants ? 2 : 18, 1, HallTablet, StaticObjectStoneTable);
    if (k == Dwarven) for (int side : {-6, 6}) for (int dv : {6, 11}) b.furnish(side, dv, 1, StaticObjectAnvil);
    for (int side : {-15, 15}) {
        b.lamp(side, -3, 1, true);
        b.lamp(side, 21, 1, true);
        b.lamp(side + (side < 0 ? -2 : 2), -11, 1, true);
    }
    static const int races[] = {RaceGolem, RaceCyclops, RaceSpectrino, RaceEmberGolem};
    static const char *const names[] = {"Relay Warden", "Door Watcher", "Meridian Shade", "Forge Warden"};
    if (!state.opened)
        for (int side : {-10, 10}) b.guardian(side, -12, 1, races[k], names[k], level + 2, true);
}

// ------------------------------------------------------------------------------- host helpers
struct Lore { int magic = 0x41544c01; unsigned hoards = 0, myths = 0, spare = 0; };
bool loadLore(World &w, const std::string &key, Lore &out)
{
    out = Lore();
    BytesIO data;
    bool found = false;
    if (key.empty() || !w.m_database.readOptional(key, data, found)) return false;
    if (!found) return true;
    if (data.size() != int(sizeof(Lore))) return false;
    std::memcpy(&out, data.data(), sizeof(out));
    if (out.magic != Lore().magic) { out = Lore(); return false; }
    return true;
}
unsigned carriedPieces(const Creature &c, int k)
{
    unsigned mask = 0;
    for (const auto &tab : c.m_inventory.m_inventoryTabs)
        for (const auto &stack : tab)
            if (stack.quantity > 0 && relic(stack.item) && relicCulture(stack.item) == k) mask |= 1u << relicPiece(stack.item);
    return mask;
}
Frame frameOf(const Zone &z) { return {z.m_ancientX, z.m_ancientY, z.m_ancientTurn}; }
Point cell(const Zone &z, int u, int v, int h)
{
    const WardPoint q = frameOf(z).at(u, v);
    return voices::point(q, z.m_ancientFloor + h);
}
plasma::Vector<4, float> glowOf(int k, float alpha)
{
    const auto &c = voices::palette[k][3];
    return {c[0] / 255.f, c[1] / 255.f, c[2] / 255.f, alpha};
}
void record(World &w, Zone &z, int x, int y, int h, const Block &b, ServerUpdates &out)
{
    w.setBlock(x, y, h, b, &z);
    if (auto *f = w.getField(x, y, &z))
        if (h >= f->m_baseZ && h < f->m_baseZ + f->m_size) f->getMutableBlock(h - f->m_baseZ) = b;
    Zone::CubeChange change;
    change.day = -1; change.position = {x, y, h}; change.block = b;
    auto &all = z.m_blockChanges;
    auto it = std::find_if(all.begin(), all.end(), [&](const Zone::CubeChange &c) { return c.position == change.position; });
    if (it == all.end()) z.recordBlock(change);
    else *it = change;
    z.m_modified = true;
    out.blocks.push_back(change);
}
void lightSocket(World &w, Zone &z, int k, int piece, ServerUpdates &out)
{
    const WardPoint q = frameOf(z).at(-2 + 2 * piece, SocketV);
    const Color c = socketColor(k, true);
    record(w, z, q.u, q.v, z.m_ancientFloor + 3, Block(c, static_cast<unsigned char>(13)), out);
}
void openDoor(World &w, Zone &z, int k, ServerUpdates &out)
{
    const Frame f = frameOf(z);
    for (int u = -DoorHalf[k]; u <= DoorHalf[k]; ++u)
        for (int v = -8; v <= -6; ++v)
            for (int h = 1; h <= DoorHeight[k]; ++h) {
                const WardPoint q = f.at(u, v);
                if (voices::inside(z, q)) record(w, z, q.u, q.v, z.m_ancientFloor + h, doorAir(), out);
            }
    const Point door = cell(z, 0, -9, DoorHeight[k] / 2);
    voices::sound(out, door, SoundGate, .42f, .95f);
    voices::sound(out, door, SoundExplosion, .32f, .55f);
    voices::sound(out, cell(z, 0, 12, 4), SoundMagic0256, .55f, .6f);
    for (int h = 2; h <= DoorHeight[k]; h += 4) {
        voices::burst(out, cell(z, -DoorHalf[k], -9, h), {.62f, .58f, .52f, .8f}, 10);
        voices::burst(out, cell(z, DoorHalf[k], -9, h), {.62f, .58f, .52f, .8f}, 10);
    }
    voices::burst(out, door, glowOf(k, .95f), 24);
}
void resetLevers(Zone &z, int k, ServerUpdates &out)
{
    for (int i = 0; i < int(z.m_objects.size()); ++i) {
        auto &o = z.m_objects[i];
        const int role = o.unused38 & 255;
        if (!marked(o.unused38) || ((o.unused38 >> 8) & 7) != k || role < PuzzleA || role > PuzzleC || o.type != StaticObjectLever) continue;
        if (o.active == StaticObjectInactive) continue;
        o.active = StaticObjectInactive; o.transitionTime = 0;
        out.objects.push_back(ServerUpdates::ZoneObjectPacket(plasma::Vector<3, int>(z.m_position[0], z.m_position[1], i), o));
    }
}
bool night(const World &w)
{
    const int minute = w.m_time / 60000;
    return minute >= 18 * 60 || minute < 5 * 60;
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
    const int zx = z.m_position[0], zy = z.m_position[1];
    auto here = [&](const Site &s) { return s.kind != NoSite && s.x / BlocksPerZone == zx && s.y / BlocksPerZone == zy; };
    if (l) {
        for (int k = 0; k < 4; ++k) {
            if (here(l->gates[k])) { buildGate(w, z, l->gates[k], level); return; }
            for (const auto &stone : l->keystones[k]) if (here(stone)) { buildRuin(w, z, stone, level); return; }
        }
    }
    const Site s = ruinAt(w, z, l);
    if (s.kind == RuinSite) buildRuin(w, z, s, level);
}

void operate(World &w, Zone &z, Creature &player, const Interaction &use, ServerUpdates &out)
{
    if (w.m_client || !active(w) || player.m_entityData.hostilityType != HostilityPlayer || player.m_entityData.hp <= 0 ||
        use.position[2] < 0 || use.position[2] >= int(z.m_objects.size()) || z.m_ancientSite <= 0) return;
    auto &o = z.m_objects[use.position[2]];
    if (!marked(o.unused38) || plasma::Vector<3, float>(o.position - player.m_entityData.position).squaredLength() > 49.f) return;
    const int k = (o.unused38 >> 8) & 7, role = o.unused38 & 255;
    const int kind = (z.m_ancientSite >> 8) & 15;
    if (k > 3 || k != ((z.m_ancientSite >> 4) & 15)) return;
    ServerUpdates::ScarPassage e{};
    e.player = player.m_id; e.position = player.m_entityData.position; e.move = 0; e.layer = k;
    e.worldSeed = w.getSeed();
    const Layout *l = layout(w);
    const Site *gate = l && l->gates[k].kind == GateSite ? &l->gates[k] : nullptr;
    auto send = [&](int reply, int index, long long anchor) {
        e.reply = ReplyBase + reply; e.discoveries = unsigned(index); e.anchor = anchor;
        out.scarPassages.push_back(e);
    };
    if (role == Inscription) {
        if (kind != RuinSite && kind != KeystoneSite) return;
        const int piece = (z.m_ancientSite & 15) - 1;
        // A relic's myth, else the people's history; the carved arrow points at its gate (anchor bit 0).
        if (gate) e.position = Point(Fixed(gate->x) + .5f, Fixed(gate->y) + .5f, Fixed(z.m_ancientFloor));
        send(Read, piece >= 0 ? piece : 3, gate ? 1 : 0);
        voices::burst(out, o.position + Point(0, 0, Fixed(1.2f)), glowOf(k, .8f), 6);
        return;
    }
    if (kind != GateSite) return;
    GateRecord state;
    if (!readGate(w, k, state)) return;
    const Point at = o.position + Point(0, 0, Fixed(1));
    if (role == GateTablet) { send(Read, 4, state.seated | (state.opened << 3) | 16); return; }
    if (role == HallTablet) { send(Inner, 5, 0); return; }
    if (role == Reliquary) {
        if (!state.opened) return;
        const auto key = traveler::key("nova/living-world/ancients/v1/", use.homeOwner);
        Lore lore;
        if (key.empty() || !loadLore(w, key, lore)) return;
        if (lore.hoards & (1u << k)) { send(HoardTaken, k, 0); return; }
        lore.hoards |= 1u << k;
        if (!w.m_database.write(key, reinterpret_cast<const char *>(&lore), int(sizeof(lore)))) return;
        Item gift;
        gift.category = k == Giants || k == Dwarven ? ItemCategoryRing : ItemCategoryNeck;
        gift.id = 0;
        gift.material = k == Celestial || k == Dwarven ? ItemMaterialSilver : ItemMaterialGold;
        gift.rarity = 4;
        gift.level = short((std::max)(1, int(player.m_entityData.level)));
        gift.modifier = HoardMark | unsigned(k);
        std::set<Zone *> changed;
        w.dropReservedItem(gift, o.position + Point(0, 0, Fixed(1)), 0.f, 1.f, &changed, &player);
        for (auto *zone : changed) { zone->m_modified = true; out.items.emplace_back(*zone); }
        voices::burst(out, at, glowOf(k, .95f), 18);
        voices::sound(out, at, SoundMagic0256, .7f + .08f * k, .55f);
        send(Hoard, k, 0);
        return;
    }
    if (role == Seal) {
        if (state.opened) { send(Sockets, 0, state.seated | 8); return; }
        const unsigned fresh = carriedPieces(player, k) & ~unsigned(state.seated) & 7u;
        if (!fresh) { send(Sockets, 0, state.seated); return; }
        GateRecord next = state;
        next.seated |= int(fresh);
        next.day = w.m_day;
        if (!writeGate(w, k, next)) return;
        for (int p = 0; p < 3; ++p)
            if (fresh & (1u << p)) {
                lightSocket(w, z, k, p, out);
                voices::burst(out, cell(z, -2 + 2 * p, SocketV, 4), glowOf(k, .95f), 10);
            }
        voices::sound(out, at, SoundMagic02, .8f + .1f * float(next.seated == 7), .5f);
        if (next.seated == 7) voices::sound(out, cell(z, 0, -9, 6), SoundChannel2, .5f, .4f);
        e.discoveries = unsigned(next.seated);
        e.reply = ReplyBase + Seated; e.anchor = fresh;
        out.scarPassages.push_back(e);
        return;
    }
    if (role < PuzzleA || role > PuzzleC) return;
    const int slot = role - PuzzleA, id = slotIdentity(gate ? gate->key : 0u, slot);
    if (!gate) return;
    // Every station answers in its own voice, ready or not.
    static const int voicesOf[] = {SoundLever, SoundSlamGround, SoundMagic02, SoundSwordHit03};
    const float pitch[4][3] = {{1.15f, 1.f, .85f}, {.45f, .6f, .78f}, {.9f, 1.05f, 1.2f}, {.55f, .75f, .98f}};
    voices::sound(out, at, voicesOf[k], pitch[k][id], k == Giants ? .7f : .55f);
    if (state.opened) { send(Still, id, 0); return; }
    if (state.seated != 7) { send(Unready, id, 0); return; }
    if (k == Celestial && !night(w)) { send(Daylight, id, 0); return; }
    if (id != z.m_ancientStep) {
        z.m_ancientStep = id == 0 ? 1 : 0;
        if (k == Engine) resetLevers(z, k, out);
        if (id == 0) {
            if (k == Engine) { o.active = StaticObjectActive; o.transitionTime = 0;
                out.objects.push_back(ServerUpdates::ZoneObjectPacket(plasma::Vector<3, int>(z.m_position[0], z.m_position[1], use.position[2]), o)); }
            voices::burst(out, at, glowOf(k, .9f), 10);
            send(Step, id, 1);
            return;
        }
        voices::burst(out, at, {.42f, .43f, .38f, .8f}, 10);
        voices::sound(out, at, SoundBlock, .5f, .5f);
        send(Wrong, id, 0);
        return;
    }
    ++z.m_ancientStep;
    if (k == Engine) {
        o.active = StaticObjectActive; o.transitionTime = 0;
        out.objects.push_back(ServerUpdates::ZoneObjectPacket(plasma::Vector<3, int>(z.m_position[0], z.m_position[1], use.position[2]), o));
    }
    voices::burst(out, at, glowOf(k, .95f), 12 + 4 * z.m_ancientStep);
    if (z.m_ancientStep < 3) { send(Step, id, z.m_ancientStep); return; }
    GateRecord next = state;
    next.opened = 1;
    next.day = w.m_day;
    if (!writeGate(w, k, next)) { z.m_ancientStep = 0; return; }
    z.m_ancientStep = 0;
    openDoor(w, z, k, out);
    // The wardens of a sealed door have nothing left to guard; they stay where they stand.
    send(Opened, k, 0);
}

// ---------------------------------------------------------------------------------------- client
const wchar_t *label(int tag)
{
    const int k = (tag >> 8) & 3, role = tag & 255;
    static const wchar_t *const read[] = {L"Read the relay builders' inscription", L"Read the caern bearers' inscription",
                                          L"Read the astronomers' inscription", L"Read the sealwrights' inscription"};
    static const wchar_t *const tablets[] = {L"Read the tablet of the Sealed Relay", L"Read the tablet of the Caern-Kings' door",
                                             L"Read the tablet of the Meridian Gate", L"Read the tablet of the Deep Door"};
    static const wchar_t *const puzzles[] = {L"Pull the brass lever", L"Knock on the standing stone", L"Touch the star socket",
                                             L"Strike the anvil"};
    switch (role) {
    case Inscription: return read[k];
    case Seal: return L"Examine the altar of three sockets";
    case PuzzleA: case PuzzleB: case PuzzleC: return puzzles[k];
    case GateTablet: return tablets[k];
    case Reliquary: return L"Look on the dais";
    case HallTablet: return read[k];
    default: return L"Examine";
    }
}
const wchar_t *relicName(const Item &item)
{
    if (relic(item)) return pieceNames[relicCulture(item)][relicPiece(item)];
    if ((item.modifier & 0xffff0000u) == HoardMark && (item.modifier & 0xffffu) < 4u &&
        (item.category == ItemCategoryRing || item.category == ItemCategoryNeck))
        return hoardNames[item.modifier & 3u];
    return nullptr;
}
const char *relicModel(const Item &item)
{
    static const char *const models[4][3] = {
        {"zzzzzzzzzz-ancient-mainspring.cub", "zzzzzzzzzz-ancient-governor.cub", "zzzzzzzzzz-ancient-signal-lens.cub"},
        {"zzzzzzzzzz-ancient-knucklebone.cub", "zzzzzzzzzz-ancient-flood-tally.cub", "zzzzzzzzzz-ancient-ring-shard.cub"},
        {"zzzzzzzzzz-ancient-star-shard.cub", "zzzzzzzzzz-ancient-astrolabe.cub", "zzzzzzzzzz-ancient-sky-eye.cub"},
        {"zzzzzzzzzz-ancient-punch.cub", "zzzzzzzzzz-ancient-ember.cub", "zzzzzzzzzz-ancient-deep-key.cub"}};
    return relic(item) ? models[relicCulture(item)][relicPiece(item)] : nullptr;
}
std::wstring describe(int reply, int k, int index, long long anchor, const Point &from, const Point &to)
{
    k &= 3;
    const int east = int(to[0]) - int(from[0]), south = int(to[1]) - int(from[1]);
    auto pieces = [&](unsigned missing) {
        std::wstring list;
        int n = 0, total = 0;
        for (int p = 0; p < 3; ++p) total += (missing >> p) & 1;
        for (int p = 0; p < 3; ++p)
            if (missing & (1u << p)) {
                if (n) list += n + 1 == total ? L" and " : L", ";
                std::wstring name = pieceNames[k][p];
                name[0] = static_cast<wchar_t>(towlower(name[0]));
                list += (k == Giants && p == 2 ? L"the " : L"a ") + name;
                ++n;
            }
        return list;
    };
    switch (reply - ReplyBase) {
    case Read: {
        if (index < 0 || index >= Myths) return L"The words are worn away.";
        std::wstring text = myths[k][index];
        if (index == 4) {
            const unsigned seated = unsigned(anchor) & 7u;
            if (anchor & 8) text += std::wstring(L" Beside the words, the door is carved standing open.");
            else if (seated == 7) text += L" Above the words, three sockets are carved, all three filled.";
            else text += L" Above the words three sockets are carved, for " + pieces(7u) + L".";
            return text;
        }
        if (anchor & 1) text += L" Under the words is cut a great door, and an arrow pointing " + heading(east, south) + L".";
        return text;
    }
    case Seated: {
        const unsigned seated = unsigned(index) & 7u;
        const int lit = int(seated & 1) + int(seated >> 1 & 1) + int(seated >> 2 & 1);
        std::wstring text;
        for (int p = 0; p < 3; ++p)
            if (anchor & (1ll << p)) {
                std::wstring name = pieceNames[k][p];
                text += (text.empty() ? L"The " : L" The ") + std::wstring(1, static_cast<wchar_t>(towlower(name[0]))) + name.substr(1) +
                        L" settles into its socket and begins to glow.";
            }
        if (lit == 3) text += L" The third socket lights, and something in the stones ahead wakes and listens.";
        else text += L" " + std::to_wstring(lit) + L" of the three sockets are lit.";
        return text;
    }
    case Sockets: {
        const unsigned seated = unsigned(anchor) & 7u;
        if (anchor & 8) return L"The three sockets still glow. The door beyond them stands open.";
        if (seated == 7) return L"All three sockets glow. The door waits to be opened as its people opened it.";
        std::wstring text = L"Three sockets are cut into the altar";
        if (!seated) return text + L", empty: one for " + pieces(7u) + L".";
        return text + L". Still empty: the sockets for " + pieces(7u & ~seated) + L".";
    }
    case Unready: {
        static const wchar_t *const lines[] = {L"The lever is locked fast. The sockets on the altar are not all lit.",
            L"Your knock dies in the stone. The door is not listening yet.", L"The star socket is cold and dark.",
            L"The anvil rings, but the door does not answer yet."};
        return lines[k];
    }
    case Step: {
        static const wchar_t *const lines[] = {L"The lever drops, and its wheel turns, tooth by tooth.",
            L"The stone knocks back from deep inside the door.", L"The socket lights, faint as a star.",
            L"The note hangs in the air, and the door hums with it."};
        return lines[k];
    }
    case Wrong: {
        static const wchar_t *const lines[] = {L"The teeth slip. Every lever springs back.", L"The knock falls flat. The door forgets the others.",
            L"The lit sockets go out together.", L"The notes jar against each other and die away."};
        return lines[k];
    }
    case Opened: return std::wstring(L"With a long groan, ") + gateNames[k] + L" opens. Beyond it lies " + hallNames[k] + L".";
    case Still: return std::wstring(L"Nothing answers now. ") + gateNames[k] + L" stands open.";
    case Daylight: return L"The star socket is cold in daylight.";
    case Hoard: return std::wstring(L"On the dais lies the ") + hoardNames[k] + L", left for whoever opened the door.";
    case HoardTaken: return std::wstring(L"The dais is bare where the ") + hoardNames[k] + L" lay.";
    case Inner: return myths[k][5];
    default: return std::wstring();
    }
}
const char *chronicleRecord(int reply, int k, int index, int &layer, int &marks)
{
    layer = k & 3;
    marks = index;
    switch (reply - ReplyBase) {
    case Read: return index >= 0 && index < Myths ? "myth" : nullptr;
    case Inner: marks = 5; return "myth";
    case Opened: case Hoard: marks = 0; return "gatehall";
    default: return nullptr;
    }
}
bool takeSeated(Creature &player, int k, unsigned mask)
{
    bool taken = false;
    for (int p = 0; p < 3; ++p) {
        if (!(mask & (1u << p))) continue;
        bool done = false;
        for (auto &tab : player.m_inventory.m_inventoryTabs) {
            for (auto &stack : tab)
                if (stack.quantity > 0 && relic(stack.item) && relicCulture(stack.item) == k && relicPiece(stack.item) == p) {
                    stack.removeOne();
                    done = taken = true;
                    break;
                }
            if (done) break;
        }
    }
    return taken;
}
void signs(World &w, Creature &player, int ms, ServerUpdates &out)
{
    if (!active(w) || w.m_clock / 450 == (w.m_clock - ms) / 450) return;
    const unsigned tick = unsigned(w.m_clock / 450);
    const auto &pos = player.m_entityData.position;
    const int x = int(pos[0]), y = int(pos[1]);
    // A carried relic stirs as its bearer nears the gate of its people.
    const Layout *l = layout(w);
    if (l && tick % 3 == 0) {
        float best = 0.f;
        int culture = -1;
        for (int k = 0; k < 4; ++k) {
            const Site &g = l->gates[k];
            if (g.kind != GateSite || !carriedPieces(player, k)) continue;
            const float dx = float(g.x - x), dy = float(g.y - y), d = std::sqrt(dx * dx + dy * dy);
            const float strength = d < 900.f ? 1.f - d / 900.f : 0.f;
            if (strength > best) { best = strength; culture = k; }
        }
        if (culture >= 0 && int(tick / 3) % (1 + int((1.f - best) * 6.f)) == 0) {
            auto hand = pos;
            hand[2] += Fixed(1);
            voices::light(out, hand, {0, 0, .3f}, glowOf(culture, .85f), .05f + .08f * best, 1);
            if (best > .6f && tick % 12 == 0) voices::sound(out, hand, SoundChannel2, .6f + .3f * best, .05f + .05f * best);
        }
    }
    Zone *z = w.zone(x / BlocksPerZone, y / BlocksPerZone);
    if (!z || ((z->m_ancientSite >> 8) & 15) != GateSite) return;
    const int k = (z->m_ancientSite >> 4) & 3;
    const float gx = float(z->m_ancientX - x), gy = float(z->m_ancientY - y);
    if (gx * gx + gy * gy > 60.f * 60.f) return;
    const Frame f = frameOf(*z);
    int lit = 0;
    for (int p = 0; p < 3; ++p) {
        const WardPoint q = f.at(-2 + 2 * p, SocketV);
        if (w.getBlock(q.u, q.v, z->m_ancientFloor + 3, z).blockType() != 13) continue;
        ++lit;
        if ((tick + unsigned(p)) % 3 == 0) voices::light(out, cell(*z, -2 + 2 * p, SocketV, 4), {0, 0, .35f}, glowOf(k, .9f), .07f, 1);
    }
    const WardPoint door = f.at(0, -7);
    const bool open = w.getBlock(door.u, door.v, z->m_ancientFloor + 2, z).blockType() == BlockAir;
    if (open) {
        if (tick % 4 == 0) voices::light(out, cell(*z, int(tick % 7u) - 3, -9, 2 + int(tick % 5u)), {0, -.2f, .2f}, glowOf(k, .6f), .06f, 1);
        return;
    }
    // Once the altar is full the forecourt's three stations shimmer in turn, dimly.
    if (lit == 3 && tick % 5 == 0) {
        const int slot = int(tick / 5 % 3u);
        const Layout *lay = layout(w);
        const unsigned key = lay ? lay->gates[k].key : 0u;
        const WardPoint at = slotLocal(f, k, key, slot);
        voices::light(out, cell(*z, at.u, at.v, 2), {0, 0, .2f}, glowOf(k, .45f), .05f, 1);
    }
}
bool place(World &w, const Point &position, std::wstring &title, std::wstring &detail)
{
    if (!active(w)) return false;
    const int x = int(position[0]), y = int(position[1]);
    Zone *z = w.zone(x / BlocksPerZone, y / BlocksPerZone);
    if (!z || z->m_ancientSite <= 0) return false;
    const int kind = (z->m_ancientSite >> 8) & 15, k = (z->m_ancientSite >> 4) & 3;
    const WardPoint q = frameOf(*z).local(x - z->m_ancientX, y - z->m_ancientY);
    const int dz = int(position[2]) - z->m_ancientFloor;
    if (kind == RuinSite || kind == KeystoneSite) {
        if (std::abs(q.u) > 15 || std::abs(q.v) > 14 || dz < (k == Dwarven ? -11 : -3) || dz > 18) return false;
        title = ruinNames[k];
        detail = std::wstring(L"Ruin of the ") + peoples[k];
        return true;
    }
    if (kind != GateSite || std::abs(q.u) > 24 || q.v < (k == Dwarven ? -42 : -26) || q.v > 28 || dz < -3 || dz > GateHeight[k] + 8)
        return false;
    const bool hall = std::abs(q.u) <= 17 && q.v >= -5 && q.v <= 23 && dz >= 0 && dz <= GateHeight[k] - 3;
    title = hall ? hallNames[k] : gateNames[k];
    detail = hall ? gateNames[k] : std::wstring(L"Built by the ") + peoples[k];
    return true;
}
bool music(World &w, const Point &position, std::string &theme)
{
    if (!active(w)) return false;
    const int x = int(position[0]), y = int(position[1]);
    Zone *z = w.zone(x / BlocksPerZone, y / BlocksPerZone);
    if (!z || z->m_ancientSite <= 0) return false;
    const int kind = (z->m_ancientSite >> 8) & 15, k = (z->m_ancientSite >> 4) & 3;
    const WardPoint q = frameOf(*z).local(x - z->m_ancientX, y - z->m_ancientY);
    const int dz = int(position[2]) - z->m_ancientFloor;
    bool inside = false;
    if (kind == GateSite) inside = std::abs(q.u) <= 17 && q.v >= -4 && q.v <= 23 && dz >= 0 && dz <= GateHeight[k] - 3;
    else if (k == Dwarven) inside = std::abs(q.u) <= 9 && q.v >= 0 && q.v <= 13 && dz >= -9 && dz <= -2;
    if (!inside) return false;
    theme = themes[k];
    return true;
}
std::wstring hearsay(const World &w, int x, int y, unsigned key, unsigned turn)
{
    if (!active(w)) return std::wstring();
    const Layout *l = layout(w);
    if (!l) return std::wstring();
    const Site *best = nullptr;
    float bestD = 0.f;
    const bool askGate = ((key >> 3) + turn) % 3u != 1u;
    for (int k = 0; k < 4; ++k) {
        auto consider = [&](const Site &s, float reach) {
            if (s.kind == NoSite) return;
            const float dx = float(s.x - x), dy = float(s.y - y), d = dx * dx + dy * dy;
            if (d < 300.f * 300.f || d > reach * reach || (best && d >= bestD)) return;
            best = &s; bestD = d;
        };
        if (askGate) consider(l->gates[k], 6500.f);
        else for (const auto &s : l->keystones[k]) consider(s, 2800.f);
    }
    if (!best) return std::wstring();
    const int k = best->culture;
    const unsigned pick = (key >> 7) & 1u;
    static const wchar_t *const gateTold[4][2] = {
        {L"A drover swears there's a brass door set into a ruin ", L"My uncle found a wall of brass and wheels "},
        {L"Shepherds talk of a door in the hills ", L"There's a doorway out in the high country "},
        {L"My gran swore the stones float round an old dome ", L"Hunters saw a pale gate with a star cut over it "},
        {L"There's a stair going down into the ground ", L"Miners found a door of iron at the bottom of a pit "}};
    static const wchar_t *const gateTail[4][2] = {
        {L". Big as a barn, and it ticks when the wind's right.", L". Nobody could open it. Nobody's tried in years."},
        {L". Too tall for any people that ever lived, they say.", L". Bones by it the size of a cart, he said."},
        {L". She never said how she knew.", L". It shines a little on clear nights."},
        {L". Miners won't go near it. They say it hums.", L". Said it rang like a bell when they knocked."}};
    static const wchar_t *const ruinTold[4][2] = {
        {L"A tinker sold me a cog he dug up ", L"Folk find brass wheels in the dry ground "},
        {L"Someone found bones the size of a cart ", L"There's a stair built for giants "},
        {L"On clear nights there's a light over the hills ", L"There are stones that hang in the air "},
        {L"A prospector came back from the hills ", L"There's an old door cut into the ground "}};
    static const wchar_t *const ruinTail[4][2] = {
        {L". Said there were wheels taller than him out there.", L". Old work. Older than the road."},
        {L". Old bones. Older than the road.", L". Every step as tall as a man."},
        {L". Not a fire. Too steady.", L". My cousin threw a stone at one. It stayed put."},
        {L" with a hammer nobody could lift. Wouldn't say where he found it.", L". Steps going down into the dark."}};
    const int dx = best->x - x, dy = best->y - y;
    const auto &told = best->kind == GateSite ? gateTold : ruinTold;
    const auto &tail = best->kind == GateSite ? gateTail : ruinTail;
    return std::wstring(told[k][pick]) + heading(dx, dy) + tail[k][pick];
}

} } // namespace cube::ancients
