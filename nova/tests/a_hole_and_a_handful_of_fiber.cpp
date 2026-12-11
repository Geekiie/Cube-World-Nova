#include "cube/TackleMenu.h"
#include "cube/World.h"
#include "cube/FishingIce.h"
#include "cube/WorldBlocks.h"
#include "cube/Creature.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include "cube/Serializer.h"
#include "sqlite3.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
static void sql(const char *q){sqlite3 *db=nullptr;check(sqlite3_open("rig.db",&db)==SQLITE_OK,"open sql");
    check(sqlite3_exec(db,q,nullptr,nullptr,nullptr)==SQLITE_OK,"test rule");sqlite3_close(db);}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="Snow";w->m_hasMarketWard=true;w->m_day=4;check(w->m_database.open("rig.db"),"save");
    auto *r=new Region;w->m_regions[0][0]=r;auto *a=new Zone,*b=new Zone;r->m_zones[0][0]=a;r->m_zones[1][0]=b;a->m_position={0,0};b->m_position={1,0};
    const Block ice(angling::icePalette()[0],BlockSnow);w->setBlock(257,50,20,ice,b);w->setBlock(257,50,19,waterCube,b);
    Creature p(44);auto &e=p.m_entityData;e.hp=20;e.hostilityType=HostilityPlayer;e.appearance.size={.8f,.8f,1.6f};
    e.position={254.5f,50.5f,20.5f};e.equipment.special.category=ItemCategorySpecial;e.equipment.special.id=angling::ReedRod;
    Zone::ZoneItem piece;piece.item.category=ItemCategoryMaterial;piece.item.id=MaterialItemFiber;piece.item.level=2;piece.position={254,51,20};piece.dropDay=4;
    a->m_items.push_back(piece);a->m_modified=b->m_modified=false;
    Interaction action;action.type=InteractionFish;action.position={1000,0,0};action.homeRevision=tackle_menu::OnShore;action.unused12a=1+tackle_menu::Braid;action.pickupKey=angling::Pull;
    ServerUpdates out;std::set<Zone*> changed;sql("CREATE TRIGGER stall BEFORE INSERT ON blobs WHEN NEW.key='zone1_0' BEGIN SELECT RAISE(ABORT,'ice'); END");
    angling::input(*w,p,action,out,changed);check(!p.m_line.active && changed.empty() && out.blocks.empty() && out.particles.empty() &&
        a->m_items[0].item.level==2 && angling::fishingIce(w->getBlock(257,50,20,b)) && b->m_blockChanges.empty(),"failed ice and braid restored");
    sql("DROP TRIGGER stall");p.m_line.cooldown=0;angling::input(*w,p,action,out,changed);
    check(p.m_line.active && p.m_line.ice && p.m_line.braided && changed.size()==2 && out.blocks.size()==1 && !out.particles.empty() &&
        a->m_items[0].item.level==1 && w->getBlock(257,50,20,b).blockType()==BlockWater && b->m_blockChanges.size()==1,"both changes committed");
    w->m_database.close();check(w->m_database.open("rig.db"),"cold");BytesIO ba,bb;
    check(w->m_database.read("zone0_0",ba) && w->m_database.read("zone1_0",bb),"both durable zone rows");
    std::puts("PASS: rejected two-zone cast restored the supplies, ice, dirty state and effects; retry saved both zones and opened one hole.");
}
