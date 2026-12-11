#pragma once
#include <cmath>
#include "cube/ArchiveCourtState.h"

#define NOVA_BELL_COURT_FOOTING 1

namespace cube { namespace bellcasting {
constexpr int Sector=-48, Bronze=0x5053;
constexpr int WaxMs=2400, GoldMs=7300, RingMs=4300, SettleMs=1500, ReheatMs=4500;
enum Phase { Cold, Wax, Gold, Pealing, Cooling };
enum Station { Low, High, Trough };
using Pour=archivecourt::Apparatus;
constexpr int x(int station) {return station==Trough?60:69;}
constexpr int y(int station) {return station==Low?-8:station==High?8:0;}
inline bool canStart(const Pour &pour,int station) {
    return (station==Low || station==High) && (pour.phase==Cold ||
           (pour.phase==Cooling && pour.age>=SettleMs && station!=pour.station));
}
inline bool canQuench(const Pour &pour) {return pour.phase==Gold;}
inline float lineGap(float x,float y,float ax,float ay,float bx,float by) {
    const float dx=bx-ax,dy=by-ay,length=dx*dx+dy*dy;
    const float t=length<.01f?0.f:std::fmax(0.f,std::fmin(1.f,((x-ax)*dx+(y-ay)*dy)/length));
    return std::hypot(x-(ax+t*dx),y-(ay+t*dy));
}
} }
