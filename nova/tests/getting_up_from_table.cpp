#include "cube/RestSeat.h"
#include "cube/FurnitureModels.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace seat=cube::rest_seat;
static void need(bool yes,const char *name){if(!yes){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_livingGeography=true;w.m_marketTerritories=7;
    Creature p(9),friendNear(10);auto &e=p.m_entityData;e.hostilityType=HostilityPlayer;e.appearance.size={1,1,2};e.hp=30;
    friendNear.m_entityData.hp=30;
    seat::Address first{2,3,4},other{2,3,5};
    Zone::Object o;o.type=StaticObjectStool;o.rotation=1;o.position={Fixed(50),Fixed(52),Fixed(21)};o.size={1,1,2};
    need(seat::free(o,p),"empty stool");o.occupantId=p.m_id;seat::settle(w,o,first,p);
    need(seat::staying(w,o,first,&p) && e.rotation[2]==270 && !seat::free(o,friendNear),"one seated traveler");
    e.currentAbility=AbilityNone;need(!seat::staying(w,o,first,&p),"standing stays standing");
    seat::settle(w,o,first,p);e.acceleration[0]=1;need(!seat::staying(w,o,first,&p),"movement releases");e.acceleration[0]=0;
    e.position[0]+=100;need(!seat::staying(w,o,first,&p) && int(e.position[0])==150,"teleport is never undone");
    e.position=o.position;p.m_seatRequest=first;p.m_seatRequestedAt=100;
    need(!seat::confirm(w,o,other,p,110) && seat::confirm(w,o,first,p,120) && !seat::confirm(w,o,first,p,130),"addressed confirmation once");
    p.m_seatRequest=other;p.m_seatRequestedAt=150;need(!seat::confirm(w,o,other,p,3200),"older packet");
    o.type=StaticObjectBed;seat::settle(w,o,other,p);need(!seat::staying(w,o,first,&p) && e.currentAbility==AbilitySleep,"one bed address");
    p.m_awakeMs=100;need(!seat::staying(w,o,other,&p),"woken keeper leaves bed");p.m_awakeMs=0;
    e.hp=0;need(!seat::staying(w,o,other,&p),"a bed cannot revive the dead");
    e.hp=30;e.stunTime=100;need(!seat::staying(w,o,other,&p),"stun interrupts rest");
    e.stunTime=0;o.type=StaticObjectTent;o.unused38=0;seat::settle(w,o,other,p);
    need(std::abs(float(e.position[2])-22.3f)<.02f,"tent floor height");
    o.unused38=42;need(!seat::usable(o),"tagged canvas belongs to the camp");
    std::puts("PASS: seat exclusivity, standing, movement and relocation before alignment, one-time co-op confirmation, awake keeper, adjacent beds, death, stun and tent height.");
}
