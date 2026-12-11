#pragma once
#define NOVA_WINDGLASS_RETURN 1
#include "cube/WollaySky.h"
#include "cube/Fixed.h"
#include <vector>
#include <cmath>

namespace cube { class Creature; class Field; namespace omen {
enum Kind { Quiet, Veil, Fracture, Phantom, Flowers, Hollow, Bloom, Eclipse };
constexpr int Spirit=0x4f4d4501, OrchardGuest=0x4f4d4502, Pollen=0x4f4d4503;
constexpr int TideQuartz=0x4f4d4504;
constexpr int PollenMaterial=90;
constexpr unsigned char SpectralHull=0xb7;
constexpr int FerryBell=0x4e59, WindglassChord=0x4e6d;
int shipSprite(unsigned char type);
struct Window { Kind kind=Quiet;int minute=0;float strength=0;unsigned key=0;float fraction=0; };
// The omen a calendar day could carry, before spacing. Chances per day out of
// 10,000: Veil 182 (about 1 day in 55), Windglass fracture 200 (1 in 50),
// phantom ferry 200 (1 in 50), flower migration 222 (1 in 45), Hollow Moon
// 111 (1 in 90), orchard bloom 133 (1 in 75), eclipse 91 (1 in 110).
inline Kind omenCandidate(unsigned seed,int nightDay)
{
    const unsigned k=wollay::landHash(seed^0x5aed83bu,nightDay,29);
    const unsigned r=(k>>5)%10000u;
    constexpr unsigned upTo[]={182,382,582,804,915,1048,1139};
    for (int i=0;i<7;++i) if (r<upTo[i]) return Kind(1+i);
    return Quiet;
}
inline Kind omenDay(unsigned seed,int nightDay)
{
    if (nightDay<sky::QuietOpeningDays) return Quiet;
    const Kind chosen=omenCandidate(seed,nightDay);
    if (chosen==Quiet) return Quiet;
    // Three ordinary days follow any omen, and an omen never borders a red
    // moon, meteor shower or aurora. Only candidates are read: no recursion.
    for (int back=1;back<=3;++back) if (omenCandidate(seed,nightDay-back)!=Quiet) return Quiet;
    if (sky::night(seed,nightDay)!=sky::Weather::Fair || sky::night(seed,nightDay-1)!=sky::Weather::Fair) return Quiet;
    // A daylight omen (10:50-14:40) never shares its day with afternoon
    // thunder, which would cut it off at noon without a receding state.
    if ((chosen==Eclipse || chosen==Fracture || chosen==Flowers) &&
        sky::at(seed,nightDay,13*60*60000).weather!=sky::Weather::Fair) return Quiet;
    return chosen;
}
inline Window window(unsigned seed,int day,int time)
{
    Window w;
    int minute=(std::max)(0,(std::min)(1439,time/60000));
    int nightDay=minute<240?day-1:day;
    unsigned k=wollay::landHash(seed^0x5aed83bu,nightDay,29);
    w.key=k;w.minute=minute;w.fraction=float((std::max)(time,0)%60000)/60000.f;
    const Kind chosen=omenDay(seed,nightDay);
    if (chosen==Quiet) return w;
    int offset=minute;
    bool daylight=chosen==Eclipse || chosen==Fracture || chosen==Flowers;
    int first=daylight?650:1150, last=daylight?880:1660;
    if (!daylight && minute<240) offset+=1440;
    if (offset<first || offset>=last) return w;
    if (sky::at(seed,day,time).weather!=sky::Weather::Fair) return w;
    w.kind=chosen;
    w.strength=(std::min)(1.f,float((std::min)(offset-first+1,last-offset))/14.f);
    return w;
}
struct Spot {
    Kind kind=Quiet;
    int x=0,y=0,z=0;
    int stepX=1,stepY=0,span=16,bankRise=0;
    int revision=-1,lastPeal=-1,windSign=-1;
    int windLane=6; // Lateral distance from the fracture to the clear rising air.
    long long hull=0;
    std::vector<sky::Cell> cells;
};
inline bool actors(int tag,Kind active) {
    // Wonder walkers (WonderNights.h, Tag 0x574exxxx) keep to their own omen;
    // the sky wonders (meteor 3, aurora 5, red moon 9, and from 2.2.39 the
    // charged storm 10 and fog night 11) answer to sky::mineralPresent.
    if ((tag&0xffff0000)==0x574e0000) {
        static constexpr int byOmen[]={-1,2,7,6,8,0,4,1};
        const int wonder=(tag>>4)&15;
        return wonder==3 || wonder==5 || wonder==9 || wonder==10 || wonder==11 || byOmen[active]==wonder;
    }
    if (tag==TideQuartz) return active==Hollow;
    if (tag==Spirit) return active==Veil;
    if (tag==OrchardGuest || tag==Pollen) return active==Bloom;
    return true;
}
inline int flowerFront(const Window &w,int gx)
{
    // Four neighboring zones see different sections of one moving band.
    return gx*1024 + (w.minute-650)*5-56 + int((w.key>>12)%42);
}
inline float shipRun(const Window &w)
{
    if (w.kind!=Phantom) return 0;
    const float t=float((w.minute+1440-1150)%1440%75)+w.fraction;
    // Leave time to board at the slip and pause at the outer sounding.
    const float phase=std::clamp(t<37.5f ? (t-4.f)/29.f : (71.f-t)/29.f,0.f,1.f);
    return phase*phase*(3.f-2.f*phase);
}
bool inside(const Spot &,const plasma::Vector<3,Fixed> &);
void seed(World &,Zone &,bool,int);
bool keepWindglassExit(World &,const Spot &,const Window &,Creature &);
void tick(World &,Zone &,const Window &,bool occupied,ServerUpdates *,bool returning=false);
void lightHollow(const Zone &,Field &,int,int);
void snapshot(World &,Zone &,ServerUpdates &);
void particles(Zone &,const Window &,int clock,ServerUpdates &);
void board(World &,Zone &,const Window &,bool nearby);
bool heldCell(const Zone &,int,int,int);
// Positive values accelerate the updraft. Negative values limit the speed of
// descent in the sheltered ribbon on the opposite edge of the stair.
inline float windglassCurrent(float x,float y,float h,float strength) {
    if(h<.75f || h>32.f || x<-1.f || x>26.f)return 0.f;
    if(y>=-3.75f && y<=-.55f)return -4.5f;
    const float across=std::abs(y-6.f),along=std::abs(x-(12.f+.19f*h));
    const float edge=std::clamp((5.0f-along)*1.25f,0.f,1.f)*std::clamp((2.65f-across)*1.5f,0.f,1.f);
    const float crown=std::clamp((30.5f-h)/3.5f,0.f,1.f);
    return 48.f*edge*crown*strength;
}
// The fading current can lower a traveler, but cannot launch another.
inline float remainingAir(float lift,bool open,bool alreadyInside,bool raised) {
    if(open && lift>0.f)return lift;
    if((open || alreadyInside) && raised)return -4.5f;
    return open && lift<0.f?lift:0.f;
}
float draft(World &,const Creature &,const Window &);
}}
