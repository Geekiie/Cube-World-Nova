#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/RumorSight.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
using namespace cube::rumors;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    auto own=std::make_unique<World>(nullptr,false);auto &w=*own;w.m_livingGeography=true;
    w.m_regions[0][0]=new Region;auto *z=new Zone;z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
    Creature traveler(87);traveler.m_entityData.hp=23;
    auto *chief=new Spawn;chief->questZone={0,0,wildcamps::tag(wildcamps::Orc,wildcamps::Chief,wildcamps::Calm,0)};
    chief->position={204,148,12};chief->creatureId=51;z->m_spawns.push_back(chief);
    const Block grass({91,116,64},BlockGrass),air({0,0,0},BlockAir);
    for(int x=174;x<=210;++x)for(int y=125;y<=152;++y)w.setBlock(x,y,11,grass,z);
    Zone::Object fire;fire.type=StaticObjectCampfire;fire.position={200,148,12};fire.size={2,2,.5f};z->m_objects.push_back(fire);
    Lead lead{128,128,40,Camp,wildcamps::Orc};sight::Point at;
    traveler.m_entityData.position={128,128,12};check(!sight::find(w,traveler,lead,at),"empty approximate map pin");
    traveler.m_entityData.position={188,148,13};
    check(sight::find(w,traveler,lead,at) && at==fire.position,"actual cleared camp fire away from old pin");
    lead.detail=wildcamps::Gnoll;check(!sight::find(w,traveler,lead,at),"different camp faction");
    lead.detail=wildcamps::Orc;
    for(int h=12;h<=17;++h)w.setBlock(193,148,h,solidCube,z);
    check(!sight::find(w,traveler,lead,at),"fort wall obscures camp");
    for(int h=12;h<=17;++h)w.setBlock(193,148,h,air,z);
    z->m_objects.clear();check(!sight::find(w,traveler,lead,at),"removed fitting and absent chief");
    Creature captain(51);captain.m_entityData.hp=7;captain.m_entityData.position=chief->position;
    captain.m_entityData.questZone={0,0,wildcamps::tag(wildcamps::Orc,wildcamps::Chief,wildcamps::Alert,0)};
    w.m_creatures[captain.m_id]=&captain;
    check(sight::find(w,traveler,lead,at) && at==chief->position,"visible alert camp chief");
    w.m_creatures.clear();
    z->m_skyFloor=225;lead={128,84,247,Sky,0};
    for(int i:{0,4}) {
        const auto &shelf=heights::islands[i];const int h=z->m_skyFloor+shelf.h;
        traveler.m_entityData.position={shelf.u,shelf.v,h+4};
        check(!sight::find(w,traveler,lead,at),"empty air at the nominal island altitude");
        w.setBlock(shelf.u,shelf.v,h,grass,z);check(sight::find(w,traveler,lead,at) && int(at[2])==h+1,"actual landing");
        traveler.m_entityData.position[2]=12;check(!sight::find(w,traveler,lead,at),"under the shelf");
    }
    std::puts("PASS: approximate pin, standing and cleared camp, physical fitting, wall, wrong faction, missing landmark, alert chief, visible first and last shelf, valley below");
}
