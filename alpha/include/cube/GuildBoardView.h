#pragma once
// 2.2.8 guild notice board, client side (GuildBoardView.inl, included by GameControllerRender.cpp).
// The host sends each traveler their board (TownGuild.cpp postBoard) while they stand near it;
// the papers are drawn on the board with a picture of each job's subject, and R on a paper opens
// a job card in the menu style (NovaFrame.h) with Accept and Close.
#include "cube/ServerUpdates.h"
#include "cube/Zone.h"
#include "plasma/Matrix.h"
#include <string>

namespace cube {
class GameController;
class Creature;
namespace guild_board {
// A Notice or Standing passage from the host; true when it was one (the caller skips it).
bool receive(GameController &, const ServerUpdates::ScarPassage &);
// Draws a notice paper in the world; true for every board fixture (the table model is not drawn).
bool drawFixture(GameController &, const Zone::ObjectState &, float distanceSquared, float fadeEnd, float fadeStart,
                 const plasma::Matrix<float> &view, const plasma::Matrix<float> &projection,
                 const plasma::Vector<4, float> &tint);
bool fixture(int tag);
std::wstring label(GameController &, const Zone::Object &);
// R on a fixture: opens the card (a notice) or reads the way (a fingerpost).
void use(GameController &, const Zone::Object &, const plasma::Vector<3, int> &id);
bool cardOpen();
bool key(GameController &, unsigned char key);
bool click(GameController &);
void drawCard(GameController &);
// A townsperson's directions to their town's guild hall (empty where the town has no front desk).
std::wstring way(GameController &, const Creature &speaker, int townX, int townY);
// 2.2.11 (GuildMenuView.inl): the hall's talk menu, the guild journal and the rank emblem.
// R on a hall's clerk or desk keeper: opens the talk menu (true) instead of the old two-press talk.
bool openTalk(GameController &, Creature &speaker);
// Patch 733: a wild order herb (roadside vervain ... marsh saffron) the traveler has no use for is not
// shown or offered: it is there only while a held guild order or a known pattern asks for it.
bool herbHidden(GameController &, const Zone::ZoneItem &);
bool menuOpen();
bool fieldReading();
void fieldWheel(GameController &,int delta);                                   // the talk menu or the journal is up (the pointer shows)
bool menuKey(GameController &, unsigned char key); // their keys, and the journal key ("quests")
bool menuClick(GameController &);                  // their clicks
// 2.2.12: the Esc menu bar's Guild jobs icon (NovaMenuBar.h) opens the journal, as the "quests" key does.
void openJournalMenu(GameController &);
void drawMenus(GameController &);                  // the talk menu, the journal, the HUD's rank emblem
// A guild line from the host while the talk menu is open is written in the menu (true) and not as a
// speech bubble.
bool menuLine(GameController &, const ServerUpdates::ScarPassage &);
// The traveler's rank on the one guild roll (0 Copper .. 4 Mithril; -1 when not on it or not known),
// and the jobs paid since signing, for the character sheet.
int rank();
int jobsDone();
// 2.2.16: sets the map's journal markers from the guild's work and the leads being looked into (TownRumors.h).
void refreshMarkers(GameController &);
}
}
