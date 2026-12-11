#include "WollayResidents.cpp"
#include "sqlite3.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace farm=cube::wollay::farm;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
static Zone::ZoneItem crop(int x,int id) {
    Zone::ZoneItem n;n.item.category=ItemCategoryMaterial;n.item.id=(unsigned char)id;n.item.level=1;
    n.flags=(1<<ZoneItemFlagGeneratedMaterial)|(1<<ZoneItemFlagVillageCrop);n.position={x,64,23};n.rotation=0;return n;
}
static void sql(const char *command) {sqlite3 *db=nullptr;check(sqlite3_open("fields.db",&db)==SQLITE_OK,"second connection");
    check(sqlite3_exec(db,command,nullptr,nullptr,nullptr)==SQLITE_OK,"storage simulation");sqlite3_close(db);}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_name="Garden";w.m_livingGeography=true;w.m_day=12;w.m_time=23*World::MillisecondsPerHour;
    check(w.m_database.open("fields.db"),"storage");w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    auto berry=crop(61,farm::Berries),pumpkin=crop(65,MaterialItemPumpkin);
    farm::harvest(berry,w);farm::harvest(pumpkin,w);check(berry.dropDay< -1 && berry.hiddenTimeRemaining<pumpkin.hiddenTimeRemaining,"different growing seasons");
    auto legacy=crop(72,farm::Carrot);legacy.hiddenTimeRemaining=420000;farm::advance(legacy,w,0);
    check(legacy.dropDay< -1 && legacy.hiddenTimeRemaining>=420000 && legacy.hiddenTimeRemaining<423000,"remaining time from older save");
    const int savedDay=pumpkin.dropDay;z->m_items={berry,pumpkin,legacy};z->m_modified=true;BytesIO bytes;Serializer(&bytes).saveZone(z);check(w.m_database.write("fixture-zone",bytes),"store snapshot");
    w.m_day=13;w.m_time=5*World::MillisecondsPerHour;auto cold=std::make_unique<Zone>();cold->m_position={0,0};
    BytesIO stored;bool found=false;check(w.m_database.readOptional("fixture-zone",stored,found) && found,"read snapshot");Serializer(&stored).loadZone(&w,cold.get());check(cold->m_items.size()==3 && !cold->m_items[0].hiddenTimeRemaining &&
        cold->m_items[1].hiddenTimeRemaining>0 && cold->m_items[1].dropDay==savedDay && !cold->m_items[2].hiddenTimeRemaining,"unloaded overnight while world advanced");
    const int early=cold->m_items[1].hiddenTimeRemaining;w.m_time+=2*World::MillisecondsPerHour;farm::advance(cold->m_items[1],w,0);
    check(cold->m_items[1].hiddenTimeRemaining<early,"world time during sleep");
    w.m_day+=150;farm::advance(cold->m_items[1],w,0);check(!cold->m_items[1].hiddenTimeRemaining && cold->m_items[1].dropDay==-1,"ready across seasons");
    auto ordinary=crop(77,farm::Melon);ordinary.flags=0;ordinary.hiddenTimeRemaining=99;farm::advance(ordinary,w,800);check(ordinary.hiddenTimeRemaining==99,"player's dropped melon");
    std::set<int> ripe;for(int x=60;x<76;++x)ripe.insert(farm::growingMinutes(crop(x,farm::Cabbage)));check(ripe.size()>4,"stagger within the rows");
    z->m_items={crop(66,MaterialItemPumpkin)};z->m_market.barrow.leg=wollay::CartLeg::Load;ServerUpdates out;
    sql("CREATE TRIGGER fail_field BEFORE INSERT ON blobs WHEN NEW.key='zone0_0' BEGIN SELECT RAISE(ABORT,'field fixture'); END");
    check(!wollay::freightTransfer(w,*z,out,{66,64,23},wollay::CartLeg::Load) && z->m_items[0].dropDay==-1 && !z->m_items[0].hiddenTimeRemaining && !z->m_market.barrow.produce,"cart transaction rollback");
    sql("DROP TRIGGER fail_field");check(wollay::freightTransfer(w,*z,out,{66,64,23},wollay::CartLeg::Load) &&
        z->m_market.barrow.produce && z->m_items[0].dropDay< -1 && z->m_items[0].hiddenTimeRemaining>0,"carter picks the same dated crop");
    std::puts("PASS: several crops and rows, written zone, unloaded night, clock advance, existing countdown, long absence, loose food, rejected cart and actual harvested load.");
}
