#pragma once
// Patch 712: the waystone menu and the teleport between a town's dungeon floors (Waystones.inl is the host's
// side). Client only; drawn by WaystoneView.inl (included by GameControllerRender.cpp) with the menus' own
// NovaSkin pieces. A touch on a woken stone brings its page (town_depths::WaystonePage): the list of the town
// above and every floor, and the chart of the floor selected. Choosing one closes the menu and channels for a
// moment (rings and light round the traveler, rising sounds); then the choice goes to the host, the screen
// whites out, and the arrival (town_depths::WaystoneArrive) sets the traveler down by that floor's stone.
#include "cube/ServerUpdates.h"
namespace cube {
class GameController;
namespace waystones {
void open(GameController &, const ServerUpdates::ScarPassage &page);
void arrive(GameController &, const ServerUpdates::ScarPassage &cue);
void close();
bool isOpen();
// Patch 759: the channel before a teleport is running; the walking keys are idle meanwhile
// (GameControllerMovement.cpp) so moving no longer breaks it.
bool channelling();
bool key(GameController &, unsigned char key);
bool click(GameController &);
// The menu while open, and the channel, the white-out and the arrival while they run (every frame in play).
void draw(GameController &);
// A lit stone's idle light, from the object draw (now and then a mote rises from its shard).
void idle(GameController &, const plasma::Vector<3, Fixed> &stone);
}
}
