// Patch 766 (the player: "Make it so water streams push you in the direction that it's flowing, with gentle
// streams pushing you gently, but really harsh streams pushing you at a decent pace"): river water carries
// whatever swims or wades in it downstream. WorldUpdate.cpp adds it to a body's step; the test harness
// reads it in "where".
//
// - Only flowing water moves: generated river water (Zone::riverWater) and a cave floor's runs. Lakes,
//   ponds and the sea stay still.
// - The pace comes from how far the surface falls: a level reach drifts at 1 block a second, each block the
//   surface drops within 8 blocks either way adds 0.85, up to 4.5 in a rapid (an untrained swimmer makes
//   3 a second, so a rapid can't be swum straight up; across it to the bank always works). A cave's level
//   run drifts at 1, a spilling one at 2.6.
// - The drift is added to the body's step, past the swim speed's cap and the water's drag, so swimming
//   with the stream is quicker and against it slower. Ankle-deep water carries nothing; the full pull
//   starts at half the body's height. A boat keeps its own river handling (TravelWays); townsfolk, objects
//   and anything climbing are left alone; a body over two blocks wide is pulled less.
// - Downstream is the way the surface falls within 32 blocks (the banks' lie only decides a reach that is
//   level that far, and a pool between two steps flows away from the higher one); a wide pool with no
//   long axis flows the way its surface falls furthest, or away from where it rises most.
// - Beside a bank the drift runs along it, never into it, so a swimmer is not pinned on a jagged edge.
// - The depth is the deepest under the body's middle and corners, so a body standing on a rapid's step
//   over the lower pool is carried over it.
// - The local traveler is carried by its own client; every other creature by the host.
#pragma once
#include "cube/World.h"
#include "cube/Zone.h"
#include "cube/Creature.h"
#include "cube/TownDepths.h"
#include "cube/OpenWaterSurface.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <vector>

