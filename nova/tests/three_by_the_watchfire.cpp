#include "WollayEcology.cpp"
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace fen=cube::ecology;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_day=0;w.m_marketTerritories=7;w.m_livingGeography=true;
    check(w.m_database.open("camp.db"),"camp book");w.m_regions[0][0]=new Region;auto *z=new Zone;
    w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    const Block soil({100,140,90},BlockGrass),rock({90,80,75},BlockBuilding),water({30,70,115},BlockWater);
    auto set=[&](int x,int y,int height,const Block &b){w.setBlock(x,y,height,b,z);};
    raids::CampRoll fresh{0,40,40,21,4,0,0};fen::Pos at;int top=0;
    check(!fen::campFloor(w,40,40,top) && !fen::memberGround(w,fresh,0,at),"unloaded and ungrounded");
    set(40,40,20,soil);set(37,39,19,soil);set(43,39,21,soil);set(40,43,24,soil);
    check(fen::memberGround(w,fresh,0,at) && int(at[2])==20 && fen::memberGround(w,fresh,1,at) && int(at[2])==22,"own ground at either side");
    check(!fen::memberGround(w,fresh,2,at),"steep ledge");
    set(40,43,25,water);set(41,43,20,rock);set(39,43,18,soil);
    check(fen::memberGround(w,fresh,2,at) && int(at[0])==39 && int(at[2])==19,"chief finds adjacent natural column");
    Creature first(11),second(12),pet(14);
    for(auto *p:{&first,&second}){p->m_entityData.hp=10;p->m_entityData.hostilityType=HostilityPlayer;}
    first.m_entityData.position={40,40,-190};second.m_entityData.position={41,39,23};const fen::Pos fire(40,40,21);
    check(fen::approach({&first,&second},fire)==&second && fen::approach({&first},fire)==nullptr,"actual approaching co-op traveler");
    const auto key=fen::rollKey(100,100);auto *roll=fen::campRoll(w,key);check(roll && !roll->valid() && fen::strikeCamp(w,key,*roll,fresh),"day-zero roster");
    fen::ThreatRecord t;t.started=0;t.until=2;fen::writeThreat(w,100,100,t);
    w.m_creatures[first.m_id]=&first;pet.m_entityData.hostilityType=HostilityPet;pet.m_entityData.ownerId=first.m_id;
    check(fen::markFallen(w,100,100,1,&pet,1) && !fen::markFallen(w,100,100,1,&pet,1),"one real defeat with a pet");
    w.m_raidRecords.reset();w.m_database.close();check(w.m_database.open("camp.db"),"reopen");++w.m_day;
    roll=fen::campRoll(w,key);check(roll && roll->fallen==2 && roll->helped && roll->level==4 && roll->x==40,"other two still alive after night away");
    check(fen::markFallen(w,100,100,0,nullptr,1) && fen::readThreat(w,100,100).until==2,"chief still holds watch");
    check(fen::markFallen(w,100,100,2,&second,1) && fen::readThreat(w,100,100).relieved==w.m_day && fen::readThreat(w,100,100).until<0,"all three and relief together");
    w.m_raidRecords.reset();check(fen::campRoll(w,key)->fallen==7 && fen::readThreat(w,100,100).relieved==1,"cold victory");
    w.m_day=11;t.started=11;t.until=13;t.relieved=-1;fen::writeThreat(w,100,100,t);fresh.start=11;
    check(fen::strikeCamp(w,key,*fen::campRoll(w,key),fresh) && !fen::markFallen(w,100,100,0,&first,1) &&
          fen::campRoll(w,key)->fallen==0,"last raid cannot clear the new one");
    w.m_creatures.clear();
    std::puts("PASS: day-zero watchfire, individual dry headroom and uneven ground, actual co-op approach, signed camp roster, companion credit, overnight restart, three separate defenders and atomic relief.");
}
