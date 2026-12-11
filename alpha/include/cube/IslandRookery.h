#pragma once
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include <cmath>

namespace cube::rookery {
constexpr int Perched=0x524b5901,Flying=0x524b5902;
inline bool resident(int race,int tag,int side) {
    return (tag==Perched || tag==Flying) && (race==RaceOwl || race==RaceParrot) &&
           side==HostilityFriendlyNpc;
}
struct Circuit {
    float x=0,y=0,rise=0;
    bool out=false,call=false;
};
inline Circuit route(unsigned key,unsigned clock,bool owl,int minute) {
    const bool awake=owl?(minute>=1080 || minute<360):(minute>=340 && minute<1120);
    const unsigned rest=owl?15500u+key%5900u:9600u+key%5200u;
    const unsigned duration=owl?26000u+(key>>8)%4500u:14800u+(key>>8)%4100u;
    const unsigned period=rest+duration;
    const unsigned phase=(clock%period+key%period)%period;
    if(!awake || phase<=rest)return {};
    const float t=float(phase-rest)/float(duration),angle=t*6.2831853f;
    const float side=(key&8)?1.f:-1.f;
    const float span=(owl?4.f:2.8f)+float((key>>3)%4)*.25f;
    const float along=span*(1.f-std::cos(angle)),across=side*span*.94f*std::sin(angle);
    const float yaw=float(key%360)*.017453293f;
    return {along*std::cos(yaw)-across*std::sin(yaw),along*std::sin(yaw)+across*std::cos(yaw),
            (owl?5.2f:3.35f)*std::sin(t*3.14159265f),true,
            (clock/period+(key>>15))%3u==0u};
}
} // namespace cube::rookery
