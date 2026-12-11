#include "cube/WollayLegends.h"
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
    const P whale(80.5f,84.5f,60.5f),rider(80.5f,54.5f,45.5f);
    auto lift=[&](){return legends::openWakeLift(*w,whale,0,rider);};
    check(lift()==legends::wakeLift(whale,0,rider) && lift()>0,"open air");
    const Block timber({90,67,47},BlockBuilding);
    for(int y=51;y<75;++y)w->setBlock(80,y,52,timber,z);
    check(lift()==0,"sheltering roof");
    for(int y=51;y<75;++y)w->setBlock(80,y,52,airCube,z);
    check(lift()>0,"roof opened");w->setBlock(80,54,45,waterCube,z);check(lift()==0,"submerged");
    check(legends::openWakeLift(*w,P(79,259,55),0,P(79,257,51))==0,"unloaded air");
    std::puts("PASS: the wake follows the actual open air, timber roof, exposed opening, water and streamed terrain.");
}
