#pragma once
// 2.2.15 town rumours (the player, 2.2.14: "you should have quest markers above npc's that have
// information on overworld dungeons and stuff you can go to").
//
// A few townspeople of a revision-7 town (seeded from the census: most scouts and wayfarers, some
// innkeepers, guards, merchants and elders, the odd villager; about one to three a town) know of
// real places out in the country: Alpha's dungeon sites (Region records: mountain holds, forest
// temples, caves, ruins, castles, islands...), wild enemy camps (WildCamps.h), great falls
// (Waterfalls.h), sea ports (RegionalFreight.h) and the floating islands (WollayHeights.cpp). Every
// lead is checked against the real record or site function on the host before it is offered.
//
// Host (TownRumors.inl, compiled at the end of Fieldcraft.cpp):
//   - step: once a second, for each traveler, every lead-bearer within 44 blocks: a RumorMark passage
//     (count, told-today flag) and one RumorLead passage per lead not yet told to that traveler,
//     resent when it changes and every 20 s;
//   - ask (InteractionRumor): a traveler asked "Heard of anything out there?": the lead is checked
//     again, recorded as told (per traveler seal, nova/rumors/told/v1/<seal>) and a RumorTold passage
//     goes to that traveler only, whose client marks the place on the map. One lead per teller per
//     traveler per game day.
// Client (TownRumorsView.inl, GameController.cpp): keeps what the host sent, hides leads the
// traveler already knows from the map, offers the topic, draws the marker over the speaker's head
// (a gold "!" while they have something new; a grey "?" when they told you something today and
// still know more; nothing once everything is told or already known).
#include "cube/Creature.h"
#include "cube/Interaction.h"
#include "cube/World.h"
#include "cube/WollayLands.h"
#include "cube/WollayResidents.h"
#include <list>
#include <string>
#include <vector>

