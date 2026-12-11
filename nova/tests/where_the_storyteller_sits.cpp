#include "cube/World.h"
#include "cube/Creature.h"
#include "cube/Database.h"
#include "cube/RoadStories.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;using namespace roadstory;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;
    int x=0,y=0,h=0;const Block earth({110,110,110},BlockGrass),house({70,60,55},BlockBuilding),water({0,0,140},BlockWater);
    for(int i=57;i<=65;++i)for(int j=57;j<=65;++j)w->setBlock(i,j,20,earth,z);
    check(campSeat(*w,60,60,20,x,y,h) && x==62 && y==61 && h==20,"dry ground");
    w->setBlock(62,61,22,house,z);check(campSeat(*w,60,60,20,x,y,h) && (x!=62 || y!=61),"obstructed seat");
    w->setBlock(60,60,21,house,z);check(!campSeat(*w,60,60,20,x,y,h),"player-built hearth preserved");
    w->setBlock(60,60,21,water,z);check(!campSeat(*w,60,60,20,x,y,h),"flooded hearth");
    Database db;check(db.open("road.db"),"open");Creature storyteller(31);storyteller.m_entityData.hp=10;
    auto &q=storyteller.m_entityData.questZone;q[2]=tag(Wanderer,Camping,true,2);
    check(taleTopic(db,"one",storyteller)==NoTale,"unlit road");q[2]=tag(Wanderer,Camping,true,2|AtLitCamp);
    check(taleTopic(db,"one",storyteller)==CampOpening,"lit camp");std::puts("PASS: Dry occupied fires, alternative fitting seats, protected hearth and fireside dialogue passed.");
}
