// 2.2.222 (the player: "enemies shouldn't respawn in the same biome until you leave that biome and come back, and
// they shouldn't respawn if it hasn't been a full day before they died"): when a fighting enemy a traveler
// (or a pet) killed may stand again. Host only; revision-7 living worlds (the callers gate it).
//
// 2.2.19 rested such a spawn until the second dawn after the fight (dungeon floors the third), whatever the
// traveler did. Now it is sealed (World::applyHit, seal()): it stays down until BOTH
//  (a) a full in-game day (24 game hours, a dungeon floor's beasts two) has passed since it died, and
//  (b) a traveler has left its area since it died: the open country's biome under the spawn's home (the
//      biome country underfoot, wollay::landAt().country, and its climate, night::countryOf: meadow, snow,
//      desert, jungle, savanna, ash, swamp, mushroom), or the dungeon floor it lives on.
// Then release() (WorldUpdate.cpp spawn loop) lets it stand. A creature is made only out of the traveler's
// sight (FoeSpawns.h heldInSight), so coming back it is simply there again.
//
// Departures: watch() looks at each traveler's area twice a second and stamps the area they leave (the
// game minute, day * 1440 + minute of the day). The stamps are kept under the world key
// "nova/foe-rest/departures" (count, then area/stamp pairs; an absent key is an empty ledger, so older
// saves load as they are), written in the background (Database::writeLater) at most every ten seconds.
//
// Save format of a sealed spawn (no new field): its timer holds SealBase + restDays * 1440 + the minute of
// the day it died, its deathDay the day it died. The timer of such a spawn is not run down
// (WorldUpdate.cpp), the dawn's refresh of a zone's extra spawns keeps it (WorldGeneration.cpp), and every
// older check that reads "timer > 0 and deathDay >= today" still sees it resting on its death day. Older
// rests (2.2.19's 2,000,000,000, wild camps', rare elites') are below SealBase and keep their own rules;
// floor keepers, the Scar's guardians, the Endless Tower's keepers, legends and the sleeping hill's titan
// are never sealed (their own rules).
#pragma once
#include "cube/BytesIO.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/Field.h"
#include "cube/NightRoster.h"
#include "cube/Spawn.h"
#include "cube/TownDepths.h"
#include "cube/WollayLands.h"
#include "cube/World.h"
#include "cube/Zone.h"
#include <list>
#include <map>
#include <string>

