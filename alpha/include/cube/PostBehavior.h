// PostBehavior keeps a creature at the spot it was made on: the monarch before the throne, a royal guard
// at a door, a lookout on a deck. People who walk about brush past the people who stand, and a body
// that is brushed gives way a little each time, so with nothing to bring them back the King drifted off
// his dais and a guard ended up beside him within a minute or two. Whenever the creature stands more
// than most of a block off its post it walks back and takes up its old facing; at its post it looks at
// a traveler who comes near (LookAtPlayerBehavior). Host side, no rand(), nothing saved.
#pragma once
#include "cube/Creature.h"
#include "cube/LookAtPlayerBehavior.h"
#include "cube/WalkPathBehavior.h"

namespace cube {

class PostBehavior : public Behavior {
public:
    bool Update(Creature *creature, World *world, int elapsed, ServerUpdates *updates) override {
        Creature::EntityData &e = creature->m_entityData;
        if (!m_set) { m_set = true; m_post = e.origin; m_yaw = e.rotation[2]; }
        const plasma::Vector<3, float> gap(m_post - e.position);
        const float d2 = gap[0] * gap[0] + gap[1] * gap[1];
        if (!m_away && d2 > .8f * .8f) { m_away = true; m_next = 0; m_timer = 0; }
        if (m_away) {
            const bool there = d2 < .45f * .45f;
            if (!there && WalkPathBehavior::advance(creature, world, elapsed, &m_post, 1, m_next, m_timer, .4f)) return true;
            // Back at the post, or the way is shut for now (tried again when brushed further).
            m_away = false;
            creature->clearPath();
            e.acceleration = plasma::Vector<3, float>(0.f, 0.f, 0.f);
            if (there) e.rotation[2] = m_yaw;
        }
        return m_look.Update(creature, world, elapsed, updates);
    }
    Behavior *clone() override { return new PostBehavior; }

private:
    LookAtPlayerBehavior m_look;
    plasma::Vector<3, Fixed> m_post;
    float m_yaw = 0.f;
    int m_next = 0, m_timer = 0;
    bool m_set = false, m_away = false;
};

// Patch 731: someone of the court who walks about, but only near where they belong. The court's plain
// wanderers ranged the whole hall, and one was seen standing on the back of the thrones between the king
// and the queen. A stroller picks a spot within `reach` blocks of the place they were made on, walks to it,
// stands a while looking at whoever comes near, and picks another. Host side, nothing saved.
class StrollBehavior : public Behavior {
public:
    explicit StrollBehavior(float reach = 5.f) : m_reach(reach) {}
    bool Update(Creature *creature, World *world, int elapsed, ServerUpdates *updates) override {
        Creature::EntityData &e = creature->m_entityData;
        if (!m_set) { m_set = true; m_home = e.origin; m_wait = 2000 + rand() % 7000; }
        if (m_walking) {
            m_spent += elapsed;
            const plasma::Vector<3, float> gap(m_goal - e.position);
            if (gap[0] * gap[0] + gap[1] * gap[1] > .6f * .6f && m_spent < 14000 &&
                WalkPathBehavior::advance(creature, world, elapsed, &m_goal, 1, m_next, m_timer, .4f)) return true;
            m_walking = false;
            creature->clearPath();
            e.acceleration = plasma::Vector<3, float>(0.f, 0.f, 0.f);
            m_wait = 5000 + rand() % 10000;
        } else if ((m_wait -= elapsed) <= 0) {
            const float turn = float(rand() % 360) * .0174533f, span = m_reach * (.35f + .65f * float(rand() % 100) * .01f);
            m_goal = m_home;
            m_goal[0] += Fixed(std::cos(turn) * span);
            m_goal[1] += Fixed(std::sin(turn) * span);
            m_walking = true; m_next = 0; m_timer = 0; m_spent = 0;
            return true;
        }
        return m_look.Update(creature, world, elapsed, updates);
    }
    Behavior *clone() override { return new StrollBehavior(m_reach); }

private:
    LookAtPlayerBehavior m_look;
    plasma::Vector<3, Fixed> m_home, m_goal;
    float m_reach;
    int m_next = 0, m_timer = 0, m_wait = 0, m_spent = 0;
    bool m_set = false, m_walking = false;
};

}