namespace cube::stream_push {
constexpr float Level=1.f,PerBlock=.85f,Harsh=4.5f,CaveLevel=1.f,CaveSpill=2.6f;
constexpr int Reach=8,Far=32;

inline bool river(World &w,int x,int y) {
    if(x<0 || y<0)return false;
    const Zone *z=w.zone(x/256,y/256);
    return z && z->riverWater(x,y);
}
// The lowest and highest river surface met walking one way from a column's middle, within Reach blocks
// (the pace) and within Far blocks (which way is down); the walk ends where the river's water does.
struct Run {int low,high,lowFar,highFar;};
inline Run walk(World &w,int sx,int sy,float dx,float dy,int here) {
    Run run{here,here,here,here};
    const float px=float(sx)+.5f,py=float(sy)+.5f;
    int lastX=sx,lastY=sy;
    for(int d=1;d<=Far;++d) {
        const int x=int(std::floor(px+dx*d)),y=int(std::floor(py+dy*d));
        if(x==lastX && y==lastY)continue;
        lastX=x;lastY=y;
        if(!river(w,x,y))break;
        const int top=open_water::surface(w.getField(x,y));
        if(top==open_water::Missing)break;
        run.lowFar=(std::min)(run.lowFar,top);run.highFar=(std::max)(run.highFar,top);
        if(d<=Reach){run.low=(std::min)(run.low,top);run.high=(std::max)(run.high,top);}
    }
    return run;
}
// The water's own velocity at a point, in blocks a second (zero on still water).
inline plasma::Vector<2,float> measure(World &w,const plasma::Vector<3,Fixed> &position) {
    const int x=int(position[0]),y=int(position[1]);
    if(x<0 || y<0)return {0.f,0.f};
    const Zone *zone=w.zone(x/256,y/256);
    if(!zone)return {0.f,0.f};
    const auto axis=w.riverCurrent(position);
    const float length=std::hypot(axis[0],axis[1]);
    float dx=length>=.2f?axis[0]/length:0.f,dy=length>=.2f?axis[1]/length:0.f;
    int tx,ty,floor;
    if(zone->m_cavernLandscape && town_depths::locate(w,position,tx,ty,floor)) {
        if(length<.2f)return {0.f,0.f};
        const auto cell=town_depths::environmentAt(*zone,floor,x,y);
        const float pace=cell.flow>=2?CaveSpill:CaveLevel;
        return {dx*pace,dy*pace};
    }
    if(!zone->riverWater(x,y))return {0.f,0.f};
    const int here=open_water::surface(w.getField(x,y));
    if(here==open_water::Missing)return {0.f,0.f};
    if(length<.2f) {
        // A wide pool gives the banks no long axis: the water goes the way its surface falls furthest.
        // One that falls nowhere runs away from where it rises most (the water comes in there).
        int best=0,rise=0;float rx=0.f,ry=0.f;
        for(int k=0;k<8;++k) {
            const float ax=std::cos(k*.7853982f),ay=std::sin(k*.7853982f);
            const Run run=walk(w,x,y,ax,ay,here);
            if(here-run.lowFar>best){best=here-run.lowFar;dx=ax;dy=ay;}
            if(run.highFar-here>rise){rise=run.highFar-here;rx=-ax;ry=-ay;}
        }
        if(!best){
            if(!rise)return {0.f,0.f};
            dx=rx;dy=ry;
        }
    }
    Run ahead=walk(w,x,y,dx,dy,here),behind=walk(w,x,y,-dx,-dy,here);
    // Downstream is where the surface falls, looked for a good way off; where it falls as far both ways
    // (a pool between two steps), away from where it rises more; the banks' lie only decides a reach that
    // is level that far.
    const int fallAhead=here-ahead.lowFar,fallBehind=here-behind.lowFar;
    if(fallBehind>fallAhead || (fallBehind==fallAhead && ahead.highFar>behind.highFar)) {
        std::swap(ahead,behind);dx=-dx;dy=-dy;
    }
    const int grade=(here-ahead.low)+(behind.high-here);
    // Beside a bank: the share of the drift that runs into the dry side is taken away.
    float bx=0.f,by=0.f;
    for(int b=-2;b<=2;++b)for(int a=-2;a<=2;++a) {
        if((!a && !b) || open_water::surface(w.getField(x+a,y+b))!=open_water::Missing)continue;
        const float d=float(a*a+b*b);
        bx+=float(a)/d;by+=float(b)/d;
    }
    const float bank=std::hypot(bx,by);
    if(bank>.01f) {
        bx/=bank;by/=bank;
        const float into=dx*bx+dy*by;
        if(into>0.f) {
            dx-=into*bx;dy-=into*by;
            const float left=std::hypot(dx,dy);
            if(left<.05f)return {0.f,0.f};
            dx/=left;dy/=left;
        }
    }
    const float pace=(std::min)(Harsh,Level+PerBlock*float(grade));
    return {dx*pace,dy*pace};
}
// One reading per column and height band, kept three seconds (the river is read many times a second by
// every swimmer in it).
inline plasma::Vector<2,float> flowAt(World &w,const plasma::Vector<3,Fixed> &position) {
    struct Kept {const World *world=nullptr;int x=0,y=0,band=0;long long stamp=0;plasma::Vector<2,float> flow{0.f,0.f};};
    thread_local std::vector<Kept> kept(1024);
    const int x=int(position[0]),y=int(position[1]),band=toBlock(position[2])>>4;
    const long long now=std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    const unsigned slot=(unsigned(x)*73856093u^unsigned(y)*19349663u^unsigned(band)*83492791u)&1023u;
    Kept &k=kept[slot];
    if(k.world!=&w || k.x!=x || k.y!=y || k.band!=band || now-k.stamp>3000) {
        k.world=&w;k.x=x;k.y=y;k.band=band;k.stamp=now;
        k.flow=measure(w,position);
    }
    return k.flow;
}
// How deep the water stands over a body's feet, as a share of its height: the deepest of the columns
// under the body's middle and its four corners (a body on a rapid's step stands half over the lower
// pool). A foot resting on a block's top, or a hair into it, stands in the water above it.
inline float wetShare(World &w,const Creature &c) {
    const auto &e=c.m_entityData;
    const float tall=e.appearance.size[2],wide=e.appearance.size[0];
    if(!(tall>0.f))return 0.f;
    const float feet=float(e.position[2])-tall*.5f,half=std::clamp(wide*.5f-.04f,0.f,1.5f);
    const float px=float(e.position[0]),py=float(e.position[1]);
    const int foot=int(std::floor(feet+.3f)),ceiling=foot+int(tall)+2;
    float depth=0.f;
    const float corners[5][2]={{0.f,0.f},{-half,-half},{half,-half},{-half,half},{half,half}};
    for(const auto &corner:corners) {
        const int x=int(std::floor(px+corner[0])),y=int(std::floor(py+corner[1]));
        int z=foot;
        if(w.getBlock(x,y,z,nullptr).blockType()!=BlockWater)continue;
        while(z<ceiling && w.getBlock(x,y,z+1,nullptr).blockType()==BlockWater)++z;
        depth=(std::max)(depth,(float(z+1)-feet)/tall);
    }
    return depth;
}
// What the water adds to a body's step this tick, in blocks a second. Called while the body was in water
// last tick.
inline plasma::Vector<2,float> carry(World &w,Creature &c) {
    const auto &e=c.m_entityData;
    if(!w.m_livingGeography || e.hp<=0.f)return {0.f,0.f};
    if(e.hostilityType==HostilityAttackableObject || e.hostilityType==HostilityFriendlyNpc)return {0.f,0.f};
    if(e.currentAbility==AbilitySailBoat || e.binaryToggles.climbing)return {0.f,0.f};
    if(e.hostilityType==HostilityPlayer?&c!=w.m_localPlayer:w.m_client)return {0.f,0.f};
    const float wide=e.appearance.size[0];
    float pull=std::clamp((wetShare(w,c)-.15f)/.35f,0.f,1.f);
    if(!(pull>0.f))return {0.f,0.f};
    if(wide>2.f)pull*=2.f/wide;
    const auto flow=flowAt(w,e.position);
    return {flow[0]*pull,flow[1]*pull};
}
}
