#pragma once

#include "cube/Region.h"
#include "cube/WollayMarket.h"
#include "cube/TownCensus.h"
#include <string>

namespace cube {
class World;
class Zone;
class Creature;
struct ServerUpdates;
struct Interaction;
struct Spawn;
namespace wollay {
enum WardRole { Baker, Smith, Hauler, Keeper, Guard, Mender, Merchant, Scout, Wayfarer, PitPorter, Lampwright, Apprentice, WardRoleCount };
constexpr int WorkshopReturnPage=0x57525047,WorkshopChoicePage=0x57525048,RepairSponsor=0x57525049;
Creature *repairPartner(World &,const Creature &speaker);
constexpr int CrossworkTag=0x58440000;
const wchar_t *crossworkLine(int tag,bool goods);
inline bool crossingHand(int tag){return (tag&0xffff0000)==CrossworkTag && (tag&6)!=0;}
void fitCrossingWork(World &,Zone &,const Region::Record &);
constexpr int FreightMark=0x46545900;
inline int freightRole(int tag) { return (tag&~1)==FreightMark ? tag&1 : -1; }
enum WardAction { AtWork = 1, AtInn = 2, HasLoad = 4, HasStock = 8, Sheltered = 16, AtSupper = 32, CarryingBowl = 64, InDispute = 128 };
struct TownPlan;
struct WardHouse;
// lift is how many blocks the house floor (grade) stands above its street on a terrace.
void placeHousehold(World &,Zone &,const TownPlan &,const WardHouse &,int street,int grade,unsigned household,unsigned seat,int lift=0);
// Stocks a tiered town's counter (settlement::Shop) without rand(); see SettlementCounters.inl.
void stockTieredCounter(World &,Spawn &,int shop,const TownPlan &,int level,unsigned key);
// One trade's stock with no town plan (Crown boroughs and other fixed counters). trade is a
// settlement::Shop value, StockBakery (prepared food) or StockStable (pet food); tier is a
// settlement::Tier, land a wollay::Biome. Pure hash of key, no rand().
constexpr int StockBakery=40, StockStable=41;
void stockShop(World &,Spawn &,int trade,int tier,int land,bool cold,int level,unsigned key);
// A tiered household counter's spoken trade ("The herbalist"), or nullptr.
const wchar_t *householdShopName(const Creature &);
const wchar_t *householdLine(const World &,const Creature &);
// A tiered household counter's one-line description of its goods, or nullptr.
const wchar_t *householdWares(const Creature &);
int wardRole(const Creature &creature);
int wardActions(const Creature &creature);
const wchar_t *rememberedCustomer(const World &world, const Creature &seller);
const wchar_t *wardLine(const World &world, const Creature &speaker, bool interacting);
// Everyday conversation (ResidentChat.inl). A townsperson's voice and trade are seeded from
// their town, trade and name; voice<0 means the creature is not someone who chats.
enum ChatWork { WorkFolk, WorkGrower, WorkWeaver, WorkWood, WorkBaker, WorkStable, WorkSmith, WorkHerbal,
                WorkTrader, WorkInn, WorkWatch, WorkRoad, WorkLamp, WorkYoung, ChatWorkCount };
enum ChatVoiceKind { Cheerful, Gruff, Shy, Nosy, Worried, Boastful, Wry, Kindly, ChatVoiceCount };
enum ChatTopic { TopicTrade, TopicLife, TopicWeather };
// person: who is speaking (2.2.11 census), so lines and voice suit their age and sex.
struct ChatVoice { unsigned key=0; int voice=-1, work=WorkFolk, townX=0, townY=0; census::Person person; };
ChatVoice chatVoice(const World &,const Creature &);
// acquaintance: 0 stranger, 1 known, 2 friend (uses the traveler's name).
std::wstring chatGreeting(const World &,const ChatVoice &,int acquaintance,const char *traveler,unsigned turn);
const wchar_t *chatTopic(const World &,const Creature &,const ChatVoice &,int topic,unsigned turn);
// Real local news only (the red watch at this town's gate, a legend sighting); empty when none.
std::wstring chatGossip(const World &,const Creature &,const ChatVoice &,unsigned turn);
const wchar_t *chatFarewell(const ChatVoice &,unsigned turn);
const wchar_t *chatPrompt(const ChatVoice &);
void spawnWardResidents(World &world, Zone &zone, const Region::Record &record);
// 2.2.11 town census (TownCensus.h): who a townsperson is (job, age band, sex), from the creature
// alone, the same on the host and every client; valid=false for anyone outside the census.
census::Person townPerson(const World &,const Creature &);
// Host, zone generation (WorldGeneration.cpp, after the looks-and-gear pass, no rand()): a
// revision-7 resident's clothes, tools and age shown from their census record.
void dressCensus(const World &,Spawn &);
void restoreWardCart(World &,Creature &resident,const Zone &origin,const Spawn &);
bool hearWayfarersVigil(World &,Creature &guest,Creature &wayfarer,ServerUpdates &);
void settleWardDispute(World &world, Creature &guest, Creature &speaker, ServerUpdates &out,const Interaction &action);
void wardBarter(World &world, Creature &buyer, Creature &merchant, ServerUpdates &out);
void wardRaindrops(World &world, const Creature &player, int elapsed, ServerUpdates &out);
}
}
