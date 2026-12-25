#include "cube/WollayCrown.h"
#include "cube/CrownTrail.h"
#include "cube/RedWatch.h"
#include "cube/WollayEcology.h"
#include "cube/WonderNights.h"
#include "cube/TravelerIdentity.h"
#include "cube/WollayResidents.h"
#include "cube/VigilRuntime.h"
#include "cube/ElixirItems.h" // patch 748: the apothecary's brewed potions (SettlementCounters.inl)
#include "cube/MarketSaleBalance.h"
#include "cube/TownWorkTiming.h"
#include "cube/WollayLandGeneration.h"
#include "cube/TradingCargo.h"
#include "cube/WardFamilies.h"
#include "cube/TownDepths.h"
#include "cube/LivingLegacy.h"
#include "cube/CelestialFarewell.h"
#include "cube/WollayWard.h"
#include "cube/WardOreShift.h"
#include "cube/CreatureIds.h"
#include "cube/WorldBlocks.h"
#include "cube/WalkPathBehavior.h"
#include "cube/ItemIds.h"
#include "cube/SmithStock.h"
#include "cube/RaceIds.h"
#include "cube/SoundIds.h"
#include "cube/WorkshopSounds.h"
#include "cube/ServerUpdates.h"
#include "cube/Spawn.h"
#include "cube/Serializer.h"
#include "cube/CropRipening.h"
#include "cube/MarketProduceDisplay.h"
#include "cube/BytesIO.h"
#include "cube/HouseholdOrders.h"
#include "cube/AncientLayers.h"
#include "cube/WorldLandmarks.h"
#include "cube/RegionalIdentity.h"
#include "cube/SettlementTier.h"
#include "cube/TravelCamp.h"
#include "cube/WollayAngling.h"
#include "cube/TownRaids.h"
#include "cube/WollayGoods.h"
#include "cube/OrganicTown.h"
#include "cube/StreetParcels.h"
#include "cube/TradeFronts.h"
#include "cube/TradeShells.h"
#include "cube/HomeInteriors.h"
#include "cube/InnRooms.h"
#include "cube/CookOrders.h"
#include "cube/SupplyRuns.h"
#include "cube/KitchenSlip.h"
#include "cube/TravelerIdentity.h"
#include "cube/FarmPlots.h"
#include "cube/WardFreight.h"
#include "cube/TalkHold.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <set>
#include <unordered_map>
#include <vector>
#include "cube/StormWeather.h"
#include "cube/FieldSightings.h"

namespace cube {
namespace wollay {
namespace {
using Point = plasma::Vector<3, Fixed>;
constexpr int ResidentTag = 0x57440000;
constexpr int Hour = MarketHour;
// 2.2.11 (the player: "They visibly pop-in"): Alpha makes a spawn's creature when a traveler comes within
// its spawnRadius, and every town resident used 140 blocks while the client draws people out to
// about 288 (GameControllerRender creatureRange at the default render distance), so whole streets
// appeared in plain view. A revision-7 town's census residents (households and the ward) are made
// 260 blocks out, past the 222..262-block band in which the client fades townsfolk in and out, and
// leave at 280 (despawn distance + 20), where they are no longer drawn. Inside 256 blocks every
// spawn's zone is one of the player's active 3x3 zones, so the radius is always honoured.
constexpr float CensusSpawnRadius = 260.f;

struct Resident {
    WardRole role;
    const char *name;
    int race, occupation;
    WardPoint origin;
};

constexpr Resident residents[] = {
    {Baker, "Elsa", RaceHumanFemale, ClassNone, wardOven},
    {Smith, "Korren", RaceDwarfMale, ClassWeaponVendor, wardForge},
    {Hauler, "Orrin", RaceHumanMale, ClassNone, wardDepot},
    {Keeper, "Merrit", RaceElfMale, ClassInnkeeper, wardInn},
    {Guard, "Helvi", RaceDwarfFemale, ClassWarrior, wardGate},
    {Mender, "Alo", RaceFrogmanMale, ClassCarpenter, wardFence},
    {Merchant, "Mara", RaceHumanFemale, ClassNone, wardMarket},
    {Scout, "Tavi", RaceElfFemale, ClassRanger, wardSeatA},
    {Wayfarer, "Fenn", RaceFrogmanMale, ClassRogue, wardSeatB},
    {PitPorter, "Neri", RaceDwarfFemale, ClassNone, {75,34}},
    {Lampwright, "Lio", RaceElfMale, ClassNone, {78,34}},
    {Apprentice, "Pip", RaceGoblinMale, ClassNone, {46,22}}
};

bool disputant(int role) { return role==PitPorter || role==Lampwright; }

bool regionalWard(const World &w,int x,int y) {
    return w.m_marketTerritories && (x!=int(w.m_spawnPoint[0]) || y!=int(w.m_spawnPoint[1]));
}
const wchar_t *address(const World &w,const Creature &speaker,WardRole relative,
                      const wchar_t *before,const wchar_t *after) {
    const auto &home=speaker.m_entityData.questZone;
    std::string name=regionalWard(w,home[0],home[1])?
        wardKinName(wardKinKey(w.m_generationSeed,home[0],home[1]),relative,true):residents[relative].name;
    thread_local std::wstring sentence;
    sentence=before;sentence.append(name.begin(),name.end());sentence+=after;
    return sentence.c_str();
}
const wchar_t *localTradeTalk(const World &w,const Creature &speaker,int role,int flags) {
    const auto &home=speaker.m_entityData.questZone;
    if(!regionalWard(w,home[0],home[1]))return nullptr;
    const auto land=landAt(w.m_generationSeed,home[0],home[1],w.m_compactSettlements,w.m_livingGeography);
    if(role==PitPorter && !(flags&(HasStock|CarryingBowl|InDispute))) {
        if(land.biome==Savanna)return address(w,speaker,Baker,L"",L" wraps the pit bread twice. The dust gets in.");
        if(land.biome==Swamp || land.biome==Mushroom)return address(w,speaker,Smith,L"",L" oils our wheel pins. Damp axles swell.");
        if(land.biome==DeadLands)return address(w,speaker,Lampwright,L"",L" keeps spare lamp glass on the cart. The grit scratches it.");
        return address(w,speaker,Baker,L"I fetch our bread from ",L" before the cart goes down.");
    }
    if(role==Mender && (flags&AtWork)) {
        switch(wardKinKey(w.m_generationSeed,home[0],home[1])%3u) {
        case 0:return address(w,speaker,Hauler,L"",L" hears a loose rail when the cart rolls past.");
        case 1:return address(w,speaker,Guard,L"",L" walks the gate at dusk. I chalk the loose joints.");
        default:return address(w,speaker,Smith,L"I get hinge pins from ",L". The square ones last.");
        }
    }
    if(role==Baker && (flags&AtSupper))
        return address(w,speaker,Keeper,L"",L" saves me a seat at the table.");
    return nullptr;
}

std::string disputeKey(int x,int y) {
    return "ward/forge/"+std::to_string(x)+"/"+std::to_string(y);
}

// A town retains the last decision. Tomorrow's deliveries use their own shift.
int readDecision(World &w,int x,int y) {
    BytesIO data;
    if (!w.m_database.read(disputeKey(x,y),data) || data.size()!=2*sizeof(int)) return -1;
    int day,role;
    data.read(&day,sizeof day); data.read(&role,sizeof role);
    return day==w.m_day && disputant(role) ? role : -1;
}

struct RepairNote {
    int day=-1,role=-1;
    char name[16]{};
};
static bool repairNote(World &w,const std::string &key,RepairNote &note) {
    BytesIO data;
    if(!w.m_database.read(key,data) || data.size()!=sizeof(note))return false;
    data.read(&note,sizeof(note));
    return note.day>=0 && disputant(note.role) && std::memchr(note.name,0,sizeof(note.name));
}
bool same(WardPoint a, WardPoint b) { return a.u == b.u && a.v == b.v; }
// The scout's morning post at the public entrance. Older towns: just inside the west gate.
// Revision 7 gates face the town's roads and need not include the west, so the post is at
// the far end of the straight west street out of the square, which every town has.
WardPoint scoutPost(const TownPlan &p)
{
    if(!organic::active(p)) return {-p.extent+10,3};
    const auto &n=organic::net(p);
    int u=-30;
    if(n.arm[0]>=0)
        for(const auto &q:n.ways[size_t(n.arm[0])].pts) if(magnitude(q.v)<=3 && q.u<u) u=q.u;
    return {u+4,3};
}

WardPoint local(const TownPlan &p, const Point &pos)
{
    // The ward point as built (revision 7 lays the north row in a seeded order).
    return wardVirtual(p,int(pos[0]),int(pos[1]));
}
// The lane column (v=28) in front of a ward point, wherever its building stands.
int laneU(const TownPlan &p,WardPoint at) { return wardPlan(p,at).u; }

Point place(const TownPlan &p, int base, WardPoint dest)
{
    return {Fixed(wardX(p,dest)) + .5f, Fixed(wardY(p,dest)) + .5f, Fixed(wardFloor(p,base,dest)+1)};
}

bool beside(const Point &feet, const Point &dest, float radius)
{
    const plasma::Vector<3,float> delta(feet-dest);
    return delta[0]*delta[0]+delta[1]*delta[1] <= radius*radius && std::abs(delta[2]) <= 2.8f;
}
// Walking right now (replicated velocity/acceleration): speech says where they are going.
bool onTheMove(const Creature &c)
{
    const auto &v=c.m_entityData.velocity,&a=c.m_entityData.acceleration;
    return v[0]*v[0]+v[1]*v[1]>.6f || a[0]*a[0]+a[1]*a[1]>.01f;
}

WardPoint door(WardPoint loc)
{
    if (loc.v > 36) {
        if (loc.u < 29) return {19,39};
        if (loc.u < 60) return wardInnDoor;
        if (loc.u < 87) return {76,37};
        return {98,39};
    }
    if (loc.v < 22) return loc.u < 57 ? WardPoint{46,19} : WardPoint{74,21};
    return loc;
}

Zone *stockZone(World &w, const TownPlan &p)
{
    return w.zone(wardX(p,wardMarket)/256, wardY(p,wardMarket)/256);
}

// The offer and the batch count occupy a single SQLite blob. If writing fails,
// leave the old state visible and allow the same offer to be tried again.
bool commit(World &w, Zone &z)
{
    if (w.m_client || w.getName().empty() || !w.m_database.isOpen()) return false;
    BytesIO blob;
    Serializer(&blob).saveZone(&z);
    return w.m_database.write("zone"+std::to_string(z.m_position[0])+"_"+std::to_string(z.m_position[1]),blob);
}

void deposit(World &w, Zone &z,MarketStop stop,bool closed)
{
    const long long watch=marketWatch(w.m_day,w.m_time);
    const MarketStock previous = z.m_market;
    const bool dirty = z.m_modified;
    if (!unloadMarketDelivery(z.m_market,watch,stop,closed)) return;
    z.m_modified = true;
    if (!commit(w,z)) {
        z.m_market=previous;
        z.m_modified = dirty;
    }
}

bool paint(World &w, ServerUpdates &out, const TownPlan &p, int base, WardPoint uv, int height,
           unsigned char type, const plasma::Vector<3,unsigned char> &color, std::set<Zone*> *finishedWork=nullptr)
{
    int x=wardX(p,uv), y=wardY(p,uv), z=wardFloor(p,base,uv)+height;
    Zone *zone=w.zone(x/256,y/256);
    if (!zone) return false;
    if (finishedWork) finishedWork->insert(zone);
    const Block &old=w.getBlock(x,y,z,zone);
    const bool same=old.blockType()==type && (type==BlockAir || old.color==color);
    if (same && !finishedWork) return true;
    Zone::CubeChange change;
    change.day=finishedWork?-1:w.m_day;
    change.position={x,y,z}; change.block=Block(color,type);
    auto &changes=zone->m_blockChanges;
    auto i=std::find_if(changes.begin(),changes.end(),[&](const Zone::CubeChange &prior){
        return prior.position==change.position;
    });
    if (same && i!=changes.end() && i->day==change.day) return true;
    if (!same) w.setBlock(x,y,z,change.block,zone);
    if (i==changes.end()) zone->recordBlock(change);
    else *i=change;
    zone->m_modified=true;
    out.blocks.push_back(change);
    return true;
}

// A partly repaired cart and the name attached to it must survive a reload together.
bool saveRepair(World &w,const std::set<Zone*> &zones,const std::string &key,const RepairNote &note)
{
    if(zones.empty() || zones.size()>2)return false;
    return w.m_database.writeAtomically([&] {
        for(auto *zone:zones)if(!commit(w,*zone))return false;
        return w.m_database.write(key,reinterpret_cast<const char*>(&note),sizeof(note));
    });
}

#include "WardCounterMemory.inl"

constexpr WardPoint displayHandle{71,23};

void dressStall(World &w, ServerUpdates &out, const TownPlan &p, int base, int stock, StockPlace where)
{
    const plasma::Vector<3,unsigned char> wood(112,74,44), grain(198,149,67), cloth(59,100,106);
    for (int i=0;i<MarketBatch;++i) {
        const int u=wardStock.u-1+i%3;
        const WardPoint back{u,wardStock.v-1+i/3},front{u,22+i/3};
        // The player, 2026-12-06: "when it dropped off, these random blocks just spawned here for no reason."
        // The stock was drawn as bare wood-and-grain blocks by the stall. A revision-7 town shows its
        // stock as the wares on the stands, so the blocks are not drawn there and old ones are cleared.
        const bool stocked=i<stock && !organic::active(p);
        paint(w,out,p,base,front,1,stocked && where==OnDisplay?BlockBuilding:BlockAir,wood);
        paint(w,out,p,base,front,2,stocked && where==OnDisplay?BlockBuilding:BlockAir,grain);
        paint(w,out,p,base,back,1,stocked && where==UnderCover?BlockBuilding:BlockAir,wood);
        paint(w,out,p,base,back,2,stocked && where==UnderCover?BlockBuilding:BlockAir,cloth);
    }
    // The storm curtain drops across the *side* rail, leaving the aisle clear.
    // 2.2.9 (revision 7, the player: "a floating blue block in the middle of it"): the stall has no
    // side rail there, so the curtain hung one block above the boards as a lone teal slab. It is
    // not drawn in revision-7 towns, and a curtain left in an older save is cleared to air.
    const bool curtain=!organic::active(p);
    for (int u=wardStock.u-1;u<=wardStock.u+1;++u)
        for (int dz=2;dz<=4;++dz) paint(w,out,p,base,{u,wardStock.v+1},dz,curtain && where==UnderCover?BlockBuilding:BlockAir,cloth);
}

void workSound(ServerUpdates &out,const Creature &c,int sound,float volume)
{
    ServerUpdates::SoundPacket hit;
    hit.sound=sound;
    hit.volume=volume;
    hit.pitch=.88f;
    hit.position=plasma::Vector<3,float>(c.m_entityData.position);
    if(workshop::voice(sound)) {
        const float turn=c.m_entityData.rotation[2]*.0174532925f;
        hit.position[0]-=.57f*std::sin(turn);hit.position[1]+=.57f*std::cos(turn);
        hit.position[2]+=sound==workshop::Cooper?.86f:1.02f;
        hit.pitch=1.f;
    }
    out.sounds.push_back(hit);
}

void puff(ServerUpdates &out,const Point &pos,const plasma::Vector<4,float> &color)
{
    ServerUpdates::ParticlePacket p;
    p.position=pos; p.acceleration={.15f,0,2.1f}; p.color=color;
    p.size=.13f; p.count=2; p.spread=.22f; p.type=ParticleLeaf;
    out.particles.push_back(p);
}

// Fixed-size route state. Alpha owns and deletes Behavior through its base
// pointer, which has no virtual destructor. No derived heap state is retained.
class Routine : public Behavior {
public:
    Routine(TownPlan town,int level,WardRole job): p(town),base(level),role(job) {}
    Behavior *clone() override { return new Routine(p,base,role); }
    bool Update(Creature *c,World *world,int elapsed,ServerUpdates *out) override;

    void resumeHaul(Creature &c,World &w) const {
        if(auto *z=stockZone(w,p)) {
            const auto &b=z->m_market.barrow;
            if(b.leg!=CartLeg::Parked && b.positioned) {
                c.m_entityData.position={Fixed(p.cx)+float(b.east)/16.f,Fixed(p.cy)+float(b.north)/16.f,
                                         Fixed(base)+float(b.height)/16.f};
                c.m_entityData.questZone[2]=ResidentTag|(freightActions(b)<<8)|Hauler;
            }
        }
    }
protected:
    struct Road {
        WardPoint at[512]{};short height[512]{};int count=0;
        void assign(const TownPlan &town,int base,const std::vector<WardPoint> &points) {
            if(points.size()>sizeof(at)/sizeof(*at))return;
            count=int(points.size());std::copy(points.begin(),points.end(),at);
            for(int i=0;i<count;++i) {
                const auto ward=wardFromPlan(town,at[i]);
                const int level=wardQuarter(town,ward)?wardFloor(town,base,ward):
                                townPublicFloor(town,base)+terraceAt(town,at[i].u,at[i].v);
                height[i]=static_cast<short>(level-base);
            }
        }
    };
    virtual const Road *haulRoad(CartLeg) const {return nullptr;}
private:
    int freightActions(const FreightBarrow &b) const {
        return AtWork|(freight::pause(b.leg)?Sheltered:0)|(b.cargo>0?HasLoad:0)|
               (returningLoad(b.leg)?CarryingBowl:0)|(!farm::designated(p)?InDispute:0)|
               ((b.produce&1)?AtInn:0)|((b.produce&2)?HasStock:0)|((b.produce&4)?AtSupper:0);
    }
    TownPlan p;
    int base;
    WardRole role;
    int interval=0, workBeat=0, stockLook=-1;
    int decisionDay=-1, decision=-1, repairDay=-1, retryRepair=0;
    int remembranceWatch=-1,lastAssayTap=-1;
    bool lament=false,lastStand=false;
    bool carrying=false;
    int cargoWait=0,lastFreightMark=-1;
    CartLeg builtLeg=CartLeg::Parked;
    bool located=false;
    bool haul(Creature &,World &,Zone &,ServerUpdates &,bool);
    int threatWatch=-1;bool threatened=false;
    bool pendingStallSave=false,counterRead=false;
    int regularMark=ResidentTag;
    WardPoint destination{-1000,-1000}, path[32]{};
    int pointCount=0, nextPoint=0;
    orework::Ledger mineBook;
    int nextMineRead=0,stairIndex=-1,mineSwing=0;
    bool mineLoaded=false,onStairs=false;
    int lookClock=0;float lookYaw=0.f; // 2.2.11: a watcher's look about (Update)
    bool mineCrew(Creature &,World &,ServerUpdates &);

