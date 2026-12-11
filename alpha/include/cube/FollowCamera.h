#pragma once
#include "cube/World.h"
#include "cube/WorldDimensions.h"
#include "cube/ClosedDoorRay.h"
#include "cube/ShrineStone.h"
#include "plasma/Matrix.h"
#include <array>
#include <algorithm>

namespace cube::follow_camera {
using Point=plasma::Vector<3,Fixed>;
using Direction=plasma::Vector<3,float>;

struct Boom {Point focus;float distance;};
#include "cube/RoomCamera.inl"
inline Boom fit(World &world,const Point &body,const Point &eye,const Point &smoothed,
                const plasma::Matrix<float> &orientation,const Direction &backward,float zoom,long long vendor=0,float *counterSlide=nullptr,int elapsed=0)
{
    // These match the original center and four near-plane corners. Sweep the
    // same rectangle on the approach to the pivot as on the camera boom.
    std::array<Point,5> offsets{};
    offsets[0]=Point(0,0,0);
    for(int i=0;i<4;++i)
        offsets[i+1]=Point(orientation.transformDirection(Direction(
            (i&1)?.24f:-.24f,(i&2)?.18f:-.18f,0.f)));
    // Gather current closed fittings once, including an object centered
    // across the zone seam. Keep fixed coordinates until the subtraction:
    // a half-block-wide door must still cut a ray at the world center.
    Direction boundsMin,boundsMax;
    const Direction lag(smoothed-body);
    for(int i=0;i<3;++i) {
        const float nativeEye=i==2?float(eye[2]-body[2]):0.f;
        const float retreat=backward[i]*zoom;
        boundsMin[i]=(std::min)({0.f,lag[i],nativeEye})+(std::min)(0.f,retreat)-.5f;
        boundsMax[i]=(std::max)({0.f,lag[i],nativeEye})+(std::max)(0.f,retreat)+.5f;
    }
    // Reserve the possible work-bay shoulder when gathering nearby closed
    // doors. The boom and near plane still use the normal five collision rays.
    auto *atBody=world.zone(int(body[0])/256,int(body[1])/256);
    bool workplace=false,stairTurn=false;
    if(atBody && zoom>=5.f) {
        if(atBody->m_pumpAxisY>=0) {
            const int x=int(body[0])-atBody->m_position[0]*256;
            workplace=std::abs(x-69)<=11 && std::abs(int(body[1])-atBody->m_pumpAxisY+13)<=18 &&
                      std::abs(int(body[2])-atBody->m_pumpBed)<=8;
        }
        if(atBody->m_cavernRelief && atBody->m_depthTownX>=0) {
            const int x=int(body[0])-atBody->m_depthTownX,y=int(body[1])-atBody->m_depthTownY;
            const int z=int(body[2])-atBody->m_depthGrade;
            stairTurn=std::abs(y)<=8 && ((x>=8 && x<=19 && std::abs(z+17)<=3) ||
                (x<=-8 && x>=-13 && (std::abs(z+8)<=3 || std::abs(z+26)<=3)));
        }
        if(atBody->m_depthTownX>=0) {
            workplace|=std::abs(std::abs(int(body[0])-atBody->m_depthTownX)-12)<=10 &&
                       std::abs(int(body[1])-atBody->m_depthTownY-43)<=9 &&
                       int(body[2])<atBody->m_depthGrade-12;
        }
    }
    const bool indoors=zoom>1.f && overhead(world,eye);
    const float shoulderRoom=vendor?3.f:stairTurn?2.5f:(workplace || indoors)?1.25f:0.f;
    for(int i=0;i<2;++i){boundsMin[i]-=shoulderRoom;boundsMax[i]+=shoulderRoom;}
    std::vector<door_ray::Volume> closures;
    const auto first=[&](int axis){return (std::max)(0,(int(body[axis]+Fixed(boundsMin[axis]))-8)/BlocksPerZone);};
    const auto last=[&](int axis){return (std::min)(ZonesPerWorld-1,(int(body[axis]+Fixed(boundsMax[axis]))+8)/BlocksPerZone);};
    const int firstX=first(0),lastX=last(0),firstY=first(1),lastY=last(1);
    for(int zy=firstY;zy<=lastY;++zy)for(int zx=firstX;zx<=lastX;++zx) {
        auto *zone=world.zone(zx,zy);
        if(!zone)continue;
        for(const auto &o:zone->m_objects) {
            auto keep=[&](const door_ray::Volume &v) {
                const Direction shift(v.center-body);
                for(int i=0;i<3;++i)
                    if(shift[i]+v.half[i]<boundsMin[i] || shift[i]-v.half[i]>boundsMax[i])return;
                closures.push_back(v);
            };
            if(door_ray::stops(o,true))keep(door_ray::volume(o));
            else if(surface_shrines::roadStatue(o)) {
                const Direction delta(o.position-body);
                if(delta[0]+1.2f>=boundsMin[0] && delta[0]-1.2f<=boundsMax[0] &&
                   delta[1]+1.2f>=boundsMin[1] && delta[1]-1.2f<=boundsMax[1] &&
                   delta[2]+4.3f>=boundsMin[2] && delta[2]<=boundsMax[2])
                    shrine_stone::surfaces(o,keep);
            }
        }
    }
    auto sweep=[&](const Point &from,const Direction &direction,float length) {
        float safe=length;
        for(const Point &offset:offsets) {
            if(safe<=0.f)break;
            const float limit=safe+.12f;
            const Point origin=from+offset;
            float hit=world.cameraTerrainRay(origin,direction,limit);
            for(const auto &door:closures)hit=door_ray::intercept(door,origin,direction,hit);
            if(hit<limit)safe=(std::min)(safe,(std::max)(0.f,hit-.12f));
        }
        return safe;
    };
    auto constrain=[&](const Point &wanted) {
        const Direction rise(wanted-body);
        const float length=rise.length();
        if(length<.001f)return body;
        const Direction direction=rise/length;
        const float allowed=sweep(body,direction,length);
        return allowed>=length?wanted:body+Point(direction*allowed);
    };

    auto usable=[&](const Point &from) {
        const float open=sweep(from,backward,zoom);
        return indoors?windowClearance(world,from,backward,open,int(body[2]-Fixed(.2f))):open;
    };
    const Point high=constrain(smoothed);
    Boom result{high,usable(high)};
    // A fully valid high pivot can still face an eave or a cave roof that leaves
    // just a fraction of one block behind the head: an eye-height pivot on the
    // same vertical axis may open materially more. A stair rail or a cavern wall
    // can fill the near plane while a short central boom still looks valid: a
    // shoulder to either side may open more. Both are offsets from the high pivot.
    bool wantLow=false;float wantSide=0.f,bestLength=result.distance;
    Point lowered=high;
    if(zoom>=3.f && result.distance<(std::min)(4.5f,zoom*.55f) &&
       high[2].raw>eye[2].raw+Fixed(.28f).raw) {
        Point lower=high;lower[2]=eye[2];
        lower=constrain(lower);
        const float alternate=usable(lower);
        if(alternate>result.distance+1.15f){wantLow=true;lowered=lower;bestLength=alternate;}
    }
    const auto lateral=orientation.transformDirection(Direction(1,0,0));
    if((stairTurn || workplace || indoors) && bestLength<(stairTurn?(std::min)(7.5f,zoom*.8f):2.75f)) {
        const Point center=wantLow?lowered:high;
        const float offset=stairTurn?2.35f:1.1f;
        for(float side:{offset,-offset}) {
            const float length=usable(constrain(center+Point(lateral*side)));
            if(length>bestLength+.75f){bestLength=length;wantSide=side;}
        }
    }
    auto pivotAt=[&](float low,float side) {
        Point p=high;
        if(low>0.f)p[2]=high[2]+Fixed(float(eye[2]-high[2])*low);
        if(side!=0.f)p=p+Point(lateral*side);
        return low>0.f || side!=0.f?constrain(p):high;
    };
    if(!(counterSlide && elapsed>0)) {
        // Survey trials (ShrineView) take the best pivot directly.
        if(wantLow || wantSide!=0.f) {
            const Point pivot=pivotAt(wantLow?1.f:0.f,wantSide);
            result={pivot,usable(pivot)};
        }
    } else {
        // The live camera holds its chosen pivot until another is clearly
        // better, then eases to it. Switching each frame between the high,
        // lowered and shoulder pivots was what made the camera snap, jitter
        // and swing from side to side along cave walls, roofs and stairs.
        static thread_local struct { const World *world=nullptr; bool low=false; float side=0.f, lowNow=0.f, sideNow=0.f; } held;
        if(held.world!=&world){held={};held.world=&world;}
        if(wantLow!=held.low || wantSide!=held.side) {
            const Point keep=pivotAt(held.low?1.f:0.f,held.side);
            const float kept=usable(keep);
            const bool plain=!wantLow && wantSide==0.f;
            // Return to the plain boom once it is nearly as open; leave it only for a clear gain.
            if(bestLength>=kept+(plain?-.35f:.6f) || kept<.5f){held.low=wantLow;held.side=wantSide;}
        }
        const float ease=(std::min)(1.f,elapsed*.006f);
        held.lowNow+=((held.low?1.f:0.f)-held.lowNow)*ease;
        held.sideNow+=(held.side-held.sideNow)*ease;
        if(std::abs(held.lowNow)<.002f)held.lowNow=0.f;
        if(std::abs(held.sideNow)<.002f)held.sideNow=0.f;
        if(held.lowNow>0.f || held.sideNow!=0.f) {
            const Point pivot=pivotAt(held.lowNow,held.sideNow);
            result={pivot,usable(pivot)};
        }
    }
    if(vendor && counterSlide) {
        const auto &visitors=atCounter(world,vendor,body);
        const auto right=orientation.transformDirection(Direction(1,0,0));
        const Point home=result.focus;
        auto view=[&](float side) {
            const Point pivot=constrain(home+Point(right*side));
            return Boom{pivot,usable(pivot)};
        };
        float best=counterClearance(world,visitors,result,backward);
        float wanted=0;
        for(float side:{2.65f,-2.65f,1.35f,-1.35f}) {
            const float stable=std::abs(side-*counterSlide)<.7f?.22f:0.f;
            const float score=counterClearance(world,visitors,view(side),backward)-.18f*std::abs(side)+stable;
            if(score>best+.05f){best=score;wanted=side;}
        }
        const float step=(std::min)(.65f,(std::max)(.01f,elapsed*.009f));
        *counterSlide+=(std::clamp)(wanted-*counterSlide,-step,step);
        if(std::abs(*counterSlide)>.001f)result=view(*counterSlide);
    }
    return result;
}
}
