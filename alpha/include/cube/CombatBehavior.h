// CombatBehavior chooses attacks and movement against enemies.
#pragma once
#include "cube/Behavior.h"
#include <algorithm>
#include <vector>

namespace cube {

// Pursuit memory belongs to a creature, including when its behavior changes or it switches focus.
struct PlayerPursuit {
    struct Track {
        long long player;
        unsigned contact;
        bool escaped = false;
    };
    std::vector<Track> travelers;

    Track *find(long long player) {
        for (auto &track : travelers) if (track.player == player) return &track;
        return nullptr;
    }
    bool follow(long long player, unsigned now) {
        if (auto *track = find(player)) {
            if (now - track->contact >= 18000u) track->escaped = true;
            return !track->escaped;
        }
        travelers.push_back({player, now});
        return true;
    }
    void landed(long long player, unsigned now) {
        if (auto *track = find(player)) *track = {player, now};
        else travelers.push_back({player, now});
    }
    void provoked(long long player, unsigned now) {
        if (auto *track = find(player)) {
            if (track->escaped || now - track->contact >= 18000u) *track = {player, now};
        }
    }
    // Polish pass (the player: a lure angler "had a red health bar, but didn't target me at all"): a traveler escapes only
    // by being away, out of notice range or out of sight, for 18 s without being hit; a traveler in sight within
    // notice range is still in the fight (CombatBehavior keeps the contact), and an escaped one who comes back into
    // sight within it, or leaves for good, opens a new encounter. Before, a creature that landed no blow for 18 s
    // (a kiter, a lurker, one held off by blocks and dodges or the water's edge) gave up on a traveler standing in
    // front of it and ignored them until they walked 30 blocks off or within 5.
    static bool leftEncounter(const Track &track, float distance2, float notice, bool seen) {
        if (!track.escaped) return false;
        if (distance2 > (notice + 6.f) * (notice + 6.f)) return true;
        return seen && distance2 <= notice * notice;
    }
};
inline float pursuitAcceleration(float distance2, float reach) {
    return distance2 < 4.f * reach * reach ? 40.f : 80.f;
}

class CombatBehavior : public Behavior {
public:
    CombatBehavior(float distance);
    CombatBehavior(const CombatBehavior &other)
        : m_specialSkillDelay(other.m_specialSkillDelay),
          m_targetAcquisitionRadius(other.m_targetAcquisitionRadius),
          m_pursuitTime(0),
          m_targetDelay(0)
    {}
    virtual bool Update(Creature *creature, World *world, int elapsed, ServerUpdates *updates);
    virtual Behavior *clone();

    int m_obstructedMs=0, m_detourMs=0;
    float m_detourX=0.f,m_detourY=0.f;
    int m_tideRest=2800, m_tideWindup=0;
    float m_tideAim[3]={0,0,0};
    bool m_returningToRoost=false;
    int m_specialSkillDelay;         // starts at 20000 milliseconds
    float m_targetAcquisitionRadius; // constructor argument
    int m_pursuitTime;               // milliseconds chasing an unreachable target; past 20000 it gives up
    int m_targetDelay;               // milliseconds before it looks for a new target again (3000 after giving up)
};

}
