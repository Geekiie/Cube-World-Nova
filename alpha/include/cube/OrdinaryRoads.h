#pragma once
#include "cube/WollayLandGeneration.h"
#include "cube/TownApproach.h"
#include "cube/CountryCircuits.h"
#include "cube/WollayCrown.h"
#include "cube/SettlementTier.h"
#include "cube/RoadSurface.h"
#include "cube/BridgeDeck.h"
#include "cube/SeaCountry.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <mutex>
#include <queue>
#include <tuple>
#include <vector>

namespace cube::roads {
// w: the travelled half-width at this point (0 uses the route's width).
// span: the segment from this point to the next is a bridge (1 timber trestle, 2 stone arches).
struct Point { double x=0,y=0,z=0,w=0; unsigned char span=0; };
// Engineered: revision 7 least-cost routes over the terrain, with bridges (RoadEngineer.inl).
enum Survey { Straight=0, Contour=1, Engineered=2 };
struct Town { wollay::TownPlan plan; int grade,rx,ry,nameSeed=0; };
struct Route { Town a,b; double width; std::vector<Point> points; };
inline int radius(int d) { return std::abs(d); }
inline Point end(const Town &a,const Town &b,int apron) {
    if(wollay::organic::active(a.plan)) {
        // Revision 7: the road leaves by the gate that faces it (organic::planGates), which
        // stands on the town's outline where the road's first leg points, not on a plan axis.
        const auto &n=wollay::organic::net(a.plan);
        const int g=wollay::organic::gateToward(a.plan,b.plan.cx,b.plan.cy);
        if(g>=0) {
            const auto &gate=n.gates[size_t(g)];
            const auto q=wollay::organic::gateFrame(a.plan,gate,apron,0);
            const auto foot=wollay::organic::gateFrame(a.plan,gate,0,0);
            return {double(a.plan.cx+(a.plan.turn?q.v:q.u)),double(a.plan.cy+(a.plan.turn?q.u:q.v)),
                    double(a.grade+wollay::terraceAt(a.plan,foot.u,foot.v))};
        }
    }
    const int dx=b.plan.cx-a.plan.cx,dy=b.plan.cy-a.plan.cy;
    int sx=0,sy=0;
    if(radius(dx)>radius(dy) || (radius(dx)==radius(dy) && a.rx%2)) sx=dx>0?1:-1;
    else sy=dy>0?1:-1;
    const int v=a.plan.turn?sx:sy, u=a.plan.turn?sy:sx;
    const int extent=a.plan.extent;
    return {double(a.plan.cx+sx*(extent+apron)),double(a.plan.cy+sy*(extent+apron)),
            double(a.grade+wollay::terraceAt(a.plan,u*extent,v*extent))};
}
inline double length(const Point &a,const Point &b) { return std::hypot(b.x-a.x,b.y-a.y); }
template<class Record> std::vector<Town> towns(int x,int y,Record record,int reach=4) {
    std::vector<Town> result;
    for(int i=x-reach;i<=x+reach;++i) for(int j=y-reach;j<=y+reach;++j) {
        auto *r=record(i,j);
        if(!r || r->kind!=Region::Record::SceneryCity) continue;
        auto plan=wollay::townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius);
        if(!plan.compact) continue;
        result.push_back({plan,wollay::townPublicFloor(plan,int(r->height)),i,j,r->seed});
    }
    return result;
}
inline bool direct(const Town &a,const Town &b,const std::vector<Town> &towns) {
    const int dx=a.rx-b.rx,dy=a.ry-b.ry;
    if(dx*dx+dy*dy>5) return false;
    // Join neighboring town sites when the circle with the two sites as its
    // diameter contains no other town. A third town becomes a stop on the road.
    for(const auto &c:towns) {
        if((c.rx==a.rx && c.ry==a.ry) || (c.rx==b.rx && c.ry==b.ry)) continue;
        const double ax=c.plan.cx-a.plan.cx,ay=c.plan.cy-a.plan.cy;
        if(ax*(c.plan.cx-b.plan.cx)+ay*(c.plan.cy-b.plan.cy)<=0) return false;
    }
    // 2.2.12: towns across open sea have no road between them (SeaCountry.h; revision 7 only).
    return !sea::crossesSea(a.plan.cx,a.plan.cy,b.plan.cx,b.plan.cy);
}
// Remove the longest side of a skinny triangle only if the two shorter
// roads really exist. Strictly decreasing lengths preserve connectivity even
// when another triangle simplifies one of those links. Gates, traffic and
// paving all use this same decision.
inline bool linked(const Town &a,const Town &b,const std::vector<Town> &towns) {
    if(!direct(a,b,towns))return false;
    const auto distance=[](const Town &u,const Town &v){
        return std::hypot(double(u.plan.cx-v.plan.cx),double(u.plan.cy-v.plan.cy));
    };
    const double span=distance(a,b);
    for(const auto &via:towns) {
        const double left=distance(a,via),right=distance(via,b);
        if(left==0 || right==0 || (std::max)(left,right)>=span || left+right>span*1.56)continue;
        if(direct(a,via,towns) && direct(via,b,towns))return false;
    }
    return true;
}
template<class Record,class Height> Route survey(int seed,const Town &a,const Town &b,Record record,Height height) {
    const Point p=end(a,b,24),q=end(b,a,24);
    const double len=length(p,q),nx=-(q.y-p.y)/len,ny=(q.x-p.x)/len;
    const unsigned salt=wollay::landHash(seed^a.plan.key,b.plan.cx,b.plan.cy);
    const double bend=int(salt%269)-134,meander=int((salt>>12)%113)-56;
    Route r{a,b,a.plan.size==wollay::Village && b.plan.size==wollay::Village?3.2:4.2,{}};
    int count=(std::max)(8,int(std::ceil(len/40.)));
    const Point left=end(a,b,166),right=end(b,a,166);
    for(int i=0;i<=count;++i) {
        const double t=double(i)/count,s=1-t;
        double k=std::sin(t*3.14159265);k*=k;
        double wav=k*(bend+meander*std::sin(t*9.42477796));
        // A cubic joins each gate along its avenue before curving inland.
        const double u=3*s*s*t,v=3*s*t*t;
        Point node{p.x*s*s*s+left.x*u+right.x*v+q.x*t*t*t+nx*wav,
                   p.y*s*s*s+left.y*u+right.y*v+q.y*t*t*t+ny*wav,0};
        if(i && i<count) {
            auto *site=record(int(node.x)/2048,int(node.y)/2048);
            if(site && (site->kind==Region::Record::SceneryCastle || site->kind==Region::Record::SceneryRuins ||
                        site->kind==Region::Record::SceneryPortal)) {
                const double sx=int(site->center[0]),sy=int(site->center[1]),safe=double(site->radius)+42;
                const double along=(node.x-sx)*(-ny)+(node.y-sy)*nx;
                if(std::abs(along)<safe) {
                    double side=(node.x-sx)*nx+(node.y-sy)*ny;
                    double turn=((p.x-sx)*nx+(p.y-sy)*ny)>=0?1.:-1.;
                    double clearance=std::sqrt(safe*safe-along*along);
                    if(side*turn<clearance && std::abs(side)<safe) {
                        node.x+=nx*(turn*clearance-side);node.y+=ny*(turn*clearance-side);
                    }
                }
            }
        }
        node.z=(std::max)(3.,double(height(int(node.x),int(node.y))));
        r.points.push_back(node);
    }
    r.points.front()=p;r.points.back()=q;
    for(int i=1;i<count;++i) {
        double t=double(i)/count;
        double dA=length(p,r.points[i])*.31,dB=length(q,r.points[i])*.31;
        double low=(std::max)(p.z-dA,q.z-dB),high=(std::min)(p.z+dA,q.z+dB);
        r.points[i].z=low<=high?(std::min)(high,(std::max)(low,r.points[i].z)):p.z+(q.z-p.z)*t;
    }
    for(int i=1;i<count;++i) {
        auto &prev=r.points[i-1],&n=r.points[i];double step=length(prev,n)*.31;
        n.z=std::clamp(n.z,prev.z-step,prev.z+step);
    }
    for(int i=count-1;i>0;--i) {
        auto &next=r.points[i+1],&n=r.points[i];double step=length(next,n)*.31;
        n.z=std::clamp(n.z,next.z-step,next.z+step);
    }
    r.points.insert(r.points.begin(),end(a,b,0));r.points.push_back(end(b,a,0));
    return r;
}
// bridge: the nearest stretch is a bridge span (Point::span); mile: blocks along the route
// (wrapping), so piers and rails fall at the same places in every zone.
// rank: the surface rank (RoadSurface.h) at this point of the road; half: the travelled
// half-width in eighths of a block. Both are generation-only (never saved).
// deck (2.2.9): how the nearest bridge span is built, from the civilization it serves
// (spanStyle below); spanAt/spanLength: blocks along that span from its first abutment, and
// its whole length, so piers, bents and the sag of a rope deck fall evenly between abutments.
// All generation-only (never saved). The deck styles live in BridgeDeck.h.
using bridge::Deck;using bridge::NoDeck;using bridge::RopeDeck;using bridge::TrestleDeck;using bridge::ArchDeck;
struct Cell { float distance=100.f; short grade=0; unsigned char verge=0,trail=0,bridge=0; unsigned short mile=0;
              unsigned char rank=0,half=0,deck=NoDeck,sag=0; unsigned short spanAt=0,spanLength=0; };
