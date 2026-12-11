#include "cube/ReachableDrops.h"
#include "cube/WorldBlocks.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;using P=reachable_drops::P;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_livingGeography=true;w->m_marketTerritories=7;
    auto run=[&](int base){
        const int g=base/256;auto *r=new Region;w->m_regions[g/64][g/64]=r;auto *z=new Zone;z->m_position={g,g};r->m_zones[g%64][g%64]=z;
        auto pos=[&](double dx,double dy,int h){return P(Fixed(base)+dx,Fixed(base)+dy,Fixed(h));};
        w->setBlock(base+40,base+40,19,solidCube,z);check(reachable_drops::openFloor(*w,pos(40.8,40.8,20)),"fractional floor");
        check(!reachable_drops::openFloor(*w,pos(41.01,40.8,20)),"adjacent empty floor");
        w->setBlock(base+41,base+40,20,solidCube,z);check(reachable_drops::solidsOnLine(*w,pos(40.2,40.8,20),pos(42.1,40.8,20))==1,"single projected wall");
        for(int zWall=21;zWall<=23;++zWall)w->setBlock(base+41,base+40,zWall,solidCube,z);
        auto loose=pos(41.2,40.8,20);reachable_drops::settle(*w,loose);check(reachable_drops::openFloor(*w,loose) &&
            int(loose[0])==base+40 && loose[0].raw%65536!=0,"settle preserves half-block search");
        for(int x=64;x<=72;++x)for(int y=64;y<=72;++y)w->setBlock(base+x,base+y,19,solidCube,z);
        Creature visitor(15);visitor.m_entityData.position=pos(70.35,68.6,20)+P(0,0,.55f);visitor.m_entityData.appearance.size={.65f,.65f,1.f};
        Zone::Object chest;chest.position=pos(68.25,68.6,20);chest.type=StaticObjectChest;chest.size={1,1,1};chest.rotation=0;
        P landing;check(reachable_drops::spill(*w,chest,visitor,0,0,landing),"native chest spill");
        return landing-pos(68.25,68.6,20);
    };
    const P low=run(0),distant=run(BlocksPerWorld/2+BlocksPerRegion);
    check(low==distant && low[0]>1.f,"same sub-block landing half a world away");
    std::puts("PASS: genuine chest and ground item footing, fractional ledge, one-block wall, settled item and identical nearby and distant chest trajectories.");
}
