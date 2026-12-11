#include "cube/WollayFishing.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;using P=plasma::Vector<3,Fixed>;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;
    const P hand(50.5f,60.5f,22),tip(51.5f,60.5f,22),fish(53.5f,60.5f,20);
    check(angling::landingPath(*w,hand,tip,fish,nullptr),"open water");
    for(int h=17;h<27;++h)w->setBlock(52,60,h,solidCube,z);
    check(!angling::landingPath(*w,hand,tip,fish,nullptr),"stone between hand and fish");
    check(!angling::landingPath(*w,hand,P(53.2f,60.5f,22),fish,nullptr),"rod cannot reach through wall");
    P opening(64.5f,65.5f,20.5f),nearHand(63.5f,65.5f,22),under(65.f,65.5f,19.5f);
    w->setBlock(64,65,20,waterCube,z);check(angling::landingPath(*w,nearHand,tip,under,&opening),"through one open column");
    w->setBlock(64,65,20,solidCube,z);check(!angling::landingPath(*w,nearHand,tip,under,&opening),"refilled opening");
    w->setBlock(64,65,20,waterCube,z);w->setBlock(64,65,21,solidCube,z);
    check(!angling::landingPath(*w,nearHand,tip,under,&opening),"covered rim");
    std::puts("PASS: clean hand and rod paths, obstruction beside a bank, open ice, covered and refilled openings.");
}
