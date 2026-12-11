// Patch 740: the colosseum's bouts and duels, on the host (include/cube/ArenaGames.h says what they are and
// what travels; src/cube/ArenaView.inl is the traveler's screen). GrandLandmarks.inl lays the arena: the sand
// thirty across, a gate on each axis, the Arena Master in the front gate twenty-seven blocks from the sand's
// middle, the gladiators waiting along the wall.
//
//  * A sand is found from its Arena Master when a traveler comes near, and forgotten when he is gone.
//  * One bout or duel holds a sand at a time. A bout is called from the screen, begins when the traveler steps
//    onto the sand, and runs round by round: the foes come in by the far gate, already set on the traveler.
//    Beasts and pit fighters are summoned bodies (no loot, no experience: the purse is the pay). Champions are
//    named fighters who yield at the last blow and walk off. The Pit Champion is the great orc who waits at the
//    wall, if he is there: he walks out to his mark, fights, and goes back to his place.
//  * A duel is asked of another traveler in the colosseum, agreed on their screen, and begins after a count
//    once both stand on the sand. The first brought to the last blow yields; leaving the sand loses.
//  * A traveler's standing (the ladder, the day's Gauntlet, the season's tournament, the tallies) is kept in
//    the world's own database under the character's seal.
//
// Nothing else is saved: a bout cut short by the host closing is simply over.
#include "cube/ArenaGames.h"
#include "cube/World.h"
#include "cube/Zone.h"
#include "cube/Creature.h"
#include "cube/Spawn.h"
#include "cube/ServerUpdates.h"
#include "cube/Interaction.h"
#include "cube/Behavior.h"
#include "cube/CombatBehavior.h"
#include "cube/WalkPathBehavior.h"
#include "cube/SequentialBehavior.h"
#include "cube/LookAtPlayerBehavior.h"
#include "cube/SettlementVoices.h"
#include "cube/TravelerIdentity.h"
#include "cube/DropIdentity.h"
#include "cube/QuestScenarios.h"
#include "cube/BytesIO.h"
#include "cube/Block.h"
#include "cube/SoundIds.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace cube { namespace arena {
namespace {
using Point = plasma::Vector<3, Fixed>;
constexpr long long IdBase = 0x4147000000000000ll;   // runtime ids: IdBase | serial << 8 | member
constexpr int PitFighterKind = 10;                    // CityQuarters.inl Kind PitFighter
constexpr int MasterToCentre = 27;                    // GrandLandmarks.inl: the Arena Master stands at (0, 27)
constexpr int Tick = 2;                               // steps a second

class Still final : public Behavior {
public:
    Behavior *clone() override { return new Still(); }
    bool Update(Creature *c, World *, int, ServerUpdates *) override { c->m_entityData.acceleration = {0, 0, 0}; return true; }
};

enum Phase { Idle, Waiting, Fighting, Pause, DuelWaiting, DuelCount, DuelFight };
struct Walker { long long id = 0; Point to; int since = 0; bool leave = false; };
struct Kept { long long id = 0; Behavior *was = nullptr; Point home; };   // someone sent to the wall, as they were
struct Loan {   // the Pit Champion as he was, while he fights
    bool held = false;
    unsigned char hostility = 0; int level = 1, tag = 0;
    Creature::StatMultipliers multipliers; Item weapon; Point home;
};
struct Sand {
    long long master = 0;
    Point centre;                 // the sand's middle, at the height feet stand
    int bx = 0, by = 0;           // toward the front gate (where the Arena Master stands)
    int phase = Idle, ticks = 0, idle = 0;
    // A bout.
    long long player = 0;
    int trial = 0, rung = 0, round = 0, rounds = 0, level = 1, away = 0, bill = 0;
    std::vector<long long> foes;
    long long champion = 0;       // the named fighter of this round, if it has one
    Loan loan;
    // A challenge waiting for its answer, and a duel.
    long long asker = 0, target = 0; int askTicks = 0, stake = 0;
    long long a = 0, b = 0; int awayA = 0, awayB = 0;
    std::vector<Walker> walkers;  // gladiators going to the wall, a beaten champion going home
    std::vector<Kept> kept;       // the sand's own people while a bout holds it: they get their day back after
    int wallBack = 0, wallFront = 0;
};
std::map<long long, Sand> &sands() { static std::map<long long, Sand> all; return all; }
unsigned &serial() { static unsigned n = 0; return n; }

// ---- small things ------------------------------------------------------------------------------------------
float flat(const Point &p, const Point &q)
{
    const float dx = float(p[0] - q[0]), dy = float(p[1] - q[1]);
    return std::sqrt(dx * dx + dy * dy);
}
bool traveler(const Creature *p) { return p && p->m_entityData.hostilityType == HostilityPlayer && p->m_entityData.hp > 0.f; }
bool onSand(const Sand &s, const Creature &p)
{
    return flat(p.m_entityData.position, s.centre) <= SandRadius && std::fabs(float(p.m_entityData.position[2] - s.centre[2])) < 7.f;
}
bool inRing(const Sand &s, const Creature &p)
{
    return flat(p.m_entityData.position, s.centre) <= RingRadius && std::fabs(float(p.m_entityData.position[2] - s.centre[2])) < 12.f;
}
// A place in the arena's own frame: a across, b toward the front gate.
Point at(const Sand &s, float a, float b, float up = 0.f)
{
    const float ax = float(-s.by), ay = float(s.bx);
    return Point(s.centre[0] + Fixed(ax * a + float(s.bx) * b), s.centre[1] + Fixed(ay * a + float(s.by) * b), s.centre[2] + Fixed(up));
}
bool arenaMaster(const Creature &c)
{
    const int tag = c.m_entityData.questZone[2];
    return (tag & ~255) == settlement_voices::Tag && (tag & 255) == settlement_voices::Courtier &&
           !std::strncmp(c.m_entityData.name, "Arena Master", 15);
}
bool pitFighter(const Creature &c)
{
    const int tag = c.m_entityData.questZone[2];
    return (tag & ~255) == settlement_voices::Tag && (tag & 255) == PitFighterKind && c.m_entityData.hostilityType == HostilityFriendlyNpc;
}
Point placeOf(const Creature &c)
{
    const Point &o = c.m_entityData.origin;
    return int(o[0]) || int(o[1]) ? o : c.m_entityData.position;
}
long long keyOf(const Point &p) { return (static_cast<long long>(int(p[0])) << 32) | static_cast<long long>(unsigned(int(p[1]))); }
void sound(ServerUpdates &out, const Point &where, int id, float pitch, float volume)
{
    ServerUpdates::SoundPacket s; s.sound = id; s.position = plasma::Vector<3, float>(where); s.pitch = pitch; s.volume = volume;
    out.sounds.push_back(s);
}
void page(World &w, ServerUpdates &out, long long player, const Sand &s, int which, int move = 0, int layer = 0, long long anchor = 0,
          long long depth = 0, long long deepest = 0, unsigned discoveries = 0)
{
    ServerUpdates::ScarPassage e{};
    e.player = player; e.worldSeed = w.getSeed(); e.reply = Reply + which; e.deepest = deepest;
    e.position = s.centre; e.layer = layer; e.discoveries = discoveries; e.depth = depth; e.anchor = anchor; e.move = move;
    e.archiveDone = (s.bx > 0 ? 0 : s.bx < 0 ? 1 : s.by > 0 ? 2 : 3);
    out.scarPassages.push_back(e);
}
void walk(Creature &c, const Point &to, float radius)
{
    c.clearPath(); c.m_entityData.currentAbility = AbilityNone;
    delete c.m_behavior;
    auto *b = new WalkPathBehavior(radius);
    b->m_timer = 0; b->m_path.push_back(to);
    c.m_behavior = b;
}
void halt(Creature &c)
{
    c.clearPath(); c.m_entityData.acceleration = {0, 0, 0}; c.m_entityData.velocity = {0, 0, 0};
    delete c.m_behavior; c.m_behavior = new Still();
}
void fight(Creature &c, long long whom)
{
    c.clearPath();
    delete c.m_behavior;
    auto *b = new SequentialBehavior();
    b->m_behaviors.push_back(new CombatBehavior(40.f));
    b->m_behaviors.push_back(new LookAtPlayerBehavior());
    c.m_behavior = b;
    c.m_aggro[whom] = 3.f;
}

// ---- a traveler's standing ---------------------------------------------------------------------------------
struct Standing { int version = 1, ladder = 0, gauntletDay = -1, tourneySerial = -1, wins = 0, duelWins = 0, duelLosses = 0, spare = 0; };
std::map<std::string, Standing> &unsaved() { static std::map<std::string, Standing> all; return all; }
std::string standingKey(const Creature &p)
{
    std::string key = traveler::key("nova/arena/v1/", p.m_legacySeal.data());
    if (key.empty()) key = std::string("nova/arena/v1/name/") + std::string(p.m_entityData.name, strnlen(p.m_entityData.name, sizeof(p.m_entityData.name)));
    return key;
}
Standing standing(World &w, const Creature &p)
{
    Standing st;
    const std::string key = standingKey(p);
    if (w.m_database.isOpen()) {
        BytesIO bytes; bool found = false;
        if (w.m_database.readOptional(key, bytes, found) && found && bytes.size() == int(sizeof(st))) {
            std::memcpy(&st, bytes.data(), sizeof(st));
            if (st.version != 1 || st.ladder < 0 || st.ladder > Rungs) st = Standing{};
        }
        return st;
    }
    const auto kept = unsaved().find(key);
    return kept == unsaved().end() ? st : kept->second;
}
void keep(World &w, const Creature &p, const Standing &st)
{
    const std::string key = standingKey(p);
    if (w.m_database.isOpen()) w.m_database.write(key, reinterpret_cast<const char *>(&st), int(sizeof(st)));
    else { if (unsaved().size() > 256) unsaved().clear(); unsaved()[key] = st; }
}
void sendRecord(World &w, const Sand &s, const Creature &p, ServerUpdates &out)
{
    const Standing st = standing(w, p);
    const Calendar cal = calendar(unsigned(w.m_generationSeed), w.m_day);
    const bool busy = s.phase != Idle && s.player != p.m_id && s.a != p.m_id && s.b != p.m_id;
    const long long anchor = (st.ladder & 15) | (st.gauntletDay == w.m_day ? 16 : 0) | (st.tourneySerial == cal.serial ? 32 : 0) |
                             (cal.open ? 64 : 0) | (busy ? 128 : 0) | ((cal.season & 3) << 8) | ((cal.daysUntil & 7) << 10);
    const long long depth = static_cast<long long>(st.wins & 0xffff) | (static_cast<long long>(st.duelWins & 0xffff) << 16) |
                            (static_cast<long long>(st.duelLosses & 0xffff) << 32);
    page(w, out, p.m_id, s, Record, int(unsigned(w.m_day) % Bills), cal.serial, anchor, depth, s.master);
}

// ---- finding the sand --------------------------------------------------------------------------------------
bool sandAt(World &w, int x, int y, int z)
{
    return w.getBlock(x, y, z, static_cast<Zone *>(nullptr)).blockType() == BlockSand &&
           !w.getBlock(x, y, z + 1, static_cast<Zone *>(nullptr)).isSolid();
}
// The sand lies twenty-seven blocks from the Arena Master, on the side his gate opens to.
bool locate(World &w, const Creature &master, Sand &s)
{
    const Point m = placeOf(master);
    const int mx = int(m[0]), my = int(m[1]), mz = int(m[2]);
    static const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (const auto &d : dirs) {
        const int cx = mx + d[0] * MasterToCentre, cy = my + d[1] * MasterToCentre;
        if (!w.zone(cx / 256, cy / 256)) continue;
        for (int z = mz + 1; z >= mz - 4; --z) {
            if (!sandAt(w, cx, cy, z) || !sandAt(w, cx + 10, cy, z) || !sandAt(w, cx - 10, cy, z) || !sandAt(w, cx, cy + 10, z) ||
                !sandAt(w, cx, cy - 10, z)) continue;
            s = Sand{};
            s.master = master.m_id;
            s.centre = Point(Fixed(cx) + Fixed(.5f), Fixed(cy) + Fixed(.5f), Fixed(z + 1));
            s.bx = -d[0]; s.by = -d[1];
            return true;
        }
    }
    return false;
}
void discover(World &w, const std::list<Creature *> &players)
{
    auto &all = sands();
    for (auto &entry : w.m_creatures) {
        Creature *c = entry.second;
        if (!c || c->m_entityData.hp <= 0.f || !arenaMaster(*c)) continue;
        const long long key = keyOf(placeOf(*c));
        const auto known = all.find(key);
        if (known != all.end()) { known->second.master = c->m_id; continue; }
        bool close = false;
        for (auto *p : players) close = close || (traveler(p) && flat(p->m_entityData.position, c->m_entityData.position) < 90.f);
        if (!close) continue;
        Sand s;
        if (locate(w, *c, s)) all[key] = s;
    }
}
Sand *sandOf(World &w, const Creature &p, float reach = Colosseum + 20.f)
{
    for (auto &entry : sands()) if (flat(p.m_entityData.position, entry.second.centre) <= reach) return &entry.second;
    std::list<Creature *> one{const_cast<Creature *>(&p)};
    discover(w, one);
    for (auto &entry : sands()) if (flat(p.m_entityData.position, entry.second.centre) <= reach) return &entry.second;
    return nullptr;
}

// ---- the people of the sand --------------------------------------------------------------------------------
// While a bout holds the sand its own people stand at the wall: the gladiators who train there on the royal
// box's side, anyone else who has strolled in on the front gate's side. They are remembered as they were.
bool cityFolk(const Creature &c)
{
    return (c.m_entityData.questZone[2] & ~0xffff) == (settlement_voices::Tag & ~0xffff) && c.m_entityData.hostilityType == HostilityFriendlyNpc;
}
void keepAside(Sand &s, Creature &c)
{
    for (const auto &k : s.kept) if (k.id == c.m_id) return;
    Kept k; k.id = c.m_id; k.was = c.m_behavior ? c.m_behavior->clone() : nullptr; k.home = c.m_entityData.origin;
    s.kept.push_back(k);
}
void clearSand(World &w, Sand &s)
{
    static const float back[][2] = {{-9.5f, -9.5f}, {9.5f, -9.5f}, {-12.2f, -3.f}, {12.2f, -3.f}, {-6.5f, -11.8f}, {6.5f, -11.8f}};
    static const float front[][2] = {{-9.5f, 9.5f}, {9.5f, 9.5f}, {-12.2f, 3.f}, {12.2f, 3.f}, {-6.5f, 11.8f}, {6.5f, 11.8f}};
    for (auto &entry : w.m_creatures) {
        Creature *c = entry.second;
        if (!c || c->m_entityData.hp <= 0.f || !cityFolk(*c) || c->m_id == s.champion || c->m_id == s.master) continue;
        if (flat(c->m_entityData.position, s.centre) > SandRadius + 1.f ||
            std::fabs(float(c->m_entityData.position[2] - s.centre[2])) > 4.f) continue;
        bool known = false;
        for (const auto &k : s.kept) known = known || k.id == c->m_id;
        if (known) continue;
        const float *spot = pitFighter(*c) ? back[s.wallBack++ % 6] : front[s.wallFront++ % 6];
        Walker k; k.id = c->m_id; k.to = at(s, spot[0], spot[1]);
        keepAside(s, *c);
        c->m_entityData.origin = k.to;
        walk(*c, k.to, 1.3f);
        s.walkers.push_back(k);
    }
}
// The bout is over: everyone kept aside goes back to what they were doing.
void restore(World &w, Sand &s)
{
    for (Kept &k : s.kept) {
        Creature *c = w.creatureByID(k.id);
        if (c && c->m_entityData.hp > 0.f && c->m_entityData.hostilityType == HostilityFriendlyNpc && k.was) {
            c->clearPath(); c->m_entityData.currentAbility = AbilityNone;
            delete c->m_behavior; c->m_behavior = k.was; c->m_entityData.origin = k.home;
        } else delete k.was;
        for (size_t i = 0; i < s.walkers.size();)
            if (s.walkers[i].id == k.id && !s.walkers[i].leave) s.walkers.erase(s.walkers.begin() + static_cast<std::ptrdiff_t>(i)); else ++i;
    }
    s.kept.clear(); s.wallBack = s.wallFront = 0;
}
void tendWalkers(World &w, Sand &s)
{
    for (size_t i = 0; i < s.walkers.size();) {
        Walker &k = s.walkers[i];
        Creature *c = w.creatureByID(k.id);
        if (c && c->m_entityData.hp > 0.f && flat(c->m_entityData.position, k.to) > 2.2f && ++k.since < 16 * Tick) { ++i; continue; }
        if (c && c->m_entityData.hp > 0.f) { if (k.leave) c->m_despawnDistance = -20.f; else halt(*c); }
        s.walkers.erase(s.walkers.begin() + static_cast<std::ptrdiff_t>(i));
    }
}
Item weaponOf(int id, int level)
{
    Item it;
    it.category = ItemCategoryWeapon; it.id = static_cast<unsigned char>(id);
    it.material = static_cast<unsigned char>(id == WeaponBow || id == WeaponCrossbow || id == WeaponBoomerang || id == WeaponStaff || id == WeaponWand
                                                 ? ItemMaterialWood : ItemMaterialIron);
    it.level = static_cast<short>((std::max)(1, level)); it.rarity = 0; it.modifier = 0;
    return it;
}
// Someone the sand sends in: a body made here, hostile and set on the traveler. named: a champion (yields, keeps
// their name); otherwise a summoned body, which leaves no loot and gives no experience.
Creature *bring(World &w, Sand &s, int race, int classType, const char *name, int weapon, int offhand, float scale, float hp, float damage,
                const Point &feet, bool named)
{
    Spawn sp;
    sp.race = race; sp.level = (std::max)(1, s.level);
    sp.classType = static_cast<unsigned char>(classType);
    if (!named && classType == ClassNone && quests::usesWeapons(race)) sp.classType = (serial() & 1) ? ClassRanger : ClassWarrior;
    if (race == RaceWizard || race == RaceWitch || race == RaceLich) sp.classType = ClassMage;
    fillAppearance(sp.race, sp.appearance, nullptr);
    w.equip(&sp, false);
    const long long id = IdBase | (static_cast<long long>(++serial() & 0xffffffu) << 8);
    auto *c = new Creature(id); c->reset();
    auto &d = c->m_entityData;
    d.race = sp.race; d.classType = sp.classType; d.appearance = sp.appearance; d.equipment = sp.equipment; d.multipliers = sp.multipliers;
    if (weapon != 255) {
        d.equipment.weaponRight = weaponOf(weapon, sp.level);
        d.equipment.weaponLeft = offhand != 255 ? weaponOf(offhand, sp.level) : Item();
    }
    d.appearance.size *= scale; d.appearance.chestScale *= scale; d.appearance.headScale *= scale; d.appearance.feetScale *= scale;
    d.appearance.handsScale *= scale; d.appearance.tailScale *= scale; d.appearance.wingScale *= scale; d.appearance.shoulderModelScale *= scale;
    d.appearance.weaponScale *= scale;
    d.appearance.appearanceFlags &= ~(1 << AppearanceFlagTinted);   // natural coats
    if (!named) d.appearance.appearanceFlags |= (1 << AppearanceFlagSummoned);
    d.multipliers.hp *= hp; d.multipliers.damage *= damage;
    d.level = sp.level; d.hostilityType = HostilityEnemy; d.rarity = 0;
    d.questZone = {int(s.centre[0]), int(s.centre[1]), FoeTag | (named ? 2 : 1)};
    d.position = feet; d.position[2] += Fixed(d.appearance.size[2] * .5f + .05f); d.origin = at(s, 0.f, -6.f, d.appearance.size[2] * .5f);
    d.spawnSlot = {int(feet[0]) / 256, int(feet[1]) / 256, -2 - static_cast<int>((id ^ (id >> 30)) & 0x3fffffff)};
    if (name) strncpy_s(d.name, name, _TRUNCATE);
    d.hp = c->maxHP();
    c->m_despawnDistance = 120.f;
    fight(*c, s.player);
    w.m_creatures[id] = c;
    return c;
}
// A champion who has yielded, or whose bout is over: no longer anyone's enemy, and off the sand.
void standDown(World &w, Sand &s, long long id)
{
    Creature *c = w.creatureByID(id);
    setSpared(id, false);
    if (!c) return;
    auto &d = c->m_entityData;
    c->m_aggro.clear(); c->m_opponentId = 0;
    d.hostilityType = HostilityFriendlyNpc; d.stunTime = 0; d.currentAbility = AbilityNone;
    Walker k; k.id = id;
    if (s.loan.held && id == s.champion) {
        d.level = s.loan.level; d.multipliers = s.loan.multipliers; d.equipment.weaponRight = s.loan.weapon; d.questZone[2] = s.loan.tag;
        k.to = s.loan.home; d.origin = k.to;
        s.loan = Loan{};
    } else {
        k.to = at(s, 0.f, -24.f); k.leave = true;
    }
    d.hp = c->maxHP();
    walk(*c, k.to, 1.4f);
    s.walkers.push_back(k);
}
void dismiss(World &w, Sand &s)
{
    // The handlers take the beasts off at once: a foe still set on a traveler is never despawned, and one left
    // hostile went on to kill the traveler who had just yielded (first offscreen run of a lost bout).
    for (long long id : s.foes) {
        if (id == s.champion) continue;
        Creature *c = w.creatureByID(id);
        if (!c) continue;
        c->m_aggro.clear(); c->m_opponentId = 0;
        c->m_entityData.hostilityType = HostilityFriendlyNpc; c->m_entityData.currentAbility = AbilityNone;
        halt(*c);
        c->m_despawnDistance = -20.f;
    }
    if (s.champion) standDown(w, s, s.champion);
    s.foes.clear(); s.champion = 0;
    if (s.loan.held) s.loan = Loan{};
}
void release(World &w, Sand &s)
{
    dismiss(w, s);
    if (s.player) setSpared(s.player, false);
    if (s.a) { endDuel(s.a, s.b); setSpared(s.a, false); setSpared(s.b, false); }
    s.player = 0; s.a = s.b = 0; s.phase = Idle; s.ticks = 0; s.away = s.awayA = s.awayB = 0;
    restore(w, s);
}

// ---- a round -----------------------------------------------------------------------------------------------
struct Body { unsigned char race, count; float scale, hp, damage; };
// The Gauntlet's bills: five rounds each, the last the day's great beast.
const Body *billRound(int bill, int round, int &bodies)
{
    static const Body menagerie[5][2] = {
        {{RaceFireBeetle, 3, 1.f, 1.f, 1.f}, {0, 0, 0, 0, 0}},
        {{RaceCrocodile, 3, 1.f, 1.1f, 1.f}, {0, 0, 0, 0, 0}},
        {{RaceWerewolf, 2, 1.f, 1.3f, 1.05f}, {RaceBat, 2, 1.f, 1.f, 1.f}},
        {{RaceTroll, 1, 1.f, 1.5f, 1.1f}, {RaceCrocodile, 2, 1.f, 1.1f, 1.f}},
        {{RaceCyclops, 1, 1.1f, 2.4f, 1.15f}, {0, 0, 0, 0, 0}}};
    static const Body fighters[5][2] = {
        {{RaceGoblinMale, 2, 1.f, 1.f, 1.f}, {RaceGoblinFemale, 1, 1.f, 1.f, 1.f}},
        {{RaceLizardmanMale, 2, 1.f, 1.1f, 1.f}, {RaceLizardmanFemale, 1, 1.f, 1.1f, 1.f}},
        {{RaceOrcMale, 2, 1.f, 1.25f, 1.05f}, {RaceGoblinMale, 1, 1.f, 1.f, 1.f}},
        {{RaceDwarfMale, 2, 1.f, 1.35f, 1.1f}, {RaceOrcFemale, 2, 1.f, 1.2f, 1.05f}},
        {{RaceOgre, 1, 1.1f, 2.4f, 1.15f}, {RaceGoblinMale, 2, 1.f, 1.f, 1.f}}};
    static const Body restless[5][2] = {
        {{RaceSkeleton, 4, 1.f, .9f, 1.f}, {0, 0, 0, 0, 0}},
        {{RaceZombie, 3, 1.f, 1.2f, 1.f}, {0, 0, 0, 0, 0}},
        {{RaceUndeadMale, 2, 1.f, 1.2f, 1.05f}, {RaceSkeleton, 2, 1.f, .9f, 1.f}},
        {{RaceVampire, 2, 1.f, 1.4f, 1.1f}, {RaceBat, 2, 1.f, 1.f, 1.f}},
        {{RaceDarkTroll, 1, 1.1f, 2.4f, 1.15f}, {RaceSkeleton, 2, 1.f, .9f, 1.f}}};
    static const Body wildFolk[5][2] = {
        {{RaceGnobold, 3, 1.f, 1.f, 1.f}, {0, 0, 0, 0, 0}},
        {{RaceGnoll, 3, 1.f, 1.1f, 1.f}, {0, 0, 0, 0, 0}},
        {{RaceInsectoid, 3, 1.f, 1.2f, 1.05f}, {0, 0, 0, 0, 0}},
        {{RaceFrogmanMale, 2, 1.f, 1.3f, 1.1f}, {RaceLizardmanMale, 2, 1.f, 1.2f, 1.05f}},
        {{RaceSaurian, 1, 1.f, 2.2f, 1.15f}, {0, 0, 0, 0, 0}}};
    const Body (*bills[Bills])[2] = {menagerie, fighters, restless, wildFolk};
    const Body *row = bills[((bill % Bills) + Bills) % Bills][round < 0 ? 0 : round > 4 ? 4 : round];
    bodies = row[1].count ? 2 : 1;
    return row;
}
// The far gate's passage, where the foes come in from (five wide, from the wall's foot outward).
Point gateSpot(const Sand &s, int i)
{
    static const float across[] = {0.f, -1.4f, 1.4f, -.7f, .7f, 0.f};
    return at(s, across[i % 6], -(16.5f + 1.6f * float(i / 3) + (i % 3 ? .6f : 0.f)));
}
// The great beasts do not fit the passage (the first cyclops was pushed up onto the royal box): they step out
// at the gate's mouth, on the sand.
bool tall(int race)
{
    return race == RaceTroll || race == RaceDarkTroll || race == RaceCyclops || race == RaceOgre || race == RaceSaurian;
}
Point mouthSpot(const Sand &s, int i) { return at(s, float((i % 3) - 1) * 2.2f, -12.4f + 1.5f * float(i / 3)); }
const Fighter &fighterOf(const Sand &s, unsigned generationSeed, int day)
{
    if (s.trial == Champion) return champion(s.rung);
    const Calendar cal = calendar(generationSeed, day);
    int first = 0, second = 0; tourneyCard(unsigned(cal.serial), first, second);
    return s.round == 0 ? champion(first) : s.round == 1 ? champion(second) : finalist(cal.season);
}
// The great orc at the wall, borrowed for the ladder's last bout.
Creature *pitChampion(World &w, const Sand &s)
{
    for (auto &entry : w.m_creatures) {
        Creature *c = entry.second;
        if (c && c->m_entityData.hp > 0.f && pitFighter(*c) && !std::strncmp(c->m_entityData.name, "Pit Champion", 15) &&
            flat(c->m_entityData.position, s.centre) < RingRadius + 6.f) return c;
    }
    return nullptr;
}
void startRound(World &w, Sand &s, ServerUpdates &out)
{
    const long long lent = s.loan.held ? s.champion : 0;   // the Pit Champion, already walking to his mark
    s.foes.clear(); s.champion = 0;
    Creature *p = w.creatureByID(s.player);
    if (!p) return;
    if (s.trial == Gauntlet) {
        int bodies = 0; const Body *row = billRound(s.bill, s.round, bodies);
        int n = 0;
        for (int k = 0; k < bodies; ++k) for (int i = 0; i < row[k].count; ++i)
            if (Creature *c = bring(w, s, row[k].race, ClassNone, nullptr, 255, 255, row[k].scale, row[k].hp, row[k].damage, tall(row[k].race) ? mouthSpot(s, n++) : gateSpot(s, n++), false))
                s.foes.push_back(c->m_id);
    } else {
        const Fighter &f = fighterOf(s, unsigned(w.m_generationSeed), w.m_day);
        Creature *c = nullptr;
        if (lent && (c = w.creatureByID(lent)) != nullptr && c->m_entityData.hp > 0.f) {
            // The Pit Champion himself, at his mark: he turns on the traveler as he is, grown to the bout.
            auto &d = c->m_entityData;
            d.level = (std::max)(1, s.level);
            d.multipliers.hp *= f.hp; d.multipliers.damage *= f.damage;
            if (d.equipment.weaponRight.category != ItemCategoryWeapon) d.equipment.weaponRight = weaponOf(f.weapon, d.level);
            d.equipment.weaponRight.level = static_cast<short>(d.level);
            d.questZone[2] = FoeTag | 2; d.hostilityType = HostilityEnemy; d.hp = c->maxHP();
            fight(*c, s.player);
        } else {
            if (lent && w.creatureByID(lent)) { s.champion = lent; standDown(w, s, lent); s.champion = 0; }
            s.loan = Loan{};
            c = bring(w, s, f.race, f.classType, f.name, f.weapon, f.offhand, f.scale, f.hp, f.damage, gateSpot(s, 0), true);
        }
        if (c) { s.champion = c->m_id; s.foes.push_back(c->m_id); setSpared(c->m_id, true); }
    }
    sound(out, at(s, 0.f, -15.f, 2.f), SoundGate, 1.f, 1.f);
    page(w, out, s.player, s, Round, s.round + 1, s.rounds, s.round == 0 ? fee(s.trial, s.rung, s.level) : 0, s.bill, s.champion);
    s.phase = Fighting; s.ticks = 0; s.away = 0;
}

// ---- the purse ---------------------------------------------------------------------------------------------
void lay(World &w, const Item &item, const Point &where, const Creature &owner, ServerUpdates &out)
{
    std::set<Zone *> changed;
    w.dropReservedItem(item, where, 0.f, 1.f, &changed, &owner);
    for (Zone *z : changed) {
        if (!z->m_items.empty() && z->m_items.back().reservedId == owner.m_id) z->m_items.back().reservationMs = 240000;
        z->m_modified = true; out.items.emplace_back(*z);
    }
}
void layCoins(World &w, const Sand &s, int copper, const Creature &owner, ServerUpdates &out)
{
    const int amounts[3] = {copper / 10000, copper / 100 % 100, copper % 100};
    const int metals[3] = {ItemMaterialGold, ItemMaterialSilver, ItemMaterialCopper};
    for (int i = 0; i < 3; ++i) {
        int left = amounts[i], pile = 0;
        while (left > 0 && pile < 4) {   // a few piles of each metal, so a rich purse looks like one
            const int take = i == 0 && amounts[i] >= 4 ? (pile == 3 ? left : (std::max)(1, amounts[i] / 4)) : left;
            Item coin; coin.category = ItemCategoryCoin; coin.id = CoinCoin; coin.material = static_cast<unsigned char>(metals[i]);
            coin.level = static_cast<short>((std::min)(take, left));
            lay(w, coin, at(s, -1.6f + 1.6f * float(i) + .5f * float(pile), .8f - .7f * float(pile), .4f), owner, out);
            left -= (std::min)(take, left); ++pile;
        }
    }
}
// A prize of the winner's own calling: a weapon they can use, or a ring or an amulet.
Item prize(const Creature &p, int rarity, unsigned key)
{
    static const unsigned char warrior[] = {WeaponSword, WeaponAxe, WeaponMace, WeaponGreatsword, WeaponGreataxe, WeaponGreatmace, WeaponShield};
    static const unsigned char ranger[] = {WeaponBow, WeaponCrossbow, WeaponBoomerang};
    static const unsigned char mage[] = {WeaponStaff, WeaponWand};
    static const unsigned char rogue[] = {WeaponDagger, WeaponFist, WeaponLongsword};
    Item it;
    const int level = (std::max)(1, int(p.m_entityData.level));
    if (key % 10u < 7u) {
        const unsigned char *list = warrior; unsigned n = sizeof(warrior);
        switch (p.m_entityData.classType) {
        case ClassRanger: list = ranger; n = sizeof(ranger); break;
        case ClassMage: list = mage; n = sizeof(mage); break;
        case ClassRogue: list = rogue; n = sizeof(rogue); break;
        default: break;
        }
        it = weaponOf(list[(key >> 4) % n], level);
    } else {
        it.category = static_cast<unsigned char>((key >> 4) & 1u ? ItemCategoryRing : ItemCategoryNeck); it.id = 0;
        it.material = static_cast<unsigned char>((key >> 5) & 1u ? ItemMaterialGold : ItemMaterialSilver);
        it.level = static_cast<short>(level);
    }
    it.rarity = static_cast<unsigned char>(rarity); it.modifier = key % 9973u; it.flags = 0;
    return it;
}
void tell(World &w, const Sand &s, const std::list<Creature *> &players, ServerUpdates &out, int news, long long who, long long about,
          long long skipA = 0, long long skipB = 0)
{
    for (auto *q : players)
        if (traveler(q) && q->m_id != skipA && q->m_id != skipB && flat(q->m_entityData.position, s.centre) <= Colosseum)
            page(w, out, q->m_id, s, Notice, news, 0, about, 0, who);
}
void win(World &w, Sand &s, const std::list<Creature *> &players, ServerUpdates &out)
{
    Creature *p = w.creatureByID(s.player);
    if (!p) { release(w, s); return; }
    Standing st = standing(w, *p);
    const Calendar cal = calendar(unsigned(w.m_generationSeed), w.m_day);
    const bool again = s.trial == Gauntlet ? st.gauntletDay == w.m_day : s.trial == Champion ? s.rung < st.ladder : false;
    const int coins = purse(s.trial, s.rung, s.level, again);
    const unsigned key = unsigned(w.getSeed()) * 2654435761u ^ (unsigned(p->m_id) * 40503u) ^ (unsigned(w.m_day) * 9176u) ^ (++serial() * 7919u);
    int rarity = -1;
    if (s.trial == Champion && !again) rarity = s.rung >= Rungs - 1 ? ItemRarityYellow : s.rung >= 2 ? ItemRarityPurple : ItemRarityBlue;
    else if (s.trial == Tourney) rarity = ItemRarityYellow;
    else if (s.trial == Gauntlet && !again && (key >> 11) % 4u == 0) rarity = ItemRarityBlue;
    layCoins(w, s, coins, *p, out);
    if (rarity >= 0) lay(w, prize(*p, rarity, key), at(s, 0.f, -1.2f, .4f), *p, out);
    ++st.wins;
    if (s.trial == Gauntlet) st.gauntletDay = w.m_day;
    else if (s.trial == Champion) st.ladder = (std::min)(Rungs, (std::max)(st.ladder, s.rung + 1));
    else st.tourneySerial = cal.serial;
    keep(w, *p, st);
    sound(out, s.centre, SoundMissionComplete, 1.f, 1.f);
    page(w, out, s.player, s, Won, s.trial, s.rung, coins, rarity + 1, 0, unsigned(st.ladder));
    tell(w, s, players, out, s.trial == Gauntlet ? NewsBout : s.trial == Champion ? NewsChampion : NewsTourney, s.player, s.rung, s.player);
    const long long who = s.player;
    release(w, s);
    if (Creature *again_ = w.creatureByID(who)) sendRecord(w, s, *again_, out);
}
void lose(World &w, Sand &s, int reason, ServerUpdates &out)
{
    const long long who = s.player;
    page(w, out, who, s, Lost, reason, s.trial);
    sound(out, s.centre, SoundDestroy2, .8f, .7f);
    release(w, s);
    if (Creature *p = w.creatureByID(who)) sendRecord(w, s, *p, out);
}
void endDuelWith(World &w, Sand &s, long long winner, const std::list<Creature *> &players, ServerUpdates &out)
{
    const long long a = s.a, b = s.b;
    for (long long id : {a, b}) {
        const long long other = id == a ? b : a;
        const int result = !winner ? 3 : winner == id ? 1 : 2;
        page(w, out, id, s, DuelOver, result, 0, result == 1 ? 2ll * s.stake : result == 3 ? s.stake : 0, 0, other);
        if (Creature *c = w.creatureByID(id)) {
            Standing st = standing(w, *c);
            if (result == 1) ++st.duelWins; else if (result == 2) ++st.duelLosses;
            if (result != 3) keep(w, *c, st);
        }
    }
    sound(out, s.centre, SoundMissionComplete, 1.1f, .9f);
    if (winner) tell(w, s, players, out, NewsDuel, winner, winner == a ? b : a, a, b);
    release(w, s);
    for (long long id : {a, b}) if (Creature *c = w.creatureByID(id)) sendRecord(w, s, *c, out);
}
void callOff(World &w, Sand &s, ServerUpdates &out)
{
    page(w, out, s.a, s, Declined, 2, 0, 0, 0, s.b);
    page(w, out, s.b, s, Declined, 2, 0, 0, 0, s.a);
    release(w, s);
}

// ---- every half second ---------------------------------------------------------------------------------------
void tend(World &w, Sand &s, const std::list<Creature *> &players, ServerUpdates &out)
{
    tendWalkers(w, s);
    if (s.phase != Idle && s.ticks % 4 == 1) clearSand(w, s);   // nobody strolls into a bout
    if (s.asker) {
        Creature *from = w.creatureByID(s.asker), *to = w.creatureByID(s.target);
        if (!traveler(from) || !traveler(to) || ++s.askTicks > 25 * Tick || s.phase != Idle) {
            if (from) page(w, out, s.asker, s, Declined, 1, 0, 0, 0, s.target);
            if (to) page(w, out, s.target, s, Declined, 3, 0, 0, 0, s.asker);
            s.asker = s.target = 0;
        }
    }
    switch (s.phase) {
    case Waiting: {
        Creature *p = w.creatureByID(s.player);
        if (!traveler(p) || flat(p->m_entityData.position, s.centre) > Colosseum + 20.f || ++s.ticks > 45 * Tick) {
            if (p) page(w, out, s.player, s, Refused, Away);
            release(w, s);
            break;
        }
        if (!onSand(s, *p)) break;
        s.round = 0;
        setSpared(s.player, true);
        startRound(w, s, out);
        break;
    }
    case Fighting: case Pause: {
        Creature *p = w.creatureByID(s.player);
        if (!p || p->m_entityData.hostilityType != HostilityPlayer) { lose(w, s, Gone, out); break; }
        if (takeFallen(s.player) || p->m_entityData.hp <= 0.f) { lose(w, s, Fell, out); break; }
        if (!inRing(s, *p)) { if (++s.away > 4 * Tick) { lose(w, s, LeftSand, out); break; } } else s.away = 0;
        if (s.phase == Pause) {
            if (++s.ticks >= 6 * Tick) { ++s.round; startRound(w, s, out); }
            break;
        }
        if (++s.ticks > 300 * Tick) { lose(w, s, TimeUp, out); break; }
        for (size_t i = 0; i < s.foes.size();) {
            Creature *c = w.creatureByID(s.foes[i]);
            bool down = !c || c->m_entityData.hp <= 0.f;
            if (!down && s.foes[i] == s.champion && takeFallen(s.champion)) {
                page(w, out, s.player, s, Notice, NewsYield, 0, 0, 0, s.champion);
                standDown(w, s, s.champion);
                s.champion = 0; down = true;
            }
            if (down) { s.foes.erase(s.foes.begin() + static_cast<std::ptrdiff_t>(i)); continue; }
            // Anyone who has not found the way in by now is set on the sand, and nobody forgets the traveler.
            if (s.ticks == 9 * Tick && (flat(c->m_entityData.position, s.centre) > SandRadius + 1.5f ||
                                       std::fabs(float(c->m_entityData.position[2] - s.centre[2])) > 6.f)) {
                c->m_entityData.position = at(s, float(int(i) % 3 - 1) * 2.f, -9.f, c->m_entityData.appearance.size[2] * .5f + .05f);
                c->clearPath();
            }
            if (c->m_aggro[s.player] < 1.f) c->m_aggro[s.player] = 3.f;
            ++i;
        }
        if (!s.foes.empty()) break;
        if (s.round + 1 < s.rounds) {
            s.phase = Pause; s.ticks = 0;
            page(w, out, s.player, s, Breather, s.round + 1, s.rounds);
            sound(out, s.centre, SoundLevelUp2, 1.15f, .6f);
        } else win(w, s, players, out);
        break;
    }
    case DuelWaiting: case DuelCount: {
        Creature *a = w.creatureByID(s.a), *b = w.creatureByID(s.b);
        if (!traveler(a) || !traveler(b) || flat(a->m_entityData.position, s.centre) > Colosseum + 20.f ||
            flat(b->m_entityData.position, s.centre) > Colosseum + 20.f) { callOff(w, s, out); break; }
        const bool both = onSand(s, *a) && onSand(s, *b);
        if (s.phase == DuelWaiting) {
            if (++s.ticks > 60 * Tick) { callOff(w, s, out); break; }
            if (!both) break;
            s.phase = DuelCount; s.ticks = 0;
            for (long long id : {s.a, s.b}) page(w, out, id, s, Count, 3);
            break;
        }
        if (!both && (!inRing(s, *a) || !inRing(s, *b))) { s.phase = DuelWaiting; s.ticks = 0; break; }
        ++s.ticks;
        if (s.ticks == 1 * Tick || s.ticks == 2 * Tick) for (long long id : {s.a, s.b}) page(w, out, id, s, Count, s.ticks == Tick ? 2 : 1);
        if (s.ticks < 3 * Tick) break;
        setDuel(s.a, s.b); setSpared(s.a, true); setSpared(s.b, true);
        page(w, out, s.a, s, DuelBegin, 0, 0, s.stake, 0, s.b);
        page(w, out, s.b, s, DuelBegin, 0, 0, s.stake, 0, s.a);
        sound(out, s.centre, SoundGate, 1.2f, 1.f);
        s.phase = DuelFight; s.ticks = 0; s.awayA = s.awayB = 0;
        break;
    }
    case DuelFight: {
        Creature *a = w.creatureByID(s.a), *b = w.creatureByID(s.b);
        const bool goneA = !a || a->m_entityData.hostilityType != HostilityPlayer || a->m_entityData.hp <= 0.f;
        const bool goneB = !b || b->m_entityData.hostilityType != HostilityPlayer || b->m_entityData.hp <= 0.f;
        if (goneA || goneB) { endDuelWith(w, s, goneA && goneB ? 0 : goneA ? s.b : s.a, players, out); break; }
        if (takeFallen(s.a)) { endDuelWith(w, s, s.b, players, out); break; }
        if (takeFallen(s.b)) { endDuelWith(w, s, s.a, players, out); break; }
        s.awayA = inRing(s, *a) ? 0 : s.awayA + 1; s.awayB = inRing(s, *b) ? 0 : s.awayB + 1;
        if (s.awayA > 4 * Tick) { endDuelWith(w, s, s.b, players, out); break; }
        if (s.awayB > 4 * Tick) { endDuelWith(w, s, s.a, players, out); break; }
        if (++s.ticks > 300 * Tick) endDuelWith(w, s, 0, players, out);
        break;
    }
    default: break;
    }
}
} // namespace

