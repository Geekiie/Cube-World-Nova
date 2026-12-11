#include "SleepingHill.cpp"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="Hill";w->m_livingGeography=true;
    check(w->m_database.open("hill.db"),"world");
    auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;z->m_position={0,0};
    auto &s=z->m_sleepingHill;s.heart=0;s.x=50;s.y=45;s.surface.assign(43*47,-1);
    Zone::Object heart;heart.type=StaticObjectRuneStone;heart.position={44,46,24};heart.size={2,2,3};z->m_objects.push_back(heart);
    ServerUpdates out;std::set<Zone*> changed;
    const Block rock({97,91,85},BlockRock);s.originX=60;s.originY=60;s.strikeZ=23;
    for(int i=0;i<=4;++i)w->setBlock(60+i,60+i,22,rock,z);
    plasma::Vector<3,Fixed> contact;check(!hill::faultSurface(*w,s,4,4,contact),"unsupported diagonal");
    for(int i=0;i<4;++i)w->setBlock(60+i,61+i,22+(i==2),rock,z);
    check(hill::faultSurface(*w,s,4,4,contact),"one connected shoulder and a step");
    w->setBlock(62,63,23,airCube,z);for(int h=22;h<=26;++h)w->setBlock(62,63,h,rock,z);
    check(!hill::faultSurface(*w,s,4,4,contact),"corner wall");
    w->setBlock(63,62,22,rock,z);check(hill::faultSurface(*w,s,4,4,contact),"other shoulder");
    for(int i=0;i<=32;++i)w->setBlock(60+i,60,22,rock,z);
    Creature boss(100),p(7);boss.m_entityData.hp=100;boss.m_entityData.position={60.5f,60.5f,24};
    p.m_entityData.hp=1000;p.m_entityData.hostilityType=HostilityPlayer;p.m_entityData.position={73.5f,60.5f,24};p.m_entityData.appearance.size={1,1,2};
    w->m_creatures[7]=&p;s.targetX=80;s.targetY=60;s.pattern=1;s.attackMs=9200;
    hill::faultAttack(*w,s,boss,700,out,changed);check(s.struck.count(7)==1,"traveller inside the swept band");
    auto hits=out.hits.size();hill::faultAttack(*w,s,boss,40,out,changed);check(out.hits.size()==hits,"one impact");
    w->m_creatures.clear();std::puts("PASS: a cut diagonal, either connected shoulder, a cliff, a large simulation step and one impact.");
}
