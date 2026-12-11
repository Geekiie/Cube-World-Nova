#include "cube/WollayWard.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

using namespace cube;
using namespace cube::wollay;

struct Sample { int seed,x,y,radius,depth; };
const Sample samples[]={
    {2015,8340608,8387712,180,4},
    {2015,8387712,8385664,300,5},
    {2015,8307840,8373376,400,7},
    {2015,8363136,8367232,704,14},
    {2017,8373376,8359040,180,4},
    {2017,8356992,8365184,300,4},
    {2017,8356992,8361088,400,6},
    {2017,8361088,8363136,704,12},
    {48136,8383616,8387712,180,5},
    {48136,8363136,8359040,300,4},
    {48136,8318080,8383616,400,6},
    {48136,8383616,8359040,704,13}
};

static int checkRoad(World &world,const TownPlan &town,WardPoint p,int base)
{
    int x=wardX(town,p),y=wardY(town,p);
    if(!world.zone(x/256,y/256))world.generateZone(x/256,y/256);
    auto *zone=world.zone(x/256,y/256);
    assert(zone);
    int grade=wardFloor(town,base,p);
    for(int h=grade+2;h>=grade-2;--h) {
        if(world.getBlock(x,y,h,zone).blockType()!=BlockRoad)continue;
        bool clear=true;
        for(int dz=1;dz<=4;++dz)if(world.getBlock(x,y,h+dz,zone).blockType()!=BlockAir)clear=false;
        if(clear)return h;
    }
    std::fprintf(stderr,"No standing road at %d,%d local %d,%d on radius %d grade %d\n",x,y,p.u,p.v,town.extent,grade);
    std::abort();
}
static int checkJourney(World &world,const TownPlan &town,int grade,const std::vector<WardPoint> &points)
{
    auto p=points.front();
    auto lanePoint=[&](WardPoint point) {
        if(point.v==town.spacing)point.v=houseRowCenter(town,point.u,point.v);
        return point;
    };
    auto physical=lanePoint(p);
    int last=checkRoad(world,town,physical,grade),steps=0;
    for(const auto target:points) {
        assert(p.u==target.u || p.v==target.v);
        while(p.u!=target.u || p.v!=target.v) {
            p.u+=(p.u<target.u)-(p.u>target.u);
            p.v+=(p.v<target.v)-(p.v>target.v);
            const auto next=lanePoint(p);
            while(physical.u!=next.u || physical.v!=next.v) {
                if(physical.u!=next.u)physical.u+=(physical.u<next.u)-(physical.u>next.u);
                else physical.v+=(physical.v<next.v)-(physical.v>next.v);
                int height=checkRoad(world,town,physical,grade);
                assert(std::abs(last-height)<=1);
                last=height;++steps;
            }
        }
    }
    return steps;
}
int main()
{
    int repaired=0,original=0;
    for(int seed:{2015,2017,48136}) {
        auto world=std::make_unique<World>(nullptr,false);
        world->m_spriteManager.loadSprites("");
        world->setup(seed,"smithy-passages",LayoutSource::TradingHost);
        world->prepareArrival();
        for(const auto &s:samples) {
            if(s.seed!=seed)continue;
            const int rx=s.x/BlocksPerSceneryRecord,ry=s.y/BlocksPerSceneryRecord;
            if(!world->getRegion(rx/8,ry/8))world->generateRegion(rx/8,ry/8);
            auto *r=world->getRecord(rx,ry);
            assert(r && int(r->center[0])==s.x && int(r->center[1])==s.y && int(r->radius)==s.radius);
            const auto t=townPlan(r->seed,s.x,s.y,r->radius,world->m_livingGeography);
            const int n=t.spacing,grade=townPublicFloor(t,int(r->height));
            int steps=0;
            for(auto end:{WardPoint{n+27,n},WardPoint{n,n+27},WardPoint{n-27,n}})
                steps+=checkJourney(*world,t,grade,{{n,n},end});
            if(hasSmithyPassage(t)) {
                const std::vector<WardPoint> lane{{n,n},{n,61},{62,61},{62,33},{76,33},{76,44}};
                steps+=checkJourney(*world,t,grade,lane);
                steps+=checkJourney(*world,t,grade,std::vector<WardPoint>(lane.rbegin(),lane.rend()));
                auto floor=wardFloor(t,grade,{76,57});
                int x=wardX(t,{76,57}),y=wardY(t,{76,57});auto *zone=world->zone(x/256,y/256);
                assert(zone && world->getBlock(x,y,floor+1,zone).isSolid()); // original rear wall
                x=wardX(t,{70,58});y=wardY(t,{70,58});zone=world->zone(x/256,y/256);
                bool sign=false;
                for(const auto &s:zone->m_plants)if(s.type==PlantSmithySign && int(s.position[0])==x && int(s.position[1])==y)sign=true;
                assert(sign);
                ++repaired;
            }else{
                steps+=checkJourney(*world,t,grade,{{n,n},{n,n-27}});
                ++original;
            }
            std::printf("Seed %d: (%d,%d), radius %d, archival depth %d, %d adjacent standing steps.\n",seed,s.x,s.y,s.radius,s.depth,steps);
            std::fflush(stdout);
        }
    }
    assert(repaired==8 && original==4);
}
