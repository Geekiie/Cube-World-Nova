#pragma once
#include "cube/Fixed.h"
#include <cmath>
namespace cube::shrine_view {
using Point=plasma::Vector<3,Fixed>;
struct Bookmark {
    long long x=0,y=0,z=0;
    float pitch=102.f,yaw=0.f,zoom=11.f;
    int version=1;
    bool belongs(const Point &feet)const {
        // Compare in double before subtracting, including damaged old records.
        auto matches=[](long long a,long long b){return std::abs(double(a)-double(b))<=6.*65536.;};
        return version==1 && matches(x,feet[0].raw) && matches(y,feet[1].raw) && matches(z,feet[2].raw) &&
          std::isfinite(pitch) && pitch>=0 && pitch<=180 && std::isfinite(yaw) && std::abs(yaw)<=360.01f &&
          std::isfinite(zoom) && zoom>=0 && zoom<=14.f;
    }
};
static_assert(sizeof(Bookmark)==40,"camera bookmark has a fixed personal save format");
inline Bookmark at(const Point &feet,float pitch,float yaw,float zoom) {
    return {feet[0].raw,feet[1].raw,feet[2].raw,pitch,std::fmod(yaw,360.f),zoom,1};
}
}
