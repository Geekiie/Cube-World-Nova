#pragma once
#include "cube/WollayCrown.h"
#include <algorithm>
#include <cmath>
#include <climits>

namespace cube::wollay {
constexpr int RoyalJunctionReach=1024;
inline bool nearRoyalJunction(const CrownPlan &p,int x,int y,int margin=0) {
    if(p.span!=CrownApproach)return false;
    const auto here=crownLocal(p,x,y);
    const int ax=magnitude(here.u),ay=magnitude(here.v),r=largest(ax,ay);
    const int reach=RoyalJunctionReach+margin+8;
    if(r>p.span+reach)return false;
    if(nearer(ax,ay)<=reach || r<=CrownWallRadius+reach)return true;
    for(int ring=1;ring<=3;++ring)if(magnitude(r-ring*CrownRing)<=reach)return true;
    return magnitude(x-StarterX)<=reach && y>=p.cy-reach && y<=StarterY+reach;
}
// At a crossroads the narrower royal road is dressed last. Project the cart
// lane onto that actual pavement, so the two surfaces share an elevation on
// both sides of a zone boundary. Keep the old royal floor and limit each
// approach to a rise or fall of one block in four.
template<class Grade> int cartJunctionGrade(const CrownPlan &p,int x,int y,int cart,Grade grade) {
    if(p.span!=CrownApproach)return cart;
    const auto local=crownLocal(p,x,y);
    constexpr int reach=RoyalJunctionReach;
    const int au=magnitude(local.u),av=magnitude(local.v),r=largest(au,av);
    if(r>p.span+reach)return cart;
    const auto surface=crownColumn(p,x,y).ground;
    if(surface!=RoadSurface::Wild && surface!=RoadSurface::Shoulder)return grade(x,y);
    int lower=-32768,upper=32767,nearest=INT_MAX,closest=cart;
    auto fit=[&](int u,int v) {
        const int dx=local.u-u,dy=local.v-v;
        if(magnitude(dx)>reach || magnitude(dy)>reach)return;
        const int distance=int(std::hypot(double(dx),double(dy)));
        if(distance>reach)return;
        const auto anchor=crownWorld(p,u,v);
        const auto column=crownColumn(p,anchor.u,anchor.v);
        if(column.ground==RoadSurface::Wild || column.ground==RoadSurface::Shoulder ||
           column.house || (column.canal && !column.bridge))return;
        const int h=grade(anchor.u,anchor.v),allow=distance/4;
        lower=(std::max)(lower,h-allow);upper=(std::min)(upper,h+allow);
        if(distance<nearest) {nearest=distance;closest=h;}
    };
    // Each axis has a finite end. Take the closest point on the full width
    // of each carriageway so a perpendicular cart does not leave a lip.
    const int width=ringRoadWidth(r);
    fit(std::clamp(local.u,-p.span,p.span),std::clamp(local.v,-width,width));
    fit(std::clamp(local.u,-width,width),std::clamp(local.v,-p.span,p.span));
    for(int i=1;i<=3;++i) {
        const int ring=i*CrownRing;
        if(magnitude(r-ring)>reach+2)continue;
        const int sideX=local.u<0?-ring:ring,sideY=local.v<0?-ring:ring;
        fit(std::clamp(local.u,sideX-2,sideX+2),std::clamp(local.v,-ring,ring));
        fit(std::clamp(local.u,-ring,ring),std::clamp(local.v,sideY-2,sideY+2));
    }
    const int starterU=StarterX-p.cx,starterEnd=StarterY-136-p.cy;
    if(const auto *lane=crownsurvey::feeder(p)) {
        // Revision 7: the nearest point of the surveyed starter lane.
        float at=0.f;
        if(lane->distance(local.u,local.v,&at)<reach+3) {
            const auto on=lane->point(at);
            fit(on.u,on.v);
        }
    } else if(magnitude(local.u-starterU)<reach+3 && local.v>=-reach && local.v<=starterEnd+reach)
        fit(std::clamp(local.u,starterU-3,starterU+3),std::clamp(local.v,0,starterEnd));
    if(local.u>=ForgottenFork-reach && local.u<=ForgottenFork+ForgottenLength+reach && av<=reach+64) {
        const int along=std::clamp(local.u-ForgottenFork,0,ForgottenLength);
        const int centre=forgottenV(along);
        fit(ForgottenFork+along,std::clamp(local.v,centre-2,centre+2));
    }
    const int rim=CrownWallRadius;
    if(r<=rim+reach) {
        const int xwall=local.u<0?-rim:rim,ywall=local.v<0?-rim:rim;
        fit(xwall,std::clamp(local.v,-rim,rim));fit(std::clamp(local.u,-rim,rim),ywall);
    }
    // Closely adjoining plaza and road geometry may intentionally stand on
    // different levels. In that small overlap follow the nearer pavement.
    return lower<=upper?std::clamp(cart,lower,upper):std::clamp(closest,upper,lower);
}
}
