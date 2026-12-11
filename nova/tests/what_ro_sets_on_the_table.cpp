#include "WollayLocal.cpp"
#include "sqlite3.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;namespace alder=cube::local;
static void check(bool yes,const char *s){if(!yes){std::fprintf(stderr,"Failed: %s\n",s);std::exit(1);}}
static void sql(const char *cmd){sqlite3 *db=nullptr;check(sqlite3_open("broth.db",&db)==SQLITE_OK,"second db");check(sqlite3_exec(db,cmd,nullptr,nullptr,nullptr)==SQLITE_OK,"trigger");sqlite3_close(db);}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_name="Ro's kitchen";w.m_livingGeography=true;w.m_day=15;check(w.m_database.open("broth.db"),"db");
    w.m_regions[0][0]=new Region;auto *left=new Zone,*right=new Zone;left->m_position={0,0};right->m_position={1,0};w.m_regions[0][0]->m_zones[0][0]=left;w.m_regions[0][0]->m_zones[1][0]=right;
    Creature p(48);p.m_entityData.position={255.5f,70.5f,18.5f};p.m_entityData.appearance.size={1,1,1};strcpy_s(p.m_entityData.name,"Fern");
    w.setBlock(255,70,17,solidCube,left);const alder::Point counter{255.5f,70.5f,18};
    auto drop=[&](Zone &z,int id,float x){Zone::ZoneItem d;d.item.category=ItemCategoryMaterial;d.item.id=id;d.rotation=0;d.dropDay=15;d.position={x,70.5f,18};z.m_items.push_back(d);};
    drop(*left,MaterialItemMushroom,254.5f);drop(*right,MaterialItemWaterFlask,257.5f);drop(*left,MaterialItemMushroom,255.4f);
    left->m_items.back().hiddenTimeRemaining=30;drop(*left,MaterialItemWaterFlask,255.8f);left->m_items.back().item.modifier=99;
    w.setBlock(256,70,18,solidCube,right);auto f=alder::offerings(w,p,counter);check(f.mushroom.zone==left && f.mushroom.slot==0 && !f.water.zone,"obstructed, hidden, altered stock");
    w.setBlock(256,70,18,Block({0,0,0},BlockAir),right);f=alder::offerings(w,p,counter);check(f.water.zone==right,"flask across seam");
    alder::Memory old,next;next.bits=alder::Recipe|alder::Cooked;ServerUpdates out;
    const std::string who="test/visitor";auto serve=[&]{return alder::resolve(w,p,who,old,next,alder::Dinner,f,p.m_id,out);};
    sql("CREATE TRIGGER fail_meal BEFORE INSERT ON blobs WHEN NEW.key='test/visitor' BEGIN SELECT RAISE(ABORT,'meal'); END");
    check(!serve() && left->m_items.size()==3 && right->m_items.size()==1 && !left->m_modified && !right->m_modified && out.items.empty(),"both sides restored");
    sql("DROP TRIGGER fail_meal");check(serve() && left->m_items.size()==3 && right->m_items.empty() && out.items.size()==2,"one meal and two updated zones");
    const auto meal=left->m_items.back();check(alder::itemName(meal.item)==std::wstring(L"Alder spring broth") && meal.reservedId==48 && int(meal.position[2])==18,"served at traveler's footing");
    w.m_database.close();check(w.m_database.open("broth.db"),"cold");BytesIO b;bool found=false;check(w.m_database.readOptional("zone0_0",b,found) && found,"meal receipt");
    auto cold=std::make_unique<Zone>();cold->m_position={0,0};Serializer(&b).loadZone(&w,cold.get());check(cold->m_items.size()==3 && cold->m_items.back().item==meal.item,"originally clean zone kept meal");
    std::puts("PASS: real reachable stock, hidden and special ingredients ignored, across-zone service, rollback on ledger failure, physical reserved serving and cold return.");
}
