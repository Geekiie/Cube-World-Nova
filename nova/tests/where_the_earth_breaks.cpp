#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ElementArts.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace cube;
using Point=spell_ground::Point;
static void check(bool yes,const char *message) {
    if(!yes){std::fprintf(stderr,"Failed: %s\n",message);std::exit(1);}
}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_regions[0][0]=new Region;
    auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    auto block=[&](int x,int h,const Block &b){w.setBlock(x,30,h,b,z);};
    for(int x=25;x<=58;++x)block(x,4,solidCube);
    Creature mage(32);auto &e=mage.m_entityData;e.hp=100;e.mp=1;e.hostilityType=HostilityPlayer;
    e.appearance.size={1,1,2};e.position={Fixed(30)+.5f,Fixed(30)+.5f,Fixed(6)};
    e.attackRotation={1,0,0};const spell_ground::Direction east(1,0,0);
    Point ground;check(spell_ground::footing(w,mage,ground) && int(ground[2])==5,"feet on stone");
    auto line=[&](){return spell_ground::fissure(w,ground,east,1.6f,1.6f,9);};
    check(line().size()==9,"all nine fault strikes on intact ground");
    for(int x=33;x<=35;++x)block(x,5,solidCube);
    auto rises=line();check(rises.size()==9 && int(rises[1][2])==6 && int(rises[4][2])==5,"one-block terrace and descent");
    block(37,4,airCube);
    check(line().size()==4,"a missing square between impacts breaks the fault");
    block(37,4,solidCube);block(37,5,waterCube);check(line().size()==4,"water breaks dry fault");
    block(37,5,solidCube);block(37,6,solidCube);check(line().size()==4,"wall blocks the next chamber");
    block(37,5,airCube);block(37,6,airCube);
    ServerUpdates out;
    check(element_arts::use(w,mage,element_arts::StoneSpikes,1.f,out) && out.projectiles.size()==5 &&
          w.m_projectiles.size()==5 && e.mp<1.f,"normal cast entry spends and schedules five real spikes");
    e.mp=1;e.position[2]=Fixed(22);ServerUpdates off;
    check(!element_arts::use(w,mage,element_arts::FaultLine,1.f,off) && e.mp==1.f &&
          !mage.m_skillCooldowns.count(element_arts::FaultLine) && off.projectiles.empty() && off.sounds.empty(),"airborne cast keeps mana and cooldown");
    block(30,19,solidCube);e.position[2]=Fixed(21);
    ServerUpdates bridge;check(element_arts::use(w,mage,element_arts::Tremor,1.f,bridge) &&
          int(bridge.projectiles.front().position[2])==20 && int(bridge.particles.front().position[2])==20,
          "tremor strikes bridge instead of earth below");
    e.mp=1;e.position[2]=Fixed(6);
    for(int x=31;x<=40;++x)block(x,8,solidCube);
    ServerUpdates fall;check(element_arts::use(w,mage,element_arts::Rockfall,1.f,fall) && fall.projectiles.size()==1 &&
          float(fall.projectiles.front().position[2])<8.f && float(fall.projectiles.front().position[2])>7.f,"rockfall comes from below roof");
    for(int x=31;x<=40;++x)block(x,8,airCube);
    e.mp=1;ServerUpdates sky;check(element_arts::use(w,mage,element_arts::StormCall,1.f,sky) &&
          float(sky.projectiles.front().position[2])>16.f,"clear sky preserves high lightning");
    std::puts("PASS: full spell casts, stone terraces, broken and flooded ground, stacked floors, open skies and cave ceilings.");
}
