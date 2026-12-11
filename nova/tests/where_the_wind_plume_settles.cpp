#include "WollayLegends.cpp"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
using P=plasma::Vector<3,Fixed>;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="Moonwake";w->m_livingGeography=true;
    check(w->m_database.open("range.db"),"world");
    auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;z->m_position={0,0};
    P at;const P hand(255.5f,80.5f,72);const Block grass({87,111,68},BlockGrass),roof({128,106,89},BlockBuilding);
    w->setBlock(255,80,10,grass,z);w->setBlock(255,80,59,roof,z);w->setBlock(255,80,90,roof,z);
    check(legends::plumeLanding(*w,hand,at) && int(at[2])==60,"a roof below the rider, another above");
    w->setBlock(255,80,59,Block({98,124,64},BlockLeaves),z);check(!legends::plumeLanding(*w,hand,at),"canopy and missing neighbour");
    auto *east=new Zone;r->m_zones[1][0]=east;east->m_position={1,0};w->setBlock(257,80,57,grass,east);
    check(legends::plumeLanding(*w,hand,at) && int(at[0])==257 && int(at[2])==58,"other side of the boundary");
    w->setBlock(257,80,59,waterCube,east);check(!legends::plumeLanding(*w,hand,at),"flooded");
    std::puts("PASS: an elevated landing, a higher roof, a canopy, a real streamed neighbour and a water-covered surface.");
}
