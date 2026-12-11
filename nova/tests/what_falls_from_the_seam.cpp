#include "cube/OreMining.h"
#include "cube/Serializer.h"
#include "sqlite3.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool yes,const char *s){if(!yes){std::fprintf(stderr,"Failed: %s\n",s);std::exit(1);}}
static void sql(const char *command){sqlite3 *db=nullptr;check(sqlite3_open("ore.db",&db)==SQLITE_OK,"second db handle");
    check(sqlite3_exec(db,command,nullptr,nullptr,nullptr)==SQLITE_OK,"fixture SQL");sqlite3_close(db);}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_name="Two sides of the seam";w.m_day=13;
    w.m_livingGeography=true;w.m_marketTerritories=7;check(w.m_database.open("ore.db"),"db");
    w.m_regions[0][0]=new Region;auto *seam=new Zone,*landing=new Zone;seam->m_position={1,0};landing->m_position={0,0};
    w.m_regions[0][0]->m_zones[1][0]=seam;w.m_regions[0][0]->m_zones[0][0]=landing;
    Creature miner(41);std::strcpy(miner.m_entityData.name,"Flint");w.m_localPlayer=&miner;miner.m_entityData.hp=30;miner.m_entityData.appearance.size={1,1,2};
    constexpr int x=256,z=18;int y=60;while(!ore_mining::pieces(ore_blocks::Gold,x,y,z,&miner))++y;
    w.setBlock(254,y,z-1,solidCube,landing);miner.m_entityData.position={254.5f,Fixed(y)+.5f,19.f};
    w.setBlock(x,y,z,ore_blocks::block(ore_blocks::Gold,2),seam);ServerUpdates out;
    auto take=[&]{return ore_mining::breakOut(w,x,y,z,ore_blocks::Gold,miner,out);};
    sql("CREATE TRIGGER fail_landing BEFORE INSERT ON blobs WHEN NEW.key='zone0_0' BEGIN SELECT RAISE(ABORT,'ore fixture'); END");
    check(!take() && ore_blocks::kind(w.getBlock(x,y,z,seam))==ore_blocks::Gold && seam->m_blockChanges.empty() && landing->m_items.empty() &&
        out.items.empty() && out.blocks.empty(),"failed delivery preserves seam");
    sql("DROP TRIGGER fail_landing");check(take() && !take() && out.blocks.size()==1 && out.items.size()==1 && out.pickedUpItems.empty(),"once, physical release");
    check(landing->m_items.size()==1 && landing->m_items[0].item==ore_mining::piece(ore_blocks::Gold) && landing->m_items[0].reservedId==miner.m_id &&
        !landing->m_items[0].availableTo(123,"Guest") && !seam->m_blockChanges.empty(),"reserved gold and mined opening");
    w.m_database.close();check(w.m_database.open("ore.db"),"cold reopen");
    auto cold=[&](Zone *original,const char *key){BytesIO b;bool found=false;check(w.m_database.readOptional(key,b,found) && found,"zone receipt");
        auto loaded=std::make_unique<Zone>();loaded->m_position=original->m_position;Serializer(&b).loadZone(&w,loaded.get());return loaded;};
    auto rock=cold(seam,"zone1_0"),ore=cold(landing,"zone0_0");
    check(rock->m_blockChanges.size()==1 && !rock->m_blockChanges[0].block.isSolid() && ore->m_items.size()==1 &&
        ore->m_items[0].item.material==ItemMaterialGold,"cold vein and resource");
    w.m_localPlayer=nullptr;std::puts("PASS: failed second-zone write, reattempt, real reserved gold, no duplicate or automatic grant, cold terrain and pickup integration.");
}
