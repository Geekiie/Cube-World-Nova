// Exercise the original seed-2017 surface mission and a wild swimmer within
// the same scenery square. Only the latter depends on the local water body.
#include "cube/WorldBlocks.h"
#if __has_include("cube/ShoreSurface.h")
#include "cube/ShoreSurface.h"
#endif
#include "cube/Spawn.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/WollayFishing.h"
#ifdef NOVA_SHARED_CASTS
#include "cube/FishingIce.h"
#include "cube/WollaySky.h"
#endif
#include <cassert>
#include <cstdio>
#include <memory>

using namespace cube;
using Point=plasma::Vector<3,Fixed>;

int main() {
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world;
    w.m_spriteManager.loadSprites("");
    w.setup(2017,"ambient-water",LayoutSource::MarketHost);
    constexpr int zx=32820,zy=32802;
    w.generateZone(zx,zy);
    Zone *zone=w.zone(zx,zy);
    auto *site=w.getRecord(zx/8,zy/8);
    assert(zone && site && site->kind==Region::Record::SceneryRuins);
    Spawn *captain=nullptr;
    int guards=0;
    for(auto *s:zone->m_spawns) {
        if(s->missionResident) captain=s;
        if(s->appearance.appearanceFlags&(1<<AppearanceFlagMissionLevel)) {
            assert(angling::admit(w,*s));
            ++guards;
        }
    }
    assert(captain && captain->race==RaceSkeleton && guards>1);
    const auto oldId=captain->creatureId;
    const Point oldPos=captain->position;
    assert(angling::admit(w,*captain) && captain->creatureId==oldId && captain->position==oldPos);

    const int x=zx*256+64,y=zy*256+64;
    const int z=w.getField(x,y,zone)->m_baseZ+w.getField(x,y,zone)->m_size+40;
    Spawn wild;
    wild.race=RacePiranha;
    fillAppearance(wild.race,wild.appearance,nullptr);
    wild.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)};
    assert(!angling::admit(w,wild));
    w.setBlock(x,y,z,waterCube,zone);
    w.setBlock(x,y,z+1,waterCube,zone);
    assert(!angling::admit(w,wild));
    const auto size=wild.appearance.size;
    const Point centre=wild.position+Point(0,0,size[2]*.5f+.1f);
    const int top=toBlock(centre[2]+Fixed(size[2]*.5f));
    for(int dx=-4;dx<=4;++dx) for(int dy=-4;dy<=4;++dy)
        for(int h=z;h<=top;++h)w.setBlock(x+dx,y+dy,h,waterCube,zone);
    assert(angling::admit(w,wild));
    Creature fish(134);
    auto &e=fish.m_entityData;
    e.appearance=wild.appearance;e.questZone=wild.questZone;
    e.origin=wild.position;e.position=centre;e.spawnSlot={zx,zy,0};
    assert(angling::stay(w,fish) && e.position==centre);
    e.position+=Point(35,0,0);
    assert(angling::stay(w,fish) && e.position==centre);
    w.setBlock(x,y,top,solidCube,zone);
    assert(!angling::admit(w,wild) && !angling::stay(w,fish));
    // Native underwater edits preserve water when a solid is destroyed.
    // A generator draining the column writes interior air into the field.
    auto *column=w.getField(x,y,zone);
    column->getMutableBlock(top-column->m_baseZ)=airCube;
    assert(w.getBlock(x,y,top,zone).blockType()==BlockAir);
    assert(!angling::admit(w,wild) && !angling::stay(w,fish));
    // The native generation marker belongs to the particular objective.
    // Its original encounter can use an aquatic race or a dry defender.
    wild.missionResident=true;
    assert(angling::admit(w,wild));
    wild.missionResident=false;wild.appearance.appearanceFlags|=1<<AppearanceFlagMissionLevel;
    assert(angling::admit(w,wild));
    fish.m_dungeonMissionTarget=true;
    assert(angling::stay(w,fish));
    std::printf("PASS seed 2017 original ruins captain %lld at (%d,%d,%d), %d marked residents. Same-square Piranha rejected dry column, orphan water and drained body; accepted and returned to its submerged collision centre.\n",
                oldId,int(oldPos[0]),int(oldPos[1]),int(oldPos[2]),guards);
