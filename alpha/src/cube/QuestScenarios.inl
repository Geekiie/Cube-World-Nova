// 2.2.9 guild scenarios and dungeon expeditions: the host side (include/cube/QuestScenarios.h has the
// table). Included once, at the end of TownGuild.cpp, so it shares that unit's Book, pay() and
// confirm(). See notes229/quest-scenarios.md.
//
// Schedule: a hall's board is dealt in six-day periods (six real hours at one-hour days). On each period, the warden's (slot 0), the
// factor's (slot 1) and the messenger's (slot 4) papers each carry a scenario on most periods, and the
// cartographer's paper (slot 3) an expedition to a real Alpha dungeon near the town. Which scenario is a
// pure function of the seed, the town and the period, filtered by the town's country, climate, coast
// and level band, weighted by rarity (common 100, uncommon 40, rare 14, legendary 4).
//
// Site: posted for the period's six days; taken work keeps its site three days longer. The site is built
// into air only (its blocks are taken away again exactly), its actors are runtime creatures raised
// while a traveler is within 130 blocks, and its state lives at nova/guild/scenario/site/v1/... . A
// traveler's own work is the scenario ledger at nova/guild/scenario/v1/<seal> (the v1 Book is untouched).
#include "cube/QuestScenarios.h"
#include "cube/LookAtPlayerBehavior.h"
#include "cube/RandomWalkBehavior.h"
#include "cube/TendRound.h"
#include "cube/WollayDungeonState.h"
#include "cube/CapitalAuction.h"   // patch 731
#include "cube/RestSeat.h"
#include "cube/DropIdentity.h"
#include "cube/SettlementVoices.h"
#include <map>
#include <set>
#include <tuple>
#include <unordered_map>

