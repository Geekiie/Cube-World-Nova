// Start with the seed-2015 sea generation and its actual cloned Perch behavior.
// Exercise live lure selection, the other member of the school, and recovery.
#include "cube/Behavior.h"
#include "cube/Interaction.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/Spawn.h"
#include "cube/WollayFishing.h"
#include "cube/WorldBlocks.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#if __has_include("cube/AnglersBook.h")
#include "bank_catch_cases.h"
#endif

using namespace cube;
using Point=plasma::Vector<3,Fixed>;

int main() {
#if __has_include("cube/AnglersBook.h")
    checkBankCatch();
#endif
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world;
    w.m_spriteManager.loadSprites("");
    w.setup(2015,"recovery",LayoutSource::RegionalHost);
    w.generateZone(32560,32808);
    auto *zone=w.zone(32560,32808);
    assert(zone);
    Spawn *perchSpawn=nullptr;
    for(auto *spawn:zone->m_spawns) {
        if(spawn && spawn->questZone[2]==(angling::FishTag|angling::Perch)) {
            perchSpawn=spawn;break;
        }
    }
    assert(perchSpawn && perchSpawn->m_behavior);
    auto prepare=[&](long long id){
        auto *fish=new Creature(id);w.m_creatures[id]=fish;
        auto &e=fish->m_entityData;e.race=perchSpawn->race;e.questZone=perchSpawn->questZone;
        e.hostilityType=perchSpawn->hostilityType;
        fillAppearance(e.race,e.appearance,nullptr);e.hp=fish->maxHP();
        e.position=perchSpawn->position;e.origin=e.position;
        fish->m_behavior=perchSpawn->m_behavior->clone();
        return fish;
    };
    auto &first=*prepare(9);auto &other=*prepare(10);
    other.m_entityData.position[0]+=Fixed(.75f);other.m_entityData.origin=other.m_entityData.position;
    auto &p=*new Creature(1);w.m_creatures[1]=&p;
    auto &e=p.m_entityData;e.race=RaceHumanMale;e.hostilityType=HostilityPlayer;
    fillAppearance(e.race,e.appearance,nullptr);e.hp=p.maxHP();
#ifdef NOVA_SHARED_CASTS
    e.equipment.special.category=ItemCategorySpecial;e.equipment.special.id=angling::ReedRod;
#endif
    const Point lure=first.m_entityData.position;
    e.position=lure+Point(0,0,3.f);
    auto cast=[&](const Point &spot){
        p.m_line=angling::Line{};p.m_line.active=true;p.m_line.longRod=true;
        p.m_line.lure=spot;p.m_line.depth=2;p.m_line.age=950;
#ifdef NOVA_SHARED_CASTS
        p.m_line.ice=perchSpawn->questZone[0]==angling::IceHole;
#endif
    };
    cast(lure);
    std::set<Zone*> changed;
#ifdef NOVA_SHARED_CASTS
    const auto initial=p.m_line;
    const float otherHP=other.m_entityData.hp;
    other.m_entityData.hp=0;
    auto &rival=*new Creature(22);w.m_creatures[rival.m_id]=&rival;rival.m_entityData=e;
    Point nearBait,farBait;
    bool found=false;
    for(const Point &axis:{Point(1,0,0),Point(0,1,0),Point(-1,0,0),Point(0,-1,0)}) {
        bool water=true;
        for(int i=-4;i<=3;++i) {
            const auto at=toBlock(lure+axis*Fixed(i));
            water=water && w.getBlock(at[0],at[1],at[2],zone).blockType()==BlockWater;
        }
        if(water){nearBait=lure+axis*Fixed(2);farBait=lure-axis*Fixed(4);found=true;break;}
    }
    assert(found);
    ServerUpdates competition;
    Point firstApproach;
    for(const bool reverse:{false,true}) {
        first.m_entityData.position=lure;first.m_shoalTurnMs=0;
        p.m_line=initial;rival.m_line=initial;
        p.m_line.lure=farBait;rival.m_line.lure=nearBait;
        const std::list<Creature*> players=reverse?std::list<Creature*>{&rival,&p}:std::list<Creature*>{&p,&rival};
        angling::tick(w,players,160,competition,changed);
        assert(rival.m_line.approaching==first.m_id && !p.m_line.approaching && !first.m_fishingOwner);
        const plasma::Vector<3,float> approach(first.m_entityData.position-lure);
        assert(approach.length()>.05f);
        if(reverse)assert(firstApproach==first.m_entityData.position);
        firstApproach=first.m_entityData.position;
    }
    Interaction cut{};cut.pickupKey=angling::Cut;cut.position={0,1000,0};
    angling::input(w,rival,cut,competition,changed);
    angling::tick(w,{&rival,&p},160,competition,changed);
    assert(!rival.m_line.active && p.m_line.approaching==first.m_id && !first.m_fishingOwner);
    const auto postCut=first.m_entityData.position;
    p.m_entityData.equipment.special.id=0;
    angling::tick(w,{&p,&rival},160,competition,changed);
    assert(!p.m_line.active && first.m_entityData.position==postCut);
    p.m_entityData.equipment.special.id=angling::ReedRod;
    // Two baits at the same distance. A daytime perch prefers a plain morsel;
    // after dark the luminous one carries. Swapping the light changes the fish's choice.
    const int oldTime=w.m_time;
    for(const bool dark:{false,true})for(const bool firstGlows:{false,true}) {
        first.m_entityData.position=lure;first.m_shoalTurnMs=0;
        w.m_time=(dark?22:12)*3600000;
        p.m_line=initial;rival.m_line=initial;
        p.m_line.lure=nearBait;rival.m_line.lure=lure-(nearBait-lure);
        p.m_line.luminous=firstGlows;rival.m_line.luminous=!firstGlows;
        angling::tick(w,{&p,&rival},160,competition,changed);
        assert((p.m_line.approaching==first.m_id)==(dark==firstGlows));
        assert((rival.m_line.approaching==first.m_id)==(dark!=firstGlows));
    }
    w.m_time=oldTime;rival.m_line=angling::Line{};
    // The wire carries the morsel at depth. Only the cork changes height when a fish nibbles.
    angling::RodCue cue;cue.lure=nearBait;cue.flags=angling::GlowBait|angling::SurfaceCork|(3<<10);
    const float dryFloat=angling::corkLift(cue);
    cue.flags|=angling::DippedCork;
    assert(std::abs(dryFloat-angling::corkLift(cue)-.25f)<.001f && cue.lure==nearBait && dryFloat>2.f);
    first.m_entityData.position=lure;first.m_shoalLureMs=first.m_shoalTurnMs=0;
    other.m_entityData.hp=otherHP;p.m_line=initial;
#endif
    auto advance=[&] {
        ServerUpdates out;
        first.m_behavior->Update(&first,&w,160,&out);
        if(other.m_entityData.hp>0)other.m_behavior->Update(&other,&w,160,&out);
#ifdef NOVA_SHARED_CASTS
        angling::tick(w,{&p},160,out,changed);
#else
        angling::tick(w,p,160,out,changed);
#endif
    };
    advance();
    assert(p.m_line.biting==first.m_id || p.m_line.biting==other.m_id);
    auto &missed=p.m_line.biting==first.m_id?first:other;
    auto &neighbour=&missed==&first?other:first;
#ifdef NOVA_OWNED_NIBBLE
    assert(missed.m_fishingOwner==p.m_id);
    auto &second=*new Creature(2);w.m_creatures[2]=&second;
    second.m_entityData=e; second.m_line=p.m_line;
    second.m_line.biting=0; second.m_line.biteAt=0;
    ServerUpdates shared;
    const float neighbourHP=neighbour.m_entityData.hp;
    neighbour.m_entityData.hp=0;
#ifdef NOVA_SHARED_CASTS
    angling::tick(w,{&p,&second},160,shared,changed);
#else
    angling::tick(w,second,160,shared,changed);
#endif
    assert(!second.m_line.biting && missed.m_fishingOwner==p.m_id);
    // A late click by another player cannot claim somebody else's bite.
    second.m_line.biting=missed.m_id; second.m_line.biteAt=second.m_line.age-300;
    Interaction snag{}; snag.pickupKey=angling::Pull;snag.position={0,1000,0};
    angling::input(w,second,snag,shared,changed);
    assert(!second.m_line.hooked && missed.m_fishingOwner==p.m_id);
    second.m_line.active=false; neighbour.m_entityData.hp=neighbourHP;
    const int priorTag=missed.m_entityData.questZone[2],priorTime=w.m_time;
    missed.m_entityData.questZone[2]=angling::FishTag|angling::Storm;
    w.m_time=8*3600000; // Thunder is absent, the same water still physically fits.
    assert(angling::stay(w,missed));
    p.m_line.active=false;assert(!angling::stay(w,missed));p.m_line.active=true;
    w.m_time=priorTime;missed.m_entityData.questZone[2]=priorTag;
#endif
    const Point before=missed.m_entityData.position;
    while(p.m_line.biting==missed.m_id)advance();
    for(int i=0;i<22 && !p.m_line.biting;++i)advance();
    assert(p.m_line.biting==neighbour.m_id);
    const auto dart=plasma::Vector<3,float>(missed.m_entityData.position-before);
    assert(dart.length()>.35f && angling::stay(w,missed));
    neighbour.m_entityData.hp=0;
    cast(missed.m_entityData.position);advance();assert(!p.m_line.biting);
    for(int i=0;i<60 && !p.m_line.biting;++i)advance();
    assert(p.m_line.biting==missed.m_id);
    std::printf("Missed fish %lld travelled %.2f blocks, neighbour %lld fed, recovered fish %lld fed again.\n",
                missed.m_id,dart.length(),neighbour.m_id,p.m_line.biting);
}
