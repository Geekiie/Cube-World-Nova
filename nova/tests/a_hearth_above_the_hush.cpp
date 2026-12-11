#include "WollayScar.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;namespace abyss=cube::wollay::abyss;
static void check(bool b,const char *s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;r->m_zones[0][0]=new Zone;
    Creature p(17);auto &e=p.m_entityData;e.hp=20;e.appearance.size={1,1,2};e.position={42,42,20};e.currentAbility=AbilitySit;
    Zone::Object fire;fire.type=StaticObjectCampfire;fire.size={1,1,1};fire.position={45,42,20};
    auto *cell=w->getCellObjects(45/8,42/8);cell->emplace_back(&fire,plasma::Vector<3,int>(0,0,0));
    abyss::HearthRest rest;
    auto tick=[&](unsigned now){return abyss::hearthRelief(*w,p,rest,now);};
    check(!tick(0) && !tick(1000) && !tick(2000) && tick(3000)==3,"quiet seat at one fire");
    e.hp=18;check(!tick(4000),"injury starts a fresh rest");
    e.currentAbility=AbilitySleep;check(!tick(5000) && !tick(6000) && tick(7000)==3,"sleep at same fire");
    check(!tick(20000),"time away earns no rest");
    e.velocity={2,0,0};check(!tick(21000) && !rest.sitting,"moving breaks rest");
    e.velocity={0,0,0};tick(22000);
    for(int y=39;y<=45;++y)for(int h=18;h<=24;++h)w->setBlock(44,y,h,solidCube,r->m_zones[0][0]);
    check(!tick(23000) && !rest.sitting,"wall between seat and fire");
    cell->clear();check(!tick(24000),"cold campsite");
    std::puts("PASS: quiet seat, sleep, injuries, interrupted visits, motion, walls and removed hearth.");
}
