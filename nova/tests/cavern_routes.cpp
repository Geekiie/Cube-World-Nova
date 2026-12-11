#include "cube/CavernRelief.h"
#if __has_include("cube/CavernBands.h")
#include "cube/CavernBands.h"
#endif
#include "cube/TownDepths.h"
#include "cube/WollayScar.h"
#include <array>
#include <cstdint>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <cstdio>
#include <queue>
#include <fstream>
#include <set>
#include <vector>

namespace cv=cube::caverns;
constexpr int extent=108,width=2*extent+1;
struct Site { int x,y; };
struct Witness { int area=0,steps=0; bool routes=false; uint64_t signature=0; int links=0; uint64_t reachableHash=0; };
#ifdef NOVA_CAVERN_SIDE_CHAMBERS
int northernMin[6]={10000,10000,10000,10000,10000,10000},northernMax[6]{},northernSamples[6]{};
#endif

Witness survey(unsigned key,int depth,int theme,bool scar,bool exportGround=false,bool surveyedTown=false,bool reverse=false) {
    auto basin=cv::scar(key,depth);
    const unsigned floorKey=cv::hash(key,depth,theme);
    const int variant=(exportGround || surveyedTown)?((depth<6 || (floorKey&1)==0)?theme:6+int((floorKey>>12)%4)):(depth<6?theme:(depth%10));
    auto mine=cv::plan(floorKey,theme,variant);
    #ifdef NOVA_TOWN_MINE_COUNTRY
    mine.countryNorth=reverse;
#endif
    const auto &rock=scar?basin.rock:mine;
    int lo=-extent,hi=extent;
#ifdef NOVA_TOWN_MINE_COUNTRY
    if(!scar){lo=-cube::mine_country::south-1;hi=cube::mine_country::north+1;}
#endif
    std::vector<int> height(width*(hi-lo+1),1000),dist(height.size(),-1);
    uint64_t signature=1469598103934665603ull;
    auto index=[&](int x,int y) { return (y-lo)*width+x+extent; };
    for(int y=lo;y<=hi;++y) for(int x=-extent;x<=extent;++x) {
        auto c=scar?cv::scarColumn(basin,x,y):cv::sample(rock,x,y);
#ifdef NOVA_TOWN_GUARDIAN_CLEARANCE
        if(!scar)c=cv::townColumn(rock,x,y);
#endif
        if(!c.open || c.ground<c.water || c.roof-c.ground<4) continue;
        auto growth=cv::growth(rock,scar?x/2:x,scar?y/2:y);
#ifdef NOVA_WIDE_STILLWATER
        const bool shore=!scar && rock.theme==2 && cube::stairfoot::shape(rock.seed,x,y).open;
        if(!scar && rock.theme==2 && (shore || cube::stillwater::protectedSpace(x,y)))growth.enabled=false;
#endif
#ifdef NOVA_CAVERN_SIDE_CHAMBERS
        if(!scar && rock.theme!=2 && cv::galleryWay(rock,x,y)<=3)growth.enabled=false;
#endif
#ifdef NOVA_BASIN_WORKED_HABITATS
        const auto work=scar?cv::WorkedBasin{}:cv::workedBasin(rock,x,y);
        if(!scar && rock.theme!=2 && (work.active || work.road<=4))growth.enabled=false;
#endif
        bool blocked=false;
        for(int h=1;h<=3;++h) {
#ifdef NOVA_WIDE_STILLWATER
            if(shore && (cube::stairfoot::dressing(x,y,c.ground+h)!=cube::stairfoot::None ||
                         cube::stairfoot::islet(rock.seed,x,y,c.ground+h,c.ground)!=cube::stairfoot::None))blocked=true;
#endif
#ifdef NOVA_BASIN_WORKED_HABITATS
            if(!scar && cv::workedStone(rock,work,x,y,c.ground,c.ground+h)!=cube::basin_craft::Empty)blocked=true;
#endif
            if(cv::fixture(rock.theme,growth,h)!=cv::Fixture::None ||
               (scar && cv::scarRelic(basin,x,y,h)!=cv::Fixture::None)) blocked=true;
        }
#ifdef NOVA_TOWN_GUARDIAN_CLEARANCE
        if(!scar && cv::arena(x,y))blocked=false;
#endif
#ifdef NOVA_CAVERN_WORKSHOP_REFUGE
        if(!scar && cv::watchlampDistance(x,y)==0)blocked=true;
#endif
        if(!scar) for(auto post: {Site{-37,5},Site{-22,4}}) {
            if(std::abs(x-post.x)<=post.y && std::abs(y-24)<=4 &&
               (y==28 || (std::abs(x-post.x)==post.y && y==20))) blocked=true;
        }
#ifdef NOVA_CAVERN_SIDE_CHAMBERS
        if(!scar && rock.theme!=2 && y>=44)for(int h=1;h<=3;++h)
            blocked |= cv::chamberFixture(rock,x,y,h)!=cv::Fixture::None;
#endif
        #ifdef NOVA_TOWN_MINE_COUNTRY
        // Count the outer surface before furnishing. The production-linked
        // duel separately requires routes through actual furnished voxels.
        if(!scar){
            const auto &country=cube::mine_country::country(rock.seed,rock.theme,rock.countryNorth);
            if(country.depthY(y)>=29 && !cv::originalShaft(x,y) &&
               cube::mine_country::column(country,x,y).region!=cube::mine_country::None)blocked=false;
        }
#endif
        if(blocked) continue;
        height[index(x,y)]=c.ground;
        signature^=unsigned((y+extent)*width+x+extent)*79u+unsigned(c.ground+16); signature*=1099511628211ull;
    }
    if(exportGround) {
#ifdef NOVA_CAVERN_SIDE_CHAMBERS
        if(!scar && theme!=2)for(int i=0;i<2;++i) {
            const auto socket=cv::chamberLamp(theme,i);
            const int x=cv::fromWingX(rock,socket.u),y=socket.v+rock.offset/4;
            std::printf("lamp,%d,%d,%d\n",x,y,cv::townColumn(rock,x,y).ground+socket.h);
        }
#endif
        for(int y=lo;y<=hi;++y)for(int x=-extent;x<=extent;++x)
            if(height[index(x,y)]<1000)std::printf("ground,%d,%d,%d\n",x,y,height[index(x,y)]);
        return {};
    }
    Site start=scar?Site{-73,42}:Site{-49,36};
    int first=index(start.x,start.y);
    std::queue<Site> q;
    if(height[first]<1000) { q.push(start); dist[first]=0; }
    int area=0;
    while(!q.empty()) {
        Site p=q.front();q.pop();++area;
        int last=index(p.x,p.y);
        for(auto dir:{Site{-1,0},Site{1,0},Site{0,1},Site{0,-1}}) {
            int x=p.x+dir.x,y=p.y+dir.y;
            if(x< -extent || x>extent || y<lo || y>hi)continue;
            int cell=index(x,y);
            if(dist[cell]>=0 || std::abs(height[cell]-height[last])>1) continue;
            dist[cell]=dist[last]+1; q.push({x,y});
        }
    }
    const std::array<Site,6> points=scar?std::array<Site,6>{{{-76,42},{-65,35},{84,0},{-54,51},{54,48},{78,0}}}:
                              std::array<Site,6>{{{49,-36},{40,0},{-37,16},{12,32},{27,24},{10,5}}};
    bool all=true;
#ifdef NOVA_CAVERN_SIDE_CHAMBERS
    if(!scar && theme!=2) {
        int northernArea=0;
        for(int y=49;y<=70;++y)for(int x=-49;x<=49;++x)
            if(dist[index(x,y)]>=0)++northernArea;
        northernMin[theme]=std::min(northernMin[theme],northernArea);
        northernMax[theme]=std::max(northernMax[theme],northernArea);
        ++northernSamples[theme];
        if(northernArea<280) {
            std::fprintf(stderr,"%u floor %d habitat %d only %d reachable dry cells in northern chambers\n",key,depth,theme,northernArea);
            all=false;
        }
        for(int side=0;side<2;++side) {
            auto light=cv::chamberLamp(theme,side);
            int x=cv::fromWingX(rock,light.u),y=light.v+rock.offset/4;
            bool reachable=false;
            for(int dx=-5;dx<=5;++dx)for(int dy=-5;dy<=5;++dy)
                if(dx*dx+dy*dy<=25 && dist[index(x+dx,y+dy)]>=0)reachable=true;
            if(!reachable || cv::chamberFixture(rock,x,y,light.h)!=cv::Fixture::Glow) {
                std::fprintf(stderr,"%u floor %d habitat %d physical lamp %d at %d,%d reachable %d glowing %d\n",key,depth,theme,side,x,y,reachable,cv::chamberFixture(rock,x,y,light.h)==cv::Fixture::Glow);
                all=false;
            }
        }
    }
#endif
    for(auto p:points) {
        if(dist[index(p.x,p.y)]<0) { all=false;std::fprintf(stderr,"%u depth %d theme %d scar %d unreachable %d,%d\n",key,depth,theme,scar,p.x,p.y); }
    }
    auto end=points[scar?2:0];
#ifdef NOVA_TOWN_MINE_COUNTRY
    if(!scar){
        const auto den=cube::mine_country::country(rock.seed,rock.theme,rock.countryNorth).keeper();
        all &= dist[index(den.x,den.y)]>=160;
        end={den.x,den.y};
    }
#endif
    uint64_t connected=1469598103934665603ull;int links=0;
    for(int y=lo+1;y<hi;++y)for(int x=-extent+1;x<extent;++x){
        const int i=index(x,y);
        if(dist[i]<0)continue;
        connected^=unsigned(i)*79u+unsigned(height[i]+40);connected*=1099511628211ull;
        for(int neighbor:{i+1,i+width})if(dist[neighbor]>=0 && std::abs(height[neighbor]-height[i])<=1)++links;
    }
    return {area,dist[index(end.x,end.y)],all,signature,links,connected};
}
#if __has_include("cube/CavernBands.h")
bool changingBands() {
    int observed=0;
    for(int biome=0;biome<6;++biome) {
        std::set<int> catalogue;
        std::set<std::array<int,3>> parties;
        for(int hour=0;hour<24;hour+=2) {
            std::array<int,3> members{};
            if(cube::cavern_bands::arrival(2015,biome,21,hour*3600000,1024)!=-1)return false;
            for(int i=0;i<3;++i) {
                members[i]=cube::cavern_bands::arrival(2015,biome,21,hour*3600000,1025+i);
                if(members[i]<biome*10 || members[i]>=biome*10+10)return false;
                if(cube::cavern_bands::arrival(2015,biome,21,hour*3600000+59,1025+i)!=members[i])return false;
                catalogue.insert(members[i]);++observed;
            }
            if(std::set<int>(members.begin(),members.end()).size()!=members.size())return false;
            parties.insert(members);
        }
        if(catalogue.size()!=10 || parties.size()!=4)return false;
    }
    std::printf("Six underground habitats, all 60 local species, four distinct three-member patrols per habitat, %d reproduced slots.\n",observed);
    return true;
}
#endif
static int marketCensus(const char *input){
    std::ifstream rows(input);if(!rows)return 2;
    std::puts("kind,seed,generation,center_x,center_y,radius,record_seed,plan_seed,depth,floor,floor_key,sector_x,sector_y,form,district,theme,reachable_cells,cardinal_links,landing_to_route_endpoint,six_destinations,component_hash");
    for(int seed:{2015,2017,48136}) {
        const unsigned gen=(unsigned(seed)*214013u+2531011u)>>16 & 32767u;
        const auto crown=cube::wollay::crownPlan(gen,true);
        for(int depth=1;depth<=301;++depth) {
            if(depth>101 && depth!=300 && depth!=301)continue;
            auto r=survey(crown.key,depth,0,true);
            auto b=cv::scar(crown.key,depth);
            auto z=cube::wollay::scarZoneAt(crown,depth);
            std::printf("scar,%d,%u,%d,%d,0,0,%u,0,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%llu\n",
                seed,gen,crown.cx,crown.cy,crown.key,depth,b.rock.seed,z.u,z.v,(depth-1)%10,b.district,
                b.rock.theme,r.area,r.links,r.steps,int(r.routes),static_cast<unsigned long long>(r.reachableHash));
            if(!r.routes || r.area<=0 || r.steps<=0)return 4;
        }
    }
    std::fflush(stdout);
    int seed,x,y,radius,record,historical;
    while(rows>>seed>>x>>y>>radius>>record>>historical) {
        const unsigned gen=(unsigned(seed)*214013u+2531011u)>>16 & 32767u;
        const int footprint=radius==300?record:int(gen);
        auto t=cube::town_depths::makePlan(gen,cube::wollay::townPlan(footprint,x,y,float(radius)),false);
        unsigned key=cv::hash(unsigned(x),y,t.salt);
        for(int f=0;f<t.count;++f) {
            const int theme=t.themes[f];const unsigned floorKey=cv::hash(key,f,theme);
            const int form=(f<6 || (floorKey&1)==0)?theme:6+int((floorKey>>12)%4);
            auto r=survey(key,f,theme,false,false,true,
#ifdef NOVA_TOWN_MINE_COUNTRY
                cube::mine_country::northernTown(y)
#else
                false
#endif
            );
            std::printf("%s,%d,%u,%d,%d,%d,%d,%u,%d,%d,%u,-1,-1,%d,-1,%d,%d,%d,%d,%d,%llu\n",
               historical?"retained-region":"town",seed,gen,x,y,radius,record,key,t.count,f+1,floorKey,
               form,theme,r.area,r.links,r.steps,int(r.routes),static_cast<unsigned long long>(r.reachableHash));
        }
        std::fflush(stdout);
    }
    return rows.eof()?0:3;
}
int main(int argc,char **argv) {
    if(argc==3 && !std::strcmp(argv[1],"--market-census"))return marketCensus(argv[2]);
    // These addresses come from the owned seed-2015 regional record. Query
    // the shipped Crown and town plans instead of the five-seed design sample.
    if(argc==2 && !std::strcmp(argv[1],"--alder-census")) {
        const int generation=6618,x=8340608,y=8387712;
        const auto crown=cube::wollay::crownPlan(generation,true);
        for(int depth=1;depth<=100;++depth) {
            auto r=survey(crown.key,depth,0,true);
            const auto zone=cube::wollay::scarZoneAt(crown,depth);
            std::printf("scar,%d,%d,%d,%d,%d,%d\n",depth,r.area,r.steps,r.routes,zone.u,zone.v);
        }
        auto town=cube::town_depths::makePlan(generation,cube::wollay::townPlan(generation,x,y,704.f),false);
        for(int i=0;i<town.count;++i) {
            auto r=survey(cv::hash(unsigned(x),y,town.salt),i,town.themes[i],false,false,true);
            std::printf("town,%d,%d,%d,%d,%d,%d\n",i+1,r.area,r.steps,r.routes,town.themes[i],town.count);
        }
        return 0;
    }
    if(argc==3 && !std::strcmp(argv[1],"--alder-scar-map")) {
        char *end=nullptr;const long floor=std::strtol(argv[2],&end,10);
        if(!end || *end || floor<1 || floor>cube::wollay::ScarSlots)return 2;
        survey(cube::wollay::crownPlan(6618,true).key,int(floor),0,true,true);
        return 0;
    }
    if(argc>1) {
        if(argc!=7 || std::strcmp(argv[1],"--floor-map")) {
            std::fprintf(stderr,"Usage: cavern_routes --floor-map GENERATION_SEED TOWN_X TOWN_Y ZERO_BASED_FLOOR THEME\n");
            return 2;
        }
        int values[5]{};
        for(int i=0;i<5;++i) {
            char *end=nullptr;errno=0;long parsed=std::strtol(argv[i+2],&end,10);
            if(errno || end==argv[i+2] || *end || parsed<INT_MIN || parsed>INT_MAX)return 2;
            values[i]=int(parsed);
        }
        if(values[3]<0 || values[3]>=14 || values[4]<0 || values[4]>=6)return 2;
        survey(cv::hash(unsigned(values[1]),values[2],values[0]),values[3],values[4],false,true,false,
#ifdef NOVA_TOWN_MINE_COUNTRY
            cube::mine_country::northernTown(values[2])
#else
            false
#endif
        );
        return 0;
    }
#if __has_include("cube/CavernBands.h")
    if(!changingBands())return 1;
#endif
    bool valid=true;
    for(int seed:{2015,2017,48136,43117,90173}) {
        // MSVC's first rand() after srand(seed), as used by World::setup.
        unsigned generation=((unsigned(seed)*214013u+2531011u)>>16)&32767;
        unsigned key=cv::hash(generation,791,187);
        long long scarTotal=0;
        int largestMineFloor=0,minScar=100000,maxScar=0,minPath=10000,maxPath=0,minMine=10000,maxMine=0;
        std::set<uint64_t> signatures;
        for(int depth=1;depth<=100;++depth) {
            auto result=survey(key,depth,0,true);
            valid &= result.routes;
            signatures.insert(result.signature);
            scarTotal+=result.area; minScar=std::min(minScar,result.area); maxScar=std::max(maxScar,result.area);
            minPath=std::min(minPath,result.steps); maxPath=std::max(maxPath,result.steps);
        }
        for(int floor=0;floor<14;++floor) for(int theme=0;theme<6;++theme) {
            auto r=survey(key,floor,theme,false);valid &=r.routes;
            largestMineFloor=std::max(largestMineFloor,r.area);
            minMine=std::min(minMine,r.steps);maxMine=std::max(maxMine,r.steps);
        }
#ifdef NOVA_TOWN_MINE_COUNTRY
        // Fourteen repeats of the largest of this seed's 84 sampled floors.
        const int upperBound=cube::town_depths::MaxFloors*largestMineFloor;
#elif defined(NOVA_WIDE_STILLWATER)
        // Cover the whole construction envelope, including both stair sleeves
        // and the expanded northern lake, even on floors without a lake.
        const int upperBound=cube::town_depths::MaxFloors*(2*cv::halfWidth+1)*
                             (cv::halfLength+cube::stairfoot::northLimit+1);
#else
        // Original 109 by 89 ordinary-floor estimate.
        const int upperBound=14*109*89;
#endif
        double lowerRatio=double(scarTotal)/upperBound;
        valid &= signatures.size()==100 && lowerRatio>=10.;
        std::printf("seed %d | first 100 Scar %lld dry reachable cells (%d..%d/floor), %d..%d blocks landing-to-lift, %zu distinct reliefs | mine sample max %d cells/floor, %d..%d blocks to route endpoint | conservative Scar/sampled town >= %.2fx\n",
                    seed,scarTotal,minScar,maxScar,minPath,maxPath,signatures.size(),largestMineFloor,minMine,maxMine,lowerRatio);
    }
#ifdef NOVA_CAVERN_SIDE_CHAMBERS
    for(int biome:{0,1,3,4,5})std::printf("Habitat %d, %d reached northern galleries, %d..%d dry reachable cells beyond the old construction line, two physical lights reached in each.\n",biome,northernSamples[biome],northernMin[biome],northernMax[biome]);
#endif
    return valid?0:1;
}
