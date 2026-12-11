// 2.2.19 curated enemy abilities ("arts"). The player on 2.2.18b: "When I told you I wanted some enemies to have unique
// attacks, I didn't mean just an aoe circle or something, like for example ... The glowworm grotto has these big crab
// enemies. You could've given them a bubble attack or something where they shoot out bubbles that float in place for
// a bit and if you touch them you get damaged and they pop ... come up with a bunch of cool unique ideas like that
// for a shit ton of enemies. The baby easy basic enemies dont need any, but the bigger or more complex enemies should
// have their own custom currated abilities like that."
//
// Each art is its own mechanic with a readable telegraph and a counter (Def::telegraph, Def::counter). They are used
// rarely (a cooldown of 10-22 s, never right after a FoeTactics special); the area ones also take the shared area
// clock (Mind::aoeCd). Small basic creatures have none; dungeon bosses keep their own moves (DungeonBossFight.inl).
//
// Who gets which (pick, host, FoeTactics resolve), first match wins:
//  1. a dungeon roster body's ability key (DungeonBosses.h Body::ability, notes2219\rosters.md) -> byKey;
//     or its FoeTactics special >= BodyArtBase (special - BodyArtBase is the art);
//  2. a row of named[] (the first 15 characters of the name);
//  3. the head noun of its name (rules[], like FoeSpeed's nouns), with a least body width;
//  4. its Alpha race (raceRule), again only for big, veteran or complex bodies.
// Host only (FoeArts.inl, included by CombatBehavior.cpp); the client only draws the props (FoeTelegraphFx.h).
#pragma once
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/ItemIds.h"
#include "cube/SoundIds.h"
#include "cube/FoeTelegraph.h"
#include <algorithm>
#include <cctype>
#include <cstring>

