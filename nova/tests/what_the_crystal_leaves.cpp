#include "EndlessTower.cpp"
#include "cube/Serializer.h"
#include "sqlite3.h"
#include <cstdlib>
#include <cstdio>
#include <memory>
using namespace cube;
namespace tower=cube::endless_tower;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
static void sql(const char *command){sqlite3 *db=nullptr;check(sqlite3_open("relic.db",&db)==SQLITE_OK,"second connection");
    check(sqlite3_exec(db,command,nullptr,nullptr,nullptr)==SQLITE_OK,"fixture SQL");sqlite3_close(db);}
int main(){
    auto h=std::make_unique<World>(nullptr,false);auto &w=*h;w.m_livingGeography=true;w.m_marketTerritories=7;w.m_name="Relic stair";
    check(w.m_database.open("relic.db"),"storage");
    int zx,zy;tower::floorZone(10,zx,zy);auto *region=new Region;w.m_regions[zx/64][zy/64]=region;
    auto *z=new Zone;region->m_zones[zx%64][zy%64]=z;z->m_position={zx,zy};
    const int ox=zx*256,oy=zy*256;
    for(int x=55;x<79;++x)for(int y=55;y<75;++y)w.setBlock(ox+x,oy+y,20,Block({116,96,83},BlockRock),z);
    Zone::Object altar;altar.type=StaticObjectRuneStone;altar.unused38=tower::StationMark|tower::Attune;
    altar.position={ox+64,oy+64,21};altar.size={1,1,2};z->m_objects.push_back(altar);
    auto *keeper=new Spawn;keeper->questZone={10,7,tower::KeeperTag};keeper->respawnTimeRemaining=7777;z->m_spawns.push_back(keeper);
    Creature host(67),visitor(68);
    for(auto *c:{&host,&visitor}){c->m_entityData.hostilityType=HostilityPlayer;c->m_entityData.hp=23;c->m_legacySeal[0]=(unsigned char)c->m_id;
        c->m_entityData.position=altar.position+tower::Point(2,0,1);strcpy_s(c->m_entityData.name,c==&host?"Wren":"Moss");}
    w.m_localPlayer=&host;ServerUpdates out;std::set<Zone *> changed;
    auto use=[&](Creature &c){Interaction i;i.type=InteractionUseObject;i.position={zx,zy,0};std::memcpy(i.homeOwner,c.m_legacySeal.data(),16);tower::operate(w,*z,c,i,out,&changed);};
    sql("CREATE TRIGGER reject_mark BEFORE INSERT ON blobs WHEN NEW.key LIKE 'nova/living-world/tower/v1/%' BEGIN SELECT RAISE(ABORT,'relic fixture'); END");
    use(host);check(z->m_items.empty() && changed.empty() && !tower::session(w,host)->book.relics,"partial save rolls back the item and mark");
    sql("DROP TRIGGER reject_mark");use(host);check(z->m_items.size()==1 && changed.count(z) && out.pickedUpItems.empty(),"physical pickup");
    const auto &first=z->m_items.front();check(first.reservedId==host.m_id && first.dropDay<0 && tower::relicName(first.item) &&
        tower::session(w,host)->book.relics==1,"named, lasting and reserved");
    use(host);check(z->m_items.size()==1,"second touch");
    use(visitor);check(z->m_items.size()==2 && z->m_items.back().reservedId==visitor.m_id,"visitor takes the same route");
    tower::forget(w);check(tower::session(w,visitor)->book.relics==1,"receipt after replay");
    BytesIO saved;check(w.m_database.read("zone"+std::to_string(zx)+"_"+std::to_string(zy),saved),"persisted floor");
    w.m_day+=180;auto cold=std::make_unique<Zone>();cold->m_position={zx,zy};Serializer(&saved).loadZone(&w,cold.get());
    check(cold->m_items.size()==2 && tower::relicName(cold->m_items[0].item),"both uncollected relics survive a season");
    w.m_localPlayer=nullptr;std::puts("PASS: guarded crystal, failed transaction, reserved pickup, guest, replay, personal record and two unclaimed relics after a season.");
}
