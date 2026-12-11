#include "cube/CavernRelief.h"
#include "cube/StillwaterFerry.h"
#ifdef NOVA_STAIRFOOT_LAKE
#include "cube/WollayFishSites.h"
#endif
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
#include <vector>

int main() {
    namespace cv=cube::caverns;
    namespace sw=cube::stillwater;
    // The upper surface of the fourth voxel row stays within one shore step.
#ifdef NOVA_STILLWATER_FREEBOARD
    const float deck=sw::hullAboveBase-7.f*.5f+4.f;
    assert(deck>1.25f && deck<2.0f && std::abs((deck-1.f)-sw::deckFreeboard)<.00001f);
#endif
#ifdef NOVA_WIDE_STILLWATER
    namespace shore=cube::stairfoot;
    int wetMinimum=9999,broadestMinimum=99,paths=0,serviceSites=0;
    using Site=std::pair<int,int>;
    for(unsigned seed:{2u,2015u,2017u,48136u,0x6ba4u,0x98c03u})for(int form=0;form<10;++form) {
        const auto p=cv::plan(seed,2,form);
        int wetCount=0,broadest=0,skerry=0;
        auto dry=[&](int x,int y) {
            const auto c=cv::townColumn(p,x,y);
            if(!c.open || c.water>c.ground || c.roof-c.ground<5)return false;
            for(int h=c.ground+1;h<=c.ground+3;++h)
                if(shore::dressing(x,y,h)!=shore::None || shore::islet(seed,x,y,h,c.ground)!=shore::None)return false;
            // The two original lean-tos and work lamps retain their physical feet.
            for(int center:{-37,-22}) {
                const int width=center==-37?5:4;
                if(std::abs(x-center)<=width && y>=20 && y<=28 &&
                   (y==28 || (y==20 && std::abs(x-center)==width)))return false;
            }
            return cv::watchlampDistance(x,y)!=0;
        };
        for(int x=-44;x<=-4;++x) {
            int width=0;
            for(int y=16;y<=shore::northLimit;++y) {
                const auto c=cv::townColumn(p,x,y);
                if(!shore::shape(seed,x,y).open || !c.open)continue;
                if(c.water>c.ground){++wetCount;++width;}
                else if(shore::islandMetric(seed,x,y)<=8 && c.ground>=1)++skerry;
            }
            broadest=std::max(broadest,width);
        }
        assert(wetCount>=580 && broadest>=27 && skerry>=10);
        wetMinimum=std::min(wetMinimum,wetCount);broadestMinimum=std::min(broadestMinimum,broadest);
        for(bool upper:{false,true}) {
            std::set<Site> seen{{-49,36}};std::vector<Site> open{{-49,36}};
            for(size_t i=0;i<open.size();++i) {
                const auto at=open[i];const auto bed=cv::townColumn(p,at.first,at.second);
                for(auto d:{Site{1,0},{-1,0},{0,1},{0,-1}}) {
                    int x=at.first+d.first,y=at.second+d.second;
                    if(x< -52 || x>5 || y<16 || y>shore::northLimit || !shore::shape(seed,x,y).open)continue;
                    if(x>=-38 && x<=-7 && (upper?y<37:y>36))continue;
                    if(!dry(x,y) || std::abs(cv::townColumn(p,x,y).ground-bed.ground)>1)continue;
                    if(seen.emplace(x,y).second)open.emplace_back(x,y);
                }
            }
            for(auto site:{Site{0,shore::guideY},Site{2,shore::cookY},Site{0,shore::hearthY},Site{3,shore::firstRollY},Site{3,shore::secondRollY}}) {
                assert(seen.count(site));
                assert(cv::townColumn(p,site.first,site.second).ground==2);++serviceSites;
            }
            ++paths;
        }
        for(int y=29;y<=44;++y) {
            const auto window=cv::townColumn(p,-48,y);
            assert(window.open && window.roof-window.ground>=13);
        }
        for(int x=-48;x<=2;++x) {
            auto c=cv::townColumn(p,x,37);
            assert(c.open && c.roof>=13);
        }
        const int sy=shore::center(seed,-24);
        auto wet=[&](int x,int y,int z){auto c=cv::townColumn(p,x,y);return c.open && z>c.ground && z<=c.water;};
        for(int fx:{-25,-24,-23})assert(cube::angling::reachesShoalWater(fx,sy,-2,wet));
        assert(shore::dressing(2,shore::firstRollY,10)==shore::Canvas);
        assert(shore::dressing(2,shore::secondRollY,10)==shore::Canvas);
        assert(shore::dressing(0,52,7)==shore::Lantern && shore::dressing(-46,29,5)==shore::Lantern);
        assert(!shore::camp(12,42) && !shore::camp(27,24));
    }
    std::printf("%d dry shore routes reaching %d service sites. Smallest lake %d wet cells, narrowest maximum section %d blocks. Six seeds, ten forms.\n",paths,serviceSites,wetMinimum,broadestMinimum);
#elif defined(NOVA_STAIRFOOT_LAKE)
    int drySteps=0,waterSteps=0,camps=0;
    namespace shore=cube::stairfoot;
    for(unsigned seed:{2u,2015u,2017u,48136u,0x6ba4u,0x98c03u})for(int form=0;form<10;++form) {
        const auto geology=cv::plan(seed,2,form);
        for(bool northern:{false,true}) {
            using Point=std::pair<int,int>;
            const Point goal{-1,36};
            std::set<Point> visited{{-49,36}};
            std::vector<Point> frontier{{-49,36}};
            for(size_t i=0;i<frontier.size();++i) {
                const auto here=frontier[i];
                const auto bed=cv::townColumn(geology,here.first,here.second);
                for(auto delta:{Point{1,0},{-1,0},{0,1},{0,-1}}) {
                    const int x=here.first+delta.first,y=here.second+delta.second;
                    if(x< -49 || x>0 || y<28 || y>47 || !shore::shape(seed,x,y).open)continue;
                    if(x>=-42 && x<=-3 && (northern?y<shore::center(seed,x):y>shore::center(seed,x)))continue;
                    const auto neighbor=cv::townColumn(geology,x,y);
                    if(!neighbor.open || neighbor.water>neighbor.ground || neighbor.roof-neighbor.ground<5 ||
                       std::abs(neighbor.ground-bed.ground)>1)continue;
                    if(visited.emplace(x,y).second)frontier.emplace_back(x,y);
                }
            }
            assert(visited.count(goal));
            drySteps+=int(visited.size());
        }
        int maxDepth=0;
        for(int x=-48;x<=-1;++x) {
            const auto col=cv::townColumn(geology,x,36);
            assert(col.open && col.roof>=7);
            maxDepth=std::max(maxDepth,col.water-col.ground);
            // Sightline from a standing traveller to the far lanterns.
            for(int h=2;h<=5;++h)assert(shore::dressing(x,36,h)==shore::None);
            if(col.water>col.ground)++waterSteps;
        }
        assert(maxDepth>=5);
        const int center=shore::center(seed,-24);
        auto wet=[&](int x,int y,int h) {
            const auto col=cv::townColumn(geology,x,y);
            return col.open && h>col.ground && h<=col.water;
        };
        for(int fishX:{-25,-24,-23})assert(cube::angling::reachesShoalWater(fishX,center,-2,wet));
        for(auto point:{std::pair<int,int>{0,35},{2,39},{0,37},{3,33},{3,41}}) {
            const auto c=cv::townColumn(geology,point.first,point.second);
            assert(c.open && c.water<=c.ground && c.ground==0);
            assert(shore::dressing(point.first,point.second,1)==shore::None);
        }
        assert(shore::dressing(0,32,4)==shore::Lantern && shore::dressing(0,42,4)==shore::Lantern);
        assert(shore::dressing(3,33,5)==shore::Canvas && shore::dressing(3,41,5)==shore::Canvas);
        assert(!shore::camp(27,24) && !shore::camp(38,0));
        ++camps;
    }
    std::printf("%d dry shoreline samples, %d wet crossing columns, %d far camps visible from their stair.\n",drySteps,waterSteps,camps);
#endif
#ifdef NOVA_FLUTED_BLUFF
    int openings=0,pipes=0;
    for(int seed:{19,32,2015,2017,48136}) {
        std::set<int> faces;
        for(int y=22;y<=54;++y)for(int h=11;h<=22;++h) {
            int face=0;
            while(face<=5 && cube::stairfoot::cliff(seed,face,y,h)==cube::stairfoot::ClearRock)++face;
            assert(face<=5);faces.insert(face);++pipes;
        }
        assert(faces.size()>=5);
        for(int bed:{33,49})for(int dy=-1;dy<=1;++dy)for(int x=-4;x<=4;++x)for(int h=3;h<=7;++h)
            assert(cube::stairfoot::cliff(seed,x,bed+dy,h)==cube::stairfoot::ClearRock);
        for(int y=22;y<=54;++y)for(int h=3;h<=25;++h)
            assert(cube::stairfoot::cliff(seed,6,y,h)==cube::stairfoot::ClearRock);
    }
    for(int center:{-37,-22}) {
        const int width=center==-37?5:4;
        for(int y=22;y<=28;++y)for(int x=center-width;x<=center+width;++x)for(int h=1;h<=4;++h) {
            assert(cube::stairfoot::shoreRoof(x,y,h,center,width)==cube::stairfoot::NoTimber);
            ++openings;
        }
        assert(cube::stairfoot::shoreRoof(center-width,20,1,center,width)==cube::stairfoot::Upright);
        assert(cube::stairfoot::shoreRoof(center,24,9,center,width)==cube::stairfoot::Ridge);
    }
    std::printf("%d shaped cliff fronts and %d clear workshop sightline cells checked.\n",pipes,openings);
#endif
    int keel=0,treads=0,anchors=0;
    std::set<long long> ids;
    for(int x:{8388608,8388609,8454144})
        for(int y:{8388608,8388609,8454144})
            for(int floor=0;floor<14;++floor)assert(ids.insert(sw::key(x,y,floor)).second);
    for(int phase=0;phase<sw::circuit;++phase) {
        float t=sw::run(phase),u=sw::run(sw::advance(phase,1));
        assert(t>=0.f && t<=1.f);
        if(phase<sw::wait)assert(t==0.f);
        else if(phase>=sw::half && phase<sw::half+sw::wait)assert(t==1.f);
        if(phase<sw::half)assert(t<=u+.00001f);
        else assert(t>=u-.00001f);
        assert(34.f*std::abs(t-u)<.0042f);
        assert(sw::advance(phase,7137)==sw::advance(sw::advance(phase,7087),50));
    }
    for(unsigned seed:{2u,2015u,2017u,48136u})for(int form=0;form<10;++form) {
        const auto p=cv::plan(cv::hash(seed,form,2),2,form);
        for(int x=-23;x<=23;++x)for(int y=-39;y<=-33;++y) {
            const auto c=cv::townColumn(p,x,y);
            assert(c.open && c.ground<=-4 && c.water==0 && c.roof>=14);
            ++keel;
        }
        for(int x=-50;x<=50;++x)for(int y=-43;y<=38;++y) {
            const auto c=cv::townColumn(p,x,y),old=cv::mineBed(p,x,y);
            if(sw::approach(x,y) || sw::dock(x,y)) {
                assert(c.open && c.ground==0 && c.water<0 && c.roof>=12);
                ++treads;
            }
            if(cv::station(x,y) || cv::landing(x,y) || cv::rimDistance(x,y)<=2) {
                assert(c.open==old.open && c.ground==old.ground);
                ++anchors;
            }
        }
        // The actual boarding aisle has no fore or aft rope and touches the
        // first shore block. The walking circuit stays available between docks.
        assert(sw::dock(-sw::berth-7,sw::shoreY) && sw::dock(sw::berth+7,sw::shoreY));
        assert(cv::rimDistance(-44,28)<=2 && cv::rimDistance(40,0)<=2);
        for(int f=0;f<6;++f)if(f!=2) {
            auto other=cv::plan(seed,f,form);
            auto old=cv::mineBed(other,17,-36),col=cv::townColumn(other,17,-36);
            assert(old.open==col.open && old.ground==col.ground && old.water==col.water);
        }
    }
    std::printf("%d keel cells, %d pier/approach cells, %d retained walking and station cells, %zu IDs, %d motion samples.\n",keel,treads,anchors,ids.size(),sw::circuit);
}
