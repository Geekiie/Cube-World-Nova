#pragma once
#include "cube/ClosedDoorRay.h"
#include "cube/SurfaceShrines.h"
namespace cube::shrine_stone {
// Bounds of the owned 24 x 25 x 50 native goddess2 carving, split around
// the open space below the wings. The native renderer scales by width.
template<class Visit> void surfaces(const Zone::Object &o,Visit visit) {
    const float pitch=o.size[0]/24.f;
    auto band=[&](int x0,int y0,int z0,int x1,int y1,int z1) {
        float x=(.5f*(x0+x1)-12.f)*pitch,y=(.5f*(y0+y1)-12.5f)*pitch;
        float hx=(x1-x0)*.5f*pitch,hy=(y1-y0)*.5f*pitch;
        for(int i=0;i<(o.rotation&3);++i){float old=x;x=-y;y=old;std::swap(hx,hy);}
        door_ray::Volume v{o.position,{hx,hy,.5f*(z1-z0)*pitch}};
        v.center+=door_ray::Point(x,y,.5f*(z0+z1)*pitch);visit(v);
    };
    band(6,8,0,18,20,4);band(8,10,4,16,17,19);
    band(3,9,19,21,18,24);band(0,9,24,24,17,41);
    band(4,7,41,20,17,46);band(8,10,46,16,15,50);
    band(7,1,29,17,12,32);band(9,0,31,15,6,36);
}
}
