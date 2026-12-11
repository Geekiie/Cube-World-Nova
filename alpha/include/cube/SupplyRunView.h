#pragma once
// Patch 733: a cook's supply run, client side (SupplyRuns.h; SupplyRunView.inl, included by
// CookGiveView.inl). The cook's plea and the run's state on the cook's card, the crate in the traveler's
// arms (no attacks or skills while it is carried; the pick-up key sets it down), and the way on the map.
#include "cube/ServerUpdates.h"
#include <map>
#include <vector>

namespace cube {
class GameController;
class Creature;
namespace supply_view {
// What the cook answered when asked for the menu (cook_give's card shows it).
struct Answer { bool given = false; int stage = 0, kind = 0; unsigned flags = 0; plasma::Vector<3, Fixed> at{}; };
bool carrying();                                   // the crate is in this traveler's arms
// Who has the crate in their arms (the traveler, or a thief making off with it). Header-only so the pose
// (Animation.cpp) needs nothing of the view.
inline std::map<long long, bool> &arms() { static std::map<long long, bool> value; return value; }
inline bool carriedBy(long long creature) { const auto &all = arms(); return !all.empty() && all.count(creature) != 0; }
void receive(GameController &, const ServerUpdates::ScarPassage &);
void update(GameController &);                     // every frame
void close();                                      // the world is left
void ask(GameController &, const Creature &cook);  // "what's cooking?": the answer follows (answer())
const Answer &answer();
void accept(GameController &, const Creature &cook);
void abandon(GameController &);
void setDown(GameController &);
bool forCook(GameController &, const Creature &);  // carrying this cook's crate: R hands it over
void deliver(GameController &, const Creature &cook);
std::vector<plasma::Vector<4, int>> markers();      // the run's place on the map (GuildBoardView.inl)
std::wstring plea(GameController &, const Creature &cook, const Answer &);
std::wstring status(GameController &);
}
}
