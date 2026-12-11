#pragma once
// Patch 740: the colosseum, on the traveler's side (ArenaGames.h says what it is; src/cube/ArenaView.inl draws
// it, included at the end of GameControllerRender.cpp). The Arena Master opens the arena's screen at once: the
// bouts on the left with the travelers who can be challenged, what the chosen one asks and pays on the right.
// A challenge from another traveler comes as a card of its own (Accept, Decline). While a bout or a duel runs
// the banners over the sand say what is happening.
#include "cube/ServerUpdates.h"
namespace cube {
class GameController;
class Creature;
namespace arena_view {
bool master(const Creature &);                 // the Arena Master of a grand capital's colosseum
void open(GameController &, Creature &master);
void forget();                                 // leaving the world: nothing of the sand is kept
bool isOpen();                                 // the screen or a challenge's card (the cursor is shown)
bool key(GameController &, unsigned char key);
bool click(GameController &);
void reply(GameController &, const ServerUpdates::ScarPassage &);
// Every frame in play: the screen, the card, the banners, and the word to the host when the last blow lands.
void draw(GameController &);
}
}
