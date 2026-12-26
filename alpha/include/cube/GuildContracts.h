#pragma once
#include "cube/TownGuild.h"
#include "cube/TownGuildGoods.h"
#include "cube/Fixed.h"
#include "plasma/Vector.h"

namespace cube { struct Spawn; namespace guild {
using Point=plasma::Vector<3,Fixed>;
enum Role { Warden=1, Factor, Herbalist, Cartographer, Guard, Scout, Messenger, Survivor, Pursuer, FamilyPatient };
enum Kind { Vacant, Cull, Supply, Delve, Survey, Rescue, Remedy };
enum Words { Offer=1, Taken, Working, Paid, Already, Elsewhere, Quote, Poor, Employed, Joined, Distress, Relieved, Busy, Survives, NoHelp, UnderAttack, OnWatch, NoRoute, PaidStores, PaidWatch, PaidAid, PaidMaps, PaidSeat, Dressing, OtherWounded, TrailHome, FollowLanterns, ReadSurvey, PatientRest, PatientKnown, PatientRecovered, FamilyThanks, CarriedOrder, EmptyLine, ReturnedCrew, Plateau,
    // 2.2.8 guild hall front desk and notice board (appended; older values unchanged).
    Notice, Standing, Greet, SignOffer, Signed, ClerkHow, NotMember, RankLow, RankUp, Idle, DeskTaken,
    // 2.2.9 scenarios (QuestScenarios.h): a scenario's spoken beat (layer 16, beat in move), and a site
    // revealed on the traveler's map (position = the site's centre).
    ScenarioLine, RevealSite,
    // 2.2.11 guild menus and journal (appended): one held job (JournalEntry, laid out like a Notice;
    // deepest = the job's map marker x<<32|y, depth = remaining | (z+32768)<<32 with 0 for an unknown
    // height, anchor bits 48..55 = the journal slot (0..4 a desk's job, 8..11 a scenario), bits 56..63
    // = days left, 255 for none), then JournalEnd (move = the number of entries sent). Branch: a
    // member's welcome at a hall. NothingDue: nothing finished to hand in here.
    JournalEntry, JournalEnd, Branch, NothingDue,
    // Patch 725: the hall has raised this member as far as it can (TownGuild.h rankCeiling).
    RankCeiling, Parted,
    // Patch 739: coin for the traveler's own purse (anchor = copper; no words). CoinPaid: the guild's pay
    // (layer 1: the old marks of an earlier book, paid out once). CoinCharged: a hire's fee or a lot won.
    CoinPaid, CoinCharged };
constexpr int ScenarioLayer=16; // passage layer of a scenario or expedition notice or line
enum HallWork { Watch=4, Stores=8, Aid=16, Maps=32 };
// 2.2.8 (revision-7 towns): the front-desk clerk who keeps the guild roll, and the adventurers
// who loiter on the street outside. Resident roles 12..15 (residentId keeps the role in 4 bits).
constexpr int Clerk=12, FirstIdler=13, LastIdler=15;
// The guild roll: membership per character (seal key), apart from the v1 job book so that book
// keeps its size. done counts the jobs paid out since signing; the rank follows from it.
struct Member { int version=1, joined=-1, done=0, hallX=0, hallY=0; };
bool readMember(World &,const Creature &,Member &,bool &found);
bool writeMember(World &,const Creature &,const Member &);
// True where a town's hall has a front desk (revision-7 towns): there taking work needs the roll.
bool frontDesk(World &,int townX,int townY);
// Today's board at one hall for one traveler: one Notice passage per desk, then the Standing.
void postBoard(World &,Creature &traveler,int townX,int townY,ServerUpdates &);
// 2.2.9 scenarios and expeditions on the board (QuestScenarios.inl).
bool scenarioNotice(World &,Creature &,int townX,int townY,int slot,bool member,const Member &,ServerUpdates &);
bool scenarioAccept(World &,Creature &,int townX,int townY,int slot,ServerUpdates &,long long voice=0);
// 2.2.16: true when a scenario or an expedition holds this slot's paper today (the messenger pleads only for
// the desk's own work, so the quest card the plea opens is that work).
bool scenarioPosted(World &,int townX,int townY,int slot);
bool scenarioPayout(World &,Creature &,Creature &clerk,int townX,int townY,Member &,ServerUpdates &,bool royal=false);
bool scenarioDesk(World &,Creature &,Creature &desk,int townX,int townY,int slot,ServerUpdates &);
// 2.2.11 (QuestScenarios.inl): the traveler's scenario work as journal entries (adds to hash and
// count), and giving up one held scenario (index 0..3).
void scenarioJournal(World &,Creature &,ServerUpdates &,unsigned &hash,int &count);
bool scenarioAbandon(World &,Creature &,int index);
bool scenarioHeld(World &,Creature &);
// 2.2.11: where a town's guild hall stands (its street door), for map markers.
bool hallDoor(World &,int townX,int townY,int &x,int &y);
// 2.2.11: whether this character has been greeted at this hall before (per character and hall);
// mark records the visit. The clerk's Greet passage carries it in move: 1 returning, 2 first visit.
bool hallVisited(World &,const Creature &,int townX,int townY,bool mark);
void greet(World &,Creature &,long long clerk,int townX,int townY,ServerUpdates &);
struct CivicRoll {
    int version=1;
    int orders[7]{};
    int view() const {
        int trades=0,total=0;
        for(int i=Cull;i<=Remedy;++i) { if(orders[i]) ++trades; total+=orders[i]; }
        int tier=trades>=4 && total>=8?3:trades>=2 && total>=3?2:trades>0?1:0;
        return tier|(orders[Cull]?Watch:0)|((orders[Supply] || orders[Delve])?Stores:0)|
            ((orders[Rescue] || orders[Remedy])?Aid:0)|(orders[Survey]?Maps:0);
    }
};
int civicView(World &,int townX,int townY);
#define NOVA_GUILD_FAMILY_CARE 1
#define NOVA_GUILD_FAMILY_MEMORY 1
int familyHealth(World &,int townX,int townY);
inline int feverHerb(int theme) {
    // Violet, flax, cress, feverfew, clove and balm are the six local botanicals.
    const int variation[]={1,0,1,0,0,0};
    return theme>=0 && theme<6 ? galleryMaterial(theme,variation[theme]) : 0;
}
void dressHall(World &,int townX,int townY,int view,ServerUpdates &);
void localName(Spawn &,int townX,int townY,int role,int seed);
// The v1 job subject is an int. Old orders keep their original Alpha material
// IDs. New commissions carry a separate code for a field specimen.
#define NOVA_GUILD_MINE_ORDERS 1
constexpr int CrewSupper = 0x480;
constexpr int FirstMineSpecimen = 0x400;
inline int mineSpecimen(int subject) {
    return subject >= FirstMineSpecimen && subject < FirstMineSpecimen + GalleryThemeCount * 10
        ? subject - FirstMineSpecimen : -1;
}
struct Job {
    int kind=0,x=0,y=0,day=0,subject=0,floor=0,needed=0,progress=0,reward=0,flags=0;
};
// Journal entries use depth bits 0..31 for the remaining count and 32..47
// for the waypoint height. The next byte describes that waypoint only.
enum class JournalWay { Direct, Entrance, Down, Up, Search, Waiting };
inline JournalWay journalWay(long long depth) {return JournalWay((depth>>48)&255);}
constexpr int EscortFlag=1<<20;
constexpr int OuterRefuge=1<<25, LeftRefuge=1<<26, ScoutsSeen=1<<27;
constexpr unsigned LostPartyHint=1u<<26, HighShelfHint=1u<<27;
inline int rescueBranch(int day,int townX,int townY) {
    const unsigned key=unsigned(day)*2654435761u ^ (unsigned(townX)>>4) ^ (unsigned(townY)>>5);
    return int((key>>4)&1u);
}
inline int scoutWound(int member){return 1<<(member==3?17:16);}
inline int scoutCare(int member){return 1<<(member==3?19:18);}
inline int trailShift(int member){return member==3?23:21;}
inline int trailStage(const Job &j,int member){return (j.flags>>trailShift(member))&3;}
inline void setTrailStage(Job &j,int member,int next) {
    int shift=trailShift(member);j.flags=(j.flags&~(3<<shift))|(next<<shift);
}
inline bool needsCare(const Job &j,int member){return (j.flags&scoutWound(member)) && !(j.flags&scoutCare(member));}
struct Book {
    unsigned version=1;
    int marks=0; // before patch 739 the guild's own credit; any left is paid out in coin at the next sign-in
    Job jobs[5]{};
    long long hired=0;
    int level=0,role=0,hireX=0,hireY=0;
};
long long residentId(int x,int y,int role);
void gear(World &world,Spawn &s,int role,int level);
void say(World&,Creature&,long long,int words,const Job&,ServerUpdates&);
// Today's posting at one desk (kind Vacant when that desk has no work today).
Job posting(World&,Creature &clerk,int role);
Job postingAt(World&,int townX,int townY,int role,bool *hard=nullptr);
bool withinReach(const Point&,const Point&,float);
} }
