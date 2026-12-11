#pragma once
#include "cube/WollayAngling.h"
#include "cube/Fixed.h"

namespace cube { namespace angling {
enum FishCell { DryCell, WetCell, ClosedCell };
struct FishBody { const char *name; float girth,length,height; int voxels; };
constexpr FishBody fishBodies[]={
    {"storm",.72f,1.30f,.64f,19},{"koi",.64f,1.05f,.54f,16},
    {"abyss",.86f,1.50f,.68f,19},{"sky",.72f,1.10f,.48f,15},
    {"leviathan",2.10f,4.90f,2.20f,26},{"perch",.61f,.99f,.55f,15},
    {"char",.82f,1.50f,.62f,20}
};
inline int schoolKind(int tag) {
    return (tag&~255)==FishTag && (tag&255)<SchoolCount ? tag&255 : -1;
}
template<class Sample>
bool insideMedium(const plasma::Vector<3,Fixed> &at,int kind,float yaw,Sample sample) {
    const auto &body=fishBodies[kind];
    const auto centre=toBlock(at);
    const bool flying=kind==Sky;
    if(sample(centre[0],centre[1],centre[2])!=(flying?DryCell:WetCell)) return false;
    // A horizontal, tapered hull follows the spine. Only the uppermost
    // surface may leave water, and it must never pass through an ice cap.
    const float a=yaw*.01745329252f;
    const plasma::Vector<3,float> along(-std::sin(a),std::cos(a),0),side(along[1],-along[0],0);
    for(float station:{-.80f,0.f,.80f}) for(float flank:{-.82f,0.f,.82f}) {
        const auto offset=along*(station*body.length*.5f)+side*(flank*body.girth*(station==0?.5f:.32f));
        const auto point=at+plasma::Vector<3,Fixed>(offset);
        const int x=toBlock(point[0]),y=toBlock(point[1]);
        const int bottom=toBlock(point[2]-Fixed(body.height*.39f));
        const int top=toBlock(point[2]+Fixed(body.height*.5f));
        for(int z=bottom;z<=top;++z) {
            const auto cell=sample(x,y,z);
            if(flying?cell!=DryCell:cell==ClosedCell || (z<=centre[2] && cell!=WetCell)) return false;
        }
    }
    return true;
}
template<class Sample>
bool swimCourse(const plasma::Vector<3,Fixed> &from,const plasma::Vector<3,float> &delta,int kind,float yaw,Sample sample) {
    const int steps=(std::max)(1,int(std::ceil(delta.length()*4.f)));
    for(int i=1;i<=steps;++i)
        if(!insideMedium(from+plasma::Vector<3,Fixed>(delta*(float(i)/steps)),kind,yaw,sample)) return false;
    return true;
}

#define WOLLAY_SCHOOL_DETOUR 1
// The school has to get below a shelf before it can turn a long body.
// Try a short piece of each course in the same physical medium as the swim.
template<class CanTravel>
plasma::Vector<3,float> escapeCourse(plasma::Vector<3,float> goal,bool clockwise,bool inAir,CanTravel canTravel) {
    using V=plasma::Vector<3,float>;
    const V dive(0,0,-1), rise(0,0,1);
    if(goal[2]<-.15f && canTravel(dive))return dive;
    V flat(goal[0],goal[1],0);
    if(flat.squaredLength()>.001f)flat.normalize();else flat={1,0,0};
    const float turn=clockwise?1.f:-1.f;
    V side(-flat[1]*turn,flat[0]*turn,0);
    // Keeping one course long enough to clear the corner prevents a fish
    // alternating between the two faces of the same voxel.
    for(float slope:{0.f,-.65f,.45f}) {
        for(float angle:{.70f,-.70f,1.57f,-1.57f,2.40f,-2.40f}) {
            V trial=flat*std::cos(angle)+side*std::sin(angle);
            trial[2]=slope;
            trial.normalize();
            if(canTravel(trial))return trial;
        }
    }
    if(!inAir && canTravel(dive))return dive;
    if(canTravel(rise))return rise;
    return {0,0,0};
}
} }
