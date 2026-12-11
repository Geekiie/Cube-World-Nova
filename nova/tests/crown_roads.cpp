// Standalone geometry and streaming regression. Uses the generator's actual road,
// grade, lot, doorway, landmark and broad-phase functions. No World or client starts.
#include "cube/WollayCrown.h"
#if __has_include("cube/RoyalRoadJunction.h")
#include "cube/RoyalRoadJunction.h"
#endif
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

using namespace cube::wollay;

static void clearance(const CrownPlan &p,WardPoint at)
{
    assert(crownZone(p,(at.u/256)*256,(at.v/256)*256));
    const auto col=crownColumn(p,at.u,at.v);
    assert(col.ground!=RoadSurface::Wild && col.ground!=RoadSurface::Shoulder);
    for (int h=1;h<=4;++h) {
        if (crownVoxel(col,h)!=CrownStone::Air) {
            auto q=crownLocal(p,at.u,at.v);
            std::fprintf(stderr,"obstruction at road coordinates %d,%d height %d\n",q.u,q.v,h);
            std::abort();
        }
    }
}

static void walk(const CrownPlan &p,WardPoint a,WardPoint b)
{
    int last=crownGrade(p,a.u,a.v);
    for (;;) {
        clearance(p,a);
        int level=crownGrade(p,a.u,a.v);
        assert(magnitude(level-last)<=1);
        last=level;
        if (a.u==b.u && a.v==b.v) break;
        if (a.u!=b.u) a.u+=a.u<b.u?1:-1;
        else a.v+=a.v<b.v?1:-1;
    }
}

static void verify(int worldSeed)
{
    // World::setup takes the first MSVCRT rand() after srand(worldSeed).
    unsigned generationSeed=((214013u*unsigned(worldSeed)+2531011u)>>16)&32767u;
    CrownPlan p=crownPlan(generationSeed);
    assert(p.span>=8192 && p.span<=12288 && p.cx%2048==0 && p.cy%2048==0);
    assert(crownSite(0,0).tier==4);
    WardPoint last{CrownOrigin+128,CrownOrigin+128};
    for(int i=127;i>=0;--i) {
        WardPoint next{CrownOrigin+i,CrownOrigin+i};
        walk(p,last,next);
        last=next;
    }
    for (auto end : {WardPoint{-p.span,0},WardPoint{p.span,0},WardPoint{0,p.span},WardPoint{0,-p.span}})
        walk(p,crownWorld(p,end.u,end.v),crownWorld(p,0,0));
    for(int i=1;i<=3;++i) {
        const int d=i*CrownRing, tier=4-i;
        for (auto corner : {WardPoint{-d,-d},WardPoint{d,-d},WardPoint{d,d},WardPoint{-d,d}}) {
            // Each complete side crosses scenery records, streaming zones and a settlement junction.
            auto opposite=WardPoint{-corner.u,corner.v};
            walk(p,crownWorld(p,corner.u,corner.v),crownWorld(p,opposite.u,opposite.v));
            opposite={corner.u,-corner.v};
            walk(p,crownWorld(p,corner.u,corner.v),crownWorld(p,opposite.u,opposite.v));
        }
        for (auto site : {WardPoint{-d,0},WardPoint{d,0},WardPoint{0,d},WardPoint{0,-d}}) {
            assert(crownSite(site.u,site.v).tier==tier);
            for (int house=0;house<tier*2;++house) {
                auto center=houseAt(house);
                int front=center.v<0?1:-1;
                auto at=[&](int offset){return crownWorld(p,site.u+center.u,site.v+center.v+front*offset);};
                walk(p,at(12),at(0));
                auto g=at(0);
                assert(crownColumn(p,g.u,g.v).house==house+1);
            }
        }
    }
    last=crownWorld(p,ForgottenFork,0);
    int paving=0;
    for (int s=1;s<=ForgottenLength;++s) {
        auto step=crownWorld(p,ForgottenFork+s,forgottenV(s));
        walk(p,last,step);
        if (crownColumn(p,step.u,step.v).ground==RoadSurface::Moss) ++paving;
        last=step;
    }
    assert(paving>ForgottenLength/2);
    int innU=ForgottenFork+ForgottenLength, innV=forgottenV(ForgottenLength)+ForgottenInnSetback;
    walk(p,last,crownWorld(p,innU,innV+4));
    auto wall=crownWorld(p,innU+11,innV);
    assert(crownVoxel(crownColumn(p,wall.u,wall.v),2)==CrownStone::Moss);
    auto spire=crownWorld(p,14,14);
    assert(crownVoxel(crownColumn(p,spire.u,spire.v),50)==CrownStone::Brass);
    auto post=crownWorld(p,-512,ringRoadWidth(512)+2);
    assert(crownVoxel(crownColumn(p,post.u,post.v),5)==CrownStone::Brass);
    assert(crownColumn(p,8397824,8397824).ground==RoadSurface::Wild);
    for (int dx=-590;dx<=590;dx+=6)
        for (int dy=-590;dy<=590;dy+=6)
            assert(crownColumn(p,8397824+dx,8397824+dy).ground==RoadSurface::Wild);
    std::printf("seed %d crown (%d,%d), %d-block spoke, 12 towns, 3 rings, %d moss trail columns\n",
        worldSeed,p.cx,p.cy,p.span,paving);
}

