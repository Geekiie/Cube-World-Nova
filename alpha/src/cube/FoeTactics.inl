// 2.2.15 enemy tactics (the player's combat brief): how hostile creatures fight once they have a target.
// Included by CombatBehavior.cpp inside namespace cube. Host only; the memory is Creature::m_foe (FoeMind.h).
//
// Every enemy resolves to a family (beasts, chargers, insects, brawlers, shield bearers, marksmen, casters,
// brutes, fliers, slimes, undead, shells) from its race and kit, so every Nova variant (they are Alpha races
// with their own names, tints and tags) inherits a profile. A profile says how far the creature keeps off,
// how much it circles, how long it stalks before it commits, how many hits its strings have and the gaps
// between them, how long it winds up, how long it stands open afterwards, how often it dodges or guards
// against a swing it sees coming, when it runs and how clever its target choice is.
//
// Two ways of fighting:
// - own: the tactics pick each hit (beasts, insects, brawlers, shields, slimes, undead): stalk, close in,
//   a short wind-up, a 1-4 hit string with uneven gaps (quick-quick-pause, delayed last blows, lunges),
//   then a recovery window the player can punish.
// - paced: Alpha's per-race attack choice stays (golems, giants, trolls, dragons, crabs, casters, archers,
//   saurians ...), but only inside an attack window. Between windows the creature repositions (archers and
//   casters keep their distance and strafe, brutes circle slowly) and after a window it stands open.
// Specials (one per fitting race, more for bosses) are telegraphed (a wind-up pose or coil, a cue sound and
// coloured motes) and dangerous on purpose; each has a skill counter: dodge or roll at the last moment
// (charge, pounce, grab), jump or leave the ring (leap, bounce), leave the marked spot (spit, web), break
// line of sight (spit, web, roar), block or roll (roar), flank the shield (shield wall) or interrupt the
// wind-up with a big enough blow.
// Bosses change at 66 % and 33 % health: a roar, then faster windows, enrage and a call to nearby allies.
// Targets are scored (threat share, distance, healers, ranged, the wounded, recent damage, taunts, revivers)
// on a staggered clock with a per-tick budget.

namespace foe {

enum Family : unsigned char {
    None, Beast, Charger, Insect, Brawler, Duelist, Marksman, Caster, Brute, Flier, Slime, Undead, Shell, FamilyCount
};
enum Phase : unsigned char { Idle, Approach, Stalk, Close, Windup, String, Recover, Evade, Guard, Flee, Regroup, Special,
                             Withdraw /* 2.2.16: backs off after a string (bite-and-retreat) or a feint */,
                             ArtPhase /* 2.2.19: a curated ability runs (FoeArts.inl) */ };
enum Skill : unsigned char {
    NoSkill, Charge, Leap, Spit, Web, Roar, ShieldWall, Pounce, Dive, Grab, Drain, Blink, Bounce,
    Sweep, // 2.2.16: a slow, wide frontal sweep of the heavy bodies (golems, giants, minotaurs)
    SkillCount
};
enum Verdict { Pass = 0, Hold = 1 };
static_assert(Special == tell::TacticsSpecialPhase, "FoeTelegraph.inl reads the special phase");

struct Profile {
    float spacing;           // standoff: a multiple of melee reach (marksmen, casters, fliers: blocks)
    float strafe;            // 0..1 how much it circles while it waits
    short stalkMin, stalkMax; // ms between commitments
    unsigned char comboMin, comboMax;
    short gap[4];            // ms after each hit of a string (pattern; the third is the delayed blow)
    short windup;            // ms of telegraph before a string
    short recover;           // ms standing open after a string or an attack window
    float dodge;             // chance to react to a swing it sees coming
    float block;             // chance to guard instead (shields, shells)
    float feint;             // chance a commitment is a feint
    float smart;             // 0..1 target choice
    float lunge;             // forward push on a string's hits (blocks per second)
    bool own;                // tactics pick the hits; false: Alpha picks inside windows
};

inline const Profile &profile(int family)
{
    static const Profile table[FamilyCount] = {
        // spacing strafe stalk      combo gaps                    windup recover dodge block feint smart lunge own
        {0.f, 0.f, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0.f, 0.f, 0.f, 0.f, 0.f, false},                 // None
        // 2.2.16 (the player: "enemies dash way too much"): every dodge chance is lower and each style
        // decides HOW it evades (Style::step); only agile kinds ever dash, and rarely (dashCd).
        {2.2f, .8f, 900, 2200, 2, 3, {130, 420, 650, 0}, 380, 650, .20f, 0.f, .30f, .30f, 9.f, true},   // Beast
        {3.0f, .4f, 1200, 2600, 1, 2, {520, 640, 0, 0}, 520, 950, .05f, 0.f, .15f, .15f, 12.f, true},  // Charger
        {1.8f, .9f, 500, 1400, 2, 4, {90, 110, 360, 0}, 300, 750, .25f, 0.f, .40f, .20f, 7.f, true},    // Insect
        {1.7f, .7f, 900, 2300, 2, 3, {170, 280, 520, 0}, 320, 800, .18f, 0.f, .35f, .60f, 6.f, true},   // Brawler
        {1.5f, .6f, 1100, 2500, 2, 3, {210, 320, 560, 0}, 360, 720, .10f, .55f, .20f, .60f, 5.f, true}, // Duelist
        {15.f, .9f, 1100, 2300, 1, 3, {0, 0, 0, 0}, 0, 650, .22f, 0.f, 0.f, .85f, 0.f, false},          // Marksman
        {13.f, .7f, 1300, 2600, 1, 2, {0, 0, 0, 0}, 0, 900, .18f, 0.f, 0.f, .90f, 0.f, false},          // Caster
        {1.6f, .25f, 1400, 3000, 1, 3, {450, 650, 900, 0}, 650, 1300, 0.f, 0.f, .10f, .25f, 8.f, false},// Brute
        {6.f, 1.f, 1200, 2500, 1, 2, {0, 0, 0, 0}, 0, 1100, .20f, 0.f, 0.f, .30f, 0.f, false},          // Flier
        {2.0f, .3f, 700, 1600, 1, 2, {620, 0, 0, 0}, 450, 900, 0.f, 0.f, 0.f, 0.f, 10.f, true},         // Slime
        {1.2f, .15f, 200, 700, 2, 3, {300, 520, 0, 0}, 450, 1000, .05f, 0.f, 0.f, .15f, 4.f, true},     // Undead
        {1.6f, .3f, 1000, 2200, 1, 2, {420, 0, 0, 0}, 400, 900, 0.f, .60f, 0.f, .10f, 0.f, false},      // Shell
    };
    return table[family < FamilyCount ? family : 0];
}

// ---- 2.2.16 fighting styles (the player: "each enemy should have their own distinct fighting style ... how they
// move around, what attacks and unique abilities they have, and how they react") ---------------------------
// A family says how a body fights (reach, strings, wind-ups); the style says how THIS creature does it, from
// what it is: wolves circle to your back and bite-and-retreat, boars and bulls charge in lines, spiders lurk
// off and web, golems and giants walk in slowly and sweep, slimes bounce and split, bats swoop, archers kite,
// the dead shamble then lunge, sheep run. Every Alpha race maps to one (styleIdOf); a Nova variant (an elite,
// a floor's themed foe, a night group, a field species) is an Alpha race and inherits its race's style, with
// big bodies (themed giants) losing their hops and dashes.
enum Move : unsigned char {
    MoveCircle,  // holds its distance and circles (the 2.2.15 default)
    MovePack,    // circles wide toward the target's back: a pack flanks and surrounds
    MoveRush,    // hangs back at charging distance and comes in on straight lines
    MoveLurk,    // keeps well off and nearly still, then strikes (web, lunge) and backs off again
    MoveHeavy,   // walks in slowly, barely circles, never hurries
    MoveHop,     // moves in hops (slimes, frogs, radishes)
    MoveSwoop,   // hovers over, dives through and climbs away
    MoveKite,    // keeps its range: backs off while facing you when you close in
    MoveShamble, // a slow straight shuffle, then a lunge from a few steps out
    MoveSkitter, // quick zig-zag darting (beetles, insects)
    MoveTimid,   // farm animals and pets: a bite or kick back, then off (prey just runs)
    MoveErratic, // jittery hit-and-run (goblins, imps, monkeys, critters, the jester)
    MoveSidle    // moves sideways round you (crabs)
};
enum Step : unsigned char {
    StepNone,    // never evades (big, slow, rooted or simply not the kind)
    StepShuffle, // a short sidestep on its feet
    StepHop,     // a spring back or aside (beasts, insects, frogs, slimes)
    StepDash,    // a quick low dash, then a follow-up (agile humanoids, big cats, rogues, some insects); rare
    StepRoll,    // a dodge roll (desert nomads)
    StepBlink    // a magical blink (casters, the jester, the frightener)
};
enum React : unsigned char {
    ReactHowl = 1,    // the first blow of a fight calls the pack (wolves, gnolls, goblins, monkeys)
    ReactRecoil = 2,  // a hit while it is open makes it hop back (insects, slimes, lizards)
    ReactRiposte = 4, // a hit while it squares up is answered at once (humans, dwarves, orcs, bulls)
    ReactBristle = 8, // quills: a melee hit pricks the striker (porcupines, spike creatures)
    ReactPanic = 16,  // prey: any hit sends it running
    ReactSplit = 32   // slimes: a big one splits in two when badly hurt
};
constexpr unsigned char KeepSkill = 0xff; // a style special of KeepSkill: the race/family choice (skillOf)

struct Style {
    unsigned char move, step, hitRun, react; // hitRun 0 never, 1 about half the strings, 2 every string
    unsigned char special, extra;            // its special (KeepSkill: skillOf) and a second one it alternates
    float dodge;   // x the family's dodge chance
    float pace;    // x movement acceleration while positioning
    float spacing; // x the family's standoff
    float strafe;  // circling amount (<0: the family's)
    float stalk;   // x the wait between commitments
    float flee;    // health share where it runs once (<0: the race default; >=1: always runs, prey)
    float enrage;  // health share where it enrages (<0: the 2.2.15 rule; 0: never)
    float skillCd; // x its special's cooldown
};

enum StyleId : unsigned char {
    SDefault, SElf, SHuman, SGoblin, SBandit, SLizard, SDwarf, SOrc, SFrogman, SShambler, SSkeleton, SCaster,
    SGnoll, SGnobold, SSpider, SQuills, SImp, SMonkey, SNomad, SGuardian, SHawk, SJester, SWolf, SBigCat,
    SWerewolf, SCrocodile, SCritter, SDog, SHouseCat, SHoofed, SPrey, SCharger, SRunner, SBigHoof, SInsect,
    SBeetle, SBurrower, SFlier, SBat, SSlime, SRoot, SSprout, SBrute, SGolem, SMinotaur, SCrab, STurtle,
    SVampire, SFrightener, SArcher, SArcherAgile, SMerfolk, SDuelist, SSpitter, SWisp,
    // 2.2.19 (notes2219\rosters.md): the dungeon rosters' group duties (DungeonBosses.h RosterStyle, rosterStyle)
    SLobber, SAmbusher, SBulwark, SMender, SHexer, SSwarmer, SChampion, SSkirmisher, SBerserker,
    SFlock, // patch 714: a flock of chickens roused against whoever struck one of them
    StyleCount
};

inline const Style &style(int id)
{
    constexpr unsigned char K = KeepSkill, N = NoSkill;
    static const Style table[StyleCount] = {
        //  move         step         hr react                      sp      extra  dodge pace spac strafe stalk flee enr  cd
        {MoveCircle,  StepShuffle, 0, 0,                          K,      N,     .8f, 1.f, 1.f, -1.f, 1.f, -1.f, -1.f, 1.f},  // SDefault
        {MoveCircle,  StepDash,    1, 0,                          K,      N,    1.1f, 1.1f, 1.1f, -1.f, .9f, -1.f, -1.f, 1.f}, // SElf
        {MoveCircle,  StepShuffle, 0, ReactRiposte,               K,      N,     .9f, 1.f, 1.f, -1.f, 1.f, -1.f, -1.f, 1.f},  // SHuman
        {MoveErratic, StepDash,    1, ReactHowl,                  K,      N,    1.1f, 1.15f, 1.f, .9f, .8f, .28f, -1.f, 1.f}, // SGoblin
        {MoveCircle,  StepDash,    1, 0,                          K,      N,    1.f, 1.05f, 1.f, -1.f, .9f, .2f, -1.f, 1.f},  // SBandit
        {MoveCircle,  StepHop,     1, ReactRecoil,                Pounce, N,     .9f, 1.05f, 1.1f, -1.f, 1.f, -1.f, -1.f, .9f}, // SLizard
        {MoveCircle,  StepShuffle, 0, ReactRiposte,               K,      N,     .45f, .85f, .9f, .35f, 1.1f, -1.f, -1.f, 1.f}, // SDwarf
        {MoveCircle,  StepNone,    0, ReactRiposte,               K,      Leap,  .3f, 1.05f, .85f, .4f, .6f, -1.f, .5f, 1.f}, // SOrc
        {MoveHop,     StepHop,     0, ReactRecoil,                Leap,   N,     .9f, 1.f, 1.1f, -1.f, 1.f, -1.f, -1.f, .8f}, // SFrogman
        {MoveShamble, StepNone,    0, 0,                          K,      N,     0.f, .55f, 1.f, .1f, .7f, 0.f, -1.f, 1.f},   // SShambler
        {MoveShamble, StepShuffle, 0, 0,                          K,      N,     .35f, .85f, 1.f, .2f, .8f, 0.f, -1.f, 1.f},  // SSkeleton
        {MoveKite,    StepBlink,   0, 0,                          K,      N,     .9f, 1.f, 1.f, -1.f, 1.f, -1.f, -1.f, 1.f},  // SCaster
        {MovePack,    StepHop,     1, ReactHowl,                  Roar,   N,     .7f, 1.05f, 1.1f, -1.f, .9f, -1.f, .5f, 1.f}, // SGnoll
        {MoveErratic, StepHop,     2, 0,                          K,      N,    1.f, 1.1f, 1.f, -1.f, .8f, .3f, -1.f, 1.f},   // SGnobold
        {MoveLurk,    StepDash,    2, ReactRecoil,                Web,    N,    1.f, 1.05f, 3.4f, .15f, 1.4f, -1.f, -1.f, .6f}, // SSpider
        {MoveCircle,  StepNone,    0, ReactBristle,               K,      N,     0.f, .8f, 1.f, .3f, 1.1f, -1.f, -1.f, 1.f},  // SQuills
        {MoveErratic, StepDash,    2, 0,                          K,      N,    1.2f, 1.15f, 1.1f, 1.f, .7f, .3f, -1.f, 1.f}, // SImp
        {MoveErratic, StepHop,     2, ReactHowl,                  K,      N,    1.1f, 1.1f, 1.1f, 1.f, .7f, .3f, -1.f, 1.f},  // SMonkey
        {MoveCircle,  StepRoll,    1, ReactRiposte,               K,      N,    1.f, 1.f, 1.f, -1.f, 1.f, .15f, -1.f, 1.f},   // SNomad
        {MoveHeavy,   StepShuffle, 0, ReactRiposte,               Leap,   Sweep, .3f, .85f, 1.f, .3f, 1.f, 0.f, .4f, .9f},  // SGuardian
        {MoveCircle,  StepDash,    1, 0,                          K,      N,    1.1f, 1.15f, 1.2f, -1.f, .9f, -1.f, -1.f, 1.f}, // SHawk
        {MoveErratic, StepBlink,   2, 0,                          Blink,  N,    1.3f, 1.2f, 1.2f, 1.f, .6f, -1.f, -1.f, .8f}, // SJester
        {MovePack,    StepHop,     2, ReactHowl,                  Pounce, N,     .7f, 1.1f, 1.2f, .9f, .8f, .15f, .3f, 1.f}, // SWolf
        {MoveCircle,  StepDash,    1, 0,                          Pounce, N,    1.f, 1.1f, 1.4f, .5f, 1.4f, -1.f, -1.f, .75f}, // SBigCat
        {MovePack,    StepDash,    1, ReactHowl,                  Pounce, Leap,  .8f, 1.15f, 1.1f, -1.f, .7f, 0.f, .5f, .8f}, // SWerewolf
        {MoveLurk,    StepNone,    0, 0,                          Pounce, N,     0.f, .7f, 2.2f, .1f, 1.6f, -1.f, -1.f, .7f}, // SCrocodile
        {MoveErratic, StepHop,     2, 0,                          K,      N,     .9f, 1.1f, 1.2f, 1.f, .8f, .4f, -1.f, 1.f},  // SCritter
        {MoveTimid,   StepNone,    2, 0,                          N,      N,     0.f, 1.f, 1.f, .3f, .6f, .35f, 0.f, 1.f},   // SDog
        {MoveTimid,   StepHop,     2, 0,                          N,      N,     .5f, 1.1f, 1.f, .5f, .6f, .5f, 0.f, 1.f},   // SHouseCat
        {MoveTimid,   StepNone,    2, 0,                          N,      N,     0.f, 1.f, 1.f, .2f, .5f, .5f, 0.f, 1.f},    // SHoofed
        {MoveTimid,   StepNone,    2, ReactPanic,                 N,      N,     0.f, 1.f, 1.f, 0.f, 1.f, 1.f, 0.f, 1.f},    // SPrey
        {MoveRush,    StepNone,    0, ReactRiposte,               Charge, N,     0.f, 1.f, 1.f, .15f, .8f, -1.f, -1.f, .55f}, // SCharger
        {MoveRush,    StepHop,     1, 0,                          Charge, N,     .5f, 1.15f, .9f, .3f, .7f, -1.f, -1.f, .6f}, // SRunner
        {MoveHeavy,   StepNone,    0, 0,                          Charge, N,     0.f, .8f, 1.f, .25f, 1.f, -1.f, -1.f, .8f}, // SBigHoof
        {MoveSkitter, StepDash,    1, ReactRecoil,                K,      N,     .9f, 1.1f, 1.f, 1.f, .8f, -1.f, -1.f, 1.f},  // SInsect
        {MoveSkitter, StepHop,     0, ReactRecoil,                Charge,   N,     .6f, .9f, 1.f, .9f, 1.f, -1.f, -1.f, 1.f},   // SBeetle
        {MoveLurk,    StepNone,    2, 0,                          K,      N,     0.f, .9f, 2.6f, .1f, 1.8f, -1.f, -1.f, .7f}, // SBurrower
        {MoveSwoop,   StepHop,     1, 0,                          Dive,   N,     .7f, 1.f, 1.f, -1.f, 1.f, -1.f, -1.f, .8f},  // SFlier
        {MoveSwoop,   StepHop,     1, 0,                          Dive,   N,     .6f, 1.1f, 1.f, -1.f, .7f, -1.f, -1.f, .55f}, // SBat
        {MoveHop,     StepHop,     0, ReactSplit | ReactRecoil,   Bounce, N,     .4f, 1.f, 1.f, .4f, .9f, -1.f, -1.f, .8f},  // SSlime
        {MoveLurk,    StepNone,    0, 0,                          Spit,   N,     0.f, .6f, 2.2f, .1f, 1.3f, -1.f, -1.f, .8f}, // SRoot
        {MoveHop,     StepHop,     1, ReactRecoil,                K,      N,     .5f, 1.f, 1.f, .6f, .9f, -1.f, -1.f, 1.f},   // SSprout
        {MoveHeavy,   StepNone,    0, 0,                          Leap,   Sweep, 0.f, .8f, 1.f, .2f, 1.1f, -1.f, -1.f, .9f}, // SBrute
        {MoveHeavy,   StepNone,    0, 0,                          Leap,   Sweep, 0.f, .65f, 1.f, .1f, 1.2f, -1.f, 0.f, 1.f}, // SGolem
        {MoveRush,    StepNone,    0, ReactRiposte,               Charge, Sweep, 0.f, .95f, 1.f, .2f, .9f, -1.f, .4f, .8f}, // SMinotaur
        {MoveSidle,   StepShuffle, 0, 0,                          K,      N,     .5f, 1.f, 1.f, 1.f, 1.f, -1.f, -1.f, 1.f},   // SCrab
        {MoveCircle,  StepNone,    0, 0,                          K,      N,     0.f, .6f, 1.f, .1f, 1.2f, -1.f, -1.f, 1.f},  // STurtle
        {MoveCircle,  StepDash,    1, 0,                          Drain,  N,    1.f, 1.1f, 1.1f, -1.f, .9f, -1.f, -1.f, 1.f},  // SVampire
        {MoveErratic, StepBlink,   1, 0,                          Grab,   N,     .8f, 1.f, 1.1f, 1.f, .8f, -1.f, -1.f, 1.f},  // SFrightener
        {MoveKite,    StepShuffle, 0, 0,                          K,      N,    1.f, 1.f, 1.f, -1.f, 1.f, -1.f, -1.f, 1.f},   // SArcher
        {MoveKite,    StepDash,    0, 0,                          K,      N,    1.f, 1.1f, 1.f, -1.f, 1.f, -1.f, -1.f, 1.f},  // SArcherAgile
        {MoveCircle,  StepHop,     1, 0,                          K,      N,     .8f, 1.f, 1.f, -1.f, 1.f, -1.f, -1.f, 1.f},  // SMerfolk
        {MoveCircle,  StepShuffle, 0, ReactRiposte,               K,      N,     .6f, .95f, 1.f, -1.f, 1.f, -1.f, -1.f, 1.f}, // SDuelist
        {MoveKite,    StepHop,     0, 0,                          Spit,   N,     .7f, 1.f, 1.f, -1.f, 1.f, -1.f, -1.f, .8f},  // SSpitter
        {MoveSwoop,   StepBlink,   1, 0,                          Dive,   N,     .6f, .9f, 1.f, -1.f, 1.1f, -1.f, -1.f, 1.f}, // SWisp
        // 2.2.19 roster duties (the player: "they ALL fight pretty similar"): spitters keep their range and lob often,
        // ambushers lie off and pounce then back away, guards plod in, answer blows and shoulder-charge, menders hang
        // back (DungeonRoster.inl heals their group), hexers kite with bolts and snares, swarmers rush round your
        // back, champions duel and leap, skirmishers dart in and out, berserkers run straight in, never flee.
        {MoveKite,    StepHop,     0, ReactRecoil,                Spit,   N,     .7f, 1.f, 1.3f, .8f, 1.1f, -1.f, 0.f, .45f}, // SLobber
        {MoveLurk,    StepDash,    2, ReactRecoil,                Pounce, N,     .9f, 1.15f, 2.f, .1f, 1.5f, -1.f, -1.f, .6f}, // SAmbusher
        {MoveHeavy,   StepNone,    0, ReactRiposte,               Charge, N,     0.f, .85f, .9f, .2f, 1.2f, 0.f, 0.f, 1.2f},  // SBulwark
        {MoveKite,    StepHop,     0, 0,                          K,      N,     .8f, 1.f, 1.3f, .9f, 1.4f, .3f, 0.f, 1.f},    // SMender
        {MoveKite,    StepBlink,   0, 0,                          Spit,   Web,   .9f, 1.f, 1.4f, .9f, 1.2f, .25f, 0.f, .55f}, // SHexer
        {MovePack,    StepHop,     2, ReactHowl,                  K,      N,    1.f, 1.25f, .9f, 1.f, .5f, -1.f, 0.f, 1.f},    // SSwarmer
        {MoveCircle,  StepShuffle, 1, ReactRiposte,               K,      Leap,  .6f, 1.05f, 1.f, .5f, .8f, 0.f, .5f, .8f},  // SChampion
        {MoveErratic, StepDash,    2, 0,                          K,      N,    1.1f, 1.15f, 1.1f, 1.f, .7f, .2f, -1.f, 1.f},  // SSkirmisher
        {MoveRush,    StepNone,    0, ReactRiposte,               K,      Leap,  .2f, 1.1f, .85f, .3f, .5f, 0.f, .6f, .9f},  // SBerserker
        // Patch 714: the roused flock comes straight on from every side, pecks without a pause and never runs.
        {MovePack,    StepHop,     0, 0,                          N,      N,     .6f, 1.3f, .8f, 1.f, .3f, 0.f, 0.f, 1.f},     // SFlock
    };
    return table[id < StyleCount ? id : 0];
}

// ---- small helpers -------------------------------------------------------------------------------------
using Pos = plasma::Vector<3, Fixed>;
using Vec = plasma::Vector<3, float>;

inline unsigned next(Mind &m)
{
    unsigned x = m.rng ? m.rng : 0x9e3779b9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    m.rng = x;
    return x;
}
inline float unit(Mind &m) { return float(next(m) >> 8) * (1.f / 16777216.f); }
inline int between(Mind &m, int a, int b) { return b <= a ? a : a + int(next(m) % unsigned(b - a + 1)); }
inline int jitter(Mind &m, int ms, float low = .85f, float high = 1.2f)
{
    return int(float(ms) * (low + (high - low) * unit(m)));
}

inline bool biteRig(const Creature &c)
{
    return (c.m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagBiteAttack)) != 0;
}
inline bool armed(const Creature &c)
{
    const auto &e = c.m_entityData;
    return (!quests::actor(e.questZone[2]) || quests::usesWeapons(e.race)) &&
           e.equipment.weaponRight.category == ItemCategoryWeapon;
}
inline bool shielded(const Creature &c)
{
    const auto &left = c.m_entityData.equipment.weaponLeft;
    return left.category == ItemCategoryWeapon && left.id == WeaponShield;
}
inline bool onGround(const Creature &c)
{
    return (c.m_entityData.flags & (1 << CreatureFlagOnGround)) != 0;
}
inline bool bossTier(Creature &c)
{
    const int tag = c.m_entityData.questZone[2];
    return c.isBoss() || town_depths::townSentinel(tag) || elites::legend(tag);
}
inline bool veteran(Creature &c)
{
    return elites::marked(c.m_entityData.questZone[2]) || c.m_entityData.rarity >= 3;
}

