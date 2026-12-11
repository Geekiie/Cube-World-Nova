// 2.2.18 enemy cries (the player on 2.2.17: "I found gnolls that use the roar thing, but the sound effect does not match
// their character. Make sure that roar sound effect is only used for REALLY big monster enemies. Small enemies like
// gnolls or anything else should have their own custom roar sound to fit their character").
//
// The big roar (Alpha's lich scream, which every roar and boss phase used) is kept for really big bodies only:
// giants, trolls, dragons, mammoths and the huge bosses. Every other roaring or war-crying kind has its own voice,
// synthesised procedurally once on the client into memory (Audio::pcmSound), like the 2.2.16 campfire crackle:
// a gnoll's yip-barks rising into a howl, a goblin's nasal shriek, a wolf's howl, an insect's chitter, an orc's
// war shout, a warrior's yell, a big cat's snarl, the wail of the dead, a lizard's hiss, a frog's croak, an imp's
// cackle, a monkey's hoots, a bull's bellow, a bird's screech, a slime's gurgle, a bat's chirps, a golem's grind.
//
// Host: roarOf / callOf pick the voice (and a pitch for the body's size and sex) for a SoundPacket. Client:
// GameController::playSound gives a voice id to load(), which makes the sound the first time it is heard. No
// file, no packet change (a voice is an ordinary SoundPacket.sound), no rand() (its own xorshift).
#pragma once
#include "cube/Audio.h"
#include "cube/FoeTelegraph.h"
#include "cube/DungeonBossRuntime.h" // 2.2.19: a dungeon body's full name (its kind) on any peer
#include "cube/RaceIds.h"
#include "cube/SoundIds.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace cube {
namespace cries {

// SoundPacket.sound ids (clear of Alpha's sounds and the other Nova voices; not an *Ids.h on purpose).
enum Voice {
    GnollBark = 0x6c40, GoblinShriek, WolfHowl, InsectChitter, OrcShout, WarCry, BeastSnarl, UndeadWail, LizardHiss,
    FrogCroak, ImpCackle, MonkeyHoot, BullBellow, BirdScreech, SlimeGurgle, BatScreech, GolemGrind,
    // 2.2.19 (the player: "I saw a crab with the same roar I mentioned before and it was stupid"): a crab's claw clicks
    // over a bubbling hiss; a tree's or a mushroom's woody creak.
    CrabClick, RootCreak, Last
};
inline bool voice(int id) { return id >= GnollBark && id < Last; }
inline const char *name(int id)
{
    static const char *const names[] = {"gnoll-bark", "goblin-shriek", "wolf-howl", "insect-chitter", "orc-shout",
                                        "war-cry", "beast-snarl", "undead-wail", "lizard-hiss", "frog-croak",
                                        "imp-cackle", "monkey-hoot", "bull-bellow", "bird-screech", "slime-gurgle",
                                        "bat-screech", "golem-grind", "crab-click", "root-creak"};
    static_assert(sizeof(names) / sizeof(names[0]) == Last - GnollBark, "one name per voice");
    return voice(id) ? names[id - GnollBark] : "";
}

// ---- host: which voice -----------------------------------------------------------------------------------
// 2.2.19: a really HUGE body (the big roar needs this and a roaring kind, voiceRoars).
inline bool bigBody(const Creature &c)
{
    const auto &s = c.m_entityData.appearance.size;
    return s[0] >= 3.f || s[2] >= 4.4f || (tell::bossBody(c) && s[0] >= 2.6f) || c.m_entityData.race == RaceDragon;
}
// 2.2.19: the voice a name's kind gives (the head noun, latest in the name: "Grotto Crab", "The Verdant Stag",
// "Lanternbark Ent"), or -1. A dungeon body is read from its full name (its rig is only the Alpha race it animates
// on: a crab on the sea-crab rig, a stag on the wolf rig, a moth on the hornet rig, a worm on the crocodile rig).
struct KindVoice {
    const char *word;
    int voice;
    float pitch;
};
inline int nameVoice(const char *name, int limit, float &pitch)
{
    static const KindVoice table[] = {
        {"crab", CrabClick, 1.f}, {"lobster", CrabClick, .92f}, {"claw", CrabClick, 1.05f}, {"pincer", CrabClick, 1.05f},
        {"scuttler", CrabClick, 1.15f}, {"barnacle", CrabClick, 1.2f}, {"shell", CrabClick, .95f},
        {"scorpion", InsectChitter, .85f}, {"spider", InsectChitter, 1.1f}, {"weaver", InsectChitter, 1.08f},
        {"spinner", InsectChitter, 1.1f}, {"beetle", InsectChitter, .95f}, {"scarab", InsectChitter, .9f},
        {"mantis", InsectChitter, 1.f}, {"moth", InsectChitter, 1.45f}, {"wasp", InsectChitter, 1.4f},
        {"hornet", InsectChitter, 1.35f}, {"fly", InsectChitter, 1.5f}, {"firefly", InsectChitter, 1.55f},
        {"gnat", InsectChitter, 1.6f}, {"tick", InsectChitter, 1.3f}, {"grub", SlimeGurgle, .85f},
        {"larva", SlimeGurgle, .9f}, {"worm", SlimeGurgle, .7f}, {"glowworm", SlimeGurgle, .85f},
        {"eel", LizardHiss, 1.1f}, {"serpent", LizardHiss, .9f}, {"snake", LizardHiss, 1.05f}, {"viper", LizardHiss, 1.1f},
        {"wyrm", LizardHiss, .72f}, {"naga", LizardHiss, .95f}, {"salamander", LizardHiss, 1.f}, {"newt", LizardHiss, 1.3f},
        {"lizard", LizardHiss, 1.1f}, {"gecko", LizardHiss, 1.3f}, {"crocodile", LizardHiss, .8f}, {"gator", LizardHiss, .8f},
        {"turtle", LizardHiss, .7f}, {"tortoise", LizardHiss, .66f},
        {"slime", SlimeGurgle, 1.f}, {"ooze", SlimeGurgle, .9f}, {"jelly", SlimeGurgle, 1.15f}, {"blob", SlimeGurgle, 1.f},
        {"sludge", SlimeGurgle, .8f}, {"squid", SlimeGurgle, .85f}, {"kraken", SlimeGurgle, .6f},
        {"octopus", SlimeGurgle, .8f}, {"maw", SlimeGurgle, .7f}, {"mimic", SlimeGurgle, .85f}, {"angler", SlimeGurgle, .8f},
        {"bat", BatScreech, 1.f}, {"dripwing", BatScreech, .9f}, {"harpy", BirdScreech, 1.05f}, {"hawk", BirdScreech, 1.f},
        {"owl", BirdScreech, .9f}, {"raven", BirdScreech, 1.1f}, {"crow", BirdScreech, 1.15f},
        {"golem", GolemGrind, 1.f}, {"colossus", GolemGrind, .8f}, {"sentinel", GolemGrind, .9f},
        {"construct", GolemGrind, 1.1f}, {"automaton", GolemGrind, 1.15f}, {"engine", GolemGrind, .9f},
        {"statue", GolemGrind, .95f}, {"gargoyle", GolemGrind, 1.1f}, {"rock", GolemGrind, 1.f}, {"stone", GolemGrind, 1.f},
        {"crystal", GolemGrind, 1.3f}, {"geode", GolemGrind, 1.2f},
        {"ent", RootCreak, .8f}, {"treant", RootCreak, .8f}, {"root", RootCreak, 1.f}, {"stump", RootCreak, 1.05f},
        {"bark", RootCreak, 1.f}, {"bramble", RootCreak, 1.1f}, {"thorn", RootCreak, 1.15f}, {"vine", RootCreak, 1.15f},
        {"bloom", RootCreak, 1.2f}, {"flower", RootCreak, 1.25f}, {"cap", RootCreak, 1.1f}, {"shroom", RootCreak, 1.15f},
        {"mushroom", RootCreak, 1.15f}, {"puffball", RootCreak, 1.2f}, {"fungus", RootCreak, 1.1f},
        {"spore", RootCreak, 1.25f}, {"dryad", RootCreak, 1.35f},
        {"stag", BullBellow, 1.15f}, {"hart", BullBellow, 1.15f}, {"deer", BullBellow, 1.25f}, {"elk", BullBellow, 1.f},
        {"ram", BullBellow, 1.2f}, {"boar", BullBellow, 1.3f}, {"bull", BullBellow, 1.f}, {"ox", BullBellow, .9f},
        {"mammoth", BullBellow, .7f}, {"wolf", WolfHowl, 1.f}, {"hound", WolfHowl, 1.05f}, {"jackal", WolfHowl, 1.2f},
        {"fox", WolfHowl, 1.3f}, {"cat", BeastSnarl, 1.1f}, {"lynx", BeastSnarl, 1.05f}, {"panther", BeastSnarl, 1.f},
        {"tiger", BeastSnarl, .92f}, {"lion", BeastSnarl, .9f}, {"bear", BeastSnarl, .75f}, {"rat", BeastSnarl, 1.6f},
        {"mole", BeastSnarl, 1.4f}, {"badger", BeastSnarl, 1.3f}, {"weasel", BeastSnarl, 1.55f},
        {"frog", FrogCroak, 1.f}, {"toad", FrogCroak, .85f},
        {"ghost", UndeadWail, 1.2f}, {"wraith", UndeadWail, 1.f}, {"shade", UndeadWail, 1.1f}, {"specter", UndeadWail, 1.15f},
        {"spectre", UndeadWail, 1.15f}, {"phantom", UndeadWail, 1.1f}, {"banshee", UndeadWail, 1.35f},
        {"wisp", UndeadWail, 1.45f}, {"lich", UndeadWail, .85f}, {"skeleton", UndeadWail, 1.15f}, {"zombie", UndeadWail, .9f},
        {"ghoul", UndeadWail, .95f}, {"mummy", UndeadWail, .85f},
        {"goblin", GoblinShriek, 1.f}, {"kobold", GoblinShriek, 1.2f}, {"imp", ImpCackle, 1.f}, {"monkey", MonkeyHoot, 1.f},
        {"ape", MonkeyHoot, .8f}, {"troll", OrcShout, .74f}, {"ogre", OrcShout, .72f}, {"giant", OrcShout, .7f},
        {"cyclops", OrcShout, .7f}, {"titan", OrcShout, .66f}, {"behemoth", OrcShout, .64f}, {"orc", OrcShout, 1.f},
        {"witch", ImpCackle, .9f}, {"hag", ImpCackle, .85f},
    };
    if (!name || !*name)
        return -1;
    char low[64];
    int n = 0;
    for (; n < limit && n < 63 && name[n]; ++n)
        low[n] = char(std::tolower(static_cast<unsigned char>(name[n])));
    low[n] = 0;
    int best = -1, bestAt = -1;
    float bestPitch = 1.f;
    for (int start = 0; start < n;) {
        while (start < n && !std::isalpha(static_cast<unsigned char>(low[start])))
            ++start;
        int end = start;
        while (end < n && std::isalpha(static_cast<unsigned char>(low[end])))
            ++end;
        const int length = end - start;
        for (const auto &k : table) {
            const int wl = int(std::strlen(k.word));
            int at = -1;
            if (wl > length) {
            } else if (wl <= 3) {
                if (wl == length && std::strncmp(low + start, k.word, wl) == 0)
                    at = start;
            } else {
                for (int j = length - wl; j >= 0; --j)
                    if (std::strncmp(low + start + j, k.word, wl) == 0) {
                        at = start + j;
                        break;
                    }
            }
            // a longer word that matches at the same place wins ("glowworm" over "worm")
            if (at > bestAt || (at >= 0 && at == bestAt && wl > 3)) {
                bestAt = at;
                best = k.voice;
                bestPitch = k.pitch;
            }
        }
        start = end;
    }
    if (best >= 0)
        pitch = bestPitch;
    return best;
}
// The voices that may swell into the big roar on a huge body (giants, trolls, mammoths, big beasts, big reptiles).
inline bool voiceRoars(int v)
{
    return v == OrcShout || v == BeastSnarl || v == BullBellow || v == WolfHowl || v == LizardHiss;
}
inline bool female(int race)
{
    switch (race) {
    case RaceElfFemale: case RaceHumanFemale: case RaceGoblinFemale: case RaceLizardmanFemale: case RaceDwarfFemale:
    case RaceOrcFemale: case RaceUndeadFemale: case RaceFrogmanFemale: case RaceNomadFemale: case RaceSylphFemale:
    case RaceMermaid:
    case RaceVulpinFemale: case RaceBarkinFemale: case RaceTidekinFemale: case RaceEmberkinFemale: case RacePlumekinFemale:
        return true;
    default:
        return false;
    }
}
// The voice of this kind of creature, with a pitch for its size and sex (and a little of its own).
inline int voiceOf(const Creature &c, float &pitch)
{
    const auto &e = c.m_entityData;
    int v = WarCry;
    float p = 1.f;
    // 2.2.19: a named kind first (a dungeon body by its full name, anyone else by the synced one).
    {
        float np = 1.f;
        const dungeon_bosses::Body *body = dungeon_bosses::bodyOf(c);
        const int named = body ? nameVoice(body->foe.name, 63, np) : nameVoice(e.name, 16, np);
        if (named >= 0) {
            v = named;
            p = np;
            goto shaped;
        }
    }
    switch (e.race) {
    case RaceGnoll: v = GnollBark; break;
    case RacePolarGnoll: v = GnollBark; p = .9f; break;
    case RaceGoblinMale: case RaceGoblinFemale: v = GoblinShriek; break;
    case RaceGnobold: v = GoblinShriek; p = 1.22f; break;
    case RaceWolf: case RaceCollie: case RaceShepherdDog: case RaceTerrier: case RaceScottishTerrier: v = WolfHowl; break;
    case RaceWerewolf: v = WolfHowl; p = .8f; break;
    case RaceInsectGuard: case RaceBarkBeetle: case RaceFireBeetle: case RaceLemonBeetle: case RaceSnoutBeetle:
    case RaceBiter: case RaceDevourer: case RaceSandHorror: case RaceSpikeCreature: v = InsectChitter; break;
    case RaceInsectoid: v = InsectChitter; p = 1.12f; break;
    case RaceFly: case RaceMidge: case RaceMosquito: case RaceHornet: case RaceBumblebee: v = InsectChitter; p = 1.4f; break;
    case RaceOrcMale: case RaceOrcFemale: v = OrcShout; break;
    case RaceOgre: case RaceTroll: case RaceDarkTroll: case RaceYeti: case RaceCyclops: case RaceRuneGiant:
    case RaceHellDemon: case RaceMammoth: v = OrcShout; p = .72f; break;
    case RaceElfMale: case RaceElfFemale: v = WarCry; p = 1.1f; break;
    case RaceDwarfMale: case RaceDwarfFemale: v = WarCry; p = .84f; break;
    case RaceAnubis: v = WarCry; p = .74f; break;
    case RacePanther: case RaceCat: case RaceBrownCat: case RaceWhiteCat: v = BeastSnarl; break;
    case RaceRaccoon: case RaceSquirrel: case RaceMole: case RacePorcupine: v = BeastSnarl; p = 1.55f; break;
    case RaceUndeadMale: case RaceUndeadFemale: case RaceZombie: case RaceVampire: case RaceFrightener: case RaceLich:
        v = UndeadWail; break;
    case RaceSkeleton: v = UndeadWail; p = 1.18f; break;
    case RaceSpectrino: v = UndeadWail; p = 1.45f; break;
    case RaceLizardmanMale: case RaceLizardmanFemale: v = LizardHiss; break;
    case RaceCrocodile: case RaceSaurian: v = LizardHiss; p = .78f; break;
    case RaceFrogmanMale: case RaceFrogmanFemale: v = FrogCroak; break;
    case RaceImp: v = ImpCackle; break;
    case RaceJester: v = ImpCackle; p = 1.14f; break;
    case RaceMonkey: v = MonkeyHoot; break;
    case RaceSkullBull: case RaceMinotaur: case RaceCinderHart: case RaceMammothCalf: case RaceCow: case RaceHorse:
    case RaceCamel: v = BullBellow; break;
    case RaceBullterrier: v = BullBellow; p = 1.45f; break;
    case RacePlainRunner: case RaceLeafRunner: case RaceSnowRunner: case RaceDesertRunner: v = BullBellow; p = 1.3f; break;
    case RaceHorus: case RaceSylphMale: case RaceSylphFemale: case RaceCrow: case RaceOwl: case RaceSeagull:
    case RaceParrot: v = BirdScreech; break;
    case RaceGreenSlime: case RacePinkSlime: case RaceYellowSlime: case RaceBlueSlime: v = SlimeGurgle; break;
    case RacePlantCreature: case RaceRadishCreature: case RaceOnionling: case RaceDesertOnionling: v = RootCreak; break;
    case RaceBat: v = BatScreech; break;
    case RaceGolem: case RaceEmberGolem: case RaceSnowGolem: case RaceRockling: v = GolemGrind; break;
    // 2.2.19: crabs click and hiss; turtles hiss low; walking plants creak.
    case RaceCrab: case RaceSeaCrab: v = CrabClick; break;
    case RaceTurtle: v = LizardHiss; p = .7f; break;
    case RaceLumenMoth: v = InsectChitter; p = 1.45f; break;
    default:
        v = (e.appearance.appearanceFlags & (1 << AppearanceFlagBiteAttack)) ? BeastSnarl : WarCry;
        break;
    }
shaped:
    if (female(e.race))
        p *= v == WarCry ? 1.42f : 1.18f;
    // Bigger bodies sound lower; each creature a little its own.
    p *= std::clamp(1.14f - .12f * (e.appearance.size[0] - 1.f), .74f, 1.25f);
    const unsigned h = unsigned(c.m_id) * 2654435761u;
    p *= 1.f + .012f * (float(int(h >> 28) % 7) - 3.f);
    pitch = p;
    return v;
}
// A roar or war cry (a roar special, a boss's phase, Alpha's scream): the big roar for really big bodies only.
// pitch comes in as the caller's (the big roar keeps it) and goes out as the voice's.
// 2.2.19: only a HUGE body of a roaring kind (giants, trolls, mammoths, big beasts, big reptiles, dragons); a huge
// crab, spider, slime, plant or golem uses its own voice, pitched low.
inline int roarOf(const Creature &c, float &pitch)
{
    float own = pitch;
    const int v = voiceOf(c, own);
    if (bigBody(c) && (voiceRoars(v) || c.m_entityData.race == RaceDragon))
        return SoundLichScream;
    pitch = own;
    return v;
}
// The shorter call (a pack's first-blow howl, an enrage): a huge roaring kind groans, the rest use their voice.
inline int callOf(const Creature &c, float &pitch)
{
    float own = pitch;
    const int v = voiceOf(c, own);
    if (bigBody(c) && (voiceRoars(v) || c.m_entityData.race == RaceDragon)) {
        pitch = .62f;
        return SoundMonsterGroan;
    }
    pitch = own;
    return v;
}
// 2.2.19: a fixed big-roar cue of a theme table (a keeper's stroke warning, a field species' call) said by this
// creature: its own voice unless it is a huge roaring kind.
inline void voiceCue(const Creature &c, int &sound, float &pitch)
{
    if (sound != SoundLichScream)
        return;
    sound = roarOf(c, pitch);
}

// ---- client: the synthesis -------------------------------------------------------------------------------
namespace synth {
constexpr unsigned Rate = 22050;
constexpr float Pi2 = 6.2831853f;
struct Rng {
    unsigned s = 0x2545f491u;
    float n()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(s >> 8) * (2.f / 16777216.f) - 1.f;
    }
    float u() { return .5f * (n() + 1.f); }
};
// A two-pole resonator (a formant or a body), normalised roughly by its bandwidth.
struct Reso {
    float y1 = 0.f, y2 = 0.f;
    float run(float x, float freq, float bw)
    {
        const float r = std::exp(-3.14159265f * bw / float(Rate));
        const float c = 2.f * r * std::cos(Pi2 * freq / float(Rate));
        const float y = (1.f - r) * x + c * y1 - r * r * y2;
        y2 = y1;
        y1 = y;
        return y;
    }
};
struct Low {
    float y = 0.f;
    float run(float x, float a) { return y += (x - y) * a; }
};
struct Osc {
    float ph = 0.f;
    float step(float f)
    {
        ph += f / float(Rate);
        ph -= std::floor(ph);
        return ph;
    }
    float saw(float f) { return 2.f * step(f) - 1.f; }
    float sine(float f) { return std::sin(Pi2 * step(f)); }
    float pulse(float f, float duty) { return step(f) < duty ? 1.f : -duty / (1.f - duty); }
};
// A piecewise-linear curve through (time, value) points.
inline float curve(float t, std::initializer_list<std::pair<float, float>> points)
{
    const std::pair<float, float> *prev = nullptr;
    for (const auto &p : points) {
        if (t <= p.first)
            return prev ? prev->second + (p.second - prev->second) * (t - prev->first) / (std::max)(1e-4f, p.first - prev->first)
                        : p.second;
        prev = &p;
    }
    return prev ? prev->second : 0.f;
}
// An envelope: a linear attack, then a release over the last `release` seconds of `length`.
inline float env(float t, float attack, float length, float release)
{
    if (t < 0.f || t > length)
        return 0.f;
    float a = attack > 0.f ? (std::min)(1.f, t / attack) : 1.f;
    if (t > length - release)
        a *= (std::max)(0.f, (length - t) / (std::max)(1e-4f, release));
    return a;
}
inline std::vector<float> frames(float seconds) { return std::vector<float>(unsigned(seconds * float(Rate)), 0.f); }
inline std::vector<short> finish(const std::vector<float> &v)
{
    float peak = .001f;
    for (float x : v)
        peak = (std::max)(peak, std::fabs(x));
    std::vector<short> pcm(v.size());
    const unsigned fade = Rate / 200;
    for (unsigned i = 0; i < v.size(); ++i) {
        float x = v[i] / peak * .74f;
        if (i < fade)
            x *= float(i) / float(fade);
        if (i + fade > v.size())
            x *= float(v.size() - i) / float(fade);
        pcm[i] = short(std::clamp(x, -1.f, 1.f) * 32767.f);
    }
    return pcm;
}
inline float at(unsigned i) { return float(i) / float(Rate); }

// Three short yip-barks, then a rising yip-howl.
inline std::vector<short> gnollBark()
{
    auto out = frames(1.1f);
    Rng r;
    Osc o, o2;
    Reso f1, f2, f3;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        float x = 0.f;
        for (int b = 0; b < 3; ++b) {
            const float s = t - .15f * b;
            if (s >= 0.f && s < .1f) {
                const float f0 = 560.f - 2000.f * s + 40.f * b;
                const float src = o.saw(f0) * .75f + r.n() * .35f;
                const float e = (std::min)(1.f, s / .006f) * std::exp(-s / .032f);
                x += (f1.run(src, 850.f, 160.f) * 1.4f + f2.run(src, 1750.f, 230.f)) * e;
            }
        }
        const float h = t - .46f;
        if (h >= 0.f) {
            const float f0 = curve(h, {{0.f, 470.f}, {.18f, 900.f}, {.45f, 800.f}, {.64f, 610.f}}) *
                             (1.f + .03f * std::sin(Pi2 * 7.f * h));
            const float src = o2.saw(f0) * .5f + std::sin(Pi2 * o2.ph) * .5f + r.n() * .1f;
            const float e = env(h, .03f, .64f, .22f) * .8f;
            x += (f3.run(src, curve(h, {{0.f, 720.f}, {.64f, 520.f}}), 180.f) * 1.6f + src * .18f) * e;
        }
        out[i] = x;
    }
    return finish(out);
}
// A high, nasal, warbling shriek.
inline std::vector<short> goblinShriek()
{
    auto out = frames(.62f);
    Rng r;
    Osc o;
    Reso f1, f2, f3;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float f0 = curve(t, {{0.f, 940.f}, {.14f, 1360.f}, {.62f, 1080.f}}) * (1.f + .05f * std::sin(Pi2 * 11.f * t));
        const float src = o.pulse(f0, .2f) + r.n() * .22f;
        const float x = f1.run(src, 1050.f, 220.f) * .8f + f2.run(src, 2600.f, 260.f) * 1.2f + f3.run(src, 3600.f, 300.f) * .7f;
        out[i] = x * env(t, .015f, .62f, .16f);
    }
    return finish(out);
}
// A long wolf howl: a rise, a held note with a slow vibrato, a fall.
inline std::vector<short> wolfHowl()
{
    auto out = frames(2.35f);
    Rng rng; Osc throat; Reso muzzle, mouth; Low breath;
    for (unsigned i=0;i<out.size();++i) {
        const float t=at(i);
        const float pitch=curve(t,{{0.f,168.f},{.13f,210.f},{.46f,336.f},{.89f,378.f},{1.5f,356.f},{1.97f,307.f},{2.35f,201.f}});
        throat.step(pitch*(1.f+.006f*std::sin(t*16.f)+.004f*std::sin(t*24.f)));
        const float glottis=std::tanh(2.6f*std::sin(Pi2*throat.ph))+.25f*std::sin(2.f*Pi2*throat.ph);
        const float air=breath.run(rng.n(),.12f);
        const float opening=curve(t,{{0.f,980.f},{.43f,860.f},{1.12f,670.f},{2.35f,530.f}});
        out[i]=env(t,.16f,2.35f,.46f)*(.48f*glottis+.72f*muzzle.run(glottis,opening,175.f)
            +.31f*mouth.run(glottis,1380.f,250.f)+.12f*air);
    }
    return finish(out);
}
// Rapid clicks over a dry buzz.
inline std::vector<short> insectChitter()
{
    auto out = frames(.8f);
    Rng r;
    Osc buzz;
    Reso click, body;
    float nextClick = 0.f, clickAt = -1.f, clickFreq = 3800.f, clickAmp = 1.f;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        if (t >= nextClick) {
            clickAt = t;
            clickFreq = 3500.f + 700.f * r.u();
            clickAmp = .6f + .4f * r.u();
            nextClick = t + 1.f / curve(t, {{0.f, 26.f}, {.4f, 40.f}, {.8f, 30.f}});
        }
        const float s = t - clickAt;
        const float burst = s >= 0.f && s < .006f ? r.n() * clickAmp * (1.f - s / .006f) : 0.f;
        const float hum = buzz.saw(150.f) * (.5f + .5f * std::sin(Pi2 * 33.f * t)) * .25f;
        out[i] = (click.run(burst, clickFreq, 420.f) * 2.4f + body.run(hum, 1200.f, 300.f)) * env(t, .05f, .8f, .16f);
    }
    return finish(out);
}
// A low, rough "hraagh" with a growl in it.
inline std::vector<short> orcShout()
{
    auto out = frames(.82f);
    Rng r;
    Osc o, sub;
    Reso f1, f2, f3;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float f0 = curve(t, {{0.f, 112.f}, {.2f, 162.f}, {.5f, 150.f}, {.82f, 104.f}});
        const float growl = 1.f - .3f * (.5f + .5f * std::sin(Pi2 * 28.f * t));
        const float voiced = (std::min)(1.f, (std::max)(0.f, (t - .03f) / .06f));
        const float src = (o.saw(f0) + sub.saw(f0 * .5f) * .3f) * voiced * growl + r.n() * (.15f + .5f * (1.f - voiced));
        const float x = f1.run(src, curve(t, {{0.f, 500.f}, {.12f, 720.f}}), 120.f) * 1.3f + f2.run(src, 1150.f, 150.f) +
                        f3.run(src, 2450.f, 220.f) * .55f;
        out[i] = x * env(t, .04f, .82f, .22f);
    }
    return finish(out);
}
// A warrior's yell: "yaaah".
inline std::vector<short> warCry()
{
    auto out = frames(.76f);
    Rng r;
    Osc o;
    Reso f1, f2, f3;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float f0 = curve(t, {{0.f, 205.f}, {.24f, 292.f}, {.76f, 248.f}}) * (1.f + .02f * std::sin(Pi2 * 5.5f * t));
        const float src = o.saw(f0) + r.n() * .08f;
        const float x = f1.run(src, curve(t, {{0.f, 310.f}, {.13f, 760.f}}), 110.f) * 1.2f +
                        f2.run(src, curve(t, {{0.f, 2200.f}, {.13f, 1250.f}}), 160.f) + f3.run(src, 2650.f, 240.f) * .5f;
        out[i] = x * env(t, .035f, .76f, .2f);
    }
    return finish(out);
}
// A big cat's deep growl rising into a snarl.
inline std::vector<short> beastSnarl()
{
    auto out = frames(.86f);
    Rng r;
    Osc o;
    Reso body, bright;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float snarl = (std::min)(1.f, (std::max)(0.f, (t - .3f) / .12f));
        const float f0 = curve(t, {{0.f, 82.f}, {.3f, 92.f}, {.45f, 140.f}, {.86f, 118.f}});
        const float pulse = .55f + .45f * std::sin(Pi2 * curve(t, {{0.f, 22.f}, {.86f, 30.f}}) * t);
        const float src = (o.saw(f0) * .7f + r.n() * .6f) * pulse;
        const float x = body.run(src, 380.f, 160.f) * (1.4f - .6f * snarl) + bright.run(src, 950.f, 300.f) * 1.3f * snarl;
        out[i] = x * env(t, .06f, .86f, .2f);
    }
    return finish(out);
}
// The breathy, wavering wail of the dead.
inline std::vector<short> undeadWail()
{
    auto out = frames(1.3f);
    Rng r;
    Osc o;
    Reso f1, f2;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float f0 = curve(t, {{0.f, 168.f}, {.5f, 232.f}, {1.3f, 138.f}}) * (1.f + .07f * std::sin(Pi2 * 3.f * t));
        const float src = (o.saw(f0) * .5f + std::sin(Pi2 * o.ph) * .5f) + r.n() * .4f;
        const float x = f1.run(src, 330.f, 90.f) * 1.4f + f2.run(src, 760.f, 120.f);
        out[i] = x * env(t, .25f, 1.3f, .42f);
    }
    return finish(out);
}
// A swelling hiss ending in a rattle.
inline std::vector<short> lizardHiss()
{
    auto out = frames(.76f);
    Rng r;
    Low lp;
    Reso hiss;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float n = r.n();
        const float high = n - lp.run(n, .45f);
        const float rattle = t > .45f ? .5f + .5f * std::sin(Pi2 * 38.f * t) : 1.f;
        out[i] = (hiss.run(high, 4200.f, 1500.f) * 2.f + high * .3f) * rattle * env(t, .2f, .76f, .14f);
    }
    return finish(out);
}
// Three deep croaks.
inline std::vector<short> frogCroak()
{
    auto out = frames(.66f);
    Osc o;
    Reso f1, f2;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        float x = 0.f;
        for (int c = 0; c < 3; ++c) {
            const float s = t - .22f * c;
            if (s >= 0.f && s < .17f) {
                const float src = o.pulse(92.f - 8.f * c, .12f) * (.6f + .4f * std::sin(Pi2 * 55.f * s));
                x += (f1.run(src, 420.f, 80.f) * 1.5f + f2.run(src, 1100.f, 200.f) * .6f) * env(s, .015f, .17f, .07f);
            }
        }
        out[i] = x;
    }
    return finish(out);
}
// A quick cackle, "ha-ha-ha-ha-ha-ha".
inline std::vector<short> impCackle()
{
    auto out = frames(.7f);
    Rng r;
    Osc o;
    Reso f1, f2;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const int k = (std::min)(5, int(t / .105f));
        const float s = t - .105f * k;
        const float f0 = 525.f - 18.f * k;
        const float voiced = s > .012f && s < .075f ? 1.f : 0.f;
        const float aspir = s < .014f ? 1.f : 0.f;
        const float src = o.saw(f0) * voiced + r.n() * (.08f + .6f * aspir);
        const float x = f1.run(src, 860.f, 140.f) * 1.3f + f2.run(src, 1650.f, 200.f);
        out[i] = x * env(s, .008f, .085f, .03f);
    }
    return finish(out);
}
// "Hoo, hoo, HAA".
inline std::vector<short> monkeyHoot()
{
    auto out = frames(.72f);
    Osc o;
    Reso f1;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        float x = 0.f;
        for (int c = 0; c < 3; ++c) {
            const float s = t - .2f * c;
            const float len = c == 2 ? .3f : .15f;
            if (s >= 0.f && s < len) {
                const float f0 = c == 2 ? curve(s, {{0.f, 520.f}, {.08f, 720.f}, {.3f, 610.f}}) : 380.f + 40.f * c + 120.f * s;
                const float src = o.sine(f0) + .3f * std::sin(2.f * Pi2 * o.ph);
                const float formant = c == 2 ? 900.f : 420.f;
                x += (src * .6f + f1.run(src, formant, 200.f) * 1.4f) * env(s, .02f, len, .06f);
            }
        }
        out[i] = x;
    }
    return finish(out);
}
// A bull's rough bellow, "mmmRAAH".
inline std::vector<short> bullBellow()
{
    auto out = frames(1.1f);
    Rng r;
    Osc o;
    Reso f1, f2;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float f0 = curve(t, {{0.f, 88.f}, {.3f, 122.f}, {1.1f, 80.f}});
        const float rough = 1.f - .25f * (.5f + .5f * std::sin(Pi2 * 18.f * t));
        const float src = o.saw(f0) * rough + r.n() * .1f;
        const float x = f1.run(src, curve(t, {{0.f, 340.f}, {.3f, 660.f}}), 110.f) * 1.3f +
                        f2.run(src, curve(t, {{0.f, 700.f}, {.3f, 1100.f}}), 160.f);
        out[i] = x * env(t, .08f, 1.1f, .3f);
    }
    return finish(out);
}
// A falling screech.
inline std::vector<short> birdScreech()
{
    auto out = frames(.56f);
    Rng r;
    Osc o;
    Reso f1;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float f0 = 2400.f * std::pow(.62f, t / .56f) * (1.f + .04f * std::sin(Pi2 * 25.f * t));
        const float src = o.saw(f0) + r.n() * .2f;
        out[i] = (f1.run(src, 3000.f, 800.f) * 1.5f + src * .15f) * env(t, .012f, .56f, .18f);
    }
    return finish(out);
}
// Wet bubbles.
inline std::vector<short> slimeGurgle()
{
    auto out = frames(.66f);
    Rng r;
    Low bed;
    float start = 0.f, len = .03f, from = 220.f, to = 480.f, amp = 1.f, next = 0.f;
    Osc o;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        if (t >= next) {
            start = t;
            len = .025f + .02f * r.u();
            from = 180.f + 160.f * r.u();
            to = from * (1.6f + .8f * r.u());
            amp = .5f + .5f * r.u();
            next = t + .035f + .025f * r.u();
        }
        const float s = t - start;
        const float bubble = s < len ? o.sine(from + (to - from) * s / len) * amp * std::exp(-s / (len * .45f)) : 0.f;
        out[i] = (bubble + bed.run(r.n(), .04f) * .6f) * env(t, .04f, .66f, .14f);
    }
    return finish(out);
}
// High downward chirps.
inline std::vector<short> batScreech()
{
    auto out = frames(.46f);
    Osc o;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const int k = int(t / .072f);
        const float s = t - .072f * k;
        const float x = s < .036f ? o.sine(6600.f - 85000.f * s) * env(s, .004f, .036f, .012f) : 0.f;
        out[i] = x * (k < 6 ? 1.f : 0.f);
    }
    return finish(out);
}
// Stone grinding on stone: a deep rumble with gritty clicks.
inline std::vector<short> golemGrind()
{
    auto out = frames(.92f);
    Rng r;
    Low a, b;
    Reso grit;
    float clickAt = -1.f, next = 0.f;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        if (t >= next) {
            clickAt = t;
            next = t + .02f + .05f * r.u();
        }
        const float rumble = b.run(a.run(r.n(), .05f), .05f) * 9.f * (.6f + .4f * std::sin(Pi2 * 6.f * t));
        const float s = t - clickAt;
        const float click = s >= 0.f && s < .01f ? r.n() * (1.f - s / .01f) : 0.f;
        out[i] = (rumble + grit.run(click, 700.f, 260.f) * 1.8f) * env(t, .08f, .92f, .25f);
    }
    return finish(out);
}

