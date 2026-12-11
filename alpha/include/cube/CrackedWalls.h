#pragma once
// Patch 754 (the player, 2026-12-11: "add damaged walls in the dungeons that you can attack to break them open and
// find secrets"): the cracked walls of the floors below a town.
//
// A cracked wall is the plug the floor's painter sets in a sealed mouth (CavernLandscapeRender.inl, the cells
// marked ArtSeal): ground blocks that are destructible and interior, a type nothing else in the world has. Until
// this patch only a bomb opened one. Now any blow does: a melee swing that struck no creature (swing(), from the
// melee strike in World::update), or the traveler's own arrow, bolt or spell stopping against it (shot(), from the
// projectile step). The striking player's own process finds the voxel, as for ore (OreMining.h); the host resolves
// it at once, a guest sends it to the host as a HitPacket aimed at Target (no creature has that id).
//
// The host takes such packets out of the hit lists (take()), checks the striker and the voxel, and wears the wall
// down: each of the first blows knocks a ragged bite out of the wall round the place it landed, and the last one
// (about the fifth; a critical or charged blow counts for more) brings every block of it down. Each lost block is
// an ordinary block edit that never expires (day -1), so the opening reaches every peer, is saved with the zone
// and is laid in again when the floor is carved anew (depth residency), half-broken walls included.
#include "cube/OreMining.h"
#include <array>
#include <algorithm>

