#pragma once
#define NOVA_STAIRFOOT_LAKE 1
#define NOVA_WIDE_STILLWATER 1
#define NOVA_FLUTED_BLUFF 1
#include <algorithm>
#include <cmath>

namespace cube::stairfoot {
constexpr int northLimit=73, hearthX=0,hearthY=37;
constexpr int guideY=31,cookY=43,firstRollY=33,secondRollY=49;
inline bool camp(int x,int y) { return x>=-5 && x<=5 && y>=22 && y<=54; }
inline int center(unsigned seed,int x) {
    const int bend=int((seed>>11)%3)-1;
    return 37+bend*(16-std::min(16,std::abs(x+22)))/9;
}
inline int shelfWave(int t,int period) {
    int at=(t%period+period)%period;
    return std::abs(at-period/2)-period/4;
}
struct Banks { int lower,upper; };
inline Banks banks(unsigned seed,int x) {
    const int reach=std::clamp(std::min(x+46,-x-2),0,23);
    const int scallop=shelfWave(x+int(seed&7),16)/3;
    const int bend=center(seed,x)-37;
    // The workshop-facing bank is shallower. A second lobe opens past the
    // surveyor's sight line on the other side of the limestone island.
    const int lower=36-(reach*3)/5+(reach>5?scallop:0)+bend;
    const int outer=std::max(0,5-std::abs(x+32)/2);
    const int upper=std::min(64,36+reach*3/2+outer+(reach>5?-scallop:0)+bend);
    return {lower,upper};
}
inline int islandMetric(unsigned seed,int x,int y) {
    const int i=-25+int((seed>>16)%5),j=49+int((seed>>20)%3);
    return std::abs(x-i)*2+std::abs(y-j)*3;
}
struct Shore { bool open; int ground,roof,water; };
inline Shore shape(unsigned seed,int x,int y) {
    if(x< -54 || x>7 || y<16 || y>northLimit)return {};
    // The archive cupboard and the gate behind it retain their stone shell.
    if(x>=6 && y>=33 && y<=51)return {};
    const auto edges=banks(seed,x);
    const int lip=shelfWave(x+int((seed>>7)&15),24)/3;
    const int terrace=shelfWave(2*y+x+int(seed&7),29)/4;
    const int edge=std::max(edges.lower-y,y-edges.upper);
    const int entryWidth=std::clamp(16+(x+49),8,24);
    const bool apron=x<=-42 && std::abs(y-37)<=entryWidth;
    const bool bluff=camp(x,y);
    const bool strand=x>=-46 && x<=-1 && edge<=7+lip;
    const bool farPocket=x>=-3 && x<=7 && (std::abs(y-24)<=4 || std::abs(y-52)<=5);
    if(!apron && !bluff && !strand && !farPocket)return {};
    // The lower part is light-grey stepped limestone; the roof draws down
    // toward irregular shelves so the long sides read as broken escarpments.
    int ground=std::clamp((edge-3)/2,0,5);
    int roof=std::clamp(26+terrace-std::max(0,edge-1)/2-std::max(0,std::abs(x+22)-16)/5,13,26);
    int water=-99;
    if(x>=-44 && x<=-5 && edge<=0) {
        int depth=std::min({7,1-edge,2*(x+45),-x-2});
        int isle=islandMetric(seed,x,y);
        // One stone skerry with a submerged shelf, reached from either cove.
        // It lies clear of the direct swimming lane and the old shoal.
        int rim=std::clamp(4-isle/3,-7,3);
        ground=std::max(-depth,rim);
        if(ground<0)water=0;
    }
    if(apron) {
        // A broad dry ledge opens from the switchback before dropping to the water.
        int nx=x+47,ny=std::abs(y-37);
        if(nx<=1 || ny>=5)ground=std::min(ground,std::max(0,ny-9)/3);
        if(x<=-45 || (x<=-43 && ny>1)) {ground=0;water=-99;}
    }
    if(bluff) {
        ground=x<=-4?0:x==-3?1:2;
        water=-99;roof=std::max(roof,22);
    }
    if(farPocket){ground=std::max(ground,2);water=-99;}
    return {true,ground,roof,water};
}
inline bool lightpost(int x,int y) {
    return (x==0 && (y==24 || y==52)) || (x==-46 && y==29);
}
enum Dressing { None, Timber, Canvas, Stripe, Lantern, Fastening, Bedroll, Limestone, Reed, Moss };
inline Dressing dressing(int x,int y,int h) {
    const int base=camp(x,y)?2:0,z=h-base;
    if(lightpost(x,y)) {
        if(z==6)return Fastening;
        if(z==5)return Lantern;
        if(z>=1 && z<=4)return Timber;
    }
    // Two fully open gables stand apart. The fire has a clear approach from
    // either bank; the tents' hems and guy posts leave the bedroll aisles open.
    if(x>=-1 && x<=5) {
        const int ridge=y<37?firstRollY:secondRollY;
        const int across=std::abs(y-ridge);
        if(across<=3) {
            const int roof=8-across;
            if(z==roof)return x==-1 || x==5 || across==3?Stripe:Canvas;
            if(z>0 && z<roof && x==5 && across<=2)return Canvas;
            if(z>=1 && z<roof && across==3 && (x==-1 || x==5))return Timber;
        }
    }
    if(x==4 && y==37 && z>=1 && z<=6)return z==5?Stripe:Timber;
    if(x==5 && y==36 && z==1)return Bedroll;
    return None;
}
// Three sheets of dripstone fan out beneath the roof. The low band stays
// behind the tent backs and the high overhangs leave the walkway clear.
enum BluffRock { ClearRock, WetLimestone, Calcite, DarkSeam, FernPocket };
inline BluffRock cliff(unsigned seed,int x,int y,int h) {
    if(x<0 || x>5 || y<22 || y>54 || h<3)return ClearRock;
    const int drift=int((seed>>18)&3)-1;
    const int sway=shelfWave(h+drift,18)/3;
    const int inlet=std::min({std::abs(y-26-sway),std::abs(y-39+sway),std::abs(y-52-sway)});
    int front=5;
    if(h>=11) {
        const int flute=std::max(0,4-inlet);
        front=5-flute-((h+inlet+drift)%9==0?1:0);
        if(h>17)front-=std::min(2,(h-15)/4);
        front=std::max(0,front);
    } else if((y<=27 || (y>=39 && y<=43) || y>=53) && inlet<=1)
        front=h>=6?3:4;
    if(x<front)return ClearRock;
    const int seam=(h+(shelfWave(y+drift,22)/3)+36)%8;
    if(h<8 && inlet<2 && seam<3)return FernPocket;
    if(seam==0 || (h>=11 && inlet==0 && x==front))return Calcite;
    if(seam==6 || (inlet>=4 && x==front))return DarkSeam;
    return WetLimestone;
}
enum RackTimber { NoTimber, Upright, Knee, Slate, Ridge };
// The lakeside work awnings carry their roof on the landward pair of full
// posts. Cantilevered knees leave the stair-facing side open above the bench.
inline RackTimber shoreRoof(int x,int y,int h,int center,int width) {
    const int rib=std::abs(x-center);
    if(rib>width || y<20 || y>26)return NoTimber;
    const int height=9-std::min(2,rib/2);
    if(h==height)return rib==0?Ridge:Slate;
    if(rib==width && y==20 && h>0 && h<height)return Upright;
    if(rib==width && y>=21 && y<=24 && h==3+(y-20))return Knee;
    if(rib==width && y>=21 && y<=26 && h==height-1)return Knee;
    return NoTimber;
}
inline Dressing islet(unsigned seed,int x,int y,int h,int ground) {
    const int above=h-ground,m=islandMetric(seed,x,y);
    if(ground<0 || m>11 || above<1)return None;
    const int ix=-25+int((seed>>16)%5),iy=49+int((seed>>20)%3);
    const int dx=x-ix,dy=y-iy;
    if(dx==0 && dy==0) {
        if(above<=3)return Limestone;
        if(above==4)return Moss;
    }
    if(dx==-1 && dy==0 && above<=2)return Limestone;
    if(((dx==-2 && dy==1) || (dx==2 && dy==-1) || (dx==1 && dy==2)) && above<=2)
        return Reed;
    return None;
}
}
