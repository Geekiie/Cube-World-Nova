// 2.2.16 (the player: "I just walked 4 ponies spawn and fall out of a tree for no reason. You also shouldnt be
// able to just see ANYTHING just spawn in front of you."): where and when a wild creature may appear.
// Host only (World::update's spawn loop, WorldUpdate.cpp), living worlds only; no rand() draws.
//
// seat(): the wild grid puts a group's followers 6-8 blocks round the leader at the LEADER's height, and a
//   leader's own height comes from climbing every solid block of its column, trunk and leaves included. So a
//   follower stood inside a hill, in mid-air over a dip, or (a column with a tree) on top of the canopy,
//   and fell out of it in front of the traveler. Before a wild creature is made, its spot must be walkable
//   natural ground (not wood or leaves) with open air for its whole body; otherwise the nearest such spot
//   within 6 blocks (the column's real ground: climbing only through earth, never through a tree) is taken.
// heldInView(): a wild creature is not made while a traveler within the hold range could see the spot (in
//   front of them with a clear line, or right beside them); it appears as soon as they look away or move
//   on. The client also fades every wild creature in over its first second and across the last blocks of
//   the creature range (GameControllerRender.cpp), so nothing pops even at the edge of sight.
//
// 2.2.222 (the player: "I don't like how they spawn so close and only spawn super close. I want enemies to be
// spawned anywhere in render distance. And I don't want them to just appear near, it should appear that
// they were already there"): the open country's fighting wildlife and night groups (untagged wild spawns,
// night::actor groups) and a dungeon floor's beasts (town_depths Wanderer) are made out to the creature
// range the host's own view draws (published each frame by GameControllerRender.cpp) plus a margin,
// instead of each spawn's own radius (200 blocks for the wild grid and the roam groups, 47-112 on the
// floors). Before, a creature was made at 200 blocks while the default view draws creatures out to ~288,
// so they visibly came into being in front of the traveler, and respawns and the day/night windows made
// them anywhere outside a narrow 96-block view cone. Now (WorldUpdate.cpp spawn loop, host only):
//  * reach(): the activation radius (the creature is let go 20 blocks beyond it, out of sight too);
//  * outerZones(): the loaded zones beyond the 3 x 3 around each traveler that this reach touches; only
//    these wide spawns are considered there;
//  * heldInSight(): an open-country wide spawn is never made inside a traveler's drawn range, so it is
//    simply there when the traveler comes near; except for a traveler who has just arrived (a load, a
//    waypoint: anything that moves more than 48 blocks in a tick) for eight seconds, while the country
//    fills behind the loading screen. Floors fill when the traveler reaches the floor (a floor's beasts
//    exist only for a traveler on it: town_depths::allowed);
//  * spendFar(): at most six creatures a tick are made beyond the spawn's own old radius, so a floor or
//    a fresh view fills over a few frames instead of one long one;
//  * beyond(): a fighting creature with nobody to fight more than 128 blocks from every traveler thinks at
//    the off-screen cadence (GalleryAttention.h: every ~0.2-0.3 s instead of 32 ms); its physics run as
//    before.
#pragma once
#include "cube/Block.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/Field.h"
#include "cube/Spawn.h"
#include "cube/World.h"
#include "cube/WorldDimensions.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <list>
#include <map>
#include <set>
#include <vector>

