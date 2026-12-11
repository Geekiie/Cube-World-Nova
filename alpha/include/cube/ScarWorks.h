#pragma once
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/SoundIds.h"
#include "cube/Item.h"
#include <algorithm>
#include <string>
#include <cstdint>
#include <cmath>
namespace cube { namespace scarworks {
struct Work {
    const char *name;
    const wchar_t *reading;
    int race,habitat,attack,answer,warn,impact;
    unsigned char color[3];
    unsigned char seal[7];
};
// These tiled crests also appear at the guardian's feet. Each is five
// squares wide, drawn from bottom to top beside the real winding chain.
inline constexpr Work works[]={
    {"Capstan Ox",L"The hauling yoke leaves two ruts. Cross between the chains when the capstan turns.",
     RaceMinotaur,1,AbilityHornCharge,AbilityStomp,SoundLever,SoundShieldSlam,{215,164,78},{14,17,21,17,14,4,14}},
    {"Siltback",L"White shells mark the old tide. The break in each wave faces the sheltered quay.",
     RaceSeaCrab,2,AbilityShellSpin,AbilityWaterSplash,SoundStepWater3,SoundWatersplashHit,{117,205,192},{17,10,4,14,31,10,17}},
    {"Weir Glasswing",L"The aqueduct drops its spill through three round mouths. Look for dry stone between them.",
     RaceDjinn,0,AbilityWaterSalvo,AbilityRetreat,SoundMagic02,SoundWatersplash,{123,215,237},{17,17,21,21,31,17,31}},
    {"Fluewarden",L"Three mouths in the fallen chimney breathe in turn. The paving stays cool between their straight orange drafts.",
     RaceEmberGolem,4,AbilityFireRay,AbilityFireExplosion,SoundFireHit,SoundFireTrap,{242,138,75},{21,21,21,31,14,10,10}},
    {"Ribvault Horn",L"Follow the pale ribs to the broken end. The great horn sweeps across the flanks and leaves a gap beside the spine.",
     RaceSaurian,5,AbilityTailStrike,AbilityHeadbutt,SoundLichScream,SoundSlamGround,{211,196,157},{4,21,14,21,14,21,4}},
    {"Lens Wraith",L"A loose stone in the star lens turns one ray aside. Its reflection falls beyond the foot of the lens.",
     RaceLich,0,AbilityTeleport,AbilityWaterSplash,SoundMagic02,SoundChannelHit,{174,168,236},{4,14,17,21,17,14,4}},
    {"Pilgrim's Thorn",L"The terrace roots climb in steps. A traveler behind the oldest root can wait for the rising thorns to pass.",
     RaceDevourer,3,AbilityScream,AbilityStomp,SoundSwirl,SoundSmashHit2,{168,200,113},{1,3,6,12,24,16,31}},
    {"Copper Cyclops",L"The three bent rods lean toward their common foot. Their sparks fork where the rods meet.",
     RaceCyclops,1,AbilityThrowRock,AbilityRockFist,SoundDropCoin,SoundPoweredProjectileHit,{196,170,103},{4,21,21,14,4,4,14}},
    {"Lockjaw",L"A tooth is missing from each side of the sluice rack. The water meets the masonry at a right angle.",
     RaceTurtle,2,AbilityShellSpin,AbilityBite,SoundLever,SoundWatersplashHit,{110,182,184},{31,17,21,4,21,17,31}},
    {"Ash Bellows",L"Four braziers hung below the vault. Stand between their embers when the counterweight falls.",
     RaceEmberGolem,4,AbilityFireBeam,AbilityQuake,SoundFireHit,SoundSlamGround,{222,151,108},{17,27,21,17,17,14,4}}
};
inline int index(std::int64_t depth,int district) {
    return depth>0 && depth%10==0 && district>=0 && district<10?district:-1;
}
inline int tag(int index,int habitat) {return ((index+1)<<8)|habitat;}
inline int read(int tag) {
    const int i=(tag>>8)-1;
    return i>=0 && i<10 && (tag&255)==works[i].habitat?i:-1;
}
constexpr unsigned MantleMark=0x536f7200u;
inline constexpr const wchar_t *mantleNames[]={
    L"Capstan yoke",L"Siltback shell mantle",L"Glasswing diadem",L"Fluewarden's chimney harness",
    L"Ribvault crown",L"Wraith's ocular",L"Pilgrim's root lantern",L"Copper storm saddle",
    L"Lockjaw's rack",L"Bellows brazier"
};
inline std::string modelFile(int work) {
    return std::string(64,'z')+"-scar-work-"+std::to_string(work)+".cub";
}
inline int mantle(const Item &item) {
    if(item.category!=ItemCategoryShoulder || item.id!=ShoulderShoulderArmor ||
       item.modifier<MantleMark || item.modifier>=MantleMark+10)return -1;
    return int(item.modifier-MantleMark);
}
inline Item keepsake(int work,int level,int profession) {
    Item item;item.category=ItemCategoryShoulder;item.id=ShoulderShoulderArmor;
    item.material=profession==ClassWarrior?ItemMaterialIron:profession==ClassRogue?ItemMaterialCotton:
                  profession==ClassRanger || profession==ClassRunekeeper?ItemMaterialLinen:ItemMaterialSilk;
    item.modifier=MantleMark+work;item.level=short(std::clamp(level,1,32000));item.rarity=ItemRarityPurple;
    return item;
}
inline bool crest(int work,int x,int y) {
    return x>=-2 && x<=2 && y>=-3 && y<=3 && ((works[work].seal[y+3]>>(x+2))&1);
}
// Three discrete faces of each mechanism, in the orientation of the
// committed attack. The same predicate drives the visible cue and its hit.
inline bool struck(int work,int beat,float along,float side,float reach) {
    const float a=std::abs(along),b=std::abs(side),r=along*along+side*side;
    if(r>289.f)return false;
    switch(work) {
    case 0:return beat==0?(along>-3 && along<14 && std::abs(b-3.6f)<1.5f):beat==1?(a<2 && b<11):(along>0 && b<2.1f);
    case 1:return beat==0?(r>40 && r<83 && !(along<0 && b<3)):beat==1?(along>0 && std::abs(r-141)<28):(a<2 && b<9);
    case 2:return beat==0?(along>3 && a<15 && std::abs(std::abs(side)-4.5f)<1.7f):beat==1?(a<3 && b<12):std::hypot(along-reach,side)<4;
    case 3:return beat==0?(along>-2 && along<15 && (b<1.35f || std::abs(b-6.f)<1.35f)):beat==1?(along>3 && along<16 && std::abs(b-3.2f)<1.55f):(a<2.3f && b<12);
    case 4:return beat==0?(b>2.8f && b<11 && std::abs(a+b*.57f-7.2f)<1.65f):beat==1?(along>0 && along<14 && b<2.05f):(r>21 && r<67 && along<4);
    case 5:return beat==0?(along>0 && along<15 && std::abs(b-along*.6f)<1.4f):beat==1?(std::abs(std::hypot(along-reach,side)-4)<1.45f):(b<1.35f && along>0);
    case 6:return beat==0?(along>=0 && along<13 && b<8 && std::abs(along-3.f*b)<2.f):beat==1?(along>0 && along<12 && b<2.3f):(r>=65 && r<127);
    case 7:return beat==0?(along>=0 && along<14 && (along<5?b<1.6f:std::abs(b-(along-5.f)*.7f)<1.65f)):beat==1?(a+b<6):(std::abs(std::hypot(along-reach,side)-5)<1.4f);
    case 8:return beat==0?(a<9 && b<9 && ((along>0 && b<1.6f) || (side>0 && a<1.6f))):beat==1?(along>4 && along<9 && b<10):(along>-3 && along<14 && std::abs(b-5)<1.65f);
    default:return beat==0?(std::abs(a-5)<2.1f && std::abs(b-5)<2.1f):beat==1?(along>0 && along<15 && b<2):(a+b>7 && a+b<11);
    }
}
} }
