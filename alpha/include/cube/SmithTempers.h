#pragma once
// Town smith tempers: a material property worked into a piece of gear by a town smith.
// The temper lives in Item::formulaCategory, which Alpha leaves unused on equipment, so it
// travels with the equipment in every entity update and the host, the owner and other peers
// apply the same effect. Each effect adds to an existing movement, guard, heat, stealth or
// lamp rule; worn pieces add up and every effect has a cap below the matching remedy.
#include "cube/BootWear.h"
#include "cube/Equipment.h"
#include "cube/Fieldcraft.h"
#include "cube/TownGuildGoods.h"
#include "cube/Mycology.h"
#include <algorithm>
#include <string>

namespace cube { namespace smithy {
constexpr unsigned Mark=0x534d0000u, MarkMask=0xffff0000u, WearMark=0x57450000u;
// Prospect (2.2.5) is the mining temper: worked from rockling lodestone, it makes an ore or
// crystal deposit give extra pieces when it breaks (World::dropLoot).
enum Temper { Lamplight, Bulwark, Tide, Grip, Ember, Hush, Antidote, Rime, Updraft, Stride, Prospect, TemperCount };
constexpr int MaxGrade=3, MaxReforges=3;
// The smith never makes or raises a piece above purple. Legendary gear stays a find.
constexpr int RarityCap=ItemRarityPurple;

inline bool marked(const Item &i) { return (unsigned(i.formulaCategory)&MarkMask)==Mark; }
inline bool gear(const Item &i) {
    return (i.category>=ItemCategoryWeapon && i.category<=ItemCategoryRing) || i.category==ItemCategoryLamp;
}
// Gear whose formulaCategory holds no other system's record. The boots' wear count is a
// cosmetic footprint and stays with the boot through a temper.
inline bool workable(const Item &i) {
    if(!gear(i))return false;
    const unsigned f=unsigned(i.formulaCategory);
    return f==0 || (f&MarkMask)==Mark || (i.category==ItemCategoryFeet && (f&0xffffff00u)==WearMark);
}
inline int temper(const Item &i) {
    if(!marked(i) || !gear(i))return -1;
    const int t=int((unsigned(i.formulaCategory)>>4)&15)-1;
    return t>=0 && t<TemperCount?t:-1;
}
inline int grade(const Item &i) { return temper(i)>=0?(std::min)(MaxGrade,int(unsigned(i.formulaCategory)&3)):0; }
inline bool rarityRaised(const Item &i) { return marked(i) && (unsigned(i.formulaCategory)&0x100u); }
inline int reforges(const Item &i) { return marked(i)?int((unsigned(i.formulaCategory)>>9)&3):0; }
inline void stamp(Item &i,int t,int g,bool raised,int reforged) {
    unsigned f=Mark;
    if(t>=0 && t<TemperCount && g>0)f|=unsigned(t+1)<<4|unsigned((std::min)(g,MaxGrade));
    if(raised)f|=0x100u;
    f|=unsigned(std::clamp(reforged,0,MaxReforges))<<9;
    i.formulaCategory=i.category==ItemCategoryFeet?boot_wear::stamp(int(f),boot_wear::miles(i)):int(f);
}
inline void setTemper(Item &i,int t,int g) { stamp(i,t,g,rarityRaised(i),reforges(i)); }

// The grade sum of one temper over the worn gear. A two-handed weapon counts once.
inline bool separateLeft(const Equipment &e) {return e.weaponLeft.category && !(e.weaponLeft.isTwoHanded() && e.weaponLeft==e.weaponRight);}
inline int worn(const Equipment &e,int t) {
    int sum=0;
    for(const Item *i:{&e.neck,&e.chest,&e.feet,&e.hands,&e.shoulder,&e.weaponRight,&e.ringLeft,&e.ringRight,&e.lamp})
        if(temper(*i)==t)sum+=grade(*i);
    if(temper(e.weaponLeft)==t && separateLeft(e))sum+=grade(e.weaponLeft);
    return sum;
}
inline float swim(const Equipment &e) { return 1.f+(std::min)(.24f,.06f*worn(e,Tide)); }
inline float stride(const Equipment &e) { return 1.f+(std::min)(.12f,.03f*worn(e,Stride)); }
inline float glide(const Equipment &e) { return 1.f+(std::min)(.15f,.04f*worn(e,Updraft)); }
inline float climbCost(const Equipment &e) { return 1.f-(std::min)(.45f,.10f*worn(e,Grip)); }
inline float burn(const Equipment &e) { return 1.f-(std::min)(.35f,.08f*worn(e,Ember)); }
inline float guard(const Equipment &e) { return 1.f-(std::min)(.35f,.08f*worn(e,Bulwark)); }
// Extra concealment per second while sneaking, and the extra fraction of elapsed time by
// which poison and frost slows wear off.
inline float hush(const Equipment &e) { return (std::min)(.05f,.012f*worn(e,Hush)); }
inline float antidote(const Equipment &e) { return (std::min)(1.f,.25f*worn(e,Antidote)); }
inline float rime(const Equipment &e) { return (std::min)(1.f,.25f*worn(e,Rime)); }
inline float lampReach(const Equipment &e) { return float((std::min)(24,6*worn(e,Lamplight))); }
// Extra pieces from one broken deposit: each worn grade (at most 3) gives a 45% chance of
// one more piece, decided by the deposit's own id so host and peers agree. Expected yield
// rises from 2 (Alpha's 1-3) to about 2.45 / 2.9 / 3.35 pieces at grade 1 / 2 / 3.
inline int prospectExtra(const Equipment &e,unsigned long long depositId) {
    const int g=(std::min)(MaxGrade,worn(e,Prospect));
    int extra=0;
    for(int k=0;k<g;++k) {
        unsigned h=unsigned(depositId>>(k*11))^unsigned(depositId>>32)^(0x9e3779b9u*unsigned(k+1));
        h^=h>>15;h*=0x2c1b3c6du;h^=h>>12;
        if(h%100u<45u)++extra;
    }
    return extra;
}

// The special materials a smith works. Fieldcraft specimen parts belong to their habitat;
// the index 9 specimen of each habitat is its warden or colossus and counts as a heart.
// Town guild trophies follow the creature they come from.
struct Part { int temper=-1; bool heart=false; };
inline Part part(const Item &i) {
    const int n=fieldcraft::itemIndex(i);
    if(n>=0 && n<fieldcraft::Count)return {n/10,n%10==9};
    // 2.2.8: an elder myconid's heartwood is a heart for the Fen ward (poison) temper; a
    // stalker's mycelium thread works Hush.
    if(const int mushroom=mycology::itemIndex(i);mushroom==mycology::Heartwood)return {Antidote,true};
    else if(mushroom==mycology::Thread)return {Hush,false};
    if(i.category==ItemCategoryMaterial && i.id>=guild::FirstTrophy && i.id<guild::FirstTrophy+guild::TrophyCount &&
       !i.modifier && !i.formulaCategory) {
        // wolf bat hornet green-slime blue-slime skeleton rockling crab frightener gnoll ogre
        // bark-beetle fire-beetle spitter crocodile zombie golem lich mammoth ember-golem
        // snow-golem mire-oracle cinder-hart lumen-moth
        // 2.2.5: rockling lodestone (was Lamplight) now works the Prospect (mining) temper;
        // Lamplight keeps the gem-mine specimen parts and lumen moth silk.
        constexpr signed char temper[guild::TrophyCount]={Stride,Hush,Antidote,Antidote,Tide,Hush,Prospect,Tide,
            Hush,Grip,Bulwark,Bulwark,Ember,Tide,Bulwark,Antidote,Bulwark,Hush,Rime,Ember,Rime,Antidote,Ember,Lamplight};
        const int k=i.id-guild::FirstTrophy;
        const bool heart=k==16 || k==17 || k==19 || k==20 || k==21;
        return {temper[k],heart};
    }
    return {};
}
inline bool plain(const Item &i) { return !i.modifier && !i.formulaCategory && !i.spiritCount && !i.flags; }
inline bool ironCube(const Item &i) {
    return i.category==ItemCategoryMaterial && i.id==MaterialItemCube && i.material==ItemMaterialIron && plain(i);
}
inline bool gem(const Item &i) {
    return i.category==ItemCategoryMaterial && i.id==MaterialItemNugget && plain(i) &&
           (i.material==ItemMaterialEmerald || i.material==ItemMaterialSapphire ||
            i.material==ItemMaterialRuby || i.material==ItemMaterialDiamond);
}

inline const wchar_t *prefix(int t) {
    constexpr const wchar_t *names[]={L"Lampbright ",L"Bulwark ",L"Tidewrought ",L"Rootgrip ",L"Emberproof ",
        L"Hushed ",L"Fenward ",L"Rimeforged ",L"Windborne ",L"Roadsworn ",L"Prospector's "};
    return t>=0 && t<TemperCount?names[t]:L"";
}
inline std::wstring effect(int t,int g) {
    if(t<0 || t>=TemperCount || g<=0)return {};
    const wchar_t *numerals[]={L"",L" I",L" II",L" III"};
    constexpr const wchar_t *names[]={L"Lamplight",L"Bulwark",L"Tide",L"Grip",L"Ember ward",L"Hush",L"Fen ward",
        L"Frost ward",L"Updraft",L"Stride",L"Prospect"};
    std::wstring s=std::wstring(names[t])+numerals[(std::min)(g,3)]+L": ";
    auto pct=[](float v){return std::to_wstring(int(v*100.f+.5f))+L"%";};
    switch(t) {
    case Lamplight:s+=L"lantern reach +"+std::to_wstring(6*g);break;
    case Bulwark:s+=L"blocking drains "+pct(.08f*g)+L" slower";break;
    case Tide:s+=L"swim "+pct(.06f*g)+L" faster";break;
    case Grip:s+=L"climbing costs "+pct(.10f*g)+L" less stamina";break;
    case Ember:s+=L"hot ground burns "+pct(.08f*g)+L" less";break;
    case Hush:s+=L"sneaking builds concealment faster";break;
    case Antidote:s+=L"poison wears off "+pct(.25f*g)+L" faster";break;
    case Rime:s+=L"frost slows wear off "+pct(.25f*g)+L" faster";break;
    case Updraft:s+=L"glide "+pct(.04f*g)+L" faster";break;
    case Stride:s+=L"run "+pct(.03f*g)+L" faster on foot";break;
    case Prospect:s+=L"a broken ore deposit may give up to "+std::to_wstring((std::min)(g,3))+
                     (g>1?L" extra pieces":L" extra piece");break;
    }
    return s;
}
} }

#include <vector>
namespace cube { class GameController; class Creature;
namespace smithy {
// Client side of the town smith (SmithWorks.inl, defined only in the client build): forge rows
// in a smith's stock list, their coin quote, the click that buys one, a greeting when the
// counter opens, the anvil heard while a commission is on it, and the tooltip lines for smith
// rows and tempered gear.
void display(GameController &,Creature &seller);
int quote(GameController &,const Item *);
bool order(GameController &,const Item *);
void greet(GameController &,Creature &seller);
void tick(GameController &);
std::vector<std::wstring> lines(GameController &,const Item &);
bool forgeRows(GameController &,size_t &first,size_t &count);
int forgeKind(size_t row);
} }
