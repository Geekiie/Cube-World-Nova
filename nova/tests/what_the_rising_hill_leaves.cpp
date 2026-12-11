#include "cube/SleepingHill.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="Hill";w->m_livingGeography=true;
    check(w->m_database.open("hill.db"),"world");
    auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;z->m_position={0,0};
    auto &s=z->m_sleepingHill;s.heart=0;s.x=50;s.y=45;s.surface.assign(43*47,-1);
    Zone::Object heart;heart.type=StaticObjectRuneStone;heart.position={44,46,24};heart.size={2,2,3};z->m_objects.push_back(heart);
    ServerUpdates out;std::set<Zone*> changed;
    const Block turf({97,124,76},BlockGrass),restored({128,102,90},BlockRock);
    const Block masonry({130,100,72},BlockRock),repaint({181,124,76},BlockGrass);
    for(int x=49;x<55;++x){w->setBlock(x,44,22,turf,z);s.skin.push_back({x,44,22,restored,turf});}
    w->setBlock(50,44,22,masonry,z);w->setBlock(51,44,22,airCube,z);w->setBlock(52,44,22,repaint,z);
    Zone::CubeChange repair;repair.position={53,44,22};repair.block=turf;repair.day=14;z->recordBlock(repair);
    Block flagged=turf;flagged.type|=1<<BlockFlagDestructible;w->setBlock(54,44,22,flagged,z);
    s.phase=hill::Rising;z->m_objects[0].unused38=hill::HeartTag|s.phase;
    hill::tick(*w,*z,hill::RiseMs,out,changed);
    check(s.removed && out.blocks.size()==1 && out.blocks.front().position[0]==49,"one untouched piece fell");
    check(w->getBlock(50,44,22,z).color==masonry.color && !w->getBlock(51,44,22,z).isSolid(),"masonry and cut");
    check(w->getBlock(52,44,22,z).color==repaint.color && w->getBlock(53,44,22,z).color==turf.color &&
          w->getBlock(54,44,22,z).isDestructible(),"paint, signed repair and flags");
    w->setBlock(55,44,22,turf,z);s.skin.push_back({55,44,22,restored,turf});
    hill::restore(*w,*z);check(w->getBlock(55,44,22,z).color==restored.color && z->m_blockChanges.size()==3,"interrupted peel restored");
    hill::restore(*w,*z);check(z->m_blockChanges.size()==3,"repeat restore");
    std::puts("PASS: live shedding and interrupted restoration respect masonry, cut openings, paint, repair history and later work.");
}
