#include "cube/WorldBlocks.h"
#include "cube/LivingCompanions.h"
#include "cube/TravelSnow.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void need(bool ok,const char *s){if(!ok){std::fprintf(stderr,"Failed: %s\n",s);std::exit(1);}}
int main(int argc,char **argv) {
    need(argc==3,"two real garment files");
    for(int garment=1;garment<argc;++garment){
        Sprite sprite(nullptr,false);sprite.m_deferMesh=true;sprite.load(argv[garment],nullptr,false);
        for(int slot=0;slot<4;++slot) {
            plasma::Vector<3,int> pos;need(travel_snow::top(sprite,slot,pos),"garment upper surface");
            need(!sprite.isEmpty(&sprite.voxel(pos[0],pos[1],pos[2]),false),"actual visible cloth voxel");
            for(int z=pos[2]+1;z<sprite.sizeZ();++z)need(sprite.isEmpty(&sprite.voxel(pos[0],pos[1],z),false),"nothing covers that face");
        }
    }
    float snow=0.f;for(int i=0;i<20;++i)snow=travel_snow::settle(snow,500,true,false,false,false);
    need(std::abs(snow-travel_snow::settle(0,10000,true,false,false,false))<.001f,"stable over tick sizes");
    const float covered=travel_snow::settle(snow,2000,true,true,false,false),warm=travel_snow::settle(snow,2000,true,true,true,false);
    need(covered<snow && warm<covered && travel_snow::settle(snow,2000,true,false,false,true)==0,"shelter, fire and water");
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_regions[0][0]=new Region;
    auto *west=new Zone,*east=new Zone;west->m_position={0,0};east->m_position={1,0};
    w.m_regions[0][0]->m_zones[0][0]=west;w.m_regions[0][0]->m_zones[1][0]=east;
    east->m_objects.emplace_back();auto &fire=east->m_objects.back();fire.type=StaticObjectCampfire;fire.position={Fixed(257),Fixed(50),Fixed(20)};
    fire.rotation=0;fire.size={1.2f,1.2f,.7f};east->m_cells[6*32].emplace_back(&fire,plasma::Vector<3,int>(1,0,0));
    const plasma::Vector<3,Fixed> traveler{Fixed(254),Fixed(50),Fixed(21)};
    need(wollay::fireWithin(w,traveler,4.f,nullptr),"warmth across a zone boundary");
    for(int y=46;y<=54;++y)for(int z=16;z<=26;++z)w.setBlock(255,y,z,Block({89,77,61},BlockRock),west);
    need(!wollay::fireWithin(w,traveler,4.f,nullptr),"wall between the same traveler and fire");
    std::puts("PASS: two real voxel garments, eight exposed surfaces, tick-independent snowfall, shelter, water, fireside thaw, cross-boundary warmth and a separating wall.");
}
