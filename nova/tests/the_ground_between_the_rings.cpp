#include "WollayJourney.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;
    for(int x=64;x<=70;++x)w->setBlock(x,60,19,solidCube,z);
    journey::FordSurface start,end;check(journey::fordSurface(*w,{64.5f,60.5f,20},1.2f,start),"source");
    auto path=[&](int x){return journey::ringPath(*w,start,{Fixed(x)+.5f,60.5f,20},end);};
    check(path(70) && int(end.position[2])==20,"single long stone floor");
    w->setBlock(66,60,19,Block({0,0,0},BlockAir),z);check(!path(70),"one missing block breaks visible outer ring");
    w->setBlock(66,60,19,Block({80,140,155},BlockWater),z);check(path(66) && end.material==BlockWater && path(70),"water surface joins two sides");
    w->setBlock(68,60,20,solidCube,z);check(path(70),"one stone step");
    w->setBlock(68,60,21,solidCube,z);check(!path(70),"wall too tall for ground front");
    Creature c(84);c.m_entityData.position={64.5f,60.5f,29};c.m_entityData.appearance.size={1,1,1};
    ServerUpdates out;std::set<Zone*> changed;journey::spiritRing(*w,c,2,out,changed);
    check(out.particles.empty() && out.sounds.empty() && out.hits.empty(),"no rings suspended over missing footing");
    std::puts("PASS: continuous stone, one-cell gap, real water, a walkable step, tall wall and unsupported caster.");
}