// The surface rank a town's road keeps out from its gate: a city's cobbles reach about
// 240 blocks, a town's 140, a village's gravel 60; each step down takes another 90 blocks.
// Between two towns or larger the road never falls below gravel; between hamlets it is dirt.
inline int townRank(const wollay::TownPlan &p) {
    if(!wollay::settlement::tiered(p)) return 1;
    switch(wollay::settlement::tierOf(p)) {
    case wollay::settlement::HamletTier: return 0;
    case wollay::settlement::VillageTier: return 1;
    case wollay::settlement::TownTier: return 2;
    default: return 3;
    }
}
inline int surfaceRank(int endRank,double fromGate) {
    static const double reach[4]={0,60,140,240};
    const double beyond=fromGate-reach[std::clamp(endRank,0,3)];
    return beyond<=0?endRank:endRank-1-int(beyond/90.);
}
// 2.2.9 (the player: "Make sure bridges near villages fit the level of that village"): a bridge is
// built by the people whose road it carries. Its tier is the road's own surface rank at
// either abutment (cobbles near a city, dirt between hamlets), and never more than one step
// below the nearer town it serves. Hamlets and villages hang a rope bridge; a market town
// raises a timber trestle with railings; a city or seat builds stone arches. (The Crown's
// own decks are built by WollayCrown and keep their royal stone.)
using bridge::spanStyle;
// Each bridge span of a route (a run of points whose segments carry Point::span): where it starts
// and ends along the road, how it is built and how far a rope deck may hang, found once for the
// whole route; indexed by the segment (point i to i+1), NoDeck off the spans. first/last are the
// run's abutment points. 2.2.17b: the survey's kind (BridgeDeck.h SpanKind) sends a chasm or a big
// crossing to a rope bridge (spanStyle).
struct SpanRun { double from=0,to=0; Deck deck=NoDeck; int sag=0; size_t first=0,last=0; };
inline std::vector<SpanRun> spanRuns(const Route &r) {
    double total=0;
    for(size_t i=1;i<r.points.size();++i) total+=std::hypot(r.points[i].x-r.points[i-1].x,r.points[i].y-r.points[i-1].y);
    const int ra=townRank(r.a.plan),rb=townRank(r.b.plan);
    const int floorRank=(std::min)(ra,rb)>=2?1:0;
    auto rankAt=[&](double along){ return (std::max)({floorRank,surfaceRank(ra,along),surfaceRank(rb,total-along)}); };
    std::vector<SpanRun> spans(r.points.size());
    std::vector<double> arc(r.points.size(),0.);
    for(size_t i=1;i<r.points.size();++i) arc[i]=arc[i-1]+std::hypot(r.points[i].x-r.points[i-1].x,r.points[i].y-r.points[i-1].y);
    for(size_t k=0;k+1<r.points.size();) {
        if(!r.points[k].span){++k;continue;}
        size_t e=k;
        while(e+1<r.points.size() && r.points[e].span) ++e;
        const double from=arc[k],to=arc[e],middle=(from+to)*.5;
        const int nearer=middle<=total-middle?ra:rb;
        const int tier=std::clamp((std::max)({rankAt(from),rankAt(to),nearer-1}),0,3);
        int sag=bridge::MaxSag,kind=bridge::ShortSpan;
        for(size_t m=k;m<e;++m) {
            sag=(std::min)(sag,bridge::sagOf(r.points[m].span));
            kind=(std::max)(kind,bridge::kindOf(r.points[m].span));
        }
        for(size_t m=k;m<e;++m) spans[m]={from,to,spanStyle(tier,kind),sag,k,e};
        k=e;
    }
    return spans;
}
// 2.2.17b: the rope spans of a route whose box meets the zone at (x0, y0), for the client's sway
// (Zone::m_ropeSpans, RopeSway.inl): both abutments on the walked centre line, the sag the deck
// actually hangs (BridgeDeck.h deckHeight before its clearance clamp) and the half-width.
inline void ropeSpans(const Route &r,int x0,int y0,std::vector<bridge::RopeSpan> &out) {
    const auto spans=spanRuns(r);
    for(size_t i=0;i+1<r.points.size();++i) {
        const SpanRun &s=spans[i];
        if(s.deck!=RopeDeck || s.first!=i) continue;
        const Point &a=r.points[s.first],&b=r.points[s.last];
        const double half=(std::max)(a.w>0?a.w:r.width,b.w>0?b.w:r.width)+2.;
        if((std::max)(a.x,b.x)+half<x0 || (std::min)(a.x,b.x)-half>x0+255 ||
           (std::max)(a.y,b.y)+half<y0 || (std::min)(a.y,b.y)-half>y0+255) continue;
        const int length=(std::max)(1,int(std::lround(s.to-s.from)));
        bridge::RopeSpan rope;
        rope.ax=a.x;rope.ay=a.y;rope.az=double(std::lround(a.z));
        rope.bx=b.x;rope.by=b.y;rope.bz=double(std::lround(b.z));
        rope.sag=double((std::min)(bridge::ropeDip(length),(std::max)(0,s.sag)));
        rope.half=(std::max)(a.w>0?a.w:r.width,r.width);
        out.push_back(rope);
    }
}
inline void lay(const Route &r,int x0,int y0,std::vector<Cell> &map,int reach=10) {
    double run=0;
    const std::vector<SpanRun> spans=spanRuns(r);
    const int ra=townRank(r.a.plan),rb=townRank(r.b.plan);
    const int floorRank=(std::min)(ra,rb)>=2?1:0;
    double total=0;
    for(size_t i=1;i<r.points.size();++i) total+=std::hypot(r.points[i].x-r.points[i-1].x,r.points[i].y-r.points[i-1].y);
    auto rankAt=[&](double along){ return (std::max)({floorRank,surfaceRank(ra,along),surfaceRank(rb,total-along)}); };
    for(size_t i=1;i<r.points.size();++i) {
        const auto a=r.points[i-1],b=r.points[i];
        const double dx=b.x-a.x,dy=b.y-a.y,len=dx*dx+dy*dy;
        const double start=run;run+=std::sqrt(len);
        if(len<.01) continue;
        const SpanRun &deck=spans[i-1];
        const double wa=a.w>0?a.w:r.width,wb=b.w>0?b.w:r.width;
        const double range=(std::max)(wa,wb)+reach;
        const int left=(std::max)(x0,int(std::floor((std::min)(a.x,b.x)-range)));
        const int right=(std::min)(x0+255,int(std::ceil((std::max)(a.x,b.x)+range)));
        const int bottom=(std::max)(y0,int(std::floor((std::min)(a.y,b.y)-range)));
        const int top=(std::min)(y0+255,int(std::ceil((std::max)(a.y,b.y)+range)));
        if(right<left || top<bottom) continue;
        if(map.empty()) map.resize(256*256);
        for(int y=bottom;y<=top;++y) for(int x=left;x<=right;++x) {
            const double t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/len,0.,1.);
            const double width=wa+t*(wb-wa);
            const float dist=float(std::hypot(x-a.x-t*dx,y-a.y-t*dy)-width);
            auto &cell=map[x-x0+(y-y0)*256];
            if(dist>reach) continue;
            const double along=start+t*std::sqrt(len);
            // Patch 728: two roads on one line (shareWays below) keep the better road's surface: a column on
            // the better road's own way is the better road's, whichever middle is nearer.
            const int rank=rankAt(along);
            const bool better=rank>int(cell.rank),worse=rank<int(cell.rank);
            if(better?(dist>=cell.distance && dist>0.f):worse?(dist>=cell.distance || cell.distance<=0.f):dist>=cell.distance) continue;
            cell.distance=dist;cell.grade=short(std::lround(a.z+t*(b.z-a.z)));cell.verge=1;
            cell.trail=width<2.7?1:0;
            cell.bridge=a.span;
            cell.mile=static_cast<unsigned short>(static_cast<long long>(std::floor(along))&0xffff);
            cell.rank=static_cast<unsigned char>(rankAt(along));
            cell.half=static_cast<unsigned char>(std::clamp(int(std::lround(width*8.)),1,255));
            cell.deck=a.span?deck.deck:NoDeck;
            cell.sag=static_cast<unsigned char>(a.span?deck.sag:0);
            cell.spanAt=static_cast<unsigned short>(a.span?std::clamp(int(std::lround(along-deck.from)),0,65535):0);
            cell.spanLength=static_cast<unsigned short>(a.span?std::clamp(int(std::lround(deck.to-deck.from)),1,65535):0);
        }
    }
}
inline float ease(double t) { t=std::clamp(t,0.,1.); return float(t*t*(3-2*t)); }
// Relief worlds: the same gate-to-gate curve, but each node may step up to 60
// blocks aside to keep near the grade it needs, so the road bends round a hill
// or follows a valley instead of trenching through it. The grade is the mean of
// the ground across the road, rises at most 1:4 and is smoothed, and the way
// narrows on side slopes; between two villages the middle thins to a footpath.
template<class Record,class Height> Route contour(int seed,const Town &a,const Town &b,Record record,Height height) {
    const Point p=end(a,b,24),q=end(b,a,24);
    const double len=length(p,q),nx=-(q.y-p.y)/len,ny=(q.x-p.x)/len;
    const unsigned salt=wollay::landHash(seed^a.plan.key,b.plan.cx,b.plan.cy);
    const double bend=int(salt%269)-134,meander=int((salt>>12)%113)-56;
    const bool minor=a.plan.size==wollay::Village && b.plan.size==wollay::Village;
    Route r{a,b,minor?3.2:4.2,{}};
    const int count=(std::max)(10,int(std::ceil(len/24.)));
    const Point left=end(a,b,166),right=end(b,a,166);
    auto blocked=[&](double x,double y) {
        auto *site=record(int(x)/2048,int(y)/2048);
        if(!site || (site->kind!=Region::Record::SceneryCastle && site->kind!=Region::Record::SceneryRuins &&
                     site->kind!=Region::Record::SceneryPortal)) return false;
        const double sx=int(site->center[0]),sy=int(site->center[1]),safe=double(site->radius)+42;
        return (x-sx)*(x-sx)+(y-sy)*(y-sy)<safe*safe;
    };
    std::vector<Point> base(count+1);
    for(int i=0;i<=count;++i) {
        const double t=double(i)/count,s=1-t;
        double k=std::sin(t*3.14159265);k*=k;
        const double wav=k*(bend+meander*std::sin(t*9.42477796));
        const double u=3*s*s*t,v=3*s*t*t;
        base[i]={p.x*s*s*s+left.x*u+right.x*v+q.x*t*t*t+nx*wav,
                 p.y*s*s*s+left.y*u+right.y*v+q.y*t*t*t+ny*wav,0,0};
    }
    base.front()=p;base.back()=q;
    static constexpr int offsets[]={0,-14,14,-28,28,-44,44,-60,60};
    std::vector<double> off(count+1,0.);
    double prevZ=p.z,prevO=0;
    for(int i=1;i<count;++i) {
        const double t=double(i)/count;
        const double room=60.*std::clamp((std::min)(t,1.-t)*5.,0.,1.);
        const double ideal=prevZ+(q.z-prevZ)/double(count-i+1);
        double best=1e18,pick=0,pickZ=prevZ;
        for(int o:offsets) {
            if(std::abs(o)>room+.5) continue;
            const double x=base[i].x+nx*o,y=base[i].y+ny*o;
            const double z=height(int(x),int(y));
            double cost=std::abs(z-ideal)+.05*std::abs(o)+.04*std::abs(o-prevO);
            if(z<3) cost+=25;
            if(o && blocked(x,y)) cost+=1000;
            if(cost<best){best=cost;pick=o;pickZ=z;}
        }
        off[i]=pick;prevO=pick;prevZ=pickZ;
    }
    for(int pass=0;pass<2;++pass) {
        std::vector<double> o=off;
        for(int i=1;i<count;++i) o[i]=(off[i-1]+2*off[i]+off[i+1])*.25;
        off.swap(o);
    }
    r.points.resize(count+1);
    for(int i=0;i<=count;++i) {
        auto &n=r.points[i];
        n.x=base[i].x+nx*off[i];n.y=base[i].y+ny*off[i];
        if(i==0 || i==count){n.z=i?q.z:p.z;continue;}
        const double side=r.width+3;
        const double h0=height(int(n.x),int(n.y));
        const double h1=height(int(n.x+nx*side),int(n.y+ny*side)),h2=height(int(n.x-nx*side),int(n.y-ny*side));
        n.z=(std::max)(3.,(h0*2+h1+h2)*.25);
        const double slope=std::abs(h1-h2)/(2*side);
        double w=r.width*(1.-.4*ease((slope-.25)/.5));
        if(minor) w+=(2.2-w)*ease(((std::min)(double(i)/count,1.-double(i)/count)-.12)/.12);
        n.w=w;
    }
    {
        std::vector<double> z(count+1);
        for(int i=0;i<=count;++i) z[i]=r.points[i].z;
        for(int i=1;i<count;++i) r.points[i].z=(z[i-1]+2*z[i]+z[i+1])*.25;
    }
    constexpr double rise=.24;
    for(int i=1;i<count;++i) {
        const double t=double(i)/count;
        const double dA=length(p,r.points[i])*rise,dB=length(q,r.points[i])*rise;
        const double low=(std::max)(p.z-dA,q.z-dB),high=(std::min)(p.z+dA,q.z+dB);
        r.points[i].z=low<=high?(std::min)(high,(std::max)(low,r.points[i].z)):p.z+(q.z-p.z)*t;
    }
    for(int i=1;i<count;++i) {
        auto &prev=r.points[i-1],&n=r.points[i];const double step=length(prev,n)*rise;
        n.z=std::clamp(n.z,prev.z-step,prev.z+step);
    }
    for(int i=count-1;i>0;--i) {
        auto &next=r.points[i+1],&n=r.points[i];const double step=length(next,n)*rise;
        n.z=std::clamp(n.z,next.z-step,next.z+step);
    }
    r.points.insert(r.points.begin(),end(a,b,0));r.points.push_back(end(b,a,0));
    return r;
}
#include "cube/RoadEngineer.inl"
// Contour routes cost several hundred ground samples. Every zone near a road
// asks for the same one, so each world keeps the finished routes it surveyed.
struct RouteKey {
    std::uintptr_t owner; int seed,ax,ay,bx,by,ga,gb;
    bool operator<(const RouteKey &o) const {
        return std::tie(owner,seed,ax,ay,bx,by,ga,gb)<std::tie(o.owner,o.seed,o.ax,o.ay,o.bx,o.by,o.ga,o.gb);
    }
};
inline std::mutex &routeLock() { static std::mutex lock; return lock; }
inline std::map<RouteKey,Route> &routeBook() { static std::map<RouteKey,Route> book; return book; }
// Patch 728: the routes as surveyed, before shareWays; routeBook holds them as laid (what signs and wagons follow).
inline std::map<RouteKey,Route> &surveyBook() { static std::map<RouteKey,Route> book; return book; }
// Patch 728 (the player, 2026-12-09: "2 different kinds of roads spawned side by side and they keep intersecting
// randomly"): roads that leave a town by the same gate were surveyed one by one, so two of them heading the
// same way ran side by side a few blocks apart, crossing and recrossing, each with its own surface. Now a
// road takes the line of a bigger road from the same town wherever it runs within ShareReach of it, and
// leaves it where their ways part. Pure function of the two routes, so every zone lays the same roads.
constexpr double ShareReach=18.;
// The point of r's line nearest (x, y), away from its bridges; false when r has no such segment.
inline bool nearestOn(const Route &r,double x,double y,Point &at,double &dist) {
    dist=1e18;
    for(size_t i=1;i<r.points.size();++i) {
        const auto &a=r.points[i-1],&b=r.points[i];
        if(a.span) continue;
        const double dx=b.x-a.x,dy=b.y-a.y,len=dx*dx+dy*dy;
        const double t=len>.01?std::clamp(((x-a.x)*dx+(y-a.y)*dy)/len,0.,1.):0.;
        const double px=a.x+t*dx,py=a.y+t*dy,d=std::hypot(x-px,y-py);
        if(d<dist) {
            dist=d;at=Point{px,py,a.z+t*(b.z-a.z),0,0};
            const double wa=a.w>0?a.w:r.width,wb=b.w>0?b.w:r.width;
            at.w=wa+t*(wb-wa);
        }
    }
    return dist<1e17;
}
inline bool sameTown(const Town &a,const Town &b) { return a.plan.cx==b.plan.cx && a.plan.cy==b.plan.cy; }
// Patch 758 (the player, 2026-12-12: "there's still occasionally 2 roads connecting to villages when there should only
// be one"): two roads that leave a town by the same gate were only drawn together where they ran within
// ShareReach (18 blocks) of each other, a point at a time. Where they ran 20 to 60 blocks apart, as two roads
// bound for neighbouring towns in the same quarter do for a long way, the town had two roads side by side out of
// one gate (and two bridges over the same river). Now the smaller road takes the bigger road's own line out of
// that gate, bridges and all, for as long as it stays within TrunkReach of it, and parts from it in an easy curve
// over TrunkBlend blocks: one road out of the gate, forking where the ways really part.
constexpr double TrunkReach=104.,TrunkBlend=224.;
// The points in the other order; a span flag stays on the segment it marks (point k flags k to k+1).
inline std::vector<Point> reversed(const std::vector<Point> &p) {
    std::vector<Point> r(p.rbegin(),p.rend());
    for(size_t i=0;i<r.size();++i) r[i].span=i+1<r.size()?p[p.size()-2-i].span:0;
    return r;
}
inline std::vector<double> arcs(const std::vector<Point> &p) {
    std::vector<double> a(p.size(),0.);
    for(size_t i=1;i<p.size();++i) a[i]=a[i-1]+std::hypot(p[i].x-p[i-1].x,p[i].y-p[i-1].y);
    return a;
}
// The point of the line p (arc lengths a) nearest (x, y) at or past arc `from`: its arc, the point, its distance.
inline double nearestAlong(const std::vector<Point> &p,const std::vector<double> &a,double from,double x,double y,Point &at) {
    double best=1e18,arc=from;
    for(size_t i=1;i<p.size();++i) {
        if(a[i]<from) continue;
        const Point &u=p[i-1],&v=p[i];
        const double dx=v.x-u.x,dy=v.y-u.y,len=dx*dx+dy*dy;
        double t=len>.01?std::clamp(((x-u.x)*dx+(y-u.y)*dy)/len,0.,1.):0.;
        const double seg=a[i]-a[i-1];
        if(a[i-1]+t*seg<from && seg>.01) t=(from-a[i-1])/seg;
        const double px=u.x+t*dx,py=u.y+t*dy,d=std::hypot(x-px,y-py);
        if(d<best) {
            best=d;arc=a[i-1]+t*seg;
            at=Point{px,py,u.z+t*(v.z-u.z),(u.w>0?u.w:0)+t*((v.w>0?v.w:0)-(u.w>0?u.w:0)),u.span};
        }
    }
    return best<1e17?arc:-1.;
}
// road takes main's line out of their shared gate (front: road's first point is that gate, mainFront: main's).
inline bool trunk(Route &road,bool front,const Route &main,bool mainFront) {
    const std::vector<Point> r=front?road.points:reversed(road.points);
    const std::vector<Point> m=mainFront?main.points:reversed(main.points);
    const size_t n=r.size();
    if(n<8 || m.size()<3) return false;
    const std::vector<double> ma=arcs(m),ra=arcs(r);
    // The last point of the road still within reach of the main road, all the way from the gate (the road's
    // last few points, its far gate's stub, stay its own).
    size_t k=0;
    for(size_t i=1;i+4<n;++i) {
        Point q;
        if(nearestAlong(m,ma,0.,r[i].x,r[i].y,q)<0 || std::hypot(q.x-r[i].x,q.y-r[i].y)>TrunkReach) break;
        k=i;
    }
    if(k<2) return false;
    // Where the trunk ends on the main road: never on a bridge (past its far abutment), short of main's end.
    Point at;
    double part=nearestAlong(m,ma,0.,r[k].x,r[k].y,at);
    size_t j=size_t(std::upper_bound(ma.begin(),ma.end(),part)-ma.begin());
    if(j==0 || j>=m.size()) return false;
    if(m[j-1].span) {
        while(j<m.size() && m[j-1].span) ++j;
        part=ma[j-1];
    }
    if(j+1>=m.size()) return false;
    std::vector<Point> out;
    for(size_t i=0;i<m.size() && ma[i]<=part+1e-6;++i) out.push_back(m[i]);
    if(out.empty()) return false;
    {
        const size_t e=out.size();
        if(e<m.size() && part>ma[e-1]+.5) {
            const double t=(part-ma[e-1])/(std::max)(.01,ma[e]-ma[e-1]);
            const Point &u=m[e-1],&v=m[e];
            out.push_back(Point{u.x+t*(v.x-u.x),u.y+t*(v.y-u.y),u.z+t*(v.z-u.z),
                                u.w>0 && v.w>0?u.w+t*(v.w-u.w):u.w,0});
        }
        out.back().span=0;
    }
    // The road's own way on from there, drawn onto the main road and eased off it over TrunkBlend blocks; a
    // bridge of its own, and everything past it, is left where it is.
    bool free=false;
    for(size_t i=k+1;i<n;++i) {
        Point p=r[i];
        const double along=ra[i]-ra[k];
        if(free || i+1>=n || p.span || r[i-1].span || along>=TrunkBlend) free=true;
        else {
            Point q;
            if(nearestAlong(m,ma,part,p.x,p.y,q)>=0) {
                const double w=1.-double(ease(along/TrunkBlend));
                p.x+=(q.x-p.x)*w;p.y+=(q.y-p.y)*w;p.z+=(q.z-p.z)*w;
            }
        }
        out.push_back(p);
    }
    road.points=front?out:reversed(out);
    return true;
}
// Whether road and main leave the same town by the same gate at road's front (or back) end.
inline bool sharedGate(const Route &road,bool front,const Route &main,bool &mainFront) {
    if(road.points.size()<2 || main.points.size()<2 || sameTown(road.a,road.b) || sameTown(main.a,main.b)) return false;
    const Town &t=front?road.a:road.b;
    const Point &g=front?road.points.front():road.points.back();
    for(int k=0;k<2;++k) {
        if(!sameTown(t,k?main.b:main.a)) continue;
        const Point &h=k?main.points.back():main.points.front();
        if(std::hypot(g.x-h.x,g.y-h.y)>3.) continue;
        mainFront=k==0;
        return true;
    }
    return false;
}
// Moves road's points onto main's line where they run within ShareReach of it (never a bridge's ends,
// never a point already on a bigger road: moved marks those). Patch 758: a road out of the same gate as main
// first takes main's line as its trunk (moved's first and last entries mark an end already trunked).
inline void follow(Route &road,const Route &main,std::vector<char> &moved) {
    moved.resize(road.points.size(),0);
    for(int side=0;side<2;++side) {
        const bool front=side==0;
        bool mainFront=true;
        if(moved.empty() || moved[front?0:moved.size()-1] || !sharedGate(road,front,main,mainFront)) continue;
        const size_t was=road.points.size();
        if(!trunk(road,front,main,mainFront)) continue;
        const size_t n=road.points.size();
        // The road's other end keeps its marks (its points are the same ones, at the far end of the list).
        std::vector<char> now(n,0);
        for(size_t i=0;i<n && i<was;++i) {
            if(front) now[n-1-i]=moved[was-1-i];
            else now[i]=moved[i];
        }
        // The trunk and its eased stretch (as far as the road runs within ShareReach of main) are taken.
        const auto m=mainFront?main.points:reversed(main.points);
        const auto ma=arcs(m);
        for(size_t j=0;j<n;++j) {
            const size_t i=front?j:n-1-j;
            Point q;
            if(nearestAlong(m,ma,0.,road.points[i].x,road.points[i].y,q)<0 ||
               std::hypot(q.x-road.points[i].x,q.y-road.points[i].y)>ShareReach) break;
            now[i]=1;
        }
        now[front?0:n-1]=1;
        moved.swap(now);
    }
    const size_t n=road.points.size();
    for(size_t k=1;k+1<n;++k) {
        auto &p=road.points[k];
        if(moved[k] || p.span || road.points[k-1].span) continue;
        Point at;double d=0;
        if(!nearestOn(main,p.x,p.y,at,d) || d>ShareReach) continue;
        // A crossing needs one shared grade, not a string of points
        // snapped sideways. Join near-parallel lanes over a wider approach.
        const auto &a=road.points[k-1],&b=road.points[k+1];
        const double dx=b.x-a.x,dy=b.y-a.y;
        const double along=std::abs(dx*(p.x-at.x)+dy*(p.y-at.y));
        if(along<.46*length(a,b)*d) {
            const double mix=ease((ShareReach-d)/9.);
            p.x+=(at.x-p.x)*mix;p.y+=(at.y-p.y)*mix;
            if(mix>=.99)p.w=at.w;
        }
        p.z+=(at.z-p.z)*ease((ShareReach-d)/10.);
        moved[k]=1;
    }
}
// Which of two roads gives way: the narrower, then the later by its ends.
inline bool before(const Route &a,const Route &b) {
    if(std::abs(a.width-b.width)>.01) return a.width>b.width;
    return std::tie(a.a.plan.cx,a.a.plan.cy,a.b.plan.cx,a.b.plan.cy)<std::tie(b.a.plan.cx,b.a.plan.cy,b.b.plan.cx,b.b.plan.cy);
}
struct IgnoreJourney { void operator()(const Route &)const {} };
// A surveyed road between two towns (cached per world: every zone near it asks for the same one).
template<class Record,class Height,class Wet=NoWater> Route surveyed(int seed,const Town &a,const Town &b,Record record,Height height,
                                                                     Survey style,const void *owner,Wet wet={}) {
    const RouteKey key{std::uintptr_t(owner),seed,a.plan.cx,a.plan.cy,b.plan.cx,b.plan.cy,a.grade,b.grade};
    {
        std::lock_guard<std::mutex> hold(routeLock());
        auto it=surveyBook().find(key);
        if(it!=surveyBook().end()) return it->second;
    }
    Route road=style==Engineered?engineered(seed,a,b,record,height,wet):contour(seed,a,b,record,height);
    std::lock_guard<std::mutex> hold(routeLock());
    if(surveyBook().size()>=1024)surveyBook().clear();
    surveyBook().emplace(key,road);
    return road;
}
// Patch 728: road with every bigger road out of either of its towns taken into account (follow above). The
// other roads of a town are found from that town alone, so the answer is the same in every zone.
// yieldAll: road gives way to every road of its town (a city's quay road, whose two ends are that city).
template<class Record,class Height,class Wet=NoWater> void shareWays(int seed,Route &road,Record record,Height height,
                                                                     Survey style,const void *owner,Wet wet={},bool yieldAll=false) {
    if(style!=Engineered) return;
    std::vector<Route> bigger;
    for(const Town *side:{&road.a,&road.b}) {
        const Town t=*side;
        const auto around=towns(t.rx,t.ry,record,3),blockers=towns(t.rx,t.ry,record,4);
        if(side==&road.b && sameTown(road.a,road.b)) break;
        for(const auto &c:around) {
            if(sameTown(c,road.a) || sameTown(c,road.b) || !linked(t,c,blockers)) continue;
            // The pair in the order region() meets it (towns() lists record squares by x, then y).
            const bool first=std::tie(t.rx,t.ry)<std::tie(c.rx,c.ry);
            Route other=surveyed(seed,first?t:c,first?c:t,record,height,style,owner,wet);
            if(yieldAll || before(other,road)) bigger.push_back(std::move(other));
        }
    }
    std::sort(bigger.begin(),bigger.end(),before);
    // Each bigger road first takes the line of the still bigger ones here, as it does where it is laid.
    for(size_t i=1;i<bigger.size();++i) {
        std::vector<char> on;
        for(size_t j=0;j<i;++j) follow(bigger[i],bigger[j],on);
    }
    std::vector<char> moved;
    for(const auto &main:bigger) follow(road,main,moved);
}
template<class Record,class Height,class Visit=IgnoreJourney,class Wet=NoWater> std::vector<Cell> region(int seed,int x,int y,Record record,Height height,Visit visit={},
                                                                                     Survey style=Straight,const void *owner=nullptr,Wet wet={}) {
    auto places=towns((x+128)/2048,(y+128)/2048,record);
    // Engineered (revision 7): a town that could block a link lies within two record squares of
    // both ends, so test links against every town within six squares of this zone. Every zone
    // then builds the same road set, and it is the set each town's gates face
    // (organic::links, resolved over the four squares round the town).
    const auto blockers=style==Engineered?towns((x+128)/2048,(y+128)/2048,record,6):places;
    std::vector<Cell> map;
    for(size_t i=0;i<places.size();++i) for(size_t j=i+1;j<places.size();++j) {
        const auto &a=places[i],&b=places[j];
        if(x>(std::max)(a.plan.cx,b.plan.cx)+900 || x+256<(std::min)(a.plan.cx,b.plan.cx)-900 ||
           y>(std::max)(a.plan.cy,b.plan.cy)+900 || y+256<(std::min)(a.plan.cy,b.plan.cy)-900) continue;
        if(linked(a,b,blockers)) {
            if(style==Contour || style==Engineered) {
                // routeBook keeps each road as laid (after shareWays), the road signs and wagons follow.
                const RouteKey key{std::uintptr_t(owner),seed,a.plan.cx,a.plan.cy,b.plan.cx,b.plan.cy,a.grade,b.grade};
                Route road;bool known=false;
                {
                    std::lock_guard<std::mutex> hold(routeLock());
                    auto it=routeBook().find(key);
                    if(it!=routeBook().end()){road=it->second;known=true;}
                }
                if(!known) {
                    road=surveyed(seed,a,b,record,height,style,owner,wet);
                    shareWays(seed,road,record,height,style,owner,wet);
                    std::lock_guard<std::mutex> hold(routeLock());
                    if(routeBook().size()>=1024)routeBook().clear();
                    routeBook()[key]=road;
                }
                lay(road,x,y,map,26);
                visit(road);
                continue;
            }
            auto road=survey(seed,a,b,record,height);
            lay(road,x,y,map);
            visit(road);
        }
    }
    return map;
}
}
