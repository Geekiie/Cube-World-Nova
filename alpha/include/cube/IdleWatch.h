#pragma once
// 2.2.18 (the player, after 2.2.17: "There's still a lot of npcs just standing around not doing anything"):
// a host-side watch over every townsperson's routine. Each routine has its own stations (a counter,
// a desk, a forge, a gate, a spot a schedule names for hours) and some of them hold a person on one
// spot with no end: a goal the walk cannot reach (the walker gives it up for 40 s, then tries again,
// and again), a desk keeper all day, a cook all year, a wharf porter for the whole rain, a counter
// all opening hours. Whatever the routine, a friendly townsperson who has not moved off one spot
// for a while (about half a minute standing, by person) now takes a few steps: out to an open spot
// a little way off that their body fits on and can walk to in a straight line, a look about there,
// and back to where they were; then the routine has them again. Keepers who serve (vendor,
// innkeeper, identifier, smith, carpenter, tailor classes) only shift a step or two behind their
// counter and never while a traveler is near enough to be served. Seated and sleeping people are
// left alone (their seat or bed holds them), as is anyone talking to a traveler, served, woken,
// fighting, following someone, or kept by the street watch.
//
// Also: a townsperson whose opponent is not an enemy (Alpha's alarm can name the traveler or another
// townsperson) let it go after 15 s, and an enemy one that stays out of reach after 60 s, so the
// household freeze on an opponent (HouseholdWalk) cannot last.
//
// Host only, living worlds only, no rand() (choices hash the id and the clock), no packet or save
// change (the walk is the ordinary path follow). WorldUpdate.cpp calls drive() where the behaviour
// would run; while it returns true the behaviour is not run.
//
// 2.2.20 (the player, after 2.2.19: "A lot of npc's still do animations in place for no reason. The npc's
// thatre supposed to sit at the tables in the guild keep walking around outside of where they're
// supposed to stay in place"): this watch itself was two of the causes. Its 'look about' turned the
// person to a new way every two seconds on the spot, and it took the guild hall's patrons off their
// beats (drinking by a table, at the board, by the hearth, waiting for a seat) and the desk keepers
// off their desks, while the hall routine's pose bits (talking, writing) stayed on the tag, so they
// gestured and wrote in the air out on the floor. Now:
// - never the guild hall's people (their routines hold their places), keepers at a counter or desk,
//   class masters, crossing trades, harbour crews or the Dipper's people (stations);
// - never anyone at work at a station (a door stall, a field row, the forge, a ward station), talking
//   with someone (a talk pose), using an ability (drinking, sitting, sleeping), or on watch;
// - out at the spot they stand still, facing the way they walked (no look about);
// - indoors they stay indoors and outdoors outdoors (the spot has the same roof over it or none);
// - a walk that gains no ground for 3 s ends there (no walking on the spot into a wall).
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/HouseDoors.h"
#include "cube/HouseholdOrders.h"
#include "cube/TownGuild.h"
#include "cube/WalkPathBehavior.h"
#include "cube/WollayResidents.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include <cmath>
#include <unordered_map>

