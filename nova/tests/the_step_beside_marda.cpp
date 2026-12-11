#include "cube/WollayRanger.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;namespace ranger=cube::wollay::ranger;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;
    for(int x=33;x<=48;++x)for(int y=35;y<=48;++y)w->setBlock(x,y,20,solidCube,z);
    Creature patient(21),healer(22),visitor(23);for(auto *c:{&patient,&healer,&visitor}){c->m_entityData.hp=25;c->m_entityData.appearance.size={.9f,.9f,1.8f};}
    auto &e=patient.m_entityData;healer.m_entityData.position={Fixed(40.5f),Fixed(40.5f),Fixed(21.945f)};
    e.position={Fixed(42.5f),Fixed(41.5f),Fixed(21.945f)};const auto original=e.position;
    ranger::settle(*w,patient,ranger::Condition::Healed,&healer,true);
    check(e.position==original && e.hp==patient.maxHP(),"bandage preserves a fitted spot");
    e.hp=10;ranger::settle(*w,patient,ranger::Condition::Healed,&healer,false);check(e.hp==10,"quiet return does not heal again");
    visitor.m_entityData.position={Fixed(40.5f),Fixed(42.5f),Fixed(21.945f)};w->m_creatures[23]=&visitor;
    e.position=healer.m_entityData.position;ranger::settle(*w,patient,ranger::Condition::Healed,&healer);
    check(e.position!=healer.m_entityData.position && e.position!=visitor.m_entityData.position &&
        ranger::safelyStanding(*w,patient,healer.m_entityData.position),"overlapping old spawn fits full body");
    e.position={Fixed(47.5f),Fixed(45.5f),Fixed(21.945f)};ranger::settle(*w,patient,ranger::Condition::Healed,&healer);
    check(plasma::Vector<3,float>(e.position-healer.m_entityData.position).squaredLength()<=25.f,"restored by correct healer");
    const auto fitted=e.position;w->setBlock(int(fitted[0]),int(fitted[1]),21,solidCube,z);
    ranger::settle(*w,patient,ranger::Condition::Healed,&healer);check(e.position!=fitted,"old obstructed step repaired");
    w->m_creatures.clear();std::puts("PASS: bandaging, live health, occupied feet, old distant spawn and an obstructed camp step.");
}