namespace cube {
namespace foe {
namespace arts {

struct Pigment { const char *word; float r, g, b; };
inline plasma::Vector<3,float> secretion(const Creature &c, const plasma::Vector<3,float> &fallback)
{
    static constexpr Pigment colors[] = {
        {"resin", .90f,.42f,.06f}, {"sap", .90f,.42f,.06f}, {"amber", .92f,.53f,.12f},
        {"fossil", .82f,.70f,.51f}, {"bone", .80f,.74f,.60f}, {"marrow", .74f,.59f,.45f},
        {"void", .40f,.24f,.65f}, {"shadow", .34f,.23f,.48f}, {"hex", .62f,.30f,.71f},
        {"shade", .39f,.28f,.55f}, {"grave", .53f,.58f,.49f}, {"soul", .49f,.75f,.70f},
        {"brass", .77f,.58f,.24f}, {"bronze", .70f,.44f,.22f}, {"copper", .77f,.45f,.26f},
        {"iron", .48f,.52f,.56f}, {"ash", .50f,.45f,.41f}, {"char", .58f,.35f,.23f},
        {"comet", .60f,.70f,.91f}, {"meteor", .69f,.53f,.76f}, {"star", .66f,.71f,.92f},
        {"pearl", .81f,.80f,.72f}, {"chalk", .84f,.81f,.71f}, {"calcite", .82f,.77f,.63f},
        {"brine", .39f,.67f,.73f}, {"salt", .78f,.83f,.81f}, {"coral", .89f,.49f,.47f},
        {"river", .32f,.59f,.72f}, {"pool", .39f,.61f,.69f}, {"lake", .34f,.59f,.75f},
        {"ice", .51f,.77f,.89f}, {"frost", .54f,.79f,.91f}, {"snow", .75f,.83f,.86f},
        {"magma", .96f,.32f,.065f}, {"lava", .96f,.29f,.055f}, {"cinder", .87f,.36f,.13f},
        {"ember", .96f,.43f,.11f}, {"slag", .72f,.37f,.17f}, {"fire", .95f,.36f,.09f},
        {"geode", .57f,.42f,.78f}, {"quartz", .78f,.59f,.85f}, {"crystal", .59f,.54f,.89f},
        {"blood", .70f,.12f,.16f}, {"ink", .22f,.19f,.36f}, {"guano", .49f,.39f,.23f},
        {"mud", .54f,.37f,.21f}, {"bog", .37f,.50f,.22f}, {"moss", .38f,.59f,.28f},
        {"clay", .70f,.44f,.31f}, {"glimmer", .60f,.72f,.92f}, {"mire", .43f,.47f,.25f},
        {"mirror", .65f,.71f,.76f}, {"moonmilk", .88f,.85f,.76f}, {"mycelium", .73f,.61f,.67f},
        {"puff", .73f,.66f,.44f}, {"reach", .47f,.38f,.65f}, {"rot", .47f,.41f,.24f},
        {"spore", .72f,.54f,.31f}, {"toxic", .55f,.75f,.26f}, {"wax", .87f,.71f,.37f},
        {"lichen", .49f,.67f,.34f}, {"bramble", .44f,.49f,.22f}, {"sludge", .38f,.34f,.22f}
    };
    char name[17]{};
    for (int i = 0; i < 16 && c.m_entityData.name[i]; ++i)
        name[i] = char(std::tolower(static_cast<unsigned char>(c.m_entityData.name[i])));
    for (const auto &p : colors) {
        const char *word = name;
        while (*word) {
            const size_t length = std::strlen(p.word);
            if (std::strncmp(word,p.word,length) == 0 &&
                (std::strcmp(p.word,"sap") || !std::isalpha(static_cast<unsigned char>(word[length]))))
                return plasma::Vector<3,float>(p.r,p.g,p.b);
            while (*word && std::isalpha(static_cast<unsigned char>(*word))) ++word;
            while (*word && !std::isalpha(static_cast<unsigned char>(*word))) ++word;
        }
    }
    switch (c.m_entityData.race) {
    case RaceGreenSlime: return plasma::Vector<3,float>(.26f,.83f,.16f);
    case RacePinkSlime: return plasma::Vector<3,float>(.92f,.40f,.61f);
    case RaceYellowSlime: return plasma::Vector<3,float>(.91f,.73f,.19f);
    case RaceBlueSlime: return plasma::Vector<3,float>(.32f,.59f,.92f);
    default: return fallback;
    }
}

// Stable ids (append only; a dungeon body may name one as special = BodyArtBase + id).
enum Art : unsigned char {
    None = 0,
    BubbleBloom,     // 1  big crabs: bubbles that float in place and pop on touch
    PincerSnap,      // 2  crabs, lobsters: a claw lunge that pins, then throws
    ShellBrace,      // 3  turtles, shelled things: tucks in (hard to hurt), then bursts out
    WebLine,         // 4  spiders: a sticky line along the ground that roots; the web stays
    EggSacs,         // 5  brood mothers: egg sacs that hatch young unless smashed
    DungBoulder,     // 6  beetles: rolls a ball down a lane toward you
    BlindingDust,    // 7  moths: a cloud of glittering dust that blinds inside it
    ElectricPulse,   // 8  eels, jellies: a crackling discharge, far wider in water
    BoulderToss,     // 9  golems: a thrown boulder that leaves rubble you can hide behind
    StickyPuddle,    // 10 slimes: a glob that leaves a sticky, slowing puddle
    Screech,         // 11 bats: a cone of sound that rattles your aim
    SporeMines,      // 12 mushrooms: spore pods that burst when you come near
    LavaTrail,       // 13 fire salamanders: runs about leaving burning ground
    FrostPatches,    // 14 ice wraiths: freezing patches that slow, then freeze you in place
    MendTotem,       // 15 shamans: a totem that heals its allies (smash it)
    WardTotem,       // 16 shamans, cultists: a totem that shields its allies (smash it)
    SmokeBomb,       // 17 bandits: smoke, then a backstab from where you are not looking
    ArrowRain,       // 18 skeleton archers: a volley falling on and around you
    ShieldDrones,    // 19 constructs: orbiting drones that soak its damage (break them)
    QuillFan,        // 20 porcupines, spiked things: a fan of quills
    TremorTrail,     // 21 worms, burrowers: a trail under the ground that erupts under you
    LureGulp,        // 22 anglers, maws: a lure that drags you in, then the jaws
    InkCloud,        // 23 squids: a cloud of ink round it as it slips away
    TongueLash,      // 24 frogs, toads: a tongue that yanks you in
    StingerBurst,    // 25 wasps, hornets: three quick stings where you are going
    ThornRing,       // 26 brambles: a ring of thorns round itself
    RootSnare,       // 27 ents, roots: roots that burst up and hold you
    CrystalLance,    // 28 crystal things: a line of crystal spikes that stay a while
    MagmaVents,      // 29 fire golems: vents erupting round you one after another
    FrostBreath,     // 30 yetis: a freezing breath in pulses
    HexOrb,          // 31 witches: a slow homing orb (outrun it or strike it)
    DrainTether,     // 32 liches: a draining tether while it sees you
    RallyHorn,       // 33 chiefs: a horn that hurries its allies (interrupt it)
    NetThrow,        // 34 trappers: a net that pins you
    Caltrops,        // 35 bandits, goblins: caltrops scattered as it backs off
    FireBomb,        // 36 bombers: a lit bomb (run, or kick it back)
    GroundPound,     // 37 giants: shockwave rings rolling out (jump each)
    TuskHeave,       // 38 mammoths, boars: a scoop that throws you up
    PackHowl,        // 39 pack leaders: the pack hunts you, quicker
    Hamstring,       // 40 gnolls: a cut that slows you
    VenomSpit,       // 41 lizards, snakes: venom in the eyes
    BatSwarm,        // 42 vampires: a swarm of bats that reforms behind you
    DecoyFlare,      // 43 imps, tricksters: a decoy that bursts while it slips aside
    PhaseRush,       // 44 ghosts: rushes through you, chilling
    GaleGust,        // 45 harpies, hawks: a gust that blows you back
    StingerThrust,   // 46 scorpions: a long poisoned thrust
    LabyrinthCharge, // 47 minotaurs: a charge that turns off the walls at you again
    SweepingBeam,    // 48 cyclopes, eyes: a beam swept across
    StingingTendrils,// 49 jellies: stinging pulses round it
    DarkSigil,       // 50 cultists: a sigil under you that bursts if you stay
    Rockfall,        // 51 ceilings, avalanches: stones falling on and round you
    Hurl,            // 52 throwers: one heavy thrown lump
    FireLob,         // 53 fire spitters: a lob that leaves burning ground
    AcidPool,        // 54 acid things: a lob that leaves a poison pool
    Jet,             // 55 brine and water jets: a straight blast that shoves you
    Whirl,           // 56 spinners: spins, striking all round it
    FlameRing,       // 57 hellfire: a ring of fire round itself
    MendBeam,        // 58 menders: a beam healing its most hurt ally (break its sight or stagger it)
    RuneMines,       // 59 rune casters: glyphs that burst when you come near
    SprayCone,       // 60 sprayers: a cone of spray that slows
    ResinThread,     // the resin crawler extrudes a narrow amber snare
    FossilRake,      // a fossil stalker rakes the ground in front of its armored head
    JawClamp, DoubleBite, TailWhip, HornHook, ShoulderCheck, TalonRake, ForepawRake, ClubSweep,
    BeakPeck, ShellRam, FungalCough, Undertow, GravityDrag, ChainHaul, SporeVigil, PollenScatter,
    // 2.2.225 (the player): sharks, maw fish and merfolk turn the water round them into a whirlpool. It works only
    // with both of them in the water: three turns drag whoever is too close in toward the middle, striking
    // as they come, and the last one throws them about dazed (a stun).
    Whirlpool,
    ArtCount
};
constexpr int BodyArtBase = 64;

enum Kind : unsigned char {
    KLob,    // marks where it lands (on you, and round you for count > 1), a glob or a stone flies there
    KLine,   // a lane from it toward you
    KCone,   // a wedge in front (count pulses)
    KPulse,  // a circle round itself (count pulses)
    KSeq,    // a sequence of marks (along a line, round you, or rolling rings)
    KProps,  // props it puts out (bubbles, mines, eggs, totems, drones, rings)
    KRoll,   // a ball rolled down a lane
    KTrail,  // it runs about leaving a zone behind
    KSelf,   // something on itself (a shell, a horn, a howl, smoke, ink)
    KTether, // a beam to you (drain) or to an ally (mend)
    KPull,   // drags you in, then bites in front
    KTravel, // a trail under the ground that comes to you, then erupts
    KDash,   // rushes through you (a ghost) or charges, turning off the walls (a minotaur)
    KBlink,  // vanishes and reforms behind you, then strikes
    KSlimeSlam, KContact
};

struct Def {
    const char *name;
    const char *key;      // its own ability key (DungeonBosses.h Body::ability may use it, or an alias in keys[])
    unsigned char kind;
    unsigned char status; // tell::StatusKind on whoever it catches (0 none)
    unsigned char prop;   // tell::PropKind it leaves or puts out (0 none)
    unsigned char count;
    short tell;           // wind-up ms (clarity-scaled)
    short cooldown;       // ms
    float minD, maxD;     // distance to the quarry it starts from
    float radius;         // circle radius / lane length / wedge reach
    float width;          // lane half-width / wedge half-angle (radians) / scatter
    float damage;         // x attack power
    short stagger;        // ms of stun on a hit (a root is a long one)
    short statusMs;       // the status's length
    short lingerMs;       // a prop's or zone's life
    float push, lift;
    float r, g, b;        // its own tint (the client calms it)
    short sound;
    float pitch;
    bool aoe;             // an area blow: takes the shared area clock (Mind::aoeCd)
    bool poison;          // its blow is Alpha's poison (AbilityAmbush)
    const char *telegraph;
    const char *counter;
};

inline const Def &def(int art)
{
    using namespace tell;
    static const Def table[ArtCount] = {
        {"none", "", KSelf, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 1, false, false, "", ""},
        {"Bubble Bloom", "bubble_float", KProps, 0, PropBubble, 4, 900, 15000, 3.f, 16.f, 1.f, 3.6f, .75f, 300, 0, 7000, 6.f, 7.f,
         .55f, .85f, 1.f, SoundWatersplash, 1.3f, false, false,
         "it rears and puffs its throat; the bubbles drift out and hang at chest height", "walk round them, or pop them with a swing or a shot (safe)"},
        {"Pincer Snap", "shell_snap", KLine, 0, 0, 1, 750, 11000, 2.f, 7.f, 6.f, .9f, 1.2f, 1100, 0, 0, 13.f, 6.f,
         1.f, .45f, .3f, SoundShieldSlam, 1.2f, false, false,
         "one claw opens wide and glints; a short lane in front", "sidestep or roll at the snap"},
        {"Shell Brace", "stone_skin", KSelf, 0, 0, 1, 500, 16000, 0.f, 8.f, 3.4f, 0.f, .8f, 500, 0, 2600, 11.f, 6.f,
         .7f, .75f, .8f, SoundShieldSwing, .7f, true, false,
         "it tucks in (blows glance off), then a ring marks the burst", "back off before the burst, then punish"},
        {"Web Line", "web_wall", KLine, StatusSlow, ZoneWeb, 1, 800, 13000, 4.f, 15.f, 14.f, .9f, .3f, 1500, 2500, 6500, 0.f, 0.f,
         .95f, .95f, .9f, SoundSwingSlow2, .7f, false, false,
         "its abdomen lifts and a pale lane runs out toward you", "step off the lane; jump the web strips it leaves"},
        {"Egg Sacs", "egg_hatch", KProps, 0, PropEgg, 2, 900, 22000, 0.f, 16.f, 1.f, 2.5f, 0.f, 0, 0, 5000, 0.f, 0.f,
         .92f, .9f, .75f, SoundSlimeGroan, 1.2f, false, false,
         "it squats and lays pale sacs that swell", "smash the sacs (two blows) before they hatch"},
        {"Dung Boulder", "gear_saws", KRoll, 0, PropBoulder, 1, 900, 14000, 4.f, 16.f, 16.f, 1.3f, 1.4f, 900, 0, 0, 14.f, 7.f,
         .5f, .4f, .26f, SoundSmashJump, .7f, false, false,
         "it turns its back and scrapes; a lane marks the roll", "step out of the lane"},
        {"Blinding Dust", "chalk_dust_veil", KLob, StatusBlind, ZoneDust, 1, 850, 14000, 3.f, 14.f, 3.2f, 0.f, .2f, 0, 1800, 5000, 0.f, 0.f,
         .95f, .9f, .6f, SoundSwingSlow2, 1.6f, false, false,
         "its wings beat hard and glitter; a soft circle where the dust falls", "walk out of the cloud (it blinds only inside)"},
        {"Electric Pulse", "resonance_pulse", KPulse, StatusDaze, 0, 1, 1000, 13000, 0.f, 8.f, 5.f, 0.f, 1.1f, 450, 600, 0, 8.f, 3.f,
         .45f, .75f, 1.f, SoundChannelHit, 1.f, true, false,
         "blue crackles run along its body; a ring round it (much wider in water)", "get out of the ring, and out of the water"},
        {"Boulder Toss", "boulder_hurl", KLob, 0, PropRubble, 1, 1100, 13000, 5.f, 24.f, 2.6f, 0.f, 1.7f, 700, 0, 14000, 12.f, 8.f,
         .55f, .5f, .44f, SoundSmashJump, .6f, true, false,
         "it tears up a boulder and holds it high; a circle where it will land", "move off the circle; hide behind the rubble from the next throw"},
        {"Sticky Puddle", "resin_glue", KLob, StatusSlow, ZoneSticky, 1, 800, 12000, 3.f, 14.f, 2.6f, 0.f, .35f, 0, 900, 7000, 0.f, 2.f,
         .55f, .9f, .35f, SoundWatersplashHit, .8f, false, false,
         "it swells and wobbles; a circle where the glob lands", "step off the puddle (it only slows)"},
        {"Screech", "sonic_shriek", KCone, StatusDaze, 0, 1, 850, 13000, 0.f, 10.f, 11.f, .6f, .35f, 250, 2200, 0, 6.f, 2.f,
         .8f, .7f, 1.f, SoundSwingSlow2, 2.f, false, false,
         "it draws back and its jaws gape; a wedge in front", "get behind it or out of the wedge"},
        {"Spore Mines", "grave_candles", KProps, StatusDaze, PropMine, 3, 800, 16000, 3.f, 14.f, 2.4f, 3.f, .9f, 400, 1500, 16000, 6.f, 6.f,
         .75f, .85f, .45f, SoundWatersplash, .6f, false, true,
         "it shudders and spits pods that dig in with a dim light", "watch for the pods; a blinking one bursts - walk round, or set it off from range"},
        {"Lava Trail", "ember_trail", KTrail, 0, ZoneBurn, 1, 600, 15000, 0.f, 14.f, 1.3f, 0.f, .28f, 0, 0, 5000, 0.f, 0.f,
         1.f, .45f, .15f, SoundFireHit, .8f, false, false,
         "its back glows and it scurries off fast", "do not follow its path; the burning ground fades"},
        {"Frost Patches", "ice_floor", KLob, StatusSlow, ZoneFrost, 2, 900, 14000, 3.f, 15.f, 2.4f, 4.f, .3f, 0, 900, 7000, 0.f, 0.f,
         .6f, .85f, 1.f, SoundMagic02, 1.3f, false, false,
         "a cold mist gathers in its hands; circles on and beside you", "leave a patch quickly: stay and you freeze in place"},
        {"Mend Totem", "troll_totem", KProps, 0, PropTotem, 1, 900, 22000, 0.f, 20.f, 10.f, 0.f, 0.f, 0, 0, 12000, 0.f, 0.f,
         .4f, 1.f, .5f, SoundUpgrade2, .8f, false, false,
         "it plants a carved post that glows green", "smash the totem (three blows) or fight away from it"},
        {"Ward Totem", "totem_ward", KProps, 0, PropTotem, 1, 900, 22000, 0.f, 20.f, 10.f, 0.f, 0.f, 0, 0, 12000, 0.f, 0.f,
         .5f, .7f, 1.f, SoundManashield, .8f, false, false,
         "it plants a carved post that glows blue", "smash the totem (three blows) or lure them off it"},
        {"Smoke Bomb", "mist_veil", KSelf, StatusBlind, ZoneSmoke, 1, 450, 15000, 0.f, 8.f, 3.5f, 0.f, 1.5f, 400, 900, 5000, 6.f, 2.f,
         .6f, .6f, .62f, SoundSwingSlow2, .6f, false, false,
         "it reaches for its belt; a puff, and it is gone into the smoke", "step out of the smoke and turn: it comes from behind"},
        {"Arrow Rain", "thorn_volley", KSeq, 0, 0, 6, 900, 13000, 6.f, 30.f, 1.6f, 4.f, .7f, 300, 0, 0, 4.f, 2.f,
         .95f, .9f, .7f, SoundSalvo2, 1.f, false, false,
         "it aims high; small circles fall on and round you one after another", "keep moving out of the circles"},
        {"Shield Drones", "repair_beam", KProps, 0, PropDrone, 3, 800, 24000, 0.f, 20.f, 2.4f, 0.f, 0.f, 0, 0, 15000, 0.f, 0.f,
         .5f, .8f, 1.f, SoundManashield, 1.2f, false, false,
         "panels open and small drones lift off and circle it", "break the drones (two blows or shots each), or stagger it"},
        {"Quill Fan", "coral_spines", KSeq, 0, 0, 5, 750, 12000, 2.f, 11.f, 9.f, .32f, .55f, 200, 0, 0, 6.f, 2.f,
         .9f, .82f, .6f, SoundSpikeTrap, 1.3f, false, false,
         "it bristles and turns its back; five thin lanes fan out", "stand between the lanes or roll through"},
        {"Tremor Trail", "tunnel_ambush", KTravel, 0, 0, 1, 700, 14000, 5.f, 20.f, 2.4f, 0.f, 1.3f, 600, 0, 0, 4.f, 12.f,
         .55f, .45f, .32f, SoundSlamGround, .7f, true, false,
         "it crouches; a ridge of dust runs at you, then it leaps onto the spot", "sidestep as the ridge reaches you"},
        {"Lure Gulp", "lure_light", KPull, StatusDaze, PropLure, 1, 2200, 16000, 3.f, 12.f, 10.f, .8f, 1.6f, 700, 900, 0, 8.f, 4.f,
         .7f, 1.f, .7f, SoundMagic02, .5f, false, false,
         "a glowing lure dangles and pulls at you; the jaws gape", "walk or dash away against the pull; get out of the wedge"},
        {"Ink Cloud", "ink_cloud", KSelf, StatusBlind, ZoneInk, 1, 400, 16000, 0.f, 8.f, 4.5f, 0.f, 0.f, 0, 1200, 5000, 0.f, 0.f,
         .12f, .1f, .2f, SoundWatersplash, .5f, false, false,
         "it bunches up; a black cloud spills round it", "back out of the ink and wait for it to show"},
        {"Tongue Lash", "glow_tongue", KLine, 0, 0, 1, 700, 11000, 3.f, 11.f, 11.f, .8f, .5f, 500, 0, 0, 18.f, 3.f,
         1.f, .55f, .6f, SoundSwingSlow, 1.6f, false, false,
         "its throat swells; a thin lane at you", "sidestep the lane (caught: you are yanked in)"},
        {"Stinger Burst", "seed_volley", KSeq, 0, 0, 3, 700, 11000, 4.f, 16.f, 1.3f, 2.f, .5f, 200, 0, 0, 3.f, 1.f,
         1.f, .85f, .3f, SoundSwingSlow2, 2.f, false, true,
         "it hangs still and curls its tail; three small circles where you are heading", "change direction as it fires"},
        {"Thorn Ring", "bramble_wall", KProps, StatusSlow, PropThorn, 6, 900, 16000, 0.f, 7.f, 1.2f, 4.f, .3f, 0, 700, 6000, 0.f, 0.f,
         .45f, .62f, .25f, SoundSpikeTrap, .8f, false, false,
         "it shivers and thorns push up in a ring round it", "fight it from range, or step carefully between the thorns"},
        {"Root Snare", "root_snare_field", KLob, 0, 0, 1, 1100, 13000, 3.f, 14.f, 2.2f, 0.f, .5f, 1600, 0, 0, 0.f, 0.f,
         .6f, .45f, .25f, SoundSmashHit2, .7f, false, false,
         "it digs its roots in; a circle creeps up under you", "move off the circle before it closes"},
        {"Crystal Lance", "crystal_shards", KSeq, 0, PropCrystal, 5, 850, 13000, 3.f, 14.f, 1.2f, 0.f, .9f, 400, 0, 5000, 4.f, 11.f,
         .75f, .6f, 1.f, SoundSpikeTrap, 1.1f, false, false,
         "it rears and the ground cracks toward you; spikes burst one after another", "step out of the line; the spikes stay a while (they hurt)"},
        {"Magma Vents", "magma_geyser", KSeq, 0, ZoneBurn, 3, 1000, 14000, 3.f, 16.f, 2.f, 5.f, 1.2f, 400, 0, 3000, 4.f, 12.f,
         1.f, .4f, .12f, SoundFireball, .7f, true, false,
         "it pounds the ground; vents glow round you, one after another", "keep moving: each vent erupts in turn"},
        {"Frost Breath", "frost_ward", KCone, StatusSlow, 0, 3, 900, 14000, 0.f, 9.f, 9.f, .42f, .4f, 0, 1500, 0, 4.f, 1.f,
         .65f, .85f, 1.f, SoundSwirl, .7f, false, false,
         "it rears and draws a long breath; a wedge in front, in pulses", "get behind it or out of the wedge"},
        {"Hex Orb", "hex_bolt", KProps, StatusSlow, PropOrb, 1, 800, 13000, 4.f, 20.f, .6f, 0.f, 1.1f, 300, 2000, 7000, 4.f, 2.f,
         .75f, .35f, 1.f, SoundMagic02, .8f, false, false,
         "it cups a violet light, then lets it drift after you", "outrun it, or strike it out of the air"},
        {"Drain Tether", "blood_bolt", KTether, 0, 0, 1, 700, 16000, 3.f, 14.f, 14.f, 0.f, .16f, 0, 0, 4000, 0.f, 0.f,
         .85f, .12f, .2f, SoundChannel2, .7f, false, false,
         "it points; a red thread joins you", "break its sight (a wall, a tree) or get far away"},
        {"Rally Horn", "war_drum", KSelf, 0, 0, 1, 1000, 22000, 0.f, 30.f, 20.f, 0.f, 0.f, 0, 0, 7000, 0.f, 0.f,
         1.f, .8f, .35f, SoundCharge2, .5f, false, false,
         "it lifts a horn (or drum) and stands still", "interrupt it with a heavy blow, or take it down first"},
        {"Net Throw", "silk_net", KLob, 0, PropWeb, 1, 750, 13000, 3.f, 13.f, 2.f, 0.f, .2f, 1400, 0, 1400, 0.f, 0.f,
         .85f, .8f, .65f, SoundSwingSlow2, .9f, false, false,
         "it swings a net round its head; a circle on you", "move off the circle"},
        {"Caltrops", "rivet_burst", KProps, StatusSlow, ZoneCaltrop, 4, 400, 14000, 0.f, 6.f, 1.1f, 2.6f, .15f, 0, 800, 8000, 0.f, 0.f,
         .4f, .4f, .42f, SoundDropCoin, .8f, false, false,
         "it backs off flicking its hand; little spikes scatter", "go round the caltrops"},
        {"Fire Bomb", "goblin_bomb", KProps, 0, PropBomb, 1, 650, 14000, 4.f, 14.f, 3.f, 0.f, 1.4f, 600, 0, 1700, 12.f, 8.f,
         1.f, .5f, .2f, SoundSwingSlow, 1.2f, true, false,
         "it lights a fuse and lobs it; it lands sputtering", "run from the sputter, or strike it to kick it back at the thrower"},
        {"Ground Pound", "menhir_slam", KSeq, 0, 0, 3, 1100, 18000, 0.f, 10.f, 3.2f, 0.f, 1.4f, 700, 0, 0, 12.f, 9.f,
         .9f, .6f, .35f, SoundSlamGround, .5f, true, false,
         "it raises both fists; rings roll out from it one after another", "jump each ring as it reaches you"},
        {"Tusk Heave", "troll_club_sweep", KCone, 0, 0, 1, 850, 12000, 0.f, 6.f, 4.f, .75f, 1.4f, 800, 0, 0, 8.f, 14.f,
         1.f, .55f, .3f, SoundSwingSlow, .55f, false, false,
         "it lowers its head (or club) and scrapes; a short wedge in front", "step back or round it"},
        {"Pack Howl", "moon_howl_pack", KSelf, 0, 0, 1, 900, 24000, 0.f, 24.f, 24.f, 0.f, 0.f, 0, 0, 8000, 0.f, 0.f,
         1.f, .85f, .4f, SoundCharge2, 1.f, false, false,
         "it stops and howls; the pack turns on you", "put your back to a wall; take the leader down first"},
        {"Hamstring", "fossil_pounce", KLine, StatusSlow, 0, 1, 650, 11000, 2.f, 7.f, 6.f, .8f, .9f, 300, 3000, 0, 6.f, 2.f,
         1.f, .5f, .3f, SoundBlade1, .8f, false, false,
         "it crouches low, blade (or claws) glinting; a short lane", "dodge or parry the lunge"},
        {"Venom Spit", "flame_spit", KLine, StatusBlind, 0, 1, 750, 12000, 3.f, 14.f, 14.f, .6f, .4f, 0, 2500, 0, 2.f, 1.f,
         .7f, 1.f, .25f, SoundSwingSlow2, 1.4f, false, true,
         "its head draws back and its throat bulges; a thin lane", "sidestep the lane"},
        {"Bat Swarm", "bat_swarm_dash", KBlink, 0, 0, 1, 700, 14000, 3.f, 14.f, 2.f, 0.f, 1.3f, 500, 0, 0, 8.f, 3.f,
         .6f, .1f, .2f, SoundSwingSlow2, 1.7f, false, false,
         "it bursts into bats; a flutter behind you as it reforms", "turn and dodge as it reforms"},
        {"Decoy Flare", "mirage_double", KProps, 0, PropFlame, 1, 400, 13000, 0.f, 10.f, 2.6f, 0.f, 1.f, 400, 0, 1600, 10.f, 6.f,
         1.f, .5f, .2f, SoundFireHit, 1.3f, true, false,
         "it flickers; a burning copy stays where it stood", "leave the copy before it bursts"},
        {"Phase Rush", "comet_dash", KDash, StatusSlow, 0, 1, 800, 12000, 3.f, 13.f, 13.f, 1.1f, .8f, 200, 2000, 0, 6.f, 2.f,
         .7f, .85f, 1.f, SoundSwirl, 1.4f, false, false,
         "it fades and leans in; a lane through you", "sidestep the lane"},
        {"Gale Gust", "wing_gust", KCone, 0, 0, 1, 800, 12000, 0.f, 11.f, 10.f, .5f, .25f, 0, 0, 0, 22.f, 4.f,
         .85f, .9f, .95f, SoundSwirl, 1.2f, false, false,
         "its wings sweep back wide; a wedge in front", "block it, or get behind it or under cover"},
        {"Stinger Thrust", "salt_crystal_sting", KLine, 0, 0, 1, 800, 11000, 2.f, 8.f, 7.f, .7f, 1.3f, 300, 0, 0, 6.f, 2.f,
         .8f, 1.f, .3f, SoundBlade2, .7f, false, true,
         "its tail arches high and glints; a lane in front", "sidestep or roll at the thrust"},
        // 2.2.222: 1.3x (was 1.8x) and 0.75 s stun (was 1 s): up to three lanes a cast, carried by every minotaur.
        {"Labyrinth Charge", "labyrinth_charge", KDash, 0, 0, 3, 950, 15000, 6.f, 22.f, 22.f, 1.4f, 1.3f, 750, 0, 0, 16.f, 9.f,
         1.f, .4f, .2f, SoundSmashJump, .8f, false, false,
         "it paws the ground; a lane, and after a wall a new lane at you", "sidestep each lane; walls stun it after the last"},
        {"Sweeping Beam", "prism_beam", KSeq, 0, 0, 6, 900, 15000, 4.f, 18.f, 18.f, .7f, .45f, 200, 0, 0, 4.f, 1.f,
         1.f, .85f, .5f, SoundFireball, 1.4f, false, false,
         "its eye glows; a fan of lanes shows the sweep", "move against the sweep, or close under it"},
        {"Stinging Tendrils", "tentacle_field", KPulse, StatusSlow, 0, 4, 800, 14000, 0.f, 6.f, 3.2f, 0.f, .35f, 0, 800, 0, 4.f, 1.f,
         .9f, .55f, 1.f, SoundChannelHit, 1.3f, true, false,
         "its tendrils spread and glow; a ring round it pulses", "do not hug it while it pulses"},
        {"Dark Sigil", "bog_curse", KLob, 0, 0, 1, 1800, 13000, 3.f, 18.f, 2.6f, 0.f, 1.5f, 500, 0, 0, 8.f, 5.f,
         .6f, .2f, .8f, SoundMagic02, .45f, false, false,
         "it chants; a sigil slowly fills under you", "leave the sigil before it bursts"},
        {"Rockfall", "cave_in", KSeq, 0, 0, 5, 1000, 15000, 3.f, 22.f, 1.8f, 4.5f, 1.f, 500, 0, 0, 3.f, 2.f,
         .6f, .55f, .48f, SoundSmashHit2, .7f, true, false,
         "it bellows at the ceiling; dust trickles and circles appear round you", "step out of each circle"},
        {"Hurl", "bone_toss", KLob, 0, 0, 1, 850, 11000, 5.f, 20.f, 1.8f, 0.f, 1.1f, 400, 0, 0, 8.f, 5.f,
         .8f, .72f, .6f, SoundSwingSlow, .7f, false, false,
         "it winds its arm back; a small circle where it lands", "move off the circle"},
        {"Fire Lob", "lava_lob", KLob, 0, ZoneBurn, 1, 850, 12000, 4.f, 16.f, 2.4f, 0.f, .8f, 300, 0, 5000, 4.f, 3.f,
         1.f, .45f, .12f, SoundFireball, .9f, false, false,
         "embers gather in its throat; a circle where it lands", "move off it; do not stand in the flames it leaves"},
        {"Acid Pool", "acid_pool", KLob, 0, ZoneSpore, 1, 800, 12000, 4.f, 16.f, 2.6f, 0.f, .45f, 0, 0, 6000, 0.f, 1.f,
         .8f, 1.f, .15f, SoundWatersplashHit, 1.3f, false, true,
         "its jaws drip; a circle where the glob lands", "step off the pool (it poisons while you stand in it)"},
        {"Jet", "brine_jet", KLine, 0, 0, 1, 750, 11000, 3.f, 14.f, 14.f, .7f, .8f, 300, 0, 0, 18.f, 3.f,
         .5f, .8f, 1.f, SoundWatersplash, 1.4f, false, false,
         "it rears and its mouth (or vent) fills; a lane at you", "sidestep the lane (caught: you are shoved back hard)"},
        {"Whirl", "bronze_spin", KPulse, 0, 0, 2, 850, 13000, 0.f, 5.f, 3.4f, 0.f, .8f, 300, 0, 0, 10.f, 4.f,
         .95f, .8f, .5f, SoundSwingSlow, .8f, true, false,
         "it winds round and leans; a ring round it", "step out of the ring, punish after the second spin"},
        {"Flame Ring", "hellfire_ring", KProps, 0, ZoneBurn, 6, 900, 16000, 0.f, 7.f, 1.3f, 4.2f, .3f, 0, 0, 5000, 0.f, 0.f,
         1.f, .4f, .12f, SoundFireTrap, .8f, false, false,
         "it flares; fire catches in a ring round it", "fight it from range, or step between the flames"},
        {"Mend Beam", "river_blessing", KTether, 0, 0, 1, 600, 15000, 0.f, 40.f, 14.f, 0.f, 0.f, 0, 0, 4500, 0.f, 0.f,
         .4f, 1.f, .6f, SoundUpgrade2, 1.2f, false, false,
         "it lifts its hands; a green thread joins it to a hurt ally", "stagger it, break its sight, or kill it first"},
        {"Rune Mines", "rune_glyphs", KProps, 0, PropMine, 3, 800, 16000, 3.f, 14.f, 2.6f, 3.f, 1.f, 400, 0, 16000, 8.f, 6.f,
         .7f, .5f, 1.f, SoundMagic02, 1.4f, true, false,
         "it draws glyphs in the air; they sink into the ground", "a blinking glyph bursts - walk round them"},
        {"Spray Cone", "shell_pool_spray", KCone, StatusSlow, 0, 2, 800, 12000, 0.f, 8.f, 8.f, .45f, .4f, 0, 1200, 0, 8.f, 1.f,
         .55f, .8f, 1.f, SoundWatersplash, .9f, false, false,
         "it braces and its spout fills; a wedge in front", "get out of the wedge"},
        {"Resin Thread", "amber_thread", KLine, StatusSlow, ZoneSticky, 1, 850, 12500, 2.f, 12.f, 10.f, .65f, .45f, 0, 1200, 4300, 0.f, 0.f,
         .87f, .45f, .09f, SoundSlimeGroan, .9f, false, false,
         "it tips its amber sacs forward and extrudes a strand along the ground", "sidestep the strand or jump it"},
        {"Fossil Rake", "fossil_rake", KCone, 0, 0, 1, 700, 9500, 0.f, 5.f, 4.6f, .82f, 1.25f, 320, 0, 0, 6.f, 2.f,
         .81f, .68f, .49f, SoundSmashHit2, .8f, false, false,
         "its weight drops onto the rear legs before its ribbed head sweeps the ground", "circle behind the planted legs"},
        {"Jaw Clamp", "jaw_clamp", KContact, 0, 0, 1, 680, 8200, 0.f, 5.f, 1.5f, 0.91f, 1.1f, 170, 0, 0, 1.f, 0.f,
         .65f,.53f,.40f,SoundPunch1,.91f,false,false,"the snout draws back between planted forefeet","step across its jaw"},
        {"Double Bite", "double_bite", KContact, 0, 0, 2, 550, 9000, 0.f, 5.f, 1.5f, 0.82f, 0.66f, 80, 0, 0, 2.f, 0.f,
         .65f,.53f,.40f,SoundPunch1,.91f,false,false,"one mandible opens ahead of the other","sidestep both snaps"},
        {"Tail Whip", "tail_sweep", KContact, 0, 0, 1, 740, 11000, 0.f, 5.f, 1.5f, 1.55f, 1.15f, 400, 0, 0, 10.f, 3.f,
         .65f,.53f,.40f,SoundSwingSlow,.91f,false,false,"the haunches wind across the forefeet","stay outside the tail arc"},
        {"Horn Hook", "horn_hook", KContact, 0, 0, 1, 780, 12000, 0.f, 5.f, 1.5f, 0.74f, 1.4f, 380, 0, 0, 8.f, 8.f,
         .65f,.53f,.40f,SoundSmashHit2,.91f,false,false,"the horns lower and scoop upward","circle past the horns"},
        {"Shoulder Check", "shoulder_check", KContact, 0, 0, 1, 580, 9600, 0.f, 5.f, 1.5f, 0.82f, 1.0f, 240, 0, 0, 11.f, 1.f,
         .65f,.53f,.40f,SoundSmashHit2,.91f,false,false,"one shoulder turns toward the quarry","step aside from the shoulder"},
        {"Talon Rake", "talon_rake", KContact, 0, 0, 1, 520, 10600, 0.f, 5.f, 1.5f, 0.98f, 1.0f, 220, 0, 0, 4.f, 3.f,
         .65f,.53f,.40f,SoundSwingSlow2,.91f,false,false,"wings rise and both feet reach ahead","move across the glide"},
        {"Forepaw Rake", "forepaw_rake", KContact, 0, 0, 1, 650, 9400, 0.f, 5.f, 1.5f, 1.05f, 1.1f, 300, 0, 0, 5.f, 1.f,
         .65f,.53f,.40f,SoundSwingSlow,.91f,false,false,"one paw lifts and its weight settles on the other","step behind the planted paw"},
        {"Club Sweep", "club_rake", KContact, 0, 0, 1, 950, 12500, 0.f, 5.f, 1.5f, 1.32f, 1.5f, 450, 0, 0, 9.f, 3.f,
         .65f,.53f,.40f,SoundSmashHit2,.91f,false,false,"the club follows the shoulder into a backswing","retreat past the reach of the club"},
        {"Beak Peck", "beak_peck", KContact, 0, 0, 2, 470, 9300, 0.f, 5.f, 1.5f, 0.65f, 0.65f, 90, 0, 0, 2.f, 1.f,
         .65f,.53f,.40f,SoundPunch1,.91f,false,false,"the neck folds back twice","move to either side"},
        {"Shell Ram", "shell_ram", KContact, 0, 0, 1, 880, 12500, 0.f, 5.f, 1.5f, 0.79f, 1.3f, 400, 0, 0, 11.f, 2.f,
         .65f,.53f,.40f,SoundShieldSlam,.91f,false,false,"the head tucks and the forefeet push the shell forward","get alongside the shell"},
        {"Fungal Cough","spore_cough",KCone,StatusBlind,0,2,740,12500,0.f,7.f,6.f,.62f,.28f,0,950,0,0.f,0.f,
         .66f,.57f,.29f,SoundSlimeGroan,.8f,false,false,"the cap bellows forward","step sideways out of the spores"},
        {"Undertow","tide_surge",KCone,StatusSlow,0,2,810,13500,1.f,10.f,9.f,.64f,.6f,0,700,0,10.f,1.f,
         .32f,.61f,.65f,SoundWatersplash,.74f,false,false,"the fins draw water across the body","step above or beside the current"},
        {"Gravity Drag","gravity_drag",KTether,0,0,1,1050,15500,2.f,15.f,13.f,0.f,.3f,0,0,1900,3.f,0.f,
         .39f,.27f,.58f,SoundChannel2,.65f,false,false,"the caster pulls its hands together","break its sight around stone"},
        {"Chain Haul","anchor_throw",KLine,StatusSlow,0,1,800,13000,3.f,12.f,11.f,.65f,.85f,100,500,0,12.f,1.f,
         .50f,.46f,.39f,SoundShieldSwing,.74f,false,false,"the anchor goes over one shoulder","step off the chain lane"},
        {"Spore Vigil","spore_vigil",KProps,0,PropTotem,1,1080,17000,0.f,14.f,7.f,0.f,0.f,0,0,5000,0.f,0.f,
         .58f,.51f,.34f,SoundSlimeGroan,.83f,false,false,"the priest sets a living cap at its feet","break the cap to remove its ward"},
        {"Pollen Scatter","pollen_scatter",KCone,StatusSlow,0,2,650,12500,1.f,9.f,7.f,.85f,.35f,0,800,0,0.f,0.f,
         .77f,.64f,.23f,SoundSwingSlow2,1.1f,false,false,"its petals spread before the pollen is shaken free","step behind the crown"},
        {"Whirlpool","whirlpool",KPulse,StatusSlow,0,3,950,16000,0.f,9.f,5.5f,0.f,.42f,0,900,0,7.f,0.f,
         .30f,.62f,.78f,SoundWatersplash,.62f,true,false,"the water starts to turn round it","swim out of the swirl before it closes, or leave the water"},
    };
    return table[art > 0 && art < ArtCount ? art : 0];
}

// The roster's ability keys (DungeonBosses.h Body::ability, notes2219\rosters.md) and the art each one plays.
struct Key {
    const char *key;
    unsigned char art;
};
inline unsigned char byKey(const char *key)
{
    static const Key table[] = {
        {"acid_pool", AcidPool}, {"amber_entomb", RootSnare}, {"anchor_throw", ChainHaul}, {"avalanche_roar", Rockfall},
        {"bat_cloud", BlindingDust}, {"bat_swarm_dash", BatSwarm}, {"blink_pounce", BatSwarm}, {"blood_bolt", DrainTether},
        {"bog_curse", DarkSigil}, {"bone_cage", RootSnare}, {"bone_throw", Hurl}, {"bone_toss", Hurl},
        {"boulder_hurl", BoulderToss}, {"bramble_wall", ThornRing}, {"brine_jet", Jet}, {"bronze_spin", Whirl},
        {"brood_burst", EggSacs}, {"bubble_float", BubbleBloom}, {"canopy_drop", Rockfall}, {"cave_in", Rockfall},
        {"ceiling_drop", Rockfall}, {"chalk_dust_veil", BlindingDust}, {"chalk_quake", GroundPound},
        {"choir_hum", RallyHorn}, {"choir_hymn", MendBeam}, {"comet_dash", PhaseRush}, {"coral_growth", CrystalLance},
        {"coral_spines", QuillFan}, {"crystal_shards", CrystalLance}, {"crystal_skid", PhaseRush},
        {"death_march", TremorTrail}, {"drip_curtain", Rockfall}, {"drip_shield", ShellBrace}, {"egg_hatch", EggSacs},
        {"ember_trail", LavaTrail}, {"falling_shelves", Rockfall}, {"falling_star", Rockfall},
        {"firefly_cloud", BlindingDust}, {"flame_spit", FireLob}, {"fossil_pounce", JawClamp}, {"frost_ward", FrostBreath},
        {"gear_saws", DungBoulder}, {"glass_shatter", QuillFan}, {"gloam_maul", ForepawRake}, {"glow_burrow", TremorTrail},
        {"glow_spit", StickyPuddle}, {"glow_thread_line", WebLine}, {"glow_tongue", TongueLash}, {"goblin_bomb", FireBomb},
        {"grave_candles", RuneMines}, {"grave_grasp", RootSnare}, {"gravity_bolt", GravityDrag}, {"hellfire_ring", FlameRing},
        {"hex_bolt", HexOrb}, {"ice_floor", FrostPatches}, {"ice_shards", QuillFan}, {"ice_wall", CrystalLance},
        {"ink_cloud", InkCloud}, {"jester_knives", QuillFan}, {"labyrinth_charge", LabyrinthCharge},
        {"lake_drag", Undertow}, {"lake_whirlpool", Whirlpool}, {"lava_lob", FireLob}, {"lure_light", LureGulp},
        {"magma_geyser", MagmaVents}, {"marble_skid", PhaseRush}, {"menhir_slam", GroundPound},
        {"meteor_shower", Rockfall}, {"mirage_double", DecoyFlare}, {"mire_swallow", LureGulp}, {"mist_veil", BlindingDust},
        {"moon_howl_pack", PackHowl}, {"moss_shell_roll", LabyrinthCharge}, {"mud_charge", LabyrinthCharge},
        {"mud_lob", StickyPuddle}, {"mud_wallow_slam", GroundPound}, {"mycelium_bind", RootSnare},
        {"ogre_boulder", BoulderToss}, {"pick_swing", ClubSweep}, {"page_storm", BlindingDust}, {"pearl_shot", Jet}, {"prism_beam", SweepingBeam},
        {"prism_split", DecoyFlare}, {"puffball_brood", EggSacs}, {"repair_beam", MendBeam}, {"resin_glue", StickyPuddle},
        {"resin_shell", ShellBrace}, {"resonance_pulse", ElectricPulse}, {"resonant_bell", Screech}, {"rib_cage", RootSnare},
        {"river_blessing", MendBeam}, {"river_drag", LureGulp}, {"rivet_burst", QuillFan}, {"root_gore_rush", LabyrinthCharge},
        {"root_snare_field", RootSnare}, {"royal_jelly", MendBeam}, {"rune_glyphs", RuneMines},
        {"salt_crystal_sting", StingerThrust}, {"salt_pillars", CrystalLance}, {"sand_spiral", LureGulp},
        {"seed_volley", PollenScatter}, {"shell_charge", LabyrinthCharge}, {"shell_pool_spray", SprayCone},
        {"shell_snap", PincerSnap}, {"silk_net", NetThrow}, {"singularity", GravityDrag}, {"siren_song", Screech},
        {"slag_pools", FireLob}, {"sleep_spores", BlindingDust}, {"snowball_hurl", Hurl}, {"sonic_shriek", Screech},
        {"soul_lanterns", HexOrb}, {"spark_chain", ElectricPulse}, {"spore_censer", SporeVigil},
        {"spore_frenzy", RallyHorn}, {"spore_ring_burst", FungalCough}, {"spore_slam", GroundPound},
        {"stalagmite_burst", CrystalLance}, {"steam_vent", MagmaVents}, {"stinger_dive", StingerBurst},
        {"stone_dive", TremorTrail}, {"stone_gaze", SweepingBeam}, {"stone_skin", ShellBrace}, {"tail_sweep", TailWhip},
        {"tentacle_field", StingingTendrils}, {"thorn_charge", LabyrinthCharge}, {"thorn_volley", QuillFan},
        {"tide_surge", Undertow}, {"titan_bone_club", GroundPound}, {"tome_summon", DarkSigil}, {"totem_ward", WardTotem},
        {"troll_club_sweep", ClubSweep}, {"troll_totem", MendTotem}, {"tunnel_ambush", TremorTrail},
        {"venom_bite", JawClamp}, {"vine_pull", TongueLash}, {"void_rift", GravityDrag}, {"war_drum", RallyHorn},
        {"web_wall", WebLine}, {"whistle_call", RallyHorn}, {"wing_gust", GaleGust}, {"wisp_lure", HexOrb},
    };
    if (!key || !key[0])
        return None;
    for (const auto &k : table)
        if (std::strcmp(k.key, key) == 0)
            return k.art;
    for (int a = 1; a < ArtCount; ++a)
        if (std::strcmp(def(a).key, key) == 0)
            return (unsigned char)a;
    // An unknown key: its words decide (a new roster key still gets the closest mechanic).
    static const Key words[] = {
        {"bubble", BubbleBloom}, {"web", WebLine}, {"silk", NetThrow}, {"net", NetThrow}, {"egg", EggSacs},
        {"brood", EggSacs}, {"roll", DungBoulder}, {"dust", BlindingDust}, {"cloud", BlindingDust}, {"spark", ElectricPulse},
        {"shock", ElectricPulse}, {"boulder", BoulderToss}, {"glue", StickyPuddle}, {"mud", StickyPuddle},
        {"shriek", Screech}, {"screech", Screech}, {"mine", SporeMines}, {"ember", LavaTrail}, {"frost", FrostPatches},
        {"ice", FrostPatches}, {"totem", MendTotem}, {"smoke", SmokeBomb}, {"volley", ArrowRain}, {"drone", ShieldDrones},
        {"quill", QuillFan}, {"spine", QuillFan}, {"burrow", TremorTrail}, {"lure", LureGulp}, {"ink", InkCloud},
        {"tongue", TongueLash}, {"sting", StingerThrust}, {"thorn", ThornRing}, {"root", RootSnare}, {"crystal", CrystalLance},
        {"magma", MagmaVents}, {"lava", FireLob}, {"breath", FrostBreath}, {"hex", HexOrb}, {"curse", DarkSigil},
        {"drain", DrainTether}, {"drum", RallyHorn}, {"horn", RallyHorn}, {"caltrop", Caltrops}, {"bomb", FireBomb},
        {"slam", GroundPound}, {"quake", GroundPound}, {"howl", PackHowl}, {"venom", VenomSpit}, {"bat", BatSwarm},
        {"mirage", DecoyFlare}, {"dash", PhaseRush}, {"gust", GaleGust}, {"charge", LabyrinthCharge}, {"beam", SweepingBeam},
        {"tentacle", StingingTendrils}, {"fall", Rockfall}, {"drop", Rockfall}, {"throw", Hurl}, {"toss", Hurl},
        {"acid", AcidPool}, {"jet", Jet}, {"spin", Whirl}, {"fire", FlameRing}, {"heal", MendBeam}, {"mend", MendBeam},
        {"rune", RuneMines}, {"glyph", RuneMines}, {"spray", SprayCone}, {"spore", SporeMines},
    };
    for (const auto &k : words)
        if (std::strstr(key, k.key))
            return k.art;
    return None;
}

// A creature named here plays these (the first 15 characters of its name; append rows for new creatures).
struct Named {
    const char *name;
    unsigned char art, alt;
};
inline const Named *named(int &count)
{
    static const Named table[] = {
        // Glowworm Grotto (the player's example: the big crabs blow bubbles)
        {"Blind Pool Crab", BubbleBloom, PincerSnap}, {"Old Bubbleclaw", BubbleBloom, PincerSnap},
        {"Grotto Shellbac", BubbleBloom, ShellBrace}, {"Thread Spinner", WebLine, None}, {"Lure Angler", LureGulp, None},
        {"Great Glowworm", TremorTrail, AcidPool}, {"Cave Eel", ElectricPulse, None}, {"Pool Lurker Eel", ElectricPulse, None},
        {"Grotto Glowmoth", BlindingDust, None},
        // others of the 2.2.18 rosters
        {"Calcite Crab", PincerSnap, None}, {"Rimstone Crab", PincerSnap, ShellBrace}, {"Clockwork Crab", PincerSnap, ShieldDrones},
        {"Pearl Crab", BubbleBloom, None}, {"Old Shellmaw", BubbleBloom, LureGulp}, {"Salt Scorpion", StingerThrust, None},
        {"Salt Stinger", StingerThrust, CrystalLance}, {"Geode Crab", CrystalLance, None}, {"River Crab", PincerSnap, None},
        {"Salt Crab", PincerSnap, None}, {"Hive Guard", PincerSnap, ShellBrace}, {"Brine Spitter", Jet, None},
        {"Bramble Treant", ThornRing, RootSnare}, {"Rotheart Treant", RootSnare, ThornRing}, {"Glowbark Ent", RootSnare, MendTotem},
        {"Briar Treant", ThornRing, None}, {"The Strangler T", RootSnare, ThornRing}, {"Mossback Tortoi", ShellBrace, None},
        {"Snapping Turtle", ShellBrace, PincerSnap}, {"Leafwing Moth", BlindingDust, None}, {"Spore Moth", BlindingDust, SporeMines},
        {"Sporepod Spitte", SporeMines, None}, {"Gillcap Hexer", SporeMines, HexOrb}, {"Old Puffmother", SporeMines, EggSacs},
        {"Puffball Roller", DungBoulder, None}, {"Shriek Bat", Screech, None}, {"Great Fruit Bat", Screech, None},
        {"The Roost Matro", Screech, TalonRake}, {"Vampire Bat", BatSwarm, None}, {"Drip Golem", BoulderToss, None},
        {"Limestone Golem", BoulderToss, None}, {"The Chalk Warde", BoulderToss, GroundPound}, {"Steam Golem", MagmaVents, ShieldDrones},
        {"Brass Sentinel", ShieldDrones, BoulderToss}, {"The Gearwright ", ShieldDrones, DungBoulder}, {"Cog Turret", ArrowRain, None},
        {"Repair Drone", MendBeam, None}, {"Amethyst Golem", CrystalLance, BoulderToss}, {"Salt Golem", BoulderToss, CrystalLance},
        {"Grave Golem", BoulderToss, None}, {"Amber Tomb Gole", BoulderToss, RootSnare}, {"The Pillar Gole", BoulderToss, GroundPound},
        {"Stalactite Lurk", WebLine, None}, {"Ledge Lurker", WebLine, None}, {"Bone Crawler", ForepawRake, None},
        {"Catacomb Lurker", WebLine, EggSacs}, {"Resin Crawler", ResinThread, None}, {"Fossil Stalker", FossilRake, None},
        {"Geode Stalker", CrystalLance, None}, {"Bramble Crawler", ForepawRake, ThornRing}, {"Cave Pearl Slim", StickyPuddle, None},
        {"Mud Slime", StickyPuddle, None}, {"Sap Slime", StickyPuddle, None}, {"Brine Slime", StickyPuddle, None},
        {"Guano Slime", StickyPuddle, None}, {"The Geode Heart", CrystalLance, StickyPuddle}, {"Pale Cave Eel", ElectricPulse, None},
        {"Reach Eel", ElectricPulse, None}, {"River Eel", ElectricPulse, None}, {"The Reach Serpe", ElectricPulse, Jet},
        {"Mist Jelly", StingingTendrils, None}, {"Pearl Mender Je", MendBeam, StingingTendrils}, {"Blind Salamande", TailWhip, None},
        {"Mudslinger Grub", StickyPuddle, None}, {"Wallow Shaman T", MendTotem, TongueLash}, {"Lantern Toad", TongueLash, None},
        {"Gorge Spitter F", TongueLash, AcidPool}, {"The Wallow Sow", TuskHeave, GroundPound}, {"Wallow Hog", TuskHeave, None},
        {"Fernback Boar", TuskHeave, None}, {"Elder Fernback", TuskHeave, GroundPound}, {"Thorn Boar", TuskHeave, None},
        {"Saltback Ram", TuskHeave, None}, {"Old Briarback", TuskHeave, ThornRing}, {"Moonfur Alpha", PackHowl, Hamstring},
        {"Marble Hound", PackHowl, None}, {"Amethyst Hound", PackHowl, CrystalLance}, {"Fossil Sabretoo", Hamstring, PackHowl},
        {"Old Rivermaw", LureGulp, TuskHeave}, {"Gloam Bear", TuskHeave, None}, {"Calcite Brute", GroundPound, Hurl},
        {"Old Flowstone", GroundPound, Rockfall}, {"Mycelium Brute", GroundPound, SporeMines}, {"Mycelium Elder", SporeMines, MendTotem},
        {"Shelfcap Guard", ShellBrace, None}, {"Amber Rockling", BoulderToss, None}, {"Goblin Brute", GroundPound, None},
        {"Ledge Gargoyle", Hurl, None}, {"Roost Keeper Ga", Hurl, Screech}, {"The Ossuary Hul", GroundPound, Hurl},
        {"Soldier Beetle", DungBoulder, ShellBrace}, {"Amber Guard Sca", DungBoulder, ShellBrace}, {"The Brood Warde", EggSacs, DungBoulder},
        {"Nurse Beetle", MendBeam, None}, {"Acid Spitter Be", AcidPool, None}, {"Hive Lancer Was", StingerBurst, StingerThrust},
        {"Goblin Shaman", MendTotem, WardTotem}, {"Goblin Hexer", HexOrb, DarkSigil}, {"Goblin Warchief", RallyHorn, FireBomb},
        {"Goblin Cutthroa", SmokeBomb, Caltrops}, {"Goblin Slinger", FireBomb, None}, {"Lizardman Shama", MendTotem, VenomSpit},
        {"Lizard Champion", RallyHorn, Hamstring}, {"River Smuggler", SmokeBomb, Caltrops}, {"Skeleton Archer", ArrowRain, None},
        {"Grave Cultist", DarkSigil, WardTotem}, {"Crypt Mender", MendBeam, None}, {"Crypt Lich", DrainTether, HexOrb},
        {"Rogue Tinker", FireBomb, Caltrops}, {"Foundry Warden", ShellBrace, None}, {"Furnace Golem", MagmaVents, BoulderToss},
        {"Warren Ogre", GroundPound, Hurl}, {"Lake Merman", Jet, None}, {"Mist Caller", BlindingDust, HexOrb},
        {"Catacomb Haunt", PhaseRush, None}, {"Willow Mother W", MendBeam, HexOrb}, {"Spark Wisp", ElectricPulse, None},
    };
    count = int(sizeof(table) / sizeof(table[0]));
    return table;
}

// A name's head noun (the latest in the name) and the art it brings; minWidth keeps small basic ones out.
struct Rule {
    const char *word;
    unsigned char art, alt;
    float minWidth;
};
inline const Rule *rules(int &count)
{
    static const Rule table[] = {
        {"biter", JawClamp, None, 0.f}, {"jackrabbit", ShoulderCheck, None, 1.f},
        {"crocodile", JawClamp, TailWhip, 0.f}, {"sabretooth", JawClamp, ForepawRake, 0.f},
        {"croc", JawClamp, TailWhip, 0.f}, {"gator", JawClamp, TailWhip, 0.f},
        {"pouncer", ForepawRake, JawClamp, 0.f}, {"boar", HornHook, ShoulderCheck, 1.2f},
        {"shellback", ShellRam, ShellBrace, 1.2f}, {"marten", JawClamp, None, 1.f},
        {"grub", JawClamp, None, 1.3f}, {"burrowrat", DoubleBite, None, 1.f},
        {"pollard", RootSnare, ClubSweep, 0.f}, {"stag", HornHook, None, 1.1f},
        {"crab", BubbleBloom, PincerSnap, 1.8f}, {"lobster", PincerSnap, None, 1.4f}, {"scorpion", StingerThrust, None, 1.2f},
        {"spider", WebLine, None, 1.4f}, {"weaver", WebLine, EggSacs, 1.2f}, {"spinner", WebLine, None, 1.2f},
         {"broodmother", EggSacs, WebLine, 0.f}, {"beetle", DungBoulder, None, 1.5f},
        {"scarab", DungBoulder, None, 1.4f}, {"moth", BlindingDust, None, 1.1f}, {"wasp", StingerBurst, None, 1.2f},
        {"hornet", StingerBurst, None, 1.2f}, {"bat", Screech, None, 1.5f}, {"eel", ElectricPulse, None, 0.f},
        {"jelly", StingingTendrils, None, 0.f}, {"golem", BoulderToss, None, 0.f}, {"colossus", BoulderToss, GroundPound, 0.f},
        {"construct", ShieldDrones, None, 0.f}, {"automaton", ShieldDrones, None, 0.f}, {"sentinel", ShieldDrones, None, 1.4f},
        {"engine", ShieldDrones, DungBoulder, 1.4f}, {"slime", StickyPuddle, None, 1.5f}, {"ooze", StickyPuddle, None, 1.2f},
        {"sludge", StickyPuddle, None, 1.2f}, {"shroom", SporeMines, None, 1.2f}, {"mushroom", SporeMines, None, 1.2f},
        {"puffball", SporeMines, None, 1.2f}, {"fungus", SporeMines, None, 1.2f}, {"salamander", TailWhip, None, 0.f},
        {"wraith", PhaseRush, FrostPatches, 0.f}, {"ghost", PhaseRush, None, 0.f}, {"specter", PhaseRush, None, 0.f},
        {"spectre", PhaseRush, None, 0.f}, {"phantom", PhaseRush, None, 0.f}, {"banshee", Screech, PhaseRush, 0.f},
        {"shaman", MendTotem, WardTotem, 0.f}, {"mystic", WardTotem, None, 0.f}, {"druid", MendTotem, RootSnare, 0.f},
        {"bandit", SmokeBomb, Caltrops, 0.f}, {"thief", SmokeBomb, Caltrops, 0.f}, {"rogue", SmokeBomb, Caltrops, 0.f},
        {"cutthroat", SmokeBomb, Caltrops, 0.f}, {"brigand", SmokeBomb, None, 0.f}, {"outlaw", SmokeBomb, None, 0.f},
        {"smuggler", SmokeBomb, Caltrops, 0.f}, {"archer", ArrowRain, None, 0.f}, {"bowman", ArrowRain, None, 0.f},
        {"porcupine", QuillFan, None, 0.f}, {"urchin", QuillFan, None, 0.f}, {"hedgehog", QuillFan, None, 0.f},
        {"worm", TremorTrail, None, 1.6f}, {"burrower", TremorTrail, None, 0.f}, {"borer", TremorTrail, None, 0.f},
        {"angler", LureGulp, None, 0.f}, {"mimic", LureGulp, None, 0.f}, {"maw", LureGulp, None, 1.6f},
        {"squid", InkCloud, None, 0.f}, {"kraken", InkCloud, Jet, 0.f}, {"octopus", InkCloud, None, 0.f},
        {"toad", TongueLash, None, 1.1f}, {"frog", TongueLash, None, 1.3f}, {"bramble", ThornRing, None, 1.4f},
        {"briar", ThornRing, None, 1.4f}, {"thorn", ThornRing, None, 1.6f}, {"cactus", ThornRing, None, 0.f},
        {"ent", RootSnare, ThornRing, 0.f}, {"treant", RootSnare, ThornRing, 0.f}, {"dryad", RootSnare, MendTotem, 0.f},
        {"crystal", CrystalLance, None, 1.2f}, {"geode", CrystalLance, None, 1.2f}, {"prism", SweepingBeam, None, 0.f},
        {"magma", MagmaVents, None, 1.4f}, {"molten", MagmaVents, None, 1.4f}, {"yeti", FrostBreath, GroundPound, 0.f},
        {"witch", HexOrb, DarkSigil, 0.f}, {"hag", HexOrb, None, 0.f}, {"warlock", HexOrb, DarkSigil, 0.f},
        {"cultist", DarkSigil, WardTotem, 0.f}, {"acolyte", DarkSigil, None, 0.f}, {"zealot", DarkSigil, None, 0.f},
        {"necromancer", DrainTether, HexOrb, 0.f}, {"lich", DrainTether, HexOrb, 0.f}, {"vampire", BatSwarm, DrainTether, 0.f},
        {"chief", RallyHorn, None, 0.f}, {"chieftain", RallyHorn, None, 0.f}, {"warchief", RallyHorn, None, 0.f},
        {"warlord", RallyHorn, None, 0.f}, {"warboss", RallyHorn, None, 0.f}, {"captain", RallyHorn, None, 0.f},
        {"trapper", NetThrow, Caltrops, 0.f}, {"bomber", FireBomb, None, 0.f}, {"sapper", FireBomb, None, 0.f},
        {"tinker", FireBomb, Caltrops, 0.f}, {"troll", GroundPound, Hurl, 2.f}, {"ogre", GroundPound, Hurl, 2.f},
        {"giant", GroundPound, None, 2.f}, {"titan", GroundPound, None, 0.f}, {"behemoth", GroundPound, TuskHeave, 0.f},
        {"cyclops", SweepingBeam, GroundPound, 0.f}, {"mammoth", TuskHeave, GroundPound, 0.f},
        {"ram", TuskHeave, None, 1.5f}, {"hog", TuskHeave, None, 1.6f}, {"alpha", PackHowl, Hamstring, 0.f},
        {"wolf", PackHowl, None, 1.8f}, {"hound", PackHowl, None, 1.9f}, {"gnoll", Hamstring, None, 0.f},
        {"jackal", Hamstring, None, 1.3f}, {"viper", VenomSpit, None, 0.f}, {"cobra", VenomSpit, None, 0.f},
        {"serpent", JawClamp, TailWhip, 1.6f}, {"naga", VenomSpit, None, 0.f}, {"imp", DecoyFlare, None, 0.f},
        {"trickster", DecoyFlare, None, 0.f}, {"jester", DecoyFlare, None, 0.f}, {"harpy", GaleGust, None, 0.f},
        {"roc", GaleGust, None, 0.f}, {"minotaur", LabyrinthCharge, None, 0.f}, {"eye", SweepingBeam, None, 1.3f},
        {"gargoyle", Hurl, None, 0.f}, {"mender", MendBeam, None, 0.f}, {"healer", MendBeam, None, 0.f},
        {"tortoise", ShellRam, ShellBrace, 1.4f}, {"turtle", ShellRam, ShellBrace, 1.4f},
    };
    count = int(sizeof(table) / sizeof(table[0]));
    return table;
}

// The art a name's head noun brings (the latest noun in the name wins), or None.
inline const Rule *ruleFor(const char *name, int limit)
{
    if (!name || !*name)
        return nullptr;
    char low[64];
    int n = 0;
    for (; n < limit && n < 63 && name[n]; ++n)
        low[n] = char(std::tolower(static_cast<unsigned char>(name[n])));
    low[n] = 0;
    int count = 0;
    const Rule *table = rules(count);
    const Rule *best = nullptr;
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
            if (wl > length) {
            } else if (wl <= 3 || std::strcmp(table[i].word, "moth") == 0) {
                if (wl == length && std::strncmp(low + start, table[i].word, wl) == 0)
                    at = start;
            } else {
                for (int k = length - wl; k >= 0; --k)
                    if (std::strncmp(low + start + k, table[i].word, wl) == 0) {
                        at = start + k;
                        break;
                    }
            }
            if (at > bestAt) {
                bestAt = at;
                best = &table[i];
            }
        }
        start = end;
    }
    return best;
}

// The race's own art for a body big enough, veteran or complex (0: none).
inline unsigned char raceArt(const Creature &c, unsigned char &alt, float &minWidth)
{
    const auto &e = c.m_entityData;
    alt = None;
    minWidth = 0.f;
    const bool bow = e.equipment.weaponRight.category == ItemCategoryWeapon &&
                     (e.equipment.weaponRight.id == WeaponBow || e.equipment.weaponRight.id == WeaponCrossbow);
    switch (e.race) {
    case RaceCrab: case RaceSeaCrab: alt = PincerSnap; minWidth = 1.8f; return BubbleBloom;
    case RaceTurtle: alt = ShellBrace; minWidth = 1.4f; return ShellRam;
    case RaceInsectoid: minWidth = 1.5f; return WebLine;
    case RaceBarkBeetle: case RaceLemonBeetle: minWidth = 1.5f; return DungBoulder;
    case RaceFireBeetle: minWidth = 1.5f; alt = DungBoulder; return LavaTrail;
    case RaceHornet: case RaceBumblebee: minWidth = 1.3f; return StingerBurst;
    case RaceLumenMoth: minWidth = 1.1f; return BlindingDust;
    case RaceBat: minWidth = 1.6f; return Screech;
    case RaceGolem: case RaceRockling: minWidth = e.race == RaceRockling ? 1.3f : 0.f; return BoulderToss;
    case RaceSnowGolem: alt = BoulderToss; return FrostPatches;
    case RaceEmberGolem: alt = BoulderToss; return MagmaVents;
    case RaceGreenSlime: case RacePinkSlime: case RaceYellowSlime: case RaceBlueSlime: minWidth = 1.5f; return StickyPuddle;
    case RacePlantCreature: minWidth = 1.5f; alt = RootSnare; return ThornRing;
    case RaceSpikeCreature: case RacePorcupine: minWidth = 1.3f; return QuillFan;
    case RaceSandHorror: minWidth = 1.4f; return TremorTrail;
    case RaceDevourer: minWidth = 1.4f; return LureGulp;
    case RaceFrogmanMale: case RaceFrogmanFemale: minWidth = -.5f; return TongueLash;
    case RaceGnoll: case RacePolarGnoll: minWidth = -.5f; return Hamstring;
    case RaceLizardmanMale: case RaceLizardmanFemale: minWidth = -.4f; return VenomSpit;
    case RaceVampire: alt = DrainTether; return BatSwarm;
    case RaceImp: minWidth = -.5f; return DecoyFlare;
    case RaceJester: return DecoyFlare;
    case RaceSpectrino: minWidth = -.6f; return PhaseRush;
    case RaceFrightener: return PhaseRush;
    case RaceLich: alt = HexOrb; return DrainTether;
    case RaceWitch: case RaceMireOracle: alt = DarkSigil; return HexOrb;
    case RaceHorus: case RaceSylphMale: case RaceSylphFemale: minWidth = -.5f; return GaleGust;
    case RaceMinotaur: return LabyrinthCharge;
    case RaceCyclops: alt = GroundPound; return SweepingBeam;
    case RaceTroll: case RaceDarkTroll: case RaceOgre: alt = Hurl; return GroundPound;
    case RaceYeti: alt = GroundPound; return FrostBreath;
    case RaceRuneGiant: alt = GroundPound; return SweepingBeam;
    case RaceHellDemon: alt = FlameRing; return MagmaVents;
    case RaceMammoth: alt = GroundPound; return TuskHeave;
    case RaceSaurian: minWidth = -.5f; return TuskHeave;
    case RaceCinderHart: return LavaTrail;
    case RaceWolf: minWidth = 1.8f; return PackHowl;
    case RaceWerewolf: alt = PackHowl; return Hamstring;
    case RaceBandit: minWidth = -.5f; alt = Caltrops; return SmokeBomb;
    case RaceMermaid: case RaceMerman: minWidth = -.4f; alt = Whirlpool; return Jet;
    case RaceShark: case RaceMawFish: return Whirlpool;
    case RaceSnoutBeetle: case RaceSpitter: minWidth = -.5f; return AcidPool;
    case RaceBiter: return JawClamp;
    case RaceInsectGuard: minWidth = 1.3f; return ForepawRake;
    case RaceCrocodile: alt = TailWhip; return JawClamp;
    case RacePanther: minWidth = 1.25f; return ForepawRake;
    case RaceSkullBull: return HornHook;
    case RacePlainRunner: case RaceLeafRunner: case RaceDesertRunner: case RaceSnowRunner:
        minWidth = 1.2f; return ShoulderCheck;
    case RaceFrog: minWidth = 1.1f; return TongueLash;
    case RaceMole: minWidth = 1.2f; return TremorTrail;
    case RaceOwl: case RaceCrow: case RaceSeagull: case RacePeacock: case RaceParrot:
        minWidth = 1.4f; return BeakPeck;
    case RaceMonkey: minWidth = 1.1f; return ForepawRake;
    case RaceDjinn: return GravityDrag;
    case RaceAnubis: minWidth = -.5f; return ClubSweep;
    case RaceSkeleton: if (bow) { minWidth = -.7f; return ArrowRain; } return None;
    case RaceMammothCalf: minWidth = 1.5f; return ShoulderCheck;
    case RaceBullterrier: case RaceTerrier: case RaceShepherdDog: case RaceScottishTerrier: case RaceCollie:
        minWidth = 1.3f; return DoubleBite;
    case RaceRaccoon: case RaceCat: case RaceBrownCat: case RaceWhiteCat:
        minWidth = 1.2f; return ForepawRake;
    case RaceMosquito: minWidth = 1.2f; return StingerThrust;
    case RaceRadishCreature: case RaceOnionling: case RaceDesertOnionling:
        minWidth = 1.5f; return PollenScatter;
    case RacePig: case RaceHorse: case RaceCamel: case RaceSheep: case RaceCow:
        minWidth = 1.6f; return ShoulderCheck;
    case RaceDuckbill: case RaceChicken: case RacePenguin: minWidth = 1.25f; return BeakPeck;
    case RaceZombie: minWidth = 1.55f; return JawClamp;
    case RaceGoblinMale: case RaceGoblinFemale: case RaceDwarfMale: case RaceDwarfFemale:
    case RaceElfMale: case RaceElfFemale: case RaceHumanMale: case RaceHumanFemale: case RaceOrcMale:
    case RaceOrcFemale: case RaceUndeadMale: case RaceUndeadFemale: case RaceNomadMale: case RaceNomadFemale:
    case RaceVulpinMale: case RaceVulpinFemale: case RaceBarkinMale: case RaceBarkinFemale: case RaceTidekinMale:
    case RaceTidekinFemale: case RacePlumekinMale: case RacePlumekinFemale:   // patch 723: the folk fight as people
    case RaceGnobold: case RaceWizard: {
        minWidth = -.28f;
        if (bow) return ArrowRain;
        if (e.equipment.weaponRight.category != ItemCategoryWeapon) return None;
        switch (e.equipment.weaponRight.id) {
        case WeaponWand: case WeaponStaff:
            return e.specialization == SpecializationWater ? Jet : FireLob;
        case WeaponDagger: return Hamstring;
        case WeaponGreatsword: case WeaponGreataxe: case WeaponGreatmace: return ClubSweep;
        case WeaponFist: return ForepawRake;
        default: return None; // equipped Alpha strings handle swords, shields and boomerangs
        }
    }
    default:
        return None;
    }
}

// Host (FoeArts.inl): which art a creature carries (FoeTactics resolve), and whether an art takes the place of a
// FoeTactics special.
void pick(Creature &c, Mind &m);
bool overlaps(unsigned char skill);

// Whether this creature (on the host) is one of a kind's bigger or more complex ones: a negative minWidth is a share
// of that kind that carries the art (by its id, so it never changes), a positive one the least body width.
inline bool carries(const Creature &c, float minWidth, bool veteranOrBoss)
{
    if (veteranOrBoss)
        return true;
    if (minWidth < 0.f) {
        const unsigned h = unsigned(c.m_id) * 2654435761u ^ unsigned(c.m_id >> 32) * 40503u;
        return float(h % 1000u) < -minWidth * 1000.f;
    }
    return c.m_entityData.appearance.size[0] >= minWidth;
}

}
}
}
