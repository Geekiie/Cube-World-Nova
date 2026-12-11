#include "cube/MountTravel.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace cube;
using Point=mount_travel::Point;
static void check(bool ok,const char *why) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}
}
int main() {
    auto own=std::make_unique<World>(nullptr,false);auto &w=*own;w.m_livingGeography=true;
    w.m_regions[0][0]=new Region;auto *zone=new Zone;w.m_regions[0][0]->m_zones[0][0]=zone;
    zone->m_position={0,0};
    Creature rider(21),pet(23),other(25),hire(0x4b00000000000005ll);
    auto &r=rider.m_entityData;auto &p=pet.m_entityData;
    r.hostilityType=HostilityPlayer;r.hp=10;r.position={32,32,6};r.appearance.size={1,1,2};
    r.equipment.pet.category=ItemCategoryPet;r.equipment.pet.id=RaceCollie;r.skillLevels[SkillPetRiding]=1;
    p.hostilityType=HostilityPet;p.hp=10;p.ownerId=rider.m_id;p.race=RaceCollie;
    p.appearance.size={1,1,2};p.position={Fixed(35)+.5f,Fixed(32)+.5f,Fixed(6)};
    p.flags=1u<<CreatureFlagOnGround;rider.m_companionId=pet.m_id;
    check(mount_travel::canSaddle(w,rider,&pet),"mount at arm's reach");
    w.setBlock(33,32,6,solidCube,zone);
    check(!mount_travel::canSaddle(w,rider,&pet),"saddle behind stone");
    w.setBlock(33,32,6,airCube,zone);p.hp=0;check(!mount_travel::canSaddle(w,rider,&pet),"fallen animal");p.hp=10;
    other.m_entityData=p;hire.m_entityData=p;r.currentAbility=AbilityRidePet;
    check(mount_travel::carries(&rider,pet) && !mount_travel::carries(&rider,other),"only current animal carries");
    rider.m_companionId=hire.m_id;check(!mount_travel::carries(&rider,hire),"guild hire keeps formation");
    rider.m_companionId=pet.m_id;r.currentAbility=AbilityNone;
    check(mount_travel::strideCost(r.position,r.position,1.f,8.f,0.f)==0.f &&
          std::abs(mount_travel::strideCost(r.position,r.position+Point(8,0,0),1.f,8.f,.5f)-.001f)<.00001f,
          "real steps and saddle talents");
    rider.m_ridingStamina=.2f;ServerUpdates out;
    auto wait=[&](int ms){for(int t=0;t<ms;t+=100)mount_travel::recover(w,rider,pet,false,100,&out);};
    wait(2400);check(rider.m_ridingStamina==.2f && out.particles.empty(),"dry bank");
    w.setBlock(36,32,4,waterCube,zone);w.setBlock(36,32,5,solidCube,zone);
    wait(2400);check(out.particles.empty(),"covered water");
    w.setBlock(36,32,5,airCube,zone);p.velocity={2,0,0};wait(2400);
    check(out.particles.empty(),"traveling past the bank");p.velocity={0,0,0};
    wait(2300);check(out.particles.empty(),"still settling");wait(100);
    check(std::abs(rider.m_ridingStamina-.32f)<.001f && out.particles.size()==1 &&
          int(out.particles.back().position[0])==36 && p.rotation[2]<-45.f,"drink at visible surface");
    mount_travel::recover(w,rider,pet,true,1000,&out);check(std::abs(rider.m_ridingStamina-.37f)<.001f,"wading");
    rider.m_ridingStamina=.98f;wait(7600);check(rider.m_ridingStamina==1.f && out.particles.size()==2,"full mount settles");
    const auto before=rider.m_ridingStamina;rider.m_companionId=other.m_id;rider.m_ridingStamina=.1f;
    mount_travel::recover(w,rider,pet,true,1000,&out);check(rider.m_ridingStamina==.1f && before==1.f,"no borrowed stamina");
    std::puts("PASS: exact companion, blocked saddle, living mount, real strides, quiet bank, visible drinking and co-op ownership.");
}
