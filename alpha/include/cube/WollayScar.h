#pragma once
#include "cube/WollayCrown.h"
#include "cube/Fixed.h"
#include "cube/AshArchive.h"
#include <cstdint>
#include <string>
#include <set>

namespace cube {
class Creature;
class Database;
class Field;
struct Spawn;
struct Interaction;
struct ServerUpdates;
namespace wollay {

constexpr int ScarMark=0x53430000, ScarBoss=0x5342f001;
constexpr int ScarDenizen=0x5342f002, ScarGuardian=0x5342f003;
inline bool scarCombat(int tag) { return tag==ScarDenizen || tag==ScarGuardian; }
constexpr int ArchiveRooms=9, ScarColumns=512, ScarRows=256, ScarSlots=ScarRows*ScarColumns;
enum class ScarStation { Leaf=1,Bell,Seal,Mouth,Record,Exit,Deeper,Back,Inscription,Hidden,
    SurveyOrder=30, FreightOrder, GuardOrder, RopeOrder,
    Watermark=42,Emboss,Bind,ReadingRoom,Counterweight,BassStop,TrebleStop,TenorMould,AltoMould,QuenchWheel,WaterLedger,TypeLedger,ThreadLedger,
    // 2.2.39 the Abyss (Abyss.h): a sealed rest shrine and a lift crew's supply cache below the Hush.
    Shrine=60,Cache=61 };
enum class ScarReply { Quiet,Leaf,Bell,Wrong,Locked,Guardian,Lore,Secret,Ledger,Descent,Archive,Surface,Finished,Anchor,
    OrderTaken=30, OrderOpen, OrderStamped, OrderPaid, OrderTomorrow,
    Impression=42,Incomplete,ReadingRoom,FoundryRule,PipeRule,SoundReturns,BellTrade,BellLit,BellRings,BellCold,BellMends,NameRule,NameWaiting,NameWater,NameInk,NameThread,RankPlate,LandingBlocked };
#define NOVA_SCAR_SEPARATE_LANDINGS 1

struct ScarLedger {
    int format=0x53430101, ritual=0, archiveAnchor=0, archiveDone=0;
    int64_t active=0,deepest=0,anchor=0;
    unsigned discoveries=0,reserved=0;
};
inline bool validScarLedger(const ScarLedger &s)
{
    return s.format==0x53430101 && s.ritual>=0 && s.ritual<=2 && s.archiveAnchor>=0 &&
        s.archiveAnchor<=ash::Rooms && (s.archiveDone==0 || s.archiveDone==1) &&
        s.deepest>=0 && s.active>=-ash::Rooms && s.active<=s.deepest &&
        s.anchor>=0 && s.anchor<=s.deepest && !(s.reserved>>27);
}
inline int scarSlot(int64_t floor)
{
    return floor<0 ? int(floor) : floor ? 1+int((floor-1)%ScarSlots) : 0;
}
inline WardPoint scarZoneAt(const CrownPlan &p,int slot)
{
    const int x=1024+int((p.key>>12)&15)*64, y=1536+int((p.key>>20)&15)*64;
    return slot<0 ? WardPoint{x+8*(-slot-1),y-8} :
        WardPoint{x+8*((slot-1)%ScarColumns),y+8*((slot-1)/ScarColumns)};
}
inline int scarZoneSlot(const CrownPlan &p,int zx,int zy,bool living=false)
{
    auto base=scarZoneAt(p,1);
    int x=zx-base.u,y=zy-base.v;
    if (x<0 || x%8 || y%8) return 0;
    if (y==-8 && x/8<(living?ash::Rooms:ArchiveRooms)) return -1-x/8;
    if (y<0 || x/8>=ScarColumns || y/8>=ScarRows) return 0;
    return 1+x/8+(y/8)*ScarColumns;
}
struct ScarFloor { int slot,layer,divider,height; unsigned key; bool boss; };
inline ScarFloor scarFloor(const CrownPlan &p,int slot)
{
    int n=magnitude(slot);
    unsigned key=landHash(p.key,slot,305);
    // Four strata have distinct material, ceiling and wall profiles. Milestones
    // have deliberate identities even when sampled without earlier rooms.
    int layer=(n/7+int(key%2))%4;
    if (n==1) layer=0;
    if (n==10) layer=1;
    if (n==100) layer=2;
    if (n==300) layer=3;
    return {slot,layer,4+int((key>>7)%9),9+layer*2,key,slot==-9 || (slot>0 && n%10==0)};
}
// Half-hour shifts. A day holds an even number of them, so the shift count alone
// alternates across midnight; adding the day would hold one shift for an hour.
inline int scarPhase(int day,int clock) { (void)day; return (clock/1800000)&1; }
enum class ScarBlock { Air,Foundation,Wall,Roof,Accent,Glow,Gate,Vein };
inline ScarBlock scarVoxel(const ScarFloor &f,int x,int y,int z,int phase)
{
    using B=ScarBlock;
    const int ax=magnitude(x),ay=magnitude(y);
    if (ax>46 || ay>23) return B::Air;
    if (z==0) return ay>=19 && x>15 ? B::Vein : B::Foundation;
    if (z==f.height) return (x%12==0 || y%9==0)?B::Accent:B::Roof;
    if (z<0 || z>f.height) return B::Air;
    if (ax==46 || ay==23) return z==4 && (x+y)%7==0 ? B::Glow : B::Wall;
    // The central ruin splits travel into a colonnade and a narrower gallery.
    // Both reconnect at the far end; the tide only closes a third shortcut.
    if (magnitude(x)<f.divider && ay<=5) {
        if (ay<=2) return (x==0 && z<=6 && phase)?B::Gate:B::Air;
        return z==f.height-1?B::Accent:B::Wall;
    }
    if (x>-32 && x<32 && x%13==0 && ay==15) return z==4?B::Glow:B::Accent;
    // The hollow wall masks a side vault behind an opening at the east end.
    if (y==18 && x>=16 && x<=37 && z<7) return z%3==0?B::Vein:B::Wall;
    if (magnitude(x+25)<=1 && magnitude(y+19)<=1 && z<=4+f.layer) return B::Glow;
    return B::Air;
}
struct ScarAction { ScarReply reply; bool move; bool toArchive; };
inline ScarAction useScarStation(ScarLedger &s,ScarStation station,int slot,bool guardianDown,bool living=false,int64_t instance=0)
{
    using S=ScarStation; using R=ScarReply;
    if (slot && (!s.active || (instance?s.active!=instance:scarSlot(s.active)!=slot))) return {R::Locked,false,false};
    if (station==S::Record) return {R::Ledger,false,false};
    if (station==S::Leaf) { if (s.ritual!=2) s.ritual=1; return {R::Leaf,false,false}; }
    if (station==S::Bell) {
        if (!s.ritual) return {R::Wrong,false,false};
        s.ritual=2; return {R::Bell,false,false};
    }
    if (station==S::ReadingRoom && !slot && living) {
        if(!s.archiveDone) return {R::Locked,false,true};
        s.active=-ash::Rooms;
        return {R::ReadingRoom,true,true};
    }
    if (station==S::Seal) {
        if (s.ritual!=2) return {R::Locked,false,false};
        s.active=-(s.archiveAnchor?s.archiveAnchor:1);
        return {R::Archive,true,true};
    }
    if (station==S::Mouth) {
        s.active=s.anchor?s.anchor:1;
        if (s.deepest<s.active) s.deepest=s.active;
        return {R::Descent,true,false};
    }
    if (!slot) return {R::Quiet,false,false};
    const bool archive=slot<0;
    if(living && archive && station>=S::Watermark && station<=S::Bind) {
        int sector=(-slot-1)%ash::Sectors, wing=(-slot-1)/ash::Sectors;
        int stamp=int(station)-int(S::Watermark);
        if(wing>=ash::Wings || stamp!=sector/2) return {R::Quiet,false,true};
        s.reserved|=1u<<(wing*3+stamp);
        return {R::Impression,false,true};
    }
    if (station==S::Exit) { s.active=0; return {R::Surface,true,archive}; }
    if(living && slot==-36 && station==S::Counterweight)return {R::FoundryRule,false,true};
    if (station==S::Inscription) return {R::Lore,false,archive};
    if (station==S::Hidden) {
        s.discoveries|=1u<<int((magnitude(slot)-1)%24);
        return {R::Secret,false,archive};
    }
    if (station==S::Back) {
        if (s.active==1 || s.active==-1) s.active=0;
        else s.active+=archive?1:-1;
        return {s.active?(archive?R::Archive:R::Descent):R::Surface,true,archive};
    }
    if (station!=S::Deeper) return {R::Quiet,false,archive};
    if (!guardianDown) return {R::Guardian,false,archive};
    if(living && archive && -slot%ash::Sectors==0) {
        int wing=(-slot-1)/ash::Sectors;
        if(((s.reserved>>(wing*3))&7)!=7) return {R::Incomplete,false,true};
    }
    if (slot==-(living?ash::Rooms:ArchiveRooms)) { s.active=0; s.archiveDone=1; return {R::Finished,true,true}; }
    if (s.active==INT64_MAX) return {R::Ledger,false,false};
    s.active+=archive?-1:1;
    if (archive && (living ? (-s.active-1)%ash::Sectors==0 : (-s.active==4 || -s.active==7)))
        s.archiveAnchor=std::max(s.archiveAnchor,int(-s.active));
    if (!archive) {
        if (s.active>s.deepest) s.deepest=s.active;
        if ((s.active==1 || s.active%5==0) && s.active>s.anchor) s.anchor=s.active;
    }
    return {archive?R::Archive:R::Descent,true,archive};
}

#define NOVA_ARCHIVE_MOULD_CONTROL 1
inline bool castingMould(int tag) {
    return tag==(ScarMark|int(ScarStation::TenorMould)) || tag==(ScarMark|int(ScarStation::AltoMould));
}
inline bool scarTagged(int tag) { return (tag&0xffff0000)==ScarMark; }
inline WardPoint scarMouth(const CrownPlan &p) { return crownWorld(p,-38,48); }
inline WardPoint archiveDoor(const CrownPlan &p)
{
    return crownWorld(p,ForgottenFork+ForgottenLength+6,forgottenV(ForgottenLength)+ForgottenInnSetback+3);
}
bool reviveOnLanding(World &,const Zone &,plasma::Vector<3,Fixed> &);
bool restoreAbsoluteScar(World &,Database &,int characterSlot,plasma::Vector<3,Fixed> &);
bool restoreFloodedScarStatue(World &,Database &,int characterSlot,plasma::Vector<3,Fixed> &);
void buildScar(World &,Zone &);
void installDeepScar(World &,Zone &);
bool currentDeepScar(World &,const Zone &);
void restreamDeepScars(World &);
bool saveDeepScar(World &,const Zone &);
bool inDeepScar(const Zone &,int x,int y,int h);
bool receiveDeepScar(World &,int x,int y,std::int64_t floor);
bool resumeDeepScar(World &,Creature &,ServerUpdates &);
constexpr int ScarAtlasSheet=0x53414931;
void dressScar(Spawn &);
void dressScar(Spawn &,std::int64_t combatDepth);
std::int64_t scarCombatDepth(World &,const Creature &);
void clearScarBoss(World &,const Creature &);
constexpr int ArchivePaper=0x5054;
bool witnessStep(World &,Creature &,int,ServerUpdates &);
bool pipeCourtStep(World &,Creature &,int,ServerUpdates &,std::set<Zone*> &);
bool workCasting(World &,Zone &,Creature &,const Interaction &,ServerUpdates &,ScarStation);
bool bellCourtStep(World &,Creature &,int,ServerUpdates &,std::set<Zone*> &);
void foundryStep(World &,Creature &,int,ServerUpdates &,std::set<Zone*> &);
bool foundryMotion(World &,Creature &,plasma::Vector<3,float> &,float &,float &);
void lightScar(const Zone &,Field &,int,int);
#define NOVA_SCAR_WORKING_STRATA 1
void soundScarWork(World &,Zone &,int elapsed,ServerUpdates &);
void turnScarShutters(World &,Zone &,ServerUpdates *out=nullptr);
#define NOVA_SCAR_VISIBLE_LIFT 1
void operateScar(World &,Zone &,Creature &,const Interaction &,ServerUpdates &);
// 2.2.17 (freezes): host, every update step: the lifts waiting for their destination zone (operateScar).
void serviceScarPassages(World &,ServerUpdates &);
void holdScarPassage(World &,Zone &,Creature &,const Interaction &,ServerUpdates &);
std::wstring scarLabel(int tag);
std::wstring scarLabel(int tag,int rank);
std::wstring scarMessage(ScarReply reply,int64_t depth,int64_t deepest,int64_t anchor,unsigned discoveries,int layer,bool archiveDone);
}
}
