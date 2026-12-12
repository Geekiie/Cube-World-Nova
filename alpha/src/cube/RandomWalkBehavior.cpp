// RandomWalkBehavior selects wandering directions.
#include "cube/RandomWalkBehavior.h"
#include "cube/CavernSocial.h"
#include "cube/TownDepths.h"

#include <stdlib.h>
#include "cube/Creature.h"
#include "cube/DefaultBlocks.h"
#include "cube/World.h"
#include "cube/WorldDimensions.h"

#include <algorithm>
#include <cmath>

namespace cube {

RandomWalkBehavior::RandomWalkBehavior()
    : m_timer(0)
{}

namespace {
// Patch 760 (the player: enemies that followed him through the dungeon and lost him "tried to walk back to their area,
// but their pathing is making them walk into a wall, preventing them from going back"): the way home was steered
// in a straight line, and a turn aside from the wall lasted one update before the next pointed it straight back
// in. An enemy beyond its home ground now walks a path searched to its origin (World::beginPathSearch; WorldUpdate's
// followPath steers it while the path is not empty, as a pursuit's does), straight only until the first blocks
// are found. A path that gains no ground for HomeStallMs (home walled off from where it stands) gives the walk
// up: the enemy takes the ground it stands on as its home, as a villager does with a place it cannot reach.
enum { HomeStallMs = 20000 };
// The ground point under the origin (the body just clear of the blocks), as WalkPathBehavior grounds a point.
bool groundHome(Creature *creature, World *world, plasma::Vector<3, Fixed> &point)
{
    const auto &entity = creature->m_entityData;
    const plasma::Vector<3, Fixed> half(plasma::Vector<3, float>(0.0f, 0.0f, entity.appearance.size[2] * 0.5f));
    point = entity.origin;
    int count = 0;
    while (!world->isBlocked(point + half, entity.appearance.size, false)) {
        point[2] -= Fixed(1);
        if (++count > 20)
            return false;
    }
    count = 0;
    while (world->isBlocked(point + half, entity.appearance.size, false)) {
        point[2] += Fixed(1);
        if (++count > 20)
            return false;
    }
    return true;
}
}

// Steers an enemy home along a searched path; false when it is within radius blocks of its origin, or no path
// can be searched (then the straight steering below stands).
bool RandomWalkBehavior::homeward(Creature *creature, World *world, float radius)
{
    Creature::EntityData &entity = creature->m_entityData;
    plasma::Vector<3, float> gap(entity.origin - entity.position);
    gap[2] = 0.0f;
    const float distance = gap.length();
    if (distance <= radius) {
        if (m_homeward)
            creature->clearPath();
        m_homeward = false;
        return false;
    }
    const unsigned now = unsigned(world->getClock());
    const bool aimedHome = !creature->m_pathNodes.empty() &&
        std::fabs(float(creature->m_pathGoal[0] - entity.origin[0])) < 1.5f &&
        std::fabs(float(creature->m_pathGoal[1] - entity.origin[1])) < 1.5f;
    if (!m_homeward || !aimedHome) {
        plasma::Vector<3, Fixed> point;
        if (!world->zone((int)entity.origin[0] / BlocksPerZone, (int)entity.origin[1] / BlocksPerZone) ||
            !groundHome(creature, world, point)) {
            m_homeward = false;
            return false;
        }
        creature->clearPath();
        creature->m_pathStart = entity.position +
            plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 0.1f - entity.appearance.size[2] * 0.5f));
        creature->m_pathGoal = point;
        world->beginPathSearch(creature);
        creature->m_pathRadius = (std::max)(2.0f, radius - 1.0f);
        world->continuePathSearch(creature);
        world->finishPathSearch(creature);
        if (!m_homeward) {
            m_homeBest = distance;
            m_homeSince = now;
        }
        m_homeward = true;
    }
    if (!creature->m_pathNodes.empty()) {
        for (int step = 0; step < PathSearchRoundsPerUpdate; ++step) {
            if ((int)creature->m_path.size() > PathSearchLengthLimit)
                break;
            if (!creature->m_path.empty()) {
                const plasma::Vector<3, int> offset = creature->m_path.back() - toBlock(creature->m_pathGoal);
                if (creature->m_pathRadius * creature->m_pathRadius > (float)offset.squaredLength())
                    break;
            }
            world->continuePathSearch(creature);
            world->finishPathSearch(creature);
        }
    }
    if (distance < m_homeBest - 1.0f) {
        m_homeBest = distance;
        m_homeSince = now;
    } else if (now - m_homeSince > unsigned(HomeStallMs)) {
        // Walled off from home: it settles where it stands.
        creature->clearPath();
        entity.origin = entity.position;
        entity.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        m_homeward = false;
        return false;
    }
    // Until the path holds its first blocks (followPath takes over then), straight toward home.
    if (creature->m_path.empty()) {
        gap.normalize();
        entity.acceleration = gap * 7.0f;
    }
    return true;
}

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
        m_asideMs = 1200; // patch 760: the turn holds a moment before the walk home steers again
        // Patch 760: an enemy pressed against a wall far from home searches a path home from now on.
        if (entity.hostilityType == HostilityEnemy && !entity.ownerId) {
            plasma::Vector<3, float> home(entity.origin - entity.position);
            home[2] = 0.0f;
            if (home.squaredLength() > 100.0f)
                m_homeBlocked = true;
        }
        return true;
    }
    // Patch 760: a turn aside holds (the walk home below no longer points it straight back into the wall the
    // next update). Followed path or not, the stuck check above still watches it.
    if (m_asideMs > 0) {
        m_asideMs -= elapsed;
        if (creature->m_path.empty())
            return true;
        m_asideMs = 0;
    }
    const bool territorial=entity.hostilityType==HostilityEnemy && !entity.ownerId && world->m_livingGeography &&
                           world->m_marketTerritories>=7 && town_depths::wildResident(entity.questZone[2]);
    if(territorial) {
        plasma::Vector<3,float> home(entity.origin-entity.position);home[2]=0;
        const int range=cavern_social::group(entity.name).idle;
        if(!cavern_social::insideHome(home.squaredLength(),range)) {
            // Patch 760: along a searched path (homeward), straight only while none can be had.
            if(!homeward(creature,world,float(range))) {
                home.normalize();entity.acceleration=home*7.f;
            }
            m_timer=320;return true;
        }
    }
    // Patch 760: any other enemy beyond ten blocks whose straight way home ran into a wall (the turn aside
    // above) walks home on a path too. Only then: a straight walk home that is clear costs no search.
    if (entity.hostilityType == HostilityEnemy && !entity.ownerId && (m_homeward || m_homeBlocked)) {
        if (homeward(creature, world, 6.0f)) {
            m_timer = 320;
            entity.currentAbility = AbilityNone;
            return true;
        }
        m_homeBlocked = false;
    }
    // Patch 760 (the player: an enemy the camp's adventurers had been fighting "stopped moving completely" after the
    // fight broke off): a fight that drops its target stops the creature dead (CombatBehavior), and the wander
    // only steered again when its old 3 to 8 s timer ran out. Left standing with nothing to do, it picks its
    // next heading now.
    if (entity.hostilityType == HostilityEnemy && m_timer > 0 && entity.acceleration.squaredLength() < 0.01f &&
        entity.currentAbility != AbilitySit && entity.currentAbility != AbilitySleep)
        m_timer = 0;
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
