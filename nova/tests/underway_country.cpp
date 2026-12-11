#include "cube/CavernRelief.h"
#include "cube/GuardianSubstance.h"
#include <cstdio>
#include <queue>
#include <stdexcept>
using namespace cube;
namespace {
void need(bool pass,const char *reason){if(!pass)throw std::runtime_error(reason);}
void surveyTown(unsigned seed,int biome,int form) {
    auto rock=caverns::plan(seed,biome,form);
    const auto &plan=caverns::countrySurvey(rock);
    constexpr int W=127,H=113;
    std::array<short,W*H> levels;levels.fill(-300);
    int total=0,wet=0;
    auto id=[W](int x,int y){return (x+63)+W*y;};
    for(int y=48;y<=underway::north;++y)for(int x=-63;x<=63;++x) {
        const auto floor=caverns::townColumn(rock,x,y);
        if(!floor.open)continue;
        if(y>73)++total;
        if(floor.water>floor.ground){if(y>73)++wet;continue;}
        bool clear=floor.roof>=floor.ground+4;
        if(y>73) {
            const auto shape=underway::shape(plan,x,y);
            auto feature=underway::feature(plan,x,y);
            for(int h=1;h<=3;++h) {
                clear&=underway::structure(biome,feature,floor.ground+h,floor.ground,shape.trail)==underway::Empty;
                clear&=underway::floorLife(plan,x,y,floor.ground+h,floor.ground,shape.trail)==underway::Empty;
            }
        }
        if(clear)levels[id(x,y)]=short(floor.ground);
    }
    need(total>=1000,"Missing broad far bank");
    if(biome==2 || biome==3)need(wet>=40,"The watercourse lost its low country");
    for(int bank=0;bank<2;++bank) {
        std::array<bool,W*H> visited{};
        std::queue<underway::Point> pending;
        auto start=plan.entry[bank];need(levels[id(start.x,start.y)]!=-300,"Blocked original approach");
        pending.push(start);visited[id(start.x,start.y)]=true;
        while(!pending.empty()) {
            auto p=pending.front();pending.pop();
            for(auto d:{underway::Point{-1,0},{1,0},{0,-1},{0,1}}) {
                int x=p.x+d.x,y=p.y+d.y;
                if(std::abs(x)>63 || y<48 || y>underway::north)continue;
                int k=id(x,y);
                if(y>=68 && y<=91 && (bank==0?x>0:x<0))continue;
                if(visited[k] || levels[k]==-300 || std::abs(levels[k]-levels[id(p.x,p.y)])>1)continue;
                visited[k]=true;pending.push({x,y});
            }
        }
        auto shelf=plan.bench[bank];
        need(visited[id(shelf.x,shelf.y)] && visited[id(plan.head.x,plan.head.y)],"Walking branch failed before common head");
    }
    for(int k=0;k<3;++k) {
        auto m=underway::marker(plan,k);
        auto c=underway::shape(plan,m.p.x,m.p.y);auto f=underway::feature(plan,m.p.x,m.p.y);
        need(c.open && underway::structure(biome,f,c.grade+m.height,c.grade,c.trail)==underway::Wick,"Point light missing its source");
    }
}
}
int main() {
    try {
        for(unsigned seed:{2015u,469u,9180u})for(int t=0;t<6;++t)for(int f=0;f<10;++f)
            surveyTown(caverns::hash(seed,t,f),t,f);
        for(unsigned seed:{2015u,469u,9180u})for(int d=0;d<10;++d) {
            int dry=0,remains=0;
            for(int x=-99;x<=99;++x)for(int y=-87;y<=-34;++y) {
                auto r=underway::oldRiver(seed,d,x,y);if(!r.ground.open)continue;
                if(r.ground.grade>=r.ground.water)++dry;
                for(int h=1;h<=15;++h)if(underway::remnant(seed,d,x,y,h,r.street)!=underway::Empty)++remains;
            }
            need(dry>=2000 && remains>=12,"Scar reach lost land or worked material");
        }
        auto marks=guardian_substance::contactFloor(1,2,[](float a,float b){return a>=4 && a<12 && std::abs(b)<5;});
        int valid=0;
        for(auto m:marks)if(m.rank!=~0u) {++valid;need(m.along>=4 && m.along<12 && std::abs(m.side)<5,"Strike escaped its footprint");}
        need(valid>=2 && valid<=15,"Material did not cover strike");
        std::puts("Walking branches, physical wicks, ten trade reaches and guardian material.");
    }catch(const std::exception &e){std::fprintf(stderr,"%s\n",e.what());return 1;}
}
