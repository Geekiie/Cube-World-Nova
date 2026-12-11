#include "WollayResidents.cpp"
#include "sqlite3.h"
#include <memory>
#include <cstdlib>
#include <cstdio>
using namespace cube;
namespace farm=cube::wollay::farm;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
static void sql(const char *command) {sqlite3 *db=nullptr;check(sqlite3_open("counter.db",&db)==SQLITE_OK,"second connection");
    check(sqlite3_exec(db,command,nullptr,nullptr,nullptr)==SQLITE_OK,"fixture SQL");sqlite3_close(db);}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_livingGeography=true;w.m_name="Two markets";w.m_day=4;w.m_time=17*World::MillisecondsPerHour;
    check(w.m_database.open("counter.db"),"storage");w.m_regions[0][0]=new Region;auto *market=new Zone,*stall=new Zone;
    market->m_position={0,0};stall->m_position={1,0};auto &r=*w.m_regions[0][0];r.m_zones[0][0]=market;r.m_zones[1][0]=stall;
    farm::MarketPoint aisle{252,80,16},spot;Zone::Object o;o.type=StaticObjectCounter;o.position={259,80,16};o.rotation=0;o.size={4,1,1};
    stall->m_objects.push_back(o);
    check(farm::displaySlot(w,aisle,spot)==stall && int(spot[0])>255 && int(spot[1])==80,"counter across a zone seam");
    const Block air({0,0,0},BlockAir);for(int h=13;h<24;++h)for(int y=76;y<=84;++y)w.setBlock(254,y,h,solidCube,market);
    check(!farm::displaySlot(w,aisle,spot),"shop wall");for(int h=13;h<24;++h)for(int y=76;y<=84;++y)w.setBlock(254,y,h,air,market);
    ServerUpdates out;auto &cart=market->m_market.barrow;
    auto load=[&]{cart.leg=wollay::CartLeg::Unload;cart.produce=wollay::freight::produceCode(farm::CornCob);};
    auto unload=[&]{return wollay::freightTransfer(w,*market,out,aisle,wollay::CartLeg::Unload);};
    load();sql("CREATE TRIGGER fail_counter BEFORE INSERT ON blobs WHEN NEW.key='zone1_0' BEGIN SELECT RAISE(ABORT,'counter fixture'); END");
    check(!unload() && stall->m_items.empty() && cart.produce && cart.leg==wollay::CartLeg::Unload,"failed display save keeps cart loaded");
    sql("DROP TRIGGER fail_counter");check(unload() && stall->m_items.size()==1 && !cart.produce && market->m_items.empty(),"saved in owning zone");
    const auto &first=stall->m_items[0];check(!first.dropTime && first.item.id==farm::CornCob && first.dropDay==w.m_day &&
        std::abs(float(first.position[2])-16.f-furniture::top(o.type,4.f)-.04f)<.01f,"actual model surface at rest");
    load();check(unload(),"second place");load();check(unload(),"third place");load();
    check(!unload() && stall->m_items.size()==3 && cart.produce,"full counter retains load");
    stall->m_items.clear();stall->m_objects[0].rotation=1;
    check(farm::displaySlot(w,aisle,spot)==stall && int(spot[0])==259,"turned counter");
    auto old=Zone::ZoneItem{};old.item.category=ItemCategoryMaterial;old.item.id=farm::Melon;old.item.level=1;old.flags=1<<ZoneItemFlagFixed;
    old.position=spot;old.rotation=0;old.dropDay=4;old.dropTime=17*World::MillisecondsPerHour;stall->m_items.push_back(old);
    BytesIO data;Serializer(&data).saveZone(stall);auto cold=std::make_unique<Zone>();cold->m_position=stall->m_position;check(w.m_database.write("old-counter",data),"store old stand");BytesIO copy;bool found=false;check(w.m_database.readOptional("old-counter",copy,found) && found,"read old stand");Serializer(&copy).loadZone(&w,cold.get());
    check(cold->m_items.size()==1 && cold->m_items[0].dropTime==0,"old market display settles on load");
    std::puts("PASS: actual stall, wall, rotated countertop, distinct places, loaded delivery, cross-zone rollback, full counter and older afternoon produce.");
}