namespace cube {
namespace foe_spawn {

// The drawn creature range of the host's own view in the open and under rock, in blocks; the render
// thread writes them each frame (publishSight), the world update reads them. A dedicated server, which
// draws nothing, keeps the default view's values.
inline std::atomic<int> &openSight() { static std::atomic<int> reach(288); return reach; }
inline std::atomic<int> &caveSight() { static std::atomic<int> reach(230); return reach; }
inline void publishSight(float open, float cave)
{
    openSight().store((std::max)(120, (std::min)(480, int(open))), std::memory_order_relaxed);
    caveSight().store((std::max)(90, (std::min)(400, int(cave))), std::memory_order_relaxed);
}
constexpr float Margin = 40.f;   // made this far past the drawn range, so the walk in never shows it
constexpr float Held = 4.f;      // never made nearer than the drawn range plus this
constexpr int FarPerTick = 6;
constexpr int ArrivalMs = 8000;

// The activation radius of a wide spawn: open country (floor == false) or a dungeon floor.
inline float reach(const Spawn &s, bool floor)
{
    const float sight = float((floor ? caveSight() : openSight()).load(std::memory_order_relaxed));
    return (std::max)(s.spawnRadius, sight + Margin);
}
inline float widest()
{
    return float((std::max)(openSight().load(std::memory_order_relaxed),
                            caveSight().load(std::memory_order_relaxed))) + Margin;
}

// Travelers who just arrived (runtime only): id -> last position, and the clock until which they count
// as arriving. watch() runs once a tick on the host before the spawn loop.
struct Arrivals {
    std::map<long long, plasma::Vector<3, Fixed>> last;
    std::map<long long, int> until;
    int farStamp = -1, farMade = 0;
};
inline Arrivals &arrivals() { static Arrivals a; return a; }
inline void watch(World &w, const std::list<Creature *> &players)
{
    Arrivals &a = arrivals();
    std::map<long long, plasma::Vector<3, Fixed>> seen;
    for (Creature *p : players) {
        if (!p) continue;
        const auto &at = p->m_entityData.position;
        auto before = a.last.find(p->m_id);
        bool jumped = before == a.last.end();
        if (!jumped) {
            const float dx = float(at[0] - before->second[0]), dy = float(at[1] - before->second[1]);
            const float dz = float(at[2] - before->second[2]);
            jumped = dx * dx + dy * dy + dz * dz > 48.f * 48.f;
        }
        if (jumped) a.until[p->m_id] = w.getClock() + ArrivalMs;
        seen[p->m_id] = at;
    }
    a.last.swap(seen);
    for (auto it = a.until.begin(); it != a.until.end();) {
        if (!a.last.count(it->first) || it->second - w.getClock() <= 0) it = a.until.erase(it);
        else ++it;
    }
}
inline bool arriving(const Creature &p) { return arrivals().until.count(p.m_id) != 0; }

// The loaded zones beyond `inner` (the 3 x 3 around each traveler) within the widest reach of a traveler.
inline void outerZones(World &w, const std::list<Creature *> &players, const std::set<Zone *> &inner,
                       std::vector<Zone *> &out)
{
    if (!w.m_livingGeography) return;
    const float r = widest();
    for (Creature *p : players) {
        if (!p) continue;
        const float px = float(p->m_entityData.position[0]), py = float(p->m_entityData.position[1]);
        const int x0 = int(std::floor((px - r) / BlocksPerZone)), x1 = int(std::floor((px + r) / BlocksPerZone));
        const int y0 = int(std::floor((py - r) / BlocksPerZone)), y1 = int(std::floor((py + r) / BlocksPerZone));
        for (int zx = x0; zx <= x1; ++zx)
            for (int zy = y0; zy <= y1; ++zy) {
                const float nx = (std::max)(float(zx * BlocksPerZone), (std::min)(px, float((zx + 1) * BlocksPerZone)));
                const float ny = (std::max)(float(zy * BlocksPerZone), (std::min)(py, float((zy + 1) * BlocksPerZone)));
                if ((nx - px) * (nx - px) + (ny - py) * (ny - py) > r * r) continue;
                Zone *z = w.zone(zx, zy);
                if (!z || inner.count(z) || std::find(out.begin(), out.end(), z) != out.end()) continue;
                out.push_back(z);
            }
    }
}

// Whether an open-country wide spawn must wait: a traveler (not just arriving) has the spot within the
// drawn creature range.
inline bool heldInSight(World &w, const std::list<Creature *> &players, const Spawn &s)
{
    if (!w.m_livingGeography) return false;
    const float drawn = float(openSight().load(std::memory_order_relaxed)) + Held;
    for (Creature *p : players) {
        if (!p || arriving(*p)) continue;
        const float dx = float(s.position[0] - p->m_entityData.position[0]);
        const float dy = float(s.position[1] - p->m_entityData.position[1]);
        if (dx * dx + dy * dy < drawn * drawn) return true;
    }
    return false;
}

// Counts one of this tick's few creatures made beyond a spawn's own old radius; false once they are spent.
inline bool spendFar(World &w)
{
    Arrivals &a = arrivals();
    if (a.farStamp != w.getClock()) { a.farStamp = w.getClock(); a.farMade = 0; }
    if (a.farMade >= FarPerTick) return false;
    ++a.farMade;
    return true;
}

// Under the open sky, not deep below its column's ground (an old dungeon's or a mission dungeon's rooms keep
// their own radius and the 2.2.16 view hold: a traveler walks down into them from right above).
inline bool openAir(World &w, const Spawn &s)
{
    const Field *f = w.getField(int(std::floor(float(s.position[0]))), int(std::floor(float(s.position[1]))));
    return !f || float(s.position[2]) >= float(f->m_groundZ) - 16.f;
}

// More than `blocks` from every traveler (horizontally).
inline bool beyond(const plasma::Vector<3, Fixed> &at, const std::list<Creature *> &players, float blocks)
{
    for (Creature *p : players) {
        if (!p) continue;
        const float dx = float(at[0] - p->m_entityData.position[0]), dy = float(at[1] - p->m_entityData.position[1]);
        if (dx * dx + dy * dy < blocks * blocks) return false;
    }
    return true;
}

// A plain wild spawn of the overworld: an enemy or wild animal without a behaviour of its own (towns'
// people, legends, scenario actors and keepers have one), not a flier, not a fish.
inline bool wild(const Spawn &s)
{
    if (s.hostilityType != HostilityEnemy || s.m_behavior)
        return false;
    if (s.appearance.appearanceFlags & (1 << AppearanceFlagFlying))
        return false;
    return s.appearance.size[0] < 6.f;
}

inline bool natural(const Block &b)
{
    const int t = b.blockType();
    return b.isSolid() && t != BlockTree && t != BlockLeaves;
}

// Whether a body of the given half-width (blocks) and height can stand with its feet at z.
inline bool standing(World &w, int x, int y, int z, int half, int height)
{
    if (!natural(w.getBlock(x, y, z - 1, nullptr)))
        return false;
    for (int dx = -half; dx <= half; ++dx)
        for (int dy = -half; dy <= half; ++dy)
            for (int k = 0; k < height; ++k) {
                const Block &b = w.getBlock(x + dx, y + dy, z + k, nullptr);
                const int t = b.blockType();
                // Inside the body: no wood, no leaves; the centre column also needs air or nothing solid.
                if (t == BlockTree || t == BlockLeaves)
                    return false;
                if ((dx == 0 && dy == 0) && (b.isSolid() || t == BlockWater))
                    return false;
                if (b.isSolid() && k > 0 && (std::abs(dx) + std::abs(dy)) == 1)
                    return false; // a wall right through the body (a cliff face, a house wall)
            }
    return true;
}

// The real ground of a column near height `around`: up from the column's ground reference through earth
// only (a trunk or leaves stops the climb: the ground is under the tree).
inline bool groundAt(World &w, int x, int y, int around, int &foot)
{
    Field *column = w.getField(x, y);
    if (!column)
        return false;
    int h = column->m_groundZ;
    if (std::abs(h - around) > 40)
        h = around - 12;
    for (int step = 0; step < 64 && natural(w.getBlock(x, y, h, nullptr)); ++step)
        ++h;
    foot = h;
    return true;
}

// Moves a wild spawn onto walkable open ground (see the top). Returns false only when no spot was found
// (the spawn is then made where it was, as before).
inline bool seat(World &w, Spawn &s)
{
    if (!w.m_livingGeography || !wild(s))
        return true;
    const int x0 = int(std::floor(float(s.position[0]))), y0 = int(std::floor(float(s.position[1])));
    const int z0 = int(std::floor(float(s.position[2]) + .01f));
    const Block &here = w.getBlock(x0, y0, z0, nullptr);
    if (here.blockType() == BlockWater || w.getBlock(x0, y0, z0 - 1, nullptr).blockType() == BlockWater)
        return true; // swimmers and waders keep their water
    const int height = (std::max)(2, (std::min)(6, int(std::ceil(s.appearance.size[2] > 0.f ? s.appearance.size[2] : 2.f))));
    const int half = (std::min)(1, int(s.appearance.size[0] * .5f));
    if (standing(w, x0, y0, z0, half, height))
        return true;
    // Underground (a cave, a dungeon floor, a mine) the column's ground is not this place's: a local
    // search up and down only.
    int surface = z0;
    const bool open = groundAt(w, x0, y0, z0, surface) && std::abs(surface - z0) <= 24;
    for (int r = 0; r <= 6; ++r) {
        for (int dx = -r; dx <= r; ++dx) {
            for (int dy = -r; dy <= r; ++dy) {
                if ((std::max)(std::abs(dx), std::abs(dy)) != r)
                    continue;
                const int x = x0 + dx, y = y0 + dy;
                int foot = z0;
                if (open) {
                    if (!groundAt(w, x, y, z0, foot) || foot > z0 + 4 || foot < z0 - 24)
                        continue;
                    if (!standing(w, x, y, foot, half, height))
                        continue;
                } else {
                    bool found = false;
                    for (int k = 0; k <= 12 && !found; ++k) {
                        const int dz = (k & 1) ? (k + 1) / 2 : -(k / 2); // 0, 1, -1, 2, -2 ...
                        if (standing(w, x, y, z0 + dz, half, height)) {
                            foot = z0 + dz;
                            found = true;
                        }
                    }
                    if (!found)
                        continue;
                }
                s.position = plasma::Vector<3, Fixed>(Fixed(x) + Fixed(.5f), Fixed(y) + Fixed(.5f), Fixed(foot));
                return true;
            }
        }
    }
    return false;
}

// Whether a traveler could watch this wild spawn appear: within the hold range and either right beside
// them (12 blocks) or ahead of them (within about 80 degrees of where they face) with a clear line.
// Spawns of short radius (cave floors, keepers' dens) are never held: there the client's fade does it.
// At most 8 sight lines are traced per world tick; over the budget a spawn simply waits for the next tick.
inline bool heldInView(World &w, const std::list<Creature *> &players, const Spawn &s)
{
    if (!w.m_livingGeography || !wild(s) || s.spawnRadius < 90.f)
        return false;
    static int stamp = -1, traces = 0;
    if (stamp != w.getClock()) {
        stamp = w.getClock();
        traces = 0;
    }
    const float hold = (std::min)(96.f, s.spawnRadius * .6f);
    plasma::Vector<3, Fixed> spot = s.position;
    spot[2] += Fixed(1.2f);
    for (Creature *p : players) {
        if (!p)
            continue;
        const auto &e = p->m_entityData;
        const float dx = float(spot[0] - e.position[0]), dy = float(spot[1] - e.position[1]);
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d > hold)
            continue;
        if (d < 12.f)
            return true;
        const float yaw = e.rotation[2] * .017453293f;
        const float facing = (dx * -std::sin(yaw) + dy * std::cos(yaw)) / (std::max)(.01f, d);
        if (facing < .17f)
            continue;
        if (traces >= 8)
            return true;
        ++traces;
        plasma::Vector<3, Fixed> eye = e.position;
        eye[2] += Fixed(e.appearance.size[2] * .4f);
        if (w.inRange(eye, spot, false, hold + 4.f))
            return true;
    }
    return false;
}

}
}
