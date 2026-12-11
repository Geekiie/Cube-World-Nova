#pragma once
#include "cube/Creature.h"
#include "cube/Interaction.h"
#include "cube/ItemIds.h"
#include "cube/ServerUpdates.h"
#include "cube/WollayCrown.h"
#include <array>

namespace cube { class GameController; class World;
namespace crownshop {
constexpr int Slots=4, View=0x43535031, Result=0x43535032;
constexpr long long FirstResident=0x435240000000LL;
struct Line {int category,id,material,level,units;};
inline bool profession(int job) {return job==3 || job==6 || job==8 || job==10;}
inline int jobOf(const Creature &seller) {
    const int job=(seller.m_entityData.questZone[2]&255)-30;
    if((seller.m_entityData.questZone[2]&0xffff0000)!=wollay::CrownTravelerTag ||
       seller.m_id<FirstResident || seller.m_id>=FirstResident+65536 || !profession(job))return -1;
    return job;
}
inline std::array<Line,Slots> shelves(int job,int day,long long seller) {
    const bool alternate=((day%2)+(seller&1))%2!=0;
    constexpr int m=ItemCategoryMaterial,c=ItemCategoryConsumable;
    switch(job) {
    case 3:
        return {{{m,MaterialItemCube,ItemMaterialIron,1,6},{m,MaterialItemCube,ItemMaterialCopper,1,4},
                 {m,MaterialItemCube,ItemMaterialSilver,1,3},
                 {m,MaterialItemCube,alternate?ItemMaterialGold:ItemMaterialWood,1,2}}};
    case 6:
        return {{{c,ConsumableGinsengSoup,0,1,6},{c,ConsumableCactusPotion,0,1,4},
                 {c,ConsumableLifePotion,0,1,3},{c,alternate?ConsumableVigorTonic:ConsumableFocusDraught,0,6,2}}};
    case 8:
        return {{{c,ConsumablePumpkinMuffin,0,1,5},{c,ConsumableCookie,0,1,4},
                 // A baker sells baked and cooked food; raw pumpkins belong to the farm stall.
                 {c,ConsumablePineappleSlice,0,1,4},{c,alternate?ConsumableGinsengSoup:ConsumableSnowBerryMash,0,1,3}}};
    case 10:
        return {{{m,MaterialItemYarn,ItemMaterialLinen,1,6},{m,MaterialItemCube,ItemMaterialWood,1,3},
                 {m,MaterialItemYarn,ItemMaterialCotton,1,4},{ItemCategoryLamp,LampLamp,ItemMaterialIron,alternate?4:6,1}}};
    default:return {};
    }
}
inline Item item(const Line &line) {
    Item out;out.category=static_cast<unsigned char>(line.category);out.id=static_cast<unsigned char>(line.id);
    out.material=static_cast<unsigned char>(line.material);out.level=line.level;return out;
}
struct Stock {int day=-1,remaining=0;};
inline int count(Stock stock,int slot) {return (stock.remaining>>(4*slot))&15;}
inline void nextDay(Stock &stock,int day,int job,long long seller) {
    if(day<0 || day<=stock.day)return;
    stock={day,0};
    const auto goods=shelves(job,day,seller);
    for(int i=0;i<Slots;++i)stock.remaining+=goods[i].units<<(4*i);
}
inline bool allocate(Stock &stock,int requestedDay,int slot) {
    if(slot<0 || slot>=Slots || requestedDay!=stock.day || !count(stock,slot))return false;
    stock.remaining-=1<<(4*slot);return true;
}
void view(World &,Creature &,Creature &,ServerUpdates &);
void fulfill(World &,Creature &,const Interaction &,ServerUpdates &);
#ifndef CUBE_SERVER
void display(GameController &,Creature &);
bool order(GameController &,const Item *);
void resume(GameController &);
void receive(GameController &,const ServerUpdates::ScarPassage &);
#endif
}}
