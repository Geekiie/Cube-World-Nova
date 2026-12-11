#include "cube/World.h"
#include "cube/Behavior.h"
#include "cube/ServerUpdates.h"
#include "cube/CaravanEscort.h"
#include "cube/CreatureIds.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool ok,const char *name){if(!ok){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);World &w=*heap;
    w.m_livingGeography=true;w.m_marketTerritories=7;check(w.m_database.open("walk.db"),"scratch world");
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    for(int x=39;x<140;++x)for(int y=37;y<=47;++y) {
        auto &f=z->m_fields[y*256+x];f.m_baseZ=f.m_groundZ=6;f.resize(1,0);f.m_blocks[0]=Block({111,89,57},BlockRoad);
    }
    auto actor=[&](long long id,int role,int x){
        auto *c=new Creature(id);c->reset();auto &e=c->m_entityData;
        e.hp=10;e.hostilityType=role;e.position={Fixed(x)+.5f,Fixed(42.5f),Fixed(8.6f)};
        e.appearance.size={1,1,2};w.m_creatures[id]=c;return c;
    };
    const long long actualId=0x52530123456789ll;
    auto *d=actor(actualId,HostilityFriendlyNpc,43),*a=actor(19,HostilityPlayer,44),*b=actor(20,HostilityPlayer,45);
    auto &e=d->m_entityData;
    e.questZone[2]=roadstory::tag(roadstory::Survivor,roadstory::Waiting,true,8);
    d->m_behavior=roadstory::droverWay();ServerUpdates out;
    for(int i=0;i<11;++i)d->m_behavior->Update(d,&w,400,&out);
    check(roadstory::stateOf(e.questZone[2])==roadstory::Waiting,"pausing at the wreck never accepts an escort");
    Interaction ask;ask.type=InteractionTalk;ask.homeRevision=roadstory::EscortOffer;
    ask.position={int(actualId),int(actualId>>32),e.questZone[2]};
    a->m_entityData.position[0]=90;check(!roadstory::acceptWalk(w,*a,ask),"out of reach");
    a->m_entityData.position[0]=44;check(roadstory::acceptWalk(w,*a,ask),"one willing guide");
    check(!roadstory::acceptWalk(w,*b,ask) && roadstory::stateOf(e.questZone[2])==roadstory::Following,"second offer leaves guide alone");
    a->m_entityData.hp=0;d->m_behavior->Update(d,&w,400,&out);
    check(roadstory::stateOf(e.questZone[2])==roadstory::Stayed && !roadstory::acceptWalk(w,*b,ask),"old offer expires when guide falls");
    ask.position[2]=e.questZone[2];check(roadstory::acceptWalk(w,*b,ask),"fresh invitation on the verge");
    b->m_entityData.position[0]=117;const auto feet=e.position;
    d->m_behavior->Update(d,&w,400,&out);check(e.position==feet,"walking does not blink to the guide");
    b->m_entityData.hp=0;d->m_behavior->Update(d,&w,400,&out);
    e.questZone[2]=roadstory::tag(roadstory::Survivor,roadstory::Waiting,true,0);ask.position[2]=e.questZone[2];
    a->m_entityData.hp=10;check(!roadstory::acceptWalk(w,*a,ask),"a drover waiting for their wagon may decline");
    e.questZone[2]=roadstory::tag(roadstory::Survivor,roadstory::Stayed,true,8);ask.position[2]=e.questZone[2];
    a->m_entityData.name[0]='A';a->m_entityData.name[1]=0;
    check(roadstory::acceptWalk(w,*a,ask),"take the road together again");
    auto &city=w.m_regions[0][0]->m_records[0];city.kind=Region::Record::SceneryCity;city.center={43,42};city.radius=12;
    a->m_entityData.position[0]=100;d->m_behavior->Update(d,&w,400,&out);
    check(roadstory::stateOf(e.questZone[2])==roadstory::Following && z->m_items.empty(),"no payment across the district");
    a->m_entityData.position[0]=44;d->m_behavior->Update(d,&w,400,&out);
    check(roadstory::stateOf(e.questZone[2])==roadstory::Arrived && !z->m_items.empty(),"both reach town");
    auto count=z->m_items.size();for(const auto &piece:z->m_items)check(piece.reservedId==a->m_id,"pay belongs to actual guide");
    d->m_behavior->Update(d,&w,400,&out);check(z->m_items.size()==count,"one purse at the wall");
    std::puts("PASS: roadside pause, invitation, exact guide, contention, separation, reunion, real walking and one purse.");

    return 0;
}
