// Patch 723: a zone's late fixed spawns are kept through a population refresh.
//
// The player: "have them go into the building when it's night time" (the farm's stock). Looking at a farm in a
// hidden game showed no stock and no farmhand at all: every dawn (and the first time a traveler enters a
// region) World::refreshZonePopulation takes every spawn past Zone::m_baseSpawnCount out of each loaded
// zone, to make the wild bands anew. A town's works and their people and animals, the city squares, the
// reef's life, the old peoples' guardians and the wild places' people are all appended after that count
// (World::generateZone, from city_quarters::furnish on), so they went with the bands and only came back
// when the zone was loaded again.
//
// Zone::m_lateSpawns lists them. A Keep takes them out of the zone's list while the bands are replaced and
// puts them back after the new bands, so the code between sees the list it always saw. A creature that
// lives from one of them is told its spawn's new slot. One whose id a new band member was given is let go
// as before (the bands' ids are slot numbers, and a bigger band can reach the first late slots).
#pragma once
#include "cube/Creature.h"
#include "cube/Spawn.h"
#include "cube/World.h"
#include "cube/Zone.h"
#include <algorithm>
#include <vector>

namespace cube { namespace late_spawns {
struct Keep {
    World &w;
    Zone &z;
    std::vector<Spawn *> held;
    Keep(World &world, Zone &zone) : w(world), z(zone) {
        if (z.m_lateSpawns.empty()) return;
        const std::size_t base = std::size_t((std::max)(0, z.m_baseSpawnCount));
        for (Spawn *s : z.m_lateSpawns) {
            if (z.m_spawns.size() <= base) break;
            const auto at = std::find(z.m_spawns.begin() + base, z.m_spawns.end(), s);
            if (at == z.m_spawns.end()) continue;
            held.push_back(s);
            z.m_spawns.erase(at);
        }
        z.m_lateSpawns.clear();
    }
    ~Keep() {
        const std::size_t base = std::size_t((std::max)(0, z.m_baseSpawnCount));
        for (Spawn *s : held) {
            bool taken = false;
            for (std::size_t i = base; i < z.m_spawns.size() && !taken; ++i) taken = z.m_spawns[i]->creatureId == s->creatureId;
            if (taken) { delete s; continue; }
            const int slot = int(z.m_spawns.size());
            z.m_spawns.push_back(s);
            z.m_lateSpawns.push_back(s);
            const auto live = w.m_creatures.find(s->creatureId);
            if (live != w.m_creatures.end() && live->second) {
                auto &home = live->second->m_entityData.spawnSlot;
                if (home[0] == z.m_position[0] && home[1] == z.m_position[1]) home[2] = slot;
            }
        }
    }
    Keep(const Keep &) = delete;
    Keep &operator=(const Keep &) = delete;
};
} }
