#pragma once
// 2.2.8: land and underground creatures keep out of open water.
//
// Alpha let every walker wander, chase or path straight into a lake and then paddle about it for
// the rest of its life (the player found the Foundry Warden, a cave golem, swimming in a lake). Fish,
// sharks, frogs, crabs, turtles, ducks, crocodiles, the amphibious peoples, fliers and the field
// species of the wetland and the locks keep Alpha's behaviour. Server-side only; one or two block
// reads per hostile walker per update, no scans.
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/Spawn.h"
#include "cube/World.h"
#include "cube/Fieldcraft.h"
#include <cmath>

namespace cube { namespace shore {

inline bool waterRace(int race)
{
    switch (race) {
    case RaceLizardmanMale: case RaceLizardmanMale + 1: case RaceFrogmanMale: case RaceFrogmanFemale:
    case RaceTurtle: case RaceFrog: case RaceDuckbill: case RaceCrocodile: case RacePenguin: case RaceCrab:
    case RaceSeaCrab: case RaceSapphireFish: case RaceLemonFish: case RaceSeahorse: case RaceShark:
    case RaceLanternFish: case RaceMawFish: case RacePiranha: case RaceBlowfish:
        return true;
    default:
        return false;
    }
}

// Field species of the locks and rivers (20-29) and the wetland (60-69) live by water.
inline bool waterKind(const plasma::Vector<3, int> &tag)
{
    const int kind = fieldcraft::kind(tag);
    return (kind >= 20 && kind <= 29) || (kind >= 60 && kind <= 69);
}

inline bool landBound(int hostility, int race, int flags, const plasma::Vector<3, int> &tag)
{
    if (hostility != HostilityEnemy) return false;
    if (flags & ((1 << AppearanceFlagFish) | (1 << AppearanceFlagFlying))) return false;
    return !waterRace(race) && !waterKind(tag);
}

inline bool landBound(const Creature &c)
{
    const auto &e = c.m_entityData;
    return landBound(e.hostilityType, e.race, e.appearance.appearanceFlags, e.questZone);
}

// What the ground is under a foot set down at (x, y): water when the first non-air block within
// three blocks below the feet is water.
inline bool wetUnder(World &w, int x, int y, int feet)
{
    for (int z = feet; z >= feet - 3; --z) {
        const int type = w.getBlock(x, y, z, nullptr).blockType();
        if (type == BlockAir) continue;
        return type == BlockWater;
    }
    return false;
}

// After behaviours and path following, before physics. A land-bound walker on dry ground does not
// step into water (it stops at the shore and still fights from there; CombatBehavior gives up a
// pursuit it cannot finish after 20 s). One already in water, with nobody to fight, swims back to
// where it belongs.
inline void hold(World &w, Creature &c)
{
    if (!landBound(c)) return;
    auto &e = c.m_entityData;
    const float ax = e.acceleration[0], ay = e.acceleration[1];
    if (e.flags & (1 << CreatureFlagInWater)) {
        if (!c.m_aggro.empty()) return;
        const float dx = float(e.origin[0] - e.position[0]), dy = float(e.origin[1] - e.position[1]);
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d > 1.5f) {
            e.acceleration[0] = dx / d * 10.f;
            e.acceleration[1] = dy / d * 10.f;
        }
        return;
    }
    const float push = ax * ax + ay * ay;
    if (push < .01f) return;
    const float n = 1.f / std::sqrt(push), reach = e.appearance.size[0] * .5f + 1.2f;
    const int x = (int)std::floor(float(e.position[0]) + ax * n * reach);
    const int y = (int)std::floor(float(e.position[1]) + ay * n * reach);
    const int feet = (int)std::floor(float(e.position[2]) - e.appearance.size[2] * .5f + .1f);
    if (wetUnder(w, x, y, feet)) {
        e.acceleration[0] = 0;
        e.acceleration[1] = 0;
    }
}

// A land-bound spawn whose place is open water is not created there (its slot waits and retries).
inline bool drowned(World &w, const Spawn &s)
{
    if (!landBound(s.hostilityType, s.race, s.appearance.appearanceFlags, s.questZone)) return false;
    const int x = (int)std::floor(float(s.position[0])), y = (int)std::floor(float(s.position[1]));
    const int z = (int)std::floor(float(s.position[2]));
    return w.getBlock(x, y, z, nullptr).blockType() == BlockWater &&
           w.getBlock(x, y, z + 1, nullptr).blockType() == BlockWater;
}

}}
