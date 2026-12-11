#include "cube/WollayRanger.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;namespace ranger=cube::wollay::ranger;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *region=new Region;w->m_regions[0][0]=region;auto *z=new Zone;region->m_zones[0][0]=z;
    for(int x=34;x<55;++x)for(int y=35;y<=50;++y)w->setBlock(x,y,20,solidCube,z);
    Creature carrier(7),patient(8);auto &a=carrier.m_entityData;auto &b=patient.m_entityData;
    a.hp=b.hp=20;a.appearance.size=b.appearance.size={.85f,.85f,1.8f};a.hostilityType=HostilityPlayer;
    a.position={Fixed(40.5f),Fixed(40.5f),Fixed(21.96f)};b.position={Fixed(42.5f),Fixed(40.5f),Fixed(21.96f)};
    check(ranger::shoulder(*w,carrier,patient) && b.position[2]>a.position[2] && b.position[0]>a.position[0] && b.currentAbility==AbilitySit,"lift onto actual shoulder");
    a.rotation[2]=90;a.position[1]+=1;check(ranger::shoulder(*w,carrier,patient) && b.position[1]>a.position[1] && b.rotation[2]==90,"turning shoulder");
    const auto prior=b.position;a.position[0]+=4;for(int y=38;y<=43;++y)for(int h=21;h<=26;++h)w->setBlock(43,y,h,solidCube,z);
    check(!ranger::shoulder(*w,carrier,patient) && b.position==prior,"cannot carry through a wall");
    a.position[0]-=4;w->setBlock(40,41,24,solidCube,z);check(!ranger::shoulder(*w,carrier,patient) && b.position==prior,"low lintel");
    a.position[0]+=120;check(!ranger::shoulder(*w,carrier,patient) && b.position==prior,"teleport");
    a.hp=0;check(!ranger::shoulder(*w,carrier,patient),"fallen carrier");
    std::puts("PASS: shoulder height, turn, movement, swept wall, low lintel, distant carrier and collapse.");
}
