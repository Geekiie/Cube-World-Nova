#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/WeaponSpirits.h"
#include "cube/TravelerIdentity.h"
#include "cube/CreatureIds.h"
#include "cube/BytesIO.h"
#include "sqlite3.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
static void sql(const char *cmd){sqlite3 *db=nullptr;check(sqlite3_open("fallen.db",&db)==SQLITE_OK,"db");check(sqlite3_exec(db,cmd,nullptr,nullptr,nullptr)==SQLITE_OK,"trigger");sqlite3_close(db);}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_day=10;w->m_name="Stone bank";check(w->m_database.open("fallen.db"),"open");
    auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;z->m_position={0,0};r->m_zones[0][0]=z;
    Creature p(32),foe(46);p.m_entityData.appearance.size=foe.m_entityData.appearance.size={1,1,1};
    p.m_entityData.position={64.5f,64.5f,25.5f};foe.m_entityData.position={260.5f,64.5f,40.5f};
    p.m_entityData.hostilityType=HostilityPlayer;p.m_legacySeal[0]=32;strcpy_s(p.m_entityData.name,"Tamsin");
    w->setBlock(64,64,24,solidCube,z);std::set<Zone*> changed;auto find=[&](){spirits::bestow(*w,foe,&p,spirits::SourceTitan,&changed);};
    sql("CREATE TRIGGER fail_find BEFORE INSERT ON blobs WHEN NEW.key LIKE 'nova/weapon-spirit/found/%' BEGIN SELECT RAISE(ABORT,'find'); END");
    find();check(z->m_items.empty() && changed.empty(),"failed date rolls back item");sql("DROP TRIGGER fail_find");find();
    check(z->m_items.size()==1 && z->m_items.back().reservedId==32 && z->m_items.back().position==plasma::Vector<3,Fixed>(64.5f,64.5f,25)
       && spirits::kindred(z->m_items.back().item),"reserved weapon on slayer's real footing");
    w->m_database.close();check(w->m_database.open("fallen.db"),"cold reopen");w->m_day=12;find();check(z->m_items.size()==1,"saved finding date");
    w->m_day=13;auto *other=new Zone;other->m_position={1,0};r->m_zones[1][0]=other;w->setBlock(260,64,39,solidCube,other);find();
    check(other->m_items.size()==1 && other->m_items.back().position==plasma::Vector<3,Fixed>(260.5f,64.5f,40),"real body on return");
    w->m_day=16;spirits::bestow(*w,foe,&p,spirits::SourceTitan,nullptr);check(other->m_items.size()==2,"no subscriber set needed");
    std::puts("PASS: reserved kindred weapon, absent far zone, actual corpse footing, failed date rollback, cold cooldown, third day, optional subscribers.");
}
