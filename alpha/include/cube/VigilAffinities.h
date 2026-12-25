#pragma once
#include "cube/VigilAffinity.h"
#include "cube/VigilRoster.h"

namespace cube::vigil::affinity {
// The normal defense and armour calculations remain Nova's. These are the
// relative absorptions of each body and status onset thresholds, in cast
// order. Negative absorption is a weakness. Zero onset means immune.
struct Profile {
    std::array<float,8> absorption{};
    int bleed=0,poison=0,frost=0;
    bool defined=false;
    constexpr int onset(Type type) const {
        switch(type) {
        case Type::Bleed:return bleed;
        case Type::Toxic:case Type::Poison:return poison;
        case Type::Frost:return frost;
        default:return 0;
        }
    }
};
inline constexpr Profile profiles[CastCount]={
    // Standard / strike / slash / thrust / magic / fire / lightning / dark
    {{15,12,18,16,5,2,-14,38},239,0,75,true}, // 0 Saffron Maw
    {}, // 1 (unused)
    {{35,18,38,36,24,18,15,-27},0,0,0,true}, // 2 Tundra Maw
    {{30,-20,12.5f,12.5f,-14,-110,-20,-20},0,0,0,true}, // 3 Orchard Blight
    {{-20,-19,-22,-20,40,0,2,0},137,102,188,true}, // 4 Mirrorweaver
    {{-20,-19,-23,-21,46,0,-2,44},137,137,137,true}, // 5 The Drowned Choir
    {{15,14,18,16,10,8,-12,35},673,0,139,true}, // 6 Lantern Hunters
    {{32,9,34,36,24,28,40,70},0,0,0,true}, // 7 Marrowbinder
    {{0,-2,2,0,5,78,4,0},0,692,0,true}, // 8 Furnace Toad
    {{0,2,-3,-20,12,8,5,5},317,317,317,true}, // 9 Vey the Frostwing
    {{0,2,-2,-3,65,-12,0,75},324,0,324,true}, // 10 Orra the Star Eel
    {}, // 11 (unused)
    {{15,5,17,15,5,100,-12,0},0,0,0,true}, // 12 Brann the Kilnback
    {{20,19,22,20,19,18,17,-26},324,0,0,true}, // 13 Ribbonblade
    {{32,25,35,35,24,20,72,68},0,0,110,true}, // 14 Stormplate
    {{20,18,22,20,5,2,-20,70},333,0,111,true}, // 15 Tovin the Elder
    {{20,18,22,15,40,20,-40,22},331,0,137,true}, // 16 Briarback
    {{18,15,21,19,12,10,-12,5},328,328,148,true}, // 17 Chimehorn
    {{66,66,68,56,54,80,5,48},723,723,84,true}, // 18 Cragwing
    {{21,19,22,20,24,23,83,-8},336,0,336,true}, // 19 Elder Plume
    {{15,12,17,17,19,35,5,15},337,0,725,true}, // 20 Coalheart
    {}, // 21 (unused)
    {{42.395f,38.852f,43.521f,41.137f,42.521f,38.852f,38.826f,42.96f},317,305,318,true}, // 22 Icebound Trapper
    {{-5,-2,-8,-8,39,16,3,5},260,260,0,true}, // 23 Sella the Reaper
    {}, // 24 (unused)
    {{0,1,-18,-2,20,78,22,17},260,0,0,true}, // 25 Magma Moth
    {}, // 26 (unused)
    {{23.499f,22.868f,22.471f,22.232f,32.255f,22.868f,31.727f,31.875f},260,260,260,true}, // 27 Sunlance
    {{4,4,6,-10,50,52,22,78},0,0,0,true}, // 28 Nightfin
    {{35,34,38,34,44,42,41,46},260,260,260,true}, // 29 Dialback the Rover
    {}, // 30 (unused)
    {}, // 31 (unused)
    {{-20,-18,-22,-21,-20,-24,-18,-22},100,100,100,true}, // 32 Barrow Mole
    {{-20,-18,-22,-21,-20,-24,-18,-22},100,100,100,true}, // 33 Dustquill
    {{-20,-18,-24,-22,0,-40,-2,2},100,100,100,true}, // 34 Rib Hound
    {{20,24,19,16,80,42,40,46},0,0,0,true}, // 35 Quartz Snapper
    {{4.931f,4.931f,4.931f,3.955f,15.999f,4.931f,14.82f,15.999f},100,100,100,true}, // 36 Windfall Stag
    {{-20,-20,-20,-20,-20,-20,-20,-20},100,100,100,true}, // 37 Rust Beetle
    {{-20,-20,-20,-20,-20,-20,-20,-20},100,100,100,true}, // 38 Barbtusk
    {{8,8,8,9,8,8,8,8},100,100,100,true}, // 39 Rust Ram
    {{-24,-24,-24,-24,-24,-24,-24,-24},100,100,100,true}, // 40 Lamp Moth
    {{-20,-20,-20,-20,-20,-20,-20,-20},100,100,100,true}, // 41 Coin Snatcher
    {{-20,-20,-20,-20,-20,-20,-20,-20},100,100,100,true}, // 42 Copper Wasp
    {{-15,-13,-16,-17,-17,-88,-4,40},100,0,100,true}, // 43 Tar Coil
    {{25,22,27,25,5,15,-33,-2},100,100,100,true}, // 44 Rook Pangolin
    {{25,22,27,25,5,15,-33,-2},100,100,100,true}, // 45 Scarlethook
    {{23,36,26,8,12,18,15,-20},100,100,100,true}, // 46 Courtyard Gryphon
    {{20,20,24,6,6,60,-33,3},100,100,100,true}, // 47 Tower Drake
    {{0,-6,-12,0,0,-4,40,-40},100,100,100,true}, // 48 Treasure Maw
    {{20,20,24,21,24,20,18,40},100,0,100,true}, // 49 Vault Bat
    {{-24,-22,-25,-24,-24,-24,-24,-24},100,100,100,true}, // 50 Orchard Stag
    {{-24,-22,-25,-24,-24,-24,-24,-24},100,100,100,true}, // 51 Apple Sawfly
    {{-24,-22,-25,-24,-24,-24,-24,-24},100,100,100,true}, // 52 Windfall Boar
    {{-28,-28,-42,-28,-28,-28,-28,-28},100,100,100,true}, // 53 Redwick
    {{0,0,0,-20,0,35,0,0},100,100,100,true}, // 54 Cider Owl
    {{2,5,1,2,-2,-7,-2,-2},100,100,100,true}, // 55 Barrel Beetle
    {{-17,-15,-17,-17,-14,-22,-13,-14},100,100,100,true}, // 56 Shingle Mole
    {{20,25,80,-40,0,-5,-40,-2},100,100,100,true}, // 57 Crate Crawler
    {{-20,-18,-40,-23,-20,-40,-22,-20},100,100,100,true}, // 58 Grain Rat
    {{-20,-18,-40,-23,-20,-40,-22,-20},100,100,100,true}, // 59 Cellar Rat
    {{20,15,22,20,20,22,16,-22},100,0,0,true}, // 60 Ice Prowler
    {{0,-2,2,0,0,72,4,0},0,100,0,true}, // 61 Kiln Calf
    {{0,3,-8,-2,0,-3,1,4},100,100,100,true}, // 62 Jackdaw
    {{0,3,-8,-2,0,-3,1,4},100,100,100,true}, // 63 Jackdaw Caller
    {{-20,-19,-38,-20,-16,-22,23,-14},100,100,100,true}, // 64 Moon Prowler
    {{-20,-19,-24,-22,-20,-26,-12,-22},100,100,100,true}, // 65 Timber Tusk
    {{40,8,62,46,20,18,23,20},0,100,100,true}, // 66 Stoneclaw
    {{22,-12,45,26,0,-3,5,0},0,100,100,true}, // 67 Pebbleclaw
    {{-20,-24,-18,-16,-20,-25,-15,-20},100,100,100,true}, // 68 Reed Beetle
    {{32.1f,25.8f,31.2f,31.1f,29.1f,30.4f,23.6f,28.2f},100,100,100,true}, // 69 Redthread
    {{6.737f,7.497f,7.022f,6.068f,18.519f,7.497f,16.949f,19.779f},100,100,100,true}, // 70 Sedge Mantis
    {{28,24,29,29,6,22,18,-27},100,100,100,true}, // 71 Sootscale
    {{-13,-13,-15,-13,-15,-40,-13,-15},100,0,100,true}, // 72 Reed Toad
    {{-13,-13,-15,-13,-15,-40,-13,-15},100,0,100,true}, // 73 Bounding Goat
    {{-13,-13,-15,-13,-15,-40,-13,-15},100,0,100,true}, // 74 Mire Heron
    {{0,3,-4,-2,0,-38,-2,4},100,0,100,true}, // 75 Old Ram
    {{-40,-38,-44,-43,-40,-46,-42,-38},100,0,100,true}, // 76 Bog Basilisk
    {{-40,20,-52,-96,5,-95,5,5},100,0,100,true}, // 77 Muck Slug
    {{-20,-18,-22,-21,-20,-24,-18,-22},100,100,100,true}, // 78 Mirrorling
    {{-2,-2,-4,-2,-2,-2,-2,-2},100,100,100,true}, // 79 Tide Eel
    {{-26,-26,-44,-26,-18,-110,-18,-18},100,0,100,true}, // 80 Nest Bat
    {{-20,0,-42,-40,-5,-280,3,2},100,0,100,true}, // 81 Salt Grub
    {{40,5,42,38,0,38,43,6},0,0,0,true}, // 82 Abbey Mammoth
    {{25,18,25,25,6,20,-36,24},100,100,100,true}, // 83 Bell Crab
    {{25,18,25,25,6,20,-36,24},100,100,100,true}, // 84 Chapel Ram
    {{-20,-19,-23,-21,44,0,-2,44},100,100,100,true}, // 85 Tide Singer
    {{44.138f,40.369f,44.138f,46.383f,39.4f,40.369f,33.847f,42.025f},100,100,100,true}, // 86 Slate Prowler
    {{-40,-20,-72,-78,0,-120,5,3},100,0,100,true}, // 87 Pearl Grub
    {{0,0,-5,2,0,-4,-2,43},100,100,100,true}, // 88 Ceiling Maw
    {{80,79,80,80,74,-110,74,82},0,0,0,true}, // 89 Brine Slime
    {{20,-20,22,40,0,15,40,42},0,0,0,true}, // 90 Chalk Rattler
    {{20,-20,22,40,0,15,40,42},0,0,0,true}, // 91 Bonequill
    {{20,-20,22,40,0,15,40,42},0,0,0,true}, // 92 Hookwing
    {{20,-20,22,40,0,15,40,42},0,0,0,true}, // 93 Marrow Beetle
    {{25,-15,27,45,5,22,45,47},0,0,0,true}, // 94 Crimson Shears
    {{20,-20,20,40,0,15,40,42},0,0,0,true}, // 95 Rolling Ribs
    {{20,-20,22,40,0,15,40,42},0,0,0,true}, // 96 Skull Avalanche
    {{0,2,-4,-2,0,42,5,5},100,100,100,true}, // 97 Kiln Newt
    {{-13,-13,-15,-13,-15,43,-13,-15},100,100,100,true}, // 98 Flint Ram
    {{20,18,40,-16,0,5,65,2},100,0,100,true}, // 99 Crucible Worm
    {{40,35,45,45,2,65,65,60},0,0,0,true}, // 100 Coal Spark
    {{28,24,29,29,6,22,18,-27},100,100,100,true}, // 101 Soot Tusk
    {{0,2,-6,-2,0,-38,44,3},100,100,100,true}, // 102 Frostfang
    {{0,-1,3,1,0,20,18,-43},100,100,100,true}, // 103 Glass Scale
    {{0,-1,3,1,0,20,18,-43},100,100,100,true}, // 104 Glass Mantis
    {{20,18,24,20,4,20,18,-38},100,100,100,true}, // 105 Hearth Moth
    {{-40,-38,-42,-41,-20,-23,-18,0},100,100,100,true}, // 106 Rime Mole
    {{-20,-18,-24,-22,0,-40,-2,32},100,100,100,true}, // 107 Glass Hound
    {{-20,-46,-18,20,0,-6,-3,3},100,0,100,true}, // 108 Drain Crawler
    {{20,19,22,21,0,20,15,-26},100,100,100,true}, // 109 Starlit Beetle
    {{20,19,22,21,0,20,15,-26},100,100,100,true}, // 110 Starquill
    {{20,19,22,21,0,20,15,-26},100,100,100,true}, // 111 Starlit Hart
    {{32.302f,31.999f,31.19f,29.12f,33.665f,31.999f,35.234f,33.665f},100,100,100,true}, // 112 Young Star Eel
    {{-20,-18,-24,-22,0,-2,4,2},100,100,100,true}, // 113 Locksmith Spider
    {{20,20,22,0,0,22,-40,-2},100,100,100,true}, // 114 Sluice Crawler
    {{-26,-26,-44,-26,-18,-110,-18,-18},100,0,100,true}, // 115 Drain Rat
    {{20,-12,32,26,0,46,48,6},0,0,0,true}, // 116 Copper Gryphon
    {{-20,35,-38,-44,0,-5,2,-8},100,0,100,true}, // 117 Palm Beast
    {{7.504f,8.829f,7.504f,8.829f,24.612f,8.829f,26.737f,26.25f},100,100,100,true}, // 118 Mint Bat
    {{40,5,42,38,0,38,43,6},0,0,0,true}, // 119 Sluice Mammoth
    {{-20,-18,-22,-21,-20,-24,-18,-2},100,100,100,true}, // 120 Rook Owl
    {{25,22,27,25,5,15,-33,-2},100,100,100,true}, // 121 Crescent Lynx
    {{23,36,26,8,12,18,15,-20},100,100,100,true}, // 122 Iron Gryphon
    {{23,36,26,8,12,18,15,-40},100,100,100,true}, // 123 Golden Crane
    {{-20,-19,-21,-22,44,-105,3,0},100,100,100,true}, // 124 Cloud Moth
    {{-20,-19,-21,-22,44,-105,3,0},100,100,100,true}, // 125 Wax Spider
    {{55,50,57,57,80,55,57,58},0,0,0,true}, // 126 Gemtail
    {{-20,-19,-22,-20,40,0,2,0},100,100,100,true}, // 127 Cloud Owl
    {{17.655f,14.487f,21.812f,18.03f,23.83f,14.487f,19.423f,16.535f},100,100,100,true}, // 128 Page Wasp
    {{20,20,22,0,2,41,-40,-2},100,100,100,true}, // 129 Cliff Whelp
    {{20,20,22,0,2,41,-40,-2},100,100,100,true}, // 130 Chain Viper
    {{20,20,22,0,40,20,-40,3},100,100,100,true}, // 131 Viper Piper
    {{70,52,73,73,20,62,62,58},0,0,0,true}, // 132 Shale Skink
    {{42.167f,41.916f,45.992f,41.265f,40.555f,41.916f,38.232f,38.232f},100,100,100,true}, // 133 Kite Beetle
    {{70.88f,69.726f,70.781f,70.103f,70.69f,69.726f,66.408f,67.433f},100,100,100,true}, // 134 Flint
    {{23.2f,23.2f,24.8f,12,60,61.6f,37.6f,82.4f},0,0,0,true}, // 135 Nightfin Whelp
    {{-20,-24,-18,-16,-20,-25,-15,-20},100,100,100,true}, // 136 Pinecone
    {{-20,-24,-18,-16,-20,-25,-15,-20},100,100,100,true}, // 137 Frostleaf Hart
    {{-20,-24,-18,-16,-20,-25,-15,-20},100,100,100,true}, // 138 Pine Ember
    {{0,5,-3,-6,0,-22,2,5},100,100,100,true}, // 139 Pine Wolf
    {{5,10,2,-2,5,-16,7,7},100,100,100,true}, // 140 Alpha Wolf
    {{22,18,24,20,2,18,-16,2},100,100,100,true}, // 141 Mill Boar
    {{22,18,24,20,2,18,-16,2},100,100,100,true}, // 142 Timberquill
    {{-43,-39,-85,-42,-40,-90,-38,-40},100,100,100,true}, // 143 Jackdaw Chick
    {{18,2,38,14,4,45,-75,-2},100,100,100,true}, // 144 Jackdaw Raker
    {{18,2,38,14,4,45,-75,-2},100,100,100,true}, // 145 Quill Crow
    {{5,8,8,8,2,-44,80,43},0,100,0,true}, // 146 Birch Spirit
    {{-4,-6,-2,2,0,-95,4,4},100,100,100,true}, // 147 Bog Fly
    {{-20,-40,-19,-18,0,-21,-17,40},0,0,0,true}, // 148 Marl Mole
    {{-20,-40,-19,-18,0,-21,-17,40},0,0,0,true}, // 149 Marl Spinner
    {{17,22,18,15,-2,4,-18,72},0,0,0,true}, // 150 Clayback
    {{25,22,27,25,5,15,-33,-12},100,100,100,true}, // 151 Flag Crane
    {{-15,-13,-18,-12,40,22,25,-20},0,0,0,true}, // 152 Dust Seraph
    {{-40,-37,-105,-44,-40,-45,-38,-98},100,100,100,true}, // 153 Hill Owl
    {{22,8,24,21,9,22,20,-11},100,100,100,true}, // 154 Gilt Beetle
    {{22,8,24,21,9,22,20,-11},100,100,100,true}, // 155 Gilt Wasp
    {{22,8,24,21,9,22,20,-11},100,100,100,true}, // 156 Sunsteel Mantis
    {{16,14,17,4,22,37,8,23},0,0,0,true}, // 157 Arcade Hart
    {{-2,3,-5,-20,21,-26,-2,65},100,100,100,true}, // 158 Reed Locust
    {{-22,-19,-38,-22,-20,-26,-15,-18},100,100,100,true}, // 159 Brass Rat
    {{-20,-19,-22,-20,40,0,2,0},137,102,188,true}, // 160 West Reflection
    {{-20,-19,-22,-20,40,0,2,0},137,102,188,true}, // 161 East Reflection
    {{-20,-19,-22,-20,40,0,2,0},137,102,188,true}, // 162 North Reflection
    {{-20,-19,-23,-21,44,0,-2,44},137,137,137,true}, // 163 Choir Singer
    {{-20,-19,-23,-21,44,0,-2,44},137,137,137,true}, // 164 Choir Soloist
    {{-20,18,-23,-34,44,0,-2,44},137,137,137,true}, // 165 Choir Bass
    {{15,14,18,16,10,8,-12,35},673,0,139,true}, // 166 Lantern Scout
    {{15,14,18,16,5,8,-12,35},673,0,139,true}, // 167 Lantern Captain
    {{50,50,50,50,5,0,0,0},0,0,0,true}, // 168 Glass Double
    {{-20,-18,-22,-20,47,2,4,73},333,0,333,true}, // 169 Pell the Younger
    {{-4,-6.6f,-2.7f,-27.4f,-17,15.5f,-70.3f,-30},336,336,205,true}, // 170 Rainwing
    {{5,10,2,-2,5,-16,7,7},260,260,260,true}, // 171 Snowfang
    {{0,5,-3,-6,0,-22,2,5},260,260,260,true}, // 172 Slate Wolf
    {{0,5,-3,-6,0,-22,2,5},260,260,260,true}, // 173 Snow Wolf
    {{-28,-26,-30,-34,2,-19,-27,-27},260,260,260,true}, // 174 Olav the Mill Ox
    {{0,1,-18,-2,20,78,22,17},260,0,0,true}, // 175 Pitch Larva
    {{19.201f,17.006f,19.201f,20.289f,30.197f,17.006f,20.119f,18.698f},260,260,260,true}, // 176 Sun Keeper
    {{19.201f,17.006f,19.201f,20.289f,30.197f,17.006f,20.119f,18.698f},260,260,260,true}, // 177 Moon Keeper
    {{-15,-13,-18,-12,40,22,25,-20},0,0,0,true}, // 178 Veil Moth
    {{-15,-13,-18,-12,40,22,25,-20},0,0,0,true}, // 179 Gloaming Moth
    {{42.219f,38.471f,43.463f,41.854f,35.095f,38.741f,33.152f,37.025f},100,100,100,true}, // 180 Cairn Beetle
    {{17.548f,15.666f,16.987f,16.906f,23.774f,15.666f,22.961f,23.449f},100,100,100,true}, // 181 Amberwing
    {{21.691f,16.137f,27.556f,22.621f,14.529f,16.137f,14.529f,11.8f},100,100,100,true}, // 182 Hookquill
    {{44.61f,35.64f,44.847f,44.234f,36.121f,35.64f,34.922f,36.318f},100,100,100,true}, // 183 Rookbreaker
    {{8.5f,8.9f,8.5f,6.6f,27.6f,26.9f,23.4f,23.5f},100,100,100,true}, // 184 Salt Shade
    {{47.228f,44.345f,47.228f,45.89f,43.44f,44.345f,43.44f,45.24f},100,100,100,true}, // 185 Mossblade
    {{35.762f,37.231f,36.907f,37.266f,41.46f,37.231f,42.227f,45.794f},100,100,100,true}, // 186 Glass Owl
    {{39.69f,36.394f,39.69f,38.16f,35.36f,36.394f,35.36f,37.417f},100,100,100,true}, // 187 Ore Gnawer
    {{42.234f,40.488f,45.883f,44.954f,40.805f,40.488f,38.769f,38.769f},100,100,100,true}, // 188 Gilt Calf
    {{46.56f,42.547f,46.56f,45.687f,42.035f,42.547f,41.194f,35.087f},100,100,100,true}, // 189 Humming Scale
    {{32,25,35,35,24,20,72,68},0,0,110,true}, // 190 Stormplate Nymph
    {{27.289f,27.438f,27.289f,25.259f,21.664f,27.438f,22.264f,22.264f},100,100,100,true}, // 191 Cloud Ram
    {{8.232f,10.33f,9.868f,10.38f,16.371f,10.33f,17.467f,22.563f},100,100,100,true}, // 192 Prism Owl
};
constexpr const Profile &profile(int k,int phase) {
    // Rainwing takes the first volley for Elder Plume. Paired
    // fighters retain their own body resistances when relaying damage.
    constexpr int missing=1;
    return k<0 || k>=CastCount ? profiles[missing] :
           k==19 && phase==1 ? profiles[170] : profiles[k];
}
constexpr float reduction(int k,int phase,Type type) {
    if(type>=Type::Bleed)return 0.f;
    // The moth takes less of every damage type after ignition.
    constexpr float moth[]={53,53.47f,44.54f,52.06f,62.4f,89.66f,63.34f,60.99f};
    if(k==25 && phase>=2)return moth[int(type)];
    if(k==29 && phase>=2 && type==Type::Dark)return 72.f;
    if(k==6 && phase>=2 && type==Type::Magic)return 5.f;
    if(k==3 && phase>=2 && type<=Type::Thrust) {
        constexpr float palm[]={-40,-20,-75,-75};
        return palm[int(type)];
    }
    return profile(k,phase).absorption[int(type)];
}
// A normal hit already paid the target's Nova defense. Preserve that
// baseline while comparing each alternate damage type on the same body.
// Limit the bonus on exceptionally soft tissue, keep absolute immunity.
constexpr float multiplier(int k,int phase,Type type) {
    if(type>=Type::Bleed || type==Type::Standard)return 1.f;
    const float base=100.f-reduction(k,phase,Type::Standard);
    const float fraction=(100.f-reduction(k,phase,type))/(base>0.f?base:100.f);
    return fraction<0.f?0.f:fraction>2.60f?2.60f:fraction;
}
constexpr bool completeProfiles() {
    int used=0;
    for(const auto &p:profiles)if(p.defined) {
        ++used;
        for(int j=0;j<8;++j) {
            const float n=p.absorption[j];
            // The exposed Salt Grub is uniquely vulnerable to fire.
            if(&p==&profiles[81] && j==int(Type::Fire)) {
                if(n!=-280.f)return false;
            } else if(n>100 || n< -120)return false;
        }
    }
    return used==186;
}
static_assert(completeProfiles());
}
