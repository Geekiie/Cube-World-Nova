#pragma once
// Patch 740 (the player, 2026-12-10, on the grand capitals' colosseum: "Are you able to do anything in it? Or is it
// just aesthetics?" and "make it so you can make challenges for other players in multiplayer to fight at the
// colosseum"): the colosseum is a place to fight.
//
// The Arena Master in the front gate opens the arena's screen (ArenaView.inl; no talk menu). From it a traveler
// enters a bout on the sand, for an entry fee in coin and a purse:
//   * the Gauntlet: five rounds against the day's bill (beasts, pit fighters, the restless, the wild folk);
//   * a champion bout: the next of six named champions, the Pit Champion last. The ladder is kept for the
//     character; a champion beaten for the first time gives a prize of the traveler's own calling;
//   * the season's tournament, on the last two days of each season: two champions and the season's finalist
//     back to back, for the largest purse and one golden prize a season.
// and, with other travelers in the colosseum, challenges one of them to a duel for a stake both put up.
//
// Nobody dies on this sand but the beasts: a traveler or a champion brought to the last blow yields (spare),
// and is on their feet again when the bout is called. A bout is lost by yielding, by leaving the sand, or by
// running out of time. The host runs everything (src/cube/ArenaGames.cpp); the purse is real coin laid on the
// sand in the winner's name; fees and stakes are paid from the traveler's own purse, which is the client's.
//
// This header is shared by the host, the client's screen and the three hooks in the fight rules:
//   dueling (nova::teamRelation): two travelers in a duel are each other's enemy, and nobody else's;
//   bystander (World::isHostile): the sand's foes fight travelers and their pets, never the city's people;
//   spare (World::applyHit, GameController's own hits): the last blow leaves one point of health and a flag.
#include "cube/Creature.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include "cube/CreatureIds.h"
#include <atomic>
#include <list>
#include <map>
#include <mutex>
#include <set>