namespace cube::idle_watch {
enum Phase { Watch, Out, Linger, Back };
struct State {
    plasma::Vector<3, Fixed> anchor, home, spot;
    unsigned since = 0, until = 0, seen = 0, foeSince = 0, gainAt = 0;
    long long foe = 0;
    float best = 1e9f, yaw = 0.f;   // 2.2.20: the walk's headway; the facing kept out at the spot
    int phase = Watch;
    bool fresh = true, townsfolk = false;
};
inline std::unordered_map<long long, State> &book() { static std::unordered_map<long long, State> b; return b; }

constexpr float MovedReach = 1.8f;       // blocks off the anchor that count as moving on
// 2.2.20: 34-56 s on one spot before a stroll (was 26-42 s); standing still is natural too.
inline unsigned standLimit(long long id) { return 34000u + unsigned((unsigned long long)id * 2654435761ull % 22000u); }
inline unsigned mix(unsigned h) { h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15; return h; }

// A keeper who serves at a counter or a desk (2.2.20: kept there; no more shifts behind it).
inline bool keeper(const Creature &c) {
    const int k = c.m_entityData.classType;
    return (k >= ClassItemVendor && k <= ClassTailor) ||
           (c.m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagClassMaster));
}
// The townsfolk this watch looks after: people who chat (households, ward folk, crown and port
// people, Alpha villagers), the guild hall's actors, crossing trades, harbour crews and the Dipper's
// people. Not beasts, mimics, captives, wonders.
inline bool townsperson(const World &w, const Creature &c) {
    const auto &e = c.m_entityData;
    if (e.hostilityType != HostilityFriendlyNpc || e.hp <= 0) return false;
    // 2.2.20: the guild hall's people keep their places (HallRoutine, PatronRoutine: desks, the
    // front desk, the doors, the tables and benches); class masters their loft. Crossing masters and
    // hands (CrossingWork.inl), harbour crews (HarborCrew.h freight::CrewTag) and the Dipper's cook,
    // minstrel and weaver (WollayLocal.h local::Actor) work stations of their own.
    if (guild::actor(e.questZone[2])) return false;
    if (e.appearance.appearanceFlags & (1 << AppearanceFlagClassMaster)) return false;
    const int family = e.questZone[2] & 0xffff0000;
    if (family == wollay::CrossworkTag || family == 0x48420000 || family == 0x4c410000) return false;
    return wollay::chatVoice(w, c).voice >= 0;
}
// 2.2.20: at work at a station (the client plays its stroke or holds its goods there), talking with
// someone (a talk pose on the tag), or on watch: purposeful, so not walked off.
inline bool atStation(const Creature &c) {
    const int tag = c.m_entityData.questZone[2];
    if (wollay::orders::talkPose(tag) || wollay::orders::tendingDoor(tag) || wollay::orders::fieldhand(tag)) return true;
    const int role = wollay::wardRole(c);
    if (role < 0) return false;
    if (role == wollay::Guard || role == wollay::Scout) return true;
    return (wollay::wardActions(c) & (wollay::AtWork | wollay::AtInn | wollay::AtSupper | wollay::InDispute)) != 0;
}
// Busy in a way that is someone's business (not idling).
inline bool engaged(const Creature &c) {
    const auto &e = c.m_entityData;
    return c.m_opponentId || !c.m_aggro.empty() || c.m_talkHoldMs > 0 || c.m_awakeMs > 0 || c.m_shopServiceMs > 0 ||
           c.m_travelCalmMs > 0 || c.m_streetActive || c.m_companionId != 0 || e.stunTime > 0 ||
           e.currentAbility != AbilityNone || keeper(c) || atStation(c);
}
// 2.2.20: a roof (a solid block within 12 above the head) over the point, so that a stroll keeps an
// indoor person indoors and an outdoor one outdoors (never out through a doorway or in off the street).
inline bool roofed(World &w, const plasma::Vector<3, Fixed> &feet, float height) {
    const int x = int(feet[0]), y = int(feet[1]), z = int(feet[2]) + int(height) + 1;
    for (int k = 0; k < 12; ++k)
        if (w.getBlock(x, y, z + k, nullptr).isSolid()) return true;
    return false;
}
template <class Players> inline float nearestTraveler(const Players &players, const plasma::Vector<3, Fixed> &at) {
    float best = 1e9f;
    for (const Creature *p : players) {
        if (!p) continue;
        const plasma::Vector<3, float> d(p->m_entityData.position - at);
        if (std::fabs(d[2]) > 32.f) continue;
        best = (std::min)(best, std::sqrt(d[0] * d[0] + d[1] * d[1]));
    }
    return best;
}
// A house door leaf within r of the point (lingering there would hold it open).
inline bool byDoor(World &w, const plasma::Vector<3, Fixed> &p, float r) {
    const int x = int(p[0]), y = int(p[1]);
    for (int gx = x / 8 - 1; gx <= x / 8 + 1; ++gx)
        for (int gy = y / 8 - 1; gy <= y / 8 + 1; ++gy) {
            auto *cell = w.getCellObjects(gx, gy);
            if (!cell) continue;
            for (const auto &rec : *cell)
                if (rec.object && house_doors::is(*rec.object) &&
                    house_doors::reach(*rec.object, p) < r)
                    return true;
        }
    return false;
}
// The body (its own box) fits standing with its feet at p, on solid ground.
inline bool fits(World &w, const Creature &c, const plasma::Vector<3, Fixed> &feet) {
    const auto &size = c.m_entityData.appearance.size;
    const plasma::Vector<3, Fixed> centre = feet + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.f, 0.f, size[2] * .5f + .02f));
    return !w.isBlocked(centre, size, true) && w.isOnGround(centre, size);
}
// An open spot lo..hi blocks from home that the body fits on, reachable in a straight walk (every
// half block the body fits at the same course, a step up or a step down).
inline bool pick(World &w, const Creature &c, const plasma::Vector<3, Fixed> &home, float lo, float hi, unsigned seed,
                 plasma::Vector<3, Fixed> &out) {
    const float tall = c.m_entityData.appearance.size[2];
    const bool indoors = roofed(w, home, tall);
    for (int k = 0; k < 16; ++k) {
        const float a = float((seed + unsigned(k) * 7u) % 16u) * 0.3926991f;
        const float r = lo + (hi - lo) * float(((seed >> 5) + unsigned(k) * 3u) % 5u) * .25f;
        const float dx = std::cos(a) * r, dy = std::sin(a) * r;
        plasma::Vector<3, Fixed> spot = home;
        spot[0] += Fixed(dx);
        spot[1] += Fixed(dy);
        bool found = false;
        for (int dz : {0, 1, -1}) {
            plasma::Vector<3, Fixed> s = spot;
            s[2] += Fixed(float(dz));
            if (fits(w, c, s)) { spot = s; found = true; break; }
        }
        if (!found || byDoor(w, spot, 2.6f) || roofed(w, spot, tall) != indoors) continue;
        bool clear = true;
        const int steps = int(r / .5f);
        float z = float(home[2]);
        for (int i = 1; i < steps && clear; ++i) {
            const float t = float(i) / float(steps);
            plasma::Vector<3, Fixed> s = home;
            s[0] += Fixed(dx * t);
            s[1] += Fixed(dy * t);
            bool ok = false;
            for (float dz : {0.f, 1.f, -1.f}) {
                s[2] = Fixed(z + dz);
                if (fits(w, c, s)) { z += dz; ok = true; break; }
            }
            clear = ok && roofed(w, s, tall) == indoors;   // 2.2.20: not through a doorway
        }
        if (!clear || std::fabs(z - float(spot[2])) > 1.1f) continue;
        out = spot;
        return true;
    }
    return false;
}
inline bool walkTo(World &w, Creature &c, State &s, const plasma::Vector<3, Fixed> &spot, int ms, ServerUpdates *out) {
    const plasma::Vector<3, float> gap(spot - c.m_entityData.position);
    const float d2 = gap[0] * gap[0] + gap[1] * gap[1];
    if (d2 < .75f * .75f) return true;
    if (WalkPathBehavior::blocked(&c, &w, spot)) return true;   // given up: count it as made
    // 2.2.20: no headway for 3 s (pressed into a wall, a post, someone in the way) ends the walk where
    // it is, instead of a walk cycle played on the spot until the phase's cap.
    const unsigned now = unsigned(w.getClock());
    const float d = std::sqrt(d2);
    if (d < s.best - .4f) { s.best = d; s.gainAt = now; }
    else if (now - s.gainAt > 3000u) { c.clearPath(); c.m_entityData.acceleration = plasma::Vector<3, float>(0.f, 0.f, 0.f); return true; }
    WalkPathBehavior walk(.5f);
    walk.m_timer = 0;
    walk.m_path.push_back(spot);
    walk.Update(&c, &w, ms, out);
    return false;
}
inline void stand(Creature &c, float yawDegrees) {
    c.clearPath();
    c.m_entityData.acceleration = plasma::Vector<3, float>(0.f, 0.f, 0.f);
    c.m_entityData.rotation[2] = yawDegrees;
}

