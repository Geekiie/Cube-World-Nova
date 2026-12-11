// Local ladder and lift physics, against small generated columns. No graphics, sessions or sockets.
#include "cube/AirWays.h"
#include "cube/World.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <memory>
using namespace cube;
using namespace airways;
static void check(bool ok,const char *what){if(!ok){std::fprintf(stderr,"Failed: %s\n",what);std::exit(1);}}
static void column(Zone &z,int x,int y,int top) {
    auto &f=z.m_fields[(y%256)*256+x%256];f.m_baseZ=0;f.m_groundZ=top;f.resize(top+1,0);
    for(int i=0;i<=top;++i)f.m_blocks[i]=Block({70,84,69},BlockRock);
}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;
    w.m_hasMarketWard=w.m_livingGeography=true;w.m_marketTerritories=7;
    w.m_regions[0][0]=new Region;
    auto *z=new Zone;z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
    for(int x=27;x<=38;++x)for(int y=27;y<=38;++y)column(*z,x,y,x<=31?11:2);
    z->m_airWays={Ladder,32,32,3,0,0,12,1,0,17};
    auto *who=new Creature(17);w.m_localPlayer=who;w.m_creatures[17]=who;
    auto &e=who->m_entityData;e.appearance.size={.8f,.8f,2.f};e.position={31.52f,32.5f,13.f};
    e.hp=10;e.flags=1u<<CreatureFlagOnGround;e.currentAbility=AbilityNone;Vec3 v(0,0,0);clearRide();
    check(!topRung(w,*who,Vec3(-1,0,0),false),"passing without facing the drop");
    check(topRung(w,*who,Vec3(1,0,0),false) && ride().kind==None && e.position[0].raw==Fixed(31.52f).raw,"prompt does not move player");
    column(*z,32,32,14);check(!topRung(w,*who,Vec3(1,0,0),true),"blocked landing refuses");
    column(*z,32,32,2);check(topRung(w,*who,Vec3(1,0,0),true) && ride().kind==Ladder,"deliberate upper attachment");
    intent().down=true;carry(w,*who,v,16);check(v[2]<-3.f && ride().kind==Ladder,"down the rungs");
    intent().down=false;intent().jump=true;carry(w,*who,v,16);check(ride().kind==None && v[2]>0,"release away from wall");
    clearRide();check(!intent().jump && !ride().lifted,"world change clears input and ride");
    e.position={32.5f,32.5f,4.f};e.flags=1u<<CreatureFlagOnGround;e.acceleration={-1,0,0};
    carry(w,*who,v,16);check(ride().kind==Ladder,"ordinary bottom approach");
    clearRide();z->m_airWays={Lift,33,33,3,0,0,18,1,0,0};
    auto lift=way(z->m_airWays,0);float h=0,s=0,wait=0;
    w.m_time=6000*24;w.m_day=0;
    check(liftPhase(w,lift,h,s,&wait)==0 && h==3.f && std::abs(wait-500.f)<1.f,"pre-departure pawl");
    w.m_time=7200*24;check(liftPhase(w,lift,h,s,&wait)==1 && h>3 && s>0 && wait==0,"rise after latch");
    w.m_time=0;v={0,0,0};e.position={33.8f,34.5f,4.f};e.appearance.size={1.2f,1.1f,2.f};
    column(*z,34,34,4);carry(w,*who,v,16);check(!ride().lifted,"blocked shoulder cannot be carried into stone");
    column(*z,34,34,2);carry(w,*who,v,16);check(ride().lifted,"open slab carries rider");
    w.m_localPlayer=nullptr;clearRide();
    std::puts("PASS deliberate upper and lower rung attachment, facing, solid landing, jump release, world reset, lift timing and shoulder clearance.");
    return 0;
}
