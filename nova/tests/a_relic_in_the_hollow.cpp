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
    ScarLedger ledger;ledger.active=25;ledger.deepest=25;ledger.anchor=20;ServerUpdates out;const auto crown=crownPlan(23,true);
    auto rest=[&](Creature &c){Interaction use;memcpy(use.homeOwner,c.m_legacySeal.data(),16);use.homeRevision=deep::StationMark+deep::RestHere;
        use.pickupKey=deep::stationStamp(25,deep::RestHere,0);abyssStation(*w,*z,c,use,out,cache,ScarStation::Shrine,25,ledger,crown);};
    auto *s=deep::session(*w,p);check(s!=nullptr,"traveler");s->book.weight=350;
    sql("CREATE TRIGGER sealed BEFORE INSERT ON blobs WHEN NEW.key LIKE 'nova/living-world/abyss/v1/%' BEGIN SELECT RAISE(ABORT,'hold'); END");
    rest(p);check(z->m_items.empty() && out.items.empty() && s->book.weight==350 && !s->book.relics &&
        out.scarPassages.back().move==3,"failed rest keeps weight, relic and checkpoint intact");
    sql("DROP TRIGGER sealed");z->m_scarBasin=25;z->m_scarGate=1;rest(p);check(z->m_items.empty(),"keeper seals shrine");
    z->m_scarGate=2;rest(p);check(z->m_items.size()==1 && deep::relicLayer(z->m_items[0].item)==1 &&
        z->m_items[0].reservedId==p.m_id && z->m_items[0].dropDay<0 && z->m_items[0].item.level==27,"real layer relic");
    check(s->book.weight==deep::residual(1) && s->book.rests==1 && s->book.lastShrine==25 && p.m_entityData.hp==p.maxHP(),"whole rest");
    ledger.anchor=25;rest(p);check(z->m_items.size()==1 && s->book.rests==1,"return when rested");
    p.m_entityData.hp=1;rest(p);check(z->m_items.size()==1 && s->book.rests==2 && p.m_entityData.hp==p.maxHP(),"later healing");
    rest(v);check(z->m_items.size()==2 && z->m_items.back().reservedId==v.m_id && out.pickedUpItems.empty(),"another traveler earns their own");
    deep::forget(*w);check(deep::session(*w,p)->book.relics==2,"receipt survives return");
    BytesIO saved;check(w->m_database.read("zone0_0",saved),"persisted floor");auto cold=std::make_unique<Zone>();w->m_day+=180;
    Serializer(&saved).loadZone(w.get(),cold.get());check(cold->m_items.size()==2,"both offerings still there");
    std::puts("PASS: keeper, rollback, lasting layer relic, later healing, another recipient and cold storage.");
}
