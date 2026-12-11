#pragma once
#include "cube/WollaySky.h"
#include <cmath>

namespace cube { namespace sky {
// Long ribbons drift across the morning field. Using shared world coordinates
// and clock keeps the same bank intact at a streamed zone or a second camera.
inline float morningMist(const Sky &sky,unsigned seed,int time,double x,double y) {
    if(sky.weather!=Weather::Mist || sky.intensity<=0.f)return 0.f;
    const unsigned wind=wollay::landHash(seed^0x6d697374u,sky.day,21);
    const double cross=(wind&1u)?x+.39*y:y-.39*x;
    const double along=(wind&1u)?y-.39*x:x+.39*y;
    const double minutes=time/60000.;
    constexpr double turn=6.283185307179586;
    const double eddy=std::sin(turn*(along/695.+(wind%31u)/31.));
    const double wave=.5+.5*std::sin(turn*((cross+29.*eddy)/286.-minutes/33.+(wind%59u)/59.));
    const double bank=wave*wave*(3.-2.*wave);
    return sky.intensity*float(.07+.93*bank);
}
inline float mistOwlSight(float atBird,float atViewer) {
    // Its pale breast is visible farther when both banks open.
    return 13.f+26.f*(1.f-.5f*(atBird+atViewer));
}
} }
