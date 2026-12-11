// Exercises host and client rules in memory. No networking or game entry point.
#include "cube/PartyDowned.h"
#include "cube/BuffPacket.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/Interaction.h"
#include "cube/Region.h"
#include "cube/ServerUpdates.h"
#include "cube/World.h"
#include "cube/Zone.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace cube;
namespace {
void check(bool ok,const char *message) {
    if(!ok){std::fprintf(stderr,"FAIL %s\n",message);std::exit(1);}
}
struct Clearing {
    std::unique_ptr<World> owner=std::make_unique<World>(nullptr,false);
    World &w=*owner;
    Zone *zone=new Zone;
    ServerUpdates out;
    Clearing() {
        auto *region=new Region;
        w.m_regions[0][0]=region;region->m_zones[0][0]=zone;
        for(int x=60;x<=75;++x)for(int y=60;y<=69;++y) {
            auto &f=zone->m_fields[y*256+x];f.m_baseZ=2;f.resize(1,0);
            f.m_blocks[0]=Block(plasma::Vector<3,unsigned char>(64,92,50),BlockGrass);
        }
    }
    Creature &traveler(int id,int x) {
        auto *c=new Creature(id);w.m_creatures[id]=c;
        auto &e=c->m_entityData;e.hostilityType=HostilityPlayer;e.hp=20;e.level=1;
        e.position={Fixed(x),Fixed(64),Fixed(4)};e.appearance.size={1,1,2};
        e.currentAbility=AbilityNone;
        return *c;
    }
    void hold(Creature &actor,Creature &patient,bool release=false) {
        Interaction a{};a.type=static_cast<InteractionType>(downed::ReviveHold);
        a.position={int(patient.m_id),0,release?1:0};
        downed::command(w,actor,a,out);
    }
    void tick(Creature &patient,int ms) {
        w.m_clock+=ms;downed::tick(w,patient,ms,out);
    }
    void tell(Creature &patient,int serial,downed::State state,long long helper=0) {
        BuffPacket p{};p.targetId=patient.m_id;p.sourceId=state;p.buff.type=downed::Signal;
        p.buff.strength=float(serial*1000+333);p.buff.timeRemaining=30000;p.buff.sourceId=helper;
        downed::receive(w,p);
    }
};
void handsAndWater() {
    Clearing field;auto &w=field.w;
    auto &patient=field.traveler(10,66),&first=field.traveler(11,63),&second=field.traveler(12,64);
    auto &guide=field.traveler(13,68);
    guide.m_entityData.hostilityType=HostilityPet;guide.m_entityData.ownerId=patient.m_id;
    patient.m_paidGuildCompanion=guide.m_id;patient.m_entityData.hp=0;
    field.tick(patient,10);check(patient.m_downState==downed::Down,"party fall");
    field.tick(patient,140);check(guide.m_downPatient==patient.m_id,"hired companion beside employer");
    const auto start=patient.m_downRevive;
    field.hold(first,patient);field.tick(patient,100);
    check(patient.m_downReviver==first.m_id && !guide.m_downPatient && patient.m_downRevive>start,"human takes over without losing progress");
    field.hold(second,patient);check(patient.m_downReviver==first.m_id,"two pairs of hands cannot double the gain");
    downed::struck(w,first,3);
    check(!first.m_downPatient && !patient.m_downReviver,"a blow breaks the hold");
    field.hold(first,patient);check(!patient.m_downReviver,"interrupted helper needs a moment");
    field.hold(second,patient);field.tick(patient,220);
    check(patient.m_downReviver==second.m_id && patient.m_downRevive>0,"fresh helper catches the patient");
    guide.m_entityData.stunTime=5000;
    second.m_entityData.currentAbility=AbilityBite;
    field.tick(patient,30);check(!patient.m_downReviver,"occupied helper and stunned hire cannot work");
    second.m_entityData.currentAbility=AbilityNone;
    auto &gate=field.zone->m_objects.emplace_back();
    gate.type=StaticObjectDoor;gate.position={Fixed(65),Fixed(64),Fixed(3)};
    gate.size={.45f,3.f,4.f};gate.active=true;
    field.hold(second,patient);check(!patient.m_downReviver,"closed door blocks hands");
    check(!downed::mend(w,patient,second,second.m_entityData.position,field.out),"closed door blocks the splash");
    gate.active=false;field.hold(second,patient);check(patient.m_downReviver==second.m_id,"open door lets the helper through");
    field.hold(second,patient,true);check(!patient.m_downReviver && !second.m_downPatient,"letting go unpairs immediately");
    patient.m_entityData.hp=20;downed::lockPosition(w,patient);
    check(patient.m_entityData.hp==0 && patient.m_downState==downed::Down,"old health sample cannot lift the patient");
    const auto before=patient.m_downRevive;
    check(downed::mend(w,patient,second,second.m_entityData.position,field.out) && patient.m_downRevive>before,"water reaches through opening");
    for(int n=0;n<24 && patient.m_downState==downed::Down;++n)
        downed::mend(w,patient,second,second.m_entityData.position,field.out);
    check(patient.m_downState==downed::Rising && std::abs(patient.m_entityData.hp-std::max(1.f,patient.maxHP()*.05f))<.01f,"water finishes at the usual recovery health");
    field.tick(patient,2100);check(patient.m_downState==downed::None,"grace concludes");
    std::puts("PASS hired aid, player handoff, interruption, release, close/open door, stale health, water recovery and grace.");
}
void verdicts() {
    Clearing field;auto &patient=field.traveler(81,64),&helper=field.traveler(82,66);
    field.w.m_client=true;field.w.m_localPlayer=&patient;
    field.tell(patient,8191,downed::Down,helper.m_id);
    check(patient.m_downState==downed::Down && helper.m_downPatient==patient.m_id,"observer sees who is kneeling");
    field.tell(patient,8191,downed::Rising);
    check(patient.m_downState==downed::Rising && !helper.m_downPatient,"rising releases remote hands");
    field.tell(patient,8191,downed::Down);
    check(patient.m_downState==downed::Rising,"late Down cannot undo a rescue");
    patient.m_entityData.hp=0;field.tick(patient,50);
    check(patient.m_entityData.hp>0,"rise tolerates stale zero health");
    field.tell(patient,0,downed::Down);
    field.tell(patient,8191,downed::None);
    field.tell(patient,8191,downed::Out);
    check(patient.m_downState==downed::Down && patient.m_downSerial==0,"new fall over wrap rejects both old terminal signals");
    field.tell(patient,0,downed::Out);field.tell(patient,0,downed::Rising);
    check(patient.m_downState==downed::Out,"giving in survives a reordered rise");
    field.tell(patient,0,downed::None);field.tell(patient,0,downed::Down);
    check(patient.m_downState==downed::None,"a settled fall stays settled");
    field.w.m_localPlayer=nullptr;field.w.m_client=false;
    std::puts("PASS first sight, remote pose ownership, repeated and reordered verdicts, serial wrap and stale snapshots.");
}
}
int main() { handsAndWater();verdicts();return 0; }
