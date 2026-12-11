// 2.2.18b enemy movement speed (the player on 2.2.18: "give every single enemy in the game a different speed stat. All
// enemies currently run at the same speed which doesn't make sense, some enemies are going to be faster than
// others depending on what they are, like obviously a wolf is gonna be faster than a crab ... Have this scale as
// well with level, but make sure there's a ceiling for each enemy because I don't want there to be level 50s moving
// super fast. The level scaling should be subtle").
//
// Alpha moved every creature at 6 blocks a second (8 for its boss races and tinted giants), doubled when it runs.
// A hostile creature of a living world now walks at 6 x pace x level (WorldUpdate's speed, before the run
// doubling; rushes, charges and dashes keep their own fixed speeds):
//  - pace: what the creature is. A named body (the dungeon rosters and bosses of DungeonBosses.h, the themed floor
//    foes and keepers of DeepFloors.h, the Nova variants and elites) is read from its name's nouns, the head noun
//    first ("Stalagmite Colossus" heavy-slow, "The Verdant Stag" fast, "Mire Mole Matriarch" slow); otherwise, or
//    when no noun is known, from its Alpha race (wolves, cats, runners fast; crabs, slimes, golems, the dead slow;
//    insects quick; giants heavy). A body wider than 2.6 is a little slower again. 0.45 .. 1.35.
//  - level: +0.4 % a level, at most +15 % (level 38 on): subtle, and never a fast level 50.
// Synced data only (race, name, size, level, tag, hostility) and the shared living-world gate, so the host and the
// clients move a creature alike. The traveler, pets, townsfolk and friendly NPCs are untouched; the roost dragon,
// fish, the six legends and the sleeping hill keep Alpha's speed (their own flight and swimming).
#pragma once
// Patch 712: how much of Alpha's width-scaled melee strike a wide beast keeps (WorldUpdate's strike and its warning).
// A man-sized striker keeps all of it; a beast 2.2 wide keeps about three fifths, a keeper 6 wide a little over half.
namespace cube { namespace foe_strike {
inline float trim(int hostility, float width) {
    if (hostility == 0 /* HostilityPlayer */ || width <= 1.3f) return 1.f;
    const float t = (.62f * width + .6f) / (1.5f * width);
    return t < .55f ? .55f : t > 1.f ? 1.f : t;
}
} }
#include "cube/Creature.h"
#include "cube/RaceIds.h"
#include "cube/CreatureIds.h"
#include "cube/WollayLands.h"
#include "cube/SleepingHill.h"
#include "cube/DungeonBossRuntime.h" // the dungeon bodies' full names (the synced one is cut at 15 letters)
#include <algorithm>
#include <cctype>
#include <cstring>

