#include "cube/SchoolWater.h"
#include "cube/ShoreBanks.h"
#include "cube/WorldBlocks.h"
#include "cube/WollayPond.h"
#ifdef NOVA_POND_INLET
#include "cube/WollaySwim.h"
#include <array>
#include <set>
#include <queue>
#endif
#include "cube/Spawn.h"
#include <cstring>
#if __has_include("cube/MeadowFeeding.h")
#include "cube/MeadowFeeding.h"
#endif
#include <cassert>
#include <memory>

using namespace cube;

int main() {
    using namespace angling;
    sky::Sky weather;
    weather.minute=6*60;weather.season=sky::Season::Spring;
    assert(surfaceFood(Perch,Shore,weather,0,true,true)==MayflyRise);
    assert(surfaceFood(Deep,Offshore,weather,0,false,true)==MinnowRise);
    assert(surfaceFood(Perch,Shore,weather,.85f,true,true)==NoRise);
    assert(surfaceFood(Perch,Shore,weather,0,true,false)==NoRise);
    assert(surfaceFood(Abyss,CaveLake,weather,0,true,true)==NoRise);
    assert(surfaceFood(Sky,SkyIsle,weather,0,true,true)==NoRise);
    weather.season=sky::Season::Autumn;weather.minute=780;
    assert(surfaceFood(Perch,Shore,weather,0,true,true)==SamaraRise);
    const auto summer=waterRhythm(Perch,sky::Season::Summer),winter=waterRhythm(Perch,sky::Season::Winter);
    assert(winter.pace<summer.pace && winter.depth<summer.depth);
    assert(shore_banks::appearance(PlantMarshRush,sky::Season::Winter)==PlantFrostedSeedheads);
    assert(shore_banks::appearance(PlantFloweringSedge,sky::Season::Summer)==PlantFloweringSedge);
    assert(shore_banks::appearance(PlantTideWrack,sky::Season::Winter)==PlantTideWrack);
    assert(shore_banks::kind({0,0,1,0,BlockSand},12)==PlantTideWrack);
    assert(shore_banks::kind({42,42,1,0,BlockSand},12)!=PlantTideWrack);
    auto owned=std::make_unique<World>(nullptr,false);
    auto &w=*owned;w.m_spriteManager.loadSprites("");
    w.setup(2015,"shore-life",LayoutSource::LivingHost);
#ifdef NOVA_WATER_LANDING
    // Jun's seed-2015 store and paid rod led from this native counter to the
    // center of the pond. Reconstruct the treads from the actual keeper slot.
    {
        constexpr int sx=8340657/256,sy=8389728/256;
        w.generateZone(sx,sy);auto *shop=w.zone(sx,sy);assert(shop);
        const Spawn *vendor=nullptr;
        for(auto *spawn:shop->m_spawns)if(spawn && !std::strcmp(spawn->name,"Nell Reed"))vendor=spawn;
        assert(vendor);
        const int cx=int(vendor->position[0])-14,cy=int(vendor->position[1])-3,grade=int(vendor->position[2])-1;
        int steps=0;
        for(int x=4;x<=6;++x)for(int y=2;y<=5;++y){
            const int h=grade+pond::returnTread(x,y);
            assert(w.getBlock(cx+x,cy+y,h,shop).blockType()==BlockBuilding);
            for(int z=h+1;z<grade;++z)assert(w.getBlock(cx+x,cy+y,z,shop).blockType()==BlockWater);
            assert(w.getBlock(cx+x,cy+y,grade+1,shop).blockType()==BlockAir);
            if(y>2)++steps;
        }
        assert(steps==9);
        assert(w.getBlock(cx,cy,grade-4,shop).blockType()==BlockWater);
        assert(w.getBlock(cx+5,cy-2,grade+1,shop).blockType()==BlockBuilding);
        int coils=0;
        for(const auto &p:shop->m_plants)if(p.type==PlantLandingLine)++coils;
        assert(coils==1);
#ifdef NOVA_POND_INLET
        // Flood horizontal clearances for a real perch at cruising depth.
        auto cell=[&](int x,int y,int z) {
            int type=w.getBlock(x,y,z,shop).blockType();
            return type==BlockWater?WetCell:type==BlockAir?DryCell:ClosedCell;
        };
        using XY=std::array<int,2>;
        std::set<XY> reached;
        std::queue<XY> todo;
        todo.push({0,0});reached.insert({0,0});
        bool inlet=false;
        while(!todo.empty()) {
            const auto at=todo.front();todo.pop();
            inlet|=at[0]<=-10 && at[1]<0;
            for(auto offset:{XY{-1,0},XY{1,0},XY{0,-1},XY{0,1}}) {
                XY next{at[0]+offset[0],at[1]+offset[1]};
                if(std::abs(next[0])>18 || std::abs(next[1])>12 || reached.count(next))continue;
                const plasma::Vector<3,Fixed> position{Fixed(cx+next[0])+.5f,Fixed(cy+next[1])+.5f,Fixed(grade-3)+.25f};
                if(!insideMedium(position,Perch,0.f,cell))continue;
                reached.insert(next);todo.push(next);
            }
        }
        assert(inlet && reached.size()>70);
        int schools=0;
        for(const auto *spawn:shop->m_spawns)if(spawn && spawn->questZone[2]==(FishTag|Perch) &&
                (spawn->questZone[1]&~7)==pond::PerchRun)++schools;
        assert(schools==3);
        int reedStems=0;
        for(const auto &plant:shop->m_plants)if(shore_banks::bankPlant(plant.type) &&
            std::abs(int(plant.position[0])-cx)<=18 && std::abs(int(plant.position[1])-cy)<=14) {
            assert(shore_banks::rooted(w,*shop,plant));++reedStems;
        }
        assert(reedStems>0);
#endif
    }
#endif
    constexpr int zx=32580,zy=32771;
    w.generateZone(zx,zy);
    Zone *zone=w.zone(zx,zy);assert(zone);
    const int x=zx*256+64,y=zy*256+70;
    int top=0;
    for(int i=-4;i<=5;++i)for(int j=-40;j<=40;++j){
        const auto *f=w.getField(x+i,y+j,zone);assert(f);
        top=(std::max)(top,f->m_size+f->m_baseZ);
    }
    top+=12;
    const Block grass({83,113,67},BlockGrass),boards({122,91,69},BlockBuilding);
    for(int i=-4;i<=5;++i)for(int j=-40;j<=40;++j){
        w.setBlock(x+i,y+j,top,i<0?waterCube:grass,zone);
        if(i<0)w.setBlock(x+i,y+j,top-1,waterCube,zone);
    }
    shore_banks::Bank bank{};
    assert(shore_banks::sample(w,*zone,x,y,bank));
    assert(bank.floor==top && bank.waterTop==top && bank.dx==-1);
    assert(!shore_banks::sample(w,*zone,x+5,y,bank));
    assert(!shore_banks::sample(w,*zone,x-2,y,bank));
    // The reed and the dune grass may only be rebuilt on the surviving soil.
    Zone::Plant reed;reed.type=PlantMarshRush;reed.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1)};
    assert(shore_banks::rooted(w,*zone,reed));
    w.setBlock(x,y,top,boards,zone);assert(!shore_banks::rooted(w,*zone,reed));
    w.setBlock(x,y,top,grass,zone);w.setBlock(x,y,top+2,boards,zone);
    assert(!shore_banks::rooted(w,*zone,reed));
#if __has_include("cube/MeadowFeeding.h")
    assert(ecology::fieldHunter(RaceWolf,HostilityEnemy,0));
    assert(!ecology::fieldHunter(RaceWolf,HostilityPet,0));
    assert(!ecology::fieldHunter(RacePanther,HostilityFriendlyNpc,0));
    assert(ecology::closingOnPrey(10,0,0,2.5f,0));
    assert(!ecology::closingOnPrey(10,0,0,-2.5f,0));
    assert(!ecology::closingOnPrey(2,1,9,1,0));
    float highest=0.f;
    for(int tick=0;tick<65000;tick+=200){
        highest=(std::max)(highest,ecology::feedingDip(RaceBunny,BlockGrass,7*sky::Hour,94,tick));
        assert(ecology::feedingDip(RaceBunny,BlockRoad,7*sky::Hour,94,tick)==0.f);
        assert(ecology::feedingDip(RaceBunny,BlockGrass,2*sky::Hour,94,tick)==0.f);
    }
    assert(highest>30.f);
#endif
}
