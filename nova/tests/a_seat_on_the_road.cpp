#include "cube/WagonTicket.h"
#include "cube/WagonLedger.h"
#include "cube/WorldBlocks.h"
#include <cstdlib>
#include <cstdio>
#include <memory>
using namespace cube;
namespace ticket=cube::wagon_ticket;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    auto h=std::make_unique<World>(nullptr,false);auto &w=*h;w.m_regions[0][0]=new Region;auto *z=new Zone;
    w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    const Block ground({81,106,66},BlockGrass),air({0,0,0},BlockAir);
    for(int x=50;x<78;++x)for(int y=53;y<77;++y)w.setBlock(x,y,10,ground,z);
    Creature p(88),foe(99);p.m_legacySeal[0]=88;p.m_entityData.hp=18;p.m_entityData.appearance.size={1,1,2};
    p.m_entityData.position={64,66,12};travelways::Ride r;r.state=travelways::Waiting;r.x=64.5;r.y=64.5;r.z=11;r.hx=1;r.hy=0;
    r.fromX=79;r.toY=180;r.salt=927;
    check(ticket::offered(w,p,r)==ticket::Board,"adjacent seat");
    int purse=100,fare=16;auto t=ticket::Ticket::issue(w,p,r,fare);
    check(t.current(w,p,r,fare) && purse==100 && fare==16,"being beside the seat never spends a fare");
    ++r.salt;check(!t.current(w,p,r,fare),"new booking");--r.salt;++p.m_legacySeal[0];check(!t.current(w,p,r,fare),"different traveler");--p.m_legacySeal[0];
    p.m_entityData.position[2]=19;check(ticket::offered(w,p,r)==ticket::None,"roof above wagon");
    p.m_entityData.position={64,67,12};for(int h=11;h<=17;++h)w.setBlock(64,65,h,solidCube,z);
    check(ticket::offered(w,p,r)==ticket::None,"wall beside bench");for(int h=11;h<=17;++h)w.setBlock(64,65,h,air,z);
    foe.m_entityData.hostilityType=HostilityEnemy;foe.m_entityData.hp=20;foe.m_entityData.position={67,64,12};w.m_creatures[foe.m_id]=&foe;
    check(ticket::offered(w,p,r)==ticket::None,"fight near cart");foe.m_entityData.position[2]=48;
    check(ticket::offered(w,p,r)==ticket::Board,"different floor");
    check(wagon_ledger::board(purse,fare,[]{return false;})==wagon_ledger::Charge::Unavailable && purse==100 && fare==16 && t.current(w,p,r,fare),"failed payment leaves quote intact");
    check(wagon_ledger::board(purse,fare,[]{return true;})==wagon_ledger::Charge::Paid && purse==84 && !fare && !t.current(w,p,r,fare),"one payment only");
    r.state=travelways::Riding;check(ticket::offered(w,p,r)==ticket::None,"not the passenger");
    p.m_entityData.flags|=travelways::WagonPassenger;p.m_entityData.currentAbility=AbilitySit;check(ticket::offered(w,p,r)==ticket::Alight,"seated passenger");
    r.state=travelways::Halted;p.m_entityData.flags=0;p.m_entityData.currentAbility=AbilityNone;int saves=0;
    check(ticket::offered(w,p,r)==ticket::Board && wagon_ledger::board(purse,fare,[&]{++saves;return true;})==wagon_ledger::Charge::Paid && !saves && purse==84,"paid seat on the same wagon");
    w.m_creatures.clear();std::puts("PASS: physical seat, unchanged fare on approach, withdrawal, personal quote, wall, height, nearby fight, failed spend, paid ride and reboarding.");
}
