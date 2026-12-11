// Exercise two travelers who visit separate logical Scar floors, later moving
// an old expedition onto fresh terrain while the other traveler occupies its
// original location. The extreme anchors are fixture preparation.
#include "cube/World.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include "cube/Spawn.h"
#include "cube/TravelerIdentity.h"
#include "cube/ScarAtlas.h"
#include "cube/WollayScar.h"
#ifdef NOVA_SCAR_VISIBLE_LIFT
#include "cube/ScarWindingGear.h"
#endif
#ifdef NOVA_SCAR_WORKING_STRATA
#include "cube/ScarStrata.h"
#endif
#include "cube/CavernGuard.h"
#include "cube/Fieldcraft.h"
#include "cube/TownDepths.h"
#ifdef NOVA_SCAR_SEPARATE_LANDINGS
#include "cube/ScarThreshold.h"
#endif
#include <cassert>
#include <cstdio>
#include <memory>
using namespace cube;
using namespace cube::wollay;
using Depth=scar_atlas::Depth;
using Point=plasma::Vector<3,Fixed>;

#ifdef NOVA_SCAR_LAMP_COURTS
static void verifyLamps(World &world,Zone &room) {
    const int cx=room.m_position[0]*256+128,cy=room.m_position[1]*256+128;
    int fitted=0;
    assert(room.m_scarWickCount>=3 && room.m_scarWickCount<=int(sizeof(room.m_scarWicks)/sizeof(*room.m_scarWicks)));
    for(const auto &lamp:room.m_plants) {
        if(!(lamp.flags&(1<<PlantFlagUndergroundLamp)))continue;
        bool matched=false;
        for(int i=0;i<room.m_scarWickCount;++i) {
            const auto &wick=room.m_scarWicks[i];
            const int x=cx+wick[0],y=cy+wick[1],z=room.m_scarBed+wick[2];
            if(int(lamp.position[0])!=x || int(lamp.position[1])!=y || int(lamp.position[2])!=z-1)continue;
            Field &field=room.m_fields[(128+wick[1])*256+128+wick[0]];
            assert(field.m_blocks[z-2-field.m_baseZ].isSolid());
            assert(field.m_blocks[z-1-field.m_baseZ].blockType()==BlockAir);
            assert(field.m_blocks[z-field.m_baseZ].blockType()==BlockAir);
            assert(field.m_blocks[z+1-field.m_baseZ].blockType()==BlockAir);
            assert(lamp.type==PlantLantern02 && (lamp.flags&(1<<PlantFlagEmissive)));
            lightScar(room,field,x,y);
            assert(field.m_blocks[z-field.m_baseZ].color[0]>=221);
            assert(town_depths::inScarChamber(&room,lamp.position));
            auto above=lamp.position;above[2]+=Fixed(128);
            assert(!town_depths::inScarChamber(&room,above));
            plasma::Vector<4,float> front{},back{},fog{};
            const float visibility=town_depths::light(world,lamp.position,front,back,fog);
            assert(visibility>=.55f && visibility<=.78f && back[0]>.2f);
            matched=true;break;
        }
        assert(matched);++fitted;
    }
    assert(fitted==room.m_scarWickCount);
    std::printf("Basin %lld biome %d: %d grounded indoor lanterns, local emission and open-air boundary passed.\n",
                (long long)room.m_scarInstance,room.m_scarBiome,fitted);
}
#endif