static void verifyCrownHomes(const CrownPlan &p)
{
    // The original host, weapon vendor and porter have homes 0, 1 and 6.
    bool occupied[8]={true,true,false,false,false,false,true,false};
    bool roles[5]={};
    for (auto h : crownHouseholds) {
        assert(!occupied[h.house] && !roles[h.role-Provisioner]);
        occupied[h.house]=true;
        roles[h.role-Provisioner]=true;
        auto world=[&](WardPoint q) { return crownWorld(p,q.u,q.v); };
        auto home=world(crownRouteStop(h,0)), fixture=world(crownFurnishing(h));
        assert(crownColumn(p,home.u,home.v).house==h.house+1);
        assert(crownColumn(p,fixture.u,fixture.v).house==h.house+1);
        assert(home.u/256==fixture.u/256 && home.v/256==fixture.v/256);
        clearance(p,fixture);
        int outside=0,marketVisits=0;
        for (int i=0;i<crownRouteLength(h);++i) {
            auto a=world(crownRouteStop(h,i)), b=world(crownRouteStop(h,(i+1)%crownRouteLength(h)));
            assert(a.u==b.u || a.v==b.v);
            assert(magnitude(a.u-b.u)+magnitude(a.v-b.v)<=25);
            walk(p,a,b);
            auto lot=crownColumn(p,a.u,a.v);
            outside+=lot.house==0;
            marketVisits+=lot.house==crownHouseholds[0].house+1;
            for (auto other : crownHouseholds) {
                auto prop=world(crownFurnishing(other));
                int dx=(std::max)({0,prop.u-(std::max)(a.u,b.u),(std::min)(a.u,b.u)-prop.u});
                int dy=(std::max)({0,prop.v-(std::max)(a.v,b.v),(std::min)(a.v,b.v)-prop.v});
                assert(dx+dy>=3);
            }
        }
        assert(outside>0);
        if (h.role==Courier) assert(marketVisits==1);
    }
    for (bool used : occupied) assert(used);
    for (bool used : roles) assert(used);
}

static void verifyRegionalMarkets()
{
    // A three-by-three charter has three candidate seats. Water can remove
    // candidates later in WorldGeneration. Two seats may never share a side.
    for(int seed:{1,2015,2017,48136,98307}) {
        int candidates=0,different=0;
        auto seat=[seed](int x,int y) {
            Land land{};land.x=x;land.y=y;
            return spacedRegionalSeat(unsigned(seed),land);
        };
        for(int x=-36;x<90;++x) for(int y=-36;y<90;++y) {
            if(!seat(x,y))continue;
            ++candidates;
            assert(!seat(x+1,y) && !seat(x,y+1));
            Land old{};old.x=x;old.y=y;
            different+=!regionalSeat(unsigned(seed),old);
        }
        assert(candidates==126*126/3 && different>0);
    }
}

int main()
{
#if __has_include("cube/RoyalRoadJunction.h")
    // Jun's two roads were at 103 and 47 in neighboring columns. Exercise
    // both signs, crossing directions and the actual eleven-block roadway.
    const auto live=crownPlan(6618,true);
    for(auto junction:{WardPoint{0,-3007},{3007,0},{-3007,0},{0,3007},{550,2*CrownRing},{-CrownRing,321}}) {
        const bool acrossX=junction.u==0 || junction.u==-CrownRing;
        int beforeHigh=-1,beforeLow=-1;
        for(int along=-260;along<=260;++along) {
            auto q=crownWorld(live,junction.u+(acrossX?along:0),junction.v+(!acrossX?along:0));
            auto royal=[](int,int){return 47;};
            const int high=cartJunctionGrade(live,q.u,q.v,103,royal),low=cartJunctionGrade(live,q.u,q.v,3,royal);
            if(beforeHigh>=0)assert(magnitude(high-beforeHigh)<=1 && magnitude(low-beforeLow)<=1);
            const auto surface=crownColumn(live,q.u,q.v).ground;
            if(surface!=RoadSurface::Wild && surface!=RoadSurface::Shoulder)assert(high==47 && low==47);
            assert(nearRoyalJunction(live,(q.u/256)*256+128,(q.v/256)*256+128,128));
            beforeHigh=high;beforeLow=low;
        }
    }
    auto off=crownWorld(live,13500,18200);assert(!nearRoyalJunction(live,off.u,off.v,128));
    assert(cartJunctionGrade(live,off.u,off.v,132,[](int,int){return 47;})==132);
    auto older=crownPlan(6618,false);assert(cartJunctionGrade(older,older.cx,older.cy,105,[](int,int){return 47;})==105);
#endif

    verifyRegionalMarkets();
    for (int seed : {2015,2017,763429,1,2,5,7,42}) verify(seed);
    for (auto dir : {WardPoint{1,0},WardPoint{0,1},WardPoint{-1,0},WardPoint{0,-1}}) {
        CrownPlan plan={CrownOrigin,CrownOrigin,dir.u,dir.v,4*CrownRing,2017};
        verifyCrownHomes(plan);
    }
    // Two additional fixed residents after four incumbents, followed by the old patrol.
    for (int i=0;i<7;++i) assert(crownOldSpawnSlot(i,6,2)==(i<4 ? i : i+2));
    std::puts("Eight occupied Crown houses, five new businesses, clear round trips in four orientations, old patrol slots preserved.");
}

