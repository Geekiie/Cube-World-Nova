#pragma once
#include "cube/RegionalFreightState.h"
#include <algorithm>
#include <cstdlib>

namespace cube::freight {
// 2.2.12: a sea port's pier (30 long, on the sea: SeaShips.h) has a harbour basin dredged three deep
// on both sides of the deck, room for ships to lie alongside and to turn out to sea.
inline bool seaHarbour(const Landing &p) { return p.water==0 && p.span>=30 && (p.ux || p.uy); }
constexpr int HarbourInner=5, HarbourOuter=32;
inline int quayMouth(const Landing &p) { return p.span+(p.water?6:seaHarbour(p)?64:48); }

// Local coordinates start at the shore end of the pier. A boat approaches
// outside the low treads and rounds the head. The cut is broadest alongside
// the deck, with a shallower outer shelf and a rounded end in open water.
inline int dredgedDepth(const Landing &p,int u,int v) {
    if((!p.ux && !p.uy) || u < -1 || u>quayMouth(p))return 0;
    if(seaHarbour(p) && std::abs(v)>=HarbourInner && std::abs(v)<=HarbourOuter) {
        // The basin's seaward corners are rounded off.
        const int du=(std::max)(0,u-(quayMouth(p)-10)),dv=(std::max)(0,std::abs(v)-(HarbourOuter-10));
        return du*du+dv*dv<=100?3:0;
    }
    if(u<=p.span && v>=-3 && v<=4)return 2;
    int axis=7;
    if(u>p.span)axis-=(std::min)(4,(u-p.span)/3);
    const int tip=(std::max)(0,u-(quayMouth(p)-3));
    const int edge=(std::max)(std::abs(v-axis),tip);
    const int breadth=u<p.span+4?6:5;
    if(edge>=breadth || (u<1 && v>4))return 0;
    return (std::min)(3,breadth-edge);
}
inline int quayDepthAt(const Landing &p,int x,int y) {
    return dredgedDepth(p,(x-p.x)*p.ux+(y-p.y)*p.uy,(y-p.y)*p.ux-(x-p.x)*p.uy);
}
}
