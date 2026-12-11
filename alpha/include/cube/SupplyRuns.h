#pragma once
// Patch 733: a cook's rare supply run (the player, 2026-12-10: "there should also be a rare quest that can
// rarely sometimes appear where when you try to check their menu for food, they'll say that bandits took
// their last shipment of ingredients ... another version of it where they just haven't picked up their
// ingredient delivery ... When you pick it up, it should be like a wooden box/crate of ingredients. It
// shouldn't just sit in your inventory, it should be like something that you carry ... there should be a
// chance you'll encounter bandits on the road back ... You can't fight while holding the box of stuff, so
// you have to put it down to fight them and they try to grab the box").
//
// The host runs it (SupplyRuns.inl, included by RoadAmbush.inl at the end of WollayEcology.cpp); the client
// shows the cook's plea, the carried crate and the way (SupplyRunView.inl). A traveler holds one run at a
// time. The crate is a quest item that lies in the world as an ordinary dropped item and is never put in a
// bag: lifting it (the usual pick-up) puts it in the traveler's arms, and it is set down again with the
// same key. Requests travel as InteractionGiveItem with RequestMark in item.modifier; answers are
// ScarPassage replies:
//   reply = Reply, move = Stage, layer = Kind, position = where the crate (or its source) is,
//   deepest = the creature holding the crate (0: nobody), anchor = cook's spawnSlot x<<32|y, depth = its slot,
//   discoveries = Flags, archiveDone = the coin paid on Done.
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include <list>

namespace cube {
class World;
class Creature;
class Zone;
namespace ambush { namespace supply {
constexpr unsigned RequestMark = 0x53555251u; // "SURQ"
constexpr int Reply = 0x53555250;             // "SURP"
constexpr int CrateId = 40;
constexpr unsigned CrateMark = 0x53550000u;
enum Verb { Ask = 1, Accept, SetDown, Deliver, Abandon, Poll };
enum Kind { NoKind, Stolen, Pickup, PickupFar };
enum Stage { Idle, Offered, Fetch, Carried, Dropped, Taken, Done };
enum Flags : unsigned { ThisCook = 1, Sited = 2, Asked = 4 };
inline bool crate(const Item &i)
{
    return i.category == ItemCategoryQuestItem && i.id == CrateId && (i.modifier & 0xffff0000u) == CrateMark;
}
inline Item crateItem(unsigned serial)
{
    Item i;
    i.category = ItemCategoryQuestItem; i.id = CrateId; i.level = 1; i.modifier = CrateMark | (serial & 0xffffu);
    return i;
}
// Host.
void request(World &, Creature &player, const Interaction &, ServerUpdates &);
// The usual pick-up of a crate: true when it was lifted (the caller marks the zone changed).
bool lift(World &, Creature &player, Zone &, int index, ServerUpdates &);
// The ward routine tells where this cook's town keeps its market and depot.
void seen(World &, const Creature &cook, int role, const plasma::Vector<3, Fixed> &market,
          const plasma::Vector<3, Fixed> &depot, int townX, int townY);
void tick(World &, const std::list<Creature *> &players, ServerUpdates &);
bool robberStep(Creature *, World *, int ms, ServerUpdates *);
} }
}
