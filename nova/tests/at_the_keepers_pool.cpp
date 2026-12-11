#include "TownDepths.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace depth=cube::town_depths;
static void check(bool ok,const char *reason) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",reason);std::exit(1);}
}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;
    w.m_regions[0][0]=new Region;
    Zone *zone=new Zone;w.m_regions[0][0]->m_zones[0][0]=zone;zone->m_position={0,0};
    Creature keeper(2),still(3),fighter(4);
    auto &k=keeper.m_entityData;k.appearance.size={2,2,2};k.position={30,30,6};k.origin=k.position;
    auto prepare=[&](Creature &c,int x) {
        auto &e=c.m_entityData;e.hp=10;e.hostilityType=HostilityPlayer;e.appearance.size={1,1,2};
        e.flags=1u<<CreatureFlagOnGround;e.position={Fixed(x),Fixed(30),Fixed(6)};
        e.velocity={0,0,0};e.currentAbility=AbilityNone;w.m_creatures[c.m_id]=&c;
    };
    prepare(still,35);prepare(fighter,50);
    depth::KeeperLand land;land.territory=70;depth::KeeperRange behavior;
    check(!behavior.listenFor(w,keeper,land,false),"quiet companions");
    auto &e=fighter.m_entityData;e.currentAbility=AbilityRightSlash;e.timeSinceAbility=100;
    check(behavior.listenFor(w,keeper,land,true)==&fighter,"distant blow wakes the keeper past idle companion");
    e.timeSinceAbility=2000;check(!behavior.listenFor(w,keeper,land,true),"old swing has gone quiet");
    e.currentAbility=AbilityEat;e.timeSinceAbility=10;check(depth::keeperNoise(e)==0,"eating at rest");
    e.currentAbility=AbilityNone;e.velocity={3,0,0};check(depth::keeperNoise(e)==12.f,"walking");
    e.velocity={7,0,0};check(depth::keeperNoise(e)==20.f,"running");
    e.flags=0;check(depth::keeperNoise(e)==0.f,"airborne feet");
    e.flags=1u<<CreatureFlagInWater;check(depth::keeperNoise(e)==12.f,"swimming");
    e.currentAbility=AbilitySneak;check(depth::keeperNoise(e)==6.f,"soft crouched step");
    e.currentAbility=AbilityRightSlash;w.m_livingGeography=true;k.questZone={30,30,depth::ActorMark|depth::Sentinel};
    check(!behavior.listenFor(w,keeper,land,true),"unrelated floor does not wake den");
    w.m_livingGeography=false;
    const depth::Point bank(30,30,5);
    check(depth::keeperArrived(k,bank) && !depth::keeperArrived(k,bank+depth::Point(0,0,7)) &&
          !depth::keeperArrived(k,bank+depth::Point(12,0,0)),"no false arrival at another ledge or failed path");
    ServerUpdates out;
    check(!depth::keeperDrink(w,keeper,&out) && out.particles.empty(),"dry bank");
    w.setBlock(31,30,4,waterCube,zone);
    check(depth::keeperDrink(w,keeper,&out) && out.particles.size()==1,"drink at actual water");
    auto &mark=out.particles.back();
    check(int(mark.position[0])==31 && int(mark.position[1])==30 && int(mark.position[2])==5 &&
          k.rotation[2]<-45.f && out.sounds.empty(),"surface, orientation and silent splashes");
    w.setBlock(31,30,5,solidCube,zone);
    check(!depth::keeperDrink(w,keeper,&out) && out.particles.size()==1,"covered water leaves stone dry");
    w.m_creatures.erase(still.m_id);w.m_creatures.erase(fighter.m_id);
    std::puts("PASS: quiet observation, co-op disturbances, running, crouching, water, stacked levels, real arrival, exposed surface and covered pools.");
    return 0;
}