    WardPoint lampDesk() const { return p.turn?WardPoint{-14,7}:WardPoint{7,-14}; }
    void route(Creature &c,WardPoint target);
    bool approach(Creature &c,World &w,ServerUpdates *out,WardPoint target);
};

// Survey under the same terrain and road scopes that laid the farm. Copies own only fixed
// arrays because the Alpha behavior owner releases derived instances through its base.
class HaulRoutine final : public Routine {
    Road depot,market;
    const Road *haulRoad(CartLeg leg) const override {
        return leg==CartLeg::Fetch || leg==CartLeg::Home?&depot:&market;
    }
public:
    HaulRoutine(const TownPlan &town,int base):Routine(town,base,Hauler) {
        depot.assign(town,base,freight::route(town,freight::Supplier,freight::Depot));
        market.assign(town,base,freight::route(town,freight::Supplier,freight::Market));
    }
    Behavior *clone() override {return new HaulRoutine(*this);}
};

void Routine::route(Creature &c,WardPoint target)
{
    WardPoint here=local(p,c.m_entityData.position);
    WardPoint exit=door(here), enter=door(target);
    destination=target; pointCount=nextPoint=0;
    auto add=[&](WardPoint point) {
        if (pointCount<32 && (!pointCount || !same(path[pointCount-1],point))) path[pointCount++]=point;
    };
    if(role==Scout && (same(target,lampDesk()) ||
       (magnitude(here.u-lampDesk().u)<=2 && magnitude(here.v-lampDesk().v)<=2))) {
        // Walk round the tower on its sixteen-block apron. The road's centre contains open stairs.
        const auto desk=lampDesk(); const int side=desk.v<0?-16:16;
        auto leg=[&](WardPoint end) {
            auto last=pointCount?path[pointCount-1]:here;
            while(pointCount<30) {
                const int dx=end.u-last.u,dy=end.v-last.v,distance=largest(magnitude(dx),magnitude(dy));
                if(distance<=24)break;
                last={last.u+dx*24/distance,last.v+dy*24/distance};add(last);
            }
            add(end);
        };
        if(same(target,desk)){leg({here.u,side});leg({desk.u,side});leg(desk);}
        else {leg({desk.u,side});leg({16,side});leg({16,28});leg({laneU(p,enter),28});leg(enter);leg(target);}
        c.clearPath();return;
    }
    if(role==Scout && (target.u<=scoutPost(p).u+2 || here.u< -17)) {
        WardPoint last=here;
        auto leg=[&](WardPoint to) {
            while(pointCount<30 && (magnitude(to.u-last.u)>30 || magnitude(to.v-last.v)>30)) {
                int dx=to.u-last.u,dy=to.v-last.v,dist=largest(magnitude(dx),magnitude(dy));
                last={last.u+dx*28/dist,last.v+dy*28/dist};add(last);
            }
            if(pointCount<32) add(to);
            last=to;
        };
        if(target.u<0) {
            if(here.u>=-17) {
                leg(door(here));leg({last.u,28});leg({16,28});leg({16,15});leg({-16,15});leg({-16,2});
            }
            leg({target.u,2});leg(target);
        } else {
            leg({here.u,2});leg({-16,2});leg({-16,15});leg({16,15});leg({16,28});leg({laneU(p,enter),28});leg(enter);leg(target);
        }
        c.clearPath();return;
    }
    // Split long legs to respect the short native path-search range. Indoor
    // routes always leave by the doorway rather than aiming through a wall.
    if (!same(exit,enter)) {
        add(exit); add({laneU(p,exit),28});
        int u=laneU(p,exit);
        const int toward=laneU(p,enter);
        while (std::abs(toward-u)>28 && pointCount<6) {
            u += toward>u ? 28 : -28;
            add({u,28});
        }
        add({laneU(p,enter),28}); add(enter);
    }
    add(target);
    c.clearPath();
}

bool Routine::approach(Creature &c,World &w,ServerUpdates *out,WardPoint target)
{
    if (!same(target,destination)) route(c,target);
    while (nextPoint < pointCount) {
        Point next=place(p,base,path[nextPoint]);
        if (beside(c.m_entityData.position,next,1.45f)) {
            ++nextPoint; c.clearPath();
            continue;
        }
        WalkPathBehavior walker(1.35f);
        walker.m_timer=0;
        walker.m_path.push_back(next);
        walker.Update(&c,&w,200,out);
        // 2.2.17: a corner the walk gave up on (WalkPathBehavior: no headway) is passed over, and
        // the walk goes on to the next one instead of pressing at it all day.
        if (WalkPathBehavior::blocked(&c,&w,next)) { ++nextPoint; c.clearPath(); continue; }
        return false;
    }
    // Allow externally displaced residents to walk back to their station.
    if (!beside(c.m_entityData.position,place(p,base,target),2.0f)) {
        // 2.2.17 (the player: "one is just walking back and forth over and over"): a station that cannot be
        // reached used to send the walker back over the whole route from the first corner, again and
        // again. Given up on, it is where the walker stops: as near as it could get.
        if (WalkPathBehavior::blocked(&c,&w,place(p,base,target))) {
            if (WalkPathBehavior::unseen(&w,place(p,base,target),28.f)) c.m_entityData.position=place(p,base,target);
            c.clearPath(); c.m_entityData.acceleration={0,0,0};
            return true;
        }
        route(c,target);
        return false;
    }
    c.clearPath();
    c.m_entityData.acceleration={0,0,0};
    return true;
}

#include "WardOreRounds.inl"
#include "SupperPlaces.inl"

// A ripe crop moves from its generated row into this load, then to the market.
bool freightTransfer(World &w,Zone &market,ServerUpdates &out,const Point &feet,CartLeg leg) {
    auto &stock=market.m_market;
    const auto previous=stock;
    Zone *field=nullptr; Zone::ZoneItem *crop=nullptr;
    int priorDay=-1;Zone *display=nullptr;
    if(leg==CartLeg::Load) {
        float closest=30.f*30.f;
        for(int zx=(int(feet[0])-30)/256;zx<=(int(feet[0])+30)/256;++zx)
        for(int zy=(int(feet[1])-30)/256;zy<=(int(feet[1])+30)/256;++zy) {
            auto *z=w.zone(zx,zy);if(!z)continue;
            for(auto &item:z->m_items) {
                if(!(item.flags&(1<<ZoneItemFlagVillageCrop)) || item.flags&(1<<ZoneItemFlagCivicCargo) ||
                   item.hiddenTimeRemaining || item.reservationMs>0 || !freight::produceCode(item.item.id))continue;
                const float dist=plasma::Vector<3,float>(item.position-feet).squaredLength();
                if(dist<closest){field=z;crop=&item;closest=dist;}
            }
        }
        if(crop){priorDay=crop->dropDay;stock.barrow.produce=freight::produceCode(crop->item.id);farm::harvest(*crop,w);}
    } else if(leg==CartLeg::Unload && stock.barrow.produce) {
        Zone::ZoneItem offer;
        offer.item.category=ItemCategoryMaterial;offer.item.id=static_cast<unsigned char>(freight::produceId(stock.barrow.produce));
        offer.item.level=1;offer.dropDay=w.m_day;offer.dropTime=0;offer.rotation=0.f;offer.scale=.1f;
        offer.flags=1<<ZoneItemFlagFixed;
        // 2.2.222 (polish): a full stall no longer holds the hauler at the market. With every display
        // place taken the load goes in with the stock and the cart heads home as usual.
        display=farm::displaySlot(w,feet,offer.position);
        if(display)display->m_items.push_back(offer);
    }
    freight::arrive(stock);
    if(w.m_database.isOpen() && !w.m_database.writeAtomically([&]{
        return commit(w,market) && (!field || field==&market || commit(w,*field)) &&
               (!display || display==&market || commit(w,*display));
    })) {
        stock=previous;if(crop){crop->hiddenTimeRemaining=0;crop->dropDay=priorDay;}if(display)display->m_items.pop_back();return false;
    }
    if(field){field->m_modified=true;out.items.emplace_back(*field);}
    if(display){display->m_modified=true;out.items.emplace_back(*display);}
    market.m_modified=true;return true;
}

bool Routine::haul(Creature &c,World &w,Zone &zone,ServerUpdates &out,bool working) {
    auto &stock=zone.m_market;auto &b=stock.barrow;
    const auto due=scheduledDelivery(marketWatch(w.m_day,w.m_time));
    if(stock.place==LegacyPlacement)return false;
    auto setPeg=[&](bool away) {
        const int mark=away?1:0;
        if(lastFreightMark==mark)return;
        if(!away && lastFreightMark<0) {
            const auto pos=place(p,base,freight::berth);
            auto *bed=w.zone(int(pos[0])/256,int(pos[1])/256);if(!bed)return;
            const auto &peg=w.getBlock(int(pos[0]),int(pos[1]),int(pos[2])-1,bed);
            if(peg.blockType()!=BlockRoad || peg.color[0]!=CartSurfaceR || peg.color[1]!=CartSurfaceG || peg.color[2]!=CartSurfaceB) {
                lastFreightMark=mark;return;
            }
        }
        std::set<Zone*> changed;
        if(paint(w,out,p,base,freight::berth,0,BlockRoad,
                 away?plasma::Vector<3,unsigned char>(CartSurfaceR,CartSurfaceG,CartSurfaceB):
                      plasma::Vector<3,unsigned char>(144,129,108),&changed))lastFreightMark=mark;
    };
    if(!located){resumeHaul(c,w);located=true;}
    if(b.leg==CartLeg::Parked)setPeg(false);
    if(b.leg==CartLeg::Parked && (b.watch>=due || due<0 || !working))return false;
    if(b.leg==CartLeg::Parked) {
        leaveSupper(w,c,p,out);
        c.m_entityData.questZone[2]=ResidentTag|Hauler;
        if(!approach(c,w,&out,freight::handles) ||
           !beside(c.m_entityData.position,place(p,base,freight::handles),2.1f))return true;
        c.m_entityData.rotation[2]=p.turn?270.f:0.f;
        b.watch=due;b.leg=CartLeg::Fetch;b.waypoint=-1;zone.m_modified=true;
    }
    setPeg(true);
    c.m_entityData.questZone[2]=ResidentTag|(freightActions(b)<<8)|Hauler;
    const auto &feet=c.m_entityData.position;
    const int east=int(float(feet[0]-Fixed(p.cx))*16),north=int(float(feet[1]-Fixed(p.cy))*16),z=int(float(feet[2]-Fixed(base))*16);
    if(!b.positioned || b.east!=east || b.north!=north || b.height!=z) {
        b.east=east;b.north=north;b.height=z;b.positioned=true;zone.m_modified=true;
    }
    if(freight::pause(b.leg)) {
        c.clearPath();c.m_entityData.acceleration={0,0,0};
        if(cargoWait==0)workSound(out,c,SoundMenuDropItem,.18f);
        cargoWait+=200;
        if(cargoWait<2600)return true;
        cargoWait=0;
    } else {
        const auto *road=haulRoad(b.leg);
        if(!road || !road->count)return true;
        if(builtLeg!=b.leg){builtLeg=b.leg;c.clearPath();}
        const bool reverse=b.leg==CartLeg::Fetch || b.leg==CartLeg::Return;
        const int last=road->count-1;
        b.waypoint=std::clamp(b.waypoint,0,last);
        while(b.waypoint<=last) {
            const int index=reverse?last-b.waypoint:b.waypoint;
            const auto at=road->at[index];
            const int x=p.cx+(p.turn?at.v:at.u),y=p.cy+(p.turn?at.u:at.v);
            if(!w.zone(x/256,y/256))return true;
            Point goal{Fixed(x)+.5f,Fixed(y)+.5f,Fixed(base+road->height[index]+1)};
            // Match the walker's local snap to road surfaces, including bridges and player repairs.
            const auto &size=c.m_entityData.appearance.size;
            const Point half{0,0,Fixed(size[2]*.5f)};
            for(int j=0;j<20 && !w.isBlocked(goal+half,size,false);++j)goal[2]-=Fixed(1);
            for(int j=0;j<21 && w.isBlocked(goal+half,size,false);++j)goal[2]+=Fixed(1);
            if(beside(c.m_entityData.position,goal,b.waypoint==last?1.05f:1.8f)) {
                ++b.waypoint;zone.m_modified=true;c.clearPath();continue;
            }
            WalkPathBehavior walk(b.waypoint==last?.85f:1.3f);walk.m_timer=0;walk.m_path.push_back(goal);walk.Update(&c,&w,200,&out);
            return true;
        }
    }
    if(freight::pause(b.leg)) {
        const auto point=b.leg==CartLeg::Unload?place(p,base,wardMarket):feet;
        if(!freightTransfer(w,zone,out,point,b.leg))return true;
    } else {freight::arrive(stock);zone.m_modified=true;}
    if(b.leg==CartLeg::Parked) {
        c.m_entityData.rotation[2]=p.turn?270.f:0.f;setPeg(false);c.m_entityData.questZone[2]=ResidentTag|Hauler;destination={-1000,-1000};
    }
    return true;
}

bool Routine::Update(Creature *c,World *world,int elapsed,ServerUpdates *out)
{
    town_work::Measure scheduleTime(town_work::WardRoutine,c->m_id);
    interval+=elapsed; workBeat+=elapsed;
    if (interval<200 || !out || world->m_client) return true;
    interval=0;
    World &w=*world;
    if(mineCrew(*c,w,*out))return true;
    const int hour=w.m_time/Hour;
    const bool regional=regionalWard(w,p.cx,p.cy);
    const unsigned kin=regional ? wardKinKey(w.m_generationSeed,p.cx,p.cy):0;
    // A hamlet keeps its own slower pace: the counter opens an hour later and
    // shuts two hours earlier, supper comes early and the watch walks hourly.
    const bool hamlet=p.size==Village;
    const int breadHour=19-int(kin&1u)-(hamlet?1:0),closingHour=20+int((kin>>1)&1u)-(hamlet?2:0);
    const bool rain=wardRaining(w.m_generationSeed,w.m_day,w.m_time,p.cx,p.cy);
    const bool staffed=hamlet?hour>=7 && hour<18:marketHours(w.m_time);
    // Raiders on the town's fields (ecology::settlementThreat): the guard holds
    // the gate and the hauler keeps the cart in until the fields are safe.
    if(int(w.getClock()/4000)!=threatWatch){threatWatch=int(w.getClock()/4000);threatened=w.m_livingGeography && ecology::settlementThreat(w,p.cx,p.cy)>=0;}
    Zone *stock=stockZone(w,p);
    const bool freightHand=role==Hauler && organic::active(p);
    if(freightHand) {
        if(!stock){c->clearPath();c->m_entityData.acceleration={0,0,0};return true;}
        if(haul(*c,w,*stock,*out,staffed && !rain && !threatened))return true;
    }
    WardPoint target=residents[role].origin;
    MarketStop marketStop=MarketStop::Counter;
    StockPlace stockPlace=stock ? stock->m_market.place : OnDisplay;
    switch (role) {
        case Baker:
            target=hour>=breadHour && hour<breadHour+2 ? wardBakerSeat : hour<4 || hour>=breadHour+2 ? wardHome : wardOven;
            break;
        case Smith:
            target=hour>=closingHour && hour<closingHour+2 ? wardSmithSeat : staffed ? wardForge : WardPoint{19,43};
            break;
        case Hauler:
            if(freightHand) {
                target=hour<7 || hour>=18 || (hour>=11 && hour<13)?wardSeatA:
                       ((w.m_time/(Hour/2))&1)?wardSquare:wardFence;
                break;
            }
            marketStop=deliveryStop(stockPlace,rain || !staffed);
            target=!carrying ? wardDepot : (marketStop==MarketStop::Awning ? wardShelter : wardMarket);
            break;
        case Keeper:
            target=hour<5 || hour>=23 ? WardPoint{45,47} :
                   (w.m_time/(Hour/5))%2 ? wardTableSide : wardPotSide;
            // 2.2.11 (InnRooms.h, the player: "An innkeeper at a front desk you talk to"): in a
            // revision-7 inn the keeper keeps the front desk inside the door from five in the
            // morning to eleven at night; every fifth part of an hour he sees to the pot or a table.
            // Patch 737 (the player, 2026-12-10: "the receptionist isn't at the front desk. They should be at the front
            // desk 24/7"): no more rounds to the pot and the tables, and no going off at eleven: the keeper of a
            // revision-7 inn keeps the desk at every hour.
            if(inns::applies(p)) target=inns::deskSide(p);
            break;
        case Guard: target=threatened || (w.m_time/(hamlet?Hour:Hour/2)+int((kin>>3)&1u))%2 ? wardGate : wardSquare; break;
        case Mender: target=(!staffed||rain) ? WardPoint{20,44} : wardFence; break;
        case Merchant: {
            if (!stock) {
                c->clearPath();
                c->m_entityData.acceleration={0,0,0};
                c->m_entityData.questZone[2]=regularMark|role;
                return true;
            }
            if (stockPlace==LegacyPlacement) {
                // Inspect physical evidence before overwriting the older save's furnishings.
                auto blockAt=[&](WardPoint uv,int height) {
                    return w.getBlock(wardX(p,uv),wardY(p,uv),wardFloor(p,base,uv)+height,nullptr).blockType();
                };
                const bool curtain=blockAt({wardStock.u,wardStock.v+1},3)==BlockBuilding;
                const bool trays=blockAt({wardStock.u-1,22},1)==BlockBuilding;
                stockPlace=legacyStockPlace(curtain,trays,stock->m_market.units,rain || !staffed);
            }
            marketStop=nextMarketStop(stockPlace,rain || !staffed);
            switch (marketStop) {
                case MarketStop::Awning: target=wardShelter; break;
                case MarketStop::DisplayHandle: target=displayHandle; break;
                case MarketStop::Inn: target={46,44}; break;
                case MarketStop::Counter: target=wardMarket; break;
            }
            break;
        }
        case PitPorter: case Lampwright: {
            if (decisionDay!=w.m_day) {
                decision=readDecision(w,p.cx,p.cy);
                decisionDay=w.m_day;
            } else if (decision<0) {
                const int flags=wardActions(*c);
                if (flags&HasStock) decision=role;
                else if (flags&CarryingBowl) decision=role==PitPorter?Lampwright:PitPorter;
            }
            if (hour<6 || hour>=20) target=role==PitPorter?wardSeatA:wardSeatB;
            else if (hour<9) target=role==PitPorter?WardPoint{42,15}:WardPoint{75,45};
            else if (hour<16 && decision<0) target=residents[role].origin;
            else if (role==decision) target=role==PitPorter?wardDepot:WardPoint{46,43};
            else target=role==PitPorter?WardPoint{75,43}:WardPoint{71,21};
            break;
        }
        case Apprentice:
            target=hour<6 || hour>=20 ? WardPoint{21,44} : rain ? wardInn :
                   hour<10 ? WardPoint{45,15} : hour<14 ? WardPoint{75,44} :
                   hour<18 ? WardPoint{73,22} : WardPoint{46,43};
            break;
        case Scout:
            if(w.m_livingGeography && hour>=9 && hour<16)target=lampDesk();
            else target=w.m_livingGeography && hour>=6 && hour<9 && !rain ?
                scoutPost(p):wardSeatA;
            break;
        case Wayfarer: {
            const int watch=w.getClock()/6000;
            if(watch!=remembranceWatch) {
                remembranceWatch=watch;
                const auto *loss=legacy::regionalLoss(w.m_legacy,w.m_day,p.cx,p.cy);
                lament=loss!=nullptr;lastStand=loss && (loss->memories&legacy::LastStand);
            }
            const bool vigil=hour>=18 && hour<20 && lament;
            target=vigil ? WardPoint{23,27} : wardSeatB;
            auto &e=c->m_entityData;
            if(vigil && e.equipment.lamp.category!=ItemCategoryLamp){e.equipment.lamp=Item();e.equipment.lamp.category=ItemCategoryLamp;}
            e.binaryToggles.lampOn=vigil;
            break;
        }
        default: break;
    }
    // A wonder over the whole sky (WonderNights.h): about half the ward leaves
    // what it is doing and gathers in the square to watch; under a red moon
    // the same people keep indoors. The guard keeps his post either way.
    // Patch 737: nor does the keeper of a revision-7 inn leave the front desk for it.
    if(w.m_hasMarketWard && role!=Guard && !(role==Keeper && inns::applies(p)) && !rain && !threatened) {
        float shown=0.f;
        const int wonder=wonders::now(unsigned(w.m_generationSeed),w.m_day,w.m_time,&shown);
        const unsigned look=wollay::landHash(unsigned(w.m_generationSeed)^0x6c6f6f6bu,c->m_entityData.questZone[0]+role,w.m_day);
        if(wonder>=0 && wonders::global(wonder) && shown>=.3f && look%2u==0) {
            if(wonder==wonders::RedMoon)target=residents[role].origin;
            else target={wardSquare.u-4+int(look>>3)%9,wardSquare.v-4+int(look>>7)%9};
        }
    }
    // 2.2.17 (the player: NPCs "just standing around doing a dumb animation for no reason"; traced: the
    // apprentice on one spot for four hours at a time, the mender at the fence, the porter and the
    // lampwright at their corners, the hauler parked with his cart at the depot whenever no load was
    // due): in a revision-7 ward these keep moving about their place by day. Every game ten minutes
    // they shift to another spot a couple of blocks off (and look about there, below); the hauler
    // walks his empty cart round the depot, the market, the inn and the forge.
    bool potter=false;
    if(organic::active(p) && staffed && !rain && !threatened && c->m_opponentId==0 &&
       (role==Apprentice || role==Mender || role==PitPorter || role==Lampwright || (role==Hauler && !freightHand && !carrying)) &&
       !same(target,wardSeatA) && !same(target,wardSeatB) && !same(target,wardInn) &&
       !((role==PitPorter || role==Lampwright) && (decision==role || (wardActions(*c)&InDispute)))) {
        const unsigned beat=landHash(p.key^0x706f7474u,int(w.m_time/(Hour/6)),role);
        if(role==Hauler) {
            static const WardPoint rounds[]={wardDepot,wardMarket,{46,44},wardDepot,wardForge};
            target=rounds[beat%5u];
        } else {
            static const int du[]={0,2,-2,1,-1},dv[]={0,1,1,-2,2};
            const int k=int(beat%5u);
            target={target.u+du[k],target.v+dv[k]};
        }
        potter=true;
    }
    (void)potter; // 2.2.20: no longer turns them about (the watch below)
    // 2.2.11 (CookOrders.inl): a cook handed an ingredient goes to the station, works it and
    // walks back to the traveler with the dish, whatever the hour's routine says.
    // Patch 733 (SupplyRuns.h): where this cook's town keeps its market stalls and its depot.
    if(role==Baker || role==Keeper || role==Merchant)
        ambush::supply::seen(w,*c,role,place(p,base,WardPoint{72,13}),place(p,base,wardDepot),p.cx,p.cy);
    const bool cookOrder=cookorders::steer(w,*c,p,base,role,target,*out);
    const bool meal=!cookOrder && (same(target,wardBakerSeat) || same(target,wardSmithSeat));
    const bool guest=meal || same(target,wardSeatA) || same(target,wardSeatB) ||
        (role==Apprentice && same(target,wardInn)) || (role==Merchant && same(target,{46,44}));
    int supper=-1;
    if(guest && c->m_opponentId==0 && c->m_entityData.hp>0) {
        supper=claimSupper(w,*c,p,role,*out);
        if(supper>=0)target=supperStop(p,supper).stand;
    } else leaveSupper(w,*c,p,*out);
    // 2.2.222 (InnRooms.h clearOfDesk): nobody but the keeper waits between the front desk and the key cabinet.
    bool arrived=alreadySeated(w,*c,p,supper) || approach(*c,w,out,inns::clearOfDesk(p,role,Keeper,target));
    // 2.2.222: at the front desk the keeper stands square to it, facing the door and whoever comes to the counter.
    if(arrived && role==Keeper && inns::applies(p) && same(target,inns::deskSide(p)) && !c->m_opponentId) {
        const WardPoint side=inns::deskSide(p);
        const Point at=place(p,base,side),door=place(p,base,inns::at(side.u-44,10));
        c->m_entityData.rotation[2]=std::atan2(-float(door[0]-at[0]),float(door[1]-at[1]))*57.29578f;
    }
    if(arrived && supper>=0)settleForSupper(w,*c,p,base,supper,*out);
    const bool fixCart=role==PitPorter && same(target,wardDepot);
    const bool fixLamp=role==Lampwright && same(target,{46,43});
    if (arrived && decision==role && repairDay!=w.m_day && (fixCart || fixLamp) && w.m_clock>=retryRepair) {
        std::set<Zone*> zones;
        bool ready=true;
        auto fit=[&](WardPoint at,int h,const plasma::Vector<3,unsigned char> &color) {
            if (!paint(w,*out,p,base,at,h,BlockBuilding,color,&zones)) ready=false;
        };
        if (fixCart) {
            for (int u=94;u<=97;++u) fit({u,33},1,{116,82,50});
            for (int u:{94,97}) fit({u,33},2,{89,99,105});
        } else {
            fit({43,41},8,{79,73,67});
            // The socket supports one continuous glazed model below the ceiling.
        }
        auto completed=[&] {
            const auto key=disputeKey(p.cx,p.cy);
            RepairNote note;
            if(!repairNote(w,key+"/sponsor",note) || note.day!=w.m_day || note.role!=role) {
                note={};note.day=w.m_day;note.role=role;
            }
            return saveRepair(w,zones,key+"/finished",note);
        };
        if (ready && completed()) {
            repairDay=w.m_day;
            workSound(*out,*c,SoundCraft,.22f);
        } else retryRepair=w.m_clock+5000;
    }
    if (role==Merchant) {
        auto &batch=stock->m_market;
        if (arrived) stockPlace=arriveAtMarketStop(stockPlace,marketStop);
        if (stockPlace!=batch.place) {
            batch.place=stockPlace;
            pendingStallSave=true;
            stock->m_modified=true;
        }
        auto offset=c->m_entityData.position-c->m_entityData.origin;
        if (checkpointCart(batch,float(offset[0]),float(offset[1]))) stock->m_modified=true;
    }
    if(role==Wayfarer) {
        auto &e=c->m_entityData;
        if(lament && hour>=18 && hour<20 && arrived) {
            if(e.currentAbility!=AbilitySit){e.currentAbility=AbilitySit;e.timeSinceAbility=0;}
        } else if(e.currentAbility==AbilitySit) e.currentAbility=AbilityNone;
    }
    if (arrived && role==Hauler && stock && !freightHand) {
        if (same(target,wardDepot) && staffed && !rain && !threatened && needsDelivery(stock->m_market,marketWatch(w.m_day,w.m_time)))
            carrying=true;
        if (!same(target,wardDepot) && carrying) {
            deposit(w,*stock,marketStop,rain || !staffed);
            if (!needsDelivery(stock->m_market,marketWatch(w.m_day,w.m_time))) carrying=false;
        }
    }
    const bool movingGoods=role==Merchant && stock && stock->m_market.units>0 &&
        onCart(stockPlace);
    int flags=(carrying || movingGoods)?HasLoad:0;
    if(role==Wayfarer && lament && hour>=18 && hour<20)flags|=HasLoad|(lastStand?HasStock:0);
    if(role==Guard) {
        int word=redwatch::news(w,p);
        if(word==1)flags|=HasLoad;
        if(word==2)flags|=HasStock;
        // For the guard this bit means a raided border (disputes belong to the porter and lampwright).
        if(threatened)flags|=InDispute;
    }
    if (disputant(role)) {
        if (decision>=0) flags |= role==decision?HasStock:CarryingBowl;
        // A broken cart and a broken lamp on the same morning is an occasional town
        // matter, not something waiting in the square on every visit: one day in three.
        const bool troubleDay=landHash(p.key,w.m_day,0x4453)%3u==0;
        if (arrived && hour>=9 && hour<16 && decision<0 && troubleDay) flags |= InDispute;
    }
    if (arrived && meal && supper>=0) flags|=AtInn|AtSupper;
    if (role==Keeper && same(target,wardTableSide)) flags|=CarryingBowl;
    if (arrived && role==Keeper && same(target,wardPotSide))flags|=AtWork;
    if (arrived && (supper>=0 || role==Keeper||
        (role==Merchant && same(target,{46,44})))) flags|=AtInn;
    if (arrived && staffed && !rain && role==Merchant && stockPlace==OnDisplay &&
        same(target,wardMarket) && stock && stock->m_market.units) flags|=HasStock;
    if (arrived && role==Scout && same(target,lampDesk()) && !c->m_opponentId) {
        // The native ward rotation swaps local axes. Face the actual sample
        // board on the south wall from either street plan.
        const float dx=float(Fixed(p.cx+7)+.5f-c->m_entityData.position[0]);
        const float dy=float(Fixed(p.cy-11)+.5f-c->m_entityData.position[1]);
        c->m_entityData.rotation[2]=std::atan2(-dx,dy)*57.29578f;
        const int clock=(w.getClock()&0x3fffffff)+int(c->m_id&511);
        const int beat=clock%7800;
        flags|=AtWork|HasStock;
        if(beat<900)flags|=HasLoad;
        if(beat>=900 && beat<1450 && clock/7800!=lastAssayTap) {
            lastAssayTap=clock/7800;
            const Point chip{Fixed(p.cx+7)+.5f,Fixed(p.cy-12)+.5f,Fixed(base+2)+.4f};
            ServerUpdates::SoundPacket tap;tap.position=chip;tap.sound=workshop::Iron;tap.volume=.21f;tap.pitch=1.13f;
            out->sounds.push_back(tap);puff(*out,chip,{.61f,.56f,.48f,.7f});
        }
    }
    if (arrived && same(target,residents[role].origin)) flags|=AtWork;
    if (rain || !staffed || (role==Merchant && stockPlace!=OnDisplay)) flags|=Sheltered;
    if (role==Merchant || role==Smith) {
        const int mark=c->m_entityData.questZone[2]&0xffff0000;
        if(orders::remembers(mark)){regularMark=mark;counterRead=true;}
        else if(!counterRead) {
            const int restored=lastSeller(w,p,role);
            if(restored!=-1){regularMark=restored;counterRead=true;}
        }
    }
    if(cookOrder) flags=cookorders::work(w,*c,p,base,role,arrived,flags,*out);
    if(freightHand)flags&=~AtWork; // A worker on foot never publishes an attached barrow.
    c->m_entityData.questZone[2]=regularMark|(flags<<8)|role;
    if (role==Merchant && stock) {
        const int look=stock->m_market.units*4 + stockPlace;
        if (look!=stockLook || workBeat>=9000) {
            dressStall(w,*out,p,base,stock->m_market.units,stockPlace);
            stockLook=look;
            // Publish the stock location and the newly painted trays in the same zone blob.
            // A failed write remains dirty for the next work beat and normal zone saves.
            if (pendingStallSave && commit(w,*stock)) pendingStallSave=false;
        }
    }
    if (workBeat>=9000) {
        workBeat=0;
        if (role==Smith && arrived && !c->m_opponentId && same(target,wardForge)) {
            workSound(*out,*c,workshop::Iron,.54f);
            // Revision 7: the forge stack smokes while the smith works.
            if(organic::active(p)) puff(*out,place(p,base,{82,55})+Point(0,0,14),{.45f,.44f,.42f,.65f});
        }
        if (role==Mender && (rain || (arrived && same(target,wardFence)))) {
            // A wet joint drops two rails onto the grass. Alo has to return to lift them back.
            const plasma::Vector<3,unsigned char> rail(111,74,44);
            for (int u=91;u<=92;++u) {
                paint(w,*out,p,base,{u,38},2,rain?BlockAir:BlockBuilding,rail);
                paint(w,*out,p,base,{u,37},1,rain?BlockBuilding:BlockAir,rail);
            }
            if (!rain) workSound(*out,*c,SoundMenuDropItem,.14f);
        }
        if (arrived && role==Keeper && same(target,wardPotSide))
            puff(*out,place(p,base,{35,49})+Point(0,0,3),{.83f,.81f,.74f,.43f});
        if (arrived && same(target,wardOven) && role==Baker) {
            const Point chimney=place(p,base,{wardOven.u+5,wardOven.v-4})+Point(0,0,13);
            puff(*out,chimney,{.60f,.59f,.56f,.6f});
        }
    }
    // 2.2.11 (the player: "Give npc's things to do so they don't feel so robotic"): a revision-7 guard
    // at the gate or the square, or the scout at the morning post, keeps watch: every 4-8 s they
    // turn to look another way (up the street, along the wall, back over the square).
    // 2.2.20 (the player: "A lot of npc's still do animations in place for no reason"): only those on watch.
    // The apprentice, mender, porter and lampwright (2.2.17's potterers) no longer turn about on the
    // spot every few seconds; they walk to their next spot every game ten minutes and stand there.
    if(organic::active(p) && arrived && !c->m_opponentId && c->m_entityData.hp>0 &&
       ((role==Guard && (same(target,wardGate) || same(target,wardSquare))) || (role==Scout && same(target,scoutPost(p))))) {
        lookClock-=200;
        if(lookClock<=0) {
            // 2.2.21: hashed with the watcher's own id too, so two guards never turn as one.
            const unsigned turn=landHash(p.key^0x6c6f6f6bu^landHash(unsigned(c->m_id)^unsigned(c->m_id>>32),role,0x7761),int(w.getClock()/4000),role);
            lookClock=4000+int(turn%4000u);
            lookYaw=float(int((turn>>12)%8u)*45-180+int((turn>>16)%21u)-10);
        }
        c->m_entityData.rotation[2]=lookYaw;
    }
    // The smith uses normal Alpha vendor inventory only while at the forge.
    if (role==Smith) {
        c->m_entityData.classType=(arrived && same(target,wardForge))?ClassWeaponVendor:ClassSmith;
    }
    return true;
}
} // namespace

#include "CookOrders.inl"

namespace {
constexpr int HouseholdTag=orders::FamilyTag;
enum Handwork { Gardener=orders::GardenTrade, LinenWeaver=orders::LinenTrade, Cooper=orders::CooperTrade,
                Ovenkeeper=orders::OvenTrade, Ostler=orders::StableTrade };
enum HouseActivity { Home, Counter, Errand, Supper, RainShelter };

#include "HouseholdPurchases.inl"
#include "SettlementCounters.inl"

// 2.2.8 (the player: "a bunch of npcs ... stuck on each other all walking the same way"): Alpha
// creatures do not push each other apart, so two households given the same step walk inside
// one another. Host only: each walking household of a revision-7 town notes its 2-block cell
// for the current 0.7 s tick; one that finds another walker less than a block away (and has
// the higher id, so one of the pair always keeps going) gives way for a moment.
struct StreetCrowd {
    const World *world=nullptr;
    unsigned tick=0;
    std::unordered_map<long long,std::vector<long long>> now,before;
};
StreetCrowd &streetCrowd() { static StreetCrowd crowd; return crowd; }
long long crowdCell(int x,int y) { return (static_cast<long long>(x>>1)<<32)^static_cast<long long>(unsigned(y>>1)); }
bool walkerAhead(World &w,Creature &c)
{
    auto &k=streetCrowd();
    const unsigned tick=unsigned(w.m_clock)/700u;
    if(k.world!=&w || tick!=k.tick) {
        if(k.world==&w && tick==k.tick+1u) k.before.swap(k.now); else k.before.clear();
        k.now.clear(); k.world=&w; k.tick=tick;
    }
    const auto &at=c.m_entityData.position;
    const int x=int(at[0]),y=int(at[1]);
    bool ahead=false;
    for(const auto *cells:{&k.now,&k.before}) {
        for(int dx=-2;dx<=2 && !ahead;dx+=2) for(int dy=-2;dy<=2 && !ahead;dy+=2) {
            const auto found=cells->find(crowdCell(x+dx,y+dy));
            if(found==cells->end()) continue;
            for(long long id:found->second) {
                if(id>=c.m_id) continue;
                const auto *other=w.creatureByID(id);
                if(!other || other->m_entityData.hp<=0) continue;
                const plasma::Vector<3,float> gap(other->m_entityData.position-at);
                if(std::fabs(gap[2])<2.f && gap[0]*gap[0]+gap[1]*gap[1]<.85f*.85f) { ahead=true; break; }
            }
        }
    }
    auto &mine=k.now[crowdCell(x,y)];
    if(std::find(mine.begin(),mine.end(),c.m_id)==mine.end()) mine.push_back(c.m_id);
    return ahead;
}

// 2.2.9 (the player: "NPCs stand around doing nothing ... Same for ALL NPCs"): households standing at
// an errand's end (the lane in front of a door, a stroll's end) find a neighbour standing there
// too and talk, face to face, taking turns (HouseholdOrders.h Chatting / ChatListening; the client
// gestures for the speaker). Host only, revision-7 towns: a registry of who stands where by
// 4-block cell for the current and the previous 0.7 s tick, one lookup per household step.
struct ErrandTalk {
    const World *world=nullptr;
    unsigned tick=0;
    std::unordered_map<long long,std::vector<long long>> now,before;
};
ErrandTalk &errandTalk() { static ErrandTalk talk; return talk; }
long long talkCell(int x,int y) { return (static_cast<long long>(x>>2)<<32)^static_cast<long long>(unsigned(y>>2)); }
const Creature *errandPartner(World &w,Creature &c)
{
    auto &k=errandTalk();
    const unsigned tick=unsigned(w.m_clock)/700u;
    if(k.world!=&w || tick!=k.tick) {
        if(k.world==&w && tick==k.tick+1u) k.before.swap(k.now); else k.before.clear();
        k.now.clear(); k.world=&w; k.tick=tick;
    }
    const auto &at=c.m_entityData.position;
    const int x=int(at[0]),y=int(at[1]);
    const Creature *best=nullptr;float nearest=3.2f*3.2f;
    for(const auto *cells:{&k.now,&k.before})
        for(int dx=-4;dx<=4;dx+=4) for(int dy=-4;dy<=4;dy+=4) {
            const auto found=cells->find(talkCell(x+dx,y+dy));
            if(found==cells->end()) continue;
            for(long long id:found->second) {
                if(id==c.m_id) continue;
                const auto *other=w.creatureByID(id);
                if(!other || other->m_entityData.hp<=0) continue;
                const plasma::Vector<3,float> gap(other->m_entityData.position-at);
                const float d=gap[0]*gap[0]+gap[1]*gap[1];
                if(std::fabs(gap[2])<2.f && d>.5f && d<nearest) {nearest=d;best=other;}
            }
        }
    auto &mine=k.now[talkCell(x,y)];
    if(std::find(mine.begin(),mine.end(),c.m_id)==mine.end()) mine.push_back(c.m_id);
    return best;
}

class HouseholdWalk final : public Behavior {
public:
    HouseholdWalk(TownPlan town,WardHouse house,int row,int grade,unsigned seed,int trade,bool regional,int code,int lift=0)
        : town(town),house(house),row(row),grade(grade),lift(lift),seed(seed),trade(trade),order(town,house,trade,code) {
        // 2.2.8: this household's own walking line, lane and minutes past the hour (revision 7).
        pace=landHash(seed^0x70616365u,house.u,house.v);
        // Patch 731 (the player, 2026-12-09, of a grand capital: "They're all basically gravitating towards this
        // single spawn ... they just walk into each other and don't do anything. All the npc's here are
        // basically just stuck in big single groups"): every household of a town ends its errand on the
        // ward lane by the square, which in a town is a street away, and in a capital fourteen hundred
        // blocks across was one spot for three thousand households. A wide capital's households keep to
        // their own quarter: each walks its own length of its own street and comes home, and none makes
        // the market trip to a counter half a mile off.
        ownQuarter=organic::active(town) && town.size==Capital && town.extent>=GrandExtent;
        const WardPoint home{house.u,house.v};
        WardPoint work=trade==Ostler || trade==Cooper ? WardPoint{75,42} : WardPoint{47,17};
        if(regional && trade==LinenWeaver)work={45,43}; // Carry clean linen to the inn.
        if(regional && trade==Ostler)work={96,29}; // Meet harness and freight at the depot.
        if(trade==Gardener)work={wardMarket.u+1,wardMarket.v+2};
        if(trade==Cooper)work={wardForge.u+2,wardForge.v-1};
        auto entry=(buyer() || regional)?door(work):work.v>30?WardPoint{76,37}:WardPoint{46,19};
        if(!buyer()) {
            // 2.2.6: a delivery is handed over on the doorstep. Every household in town used
            // to end its errand on one block inside the bakery (or the inn) and stand there for
            // up to two hours, so a dozen people piled into that room. Now each waits at its
            // own spot on the lane in front of that door (outdoors, an 11 x 3 spread) and
            // leaves after a short call (see dwell in Update).
            const unsigned spread=landHash(seed^0x64726f70u,house.u,house.v);
            work={laneU(town,entry)+int(spread%11u)-5,27+int((spread>>5)%3u)};
            entry=work;
            // 2.2.39 (the player: a hamlet with "nobody visibly working"): a hamlet's or village's
            // coopers have no forge to call at; they split and saw at the ward woodyard
            // (WollayWard.h wardYardVoxel), each at one of its three stands, and it is their
            // day's work spot (porchIndex below), so the yard is worked through the day.
            if(organic::active(town) && trade==Cooper && wardWoodyard(town) && wardShuffled(town)) {
                work=wardYardStand(int((seed>>4)%3u));
                entry={work.u,23};
                yardWork=true;
            }
        }
        // Join the actual doorstep and central avenue. The same route returns
        // home in reverse, including when rain interrupts an errand.
        const int sidewalk=buyer()?(house.u<0?-16:16):0;
        points.push_back(home);
        auto leg=[&](WardPoint target) {
            const auto a=points.back();
            int steps=(std::max)(1,(std::max)(std::abs(a.u-target.u),std::abs(a.v-target.v))/18+1);
            for(int i=1;i<=steps;++i) {
                WardPoint p{a.u+(target.u-a.u)*i/steps,a.v+(target.v-a.v)*i/steps};
                if(!same(points.back(),p))points.push_back(p);
            }
        };
        auto follow=[&](int u0,int u1,const auto &center) {
            const int sign=u1>=u0?1:-1;
            for(int u=u0;magnitude(u-u0)<magnitude(u1-u0);u+=sign*6)leg({u,center(u)});
            leg({u1,center(u1)});
        };
        if(organic::active(town)) {
            // Revision 7: out of the front door, along the house's own street and the
            // streets it leaves, round the tower and up the ward lane (OrganicTown.h).
            if(const auto *lot=organic::lotAt(town,house.u,house.v)) {
                streetU=lot->street.u;streetV=lot->street.v;
                if(settlement::isShop(trade) || trade==Ovenkeeper || trade==Ostler) {
                    // 2.2.8: a keeper works inside, behind the counter across the room
                    // (TradeFronts.h), and goes out round its end to the door.
                    auto spot=[&](int a,int b){return houseSpot(house,{house.u+a,house.v+house.front*b});};
                    // (Patch 725: a stable's keeper passes the counter's end inside the aisle, between it
                    // and the loose boxes' rail; TradeShells.h stallVoxel.)
                    const int past=house.kind==WardBuilding::Stable && shells::stalled(house.halfU,house.halfV)?2:3;
                    points[0]=spot(0,trade::keeperRow(house));
                    points.push_back(spot(past,trade::keeperRow(house)));
                    points.push_back(spot(past,trade::counterRow(house)+1));
                    insideCount=3;porchIndex=0;
                } else if(interiors::applies(town,house)) {
                    // 2.2.9 (house-interiors; the player: "people standing inside"): the household walks
                    // its own rooms (HomeInteriors.h) to its table, its hearth and its bed, through
                    // the doorways and up the stair, instead of standing in the middle of the floor.
                    const auto &rooms=interiors::layout(town,house,1u|landHash(town.key,house.u,house.v),seed);
                    if(rooms.active && !rooms.nodes.empty()) {
                        const interiors::Frame frame(town,house);
                        points.clear();
                        for(const auto &n:rooms.nodes) {
                            points.push_back(WardPoint{});   // only the world spot below is used inside
                            inner.push_back({frame.x0,frame.y0,frame.ox(n.x+.5f,n.y+.5f),frame.oy(n.x+.5f,n.y+.5f),n.s-1,n.parent});
                        }
                        // The walk's own nearest-point rejoin and its streaming stops read the plan
                        // points: give each inside node its plan column.
                        for(size_t i=0;i<rooms.nodes.size();++i)
                            points[i]=houseSpot(house,{house.u+rooms.nodes[i].x,house.v+house.front*rooms.nodes[i].y});
                        insideCount=porchIndex=int(points.size());
                        bedAt=rooms.bed.node;seatAt=rooms.seat.node;hearthAt=rooms.hearth.node;
                        auto spot=[&](const interiors::Piece &p,Spot &s) {
                            s.bx=frame.x0;s.by=frame.y0;s.ox=frame.ox(p.x,p.y);s.oy=frame.oy(p.x,p.y);s.set=true;
                        };
                        if(rooms.bed.piece>=0) spot(rooms.pieces[size_t(rooms.bed.piece)],bedSpot);
                        if(rooms.seat.piece>=0) spot(rooms.pieces[size_t(rooms.seat.piece)],seatSpot);
                        if(hearthAt>=0) {
                            const float dx=frame.dx(rooms.hearth.fx,rooms.hearth.fy),dy=frame.dy(rooms.hearth.fx,rooms.hearth.fy);
                            hearthYaw=std::atan2(-dx,dy)*57.29578f;
                        }
                        if(rooms.smokeZ>0) {
                            smokeX=frame.x0;smokeY=frame.y0;
                            smokeOx=frame.ox(rooms.smokeX+.5f,rooms.smokeY+.5f);smokeOy=frame.oy(rooms.smokeX+.5f,rooms.smokeY+.5f);
                            smokeZ=rooms.smokeZ;
                        }
                        if(rooms.table>=0) {
                            const auto &t=rooms.pieces[size_t(rooms.table)];
                            order.tableAt(frame.cx(t.x,t.y),frame.cy(t.x,t.y));
                        }
                    }
                }
                points.push_back(lot->door);
                // A hamlet or village gardener works the strip behind the cottage by day
                // (OrganicFrontage.inl lays it): round the side of the house and back.
                // 2.2.17: only the farmland quarter's cottages work a field (FarmPlots.h plotFor),
                // and the walk goes in by the field's gate, in front of its middle, instead of
                // across the rail fence.
                const auto plot=farm::plotFor(town,house,seed);
                if(trade==Gardener && farm::designated(town)) {
                    const auto farmstead=farm::fields(town);
                    if(farmstead.half) {
                        const WardPoint gate{farmstead.u,farmstead.v+farmstead.front*(farmstead.depth+2)};
                        const int dx=gate.u-lot->street.u,dy=gate.v-lot->street.v;
                        // Local growers follow the verge to the central track. Other
                        // households stay on their normal route to the square.
                        if(dx*dx+dy*dy<=42*42) {
                            bool clear=true;const int steps=(std::max)(magnitude(dx),magnitude(dy));
                            for(int i=1;i<=steps && clear;++i) {
                                const WardPoint at{lot->street.u+dx*i/steps,lot->street.v+dy*i/steps};
                                if(organic::civicLot(town,at.u,at.v,0) || organic::links(town)->wet(at.u,at.v))clear=false;
                                for(const auto &other:organic::lots(town).lots)
                                    if(at.u>=other.lo[0] && at.u<=other.hi[0] && at.v>=other.lo[1] && at.v<=other.hi[1]) { clear=false;break; }
                            }
                            if(clear) {
                                points.push_back(lot->street);points.push_back(gate);
                                points.push_back({farmstead.u,farmstead.v});
                                porchIndex=int(points.size())-1;fieldWork=true;
                                points.push_back(gate);points.push_back(lot->street);points.push_back(lot->door);
                            }
                        }
                    }
                } else if(trade==Gardener && plot.has) {
                    const int w=house.halfU,d=house.halfV,depth=plot.depth;
                    const int side=(seed&2)?-1:1; // away from the working yard
                    auto spot=[&](int a,int b){return houseSpot(house,{house.u+a,house.v+house.front*b});};
                    const WardPoint way[]={spot(side*(w+4),d+2),spot(side*(w+4),-d-3),spot(0,-d-3),spot(0,-d-5-depth/2)};
                    const int floorHere=grade-lift-terraceAt(town,streetU,streetV);
                    bool level=true;
                    for(const auto &q:way) level=level && magnitude(floorHere+terraceAt(town,q.u,q.v)-grade)<=1;
                    if(level) {
                        for(const auto &q:way)points.push_back(q);
                        porchIndex=int(points.size())-1;
                        fieldWork=true;
                        points.push_back(way[2]);points.push_back(way[1]);points.push_back(way[0]);points.push_back(lot->door);
                    }
                }
                // 2.2.11: the world step one block along the house front, for the few paces a
                // household takes between bouts of work at its door or along its field rows.
                {
                    const auto a=houseSpot(house,{house.u+1,house.v}),b=houseSpot(house,{house.u,house.v});
                    alongX=wardX(town,a)-wardX(town,b);alongY=wardY(town,a)-wardY(town,b);
                }
                // 2.2.8: every household used to walk the very same columns of the shared
                // streets and of the aprons round the tower, so all those leaving at one hour
                // walked inside one another. Each now keeps its own line: up to two blocks to
                // one side of a street's centre (never nearer than 1.5 to its edge), zero to
                // three blocks further out round the tower, and its own row of the ward lane.
                auto route=organic::routeToSquare(town,*lot);
                if(ownQuarter && route.size()>2) {
                    const float want=float(36+int((pace>>9)%112u));
                    float run=0.f;size_t keep=1;
                    for(size_t i=1;i<route.size();++i) {
                        if(std::hypot(float(route[i].u),float(route[i].v))<150.f) break;   // never into the citadel
                        run+=std::hypot(float(route[i].u-route[i-1].u),float(route[i].v-route[i-1].v));
                        keep=i;
                        if(run>=want) break;
                    }
                    route.resize(keep+1);
                }
                const auto &streets=organic::net(town);
                const int laneV=int((pace>>6)%3u)-1;
                auto spread=[&](size_t i) {
                    WardPoint q=route[i];
                    if(magnitude(q.u)<=27 && magnitude(q.v)<=25) {
                        // The square (the tower is |u|,|v| < 14): only ever further out.
                        const int out=int((pace>>3)%4u);
                        if(magnitude(q.u)>=16) q.u+=q.u>0?out:-out;
                        if(magnitude(q.v)>=16) q.v+=q.v>0?out:-out;
                        return q;
                    }
                    if(q.u==0 && q.v==28) {q.v+=laneV;return q;} // the ward lane mouth
                    const auto &a=route[i?i-1:i],&b=route[i+1<route.size()?i+1:i];
                    const float du=float(b.u-a.u),dv=float(b.v-a.v),length=std::sqrt(du*du+dv*dv);
                    if(length<=0.f) return q;
                    for(int side=int(pace%5u)-2;side!=0;side+=side>0?-1:1) {
                        const WardPoint p{q.u+int(std::lround(-dv/length*side)),q.v+int(std::lround(du/length*side))};
                        if(streets.nearest(p.u,p.v)<=-1.5f) return p;
                    }
                    return q;
                };
                for(size_t i=0;i<route.size();++i) {
                    const WardPoint q=spread(i);
                    leg(q);
                    if(!i) streetIndex=int(points.size())-1;
                    if(squareIndex<0 && magnitude(route[i].u)<=27 && magnitude(route[i].v)<=25)
                        squareIndex=int(points.size())-1;
                }
                if(ownQuarter) {
                    // (Patch 731: the far end of its own walk stands for the lane and the errand's door.)
                    laneIndex=int(points.size())-1;
                    pointCount=int(points.size());
                    return;
                }
                // The lane is laid as planned; the door and the work spot are ward points of
                // the same building, so neither leg mixes the two.
                leg({laneU(town,entry),28+laneV});
                laneIndex=int(points.size())-1;
                if(!same(points.back(),entry))points.push_back(entry);
                leg(work);
                pointCount=int(points.size());
                if(yardWork) {porchIndex=pointCount-1;fieldWork=true;}
                return;
            }
        }
        const auto back=backOfHouse(town,house);
        // Traders still open the public counter. Some household workers haul
        // their loads along the shorter back lane, returning through its door.
        rearWalk=back.open && house.kind==WardBuilding::Cottage && house.shop<0 && !buyer() && (seed&4);
        leg({house.u,house.v+(rearWalk?-1:1)*house.front*(house.halfV+1)});
        const int join=!town.houseLanes?sidewalk:row==0?(house.u<0?-16:16):0;
        if(rearWalk) {
            const int cross=house.u<0?(back.bay+1)*town.spacing:back.bay*town.spacing;
            follow(house.u,cross,[&](int u){return back.center(u);});
            if(!row && cross==0) {
                // The square's tower occupies the original road center.
                const int rim=back.row<0?-16:16;
                leg({0,rim});leg({-16,rim});leg({-16,16});leg({0,16});leg({0,28});
            } else {
                leg({cross,houseRowCenter(town,cross,row)});
                follow(cross,join,[&](int u){return houseRowCenter(town,u,row);});
            }
        } else if(town.houseLanes && row) {
            follow(house.u,join,[&](int u){return houseRowCenter(town,u,row);});
        } else {leg({house.u,row});leg({join,row});}
        if(town.houseLanes && !same(points.back(),{0,28})) {
            if(row<0) {
                // Stay on the bridge centerline, then take the western apron
                // between the guild threshold, fountain and open tower stair.
                leg({0,-16});leg({-16,-16});leg({-16,16});leg({0,16});
            } else if(!row) {leg({join,16});leg({0,16});}
            leg({0,28});
        } else if(!town.houseLanes)leg({join,28});
        leg({laneU(town,entry),28});laneIndex=int(points.size())-1;leg(entry);leg(work);
        pointCount=int(points.size());
    }
    // An afternoon stroll ends out on the lane; only a buyer's morning trip goes in to the counter.
    int strollEnd() const { return buyer()?laneIndex:pointCount-1; }
    // 2.2.9 (house-interiors): the rooms are a tree of waypoints hung off the doorstep (index
    // doorIndex); the street walk is the chain beyond it. One step from a toward b.
    int doorIndex() const { return inner.empty()?1:int(inner.size()); }
    int parentOf(int i) const {
        const int D=int(inner.size());
        if(i<D) return inner[size_t(i)].parent<0?D:inner[size_t(i)].parent;
        return i-1;
    }
    int toward(int a,int b) const {
        const int D=int(inner.size());
        if(a>=D && b>=D) return a<b?a+1:a-1;
        int prev=-1;
        for(int k=b,guard=0;guard<64;++guard) {
            if(k==a) return prev;
            if(k==D) break;
            prev=k;k=parentOf(k);
        }
        return parentOf(a);
    }
    // Where at home: in bed at night, at the hearth for breakfast and to cook supper, at the
    // table otherwise.
    int homeStation(int hour) const {
        if(inner.empty()) return 0;
        if((hour<6 || hour>=21) && bedAt>=0) return bedAt;
        if((hour==6 || hour==17) && hearthAt>=0) return hearthAt;
        return seatAt>=0?seatAt:0;
    }
    struct Spot { int bx=0,by=0; float ox=0,oy=0; bool set=false; int zx=0,zy=0,index=-1; };
    // Take the bed or the stool at a spot (the zone's seat rule then holds the walker on it).
    Zone::Object *furniture(World &w,Spot &s,int type) {
        const Fixed wx=Fixed(s.bx)+s.ox,wy=Fixed(s.by)+s.oy;
        Zone *z=w.zone(int(wx)/256,int(wy)/256);
        if(!z) return nullptr;
        auto fits=[&](const Zone::Object &o){
            return o.type==type && std::fabs(float(o.position[0]-wx))<.3f && std::fabs(float(o.position[1]-wy))<.3f;
        };
        if(s.index>=0 && s.zx==z->m_position[0] && s.zy==z->m_position[1] && s.index<int(z->m_objects.size()) &&
           fits(z->m_objects[size_t(s.index)])) return &z->m_objects[size_t(s.index)];
        for(size_t i=0;i<z->m_objects.size();++i) if(fits(z->m_objects[i])) {
            s.zx=z->m_position[0];s.zy=z->m_position[1];s.index=int(i);
            return &z->m_objects[i];
        }
        return nullptr;
    }
    bool claim(World &w,Creature &c,ServerUpdates &out,Spot &s,int type) {
        auto *o=furniture(w,s,type);
        if(!o) return false;
        if(o->occupantId && o->occupantId!=c.m_id && w.creatureByID(o->occupantId)) return false;
        if(o->occupantId!=c.m_id) {
            o->occupantId=c.m_id;
            out.objects.emplace_back(plasma::Vector<3,int>{s.zx,s.zy,s.index},*o);
        }
        return true;
    }
    bool occupying(World &w,const Creature &c) {
        Spot *s=at==bedAt && bedSpot.set ? &bedSpot : at==seatAt && seatSpot.set ? &seatSpot : nullptr;
        if(!s) return false;
        auto *o=furniture(w,*s,s==&bedSpot?int(StaticObjectBed):int(StaticObjectStool));
        return o && o->occupantId==c.m_id;
    }
    // At a station: lie down, sit, or tend the fire (the stack smokes while the pot is on).
    void settleIndoors(World &w,Creature &c,ServerUpdates &out,int elapsed) {
        auto &e=c.m_entityData;
        // 2.2.17 (NightService.h): woken by a traveler, they stay up beside the bed a while.
        if(at==bedAt && bedSpot.set) { if(c.m_awakeMs<=0 && claim(w,c,out,bedSpot,StaticObjectBed)) e.currentAbility=AbilitySleep; return; }
        if(at==seatAt && seatSpot.set) { if(claim(w,c,out,seatSpot,StaticObjectStool)) e.currentAbility=AbilitySit; return; }
        if(e.currentAbility==AbilitySit || e.currentAbility==AbilitySleep) e.currentAbility=AbilityNone;
        if(at!=hearthAt) return;
        e.rotation[2]=hearthYaw;
        cookClock+=elapsed;
        if(smokeZ>0 && cookClock>=7000+int(seed%2500)) {
            cookClock=0;
            puff(out,Point(Fixed(smokeX)+smokeOx,Fixed(smokeY)+smokeOy,Fixed(grade+smokeZ)),{.60f,.58f,.55f,.50f});
        }
    }
    Point place(int i) const {
        if(i>=0 && i<int(inner.size())) {
            const auto &n=inner[size_t(i)];
            return {Fixed(n.bx)+n.ox,Fixed(n.by)+n.oy,Fixed(grade+1+n.rise)};
        }
        const auto p=points[i];
        const int x=wardX(town,p),y=wardY(town,p);
        const int base=organic::active(town)?grade-lift-terraceAt(town,streetU,streetV):grade-lift-terrace(town,row);
        int floor=i<=insideCount?grade:wardFloor(town,base,p);
        if(town.houseLanes && i>1) {
            const auto street=streetAt(town,x,y);
            if(street.crossing)floor=base+bridgeLift(street);
        }
        return {Fixed(x)+.5f,Fixed(y)+.5f,Fixed(floor+1)};
    }
    // 2.2.11 (the player: "the ones that should be standing still just walk around instead"): a
    // revision-7 bakery's or stable's keeper serves at the counter all day like any shopkeeper;
    // it used to leave for a two-hour morning errand. Older towns keep that errand.
    bool keepsCounter() const {
        return settlement::isShop(trade) || (organic::active(town) && (trade==Ovenkeeper || trade==Ostler));
    }
    // 14:00-16:59, always at least an hour after the morning errand ends.
    int laterHour() const { return (std::max)(8+int(seed%6)+3,14+int((seed>>3)%3)); }
    // 2.2.8, revision 7: minutes past the hour at which this household sets out on its morning
    // errand and its afternoon stroll (0-45), so a street's households no longer all leave on
    // the stroke of the same hour and walk in step. Older towns keep leaving on the hour.
    int departOffset() const { return organic::active(town)?int((pace>>9)%46u):0; }
    int strollOffset() const { return organic::active(town)?int((pace>>15)%46u):0; }
    // Where a street streamed in mid-errand finds this household: older towns, halfway along
    // the whole walk (in a revision-7 town that is mostly the aprons round the tower that every
    // route shares, so the whole street appeared there at once); revision 7, on its own street,
    // a few steps out from where its door path meets it and short of the square.
    int midway() const {
        if(!organic::active(town) || streetIndex<1 || streetIndex>=pointCount) return pointCount/2;
        const int last=squareIndex>streetIndex?squareIndex-1:ownQuarter?(std::max)(streetIndex,pointCount-2):streetIndex;
        const int span=(std::min)(4,last-streetIndex+1);
        return streetIndex+int((pace>>21)%unsigned(span));
    }
    void openingHours(Spawn &s) const {
        // A street first streamed at noon places workers on the same routine a visitor can follow from dawn.
        auto stop=[&](int minute,int i){
            Creature::ScheduleEntry e;e.time=minute*(Hour/60);e.position=place(i);s.schedule.push_back(e);
        };
        const int door=doorIndex();
        stop(0,homeStation(0));stop(360+int((seed>>7)%42),porchIndex==0?0:door);
        const bool counter=keepsCounter();
        if(!buyer() && !counter) {
            const int start=(8+int(seed%6))*60+departOffset();
            stop(start,midway());stop(start+30,pointCount-1);stop(start+55,midway());stop(start+90,door);
        }
        if(trade!=Ovenkeeper && trade!=Ostler && !counter) {
            const int later=laterHour()*60+strollOffset();
            stop(later,midway());stop(later+20,strollEnd());stop(later+40,midway());stop(later+60,door);
        }
        stop(1080+int((seed>>9)%32),homeStation(18));
    }
    Behavior *clone() override { return new HouseholdWalk(*this); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        if (w->m_client || !out || c->m_entityData.hp<=0) return true;
        // 2.2.15 (the player: NPCs "still just standing around"): a household that ever got an opponent (a
        // blow in a crowd, Alpha's alert when a fight passes its door) stopped its whole day here,
        // because nothing clears a civilian's opponent: it would stand where it was until it despawned.
        // A household keeps still only while its opponent is alive and within 24 blocks; then it lets
        // it go (a guard against that case; the frozen walker seen in game was the set-down below).
        if (c->m_opponentId) {
            Creature *foe=w->creatureByID(c->m_opponentId);
            if (foe && foe->m_entityData.hp>0 &&
                plasma::Vector<3,float>(foe->m_entityData.position-c->m_entityData.position).squaredLength()<24.f*24.f)
                return true;
            // Test only: NOVA_NPC_TRACE notes each release (<trace>.released.tsv).
            if (const wchar_t *trace=_wgetenv(L"NOVA_NPC_TRACE"); trace && *trace) {
                std::ofstream note(std::filesystem::path(std::wstring(trace)+L".released.tsv"),std::ios::app);
                note<<GetTickCount64()<<'\t'<<c->m_id<<'\t'<<std::string(c->m_entityData.name,strnlen(c->m_entityData.name,16))
                    <<'\t'<<c->m_opponentId<<'\t'<<(foe?foe->m_entityData.hp:-1.f)<<'\n';
            }
            c->m_opponentId=0;
            c->m_aggro.clear();
        }
        timer+=ms;
        if (timer<300) return true;
        const int elapsed=timer; timer=0;
        town_work::Measure scheduleTime(town_work::HouseholdRoutine,c->m_id);
        int hour=w->m_time/Hour;
        bool rain=wardRaining(w->m_generationSeed,w->m_day,w->m_time,town.cx,town.cy);
        const int visitHour=8+int(seed%6);
        const bool marketTrip=!ownQuarter && order.read(*w);
        if(!joinedWalk) {
            // A loaded character can have been saved halfway through an errand.
            // Rejoin the nearest authored corner before continuing in either direction.
            const auto here=local(town,c->m_entityData.position);
            int distance=INT_MAX;
            for(int i=0;i<pointCount;++i) {
                int u=points[i].u-here.u,v=points[i].v-here.v,d=u*u+v*v;
                if(d<distance){at=i;distance=d;}
            }
            joinedWalk=true;
        }
        // A counter stays open through the day; its keeper does not run the morning errand.
        const bool counter=settlement::isShop(trade);
        const int minute=w->m_time/(Hour/60),setOut=visitHour*60+departOffset();
        const bool morning=minute>=setOut && minute<setOut+120;
        bool goOut=!keepsCounter() && !rain && morning;
        if(errandDay!=w->m_day){errandDay=w->m_day;errandMask=0;}
        if(errandMask&1)goOut=false; // the morning call is made; home for the rest of the window
        // A cooper calls at the forge every other day, so the smithy never fills with waiting hoopers.
        if(trade==Cooper && ((unsigned(w->m_day)+(seed>>9))&1u))goOut=false;
        const Point home{Fixed(wardX(town,{house.u,house.v}))+.5f,
                         Fixed(wardY(town,{house.u,house.v}))+.5f,Fixed(grade+1)};
        // 2.2.9: a household with rooms is home anywhere inside them.
        const bool atHome=inner.empty() ? beside(c->m_entityData.position,home,1.55f) : at<int(inner.size());
        if(marketTrip) {
            if(atHome && goOut && !order.done(w->m_day))order.prepare(*w,w->m_day);
            if(!order.prepared(w->m_day) || order.carrying() || order.done(w->m_day))goOut=false;
            if(atHome && order.arrive(*w,w->m_day,hour>=18 && hour<21) && trade==Cooper)
                workSound(*out,*c,workshop::Cooper,.36f);
            order.dressHome(*w,*out,house);
        }
        const bool business=trade==Ovenkeeper || trade==Ostler || counter;
        // A second, shorter afternoon trip along the same street keeps the lanes
        // used after the morning errand: a delivery, a visit or a look at the stalls.
        // It never opens a purchase; a buyer goes only once the day's order is home.
        const int strollAt=laterHour()*60+strollOffset();
        const bool stroll=!goOut && !rain && !business && minute>=strollAt && minute<strollAt+60 &&
            (!marketTrip || (order.done(w->m_day) && !order.carrying()));
        if(stroll && !(errandMask&2))goOut=true;
        const bool needsKitchen=marketTrip && (order.carrying() ||
            (morning && !order.prepared(w->m_day)));
        // 2.2.11: in a revision-7 town everyone who works at home goes in for their midday meal
        // (12:00-12:59, at the table), so the street's day has a rhythm: work, lunch, work.
        const bool lunch=organic::active(town) && !business && hour==12;
        // 2.2.14 (the player: people "just stand outside their house ... don't walk around. They don't even
        // go in their house"): in a revision-7 town a household works its door or field two half-hours
        // in five (was three), so it goes in and comes out again through the day.
        const int porchShare=organic::active(town)?2:3;
        bool porch=!goOut && !rain && !needsKitchen && !lunch && hour>=6 && hour<18 &&
            (business || ((w->m_time/(Hour/2)+int(seed%7))%5<porchShare));
        // 2.2.16 (the player, again: "npcs standing at their front door doing weird animation"; the 2.2.15
        // pass traced a household in WorkingDoor, idle pose, still on its step 6 s and more): in a
        // revision-7 town a household that works at home (no counter, no field) only steps out to do
        // one short job at the door - sweeping the step, a few strokes in a row, 8-13 s once it is
        // there - and then goes back in for the rest of that half hour. Field hands keep their rows
        // (a real workplace) and keepers their counters.
        const bool doorChore=organic::active(town) && !business && !fieldWork &&
            trade!=settlement::Weaponsmith && trade!=settlement::Armourer; // the forge's anvil is a workplace
        // 2.2.17 (the player, ~50 times: "NPCs still stand at entrances just doing a weird animation and not
        // moving"): the 2.2.16 door chore was still a figure planted on its doorstep making an empty-handed
        // stroke (no broom model exists) every two seconds, twice in every five half hours of the day, in
        // every house in town. There is no door work any more. In such a half hour a household that
        // works at home steps out along its own street instead, a few doors down, stays 25-50 s (two
        // that meet there talk, as at an errand's end) and walks back in to its table or hearth.
        bool outing=false;
        // 2.2.20: in an older (pre-revision-7) town a household with no counter, field or forge no
        // longer stands on its doorstep working nothing (the hand pose and the reach, the "door chore"):
        // it keeps to its house for that half hour.
        if(porch && !organic::active(town) && !business && !fieldWork) porch=false;
        if(porch && doorChore) {
            porch=false;
            const int slot=w->m_day*48+w->m_time/(Hour/2);
            if(doorSlot!=slot){doorSlot=slot;doorBeat=0;}
            outing=streetIndex>=1 && streetIndex<pointCount && doorBeat<25000+int((seed>>3)%25000u);
        }
        const int end=goOut?(stroll?strollEnd():pointCount-1):outing?midway():porch?porchIndex:homeStation(hour);
        auto &e=c->m_entityData;
        Point next=place(at);
        // 2.2.11 (the player: "the large majority of them just stand still"): at its door or in its
        // field rows a revision-7 household works a spell in one place, then takes a few paces
        // along the front (or down the rows) and works there: 40-75 s a spell, three places.
        // A place it cannot reach within 9 s (a crate, a planter, a traveler) is given up.
        if(porch && at==porchIndex && porchIndex>0 && !business && organic::active(town) && (alongX || alongY) && !yardWork) {
            shiftClock+=elapsed;
            // 2.2.14: 22-40 s a spell (was 40-75), so the paces along the front come oftener.
            const int spell=22000+int((pace>>5)%18000u);
            if(shiftClock>=spell) {
                shiftClock=0;++shiftBout;
                const int reach=fieldWork?(std::min)(3,(std::max)(1,house.halfU-1)):2;
                const int choice=int(landHash(seed^0x73746570u,int(shiftBout),house.u)%3u);
                shiftNow=choice==0?0:choice==1?-reach:reach;
                shiftMiss=0;
            }
            if(shiftNow) next+=Point(Fixed(alongX*shiftNow),Fixed(alongY*shiftNow),Fixed(0));
        } else if(shiftNow) {shiftNow=0;shiftMiss=0;}
        bool there=beside(e.position,next,1.25f);
        // 2.2.15 (the player: NPCs "still standing at their front door"; seen in game: a household frozen on
        // one spot of its upper floor from 08:42 to 16:20, never moving, "heading out"): a waypoint the
        // walker cannot count as reached even after being set down on it twice (its height lies in the
        // stair or a floor, so the body is pushed back up out of reach of beside()'s 2.8-block height
        // test) is taken as reached, and the walk goes on to the next one.
        if(!there && stuckAt==at && setDowns>=2) { there=true; setDowns=0; stuckFor=0; }
        if(there) setDowns=0;
        if(shiftNow && !there) {
            shiftMiss+=elapsed;
            if(shiftMiss>9000) {shiftNow=0;shiftMiss=0;next=place(at);there=beside(e.position,next,1.25f);}
        }
        // Held on the bed or the stool (the zone's seat rule), it is where it meant to be.
        if(!there && !inner.empty() && at==end && occupying(*w,*c)) there=true;
        const bool reached=there && at==end;
        if(goOut && reached) {
            // A short call: 10-25 minutes on the lane, or up to 40 for a buyer at the counter,
            // then home. A buyer served sooner leaves at once (transact below).
            if(arrivedAt<0)arrivedAt=w->m_time;
            int stay=w->m_time-arrivedAt; if(stay<0)stay+=24*Hour;
            const int dwell=(buyer() && !stroll?(trade==Cooper?15:40):10+int((seed>>13)%16))*(Hour/60);
            if(stay>=dwell){errandMask|=stroll?2:1;arrivedAt=-1;}
        } else if(!goOut) arrivedAt=-1;
        if (there && at!=end) { at=inner.empty()?at+(at<end?1:-1):toward(at,end); c->clearPath(); }
        // 2.2.8, revision 7: give way for 0.7-1.6 s to a household walking inside this one,
        // then keep going for at least 4 s whatever is in the way (one of the pair never waits).
        bool giveWay=false;
        if (!there && organic::active(town)) {
            const unsigned now=unsigned(w->m_clock);
            const bool crowded=walkerAhead(*w,*c); // also notes this walker for the others
            if(int(now-yieldUntil)<0) giveWay=true;
            else if(int(now-yieldCalm)>=0 && crowded) {
                yieldUntil=now+700u+(pace>>11)%900u; yieldCalm=yieldUntil+4000u; giveWay=true;
            }
        }
        if (giveWay) {
            c->clearPath(); e.acceleration={0,0,0};
        } else if (!there) {
            // 2.2.9: a walker in its own rooms that cannot make a waypoint in 25 s (a player or a
            // dropped item in the doorway, a missed step on the stair) is set down on it.
            // 2.2.14 (the player: people standing outside their house who "don't even go in"): in a
            // revision-7 town the same holds for the doorstep, the house's own floor point and the
            // street walk, so a door path blocked by a crate, a yard animal or another walker
            // cannot hold a household on its step for the rest of the day. A pace along the front
            // has its own 9 s give-up above and is not counted.
            if(at<int(inner.size()) || (organic::active(town) && !shiftNow)) {
                if(stuckAt==at) stuckFor+=elapsed; else { stuckAt=at;stuckFor=0;setDowns=0; }
                if(stuckFor>25000) { e.position=next;e.velocity={0,0,0};stuckFor=0;++setDowns; }
            } else stuckAt=-1;
            // Shutting in a cold stove should not interrupt an active transaction.
            e.classType=ClassNone;
            if (e.currentAbility==AbilitySit || e.currentAbility==AbilitySleep) e.currentAbility=AbilityNone;
            WalkPathBehavior walk(1.f); walk.m_timer=0; walk.m_path.push_back(next);
            walk.Update(c,w,elapsed,out);
            // 2.2.17: a waypoint the walk gave up on (no headway, WalkPathBehavior) is set down on when
            // nobody is near enough to see it, else passed over for the next one on the way.
            if(WalkPathBehavior::blocked(c,w,next)) {
                if(WalkPathBehavior::unseen(w,next,28.f)) {e.position=next;e.velocity={0,0,0};stuckFor=0;}
                else if(at!=end) {at=inner.empty()?at+(at<end?1:-1):toward(at,end);c->clearPath();}
            }
        } else {
            e.acceleration={0,0,0};
            stuckFor=0; // 2.2.14: a waypoint reached starts the next wait afresh
            if(outing && at==end) doorBeat+=elapsed; // 2.2.17: the time spent out on the street
        }
        // A counter, bakery or stable trades from inside the house: rain keeps its keeper
        // off the step (porch above) but the indoor counter stays open through the day.
        int activity=goOut?Errand:rain && !business?RainShelter:hour<6 || hour>=21?Home:hour>=18?Supper:Counter;
        if(outing) activity=Errand; // 2.2.17: out along the street (said and shown as a short errand)
        if(marketTrip) {
            if(goOut && !stroll && reached && order.transact(*w,*c,*out,w->m_day))goOut=false;
            if(order.carrying())activity=order.regularly()?RegularBringingGoods:CarryingGoods;
            else if(goOut && !stroll)activity=reached?AtTheCounter:TakingOrder;
            else if(atHome && order.servedAt(w->m_day) && hour>=18 && hour<21)activity=EatingSupper;
            else if(atHome && order.stocked())activity=Unpacked;
        }
        if(porch && reached && !order.carrying()) {
            activity=business?orders::OpenStall:orders::WorkingDoor;
            const int facing=rearWalk?-house.front:house.front;
            e.rotation[2]=houseTurned(town,house)?(facing>0?-90.f:90.f):facing>0?0.f:180.f;
            if(yardWork && at==porchIndex) e.rotation[2]=town.turn?90.f:180.f; // 2.2.39: toward the stump (-v)
            const bool forge=organic::active(town) && (trade==settlement::Weaponsmith || trade==settlement::Armourer);
            // 2.2.11: hoeing, hammering hoops and forking hay are steady strokes (the client plays
            // the stroke on each reach, GameControllerRender); the rest keep the slower beat.
            const bool strokes=organic::active(town) && (trade==Gardener || trade==Cooper || trade==Ostler ||
                                                          trade==settlement::Materials);
            // 2.2.16: the door chore strokes steadily (a reach every 2.2-2.8 s) while it lasts.
            const int cadence=doorChore?2200+int(seed%600):forge?2400+int(seed%900):strokes?3000+int(seed%1100):6000+int(seed%3100);
            if(doorChore) doorBeat+=elapsed;
            if(strikeClock+elapsed>=cadence) {
                if(trade==Cooper || trade==Ostler || trade==LinenWeaver) {
                    const int material=trade==Cooper?workshop::Cooper:trade==LinenWeaver?workshop::Linen:SoundCraft;
                    workSound(*out,*c,material,trade==Cooper?.47f:trade==LinenWeaver?.27f:.18f);
                } else if(trade==settlement::Tailor) {
                    workSound(*out,*c,workshop::Linen,.24f);
                } else if(organic::active(town) && (trade==settlement::Weaponsmith || trade==settlement::Armourer)) {
                    // Revision 7 forge: the hammer rings at the anvil, sparks fly and the stack smokes.
                    workSound(*out,*c,workshop::Iron,.5f);
                    ServerUpdates::ParticlePacket spark;spark.position=e.position;spark.position[2]+=Fixed(1.1f);
                    spark.type=ParticleLeaf;spark.acceleration={0,0,.9f};spark.spread=.35f;spark.count=4;
                    spark.size=.05f;spark.color=plasma::Vector<4,float>(1.f,.62f,.18f,1);
                    out->particles.push_back(spark);
                    const auto stack=houseSpot(house,{house.u-house.halfU+2,house.v-house.front*(house.halfV-1)});
                    puff(*out,Point(Fixed(wardX(town,stack))+.5f,Fixed(wardY(town,stack))+.5f,Fixed(grade+house.halfV/2+18)),   // 2.2.9: the stack tops out at 16+d/2
                         {.45f,.44f,.42f,.65f});
                } else if(trade==settlement::Weaponsmith || trade==settlement::Armourer || trade==settlement::Materials) {
                    workSound(*out,*c,SoundCraft,.2f);
                }
                if(organic::active(town) && trade==settlement::Apothecary) {
                    // 2.2.8: the alchemist's stack (TradeShells.h) puffs a coloured smoke while the keeper works.
                    const auto stack=houseSpot(house,shells::alchemistStack(house,1u|landHash(town.key,house.u,house.v)));
                    static const plasma::Vector<4,float> tints[]={{.46f,.80f,.55f,.62f},{.64f,.50f,.84f,.62f},{.88f,.58f,.72f,.62f}};
                    puff(*out,Point(Fixed(wardX(town,stack))+.5f,Fixed(wardY(town,stack))+.5f,Fixed(grade+shells::AlchemistStackTop+2)),
                         tints[unsigned(w->m_day+int(seed%3u))%3u]);
                }
                if(organic::active(town) && trade==Ovenkeeper)
                    puff(*out,e.position+Point(0,0,Fixed(house.eaves+5)),{.62f,.60f,.57f,.55f});
                if(yardWork && at==porchIndex) {
                    // 2.2.39: chips fly from the stump or the saw cut.
                    ServerUpdates::ParticlePacket chip;chip.position=e.position;chip.position[2]+=Fixed(.8f);
                    chip.type=ParticleLeaf;chip.acceleration={0,0,.35f};chip.spread=.22f;chip.count=3;
                    chip.size=.06f;chip.color=plasma::Vector<4,float>(.71f,.55f,.36f,1);
                    out->particles.push_back(chip);
                }
                if(trade==Gardener || trade==LinenWeaver) {
                    ServerUpdates::ParticlePacket mote;mote.position=e.position;mote.position[2]+=Fixed(.65f);
                    mote.type=ParticleLeaf;mote.acceleration={.05f,0,.22f};mote.spread=.16f;mote.count=2;
                    mote.size=.075f;mote.color=trade==Gardener?plasma::Vector<4,float>(.40f,.49f,.23f,1):
                                                            plasma::Vector<4,float>(.75f,.70f,.51f,1);
                    out->particles.push_back(mote);
                }
            }
            strikeClock=(strikeClock+elapsed)%cadence;
            if(strikeClock>cadence-1250)activity=business?orders::StallReach:orders::DoorReach;
        }
        // Speech reads this tag: a resident still on the way says where they are going,
        // never what they would say once settled at the counter, the table or the door mat.
        if(!reached) {
            if(activity==RainShelter)activity=orders::ShelterRun;
            else if(activity==Home || activity==Supper)activity=orders::HeadingHome;
            else if(activity==Counter)activity=end?orders::HeadingOut:orders::HeadingHome;
        } else if(activity==Errand)activity=orders::ErrandThere;
        // 2.2.9: two at an errand's end talk to each other, turning to face, taking turns.
        if(activity==orders::ErrandThere && organic::active(town) && !giveWay) {
            if(const Creature *other=errandPartner(*w,*c)) {
                const auto gap=other->m_entityData.position-e.position;
                e.rotation[2]=std::atan2(-float(gap[0]),float(gap[1]))*57.29578f;
                const bool first=c->m_id<other->m_id;
                // 2.2.21: each pair keeps its own turns (hashed from both ids, so both agree): a
                // 2.6-4.6 s turn from an offset of its own, not every pair in town at once.
                const long long lo=first?c->m_id:other->m_id,hi=first?other->m_id:c->m_id;
                const unsigned pairKey=landHash(unsigned(lo)^unsigned(hi>>32),int(unsigned(hi)),int(unsigned(lo>>32))^0x7461);
                const unsigned turnMs=2600u+pairKey%2000u;
                activity=(((unsigned(w->m_clock)+(pairKey>>11))/turnMs)+(first?0u:1u))%2u==0u?orders::Chatting:orders::ChatListening;
            }
        }
        e.questZone[2]=HouseholdTag|(activity<<8)|trade;
        if (reached) {
            const bool open=activity==Counter || orders::doorActivity(activity)==orders::OpenStall;
            e.classType=open && (trade==Ovenkeeper || trade==Ostler)?ClassItemVendor:
                        open && counter?counterClass(trade):ClassNone;
            // 2.2.9: in its rooms a household lies in its bed, sits on its stool at the table or
            // tends the fire, instead of sitting down on the bare floor where it stands.
            if (!inner.empty() && at<int(inner.size())) settleIndoors(*w,*c,*out,elapsed);
            else if (activity==Supper || activity==Home || activity==EatingSupper) e.currentAbility=AbilitySit;
            else if (e.currentAbility==AbilitySit) e.currentAbility=AbilityNone;
        }
        // 2.2.9: a seated trade's keeper (TradeFronts.h seated) takes the stool behind the counter
        // while there; the zone's seat rule (WorldUpdate) holds them on it facing the door and
        // lets them up as soon as they walk.
        if(reached && at==0 && porchIndex==0 && organic::active(town) && trade::seated(trade)) {
            const auto spot=houseSpot(house,{house.u,house.v+house.front*trade::keeperRow(house)});
            const int sx=wardX(town,spot),sy=wardY(town,spot);
            if(Zone *zone=w->zone(sx/256,sy/256)) for(size_t i=0;i<zone->m_objects.size();++i) {
                auto &o=zone->m_objects[i];
                if(o.type!=StaticObjectStool || int(o.position[0])!=sx || int(o.position[1])!=sy) continue;
                if(o.occupantId==0) {
                    o.occupantId=c->m_id;
                    out->objects.emplace_back(plasma::Vector<3,int>{zone->m_position[0],zone->m_position[1],int(i)},o);
                }
                if(o.occupantId==c->m_id) {
                    e.currentAbility=AbilitySit;
                    // Patch 725 (the player: the general store's owner "was freaking out in place, like jittering
                    // trying to turn a bunch"): the counter spot above turned the keeper to the house's front
                    // on every household tick, the seat rule (WorldUpdate, rest_seat::settle) turned them the
                    // stool's way on every frame between, and the counter's reach stroke played over the
                    // sitting pose every few seconds. Seated, the keeper faces the stool's way and sits still.
                    e.rotation[2]=float((o.rotation+2)*90);
                    if(activity==orders::StallReach || activity==orders::DoorReach)
                        e.questZone[2]=HouseholdTag|((business?orders::OpenStall:orders::WorkingDoor)<<8)|trade;
                }
                break;
            }
        }
        return true;
    }
private:
    TownPlan town; WardHouse house;
    int row,grade,lift;
    unsigned seed;
    int trade,at=0,timer=0,strikeClock=0;
    HomeOrder order;
    bool joinedWalk=false;
    bool rearWalk=false;
    int streetU=0,streetV=0; // revision 7: where the door path meets the street
    int porchIndex=1;        // the day's work spot: the door step, a gardener's field, or (0) a counter
    int insideCount=1;       // points laid on the house floor (2.2.8: a keeper's counter walk)
    bool ownQuarter=false;        // patch 731: a wide capital's household, which keeps to its own quarter
    bool buyer() const { return !ownQuarter && order.buyer(); }
    int laneIndex=0;         // the lane in front of the errand's door
    int errandDay=-1,errandMask=0,arrivedAt=-1; // 1: morning call made, 2: afternoon stroll made
    unsigned pace=0;         // 2.2.8: this household's walking line, lane row and departure minutes
    int streetIndex=-1,squareIndex=-1; // revision 7: first point on its street, first on the square
    unsigned yieldUntil=0,yieldCalm=0; // host clock (ms): giving way to another walker, and the calm after
    int pointCount=0;std::vector<WardPoint> points;
    // 2.2.9 (house-interiors): the rooms' waypoints (world origin column, offset, height above
    // the floor, parent node or -1 for the doorstep), the bed, table seat and hearth among them.
    struct Inner { int bx,by; float ox,oy; int rise,parent; };
    std::vector<Inner> inner;
    int bedAt=-1,seatAt=-1,hearthAt=-1;
    Spot bedSpot,seatSpot;
    float hearthYaw=0.f;
    int smokeX=0,smokeY=0,smokeZ=-1,cookClock=0;float smokeOx=0.f,smokeOy=0.f;
    int stuckAt=-1,stuckFor=0,setDowns=0;
    int doorSlot=-1,doorBeat=0; // 2.2.16: the half hour of the current door chore, and its time at the step (ms)
    // 2.2.11: the paces taken between spells of work (see Update).
    int alongX=0,alongY=0,shiftNow=0,shiftClock=0,shiftMiss=0;unsigned shiftBout=0;bool fieldWork=false;
    bool yardWork=false; // 2.2.39: works the ward woodyard (a hamlet's or village's cooper)
};
}

void placeHousehold(World &w,Zone &zone,const TownPlan &town,const WardHouse &house,int row,int grade,unsigned seed,unsigned seat,int lift) {
    const bool counter=settlement::tiered(town) && settlement::isShop(house.shop);
    // 2.2.8 (revision 7): only the town's chosen bakery and stable lots (WardHouse::board, set from
    // StreetParcels.h homeTradeLot) trade; the other bakery and stable lots are family homes.
    const bool homeTrade=!organic::active(town) || house.board>=0;
    const int trade=counter?house.shop:homeTrade && house.kind==WardBuilding::Bakery?Ovenkeeper:
                    homeTrade && house.kind==WardBuilding::Stable?Ostler:int(seed%3);
    const int x=wardX(town,{house.u,house.v}),y=wardY(town,{house.u,house.v});
    auto *s=new Spawn;
    s->position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(grade+1)};
    s->creatureId=0x484f000000000000LL+(static_cast<long long>(x)<<24)+y;
    const bool regional=regionalWard(w,town.cx,town.cy);
    const int code=regional?int(seat):int((seed>>5)%12)+12*int((seed>>11)%10);
    const auto name=buyerName(w,town.cx,town.cy,code);
    s->setName(name.c_str());
    const int races[]={RaceHumanFemale,RaceFrogmanMale,RaceElfFemale,RaceDwarfMale,RaceGoblinFemale,RaceOrcMale};
    s->race=races[(seed>>18)%6];
    s->spawnRadius=MarketSpawnRadius; s->hostilityType=HostilityFriendlyNpc;
    if(organic::active(town)) {
        // 2.2.11 census: the body matches the name (a Tilda is a woman, a Garo a man; the species
        // stays the household's own), and the resident is made beyond sight.
        s->race=census::raceForName(s->race,s->name);
        s->spawnRadius=CensusSpawnRadius;
    }
    s->questZone={town.cx,town.cy,HouseholdTag|trade};
    auto *walk=new HouseholdWalk(town,house,row,grade,seed,trade,regional,code,lift);
    walk->openingHours(*s);
    s->m_behavior=walk;
    const unsigned shelfKey=landHash(seed^unsigned(town.key),house.u,house.v);
    if(counter) {
        s->level=(std::max)(1,w.levelAt(Fixed(x),Fixed(y)));
        stockCounter(w,*s,trade,town,town.workshopLand,s->level,shelfKey);
    } else if (settlement::tiered(town) && (trade==Ovenkeeper || trade==Ostler)) {
        stockHomeTrade(w,*s,trade,town,town.workshopLand,(std::max)(1,w.levelAt(Fixed(x),Fixed(y))),shelfKey);
    } else if (trade==Ovenkeeper || trade==Ostler) {
        Item stock;
        stock.category=trade==Ovenkeeper?ItemCategoryConsumable:ItemCategoryPetFood;
        stock.id=trade==Ovenkeeper?int(ConsumablePumpkinMuffin):int(PetFoodCarrot);
        for (int i=0;i<4;++i) s->inventory.add(stock,0);
        stock.id=trade==Ovenkeeper?int(ConsumableMushroomSpit):int(PetFoodAppleRing);
        for (int i=0;i<2;++i) s->inventory.add(stock,0);
    }
    zone.m_spawns.push_back(s);
    if(settlement::tiered(town) && house.kind==WardBuilding::Cottage && !counter)
        yardAnimal(zone,town,house,grade-lift,seed);
}

namespace {
// Cheap situation checks for a spoken line: one distance test and one weather hash.
bool listenerBeside(const World &w,const Creature &speaker,float reach) {
    return w.m_localPlayer && beside(w.m_localPlayer->m_entityData.position,speaker.m_entityData.position,reach);
}
bool wetHere(const World &w,const Creature &speaker) {
    const auto &p=speaker.m_entityData.position;
    return wardRaining(w.m_generationSeed,w.m_day,w.m_time,int(p[0]),int(p[1]));
}
// One of a few phrasings, steady for a game hour so asking twice does not flicker.
const wchar_t *pick(const World &w,const Creature &speaker,const wchar_t *const *lines,unsigned count) {
    const unsigned turn=unsigned(speaker.m_id)*2654435761u+unsigned(w.m_day)*31u+unsigned(w.m_time/Hour);
    return lines[(turn>>7)%count];
}
}

const wchar_t *householdWares(const Creature &c) {
    const int tag=c.m_entityData.questZone[2],work=tag&255;
    if((tag&0xffff0000)!=HouseholdTag || work<settlement::FarmStall || work>settlement::Identifier)return nullptr;
    // 2.2.39: the garden greens, the rod and bait, the land's tea, a hat and a plain pick (SettlementCounters.inl).
    static const wchar_t *const goods[]={L"Pumpkins, roots and greens from our own rows, raw for your own pot.",
        L"Flasks, lamps, camp rolls, a rod and bait. Gear for the road.",L"Roots and flowers, dried this week, and the country's own tea.",
        L"Potions, mixed in the back room.",L"Blades and bows from the next land over.",L"Plate, fitted here.",
        L"Cloth from our own wheel, and a hat for the road.",L"Timber, ore and thread by the bundle. A pick, if you're going under.",L"Rings and pendants, silver and gold.",
        L"Beds upstairs, and the fire's lit.",
        L"Leftovers and odd finds, opened and named for a fee. Some of it turns out well."}; // 2.2.17: the identifier
    return goods[work-settlement::FarmStall];
}

const wchar_t *householdLine(const World &w,const Creature &speaker) {
    const int tag=speaker.m_entityData.questZone[2];
    const int hour=w.m_time/Hour;
    if(orders::fieldhand(tag)) {
        switch((tag>>8)&255) {
        case orders::ToField:return L"Off to my rows while it's light.";
        case orders::Tending:return L"Mind the new shoots between the rows.";
        case orders::WithCrop:return (tag&255)==MaterialItemPumpkin ? L"A good pumpkin. It goes on our stoop." :
                                                                      L"Fresh from the field. It goes by our door.";
        case orders::AtStoop:return L"Our field goods sit here by the door.";
        case orders::ReturningEmpty:return L"Those rows are done. I'm heading home.";
        default:
            // Homeward: walking in, or already sitting it out at home.
            if(wetHere(w,speaker))return L"Too wet for the furrows. The rows can wait.";
            return hour>=19 || hour<5 ? L"Too dark for the rows. Back out at first light." :
                                        L"The field's done until it's light enough to see the rows.";
        }
    }
    if ((tag&0xffff0000)!=HouseholdTag) return nullptr;
    const int work=tag&255, activity=orders::doorActivity((tag>>8)&255);
    const bool night=hour<6 || hour>=21;
    if(settlement::isShop(work)) {
        using namespace settlement;
        // Saved before 2.2.6, or a keeper caught by the rain: the counter is inside.
        if(activity==RainShelter || activity==orders::ShelterRun) return listenerBeside(w,speaker,2.5f)?
            L"Mind the mat. It's wet out there.":L"Rain's in. Give me a moment to get inside.";
        // 2.2.17: the identifier keeps to its hours (its glass and lamps are at the counter, NightService.h).
        if(work==Identifier && (activity==Home || activity==Supper || (activity==orders::HeadingHome && (night || hour>=18))))
            return night?L"Finds keep till morning. I need daylight and my glass to look at them.":
                         L"The counter's shut for today. Bring it by in the morning.";
        // Patch 727 (NightService.h shutForNight): home for the night, the counter stays shut till six.
        if(activity==Home || (activity==orders::HeadingHome && night))return L"We're shut for the night. The counter opens at six.";
        if(activity==Supper || (activity==orders::HeadingHome && hour>=18))
            return L"We've shut for the evening. Still, I'll not turn a customer away.";
        if(activity==orders::HeadingHome)return wetHere(w,speaker)?L"Bringing it all in out of the rain.":
                                                                     L"One moment. I'm going back to the counter.";
        if(activity==orders::HeadingOut)return L"Just opening up. Give me a moment.";
        const wchar_t *offer=householdWares(speaker);
        if(!offer)return nullptr;
        // Open indoors through a shower: a visitor dripping at the door is welcomed in first.
        if(activity==Counter && listenerBeside(w,speaker,4.f) && wetHere(w,speaker)) {
            thread_local std::wstring wet;
            wet=std::wstring(L"Come in out of the rain. ")+offer;
            return wet.c_str();
        }
        return offer;
    }
    const auto &town=speaker.m_entityData.questZone;
    if(activity==orders::WorkingDoor) {
        if(work==Gardener)return L"I clip the brown leaves. The good ones go to market.";
        // 2.2.39: a cooper works at its door no more; this is the ward woodyard (wardYardVoxel).
        if(work==Cooper)return L"Splitting staves for the casks. Mind the chips, they fly.";
        return L"I'm turning the linen so both sides dry.";
    }
    if(activity==orders::OpenStall)return work==Ovenkeeper?L"Catch the loaves here while the crust is warm.":
                                                            L"I'm checking the feed bags in the yard.";
    if(work==Gardener || work==Cooper) {
        const bool smith=work==Cooper;const auto shop=smith?Smith:Merchant;
        switch(activity) {
          case TakingOrder:return address(w,speaker,shop,smith?L"Dry offcuts for ":L"A mushroom and a copper for ",
            smith?L". I'm getting a new hoop.":L". That's my supper.");
          case AtTheCounter:return address(w,speaker,shop,L"I'm waiting for ",smith?
            L" to finish my hoop.":L". The stall waits on the next cart.");
          case CarryingGoods:case RegularBringingGoods:return address(w,speaker,shop,smith?L"Straight from ":L"Still hot from ",
            smith?L"'s anvil. This band fixes our cask.":L"'s coals. This is for our table.");
          case Unpacked:return smith?L"The new band is on the cask by my table.":
                                      L"The skewer is home. We eat when the lamps come on.";
          case EatingSupper:return address(w,speaker,Merchant,L"",L" kept the skewer over the coals for me.");
        }
    }
    const bool errand=activity==Errand || activity==orders::ErrandThere;
    if(errand && regionalWard(w,town[0],town[1])) {
        switch(work) {
        case Gardener:return address(w,speaker,Baker,L"Herbs for ",L". Picked this morning.");
        case LinenWeaver:return address(w,speaker,Keeper,L"Clean linen for ",L". The inn beds go through it.");
        case Cooper:return address(w,speaker,Smith,L"",L" promised my hoops today. We'll see.");
        case Ovenkeeper:return address(w,speaker,Baker,L"My starter went flat. ",L"'s lending me some of hers.");
        case Ostler:return address(w,speaker,Hauler,L"",L" owes me a harness. I'm going to collect.");
        }
    }
    // Weather and the walk home: said on the street, never the doorstep lines.
    if (activity==orders::ShelterRun) {
        static const wchar_t *const run[]={L"Rain's setting in. I'm off indoors.",
            L"No stopping in this. I'm heading home.",L"I'll be soaked through. Home first."};
        return pick(w,speaker,run,3);
    }
    if (activity==orders::HeadingHome) {
        if (night) {
            static const wchar_t *const late[]={L"It's late. I'm off to bed.",L"Late already. Goodnight."};
            return pick(w,speaker,late,2);
        }
        if (hour>=18) {
            static const wchar_t *const meal[]={L"Supper's on. I'm heading home.",L"Home before the pot goes cold."};
            return pick(w,speaker,meal,2);
        }
        return L"That's done. Back inside for a bit.";
    }
    if (activity==orders::HeadingOut) {
        const wchar_t *out[]={L"Out to my seed trays while it's dry.",L"Time to turn the linen.",
            L"Back to the staves by the door.",L"The loaves go out front.",L"Feed time in the yard."};
        return work<5 ? out[work] : nullptr;
    }
    // Indoors through the rain. The mat is mentioned only to someone standing on it.
    if (activity==RainShelter) {
        if (listenerBeside(w,speaker,2.5f)) return L"Mind the mat. It's wet out there.";
        static const wchar_t *const indoors[]={L"I'm staying in until this passes.",L"Hear it on the roof? It'll ease off."};
        return pick(w,speaker,indoors,2);
    }
    // 2.2.17: woken in the night (the host gets them out of bed, NightService.h).
    if (activity==Home && speaker.m_entityData.currentAbility==AbilitySleep)
        return L"Mm? Who's... oh. It's the middle of the night, you know. What is it?";
    if (activity==Home) return L"We're in for the night. Come by after breakfast.";
    if (activity==Supper) return L"Pull up a stool. There's a little left in the pot.";
    if(work==Gardener && speaker.m_entityData.questZone[0]==StarterX &&
       speaker.m_entityData.questZone[1]==StarterY && w.m_day%2==0)
        return w.m_livingGeography && w.m_marketTerritories>=7 ?
            L"A green slime lives in the pond reeds. The stable keeps jelly for it." :
            L"A green slime lives in the pond reeds. The pond keeper sells its jelly.";
    // Said about themselves, not about the street (2.2.8): what they are about, never
    // a tour of the buildings around them.
    const wchar_t *errands[]={L"Herbs to sell. Can't stop long.",
        L"These cloths won't deliver themselves.",
        L"Off to see about some barrel hoops.",
        L"My starter went flat. Off to beg some leaven.",
        L"A buckle snapped on the harness. Off to get it mended."};
    const wchar_t *home[]={L"The seedlings are coming up. Slowly, but they're coming.",
        L"Washing day. My arms are tired already.",
        L"I've a barrel half made. It's fighting me.",
        L"The loaves are cooling. Smells good, doesn't it?",
        L"The horses have had their carrots. There's apple rings if your pet wants some."};
    // Standing at the errand's end: what they are waiting on there.
    const wchar_t *there[]={L"Waiting my turn. There's always a queue.",
        L"Just dropping these off. Then home.",
        L"I'm waiting on my barrel hoops.",
        L"Nearly done. Then back to my own oven.",
        L"Still waiting on that buckle."};
    // 2.2.9: interrupted while talking with a neighbour at the errand's end.
    if (activity==orders::Chatting || activity==orders::ChatListening) {
        static const wchar_t *const talk[]={L"We were just catching up. I'll be a moment.",
            L"Sorry, we're halfway through a story here.",L"Just trading news with a neighbour."};
        return pick(w,speaker,talk,3);
    }
    if (work>=5) return nullptr;
    if (activity==Errand) return errands[work];
    if (activity==orders::ErrandThere) return there[work];
    return home[work];
}

const wchar_t *householdShopName(const Creature &c)
{
    const int tag=c.m_entityData.questZone[2];
    if((tag&0xffff0000)==HouseholdTag && (tag&255)==Ovenkeeper && c.m_entityData.classType==ClassItemVendor)return L"The bakery";
    if((tag&0xffff0000)==HouseholdTag && (tag&255)==Ostler && c.m_entityData.classType==ClassItemVendor)return L"The stable";
    if((tag&0xffff0000)!=HouseholdTag || !settlement::isShop(tag&255))return nullptr;
    static const wchar_t *const names[]={L"The farm stall",L"The general store",L"The herbalist",L"The apothecary",
        L"The weaponsmith",L"The armourer",L"The tailor",L"The materials trader",L"The jeweller",L"The inn",
        L"The identifier"}; // 2.2.17
    return names[(tag&255)-settlement::FarmStall];
}

// ---- 2.2.11 town census (TownCensus.h) -----------------------------------------------------------
namespace {
census::Person censusOf(const World &w,long long id,int tag,int role,int race,const char *name,int townX,int townY) {
    census::Person p;
    // Only people: the humanoid races (not the dog, not the creatures).
    if((race<RaceElfMale || race>RaceUndeadFemale || race==RaceBullterrier) && !(race>=RaceVulpinMale && race<=RacePlumekinFemale)) return p;
    int job=census::Folk;
    if((tag&0xffff0000)==HouseholdTag) {
        const int trade=tag&255;
        switch(trade) {
        case Gardener:
            job=landAt(w.m_generationSeed,townX,townY,w.m_compactSettlements,w.m_livingGeography).biome==Swamp?
                census::Fisher:census::Farmer;
            break;
        case LinenWeaver: job=census::Weaver; break;
        case Cooper: job=census::Cooper; break;
        case Ovenkeeper: job=census::Baker; break;
        case Ostler: job=census::Ostler; break;
        default:
            job=trade==settlement::Weaponsmith || trade==settlement::Armourer?census::Smith:
                trade==settlement::Innhouse?census::Innkeeper:settlement::isShop(trade)?census::Shopkeeper:census::Folk;
        }
    } else if(role>=0 && role<WardRoleCount) {
        static const int ward[WardRoleCount]={census::Baker,census::Smith,census::Hauler,census::Innkeeper,census::Guard,
            census::Mender,census::Merchant,census::Scout,census::Wayfarer,census::Porter,census::Lampwright,census::Apprentice};
        job=ward[role];
    }
    p.job=job;
    p.female=census::femaleRace(race);
    p.age=census::ageOf(unsigned(w.m_generationSeed),id,job);
    p.valid=true;
    (void)name;
    return p;
}
}

census::Person townPerson(const World &w,const Creature &c) {
    const auto &e=c.m_entityData;
    if(e.hostilityType!=HostilityFriendlyNpc) return {};
    return censusOf(w,c.m_id,e.questZone[2],wardRole(c),e.race,e.name,e.questZone[0],e.questZone[1]);
}

// Clothes and tools by job, age shown by hair and height. Runs after World::equip (which gives a
// classless friendly spawn a random fighter's weapons and armour: the townsfolk used to walk about
// with greatswords and iron plate) and draws no rand(), so no later generation moves.
void dressCensus(const World &w,Spawn &s) {
    if(!w.m_livingGeography || w.m_marketTerritories<7 || s.hostilityType!=HostilityFriendlyNpc) return;
    const int tag=s.questZone[2],family=tag&0xffff0000;
    const bool home=family==HouseholdTag,ward=family==ResidentTag && (tag&255)<WardRoleCount;
    if(!home && !ward) return;
    const int role=ward?tag&255:-1;
    const auto p=censusOf(w,s.creatureId,tag,role,s.race,s.name,s.questZone[0],s.questZone[1]);
    if(!p.valid) return;
    auto &q=s.equipment;
    auto clear=[](Item &i){ i=Item(); };
    for(Item *slot:{&q.weaponLeft,&q.weaponRight,&q.shoulder,&q.chest,&q.hands,&q.feet,&q.neck,&q.ringLeft,&q.ringRight})
        clear(*slot);
    auto wear=[&](Item &slot,int category,int id,int material) {
        slot.category=static_cast<unsigned char>(category);slot.id=static_cast<unsigned char>(id);
        slot.material=static_cast<unsigned char>(material);slot.level=static_cast<short>((std::max)(1,s.level));
        slot.rarity=ItemRarityWhite;
    };
    // Alpha's own craftsfolk (innkeeper, smith, carpenter, tailor, vendors) wear the innkeeper's
    // apron chest; the rest wear Alpha's villager bodies, one per kind of work.
    int chest=ChestBody5;
    switch(p.job) {
    case census::Baker: case census::Innkeeper: case census::Shopkeeper: case census::Smith:
    case census::Merchant: case census::Mender: case census::Cooper: chest=ChestChestArmor; break;
    case census::Farmer: chest=ChestBody1; break;
    case census::Fisher: chest=ChestBody2; break;
    case census::Weaver: chest=ChestBody3; break;
    case census::Ostler: case census::Hauler: case census::Porter: chest=ChestBody4; break;
    default: break;
    }
    if(p.job==census::Guard) {
        wear(q.weaponRight,ItemCategoryWeapon,WeaponSword,ItemMaterialIron);
        wear(q.weaponLeft,ItemCategoryWeapon,WeaponShield,ItemMaterialWood);
        wear(q.chest,ItemCategoryChest,0,ItemMaterialIron);
        wear(q.shoulder,ItemCategoryShoulder,0,ItemMaterialIron);
        wear(q.feet,ItemCategoryFeet,0,ItemMaterialIron);
    } else if(p.job==census::Scout) {
        wear(q.weaponRight,ItemCategoryWeapon,WeaponBow,ItemMaterialWood);
        wear(q.chest,ItemCategoryChest,0,ItemMaterialLinen);
        wear(q.feet,ItemCategoryFeet,0,ItemMaterialLinen);
    } else if(p.job==census::Wayfarer) {
        wear(q.weaponRight,ItemCategoryWeapon,WeaponDagger,ItemMaterialIron);
        wear(q.chest,ItemCategoryChest,0,ItemMaterialCotton);
    } else {
        wear(q.chest,ItemCategoryChest,chest,ItemMaterialClothing);
        // Work gloves for the heavy trades.
        if(p.job==census::Smith || p.job==census::Porter || p.job==census::Ostler || p.job==census::Hauler)
            wear(q.hands,ItemCategoryHands,0,ItemMaterialLinen);
    }
    if(ward) s.classType=static_cast<unsigned char>(residents[role].occupation);
    else s.classType=ClassNone;   // the household walk sets the counter class while it serves
    // Age: grey or white hair for an elder, a younger person a little shorter. Pure hash.
    const unsigned look=landHash(unsigned(w.m_generationSeed)^0x61676531u,int(s.creatureId),int(s.creatureId>>24));
    auto &a=s.appearance;
    if(p.age==census::Elder) {
        const unsigned char g=static_cast<unsigned char>(150+look%70u);
        a.hairColor=plasma::Vector<3,unsigned char>(g,g,static_cast<unsigned char>(g>8?g-8:g));
        a.size[2]*=.97f;
    } else if(p.age==census::Young) {
        a.size[2]*=.94f;a.size[0]*=.97f;a.size[1]*=.97f;
    }
}

void stockTieredCounter(World &w,Spawn &s,int shop,const TownPlan &town,int level,unsigned key)
{
    const auto land=landAt(w.m_generationSeed,town.cx,town.cy,w.m_compactSettlements,true).biome;
    stockCounter(w,s,shop,town,land,level,key);
}

void stockShop(World &w,Spawn &s,int trade,int tier,int land,bool cold,int level,unsigned key)
{
    stockTrade(w,s,trade,tier,land,cold,level,key);
}

int wardRole(const Creature &c)
{
    const int tag=c.m_entityData.questZone[2], role=tag&255;
    return ((tag&0xffff0000)==ResidentTag || (orders::remembers(tag) && (role==Merchant || role==Smith))) && role<WardRoleCount ? role : -1;
}

int wardActions(const Creature &c)
{
    return wardRole(c)<0 ? 0 : (c.m_entityData.questZone[2]>>8)&255;
}

const wchar_t *rememberedCustomer(const World &world, const Creature &seller)
{
    const int role = wardRole(seller);
    if (role != Smith && role != Merchant)
        return nullptr;
    return counterTalk(world, seller, role, wardActions(seller));
}

void restoreWardCart(World &w,Creature &merchant,const Zone &zone,const Spawn &spawn)
{
    if(wardRole(merchant)==Hauler && spawn.m_behavior) {
        static_cast<const Routine*>(spawn.m_behavior)->resumeHaul(merchant,w);
        return;
    }
    if (wardRole(merchant)!=Merchant || !onCart(zone.m_market.place)) return;
    // The spawn slot remains attached to its generated counter. Resume the cart at
    // the saved physical position before this creature is published to either client.
    merchant.m_entityData.position[0]+=Fixed(float(zone.m_market.cartX)/CartStepsPerBlock);
    merchant.m_entityData.position[1]+=Fixed(float(zone.m_market.cartY)/CartStepsPerBlock);
    if (zone.m_market.units>0) merchant.m_entityData.questZone[2]|=HasLoad<<8;
}

#include "TradingFactors.inl"

// Even a short street grid must offer every service. Any trade that
// did not get a house opens at its own booth on the public square.
static void fillMarket(World &w,Zone &z,TownPlan town,int base,int level)
{
    if(!w.m_livingGeography || !town.compact)return;
    town.revision=w.m_marketTerritories;
    if(!settlement::tiered(town))return;
    constexpr WardPoint stalls[]={{66,12},{70,12},{74,12},{78,12},{82,12},{66,15},{82,15},{66,20},{84,20}};
    auto owns=[&](WardPoint p){return wardX(town,p)/256==z.m_position[0] && wardY(town,p)/256==z.m_position[1];};
    if(std::none_of(std::begin(stalls),std::end(stalls),owns))return;
    town.houseLanes=true;
    town.workshopLand=landAt(w.m_generationSeed,town.cx,town.cy,w.m_compactSettlements,true).biome;
    town.territory=identity::territory(w.m_generationSeed,town.cx,town.cy);
    const auto fronts=shopFronts(town,town.workshopLand);
    int trades[sizeof(stalls)/sizeof(stalls[0])];
    const int count=settlement::roster(town,town.workshopLand,trades,int(sizeof(trades)/sizeof(int)));
    for(int i=0;i<count;++i) {
        const int trade=trades[i];
        if(!owns(stalls[i]) || std::any_of(fronts.begin(),fronts.end(),[&](const auto &f){return f.shop==trade;}))continue;
        auto *s=new Spawn;
        s->position=place(town,base,stalls[i]);
        s->spawnRadius=MarketSpawnRadius;
        s->hostilityType=HostilityFriendlyNpc;
        s->race=i%2?RaceHumanFemale:RaceDwarfMale;
        s->level=(std::max)(1,level);
        s->classType=static_cast<unsigned char>(counterClass(trade));
        s->setName(wardKinName(wardKinKey(w.m_generationSeed,town.cx,town.cy),1850u+unsigned(i)).c_str());
        stockCounter(w,*s,trade,town,town.workshopLand,s->level,landHash(town.key,trade,567));
        z.m_spawns.push_back(s);
        z.m_shopRoofs.push_back({int(s->position[0]),int(s->position[1]),int(s->position[2])+5,trade});
    }
}

void spawnWardResidents(World &w,Zone &z,const Region::Record &record)
{
    if (record.kind!=Region::Record::SceneryCity) return;
    const TownPlan town=townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius);
    const int base=(std::max)(10,int(record.height));
    if (!town.compact && town.size==Village) return;
    for (const auto &person:residents) {
        if (!town.compact && person.role>=PitPorter) continue;
        // A revision-6 hamlet has no forge, so no smith lives there.
        Point pos=place(town,base,person.origin);
        if (int(pos[0])/256!=z.m_position[0] || int(pos[1])/256!=z.m_position[1]) continue;
        auto *s=new Spawn;
        // Keep the resident's original identity and home slot as the watch
        // moves between the inn, the central tower and the public entrance.
        const int hour=w.m_time/Hour;
        if(w.m_livingGeography && person.role==Scout && hour>=6 && hour<16) {
            if(hour>=11)pos=place(town,base,town.turn?WardPoint{-14,7}:WardPoint{7,-14});
            else if(!wardRaining(w.m_generationSeed,w.m_day,w.m_time,town.cx,town.cy))
                pos=place(town,base,scoutPost(town));
        }
        if(person.role==Apprentice && oreShiftHour(w,town))
            pos=mineStep(town,base,0);
        s->position=pos; s->spawnRadius=MarketSpawnRadius; s->hostilityType=HostilityFriendlyNpc;
        s->race=person.race; s->classType=static_cast<unsigned char>(person.occupation);
        s->level=(std::max)(1,record.level); s->questZone={town.cx,town.cy,ResidentTag|person.role};
        if(regionalWard(w,town.cx,town.cy)) {
            const unsigned key=wardKinKey(w.m_generationSeed,town.cx,town.cy);
            s->setName(wardKinName(key,person.role).c_str());
        } else s->setName(person.name);
        if(organic::active(town)) {
            // 2.2.11 census (see placeHousehold): a regional ward's resident takes the sex of the
            // name the ward gives them, and is made beyond sight.
            s->race=census::raceForName(s->race,s->name);
            s->spawnRadius=CensusSpawnRadius;
        }
        if(w.m_livingGeography && (person.role==Guard || person.role==Scout || person.role==Wayfarer)) {
            auto &tool=s->equipment.weaponRight;
            tool.category=ItemCategoryWeapon;tool.level=static_cast<short>(s->level);
            tool.id=person.role==Guard?WeaponSword:person.role==Scout?WeaponBow:WeaponDagger;
            tool.material=person.role==Scout?ItemMaterialWood:ItemMaterialIron;
            if(person.role==Guard){auto &shield=s->equipment.weaponLeft;shield=tool;shield.id=WeaponShield;shield.material=ItemMaterialWood;}
        }
        if(person.role==Hauler && organic::active(town)) {
            s->m_behavior=new HaulRoutine(town,base);
            s->spawnRadius=(std::max)(s->spawnRadius,float(town.extent+120));
        } else s->m_behavior=new Routine(town,base,person.role);
        TownPlan tiered=town;tiered.revision=w.m_livingGeography?w.m_marketTerritories:0;
        if (person.role==Smith && settlement::tiered(tiered)) {
            {
                const auto land=landAt(w.m_generationSeed,town.cx,town.cy,w.m_compactSettlements,true).biome;
                Shelf shelf{*s,landHash(town.key,0x5317,person.role),s->level,settlement::tierOf(tiered)};
                stockWeapons(shelf,land,shelf.lots(5,8,11,14));
                if(shelf.tier>=settlement::TownTier)shelf.gear(ItemCategoryWeapon,WeaponShield,ItemMaterialWood);
                // 2.2.15 (CustomizationBench.h): a revision-7 forge keeps a few spirit cubes for its
                // bench beside the elites' own, at and a little under the town's level so they fit
                // its gear (power p-2..p). The land leans to one element: wind on the plains and
                // savanna, fire in the ash country, unholy in the swamp, ice under the mushrooms.
                // Drawn after the forge's other goods; no rand().
                if(organic::active(tiered)) {
                    static const int leaning[5]={ItemMaterialWindSpirit,ItemMaterialWindSpirit,ItemMaterialFireSpirit,
                                                 ItemMaterialUnholySpirit,ItemMaterialIceSpirit};
                    const int count=shelf.lots(2,3,4,5);
                    for(int k=0;k<count;++k) {
                        const unsigned r=shelf.next();
                        Item spirit;
                        spirit.category=ItemCategoryMaterial;spirit.id=MaterialItemSpirit;
                        spirit.material=static_cast<unsigned char>(r%2u ? leaning[int(land)%5] : ItemMaterialFireSpirit+int((r>>3)%4u));
                        spirit.level=static_cast<short>((std::max)(1,shelf.level-3+int((r>>6)%4u)));
                        spirit.rarity=ItemRarityBlue;   // as the elites carry them, so the two stack
                        s->inventory.add(spirit,0);
                    }
                }
            }
        } else if (person.role==Smith) w.fillWeaponShop(s,s->level,s->level+3);
        z.m_spawns.push_back(s);
    }
    if(town.size==TradingVillage)spawnFreight(w,z,town,base);
    // Revision 6: townsfolk walk the main street and avenues, more of them in larger places
    // (village 1, town 2, city 4, seat 6; none in a hamlet). Appended after every older spawn.
    if(settlement::tiered(town)) {
        const auto tier=settlement::tierOf(town);
        const int walkers=tier==settlement::VillageTier?1:tier==settlement::TownTier?2:tier==settlement::CityTier?4:tier==settlement::SeatTier?6:0;
        const int races[]={RaceHumanMale,RaceHumanFemale,RaceElfMale,RaceElfFemale,RaceDwarfMale,RaceDwarfFemale,RaceFrogmanMale,RaceGoblinFemale};
        for(int k=0;k<walkers;++k) {
            const unsigned seed=landHash(town.key^0x7a1cu,k,17);
            // East and west along the main street, north and south along the avenue; the
            // central tower stays clear (|u|,|v| < 14).
            const int arm=k%4,lane=-4,reach=town.extent-28;
            if(reach<40)continue;
            auto at=[&](int along){
                return arm==0?WardPoint{along,lane}:arm==1?WardPoint{-along,lane}:arm==2?WardPoint{-4,along}:WardPoint{-4,-along};
            };
            auto *walk=new WalkPathBehavior(1.5f);
            walk->m_timer=int(seed%5000u);
            if(organic::active(town)) {
                // Revision 7: out along one of the town's streets and back: first the main
                // streets that run out to the gates, then the lanes.
                const auto &net=organic::net(town);
                std::vector<size_t> mains,others;
                for(size_t w=0;w<net.ways.size();++w) (net.ways[w].kind==0 && net.ways[w].gate>=0?mains:others).push_back(w);
                if(mains.empty())mains.push_back(0);
                const size_t which=size_t(k)<mains.size() || others.empty() ? mains[size_t(k)%mains.size()] :
                                   others[size_t(seed%unsigned(others.size()))];
                const auto &way=net.ways[which];
                std::vector<WardPoint> stops;
                for(size_t i=way.kind?0:2;i<way.pts.size();i+=3) {
                    const auto &q=way.pts[i];
                    if(way.kind==0 && std::hypot(double(q.u),double(q.v))>town.extent-12)break;
                    stops.push_back({q.u,q.v});
                }
                for(int i=int(stops.size())-2;i>0;--i)stops.push_back(stops[size_t(i)]);
                for(const auto &q:stops) {
                    const int x=wardX(town,q),y=wardY(town,q);
                    const auto street=streetAt(town,x,y);
                    const int floor=base+(street.crossing?bridgeLift(street):terraceAt(town,q.u,q.v))+2;
                    walk->m_path.push_back(Point(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(floor)));
                }
                if(walk->m_path.size()<3) {delete walk;continue;}
                walk->m_next=int((seed>>4)%unsigned(walk->m_path.size()));
                const auto first=walk->m_path[walk->m_next];
                if(int(first[0])/256!=z.m_position[0] || int(first[1])/256!=z.m_position[1]) {delete walk;continue;}
                auto *s=new Spawn;
                s->position=first;s->spawnRadius=MarketSpawnRadius;s->hostilityType=HostilityFriendlyNpc;
                s->race=races[(seed>>8)%8u];s->level=(std::max)(1,record.level);
                s->setName(wardKinName(wardKinKey(w.m_generationSeed,town.cx,town.cy),1600u+unsigned(k)).c_str());
                s->m_behavior=walk;
                // 2.2.11 (the player: "There should be set npc's in the village that always exist. More
                // shouldn't spawn in."): these nameless walkers paced a street end to end all day
                // with no home or work, on top of the households who live on those streets. The
                // spawn keeps its slot (saved spawn ordinals) but is never made in a census town.
                s->spawnRadius=0;
                z.m_spawns.push_back(s);
                continue;
            }
            std::vector<int> stops;
            for(int along=18;along<reach;along+=20)stops.push_back(along);
            stops.push_back(reach);
            for(int i=int(stops.size())-2;i>0;--i)stops.push_back(stops[i]);
            for(int along:stops) {
                const WardPoint p=at(along);
                const int x=wardX(town,p),y=wardY(town,p);
                const auto street=streetAt(town,x,y);
                const int floor=base+(street.crossing?bridgeLift(street):terrace(town,p.v))+2;
                walk->m_path.push_back(Point(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(floor)));
            }
            walk->m_next=int((seed>>4)%unsigned(walk->m_path.size()));
            const auto first=walk->m_path[walk->m_next];
            if(int(first[0])/256!=z.m_position[0] || int(first[1])/256!=z.m_position[1]) {delete walk;continue;}
            auto *s=new Spawn;
            s->position=first;s->spawnRadius=MarketSpawnRadius;s->hostilityType=HostilityFriendlyNpc;
            s->race=races[(seed>>8)%8u];s->level=(std::max)(1,record.level);
            s->setName(wardKinName(wardKinKey(w.m_generationSeed,town.cx,town.cy),1600u+unsigned(k)).c_str());
            s->m_behavior=walk;
            z.m_spawns.push_back(s);
        }
    }
    fillMarket(w,z,town,base,record.level);
}

