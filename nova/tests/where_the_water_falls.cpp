#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/RumorSight.h"
#include <cstdlib>
#include <cstdio>
#include <memory>
using namespace cube;
using namespace cube::rumors;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;
    w.m_generationSeed=875;w.m_regions[0][0]=new Region;
    auto &r=*w.m_regions[0][0];auto *z=new Zone;auto *edge=new Zone;
    z->m_position={0,0};edge->m_position={1,0};r.m_zones[0][0]=z;r.m_zones[1][0]=edge;
    Creature p(12);sight::Point observed;
    const Block water({53,101,164},BlockWater),air({0,0,0},BlockAir),deck({155,116,76},BlockBuilding);
    wollay::falls::Site s;s.valid=true;s.x=70;s.y=81;s.du=1;s.dv=0;s.top=101;s.low=23;
    wollay::falls::remember(w,0,0,s);Lead clue{s.x,s.y,s.top,Falls,0};
    p.m_entityData.position={61,81,24};check(!sight::find(w,p,clue,observed),"dry height pin");
    for(int h=s.low;h<=s.top;++h)w.setBlock(69,81,h,water,z);
    check(sight::find(w,p,clue,observed) && int(observed[2])<40,"from the plunge pool");
    p.m_entityData.position={69,81,103};check(sight::find(w,p,clue,observed) && int(observed[2])>95,"from the lip");
    p.m_entityData.position[2]=180;check(!sight::find(w,p,clue,observed),"far over the lip");
    p.m_entityData.position={61,81,52};for(int h=1;h<=130;++h)w.setBlock(66,81,h,solidCube,z);
    check(!sight::find(w,p,clue,observed),"cliff between witness and sheet");
    auto &city=r.m_records[0];city.kind=Region::Record::SceneryCity;city.center={196,75};
    freight::Landing b;b.x=252;b.y=75;b.ux=1;b.span=18;b.water=0;b.surveyed=true;b.gateZ=81;b.gateX=196;b.gateY=75;
    clue={252,75,81,Port,1};p.m_entityData.position={260,75,5};
    check(!sight::find(w,p,clue,observed),"not yet surveyed");
    w.m_marketLandings[{196,75}]=b;
    check(!sight::find(w,p,clue,observed),"survey alone");
    w.setBlock(260,75,2,deck,edge);
    check(sight::find(w,p,clue,observed) && int(observed[0])==260 && int(observed[2])==3,"planks across streamed zone edge");
    p.m_entityData.position[2]=81;check(!sight::find(w,p,clue,observed),"old gate height well above deck");
    p.m_entityData.position[2]=5;w.setBlock(260,75,2,air,edge);
    check(!sight::find(w,p,clue,observed),"dismantled berth");
    std::puts("PASS: real water from top and bottom, high flight, solid cliff, stale port map, missing boards, adjoining streamed deck and deck height.");
}
