#pragma once
#include "cube/WollayCrown.h"
#include "cube/PilgrimBuildings.h"
#include "cube/PilgrimStroke.h"
#include "cube/PilgrimFreight.h"
#include "cube/PilgrimAccord.h"
#include "cube/PilgrimMasonry.h"
#include "cube/PilgrimHours.h"
#include "cube/CourtWorks.h"
#include "cube/PilgrimYardWalk.h"
#include <cstdint>
#include <cmath>
#include <array>
#include <algorithm>
#include <string>
#include <set>
#include <utility>

namespace cube {
class Creature; struct Spawn; struct Item; struct Interaction; struct ServerUpdates;
namespace wollay {
constexpr int PortResidentTag=0x50570000;
constexpr int TendingPortOven=1<<20;
inline bool portResident(int tag) {return (tag&0xffff0000)==PortResidentTag;}
constexpr int PilgrimTag=0x50470000, RoadOfficeTag=0x50480000;
enum Pilgrim { GlassTrader=1, WagonHost, RivalBlade, RivalMedic, LostDriver, Bandit, WestBuilder, EastBuilder, FreightHorse };
enum Office { Council=1, Supply, CargoCache, Wayhouse };
constexpr int BrokenAxleDisplay=0x42574101, SpilledFreightDisplay=0x42574102;
enum WreckState { WreckOnRoad=0, CartMoved=1, OldSkid=2, CargoTaken=4, FreightSigned=8 };
inline bool wreckFitting(int tag) { return tag==BrokenAxleDisplay || tag==SpilledFreightDisplay; }
enum Deed { Rescue=1, Distant=2, Safe=4, Plans=8, Charter=16 };
#define NOVA_PILGRIM_RIVAL_FATES 1
enum RivalFate { Seeking, Corrupted, Rescued, Recruited, RecruitedAfterFall };
inline bool eddaFell(int fate){return fate==Corrupted || fate==RecruitedAfterFall;}
inline bool pellJoined(int fate){return fate==Recruited || fate==RecruitedAfterFall;}
inline int acceptRivalSupper(int fate) {
    if(fate==Corrupted)return RecruitedAfterFall;
    if(fate==Rescued)return Recruited;
    return fate;
}
struct RoadTown { int stage=0,deeds=0; int64_t due=0; };
struct RoadMemoryV1 {
    int format=0x50470101,rescued=0,safe=0,rival=Seeking;
    RoadTown town[2]{};
    int64_t firstWreck=-1,lastRouteStop=-1,lastQuarry[2]={-1,-1},lastSalvage=-1,cleared=-1;
    int stock=0,news=0,visits=0;
    unsigned lastVisitor[9]{},recruiter=0;
};
struct RoadMemoryV2 : RoadMemoryV1 { std::array<unsigned char,16> recruiterSeal{}; };
struct RoadMemoryV3 : RoadMemoryV2 {
    int64_t routeSince=-1,rescuedAt=-1,witnessedStop[2]={-1,-1};
    int64_t deedDate[2][5]={{-1,-1,-1,-1,-1},{-1,-1,-1,-1,-1}};
    int64_t lastBuild[2]={-1,-1},charterCourt[2]={-1,-1};
};
struct RoadMemoryV4 : RoadMemoryV3 {
    int64_t worksSince=-1,alliedSince=-1;
    yard::Works works[2]{};
};
struct RoadMemory : RoadMemoryV4 {
    int64_t convoyUnloaded = -1;
    int convoyBottles = 0;
    int driverAlreadyHome = 0;
};
#define NOVA_RESCUED_CONVOY 1
constexpr int ConvoyMinutes = 67;
constexpr int ConvoyHandling=0x43560000, ConvoyWorkMs=2200;
inline bool convoyReleased(const RoadMemory &s) {
    return s.rescued && s.safe && s.rescuedAt >= 0 && s.cleared >= 0;
}
inline int64_t convoyDeparture(const RoadMemory &s) { return (std::max)(s.rescuedAt,s.cleared); }
inline int wreckState(const RoadMemory &s,int64_t minute) {
    const int ground=convoyReleased(s)?(minute>=convoyDeparture(s)+1440?OldSkid:CartMoved):WreckOnRoad;
    return ground|(s.lastSalvage>=0?CargoTaken:0)|(s.safe?FreightSigned:0);
}
inline WardPoint convoyRoute(const RoadMemory &s,int64_t minute,bool horse) {
    // Elapsed game minutes along the existing wreck lane, royal road, court
    // entrance and unloading apron. A loaded actor walks between these points.
    struct Turn { int when,u,v; };
    static constexpr Turn route[]={{0,499,9},{3,499,9},{5,493,6},{58,0,6},{64,0,34},{67,4,34}};
    if (s.convoyUnloaded >= 0 || s.driverAlreadyHome) return horse ? WardPoint{8,31} : WardPoint{4,34};
    if (!convoyReleased(s)) return {499,9};
    const auto at=(std::max)(int64_t(0),(std::min)(int64_t(ConvoyMinutes),minute-convoyDeparture(s)));
    for (size_t i=1; i<sizeof(route)/sizeof(route[0]); ++i) {
        const auto &a=route[i-1], &b=route[i];
        if (at>b.when) continue;
        const int dt=int(at)-a.when, span=b.when-a.when;
        const int u=a.u+(b.u-a.u)*dt/span, v=a.v+(b.v-a.v)*dt/span;
        return {u+(horse?4:0),v-(horse?(v>20?3:1):0)};
    }
    return {4,34};
}
inline bool unloadRescuedConvoy(RoadMemory &s,int64_t minute) {
    if (s.convoyUnloaded>=0 || !convoyReleased(s) || minute-convoyDeparture(s)<ConvoyMinutes) return false;
    s.convoyUnloaded=minute;
    s.convoyBottles=s.driverAlreadyHome?0:3;
    return true;
}

struct RoadWorld {
    crownentry::Lane gatehouse[4][2]{};
    bool gateLoaded=false,gateDirty=false,gateReadOnly=false;
    unsigned long long gateRetryAt=0;
    RoadMemory memory;
    // Game minute a traveler first met Edda or Pell (own record; -1 never met).
    int64_t rivalMet=-1;
    std::array<unsigned,2> handwork{};
    bool loaded=false;
    int64_t checked=-1;
    std::set<std::pair<int,int>> renderChunks;
};
inline unsigned pilgrimVisitor(const char *name)
{
    unsigned hash=2166136261u;
    for (int i=0;i<16 && name[i];++i) hash=(hash^static_cast<unsigned char>(name[i]))*16777619u;
    return hash?hash:1;
}
inline bool pilgrim(int tag) { return (tag&0xffff0000)==PilgrimTag; }
inline bool roadOffice(int tag) { return (tag&0xffff0000)==RoadOfficeTag; }
inline int64_t roadMinute(int day,int time) { return int64_t(day)*1440+time/60000; }
inline int siteU(const CrownPlan &p,int i) { return -p.span+288+1024*i; }
inline WardPoint townPos(const CrownPlan &p,int i,int x,int y) { return crownWorld(p,siteU(p,i)+x,40+y); }
inline const wchar_t *courtPlace(int site){return site==0?L"Alder Fold":L"Glass Reach";}
inline const wchar_t *courtRank(int stage) {
    static constexpr const wchar_t *names[]={L"Wagon camp",L"Hamlet",L"Trading village",L"Fortified town",L"Castle city",L"Regional seat"};
    return stage>=0 && stage<=5?names[stage]:L"";
}

// The oldest three office positions and the outer gate share this building terrace.
// In any of the four legacy orientations the whole ward fits its council's owning zone.
constexpr int PortWest=-25,PortEast=75,PortFront=-17,PortBack=68;
inline int portDistance(int x,int y)
{
    return (std::max)({0,PortWest-x,x-PortEast,PortFront-y,y-PortBack});
}
inline int pilgrimEdge(const CrownPlan &p,WardPoint q)
{
    const int x=q.u-siteU(p,0);
    int edge=(std::min)(portDistance(x,q.v-40),portDistance(x-1024,q.v-40));
    // From the Crown track through both unloading yards, including the wreck's culvert.
    const int lane=(std::max)({0,-x,x-1024,-q.v-3,q.v-9});
    const int wreck=(std::max)({0,467-x,x-578,3-q.v,q.v-40});
    return (std::min)({edge,lane,wreck});
}
inline int pilgrimFloor(const CrownPlan &p,int x,int y)
{
    auto q=crownLocal(p,x,y);
    const int site=q.u-siteU(p,0)>512;
    const int d=portDistance(q.u-siteU(p,site),q.v-40);
    const int oldGrade=crownGrade(p,x,y);
    if(d>=224)return oldGrade;
    const auto o=townPos(p,site,0,0);
    const int terrace=crownGrade(p,o.u,o.v);
    return std::clamp(oldGrade,terrace-d/4,terrace+d/4);
}
constexpr int PilgrimCatchment=448;
inline std::pair<float,float> pilgrimSurveyLimits(const CrownPlan &p,int x,int y)
{
    const auto q=crownLocal(p,x,y);
    const int west=siteU(p,0),east=siteU(p,1);
    float bottom=-1000000.f,top=1000000.f;
    // Project onto the finished courts and lane first. Their surveyed grade is constant
    // while climbing away from that edge, even when an underlying map grid changes height.
    auto fit=[&](int left,int right,int front,int back) {
        const int u=std::clamp(q.u,left,right),v=std::clamp(q.v,front,back);
        if(largest(magnitude(q.u-u),magnitude(q.v-v))>=PilgrimCatchment)return;
        // Patch 746: the land climbs away from a court by the straight distance to it, so the slope
        // turns its corners in a curve. Measured square, as it was, the ground round a terrace stood
        // in square rings with mitred corners wherever the country lay much above or below it.
        const float du=float(q.u-u),dv=float(q.v-v),distance=std::sqrt(du*du+dv*dv);
        const auto at=crownWorld(p,u,v);
        const float floor=float(pilgrimFloor(p,at.u,at.v));
        bottom=(std::max)(bottom,floor-distance*.25f);
        top=(std::min)(top,floor+distance*.25f);
    };
    fit(west+PortWest,west+PortEast,40+PortFront,40+PortBack);
    fit(east+PortWest,east+PortEast,40+PortFront,40+PortBack);
    fit(west,east,-3,9);
    fit(west+467,west+578,3,40);
    return {bottom,top};
}
inline float pilgrimApproach(const CrownPlan &p,int x,int y,int edge,float terrain)
{
    if (edge>=PilgrimCatchment) return terrain;
    if(!edge)return float(pilgrimFloor(p,x,y));
    const auto [bottom,top]=pilgrimSurveyLimits(p,x,y);
    const float fitted=bottom>top?(top+bottom)*.5f:std::clamp(terrain,bottom,top);
    const float t=std::clamp((edge-320.f)/128.f,0.f,1.f);
    return fitted+(terrain-fitted)*(t*t*(3.f-2.f*t));
}
inline bool pilgrimYard(const CrownPlan &p,int x,int y)
{
    auto q=crownLocal(p,x,y);
    // Include the native roaming group's aggro reach and the first few steps out of the gate.
    return (std::min)(portDistance(q.u-siteU(p,0),q.v-40),portDistance(q.u-siteU(p,1),q.v-40))<=30;
}
inline bool validRoadMemory(const RoadMemory &s)
{
    if (s.format!=0x50470101 || s.stock<0 || s.stock>8 || s.rival<Seeking || s.rival>RecruitedAfterFall ||
        (s.safe!=0 && s.safe!=1) || (s.rescued!=0 && s.rescued!=1)) return false;
    for (const auto &t:s.town) if (t.stage<0 || t.stage>5 || (t.deeds&~31) || t.due<0) return false;
    constexpr int64_t finalMinute=(int64_t(2147483647)+1)*1440;
    auto validDate=[&](int64_t date){return date>=-1 && date<=finalMinute;};
    if (!validDate(s.cleared) || !validDate(s.convoyUnloaded) || s.convoyBottles<0 || s.convoyBottles>3 ||
        (s.driverAlreadyHome!=0 && s.driverAlreadyHome!=1) || (s.driverAlreadyHome && !s.rescued) ||
        (s.convoyUnloaded<0 && s.convoyBottles) || (s.convoyUnloaded>=0 && (!s.safe || !s.rescued))) return false;
    if(!validDate(s.routeSince) || !validDate(s.rescuedAt) ||
       !validDate(s.worksSince) || !validDate(s.alliedSince))return false;
    for(int site:{0,1}) {
        if(!validDate(s.lastBuild[site]) || !validDate(s.charterCourt[site]) || !validDate(s.witnessedStop[site]) || s.town[site].due>finalMinute+32)return false;
        for(auto date:s.deedDate[site])if(!validDate(date))return false;
        const auto &work=s.works[site];
        if(work.craft<0 || work.craft>yard::FiredGlass || (work.pending&~31) || (work.finished&~31) ||
           (work.paid&~(Distant|Plans)) || work.duration<0 || work.duration>28)return false;
        for(auto date:work.gifts)if(!validDate(date))return false;
    }
    return true;
}
inline void grantRoadDeed(RoadMemory &s,int site,int deeds,int64_t minute)
{
    for(int i=0;i<5;++i) {
        const int bit=1<<i;
        if((deeds&bit) && !(s.town[site].deeds&bit))s.deedDate[site][i]=minute;
    }
    s.town[site].deeds|=deeds;
}
inline void dateOldRoad(RoadMemory &s,int64_t minute)
{
    // Safe freight has a genuine date in both old formats. Older rescue and
    // delivered glass timestamps were never written; date those at this first return.
    s.routeSince=s.firstWreck>=0?(std::min)(minute,s.firstWreck):minute;
    if(s.rescued)s.rescuedAt=minute;
    for (int i:{0,1}) {
        const int known=s.town[i].deeds;s.town[i].deeds=0;
        grantRoadDeed(s,i,known&~Safe,minute);
        if(known&Safe)grantRoadDeed(s,i,Safe,s.cleared>=0?s.cleared:minute);
        if(s.town[i].stage)s.lastBuild[i]=minute;
        if(s.town[i].stage>=4)s.charterCourt[i]=minute;
    }
}
inline bool buildReady(const RoadMemory &s,int i)
{
    const auto &t=s.town[i];
    const int required[]={Rescue,Distant,Safe,Plans,Charter};
    return t.stage<5 && (t.deeds&required[t.stage]) && (t.stage!=4 || s.town[1-i].stage>=4);
}
inline int constructionMinutes(int completedStages) { return 8+3*completedStages; }
inline void openCourtWorks(RoadMemory &s,const CrownPlan &p,int seed,int64_t minute) {
    s.worksSince=minute;
    for(int site:{0,1}) {
        auto pos=townPos(p,site,0,0);
        s.works[site].craft=yard::localCraft(site,landAt(seed,pos.u,pos.v,true,true).biome);
    }
}
inline bool pledgeCourtMaterial(RoadMemory &s,int site,int64_t minute) {
    const auto &town=s.town[site];
    const int next=town.stage+(town.due!=0);
    if(s.worksSince<0 || next>=5 || s.works[site].gifts[next]>=0)return false;
    s.works[site].gifts[next]=minute;return true;
}
inline void commissionCourtWorks(RoadMemory &s,int site,int64_t start) {
    auto &work=s.works[site];const int stage=s.town[site].stage;
    if(s.worksSince<0 || start<s.worksSince || work.craft==yard::Unplanned)return;
    const bool danger=s.firstWreck>=0 && s.firstWreck<=start && (s.cleared<0 || s.cleared>start);
    const bool allied=s.alliedSince>=0 && s.alliedSince<=start;
    const bool gift=work.gifts[stage]>=0 && work.gifts[stage]<=start;
    int funding=0;
    for(int bit:{1,3}) {
        const int seal=1<<bit;const auto date=s.deedDate[site][bit];
        if(!(work.paid&seal) && date>=0 && date<=start){funding=seal;break;}
    }
    work.paid|=funding;
    work.pending=yard::Eaves|(funding?yard::PublicScale:0)|(gift?yard::Pattern:0)|
                 (danger?yard::WatchRail:0)|(allied?yard::FirstAid:0);
    const int local=work.craft==yard::Reedwork || work.craft==yard::FiredGlass?2:1;
    work.duration=std::clamp(constructionMinutes(stage)+local+(danger?3:0)-(gift?3:0)-
                             (funding?2:0)-(allied?1:0),5,28);
}
inline int constructionPhase(const RoadTown &town,int64_t minute,int commissioned=0)
{
    if (!town.due || town.stage>=5) return 0;
    const int duration=commissioned?commissioned:constructionMinutes(town.stage);
    const int64_t elapsed=minute-(town.due-duration);
    if (elapsed*3<duration) return 1;
    return elapsed*3<2*duration?2:3;
}
// rivalMet: the first minute a traveler met Edda or Pell, or -1. The violet
// seam only takes Edda a full day after someone has actually met the pair, so
// the rescue branch cannot expire unseen while the road is still unvisited.
inline bool advanceRoadMemory(RoadMemory &s,int64_t minute,int64_t rivalMet=-1)
{
    bool changed=false;
    if (s.rival==Seeking && s.firstWreck>=0 && rivalMet>=0 &&
        minute>=(std::max)(s.firstWreck,rivalMet)+1440) { s.rival=Corrupted; changed=true; }
    if(s.worksSince>=0 && s.alliedSince<0 && (s.rival==Rescued || pellJoined(s.rival))) {
        s.alliedSince=minute;changed=true;
    }
    // A charter may be waiting for the opposite court. After both towns have
    // caught up, that final dependency may have become available in this same tick.
    for(int pass=0;pass<2;++pass) for (int i=0;i<2;++i) {
        auto &t=s.town[i];
        while(t.stage<5) {
            if(!t.due) {
                if(!buildReady(s,i))break;
                const int64_t learned=s.deedDate[i][t.stage];
                int64_t start=(std::max)(s.lastBuild[i],learned<0?minute:learned);
                if(t.stage==4)start=(std::max)(start,s.charterCourt[1-i]);
                commissionCourtWorks(s,i,start);
                const int duration=s.works[i].duration;
                t.due=start+(duration?duration:constructionMinutes(t.stage));
                changed=true;
            }
            if(t.due>minute)break;
            auto &work=s.works[i];
            work.finished|=work.pending;work.pending=0;work.duration=0;
            s.lastBuild[i]=t.due;
            ++t.stage;t.due=0;changed=true;
            if(t.stage==4)s.charterCourt[i]=s.lastBuild[i];
        }
    }
    return changed;
}
inline Goods exportGoods(const RoadMemory &s,int source)
{
    const int demand=s.town[1-source].stage;
    if (demand==4 && s.town[source].stage>=4) return Seal;
    if (demand>=3 && s.town[source].stage>=2) return Drawing;
    return Glass;
}
inline bool sendsWitnessCopy(const RoadMemory &s,int source) {
    return s.town[source].stage>=4 && s.town[1-source].stage==5;
}
inline bool receiveGoods(RoadMemory &s,int dest,int origin,Goods goods,int64_t minute)
{
    if (goods==Freight) {
        if (s.safe) return false;
        s.safe=1; s.news|=Safe; grantRoadDeed(s,dest,Safe,minute); s.cleared=minute;
        return true;
    }
    if (origin==dest) return false;
    auto &t=s.town[dest];
    int deed=goods==Glass?Distant:goods==Drawing?Plans:Charter;
    if (t.deeds&deed) return false;
    if ((goods==Drawing && s.town[origin].stage<2) || (goods==Seal && s.town[origin].stage<4)) return false;
    grantRoadDeed(s,dest,deed,minute);
    return true;
}
#define NOVA_WAGON_SUPPER 1
// A traveling seller can set down the reins for one customer, then rejoins the route.
struct WagonService {
    long long customer=0;
    int remaining=0, untilNextStop=0;

