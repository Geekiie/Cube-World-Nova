#pragma once
#include "cube/WollayLands.h"
#include "plasma/Vector.h"
#include <algorithm>

namespace cube::wollay {
using AshColor=plasma::Vector<3,unsigned char>;

// Folded bands follow the escarpment across zone seams. The pale ash and wine
// shale interrupt each other in long beds, with small patches of exposed rock.
inline AshColor ashStratum(unsigned seed,int x,int y,int z)
{
    const int fold=wave(unsigned(x*3+y)+seed)/7+wave(unsigned(y*8-x*2)+seed/3)/14;
    const int band=(x+2*y+fold+int(seed&255))&127;
    const int dust=wave(unsigned(x*11+y*8)+seed)/52;
    const int grit=int(landHash(seed,x/3,y/3)%9)-4;
    const int cut=(z+int(seed%11))%11;
    AshColor color=band<14 ? AshColor(147,132,132) : band<35 ? AshColor(104,79,96) :
        band>109 ? AshColor(79,81,96) : AshColor(113,105,120);
    int shade=dust+grit+(band<35 && cut<2 ? -8 : 0);
    for(int i=0;i<3;++i)color[i]=static_cast<unsigned char>(int(color[i])+shade);
    return color;
}

// Blend the climate sky continuously through the same warped border as the
// terrain generator, including corners shared by four different countries.
// The air changes over 384 blocks on each side, so the grey light gathers
// before the first shale and lingers a little after leaving it.
inline float ashHorizon(int seed,int x,int y,bool compact,bool living)
{
    const auto here=landAt(seed,x,y,compact,living);
    float local=here.biome==DeadLands ? 1.f : 0.f;
    // Revision 7: the dead country's own irregular border, the same 384-block shoulder.
    if(here.organic)return biomeShare(here,DeadLands,384.f);
    if(!living || here.boundary>=384)return local;
    constexpr int width=BlocksPerSceneryRecord;
    const int u=x+wave(unsigned(y/4)+unsigned(seed))/2-here.x*width;
    const int v=y+wave(unsigned(x/4)+unsigned(seed)*11u)/2-here.y*width;
    const int ew=u<width/2?-1:1,ns=v<width/2?-1:1;
    auto shoulder=[](int d) {
        float a=(std::min)(1.f,d/384.f);
        return .5f*(1.f-a*a*(3.f-2.f*a));
    };
    float a=shoulder(ew<0?u:width-u),b=shoulder(ns<0?v:width-v);
    auto cell=[&](int dx,int dy) {
        return landAt(seed,(here.x+dx)*width+width/2,(here.y+dy)*width+width/2,compact,living).biome==DeadLands?1.f:0.f;
    };
    float side=a==0.f?local:local+(cell(ew,0)-local)*a;
    if(b==0.f)return side;
    float other=cell(0,ns);
    if(a)other+=(cell(ew,ns)-other)*a;
    return side+(other-side)*b;
}
}