void cue(ServerUpdates *out, const Pos &at, int sound, float pitch, float volume)
{
    if (!out)
        return;
    ServerUpdates::SoundPacket s;
    s.position = Vec(at);
    s.sound = sound;
    s.pitch = pitch;
    s.volume = volume;
    out->sounds.push_back(s);
}
void motes(ServerUpdates *out, const Pos &at, float r, float g, float b, int count, float size, float spread, float rise)
{
    if (!out)
        return;
    ServerUpdates::ParticlePacket p;
    p.type = ParticleGlow;
    p.position = at;
    p.color = plasma::Vector<4, float>(r, g, b, 1.f);
    p.count = count;
    p.size = size;
    p.spread = spread;
    p.acceleration = Vec(0.f, 0.f, rise);
    out->particles.push_back(p);
}
void dust(ServerUpdates *out, const Pos &at, int count, float spread)
{
    if (!out)
        return;
    ServerUpdates::ParticlePacket p;
    p.type = ParticleLitCube;
    p.position = at;
    p.color = plasma::Vector<4, float>(.62f, .56f, .46f, 1.f);
    p.count = count;
    p.size = .16f;
    p.spread = spread;
    p.acceleration = Vec(0.f, 0.f, 1.6f);
    out->particles.push_back(p);
}
inline Pos feet(const Creature &c)
{
    Pos p = c.m_entityData.position;
    p[2] -= Fixed(c.m_entityData.appearance.size[2] * .45f);
    return p;
}
inline Pos head(const Creature &c)
{
    Pos p = c.m_entityData.position;
    p[2] += Fixed(c.m_entityData.appearance.size[2] * .35f);
    return p;
}
// A ring of motes on the ground: where a leap or a glob comes down.
void ring(ServerUpdates *out, const Pos &centre, float radius, float r, float g, float b, int points)
{
    for (int i = 0; i < points; ++i) {
        const float a = 6.2831853f * float(i) / float(points);
        Pos p = centre;
        p[0] += Fixed(std::cos(a) * radius);
        p[1] += Fixed(std::sin(a) * radius);
        p[2] += Fixed(.2f);
        motes(out, p, r, g, b, 1, .14f, .1f, .8f);
    }
}
// 2.2.17 (the player: "some enemies have attacks that gives these small green splashes as like an aoe attack,
// but theyre really hard to see"): the spit's acid was small pale-green motes, lost on green grass and
// on a green traveler. Its mark on the ground is now a ring of bright acid-yellow motes with a ring of
// dark plum cubes just outside it, which reads on any ground; the glob, the splash and the pool it
// leaves are larger and the same acid colour.
inline Vec spitTint(const Creature &c) { return arts::secretion(c, Vec(.82f,1.f,.12f)); }
void acidOutline(ServerUpdates *out, const Pos &at, float size, const Vec &tone)
{
    if (!out)
        return;
    ServerUpdates::ParticlePacket p;
    p.type = ParticleLitCube;
    p.position = at;
    p.color = plasma::Vector<4, float>(.05f + tone[0]*.14f, .02f + tone[1]*.12f, .04f + tone[2]*.12f, 1.f);
    p.count = 1;
    p.size = size;
    p.spread = .05f;
    p.acceleration = Vec(0.f, 0.f, .3f);
    out->particles.push_back(p);
}
void acidMark(ServerUpdates *out, const Pos &centre, float radius, int points, float size, const Vec &tone)
{
    for (int i = 0; i < points; ++i) {
        const float a = 6.2831853f * float(i) / float(points);
        const float c = std::cos(a), s = std::sin(a);
        Pos p = centre;
        p[0] += Fixed(c * radius);
        p[1] += Fixed(s * radius);
        p[2] += Fixed(.2f);
        motes(out, p, tone[0], tone[1], tone[2], 1, size, .05f, .5f);
        Pos q = centre;
        q[0] += Fixed(c * (radius + .32f));
        q[1] += Fixed(s * (radius + .32f));
        q[2] += Fixed(.15f);
        acidOutline(out, q, size * 1.15f, tone);
    }
}

inline void halt(Creature::EntityData &e) { e.acceleration = Vec(0.f, 0.f, 0.f); }
inline void face(Creature::EntityData &e, const Creature::EntityData &v)
{
    e.binaryToggles.faceAim = true;
    e.attackRotation = Vec(v.position - e.position);
}
inline void steer(Creature::EntityData &e, float x, float y, float accel)
{
    const float l = std::sqrt(x * x + y * y);
    if (l < .001f) {
        halt(e);
        return;
    }
    e.acceleration = Vec(x / l * accel, y / l * accel, 0.f);
}
// A short push that is not a roll (no invulnerability): the uncapped retreat vector, which decays on the
// ground, so the creature keeps any jump or fall arc it is in.
inline void shove(Creature::EntityData &e, float x, float y, float power, float lift)
{
    const float l = std::sqrt(x * x + y * y);
    if (l < .001f)
        return;
    e.retreat[0] = x / l * power;
    e.retreat[1] = y / l * power;
    if (lift > 0.f && (e.flags & (1 << CreatureFlagOnGround)))
        e.velocity[2] = (std::max)(e.velocity[2], lift);
}
// 2.2.16 (the player: "Dashing goes way to fast and far ... Its just meant to be like a positioning adjustment"):
// an enemy's dash is its own short burst along the ground (about 3-4 blocks), never the player's 10-block
// drive (combat_moves::startDash, which combat-player tunes for the traveler alone).
inline void dash(World &w, Creature &c, float x, float y, float power, ServerUpdates *out)
{
    (void)w;
    auto &e = c.m_entityData;
    const float l = std::sqrt(x * x + y * y);
    if (l < .001f || e.stunTime > 0 || (e.flags & (1 << CreatureFlagInWater)))
        return;
    e.retreat[0] = x / l * (std::min)(power, 18.f);
    e.retreat[1] = y / l * (std::min)(power, 18.f);
    cue(out, e.position, SoundSwingSlow, 1.6f, .55f);
    Pos low = e.position;
    low[2] -= Fixed(e.appearance.size[2] * .45f);
    dust(out, low, 4, .5f);
}

// The hostile creatures around: the target plus whoever is in this creature's aggro table.
template <class F> void foesAround(World &w, Creature &c, Creature &target, F &&visit)
{
    visit(target);
    int seen = 1;
    for (const auto &entry : c.m_aggro) {
        if (seen >= 8)
            break;
        if (entry.first == target.m_id)
            continue;
        Creature *o = w.creatureByID(entry.first);
        if (!o || !targetable(*o))
            continue;
        const int h = o->m_entityData.hostilityType;
        if (h != HostilityPlayer && h != HostilityPet && h != HostilityFriendlyNpc)
            continue;
        ++seen;
        visit(*o);
    }
}

// A scripted special's blow on one creature. Rolls and dodges void it; World::attackCreature does the
// block, the parry and armour; an unblocked blow staggers for staggerMs.
bool blow(World &w, Creature &c, Creature &victim, float damage, int staggerMs, const Vec &push, ServerUpdates *out,
          int ability = SpecialBlow)
{
    if (!out || !targetable(victim) || !w.isHostile(&c, &victim))
        return false;
    const auto &v = victim.m_entityData;
    if (v.rollTime > 0 || v.binaryToggles.dodge)
        return false;
    static std::set<Zone *> changed; // victims are travelers and their companions: nothing drops
    pendingStagger() = staggerMs;
    const bool landed = w.attackCreature(&victim, &c, damage, false, true, 0.f, v.position, push, out, &changed,
                                         false, ability, nullptr, true);
    pendingStagger() = 0;
    changed.clear();
    return landed;
}

// ---- 2.2.19 area attacks are rare (the player: "too many enemies have aoe attacks, and they use them way too often
// instead of regular combat") ----------------------------------------------------------------------------------
// Only these may use an area attack at all: bosses, really big bodies, big veterans and the heavy kinds.
inline bool aoeFits(Creature &c)
{
    const auto &e = c.m_entityData;
    if (tell::bossLike(c) || e.appearance.size[0] >= 2.2f || (veteran(c) && e.appearance.size[0] >= 1.5f))
        return true;
    switch (e.race) {
    case RaceMammoth: case RaceSaurian: case RaceTroll: case RaceDarkTroll: case RaceOgre: case RaceYeti:
    case RaceCyclops: case RaceRuneGiant: case RaceHellDemon: case RaceGolem: case RaceEmberGolem: case RaceSnowGolem:
    case RaceMinotaur: case RaceCinderHart:
        return true;
    default:
        return false;
    }
}
// Alpha's native area attacks (a stomp, a quake, a spin, a smash, a swirl, a vortex, an explosion).
inline bool areaAbility(int a)
{
    switch (a) {
    case AbilityStomp: case AbilityQuake: case Ability93: case AbilityCyclone: case AbilityShellSpin:
    case AbilityTwoHandedSpin: case AbilityTwoHandedSlam: case AbilityDashForward: case AbilityDashLeft:
    case AbilityDashRight: case AbilityExplosion: case AbilityFireExplosion: case AbilitySmash: case AbilityFireSwirl:
    case AbilityWaterSwirl: case AbilityFireVortex: case AbilityWaterVortex: case AbilityLava: case AbilityWaterCloud:
    case AbilitySwirlStrike:
        return true;
    default:
        return false;
    }
}
inline bool aoeSkill(unsigned char skill) { return skill == Leap || skill == Bounce || skill == Roar || skill == Sweep; }
inline int aoeCooldownMs(Creature &c, Mind &m)
{
    const int span = bossTier(c) ? 5000 : 8000, base = bossTier(c) ? 9000 : 16000;
    return base + int(unit(m) * float(span));
}
// The ordinary attack a creature makes instead of an area attack it may not use now.
inline int basicFor(Creature &c)
{
    auto &e = c.m_entityData;
    if (biteRig(c) && !armed(c))
        return AbilityBite;
    if (c.isCaster() && e.equipment.weaponRight.id == WeaponStaff)
        return e.specialization == SpecializationWater ? AbilityWaterSplash : AbilityFireball;
    const int n = c.nextAttackSkill();
    return areaAbility(n) ? AbilityRightStab : n;
}
// After Alpha (or a string) chose an attack: an area one from a creature that does not fit, or whose area clock is
// running, becomes its basic attack (velocity: the motion before the choice, which a smash's leap replaced).
inline void gateArea(Creature &c, const Vec &velocity)
{
    auto &e = c.m_entityData;
    if (quests::actor(e.questZone[2]) && !quests::usesWeapons(e.race) && !e.timeSinceAbility &&
        (e.currentAbility == AbilityShoot || e.currentAbility == AbilityThrowBoomerang || e.currentAbility == AbilityChargedShot ||
         e.currentAbility == AbilitySalvo || e.currentAbility == AbilityChargeBoomerang)) {
        e.currentAbility = biteRig(c) ? AbilityBite : AbilityHeadbutt;
        e.velocity = velocity;
    }
    if ((e.race == RaceBiter || ecology::mimic(ecology::role(e.questZone[2]))) && !e.timeSinceAbility && e.hostilityType == HostilityEnemy && e.currentAbility != AbilityNone) {
        e.currentAbility = AbilityBite;
        e.velocity = velocity;
        return;
    }
    // Bespoke animal rigs inherit Alpha equipment/class choices from their race.
    // Their roster supplies their ranged art. Do not add a mage's spell to their normal string.
    if (!e.timeSinceAbility && e.hostilityType == HostilityEnemy) {
        switch (e.currentAbility) {
        case AbilityFireball: case AbilityWaterSplash: case AbilityWaterSalvo: case AbilityFireSalvo:
        case AbilityWandWaterDrop: case AbilityBraceletWaterDrop: case AbilityWaterDrop: case AbilityWandFirebolt:
        case AbilityBraceletFirebolt: case AbilityFirebolt: case AbilityChargeFireball: {
            const auto *body = dungeon_bosses::bodyOf(c);
            if (body && body->shape.own && !body->kit && body->role != dungeon_bosses::CasterRole &&
                body->role != dungeon_bosses::Support) {
                e.currentAbility = biteRig(c) ? AbilityBite : AbilityHeadbutt;
                e.velocity = velocity;
            }
            break;
        }
        default: break;
        }
    }
    if (!areaAbility(e.currentAbility) || e.timeSinceAbility > 0 || e.hostilityType != HostilityEnemy)
        return;
    Mind &m = c.m_foe;
    if (e.race != RaceBiter && aoeFits(c) && m.aoeCd <= 0) {
        m.aoeCd = aoeCooldownMs(c, m);
        return;
    }
    e.currentAbility = e.race == RaceBiter ? AbilityBite : (unsigned char)basicFor(c);
    e.timeSinceAbility = 0;
    e.velocity = velocity;
}

// ---- families and specials -----------------------------------------------------------------------------
unsigned char familyOf(Creature &c)
{
    auto &e = c.m_entityData;
    const int r = e.race;
    if (e.hostilityType == HostilityAttackableObject)
        return None;
    if (!std::strncmp(e.name, "Resin Crawler", 15) || !std::strncmp(e.name, "Fossil Stalker", 15)) return Insect;
    if (r == RaceBiter) return Beast;
    if (r == RaceDragon && quests::actor(e.questZone[2])) return Flier;
    if (r == RaceGreenSlime || r == RacePinkSlime || r == RaceYellowSlime || r == RaceBlueSlime) return Slime;
    switch (r) {
    case RaceDragon: // the roost dragon keeps its own flight and fire (RoostCountry.h)
    case RaceEgg: case RaceBomb: case RaceScarecrow: case RaceAim: case RaceDummy: case RaceVase:
    case RaceSapphireFish: case RaceLemonFish: case RaceSeahorse: case RaceShark: case RaceLanternFish:
    case RaceMawFish: case RacePiranha: case RaceBlowfish:
        return None;
    default:
        break;
    }
    if (r >= RaceBush && r <= RaceIceCrystalDeposit)
        return None;
    if (c.isCaster() || r == RaceMireOracle || r == RaceDjinn)
        return Caster;
    if (r == RaceSnoutBeetle)
        return Marksman;
    const auto &right = e.equipment.weaponRight;
    if ((!quests::actor(e.questZone[2]) || quests::usesWeapons(r)) && right.category == ItemCategoryWeapon &&
        (right.id == WeaponBow || right.id == WeaponCrossbow || right.id == WeaponBoomerang))
        return Marksman;
    if (r == RaceDragon || (e.appearance.appearanceFlags & (1 << AppearanceFlagFlying)))
        return Flier;
    switch (r) {
    case RaceWolf: case RacePanther: case RaceWerewolf: case RaceCrocodile: case RaceRaccoon: case RaceSquirrel:
    case RaceMole: case RacePorcupine: case RaceCollie: case RaceShepherdDog: case RaceTerrier:
    case RaceScottishTerrier: case RaceCat: case RaceBrownCat: case RaceWhiteCat: case RaceKoala:
        return Beast;
    case RaceSkullBull: case RaceBullterrier: case RacePlainRunner: case RaceLeafRunner: case RaceSnowRunner:
    case RaceDesertRunner:
        return Charger;
    // Alpha gave these their own attack choice (horn charge, stomp, scream, tail): paced, with a charge.
    case RaceCinderHart: case RaceMammoth: case RaceMammothCalf: case RaceSaurian:
        return Brute;
    case RaceInsectGuard: case RaceBarkBeetle: case RaceFireBeetle: case RaceLemonBeetle: case RaceSpikeCreature:
    case RaceBiter: case RaceDevourer: case RaceSandHorror:
        return Insect;
    case RaceOgre: case RaceTroll: case RaceDarkTroll: case RaceYeti: case RaceCyclops: case RaceGolem:
    case RaceEmberGolem: case RaceSnowGolem: case RaceRockling: case RaceRuneGiant: case RaceHellDemon:
    case RaceMinotaur:
        return Brute;
    case RaceGreenSlime: case RacePinkSlime: case RaceYellowSlime: case RaceBlueSlime: case RacePlantCreature:
    case RaceRadishCreature: case RaceOnionling: case RaceDesertOnionling:
        return Slime;
    case RaceSkeleton: case RaceZombie: case RaceVampire: case RaceFrightener: case RaceSpectrino:
        return Undead;
    case RaceTurtle: case RaceCrab: case RaceSeaCrab:
        return Shell;
    default:
        break;
    }
    if (biteRig(c))
        return Beast;
    return shielded(c) ? Duelist : Brawler;
}