namespace cube {
namespace foe_speed {

constexpr float LevelStep = .004f, LevelCeiling = 1.15f, MinPace = .45f, MaxPace = 1.35f;
constexpr int LegendTag = 0x4c470000;  // = legends::Tag (WollayLegendRoute.h), the six legends' family
constexpr int FishTag = 0x46495300;    // = angling::FishTag (WollayAngling.h)

inline bool applies() { return wollay::townRevision() > 0; }

// The pace of an Alpha race (x Alpha's 6 blocks a second); 0: keep Alpha's own speed.
inline float racePace(int race)
{
    switch (race) {
    case RaceDragon:
    case RaceSapphireFish: case RaceLemonFish: case RaceSeahorse: case RaceShark: case RaceLanternFish:
    case RaceMawFish: case RacePiranha: case RaceBlowfish:
        return 0.f;
    // the swift: runners, horses, big cats, wolves and dogs, bats and the small fliers
    case RacePlainRunner: case RaceLeafRunner: case RaceSnowRunner: case RaceDesertRunner: return 1.3f;
    case RaceHorse: return 1.28f;
    case RacePanther: return 1.25f;
    case RaceBullterrier: return 1.24f;
    case RaceWolf: return 1.22f;
    case RaceWerewolf: case RaceBat: return 1.2f;
    case RaceCollie: case RaceShepherdDog: case RaceTerrier: case RaceScottishTerrier: case RaceMonkey: return 1.18f;
    case RaceCat: case RaceBrownCat: case RaceWhiteCat: case RaceImp: case RaceBunny: case RaceCinderHart:
    case RaceSkullBull: case RaceHornet: case RaceFly: case RaceMidge: case RaceMosquito:
        return 1.15f;
    case RaceGoblinMale: case RaceGoblinFemale: case RaceSylphMale: case RaceSylphFemale: case RaceHorus:
    case RaceVampire: case RaceInsectoid: case RaceGnoll: case RacePolarGnoll: case RaceRaccoon: case RaceSquirrel:
    case RaceBiter:
        return 1.12f;
    case RaceElfMale: case RaceElfFemale: case RaceGnobold: case RaceJester: case RaceCamel: case RaceCrow:
    case RaceOwl: case RaceSeagull: case RaceParrot: case RaceLumenMoth: case RaceMinotaur:
        return 1.1f;
    case RaceLizardmanMale: case RaceLizardmanFemale: case RaceInsectGuard: return 1.08f;
    case RaceBandit: case RaceNomadMale: case RaceNomadFemale: case RaceFrightener: case RaceSpectrino: return 1.05f;
    // the ordinary: people, mages, the armoured
    case RaceHumanMale: case RaceHumanFemale: case RaceOldMan: case RaceDjinn: case RaceBumblebee:
        return 1.f;
    case RaceOrcMale: case RaceOrcFemale: return .98f;
    case RaceFrogmanMale: case RaceFrogmanFemale: case RaceWizard: case RaceWitch: case RaceAnubis: case RaceSaurian:
    case RaceAlpaca: case RaceBrownAlpaca:
        return .95f;
    case RaceYeti: case RaceHellDemon: case RaceMammothCalf: return .92f;
    // the slow: the armoured and heavy, the dead, giants, shells, slimes and roots
    case RaceDwarfMale: case RaceDwarfFemale: case RaceSkeleton: case RaceLich: case RaceBarkBeetle:
    case RaceFireBeetle: case RaceLemonBeetle: case RaceSandHorror: case RaceMerman: case RaceMermaid: case RaceChicken:
    case RacePig: case RacePeacock: case RaceFrog:
        return .9f;
    case RaceTroll: case RaceDarkTroll: return .88f;
    case RaceOgre: case RaceCyclops: case RaceMammoth: case RaceSnoutBeetle: case RaceDevourer: case RaceSpikeCreature:
    case RaceCrocodile: case RaceMireOracle: case RaceSheep: case RaceDuckbill: case RaceCow:
        return .85f;
    case RaceRuneGiant: case RaceRockling: case RaceOnionling: case RaceDesertOnionling: case RaceRadishCreature:
    case RaceMole: case RacePorcupine:
        return .8f;
    case RaceUndeadMale: case RaceUndeadFemale: return .76f;
    case RaceSeaCrab: return .74f;
    case RaceGreenSlime: case RacePinkSlime: case RaceYellowSlime: case RaceBlueSlime: return .72f;
    case RaceZombie: case RaceGolem: case RaceEmberGolem: case RaceSnowGolem: case RaceCrab: case RacePenguin:
    case RaceKoala:
        return .7f;
    case RacePlantCreature: return .6f;
    case RaceTurtle: return .55f;
    default:
        return 1.f;
    }
}

// The nouns a name may carry, and their pace (kinds of creature, not titles). Short ones (3 letters or fewer, and
// "moth") must be the whole word; longer ones may be part of a compound ("Bramblewyrm", "Glowworm"). The noun latest in the name decides (English names put
// the kind last: "Squeakmaw the Rat King" is a rat, "The Stalagmite Colossus" a colossus).
struct Noun {
    const char *word;
    float pace;
};
inline const Noun *nouns(int &count)
{
    static const Noun table[] = {
        // swift
        {"runner", 1.3f}, {"courser", 1.3f}, {"stag", 1.28f}, {"hart", 1.28f}, {"deer", 1.28f}, {"hare", 1.25f},
        {"lynx", 1.25f}, {"panther", 1.25f}, {"tiger", 1.22f}, {"lion", 1.2f}, {"wolf", 1.22f}, {"hound", 1.22f},
        {"jackal", 1.22f}, {"fox", 1.2f}, {"cat", 1.15f}, {"raptor", 1.22f}, {"stalker", 1.18f}, {"prowler", 1.18f},
        {"bat", 1.2f}, {"hornet", 1.18f}, {"wasp", 1.18f}, {"moth", 1.15f}, {"fly", 1.15f}, {"gnat", 1.15f},
        {"midge", 1.15f}, {"wisp", 1.15f}, {"sprite", 1.15f}, {"imp", 1.15f}, {"boar", 1.15f}, {"ram", 1.15f},
        {"rat", 1.15f}, {"mouse", 1.15f}, {"weasel", 1.18f}, {"ferret", 1.18f}, {"mantis", 1.12f}, {"spider", 1.12f},
        {"skitter", 1.15f}, {"scuttler", 1.1f}, {"darter", 1.2f}, {"lizard", 1.1f}, {"gecko", 1.15f},
        {"monkey", 1.18f}, {"ape", 1.1f}, {"goblin", 1.12f}, {"bull", 1.12f}, {"hawk", 1.15f}, {"harpy", 1.12f},
        {"eel", 1.05f}, {"serpent", 1.02f}, {"snake", 1.05f}, {"viper", 1.08f}, {"wyrm", 1.f}, {"naga", 1.f},
        {"siren", 1.f}, {"dryad", 1.f}, {"witch", .95f}, {"hag", .92f}, {"wraith", 1.05f}, {"ghost", 1.05f},
        {"shade", 1.05f}, {"specter", 1.05f}, {"spectre", 1.05f}, {"phantom", 1.05f}, {"banshee", 1.05f},
        // ordinary to heavy
        {"bandit", 1.05f}, {"minotaur", 1.1f}, {"otter", 1.15f}, {"salamander", 1.f}, {"newt", .9f},
        {"lurker", .9f}, {"crocodile", .85f}, {"gator", .85f}, {"scarab", .86f}, {"beetle", .88f},
        {"bear", .95f}, {"kraken", .8f}, {"leviathan", .82f}, {"toad", .85f}, {"frog", .95f}, {"mole", .8f},
        {"badger", .9f}, {"worm", .7f}, {"grub", .65f}, {"larva", .6f}, {"maggot", .6f}, {"crab", .72f},
        {"lobster", .74f}, {"scorpion", .9f}, {"tortoise", .55f}, {"turtle", .55f}, {"snail", .5f}, {"slug", .5f},
        {"slime", .72f}, {"ooze", .7f}, {"jelly", .68f}, {"blob", .7f}, {"sludge", .65f}, {"golem", .7f},
        {"colossus", .7f}, {"giant", .8f}, {"titan", .72f}, {"behemoth", .72f}, {"juggernaut", .75f}, {"engine", .7f},
        {"construct", .7f}, {"automaton", .74f}, {"sentinel", .72f}, {"statue", .65f}, {"idol", .65f},
        {"gargoyle", .9f}, {"troll", .86f}, {"ogre", .85f}, {"cyclops", .85f}, {"mammoth", .85f}, {"zombie", .7f},
        {"corpse", .7f}, {"ghoul", .85f}, {"mummy", .72f}, {"shambler", .7f}, {"abomination", .72f},
        {"skeleton", .9f}, {"lich", .9f}, {"ent", .62f}, {"treant", .62f}, {"stump", .6f}, {"root", .62f},
        {"bloom", .6f}, {"flower", .6f}, {"cap", .62f}, {"shroom", .62f}, {"mushroom", .62f}, {"puffball", .6f},
        {"fungus", .6f}, {"spore", .65f}, {"bramble", .65f}, {"vine", .62f}, {"boulder", .7f}, {"rock", .75f},
        {"stone", .75f}, {"crystal", .75f}, {"geode", .7f}, {"shell", .72f}, {"barnacle", .55f}, {"heap", .7f},
        {"pile", .7f}, {"mound", .65f},
    };
    count = int(sizeof(table) / sizeof(table[0]));
    return table;
}
// The pace a name gives, or 0 when it names no known kind. `limit`: its most characters (EntityData::name is 16,
// not always terminated); `cut`: the name may end in a word cut short, which may then begin a kind ("Coloss").
inline float namePace(const char *name, int limit, bool cut)
{
    if (!name || !*name)
        return 0.f;
    char low[64];
    int n = 0;
    for (; n < limit && n < 63 && name[n]; ++n)
        low[n] = char(std::tolower(static_cast<unsigned char>(name[n])));
    low[n] = 0;
    int count = 0;
    const Noun *table = nouns(count);
    float pace = 0.f;
    int bestAt = -1;
    for (int start = 0; start < n;) {
        while (start < n && !std::isalpha(static_cast<unsigned char>(low[start])))
            ++start;
        int end = start;
        while (end < n && std::isalpha(static_cast<unsigned char>(low[end])))
            ++end;
        const int length = end - start;
        for (int i = 0; i < count && length > 0; ++i) {
            const int wl = int(std::strlen(table[i].word));
            int at = -1;
            // whole words only: the short ones, and "moth" (not the "mother" of a brood mother)
            if (wl > length) {
                // longer than the word: only the cut last word can begin it (below)
            } else if (wl <= 3 || std::strcmp(table[i].word, "moth") == 0) {
                if (wl == length && std::strncmp(low + start, table[i].word, wl) == 0)
                    at = start;
            } else {
                for (int k = length - wl; k >= 0; --k)
                    if (std::strncmp(low + start + k, table[i].word, wl) == 0) {
                        at = start + k; // the last place in the word it appears (a compound's head)
                        break;
                    }
            }
            if (at < 0 && cut && end == n && length >= 4 && wl > length && !(wl <= 3) &&
                std::strncmp(table[i].word, low + start, length) == 0)
                at = start; // the last word, cut short
            if (at > bestAt) {
                bestAt = at;
                pace = table[i].pace;
            }
        }
        start = end;
    }
    return pace;
}

// The creature's own pace (0: keep Alpha's speed): its name's kind, else its race; a very big body a touch slower.
inline float pace(const Creature &c)
{
    const auto &e = c.m_entityData;
    const int tag = e.questZone[2];
    if ((tag & ~0xffff) == LegendTag || (tag & ~0xff) == FishTag || tag == hill::BossTag)
        return 0.f;
    const float race = racePace(e.race);
    if (race <= 0.f)
        return 0.f;
    // A dungeon body by its full name; any other by its synced one.
    const dungeon_bosses::Body *body = dungeon_bosses::bodyOf(c);
    const bool cut = strnlen(e.name, 16) >= 15;
    const float named = body ? namePace(body->foe.name, 63, false) : namePace(e.name, 16, cut);
    float p = named > 0.f ? named : race;
    const float width = e.appearance.size[0];
    if (width > 2.6f)
        p *= (std::max)(.85f, 1.f - .03f * (width - 2.6f));
    return std::clamp(p, MinPace, MaxPace);
}
// +0.4 % a level, at most +15 %.
inline float levelScale(const Creature &c)
{
    const float level = float((std::max)(1, int(c.m_entityData.level)));
    return (std::min)(LevelCeiling, 1.f + LevelStep * (level - 1.f));
}
// A hostile creature's walking speed (blocks a second; WorldUpdate doubles it when it runs), or `alpha` when it
// keeps Alpha's own. Cached on the creature (Mind::pace; recomputed when its race, level, name, tag or width
// changes).
inline float walk(Creature &c, float alpha)
{
    auto &m = c.m_foe;
    const auto &e = c.m_entityData;
    unsigned key = unsigned(e.appearance.size[0] * 16.f) * 2654435761u ^ unsigned(e.questZone[2]);
    for (int i = 0; i < 16 && e.name[i]; ++i)
        key = key * 31u + static_cast<unsigned char>(e.name[i]);
    if (m.paceRace != e.race + 1 || m.paceLevel != e.level || m.paceKey != key) {
        m.paceRace = e.race + 1;
        m.paceLevel = e.level;
        m.paceKey = key;
        const float p = pace(c);
        m.pace = p > 0.f ? 6.f * p * levelScale(c) : 0.f;
    }
    return m.pace > 0.f ? m.pace : alpha;
}

}
}