namespace cube { namespace guild {
namespace scenario_host {
using namespace ::cube::quests;
// 2.2.9 clock: one game day is one real hour (WorldClockRate 24), so a period of six days stays on
// a board for about six hours of play, a couple of sessions; taken work keeps three more days.
constexpr int Period=6, Grace=3, ExpeditionDays=14;
constexpr int Layer=16;                        // passage layer of a scenario notice or line
constexpr int Slots[]={0,1,4};                 // the papers a scenario may take
constexpr int ExpeditionSlot=3;
// Patch 731 (the player, 2026-12-10: "a rare messenger saying the king and queen request your presence, leading to
// epic quests, many kinds varying by region"): a grand capital's king and queen hold one charge of their own
// in most periods (QuestScenarios.h Royal rows). It is on no board. A royal messenger finds a member of
// Silver rank or better inside the walls and summons them, the charge is offered and paid at the throne, and
// its site stands well beyond the walls only once somebody has taken it.
constexpr int RoyalSlot=5, RoyalRank=2, HeraldIndex=200;
enum Stage { Fresh=0, Unlocked=1, Following=2, Resolved=3 };
// Speech beats (passage move).
enum Beat { BTaken=1, BPaid, BWorking, BAlready, BFull, BOthers, BLocked, BFreed, BFollowing, BHome, BBound, BCalm,
            BChallenge, BBegin, BWaiting, BFound, BExpired, BRankLow, BSpiritWait, BNotYet, BOffer,
            // Patch 731, the crown's charges: the messenger's summons, then the king's or queen's own words.
            BSummons, BRoyalOffer, BRoyalTaken, BRoyalPaid, BRoyalWorking, BRoyalIdle, BRoyalRank, BRoyalFull };
int periodOf(int day){return day<0?0:day/Period;}
int periodStart(int period){return period*Period;}
long long townKey(int x,int y){return (static_cast<long long>(x)<<32)|unsigned(y);}

// ---- the town ------------------------------------------------------------------------------------
struct Town { bool desk=false; int x=0,y=0,radius=0,level=1,band=0; unsigned setting=0;
              bool coast=false; int coastX=0,coastY=0; unsigned key=0; int biome=0; };
// encounterLevel is flat per region: 1-4 near the first town, then +7 a ring (8-11, 15-18, 22-25 ...).
int bandOf(int level){return level<=4?0:level<=11?1:level<=18?2:level<=25?3:4;}
const Town &town(World &w,int x,int y) {
    static std::map<long long,Town> cache;
    auto it=cache.find(townKey(x,y));
    if(it!=cache.end())return it->second;
    if(cache.size()>256)cache.clear();
    Town t;t.x=x;t.y=y;
    const auto *record=w.getRecord(x/2048,y/2048);
    t.desk=frontDesk(w,x,y);
    t.radius=record?int(record->radius):60;
    t.level=(std::max)(1,wollay::encounterLevel(w.m_generationSeed,x,y,0,true,true));
    t.band=bandOf(t.level);
    t.key=wollay::landHash(unsigned(w.m_generationSeed)^0x51534e31u,x/16,y/16);
    const auto land=wollay::landAt(w.m_generationSeed,x,y,true,true);
    t.biome=land.biome;
    t.setting=land.biome==wollay::Savanna?Grass:land.biome==wollay::DeadLands?Dead:land.biome==wollay::Swamp?Fen:
              land.biome==wollay::Mushroom?Myco:Green;
    const float heat=w.blendedTemperature(x,y),wet=w.blendedHumidity(x,y);
    if(heat<.25f)t.setting|=Cold;
    if(heat>=.75f && wet<.35f)t.setting|=Hot;
    // 2.2.17: a grand walled city (City or Capital, revision 7) posts work in its own sewers and lanes.
    if(record && record->kind==Region::Record::SceneryCity) {
        const auto plan=wollay::townPlan(record->seed,int(record->center[0]),int(record->center[1]),record->radius,true);
        if(wollay::organic::grandCity(plan))t.setting|=City;
        // Patch 731: a grand capital deals its own work, and its walls stand further out than its record's radius.
        if((t.setting&City) && plan.size==wollay::Capital && plan.extent>=wollay::GrandExtent) {
            t.setting|=Seat;
            t.radius=(std::max)(t.radius,plan.extent+60);
        }
    }
    // A shore within reach: the first of 24 bearings whose ground lies just above the sea.
    for(int ring=0;ring<3 && !t.coast;++ring)for(int k=0;k<8;++k) {
        const float turn=float(k*45+ring*15+int(t.key%45u))*.0174533f,reach=float(t.radius+110+ring*80);
        const int px=x+int(std::lround(std::cos(turn)*reach)),py=y+int(std::lround(std::sin(turn)*reach));
        const float h=w.terrainHeight(px,py,nullptr);
        if(h>=.5f && h<3.5f){t.coast=true;t.coastX=px;t.coastY=py;t.setting|=Coast;break;}
    }
    return cache[townKey(x,y)]=t;
}
bool fits(const Scenario &s,const Town &t,bool royal=false) {
    if(bool(s.lands&Royal)!=royal)return false;   // patch 731: the crown's charges are never dealt to a board
    if(((s.lands^t.setting)&Seat))return false;   // patch 731: a capital's work is its own, and nobody else's
    if(t.band<s.bandLo || t.band>s.bandHi)return false;
    if((s.lands&Biomes) && !(s.lands&t.setting&Biomes))return false;
    const unsigned need=s.lands&(Cold|Hot|Coast|City);
    return (t.setting&need)==need;
}
bool slotFits(const Scenario &s,int slot) {
    switch(slot) {
    case 0: return s.goal==Slay || s.goal==Clear || s.goal==Defend || s.goal==Duel;
    case 1: return s.goal==Recover || s.goal==Salvage || s.goal==Escort || s.goal==Cleanse || s.goal==Clear;
    case 4: return s.goal==Captive || s.goal==Lost || s.goal==Calm || s.goal==Escort || s.goal==Cleanse;
    default: return false;
    }
}
// The raw pick for one slot of one period (-1 for none).
int pick(World &w,const Town &t,int period,int slot,int avoidA,int avoidB) {
    const unsigned h=wollay::landHash(t.key^unsigned(w.m_generationSeed),period*7+slot,0x5143);
    static const unsigned chance[]={85,65,0,80,60,70};
    const bool royal=slot==RoyalSlot;   // the crown has a charge in seven periods of ten, any of its kinds alike
    if(royal?(!(t.setting&Seat) || h%100u>=chance[slot]):(!(t.setting&Seat) && h%100u>=chance[slot]))return -1;   // patch 731: a capital's board is never short of work
    int n=0;const auto *all=table(n);
    unsigned total=0;
    static const unsigned weight[]={100,40,14,4};
    auto suits=[&](int i){return i!=avoidA && i!=avoidB && fits(all[i],t,royal) && (royal || slotFits(all[i],slot));};
    for(int i=0;i<n;++i)if(suits(i))total+=royal?10u:weight[all[i].tier];
    if(!total)return -1;
    unsigned roll=(h>>8)%total;
    for(int i=0;i<n;++i) {
        if(!suits(i))continue;
        const unsigned wgt=royal?10u:weight[all[i].tier];
        if(roll<wgt)return i;
        roll-=wgt;
    }
    return -1;
}
int choose(World &w,const Town &t,int period,int slot) {
    // No scenario repeats on one board, and none is posted twice running at a hall.
    const int a=slot==0?-1:pick(w,t,period,0,-1,-1);
    const int b=slot==4?pick(w,t,period,1,a,-1):-1;
    int prior=pick(w,t,period-1,slot,-1,-1);
    int chosen=pick(w,t,period,slot,a,b);
    if(chosen>=0 && chosen==prior)chosen=pick(w,t,period,slot,prior,a>=0?a:b);
    return chosen;
}

// ---- 2.2.17: city work (grand walled cities only) --------------------------------------------------
// The sewer cisterns and back lanes of the city at (x,y), as CityQuarters.inl lays them: every alley of
// at least 24 blocks has a sewer in a capital, every other one in a city; a lane's trouble stands six
// blocks short of its dead end. index picks one; px/py is the world column, feet the floor to stand on
// (the cistern floor for a sewer, -100000 for a lane: its ground is read where it stands).
bool cityPlace(World &w,int x,int y,bool sewer,unsigned index,int &px,int &py,int *feet=nullptr,int matchX=0,int matchY=0) {
    const auto *r=w.getRecord(x/2048,y/2048);
    if(!r || r->kind!=Region::Record::SceneryCity)return false;
    const auto plan=wollay::townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius,true);
    if(!wollay::organic::grandCity(plan))return false;
    const auto &L=wollay::organic::lots(plan);
    const bool capital=plan.size==wollay::Capital;
    std::vector<int> found;
    for(size_t i=0;i<L.alleys.size();++i) {
        const auto &a=L.alleys[i];
        const float len=std::hypot(a.u1-a.u0,a.v1-a.v0);
        if(sewer?(len<24.f || (!capital && (i%2u))):len<16.f)continue;
        found.push_back(int(i));
    }
    if(found.empty())return false;
    auto place=[&](int i,int &ox,int &oy,int &oz) {
        const auto &a=L.alleys[size_t(i)];
        const float len=std::hypot(a.u1-a.u0,a.v1-a.v0),du=(a.u1-a.u0)/len,dv=(a.v1-a.v0)/len;
        const int u=sewer?int(std::lround(a.u1+du*10)):int(std::lround(a.u1-du*6));
        const int v=sewer?int(std::lround(a.v1+dv*10)):int(std::lround(a.v1-dv*6));
        ox=plan.cx+(plan.turn?v:u);oy=plan.cy+(plan.turn?u:v);
        oz=sewer?wollay::townPublicFloor(plan,int(r->height))+wollay::terraceAt(plan,int(a.u1),int(a.v1))-1-11+1:-100000;
    };
    int oz=0;
    if(matchX || matchY) {
        for(int i:found){int ox,oy;place(i,ox,oy,oz);if(ox==matchX && oy==matchY){px=ox;py=oy;if(feet)*feet=oz;return true;}}
        return false;
    }
    place(found[(index>>5)%found.size()],px,py,oz);
    if(feet)*feet=oz;
    return true;
}

// ---- a posting -----------------------------------------------------------------------------------
struct Posting {
    int id=-1;          // scenario index, or FirstExpedition + variant
    int slot=0,period=0,level=1,needed=1,reward=0;
    int nx=0,ny=0;      // where the site stands (nominal; the anchor settles within 24 blocks)
    int siteKind=0;     // an expedition's scenery kind
    bool hard=false,legend=false;
};
int requiredCount(const Scenario &s) {
    switch(s.goal) {
    case Slay: case Recover: case Duel: return 1;
    case Clear: case Cleanse: case Defend: return s.crew.count+s.boss.count;
    case Salvage: return s.extra.count;
    default: return 1;
    }
}
bool expedition(int id){return id>=FirstExpedition && id<FirstExpedition+ExpeditionKinds;}
Posting compute(World &w,int x,int y,int period,int slot);
// Postings are pure functions of the world; the host asks for the same few many times a second.
Posting posting(World &w,int x,int y,int period,int slot) {
    static std::map<std::tuple<long long,int,int>,Posting> cache;
    const auto key=std::make_tuple(townKey(x,y),period,slot);
    auto it=cache.find(key);
    if(it!=cache.end())return it->second;
    if(cache.size()>512)cache.clear();
    return cache[key]=compute(w,x,y,period,slot);
}
Posting compute(World &w,int x,int y,int period,int slot) {
    Posting p;p.slot=slot;p.period=period;
    const Town &t=town(w,x,y);
    if(!t.desk || period<0)return p;
    p.level=t.level;
    if(slot==ExpeditionSlot) {
        // A real Alpha dungeon within two squares of the town, at or near the town's level, not freshly cleared.
        const unsigned h=wollay::landHash(t.key^unsigned(w.m_generationSeed),period,0x45585044);
        // Always offer an appropriate uncleared dungeon when one is within reach.
        struct Candidate{int sx,sy,kind,level;float d;};
        Candidate found[24];int n=0;
        for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j) {
            auto *r=w.getRecord(x/2048+i,y/2048+j);
            if(!r || !wollay::hasDungeon(r->kind) || n>=24)continue;
            if(r->level>t.level+6 || r->level+8<t.level)continue;
            if(r->mission.kind==MissionDungeon && r->mission.progress==MissionCompleted)continue;
            const float dx=float(int(r->center[0])-x),dy=float(int(r->center[1])-y);
            const float d=std::sqrt(dx*dx+dy*dy);
            if(d<float(t.radius+120) || d>5000.f)continue;
            found[n++]={x/2048+i,y/2048+j,int(r->kind),int(r->level),d};
        }
        if(!n)return p;
        const auto &c=found[(h>>8)%unsigned(n)];
        auto *r=w.getRecord(c.sx,c.sy);
        p.id=FirstExpedition+int((h>>16)%unsigned(ExpeditionKinds));
        p.nx=int(r->center[0]);p.ny=int(r->center[1]);p.siteKind=c.kind;p.level=(std::max)(1,c.level);
        p.needed=1;p.reward=6+(std::min)(24,int(c.d/220.f))+bandOf(p.level)*3+(p.id==FirstExpedition?0:6);
        return p;
    }
    const bool royal=slot==RoyalSlot;
    // The crown never asks the same thing two periods running.
    const int id=royal?pick(w,t,period,slot,pick(w,t,period-1,slot,-1,-1),-1):choose(w,t,period,slot);
    const auto *s=scenario(id);
    if(!s)return p;
    p.id=id;
    p.needed=requiredCount(*s);
    static const int base[]={6,10,16,30};
    p.reward=base[s->tier]+t.band*2+(s->goal==Captive || s->goal==Escort?3:0)+(s->goal==Clear?2:0);
    p.hard=s->tier>=Rare;p.legend=s->tier==Legend;
    if(royal) {
        // Harder than anything on the capital's board, and the treasury pays for it. The place is a good
        // walk beyond the walls: 260 to 520 blocks, on dry ground where a bearing has any.
        p.level=t.level+2;
        p.reward=70+t.band*10+(s->tier==Legend?20:0);
        const unsigned rh=wollay::landHash(t.key,period*5+slot,0x524f5941);
        if((s->lands&Coast) && t.coast){p.nx=t.coastX;p.ny=t.coastY;return p;}
        const float out=float(t.radius+260+int((rh>>4)%260u));
        for(int k=0;k<12;++k) {
            const float turn=float(int(rh%360u)+k*30)*.0174533f;
            p.nx=x+int(std::lround(std::cos(turn)*out));p.ny=y+int(std::lround(std::sin(turn)*out));
            if(w.terrainHeight(p.nx,p.ny,nullptr)>=4.f)break;
        }
        return p;
    }
    // Where: on the town's coast for shore work, at the edge of the fields for a raid, otherwise out in
    // the country on a seeded bearing, kept off the water.
    const unsigned h=wollay::landHash(t.key,period*5+slot,0x53495445);
    if(s->lands&Coast) { p.nx=t.coastX;p.ny=t.coastY;return p; }
    if(s->lands&City) {
        // 2.2.17: a sewer cistern or a back lane's dead end of the city (CityQuarters.inl lays them).
        if(cityPlace(w,x,y,s->site==Sewer,h,p.nx,p.ny))return p;
        p.id=-1;return p;
    }
    const float reach=float(t.radius)+(s->goal==Defend?34.f:float(110+int((h>>4)%130u)));
    for(int k=0;k<8;++k) {
        const float turn=float(int(h%360u)+k*45)*.0174533f;
        p.nx=x+int(std::lround(std::cos(turn)*reach));p.ny=y+int(std::lround(std::sin(turn)*reach));
        if(w.terrainHeight(p.nx,p.ny,nullptr)>=4.f)break;
    }
    return p;
}
// Packs a posting into a passage's discoveries: id, compass octant (0 is -y, which the compass calls south: the
// words in TownGuildSpeech.cpp passageCompass follow the compass since patch 725), distance, scenery kind.
unsigned packWhere(const Posting &p,int townX,int townY) {
    const double dx=double(p.nx-townX),dy=double(p.ny-townY);
    const int octant=int(std::lround(std::atan2(dx,-dy)*4./3.14159265358979)+8)&7;
    const int unit=expedition(p.id)?25:10;
    const int steps=(std::min)(511,int(std::sqrt(dx*dx+dy*dy)/unit+.5));
    return unsigned(p.id&255)|unsigned(octant)<<8|unsigned(steps)<<11|unsigned(p.siteKind&15)<<20|(expedition(p.id)?keeper_names::siteCode(p.nx,p.ny)<<24:0u);
}

// ---- the traveler's ledger -----------------------------------------------------------------------
struct Held { int townX=0,townY=0,period=-1,slot=0,id=-1,accepted=0,state=0,level=1,reward=0,needed=1,siteX=0,siteY=0; };
struct Ledger { int version=1; Held held[4]; unsigned claimed[8]{}; };
std::string ledgerKey(const Creature &p){return traveler::key("nova/guild/scenario/v1/",p.m_legacySeal.data());}
std::map<std::string,Ledger> &ledgers(){static std::map<std::string,Ledger> cache;return cache;}
bool readLedger(World &w,const Creature &p,Ledger &out) {
    const auto key=ledgerKey(p);
    if(key.empty())return false;
    auto &cache=ledgers();
    auto it=cache.find(key);
    if(it!=cache.end()){out=it->second;return true;}
    BytesIO bytes;bool found=false;
    if(!w.m_database.readOptional(key,bytes,found))return false;
    out=Ledger{};
    if(found) {
        if(bytes.size()!=int(sizeof(out)))return false;
        std::memcpy(&out,bytes.data(),sizeof(out));
        if(out.version!=1)return false;
    }
    if(cache.size()>64)cache.clear();
    cache[key]=out;
    return true;
}
bool writeLedger(World &w,const Creature &p,const Ledger &l) {
    const auto key=ledgerKey(p);
    if(key.empty() || !w.m_database.write(key,reinterpret_cast<const char*>(&l),sizeof(l)))return false;
    ledgers()[key]=l;
    return true;
}
bool lastDay(const Held &h,int day) {
    return day<=periodStart(h.period)+(expedition(h.id)?ExpeditionDays:Period-1+Grace);
}

// ---- the site ------------------------------------------------------------------------------------
struct Site {
    int version=1,id=-1,anchored=0,x=0,y=0,z=0,stage=Fresh;
    unsigned dead=0;
    int resolvedDay=-1,taken=0,laid=0,cleaned=0,cx=0,cy=0,cz=0,tries=0,shape=-1;
};
std::string siteKey(int tx,int ty,int period,int slot) {
    return "nova/guild/scenario/site/v1/"+std::to_string(tx)+"_"+std::to_string(ty)+"/"+std::to_string(period)+"/"+std::to_string(slot);
}
std::map<std::string,Site> &sites(){static std::map<std::string,Site> cache;return cache;}
Site &site(World &w,int tx,int ty,int period,int slot) {
    const auto key=siteKey(tx,ty,period,slot);
    auto &cache=sites();
    auto it=cache.find(key);
    if(it!=cache.end())return it->second;
    if(cache.size()>200)cache.clear();
    Site s;BytesIO bytes;bool found=false;
    if(w.m_database.readOptional(key,bytes,found) && found && bytes.size()==int(sizeof(s))) {
        std::memcpy(&s,bytes.data(),sizeof(s));
        if(s.version!=1)s=Site{};
    }
    return cache[key]=s;
}
void saveSite(World &w,int tx,int ty,int period,int slot,const Site &s) {
    w.m_database.write(siteKey(tx,ty,period,slot),reinterpret_cast<const char*>(&s),sizeof(s));
}
// The towns' laid sites, so a site whose time is long past is still taken down when someone comes by.
struct Laid { int version=1,count=0; int period[12]{},slot[12]{}; };
std::string laidKey(int tx,int ty){return "nova/guild/scenario/laid/v1/"+std::to_string(tx)+"_"+std::to_string(ty);}
std::map<long long,Laid> &laidCache(){static std::map<long long,Laid> cache;return cache;}
Laid &laid(World &w,int tx,int ty) {
    auto &cache=laidCache();
    auto it=cache.find(townKey(tx,ty));
    if(it!=cache.end())return it->second;
    Laid l;BytesIO bytes;bool found=false;
    if(w.m_database.readOptional(laidKey(tx,ty),bytes,found) && found && bytes.size()==int(sizeof(l)))std::memcpy(&l,bytes.data(),sizeof(l));
    if(l.version!=1 || l.count<0 || l.count>12)l=Laid{};
    return cache[townKey(tx,ty)]=l;
}
void noteLaid(World &w,int tx,int ty,int period,int slot,bool add) {
    Laid &l=laid(w,tx,ty);
    int at=-1;
    for(int i=0;i<l.count;++i)if(l.period[i]==period && l.slot[i]==slot)at=i;
    if(add==(at>=0))return;
    if(add) {
        if(l.count==12){for(int i=1;i<12;++i){l.period[i-1]=l.period[i];l.slot[i-1]=l.slot[i];}--l.count;}
        l.period[l.count]=period;l.slot[l.count]=slot;++l.count;
    } else {
        for(int i=at+1;i<l.count;++i){l.period[i-1]=l.period[i];l.slot[i-1]=l.slot[i];}
        --l.count;
    }
    w.m_database.write(laidKey(tx,ty),reinterpret_cast<const char*>(&l),sizeof(l));
}
bool live(const Site &s,int period,int day,bool posted) {
    if(day<periodStart(period))return false;
    if(day<=periodStart(period)+Period-1)return posted;
    return s.taken && day<=periodStart(period)+Period-1+Grace;
}

// ---- site blocks: built only into air, taken down only where the block is still ours --------------
using Tone=plasma::Vector<3,unsigned char>;
struct Piece { signed char dx,dy,dz; unsigned char variant; Block block; }; // variant: 0 always, 1 before, 2 after
struct Palette { Tone stone,stone2,turf,earth,wood,dark,cloth,glow,bad,good; };
Palette palette(const Town &t) {
    Palette p{Tone(128,124,116),Tone(104,100,94),Tone(82,130,58),Tone(110,84,58),Tone(112,78,48),Tone(70,50,34),
              Tone(170,150,110),Tone(255,190,90),Tone(150,60,200),Tone(110,200,255)};
    if(t.setting&Cold){p.stone=Tone(176,186,198);p.stone2=Tone(150,160,174);p.turf=Tone(236,240,246);p.earth=Tone(176,176,186);}
    else if(t.setting&Hot){p.stone=Tone(212,182,128);p.stone2=Tone(186,156,108);p.turf=Tone(224,196,138);p.earth=Tone(194,164,112);}
    else switch(t.biome) {
    case wollay::Savanna: p.stone=Tone(196,168,120);p.stone2=Tone(170,144,100);p.turf=Tone(150,148,70);p.earth=Tone(150,112,72);break;
    case wollay::DeadLands: p.stone=Tone(88,84,90);p.stone2=Tone(70,66,72);p.turf=Tone(92,90,72);p.earth=Tone(78,70,62);p.glow=Tone(150,220,160);break;
    case wollay::Swamp: p.stone=Tone(96,110,92);p.stone2=Tone(78,90,74);p.turf=Tone(70,100,60);p.earth=Tone(72,64,50);break;
    case wollay::Mushroom: p.stone=Tone(130,118,140);p.stone2=Tone(108,98,118);p.turf=Tone(110,80,120);p.earth=Tone(90,70,72);p.glow=Tone(90,240,210);break;
    default: break;
    }
    return p;
}
void build(const Scenario &s,const Town &t,unsigned seed,std::vector<Piece> &out) {
    if(s.site==Sewer || s.site==Alley)return; // 2.2.17: the city's own cisterns and lanes are the site
    const Palette c=palette(t);
    auto put=[&](int dx,int dy,int dz,Tone tone,int type,int variant=0) {
        out.push_back({(signed char)dx,(signed char)dy,(signed char)dz,(unsigned char)variant,Block(tone,(unsigned char)type)});
    };
    auto mix=[&](int a,int b,int k){return wollay::landHash(seed,a*31+b,k);};
    auto mound=[&](float r,int height,Tone top,Tone body,bool hollow) {
        // A dome with a chamber and an entrance on +x.
        const int R=int(r);
        for(int dx=-R;dx<=R;++dx)for(int dy=-R;dy<=R;++dy) {
            const float d=std::sqrt(float(dx*dx)+float(dy*dy)*1.25f);
            if(d>r)continue;
            const int h=int(std::lround(height*(1.f-(d/r)*(d/r))))+((mix(dx,dy,1)%5u)==0?1:0);
            for(int dz=0;dz<=h;++dz) {
                const bool chamber=hollow && d<r-2.6f && dz<=2 && dz<h-1;
                const bool tunnel=hollow && dx>0 && dy>=-1 && dy<=0 && dz<=2;
                if(chamber || tunnel)continue;
                put(dx,dy,dz,dz==h?top:body,dz==h?BlockGrass:BlockBuilding);
            }
        }
        if(hollow) {
            for(int dy=-2;dy<=1;++dy)put(R,dy,3,c.stone,BlockBuilding);
            for(int dz=0;dz<=2;++dz){put(R,-2,dz,c.stone,BlockBuilding);put(R,1,dz,c.stone,BlockBuilding);}
            put(-R+3,0,1,c.glow,13);
        }
    };
    switch(s.site) {
    case Barrow: mound(7.f,5,c.turf,c.earth,true);break;
    case IceDen: mound(7.f,5,c.turf,Tone(170,214,236),true);
        for(int k=0;k<6;++k)put(-5+2*k,int(mix(k,0,2)%3u)-1,0,Tone(200,236,250),BlockBuilding);break;
    case Adit:
        mound(6.f,6,c.turf,c.earth,true);
        for(int dz=0;dz<=3;++dz){put(6,-2,dz,c.wood,BlockTree);put(6,1,dz,c.wood,BlockTree);}
        for(int dy=-2;dy<=1;++dy)put(6,dy,3,c.dark,BlockTree);
        for(int dx=7;dx<=10;++dx){put(dx,-1,0,Tone(70,72,76),BlockBuilding);put(dx,0,0,Tone(70,72,76),BlockBuilding);}
        put(9,2,0,c.wood,BlockBuilding);put(9,2,1,Tone(80,80,84),BlockBuilding);break;
    case Moor: case Ruin: case Tower: case Crypt: {
        if(s.site==Tower) {
            for(int dx=-2;dx<=2;++dx)for(int dy=-2;dy<=2;++dy) {
                if(std::abs(dx)<2 && std::abs(dy)<2)continue;
                const int top=7+int(mix(dx,dy,3)%3u);
                for(int dz=0;dz<=top;++dz) {
                    if(dx==2 && dy==0 && dz<=2)continue; // door
                    if(dz==6 && (dx==0 || dy==0))continue; // windows
                    put(dx,dy,dz,dz%3==2?c.stone2:c.stone,BlockBuilding);
                }
            }
            put(0,0,6,c.bad,13);break;
        }
        if(s.site==Crypt) {
            for(int dx=-3;dx<=3;++dx)for(int dy=-2;dy<=2;++dy)for(int dz=0;dz<=4;++dz) {
                const bool wall=std::abs(dx)==3 || std::abs(dy)==2 || dz==4;
                if(!wall)continue;
                if(dx==3 && dy>=-1 && dy<=0 && dz<=2)continue;
                put(dx,dy,dz,dz==4?c.stone2:c.stone,BlockBuilding);
            }
            put(-1,0,0,c.stone2,BlockBuilding);put(-2,0,0,c.stone2,BlockBuilding);
            put(4,-2,2,Tone(110,170,255),13);put(4,1,2,Tone(110,170,255),13);break;
        }
        // A former manor on the moor is removed by exact position, material and colour.
        // The other ruin scenarios keep their stonework where the ground can support it.
        const size_t firstMasonry=out.size();
        for(int dx=-6;dx<=6;++dx)for(int dy=-6;dy<=6;++dy) {
            if(std::abs(dx)!=6 && std::abs(dy)!=6)continue;
            const int h=int(mix(dx,dy,4)%4u);
            if(dx==6 && std::abs(dy)<=1)continue;
            for(int dz=0;dz<h;++dz)put(dx,dy,dz,(dx+dy+dz)%3?c.stone:c.stone2,BlockBuilding);
        }
        for(int a:{-4,4})for(int b:{-4,4}) {
            const int h=2+int(mix(a,b,5)%5u);
            for(int dz=0;dz<h;++dz)put(a,b,dz,c.stone,BlockBuilding);
        }
        put(0,0,0,c.stone2,BlockBuilding);put(1,0,0,c.stone2,BlockBuilding);put(0,0,1,c.glow,13);
        for(int k=0;k<7;++k)put(int(mix(k,1,6)%9u)-4,int(mix(k,2,6)%9u)-4,0,c.stone2,BlockBuilding);
        for(size_t index=firstMasonry;index<out.size();++index)out[index].variant=s.site==Moor?3:4;
        break;
    }
    case Grove: case SporeRing: {
        if(s.site==Grove) {
            for(int dx=-8;dx<=8;++dx)for(int dy=-8;dy<=8;++dy) {
                const float d=std::sqrt(float(dx*dx+dy*dy));
                if(d<6.6f || d>8.2f || (dx>5 && std::abs(dy)<=1))continue;
                const int h=2+int(mix(dx,dy,7)%2u);
                for(int dz=0;dz<=h;++dz)put(dx,dy,dz,dz==h?Tone(70,128,52):Tone(54,104,42),BlockLeaves);
            }
            for(int k=0;k<6;++k)put(int(mix(k,3,8)%9u)-4,int(mix(k,4,8)%9u)-4,0,k%2?Tone(120,150,255):Tone(255,170,210),13);
            put(0,0,0,c.stone,BlockBuilding);put(0,0,1,c.stone2,BlockBuilding);
        } else {
            for(int k=0;k<7;++k) {
                const float turn=float(k)*.8976f+float(seed%7u)*.1f;
                const int cx=int(std::lround(std::cos(turn)*6.5f)),cy=int(std::lround(std::sin(turn)*6.5f));
                if(cx>5 && std::abs(cy)<=1)continue;
                const int h=3+int(mix(k,5,9)%4u);
                for(int dz=0;dz<h;++dz)put(cx,cy,dz,Tone(234,222,192),BlockTree);
                const Tone cap=k%3==0?Tone(204,42,34):k%3==1?Tone(222,130,40):Tone(170,90,170);
                for(int a=-2;a<=2;++a)for(int b=-2;b<=2;++b)if(a*a+b*b<=5)put(cx+a,cy+b,h,(a+b)%3==0?Tone(246,236,206):cap,BlockLeaves);
            }
            put(0,0,0,c.glow,13,1);put(1,1,0,c.glow,13,1);put(0,0,0,Tone(120,220,120),13,2);
        }
        break;
    }
    case Camp: case Wagon: case Pasture: {
        if(s.site==Camp) {
            for(int k=0;k<22;++k) {
                const float turn=float(k)*.2856f;
                const int dx=int(std::lround(std::cos(turn)*7.f)),dy=int(std::lround(std::sin(turn)*7.f));
                if(dx>5 && std::abs(dy)<=2)continue;
                const int h=2+int(mix(k,6,10)%2u);
                for(int dz=0;dz<=h;++dz)put(dx,dy,dz,dz==h?c.dark:c.wood,BlockTree);
            }
            for(int side:{-1,1})for(int dx=-5;dx<=-2;++dx)for(int dz=0;dz<=2;++dz)for(int w=-(2-dz);w<=2-dz;++w)
                put(dx,side*3+w,dz,(dx+dz)%2?c.cloth:Tone(140,120,90),BlockBuilding);
            for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b)if(a||b)put(1+a,b,0,c.stone2,BlockBuilding);
            put(1,0,0,Tone(255,120,40),13);
            put(3,4,0,c.wood,BlockBuilding);put(4,4,0,c.wood,BlockBuilding);put(3,4,1,c.dark,BlockBuilding);
        } else if(s.site==Wagon) {
            for(int dx=-2;dx<=2;++dx)for(int dy=-1;dy<=1;++dy)put(dx,dy,1,c.wood,BlockBuilding);
            for(int dx=-2;dx<=2;++dx){put(dx,-1,2,c.dark,BlockBuilding);put(dx,1,2,c.dark,BlockBuilding);}
            put(-2,-2,0,Tone(60,44,30),BlockBuilding);put(-2,-2,1,Tone(60,44,30),BlockBuilding);
            put(2,-2,0,Tone(60,44,30),BlockBuilding);put(-2,2,0,Tone(60,44,30),BlockBuilding);
            put(3,3,0,Tone(60,44,30),BlockBuilding);put(4,3,0,Tone(60,44,30),BlockBuilding); // the broken wheel
            put(0,0,2,c.cloth,BlockBuilding);put(-1,0,2,c.cloth,BlockBuilding);put(1,0,3,c.cloth,BlockBuilding);
            put(-4,1,0,c.wood,BlockBuilding);put(-4,1,1,c.wood,BlockBuilding);
        } else {
            for(int dy=-6;dy<=6;++dy) {
                if(mix(dy,7,11)%4u==0)continue;
                put(-5,dy,0,c.wood,BlockTree);
                if(dy%3==0)put(-5,dy,1,c.dark,BlockTree);
            }
            for(int a=0;a<2;++a)for(int b=0;b<2;++b)put(2+a,-3+b,0,Tone(214,186,90),BlockBuilding);
            put(1,4,0,Tone(232,228,214),BlockBuilding);put(2,4,0,Tone(232,228,214),BlockBuilding);put(2,5,0,Tone(200,196,184),BlockBuilding);
        }
        break;
    }
    case Nest:
        for(int dx=-5;dx<=5;++dx)for(int dy=-5;dy<=5;++dy) {
            const float d=std::sqrt(float(dx*dx+dy*dy));
            if(d>5.2f)continue;
            if(d<3.6f){put(dx,dy,0,Tone(206,180,96),BlockBuilding);continue;}
            for(int dz=0;dz<=1+int(mix(dx,dy,12)%2u);++dz)put(dx,dy,dz,(dx+dy+dz)%2?c.wood:c.dark,BlockTree);
        }
        put(0,1,1,Tone(236,230,210),BlockBuilding);put(-1,-1,1,Tone(236,230,210),BlockBuilding);break;
    case Shrine:
        for(int dx=-2;dx<=2;++dx)for(int dy=-2;dy<=2;++dy)put(dx,dy,0,c.stone2,BlockBuilding);
        for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)put(dx,dy,1,c.stone,BlockBuilding);
        for(int dz=2;dz<=6;++dz)if(dz!=4)put(0,0,dz,c.stone,BlockBuilding);
        put(0,0,4,c.bad,13,1);put(0,0,7,c.bad,13,1);put(0,0,4,c.good,13,2);put(0,0,7,c.good,13,2);
        for(int k=0;k<4;++k){const int a=k<2?-4:4,b=k%2?-3:3;put(a,b,0,c.bad,13,1);put(a,b,0,Tone(120,210,120),BlockLeaves,2);}
        break;
    case Well:
        for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy) {
            if(!dx && !dy){put(0,0,0,Tone(20,20,26),BlockBuilding,1);put(0,0,0,Tone(60,110,170),BlockBuilding,2);continue;}
            put(dx,dy,0,c.stone,BlockBuilding);put(dx,dy,1,c.stone2,BlockBuilding);
        }
        for(int dz=2;dz<=4;++dz){put(-2,0,dz-2,c.wood,BlockTree);put(2,0,dz-2,c.wood,BlockTree);}
        for(int dx=-2;dx<=2;++dx)put(dx,0,3,c.dark,BlockTree);break;
    case Wreck:
        for(int dx=-5;dx<=5;++dx)for(int dy=-2;dy<=2;++dy) {
            const float e=float(dx*dx)/30.f+float(dy*dy)/5.f;
            if(e>1.f)continue;
            const bool shell=e>.45f;
            for(int dz=0;dz<=(shell?2:0);++dz)put(dx,dy,dz,dz==2?c.dark:Tone(122,88,56),BlockBuilding);
        }
        for(int dz=1;dz<=5;++dz)put(0,0,dz,c.wood,BlockTree);
        for(int dy=-2;dy<=1;++dy)put(1,dy,4,c.wood,BlockTree);
        put(6,2,0,c.wood,BlockBuilding);put(-6,-2,0,c.wood,BlockBuilding);break;
    case Ring:
        for(int k=0;k<8;++k) {
            const float turn=float(k)*.7854f;
            const int dx=int(std::lround(std::cos(turn)*7.f)),dy=int(std::lround(std::sin(turn)*7.f));
            const int h=3+int(mix(k,8,13)%3u);
            for(int dz=0;dz<h;++dz)put(dx,dy,dz,dz%2?c.stone2:c.stone,BlockBuilding);
            if(k%2==0)put(dx,dy,h,Tone(255,150,60),13);
        }
        for(int dx=-1;dx<=1;++dx)put(dx,0,0,c.stone2,BlockBuilding);break;
    case SandPit:
        for(int dx=-7;dx<=7;++dx)for(int dy=-7;dy<=7;++dy) {
            const float d=std::sqrt(float(dx*dx+dy*dy));
            if(d<5.f || d>7.2f || (dx>5 && std::abs(dy)<=1))continue;
            const int h=int(mix(dx,dy,14)%2u);
            for(int dz=0;dz<=h;++dz)put(dx,dy,dz,c.turf,BlockSand);
            if(mix(dx,dy,15)%7u==0)put(dx,dy,h+1,Tone(236,230,214),BlockBuilding);
        }
        put(0,0,0,Tone(110,90,64),BlockSand);break;
    case Bog:
        for(int dx=-6;dx<=6;++dx)for(int dy=-6;dy<=6;++dy) {
            if(dx*dx+dy*dy>36)continue;
            const unsigned k=mix(dx,dy,16);
            if(k%5u==0)put(dx,dy,0,Tone(64,58,42),BlockWet);
            else if(k%11u==1){put(dx,dy,0,Tone(90,130,60),BlockLeaves);put(dx,dy,1,Tone(110,150,70),BlockLeaves);}
        }
        for(int dz=0;dz<=5;++dz)put(-3,2,dz,Tone(76,64,52),BlockTree);
        put(-2,2,4,Tone(76,64,52),BlockTree);put(-4,2,3,Tone(76,64,52),BlockTree);put(-4,3,5,Tone(76,64,52),BlockTree);
        break;
    default: break;
    }
    // Captives wait in a cage of dark bars beside the site; its door (+x) is gone once they can walk free.
    if(s.goal==Captive && s.site==Barrow) {
        // The hollow mound IS the cell. Bars retract when its guard falls.
        for(int y=-1;y<=0;++y)for(int z=0;z<3;++z)
            put(6,y,z,Tone(56,58,62),BlockBuilding,1);
    }
    if(s.goal==Captive) {
        const Tone bar(56,58,62);
        for(int dx=2;dx<=4;++dx)for(int dy=-6;dy<=-4;++dy) {
            const bool edge=dx!=3 || dy!=-5;
            if(edge) for(int dz=0;dz<=2;++dz) {
                const bool corner=(dx!=3) && (dy!=-5);
                if(!corner && dz==1 && (dx+dy)%2==0)continue;
                put(dx,dy,dz,bar,BlockBuilding,s.site==Barrow?3:dx==4 && dy==-5?1:0);
            }
            put(dx,dy,3,Tone(80,60,40),BlockBuilding,s.site==Barrow?3:0);
        }
    }
}
// Snap a ruin's foundation to the actual ground under each occupied column. A severe
// drop, water or a tree retires that column. Match our own lower courses on reload
// so applying or removing the site again produces the original set of blocks.
void supportRuin(World &w,const Site &site,std::vector<Piece> &pieces,const Tone &stone) {
    constexpr int span=13,limit=8;
    const Block footing(stone,BlockBuilding);
    int gaps[span][span];
    for(auto &row:gaps)for(int &gap:row)gap=-2;
    const size_t count=pieces.size();
    for(size_t i=0;i<count;++i) {
        if(pieces[i].variant!=4)continue;
        const int dx=pieces[i].dx,dy=pieces[i].dy,x=site.x+dx,y=site.y+dy;
        int &gap=gaps[dx+6][dy+6];
        if(gap==-2) {
            gap=-1;
            int lastCourse=0;
            Zone *zone=w.zone(x/BlocksPerZone,y/BlocksPerZone);
            if(zone)for(int depth=1;depth<=limit+1;++depth) {
                const Block &b=w.getBlock(x,y,site.z-depth,zone);
                const auto kind=b.blockType();
                if(kind==BlockAir)continue;
                if(kind==footing.blockType() && b.color==footing.color) {
                    if(depth<=limit)lastCourse=depth;
                    continue;
                }
                if(b.isSolid() && kind!=BlockTree && kind!=BlockLeaves && kind!=BlockWet)gap=depth-1;
                break;
            }
            // Remove exposed old courses after a shelf collapses. Stone behind the first
            // ground, water or foreign block was never visible to this foundation scan.
            for(int depth=1;depth<=(std::max)(gap,lastCourse);++depth)
                pieces.push_back({(signed char)dx,(signed char)dy,(signed char)-depth,
                                  (unsigned char)(depth<=gap?0:3),footing});
        }
        pieces[i].variant=gap>=0?0:3;
    }
}
// Camp foundations are scenario pieces, so the same cleanup can remove
// them without deleting natural terrain. Reconstruct from beneath the
// previous courses when a streamed site is restored.
static bool campSoil(int t) {
    return t==BlockGrass || t==BlockGround || t==BlockSand || t==BlockSnow || t==BlockRock;
}
static const Block campFill(Tone(99,78,57),BlockBuilding);
static bool ownFill(const Block &b) {
    return b.blockType()==BlockBuilding && b.color==campFill.color;
}
static void supportCamp(World &w,const Site &s,std::vector<Piece> &pieces) {
    bool seen[17][17]{};
    const size_t count=pieces.size();
    for(size_t i=0;i<count;++i) {
        const int u=pieces[i].dx,v=pieces[i].dy;
        if(std::abs(u)>8 || std::abs(v)>8 || seen[u+8][v+8])continue;
        seen[u+8][v+8]=true;
        const int x=s.x+u,y=s.y+v;
        auto *zone=w.zone(x/256,y/256);
        if(!zone)continue;
        for(int depth=1;depth<=2;++depth) {
            const Block &b=w.getBlock(x,y,s.z-depth,zone);
            if(b.blockType()!=BlockAir && !ownFill(b))break;
            pieces.push_back({(signed char)u,(signed char)v,(signed char)-depth,0,campFill});
        }
    }
}
// Do not tear down a saved site until its entire footprint is loaded.
static bool strandedCamp(World &w,const Site &s) {
    bool gap=false;
    for(int dy=-8;dy<=8;++dy)for(int dx=-8;dx<=8;++dx) {
        const int x=s.x+dx,y=s.y+dy;
        auto *zone=w.zone(x/256,y/256);
        if(!zone)return false;
        bool found=false;
        for(int depth=1;depth<=3;++depth) {
            const auto &b=w.getBlock(x,y,s.z-depth,zone);
            if(b.blockType()==BlockAir || ownFill(b))continue;
            found=campSoil(b.blockType());break;
        }
        if(!found)gap=true;
    }
    return gap;
}
// Where the captive, merchant or spirit stands, relative to the anchor.
void extraSpot(const Scenario &s,int &dx,int &dy) {
    dx=0;dy=0;
    if(s.goal==Captive && s.site==Barrow){dx=1;dy=0;return;}
    if(s.goal==Captive){dx=3;dy=-5;return;}
    switch(s.site){case Barrow: case IceDen: case Adit: dx=-2;break; case Wagon: dx=0;dy=2;break; case Ring: dx=0;dy=2;break; default: dx=1;dy=2;}
}
// Takes the site down (want=nullptr) or brings it to its stage.
bool lay(World &w,const Site &s,const std::vector<Piece> &all,int stage,ServerUpdates &out) {
    bool complete=true;
    const int variant=stage==Resolved?2:stage==Fresh?1:3; // 3: neither variant-1 (door) nor -2 pieces
    for(const auto &piece:all) {
        const int x=s.x+piece.dx,y=s.y+piece.dy,z=s.z+piece.dz;
        auto *zone=w.zone(x/256,y/256);
        if(!zone){complete=false;continue;}
        const bool wanted=variant>=0 && (piece.variant==0 || (piece.variant==1 && variant==1) || (piece.variant==2 && variant==2));
        const Block &now=w.getBlock(x,y,z,zone);
        const bool ours=now.blockType()==piece.block.blockType() && now.color==piece.block.color;
        Block next;
        if(wanted) {
            if(ours)continue;
            // Never over the land: only into air (or the shallow sea, which comes back by itself).
            const bool open=now.blockType()==BlockAir || (now.blockType()==BlockWater && z<=0);
            bool otherOurs=false;
            for(const auto &o:all)if(&o!=&piece && o.dx==piece.dx && o.dy==piece.dy && o.dz==piece.dz &&
                                     now.blockType()==o.block.blockType() && now.color==o.block.color)otherOurs=true;
            if(!open && !otherOurs)continue;
            next=piece.block;
        } else {
            if(!ours)continue;
            // A wanted piece of another variant may share this cell.
            bool shared=false;
            for(const auto &o:all)if(&o!=&piece && o.dx==piece.dx && o.dy==piece.dy && o.dz==piece.dz &&
                                     (o.variant==0 || (o.variant==1 && variant==1) || (o.variant==2 && variant==2)))shared=true;
            if(shared)continue;
            next=Block(Tone(0,0,0),BlockAir);
        }
        w.setBlock(x,y,z,next,zone);
        Zone::CubeChange change;change.position={x,y,z};change.block=w.getBlock(x,y,z,zone);change.day=w.m_day;
        out.blocks.push_back(change);
    }
    return complete;
}
void takeDown(World &w,const Site &s,const std::vector<Piece> &all,ServerUpdates &out,bool &complete) {
    complete=true;
    for(const auto &piece:all) {
        const int x=s.x+piece.dx,y=s.y+piece.dy,z=s.z+piece.dz;
        auto *zone=w.zone(x/256,y/256);
        if(!zone){complete=false;continue;}
        const Block &now=w.getBlock(x,y,z,zone);
        if(now.blockType()!=piece.block.blockType() || now.color!=piece.block.color)continue;
        w.setBlock(x,y,z,Block(Tone(0,0,0),BlockAir),zone);
        Zone::CubeChange change;change.position={x,y,z};change.block=w.getBlock(x,y,z,zone);change.day=w.m_day;
        out.blocks.push_back(change);
    }
}
// 2.2.11: the natural ground, under any tree. Before, the top solid block was taken, so in wooded
// country (where rocklings, beetles and wolves live) a site settled on the canopy: its blocks and its
// creatures stood on the treetops, and a traveler walking the bearing below found nothing (the player: "went
// east and found nothing").
int groundAt(World &w,int x,int y,bool &water) {
    water=false;
    auto *z=x>=0 && y>=0?w.zone(x/256,y/256):nullptr;
    if(!z)return -30000;
    const auto &f=z->m_fields[(y%256)*256+(x%256)];
    for(int i=f.m_size-1;i>=0;--i) {
        const int type=f.m_blocks[i].blockType();
        if(type==BlockWater){water=true;continue;}
        if(type==BlockTree || type==BlockLeaves)continue;
        if(f.m_blocks[i].isSolid())return f.m_baseZ+i;
    }
    return -30000;
}
// Settles the site on open, level, natural ground within 24 blocks of where it was posted.
bool anchor(World &w,const Scenario &sc,const Town &t,const Posting &p,Site &s) {
    if(sc.site==Sewer || sc.site==Alley) {
        // 2.2.17: city work stands where the city laid it: on a cistern's floor or in a lane.
        int fx=0,fy=0,feet=0;
        if(!cityPlace(w,t.x,t.y,sc.site==Sewer,0,fx,fy,&feet,p.nx,p.ny))return false;
        if(sc.site==Alley) {
            bool wet=false;
            const int top=groundAt(w,fx,fy,wet);
            if(top<-1000)return false;
            feet=top+1;
        }
        s.anchored=1;s.x=fx;s.y=fy;s.z=feet;
        return true;
    }
    const bool shore=sc.site==Wreck;
    const int radius=sc.site==Ring || sc.site==Grove || sc.site==SporeRing?8:sc.site==Well || sc.site==Tower?3:sc.site==Shrine?4:7;
    // 2.2.11: rings out to 40 blocks (41 tries), so thick wood or broken ground still finds a clearing.
    const bool encampment=sc.site==Camp || sc.site==Wagon;
    const int attempts=encampment?89:41;
    for(int attempt=0;attempt<attempts;++attempt) {
        const int ring=attempt?1+(attempt-1)/8:0,k=attempt?(attempt-1)%8:0;
        const float turn=float(k*45+ring*20)*.0174533f;
        const int x=p.nx+int(std::lround(std::cos(turn)*ring*8.f)),y=p.ny+int(std::lround(std::sin(turn)*ring*8.f));
        bool water=false;
        const int top=groundAt(w,x,y,water);
        if(top<-1000 || (water && !shore))continue;
        if(shore?(top>3 || top<-3):(top<1))continue;
        const float tx=float(x-t.x),ty=float(y-t.y);
        if(tx*tx+ty*ty<float((t.radius+14)*(t.radius+14)))continue;
        bool good=true;
        for(int a=-radius;a<=radius && good;a+=radius)for(int b=-radius;b<=radius && good;b+=radius) {
            bool wet=false;
            const int g=groundAt(w,x+a,y+b,wet);
            if(g<-1000 || g<top-2 || g>top+1 || (wet && !shore)){good=false;break;}
            auto *zone=w.zone((x+a)/256,(y+b)/256);
            const int type=w.getBlock(x+a,y+b,g,zone).blockType();
            if(type==BlockRoad || type==BlockBuilding){good=false;break;}
            for(int dz=1;dz<=7;++dz) {
                const int over=w.getBlock(x+a,y+b,g+dz,zone).blockType();
                if(over==BlockTree || over==BlockBuilding || over==BlockLeaves){good=false;break;}
            }
        }
        if(!good)continue;
        int base=top;
        if(encampment && !camp_ground::pad(x,y,8,top,[&](int px,int py,int &z) {
            bool wet=false;
            z=groundAt(w,px,py,wet);
            if(wet || z<1)return false;
            auto *zone=w.zone(px/256,py/256);
            const auto &b=w.getBlock(px,py,z,zone);
            if(!campSoil(b.blockType()) || b.isInterior())return false;
            for(int h=1;h<=6;++h)if(w.getBlock(px,py,z+h,zone).blockType()!=BlockAir)return false;
            return true;
        },base))continue;
        s.anchored=1;s.x=x;s.y=y;s.z=base+1;
        return true;
    }
    return false;
}

