#include "WollayEcology.cpp"
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace cube;
namespace fen=cube::ecology;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_generationSeed=713;
    w.m_regions[0][0]=new Region;auto &region=*w.m_regions[0][0];
    const int townX=256,townY=126,start=28;
    const Block grass({56,137,78},BlockGrass),water({34,90,150},BlockWater),roof({144,92,71},BlockBuilding);
    auto load=[&](int zx) {
        auto *z=new Zone;region.m_zones[zx][0]=z;z->m_position={zx,0};
        for(int x=209;x<304;++x)for(int y=74;y<177;++y)if(x/256==zx)w.setBlock(x,y,20,grass,z);
        return z;
    };
    auto *left=load(0);ServerUpdates out;
    auto stage=[&](int day) {
        w.m_day=day;out.blocks.clear();fen::raidDamage(w,townX,townY,6.f,start,out);
        std::set<std::array<int,3>> seen;
        for(const auto &c:out.blocks) {
            const auto &p=c.position;check(seen.insert({p[0],p[1],p[2]}).second,"one edit for overlapping pieces");
            w.zone(p[0]/256,p[1]/256)->recordBlock(c);
        }
        return seen.size();
    };
    check(stage(start)>0 && !stage(start),"fresh wreck placed once on loaded side");
    check(stage(start+2)>0,"planks and mending yard");
    auto *right=load(1);
    auto plan=fen::wreckage(w,townX,townY,6.f,start);
    std::set<std::array<int,2>> columns;
    for(const auto &part:plan)if(part.mend==fen::Forever && part.x>=256)columns.insert({part.x,part.y});
    check(columns.size()>=4,"fence and cairn extend into newly loaded field");auto it=columns.begin();
    auto flooded=*it++,changed=*it++,removed=*it++;
    w.setBlock(flooded[0],flooded[1],21,water,right);w.setBlock(changed[0],changed[1],23,roof,right);
    Zone::CubeChange intent;intent.position={removed[0],removed[1],21};intent.block=Block();intent.day=-1;right->recordBlock(intent);
    check(stage(start+115)>0,"finished work appears after a winter away");
    int posts=0,temporary=0;for(auto &c:out.blocks) {
        if(c.day<0)++posts;else if(c.block.blockType()==BlockAir)++temporary;
    }
    check(posts>=8 && temporary>0,"permanent construction and remaining wreck cleared");
    check(w.getBlock(flooded[0],flooded[1],21,right).blockType()==BlockWater &&
          w.getBlock(changed[0],changed[1],23,right).color==roof.color &&
          w.getBlock(removed[0],removed[1],21,right).blockType()==BlockAir,"foreign water, roof and permanent removal");
    check(!stage(start+199),"settled zone stays quiet");
    left->m_raidYards.clear();right->m_raidYards.clear();
    check(!stage(start+275),"cold survey recognizes existing repairs without sending any redundant block");
    std::puts("PASS: original cart and yard, one block per stage, late-streamed side of field, winter return, real fence and cairn, floating wreckage cleared, foreign roof, water and persistent player removal, cold and repeat surveys.");
}