bool hearWayfarersVigil(World &w,Creature &guest,Creature &wayfarer,ServerUpdates &out)
{
    if(w.m_client || !w.m_livingGeography || wardRole(wayfarer)!=Wayfarer ||
       guest.m_entityData.hostilityType!=HostilityPlayer || guest.m_entityData.hp<=0 || wayfarer.m_entityData.hp<=0 ||
       !(wardActions(wayfarer)&HasLoad) || w.m_time/Hour<18 || w.m_time/Hour>=20 ||
       !beside(guest.m_entityData.position,wayfarer.m_entityData.position,4.f))return false;
    const auto &home=wayfarer.m_entityData.questZone;
    const auto *loss=legacy::regionalLoss(w.m_legacy,w.m_day,home[0],home[1]);
    if(!loss)return false;
    const auto &at=wayfarer.m_entityData.position;
    legacy::NamedPlace vigil;
    std::memcpy(vigil.name,loss->name,sizeof(vigil.name)-1);
    vigil.day=w.m_day;vigil.x=int(at[0]);vigil.y=int(at[1]);vigil.z=int(at[2]);
    if(!vigil.valid())return false;
    auto page=legacy::namedPlacePage(vigil,guest.m_id,w.getSeed(),legacy::VigilPage);
    page.anchor=wayfarer.m_id;
    page.archiveDone=1+int(loss-w.m_legacy.lives.data());
    page.move=(loss->memories&legacy::LastStand)?1:0;
    out.scarPassages.push_back(page);
    return true;
}

