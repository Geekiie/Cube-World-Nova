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
    auto *offered=campMenuOffering(*w,*z,pot,guest);check(offered && offered->id==MaterialItemPumpkin,"offer across seam");
    Interaction use;use.type=InteractionUseObject;use.position={0,0,k};use.homeRevision=campRevision(pot);use.homeOwner[0]=7;
    use.pickupKey=CampMenuOffer;use.item=*offered;ServerUpdates out;std::set<Zone*> changed;
    sqlite3 *db=nullptr;check(sqlite3_open("range.db",&db)==SQLITE_OK,"ledger");
    auto sql=[&](const char *q){check(sqlite3_exec(db,q,nullptr,nullptr,nullptr)==SQLITE_OK,"scratch database rule");};
    sql("CREATE TRIGGER refuse_home BEFORE INSERT ON blobs WHEN NEW.key='zone0_0' BEGIN SELECT RAISE(ABORT,'wait'); END");
    operateCamp(*w,guest,use,out,changed);
    check(east->m_items.size()==1 && !east->m_modified && changed.empty() && !pot.occupantId,"both shores restored");
    sql("DROP TRIGGER refuse_home");operateCamp(*w,guest,use,out,changed);
    check(east->m_items.empty() && changed.count(east) && changed.count(z) && pot.occupantId==stew::Pumpkin,"neighbour and camp committed");
    sqlite3_close(db);std::puts("PASS: cross-border offer and traveller, cancelled camp save, ingredient restored and one successful retry.");
}
