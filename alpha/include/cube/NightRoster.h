#pragma once
// Day and night wildlife (2.2.9, the player: "Different enemies should spawn during the day vs at
// night"). Revision-7 living worlds; WorldGeneration.cpp generateZone, after the wild grid.
//
// Alpha keeps every hostile wild spawn active 6:00-24:00 and nothing comes out after midnight.
// Revision 7:
//  * the day's fighting wildlife (animals, insects, beasts, plant creatures) is active
//    DayFrom-DayUntil (5:00-20:00); peaceful critters keep Alpha's 6:00-24:00 and sleep at
//    night through ecology::wildRoutine;
//  * each open zone appends NightSlots night groups from its country's night roster, half
//    active at dusk (20:00-24:00) and half in the small hours (0:00-5:00), so the night is as
//    full as the day. The slots are appended (save ordinals stay), and the active-hours
//    fields decide who comes out, so nothing is spawned or culled by a timer;
//  * a night creature still out after dawn leaves once no traveler is within 21 blocks
//    (ambush::tick, RoadAmbush.inl), unless it is fighting;
//  * night groups are one level above the country, except within the starter meadow
//    (bands::StarterSafeRadius), where the night holds only owls and lumen moths.
//
// 2.2.11 (the player: "Make different kinds of enemies spawn at night. Make them more difficult than
// regular enemies that spawn during the day."): the night is its own population.
//  * Six slots a zone (three at dusk, three in the small hours), rosters led by the dead, the
//    spectral and the night's own hunters instead of the day's wolves;
//  * 2-4 levels above the country (seeded per group), hp x1.25 and damage x1.15; the first member
//    of each group leads it, a tenth larger and named "<Grave/Moonlit/...> <race>";
//  * on clients the dead are pale and faintly glowing (tint + a little white), the hunters night
//    blue, and every night creature's eyes glow (a small point light at its head): see tint(),
//    spectral() and eyes(); the host sends a low groan when a group's leader first nears a
//    traveler and a distant call when a night window opens (RoadAmbush.inl);
//  * within the starter meadow half the slots still hold only owls and moths; the other half
//    hold a gentle hostile row (skeletons, zombies, bats, wisps at the meadow's level +1..+2)
//    that comes out only while no traveler below level StarterNightLevel (3) is near
//    (WorldUpdate.cpp spawn loop, starterHostile()).
// Tag: questZone[2] = Tag | StarterHostileBit? | LeaderBit? | slot.
#include "cube/RaceIds.h"
#include "cube/WollayLands.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace cube { namespace night {

constexpr int Tag = 0x4e490000;   // "NI": questZone[2] of a night group, | slot
constexpr int Hour = 3600000;
constexpr int DayFrom = 5 * Hour, DayUntil = 20 * Hour;
constexpr int DuskFrom = 20 * Hour, DuskUntil = 24 * Hour - 1;
constexpr int DeepFrom = 0, DeepUntil = 5 * Hour;
constexpr int NightSlots = 6;        // 2.2.11: was 4
constexpr int LeaderBit = 0x80, StarterHostileBit = 0x40, HunterBit = 0x100; // HunterBit: RareElites
constexpr int StarterNightLevel = 3; // no starter-meadow night hostile while a traveler below this is near

inline bool actor(int tag) { return (tag & 0xffff0000) == Tag; }
// An ordinary night group member (not a RareElites night hunter).
inline bool grouped(int tag) { return actor(tag) && !(tag & HunterBit); }
inline bool leads(int tag) { return grouped(tag) && (tag & LeaderBit) != 0; }
inline bool starterHostile(int tag) { return grouped(tag) && (tag & StarterHostileBit) != 0; }
inline bool daytime(int ms) { return ms >= DayFrom && ms < DayUntil; }

// Alpha's peaceful wildlife (Creature::isPeaceful's race list).
inline bool peaceful(int race)
{
    switch (race) {
    case RaceOwl: case RaceDuckbill: case RaceSheep: case RaceTurtle: case RaceCrow: case RaceHornet: case RaceMole:
    case RaceFrog: case RacePeacock: case RacePenguin: case RaceCrab: case RaceSeaCrab: case RaceBunny: case RaceParrot:
    case RaceSeagull: case RaceSeahorse: case RaceSapphireFish: case RaceLemonFish: case RaceAlpaca: case RaceBrownAlpaca:
    case RaceHorse: case RaceChicken: case RaceCat: case RaceBrownCat: case RaceWhiteCat: case RaceCollie: case RaceTerrier:
    case RaceScottishTerrier: case RacePig: case RaceCow: case RaceShepherdDog: case RaceKoala: case RaceMammothCalf:
    case RaceLumenMoth:
        return true;
    default:
        return false;
    }
}

enum Country { Meadow, Desert, Jungle, Cold, Savanna, Dead, Marsh, Spore, Starter, StarterNight };