#ifdef NOVA_SCAR_ABSOLUTE_PRESSURE
static float verifyDepth(World &w,const Zone &room,Depth logical,Creature *traveler=nullptr) {
    const Spawn *keeper=nullptr;int slot=-1;
    for(int i=0;i<int(room.m_spawns.size());++i){
        const auto *s=room.m_spawns[i];
        if(!scarCombat(s->questZone[2]))continue;
        const bool boss=s->questZone[2]==ScarGuardian;
        const auto budget=guard::scarBudget(logical,boss);
        assert(s->multipliers.hp==budget.hp && s->multipliers.damage==budget.damage &&
               s->multipliers.armor==budget.defense && s->multipliers.resistance==budget.defense);
        if(boss){keeper=s;slot=i;}
    }
    assert(keeper);
    Creature body(431);auto &e=body.m_entityData;e.questZone=keeper->questZone;e.level=keeper->level;
    e.race=keeper->race;e.multipliers=keeper->multipliers;e.appearance=keeper->appearance;
    e.position=keeper->position;e.position[2]+=Fixed(e.appearance.size[2]*.5f);
    e.hostilityType=HostilityEnemy;e.spawnSlot={room.m_position[0],room.m_position[1],slot};e.hp=body.maxHP();
    assert(scarCombatDepth(w,body)==logical);
    if(traveler) {
        // Keep the traveler away from this test hit until the second warning
        // needs a live target. Both strength and control run in real terrain.
        body.m_aggro[traveler->m_id]=1;
        body.m_fieldcraftOrigin=keeper->position;body.m_fieldcraftAim=keeper->position+Point(5,0,0);
        const int clock=w.m_time;
        const auto before=traveler->m_entityData.position;
        const auto h=traveler->m_entityData.hp;
        for(bool expected:{false,true}) {
            while(guard::returningShock(logical,scar_atlas::fault(((std::uint64_t(std::uint32_t(w.m_day))<<32)|
                  std::uint32_t(w.m_time))^std::uint64_t(body.m_id)))!=expected)++w.m_time;
            body.m_cavernBeat=1;body.m_fieldcraftTime=1;
            ServerUpdates out;std::set<Zone*> changes;
            fieldcraft::encounter(w,body,2200,out,changes);assert(!out.sounds.empty());
            assert((body.m_cavernBeat==3)==expected);
            if(expected) {
                assert(body.m_fieldcraftTime==-760);
                traveler->m_entityData.position=keeper->position;
                // Stand inside the quiet center and hear the full delayed
                // warning. The opening is the same width as on the first page.
                traveler->m_entityData.position[2]+=Fixed(traveler->m_entityData.appearance.size[2]*.5f);
                fieldcraft::encounter(w,body,760,out,changes);
                fieldcraft::encounter(w,body,120,out,changes);
                assert(body.m_fieldcraftTime==120 && body.m_cavernBeat==3);
                fieldcraft::encounter(w,body,1800,out,changes);
                assert(body.m_cavernBeat==0 && body.m_fieldcraftTime<0 &&
                       traveler->m_entityData.hp==h);
                traveler->m_entityData.position=before;
            } else assert(body.m_cavernBeat==0);
        }
        w.m_time=clock;
    }
    return keeper->multipliers.hp;
}
#endif

