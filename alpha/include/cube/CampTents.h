#pragma once
// 2.2.18 (the player: "Make it so I can sleep in the tents at camp sites, not just the bed rolls"): an
// untagged camp tent (Alpha's camps, World::placeCamp, the orc and desert wild camps) is a bed like a
// bedroll: R lies the traveler down on the tent's floor mat, under the canvas, and the same rules hold
// (World::update: while a traveler sleeps the clock runs SleepClockAcceleration times faster and the
// sleeper regains 5 % of their health a second; moving, a hit or a stun gets them up).
// Tagged tents keep their own systems: the traveler's own camp tent (TravelCamp.h, its keepsake ties
// in occupantId) and any other fitting with a tag in unused38.
#include "cube/Zone.h"

namespace cube { namespace camp_tents {
inline bool sleepable(const Zone::ObjectState &o) { return o.type == StaticObjectTent && o.unused38 == 0; }
// The height above the object's base that a sleeper lies at: a bed's top, or the tent's floor (its
// model's mat is one voxel of eleven in three blocks).
inline float bedHeight(const Zone::ObjectState &o) { return sleepable(o) ? .3f : o.size[2]; }
} }
