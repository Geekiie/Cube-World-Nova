// PenBehavior keeps a farm's stock in its own pen and beds it down in its house at night.
//
// Patch 723 (the player: "you mixed the cows and the chickens in the same coop area, and they're outside the
// fencing. They're supposed to stay inside. And also have them go into the building when it's night
// time"). A farm animal was a pet with no owner under the ordinary wanderer (RandomWalkBehavior: any
// heading, turned home only ten blocks from where it was made), so it stepped over the rails and grazed
// the street. Under this behaviour:
// - By day it grazes: it walks (by the path search, so round the byre and the trough) to a spot of its
//   own pen, stands a while and picks another. Every spot is inside the pen and outside its house, so
//   it has no reason to cross the rails; one found outside (pushed, or led off by a traveler's feed)
//   walks back in, and one that cannot is set back on its own spot when nobody is near to see.
// - At night (from about 20:00 to about 05:00, each animal its own few minutes early or late) it walks
//   to the door of its house, goes in to its own place and sleeps there; at daybreak it comes out by
//   the door.
// Host side; the spots are a hash of the creature and the clock, nothing is saved.
#pragma once
#include "cube/Behavior.h"
#include "cube/Creature.h"
#include "cube/WalkPathBehavior.h"
#include "cube/World.h"
#include <algorithm>
#include <cmath>

namespace cube {

class PenBehavior : public Behavior {
public:
    struct Pen {
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;     // the pen's own ground, world blocks, inclusive
        int hx0 = 0, hy0 = 0, hx1 = -1, hy1 = -1; // its house with its walls (none: hx1 < hx0)
        plasma::Vector<3, Fixed> door;          // the ground before the house's door
        plasma::Vector<3, Fixed> bed;           // this animal's place inside
        int z = 0;                              // the pen's ground (feet)
    };
    explicit PenBehavior(const Pen &pen) : m_pen(pen) {}
    Behavior *clone() override { return new PenBehavior(m_pen); }