int main() {
    auto server=std::make_unique<World>(nullptr,false);
    auto &w=*server;
    w.m_spriteManager.loadSprites("");
    w.setup(2015,"strata",LayoutSource::TradingHost);
    assert(w.m_database.open(":memory:"));
    auto crown=crownPlan(w.m_generationSeed,true);
    auto center=crownWorld(crown,0,0);
    w.generateZone(center.u/256,center.v/256);
    Zone &city=*w.zone(center.u/256,center.v/256);
    const Depth first=ScarSlots+1;
    const auto preferred=scar_atlas::fault(first)%scar_atlas::berths;
    Depth other=(INT64_C(1)<<53)+1;
    while(scar_atlas::fault(other)%scar_atlas::berths!=preferred)++other;
    const char cleared=1;
    assert(w.m_database.write("nova/scar/guardian/1",&cleared,1));
    auto person=[&](int id,Depth anchor)->Creature &{
        auto &p=*new Creature(id);
        w.m_creatures[id]=&p;
        p.m_playerData=new Creature::PlayerData;
        p.m_entityData.hostilityType=HostilityPlayer;
        p.m_entityData.level=100;
        p.m_entityData.hp=p.maxHP();
        p.m_legacySeal[0]=static_cast<unsigned char>(id);
        ScarLedger book;
        book.anchor=book.deepest=anchor;
        const auto key=traveler::key("nova/living-world/scar/",p.m_legacySeal.data());
        assert(w.m_database.write(key,reinterpret_cast<const char*>(&book),sizeof(book)));
        return p;
    };
    auto &ash=person(1,first),&jun=person(2,other);
    auto use=[&](Creature &p,Zone &room,ScarStation which) {
        Interaction button;
        button.type=InteractionUseObject;
        std::copy(p.m_legacySeal.begin(),p.m_legacySeal.end(),button.homeOwner);
        for(int i=0;i<int(room.m_objects.size());++i)if(room.m_objects[i].unused38==(ScarMark|int(which))) {
            p.m_entityData.position=room.m_objects[i].position;
            button.position={room.m_position[0],room.m_position[1],i};
            ServerUpdates out;
            operateScar(w,room,p,button,out);
            assert(!out.scarPassages.empty());
            return out.scarPassages.back();
        }
        assert(false);
        return ServerUpdates::ScarPassage{};
    };
    auto where=[&](const Creature &p)->Zone &{
        auto v=p.m_entityData.position;
        auto *room=w.zone(int(v[0])/256,int(v[1])/256);
        assert(room);
        return *room;
    };
    auto found=[&](const Zone &room,int mark)->const Zone::ZoneItem *{
        for(const auto &drop:room.m_items)if(drop.item.modifier==mark)return &drop;
        return nullptr;
    };
    assert(use(ash,city,ScarStation::Mouth).depth==first);
    Zone &one=where(ash);
    auto physical=one.m_position;
#ifdef NOVA_SCAR_SEPARATE_LANDINGS
    const Zone::Object *station=nullptr;
    for(const auto &object:one.m_objects)
        if(object.unused38==(ScarMark|int(ScarStation::Exit))){station=&object;break;}
    assert(station);
    const auto keepJun=jun.m_entityData.position;
    const auto keepSize=jun.m_entityData.appearance.size;
    for(float height:{1.6f,2.16f,2.65f}) {
        jun.m_entityData.appearance.size={.9f,.9f,height};
        Point forJun;
        assert(scar_threshold::landing(w,*station,jun,3,forJun));
        auto separation=plasma::Vector<3,float>(forJun-ash.m_entityData.position);
        assert(separation[0]*separation[0]+separation[1]*separation[1]>=2.25f);
        assert(!w.isBlocked(forJun,jun.m_entityData.appearance.size,true));
        const auto foot=int(forJun[2]-Fixed(height*.5f));
        assert(w.getBlock(int(forJun[0]),int(forJun[1]),foot-1,nullptr).isSolid());
        assert(w.getBlock(int(forJun[0]),int(forJun[1]),foot,nullptr).blockType()==BlockAir);
    }
    jun.m_entityData.position=keepJun;jun.m_entityData.appearance.size=keepSize;
#endif
    assert(one.m_scarInstance==first && one.m_scarPageLoaded && one.m_scarGate==1);
#ifdef NOVA_SCAR_WORKING_STRATA
    {
        assert(one.m_scarVoiceFitted);
        const auto &air=one.m_scarVoiceAir,&face=one.m_scarVoiceFace;
        assert(w.getBlock(air[0],air[1],air[2],&one).blockType()==BlockAir);
        assert(w.getBlock(face[0],face[1],face[2],&one).isSolid());
        assert(std::abs(air[0]-face[0])+std::abs(air[1]-face[1])==1 && air[2]==face[2]);
        const Point source{Fixed(air[0])+.5f,Fixed(air[1])+.5f,Fixed(air[2])+.5f};
        auto oldAsh=ash.m_entityData.position,oldJun=jun.m_entityData.position;
        auto aheadA=ash.sightPosition()-oldAsh,aheadJ=jun.sightPosition()-oldJun;
        ash.m_entityData.position=source-aheadA;jun.m_entityData.position=source-aheadJ;
        auto when=w.m_clock;
        ServerUpdates heard;
        wollay::soundScarWork(w,one,50,heard);
        w.m_clock+=2700;
        wollay::soundScarWork(w,one,50,heard);
        wollay::soundScarWork(w,one,50,heard);
        assert(heard.sounds.size()==1);
        auto district=((one.m_scarBasin-1)/10)%10;
        assert(heard.sounds.back().sound==scar_strata::FirstVoice+district &&
               (heard.sounds.back().position==plasma::Vector<3,float>(source)));
        w.m_clock+=scar_strata::interval(one.m_scarKey,district)+100;
        auto original=w.getBlock(face[0],face[1],face[2],&one);
        w.setBlock(face[0],face[1],face[2],Block({0,0,0},BlockAir),&one);
        wollay::soundScarWork(w,one,50,heard);
        assert(heard.sounds.size()==1);
        w.setBlock(face[0],face[1],face[2],original,&one);
        ash.m_entityData.position=oldAsh;jun.m_entityData.position=oldJun;w.m_clock=when;
    }
#endif
#ifdef NOVA_SCAR_LAMP_COURTS
    verifyLamps(w,one);
#endif
    assert(use(ash,one,ScarStation::Deeper).reply==int(ScarReply::Guardian));
    const int cx=physical[0]*256+128,cy=physical[1]*256+128;
    constexpr int pageMark=58001,surfaceMark=58002;
    auto drop=[&](int mark,int height) {
        Zone::ZoneItem d;
        d.rotation=0;d.item.category=ItemCategoryLamp;d.item.level=1;d.item.modifier=mark;
        d.position={Fixed(cx-76)+.5f,Fixed(cy+42)+.5f,Fixed(height)};
        one.m_items.push_back(d);
    };
    drop(pageMark,one.m_scarBed+7);
    drop(surfaceMark,one.m_scarBed+one.m_scarCeiling+64);
    const int key=one.m_scarPeopleFirst;
    assert(one.m_scarPeopleCount>=2 && key>=0);
    one.m_spawns[key]->respawnTimeRemaining=13579;
    Zone::CubeChange cut;
    cut.position={cx-76,cy+42,one.m_scarBed+3};
    cut.day=w.m_day;cut.block=Block({73,111,191},BlockBuilding);
    assert(one.recordBlock(cut));
    one.m_modified=true;
    // Invoke the same callback that a slain native guardian dispatches. No
    // claim of physically fighting an extreme-level encounter is made here.
    Creature guardian(300);
    guardian.m_entityData.questZone={one.m_scarBasin,one.m_scarBiome,ScarGuardian};
    int keeperIndex=key;
    while(keeperIndex<key+one.m_scarPeopleCount && one.m_spawns[keeperIndex]->questZone[2]!=ScarGuardian)++keeperIndex;
    assert(keeperIndex<key+one.m_scarPeopleCount);
    guardian.m_entityData.spawnSlot={physical[0],physical[1],keeperIndex};
#ifdef NOVA_SCAR_VISIBLE_LIFT
    ServerUpdates hoist;
    turnScarShutters(w,one,&hoist);
    assert(one.m_scarLiftFrame==0 && hoist.blocks.empty());
    int sill=0;for(const auto &lever:one.m_objects)
        if(lever.unused38==(ScarMark|int(ScarStation::Deeper)))sill=int(lever.position[2])-1;
    const int door=cx+scar_gear::gateX;assert(w.getBlock(door,cy,sill+2,&one).isSolid());
#endif
    clearScarBoss(w,guardian);
#ifdef NOVA_SCAR_VISIBLE_LIFT
    const auto formerly=jun.m_entityData.position;
    jun.m_entityData.position={Fixed(door)+.5f,Fixed(cy+6)+.5f,Fixed(sill+7)+.5f};
    turnScarShutters(w,one,&hoist);assert(one.m_scarLiftFrame==0 && hoist.blocks.empty());
    jun.m_entityData.position=formerly;
    for(int frame=1;frame<=scar_gear::rise;++frame){
        w.m_clock+=185;turnScarShutters(w,one,&hoist);assert(one.m_scarLiftFrame==frame);
    }
    for(int dy=-3;dy<=3;++dy)for(int h=1;h<=6;++h)
        assert(w.getBlock(door,cy+dy,sill+h,&one).blockType()==BlockAir);
    assert(!hoist.blocks.empty() && hoist.sounds.size()==2 && hoist.particles.size()==2);
    const auto once=hoist.blocks.size();w.m_clock+=210;turnScarShutters(w,one,&hoist);
    assert(once==hoist.blocks.size() && w.getBlock(door,cy+6,sill+3,&one).isSolid());
#endif
    assert(one.m_scarGate==2 && use(ash,one,ScarStation::Exit).move);
    w.removeZone(physical[0],physical[1]);
    // A full slot table forces real reclamation. Nobody is occupying this
    // old chamber, so the traveler with the colliding first choice gets it.
    for(int i=0;i<scar_atlas::berths;++i)if(!w.m_scarAtlas.depths[i])
        assert(w.m_scarAtlas.assign(i,1000000+i));
    assert(use(jun,city,ScarStation::Mouth).depth==other);
    auto &two=where(jun);
    assert(two.m_position==physical && two.m_scarInstance==other && two.m_scarGate==1);
#ifdef NOVA_SCAR_LAMP_COURTS
    verifyLamps(w,two);
#endif
    assert(!found(two,pageMark) && found(two,surfaceMark));
    assert(use(jun,two,ScarStation::Deeper).reply==int(ScarReply::Guardian));
#ifdef NOVA_SCAR_ABSOLUTE_PRESSURE
    const float farGuardian=verifyDepth(w,two,other);
#endif
    const auto secondRock=two.m_scarKey;
    assert(use(ash,city,ScarStation::Mouth).depth==first);
    auto &returned=where(ash);
    assert(returned.m_position!=physical && returned.m_scarInstance==first && returned.m_scarGate==2);
#ifdef NOVA_SCAR_VISIBLE_LIFT
    ServerUpdates restored;turnScarShutters(w,returned,&restored);
    assert(returned.m_scarLiftFrame==scar_gear::rise && restored.sounds.empty());
#endif
    assert(where(jun).m_scarInstance==other && returned.m_scarKey!=secondRock);
    const auto *keepsake=found(returned,pageMark);
    assert(keepsake && !found(returned,surfaceMark));
    assert(int(keepsake->position[0])==returned.m_position[0]*256+128-76 &&
           int(keepsake->position[2])==returned.m_scarBed+7);
    assert(returned.m_spawns[returned.m_scarPeopleFirst]->respawnTimeRemaining==13579);
    bool originalCut=false;
    for(const auto &record:returned.m_blockChanges)
        originalCut|=record.position[0]==int(keepsake->position[0]) &&
                     record.position[1]==int(keepsake->position[1]) &&
                     record.position[2]==returned.m_scarBed+3 && record.block.type==cut.block.type &&
                     record.block.color==cut.block.color;
    assert(originalCut);
    const auto moved=returned.m_position;
    assert(use(ash,returned,ScarStation::Exit).move);
    w.removeZone(moved[0],moved[1]);
    w.m_scarAtlas={};w.m_scarAtlasReady=false;
    assert(use(ash,city,ScarStation::Mouth).depth==first);
    auto &cold=where(ash);
    assert(cold.m_position==moved && cold.m_scarGate==2 && found(cold,pageMark));
    assert(use(ash,cold,ScarStation::Deeper).depth==first+1);
    assert(where(ash).m_scarGate==1);
#ifdef NOVA_SCAR_ABSOLUTE_PRESSURE
    const float afterWrap=verifyDepth(w,where(ash),first+1);
    const float atWrap=verifyDepth(w,cold,first);
    const auto edge=scarZoneAt(crown,ScarSlots);w.generateZone(edge.u,edge.v);
    const float edgeBudget=verifyDepth(w,*w.zone(edge.u,edge.v),ScarSlots);
    assert(edgeBudget<atWrap && atWrap<afterWrap && afterWrap<farGuardian);
    // A previous page's 32-bit geological recipe must never lower strength.
    auto &unbroken=where(jun);verifyDepth(w,unbroken,other,&ash);
    for(Depth n:{Depth(131073),Depth(262145),Depth(524289),Depth(1)<<53,INT64_MAX-1}) {
        assert(guard::scarBudget(n,true).hp<=guard::scarBudget(n+1,true).hp);
        const auto boundary=(UINT64_C(1)<<62)+std::uint64_t(n-ScarSlots);
        assert(!guard::returningShock(n,boundary) && guard::returningShock(n+1,boundary));
    }
    std::printf("Keeper HP multipliers at the atlas edge: 131072 = %.6f, 131073 = %.6f, 131074 = %.6f; at %lld = %.6f. Regular/echo rotations, safe eye, cold strength and adjacent 64-bit thresholds passed.\n",edgeBudget,atWrap,afterWrap,(long long)other,farGuardian);
#endif
    auto client=std::make_unique<World>(nullptr,true);
    client->m_spriteManager.loadSprites("");
    client->setup(2015,"",LayoutSource::TradingHost);
    client->generateZone(physical[0],physical[1]);
    assert(receiveDeepScar(*client,physical[0],physical[1],other));
    assert(!currentDeepScar(*client,*client->zone(physical[0],physical[1])));
    restreamDeepScars(*client);
    assert(!client->zone(physical[0],physical[1]));
    client->generateZone(physical[0],physical[1]);
    auto &guest=*client->zone(physical[0],physical[1]);
    assert(currentDeepScar(*client,guest) && guest.m_scarInstance==other && secondRock==guest.m_scarKey);
    assert(!receiveDeepScar(*client,physical[0],physical[1],other));
    std::printf("Seed 2015. Two independent travelers visited %lld and %lld. Cleared page moved from %d,%d to %d,%d with its item, cut and timer; second player retained fresh geology, closed gate and original surface item. Cold chart, descent and guest regeneration passed.\n",
                static_cast<long long>(first),static_cast<long long>(other),physical[0],physical[1],moved[0],moved[1]);
}
