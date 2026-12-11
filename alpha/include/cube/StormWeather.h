#pragma once
// Nova 2.2.6 storm weather shared by the client and the server.
// - Snow: precipitation in cold country falls as snow. snowShare follows the
//   same field temperature that turns the ground to snow (WorldGeneration:
//   BlockSnow below .30), easing over .26-.36 so a border is a gradual change.
// - Lightning: a rare strike schedule derived from the world seed and the
//   synchronised game clock, so every peer agrees on when and where a bolt
//   lands. The server alone applies the damage (sky::lightning); clients draw
//   the bolt, the sky flash and the delayed thunder (StormSky.inl).
#include "cube/WollaySky.h"
#include "cube/WorldDimensions.h"
#include <algorithm>
#include <list>
#include <set>

namespace cube {
class World;
namespace storm {

inline float snowShare(float temperature)
{
    float t=(.36f-temperature)/.10f;
    t=t<0.f?0.f:t>1.f?1.f:t;
    return t*t*(3.f-2.f*t);
}

// 20 real seconds (game time runs ten times faster than real time).
constexpr int SlotGameMs=200000;
constexpr int SlotsPerDay=86400000/SlotGameMs; // 432
constexpr int Cell=1024;
constexpr float StrikeRadius=4.f;

inline long long slotAt(int day,int time) { return (long long)day*SlotsPerDay+time/SlotGameMs; }

struct Bolt {
    int x=0,y=0;       // the hashed centre; strikePoint picks the exposed column
    int atMs=0;        // game ms into the slot
    unsigned hash=0;
};

// One candidate strike per 1,024-block cell per 20 s slot, kept for about one
// slot in 48 while a thunder front is strong: about two strikes in a cell over
// a 30-minute storm, roughly a dozen and a half flashes heard from one place,
// one or two bolts close enough to see.
inline bool bolt(unsigned seed,long long slot,int col,int row,Bolt &out)
{
    if (slot<0) return false;
    const int day=int(slot/SlotsPerDay),time=int(slot%SlotsPerDay)*SlotGameMs;
    const unsigned h=wollay::landHash(wollay::landHash(seed^0x4c74676eu,col,row),int(slot&0x7fffffff),77);
    if (h%48u) return false;
    const auto s=sky::at(seed,day,time+SlotGameMs/2);
    if (s.weather!=sky::Weather::Thunder || s.intensity<.55f) return false;
    const unsigned g=wollay::landHash(h,col,row);
    out.x=col*Cell+int(g%unsigned(Cell));
    out.y=row*Cell+int((g>>10)%unsigned(Cell));
    out.atMs=int((g>>20)%180u)*1000;
    out.hash=g;
    return true;
}

// The highest open column of ten around the bolt's centre (hills, crowns and
// roofs of the wilds draw it), never inside a town. False when the country is
// not loaded here, the column is cold enough for snow, or it falls in a town.
bool strikePoint(World &w,const Bolt &b,int &x,int &y,int &z);

// Check neighboring scenery records too. A town's radius and the bolt's search
// for high ground both extend past the scenery record containing its nominal center.
template<class RecordAt>
inline bool inTownShelter(int x,int y,RecordAt at) {
    const int col=x/BlocksPerSceneryRecord,row=y/BlocksPerSceneryRecord;
    for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) {
        const auto *r=at(col+dx,row+dy);
        if(!r || r->kind!=r->SceneryCity) continue;
        const double a=x-double(r->center[0]),b=y-double(r->center[1]),reach=r->radius+128.;
        if(a*a+b*b<reach*reach) return true;
    }
    return false;
}
inline bool continuousClock(int oldDay,int oldTime,int day,int time) {
    const long long elapsed=(static_cast<long long>(day)-oldDay)*86400000LL+time-oldTime;
    return elapsed>=0 && elapsed<=24000;
}
// A far bolt may still be heard. Fade its color into the fog before geometry ends.
inline float skyAfterglow(unsigned long long age) {
    if(age>=300)return 0.f;
    const float t=age<45?float(age)/45.f:float(300-age)/255.f;
    return t*t*(3.f-2.f*t);
}
inline float boltVisibility(float d,float sight) {
    if(sight<=0.f || d>=sight) return 0.f;
    const float t=std::clamp((sight-d)/(.35f*sight),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
// Whether the cell's slot strike happens between two game times (the caller's
// previous and current clock). Fills the bolt.
constexpr int WarningLead=14000; // game milliseconds, or 1.4 s of ordinary travel
inline bool due(unsigned seed,int col,int row,int dayBefore,int timeBefore,int day,int time,Bolt &out,int lead=0)
{
    if(!continuousClock(dayBefore,timeBefore,day,time)) return false;
    const long long from=static_cast<long long>(dayBefore)*86400000LL+timeBefore+lead;
    const long long to=static_cast<long long>(day)*86400000LL+time+lead;
    // Every candidate uses a whole game second. The warning and strike can straddle midnight.
    if(from/1000==to/1000)return false;
    const long long a=from/SlotGameMs,b=to/SlotGameMs;
    if (b<a || b-a>2) return false;
    for (long long slot=a;slot<=b;++slot) {
        Bolt candidate;
        if (!bolt(seed,slot,col,row,candidate)) continue;
        const long long at=slot*SlotGameMs+candidate.atMs;
        if (at>from && at<=to) {out=candidate;return true;}
    }
    return false;
}

}
namespace sky {
// The server's strike pass (WollaySky.cpp), called from World::update.
void lightning(World &,int dayBefore,int timeBefore,const std::list<Creature*> &players,std::set<Zone*> *changedZones,ServerUpdates &out);
}
}
