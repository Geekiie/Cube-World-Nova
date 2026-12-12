// Standalone terrain sampler. No world, save, renderer or server.
#include "cube/CavernRelief.h"
#include "cube/UnderlandLight.h"
#include "cube/CaveFoliage.h"
#include <set>
#include <cassert>
#include <cstdio>
namespace L=cube::caverns::landscape;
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
    assert(looks.size()==40);
}
