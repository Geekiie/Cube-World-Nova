#include "cube/OreMining.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool v,const char *s){if(!v){std::fprintf(stderr,"Failed: %s\n",s);std::exit(1);}}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_livingGeography=true;w.m_marketTerritories=7;
    w.m_regions[0][0]=new Region;auto *z=new Zone;z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
    ore_mining::Survey s;int tick=0,count=0;plasma::Vector<3,Fixed> eye{60.5f,64.5f,17.5f};
    auto step=[&]{ore_mining::glints(w,s,eye,(++tick)*120,[&](float x,float,float,float r,float,float){
        check(x<66.f && r>.5f,"correct visible edge and palette");++count;});};
    w.setBlock(65,64,17,ore_blocks::block(ore_blocks::Gold,2),z);
    for(int i=0;i<90;++i)step();check(count>0 && s.seen.size()==1,"existing gold visible");
    int old=count;for(int y=58;y<=70;++y)for(int h=12;h<24;++h)w.setBlock(63,y,h,solidCube,z);
    for(int i=0;i<64;++i)step();check(count==old,"intervening cave wall");
    w.setBlock(65,64,17,Block({0,0,0},BlockAir),z);for(int i=0;i<12;++i)step();
    check(s.seen.empty() && count==old,"mined-out glint gone");
    for(int y=45;y<58;++y)for(int x=44;x<76;++x)w.setBlock(x,y,17,ore_blocks::block(ore_blocks::Silver,1),z);
    for(int i=0;i<18;++i){ore_mining::glints(w,s,eye,(++tick)*120,[](float,float,float,float,float,float){});}
    check(s.seen.size()==96,"bounded dense seam");int farthest=0;for(const auto &g:s.seen)farthest=(std::max)(farthest,g.distance);
    check(farthest<19*19,"nearby seams take priority");
    eye={170,170,60};step();check(s.seen.empty() && s.next.empty() && s.band==1,"relocation clears survey");
    ore_mining::Survey second;check(second.seen.empty() && !second.band,"independent view");
    std::puts("PASS: native glint on exposed gold, intervening rock, mined cell, closest 96 dense-vein candidates, relocation, independent views.");
}