// 2.2.19: a crab: dry claw clicks in pairs over a wet bubbling hiss.
inline std::vector<short> crabClick()
{
    auto out = frames(.82f);
    Rng r;
    Low lp, bub;
    Reso shell, wet;
    float clickAt = -1.f, next = .02f;
    int pair = 0;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        if (t >= next) {
            clickAt = t;
            next = t + (++pair % 2 ? .045f : .11f + .07f * r.u());
        }
        const float n = r.n();
        const float s = t - clickAt;
        const float click = s >= 0.f && s < .006f ? n * (1.f - s / .006f) : 0.f;
        const float hiss = (n - lp.run(n, .35f)) * (.25f + .2f * std::sin(Pi2 * 9.f * t)) * env(t, .1f, .82f, .3f);
        const float bubble = wet.run(bub.run(r.n(), .08f) * (r.u() < .012f ? 30.f : 1.f), 900.f + 500.f * r.u(), 180.f);
        out[i] = shell.run(click, 2600.f, 700.f) * 3.2f + click * .6f + hiss * .7f + bubble * .5f * env(t, .05f, .82f, .2f);
    }
    return finish(out);
}
// 2.2.19: a tree or a big mushroom: a slow woody creak with a groan under it.
inline std::vector<short> rootCreak()
{
    auto out = frames(1.15f);
    Rng r;
    Reso body, grain;
    Osc low;
    float tickAt = 0.f;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float rate = curve(t, {{0.f, 38.f}, {.5f, 22.f}, {1.15f, 30.f}});
        if (t - tickAt >= 1.f / rate)
            tickAt = t;
        const float s = t - tickAt;
        const float tick = s < .004f ? r.n() * (1.f - s / .004f) : 0.f;
        const float groan = low.saw(curve(t, {{0.f, 70.f}, {.6f, 58.f}, {1.15f, 64.f}}));
        out[i] = (grain.run(tick, 1400.f, 500.f) * 2.4f + body.run(groan, 240.f, 120.f) * .5f) * env(t, .15f, 1.15f, .35f);
    }
    return finish(out);
}

