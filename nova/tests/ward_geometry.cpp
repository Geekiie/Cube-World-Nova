// File-only fixture. Include the composed engine's include/ path. This executable
// samples the exact ward column profiles used by the zone generator.
#include "cube/WollayWard.h"
#include "cube/TownFrontage.h"
#include <set>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace cube::wollay;

static void walk(const TownPlan &town,WardPoint from,WardPoint to)
{
    assert(from.u==to.u || from.v==to.v);
    int du=(to.u>from.u)-(to.u<from.u);
    int dv=(to.v>from.v)-(to.v<from.v);
    for(;;) {
        assert(wardReserved(town,from));
        for(int z=1;z<=3;++z) {
            if(wardVoxel(town,from,z)!=WardMaterial::Air)
                std::fprintf(stderr,"Obstructed route at U %d V %d dz %d\n",from.u,from.v,z);
            assert(wardVoxel(town,from,z)==WardMaterial::Air);
        }
        if(from.u==to.u && from.v==to.v) break;
        WardPoint next{from.u+du,from.v+dv};
        assert(std::abs(wardFloor(town,30,next)-wardFloor(town,30,from))<=1);
        from=next;
    }
}

static void checkWard(const TownPlan &town)
{
    walk(town,wardGate,{wardSquare.u,28});
    walk(town,wardDepot,{wardDepot.u,28});
    for(WardPoint p:{wardMarket,wardInn,wardForge,wardOven,wardHome,wardFence}) {
        walk(town,{p.u,28},p);
        int x=wardX(town,p),y=wardY(town,p);
        WardPoint back=wardLocal(town,x,y);
        assert(back.u==p.u && back.v==p.v);
    }
    walk(town,wardInnDoor,wardInn);
    walk(town,wardInn,{wardSeatA.u,wardInn.v});
    walk(town,{wardSeatA.u,wardInn.v},wardSeatA);
    walk(town,wardInn,{wardSeatB.u,wardInn.v});
    walk(town,{wardSeatB.u,wardInn.v},wardSeatB);
    walk(town,wardGate,{110,28});
    walk(town,{110,28},{110,0});
    for(int u=68;u<=70;++u)
        for(int v=14;v<=16;++v)
            for(int z=1;z<=4;++z)
                assert(wardVoxel(town,{u,v},z)==WardMaterial::Air);
    assert(wardVoxel(town,wardInn,0)==WardMaterial::Board);
    if(wardVoxel(town,{35,44},1)==WardMaterial::DarkWood && wardVoxel(town,{35,49},2)==WardMaterial::Air) {
        // Fitted desk and stove each conceal a single solid supporting cell.
        assert(wardVoxel(town,{35,49},1)==WardMaterial::Ash);
        for(auto at:{WardPoint{36,49},WardPoint{39,39},WardPoint{41,40},WardPoint{36,44}})
            for(int z=1;z<=3;++z)assert(wardVoxel(town,at,z)==WardMaterial::Air);
        assert(wardVoxel(town,{40,40},0)==WardMaterial::Board);
    } else {
        assert(wardVoxel(town,{35,49},3)==WardMaterial::Stew);
        assert(wardVoxel(town,{36,44},2)==WardMaterial::Ink);
        assert(wardVoxel(town,{39,39},1)==WardMaterial::Leather);
    }
    assert(wardVoxel(town,wardGate,10)==WardMaterial::DarkWood);
    assert(!wardReserved(town,{15,13}));  // established fountain and basin
    WardPoint bell=wardBell(town);
    assert(wardX(town,bell)/256!=wardX(town,wardInn)/256 ||
           wardY(town,bell)/256!=wardY(town,wardInn)/256);
    for(int u=town.extent+4;u<=bell.u;++u) {
        WardPoint trail{u,wardTrailV(town,u)};
        assert(wardReserved(town,trail));
        for(int z=1;z<=3;++z) assert(wardVoxel(town,trail,z)==WardMaterial::Air);
    }
    assert(wardVoxel(town,bell,16)==WardMaterial::DarkWood);
    if (wardVoxel(town,{bell.u,bell.v+7},0)==WardMaterial::Flagstone) {
        // The model pivots from the headstock. No static casting can obstruct the swing.
        for(int z=1;z<16;++z) assert(wardVoxel(town,bell,z)==WardMaterial::Air);
    } else {
        assert(wardVoxel(town,bell,9)==WardMaterial::Brass);
        assert(wardVoxel(town,bell,14)==WardMaterial::Patina);
    }
    // The left-hand masonry survives above the height of the broken right-hand pier.
    assert(wardVoxel(town,{bell.u,bell.v-4},19)!=WardMaterial::Air);
    assert(wardVoxel(town,{bell.u,bell.v+4},19)==WardMaterial::Air);
}

