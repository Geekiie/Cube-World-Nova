#pragma once
// Patch 748: poison that hurts (the player: "when you get poisoned, your character does turn green, but their
// health doesn't go down at all. Fix that. Poison should bypass armor defense and do small tick damage").
//
// Alpha's poison (BuffPoisoned, strength = a tenth of the blow that laid it) ticked through
// World::attackCreature as a magical blow of its source, so the target's resistance was taken off every
// tick and a tick that small always came to nothing; a block, a roll, a guard's recovery or a truce
// voided it too, and each new ambush stacked another buff. Now:
//  - a tick is a hit of its own (World::applyHit, as hot ground is), every TickMs of the world's clock, so no
//    armour, resistance, block or dodge stands between the poison and the health it eats, and renewing a
//    poison cannot postpone its ticks;
//  - on a traveler or a pet a tick is a small share of their health whatever laid it (TenderLow..TenderHigh of
//    the maximum), and a poison lasts at least TenderMs, so an untreated one costs about 7% to 19% of the
//    health bar; on anything else a tick is the buff's strength (at least 1), four of them from a traveler's
//    own poisoned blade or burning spell;
//  - a creature carries one poison: a new one renews it (the longer time, the stronger dose);
//  - the Antidote (Elixirs.h) ends it and lets no new one take hold.
#include "cube/Elixirs.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/BuffPacket.h"
#include "cube/HitPacket.h"
#include "cube/ParticleIds.h"
#include "cube/ServerUpdates.h"
#include <algorithm>
#include <iterator>

namespace cube { namespace venom {
constexpr int TickMs = 800, TenderMs = 10000;
constexpr float TenderLow = .006f, TenderHigh = .016f;
// A tick's hit packet carries this where a blow carries its action lock (only a positive lock is ever
// applied), so a screen knows it for a poison's bite: a number and nothing else, no flash, shove or shake.
constexpr int TickMark = -748;
inline bool tick(const HitPacket &hit) { return hit.actionLockTime == TickMark; }

// Travelers and their pets: a poison is sized to their own health.
inline bool tender(const Creature &c)
{
    const int side = c.m_entityData.hostilityType;
    return side == HostilityPlayer || side == HostilityPet;
}
inline bool immune(const Creature &c) { return elixir::active(c, elixir::Antidote); }
inline void drop(Creature &c)
{
    for (auto it = c.m_buffs.begin(); it != c.m_buffs.end();)
        it = it->type == BuffPoisoned ? c.m_buffs.erase(it) : std::next(it);
}
// One tick's damage.
inline float bite(Creature &c, const Creature::Buff &poison)
{
    const float raw = (std::max)(1.f, poison.strength);
    if (!tender(c)) return raw;
    const float whole = c.maxHP();
    return std::clamp(raw, whole * TenderLow, whole * TenderHigh);
}
// One tick as a hit for World::applyHit. `source` is the poisoner when it still lives: its poison on a foe
// is its own damage (the number it sees, the kill it is owed); a traveler's or a pet's poison names nobody,
// so no truce, kinship or level rule of a blow applies to it.
inline HitPacket sting(Creature &c, const Creature::Buff &poison, const Creature *source)
{
    HitPacket hit;
    hit.attackerId = source && !tender(c) ? source->m_id : 0;
    hit.targetId = c.m_id;
    hit.damage = bite(c, poison);
    hit.position = c.m_entityData.position;
    hit.actionLockTime = TickMark;
    return hit;
}
// Host: lays a poison on a creature, or renews the one it carries. False when none took hold.
inline bool dose(Creature &target, long long source, float strength, int milliseconds, ServerUpdates *out)
{
    if (target.m_entityData.hp <= 0.f || milliseconds <= 0) return false;
    if (immune(target)) {
        if (out) {
            // The draught at work: a few pale green motes where the poison failed.
            ServerUpdates::ParticlePacket motes;
            motes.position = target.m_entityData.position;
            motes.acceleration = {0.f, 0.f, 1.2f};
            motes.color = {.70f, 1.f, .68f, .8f};
            motes.count = 3; motes.size = .07f;
            motes.spread = target.m_entityData.appearance.size[0] * .35f;
            motes.type = ParticleGlow;
            out->particles.push_back(motes);
        }
        return false;
    }
    if (tender(target)) milliseconds = (std::max)(milliseconds, TenderMs);
    Creature::Buff poison;
    poison.type = BuffPoisoned; poison.timeRemaining = milliseconds; poison.sourceId = source; poison.strength = strength;
    bool carried = false;
    for (auto &held : target.m_buffs) {
        if (held.type != BuffPoisoned) continue;
        held.timeRemaining = (std::max)(held.timeRemaining, milliseconds);
        if (strength >= held.strength) { held.strength = strength; held.sourceId = source; }
        poison = held; carried = true;
        break;
    }
    if (!carried) target.m_buffs.push_back(poison);
    if (out) {
        BuffPacket packet;
        packet.sourceId = source; packet.targetId = target.m_id; packet.buff = poison;
        out->buffs.push_back(packet);
    }
    return true;
}
} }
