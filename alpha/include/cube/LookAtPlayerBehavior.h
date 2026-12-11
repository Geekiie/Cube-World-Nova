// LookAtPlayerBehavior stops a creature and turns it towards the nearest living player within eight blocks.
#pragma once
#include "cube/Behavior.h"

namespace cube {

class LookAtPlayerBehavior : public Behavior {
public:
    LookAtPlayerBehavior();

    virtual bool Update(Creature *creature, World *world, int elapsed, ServerUpdates *updates);
    virtual Behavior *clone();

    // 2.2.17 (friendly NPCs only): milliseconds spent looking at the current traveler, and the
    // calm after a look during which this behaviour lets the next one run (a person glances at
    // someone standing near, then goes on with what they were doing).
    int m_lookMs = 0, m_calmMs = 0;
};

}