namespace cube {
struct ServerUpdates;
class GameController;
class Sprite;
namespace rumors {

constexpr InteractionType InteractionRumor = static_cast<InteractionType>(27);
// ScarPassage replies (host to one traveler).
constexpr int RumorMark = 0x52554d00, RumorLead = 0x52554d01, RumorTold = 0x52554d02;
inline bool reply(int r) { return r >= RumorMark && r <= RumorTold; }

enum LeadKind { Dungeon, Camp, Falls, Port, Sky, LeadKinds };
// x, y: the place (a dungeon's record centre, a camp's zone centre, the lip of a fall, the end of a
// port's pier, the middle of an island cluster); z its height; detail: dungeon record kind | style<<8,
// camp faction, falls 1 when a cave lies behind the sheet, port tier, sky 0.
struct Lead { int x = 0, y = 0, z = 0, kind = -1, detail = 0; };

constexpr float MarkerRange = 40.f;   // the marker shows within this many blocks
constexpr float ScanRange = 44.f;     // the host keeps a traveler's nearby bearers current within this

inline bool world(const World &w) { return w.m_livingGeography && w.m_marketTerritories >= 7 && !w.getName().empty(); }

// A townsperson of the census (household or ward resident) in a town record.
inline bool resident(const Creature &c)
{
    const int tag = c.m_entityData.questZone[2], family = tag & 0xffff0000;
    // 2.2.16: a ward merchant or smith who remembers a customer carries a seller tag (HouseholdOrders.h
    // SellerTag) instead of the ward's; wardRole still knows them (Thalmi Hamlet's Mara was left out).
    return family == 0x484f0000 /* HouseholdOrders.h FamilyTag */ || wollay::wardRole(c) >= 0;
}
inline unsigned mix(unsigned h)
{
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16);
}
inline unsigned personKey(const World &w, long long id)
{
    return mix(unsigned(w.m_generationSeed) ^ 0x52554d52u ^ unsigned(id) * 0x9e3779b9u ^ unsigned(id >> 32) * 0x85ebca6bu);
}
// How many leads this person carries (0: none). A pure function of the world seed, the creature id
// and its census record, so host and every client agree.
inline int carried(const World &w, const Creature &c)
{
    const auto &e = c.m_entityData;
    if (!world(w) || e.hostilityType != HostilityFriendlyNpc || e.hp <= 0 || !resident(c)) return 0;
    const wollay::census::Person p = wollay::townPerson(w, c);
    if (!p.valid) return 0;
    // Percent chance and most leads. A ward has one scout, wayfarer, keeper, guard and merchant;
    // with the households' elders and the odd villager a town averages about two bearers.
    int chance = 2, most = 1;
    switch (p.job) {
    // 2.2.16 (2.2.15 pass: no marker seen in Thalmi Hamlet): the ward's scout and wayfarer always
    // know of somewhere, so every town with a ward has at least one bearer; the inn keeper mostly.
    case wollay::census::Scout: case wollay::census::Wayfarer: chance = 100; most = 3; break;
    case wollay::census::Innkeeper: chance = 60; most = 2; break;
    case wollay::census::Guard: chance = 25; most = 2; break;
    case wollay::census::Merchant: chance = 25; most = 2; break;
    case wollay::census::Hauler: case wollay::census::Porter: case wollay::census::Ostler: chance = 6; most = 1; break;
    default: break;
    }
    if (p.age == wollay::census::Elder && chance < 12) { chance = 12; most = 2; }
    const unsigned h = personKey(w, c.m_id);
    if (h % 100u >= unsigned(chance)) return 0;
    return 1 + int((h >> 8) % unsigned(most));
}

// ---- host (TownRumors.inl) ----
void step(World &, const std::list<Creature *> &players, ServerUpdates &);
void breakExchange(World &,const Creature &,const std::list<Creature *> &players,ServerUpdates &);
void ask(World &, Creature &traveler, const Interaction &, ServerUpdates &);
// 2.2.17 (freezes): the zone generation thread's part. A town's place list (25 records' dungeons, ports,
// falls, camps and sky cells, with their surface samples) is surveyed here, one town a call, never on the
// frame; step and ask only read the finished lists and ask for missing or stale ones. Also evaluates the
// great falls sites the frame asked for (Waterfalls.h).
void service(World &);

// ---- client (TownRumorsView.inl, GameController.cpp) ----
// A passage from the host for this traveler; true when it was one of ours.
bool receive(GameController &, int reply, long long npc, const plasma::Vector<3, Fixed> &at, int move, int layer,
             long long depth, unsigned discoveries);
// 0 no marker, 1 something new to tell (gold "!"), 2 told you something today and knows more (grey "?").
int marker(GameController &, const Creature &);
std::wstring overheardPlace(const Lead &);
// The topic for the talk menu: false when this person has nothing to say about the country. answer
// is their line; x, y the lead (x < 0: nothing new today, the answer says so).
bool topic(GameController &, const Creature &, std::wstring &answer, int &x, int &y);
// The traveler asked: sends InteractionRumor for the lead at x, y.
bool asked(GameController &, const Creature &, int x, int y);
// The voxel sign drawn over the head (1 gold "!", 2 grey "?").
Sprite *glyph(GameController &, int state);

// ---- 2.2.16 (the player, 2.2.16 dev): the townsfolk's talk, the leads as quests ----
// "its weird that the text for these npcs shows up in a big pop up instead of appearing above their heads like
// it normally does for every other npc. The text options I select can still be in there own pop-up but I want
// the background to be slightly transparent"; "After the dialogue where he says that theres a thing in an
// area, it should give the quest pop up to go checkout where the people went missing or something and then the
// player will find out what it is. Not all quests should be like this though ... some npcs could have more info
// or less info about the quest."
// - A townsperson with topics (LocalConversation.inl) speaks every line above their head as everyone else
//   does; the topics stand in a glass card of their own (drawTalk).
// - Each lead is told one of three ways, fixed per teller and place: plainly (named, the way and the steps;
//   it goes on the map at once), as a story (a hint of what it is, the way and the steps), or as a whisper
//   (only the way, and a long walk). A story or a whisper is offered as a lead to look into: Accept puts it
//   in the journal (K) with a marker where it lies, without saying what it is; walking up to the place shows
//   it, and only then does it go on the map as what it is. Declining leaves it untold, to be asked again.
// - Leads looked into are kept per character and world (the character database).
struct Investigation {
    int x = 0, y = 0, z = 0, kind = -1, detail = 0, day = 0;
    std::wstring title, told, from; // the journal's title, the teller's words, who told it (and where)
};
struct Followed {
    Investigation lead;
    plasma::Vector<3,int> landmark{0,0,0};
    int arrived=0;
};
bool followedCount(GameController &,int &);
bool followedAt(GameController &,int index,Followed &);
const std::vector<Investigation> &investigations();
void forget(GameController &, int index); // the journal's "Forget it"
// Per frame on the client: loads the saved leads for this character, shows a place when the traveler
// reaches it, and keeps the journal's markers.
void watch(GameController &);
// The talk card (LocalConversation.inl's topics, or the lead's offer): open, whose it is, drawn, its keys.
bool talkOpen();
long long talkSpeaker();
void drawTalk(GameController &);
bool talkKey(GameController &, unsigned char key);
// The lead at x, y as this teller tells it: true when it is a story or a whisper, offered as a lead to look
// into (title and where fill the offer card); false when it is told plainly.
bool offerOf(GameController &, const Creature &, int x, int y, std::wstring &title, std::wstring &where);
// The traveler took it: into the journal with its marker, and InteractionRumor to the host (asked).
const wchar_t *lookInto(GameController &, const Creature &, int x, int y, const std::wstring &told);
// The leads' markers ({x, y, z, 0}) for the map, merged with the guild's (GuildBoardView.inl).
std::vector<plasma::Vector<4, int>> leadMarkers();
}
}
