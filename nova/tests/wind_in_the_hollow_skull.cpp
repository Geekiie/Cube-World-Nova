#include "cube/WollayHeights.h"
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
    z->m_skyFloor=10;
    const auto &crown=heights::reaches[heights::HaloCrown];w->setBlock(crown.u-4,crown.v,10+crown.h+1,Block({221,224,207},BlockBuilding),z);
    const int x=52,y=161,h=78;
    const Block bone({226,221,203},BlockBuilding);
    for(auto edge:{std::pair<int,int>{-1,0},{1,0},{0,-1},{0,1}})w->setBlock(x+edge.first,y+edge.second,h,bone,z);
    P vent;check(heights::skullVent(*w,*z,vent) && int(vent[0])==52,"actual opening");
    w->setBlock(x,y,h+1,bone,z);check(!heights::skullVent(*w,*z,vent),"blocked blowhole");w->setBlock(x,y,h+1,airCube,z);
    w->setBlock(x-1,y,h,Block({67,71,68},BlockBuilding),z);check(!heights::skullVent(*w,*z,vent),"missing rim");
    int pulses=0;for(unsigned now=100;now<=4u*65536u;now+=100)if(heights::skullSigh(41,2,3,now,100))++pulses;
    check(pulses==4 && !heights::skullSigh(41,2,3,10000,3000),"one audible breath per period and no missed-frame burst");
    std::puts("PASS: genuine bone and clear shaft, sealed opening, broken rim, deterministic irregular sighs and no stale burst.");
}
