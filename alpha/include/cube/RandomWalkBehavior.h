// RandomWalkBehavior wanders and turns back towards the origin beyond ten blocks.
#pragma once
#include "cube/Behavior.h"

namespace cube {

class RandomWalkBehavior : public Behavior {
public:
    RandomWalkBehavior();

    virtual bool Update(Creature *creature, World *world, int elapsed, ServerUpdates *updates);
    virtual Behavior *clone();
    // Patch 760: an enemy's walk home along a searched path (RandomWalkBehavior.cpp).
    bool homeward(Creature *creature, World *world, float radius);

    // Milliseconds until the next change of direction: 3000..7999.
    int m_timer;
    // 2.2.17 (friendly NPCs only): milliseconds pressed against something without moving.
    int m_stuckMs = 0;
    // Patch 760: an enemy walking home walks a searched path (RandomWalkBehavior.cpp homeward): whether one is
    // under way, the nearest it has come to home on it, and since when (clock ms) it has gained no ground.
    // A turn aside from a wall holds for m_asideMs before the walk home steers again.
    bool m_homeward = false;
    float m_homeBest = 0.f;
    unsigned m_homeSince = 0;
    int m_asideMs = 0;
    bool m_homeBlocked = false; // a straight walk home met a wall: search the way (non-territorial enemies)
};

}
