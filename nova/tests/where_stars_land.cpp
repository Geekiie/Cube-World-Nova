#include "cube/World.h"
#include "cube/Zone.h"
#include "cube/ServerUpdates.h"
#include "cube/FallingStars.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool ok,const char *name) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}
}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;
    w.m_livingGeography=true;w.m_regions[0][0]=new Region;auto *z=new Zone;
    w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    auto &site=z->m_skyFeature;site.kind=sky::Site::FallVault;site.x=50;site.y=50;site.z=20;
    auto lay=[&](int x,int y,int h,Block block) {
        auto &f=z->m_fields[y*256+x];f.m_baseZ=f.m_groundZ=h;f.resize(1,0);f.m_blocks[0]=block;
    };
    const Block grass({42,138,72},BlockGrass),stone({85,80,74},BlockBuilding);
    lay(42,45,21,grass);lay(49,46,20,stone);lay(50,46,20,stone);
    sky::StarPoint p;
    check(sky::fragmentSeat(w,*z,sky::Cinder,p) && int(p[0])==42 && int(p[2])==22,"slope landing");
    check(sky::fragmentPath(p,0,0,0)==p,"flight reaches exact seat");
    auto cinder=sky::fragmentPath(p,0,180000,0),glass=sky::fragmentPath(p,1,180000,0);
    check(cinder[0].raw>p[0].raw && glass[0].raw<p[0].raw && cinder[2].raw==(p[2]+68.f).raw,"different bearings");
    check(sky::fragmentSeat(w,*z,sky::Glass,p) && int(p[0])==50 && int(p[1])==46,"displaced shard finds entrance");
    check(!sky::fragmentSeat(w,*z,sky::Crescent,p) && !sky::fragmentSeat(w,*z,-1,p),"missing seat stays dark");
    sky::Sky night{};night.weather=sky::Weather::Meteor;night.minute=1200;night.day=13;
    ServerUpdates updates;
    sky::weatherParticles(w,*z,night,1200*60000,1,updates);
    sky::fragmentSeat(w,*z,sky::Cinder,p);
    check(updates.particles.size()==6 && updates.particles.front().position==sky::fragmentPath(p,0,60000,0) &&
          updates.particles.back().position==sky::fragmentPath(p,0,60000,5),"host and distant trails agree");
    night.minute=3;night.day=14;
    check(sky::untilImpact(night,3*60000+250,1442)==-60250 && sky::showerDay(night)==13,"midnight clock");
    check(sky::coolingLight(0)==1.f && sky::coolingLight(-300000)==.5f && sky::coolingLight(-600000)==0.f,"cooling");
    check(sky::nearFallVault({178,178,148},site) && !sky::nearFallVault({178,178,149},site),"shared three-axis handoff");
    sky::FallWitness visit;
    check(!visit.impact(0,4000),"late arrival stays quiet");
    visit.see(4000);check(visit.impact(-2,4200) && !visit.impact(-3,4201),"one witnessed report");
    visit.see(4202);check(!visit.impact(-20,10000),"stale witness");
    const Block heart({255,224,148},13|(1<<BlockFlagInterior));int rim=0;
    for(int dx=0;dx<2;++dx)for(int dy=0;dy<2;++dy)lay(70+dx,80+dy,10,heart);
    check(sky::craterGlow(w,*z,70,80,rim) && rim==20,"four open crater stones locate true rim");
    lay(71,81,10,stone);check(!sky::craterGlow(w,*z,70,80,rim),"ordinary land stays dark");
    std::puts("PASS: three fragment seats, shared host flight, midnight, cooling, radius, crater and witness memory.");
    return 0;
}
