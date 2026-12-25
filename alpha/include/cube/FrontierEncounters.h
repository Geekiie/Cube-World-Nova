#pragma once
#include "cube/Frontier.h"
#include "cube/FrontierDuty.h"
#include "cube/NightRoster.h"

namespace cube::frontier {
// A local food chain. The first two kinds travel together. Stronger
// hunters turn up later. A named animal appears only on a passage through
// its country, in a narrow daylight window. All four use native rigs.
// Only use fillAppearance races with no random draw under an explicit style.
struct Trail {
    int scout, escort, hunter, chief;
    const char *name;
};

constexpr int Trails = 6;
constexpr int Formations = 8;

inline const Trail &trail(night::Country c, wollay::WildBiome wild, int i)
{
    static constexpr Trail paths[][Trails] = {
        { // meadow
            {RaceRaccoon, RaceSquirrel, RaceWolf, RaceWerewolf, "Hazel Grey"},
            {RaceOnionling, RaceRadishCreature, RacePlantCreature, RaceRockling, "Root Knuckle"},
            {RaceBarkBeetle, RaceLemonBeetle, RaceInsectGuard, RaceDevourer, "Oak Borer"},
            {RacePorcupine, RaceGreenSlime, RaceSpikeCreature, RaceSpitter, "Brambleback"},
            {RacePlainRunner, RaceWolf, RacePanther, RaceSkullBull, "Threshhoof"},
            {RaceWolf, RaceRaccoon, RaceWerewolf, RaceMinotaur, "Horn of Dew"}
        },
        { // desert
            {RaceDesertRunner, RaceDesertOnionling, RaceSandHorror, RaceSkullBull, "Dune Hammer"},
            {RaceSnoutBeetle, RaceFireBeetle, RaceInsectGuard, RaceDevourer, "Ivory Jaw"},
            {RaceYellowSlime, RaceSpitter, RaceRockling, RaceEmberGolem, "Glass Furnace"},
            {RaceFireBeetle, RaceYellowSlime, RaceDevourer, RaceSandHorror, "Silt Maw"},
            {RaceDesertOnionling, RaceSpikeCreature, RaceSpitter, RaceRockling, "Splitstone"},
            {RaceSkeleton, RaceSandHorror, RaceSkullBull, RaceMinotaur, "Salt Warden"}
        },
        { // jungle
            {RaceMonkey, RaceLeafRunner, RacePanther, RaceWerewolf, "Greenhowl"},
            {RaceOnionling, RacePinkSlime, RacePlantCreature, RaceSpitter, "Fruit Thief"},
            {RaceBarkBeetle, RaceBiter, RaceInsectGuard, RaceDevourer, "Fig Cutter"},
            {RaceLeafRunner, RaceRaccoon, RaceWolf, RacePanther, "Underleaf"},
            {RaceGreenSlime, RaceSpitter, RaceCrocodile, RaceTroll, "Old Canopy"},
            {RaceInsectGuard, RaceFireBeetle, RaceDevourer, RaceMinotaur, "Red Orchid"}
        },
        { // cold
            {RaceSnowRunner, RaceWolf, RaceWerewolf, RaceYeti, "Long Winter"},
            {RaceBlueSlime, RacePorcupine, RaceRockling, RaceSnowGolem, "Ice Bell"},
            {RaceSquirrel, RaceSnowRunner, RaceWolf, RaceWerewolf, "Shale Fang"},
            {RaceLemonBeetle, RaceBlueSlime, RaceSpitter, RaceRockling, "Ice Driller"},
            {RaceWolf, RacePorcupine, RaceSkullBull, RaceMinotaur, "Rimehorn"},
            {RaceSkeleton, RaceSnowRunner, RaceWerewolf, RaceLich, "Hail Keeper"}
        },
        { // savanna
            {RacePlainRunner, RaceRaccoon, RacePanther, RaceSkullBull, "Red Stampede"},
            {RaceWolf, RacePanther, RaceWerewolf, RaceMinotaur, "Two Moons"},
            {RaceRadishCreature, RaceDesertOnionling, RacePlantCreature, RaceSpitter, "Thornberry"},
            {RaceYellowSlime, RaceFireBeetle, RaceInsectGuard, RaceDevourer, "Fire Sower"},
            {RaceBarkBeetle, RaceLemonBeetle, RaceSpikeCreature, RaceRockling, "Tusk Pebble"},
            {RaceDesertRunner, RaceWolf, RaceSkullBull, RaceCyclops, "Skywatcher"}
        },
        { // dead lands
            {RaceSkeleton, RaceFireBeetle, RaceSkullBull, RaceMinotaur, "Rust Captain"},
            {RaceSpikeCreature, RaceBarkBeetle, RaceDevourer, RaceDarkTroll, "Nail Eater"},
            {RaceYellowSlime, RacePinkSlime, RaceSpitter, RaceEmberGolem, "Old Kiln"},
            {RaceFireBeetle, RaceBiter, RaceInsectGuard, RaceDevourer, "Iron Pincer"},
            {RaceZombie, RaceSkeleton, RaceWerewolf, RaceLich, "Marrow Sage"},
            {RaceInsectGuard, RaceSpitter, RaceRockling, RaceCyclops, "Pyre Eye"}
        },
        { // marsh
            {RaceGreenSlime, RaceOnionling, RacePlantCreature, RaceSpitter, "Duckweed"},
            {RaceBiter, RaceLemonBeetle, RaceInsectGuard, RaceDevourer, "Silk Shears"},
            {RaceSpitter, RaceGreenSlime, RaceCrocodile, RaceTroll, "Fen Strider"},
            {RaceRadishCreature, RaceBarkBeetle, RaceSpikeCreature, RaceRockling, "Marsh Stone"},
            {RaceCrocodile, RaceBiter, RaceDevourer, RaceCrocodile, "Snagtooth"},
            {RaceSkeleton, RaceZombie, RaceWerewolf, RaceLich, "Mire Lantern"}
        },
        { // mushroom
            {RacePinkSlime, RaceGreenSlime, RaceSpitter, RaceRockling, "Amethyst Cap"},
            {RaceOnionling, RaceRadishCreature, RacePlantCreature, RaceTroll, "Big Morel"},
            {RaceBiter, RaceBarkBeetle, RaceInsectGuard, RaceDevourer, "Velvet Jaw"},
            {RacePlantCreature, RacePinkSlime, RaceSpikeCreature, RaceSpitter, "Powder Puff"},
            {RaceRaccoon, RaceOnionling, RaceWolf, RaceWerewolf, "Chanterelle"},
            {RaceInsectGuard, RaceLemonBeetle, RaceSpitter, RaceMinotaur, "Crown Fungus"}
        },
        { // Frostbloom
            {RaceBlueSlime, RacePinkSlime, RacePlantCreature, RaceSpitter, "Petal Spray"},
            {RaceSnowRunner, RaceLeafRunner, RaceWolf, RaceYeti, "Drift Singer"},
            {RaceOnionling, RaceBlueSlime, RaceRockling, RaceSnowGolem, "Bell Glacier"},
            {RaceBarkBeetle, RacePorcupine, RaceSpikeCreature, RaceDevourer, "Rose Borer"},
            {RaceWolf, RaceSnowRunner, RaceWerewolf, RaceMinotaur, "Sleet Antler"},
            {RaceSnowRunner, RacePlantCreature, RaceSkullBull, RaceCyclops, "White Zenith"}
        },
        { // Emberpine
            {RaceFireBeetle, RaceBarkBeetle, RaceInsectGuard, RaceDevourer, "Pitch Biter"},
            {RaceRaccoon, RacePlainRunner, RaceWolf, RaceWerewolf, "Russet Pelt"},
            {RaceSpitter, RaceYellowSlime, RaceRockling, RaceEmberGolem, "Coal Heart"},
            {RacePanther, RaceWolf, RaceWerewolf, RaceTroll, "Tree Feller"},
            {RacePlantCreature, RaceSpikeCreature, RaceDevourer, RaceDarkTroll, "Gum Collector"},
            {RaceFireBeetle, RacePlainRunner, RaceSkullBull, RaceMinotaur, "Copper Horn"}
        }
    };
    static_assert(night::Meadow == 0 && night::Spore == 7 && night::Starter == 8);
    return paths[wild == wollay::Frostbloom ? 8 : wild == wollay::Emberpine ? 9 : int(c)][i];
}

// One additional combination every three regions out to ring 142. The
// most recent arrivals are easier to find. Beyond the last unlock each
// region still favors its own migration, with pressure rising gradually.
// No world age, observer position, discovery order or gameplay RNG here.
struct Passage {
    int regions = 0;
    int path = 0;
    int formation = 0;
    unsigned salt = 0;
    bool mixed = false;
    bool named = false;
    float pressure() const { return float(regions) / float(regions + 54); }
};
inline Passage passage(unsigned seed, int x, int y, unsigned key, bool nocturnal)
{
    Passage p;
    p.regions = distance(x, y);
    if (!p.regions || !available(x, y)) return {};
    const unsigned local = wollay::landHash(seed ^ 0x69626973u, x / BlocksPerRegion, y / BlocksPerRegion);
    p.salt = wollay::landHash(local ^ key, x, y);
    // About one in sixteen bands near home, growing toward one in five.
    // We keep the rest of the daytime packs and their native behavior.
    const unsigned chance = (nocturnal ? 46u : 58u) + unsigned(164.f * p.pressure());
    if (p.salt % 1000u >= chance) return p;
    p.mixed = true;
    constexpr int total = Formations * Trails;
    const int tier = (p.regions - 1) / 3;
    const unsigned count = unsigned(tier < total ? tier + 1 : total);
    const unsigned roll = wollay::landHash(p.salt, p.regions, nocturnal ? 1 : 0);
    const unsigned latest = tier < total ? count - 1 : (local + unsigned(p.regions)) % count;
    const unsigned route = roll % 4u == 0 ? latest : roll % 4u == 1 ? local % count : (roll >> 2) % count;
    p.formation = int(route) / Trails;
    p.path = (int(route) + p.formation * 5) % Trails;
    // Named passages are a small subset, daylight only, with no giant
    // patrols near the starter regions. Boss species keep their native
    // health band. No new spawn slots are allocated.
    p.named = !nocturnal && p.regions >= 10 && (roll >> 16) % 15u == 0;
    return p;
}

// Patrols start as two kinds following one another. With distance a
// rear guard, a leading predator and more aggressive formations appear.
struct Formation {
    Duty lead, flank, tail;
    int front, wing, rear; // 0 scout, 1 escort, 2 hunter
};
inline const Formation &formation(int i)
{
    using D = Duty;
    static constexpr Formation plan[] = {
        {D::Native, D::Flank,  D::Native,  0,1,0}, // foragers
        {D::Lurk,   D::Native, D::Flank,   1,0,1}, // a lure with a hidden attacker
        {D::Guard,  D::Lurk,   D::Native,  2,0,1}, // quarry and ambush
        {D::Rally,  D::Flank,  D::Rally,   0,2,1}, // a chase pack
        {D::Duel,   D::Guard,  D::Flank,   2,1,0}, // escort
        {D::Press,  D::Rally,  D::Lurk,    1,2,0}, // drive prey to a waiting hunter
        {D::Guard,  D::Press,  D::Hex,     2,0,1}, // guarded rear
        {D::Duel,   D::Lurk,   D::Press,   2,1,0}  // the long hunt
    };
    static_assert(sizeof(plan)/sizeof(*plan) == Formations);
    return plan[i];
}

inline int memberRace(const Trail &t, const Passage &p, int member)
{
    if (p.named && !member) return t.chief;
    const auto &f = formation(p.formation);
    const int role = !member ? f.front : (member & 1) ? f.wing : f.rear;
    return role == 2 ? t.hunter : role ? t.escort : t.scout;
}

// Match the job to the animal. Fliers retain their dives and the heavy
// creatures keep their own wind-ups. Only the occult kinds can blink.
inline Duty role(int race, Duty assigned, int stage)
{
    using D = Duty;
    if (assigned == D::Native) return D::Native;
    switch (race) {
    case RaceSpitter: case RaceFireBeetle: case RacePlantCreature:
        return stage >= 2 ? D::Kite : D::Native;
    case RaceVampire: case RaceScarecrow: case RaceSpectrino: case RaceAnubis:
        return stage >= 6 ? D::Hex : D::Native;
    case RaceSnowRunner: case RaceLeafRunner: case RacePlainRunner: case RaceDesertRunner:
    case RaceSkullBull: case RaceRockling: case RaceMinotaur: case RaceInsectGuard:
    case RaceLemonBeetle: case RaceBarkBeetle: case RaceSnoutBeetle:
        if (assigned == D::Guard || assigned == D::Press) return assigned;
        return assigned == D::Lurk ? D::Guard : D::Native;
    case RaceWolf: case RaceRaccoon: case RacePanther: case RaceCrocodile:
    case RaceWerewolf: case RaceSquirrel: case RaceMonkey: case RacePorcupine:
    case RaceSkeleton: case RaceZombie: case RacePolarGnoll:
        return assigned == D::Hex ? D::Flank : assigned;
    case RaceRadishCreature: case RaceOnionling: case RaceDesertOnionling:
    case RaceGreenSlime: case RacePinkSlime: case RaceBlueSlime: case RaceYellowSlime:
        return assigned == D::Flank || assigned == D::Rally ? assigned : D::Native;
    default: return D::Native;
    }
}
}