unsigned char skillOf(Creature &c, unsigned char family)
{
    const auto &e = c.m_entityData;
    // The Mushroom Woods' creatures keep their own telegraphed arts (Mycology.inl: the elder's spore breath).
    if (mycology::kind(e.questZone[2]) >= 0)
        return NoSkill;
    switch (e.race) {
    case RaceSkullBull: case RaceBullterrier: case RacePlainRunner: case RaceLeafRunner: case RaceSnowRunner:
    case RaceDesertRunner: case RaceCinderHart: case RaceMammoth: case RaceSaurian: case RaceMinotaur:
        return Charge;
    case RaceOgre: case RaceTroll: case RaceDarkTroll: case RaceYeti: case RaceCyclops: case RaceGolem:
    case RaceSnowGolem: case RaceEmberGolem: case RaceHellDemon: case RaceRuneGiant:
    case RaceFrogmanMale: case RaceFrogmanFemale:
        return Leap;
    case RaceWolf: case RacePanther: case RaceWerewolf: case RaceCrocodile: case RaceRaccoon:
    case RaceLizardmanMale: case RaceLizardmanFemale:
        return Pounce;
    case RaceBiter: return NoSkill; // jaw art has its own planted wind-up and physical contact
    case RaceDevourer: return Grab;
    case RaceInsectGuard: case RaceBarkBeetle: case RaceLemonBeetle: return Charge;
    case RaceFireBeetle: case RaceSpitter: return Spit;
    case RaceOnionling: case RaceDesertOnionling: case RacePlantCreature: return NoSkill;
    case RaceInsectoid: return Web;
    case RaceWitch: return Blink;
    case RaceSpikeCreature: case RaceSandHorror: return NoSkill;
    case RaceGnoll: case RacePolarGnoll:
        return Roar;
    case RaceZombie: case RaceFrightener:
        return Grab;
    case RaceVampire:
        return Drain;
    case RaceWizard:
        return Blink;
    default:
        break;
    }
    switch (family) {
    case Duelist: return ShieldWall;
    case Slime: return Bounce;
    case Caster: return e.race == RaceLich || e.race == RaceMireOracle ? Roar : Blink;
    case Flier: return e.race == RaceDragon ? NoSkill : Dive;
    default: break;
    }
    // Rare elites and bosses always have something.
    if (veteran(c) || bossTier(c)) {
        // 2.2.19: an elite's fallback is a single-target move unless it is big enough for an area one
        switch (family) {
        case Beast: return Pounce;
        case Brawler: return aoeFits(c) ? Leap : Charge;
        case Undead: return Grab;
        case Insect: return Spit;
        default: return aoeFits(c) ? Roar : NoSkill;
        }
    }
    return NoSkill;
}

// 2.2.16: the style of a creature, from its race (and its kit for armed humanoids).
unsigned char styleIdOf(Creature &c, unsigned char family)
{
    const auto &e = c.m_entityData;
    const int r = e.race;
    const bool gentle = c.isPeaceful();
    if (family == None)
        return SDefault;
    if (family == Marksman) {
        if (r == RaceSnoutBeetle)
            return SSpitter;
        switch (r) {
        case RaceElfMale: case RaceElfFemale: case RaceGoblinMale: case RaceGoblinFemale: case RaceBandit:
        case RaceImp: case RaceSylphMale: case RaceSylphFemale: case RaceHorus:
        case RaceVulpinMale: case RaceVulpinFemale: case RacePlumekinMale: case RacePlumekinFemale:
            return SArcherAgile;
        default:
            return SArcher;
        }
    }
    if (family == Caster)
        return r == RaceSpitter ? SSpitter : SCaster;
    switch (r) {
    case RaceElfMale: case RaceElfFemale: return family == Duelist ? SDuelist : SElf;
    // Patch 723: the folk as foes: the fox and bird folk are quick like elves, the tree folk stand like
    // dwarves, the fish folk fight like frogmen.
    case RaceVulpinMale: case RaceVulpinFemale: case RacePlumekinMale: case RacePlumekinFemale:
        return family == Duelist ? SDuelist : SElf;
    case RaceBarkinMale: case RaceBarkinFemale: return SDwarf;
    case RaceTidekinMale: case RaceTidekinFemale: return SFrogman;
    case RaceHumanMale: case RaceHumanFemale: case RaceOldMan: case RaceSanta:
        return family == Duelist ? SDuelist : SHuman;
    case RaceGoblinMale: case RaceGoblinFemale: return SGoblin;
    case RaceBandit: return SBandit;
    case RaceLizardmanMale: case RaceLizardmanFemale: return SLizard;
    case RaceDwarfMale: case RaceDwarfFemale: return SDwarf;
    case RaceOrcMale: case RaceOrcFemale: return family == Duelist ? SDuelist : SOrc;
    case RaceFrogmanMale: case RaceFrogmanFemale: return SFrogman;
    case RaceUndeadMale: case RaceUndeadFemale: case RaceZombie: return SShambler;
    case RaceSkeleton: return SSkeleton;
    case RaceGnoll: case RacePolarGnoll: return SGnoll;
    case RaceGnobold: return SGnobold;
    case RaceInsectoid: return SSpider;
    case RaceSpikeCreature: case RacePorcupine: return SQuills;
    case RaceImp: return SImp;
    case RaceMonkey: return SMonkey;
    case RaceNomadMale: case RaceNomadFemale: return SNomad;
    case RaceAnubis: return SGuardian;
    case RaceHorus: case RaceSylphMale: case RaceSylphFemale: return SHawk;
    case RaceJester: return SJester;
    case RaceWolf: return SWolf;
    case RacePanther: return SBigCat;
    case RaceWerewolf: return SWerewolf;
    case RaceCrocodile: return SCrocodile;
    case RaceRaccoon: case RaceSquirrel: return SCritter;
    // Pets and farm animals: never a dash, never a special. A tamed-looking race that is hostile on
    // purpose (a floor keeper, a scenario's beast) fights like the wild kind it resembles.
    case RaceCollie: case RaceShepherdDog: case RaceTerrier: case RaceScottishTerrier:
        return gentle ? SDog : SWolf;
    case RaceCat: case RaceBrownCat: case RaceWhiteCat: return gentle ? SHouseCat : SBigCat;
    case RaceHorse: case RaceCamel: case RaceCow: return gentle ? SHoofed : SCharger;
    // Patch 714 (the player: "A lot of enemies on the overworld run on first hit, but I think that should mainly only be
    // farm animals"): only the farm's small stock and the birds bolt from a blow. The wild's harmless animals
    // (duckbills, peacocks, penguins, frogs, mammoth calves, koalas, moles) answer it, as Alpha's did.
    case RaceSheep: case RacePig: case RaceChicken: case RaceBunny: case RaceAlpaca: case RaceBrownAlpaca:
    case RaceOwl: case RaceCrow: case RaceSeagull: case RaceParrot:
        return gentle ? SPrey : SCritter;
    case RaceDuckbill: case RacePeacock: case RacePenguin: case RaceFrog: case RaceMammothCalf: case RaceKoala:
    case RaceMole:
        return SCritter;
    // 2.2.225 (the player: a Lumen Moth "just stood there letting me attack it. It wont attack me back"): the moth
    // fought as timid prey, whose answer to a blow is to bolt; a flier has no ground to bolt across, so it
    // hung in the air under the arrows. It keeps its green bar until hit, then fights like the other fliers
    // (dives on a melee attacker, chases an archer down).
    case RaceLumenMoth:
        return SFlier;
    case RaceBullterrier: case RaceSkullBull: return SCharger;
    case RacePlainRunner: case RaceLeafRunner: case RaceSnowRunner: case RaceDesertRunner: return SRunner;
    case RaceCinderHart: case RaceMammoth: case RaceSaurian: return SBigHoof;
    case RaceInsectGuard: case RaceBiter: return SInsect;
    case RaceBarkBeetle: case RaceFireBeetle: case RaceLemonBeetle: return SBeetle;
    case RaceSandHorror: case RaceDevourer: return SBurrower;
    case RaceBat: return SBat;
    case RaceSpectrino: return SWisp;
    case RaceFly: case RaceMidge: case RaceMosquito: case RaceHornet: case RaceBumblebee: return SFlier;
    case RaceGreenSlime: case RacePinkSlime: case RaceYellowSlime: case RaceBlueSlime: return SSlime;
    case RacePlantCreature: return SRoot;
    case RaceRadishCreature: case RaceOnionling: case RaceDesertOnionling: return SSprout;
    case RaceOgre: case RaceTroll: case RaceDarkTroll: case RaceYeti: case RaceCyclops: case RaceRuneGiant:
    case RaceHellDemon:
        return SBrute;
    case RaceGolem: case RaceEmberGolem: case RaceSnowGolem: case RaceRockling: return SGolem;
    case RaceMinotaur: return SMinotaur;
    case RaceCrab: case RaceSeaCrab: return SCrab;
    case RaceTurtle: return STurtle;
    case RaceVampire: return SVampire;
    case RaceFrightener: return SFrightener;
    case RaceMermaid: case RaceMerman: return SMerfolk;
    case RaceSpitter: return SSpitter;
    default: break;
    }
    switch (family) {
    case Beast: return gentle ? SDog : SWolf;
    case Charger: return SCharger;
    case Insect: return SInsect;
    case Duelist: return SDuelist;
    case Brute: return SBrute;
    case Flier: return SFlier;
    case Slime: return SSlime;
    case Undead: return SShambler;
    case Shell: return SCrab;
    default: return SDefault;
    }
}
// Patch 714 (Mind::flags2, beside FoeTactics.h's Flag2; both cleared when a fight begins and ends): one of the
// farm's stock struck among its own kind has been weighed (HerdAsked) and stands to kick back (StandsNow).
constexpr unsigned char StandsNow = 32, HerdAsked = 64;
static_assert(Flee == flee_pace::TacticsFleePhase && Engaged == flee_pace::EngagedFlag, "FleePace.h reads these");
inline const Style &styleOf(const Mind &m) { return style((m.flags2 & StandsNow) ? (unsigned char)SHoofed : m.style); }
namespace flock {
constexpr int FrenzyMs = 32000;
constexpr float FrenzyReach = 42.f, HerdReach = 14.f;
// The roused chickens: creature id to the host clock when its frenzy ends.
inline std::map<long long, int> &frenzy()
{
    static std::map<long long, int> until;
    return until;
}
inline bool frenzied(const Creature &c) { return !frenzy().empty() && frenzy().count(c.m_id) != 0; }
// The living company c keeps within reach, at most three counted: its own race (kin), or anything on its side
// that is not itself running.
inline int company(World &w, Creature &c, float reach, bool kin)
{
    const auto &e = c.m_entityData;
    const bool gentle = c.isPeaceful();
    int n = 0;
    for (auto &entry : w.m_creatures) {
        Creature *o = entry.second;
        if (!o || o == &c)
            continue;
        const auto &b = o->m_entityData;
        if (b.hp <= 0.f || b.hostilityType != HostilityEnemy || (kin && b.race != e.race) ||
            Vec(b.position - e.position).squaredLength() > reach * reach)
            continue;
        if (disengaged(*o)) continue;
        if (!kin && (o->isPeaceful() != gentle || ((o->m_foe.flags & Engaged) && o->m_foe.phase == Flee)))
            continue;
        if (++n >= 3)
            break;
    }
    return n;
}
}

// How this creature evades: its style's step, toned down for big bodies (no hops or dashes for a giant).
inline unsigned char stepOf(const Creature &c, const Mind &m)
{
    const unsigned char step = styleOf(m).step;
    const float width = c.m_entityData.appearance.size[0];
    if (width >= 2.6f && (step == StepDash || step == StepRoll || step == StepHop))
        return StepShuffle;
    return step;
}

inline bool enrages(const Creature &c, unsigned char family)
{
    const int r = c.m_entityData.race;
    return family == Brute || family == Charger || r == RaceWerewolf || r == RaceWolf || r == RaceOrcMale ||
           r == RaceOrcFemale || r == RaceGnoll || r == RacePolarGnoll || r == RaceMinotaur;
}
// The share of health where a cowardly creature runs (once a fight).
inline float fleeAt(const Creature &c, unsigned char family)
{
    // Patch 714 (the player: "make a lot of enemies stop running away"): every kind's nerve holds longer (it breaks at
    // two thirds of the health it used to), and wolves and werewolves, pack hunters, never run.
    constexpr float Nerve = .66f;
    if (c.m_foe.style == SWolf || c.m_foe.style == SWerewolf || c.m_foe.style == SFlock)
        return 0.f;
    // 2.2.16: the style's own (dogs and farm animals bolt when hurt, the dead never run).
    if (c.m_foe.style != 0xff && styleOf(c.m_foe).flee >= 0.f)
        return styleOf(c.m_foe).flee >= 1.f ? .95f : Nerve * styleOf(c.m_foe).flee;
    switch (c.m_entityData.race) {
    case RaceGoblinMale: case RaceGoblinFemale: return Nerve * .28f;
    case RaceGnobold: case RaceImp: case RaceMonkey: return Nerve * .30f;
    case RaceBandit: return Nerve * .20f;
    case RaceNomadMale: case RaceNomadFemale: return Nerve * .15f;
    case RaceRaccoon: case RaceSquirrel: case RaceMole: return Nerve * .40f;
    default: break;
    }
    return Nerve * (family == Marksman ? .20f : family == Caster ? .25f : 0.f);
}
inline bool packs(unsigned char family)
{
    return family == Beast || family == Insect || family == Brawler || family == Duelist || family == Marksman ||
           family == Undead || family == Slime;
}

// 2.2.19 (notes2219\rosters.md): a dungeon roster kind's duty style (DungeonBosses.h RosterStyle), by name so
// either table may grow. Archers and casters keep their race's ranged style when their kit made them one.
inline unsigned char rosterStyle(unsigned char roster, unsigned char family, unsigned char race)
{
    switch (roster) {
    case dungeon_bosses::RLobber: return SLobber;
    case dungeon_bosses::RAmbusher: return SAmbusher;
    case dungeon_bosses::RBulwark: return family == Duelist ? SDuelist : SBulwark;
    case dungeon_bosses::RMender: return SMender;
    case dungeon_bosses::RHexer: return SHexer;
    case dungeon_bosses::RSwarmer: return SSwarmer;
    case dungeon_bosses::RChampion: return SChampion;
    case dungeon_bosses::RArcher: return family == Marksman ? race : SArcher;
    case dungeon_bosses::RCaster: return family == Caster ? race : SCaster;
    case dungeon_bosses::RSkirmisher: return SSkirmisher;
    case dungeon_bosses::RBerserker: return SBerserker;
    default: return race;
    }
}

void resolve(Creature &c)
{
    Mind &m = c.m_foe;
    m.family = familyOf(c);
    m.style = styleIdOf(c, m.family);
    // Distant patrols borrow Nova's existing footwork and readable specials.
    // Keep the normal reaction, area cooldown, rig and art checks below.
    if (m.family != None && m.frontierDuty != frontier::Duty::Native) {
        switch (m.frontierDuty) {
        case frontier::Duty::Lurk:  m.style = SAmbusher; break;
        case frontier::Duty::Flank: m.style = SSkirmisher; break;
        case frontier::Duty::Rally: m.style = SSwarmer; break;
        case frontier::Duty::Guard: m.style = SBulwark; break;
        case frontier::Duty::Press: m.style = SBerserker; break;
        case frontier::Duty::Duel:  m.style = SChampion; break;
        case frontier::Duty::Kite:  m.style = SLobber; break;
        case frontier::Duty::Hex:   m.style = SHexer; break;
        default: break;
        }
    }
    if (flock::frenzied(c)) // patch 714: roused before it had ever fought
        m.style = SFlock;
    // 2.2.19: a roster kind fights in its duty's style (its special from that style, below, unless its body names one).
    if (m.family != None && !bossTier(c))
        if (const auto *body = dungeon_bosses::bodyOf(c))
            if (body->style)
                m.style = rosterStyle(body->style, m.family, m.style);
    m.special = m.family == None ? NoSkill : skillOf(c, m.family);
    // 2.2.16: the style's own special, unless the creature keeps a telegraphed art of its own (the
    // Mushroom Woods) or the style has none and the creature is an elite or a boss (they always have one).
    if (m.family != None && mycology::kind(c.m_entityData.questZone[2]) < 0) {
        const unsigned char own = style(m.style).special;
        if (own != KeepSkill && (own != NoSkill || !(veteran(c) || bossTier(c))))
            m.special = own;
    }
    // 2.2.18: a dungeon floor creature's own special (DungeonBosses.h: a glowworm spits, a web spider webs, a
    // cave bat dives), where its body names one.
    if (m.family != None && !bossTier(c))
        if (const auto *body = dungeon_bosses::bodyOf(c))
            if (body->special >= 0 && body->special < SkillCount)
                m.special = (unsigned char)body->special;
    // 2.2.19 (the player: "too many enemies have aoe attacks"): an area special only where it fits (bosses, big bodies,
    // the heavy kinds); the rest lunge instead, or have none.
    if (aoeSkill(m.special) && !aoeFits(c)) {
        if (m.special == Leap)
            m.special = m.family == Beast || m.family == Slime || c.m_entityData.race == RaceFrogmanMale ||
                                c.m_entityData.race == RaceFrogmanFemale
                            ? Pounce
                            : m.family == Brawler || m.family == Duelist ? Charge : NoSkill;
        else
            m.special = NoSkill;
    }
    // 2.2.19: the bigger and more complex kinds' curated abilities (FoeArts.h); an art takes the place of a ranged
    // or area special of the same kind of job (a web, a spit, a bounce, a leap).
    arts::pick(c, m);
    if (m.surfaceSpecial || (m.art && arts::overlaps(m.special)))
        m.special = NoSkill;
    if (c.m_entityData.race == RaceBiter) {
        m.style = SInsect;
        m.special = NoSkill;
    }
    if (pack_hunt::dungeonRat(c) && !bossTier(c)) {
        m.style=SAmbusher;
        m.special=Pounce;
    }
    m.primary = m.special;
    unsigned h = unsigned(c.m_id) * 2654435761u ^ unsigned(c.m_id >> 32) * 40503u;
    m.rng = h ? h : 1u;
    m.slot = unit(m) * 6.2831853f;
    m.orbit = unit(m) < .5f ? 1.f : -1.f;
}

// ---- engagement budgets ---------------------------------------------------------------------------------
// At most this many target scorings and ally scans happen in one world tick, whatever the crowd.
constexpr int RescansPerTick = 24, ScansPerTick = 4;
inline bool spend(World &w, int which, int limit)
{
    static int stamp[2] = {-1, -1}, used[2] = {0, 0};
    if (stamp[which] != w.getClock()) {
        stamp[which] = w.getClock();
        used[which] = 0;
    }
    if (used[which] >= limit)
        return false;
    ++used[which];
    return true;
}
// Melee commitment tokens: at most two creatures wind up or swing at one target at a time; the rest
// circle and wait their turn, so a crowd reads as a crowd instead of a blender.
struct Tokens {
    long long holder[3] = {0, 0, 0};
    int stamp[3] = {0, 0, 0};
};
inline bool token(World &w, long long target, long long me, int limit)
{
    static std::map<long long, Tokens> table;
    if (table.size() > 96)
        table.clear();
    const int now = w.getClock();
    Tokens &t = table[target];
    int open = -1, live = 0;
    for (int i = 0; i < 3; ++i) {
        const bool stale = !t.holder[i] || now - t.stamp[i] > 1500 || now < t.stamp[i];
        if (!stale && t.holder[i] == me) {
            t.stamp[i] = now;
            return true;
        }
        if (stale) {
            t.holder[i] = 0;
            if (open < 0)
                open = i;
        } else {
            ++live;
        }
    }
    if (live >= limit || open < 0)
        return false;
    t.holder[open] = me;
    t.stamp[open] = now;
    return true;
}

