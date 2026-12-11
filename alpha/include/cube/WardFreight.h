#pragma once
#include "cube/FarmPlots.h"
#include "cube/WollayMarket.h"

namespace cube::wollay::freight {
constexpr WardPoint berth{94,31},handles{94,29},yard{99,32},counter{72,22};
enum Station { Depot, Supplier, Market };
inline int produceCode(int material) {
    if(material==MaterialItemPumpkin)return 1;
    if(material==MaterialItemPineapple)return 2;
    return farm::newProduce(material)?3+material-farm::FirstProduce:0;
}
inline int produceId(int code) {
    return code==1?int(MaterialItemPumpkin):code==2?int(MaterialItemPineapple):code>=3?farm::FirstProduce+code-3:-1;
}
inline Station from(CartLeg leg) { return leg==CartLeg::Deliver || leg==CartLeg::Home?Supplier:leg==CartLeg::Return?Market:Depot; }
inline Station to(CartLeg leg) { return leg==CartLeg::Home?Depot:leg==CartLeg::Deliver?Market:Supplier; }

// The farm headland, then its actual approach road. The town's street graph leads
// around the tower to the ward avenue, so the laden barrow never cuts through a room.
inline std::vector<WardPoint> route(const TownPlan &town,Station start,Station finish) {
    std::vector<WardPoint> result;
    auto add=[&](WardPoint at) {
        if(!result.empty()) {
            const auto last=result.back();
            const int dx=at.u-last.u,dy=at.v-last.v;
            if(!dx && !dy)return;
            const int n=(std::max)(magnitude(dx),magnitude(dy))/8;
            for(int i=1;i<=n;++i)result.push_back({last.u+dx*i/(n+1),last.v+dy*i/(n+1)});
        }
        result.push_back(at);
    };
    const auto farmstead=farm::designated(town)?farm::fields(town):farm::Fields{};
    const bool field=farmstead.half && farmstead.track;
    if(field && (start==Supplier || finish==Supplier)) {
        const auto &d=farmstead;
        const WardPoint gate{d.u,d.v+d.front*(d.depth+2)};
        const WardPoint road{d.u+d.turn*d.track,d.v+d.front*(d.depth+(d.turn?2:d.track))};
        organic::Lot access;access.street=road;
        organic::net(town).nearest(road.u,road.v,&access.way,&access.at);
        add(gate);add(road);
        for(const auto &at:organic::routeToSquare(town,access))add(at);
        const Station other=start==Supplier?finish:start;
        add({other==Depot?handles.u:counter.u,28});add(other==Depot?handles:counter);
        if(finish==Supplier)std::reverse(result.begin(),result.end());
    } else {
        const auto at=[](Station s){return s==Depot?handles:s==Market?counter:yard;};
        const auto begin=at(start),end=at(finish);
        add(begin);add({begin.u,28});add({end.u,28});add(end);
    }
    return result;
}
inline bool pause(CartLeg leg) { return leg==CartLeg::Load || leg==CartLeg::Unload || leg==CartLeg::Restock; }

// Farm hands pack three bulk bins per run. The market accepts the food or timber
// and sends three reusable seed or supply bins back to the producer.
inline void arrive(MarketStock &stock) {
    auto &b=stock.barrow;
    switch(b.leg) {
    case CartLeg::Fetch: b.leg=CartLeg::Load;break;
    case CartLeg::Load: b.cargo=b.farmBins;b.farmBins=0;b.leg=CartLeg::Deliver;break;
    case CartLeg::Deliver:b.leg=CartLeg::Unload;break;
    case CartLeg::Unload:
        b.marketBins+=b.cargo;
        stock.units=(std::min)(MarketBatch,stock.units+2*b.cargo);
        stock.delivery=b.watch;
        b.produce=0;b.cargo=b.returnBins;b.returnBins=0;b.leg=CartLeg::Return;break;
    case CartLeg::Return:b.leg=CartLeg::Restock;break;
    case CartLeg::Restock:
        b.farmBins+=b.cargo;b.cargo=0;b.returnBins=b.marketBins;b.marketBins=0;b.leg=CartLeg::Home;break;
    case CartLeg::Home:b.leg=CartLeg::Parked;b.positioned=false;break;
    default:break;
    }
    b.waypoint=-1;
}
}
