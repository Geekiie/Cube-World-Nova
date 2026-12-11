// Console fixture. Links world mechanics only through a fixture-owned entry point.
#include "WollayScar.cpp"
#include "cube/Lifeways.h"
#include "cube/WeaponSpirits.h"
#include "cube/TravelCamp.h"
#include <cstdio>
#include <cstdlib>

using namespace cube;
namespace land=cube::wollay;
namespace deep=cube::wollay::abyss;
static void check(bool condition,const char *label) {
    if(!condition) { std::fprintf(stderr,"FAIL %s\n",label); std::exit(1); }
}
static Creature &actor(World &world,int id,int hostility,int x) {
    auto *c=new Creature(id);
    world.m_creatures[id]=c;
    c->m_entityData.hostilityType=static_cast<decltype(c->m_entityData.hostilityType)>(hostility);
    c->m_entityData.position={Fixed(x),Fixed(64),Fixed(5)};
    std::snprintf(c->m_entityData.name,sizeof(c->m_entityData.name),"Wayfarer%d",id);
    c->m_entityData.hp=30; c->m_entityData.level=5;
    c->m_legacySeal[0]=static_cast<unsigned char>(id);
    return *c;
}
static void stations(World &w,Zone &z,Creature &p) {
    for(auto from:{int64_t(24),int64_t(131000),(int64_t(1)<<45),INT64_MAX-1000}) {
        unsigned shrines=0,caches=0;
        for(int k=0;k<1000;++k) {
            auto f=from+k;
            bool shrine=deep::shrine(1974,f),cache=deep::cache(1974,f);
            check(!shrine || !cache,"no cache overlaps a shrine");
            shrines+=shrine;caches+=cache;
        }
        check(shrines>1 && caches>1,"rest and supplies present across depth ranges");
    }
    land::ScarLedger ledger;ledger.active=ledger.deepest=25;ledger.anchor=10;
    const auto key=traveler::key("nova/living-world/scar/",p.m_legacySeal.data());
    check(w.m_database.write(key,reinterpret_cast<const char*>(&ledger),sizeof(ledger)),"seed descent");
    z.m_scarBasin=25;z.m_scarGate=1;
    Zone::Object marker{};Interaction touch{};std::memcpy(touch.homeOwner,p.m_legacySeal.data(),p.m_legacySeal.size());
    ServerUpdates out;
    auto operate=[&](land::ScarStation role) {
        const int choice=role==land::ScarStation::Shrine?deep::RestHere:deep::PackStores;
        const auto floor=z.m_scarInstance?z.m_scarInstance:z.m_scarBasin;
        touch.homeRevision=deep::StationMark+choice;
        touch.pickupKey=deep::stationStamp(floor,choice,role==land::ScarStation::Shrine?0:deep::FullStores);
        land::abyssStation(w,z,p,touch,out,marker,role,z.m_scarBasin,ledger,land::CrownPlan{});
    };
    operate(land::ScarStation::Shrine);
    check(out.scarPassages.back().move==1 && out.pickedUpItems.empty(),"keeper seals first shrine");
    z.m_scarGate=2;
    operate(land::ScarStation::Shrine);
    check(out.scarPassages.back().anchor==25 && z.m_items.size()==1 && z.m_items.back().reservedId==p.m_id && out.pickedUpItems.empty() && p.m_entityData.hp==p.maxHP(),"rest and personal first relic");
    check(traveler::load(w.m_database,key,ledger) && ledger.anchor==25,"rest anchor persisted");
    w.m_abyssParty.reset();
    operate(land::ScarStation::Shrine);
    check(z.m_items.size()==1,"reloaded shrine grants relic once");
    ledger.anchor=ledger.deepest=500;
    operate(land::ScarStation::Shrine);
    check(out.scarPassages.back().anchor==500,"earlier shrine reports deepest anchor");
    ledger.active=ledger.deepest=z.m_scarInstance=(int64_t(1)<<44)+7;
    operate(land::ScarStation::Cache);
    check(out.scarPassages.back().move==2,"cache waits for absolute page");
    z.m_scarPageLoaded=true;
    operate(land::ScarStation::Cache);
    check(out.scarPassages.back().depth==ledger.active && z.m_items.size()==5 && out.pickedUpItems.empty(),"absolute cache grants three draughts and broth");
    operate(land::ScarStation::Cache);
    check(out.scarPassages.back().move==1 && z.m_items.size()==5 && out.pickedUpItems.empty(),"empty cache receipt");
    auto page=[&](int oldStations){
        BytesIO bytes;
        int zero=0;land::putPage(bytes,land::pageMagic);land::putPage(bytes,z.m_scarInstance);
        for(int i=0;i<3;++i) land::putPage(bytes,zero);
        land::putPage(bytes,oldStations);
        for(int i=0;i<oldStations;++i) { unsigned char state=7;land::putPage(bytes,state); }
        return w.m_database.write(land::pageKey(z),bytes.m_data.data(),bytes.size());
    };
    z.m_objects.resize(2);z.m_scarStationsCount=2;
    z.m_objects[1].unused38=land::ScarMark|int(land::ScarStation::Cache);
    check(page(1) && land::restorePage(w,z) && z.m_objects[0].active==7,"pre-expansion station page restores");
    z.m_objects[1].unused38=0;
    check(!land::restorePage(w,z),"unrelated page mismatch stays locked");
    check(page(2) && land::restorePage(w,z),"current station layout restores");
    z.m_scarStationsCount=0;z.m_objects.clear();z.m_items.clear();z.m_scarBasin=0;z.m_scarInstance=0;
    std::puts("PASS four depth ranges, guarded rest, health and relic, deepest anchor, absolute cache and old station pages.");
}
static void instruments(World &w,Zone &z,Creature &p) {
    ServerUpdates out;Interaction use{};
    p.m_entityData.equipment.special.category=ItemCategorySpecial;
    p.m_entityData.equipment.special.id=lifeway::LuteItem;
    std::memcpy(use.homeOwner,p.m_legacySeal.data(),p.m_legacySeal.size());
    auto &keeper=actor(w,12,HostilityFriendlyNpc,66);
    keeper.m_entityData.classType=ClassInnkeeper;
    auto &guest=actor(w,13,HostilityPlayer,65);
    auto &neighbor=actor(w,14,HostilityFriendlyNpc,65);
    neighbor.m_entityData.race=0;neighbor.m_entityData.classType=ClassWarrior;
    w.m_time=19*3600000; w.m_clock=10000;
    unsigned performance=0;
    auto play=[&](int interruption) {
        ++performance;out=ServerUpdates{};
        use.type=static_cast<InteractionType>(lifeway::PerformBegin);
        use.position={lifeway::Lute,lifeway::PlainCall,0};use.homeRevision=performance;
        for(int beat=0;beat<lifeway::Beats;++beat) {
            use.pickupKey=beat;lifeway::command(w,p,use,out);
            if(beat==2 && interruption==1) guest.m_entityData.currentAbility=AbilityNone;
            if(beat==2 && interruption==2) p.m_entityData.position[0]+=Fixed(3);
            lifeway::tick(w,p,520,out);
            if(beat==3 && interruption==1) guest.m_entityData.currentAbility=AbilitySit;
            if(beat==3 && interruption==2) p.m_entityData.position[0]-=Fixed(3);
            w.m_clock+=520;
        }
        use.type=static_cast<InteractionType>(lifeway::PerformEnd);use.pickupKey=17;
        lifeway::command(w,p,use,out);
        w.m_clock+=1000;
    };
    play(0);
    check(out.scarPassages.size()==1 && out.scarPassages.back().reply==lifeway::ConcertPage &&
        out.scarPassages.back().move==3 && out.scarPassages.back().discoveries==2,"two townsfolk witnessed the set");
    check(z.m_items.size()==2,"one purse and one house instrument");
    play(0);check(z.m_items.size()==2,"no repeat purse or house instrument");
    neighbor.m_entityData.position[0]=Fixed(95);
    play(0);check(out.scarPassages.size()==1 && out.scarPassages.back().discoveries==1,"keeper hears a quiet inn");
    keeper.m_entityData.position[0]=Fixed(95);
    z.m_objects.emplace_back();auto &fire=z.m_objects.back();
    fire.type=StaticObjectCampfire;fire.position=p.m_entityData.position;fire.size={1.f,1.f,1.f};
    z.m_cells[8+8*32].emplace_back(&fire,plasma::Vector<3,int>(0,0,0));
    guest.m_entityData.currentAbility=AbilitySit;
    play(0);check(out.scarPassages.size()==2 && out.scarPassages.back().player==guest.m_id &&
        out.scarPassages.back().reply==lifeway::HeardSetPage,"seated traveler hears full song");
    play(1);check(out.scarPassages.empty(),"leaving mid-song forfeits guest receipt");
    play(2);check(out.scarPassages.empty(),"performer cannot leave and resume");
    guest.m_entityData.currentAbility=AbilityNone;
    play(0);check(out.scarPassages.empty(),"practice with no audience stays private");
    z.m_cells[8+8*32].clear();z.m_objects.clear();
    std::puts("PASS tavern crowd, empty inn, daily tips, one permanent house instrument, seated camp audience, interrupted sets and private practice.");
}
static void weapons(World &w,Creature &p) {
    std::set<Zone*> changed;ServerUpdates out;
    auto &hand=p.m_entityData.equipment.weaponRight;
    const Item a=spirits::forge(5,ClassWarrior,spirits::FromAny,34);
    const Item b=spirits::forge(5,ClassMage,spirits::FromAny,983);
    const auto root=traveler::key("nova/weapon-spirit/v1/",p.m_legacySeal.data())+"/";
    auto key=[&](const Item &item){return root+std::to_string(spirits::signature(item));};
    auto points=[&](const Item &item) {
        BytesIO bytes;bool found=false;int version=0,total=0;
        check(w.m_database.readOptional(key(item),bytes,found) && found && bytes.size()==40,"weapon book present");
        bytes.read(&version,4);bytes.read(&total,4);check(version==1,"weapon ledger version");return total;
    };
    hand=a;spirits::tick(w,p,1000,out,changed);
    hand=b;spirits::tick(w,p,1000,out,changed);
    check(points(a)==6 && points(b)==6,"each blade remembers the country");
    Creature foe(81);foe.m_entityData.hostilityType=HostilityEnemy;foe.m_entityData.level=5;
    spirits::witness(w,p,foe,spirits::SourceNone,out);w.m_database.flushLater();w.m_spiritLedger.reset();
    check(points(b)==7,"one ordinary encounter survives release");
    spirits::tick(w,p,1000,out,changed);check(points(b)==7,"returning to country is not counted twice");
    check(w.m_database.write(key(b),"old",3),"write unreadable record");w.m_spiritLedger.reset();
    spirits::witness(w,p,foe,spirits::SourceNone,out);
    BytesIO bytes;bool found=false;check(w.m_database.readOptional(key(b),bytes,found) && found && bytes.size()==3,"damaged weapon record kept");
    std::puts("PASS independent weapon travel, partial combat memory, cold reload and damaged ledger.");
}
int main() {
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    check(w.m_database.open("expedition-test.db"),"scratch database");
    w.m_name="expedition-fixture";w.m_livingGeography=true;w.m_hasMarketWard=true;w.m_marketTerritories=7;
    auto *region=new Region;auto *zone=new Zone;
    w.m_regions[0][0]=region;region->m_zones[0][0]=zone;
    for(int y=56;y<=72;++y) for(int x=56;x<=72;++x) {
        auto &f=zone->m_fields[y*256+x];f.m_baseZ=2;f.resize(1,0);
        f.m_blocks[0]=Block(plasma::Vector<3,unsigned char>(60,70,80),BlockRock);
    }
    auto &p=actor(w,11,HostilityPlayer,64);
    stations(w,*zone,p);instruments(w,*zone,p);weapons(w,p);
}
