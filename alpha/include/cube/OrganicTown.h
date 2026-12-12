#pragma once
// Revision 7 town lots: every house of an organic town (OrganicStreets.inl) stands on a lot
// along one of its streets, faces that street and has a straight door path to it. The lots are
// a pure function of the plan, cached per town, and enumerated in one fixed order, so the house
// builder, the parcel survey, the shops, the households and every zone agree.
#include "cube/WollayWard.h"
#include "cube/GrandWonders.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace cube::wollay::organic {

struct Lot {
    WardHouse house;          // in its own frame; house.across when it faces +-u
    unsigned seed=0;
    int way=-1,at=0;          // the street it faces, and that street's point nearest the door
    int index=0;              // order in the town
    int path=0;               // columns from the door step to the street
    int dirU=0,dirV=0;        // plan direction from the door toward the street
    WardPoint door{0,0};      // plan column just outside the front door
    WardPoint street{0,0};    // plan column where the door path meets the street
    int lo[2]={0,0},hi[2]={0,0}; // plan bounds of the house with its eaves
    bool fill=false;          // 2.2.17: a grand city's back-alley lot (fillAlleys), after every street lot
    int alley=-1;             // its alley (Lots::alleys)
};
// 2.2.17 (the player: "in the larger cities with the big walls, all the houses are kinda just in 1 spot and
// the rest of it is empty"): a grand walled city (City or Capital, revision 7; never a village, hamlet
// or open market town) fills the walled ground its streets left empty. Straight back alleys leave the
// streets through gaps between the houses and run into each empty pocket; houses line them
// (fill lots); what is left becomes the city's squares: markets, plazas, a moot hall, gardens and,
// on the canal, docks (CityQuarters.h dresses them, and lays the sewers under the alleys).
struct Alley { int parent=-1,joint=0; float u0=0,v0=0,u1=0,v1=0; int half=2; int district=0; };
enum PieceKind { PieceMarket, PiecePlaza, PieceMootHall, PieceGarden, PieceDock,
                 // 2.2.17 (the player: "do more than just crime and rats"): rarer finds, one of each at most.
                 PieceArena, PieceLibrary, PieceFoundersHall, PieceNobleGarden, PieceStage, PieceBlackMarket,
                 PieceWatchHouse, PieceHiddenCourt,
                 // Patch 711: a wide capital's landmark, which SettlementWorks builds (Piece::work says which).
                 PieceLandmark,
                 // Patch 731: one of a wide capital's wonders (GrandWonders.h; Piece::work says which).
                 PieceWonder, PieceCount };
// Patch 711 (the player, 2026-12-07: "There needs to be more unique structures, not just buildings"): the landmarks
// a wide capital's wards keep on their largest open pockets.
enum Landmark { LandUndercity, LandSpire, LandRotunda, LandBones, LandColossus, LandIsle, LandKeep, LandCircle };
struct Piece { int kind=PiecePlaza; int u=0,v=0,r=8; int dirU=0,dirV=1; int work=-1; };
struct Lots {
    std::vector<Lot> lots; bool known=false;
    std::vector<Alley> alleys; std::vector<Piece> pieces;
    int pockets[4]={0,0,0,0};   // how many leftover pockets had room for a square of half size 10, 12, 14, 16
    // Alley index grid (16-block cells over the town frame), for streetAt.
    int gridLo=0,gridCells=0; std::vector<std::vector<int>> grid;
};
// The walled cities that get alleys, quarters, sewers, crime and city work: City and Capital only.
inline bool grandCity(const TownPlan &p) {
    return active(p) && (p.size==City || p.size==Capital) && !openMarketTown(p.size);
}
inline float alleyDistance(const Alley &a,float u,float v) {
    const float du=a.u1-a.u0,dv=a.v1-a.v0,l=du*du+dv*dv;
    const float t=l>0?std::clamp(((u-a.u0)*du+(v-a.v0)*dv)/l,0.f,1.f):0.f;
    return std::hypot(u-a.u0-du*t,v-a.v0-dv*t);
}
inline int alleyIndexAt(const Lots &L,int u,int v,float pad=0.f) {
    if(L.alleys.empty() || L.gridCells<=0) return -1;
    const int cu=(u-L.gridLo)/16,cv=(v-L.gridLo)/16;
    if(u<L.gridLo || v<L.gridLo || cu>=L.gridCells || cv>=L.gridCells) return -1;
    for(int i:L.grid[size_t(cu)*size_t(L.gridCells)+size_t(cv)]) {
        const auto &a=L.alleys[size_t(i)];
        if(alleyDistance(a,float(u),float(v))<=float(a.half)+.5f+pad) return i;
    }
    return -1;
}

