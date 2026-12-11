// Standalone x86 fixture for the rules used by the solo and dedicated angling simulation.
#include "cube/WollayFishSites.h"
#if __has_include("cube/WollaySwim.h")
#include "cube/WollaySwim.h"
#endif
#if __has_include("cube/WollayPond.h")
#include "cube/WollayPond.h"
#endif
#include <map>
#include <tuple>
#ifdef NOVA_POND_BANK_ALDER
#include <array>
#include <queue>
#include <set>
#endif
#include <cassert>
#include <cstdio>
#if __has_include("cube/ShoreSurface.h")
#include "cube/ShoreSurface.h"
#endif
#if __has_include("cube/WollayRod.h")
#include "cube/WollayRod.h"
#endif

#if __has_include("cube/BankAndHearth.h")
#include "cube/BankAndHearth.h"
#endif
int main() {
#if __has_include("cube/BankAndHearth.h")
    {
        using namespace cube::angling;
        static_assert(SchoolCount==7);
        for(int i=0;i<SchoolCount;++i) {
            const auto &r=runs[i];
            assert(r.restBeat>0 && r.fightBeat>0 && r.bodyTurn>0 && r.tailSweep>0 && r.crossing>0);
            for(int j=0;j<i;++j)
                assert(r.restBeat!=runs[j].restBeat && r.crossing!=runs[j].crossing);
        }
        assert(runs[2].dive<0 && runs[3].dive>0 && runs[4].crossing>runs[5].crossing);
    }
#endif
#ifdef NOVA_RIVER_GLINTS
    {
        using namespace cube::shore;
        double offsets[2]={},energy=0.;
        for(int phase=0;phase<2;++phase) {
            int count=0,triangles=0;
            glassGlints({8340652.5,8387660.5},{0,1},{1,0},.4+phase*1.2,
                [&](const Point (&quad)[4],double shine) {
                    assert(shine>0. && shine<=1.);
                    for(const auto p:quad) {
                        assert(std::abs(p.x-8340652.5)<1.2 && std::abs(p.y-8387660.5)<1.5);
                        offsets[phase]+=p.x-8340652.5;
                    }
                    ++count;energy+=shine;
                    patch(quad,[](int x,int){return x>=8340652;},[&](Point a,Point b,Point c){
                        assert(a.x>=8340652 && b.x>=8340652 && c.x>=8340652);++triangles;
                    });
                });
            assert(count>=15 && count<=18 && triangles>=count);
        }
        assert(std::abs(offsets[0]-offsets[1])>.1 && energy>5.);
    }
#endif
    using namespace cube::angling;
#if __has_include("cube/ShoreSurface.h")
    {
        using namespace cube::shore;
        const int x=8340651,y=8389720;
        const Point eye={x+.25,y+.5},lamp={x+6.25,y+.5};
        Point mirror;
        assert(reflectedPoint(eye,141.,lamp,139.,137,mirror));
        assert(std::abs(mirror.x-(x+4.25))<.00001 && mirror.y==eye.y);
        assert(!reflectedPoint(eye,136.9,lamp,139.,137,mirror));
        assert(!reflectedPoint(eye,141.,lamp,137.,137,mirror));
#ifdef NOVA_LANTERN_GLASS_ORIGIN
        // The candle on Jun's canal is a 9-layer lantern at 0.13 world scale,
        // resting on the top of the real opaque mounting block.
        const double height=lanternGlassHeight(9,.13f);
        assert(height>.51 && height<.53);
        assert(reflectedPoint(eye,141.,lamp,139.+height,137,mirror));
        assert(mirror.x<x+4.25 && mirror.x>x+3.75);
#endif
        // A one-cell breathing hole clips all four sides of the luminous surface.
        Point wide[]={{x-.6,y-.2},{x+1.4,y-.2},{x+1.4,y+1.7},{x-.6,y+1.7}};
        double area=0;
        patch(wide,[&](int cx,int cy){return cx==x && cy==y;},[&](Point a,Point b,Point c) {
            for(Point p:{a,b,c})assert(p.x>=x && p.x<=x+1 && p.y>=y && p.y<=y+1);
            area+=.5*std::abs((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x));
        });
        assert(std::abs(area-1.)<.00001);
#ifdef NOVA_SHORE_CREST_WIDTH
        assert(crestWidth(2,16,.16)>crestWidth(16,2,.16));
        assert(crestWidth(2,16,.80)<crestWidth(2,16,.16));
        assert(crestWidth(2,16,1.)>0.);
#endif
        auto outer=[&](double age) {
            double radius=0,opacity=0;
            ring(eye,age,1.2,[&](const Point (&quad)[4],double fade) {
                for(auto p:quad)radius=(std::max)(radius,std::hypot(p.x-eye.x,p.y-eye.y));
                opacity=(std::max)(opacity,fade);
            });
            return std::make_pair(radius,opacity);
        };
        const auto young=outer(.12),old=outer(.82);
        assert(old.first>young.first+1. && old.second<young.second && outer(1.).first==0.);
    }
#endif
#if __has_include("cube/WollaySwim.h")
    {
        using Point=plasma::Vector<3,cube::Fixed>;
        auto bank=[](int x,int,int z) {
            if(z<0 || x>=5 || (x>=3 && z<=1))return ClosedCell;
            return z<3?WetCell:DryCell;
        };
        assert(insideMedium(Point(1.5,1.5,2.88),Lantern,0,bank));
        assert(!swimCourse(Point(1.5,1.5,1.35),{2,0,0},Lantern,0,bank));
        assert(swimCourse(Point(1.5,1.5,1.35),{0,0,1},Lantern,0,bank));
        assert(swimCourse(Point(1.5,1.5,2.35),{2,0,0},Lantern,0,bank));
        assert(!swimCourse(Point(3.5,1.5,2.35),{2,0,0},Lantern,0,bank));
        assert(!swimCourse(Point(1.5,1.5,2.85),{0,0,.5f},Lantern,0,bank));
        auto cap=[](int x,int y,int z) {
            if(z<0 || (z==3 && (x!=2 || y!=2)))return ClosedCell;
            return z<3 || (x==2 && y==2 && z==3)?WetCell:DryCell;
        };
        assert(!swimCourse(Point(1.5,1.5,2.65),{0,0,.3f},Perch,0,cap));
        assert(swimCourse(Point(2.5,2.5,2.65),{0,0,.4f},Perch,0,cap));
        assert(!insideMedium(Point(2.5,2.5,3.10),Leviathan,0,cap));
#ifdef WOLLAY_SCHOOL_DETOUR
        // A cave fish leaving the bank must first dive beneath the projecting ledge.
        // Its complete swept body has to fit on both legs of the route.
        using Direction=plasma::Vector<3,float>;
        const Point corner(1.35f,2.5f,3.65f);
        auto ledge=[](int x,int,int z) {
            return z<=0 || (x>=2 && z>=3)?ClosedCell:WetCell;
        };
        assert(insideMedium(corner,Abyss,-90,ledge));
        assert(!swimCourse(corner,{.9f,0,0},Abyss,-90,ledge));
        const Direction escape=escapeCourse(Direction(1,0,-.4f),true,false,[&](const Direction &d) {
            return swimCourse(corner,d*1.25f,Abyss,-90,ledge);
        });
        assert((escape==Direction(0,0,-1)));
        const Point lower=corner+Point(escape*1.25f);
        assert(swimCourse(lower,{1.5f,0,0},Abyss,-90,ledge));
        const Direction shut=escapeCourse(Direction(1,0,0),false,false,
            [](const Direction &) {return false;});
        assert((shut==Direction(0,0,0)));
#endif
        Fight tiring;tiring.stamina=.24f;tiring.line=1.5f;
        for(int i=0;i<14;++i)tiring.advance(.16f,1.45f,.40f,.02f,true,false,false);
        assert(tiring.stamina<.18f);
    }
#endif
#ifdef WOLLAY_ROD_POSE
    {
#ifdef WOLLAY_FLYING_NET
        const RodVector ahead(0,1,0),high(0,.5f,.86f),low(0,.5f,-.86f);
        assert(netReach(ahead,false,0)[1]>3 && netReach(ahead,true,0)[1]>5);
        assert(netReach(ahead,false,netTuck(700))[1]<1);
        assert(netReach(high,false,0)[2]<1.25f && netReach(low,false,0)[2]>-2.5f);
        assert(netTuck(-100)==0 && netTuck(1100)==1);
#endif
        struct LampPlant { int type,flags; RodVector position; };
        const LampPlant lamps[]={{13,1,{120.5f,128.5f,17}},{13,0,{122.5f,128.5f,17}},{4,1,{125.5f,128.5f,17}}};
        assert(hasCanalLamp(lamps,13,1,120,128,17));
        assert(!hasCanalLamp(lamps,13,1,122,128,17) && !hasCanalLamp(lamps,13,1,125,128,17));
        assert(!hasCanalLamp(lamps,13,1,120,128,18));
        assert(withinLandingReach({1.2f,.8f,5.6f},2.f,true));
        assert(!withinLandingReach({1.2f,.8f,5.6f},8.f,true));
        assert(!withinLandingReach({1.2f,.8f,12.f},2.f,true));
        assert(!withinLandingReach({4.f,.8f,5.6f},2.f,true));
        const RodVector wrist(12.25f,-25.5f,137.42f),water(9.5f,-34.5f,135.f);
        for(const auto &direction:{RodVector(1,0,0),RodVector(-1,0,0),RodVector(0,-1,0),RodVector(0,1,0)}) {
            RodCue face;
            face.flags=ShowingRod|ReedPole; face.age=800; face.aim=direction;
            const auto pose=rodShape(wrist,face);
            const float yaw=rodYaw(direction,13.f)*.0174532925f;
            assert(std::abs(-std::sin(yaw)-direction[0])<.0001f && std::abs(std::cos(yaw)-direction[1])<.0001f);
            assert(pose.grip==wrist && (pose.tip-wrist).dot(direction)>2.f);
            assert(lineAt(pose,water,face,0)==pose.tip && (lineAt(pose,water,face,1)-water).length()<.0001f);
            face.age=0;
            assert(rodShape(wrist,face).tip[2]>pose.tip[2]+.5f);
            face.age=800; face.flags|=HasFish; face.strain=1;
            assert(rodShape(wrist,face).ferrule[2]>pose.ferrule[2]);
            assert(castingGrip(direction,2.f).dot(direction)>.2f);
        }
    }
#endif
#if __has_include("cube/WollayPond.h")
#ifdef NOVA_POND_BANK_ALDER
    {
        using Cell=std::array<int,3>;
        constexpr Cell adjacent[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for(unsigned seed:{2015u,48136u,0u,~0u}) {
            std::map<Cell,bool> tree;
            pond::bankAlder(seed,[&](int x,int y,int h,bool wood,int) {
                assert(h>0 && !pond::decking(x,y));
                if(pond::basin(x,y))assert(h>=4);
                tree[{x,y,h}]=wood;
            });
            const Cell root{pond::alderX,pond::alderY,1};
            assert(tree.at(root) && !pond::basin(root[0],root[1]));
            // Native R16 dock cast hit water at local (-.829,+1.688).
            assert(tree.at(Cell{-1,1,5}) && !tree.count(Cell{-1,1,2}));
            std::set<Cell> joined{root};
            std::queue<Cell> frontier;
            frontier.push(root);
            while(!frontier.empty()) {
                const auto at=frontier.front();frontier.pop();
                for(const auto &offset:adjacent) {
                    Cell next{at[0]+offset[0],at[1]+offset[1],at[2]+offset[2]};
                    if(tree.count(next) && joined.insert(next).second)frontier.push(next);
                }
            }
            assert(joined.size()==tree.size());
            int shadedWater=0;
            for(int x=-9;x<=3;++x)for(int y=-5;y<=7;++y) {
                if(!pond::basin(x,y))continue;
                for(int h=4;h<=12;++h)if(tree.count(Cell{x,y,h})) {++shadedWater;break;}
            }
            assert(shadedWater>=14 && shadedWater<=64);
        }
    }
#endif
    // Trace the actual diagonal from Nell's R9 stall to the inboard end.
    // Both feet of a warrior approaching across the seam stay on the planks.
    for(int step=0;step<=100;++step) {
        const float t=step/100.f, x=14.5f-10.f*t, y=3.5f-3.f*t;
        for(float side:{-.35f,.35f}) {
            assert(pond::decking(int(x+side),int(y)));
            assert(pond::decking(int(x),int(y+side)));
        }
    }
    for(int dx=-9;dx<=9;++dx) for(int dy=-7;dy<=7;++dy)
        if(pond::basin(dx,dy)) assert(pond::clearing(dx,dy));
    assert(pond::depth(0,0)==5 && !pond::decking(0,0) && !pond::decking(-3,0));
#endif
#ifdef WOLLAY_FISH_SIGHTED_CAST
    using Point=plasma::Vector<3,cube::Fixed>;
    using Vec=plasma::Vector<3,float>;
    // Reproduce the offset between a third-person camera and the rod at the
    // 2015 pond. Rays use relative Fixed coordinates even at the world midpoint.
    const Point base(8340643,8389725,130);
    const Point camera=base+Point(17,0,9),hand=base+Point(4.5f,0,3.4f);
    Vec ray(-17,0,-8);ray.normalize();
    auto sample=[&](const Point &p) {return float(p[2]-base[2])<1.f?CastSurface:ClearRay;};
    const auto aimed=sightedCast(camera,hand,ray,40.f,sample);
    const float scale=(1.f-3.4f)/aimed[2];
    assert(std::abs(4.5f+aimed[0]*scale)<.4f);
    assert(std::abs(4.5f+ray[0]*((1.f-3.4f)/ray[2]))>.5f);
    assert(sightedCast(camera,hand,ray,40.f,[](const Point &){return SolidRay;})==ray);
#endif
    WaterConditions c;
    c.home=HighTarn;
    assert(!takesLure(Storm,c)); c.thunder=true; assert(takesLure(Storm,c));
    c.home=Shore; assert(!takesLure(Storm,c)); c.home=IceHole; assert(!takesLure(Perch,c));
    c.ice=true; assert(takesLure(Perch,c) && !takesLure(Storm,c));
    c.home=LitFountain; assert(!takesLure(Lantern,c)); c.afterDark=true; assert(takesLure(Lantern,c));
    c.home=CaveLake; c.luminous=true; c.depth=1; assert(!takesLure(Abyss,c));
    c.depth=2; assert(takesLure(Abyss,c) && !takesLure(Lantern,c));
    c.home=SkyIsle; assert(!takesLure(Sky,c)); c.gliderNet=true; assert(takesLure(Sky,c));
    c.home=Offshore; assert(!takesLure(Sky,c) && !takesLure(Abyss,c));
    c.driftingBoat=drifting(.75f,.4f); c.depth=3; assert(takesLure(Deep,c) && !takesLure(Leviathan,c));
    c.depth=5; assert(takesLure(Leviathan,c));
    c.driftingBoat=drifting(5.f,0); assert(!takesLure(Leviathan,c));
    assert(catchId(Storm)==82 && catchId(Leviathan)==86 && catchId(Perch)==94 && catchId(Deep)==95);
#ifdef WOLLAY_PERSONAL_CATCHES
    PersonalBests personal{};
    for(int k=0;k<SchoolCount;++k) {
        const int cm=lengthCm(Species(k),0);
        assert(!recordSpecimen(personal,k,cm-1));
        assert(recordSpecimen(personal,k,cm)>0);
        assert(!recordSpecimen(personal,k,cm));
        assert(!recordSpecimen(personal,k,cm+1) && personal[k]==cm+1);
        assert(!recordSpecimen(personal,k,cm) && personal[k]==cm+1);
        assert(!recordSpecimen(personal,k,cm*2) && personal[k]==cm+1);
    }
    auto restored=personal;
    assert(!recordSpecimen(restored,Abyss,133) && restored[Abyss]==133);
    assert(!validLength(Leviathan,(1LL<<32)+500));
    assert(!recordSpecimen(personal,-1,20) && !recordSpecimen(personal,SchoolCount,20));
#endif
    for (int species=0;species<SchoolCount;++species) {
        assert(caughtSpecies(catchId(species))==species);
        assert(dishId(FirstDish+species));
    }
    using WaterCell=std::tuple<int,int,int>;
    std::map<WaterCell,bool> water;
    auto wet=[&](int x,int y,int z){return water.count({x,y,z})!=0;};
    for (int z=-3;z<=-2;++z) water[{255,100,z}]=true;
    assert(!connectedWater(255,100,-3,wet));
    // A lake on the far side of a full-height wall cannot justify a fish in the isolated tile.
    for (int x=257;x<=260;++x) for (int y=97;y<=103;++y)
        for (int z=-3;z<=-2;++z) water[{x,y,z}]=true;
    assert(!connectedWater(255,100,-3,wet));
    for (int y=97;y<=103;++y) for (int z=-3;z<=-2;++z) water[{256,y,z}]=true;
    assert(connectedWater(255,100,-3,wet));
    for (int y=97;y<=103;++y) water.erase({256,y,-2});
    assert(!connectedWater(255,100,-3,wet));
#ifdef WOLLAY_CONNECTED_SHOALS
    // The connected lake lies below the narrow space at a stepped quay.
    // Closing a single neck leaves exactly the same wet body cell but no
    // route to the lake. Reopening the neck makes the fishery usable again.
    water.clear();
    for(int x=2;x<=6;++x) for(int y=-3;y<=3;++y) for(int z=0;z<=2;++z)
        water[{x,y,z}]=true;
    water[{0,0,3}]=water[{1,0,3}]=water[{1,0,2}]=true;
    assert(reachesShoalWater(0,0,3,wet));
    water.erase({1,0,2});
    assert(!reachesShoalWater(0,0,3,wet));
    water[{1,0,2}]=true;
    assert(reachesShoalWater(0,0,3,wet));
    water.clear();
    for(int z=-3;z<=3;++z) water[{0,0,z}]=true;
    assert(!reachesShoalWater(0,0,1,wet));
    for(int x=-3;x<=3;++x) for(int y=-3;y<=3;++y) for(int z=-3;z<=-1;++z)
        water[{x,y,z}]=true;
    assert(reachesShoalWater(0,0,0,wet)); // opening through a one-cell ice cap
#endif

    // Exercise the production first-visit geometry with only the unregistered zone available.
    using Cell=std::tuple<int,int,int>;
    std::map<Cell,BasinCell> basin;
    auto write=[&](int x,int y,int z,BasinCell value){basin[{x,y,z}]=value;};
    auto spot=mountainTarn(0,1024,2048,true,[](int,int){return 57;},write);
    assert(spot.valid && spot.h==53);
    assert(basin.at(Cell(spot.x,spot.y,50))==Bed && basin.at(Cell(spot.x,spot.y,55))==Water);
    assert(basin.at(Cell(spot.x,spot.y,56))==Air && basin.at(Cell(spot.x+8,spot.y,54))==Bed);
    basin.clear();
    assert(!mountainTarn(0,1024,2048,true,[](int x,int){return x==1089?90:57;},write).valid && basin.empty());
    assert(!mountainTarn(0,1024,2048,true,[](int,int){return 12;},write).valid && basin.empty());
    for(bool turned:{false,true}) {
        cube::wollay::TownPlan t{1058,1090,90,32,0,cube::wollay::Capital,turned};
        std::map<Cell,SiteCell> zone;
        auto read=[&](int x,int y,int z){auto i=zone.find(Cell(x,y,z));return i==zone.end()?Other:i->second;};
        const int h=30+cube::wollay::terrace(t,11)-1,light=30+cube::wollay::terrace(t,8)+6;
        zone[{cube::wollay::wardX(t,{12,11}),cube::wollay::wardY(t,{12,11}),h}]=OpenWater;
        assert(!fountain(t,30,4,4,read).valid);
        zone[{cube::wollay::wardX(t,{12,8}),cube::wollay::wardY(t,{12,8}),light}]=Lamp;
        assert(fountain(t,30,4,4,read).valid && !fountain(t,30,5,4,read).valid);
        assert(!caveLake(1024,1100,40,read).valid);
        const int lakeU=cube::heights::rooms[cube::heights::Lake];
        zone[{1024+lakeU,1166,cube::heights::tunnelFloor(40,lakeU)-4}]=OpenWater;
        assert(caveLake(1024,1100,40,read).valid);
    }
    assert(lengthCm(Leviathan,0)>=420 && lengthCm(Leviathan,419)>lengthCm(Abyss,69));

    Fight straight,following;
    straight.line=following.line=16;
    for(int i=0;i<24;++i) {
        straight.advance(.16f,19,0,1,true,false,true);
        following.advance(.16f,15,1,1,false,true,true);
    }
    assert(straight.strain>1.44f && following.strain<.95f);
    assert(straight.line<16 && following.line>16);
    Fight ordinary,giant;
    ordinary.line=giant.line=14;
    for(int i=0;i<80;++i) {
        ordinary.advance(.16f,16,.5f,.5f,false,false,false);
        giant.advance(.16f,16,.5f,.5f,false,false,true);
    }
    assert(ordinary.stamina<.18f && giant.stamina>.18f);
    std::puts("PASS habitat, lure depth, gear state, catch lengths, strain, yielding line and fish exhaustion");
}
