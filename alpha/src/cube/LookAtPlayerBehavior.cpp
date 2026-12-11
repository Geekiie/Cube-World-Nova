// LookAtPlayerBehavior turns creatures towards nearby players.
#include "cube/LookAtPlayerBehavior.h"

#include "cube/Creature.h"
#include "cube/DefaultBlocks.h"
#include "cube/World.h"

#include <cmath>

namespace cube {

LookAtPlayerBehavior::LookAtPlayerBehavior() {}

// Applies while a living player (hostility type 0) is within 8 blocks: the creature stops,
// abandons its path and faces the nearest one, unless its current ability is 83 or 84 (not yet
// identified).
bool LookAtPlayerBehavior::Update(Creature *creature, World *world, int elapsed, ServerUpdates *updates)
{
    Creature *nearest = 0;
    float nearestDistance = 8.0f * 8.0f;
    for (std::map<long long, Creature *>::iterator it = world->m_creatures.begin(); it != world->m_creatures.end();
         ++it) {
        Creature *&other = it->second;
        if (other && other->m_entityData.hostilityType == HostilityPlayer && other->m_entityData.hp >= 0.0f) {
            plasma::Vector<3, float> offset(other->m_entityData.position - creature->m_entityData.position);
            float distance = offset.squaredLength();
            if (distance < nearestDistance) {
                nearest = other;
                nearestDistance = distance;
            }
        }
    }
    Creature::EntityData &entity = creature->m_entityData;
    entity.binaryToggles.faceAim = 0;
    // 2.2.17 (the player: NPCs "just standing" in the forest and on the roads "don't do anything"): every
    // friendly traveller, party and wanderer froze facing the player for as long as the player
    // stood within eight blocks, so walking up to anyone stopped them dead. A friendly NPC now
    // looks for up to six seconds, then goes on with its walk for half a minute before it looks
    // again (a conversation still holds it: TalkHold.h).
    if (entity.hostilityType == HostilityFriendlyNpc) {
        if (m_calmMs > 0)
            m_calmMs -= elapsed;
        if (!nearest)
            m_lookMs = 0;
        else if (m_calmMs > 0)
            return false;
        else if ((m_lookMs += elapsed) > 6000) {
            m_lookMs = 0;
            m_calmMs = 30000;
            return false;
        }
    }
    if (nearest &&entity.currentAbility != AbilitySit && entity.currentAbility != AbilitySleep) {
        entity.binaryToggles.faceAim = 1;
        entity.attackRotation = nearest->m_entityData.position - entity.position;
        // 2.2.20 (the player: NPCs "do animations in place for no reason"): a friendly NPC that looked at the
        // traveler keeps that facing when the look ends, instead of swinging back to its old heading on
        // the spot (look, turn away, look again every half minute).
        if (entity.hostilityType == HostilityFriendlyNpc) {
            const plasma::Vector<3, float> toward(entity.attackRotation);
            if (toward[0] * toward[0] + toward[1] * toward[1] > 0.04f)
                entity.rotation[2] = std::atan2(-toward[0], toward[1]) * 57.29578f;
        }
        entity.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        creature->clearPath();
        return true;
    }
    return false;
}

Behavior *LookAtPlayerBehavior::clone()
{
    return new LookAtPlayerBehavior;
}

}
