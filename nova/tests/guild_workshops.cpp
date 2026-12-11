// The four natural desks are supported scenery and leave the guild's native
// shop, recruitment, bed and crafting slots intact on each seed.
#include "cube/GuildContracts.h"
#if __has_include("cube/TravelRemedies.h")
#include "cube/TravelRemedies.h"
#include "cube/TravelerIdentity.h"
#endif
#ifdef NOVA_GUILD_MINE_ORDERS
#include "cube/Fieldcraft.h"
#include "cube/TownDepths.h"
#endif
#ifdef NOVA_GUILD_REGIONAL_REGISTER
#include "cube/CelestialFarewell.h"
#endif
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/Spawn.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Behavior.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <filesystem>
#include <string>
#include <set>

#ifdef NOVA_RETAINED_GUILD_COMPANION
// Exercise the authority cleanup with the R17 hire's real ID, level, seal and native v1 book layout.
static void paidGuildFollower(cube::World &world) {
    using namespace cube;
    constexpr long long scoutID=5406558467890595846LL;
    auto *employer=new Creature(92001);
    employer->m_legacySeal={0x0a,0x11,0x8e,0x54,0x57,0x63,0x55,0xd9,0xb5,0x44,0x3b,0x46,0x6b,0xc2,0xa6,0xb4};
    employer->m_entityData.hostilityType=HostilityPlayer;
    employer->m_entityData.hp=100.f;
    world.m_creatures[employer->m_id]=employer;
    const std::string key="nova/guild/v1/0a118e54576355d9b5443b466bc2a6b4";
    guild::Book wages;
    wages.marks=6;wages.hired=scoutID;wages.level=4;wages.role=guild::Scout;
    wages.hireX=8340608;wages.hireY=8387712;
    static_assert(sizeof(wages)==232,"original guild payroll");
    assert(world.m_database.write(key,reinterpret_cast<const char*>(&wages),sizeof(wages)));
    const std::string claim="nova/guild/company/"+std::to_string(scoutID);
    assert(world.m_database.write(claim,reinterpret_cast<const char*>(employer->m_legacySeal.data()),16));
    Creature turtle(-92002),formerPet(-92003),unchosenRecruit(scoutID-1);
    for(auto *animal:{&turtle,&formerPet,&unchosenRecruit}) {
        animal->m_entityData.hostilityType=HostilityPet;
        animal->m_entityData.ownerId=employer->m_id;
        animal->m_entityData.hp=75.f;
    }
    employer->m_companionId=turtle.m_id;
    ServerUpdates output;
    guild::tick(world,*employer,1500,output);
    Creature *scout=world.creatureByID(scoutID);
    assert(scout && scout->m_entityData.level==4 && scout->m_entityData.ownerId==employer->m_id);
    Creature brigand(-92004);
    brigand.m_entityData.hostilityType=HostilityEnemy;brigand.m_entityData.hp=25;
    brigand.m_entityData.position=employer->m_entityData.position;brigand.m_entityData.position[0]+=Fixed(4);
    world.m_creatures[brigand.m_id]=&brigand;
    employer->m_opponentId=brigand.m_id;
    assert(!guild::companyThreat(world,*employer,*scout));
    brigand.m_opponentId=employer->m_id;
    assert(guild::companyThreat(world,*employer,*scout)==&brigand);
    assert(!guild::companyThreat(world,*employer,turtle));
    brigand.m_entityData.position[0]+=Fixed(40);
    assert(!guild::companyThreat(world,*employer,*scout));
    brigand.m_entityData.position=employer->m_entityData.position;brigand.m_entityData.hp=0;
    assert(!guild::companyThreat(world,*employer,*scout));
    world.m_creatures.erase(brigand.m_id);
    const float health=scout->m_entityData.hp;
    for(int tick=0;tick<120;++tick) {
        world.releaseUnwornPet(*scout);world.releaseUnwornPet(turtle);
        if(tick==60)guild::tick(world,*employer,1500,output);
        assert(world.creatureByID(scoutID)==scout && scout->m_entityData.hp==health);
    }
    assert(turtle.m_entityData.hp==75.f && employer->m_companionId==turtle.m_id);
    world.releaseUnwornPet(formerPet);world.releaseUnwornPet(unchosenRecruit);
    assert(formerPet.m_entityData.hp==0 && unchosenRecruit.m_entityData.hp==0);
    // With the wage relationship removed, that same old recruit returns to the ordinary cleanup.
    wages.hired=0;wages.role=0;wages.level=0;
    assert(world.m_database.write(key,reinterpret_cast<const char*>(&wages),sizeof(wages)));
    guild::tick(world,*employer,1500,output);
    world.releaseUnwornPet(*scout);world.releaseUnwornPet(turtle);
    assert(scout->m_entityData.hp==0 && scout->m_entityData.ownerId==0 && turtle.m_entityData.hp==75.f);
    std::puts("Paid R17 scout 5406558467890595846 and original turtle survived 120 authority cleanup visits. Replaced pet, uncontracted recruit and released scout correctly left.");
}
#endif