Creature *repairPartner(World &w,const Creature &speaker)
{
    const int job=wardRole(speaker);
    if(!disputant(job) || !(wardActions(speaker)&InDispute))return nullptr;
    const auto &town=speaker.m_entityData.questZone;
    for(const auto &entry:w.m_creatures) {
        Creature *other=entry.second;
        if(other && other!=&speaker && wardRole(*other)==(job==PitPorter?Lampwright:PitPorter) &&
           other->m_entityData.hp>0 && (wardActions(*other)&InDispute) &&
           other->m_entityData.questZone[0]==town[0] && other->m_entityData.questZone[1]==town[1] &&
           beside(other->m_entityData.position,speaker.m_entityData.position,6.f) &&
           w.interactionLine(speaker.m_entityData.position,other->m_entityData.position,6.f))return other;
    }
    return nullptr;
}
void settleWardDispute(World &w,Creature &guest,Creature &speaker,ServerUpdates &out,const Interaction &action)
{
    const int job=wardRole(speaker), hour=w.m_time/Hour;
    if (w.m_client || speaker.m_entityData.hp<=0 || guest.m_entityData.hp<=0 || guest.m_entityData.hostilityType!=HostilityPlayer ||
        !disputant(job) || !beside(guest.m_entityData.position,speaker.m_entityData.position,4.f)) return;
    const bool sponsoring=action.homeRevision==RepairSponsor;
    if(sponsoring && (action.position!=speaker.m_entityData.spawnSlot || action.unused12a!=job ||
       action.pickupKey!=unsigned(w.m_day) || guest.m_legacySeal==traveler::Seal{} ||
       std::memcmp(action.homeOwner,guest.m_legacySeal.data(),16) ||
       !w.interactionLine(guest.sightPosition(),speaker.sightPosition(),4.f)))return;
    auto answer=[&](int result) {
        ServerUpdates::ScarPassage page{};page.reply=WorkshopChoicePage;page.worldSeed=w.getSeed();
        page.player=guest.m_id;page.anchor=speaker.m_id;page.move=result;page.layer=job;
        out.scarPassages.push_back(page);
    };
    if(sponsoring && (!(wardActions(speaker)&InDispute) || hour<9 || hour>=16)){
        const auto &where=speaker.m_entityData.questZone;
        answer(readDecision(w,where[0],where[1])>=0?0:2);return;
    }
    if(!(wardActions(speaker)&InDispute)) {
        const auto &q=speaker.m_entityData.questZone;
        RepairNote note;
        if(!repairNote(w,disputeKey(q[0],q[1])+"/finished",note)) {
            if(job!=Lampwright)return;
            if(readDecision(w,q[0],q[1])>=0)return;
            auto *record=w.getRecord(q[0]/2048,q[1]/2048);
            if(!record || record->kind!=Region::Record::SceneryCity)return;
            const auto town=townPlan(record->seed,q[0],q[1],record->radius);
            const WardPoint uv{43,41};
            const int x=wardX(town,uv),y=wardY(town,uv);
            auto *zone=w.zone(x/256,y/256);
            if(!zone || !lampFitted(w,*zone,x,y,wardFloor(town,int(record->height),uv)+6))return;
            note.day=w.m_day;note.role=Lampwright;
        }
        if(readDecision(w,q[0],q[1])>=0 && note.day!=w.m_day)return;
        legacy::NamedPlace paper;
        const auto &at=speaker.m_entityData.position;
        paper.x=int(at[0]);paper.y=int(at[1]);paper.z=int(at[2]);paper.day=note.day;
        std::memcpy(paper.name,note.name,sizeof(paper.name));
        if(!paper.name[0])paper.name[0]='-';
        auto reply=legacy::namedPlacePage(paper,guest.m_id,w.getSeed(),WorkshopReturnPage);
        reply.anchor=speaker.m_id;reply.move=note.role;reply.archiveDone=note.name[0]?1:0;
        out.scarPassages.push_back(reply);
        return;
    }
    if(!sponsoring)return;
    auto *other=repairPartner(w,speaker);
    if(!other){answer(2);return;}
    const auto &town=speaker.m_entityData.questZone;
    const auto key=disputeKey(town[0],town[1]);
    RepairNote signedBy;signedBy.day=w.m_day;signedBy.role=job;
    std::memcpy(signedBy.name,guest.m_entityData.name,sizeof(signedBy.name)-1);
    int result=-1;
    const bool saved=w.m_database.writeAtomically([&] {
        BytesIO prior;bool found=false;
        if(!w.m_database.readOptional(key,prior,found))return false;
        if(found) {
            int day=-1,role=-1;
            if(prior.size()!=2*sizeof(int) || !prior.take(day) || !prior.take(role) ||
               day<0 || day>w.m_day || !disputant(role))return false;
            if(day==w.m_day){result=0;return false;}
        }
        BytesIO decision;decision.write(&w.m_day,sizeof(int));decision.write(&job,sizeof(job));
        return w.m_database.write(key,decision) &&
               w.m_database.write(key+"/sponsor",reinterpret_cast<const char*>(&signedBy),sizeof(signedBy));
    });
    if(!saved){answer(result);return;}
    speaker.m_entityData.questZone[2]=ResidentTag|job|(HasStock<<8);
    other->m_entityData.questZone[2]=ResidentTag|wardRole(*other)|(CarryingBowl<<8);
    workSound(out,speaker,SoundMenuDropItem,.2f);
    answer(1);
}

