#pragma once
#include "cube/VigilRules.h"
namespace cube::vigil::goods {
struct Placement {short x,y; Id item; int amount;};
// Slot numbers are persisted. Append new placements, never reorder them.
inline constexpr Placement caches[Count][14]={
    {{-149,63,Soul0,1}, {-112,314,Small,2}, {64,-160,Bomb,5}}, // 0
    {{-3,104,Bone,2}, {-173,26,Prism,6}, {96,151,Ember,1}, {53,-7,Soul1,1}}, // 1
    {{-288,178,Small,4}, {101,172,Hunter,2}, {102,-191,Raw,1}, {-93,212,PineGold,2}, {81,127,Soul2,1}}, // 2
    {{-231,-91,UndertakerDust,1}, {-167,230,Soot,1}, {-81,123,Small,4}, {80,76,CoalBundle,3}, {-193,31,Branch,2}, {-81,-82,BloodMoss,2}, {91,-63,Leda,1}, {242,18,Soul3,1}}, // 3
    {{211,35,Reedwatch,1}, {-161,31,Small,2}, {-163,116,Sharp,1}, {243,127,Purple,3}, {0,-75,Blossom,1}, {-54,-221,Soul4,1}}, // 4
    {{-183,292,GuardianDust,1}, {-188,137,Large,2}, {-178,-43,Duel,2}, {71,-120,Blessed,1}, {101,69,Soul32,1}, {-81,58,Buckle,1}, {75,116,Soul5,1}}, // 5
    {{-33,-182,DreamerDust,1}, {-277,59,Sage,1}, {-18,218,Large,2}, {-176,26,Venom,1}, {-50,-167,PineRot,3}, {154,29,Soul23,1}, {0,-78,Soul6,1}}, // 6
    {{-147,39,BarrowDust,1}, {-139,-117,Large,4}, {-132,86,Rouge,3}, {-80,36,Kukri,4}, {88,183,Heavy,1}, {211,283,DrifterDust,1}, {-56,-158,Soul7,1}}, // 7
    {{68,-127,Large,4}, {-72,33,Chaos,1}, {301,15,Soul22,1}, {61,68,RedPellet,2}, {-47,201,Soul8,1}}, // 8
    {{145,184,SluiceDust,1}, {-186,-45,Chunk,2}, {-263,89,Simple,1}, {-15,247,Bud,2}, {321,228,Rime,3}, {43,83,Pip,1}, {71,-171,Soul9,1}}, // 9
    {{70,272,CaravanDust,1}, {-139,56,Starwell,1}, {-27,216,Chunk,2}, {-93,133,Lightning,1}, {-55,-15,Twinkle,3}, {4,79,Soul10,1}}, // 10
    {{76,22,Glasskiln,1}, {-210,-45,WardenDust,1}, {101,-131,Saffron,1}, {-204,100,Chunk,2}, {-123,-72,Dark,1}, {-10,71,Hidden,1}, {173,134,Rilla,1}, {187,-51,Soul11,1}}, // 11
    {{-151,-160,Chunk,2}, {-172,-9,Scale,3}, {-146,117,GoldCoin,2}, {-21,177,Purge,2}, {111,38,Soul12,1}}, // 12
    {{176,159,Chunk,2}, {30,67,Refined,1}, {2,-216,Ember,2}, {-137,-190,Soul13,1}}, // 13
    {{-229,117,Chunk,4}, {-140,15,Twinkle,5}, {50,182,Slab,1}, {0,-77,Soul14,1}}, // 14
    {{-13,200,Slab,1}, {-123,135,Crystal,1}, {-10,67,Scale,6}, {169,153,Divine,1}, {91,27,Alder,1}, {25,-104,Soul15,1}}, // 15
    {{-53,-185,Chunk,4}, {184,-41,HollowGem,1}, {28,92,Twinkle,3}, {-107,-128,Soul16,1}}, // 16
    {{-33,142,Fragment,1}, {-190,101,Slab,1}, {-26,88,Ember,2}, {0,-98,Sable,1}, {38,-247,Soul17,1}}, // 17
    {{-33,137,Chunk,4}, {206,-29,Twinkle,4}, {59,-20,Scale,6}, {-170,-131,Soul18,1}}, // 18
    {{163,-151,KiteHunterDust,1}, {-130,126,Slab,1}, {11,51,Urn,4}, {142,-73,GoldBundle,3}, {-35,-124,Soul19,1}}, // 19
    {{-33,183,Ember,2}, {-33,117,Divine,1}, {117,78,Soul20,1}}, // 20
    {{172,44,Captain,1}, {201,157,Slab,1}, {-269,107,Rime,3}, {-35,84,Bud,3}, {-55,-129,Soul20,1}}, // 21
    {{72,197,Slab,1}, {-75,87,Twinkle,5}, {94,91,Hidden,1}, {107,-82,Soul20,1}}, // 22
    {{138,184,Slab,1}, {-47,129,Brew,2}, {-65,9,Soul20,1}}, // 23
    {{-91,149,Scale,5}, {-160,-75,Slab,1}, {-83,-54,MidwifeDust,1}, {174,-92,Soul20,1}}, // 24
    {{-182,83,Chunk,4}, {231,76,Twinkle,3}, {52,76,BlackBomb,4}, {-81,87,Soul20,1}}, // 25
    {{-33,165,Scale,4}, {-138,4,Slab,1}, {83,-81,RitualSpear,1}, {128,19,Soul20,1}}, // 26
    {{-19,218,Shiv,1}, {-37,61,Slab,1}, {232,114,DivineSpear,1}, {-108,-148,Soul20,1}}, // 27
    {{-217,-21,Slab,1}, {-32,65,Scale,5}, {111,112,Soul20,1}}, // 28
    {{121,188,Divine,1}, {-61,131,Slab,1}, {-147,-122,Soul20,1}}, // 29
};
inline constexpr Id memory[Count]={None,None,Soul25,Soul42,Soul21,Soul37,Soul35,Soul30,Soul41,Soul31,
    Soul24,None,Soul44,Soul36,Soul29,Soul43,Soul27,Soul26,None,Soul40,Soul39,None,None,Soul33,None,Soul38,None,None,Soul28,Soul34};
}
