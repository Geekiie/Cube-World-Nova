#pragma once
#include "cube/World.h"
#include "cube/WorldDimensions.h"
#include "cube/WollaySky.h"
#include <algorithm>
#include <cmath>

namespace cube::shore_banks {
inline bool bankPlant(int type) { return type>=PlantMarshRush && type<=PlantTideWrack; }
inline bool soil(int type) {
    return type==BlockGrass || type==BlockWet || type==BlockGround || type==BlockSand || type==BlockSnow;
}
inline int appearance(int original,sky::Season season) {
    if(original==PlantTideWrack || !bankPlant(original))return original;
    if(season==sky::Season::Winter || season==sky::Season::Autumn)return PlantFrostedSeedheads;
    return original;
}

inline constexpr int edge[][2]={{1,0},{0,1},{-1,0},{0,-1}};
struct Bank { int floor,waterTop,dx,dy,soil; };
struct Surface {
    int top=-1,bed=-1,material=BlockAir;
    bool water=false;
    int depth() const {return top-bed;}
};

// Generation uses only owned columns. The chunk mesher and the live fish
// school can also inspect the actual neighboring zones under their read lock.
inline Zone *owner(World &w,Zone &z,int x,int y,bool across) {
    if(w.getField(x,y,&z))return &z;
    if(!across || x<0 || y<0 || x>=BlocksPerWorld || y>=BlocksPerWorld)return nullptr;
    return w.zone(x/BlocksPerZone,y/BlocksPerZone);
}
inline bool surface(World &w,Zone &z,int x,int y,Surface &out,bool across=false) {
    Zone *zone=owner(w,z,x,y,across);
    const Field *f=zone?w.getField(x,y,zone):nullptr;
    if(!f || !f->m_size || f->firelands>.75f)return false;
    int top=f->m_baseZ+f->m_size-1;
    while(top>=f->m_baseZ && f->m_blocks[top-f->m_baseZ].blockType()==BlockAir) --top;
    top=(std::max)(0,top);
    if(top<f->m_baseZ)return false;
    const Block cap=w.getBlock(x,y,top,zone);
    if(cap.isInterior())return false;
    int bed=top;
    if(cap.blockType()==BlockWater) {
        do { --bed; } while(top-bed<=5 && bed>=f->m_baseZ &&
                            w.getBlock(x,y,bed,zone).blockType()==BlockWater);
    }
    const Block bottom=w.getBlock(x,y,bed,zone);
    out={top,bed,bottom.isInterior()?int(BlockBuilding):bottom.blockType(),cap.blockType()==BlockWater};
    return true;
}
inline bool openWater(World &w,Zone &z,int x,int y,int h,bool across=false) {
    Zone *zone=owner(w,z,x,y,across);
    if(!zone)return false;
    const Block water=w.getBlock(x,y,h,zone),air=w.getBlock(x,y,h+1,zone);
    return water.blockType()==BlockWater && !water.isInterior() &&
           air.blockType()==BlockAir && !air.isInterior();
}
// Count only same-level cells reached by a face through water. A nearly
// flush two-by-two inlet works at a zone edge as well as in its interior.
inline int spread(World &w,Zone &z,int x,int y,int h,bool across=false) {
    bool adjacent[4]={};
    int count=1;
    for(int k=0;k<4;++k) {
        const auto &d=edge[k];
        adjacent[k]=openWater(w,z,x+d[0],y+d[1],h,across);
        if(adjacent[k]) {
            ++count;
            if(openWater(w,z,x+2*d[0],y+2*d[1],h,across))++count;
        }
    }
    for(int k=0;k<4;++k) {
        const int n=(k+1)%4;
        if((adjacent[k] || adjacent[n]) &&
           openWater(w,z,x+edge[k][0]+edge[n][0],y+edge[k][1]+edge[n][1],h,across))++count;
    }
    return count;
}
inline bool sample(World &w,Zone &z,int x,int y,Bank &bank,bool across=false) {
    Surface root;
    if(!surface(w,z,x,y,root,across) || root.water || !soil(root.material))return false;
    for(int distance:{1,2,3})for(const auto &d:edge) {
        const int wx=x+d[0]*distance,wy=y+d[1]*distance;
        Surface water;
        if(!surface(w,z,wx,wy,water,across) || !water.water ||
           water.top>root.top || root.top-water.top>1 || water.depth()>5)continue;
        bool joined=true;
        for(int step=1;step<distance;++step) {
            Surface path;
            if(!surface(w,z,x+d[0]*step,y+d[1]*step,path,across) ||
               std::abs(path.top-water.top)>1 || (!path.water && !soil(path.material)))joined=false;
        }
        if(joined && spread(w,z,wx,wy,water.top,across)>=4) {
            bank={root.top,water.top,d[0],d[1],root.material};return true;
        }
    }
    return false;
}
struct Habitat { int root=0,water=0,depth=0; bool floating=false; };
// Submerged reeds root in sediment. Pads can reach over a slightly deeper
// shelf, but need open sky, a quiet surface, and shallows within a short wade.
inline bool habitat(World &w,Zone &z,int x,int y,bool pad,Habitat &at,bool across=false) {
    Surface here;
    if(!surface(w,z,x,y,here,across) || here.top<=0 || !soil(here.material) ||
       here.material==BlockSnow || w.getField(x,y,&z)->temperature<=.2f)return false;
    if(!here.water) {
        if(pad)return false;
        bool waterAtEdge=false,footing=false;
        for(const auto &d:edge) {
            const int nx=x+d[0],ny=y+d[1];
            if(openWater(w,z,nx,ny,here.top,across) || openWater(w,z,nx,ny,here.top-1,across))waterAtEdge=true;
            Surface next;
            if(surface(w,z,nx,ny,next,across) && !next.water && soil(next.material) &&
               std::abs(next.top-here.top)<=1)footing=true;
        }
        Bank bank{};
        if(!waterAtEdge || !footing || !sample(w,z,x,y,bank,across))return false;
        at={here.bed,bank.waterTop,0,false};return true;
    }
    const int depth=here.depth();
    if(depth<1 || depth>(pad?4:2) || spread(w,z,x,y,here.top,across)<(pad?7:4))return false;
    bool margin=false;
    int lit=0;
    for(const auto &d:edge) {
        int lastBed=here.bed;
        for(int step=1;step<=6;++step) {
            Surface next;
            if(!surface(w,z,x+d[0]*step,y+d[1]*step,next,across))break;
            if(step==1 && next.top<=here.top+1)++lit;
            if(next.water && next.top!=here.top) {
                if(pad && step<=2)return false;
                break;
            }
            if(next.top>here.top+1 || (!next.water && next.top<here.top-1))break;
            if(std::abs(next.bed-lastBed)>1)break;
            lastBed=next.bed;
            if(!next.water && soil(next.material))margin=true;
            if(!next.water)break;
        }
    }
    if(!margin || (pad && lit<2))return false;
    at={here.bed,here.top,depth,pad};return true;
}
inline bool rooted(World &w,Zone &z,const Zone::Plant &plant) {
    const int x=int(plant.position[0]),y=int(plant.position[1]);
    if(plant.flags&(1<<PlantFlagRiverRoot)) {
        Habitat at;
        const bool pad=plant.type==PlantWaterLily01 || plant.type==PlantWaterLily02;
        return habitat(w,z,x,y,pad,at,true) && (pad?at.water:at.root+1)==int(plant.position[2]);
    }
    if(!bankPlant(plant.type))return true;
    Bank at{};
    return sample(w,z,x,y,at,true) && int(plant.position[2])==at.floor+1;
}
inline int kind(const Bank &bank,unsigned key) {
    if(bank.soil==BlockSand && bank.waterTop==0)return PlantTideWrack;
    if(bank.soil==BlockSnow)return PlantFrostedSeedheads;
    return key%5u<2?PlantFloweringSedge:PlantMarshRush;
}
void grow(World &w,Zone &z);
}