void wardBarter(World &w,Creature &buyer,Creature &worker,ServerUpdates &out)
{
    const int role=wardRole(worker), action=wardActions(worker);
    // 2.2.11 (CookOrders.h): in new worlds a cook takes the ingredient from the traveler's hand
    // through the conversation's give slot; nothing set on the ground is cooked.
    if (cookorders::dropsRetired(w.m_livingGeography,w.m_marketTerritories)) return;
    if (w.m_client || buyer.m_entityData.hostilityType!=HostilityPlayer || buyer.m_entityData.hp<=0 ||
        worker.m_entityData.hp<=0 || !beside(buyer.m_entityData.position,worker.m_entityData.position,4.f)) return;
    const auto &id=worker.m_entityData.questZone;
    auto *record=w.getRecord(id[0]/2048,id[1]/2048);
    if (!record || record->kind!=Region::Record::SceneryCity) return;
    const auto p=townPlan(record->seed,int(record->center[0]),int(record->center[1]),record->radius);
    const int floor=(std::max)(10,int(record->height));
    const int hour=w.m_time/Hour;
    int ingredientId, dish;
    Point station;
    Zone *batch=nullptr;
    switch (role) {
        case Merchant:
            if (!(action&HasStock) || !marketHours(w.m_time) ||
                wardRaining(w.m_generationSeed,w.m_day,w.m_time,p.cx,p.cy)) return;
            batch=stockZone(w,p);
            if (!batch || batch->m_market.place!=OnDisplay || batch->m_market.units<=0) return;
            station=place(p,floor,wardMarket);
            ingredientId=MaterialItemMushroom; dish=ConsumableMushroomSpit; break;
        case Baker:
            if (!(action&AtWork) || hour<4 || hour>=19) return;
            station=place(p,floor,wardOven);
            ingredientId=MaterialItemPumpkin; dish=ConsumablePumpkinMuffin; break;
        case Keeper:
            if (!(action&AtInn) || hour<5 || hour>=23) return;
            station=place(p,floor,(action&CarryingBowl)?wardTableSide:wardPotSide);
            ingredientId=MaterialItemGinsengRoot; dish=ConsumableGinsengSoup; break;
        default:
            return;
    }
    if (!beside(worker.m_entityData.position,station,2.2f)) return;
    // At a kitchen either side of a chunk edge can hold the dropped ingredient.
    // Stock-limited market sales keep the offer and stock in the same SQLite row.
    for (int x=(int(station[0])-4)/256;x<=(int(station[0])+4)/256;++x) {
        for (int y=(int(station[1])-4)/256;y<=(int(station[1])+4)/256;++y) {
            Zone *z=w.zone(x,y);
            if (!z || (batch && z!=batch)) continue;
            for (auto &offering:z->m_items) {
                if (offering.dropDay<0 || offering.flags || !offering.availableTo(buyer.m_id,buyer.m_entityData.name) ||
                    offering.item.category!=ItemCategoryMaterial ||
                    offering.item.id!=ingredientId || !beside(offering.position,station,4.f) ||
                    !beside(offering.position,buyer.m_entityData.position,3.5f)) continue;
                const Item ingredient=offering.item;
                const bool dirty=z->m_modified;
                offering.item=Item();
                offering.item.category=ItemCategoryConsumable;
                offering.item.id=dish; offering.item.level=1;
                if (batch) --batch->m_market.units;
                z->m_modified=true;
                if (!commit(w,*z)) {
                    if (batch) ++batch->m_market.units;
                    offering.item=ingredient; z->m_modified=dirty;
                    return;
                }
                out.items.emplace_back(*z);
                workSound(out,worker,SoundDrop,.4f);
                return;
            }
        }
    }
}