// ---- actors --------------------------------------------------------------------------------------
long long actorId(int tx,int ty,int period,int slot,int index) {
    const unsigned town=wollay::landHash(0x71u,tx,ty)&0xffffffu;
    return (0x71ll<<56)|(static_cast<long long>(town)<<28)|(static_cast<long long>(period&0xffff)<<12)|
           (static_cast<long long>(slot&15)<<8)|(index&255);
}
int periodOfId(long long id){return int((id>>12)&0xffff);}
int slotOfId(long long id){return int((id>>8)&15);}
int indexOfId(long long id){return int(id&255);}
constexpr int ExtraIndex=16; // actor indices: 0 boss, 1..15 crew, 16.. extras
class Follow final : public Behavior {
public:
    explicit Follow(long long id):guide(id),follow(id){}
    Behavior *clone()override{return new Follow(guide);}
    bool Update(Creature *c,World *w,int elapsed,ServerUpdates *out)override {
        auto *g=w->creatureByID(guide);
        if(!g || g->m_entityData.hp<=0 || !withinReach(c->m_entityData.position,g->m_entityData.position,40.f)) {
            c->clearPath();c->m_entityData.acceleration={0,0,0};return false;
        }
        return follow.Update(c,w,elapsed,out);
    }
    long long guide;
private:
    CompanionBehavior follow;
};
Creature *bring(World &w,long long id,const Foe &f,int tag,int townX,int townY,int level,Point feet,int hostility,bool still) {
    Spawn s;
    s.race=f.race;s.level=(std::max)(1,level);
    s.classType=hostility==HostilityEnemy && usesWeapons(f.race)?((id&1)?ClassRanger:ClassWarrior):ClassNone;
    if(f.race==RaceWizard || f.race==RaceWitch || f.race==RaceLich)s.classType=ClassMage;
    fillAppearance(s.race,s.appearance,nullptr);w.equip(&s,false);
    if(f.race==RaceMole && f.name && std::strstr(f.name,"Rat")) {
        // 2.2.17: a city's rats wear their own model on the mole rig (CityQuarters.inl ratLook).
        s.appearance.headModel=nova::modelSlot("zz-nova-fieldcraft","body-sewer-rat-head.cub",s.appearance.headModel);
        s.appearance.chestModel=nova::modelSlot("zz-nova-fieldcraft","body-sewer-rat-body.cub",s.appearance.chestModel);
        s.appearance.feetModel=nova::modelSlot("zz-nova-fieldcraft","body-sewer-rat-foot.cub",s.appearance.feetModel);
        s.appearance.handsModel=nova::modelSlot("zz-nova-fieldcraft","body-sewer-rat-hand.cub",s.appearance.handsModel);
    }
    auto *c=new Creature(id);c->reset();
    auto &d=c->m_entityData;
    d.race=s.race;d.classType=s.classType;d.appearance=s.appearance;d.equipment=s.equipment;d.multipliers=s.multipliers;
    const float k=f.scale10/10.f;
    d.appearance.size*=k;d.appearance.chestScale*=k;d.appearance.headScale*=k;d.appearance.feetScale*=k;
    d.appearance.handsScale*=k;d.appearance.tailScale*=k;d.appearance.wingScale*=k;d.appearance.shoulderModelScale*=k;
    d.appearance.weaponScale*=k;
    d.appearance.appearanceFlags&=~(1<<AppearanceFlagTinted);
    d.level=s.level;d.hostilityType=static_cast<unsigned char>(hostility);
    d.questZone={townX,townY,tag};
    d.position=feet;d.position[2]+=Fixed(d.appearance.size[2]*.5f);d.origin=d.position;
    d.spawnSlot={int(feet[0])/256,int(feet[1])/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
    if(f.name)strncpy_s(d.name,f.name,_TRUNCATE);
    c->m_despawnDistance=110.f;
    if(hostility==HostilityEnemy && !still) {
        auto *b=new SequentialBehavior();
        b->m_behaviors.push_back(new CombatBehavior(18.f));
        b->m_behaviors.push_back(new LookAtPlayerBehavior());
        b->m_behaviors.push_back(new RandomWalkBehavior());
        c->m_behavior=b;
    } else if(hostility==HostilityFriendlyNpc) {
        // 2.2.17 (the player: the NPC with the cart "just stands still"): the wagon's driver, the bride,
        // the pilgrim at the ring wait working about their place (TendRound.h), glancing at a
        // traveler who comes near, instead of only standing there facing them.
        auto *b=new SequentialBehavior();
        b->m_behaviors.push_back(new LookAtPlayerBehavior());
        b->m_behaviors.push_back(new TendRound(1.3f,9000));
        c->m_behavior=b;
    }
    w.m_creatures[id]=c;
    return c;
}
bool windowOpen(const Scenario &s,int time) {
    const int hour=time/(60*60000);
    if(s.when==Night)return hour>=20 || hour<5;
    if(s.when==Dusk)return hour>=18 || hour<2;
    return true;
}
bool required(const Scenario &s,int index) {
    switch(s.goal) {
    case Slay: case Recover: case Duel: return index==0;
    case Clear: case Cleanse: case Defend: return index<ExtraIndex;
    case Salvage: return index>=ExtraIndex;
    case Captive: case Calm: return index<ExtraIndex;
    default: return false;
    }
}
void particle(ServerUpdates &out,const Point &at,float r,float g,float b,int count,float size,float rise) {
    ServerUpdates::ParticlePacket p;p.type=ParticleGlow;p.position=at;p.color={r,g,b,.8f};p.count=count;p.size=size;
    p.spread=.6f;p.acceleration={0,0,rise};out.particles.push_back(p);
}
void sound(ServerUpdates &out,const Point &at,int id,float pitch,float volume) {
    ServerUpdates::SoundPacket s;s.sound=id;s.position=plasma::Vector<3,float>(at);s.pitch=pitch;s.volume=volume;out.sounds.push_back(s);
}

// ---- passages ------------------------------------------------------------------------------------
void speak(World &w,Creature &p,long long who,int beat,const Posting &post,int townX,int townY,int remaining,ServerUpdates &out) {
    ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Reply+ScenarioLine;e.deepest=who;
    e.position=Point(Fixed(townX),Fixed(townY),Fixed(w.m_day));
    e.layer=Layer;e.discoveries=packWhere(post,townX,townY);e.depth=(std::max)(0,remaining);
    e.anchor=post.reward;e.archiveDone=post.level;e.move=beat;
    out.scarPassages.push_back(e);
}
void reveal(World &w,Creature &p,int x,int y,int kind,ServerUpdates &out) {
    ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Reply+RevealSite;e.deepest=p.m_id;
    e.position=Point(Fixed(x),Fixed(y),Fixed(kind));e.layer=Layer;
    out.scarPassages.push_back(e);
}
Posting postingFromHeld(World &w,const Held &h) {
    Posting p=posting(w,h.townX,h.townY,h.period,h.slot);
    if(p.id!=h.id){p.id=h.id;p.nx=h.siteX;p.ny=h.siteY;}
    p.level=h.level;p.reward=h.reward;p.needed=h.needed;
    return p;
}
// How much of a held job is done, from its site.
int progressOf(World &w,const Held &h) {
    if(h.state==2)return h.needed;
    if(expedition(h.id))return 0;
    const auto *s=scenario(h.id);
    if(!s)return 0;
    const Site &site_=site(w,h.townX,h.townY,h.period,h.slot);
    if(site_.stage==Resolved && site_.resolvedDay>=h.accepted)return h.needed;
    int done=0;
    for(int i=0;i<24;++i)if((site_.dead>>i)&1u)if(required(*s,i))++done;
    return (std::min)(h.needed-1,done);
}
} // namespace scenario_host

