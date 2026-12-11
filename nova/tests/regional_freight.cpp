#if __has_include("cube/CivilianPatrol.h")
#include "cube/CivilianPatrol.h"
#endif
#include "cube/RegionalFreight.h"
#if __has_include("cube/RiverTerrace.h")
#include "cube/RiverTerrace.h"
#endif
#include "cube/Inventory.h"
#include "cube/BytesIO.h"
#include <cassert>
#include <cstdio>
#include <set>

using namespace cube;

static roads::Town town(int x,int y,int radius,int seed=37) {
    return {wollay::townPlan(seed,x*2048+1152,y*2048+1152,float(radius)),100,x,y};
}
static void roadsAndDestinations() {
    // Recorded 2015 territory. Trading village (8307840,8369280)
    // stands between two distinct, actual regional seats.
    std::vector<roads::Town> registered={town(4056,4085,704,500954981),town(4056,4086,300,494642812),town(4056,4087,704,99993653)};
    assert(registered[1].plan.cx==8307840 && registered[1].plan.cy==8369280);
    for(int goalY:{4085,4087}) {
        auto r=freight::seatRoad(registered,4056,4086,4056,goalY);
        assert(r.dx==4056 && r.dy==goalY && r.nextY==goalY && r.blocks==2048);
    }
    const std::vector<roads::Town> chain={town(20,20,180),town(21,20,300),town(22,20,400),town(23,20,704),town(30,20,704)};
    const auto r=freight::seatRoad(chain,20,20);
    assert(r.dx==23 && r.nextX==21 && r.blocks==6144);
    assert(freight::seatRoad(chain,21,20,23,20).nextX==22);
    assert(freight::seatRoad(chain,20,20,30,20).dx==-1);
    assert(freight::seatRoad(chain,18,21).dx==-1);
    assert(freight::seatRoad(chain,20,20,23,20,2).dx==-1);
}
static void cargoAndCash() {
    std::set<std::string> assets;
    for(int biome=0;biome<5;++biome) {
        const auto order=wollay::tradingCargo(wollay::Biome(biome))[2];
        Item raw;raw.category=ItemCategoryMaterial;raw.id=order.item;raw.material=order.material;
        assert(!freight::parcel(raw) && freight::rawUnits(raw,order) && order.count>=3);
        Inventory pack;raw.level=3;pack.add(raw);assert(pack.m_inventoryTabs[InventoryTabMaterials][0].quantity==3);
        Item marked=raw;marked.level=1;marked.modifier=freight::stamp(8191,4071);marked.formulaCategory=123456+biome+1;
        assert(freight::parcel(marked) && !freight::rawUnits(marked,order));
        assert(freight::originX(marked)==8191 && freight::originY(marked)==4071);
        assets.insert(freight::art(marked));
        BytesIO saved;saved.write(&marked,sizeof(marked));saved.m_offset=0;
        Item cold;saved.read(&cold,sizeof(cold));assert(cold==marked);
        pack.add(cold);assert(pack.m_inventoryTabs[InventoryTabMaterials].size()==2);
        Item other=cold;other.formulaCategory+=8;pack.add(other);
        assert(pack.m_inventoryTabs[InventoryTabMaterials].size()==3 && !(cold==other));
        Item coin;coin.category=ItemCategoryCoin;coin.material=ItemMaterialCopper;coin.level=17;
        pack.add(coin);assert(pack.m_copperBalance==17);
    }
    assert(assets.size()==5);
}
static void loadingApron() {
    for(int dx:{-1,0,1})for(int dy:{-1,0,1}) {
        if(std::abs(dx)+std::abs(dy)!=1)continue;
        for(int side:{-15,15}) {
            freight::Landing p{1000+dx*120,1000+dy*120,dx,dy,1000,1000,36,side,true};
            auto covered=[&](int u,int v){return freight::quayBed(p,1000+dx*u-dy*v,1000+dy*u+dx*v);};
            for(int v=std::min(-side,0);v<=std::max(-side,0);++v)assert(covered(0,v));
            for(int u=0;u<=138;++u)for(int v=-2;v<=2;++v)assert(covered(u,v));
            assert(covered(129,4) && !covered(129,5) && !covered(95,9) && !covered(140,0));
        }
    }
    assert(!freight::quayBed({},12,12));
}
int main() {
#if __has_include("cube/RiverTerrace.h")
    // Exact agreement with the original terrain equation across depressions,
    // upward banks and the narrow runs that actually contain boating water.
    for(int i=-3000;i<=50000;++i) {
        const float ground=(std::max)(0.f,i/111.f);
        const int surface=int(ground)/5*5;
        float depth=(ground-surface)/5.f;
        if(depth<.5f)depth*=2.f;
        else {depth=1.f-(depth-.5f)*4.f;if(depth<0)depth=(depth+1.f)*(depth+1.f)-1.f;}
        const int bed=depth<0?int(surface-depth*5.f):surface;
        const int first=int(surface-depth*5.f+2.f);
        const auto terrace=cube::river::column(i/111.f);
        assert(terrace.water==surface && terrace.bed==bed && terrace.firstWet==first &&
               terrace.depth==depth && terrace.wetLayers()==(std::max)(0,surface-first+1));
    }
    for(auto direction:{std::pair<int,int>{1,0},{-1,0},{0,1},{0,-1}}) {
        const int dx=direction.first,dy=direction.second;
        cube::freight::Landing river{1000+180*dx,2000+180*dy,dx,dy,1000,2000,92,15,true,65,12};
        auto reserved=[&](int u,int v){return cube::freight::quayBed(river,river.x+dx*u-dy*v,river.y+dy*u+dx*v);};
        assert(reserved(12,5) && !reserved(13,5) && !reserved(12,6));
#if __has_include("cube/QuayChannel.h")
        for(int water:{0,65}) {
            river.water=water;river.span=water?12:18;
            for(int u=2;u<=14;++u)for(int v=6;v<=8;++v) {
                const int x=river.x+dx*u-dy*v,y=river.y+dy*u+dx*v;
                assert(cube::freight::quayDepthAt(river,x,y)>=2);
            }
            for(int u=river.span;u<=cube::freight::quayMouth(river);++u) {
                int center=7-std::min(4,(u-river.span)/3);
                for(int v=center-1;v<=center+1;++v)assert(cube::freight::dredgedDepth(river,u,v)>=2);
            }
            assert(!cube::freight::dredgedDepth(river,-2,7));
            assert(!cube::freight::dredgedDepth(river,5,-6));
            assert(!cube::freight::dredgedDepth(river,cube::freight::quayMouth(river)+1,3));
        }
#endif
    }
#endif

#if __has_include("cube/HarborCrew.h")
    for(int span:{12,18})for(int hand:{0,1})for(int day:{0,1})for(int hour=0;hour<24;++hour)
    for(int rain:{0,1})for(int stock:{0,13,1021}) {
        freight::Landing pier; pier.span=span;
        for(int minute=0;minute<60;minute+=5) {
            const auto stop=freight::deckDuty(pier,hand,day,(hour*60+minute)*60000,rain!=0,stock);
            const int tag=freight::dutyTag(hand,stop.task,stock);
            assert(freight::isCrew(tag) && (tag&1)==hand && freight::duty(tag)==stop.task && freight::dockStock(tag)==stock);
            assert(stop.u>=3 && stop.u<=span-2 && stop.v>=-1 && stop.v<=2);
            assert((stop.task==freight::CountScales)==(!hand && hour>=6 && hour<19));
            if(stop.task==freight::CarryLoad)assert(stock && !rain && hand);
            if(hour<6 || hour>=19) {
                const auto relief=freight::deckDuty(pier,1-hand,day,hour*3600000,rain!=0,stock);
                assert((stop.task==freight::TendLamp)!=(relief.task==freight::TendLamp));
            }
        }
    }
    assert(freight::crewId(8340608,8397952,0)!=freight::crewId(8340608,8397952,1));
    assert(freight::crewId(8340608,8397952,1)!=freight::crewId(8340608+2048,8397952,1));
#endif
#if __has_include("cube/CivilianPatrol.h")
    {
        const auto town=wollay::townPlan(507852005,8389760,8385664,704.f);
        freight::Site dock;dock.active=true;dock.city=true;dock.tableX=8389482;dock.tableY=8385651;
        assert(wollay::inhabitedApproach(town,dock,8389504,8385664));
        assert(wollay::inhabitedApproach(town,dock,8389469,8385654));
        assert(!wollay::outsideTownRoute(town,dock,8389430,8385651,8389520,8385651));
        assert(wollay::outsideTownRoute(town,dock,8389300,8385674,8389370,8385674));
        const auto wild=wollay::townPlan(0,town.cx,town.cy,550.f);
        assert(!wollay::inhabitedApproach(wild,dock,town.cx,town.cy));
        for(int turn:{0,1})for(int sign:{-1,1}) {
            const int dx=turn?0:sign,dy=turn?sign:0;
            dock.port={town.cx+dx*720,town.cy+dy*720,dx,dy,town.cx+dx*500,town.cy+dy*500,30,15,true,0,18};
            const auto &p=dock.port;
            assert(wollay::inhabitedApproach(town,dock,p.x+dx*6+dy*2,p.y+dy*6-dx*2));
            assert(wollay::inhabitedApproach(town,dock,p.x+dx*20-dy*15,p.y+dy*20+dx*15));
            assert(!wollay::inhabitedApproach(town,dock,p.x-dy*90,p.y+dx*90));
        }
    }
#endif
    const auto empty=freight::receivingNotice(0,L"shimmer mushrooms");
    const auto first=freight::receivingNotice(1,L"shimmer mushrooms");
    const auto many=freight::receivingNotice(23,L"shimmer mushrooms");
    assert(empty.find(L"country market")!=std::wstring::npos && empty.find(L"last cart")==std::wstring::npos);
    assert(first.find(L"one load. The last cart brought shimmer mushrooms.")!=std::wstring::npos);
    assert(many.find(L"23 loads. The last cart brought shimmer mushrooms.")!=std::wstring::npos);
    roadsAndDestinations();cargoAndCash();loadingApron();
    std::puts("regional markets: two actual 2015 seats, intermediate market, detached road, five tagged cargo models, cash, cold inventory and eight quay approaches");
}
