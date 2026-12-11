#pragma once
#include "cube/WollayLands.h"
#include "cube/WardStations.h"
#include <algorithm>

namespace cube {
class World;
class Zone;
namespace wollay {

// U follows the avenue out of Fountain Square. Town orientation is seed-dependent.
struct WardPoint { int u, v; };
constexpr WardPoint wardDepot{98,29}, wardMarket{74,20}, wardStock{69,15}, wardShelter{68,17},
    wardInnDoor{44,37}, wardInn{44,44}, wardSeatA{48,45}, wardSeatB{52,45},
    wardForge{76,45}, wardOven{46,13}, wardHome{19,46}, wardFence{96,37},
    wardGate{106,28}, wardSquare{22,28}, wardPotSide{36,49}, wardTableSide{50,44},
    wardBakerSeat{47,49}, wardSmithSeat{53,49};

// Revision 7: the north row of the ward quarter (cottage, inn, forge, stable) is laid in a
// seeded order along its lane, so no two towns share one arrangement. Each building's slab
// moves whole, with its door, furniture, sign, keeper and routine stations. The map is a
// bijection of the quarter onto itself and the identity everywhere else, so every lookup
// that goes through wardX/wardY follows the building.
constexpr int WardSlabCount=4, WardSlabLow=35, WardSlabHigh=62;
constexpr int wardSlabStart[WardSlabCount+1]={8,30,60,88,112};
inline int wardSlabOf(int u) {
    for(int i=0;i<WardSlabCount;++i) if(u>=wardSlabStart[i] && u<wardSlabStart[i+1]) return i;
    return -1;
}
inline bool wardShuffled(const TownPlan &town) { return organic::active(town); }
// Slab i's position (0..3) in this town's row.
inline int wardSlabSlot(const TownPlan &town,int slab) {
    static const unsigned char orders[24][4]={
        {0,1,2,3},{0,1,3,2},{0,2,1,3},{0,2,3,1},{0,3,1,2},{0,3,2,1},
        {1,0,2,3},{1,0,3,2},{1,2,0,3},{1,2,3,0},{1,3,0,2},{1,3,2,0},
        {2,0,1,3},{2,0,3,1},{2,1,0,3},{2,1,3,0},{2,3,0,1},{2,3,1,0},
        {3,0,1,2},{3,0,2,1},{3,1,0,2},{3,1,2,0},{3,2,0,1},{3,2,1,0}};
    return orders[(town.key>>21)%24u][slab];
}
inline int wardSlabWidth(int slab) { return wardSlabStart[slab+1]-wardSlabStart[slab]; }
inline int wardSlabBegin(const TownPlan &town,int slab) {
    const int slot=wardSlabSlot(town,slab);
    int at=wardSlabStart[0];
    for(int other=0;other<WardSlabCount;++other) if(wardSlabSlot(town,other)<slot) at+=wardSlabWidth(other);
    return at;
}
// 2.2.39 (the player: "the central ward quarter has the same layout in every town"): the south side of
// the lane is laid in slabs too: the bakery, the market canopy and the ward yard (a woodyard in a
// hamlet or village, a well green in a market town or larger: wardYardVoxel). The order is a
// layout family chosen by the town's size: a farming place keeps its bakery by the square, a
// market town opens on its market, a city may open on its green. A town whose south side spans a
// zone boundary keeps the original order, so no generated object of an older town's zones changes
// zone (and saved object slots keep their order).
constexpr int WardSouthCount=3, WardSouthLow=7, WardSouthHigh=23;
constexpr int wardSouthStart[WardSouthCount+1]={37,59,89,103};
enum WardSouthSlab { SouthBakery, SouthMarket, SouthYard };
inline int wardSouthSlabOf(int u) {
    for(int i=0;i<WardSouthCount;++i) if(u>=wardSouthStart[i] && u<wardSouthStart[i+1]) return i;
    return -1;
}
inline int wardSouthWidth(int slab) { return wardSouthStart[slab+1]-wardSouthStart[slab]; }
inline int wardFamily(const TownPlan &town) {
    if(!wardShuffled(town)) return 0;
    // One zone holds the whole south side (plan corners), or the town keeps family 0.
    auto zoneOf=[&](int u,int v){
        const int x=town.cx+(town.turn?v:u),y=town.cy+(town.turn?u:v);
        return (long long)(x>>8)*65536+(y>>8);
    };
    const long long z=zoneOf(wardSouthStart[0],WardSouthLow);
    if(zoneOf(wardSouthStart[WardSouthCount]-1,WardSouthLow)!=z || zoneOf(wardSouthStart[0],WardSouthHigh)!=z ||
       zoneOf(wardSouthStart[WardSouthCount]-1,WardSouthHigh)!=z) return 0;
    const unsigned pick=(town.key>>26)&1u;
    // Families (slab order from the square): 0 bakery-market-yard, 1 bakery-yard-market,
    // 2 market-bakery-yard, 3 market-yard-bakery, 4 yard-bakery-market, 5 yard-market-bakery.
    if(town.size==Village) return int(pick);                     // the bakery by the square
    if(town.size==TradingVillage) return 2+int(pick);            // the market by the square
    return int((town.key>>25)%6u);                               // a city: any of the six
}
inline int wardSouthSlot(const TownPlan &town,int slab) {
    static const unsigned char orders[6][WardSouthCount]={{0,1,2},{0,2,1},{1,0,2},{2,0,1},{1,2,0},{2,1,0}};
    return orders[wardFamily(town)][slab];
}
inline int wardSouthBegin(const TownPlan &town,int slab) {
    const int slot=wardSouthSlot(town,slab);
    int at=wardSouthStart[0];
    for(int other=0;other<WardSouthCount;++other) if(wardSouthSlot(town,other)<slot) at+=wardSouthWidth(other);
    return at;
}
// Ward (as built) -> town plan.
inline WardPoint wardPlan(const TownPlan &town,WardPoint p) {
    if(!wardShuffled(town)) return p;
    if(p.v>=WardSouthLow && p.v<=WardSouthHigh) {
        const int slab=wardSouthSlabOf(p.u);
        if(slab<0) return p;
        return {wardSouthBegin(town,slab)+p.u-wardSouthStart[slab],p.v};
    }
    if(p.v<WardSlabLow || p.v>WardSlabHigh) return p;
    const int slab=wardSlabOf(p.u);
    if(slab<0) return p;
    return {wardSlabBegin(town,slab)+p.u-wardSlabStart[slab],p.v};
}
// Town plan -> ward (inverse of wardPlan).
inline WardPoint wardFromPlan(const TownPlan &town,WardPoint p) {
    if(!wardShuffled(town)) return p;
    if(p.v>=WardSouthLow && p.v<=WardSouthHigh) {
        if(p.u<wardSouthStart[0] || p.u>=wardSouthStart[WardSouthCount]) return p;
        for(int slab=0;slab<WardSouthCount;++slab) {
            const int begin=wardSouthBegin(town,slab);
            if(p.u>=begin && p.u<begin+wardSouthWidth(slab)) return {wardSouthStart[slab]+p.u-begin,p.v};
        }
        return p;
    }
    if(p.v<WardSlabLow || p.v>WardSlabHigh || p.u<wardSlabStart[0] || p.u>=wardSlabStart[WardSlabCount]) return p;
    for(int slab=0;slab<WardSlabCount;++slab) {
        const int begin=wardSlabBegin(town,slab);
        if(p.u>=begin && p.u<begin+wardSlabWidth(slab)) return {wardSlabStart[slab]+p.u-begin,p.v};
    }
    return p;
}
inline int wardX(const TownPlan &town, WardPoint p) { p=wardPlan(town,p); return town.cx + (town.turn ? p.v : p.u); }
inline int wardY(const TownPlan &town, WardPoint p) { p=wardPlan(town,p); return town.cy + (town.turn ? p.u : p.v); }
// World -> town plan (raw, no ward mapping).
inline WardPoint wardLocal(const TownPlan &town, int x, int y)
{
    return town.turn ? WardPoint{y-town.cy,x-town.cx} : WardPoint{x-town.cx,y-town.cy};
}
// World -> ward point as built (the inverse of wardX/wardY).
inline WardPoint wardVirtual(const TownPlan &town, int x, int y) { return wardFromPlan(town,wardLocal(town,x,y)); }
// 2.2.8 (revision 7, the player: "a bell in the middle of the road every time you get to a town"):
// the ward bell hangs in a belfry on the green between the square and the bakery, beside the
// mouth of the ward lane, instead of on a trail 70-90 blocks out past an east gate of its own.
// A hamlet or village has an open timber frame, a market town a stone tower, a city or seat a
// tall campanile (wardBelfryVoxel). The rope (WorldGeneration) hangs under its headstock.
inline bool wardBelfry(const TownPlan &town) { return organic::active(town); }
constexpr WardPoint wardBelfryAt{31,14};
inline int wardBelfryHalf(const TownPlan &town) { return town.size==Village ? 3 : town.size==TradingVillage ? 3 : 4; }
inline WardPoint wardBell(const TownPlan &town)
{
    if (wardBelfry(town)) return wardBelfryAt;
    return {town.extent + 62 + int((town.key >> 12) % 19), 8 + int((town.key >> 20) % 7)};
}
inline bool wardBetween(int value,int low,int high) { return value >= low && value <= high; }
// The fixed smithy backs onto the seeded side street in the smaller wards.
// Travelers can follow this passage along its eaves to the public forge door.
inline bool hasSmithyPassage(const TownPlan &town)
{
    // Revision 7: the forge moves along its row, so its old back passage does not follow it.
    return town.compact && town.spacing>=67 && town.spacing<=85 && !organic::active(town);
}
inline bool smithyPassage(const TownPlan &town,WardPoint p)
{
    if(!hasSmithyPassage(town))return false;
    const bool rear=wardBetween(p.v,60,62) && wardBetween(p.u,61,town.spacing+2);
    const bool flank=wardBetween(p.u,60,64) && wardBetween(p.v,28,62);
    const bool door=wardBetween(p.v,32,36) && wardBetween(p.u,60,78);
    return rear || flank || door;
}

inline bool wardQuarter(WardPoint p)
{
    // Leave the old fountain and its basin intact.
    return (wardBetween(p.u,8,111) && wardBetween(p.v,7,58) && (p.u>24 || p.v>22))
        || (wardBetween(p.u,103,111) && wardBetween(p.v,0,7))
        || (wardBetween(p.u,0,8) && wardBetween(p.v,25,31));
}
inline bool wardQuarter(const TownPlan &town,WardPoint p) {
    return wardQuarter(p) || (organic::active(town) && p.u>=30 && p.u<=58 && p.v>=59 && p.v<=62);
}
inline int wardTrailV(const TownPlan &town,int u)
{
    const auto bell=wardBell(town);
    const int t=u-town.extent-4;
    if (t<0) return 0;
    if (u>=bell.u) return bell.v;
    return t*bell.v/(bell.u-town.extent-4);
}
inline bool wardApproach(const TownPlan &town,WardPoint p)
{
    if (wardBelfry(town)) return false; // revision 7: no bell trail; the belfry is in the ward
    auto bell=wardBell(town);
    return (p.u>town.extent+3 && p.u<=bell.u && magnitude(p.v-wardTrailV(town,p.u))<=2)
        || (magnitude(p.u-bell.u)<=8 && magnitude(p.v-bell.v)<=7);
}
inline bool wardReserved(const TownPlan &town,WardPoint p)
{
    return (town.compact || town.size!=Village) && (wardQuarter(town,p) || wardApproach(town,p) || tradingYard(town,p.u,p.v));
}
inline int wardFloor(const TownPlan &town,int recordBaseZ,WardPoint p)
{
    const int run=cityBasinRun(town,p.u,p.v);
    if(run>=0)return townPublicFloor(town,recordBaseZ)+cityBasinLift(town,p.v,run);
    if (organic::active(town) && wardQuarter(town,p)) {
        // Revision 7: the lane follows the hillside along its length; each building stands
        // level on its own slab, up to two steps above or below the lane, reached by two
        // ramped rows of doorstep.
        const int floor=townPublicFloor(town,recordBaseZ);
        const WardPoint at=wardPlan(town,p);
        const int lane=terraceAt(town,at.u,28);
        if (p.v>=25 && p.v<=32) return floor+lane;
        const bool north=p.v>=33;
        int centreU=p.u<58 ? 33 : 84;
        if (north) {
            const int slab=wardSlabOf(p.u);
            centreU=slab>=0 ? wardSlabBegin(town,slab)+wardSlabWidth(slab)/2 : at.u;
        }
        const int laneAtCentre=terraceAt(town,centreU,28);
        int level=std::clamp(terraceAt(town,centreU,north?47:14),laneAtCentre-2,laneAtCentre+2);
        const int ramp=p.v==33||p.v==24 ? 1 : p.v==34||p.v==23 ? 2 : 3;
        if (ramp<3) level=std::clamp(level,lane-ramp,lane+ramp);
        return floor+level;
    }
    int v=p.v;
    if (wardQuarter(p)) {
        // A level street supports all interiors; shallow transitions meet the older avenues.
        v=28;
        if (p.u<12 || p.v<10) v=p.v;
        if (p.u>=103 && p.v<25) v=p.v;
    } else if (wardApproach(town,p)) v=0;
    // Revision 7: the bell trail and yard follow the town ground as well (settlementBlend holds
    // the country flush with them), so the bell frame and its rope stand on the real surface.
    if (organic::active(town))
    {
        const WardPoint bell=wardBell(town);
        const bool yard=!wardBelfry(town) && magnitude(p.u-bell.u)<=8 && magnitude(p.v-bell.v)<=7; // one floor under the frame
        return (recordBaseZ<10 ? 10 : recordBaseZ) + (yard ? terraceAt(town,bell.u,bell.v) : terraceAt(town,p.u,p.v));
    }
    return (recordBaseZ<10 ? 10 : recordBaseZ) + terrace(town,v);
}

enum class WardBuilding { Inn, Forge, Bakery, Cottage, Stable };
// shop is a settlement::Shop for a tiered household counter (-1 otherwise); lowEaves is the
// ground storey's wall height of a two-storey house (0 for one storey, eaves then holds the
// upper wall plate).
// across (revision 7): the house is built in its own frame (front along +-v) and laid with
// that frame transposed about its centre, so it faces +-u. houseSpot maps a point of the
// house's frame onto the town plan; objects in it turn as if the town's turn were flipped.
// board: revision 7 trading bakery/stable (TradeFronts.h home boards), else -1.
struct WardHouse { WardBuilding kind; int u,v,halfU,halfV,eaves,front; int shop=-1,lowEaves=0; bool across=false; int board=-1; };
inline WardPoint houseSpot(const WardHouse &h,WardPoint p) {
    return h.across ? WardPoint{h.u+(p.v-h.v),h.v+(p.u-h.u)} : p;
}
inline bool houseTurned(const TownPlan &town,const WardHouse &h) { return town.turn!=h.across; }
// An occupied house keeps its original address. A real rear door opens only
// onto a generated, connected lane within its own street block.
inline YardLane backOfHouse(const TownPlan &p,const WardHouse &h) {
    if(!p.houseLanes || organic::active(p))return {};
    const int sideRow=streetBay(h.v-h.front*(h.halfV+2),p.spacing);
    auto lane=householdLane(p,h.u,sideRow);
    if(!lane.open)return {};
    const int c=lane.center(h.u);
    const int distance=(h.v-c)*h.front;
    if(distance<h.halfV+3 || distance>p.spacing/2 || townPublicPlot(h.u,c) ||
       tradingYard(p,h.u,c) || civicHallPlot(p,h.u,c))return {};
    // Revision 6 valley terraces: a rear door opens only where its path can reach the lane
    // in single steps.
    if(p.compact && p.revision>=6 && magnitude(terrace(p,h.v)-terrace(p,c))>distance-h.halfV-4)return {};
    return lane;
}

// Revision 6 wards differ by tier: a hamlet has no forge (its plot is a fenced garden and the
// smith does not live there). The tier test (settlement::tierOf) is inlined here to keep this
// header free of SettlementTier.h.
inline bool hamletWard(const TownPlan &t) {
    return t.compact && t.revision>=6 && t.size==Village && (t.key>>9)%5<2;
}
inline bool wardStands(const TownPlan &t,const WardHouse &h) {
    return !(h.kind==WardBuilding::Forge && hamletWard(t));
}
inline bool inForgePlot(WardPoint p) {
    return magnitude(p.u-76)<=10 && magnitude(p.v-47)<=11;
}
constexpr WardHouse wardHouses[] = {
    {WardBuilding::Inn,44,47,12,10,9,-1},
    {WardBuilding::Forge,76,47,9,10,8,-1},
    {WardBuilding::Bakery,46,13,8,6,7,1},
    {WardBuilding::Cottage,19,47,7,8,7,-1},
    {WardBuilding::Stable,98,47,7,8,6,-1}
};

inline const WardHouse (&wardBuildings(const TownPlan &town))[5] {
    // The inn keeps its front door at (44,37). Its rear wing and eaves fit inside
    // the original thirty-wide shuffled slab, including when it sits at a zone edge.
    static constexpr WardHouse larger[]={{WardBuilding::Inn,44,49,13,12,9,-1},
        wardHouses[1],wardHouses[2],wardHouses[3],wardHouses[4]};
    return organic::active(town)?larger:wardHouses;
}

constexpr int WardBellRope=0x57425250;
constexpr int WardBellPeal=0x5742;

enum class WardMaterial {
    Air, Road, Soil, Flagstone, Board, Wood, DarkWood, Plaster, Stone, Roof, TileEdge,
    Chimney, Ember, Ash, Canvas, CanvasLight, Bronze, Patina, Brass, Paper, Ink, Leather, Stew, Limestone, WeatheredStone, IronBand,
    // Revision 7 trade fronts (TradeFronts.h).
    GlassRed, GlassBlue, GlassGreen, GlassAmber, Hay, Thatch, ThatchEdge, Herb, HerbDry, Cloth1, Cloth2, Cloth3,
    Log, LogEnd, Soot, Pumpkin, Ashlar
};

// Relative height zero is the floor. These profiles are sampled only on assigned columns.
inline WardMaterial wardHouseVoxel(const WardHouse &h,WardPoint p,int z)
{
    using M=WardMaterial;
    int x=p.u-h.u, y=p.v-h.v, ax=magnitude(x), ay=magnitude(y);
    if (ax>h.halfU+1 || ay>h.halfV+1) return M::Air;
    int roof=h.eaves+1+(h.halfV+1-ay)/2;
    bool hearth=h.kind==WardBuilding::Inn || h.kind==WardBuilding::Bakery || h.kind==WardBuilding::Forge;
    int hearthX=h.halfU-3, hearthY=-h.front*(h.halfV-2);
    if (hearth && magnitude(x-hearthX)<=1 && magnitude(y-hearthY)<=1 && z<=roof+4 && z>0) {
        if (z>roof && x==hearthX && y==hearthY) return M::Air;
        if (z<=2 && y==hearthY+h.front) return z==1 ? M::Ember : M::Ash;
        return M::Chimney;
    }
    if (z==roof) return (ay==h.halfV+1 || (ay==0 && h.kind==WardBuilding::Inn)) ? M::TileEdge : M::Roof;
    if (ax>h.halfU || ay>h.halfV) return M::Air;
    if (z==0) return h.kind==WardBuilding::Forge ? M::Flagstone : M::Board;
    if (z>=roof || (ax!=h.halfU && ay!=h.halfV)) return M::Air;
    if (z>h.eaves && ax!=h.halfU) return M::Air;
    bool front=y==h.front*h.halfV;
    if (front && ax<=2 && z<=5) return M::Air;
    if (h.kind==WardBuilding::Forge && front && ax<=5 && z<=5) return M::Air;
    int along=ax==h.halfU ? y : x;
    int span=ax==h.halfU ? h.halfV : h.halfU;
    if (z>=3 && z<=5 && magnitude(magnitude(along)-span/2)<=1) return M::Air;
    if (z==1) return M::Stone;
    if (ax==h.halfU && ay==h.halfV) return M::DarkWood;
    if (z==h.eaves || z==6 || along==0 || (z>=2 && z<=5 && magnitude(along)==span-z+1)) return M::Wood;
    return h.kind==WardBuilding::Stable ? M::Board : M::Plaster;
}
// The revision-7 belfry (see wardBelfry), du/dv from its centre, z from its floor (0..36).
// Every form keeps the bell's own clearance (the casting hangs 15 blocks from a headstock at
// z16, the rope at the centre column) and is entered from the ward lane side (+v) and from
// the square (-u).
inline bool wardInBelfry(const TownPlan &town,WardPoint p)
{
    return wardBelfry(town) && magnitude(p.u-wardBelfryAt.u)<=5 && magnitude(p.v-wardBelfryAt.v)<=5;
}
inline WardMaterial wardBelfryVoxel(const TownPlan &town,int du,int dv,int z)
{
    using M=WardMaterial;
    const int au=magnitude(du),av=magnitude(dv),r=(std::max)(au,av);
    if (r>5 || z<0) return M::Air;
    if (z==0) return r<=4 ? M::Flagstone : M::Road;
    if (town.size==Village) {
        // A village green's open timber frame: four posts on stone footings, braced, carrying
        // the headstock and a small shingled gable roof over the bell.
        const bool post=au==2 && av==4;
        if (post && z<=2) return z==1 ? M::WeatheredStone : M::Stone;
        if (post && z<=17) return M::DarkWood;
        if (av==4 && au<=1 && (z==13+au || z==17)) return au==1 && z==14 ? M::DarkWood : M::Wood; // braces and plate
        if (au==2 && av==3 && z==15) return M::DarkWood;
        if (z==16 && au<=1 && av<=4) return av==3 ? M::IronBand : M::DarkWood;
        if (z==3 && au==2 && av==4) return M::DarkWood;
        const int roof=18+(4-(std::min)(au,3))/2;
        if (au<=3 && av<=5) {
            if (z==roof) return au==0 || au==3 || av==5 ? M::TileEdge : M::Roof;
            if (av==4 && z>17 && z<roof) return M::Board;  // gable boarding
        }
        // A plank bench on two stones for whoever waits for the peal.
        if (du==-4 && av<=1 && z==1) return av==1 ? M::Stone : M::Board;
        return M::Air;
    }
    // A stone tower (market town) or a tall campanile (city or seat), walls on the 9x9 ring.
    const bool city=town.size!=TradingVillage;
    const int top=city ? 25 : 17;            // wall head
    const bool wall=r==4;
    if (r==5) {
        // The campanile's cornice juts out one block under its spire.
        if (city && z==top) return M::Limestone;
        return M::Air;
    }
    const int along=au==4 ? av : au;       // position along the face
    const bool corner=au==4 && av==4;
    if (z<=top && wall) {
        if (z==1) return M::Stone;
        // Doors toward the lane (+v) and the square (-u), round-headed.
        const bool door=(dv==4 || du==-4) && along<=1;
        if (door && (z<=4 || (z==5 && along==0))) return M::Air;
        if (door && z<=6) return M::Limestone;
        if (corner) return (z&1) || city ? M::Limestone : M::Stone;
        // String courses and the bell chamber's sill and lintel.
        if (z==10 || z==16 || (city && (z==6 || z==17 || z==24))) return M::Limestone;
        // The bell chamber: wide openings on all four faces, arched at the top.
        if (z>=11 && z<=15 && (along<=1 || (along==2 && z<=14))) return M::Air;
        // A campanile's upper lantern stage, and slit lights up the stair.
        if (city && z>=19 && z<=22 && along<=1) return M::Air;
        if (z>=7 && z<=8 && along==0 && !(dv==4 || du==-4)) return M::Air;
        return ((du*7+dv*3+z*5)&7)==0 ? M::WeatheredStone : M::Stone;
    }
    if (z<=top) {
        // Inside: the open shaft, the headstock over the rope and a boarded floor above it.
        if (z==16 && au<=1) return av==3 ? M::IronBand : M::DarkWood;
        if (z==17 && city && !(au<=1 && av<=1)) return M::Board;
        return M::Air;
    }
    // The roof: a stone-and-tile pyramid (town) or a tall spire (city), with a brass finial.
    const int base=top+1, pitch=city ? 2 : 1;
    const int level=base+(4-r)*pitch;
    if (r==0 && z==level+1) return M::Brass;
    if (z<=level && z>level-pitch-1) return au==av || r==4 ? M::TileEdge : M::Roof;
    return M::Air;
}
// 2.2.39: the ward yard (WardSouthSlab SouthYard, u 89..102, v 7..23 as built). A hamlet or village
// works it as a woodyard: a log stack under a thatched lean-to, a chopping stump with split wood
// beside it and a sawhorse with a log across it; its coopers work there by day (HouseholdWalk,
// wardYardStand). A market town or larger keeps a green with a roofed well and benches. The stable's
// doorstep path (u 96..100) runs through either. Revision 7 only.
inline bool wardWoodyard(const TownPlan &town) { return town.size==Village; }
inline bool inWardYard(WardPoint p) { return p.u>=89 && p.u<=102 && p.v>=7 && p.v<=23; }
// Where a woodyard hand stands (facing -v toward the stump, the sawhorse or the log stack).
inline WardPoint wardYardStand(int i) {
    static constexpr WardPoint stands[]={{93,20},{99,17},{95,13}};
    return stands[(i%3+3)%3];
}
inline bool wardYardVoxel(const TownPlan &town,WardPoint p,int z,WardMaterial &out)
{
    using M=WardMaterial;
    if(!wardShuffled(town) || !inWardYard(p)) return false;
    const int u=p.u,v=p.v;
    const bool path=u>=96 && u<=100 && v>=18;
    if(wardWoodyard(town)) {
        if(z==0) {
            const bool chips=magnitude(u-93)<=2 && magnitude(v-18)<=2 && ((u*5+v*3)%4)!=0;
            out=path?M::Road:chips?M::Ash:M::Soil;
            return true;
        }
        // Log stack along the back, three courses, its round ends showing at both ends.
        if(v>=9 && v<=10 && u>=90 && u<=101 && (z<=2 || (z==3 && u>=93 && u<=98)))
            { out=(u==90 || u==101 || (z==3 && (u==93 || u==98)))?M::LogEnd:M::Log; return true; }
        // Lean-to over the stack on two posts, falling to the front.
        if((u==89 || u==102) && v==12 && z<=4) { out=M::DarkWood; return true; }
        if(u>=89 && u<=102 && v>=8 && v<=12 && z==(v<=9?6:5)) { out=v==12?M::ThatchEdge:M::Thatch; return true; }
        if(u>=89 && u<=102 && v==8 && z<=5) { out=(u+z)%3==0?M::DarkWood:M::Board; return true; } // back boarding
        // The chopping stump and the split wood heaped beside it.
        if(u==93 && v==18 && z==1) { out=M::LogEnd; return true; }
        if(z==1 && v==17 && (u==90 || u==91)) { out=u==90?M::Wood:M::Board; return true; }
        if(z==2 && v==17 && u==90) { out=M::Board; return true; }
        // The sawhorse with a log across it.
        if(v==15 && (u==98 || u==100) && z==1) { out=M::DarkWood; return true; }
        if(v==15 && u>=98 && u<=100 && z==2) { out=M::Wood; return true; }
        if(v==15 && u>=97 && u<=101 && z==3) { out=u==97 || u==101?M::LogEnd:M::Log; return true; }
        out=M::Air; return true;
    }
    if(z==0) { out=path?M::Road:(magnitude(u-95)<=3 && magnitude(v-15)<=3)?M::Flagstone:M::Soil; return true; }
    // A roofed well: a stone curb round the shaft, two posts, a beam with the bucket under it.
    const int au=magnitude(u-95),av=magnitude(v-15);
    if(au<=1 && av<=1) {
        if(au==0 && av==0) { out=z==4?M::IronBand:z==5?M::Wood:z==6?M::Roof:M::Air; return true; }
        if(z==1) { out=M::Stone; return true; }
        if(z==2) { out=M::Limestone; return true; }
    }
    if(av==0 && au==2 && z<=4) { out=M::DarkWood; return true; }
    if(av==0 && au<=2 && z==5) { out=M::Wood; return true; }
    if(au<=3 && av<=1 && z==6) { out=av==1?M::TileEdge:M::Roof; return true; }
    // Benches either side of the green and a kerbed herb bed in its corner.
    if(z==1 && v==20 && u>=90 && u<=92) { out=M::Board; return true; }
    if(z==1 && v==10 && u>=99 && u<=101) { out=M::Board; return true; }
    if(magnitude(u-90)<=1 && magnitude(v-10)<=1 && z==1) { out=u==90 && v==10?M::Herb:M::Stone; return true; }
    out=M::Air; return true;
}
inline WardMaterial wardVoxel(const TownPlan &town,WardPoint p,int z)
{
    using M=WardMaterial;
    if (!wardReserved(town,p)) return M::Air;
    {
        WardMaterial yard;
        if(wardYardVoxel(town,p,z,yard)) return yard;
    }
    if (wardInBelfry(town,p)) return wardBelfryVoxel(town,p.u-wardBelfryAt.u,p.v-wardBelfryAt.v,z);
    if (wardApproach(town,p)) {
        const WardPoint bell=wardBell(town);
        int u=p.u-bell.u,v=p.v-bell.v,au=magnitude(u),av=magnitude(v);
        const int side=magnitude(av-5);
        if (z==0) return au<=6 && av<=7 ? M::Flagstone : M::Soil;
        // The center stays open. Unequal stone stumps carry an oak headstock with two iron straps.
        const int crown=(v<0?20:17)+(u==-1?2:u==0?1:0);
        bool foot=side<=2 && au<=3 && (side<2 || au<3);
        if (foot && z<=2) return z==2 ? M::Limestone : M::WeatheredStone;
        if (au==3 && side==0 && z<=6) return z==6 ? M::Limestone : M::Stone;
        if (side<=1 && au<=2 && z<=crown) {
            if (z>=crown-2 && ((u==2 && av>=5) || (u==-2 && av<=4))) return M::Air;
            if (z==4 || z==15) return M::Limestone;
            if (z==16 && av==4) return M::IronBand;
            const unsigned stone=landHash(town.key,(u+3+(z/3%2)*2)/3,(v+8)*5+z/3);
            return stone%6==0 ? M::WeatheredStone : M::Stone;
        }
        if (z==16 && au<=1 && av<=4) return av==3 ? M::IronBand : M::DarkWood;
        if (z==15 && au==0 && av>=2 && av<=3) return M::Wood;
        // A fallen coping and a block of footing sit outside the walking line.
        if (u>=4 && u<=6 && v>=3 && v<=4 && z<=2 && (u<6 || z==1))
            return z==2 ? M::Limestone : M::WeatheredStone;
        return M::Air;
    }

    if (z==0 && wardBetween(p.u,53,55) && wardBetween(p.v,51,54)) return M::Flagstone;
    // A solid core sits inside the reading desk and the stone stove.
    // The keeper can stand beside the pot, and both boots clear the public doorway.
    if (z==1 && p.u==35 && p.v==44) return M::DarkWood;
    if (z==1 && p.u==35 && p.v==49) return M::Ash;
    const bool noForge=hamletWard(town);
    if ((p.u==49 || (p.u==81 && !noForge)) && p.v==36 && z==6) return M::DarkWood; // wall bracket for hanging trade sign

    if (p.v==38 && p.u>=89 && p.u<=94 && (z==2 || (z==1 && p.u%3==0))) return M::Wood;
    for (const auto &h:wardBuildings(town)) {
        if (magnitude(p.u-h.u)<=h.halfU+1 && magnitude(p.v-h.v)<=h.halfV+1) {
            if (wardStands(town,h)) return wardHouseVoxel(h,p,z);
            // The hamlet's garden: a split-rail fence with a gate toward the lane, dug rows.
            const int ax=magnitude(p.u-h.u),ay=magnitude(p.v-h.v);
            const bool rail=ax==h.halfU+1 || ay==h.halfV+1, gate=p.v<h.v && ax<=2;
            if (z==0) return rail || (p.u-h.u)%3 ? M::Soil : M::Ash;
            if (rail && !gate && (z==1 || (z==2 && (p.u+p.v)%3==0))) return M::Wood;
            return M::Air;
        }
    }
    if (wardBetween(p.u,62,86) && wardBetween(p.v,8,21)) {
        bool posts=(p.u==63 || p.u==85) && (p.v==9 || p.v==20);
        int canopy=6+(21-p.v)/4;
        if (z==canopy) return (p.u/3)%2 ? M::Canvas : M::CanvasLight;
        if (p.v==21 && z==canopy-1 && (p.u%3)!=0) return M::Canvas;
        if (posts && z>0 && z<canopy) return M::Wood;
        if (p.v==9 && z==3) return M::Wood;
        if (z==0) return M::Board;
    }
    if (magnitude(p.u-wardGate.u)<=1 && magnitude(p.v-wardGate.v)<=6) {
        int av=magnitude(p.v-wardGate.v);
        if (z>0 && ((av>=5 && z<=10) || (z>=8 && z<=10 && av>=3) || z==10))
            return (z==10 || av<5) ? M::DarkWood : M::Stone;
        if (z==11) return M::Roof;
    }
    if (z!=0) return M::Air;
    bool lane=wardBetween(p.v,24,organic::active(town)?34:32) || (p.u>=103 && p.u<=111 && p.v<=32);
    bool doorstep=wardBetween(p.v,18,40) && (magnitude(p.u-19)<=2 || magnitude(p.u-44)<=3 ||
        magnitude(p.u-76)<=3 || magnitude(p.u-98)<=2);
    return lane || doorstep ? M::Road : M::Soil;
}

} }
