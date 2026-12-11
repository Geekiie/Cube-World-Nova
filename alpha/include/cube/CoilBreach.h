#pragma once
#include "cube/ShoreSurface.h"
#include <algorithm>

namespace cube { namespace legends { namespace sounding {
// The water voxel at Z=0 has its visible top face at Z=1. The original carved
// head has eyes slightly above its middle, so lift the neck while the tail swims.
inline float breach(float bodyZ) {
    const float t=(std::max)(0.f,(std::min)(1.f,(bodyZ+2.45f)/1.89f));
    return t*t*(3.f-2.f*t);
}
inline float neck(float raised,int joint) {
    constexpr float heights[]={2.45f,1.99f,1.27f,.53f,-.13f,-.50f,-.68f,-.75f};
    return raised*heights[joint];
}

template<class Paint>
void splitWake(shore::Point head,shore::Point forward,double age,Paint paint) {
    if(age<0. || age>=1.)return;
    const shore::Point port={-forward.y,forward.x};
    for(int side:{-1,1}) for(int segment=0;segment<6;++segment) {
        auto bank=[&](double n) {
            const double t=n/6.;
            return head+forward*(2.6-6.5*t-1.3*age)+port*(side*(.65+2.1*t+1.3*age));
        };
        const auto a=bank(segment),b=bank(segment+.86);
        const auto cross=port*(.15+.14*age+.08*(1.-segment/6.));
        const shore::Point quad[]={a-cross,b-cross,b+cross,a+cross};
        paint(quad,(1.-age)*(.94-.38*segment/6.));
    }
}
} } }
