// Runs in a temporary directory with an independent SQLite database.
#include "CompanionBehavior.cpp"
#include <cstdlib>
#include <memory>
#include "cube/WonderNights.h"
#include "cube/NightRoster.h"
#include "cube/CampfireRest.h"
#include "cube/CombatBehavior.h"
#include "cube/Field.h"
using namespace cube;
#include "FiresideTalk.inl"
namespace {
using P=plasma::Vector<3,Fixed>;
using V=plasma::Vector<3,float>;
void expect(bool ok,const char *why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
Zone &patch(World &w,int x,int y) {
    const int zx=x/256,zy=y/256;
    if(!w.getRegion(zx/64,zy/64))w.m_regions[zx/64][zy/64]=new Region;
    auto &slot=w.getRegion(zx/64,zy/64)->m_zones[zx%64][zy%64];
    if(!slot) {slot=new Zone;slot->m_position={zx,zy};}
    auto &f=slot->m_fields[(y%256)*256+x%256];
    f.m_groundZ=2;f.m_baseZ=2;f.resize(1,0);f.m_blocks[0]=Block({68,90,52},BlockGrass);
    return *slot;
}
Creature &person(World &w,long long id,const P &pos) {
    auto *p=new Creature(id);w.m_creatures[id]=p;w.m_fieldTravelers.push_back(id);
    auto &e=p->m_entityData;e.position=pos;e.hostilityType=HostilityPlayer;e.hp=10;e.appearance.size={1,1,2};
    p->m_legacySeal[0]=static_cast<unsigned char>(id);std::snprintf(e.name,sizeof(e.name),"Guest%lld",id);
    return *p;
}
void company(World &w) {
    using namespace wollay;
    for(int x=55;x<79;++x)for(int y=56;y<73;++y)patch(w,x,y);
    auto place=[](int x,int y){return P(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(4));};
    auto &player=person(w,12,place(62,62));auto &pet=person(w,21,place(68,62));
    auto &gear=player.m_entityData.equipment.pet;gear.category=ItemCategoryPet;gear.id=RaceGreenSlime;
    pet.m_entityData.hostilityType=HostilityPet;pet.m_entityData.ownerId=player.m_id;pet.m_entityData.race=gear.id;
    player.m_companionId=pet.m_id;ServerUpdates out;
    pet.m_aggro[99]=1;pet.m_opponentId=99;player.m_hitCounts[99]=2;player.m_opponentId=99;
    expect(callPet(w,player,out) && calledPet(pet) && !pet.m_opponentId && pet.m_aggro.empty() &&
           player.m_hitCounts[99]==2 && player.m_opponentId==99,"own fight stays selected");
    expect(out.buffs.size()==1 && out.sounds.size()==1 && !callPet(w,player,out) && out.sounds.size()==1,"answer once");
    CombatBehavior fight(18);expect(!fight.Update(&pet,&w,50,&out),"pet leaves combat for follow");
    pet.m_buffs.clear();pet.m_entityData.ownerId=99;expect(!callPet(w,player,out),"another owner's pet");
    pet.m_entityData.ownerId=player.m_id;pet.m_entityData.position=place(405,62);
    expect(callPet(w,player,out) && pet.m_entityData.position!=player.m_entityData.position &&
       V(pet.m_entityData.position-player.m_entityData.position).length()<5.f,"distant return lands beside owner");
    pet.m_buffs.clear();pet.m_entityData.position=place(405,62);auto stranded=pet.m_entityData.position;
    player.m_entityData.position[2]=Fixed(100);
    expect(callPet(w,player,out) && pet.m_entityData.position==stranded && pet.findBuff(CalledToHeel)->strength==1,"chasm");
    player.m_entityData.position=place(62,62);CompanionBehavior follow(player.m_id);w.m_clock=5500;
    follow.Update(&pet,&w,100,&out);
    expect(V(pet.m_entityData.position-player.m_entityData.position).length()<5.f && !pet.findBuff(CalledToHeel)->strength,"retry after grounding");
    pet.m_buffs.clear();
    Zone::Object fire;fire.type=StaticObjectCampfire;fire.size={1,1,1};fire.position=place(62,62);fire.position[2]=Fixed(3);
    auto *cell=w.getCellObjects(62/8,62/8);cell->emplace_back(&fire,plasma::Vector<3,int>(0,0,0));
    pet.m_entityData.position=place(67,62);
    expect(sharesHearth(w,pet,fire.position,10),"same hearth");
    auto &stone=w.zone(0,0)->m_fields[62*256+65];stone.resize(8,0);
    for(int i=0;i<8;++i)stone.m_blocks[i]=Block({50,50,50},BlockRock);
    expect(!sharesHearth(w,pet,fire.position,10),"flame behind wall");
    cell->clear();
    fireside::reset();w.m_day=7;w.m_time=21*3600000;
    fireside::petWitness(w,player,1000,7);expect(!fireside::petDay().trail.hasLast,"pet behind wall sees no walk");
    pet.m_entityData.position=place(63,62);fireside::petWitness(w,player,2000,7);
    pet.m_entityData.position=place(64,62);fireside::petWitness(w,player,3000,7);
    expect(fireside::petDay().trail.walked>.9f && fireside::petDay().trail.walked<1.1f,"distance beside owner");
    auto &p2=person(w,42,place(63,62));p2.m_entityData.hostilityType=HostilityPet;p2.m_entityData.ownerId=player.m_id;
    p2.m_entityData.race=gear.id;player.m_companionId=p2.m_id;fireside::petWitness(w,player,4000,7);
    expect(fireside::petDay().trail.walked==0 && fireside::petDay().companion==42,"new companion has its own day");
    gear.formulaCategory=SlimeMark|0x1fff;std::set<std::wstring> words;
    for(unsigned i=0;i<13;++i)words.insert(firesideMemory(gear,i));
    expect(words.size()==13,"every actual slime memory reachable");
    std::puts("PASS own target and combo, single answer, yielding combat, distant safe step, delayed landing, two sides of a hearth, separate pet journeys and thirteen memories.");
}
}
int main(){auto w=std::make_unique<World>(nullptr,false);company(*w);}
