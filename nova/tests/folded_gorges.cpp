#include "cube/FoldedGorges.h"
#include <cassert>
#include <cstdio>

using namespace cube::wollay;

static WardPoint worldColumn(const gorge::Shape &p,int along,int across)
{
    if(p.reverse)along=-along;
    return {p.cx+(p.turns?across:along),p.cy+(p.turns?along:across)};
}

int main()
{
    int retained=0,empty=0,beltEdges=0;
    for(int seed:{6618,6625,26158})for(int x=4048;x<4144;++x)for(int y=4056;y<4136;++y) {
        if(gorge::foldedCountry(seed,x,y)) {
            ++retained;
            if(!gorge::foldedCountry(seed,x,y-1))++beltEdges;
        } else ++empty;
    }
    assert(retained>0 && empty>retained && beltEdges*2<retained);
    int arches=0,orientations=0;
    for(int y=4056;y<4072;++y)for(int x=4048;x<4064;++x) {
        auto p=gorge::plan(6618,x*2048+1024,y*2048+1024);
        orientations|=1<<(int(p.turns)+2*int(p.reverse));
        assert(p.reach>=158 && p.width>=18 && p.deep>=38);
        int crossing=0,open=0;
        for(int along=-p.reach-1;along<=p.reach+1;along+=1) {
            const auto pt=worldColumn(p,along,0);
            auto wild=gorge::section(p,pt.u,pt.v,120.f,1.f,1.f);
            if(wild.deck && wild.drop-wild.lip-wild.arch>=8)++arches;
            if(std::abs(along-p.rib)<=4) {
                if(wild.deck && wild.drop>20)++crossing;
                assert(wild.lip==0 && (wild.deck || wild.drop==0));
            } else if(wild.drop>28 && !wild.deck)++open;
            assert(!gorge::section(p,pt.u,pt.v,120.f,1.f,.03f).drop);
            assert(!gorge::section(p,pt.u,pt.v,6.f,1.f,1.f).drop);
            auto cart=gorge::section(p,pt.u,pt.v,120.f,1.f,1.f,true);
            auto paving=gorge::section(p,pt.u,pt.v,120.f,.015f,1.f);
            assert((cart.deck || !cart.drop) && !cart.lip && (paving.deck || !paving.drop) && !paving.lip);
            auto shore=gorge::section(p,pt.u,pt.v,16.f,1.f,1.f);
            assert(shore.drop<=11);
        }
#ifdef NOVA_CONTINUOUS_GORGE_ARCH
        // Walk each lateral edge under a level top. Adjacent limestone
        // courses must share solid cells whenever both occupy an arch column.
        for(int across=-p.width-4;across<=p.width+4;across+=2) {
            gorge::Column prior;
            for(int along=p.rib-18;along<=p.rib+18;++along) {
                auto pt=worldColumn(p,along,across);
                const auto here=gorge::section(p,pt.u,pt.v,120.f,1.f,1.f);
                if(prior.deck && here.deck) {
                    const int common=std::min(prior.lip+prior.arch,here.lip+here.arch)-std::max(prior.lip,here.lip);
                    assert(common>=3 && std::abs(prior.lip-here.lip)<=1);
                }
                prior=here;
            }
        }
#endif
        assert(open>45);
        if(crossing>0)assert(arches>0);
        const auto off=worldColumn(p,p.rib,p.width+48);
        assert(!gorge::section(p,off.u,off.v,120.f,1.f,1.f).drop);
    }
    assert(arches>500 && orientations==15);
    std::printf("Regional belt cells %d, other cells %d, distinct belt edges %d. Rock arches %d, all four trends. Water and highways preserved.\n",retained,empty,beltEdges,arches);
}