namespace cube {
class World;
struct ServerUpdates;
struct Interaction;
namespace arena {

// ---- what travels ------------------------------------------------------------------------------------------
// A traveler's choice: InteractionGuildMenu with homeRevision = MenuCode | action << 8 | argument.
constexpr int MenuCode = 0x41470000;
enum Action { Ask = 1, Enter, Challenge, Answer, Yield, Withdraw };
inline int menuChoice(int action, int arg) { return MenuCode | ((action & 255) << 8) | (arg & 255); }
// The host's word: a ScarPassage whose reply is Reply + page.
constexpr int Reply = 0x41475200;
enum Page {
    Record = 1,   // the traveler's standing here, and the sand's place (asked on opening the screen)
    Called,       // a bout is called: step onto the sand (move the trial, layer the rung, anchor the fee)
    Round,        // a round begins (move its number from 1, layer the rounds, anchor the fee on the first)
    Breather,     // a round is won, the next is coming
    Won,          // the bout is won (move the trial, layer the rung, anchor the purse, depth the prize's rarity + 1)
    Lost,         // the bout is lost (move the reason)
    Refused,      // the choice could not be taken (move the reason)
    Asked,        // another traveler challenges this one (deepest who, anchor the stake)
    Sent,         // the challenge is with them
    Declined,     // they said no, or did not answer (move 1), or the duel was called off (2)
    DuelCalled,   // both agreed: step onto the sand
    Count,        // the count before a duel (move 3, 2, 1)
    DuelBegin,    // fight (deepest the opponent, anchor the stake)
    DuelOver,     // move 1 won, 2 lost, 3 drawn; anchor what is paid back; deepest the opponent
    Notice,       // news for everyone in the colosseum (move the kind, deepest and anchor whom it is about)
    PageCount
};
inline bool page(int reply) { return reply > Reply && reply < Reply + PageCount; }
enum Reason { Busy = 1, Away, Shut, Done, Fell, LeftSand, TimeUp, Gone };
enum News { NewsBout = 1, NewsChampion, NewsTourney, NewsDuel, NewsYield };

// ---- the bouts ---------------------------------------------------------------------------------------------
enum Trial { Gauntlet, Champion, Tourney, TrialCount };
constexpr int Rungs = 6, GauntletRounds = 5, TourneyRounds = 3;
constexpr int FoeTag = 0x41470000;                 // questZone[2] of everything the sand sends against a traveler
inline bool foe(int tag) { return (tag & ~255) == FoeTag; }
constexpr float SandRadius = 13.5f, RingRadius = 18.f, Colosseum = 60.f;

struct Fighter {
    const char *name;            // at most 15 letters (the body's name)
    const wchar_t *title, *about;
    unsigned char race, classType, weapon, offhand;   // offhand 255: none
    float scale, hp, damage;
};
inline const Fighter &champion(int rung)
{
    static const Fighter all[Rungs] = {
        {"Nib the Quick", L"Nib the Quick", L"A goblin knife fighter who has never stood still in his life. He opens the ladder for every newcomer.",
         RaceGoblinMale, ClassRogue, WeaponDagger, WeaponDagger, 1.f, 2.2f, 1.f},
        {"Sella Longshot", L"Sella Longshot", L"An elf of the forest wardens. She keeps to the far side of the sand and lets the arrows do the walking.",
         RaceElfFemale, ClassRanger, WeaponBow, 255, 1.f, 2.4f, 1.05f},
        {"Brakka Ironjaw", L"Brakka Ironjaw", L"A dwarf smith who took up the axe when the forge bored him. Slow to start, slower to stop.",
         RaceDwarfMale, ClassWarrior, WeaponGreataxe, 255, 1.05f, 3.f, 1.1f},
        {"Ysolde Ember", L"Ysolde Ember", L"She left the mages' college over a matter of a burnt library. The crowd adores her; the stewards keep water by.",
         RaceHumanFemale, ClassMage, WeaponStaff, 255, 1.f, 2.8f, 1.2f},
        {"Vex Twinfang", L"Vex Twinfang", L"A lizardman duelist from the southern marshes, undefeated for a season before the Pit Champion came.",
         RaceLizardmanMale, ClassWarrior, WeaponLongsword, 255, 1.08f, 3.4f, 1.25f},
        {"Pit Champion", L"The Pit Champion", L"The great orc who has held the sand for two years. Beat him and the colosseum is yours.",
         RaceOrcMale, ClassWarrior, WeaponGreataxe, 255, 1.2f, 4.5f, 1.35f},
    };
    return all[rung < 0 ? 0 : rung >= Rungs ? Rungs - 1 : rung];
}
inline const Fighter &finalist(int season)
{
    static const Fighter all[4] = {
        {"Ilse Greenbough", L"Ilse Greenbough", L"The spring's finalist: a warden archer who has come down from the high woods for the laurel.",
         RaceElfFemale, ClassRanger, WeaponBow, 255, 1.05f, 4.f, 1.3f},
        {"Kaldor Sunblade", L"Kaldor Sunblade", L"The summer's finalist: a knight errant with a greatsword and a following in the top tiers.",
         RaceHumanMale, ClassWarrior, WeaponGreatsword, 255, 1.12f, 4.4f, 1.3f},
        {"Mara Ashfall", L"Mara Ashfall", L"The autumn's finalist: a fire mage from the border towns who has not lost a bout this year.",
         RaceHumanFemale, ClassMage, WeaponStaff, 255, 1.05f, 3.8f, 1.35f},
        {"Hroth Winterborn", L"Hroth Winterborn", L"The winter's finalist: a mountain dwarf with a great mace, who fights best when the sand is cold.",
         RaceDwarfMale, ClassWarrior, WeaponGreatmace, 255, 1.12f, 4.6f, 1.3f},
    };
    return all[season & 3];
}
inline const wchar_t *seasonName(int season)
{
    static const wchar_t *const names[4] = {L"Spring", L"Summer", L"Autumn", L"Winter"};
    return names[season & 3];
}
// The day's bill for the Gauntlet (one of four, by the day).
constexpr int Bills = 4;
inline const wchar_t *billName(int bill)
{
    static const wchar_t *const names[Bills] = {L"the menagerie", L"the pit fighters", L"the restless dead", L"the wild folk"};
    return names[((bill % Bills) + Bills) % Bills];
}
// The two champions who meet a traveler before a season's finalist.
inline void tourneyCard(unsigned serial, int &first, int &second)
{
    unsigned h = serial * 2654435761u; h ^= h >> 15;
    first = int(h % 5u);
    second = int((first + 1 + (h >> 8) % 4u) % 5u);
}

// ---- the season's tournament: the last two days of each eight-day season (WollaySky.h sky::at) ---------------
struct Calendar { int season = 0, serial = 0, dayIn = 0; bool open = false; int daysUntil = 0; };
inline Calendar calendar(unsigned generationSeed, int day)
{
    const unsigned phase = unsigned(day) + ((generationSeed >> 4) & 31u);
    Calendar c;
    c.season = int((phase / 8u) & 3u); c.serial = int(phase / 8u); c.dayIn = int(phase % 8u);
    c.open = c.dayIn >= 6; c.daysUntil = c.open ? 0 : 6 - c.dayIn;
    return c;
}

// ---- coin (copper) -----------------------------------------------------------------------------------------
inline int unit(int level) { return 20 * (4 + (level < 1 ? 1 : level > 400 ? 400 : level)); }
inline int fee(int trial, int rung, int level)
{
    const int u = unit(level);
    return trial == Gauntlet ? 5 * u : trial == Champion ? (6 + 4 * rung) * u : 40 * u;
}
// again: a Gauntlet already won today, or a champion beaten before, pays half.
inline int purse(int trial, int rung, int level, bool again)
{
    const int u = unit(level);
    const int full = trial == Gauntlet ? 20 * u : trial == Champion ? (30 + 25 * rung) * u : 250 * u;
    return again ? full / 2 : full;
}
constexpr int StakeTiers = 6;
inline int stake(int tier)
{
    static const int stakes[StakeTiers] = {0, 1000, 5000, 10000, 50000, 200000};
    return stakes[tier < 0 ? 0 : tier >= StakeTiers ? StakeTiers - 1 : tier];
}

// ---- the fight rules' hooks --------------------------------------------------------------------------------
// One table a process (the host's, and each client's own copy fed by the host's pages): who duels whom, who is
// spared the last blow, and who has just been brought to it.
struct Table {
    std::mutex lock;
    std::atomic<int> live{0};
    std::map<long long, long long> duel;
    std::set<long long> spared, fallen;
};
inline Table &table() { static Table t; return t; }
inline void recount(Table &t) { t.live.store(int(t.duel.size() + t.spared.size() + t.fallen.size())); }
inline void setDuel(long long a, long long b)
{
    Table &t = table(); std::lock_guard<std::mutex> hold(t.lock);
    t.duel[a] = b; t.duel[b] = a; recount(t);
}
inline void endDuel(long long a, long long b)
{
    Table &t = table(); std::lock_guard<std::mutex> hold(t.lock);
    t.duel.erase(a); t.duel.erase(b); recount(t);
}
inline bool dueling(long long a, long long b)
{
    Table &t = table();
    if (!t.live.load(std::memory_order_relaxed)) return false;
    std::lock_guard<std::mutex> hold(t.lock);
    const auto found = t.duel.find(a);
    return found != t.duel.end() && found->second == b;
}
inline long long duelFoe(long long a)
{
    Table &t = table();
    if (!t.live.load(std::memory_order_relaxed)) return 0;
    std::lock_guard<std::mutex> hold(t.lock);
    const auto found = t.duel.find(a);
    return found == t.duel.end() ? 0 : found->second;
}
inline void setSpared(long long id, bool on)
{
    Table &t = table(); std::lock_guard<std::mutex> hold(t.lock);
    if (on) t.spared.insert(id); else { t.spared.erase(id); t.fallen.erase(id); }
    recount(t);
}
inline bool isSpared(long long id)
{
    Table &t = table();
    if (!t.live.load(std::memory_order_relaxed)) return false;
    std::lock_guard<std::mutex> hold(t.lock);
    return t.spared.count(id) != 0;
}
// True once for someone brought to the last blow since they were last asked about.
inline bool takeFallen(long long id)
{
    Table &t = table();
    if (!t.live.load(std::memory_order_relaxed)) return false;
    std::lock_guard<std::mutex> hold(t.lock);
    const bool was = t.fallen.erase(id) != 0;
    if (was) recount(t);
    return was;
}
// After a blow's damage is taken from health: someone fighting on the sand is left standing with one point.
inline bool spare(Creature &target)
{
    Table &t = table();
    if (!t.live.load(std::memory_order_relaxed) || target.m_entityData.hp > 0.f) return false;
    std::lock_guard<std::mutex> hold(t.lock);
    if (!t.spared.count(target.m_id)) return false;
    target.m_entityData.hp = 1.f;
    t.fallen.insert(target.m_id); recount(t);
    return true;
}
// The sand's foes fight travelers and their animals only: never the gladiators waiting at the wall, the
// guards, the Arena Master or the benches.
inline bool bystander(const Creature &a, const Creature &b)
{
    const bool fa = foe(a.m_entityData.questZone[2]), fb = foe(b.m_entityData.questZone[2]);
    if (fa == fb) return false;
    const Creature &other = fa ? b : a;
    return other.m_entityData.hostilityType == HostilityFriendlyNpc;
}

// ---- the host (src/cube/ArenaGames.cpp) --------------------------------------------------------------------
// Every half second, on the host of a living world.
void step(World &, const std::list<Creature *> &players, ServerUpdates &);
// True for a choice of the arena's (and it is taken); false for anything else.
bool menu(World &, Creature &, const Interaction &, ServerUpdates &);
// The world is left: nothing of the sand is carried into the next.
void forget();
}
}
