#pragma once
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace cube {
class World;
class Zone;
class Creature;
struct ServerUpdates;
namespace town_depths {
// Original chests retain their slots. New controls and bonus-room caches share the fixed tail.
constexpr int WorksiteMark = 0x5c370000;
inline bool worksite(int tag) {
    return (tag & 0xfffffc08) == WorksiteMark && ((tag >> 4) & 63) < 40 && (tag & 3) < 3;
}
constexpr int ExpeditionMark=0x5c380000;
constexpr int ExpeditionReturnPage=0x45585254;
inline bool expeditionFixture(int tag){return (tag&0xffff0000)==ExpeditionMark;}
constexpr int ExpeditionNoticePage=0x45584e54;
enum ExpeditionNotice { TrailDirection, DefendersRemain, CounterweightSet, OilCached, StoneSounded,
                        FirstCounterweight, FirstOil, FirstStone, SignalLit, KeeperCalled, WorkLocked, WorkWait, WorkReady, WorkHalf, VaultSealed, VaultOpening, WorkSettling };
// Patch 712: a linked floor's waystone (Waystones.inl) is expedition fixture 16; its menu's page and arrival are
// ScarPassage replies, and the traveler's choice a use of the stone (Interaction::homeRevision WaystoneTravel,
// pickupKey the destination: 0 the town, f+1 floor f).
constexpr int Waystone=16;
constexpr int WaystonePage=0x57415931,WaystoneArrive=0x57415932,WaystoneTravel=0x57415933;
bool waystoneTravel(World &,Zone &,Creature &,int index,int destination,ServerUpdates &);
// What the waystone menu shows of a floor: side x side cells (0 rock, 1 open ground, 2 water, 3 the Landing and the
// stair, 4 the keeper's arena, 5 the halls behind its doors), the cell of the floor's stone and of the keeper's
// arena, and the floor's glow as 0xRRGGBB. The job is made on the game's thread (empty when the town is not loaded
// round the viewer) and run on a worker.
// Patch 713: where the chart lies in the world (its west and south edges, the blocks a cell covers, and the
// heights of the floor's ground), so the menu can show only the cells the traveler has charted.
struct WaystoneChart {int side=0,px=-1,py=-1,kx=-1,ky=-1,glow=0x7ee3fe;std::vector<unsigned char> cells;
                      float worldX0=0.f,worldY0=0.f,step=1.f;int zLow=0,zHigh=0;};
std::function<bool(WaystoneChart &)> waystoneChartJob(World &,int viewerX,int viewerY,int floor,int side);
// The floor's name (empty when the town is not loaded round the viewer).
std::wstring waystoneFloorName(World &,int viewerX,int viewerY,int floor);
inline bool surveyFire(int tag){return expeditionFixture(tag) && (tag&255)<10;}
inline bool fireBurning(int tag,int state){return surveyFire(tag) && ((state&127)>=96 || ((state>>1)&15)>(tag&255));}
inline bool fieldKitUsed(int state){return (state&128)!=0;}
inline bool expeditionCanUse(int tag,int state) {
    const int role=tag&255;
    if(role==14)return false; // lamp beside the onward stair
    if(role==13)return (state&127)>=96;
    if(role==34 || role==37 || role==40)
        return (state&127)<96 && ((state>>1)&15)<=role-32 && !fieldKitUsed(state);
    return true;
}
// 2.2.224: a dungeon point of interest's fixture (DungeonPoi.inl): PoiMark | floor<<12 | site<<8 | fixture.
// Patch 712: a particle packet type for "something woke here" (StandingGlow.h draws it standing and lit; the old
// ParticleGlow bursts fell through the floor).
constexpr int WakeGlow=0x57474c31;
constexpr int PoiMark=0x5c390000;
// Patch 712: a floor holds up to 32 sites; the fifth bit of the site rides in the mark (0x5c39, 0x5c3a).
inline bool poiFixture(int tag){return unsigned(tag>>16)-unsigned(PoiMark>>16)<2u;}
constexpr int PoiPage=0x504f4931;   // a ScarPassage reply: layer the look, move the def, archiveDone the line
enum PoiLine { PoiClue=-1, PoiSolved=-2, PoiLocked=-3, PoiNeedsKey=-4, PoiWrong=-5, PoiLapsed=-6, PoiGuarded=-7 };
std::wstring poiLine(int look,int def,int line);
bool poiPlace(World &,int x,int y,int z,int &look,int &def,const char *&key,const char *&guide,const wchar_t *&name);
constexpr int BonusCacheMark = 0x5c374000;
inline bool worksiteTail(int tag) { return tag==BonusCacheMark || (worksite(tag) && (tag & 3) != 0); }
void furnishWorksites(World &, Zone &);
bool offersWorksiteAction(const Zone &,int);
std::wstring worksitePrompt(World &, int zx, int zy, int index);
bool operateWorksite(World &, Zone &, Creature &, int index, ServerUpdates &, std::set<Zone*> &);
}
}