namespace cube {
namespace foe_rest {

constexpr int SealBase = 2000100000;
constexpr int DayMinutes = 1440;
constexpr int MaxAreas = 1024;
constexpr const char *Key = "nova/foe-rest/departures";

inline int stamp(const World &w) { return w.m_day * DayMinutes + w.getTime() / 60000; }

inline bool sealed(const Spawn &s)
{
    return s.respawnTimeRemaining >= SealBase + DayMinutes && s.respawnTimeRemaining < SealBase + 3 * DayMinutes;
}
inline int restDays(const Spawn &s) { return (s.respawnTimeRemaining - SealBase) / DayMinutes; }
inline int deathStamp(const Spawn &s)
{
    return s.deathDay * DayMinutes + (s.respawnTimeRemaining - SealBase) % DayMinutes;
}

// The spawn a traveler's kill rests: a full day (a floor's beasts two), and until a traveler has left.
inline void seal(World &w, Spawn &s, bool floor)
{
    const int days = floor ? 2 : 1;
    s.respawnTimeRemaining = SealBase + days * DayMinutes + (w.getTime() / 60000) % DayMinutes;
    s.deathDay = w.m_day;
}

inline unsigned floorArea(int townX, int townY, int floor)
{
    return wollay::landHash(0x666c6f72u ^ (unsigned(floor) * 0x9e3779b9u), townX, townY) | 0x80000000u;
}
inline unsigned openArea(World &w, int x, int y)
{
    const wollay::Land land = wollay::landAt(w.m_generationSeed, x, y, w.m_compactSettlements, w.m_livingGeography);
    Field *f = w.getField(x, y);
    const float heat = f ? f->temperature : w.terrainTemperature(x, y, nullptr);
    const float damp = f ? f->humidity : w.terrainHumidity(x, y, nullptr);
    const float fire = f ? f->firelands : 0.f;
    const night::Country c = night::countryOf(int(land.biome), heat, damp, fire);
    return wollay::landHash(land.country, int(c), 0x61726561) & 0x7fffffffu;
}

struct Ledger {
    std::string world;
    int seed = 0;
    bool loaded = false, dirty = false;
    int savedAt = 0, lookStamp = -1;
    std::map<unsigned, int> left;           // area -> the game minute a traveler last left it
    std::map<long long, unsigned> where;    // traveler -> the area they were last seen in (runtime)
    std::map<long long, unsigned> homes;    // spawn creature id -> its area (runtime cache)
};

inline Ledger &ledger(World &w)
{
    static Ledger l;
    if (!l.loaded || l.world != w.m_name || l.seed != w.m_generationSeed) {
        l = Ledger();
        l.world = w.m_name;
        l.seed = w.m_generationSeed;
        l.loaded = true;
        if (!w.m_client && !w.m_name.empty() && w.m_database.isOpen()) {
            BytesIO value;
            bool found = false;
            if (w.m_database.readOptional(Key, value, found) && found && value.available(sizeof(int))) {
                int count = 0;
                value.read(&count, sizeof(count));
                for (int i = 0; i < count && i < MaxAreas && value.available(2 * sizeof(int)); ++i) {
                    unsigned area = 0;
                    int when = 0;
                    value.read(&area, sizeof(area));
                    value.read(&when, sizeof(when));
                    l.left[area] = when;
                }
            }
        }
    }
    return l;
}

inline unsigned travelerArea(World &w, const Creature &p)
{
    int townX = 0, townY = 0, floor = -1;
    const auto &at = p.m_entityData.position;
    if (town_depths::locate(w, at, townX, townY, floor) && floor >= 0) return floorArea(townX, townY, floor);
    return openArea(w, int(at[0]), int(at[1]));
}

inline unsigned spawnArea(World &w, const Zone &z, const Spawn &s)
{
    Ledger &l = ledger(w);
    auto cached = l.homes.find(s.creatureId);
    if (cached != l.homes.end()) return cached->second;
    const int tag = s.questZone[2];
    const unsigned area = town_depths::marked(tag) && z.m_depthTownX >= 0
                              ? floorArea(z.m_depthTownX, z.m_depthTownY, town_depths::floorOf(tag))
                              : openArea(w, int(s.position[0]), int(s.position[1]));
    if (l.homes.size() > 4096) l.homes.clear();
    l.homes[s.creatureId] = area;
    return area;
}

// Twice a second: the area each traveler is in; leaving one stamps it. Saves the ledger now and then.
inline void watch(World &w, const std::list<Creature *> &players)
{
    if (w.m_client || w.m_name.empty() || !w.m_livingGeography) return;
    Ledger &l = ledger(w);
    if (w.getClock() / 500 == l.lookStamp) return;
    l.lookStamp = w.getClock() / 500;
    const int now = stamp(w);
    for (Creature *p : players) {
        if (!p) continue;
        const unsigned area = travelerArea(w, *p);
        auto was = l.where.find(p->m_id);
        if (was != l.where.end() && was->second != area) {
            l.left[was->second] = now;
            l.dirty = true;
        }
        l.where[p->m_id] = area;
    }
    if (l.left.size() > MaxAreas) {
        // The longest-left areas go first.
        while (l.left.size() > MaxAreas) {
            auto oldest = l.left.begin();
            for (auto it = l.left.begin(); it != l.left.end(); ++it)
                if (it->second < oldest->second) oldest = it;
            l.left.erase(oldest);
        }
    }
    if (l.dirty && w.getClock() - l.savedAt >= 10000 && w.m_database.isOpen()) {
        BytesIO value;
        const int count = int(l.left.size());
        value.write(&count, sizeof(count));
        for (const auto &entry : l.left) {
            value.write(&entry.first, sizeof(entry.first));
            value.write(&entry.second, sizeof(entry.second));
        }
        w.m_database.writeLater(Key, value);
        l.dirty = false;
        l.savedAt = w.getClock();
    }
}

// A sealed spawn whose day has passed and whose area a traveler has left since it died: unsealed (its
// timer cleared, the zone saved) and true. Otherwise false and it keeps resting.
inline bool release(World &w, Zone &z, Spawn &s)
{
    const int died = deathStamp(s);
    if (stamp(w) - died < restDays(s) * DayMinutes) return false;
    Ledger &l = ledger(w);
    auto left = l.left.find(spawnArea(w, z, s));
    if (left == l.left.end() || left->second <= died) return false;
    s.respawnTimeRemaining = 0;
    z.m_modified = true;
    return true;
}

} // namespace foe_rest
} // namespace cube
