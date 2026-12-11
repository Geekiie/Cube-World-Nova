#include "cube/CavernRelief.h"
#if __has_include("cube/MineLamplight.h")
#include "cube/MineLamplight.h"
#endif
#include "cube/CavernTraps.h"
#include <array>
#include <cstdio>
#include <set>
#include <cstdlib>
#include <utility>
namespace cv=cube::caverns;
namespace ct=cube::cavern_traps;

void check(bool condition,const char *message) {
    if(!condition) { std::fprintf(stderr,"%s\n",message); std::exit(1); }
}
int main() {
    std::set<std::set<std::pair<int,int>>> shapes;
    int landformChecks=0,cycleChecks=0;
    for(int kind=0;kind<6;++kind) {
        const auto &site=ct::crossings[kind];
        std::array<std::set<std::pair<int,int>>,2> marks;
        for(int x=site.x-9;x<=site.x+9;++x) for(int y=site.y-9;y<=site.y+9;++y) {
            for(int beat=0;beat<2;++beat) {
                if(!ct::covers(kind,x,y,beat)) continue;
                check(!cv::refuge(x,y) && !cv::arena(x,y) && !cv::landing(x,y),"Refuge, court or stair marked");
                check(ct::exposed(kind,x,y,1.1f,beat),"A grounded traveller cannot be struck");
                check(!ct::exposed(kind,x,y,site.high+.2f,beat),"Hit above advertised height");
                marks[beat].insert({x-site.x,y-site.y});
                for(int form=0;form<10;++form) for(unsigned seed:{2015u,2017u,48136u}) {
                    const auto p=cv::plan(cv::hash(seed,form,kind),kind,form);
                    const auto col=cv::townColumn(p,x,y);
                    check(col.open && col.roof-col.ground>=6,"Hazard buried in terrain");
                    if(kind==2) check(col.water>col.ground,"Sluice without water");
                    ++landformChecks;
                }
            }
        }
        check(marks[0].size()>=9 && marks[1].size()>=9 && marks[0]!=marks[1],"Missing follow-up footprint");
        shapes.insert(marks[0]);
        for(int floor:{0,4,9,14}) {
            const unsigned cycle=ct::period(kind,floor),offset=1833u;
            check(site.warning>=1000 && site.second>=650 && site.warning+site.second+1300<cycle,"No warning and recovery window");
            for(unsigned phase:{0u,site.warning,site.warning+site.second}) {
                for(int frame:{17,33,71,131}) {
                    int count=0;
                    for(unsigned prior=0;prior<cycle*6;prior+=unsigned(frame)) {
                        const unsigned now=std::min(prior+unsigned(frame),cycle*6);
                        if(ct::crossed(now,int(now-prior),cycle,offset,phase)) ++count;
                    }
                    check(count==6,"A trigger skipped or repeated");
                    ++cycleChecks;
                }
            }
        }
        bool escape=false;
        for(int dx=-3;dx<=3;++dx) for(int dy=-3;dy<=3;++dy)
            escape|=!ct::marked(kind,site.x+dx,site.y+dy);
        check(escape,"No clear pocket between marks");
        std::printf("theme %d: %zu first cells, %zu follow-up, warning %u ms, follow-up %u ms\n",
                    kind,marks[0].size(),marks[1].size(),site.warning,site.second);
    }
#if __has_include("cube/MineLamplight.h")
    namespace lamps=cube::mine_light;
    int wicks=0;
    for(int kind=0;kind<6;++kind)for(auto socket:lamps::sockets[kind]) {
        for(unsigned seed:{2u,2015u,2017u,48136u})for(int form=0;form<10;++form) {
            auto p=cv::plan(cv::hash(seed,form,kind),kind,form);
            auto c=cv::townColumn(p,socket.x,socket.y);
            check(c.open && c.roof-c.ground>lamps::wick[kind]+1,"Lamp closes against roof");
            check(!ct::marked(kind,socket.x,socket.y),"Lamp blocks the hazard line");
            check(lamps::part(kind,0,0,lamps::wick[kind])==lamps::Pane,"Lamp source has no glass");
            check(lamps::lampByte(kind,0,0,lamps::wick[kind])==222,"Wick material is unlit");
            check(lamps::lampByte(kind,20,12,lamps::wick[kind])==0,"Light escapes through the galleries");
            ++wicks;
        }
    }
    std::printf("%d physical gallery lamps and their light falloff\n",wicks);
#endif
    check(shapes.size()==6,"Duplicated hazard outline");
#if __has_include("cube/DeepTownWorks.h")
    int repeated=0;
    for(int kind=0;kind<6;++kind) {
        const auto &site=ct::crossings[kind];
        std::set<std::pair<std::set<std::pair<int,int>>,std::set<std::pair<int,int>>>> diagrams;
        for(int tier=0;tier<=2;++tier) {
            std::array<std::set<std::pair<int,int>>,2> fronts;
            int safe=0;
            for(int x=site.x-site.radiusX;x<=site.x+site.radiusX;++x)
                for(int y=site.y-site.radiusY;y<=site.y+site.radiusY;++y) {
                    if(!ct::marked(kind,x,y,tier)){++safe;continue;}
                    check(!cv::refuge(x,y) && !cv::landing(x,y),"Deep crossing entered a refuge or stair");
                    for(int beat=0;beat<2;++beat)if(ct::covers(kind,x,y,beat,tier)) {
                        check(ct::exposed(kind,x,y,1.1f,beat,tier),"The warned deep crossing missed its own level");
                        check(!ct::exposed(kind,x,y,site.high+2,beat,tier),"Deep crossing hit the wrong height");
                        fronts[beat].insert({x,y});
                    }
                }
            check(safe>=5 && !fronts[0].empty() && !fronts[1].empty() && fronts[0]!=fronts[1],
                  "Deep crossing missing a safe place or second physical release");
            diagrams.insert({fronts[0],fronts[1]});
            if(tier)++repeated;
        }
        check(diagrams.size()==3,"A repeated floor kept the same route across its trap");
    }
    std::printf("%d deeper workings have different cue and hit footprints, distinct follow-ups and dry safe cells.\n",repeated);
#endif
    std::printf("%d valid terrain samples and %d server clock schedules\n",landformChecks,cycleChecks);
}