using namespace scenario_host;

// ---- board ---------------------------------------------------------------------------------------
// What a paper shows a traveler: their own scenario from this hall and slot, else the posting. False
// leaves the paper to the ordinary desk posting.
bool scenarioNotice(World &w,Creature &p,int x,int y,int n,bool member,const Member &m,ServerUpdates &out) {
    if(!town(w,x,y).desk)return false;
    Ledger ledger;const bool have=readLedger(w,p,ledger);
    const int period=periodOf(w.m_day);
    const Held *mine=nullptr;
    if(have)for(const auto &h:ledger.held)
        if(h.state && h.townX==x && h.townY==y && h.slot==n && (lastDay(h,w.m_day) || progressOf(w,h)>=h.needed))mine=&h;
    Posting post;unsigned state=0;int remaining=0;
    if(mine) {
        post=postingFromHeld(w,*mine);
        state|=NoticeYours;
        const int done=progressOf(w,*mine);
        remaining=mine->needed-done;
        if(done>=mine->needed)state|=NoticeReady;
    } else {
        if(n==2)return false;
        post=posting(w,x,y,period,n);
        if(post.id<0)return false;
        remaining=post.needed;
        if(!expedition(post.id)) {
            const Site &s=site(w,x,y,period,n);
            if(s.stage==Resolved)state|=NoticeDoneToday|64;
        }
        // A posting this traveler already saw through this period.
        const std::string receipt="nova/guild/scenario/receipt/v1/"+std::to_string(x)+"_"+std::to_string(y)+"/"+
            std::to_string(period)+"/"+std::to_string(n)+"/"+traveler::hex(p.m_legacySeal.data());
        BytesIO b;bool found=false;
        // Seen to by this traveler: done; seen to by someone else (resolved, no receipt here): bit 64 too.
        if(w.m_database.readOptional(receipt,b,found) && found)state=(state&~64u)|NoticeDoneToday;
    }
    if(post.hard)state|=NoticeHard;
    if(!member)state|=NoticeUnsigned;
    else if(!(state&NoticeYours) && post.hard && guildRank(m.done)<(post.legend?(std::min)(2,rankCeiling(x,y)):HardRank))state|=NoticeLocked;
    ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Reply+Notice;e.deepest=residentId(x,y,deskRole(n));
    e.position=Point(Fixed(x),Fixed(y),Fixed(periodStart(post.period)));
    e.layer=Layer;e.discoveries=packWhere(post,x,y);e.depth=(std::max)(0,remaining);e.archiveDone=post.level;e.move=0;
    e.anchor=static_cast<long long>(unsigned(post.reward))|(static_cast<long long>(state&255)<<32)|
             (static_cast<long long>((std::max)(0,post.needed)&255)<<40)|(static_cast<long long>(n)<<48);
    out.scarPassages.push_back(e);
    if(mine && expedition(mine->id))reveal(w,p,mine->siteX,mine->siteY,post.siteKind,out);
    return true;
}
// Accept from the card. True when the paper was a scenario (handled, refused or taken).
namespace scenario_host { bool acceptFrom(World &,Creature &,int,int,int,long long,ServerUpdates &); }
bool scenarioAccept(World &w,Creature &p,int x,int y,int n,ServerUpdates &out,long long voice) {
    return acceptFrom(w,p,x,y,n,voice?voice:residentId(x,y,Clerk),out);
}
bool scenarioPosted(World &w,int x,int y,int n) {
    if(!town(w,x,y).desk || n==2)return false;
    return posting(w,x,y,periodOf(w.m_day),n).id>=0;
}
// A desk whose paper carries a scenario offers that work when spoken to (speak again to take it).
bool scenarioDesk(World &w,Creature &p,Creature &desk,int x,int y,int n,ServerUpdates &out) {
    if(!town(w,x,y).desk || n==2)return false;
    Ledger ledger;if(!readLedger(w,p,ledger))return false;
    for(const auto &h:ledger.held)if(h.state && h.townX==x && h.townY==y && h.slot==n && lastDay(h,w.m_day)) {
        speak(w,p,desk.m_id,BWorking,postingFromHeld(w,h),x,y,h.needed-progressOf(w,h),out);return true;
    }
    const Posting post=posting(w,x,y,periodOf(w.m_day),n);
    if(post.id<0)return false;
    if(!confirm(w,p,desk.m_id)){speak(w,p,desk.m_id,BOffer,post,x,y,post.needed,out);return true;}
    return acceptFrom(w,p,x,y,n,desk.m_id,out);
}
static std::string storyParty(const Held &h) {
    return partyKey(true,h.townX,h.townY,h.period,h.slot,h.id);
}
static bool signScenario(World &w,const Creature &leader,const Creature &who,const Held &h,const Ledger &ledger) {
    const auto key=ledgerKey(who);
    if(key.empty() || !acceptTogether(w,storyParty(h),leader,who,[&]{
        return w.m_database.write(key,reinterpret_cast<const char*>(&ledger),sizeof(ledger));
    }))return false;
    ledgers()[key]=ledger;
    return true;
}
static void shareScenario(World &w,Creature &leader,const Held &h,ServerUpdates &out) {
    for(auto &entry:w.m_creatures) {
        auto *peer=entry.second;
        if(!partyPeer(w,leader,peer))continue;
        Ledger ledger;
        if(!readLedger(w,*peer,ledger))continue;
        int slot=-1; bool duplicate=false;
        for(int i=0;i<4;++i) {
            const auto &old=ledger.held[i];
            if(old.state && old.slot==h.slot && old.period==h.period && old.townX==h.townX && old.townY==h.townY)duplicate=true;
            if(!old.state || (!lastDay(old,w.m_day) && progressOf(w,old)<old.needed))slot=i;
        }
        if(duplicate)continue;
        auto post=postingFromHeld(w,h);
        if(slot<0){speak(w,*peer,peer->m_id,BFull,post,h.townX,h.townY,h.needed,out);continue;}
        const auto key="nova/guild/scenario/receipt/v1/"+std::to_string(h.townX)+"_"+std::to_string(h.townY)+"/"+
            std::to_string(h.period)+"/"+std::to_string(h.slot)+"/"+traveler::hex(peer->m_legacySeal.data());
        BytesIO b; bool paid=false;
        if(!w.m_database.readOptional(key,b,paid)||paid)continue;
        ledger.held[slot]=h;
        if(!signScenario(w,leader,*peer,h,ledger))continue;
        peer->m_guildActive=1;
        if(expedition(h.id))reveal(w,*peer,post.nx,post.ny,post.siteKind,out);
        speak(w,*peer,peer->m_id,h.slot==RoyalSlot?BRoyalTaken:BTaken,post,h.townX,h.townY,h.needed,out);
        sendJournal(w,*peer,out);
    }
}
bool scenario_host::acceptFrom(World &w,Creature &p,int x,int y,int n,long long clerk,ServerUpdates &out) {
    if(!town(w,x,y).desk || n==2)return false;
    Ledger ledger;if(!readLedger(w,p,ledger))return true;
    const int period=periodOf(w.m_day);
    for(const auto &h:ledger.held)if(h.state && h.townX==x && h.townY==y && h.slot==n && lastDay(h,w.m_day)) {
        speak(w,p,clerk,BWorking,postingFromHeld(w,h),x,y,h.needed-progressOf(w,h),out);return true;
    }
    const Posting post=posting(w,x,y,period,n);
    if(post.id<0)return false;
    Member m;bool member=false;
    if(!readMember(w,p,m,member))return true;
    if(!member){Job none;none.x=x;none.y=y;none.day=w.m_day;say(w,p,clerk,NotMember,none,out);return true;}
    if(post.hard && guildRank(m.done)<(post.legend?(std::min)(2,rankCeiling(x,y)):HardRank)){speak(w,p,clerk,BRankLow,post,x,y,post.needed,out);return true;}
    Site *s=expedition(post.id)?nullptr:&site(w,x,y,period,n);
    if(s && s->stage==Resolved){speak(w,p,clerk,BOthers,post,x,y,0,out);return true;}
    const std::string receipt="nova/guild/scenario/receipt/v1/"+std::to_string(x)+"_"+std::to_string(y)+"/"+
        std::to_string(period)+"/"+std::to_string(n)+"/"+traveler::hex(p.m_legacySeal.data());
    BytesIO b;bool found=false;
    if(!w.m_database.readOptional(receipt,b,found))return true;
    if(found){speak(w,p,clerk,BAlready,post,x,y,0,out);return true;}
    int free=-1;
    for(int i=0;i<4;++i)
        if(!ledger.held[i].state || (!lastDay(ledger.held[i],w.m_day) && progressOf(w,ledger.held[i])<ledger.held[i].needed)){free=i;break;}
    if(free<0){speak(w,p,clerk,BFull,post,x,y,post.needed,out);return true;}
    Held h;h.townX=x;h.townY=y;h.period=period;h.slot=n;h.id=post.id;h.accepted=w.m_day;h.state=1;
    h.level=post.level;h.reward=post.reward;h.needed=post.needed;h.siteX=post.nx;h.siteY=post.ny;
    ledger.held[free]=h;
    if(!signScenario(w,p,p,h,ledger))return true;
    shareScenario(w,p,h,out);
    if(s && !s->taken){s->taken=1;saveSite(w,x,y,period,n,*s);}
    speak(w,p,clerk,BTaken,post,x,y,post.needed,out);
    if(expedition(post.id))reveal(w,p,post.nx,post.ny,post.siteKind,out);
    p.m_guildActive=1;
    ServerUpdates::SoundPacket pin;pin.sound=SoundPickup;pin.position=plasma::Vector<3,float>(p.m_entityData.position);
    pin.pitch=.72f;pin.volume=.30f;out.sounds.push_back(pin);
    return true;
}
// The clerk pays finished scenario work at this hall. True when something was paid.
bool scenarioPayout(World &w,Creature &p,Creature &clerk,int x,int y,Member &m,ServerUpdates &out,bool royal) {
    Ledger ledger;if(!readLedger(w,p,ledger))return false;
    bool changed=false;
    for(auto &h:ledger.held) {
        if(!h.state)continue;
        if(!lastDay(h,w.m_day) && progressOf(w,h)<h.needed){h=Held{};changed=true;continue;} // expired, unpaid
        if((h.slot==RoyalSlot)!=royal)continue;   // patch 731: a royal charge is paid at the throne, by the one who gave it
        if(h.townX!=x || h.townY!=y || progressOf(w,h)<h.needed)continue;
        const Held done=h;h=Held{};
        const int scenarioIndex=done.id;
        const bool first=!expedition(scenarioIndex) && scenarioIndex>=0 && scenarioIndex<256 &&
                         !((ledger.claimed[scenarioIndex>>5]>>(scenarioIndex&31))&1u);
        if(first)ledger.claimed[scenarioIndex>>5]|=1u<<(scenarioIndex&31);
        Book b;if(!read(w,p,b))return false;
        TurnIn group;
        if(!group.prepare(w,p,storyParty(done)))return false;
        const auto prefix="nova/guild/scenario/receipt/v1/"+std::to_string(x)+"_"+std::to_string(y)+"/"+
                          std::to_string(done.period)+"/"+std::to_string(done.slot)+"/";
        auto close=[&] {
            auto store=[&](const party::Id &id,const Ledger &copy) {
                const auto key=traveler::key("nova/guild/scenario/v1/",id.data());
                const char one=1;
                return !key.empty() && w.m_database.write(key,reinterpret_cast<const char*>(&copy),sizeof(copy)) &&
                       w.m_database.write(prefix+traveler::hex(id.data()),&one,1);
            };
            if(!store(p.m_legacySeal,ledger))return false;
            for(const auto &id:group.peers) {
                Ledger copy;
                if(!loadCopy(w,traveler::key("nova/guild/scenario/v1/",id.data()),copy))return false;
                bool matched=false;
                for(auto &entry:copy.held) {
                    if(!entry.state || entry.townX!=x || entry.townY!=y || entry.id!=done.id ||
                       entry.period!=done.period || entry.slot!=done.slot)continue;
                    entry=Held{};
                    matched=true;
                }
                if(!matched)continue;
                if(!expedition(scenarioIndex) && scenarioIndex>=0 && scenarioIndex<256)
                    copy.claimed[scenarioIndex>>5]|=1u<<(scenarioIndex&31);
                if(!store(id,copy))return false;
            }
            return true;
        };
        Job j;j.x=x;j.y=y;j.day=w.m_day;j.reward=done.reward;j.floor=-1;j.needed=1;j.progress=1;
        const auto *sc=scenario(scenarioIndex);
        j.kind=(sc && (sc->goal==Slay || sc->goal==Clear || sc->goal==Defend || sc->goal==Duel))?Cull:Supply;
        const int result=pay(w,p,b,j,out,close);
        if(!result)return false;
        // Publish to clients only after the personal books, receipts and town
        // reward committed together. A second request sees empty slots.
        ledgers()[ledgerKey(p)]=ledger;
        for(const auto &id:group.peers)ledgers().erase(traveler::key("nova/guild/scenario/v1/",id.data()));
        group.publish(w,out);
        speak(w,p,clerk.m_id,royal?BRoyalPaid:BPaid,postingFromHeld(w,done),x,y,0,out);
        if(result && result!=Paid && !royal)say(w,p,clerk.m_id,result,j,out);
        if(first && sc) {
            std::set<Zone*> zones;
            w.dropReservedItem(award(scenarioIndex,done.level,p.m_entityData.classType),p.m_entityData.position,0.f,1.f,&zones,&p);
            for(auto *z:zones){z->m_modified=true;out.items.emplace_back(*z);}
        }
        if(m.joined<0)return true; // Shared work pays guests without enrolling them.
        const int before=guildRank(m.done);
        m.done=credited(m.done,royal?2:1,rankCeiling(x,y));writeMember(w,p,m); // patch 725: a hall raises only as far as its ceiling
        if(royal)return true;   // the roll is the clerk's to read out, not the crown's
        if(guildRank(m.done)>before || atCeiling(m.done,rankCeiling(x,y))){Job rank;rank.x=x;rank.y=y;rank.day=w.m_day;rank.kind=1+guildRank(m.done);rank.subject=m.done;say(w,p,clerk.m_id,guildRank(m.done)>before?RankUp:RankCeiling,rank,out);}
        return true;
    }
    if(changed)writeLedger(w,p,ledger);
    return false;
}

