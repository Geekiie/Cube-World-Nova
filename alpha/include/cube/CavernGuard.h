#pragma once
#include "cube/GuardianSubstance.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#define NOVA_SCAR_ABSOLUTE_PRESSURE 1
#define NOVA_CAVERN_GUARD_ROTATIONS 1
#define NOVA_CAVERN_GUARD_GROUNDED 1
#define NOVA_CAVERN_GUARD_BREATHING 1

namespace cube { namespace guard {
// Private attack argument and transient ordinary skill timer. Neither is a packet ability.
#define NOVA_LOWER_COURT_COMMITMENT 1
// The machine winds down audibly. A traveler who steps out of its last mark
// has time to take a drink, raise a shield or move back inside weapon reach.
constexpr int LowerCourtOpening=1950;
constexpr int GroundPulse=-38001, ContactRecovery=-38002;
struct Cadence { int warning,recovery,beats; float force; int counter=0; };
// Native weapon and armour growth slows at high rank. Geological depth keeps
// adding pressure, with enough room for a solo expedition to answer each tell.
inline float scarPressure(std::int64_t floor) {
    if(floor<=1)return 0.f;
    if(floor<=131072)return std::log2(1.f+float(floor-1)/18.f);
    return float(std::log2(1.+double(floor-1)/18.));
}
// Very distant consecutive floors can share a rounded native HP value. The
// old mining sheets also carry an independent second shock through the bed.
// An exact unsigned comparison admits another possible return on every new
// page, including adjacent depths beyond double precision. It adds at most
// one marked beat before the normal full recovery.
inline bool returningShock(std::int64_t depth,std::uint64_t draw) {
    constexpr std::int64_t oldMap=512*256;
    return depth>oldMap && draw<((UINT64_C(1)<<62)+std::uint64_t(depth-oldMap));
}
struct Budget { float hp,damage,defense; };
inline Budget scarBudget(std::int64_t floor,bool boss) {
    const float p=scarPressure(floor);
    return boss?Budget{830.f+245.f*p,17.5f+4.35f*p,3.55f+.35f*p}:
                Budget{145.f+45.f*p,7.f+2.5f*p,2.30f+.24f*p};
}
inline Cadence cadence(std::int64_t floor,bool scar,bool angered) {
    if(scar) {
        const float p=scarPressure(floor),speed=std::min(p,4.5f);
        return {int(1780.f-72.f*speed),int(4950.f-215.f*speed)-(angered?200:0),
            2+int(floor>=40 && angered),1.72f+.34f*p,int(2820.f-75.f*speed)};
    }
    int d=int(std::clamp<std::int64_t>(floor,1,1000));
    // Keep the first wind-up long enough to read even four biomes below a checkpoint.
    return {std::max(920,1510-d*19),std::max(1780,5700-d*140)-(angered?230:0),
        1+int(d>=5 || angered)+int(d>=10 && angered),
        1.f+.085f*std::min(d,14)+.008f*std::max(0,d-14)};
}
inline int recoveryOpening(const Cadence &pace) {return pace.counter?pace.counter:580+pace.warning/3;}
inline bool exposed(int timer,int beat,const Cadence &pace) {
    return beat==0 && timer<0 && timer< -pace.recovery+recoveryOpening(pace);
}
inline bool holdsContact(int timer,int beat,const Cadence &pace) {
    return timer>0 || beat>0 || exposed(timer,beat,pace);
}
inline float signature(float attack,float defense,const Cadence &pace,int beat,bool scar) {
    const float strength=scar?(beat==0?1.f:beat==1?.80f:.67f):1.f;
    // Scar pulses go through the same block, manashield and armour path as weapons.
    if(scar)return attack*pace.force*.96f*strength;
    return std::max(1.f,attack*pace.force*1.28f-.37f*defense);
}
inline int extraPatrols(int floor){return std::min(10,std::max(0,floor-1));}
inline int imprint(int biome,int beat,int cycle,int floor) {
    if(beat==0)return biome;
    if(beat==1)return 6+(biome+cycle+floor)%3;
    return 9;
}
inline bool threatened(int shape,float along,float side,float reach) {
    float d=along*along+side*side;
    if(d>17.f*17.f) return false;
    switch(shape) {
    case 0:return along>=0 && std::abs(std::abs(side)-(.75f+.23f*along))<=1.45f;
    case 1:return (std::abs(along)<1.75f && std::abs(side)<12.f) || (along>=0 && std::abs(side)<1.75f);
    case 2:return d>=52.f && d<=103.f && !(along<0 && std::abs(side)<2.4f);
    case 3:return along>0 && along<13.6f && std::abs(side)<1.f+along*.46f;
    case 4:return along>=0 && along<15.f && (std::abs(side)<1.3f || std::abs(std::abs(side)-4.4f)<1.25f);
    case 5:return d>=100.f && d<207.f && (along>0 || std::abs(side)>3.5f);
    case 6:return (along-reach)*(along-reach)+side*side<=13.f;
    case 7:return d>=15.f && d<=43.f;
    case 8:return along>0 && along<14.f && std::abs(side-.45f*along)<1.9f;
    default:return along>0 && along<15.5f && std::abs(side)<1.9f;
    }
}
}}
