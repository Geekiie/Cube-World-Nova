#pragma once
// Cave-growth slots keep their original IDs. The mixed habitats are baked by
// nova/tools/mineral_growth.py. Slots 0 and 3 are low cover, 4 and 5 are landmarks.
namespace cube::cave_foliage {
constexpr int Looks=40,Kinds=6;
constexpr int looks[Looks]={0,4,8,9,10,11,12,13,17,18,24,25,26,27,28,33,34,35,44,45,47,49,52,53,64,65,67,68,71,72,76,77,78,81,85,87,95,96,98,99};
struct Growth {float scale;bool glow,sway;};
constexpr Growth growth[Looks*Kinds]={
    {0.0615f,false,true},   // Overgrown Caverns: grass
    {0.0714f,false,true},   // Overgrown Caverns: cup
    {0.1182f,false,true},   // Overgrown Caverns: fern
    {0.0660f,false,false},   // Overgrown Caverns: caps
    {0.1372f,false,true},   // Overgrown Caverns: fern
    {0.0939f,false,false},   // Overgrown Caverns: shelf
    {0.0670f,false,true},   // Dripstone Cave: tuft
    {0.0700f,false,true},   // Dripstone Cave: fern
    {0.0858f,false,false},   // Dripstone Cave: drip
    {0.0660f,false,false},   // Dripstone Cave: caps
    {0.0939f,false,false},   // Dripstone Cave: shelf
    {0.0980f,false,false},   // Dripstone Cave: cairn
    {0.0727f,false,true},   // Firefly Hollow: grass
    {0.0833f,true,true},   // Firefly Hollow: bulbs
    {0.0889f,false,true},   // Firefly Hollow: reeds
    {0.0660f,false,true},   // Firefly Hollow: sprig
    {0.1086f,false,true},   // Firefly Hollow: reeds
    {0.0744f,false,true},   // Firefly Hollow: fern
    {0.0643f,false,false},   // Mushroom Meadow: moss
    {0.1000f,false,false},   // Mushroom Meadow: caps
    {0.1600f,false,false},   // Mushroom Meadow: caps
    {0.0660f,false,true},   // Mushroom Meadow: tuft
    {0.3040f,false,false},   // Mushroom Meadow: caps
    {0.0939f,false,false},   // Mushroom Meadow: shelf
    {0.0800f,false,true},   // Limestone Galleries: sprig
    {0.0750f,false,true},   // Limestone Galleries: bells
    {0.0989f,false,false},   // Limestone Galleries: chalk
    {0.0660f,false,true},   // Limestone Galleries: tuft
    {0.0980f,false,false},   // Limestone Galleries: cairn
    {0.0793f,false,true},   // Limestone Galleries: fern
    {0.0643f,true,false},   // Glowworm Grotto: moss
    {0.0667f,true,true},   // Glowworm Grotto: tendril
    {0.0882f,true,true},   // Glowworm Grotto: bulbs
    {0.0660f,false,false},   // Glowworm Grotto: caps
    {0.1056f,true,true},   // Glowworm Grotto: bulbs
    {0.0700f,false,true},   // Glowworm Grotto: fern
    {0.0700f,false,true},   // Mudroot Burrows: grass
    {0.0750f,false,false},   // Mudroot Burrows: roots
    {0.0900f,false,true},   // Mudroot Burrows: reeds
    {0.0660f,false,false},   // Mudroot Burrows: caps
    {0.1103f,false,true},   // Mudroot Burrows: reeds
    {0.0939f,false,false},   // Mudroot Burrows: shelf
    {0.0670f,false,true},   // Amberstone Cave: tuft
    {0.0793f,false,true},   // Amberstone Cave: fern
    {0.0820f,false,false},   // Amberstone Cave: prism
    {0.0660f,false,false},   // Amberstone Cave: caps
    {0.0939f,false,false},   // Amberstone Cave: shelf
    {0.0944f,false,false},   // Amberstone Cave: twin
    {0.0950f,false,false},   // The Brass Works: shale
    {0.0800f,false,true},   // The Brass Works: sprig
    {0.1089f,false,false},   // The Brass Works: brass
    {0.0660f,false,true},   // The Brass Works: tuft
    {0.1005f,false,false},   // The Brass Works: pipes
    {0.1016f,false,false},   // The Brass Works: chimney
    {0.0667f,false,true},   // Stillwater Reach: grass
    {0.0714f,true,true},   // Stillwater Reach: cup
    {0.0900f,false,true},   // Stillwater Reach: reeds
    {0.0660f,false,true},   // Stillwater Reach: sprig
    {0.1103f,false,true},   // Stillwater Reach: reeds
    {0.0811f,false,true},   // Stillwater Reach: reeds
    {0.0571f,false,false},   // Goblin Warrens: moss
    {0.0800f,false,false},   // Goblin Warrens: caps
    {0.0917f,false,false},   // Goblin Warrens: bramble
    {0.0660f,false,true},   // Goblin Warrens: tuft
    {0.1608f,false,false},   // Goblin Warrens: bramble
    {0.0944f,false,false},   // Goblin Warrens: timber
    {0.1250f,false,false},   // The Bat Roost: lichen
    {0.1000f,false,false},   // The Bat Roost: caps
    {0.0824f,false,true},   // The Bat Roost: tendril
    {0.0660f,false,true},   // The Bat Roost: tuft
    {0.1157f,false,true},   // The Bat Roost: tendril
    {0.0939f,false,false},   // The Bat Roost: shelf
    {0.0571f,false,false},   // Beetle Hive: moss
    {0.0875f,false,false},   // Beetle Hive: puffs
    {0.0941f,false,true},   // Beetle Hive: reeds
    {0.0660f,false,true},   // Beetle Hive: sprig
    {0.1216f,false,true},   // Beetle Hive: reeds
    {0.0675f,false,true},   // Beetle Hive: bells
    {0.0686f,false,true},   // Salt Flats: sprig
    {0.0768f,false,true},   // Salt Flats: reeds
    {0.1130f,false,false},   // Salt Flats: salt
    {0.0660f,false,false},   // Salt Flats: shale
    {0.0675f,false,true},   // Salt Flats: bells
    {0.1130f,false,false},   // Salt Flats: stack
    {0.0727f,false,true},   // Sunless River: grass
    {0.0917f,true,true},   // Sunless River: bells
    {0.0900f,false,true},   // Sunless River: reeds
    {0.0660f,false,false},   // Sunless River: caps
    {0.1103f,false,true},   // Sunless River: reeds
    {0.0768f,false,true},   // Sunless River: reeds
    {0.0700f,false,true},   // Thornroot Tangle: grass
    {0.0833f,false,false},   // Thornroot Tangle: bramble
    {0.1000f,false,false},   // Thornroot Tangle: roots
    {0.0660f,false,false},   // Thornroot Tangle: caps
    {0.1267f,false,false},   // Thornroot Tangle: roots
    {0.0744f,false,true},   // Thornroot Tangle: fern
    {0.0670f,false,true},   // Geode Hollows: tuft
    {0.0755f,false,false},   // Geode Hollows: caps
    {0.0820f,false,false},   // Geode Hollows: prism
    {0.0660f,false,true},   // Geode Hollows: sprig
    {0.1112f,false,false},   // Geode Hollows: geode
    {0.0944f,false,false},   // Geode Hollows: twin
    {0.0571f,false,false},   // Dripping Catacombs: moss
    {0.0778f,true,false},   // Dripping Catacombs: candles
    {0.1250f,false,false},   // Dripping Catacombs: bones
    {0.0660f,false,true},   // Dripping Catacombs: tuft
    {0.1357f,false,false},   // Dripping Catacombs: bones
    {0.0980f,false,false},   // Dripping Catacombs: cairn
    {0.0950f,false,false},   // Magma Depths: shale
    {0.0800f,false,true},   // Magma Depths: sprig
    {0.0979f,false,false},   // Magma Depths: basalt
    {0.0660f,false,true},   // Magma Depths: tuft
    {0.1016f,false,false},   // Magma Depths: chimney
    {0.0905f,false,false},   // Magma Depths: obsidian
    {0.0670f,false,true},   // Frozen Caverns: tuft
    {0.0675f,false,true},   // Frozen Caverns: bells
    {0.0790f,false,false},   // Frozen Caverns: ice
    {0.0660f,false,false},   // Frozen Caverns: caps
    {0.0980f,false,false},   // Frozen Caverns: cairn
    {0.0944f,false,false},   // Frozen Caverns: twin
    {0.0727f,false,true},   // Sunken City: grass
    {0.0769f,true,true},   // Sunken City: coral
    {0.0944f,false,true},   // Sunken City: tendril
    {0.0660f,false,true},   // Sunken City: sprig
    {0.1292f,false,true},   // Sunken City: tendril
    {0.0768f,false,true},   // Sunken City: reeds
    {0.0643f,true,false},   // Fungal Cathedral: moss
    {0.0833f,true,false},   // Fungal Cathedral: caps
    {0.1250f,true,false},   // Fungal Cathedral: caps
    {0.0660f,false,true},   // Fungal Cathedral: fern
    {0.2714f,true,false},   // Fungal Cathedral: caps
    {0.0939f,false,false},   // Fungal Cathedral: shelf
    {0.0950f,false,false},   // Haunted Mineshaft: shale
    {0.0755f,false,false},   // Haunted Mineshaft: caps
    {0.1130f,false,false},   // Haunted Mineshaft: coal
    {0.0660f,false,true},   // Haunted Mineshaft: tuft
    {0.0939f,false,false},   // Haunted Mineshaft: shelf
    {0.0944f,false,false},   // Haunted Mineshaft: timber
    {0.0800f,false,true},   // Glass Desert Hollow: sprig
    {0.0675f,false,true},   // Glass Desert Hollow: bells
    {0.0882f,false,false},   // Glass Desert Hollow: glass
    {0.0660f,false,false},   // Glass Desert Hollow: shale
    {0.0888f,false,false},   // Glass Desert Hollow: cactus
    {0.0944f,false,false},   // Glass Desert Hollow: twin
    {0.0700f,false,true},   // Coral Grotto: grass
    {0.0846f,false,true},   // Coral Grotto: coral
    {0.1000f,false,true},   // Coral Grotto: coral
    {0.0660f,false,true},   // Coral Grotto: sprig
    {0.1187f,false,true},   // Coral Grotto: coral
    {0.0859f,false,true},   // Coral Grotto: reeds
    {0.0727f,false,true},   // Witchlight Bog: grass
    {0.0750f,true,true},   // Witchlight Bog: bulbs
    {0.0900f,false,true},   // Witchlight Bog: reeds
    {0.0660f,false,false},   // Witchlight Bog: caps
    {0.1069f,false,true},   // Witchlight Bog: reeds
    {0.0793f,false,true},   // Witchlight Bog: fern
    {0.0643f,false,false},   // Troll Kingdom: moss
    {0.0889f,false,false},   // Troll Kingdom: caps
    {0.1154f,false,true},   // Troll Kingdom: fern
    {0.0660f,false,true},   // Troll Kingdom: sprig
    {0.1583f,false,true},   // Troll Kingdom: fern
    {0.0939f,false,false},   // Troll Kingdom: shelf
    {0.0700f,false,true},   // Minotaur Labyrinth: grass
    {0.0818f,false,false},   // Minotaur Labyrinth: bramble
    {0.0909f,false,false},   // Minotaur Labyrinth: bones
    {0.0660f,false,false},   // Minotaur Labyrinth: shale
    {0.1267f,false,false},   // Minotaur Labyrinth: bones
    {0.0980f,false,false},   // Minotaur Labyrinth: cairn
    {0.1250f,false,false},   // Silkweb Hollows: lichen
    {0.0875f,false,false},   // Silkweb Hollows: puffs
    {0.0933f,false,true},   // Silkweb Hollows: frond
    {0.0660f,false,false},   // Silkweb Hollows: caps
    {0.1209f,false,true},   // Silkweb Hollows: frond
    {0.0939f,false,false},   // Silkweb Hollows: shelf
    {0.0800f,false,true},   // Void Gardens: sprig
    {0.0700f,false,true},   // Void Gardens: fern
    {0.0882f,false,false},   // Void Gardens: glass
    {0.0660f,false,false},   // Void Gardens: caps
    {0.0794f,false,true},   // Void Gardens: bells
    {0.1112f,false,false},   // Void Gardens: geode
    {0.0744f,false,true},   // Crystal Cathedral: tuft
    {0.0675f,false,true},   // Crystal Cathedral: bells
    {0.0781f,false,false},   // Crystal Cathedral: prism
    {0.0660f,false,false},   // Crystal Cathedral: shale
    {0.1112f,false,false},   // Crystal Cathedral: geode
    {0.0944f,false,false},   // Crystal Cathedral: twin
    {0.0950f,false,false},   // Heart of Magma: shale
    {0.0744f,false,true},   // Heart of Magma: tuft
    {0.0860f,false,false},   // Heart of Magma: obsidian
    {0.0660f,false,true},   // Heart of Magma: sprig
    {0.0979f,false,false},   // Heart of Magma: basalt
    {0.1016f,false,false},   // Heart of Magma: chimney
    {0.0571f,false,false},   // Dead King's Necropolis: moss
    {0.0900f,true,false},   // Dead King's Necropolis: bells
    {0.1000f,false,false},   // Dead King's Necropolis: bones
    {0.0660f,false,true},   // Dead King's Necropolis: tuft
    {0.1229f,false,false},   // Dead King's Necropolis: bones
    {0.0980f,false,false},   // Dead King's Necropolis: cairn
    {0.0700f,false,true},   // Titans' Graveyard: grass
    {0.0833f,false,false},   // Titans' Graveyard: rosette
    {0.1143f,false,false},   // Titans' Graveyard: bones
    {0.0660f,false,false},   // Titans' Graveyard: shale
    {0.1520f,false,false},   // Titans' Graveyard: bones
    {0.1130f,false,false},   // Titans' Graveyard: stack
    {0.0571f,false,false},   // Vampire Court: moss
    {0.0714f,false,true},   // Vampire Court: cup
    {0.1300f,false,false},   // Vampire Court: bramble
    {0.0660f,false,false},   // Vampire Court: caps
    {0.2245f,false,false},   // Vampire Court: bramble
    {0.0844f,false,true},   // Vampire Court: bells
    {0.1250f,false,false},   // The Lich Library: lichen
    {0.0727f,true,false},   // The Lich Library: candles
    {0.1000f,false,true},   // The Lich Library: frond
    {0.0660f,false,true},   // The Lich Library: sprig
    {0.1341f,false,true},   // The Lich Library: frond
    {0.0939f,false,false},   // The Lich Library: shelf
    {0.0950f,false,false},   // Glacial Citadel: shale
    {0.0800f,false,true},   // Glacial Citadel: sprig
    {0.0790f,false,false},   // Glacial Citadel: ice
    {0.0660f,false,true},   // Glacial Citadel: tuft
    {0.1130f,false,false},   // Glacial Citadel: stack
    {0.0944f,false,false},   // Glacial Citadel: twin
    {0.0667f,false,true},   // The Kraken Deep: grass
    {0.0813f,true,true},   // The Kraken Deep: tendril
    {0.1067f,true,true},   // The Kraken Deep: coral
    {0.0660f,false,true},   // The Kraken Deep: tuft
    {0.1267f,true,true},   // The Kraken Deep: coral
    {0.0800f,false,true},   // The Kraken Deep: sprig
    {0.0950f,false,false},   // Starfall Crater: shale
    {0.0755f,false,false},   // Starfall Crater: caps
    {0.0882f,false,false},   // Starfall Crater: glass
    {0.0660f,false,true},   // Starfall Crater: tuft
    {0.0980f,false,false},   // Starfall Crater: cairn
    {0.1112f,false,false},   // Starfall Crater: geode
    {0.0667f,false,true},   // The Worldroot: grass
    {0.0714f,true,true},   // The Worldroot: cup
    {0.1000f,false,false},   // The Worldroot: roots
    {0.0660f,false,false},   // The Worldroot: caps
    {0.1267f,false,false},   // The Worldroot: roots
    {0.0744f,false,true},   // The Worldroot: fern
};
inline int indexOf(int look){for(int i=0;i<Looks;++i)if(looks[i]==look)return i;return -1;}
inline bool mineral(int look) { switch(look) { case 4: case 10: case 13: case 17: case 27: case 34: case 44: case 45: case 52: case 53: case 72: case 76: case 77: case 95: case 98: return true;default:return false;} }
// Both materials and vegetation grow in patches. The wall and vein rolls
// favour the geological slots, while the floor stays low and mostly open.
inline int choose(bool stone, bool edge, bool seam, int room, float drift, unsigned roll, unsigned variety) {
    const unsigned chance=stone ? (edge?385u:seam?270u:drift>.12f?147u:52u)
                                : (edge?400u:drift>.10f?420u:drift>-.08f?285u:105u);
    if(roll>=chance)return -1;
    if(edge || seam) {
        if(room>=10 && variety<12)return 5;
        if(room>=9 && variety<29)return 4;
        if(variety<55)return 2;
        return variety<74?1:variety<88?0:3;
    }
    if(room>=11 && variety<4)return 5;
    if(room>=10 && variety<9)return 4;
    if(variety<19)return 2;
    return variety<44?1:variety<72?0:3;
}
} // namespace cube::cave_foliage
