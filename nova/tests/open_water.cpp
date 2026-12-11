#include "cube/RiverMotion.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool ok,const char *message) { if(!ok) {puts(message);std::exit(2);} }
static Block block(unsigned char t) {return Block({20,80,120},t);}
int main() {
    Field f;
    using open_water::Missing;
    check(open_water::surface(nullptr)==Missing,"unloaded");
    f.resize(1,0); f.m_baseZ=-18; f.m_blocks[0]=block(BlockSand);
    check(open_water::surface(&f)==0,"deep implicit ocean");
    f.m_baseZ=0; check(open_water::surface(&f)==Missing,"island at sea level");
    f.resize(6,0); f.m_baseZ=-2; f.m_blocks[0]=block(BlockSand);
    check(open_water::surface(&f)==0,"sea-level stored air");
    f.m_blocks[2]=block(BlockAir|(1<<BlockFlagInterior)); f.m_blocks[1]=f.m_blocks[2];
    check(open_water::surface(&f)==Missing,"dry interior");
    f.m_baseZ=8; f.m_blocks[1]=block(BlockWater); f.m_blocks[2]=block(BlockAir);
    check(open_water::surface(&f)==9,"raised river");
    f.m_blocks[4]=block(BlockLeaves);check(open_water::surface(&f)==9,"distant canopy");
    f.m_blocks[2]=block(BlockTree);check(open_water::surface(&f)==Missing,"trunk crosses waterline");
    f.m_blocks[2]=block(BlockAir);f.m_blocks[5]=block(BlockRoad);
    check(open_water::surface(&f)==Missing,"bridge deck");
    for (int n=0;n<600;++n) {
        river_motion::Strip s{8312400,8301000,1,0,0,river_motion::phaseKey(8312400,8301000),0};
        int quads=0;river_motion::swell(s,n*.017,[&](auto a,auto b,auto c,auto d,float alpha){
            ++quads;check(alpha>0 && alpha<=.71f,"quiet opacity");
            for(auto p:{a,b,c,d})check(std::abs(p.x-s.x-.5)<2 && std::abs(p.y-s.y-.5)<2 &&
                                       std::abs(p.z-1.035)<.00001,"surface footprint and elevation");
        });
        check(quads==2,"broken crest");
    }
    puts("PASS implicit ocean, dry interiors, shallow shore, raised rivers, foliage, bridge decks and 1,200 bounded crest facets.");
}
