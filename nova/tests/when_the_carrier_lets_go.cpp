#include "cube/WollayRanger.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;namespace ranger=cube::wollay::ranger;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;
    for(int x=37;x<=47;++x)for(int y=37;y<=47;++y)w->setBlock(x,y,20,solidCube,z);
    Creature patient(11);auto &e=patient.m_entityData;e.hp=30;e.appearance.size={1,1,2};e.position={Fixed(42.5f),Fixed(42.5f),Fixed(24.35f)};
    e.currentAbility=AbilitySit;e.velocity={1,2,3};
    check(ranger::recover(*w,patient) && e.currentAbility==AbilityNone && e.velocity.squaredLength()==0 &&
          ranger::safelyStanding(*w,patient,e.position),"carrier missing, patient safely grounded");
    const auto safe=e.position;check(ranger::recover(*w,patient) && e.position==safe,"second recovery keeps position");
    e.position={Fixed(284.5f),Fixed(42.5f),Fixed(24.35f)};const auto waiting=e.position;
    check(!ranger::recover(*w,patient) && e.position==waiting,"unstreamed area stays pending");
    auto *east=new Zone;r->m_zones[1][0]=east;east->m_position={1,0};for(int x=280;x<=289;++x)for(int y=38;y<=47;++y)w->setBlock(x,y,20,solidCube,east);
    check(ranger::recover(*w,patient) && int(e.position[0])>=256 && ranger::safelyStanding(*w,patient,e.position),"later streamed camp");
    e.hp=0;check(!ranger::recover(*w,patient),"no forced revival");
    std::puts("PASS: absent carrier, fitted rescue, stable retry, delayed zone and ordinary death state.");
}
