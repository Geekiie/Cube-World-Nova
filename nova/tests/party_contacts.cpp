// A mage and rogue each have a different primary enemy. Only the fly between
// the two groups receives both casts. Drive the ordinary authority handler.
#include "cube/WollayJourney.h"
#include "cube/Interaction.h"
#ifdef NOVA_JOURNEY_ARENA
#include "Nova.h"
#endif
#if __has_include("cube/TravelBottles.h")
#include "cube/TravelBottles.h"
#endif
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/WorldBlocks.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <cstring>
using namespace cube;
using Point=plasma::Vector<3,Fixed>;
int main() {
    auto world=std::make_unique<World>(nullptr,false);
    World &w=*world;
    w.m_spriteManager.loadSprites("");
    w.setup(2015,"party-bank",LayoutSource::RegionalHost);
    const int zx=32560,zy=32808,x=zx*256+60,y=zy*256+50,z=64;
    w.generateZone(zx,zy);
    auto *zone=w.zone(zx,zy);
    const Block floor({104,127,145},BlockRock);
    for(int u=-3;u<16;++u)for(int v=-4;v<=4;++v)w.setBlock(x+u,y+v,z,floor,zone);
    auto make=[&](int id,float dx,int job) -> Creature& {
        auto &c=*new Creature(id);w.m_creatures[id]=&c;
        auto &e=c.m_entityData;
        e.race=job?RaceHumanMale:RaceSkeleton;
        e.classType=job; e.hostilityType=job?HostilityPlayer:HostilityEnemy;
        if(job)c.m_playerData=new Creature::PlayerData;
        fillAppearance(e.race,e.appearance,nullptr);
        e.position={Fixed(x)+dx,Fixed(y)+.5f,Fixed(z+1)+1.08f};
        e.level=job?1:6;e.hp=c.maxHP();e.flags|=1u<<CreatureFlagOnGround;
        if(job) {
            e.equipment.weaponRight.category=ItemCategoryWeapon;
            e.equipment.weaponRight.id=job==ClassMage?WeaponStaff:WeaponDagger;
        }
        return c;
    };
    auto &mage=make(1,.4f,ClassMage),&rogue=make(2,7.3f,ClassRogue);
    auto &first=make(3,2.05f,0),&shared=make(4,3.75f,0),&last=make(5,8.15f,0);
    std::set<Zone*> changed;
    auto cast=[&](Creature &caster,int facing,int clock){
        ServerUpdates out;Interaction key;
        key.position={facing*1000,0,0};key.pickupKey=journey::Begin;
        journey::input(w,caster,key,out,changed);
        journey::tick(w,caster,740,out,changed);
        w.m_clock=clock;key.pickupKey=journey::Release;
        journey::input(w,caster,key,out,changed);
        return out;
    };
    auto wounds=[](Creature &foe){return foe.maxHP()-foe.m_entityData.hp;};
    const float a=first.m_entityData.hp,b=shared.m_entityData.hp,c=last.m_entityData.hp;
    const float w1=wounds(first),w2=wounds(shared),w3=wounds(last);
    cast(mage,1,10000);
    const float a2=first.m_entityData.hp,b2=shared.m_entityData.hp,c2=last.m_entityData.hp;
    const float wa=wounds(first),wb=wounds(shared),wc=wounds(last);
    auto out=cast(rogue,1,10205);
    const auto fusion=std::count_if(out.journeyCues.begin(),out.journeyCues.end(),[](const journey::Cue &cue){return cue.art==journey::Fusion;});
    std::printf("Earth %.3f->%.3f, shared %.3f->%.3f->%.3f, far %.3f->%.3f->%.3f; fusion cues %d.\n",a,a2,b,b2,shared.m_entityData.hp,c,c2,last.m_entityData.hp,int(fusion));std::fflush(stdout);
    std::printf("Wounds after earth %.3f/%.3f/%.3f and after tornado %.3f/%.3f/%.3f.\n",wa,wb,wc,wounds(first),wounds(shared),wounds(last));std::fflush(stdout);
    assert(wa>w1 && wb>w2 && wc==w3 && wounds(first)==wa && wounds(shared)>wb && wounds(last)>wc);
#if __has_include("cube/PartyStrikes.h")
    assert(fusion==2 && rogue.m_journey.storm.beats==3);
    journey::PartyStrikes one,two;
    assert(one.record(1,journey::HolyHammer,7,2000));assert(one.record(1,journey::HolyHammer,8,2000));
    assert(two.record(8,journey::HolyHammer,8,2220));
    assert(two.match(one,8,journey::HolyHammer,8,2220,true,false)==journey::Finisher);
    assert(!two.record(8,journey::HolyHammer,7,2220));
    assert(two.record(9,journey::HolyHammer,7,2230));
    assert(two.match(one,9,journey::HolyHammer,7,2230,true,false)==journey::None);
    assert(one.record(2,journey::HolyHammer,8,3000));
    assert(two.record(10,journey::AirCombo,8,4300));
    assert(two.match(one,10,journey::AirCombo,8,4300,false,true)==journey::FollowUp);
    assert(one.record(3,journey::EarthPillar,9,5000));assert(two.record(11,journey::BladeTornado,9,5851));
    assert(two.match(one,11,journey::BladeTornado,9,5851,false,false)==journey::None);
#else
    assert(fusion==0);
#endif
#ifdef NOVA_JOURNEY_ARENA
    assert(nova::start());
    zone->m_arenaKind=1;zone->m_arenaFloor=z+1;
    const int cx=zx*256+128,cy=zy*256+128;
    for(int dx=-14;dx<=14;++dx)for(int dy=-2;dy<=2;++dy) {
        w.setBlock(cx+dx,cy+dy,z,floor,zone);
        for(int h=1;h<=5;++h)w.setBlock(cx+dx,cy+dy,z+h,Block(),zone);
    }
    auto &red=make(501,0,ClassRogue),&blue=make(502,0,ClassWarrior),
         &ally=make(503,0,ClassRanger),&spectator=make(504,0,ClassWarrior);
    auto place=[&](Creature &c,float dx) {
        c.m_entityData.position={Fixed(cx)+dx,Fixed(cy)+.5f,Fixed(z+1)+1.1f};
        std::snprintf(c.m_entityData.name,sizeof(c.m_entityData.name),"P%d",int(c.m_id));
    };
    place(red,-12);place(blue,12);place(ally,-12);place(spectator,0);
    nova::fire(nova::Tick,20,{&w});
    const std::string mod="wollay-pvp";
    for(auto *member:{&red,&blue,&ally}) {
        const std::string enroll="J|"+std::string(32,char('a'+member->m_id-501));
        nova::fire(nova::Message,0,{&w},{{"peer",member->m_id}},&mod,&enroll);
    }
    nova::fire(nova::Tick,200,{&w});
    assert(nova::teamRelation(w,&red,&blue)==1 && nova::teamRelation(w,&red,&ally)==0);
    assert(nova::teamRelation(w,&red,&spectator)==2);
    place(red,-1.5f);place(blue,.75f);place(ally,-.5f);place(spectator,0);
    auto spin=cast(red,1,18000);
    assert(std::count_if(spin.hits.begin(),spin.hits.end(),[&](const auto &h){
        return h.attackerId==red.m_id && h.targetId==blue.m_id && h.hitType==HitTypeDamage && h.damage>0;
    })==1);
    assert(std::none_of(spin.hits.begin(),spin.hits.end(),[&](const auto &h){
        return h.targetId==spectator.m_id || h.targetId==ally.m_id;
    }));
    assert(red.m_journey.victim==blue.m_id);
    const std::string leave="L";
    nova::fire(nova::Message,0,{&w},{{"peer",blue.m_id}},&mod,&leave);
    assert(nova::teamRelation(w,&red,&blue)==2);
    journey::tick(w,red,1000,spin,changed);
    auto again=cast(red,1,22000);
    assert(std::none_of(again.hits.begin(),again.hits.end(),[&](const auto &h){return h.targetId==blue.m_id;}));
#endif
#if __has_include("cube/TravelBottles.h")
    Inventory bag;
    auto bottles=[&](int id,int n){
        ItemStack stack;stack.quantity=n;stack.item.category=ItemCategoryConsumable;stack.item.id=id;
        bag.m_inventoryTabs[InventoryTabGeneral].push_back(stack);
    };
    assert(travel::beltGlass(bag)==0);
    bag.m_inventoryTabs.resize(InventoryTabCount);
    bottles(ConsumableLifePotion,1);bottles(ConsumableGinsengSoup,10);
    assert(travel::beltGlass(bag)==1);
    bottles(ConsumableLifePotion,1);assert(travel::beltGlass(bag)==5);
    bottles(ConsumableFocusDraught,1);assert(travel::beltGlass(bag)==13);
    bottles(ConsumableVigorTonic,1);assert(travel::beltGlass(bag)==9);
    bag.m_inventoryTabs[InventoryTabGeneral][0].removeOne();
    bag.m_inventoryTabs[InventoryTabGeneral][2].removeOne();
    assert(travel::beltGlass(bag)==14);
    Creature::BinaryToggles packed{};packed.moored=1;packed.lampOn=1;packed.beltGlass=14;
    static_assert(sizeof(packed)==sizeof(unsigned short),"wearables must keep the original entity word");
    unsigned short bits=0;std::memcpy(&bits,&packed,sizeof(bits));
    assert((bits>>12)==14 && (bits&(1<<11)) && (bits&(1<<9)));
#endif
}