static const wchar_t *crownWicketAdvice(const World &w,const Creature &warden,const Creature &visitor) {
    const auto &body=visitor.m_entityData;
    const auto plan=crownPlan(w.m_generationSeed,true);
    const auto post=crownLocal(plan,int(warden.m_entityData.position[0]),int(warden.m_entityData.position[1]));
    const int face=crownentry::edge(post.u,post.v);
    const auto here=crownLocal(plan,int(body.position[0]),int(body.position[1]));
    if(crownentry::distance(here.u,here.v,face,CrownWallRadius)<crownentry::Rear)
        return L"Going out? Step inside and let the city grille shut behind you.";
    if(body.level<crownentry::Rank)
        return body.level==crownentry::Rank-1?L"One more level. I can let you through at 80.":
            L"You need level 80 to enter. You can wait here with me.";
    bool held[2]{};
    for(const auto &entry:w.m_creatures) {
        const auto *other=entry.second;
        if(!other || other==&visitor)continue;
        const auto &guest=other->m_entityData;
        if(guest.hp<=0 || guest.hostilityType!=HostilityPlayer || guest.level>=crownentry::Rank)continue;
        const auto q=crownLocal(plan,int(guest.position[0]),int(guest.position[1]));
        if(crownentry::edge(q.u,q.v)!=face)continue;
        const int lane=crownentry::wicket(crownentry::lateral(q.u,q.v,face));
        if(lane<0)continue;
        const int axis=face<2?0:1;
        const float radial=(float(guest.position[axis]-Fixed(axis==0?plan.cx:plan.cy))-.5f)*
            ((face&1)?-1.f:1.f)-CrownWallRadius;
        const float feet=float(guest.position[2]-Fixed(crownGrade(plan,plan.cx,plan.cy)+1))-.5f*guest.appearance.size[2];
        crownentry::Traffic traffic{};
        crownentry::observe(traffic,radial,feet,guest.appearance.size[2],guest.level);
        held[lane]|=traffic.novice;
    }
    if(held[0] && held[1])return L"Both lanes are occupied. Let the younger travelers step back.";
    if(held[0])return L"Take the narrow wicket. A younger traveler is in the cartway.";
    if(held[1])return L"Take the cartway. A younger traveler is in the narrow wicket.";
    if(const auto *advice=crownentry::roadAdvice(visitor.m_gateTraveler.book,face))return advice;
    return L"Step between the grilles. The inner one opens after the outer one shuts.";
}

