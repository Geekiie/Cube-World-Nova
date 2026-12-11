#include "cube/FiresideSeat.h"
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
    const int distantX=10*1024*1024,rz=distantX/256/64;auto *farRegion=new Region;w->m_regions[rz][0]=farRegion;
    auto *country=new Zone;farRegion->m_zones[0][0]=country;country->m_position={distantX/256,0};
    const Block grass({94,124,75},BlockGrass);
    for(int x=distantX+72;x<=distantX+79;++x)for(int y=70;y<=76;++y)w->setBlock(x,y,24,grass,country);
    Zone::Object fire;fire.type=StaticObjectCampfire;fire.position={Fixed(distantX+72)+.5f,73.5f,25};fire.size={2,2,.6f};
    Creature p(7);auto &e=p.m_entityData;e.hp=20;e.appearance.size={.8f,.8f,2};e.flags|=1<<CreatureFlagOnGround;
    e.position={Fixed(distantX+76)+.5f,73.5f,26.01f};P seat;
    auto choose=[&]{return camp_actions::firesideSeat(*w,p,fire,seat);};
    check(choose() && float(seat[0]-fire.position[0])>1.5f && float(seat[0]-fire.position[0])<2.5f && float(seat[2])>26,"fitted distantX-world feet and half-block");
    for(int y=71;y<76;++y)w->setBlock(distantX+75,y,26,grass,country);
    check(!choose(),"partition separates traveller and fire");
    for(int y=71;y<76;++y)w->setBlock(distantX+75,y,26,airCube,country);
    e.position[0]=Fixed(distantX+75)+.2f;w->setBlock(distantX+75,73,25,waterCube,country);check(!choose(),"water at one edge of the body");
    w->setBlock(distantX+75,73,25,airCube,country);e.flags=0;check(!choose(),"airborne");
    std::puts("PASS: a dry fitted seat in distant country, half-block precision, a partition, water and airborne travellers.");
}
