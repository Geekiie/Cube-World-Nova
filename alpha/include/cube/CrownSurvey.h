#pragma once
// Terrain-following Crown roads (territory revision 7, living worlds only).
//
// Older worlds graded every Crown road on a hashed 256-block lattice (22..76 high)
// and blended the land to it over a fixed 160-block shoulder, which cut deep
// trenches and raised long dykes through ordinary country. Here each road element
// (the radials, the three ring roads and the starter feeder) is surveyed every 32
// blocks along its centre line, smoothed along the road and pinned at every stop,
// corner and junction to one shared yard height.
//
// The survey ground is a pure function of the world's generation inputs (seed,
// its noise offsets and its spawn column): Alpha's region heights (replayed from
// generateRegionRecord's own seeded draws), hills, detail bumps, rivers, the relief
// landforms and the woodland hummocks of the wild surface. It never reads loaded
// regions, records or zones, so every zone on every peer gets the same height in
// any load order. Scenery records (lakes, peaks, towns) are left out on purpose;
// the terrain blend widens its verge where the real ground differs.
#include "cube/Noise.h"
#include "cube/WollayLands.h"
#include "cube/LandRelief.h"
#include "cube/SeaCountry.h"
#include "cube/CourtRiverBend.h"
#include "cube/WorldDimensions.h"
#include <atomic>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <algorithm>
#include <cmath>

