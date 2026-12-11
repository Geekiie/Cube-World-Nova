#include "TravelCamp.cpp"
#include "sqlite3.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
using P=plasma::Vector<3,Fixed>;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="Moonwake";w->m_livingGeography=true;
    check(w->m_database.open("range.db"),"world");
    auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;z->m_position={0,0};
    using namespace wollay;w->m_day=6;w->m_time=120000;w->m_marketTerritories=7;
    auto *east=new Zone;r->m_zones[1][0]=east;east->m_position={1,0};
    Camp camp;camp.owner[0]=7;camp.x=253;camp.y=64;for(int &h:camp.elevation)h=22;
    // Put the vessel on the last column of the western zone.
    std::vector<Camp> camps{camp};check(saveCamps(*w,*z,camps),"camp");prepareCamp(*w,*z);
    const int k=z->m_travelCampBase+Kettle;auto &pot=z->m_objects[k];check(int(pot.position[0])==255,"kettle at edge");
    Creature guest(7);guest.m_entityData.hp=20;guest.m_entityData.hostilityType=HostilityPlayer;guest.m_entityData.appearance.size={1,1,2};
    guest.m_entityData.position=pot.position+P(1.2f,1.f,1.f);guest.m_legacySeal[0]=7;
    Zone::ZoneItem herb;herb.dropDay=6;herb.item.category=ItemCategoryMaterial;herb.item.id=MaterialItemPumpkin;
    herb.position=pot.position+P(1.f,.2f,.15f);east->m_items.push_back(herb);
    herb.item.id=MaterialItemHeartflower;east->m_items[0]=herb;
    Interaction use;use.type=InteractionUseObject;use.position={0,0,k};use.homeRevision=campRevision(pot);use.homeOwner[0]=7;
    use.pickupKey=CampMenuOffer;use.item=herb.item;ServerUpdates out;std::set<Zone*> changed;
    operateCamp(*w,guest,use,out,changed);check(east->m_items.size()==1 && east->m_items[0].item.id==MaterialItemHeartflower && changed.empty(),"no dry surface");
    w->setBlock(256,61,21,Block({78,92,63},BlockGrass),east);
    const int px=int(guest.m_entityData.position[0]),py=int(guest.m_entityData.position[1]);
    w->setBlock(px,py,21,Block({78,92,63},BlockGrass),east);
    sqlite3 *db=nullptr;check(sqlite3_open("range.db",&db)==SQLITE_OK,"scratch ledger");
    auto sql=[&](const char *q){check(sqlite3_exec(db,q,nullptr,nullptr,nullptr)==SQLITE_OK,"scratch rule");};
    sql("CREATE TRIGGER refuse_landing BEFORE INSERT ON blobs WHEN NEW.key='zone1_0' BEGIN SELECT RAISE(ABORT,'wait'); END");
    operateCamp(*w,guest,use,out,changed);check(east->m_items.size()==1 && east->m_items[0].item.id==MaterialItemHeartflower && changed.empty(),"landing failure intact");
    sql("DROP TRIGGER refuse_landing");operateCamp(*w,guest,use,out,changed);
    check(east->m_items.size()==1 && campTea(east->m_items[0].item) && east->m_items[0].reservedId==guest.m_id &&
        int(east->m_items[0].position[0])/256==1 && z->m_items.empty() && changed.count(east),"real cup in guest's zone");
    sqlite3_close(db);std::puts("PASS: no dry surface, failed neighbouring write, one reserved cup by the traveller and one spent herb.");
}
