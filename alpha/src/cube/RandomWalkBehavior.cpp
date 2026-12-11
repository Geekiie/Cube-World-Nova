// RandomWalkBehavior selects wandering directions.
#include "cube/RandomWalkBehavior.h"
#include "cube/CavernSocial.h"
#include "cube/TownDepths.h"

#include <stdlib.h>
#include "cube/Creature.h"
#include "cube/DefaultBlocks.h"
#include "cube/World.h"

namespace cube {

RandomWalkBehavior::RandomWalkBehavior()
    : m_timer(0)
{}

// Every 3 to 8 seconds the creature picks a new direction: towards its origin when it is more than
// 10 blocks away (squared planar distance exceeds 100), otherwise a random one, at 10 blocks per
// second.
bool RandomWalkBehavior::Update(Creature *creature, World *world, int elapsed, ServerUpdates *updates)
{
    Creature::EntityData &entity = creature->m_entityData;
    entity.binaryToggles.fastMovement = 0;
    m_timer -= elapsed;
    if (m_timer < 0)
        m_timer = 0;
    // 2.2.17 (the player: wanderers "just standing" in the forest): steering is straight, with no path
    // search, so a friendly wanderer whose heading (or whose way back to its origin) ran into a
    // trunk or a wall kept pressing into it until the next turn, or forever when the way home was
    // the blocked one. Pressed for 1.5 s without moving, it turns aside: a new random heading, or,
    // heading home, half a turn left or right of the blocked line.
    bool turnAside = false;
    if ((entity.hostilityType == HostilityFriendlyNpc || entity.hostilityType == HostilityEnemy) && entity.acceleration.squaredLength() > 1.0f &&
        entity.velocity[0] * entity.velocity[0] + entity.velocity[1] * entity.velocity[1] < 0.25f) {
        m_stuckMs += elapsed;
        if (m_stuckMs > 1500) {
            m_stuckMs = 0;
            turnAside = true;
        }
    } else
        m_stuckMs = 0;
    if (turnAside) {
        const float x = entity.acceleration[0], y = entity.acceleration[1];
        const float side = (creature->m_id ^ (long long)(world->getClock() / 1500)) & 1 ? 1.0f : -1.0f;
        entity.acceleration = plasma::Vector<3, float>(x * 0.3f - y * side, y * 0.3f + x * side, 0.0f);
        if (entity.acceleration.squaredLength() > 0.01f) {
            entity.acceleration.normalize();
            entity.acceleration *= 10.0f;
        }
        entity.currentAbility=AbilityNone;
        m_timer = 2500;
        return true;
    }
    const bool territorial=entity.hostilityType==HostilityEnemy && !entity.ownerId && world->m_livingGeography &&
                           world->m_marketTerritories>=7 && town_depths::wildResident(entity.questZone[2]);
    if(territorial) {
        plasma::Vector<3,float> home(entity.origin-entity.position);home[2]=0;
        const int range=cavern_social::group(entity.name).idle;
        if(!cavern_social::insideHome(home.squaredLength(),range)) {
            home.normalize();entity.acceleration=home*7.f;
            m_timer=320;return true;
        }
    }
    if (m_timer == 0) {
        plasma::Vector<2, Fixed> offset;
        offset[0] = entity.position[0] - entity.origin[0];
        offset[1] = entity.position[1] - entity.origin[1];
        if (offset.squaredLength() > Fixed(100)) {
            entity.acceleration = entity.origin - entity.position;
            entity.acceleration[2] = 0;
            entity.acceleration.normalize();
            entity.acceleration *= 10.0f;
        } else {
            float x = rand() * 2.0f / float(RAND_MAX) - 1.0f;
            float y = rand() * 2.0f / float(RAND_MAX) - 1.0f;
            entity.acceleration = plasma::Vector<3, float>(x, y, 0.0f) * 10.0f;
        }
        m_timer = rand() % 5000 + 3000;
        if(territorial)m_timer=700+m_timer%1700;
        entity.currentAbility = AbilityNone;
    }
    return true;
}

// A new behaviour with its own timer, not a copy of this one's.
Behavior *RandomWalkBehavior::clone()
{
    return new RandomWalkBehavior;
}

}
