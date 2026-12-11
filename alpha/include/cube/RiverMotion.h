#pragma once
#include <algorithm>
#include "cube/OpenWaterSurface.h"
#include <cmath>
#include <cstdint>
namespace cube::river_motion {
constexpr short Absent=-32768;
struct Tile {short top=Absent; signed char dx=0,dy=0; bool flowing=false;};
struct Strip {int x,y,top;float dx,dy;unsigned key;int drop=0;};
inline unsigned phaseKey(int x,int y) {
    unsigned h=unsigned(x)*0x85ebca6bu^unsigned(y)*0xc2b2ae35u;h^=h>>16;h*=0x27d4eb2du;return h^(h>>15);
}
inline float cycle(double clock,unsigned key,float rate) {
    const double t=clock*rate+double(key&65535u)/65536.;return float(t-std::floor(t));
}
struct Point {double x,y,z;};
template<class Quad> void surface(const Strip &s,double clock,Quad emit) {
    const double vx=s.dx,vy=s.dy;
    for(unsigned lane=0;lane<2;++lane) {
        const unsigned k=s.key^(lane*0x9e3779b9u);
        const float t=cycle(clock,k,.47f+.06f*(k%4u));
        const float fade=std::max(0.f,std::min(1.f,std::min(t,1.f-t)*5.f));
        const double side=lane?.44:-.44;
        const double cx=s.x+.5+vx*(t-.5)*2.8-vy*side,cy=s.y+.5+vy*(t-.5)*2.8+vx*side;
        const double span=.48+.16*((k>>12)&3u),thick=.05+.032*((k>>16)&3u),z=s.top+.035;
        // Broken narrow bands curve downstream. Their silhouette is defined by water geometry.
        Point a{cx-vx*span-vy*thick,cy-vy*span+vx*thick,z},b{cx+vy*thick,cy-vx*thick,z};
        Point c{cx+vx*span*.86+vy*thick*.2,cy+vy*span*.86-vx*thick*.2,z},d{cx-vy*thick*.9,cy+vx*thick*.9,z};
        emit(a,b,c,d,fade);
    }
}
// Broad water rolls across the wind. Its short broken crests stay inside a five-voxel patch.
template<class Quad> void swell(const Strip &s,double clock,Quad emit) {
    const double along=.83, side=.5578;
    const double phase=clock*.85-double(s.x)*.19-double(s.y)*.128;
    const double t=.5+.5*std::sin(phase);
    const double advance=.67*std::sin(phase-.6), width=.045+.07*t;
    const double cx=s.x+.5+along*advance,cy=s.y+.5+side*advance;
    const double span=.64+.36*double((s.key>>10)&7)/7.;
    auto at=[&](double across,double forward) {
        return Point{cx-side*across+along*forward,cy+along*across+side*forward,s.top+.035};
    };
    const float fade=float(.12+.58*t*t);
    emit(at(-span,-width),at(.12,0),at(.16,width),at(-span,.015),fade);
    emit(at(.31,.02),at(span,.07-width),at(span,.07),at(.31,.02+width*.72),fade*.67f);
}
template<class Quad> void cascade(const Strip &s,double clock,Quad emit) {
    const float crossX=-s.dy,crossY=s.dx;
    const double frontX=s.x+.5+.585*s.dx,frontY=s.y+.5+.585*s.dy;
    // Three broad soft runs to a column, each a little out of step with its neighbours.
    for(unsigned lane=0;lane<3;++lane) {
        const unsigned k=s.key^(lane*0x9e3779b9u);
        const float t=cycle(clock,k,(2.4f+float((k>>9)%3u)*.7f)/std::max(2,s.drop));
        const float length=std::min(s.drop*.62f,1.1f+.4f*((k>>7)&3u));
        const double level=s.top-std::max(0.f,(s.drop-length)*t);
        const float center=(float(lane)-1.f)*.31f+.05f*(float((k>>3)&3u)-1.5f),w=.11f+.025f*((k>>5)&3u);
        const double x=frontX+center*crossX,y=frontY+center*crossY;
        emit(Point{x-w*crossX,y-w*crossY,level},Point{x+w*crossX,y+w*crossY,level},
             Point{x+w*.85*crossX,y+w*.85*crossY,level-length},Point{x-w*.85*crossX,y-w*.85*crossY,level-length},
             .26f+.72f*std::sin(t*3.14159f));
    }
}
}
