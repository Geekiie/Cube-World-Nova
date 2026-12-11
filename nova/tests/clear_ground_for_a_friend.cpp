#include "cube/WollayRanger.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;namespace ranger=cube::wollay::ranger;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;auto *west=new Zone,*east=new Zone;
    r->m_zones[0][0]=west;r->m_zones[1][0]=east;east->m_position={1,0};
    for(int x=248;x<264;++x)for(int y=35;y<=45;++y)w->setBlock(x,y,20,solidCube,x<256?west:east);
    Creature carrier(21),patient(22),guest(23);for(auto *c:{&carrier,&patient,&guest}){c->m_entityData.hp=24;c->m_entityData.appearance.size={.9f,.9f,1.8f};}
    auto &e=carrier.m_entityData;e.position={Fixed(254)+.5f,Fixed(40)+.5f,Fixed(21.95f)};
    e.rotation[2]=-90.f;auto *corner=r->m_zones[1][0];ranger::Point spot;
    auto find=[&](bool toss){return ranger::releasePlace(*w,carrier,patient,e.position,toss,spot);};
    check(find(false) && int(spot[0])==256 && int(spot[1])==40,"set down across the seam in front");
    const auto original=spot;guest.m_entityData.position=spot;w->m_creatures[guest.m_id]=&guest;
    check(find(false) && spot!=original,"occupied patch");w->m_creatures.clear();
    w->setBlock(256,40,21,waterCube,corner);check(find(false) && spot!=original,"puddle");
    e.rotation[2]=90;check(find(true) && spot[0]<e.position[0] && ranger::facing(carrier)[0]<-.99f,"actual west-facing toss");
    e.rotation[2]=-90;for(int y=34;y<=46;++y)for(int z=21;z<=28;++z)w->setBlock(255,y,z,solidCube,west);
    check(!find(true),"no tossing through a wall");check(find(false) && int(spot[0])<255,"a clear side or rear set-down");
    r->m_zones[1][0]=nullptr;check(!find(true),"unloaded far side");r->m_zones[1][0]=corner;
    std::puts("PASS: actual facing, seam, other traveler, puddle, wall, ordinary fallback and unloaded side.");
}
