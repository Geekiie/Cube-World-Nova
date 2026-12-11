#pragma once
#include "cube/ClassSchools.h"
#include "cube/WollayJourney.h"
#include <cmath>

namespace cube::binding {
using V=plasma::Vector<3,float>;
using P=plasma::Vector<3,Fixed>;
enum Phase { Draw, Hold, Spent };
constexpr int FirstCue=0x524200;
constexpr int Shedding=260;
inline bool school(int k) {
    return k==schools::Entangle || k==schools::RunningSnare || k==schools::CinderBind ||
           k==schools::RimeBind || k==schools::ShadowBind || k==schools::GuidingRune;
}
inline bool isCue(int art) {
    if(art<FirstCue || art>=FirstCue+48)return false;
    const int id=art-FirstCue;
    return school(id%16);
}
struct Pose {
    P anchor{0,0,0};
    V heading{0,1,0};
    unsigned start=0;
    int duration=0,kind=0,frameAge=0;
    Phase phase=Draw;
    bool grounded=false,released=false;
    bool visible(unsigned now)const {return duration>0 && now-start<unsigned(duration+(phase==Hold?Shedding:0));}
};
inline float clamp01(float f) {return (std::clamp)(f,0.f,1.f);}
inline float smooth(float f) {f=clamp01(f);return f*f*(3.f-2.f*f);}
inline journey::Cue message(long long actor,int seed,int kind,Phase phase,int duration,const P &at,const V &heading,bool grounded) {
    journey::Cue cue;cue.actor=actor;cue.worldSeed=seed;cue.art=FirstCue+16*phase+kind;cue.time=duration;
    // Preserve sub-block strike positions even on the far side of the world.
    const int x=int(std::floor(toBlocks(at[0]))),y=int(std::floor(toBlocks(at[1])));
    const unsigned fx=unsigned((at[0]-Fixed(x)).raw/256)&255u,fy=unsigned((at[1]-Fixed(y)).raw/256)&255u;
    cue.before=unsigned(x);cue.after=unsigned(y);cue.gear=fx|(fy<<8)|(grounded?65536u:0u);
    cue.impulse={heading[0],heading[1],float(at[2])};return cue;
}
inline bool read(Pose &pose,const journey::Cue &cue,unsigned now) {
    if(!isCue(cue.art) || cue.time<=0 || cue.time>4000 ||
       !std::isfinite(cue.impulse[0]) || !std::isfinite(cue.impulse[1]) || !std::isfinite(cue.impulse[2]) ||
       std::abs(cue.impulse[2])>32000.f)return false;
    pose.phase=Phase((cue.art-FirstCue)/16);pose.kind=(cue.art-FirstCue)%16;
    pose.anchor={Fixed(int(cue.before))+Fixed(float(cue.gear&255u)/256.f),
                 Fixed(int(cue.after))+Fixed(float((cue.gear>>8)&255u)/256.f),Fixed(cue.impulse[2])};
    V horizontal(cue.impulse[0],cue.impulse[1],0);
    const float length=horizontal.length();pose.heading=length>.001f?horizontal/length:V(0,1,0);
    pose.grounded=(cue.gear&65536u)!=0;pose.start=now;pose.duration=cue.time;pose.frameAge=0;pose.released=false;return true;
}
}
