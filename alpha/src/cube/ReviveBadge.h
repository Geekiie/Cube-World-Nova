#pragma once
#include <cmath>
namespace cube::revive_badge {
enum Pixel { Clear, Rim, Empty, Full, Center, Cross };
inline Pixel pixel(int x,int y,float progress) {
    const int rr=x*x+y*y;
    if (rr>15*15) return Clear;
    if (rr>13*13 || (rr>8*8 && rr<=9*9)) return Rim;
    if (rr<=8*8)
        return ((std::abs(x)<=1 && std::abs(y)<=5) || (std::abs(y)<=1 && std::abs(x)<=5)) ? Cross : Center;
    const float angle=std::atan2(float(x),-float(y))/6.2831853f;
    return (angle<0.f?angle+1.f:angle)<progress ? Full : Empty;
}
}