inline Country countryOf(int biome, float temperature, float humidity, float firelands)
{
    if (firelands > 0.1f || biome == wollay::DeadLands) return Dead;
    if (biome == wollay::Savanna) return Savanna;
    if (biome == wollay::Swamp) return Marsh;
    if (biome == wollay::Mushroom) return Spore;
    if (temperature < 0.2f) return Cold;
    if (temperature >= 0.8f && humidity < 0.2f) return Desert;
    if (temperature >= 0.6f && humidity >= 0.6f) return Jungle;
    return Meadow;
}

struct Pick { int race; unsigned weight; int fewest, most; };
// Each country's night (2.2.11): the dead and the spectral first, then the night's own hunters,
// bats and a few of the night's gentle creatures. Weights out of the row's total; fewest..most
// per group. The day's wolves and panthers are a small share now (2.2.9 led with them).
inline const Pick *roster(Country c, int &count)
{
    static const Pick meadow[] = {{RaceSkeleton,22,1,3},{RaceZombie,18,1,3},{RaceBat,14,2,4},{RaceSpectrino,12,1,2},
                                  {RaceWerewolf,10,1,1},{RaceWolf,10,2,3},{RaceFrightener,6,1,1},{RaceOwl,8,1,2}};
    static const Pick desert[] = {{RaceSkeleton,26,2,3},{RaceSpectrino,14,1,2},{RaceBat,14,2,4},{RaceSandHorror,12,1,2},
                                  {RaceDevourer,12,1,2},{RaceAnubis,10,1,1},{RaceZombie,8,1,2},{RaceOwl,4,1,1}};
    static const Pick jungle[] = {{RaceZombie,18,1,3},{RaceBat,16,2,4},{RaceSpectrino,14,1,2},{RacePanther,12,1,2},
                                  {RaceVampire,8,1,1},{RaceWerewolf,8,1,1},{RaceMosquito,10,2,3},{RaceFrightener,8,1,1},
                                  {RaceOwl,6,1,1}};
    static const Pick cold[] = {{RaceSkeleton,22,1,3},{RaceWolf,18,2,3},{RaceSpectrino,14,1,2},{RaceZombie,10,1,2},
                                {RaceBat,10,1,3},{RacePolarGnoll,8,1,2},{RaceYeti,6,1,1},{RaceWerewolf,6,1,1},{RaceOwl,6,1,1}};
    static const Pick savanna[] = {{RaceSkeleton,18,1,3},{RaceZombie,14,1,2},{RaceWerewolf,14,1,1},{RacePanther,12,1,2},
                                   {RaceBat,14,2,4},{RaceSpectrino,12,1,2},{RaceWolf,8,2,3},{RaceOwl,8,1,1}};
    static const Pick dead[] = {{RaceSkeleton,24,2,3},{RaceZombie,20,2,3},{RaceSpectrino,14,1,2},{RaceBat,12,2,4},
                                {RaceFrightener,10,1,1},{RaceVampire,8,1,1},{RaceScarecrow,6,1,1},{RaceAnubis,6,1,1}};
    static const Pick marsh[] = {{RaceZombie,24,1,3},{RaceSpectrino,18,1,2},{RaceBat,14,2,4},{RaceWerewolf,10,1,1},
                                 {RaceCrocodile,8,1,1},{RaceMosquito,10,2,3},{RaceFrightener,8,1,1},{RaceVampire,6,1,1},
                                 {RaceFrog,4,1,2}};
    static const Pick spore[] = {{RaceSpectrino,20,1,2},{RaceZombie,18,1,3},{RaceBat,16,2,4},{RaceFrightener,12,1,1},
                                 {RaceWerewolf,10,1,1},{RaceMosquito,8,1,3},{RaceLumenMoth,14,1,3},{RaceOwl,4,1,1}};
    // Within the starter meadow: the night's gentle creatures (even slots) ...
    static const Pick starter[] = {{RaceOwl,60,1,2},{RaceLumenMoth,40,1,2}};
    // ... and a gentle hostile row (odd slots), held back while a traveler below level 3 is near.
    static const Pick starterNight[] = {{RaceSkeleton,30,1,2},{RaceZombie,28,1,2},{RaceBat,26,1,3},{RaceSpectrino,16,1,1}};
    switch (c) {
    case Desert: count = int(sizeof(desert) / sizeof(*desert)); return desert;
    case Jungle: count = int(sizeof(jungle) / sizeof(*jungle)); return jungle;
    case Cold: count = int(sizeof(cold) / sizeof(*cold)); return cold;
    case Savanna: count = int(sizeof(savanna) / sizeof(*savanna)); return savanna;
    case Dead: count = int(sizeof(dead) / sizeof(*dead)); return dead;
    case Marsh: count = int(sizeof(marsh) / sizeof(*marsh)); return marsh;
    case Spore: count = int(sizeof(spore) / sizeof(*spore)); return spore;
    case Starter: count = int(sizeof(starter) / sizeof(*starter)); return starter;
    case StarterNight: count = int(sizeof(starterNight) / sizeof(*starterNight)); return starterNight;
    default: count = int(sizeof(meadow) / sizeof(*meadow)); return meadow;
    }
}

