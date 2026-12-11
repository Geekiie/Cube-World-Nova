#pragma once
#include "cube/FloorDesign.h"
#include <algorithm>

namespace cube::underland_light {
// Directional key, reflected light and distant air in linear shader units (byte / 255).
// A floor's distant air belongs to its geology; warm point sources can contrast with it.
struct Mood {int look; unsigned char key[3],bounce[3],mist[3];};
inline const Mood *mood(int look) {
    static constexpr Mood floors[]={
        {0,{211,247,175},{96,170,137},{36,74,57}},       // Overgrown, green canopy
        {4,{226,235,250},{128,161,201},{48,65,87}},      // Dripstone
        {8,{144,215,251},{89,167,216},{31,68,91}},       // Firefly, cool limestone and golden bells
        {9,{252,238,195},{161,192,170},{70,94,89}},      // Mushroom Meadow
        {10,{250,233,185},{156,166,147},{74,78,64}},     // Limestone
        {11,{129,239,221},{94,172,181},{31,77,79}},      // Glowworm
        {12,{224,205,141},{119,146,103},{56,68,47}},     // Mudroot
        {13,{251,200,121},{180,133,97},{96,65,43}},      // Amberstone
        {17,{250,194,137},{141,148,145},{76,60,47}},     // Brass Works
        {18,{166,225,231},{99,152,183},{38,73,88}},      // Stillwater
        {24,{244,198,142},{156,135,109},{83,61,43}},     // Goblin Warrens
        {25,{183,175,231},{113,123,178},{45,46,75}},     // Bat Roost
        {26,{239,222,139},{160,151,96},{77,70,42}},      // Beetle Hive
        {27,{215,247,234},{148,185,176},{67,89,83}},     // Salt Flats
        {28,{133,196,236},{85,142,186},{29,59,85}},      // Sunless River
        {33,{211,229,137},{111,162,108},{43,69,46}},     // Thornroot
        {34,{226,184,249},{143,125,195},{65,48,88}},     // Geode
        {35,{179,216,208},{109,144,152},{42,65,70}},     // Catacombs
        {44,{251,144,91},{154,107,103},{88,43,41}},      // Magma Depths
        {45,{175,228,251},{119,172,219},{44,73,104}},    // Frozen Caverns
        {47,{139,232,211},{92,164,172},{33,76,80}},      // Sunken City
        {49,{245,185,221},{152,122,178},{72,46,85}},     // Fungal Cathedral
        {52,{194,222,211},{102,146,153},{42,66,70}},     // Haunted Mineshaft
        {53,{236,222,231},{158,142,181},{79,63,86}},     // Glass Desert
        {64,{169,238,221},{124,162,177},{42,83,88}},     // Coral
        {65,{167,231,169},{114,151,142},{45,70,61}},     // Witchlight
        {67,{220,198,158},{151,143,121},{75,65,51}},     // Troll Kingdom
        {68,{250,177,125},{158,121,111},{85,54,44}},     // Labyrinth
        {71,{209,201,237},{135,135,172},{58,54,79}},     // Silkweb
        {72,{207,164,248},{136,111,182},{58,37,82}},     // Void Gardens
        {76,{198,219,249},{130,151,201},{55,63,96}},     // Crystal Cathedral
        {77,{252,131,77},{160,95,89},{102,44,35}},       // Heart of Magma
        {78,{189,196,224},{121,128,159},{51,50,72}},     // Necropolis
        {81,{222,207,183},{140,146,147},{70,67,62}},     // Titans' Graveyard
        {85,{239,164,183},{161,111,143},{79,40,58}},     // Vampire Court
        {87,{169,211,222},{104,145,164},{40,61,76}},     // Lich Library
        {95,{191,229,250},{126,169,206},{56,79,101}},    // Glacial Citadel
        {96,{124,205,225},{81,148,171},{22,62,80}},      // Kraken Deep
        {98,{195,190,246},{127,130,197},{53,50,89}},     // Starfall
        {99,{228,226,170},{125,168,126},{50,76,55}}      // Worldroot
    };
    const auto *end=floors+sizeof(floors)/sizeof(*floors);
    const auto *it=std::lower_bound(floors,end,look,[](const Mood &m,int id){return m.look<id;});
    return it!=end && it->look==look?it:nullptr;
}
// All values are baked red-channel air light, the byte sampled by the voxel shader.
// Sample wall clearance and the height of the vault once per column.
// 2.2.226 (the player: "everything underground feels evenly lit"): a broad, tall chamber is markedly brighter than a
// low, closed passage or a side pocket; the spread across a floor is about 70 steps (was about 35).
// Patch 701: open is the weighted count of open air round the column (0 against rock on every side, 60 in the
// middle of a chamber; TownDepths.cpp), and the base is lower, so a corner is some 25 steps darker than it was
// and open ground a little brighter.
inline int exposure(const floor_design::Design &design,int clearance,int open,int path,int shore,int home) {
    const int room=(std::clamp)(clearance-10,0,36);
    const int base=110+int(design.light)*6;
    return base+room*4/5+open+path+shore+home/3;
}
inline int air(int base,int aboveGround,int belowRoof,int glow,int wonder,bool underDeck) {
    const int ceiling=(std::clamp)(14-belowRoof,0,14);
    const int height=(std::clamp)(aboveGround-4,0,24);
    const int shadow=ceiling+height/2+(underDeck?25:0);
    // Patch 701 (the player: "no exciting shading or cool illuminations ... It's all so matte"): a glowing thing lights its
    // surroundings at nine tenths of its strength (was seven) and may lift the air past the floor's own ceiling of
    // 224, so a pool of light still reads in a bright chamber.
    const int lit=(std::max)(0,glow);
    return (std::clamp)(base-shadow+wonder+lit*9/10,88,224+(std::min)(14,lit/5));
}
} // namespace cube::underland_light
