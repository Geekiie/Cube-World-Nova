#pragma once
#include <algorithm>
#include <cmath>
namespace cube::angling::pond {
// The round park tree has a quarter-radius trunk, six rising branch segments
// and a terminal crown. Reserve its whole square even where a zone edge
// pushes the crown inward. Only wood, leaves and their emitters use this area.
#define NOVA_POND_INLET 1
constexpr int PerchRun=0x50534c00;
constexpr int parkTreeRadius=9;
constexpr int parkTreeReach=2*parkTreeRadius;
// One connected swimming reach, a sheltered side pool and a long shallow bar.
// Absolute garden offsets and the town key give adjacent zones the same bank.
inline float waterEdge(unsigned seed,int x,int y) {
    auto bowl=[](float u,float v,float radiusX,float radiusY) {
        return 1.f-u*u/(radiusX*radiusX)-v*v/(radiusY*radiusY);
    };
    const float bend=1.f+float((seed>>8)%3u);
    const float main=bowl(float(x),float(y)+.5f,10.2f,7.3f);
    const float inlet=bowl(float(x+8),float(y)+bend+1.f,6.3f+float(seed%3u),4.8f);
    const float bar=bowl(float(x+2),float(y+5),6.4f,3.f+float((seed>>18)%3u));
    return (std::max)(main,(std::max)(inlet,bar*.65f));
}
inline bool basin(int x,int y,unsigned seed=0) {
    // Keep the old alder's root plate on land and the three return treads wet.
    if(x<=-5 && x>=-10 && y>=5)return false;
    return waterEdge(seed,x,y)>0.f;
}
inline bool dryLanding(int x,int y) {
    return (x>=12 && x<=17 && y>=0 && y<=6) || (x>=13 && x<=19 && y>=-1 && y<=2);
}
inline float gardenRelief(unsigned seed,int dx,int dy,float nativeRise) {
    const float outer=std::clamp(float(21-(std::max)(std::abs(dx),std::abs(dy)))/5.f,0.f,1.f);
    if(outer<=0.f || dryLanding(dx,dy) || (dx>=3 && dx<=15 && dy>=-3 && dy<=5))return 0.f;
    if(std::abs(dx+7)<=3 && std::abs(dy-7)<=3)return 0.f;
    const float edge=waterEdge(seed,dx,dy);
    // Rise gradually behind the southern bank and open a clear casting apron opposite.
    const float inland=std::clamp(-edge*.9f,0.f,1.f);
    const float fold=float((int((seed>>16)&7u)-3)*dx+7*dy)*.022f;
    return outer*inland*std::clamp(nativeRise*.26f+fold,-1.8f,3.f);
}
constexpr bool decking(int dx,int dy) {
    return dx>=4 && dx<=14 && dy>=-2 && dy<=(dx>=8?4:2);
}
// Broad treads on the working side of the pier; one voxel per swimming step.
#define NOVA_WATER_LANDING 1
constexpr int returnTread(int dx,int dy) {return dx>=4 && dx<=6 && dy>=3 && dy<=5?2-dy:0;}
constexpr bool clearing(int dx,int dy) {
    return dx>=-parkTreeReach && dx<=parkTreeReach && dy>=-parkTreeReach && dy<=parkTreeReach;
}
inline int depth(int dx,int dy,unsigned seed=0) {
    const float edge=waterEdge(seed,dx,dy);
    int water=edge>.65f?5:edge>.43f?4:edge>.23f?3:edge>.10f?2:1;
    if(dx<-5 && dy<=0 && edge>.31f)++water;
    if(dx>=-3 && dx<=2 && std::abs(dy)<=2)water=5;
    return water;
}
// Local coordinates relative to the water's centre and its dry bank grade.
// Wood is drawn last, so its low bough remains visible beneath the outer leaves.
#define NOVA_POND_BANK_ALDER 1
constexpr int alderX=-7,alderY=6;
template<class Voxel>
void bankAlder(unsigned seed,Voxel voxel) {
    struct Crown {int x,y,h,rx,ry,rh;};
    constexpr Crown branches[]={
        {-7,6,9,3,3,3},{-9,8,8,3,2,2},{-5,8,8,3,2,2},
        {-5,4,7,3,2,2},{-2,2,6,3,2,2},{0,1,5,2,2,1}
    };
    for(const auto &tip:branches) {
        for(int y=-tip.ry;y<=tip.ry;++y) for(int x=-tip.rx;x<=tip.rx;++x) {
            for(int z=-tip.rh;z<=tip.rh;++z) {
                const int ax=tip.x+x,ay=tip.y+y,h=tip.h+z;
                const int shape=36*x*x/(tip.rx*tip.rx)+36*y*y/(tip.ry*tip.ry)+36*z*z/(tip.rh*tip.rh);
                const unsigned grain=seed+unsigned(ax+16)*41u+unsigned(ay+4)*67u+unsigned(h)*23u;
                if(shape<=33+int((grain^(grain>>4))%9)) {
                    const int light=3*z-x+y+int((grain>>2)%5);
                    voxel(ax,ay,h,false,light);
                }
            }
        }
    }
    auto wood=[&](int x,int y,int h) {voxel(x,y,h,true,(x+3*y+5*h+64)%9);};
    for(int h=1;h<=9;++h)wood(alderX,alderY,h);
    for(int h=1;h<=5;++h)wood(alderX-1,alderY,h);
    for(int h=1;h<=3;++h)wood(alderX,alderY+1,h);
    wood(-9,6,1);wood(-7,8,1);
    // Hold the long horizontal limb on face-connected steps; the line and
    // swimmers can pass through open air below the limb at the water's edge.
    constexpr int forks[][3]={
        {-8,6,6},{-8,7,6},{-9,7,6},{-9,7,7},{-9,8,7},
        {-7,7,7},{-6,7,7},{-6,8,7},{-5,8,7},
        {-7,5,4},{-6,5,4},{-6,4,4},{-6,4,5},{-5,4,5},
        {-5,3,5},{-4,3,5},{-4,3,6},{-3,3,6},{-3,2,6},
        {-2,2,6},{-2,2,5},{-1,2,5},{-1,1,5},{0,1,5}
    };
    for(const auto &limb:forks)wood(limb[0],limb[1],limb[2]);
}

}