    bool Update(Creature *creature, World *world, int elapsed, ServerUpdates *) override {
        if (!creature || !world || world->m_client) return true;
        Creature::EntityData &e = creature->m_entityData;
        if (e.hp <= 0.f || e.ownerId) return false;
        const unsigned h = mix(unsigned(creature->m_id) ^ unsigned(creature->m_id >> 32) ^ 0x70656e73u);
        const int hour = World::MillisecondsPerHour, now = world->getTime();
        const int late = int(h % 31u) * (hour / 60);          // up to half an hour of its own
        const bool housed = m_pen.hx1 >= m_pen.hx0;
        const bool night = housed && (now >= 20 * hour - 15 * (hour / 60) + late || now < 5 * hour + late);
        const int px = int(e.position[0]), py = int(e.position[1]);
        const bool indoors = housed && px > m_pen.hx0 && px < m_pen.hx1 && py > m_pen.hy0 && py < m_pen.hy1;
        if (night) {
            if (m_stage == Grazing) { m_stage = ToDoor; m_stageMs = 0; reset(creature); }
            m_stageMs += elapsed;
            if (m_stage == ToDoor && (indoors || closeTo(e, m_pen.door, 1.3f) || m_stageMs > 40000)) {
                m_stage = ToBed; m_stageMs = 0; reset(creature);
            }
            if (m_stage == ToBed && (closeTo(e, m_pen.bed, .9f) || m_stageMs > 20000)) {
                reset(creature);
                // One that never found its way in (a body in the door) is put to bed when no traveler is
                // near enough to see it happen; seen, it goes round to the door again.
                if (indoors) m_stage = Abed;
                else if (WalkPathBehavior::unseen(world, e.position, 40.f) && WalkPathBehavior::unseen(world, m_pen.bed, 40.f)) {
                    e.position = m_pen.bed;
                    e.position[2] += Fixed(e.appearance.size[2] * .5f + .1f);
                    m_stage = Abed;
                } else { m_stage = ToDoor; m_stageMs = 0; }
            }
            if (m_stage == Abed) {
                e.acceleration = plasma::Vector<3, float>(0.f, 0.f, 0.f);
                if (!m_asleep) { e.currentAbility = AbilitySleep; e.timeSinceAbility = 0; m_asleep = true; }
                return true;
            }
            walk(creature, world, elapsed, m_stage == ToDoor ? m_pen.door : m_pen.bed, m_stage == ToDoor ? 1.f : .7f);
            return true;
        }
        if (m_asleep) { m_asleep = false; if (e.currentAbility == AbilitySleep) e.currentAbility = AbilityNone; }
        if (m_stage != Grazing) { m_stage = Grazing; m_set = false; reset(creature); }
        // Out of the house by its door first.
        if (indoors) {
            walk(creature, world, elapsed, m_pen.door, 1.f);
            return true;
        }
        const bool inside = px >= m_pen.x0 && px <= m_pen.x1 && py >= m_pen.y0 && py <= m_pen.y1;
        if (!inside) {
            m_outMs += elapsed;
            if (m_outMs > 15000 && WalkPathBehavior::unseen(world, e.position, 40.f) &&
                WalkPathBehavior::unseen(world, e.origin, 40.f)) {
                reset(creature);
                e.position = e.origin; m_outMs = 0; m_set = false;
                return true;
            }
        } else {
            m_outMs = 0;
        }
        m_legMs += elapsed;
        if (!m_set || m_legMs > 14000) {
            m_spot = spot(h, unsigned(world->getClock()) / 1000u);
            m_set = true; m_legMs = 0;
            creature->clearPath();
        }
        // False once it stands on the spot (its rest of a few seconds has begun): the next spot.
        if (!WalkPathBehavior::advance(creature, world, elapsed, &m_spot, 1, m_next, m_timer, 1.f)) {
            m_spot = spot(h, unsigned(world->getClock()) / 1000u + 1u);
            m_legMs = 0;
            m_timer += int(mix(h ^ unsigned(world->getClock())) % 6000u);   // grazing: 2 to 12 seconds
        }
        return true;
    }

private:
    enum Stage { Grazing, ToDoor, ToBed, Abed };
    static unsigned mix(unsigned v) {
        v ^= v >> 16; v *= 0x7feb352du; v ^= v >> 15; v *= 0x846ca68bu; v ^= v >> 16;
        return v;
    }
    static bool closeTo(const Creature::EntityData &e, const plasma::Vector<3, Fixed> &p, float r) {
        const plasma::Vector<3, float> gap(p - e.position);
        return gap[0] * gap[0] + gap[1] * gap[1] < r * r;
    }
    void reset(Creature *creature) { creature->clearPath(); m_next = 0; m_timer = 0; m_legMs = 0; }
    void walk(Creature *creature, World *world, int elapsed, const plasma::Vector<3, Fixed> &to, float radius) {
        m_timer = 0;   // no rest on the way to bed
        m_goal = to;
        WalkPathBehavior::advance(creature, world, elapsed, &m_goal, 1, m_next, m_timer, radius);
    }
    // A spot of the pen a block in from its rails and clear of its house.
    plasma::Vector<3, Fixed> spot(unsigned h, unsigned turn) const {
        const int w = (std::max)(1, m_pen.x1 - m_pen.x0 - 1), d = (std::max)(1, m_pen.y1 - m_pen.y0 - 1);
        int x = m_pen.x0, y = m_pen.y0;
        for (unsigned tries = 0; tries < 12u; ++tries) {
            const unsigned r = mix(h + turn * 0x9e3779b9u + tries * 0x85ebca6bu);
            x = m_pen.x0 + 1 + int(r % unsigned(w));
            y = m_pen.y0 + 1 + int((r >> 12) % unsigned(d));
            if (m_pen.x1 - m_pen.x0 < 2) x = m_pen.x0;
            if (m_pen.y1 - m_pen.y0 < 2) y = m_pen.y0;
            const bool house = m_pen.hx1 >= m_pen.hx0 && x >= m_pen.hx0 - 1 && x <= m_pen.hx1 + 1 &&
                               y >= m_pen.hy0 - 1 && y <= m_pen.hy1 + 1;
            if (!house) break;
        }
        return {Fixed(x) + Fixed(.5f), Fixed(y) + Fixed(.5f), Fixed(m_pen.z)};
    }

    Pen m_pen;
    plasma::Vector<3, Fixed> m_spot, m_goal;
    int m_stage = Grazing, m_stageMs = 0, m_outMs = 0, m_legMs = 0;
    int m_next = 0, m_timer = 0;
    bool m_set = false, m_asleep = false;
};

}
