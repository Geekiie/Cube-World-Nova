#pragma once
#include "cube/WollayAngling.h"
#include "cube/WollaySky.h"

namespace cube::angling {
enum SurfaceFood { NoRise, MayflyRise, SamaraRise, MinnowRise };
constexpr int HatchWing=0x485457,HatchSeed=0x485453;
struct SchoolWater {
    float width, length, depth, pace;
    int interval;
};
inline SchoolWater waterRhythm(int kind,sky::Season season) {
    // Width along the channel, swing across it, departure from holding depth,
    // cruising speed and time between disturbances at the surface.
    constexpr SchoolWater habits[SchoolCount]={
        {3.3f,1.8f,-.28f,2.45f,8500},{2.6f,1.8f,.12f,1.15f,14000},
        {1.7f,1.8f,-.32f,1.08f,17500},{4.8f,2.6f,.84f,2.65f,11500},
        {4.2f,2.2f,-.60f,1.42f,18000},{2.3f,1.8f,.18f,1.55f,7600},
        {3.2f,1.7f,-.36f,1.76f,10500}
    };
    auto habit=habits[kind];
    if(kind==Perch || kind==Lantern || kind==Deep) {
        if(season==sky::Season::Winter) {habit.depth-=.72f;habit.pace*=.65f;habit.interval+=4300;}
        if(season==sky::Season::Summer) {habit.depth-=.20f;habit.width*=1.16f;}
        if(season==sky::Season::Autumn) {habit.pace*=1.12f;habit.length*=1.18f;}
    }
    return habit;
}
inline SurfaceFood surfaceFood(int species,int home,const sky::Sky &day,float rain,bool shore,bool open) {
    if(!open || rain>=.6f)return NoRise;
    const bool dawn=day.minute>=300 && day.minute<480;
    const bool dusk=day.minute>=1020 && day.minute<1200;
    if(species==Deep && home==Offshore && (dawn || dusk))return MinnowRise;
    if(!shore || (home!=Shore && home!=RiverFord && home!=LitFountain && home!=HighTarn))return NoRise;
    if(species!=Perch && species!=Lantern && species!=Storm)return NoRise;
    if(day.season==sky::Season::Spring && (dawn || (day.minute>=600 && day.minute<810)))return MayflyRise;
    if(day.season==sky::Season::Summer && (dawn || dusk))return MayflyRise;
    if(day.season==sky::Season::Autumn && day.minute>=480 && day.minute<1080)return SamaraRise;
    return NoRise;
}
inline bool stormAt(const sky::Sky &s,unsigned seed,int x,int y) {
    return s.weather==sky::Weather::Thunder && sky::rainfall(s,seed,x,y)>=.25f;
}
}
