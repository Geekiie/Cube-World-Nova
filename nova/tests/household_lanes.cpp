// Exercise the generated blocks on the same roads that a resident follows.
#include "src/server/ExpeditionSurvey.h"
#include "cube/StreetParcels.h"
#include "cube/WorldBlocks.h"
#include <cassert>
#include <cstdio>
#include <deque>
#include <memory>
#include <set>
#include <utility>

using namespace cube;
using namespace cube::wollay;

static void walkLane(World &world,const TownPlan &town,const YardLane &lane,int base)
{
    const int left=lane.bay*lane.span,right=left+lane.span;
    auto foot=[&](int u,int v) {
        const int x=wardX(town,{u,v}),y=wardY(town,{u,v});
        auto *zone=world.zone(x/256,y/256);
        const int expected=base+terrace(town,v);
        if(!zone)return -10000;
        for(int h=expected+1;h>=expected-1;--h) {
            if(!world.getBlock(x,y,h,zone).isSolid())continue;
            bool room=true;
            for(int z=h+1;z<=h+3;++z)room&=!world.getBlock(x,y,z,zone).isSolid();
            if(room)return h;
        }
        return -10000;
    };
    std::deque<std::pair<int,int>> todo;
    std::set<std::pair<int,int>> seen;
    for(int dy=-2;dy<=2;++dy) {
        const int y=lane.center(left)+dy;
        if(foot(left,y)>-10000){todo.emplace_back(left,y);seen.emplace(left,y);}
    }
    bool crossed=false;
    while(!todo.empty()) {
        const auto [u,v]=todo.front();todo.pop_front();
        if(u==right){crossed=true;break;}
        int h=foot(u,v);
        for(auto d: {std::pair<int,int>{1,0},{-1,0},{0,1},{0,-1}}) {
            int a=u+d.first,b=v+d.second;
            if(a<left || a>right || lane.distance(a,b)>2 || seen.count({a,b}))continue;
            if(magnitude(foot(a,b)-h)>1)continue;
            seen.emplace(a,b);todo.emplace_back(a,b);
        }
    }
    assert(crossed);
}

static void inspect(World &world,int zx,int zy,float radius=0)
{
    if(!world.zone(zx,zy))world.generateZone(zx,zy);
    const auto *r=world.getRecord(zx/8,zy/8);
    assert(r && r->kind==Region::Record::SceneryCity && (!radius || r->radius==radius));
    const auto town=townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius,true);
    const int base=townPublicFloor(town,int(r->height));
    int rearDoors=0,throughLanes=0,mainDoors=0;
    for(int i=(town.cx-town.extent-1)/256;i<=(town.cx+town.extent+1)/256;++i)
        for(int j=(town.cy-town.extent-1)/256;j<=(town.cy+town.extent+1)/256;++j)
            if(!world.zone(i,j))world.generateZone(i,j);
    for(int i=(town.cx-town.extent-1)/256;i<=(town.cx+town.extent+1)/256;++i)
        for(int j=(town.cy-town.extent-1)/256;j<=(town.cy+town.extent+1)/256;++j) {
            const auto low=wardLocal(town,i*256,j*256);
            frontageSeats(town,low,0,[&](const FrontageSeat &seat) {
                const auto &h=seat.house;
                int wx=wardX(town,{h.u,h.v}),wy=wardY(town,{h.u,h.v});
                if(wx/256!=i || wy/256!=j)return;
                for(int face:{1,-1}) {
                    if(face<0 && !backOfHouse(town,h).open)continue;
                    int floor=base+terrace(town,seat.street),v=h.v+face*h.front*h.halfV;
                    for(int du=-1;du<=1;++du) {
                        const int x=wardX(town,{h.u+du,v}),y=wardY(town,{h.u+du,v});
                        auto *z=world.zone(x/256,y/256);assert(z);
                        assert(world.getBlock(x,y,floor,z).isSolid());
                        for(int dz=1;dz<=4;++dz)assert(!world.getBlock(x,y,floor+dz,z).isSolid());
                    }
                    if(face<0)++rearDoors;else ++mainDoors;
                }
            });
        }
    for(int bay=-3;bay<=2;++bay)for(int row=-3;row<=2;++row) {
        const auto lane=householdLane(town,bay*town.spacing+1,row);
        if(!lane.open)continue;
        walkLane(world,town,lane,base);++throughLanes;
    }
    std::printf("seed %d town %d %d radius %.0f: %d front doors, %d yard doors, %d crossed lanes\n",
        world.m_generationSeed,town.cx,town.cy,r->radius,mainDoors,rearDoors,throughLanes);
    std::fflush(stdout);
    assert(mainDoors>0);
    if(openMarketTown(town.size))assert(throughLanes>0);
}

static void inspectTown(int seed,int zx,int zy,float radius=0)
{
    auto world=std::make_unique<World>(nullptr,false);
    world->m_spriteManager.loadSprites("");world->setup(seed,"household-lanes",LayoutSource::FoldedHost);
    world->prepareArrival();inspect(*world,zx,zy,radius);
}

int main()
{
    // Matched ordinary town sites in the 2015 release census.
    inspectTown(2015,8307840/256,8375424/256,180);
    inspectTown(2015,8307840/256,8387712/256,300);
    inspectTown(2015,8307840/256,8369280/256,400);
    inspectTown(2015,8307840/256,8367232/256,704);
    inspectTown(8675309,32580,32764);
}
