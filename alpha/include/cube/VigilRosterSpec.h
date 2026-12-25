#pragma once
#include "cube/VigilRoster.h"

// Wire identity is a district and post. Several species have local forms,
// relatives or projections that share a gait but have their own attack set.
namespace cube::vigil::atelier {
enum class Form : unsigned char {
    Frostwolf, OldRoot, Marrowbinder, Orra, Briarback, Wyvern, Hound, Lizard,
    Serpent, Mimic, Cage, Rat, Raven, Lycan, Crab, Basilisk, Slug, Grub, Accursed,
    Wheel, Boulder, Worm, Orb, Beast, Centipede, Palm, Rock, Wolf, Birch, Fly,
    Locust, Butterfly, Toad, Plume, Spider, Lynx, Gryphon, Mammoth, Mantis,
    Beetle, Owl, Ram, Salamander, Crane, Wasp, Pangolin, Boar, Eel, Mole, Bat,
    Stag, Porcupine, Moth
};
enum class Dye : unsigned char {
    Iron, Frost, Wood, Crystal, Blood, Ash, Bone, Flame, Deep, Coal, Moon, Steel, Stone, Sun,
    Leather, Abyss, Rust, Fang
};
struct ActorSpec {
    const char *name;
    Role style;
    float scale,health,power,armor;
    Form form;
    Dye dye;
};
inline constexpr ActorSpec castList[CastCount]={
    {"Saffron Maw",Role::Beast,2.68f,298,14,0.95f,Form::Toad,Dye::Sun}, // 0
    {},
    {"Tundra Maw",Role::Maul,2.39f,330,14,1.18f,Form::Frostwolf,Dye::Frost}, // 2
    {"Orchard Blight",Role::Beast,4.94f,366,14,0.95f,Form::OldRoot,Dye::Wood}, // 3
    {"Mirrorweaver",Role::Mage,1.63f,290,14,0.81f,Form::Spider,Dye::Crystal}, // 4
    {"The Drowned Choir",Role::Mage,1.44f,332,15,0.81f,Form::Toad,Dye::Blood}, // 5
    {"Lantern Hunters",Role::Blade,1.40f,385,15,1.03f,Form::Lynx,Dye::Ash}, // 6
    {"Marrowbinder",Role::Maul,4.27f,303,15,1.18f,Form::Marrowbinder,Dye::Bone}, // 7
    {"Furnace Toad",Role::Maul,2.86f,381,15,1.18f,Form::Toad,Dye::Flame}, // 8
    {"Vey the Frostwing",Role::Blade,1.98f,399,15,1.03f,Form::Gryphon,Dye::Frost}, // 9
    {"Orra the Star Eel",Role::Mage,2.98f,374,16,0.81f,Form::Orra,Dye::Deep}, // 10
    {},
    {"Brann the Kilnback",Role::Maul,3.76f,385,16,1.18f,Form::Mammoth,Dye::Coal}, // 12
    {"Ribbonblade",Role::Blade,2.12f,396,16,1.03f,Form::Mantis,Dye::Moon}, // 13
    {"Stormplate",Role::Guard,2.28f,430,16,1.25f,Form::Beetle,Dye::Steel}, // 14
    {"Tovin the Elder",Role::Blade,1.82f,415,17,1.03f,Form::Owl,Dye::Coal}, // 15
    {"Briarback",Role::Beast,2.89f,409,17,0.95f,Form::Briarback,Dye::Moon}, // 16
    {"Chimehorn",Role::Pike,2.07f,439,17,0.95f,Form::Ram,Dye::Steel}, // 17
    {"Cragwing",Role::Beast,4.87f,399,17,0.95f,Form::Wyvern,Dye::Stone}, // 18
    {"Elder Plume",Role::Beast,3.33f,462,17,0.95f,Form::Plume,Dye::Sun}, // 19
    {"Coalheart",Role::Blade,1.91f,491,18,1.03f,Form::Salamander,Dye::Coal}, // 20
    {},
    {"Icebound Trapper",Role::Guard,1.38f,320,18,1.25f,Form::Lynx,Dye::Leather}, // 22
    {"Sella the Reaper",Role::Pike,1.67f,445,18,0.95f,Form::Crane,Dye::Ash}, // 23
    {},
    {"Magma Moth",Role::Beast,2.88f,430,19,0.95f,Form::Moth,Dye::Flame}, // 25
    {},
    {"Sunlance",Role::Blade,1.45f,387,19,1.03f,Form::Wasp,Dye::Sun}, // 27
    {"Nightfin",Role::Beast,4.72f,513,19,0.95f,Form::Wyvern,Dye::Abyss}, // 28
    {"Dialback the Rover",Role::Blade,2.28f,484,19,1.03f,Form::Pangolin,Dye::Blood}, // 29
    {},
    {},
    {"Barrow Mole",Role::Pike,.89f,79,11,0.95f,Form::Mole,Dye::Ash}, // 32
    {"Dustquill",Role::Archer,.78f,70,11,0.95f,Form::Porcupine,Dye::Iron}, // 33
    {"Rib Hound",Role::Beast,0.59f,57,10,0.95f,Form::Hound,Dye::Coal}, // 34
    {"Quartz Snapper",Role::Beast,1.64f,101,12,0.95f,Form::Lizard,Dye::Crystal}, // 35
    {"Windfall Stag",Role::Blade,.96f,118,11,1.03f,Form::Stag,Dye::Leather}, // 36
    {"Rust Beetle",Role::Guard,.96f,96,11,1.25f,Form::Beetle,Dye::Iron}, // 37
    {"Barbtusk",Role::Pike,1.08f,80,11,0.95f,Form::Boar,Dye::Iron}, // 38
    {"Rust Ram",Role::Maul,1.19f,115,11,1.18f,Form::Ram,Dye::Rust}, // 39
    {"Lamp Moth",Role::Mage,.85f,71,11,0.81f,Form::Moth,Dye::Sun}, // 40
    {"Coin Snatcher",Role::Shade,.61f,60,9,0.81f,Form::Rat,Dye::Coal}, // 41
    {"Copper Wasp",Role::Archer,.84f,71,11,0.95f,Form::Wasp,Dye::Leather}, // 42
    {"Tar Coil",Role::Beast,1.98f,116,13,0.95f,Form::Serpent,Dye::Abyss}, // 43
    {"Rook Pangolin",Role::Guard,1.11f,107,11,1.25f,Form::Pangolin,Dye::Blood}, // 44
    {"Scarlethook",Role::Pike,1.15f,89,11,0.95f,Form::Crane,Dye::Blood}, // 45
    {"Courtyard Gryphon",Role::Maul,1.53f,144,12,1.18f,Form::Gryphon,Dye::Steel}, // 46
    {"Tower Drake",Role::Beast,2.39f,121,14,0.95f,Form::Wyvern,Dye::Stone}, // 47
    {"Treasure Maw",Role::Beast,1.59f,99,12,0.95f,Form::Mimic,Dye::Rust}, // 48
    {"Vault Bat",Role::Blade,.93f,89,11,1.03f,Form::Bat,Dye::Coal}, // 49
    {"Orchard Stag",Role::Pike,.98f,80,11,0.95f,Form::Stag,Dye::Wood}, // 50
    {"Apple Sawfly",Role::Blade,.91f,87,11,1.03f,Form::Mantis,Dye::Rust}, // 51
    {"Windfall Boar",Role::Maul,1.15f,114,11,1.18f,Form::Boar,Dye::Ash}, // 52
    {"Redwick",Role::Blade,.86f,84,11,1.03f,Form::Salamander,Dye::Rust}, // 53
    {"Cider Owl",Role::Mage,1.12f,86,12,0.81f,Form::Owl,Dye::Blood}, // 54
    {"Barrel Beetle",Role::Maul,1.48f,142,12,1.18f,Form::Beetle,Dye::Leather}, // 55
    {"Shingle Mole",Role::Shade,.63f,52,8,0.81f,Form::Mole,Dye::Ash}, // 56
    {"Crate Crawler",Role::Beast,1.15f,81,11,0.95f,Form::Cage,Dye::Iron}, // 57
    {"Grain Rat",Role::Beast,0.42f,50,10,0.95f,Form::Rat,Dye::Ash}, // 58
    {"Cellar Rat",Role::Beast,1.36f,89,12,0.95f,Form::Rat,Dye::Rust}, // 59
    {"Ice Prowler",Role::Blade,1.28f,101,12,1.03f,Form::Lynx,Dye::Frost}, // 60
    {"Kiln Calf",Role::Maul,2.18f,170,14,1.18f,Form::Mammoth,Dye::Coal}, // 61
    {"Jackdaw",Role::Shade,1.11f,68,9,0.81f,Form::Raven,Dye::Coal}, // 62
    {"Jackdaw Caller",Role::Mage,1.19f,78,12,0.81f,Form::Raven,Dye::Ash}, // 63
    {"Moon Prowler",Role::Beast,1.34f,89,12,0.95f,Form::Lycan,Dye::Rust}, // 64
    {"Timber Tusk",Role::Maul,1.19f,124,12,1.18f,Form::Boar,Dye::Leather}, // 65
    {"Stoneclaw",Role::Beast,1.52f,96,12,0.95f,Form::Crab,Dye::Rust}, // 66
    {"Pebbleclaw",Role::Beast,0.46f,51,10,0.95f,Form::Crab,Dye::Wood}, // 67
    {"Reed Beetle",Role::Guard,1.01f,102,11,1.25f,Form::Beetle,Dye::Steel}, // 68
    {"Redthread",Role::Pike,1.30f,133,13,1.18f,Form::Stag,Dye::Iron}, // 69
    {"Sedge Mantis",Role::Blade,.86f,85,11,1.03f,Form::Mantis,Dye::Fang}, // 70
    {"Sootscale",Role::Guard,1.29f,148,12,1.25f,Form::Pangolin,Dye::Coal}, // 71
    {"Reed Toad",Role::Beast,.95f,82,11,0.95f,Form::Toad,Dye::Fang}, // 72
    {"Bounding Goat",Role::Beast,1.09f,79,11,0.95f,Form::Ram,Dye::Fang}, // 73
    {"Mire Heron",Role::Mage,1.06f,71,11,0.81f,Form::Crane,Dye::Rust}, // 74
    {"Old Ram",Role::Maul,2.09f,170,14,1.18f,Form::Ram,Dye::Wood}, // 75
    {"Bog Basilisk",Role::Beast,0.69f,61,10,0.95f,Form::Basilisk,Dye::Fang}, // 76
    {"Muck Slug",Role::Beast,0.47f,52,10,0.95f,Form::Slug,Dye::Wood}, // 77
    {"Mirrorling",Role::Mage,.91f,69,11,0.81f,Form::Spider,Dye::Crystal}, // 78
    {"Tide Eel",Role::Blade,1.04f,88,11,1.03f,Form::Eel,Dye::Ash}, // 79
    {"Nest Bat",Role::Shade,.82f,63,9,0.81f,Form::Bat,Dye::Wood}, // 80
    {"Salt Grub",Role::Beast,0.99f,74,11,0.95f,Form::Grub,Dye::Bone}, // 81
    {"Abbey Mammoth",Role::Maul,3.57f,170,16,1.18f,Form::Mammoth,Dye::Rust}, // 82
    {"Bell Crab",Role::Guard,1.27f,118,12,1.25f,Form::Crab,Dye::Steel}, // 83
    {"Chapel Ram",Role::Maul,1.33f,127,12,1.18f,Form::Ram,Dye::Iron}, // 84
    {"Tide Singer",Role::Mage,.92f,71,11,0.81f,Form::Toad,Dye::Deep}, // 85
    {"Slate Prowler",Role::Blade,1.02f,119,11,1.03f,Form::Lynx,Dye::Coal}, // 86
    {"Pearl Grub",Role::Mage,1.06f,70,11,0.81f,Form::Grub,Dye::Deep}, // 87
    {"Ceiling Maw",Role::Beast,1.77f,107,13,0.95f,Form::Accursed,Dye::Coal}, // 88
    {"Brine Slime",Role::Beast,0.63f,58,10,0.95f,Form::Slug,Dye::Deep}, // 89
    {"Chalk Rattler",Role::Blade,.88f,83,11,1.03f,Form::Salamander,Dye::Bone}, // 90
    {"Bonequill",Role::Archer,.84f,72,11,0.95f,Form::Porcupine,Dye::Bone}, // 91
    {"Hookwing",Role::Shade,.82f,62,9,0.81f,Form::Bat,Dye::Ash}, // 92
    {"Marrow Beetle",Role::Guard,1.13f,106,11,1.25f,Form::Beetle,Dye::Rust}, // 93
    {"Crimson Shears",Role::Blade,1.12f,99,12,1.03f,Form::Mantis,Dye::Blood}, // 94
    {"Rolling Ribs",Role::Beast,0.91f,70,11,0.95f,Form::Wheel,Dye::Bone}, // 95
    {"Skull Avalanche",Role::Beast,1.89f,112,13,0.95f,Form::Boulder,Dye::Bone}, // 96
    {"Kiln Newt",Role::Mage,1.27f,86,12,0.81f,Form::Salamander,Dye::Rust}, // 97
    {"Flint Ram",Role::Mage,1.03f,69,11,0.81f,Form::Ram,Dye::Flame}, // 98
    {"Crucible Worm",Role::Beast,3.61f,121,16,0.95f,Form::Worm,Dye::Rust}, // 99
    {"Coal Spark",Role::Mage,0.67f,55,10,0.81f,Form::Orb,Dye::Flame}, // 100
    {"Soot Tusk",Role::Maul,1.32f,157,12,1.18f,Form::Boar,Dye::Coal}, // 101
    {"Frostfang",Role::Beast,1.91f,146,13,0.95f,Form::Beast,Dye::Bone}, // 102
    {"Glass Scale",Role::Guard,1.24f,113,12,1.25f,Form::Pangolin,Dye::Frost}, // 103
    {"Glass Mantis",Role::Pike,1.22f,94,12,0.95f,Form::Mantis,Dye::Moon}, // 104
    {"Hearth Moth",Role::Mage,1.24f,89,12,0.81f,Form::Moth,Dye::Steel}, // 105
    {"Rime Mole",Role::Shade,.72f,58,9,0.81f,Form::Mole,Dye::Ash}, // 106
    {"Glass Hound",Role::Beast,0.69f,61,10,0.95f,Form::Hound,Dye::Frost}, // 107
    {"Drain Crawler",Role::Beast,0.94f,72,11,0.95f,Form::Centipede,Dye::Bone}, // 108
    {"Starlit Beetle",Role::Guard,1.18f,112,12,1.25f,Form::Beetle,Dye::Steel}, // 109
    {"Starquill",Role::Archer,1.15f,84,12,0.95f,Form::Porcupine,Dye::Moon}, // 110
    {"Starlit Hart",Role::Pike,1.28f,92,12,0.95f,Form::Stag,Dye::Steel}, // 111
    {"Young Star Eel",Role::Blade,.93f,85,11,1.03f,Form::Eel,Dye::Deep}, // 112
    {"Locksmith Spider",Role::Mage,.96f,71,11,0.81f,Form::Spider,Dye::Coal}, // 113
    {"Sluice Crawler",Role::Beast,.84f,74,11,0.95f,Form::Eel,Dye::Bone}, // 114
    {"Drain Rat",Role::Blade,.72f,81,11,1.03f,Form::Rat,Dye::Ash}, // 115
    {"Copper Gryphon",Role::Pike,1.65f,112,12,0.95f,Form::Gryphon,Dye::Stone}, // 116
    {"Palm Beast",Role::Beast,1.89f,112,13,0.95f,Form::Palm,Dye::Bone}, // 117
    {"Mint Bat",Role::Mage,.95f,75,11,0.81f,Form::Bat,Dye::Ash}, // 118
    {"Sluice Mammoth",Role::Maul,3.53f,170,16,1.18f,Form::Mammoth,Dye::Ash}, // 119
    {"Rook Owl",Role::Mage,1.02f,69,11,0.81f,Form::Owl,Dye::Blood}, // 120
    {"Crescent Lynx",Role::Blade,1.13f,96,11,1.03f,Form::Lynx,Dye::Moon}, // 121
    {"Iron Gryphon",Role::Maul,1.63f,144,12,1.18f,Form::Gryphon,Dye::Iron}, // 122
    {"Golden Crane",Role::Maul,1.75f,151,13,1.18f,Form::Crane,Dye::Sun}, // 123
    {"Cloud Moth",Role::Mage,.94f,71,11,0.81f,Form::Moth,Dye::Ash}, // 124
    {"Wax Spider",Role::Shade,.89f,64,9,0.81f,Form::Spider,Dye::Rust}, // 125
    {"Gemtail",Role::Beast,0.32f,45,10,0.95f,Form::Lizard,Dye::Crystal}, // 126
    {"Cloud Owl",Role::Mage,1.43f,118,12,0.81f,Form::Owl,Dye::Moon}, // 127
    {"Page Wasp",Role::Archer,.92f,72,11,0.95f,Form::Wasp,Dye::Steel}, // 128
    {"Cliff Whelp",Role::Beast,1.32f,91,11,1.03f,Form::Plume,Dye::Rust}, // 129
    {"Chain Viper",Role::Maul,1.47f,141,12,1.18f,Form::Eel,Dye::Iron}, // 130
    {"Viper Piper",Role::Mage,1.14f,78,12,0.81f,Form::Eel,Dye::Sun}, // 131
    {"Shale Skink",Role::Beast,0.66f,60,10,0.95f,Form::Rock,Dye::Stone}, // 132
    {"Kite Beetle",Role::Guard,1.09f,103,11,1.25f,Form::Beetle,Dye::Coal}, // 133
    {"Flint",Role::Maul,1.32f,150,11,1.18f,Form::Ram,Dye::Stone}, // 134
    {"Nightfin Whelp",Role::Beast,2.80f,187,15,1.06f,Form::Wyvern,Dye::Abyss}, // 135
    {"Pinecone",Role::Guard,.98f,100,11,1.25f,Form::Pangolin,Dye::Ash}, // 136
    {"Frostleaf Hart",Role::Pike,1.12f,83,11,0.95f,Form::Stag,Dye::Frost}, // 137
    {"Pine Ember",Role::Mage,.86f,70,11,0.81f,Form::Moth,Dye::Leather}, // 138
    {"Pine Wolf",Role::Beast,0.76f,64,11,0.95f,Form::Wolf,Dye::Ash}, // 139
    {"Alpha Wolf",Role::Beast,1.74f,106,12,0.95f,Form::Wolf,Dye::Frost}, // 140
    {"Mill Boar",Role::Maul,1.56f,143,12,1.18f,Form::Boar,Dye::Leather}, // 141
    {"Timberquill",Role::Archer,1.35f,96,12,0.95f,Form::Porcupine,Dye::Ash}, // 142
    {"Jackdaw Chick",Role::Shade,.78f,60,9,0.81f,Form::Raven,Dye::Ash}, // 143
    {"Jackdaw Raker",Role::Blade,1.11f,97,12,1.03f,Form::Raven,Dye::Iron}, // 144
    {"Quill Crow",Role::Archer,1.09f,81,11,0.95f,Form::Raven,Dye::Steel}, // 145
    {"Birch Spirit",Role::Mage,2.16f,111,13,0.81f,Form::Birch,Dye::Wood}, // 146
    {"Bog Fly",Role::Beast,0.85f,68,11,0.95f,Form::Fly,Dye::Wood}, // 147
    {"Marl Mole",Role::Shade,.79f,59,9,0.81f,Form::Mole,Dye::Coal}, // 148
    {"Marl Spinner",Role::Mage,.88f,66,11,0.81f,Form::Spider,Dye::Deep}, // 149
    {"Clayback",Role::Maul,2.04f,170,13,1.18f,Form::Mammoth,Dye::Wood}, // 150
    {"Flag Crane",Role::Pike,1.13f,85,11,0.95f,Form::Crane,Dye::Rust}, // 151
    {"Dust Seraph",Role::Archer,2.08f,116,14,0.95f,Form::Butterfly,Dye::Sun}, // 152
    {"Hill Owl",Role::Mage,.84f,64,11,0.81f,Form::Owl,Dye::Wood}, // 153
    {"Gilt Beetle",Role::Guard,1.24f,111,12,1.25f,Form::Beetle,Dye::Coal}, // 154
    {"Gilt Wasp",Role::Pike,1.21f,92,12,0.95f,Form::Wasp,Dye::Ash}, // 155
    {"Sunsteel Mantis",Role::Blade,1.52f,145,12,1.03f,Form::Mantis,Dye::Sun}, // 156
    {"Arcade Hart",Role::Mage,3.14f,111,16,0.81f,Form::Stag,Dye::Ash}, // 157
    {"Reed Locust",Role::Beast,1.05f,76,11,0.95f,Form::Locust,Dye::Steel}, // 158
    {"Brass Rat",Role::Shade,.64f,55,9,0.81f,Form::Rat,Dye::Rust}, // 159
    {"West Reflection",Role::Mage,1.63f,56,13,0.81f,Form::Spider,Dye::Frost}, // 160
    {"East Reflection",Role::Mage,1.63f,56,13,0.81f,Form::Spider,Dye::Frost}, // 161
    {"North Reflection",Role::Mage,1.63f,56,13,0.81f,Form::Spider,Dye::Frost}, // 162
    {"Choir Singer",Role::Mage,.94f,83,13,0.81f,Form::Toad,Dye::Blood}, // 163
    {"Choir Soloist",Role::Mage,1.09f,92,13,0.81f,Form::Toad,Dye::Ash}, // 164
    {"Choir Bass",Role::Maul,1.21f,115,13,1.18f,Form::Toad,Dye::Rust}, // 165
    {"Lantern Scout",Role::Blade,1.21f,119,13,1.03f,Form::Lynx,Dye::Ash}, // 166
    {"Lantern Captain",Role::Blade,1.37f,131,13,1.03f,Form::Lynx,Dye::Blood}, // 167
    {"Glass Double",Role::Blade,1.98f,116,13,1.03f,Form::Gryphon,Dye::Deep}, // 168
    {"Pell the Younger",Role::Mage,1.14f,159,13,0.81f,Form::Owl,Dye::Moon}, // 169
    {"Rainwing",Role::Beast,3.14f,256,13,0.95f,Form::Wyvern,Dye::Coal}, // 170
    {"Snowfang",Role::Beast,2.18f,245,13,0.95f,Form::Wolf,Dye::Steel}, // 171
    {"Slate Wolf",Role::Beast,0.76f,74,13,0.95f,Form::Wolf,Dye::Ash}, // 172
    {"Snow Wolf",Role::Beast,0.77f,74,13,0.95f,Form::Wolf,Dye::Frost}, // 173
    {"Olav the Mill Ox",Role::Maul,2.72f,242,13,1.18f,Form::Boar,Dye::Leather}, // 174
    {"Pitch Larva",Role::Beast,2.67f,213,13,0.95f,Form::Moth,Dye::Rust}, // 175
    {"Sun Keeper",Role::Blade,1.12f,117,13,1.03f,Form::Mantis,Dye::Moon}, // 176
    {"Moon Keeper",Role::Blade,1.12f,119,13,1.03f,Form::Mantis,Dye::Steel}, // 177
    {"Veil Moth",Role::Archer,1.96f,92,13,0.95f,Form::Butterfly,Dye::Rust}, // 178
    {"Gloaming Moth",Role::Archer,1.83f,92,13,0.95f,Form::Butterfly,Dye::Leather}, // 179
    {"Cairn Beetle",Role::Guard,1.09f,119,13,1.08f,Form::Beetle,Dye::Crystal}, // 180
    {"Amberwing",Role::Mage,1.04f,94,13,1.08f,Form::Moth,Dye::Sun}, // 181
    {"Hookquill",Role::Blade,1.03f,112,13,1.08f,Form::Porcupine,Dye::Blood}, // 182
    {"Rookbreaker",Role::Maul,1.19f,140,13,1.08f,Form::Boar,Dye::Blood}, // 183
    {"Salt Shade",Role::Shade,.96f,101,13,1.08f,Form::Bat,Dye::Blood}, // 184
    {"Mossblade",Role::Blade,1.06f,116,13,1.08f,Form::Mantis,Dye::Blood}, // 185
    {"Glass Owl",Role::Mage,1.04f,94,13,1.08f,Form::Owl,Dye::Blood}, // 186
    {"Ore Gnawer",Role::Blade,1.01f,120,13,1.08f,Form::Mole,Dye::Blood}, // 187
    {"Gilt Calf",Role::Maul,1.32f,141,13,1.08f,Form::Mammoth,Dye::Blood}, // 188
    {"Humming Scale",Role::Guard,1.15f,127,13,1.08f,Form::Pangolin,Dye::Blood}, // 189
    {"Stormplate Nymph",Role::Guard,1.78f,183,15,1.29f,Form::Beetle,Dye::Rust}, // 190
    {"Cloud Ram",Role::Maul,1.06f,126,13,1.14f,Form::Ram,Dye::Coal}, // 191
    {"Prism Owl",Role::Mage,.96f,78,12,0.89f,Form::Owl,Dye::Moon}, // 192
};
constexpr bool crawler(Form f) {
    switch(f) {
    case Form::OldRoot: case Form::Marrowbinder: case Form::Orra: case Form::Birch:
    case Form::Serpent: case Form::Mimic: case Form::Cage: case Form::Wheel: case Form::Boulder:
    case Form::Grub: case Form::Worm: case Form::Orb: case Form::Butterfly: return false;
    default:return true;
    }
}
constexpr bool winged(Form f) {
    switch(f) {
    case Form::Wyvern: case Form::Plume: case Form::Briarback: case Form::Gryphon:
    case Form::Raven: case Form::Owl: case Form::Crane: case Form::Bat:
    case Form::Moth: case Form::Wasp: case Form::Fly: case Form::Butterfly:
    case Form::Locust: case Form::Mantis:return true;
    default:return false;
    }
}
constexpr bool longTail(Form f) {
    switch(f) {
    case Form::Wyvern: case Form::Plume: case Form::Briarback: case Form::Gryphon:
    case Form::Wolf: case Form::Hound: case Form::Rat: case Form::Beast:
    case Form::Orra: case Form::Basilisk: case Form::Lizard: case Form::Salamander:
    case Form::Eel: case Form::Pangolin: case Form::Wasp:return true;
    default:return false;
    }
}
constexpr bool hasLegs(Form f) {
    switch(f) {
    case Form::Orra: case Form::Marrowbinder: case Form::Boulder: case Form::Wheel:
    case Form::Slug: case Form::Grub: case Form::Worm: case Form::Butterfly:
    case Form::Orb: case Form::Cage: case Form::Birch: case Form::Eel:
    case Form::Serpent: case Form::Bat:return false;
    default: return true;
    }
}
constexpr bool hasHands(Form f) {
    switch(f) {
    case Form::Boulder: case Form::Wheel: case Form::Orb: case Form::Butterfly:
    case Form::Cage: case Form::Slug: case Form::Worm: case Form::Serpent:
    case Form::Orra: case Form::Eel: case Form::Bat: case Form::Raven:
    case Form::Owl: case Form::Crane:return false;
    default: return true;
    }
}
}
