#pragma once
#include "cube/WollayLandGeneration.h"
#include "cube/WollayWard.h"
#include "cube/WollayHome.h"
#include "cube/SettlementTier.h"
#include "cube/OrganicTown.h"
#include <algorithm>
#include <vector>

namespace cube::wollay {
struct StreetParcel {
    int left,bottom,right,top;
    bool contains(int x,int y) const { return x>=left && x<=right && y>=bottom && y<=top; }
};
inline StreetParcel streetParcel(const TownPlan &town,int u0,int v0,int u1,int v1) {
    const int x=wardX(town,{u0,v0}), y=wardY(town,{u0,v0});
    const int xx=wardX(town,{u1,v1}), yy=wardY(town,{u1,v1});
    return {(std::min)(x,xx),(std::min)(y,yy),(std::max)(x,xx),(std::max)(y,yy)};
}

// Both the terrain survey and the house builder resolve the same accepted family seat,
// including roofs over the adjacent zone. Keep the original selection and object order.
struct FrontageSeat { WardHouse house; unsigned seed; int street,row,side,lot; };
template<class Visit> void frontageSeats(const TownPlan &town,WardPoint low,int margin,Visit visit) {
    if(organic::active(town)) {
        // Revision 7: the town's own lots along its curving streets (OrganicTown.h). A lot
        // belongs to a window when its house, eaves or door path reach into it.
        for(const auto &lot:organic::lots(town).lots) {
            const int reach=lot.path+3;
            if(lot.hi[0]+reach<low.u-margin || lot.lo[0]-reach>low.u+255+margin ||
               lot.hi[1]+reach<low.v-margin || lot.lo[1]-reach>low.v+255+margin)continue;
            visit(FrontageSeat{lot.house,lot.seed,0,0,lot.house.front,lot.index});
        }
        return;
    }
    const int limit=town.extent-15;
    for(int row=-2;row<=2;++row) {
        const int street=row*town.spacing;
        if(magnitude(street)>limit-20)continue;
        // A tiered hamlet keeps only its one street, with gaps between the cottages.
        const bool hamlet=settlement::tiered(town) && settlement::tierOf(town)==settlement::HamletTier;
        if(hamlet && row!=0)continue;
        for(int side:{-1,1}) {
            if(town.size==Village && row!=0 && (row!=(town.key&4?1:-1) || side<0))continue;
            const int v=street+side*19;
            if(v+20<low.v-margin || v-20>low.v+255+margin)continue;
            for(int lot=-limit/22;lot<=limit/22;++lot) {
                const unsigned seed=landHash(town.key,lot,row*4+side);
                if(hamlet && lot && (seed>>27)%3u==0)continue;
                const int u=lot*22+int(seed%3)-1;
                if(u+11<low.u-margin || u-11>low.u+255+margin || avenueDistance(u,town.spacing)<17)continue;
                const auto sample=streetAt(town,wardX(town,{u,v}),wardY(town,{u,v}));
                if(magnitude(u)+14>=sample.extent || magnitude(v)+13>=town.extent)continue;
                const int hw=6+int((seed>>4)%3), hd=5+int((seed>>7)%3);
                bool occupied=false;
                for(int a:{-hw-2,0,hw+2})for(int b:{-hd-2,0,hd+2}) {
                    WardPoint pt{u+a,v+b};
                    const int x=wardX(town,pt),y=wardY(town,pt);
                    const auto c=streetAt(town,x,y);
                    occupied|=c.channel || c.garden || c.plaza || townPublicPlot(pt.u,pt.v) || wardQuarter(pt) ||
                        civicHallPlot(town,pt.u,pt.v) || (startingCapital(town) && magnitude(x-homeX(town))<35 && magnitude(y-homeY(town))<29);
                }
                if(occupied)continue;
                const auto kind=(seed>>10)%7==0?WardBuilding::Bakery:(seed>>12)%9==0?WardBuilding::Stable:WardBuilding::Cottage;
                visit(FrontageSeat{{kind,u,v,hw,hd,6+int((seed>>15)%3),-side},seed,street,row,side,lot});
            }
        }
    }
}
// The tiered town's counters, assigned to its family cottages nearest the square (main
// street first). A city spreads them over every other cottage. Pure function of the plan,
// so every zone of the town resolves the same shop for the same house.
struct ShopFront { int u,v,shop; };
inline std::vector<ShopFront> shopFronts(const TownPlan &town,Biome land) {
    std::vector<ShopFront> fronts;
    if(!settlement::tiered(town))return fronts;
    struct Candidate { int u,v,score; };
    std::vector<Candidate> cottages;
    if(organic::active(town)) {
        // Revision 7: each counter opens in its own quarter (OrganicTown.h districts): the
        // trades of the market street, the crafting street and the adventurers' quarter, each
        // nearest the square first, main arm before lanes. A trade whose quarter is full (or
        // that a small place lacks) takes the nearest free cottage off the farmland.
        struct Seat { int u,v,score,district; bool used; };
        std::vector<Seat> seats;
        for(const auto &lot:organic::lots(town).lots)
            if(lot.house.kind==WardBuilding::Cottage && !lot.fill) // 2.2.17: alley houses are homes
                seats.push_back({lot.house.u,lot.house.v,magnitude(lot.house.u)+magnitude(lot.house.v)+
                    (organic::net(town).ways[size_t(lot.way)].kind?90:0),organic::lotDistrict(town,lot),false});
        int roster[16];
        const int count=settlement::roster(town,land,roster,16);
        int placed[16];
        for(int i=0;i<count;++i) {
            const int want=organic::shopDistrict(roster[i]);
            // 2.2.8: a city's second counter of a trade opens in another quarter than the first,
            // and a city weaponsmith away from the ward forge's crafting street (roster()).
            int avoid[2]={-1,-1};
            for(int k=0;k<i;++k) if(roster[k]==roster[i] && placed[k]>=0) avoid[0]=placed[k];
            if(roster[i]==settlement::Weaponsmith) avoid[1]=organic::Crafting;
            int best=-1,bestScore=0;
            for(size_t s=0;s<seats.size();++s) {
                if(seats[s].used) continue;
                const int d=seats[s].district;
                if(d==avoid[0] || d==avoid[1]) continue;
                const int score=seats[s].score+(d==want?0:d==organic::Farmland?900:400);
                if(best<0 || score<bestScore || (score==bestScore && (seats[s].u<seats[size_t(best)].u ||
                   (seats[s].u==seats[size_t(best)].u && seats[s].v<seats[size_t(best)].v)))){best=int(s);bestScore=score;}
            }
            placed[i]=best<0?-1:seats[size_t(best)].district;
            if(best<0) continue;
            seats[size_t(best)].used=true;
            fronts.push_back({seats[size_t(best)].u,seats[size_t(best)].v,roster[i]});
        }
        return fronts;
    } else
    frontageSeats(town,{-65536,-65536},131072,[&](const FrontageSeat &s) {
        if(s.house.kind==WardBuilding::Cottage)
            cottages.push_back({s.house.u,s.house.v,magnitude(s.house.u)+2*magnitude(s.street)});
    });
    std::sort(cottages.begin(),cottages.end(),[](const Candidate &a,const Candidate &b) {
        return a.score!=b.score ? a.score<b.score : a.u!=b.u ? a.u<b.u : a.v<b.v;
    });
    int roster[16];
    const int count=settlement::roster(town,land,roster,16);
    const auto tier=settlement::tierOf(town);
    const size_t stride=tier>=settlement::CityTier && cottages.size()>=size_t(count)*2 ? 2 : 1;
    size_t at=0;
    for(int i=0;i<count;++i) {
        if(at>=cottages.size()) {
            if(stride==1)break;
            at=1;
            if(at>=cottages.size())break;
        }
        fronts.push_back({cottages[at].u,cottages[at].v,roster[i]});
        at+=stride;
    }
    return fronts;
}
// 2.2.8 (revision 7): which bakery and stable lots keep a trading counter. Every seventh lot used
// to be a bakery and every ninth a stable, each selling the same shelf, so a city had a dozen
// bakers side by side. Now a hamlet, village or town keeps one bakery and one stable (nearest the
// square, the bakery on the market street, the stable toward the farmland and homes); a city or
// seat keeps a second of each in another quarter. The other bakery and stable lots are family
// homes (their households keep an ordinary door trade). Pure function of the plan.
inline bool homeTradeLot(const TownPlan &town,int u,int v) {
    if(!organic::active(town)) return true;
    struct Pick { int u,v; };
    thread_local organic::TownId lastId{0,0,0,-1,0};
    thread_local std::vector<Pick> picks;
    thread_local bool lastKnown=false;
    const auto id=organic::townId(town);
    const auto &all=organic::lots(town);
    if(!(id==lastId) || lastKnown!=all.known) {
        lastId=id;lastKnown=all.known;picks.clear();
        // 2.2.9: one trading bakery and one stable in every town (a second sold the same shelf).
        const int slots=1;
        for(int kind:{int(WardBuilding::Bakery),int(WardBuilding::Stable)}) {
            const int want=kind==int(WardBuilding::Bakery)?organic::Market:organic::Residential;
            int used[2]={-1,-1};
            for(int n=0;n<slots;++n) {
                int best=-1,bestScore=0;
                for(size_t i=0;i<all.lots.size();++i) {
                    const auto &lot=all.lots[i];
                    if(int(lot.house.kind)!=kind) continue;
                    bool taken=false;
                    for(const auto &p:picks) taken=taken || (p.u==lot.house.u && p.v==lot.house.v);
                    const int d=organic::lotDistrict(town,lot);
                    if(taken || d==used[0]) continue;
                    int score=magnitude(lot.house.u)+magnitude(lot.house.v)+
                        (d==want || (kind==int(WardBuilding::Stable) && d==organic::Farmland)?0:300);
                    // Patch 725 (the player, 2026-12-09: "You should probably put the wagon travel person closest to
                    // the town exit"): the trading stable is the wagon office (TravelWays.h), so it is the
                    // stable lot nearest a gate, on the street that runs out through that gate where one is.
                    if(kind==int(WardBuilding::Stable)) {
                        const auto &n=organic::net(town);
                        int nearest=-1;
                        for(const auto &g:n.gates) {
                            const auto foot=organic::gateFrame(town,g,0,0);
                            const int away=magnitude(lot.house.u-foot.u)+magnitude(lot.house.v-foot.v);
                            if(nearest<0 || away<nearest) nearest=away;
                        }
                        const bool gateStreet=lot.way>=0 && lot.way<int(n.ways.size()) && n.ways[size_t(lot.way)].gate>=0;
                        if(nearest>=0) score=nearest+(gateStreet?0:70)+(lot.fill?400:0);
                    }
                    if(best<0 || score<bestScore){best=int(i);bestScore=score;}
                }
                if(best<0) break;
                used[n]=organic::lotDistrict(town,all.lots[size_t(best)]);
                picks.push_back({all.lots[size_t(best)].house.u,all.lots[size_t(best)].house.v});
            }
        }
    }
    for(const auto &p:picks) if(p.u==u && p.v==v) return true;
    return false;
}
inline int shopAt(const std::vector<ShopFront> &fronts,int u,int v) {
    for(const auto &f:fronts)if(f.u==u && f.v==v)return f.shop;
    return settlement::NoShop;
}
// The highest lift a house's steps can reach before the street or lane they lead to: one
// block per paved column between the door (facing +1 front, -1 rear) and the carriageway.
inline int stepRoom(const TownPlan &town,const WardHouse &h,int facing,int target) {
    const int doorV=h.v+facing*(h.halfV+1),step=target>=doorV?1:-1;
    int room=0;
    for(int dv=1;dv<=magnitude(target-doorV);++dv) {
        const WardPoint pt{h.u,doorV+step*dv};
        const auto c=streetAt(town,wardX(town,pt),wardY(town,pt));
        if(c.road || c.plaza || c.crossing || c.channel || wardReserved(town,pt) ||
           civicHallPlot(town,pt.u,pt.v) || townPublicPlot(pt.u,pt.v))break;
        ++room;
    }
    return room;
}
// A rectangle given in a house's own frame, on the town plan (houseSpot of both corners).
inline StreetParcel houseParcel(const TownPlan &p,const WardHouse &h,int u0,int v0,int u1,int v1) {
    const auto a=houseSpot(h,{u0,v0}),b=houseSpot(h,{u1,v1});
    return streetParcel(p,a.u,a.v,b.u,b.v);
}
inline void protectHome(std::vector<StreetParcel> &lots,const TownPlan &p,const WardHouse &h) {
    lots.push_back(houseParcel(p,h,h.u-h.halfU-2,h.v-h.halfV-2,h.u+h.halfU+2,h.v+h.halfV+2));
}
inline void protectFrontage(std::vector<StreetParcel> &lots,const TownPlan &p,const FrontageSeat &s) {
    const auto &h=s.house;
    protectHome(lots,p,h);
    const int side=s.seed&2?1:-1, center=h.u+side*(h.halfU-1);
    const int front=h.v+h.front*(h.halfV+1),end=front+3*h.front;
    lots.push_back(houseParcel(p,h,center-2,(std::min)(front,end),center+2,(std::max)(front,end)));
    if(organic::active(p)) {
        // The door path to the street.
        const auto &lot=organic::lots(p).lots[size_t(s.lot)];
        lots.push_back(streetParcel(p,(std::min)(lot.door.u,lot.street.u)-2,(std::min)(lot.door.v,lot.street.v)-2,
                                      (std::max)(lot.door.u,lot.street.u)+2,(std::max)(lot.door.v,lot.street.v)+2));
    }
}
}
