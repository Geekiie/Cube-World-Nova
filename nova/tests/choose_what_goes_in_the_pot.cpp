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
    w->setBlock(256,61,21,Block({75,89,68},BlockGrass),east);
    auto second=herb;second.item.id=MaterialItemHeartflower;second.position[1]+=Fixed(.6f);second.spawnKey=109;east->m_items.push_back(second);
    auto options=campOptions(*w,pot,guest);check(options.size()==2 && options[0].item.id==MaterialItemPumpkin && options[1].key!=options[0].key,"two separate offerings");
    Interaction use;use.type=InteractionUseObject;use.position={0,0,k};use.homeRevision=campRevision(pot)|ExactCampOffer;use.homeOwner[0]=7;
    use.item=options[1].item;use.pickupKey=options[1].key;ServerUpdates out;std::set<Zone*> changed;
    std::swap(east->m_items[0],east->m_items[1]);east->m_items[0].spawnKey++;operateCamp(*w,guest,use,out,changed);
    check(changed.empty() && east->m_items.size()==2,"identical replacement refused");
    east->m_items[0].spawnKey--;operateCamp(*w,guest,use,out,changed);
    check(east->m_items.size()==2 && east->m_items.front().item.id==MaterialItemPumpkin && campTea(east->m_items.back().item),"selected herb after pile reordered");
    std::puts("PASS: every eligible ingredient shown, stale replacement refused, reordered exact herb brewed and pumpkin preserved.");
}