// ---- targeting ------------------------------------------------------------------------------------------
// The creature to fight, from its aggro table: threat share, distance, roles (healers, ranged, the wounded,
// revivers) for the cleverer families, recent damage and taunts. Alpha's maxAggroTarget is the fallback.
Creature *chooseTarget(World &w, Creature &c, Creature *alpha, int elapsed)
{
    Mind &m = c.m_foe;
    m.rescanMs -= elapsed;
    m.focusLockMs -= elapsed;
    if (m.tauntMs > 0)
        m.tauntMs -= elapsed;
    const float fade = std::exp(-float(elapsed) / 5000.f);
    for (auto &t : m.threat)
        t.recent *= fade;
    if (alpha && !targetable(*alpha))
        alpha = nullptr;
    Creature *focus = m.focus ? w.creatureByID(m.focus) : nullptr;
    if (focus && (!targetable(*focus) || !c.m_aggro.count(focus->m_id))) {
        focus = nullptr;
        m.focus = 0;
        m.rescanMs = 0;
    }
    if (c.m_aggro.size() < 2) {
        m.focus = alpha ? alpha->m_id : 0;
        return alpha;
    }
    if (focus && m.rescanMs > 0)
        return focus;
    if (!spend(w, 0, RescansPerTick))
        return focus ? focus : alpha;
    m.rescanMs = between(m, 600, 1000);
    const Profile &p = profile(m.family);
    const float smart = bossTier(c) ? (std::max)(p.smart, .7f) : p.smart;
    float top = 0.f;
    for (const auto &entry : c.m_aggro)
        top = (std::max)(top, entry.second);
    const int clock = w.getClock();
    Creature *best = nullptr, *second = nullptr;
    float bestScore = -1e9f, secondScore = -1e9f;
    for (const auto &entry : c.m_aggro) {
        Creature *o = w.creatureByID(entry.first);
        if (!o || o == &c || !targetable(*o))
            continue;
        const auto &oe = o->m_entityData;
        if (oe.hostilityType == HostilityAttackableObject)
            continue;
        const float dist = Vec(oe.position - c.m_entityData.position).length();
        if (dist > 96.f) // 2.2.18: a wider hold on whoever it fights (was 60)
            continue;
        const float share = top > 0.f ? (std::max)(0.f, entry.second) / top : 0.f;
        const float near01 = 1.f - (std::min)(dist, 40.f) / 40.f;
        const bool healer = (oe.classType == ClassMage && oe.specialization == SpecializationWater) ||
                            oe.currentAbility == AbilityHealingStream;
        const bool ranged = o->isAttackingFromRange();
        const float wounded = 1.f - (std::max)(0.f, oe.hp) / (std::max)(1.f, o->maxHP());
        float recent = 0.f;
        for (const auto &t : m.threat)
            if (t.id == o->m_id)
                recent = (std::min)(1.f, t.recent * 5.f);
        float s = 1.5f * share + .9f * near01 + .8f * recent +
                  smart * (1.1f * float(healer) + .55f * float(ranged) + .9f * wounded);
        if (reviving(*o, clock))
            s += 1.2f * smart;
        if (o == focus)
            s += .35f;
        if (m.tauntMs > 0 && o->m_id == m.taunter)
            s += 2.5f * (1.f - .4f * smart);
        if (s > bestScore) {
            second = best;
            secondScore = bestScore;
            best = o;
            bestScore = s;
        } else if (s > secondScore) {
            second = o;
            secondScore = s;
        }
    }
    if (!best)
        return alpha;
    Creature *choice = best;
    // Now and then a creature turns on a close second (a feint of attention).
    if (second && secondScore > bestScore * .75f && !(m.tauntMs > 0 && best->m_id == m.taunter) &&
        unit(m) < .08f + .12f * smart)
        choice = second;
    const bool taunted = m.tauntMs > 0 && choice->m_id == m.taunter;
    if (focus && choice != focus && m.focusLockMs > 0 && !taunted)
        choice = focus;
    if (choice != focus) {
        m.focusLockMs = between(m, 2200, 3800);
        if (focus && (m.phase == Windup || m.phase == Close)) {
            // A new target: it squares up again rather than finishing a swing at empty air.
            m.phase = Stalk;
            m.phaseMs = 0;
            m.phaseLen = between(m, 300, 700);
        }
    }
    m.focus = choice->m_id;
    return choice;
}

// ---- reactions ------------------------------------------------------------------------------------------
inline bool meleeSwing(int a)
{
    switch (a) {
    case AbilityRightSlash: case AbilityLeftSlash: case Ability3: case Ability4: case AbilityPerforate:
    case AbilityRightStab: case AbilityLeftStab: case AbilityShieldAttack: case AbilityBlockJab:
    case AbilitySwirlStrike: case AbilityCrossedWeaponSweep: case AbilityLeftSweep: case AbilityRightSweep:
    case AbilityOverheadChop: case AbilityMonsterChargeStrike: case AbilityAmbush: case AbilityLeftDaggerPierce:
    case AbilityRightDaggerPierce: case AbilityKick: case AbilityRangerKick: case AbilitySmash:
    case AbilityTwoHandedSweep: case AbilityTwoHandedThrust: case AbilityCrushStrike:
    case AbilityGuardianCrushStrike: case Ability62: case AbilityTwoHandedSpin: case AbilityTwoHandedSlam:
    case AbilityTwoHandedSwing: case AbilityBlockStrike: case Ability93: case AbilityIntercept:
        return true;
    default:
        return a >= 160 && a < 230 && a != 216; // combat-combos' move ids (2.2.18: to 229; 216 AirLand has no strike)
    }
}
inline bool aimedShot(int a)
{
    switch (a) {
    case AbilityShoot: case AbilityChargedShot: case AbilityChargedShotRelease: case AbilitySalvoRelease:
    case AbilityFireball: case AbilityChargeFireball: case AbilityWaterSplash: case AbilityWandFirebolt:
    case AbilityWandWaterDrop: case AbilityFireSalvo: case AbilityWaterSalvo: case AbilityThrowBoomerang:
    case AbilityFirebolt: case AbilityBraceletFirebolt: case AbilityWaterDrop: case AbilityBraceletWaterDrop:
        return true;
    default:
        return false;
    }
}

struct Scene {
    float dx, dy, dz, d, ux, uy, reach, standoff;
};

// The target started a swing or a shot this creature can see coming (once per swing).
bool swingComing(Creature &c, Creature &t, Mind &m, const Scene &s, bool &shot)
{
    const auto &v = t.m_entityData;
    const int a = v.currentAbility;
    const int time = v.timeSinceAbility;
    const bool melee = meleeSwing(a);
    shot = !melee && aimedShot(a);
    if (!melee && !shot) {
        m.swingAbility = 0;
        return false;
    }
    const bool fresh = m.swinger != t.m_id || m.swingAbility != a || time < m.swingTime;
    m.swinger = t.m_id;
    m.swingAbility = (unsigned char)a;
    m.swingTime = time;
    if (!fresh)
        return false;
    if (melee) {
        // 2.2.18: a combo move's real wind-up too (great weapons wind up 330-820 ms; CombatCombos timing).
        const int lead = t.anticipationTime(a);
        if (time > lead + 120)
            return false;
        const bool longArm = v.equipment.weaponRight.category == ItemCategoryWeapon &&
                             (v.equipment.weaponRight.isTwoHanded() || v.equipment.weaponRight.id == WeaponLongsword);
        const float reach = 2.4f + .5f * (v.appearance.size[0] + c.m_entityData.appearance.size[0]) + (longArm ? 1.2f : 0.f);
        if (s.d > reach)
            return false;
    } else if (s.d > 45.f) {
        return false;
    }
    float ax = v.attackRotation[0], ay = v.attackRotation[1];
    float al = std::sqrt(ax * ax + ay * ay);
    if (al < .01f) {
        const float yaw = v.rotation[2] * .017453293f;
        ax = -std::sin(yaw);
        ay = std::cos(yaw);
        al = 1.f;
    }
    const float facing = (ax * -s.ux + ay * -s.uy) / al;
    return facing > (melee ? .35f : .93f);
}

// ---- phase changes --------------------------------------------------------------------------------------
inline void enter(Mind &m, unsigned char phase, int length)
{
    m.phase = phase;
    m.phaseMs = 0;
    m.phaseLen = length;
}
inline void dropPose(Creature::EntityData &e)
{
    if (e.currentAbility == AbilityMonsterCharge || e.currentAbility == AbilityBlock) {
        e.currentAbility = AbilityNone;
        e.timeSinceAbility = 100000;
    }
    e.charge = 0.f;
}
// How long this creature stands open after a string or a window (bosses grow quicker as they weaken).
inline int recoverLength(Creature &c, Mind &m, const Profile &p)
{
    float scale = m.hasteMs > 0 ? .7f : 1.f; // 2.2.19: a rally horn or a pack howl hurries it
    if (m.bossPhase == 1)
        scale = .85f;
    else if (m.bossPhase >= 2)
        scale = .65f;
    if (m.flags & Enraged)
        scale *= .8f;
    if(bossTier(c) || c.m_entityData.classType!=ClassNone)scale*=.68f;
    return jitter(m, int(p.recover * scale));
}
inline int stalkLength(Creature &c, Mind &m, const Profile &p)
{
    float scale = m.sinceEngage < 2500 ? .45f : 1.f;
    if (m.hasteMs > 0)
        scale *= .6f; // 2.2.19
    if (m.bossPhase >= 2 || (m.flags & Enraged))
        scale *= .7f;
    if(bossTier(c) || c.m_entityData.classType!=ClassNone)scale*=.52f;
    return int(float(between(m, p.stalkMin, p.stalkMax)) * scale);
}
inline int skillCooldown(Creature &c, Mind &m, unsigned char skill)
{
    // 2.2.19: the area ones (Leap 12 -> 20 s, Roar 16 -> 26 s, Bounce 8 -> 15 s, Sweep 7.5 -> 14 s) far rarer
    static const int base[SkillCount] = {0, 11000, 20000, 9000, 13000, 26000, 12000, 8000, 9000, 9000, 11000, 7000, 15000,
                                         14000 /* Sweep */};
    float scale = veteran(c) ? .8f : 1.f;
    if (m.style != 0xff)
        scale *= styleOf(m).skillCd; // 2.2.16: bulls charge often, spiders web often, golems sweep steadily
    if (m.bossPhase == 1)
        scale *= .75f;
    else if (m.bossPhase >= 2)
        scale *= .6f;
    return jitter(m, int(float(base[skill < SkillCount ? skill : 0]) * scale), .85f, 1.3f);
}

void enrage(World &w, Creature &c, Creature &t, Mind &m, ServerUpdates *out)
{
    auto &e = c.m_entityData;
    if (m.flags & Enraged)
        return;
    m.flags |= Enraged;
    m.baseDamage = e.multipliers.damage;
    m.baseSpeed = e.multipliers.attackSpeed;
    e.multipliers.damage *= 1.25f;
    e.multipliers.attackSpeed *= 1.2f;
    motes(out, head(c), 1.f, .18f, .1f, 14, .2f, .9f, 2.2f);
    cue(out, e.position, SoundCharge2, .5f, 1.f);
    float pitch = 1.f; // 2.2.18: its own cry (FoeCries.h)
    const int voice = cries::callOf(c, pitch);
    if (voice!=cries::WolfHowl || pack_hunt::call(w,c,t,out))cue(out,e.position,voice,pitch,.9f);
}

// The creature no longer fights: undo an enrage and forget the fight (CombatBehavior, no target).
void calm(Creature &c)
{
    Mind &m = c.m_foe;
    // Patch 714: a roused chicken whose quarry is gone (dead, escaped, out of reach) is a farm bird again.
    if (!flock::frenzy().empty() && flock::frenzy().erase(c.m_id) && m.family != 0xff)
        m.style = styleIdOf(c, m.family);
    if (!(m.flags & Engaged))
        return;
    auto &e = c.m_entityData;
    if ((m.flags & Enraged) && m.baseSpeed > 0.f) {
        e.multipliers.damage = m.baseDamage;
        e.multipliers.attackSpeed = m.baseSpeed;
    }
    dropPose(e);
    m.special = m.primary; // a boss's borrowed roar or a style's second special goes back to the first
    m.artNow = 0;          // 2.2.19: an art stops with the fight (its props fade on their own)
    m.hasteMs = 0;
    const bool left = m.phase == Flee && !bossTier(c);
    m.flags = 0;
    m.flags2 = left ? Disengaged : 0;
    if (left) {
        c.m_aggro.clear();
        c.m_hitCounts.clear();
        c.m_playerPursuit.travelers.clear();
        c.m_opponentId = 0;
        c.clearPath();
        e.binaryToggles.fastMovement = false;
        e.binaryToggles.faceAim = false;
        halt(e);
    }
    m.reactCd = 0;
    m.phase = Idle;
    m.focus = 0;
    m.taunter = 0;
    m.tauntMs = 0;
    m.bossPhase = 0;
    m.sinceEngage = 0;
    m.hazardMs = 0;
    m.parryMs = -1;
    m.baseDamage = m.baseSpeed = 0.f;
    for (auto &t : m.threat)
        t = Mind::Threat();
}

// A wind-up cut short by a heavy enough blow (or a stun): the creature reels and stands open.
bool interrupted(Creature &c, Mind &m, int elapsed, ServerUpdates *out)
{
    const float limit = bossTier(c) ? .045f : veteran(c) ? .06f : .08f;
    // 2.2.222: only a real blow breaks it (the old `elapsed < 450` clause let any long server tick, a zone load or
    // a hitch, break every wind-up and hand a boss a free 2.5 s stun).
    (void)elapsed;
    if (m.hurtWindup < limit)
        return false;
    auto &e = c.m_entityData;
    dropPose(e);
    halt(e);
    e.retreat = Vec(0.f, 0.f, 0.f);
    // 2.2.18 (the player: "The boss only gets stunned for like a second"): a boss whose wind-up is broken reels for a
    // real window (2.5 s); a veteran 1.2 s; the rest as before.
    if (bossTier(c))
        tell::stagger(c, c.m_foe.staggerRecentMs > 0 ? 2000 : 2500, out);
    else
        e.stunTime = (std::max)(e.stunTime, veteran(c) ? 1200 : 900);
    cue(out, e.position, SoundSwordHit03, .85f, 1.f);
    motes(out, head(c), 1.f, .86f, .5f, 6, .16f, .7f, 1.f); // 2.2.222: fewer and warm (was 10 near-white)
    m.specialCd = skillCooldown(c, m, m.special) / 2;
    m.flags &= (unsigned char)~Airborne;
    enter(m, Recover, 1000);
    return true;
}

// Allies within 24 blocks hear a roar and join against the target (a bounded scan).
void rally(World &w, Creature &c, Creature &target)
{
    // The wolf's voice already sent its bounded alert. Do not also run
    // the broad, unoccluded reinforcement scan for the same cry.
    float pitch=1.f;
    if(cries::voiceOf(c,pitch)==cries::WolfHowl)return;
    if (!spend(w, 1, ScansPerTick))
        return;
    int called = 0;
    for (auto &entry : w.m_creatures) {
        Creature *o = entry.second;
        if (!o || o == &c || o->m_entityData.hostilityType != HostilityEnemy || o->m_entityData.hp <= 0.f ||
            o->isPeaceful())
            continue;
        if (Vec(o->m_entityData.position - c.m_entityData.position).squaredLength() > 24.f * 24.f)
            continue;
        if (disengaged(*o) || !w.isHostile(o, &target))
            continue;
        float &a = o->m_aggro[target.m_id];
        a = (std::max)(a, 1.f);
        if (o->m_foe.phase == Recover || o->m_foe.phase == Stalk)
            o->m_foe.phaseLen = (std::min)(o->m_foe.phaseLen, o->m_foe.phaseMs + 250);
        if (++called >= 8)
            break;
    }
}

// A pack member far from the rest looks for the nearest ally to fall back to (bounded scan).
bool findAlly(World &w, Creature &c, Pos &at)
{
    if (!spend(w, 1, ScansPerTick))
        return false;
    float best = 36.f * 36.f;
    bool found = false, close = false;
    for (auto &entry : w.m_creatures) {
        Creature *o = entry.second;
        if (!o || o == &c || o->m_entityData.hostilityType != HostilityEnemy || o->m_entityData.hp <= 0.f ||
            disengaged(*o) || o->isPeaceful() || o->m_foe.phase == Flee)
            continue;
        const float d2 = Vec(o->m_entityData.position - c.m_entityData.position).squaredLength();
        if (d2 < 10.f * 10.f) {
            close = true;
            break;
        }
        if (d2 < best) {
            best = d2;
            at = o->m_entityData.position;
            found = true;
        }
    }
    return found && !close;
}

// ---- specials -------------------------------------------------------------------------------------------
// Whether the special can start now.
bool skillReady(World &w, Creature &c, Creature &t, Mind &m, const Scene &s)
{
    if (!m.special || m.specialCd > 0 || m.sinceEngage < 2500 || std::fabs(s.dz) > 4.f)
        return false;
    // 2.2.19: area specials only where they fit, and one area attack at a time (Mind::aoeCd); a boss's phase roar is
    // its own (Called).
    if (aoeSkill(m.special) && !(m.flags & Called) && (m.aoeCd > 0 || !aoeFits(c)))
        return false;
    switch (m.special) {
    case Charge: return s.d > 6.f && s.d < 22.f && onGround(c);
    case Leap: return s.d > 5.f && s.d < 15.f && onGround(c);
    case Bounce: return s.d > 3.f && s.d < 10.f && onGround(c);
    case Pounce: return s.d > 4.f && s.d < 11.f && onGround(c);
    case Spit: return s.d > 4.f && s.d < 18.f;
    case Web: return s.d > 4.f && s.d < 16.f;
    case Roar: return s.d < 8.f;
    case ShieldWall: return s.d < 10.f && shielded(c) && onGround(c);
    case Grab: return s.d < s.reach * 1.8f + 1.f;
    case Drain: return s.d < 8.f;
    case Blink: return s.d < 5.5f;
    case Dive: return s.d < 14.f;
    case Sweep: return s.d < s.reach * 1.6f + 1.f && onGround(c);
    default: return false;
    }
}

// The telegraph length of a special.
int tellLengthBase(Creature &c, unsigned char skill);
// 2.2.18: by level (FoeTelegraph.h clarity): low-level foes wind up longer, high-level ones a little shorter.
int tellLength(Creature &c, unsigned char skill) { return tell::scaleTell(c, tellLengthBase(c, skill)); }
int tellLengthBase(Creature &c, unsigned char skill)
{
    const bool boss = bossTier(c);
    switch (skill) {
    case Charge: return boss ? 800 : 950;
    case Leap: return boss ? 650 : 750;
    case Bounce: return 450;
    case Pounce: return pack_hunt::WindupMs;
    case Spit: return 650;
    case Web: return 750;
    case Roar: return 800;
    case ShieldWall: return 0;
    case Grab: return 520;
    case Drain: return 450;
    case Dive: return 900;
    case Sweep: return boss ? 700 : 850;
    default: return 0;
    }
}

// 2.2.16: the reach of a heavy body's sweep, and an arc of motes on the ground where it will land.
inline float sweepRadius(const Creature &c, const Scene &s) { return s.reach * 1.7f + 1.f + c.m_entityData.appearance.size[0] * .2f; }
void arc(ServerUpdates *out, const Pos &centre, float dirX, float dirY, float radius, int points)
{
    const float base = std::atan2(dirY, dirX);
    for (int i = 0; i < points; ++i) {
        const float a = base - 1.13f + 2.26f * float(i) / float((std::max)(1, points - 1));
        Pos p = centre;
        p[0] += Fixed(std::cos(a) * radius);
        p[1] += Fixed(std::sin(a) * radius);
        p[2] += Fixed(.2f);
        motes(out, p, 1.f, .35f, .2f, 1, .14f, .1f, .8f);
    }
}

