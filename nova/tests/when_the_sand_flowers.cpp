#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/WollaySky.h"
#include "cube/ServerUpdates.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    sky::Sky morning;morning.day=24;morning.minute=8*60;morning.season=sky::Season::Spring;
    const long long sunrise=24LL*1440+morning.minute;
    auto prior=[&](long long t){return t>=sunrise-12*60 && t<=sunrise-10*60?.8f:0.f;};
    check(sky::wetSand(morning,prior),"yesterday's rain across midnight");
    morning.season=sky::Season::Summer;check(!sky::wetSand(morning,prior),"hot sand dries sooner");
    morning.season=sky::Season::Spring;check(!sky::wetSand(morning,[](long long){return 1.f;}),"wait for a break in the rain");
    check(!sky::wetSand(morning,[](long long){return 0.f;}),"dry spring alone does not produce fruit");
    morning.minute=22*60;check(!sky::wetSand(morning,prior),"petals closed at night");
    bool different=false;
    for(int day=0;day<100 && !different;++day) {
        const auto skyNow=sky::at(734,day,11*3600000);
        different=sky::sandRain(734,skyNow,61,60)!=sky::sandRain(734,skyNow,600000,333000);
    }
    check(different,"separate regional fronts");
    auto own=std::make_unique<World>(nullptr,false);auto &w=*own;w.m_livingGeography=true;w.m_generationSeed=734;
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    auto &f=z->m_skyFeature;f.kind=sky::Site::Seedbed;f.x=61;f.y=60;f.z=f.cactusFloor=12;
    const Block air({0,0,0},BlockAir),sand({179,139,90},BlockSand),bud({203,120,141},BlockLeaves);
    for(int dx:{-2,0,2}) {
        w.setBlock(f.x+dx,f.y,12,sand,z);z->m_skyCells.push_back({f.x+dx,f.y,13,air,bud,false});
    }
    w.setBlock(f.x,f.y+1,12,sand,z);
    sky::Sky rainy,dry;bool wet=false,clear=false;
    for(int day=1;day<300 && !(wet && clear);++day) {
        const auto s=sky::at(734,day,11*3600000);
        if(s.season==sky::Season::Winter)continue;
        if(sky::sandRain(734,s,61,60)){wet=true;rainy=s;}else{clear=true;dry=s;}
    }
    check(wet && clear,"real wet and dry calendar days");
    ServerUpdates out;sky::moveWeather(w,*z,rainy,&out,false);
    check(out.blocks.size()==3 && sky::mineralPresent(w,sky::SandFlower,61,61,rainy),"flowers and harvestable cactus open together");
    const int pattern=f.last;f.last=f.seedbedDay=-1;sky::moveWeather(w,*z,rainy,nullptr,false);
    check(f.last==pattern,"cold site uses the same weather history");
    ServerUpdates arrival;sky::snapshotSkyGate(w,*z,arrival);check(arrival.blocks.size()==3,"guest sees all buds");
    sky::weatherParticles(w,*z,rainy,11*3600000,2500,out);check(!out.particles.empty(),"pollen at a real open blossom");
    w.setBlock(59,60,16,solidCube,z);sky::moveWeather(w,*z,rainy,&out,false);
    check(w.getBlock(59,60,13,z).blockType()==BlockAir && w.getBlock(63,60,13,z).blockType()==BlockLeaves,"one shaded flower");
    w.setBlock(61,60,13,solidCube,z);sky::moveWeather(w,*z,dry,&out,false);
    check(w.getBlock(61,60,13,z).blockType()==solidCube.blockType() && !(f.last&1),"edited blocks and dormant patch");
    Creature p(45);p.m_entityData.hp=10;p.m_entityData.position={61,62,14};p.m_entityData.appearance.size={1,1,2};
    w.m_clock=1000;p.m_travelHasPlayed=true;p.m_travelMelody=2;p.m_travelSongStart=500;
    check(!sky::songOpens(w,f,dry,p,out),"wrong instrument phrase");
    p.m_travelMelody=3;check(sky::songOpens(w,f,dry,p,out),"marsh song reaches sand");
    sky::moveWeather(w,*z,dry,&out,true);check(sky::mineralPresent(w,sky::SandFlower,61,61,dry),"musical bloom has real fruit");
    w.setBlock(61,61,13,waterCube,z);sky::moveWeather(w,*z,dry,&out,true);
    check(!sky::mineralPresent(w,sky::SandFlower,61,61,dry) && !sky::songOpens(w,f,dry,p,out),"drowned roots stay quiet");
    w.setBlock(61,61,13,air,z);dry.season=sky::Season::Winter;
    sky::moveWeather(w,*z,dry,&out,true);check(!(f.last&1) && !sky::songOpens(w,f,dry,p,out),"winter rest");
    std::puts("PASS: weather fronts, old rain, spring and hot sand, dawn, cold loads, actual flowers, roofs, water, changed voxels, the marsh melody and co-op snapshots.");
}
