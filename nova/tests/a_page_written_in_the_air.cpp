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
    Creature p(7),friendBody(8);ServerUpdates out;
    check(!legends::fileFlight(*w,p,0,out),"unsigned");p.m_legacySeal[0]=7;friendBody.m_legacySeal[0]=8;
    w->m_day=15;p.m_entityData.position={62,75,141};check(legends::fileFlight(*w,p,91,out),"first flight");
    w->m_day=42;p.m_entityData.position={91,82,65};check(legends::fileFlight(*w,p,-89,out),"read again");
    auto e=out.scarPassages.back();check(e.archiveDone==15 && int(e.position[2])==141 && e.layer==1 &&
        e.discoveries==traveler::stamp(p.m_legacySeal.data()),"original height, bearing and day");
    friendBody.m_entityData.position={91,53,76};check(legends::fileFlight(*w,friendBody,-89,out) && out.scarPassages.back().layer==3,"independent traveller");
    auto key=traveler::key("nova/moonwake/first-flight/v1/",p.m_legacySeal.data());char damaged=7;w->m_database.write(key,&damaged,1);
    check(!legends::fileFlight(*w,p,0,out) && out.scarPassages.size()==3,"broken evidence retained");
    std::puts("PASS: signed first flight, real course and height, a different seal, repeat visit and damaged record.");
}
