#include "cube/World.h"
#include "cube/Creature.h"
#include "cube/Database.h"
#include "cube/RoadStories.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;using namespace roadstory;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);Database db;check(db.open("tales.db"),"open");
    Creature c(7);c.m_entityData.hp=10;auto &q=c.m_entityData.questZone;
    q[2]=tag(Wanderer,Camping,true,2|0x40);q[1]=41;
    check(taleTopic(db,"one",c)==CampOpening && !tellTale(*w,db,"one",c,6,CampOpening).empty(),"fireside opening");
    q[1]=83;check(taleTopic(db,"one",c)==PromisedTown,"other camp preserves first promise");
    db.close();check(db.open("tales.db"),"cold return");q[2]=tag(Wanderer,InTown,true,2);
    check(taleTopic(db,"two",c)==NoTale && taleTopic(db,"one",c)==PromisedTown,"traveler and destination");
    q[1]=41;check(taleTopic(db,"one",c)==TownEnding && tellTale(*w,db,"one",c,5,TownEnding).empty(),"clock reversed");
    check(!tellTale(*w,db,"one",c,8,TownEnding).empty() && taleTopic(db,"one",c)==HeardEnding,"ending kept");
    q[2]=tag(Wanderer,OnRoad,true,2);check(!tellTale(*w,db,"one",c,9,HeardEnding).empty(),"repeat on road");
    q[2]=tag(Wanderer,OnRoad,true,1);check(taleTopic(db,"one",c)==NoTale,"only storyteller");
    q[2]=tag(Wanderer,Beset,true,2);check(taleTopic(db,"one",c)==NoTale,"beset cannot tell");
    std::puts("PASS: Camp opening, promised town, cold and separate traveler, completed story and road rereading passed.");
}
