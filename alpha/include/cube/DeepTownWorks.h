#pragma once
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/SoundIds.h"
#include <algorithm>
#include <cmath>

namespace cube::deep_work {

// Each shuffle deals all six materials before another can occur. Index zero
// through five belongs to the second set, six through eleven to the third.
struct Court {
    const char *gallery, *keeper;
    const wchar_t *advice;
    int race, skill, call, blow, delay;
    bool physical;
    unsigned char light[3], device[7];
};
inline constexpr Court courts[]={
    {"The Splinter Yard","Splinter Mason",L"The mason breaks two diagonal seams. The little square between them stays quiet.",
     RaceRockling,AbilityThrowRock,SoundMagic02,SoundSlamGround,100,true,{157,206,214},{4,10,17,10,4,10,17}},
    {"The Riveting Floor","Rivet Knuckle",L"Two heads of the press fall beside the center nail. Step into the space between the rivets.",
     RaceOgre,AbilitySmash,SoundLever,SoundShieldSlam,165,true,{216,174,102},{27,10,10,31,4,4,14}},
    {"The Lower Sill","Silljaw",L"The sill draws two curved wakes around the crocodile. The old towpath passes behind its tail.",
     RaceCrocodile,AbilityTailStrike,SoundStepWater3,SoundWatersplashHit,155,true,{128,198,180},{17,10,4,10,17,10,4}},
    {"The Wax Orchard","Wax Choir",L"Watch the empty space between the three wax cups. The hornet sings into the full cells.",
     RaceHornet,AbilityMonsterCharge,SoundSwirl,SoundAbsorb,175,false,{222,196,116},{10,17,10,4,10,17,10}},
    {"The Clinker Bed","Kiln Runner",L"The beetle lights a dogleg at the clinker bed. Dry grey stone inside the bend stays cool.",
     RaceFireBeetle,AbilityFireExplosion,SoundFireball,SoundFireTrap,110,false,{234,143,82},{17,16,28,4,7,1,17}},
    {"The Index of Veils","Veiled Index",L"Three hanging leaves close in order. Walk past the blank page before the ink descends.",
     RaceFrightener,AbilityScream,SoundLichScream,SoundChannelHit,180,false,{177,157,204},{28,18,17,17,17,17,31}},
    {"The Rime Lapidary","The Rime Lap",L"The turner's cold lens leaves a little round eye at its center. Wait there until the glass sings twice.",
     RaceSnowGolem,AbilityQuake,SoundMagic02,SoundChannelHit,170,false,{166,220,224},{14,17,21,21,17,14,4}},
    {"The Bronze Lathe","Bronze Turner",L"The bronze axle casts two square turns into the floor. Cut across the open corner.",
     RaceGolem,AbilityRockFist,SoundDropCoin,SoundSlamGround,140,true,{195,160,104},{14,17,23,21,29,17,14}},
    {"The Blind Intake","Blue Inlet",L"The bellmouth pours to either side of the dry rib. After the first gush the current changes banks.",
     RaceSpitter,AbilityWaterSalvo,SoundWatersplash,SoundWatersplashHit,90,false,{123,197,204},{4,14,21,21,21,10,4}},
    {"The Heartwood Split","Elm Borer",L"The old beetle follows a curling gallery. Stand where the two bends part, then move behind its cutting head.",
     RaceBarkBeetle,AbilityHeadbutt,SoundSwirl,SoundSmashHit2,125,true,{174,184,114},{24,20,10,5,6,12,8}},
    {"The Antler Kilns","Coalrack Stag",L"An ember runs up the beam, then divides at the tine. Cross behind the fork when you see the two tips glow.",
     RaceCinderHart,AbilityHornCharge,SoundFireHit,SoundFireTrap,110,true,{219,150,98},{17,17,10,14,4,4,4}},
    {"The Marrow Scriptorium","Bone Scribe",L"The scribe underlines a row, then draws the long stroke through it. Read the blank margin from the side.",
     RaceSkeleton,AbilitySmash,SoundDropItem,SoundSlamGround,155,true,{188,183,159},{17,31,4,4,31,4,31}}
};
inline int which(int floor,int theme) {
    return floor<6 || floor>=14 || theme<0 || theme>=6?-1:((floor/6)-1)*6+theme;
}
inline int born(int floor,int theme,int race) {
    const int i=which(floor,theme);
    return i>=0 && courts[i].race==race?i:-1;
}
inline bool emblem(int i,int x,int z) {
    return x>=-2 && x<=2 && z>=0 && z<7 && ((courts[i].device[z]>>(x+2))&1);
}

// Shafts are oriented at the target at commitment. The warning and the hit
// use exactly this same footprint while the keeper can still be staggered.
inline bool stroke(int i,int beat,float a,float side,float reach) {
    const float b=std::abs(side),radius=a*a+side*side;
    if(radius>260.f)return false;
    const float hand=beat%2?-1.f:1.f;
    const float bank=side*hand;
    switch(i) {
    case 0: return a>-3 && a<14 && std::abs(b-(beat%2?6.f-.28f*a:2.f+.43f*a))<1.55f;
    case 1: return std::hypot(a-(beat%2?5.f:reach),b-(beat%2?2.4f:5.3f))<2.9f;
    case 2: return a>-4 && bank>-.3f && std::abs(std::sqrt(radius)-(beat%2?7.f:11.f))<1.85f;
    case 3: return std::hypot(a-(beat%2?3.f:10.f),b-4.6f)<2.8f || std::hypot(a-(beat%2?12.f:2.f),side)<2.4f;
    case 4: return a>=0 && a<14 && (a<6?b<1.65f:std::abs(bank-std::min(5.f,(a-5.f)*1.23f))<1.65f);
    case 5: return a>1 && a<14 && (std::abs(a-4.f)<1.35f && b<8 || std::abs(a-10.f)<1.55f && bank<0 && bank>-8);
    case 6: return std::abs(std::sqrt(radius)-(beat%2?11.f:5.5f))<1.8f && !(a<0 && b<2);
    case 7: return std::abs(std::max(std::abs(a-3.f),b)-(beat%2?7.f:4.4f))<1.35f && !(a<1 && bank>1);
    case 8: return a>0 && a<15 && bank>1.8f && bank<3.f+.58f*a;
    case 9: return a>-2 && a<15 && std::abs(bank-(a<6?.55f*a:6.6f-.55f*a))<1.5f;
    case 10:return a>0 && a<15 && (a<6?b<1.55f:std::abs(b-(a-5.f)*.78f)<1.55f);
    default:return beat%2 ? a>-2 && a<15 && b<1.65f : (std::abs(a-3.f)<1.35f || std::abs(a-10.f)<1.35f) && b<8.2f;
    }
}
}