// ---- the world -----------------------------------------------------------------------------------
namespace scenario_host {
void resolve(World &w,int tx,int ty,const Posting &post,Site &s,const Point &at,ServerUpdates &out) {
    s.stage=Resolved;s.resolvedDay=w.m_day;
    saveSite(w,tx,ty,post.period,post.slot,s);
    particle(out,at+Point(0,0,1),1.f,.85f,.4f,22,.2f,.9f);
    sound(out,at,SoundMagic02,1.1f,.45f);
}
void tendSite(World &w,const Town &t,int period,int slot,const std::list<Creature *> &players,ServerUpdates &out,unsigned beat) {
    const Posting post=posting(w,t.x,t.y,period,slot);
    const Scenario *sc=scenario(post.id);
    if(!sc)return;
    Site &s=site(w,t.x,t.y,period,slot);
    if(s.id<0)s.id=post.id;
    if(s.id!=post.id)return; // a posting from an older table: leave it
    float nearest=1e9f;Creature *close=nullptr;
    const int cx=s.anchored?s.x:post.nx,cy=s.anchored?s.y:post.ny;
    for(auto *p:players) {
        const float dx=float(int(p->m_entityData.position[0])-cx),dy=float(int(p->m_entityData.position[1])-cy);
        const float d=std::sqrt(dx*dx+dy*dy);
        if(d<nearest){nearest=d;close=p;}
    }
    const bool alive=live(s,period,w.m_day,slot!=RoyalSlot || s.taken);   // patch 731: a royal charge's site waits for its taker
    const bool encampment=sc->site==Camp || sc->site==Wagon;
    std::vector<Piece> pieces;
    auto shape=[&] {
        build(*sc,t,unsigned(s.x*31+s.y),pieces);
        if(encampment)supportCamp(w,s,pieces);
        if(sc->site==Ruin)supportRuin(w,s,pieces,Tone(91,88,82));
    };
    // The escort leaves the site's streaming radius well before arriving in town.
    // Keep checking the travelling actor without rebuilding the distant hut.
    const bool away=nearest>240.f;
    if(alive && away && s.stage!=Following)return;
    if(alive && s.stage==Following) {
        auto *escort=w.creatureByID(actorId(t.x,t.y,period,slot,ExtraIndex));
        if(!escort && !s.cz && away)return;
        const int ex=escort?int(escort->m_entityData.position[0]):s.cz?s.cx:cx;
        const int ey=escort?int(escort->m_entityData.position[1]):s.cz?s.cy:cy;
        nearest=1e9f;
        for(auto *p:players) {
            const float d=std::hypot(float(int(p->m_entityData.position[0])-ex),float(int(p->m_entityData.position[1])-ey));
            if(d<nearest){nearest=d;close=p;}
        }
        if(nearest>118.f)return;
    }
    if((!alive || !away) && s.anchored && (alive || (s.laid && !s.cleaned && nearest<200.f)))shape();
    if(!alive) {
        for(int i=0;i<ExtraIndex+8;++i)if(auto *c=w.creatureByID(actorId(t.x,t.y,period,slot,i)))c->m_despawnDistance=1.f;
        if(s.laid && !s.cleaned && nearest<200.f) {
            bool complete=false;takeDown(w,s,pieces,out,complete);
            if(complete){s.cleaned=1;saveSite(w,t.x,t.y,period,slot,s);noteLaid(w,t.x,t.y,period,slot,false);}
        }
        return;
    }
    // 2.2.11: a site that 2.2.9 or 2.2.10 settled on a treetop (its foot on leaves or a trunk) or under
    // the world is taken down and settles again on the ground.
    if(s.anchored && beat%2==0 && s.stage!=Following) {
        auto *zone=s.x>=0 && s.y>=0?w.zone(s.x/256,s.y/256):nullptr;
        const int under=zone && s.z>-1000?w.getBlock(s.x,s.y,s.z-1,zone).blockType():int(BlockAir);
        if(s.z<-1000 || under==BlockLeaves || under==BlockTree ||
           (encampment && !away && (!s.laid || beat%40==0) && strandedCamp(w,s))) {
            bool complete=true;
            const bool wasLaid=s.laid!=0;
            if(wasLaid && s.z>-1000)takeDown(w,s,pieces,out,complete);
            if(complete) {
                for(int i=0;i<ExtraIndex+8;++i)if(auto *c=w.creatureByID(actorId(t.x,t.y,period,slot,i)))c->m_despawnDistance=1.f;
                s.anchored=0;s.laid=0;s.shape=-1;s.tries=0;s.x=s.y=s.z=0;
                saveSite(w,t.x,t.y,period,slot,s);
                if(wasLaid)noteLaid(w,t.x,t.y,period,slot,false);
            }
            return;
        }
    }
    if(!s.anchored) {
        // 2.2.11: tried every second (was every five). A try only counts once the posted place's zone is
        // loaded here: before, twelve tries against an unloaded zone settled the site at z -29999 for
        // good, under the world, where nobody could ever find it.
        if(beat%2)return;
        bool wet=false;
        const int ground=groundAt(w,post.nx,post.ny,wet);
        if(ground<-1000)return;
        if(!anchor(w,*sc,t,post,s)) {
            if(encampment)return; // retry when surrounding zones stream in, never force a cliff placement
            if(++s.tries>=12){s.anchored=1;s.x=post.nx;s.y=post.ny;s.z=ground+1;}
            if(!s.anchored)return;
        }
        saveSite(w,t.x,t.y,period,slot,s);
        shape();
    }
    // The blocks: brought to the site's stage on arrival and then every 20 s (late zones, mended cuts).
    if(!away && (!s.laid || beat%40==0 || s.shape!=s.stage)) {
        const bool complete=lay(w,s,pieces,s.stage,out);
        if(!s.laid){s.laid=1;noteLaid(w,t.x,t.y,period,slot,true);saveSite(w,t.x,t.y,period,slot,s);}
        if(complete)s.shape=s.stage;
    }
    const Point base(Fixed(s.x)+.5f,Fixed(s.y)+.5f,Fixed(s.z));
    // Ambient: smoke over a camp fire, the shrine's glow, a spirit's light.
    if(!away && nearest<90.f && beat%3==0) {
        if(sc->site==Camp)particle(out,base+Point(1,0,2),.36f,.34f,.33f,2,.5f,1.6f);
        if(sc->site==Shrine || sc->goal==Cleanse) {
            if(s.stage==Resolved)particle(out,base+Point(0,0,7),.45f,.8f,1.f,1,.14f,.4f);
            else particle(out,base+Point(0,0,7),.65f,.25f,.85f,2,.16f,.5f);
        }
    }
    if(s.stage==Resolved) {
        for(int i=0;i<ExtraIndex+8;++i)if(auto *c=w.creatureByID(actorId(t.x,t.y,period,slot,i)))
            if(c->m_entityData.hostilityType!=HostilityFriendlyNpc || c->m_guildActive!=77)c->m_despawnDistance=1.f;
        return;
    }
    const int level=post.level;
    const bool open=windowOpen(*sc,w.m_time);
    // Raise what is missing while a traveler is near enough to see it (one actor per half second).
    bool raised=false;
    auto want=[&](int index,const Foe &f,int role,int foeIndex,Point at,int hostility,bool still) -> Creature* {
        const long long id=actorId(t.x,t.y,period,slot,index);
        if(auto *c=w.creatureByID(id))return c;
        // 2.2.11: raised within 118 blocks, inside the sweep's 130 (despawn 110 + 20), so a creature
        // is never raised only to be swept away again the next step.
        if((away && index<ExtraIndex) || raised || (s.dead>>index)&1u || nearest>118.f)return nullptr;
        if(hostility==HostilityEnemy && !open)return nullptr;
        raised=true;
        // Stand on whatever is there: a creature is never raised inside the site's own walls.
        for(int lift=0;lift<6;++lift) {
            auto *zone=w.zone(int(at[0])/256,int(at[1])/256);
            if(!zone || !w.getBlock(int(at[0]),int(at[1]),int(at[2]),zone).isSolid())break;
            at[2]+=Fixed(1);
        }
        auto *c=bring(w,id,f,tagFor(post.id,role,foeIndex),t.x,t.y,level+f.level,at,hostility,still);
        if(role==Boss) {
            c->m_entityData.multipliers.hp*=sc->tier>=Rare?1.65f:1.25f;
            c->m_entityData.multipliers.damage*=sc->tier>=Legend?1.35f:1.15f;
            c->m_entityData.rarity=static_cast<unsigned char>(sc->tier>=Legend?4:sc->tier+1);
            if(sc->skill)c->m_specialSkills.push_back(sc->skill);
            c->m_entityData.hp=c->maxHP();
        }
        return c;
    };
    auto ring=[&](int i,int count,float r) {
        const float turn=float(i)*6.2832f/float((std::max)(1,count))+float(s.x%7)*.3f;
        Point at=base;at[0]+=Fixed(std::cos(turn)*r);at[1]+=Fixed(std::sin(turn)*r);
        bool wet=false;const int g=groundAt(w,int(at[0]),int(at[1]),wet);
        if(g>-1000 && std::abs(g+1-s.z)<=4)at[2]=Fixed(g+1);
        return at;
    };
    int edx=0,edy=0;extraSpot(*sc,edx,edy);
    const Point extraAt=base+Point(Fixed(edx),Fixed(edy),Fixed(0));
    const bool hidden=sc->site==Barrow || sc->site==IceDen || sc->site==Adit || sc->site==Crypt || sc->site==Tower;
    // The boss, inside the lair when it has one.
    if(sc->boss.count) {
        const int bx=sc->site==Tower?0:sc->site==Crypt?1:sc->site==Adit?-1:hidden?-2:1;
        Point at=base+Point(Fixed(bx),Fixed(hidden?0:-1),Fixed(0));
        if(sc->goal==Captive && sc->site==Barrow) {
            // The fight takes place outside the locked entrance. Never
            // put the only key holder on the far side of their own bars.
            at=base+Point(10,0,0);
            for(int offset:{0,3,-3,5,-5}) {
                bool wet=false;
                const int h=groundAt(w,s.x+10,s.y+offset,wet);
                if(wet || h<-1000 || std::abs(h+1-s.z)>5)continue;
                at=Point(Fixed(s.x+10)+.5f,Fixed(s.y+offset)+.5f,Fixed(h+1));
                break;
            }
        }
        const bool challenger=sc->goal==Duel;
        auto *boss=want(0,sc->boss,Boss,0,at,challenger && s.stage==Fresh?HostilityFriendlyNpc:HostilityEnemy,false);
        if(boss && beat%3==0 && nearest<80.f) {
            float r=1,g=1,b=1;
            if(tint(boss->m_entityData.questZone[2],r,g,b))
                particle(out,boss->m_entityData.position+Point(0,0,Fixed(boss->m_entityData.appearance.size[2]*.3f)),r,g,b,1,.14f,.4f);
        }
    }
    // The crew: ambushers only once an escort is under way; the rest about the site.
    const bool ambush=sc->goal==Escort;
    if(!ambush || s.stage==Following) {
        Point centre=base;
        if(ambush) if(auto *m=w.creatureByID(actorId(t.x,t.y,period,slot,ExtraIndex)))centre=m->m_entityData.position;
        for(int i=0;i<sc->crew.count && i<15;++i) {
            Point at=ambush?centre+Point(Fixed(std::cos(i*1.9f)*11.f),Fixed(std::sin(i*1.9f)*11.f),Fixed(0)):ring(i,sc->crew.count,
                sc->site==Tower?.8f:sc->site==Crypt?1.2f:sc->site==Adit?2.f:hidden?2.6f:sc->goal==Clear?6.f:4.5f);
            if(ambush){bool wet=false;const int g=groundAt(w,int(at[0]),int(at[1]),wet);if(g<-1000 || wet)continue;at[2]=Fixed(g+1);}
            want(1+i,sc->crew,Crew,i,at,HostilityEnemy,false);
        }
    }
    // The captive, merchant, lost one, spirit or the things to break.
    for(int i=0;i<sc->extra.count && i<8;++i) {
        const bool things=sc->goal==Salvage;
        Point at=things?ring(i,sc->extra.count,3.f):extraAt;
        if(!things && s.stage==Following && s.cz)at=Point(Fixed(s.cx)+.5f,Fixed(s.cy)+.5f,Fixed(s.cz));
        auto *c=want(ExtraIndex+i,sc->extra,Extra,i,at,things?HostilityAttackableObject:HostilityFriendlyNpc,true);
        if(!c || things)continue;
        if(sc->goal==Captive && (s.stage==Fresh || s.stage==Unlocked)) {
            auto &e=c->m_entityData;
            e.position=at+Point(0,0,Fixed(e.appearance.size[2]*.5f));
            e.velocity={0,0,0};e.acceleration={0,0,0};c->clearPath();
            if(!dynamic_cast<LookAtPlayerBehavior*>(c->m_behavior)){
                delete c->m_behavior;c->m_behavior=new LookAtPlayerBehavior();
            }
        }
        if(!sc->extra.name && c->m_entityData.name[0]==0){Spawn named;localName(named,t.x,t.y,13,w.m_generationSeed+post.id);strncpy_s(c->m_entityData.name,named.name,_TRUNCATE);}
        c->m_entityData.multipliers.hp=(std::max)(c->m_entityData.multipliers.hp,8.f);
        if(c->m_entityData.hp<c->maxHP()*.5f)c->m_entityData.hp=c->maxHP();
        if(sc->goal==Calm && beat%2==0)particle(out,c->m_entityData.position+Point(0,0,1),.6f,.85f,1.f,2,.14f,.5f);
        // Escorted home: within the town's houses the walk is over.
        if(s.stage==Following) {
            const auto &q=c->m_entityData.position;
            if(!c->m_entityData.ownerId || !w.creatureByID(c->m_entityData.ownerId)) {
                for(auto *p:players) {
                    if(!withinReach(q,p->m_entityData.position,36.f))continue;
                    Ledger ledger;
                    if(!readLedger(w,*p,ledger))continue;
                    for(const auto &h:ledger.held)if(h.state && h.townX==t.x && h.townY==t.y &&
                        h.slot==slot && h.period==period && h.id==post.id) {
                        c->m_entityData.ownerId=p->m_id;
                        delete c->m_behavior;c->m_behavior=new Follow(p->m_id);c->clearPath();
                        break;
                    }
                    if(c->m_entityData.ownerId && w.creatureByID(c->m_entityData.ownerId))break;
                }
            }
            if(beat%6==0){s.cx=int(q[0]);s.cy=int(q[1]);s.cz=int(q[2]-Fixed(c->m_entityData.appearance.size[2]*.5f));}
            const float hx=float(int(q[0])-t.x),hy=float(int(q[1])-t.y);
            if(hx*hx+hy*hy<float(t.radius*t.radius)*.55f) {
                resolve(w,t.x,t.y,post,s,q,out);
                c->clearPath();delete c->m_behavior;
                c->m_behavior=new LookAtPlayerBehavior();
                c->m_entityData.velocity={0,0,0};c->m_entityData.acceleration={0,0,0};
                c->m_guildActive=77;c->m_despawnDistance=32.f;
                auto *guide=w.creatureByID(c->m_entityData.ownerId);
                if(!guide)guide=close;
                if(guide)speak(w,*guide,c->m_id,BHome,post,t.x,t.y,0,out);
                for(auto *p:players)if(p && p->m_legacySeal!=traveler::Seal{})sendJournal(w,*p,out);
                c->m_entityData.ownerId=0;
                return;
            }
            if(beat%20==0)saveSite(w,t.x,t.y,period,slot,s);
        }
    }
    // The objective.
    unsigned requiredMask=0;
    if(sc->boss.count)requiredMask|=required(*sc,0)?1u:0u;
    for(int i=0;i<sc->crew.count && i<15;++i)if(required(*sc,1+i))requiredMask|=1u<<(1+i);
    for(int i=0;i<sc->extra.count && i<8;++i)if(required(*sc,ExtraIndex+i))requiredMask|=1u<<(ExtraIndex+i);
    const bool cleared=requiredMask && (s.dead&requiredMask)==requiredMask;
    switch(sc->goal) {
    case Captive: case Calm:
        if(cleared && s.stage==Fresh){s.stage=Unlocked;saveSite(w,t.x,t.y,period,slot,s);sound(out,extraAt,SoundPickup,.6f,.4f);}
        break;
    case Escort: case Lost: break;
    default:
        if(cleared)resolve(w,t.x,t.y,post,s,base,out);
    }
}

// ---- patch 731: the crown's charges ----------------------------------------------------------------
std::string receiptKey(int x,int y,int period,int slot,const Creature &p) {
    return "nova/guild/scenario/receipt/v1/"+std::to_string(x)+"_"+std::to_string(y)+"/"+
        std::to_string(period)+"/"+std::to_string(slot)+"/"+traveler::hex(p.m_legacySeal.data());
}
std::string summonsKey(int x,int y,int period,const Creature &p) {
    return "nova/guild/royal/summons/v1/"+std::to_string(x)+"_"+std::to_string(y)+"/"+std::to_string(period)+"/"+
        traveler::hex(p.m_legacySeal.data());
}
// Why the crown has nothing for this traveler now, or 0 where the period's charge is theirs to take.
enum RoyalBar { RoyalOpen=0, RoyalNone, RoyalUnproven, RoyalHeld, RoyalServed };
int royalBar(World &w,Creature &p,const Town &t,int period,Posting &post) {
    post=posting(w,t.x,t.y,period,RoyalSlot);
    if(!(t.setting&Seat) || post.id<0)return RoyalNone;
    Member m;bool member=false;
    if(!readMember(w,p,m,member) || !member || guildRank(m.done)<RoyalRank)return RoyalUnproven;
    Ledger ledger;if(!readLedger(w,p,ledger))return RoyalNone;
    for(const auto &h:ledger.held)if(h.state && h.slot==RoyalSlot && h.townX==t.x && h.townY==t.y && lastDay(h,w.m_day))return RoyalHeld;
    if(site(w,t.x,t.y,period,RoyalSlot).stage==Resolved)return RoyalServed;
    BytesIO b;bool found=false;
    if(!w.m_database.readOptional(receiptKey(t.x,t.y,period,RoyalSlot,p),b,found))return RoyalNone;
    return found?RoyalServed:RoyalOpen;
}
// The royal messenger: once a period, a member the crown would trust is found inside the walls by a runner in
// the royal colours, who keeps at their heels until he has said his piece and then waits to be dismissed.
void herald(World &w,const Town &t,int period,const std::list<Creature *> &players,ServerUpdates &out,unsigned beat) {
    if(beat%4)return;
    const long long id=actorId(t.x,t.y,period,RoyalSlot,HeraldIndex);
    static std::map<long long,long long> sought;   // the messenger, and whom he was sent for
    if(sought.size()>64)sought.clear();
    if(Creature *m=w.creatureByID(id)) {
        auto it=sought.find(id);
        Creature *p=it==sought.end()?nullptr:w.creatureByID(it->second);
        if(!p || p->m_entityData.hp<=0 || !withinReach(m->m_entityData.position,p->m_entityData.position,70.f)) {
            m->m_despawnDistance=1.f;sought.erase(id);return;
        }
        if(m->m_guildActive!=78 && withinReach(m->m_entityData.position,p->m_entityData.position,5.f)) {
            Posting post;
            if(royalBar(w,*p,t,period,post)==RoyalOpen) {
                speak(w,*p,id,BSummons,post,t.x,t.y,0,out);
                const char one=1;w.m_database.write(summonsKey(t.x,t.y,period,*p),&one,1);
                sound(out,m->m_entityData.position,SoundPickup,.9f,.35f);
            }
            m->m_guildActive=78;m->clearPath();
            delete m->m_behavior;m->m_behavior=new LookAtPlayerBehavior();
            m->m_despawnDistance=34.f;
        }
        return;
    }
    if(beat%20)return;
    for(auto *p:players) {
        if(!p || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer || p->m_legacySeal==traveler::Seal{})continue;
        const auto &q=p->m_entityData.position;
        const float dx=float(int(q[0])-t.x),dy=float(int(q[1])-t.y),d=std::sqrt(dx*dx+dy*dy);
        if(d<150.f || d>float(t.radius)-80.f)continue;   // in the streets: not at the citadel, not outside the walls
        Posting post;
        if(royalBar(w,*p,t,period,post)!=RoyalOpen)continue;
        BytesIO b;bool told=false;
        if(!w.m_database.readOptional(summonsKey(t.x,t.y,period,*p),b,told) || told)continue;
        // He comes up the street from the citadel's side, on ground level with the traveler's own.
        const int feetZ=int(q[2]-Fixed(p->m_entityData.appearance.size[2]*.5f));
        const float home=std::atan2(-dy,-dx);
        for(int k=0;k<8;++k) {
            const float turn=home+float((k+1)/2)*(k%2?.7f:-.7f);
            const int sx=int(q[0])+int(std::lround(std::cos(turn)*14.f)),sy=int(q[1])+int(std::lround(std::sin(turn)*14.f));
            bool wet=false;const int g=groundAt(w,sx,sy,wet);
            if(g<-1000 || wet || std::abs(g+1-feetZ)>2)continue;
            static const Foe runner{short(RaceHumanMale),"Royal Messenger",1,0,10,255,255,255};
            Creature *c=bring(w,id,runner,tagFor(post.id,Herald,0),t.x,t.y,t.level,Point(Fixed(sx)+.5f,Fixed(sy)+.5f,Fixed(g+1)),HostilityFriendlyNpc,true);
            if(!c)break;
            // The crown's livery: a gold-trimmed coat, and nothing in his hands but the message.
            auto &e=c->m_entityData;
            e.equipment.weaponRight=e.equipment.weaponLeft=Item();
            e.equipment.chest=Item();e.equipment.chest.category=ItemCategoryChest;e.equipment.chest.material=ItemMaterialSilk;e.equipment.chest.level=short(t.level);
            e.equipment.shoulder=Item();e.equipment.shoulder.category=ItemCategoryShoulder;e.equipment.shoulder.material=ItemMaterialGold;e.equipment.shoulder.level=short(t.level);
            e.multipliers.hp=(std::max)(e.multipliers.hp,8.f);e.hp=c->maxHP();
            delete c->m_behavior;c->m_behavior=new Follow(p->m_id);
            c->m_despawnDistance=90.f;
            sought[id]=p->m_id;
            return;
        }
    }
}
} // namespace scenario_host

