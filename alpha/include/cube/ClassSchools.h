#pragma once
#include "cube/WollayCombat.h"
namespace cube::schools {
enum School { RockFist, HeroicShout, Entangle, RunningSnare, CinderBind, RimeBind,
              Assassinate, ShadowBind, Stoneward, GuidingRune, Count };
struct Lesson { const char *icon; const wchar_t *name; const wchar_t *description; };
inline constexpr Lesson lessons[Count]={
    {"school-rock-fist.png",L"Rock Fist",L"Drive through a line of enemies with a stone fist."},
    {"school-heroic-shout.png",L"Heroic Shout",L"Call nearby enemies to you and steady your allies over time."},
    {"school-entangle.png",L"Entangle",L"Fire a rooted vine that winds around one enemy."},
    {"school-running-snare.png",L"Running Snare",L"Snare one pursuer. A short burst of speed lets you change your firing lane."},
    {"school-cinder-bind.png",L"Cinder Bind",L"Hot bands bite once and hold one enemy. A shield can stop their bite."},
    {"school-rime-bind.png",L"Rime Bind",L"Frost holds one enemy. The most wounded friend beside the ice gains a brief healing current."},
    {"school-assassinate.png",L"Assassinate",L"Leap behind one foe and land four successive stabs."},
    {"school-shadow-bind.png",L"Shadow Bind",L"Pin one enemy's shadow to the ground along your cast."},
    {"school-stoneward.png",L"Stoneward",L"Charge through foes. Your first landed contact lends a short ward to a nearby companion or yourself."},
    {"school-guiding-rune.png",L"Guiding Rune",L"Bind one enemy. Your rune links it to a wounded friend in sight and restores them over time."}
};
inline int school(int role,int spec) {
    if(role<ClassWarrior || role>ClassRunekeeper || spec<0 || spec>1) return -1;
    return 2*(role-ClassWarrior)+spec;
}
// Texture keys only. Saved skills and wire ability values keep their historical meaning.
inline constexpr int firstIcon=4096;
inline constexpr int firstMageIcon=firstIcon+Count;
inline constexpr const char *elements[]={"fire","water","earth","electric"};
inline constexpr const char *casts[]={"swirl","vortex","bolt","burst","wand","salvo"};
inline int iconKey(int role,int spec,int ability) {
    if(role==ClassMage && spec>=0 && spec<4) {
        int cast=-1;
        switch(ability) {
        case AbilityFireSwirl:case AbilityWaterSwirl:cast=0;break;
        case AbilityFireVortex:case AbilityWaterVortex:cast=1;break;
        case AbilityBraceletFirebolt:case AbilityBraceletWaterDrop:cast=2;break;
        case AbilityFireball:case AbilityWaterSplash:cast=3;break;
        case AbilityWandFirebolt:case AbilityWandWaterDrop:cast=4;break;
        case AbilityFireSalvo:case AbilityWaterSalvo:cast=5;break;
        }
        if(cast>=0)return firstMageIcon+6*spec+cast;
    }
    const int s=school(role,spec);
    return s>=0 && ability==fourthArt(role,spec)?firstIcon+s:ability;
}
inline constexpr int restraint(bool boss) {
    return boss?900:3500;
}
}
