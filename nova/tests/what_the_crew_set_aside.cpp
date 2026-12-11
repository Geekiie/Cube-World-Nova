#include "WollayScar.cpp"
#include "cube/Serializer.h"
#include "sqlite3.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;using namespace cube::wollay;namespace deep=cube::wollay::abyss;
static void check(bool b,const char *s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
static void sql(const char *command){sqlite3 *db{};check(sqlite3_open("crew.db",&db)==SQLITE_OK,"scratch database");
    check(sqlite3_exec(db,command,nullptr,nullptr,nullptr)==SQLITE_OK,"fixture trigger");sqlite3_close(db);}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="The crews";w->m_livingGeography=true;w->m_marketTerritories=7;
    check(w->m_database.open("crew.db"),"storage");auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;z->m_position={0,0};
    for(int x=35;x<=47;++x)for(int y=36;y<=46;++y)w->setBlock(x,y,20,solidCube,z);
    Zone::Object cache;cache.position={41,41,21};cache.type=StaticObjectChest;cache.size={1,1,1};
    Creature p(23),v(24);for(auto *c:{&p,&v}){c->m_legacySeal[0]=static_cast<unsigned char>(c->m_id);c->m_entityData.position={40,41,21};
        c->m_entityData.hp=32;c->m_entityData.level=27;strcpy_s(c->m_entityData.name,c==&p?"Fen":"Birch");}
    Item full;full.category=ItemCategoryConsumable;full.id=ConsumableGlowcapBroth;full.level=27;
    p.m_inventory.m_cursor=Inventory::unpack(full);p.m_inventory.m_cursor.quantity=10000;
    check(!p.canTakeItem(full),"full broth stack refuses another pickup");
    ScarLedger ledger;ledger.active=25;ServerUpdates out;const auto crown=crownPlan(23,true);
    auto take=[&](Creature &c,int choice,int stock){Interaction use;memcpy(use.homeOwner,c.m_legacySeal.data(),16);use.homeRevision=deep::StationMark+choice;
        use.pickupKey=deep::stationStamp(25,choice,stock);abyssStation(*w,*z,c,use,out,cache,ScarStation::Cache,25,ledger,crown);};
    sql("CREATE TRIGGER stuck BEFORE INSERT ON blobs WHEN NEW.key LIKE 'nova/living-world/abyss/cache/%' BEGIN SELECT RAISE(ABORT,'hold'); END");
    take(p,deep::PackStores,7);check(z->m_items.empty() && out.items.empty() && out.scarPassages.back().move==3,"failed ledger save rolls back all supplies");
    sql("DROP TRIGGER stuck");take(p,deep::TakeBroth,7);check(z->m_items.size()==1 && z->m_items.back().item.id==ConsumableGlowcapBroth &&
        z->m_items.back().reservedId==p.m_id && z->m_items.back().dropDay<0 && !out.items.empty(),"real broth and initial reservation");
    take(p,deep::PackStores,7);check(z->m_items.size()==1,"old choice");take(p,deep::PackStores,3);
    check(z->m_items.size()==4 && z->m_items.back().item.id==ConsumableLifePotion && z->m_items.back().item.level==27,"three real draughts");
    take(p,deep::PackStores,7);check(z->m_items.size()==4,"already empty");take(v,deep::TakeDraught,7);
    check(z->m_items.size()==5 && z->m_items.back().reservedId==v.m_id && out.pickedUpItems.empty(),"guest has a personal share");
    BytesIO saved;check(w->m_database.read("zone0_0",saved),"saved landing");auto cold=std::make_unique<Zone>();w->m_day+=180;
    Serializer(&saved).loadZone(w.get(),cold.get());check(cold->m_items.size()==5,"uncollected provisions survive");
    std::puts("PASS: all-or-nothing provisions, stale selection, personal shares, ordinary pickups and winter storage.");
}
