#pragma once
// Patch 725 (the player: "Can you shrink the horses a bit and remake the 3d model. They look wonky, and the legs
// also break when they walk."): legs that swing from the hip.
//
// Alpha walks a four-legged creature by turning each foot about the middle of the creature and then, by
// the same angle, about the foot's own middle. On Alpha's own animals the feet are short stubs under a
// round body and that reads as trotting. The wild horse and the deer (WollayEcology.cpp meadowBody)
// stand on long legs: turned about their middles the tops came out through the back and belly while
// the hooves swung the other way, and turned about the creature's middle the fore and hind legs rose
// and sank by a third of their length. Their legs hang from a joint at the top of the leg's model
// instead, which stays where the standing pose puts it inside the body, and swing a little less far.
// Drawing only: nothing here is simulated, saved or sent.
#include "Nova.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include <algorithm>

namespace cube::meadow_gait {
// The creature stands on the meadow bodies' long legs.
inline bool jointed(const Creature::Appearance &a)
{
    if (!(a.appearanceFlags & (1 << AppearanceFlagQuadruped)) || a.feetModel < 0) return false;
    // -2: not looked up yet; -3: the pack has no such model.
    static int horse = -2, deer = -2;
    if (horse == -2) horse = nova::modelSlot("zz-nova-fieldcraft", "meadow-horse-hoof.cub", -3);
    if (deer == -2) deer = nova::modelSlot("zz-nova-fieldcraft", "meadow-fawn-hoof.cub", -3);
    return a.feetModel == horse || a.feetModel == deer;
}
// The leg's angle about its hip for Alpha's foot swing (degrees, forward positive).
inline float swing(float degrees) { return (std::clamp)(degrees * .8f, -30.f, 32.f); }
}
