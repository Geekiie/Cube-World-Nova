#include "cube/World.h"
#include "cube/WollayScar.h"
#include "cube/Spawn.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include "cube/TravelerIdentity.h"
#include "cube/CreatureIds.h"
#include <cassert>
#include <cstdio>
#include <memory>
using namespace cube;
using namespace cube::wollay;
int main() {
    auto owner=std::make_unique<World>(nullptr,false);
    auto &w=*owner;w.m_spriteManager.loadSprites("");w.setup(2015,"names",LayoutSource::TradingHost);
    assert(w.m_database.open(":memory:"));
    auto pos=scarZoneAt(crownPlan(w.m_generationSeed,true),-ash::Rooms);
    w.generateZone(pos.u,pos.v);
    auto &room=*w.zone(pos.u,pos.v);auto &a=room.m_archiveApparatus;
    assert(room.m_scarBasin==-54 && room.m_scarGate==1 && a.first>=9);
    auto &warden=*new Creature(333);w.m_creatures[333]=&warden;
    bool assigned=false;
    for(int i=0;i<int(room.m_spawns.size());++i) {
        auto *s=room.m_spawns[i];
        if(s->questZone[2]!=ScarGuardian || s->questZone[0]!=-ash::Rooms)continue;
        s->creatureId=warden.m_id;
        auto &e=warden.m_entityData;e.questZone=s->questZone;e.spawnSlot={pos.u,pos.v,i};
        e.position=s->position;e.level=s->level;e.race=s->race;e.hostilityType=HostilityEnemy;
        e.appearance=s->appearance;e.hp=warden.maxHP();assigned=true;break;
    }
    assert(assigned);
    auto &hero=*new Creature(1);w.m_creatures[1]=&hero;
    hero.m_playerData=new Creature::PlayerData;hero.m_entityData.hostilityType=HostilityPlayer;
    hero.m_entityData.hp=hero.maxHP();hero.m_legacySeal[0]=88;
    auto ledger=[&](unsigned leaves) {
        ScarLedger journal;journal.active=-ash::Rooms;journal.archiveAnchor=49;journal.reserved=leaves;
        auto key=traveler::key("nova/living-world/scar/",hero.m_legacySeal.data());
        assert(w.m_database.write(key,reinterpret_cast<const char*>(&journal),sizeof(journal)));
    };
    auto act=[&](int leaf) {
        auto &table=room.m_objects[a.first+leaf];auto expected=ash::nameStand(leaf);
        assert(table.unused38==(ScarMark|int(ScarStation::WaterLedger)+leaf));
        assert(int(table.position[0])%256==128+expected.u && int(table.position[1])%256==128+expected.v);
        hero.m_entityData.position=table.position;
        Interaction use;use.type=InteractionUseObject;use.homeOwner[0]=88;use.position={pos.u,pos.v,a.first+leaf};
        ServerUpdates out;operateScar(w,room,hero,use,out);assert(!out.scarPassages.empty());return out;
    };
    auto tick=[&](int elapsed) {
        ServerUpdates out;bool held=witnessStep(w,warden,elapsed,out);
        return std::pair<bool,ServerUpdates>(held,std::move(out));
    };
    ledger(0);hero.m_entityData.position=room.m_objects[a.first].position;
    const float full=warden.maxHP();
    assert(tick(950).first && room.m_objects[a.first].active==StaticObjectActive);
    assert(act(1).scarPassages.back().reply==int(ScarReply::NameWaiting));
    assert(act(0).scarPassages.back().reply==int(ScarReply::Incomplete));
    assert(warden.m_entityData.hp==full && tick(10500).first==false);
    assert(!room.m_objects[a.first].active && tick(7500).first);
    ledger((1u<<27)-1);
    for(int leaf=0;leaf<3;++leaf) {
        if(leaf) {
            // Stage this health bracket by paying damage in the previous
            // opening. Complete native combats are recorded by the field run.
            warden.m_entityData.hp=full*(ash::nameThreshold(leaf)-.05f);
            assert(tick(7600).first);
        }
        const float before=warden.m_entityData.hp;
        warden.m_entityData.currentAbility=AbilityFireRay;
        auto read=act(leaf);
        assert(read.scarPassages.back().reply==int(ScarReply::NameWater)+leaf);
        assert(warden.m_entityData.hp<before && warden.m_entityData.stunTime>0);
        assert(!read.sounds.empty() && !read.particles.empty() && read.sounds.front().sound==ArchivePaper);
        const float after=warden.m_entityData.hp;
        assert(act(leaf).scarPassages.back().reply==int(ScarReply::NameWaiting) && warden.m_entityData.hp==after);
        assert(tick(400).first && warden.m_entityData.currentAbility==AbilityNone);
        assert(!tick(4100).first);
    }
    assert(warden.m_entityData.hp>0 && room.m_scarGate==1 && !tick(11000).first);
    hero.m_entityData.hp=0;
    assert(!tick(100).first && a.station==3);
    warden.m_entityData.hp=full;
    assert(!tick(100).first && a.station==-1);
    std::puts("Three marked guild registers in the native final court. Wrong desk, missing impressions, expired window, repeat, interrupted ray, three authenticated hits, resumed guardian and failed trial reset all passed.");
}
