#include "cube/Abyss.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Creature.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;namespace abyss=cube::wollay::abyss;
static void check(bool v,const char *s){if(!v){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;
    Creature p(23);p.m_entityData.position={40,44,24};p.m_entityData.appearance.size={1,1,2};w->m_time=12*3600000;
    check(abyss::skyRelief(*w,p)==abyss::SurfaceRelief,"open day");
    w->m_time=6*3600000;const float dusk=abyss::skyRelief(*w,p);w->m_time=23*3600000;const float night=abyss::skyRelief(*w,p);
    check(night>0 && night<dusk && dusk<abyss::SurfaceRelief,"night and dawn");
    w->m_time=12*3600000;w->setBlock(40,44,46,Block({74,105,56},BlockLeaves),z);
    check(abyss::skyRelief(*w,p)==abyss::SurfaceRelief*.5f,"leaf shade");
    w->setBlock(40,44,110,solidCube,z);check(!abyss::skyRelief(*w,p),"high stone roof");
    p.m_entityData.position={41,44,24};w->setBlock(41,44,24,waterCube,z);check(!abyss::skyRelief(*w,p),"submerged");
    p.m_entityData.position={280,44,24};check(!abyss::skyRelief(*w,p),"unloaded column");
    std::puts("PASS: full day, twilight, open night, dappled leaves, high roof, submerged and unstreamed traveler.");
}
