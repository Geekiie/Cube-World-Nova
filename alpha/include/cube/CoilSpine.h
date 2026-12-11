#pragma once
#include "cube/CoilBreach.h"
#include <cmath>

namespace cube::legends::sounding {
constexpr int SpineLinks=11;
struct Vertebra {float x,y,z,width;};
struct Swell {
    float raised,phase;
    Swell(float depth,int time,long long id):raised(breach(depth)),
        phase(float((unsigned(time)+unsigned(id&511)*10u)%64000u)*6.28318531f/64000.f) {}
    float headLift() const {return 2.61f*raised;}
    Vertebra at(int j) const {
        const float along=float(j)/SpineLinks;
        const float wave=phase-j*1.09f;
        const float envelope=(std::min)(1.f,j*.49f);
        const float bending=std::sin(phase-j*.59f);
        const float z=(1.f-envelope)*1.70f*raised+
            envelope*(-.33f+(.58f+1.75f*raised)*std::cos(wave));
        return {envelope*(.27f+1.16f*along)*bending,-1.54f-1.87f*j,z,3.57f-2.56f*along};
    }
};
}
