#pragma once
#include "cube/RegionalFreightState.h"

namespace cube::freight {
enum DockTask { CountScales, CheckLines, CarryLoad, CoverCargo, RestWatch, TendLamp };
constexpr int CrewTag=0x48420000;
inline bool isCrew(int tag){return (tag&0xffff0000)==CrewTag;}
inline int dutyTag(int hand,DockTask task,int stock) {
    return CrewTag|hand|(int(task)<<1)|((stock&2047)<<4);
}
inline DockTask duty(int tag){return DockTask((tag>>1)&7);}
inline int dockStock(int tag){return (tag>>4)&2047;}
struct DeckStop {int u,v;DockTask task;};
inline DeckStop deckDuty(const Landing &pier,int hand,int day,int time,bool raining,int stock) {
    const int hour=time/3600000;
    const bool night=hour<6 || hour>=19;
    if(night) {
        // The second half of the watch is relieved at midnight.
        const bool watch=hand==((day+(hour>=19))&1);
        return watch?DeckStop{pier.span-3,2,TendLamp}:DeckStop{4,-1,RestWatch};
    }
    if(raining)return hand?DeckStop{pier.span>14?10:8,-1,CoverCargo}:DeckStop{5,-1,CountScales};
    if(!hand)return {(time/900000)%2?5:7,-1,CountScales};
    const int beat=(time/300000)%4;
    if(stock && (beat==1 || beat==2))return {beat==1?8:pier.span-3,1,CarryLoad};
    return {beat<2?4:pier.span-2,2,CheckLines};
}
inline long long crewId(int x,int y,int hand) {
    return 0x4842000000000000ll|(static_cast<long long>((x/2048)&8191)<<14)|
           (static_cast<long long>((y/2048)&8191)<<1)|hand;
}
}
