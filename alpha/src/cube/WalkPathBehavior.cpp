#include "cube/WorldDimensions.h"
// WalkPathBehavior follows a closed path.
#include "cube/WalkPathBehavior.h"

#include <stdlib.h>
#include "cube/Creature.h"
#include "cube/DefaultBlocks.h"
#include "cube/World.h"

namespace cube {

WalkPathBehavior::WalkPathBehavior(const WalkPathBehavior &other)
    : m_path(other.m_path),
      m_next(other.m_next),
      m_timer(0),
      m_radius(other.m_radius)
{}

WalkPathBehavior::WalkPathBehavior(float radius)
    : m_next(0),
      m_radius(radius)
{}

// Waits while the timer runs, then walks to the next point of the path: the point is first moved
// onto the ground (down until the creature would collide there, then up until it no longer does;
// at most 20 blocks each way, else the point is skipped). On arrival the creature rests 2 to 6
// seconds and the next point is taken. Otherwise a path search is started towards the point, and
// continued while one runs. False when the path is empty or a point was skipped or reached.
bool WalkPathBehavior::Update(Creature *creature, World *world, int elapsed, ServerUpdates *updates)
{
    return advance(creature, world, elapsed, m_path.data(), int(m_path.size()), m_next, m_timer, m_radius);
}

bool WalkPathBehavior::advance(Creature *creature, World *world, int elapsed,
                               const plasma::Vector<3, Fixed> *points, int pointCount,
                               int &m_next, int &m_timer, float m_radius)
{
    if (pointCount == 0)
        return false;
    m_timer -= elapsed;
    if (m_timer < 0)
        m_timer = 0;
    if (m_timer != 0)
        return true;
    if (m_next < 0)
        m_next = 0;
    m_next %= pointCount;
    creature->m_entityData.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    plasma::Vector<3, Fixed> point = points[m_next];
    int count = 0;
    do {
        plasma::Vector<3, float> halfHeight(0.0f, 0.0f, creature->m_entityData.appearance.size[2] * 0.5f);
        if (world->isBlocked(point + plasma::Vector<3, Fixed>(halfHeight), creature->m_entityData.appearance.size,
                             false))
            break;
        point[2] -= Fixed(1);
    } while (++count <= 20);
    if (count > 20)
        goto next;
    count = 0;
    do {
        plasma::Vector<3, float> halfHeight(0.0f, 0.0f, creature->m_entityData.appearance.size[2] * 0.5f);
        if (!world->isBlocked(point + plasma::Vector<3, Fixed>(halfHeight), creature->m_entityData.appearance.size,
                              false))
            break;
        point[2] += Fixed(1);
    } while (++count <= 20);
    if (count > 20)
        goto next;
    {
        Creature::EntityData &entity = creature->m_entityData;
        plasma::Vector<3, float> halfHeight(0.0f, 0.0f, entity.appearance.size[2] * 0.5f);
        plasma::Vector<3, float> offset(entity.position - plasma::Vector<3, Fixed>(halfHeight) - point);
        // 2.2.17 (the player, ~50 reports: NPCs "standing in a forest", "one walking back and forth over and
        // over", standing at entrances): a goal the path search cannot reach ends the path at the
        // nearest block it found, where followPath stops the walker facing the goal (WorldAI.cpp
        // approachGoal) and nothing ever moves it again; a search that overflows restarts from the
        // same spot and walks to and fro. A friendly NPC now gives up a goal it has gained no ground
        // on for WalkStallMs: the goal is skipped (a path's next point) and refused for a while, so
        // the behaviour that set it picks another. Distance gained counts; while the goal itself
        // moves (a road walker's moving target) a block of movement counts too.
        if (entity.hostilityType == HostilityFriendlyNpc && m_radius * m_radius <= offset.squaredLength()) {
            const unsigned now = unsigned(world->getClock());
            enum { WalkStallMs = 12000, WalkRefuseMs = 40000 };
            if (blocked(creature, world, point)) {
                creature->clearPath();
                entity.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                m_timer = 1500;
                goto next;
            }
            const float distance = offset.length();
            const plasma::Vector<3, float> shift(point - creature->m_walkGoal);
            if (now - creature->m_walkLast > 1500u) {
                // A fresh walk, or one resumed after a talk, a shop visit or a pause.
                creature->m_walkGoal = point;
                creature->m_walkAnchor = entity.position;
                creature->m_walkBest = distance;
                creature->m_walkSince = now;
                creature->m_walkGoalMoving = false;
            } else {
                if (shift.squaredLength() > 1.5f * 1.5f) {
                    if (shift.squaredLength() > 12.f * 12.f) {
                        creature->m_walkSince = now; // a new goal altogether
                        creature->m_walkGoalMoving = false;
                    } else creature->m_walkGoalMoving = true;
                    creature->m_walkGoal = point;
                    creature->m_walkBest = distance;
                }
                const bool gained = distance < creature->m_walkBest - 1.0f;
                const bool moved = creature->m_walkGoalMoving &&
                    plasma::Vector<3, float>(entity.position - creature->m_walkAnchor).squaredLength() > 1.0f;
                if (gained || moved) {
                    if (distance < creature->m_walkBest) creature->m_walkBest = distance;
                    creature->m_walkAnchor = entity.position;
                    creature->m_walkSince = now;
                    creature->m_walkGoalMoving = false;
                } else if (now - creature->m_walkSince > unsigned(WalkStallMs)) {
                    creature->m_walkBlocked = point;
                    creature->m_walkBlockedUntil = now + unsigned(WalkRefuseMs);
                    ++creature->m_walkGiveUps;
                    creature->m_walkSince = now;
                    creature->m_walkLast = now;
                    creature->clearPath();
                    entity.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                    m_timer = 1200;
                    goto next;
                }
            }
            creature->m_walkLast = now;
        }
        if (m_radius * m_radius > offset.squaredLength()) {
            creature->clearPath();
            entity.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_timer = rand() % 4000 + 2000;
            goto next;
        }
        if (creature->m_path.size() == 0) {
            creature->clearPath();
            plasma::Vector<3, float> lift(0.0f, 0.0f, 0.1f - entity.appearance.size[2] * 0.5f);
            creature->m_pathStart = entity.position + plasma::Vector<3, Fixed>(lift);
            creature->m_pathGoal = point;
            if (!world->zone((int)creature->m_pathGoal[0] / BlocksPerZone,
                             (int)creature->m_pathGoal[1] / BlocksPerZone))
                return false;
            world->beginPathSearch(creature);
            creature->m_pathRadius = m_radius;
            world->continuePathSearch(creature);
            world->finishPathSearch(creature);
            entity.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        }
        if (creature->m_pathNodes.size() != 0) {
            for (int step = 0; step < PathSearchRoundsPerUpdate; step++) {
                if (creature->m_path.size() > PathSearchLengthLimit)
                    break;
                if (creature->m_path.size() != 0) {
                    plasma::Vector<3, int> offset = creature->m_path.back() - toBlock(creature->m_pathGoal);
                    if (creature->m_pathRadius * creature->m_pathRadius > (float)offset.squaredLength())
                        break;
                }
                world->continuePathSearch(creature);
                world->finishPathSearch(creature);
            }
        }
        entity.binaryToggles.fastMovement = 0;
        return true;
    }
next:
    m_next++;
    m_next %= pointCount;
    return false;
}

bool WalkPathBehavior::blocked(const Creature *creature, const World *world, const plasma::Vector<3, Fixed> &point)
{
    if (!creature || !world || int(creature->m_walkBlockedUntil - unsigned(world->getClock())) <= 0)
        return false;
    const plasma::Vector<3, float> gap(point - creature->m_walkBlocked);
    return gap[0] * gap[0] + gap[1] * gap[1] < 2.0f * 2.0f && gap[2] * gap[2] < 36.0f;
}

bool WalkPathBehavior::unseen(const World *world, const plasma::Vector<3, Fixed> &point, float reach)
{
    for (const auto &entry : world->m_creatures) {
        const Creature *other = entry.second;
        if (!other || other->m_entityData.hostilityType != HostilityPlayer)
            continue;
        if (plasma::Vector<3, float>(other->m_entityData.position - point).squaredLength() < reach * reach)
            return false;
    }
    return true;
}

Behavior *WalkPathBehavior::clone()
{
    return new WalkPathBehavior(*this);
}

}
