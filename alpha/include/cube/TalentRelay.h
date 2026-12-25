#pragma once
#include "cube/ServerUpdates.h"
#include <cmath>
#include <cstring>
namespace cube {
struct Interaction;
class GameController;
class World;
class Creature;
namespace talent_relay {
// Visuals only. Existing interaction up, one area-filtered particle packet
// down. Neither message has any influence on hits, skill ranks or cooldowns.
constexpr int Request=0x54414c51, Cue=0x54414c56, Impact=256, StaticFieldCue=512;
// A visual talk request has an empty item. Use only its spare voxel array,
// leaving homeOwner blank: World::update reads it as a traveler identity.
// Raw Fixed positions preserve sub-block precision even on the far rim.
// One request carries a whole contiguous chain so neither the one-action
// network queue nor the per-player cooldown can discard its later hops.
constexpr int MaxLinks=8;
constexpr unsigned Layout=0x54524601u;
struct Point { long long x,y,z; };
struct Trace {
    unsigned layout=Layout,serial=0;
    float yaw=0.f;
    int links=1;
    Point point[MaxLinks+1]{};
};
inline bool valid(const Point &p) {
    constexpr long long bound=1ll<<40; // 2^24 blocks in 16.16 coordinates
    return p.x>=0 && p.x<bound && p.y>=0 && p.y<bound && p.z>-bound && p.z<bound;
}
inline bool valid(const Trace &path) {
    if(path.layout!=Layout || path.links<0 || path.links>MaxLinks ||
       !std::isfinite(path.yaw) || std::abs(path.yaw)>3.141593f)return false;
    for(int i=0;i<=path.links;++i)if(!valid(path.point[i]))return false;
    return true;
}
// Two existing local counters. Twelve 16-ms bits per channel, and an
// independent 8-bit 64-ms clock split between their top nibbles for auras.
inline bool admit(unsigned short (&ticks)[2],unsigned ms,bool pulse,bool aura,bool followUp=false) {
    if(aura) {
        const unsigned previous=(ticks[0]>>12)|((ticks[1]>>12)<<4);
        const unsigned now=((ms>>6)&255u)|1u;
        if(previous && ((now-previous)&255u)<10u)return false;
        ticks[0]=static_cast<unsigned short>((ticks[0]&4095u)|((now&15u)<<12));
        ticks[1]=static_cast<unsigned short>((ticks[1]&4095u)|((now>>4)<<12));
    } else {
        auto &stamp=ticks[pulse];
        const unsigned previous=stamp&4095u,now=((ms>>4)&4095u)|1u;
        if(previous && ((now-previous)&4095u)<(pulse?(followUp?4u:10u):16u))return false;
        stamp=static_cast<unsigned short>((stamp&0xf000u)|now);
    }
    return true;
}
void showStaticField(GameController &,long long caster,int elapsed);
void forward(World &,Creature &,const Interaction &,ServerUpdates &);
bool receive(GameController &,const ServerUpdates::ParticlePacket &);
}
}
