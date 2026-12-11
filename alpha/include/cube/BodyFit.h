#pragma once
// Patch 753 (the player, 2026-12-11, of Old Burrowroot, a keeper 5 blocks wide and 12 tall: "The collision for these
// enlarged boss enemies is a bit too large. I keep getting pushed back too far because of their collision so I
// can't get close enough to hit them."): how a big body holds others off.
//
// Alpha parts two bodies with a square box a block wider than the obstacle's size and a push at 5 x its width over
// the pushed one's width blocks a second. For a man that is right; a keeper five wide turned away a traveler half a
// block short of its side, two blocks short on the diagonal (the box always lies along the world's axes, whichever
// way the body faces), and threw them off at 26 blocks a second for as long as they overlapped, a third of a block
// to more than a block past the box every step.
//
// A square body at least two blocks wide now holds a smaller one off with a round footprint and no margin, and the
// push only takes the smaller one back out to that footprint (never past it). A dungeon body's footprint is the
// one measured from its own parts where a traveler meets it (DungeonBodyFit.h, never wider than its box); any other
// big body's is half its width. Long bodies (the titan, the whale, the serpent) and everything under two blocks keep
// Alpha's box and push. Synced data only, so the host and every client part bodies alike.
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/DungeonBodyFit.h"
#include "cube/DungeonBossRuntime.h"
#include <algorithm>

namespace cube { namespace body_fit {

constexpr float BigBody = 2.f;      // blocks wide: from here a body has a round footprint
constexpr float PushSlowest = 5.f;  // blocks a second the smaller body is taken back out, at least
constexpr float PushFastest = 14.f; // and at most (Alpha: 5 x obstacle width / own width, 26 for a keeper)

// A dungeon body's measured row, or null (an Alpha person of a roster, or no dungeon body at all).
inline const dungeon_bosses::Fit *of(const Creature &c)
{
    const dungeon_bosses::Body *body = dungeon_bosses::bodyOf(c);
    return body && body->shape.own ? &dungeon_bosses::fitOf(*body) : nullptr;
}

// The radius of the round footprint `obstacle` holds a body `pushedWidth` wide off with; 0: Alpha's box.
inline float footprint(const Creature &obstacle, float pushedWidth)
{
    const auto &e = obstacle.m_entityData;
    const auto &size = e.appearance.size;
    if (e.hostilityType == HostilityAttackableObject || size[0] != size[1] || size[0] < BigBody ||
        !(pushedWidth < size[0]))
        return 0.f;
    const dungeon_bosses::Fit *fit = of(obstacle);
    return size[0] * .5f * (fit ? float(fit->foot) * .01f : 1.f);
}

// How far this step takes a body `width` wide back out of a footprint it stands `depth` blocks inside.
inline float pushOut(float depth, float seconds, float obstacleWidth, float width, bool stunned)
{
    const float speed = std::clamp(5.f * obstacleWidth / (std::max)(width, .1f), PushSlowest, PushFastest);
    return (std::min)(depth, seconds * speed) * (stunned ? .1f : 1.f);
}

// A treant's head is the upper half of its trunk: it rides with the chest instead of turning on a neck
// (Animation.cpp; DungeonBodyFit.h trunk).
inline bool trunkHead(const Creature &c)
{
    const dungeon_bosses::Fit *fit = of(c);
    return fit && fit->trunk;
}

}} // namespace cube::body_fit