// Patch 731: an audience. Whoever speaks to the king or queen of a grand capital hears what the crown has for
// them: its charge for a proven member (taken on the traveler's own "Accept", MenuRoyal), how their charge
// stands, its pay when it is done, or a ruler's ordinary welcome. Always answers on a hosting world.
bool royalAudience(World &w,Creature &p,Creature &monarch,ServerUpdates &out,bool agreed) {
    if(w.m_client || p.m_entityData.hostilityType!=HostilityPlayer || p.m_entityData.hp<=0)return false;
    Posting post;
    const auto &q=monarch.m_entityData.position;
    int x=int(q[0]),y=int(q[1]);
    const Town *t=nullptr;
    if(w.m_livingGeography && w.m_database.isOpen() && !(p.m_legacySeal==traveler::Seal{}))
        for(int i=-1;i<=1 && !t;++i)for(int j=-1;j<=1 && !t;++j) {
            auto *r=w.getRecord(int(q[0])/2048+i,int(q[1])/2048+j);
            if(!r || r->kind!=Region::Record::SceneryCity)continue;
            const Town &c=town(w,int(r->center[0]),int(r->center[1]));
            const float dx=float(int(q[0])-c.x),dy=float(int(q[1])-c.y);
            if((c.setting&Seat) && dx*dx+dy*dy<float(c.radius)*float(c.radius))t=&c;
        }
    if(!t){speak(w,p,monarch.m_id,BRoyalIdle,post,x,y,0,out);return true;}
    x=t->x;y=t->y;
    const int period=periodOf(w.m_day);
    Member m;bool member=false;
    const bool readable=readMember(w,p,m,member);const bool roll=readable && member;
    Ledger ledger;
    if(!readLedger(w,p,ledger)){speak(w,p,monarch.m_id,BRoyalIdle,post,x,y,0,out);return true;}
    for(const auto &h:ledger.held) {
        if(!h.state || h.slot!=RoyalSlot || h.townX!=x || h.townY!=y)continue;
        const int done=progressOf(w,h);
        if(done>=h.needed) {
            if(readable && scenarioPayout(w,p,monarch,x,y,m,out,true)) {
                sound(out,monarch.m_entityData.position,SoundLevelUp2,1.f,.4f);
                return true;
            }
        } else if(lastDay(h,w.m_day)) {
            speak(w,p,monarch.m_id,BRoyalWorking,postingFromHeld(w,h),x,y,h.needed-done,out);return true;
        }
    }
    const int bar=royalBar(w,p,*t,period,post);
    if(bar==RoyalUnproven && post.id>=0){speak(w,p,monarch.m_id,BRoyalRank,post,x,y,0,out);return true;}
    if(bar!=RoyalOpen){Posting none;speak(w,p,monarch.m_id,BRoyalIdle,none,x,y,bar==RoyalServed?1:0,out);return true;}
    if(!agreed){speak(w,p,monarch.m_id,BRoyalOffer,post,x,y,post.needed,out);return true;}
    int free=-1;
    for(int i=0;i<4;++i)
        if(!ledger.held[i].state || (!lastDay(ledger.held[i],w.m_day) && progressOf(w,ledger.held[i])<ledger.held[i].needed)){free=i;break;}
    if(free<0){speak(w,p,monarch.m_id,BRoyalFull,post,x,y,post.needed,out);return true;}
    Held h;h.townX=x;h.townY=y;h.period=period;h.slot=RoyalSlot;h.id=post.id;h.accepted=w.m_day;h.state=1;
    h.level=post.level;h.reward=post.reward;h.needed=post.needed;h.siteX=post.nx;h.siteY=post.ny;
    ledger.held[free]=h;
    if(!signScenario(w,p,p,h,ledger))return true;
    shareScenario(w,p,h,out);
    Site &s=site(w,x,y,period,RoyalSlot);
    if(!s.taken){s.taken=1;saveSite(w,x,y,period,RoyalSlot,s);}
    const char one=1;w.m_database.write(summonsKey(x,y,period,p),&one,1);   // nobody is sent after one who came unasked
    speak(w,p,monarch.m_id,BRoyalTaken,post,x,y,post.needed,out);
    p.m_guildActive=1;
    sound(out,p.m_entityData.position,SoundPickup,.72f,.30f);
    return true;
}

