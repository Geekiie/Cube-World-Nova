#include "cube/InnRegister.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace inn=cube::wollay::inns;
static void check(bool ok,const char *why) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}
}
int main() {
    auto owner=std::make_unique<World>(nullptr,false);auto &w=*owner;
    w.m_day=10;w.m_time=18*3600000;wollay::townRevision()=7;
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    const auto town=wollay::townPlan(14,100,100,180,true);
    auto &rec=w.m_regions[0][0]->m_records[0];rec.seed=14;rec.center={100,100};rec.radius=180;rec.kind=Region::Record::SceneryCity;
    for(int i=0;i<inn::Rooms;++i) {
        const auto tile=inn::at(inn::rooms[i].bedX,8);
        Zone::Object o;o.type=StaticObjectBed;o.unused38=inn::BedTag|(i+1);o.occupantId=0;
        o.position={Fixed(wollay::wardX(town,tile))+.5f,Fixed(wollay::wardY(town,tile))+.5f,20};
        z->m_objects.push_back(o);
    }
    Creature a(31),b(32),c(33),d(34),e(35),keeper(36);
    for(auto p:{&a,&b,&c,&d,&e,&keeper}) {
        w.m_creatures[p->m_id]=p;p->m_legacySeal[0]=static_cast<unsigned char>(p->m_id);
        p->m_entityData.hp=10;p->m_entityData.hostilityType=HostilityPlayer;
        p->m_entityData.position={100,101,10};p->m_entityData.appearance.size={1,1,2};
    }
    keeper.m_entityData.hostilityType=HostilityFriendlyNpc;
    keeper.m_entityData.questZone={100,100,0x57440000|(wollay::AtInn<<8)|wollay::Keeper};
    w.m_fieldTravelers={a.m_id,b.m_id};
    inn::Night n{8,1,100,100,10,11,inn::fee(town),0};
    check(w.m_database.open("inn.db"),"scratch world");
    auto reserve=[&](Creature &p,const inn::Night &night) {
        ServerUpdates out;auto m=inn::bookingAction(night);std::memcpy(m.homeOwner,p.m_legacySeal.data(),16);
        inn::request(w,p,m,out);check(out.scarPassages.size()==1,"keeper replied once");
        const auto r=out.scarPassages.front();
        check(r.player==p.m_id && r.depth==night.number && r.discoveries==night.book,"own booking");
        return inn::Booking{night,r.layer,r.move};
    };
    auto first=reserve(a,n);auto second=reserve(b,n);
    check(first.room==1 && second.room==2 && first.answer==inn::Booked,"separate paid rooms even while empty");
    check(inn::admitted(w,a,z->m_objects[0]) && !inn::admitted(w,b,z->m_objects[0]),"personal door");
    auto wrong=z->m_objects[0];wrong.position[2]+=12;check(!inn::admitted(w,a,wrong),"another floor");
    w.m_database.close();check(w.m_database.open("inn.db"),"cold world");a.m_entityData.position={210,210,10};
    check(reserve(a,n).room==1,"replayed receipt away from desk");a.m_entityData.position={100,101,10};
    auto newer=n;++newer.number;check(reserve(a,newer).answer==inn::PreviousRoom,"second deposit returned on same room");
    auto legacy=n;legacy.fee=0;legacy.preferred=1;
    check(reserve(c,legacy).room==3,"old paid slip exchanged when old room in use");
    check(reserve(d,n).room==4 && reserve(e,n).answer==inn::Full,"full inn returns fare");
    auto other=n;other.x=400;other.number=4;check(reserve(e,other).answer==inn::ReturnedFare,"another town");
    a.m_entityData.currentAbility=b.m_entityData.currentAbility=AbilitySleep;
    a.m_entityData.position=z->m_objects[0].position;b.m_entityData.position=z->m_objects[1].position;
    z->m_objects[0].occupantId=a.m_id;check(!inn::allSettled(w),"sleep pose alone cannot skip a friend's afternoon");
    z->m_objects[1].occupantId=b.m_id;check(inn::allSettled(w),"both travelers in real beds");
    b.m_entityData.currentAbility=AbilityNone;check(!inn::allSettled(w),"friend rose from bed");
    w.m_fieldTravelers={a.m_id};check(inn::allSettled(w),"solo rest");
    w.m_day=11;w.m_time=10*3600000;check(!inn::admitted(w,a,z->m_objects[0]),"ten o'clock checkout");
    z->m_objects[0].occupantId=z->m_objects[1].occupantId=0;
    auto tonight=n;tonight.day=11;tonight.checkout=12;tonight.number=2;
    auto next=reserve(e,tonight);check(next.room==1 && next.answer==inn::Booked,"tomorrow's guest");
    w.m_creatures.clear();
    std::puts("PASS: actual keeper and four beds, concurrent guests, older paid slip, cold receipts, personal admission, full-house refund, checkout and group rest.");
}
