#include "cube/GameController.h"
#include "cube/Creature.h"
#include "cube/WollaySky.h"
#include "cube/WollayEcology.h"
#include "cube/WollayPilgrims.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
namespace cube {
#include "FootTrail.inl"
}
using namespace cube;
static void check(bool ok,const char *name){if(!ok){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;
    w.m_hasMarketWard=false; // Dry-weather fixture independent of world generation.
    w.m_regions[0][0]=new Region;auto *z=new Zone;
    w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    for(int x=38;x<=60;++x)for(int y=29;y<=32;++y) {
        auto &f=z->m_fields[y*256+x];f.m_groundZ=f.m_baseZ=2;f.resize(1,0);
        f.m_blocks[0]=Block({120,109,94},x>=57?BlockSand:BlockBuilding);
    }
    Creature p(33);auto &e=p.m_entityData;e.hp=10;e.hostilityType=HostilityPlayer;
    e.appearance.size={.8f,.8f,2.f};e.position={40,30,4};e.currentAbility=AbilityNone;
    std::list<Particle> marks;foottrail::reset();
    auto sample=[&](int x,int step,int dt,bool water){
        e.position[0]=Fixed(x)+.5f;p.m_walkPhase=step*3.14159265f;
        e.flags=1u<<(water?CreatureFlagInWater:CreatureFlagOnGround);foottrail::step(w,&p,marks,dt);
    };
    sample(40,0,16,true);sample(41,1,100,false);
    check(marks.size()==2 && marks.front().lifetime<foottrail::Lifetime,"wet heel and toe on dry quay");
    int first=marks.front().lifetime;float dark=marks.front().color[0];sample(42,2,100,false);
    check(marks.size()==4 && marks.front().lifetime<first && marks.front().color[0]>dark,"next impression dries lighter");
    sample(42,3,100,false);check(marks.size()==4,"standing still");
    sample(43,4,9200,false);check(marks.size()==4,"air dries boots");
    sample(43,5,16,true);sample(54,6,16,false);check(marks.size()==4,"jump in world position lays no trail");
    sample(55,7,16,false);check(marks.size()==4,"no dampness after relocation");
    sample(56,8,16,true);sample(57,9,16,false);
    check(marks.size()==6 && marks.front().lifetime==foottrail::Lifetime,"sand keeps normal impression");
    foottrail::reset();e.currentAbility=AbilitySailBoat;sample(42,0,16,true);
    e.currentAbility=AbilityNone;sample(43,1,16,false);check(marks.size()==6,"boat passenger stays dry");
    foottrail::reset();sample(42,0,16,true);foottrail::reset();sample(43,1,16,false);
    check(marks.size()==6,"other world starts dry");
    std::puts("PASS wet landing and left/right stance, progressive drying, rest, ordinary sand impressions, boat, relocation and world reset.");
    return 0;
}
