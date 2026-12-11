#pragma once
#include "cube/World.h"
#include "cube/FarmPlots.h"
#include "cube/SimulationTime.h"
#include <climits>

namespace cube::wollay::farm {
constexpr int Minute=60000;
inline bool growingCrop(const Zone::ZoneItem &plant) {
    return !(plant.flags&(1<<ZoneItemFlagCivicCargo)) && produce(plant);
}
inline int growingMinutes(const Zone::ZoneItem &plant) {
    int hours=7;
    switch(plant.item.id) {
    case Berries:case MaterialItemSnowBerry:case MaterialItemMushroom:hours=4;break;
    case Cabbage:case Carrot:hours=6;break;
    case MaterialItemPumpkin:case Melon:hours=10;break;
    case MaterialItemPineapple:hours=11;break;
    }
    const unsigned row=landHash(unsigned(plant.item.id),int(plant.position[0]),int(plant.position[1]));
    return hours*60+int(row%49)-24;
}
inline long long clockMs(const World &w){return static_cast<long long>(w.m_day)*24*World::MillisecondsPerHour+w.m_time;}
// A generated crop has no drop-age expiry. Values below -1 retain its ripe minute in the original save field.
inline bool setDeadline(Zone::ZoneItem &plant,const World &w,int realMs) {
    const long long due=clockMs(w)+static_cast<long long>(realMs)*NormalWorldClockRate;
    const long long minute=(due+Minute-1)/Minute;
    if(w.m_day<0 || minute<0 || minute>INT_MAX-2)return false;
    plant.dropDay=-2-int(minute);return true;
}
inline void harvest(Zone::ZoneItem &plant,const World &w) {
    plant.hiddenTimeRemaining=growingMinutes(plant)*(Minute/NormalWorldClockRate);
    plant.dropDay=-1;setDeadline(plant,w,plant.hiddenTimeRemaining);
}
inline void advance(Zone::ZoneItem &plant,const World &w,int elapsedMs) {
    if(plant.hiddenTimeRemaining<=0 || !growingCrop(plant))return;
    if(plant.dropDay>=-1 && !setDeadline(plant,w,plant.hiddenTimeRemaining)) {
        plant.hiddenTimeRemaining=(std::max)(0,plant.hiddenTimeRemaining-elapsedMs);return;
    }
    const long long ripe=(-2LL-plant.dropDay)*Minute;
    const long long remaining=(std::max)(0LL,ripe-clockMs(w));
    const int ms=int((std::min)(static_cast<long long>(INT_MAX),(remaining+NormalWorldClockRate-1)/NormalWorldClockRate));
    plant.hiddenTimeRemaining=ms;
    if(!ms)plant.dropDay=-1;
}
}
