#pragma once
#include "cube/VigilCombat.h"
#include "cube/VigilRoster.h"
#include "plasma/Vector.h"

// The small score for each combatant is authored independently of its race.
// Each instruction is one committed action, including its recovery. In particular,
// following up a block does not skip a second attack's tell.
namespace cube::vigil::fight {
enum Move {
    Wait, Rise, Molt, Stagger, Brace, Slip,
    Slash, Backcut, Pierce, Rush, Wheel, Crush, Bite, Pounce, Reprisal,
    Arrow, Draw, Volley, Hex, Fog, Torrent, Grave, Coin, Seams, Dive,
    Hook, Fork, Rime, Halo, Inward, Cell, Hammerfall, Bell, Choir, Flame, Eclipse,
    Tail, Blink, Talons, Hail, Maelstrom, Lightning, VolleyFire, Grasp, Lance, Kick,
    Howl, Sigils, Rampage, Sunder, Cinders, Uppercut, Flail, Hallow, Frenzy, Ashfall,
    Shards, Wingbeat, Rain, Siphon,
    MoveCount
};
struct Timing {
    Pose pose;
    int wind,rest;
    float range; // start distance, before body-size allowance
    float power; // relative to the uncharged cut
};
constexpr Timing motion[]={
    {Pose::Idle,0,0,0,0},
    {Pose::Waken,2300,0,0,0},
    {Pose::Transform,1450,0,0,0},
    {Pose::Recoil,580,0,0,0},
    {Pose::Guard,1180,0,8,0},
    {Pose::Displace,620,0,34,0},
    {Pose::Cut,430,270,3.7f,1},
    {Pose::Reverse,360,410,4,1},
    {Pose::Lunge,550,380,6,1.12f},
    {Pose::Charge,770,660,13,1.44f},
    {Pose::Sweep,740,560,6,1.32f},
    {Pose::Slam,1060,930,6,1.82f},
    {Pose::Cut,390,365,4,1},
    {Pose::Leap,820,570,11,1.3f},
    {Pose::Reverse,420,690,6,1.34f},
    {Pose::Shoot,540,530,27,.94f},
    {Pose::Shoot,1060,780,33,1.45f},
    {Pose::Shoot,840,830,27,.76f},
    {Pose::Cast,720,550,25,1.03f},
    {Pose::Cast,1050,780,24,1.23f},
    {Pose::Breath,910,700,14,1.44f},
    {Pose::Slam,1180,980,20,1.65f},
    {Pose::Slam,880,710,12,1.34f},
    {Pose::Reverse,960,620,25,1.41f},
    {Pose::Leap,1150,880,17,1.72f},
    {Pose::Lunge,830,410,17,.83f},
    {Pose::Sweep,990,780,23,1.51f},
    {Pose::Cast,1030,600,29,1.19f},
    {Pose::Cast,950,680,19,1.32f},
    {Pose::Cast,1190,1210,22,1.11f},
    {Pose::Slam,1220,850,28,1.61f},
    {Pose::Slam,1000,1050,21,1.28f},
    {Pose::Cast,1120,740,30,1.52f},
    {Pose::Cast,1290,1080,31,1.49f},
    {Pose::Breath,1190,820,20,1.64f},
    {Pose::Cast,1510,1320,29,1.97f},
    {Pose::Sweep,640,610,7,1.17f}, // Tail
    {Pose::Displace,710,0,32,0}, // Blink
    {Pose::Reverse,545,480,7,1.18f}, // Talons
    {Pose::Cast,1030,1770,30,.92f}, // Hail
    {Pose::Sweep,1120,1480,9,1.05f}, // Maelstrom
    {Pose::Slam,950,820,22,1.56f}, // Lightning
    {Pose::Shoot,715,1220,30,.72f}, // VolleyFire
    {Pose::Lunge,865,980,7,1.32f}, // Grasp
    {Pose::Cast,1190,1030,30,1.65f}, // Lance
    {Pose::Cut,440,510,4,.79f}, // Kick
    {Pose::Cast,1110,810,14,1.04f}, // Howl
    {Pose::Cast,980,810,30,1.17f}, // Sigils
    {Pose::Charge,735,775,18,1.53f}, // Rampage
    {Pose::Slam,1030,920,9,1.52f}, // Sunder
    {Pose::Lunge,715,710,18,1.13f}, // Cinders
    {Pose::Reverse,600,510,5,1.25f}, // Uppercut
    {Pose::Sweep,620,980,6,.93f}, // Flail
    {Pose::Cast,1310,0,30,0}, // Hallow
    {Pose::Cut,490,710,6,.94f}, // Frenzy
    {Pose::Cast,1080,1280,28,1.03f}, // Ashfall
    {Pose::Cast,978,750,24,1.11f}, // Shards
    {Pose::Sweep,910,880,16,1.3f}, // Wingbeat
    {Pose::Shoot,1140,1820,29,.88f}, // Rain
    {Pose::Breath,1200,780,9,1.12f}, // Siphon
};
static_assert(sizeof motion / sizeof *motion==MoveCount);
// The host remains authoritative. The render clock can carry movement between
// network samples, but cannot release an attack before the host's contact byte.
struct Rhythm {int wind,rest;};
// Only Vigil enemies use the last field of EntityData (manaCubeCount,
// signed int, delta bit 47) as an animation clock. They never use player
// pickups. Keep XP as the move ID and send milliseconds once per change.
// Old hosts, dormant actors and uninitialized records use nominal timings.
constexpr int spanWord(Rhythm x) {
    return x.wind>0 && x.wind<=4095 && x.rest>=0 && x.rest<=4095
        ? 0x56000000|(x.rest<<12)|x.wind : 0;
}
constexpr Rhythm readSpan(int word,Rhythm fallback) {
    const Rhythm x{word&4095,int((unsigned(word)>>12)&4095u)};
    return (unsigned(word)>>24)==0x56u && x.wind>0 && (x.rest>0)==(fallback.rest>0)
        ? x : fallback;
}
float faceYaw(float current,float target,int milliseconds,bool guest);
struct Repeats {int count,spacing;};
struct MotionTrack {
    const void *owner=nullptr;
    unsigned long long stamp=0;
    int move=-1,stage=-1,wire=-1,age=0;
    float progress=0;
};
Rhythm duration(int tag,int stage,Move move,unsigned cursor,bool hot);
Repeats repeats(int kind,int stage,Move move);
// One byte represents both approach and recovery. Repeated contacts have
// their own edges inside recovery so interpolation cannot land a second
// blow before the host. A late observer uses exactly the same pose sampler.
int actionByte(Rhythm span,int elapsed,Repeats beats);
float frame(MotionTrack &,const void *owner,unsigned long long now,int milliseconds,
            int stage,Move move,int wire,Rhythm span,Repeats beats={0,1});
struct Stroke {
    using V=plasma::Vector<3,float>;
    V root{0,0,0},body{0,0,0},neck{0,0,0},head{0,0,0},tail{0,0,0};
    V left{0,0,0},right{0,0,0},turnL{0,0,0},turnR{0,0,0};
    V rearL{0,0,0},rearR{0,0,0};
    float heelL=0,heelR=0,swingL=0,swingR=0,wing=0,jaw=0;
    float squash=0,inflate=0,spin=0,load=0,drive=0,impact=0,active=0;
};
Stroke strikePose(int kind,int stage,Move move,float progress,Rhythm span,Repeats beats);
constexpr int flightTime(Move m) {return m==Dive?530:m==Rush?315:395;}
constexpr float flightDistance(float t) {
    // Retain forward velocity through the middle of a charge. Ease only
    // the push-off and landing on the existing collision-swept path.
    return t*(.46f+.54f*t*(3.f-2.f*t));
}
struct Pattern {
    Move open[8],late[8],last[8];
    int threshold,finalCut;
};
constexpr Pattern patterns[]={
    {{Pierce,Wheel,Crush,Slash,Backcut,Rush,Crush},{Talons,Bite,Dive,Tail,Crush,Wheel,Pounce},{},52,0}, // 0 Saffron Maw
    {},
    {{Slash,Backcut,Crush,Rush,Wheel},{Rush,Rush,Rush,Torrent,Rime,Wheel,Bite},{},56,0}, // 2 Tundra Maw
    {{Crush,Wheel,Sunder,Kick,Rampage},{Grasp,Fog,Sunder,Talons,Wheel,Crush},{},71,0}, // 3 Orchard Blight
    {{Hex,Shards,Pierce,Blink,Sigils,Lance},{Blink,Shards,Hex,Hail,Pierce,Sigils,Blink},{},54,0}, // 4 Mirrorweaver
    {{Hex,Arrow,Fog,Halo,Sigils},{Choir,Hex,Grasp,Eclipse,Fog,Inward},{},62,0}, // 5 The Drowned Choir
    {{Slash,Backcut,Rush,Pierce,Dive,Slip},{Rush,Cinders,Slash,Dive,Backcut,Wheel,Cinders},{},51,0}, // 6 Lantern Hunters
    {{Crush,Hook,Fog,Sunder},{Talons,Crush,Fog,Sunder,Hook},{Fog,Wheel,Crush,Talons,Eclipse},67,34}, // 7 Marrowbinder
    {{Hammerfall,Wheel,Crush,Flame,Ashfall,Coin},{Ashfall,Eclipse,Sunder,Crush},{},22,0}, // 8 Furnace Toad
    {{Dive,Slash,Backcut,Pierce,Wheel,Backcut},{Sigils,Dive,Backcut,Lance,Slash,Pierce,Wheel},{},56,0}, // 9 Vey the Frostwing
    {{Hex,Hail,Wheel,Lance,Blink},{Hail,Cinders,Blink,Grasp,Hex,Lance,Rain},{},61,0}, // 10 Orra the Star Eel
    {},
    {{Crush,Kick,Wheel,Sunder,Hook},{Howl,Cinders,Rush,Crush,Hammerfall,Wheel},{},52,0}, // 12 Brann the Kilnback
    {{Slash,Grasp,Backcut,Wheel,Hook,Cinders},{Maelstrom,Slash,Wheel,Backcut,Maelstrom,Seams},{},53,0}, // 13 Ribbonblade
    {{Brace,Rush,Wheel,Crush,Kick},{Lightning,Wheel,Brace,Sunder,Rush,Lance},{},58,0}, // 14 Stormplate
    {{Blink,Slash,Cinders,Pierce,Blink,Sunder},{Sigils,Blink,Backcut,Lance,Dive,Slash,Cinders},{},56,0}, // 15 Tovin the Elder
    {{Hook,Fog,Wheel,Grasp},{Rush,Tail,Bite,Pounce,Dive,Rush},{},61,0}, // 16 Briarback
    {{Pierce,Wheel,Uppercut,Slash,Dive,Kick},{Rush,Kick,Wheel,Uppercut,Backcut,Pierce,Rush},{},55,0}, // 17 Chimehorn
    {{Flame,Bite,Tail,Sunder,Wingbeat,Flame},{},{},0,0}, // 18 Cragwing
    {{Dive,Flame,Lightning,Bite,Wingbeat,Pierce},{Rush,Pierce,Uppercut,Lance,Lightning,Wheel,Kick},{},54,0}, // 19 Elder Plume
    {{Slash,Pierce,Sigils,Lance,Slip,Flame,Wheel,Cinders},{Eclipse,Dive,Slash,Backcut,Uppercut,Crush,Lightning},{},50,0}, // 20 Coalheart
    {},
    {{Brace,Pierce,Slash,Slip,Kick},{Rush,Wheel,Pierce,Rime,Slash},{},60,0}, // 22 Icebound Trapper
    {{Hook,Rime,Blink,Grasp,Wheel},{Rime,Slip,Hallow,Hook,Shards},{Dive,Cinders,Blink,Hook,Inward,Maelstrom},67,34}, // 23 Sella the Reaper
    {},
    {{Talons,Rush,Bite,Fog,Flame},{Dive,Flame,Ashfall,Lance,Cinders,Talons,Wingbeat},{},51,0}, // 25 Magma Moth
    {},
    {{Pierce,Slip,Arrow,Seams,Slash},{Sigils,Seams,Slash,Backcut,Draw,Slip},{},52,0}, // 27 Sunlance
    {{Bite,Talons,Rush,Tail,Flame,Wingbeat},{Lance,Talons,Dive,Flame,Eclipse,Sigils},{},53,0}, // 28 Nightfin
    {{Rush,Dive,Slash,Uppercut,Bite,Flail},{Slash,VolleyFire,Wingbeat,Wheel,Backcut,Pierce},{Ashfall,Lightning,Dive,Maelstrom,VolleyFire,Wingbeat},66,34}, // 29 Dialback the Rover
    {},
    {},
    {{Pierce,Slash,Rush},{},{},0,0}, // 32 Barrow Mole
    {{Arrow,Draw,Slip},{},{},0,0}, // 33 Dustquill
    {{Bite,Pounce,Bite},{},{},0,0}, // 34 Rib Hound
    {{Sunder,Tail,Rampage,Shards},{},{},0,0}, // 35 Quartz Snapper
    {{Slip,Slash,Pierce,Backcut,Wheel},{},{},0,0}, // 36 Windfall Stag
    {{Brace,Slash,Backcut},{},{},0,0}, // 37 Rust Beetle
    {{Pierce,Rush,Pierce},{},{},0,0}, // 38 Barbtusk
    {{Crush,Wheel,Sunder},{},{},0,0}, // 39 Rust Ram
    {{Howl,Hex,Arrow},{},{},0,0}, // 40 Lamp Moth
    {{Slip,Slash,Backcut,Slip},{},{},0,0}, // 41 Coin Snatcher
    {{Draw,Arrow,Arrow},{},{},0,0}, // 42 Copper Wasp
    {{Slash,Backcut},{Talons,Wheel,Bite,Dive},{},68,0}, // 43 Tar Coil
    {{Brace,Rush,Slash,Kick,Pierce},{},{},0,0}, // 44 Rook Pangolin
    {{Pierce,Brace,Rush,Wheel},{},{},0,0}, // 45 Scarlethook
    {{Wheel,Maelstrom,Lightning,Crush},{},{},0,0}, // 46 Courtyard Gryphon
    {{Flame,Wingbeat,Cinders},{},{},0,0}, // 47 Tower Drake
    {{Grasp,Kick,Pounce,Bite},{},{},0,0}, // 48 Treasure Maw
    {{Grasp,Slash,Backcut,Pierce},{},{},0,0}, // 49 Vault Bat
    {{Pierce,Hook,Rush},{},{},0,0}, // 50 Orchard Stag
    {{Wheel,Slash,Crush},{},{},0,0}, // 51 Apple Sawfly
    {{Sunder,Crush,Kick},{},{},0,0}, // 52 Windfall Boar
    {{Cinders,Slash,Rush},{},{},0,0}, // 53 Redwick
    {{Hallow,Fog,Grasp,Wheel},{},{},0,0}, // 54 Cider Owl
    {{Rampage,Sunder,Crush},{},{},0,0}, // 55 Barrel Beetle
    {{Pounce,Flail,Slip},{},{},0,0}, // 56 Shingle Mole
    {{Rampage,Talons,Wheel},{},{},0,0}, // 57 Crate Crawler
    {{Bite,Rush},{},{},0,0}, // 58 Grain Rat
    {{Rush,Bite,Pounce},{},{},0,0}, // 59 Cellar Rat
    {{Rush,Slash,Rime,Backcut},{},{},0,0}, // 60 Ice Prowler
    {{Flame,Sunder,Wingbeat},{},{},0,0}, // 61 Kiln Calf
    {{Slash,Slip},{Dive,Flail,Talons},{},63,0}, // 62 Jackdaw
    {{Fog,Hex,Slip},{},{},0,0}, // 63 Jackdaw Caller
    {{Pounce,Grasp,Bite},{},{},0,0}, // 64 Moon Prowler
    {{Dive,Grasp,Sunder},{},{},0,0}, // 65 Timber Tusk
    {{Talons,Torrent,Crush},{},{},0,0}, // 66 Stoneclaw
    {{Talons,Bite},{},{},0,0}, // 67 Pebbleclaw
    {{Brace,Slash,Kick,Rush},{},{},0,0}, // 68 Reed Beetle
    {{Brace,Pierce,Wheel,Rush,Uppercut},{},{},0,0}, // 69 Redthread
    {{Flail,Hook,Rush},{},{},0,0}, // 70 Sedge Mantis
    {{Brace,Crush,Uppercut,Wheel},{},{},0,0}, // 71 Sootscale
    {{Pierce,Kick,Slash},{},{},0,0}, // 72 Reed Toad
    {{Pounce,Grasp,Sunder},{},{},0,0}, // 73 Bounding Goat
    {{Fog,Sigils,Hex},{},{},0,0}, // 74 Mire Heron
    {{Crush,Hammerfall,Shards},{},{},0,0}, // 75 Old Ram
    {{Fog,Pounce,Fog},{},{},0,0}, // 76 Bog Basilisk
    {{Bite,Fog},{},{},0,0}, // 77 Muck Slug
    {{Hex,Lance,Shards},{},{},0,0}, // 78 Mirrorling
    {{Slip,Wheel,Slash,Backcut},{},{},0,0}, // 79 Tide Eel
    {{Grasp,Fog,Slash},{},{},0,0}, // 80 Nest Bat
    {{Pounce,Bite,Fog},{},{},0,0}, // 81 Salt Grub
    {{Sunder,Kick,Crush},{},{},0,0}, // 82 Abbey Mammoth
    {{Brace,Crush,Pierce,Kick},{},{},0,0}, // 83 Bell Crab
    {{Crush,Sunder,Rush},{},{},0,0}, // 84 Chapel Ram
    {{Hex,Arrow,Fog},{},{},0,0}, // 85 Tide Singer
    {{Hallow,Cinders,Uppercut,Wheel,Rush},{},{},0,0}, // 86 Slate Prowler
    {{Torrent,Hex,Grasp},{},{},0,0}, // 87 Pearl Grub
    {{Dive,Fog,Bite,Talons},{},{},0,0}, // 88 Ceiling Maw
    {{Grasp,Bite},{},{},0,0}, // 89 Brine Slime
    {{Slash,Backcut,Rush},{},{},0,0}, // 90 Chalk Rattler
    {{Draw,Arrow,Volley},{},{},0,0}, // 91 Bonequill
    {{Slip,Volley,Slash},{},{},0,0}, // 92 Hookwing
    {{Brace,Slash,Pierce,Backcut},{},{},0,0}, // 93 Marrow Beetle
    {{Wheel,Rush,Uppercut},{},{},0,0}, // 94 Crimson Shears
    {{Rampage,Rampage,Wheel},{},{},0,0}, // 95 Rolling Ribs
    {{Rampage,Sunder,Rampage},{},{},0,0}, // 96 Skull Avalanche
    {{Flame,Hex,Ashfall},{},{},0,0}, // 97 Kiln Newt
    {{Hex,Cinders,Flame},{},{},0,0}, // 98 Flint Ram
    {{Lightning,Sunder,Lance},{},{},0,0}, // 99 Crucible Worm
    {{Hex,Flame,Hex},{},{},0,0}, // 100 Coal Spark
    {{Crush,Rush,Uppercut},{},{},0,0}, // 101 Soot Tusk
    {{Rush,Bite,Talons,Tail},{},{},0,0}, // 102 Frostfang
    {{Brace,Slash,Rime,Backcut},{},{},0,0}, // 103 Glass Scale
    {{Hook,Wheel,Pierce},{},{},0,0}, // 104 Glass Mantis
    {{Cinders,Hammerfall,Lance},{},{},0,0}, // 105 Hearth Moth
    {{Slip,Slash,Rush},{},{},0,0}, // 106 Rime Mole
    {{Bite,Rush,Pounce},{},{},0,0}, // 107 Glass Hound
    {{Talons,Wheel,Grasp},{},{},0,0}, // 108 Drain Crawler
    {{Brace,Lightning,Slash,Rush},{},{},0,0}, // 109 Starlit Beetle
    {{Draw,Slip,Draw},{},{},0,0}, // 110 Starquill
    {{Pierce,Lightning,Rush},{},{},0,0}, // 111 Starlit Hart
    {{Hex,Slip,Slash},{},{},0,0}, // 112 Young Star Eel
    {{Grasp,Fog,Siphon},{},{},0,0}, // 113 Locksmith Spider
    {{Bite,Talons,Pounce},{},{},0,0}, // 114 Sluice Crawler
    {{Rush,Slash},{},{},0,0}, // 115 Drain Rat
    {{Dive,Pierce,Cinders},{},{},0,0}, // 116 Copper Gryphon
    {{Grasp,Sunder,Pounce},{},{},0,0}, // 117 Palm Beast
    {{Sigils,Lance,Hex},{},{},0,0}, // 118 Mint Bat
    {{Sunder,Crush,Hook},{},{},0,0}, // 119 Sluice Mammoth
    {{Hallow,Hex,Arrow},{},{},0,0}, // 120 Rook Owl
    {{Uppercut,Crush,Lightning},{},{},0,0}, // 121 Crescent Lynx
    {{Wheel,Maelstrom,Dive},{},{},0,0}, // 122 Iron Gryphon
    {{Dive,Lightning,Wheel,Crush},{},{},0,0}, // 123 Golden Crane
    {{Hex,Shards,Rain},{},{},0,0}, // 124 Cloud Moth
    {{Fog,Slip,Grasp},{},{},0,0}, // 125 Wax Spider
    {{Slip,Rush,Slip},{},{},0,0}, // 126 Gemtail
    {{Blink,Hex,Lance,Shards},{},{},0,0}, // 127 Cloud Owl
    {{Arrow,Slip,Draw},{},{},0,0}, // 128 Page Wasp
    {{Slash,Grasp,Backcut},{},{},0,0}, // 129 Cliff Whelp
    {{Hook,Flail,Crush},{},{},0,0}, // 130 Chain Viper
    {{Howl,Sigils,Hex},{},{},0,0}, // 131 Viper Piper
    {{Rampage,Flame,Bite},{},{},0,0}, // 132 Shale Skink
    {{Brace,Pierce,Lightning,Wheel},{},{},0,0}, // 133 Kite Beetle
    {{Brace,Crush,Sunder,Wheel},{},{},0,0}, // 134 Flint
    {{Flame,Talons,Bite,Flame,Wingbeat},{},{},0,0}, // 135 Nightfin Whelp
    {{Brace,Slash,Volley},{},{},0,0}, // 136 Pinecone
    {{Draw,Rush,Pierce},{},{},0,0}, // 137 Frostleaf Hart
    {{Flame,Cinders,Hex},{},{},0,0}, // 138 Pine Ember
    {{Rush,Pounce,Bite},{},{},0,0}, // 139 Pine Wolf
    {{Howl,Rush,Bite,Rime},{},{},0,0}, // 140 Alpha Wolf
    {{Crush,Sunder,Rush,Lightning},{},{},0,0}, // 141 Mill Boar
    {{Draw,Ashfall,Slip},{},{},0,0}, // 142 Timberquill
    {{Grasp,Slash,Fog},{},{},0,0}, // 143 Jackdaw Chick
    {{Talons,Dive,Flail},{},{},0,0}, // 144 Jackdaw Raker
    {{Volley,Slip,Pierce},{},{},0,0}, // 145 Quill Crow
    {{Grasp,Cinders,Shards},{},{},0,0}, // 146 Birch Spirit
    {{Pounce,Bite,Slip},{},{},0,0}, // 147 Bog Fly
    {{Slip,Slash,Grasp},{},{},0,0}, // 148 Marl Mole
    {{Hex,Sigils,Fog},{},{},0,0}, // 149 Marl Spinner
    {{Crush,Dive,Flail},{},{},0,0}, // 150 Clayback
    {{Pierce,Howl,Rush},{},{},0,0}, // 151 Flag Crane
    {{VolleyFire,Lance,Hail},{},{},0,0}, // 152 Dust Seraph
    {{Fog,Hex},{},{},0,0}, // 153 Hill Owl
    {{Brace,Cinders,Slash,Wheel},{},{},0,0}, // 154 Gilt Beetle
    {{Pierce,Flame,Rush},{},{},0,0}, // 155 Gilt Wasp
    {{Rush,Flail,Cinders,Maelstrom},{},{},0,0}, // 156 Sunsteel Mantis
    {{Howl,Hail,Lance},{},{},0,0}, // 157 Arcade Hart
    {{Pounce,Grasp,Talons},{},{},0,0}, // 158 Reed Locust
    {{Fog,Grasp,Slip},{},{},0,0}, // 159 Brass Rat
    {{Hex,Arrow},{},{},0,0}, // 160 West Reflection
    {{Lance,Hex},{},{},0,0}, // 161 East Reflection
    {{Shards,Hex},{},{},0,0}, // 162 North Reflection
    {{Hex,Pierce},{},{},0,0}, // 163 Choir Singer
    {{Fog,Hex},{},{},0,0}, // 164 Choir Soloist
    {{Sunder,Slash},{},{},0,0}, // 165 Choir Bass
    {{Slash,Rush,Pierce},{},{},0,0}, // 166 Lantern Scout
    {{Rush,Backcut,Dive},{},{},0,0}, // 167 Lantern Captain
    {{Dive,Slash,Lance},{},{},0,0}, // 168 Glass Double
    {{Sigils,Lance},{},{},0,0}, // 169 Pell the Younger
    {{Flame,Wingbeat},{},{},0,0}, // 170 Rainwing
    {{Howl,Rush,Rush,Bite,Rime},{},{},0,0}, // 171 Snowfang
    {{Bite,Rush},{},{},0,0}, // 172 Slate Wolf
    {{Pounce,Bite},{},{},0,0}, // 173 Snow Wolf
    {{Sunder,Sunder,Flame,Crush},{},{},0,0}, // 174 Olav the Mill Ox
    {{Fog,Talons,Rush,Dive},{},{},0,0}, // 175 Pitch Larva
    {{Slip,Volley,Slash},{},{},0,0}, // 176 Sun Keeper
    {{Slash,Slip,Hallow},{},{},0,0}, // 177 Moon Keeper
    {{Ashfall,Hex},{},{},0,0}, // 178 Veil Moth
    {{Lance,Hail},{},{},0,0}, // 179 Gloaming Moth
    {{Brace,Backcut,Slash,Pierce,Hallow,Wheel},{},{},0,0}, // 180 Cairn Beetle
    {{Hex,Slip,Uppercut,Sigils,Lance},{},{},0,0}, // 181 Amberwing
    {{Brace,Slip,Rush,Slash,Backcut},{},{},0,0}, // 182 Hookquill
    {{Brace,Sunder,Uppercut,Crush,Wheel},{},{},0,0}, // 183 Rookbreaker
    {{Slip,Talons,Hex,Flail,Sigils},{},{},0,0}, // 184 Salt Shade
    {{Draw,Slip,Slash,Backcut,Wheel},{},{},0,0}, // 185 Mossblade
    {{Lance,Hex,Pierce,Slip,Shards},{},{},0,0}, // 186 Glass Owl
    {{Arrow,Slash,Backcut,Rush,Draw},{},{},0,0}, // 187 Ore Gnawer
    {{Sunder,Crush,Wheel,Hammerfall,Ashfall},{},{},0,0}, // 188 Gilt Calf
    {{Brace,Crush,Howl,Rush,Sunder},{},{},0,0}, // 189 Humming Scale
    {{Brace,Rush,Crush,Sunder,Lightning,Wheel},{},{},0,0}, // 190 Stormplate Nymph
    {{Brace,Rush,Crush,Uppercut,Wheel,Kick},{},{},0,0}, // 191 Cloud Ram
    {{Sigils,Hex,Pierce,Slip,Lance,Shards},{},{},0,0}, // 192 Prism Owl
};
constexpr int castSize=sizeof patterns / sizeof *patterns;
#ifdef CUBE_SERVER
// Read-only inspection in the offline server survey. This is never put on the wire.
struct Sample {
    Move move=Wait;
    int elapsed=0,wind=0;
    long long focus=0;
    int idleMs=0;
    int rest=0;
};
bool sample(const Creature &,Sample &);
bool edgeSweep(int &paths,int &contacts,int &airborne);
#endif

static_assert(castSize==CastCount);
constexpr int stages(int id) {
    return id<0 || id>=castSize || patterns[id].open[0]==Wait ? 0 :
        patterns[id].finalCut ? 3 : patterns[id].threshold ? 2 : 1;
}
constexpr const Move *sequence(int id,int phase) {
    return phase==3?patterns[id].last:phase==2?patterns[id].late:patterns[id].open;
}
inline Move instruction(int id,int phase,unsigned step) {
    const Move *moves=sequence(id,phase);
    unsigned n=0;
    while(n<8 && moves[n]!=Wait)++n;
    return n?moves[step%n]:Wait;
}
inline int boundary(int id,int phase) {
    return phase==1?patterns[id].threshold:phase==2?patterns[id].finalCut:0;
}
struct Gauge {int total,left;float fill;};
inline Gauge health(int id,float hp,float full) {
    if(id<0 || id>=Count || !(hp>0) || !(full>0))return {};
    const int total=stages(id);
    float high=full;
    for(int current=1;current<=total;++current) {
        const float low=full*boundary(id,current)*.01f;
        if(hp>low+.001f || current==total) {
            const float fill=(hp-low)/(high-low);
            return {total,1+total-current,fill<0?0:fill>1?1:fill};
        }
        high=low;
    }
    return {};
}
inline bool ambush(int id) {
    switch(id) {
    case 34:case 41:case 43:case 48:case 56:case 58:case 62:case 73:case 80:
    case 88:case 89:case 92:case 106:case 108:case 114:case 117:case 143:case 148:
    case 159:case 180:case 181:case 182:case 183:case 184:case 185:
    case 186:case 187:case 188:case 189:return true;
    default:return false;
    }
}
inline bool elusive(int id) {
    switch(id) {
    case 4:case 6:case 23:case 27:case 29:case 36:case 41:case 56:case 62:
    case 70:case 79:case 92:case 106:case 125:case 126:case 127:case 143:
    case 145:case 147:case 148:case 159:case 166:case 167:case 176:
    case 181:case 182:case 184:case 185:case 186:case 187:return true;
    default:return false;
    }
}
inline bool arrow(Move m) {return m==Arrow || m==Draw || m==Volley || m==VolleyFire;}
inline bool travel(Move m) {return m==Rush || m==Dive || m==Pounce || m==Rampage;}
inline bool spell(Move m) {
    switch(m) {
    case Hex:case Fog:case Torrent:case Rime:case Halo:case Inward:case Bell:case Choir:
    case Flame:case Eclipse:case Hammerfall:case Hail:case Lightning:case Lance:
    case Sigils:case Cinders:case Ashfall:case Shards:case Rain:case Siphon:return true;
    default:return false;
    }
}
inline bool allotted(int id,int stage) {
    switch(id) {
    case 163:case 164:case 165:return stage==1 || stage==2;
    case 166:case 167:case 170:case 172:case 173:case 175:case 176:return stage==1;
    default:return stage==2;
    }
}
}