#ifdef NOVA_LANTERN_GLASS_ORIGIN
    // Jun's 0.13-scale, nine-voxel lantern sits on an opaque post. Use the
    // game's actual block marcher from a shallow mirror angle to both sources.
    const Block timber({113,93,64},BlockBuilding);
    const int wx=x+48,wy=y+24,wz=z+10;
    for(int dz=0;dz<7;++dz)w.setBlock(wx,wy,wz+dz,timber,zone);
    const Point surface(Fixed(wx)+12.5f,Fixed(wy)+.5f,Fixed(wz)+.06f);
    const Point pedestal(Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(wz+7));
    auto visible=[&](const Point &source) {
        const plasma::Vector<3,float> delta(source-surface);
        const float length=delta.length();
        return w.rayLength(surface,delta/length,length-.45f,false,false)>=length-.46f;
    };
    const auto wick=pedestal+Point(0,0,shore::lanternGlassHeight(9,.13f));
    assert(!visible(pedestal) && visible(wick));
    for(int dz=0;dz<8;++dz)w.setBlock(wx+5,wy,wz+dz,timber,zone);
    assert(!visible(wick));
    std::puts("Native mirror ray reaches the lantern glass over its own pedestal and stops at a separate wall.");
#endif

#ifdef NOVA_SHARED_CASTS
    auto brook=std::make_unique<World>(nullptr,false);
    brook->m_spriteManager.loadSprites("");
    brook->setup(2015,"Thawbrook",LayoutSource::FoldedHost);
    brook->generateZone(32542,32752);
    auto *ford=brook->zone(32542,32752);assert(ford);
    auto &siteData=ford->m_skyFeature;
    assert(siteData.kind==sky::Site::Ford && siteData.z==145);
    std::vector<Spawn*> stock;
    for(auto *s:ford->m_spawns)
        if(s->questZone[2]==(angling::FishTag|angling::Perch) && s->questZone[0]==angling::RiverFord)stock.push_back(s);
    std::fprintf(stderr,"Ford at %d,%d,%d: %zu marked perch, %zu ford cells, %zu total spawns\n",siteData.x,siteData.y,siteData.z,stock.size(),ford->m_skyCells.size(),ford->m_spawns.size());
    for(const auto *perch:stock) std::fprintf(stderr,"  Perch at %d,%d,%d\n",int(perch->position[0]),int(perch->position[1]),int(perch->position[2]));
    assert(!stock.empty() && stock.size()<=2);
    std::set<long long> retained;
    for(int day:{32,36}) {
        brook->m_day=day;brook->m_time=10*sky::Hour;
        const auto weather=sky::at(brook->m_generationSeed,day,brook->m_time);
        assert((weather.season==sky::Season::Winter)==(day==32));
        sky::moveWeather(*brook,*ford,weather,nullptr,false);
        int covers=0;
        for(const auto &c:ford->m_skyCells)if(c.z==siteData.z && angling::fishingIce(c.changed)) {
            const auto &current=brook->getBlock(c.x,c.y,c.z,ford);
            if(day==32)assert(angling::fishingIce(current));else assert(current.blockType()==BlockWater);
            ++covers;
        }
        assert(covers>0);
        for(const auto *s:stock) {
            assert(s->creatureId && angling::admit(*brook,*s));
            const auto at=toBlock(s->position);
            assert(at[2]==siteData.z-1 && brook->getBlock(at[0],at[1],at[2],ford).blockType()==BlockWater);
            assert(brook->getBlock(at[0],at[1],at[2]-1,ford).blockType()==BlockWater);
            if(day==32)assert(retained.insert(s->creatureId).second);else assert(retained.count(s->creatureId)==1);
            angling::WaterConditions tackle;tackle.home=angling::RiverFord;tackle.ice=day==32;
            assert(angling::takesLure(angling::Perch,tackle));
            tackle.home=angling::IceHole;
            assert(angling::takesLure(angling::Perch,tackle)==(day==32));
        }
    }
    // A matching snow skin sitting on a solitary wet cell high above the bank
    // does not create a fish. A sea-level ford has its distinct native population.
    const auto count=ford->m_spawns.size();
    const int sx=ford->m_position[0]*256+90,sy=ford->m_position[1]*256+90,level=siteData.z+200;
    sky::Cell isolated=ford->m_skyCells.front();
    isolated.x=sx;isolated.y=sy;isolated.z=level;
    isolated.ordinary=waterCube;isolated.changed=Block(angling::floeColor(0,0,1),BlockSnow);
    ford->m_skyCells={isolated};siteData.z=level;siteData.x=sx;siteData.y=sy;
    brook->setBlock(sx,sy,level,isolated.changed,ford);brook->setBlock(sx,sy,level-1,waterCube,ford);
    angling::fordSchool(*brook,*ford);assert(ford->m_spawns.size()==count);
    siteData.z=0;angling::fordSchool(*brook,*ford);assert(ford->m_spawns.size()==count);
#endif
}
