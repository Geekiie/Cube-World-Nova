#pragma once
#include "cube/WollayCrown.h"
#include <algorithm>
#include <cmath>

#define NOVA_CONTINUOUS_GORGE_ARCH 1

namespace cube::wollay::gorge {
struct Shape {
    int cx=0,cy=0,reach=0,width=0,deep=0,rib=0;
    bool turns=false,reverse=false;
    unsigned salt=0;
    explicit operator bool() const {return reach>0;}
};
inline bool foldedCountry(int seed,int rx,int ry) {
    // Long discontinuous upland belts, shared across scenery cells and independent of their individual land roll.
    const int course=(ry/5)*5;
    const unsigned band=landHash(seed^0x52734350u,rx/8,ry/5);
    const int trace=course+1+int((band>>9)%3)+(rx%8-3)/4;
    return (band&3)!=0 && std::abs(ry-trace)<=1;
}
inline Shape plan(int seed,int x,int y) {
    const unsigned s=landHash(seed^0x52696674u,x/2048,y/2048);
    const unsigned belt=landHash(seed^0x52734350u,(x/2048)/8,(y/2048)/5);
    return {x,y,158+int((s>>1)%85),18+int((s>>11)%13),38+int((s>>17)%20),
            int((s>>22)%71)-35,(belt&4)!=0,(belt&8)!=0,s};
}
inline float smooth(float value) {
    float t=std::clamp(value,0.f,1.f);return t*t*(3.f-2.f*t);
}
inline bool builtRoad(RoadSurface ground) {
    // The long shoulder blends terrain elevation. It carries no masonry.
    return ground!=RoadSurface::Wild && ground!=RoadSurface::Shoulder;
}
struct Column {int drop=0,arch=0,lip=0;bool deck=false;};
inline Column section(const Shape &p,int x,int y,float surface,float road,float creek,bool cart=false) {
    if(!p || surface<=12.f)return {};
    const int dx=x-p.cx,dy=y-p.cy;
    int u=p.turns?dy:dx;const int v=p.turns?dx:dy;
    if(p.reverse)u=-u;
    if(std::abs(u)>p.reach || std::abs(v)>p.width+45)return {};
    const float phase=float((p.salt>>24)&63)*.15f;
    const float mid=.075f*u+7.f*std::sin(u*.043f+phase)+11.f*std::sin(u*.014f-phase);
    const float a=std::abs(v-mid);
    const float mouth=p.width+3.f*std::sin(u*.062f+phase);
    const float end=smooth((p.reach-std::abs(u))/46.f);
    if(a>mouth+5.f || end<=0.f)return {};
    // The brook and its banks retain a supported, continuous bed through the province.
    const float stream=smooth((creek-.07f)/.49f);
    const float side=smooth((mouth+4.f-a)/(mouth*.64f));
    const float depth=(std::min)(float(p.deep),surface-5.f)*end*side*stream;
    int cut=int(std::floor(depth));
    if(cut<2)return {};
    // Stepped bedding follows the fault rather than a coordinate grid. Talus gathers in the trough.
    if(a>mouth*.42f && cut>9)cut=(cut/3)*3;
    // Keep the deck in one band of rock. Lowering thin neighboring strips
    // independently left open sky between them when viewed from the gorge.
    const float bank=std::clamp(a/(mouth+2.f),0.f,1.f);
    const float ribWidth=6.f+4.f*bank*bank+1.3f*std::sin(v*.12f+phase);
    const float ribEdge=std::abs(float(u-p.rib))-ribWidth;
    const bool path=cart || road<=.105f;
    if(ribEdge<=0.f || path) {
        const int lip=path || std::abs(u-p.rib)<=4 || ribEdge<=-1.75f ? 0 : 1;
        // The soffit meets both banks lower than the crown. At shallow
        // footing the arch has a solid springing rather than a tiny air slit.
        const int bed=5+int((p.deep*.56f)*bank*bank)+int(3.f*(1.f-end));
        if(cut-lip<=bed+1)return {};
        return {cut,bed,lip,true};
    }
    return {cut,0,0,false};
}
inline int exposedCourse(int x,int y,int z,unsigned seed) {
    return (z+(x/9+y/13+int(seed&7))%3+2400)%13;
}
}