// ---- 2.2.18 telegraph marks (the player: "ground circle aoe attacks ... need an indicator before they happen and a
// clear damage moment") -----------------------------------------------------------------------------------
// Every special draws the ground it will strike (FoeTelegraph.h marks; the client lays them as decals): the
// mark fills as the wind-up runs (to 80 % for the specials that still fly after the release: leaps, bounces,
// pounces, globs), and flashes at the moment the blow lands.
const float DangerR = 1.f, DangerG = .3f, DangerB = .14f;
inline bool markTick(const Mind &m, int elapsed)
{
    return m.phaseMs <= elapsed || m.phaseMs / 100 != (m.phaseMs - elapsed) / 100;
}
inline bool flies(unsigned char skill)
{
    return skill == Leap || skill == Bounce || skill == Pounce || skill == Spit || skill == Web;
}
// Where a jump launched now would come down (launch's own aim, without launching).
Pos landing(const Creature &c, const Creature &t, float lead, float maxDistance)
{
    const auto &e = c.m_entityData;
    const auto &v = t.m_entityData;
    float hx = float(v.position[0] - e.position[0]) + v.velocity[0] * lead;
    float hy = float(v.position[1] - e.position[1]) + v.velocity[1] * lead;
    const float l = std::sqrt(hx * hx + hy * hy);
    if (l > maxDistance) {
        hx *= maxDistance / l;
        hy *= maxDistance / l;
    }
    Pos spot = e.position;
    spot[0] += Fixed(hx);
    spot[1] += Fixed(hy);
    spot[2] = v.position[2] - Fixed(v.appearance.size[2] * .5f);
    return spot;
}
inline float slamRadius(Creature &c, unsigned char skill)
{
    return skill == Leap ? (bossTier(c) ? 6.f : 4.5f) + c.m_entityData.appearance.size[0] * .25f : 2.8f;
}
void beginSkill(World &w, Creature &c, Creature &t, Mind &m, const Scene &s, ServerUpdates *out)
{
    auto &e = c.m_entityData;
    enter(m, Special, tellLength(c, m.special));
    if (aoeSkill(m.special))
        m.aoeCd = (std::max)(m.aoeCd, aoeCooldownMs(c, m)); // 2.2.19: the shared area clock
    m.step = 0;
    m.hurtWindup = 0.f;
    m.flags &= (unsigned char)~(Airborne | Struck);
    halt(e);
    face(e, t.m_entityData);
    e.binaryToggles.fastMovement = false;
    // The pose: humanoid and giant rigs brace (Alpha's charge pose, with its rising charge note); beasts,
    // insects and slimes coil back.
    const bool coil = biteRig(c) || m.family == Slime || m.family == Insect;
    static constexpr tell::Gesture gestures[] = {
        tell::NoGesture, tell::Rush, tell::LeapBody, tell::SpitGlob, tell::SpinSilk, tell::Cry, tell::Tuck,
        tell::Claw, tell::Beat, tell::Gulp, tell::DrainBody, tell::Vanish, tell::LeapBody, tell::SweepBody
    };
    static_assert(sizeof(gestures) / sizeof(*gestures) == SkillCount, "one gesture per tactics special");
    if(m.special==Pounce)m.mark=t.m_entityData.position;
    tell::bodyMotion(out, c, gestures[m.special], m.phaseLen);
    switch (m.special) {
    case Blink: {
        motes(out, e.position, .62f, .4f, 1.f, 14, .18f, .8f, 1.5f);
        const float side = unit(m) < .5f ? .5f : -.5f;
        dash(w, c, -s.ux - s.uy * side, -s.uy + s.ux * side, 20.f, out);
        m.specialCd = skillCooldown(c, m, m.special);
        enter(m, Evade, 420);
        return;
    }
    case ShieldWall:
        e.currentAbility = AbilityBlock;
        e.timeSinceAbility = 0;
        m.phaseLen = between(m, 1700, 2500);
        cue(out, e.position, SoundShieldSwing, .8f, 1.f);
        return;
    case Dive:
        cue(out, e.position, SoundSwingSlow2, 1.8f, .9f);
        motes(out, head(c), .35f, .2f, .3f, 8, .14f, .6f, -.5f);
        return;
    default:
        break;
    }
    if (coil) {
        shove(e, -s.ux, -s.uy, 3.f, 0.f);
        cue(out, e.position, SoundCharge2, .55f, .8f);
    } else {
        e.currentAbility = AbilityMonsterCharge;
        e.timeSinceAbility = 0;
        e.charge = 0.f;
    }
    switch (m.special) {
    case Charge: case Leap: case Bounce: case Pounce: case Grab: case Drain: case Sweep:
        motes(out, head(c), .95f, .45f, .3f, 3, .12f, .5f, .8f); // 2.2.19: a few warm motes, not a burst
        dust(out, feet(c), 3, .7f);
        if (m.special == Sweep) {
            // A wide, slow wind-up: the arm (or the whole body) drawn back (2.2.20: its arc is marked late, skillMark).
            cue(out, e.position, SoundTrollGroan, .7f, .9f);
        }
        break;
    case Spit: {
        const Vec tone = spitTint(c);
        motes(out, head(c), tone[0], tone[1], tone[2], 4, .14f, .3f, .5f);
        break;
    }
    case Web:
        motes(out, head(c), .95f, .95f, .9f, 3, .12f, .3f, .5f);
        break;
    case Roar:
        motes(out, head(c), 1.f, .85f, .3f, 4, .14f, .5f, .8f);
        break;
    default:
        break;
    }
}

// Ends a special: its cooldown and a recovery window (or the string it leads into).
void finishSkill(Creature &c, Mind &m, const Profile &p, int recover)
{
    auto &e = c.m_entityData;
    dropPose(e);
    e.retreat[0] = e.retreat[1] = 0.f;
    m.flags &= (unsigned char)~Airborne;
    m.specialCd = skillCooldown(c, m, m.special);
    m.artCd = (std::max)(m.artCd, 2500); // 2.2.222: a curated art never right after a special (FoeArts.h)
    enter(m, Recover, recover);
}
// A special that landed goes straight into a short string.
void followUp(Creature &c, Mind &m, int hits)
{
    dropPose(c.m_entityData);
    c.m_entityData.retreat[0] = c.m_entityData.retreat[1] = 0.f;
    m.flags &= (unsigned char)~Airborne;
    m.specialCd = skillCooldown(c, m, m.special);
    m.artCd = (std::max)(m.artCd, 2500); // 2.2.222: a curated art never right after a special (FoeArts.h)
    enter(m, String, 4000);
    m.hitsLeft = (unsigned char)hits;
    m.hitIndex = 0;
    m.gapMs = 120;
}

// Launches a jump at where the target will be. Returns the landing spot.
Pos launch(Creature &c, Creature &t, Mind &m, float lead, float maxDistance, float rise)
{
    auto &e = c.m_entityData;
    const auto &v = t.m_entityData;
    Pos land = v.position;
    land[0] += Fixed(v.velocity[0] * lead);
    land[1] += Fixed(v.velocity[1] * lead);
    float hx = float(land[0] - e.position[0]), hy = float(land[1] - e.position[1]);
    float l = std::sqrt(hx * hx + hy * hy);
    if (l > maxDistance) {
        hx *= maxDistance / l;
        hy *= maxDistance / l;
        l = maxDistance;
    }
    const float up = rise + (std::max)(0.f, (std::min)(6.f, float(v.position[2] - e.position[2]) * 1.2f));
    const float flight = 2.f * up / 30.f;
    const float speed = flight > .05f ? l / flight : 0.f;
    e.velocity[2] = up;
    if (l > .01f) {
        e.retreat[0] = hx / l * speed;
        e.retreat[1] = hy / l * speed;
        m.dirX = hx / l;
        m.dirY = hy / l;
    }
    m.flags |= Airborne;
    Pos spot = e.position;
    spot[0] += Fixed(hx);
    spot[1] += Fixed(hy);
    spot[2] = v.position[2] - Fixed(v.appearance.size[2] * .5f);
    return spot;
}

// The ground blow of a leap or a bounce: grounded foes inside the ring (jumping or rolling clears it).
void slam(World &w, Creature &c, Creature &t, Mind &m, float radius, float power, int staggerMs, ServerUpdates *out)
{
    auto &e = c.m_entityData;
    const float base = c.attackPower();
    foesAround(w, c, t, [&](Creature &o) {
        const auto &v = o.m_entityData;
        const float x = float(v.position[0] - e.position[0]), y = float(v.position[1] - e.position[1]);
        const float d = std::sqrt(x * x + y * y);
        if (d > radius + v.appearance.size[0] * .5f || std::fabs(float(v.position[2] - e.position[2])) > 3.f ||
            !onGround(o))
            return;
        const float fall = 1.f - .4f * (std::min)(1.f, d / radius);
        const Vec push = d > .05f ? Vec(x / d * 12.f, y / d * 12.f, 10.f) : Vec(0.f, 0.f, 10.f);
        blow(w, c, o, base * power * fall, staggerMs, push, out, tell::GroundBlow); // 2.2.18: jump or roll, no parry
    });
    tell::impact(out, feet(c), radius, tell::impactWeight(power, radius));
    // Patch 701: where it comes down the ground itself breaks out to the edge of the blow (cracks, thrown earth)
    tell::flash(out, tell::Circle, feet(c), radius, 0.f, 0.f, .5f, .45f, .4f, 1.f, tell::Earth, 0, tell::SurfaceOnly);
    cue(out, e.position, SoundSlamGround, .8f, 1.f);
}

Verdict runSkill(World &w, Creature &c, Creature &t, Mind &m, const Profile &p, const Scene &s, int elapsed,
                 ServerUpdates *out)
{
    auto &e = c.m_entityData;
    const auto &v = t.m_entityData;
    const bool boss = bossTier(c);
    const float base = c.attackPower();
    token(w, t.m_id, c.m_id, 3);
    // The telegraph.
    if (m.step == 0 && m.special != ShieldWall) {
        if (m.special != Dive) {
            halt(e);
            if (m.special==Pounce) {
                // Fix the take-off line before the flash, leaving a late roll
                // or a sideways step free to carry the player out of it.
                if (m.phaseMs<m.phaseLen-pack_hunt::CommitMs)m.mark=v.position;
                e.binaryToggles.faceAim=true;
                e.attackRotation=Vec(m.mark-e.position);
            } else face(e, v);
        }
        if (interrupted(c, m, elapsed, out))
            return Hold;
        // 2.2.20: the outline flashes just before the release (client rimPulse).
        if (m.phaseMs - elapsed < m.phaseLen - tell::FlashLeadMs && m.phaseMs >= m.phaseLen - tell::FlashLeadMs)
            tell::flashBody(out, c, w.getClock());
        if (m.phaseMs / 200 != (m.phaseMs - elapsed) / 200) {
            if (m.special == Charge || m.special == Leap || m.special == Pounce)
                dust(out, feet(c), 2, .5f);
            else if (m.special == Spit) {
                const Vec tone = spitTint(c);
                motes(out, head(c), tone[0], tone[1], tone[2], 2, .16f, .3f, .4f);
            } else if (m.special == Web)
                motes(out, head(c), .95f, .95f, .9f, 2, .12f, .3f, .4f);
        }
        if (m.special == Roar && m.phaseLen - m.phaseMs <= 300 && e.currentAbility != AbilityScream) {
            // Alpha's scream: its call sounds as the wind-up ends.
            e.currentAbility = AbilityScream;
            e.timeSinceAbility = (std::max)(0, 300 - (m.phaseLen - m.phaseMs));
        }
        if (m.special == Dive) {
            // Hover over the quarry, high, before the plunge.
            steer(e, s.dx, s.dy, s.d > 2.5f ? 30.f : 0.f);
            const float wantZ = float(v.position[2]) + 6.f;
            e.velocity[2] = (std::max)(-4.f, (std::min)(5.f, (wantZ - float(e.position[2])) * 1.6f));
            face(e, v);
        }
        if (m.phaseMs < m.phaseLen)
            return Hold;
        // Release.
        m.step = 1;
        m.phaseMs = 0;
        dropPose(e);
        switch (m.special) {
        case Charge:
            m.dirX = s.ux;
            m.dirY = s.uy;
            m.phaseLen = 750;
            cue(out, e.position, SoundSmashJump, .8f, 1.f);

            break;
        case Leap:
            m.mark = launch(c, t, m, .35f, 14.f, 12.f);
            m.phaseLen = 2200;
            cue(out, e.position, SoundSmashJump, .9f, 1.f);
            break;
        case Bounce:
            m.mark = launch(c, t, m, .3f, 10.f, 10.f);
            m.phaseLen = 2000;
            cue(out, e.position, SoundSmashJump, 1.4f, .8f);
            break;
        case Pounce: {
            // Knockback decays in WorldUpdate. Instead commit a world-space
            // arc, and advance it with the same clock used for the jaws.
            const Vec gap(m.mark-e.position);
            const bool rat=pack_hunt::dungeonRat(c)!=pack_hunt::Other;
            const auto jump=pack_hunt::launch(gap[0],gap[1],
                (e.appearance.size[0]+v.appearance.size[0])*.5f,rat);
            m.mark=e.position;
            m.dirX=jump.dx;m.dirY=jump.dy;m.phaseLen=jump.ms;
            m.flags|=Airborne;
            e.velocity=e.retreat=Vec(0,0,0);
            tell::bodyMotion(out,c,tell::JawSnap,jump.ms,rat?.86f:1.14f);
            cue(out, e.position, SoundSwingSlow, rat?1.32f:.9f, rat?.6f:.85f);
            break;
        }
        case Spit:
        case Web: {
            // Break the line of sight and the glob never leaves.
            if (!w.inRange(head(c), v.position, true, 30.f)) {
                cue(out, e.position, SoundSwingSlow2, .6f, .5f);
                m.specialCd = skillCooldown(c, m, m.special) / 2;
                enter(m, Recover, 500);
                return Hold;
            }
            Pos at = v.position;
            at[0] += Fixed(v.velocity[0] * .45f);
            at[1] += Fixed(v.velocity[1] * .45f);
            at[2] = v.position[2] - Fixed(v.appearance.size[2] * .5f);
            m.mark = at;
            m.phaseLen = 550;
            cue(out, e.position, SoundSwingSlow2, 1.4f, .9f);
            {
                // Patch 701 (the player: "a lot of enemy attacks where they throw stuff aren't smooth animations.
                // They're all choppy"): the glob leaves the mouth once and the client flies it over its whole
                // arc every frame (it was three motes re-laid every 180 ms).
                const bool silk = m.special == Web;
                const Vec tone = spitTint(c);
                Pos land = at;
                land[2] += Fixed(.2f);
                tell::hurl(out, tell::BodyGlob, silk ? tell::Web : tell::Slime, head(c), land, m.phaseLen, silk ? .46f : .42f, 2.f,
                           silk ? .95f : tone[0], silk ? .95f : tone[1], silk ? .9f : tone[2]);
            }
            break;
        }
        case Roar: {
            // Everyone near with a line to it reels unless they block or roll.
            const float radius = boss ? 11.f : 9.f;
            foesAround(w, c, t, [&](Creature &o) {
                const auto &ov = o.m_entityData;
                const Vec away(ov.position - e.position);
                const float d = away.length();
                if (d > radius || !w.inRange(head(c), ov.position, true, radius + 1.f))
                    return;
                const Vec push = d > .05f ? Vec(away[0] / d * 10.f, away[1] / d * 10.f, 4.f) : Vec(0.f, 0.f, 4.f);
                blow(w, c, o, base * .2f, 900, push, out, tell::GroundBlow); // 2.2.18: block or roll it
            });

            // the roar itself rolling out through the air to as far as it reels you
            tell::spray(out, tell::Sound, head(c), radius, 3.2f, 0.f, 420, 1.f, .9f, .5f);
            rally(w, c, t);
            finishSkill(c, m, p, 900);
            return Hold;
        }
        case Grab:
            m.dirX = s.ux;
            m.dirY = s.uy;
            shove(e, s.ux, s.uy, 12.f, 0.f);
            m.phaseLen = 320;

            break;
        case Drain:
            m.dirX = s.ux;
            m.dirY = s.uy;
            dash(w, c, s.ux, s.uy, 22.f, out);
            m.phaseLen = 400;
            motes(out, head(c), .8f, .05f, .1f, 10, .16f, .6f, .5f);

            break;
        case Dive: {
            Vec to(v.position - e.position);
            if (to.squaredLength() > .01f)
                to.normalize();
            // The plunge rides the uncapped push (the flier's own speed is capped at a glide).
            e.retreat = Vec(to[0] * 16.f, to[1] * 16.f, 0.f);
            e.velocity[2] = to[2] * 16.f;
            e.currentAbility = AbilityForwardRoll; // Alpha's dive bite, with its own contact
            e.timeSinceAbility = 0;
            m.phaseLen = 650;

            break;
        }
        case Sweep: {
            // The sweep lands across the front (about 130 degrees) out to well past its normal reach.
            // Counter: step back out of the arc, get behind it, jump it, or roll through.
            const float radius = sweepRadius(c, s);
            const float fx = s.ux, fy = s.uy;
            foesAround(w, c, t, [&](Creature &o) {
                const auto &ov = o.m_entityData;
                const float x = float(ov.position[0] - e.position[0]), y = float(ov.position[1] - e.position[1]);
                const float d = std::sqrt(x * x + y * y);
                if (d > radius + ov.appearance.size[0] * .5f || std::fabs(float(ov.position[2] - e.position[2])) > 3.f ||
                    !onGround(o))
                    return;
                if (d > .3f && (x * fx + y * fy) / d < .42f)
                    return;
                const Vec push = d > .05f ? Vec(x / d * 13.f, y / d * 13.f, 6.f) : Vec(fx * 13.f, fy * 13.f, 6.f);
                blow(w, c, o, base * (boss ? 1.7f : 1.5f), 700, push, out);
            });
            // The follow-through of Alpha's charged strike, past its own hit (the sweep is the blow).
            e.currentAbility = AbilityMonsterChargeStrike;
            e.timeSinceAbility = c.anticipationTime(AbilityMonsterChargeStrike) + c.strikeTime(AbilityMonsterChargeStrike);
            cue(out, e.position, SoundSwingSlow, .55f, 1.f);
            {
                // 2.2.19: the sweep's impact at the middle of its arc
                Pos mid = feet(c);
                mid[0] += Fixed(fx * radius * .55f);
                mid[1] += Fixed(fy * radius * .55f);
                tell::impact(out, mid, radius * .6f, tell::impactWeight(boss ? 1.7f : 1.5f, radius));
                // Patch 701: the sweep's own wind, dust torn off the ground across its whole arc
                tell::flash(out, tell::Arc, feet(c), radius, std::atan2(fy, fx), 1.13f, .7f, .66f, .6f, 1.f, tell::Wind, 0, tell::SurfaceOnly);
            }
 // 2.2.18: the arc flashes as the sweep lands
            finishSkill(c, m, p, boss ? 900 : 1150);
            return Hold;
        }
        default:
            finishSkill(c, m, p, 600);
            return Hold;
        }
        return Hold;
    }
    // The action.
    switch (m.special) {
    case Charge: {
        e.binaryToggles.fastMovement = true;
        e.acceleration = Vec(m.dirX * 80.f, m.dirY * 80.f, 0.f);
        e.retreat[0] = m.dirX * 12.f;
        e.retreat[1] = m.dirY * 12.f;
        e.binaryToggles.faceAim = true;
        e.attackRotation = Vec(m.dirX, m.dirY, 0.f);
        if (m.phaseMs / 120 != (m.phaseMs - elapsed) / 120)
            dust(out, feet(c), 3, .6f);
        bool struck = false;
        foesAround(w, c, t, [&](Creature &o) {
            if (struck)
                return;
            const auto &ov = o.m_entityData;
            const float x = float(ov.position[0] - e.position[0]), y = float(ov.position[1] - e.position[1]);
            if (std::sqrt(x * x + y * y) > (e.appearance.size[0] + ov.appearance.size[0]) * .5f + 1.f ||
                std::fabs(float(ov.position[2] - e.position[2])) > 2.2f)
                return;
            // 2.2.222: was x2.0 / x2.3 with 1.1 s of stun, the hardest non-boss hit in the game on small chargers too.
            struck = blow(w, c, o, base * (boss ? 1.9f : 1.6f), 800, Vec(m.dirX * 16.f, m.dirY * 16.f, 9.f), out);
            if (struck)
                cue(out, ov.position, SoundSlamGround, 1.2f, .8f);
        });
        if (struck) {
            finishSkill(c, m, p, 700);
            return Hold;
        }
        // Into a wall or a tree: it stuns itself (the punish window).
        const float speed = std::sqrt(e.velocity[0] * e.velocity[0] + e.velocity[1] * e.velocity[1]);
        if (m.phaseMs > 160 && ((e.flags & (1 << CreatureFlagMovementBlocked)) || speed < 2.5f)) {
            if (boss) // 2.2.18: a boss that charged into a wall stands stunned for a real window
                tell::stagger(c, 3000, out);
            e.stunTime = (std::max)(e.stunTime, boss ? 1200 : 1500);
            cue(out, e.position, SoundSlamGround, .7f, 1.f);
            dust(out, e.position, 10, 1.f);
            finishSkill(c, m, p, 500);
            return Hold;
        }
        if (m.phaseMs >= m.phaseLen) {
            halt(e);
            finishSkill(c, m, p, boss ? 1000 : 1200);
        }
        return Hold;
    }
    case Leap:
    case Bounce: {

        if ((onGround(c) && m.phaseMs > 250) || m.phaseMs > m.phaseLen) {
            e.retreat = Vec(0.f, 0.f, 0.f);
            if (m.special == Leap) {
                slam(w, c, t, m, (boss ? 6.f : 4.5f) + e.appearance.size[0] * .25f, 1.8f, 700, out);
                finishSkill(c, m, p, boss ? 1100 : 1300);
            } else {
                slam(w, c, t, m, 2.8f, 1.1f, 400, out);
                finishSkill(c, m, p, 800);
            }
        }
        return Hold;
    }
    case Pounce: {
        const bool rat=pack_hunt::dungeonRat(c)!=pack_hunt::Other;
        const float portion=float(m.phaseMs)/(std::max)(1,m.phaseLen);
        const float run=pack_hunt::along(portion);
        const float span=std::sqrt(m.dirX*m.dirX+m.dirY*m.dirY);
        const float inv=span>.001f?1.f/span:0.f;
        const Vec facing(m.dirX*inv,m.dirY*inv,0);
        const Pos from=e.position;
        const float arc=pack_hunt::height(portion,rat);
        const Pos next=m.mark+Pos(Vec(m.dirX*run,m.dirY*run,arc+.04f));
        const Vec delta(next-from);
        halt(e);
        if(span>.001f)e.attackRotation=facing;
        // A stun or outside displacement must not turn into a teleport
        // back onto an obsolete attack line.
        if(e.stunTime>0 || delta.length()>2.f+.04f*elapsed) {
            finishSkill(c,m,p,750);
            return Hold;
        }
        e.velocity=e.retreat=Vec(0,0,0);
        bool struck=false,contact=false,wall=false;
        pack_hunt::sweep(delta[0],delta[1],delta[2],[&](float f) {
            Pos step=from+Pos(delta*f);
            const auto &size=e.appearance.size;
            // Test the entire body against voxels, doors and scenery on
            // every substep. Adjust for one stair, never a wall or a pit.
            const Fixed floor=m.mark[2]-Fixed(size[2]*.5f);
            int ground=int(floor+Fixed(1.2f));
            const int minZ=int(floor-Fixed(1.85f));
            while(ground>=minZ && !w.getBlock(int(step[0]),int(step[1]),ground,0).isSolid())--ground;
            if(ground<minZ || float(Fixed(ground+1)-floor)>1.1f) {wall=true;return false;}
            step[2]=(std::max)(step[2],Fixed(ground+1)+Fixed(.04f+.5f*size[2]));
            if(w.isBlocked(step,size,true)) {
                // A short hop under a lintel can flatten, but may not
                // enter a wall. Test the lower body envelope too.
                step[2]=Fixed(ground+1)+Fixed(.04f+.5f*size[2]);
                if(std::abs(float(step[2]-e.position[2]))>.34f || w.isBlocked(step,size,true)) {
                    wall=true;return false;
                }
            }
            e.position=step;
            foesAround(w,c,t,[&](Creature &o) {
                if(contact || !targetable(o) || !w.isHostile(&c,&o))return;
                const auto &ov=o.m_entityData;
                const Vec d(ov.position-step);
                if(!pack_hunt::reaches(d[0],d[1],d[2],(size[0]+ov.appearance.size[0])*.5f,
                    (size[2]+ov.appearance.size[2])*.5f,rat) ||
                   !w.inRange(step,ov.position,true,d.length()+.45f))return;
                // Consume this crossing even on a dodge. A slow tick or
                // the trailing body cannot hit again after the roll ends.
                contact=true;
                struck=blow(w,c,o,base*(rat?1.25f:1.5f),rat?360:600,
                    facing*(rat?5.f:8.f)+Vec(0,0,rat?2.5f:5.f),out);
            });
            return !contact;
        });
        if(struck)followUp(c,m,rat?1:2);
        else if(contact || wall || portion>=1.f) {
            if(wall)dust(out,feet(c),4,.45f);
            finishSkill(c,m,p,wall?1050:880);
        }
        return Hold;
    }
    case Spit:
    case Web: {
        const bool web = m.special == Web;
        const Vec tone = spitTint(c);
        // (2.2.222: no ground indicator while it flies; the glob itself is the tell. Patch 701: the glob is one
        // tell::hurl at the release, flown by the client.)

        if (m.phaseMs < m.phaseLen)
            return Hold;

        const float radius = web ? 2.f : 2.4f;
        foesAround(w, c, t, [&](Creature &o) {
            const auto &ov = o.m_entityData;
            const float x = float(ov.position[0] - m.mark[0]), y = float(ov.position[1] - m.mark[1]);
            if (std::sqrt(x * x + y * y) > radius + ov.appearance.size[0] * .5f ||
                std::fabs(float(ov.position[2] - m.mark[2])) > 2.5f)
                return;
            if (web) {
                if (onGround(o) && !ov.rollTime && !ov.binaryToggles.dodge)
                    tell::afflict(w, o, tell::StatusSlow, 1600, out);
            }
            else
                blow(w, c, o, base * .55f, 0, Vec(0.f, 0.f, 1.f), out, AbilityAmbush); // Alpha's poison
        });
        // it lands: its own stuff thrown out over the spot (the venom pool or the web it leaves follows)
        tell::flash(out, tell::Circle, m.mark, radius, 0.f, 0.f, web ? .95f : tone[0], web ? .95f : tone[1], web ? .9f : tone[2], 1.f,
                    web ? tell::Web : tell::Slime, 0, tell::SurfaceOnly);
        cue(out, m.mark, SoundWatersplashHit, web ? .7f : 1.3f, .7f);
        if (web) {
            tell::Strike silk;
            silk.at = m.mark;
            silk.linger = tell::ZoneWeb;
            silk.art = arts::WebLine;
            silk.lingerMs = 5500;
            silk.lingerR = radius;
            tell::artsLinger(w, c, silk, out);
        } else {
            m.hazard = m.mark;
            m.hazardMs = 2400;
            m.hazardTick = 0;
        }
        finishSkill(c, m, p, 600);
        return Hold;
    }
    case ShieldWall: {
        // Advance behind the shield; it only covers the front (FoeTactics.h shieldCovers).
        face(e, v);
        e.binaryToggles.fastMovement = false;
        if (e.currentAbility != AbilityBlock) {
            e.currentAbility = AbilityBlock;
            e.timeSinceAbility = 0;
        }
        steer(e, s.dx, s.dy, s.d > s.reach * .9f ? 18.f : 0.f);
        if (e.blockPower <= .05f) {
            // Guard broken.
            dropPose(e);
            e.stunTime = (std::max)(e.stunTime, 900);
            cue(out, e.position, SoundBlock, .6f, 1.f);
            m.specialCd = skillCooldown(c, m, m.special);
            enter(m, Recover, 700);
            return Hold;
        }
        if (m.phaseMs >= m.phaseLen || (m.phaseMs > 800 && s.d <= s.reach * 1.05f)) {
            if (s.d <= s.reach * 1.3f) {
                // The bash: Alpha's block strike, and whoever stands in front is knocked off balance.
                e.currentAbility = AbilityBlockStrike;
                e.timeSinceAbility = 0;
                e.charge = e.mp;
                blow(w, c, t, base * .3f, 900, Vec(s.ux * 10.f, s.uy * 10.f, 4.f), out);
                m.specialCd = skillCooldown(c, m, m.special);
                m.flags &= (unsigned char)~Airborne;
                enter(m, String, 4000);
                m.hitsLeft = 1;
                m.hitIndex = 1;
                m.gapMs = 200;
            } else {
                finishSkill(c, m, p, 400);
            }
        }
        return Hold;
    }
    case Grab: {
        bool struck = false;
        if (s.d <= (e.appearance.size[0] + v.appearance.size[0]) * .5f + 1.3f && std::fabs(s.dz) < 2.f)
            struck = blow(w, c, t, base * .8f, 1200, Vec(0.f, 0.f, 0.f), out);
        if (struck) {
            followUp(c, m, 2);
            return Hold;
        }
        if (m.phaseMs >= m.phaseLen)
            finishSkill(c, m, p, 1200); // it stumbles
        return Hold;
    }
    case Drain: {
        bool struck = false;
        if (!(m.flags & Struck) && s.d <= (e.appearance.size[0] + v.appearance.size[0]) * .5f + 1.4f &&
            std::fabs(s.dz) < 2.f) {
            struck = blow(w, c, t, base, 0, Vec(m.dirX * 6.f, m.dirY * 6.f, 2.f), out);
            if (struck) {
                m.flags |= Struck;
                e.hp = (std::min)(c.maxHP(), e.hp + base * .8f);
                motes(out, head(c), .85f, .05f, .1f, 12, .18f, .5f, 1.f);
            }
        }
        if (m.phaseMs >= m.phaseLen) {
            finishSkill(c, m, p, 700);
            if (m.flags & Struck)
                dash(w, c, -s.ux, -s.uy, 16.f, out);
        }
        return Hold;
    }
    case Dive:
        if (m.phaseMs >= m.phaseLen) {
            finishSkill(c, m, p, 1300);
            e.velocity[2] = (std::max)(e.velocity[2], 6.f);
            // 2.2.16: a swooper (bats, wisps, flies) carries on through and climbs away behind you.
            if (styleOf(m).move == MoveSwoop)
                shove(e, s.ux, s.uy, 11.f, 0.f);
            else
                shove(e, -s.ux, -s.uy, 8.f, 0.f);
        }
        return Hold;
    default:
        finishSkill(c, m, p, 600);
        return Hold;
    }
}

