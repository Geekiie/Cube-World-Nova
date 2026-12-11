#pragma once
#include "cube/Item.h"
#include "cube/StatCurves.h"
#include "cube/TravelCamp.h"
#include "cube/Mycology.h"
#include "cube/ElixirItems.h"
#include <algorithm>
#include <chrono>
#include <string>
namespace cube {
class World;
class Creature;
struct ServerUpdates;
namespace remedies {
void advance(World &,Creature &,int milliseconds,ServerUpdates &);
inline long long steadyMilliseconds() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
#define NOVA_LIVE_TRAVELER_MEDICINES 1
constexpr unsigned char Status=217;
constexpr int CorkSound=0x5b75,LinenSound=0x5b76,CupSound=0x5b77;
enum Effect : unsigned { None=0,Rest=1,Mana=2,Breath=4,Guard=8,Swim=16,Grip=32,Ember=64,
                         Poison=128,Quiet=256,Stride=512,Thaw=1024,Recovery=2048 };
struct Dose { int hp,drinkMs,seconds,mp,stamina; unsigned effects; };
// 2.2.5 (vendors-recipes): life potion 200->230 (heartflower + filled flask), cactus potion
// 200->210 (prickly pear + empty flask, plus Thaw), plain focus draught 245->280 (soulflower,
// rarer than the frozen heartflower of the 260 vigor tonic), Oracle's tisane 260->310 (a
// mire oracle's reed, a boss trophy, against the common-trophy guild draughts' 245-270).
inline constexpr Dose doses[]={
    {230,3000,0,0,0,None},
    {210,3000,8,0,0,Thaw},
    {150,2800,9,55,0,Mana},
    {260,2800,16,0,45,Breath|Guard},
    {280,2600,14,45,0,Mana},
    {245,2600,16,24,0,Mana|Grip},
    {255,2600,18,15,15,Guard|Ember},
    {245,2400,18,18,12,Swim|Breath},
    {250,2600,18,10,0,Rest|Poison},
    {260,2600,20,15,0,Ember|Recovery},
    {250,2600,16,30,0,Mana|Quiet},
    {240,2400,18,18,12,Poison|Swim},
    {250,2400,18,12,12,Thaw|Grip},
    {260,2600,18,15,22,Breath|Stride},
    {250,2600,20,22,0,Quiet|Rest},
    {325,2600,26,28,14,Mana|Guard|Grip},
    {335,2800,26,0,32,Guard|Ember|Breath},
    {320,2400,24,12,32,Swim|Breath|Thaw},
    {330,2600,24,16,10,Rest|Poison|Grip},
    {345,2800,26,12,24,Ember|Guard|Recovery},
    {330,2600,26,38,0,Quiet|Mana|Poison},
    {325,2400,28,12,22,Poison|Swim|Guard},
    {335,2600,28,10,25,Thaw|Grip|Rest},
    {340,2400,26,12,35,Breath|Stride|Ember},
    {330,2600,28,22,12,Quiet|Rest|Mana},
    {245,2400,16,0,12,Rest|Recovery},
    {250,2400,18,16,0,Poison|Thaw},
    {270,2600,22,8,18,Ember|Guard},
    {310,2400,24,40,0,Quiet|Mana},
    {200,2000,12,0,0,Rest},
    {205,2000,12,0,30,Breath},
    {210,2000,14,0,0,Ember|Thaw},
    {205,2000,12,32,0,Poison},
    {255,2200,22,30,30,Rest|Mana|Breath},
    // 34: the Mushroom Woods' spore antidote (a puffcap spore sac, a chanterelle and a filled
    // flask): it ends a poison when drunk (TravelRemedies.inl) and halves any new one for 30 s.
    {220,2400,30,0,0,Poison},
    // 35..42 (patch 748): the brewed potions (ElixirItems.h). They mend nothing and leave no remedy; a
    // finished one becomes its own long buff (Elixirs.h), so every row is the drinking time alone.
    {0,2000,0,0,0,None},{0,2000,0,0,0,None},{0,2000,0,0,0,None},{0,2000,0,0,0,None},
    {0,2000,0,0,0,None},{0,2000,0,0,0,None},{0,2000,0,0,0,None},{0,2000,0,0,0,None}
};
constexpr int Count=int(sizeof(doses)/sizeof(*doses));
constexpr int SporeAntidote=34,FirstElixir=35;
static_assert(SporeAntidote<Count && FirstElixir+elixir::Count==Count);
inline bool valid(int k){return k>=0 && k<Count;}
inline int index(const Item &i) {
    if(i.category!=ItemCategoryConsumable) return -1;
    if(const int potion=elixir::kind(i);potion>=0)return FirstElixir+potion;
    constexpr int field=0x4e460000,guild=0x17610000;
    if(i.material==0 && i.modifier>=field+110 && i.modifier<field+260) {
        const int n=i.modifier-field;
        if(n>=117 && n<210 && (n-117)%10==0 && i.id==ConsumableFocusDraught)return 5+(n-117)/10;
        if(n>=214 && (n-214)%5==0 && i.id==ConsumableVigorTonic)return 15+(n-214)/5;
    }
    if(i.material==0 && i.id==ConsumableLifePotion) {
        constexpr int marks[]={3,4,12,21};
        for(int k=0;k<4;++k)if(i.modifier==guild+marks[k])return 25+k;
    }
    if(wollay::blossomTea(i))return 33;
    if(mycology::itemIndex(i)==mycology::Antidote)return SporeAntidote;
    if(wollay::campTea(i))return 29+i.id-wollay::FirstTea;
    switch(i.id){
    case ConsumableLifePotion:return 0;
    case ConsumableCactusPotion:return 1;
    case ConsumableManaPotion:return 2;
    case ConsumableVigorTonic:return 3;
    case ConsumableFocusDraught:return 4;
    default:return -1;
    }
}
inline float healing(const Item &i,int rank) {
    const int k=index(i);if(k<0)return i.effectValue();
    const float bottle=itemPowerScale(i.level,i.rarity);
    const bool specialist=k>=3 && (k<29 || k==33);
    const float scale=specialist?(std::max)(bottle,.95f*itemPowerScale((std::max)(1,rank),0)):bottle;
    return doses[k].hp*scale;
}
inline int sound(int k){return k==25?LinenSound:k>=29 && k<FirstElixir?CupSound:CorkSound;}
// Keep the open bag's title short enough for the native grid. Each label matches the same
// effect bit used by movement, combat and the detailed bottle tooltip.
inline std::wstring currentBenefits(int kind,int milliseconds) {
    if(!valid(kind) || milliseconds<=0)return {};
    static constexpr const wchar_t *labels[]={L"Rest",L"Mana",L"Stamina",L"Guard",L"Swim",L"Climb",
        L"Heat ward",L"Antidote",L"Stealth",L"Stride",L"Thaw",L"Recovery"};
    std::wstring result;
    for(unsigned bit=0;bit<sizeof(labels)/sizeof(*labels);++bit) {
        if(!(doses[kind].effects&(1u<<bit)))continue;
        if(!result.empty())result+=L", ";
        result+=labels[bit];
    }
    if(!result.empty())result+=L" ("+std::to_wstring((milliseconds+999)/1000)+L"s)";
    return result;
}
inline const wchar_t *benefit(unsigned effect) {
    switch(effect) {
    case Rest:return L"Resting: mend 1% HP/s";
    case Mana:return L"Recover 1.5% MP/s below 90%";
    case Breath:return L"Moving: +5% stamina/s";
    case Guard:return L"Blocking drains guard 35% slower";
    case Swim:return L"Swim 25% faster";
    case Grip:return L"Climbing costs 45% less stamina";
    case Ember:return L"Hot ground deals 35% less";
    case Poison:return L"Poison wears off twice as fast";
    case Quiet:return L"Sneaking builds concealment";
    case Stride:return L"Run 12% faster on foot";
    case Thaw:return L"Slows wear off twice as fast";
    case Recovery:return L"Revival sickness fades 4x faster";
    default:return L"";
    }
}
} }
