#pragma once
// 2.2.39: lifeways. Three things a traveler's life is remembered by, all inside the one world
// (no modes, no new screens):
//
// The mortal journey. A character can swear it on the creation screen, or later at a keeper with
// the oath token (LivingLegacy.h). From then on death is final for that character in every world
// it walks: the host marks its life Vowed when it arrives (the Sync interaction carries the oath),
// the existing wound, carry, vigil and last-stand rules apply, and a fall leaves the gravestone
// and journal other travelers find, now with an epitaph naming what the traveler was known for.
// The character card shows the oath seal; a fallen (or settled) mortal shows the stone instead and
// can no longer be taken into a world. The ribbon and keepsake still pass to a successor.
//
// Epithets. What a traveler does most earns a title shown on the card and noticed by townsfolk:
// Angler (fish landed), Wayfinder (lands explored), Delver (underground ground charted),
// Myth-keeper (journals, legends and stories gathered), Bard (sets played for an audience).
//
// The wandering musician. The reed pipe, a lute and a hand drum. Away from people they play the
// pipe's short phrase (which still calms animals and answers star vaults). Where there are
// listeners - townsfolk, an inn in the evening, a campfire - the tool key strikes up a set: eight
// beats round a ring of small cubes over the player's head, each tap judged against its beat.
// Townsfolk walk over, face the player, dance, and toss a few coins once a day each; locals know
// and teach their own region's song (the same songs keepers teach and star vaults answer).
#include "cube/LifewayRecord.h"
#include "cube/ServerUpdates.h"
#include <string>

namespace plasma { template<typename T> class Matrix; }
namespace cube {
class GameController; class World; class Creature; class BytesIO; class Zone;
struct Interaction; struct ServerUpdates; struct Item;
namespace lifeway {
constexpr int PerformBegin=218, PerformEnd=219;      // Interaction types, client to host
constexpr int LuteNote=0x4e60, DrumBeat=0x4e61;      // sound ids
constexpr unsigned SyncTag=0x4c570000u;              // legacy::Sync homeRevision word
constexpr int SyncSworn=1, SyncFirstDay=2;
constexpr unsigned TrailerTag=0x3159574cu;           // "LWY1"
enum Instrument { NoInstrument=0, Pipe, Lute, Drum };
constexpr int ConcertPage=0x4c570701, HeardSetPage=0x4c570702;
constexpr int Beats=8;
inline int beatMs(int instrument) { return instrument==Drum?400:instrument==Lute?520:470; }

int instrument(const Item &special);
const wchar_t *titleName(int title);            // "Angler"
const wchar_t *songName(int song);              // "marsh"
int voice(int instrument);                      // the sound an instrument plays
float notePitch(int instrument,int song,int beat);
Record *record(Creature &);
const Record *record(const Creature &);
bool ended(const Creature &);                   // a mortal journey that has ended (fallen or settled)
int title(Creature &);                          // refreshes the earned epithet and returns it
unsigned syncWord(const Creature &);            // for legacy::Sync

// Character trailer (Serializer.cpp).
bool worthSaving(const Record &);
void write(BytesIO &, const Record &);
void read(BytesIO &, Record &);

// Both sides: the host's legacy Signal seen for a creature with player data (LivingLegacy receive).
void sawPhase(World &, Creature &, int before, int after);

// Host.
void command(World &, Creature &, const Interaction &, ServerUpdates &);
void tick(World &, Creature &, int elapsed, ServerUpdates &);
bool listen(World &, Creature &, int elapsed, ServerUpdates *);

#ifndef CUBE_SERVER
void frame(GameController &, int milliseconds);
// The instrument in the special slot: a set at a venue. Returns true when the tool key belongs to
// the set (the caller then leaves the pipe's phrase alone); *offer gets the tool prompt.
bool perform(GameController &, bool tap, bool clearAim, std::wstring *offer);
bool performing(const GameController &);
void draw(GameController &, Creature &, const plasma::Matrix<float> &view);
void farewell(GameController &);                // 2.2.222g: one townsperson wishes a leaving traveler well
bool greet(GameController &, Creature &);       // a townsperson notices the traveler's epithet or oath
bool ownEcho(const GameController &, int sound, float x, float y, float z);
void heardSet(GameController &,const ServerUpdates::ScarPassage &);
void heardPage(GameController &, int reply,int first,int second=0);
void lesson(GameController &, const Creature &teacher);
std::wstring epitaph(const Creature &marker);   // a gravestone's carved line (empty without one)
#endif
}
}