// A spit pool left behind: poison for whoever stands in it.
void hazardTick(World &w, Creature &c, Creature &t, Mind &m, int elapsed, ServerUpdates *out)
{
    if (m.hazardMs <= 0)
        return;
    const Vec tone = spitTint(c);
    // Patch 701: a pool of the venom itself lying there (it dries up as its time runs out), not a tinted disc.
    if (m.hazardMs/100 != (m.hazardMs-elapsed)/100)
        tell::prop(out,tell::ZoneAcid,m.hazard,2.1f,1.f,0.f,tone[0],tone[1],tone[2],std::clamp(float(m.hazardMs)/600.f,.2f,1.f),tell::Slime);
    m.hazardMs -= elapsed;
    m.hazardTick -= elapsed;
    if (m.hazardTick > 0)
        return;
    m.hazardTick = 600;
    const float base = c.attackPower();
    foesAround(w, c, t, [&](Creature &o) {
        const auto &ov = o.m_entityData;
        const float x = float(ov.position[0] - m.hazard[0]), y = float(ov.position[1] - m.hazard[1]);
        if (std::sqrt(x * x + y * y) > 2.1f || std::fabs(float(ov.position[2] - m.hazard[2])) > 2.f)
            return;
        blow(w, c, o, base * .18f, 0, Vec(0.f, 0.f, 0.f), out);
    });
}

// ---- strings --------------------------------------------------------------------------------------------
void startHit(Creature &c, Mind &m, const Profile &p, bool last)
{
    auto &e = c.m_entityData;
    if (e.currentAbility == AbilityMonsterCharge || e.currentAbility == AbilityBlock) {
        e.currentAbility = AbilityNone;
        e.timeSinceAbility = 100000;
        e.charge = 0.f;
    }
    if (e.race == RaceBiter || (!armed(c) && biteRig(c))) {
        e.currentAbility = AbilityBite;
        e.timeSinceAbility = 0;
        return;
    }
    // Half of an armed fighter's strings run the weapon chains the travelers use (combat-combos), the rest
    // Alpha's own weapon sequence with a special finisher now and then.
    if (armed(c) && m.step == 3 && combo::chainAttack(c, last && unit(m) < .5f)) {
        gateArea(c, e.velocity);
        return;
    }
    if (armed(c) && last && unit(m) < .45f && c.performSpecialAttack()) {
        gateArea(c, e.velocity); // 2.2.19: a weapon's spin or slam finisher only where an area blow fits
        return;
    }
    if (!c.performAttack() || e.timeSinceAbility != 0) {
        e.currentAbility = (unsigned char)c.nextAttackSkill();
        e.timeSinceAbility = 0;
    }
    gateArea(c, e.velocity); // 2.2.19: a string's blow is an area one only where it fits, and rarely
}

// The wind-up and the strike of the ability under way are running (its hold, the endlag, may be cut by the
// next hit of a string: the string's own gaps set the rhythm).
inline bool busy(Creature &c)
{
    const auto &e = c.m_entityData;
    return e.currentAbility != AbilityNone && e.currentAbility != AbilityMonsterCharge &&
           e.currentAbility != AbilityBlock && e.timeSinceAbility >= 0 &&
           e.timeSinceAbility < c.anticipationTime() + c.strikeTime();
}
// Charging abilities Alpha holds until released (an attack window waits for them).
inline bool holding(const Creature &c)
{
    switch (c.m_entityData.currentAbility) {
    case AbilityChargedShot: case AbilitySalvo: case AbilityChargeBoomerang: case AbilityChargeFireball:
    case AbilityCrush: case AbilitySwirl: case AbilityBlock:
        return true;
    default:
        return false;
    }
}

// Positioning between commitments: hold the standoff, circle (toward its slot around the target, so a pack
// surrounds), and turn the other way when it bumps into something.
void stalkMove(Creature &c, Creature &t, Mind &m, const Profile &p, const Scene &s, int elapsed)
{
    auto &e = c.m_entityData;
    const Style &st = styleOf(m);
    face(e, t.m_entityData);
    e.binaryToggles.fastMovement = false;
    if (e.flags & (1 << CreatureFlagMovementBlocked)) {
        m.orbit = -m.orbit;
        m.slot += 1.5708f;
    }
    // How often it changes its circling direction: skitterers and the erratic zig-zag, the rest now and then.
    m.hopMs -= elapsed;
    if (st.move == MoveSkitter || st.move == MoveErratic) {
        if (m.hopMs <= 0) {
            m.orbit = -m.orbit;
            m.hopMs = st.move == MoveSkitter ? between(m, 380, 700) : between(m, 300, 900);
        }
    } else if ((m.phaseMs + elapsed) / 1700 != m.phaseMs / 1700 && unit(m) < .35f) {
        m.orbit = -m.orbit;
    }
    float radial = (std::max)(-1.f, (std::min)(1.f, (s.d - s.standoff) * .7f));
    float tangent = p.strafe * m.orbit;
    if (packs(m.family) || st.move == MovePack) {
        // The bearing from the target to this creature, against its slot. A pack (wolves, gnolls) works
        // round to the target's back: each member's slot is spread about the side the target is not facing.
        const float bearing = std::atan2(-s.dy, -s.dx);
        float want = m.slot;
        if (st.move == MovePack) {
            const float yaw = t.m_entityData.rotation[2] * .017453293f;
            const float back = std::atan2(-std::cos(yaw), std::sin(yaw));
            want = back + (m.slot - 3.14159f) * .45f;
        }
        float diff = want - bearing;
        while (diff > 3.14159f)
            diff -= 6.2831853f;
        while (diff < -3.14159f)
            diff += 6.2831853f;
        if (std::fabs(diff) > .5f)
            tangent = (diff > 0.f ? 1.f : -1.f) * (std::max)(.6f, p.strafe);
    }
    float accel = 32.f * st.pace;
    switch (st.move) {
    case MoveLurk:
        // Creeps; holds still most of the time at its distance (a spider on its thread, a crocodile).
        radial *= .5f;
        if (std::fabs(s.d - s.standoff) < 2.f)
            accel *= .35f;
        break;
    case MoveSidle:
        radial *= .4f; // crabs: sideways round you
        tangent = m.orbit;
        break;
    case MoveShamble:
    case MoveHeavy:
        accel = (std::min)(accel, 20.f);
        break;
    case MoveKite:
        // Too close: back off while facing you (a walk backwards, not a dash).
        if (s.d < s.standoff * .6f) {
            radial = -1.f;
            accel = 46.f * st.pace;
            e.binaryToggles.fastMovement = true;
        }
        break;
    case MoveTimid:
        tangent *= .4f;
        break;
    default:
        break;
    }
    // Tangent of the circle around the target (counter-clockwise for +1).
    const float tx = s.uy, ty = -s.ux;
    const float mx = s.ux * radial + tx * tangent, my = s.uy * radial + ty * tangent;
    const float amount = std::sqrt(mx * mx + my * my);
    if (st.move == MoveHop && m.family != Flier) {
        // Hoppers move in hops: a spring along the way it wants to go, then it sits until the next.
        halt(e);
        if (amount >= .15f && onGround(c) && m.hopMs <= 0) {
            shove(e, mx, my, 6.f + 2.f * st.pace, m.family == Slime ? 7.5f : 6.f);
            m.hopMs = between(m, 480, 820);
        }
    } else {
        steer(e, mx, my, amount < .15f ? 0.f : accel);
    }
    if (m.family == Flier) {
        const float wantZ = float(t.m_entityData.position[2]) + 4.5f;
        e.velocity[2] = (std::max)(-4.f, (std::min)(4.f, (wantZ - float(e.position[2])) * 1.5f));
    }
}

void evade(World &w, Creature &c, Creature &t, Mind &m, const Profile &p, const Scene &s, ServerUpdates *out, bool back)
{
    // 2.2.16: the way it evades is its style's (stepOf): farm animals, the dead, brutes and rooted things
    // do not evade at all; only agile kinds dash, a short burst on a long cooldown, and then follow up.
    auto &e = c.m_entityData;
    const float side = unit(m) < .5f ? 1.f : -1.f;
    float x = back ? -s.ux : s.uy * side - s.ux * .35f;
    float y = back ? -s.uy : -s.ux * side - s.uy * .35f;
    unsigned char step = stepOf(c, m);
    if ((step == StepDash || step == StepRoll || step == StepBlink) && m.dashCd > 0)
        step = StepShuffle; // the dash is spent: a plain sidestep instead
    switch (step) {
    case StepNone:
        m.evadeCd = between(m, 1500, 2500);
        return;
    case StepRoll:
        if (onGround(c)) {
            // A true roll (Alpha's: invulnerable while it lasts), shorter than the traveler's.
            const float l = std::sqrt(x * x + y * y);
            e.velocity = Vec(x / l * 11.f, y / l * 11.f, 3.f);
            e.rollTime = RollDurationMs;
            cue(out, e.position, SoundRoll, 1.1f, .7f);
        } else {
            shove(e, x, y, 9.f, 0.f);
        }
        m.dashCd = between(m, 6000, 10000);
        break;
    case StepDash:
        dash(w, c, x, y, back ? 17.f : 15.f, out);
        m.dashCd = between(m, 6000, 10000);
        break;
    case StepBlink:
        motes(out, e.position, .62f, .4f, 1.f, 10, .16f, .7f, 1.4f);
        dash(w, c, x, y, 18.f, out);
        m.dashCd = between(m, 5000, 8000);
        break;
    case StepHop:
        shove(e, x, y, 8.f, 5.f);
        cue(out, e.position, SoundSwingSlow2, 1.7f, .35f);
        break;
    default: // StepShuffle
        shove(e, x, y, 6.5f, 0.f);
        break;
    }
    m.evadeCd = m.family == Insect ? between(m, 2200, 3600) : between(m, 2800, 4600);
    enter(m, Evade, step == StepDash || step == StepBlink ? 300 : 360);
    m.step = step; // the counter out of the evade: a dash is a positioning step, almost always followed up
}

// ---- 2.2.16: the style applied to the family profile ------------------------------------------------------
Profile tuned(Creature &c, const Mind &m)
{
    Profile p = profile(m.family);
    const Style &st = styleOf(m);
    p.dodge *= st.dodge;
    if (stepOf(c, m) == StepNone)
        p.dodge = 0.f;
    if (st.strafe >= 0.f)
        p.strafe = st.strafe;
    p.spacing *= st.spacing;
    p.stalkMin = short(float(p.stalkMin) * st.stalk);
    p.stalkMax = short(float(p.stalkMax) * st.stalk);
    if (st.move == MoveTimid) {
        // A dog's or a horse's answer: a bite or a kick or two, not a fighter's string.
        p.comboMin = 1;
        p.comboMax = (std::min)(p.comboMax, (unsigned char)2);
        p.feint = 0.f;
    }
    if (st.move == MoveShamble || st.move == MoveHeavy)
        p.feint = 0.f;
    return p;
}

