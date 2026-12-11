#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

namespace {
enum Material { BlockAir, Stone, BlockWater, BlockTree, BlockLeaves };
struct Block {
    Material material;
    bool isSolid() const { return material!=BlockAir && material!=BlockWater; }
    Material blockType() const { return material; }
};
struct Column { int m_baseZ=-160,m_size=200; };
struct Life { int x=90,y=90,z=0; };
enum Landscape { Plain, Shore, Sea, Cave, Spire, SteppedReach };
struct World {
    Landscape landscape;
    Column field;
    Column *getField(int,int) { return &field; }
    Block getBlock(int x,int y,int z,void *) {
        switch(landscape) {
        case Plain:return {z<0?Stone:BlockAir};
        case Shore:
            if(x>=93)return {z<2?Stone:BlockAir};
            return {z<-6?Stone:z<2?BlockWater:BlockAir};
        case Sea:return {z<=-130?Stone:z<=0?BlockWater:BlockAir};
        case Cave:
            if(z>1 && z<5)return {Stone};
            return {z<-4?Stone:z<-1?BlockWater:BlockAir};
        case SteppedReach:
            if(y==90 && z<0)return {Stone};
            if(y>=95)return {z<1?Stone:BlockAir};
            return {z<-4?Stone:(z<=0?BlockWater:BlockAir)};
        case Spire:
            if(x==90 && y==90 && z==-1)return {Stone};
            if(x>=92 && z<0)return {Stone};
            return {BlockAir};
        }
        return {BlockAir};
    }
};
#include "../src/cube/MemorialFooting.inl"
}
int main() {
    Life lost;
    World plain{Plain};auto site=chooseStoneSite(plain,lost);
    assert(site.x==90 && site.y==90 && site.floor==0 && !site.floating);
    World river{Shore};site=chooseStoneSite(river,lost);
    assert(site.x==93 && site.y==90 && site.floor==2 && !site.floating);
    World sea{Sea};lost.z=-102;site=chooseStoneSite(sea,lost);
    assert(site.x==90 && site.y==90 && site.floor==1 && site.floating);
    World cave{Cave};lost.z=-3;site=chooseStoneSite(cave,lost);
    // A sealed ceiling prevents moving the book to the surface above the chamber.
    assert(site.floor<3);
    World spire{Spire};lost.z=0;site=chooseStoneSite(spire,lost);
    assert(site.x==92 && site.y==90 && site.floor==0 && !site.floating);
#ifdef NOVA_READING_BANK
    World steps{SteppedReach};site=chooseStoneSite(steps,lost);
    assert(site.y>=95 && site.floor==1 && !site.floating);
#endif
    std::puts("A dry journal stays put. A river journal moves to readable footing, deep water supports a float, and solitary pillars cannot hold an unattended book.");
}