#if __has_include("cube/TravelRemedies.h")
static void completedDose(cube::World &w,const std::string &path) {
    using namespace cube;
    Item roll;
    roll.category=ItemCategoryConsumable;roll.id=ConsumableLifePotion;roll.modifier=0x17610003;
    Creature traveler(-42401),guest(-42402),returning(-42403);
    ServerUpdates out;
    for(auto *c:{&traveler,&guest,&returning}) {
        c->m_entityData.hostilityType=HostilityPlayer;c->m_entityData.hp=50;
        c->m_entityData.currentAbility=AbilityNone;
        c->m_legacySeal[0]=static_cast<unsigned char>(c==&guest?7:8);
    }
    auto step=[&](Creature &c,int ms) {
        w.m_clock+=ms;c.m_entityData.timeSinceAbility+=ms;remedies::advance(w,c,ms,out);
    };
    auto start=[&] {
        traveler.m_entityData.actionItem=roll;traveler.m_entityData.currentAbility=AbilityDrink;
        traveler.m_entityData.timeSinceAbility=0;
    };
    start();for(int n=0;n<10;++n)step(traveler,200);
    traveler.m_entityData.currentAbility=AbilityNone;step(traveler,200);
    assert(traveler.m_doseMs==0 && out.sounds.empty());
    start();for(int n=0;n<12;++n)step(traveler,200);
    assert(traveler.m_doseIndex==25 && traveler.m_doseMs==16000 && out.sounds.size()==1);
    step(traveler,1000);assert(traveler.m_doseMs<=15000 && out.sounds.size()==1);
    w.m_database.close();assert(w.m_database.open(path));
    for(int n=0;n<4;++n) {step(guest,200);step(returning,200);}
    assert(guest.m_doseMs==0 && returning.m_doseIndex==25 && returning.m_doseMs>0 && out.sounds.size()==1);
    const auto key=cube::traveler::key("nova/remedies/v1/",returning.m_legacySeal.data());
    BytesIO bytes;bool found=false;
    assert(w.m_database.readOptional(key,bytes,found) && found && bytes.size()==16);
    long long expiry;int metadata[2];bytes.read(&expiry,sizeof(expiry));bytes.read(metadata,sizeof(metadata));
    expiry=1;BytesIO expired;expired.write(&expiry,sizeof(expiry));expired.write(metadata,sizeof(metadata));
    assert(w.m_database.write(key,expired));
    returning.m_doseRestored=false;returning.m_doseMs=0;
    for(int n=0;n<4;++n)step(returning,200);
    assert(returning.m_doseMs==0 && out.sounds.size()==1);
    traveler.m_doseDeadline=0;step(traveler,200);
    assert(traveler.m_doseMs==0);
}
#endif