    void greet(long long visitor) {
        if(!visitor || customer || untilNextStop>0)return;
        customer=visitor;
        remaining=16000;
    }
    bool wait(int milliseconds,bool inReach) {
        untilNextStop=milliseconds<untilNextStop?untilNextStop-milliseconds:0;
        if(!customer)return false;
        if(!inReach || milliseconds>=remaining) {
            customer=0;
            remaining=0;
            untilNextStop=22000;
            return false;
        }
        remaining-=milliseconds;
        return true;
    }
};

inline const wchar_t *wagonFare(bool inn,bool stocked,bool safe) {
    if(!stocked)return inn?L"The last skewer's gone. Lio brings more at his next stop.":
                            L"The baskets are empty. I'll fill them at my next stop.";
    if(!inn && safe)return L"Bram got home. Leave one raw mushroom here and ask me for a red tonic.";
    if(safe)return L"Bram got home. Leave one raw mushroom here and ask me for a hot skewer.";
    return inn?L"Red Axle took Bram's wagon up the road. Leave one raw mushroom here and ask me for supper.":
               L"I carry both camps' news. Leave one raw mushroom here and ask me for a hot skewer.";
}

struct RoadLeg { int blocks,port; int64_t stop; };
inline RoadLeg roadLeg(int64_t minute,int actor)
{
    int offset=actor==WagonHost?45:(actor==RivalBlade || actor==RivalMedic)?79:0;
    int64_t t=minute+offset;
    int phase=int(t%180);
    if (phase<25) return {0,0,t/180*2};
    if (phase<90) return {(phase-25)*1024/65,-1,-1};
    if (phase<115) return {1024,1,t/180*2+1};
    return {(180-phase)*1024/65,-1,-1};
}
// Local destinations are shared by spawn placement and active movement. Both companions
// reach the gate together, search opposite sides of the vault, and rejoin the road.
inline WardPoint rivalRoute(int64_t minute,int role)
{
    struct Stop { int minute,u,v; };
    static constexpr Stop stops[]={
        {0,0,5},{25,0,5},{54,522,5},{59,522,20},{64,522,32},{69,522,32},
        {74,522,20},{78,530,5},{100,1024,5},{115,1024,5},{180,0,5}
    };
    int phase=int((minute+79)%180);
    for (unsigned i=1;i<sizeof(stops)/sizeof(stops[0]);++i) {
        const auto &a=stops[i-1],&b=stops[i];
        if (phase>b.minute) continue;
        int elapsed=phase-a.minute,duration=b.minute-a.minute;
        int u=a.u+(b.u-a.u)*elapsed/duration;
        int v=a.v+(b.v-a.v)*elapsed/duration;
        int offset=role==RivalMedic?1:-1;
        // In the passage they walk abreast. On the open road they take separate tracks.
        return v>=18?WardPoint{u+offset,v}:WardPoint{u,v+(role==RivalMedic?2:0)};
    }
    return {0,5};
}
// A seeded road calendar for the crown road's travelling company. Each 180
// game-minute round trip (18 real minutes) is a cycle; eight cycles make a
// travelling "day". The glass trader makes one round trip on one such day in
// two, Una's wagon inn on one in three and Edda and Pell on one in four. The
// rest of the time each waits at the Alder Fold end of the road: the trader at
// the west call, the inn with its awning out and the pair beside the gate.
// Pure function of the world's crown key and the clock: identical for every peer.
inline bool roadTraveler(int role) { return role==GlassTrader || role==WagonHost || role==RivalBlade || role==RivalMedic; }
inline int roadOffset(int role) { return role==WagonHost?45:(role==RivalBlade || role==RivalMedic)?79:0; }
inline bool onRoadCycle(unsigned key,int role,int64_t minute)
{
    if(!roadTraveler(role))return true;
    const int64_t t=minute+roadOffset(role);
    if(t<0)return true;
    const int64_t cycle=t/180;
    const int group=role==RivalMedic?int(RivalBlade):role;
    const unsigned every=group==GlassTrader?2u:group==WagonHost?3u:4u;
    const unsigned h=landHash(key^0x726f6164u,int(cycle/8),group);
    // 2.2.17 (the player: the NPC holding the cart "just stands still"): the glass trader walked one
    // cycle in sixteen and stood with the handcart at the west call the rest of the time. He now
    // takes his cart along the road every other cycle (and sits by it at the call between).
    if(group==GlassTrader) return int(cycle%2)==int(h&1u);
    return h%every==0 && int(cycle%8)==int((h>>8)%8u);
}
// A story that is under way keeps its people on the road: while the wreck has
// been found and the pair are still seeking, they keep walking toward the vault.
inline bool roadDuty(const RoadMemory &s,int role)
{
    return (role==RivalBlade || role==RivalMedic) && s.rival==Seeking && s.firstWreck>=0;
}
inline bool travelling(unsigned key,int role,int64_t minute,const RoadMemory &s)
{
    return !roadTraveler(role) || roadDuty(s,role) || onRoadCycle(key,role,minute);
}
// The clock that places a traveler: the real one on the road, or a fixed point
// of the current cycle's west call while waiting.
inline int64_t roadClock(unsigned key,int role,int64_t minute,const RoadMemory &s)
{
    if(travelling(key,role,minute,s))return minute;
    const int64_t t=minute+roadOffset(role);
    return minute-(t%180)+12;
}
// A call that physically happens. While waiting at the west call only that
// port's calls are made in person; the far port's are not.
inline RoadLeg scheduledLeg(unsigned key,int role,int64_t minute,const RoadMemory &s)
{
    const auto leg=roadLeg(minute,role);
    if(travelling(key,role,minute,s) || leg.port==0)return leg;
    return {0,-1,-1};
}
inline int culvertWidth(int v) { return v<18 || v>40?0:v<26?4:8; }
inline bool pilgrimWorks(const CrownPlan &p, int u, int v)
{
    const int k=siteU(p,0);
    for (int s=0; s<2; ++s) {
        const int x=u-siteU(p,s);
        if ((portDistance(x,v-40)==0) || (magnitude(x)<=3 && v>=0 && v<=40)) return true;
    }
    return (u>=k && u<=k+1024 && v>=3 && v<=9) || (u>=k+467 && u<=k+578 && v>=7 && v<=22) ||
           (culvertWidth(v) && magnitude(u-k-522)<=culvertWidth(v));
}
inline int culvertDepth(int v) { return v<24?0:(std::min)(4,(v-24)/2); }
inline bool unloadRoadWagon(RoadMemory &s,const RoadLeg &at,int news,bool secure,int64_t minute)
{
    if(at.port<0 || at.stop<=s.lastRouteStop)return false;
    s.lastRouteStop=at.stop;s.stock=secure?8:3;
    grantRoadDeed(s,at.port,news,minute);
    return true;
}
inline bool moorTrader(RoadMemory &s,const RoadLeg &at,int64_t minute=-1)
{
    return unloadRoadWagon(s,at,s.news,s.safe!=0,minute);
}
inline bool carryUnseenNews(RoadMemory &s,int64_t minute,bool westWitness,bool eastWitness,bool traderVisible)
{
    if(s.routeSince<0 || minute<s.routeSince)return false;
    const int64_t latest=minute/90;
    // A complete turn calls at each port. Crossing any number of unloaded days
    // requires only the last west and east calls to reconstruct today's two inventories.
    bool changed=false;
    for(int64_t n=(std::max)(int64_t(0),latest-1);n<=latest;++n) {
        const int port=int(n&1);const int64_t arrival=n*90;
        if(n<=s.lastRouteStop || arrival<s.routeSince)continue;
        const bool current=minute<arrival+25;
        if(current && (port?eastWitness:westWitness)) {
            if(s.witnessedStop[port]!=n) {s.witnessedStop[port]=n;changed=true;}
            continue;
        }
        if(n==s.witnessedStop[port] || (current && traderVisible))continue;
        int news=0;
        if((s.news&Safe) && s.cleared>=0 && s.cleared<=arrival)news|=Safe;
        if((s.news&Rescue) && s.rescuedAt>=0 && s.rescuedAt<=arrival)news|=Rescue;
        changed|=unloadRoadWagon(s,{port?1024:0,port,n},news,(news&Safe)!=0,arrival);
    }
    return changed;
}
inline int stampedCargo(const CrownPlan &p,int origin,Goods goods)
{
    return CargoMark|int(p.key&0xffff)<<5|origin<<4|int(goods);
}
inline int portView(const RoadMemory &s,int i,int64_t minute)
{
    return s.town[i].stage | (s.town[i].due?8:0) | (s.safe?16:0) | (s.rescued?32:0) | (constructionPhase(s.town[i],minute,s.works[i].duration)<<6) |
           (s.works[i].finished?(s.works[i].craft<<11)|(s.works[i].finished<<14):0);
}
inline BuildMat plannedPortVoxel(int view,bool marsh,int x,int y,int z,bool east=false)
{
    int stage=view&7;
    auto existing=completedPortVoxel(stage,marsh,x,y,z,east);
    if (!(view&8) || stage>=5 || existing!=BuildMat::Air) return existing;
    int phase=(view>>6)&3;
    // Legacy peers only publish the pending bit. Preserve their stockpile until the new marker arrives.
    if (x>=-20 && x<=-15-phase && y>=-12 && y<=-10 && z<=(phase>=2?1:2)) return BuildMat::Beam;
    if (phase==0) return BuildMat::Air;
    auto planned=completedPortVoxel(stage+1,marsh,x,y,z,east);
    // Footings, framing and roof work rise from the real finished footprint.
    static constexpr int limits[5][3]={{1,5,8},{1,4,6},{2,7,11},{2,4,7},{2,6,10}};
    return z<=limits[stage][phase-1]?planned:BuildMat::Air;
}
struct BuilderStation {
    WardPoint feet{},face{};
    int height=0;
    BuildMat material=BuildMat::Air;
};
// Work the new footprint at a reachable joint. The two archives stand in
// different wards, and an old tent or rail can occupy an otherwise good approach.
inline const BuilderStation &buildingStation(int stage,int phase,bool east) {
    using Table=std::array<std::array<std::array<BuilderStation,3>,5>,2>;
    static const Table stations=[] {
        Table result{};
        constexpr WardPoint drawings[5][3]={
            {{-18,-4},{-5,-4},{-15,-4}}, {{7,1},{34,4},{37,-10}},
            {{-18,12},{58,9},{34,54}}, {{36,28},{47,38},{63,-10}},
            {{4,9},{57,43},{58,52}}
        };
        constexpr WardPoint directions[]={{0,1},{-1,0},{1,0},{0,-1}};
        for(int site=0;site<2;++site)for(int tier=0;tier<5;++tier)for(int step=1;step<=3;++step) {
            const auto sketch=site && tier==4 && step==3?WardPoint{8,45}:drawings[tier][step-1];
            const int view=tier|8|(step<<6);
            auto &joint=result[site][tier][step-1];
            int best=1000;
            for(int x=sketch.u-6;x<=sketch.u+6;++x)for(int y=sketch.v-6;y<=sketch.v+6;++y) {
                const int distance=magnitude(x-sketch.u)+magnitude(y-sketch.v);
                if(distance*8>=best)continue;
                bool open=true;
                for(int z=1;z<=4;++z)open&=plannedPortVoxel(view,false,x,y,z,site)==BuildMat::Air;
                if(!open)continue;
                for(auto dir:directions)for(int height:{2,1,3}) {
                    const int u=x+dir.u,v=y+dir.v;
                    const auto target=plannedPortVoxel(view,false,u,v,height,site);
                    if(target==BuildMat::Air || target==completedPortVoxel(tier,false,u,v,height,site) ||
                       target!=completedPortVoxel(tier+1,false,u,v,height,site))continue;
                    const int score=distance*8+(height==2?0:height==1?1:2);
                    if(score<best) {best=score;joint={{x,y},{u,v},height,target};}
                }
            }
        }
        return result;
    }();
    return stations[east?1:0][stage][phase-1];
}
inline const MasonryCourse &masonryCourse(int site,int tier,int phase) {
    using Courses=std::array<std::array<std::array<MasonryCourse,3>,5>,2>;
    static const Courses walls=[] {
        Courses result{};
        for(int side=0;side<2;++side)for(int stage=0;stage<5;++stage)for(int step=1;step<=3;++step) {
            const auto &station=buildingStation(stage,step,side!=0);
            auto &course=result[side][stage][step-1];
            const int dx=station.face.u-station.feet.u,dy=station.face.v-station.feet.v;
            const int view=stage|8|(step<<6);
            // New blocks within the mason's reach, starting at the bottom of the face.
            // A former phase's finished masonry must never reopen when the next shift starts.
            for(int h=1;h<=3 && course.count<3;++h)for(int offset:{0,-1,1}) {
                const int x=station.face.u+dy*offset,y=station.face.v-dx*offset;
                const auto planned=plannedPortVoxel(view,false,x,y,h,side!=0);
                if(course.count==3 || planned==BuildMat::Air || planned==BuildMat::Lamp || planned==BuildMat::Ember ||
                   planned!=completedPortVoxel(stage+1,false,x,y,h,side!=0) ||
                   completedPortVoxel(stage,false,x,y,h,side!=0)==planned)continue;
                bool reused=false;
                for(int earlier=0;earlier<step-1;++earlier) {
                    const auto &old=result[side][stage][earlier];
                    for(int n=0;n<old.count;++n) {
                        const auto &b=old.blocks[n];reused|=b.u==x && b.v==y && b.h==h;
                    }
                }
                if(!reused)course.blocks[course.count++]={x,y,h};
            }
        }
        return result;
    }();
    return walls[site][tier][phase-1];
}
inline BuildMat portVoxel(int view,bool marsh,int x,int y,int z,bool east=false) {
    const auto detail=yard::fitting(view,x,y,z);
    if(detail!=BuildMat::Air)return detail;
    const auto existing=plannedPortVoxel(view,marsh,x,y,z,east);
    if(!(view&MasonryView) || existing==BuildMat::Air || !(view&8) || (view&7)>=5 || z>3)return existing;
    const int phase=(view>>6)&3;
    if(!phase)return existing;
    const int stage=view&7;
    // Reserve all upcoming hands' blocks from the beginning. At the end of a shift,
    // unseen labor closes that course even if nobody stayed beside the builder.
    for(int shift=phase;shift<=3;++shift) {
        const auto &course=masonryCourse(east?1:0,stage,shift);
        const int set=shift==phase?(view>>8)&3:0;
        for(int i=set;i<course.count;++i) {
            const auto &b=course.blocks[i];
            if(b.u==x && b.v==y && b.h==z)return completedPortVoxel(stage,marsh,x,y,z,east);
        }
    }
    return existing;
}
inline WardPoint builderWorkplace(int stage,int phase,bool east=false) {
    if(stage>=0 && stage<5 && phase>=1 && phase<=3)return buildingStation(stage,phase,east).feet;
    return east?WardPoint{3,-7}:WardPoint{-2,-7};
}
void buildPilgrimRoad(World &,Zone &);
void greetRoadCompanion(World &,Creature &,int milliseconds);
void updatePilgrimZone(World &,Zone &,ServerUpdates &);
bool preparePilgrimSpawn(World &,Zone &,Spawn &);
void useRoadOffice(World &,Zone &,Creature &,const Interaction &,ServerUpdates &);
void meetPilgrim(World &,Creature &,Creature &,ServerUpdates &);
bool greetRoadGuard(World &,Creature &,Creature &,ServerUpdates &);
bool knockPortCounter(World &,Creature &,Creature &,ServerUpdates &);
const wchar_t *pilgrimLine(int tag);
const wchar_t *portLine(int tag,int facts);
void stockPortCounter(Creature &vendor,int day);
const wchar_t *officeLabel(int tag,long long view);
const wchar_t *cargoName(const Item &);
bool wagonCover(World &,int x,int y,int z);
}
}
