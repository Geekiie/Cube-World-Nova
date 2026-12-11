#pragma once
#include "cube/CameraBookmark.h"
#include "cube/FollowCamera.h"
#include "cube/SurfaceShrines.h"
#include <cmath>

namespace cube::shrine_view {
using Point=surface_shrines::Point;
using Direction=plasma::Vector<3,float>;
inline bool nearby(World &w,const Point &feet,Point &shrine) {
    const int x=int(feet[0]),y=int(feet[1]);float best=64.f;
    bool found=false;
    for(int zy=(y-8)/256;zy<=(y+8)/256;++zy)for(int zx=(x-8)/256;zx<=(x+8)/256;++zx) {
        Zone *zone=w.zone(zx,zy);
        if(!zone)continue;
        for(const auto &object:zone->m_objects) {
            if(!surface_shrines::roadStatue(object))continue;
            const Direction delta(object.position-feet);
            float d=delta[0]*delta[0]+delta[1]*delta[1];
            if(d<best && std::abs(delta[2])<3.f){best=d;shrine=object.position;found=true;}
        }
    }
    return found;
}
// Called once on arrival. Frame a real side of the figure and a dry way past
// the traveler. Free camera movement resumes on the very next input frame.
inline Bookmark arrival(World &w,const Point &body,const Point &eye,Bookmark preferred,bool saved) {
    Point shrine;if(preferred.zoom<2.5f || !nearby(w,body,shrine))return preferred;
    Point pivot=eye;pivot[2]+=Fixed(.5f);
    const Direction figure(shrine-body);
    float best=-10000.f;Bookmark result=preferred;
    constexpr float offsets[]={0,-30,30,-65,65,-100,100,-135,135,180};
    for(float offset:offsets) {
        Bookmark trial=preferred;trial.yaw+=offset;
        if(offset!=0 || !saved)trial.pitch=106.f;
        plasma::Matrix<float> matrix;matrix.identity();matrix.rotateZ(trial.yaw);matrix.rotateX(trial.pitch);
        const Direction forward=matrix.transformDirection(Direction(0,0,1));
        const float length=follow_camera::fit(w,body,eye,pivot,matrix,-1.f*forward,trial.zoom).distance;
        if(saved && offset==0 && length>=trial.zoom-.24f)return preferred;
        // A blocked, straight-on view with the shrine over the head takes
        // precedence over a previously clear saved angle only if space changed.
        float lateral=std::abs(figure[0]*forward[1]-figure[1]*forward[0]);
        float score=length*1.8f+(std::min)(lateral,3.f)*1.15f-std::abs(offset)*.001f;
        int z=surface_shrines::exterior(w.getField(int(body[0]),int(body[1]),nullptr));
        for(int step=2;z>=0 && step<=8;step+=2) {
            const int next=surface_shrines::exterior(w.getField(int(body[0]+Fixed(forward[0]*step)),int(body[1]+Fixed(forward[1]*step)),nullptr));
            if(next<0 || std::abs(next-z)>2)break;
            z=next;score+=.7f;
        }
        if(score>best){best=score;result=trial;}
    }
    return result;
}
}