#include <type_traits>
template<class Column,class=void> struct HasAvenueLamp:std::false_type {};
template<class Column> struct HasAvenueLamp<Column,std::void_t<decltype(avenueLamp(std::declval<const Column&>(),true))>>:std::true_type {};
template<class Column,class=void> struct HasBasinCrossing:std::false_type {};
template<class Column> struct HasBasinCrossing<Column,std::void_t<decltype(Column::basinRun)>>:std::true_type {};
// Both radial shopping streets cross the widened lobe of an actual regional-city canal.
template<class Column> static void checkCityBasinDecks() {
    for(int seed:{2015,2017,763429}) {
        auto town=townPlan(seed,8336512,8387712,704.f);
        for(bool turn:{false,true}) {
            town.turn=turn;
            if constexpr(HasAvenueLamp<Column>::value) {
                for(int bank:{-8,8}) {
                    const WardPoint point{-60,bank};
                    const Column wet=streetAt(town,wardX(town,point),wardY(town,point));
                    assert(wet.channel && !avenueLamp(wet,true) && avenueLamp(wet,false));
                    auto dry=wet;dry.channel=false;assert(avenueLamp(dry,true));
                }
            }
            for(int coast:{-1,1}) {
                int wet=0,open=0;
                const int center=coast<0?0:-town.spacing;
                const int width=coast<0?7:3;
                for(int lane=-width+1;lane<width;++lane) {
                    int prior=terrace(town,center+lane);
                    for(int dist=0;dist<=town.spacing;++dist) {
                        const WardPoint point{coast*dist,center+lane};
                        const Column road=streetAt(town,wardX(town,point),wardY(town,point));
                        assert(road.road);
                        const int grade=road.crossing?bridgeLift(road):terrace(town,point.v);
                        assert(std::abs(grade-prior)<=1);
                        if(road.basinRun>=0)assert(wardFloor(town,130,point)==130+grade);
                        if(road.channel) {
                            assert(road.crossing && road.basinRun>=0);
                            ++wet;if(grade>=4)++open;
                        }
                        prior=grade;
                    }
                }
                assert(wet && open>wet/2);
            }
        }
    }
}

int main()
{
    if constexpr(HasBasinCrossing<StreetColumn>::value)checkCityBasinDecks<StreetColumn>();
    // The same front step and household path remain open in all five roof plans.
    std::set<unsigned long long> silhouettes;
    for(auto form:{Frontage::Longhouse,Frontage::CrossGable,Frontage::Dormer,Frontage::Bakehouse,Frontage::Hayloft}) {
        WardBuilding use=form==Frontage::Hayloft?WardBuilding::Stable:form==Frontage::Bakehouse?WardBuilding::Bakery:WardBuilding::Cottage;
        unsigned long long hash=1469598103934665603ull;
        for(int facing:{-1,1}) {
            WardHouse house{use,0,0,8,6,7,facing};
            for(int x=-2;x<=2;++x) for(int d=0;d<=8;++d) for(int z=1;z<=5;++z)
                assert(frontageVoxel(house,form,{x,d*facing},z)==WardMaterial::Air);
            for(int u=-9;u<=9;++u) for(int v=-7;v<=7;++v) for(int z=1;z<18;++z)
                hash=(hash^static_cast<unsigned>(frontageVoxel(house,form,{u,v},z)))*1099511628211ull;
        }
        silhouettes.insert(hash);
        int solids=0;
        for(int a=-2;a<=2;++a) for(int b=0;b<=3;++b) for(int z=1;z<=4;++z)
            solids+=yardVoxel(form,a,b,z,13)!=WardMaterial::Air;
        assert(solids>=8);
    }
    assert(silhouettes.size()==5);
    for(int seed:{2015,2017,763429}) {
        for(float radius:{470.f,750.f}) {
            TownPlan town=townPlan(seed,8397824,8397824,radius);
            checkWard(town);
            town.turn=!town.turn;
            checkWard(town);
        }
    }
    auto village=townPlan(2015,8397824,8397824,280.f);
    assert(!wardReserved(village,wardInn));
    std::puts("PASS market ward profiles: 12 layout/orientation cases, occupations, doors, protected stock, split bell and zone crossing");
}
