#pragma once
#include <algorithm>
#include <cmath>

namespace cube::guardian_light {
// A full close-range hit used to turn the whole surface of the rib vault's
// enormous horn white. Keep the original flash on a distant or smaller body.
inline float flash(float original,float body,float eyeDistance) {
    const float giant=std::clamp((body-7.f)/4.f,0.f,1.f);
    const float crowd=std::clamp((body*3.2f-eyeDistance)/std::max(body*1.85f,1.f),0.f,1.f);
    return original*(1.f-.77f*giant*crowd);
}
inline bool shoulderMark(float height,int along,int across) {
    return height>=8.f && (std::abs(along+across)%4)==0;
}
}
