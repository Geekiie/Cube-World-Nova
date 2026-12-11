#pragma once
#define NOVA_PIPE_CAST_COMMITMENT 1
#include <cmath>
#include "cube/ArchiveCourtState.h"

namespace cube { namespace pitchcourt {
constexpr int Sector=-42, Bass=0x5050, Treble=0x5051, Release=0x5052;
constexpr int CallMs=6000, HeldMs=4200, RestMs=2300;
enum Phase { Quiet, Singing, Stopped };
using Windchest=archivecourt::Apparatus;
inline int x(int pipe) { return pipe?66:62; }
inline int y(int pipe) { return pipe?10:-10; }
inline int nearest(float u,float v) {
    const float a=u-x(0),b=v-y(0),c=u-x(1),d=v-y(1);
    return a*a+b*b<=c*c+d*d?0:1;
}
inline bool audible(float u,float v,float height) {
    return std::abs(u-71.f)<=26.f && std::abs(v)<=22.f && std::abs(height)<=7.f;
}
inline bool keeperCommitted(int phase) {return phase==Singing || phase==Stopped;}
inline bool ringing(int phase,int pipe,int handle) { return phase==Singing && pipe==handle; }
} }
