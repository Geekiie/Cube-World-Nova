#pragma once
#include "cube/VigilRoster.h"

// Shared description of an actor's chassis, clothing and hand-held silhouettes.
// The actor index stays local. The only wire identity is its district and post.
namespace cube::vigil::atelier {
enum class Form : unsigned char {
    Gundyr, Frostwolf, Greatwood, Sage, Deacon, Watcher, Wolnir, Demon, Pontiff, Aldrich, Yhorm,
    Dancer, Slayer, Lorian, Oceiros, Wyvern, King, Cinder, Gravetender, Friede, Prince,
    Halflight, Gael, Hood, Hound, Lizard, Wild, Soldier, Serpent, Knight, Winged, Mimic,
    Wraith, Peasant, Evangelist, Carrier, Thrall, Cage, Rat, Outrider, Raven, Lycan,
    Crucified, Crab, Mercenary, BlackKnight, Goat, Basilisk, Slug, Scholar, Warden, Husk,
    Grub, Giant, Cathedral, Vilhelm, Accursed, Skeleton, Carthus, Wheel, Boulder, Worm, Orb,
    Beast, PontiffKnight, Witch, Slave, Centipede, Silver, Jailer, Wretch, Gargoyle, Palm,
    Priest, Wax, Hunter, Snake, Rock, Havel, Follower, Wolf, Millwood, Birch, Fly, Murk,
    Harald, Angel, Pilgrim, Ringed, Judicator, Locust, PrinceChild, Ariandel, Guardian,
    Butterfly, Horace
};
enum class Dye : unsigned char {
    Iron, Frost, Wood, Crystal, Blood, Ash, Bone, Flame, Deep, Coal, Moon, Steel, Stone, Sun,
    Leather, Abyss, Rust, Fang
};
enum class Grip : unsigned char {
    Bare, Halberd, Hammer, Sphere, Rapier, Candle, Book, Greatsword, Dagger, Flameblade,
    Moonblade, Scythe, Cleaver, Curved, Thundering, Tower, Staff, Swordspear, Spiral, Sword,
    Round, Sickle, Katana, Broken, Crossbow, Spear, Kite, Axe, Lantern, Bow, Fork, Saw, Pot,
    Torch, Mace, Hatchet, Crook, Tree, Chime, Kukri, Brand, Greatbow, Chain, Maul, Claw,
    Quill, Banner, Bowl
};
struct ActorSpec {
    const char *name;
    Role style;
    float scale,health,power,armor;
    Form form;
    Dye dye;
    Grip right,left;
};
inline constexpr ActorSpec castList[CastCount]={
    {"Iudex Gundyr",Role::Pike,1.92f,298,14,0.95f,Form::Gundyr,Dye::Iron,Grip::Halberd,Grip::Bare}, // 0
    {},
    {"Vordt of the Boreal Valley",Role::Maul,2.39f,330,14,1.18f,Form::Frostwolf,Dye::Frost,Grip::Hammer,Grip::Bare}, // 2
    {"Curse-rotted Greatwood",Role::Beast,4.94f,366,14,0.95f,Form::Greatwood,Dye::Wood,Grip::Bare,Grip::Bare}, // 3
    {"Crystal Sage",Role::Mage,1.42f,290,14,0.81f,Form::Sage,Dye::Crystal,Grip::Sphere,Grip::Rapier}, // 4
    {"Deacons of the Deep",Role::Mage,1.15f,332,15,0.81f,Form::Deacon,Dye::Blood,Grip::Candle,Grip::Book}, // 5
    {"Abyss Watchers",Role::Blade,1.29f,385,15,1.03f,Form::Watcher,Dye::Ash,Grip::Greatsword,Grip::Dagger}, // 6
    {"High Lord Wolnir",Role::Maul,4.27f,303,15,1.18f,Form::Wolnir,Dye::Bone,Grip::Bare,Grip::Bare}, // 7
    {"Old Demon King",Role::Maul,3.08f,381,15,1.18f,Form::Demon,Dye::Flame,Grip::Hammer,Grip::Bare}, // 8
    {"Pontiff Sulyvahn",Role::Blade,1.91f,399,15,1.03f,Form::Pontiff,Dye::Ash,Grip::Flameblade,Grip::Moonblade}, // 9
    {"Aldrich, Devourer of Gods",Role::Mage,2.98f,374,16,0.81f,Form::Aldrich,Dye::Deep,Grip::Scythe,Grip::Bare}, // 10
    {},
    {"Yhorm the Giant",Role::Maul,4.47f,385,16,1.18f,Form::Yhorm,Dye::Coal,Grip::Cleaver,Grip::Bare}, // 12
    {"Dancer of the Boreal Valley",Role::Blade,2.08f,396,16,1.03f,Form::Dancer,Dye::Frost,Grip::Curved,Grip::Curved}, // 13
    {"Dragonslayer Armour",Role::Guard,2.05f,430,16,1.25f,Form::Slayer,Dye::Iron,Grip::Thundering,Grip::Tower}, // 14
    {"Lorian, Elder Prince",Role::Blade,1.68f,415,17,1.03f,Form::Lorian,Dye::Coal,Grip::Flameblade,Grip::Bare}, // 15
    {"Oceiros, the Consumed King",Role::Beast,2.89f,409,17,0.95f,Form::Oceiros,Dye::Moon,Grip::Staff,Grip::Bare}, // 16
    {"Champion Gundyr",Role::Pike,1.98f,439,17,0.95f,Form::Gundyr,Dye::Steel,Grip::Halberd,Grip::Bare}, // 17
    {"Ancient Wyvern",Role::Beast,4.87f,399,17,0.95f,Form::Wyvern,Dye::Stone,Grip::Bare,Grip::Bare}, // 18
    {"Nameless King",Role::Pike,1.68f,462,17,0.95f,Form::King,Dye::Sun,Grip::Swordspear,Grip::Bare}, // 19
    {"Soul of Cinder",Role::Blade,1.44f,491,18,1.03f,Form::Cinder,Dye::Coal,Grip::Spiral,Grip::Bare}, // 20
    {},
    {"Champion's Gravetender",Role::Guard,1.03f,320,18,1.25f,Form::Gravetender,Dye::Leather,Grip::Sword,Grip::Round}, // 22
    {"Sister Friede",Role::Pike,1.12f,445,18,0.95f,Form::Friede,Dye::Ash,Grip::Scythe,Grip::Sickle}, // 23
    {},
    {"Demon Prince",Role::Beast,2.88f,430,19,0.95f,Form::Prince,Dye::Flame,Grip::Bare,Grip::Bare}, // 25
    {},
    {"Halflight, Spear of the Church",Role::Blade,1.04f,387,19,1.03f,Form::Halflight,Dye::Moon,Grip::Katana,Grip::Round}, // 27
    {"Darkeater Midir",Role::Beast,4.72f,513,19,0.95f,Form::Wyvern,Dye::Abyss,Grip::Bare,Grip::Bare}, // 28
    {"Slave Knight Gael",Role::Blade,1.73f,484,19,1.03f,Form::Gael,Dye::Blood,Grip::Broken,Grip::Crossbow}, // 29
    {},
    {},
    {"Grave Warden",Role::Pike,1.00f,79,11,0.95f,Form::Hood,Dye::Ash,Grip::Spear,Grip::Bare}, // 32
    {"Crossbow Hollow",Role::Archer,0.98f,70,11,0.95f,Form::Hood,Dye::Iron,Grip::Crossbow,Grip::Bare}, // 33
    {"Starved Hound",Role::Beast,0.59f,57,10,0.95f,Form::Hound,Dye::Coal,Grip::Bare,Grip::Bare}, // 34
    {"Ravenous Crystal Lizard",Role::Beast,1.64f,101,12,0.95f,Form::Lizard,Dye::Crystal,Grip::Bare,Grip::Bare}, // 35
    {"Sword Master",Role::Blade,1.01f,118,11,1.03f,Form::Wild,Dye::Leather,Grip::Katana,Grip::Bare}, // 36
    {"Hollow Soldier",Role::Guard,0.99f,96,11,1.25f,Form::Soldier,Dye::Iron,Grip::Sword,Grip::Kite}, // 37
    {"Hollow Spearman",Role::Pike,1.02f,80,11,0.95f,Form::Soldier,Dye::Iron,Grip::Spear,Grip::Kite}, // 38
    {"Great Axe Hollow",Role::Maul,1.19f,115,11,1.18f,Form::Soldier,Dye::Rust,Grip::Axe,Grip::Bare}, // 39
    {"Lantern Hollow",Role::Mage,1.09f,71,11,0.81f,Form::Hood,Dye::Ash,Grip::Lantern,Grip::Bare}, // 40
    {"Hollow Thief",Role::Shade,0.89f,60,9,0.81f,Form::Hood,Dye::Coal,Grip::Dagger,Grip::Bare}, // 41
    {"Longbow Hollow",Role::Archer,0.99f,71,11,0.95f,Form::Hood,Dye::Leather,Grip::Bow,Grip::Bare}, // 42
    {"Pus of Man",Role::Beast,1.98f,116,13,0.95f,Form::Serpent,Dye::Abyss,Grip::Bare,Grip::Bare}, // 43
    {"Lothric Knight",Role::Guard,1.18f,107,11,1.25f,Form::Knight,Dye::Blood,Grip::Sword,Grip::Kite}, // 44
    {"Lothric Spear",Role::Pike,1.22f,89,11,0.95f,Form::Knight,Dye::Blood,Grip::Spear,Grip::Tower}, // 45
    {"Winged Knight",Role::Maul,1.67f,144,12,1.18f,Form::Winged,Dye::Steel,Grip::Halberd,Grip::Bare}, // 46
    {"High Wall Wyvern",Role::Beast,2.39f,121,14,0.95f,Form::Wyvern,Dye::Stone,Grip::Bare,Grip::Bare}, // 47
    {"Mimic",Role::Beast,1.59f,99,12,0.95f,Form::Mimic,Dye::Rust,Grip::Bare,Grip::Bare}, // 48
    {"Darkwraith",Role::Blade,1.09f,89,11,1.03f,Form::Wraith,Dye::Coal,Grip::Sword,Grip::Bare}, // 49
    {"Peasant Fork",Role::Pike,1.01f,80,11,0.95f,Form::Peasant,Dye::Wood,Grip::Fork,Grip::Bare}, // 50
    {"Peasant Saw",Role::Blade,1.06f,87,11,1.03f,Form::Peasant,Dye::Rust,Grip::Saw,Grip::Bare}, // 51
    {"Peasant Cauldron",Role::Maul,1.16f,114,11,1.18f,Form::Peasant,Dye::Ash,Grip::Pot,Grip::Bare}, // 52
    {"Torch Hollow",Role::Blade,0.99f,84,11,1.03f,Form::Hood,Dye::Rust,Grip::Torch,Grip::Bare}, // 53
    {"Evangelist",Role::Mage,1.46f,86,12,0.81f,Form::Evangelist,Dye::Blood,Grip::Mace,Grip::Book}, // 54
    {"Hollow Manservant",Role::Maul,1.63f,142,12,1.18f,Form::Carrier,Dye::Leather,Grip::Cleaver,Grip::Bare}, // 55
    {"Thrall",Role::Shade,0.68f,52,8,0.81f,Form::Thrall,Dye::Ash,Grip::Hatchet,Grip::Bare}, // 56
    {"Caged Hollow",Role::Beast,1.15f,81,11,0.95f,Form::Cage,Dye::Iron,Grip::Bare,Grip::Bare}, // 57
    {"Rat",Role::Beast,0.42f,50,10,0.95f,Form::Rat,Dye::Ash,Grip::Bare,Grip::Bare}, // 58
    {"Giant Rat",Role::Beast,1.36f,89,12,0.95f,Form::Rat,Dye::Rust,Grip::Bare,Grip::Bare}, // 59
    {"Outrider Knight",Role::Blade,1.35f,101,12,1.03f,Form::Outrider,Dye::Frost,Grip::Curved,Grip::Bare}, // 60
    {"Flame Demon",Role::Maul,2.45f,170,14,1.18f,Form::Demon,Dye::Coal,Grip::Axe,Grip::Bare}, // 61
    {"Corvian",Role::Shade,1.11f,68,9,0.81f,Form::Raven,Dye::Coal,Grip::Sickle,Grip::Bare}, // 62
    {"Corvian Storyteller",Role::Mage,1.25f,78,12,0.81f,Form::Raven,Dye::Ash,Grip::Crook,Grip::Bare}, // 63
    {"Lycanthrope",Role::Beast,1.34f,89,12,0.95f,Form::Lycan,Dye::Rust,Grip::Bare,Grip::Bare}, // 64
    {"Crucifix Hollow",Role::Maul,1.34f,124,12,1.18f,Form::Crucified,Dye::Leather,Grip::Hammer,Grip::Bare}, // 65
    {"Great Crab",Role::Beast,1.52f,96,12,0.95f,Form::Crab,Dye::Rust,Grip::Bare,Grip::Bare}, // 66
    {"Small Crab",Role::Beast,0.46f,51,10,0.95f,Form::Crab,Dye::Wood,Grip::Bare,Grip::Bare}, // 67
    {"Farron Follower",Role::Guard,1.09f,102,11,1.25f,Form::Mercenary,Dye::Steel,Grip::Sword,Grip::Round}, // 68
    {"Horace the Hushed",Role::Pike,1.09f,133,13,1.18f,Form::Horace,Dye::Iron,Grip::Halberd,Grip::Kite}, // 69
    {"Madwoman",Role::Blade,1.02f,85,11,1.03f,Form::Wild,Dye::Leather,Grip::Cleaver,Grip::Bare}, // 70
    {"Black Knight",Role::Guard,1.33f,148,12,1.25f,Form::BlackKnight,Dye::Coal,Grip::Greatsword,Grip::Kite}, // 71
    {"Ghru",Role::Pike,1.07f,82,11,0.95f,Form::Goat,Dye::Wood,Grip::Spear,Grip::Bare}, // 72
    {"Leaping Ghru",Role::Beast,1.11f,79,11,0.95f,Form::Goat,Dye::Fang,Grip::Bare,Grip::Bare}, // 73
    {"Ghru Shaman",Role::Mage,1.09f,71,11,0.81f,Form::Goat,Dye::Rust,Grip::Crook,Grip::Bare}, // 74
    {"Elder Ghru",Role::Maul,2.41f,170,14,1.18f,Form::Goat,Dye::Wood,Grip::Tree,Grip::Bare}, // 75
    {"Basilisk",Role::Beast,0.69f,61,10,0.95f,Form::Basilisk,Dye::Fang,Grip::Bare,Grip::Bare}, // 76
    {"Rotten Slug",Role::Beast,0.47f,52,10,0.95f,Form::Slug,Dye::Wood,Grip::Bare,Grip::Bare}, // 77
    {"Sage Adept",Role::Mage,1.03f,69,11,0.81f,Form::Scholar,Dye::Crystal,Grip::Staff,Grip::Bare}, // 78
    {"Cathedral Gravekeeper",Role::Blade,1.08f,88,11,1.03f,Form::Warden,Dye::Ash,Grip::Curved,Grip::Curved}, // 79
    {"Infested Corpse",Role::Shade,0.98f,63,9,0.81f,Form::Husk,Dye::Wood,Grip::Dagger,Grip::Bare}, // 80
    {"Corpse Grub",Role::Beast,0.99f,74,11,0.95f,Form::Grub,Dye::Bone,Grip::Bare,Grip::Bare}, // 81
    {"Cathedral Giant",Role::Maul,4.16f,170,16,1.18f,Form::Giant,Dye::Rust,Grip::Bare,Grip::Bare}, // 82
    {"Cathedral Knight",Role::Guard,1.38f,118,12,1.25f,Form::Cathedral,Dye::Steel,Grip::Greatsword,Grip::Tower}, // 83
    {"Great Mace Knight",Role::Maul,1.39f,127,12,1.18f,Form::Cathedral,Dye::Iron,Grip::Hammer,Grip::Bare}, // 84
    {"Deep Deacon",Role::Mage,1.08f,71,11,0.81f,Form::Deacon,Dye::Coal,Grip::Candle,Grip::Bare}, // 85
    {"Sir Vilhelm",Role::Blade,1.04f,119,11,1.03f,Form::Vilhelm,Dye::Coal,Grip::Moonblade,Grip::Chime}, // 86
    {"Man Grub",Role::Mage,1.06f,70,11,0.81f,Form::Grub,Dye::Deep,Grip::Staff,Grip::Bare}, // 87
    {"Deep Accursed",Role::Beast,1.77f,107,13,0.95f,Form::Accursed,Dye::Coal,Grip::Bare,Grip::Bare}, // 88
    {"Slime",Role::Beast,0.63f,58,10,0.95f,Form::Slug,Dye::Deep,Grip::Bare,Grip::Bare}, // 89
    {"Carthus Skeleton",Role::Blade,0.97f,83,11,1.03f,Form::Skeleton,Dye::Bone,Grip::Curved,Grip::Bare}, // 90
    {"Skeleton Archer",Role::Archer,1.02f,72,11,0.95f,Form::Skeleton,Dye::Bone,Grip::Bow,Grip::Bare}, // 91
    {"Kukri Skeleton",Role::Shade,0.96f,62,9,0.81f,Form::Skeleton,Dye::Ash,Grip::Kukri,Grip::Bare}, // 92
    {"Carthus Swordsman",Role::Guard,1.16f,106,11,1.25f,Form::Carthus,Dye::Rust,Grip::Curved,Grip::Round}, // 93
    {"Carthus Warrior",Role::Blade,1.30f,99,12,1.03f,Form::Carthus,Dye::Blood,Grip::Greatsword,Grip::Bare}, // 94
    {"Skeleton Wheel",Role::Beast,0.91f,70,11,0.95f,Form::Wheel,Dye::Bone,Grip::Bare,Grip::Bare}, // 95
    {"Bone Boulder",Role::Beast,1.89f,112,13,0.95f,Form::Boulder,Dye::Bone,Grip::Bare,Grip::Bare}, // 96
    {"Demon Cleric",Role::Mage,1.47f,86,12,0.81f,Form::Demon,Dye::Rust,Grip::Staff,Grip::Bare}, // 97
    {"Ghru Pyromancer",Role::Mage,1.03f,69,11,0.81f,Form::Goat,Dye::Flame,Grip::Sphere,Grip::Bare}, // 98
    {"Smouldering Worm",Role::Beast,3.61f,121,16,0.95f,Form::Worm,Dye::Rust,Grip::Bare,Grip::Bare}, // 99
    {"Fire Orb",Role::Mage,0.67f,55,10,0.81f,Form::Orb,Dye::Flame,Grip::Bare,Grip::Bare}, // 100
    {"Black Knight Axe",Role::Maul,1.33f,157,12,1.18f,Form::BlackKnight,Dye::Coal,Grip::Axe,Grip::Bare}, // 101
    {"Sulyvahn Beast",Role::Beast,1.91f,146,13,0.95f,Form::Beast,Dye::Bone,Grip::Bare,Grip::Bare}, // 102
    {"Pontiff Knight",Role::Guard,1.29f,113,12,1.25f,Form::PontiffKnight,Dye::Frost,Grip::Curved,Grip::Round}, // 103
    {"Pontiff Scythe",Role::Pike,1.33f,94,12,0.95f,Form::PontiffKnight,Dye::Moon,Grip::Scythe,Grip::Bare}, // 104
    {"Fire Witch",Role::Mage,1.54f,89,12,0.81f,Form::Witch,Dye::Steel,Grip::Brand,Grip::Bare}, // 105
    {"Irithyll Slave",Role::Shade,0.85f,58,9,0.81f,Form::Slave,Dye::Ash,Grip::Dagger,Grip::Bare}, // 106
    {"Irithyll Hound",Role::Beast,0.69f,61,10,0.95f,Form::Hound,Dye::Frost,Grip::Bare,Grip::Bare}, // 107
    {"Sewer Centipede",Role::Beast,0.94f,72,11,0.95f,Form::Centipede,Dye::Bone,Grip::Bare,Grip::Bare}, // 108
    {"Silver Knight",Role::Guard,1.27f,112,12,1.25f,Form::Silver,Dye::Steel,Grip::Sword,Grip::Kite}, // 109
    {"Silver Greatbow",Role::Archer,1.31f,84,12,0.95f,Form::Silver,Dye::Iron,Grip::Greatbow,Grip::Bare}, // 110
    {"Silver Spear",Role::Pike,1.29f,92,12,0.95f,Form::Silver,Dye::Steel,Grip::Spear,Grip::Kite}, // 111
    {"Aldrich Faithful",Role::Blade,1.02f,85,11,1.03f,Form::Mercenary,Dye::Deep,Grip::Greatsword,Grip::Bare}, // 112
    {"Jailer",Role::Mage,1.07f,71,11,0.81f,Form::Jailer,Dye::Coal,Grip::Brand,Grip::Lantern}, // 113
    {"Wretch",Role::Beast,0.99f,74,11,0.95f,Form::Wretch,Dye::Bone,Grip::Bare,Grip::Bare}, // 114
    {"Hollow Prisoner",Role::Blade,0.93f,81,11,1.03f,Form::Husk,Dye::Ash,Grip::Sword,Grip::Bare}, // 115
    {"Profaned Gargoyle",Role::Pike,1.72f,112,12,0.95f,Form::Gargoyle,Dye::Stone,Grip::Spear,Grip::Bare}, // 116
    {"Hand Monstrosity",Role::Beast,1.89f,112,13,0.95f,Form::Palm,Dye::Bone,Grip::Bare,Grip::Bare}, // 117
    {"Court Sorcerer",Role::Mage,1.18f,75,11,0.81f,Form::Scholar,Dye::Ash,Grip::Staff,Grip::Bare}, // 118
    {"Dungeon Giant",Role::Maul,4.19f,170,16,1.18f,Form::Giant,Dye::Ash,Grip::Bare,Grip::Bare}, // 119
    {"Lothric Priest",Role::Mage,1.02f,69,11,0.81f,Form::Priest,Dye::Blood,Grip::Chime,Grip::Bare}, // 120
    {"Lothric Greatsword",Role::Blade,1.23f,96,11,1.03f,Form::Knight,Dye::Moon,Grip::Greatsword,Grip::Bare}, // 121
    {"Winged Twinaxe",Role::Maul,1.67f,144,12,1.18f,Form::Winged,Dye::Iron,Grip::Hatchet,Grip::Hatchet}, // 122
    {"Ascended Knight",Role::Maul,1.79f,151,13,1.18f,Form::Winged,Dye::Sun,Grip::Halberd,Grip::Bare}, // 123
    {"Grand Scholar",Role::Mage,1.08f,71,11,0.81f,Form::Wax,Dye::Ash,Grip::Candle,Grip::Book}, // 124
    {"Wax Scholar",Role::Shade,1.01f,64,9,0.81f,Form::Wax,Dye::Rust,Grip::Dagger,Grip::Bare}, // 125
    {"Crystal Lizard",Role::Beast,0.32f,45,10,0.95f,Form::Lizard,Dye::Crystal,Grip::Bare,Grip::Bare}, // 126
    {"Archive Sage",Role::Mage,1.43f,118,12,0.81f,Form::Sage,Dye::Moon,Grip::Sphere,Grip::Rapier}, // 127
    {"Archive Hunter",Role::Archer,1.03f,72,11,0.95f,Form::Hunter,Dye::Steel,Grip::Bow,Grip::Bare}, // 128
    {"Serpent Man",Role::Blade,1.14f,91,11,1.03f,Form::Snake,Dye::Rust,Grip::Curved,Grip::Bare}, // 129
    {"Chain Serpent",Role::Maul,1.62f,141,12,1.18f,Form::Snake,Dye::Iron,Grip::Chain,Grip::Bare}, // 130
    {"Serpent Summoner",Role::Mage,1.25f,78,12,0.81f,Form::Snake,Dye::Sun,Grip::Staff,Grip::Bare}, // 131
    {"Rock Lizard",Role::Beast,0.66f,60,10,0.95f,Form::Rock,Dye::Stone,Grip::Bare,Grip::Bare}, // 132
    {"Drakeblood Knight",Role::Guard,1.12f,103,11,1.25f,Form::Knight,Dye::Coal,Grip::Greatsword,Grip::Kite}, // 133
    {"Havel",Role::Maul,1.22f,150,11,1.18f,Form::Havel,Dye::Stone,Grip::Maul,Grip::Tower}, // 134
    {"Darkeater Midir",Role::Beast,2.80f,187,15,1.06f,Form::Wyvern,Dye::Abyss,Grip::Bare,Grip::Bare}, // 135
    {"Follower Axe",Role::Guard,1.06f,100,11,1.25f,Form::Follower,Dye::Ash,Grip::Hatchet,Grip::Round}, // 136
    {"Follower Javelin",Role::Pike,1.08f,83,11,0.95f,Form::Follower,Dye::Frost,Grip::Spear,Grip::Bare}, // 137
    {"Follower Torch",Role::Mage,1.06f,70,11,0.81f,Form::Follower,Dye::Leather,Grip::Torch,Grip::Bare}, // 138
    {"Wolf",Role::Beast,0.76f,64,11,0.95f,Form::Wolf,Dye::Ash,Grip::Bare,Grip::Bare}, // 139
    {"Great Wolf",Role::Beast,1.74f,106,12,0.95f,Form::Wolf,Dye::Frost,Grip::Bare,Grip::Bare}, // 140
    {"Millwood Knight",Role::Maul,1.65f,143,12,1.18f,Form::Millwood,Dye::Leather,Grip::Axe,Grip::Bare}, // 141
    {"Millwood Greatbow",Role::Archer,1.61f,96,12,0.95f,Form::Millwood,Dye::Ash,Grip::Greatbow,Grip::Bare}, // 142
    {"Corvian Settler",Role::Shade,0.89f,60,9,0.81f,Form::Raven,Dye::Ash,Grip::Dagger,Grip::Bare}, // 143
    {"Corvian Claw",Role::Blade,1.25f,97,12,1.03f,Form::Raven,Dye::Iron,Grip::Claw,Grip::Claw}, // 144
    {"Corvian Quill",Role::Archer,1.24f,81,11,0.95f,Form::Raven,Dye::Steel,Grip::Quill,Grip::Rapier}, // 145
    {"Tree Woman",Role::Mage,2.16f,111,13,0.81f,Form::Birch,Dye::Wood,Grip::Sphere,Grip::Bare}, // 146
    {"Rot Fly",Role::Beast,0.85f,68,11,0.95f,Form::Fly,Dye::Wood,Grip::Bare,Grip::Bare}, // 147
    {"Murkmen",Role::Shade,0.86f,59,9,0.81f,Form::Murk,Dye::Coal,Grip::Dagger,Grip::Bare}, // 148
    {"Murkmen Caster",Role::Mage,0.96f,66,11,0.81f,Form::Murk,Dye::Deep,Grip::Crook,Grip::Bare}, // 149
    {"Harald Legion",Role::Maul,2.12f,170,13,1.18f,Form::Harald,Dye::Wood,Grip::Cleaver,Grip::Bare}, // 150
    {"Lothric War Banner",Role::Pike,1.12f,85,11,0.95f,Form::Knight,Dye::Rust,Grip::Banner,Grip::Bare}, // 151
    {"Angel",Role::Archer,2.48f,116,14,0.95f,Form::Angel,Dye::Sun,Grip::Bare,Grip::Bare}, // 152
    {"Hollow Pilgrim",Role::Mage,0.91f,64,11,0.81f,Form::Pilgrim,Dye::Wood,Grip::Crook,Grip::Bare}, // 153
    {"Ringed Knight",Role::Guard,1.26f,111,12,1.25f,Form::Ringed,Dye::Coal,Grip::Sword,Grip::Round}, // 154
    {"Ringed Spear",Role::Pike,1.29f,92,12,0.95f,Form::Ringed,Dye::Ash,Grip::Spear,Grip::Tower}, // 155
    {"Paired Greatsword",Role::Blade,1.56f,145,12,1.03f,Form::Ringed,Dye::Coal,Grip::Greatsword,Grip::Greatsword}, // 156
    {"Judicator",Role::Mage,3.79f,111,16,0.81f,Form::Judicator,Dye::Ash,Grip::Staff,Grip::Bare}, // 157
    {"Locust Preacher",Role::Beast,1.05f,76,11,0.95f,Form::Locust,Dye::Steel,Grip::Bare,Grip::Bare}, // 158
    {"Hunched Slave",Role::Shade,0.76f,55,9,0.81f,Form::Slave,Dye::Rust,Grip::Dagger,Grip::Bare}, // 159
    {"Sage Reflection West",Role::Mage,1.42f,56,13,0.81f,Form::Sage,Dye::Frost,Grip::Sphere,Grip::Rapier}, // 160
    {"Sage Reflection East",Role::Mage,1.42f,56,13,0.81f,Form::Sage,Dye::Frost,Grip::Sphere,Grip::Rapier}, // 161
    {"Sage Reflection North",Role::Mage,1.42f,56,13,0.81f,Form::Sage,Dye::Frost,Grip::Sphere,Grip::Rapier}, // 162
    {"Deacon",Role::Mage,1.08f,83,13,0.81f,Form::Deacon,Dye::Blood,Grip::Candle,Grip::Bare}, // 163
    {"Tall Deacon",Role::Mage,1.27f,92,13,0.81f,Form::Deacon,Dye::Ash,Grip::Candle,Grip::Book}, // 164
    {"Heavy Deacon",Role::Maul,1.25f,115,13,1.18f,Form::Deacon,Dye::Rust,Grip::Mace,Grip::Bare}, // 165
    {"Second Watcher",Role::Blade,1.29f,119,13,1.03f,Form::Watcher,Dye::Ash,Grip::Greatsword,Grip::Dagger}, // 166
    {"Red-Eyed Watcher",Role::Blade,1.29f,131,13,1.03f,Form::Watcher,Dye::Blood,Grip::Greatsword,Grip::Dagger}, // 167
    {"Pontiff Shade",Role::Blade,1.91f,116,13,1.03f,Form::Pontiff,Dye::Deep,Grip::Moonblade,Grip::Moonblade}, // 168
    {"Lothric, Younger Prince",Role::Mage,1.12f,159,13,0.81f,Form::PrinceChild,Dye::Moon,Grip::Chime,Grip::Bare}, // 169
    {"King of the Storm",Role::Beast,3.14f,256,13,0.95f,Form::Wyvern,Dye::Coal,Grip::Bare,Grip::Bare}, // 170
    {"Greatwolf",Role::Beast,2.18f,245,13,0.95f,Form::Wolf,Dye::Steel,Grip::Bare,Grip::Bare}, // 171
    {"Grey Wolf",Role::Beast,0.76f,74,13,0.95f,Form::Wolf,Dye::Ash,Grip::Bare,Grip::Bare}, // 172
    {"White Wolf",Role::Beast,0.77f,74,13,0.95f,Form::Wolf,Dye::Frost,Grip::Bare,Grip::Bare}, // 173
    {"Father Ariandel",Role::Maul,2.97f,242,13,1.18f,Form::Ariandel,Dye::Leather,Grip::Bowl,Grip::Bare}, // 174
    {"Demon in Pain",Role::Beast,2.79f,213,13,0.95f,Form::Prince,Dye::Rust,Grip::Bare,Grip::Bare}, // 175
    {"Church Guardian",Role::Blade,1.02f,117,13,1.03f,Form::Guardian,Dye::Moon,Grip::Curved,Grip::Dagger}, // 176
    {"Second Guardian",Role::Blade,1.02f,119,13,1.03f,Form::Guardian,Dye::Steel,Grip::Curved,Grip::Dagger}, // 177
    {"Pilgrim Butterfly",Role::Archer,1.96f,92,13,0.95f,Form::Butterfly,Dye::Rust,Grip::Bare,Grip::Bare}, // 178
    {"Pilgrim Butterfly",Role::Archer,1.96f,92,13,0.95f,Form::Butterfly,Dye::Leather,Grip::Bare,Grip::Bare}, // 179
    {"Holy Knight Hodrick",Role::Guard,1.f,119,13,1.08f,Form::Knight,Dye::Blood,Grip::Greatsword,Grip::Round}, // 180
    {"Yellowfinger Heysel",Role::Mage,0.98f,94,13,1.08f,Form::Scholar,Dye::Blood,Grip::Hatchet,Grip::Staff}, // 181
    {"Longfinger Kirk",Role::Blade,1.02f,112,13,1.08f,Form::Wraith,Dye::Blood,Grip::Sword,Grip::Kite}, // 182
    {"Knight Slayer Tsorig",Role::Maul,1.1f,140,13,1.08f,Form::BlackKnight,Dye::Blood,Grip::Greatsword,Grip::Tower}, // 183
    {"Londor Pale Shade",Role::Shade,1.f,101,13,1.08f,Form::Guardian,Dye::Blood,Grip::Claw,Grip::Claw}, // 184
    {"Alva",Role::Blade,1.f,116,13,1.08f,Form::Knight,Dye::Blood,Grip::Curved,Grip::Crossbow}, // 185
    {"Crystal Kriemhild",Role::Mage,0.97f,94,13,1.08f,Form::Hunter,Dye::Blood,Grip::Staff,Grip::Rapier}, // 186
    {"Seeker of the Spurned",Role::Blade,1.f,120,13,1.08f,Form::Knight,Dye::Blood,Grip::Curved,Grip::Crossbow}, // 187
    {"Silver Knight Ledo",Role::Maul,1.09f,141,13,1.08f,Form::Silver,Dye::Blood,Grip::Hammer,Grip::Bare}, // 188
    {"Moaning Knight",Role::Guard,1.06f,127,13,1.08f,Form::Cathedral,Dye::Blood,Grip::Maul,Grip::Tower}, // 189
    {"Iron Dragonslayer Armour",Role::Guard,1.85f,183,15,1.29f,Form::Slayer,Dye::Rust,Grip::Thundering,Grip::Tower}, // 190
    {"Archive Axeman",Role::Maul,1.05f,126,13,1.14f,Form::Knight,Dye::Coal,Grip::Axe,Grip::Kite}, // 191
    {"Archive Crystal Mage",Role::Mage,1.f,78,12,0.89f,Form::Hunter,Dye::Moon,Grip::Staff,Grip::Rapier}, // 192
};
constexpr bool crawler(Form f) {
    switch(f) {
    case Form::Wyvern: case Form::Oceiros: case Form::Prince: case Form::Hound:
    case Form::Wolf: case Form::Lizard: case Form::Rat: case Form::Crab:
    case Form::Basilisk: case Form::Slug: case Form::Accursed: case Form::Beast:
    case Form::Centipede: case Form::Rock: case Form::Palm: case Form::Wretch:
    case Form::Fly: case Form::Frostwolf: case Form::Lycan: return true;
    default:return false;
    }
}
constexpr bool winged(Form f) {
    return f==Form::Wyvern || f==Form::Oceiros || f==Form::Prince || f==Form::Raven ||
           f==Form::Winged || f==Form::Gargoyle || f==Form::Angel || f==Form::Fly ||
           f==Form::Butterfly || f==Form::Pontiff || f==Form::Locust;
}
constexpr bool longTail(Form f) {
    switch(f) {
    case Form::Wyvern: case Form::Oceiros: case Form::Lizard: case Form::Hound:
    case Form::Wolf: case Form::Rat: case Form::Prince: case Form::Beast:
    case Form::Aldrich: case Form::Demon: case Form::Basilisk:return true;
    default:return false;
    }
}
constexpr bool hasLegs(Form f) {
    switch(f) {
    case Form::Aldrich: case Form::Wolnir: case Form::Boulder: case Form::Wheel:
    case Form::Slug: case Form::Grub: case Form::Worm: case Form::Angel: case Form::Butterfly:
    case Form::Orb: case Form::Cage: case Form::Birch: case Form::PrinceChild: return false;
    default: return true;
    }
}
constexpr bool hasHands(Form f) {
    switch(f) {
    case Form::Boulder: case Form::Wheel: case Form::Orb: case Form::Butterfly:
    case Form::Cage: case Form::Slug: case Form::Worm: case Form::Angel: return false;
    default: return true;
    }
}
}
