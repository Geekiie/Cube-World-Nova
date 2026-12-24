#pragma once
#include "cube/VigilCombat.h"
#include "cube/VigilRoster.h"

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
float frame(MotionTrack &,const void *owner,unsigned long long now,int milliseconds,
            int stage,Move move,int wire,Rhythm span);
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
    {{Pierce,Wheel,Crush,Slash,Backcut,Rush,Crush},{Talons,Bite,Dive,Tail,Crush,Wheel,Pounce},{},52,0}, // 0 Iudex Gundyr
    {},
    {{Slash,Backcut,Crush,Rush,Wheel},{Rush,Rush,Rush,Torrent,Rime,Wheel,Bite},{},56,0}, // 2 Vordt
    {{Crush,Wheel,Sunder,Kick,Rampage},{Grasp,Fog,Sunder,Talons,Wheel,Crush},{},71,0}, // 3 Greatwood
    {{Hex,Shards,Pierce,Blink,Sigils,Lance},{Blink,Shards,Hex,Hail,Pierce,Sigils,Blink},{},54,0}, // 4 Crystal Sage
    {{Hex,Arrow,Fog,Halo,Sigils},{Choir,Hex,Grasp,Eclipse,Fog,Inward},{},62,0}, // 5 Deacons
    {{Slash,Backcut,Rush,Pierce,Dive,Slip},{Rush,Cinders,Slash,Dive,Backcut,Wheel,Cinders},{},51,0}, // 6 Abyss Watchers
    {{Crush,Hook,Fog,Sunder},{Talons,Crush,Fog,Sunder,Hook},{Fog,Wheel,Crush,Talons,Eclipse},67,34}, // 7 High Lord Wolnir
    {{Hammerfall,Wheel,Crush,Flame,Ashfall,Coin},{Ashfall,Eclipse,Sunder,Crush},{},22,0}, // 8 Old Demon King
    {{Dive,Slash,Backcut,Pierce,Wheel,Backcut},{Sigils,Dive,Backcut,Lance,Slash,Pierce,Wheel},{},56,0}, // 9 Pontiff Sulyvahn
    {{Hex,Hail,Wheel,Lance,Blink},{Hail,Cinders,Blink,Grasp,Hex,Lance,Rain},{},61,0}, // 10 Aldrich
    {},
    {{Crush,Kick,Wheel,Sunder,Hook},{Howl,Cinders,Rush,Crush,Hammerfall,Wheel},{},52,0}, // 12 Yhorm
    {{Slash,Grasp,Backcut,Wheel,Hook,Cinders},{Maelstrom,Slash,Wheel,Backcut,Maelstrom,Seams},{},53,0}, // 13 Dancer
    {{Brace,Rush,Wheel,Crush,Kick},{Lightning,Wheel,Brace,Sunder,Rush,Lance},{},58,0}, // 14 Dragonslayer
    {{Blink,Slash,Cinders,Pierce,Blink,Sunder},{Sigils,Blink,Backcut,Lance,Dive,Slash,Cinders},{},56,0}, // 15 Lorian
    {{Hook,Fog,Wheel,Grasp},{Rush,Tail,Bite,Pounce,Dive,Rush},{},61,0}, // 16 Oceiros
    {{Pierce,Wheel,Uppercut,Slash,Dive,Kick},{Rush,Kick,Wheel,Uppercut,Backcut,Pierce,Rush},{},55,0}, // 17 Champion Gundyr
    {{Flame,Bite,Tail,Sunder,Wingbeat,Flame},{},{},0,0}, // 18 Ancient Wyvern
    {{Dive,Flame,Lightning,Bite,Wingbeat,Pierce},{Rush,Pierce,Uppercut,Lance,Lightning,Wheel,Kick},{},54,0}, // 19 Nameless King
    {{Slash,Pierce,Sigils,Lance,Slip,Flame,Wheel,Cinders},{Eclipse,Dive,Slash,Backcut,Uppercut,Crush,Lightning},{},50,0}, // 20 Soul of Cinder
    {},
    {{Brace,Pierce,Slash,Slip,Kick},{Rush,Wheel,Pierce,Rime,Slash},{},60,0}, // 22 Gravetender
    {{Hook,Rime,Blink,Grasp,Wheel},{Rime,Slip,Hallow,Hook,Shards},{Dive,Cinders,Blink,Hook,Inward,Maelstrom},67,34}, // 23 Sister Friede
    {},
    {{Talons,Rush,Bite,Fog,Flame},{Dive,Flame,Ashfall,Lance,Cinders,Talons,Wingbeat},{},51,0}, // 25 Demon Prince
    {},
    {{Pierce,Slip,Arrow,Seams,Slash},{Sigils,Seams,Slash,Backcut,Draw,Slip},{},52,0}, // 27 Halflight
    {{Bite,Talons,Rush,Tail,Flame,Wingbeat},{Lance,Talons,Dive,Flame,Eclipse,Sigils},{},53,0}, // 28 Darkeater Midir
    {{Rush,Dive,Slash,Uppercut,Bite,Flail},{Slash,VolleyFire,Wingbeat,Wheel,Backcut,Pierce},{Ashfall,Lightning,Dive,Maelstrom,VolleyFire,Wingbeat},66,34}, // 29 Slave Knight Gael
    {},
    {},
    {{Pierce,Slash,Rush},{},{},0,0}, // 32 Grave Warden
    {{Arrow,Draw,Slip},{},{},0,0}, // 33 Crossbow Hollow
    {{Bite,Pounce,Bite},{},{},0,0}, // 34 Starved Hound
    {{Sunder,Tail,Rampage,Shards},{},{},0,0}, // 35 Ravenous Crystal Lizard
    {{Slip,Slash,Pierce,Backcut,Wheel},{},{},0,0}, // 36 Sword Master
    {{Brace,Slash,Backcut},{},{},0,0}, // 37 Hollow Soldier
    {{Pierce,Rush,Pierce},{},{},0,0}, // 38 Hollow Spearman
    {{Crush,Wheel,Sunder},{},{},0,0}, // 39 Great Axe Hollow
    {{Howl,Hex,Arrow},{},{},0,0}, // 40 Lantern Hollow
    {{Slip,Slash,Backcut,Slip},{},{},0,0}, // 41 Hollow Thief
    {{Draw,Arrow,Arrow},{},{},0,0}, // 42 Longbow Hollow
    {{Slash,Backcut},{Talons,Wheel,Bite,Dive},{},68,0}, // 43 Pus of Man
    {{Brace,Rush,Slash,Kick,Pierce},{},{},0,0}, // 44 Lothric Knight
    {{Pierce,Brace,Rush,Wheel},{},{},0,0}, // 45 Lothric Spear
    {{Wheel,Maelstrom,Lightning,Crush},{},{},0,0}, // 46 Winged Knight
    {{Flame,Wingbeat,Cinders},{},{},0,0}, // 47 High Wall Wyvern
    {{Grasp,Kick,Pounce,Bite},{},{},0,0}, // 48 Mimic
    {{Grasp,Slash,Backcut,Pierce},{},{},0,0}, // 49 Darkwraith
    {{Pierce,Hook,Rush},{},{},0,0}, // 50 Peasant Fork
    {{Wheel,Slash,Crush},{},{},0,0}, // 51 Peasant Saw
    {{Sunder,Crush,Kick},{},{},0,0}, // 52 Peasant Cauldron
    {{Cinders,Slash,Rush},{},{},0,0}, // 53 Torch Hollow
    {{Hallow,Fog,Grasp,Wheel},{},{},0,0}, // 54 Evangelist
    {{Rampage,Sunder,Crush},{},{},0,0}, // 55 Hollow Manservant
    {{Pounce,Flail,Slip},{},{},0,0}, // 56 Thrall
    {{Rampage,Talons,Wheel},{},{},0,0}, // 57 Caged Hollow
    {{Bite,Rush},{},{},0,0}, // 58 Rat
    {{Rush,Bite,Pounce},{},{},0,0}, // 59 Giant Rat
    {{Rush,Slash,Rime,Backcut},{},{},0,0}, // 60 Outrider Knight
    {{Flame,Sunder,Wingbeat},{},{},0,0}, // 61 Flame Demon
    {{Slash,Slip},{Dive,Flail,Talons},{},63,0}, // 62 Corvian
    {{Fog,Hex,Slip},{},{},0,0}, // 63 Corvian Storyteller
    {{Pounce,Grasp,Bite},{},{},0,0}, // 64 Lycanthrope
    {{Dive,Grasp,Sunder},{},{},0,0}, // 65 Crucifix Hollow
    {{Talons,Torrent,Crush},{},{},0,0}, // 66 Great Crab
    {{Talons,Bite},{},{},0,0}, // 67 Small Crab
    {{Brace,Slash,Kick,Rush},{},{},0,0}, // 68 Farron Follower
    {{Brace,Pierce,Wheel,Rush,Uppercut},{},{},0,0}, // 69 Horace
    {{Flail,Hook,Rush},{},{},0,0}, // 70 Madwoman
    {{Brace,Crush,Uppercut,Wheel},{},{},0,0}, // 71 Black Knight
    {{Pierce,Kick,Slash},{},{},0,0}, // 72 Ghru
    {{Pounce,Grasp,Sunder},{},{},0,0}, // 73 Leaping Ghru
    {{Fog,Sigils,Hex},{},{},0,0}, // 74 Ghru Shaman
    {{Crush,Hammerfall,Shards},{},{},0,0}, // 75 Elder Ghru
    {{Fog,Pounce,Fog},{},{},0,0}, // 76 Basilisk
    {{Bite,Fog},{},{},0,0}, // 77 Rotten Slug
    {{Hex,Lance,Shards},{},{},0,0}, // 78 Sage Adept
    {{Slip,Wheel,Slash,Backcut},{},{},0,0}, // 79 Cathedral Gravekeeper
    {{Grasp,Fog,Slash},{},{},0,0}, // 80 Infested Corpse
    {{Pounce,Bite,Fog},{},{},0,0}, // 81 Corpse Grub
    {{Sunder,Kick,Crush},{},{},0,0}, // 82 Cathedral Giant
    {{Brace,Crush,Pierce,Kick},{},{},0,0}, // 83 Cathedral Knight
    {{Crush,Sunder,Rush},{},{},0,0}, // 84 Great Mace Knight
    {{Hex,Arrow,Fog},{},{},0,0}, // 85 Deep Deacon
    {{Hallow,Cinders,Uppercut,Wheel,Rush},{},{},0,0}, // 86 Sir Vilhelm
    {{Torrent,Hex,Grasp},{},{},0,0}, // 87 Man Grub
    {{Dive,Fog,Bite,Talons},{},{},0,0}, // 88 Deep Accursed
    {{Grasp,Bite},{},{},0,0}, // 89 Slime
    {{Slash,Backcut,Rush},{},{},0,0}, // 90 Carthus Skeleton
    {{Draw,Arrow,Volley},{},{},0,0}, // 91 Skeleton Archer
    {{Slip,Volley,Slash},{},{},0,0}, // 92 Kukri Skeleton
    {{Brace,Slash,Pierce,Backcut},{},{},0,0}, // 93 Carthus Swordsman
    {{Wheel,Rush,Uppercut},{},{},0,0}, // 94 Carthus Warrior
    {{Rampage,Rampage,Wheel},{},{},0,0}, // 95 Skeleton Wheel
    {{Rampage,Sunder,Rampage},{},{},0,0}, // 96 Bone Boulder
    {{Flame,Hex,Ashfall},{},{},0,0}, // 97 Demon Cleric
    {{Hex,Cinders,Flame},{},{},0,0}, // 98 Ghru Pyromancer
    {{Lightning,Sunder,Lance},{},{},0,0}, // 99 Smouldering Worm
    {{Hex,Flame,Hex},{},{},0,0}, // 100 Fire Orb
    {{Crush,Rush,Uppercut},{},{},0,0}, // 101 Black Knight Axe
    {{Rush,Bite,Talons,Tail},{},{},0,0}, // 102 Sulyvahn Beast
    {{Brace,Slash,Rime,Backcut},{},{},0,0}, // 103 Pontiff Knight
    {{Hook,Wheel,Pierce},{},{},0,0}, // 104 Pontiff Scythe
    {{Cinders,Hammerfall,Lance},{},{},0,0}, // 105 Fire Witch
    {{Slip,Slash,Rush},{},{},0,0}, // 106 Irithyll Slave
    {{Bite,Rush,Pounce},{},{},0,0}, // 107 Irithyll Hound
    {{Talons,Wheel,Grasp},{},{},0,0}, // 108 Sewer Centipede
    {{Brace,Lightning,Slash,Rush},{},{},0,0}, // 109 Silver Knight
    {{Draw,Slip,Draw},{},{},0,0}, // 110 Silver Greatbow
    {{Pierce,Lightning,Rush},{},{},0,0}, // 111 Silver Spear
    {{Hex,Slip,Slash},{},{},0,0}, // 112 Aldrich Faithful
    {{Grasp,Fog,Siphon},{},{},0,0}, // 113 Jailer
    {{Bite,Talons,Pounce},{},{},0,0}, // 114 Wretch
    {{Rush,Slash},{},{},0,0}, // 115 Hollow Prisoner
    {{Dive,Pierce,Cinders},{},{},0,0}, // 116 Profaned Gargoyle
    {{Grasp,Sunder,Pounce},{},{},0,0}, // 117 Hand Monstrosity
    {{Sigils,Lance,Hex},{},{},0,0}, // 118 Court Sorcerer
    {{Sunder,Crush,Hook},{},{},0,0}, // 119 Dungeon Giant
    {{Hallow,Hex,Arrow},{},{},0,0}, // 120 Lothric Priest
    {{Uppercut,Crush,Lightning},{},{},0,0}, // 121 Lothric Greatsword
    {{Wheel,Maelstrom,Dive},{},{},0,0}, // 122 Winged Twinaxe
    {{Dive,Lightning,Wheel,Crush},{},{},0,0}, // 123 Ascended Knight
    {{Hex,Shards,Rain},{},{},0,0}, // 124 Grand Scholar
    {{Fog,Slip,Grasp},{},{},0,0}, // 125 Wax Scholar
    {{Slip,Rush,Slip},{},{},0,0}, // 126 Crystal Lizard
    {{Blink,Hex,Lance,Shards},{},{},0,0}, // 127 Archive Sage
    {{Arrow,Slip,Draw},{},{},0,0}, // 128 Archive Hunter
    {{Slash,Grasp,Backcut},{},{},0,0}, // 129 Serpent Man
    {{Hook,Flail,Crush},{},{},0,0}, // 130 Chain Serpent
    {{Howl,Sigils,Hex},{},{},0,0}, // 131 Serpent Summoner
    {{Rampage,Flame,Bite},{},{},0,0}, // 132 Rock Lizard
    {{Brace,Pierce,Lightning,Wheel},{},{},0,0}, // 133 Drakeblood Knight
    {{Brace,Crush,Sunder,Wheel},{},{},0,0}, // 134 Havel
    {{Flame,Talons,Bite,Flame,Wingbeat},{},{},0,0}, // 135 Midir on the bridge
    {{Brace,Slash,Volley},{},{},0,0}, // 136 Follower Axe
    {{Draw,Rush,Pierce},{},{},0,0}, // 137 Follower Javelin
    {{Flame,Cinders,Hex},{},{},0,0}, // 138 Follower Torch
    {{Rush,Pounce,Bite},{},{},0,0}, // 139 Wolf
    {{Howl,Rush,Bite,Rime},{},{},0,0}, // 140 Great Wolf
    {{Crush,Sunder,Rush,Lightning},{},{},0,0}, // 141 Millwood Knight
    {{Draw,Ashfall,Slip},{},{},0,0}, // 142 Millwood Greatbow
    {{Grasp,Slash,Fog},{},{},0,0}, // 143 Corvian Settler
    {{Talons,Dive,Flail},{},{},0,0}, // 144 Corvian Claw
    {{Volley,Slip,Pierce},{},{},0,0}, // 145 Corvian Quill
    {{Grasp,Cinders,Shards},{},{},0,0}, // 146 Tree Woman
    {{Pounce,Bite,Slip},{},{},0,0}, // 147 Rot Fly
    {{Slip,Slash,Grasp},{},{},0,0}, // 148 Murkmen
    {{Hex,Sigils,Fog},{},{},0,0}, // 149 Murkmen Caster
    {{Crush,Dive,Flail},{},{},0,0}, // 150 Harald Legion
    {{Pierce,Howl,Rush},{},{},0,0}, // 151 Lothric War Banner
    {{VolleyFire,Lance,Hail},{},{},0,0}, // 152 Angel
    {{Fog,Hex},{},{},0,0}, // 153 Hollow Pilgrim
    {{Brace,Cinders,Slash,Wheel},{},{},0,0}, // 154 Ringed Knight
    {{Pierce,Flame,Rush},{},{},0,0}, // 155 Ringed Spear
    {{Rush,Flail,Cinders,Maelstrom},{},{},0,0}, // 156 Paired Greatsword
    {{Howl,Hail,Lance},{},{},0,0}, // 157 Judicator
    {{Pounce,Grasp,Talons},{},{},0,0}, // 158 Locust Preacher
    {{Fog,Grasp,Slip},{},{},0,0}, // 159 Hunched Slave
    {{Hex,Arrow},{},{},0,0}, // 160 Sage Reflection West
    {{Lance,Hex},{},{},0,0}, // 161 Sage Reflection East
    {{Shards,Hex},{},{},0,0}, // 162 Sage Reflection North
    {{Hex,Pierce},{},{},0,0}, // 163 Deacon
    {{Fog,Hex},{},{},0,0}, // 164 Tall Deacon
    {{Sunder,Slash},{},{},0,0}, // 165 Heavy Deacon
    {{Slash,Rush,Pierce},{},{},0,0}, // 166 Second Watcher
    {{Rush,Backcut,Dive},{},{},0,0}, // 167 Red-Eyed Watcher
    {{Dive,Slash,Lance},{},{},0,0}, // 168 Pontiff Shade
    {{Sigils,Lance},{},{},0,0}, // 169 Lothric
    {{Flame,Wingbeat},{},{},0,0}, // 170 King of the Storm
    {{Howl,Rush,Rush,Bite,Rime},{},{},0,0}, // 171 Greatwolf
    {{Bite,Rush},{},{},0,0}, // 172 Grey Wolf
    {{Pounce,Bite},{},{},0,0}, // 173 White Wolf
    {{Sunder,Sunder,Flame,Crush},{},{},0,0}, // 174 Father Ariandel
    {{Fog,Talons,Rush,Dive},{},{},0,0}, // 175 Demon in Pain
    {{Slip,Volley,Slash},{},{},0,0}, // 176 Church Guardian
    {{Slash,Slip,Hallow},{},{},0,0}, // 177 Second Guardian
    {{Ashfall,Hex},{},{},0,0}, // 178 Pilgrim Butterfly
    {{Lance,Hail},{},{},0,0}, // 179 Pilgrim Butterfly
    {{Brace,Backcut,Slash,Pierce,Hallow,Wheel},{},{},0,0}, // 180 Holy Knight Hodrick
    {{Hex,Slip,Uppercut,Sigils,Lance},{},{},0,0}, // 181 Yellowfinger Heysel
    {{Brace,Slip,Rush,Slash,Backcut},{},{},0,0}, // 182 Longfinger Kirk
    {{Brace,Sunder,Uppercut,Crush,Wheel},{},{},0,0}, // 183 Knight Slayer Tsorig
    {{Slip,Talons,Hex,Flail,Sigils},{},{},0,0}, // 184 Londor Pale Shade
    {{Draw,Slip,Slash,Backcut,Wheel},{},{},0,0}, // 185 Alva
    {{Lance,Hex,Pierce,Slip,Shards},{},{},0,0}, // 186 Crystal Kriemhild
    {{Arrow,Slash,Backcut,Rush,Draw},{},{},0,0}, // 187 Seeker of the Spurned
    {{Sunder,Crush,Wheel,Hammerfall,Ashfall},{},{},0,0}, // 188 Silver Knight Ledo
    {{Brace,Crush,Howl,Rush,Sunder},{},{},0,0}, // 189 Moaning Knight
    {{Brace,Rush,Crush,Sunder,Lightning,Wheel},{},{},0,0}, // 190 Iron Dragonslayer Armour
    {{Brace,Rush,Crush,Uppercut,Wheel,Kick},{},{},0,0}, // 191 Archive Axeman
    {{Sigils,Hex,Pierce,Slip,Lance,Shards},{},{},0,0}, // 192 Archive Crystal Mage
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