#include "CapitalAuction.inl"
void auctionBid(World &w,Creature &p,int answer,ServerUpdates &out){auction_host::bid(w,p,answer,out);}

void scenarioStep(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    if(w.m_client || !w.m_livingGeography || !w.m_database.isOpen())return;
    static unsigned beat=0;++beat;
    std::map<long long,Town> towns;
    for(auto *p:players) {
        if(!p || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer || p->m_legacySeal==traveler::Seal{})continue;
        const auto &q=p->m_entityData.position;
        for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j) {
            auto *r=w.getRecord(int(q[0])/2048+i,int(q[1])/2048+j);
            if(!r || r->kind!=Region::Record::SceneryCity)continue;
            const int tx=int(r->center[0]),ty=int(r->center[1]);
            const float dx=float(int(q[0])-tx),dy=float(int(q[1])-ty);
            // Patch 731: a grand capital's walls stand some 870 blocks out and its work lies beyond them, so
            // its sites were never tended while a traveler stood at one. Its reach is its own size.
            if(dx*dx+dy*dy>1700.f*1700.f)continue;
            const Town &t=town(w,tx,ty);
            const float reach=(std::max)(900.f,float(t.radius)+700.f);
            if(dx*dx+dy*dy>reach*reach)continue;
            if(t.desk)towns[townKey(tx,ty)]=t;
        }
        // A conquest is credited by the host when the site keeper falls during the commission.
        if(beat%4==0) {
            Ledger ledger;
            if(readLedger(w,*p,ledger)) {
                bool changed=false;
                static std::map<long long,int> revealed;
                for(auto &h:ledger.held) {
                    if(h.state!=1 || !expedition(h.id) || !lastDay(h,w.m_day))continue;
                    const long long key=(static_cast<long long>(unsigned(p->m_id))<<20)^(h.siteX*7+h.siteY);
                    if(revealed[key]!=w.m_day){revealed[key]=w.m_day;reveal(w,*p,h.siteX,h.siteY,0,out);}
                    if(revealed.size()>512)revealed.clear();
                    bool done=false;
                    if(auto *r=w.getRecord(h.siteX/2048,h.siteY/2048))
                        done=r->mission.kind==MissionDungeon && r->mission.progress==MissionCompleted &&
                             r->mission.killCount<0 && -1-r->mission.killCount>=h.accepted;
                    if(done) {
                        h.state=2;changed=true;
                        Posting post=postingFromHeld(w,h);
                        speak(w,*p,p->m_id,BFound,post,h.townX,h.townY,0,out);
                        sound(out,p->m_entityData.position,SoundMagic02,1.2f,.35f);
                    }
                }
                if(changed)writeLedger(w,*p,ledger);
            }
        }
    }
    const int period=periodOf(w.m_day);
    for(const auto &entry:towns) {
        const Town &t=entry.second;
        for(int back=0;back<=1;++back)for(int slot:Slots)tendSite(w,t,period-back,slot,players,out,beat);
        if(t.setting&Seat) {
            for(int back=0;back<=1;++back)tendSite(w,t,period-back,RoyalSlot,players,out,beat);
            herald(w,t,period,players,out,beat);
            auction_host::step(w,t,players,out,beat);
        }
        // Older laid sites, long past, come down when someone passes.
        if(beat%20==0) {
            const Laid l=laid(w,t.x,t.y);
            for(int i=0;i<l.count;++i)if(l.period[i]<period-1)tendSite(w,t,l.period[i],l.slot[i],players,out,beat);
        }
    }
}
// A scenario actor fell. True for every scenario actor (they never leave guild trophies).
bool scenarioFallen(World &w,Creature &c,Creature *owner,std::set<Zone*> *changed) {
    (void)owner;(void)changed;
    if(w.m_client || !quests::actor(c.m_entityData.questZone[2]))return false;
    const long long id=c.m_id;
    if((id>>56)!=0x71)return true;
    const int tx=c.m_entityData.questZone[0],ty=c.m_entityData.questZone[1];
    const int index=indexOfId(id);
    Site &s=site(w,tx,ty,periodOfId(id),slotOfId(id));
    if(index<24 && !((s.dead>>index)&1u)) {
        s.dead|=1u<<index;
        saveSite(w,tx,ty,periodOfId(id),slotOfId(id),s);
    }
    return true;
}
// Talking to a captive, merchant, lost one, spirit or challenger.
void scenarioTalk(World &w,Creature &p,Creature &npc,ServerUpdates &out,bool agreed) {
    if(w.m_client || p.m_entityData.hostilityType!=HostilityPlayer || p.m_entityData.hp<=0 ||
       !withinReach(p.m_entityData.position,npc.m_entityData.position,6))return;
    const long long id=npc.m_id;
    if((id>>56)!=0x71)return;
    const int tx=npc.m_entityData.questZone[0],ty=npc.m_entityData.questZone[1];
    const int period=periodOfId(id),slot=slotOfId(id),index=indexOfId(id);
    const Posting post=posting(w,tx,ty,period,slot);
    const auto *sc=scenario(post.id);
    if(!sc)return;
    if(index==HeraldIndex){speak(w,p,id,BSummons,post,tx,ty,0,out);return;}   // patch 731: the royal messenger says it again
    Site &s=site(w,tx,ty,period,slot);
    if(s.stage==Resolved){speak(w,p,id,BHome,post,tx,ty,0,out);return;}
    if(index==0 && sc->goal==Duel) {
        if(npc.m_entityData.hostilityType!=HostilityFriendlyNpc)return;
        // Patch 725: the fight begins on the traveler's own "Fight" (MenuDuel), never by speaking twice.
        if(!agreed){speak(w,p,id,BChallenge,post,tx,ty,1,out);return;}
        s.stage=Unlocked;saveSite(w,tx,ty,period,slot,s);
        auto &d=npc.m_entityData;d.hostilityType=HostilityEnemy;
        delete npc.m_behavior;
        auto *b=new SequentialBehavior();b->m_behaviors.push_back(new CombatBehavior(20.f));
        b->m_behaviors.push_back(new LookAtPlayerBehavior());npc.m_behavior=b;
        npc.m_aggro[p.m_id]=2.f;
        speak(w,p,id,BBegin,post,tx,ty,1,out);
        return;
    }
    if(index<ExtraIndex)return;
    switch(sc->goal) {
    case Captive:
        if(s.stage==Fresh){speak(w,p,id,BLocked,post,tx,ty,1,out);return;}
        [[fallthrough]];
    case Escort: case Lost:
        if(s.stage!=Following || !dynamic_cast<Follow*>(npc.m_behavior) ||
           static_cast<Follow*>(npc.m_behavior)->guide!=p.m_id) {
            s.stage=Following;saveSite(w,tx,ty,period,slot,s);
            delete npc.m_behavior;npc.m_behavior=new Follow(p.m_id);npc.clearPath();
            npc.m_entityData.ownerId=p.m_id;
            speak(w,p,id,sc->goal==Captive?BFreed:sc->goal==Escort?BWaiting:BFollowing,post,tx,ty,1,out);
        } else speak(w,p,id,BFollowing,post,tx,ty,1,out);
        return;
    case Calm:
        if(s.stage==Fresh){speak(w,p,id,BBound,post,tx,ty,1,out);return;}
        speak(w,p,id,BCalm,post,tx,ty,0,out);
        resolve(w,tx,ty,post,s,npc.m_entityData.position,out);
        npc.m_despawnDistance=1.f;
        particle(out,npc.m_entityData.position,.6f,.85f,1.f,20,.2f,1.2f);
        return;
    default: return;
    }
}
// ---- 2.2.11: the journal --------------------------------------------------------------------------
// Each held scenario or expedition as a JournalEntry (see GuildContracts.h). Its map marker is the real
// site: the settled anchor of a scenario's lair, camp or swarm (where its creatures stand), the nominal
// place until it settles, the dungeon for an expedition, the town while a captive, a lost one or a
// cart follows the traveler home, and the hall's street door once the work is ready to hand in.
bool scenarioHeld(World &w,Creature &p) {
    Ledger ledger;
    if(!readLedger(w,p,ledger))return false;
    for(const auto &h:ledger.held)if(h.state && (lastDay(h,w.m_day) || progressOf(w,h)>=h.needed))return true;
    return false;
}
bool scenarioAbandon(World &w,Creature &p,int index) {
    if(index<0 || index>=4)return false;
    Ledger ledger;
    if(!readLedger(w,p,ledger) || !ledger.held[index].state)return false;
    ledger.held[index]=Held{};
    return writeLedger(w,p,ledger);
}
void scenarioJournal(World &w,Creature &p,ServerUpdates &out,unsigned &hash,int &count) {
    Ledger ledger;
    if(!readLedger(w,p,ledger))return;
    for(int i=0;i<4;++i) {
        const Held &h=ledger.held[i];
        if(!h.state)continue;
        const int done=progressOf(w,h);
        if(!lastDay(h,w.m_day) && done<h.needed)continue; // run out, unpaid
        const Posting post=postingFromHeld(w,h);
        unsigned state=NoticeYours;
        if(done>=h.needed)state|=NoticeReady;
        if(post.hard)state|=NoticeHard;
        int mx=h.siteX,my=h.siteY,mz=-100000;
        if((state&NoticeReady) && h.slot==RoyalSlot){mx=h.townX;my=h.townY;}   // patch 731: back to the throne
        else if(state&NoticeReady)hallDoor(w,h.townX,h.townY,mx,my);
        else if(!expedition(h.id)) {
            const Site &s=site(w,h.townX,h.townY,h.period,h.slot);
            if(s.stage==Following){mx=h.townX;my=h.townY;}
            else if(s.anchored && s.z>-1000){mx=s.x;my=s.y;mz=s.z;}
        } else if(const auto *r=w.getRecord(h.siteX/2048,h.siteY/2048)) {
            mz=int(r->height);
        }
        const int last=periodStart(h.period)+(expedition(h.id)?ExpeditionDays:Period-1+Grace);
        const int left=(state&NoticeReady)?255:std::clamp(last-w.m_day,0,254);
        ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Reply+JournalEntry;
        e.deepest=(static_cast<long long>(mx)<<32)|unsigned(my);
        e.position=Point(Fixed(h.townX),Fixed(h.townY),Fixed(periodStart(h.period)));
        e.layer=Layer;e.discoveries=packWhere(post,h.townX,h.townY);
        e.depth=static_cast<long long>((std::max)(0,h.needed-done))|
                (mz>-30000 && mz<30000?static_cast<long long>(mz+32768)<<32:0);
        e.archiveDone=post.level;e.move=0;
        e.anchor=static_cast<long long>(unsigned(h.reward))|(static_cast<long long>(state&255)<<32)|
                 (static_cast<long long>((std::max)(0,h.needed)&255)<<40)|(static_cast<long long>(8+i)<<48)|
                 (static_cast<long long>(left&255)<<56);
        out.scarPassages.push_back(e);
        for(long long v:{static_cast<long long>(8+i),static_cast<long long>(h.id),static_cast<long long>(done),
                         e.deepest,e.depth,static_cast<long long>(state),static_cast<long long>(left)})
            for(int b=0;b<8;++b){hash^=unsigned((v>>(b*8))&255);hash*=16777619u;}
        ++count;
    }
}
} }