void forget()
{
    for (auto &entry : sands()) for (Kept &k : entry.second.kept) delete k.was;
    sands().clear();
    Table &t = table(); std::lock_guard<std::mutex> hold(t.lock);
    t.duel.clear(); t.spared.clear(); t.fallen.clear(); recount(t);
}

void step(World &w, const std::list<Creature *> &players, ServerUpdates &out)
{
    if (w.m_client) return;
    static unsigned beat = 0; ++beat;
    auto &all = sands();
    if (beat % 4 == 0) discover(w, players);
    for (auto it = all.begin(); it != all.end();) {
        Sand &s = it->second;
        tend(w, s, players, out);
        // A sand nobody is near is forgotten, with whatever was on it.
        bool close = false;
        for (auto *p : players) close = close || (p && flat(p->m_entityData.position, s.centre) < 160.f);
        s.idle = close ? 0 : s.idle + 1;
        if (s.idle > 20 * Tick) { release(w, s); it = all.erase(it); } else ++it;
    }
}

bool menu(World &w, Creature &p, const Interaction &in, ServerUpdates &out)
{
    if ((in.homeRevision & 0xffff0000) != MenuCode) return false;
    if (w.m_client || p.m_entityData.hostilityType != HostilityPlayer) return true;
    const int action = (in.homeRevision >> 8) & 255, arg = in.homeRevision & 255;
    Sand *found = sandOf(w, p);
    if (!found) return true;
    Sand &s = *found;
    switch (action) {
    case Ask: sendRecord(w, s, p, out); break;
    case Enter: {
        if (p.m_entityData.hp <= 0.f) break;
        if (s.phase != Idle || s.asker) { page(w, out, p.m_id, s, Refused, Busy); sendRecord(w, s, p, out); break; }
        Creature *master = w.creatureByID(s.master);
        if (!master || flat(p.m_entityData.position, master->m_entityData.position) > 24.f) { page(w, out, p.m_id, s, Refused, Away); break; }
        const Standing st = standing(w, p);
        const Calendar cal = calendar(unsigned(w.m_generationSeed), w.m_day);
        const int trial = arg < TrialCount ? arg : Gauntlet;
        if (trial == Tourney && !cal.open) { page(w, out, p.m_id, s, Refused, Shut); break; }
        if (trial == Tourney && st.tourneySerial == cal.serial) { page(w, out, p.m_id, s, Refused, Done); break; }
        s.player = p.m_id; s.trial = trial; s.level = (std::max)(1, int(p.m_entityData.level));
        s.rung = trial == Champion ? (std::min)(st.ladder, Rungs - 1) : 0;
        s.rounds = trial == Gauntlet ? GauntletRounds : trial == Tourney ? TourneyRounds : 1;
        s.bill = int(unsigned(w.m_day) % Bills);
        s.round = 0; s.ticks = 0; s.away = 0; s.phase = Waiting; s.champion = 0; s.loan = Loan{};
        if (trial == Champion && s.rung == Rungs - 1) {
            if (Creature *orc = pitChampion(w, s)) {
                auto &d = orc->m_entityData;
                s.loan.held = true; s.loan.hostility = d.hostilityType; s.loan.level = d.level; s.loan.tag = d.questZone[2];
                s.loan.multipliers = d.multipliers; s.loan.weapon = d.equipment.weaponRight; s.loan.home = placeOf(*orc);
                s.champion = orc->m_id;
                keepAside(s, *orc);
                for (size_t i = 0; i < s.walkers.size(); ++i) if (s.walkers[i].id == orc->m_id) { s.walkers.erase(s.walkers.begin() + static_cast<std::ptrdiff_t>(i)); break; }
                const Point mark = at(s, 0.f, -8.f);
                d.origin = mark;
                walk(*orc, mark, 1.4f);
            }
        }
        clearSand(w, s);
        page(w, out, p.m_id, s, Called, trial, s.rung, fee(trial, s.rung, s.level), s.bill);
        break;
    }
    case Challenge: {
        if (p.m_entityData.hp <= 0.f) break;
        const long long whom = (static_cast<long long>(in.position[1]) << 32) | static_cast<long long>(unsigned(in.position[0]));
        Creature *other = w.creatureByID(whom);
        if (s.phase != Idle || s.asker) { page(w, out, p.m_id, s, Refused, Busy); break; }
        if (!traveler(other) || other == &p || flat(other->m_entityData.position, s.centre) > Colosseum ||
            flat(p.m_entityData.position, s.centre) > Colosseum) { page(w, out, p.m_id, s, Refused, Away); break; }
        s.asker = p.m_id; s.target = whom; s.askTicks = 0; s.stake = stake(arg);
        page(w, out, whom, s, Asked, 0, 0, s.stake, 0, p.m_id);
        page(w, out, p.m_id, s, Sent, 0, 0, s.stake, 0, whom);
        break;
    }
    case Answer: {
        if (!s.asker || s.target != p.m_id || s.phase != Idle) break;
        const long long from = s.asker;
        s.asker = s.target = 0;
        if (!arg || !traveler(w.creatureByID(from)) || p.m_entityData.hp <= 0.f) { page(w, out, from, s, Declined, 1, 0, 0, 0, p.m_id); break; }
        s.a = from; s.b = p.m_id; s.phase = DuelWaiting; s.ticks = 0;
        clearSand(w, s);
        page(w, out, s.a, s, DuelCalled, 0, 0, s.stake, 0, s.b);
        page(w, out, s.b, s, DuelCalled, 0, 0, s.stake, 0, s.a);
        break;
    }
    case Yield: {
        if ((s.phase == Fighting || s.phase == Pause) && s.player == p.m_id) lose(w, s, Fell, out);
        else if (s.phase == DuelFight && (s.a == p.m_id || s.b == p.m_id)) {
            std::list<Creature *> near_;
            for (auto &entry : w.m_creatures) if (entry.second && entry.second->m_entityData.hostilityType == HostilityPlayer) near_.push_back(entry.second);
            endDuelWith(w, s, s.a == p.m_id ? s.b : s.a, near_, out);
        }
        break;
    }
    case Withdraw: {
        if (s.phase == Waiting && s.player == p.m_id) { page(w, out, p.m_id, s, Refused, Away); release(w, s); }
        else if (s.asker == p.m_id) { page(w, out, s.target, s, Declined, 3, 0, 0, 0, p.m_id); s.asker = s.target = 0; }
        else if ((s.phase == DuelWaiting || s.phase == DuelCount) && (s.a == p.m_id || s.b == p.m_id)) callOff(w, s, out);
        break;
    }
    default: break;
    }
    return true;
}
}}
