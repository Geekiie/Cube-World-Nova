#include "TravelWays.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace ways=cube::travelways;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    auto own=std::make_unique<World>(nullptr,false);auto &w=*own;
    w.m_regions[0][0]=new Region;auto *z=new Zone;z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
    const Block grass({76,102,62},BlockGrass),gold({242,206,129},BlockBuilding),air({0,0,0},BlockAir);
    ways::Site s;s.kind=ways::Dawn;s.routes={{{60,67,13},{74,67,13}},{{74,67,13},{60,67,13}}};
    for(int x=60;x<=74;++x){w.setBlock(x,67,12,(x==60 || x==74)?grass:gold,z);
        if(x>60 && x<74)s.way.push_back({x,67,12,gold,air});}
    s.laid=s.way.size();Creature p(49);p.m_entityData.hp=22;p.m_entityData.hostilityType=HostilityPlayer;p.m_entityData.appearance.size={1,1,2};
    p.m_legacySeal[0]=49;ways::Point arrival;
    auto step=[&](double x,double h=14.){++s.sample;p.m_entityData.position={Fixed(x+.5),Fixed(67.5),Fixed(h)};return ways::follow(w,s,p,arrival);};
    check(!step(67) && !step(74),"dropping onto middle and prize");
    check(!step(70) && !step(66) && step(60) && int(arrival[0])==60,"return crossing in reverse");
    s.walkers.clear();check(!step(60),"near bank");p.m_entityData.binaryToggles.gliding=1;check(!step(65),"in flight");p.m_entityData.binaryToggles.gliding=0;
    check(!step(70) && !step(74),"flight cannot complete on foot");
    s.walkers.clear();check(!step(60),"new walk");for(int x=65;x<=69;++x)w.setBlock(x,67,12,air,z);
    check(!step(73) && s.walkers.empty(),"swept missing deck");for(int x=65;x<=69;++x)w.setBlock(x,67,12,gold,z);
    check(!step(60) && !step(65),"middle");++p.m_legacySeal[0];check(!step(69) && !step(74),"different identity");
    s.walkers.clear();check(!step(60),"start before absent sample");s.sample+=3;check(!step(71) && !step(74),"missing observations");
    s.walkers.clear();check(!step(60) && step(74) && int(arrival[0])==74,"whole short crossing swept between samples");
    s.walkers.clear();s.kind=ways::Moon;s.routes.resize(1);s.way.clear();
    for(int x=61;x<74;++x)for(int h=13;h<=15;++h){s.way.push_back({x,67,h,air,grass});w.setBlock(x,67,16,grass,z);w.setBlock(x,67,h,Block({92,100,124},BlockAir),z);}s.laid=s.way.size();
    check(!step(60),"moon threshold");w.setBlock(66,67,13,gold,z);check(!step(70) && s.walkers.empty(),"seal across actual passage");
    w.setBlock(66,67,13,air,z);check(!step(60) && !step(65) && step(74),"open moon passage");
    std::puts("PASS: both bridge banks, stable first step, gliding, changed identity, missed samples, swept broken deck, ordinary fast crossing and an actual open moon doorway.");
}