const wchar_t *wardLine(const World &w,const Creature &speaker,bool interacting)
{
    if(const auto *line=freightLine(w,speaker,interacting))return line;
    if (interacting) {
        if (const auto *line=town_depths::dialogue(speaker,w.m_livingGeography)) return line;
    }
    if (interacting && portResident(speaker.m_entityData.questZone[2])) {
        const int job=speaker.m_entityData.questZone[2]&255;
        if(speaker.m_entityData.classType==ClassNone && !portCounterHours(job,w.m_time/World::MillisecondsPerHour))
            return shutteredPortLine(job,speaker.m_entityData.questZone[0]!=0);
        return portLine(speaker.m_entityData.questZone[2],speaker.m_entityData.questZone[1]);
    }
    if (interacting && pilgrim(speaker.m_entityData.questZone[2])) {
        int tag=speaker.m_entityData.questZone[2];
        if (!w.m_localPlayer || unsigned(speaker.m_entityData.questZone[0])!=traveler::stamp(w.m_localPlayer->m_legacySeal.data())) tag&=~(8<<8);
        return pilgrimLine(tag);
    }
    if(interacting) {
        const int tag=speaker.m_entityData.questZone[2];
        if(const auto *words=houseDutyLine(tag))return words;
        if(const auto *words=portDutyLine(tag))return words;
    }
    if(interacting && w.m_livingGeography && w.m_localPlayer &&
       speaker.m_entityData.questZone[2]==(CrownTravelerTag|20))
        return crownWicketAdvice(w,speaker,*w.m_localPlayer);
    if(interacting && w.m_livingGeography && w.m_localPlayer && speaker.m_entityData.questZone[2]==CrownTravelerTag &&
       w.m_localPlayer->m_gateTraveler.book.closingDay()>=0)
        return L"Let me see those stamps. All four! Here, fold the corners in. That's how I used to carry mine.";
    if (interacting && (speaker.m_entityData.questZone[2]&0xffff0000)==CrownTravelerTag)
        return crownTravelLine(w.m_generationSeed,speaker.m_entityData.questZone[2]&255,w.m_livingGeography);
    // 2.2.39: the town watch on the field edge while raiders are camped outside (TownRaids.h).
    if (interacting && raids::watchman(speaker.m_entityData.questZone[2]))
        return raids::watchLine(speaker.m_entityData.questZone[2],w.m_time/Hour);
    const auto role=wardRole(speaker);
    if (role<0) return nullptr;
    const int flags=wardActions(speaker);
    if (interacting) {
        const bool moving=onTheMove(speaker);
        const int hour=w.m_time/Hour;
        // Stopped mid-walk: a remark about the way, never a line that belongs to their station.
        if(moving && !(flags&(AtWork|AtSupper|InDispute|HasLoad))) {
            switch(role) {
            case Baker:return hour>=4 && hour<17 ? L"Back to the oven before the crust catches." :
                                                   L"Bed for me. The oven's lit before sunrise.";
            case Smith:return hour>=6 && hour<18 ? L"Off to the forge. The coals should be up." :
                                                   L"The forge is banked. I'm heading in.";
            case Mender:return wetHere(w,speaker)?L"Rain's in. The rails will have to wait.":L"Off to look at the gate rails.";
            case Apprentice:return wetHere(w,speaker)?L"Running for the inn before I'm soaked.":L"Can't stop. Errands.";
            default:break;
            }
        }
        if(role==Hauler && (flags&HasLoad) && moving)
            return address(w,speaker,Merchant,L"Coming through. ",L"'s waiting on these supplies.");
        if(role==Apprentice && (flags&HasLoad) && moving)
            return address(w,speaker,Smith,L"Iron for ",L". Coming through.");
        if(role==Scout && w.m_livingGeography &&
           std::abs(int(speaker.m_entityData.position[0])-speaker.m_entityData.questZone[0]-7)<=3 &&
           std::abs(int(speaker.m_entityData.position[1])-speaker.m_entityData.questZone[1]+14)<=3)
            return L"The stair starts by the amber lamp. Turn right at the rail.";
        if(role==Apprentice && (flags&HasLoad))
            return address(w,speaker,PitPorter,L"Mind the landing. ",L" is taking iron to the smithy.");
        if(role==Apprentice && (flags&AtWork) && w.m_time>=5*Hour && w.m_time<9*Hour)
            return L"See the gray seam on that last step? That's good ore.";
        if(role==Apprentice && (flags&AtWork) && (flags&HasStock)) {
            static const wchar_t *const rows[]={L"Weeds come up faster than the beans. Every single day.",
                L"Mind the row. I only just turned it.",L"The scarecrow does nothing. The crows sit on its hat."};
            return pick(w,speaker,rows,3);
        }
        if(role==PitPorter && (flags&HasLoad))
            return address(w,speaker,Smith,L"This iron came up the tower. ",L" wants it for hoops.");
        if(role==Guard && (flags&InDispute))
            return L"Fen raiders took our ranger out past the fields. The cart stays in and I keep this gate until they're gone.";
        if(role==Guard && (flags&HasLoad))return L"Beyond the iron beacon. Two break the gate, then their bellman comes.";
        if(role==Guard && (flags&HasStock))return L"See the amber beacon? We lit it after the last red watch.";
        if(auto *recall=counterTalk(w,speaker,role,flags))return recall;
        if(auto *local=localTradeTalk(w,speaker,role,flags))return local;
        switch (role) {
            case PitPorter:
                if (flags&HasStock) return L"I've got the smith's iron. The cart gets its new axle today.";
                if (flags&CarryingBowl) return L"I'll rope the axle for one more shift. The lamps are lit, at least.";
                return flags&InDispute ? L"The mine cart broke. Choose the axle and I'll mend it."
                                       : L"I stop for bread before the pit opens.";
            case Lampwright:
                if (flags&HasStock) return L"I'm fitting lamp brackets at the inn.";
                if (flags&CarryingBowl) return L"The pit got its axle. These old lamps need new wicks.";
                return flags&InDispute ? L"The inn lamp broke. Choose the lamps and I'll mend it."
                                       : L"See my black thumb? A clean wick burns steady.";
            case Apprentice:
                if (w.m_time/Hour<10) return address(w,speaker,Baker,L"",L" keeps the first loaf for the smith. I carry it over.");
                if (w.m_time/Hour<14) return address(w,speaker,Smith,L"",L" lets me work the forge bellows after the bread run.");
                return address(w,speaker,Lampwright,L"",L" dries wicks by the inn stove. I fetch them.");
            case Baker:
                if (flags&AtSupper) return L"Flour's off my hands at last. Is there any stew left?";
                // 2.2.11 (CookOrders.h): the give slot replaced the ground drop in new worlds.
                if (cookorders::dropsRetired(w.m_livingGeography,w.m_marketTerritories))
                    return flags&AtWork ? L"The oven's hot. A good pumpkin makes a good muffin." :
                                          L"The oven will be warm before sunrise.";
                return flags&AtWork ? L"Set a pumpkin by my oven and I'll bake it into a muffin." :
                                      L"The oven will be warm before sunrise.";
            case Smith:
                if (flags&AtSupper) return address(w,speaker,Baker,L"I left the iron cooling. Pass the bowl, ",L".");
                return (flags&AtWork) ? L"The forge is hot. Have a look at my work." : L"I'll open the forge after sunrise.";
            case Hauler:
                if(w.m_livingGeography && w.m_marketTerritories>=7) {
                    if(!(flags&AtWork))return flags&AtInn?L"I left the barrow in the yard. There's time to eat.":L"My next load can wait a little.";
                    if(flags&CarryingBowl)return L"I'm taking the empty crates back. They'll need them at the other end.";
                    if((flags&(Sheltered|HasLoad))==(Sheltered|HasLoad))return L"Give me a moment to get these down.";
                    if(flags&HasLoad)return address(w,speaker,Merchant,L"Mind the wheels. ",L"'s expecting these.");
                    return flags&Sheltered?L"The heavy ones go in first. Otherwise the barrow tips.":L"I'm on my way to collect the next load.";
                }
                return (flags&HasLoad)?address(w,speaker,Merchant,L"Mind the wheels. ",L"'s waiting on these supplies.") : L"Waiting on the next load. Always waiting.";
            case Merchant:
                if (flags&Sheltered) return L"The stock is under cover. Come back in dry daylight.";
                if (!(flags&HasStock)) return address(w,speaker,Hauler,L"The trays are empty. ",L"'s late with the cart again.");
                if (cookorders::dropsRetired(w.m_livingGeography,w.m_marketTerritories))
                    return L"The grill's hot. Mushrooms roast best over oak.";
                return L"Set a mushroom at my feet and speak to me. I'll roast it for you.";
            case Keeper:
                if (w.m_livingGeography && w.m_time>=16*MarketHour &&
                    sky::night(w.m_generationSeed,w.m_day)==sky::Weather::Meteor)
                    return L"Watch the old barrows tonight. After three falling stars, search the grass for coloured glass.";
                if (cookorders::dropsRetired(w.m_livingGeography,w.m_marketTerritories))
                    return w.m_time/MarketHour>=5 && w.m_time/MarketHour<23 ?
                        L"Stew's on, and there are rooms upstairs. Four of them, all made up." :
                        L"The pot goes on at dawn. The rooms upstairs are quiet.";
                if (w.m_time/MarketHour>=5 && w.m_time/MarketHour<23)
                    return L"Put a ginseng root by me for a bowl. There's a bed if you're tired.";
                return L"The pot goes on at dawn. The bed is by the far wall.";
            case Mender:
                if(!(flags&AtWork)) {
                    return L"I fit the gate rails. A loose post rattles when you knock it.";
                }
                return L"The gate rails are back in. It will hold tonight.";
            case Guard:
                if(w.m_livingGeography && w.m_marketTerritories && w.m_day%3==0) {
                    // The seat's country has a name its people use (identity::territory).
                    thread_local std::wstring welcome;
                    const auto &home=speaker.m_entityData.questZone;
                    welcome=L"Welcome to "+identity::name(identity::territory(w.m_generationSeed,home[0],home[1]))+
                        L". I walk this street. Call me if there's trouble.";
                    return welcome.c_str();
                }
                return L"I walk this street. Call me if there's trouble.";
            case Scout: return w.m_marketTerritories>=7 ? L"Ever pulled the belfry rope by the square? The whole street looks up." :
                L"Ever heard the old bell on the main road? It hangs between two broken piers.";
            case Wayfarer:
                if(flags&HasLoad) return flags&HasStock ?
                    L"Someone stood their ground, so one of us came back. The lamp stays lit tonight." :
                    L"One pack fewer by the fire tonight. The lamp stays lit for the carts.";
                if (w.m_livingGeography && w.m_localPlayer) {
                    // Speak of the joined relic only when all three parts are really carried.
                    unsigned parts=0;
                    for (const auto &tab:w.m_localPlayer->m_inventory.m_inventoryTabs) for (const auto &stack:tab) {
                        int part=sky::relicIndex(stack.item);
                        if (stack.quantity>0 && part>=0 && part<sky::Meridian) parts|=1u<<part;
                    }
                    if (parts==7u)
                        return L"You carry the cinder, the glass and the silver crescent. Join them in a workbench jig. Wear it by sealed barrows after dusk.";
                    if (parts)
                        return L"That piece looks like part of an old sky relic. It had three parts once.";
                }
                return w.m_marketTerritories>=7 ? L"The belfry on the green by the square. The rope hangs right to the flagstones." :
                    L"Find two broken piers on the road. The bell hangs from the taller.";
            default: return nullptr;
        }
    }
    if((role==Baker || role==Smith) && (flags&AtSupper) &&
       regionalWard(w,speaker.m_entityData.questZone[0],speaker.m_entityData.questZone[1])) {
        const int phase=w.m_time/100%9000;
        const bool myTurn=role==Baker?phase<470:phase>=650 && phase<1190;
        if(!myTurn)return nullptr;
        for(const auto &entry:w.m_creatures) {
            const auto *other=entry.second;
            if(!other || other->m_entityData.hp<=0 || wardRole(*other)!=(role==Baker?Smith:Baker) ||
               !(wardActions(*other)&AtSupper) || other->m_entityData.questZone[0]!=speaker.m_entityData.questZone[0] ||
               other->m_entityData.questZone[1]!=speaker.m_entityData.questZone[1] ||
               !beside(speaker.m_entityData.position,other->m_entityData.position,8.f))continue;
            return role==Baker?address(w,speaker,Smith,L"",L", pass me your bowl. You left it empty again."):
                               address(w,speaker,Baker,L"Thank you, ",L". I thought there was only bread left.");
        }
    }
    if (disputant(role) && (flags&InDispute)) {
        const int phase=w.m_time/100%9000;
        if ((role==PitPorter && phase>=540) || (role==Lampwright && (phase<750 || phase>1400))) return nullptr;
        for (const auto &entry:w.m_creatures) {
            const Creature *other=entry.second;
            if (other && other->m_entityData.questZone[0]==speaker.m_entityData.questZone[0] &&
                other->m_entityData.questZone[1]==speaker.m_entityData.questZone[1] && wardRole(*other)==(role==PitPorter?Lampwright:PitPorter) &&
                (wardActions(*other)&InDispute) && other->m_entityData.hp>0 &&
                beside(speaker.m_entityData.position,other->m_entityData.position,6.f))
                return role==PitPorter ? address(w,speaker,Lampwright,L"The cart won't come up those steps on a split axle, ",L".")
                                       : L"And who'll see to unload it? There's one lamp left in the hall.";
        }
        return nullptr;
    }
    if ((role!=Scout && role!=Wayfarer) || !(flags&AtInn)) return nullptr;
    int phase=w.m_time/100%9000; // 90 real seconds at Alpha's usual world clock rate
    const wchar_t *line=nullptr;
    // 2.2.8 (revision 7): the bell hangs in the ward belfry by the square, not out on a road.
    const bool belfry=w.m_marketTerritories>=7;
    if (role==Scout && phase<520) line=belfry?L"Did you hear the bell by the square this afternoon?":L"Did you hear a bell on the road in?";
    if (role==Wayfarer && phase>=630 && phase<1190) line=belfry?L"Someone pulled the belfry rope. Nobody owns up to it.":L"Beyond the wall. The old tower split, but its bronze bell is still hanging.";
    if (role==Scout && phase>=1320 && phase<1920) line=belfry?L"The one on the green, past the fountain?":L"Through the timber arch and down the stone road?";
    if (role==Wayfarer && phase>=2080 && phase<2610) line=belfry?L"That's it. The rope hangs right to the stones.":L"That's the way. Look for the taller pier on the left.";
    // On some evenings the two fall to arguing over the old bell instead.
    if (w.m_time>=19*World::MillisecondsPerHour &&
        landHash(unsigned(w.m_generationSeed)^0x61726775u,w.m_day,speaker.m_entityData.questZone[0])%3u==0) {
        if (role==Scout && phase>=4200 && phase<4700) line=L"That bell is only the wind. Nobody rings it.";
        if (role==Wayfarer && phase>=4800 && phase<5300) line=L"Wind doesn't ring a bell on a still night.";
        if (role==Scout && phase>=5400 && phase<5900) line=L"Then go and stand under it after dark. I won't.";
        if (role==Wayfarer && phase>=6000 && phase<6500) line=L"Maybe I will. Pass the bread.";
    }
    if (!line) return nullptr;
    for (const auto &entry:w.m_creatures) {
        const Creature *other=entry.second;
        if (other && other->m_entityData.questZone[0]==speaker.m_entityData.questZone[0] &&
            other->m_entityData.questZone[1]==speaker.m_entityData.questZone[1] && wardRole(*other)==(role==Scout?Wayfarer:Scout) && (wardActions(*other)&AtInn) &&
            other->m_entityData.hp>0 && beside(speaker.m_entityData.position,other->m_entityData.position,8.f))
            return line;
    }
    return nullptr;
}

