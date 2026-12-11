// Patch 714 (the player, 2026-12-08: "make a lot of enemies stop running away when you first hit them. Or like make
// them just a tiny bit slower so I can at least catch up to them").
//
// Alpha moves every creature at 6 blocks a second and doubles that when it runs, so anything that ran from a
// traveler (who walks at 6) left at about twice their speed and could not be caught. Whatever runs AWAY now runs
// at 5.1: a farm animal or a bird startled or struck (WollayEcology's alarm, FoeTactics' prey), a wild animal
// fleeing a hunter (WildHunts), and a cowardly fighter breaking off when badly hurt (FoeTactics' Flee phase).
// Closing in, circling and backing off inside a fight keep their own speeds. Fliers keep their flight.
// Used by WorldUpdate (the speed a creature's own acceleration is held to) and World::followPath.
#pragma once
#include "cube/Creature.h"
#include "cube/CreatureIds.h"

namespace cube {
namespace flee_pace {
constexpr unsigned char TacticsFleePhase = 9; // foe::Flee, and
constexpr unsigned char EngagedFlag = 4;      // foe::Engaged (FoeTactics.inl asserts both)
constexpr float Run = 5.1f;                   // blocks a second

inline bool running(const Creature &c)
{
    const auto &e = c.m_entityData;
    if (e.hostilityType != HostilityEnemy || e.hp <= 0.f || (e.appearance.appearanceFlags & (1 << AppearanceFlagFlying)))
        return false;
    return c.m_wildRunning || ((c.m_foe.flags & EngagedFlag) && c.m_foe.phase == TacticsFleePhase);
}
inline float cap(const Creature &c, float speed) { return speed > Run && running(c) ? Run : speed; }
}
}
