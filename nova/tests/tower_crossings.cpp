// Standalone mechanics fixture. Run from a disposable directory prepared with a test database.
#include "EndlessTower.cpp"
#include "TravelWays.cpp"
#include "cube/Serializer.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace tower=cube::endless_tower;
namespace paths=cube::travelways;
static void check(bool ok,const char *what) {
    if(!ok) { std::fprintf(stderr,"FAIL %s\n",what); std::fflush(stderr); std::exit(1); }
}
int main() {
    std::set<int> halls;
    for(unsigned key: {3u,1549u,0x551fa21u}) {
        for(int floor=1;floor<=tower::Floors;++floor) {
            int x,y; tower::floorZone(floor,x,y);
            check(tower::floorOfZone(x,y)==floor,"atlas return");
            const auto f=tower::floorPlan(key,floor);
            halls.insert(f.kind);
            const int sx=f.top?-24:-52;
            check(tower::standing(f,sx,3)>=1,"leave stair grounded");
            if(f.guardian) check(tower::standing(f,40,-9)>=1,"crystal grounded");
        }
    }
    check(halls.size()==8,"six halls, round arena and summit");
    auto w=std::make_unique<World>(nullptr,false);
    check(w->m_database.open("tower-test.db"),"open scratch db");
    Creature climber(17); climber.m_legacySeal[0]=11;
    auto *s=tower::session(*w,climber); check(s && !s->book.highest,"fresh book");
    auto copy=s->book; copy.highest=copy.attuned=10; copy.relics=1;
    check(tower::keep(*w,climber,*s,copy),"keep checkpoint");
    copy.highest=142;
    check(!tower::keep(*w,climber,*s,copy) && s->book.highest==10,"failed write restores checkpoint");
    tower::sessions().clear();
    s=tower::session(*w,climber); check(s && s->book.attuned==10 && s->book.relics==1,"cold checkpoint");
    climber.m_legacySeal[0]=13;
    const auto key=tower::bookKey(climber.m_legacySeal.data());
    check(w->m_database.write(key,"xx",2) && !tower::session(*w,climber),"damaged book stays locked");
    BytesIO original;bool found=false;
    check(w->m_database.readOptional(key,original,found) && found && original.size()==2,"preserve damaged record");
    auto zone=std::make_unique<Zone>();
    check(!tower::guardianDown(*w,*zone),"missing guardian keeps seal");
    auto *spawn=new Spawn; spawn->questZone[2]=tower::KeeperTag; spawn->creatureId=723;
    spawn->respawnTimeRemaining=0;zone->m_spawns.push_back(spawn);
    check(!tower::guardianDown(*w,*zone),"pending guardian keeps seal");
    spawn->respawnTimeRemaining=30000;
    check(tower::guardianDown(*w,*zone),"defeated guardian releases seal");
    std::puts("PASS 3,000 tower floor plans, eight hall types, checkpoint save and rollback, cold return, corrupt book and three guardian states.");
    w->m_name="headless-crossings";
    auto *region=new Region;
    auto *bank=new Zone;
    w->m_regions[0][0]=region;region->m_zones[0][0]=bank;
    for(int x=58;x<=70;++x) for(int y=58;y<=70;++y) {
        auto &field=bank->m_fields[y*256+x];
        field.m_baseZ=2;field.resize(1,0);
        field.m_blocks[0]=Block(plasma::Vector<3,unsigned char>(60,70,80),BlockRock);
    }
    Item boat;boat.category=ItemCategorySpecial;boat.id=SpecialItemBoat;boat.level=1;
    paths::Point at(Fixed(64),Fixed(64),Fixed(3));
    ServerUpdates out;
    bool claimed=false;
    check(!paths::leaveGift(*w,"rejected-way",boat,at,0.f,nullptr,claimed,out),"injected claim fails");
    check(!claimed && !bank->m_modified && bank->m_items.empty() && out.items.empty(),"item rollback and quiet client");
    found=false;BytesIO missing;
    check(w->m_database.readOptional("zone0_0",missing,found) && !found,"zone write rolled back with claim");
    check(paths::leaveGift(*w,"mooring",boat,at,0.f,nullptr,claimed,out),"boat placed");
    check(claimed && bank->m_items.size()==1 && out.items.size()==1,"exactly one item announced");
    claimed=false;
    check(!paths::leaveGift(*w,"mooring",boat,at,0.f,nullptr,claimed,out) && claimed,"claimed after reopening");
    check(bank->m_items.size()==1 && out.items.size()==1,"no duplicate boat or packet");
    BytesIO bytes;
    check(w->m_database.readOptional("zone0_0",bytes,found) && found,"boat zone persisted");
    auto again=std::make_unique<Zone>();Serializer(&bytes).loadZone(w.get(),again.get());
    check(again->m_items.size()==1 && again->m_items[0].item.id==SpecialItemBoat,"physical boat reloaded");
    puts("PASS mooring item and claim persisted together, failed transaction restored zone and network, repeat visit issued no duplicate.");
    return 0;
}
