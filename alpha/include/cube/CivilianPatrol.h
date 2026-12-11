#pragma once
#include "cube/RegionalFreight.h"
#include <algorithm>
#include <cstdlib>

namespace cube::wollay {
// The native roaming party can attack from twenty blocks. Leave enough room
// for its followers and the corners its ten-block waypoint radius can cut.
constexpr int CivilianPatrolMargin=32;
inline bool nearCivicRectangle(int x,int y,int left,int right,int front,int back) {
    const int dx=(std::max)({0,left-x,x-right}),dy=(std::max)({0,front-y,y-back});
    return dx<=CivilianPatrolMargin && dy<=CivilianPatrolMargin &&
           dx*dx+dy*dy<=CivilianPatrolMargin*CivilianPatrolMargin;
}
inline bool inhabitedApproach(const TownPlan &town,const freight::Site &yard,int x,int y) {
    if(!town.compact)return false;
    const int u=town.turn?y-town.cy:x-town.cx,v=town.turn?x-town.cx:y-town.cy;
    const int e=town.extent,outer=e+9;
    if(nearCivicRectangle(u,v,-outer,outer,-e*2/3,e*2/3) ||
       nearCivicRectangle(u,v,-outer+32,outer-32,-outer,outer))return true;
    if(!yard.active)return false;
    const int along=yard.turn?y-yard.tableY:x-yard.tableX,across=yard.turn?x-yard.tableX:y-yard.tableY;
    const int half=yard.city?9:6;
    if(nearCivicRectangle(along,across,-half,half,-4,12))return true;
    const auto &p=yard.port;if(!p.ux && !p.uy)return false;
    const int a=(x-p.gateX)*p.ux+(y-p.gateY)*p.uy;
    const int b=(y-p.gateY)*p.ux-(x-p.gateX)*p.uy;
    const int reach=(p.x-p.gateX)*p.ux+(p.y-p.gateY)*p.uy;
    return nearCivicRectangle(a,b,-2,reach+p.span,-7,7) ||
           nearCivicRectangle(a,b,-2,3,(std::min)(0,-p.side)-2,(std::max)(0,-p.side)+2);
}
inline bool outsideTownRoute(const TownPlan &town,const freight::Site &yard,int x,int y,int endX,int endY) {
    if(!town.compact)return true;
    const int dx=endX-x,dy=endY-y;
    const int steps=(std::max)(1,((std::max)(std::abs(dx),std::abs(dy))+3)/4);
    for(int i=0;i<=steps;++i)if(inhabitedApproach(town,yard,x+dx*i/steps,y+dy*i/steps))return false;
    return true;
}
}
