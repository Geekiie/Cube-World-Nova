#pragma once
// The overworld places (patch 708). The player, 2026-12-07, of Wollay's video of the dungeons he was building
// ("They're much bigger and more varied"): "Create new dungeons in the overworld for players to explore
// in this style ... Add at least 5 new kinds of dungeons for each overworld biome. When I say dungeon,
// it doesn't have to be like a literal dungeon. Dungeon is just the term for an area of
// interest/quest/place to do cool shit and explore."
//
// Fifty kinds, five for each of the ten kinds of country (roadsurf::Ground): pillared halls under the
// ground with shafts of daylight, a cavern round a lake of lava, glowing caves, flooded cisterns, a
// mine, a foundry, a stepped tomb, a sinkhole, a ruined keep, a hollow giant tree or toadstool, a
// wrecked ship or airship, a spire of crystal, a village in the trees or on stilts, a sunken manor, the
// bones of a great beast, a hedge maze: each in that country's own stone, light, growth and people,
// with its own name ("Halls of Ledor"), a named master and chests. About one open wild zone in
// ten is picked for one. Built per zone from hashes after every older object and spawn (no rand()); the
// shapes live in WildPlaceKit.inl, WildPlaceShapesA.inl, WildPlaceShapesB.inl and WildPlaceKinds.inl.
#include "cube/World.h"
#include <atomic>
#include <string>

namespace cube {
class Zone;
namespace wildplaces {

// Revision-7 living worlds with the market ward; never the menu backdrop.
inline bool active(const World &w)
{
    return w.m_livingGeography && w.m_hasMarketWard && w.m_marketTerritories >= 7 && (w.m_client || w.shownWorld());
}
// The hidden test harness alone ("goto kind k", NOVA_PLAYTEST_UI): one kind, at a site in every zone
// generated from then on, so that each can be looked at in the game. -1 in play.
inline std::atomic<int> harnessKind{-1};
// Host and client zone generation: the zone's place, if it has one (blocks, lights, growth, chests, foes).
void build(World &, Zone &, int level);
// Whether the zone is one the hash picks for a place, and where in it (the land may still refuse it).
bool candidate(const World &, int zoneX, int zoneY, int &x, int &y);
// The lighting pass (World.cpp), for a column of a zone that holds a place: no room of it is left black. The
// daylight down its wells and the glow of its lamps and crystals spread as they do anywhere; this is the dim
// light that every open block of the place has at the least, so its far corners still read.
void illuminate(const Zone &, Field &, int x, int y);
// Client: the place's name and what it is, at a position.
bool place(World &, const plasma::Vector<3, Fixed> &, std::wstring &title, std::wstring &detail);

} // namespace wildplaces
} // namespace cube