inline std::vector<short> make(int id)
{
    switch (id) {
    case GnollBark: return gnollBark();
    case GoblinShriek: return goblinShriek();
    case WolfHowl: return wolfHowl();
    case InsectChitter: return insectChitter();
    case OrcShout: return orcShout();
    case WarCry: return warCry();
    case BeastSnarl: return beastSnarl();
    case UndeadWail: return undeadWail();
    case LizardHiss: return lizardHiss();
    case FrogCroak: return frogCroak();
    case ImpCackle: return impCackle();
    case MonkeyHoot: return monkeyHoot();
    case BullBellow: return bullBellow();
    case BirdScreech: return birdScreech();
    case SlimeGurgle: return slimeGurgle();
    case BatScreech: return batScreech();
    case GolemGrind: return golemGrind();
    case CrabClick: return crabClick();
    case RootCreak: return rootCreak();
    default: return {};
    }
}
}

// The audio id of a voice, made the first time it is asked for (client; GameController::playSound).
inline int load(Audio &audio, int id)
{
    if (!voice(id))
        return 0;
    const std::string key = std::string("nova-cry-") + name(id);
    if (const int known = audio.pcmSound(key, nullptr, 0, synth::Rate))
        return known;
    const auto pcm = synth::make(id);
    return pcm.empty() ? 0 : audio.pcmSound(key, pcm.data(), unsigned(pcm.size()), synth::Rate);
}

}
}