// Districts: see wayDistrict below.
enum District { Residential, Market, Crafting, Adventurers, Farmland };
inline int wayDistrict(const TownPlan &p,const Net &n,int way);
inline const Lots &lots(const TownPlan &p);
// Back alleys, their lots and the quarter pieces of a grand city, after its street lots.
// Patch 709: the lots laid so far, by 32-block cells. A wide capital has thousands of lots, and each new one
// was weighed against every other; this finds the same lots (those whose bounds, widened by two, hold the
// asked point or meet the asked box) from the cells about it, so every town lays out exactly as before.
struct LotIndex {
    static constexpr int Cell=32;
    int lo=0,cells=0;
    std::vector<std::vector<int>> grid;
    void start(int reach) { lo=-reach;cells=(2*reach)/Cell+2;grid.assign(size_t(cells)*size_t(cells),{}); }
    int cell(int a) const { return std::clamp((a-lo)/Cell,0,cells-1); }
    void add(const Lot &l,int i) {
        for(int cu=cell(l.lo[0]-2);cu<=cell(l.hi[0]+2);++cu)
            for(int cv=cell(l.lo[1]-2);cv<=cell(l.hi[1]+2);++cv) grid[size_t(cu)*size_t(cells)+size_t(cv)].push_back(i);
    }
    template<class F> bool any(int u0,int v0,int u1,int v1,F &&f) const {
        for(int cu=cell(u0);cu<=cell(u1);++cu)
            for(int cv=cell(v0);cv<=cell(v1);++cv)
                for(int i:grid[size_t(cu)*size_t(cells)+size_t(cv)]) if(f(i)) return true;
        return false;
    }
};
inline void fillAlleys(const TownPlan &p,const Net &net,Lots &out) {
    if(!grandCity(p)) return;
    const int tier=tierIndex(p);
    // Patch 709: a grand capital's ground is ten times a city's: a coarser lattice, and as many more back
    // alleys and squares as that ground has pockets for.
    const bool wide=grandCapital(p) && p.extent>=GrandExtent;
    const int G=wide?4:2,R=p.extent+8,N=(2*R)/G+1;
    auto idx=[&](int cu,int cv){return size_t(cu)*size_t(N)+size_t(cv);};
    auto cellU=[&](int c){return -R+c*G;};
    std::vector<unsigned char> busy(size_t(N)*size_t(N),0);
    const auto &edge=outline(p);
    const auto known=links(p);
    // Patch 769: towerDistance(p,u,v)<12 without the distance to every tower of the wall: a tower 12 or more
    // away along either axis is 12 or more away (the same answer, a grand capital's layout made far faster).
    auto nearTower=[&](int u,int v) {
        for(const auto &t:edge.towers) {
            const float du=t.first-u,dv=t.second-v;
            if(du>=12.f || du<=-12.f || dv>=12.f || dv<=-12.f) continue;
            if(std::hypot(du,dv)<12.f) return true;
        }
        return false;
    };
    for(int cu=0;cu<N;++cu) for(int cv=0;cv<N;++cv) {
        const int u=cellU(cu),v=cellU(cv);
        bool b=std::hypot(float(u),float(v))-edge.radiusAt(float(u),float(v))>-12.f;
        b=b || magnitude(v)>p.extent-14 || magnitude(u)>perimeter(p,v)-14;
        b=b || net.nearest(u,v)<=3.f || civicLot(p,u,v,3) || known->wet(u,v) || nearTower(u,v);
        b=b || oldWallGap(p,net,u,v)<6.f;
        busy[idx(cu,cv)]=b?1:0;
    }
    // (Patch 709: the cells taken since the room left was last measured, so that it is measured on from them.)
    std::vector<int> fresh;
    auto mark=[&](int u0,int v0,int u1,int v1) {
        for(int cu=(std::max)(0,(u0+R)/G);cu<=(std::min)(N-1,(u1+R)/G+1);++cu)
            for(int cv=(std::max)(0,(v0+R)/G);cv<=(std::min)(N-1,(v1+R)/G+1);++cv)
                if(!busy[idx(cu,cv)]) { busy[idx(cu,cv)]=1;fresh.push_back(int(idx(cu,cv))); }
    };
    auto free=[&](int u,int v){
        const int cu=(u+R)/G,cv=(v+R)/G;
        return u>=-R && v>=-R && cu<N && cv<N && !busy[idx(cu,cv)];
    };
    // Patch 731 (the player, 2026-12-09: "Add at least 30 new unique kinds of structures to add to the grand cities
    // ... Make sure they all vary wildly in size"): the twelve great works of a wide capital and its three widest courts
    // (GrandWonders.h) stand on its streets, outside the old city. Each takes a square of ground between the streets, in its
    // own ward where one is wide enough, close against a street's side, and the houses that were laid on
    // that ground are not built: so a hall or a pyramid fifty blocks across is seen from the street, and is
    // not shut in a back court behind a row of houses. Before the alleys, which fill what is left.
    if(wide) {
        std::vector<int> room(busy.size());
        std::vector<int> queue;
        // Patch 769: after the first count the room is carried on from the cells taken since (fresh), as the
        // alleys' transform below does: the very distances a fresh count gives, without twelve full counts.
        bool counted=false;
        auto measure=[&]() {
            queue.clear();
            if(!counted) {
                for(size_t i=0;i<busy.size();++i){room[i]=busy[i]?0:1<<20;if(busy[i])queue.push_back(int(i));}
                counted=true;
            } else {
                queue=fresh;
                for(int i:queue) room[size_t(i)]=0;
            }
            fresh.clear();
            for(size_t h=0;h<queue.size();++h) {
                const int i=queue[h],cu=i/N,cv=i%N;
                for(int du=-1;du<=1;++du) for(int dv=-1;dv<=1;++dv) {
                    const int a=cu+du,b=cv+dv;
                    if(a<0||b<0||a>=N||b>=N) continue;
                    const size_t j=idx(a,b);
                    if(room[j]>room[size_t(i)]+1){room[j]=room[size_t(i)]+1;queue.push_back(int(j));}
                }
            }
        };
        std::vector<char> gone(out.lots.size(),0);
        bool any=false;
        for(int k=0;k<grandworks::StreetWorks;++k) {
            const grandworks::Spec &sp=grandworks::spec(k);
            const int need=(std::max)(sp.across,sp.deep)+4,cells=(need+G-1)/G+1;
            measure();
            int bu=0,bv=0;unsigned low=~0u;bool found=false;
            for(int cu=0;cu<N;++cu) for(int cv=0;cv<N;++cv) {
                const int d=room[idx(cu,cv)];
                if(d<cells || d>cells+2) continue;                       // wide enough, and against a street
                const int u=cellU(cu),v=cellU(cv);
                const float r=std::hypot(float(u),float(v));
                if(r<336.f+float(need) || r>edge.radiusAt(float(u),float(v))-float(need)-30.f) continue;
                unsigned score=mix(p.key^0x776f6e64u,cu*31+k,cv)>>2;
                if(sp.ward>=0 && wardAt(p,net,u,v)!=sp.ward) score|=0x80000000u;
                else if(d>cells) score|=0x40000000u;
                if(score<low){low=score;bu=u;bv=v;found=true;}
            }
            if(!found) continue;
            Piece q;q.kind=PieceWonder;q.work=k;q.u=bu;q.v=bv;q.r=(std::max)(sp.across,sp.deep)+1;
            // Its front to the street that passes nearest.
            float road=1e9f;
            static const int axes[4][2]={{0,1},{0,-1},{1,0},{-1,0}};
            for(const auto &ax:axes) for(int s=need-6;s<=need+16;s+=2) {
                const float d=net.nearest(bu+ax[0]*s,bv+ax[1]*s)+float(s);
                if(d<road){road=d;q.dirU=ax[0];q.dirV=ax[1];}
            }
            out.pieces.push_back(q);
            for(size_t i=0;i<out.lots.size();++i) {
                const auto &l=out.lots[i];
                const int lu=(std::min)(l.lo[0],(std::min)(l.door.u,l.street.u)),hu=(std::max)(l.hi[0],(std::max)(l.door.u,l.street.u));
                const int lv=(std::min)(l.lo[1],(std::min)(l.door.v,l.street.v)),hv=(std::max)(l.hi[1],(std::max)(l.door.v,l.street.v));
                if(lu<=bu+need && hu>=bu-need && lv<=bv+need && hv>=bv-need){gone[i]=1;any=true;}
            }
            mark(bu-need-2,bv-need-2,bu+need+2,bv+need+2);
        }
        fresh.clear();
        if(any) {
            size_t keep=0;
            for(size_t i=0;i<out.lots.size();++i) if(!gone[i]) { if(keep!=i) out.lots[keep]=out.lots[i]; out.lots[keep].index=int(keep); ++keep; }
            out.lots.resize(keep);
        }
    }
    LotIndex streetIndex;
    streetIndex.start(p.extent+40);
    for(size_t i=0;i<out.lots.size();++i) streetIndex.add(out.lots[i],int(i));
    for(const auto &l:out.lots) {
        mark(l.lo[0]-2,l.lo[1]-2,l.hi[0]+2,l.hi[1]+2);
        mark((std::min)(l.door.u,l.street.u)-3,(std::min)(l.door.v,l.street.v)-3,
             (std::max)(l.door.u,l.street.u)+3,(std::max)(l.door.v,l.street.v)+3);
    }
    std::vector<int> dist(busy.size());
    bool measured=false;
    // The room left at every cell (its steps to the nearest taken cell). After the first time it is carried on
    // from the cells taken since, which gives the very distances a fresh count would.
    auto transform=[&]() {
        std::vector<int> queue;
        if(!measured) {
            queue.reserve(busy.size());
            for(size_t i=0;i<busy.size();++i){dist[i]=busy[i]?0:1<<20;if(busy[i])queue.push_back(int(i));}
            measured=true;
        } else {
            queue=fresh;
            for(int i:queue) dist[size_t(i)]=0;
        }
        fresh.clear();
        for(size_t h=0;h<queue.size();++h) {
            const int i=queue[h],cu=i/N,cv=i%N;
            for(int du=-1;du<=1;++du) for(int dv=-1;dv<=1;++dv) {
                const int a=cu+du,b=cv+dv;
                if(a<0||b<0||a>=N||b>=N) continue;
                const size_t j=idx(a,b);
                if(dist[j]>dist[size_t(i)]+1){dist[j]=dist[size_t(i)]+1;queue.push_back(int(j));}
            }
        }
    };
    auto best=[&](int &bu,int &bv)->int {
        int top=0;unsigned tie=0;bu=bv=0;
        for(int cu=0;cu<N;++cu) for(int cv=0;cv<N;++cv) {
            const int d=dist[idx(cu,cv)];
            if(d>=(1<<20) || d<top) continue;
            const unsigned h=mix(p.key,cu,cv*7+3);
            if(d>top || (d==top && h<tie)){top=d;tie=h;bu=cellU(cu);bv=cellU(cv);}
        }
        return top*G;
    };
    // A straight run from (u0,v0) toward (u1,v1) clear of every street lot (by `pad`), civic lot and water.
    auto clearRun=[&](double u0,double v0,double u1,double v1,double skip,double pad) {
        const double len=std::hypot(u1-u0,v1-v0);
        for(double s=skip;s<=len;s+=1.) {
            const double t=s/len;const int u=int(std::lround(u0+(u1-u0)*t)),v=int(std::lround(v0+(v1-v0)*t));
            if(civicLot(p,u,v,1) || known->wet(u,v)) return false;
            if(streetIndex.any(u,v,u,v,[&](int i) {
                   const auto &l=out.lots[size_t(i)];
                   return u>=l.lo[0]-pad && u<=l.hi[0]+pad && v>=l.lo[1]-pad && v<=l.hi[1]+pad; })) return false;
            if(s>skip+2 && net.nearest(u,v)<=0.f) return false;   // never across another street
        }
        return true;
    };
    const int caps[]={0,0,0,10,wide?170:22};
    const int gapLow[]={8,3,2,1,1},gapSpan[]={15,10,8,6,5};
    const size_t streetLots=out.lots.size();
    transform();
    for(int attempt=0;attempt<(wide?260:64) && int(out.alleys.size())<caps[tier];++attempt) {
        int cu0=0,cv0=0;
        const int room=best(cu0,cv0);
        if(room<(tier==4?20:15)) break;
        // Square to the town's frame, like a city block's back lane: the nearest street met along
        // one of the four axes from the pocket, whose straight run in passes between the houses.
        struct Mouth { double u=0,v=0; int half=3; } P;
        int bestWay=-1,bestAt=0;double bestLen=1e9,du=0,dv=0;
        static const int axes[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        int startU=cu0,startV=cv0;(void)startU;(void)startV;
        for(int t=0;t<4*25;++t) {
            const auto &ax=axes[t%4];
            // Shifted across the pocket in 2-block steps, out to 24 either side, to find a gap.
            const int shift=((t/4)&1?1:-1)*((t/4+1)/2)*2;
            const int su=cu0+ax[1]*shift,sv=cv0+ax[0]*shift;
            if(!free(su,sv)) continue;
            int hitU=0,hitV=0;bool hit=false;
            for(int k=4;k<=150 && !hit;++k) {
                hitU=su+ax[0]*k;hitV=sv+ax[1]*k;
                if(net.nearest(hitU,hitV)<=0.f) hit=true;
                else if(std::hypot(float(hitU),float(hitV))-edge.radiusAt(float(hitU),float(hitV))>-8.f) break;
            }
            const double len=std::hypot(double(hitU-su),double(hitV-sv));
            if(!hit || len>=bestLen) continue;
            if(!clearRun(hitU,hitV,su,sv,1.,1.5)) continue;
            int way=-1,at=0;float d=1e9f;
            for(size_t k=0;k<net.ways.size();++k){int i=0;const float e=lineDistance(net.ways[k],hitU,hitV,&i);if(e<d){d=e;way=int(k);at=i;}}
            if(way<0) continue;
            bestWay=way;bestAt=at;bestLen=len;P.u=hitU;P.v=hitV;P.half=0;du=-ax[0];dv=-ax[1];startU=su;startV=sv;
        }
        if(bestWay<0) { mark(cu0-room/2,cv0-room/2,cu0+room/2,cv0+room/2); transform(); continue; }
        // On past the pocket's middle while the ground stays free.
        double reach=bestLen;
        for(double s=bestLen;s<bestLen+room-6;s+=2.) {
            if(!free(int(std::lround(P.u+du*(s+6))),int(std::lround(P.v+dv*(s+6))))) break;
            reach=s;
        }
        Alley a;a.parent=bestWay;a.joint=bestAt;a.half=1; // a 3-wide back alley
        a.u0=float(P.u);a.v0=float(P.v);a.u1=float(P.u+du*reach);a.v1=float(P.v+dv*reach);
        a.district=wayDistrict(p,net,bestWay);
        const int ai=int(out.alleys.size());
        out.alleys.push_back(a);
        // Its houses: both sides, facing the alley, wherever the ground is free.
        const double nuL=-dv,nvL=du;
        for(int side:{-1,1}) {
            int counter=0;
            for(double s=P.half+4.;s<reach-4;) {
                const unsigned seed=mix(p.key^0x616c6cu,ai*4099+(side>0),counter++);
                int hw=6+int((seed>>4)%3),hd=5+int((seed>>7)%3);
                if(tier==4 && hw<7) ++hw;
                const int gap=gapLow[tier]+int((seed>>23)%unsigned(gapSpan[tier]));
                const double u=P.u+du*(s+hw+1),v=P.v+dv*(s+hw+1);
                const double nu=nuL*side,nv=nvL*side;
                const bool across=std::fabs(nu)>std::fabs(nv);
                const int dirU=across?(nu>0?-1:1):0,dirV=across?0:(nv>0?-1:1);
                const int back=1+int((seed>>13)%3u);
                const double reachOut=a.half+back+hd+1;
                const int cu=int(std::lround(u+nu*reachOut)),cv=int(std::lround(v+nv*reachOut));
                Lot lot;
                lot.house={WardBuilding::Cottage,cu,cv,hw,hd,6+int((seed>>15)%3),across?dirU:dirV};
                lot.house.across=across;
                const int eu=across?hd+1:hw+1,ev=across?hw+1:hd+1;
                lot.lo[0]=cu-eu;lot.hi[0]=cu+eu;lot.lo[1]=cv-ev;lot.hi[1]=cv+ev;
                bool clear=true;
                for(int x=lot.lo[0]-1;clear && x<=lot.hi[0]+1;x+=2)
                    for(int y=lot.lo[1]-1;clear && y<=lot.hi[1]+1;y+=2)
                        clear=free(x,y) && alleyDistance(a,float(x),float(y))>a.half+.5f;
                if(clear) for(size_t k=streetLots;k<out.lots.size() && clear;++k) {
                    const auto &l=out.lots[k];
                    clear=!(lot.lo[0]<=l.hi[0]+2 && lot.hi[0]>=l.lo[0]-2 && lot.lo[1]<=l.hi[1]+2 && lot.hi[1]>=l.lo[1]-2);
                }
                if(!clear){s+=3;continue;}
                const WardPoint step=houseSpot(lot.house,{cu,cv+lot.house.front*(hd+2)});
                int k=0;
                for(;k<=12;++k) if(alleyDistance(a,float(step.u+dirU*k),float(step.v+dirV*k))<=float(a.half)) break;
                if(k>12){s+=3;continue;}
                lot.seed=seed;lot.way=bestWay;lot.at=bestAt;lot.path=k;lot.dirU=dirU;lot.dirV=dirV;lot.door=step;
                lot.street={step.u+dirU*k,step.v+dirV*k};
                lot.index=int(out.lots.size());lot.fill=true;lot.alley=ai;
                ++lot.house.halfU;++lot.house.halfV;   // as the street lots (2.2.16 roomier houses)
                out.lots.push_back(lot);
                streetIndex.add(lot,lot.index);
                s+=2*hw+2+gap;
            }
        }
        // The alley and its houses are taken.
        const float lu=(std::min)(a.u0,a.u1)-a.half-3,hu=(std::max)(a.u0,a.u1)+a.half+3;
        const float lv=(std::min)(a.v0,a.v1)-a.half-3,hv=(std::max)(a.v0,a.v1)+a.half+3;
        for(int x=int(lu);x<=int(hu);x+=G) for(int y=int(lv);y<=int(hv);y+=G)
            if(alleyDistance(a,float(x),float(y))<=a.half+3.f) mark(x,y,x,y);
        for(size_t k=streetLots;k<out.lots.size();++k)
            if(out.lots[k].alley==ai) mark(out.lots[k].lo[0]-2,out.lots[k].lo[1]-2,out.lots[k].hi[0]+2,out.lots[k].hi[1]+2);
        transform();
    }
    // The squares in what is left: a moot hall (two in a capital), markets on the market street,
    // plazas and gardens elsewhere.
    int temples=0;const int templeCap=wide?6:tier==4?2:1;
    // Patch 711: what each ward of a wide capital wants built, and the pocket each needs (its half size and one).
    // The first seven are found a place whatever the pockets (below).
    struct Wish { int ward,mark,need; };
    static const Wish wishes[]={
        {WardWarrens,LandUndercity,9},{WardArcane,LandSpire,10},{WardNoble,LandRotunda,12},{WardCommons,LandBones,15},
        {WardMerchant,LandColossus,13},{WardArtisan,LandIsle,13},{WardWarrens,LandKeep,7},
        {WardCrown,LandRotunda,12},{WardArcane,LandIsle,13},{WardNoble,LandColossus,13},{WardWarrens,LandKeep,7},
        {WardCommons,LandCircle,5},{WardWarrens,LandBones,15},{WardMerchant,LandRotunda,12},{WardCrown,LandColossus,13},
        {WardArtisan,LandCircle,5},{WardArcane,LandCircle,5}};
    constexpr int Wishes=int(sizeof(wishes)/sizeof(wishes[0]));
    bool granted[Wishes]={};
    auto landmark=[&](Piece &q) {
        if(!wide) return false;
        const int ward=wardAt(p,net,q.u,q.v);
        for(int k=0;k<Wishes;++k) {
            if(granted[k] || wishes[k].ward!=ward || q.r<wishes[k].need) continue;
            granted[k]=true;q.kind=PieceLandmark;q.work=wishes[k].mark;q.r=wishes[k].need+1;
            return true;
        }
        return false;
    };
    // Patch 731: the capital's lesser wonders (GrandWonders.h) take pockets as the landmarks do: each pocket is
    // offered to the largest wonder not yet built that fits it, its own ward's first.
    bool raised[grandworks::Count]={};
    auto wonder=[&](Piece &q) {
        if(!wide) return false;
        const int ward=wardAt(p,net,q.u,q.v);
        int pick=-1;
        for(int pass=0;pass<2 && pick<0;++pass) for(int k=grandworks::StreetWorks;k<grandworks::Count;++k) {
            const grandworks::Spec &sp=grandworks::spec(k);
            if(raised[k] || q.r<grandworks::need(k)) continue;
            if(pass==0 && sp.ward>=0 && sp.ward!=ward) continue;
            if(grandworks::need(k)<q.r-(pass?6:8)) continue;          // a small one keeps for a small pocket
            pick=k;break;
        }
        if(pick<0) return false;
        raised[pick]=true;q.kind=PieceWonder;q.work=pick;q.r=grandworks::need(pick)-1;
        float road=1e9f;
        static const int axes[4][2]={{0,1},{0,-1},{1,0},{-1,0}};
        for(const auto &ax:axes) for(int s=q.r;s<=q.r+40;s+=4) {
            const float d=net.nearest(q.u+ax[0]*s,q.v+ax[1]*s)+float(s);
            if(d<road){road=d;q.dirU=ax[0];q.dirV=ax[1];}
        }
        return true;
    };
    for(int n=0;n<(wide?170:tier==4?18:11);++n) {
        int cu0=0,cv0=0;
        const int room=best(cu0,cv0);
        if(room<(wide?7:10)) break;
        Piece q;q.u=cu0;q.v=cv0;q.r=(std::min)(16,room-3);
        for(int k=0;k<4;++k) if(q.r>=10+2*k) ++out.pockets[k];
        int w=-1;
        float bd=1e9f;
        for(size_t k=0;k<net.ways.size();++k){int at=0;const float d=lineDistance(net.ways[k],cu0,cv0,&at);if(d<bd){bd=d;w=int(k);}}
        const int district=w>=0?wayDistrict(p,net,w):Residential;
        const unsigned h=mix(p.key,cu0,cv0^0x5051);
        // The larger pockets carry the city's one-of-a-kind places first, in a seeded order: a
        // fighting pit, the archive, a founders' hall over its vault (capitals), a noble's garden, a
        // performers' stage, the watch house with its bounty board, a black market behind a false
        // door and a hidden courtyard with a cache; then moot halls, markets, plazas and gardens.
        static const int rare[]={PieceArena,PieceLibrary,PieceFoundersHall,PieceNobleGarden,PieceStage,
                                 PieceWatchHouse,PieceBlackMarket,PieceHiddenCourt};
        // (Patch 711: every other pocket is offered to its ward's landmarks first.)
        bool chosen=(n&1)==0 && landmark(q);
        if(!chosen && n%3!=2) chosen=wonder(q);
        if(!chosen && q.r<7) { if(wonder(q)) chosen=true; else { mark(cu0-q.r-1,cv0-q.r-1,cu0+q.r+1,cv0+q.r+1); transform(); continue; } }
        for(int k=0;k<8 && !chosen;++k) {
            const int kind=rare[(k+int(p.key%8u))%8];
            bool used=false;
            for(const auto &o:out.pieces) used=used || o.kind==kind;
            if(used || (kind==PieceFoundersHall && tier<4)) continue;
            const int need=kind==PieceArena || kind==PieceFoundersHall?12:kind==PieceHiddenCourt || kind==PieceBlackMarket?7:9;
            if(q.r<need || (h>>(k+3))%3u==0) continue;
            q.kind=kind;chosen=true;
        }
        if(!chosen) chosen=landmark(q);
        if(chosen) {}
        else if(temples<templeCap && q.r>=9 && (h%3u==0 || n>=4)) {q.kind=PieceMootHall;++temples;}
        else if(district==Market || h%4u==1) q.kind=PieceMarket;
        else q.kind=h%3u==2?PieceGarden:PiecePlaza;
        out.pieces.push_back(q);
        mark(cu0-q.r-4,cv0-q.r-4,cu0+q.r+4,cv0+q.r+4);
        transform();
    }
    // Patch 711: the landmarks a wide capital never goes without take a plain square where no pocket was
    // theirs: in their own ward if one is large enough, else the largest anywhere.
    if(wide) for(int k=0;k<7;++k) {
        if(granted[k]) continue;
        Piece *pick=nullptr;
        for(int pass=0;pass<2 && !pick;++pass) for(auto &q:out.pieces) {
            if(q.kind!=PiecePlaza && q.kind!=PieceGarden && q.kind!=PieceMarket) continue;
            if(q.r<wishes[k].need-2 || (pass==0 && wardAt(p,net,q.u,q.v)!=wishes[k].ward)) continue;
            if(!pick || q.r>pick->r) pick=&q;
        }
        if(pick) { pick->kind=PieceLandmark;pick->work=wishes[k].mark;granted[k]=true; }
    }
    // Patch 731: and a lesser wonder no pocket was offered takes the plain square nearest its size.
    if(wide) for(int k=grandworks::StreetWorks;k<grandworks::Count;++k) {
        if(raised[k]) continue;
        Piece *pick=nullptr;
        for(auto &q:out.pieces) {
            if(q.kind!=PiecePlaza && q.kind!=PieceGarden && q.kind!=PieceMarket) continue;
            if(q.r<grandworks::need(k)) continue;
            if(!pick || q.r<pick->r) pick=&q;
        }
        if(!pick) continue;
        pick->kind=PieceWonder;pick->work=k;pick->r=grandworks::need(k)-1;raised[k]=true;
    }
    // Docks along the canal, where free bank meets the water.
    int docks=0;
    for(int u=-p.extent+30;u<=p.extent-30 && docks<(wide?12:tier==4?4:2);u+=wide?110:34) {
        for(int dir:{-1,1}) {
            int v=dir<0?p.extent-20:-p.extent+20;
            int last=v;bool seen=false;
            for(int k=0;k<2*p.extent-40;k+=2,v+=dir*2) {
                if(canalBand(p,u,v,0)){seen=true;break;}
                last=v;
            }
            if(townriver::flows(p)) {
                // Patch 707: a jetty on a grand capital's river starts three blocks up its own bank.
                const townriver::Section s=townriver::section(p,u);
                last=int(std::lround(s.centre))-dir*(int(std::lround(s.core))+townriver::Bank+3);
                // The whole water side is a civic lot, so `free` never holds here: ask for what it stands for.
                if(magnitude(u)<=40 || grandPrecinctAt(p,u,last,8)>=0 || net.nearest(u,last)<=8.f) continue;
                Piece q;q.kind=PieceDock;q.u=u;q.v=last;q.r=4;q.dirU=0;q.dirV=dir;
                out.pieces.push_back(q);mark(u-6,last-6,u+6,last+6);++docks;
                break;
            }
            if(!seen || !free(u,last) || !free(u+3,last) || !free(u-3,last)) continue;
            Piece q;q.kind=PieceDock;q.u=u;q.v=last;q.r=4;q.dirU=0;q.dirV=dir;
            out.pieces.push_back(q);mark(u-6,last-6,u+6,last+6);++docks;
            break;
        }
    }
    // The alley index for streetAt.
    out.gridLo=-R;out.gridCells=(2*R)/16+1;
    out.grid.assign(size_t(out.gridCells)*size_t(out.gridCells),{});
    for(size_t i=0;i<out.alleys.size();++i) {
        const auto &a=out.alleys[i];
        const int u0=int((std::min)(a.u0,a.u1))-a.half-2,u1=int((std::max)(a.u0,a.u1))+a.half+2;
        const int v0=int((std::min)(a.v0,a.v1))-a.half-2,v1=int((std::max)(a.v0,a.v1))+a.half+2;
        for(int cu=(std::max)(0,(u0-out.gridLo)/16);cu<=(std::min)(out.gridCells-1,(u1-out.gridLo)/16);++cu)
            for(int cv=(std::max)(0,(v0-out.gridLo)/16);cv<=(std::min)(out.gridCells-1,(v1-out.gridLo)/16);++cv)
                out.grid[size_t(cu)*size_t(out.gridCells)+size_t(cv)].push_back(int(i));
    }
}

// Pack and room: small places leave wide gardens between houses and set them well back;
// cities and seats close up their frontages.
inline Lots buildLots(const TownPlan &p,const Net &net) {
    Lots out;
    const int tier=tierIndex(p);
    const int gapLow[]={8,3,2,1,1}, gapSpan[]={15,10,8,6,5};
    const int backLow[]={3,2,2,1,1}, backSpan[]={5,5,4,4,3};
    const unsigned skipOdds[]={4,8,14,16,18};
    // 2.2.8 (the player: houses spawning on the walls and breaking them): every house and its eaves stay
    // seven blocks inside the town's outline, clear of the wall band (+-2) and its towers.
    const auto &edge=outline(p);
    // 2.2.9: no house, eaves or clearance over river or brook water or its banks (Links::water).
    const auto known=links(p);
    auto blockedAt=[&](int u,int v) {
        if(net.nearest(u,v)<=.5f || civicLot(p,u,v,1)) return true;
        if(known->wet(u,v)) return true;
        if(oldWallGap(p,net,u,v)<5.f) return true;                         // patch 709: nor across the old city's wall
        if(std::hypot(float(u),float(v))-edge.radiusAt(float(u),float(v))>-7.f) return true;
        return magnitude(v)>p.extent-12 || magnitude(u)>perimeter(p,v)-12;
    };
    // Patch 769: a column's answer is kept (neighbouring plots and a plot's steps back ask the same columns
    // again); 0 not yet asked, 1 open, 2 blocked.
    const int memoR=p.extent+48,memoN=2*memoR+1;
    std::vector<unsigned char> memo(size_t(memoN)*size_t(memoN),0);
    auto blocked=[&](int u,int v) {
        if(u<-memoR || v<-memoR || u>memoR || v>memoR) return blockedAt(u,v);
        unsigned char &m=memo[size_t(u+memoR)*size_t(memoN)+size_t(v+memoR)];
        if(!m) m=blockedAt(u,v)?2:1;
        return m==2;
    };
    // Patch 769: whether any column of [u0,u1]x[v0,v1] is on a carriageway (net.nearest<=.5), as a walk of every
    // column asked it; a grid cell whose streets all pass well clear of the box is not walked column by column
    // (its columns could only answer no). A grand capital's layout spent most of its time in that walk.
    auto roadIn=[&](int u0,int v0,int u1,int v1) {
        if(net.cells<=0) return false;
        const int C=Net::Cell,top=net.lo+net.cells*C-1;
        const int a0=(std::max)(u0,net.lo),b0=(std::max)(v0,net.lo),a1=(std::min)(u1,top),b1=(std::min)(v1,top);
        if(a0>a1 || b0>b1) return false;
        for(int cu=(a0-net.lo)/C;cu<=(a1-net.lo)/C;++cu)
            for(int cv=(b0-net.lo)/C;cv<=(b1-net.lo)/C;++cv) {
                const auto &list=net.grid[size_t(cu)*size_t(net.cells)+size_t(cv)];
                if(list.empty()) continue;
                const int su0=(std::max)(a0,net.lo+cu*C),su1=(std::min)(a1,net.lo+cu*C+C-1);
                const int sv0=(std::max)(b0,net.lo+cv*C),sv1=(std::min)(b1,net.lo+cv*C+C-1);
                // A column's nearest is the least of its cell's segments, so it is <=.5 exactly when one segment's
                // own distance (worked as Net::nearest works it) is; each segment is tried only on the columns
                // its band could reach.
                for(int packed:list) {
                    const Pt &a=net.ways[size_t(packed>>16)].pts[size_t(packed&0xffff)];
                    const Pt &b=net.ways[size_t(packed>>16)].pts[size_t(packed&0xffff)+1];
                    const int reach=(std::max)(a.half,b.half)+3;
                    const int lu=(std::max)(su0,(std::min)(a.u,b.u)-reach),hu=(std::min)(su1,(std::max)(a.u,b.u)+reach);
                    const int lv=(std::max)(sv0,(std::min)(a.v,b.v)-reach),hv=(std::min)(sv1,(std::max)(a.v,b.v)+reach);
                    if(lu>hu || lv>hv) continue;
                    const float du=float(b.u-a.u),dv=float(b.v-a.v),len=du*du+dv*dv;
                    for(int u=lu;u<=hu;++u) for(int v=lv;v<=hv;++v) {
                        float t=len>0.f?((u-a.u)*du+(v-a.v)*dv)/len:0.f;
                        t=t<0.f?0.f:t>1.f?1.f:t;
                        const float eu=float(u)-(a.u+t*du),ev=float(v)-(a.v+t*dv);
                        const float d=std::sqrt(eu*eu+ev*ev)-(float(a.half)+t*float(b.half-a.half));
                        if(d<=.5f) return true;
                    }
                }
            }
        return false;
    };
    LotIndex laid;
    laid.start(p.extent+40);
    auto overlaps=[&](int u0,int v0,int u1,int v1) {
        return laid.any(u0,v0,u1,v1,[&](int i) {
            const auto &l=out.lots[size_t(i)];
            return u0<=l.hi[0]+2 && u1>=l.lo[0]-2 && v0<=l.hi[1]+2 && v1>=l.lo[1]-2; });
    };
    for(size_t wi=0;wi<net.ways.size();++wi) {
        const auto &way=net.ways[wi];
        const auto &pts=way.pts;
        if(pts.size()<2) continue;
        std::vector<double> run(pts.size(),0.);
        for(size_t i=1;i<pts.size();++i) run[i]=run[i-1]+std::hypot(double(pts[i].u-pts[i-1].u),double(pts[i].v-pts[i-1].v));
        const double length=run.back();
        auto sample=[&](double s,double &u,double &v,double &tu,double &tv,int &half,int &nearest) {
            size_t i=1;
            while(i+1<pts.size() && run[i]<s) ++i;
            const auto &a=pts[i-1],&b=pts[i];
            const double span=run[i]-run[i-1],t=span>0?std::clamp((s-run[i-1])/span,0.,1.):0.;
            u=a.u+(b.u-a.u)*t;v=a.v+(b.v-a.v)*t;
            tu=span>0?(b.u-a.u)/span:1;tv=span>0?(b.v-a.v)/span:0;
            half=t<.5?a.half:b.half;nearest=int(t<.5?i-1:i);
        };
        for(int side:{-1,1}) {
            int counter=0;
            double s=way.kind?double(pts[0].half+4):0.;
            while(s<length-4) {
                const unsigned seed=mix(p.key,int(wi)*4099+(side>0),counter++);
                int hw=6+int((seed>>4)%3), hd=5+int((seed>>7)%3);
                if(tier==0){hw=5+int((seed>>4)%2);hd=4+int((seed>>7)%2);}
                if(tier==4 && hw<7) ++hw;
                const int gap=gapLow[tier]+int((seed>>23)%unsigned(gapSpan[tier]));
                if((seed>>27)%skipOdds[tier]==0 && counter>1) { s+=2*hw+2+gap; continue; } // an empty plot
                double u,v,tu,tv;int half,closePt;
                sample(s+hw+1,u,v,tu,tv,half,closePt);
                const double nu=-tv*side,nv=tu*side;
                const bool across=std::fabs(nu)>std::fabs(nv);
                const int dirU=across?(nu>0?-1:1):0, dirV=across?0:(nv>0?-1:1);
                bool placed=false;
                for(int push=0;push<4 && !placed;++push) {
                    const int back=backLow[tier]+int((seed>>13)%unsigned(backSpan[tier]))+push*2;
                    const double reach=half+back+hd+1;
                    const int cu=int(std::lround(u+nu*reach)),cv=int(std::lround(v+nv*reach));
                    Lot lot;
                    lot.house={WardBuilding::Cottage,cu,cv,hw,hd,6+int((seed>>15)%3),across?dirU:dirV};
                    lot.house.across=across;
                    if((seed>>10)%7==0) lot.house.kind=WardBuilding::Bakery;
                    else if((seed>>12)%9==0) lot.house.kind=WardBuilding::Stable;
                    const int eu=across?hd+1:hw+1, ev=across?hw+1:hd+1;
                    lot.lo[0]=cu-eu;lot.hi[0]=cu+eu;lot.lo[1]=cv-ev;lot.hi[1]=cv+ev;
                    bool clear=!overlaps(lot.lo[0],lot.lo[1],lot.hi[0],lot.hi[1]);
                    for(int a=lot.lo[0]-1;clear && a<=lot.hi[0]+1;a+=2)
                        for(int b=lot.lo[1]-1;clear && b<=lot.hi[1]+1;b+=2) clear=!blocked(a,b);
                    for(int b=lot.lo[1]-1;clear && b<=lot.hi[1]+1;b+=2) clear=!blocked(lot.hi[0]+1,b);
                    for(int a=lot.lo[0]-1;clear && a<=lot.hi[0]+1;a+=2) clear=!blocked(a,lot.hi[1]+1);
                    if(!clear) {
                        // A house that reaches into the street steps back; one in a civic lot or
                        // another garden gives up the plot.
                        const bool road=roadIn(lot.lo[0]-1,lot.lo[1]-1,lot.hi[0]+1,lot.hi[1]+1);
                        if(!road) break;
                        continue;
                    }
                    // A straight door path toward the street, at most a dozen columns.
                    const WardPoint step=houseSpot(lot.house,{cu,cv+lot.house.front*(hd+2)});
                    int k=0;
                    for(;k<=12;++k) {
                        const int a=step.u+dirU*k,b=step.v+dirV*k;
                        if(net.nearest(a,b)<=0.f) break;
                        bool other=civicLot(p,a,b,0);
                        other=other || laid.any(a,b,a,b,[&](int i) {
                            const auto &l=out.lots[size_t(i)];
                            return a>=l.lo[0] && a<=l.hi[0] && b>=l.lo[1] && b<=l.hi[1]; });
                        if(other) {k=99;break;}
                    }
                    if(k>12) break;
                    lot.seed=seed;lot.way=int(wi);lot.at=closePt;lot.path=k;
                    lot.dirU=dirU;lot.dirV=dirV;lot.door=step;
                    lot.street={step.u+dirU*k,step.v+dirV*k};
                    lot.index=int(out.lots.size());
                    // 2.2.16 (the player: "All houses still feel super small and cramped"): the house
                    // grows by a column on every side within its planned lot, once the plan
                    // (place, lo/hi, door step, path, street, the next lot's room) is settled, so
                    // the town's layout keeps its order. Its front wall now stands where its eaves
                    // were and its eaves over the door step (lot.door); two neighbours keep at
                    // least one open column between their eaves.
                    ++lot.house.halfU;++lot.house.halfV;
                    out.lots.push_back(lot);
                    laid.add(lot,lot.index);
                    placed=true;
                }
                s+=placed?2*hw+2+gap:3;
            }
        }
    }
    fillAlleys(p,net,out); // 2.2.17: grand cities only; appended after every street lot
    return out;
}
// 2.2.17: an alley column of a grand city (streetAt paves it as a street). Declared in
// OrganicStreets.inl; WollayWard.cpp defines alleyAt with this.
inline bool alleyNear(const TownPlan &p,int u,int v) {
    if(!grandCity(p)) return false;
    thread_local int depth=0;
    if(depth) return false;          // never while the lots themselves are being laid out
    ++depth;
    const auto &L=lots(p);
    --depth;
    return alleyIndexAt(L,u,v)>=0;
}

// Like the network, lots laid out before the town's links were resolved are laid out again
// once they are.
inline const Lots &lots(const TownPlan &p) {
    thread_local TownId lastId{0,0,0,-1,0};
    thread_local std::shared_ptr<const Lots> last;
    const auto id=townId(p);
    if(last && id==lastId && last->known) return *last;
    static TownCache<Lots> cache;
    std::shared_ptr<const Lots> found;
    {
        std::lock_guard<std::mutex> hold(cache.lock);
        auto it=cache.entries.find(id);
        if(it!=cache.entries.end()) found=it->second;
    }
    if(!found || (!found->known && net(p).known)) {
        const auto &n=net(p);
        auto made=std::make_shared<Lots>(buildLots(p,n));
        made->known=n.known;
        std::shared_ptr<const Lots> built=made;
        std::lock_guard<std::mutex> hold(cache.lock);
        if(cache.entries.size()>256) cache.entries.clear();
        auto &slot=cache.entries[id];
        if(!slot || (!slot->known && built->known)) slot=built;
        found=slot;
    }
    handOver(last,found);lastId=id;
    return *last;
}
// Districts (revision 7). Each inner street out of the square carries one quarter of the town,
// and the main streets that leave it for their gates and the lanes off them inherit it: the
// west street past the guild hall is the adventurers' quarter (guild, street inn, apothecary,
// identifier), the east street beside the forge the crafting quarter (smiths, tailor, timber
// yard), one of the north/south streets the market street (grocer, farm stall, herbalist) and
// the other the residential street. Lanes that start far out are residential; in hamlets
// and villages the outer lots are farmland. A hamlet has only homes and farmland, a village
// adds its market and (with a timber yard) a crafting street. Pure function of the plan.
inline int armDistrict(const TownPlan &p,int side) {
    const int tier=tierIndex(p);
    if(tier==0) return Residential;
    const int market=(p.key>>21)&1u ? 2 : 3;
    if(side==0) return tier>=2 ? Adventurers : Residential;
    if(side==1) return Crafting;
    return side==market ? Market : Residential;
}
inline int wayDistrict(const TownPlan &p,const Net &n,int way) {
    int w=way,guard=0;
    while(w>=0 && n.ways[size_t(w)].kind!=0 && guard++<16) {
        const auto &first=n.ways[size_t(w)].pts.front();
        // A lane leaving its parent far from the square keeps to homes.
        if((std::max)(magnitude(first.u),magnitude(first.v))>p.extent*3/5) return Residential;
        w=n.ways[size_t(w)].parent;
    }
    return w>=0 ? armDistrict(p,n.ways[size_t(w)].side) : Residential;
}
inline int lotDistrict(const TownPlan &p,const Lot &lot) {
    const int reach=(std::max)(magnitude(lot.house.u),magnitude(lot.house.v));
    if(tierIndex(p)<=1 && reach>p.extent*3/5) return Farmland;
    return wayDistrict(p,net(p),lot.way);
}
// The quarter a counter belongs in.
inline int shopDistrict(int shop) {
    switch(shop) {
    case 9: case 10: case 11: case 12: return Crafting;     // weaponsmith, armourer, tailor, materials
    case 8: case 13: case 14: case 15: return Adventurers;  // apothecary, jeweller, street inn, identifier (2.2.17)
    default: return Market;                                 // farm stall, grocer, herbalist
    }
}
inline const Lot *lotAt(const TownPlan &p,int u,int v) {
    for(const auto &l:lots(p).lots) if(l.house.u==u && l.house.v==v) return &l;
    return nullptr;
}
// The plan path from a lot's street column back along its street (and the streets it leaves)
// to the square's apron, ending at the ward lane mouth (0,28). Points are at most 8 apart.
inline std::vector<WardPoint> routeToSquare(const TownPlan &p,const Lot &lot) {
    std::vector<WardPoint> route;
    const auto &n=net(p);
    auto add=[&](WardPoint q) {
        if(!route.empty()) {
            const WardPoint a=route.back();
            const int steps=(std::max)(magnitude(q.u-a.u),magnitude(q.v-a.v))/8;
            for(int i=1;i<=steps;++i) route.push_back({a.u+(q.u-a.u)*i/(steps+1),a.v+(q.v-a.v)*i/(steps+1)});
        }
        if(route.empty() || route.back().u!=q.u || route.back().v!=q.v) route.push_back(q);
    };
    add(lot.street);
    int way=lot.way,at=lot.at;
    for(int guard=0;guard<16 && way>=0;++guard) {
        const auto &w=n.ways[size_t(way)];
        for(int i=at;i>=0;--i) add({w.pts[size_t(i)].u,w.pts[size_t(i)].v});
        if(w.kind==0) {
            // The arm's inner end; walk round the tower on the square's open aprons.
            switch(w.side) {
            case 0: add({-16,0});add({-16,16});add({0,16});break;
            case 1: add({16,0});add({16,16});add({0,16});break;
            case 2: add({0,-16});add({-16,-16});add({-16,16});add({0,16});break;
            default: add({0,16});break;
            }
            add({0,28});
            break;
        }
        at=w.joint;way=w.parent;
    }
    return route;
}
}