// Slimes split when a big one is badly hurt (the player's brief: "slimes bounce and split"): two small ones hop
// off it, already angry at whoever hit it. They are summoned bodies (AppearanceFlagSummoned: no loot, no
// further split, gone once nobody is within 80 blocks), and the world holds at most 24 of them.
inline void dressPuffling(const Creature &owner, Creature::EntityData &b)
{
    if (std::strncmp(owner.m_entityData.name, "Old Puffmother", 15) != 0) return;
    if (const auto *body = dungeon_bosses::bodyNamed("Puffball Roller")) {
        dungeon_bosses::shape(*body, b.appearance, &b.equipment);
        b.appearance.appearanceFlags |= 1 << AppearanceFlagSummoned;
        std::memset(b.name, 0, sizeof(b.name));
        std::strncpy(b.name, body->foe.name, sizeof(b.name)-1);
    }
}

void split(World &w, Creature &c, Creature &t, ServerUpdates *out)
{
    auto &e = c.m_entityData;
    Mind &m = c.m_foe;
    m.flags2 |= SplitDone;
    if ((e.appearance.appearanceFlags & (1 << AppearanceFlagSummoned)) || e.appearance.size[0] < 1.2f || !out)
        return;
    long long id = 0;
    int splits = 0;
    for (auto &entry : w.m_creatures) {
        if (entry.first < id)
            id = entry.first;
        const Creature *o = entry.second;
        if (o && o->m_foe.style == SSlime && (o->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagSummoned)))
            ++splits;
    }
    if (splits >= 24)
        return;
    for (int i = 0; i < 2; ++i) {
        --id;
        Creature *bit = new Creature(id);
        auto &b = bit->m_entityData;
        b.hostilityType = HostilityEnemy;
        b.race = e.race;
        b.level = e.level;
        b.appearance = e.appearance;
        b.appearance.size *= .62f;
        b.appearance.headScale *= .62f;
        b.appearance.chestScale *= .62f;
        b.appearance.appearanceFlags = (b.appearance.appearanceFlags & ~(1 << AppearanceFlagTinted)) |
                                       (1 << AppearanceFlagSummoned);
        b.multipliers = e.multipliers;
        b.multipliers.hp *= .3f;
        b.multipliers.damage *= .55f;
        b.equipment = e.equipment;
        // No tag: a keeper's or scenario's split must never count as the tagged creature itself.
        b.questZone = plasma::Vector<3, int>(-1, -1, 0);
        // 2.2.18: a dungeon blob's halves keep its body (a summon's tag and its name; still no clear or count).
        if (dungeon_bosses::bodyOf(c)) {
            b.questZone = plasma::Vector<3, int>(e.questZone[0], e.questZone[1], dungeon_bosses::SummonTag);
            std::memcpy(b.name, e.name, sizeof(b.name));
            dressPuffling(c, b);
        }
        const float side = i ? 1.f : -1.f;
        b.position = e.position;
        b.position[0] += Fixed(-std::sin(m.slot) * side * 1.2f);
        b.position[1] += Fixed(std::cos(m.slot) * side * 1.2f);
        b.origin = b.position;
        b.velocity = Vec(-std::sin(m.slot) * side * 6.f, std::cos(m.slot) * side * 6.f, 8.f);
        b.hp = bit->maxHP();
        auto *behavior = new SequentialBehavior();
        behavior->m_behaviors.push_back(new CombatBehavior(20.0f));
        behavior->m_behaviors.push_back(new RandomWalkBehavior());
        bit->m_behavior = behavior;
        bit->m_despawnDistance = 60.f;
        bit->m_aggro[t.m_id] = 1.f;
        w.m_creatures[id] = bit;
    }
    cue(out, e.position, SoundSlimeGroan, .8f, 1.f);
    const auto pigment = arts::secretion(c,Vec(.55f,1.f,.55f));
    motes(out, e.position,pigment[0],pigment[1],pigment[2],14,.2f,1.f,1.2f);
}

// ---- patch 714: who runs from a blow --------------------------------------------------------------------
// The player, 2026-12-08: "Please make a lot of enemies stop running away when you first hit them. Or like make them
// just a tiny bit slower so I can at least catch up to them. A lot of enemies on the overworld run on first hit,
// but I think that should mainly only be farm animals. They should also be less likely to run if they're in a
// group. If it's a group of chickens, as soon as the player hurts one, I want them all to rush the player like
// zelda."
// - Only the farm's small stock and the birds bolt from a blow; the wild's harmless animals answer it (styleIdOf).
// - A cowardly fighter (goblins, imps, monkeys, bandits, critters, archers, casters) breaks off only when badly
//   hurt (fleeAt), never in a fight's first five seconds, seldom beside one friend and never beside two (drive).
// - One of the farm's stock struck among its own kind may stand and kick back: the more of them, the likelier.
// - A chicken struck among other chickens brings every chicken within 42 blocks down on whoever struck it, for
//   half a minute from the last blow on any of them.
// - Whatever runs away runs slower than a traveler walks (FleePace.h).
namespace flock {
// A blow has just landed on c in its fight with t. True when its way of fighting changed (taken up next tick).
bool struck(World &w, Creature &c, Creature &t, Mind &m, ServerUpdates *out)
{
    auto &e = c.m_entityData;
    if (!c.isPeaceful())
        return false;
    const int now = w.getClock();
    if (e.race == RaceChicken) {
        const bool already = frenzied(c);
        Creature *birds[32];
        int roused = 0;
        for (auto &entry : w.m_creatures) {
            Creature *o = entry.second;
            if (!o || o->m_entityData.race != RaceChicken || o->m_entityData.hp <= 0.f ||
                o->m_entityData.hostilityType != HostilityEnemy || !o->isPeaceful() ||
                Vec(o->m_entityData.position - e.position).squaredLength() > FrenzyReach * FrenzyReach)
                continue;
            birds[roused++] = o;
            if (roused >= 32)
                break;
        }
        if (roused < 2)
            return false; // a lone chicken runs
        auto &until = frenzy();
        if (until.size() > 256)
            for (auto it = until.begin(); it != until.end();)
                it = it->second - now <= 0 ? until.erase(it) : std::next(it);
        for (int i = 0; i < roused; ++i) {
            Creature &o = *birds[i];
        if (disengaged(o)) continue;
            const bool fresh = !until.count(o.m_id);
            until[o.m_id] = now + FrenzyMs;
            float &a = o.m_aggro[t.m_id];
            a = (std::max)(a, 4.f);
            if (o.m_foe.family != 0xff)
                o.m_foe.style = SFlock;
            if (o.m_entityData.currentAbility == AbilitySleep)
                o.m_entityData.currentAbility = AbilityNone;
            o.m_wildAsleep = false;
            if (fresh)
                motes(out, head(o), 1.f, 1.f, .94f, 5, .12f, .5f, 1.2f);
        }
        if (already)
            return false;
        dropPose(e);
        enter(m, Approach, 0);
        return true;
    }
    if (m.style != SPrey || (m.flags2 & HerdAsked))
        return false;
    m.flags2 |= HerdAsked;
    const int others = company(w, c, HerdReach, true);
    const float stand = others >= 3 ? .8f : others == 2 ? .6f : others == 1 ? .35f : 0.f;
    if (unit(m) >= stand)
        return false;
    m.flags2 |= StandsNow;
    dropPose(e);
    enter(m, Stalk, 300);
    return true;
}
// A roused chicken's half minute is over, or its quarry is down: it is a farm bird again.
bool over(World &w, Creature &c, Creature &t)
{
    const auto it = frenzy().find(c.m_id);
    if (it == frenzy().end() || (it->second - w.getClock() > 0 && targetable(t)))
        return false;
    c.m_aggro.erase(t.m_id);
    c.m_hitCounts.erase(t.m_id);
    if (c.m_opponentId == t.m_id)
        c.m_opponentId = 0;
    calm(c); // (forgets the frenzy and takes its own style back)
    frenzy().erase(c.m_id);
    if (c.m_foe.family != 0xff)
        c.m_foe.style = styleIdOf(c, c.m_foe.family);
    halt(c.m_entityData);
    c.m_entityData.binaryToggles.fastMovement = false;
    return true;
}
}

// Reactions to a blow it just took (a fresh rise of m.hurt this tick), by style.
Verdict react(World &w, Creature &c, Creature &t, Mind &m, const Profile &p, const Scene &s, float struck,
              ServerUpdates *out)
{
    auto &e = c.m_entityData;
    const Style &st = styleOf(m);
    const float health = e.hp / (std::max)(1.f, c.maxHP());
    if ((st.react & ReactSplit) && !(m.flags2 & SplitDone) && health < .5f && m.phase != Special && !bossTier(c))
        split(w, c, t, out);
    if (struck <= 0.f)
        return Pass;
    if ((st.react & ReactHowl) && !(m.flags2 & Howled)) {
        // The first blow of the fight: the pack hears it.
        m.flags2 |= Howled;
        // 2.2.18: its own call (a gnoll's yip-howl, a goblin's shriek, a wolf's howl; FoeCries.h).
        float pitch = 1.f;
        const int voice = cries::callOf(c, pitch);
        const bool howl=voice==cries::WolfHowl;
        if (!howl || pack_hunt::call(w,c,t,out)) {
            cue(out, e.position, voice, pitch, 1.f);
            motes(out, head(c), 1.f, .85f, .3f, 6, .14f, .5f, 1.f);
            if (!howl)rally(w, c, t);
            else tell::bodyMotion(out,c,tell::Cry,560,.85f);
        }
    }
    if (m.reactCd > 0)
        return Pass;
    const bool open = m.phase == Approach || m.phase == Stalk || m.phase == Close || m.phase == Recover ||
                      m.phase == Withdraw;
    if ((st.react & ReactBristle) && s.d < s.reach * 1.4f && meleeSwing(t.m_entityData.currentAbility)) {
        // Quills: whoever struck it up close is pricked.
        m.reactCd = 900;
        blow(w, c, t, c.attackPower() * .3f, 0, Vec(s.ux * 4.f, s.uy * 4.f, 2.f), out);
        cue(out, e.position, SoundSpikeTrap, 1.3f, .7f);
        motes(out, e.position, .9f, .85f, .7f, 8, .12f, .8f, .4f);
        return Pass;
    }
    if (st.react & ReactPanic) {
        m.reactCd = 600;
        dropPose(e);
        enter(m, Flee, between(m, 2500, 4000));
        return Hold;
    }
    if ((st.react & ReactRiposte) && (m.phase == Stalk || (m.phase == Recover && m.phaseMs > m.phaseLen / 2)) &&
        s.d < s.reach * 1.5f && p.own) {
        // Struck while it squares up: it answers at once.
        m.reactCd = between(m, 2600, 4000);
        dropPose(e);
        enter(m, Windup, between(m, 120, 200));
        m.hurtWindup = 0.f;
        return Hold;
    }
    if ((st.react & ReactRecoil) && open && struck > .02f && stepOf(c, m) != StepNone && m.phase != Recover) {
        m.reactCd = between(m, 2200, 3400);
        dropPose(e);
        shove(e, -s.ux, -s.uy, 7.f, 4.f);
        enter(m, Evade, 320);
        m.step = StepHop;
        return Hold;
    }
    return Pass;
}

// ---- the driver -----------------------------------------------------------------------------------------
// Patch 712 (FoeLevelFloor.h): an enemy below its kind's least level is raised to it, once, with its share of health.
inline void leastLevel(Creature &c)
{
    auto &e = c.m_entityData;
    const int tag = e.questZone[2];
    if (town_depths::townSentinel(tag) || elites::legend(tag) || tag == tell::ScarBossTag || tag == tell::ScarGuardianTag ||
        tag == hill::BossTag || quests::actor(tag) || arena::foe(tag))   // 740: the sand's foes are matched to the traveler
        return;
    const auto *body = dungeon_bosses::bodyOf(c);
    const int least = foe_floor::scaled(body && body->shape.own ? foe_floor::ofBody(body->shape.size[0], body->tier)
                                                                 : foe_floor::ofRace(e.race),
                                        difficulty::level());
    if (e.level >= least)
        return;
    const float share = e.hp / (std::max)(1.f, c.maxHP());
    e.level = least;
    e.hp = c.maxHP() * (share > 1.f ? 1.f : share);
}
inline bool active(World &w, Creature &c)
{
    const auto &e = c.m_entityData;
    if (w.m_client || !w.m_livingGeography || e.hostilityType != HostilityEnemy)
        return false;
    if (angling::schoolKind(e.questZone[2]) >= 0)
        return false;
    if (c.m_foe.family == 0xff) {
        leastLevel(c);
        resolve(c);
    }
    return c.m_foe.family != None;
}

// 2.2.18 (the player: "there are so many times during the fight that they walk out of the area and regen full health
// ... The boss fight area was also way too small"): a boss with an arena (tell::setArena) never leaves it. While
// its quarry fights inside (or at the edge) it fights as usual; with the quarry gone out it walks back in and
// holds the edge facing it, and it lets that quarry go only after it has stayed 30 blocks beyond the edge for
// 10 s (no instant heal: tell::mend).
bool arenaHold(World &w, Creature &c, Creature &t, int elapsed)
{
    (void)w;
    Mind &m = c.m_foe;
    if (m.arenaR <= 0.f)
        return false;
    auto &e = c.m_entityData;
    auto flat = [&](const Pos &p) {
        const float x = float(p[0] - m.arena[0]), y = float(p[1] - m.arena[1]);
        return std::sqrt(x * x + y * y);
    };
    const float mine = flat(e.position), theirs = flat(t.m_entityData.position);
    if (theirs > m.arenaR + 30.f) {
        m.arenaGoneMs += elapsed;
        if (m.arenaGoneMs > 10000) {
            c.m_aggro.erase(t.m_id);
            c.m_hitCounts.erase(t.m_id);
            if (c.m_opponentId == t.m_id)
                c.m_opponentId = 0;
            m.arenaGoneMs = 0;
        }
    } else {
        m.arenaGoneMs = 0;
    }
    if (theirs <= m.arenaR + 6.f && mine <= m.arenaR + 6.f)
        return false;
    c.clearPath();
    face(e, t.m_entityData);
    e.binaryToggles.fastMovement = false;
    if (mine > m.arenaR - 1.5f)
        steer(e, float(m.arena[0] - e.position[0]), float(m.arena[1] - e.position[1]), 40.f);
    else
        halt(e);
    return true;
}

// 2.2.18: the dungeon bosses' own moves and phases (DungeonBossFight.inl, included after this file).
namespace dungeon_fight {
bool owns(const Creature &c);
Verdict drive(World &w, Creature &c, Creature &t, Mind &m, const Scene &s, int elapsed, ServerUpdates *out);
}
// 2.2.19: the curated abilities (FoeArts.inl, included after DungeonBossFight.inl).
namespace arts {
void pick(Creature &c, Mind &m);
bool overlaps(unsigned char skill);
bool ready(World &w, Creature &c, Creature &t, Mind &m, const Scene &s);
void begin(World &w, Creature &c, Creature &t, Mind &m, const Scene &s, ServerUpdates *out);
Verdict run(World &w, Creature &c, Creature &t, Mind &m, const Profile &p, const Scene &s, int elapsed, ServerUpdates *out);
}
// 2.2.19: the roster menders' group heal (DungeonRoster.inl, included after DungeonBossFight.inl).
namespace dungeon_roster {
Verdict drive(World &w, Creature &c, Creature &t, Mind &m, int elapsed, ServerUpdates *out);
}

