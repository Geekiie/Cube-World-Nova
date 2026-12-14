#pragma once
#include "cube/AirWays.h"
#include "cube/ClosedDoorRay.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include <cmath>

namespace cube::cliff_hook {
using Point=plasma::Vector<3,Fixed>;using Vec=plasma::Vector<3,float>;
constexpr float Reach=36.f,Snap=39.f;
constexpr int Rest=220;
struct Seat {Point point{0,0,0},top{0,0,0};Vec normal{0,0,0},out{0,0,0};float distance=0;bool rim=false;};
inline bool furniture(const Zone::Object &o) {
    const int t=o.type;
    return door_ray::stops(o,true) || t==StaticObjectChest || t==StaticObjectTable || t==StaticObjectBench ||
        t==StaticObjectBed || t==StaticObjectStatue ||
        (t>=StaticObjectShelf1 && t<=StaticObjectSandstoneShelf3);
}
inline bool clearObjects(World &w,const Point &from,const Point &to,const Vec &half) {
    const Vec delta(to-from);const float span=delta.length();
    const Vec direction=span>.0001f?delta/span:Vec(0,0,0);
    const int x0=(std::min)(int(from[0]),int(to[0])),x1=(std::max)(int(from[0]),int(to[0]));
    const int y0=(std::min)(int(from[1]),int(to[1])),y1=(std::max)(int(from[1]),int(to[1]));
    const int pad=int(std::ceil((std::max)(half[0],half[1])))+8;
    for(int x=(std::max)(0,x0-pad)/256;x<=(x1+pad)/256;++x)
        for(int y=(std::max)(0,y0-pad)/256;y<=(y1+pad)/256;++y) {
            auto *zone=w.zone(x,y);if(!zone)continue;
            for(const auto &object:zone->m_objects)if(furniture(object)) {
                auto volume=door_ray::volume(object);
                if(volume.half[0]<=0.f || volume.half[1]<=0.f || volume.half[2]<=0.f)continue;
                volume.half+=half;
                if(door_ray::intercept(volume,from,direction,span+.001f)<=span)return false;
            }
        }
    return true;
}
inline bool solid(World &w,const plasma::Vector<3,int> &p) {
    if(p[0]<0 || p[1]<0 || !w.zone(p[0]/256,p[1]/256))return false;
    const auto &b=w.getBlock(p[0],p[1],p[2],nullptr);
    return b.isSolid();
}
inline bool holds(World &w,const Point &point,const Vec &normal) {
    return solid(w,toBlock(point+Point(normal*.145f)));
}
inline Vec sightAim(World &w,Creature &c,Point eye,Vec direction) {
    const float d=w.cameraTerrainRay(eye,direction,Reach+32.f);
    Vec toward(eye+Point(direction*(d+.04f))-c.sightPosition());
    if(toward.squaredLength()<.1f)return direction;
    toward.normalize();
    return toward;
}
inline bool find(World &w,Creature &c,const Point &from,Vec aim,Seat &seat) {
    const float length=aim.length();if(!std::isfinite(length) || length<.001f)return false;
    aim/=length;const float d=w.cameraTerrainRay(from,aim,Reach);
    if(d<=.35f || d>=Reach-.01f)return false;
    const Point impact=from+Point(aim*(d+.025f));const auto struck=toBlock(impact);
    const auto before=toBlock(from+Point(aim*(d-.025f)));
    const Point face=from+Point(aim*(d-.025f));
    if(!solid(w,struck) || !w.interactionLine(from,face,Reach) || !clearObjects(w,from,face,{0,0,0}))return false;
    Seat found{};found.normal=aim;found.point=from+Point(aim*(d-.12f));found.distance=d;
    if(w.getBlock(struck[0],struck[1],struck[2],nullptr).blockType()!=BlockLeaves && struck[2]==before[2] && ((struck[0]!=before[0])!=(struck[1]!=before[1]))) {
        const Vec outside(float(before[0]-struck[0]),float(before[1]-struck[1]),0.f);
        for(int up=1;up<=3;++up) {
            const int z=struck[2]+up;
            if(w.getBlock(struck[0],struck[1],z,nullptr).isSolid())continue;
            const Point top(Fixed(struck[0])+.5f,Fixed(struck[1])+.5f,Fixed(z));
            const Point lip=top+Point(outside*.56f+Vec(0,0,-.12f));
            if(holds(w,lip,-1.f*outside) && airways::clearRim(w,c,top,outside) && w.interactionLine(from,lip,Snap) && clearObjects(w,from,lip,{0,0,0})) {
                found.rim=true;found.top=top;found.out=outside;found.point=lip;found.normal=-1.f*outside;
            }
            break;
        }
    }
    if(!holds(w,found.point,found.normal))return false;
    seat=found;return true;
}
}
