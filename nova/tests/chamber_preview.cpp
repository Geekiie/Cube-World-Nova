// Standalone terrain sampler. No world, save, renderer or server.
#include "cube/CavernRelief.h"
#include "cube/UnderlandLight.h"
#include "cube/CaveFoliage.h"
#include "cube/CaveWildlife.h"
#include <set>
#include <cassert>
#include <cstdio>
namespace L=cube::caverns::landscape;
// Sample natural floor candidates before the world block and fixture checks.
template<class Grid> static void habitatCheck(const Grid &g) {
    using namespace cube;
    namespace CF=cave_foliage;
    const auto *hab=cave_wildlife::habitat(g.look);
    assert(hab && CF::indexOf(g.look)>=0);
    for(int r:hab->race) {
        assert(cave_wildlife::nativeRace(g.look,r));
        assert(r!=RaceGnobold || g.look==12);
    }
    for(unsigned i=0;i<3;i++){
        int species=cave_wildlife::resident(g.look,RaceGnobold,i);
        assert((species==RaceGnobold)==(g.look==12));
        assert(cave_wildlife::nativeRace(g.look,species));
    }
    const unsigned seed=caverns::hash(g.seed^0xf011a9eu,0,g.look);
    int counts[CF::Kinds]={};
    for(int row=0;row<g.h;row+=3)for(int col=0;col<g.w;col+=3){
        const unsigned h=caverns::hash(seed,g.x0+col,g.y0+row);
        const int sx=g.x0+col+int(h%3),sy=g.y0+row+int((h>>2)%3);
        if(!g.inside(sx,sy))continue;
        const size_t i=size_t((sy-g.y0)*g.w+(sx-g.x0));
        const auto &c=g.cells[i];
        if(!(c.flags&L::Open) || (c.flags&(L::Kept|L::Wet|L::Lair|L::Pad)) || c.water!=-128 ||
           (c.more&(L::Town|L::Street|L::Rail|L::Camp|L::Trail|L::Haven)))continue;
        if((c.deco&L::DecoMaterial)!=L::DecoNone || c.under!=-128 || c.roof-c.ground<7)continue;
        if(!g.art.empty() && (g.art[i]&(L::ArtWaymark|L::ArtPool)))continue;
        const int cover=g.landCover.empty()?1:g.landCover[i];
        if(cover!=1 && cover!=3 && cover!=4)continue;
        bool lane=false;
        if(!g.lanes.empty())for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx)
            if(g.inside(sx+dx,sy+dy)&&g.lanes[size_t((sy+dy-g.y0)*g.w+sx+dx-g.x0)])lane=true;
        if(lane)continue;
        const bool edge=cover==4 || cover==3 || (c.flags&L::Shore);
        const float drift=L::vnoise(seed^0x5eedu,float(sx)/13.f,float(sy)/13.f);
        const bool stone=CF::mineral(g.look);
        const bool seam=stone && std::abs(L::vnoise(seed^0xcee1u,sx/23.f,sy/19.f))<.115f;
        const int kind=CF::choose(stone,edge,seam,int(c.roof-c.ground),drift,(h>>8)%1000u,
                                  caverns::hash(seed^0x314be9u,sx,sy)%100u);
        if(kind<0)continue;
        assert(kind<CF::Kinds);
        ++counts[kind];
    }
    int variety=0;
    printf("Biome %d growth",g.look);
    for(int count:counts){printf(" %d",count);variety+=count>0;}
    printf("\n");fflush(stdout);
    assert(variety>=4);
}
int main(){
    using namespace cube;
    std::set<int> looks;
    for(int look:deep_floors::biomes) {
        auto style=L::chamberDesign(look);
        assert(style.look==look && looks.insert(look).second);
        const auto tone=underland_light::contrast(look);
        for(int base=30;base<240;base+=8) {
            int prev=0;
            for(int lamp=0;lamp<=166;++lamp) {
                const int v=underland_light::air(base,2,17,lamp,0,false,tone.dark,tone.glow,tone.lift);
                assert(v>=prev && v<=202);
                prev=v;
            }
        }
        auto p=caverns::plan(2015,look%6,0);
        p.look=look;p.landscape=p.top=p.linked=p.varied=true;
        p.wide=195;p.ahead=460;p.behind=95;
        const auto &g=L::grid(p,false);
        habitatCheck(g);
        int open=0,clear=0,lanes=0;
        for(size_t i=0;i<g.cells.size();++i){
            const auto &c=g.cells[i];
            if(!(c.flags&L::Open))continue;
            ++open;
            if(!g.lanes.empty() && g.lanes[i]){
                ++lanes;
                if(c.roof-c.ground>=3)++clear;
            }
        }
        printf("floor %d: %d open, %d / %d clear lane cells\n",look,open,clear,lanes);fflush(stdout);
        assert(g.valid && g.look==look && open>500 && lanes>0 && lanes==clear);
    }
    assert(looks.size()==40 && sizeof(cave_wildlife::habitats)/sizeof(*cave_wildlife::habitats)==40);
    assert(!cave_wildlife::habitat(-1));
}
