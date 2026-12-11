#include "WollayResidents.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;
    w.m_regions[0][0]=new Region;auto *zone=new Zone;w.m_regions[0][0]->m_zones[0][0]=zone;zone->m_position={0,0};
    check(w.m_database.open("ward.db"),"scratch ward");w.m_day=9;w.m_time=11*3600000;
    Creature guest(8),porter(9),lamp(10),guest2(11);
    auto visitor=[&](Creature &c){auto &e=c.m_entityData;e.hp=10;e.hostilityType=HostilityPlayer;
        e.appearance.size={1,1,2};e.position={31,32,6};c.m_legacySeal[0]=static_cast<unsigned char>(c.m_id);};
    auto worker=[&](Creature &c,int role,int x){auto &e=c.m_entityData;e.hp=10;e.hostilityType=HostilityFriendlyNpc;
        e.appearance.size={1,1,2};e.position={Fixed(x),32,6};e.spawnSlot={0,0,role};
        e.questZone={37,38,wollay::ResidentTag|role|(int(wollay::InDispute)<<8)};w.m_creatures[c.m_id]=&c;};
    visitor(guest);visitor(guest2);std::strcpy(guest.m_entityData.name,"Aster");std::strcpy(guest2.m_entityData.name,"Reed");
    worker(porter,wollay::PitPorter,32);worker(lamp,wollay::Lampwright,34);
    ServerUpdates out;
    auto offer=[&](Creature &who,Creature &artisan){
        Interaction a;a.type=InteractionTalk;a.position=artisan.m_entityData.spawnSlot;a.homeRevision=wollay::RepairSponsor;
        a.pickupKey=w.m_day;a.unused12a=short(wollay::wardRole(artisan));std::memcpy(a.homeOwner,who.m_legacySeal.data(),16);return a;
    };
    Interaction talk;talk.type=InteractionTalk;talk.position=porter.m_entityData.spawnSlot;
    wollay::settleWardDispute(w,guest,porter,out,talk);
    check(wollay::readDecision(w,37,38)==-1 && out.scarPassages.empty(),"reading both cases changes no shift");
    auto note=offer(guest,porter);auto wrong=note;wrong.homeOwner[0]=88;
    wollay::settleWardDispute(w,guest,porter,out,wrong);check(out.scarPassages.empty(),"unrelated signer");
    w.m_creatures.erase(lamp.m_id);wollay::settleWardDispute(w,guest,porter,out,note);
    check(out.scarPassages.back().move==2 && wollay::readDecision(w,37,38)==-1,"both workers present");
    w.m_creatures[lamp.m_id]=&lamp;wollay::settleWardDispute(w,guest,porter,out,note);
    check(out.scarPassages.back().move==1 && wollay::readDecision(w,37,38)==wollay::PitPorter,"named axle order");
    auto second=offer(guest2,lamp);wollay::settleWardDispute(w,guest2,lamp,out,second);
    wollay::RepairNote named;
    check(out.scarPassages.back().move==0 && wollay::repairNote(w,wollay::disputeKey(37,38)+"/sponsor",named) &&
          std::strcmp(named.name,"Aster")==0 && named.role==wollay::PitPorter,"first sponsor holds");
    ++w.m_day;worker(porter,wollay::PitPorter,32);worker(lamp,wollay::Lampwright,34);
    wollay::settleWardDispute(w,guest,porter,out,note);check(wollay::readDecision(w,37,38)==-1,"old day");
    auto today=offer(guest2,lamp);wollay::settleWardDispute(w,guest2,lamp,out,today);
    check(wollay::readDecision(w,37,38)==wollay::Lampwright,"the following shift can choose the lamp");
    ++w.m_day;worker(porter,wollay::PitPorter,32);worker(lamp,wollay::Lampwright,34);
    const auto key=wollay::disputeKey(37,38);check(w.m_database.write(key,"?",1),"damaged fixture");
    auto next=offer(guest,porter);wollay::settleWardDispute(w,guest,porter,out,next);
    BytesIO prior;check(out.scarPassages.back().move==-1 && w.m_database.read(key,prior) && prior.size()==1,"unreadable order preserved");
    w.m_creatures.clear();w.m_database.close();
    std::puts("PASS: ordinary talk, both repair workers, personal pledge, two visitors, stale shift, later lamp work and preserved older records.");
}
