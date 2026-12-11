// Follow the generated fourth-island fish through a short airborne sweep and
// a touchdown, using the same authority handlers as the dedicated game.
#include "cube/Behavior.h"
#include "cube/CreatureIds.h"
#include "cube/Interaction.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/Spawn.h"
#include "cube/WollayFishing.h"
#include "cube/WollayHeights.h"
#include "cube/WorldBlocks.h"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace cube;
using Point=plasma::Vector<3,Fixed>;
int main() {
    using namespace angling;
    const RodVector ahead(1,0,0);
    assert(sweptNetDistance(ahead,{4,0,0},{2,1,.3f})<1);
    assert(sweptNetDistance(ahead,{4,0,0},{2,2,0})>1);
    assert(sweptNetDistance(ahead,{4,0,0},{2,0,1.35f})>1);
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world; w.m_spriteManager.loadSprites("");
    w.setup(2015,"net",LayoutSource::RegionalHost);
    assert(w.m_database.open(":memory:"));
    w.generateZone(32581,32780);auto *zone=w.zone(32581,32780);assert(zone);
#ifdef NOVA_SKY_LEE_BANKS
    assert(w.m_livingGeography && zone->m_skyFloor);
    Creature traveler(42);
    const int x0=zone->m_position[0]*256,y0=zone->m_position[1]*256;
    auto air=[&](int u,int v,int altitude) {
        traveler.m_entityData.position={Fixed(x0+u)+.5f,Fixed(y0+v)+.5f,Fixed(zone->m_skyFloor+altitude)+.5f};
        return heights::airAt(w,traveler);
    };
    int treadCells=0,vanes=0;
    for(int i=0;i<4;++i) {
        const auto bank=heights::bankFrom(i);
#ifdef NOVA_COMPLETE_SKY_TERRACES
        const auto &home=heights::islands[i];
        assert(bank.lastX-bank.firstX>=8 && bank.lastX-bank.firstX>=std::abs(bank.lastY-bank.firstY));
        assert(std::abs(bank.firstX-home.u)<=home.r-2 && bank.firstY==home.v);
        const int countBefore=treadCells;
#endif
        for(int u=bank.firstX;u<=bank.lastX;++u) {
            const int v=heights::bankAxis(bank,u),bed=heights::bankBed(bank,u);
            for(int d=-2;d<=2;++d) {
                assert(w.getBlock(x0+u,y0+v+d,zone->m_skyFloor+bed,zone).isSolid());
                for(int h=1;h<=3;++h)assert(!w.getBlock(x0+u,y0+v+d,zone->m_skyFloor+bed+h,zone).isSolid());
                ++treadCells;
            }
#ifdef NOVA_COMPLETE_SKY_TERRACES
            if(u>bank.firstX)assert(std::abs(v-heights::bankAxis(bank,u-1))<=1);
#endif
            if(u>bank.firstX)assert(std::abs(bed-heights::bankBed(bank,u-1))<=1);
            assert(air(u,v,bed+2).lee);
        }
#ifdef NOVA_COMPLETE_SKY_TERRACES
        const int usable=treadCells-countBefore;
        assert(usable==(bank.lastX-bank.firstX+1)*5 && usable>=45);
        const int stop=bank.lastX-2;
        const auto atRest=air(stop,heights::bankAxis(bank,stop),heights::bankBed(bank,stop)+2);
        assert(atRest.steady && atRest.lee && atRest.lift==48.f);
        std::printf("Shelf %d to %d: %d supported tread cells from (%d,%d) to (%d,%d), active launch two steps inside the fork.\n",
                    i+1,i+2,usable,bank.firstX,bank.firstY,bank.lastX,bank.lastY);
#endif
        const int x=bank.lastX-1,y=heights::bankAxis(bank,x),bed=zone->m_skyFloor+heights::bankBed(bank,x);
        for(int side:{-1,1}) {
            assert(w.getBlock(x0+x+2,y0+y+side*5,bed+4,zone).isSolid());++vanes;
        }
        const auto &next=heights::islands[i+1];
        const auto up=air(next.u-next.r-5,next.v,next.h-7);
        assert(up.steady && up.lee && up.lift==48.f && up.toCenterX==0.f && up.toCenterY==0.f);
        const auto edge=air(next.u-next.r-8,next.v+2,next.h-7);
        assert(edge.toCenterX==3.f && edge.toCenterY==-2.f);
    }
    assert(air(52,85,-32).lee && !air(100,130,5).lee);
    w.m_livingGeography=false;
    const auto old=air(35,83,0);
    assert(old.lift==48.f && !old.lee && !old.steady);
    w.m_livingGeography=true;
    std::printf("Four island launches: %d fully supported tread cells with three-block headroom, %d marble-and-gold vanes, four centered glider currents, occupied missed approach and ordinary distant air.\n",treadCells,vanes);
#endif
    std::size_t index=0;
    while(index<zone->m_spawns.size() && zone->m_spawns[index]->questZone[2]!=(FishTag|Sky))++index;
    assert(index<zone->m_spawns.size());
    auto &spawn=*zone->m_spawns[index];assert(spawn.creatureId && spawn.m_behavior);
    auto &fish=*new Creature(spawn.creatureId);w.m_creatures[fish.m_id]=&fish;
    auto &fe=fish.m_entityData;fe.race=spawn.race;fe.questZone=spawn.questZone;
    fe.hostilityType=spawn.hostilityType;fe.position=fe.origin=spawn.position;
    fe.spawnSlot={32581,32780,int(index)};fillAppearance(fe.race,fe.appearance,nullptr);
    fe.hp=fish.maxHP();fish.m_behavior=spawn.m_behavior->clone();
    auto pilot=[&](long long id){
        auto *c=new Creature(id);w.m_creatures[id]=c;c->m_playerData=new Creature::PlayerData;
        auto &e=c->m_entityData;e.race=RaceHumanMale;e.hostilityType=HostilityPlayer;
        std::snprintf(e.name,sizeof(e.name),"%s",id==1?"Ash":"Jun");
        fillAppearance(e.race,e.appearance,nullptr);e.hp=c->maxHP();
        e.equipment.special.category=ItemCategorySpecial;e.equipment.special.id=SpecialItemHangGlider;
        e.binaryToggles.gliding=true;e.position=fe.position+Point(-3.47f,0,.25f);
        return c;
    };
    auto &p=*pilot(1);auto &neighbour=*pilot(2);
    std::set<Zone*> changed;ServerUpdates out;
    auto step=[&](int elapsed) {
#ifdef NOVA_SHARED_CASTS
        tick(w,{&neighbour,&p},elapsed,out,changed);
#else
        tick(w,p,elapsed,out,changed);
#endif
    };
    Interaction pull;pull.pickupKey=Pull;pull.position={1000,0,0};
    auto &flags=p.m_entityData.flags;
    flags|=1<<CreatureFlagOnGround;input(w,p,pull,out,changed);assert(!p.m_line.active);
    step(150);
    flags&=~(1<<CreatureFlagOnGround);
#ifdef NOVA_SHARED_CASTS
    // The less centred physical sweep enters first. Both apertures reach the fish.
    neighbour.m_entityData.position[1]+=Fixed(.5f);
    input(w,neighbour,pull,out,changed);
#endif
    input(w,p,pull,out,changed);
#ifdef NOVA_SHARED_CASTS
    assert(!p.m_line.biting && !neighbour.m_line.biting);step(0);
#endif
    std::printf("Physical launch: active %d, net %d, fish %lld, occupant %lld, ward %d, flags %d, gliding %d, lure delta %.2f %.2f %.2f.\n",
                int(p.m_line.active),int(p.m_line.net),fish.m_id,p.m_line.biting,int(w.m_hasMarketWard),flags,
                int(p.m_entityData.binaryToggles.gliding),float(fe.position[0]-p.m_line.lure[0]),float(fe.position[1]-p.m_line.lure[1]),float(fe.position[2]-p.m_line.lure[2]));
    std::fflush(stdout);
    assert(p.m_line.biting==fish.m_id && p.m_line.age==0 && fish.m_fishingOwner==p.m_id);
    input(w,neighbour,pull,out,changed);assert(!neighbour.m_line.biting);
    fish.m_behavior->Update(&fish,&w,160,&out);assert(fish.m_fishingOwner==p.m_id);
    flags|=1<<CreatureFlagOnGround;p.m_entityData.binaryToggles.gliding=false;
    step(150);assert(p.m_line.biting==fish.m_id);
    input(w,p,pull,out,changed);assert(p.m_line.hooked==fish.m_id);
    const auto items=zone->m_items.size();
    for(int i=0;i<13 && p.m_line.active;++i)step(80);
    assert(!p.m_line.active && zone->m_items.size()==items+1);
    auto &catchItem=zone->m_items.back();
    assert(catchItem.item.id==catchId(Sky) && catchItem.availableTo(p.m_id,p.m_entityData.name));
    assert(!catchItem.availableTo(neighbour.m_id,neighbour.m_entityData.name));
    std::printf("Generated Sky Fish %lld scooped at launch, reserved from second net and banked on touchdown: %d cm, item %u.\n",
                fish.m_id,catchItem.item.modifier,unsigned(catchItem.item.id));
}
