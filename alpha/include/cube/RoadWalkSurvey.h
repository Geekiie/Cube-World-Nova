#pragma once
#include "cube/OrdinaryRoads.h"
#include "cube/WorldBlocks.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace cube::roads {
inline Point toward(const Town &a,const Point &outside,int range) {
    const int dx=int(outside.x)-a.plan.cx,dy=int(outside.y)-a.plan.cy;
    return {double(a.plan.cx+(std::abs(dx)>std::abs(dy)?(dx>0?range:-range):0)),
            double(a.plan.cy+(std::abs(dx)>std::abs(dy)?0:(dy>0?range:-range))),double(a.grade)};
}
inline void exportRoutes(World &w,const Creature &player,std::ofstream &file) {
    auto record=[&](int i,int j){return w.getRecord(i,j);};
    const auto &pos=player.m_entityData.position;
    auto places=towns(int(pos[0])/2048,int(pos[1])/2048,record);
    if(places.empty()) return;
    auto start=std::min_element(places.begin(),places.end(),[&](const Town &a,const Town &b) {
        return std::hypot(double(a.plan.cx)-int(pos[0]),double(a.plan.cy)-int(pos[1])) <
               std::hypot(double(b.plan.cx)-int(pos[0]),double(b.plan.cy)-int(pos[1]));
    });
    std::vector<Route> routes;
    const auto crown=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
    auto height=[&](int x,int y) {
        auto ground=wollay::crownColumn(crown,x,y).ground;
        return ground==wollay::RoadSurface::Wild || ground==wollay::RoadSurface::Shoulder
            ?w.terrainHeight(x,y,nullptr):float(wollay::crownTravelGrade(w,crown,x,y));
    };
    for(const auto &dest:places) {
        if(start->rx==dest.rx && start->ry==dest.ry) continue;
        if(!linked(*start,dest,places)) continue;
        bool reverse=std::make_pair(dest.rx,dest.ry)<std::make_pair(start->rx,start->ry);
        auto r=reverse?survey(w.m_generationSeed,dest,*start,record,height):survey(w.m_generationSeed,*start,dest,record,height);
        if(reverse) {std::reverse(r.points.begin(),r.points.end());std::swap(r.a,r.b);}
        routes.push_back(std::move(r));
    }
    std::sort(routes.begin(),routes.end(),[](const Route &a,const Route &b){return a.points.size()<b.points.size();});
    file<<"route\tsection\tx\ty\tgrade\tfrom_x\tfrom_y\tto_x\tto_y\n"<<std::fixed<<std::setprecision(3);
    for(size_t i=0;i<(std::min)(routes.size(),size_t(3));++i) {
        const auto &r=routes[i];
        auto mark=[&](const char *label,const Point &p) {
            file<<i<<'\t'<<label<<'\t'<<p.x<<'\t'<<p.y<<'\t'<<p.z<<'\t'<<r.a.plan.cx<<'\t'<<r.a.plan.cy
                <<'\t'<<r.b.plan.cx<<'\t'<<r.b.plan.cy<<'\n';
        };
        Point arrival{double(int(pos[0])),double(int(pos[1])),double(int(pos[2]))};
        mark("arrival",arrival);
        auto inside=toward(*start,arrival,17),outside=toward(*start,r.points.front(),17);
        mark("starter street",inside);
        if(inside.x!=outside.x && inside.y!=outside.y)
            mark("tower bypass",{inside.x+outside.x-start->plan.cx,inside.y+outside.y-start->plan.cy,double(start->grade)});
        else if(length(inside,outside)>1) {
            bool across=inside.x!=outside.x;
            mark("tower bypass",{inside.x+(across?0:17),inside.y+(across?17:0),double(start->grade)});
            mark("tower bypass",{outside.x+(across?0:17),outside.y+(across?17:0),double(start->grade)});
        }
        mark("starter street",outside);
        for(size_t j=0;j<r.points.size();++j) mark(j==0?"departure gate":j+1==r.points.size()?"arrival gate":"country road",r.points[j]);
        mark("destination tower",toward(r.b,r.points.back(),17));
    }
}
inline void sampleVerge(World &w,Zone &z,int px,int py,std::ofstream &out,std::set<std::pair<int,int>> &seen) {
    for(int dy=-3;dy<=3;++dy) for(int dx=-3;dx<=3;++dx) {
        int x=(px/4+dx)*4,y=(py/4+dy)*4;
        if(x/256!=z.m_position[0] || y/256!=z.m_position[1] || !seen.insert({x,y}).second) continue;
        for(int j=0;j<4;++j) for(int i=0;i<4;++i) {
            int bx=x+i,by=y+j;
            auto &f=z.m_fields[bx%256+by%256*256];
            int h=f.m_baseZ+f.m_size-1;
            while(h>=f.m_baseZ && w.getBlock(bx,by,h,&z).blockType()==BlockAir)--h;
            if(h<0)h=0;
            const auto &b=w.getBlock(bx,by,h,&z);
            out<<bx<<'\t'<<by<<'\t'<<h<<'\t'<<b.blockType()<<'\t'<<int(b.color[0])<<'\t'
               <<int(b.color[1])<<'\t'<<int(b.color[2])<<'\n';
        }
    }
    out.flush();
}
inline void logWalk(World &w,Creature &c,float cameraYaw) {
    static const wchar_t *folder=_wgetenv(L"NOVA_WALK_FIXTURE");
    if(!folder || !*folder) return;
    static std::string session;
    static std::ofstream trace;
    static std::ofstream verge;
    static std::set<std::pair<int,int>> seen;
    static ULONGLONG last=0;
    const auto now=GetTickCount64();
    if(now-last<180) return;
    const auto &e=c.m_entityData;
    int x=int(e.position[0]),y=int(e.position[1]);
    Zone *z=w.zone(x/256,y/256);
    if(!z || w.m_name.empty())return;
    last=now;
    const std::string id=std::to_string(w.getSeed())+(w.m_livingGeography?"-living":"-baseline");
    if(id!=session) {
        std::filesystem::path root(folder);
        std::ofstream queue(root/(id+"-queue.tsv"));
        if(!queue) return;
        exportRoutes(w,c,queue);
        if(trace.is_open())trace.close();
        trace.open(root/(id+"-walk.tsv"),std::ios::app);
        if(!trace) return;
        if(trace.tellp()==0) trace<<"tick_ms\tx\ty\tz\tfeet\tsurface_z\tsurface_type\tr\tg\tb\tyaw\tland_x\tland_y\tbiome\thp\tgrounded\n";
        if(verge.is_open())verge.close();
        verge.open(root/(id+"-verge.tsv"),std::ios::app);
        if(!verge) return;
        if(verge.tellp()==0)verge<<"x\ty\tz\ttype\tr\tg\tb\n";
        seen.clear();
        session=id;
    }
    Field &f=z->m_fields[(x%256)+(y%256)*256];
    int h=f.m_baseZ+f.m_size-1;
    while(h>=f.m_baseZ && w.getBlock(x,y,h,z).blockType()==BlockAir) --h;
    if(h<0)h=0;
    const auto &block=w.getBlock(x,y,h,z);
    const int foot=int(e.position[2]-Fixed(e.appearance.size[2]*.5f)+Fixed(.07f))-1;
    auto land=wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography);
    trace<<std::fixed<<std::setprecision(3)<<now<<'\t'<<e.position[0].raw/65536.<<'\t'<<e.position[1].raw/65536.<<'\t'
         <<e.position[2].raw/65536.<<'\t'<<w.getBlock(x,y,foot,z).blockType()<<'\t'<<h<<'\t'<<block.blockType()<<'\t'
         <<int(block.color[0])<<'\t'<<int(block.color[1])<<'\t'<<int(block.color[2])<<'\t'<<cameraYaw<<'\t'
         <<land.x<<'\t'<<land.y<<'\t'<<int(land.biome)<<'\t'<<e.hp<<'\t'<<int(bool(e.flags&(1u<<CreatureFlagOnGround)))<<'\n';
    trace.flush();
    sampleVerge(w,*z,x,y,verge,seen);
}
}
