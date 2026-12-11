#pragma once
#include "cube/WollayLands.h"
#include "cube/WorldDimensions.h"
#include <algorithm>
#include <cmath>

// Regional seats stand where water and roads meet. In worlds created with the
// confluence revision (World::m_marketTerritories >= 5) every regional seat's
// own scenery square carries a small river system: one outflow and two
// tributaries meet at a pool well outside the walls, on one of the city's
// four avenue axes. The freight survey (RegionalFreight surveyLanding) walks
// exactly those axes from the gates, so the seat's quay finds this water.
// Everything stays inside the seat's own 2048-block record square; each arm
// narrows to a spring before the square's edge, so neighbouring squares are
// never touched. The result is a river-field value in World::riverDistance
// units: 0 in the core, 0.02 at the wet edge, rising linearly beyond.
namespace cube::wollay::confluence {
constexpr float SeatRadius=704.f;   // the compact generator's regional-seat record radius
constexpr int PoolDistance=744;     // pool centre from the city centre (outside the 0.93 r suppression ring)
constexpr int Margin=56;            // springs end this far inside the record square

struct Arm { float ax,ay,ux,uy,length,nearCore,farCore,amplitude,phase; };
struct Plan { bool active=false; float px,py; Arm arms[3]; };

inline float armLength(float ax,float ay,float ux,float uy,int left,int bottom) {
    float best=1e9f;
    const float lo[2]={float(left+Margin),float(bottom+Margin)};
    const float hi[2]={float(left+2048-Margin),float(bottom+2048-Margin)};
    const float a[2]={ax,ay},u[2]={ux,uy};
    for(int k=0;k<2;++k) {
        if(u[k]>1e-4f)best=(std::min)(best,(hi[k]-a[k])/u[k]);
        else if(u[k]<-1e-4f)best=(std::min)(best,(lo[k]-a[k])/u[k]);
    }
    return (std::max)(0.f,best);
}

inline Plan plan(unsigned worldSeed,int cx,int cy,int recordSeed) {
    Plan p;
    // The Crown's walls, rings and pilgrim road keep their own surveyed waters.
    if((std::max)(std::abs(surveyCoordinate(cx)),std::abs(surveyCoordinate(cy)))<2600)return p;
    const unsigned key=landHash(worldSeed^0x636f6e66u,cx/256,cy/256)^unsigned(recordSeed);
    // The compact seat sits 128 blocks past its square's centre, so the two
    // negative axes have the broadest country. Choose one of those two.
    const bool alongX=(key&1u)!=0;
    const float dx=alongX?-1.f:0.f,dy=alongX?0.f:-1.f;
    const int left=cx/2048*2048,bottom=cy/2048*2048;
    // Patch 709: a revision-7 seat's wall stands 800 to 820 from its square (WollayLands.h GrandExtent), so
    // its pool lies 990 out, still 160 inside the seat's own square of the world.
    const int out=grandWide() ? 990 : PoolDistance;
    p.px=float(cx)+dx*out;p.py=float(cy)+dy*out;
    if(p.px<left+Margin+40 || p.py<bottom+Margin+40)return p;
    // Tangent: perpendicular to the outward axis. Tributaries run 70 degrees
    // off the outflow, so they always draw away from the walls.
    const float tx=-dy,ty=dx,c70=.342f,s70=.940f;
    const float dirs[3][2]={{dx,dy},{c70*dx+s70*tx,c70*dy+s70*ty},{c70*dx-s70*tx,c70*dy-s70*ty}};
    for(int i=0;i<3;++i) {
        auto &arm=p.arms[i];
        arm.ax=p.px;arm.ay=p.py;arm.ux=dirs[i][0];arm.uy=dirs[i][1];
        arm.length=armLength(arm.ax,arm.ay,arm.ux,arm.uy,left,bottom);
        // The outflow keeps a navigable breadth past the pool for the quay's lane.
        arm.nearCore=i==0?20.f:13.f;arm.farCore=i==0?9.f:2.f;
        arm.amplitude=i==0?6.f:float(14+int((key>>(4+i*5))%14));
        arm.phase=float((key>>(12+i*4))%16)*.3927f;
    }
    p.active=p.arms[0].length>=60.f;
    return p;
}

// Distance outside the core of one arm, in blocks (negative inside the core).
inline float armGap(const Arm &a,float x,float y) {
    const float rx=x-a.ax,ry=y-a.ay;
    const float s=rx*a.ux+ry*a.uy,lateral=ry*a.ux-rx*a.uy;
    if(s<0.f || a.length<=0.f)return 1e9f;
    const float t=(std::min)(1.f,s/a.length);
    const float core=a.nearCore+(a.farCore-a.nearCore)*t;
    // The meander grows away from the pool so all arms join it cleanly.
    const float bend=a.amplitude*(std::min)(1.f,s/120.f)*std::sin(s*.02417f+a.phase);
    if(s<=a.length)return std::fabs(lateral-bend)-core;
    const float ex=a.ax+a.ux*a.length,ey=a.ay+a.uy*a.length;
    const float endBend=a.amplitude*std::sin(a.length*.02417f+a.phase);
    const float ox=x-(ex-a.uy*endBend),oy=y-(ey+a.ux*endBend);
    return std::sqrt(ox*ox+oy*oy)-a.farCore;
}

inline float field(const Plan &p,int x,int y) {
    if(!p.active)return 1e9f;
    const float fx=float(x)+.5f,fy=float(y)+.5f;
    const float ox=fx-p.px,oy=fy-p.py;
    // Cheap rejection: nothing reaches farther than the record square.
    float gap=std::sqrt(ox*ox+oy*oy)-26.f;
    if(gap>2100.f)return 1e9f;
    for(const auto &arm:p.arms)gap=(std::min)(gap,armGap(arm,fx,fy));
    // Shoulders: ten blocks from the core to the dry edge, then a valley floor
    // about forty blocks wide each side where the bank flattening fades out.
    if(gap<=0.f)return 0.f;
    return gap<=10.f?gap*.002f:.02f+(gap-10.f)*.006f;
}
}
