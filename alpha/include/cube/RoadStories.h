#pragma once
// Road stories, rival companies, wanderers and world memory (2.2.39; notes2239/road-stories.md).
// Revision-7 living worlds only. The host runs it all (RoadStories.inl, included at the end of
// WollayEcology.cpp after RoadAmbush.inl, ticked from ambush::tick every 500 ms); clients only see
// runtime creatures and runtime blocks, and voice the creatures' words through the ordinary speech
// bubble (GameController::updateNearbySpeech and talkTo, from the tag below).
//
//  * Lost caravans: now and then, far out on an open road by day, a wrecked wagon lies at the
//    verge ahead. Dropped cargo leads off the road to the bandits' fire (smoke over the trees);
//    often a hurt drover sits by the wreck and asks to be walked to the nearest town.
//  * Rival companies: six named companies of two to four adventurers per world. They race a
//    traveler to a castle or ruin, or are found fighting a wild boss. They remember being raced,
//    rescued and left to die: a rescued survivor may walk with the traveler a while, the dead come
//    back as hollows on later nights near where they fell, and a survivor who was watched die
//    without help may lead a later road ambush.
//  * Wanderers: three named travelers (a peddler, a tinker, a storyteller) who really walk the
//    surveyed roads from town to town over days, camp beside the road at night, can be beset by
//    bandits and remember where they met you.
//  * World memory: wagon wrecks stay at the verge for days; wanderers' camps leave cold fire
//    rings; big beasts and bosses leave carcasses that rot to bones over a week; a road cell whose
//    monsters a traveler cleared stays quiet for days; a raided town rebuilds its burned fence.
//
// Creature tag (EntityData::questZone[2], synchronized):
//   0x5253 0000 | kind << 12 | state << 8 | 0x80 if it calls out on approach | aux (0..127)
// questZone[0] and [1] carry the story's seeds (a company, a town name), described per kind in
// RoadStories.inl's line().
#include <list>
#include <string>

namespace cube {
class Database; class World;
class Creature;
struct Interaction;
struct ServerUpdates;
namespace roadstory {

constexpr int Tag = 0x52530000; // 'RS'
enum Kind { Survivor = 1, Rival, Hollow, Wanderer, Carpenter };
enum SurvivorState { Waiting, Following, Sheltering, Arrived, Stayed };
enum RivalState { Racing, Won, Bested, Fighting, Thankful, Walking, Parting, Bitter, Resting, Mourning, Offering };
enum HollowState { Drifting, Struck };
enum WandererState { InTown, OnRoad, Camping, Beset, Rescued, Robbed };
constexpr int AtLitCamp=0x40;
bool campSeat(World &,int x,int y,int floor,int &sx,int &sy,int &sz);
enum CarpenterState { Working, Bracing };

inline bool actor(int t) { return (t & 0xffff0000) == Tag; }
inline int kindOf(int t) { return (t >> 12) & 15; }
inline int stateOf(int t) { return (t >> 8) & 15; }
inline bool calls(int t) { return (t & 0x80) != 0; }
inline int auxOf(int t) { return t & 0x7f; }
inline int tag(int kind, int state, bool call, int aux)
{
    return Tag | ((kind & 15) << 12) | ((state & 15) << 8) | (call ? 0x80 : 0) | (aux & 0x7f);
}
// How near (blocks) a traveler must be to hear an actor call out unprompted.
inline float hearing(int t)
{
    const int k = kindOf(t), s = stateOf(t);
    if (k == Rival) return s == Racing || s == Fighting ? 28.f : 14.f;
    if (k == Wanderer) return s == Beset ? 30.f : 9.f;
    if (k == Hollow) return 22.f;
    return 12.f;
}

// Both sides: what an actor says, from its tag and questZone. talking: spoken to (a fuller line);
// otherwise the words it calls out as a traveler comes near. Empty when it has nothing to say.
// Text describes; nothing tells the traveler what to do.
struct Meeting {
    int tag=0x31434652,day=-1,place=0,where=0,rescued=0;
};
bool readMeeting(Database &,const std::string &owner,int calling,Meeting &);
bool keepMeeting(Database &,const std::string &owner,const Creature &speaker,int day,long long listener);
enum TaleTopic { NoTale, CampOpening, TownEnding, HeardEnding, PromisedTown };
TaleTopic taleTopic(Database &,const std::string &owner,const Creature &);
std::wstring tellTale(World &,Database &,const std::string &owner,const Creature &,int day,TaleTopic);
std::wstring line(World &, const Creature &, bool talking,const Meeting *personal=nullptr);
// Client: the short letter a company hand who walked with the traveler sends by raven some minutes
// after parting (GameController, NovaUiFeel.h). Empty when there is none.
std::wstring letter(World &, const Creature &);

// ---- Host ----
// Every 500 ms from ambush::tick.
void tick(World &, const std::list<Creature *> &players, ServerUpdates &);
// Every death that reaches the loot path (ecology::campFallen): counts kills along roads, keeps
// the carcass of a big beast, lays a hollow to rest, counts a story camp's dead.
void fallen(World &, Creature &dead, Creature *owner);
// A road cell (512 blocks) a traveler cleared lately: road ambushes and caravan wrecks pass it by.
bool safeRoad(World &, int x, int y);
// A band, camp or a run of monsters on this road was put down: the cell stays quiet six days.
void roadCleared(World &, int x, int y);
// A road ambush's leader may be a rival company's survivor whom a traveler watched die alone.
// Fills the name and returns true once per such survivor.
bool bitterLeader(World &, std::string &name);
constexpr int CompanyOffer=0x524f4601;
bool offersCompany(const Creature &,long long listener);
bool answerCompany(World &,Creature &,const Interaction &);
void outingAid(World &,Creature &source,Creature &target,float before);
constexpr int BraceOffer=0x46504f01,BraceReply=0x46504f02;
enum BraceAnswer { TakingPost=1,AlreadyHelping,OccupiedPost,NoPost,SetPost,LeftPost };
void offerBrace(World &,Creature &,const Interaction &,ServerUpdates &);
// A carpenter at a raided town's mending yard (id unique to the town), by day while the new fence
// goes up (TownRaids.h). Raised once; leaves at the day's end. Called from tick.
void carpenter(World &, long long id, int townX, int townY, float radius, int started, int townSeed);

} }
