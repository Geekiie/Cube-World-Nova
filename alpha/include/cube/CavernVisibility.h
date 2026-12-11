#pragma once
#include <algorithm>

namespace cube::cavern_air {
// Distances are in blocks. Open water and dry mineral cuts hold a long view.
// open: a polish-revision floor, an open country under a high roof that is
// meant to be seen across.
inline float drawDistance(float loaded,float outsideScale,int theme,bool scar,bool open=false) {
    constexpr float gallery[]={182.f,109.f,196.f,127.f,102.f,153.f};
    // 2.2.6 underlands: a land holds a longer view (was 214/186/224/196/180/206).
    constexpr float country[]={422.f,376.f,448.f,390.f,408.f,410.f};
    constexpr float abyss[]={282.f,211.f,274.f,236.f,194.f,260.f};
    if(theme<0 || theme>=6) return loaded*outsideScale;
    return (std::min)(loaded,scar?abyss[theme]:open?country[theme]:gallery[theme]);
}
}
