#pragma once
#include <algorithm>
#include <cstdlib>
namespace cube { namespace sky { namespace stars {
constexpr int Chime=0x4e74;
enum Stone { Air, Foundation, Shale, Dressed, Slate, Bronze, Moss, Turf, Door, Bezel, Lamp, Frost };
inline Stone course(int x,int y,int z) {
    int a=std::abs(x);
    if(a>4 || y< -4 || y>3 || z<0 || z>6)return Air;
    if(z==0)return Foundation;
    if(y==-4) {
        if(a==3 && z<=4)return z==1 || z==4?Dressed:Shale;
        if(a<=2 && z==4)return Bronze;
        if(a==2 && z==5)return Bezel;
        if(a<=1 && z==5)return a==0?Dressed:Frost;
        return Air;
    }
    if(y==-3 && a<=1 && z<=3)return Door;
    if(z==6) {
        if(a<=1 && y>=-1 && y<=1)return Turf;
        if(a==2 && y==1)return Moss;
        return Air;
    }
    if(z==5) {
        if(a>=4 || (a>=2 && (y==-3 || y==3)))return Air;
        if(y==-3)return a==0?Bronze:Dressed;
        return (x+2*y+9)%5==0?Moss:Turf;
    }
    if(z==4 && (a>=2 || y<=-2 || y>=2)) {
        if(y==-3 && a<3)return Bronze;
        return (a+y+4)%3==0?Moss:Dressed;
    }
    if(a==4) {
        if(z==3 && (y==-1 || y==1))return Bezel;
        return (y==2 || y==-2)?Dressed:((y+z+5)%3==0?Slate:Shale);
    }
    if(y==-3) {
        if(a==2 && z==3)return Bezel;
        return z==1 || a==3?Dressed:Shale;
    }
    if(y==3) {
        if(a==3 && z==2)return Lamp;
        return ((x+z+6)%3==0)?Slate:Shale;
    }
    if(a==3 && y==1 && z==1)return Dressed;
    if(a==3 && y==1 && z==2)return Lamp;
    if(a==3 && y==-2 && z==1)return Foundation;
    if(z==4 && a<=1)return Slate;
    return Air;
}
#define NOVA_BARROW_SNOW 1
inline int winterCap(int x,int y,int z,unsigned wind)
{
    const Stone stone=course(x,y,z);
    if(z<4 || course(x,y,z+1)!=Air || (stone!=Turf && stone!=Moss && stone!=Dressed && stone!=Slate))return -1;
    const int lee=(wind&1u)?x:-x;
    const int fleck=(x+7)*13+(y+7)*17+z*5+int((wind>>4)&7u);
    if(lee>=2 && fleck%3!=0)return -1;
    if(z==4 && (lee>0 || fleck%5==0))return -1;
    if(z==5 && lee==1 && (y+9)%3==0)return -1;
    return z==6 && (lee<1 || fleck%3==0)?0:lee>=2?3:1+fleck%3;
}
inline bool chamber(int x,int y,int z) {return std::abs(x)<=3 && y>=-2 && y<=2 && z>=1 && z<=5;}
} } }
