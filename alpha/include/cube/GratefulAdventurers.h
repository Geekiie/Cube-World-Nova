#pragma once
// 2.2.225 (the player): a friendly adventurer out in the world who is in a hard fight (outnumbered, or facing
// foes above their level, or worn low) and is helped through it by a traveler sometimes thanks them and
// presses a few coins or a piece of gear into their hands. An easy fight earns nothing.
//
// Host (GratefulAdventurers.inl, ticked with the road stories every 500 ms): watches every friendly
// non-player fighter the wild's foes have threat on; a fight is hard while the foes on that fighter
// outnumber the friends beside them, while one stands two levels above them, or while they are under a
// third of their life. Each traveler who has threat on those foes helped. Three seconds after the last
// foe falls, the fighter (if alive and the fight was hard) thanks the nearest helper about half the time,
// at most once a day each: coins scaled to the level, or one time in three a weapon or armour piece,
// dropped for that traveler. The rival companies, the beset caravans and wanderers keep their own
// thanks (RoadStories, WildStories).
// Client: the reply below speaks the thanks over the fighter (GameController, hear).
#include <list>

namespace cube {
class World;
class Creature;
class GameController;
struct ServerUpdates;
namespace grateful {
constexpr int Reply = 0x47524154; // GRAT
enum Gift { Coins = 1, Gear = 2 };
void tick(World &w, const std::list<Creature *> &players, ServerUpdates &out);
}
}