// The opponent a townsperson keeps for no reason is let go (see the header).
inline void release(World &w, Creature &c, State &s, unsigned now) {
    if (!c.m_opponentId) { s.foe = 0; return; }
    if (s.foe != c.m_opponentId) { s.foe = c.m_opponentId; s.foeSince = now; return; }
    const Creature *foe = w.creatureByID(c.m_opponentId);
    const bool enemy = foe && foe->m_entityData.hp > 0 && foe->m_entityData.hostilityType == HostilityEnemy;
    float gap = 1e9f;
    if (foe) gap = plasma::Vector<3, float>(foe->m_entityData.position - c.m_entityData.position).length();
    const unsigned held = now - s.foeSince;
    if ((!enemy && held > 15000u) || (enemy && gap > 10.f && held > 60000u)) {
        c.m_opponentId = 0;
        s.foe = 0;
    }
}

// Where the behaviour would run (WorldUpdate.cpp). True while this watch moves the person (the
// behaviour is then not run this tick).
template <class Players>
inline bool drive(World &w, Creature &c, const Players &players, int ms, ServerUpdates *out) {
    if (w.m_client || !w.m_livingGeography || !out || !c.m_behavior) return false;
    if (c.m_entityData.hostilityType != HostilityFriendlyNpc || c.m_entityData.hp <= 0) return false;
    const unsigned now = unsigned(w.getClock());
    auto &b = book();
    // Forget people not seen for a minute (despawned, unloaded), now and then.
    static unsigned sweep = 0;
    if (now - sweep > 10000u) {
        sweep = now;
        for (auto it = b.begin(); it != b.end();) { if (now - it->second.seen > 60000u) it = b.erase(it); else ++it; }
    }
    State &s = b[c.m_id];
    auto &e = c.m_entityData;
    if (s.fresh || now - s.seen > 5000u) {
        s = State(); s.fresh = false; s.anchor = e.position; s.since = now;
        s.townsfolk = townsperson(w, c);   // once (the chat roll's census is not free)
    }
    s.seen = now;
    if (!s.townsfolk) return false;
    release(w, c, s, now);
    const float traveler = nearestTraveler(players, e.position);
    auto settle = [&] { s.phase = Watch; s.anchor = e.position; s.since = now; };
    if (engaged(c) || traveler > 80.f) {
        if (s.phase != Watch) c.clearPath();
        settle();
        return false;
    }
    const plasma::Vector<3, float> off(e.position - s.anchor);
    const unsigned h = mix(unsigned(c.m_id) * 0x9e3779b9u ^ (s.since >> 10));
    switch (s.phase) {
    case Watch: {
        if (off[0] * off[0] + off[1] * off[1] > MovedReach * MovedReach || std::fabs(off[2]) > 1.5f) { settle(); return false; }
        if (now - s.since < standLimit(c.m_id)) return false;
        // Nobody wanders off from a traveler at arm's length.
        if (traveler < 3.5f) { s.since = now - standLimit(c.m_id) + 4000u; return false; }
        // Only on firm ground (not a deck that moves, not mid-air or swimming).
        const plasma::Vector<3, Fixed> centre = e.position;
        if (!w.isOnGround(centre, e.appearance.size)) { s.since = now - standLimit(c.m_id) / 2u; return false; }
        s.home = e.position;
        s.home[2] -= Fixed(e.appearance.size[2] * .5f);   // feet
        if (!pick(w, c, s.home, 2.5f, 6.f, h, s.spot)) {
            s.since = now - standLimit(c.m_id) / 2u;   // look again in a while
            return false;
        }
        // 2.2.20: out at the spot they face the way they walked, and keep that facing.
        {
            const plasma::Vector<3, float> way(s.spot - s.home);
            s.yaw = std::atan2(-way[0], way[1]) * 57.2957795f;
        }
        s.phase = Out;
        s.until = now + 15000u;
        s.best = 1e9f; s.gainAt = now;
        c.clearPath();
    } // and on out at once
    case Out:
        if (walkTo(w, c, s, s.spot, ms, out) || now > s.until) {
            s.phase = Linger;
            s.until = now + 4000u + h % 5000u;
            stand(c, s.yaw);
        }
        return true;
    case Linger:
        // 2.2.20: standing still there (no look about: it was a turn on the spot every two seconds).
        c.clearPath();
        e.acceleration = plasma::Vector<3, float>(0.f, 0.f, 0.f);
        e.rotation[2] = s.yaw;
        if (now > s.until) { s.phase = Back; s.until = now + 16000u; s.best = 1e9f; s.gainAt = now; }
        return true;
    case Back:
        if (walkTo(w, c, s, s.home, ms, out) || now > s.until) {
            c.clearPath();
            e.acceleration = plasma::Vector<3, float>(0.f, 0.f, 0.f);
            settle();
            return false;
        }
        return true;
    }
    return false;
}
}
