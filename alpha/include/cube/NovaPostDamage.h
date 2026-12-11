#pragma once

namespace cube {
class World;
class Creature;
struct HitPacket;
}

namespace nova {
// After committing an actual hit to a target's HP, forward its original HP
// and source metadata to the same observers as an engine-applied hit.
void damageApplied(cube::World &world, cube::Creature &target, const cube::HitPacket &hit, float hpBefore);
}