namespace cube { namespace wollay { namespace crownsurvey {

// The generation inputs of one world (World::publishCrownGround copies them).
struct SeedGround {
    int seed=0, spawnX=0, spawnY=0;
    int river[4]{}, height[20]{}, vegetation[2]{}, cliff[4]{};
    bool compact=false;
};

// Alpha's region record height and landscape column, replayed from the seeded MSVC
// rand() sequence of World::generateRegionRecord without touching any shared state.
struct RegionPoint { float x,y; int height; };
inline RegionPoint regionPoint(const SeedGround &g,int x,int y)
{
    unsigned state=unsigned(y*1024+g.seed*3+x+4234);
    auto draw=[&state]() { state=state*214013u+2531011u; return int((state>>16)&0x7fffu); };
    const bool atSpawn=x==g.spawnX/BlocksPerRegion && y==g.spawnY/BlocksPerRegion;
    if(draw()%2 && !atSpawn) { draw(); draw(); draw(); draw(); }
    else { draw(); draw(); if(!atSpawn && draw()%10==0) { draw(); draw(); } }
    int cx,cy;
    if(atSpawn) { cx=g.spawnX; cy=g.spawnY; }
    else {
        cy=y*BlocksPerRegion+draw()%15360+512;
        cx=x*BlocksPerRegion+512+draw()%15360;
    }
    cx=cx/2048*2048+1024; cy=cy/2048*2048+1024;
    float base=(noise(x*1.4+g.seed,y*1.4+g.seed+843.0)+1.0f)*100.0f-70.0f;
    base+=noise(x*4.0+g.seed,y*4.0+g.seed+843.0)*30.0f;
    int h=int(base);
    if(h<=0) {
        if(atSpawn) h=draw()%50+20;
        else { h-=100; if(h<-100) h=-100; }
    }
    return {float(cx),float(cy),h};
}
inline float ease(float t) { t=std::clamp(t,0.f,1.f); return t*t*(3.f-2.f*t); }
// Alpha's river field without its record terms, plus revision 7 brooks.
inline float riverField(const SeedGround &g,int x,int y)
{
    // Patch 746: a river goes round a pilgrim court (CourtRiverBend.h), here as in World::riverDistance.
    float river=0.f,courtLift=0.f;
    if(!courtbend::bent(g.river,x,y,river,courtLift)) {
        river=float(std::fabs(noise(g.river[2]+x*0.01,g.river[3]+y*0.01)*0.1f+noise(g.river[0]+x*0.001,g.river[1]+y*0.001)));
        river*=(noise(x*0.001,y*0.001)+1.0f)*0.1f+0.8f;
    }
    river=(std::min)(river,relief::brook(g.seed,x,y))+courtLift;
    return river*marshDrainage(g.seed,x,y,g.compact,true);
}
// The wild surface (terrainProfile plus the column relief) from generation inputs only.
inline float wild(const SeedGround &g,int x,int y)
{
    auto sq=[](float v){ return v*v; };
    const float hills1=sq((noise(g.height[0]+x*0.0001,g.height[1]+y*0.0001)+1.f)*.5f);
    const float hills2=sq((noise(g.height[2]+x*0.0001,g.height[3]+y*0.0001)+1.f)*.5f);
    float detail1=sq((noise(g.height[4]+x*0.001,g.height[5]+y*0.001)+1.f)*.5f);
    float detail2=sq((noise(g.height[6]+x*0.001,g.height[7]+y*0.001)+1.f)*.5f);
    float detail3=sq((noise(g.height[8]+x*0.002,g.height[9]+y*0.002)+1.f)*.5f);
    const float riverAt=riverField(g,x,y);
    const float r=(std::min)(1.f,riverAt*4.f);
    float bank=r*3.f*r-r*2.f*r*r; bank*=bank;
    detail1*=bank; detail2*=bank; detail3*=bank;
    // Region heights weighted around a jittered point, as terrainProfile does.
    const float px=float(x)+float(noise(y*0.0005,3423.0))*768.f, py=float(y)+float(noise(x*0.0005,23421.0))*768.f;
    const int minX=(x-BlocksPerRegion)/BlocksPerRegion, maxX=(x+BlocksPerRegion)/BlocksPerRegion;
    const int minY=(y-BlocksPerRegion)/BlocksPerRegion, maxY=(y+BlocksPerRegion)/BlocksPerRegion;
    RegionPoint pts[9]; float dist[9]; int n=0; float nearest=0.f;
    for(int i=minX;i<=maxX;++i) for(int j=minY;j<=maxY;++j) {
        if(i<0 || j<0 || i>=1024 || j>=1024 || n>=9) continue;
        pts[n]=regionPoint(g,i,j);
        const float dx=pts[n].x-px, dy=pts[n].y-py;
        dist[n]=dx*dx+dy*dy;
        if(!n || dist[n]<nearest) nearest=dist[n];
        ++n;
    }
    float baseHeight=0.f, landShare=1.f;
    if(n) {
        float weights=0.f, heights=0.f, land=0.f;
        for(int k=0;k<n;++k) {
            float w=1.f-(std::min)(1.f,(dist[k]-nearest)*5e-8f); w*=w;
            weights+=w; heights+=float(pts[k].height)*w; if(pts[k].height>0) land+=w;
        }
        baseHeight=heights/weights; landShare=land/weights;
    }
    // 2.2.12 seas and coasts (SeaCountry.h), exactly as terrainProfile lays them.
    auto seaColumn=sea::column(g.seed,x,y);
    sea::home(seaColumn,baseHeight,landShare);
    float hills=(noise(g.height[12]+x*0.0002,g.height[13]+y*0.0002)+1.f)*100.f*hills2;
    hills+=(noise(g.height[10]+x*0.0002,g.height[11]+y*0.0002)+1.f)*100.f*hills1;
    float height=hills*landShare+baseHeight;
    // Alpha's road network is gone in relief worlds, so its detail flattening is too.
    float bumps=(noise(g.height[16]+x*0.002,g.height[17]+y*0.002)+1.f)*50.f*detail2;
    bumps+=(noise(g.height[14]+x*0.002,g.height[15]+y*0.002)+1.f)*50.f*detail1;
    height+=bumps+(noise(g.height[18]+x*0.01,g.height[19]+y*0.01)+1.f)*20.f*detail3;
    height=sea::coast(seaColumn,height);
    if(height>0.f) {
        const auto country=landAt(g.seed,x,y,g.compact,true);
        const float calm=bank*landShare*relief::smooth((height-2.f)/22.f);
        if(calm>0.f) height+=calm*relief::lift(g.seed,x,y,height,country.biome,country.edge);
    }
    if(height<=1.f) return height;
    // The woodland hummocks of the column relief, with the plant density's own noise.
    const float ridge=noise(x*0.01,y*0.01), edge=1.f-ridge*ridge;
    const float patches=float(std::fabs(noise(g.vegetation[0]+x*0.01+843.0,g.vegetation[1]+y*0.01+984.0)*0.1f+
        noise(x*0.0025+g.vegetation[0],y*0.0025+g.vegetation[1])));
    float wet=(1.f-patches*((1.f-edge*edge)*1.3f+2.f))*(noise(x*0.005+94.0,y*0.005+874.0)*0.4f+0.6f);
    wet=relief::grove(g.seed,x,y,wet);
    wet=wet<0.f?0.f:wet*ease((std::min)(1.f,riverAt*2.f));
    const float r1=float(1.0-std::fabs(noise(x*0.04+432.0,y*0.04+432.0)+noise(x*0.08+432.0,y*0.08+432.0)*0.05));
    const float r2=float(1.0-std::fabs(noise(x*0.08+4234.0,y*0.08+234.0)*0.05+noise(x*0.05+423432.0,y*0.05+54352.0)));
    const float rough=(1.f-r2*r2*r2)*(1.f-r2*r2*r2)+(1.f-r1*r1*r1)*(1.f-r1*r1*r1);
    const float raw=float((noise(x*0.01+34432.0,y*0.01+8992.0)+1.5)*60.0)*wet+wet*rough*8.f+height;
    const int zx=x/256*256, zy=y/256*256;
    const float fx=float(x-zx)/256, fy=float(y-zy)/256;
    auto belt=[&](int i,int j){ return noise(g.cliff[0]+(zx+256*i)*.00024,g.cliff[1]+(zy+256*j)*.00024); };
    const float b=(belt(0,0)*(1-fx)+belt(1,0)*fx)*(1-fy)+(belt(0,1)*(1-fx)+belt(1,1)*fx)*fy;
    const float hard=(std::min)(1.f,(std::max)(0.f,(std::abs(b)-.37f)*5.f));
    const float route=ease((riverAt-.08f)*1.8f);
    return height+(raw-height)*relief::share(g.seed,x,y,hard)*route;
}

constexpr int Node=32, Window=6;
constexpr int StopReach=60;          // a ring-3 stop's far houses end ~53 blocks past it
constexpr int FeederLength=1016;     // the starter lane: v 0..1152-136
constexpr float WaterFloor=10.f;     // causeways stay above wet ground

struct Book {
    std::mutex lock;
    std::unordered_map<unsigned,SeedGround> ground;   // by Crown plan key
    std::unordered_map<std::uint64_t,float> raw, node;
};
inline Book &book() { static Book b; return b; }
inline std::atomic<unsigned> &epoch() { static std::atomic<unsigned> e{1}; return e; }
inline bool same(const SeedGround &a,const SeedGround &b)
{
    if(a.seed!=b.seed || a.spawnX!=b.spawnX || a.spawnY!=b.spawnY || a.compact!=b.compact) return false;
    for(int i=0;i<4;++i) if(a.river[i]!=b.river[i] || a.cliff[i]!=b.cliff[i]) return false;
    for(int i=0;i<20;++i) if(a.height[i]!=b.height[i]) return false;
    return a.vegetation[0]==b.vegetation[0] && a.vegetation[1]==b.vegetation[1];
}
// A changed input set (another world on the same seed) drops every cached height.
inline void publish(unsigned plan,const SeedGround &g)
{
    auto &b=book();
    std::lock_guard<std::mutex> hold(b.lock);
    auto it=b.ground.find(plan);
    if(it!=b.ground.end() && same(it->second,g)) return;
    if(it!=b.ground.end()) { b.raw.clear(); b.node.clear(); ++epoch(); }
    b.ground[plan]=g;
}
inline bool published(unsigned plan)
{
    auto &b=book();
    std::lock_guard<std::mutex> hold(b.lock);
    return b.ground.count(plan)!=0;
}
inline std::uint64_t pointKey(unsigned plan,int u,int v)
{
    return (std::uint64_t(plan)<<32) | (std::uint64_t(unsigned(u/16+8192)&0xffffu)<<16) | std::uint64_t(unsigned(v/16+8192)&0xffffu);
}
inline std::uint64_t nodeKey(unsigned plan,int element,int n)
{
    return (std::uint64_t(plan)<<32) | (std::uint64_t(unsigned(element)&63u)<<24) | std::uint64_t(unsigned(n+0x800000)&0xffffffu);
}

// Survey ground at a local Crown point (u,v multiples of 16). False only before a
// World of this seed has published its generation inputs (World::setup does).
template<class Plan,class World2> bool raw(const Plan &p,int u,int v,float &out,World2 toWorld)
{
    const auto key=pointKey(p.key,u,v);
    auto &b=book();
    SeedGround g;
    {
        std::lock_guard<std::mutex> hold(b.lock);
        auto it=b.raw.find(key);
        if(it!=b.raw.end()) { out=it->second; return true; }
        auto known=b.ground.find(p.key);
        if(known==b.ground.end()) return false;
        g=known->second;
    }
    const auto at=toWorld(u,v);
    out=(std::max)(WaterFloor,wild(g,at.u,at.v));
    std::lock_guard<std::mutex> hold(b.lock);
    if(b.raw.size()>=200000) b.raw.clear();
    b.raw.emplace(key,out);
    return true;
}

inline float smoothstep(float t) { t=std::clamp(t,0.f,1.f); return t*t*(3.f-2.f*t); }

// Elements: 0 radial along u (v=0), 1 radial along v (u=0), 2..13 ring sides
// (ring i=1..3, side 0 u=+iR, 1 u=-iR, 2 v=+iR, 3 v=-iR), 14 starter feeder.
struct Element { int id; int fixed; bool alongV; };
inline Element element(int id,int ring,int feederU)
{
    if(id==0) return {0,0,false};
    if(id==1) return {1,0,true};
    if(id==14) return {14,feederU,true};
    const int i=(id-2)/4+1, side=(id-2)%4;
    const int r=i*ring;
    return {id,(side==0||side==2)?r:-r,side<2};
}
// The local point at along-coordinate s of an element.
struct Local { int u,v; };
inline Local pointOn(const Element &e,int s) { return e.alongV ? Local{e.fixed,s} : Local{s,e.fixed}; }

}}} // namespace cube::wollay::crownsurvey
