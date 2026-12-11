#pragma once
// Patch 713 (the player, 2026-12-08: "I still hear those stupid ambience sound effects that sound like things breaking
// or something ... Idk what they're supposed to be"). The knocks, clanks and drops of things at work (a smith's
// hammer, a camp's quartermaster, an old lift's drum and settling stone, a fire's crackle) reached the listener
// through walls and floors with nothing in sight making them. Such a sound is heard only from a source the
// listener can see: within reach and with open air between (the last two and a half blocks may be the source's own
// frame), or at arm's length.
#include "cube/GameController.h"
#include <cmath>
namespace cube::plain_sight {
inline bool heard(GameController &g, const plasma::Vector<3, Fixed> &at, float reach)
{
    if (!g.m_player) return false;
    const auto ear = g.m_player->sightPosition();
    const plasma::Vector<3, float> toward(at - ear);
    const float distance = std::sqrt(toward.squaredLength());
    if (distance >= reach) return false;
    return distance <= 4.f || g.m_world.rayLength(ear, toward * (1.f / distance), distance, false, false) >= distance - 2.5f;
}
}
