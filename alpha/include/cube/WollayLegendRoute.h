#pragma once
#include "cube/WollayLands.h"
#include "cube/RoostCountry.h"
#define NOVA_DRAGON_AIR_WEIGHT 1
#include <cmath>
#include <algorithm>

namespace cube { namespace legends {
enum Species { Whale,Castle,Fox,Dragon,Titan,Serpent,Count };
constexpr int Tag=0x4c470000;
struct Route { float x,y,z,yaw; };
inline bool whaleZone(int seed,int x,int y) {
    unsigned h=wollay::landHash(seed^0x7768u,x/4,y/4);
    return ((h>>8)%128)==0 && (x&3)==int(h&3) && (y&3)==int((h>>2)&3);
}
// A home range persists with the world. A passage exists for one daylight
// interval in each sixteen-day cycle (38-62 game minutes, four to six real
// minutes, roughly once per 24-38 hours of play near one home range);
// walking into a zone never starts it. A new world's first days stay empty.
constexpr int WhaleCycleDays=16;
struct WhalePassage {
    float progress;
    unsigned path;
    bool present() const { return progress >= 0.f && progress < 1.f; }
};
inline WhalePassage whalePassage(unsigned key,int day,int time) {
    if(day<4 || time<0)return {-1.f,key};
    const unsigned window=wollay::landHash(key ^ 0x60b76ea9u,day/WhaleCycleDays,13);
    const int whichDay=int(window%unsigned(WhaleCycleDays));
    const int start=(6*60+int((window>>4)%780u))*60000;
    const int duration=(38+int((window>>17)%25u))*60000;
    const float progress=day%WhaleCycleDays==whichDay ? float(time-start)/float(duration) : -1.f;
    return {progress,window};
}
inline unsigned whaleTrack(unsigned seed,int zx,int zy) {
    return wollay::landHash(seed,zx,zy);
}
inline bool night(int time) { return time>=19*3600000 || time<5*3600000; }
inline bool stirs(int t) { return t>=5*3600000 && t<10*3600000; }
inline Route route(Species kind,unsigned key,int day,int time) {
    const double total=double(day)*86400000.+double(time);
    const int period[]={21600000,28800000,5400000,36000000,86400000,10800000};
    const double a=6.28318530718*(std::fmod(total,period[kind])/period[kind]+(key%997)/997.);
    const float s=float(std::sin(a)),c=float(std::cos(a));
    const float yaw=float(std::atan2(68.f*s,31.f*c)*57.2957795);
    if(kind==Whale) {
        const auto pass=whalePassage(key,day,time);
        const float t=(std::max)(0.f,(std::min)(1.f,pass.progress));
        const float heading=float(pass.path%6283u)*.001f;
        // A long, steady crossing: about 980 blocks in the few real minutes of a
        // passage, so a distant silhouette visibly drifts instead of hanging in place.
        constexpr float span=980.f;
        const float wave=std::sin(t*3.14159265f),bend=76.f*wave;
        const float along=(t-.5f)*span;
        const float tangent=76.f*3.14159265f*std::cos(t*3.14159265f);
        const float dx=std::cos(heading),dy=std::sin(heading);
        return {along*dx-bend*dy,along*dy+bend*dx,116.f+12.f*wave,
                float(std::atan2(-(span*dx-tangent*dy),span*dy+tangent*dx)*57.2957795)};
    }
    if(kind==Castle) {
        // The walking castle crosses most of its home range on a slow figure
        // of eight (about 600 blocks in eight game hours), so a distant shell
        // visibly travels and can be followed; it never leaves its own zone.
        const float s2=float(std::sin(2.*a)),c2=float(std::cos(2.*a));
        return {96*s,60*s2,0,float(std::atan2(-96.f*c,120.f*c2)*57.2957795)};
    }
    if(kind==Fox) return night(time)?Route{33*c,18*s+5*s*c,0,yaw}:Route{-25,0,0,65};
    if(kind==Dragon) {
        const float lift=dragonAirWeight(unsigned(time));
        if(lift<=0.f)return {0,0,0,0};
        // The animal climbs clear of its ledge before committing to a turn.
        const float run=lift*lift;
        const double phase=6.28318530718*(std::fmod(total,360000.)/360000.+(key%997)/997.);
        const float side=float(std::sin(phase)),ahead=float(std::cos(phase));
        const float x=14.f*side,y=19.f+14.f*ahead;
        const float minute=float(time)/60000.f;
        const float t=std::clamp(minute<720.f?(300.f-minute)/2.f:(minute-1140.f)/2.f,0.f,1.f);
        const float slope=(minute<720.f?-1.f:1.f)*2.f*lift*6.f*t*(1.f-t)/120000.f;
        const float omega=6.2831853f/360000.f;
        const float vx=slope*x+run*14.f*ahead*omega,vy=slope*y-run*14.f*side*omega;
        const float heading=float(std::atan2(-vx,vy)*57.2957795);
        return {x*run,y*run,(14.f+3.f*side)*lift,heading};
    }
    if(kind==Titan) return stirs(time)?Route{17.f,10.f,0.f,125.f}:Route{0,0,0,35};
    return {46*c,28*s,-3.2f+2.65f*s,float(std::atan2(46.f*s,28.f*c)*57.2957795)};
}
} }

