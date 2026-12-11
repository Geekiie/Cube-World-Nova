#pragma once
// Patch 732 (the player, 2026-12-10: "I found an npc that's stuck and he keeps doing this turn jittering and bugging
// out"): a townsperson who keeps pushing without getting anywhere (a stool in the way, a place to stand that
// something else took, two walkers in one doorway) stops pushing and stands a while instead of shuffling and
// turning on the spot. Each rest in the same place is longer than the last, so one who cannot get through ends
// up standing quietly until the errand changes; the first real stride clears it all.
//
// Host only, friendly townsfolk only, never one in a fight. Nothing is saved or sent: the state is a side table
// keyed by the creature's id, and a rest only withholds that step's own push (World::update, the movement step).
#include <cmath>
#include <unordered_map>

namespace cube { namespace npc_calm {
constexpr float Stride = 0.75f;      // blocks from the anchor that count as getting somewhere
constexpr int Patience = 1500;       // ms of pushing inside one stride before a rest
constexpr int FirstRest = 2200, LongestRest = 18000, Stale = 4000;

struct State {
    float x = 0.f, y = 0.f;     // where the pushing began
    float rx = 0.f, ry = 0.f;   // where the last rest was taken
    int since = 0, restUntil = 0, seen = 0, rest = 0;
    bool pushing = false;
};

inline std::unordered_map<long long, State> &table() {
    static std::unordered_map<long long, State> states;
    return states;
}

// The table's own clock: milliseconds of World::update since the game started (the world's clock is a saved
// one and starts over with another world).
inline int &clock() { static int ms = 1; return ms; }

// Whether the walker rests this step. pushing: it asks to move along the ground this step.
inline bool rests(long long id, float x, float y, bool pushing, int now) {
    auto &states = table();
    if (!pushing) {
        auto found = states.find(id);
        if (found == states.end()) return false;
        State &s = found->second;
        if (now - s.restUntil < 0) { s.seen = now; return false; }   // standing anyway
        if (now - s.seen > Stale) states.erase(found); else s.pushing = false;
        return false;
    }
    // The table is small (walkers that are pushing right now); a long session sheds the stale ones.
    if (states.size() > 512)
        for (auto it = states.begin(); it != states.end();)
            if (now - it->second.seen > Stale && now - it->second.restUntil > Stale) it = states.erase(it); else ++it;
    State &s = states[id];
    if (s.seen && now - s.seen > Stale && now - s.restUntil > 0) s = State{};
    s.seen = now;
    if (now - s.restUntil < 0) return true;
    if (!s.pushing) { s.pushing = true; s.x = x; s.y = y; s.since = now; return false; }
    const float dx = x - s.x, dy = y - s.y;
    if (dx * dx + dy * dy > Stride * Stride) {
        s.x = x; s.y = y; s.since = now;
        // Well away from where it last stood stuck: the next trouble starts with a short rest again.
        const float ex = x - s.rx, ey = y - s.ry;
        if (ex * ex + ey * ey > 4.f) s.rest = 0;
        return false;
    }
    if (now - s.since < Patience) return false;
    s.rest = s.rest ? (s.rest * 2 > LongestRest ? LongestRest : s.rest * 2) : FirstRest;
    s.restUntil = now + s.rest;
    s.rx = x; s.ry = y;
    s.pushing = false;
    return true;
}
}}