namespace cube { namespace cracked_walls {
constexpr long long Target = LLONG_MIN + 0x43524b;
constexpr float Blows = 5.f;       // plain blows to bring a wall down
constexpr int Reach = 14;          // a wall never spreads farther than this from the block struck
constexpr int Most = 1500;         // blocks of one wall

inline bool is(const Block &b) { return b.blockType() == BlockGround && b.isDestructible() && b.isInterior(); }
inline Block opened() { return Block(plasma::Vector<3, unsigned char>(0, 0, 0), BlockAir | (1 << BlockFlagInterior)); }

struct Voxel { int x, y, z; float order; };
// Every block of the wall the struck block belongs to (blocks touching by a face, an edge or a corner).
inline void gather(World &w, int x, int y, int z, std::vector<Voxel> &wall)
{
    const int side = Reach * 2 + 1;
    std::vector<unsigned char> seen(std::size_t(side) * side * side, 0);
    auto slot = [&](int a, int b, int c) { return std::size_t(((c - z + Reach) * side + (b - y + Reach)) * side + (a - x + Reach)); };
    wall.clear();
    wall.push_back({x, y, z, 0.f});
    seen[slot(x, y, z)] = 1;
    for (std::size_t n = 0; n < wall.size() && int(wall.size()) < Most; ++n) {
        const Voxel at = wall[n];
        for (int c = at.z - 1; c <= at.z + 1; ++c)
            for (int b = at.y - 1; b <= at.y + 1; ++b)
                for (int a = at.x - 1; a <= at.x + 1; ++a) {
                    if (std::abs(a - x) > Reach || std::abs(b - y) > Reach || std::abs(c - z) > Reach) continue;
                    unsigned char &mark = seen[slot(a, b, c)];
                    if (mark) continue;
                    mark = 1;
                    if (is(w.getBlock(a, b, c, nullptr))) wall.push_back({a, b, c, 0.f});
                }
    }
}
// Host: how far each struck wall has been worn. A wall is known by where it was struck.
struct Wear { int x, y, z; float done; };
inline std::vector<Wear> &worn() { static std::vector<Wear> list; return list; }

inline void debris(ServerUpdates &out, const Voxel &v, const Block &block, int count, float size, float lift)
{
    ServerUpdates::ParticlePacket bits;
    bits.position = plasma::Vector<3, Fixed>(Fixed(v.x) + Fixed(.5f), Fixed(v.y) + Fixed(.5f), Fixed(v.z) + Fixed(.5f));
    bits.size = size;
    bits.color = plasma::Vector<4, float>(block.color[0] / 255.f, block.color[1] / 255.f, block.color[2] / 255.f, 1.f);
    bits.acceleration = plasma::Vector<3, float>(0.f, 0.f, lift);
    bits.count = count;
    bits.spread = 1.1f;
    out.particles.push_back(bits);
}
inline void sound(ServerUpdates &out, const plasma::Vector<3, Fixed> &at, int id, float pitch, float volume)
{
    ServerUpdates::SoundPacket s;
    s.position = plasma::Vector<3, float>(at);
    s.sound = id;
    s.pitch = pitch;
    s.volume = volume;
    out.sounds.push_back(s);
}
// Host: one blow on a cracked wall.
inline void strike(World &w, const HitPacket &hit, ServerUpdates &out)
{
    if (w.m_client) return;
    Creature *striker = w.creatureByID(hit.attackerId);
    if (!striker || striker->m_entityData.hostilityType != HostilityPlayer || striker->m_entityData.hp <= 0.f) return;
    const int x = toBlock(hit.position[0]), y = toBlock(hit.position[1]), z = toBlock(hit.position[2]);
    if (x < 0 || y < 0 || !is(w.getBlock(x, y, z, nullptr)) || !ore_mining::exposed(w, x, y, z)) return;
    const auto &p = striker->m_entityData.position;
    const float dx = float(p[0]) - (x + .5f), dy = float(p[1]) - (y + .5f), dz = float(p[2]) - (z + .5f);
    const float far2 = dx * dx + dy * dy + dz * dz;
    const bool ranged = hit.stunTime != 0;   // an arrow or a spell (shot()): no arm's reach is asked
    if (ranged ? far2 > 80.f * 80.f : (far2 > 8.f * 8.f || !ore_mining::reachableFace(w, *striker, x, y, z))) return;
    std::vector<Voxel> wall;
    gather(w, x, y, z, wall);
    auto &held = worn();
    auto it = std::find_if(held.begin(), held.end(), [&](const Wear &e) {
        return std::abs(e.x - x) <= 9 && std::abs(e.y - y) <= 9 && std::abs(e.z - z) <= 9;
    });
    if (it == held.end()) {
        if (held.size() >= 64) held.erase(held.begin());
        held.push_back({x, y, z, 0.f});
        it = held.end() - 1;
    }
    const float blow = (std::clamp)(hit.damage, .5f, 3.f);
    it->done += blow;
    // The blocks nearest the blow go first, raggedly.
    for (auto &v : wall) {
        const float ex = float(v.x - x), ey = float(v.y - y), ez = float(v.z - z);
        v.order = ex * ex + ey * ey + ez * ez * .6f + float(ore_mining::keyOf(v.x, v.y, v.z) % 100u) * .022f;
    }
    std::sort(wall.begin(), wall.end(), [](const Voxel &a, const Voxel &b) { return a.order < b.order; });
    int gone = (std::max)(2, int(float(wall.size()) * .12f * blow + .5f));
    const bool falls = it->done >= Blows || int(wall.size()) <= 8 || gone >= int(wall.size());
    if (falls) gone = int(wall.size());
    const plasma::Vector<3, Fixed> at(Fixed(x) + Fixed(.5f), Fixed(y) + Fixed(.5f), Fixed(z) + Fixed(.5f));
    const Block struck = w.getBlock(x, y, z, nullptr);
    const Block open = opened();
    int low[3] = {x, y, z}, high[3] = {x, y, z};
    for (int i = 0; i < gone; ++i) {
        const Voxel &v = wall[std::size_t(i)];
        const Block was = w.getBlock(v.x, v.y, v.z, nullptr);
        // The wall falls as its own blocks: every one when few, a share of a great wall.
        if (falls ? (gone <= 160 || ore_mining::keyOf(v.x, v.y, v.z) % unsigned(gone) < 160u) : i < 6)
            debris(out, v, was, falls ? 2 : 1, falls ? .5f : .34f, falls ? 4.f : 5.f);
        ServerUpdates::BlockPacket change;
        change.position = plasma::Vector<3, int>(v.x, v.y, v.z);
        change.day = -1;   // a secret found stays found
        change.block = open;
        w.setBlock(v.x, v.y, v.z, open, nullptr);
        out.blocks.push_back(change);
        const int q[3] = {v.x, v.y, v.z};
        for (int k = 0; k < 3; ++k) { low[k] = (std::min)(low[k], q[k]); high[k] = (std::max)(high[k], q[k]); }
    }
    // Stone dust in the wall's own colour, paler, hangs where it stood.
    ServerUpdates::ParticlePacket dust;
    dust.position = falls ? plasma::Vector<3, Fixed>(Fixed((low[0] + high[0] + 1) * .5f), Fixed((low[1] + high[1] + 1) * .5f),
                                                     Fixed((low[2] + high[2] + 1) * .5f))
                          : at;
    dust.color = plasma::Vector<4, float>(struck.color[0] / 255.f * .55f + .36f, struck.color[1] / 255.f * .55f + .34f,
                                          struck.color[2] / 255.f * .55f + .31f, .85f);
    dust.size = falls ? .24f : .16f;
    dust.count = falls ? (std::min)(46, 10 + gone / 3) : 5;
    dust.spread = falls ? 2.2f : .7f;
    dust.acceleration = plasma::Vector<3, float>(0.f, 0.f, falls ? 1.4f : 2.f);
    out.particles.push_back(dust);
    if (falls) {
        sound(out, dust.position, SoundDestroy2, .72f, 1.f);
        sound(out, dust.position, SoundSlamGround, .8f, .7f);
        held.erase(it);
    } else {
        const float left = (std::max)(0.f, 1.f - it->done / Blows);
        sound(out, at, SoundHit2, .74f - .16f * (1.f - left), .8f);
        sound(out, at, SoundSmashHit2, .58f + .1f * left, left < .45f ? .62f : .4f);
    }
    if (!w.m_localPlayer)
        w.computeLight(low[0] - 8, low[1] - 8, high[0] + 8, high[1] + 8, 8, nullptr);
}
// Host: blows on cracked walls among a list of hits are resolved and taken out of it.
inline void take(World &w, std::list<HitPacket> &hits, ServerUpdates &out)
{
    if (w.m_client) return;
    for (auto it = hits.begin(); it != hits.end();) {
        if (it->targetId != Target) { ++it; continue; }
        const HitPacket hit = *it;
        it = hits.erase(it);
        strike(w, hit, out);
    }
}
inline void send(World &w, Creature &c, const int at[3], float blow, bool critical, bool ranged, ServerUpdates &out)
{
    HitPacket hit;
    hit.attackerId = c.m_id;
    hit.targetId = Target;
    hit.damage = blow * (critical ? 1.5f : 1.f);
    hit.critical = critical;
    hit.hitType = HitTypeDamage;
    hit.stunTime = ranged ? 1 : 0;
    hit.position = plasma::Vector<3, Fixed>(Fixed(at[0]) + Fixed(.5f), Fixed(at[1]) + Fixed(.5f), Fixed(at[2]) + Fixed(.5f));
    if (!w.m_client) strike(w, hit, out);
    else out.hits.push_back(hit);
}
// The striker's own process: the open cracked block a swing meets, nearest the strike's centre.
inline bool meets(World &w, Creature &c, const plasma::Vector<3, Fixed> &center, float reach, int at[3])
{
    const float r = (std::max)(1.6f, reach) + .6f;
    const float cx = float(center[0]), cy = float(center[1]);
    const auto &body = c.m_entityData;
    const float mid = float(body.position[2]);
    const float half = body.appearance.size[2] * .5f;
    const int z0 = int(std::floor(mid - half - 1.f)), z1 = int(std::floor(mid + half + 1.5f));
    float best = 1e9f;
    for (int y = int(std::floor(cy - r)); y <= int(std::floor(cy + r)); ++y)
        for (int x = int(std::floor(cx - r)); x <= int(std::floor(cx + r)); ++x) {
            const float ex = x + .5f - cx, ey = y + .5f - cy;
            if (ex * ex + ey * ey > r * r) continue;
            for (int z = z0; z <= z1; ++z) {
                if (!is(w.getBlock(x, y, z, nullptr)) || !ore_mining::exposed(w, x, y, z)) continue;
                const float ez = z + .5f - mid;
                const float d = ex * ex + ey * ey + ez * ez * .5f;
                if (d < best && ore_mining::reachableFace(w, c, x, y, z)) { best = d; at[0] = x; at[1] = y; at[2] = z; }
            }
        }
    return best < 1e8f;
}
// The striker's own process, once per swing that struck no creature.
inline void swing(World &w, Creature &c, const plasma::Vector<3, Fixed> &center, float reach, bool charged, ServerUpdates &out)
{
    if (c.m_struckCreatures.count(Target)) return;
    int at[3];
    if (!meets(w, c, center, reach, at)) return;
    c.m_struckCreatures.insert(Target);
    send(w, c, at, charged ? 2.f : 1.f, c.m_criticalStrike != 0, false, out);
}
// The shooter's own process: its arrow, bolt or spell stopped at `position` flying along `stride`. The block it
// stopped against, or for a bursting shot the nearest open cracked block within its burst, takes the blow.
inline void shot(World &w, Creature &c, const plasma::Vector<3, Fixed> &position, const plasma::Vector<3, float> &stride,
                 bool charged, bool bursts, ServerUpdates &out)
{
    const float length = stride.length();
    if (length < .0001f) return;
    const plasma::Vector<3, float> step = stride * (.2f / length);
    plasma::Vector<3, Fixed> probe = position;
    int at[3];
    bool found = false;
    for (int i = 0; i <= int((length + 1.2f) / .2f); ++i, probe += plasma::Vector<3, Fixed>(step)) {
        const int x = toBlock(probe[0]), y = toBlock(probe[1]), z = toBlock(probe[2]);
        const Block &b = w.getBlock(x, y, z, nullptr);
        if (!b.isSolid()) continue;
        if (is(b)) { at[0] = x; at[1] = y; at[2] = z; found = true; }
        break;
    }
    if (!found && bursts) {
        const int px = toBlock(position[0]), py = toBlock(position[1]), pz = toBlock(position[2]);
        int best = 99;
        for (int z = pz - 2; z <= pz + 2; ++z)
            for (int y = py - 2; y <= py + 2; ++y)
                for (int x = px - 2; x <= px + 2; ++x) {
                    const int d = (x - px) * (x - px) + (y - py) * (y - py) + (z - pz) * (z - pz);
                    if (d >= best || d > 6 || !is(w.getBlock(x, y, z, nullptr)) || !ore_mining::exposed(w, x, y, z)) continue;
                    best = d; at[0] = x; at[1] = y; at[2] = z; found = true;
                }
    }
    if (found) send(w, c, at, charged ? 2.f : 1.f, false, true, out);
}
// The watcher's own screen: a cracked wall sheds a grain of its stone now and then. Open cracked blocks near the
// eye are surveyed a band of rows a tick (as ore glints are), and one in sight drops a grain from a side face.
struct Loose { int x, y, z, distance; };
struct Survey {
    std::vector<Loose> seen, next;
    int band = 0, lastTick = -1, x = 0, y = 0, z = 0;
    unsigned dice = 0x7c3bu;
};
inline Survey &survey() { static Survey s; return s; }
inline void scanBand(World &w, Survey &s)
{
    const auto nearer = [](const Loose &a, const Loose &b) { return a.distance < b.distance; };
    const int firstY = s.y - 18 + s.band * 4;
    for (int y = firstY; y < (std::min)(s.y + 19, firstY + 4); ++y)
        for (int x = s.x - 18; x <= s.x + 18; ++x) {
            auto *zone = x >= 0 && y >= 0 ? w.zone(x / BlocksPerZone, y / BlocksPerZone) : nullptr;
            auto *f = zone && zone->m_fields ? w.getField(x, y, zone) : nullptr;
            if (!f || !f->m_size) continue;
            const int bottom = (std::max)(s.z - 5, f->m_baseZ), top = (std::min)(s.z + 10, f->m_baseZ + f->m_size);
            for (int z = bottom; z < top; ++z) {
                if (!is(f->getBlock(z - f->m_baseZ))) continue;
                const int dx = x - s.x, dy = y - s.y, dz = z - s.z, d = dx * dx + dy * dy + dz * dz;
                if (s.next.size() == 80 && s.next.front().distance <= d) continue;
                if (w.getBlock(x + 1, y, z, nullptr).isSolid() && w.getBlock(x - 1, y, z, nullptr).isSolid() &&
                    w.getBlock(x, y + 1, z, nullptr).isSolid() && w.getBlock(x, y - 1, z, nullptr).isSolid())
                    continue;
                if (s.next.size() == 80) { std::pop_heap(s.next.begin(), s.next.end(), nearer); s.next.pop_back(); }
                s.next.push_back({x, y, z, d});
                std::push_heap(s.next.begin(), s.next.end(), nearer);
            }
        }
    if (++s.band == 10) { s.band = 0; s.seen.swap(s.next); s.next.clear(); }
}
template<class Emit> void dust(World &w, const plasma::Vector<3, Fixed> &eye, int clock, Emit emit)
{
    Survey &s = survey();
    const int tick = clock / 120, px = toBlock(eye[0]), py = toBlock(eye[1]), pz = toBlock(eye[2]);
    if (s.lastTick < 0 || tick < s.lastTick || tick - s.lastTick > 12 ||
        std::abs(s.x - px) > 8 || std::abs(s.y - py) > 8 || std::abs(s.z - pz) > 5) {
        s.seen.clear(); s.next.clear(); s.band = 0; s.lastTick = -1;
    }
    if (tick == s.lastTick) return;
    s.lastTick = tick;
    if (!s.band) { s.x = px; s.y = py; s.z = pz; }
    scanBand(w, s);
    if (s.seen.empty()) return;
    s.dice = s.dice * 1664525u + 1013904223u;
    if ((s.dice >> 24) % 5u) return;   // a grain every six tenths of a second or so, wherever walls are near
    const auto &o = s.seen[(s.dice >> 8) % s.seen.size()];
    const Block b = w.getBlock(o.x, o.y, o.z, nullptr);
    if (!is(b)) return;
    static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int t = 0; t < 4; ++t) {
        const auto &f = d[(t + int(s.dice >> 4)) % 4];
        if (w.getBlock(o.x + f[0], o.y + f[1], o.z, nullptr).isSolid()) continue;
        const float u = ((s.dice >> 12) & 255u) / 255.f - .5f, v = ((s.dice >> 20) & 255u) / 255.f - .5f;
        const float x = o.x + .5f + f[0] * .56f + (f[0] ? 0.f : u * .8f), y = o.y + .5f + f[1] * .56f + (f[1] ? 0.f : u * .8f);
        const float z = o.z + .5f + v * .8f;
        if (!w.interactionLine(eye, {Fixed(x), Fixed(y), Fixed(z)}, 26.f)) continue;
        emit(x, y, z, b.color[0] / 255.f, b.color[1] / 255.f, b.color[2] / 255.f);
        return;
    }
}
}} // namespace cube::cracked_walls