int main() {
    using namespace cube;
    for(int seed:{2015,2017,48136}) {
        auto world=std::make_unique<World>(nullptr,false);
        auto &w=*world;
        w.m_spriteManager.loadSprites("");
        w.setup(seed,"guild-workrooms",LayoutSource::RegionalHost);
        #ifdef NOVA_GUILD_FAMILY_CARE
        const std::string testDb="guild-remedies-"+std::to_string(seed)+"-"+std::to_string(GetCurrentProcessId())+".db";
        assert(w.m_database.open(testDb));
        #if __has_include("cube/TravelRemedies.h")
        if(seed==2015)completedDose(w,testDb);
        #endif
        #endif
        #ifdef NOVA_RETAINED_GUILD_COMPANION
        if(seed==2015)paidGuildFollower(w);
        #endif
        w.generateZone(32580,32772);
        auto &z=*w.zone(32580,32772);
        std::set<int> desks;
        for(const auto &d:z.m_guildDisplays) {
            assert(guild::isDeskDisplay(d.unused38));
            desks.insert(d.unused38);
            int x=int(d.position[0]),y=int(d.position[1]),h=int(d.position[2]);
            assert(w.getBlock(x,y,h-1,&z).isSolid());
            assert(!w.getBlock(x,y,h,&z).isSolid());
        }
        #ifdef NOVA_GUILD_FAMILY_CARE
        assert(desks.erase(guild::DeskDisplay+4)==1);
        #endif
        assert(desks.size()==4 && desks.count(guild::DeskDisplay+3));
        for(const auto &o:z.m_objects)assert(!guild::isDeskDisplay(o.unused38));
        Spawn *factor=nullptr,*messenger=nullptr;
        for(auto *s:z.m_spawns)if(guild::actor(s->questZone[2])) {
            const int role=s->questZone[2]&255;
            if(role==guild::Factor)factor=s;
            if(role==guild::Messenger)messenger=s;
        }
        assert(factor && messenger && messenger->m_behavior);
        auto &visitor=*new Creature(1);
        w.m_creatures[1]=&visitor;
        visitor.m_entityData.hostilityType=HostilityPlayer;
        visitor.m_entityData.hp=100;
        strncpy_s(visitor.m_entityData.name,"Sella",_TRUNCATE);
        visitor.m_entityData.position=factor->position;
        Creature runner(messenger->creatureId);
        runner.m_entityData.position=messenger->position;
        runner.m_entityData.questZone=messenger->questZone;
        runner.m_entityData.hostilityType=HostilityFriendlyNpc;
        std::unique_ptr<Behavior> route(messenger->m_behavior->clone());
        ServerUpdates updates;
        for(int step=0;step<10;++step)route->Update(&runner,&w,400,&updates);
        assert(runner.m_entityData.acceleration.squaredLength()==0.f);
        #ifdef NOVA_GUILD_FAMILY_CARE
        Spawn *herbalist=nullptr;
        for(auto *s:z.m_spawns)if(guild::actor(s->questZone[2]) && (s->questZone[2]&255)==guild::Herbalist)herbalist=s;
        assert(herbalist && herbalist->m_behavior);
        visitor.m_legacySeal[0]=1;
        runner.m_entityData.hp=100;
        auto &household=runner.m_entityData.questZone;
        assert(guild::familyHealth(w,household[0],household[1])==0);
        visitor.m_entityData.position=runner.m_entityData.position;
        w.m_creatures[runner.m_id]=&runner;
        bool offered=false;
        for(int day=0;day<96 && !offered;++day) {
            w.m_day=day;visitor.m_guildQuote=0;updates.scarPassages.clear();
            guild::talk(w,visitor,runner,updates);
            if(!updates.scarPassages.empty()) {
                const auto &reply=updates.scarPassages.back();
                offered=reply.reply==guild::Reply+guild::Offer && reply.layer==guild::Remedy;
            }
        }
        assert(offered);
        auto offer=updates.scarPassages.back();
        assert(int(offer.discoveries)==guild::feverHerb(offer.move-1));
        assert(guild::familyHealth(w,household[0],household[1])==1);
        guild::talk(w,visitor,runner,updates);
        assert(updates.scarPassages.back().reply==guild::Reply+guild::Taken);
        Creature healer(herbalist->creatureId);
        healer.m_entityData.position=herbalist->position;healer.m_entityData.questZone=herbalist->questZone;
        std::unique_ptr<Behavior> nursing(herbalist->m_behavior->clone());
        nursing->Update(&healer,&w,1900,&updates);
        auto *patient=w.creatureByID(guild::residentId(household[0],household[1],guild::FamilyPatient));
        assert(patient && patient->m_entityData.currentAbility==AbilitySleep);
        const float sick=patient->m_entityData.hp;
        for(int i=0;i<offer.depth;++i)assert(guild::consign(w,visitor,guild::goods(int(offer.discoveries))));
        guild::talk(w,visitor,runner,updates);
        assert(updates.scarPassages.back().reply==guild::Reply+guild::FamilyThanks);
        w.m_time=600*60000;
        nursing->Update(&healer,&w,2000,&updates);
        assert(patient->m_entityData.hp>sick && guild::familyHealth(w,household[0],household[1])==2);
        visitor.m_entityData.position=patient->m_entityData.position;
        guild::talk(w,visitor,*patient,updates);
        assert(updates.scarPassages.back().reply==guild::Reply+guild::PatientRecovered);
        #ifdef NOVA_GUILD_FAMILY_MEMORY
        const auto &remembered=updates.scarPassages.back();
        assert(remembered.move==offer.move && remembered.discoveries==offer.discoveries);
        #endif
        assert(!guild::consign(w,visitor,guild::goods(int(offer.discoveries))));
        w.m_creatures.erase(runner.m_id);
        w.m_database.close();assert(w.m_database.open(testDb));
        assert(guild::familyHealth(w,household[0],household[1])==2);
        #ifdef NOVA_GUILD_MINE_ORDERS
        Creature agent(factor->creatureId);
        agent.m_entityData.position=factor->position;
        agent.m_entityData.questZone=factor->questZone;
        agent.m_entityData.hp=100.f;
        visitor.m_entityData.position=factor->position;
        w.m_creatures[agent.m_id]=&agent;
        int specimen=-1;
        ServerUpdates::ScarPassage commission{};
        for(int day=0;day<160 && specimen<0;++day) {
            w.m_day=day;
            visitor.m_guildQuote=0;
            updates.scarPassages.clear();
            guild::talk(w,visitor,agent,updates);
            assert(!updates.scarPassages.empty());
            commission=updates.scarPassages.back();
            if(commission.reply==guild::Reply+guild::Offer)
                specimen=guild::mineSpecimen(int(commission.discoveries));
        }
        assert(specimen>=0 && specimen/10==commission.move-1);
        const auto &town=agent.m_entityData.questZone;
        assert(commission.archiveDone==town_depths::reachableFloors(w,town[0],town[1])-1);
        assert(commission.depth>=1 && commission.depth<=2 && commission.anchor>=19);
        assert(guild::line(commission).find(fieldcraft::species[specimen].part)!=std::wstring::npos);
        guild::talk(w,visitor,agent,updates);
        assert(updates.scarPassages.back().reply==guild::Reply+guild::Taken);
        ++w.m_day;
        guild::talk(w,visitor,agent,updates);
        assert(updates.scarPassages.back().reply==guild::Reply+guild::Working);
        assert(updates.scarPassages.back().discoveries==commission.discoveries);
        --w.m_day;
        // Both specimens share the Alpha material byte. Only their catalogue seals distinguish them.
        assert(!guild::consign(w,visitor,fieldcraft::catalogItem((specimen+1)%60)));
        for(int i=0;i<commission.depth;++i)
            assert(guild::consign(w,visitor,fieldcraft::catalogItem(specimen)));
        guild::talk(w,visitor,agent,updates);
        assert(updates.scarPassages.back().anchor==commission.anchor);
        guild::talk(w,visitor,agent,updates);
        assert(updates.scarPassages.back().reply==guild::Reply+guild::Already);
        assert(!guild::consign(w,visitor,fieldcraft::catalogItem(specimen)));
        w.m_creatures.erase(agent.m_id);
        #ifdef NOVA_GUILD_REGIONAL_REGISTER
        const Zone::Object *table=nullptr;
        for(const auto &object:z.m_objects) if(object.unused38==guild::ArchiveDesk) {
            assert(!table);table=&object;
        }
        assert(table && table->type==StaticObjectTable);
        visitor.m_entityData.position=table->position;
        visitor.m_entityData.position[0]+=Fixed(1.75f);
        auto readLeaf=[&](bool newer,int number,int job) {
            w.m_clock+=500;
            updates.scarPassages.clear();
            guild::readArchive(w,visitor,*table,newer,updates);
            assert(updates.scarPassages.size()==1);
            const auto &paper=updates.scarPassages.back();
            assert(paper.player==visitor.m_id && paper.reply==guild::ArchiveLeaf);
            assert(paper.move==2 && paper.archiveDone==number && int(paper.discoveries&7)==job);
            const auto record=legacy::namedPlaceFromPage(paper);
            assert(!number || std::string(record.name)=="Sella");
            return paper;
        };
        const auto latest=readLeaf(false,2,guild::Supply);
        assert(int((latest.discoveries>>3)&7)==commission.move);
        const auto first=readLeaf(false,1,guild::Remedy);
        assert(int((first.discoveries>>6)&15)==offer.archiveDone+1);
        readLeaf(false,0,0);
        assert((readLeaf(true,1,guild::Remedy).anchor>>32)==(first.anchor>>32));
        w.m_database.close();assert(w.m_database.open(testDb));
        visitor.m_guildReadingDesk=-1;
        readLeaf(false,2,guild::Supply);
#ifdef NOVA_GUILD_HALL_DISPATCH
        // The earlier real medicine commission signed page one. The later supply
        // return legitimately signed page two without sending another bird.
        guild::Dispatch slip;
        assert(guild::dispatchFor(w,household[0],household[1],slip) && slip.page==1);
        const auto day=w.m_day,time=w.m_time;
        const auto originalPosition=visitor.m_entityData.position;
        auto atAge=[&](int age) {
            auto absolute=static_cast<long long>(slip.day)*86400000+slip.time+age;
            w.m_day=int(absolute/86400000);w.m_time=int(absolute%86400000);
        };
        visitor.m_entityData.position=messenger->position;
        w.m_fieldTravelers.push_back(visitor.m_id);
        atAge(guild::RavenLaunch+1000);
        route->Update(&runner,&w,6000,&updates);
        auto *bird=w.creatureByID(guild::residentId(household[0],household[1],guild::RavenRole));
        assert(bird && bird->m_entityData.race==RaceCrow && bird->m_entityData.questZone[2]==guild::RavenFlying);
        const auto liftOff=bird->m_entityData.position;
        updates.scarPassages.clear();visitor.m_entityData.position=liftOff;
        guild::talk(w,visitor,*bird,updates);
        assert(updates.scarPassages.empty());
        atAge(guild::RavenLand+1000);bird->m_behavior->Update(bird,&w,360,&updates);
        assert(bird->m_entityData.questZone[2]==guild::RavenPerched && !guild::withinReach(liftOff,bird->m_entityData.position,5));
        visitor.m_entityData.position=bird->m_entityData.position;
        visitor.m_entityData.position[0]+=Fixed(.9f);
        guild::talk(w,visitor,*bird,updates);
        assert(updates.scarPassages.size()==1);
        const auto dispatch=updates.scarPassages.back();
        assert(dispatch.reply==guild::DispatchLeaf && dispatch.archiveDone==first.archiveDone &&
               dispatch.anchor==first.anchor && dispatch.discoveries==first.discoveries);
        auto signedCopy=legacy::namedPlaceFromPage(dispatch);
        assert(std::string(signedCopy.name)=="Sella" && signedCopy.day==slip.day);
        Creature witness(222);
        witness.m_entityData.hostilityType=HostilityPlayer;witness.m_entityData.hp=100;
        witness.m_entityData.position=visitor.m_entityData.position;
        guild::talk(w,witness,*bird,updates);
        assert(updates.scarPassages.size()==2 && updates.scarPassages.back().player==witness.m_id);
        atAge(guild::RavenEnd+1);bird->m_behavior->Update(bird,&w,360,&updates);
        assert(bird->m_entityData.questZone[2]==guild::RavenGone);
        w.m_fieldTravelers.pop_back();w.m_day=day;w.m_time=time;visitor.m_entityData.position=originalPosition;
#endif
        visitor.m_entityData.position[0]+=Fixed(12);
        updates.scarPassages.clear();
        guild::readArchive(w,visitor,*table,false,updates);
        assert(updates.scarPassages.empty());
        #endif
        #endif
        w.m_database.close();std::filesystem::remove(testDb);
        std::printf("Seed %d. Local herb %u, named patient %s, %.1f to %.1f HP, cured after reopening.\n",
                    seed,unsigned(offer.discoveries),patient->m_entityData.name,sick,patient->m_entityData.hp);
        #endif
        std::printf("Seed %d. Four separately dressed and supported desks. Runner stays off the factor's counter.\n",seed);
    }
}
