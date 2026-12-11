#pragma once
#include <algorithm>
#include <cmath>

namespace cube { namespace shore {

// Doubles keep sub-block detail at the original world's eight-million-block coordinates.
struct Point { double x,y; };
inline Point operator+(Point a,Point b) { return {a.x+b.x,a.y+b.y}; }
inline Point operator-(Point a,Point b) { return {a.x-b.x,a.y-b.y}; }
inline Point operator*(Point a,double k) { return {a.x*k,a.y*k}; }

// A grazing view compresses one side of the ring to a fraction of a screen
// pixel. Keep its entrance readable at the rod's ordinary casting distance.
#define NOVA_SHORE_CREST_WIDTH 1
// The original nine-layer paper lantern has lit panes on layers 2 through 5.
// Its plant position is the bottom of the metal frame on the supporting block.
#define NOVA_LANTERN_GLASS_ORIGIN 1
inline float lanternGlassHeight(int voxelLayers,float drawnScale) {
    return float(voxelLayers)*(4.f/9.f)*drawnScale;
}

inline double crestWidth(double height,double horizontal,double age) {
    const double grazing=horizontal/(std::max)(2.,std::abs(height));
    return (.088-.034*age)*(1.+.17*(std::min)(3.,grazing));
}

inline bool reflectedPoint(Point eye,double eyeZ,Point lamp,double lampZ,int surface,Point &spot) {
    const double eyeHeight=eyeZ-surface,lampHeight=lampZ-surface;
    if(eyeHeight<.08 || lampHeight<.08)return false;
    spot=eye+(lamp-eye)*(eyeHeight/(eyeHeight+lampHeight));
    return true;
}

// Clip each trapezium against the exposed water cells it actually covers. A shore,
// ice sheet or pier can therefore cut a moving crest partway through one segment.
inline int clipEdge(const Point *in,int n,Point *out,int axis,double edge,bool lower) {
    if(!n)return 0;
    auto coordinate=[axis](Point v) { return axis?v.y:v.x; };
    Point a=in[n-1];
    double da=coordinate(a)-edge;
    int count=0;
    for(int i=0;i<n;++i) {
        const Point b=in[i];
        const double db=coordinate(b)-edge;
        if((da<0 && db>0) || (da>0 && db<0))
            out[count++]=a+(b-a)*(da/(da-db));
        if(lower?db>=0:db<=0)out[count++]=b;
        a=b;da=db;
    }
    return count;
}

template<class Wet,class Paint>
void patch(const Point (&quad)[4],Wet wet,Paint paint) {
    double xmin=quad[0].x,xmax=xmin,ymin=quad[0].y,ymax=ymin;
    for(const auto &p:quad) {
        xmin=(std::min)(xmin,p.x);xmax=(std::max)(xmax,p.x);
        ymin=(std::min)(ymin,p.y);ymax=(std::max)(ymax,p.y);
    }
    for(int x=int(std::floor(xmin));x<int(std::ceil(xmax));++x)
        for(int y=int(std::floor(ymin));y<int(std::ceil(ymax));++y) {
            if(!wet(x,y))continue;
            Point a[9],b[9];
            int n=clipEdge(quad,4,a,0,x,true);
            n=clipEdge(a,n,b,0,x+1,false);
            n=clipEdge(b,n,a,1,y,true);
            n=clipEdge(a,n,b,1,y+1,false);
            for(int i=1;i+1<n;++i)paint(b[0],b[i],b[i+1]);
        }
}

// The glass catches a few soft crests. Each crest has a different spacing
// and duration. A short companion glint separates and returns to its edge
// as the crossing waves move, while the reflected source stays in place.
#define NOVA_RIVER_GLINTS 1
template<class Paint>
void glassGlints(Point center,Point along,Point across,double phase,Paint paint)
{
    constexpr double wake[]={-1.16,-.86,-.59,-.30,-.095,.16,.43,.77,1.11};
    for(int i=0;i<9;++i) {
        const double wave=std::sin(phase*.78+i*1.61);
        const double cross=std::sin(phase*1.24-i*.93);
        const double weight=(1.-std::abs(wake[i])*.63)*(.76+.24*wave);
        const double span=(.19+.28*weight)*(.72+.28*cross);
        const Point row=center+along*(wake[i]+.065*wave)+across*(.22*cross+.07*wave);
        const double thickness=.022+.035*weight;
        auto facet=[&](double start,double end,double step,double shine) {
            const Point left=row+across*(start*span)+along*step;
            const Point right=row+across*(end*span)+along*(step+.025*wave);
            const Point a=along*thickness,b=along*(thickness*(.63+.22*cross));
            Point face[]={left-a,right-b,right+b,left+a};
            paint(face,shine*weight);
        };
        if((i+1)%3 || cross>0.) {
            facet(-1.,.21+.33*wave,0.,.92);
            facet(.44+.22*wave,1.22,.047+.028*cross,.47+.125*cross);
        } else {
            facet(-.92,1.,0.,1.);
        }
    }
}

template<class Strip>
void ring(Point center,double age,double size,Strip strip,double height=8.,double horizontal=10.) {
    if(age<0 || age>=1)return;
    static const Point compass[]={{1,0},{.866,.5},{.5,.866},{0,1},{-.5,.866},{-.866,.5},
        {-1,0},{-.866,-.5},{-.5,-.866},{0,-1},{.5,-.866},{.866,-.5},{1,0}};
    for(int wave=0;wave<2;++wave) {
        const double t=age-wave*.24;
        if(t<0 || (wave && size<.85))continue;
        const double radius=size*(.14+1.52*t),width=(std::min)(radius*.58,crestWidth(height,horizontal,age))*(wave?.68:1.);
        for(int i=0;i<12;++i) {
            if(wave && (i==2 || i==6 || i==10))continue;
            Point quad[]={center+compass[i]*radius,center+compass[i+1]*radius,
                center+compass[i+1]*(radius-width),center+compass[i]*(radius-width)};
            strip(quad,(1.-age)*(wave?.45:1.));
        }
    }
}

} }
