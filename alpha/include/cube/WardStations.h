#pragma once
// 2.2.6: working stations for fittings the ward draws as models (Zone::Plant), which the
// interact key cannot reach on their own. Each gets an invisible Zone::Object at its spot
// (WollayWard.cpp furnish, revision-7 towns): the inn's road map is a reading desk that
// opens the map and copies the country round the town onto it; the inn's stew pot is a
// cooking station (type StaticObjectCampfire, so Alpha's crafting check, the Cooking tab and
// the warmth by a fire all apply). Renderers skip the object (the model is already drawn),
// and it does not block walking, so the keeper's place at the pot stays free.
namespace cube { namespace wollay {
constexpr int WardStationMark=0x57530000, InnRoadMapDesk=0x57530001, InnStewPot=0x57530002;
inline bool wardStation(int tag) { return (tag&0xffff0000)==WardStationMark; }
} }