Verdict drive(World &w, Creature &c, Creature &t, int elapsed, ServerUpdates *out, bool inSight)
{
    auto &e = c.m_entityData;
    const auto &v = t.m_entityData;
    Mind &m = c.m_foe;
    const Profile p = tuned(c, m); // 2.2.16: the family's profile in this creature's own style
    const Style &st = styleOf(m);
    const bool boss = bossTier(c);
    if (!(m.flags & Engaged)) {
        m.flags |= Engaged;
        m.sinceEngage = 0;
        m.specialCd = between(m, 2500, 6000);
        m.hurt = m.hurtWindup = 0.f;
        m.lastHurt = 0.f;
        m.flags2 = 0;
        m.dashCd = between(m, 2000, 5000);
        m.artCd = between(m, 4000, 7000); // 2.2.19: an art not at once
        enter(m, Approach, 0);
    }
    if (m.staggered) {
        // 2.2.18: out of a stun window (a knockdown, a broken guard, a broken wind-up): it gathers itself first.
        m.staggered = false;
        dropPose(e);
        m.parryMs = -1;
        m.hurtWindup = 0.f;
        m.flags &= (unsigned char)~Airborne;
        enter(m, Recover, between(m, 350, 650));
    }
    m.phaseMs += elapsed;
    m.sinceEngage += elapsed;
    m.specialCd -= elapsed;
    m.evadeCd -= elapsed;
    m.guardCd -= elapsed;
    m.regroupMs -= elapsed;
    m.reactCd -= elapsed;
    m.dashCd -= elapsed;
    m.aoeCd -= elapsed; // 2.2.19
    m.artCd -= elapsed;
    const float decay = std::exp(-float(elapsed) / 3000.f);
    m.hurt *= decay;
    const float struck = m.hurt - m.lastHurt * decay; // a blow since the last tick (noteHit adds to hurt)
    m.lastHurt = m.hurt;
    // A real blow during flight can turn a fighter around. Skittish prey
    // keep running. Proximity, a whiff and a pack call add no hurt.
    if (m.phase == Flee && struck > 0.f && !boss && st.move != MoveTimid) {
        m.flags |= Fled;
        m.reactCd = 700;
        e.binaryToggles.fastMovement = false;
        enter(m, Stalk, 350);
    }
    hazardTick(w, c, t, m, elapsed, out);
    // Patch 714: a roused flock calms when its time is up; a blow on a farm animal is weighed (flock::struck).
    if (!boss && flock::frenzied(c) && flock::over(w, c, t))
        return Hold;
    if (struck > 0.f && !boss && flock::struck(w, c, t, m, out))
        return Hold;

    Scene s;
    s.dx = float(v.position[0] - e.position[0]);
    s.dy = float(v.position[1] - e.position[1]);
    s.dz = float(v.position[2] - e.position[2]);
    s.d = std::sqrt(s.dx * s.dx + s.dy * s.dy);
    s.ux = s.d > .01f ? s.dx / s.d : 0.f;
    s.uy = s.d > .01f ? s.dy / s.d : 1.f;
    s.reach = crab_strike::large(e) ? crab_strike::approach(e.appearance.size[0],v.appearance.size[0])
                                   : e.appearance.size[0] * 2.f + v.appearance.size[0];
    const bool ranged = m.family == Marksman || m.family == Caster;
    s.standoff = ranged || m.family == Flier ? p.spacing : s.reach * p.spacing;

    // 2.2.18: a dungeon boss (DungeonBosses.h) runs its own signature moves and turns at half and a quarter
    // health; between its moves it fights on below in its race's style.
    const bool dungeonBoss = boss && dungeon_fight::owns(c);
    if (dungeonBoss && dungeon_fight::drive(w, c, t, m, s, elapsed, out) == Hold)
        return Hold;
    if (!boss && m.style == SMender && dungeon_roster::drive(w, c, t, m, elapsed, out) == Hold)
        return Hold;
    // Bosses: the 66 % and 33 % turns.
    const float health = e.hp / (std::max)(1.f, c.maxHP());
    if (boss && !dungeonBoss && m.phase != Special && m.phase != ArtPhase) {
        if ((m.bossPhase == 0 && health < .66f) || (m.bossPhase == 1 && health < .33f)) {
            ++m.bossPhase;
            if (m.bossPhase >= 2) {
                enrage(w, c, t, m, out);
                rally(w, c, t);
            }
            if (m.surfaceSpecial || e.race == RaceBiter) {
                dropPose(e);
                m.artCd = 0;
                if (arts::ready(w,c,t,m,s)) arts::begin(w,c,t,m,s,out);
                else {
                    tell::bodyMotion(out,c,tell::Cry,340,.65f);
                    enter(m,Recover,420);
                }
                return Hold;
            }
            // The turn is a roar; the boss's own special comes back once it is over (Called).
            dropPose(e);
            m.special = Roar;
            m.flags |= Called;
            beginSkill(w, c, t, m, s, out);
            return Hold;
        }
    } else if (!boss && !(m.flags & Enraged) && m.phase != Special && m.phase != Flee &&
               (st.enrage < 0.f ? enrages(c, m.family) && health < .3f : health < st.enrage)) {
        // 2.2.16: a style's own threshold (orcs, gnolls and werewolves at half health; golems never).
        enrage(w, c, t, m, out);
    }
    // A boss's phase roar borrowed the special slot; give it back once the roar is over.
    if ((m.flags & Called) && m.phase != Special) {
        m.flags &= (unsigned char)~Called;
        m.special = m.primary;
        m.specialCd = (std::min)(m.specialCd, 3500);
    } else if (m.phase != Special && m.special != m.primary) {
        m.special = m.primary; // a style's second special was used: the first one leads again
    }
    // 2.2.16: reactions to a blow just taken (howl, recoil, riposte, quills, panic, split).
    if (m.phase != Special && m.phase != ArtPhase && m.phase != Flee && react(w, c, t, m, p, s, struck, out) == Hold)
        return Hold;
    // Prey (sheep, pigs, chickens, bunnies ...): it never fights; it runs until it is well clear, then
    // forgets the fight.
    if (st.move == MoveTimid && st.flee >= 1.f && m.phase != Special) {
        if (m.phase != Flee)
            enter(m, Flee, between(m, 2500, 4000));
        if (s.d > 28.f || m.sinceEngage > 30000) {
            calm(c);
            return Hold;
        }
        if (m.phaseMs >= m.phaseLen)
            enter(m, Flee, between(m, 2500, 4000));
    }

    // Running away (once a fight), then back to its friends or, cornered, back at it.
    const float flee = boss ? 0.f : fleeAt(c, m.family);
    // Patch 714 (the player: "stop running away when you first hit them ... less likely to run if they're in a group"):
    // never in a fight's first five seconds, so never from the blow that opened it; beside one friend it mostly
    // stays, beside two or more it always does. Decided once a fight, as before.
    if (flee > 0.f && !(m.flags & Fled) && health < flee && m.sinceEngage >= 5000 && m.phase != Special &&
        m.phase != ArtPhase && m.phase != Flee) {
        m.flags |= Fled;
        const int friends = flock::company(w, c, 16.f, false);
        if (friends == 0 || (friends == 1 && unit(m) < .35f)) {
            dropPose(e);
            enter(m, Flee, between(m, 2600, 4200));
        }
    }
    if (m.phase == Flee) {
        e.binaryToggles.faceAim = false;
        e.binaryToggles.fastMovement = true;
        float x = -s.ux, y = -s.uy;
        // Steer around windows and break off the retreat if both sides are blocked.
        auto clear=[&](float dx,float dy) {
            auto at=c.sightPosition();
            return w.interactionLine(at,at+Pos(Fixed(1.9f*dx),Fixed(1.9f*dy),Fixed(0)),2.5f);
        };
        if ((e.flags & (1 << CreatureFlagMovementBlocked)) || !clear(x,y)) {
            const float side=m.orbit<0?-1.f:1.f;
            const float tx=-y*side,ty=x*side;
            if(clear(tx,ty)){x=tx;y=ty;}
            else if(clear(-tx,-ty)){x=-tx;y=-ty;}
            else {calm(c);return Hold;}
        }
        steer(e, x, y, 80.f);
        if (m.phaseMs >= m.phaseLen) {
            if (boss) enter(m, Stalk, 600);
            else calm(c);
        }
        return Hold;
    }
    if (m.phase == Special)
        return runSkill(w, c, t, m, p, s, elapsed, out);
    if (m.phase == ArtPhase) // 2.2.19: a curated ability running (FoeArts.inl)
        return arts::run(w, c, t, m, p, s, elapsed, out);

    // Out of sight, too far or on another level: Alpha pursues (with its path search).
    const float engage = ranged ? 45.f : m.family == Flier ? 30.f : s.standoff + 12.f;
    if (!inSight || s.d > engage || (!ranged && m.family != Flier && std::fabs(s.dz) > 4.f)) {
        if (m.phase != Approach) {
            dropPose(e);
            enter(m, Approach, 0);
        }
        // 2.2.16: the dead and the heavy never hurry, even when they follow you a long way.
        if (st.move == MoveShamble || st.move == MoveHeavy)
            e.binaryToggles.fastMovement = false;
        return Pass;
    }
    if (m.phase == Withdraw) {
        // Backing off after a string or a feint: away from the target while still facing it (a wolf's
        // bite-and-retreat, an imp's hit-and-run), then it circles again.
        face(e, v);
        e.binaryToggles.fastMovement = true;
        if (m.phaseMs >= m.phaseLen || s.d > s.standoff * 1.4f + 2.f) {
            halt(e);
            enter(m, Stalk, stalkLength(c, m, p));
            return Hold;
        }
        float x = -s.ux, y = -s.uy;
        if (e.flags & (1 << CreatureFlagMovementBlocked)) {
            x = s.uy * m.orbit;
            y = -s.ux * m.orbit;
        }
        steer(e, x, y, 70.f * st.pace);
        return Hold;
    }
    if (m.phase == Regroup) {
        const float x = float(m.mark[0] - e.position[0]), y = float(m.mark[1] - e.position[1]);
        e.binaryToggles.fastMovement = true;
        e.binaryToggles.faceAim = false;
        steer(e, x, y, x * x + y * y > 25.f ? 80.f : 0.f);
        if (m.phaseMs >= m.phaseLen || x * x + y * y <= 25.f)
            enter(m, Stalk, stalkLength(c, m, p));
        return Hold;
    }

    // A parry timed to the swing it read (combat-movement's parry, the player's own rules).
    if (m.parryMs >= 0) {
        m.parryMs -= elapsed;
        halt(e);
        face(e, v);
        if (m.parryMs > 0)
            return Hold;
        m.parryMs = -1;
        if (meleeSwing(v.currentAbility) && combat_moves::startParry(w, c)) {
            enter(m, Guard, 420);
            m.step = 2;
            return Hold;
        }
    }
    // Reactions to a swing or a shot it sees coming: dodge, parry, or guard behind a shield or a shell.
    bool shot = false;
    const bool open = m.phase == Approach || m.phase == Stalk || m.phase == Close ||
                      (m.phase == Recover && m.phaseMs > m.phaseLen * 2 / 3) || (!p.own && m.phase == String && !busy(c));
    if (swingComing(c, t, m, s, shot) && open && m.evadeCd <= 0 && e.rollTime == 0 && !busy(c)) {
        const float size = e.appearance.size[0] >= 2.f ? .3f : 1.f;
        const float dodge = p.dodge * size * (boss ? .4f : 1.f) * (shot ? .6f : 1.f);
        const bool canGuard = (m.family == Duelist && shielded(c)) || m.family == Shell;
        // Sword and shield fighters sometimes read the swing and parry it instead (a miss leaves them
        // locked for a moment: a good feint by the player punishes it).
        float parry = 0.f;
        if (!shot && armed(c) && (m.family == Duelist || m.family == Brawler || m.family == Undead) &&
            !biteRig(c)) {
            const auto &weapon = e.equipment.weaponRight;
            const bool blade = weapon.id == WeaponSword || weapon.id == WeaponLongsword || weapon.id == WeaponAxe ||
                               weapon.id == WeaponMace || weapon.isTwoHanded();
            parry = m.family == Duelist ? .18f : blade ? .10f : 0.f;
            if (veteran(c) || boss)
                parry *= 2.f;
        }
        if (parry > 0.f && m.guardCd <= 0 && unit(m) < parry) {
            const int lead = t.anticipationTime(v.currentAbility); // 2.2.18: the move's own wind-up
            m.parryMs = (std::max)(0, lead - v.timeSinceAbility - 110);
            m.guardCd = between(m, 2200, 3600);
            dropPose(e);
            halt(e);
            return Hold;
        }
        if (!shot && canGuard && m.guardCd <= 0 && unit(m) < p.block) {
            dropPose(e);
            e.currentAbility = m.family == Shell ? AbilityShellBlock : AbilityBlock;
            e.timeSinceAbility = 0;
            m.guardCd = between(m, 1800, 3000);
            enter(m, Guard, between(m, 700, 1300));
            m.step = 0;
            return Hold;
        }
        if (unit(m) < dodge) {
            dropPose(e);
            evade(w, c, t, m, p, s, out, false);
            return Hold;
        }
    }

    // 2.2.19: a curated ability, now and then (FoeArts.h).
    if ((m.phase == Stalk || m.phase == Close || m.phase == Approach) && arts::ready(w, c, t, m, s)) {
        dropPose(e);
        arts::begin(w, c, t, m, s, out);
        return Hold;
    }
    // A special when it is ready.
    if (m.phase == Stalk || m.phase == Close || m.phase == Approach) {
        bool ready = skillReady(w, c, t, m, s);
        // 2.2.16: a style's second special covers the other distance (a giant leaps from afar and sweeps
        // up close; an orc leaps in); it shares the cooldown, and the first special leads again after it.
        if (!ready && !m.surfaceSpecial && e.race != RaceBiter && st.extra != NoSkill && !(m.flags & Called) && m.specialCd <= 0 &&
            mycology::kind(e.questZone[2]) < 0 && !(aoeSkill(st.extra) && !aoeFits(c)) &&
            !(m.art && arts::overlaps(st.extra))) {
            const unsigned char first = m.special;
            m.special = st.extra;
            ready = skillReady(w, c, t, m, s);
            if (!ready)
                m.special = first;
        }
        if (ready) {
            beginSkill(w, c, t, m, s, out);
            return Hold;
        }
    }

    switch (m.phase) {
    case Approach:
    default: {
        if (s.d <= s.standoff * 1.3f + 1.f) {
            enter(m, Stalk, stalkLength(c, m, p));
            stalkMove(c, t, m, p, s, elapsed);
            return Hold;
        }
        if (ranged && inSight) {
            // Walk in to its own distance instead of firing from fifty blocks.
            face(e, v);
            e.binaryToggles.fastMovement = true;
            steer(e, s.dx, s.dy, 60.f);
            return Hold;
        }
        return Pass;
    }
    case Stalk: {
        // A marksman or caster that is pressed backs off (stalkMove's kite); an agile one, now and then,
        // dashes or blinks back out of reach instead (2.2.16: rare, dashCd).
        const unsigned char ownStep = stepOf(c, m);
        if (ranged && s.d < 6.f && m.evadeCd <= 0 && m.dashCd <= 0 && (ownStep == StepDash || ownStep == StepBlink)) {
            evade(w, c, t, m, p, s, out, true);
            return Hold;
        }
        if (m.phaseMs < m.phaseLen) {
            stalkMove(c, t, m, p, s, elapsed);
            return Hold;
        }
        // A pack animal alone and hurt falls back to the others first.
        if (packs(m.family) && health < .5f && m.regroupMs <= 0) {
            m.regroupMs = 8000;
            Pos ally;
            if (findAlly(w, c, ally)) {
                m.mark = ally;
                enter(m, Regroup, 3000);
                return Hold;
            }
        }
        if (!p.own) {
            // Paced: an attack window for Alpha's own choice of attacks.
            enter(m, String, ranged ? between(m, 1800, 3600) : 5000);
            m.hitsLeft = (unsigned char)between(m, p.comboMin, p.comboMax + (boss ? 1 : 0));
            m.lastAbility = e.currentAbility;
            m.lastAbilityTime = e.timeSinceAbility;
            return Pass;
        }
        if (!boss && !token(w, t.m_id, c.m_id, 2)) {
            m.phaseLen += 400;
            stalkMove(c, t, m, p, s, elapsed);
            return Hold;
        }
        enter(m, Close, 1800);
        m.step = unit(m) < p.feint ? 1 : 0; // 1: a feint, it pulls back short of reach
        m.flags2 &= (unsigned char)~(Lunged | DashedIn);
        return Hold;
    }
    case Close: {
        token(w, t.m_id, c.m_id, 3);
        face(e, v);
        e.binaryToggles.fastMovement = st.move != MoveShamble && st.move != MoveHeavy;
        if (m.step == 1 && s.d < s.reach * 1.5f) {
            // The feint: in, and straight back out on its feet (2.2.16: a walk back, not a dash).
            enter(m, Withdraw, between(m, 350, 550));
            return Hold;
        }
        // 2.2.16: the dead shuffle in, then lunge the last steps with a groan.
        if (st.move == MoveShamble && !(m.flags2 & Lunged) && s.d < s.reach * 2.6f && s.d > s.reach * 1.2f &&
            onGround(c)) {
            m.flags2 |= Lunged;
            shove(e, s.ux, s.uy, 13.f, 2.f);
            cue(out, e.position, e.race == RaceSkeleton ? SoundUndeadMaleGroan : SoundZombieGroan, .9f, .8f);
        }
        if (s.d <= s.reach * 1.05f) {
            halt(e);
            int length = jitter(m, p.windup, .8f, 1.25f);
            if(bossTier(c) || e.classType!=ClassNone) {
                length=length*3/4;
                if(unit(m)<.12f)length+=between(m,120,240);
            } else if(unit(m)<.25f)length+=between(m,300,550);
            enter(m, Windup, length);
            m.hurtWindup = 0.f;
            if (m.family == Undead && !armed(c)) {
                e.currentAbility = AbilityMonsterCharge;
                e.timeSinceAbility = 0;
            } else if (biteRig(c) || m.family == Slime || m.family == Insect) {
                shove(e, -s.ux, -s.uy, 2.5f, 0.f);
            }
            return Hold;
        }
        if (m.phaseMs >= m.phaseLen) {
            enter(m, Stalk, stalkLength(c, m, p) / 2);
            return Hold;
        }
        // Agile fighters (a dashing style only) now and then dash the last stretch in: once per approach,
        // a fair chance, and never again for several seconds (2.2.16; it was 15 % a tick for every brawler
        // and beast, dogs and horses included).
        if (s.d > s.reach * 2.2f && s.d < s.reach * 5.f && !(m.flags2 & DashedIn) && stepOf(c, m) == StepDash) {
            m.flags2 |= DashedIn;
            if (m.dashCd <= 0 && unit(m) < .3f) {
                dash(w, c, s.ux, s.uy, 15.f, out);
                m.dashCd = between(m, 6000, 10000);
            }
        }
        steer(e, s.dx, s.dy, (st.move == MoveShamble || st.move == MoveHeavy ? 30.f : 80.f) * st.pace);
        return Hold;
    }
    case Windup: {
        token(w, t.m_id, c.m_id, 3);
        halt(e);
        face(e, v);
        e.binaryToggles.fastMovement = false;
        if (s.d > s.reach * 2.f) {
            dropPose(e);
            enter(m, Close, 1200);
            m.step = 0;
            return Hold;
        }
        if (m.phaseMs < m.phaseLen)
            return Hold;
        enter(m, String, 6000);
        m.hitsLeft = (unsigned char)between(m, p.comboMin, p.comboMax + (boss || veteran(c) ? 1 : 0));
        m.hitIndex = 0;
        m.gapMs = 0;
        m.step = armed(c) && !biteRig(c) && unit(m) < .5f ? 3 : 0; // 3: the travelers' weapon chains
        return Hold;
    }
    case String: {
        if (!p.own) {
            // Paced window: count Alpha's attacks as they start; stand open when the window closes.
            const bool started = e.currentAbility != AbilityNone && !holding(c) &&
                                 (e.currentAbility != m.lastAbility || e.timeSinceAbility < m.lastAbilityTime);
            m.lastAbility = e.currentAbility;
            m.lastAbilityTime = e.timeSinceAbility;
            if (started && m.hitsLeft > 0)
                --m.hitsLeft;
            const bool over = m.hitsLeft == 0 || m.phaseMs >= m.phaseLen;
            if (over && !busy(c) && !(holding(c) && m.phaseMs < m.phaseLen + 1500)) {
                if (holding(c))
                    dropPose(e);
                halt(e);
                enter(m, Recover, recoverLength(c, m, p));
                return Hold;
            }
            return Pass;
        }
        token(w, t.m_id, c.m_id, 3);
        face(e, v);
        e.binaryToggles.fastMovement = false;
        if (busy(c)) {
            steer(e, s.dx, s.dy, s.d > s.reach * .8f ? 15.f : 0.f);
            return Hold;
        }
        if (m.gapMs > 0) {
            m.gapMs -= elapsed;
            steer(e, s.dx, s.dy, s.d > s.reach * .9f ? 25.f : 0.f);
            return Hold;
        }
        if (m.hitsLeft == 0 || m.phaseMs > m.phaseLen || s.d > s.reach * 2.5f) {
            halt(e);
            enter(m, Recover, recoverLength(c, m, p));
            // 2.2.16: bite-and-retreat (wolves, spiders, imps, critters, dogs): a short open moment, then
            // it backs off to circle again instead of standing in your face.
            if (st.hitRun == 2 || (st.hitRun == 1 && unit(m) < .45f)) {
                m.flags2 |= WithdrawNext;
                m.phaseLen = m.phaseLen * 3 / 5;
            }
            return Hold;
        }
        const bool last = m.hitsLeft == 1;
        if (s.d > s.reach * .9f || last)
            shove(e, s.ux, s.uy, p.lunge * (last ? 1.3f : 1.f), last && biteRig(c) ? 2.f : 0.f);
        startHit(c, m, p, last);
        --m.hitsLeft;
        const int g = p.gap[(std::min)(int(m.hitIndex), 3)];
        ++m.hitIndex;
        m.gapMs = jitter(m, g, .7f, 1.3f);
        if (m.hitsLeft == 1 && unit(m) < .35f)
            m.gapMs += between(m, 250, 500); // the delayed last blow
        if (m.flags & Enraged)
            m.gapMs = m.gapMs * 2 / 3;
        return Hold;
    }
    case Recover: {
        // Standing open: no tracking, no reactions until late in the window.
        halt(e);
        e.binaryToggles.fastMovement = false;
        e.binaryToggles.faceAim = false;
        if (m.family == Flier) {
            const float wantZ = float(v.position[2]) + 5.f;
            e.velocity[2] = (std::max)(-3.f, (std::min)(4.f, (wantZ - float(e.position[2])) * 1.2f));
            steer(e, -s.dx, -s.dy, s.d < 5.f ? 30.f : 0.f);
        } else if (ranged) {
            stalkMove(c, t, m, p, s, elapsed);
        }
        if (m.phaseMs < m.phaseLen)
            return Hold;
        if (m.flags2 & WithdrawNext) {
            m.flags2 &= (unsigned char)~WithdrawNext;
            if (stepOf(c, m) == StepHop && onGround(c))
                shove(e, -s.ux, -s.uy, 7.f, 4.5f); // a spring back to start the retreat
            enter(m, Withdraw, between(m, 600, 1000));
            return Hold;
        }
        enter(m, Stalk, stalkLength(c, m, p));
        return Hold;
    }
    case Evade: {
        halt(e);
        face(e, v);
        if (m.phaseMs < m.phaseLen)
            return Hold;
        // A counter straight out of the dodge. A dash, roll or blink is a positioning step: it is almost
        // always followed up (the player: "backstep attacks or dodge but still be able to follow up"); a hop or a
        // sidestep sometimes.
        const bool burst = m.step == StepDash || m.step == StepRoll || m.step == StepBlink;
        if (p.own && s.d < s.reach * (burst ? 2.6f : 1.7f) && unit(m) < (burst ? .75f : .4f) &&
            (boss || token(w, t.m_id, c.m_id, 2))) {
            if (burst && s.d > s.reach * 1.1f)
                shove(e, s.ux, s.uy, p.lunge + 4.f, 0.f); // steps back in with the blow
            enter(m, Windup, burst ? 90 : 140);
            return Hold;
        }
        enter(m, Stalk, stalkLength(c, m, p) / 2);
        return Hold;
    }
    case Guard: {
        halt(e);
        face(e, v);
        if (m.step == 2) {
            // After a parry: a riposte if it caught the blow, otherwise back to circling.
            if (m.phaseMs < m.phaseLen && e.currentAbility == AbilityParry)
                return Hold;
            m.step = 0;
            if (combat_moves::justParried(w, c, 900) && s.d < s.reach * 1.6f) {
                enter(m, Windup, 60);
                return Hold;
            }
            enter(m, Stalk, stalkLength(c, m, p) / 2);
            return Hold;
        }
        if (e.blockPower <= .05f && e.currentAbility == AbilityBlock) {
            dropPose(e);
            e.stunTime = (std::max)(e.stunTime, 700);
            cue(out, e.position, SoundBlock, .6f, 1.f);
            enter(m, Recover, 800);
            return Hold;
        }
        if (m.phaseMs < m.phaseLen)
            return Hold;
        if (m.family == Duelist && s.d <= s.reach * 1.25f && unit(m) < .55f) {
            e.currentAbility = AbilityBlockStrike; // the shield bash out of the guard
            e.timeSinceAbility = 0;
            enter(m, String, 3000);
            m.hitsLeft = 1;
            m.hitIndex = 1;
            m.gapMs = 180;
            return Hold;
        }
        dropPose(e);
        if (e.currentAbility == AbilityShellBlock && unit(m) < .5f) {
            e.currentAbility = AbilityShellSpin; // a shell answers with its spin
            e.timeSinceAbility = 0;
            enter(m, Recover, 1400);
            return Hold;
        }
        if (e.currentAbility == AbilityShellBlock) {
            e.currentAbility = AbilityNone;
            e.timeSinceAbility = 100000;
        }
        enter(m, Stalk, stalkLength(c, m, p) / 2);
        return Hold;
    }
    }
}

}