// The roster row for a hash; members in fewest..most from a second part of the hash.
inline Pick pick(Country c, unsigned key, int &members)
{
    int count = 0;
    const Pick *row = roster(c, count);
    unsigned total = 0;
    for (int i = 0; i < count; ++i) total += row[i].weight;
    unsigned roll = key % total;
    int chosen = count - 1;
    for (int i = 0; i < count; ++i) {
        if (roll < row[i].weight) { chosen = i; break; }
        roll -= row[i].weight;
    }
    const Pick &p = row[chosen];
    members = p.fewest + int((key >> 12) % unsigned(p.most - p.fewest + 1));
    return p;
}

// Levels over the country's day level: +2..+4 seeded per group; +1..+2 for the starter meadow's
// hostile row; the gentle creatures keep the country's level.
inline int levelOffset(unsigned key, bool starterRow, bool gentle)
{
    if (gentle) return 0;
    return starterRow ? 1 + int((key >> 21) & 1u) : 2 + int((key >> 21) % 3u);
}

inline bool undead(int race)
{
    switch (race) {
    case RaceSkeleton: case RaceZombie: case RaceSpectrino: case RaceVampire: case RaceAnubis: case RaceLich:
    case RaceScarecrow: case RaceUndeadMale: case RaceUndeadFemale: case RaceFrightener:
        return true;
    default:
        return false;
    }
}

inline const char *noun(int race)
{
    switch (race) {
    case RaceSkeleton: return "Skeleton"; case RaceZombie: return "Zombie"; case RaceSpectrino: return "Wisp";
    case RaceVampire: return "Vampire"; case RaceAnubis: return "Anubis"; case RaceScarecrow: return "Scarecrow";
    case RaceFrightener: return "Frightener"; case RaceWerewolf: return "Werewolf"; case RaceWolf: return "Wolf";
    case RacePanther: return "Panther"; case RaceBat: return "Bat"; case RaceMosquito: return "Mosquito";
    case RaceSandHorror: return "Horror"; case RaceDevourer: return "Devourer"; case RaceYeti: return "Yeti";
    case RacePolarGnoll: return "Gnoll"; case RaceCrocodile: return "Crocodile";
    default: return nullptr;
    }
}

// The leader's name, within the 15 visible characters of Alpha's entity packet.
inline void leaderName(char (&out)[24], int race, unsigned key)
{
    out[0] = 0;
    const char *n = noun(race);
    if (!n) return;
    static const char *const dead[] = {"Grave", "Restless", "Barrow", "Hollow", "Pale"};
    static const char *const hunt[] = {"Moonlit", "Night", "Dusk", "Gloam", "Shadow"};
    const char *const *list = undead(race) ? dead : hunt;
    const std::size_t room = 14 - (std::min)(std::size_t(13), std::strlen(n));
    for (int i = 0; i < 5; ++i) {
        const char *adj = list[(key + unsigned(i)) % 5u];
        if (std::strlen(adj) <= room) {
            strncat_s(out, adj, _TRUNCATE); strncat_s(out, " ", _TRUNCATE); strncat_s(out, n, _TRUNCATE);
            return;
        }
    }
    strncat_s(out, n, _TRUNCATE);
}

// Host, generateZone's looks-and-gear loop, after World::equip (no rand() draw): the night
// group's stats, the leader's size and name. Spawn is a template so this header needs no Spawn.h.
template <class S> inline void dress(S &s)
{
    const int t = s.questZone[2];
    if (!grouped(t) || peaceful(s.race) || s.hostilityType != 1 /* HostilityEnemy */) return;
    if (!starterHostile(t)) { s.multipliers.hp *= 1.25f; s.multipliers.damage *= 1.15f; }
    if (t & LeaderBit) {
        s.appearance.size *= 1.1f;
        char name[24];
        leaderName(name, s.race, unsigned(s.creatureId) ^ unsigned(t));
        if (name[0]) s.setName(name);
    }
}

// Client draw colour (multiplied into the body colour) for an ordinary night group member: the
// dead pale and cold, the night's hunters night blue. RareElites' hunters keep their own tint.
inline bool tint(int tag, int race, float &r, float &g, float &b)
{
    if (!grouped(tag) || peaceful(race)) return false;
    if (undead(race)) { r = .74f; g = .93f; b = 1.f; }
    else { r = .68f; g = .74f; b = .98f; }
    return true;
}
// Client: the white blend of the dead's faint glow (0 for others), a slow per-creature pulse.
inline float spectral(int tag, int race, int clock, long long id)
{
    if (!grouped(tag) || !undead(race)) return 0.f;
    const float phase = float(clock % 6283) * .001f + float(id & 63) * .1f;
    return .11f + .04f * std::sin(phase);
}
// Client: the glow of a night creature's eyes (every night actor, the hunters too), cold for the
// dead and amber for the hunters; false for the gentle ones.
inline bool eyes(int tag, int race, float &r, float &g, float &b)
{
    if (!actor(tag) || peaceful(race)) return false;
    if (undead(race)) { r = .30f; g = .78f; b = .92f; }
    else { r = .95f; g = .42f; b = .12f; }
    return true;
}

} }
