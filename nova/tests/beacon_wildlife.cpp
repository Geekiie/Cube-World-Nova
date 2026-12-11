#include "cube/BeaconBoundary.h"
#include "cube/ServerUpdates.h"
#include "cube/HitPacket.h"
#include "cube/RaceIds.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <memory>

// The recorded territory-zero host used the original LivingHost layout. Its
// database held no override for this zone. Regenerate that layout with stock data.
int main() {
    auto owned=std::make_unique<cube::World>(nullptr,false);
    auto &w=*owned;
    using namespace cube;
    using namespace cube::wollay;
    w.m_spriteManager.loadSprites("");
    w.setup(2015,"beacon-wildlife",LayoutSource::LivingHost);
    w.generateRegion(32765/64,32772/64);
    assert(w.m_generationSeed==6618);
    w.generateZone(32765,32772);
    Zone *zone=w.zone(32765,32772);assert(zone);
    const auto site=arenaSite(*zone);
    assert(site.kind==2 && site.x==8387968 && site.y==8389760 && site.floor==83);
    assert(w.getBlock(site.x,site.y,82,zone).color[0]==241);
    for(int side:{-1,1})for(int flank:{-2,2})for(int end:{-3,3}){
        const auto cap=w.getBlock(site.x+side*26+flank,site.y+end,86,zone);
        assert(cap.blockType()==13);
        assert((side<0)==(cap.color[0]>cap.color[2]));
    }
    const std::array<int,3> levels={96,95,93};
    for(int i=0;i<3;++i){
        const auto *s=zone->m_spawns.at(i+3);assert(s);
        assert(s->creatureId==549831310595LL+i && s->race==RaceWolf && s->level==levels[i]);
        assert(s->spawnRadius>0 && !beacon_boundary::inside(site,int(s->position[0]),int(s->position[1]),20));
        const int x=int(s->position[0]),y=int(s->position[1]),z=int(s->position[2]);
        assert(w.getBlock(x,y,z-1,zone).blockType()!=BlockWater);
        assert(w.getBlock(x,y,z-1,zone).blockType()!=BlockAir);
        for(int h=0;h<5;++h)assert(w.getBlock(x,y,z+h,zone).blockType()==BlockAir);
    }
    auto resident=[&](long long id)->Creature&{
        auto *c=new Creature(id);w.m_creatures[id]=c;c->m_entityData.hp=265;
        return *c;
    };
    auto &red=resident(1),&blue=resident(2),&wolf=resident(549831310595LL);
    auto body=[&](Creature &c,int kind,int x,int y,int z){
        c.m_entityData.hostilityType=kind;
        c.m_entityData.appearance.size[2]=2.16f;
        c.m_entityData.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)+1.08f};
    };
    body(red,HostilityPlayer,site.x-26,site.y,site.floor);
    body(blue,HostilityPlayer,site.x+26,site.y,site.floor);
    body(wolf,HostilityEnemy,site.x-45,site.y,site.floor);
    assert(beacon_boundary::keepsWildlifeOut(w,&red,&wolf));
    assert(beacon_boundary::keepsWildlifeOut(w,&wolf,&blue));
    assert(!beacon_boundary::keepsWildlifeOut(w,&red,&blue));
    ServerUpdates out;std::set<Zone*> changed;
    HitPacket bite;bite.attackerId=wolf.m_id;bite.targetId=blue.m_id;bite.damage=42.f;
    assert(!w.areEnemies(&wolf,&red) && !w.isHostile(&wolf,&blue));
    assert(!w.attackCreature(&blue,&wolf,42.f,false,false,0.f,blue.m_entityData.position,
                             {0.f,0.f,0.f},&out,&changed,false,0,nullptr,false));
    w.applyHit(bite,&out,&changed);
    assert(out.hits.empty() && blue.m_entityData.hp==265);
    // Move both creatures beyond the same single column of paint. A dedicated
    // world must relay this normal hit to the player; their own client owns HP.
    body(blue,HostilityPlayer,site.x-31,site.y,site.floor);
    assert(w.areEnemies(&wolf,&blue) && w.isHostile(&wolf,&blue));
    w.applyHit(bite,&out,&changed);
    assert(out.hits.size()==1 && out.hits.back().attackerId==wolf.m_id);
    body(red,HostilityPlayer,site.x-31,site.y,site.floor);
    assert(!beacon_boundary::keepsWildlifeOut(w,&wolf,&red));
    body(red,HostilityPlayer,site.x,site.y,site.floor-8);
    assert(!beacon_boundary::keepsWildlifeOut(w,&wolf,&red));
    body(red,HostilityPlayer,site.x,site.y,site.floor+25);
    assert(!beacon_boundary::keepsWildlifeOut(w,&wolf,&red));
    assert(!beacon_boundary::outsideLeg(site,site.x-64,site.y,site.x+64,site.y));
    assert(beacon_boundary::outsideLeg(site,site.x-48,site.y-40,site.x+48,site.y-40));
    std::puts("The historical three wolves retained their slots outside both lit pads. Enemy and player interactions remain distinct on the two colored pitches and beyond the surface.");
}

