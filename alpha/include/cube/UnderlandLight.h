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
// Patch 761 (the player, 2026-12-12: "A lot of the illumination down here is still a bit too global. The sources of
// illumination don't feel like sources, they just feel like brighter spots. The different biomes should have
// different levels of this illumination scale ... for areas like the firefly hollow or glowing areas ... there should
// be a lot more dark areas, where the darks are pretty dark, so the things that glow feel even more magical"):
// how far a look's open ground falls into the dark between its lights, 0 (an ordinary floor, lit as before) to 1
// (a glowing land: the air away from anything that shines is a quarter of an ordinary floor's, and what shines
// lights its surroundings harder).
// Patch 771 (the player, 2026-12-12: "rework the lighting in every other dungeon biome individually so the lighting for
// each matches what they should be. Each biome should have their own unique levels of contrast so they feel more
// unique"): each of the forty dealt looks has its own contrast.
//   dark  how far its ground falls into the dark between its lights (0 an ordinary floor, 1 Firefly Hollow);
//   glow  how much harder than an ordinary floor's 0.9 what shines lights its surroundings;
//   room  how much a broad open chamber brightens over its corners (1 as before; an airy salt or ice hall
//         more, a warren of passages less);
//   lift  steps of air light added everywhere (bright pale stone, salt, ice, glass) or taken away;
//   haze  how far the floor's distant air and its key and bounce light dim (GameControllerRender): 1 dims
//         them by 40% and 30%, a negative value brightens a pale land's air.
// Firefly Hollow keeps patch 768's light exactly (1, .7, 1, 0, 1). A look not listed is lit as before.
struct Contrast {int look; float dark,glow,room; int lift; float haze;};
inline Contrast contrast(int look) {
    static constexpr Contrast floors[]={
        {0, .35f,.35f,1.0f,  0, .30f},   // Overgrown Caverns: green shade under the canopy, soft pools
        {4, .10f,.10f,1.1f,  0, .05f},   // Dripstone Cave: the plain floor, even and familiar
        {8, 1.f, .70f,1.0f,  0, 1.f},    // Firefly Hollow: patch 768, as it is
        {9, .55f,.50f,.9f,   0, .45f},   // Mushroom Meadow: warm caps glowing in a dusk
        {10,0.f, 0.f, 1.3f, 14,-.20f},   // Limestone Galleries: pale, airy and evenly lit
        {11,1.f, .50f,.6f,   0, 1.10f},  // Glowworm Grotto: the darkest ground, its light up on the ceiling
        {12,.45f,.20f,.7f,  -6, .40f},   // Mudroot Burrows: murky, close and brown
        {13,.40f,.60f,.9f,   0, .30f},   // Amberstone Cave: honey pools round the amber
        {17,.50f,.70f,.8f,   0, .20f},   // The Brass Works: furnace pools in a smoky hall
        {18,.60f,.45f,1.1f,  0, .55f},   // Stillwater Reach: calm teal half-light over the water
        {24,.65f,.65f,.7f,  -4, .50f},   // Goblin Warrens: torchlit holes in the dark
        {25,.85f,.30f,.7f,  -6, .85f},   // The Bat Roost: black overhead, little to see by
        {26,.45f,.45f,.9f,   0, .35f},   // Beetle Hive: an amber glow in the comb
        {27,0.f,-.20f,1.4f, 22,-.35f},   // Salt Flats: the brightest floor, white and flat
        {28,.85f,.55f,.9f,   0, .90f},   // Sunless River: black water, cold cyan lights
        {33,.60f,.40f,.8f,   0, .50f},   // Thornroot Tangle: dim green, dappled
        {34,.70f,.80f,.8f,   0, .60f},   // Geode Hollows: dark rock, crystals blazing
        {35,.75f,.35f,.7f,  -4, .70f},   // Dripping Catacombs: a tomb's gloom
        {44,.50f,.90f,1.0f,  4, 0.f},    // Magma Depths: lava-lit, hot pools and hard shadow
        {45,.10f,.10f,1.3f, 12,-.20f},   // Frozen Caverns: bright cold ice
        {47,.70f,.55f,1.0f,  0, .75f},   // Sunken City: drowned murk, teal lamps
        {49,.85f,.75f,1.0f,  0, .80f},   // Fungal Cathedral: violet glows under a dark vault
        {52,.80f,.45f,.7f,  -4, .80f},   // Haunted Mineshaft: eerie and dim
        {53,.05f,.20f,1.3f, 16,-.25f},   // Glass Desert Hollow: sunlit sand and glass
        {64,.55f,.65f,1.0f,  0, .50f},   // Coral Grotto: colour in a soft dark
        {65,1.f, .65f,.9f,   0, 1.15f},  // Witchlight Bog: a black bog, the witchlights all its light
        {67,.55f,.35f,.9f,  -2, .45f},   // Troll Kingdom: rough and dim
        {68,.70f,.70f,.6f,   0, .55f},   // Minotaur Labyrinth: torchlit corridors, black turns
        {71,.65f,.30f,.9f,   0, .40f},   // Silkweb Hollows: grey, webbed half-dark
        {72,1.f, .85f,.7f,  -6, 1.25f},  // Void Gardens: near black, the garden glowing
        {76,.65f,.90f,1.2f,  0, .50f},   // Crystal Cathedral: grand, crystals lighting the nave
        {77,.55f,1.f, 1.0f,  4,-.10f},   // Heart of Magma: red heat everywhere, fierce pools
        {78,.85f,.50f,.9f,   0, .85f},   // Dead King's Necropolis: cold and dark
        {81,.50f,.35f,1.2f,  0, .35f},   // Titans' Graveyard: vast, dim and open
        {85,.90f,.80f,.8f,   0, .95f},   // Vampire Court: black hall, crimson pools
        {87,.85f,.70f,.8f,   0, .85f},   // The Lich Library: dark stacks, candle pools
        {95,0.f, .10f,1.4f, 18,-.30f},   // Glacial Citadel: bright ice halls
        {96,.95f,.60f,1.0f,  0, 1.10f},  // The Kraken Deep: the abyss
        {98,.80f,.90f,1.0f,  0, .70f},   // Starfall Crater: dark ground, burning stars
        {99,.30f,.50f,1.1f,  4, .20f}    // The Worldroot: golden and alive
    };
    const auto *end=floors+sizeof(floors)/sizeof(*floors);
    const auto *it=std::lower_bound(floors,end,look,[](const Contrast &c,int id){return c.look<id;});
    return it!=end && it->look==look?*it:Contrast{look,0.f,0.f,1.f,0,0.f};
}
// Patch 761: how far a look's open ground falls into the dark between its lights (patch 771: the look's contrast).
inline float gloom(int look) {return contrast(look).dark;}
// dark: the look's dark, already eased toward the landing's own light where travelers camp; room and lift as
// the look's contrast.
inline int exposure(const floor_design::Design &design,int clearance,int open,int path,int shore,int home,float dark=0.f,
                    float room=1.f,int lift=0) {
    const int span=(std::clamp)(clearance-10,0,36);
    // Patch 768 (the Firefly Hollow probe: open ground between the lights still read mid grey-blue): 84 lower in
    // a dark land (761: 64), and the room counts for .3 of itself (761: .4).
    const int base=110+int(design.light)*6-int(std::lround(84.f*dark))+lift;
    // Patch 761: in a dark land an open chamber is barely lighter than its corners: only what shines lights it.
    const float keep=(1.f-.7f*dark)*room;
    return base+int(std::lround(float(span*4/5+open)*keep))+path+shore+home/3;
}
inline int air(int base,int aboveGround,int belowRoof,int glow,int wonder,bool underDeck,float dark=0.f,
               float gain=0.f,int lift=0) {
    const int ceiling=(std::clamp)(14-belowRoof,0,14);
    const int height=(std::clamp)(aboveGround-4,0,24);
    const int shadow=ceiling+height/2+(underDeck?25:0);
    // Patch 701 (the player: "no exciting shading or cool illuminations ... It's all so matte"): a glowing thing lights its
    // surroundings at nine tenths of its strength (was seven) and may lift the air past the floor's own ceiling of
    // 224, so a pool of light still reads in a bright chamber.
    // Patch 768: the dark may fall to 20 (761: 30). Patch 771: a glow lights at .9 plus the look's gain (Firefly
    // Hollow's .7 as 768), and the floor of the dark rises and falls with the look's lift.
    const int lit=(std::max)(0,glow);
    const int least=(std::max)(12,88-int(std::lround(68.f*dark))+lift);
    return (std::clamp)(base-shadow+wonder+int(std::lround(float(lit)*(std::max)(.5f,.9f+gain))),least,224+(std::min)(14,lit/5));
}
// Patch 761: a lit landmark's pool of baked light at a distance (blocks), strongest at the source and falling
// away quickly, so it reads as light from a thing rather than a brighter patch (patch 701's straight fall over
// 13 blocks was nearly as bright half way out as at the lamp). 0 at 14 blocks.
inline int pool(float distance) {
    const float t=(std::clamp)(1.f-distance/14.f,0.f,1.f);
    return int(std::lround(150.f*t*t*(.55f+.45f*t)+12.f*t));
}
} // namespace cube::underland_light