#include "ResidentChat.inl"

void wardRaindrops(World &w,const Creature &player,int elapsed,ServerUpdates &out)
{
    const bool drops=w.m_clock/110!=(w.m_clock-elapsed)/110;
    const bool road=w.m_clock/900!=(w.m_clock-elapsed)/900;
    if (elapsed<=0 || (!drops && !road)) return;
    const Point &pos=player.m_entityData.position;
    const int px=int(pos[0]),py=int(pos[1]),pz=int(pos[2]);
    const auto skyState=sky::at(w.m_generationSeed,w.m_day,w.m_time);
    const float amount=vigil::inside(w,pos)?vigil::weather(*w.m_vigil,vigil::where(pos)):
        sky::rainfall(skyState,w.m_generationSeed,px,py);
    if (amount<.05f) return;
    unsigned tick=unsigned(w.m_clock)/110;
    const float drift=ecology::wind(w.m_generationSeed,px,py,w.m_clock)*amount;
    // 2.2.6: in snow country (the field temperature that whitens the ground)
    // the front falls as slow drifting flakes; the border mixes the two.
    const Field *here=w.getField(px,py);
    const float snow=here?storm::snowShare(here->temperature):0.f;
    // A light shower stays sparse; a settled downpour fills the near air. Each drop is
    // its own particle draw on every client: 2.2.3's 24 a tick (~220 a second, ~280
    // alive) doubled 2.2.1's; 16 at full rain keeps the denser look for ~1.4x the cost.
    const int count=drops?2+int(6.f*amount+8.f*amount*amount):0;
    const int rainCount=int(float(count)*(1.f-snow)+.5f);
    const int flakeCount=drops && snow>.02f?int((1.f+4.f*amount)*snow+.5f):0;
    for (int i=0;i<flakeCount;++i) {
        unsigned sample=landHash(tick^0x534e4f57u,i,int(player.m_id));
        const int x=px+int(sample%27)-13, y=py+int((sample>>8)%27)-13;
        auto *field=w.getField(x,y);
        const int z=pz+3+int((sample>>16)%7);
        if (!field || ecology::sheltered(w,x,y,z-2) || wagonCover(w,x,y,pz)) continue;
        if (w.getBlock(x,y,z,nullptr).blockType()!=BlockAir) continue;
        ServerUpdates::ParticlePacket flake;
        flake.type=ecology::Snowflake; flake.count=1; flake.spread=.18f;
        flake.position={Fixed(x)+Fixed(float((sample>>20)&15)*.06f),Fixed(y)+Fixed(float((sample>>24)&15)*.06f),Fixed(z)};
        flake.acceleration={.30f+drift*1.4f,.10f+drift*.5f,-2.5f-.6f*amount};
        flake.color={.88f,.93f,.98f,.90f}; flake.size=.06f;
        out.particles.push_back(flake);
    }
    for (int i=0;i<rainCount;++i) {
        unsigned sample=landHash(tick,i,int(player.m_id));
        const int x=int(pos[0])+int(sample%27)-13, y=int(pos[1])+int((sample>>8)%27)-13;
        auto *field=w.getField(x,y);
        // A drop begins outdoors. Solid roofing blocks precipitation below it.
        const int z=int(pos[2])+6+int((sample>>16)%9);
        if (!field || ecology::sheltered(w,x,y,z-2) || wagonCover(w,x,y,pz)) continue;
        ServerUpdates::ParticlePacket drop;
        drop.type=ParticleRain; drop.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)};
        drop.color={.47f,.58f,.68f,.64f}; drop.acceleration={-1.4f-drift*2.5f,drift*.75f,-17.f-amount*3.f};
        drop.size=.075f; drop.count=1; drop.spread=.25f;
        out.particles.push_back(drop);
    }
    if (!road || snow>.5f) return;
    // Surface depressions retain their shape as the player turns. Sample
    // actual exposed road tops, including stepped grades at the town gate.
    for(int gx=(px-15)/3;gx<=(px+15)/3;++gx) for(int gy=(py-15)/3;gy<=(py+15)/3;++gy) {
        unsigned h=landHash(w.m_generationSeed^0x6d756475u,gx,gy);
        if (h%5>1) continue;
        int x=gx*3+int((h>>5)%3),y=gy*3+int((h>>8)%3);
        auto *f=w.getField(x,y); if(!f) continue;
        int i=f->m_size-1;
        while(i>=0 && !f->m_blocks[i].isSolid()) --i;
        if(i<0 || f->m_blocks[i].blockType()!=BlockRoad || std::abs(f->m_baseZ+i+1-pz)>9) continue;
        const int ground=f->m_baseZ+i+1;
        if (ecology::sheltered(w,x,y,ground) || wagonCover(w,x,y,ground)) continue;
        ServerUpdates::ParticlePacket patch;
        patch.type=ecology::RoadSheen; patch.count=1; patch.spread=0.f;
        patch.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(ground)+.014f};
        patch.size=.44f+float((h>>12)&3)*.10f;
        const auto &base=f->m_blocks[i].color;
        patch.color={float(base[0])*.0022f+.035f,float(base[1])*.0021f+.033f,float(base[2])*.0022f+.03f,1};
        patch.acceleration={float((h>>18)&1),0,0}; out.particles.push_back(patch);
    }
}
} // namespace wollay
} // namespace cube
