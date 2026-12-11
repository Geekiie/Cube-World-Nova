#include "WollayPilgrims.cpp"
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace co=cube::country;
static void check(bool ok,const char *why) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}
}
int main() {
    auto owner=std::make_unique<World>(nullptr,false);auto &w=*owner;
    check(w.m_database.open("road.db"),"scratch road");
    w.m_regions[0][0]=new Region;
    auto first=new Zone;auto last=new Zone;
    w.m_regions[0][0]->m_zones[0][0]=first;w.m_regions[0][0]->m_zones[1][0]=last;
    first->m_position={0,0};last->m_position={1,0};
    auto r=std::make_shared<co::Road>();r->length=400;r->identity=0x4200000000010000ll;r->salt=1024;
    r->firstSeed=111;r->secondSeed=222;r->knots={{30,42,10,0},{230,42,10,200},{430,42,10,400}};
    w.setBlock(30,40,10,Block({100,90,80},BlockRoad),first);
    w.setBlock(430,44,10,Block({100,90,80},BlockRoad),last);
    w.m_day=12;w.m_time=8*co::Hour;
    Creature a(1),b(2),passer(3),captain(r->identity+co::RivalLead),pet(8),foe(9);
    for(auto *p:{&a,&b,&passer,&captain,&pet,&foe}) {
        auto &e=p->m_entityData;e.hp=100;e.position={30,42,12};e.appearance.size={1,1,2};
        e.hostilityType=HostilityPlayer;w.m_creatures[p->m_id]=p;
    }
    w.m_fieldTravelers={a.m_id,b.m_id,passer.m_id};
    a.m_legacySeal[0]=1;b.m_legacySeal[0]=2;passer.m_legacySeal[0]=3;
    captain.m_entityData.hostilityType=HostilityFriendlyNpc;captain.m_entityData.questZone[2]=co::Tag|co::RivalLead;
    captain.m_behavior=new co::LaneWalk(r,co::RivalLead,0);
    ServerUpdates out;
    auto talk=[&](Creature &p,int ask) {
        Interaction m;m.homeRevision=ask;
        m.position={int(captain.m_id),int(captain.m_id>>32),w.m_day};
        std::memcpy(m.homeOwner,p.m_legacySeal.data(),16);out.scarPassages.clear();
        co::companyTalk(w,p,m,out);check(out.scarPassages.size()==1,"personal response");
        const auto &e=out.scarPassages.back();check(e.player==p.m_id && e.anchor==captain.m_id,"speaker and listener");
        return e.move;
    };
    co::Standings old;old.entry[0].road=r->identity;old.entry[0].meets=4;old.entry[0].lastMeet=3;
    check(w.m_database.write(traveler::key("nova/rivals/v1/",a.m_legacySeal.data()),reinterpret_cast<const char*>(&old),sizeof(old)),"older history");
    check(talk(a,co::CompanyAsk)==co::Invitation && talk(passer,co::CompanyAsk)==co::Invitation,"offer both travelers");
    check(talk(a,co::CompanyAccept)==co::Started && talk(a,co::CompanyAccept)==co::AlreadyEntered &&
          talk(b,co::CompanyAccept)==co::Started,"two personal entries");
    w.m_countryBook.reset();check(talk(a,co::CompanyAsk)==co::AlreadyEntered,"race survives reconnection");
    auto record=[&](Creature &p){auto *h=co::history(w,p);return h->past.entry[co::page(*h,r->identity)];};
    check(record(a).meets==5 && record(b).meets==1,"personal old meetings");
    foe.m_entityData.hostilityType=HostilityEnemy;captain.m_opponentId=foe.m_id;foe.m_aggro[captain.m_id]=1;
    pet.m_entityData.hostilityType=HostilityPet;pet.m_entityData.ownerId=b.m_id;b.m_petId=pet.m_id;
    co::sharedFoe(w,a,foe);co::sharedFoe(w,pet,foe);co::sharedFoe(w,pet,foe);
    check(record(a).helped==1 && record(b).helped==1 && record(passer).helped==0,"actual helper, pet owner and bystander");
    captain.m_opponentId=0;out.scarPassages.clear();w.m_creatures.erase(captain.m_id);
    w.m_time=7*co::Hour;co::gateVisitors(w,*first,*r,out);check(out.scarPassages.empty(),"wrong gate");
    a.m_entityData.position={430,43,27};passer.m_entityData.position={430,43,12};
    co::gateVisitors(w,*last,*r,out);check(out.scarPassages.empty(),"high overhead and unsigned traveler");
    a.m_entityData.position={430,43,12};co::gateVisitors(w,*last,*r,out);co::gateVisitors(w,*last,*r,out);
    check(out.scarPassages.size()==1 && out.scarPassages.back().player==a.m_id && record(a).bested==1,"far gate with unloaded captain and repeat visit");
    b.m_entityData.position=a.m_entityData.position;w.m_time=16*co::Hour;
    co::gateVisitors(w,*last,*r,out);check(record(b).bested==0,"late rider");
    w.m_day=18;w.m_time=7*co::Hour;auto *walk=static_cast<co::LaneWalk*>(captain.m_behavior);walk->mile=400;
    captain.m_entityData.position=b.m_entityData.position;w.m_creatures[captain.m_id]=&captain;
    check(talk(b,co::CompanyAccept)==co::Started && out.scarPassages.back().deepest==111,"reverse itinerary");
    b.m_entityData.position={30,40,12};co::gateVisitors(w,*first,*r,out);check(record(b).bested==1,"other gate");
    w.m_countryBook.reset();w.m_database.close();check(w.m_database.open("another.db"),"second world");
    check(record(a).meets==0 && record(b).bested==0,"same seals in another world");
    const auto bad=traveler::key("nova/rivals/v1/",passer.m_legacySeal.data());check(w.m_database.write(bad,"x",1),"damaged history");
    check(!co::remember(w,passer,r->identity,co::Accept),"preserve damaged history");w.m_creatures.clear();
    std::puts("PASS: two racers, older personal histories, real helpers and pets, both gates, unloaded company, late arrivals, duplicates and a second world.");
}
