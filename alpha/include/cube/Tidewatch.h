#pragma once
#include "cube/World.h"
#include <algorithm>
#include <cstdlib>

namespace cube::tidewatch {
enum Fabric { Outside, Foundation, Deck, Rib, Copper, Pane, Lantern, Dry, Water, Chart, Pin };
inline bool footprint(int x,int y) {
    return std::abs(x)<=8 && std::abs(y)<=7 && std::abs(x)+std::abs(y)<=12;
}
inline bool footing(int x,int y) {
    return (std::abs(x)==6 && std::abs(y)==4) || (std::abs(x)==3 && std::abs(y)==6);
}
inline int ceiling(int x,int y) {
    return 7+(std::abs(x)<=5 && std::abs(y)<=4)+(std::abs(x)<=2 && std::abs(y)<=2);
}
inline Fabric material(int x,int y,int h) {
    if(!footprint(x,y)) return Outside;
    if(h<0) return footing(x,y)?Foundation:Outside;
    // A four-by-four moon pool opens through the deck. The surface in the
    // opening is level with the landing, so even the shortest race can step out.
    const bool well=x>=-5 && x<=-2 && y>=-1 && y<=2;
    if(h==0) return well?Water:Deck;
    const int roof=ceiling(x,y);
    if(h>roof) {
        if(std::abs(x)==6 && y==0 && h<=roof+2) return h==roof+2?Lantern:Rib;
        return Outside;
    }
    if(h==roof) return x==0 || y==0 || footing(x,y)?Rib:Copper;
    // The vertical faces of each raised tier are part of the pressure shell.
    if(h>=7) return ceiling(x-1,y)<h || ceiling(x+1,y)<h || ceiling(x,y-1)<h || ceiling(x,y+1)<h ? Copper : Dry;
    const bool edge=!footprint(x-1,y)||!footprint(x+1,y)||!footprint(x,y-1)||!footprint(x,y+1);
    if(edge) {
        if(h>=3 && h<=4 && ((std::abs(x)==8 && std::abs(y)<=2)||(std::abs(y)==7 && std::abs(x)<=2))) return Pane;
        return h==1 || h==6 || x%3==0 || y%3==0 ? Rib : Copper;
    }
    if(y==1 && x>=2 && x<=5 && h==2) return x==4?Pin:Chart;
    if(y==1 && (x==2||x==5) && h==1) return Rib;
    if(std::abs(x)==5 && y==-4 && h<=3) return h==3?Lantern:Rib;
    if(x>=1 && x<=5 && y==-4 && h==1) return Deck;
    return Dry;
}
using Color=plasma::Vector<3,unsigned char>;
inline Block voxel(Fabric fabric) {
    constexpr int interior=1<<BlockFlagInterior;
    switch(fabric) {
    case Dry:return Block({64,77,72},BlockAir|interior);
    case Water:return Block({24,77,91},BlockWater|(1<<BlockFlagUnderwater));
    case Chart:return Block({151,161,127},BlockBuilding|interior);
    case Pin:return Block({183,117,64},BlockBuilding|interior);
    case Pane:return Block({61,127,129},BlockBuilding|interior);
    case Lantern:return Block({231,177,81},BlockRock|interior);
    case Copper:return Block({68,117,106},BlockBuilding|interior);
    case Rib:return Block({131,86,55},BlockBuilding|interior);
    case Deck:return Block({105,101,78},BlockBuilding|interior);
    default:return Block({68,79,75},BlockRock|interior);
    }
}
inline bool marked(const Block &b,Fabric fabric) {
    const auto expected=voxel(fabric);
    return b.isInterior() && b.blockType()==expected.blockType() && b.color==expected.color;
}
// The drawing belongs to the desk. Surface coordinates or a distant look through
// the roof never count. A second inkstone distinguishes it from ordinary copper.
inline int deskDepth(World &world,Zone &zone,int x,int y,int z) {
    if(z>=-3 || z< -400) return 0;
    const auto &here=world.getBlock(x,y,z,&zone);
    if(!here.isInterior() || here.blockType()!=BlockAir) return 0;
    for(int dx=-3;dx<=3;++dx) for(int dy=-3;dy<=3;++dy) {
        if(dx*dx+dy*dy>10 || !world.getField(x+dx,y+dy,&zone)) continue;
        for(int dz=-2;dz<=2;++dz) {
            if(marked(world.getBlock(x+dx,y+dy,z+dz,&zone),Pin) &&
               marked(world.getBlock(x+dx-1,y+dy,z+dz,&zone),Chart)) return -(z+dz);
        }
    }
    return 0;
}
template<class Depth> inline bool build(World &world,Zone &zone,int x,int y,Depth read) {
    int shallow=400,deep=0;
    int beds[17][15]{};
    for(int u=-8;u<=8;++u) for(int v=-7;v<=7;++v) if(footprint(u,v)) {
        int d=read(x+u,y+v);
        if(d<20) return false;
        shallow=(std::min)(shallow,d);deep=(std::max)(deep,d);
        if(deep-shallow>12) return false;
        beds[u+8][v+7]=d;
    }
    const int floor=5-shallow;
    for(int u=-8;u<=8;++u) for(int v=-7;v<=7;++v) if(footprint(u,v)) {
        const int bottom=footing(u,v)?1-beds[u+8][v+7]-floor:0;
        for(int h=bottom;h<=10;++h) {
            const auto type=material(u,v,h);
            if(type!=Outside) world.setBlock(x+u,y+v,floor+h,voxel(type),&zone);
        }
    }
    return true;
}
}
