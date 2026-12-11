#include "WollayJourney.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;
    for(int x=58;x<=84;++x)for(int y=58;y<=64;++y)w->setBlock(x,y,19,solidCube,z);
    Creature c(21);auto &rain=c.m_journey.rain;rain.spirit=8;rain.castFrom={60.5f,61.5f,21.5f};rain.aim={1,0,0};
    check(journey::aimRain(*w,rain.castFrom,rain.aim,rain.centre) && int(rain.centre[0])==74,"unobstructed aim");
    for(int y=58;y<=64;++y)for(int h=20;h<=26;++h)w->setBlock(66,y,h,solidCube,z);
    check(journey::aimRain(*w,rain.castFrom,rain.aim,rain.centre) && int(rain.centre[0])<66,"real wall blocks aim");
    rain.centre={64.5f,61.5f,20};w->setBlock(64,61,24,solidCube,z);
    ServerUpdates out;std::set<Zone*> changed;journey::spiritRainBeat(*w,c,0,out,changed);
    bool stroke=false;for(const auto &p:out.particles)if(p.type==ParticleFishingLine) {
        stroke=true;check(float(p.position[2])<24 && p.acceleration[2]<-2.f && p.acceleration[2]>-4.f,"streak begins under actual roof");
    }check(stroke && !out.sounds.empty(),"one physical impact");
    rain.centre={70.5f,61.5f,20};ServerUpdates blocked;journey::spiritRainBeat(*w,c,0,blocked,changed);
    check(blocked.sounds.empty() && blocked.particles.empty(),"footprint behind cover stays quiet");
    rain.centre={61.5f,61.5f,20};w->setBlock(61,61,19,Block({82,143,155},BlockWater),z);ServerUpdates wet;
    journey::spiritRainBeat(*w,c,0,wet,changed);bool ripple=false;for(const auto &p:wet.particles)if(p.type==journey::WaterWing)ripple=true;
    check(ripple,"water responds to rain");rain.centre={62.5f,84.5f,20};ServerUpdates gap;
    journey::spiritRainBeat(*w,c,0,gap,changed);check(gap.sounds.empty(),"no suspended impacts");
    std::puts("PASS: aimed footing, near side of wall, roof-clipped falling light, blocked individual strike, water surface and no floating damage.");
}
