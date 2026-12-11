#pragma once
#include "cube/CapitalAuction.h" // patch 731: the auction's beats, for the menu view and the speech
#include "cube/Region.h"
#include "cube/ServerUpdates.h"
#include "cube/GuildJournalPage.h"
#include <algorithm>
#include <set>
#include <string>

namespace cube {
class World;
class Creature;
class Zone;
struct Item;
struct Formula;
struct Interaction;
namespace guild {
constexpr int Actor = 0x47440000, Reply = 0x47450000;
// 2.2.11 guild talk menu and journal (InteractionGuildMenu): homeRevision = MenuCode|action<<8|arg.
// Join, Board, HandIn, Standing and Accept (arg = notice slot) are asked of the clerk or a desk keeper
// the traveler stands by (position = their spawnSlot); Journal (a fresh list) and Abandon (arg = the
// journal slot: 0..4 a desk's job, 8..11 a scenario) are asked from anywhere.
constexpr int MenuCode = 0x4d470000;
// Patch 725: Hire (asked of a guard or scout for hire, who has already named the fee), Duel (asked of a
// challenger who has already spoken the challenge) and Dismiss (asked of the hall's clerk or a desk: the
// hired hand goes home) are the answers of the choices that replaced "speak again".
enum MenuAction { MenuJoin = 1, MenuBoard, MenuHandIn, MenuStanding, MenuAccept, MenuAbandon, MenuJournal, MenuHire, MenuDuel, MenuDismiss,
                  MenuRoyal /* patch 731: "Accept the charge" before the throne */,
                  MenuBid /* patch 731: a bid from a bench at the capital's auction (arg 1), or sitting the lot out (0) */ };
inline int menuChoice(int action, int arg) { return MenuCode | ((action & 255) << 8) | (arg & 255); }
void menu(World &, Creature &, const Interaction &, ServerUpdates &);
// The traveler's held work as JournalEntry passages followed by JournalEnd.
void sendJournal(World &, Creature &, ServerUpdates &);
// Patch 739 (the player: "you made up a currency called "marks" when there's literally copper, silver, and gold
// currency"): the guild pays, and its hands and the capital's auction are paid, in the traveler's own coin.
// A job's reward and a hire's fee are still counted in the old points inside the saved books (so held work
// keeps its worth); one point is ten copper, turned into coin wherever it is said, shown, paid or charged.
constexpr int CopperPerPoint = 10;
inline int coin(long long points) { return int((std::min)(points < 0 ? 0ll : points, 200000000ll) * CopperPerPoint); }
// "2 gold, 15 silver and 40 copper", leaving out the empty denominations (speech), and "2g 15s 40c" (labels).
inline std::wstring coinWords(long long copper) {
    if (copper < 0) copper = 0;
    const long long part[3] = {copper / 10000, copper % 10000 / 100, copper % 100};
    const wchar_t *name[3] = {L" gold", L" silver", L" copper"};
    int last = -1, count = 0;
    for (int i = 0; i < 3; ++i) if (part[i]) { last = i; ++count; }
    if (!count) return L"0 copper";
    std::wstring s; int said = 0;
    for (int i = 0; i < 3; ++i) if (part[i]) {
        if (said) s += i == last ? L" and " : L", ";
        s += std::to_wstring(part[i]) + name[i]; ++said;
    }
    return s;
}
inline std::wstring coinLabel(long long copper) {
    if (copper < 0) copper = 0;
    const long long gold = copper / 10000, silver = copper % 10000 / 100, rest = copper % 100;
    std::wstring s;
    if (gold) s += std::to_wstring(gold) + L"g";
    if (silver) s += (s.empty() ? L"" : L" ") + std::to_wstring(silver) + L"s";
    if (rest || s.empty()) s += (s.empty() ? L"" : L" ") + std::to_wstring(rest) + L"c";
    return s;
}
#define NOVA_GUILD_REGIONAL_REGISTER 1
constexpr int ArchiveDesk=0x474b2300, ArchiveLeaf=0x474b2301, DispatchLeaf=0x474b2302, AtlasRoute=0x474b2303, ArchiveEmpty=0x474b2304;
constexpr int AtlasTowerMark=5; // personal map marker for the town tower
#define NOVA_GUILD_HALL_DISPATCH 1
constexpr int RavenRole=11, RavenFlying=Actor|RavenRole, RavenPerched=RavenFlying|0x100, RavenGone=RavenFlying|0x200;
constexpr int RavenDeparting=RavenFlying|0x300, RavenWaiting=RavenFlying|0x400;
inline bool airborneDispatch(int tag){return tag==RavenFlying || tag==RavenDeparting;}
inline bool dispatchRaven(int tag){return airborneDispatch(tag) || tag==RavenWaiting || tag==RavenPerched || tag==RavenGone;}
struct Dispatch {int page=0,day=0,time=0;};
inline long long dispatchAge(const Dispatch &paper,int day,int time) {
    return (static_cast<long long>(day)-paper.day)*86400000+time-paper.time;
}
constexpr int RavenWait=35000, RavenLaunch=90000, RavenLand=275000, RavenLeave=2675000, RavenEnd=2835000;
bool dispatchFor(World &,int x,int y,Dispatch &);
void readArchive(World &,Creature &,const Zone::Object &,bool newer,ServerUpdates &);
// These shelves are scenery. Their trades are offered by the living residents.
constexpr int DeskDisplay = 0x474b2100;
constexpr int DispatchCradle=DeskDisplay+5, DispatchStand=DeskDisplay+6;
constexpr int ShieldHorse=DeskDisplay+7,FletchingBench=DeskDisplay+8;
inline bool isDeskDisplay(int tag) { return tag >= DeskDisplay && tag <= FletchingBench; }
// 2.2.222: the hall's front desk (a Zone::Object counter) drawn as the reception counter, not Alpha's
// plank counter (GameControllerRender: tools/inn_reception.py guild desk). Its slot is unchanged.
constexpr int FrontDeskCounter = DeskDisplay + 0x40;
// 2.2.8 notice board (revision-7 halls). One paper per job desk (slot 0..4, the Book's job slot),
// a Zone::Object on the board's face whose occupantId holds the town centre (x<<32|y). The client
// draws the paper with a picture of the job's subject and opens a card; Accept sends the use with
// homeRevision NoticeAccept. GuildPost is a town fingerpost pointing the way to the hall.
constexpr int NoticeTag=0x474b2400, NoticeCount=5, GuildPost=0x474b2410, NoticeAccept=2;
inline bool notice(int tag) { return tag >= NoticeTag && tag < NoticeTag + NoticeCount; }
inline bool guildPost(int tag) { return tag == GuildPost; }
// Notice passage: anchor = reward | state<<32 | needed<<40; deepest = the posting desk's clerk.
enum NoticeState { NoticeYours=1, NoticeDoneToday=2, NoticeHard=4, NoticeReady=8, NoticeUnsigned=16, NoticeLocked=32 };
// Guild ranks by jobs paid out since signing the roll; hard notices need Iron.
inline int guildRank(int done) { return done>=30?4:done>=16?3:done>=8?2:done>=3?1:0; }
inline int nextRankAt(int rank) { static const int at[]={3,8,16,30,0}; return rank>=0 && rank<4 ? at[rank] : 0; }
inline const wchar_t *rankName(int rank) {
    static const wchar_t *const names[]={L"Copper",L"Iron",L"Silver",L"Gold",L"Mithril"};
    return names[rank<0?0:rank>4?4:rank];
}
constexpr int HardRank=1;
// Patch 725 (the player: "make it so that different towns have a limit to how high of a guild rank they can give,
// because obviously level 1 towns shouldn't be giving the highest rank for guilds"): a hall raises a member
// no higher than its country's work can prove. The home country (levels 1 to 4) stops at Iron, the next
// ring of regions (8 to 11) at Silver, the ring after (15 to 18) at Gold, and Mithril is earned beyond
// that. A rank won at a harder hall is kept at every hall.
int rankCeiling(int townX,int townY);
// The roll's count after a paid job at a hall with that ceiling: it stops one short of the rank above.
inline int credited(int done,int credit,int ceiling) {
    if(ceiling>=4)return done+credit;
    const int top=nextRankAt(ceiling<0?0:ceiling)-1;
    return done>=top?done:(done+credit<top?done+credit:top);
}
inline bool atCeiling(int done,int ceiling) { return ceiling<4 && done>=nextRankAt(ceiling<0?0:ceiling)-1; }
// The picture on a notice: the trophy, specimen, herb or tool the job is about.
Item noticePicture(const ServerUpdates::ScarPassage &);
// 2.2.228 (the player: a quest shows "the 3d models of the items you need to collect, or the model of the enemy that
// needs to be killed, or whoever needs to be saved"): the living subject of a notice, when it has one: a bounty's
// quarry, a scenario's named foe, its captive, lost one or charge, a lost scout. False for work about things
// (supplies, surveys, salvage), which keeps its item picture.
// name and role caption the figure, so a reader never has to guess whether it is the one to save or the one to fight.
struct NoticeSubject { int race=-1; float scale=1.f; unsigned char r=255,g=255,b=255; bool rat=false;
                       std::wstring name; const wchar_t *role=L""; };
bool noticeSubject(const ServerUpdates::ScarPassage &,NoticeSubject &);
std::wstring noticeTitle(const ServerUpdates::ScarPassage &);
std::wstring noticeWhere(const ServerUpdates::ScarPassage &);
void readNotice(World&,Creature&,const Zone::Object&,int mode,ServerUpdates&);
inline bool actor(int tag) {return (tag & 0xffff0000) == Actor;}
inline bool message(int tag) {return (tag & 0xffff0000) == Reply;}
// A finished rescue: {day home, contract day}, read by the hall (GuildHomes.inl) for the crew's inn evenings.
inline std::string crewHomeKey(int x,int y){return "nova/guild/crew-home/"+std::to_string(x)+"_"+std::to_string(y);}
constexpr int CrewTag=0x43524530; // the two rescued scouts at the inn: CrewTag|member (GuildHomes.inl)
void build(World&, Zone&, const Region::Record&);
// 2.2.9 (revision-7 halls): the hall's tables and benches, appended after every other object of
// the zone (WorldGeneration.cpp, after the signposts) so no older saved object index moves.
void furnishHall(World&, Zone&, const Region::Record&);
// 2.2.9: pose bits a hall actor's tag carries (talking to a companion, writing at a desk); the
// client turns them into hand gestures (HouseholdOrders.h talkPose).
constexpr int PoseTalk=0x8000, PoseWrite=0x4000;
// 2.2.9 scenarios (QuestScenarios.inl): the sites near travelers (host, every half second), a
// scenario actor's death (true for every scenario actor) and talking to one.
void scenarioStep(World &,const std::list<Creature *> &players,ServerUpdates &);
bool scenarioFallen(World &,Creature &,Creature *owner,std::set<Zone*> *changed);
void scenarioTalk(World &,Creature &traveler,Creature &npc,ServerUpdates &,bool agreed=false);
// Patch 731: the king or queen of a grand capital answers (QuestScenarios.inl).
bool royalAudience(World &,Creature &traveler,Creature &monarch,ServerUpdates &,bool agreed=false);
void auctionBid(World &,Creature &traveler,int answer,ServerUpdates &); // CapitalAuction.inl
// Card fields for any notice, scenario or not (TownGuildSpeech.cpp): what it asks, 1..3 pips with
// a word, and how long it stays up. The card may use these in place of its own.
std::wstring noticeAsk(const ServerUpdates::ScarPassage &);
int noticeDifficulty(const ServerUpdates::ScarPassage &,std::wstring *word=nullptr);
std::wstring noticeTime(const ServerUpdates::ScarPassage &);
void wildHarvest(World&, Zone&, const Region::Record&);
// Patch 725: where a wild herb the factor may order (0..5, FirstGather + kind) grows nearest a town: the
// middle of the nearest stand's patch, within some forty blocks of the plants. False where none can stand.
bool herbSpot(World&, int townX, int townY, int kind, int &x, int &y);
void harvest(World&, Zone&, int x, int y, int ground, int theme, int stand);
void casualty(World&,const Creature&);
void spoil(World&, Creature&, Creature*, std::set<Zone*>*);
Creature *companyThreat(World&, Creature &employer, Creature &recruit);
void tick(World&, Creature&, int milliseconds, ServerUpdates&);
void talk(World&, Creature&, Creature&, ServerUpdates&);
void inspectSurvey(World&,const Zone&,Creature&,const Zone::Object&,ServerUpdates&);
inline bool contractedId(long long id) { return (id >> 56)==0x4b && ((id & 15)==5 || (id & 15)==6); }
bool onPayroll(World&, long long recruit);
int consignUnits(World&,Creature&,const Item&);
// Patch 712: goods are handed over from the bag by a button (GuildBoardView.inl). The subject among the
// guild's goods an item answers to (-1: none), and what a goods job (Supply, Delve, Remedy) asks for (-1).
int materialSubject(const Item&);
int noticeMaterial(const ServerUpdates::ScarPassage&);
// Patch 750: a goods job whose goods are found out in the world; its notice, card and journal never say where.
bool noticeGathered(const ServerUpdates::ScarPassage&);
inline bool consign(World &w,Creature &p,const Item &i){return consignUnits(w,p,i)>0;}
bool renewable(const Zone::ZoneItem&);
std::wstring line(const ServerUpdates::ScarPassage&);
const wchar_t *name(const Item&);
int materialSprite(const Item&);
bool recipe(const Item&, Formula&);
bool crafted(const Item&);
void teach(Creature&);
}
}
