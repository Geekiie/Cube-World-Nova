#pragma once
#include "cube/WollayEcology.h"
#include "cube/RaceIds.h"
#include "cube/Block.h"
#include <cmath>

namespace cube::ecology {
inline bool fieldHunter(int race,int hostility,int marker) {
    if(hostility!=HostilityEnemy || (marker>0 && role(marker)!=Wolf))return false;
    return race==RaceWolf || race==RacePanther;
}
inline bool closingOnPrey(float x,float y,float z,float vx,float vy) {
    const float flat=x*x+y*y;
    if(std::abs(z)>4.5f || flat>=14.f*14.f)return false;
    if(flat<5.f*5.f)return true;
    const float speed=vx*vx+vy*vy,closing=vx*x+vy*y;
    return speed>.16f && closing>0.f && closing*closing>.20f*speed*flat;
}
inline float feedingDip(int race,int soil,int time,unsigned id,int clock) {
    if(soil!=BlockGrass && soil!=BlockWet)return 0.f;
    const int minute=time/60000;
    if(minute<330 || minute>=1170)return 0.f;
    const bool peck=race==RaceChicken || race==RaceCrow || race==RaceParrot || race==RaceSeagull;
    const bool browsing=race==RaceSheep || race==RaceCow || race==RaceHorse || race==RaceBunny || race==RacePig;
    if(!peck && !browsing)return 0.f;
    const unsigned period=(minute<510 || minute>=990?24000u:42000u)+(id%11u)*573u;
    const unsigned phase=(unsigned(clock)+id*1889u)%period;
    const unsigned duration=peck?3600u:6400u;
    if(phase>=duration)return 0.f;
    const float envelope=(std::min)(1.f,(std::min)(float(phase),float(duration-phase))/530.f);
    const float step=float(phase)*.001f;
    const float depth=peck?21.f+19.f*std::cos(step*9.4f):34.f+8.f*std::sin(step*3.7f);
    return depth*envelope;
}
}
