// The Mushroom Woods ecology: generation, look, behaviour, drops and recipes (Mycology.h,
// notes228/mushroom-content.md). Included once, at the end of Fieldcraft.cpp, which already
// links the world, zone, spawn, formula and update types and owns the plot helpers used here.
#include "cube/Mycology.h"
#include <cstdlib>
#include <unordered_map>

namespace cube { namespace mycology {
namespace {
using Pos = plasma::Vector<3, Fixed>;
using Vec = plasma::Vector<3, float>;
using Vec4 = plasma::Vector<4, float>;

unsigned mix(unsigned seed, int x, int y) { return wollay::landHash(seed ^ 0x4d59434fu, x, y); }

// Host-side per-creature timers. Entries go when the creature dies; one that only despawns
// leaves a few bytes keyed by its permanent generation id, which it reuses when it returns.
struct State { int timer = 0, calm = 0, cooldown = 0; long long target = 0; float lastHp = -1.f; bool anchored = false; Fixed ax, ay; };
std::unordered_map<long long, State> &states()
{
    static std::unordered_map<long long, State> table;
    return table;
}
std::unordered_map<long long, long long> &throwers()
{
    static std::unordered_map<long long, long long> table;
    return table;
}

void scaleAll(Creature::Appearance &a, float f)
{
    a.size *= f;
    a.headScale *= f; a.chestScale *= f; a.handsScale *= f; a.feetScale *= f;
    a.tailScale *= f; a.wingScale *= f; a.shoulderModelScale *= f;
}
// A stalker standing as a cluster of pale caps: one model, no limbs.
void guise(Creature::Appearance &a)
{
    a.headModel = a.hairModel = a.handsModel = a.feetModel = a.shoulderModel = a.wingsModel = a.tailModel = -1;
    a.chestModel = bodySlot(Stalker, PartCount) >= 0 ? bodySlot(Stalker, PartCount) : SpriteShimmerMushroom;
    a.chestScale = .9f;
    a.chestPosition = {0, 0, 0};
    a.size = {1.4f, 1.4f, 1.5f};
}

Creature *nearestPlayer(World &w, const Creature &c, float reach, float &best)
{
    Creature *found = nullptr;
    best = reach * reach;
    for (const auto &entry : w.m_creatures) {
        Creature *p = entry.second;
        if (!p || p->m_entityData.hostilityType != HostilityPlayer || p->m_entityData.hp <= 0) continue;
        const Vec d(p->m_entityData.position - c.m_entityData.position);
        if (std::abs(d[2]) > 6.f) continue;
        const float r = d[0] * d[0] + d[1] * d[1];
        if (r < best) { best = r; found = p; }
    }
    return found;
}

void poison(Creature &t, long long source, float strength, int ms, ServerUpdates &out)
{
    venom::dose(t, source, strength, ms, &out); // patch 748: one rule for every poison (Venom.h)
}

// A cloud of bitter spores: a drifting glow of yellow dust and a poison on whoever stands in
// it with an open line to its heart. Players are hit by the creatures' clouds, enemies by the
// traveler's bomb.
void cloud(World &w, const Pos &at, float radius, float strength, int ms, long long source, bool onPlayers,
           ServerUpdates &out, float pitch)
{
    for (int layer = 0; layer < 2; ++layer) {
        ServerUpdates::ParticlePacket p;
        p.position = at;
        p.type = ParticleGlow;
        p.acceleration = {0, 0, layer ? .55f : .25f};
        p.color = layer ? Vec4(.62f, .66f, .22f, .55f) : Vec4(.86f, .80f, .34f, .78f);
        p.size = layer ? .42f : .3f;
        p.count = int(10 + radius * (layer ? 4 : 6));
        p.spread = radius * (layer ? .55f : .4f);
        out.particles.push_back(p);
    }
    ServerUpdates::SoundPacket hiss{};
    hiss.position = Vec(at); hiss.sound = SoundSwirl; hiss.volume = .55f; hiss.pitch = pitch;
    out.sounds.push_back(hiss);
    const Pos heart = at + Pos(Fixed(0), Fixed(0), Fixed(.8f));
    for (const auto &entry : w.m_creatures) {
        Creature *t = entry.second;
        if (!t || t->m_entityData.hp <= 0 || t->m_id == source) continue;
        const int side = t->m_entityData.hostilityType;
        if (onPlayers ? side != HostilityPlayer : side != HostilityEnemy) continue;
        const Vec d(t->m_entityData.position - at);
        if (std::abs(d[2]) > 3.5f || d[0] * d[0] + d[1] * d[1] > radius * radius) continue;
        if (!w.inRange(heart, t->m_entityData.position, false, radius + 2.f)) continue;
        poison(*t, source, strength, ms, out);
    }
}

void reveal(World &w, Creature &c, Creature *target, State &s, ServerUpdates &out)
{
    auto &e = c.m_entityData;
    const Fixed sole = e.position[2] - Fixed(e.appearance.size[2] * .5f);
    fillAppearance(e.race, e.appearance, 0);
    scaleAll(e.appearance, kinds[Stalker].scale);
    e.position[2] = sole + Fixed(e.appearance.size[2] * .5f);
    e.questZone[2] &= ~Hidden;
    strncpy_s(e.name, kinds[Stalker].name, _TRUNCATE);
    ServerUpdates::ParticlePacket dust;
    dust.position = e.position; dust.type = ParticleLitCube; dust.color = Vec4(.88f, .86f, .78f, 1.f);
    dust.acceleration = {0, 0, 2.2f}; dust.size = .16f; dust.count = 14; dust.spread = .9f;
    out.particles.push_back(dust);
    ServerUpdates::SoundPacket snap{};
    snap.position = Vec(e.position); snap.sound = SoundSwingSlow2; snap.volume = .6f; snap.pitch = .72f;
    out.sounds.push_back(snap);
    s.timer = 0; s.calm = 0; s.target = 0;
    if (!target) return;
    tell::bodyMotion(&out,c,tell::Claw,380);
    c.m_aggro[target->m_id] = 3.f;
    Vec d(target->m_entityData.position - e.position);
    d[2] = 0;
    const float len = std::sqrt(d.squaredLength());
    if (len > .1f) {
        e.velocity = Vec(d[0] / len * 11.f, d[1] / len * 11.f, 6.5f);
    }
    s.target = target->m_id;
    s.timer = 1;
}

void hide(Creature &c, State &s)
{
    auto &e = c.m_entityData;
    const Fixed sole = e.position[2] - Fixed(e.appearance.size[2] * .5f);
    guise(e.appearance);
    e.position[2] = sole + Fixed(e.appearance.size[2] * .5f);
    e.questZone[2] |= Hidden;
    strncpy_s(e.name, "Pale Caps", _TRUNCATE);
    c.m_aggro.clear(); c.m_hitCounts.clear(); c.m_opponentId = 0;
    c.clearPath();
    e.acceleration = {0, 0, 0};
    s = State{};
}

// One plot of a species near (x, y). Returns false when the ground does not hold it.
bool plot(World &w, Zone &z, int x, int y, int ground, int k, int level, unsigned key)
{
    const Kind &kind = kinds[k];
    const int members = k == Moth ? 6 : kind.group;
    bool placed = false;
    for (int m = 0; m < members; ++m) {
        const unsigned h = mix(key, m, k);
        const int px = x + (m % 3) * 3 - 3 + int(h % 3), py = y + (m / 3) * 3 - 1 + int((h >> 4) % 3);
        const int floor = fieldcraft::visibleFloor(w, z, px, py);
        if (floor < 1 || std::abs(floor - ground) > 3 || !fieldcraft::clearPlot(w, z, px, py, floor)) continue;
        auto *s = new Spawn;
        s->hostilityType = HostilityEnemy;
        s->race = kind.rig;
        s->level = (std::max)(1, level + kind.levelBonus);
        s->position = {Fixed(px) + .5f, Fixed(py) + .5f, Fixed(floor + 1)};
        s->rotation = float(h % 360);
        s->spawnRadius = k == Moth ? 64.f : 56.f;
        s->questZone = {0, 0, Tag | k | (k == Stalker ? Hidden : 0)};
        s->setName(k == Stalker ? "Pale Caps" : kind.name);
        // The moths come out after dusk: three for the evening, three before dawn.
        if (k == Moth) {
            if (m < 3) { s->activeFrom = 19 * 3600000 + 1800000; s->activeUntil = 24 * 3600000 - 1; }
            else { s->activeFrom = 0; s->activeUntil = 4 * 3600000 + 1800000; }
        }
        z.m_spawns.push_back(s);
        placed = true;
    }
    return placed;
}

void place(Zone &z, int x, int y, int h, int n, unsigned key, float across = .5f)
{
    if (x / 256 != z.m_position[0] || y / 256 != z.m_position[1]) return;
    Zone::ZoneItem item;
    item.item = goods(n);
    item.position = {Fixed(x) + across, Fixed(y) + .5f, Fixed(h) + .25f};
    item.flags = 1 << ZoneItemFlagGeneratedMaterial;
    item.rotation = float(key % 360);
    z.m_items.push_back(item);
}
bool besideStalk(World &w, Zone &z, int x, int y, int floor)
{
    for (int dx = -2; dx <= 2; ++dx) for (int dy = -2; dy <= 2; ++dy)
        for (int h = 1; h <= 3; ++h) if (w.getBlock(x + dx, y + dy, floor + h, &z).blockType() == BlockTree) return true;
    return false;
}
} // namespace

void sprout(Zone &z, int x, int y, int h, int n)
{
    // Beside the shelf's own herb, in the same block.
    if (n == Button || n == Chanterelle) place(z, x, y, h, n, unsigned(x * 31 + y), .84f);
}

void populate(World &w, Zone &z, int level, bool open)
{
    if (!w.m_livingGeography || !open) return;
    const int zx = z.m_position[0], zy = z.m_position[1], bx = zx * 256, by = zy * 256;
    auto mushroomAt = [&](int x, int y) {
        return wollay::landAt(w.m_generationSeed, x, y, w.m_compactSettlements, w.m_livingGeography).biome == wollay::Mushroom;
    };
    if (!mushroomAt(bx + 128, by + 128)) return;
    const unsigned key = mix(unsigned(w.m_generationSeed), zx, zy);
    // Forage: woodcap buttons on the open moss in one zone of three, a pair of chanterelles at
    // the foot of a mushroom stalk in one zone of five. Both regrow after picking.
    for (int find = 0; find < 2; ++find) {
        const unsigned roll = mix(key, find, 77);
        if (find == 0 ? roll % 3 : roll % 5) continue;
        for (int probe = 0; probe < 8; ++probe) {
            const unsigned h = mix(roll, probe, 13);
            const int x = bx + 10 + int(h % 236), y = by + 10 + int((h >> 9) % 236);
            const int floor = fieldcraft::visibleFloor(w, z, x, y);
            if (floor < 1 || !mushroomAt(x, y)) continue;
            const int top = w.getBlock(x, y, floor, &z).blockType();
            if (find == 0 ? (top != BlockGrass && top != BlockGround) : !besideStalk(w, z, x, y, floor)) continue;
            const int n = find == 0 ? Button : Chanterelle, count = find == 0 ? 2 + int((h >> 20) % 2) : 2;
            for (int c = 0; c < count; ++c) {
                const int px = x + (c & 1), py = y + (c >> 1);
                const int f = fieldcraft::visibleFloor(w, z, px, py);
                if (f >= 1 && std::abs(f - floor) <= 1 && w.getBlock(px, py, f + 1, &z).blockType() == BlockAir)
                    place(z, px, py, f + 1, n, h + unsigned(c));
            }
            break;
        }
    }
    // Creatures: one zone in two holds a group, chosen by rarity tier (common 100, uncommon 30,
    // rare 8). An elder's ground is inhabited one time in three (rarity::keeps).
    if (key % 2) return;
    int k = rarity::pickIndex(SpeciesCount, mix(key, 5, 5), [](int n) { return kinds[n].tier; });
    if (k == Elder && !rarity::keeps(rarity::Rare, mix(key, 6, 6))) k = Hopper;
    for (int probe = 0; probe < 12; ++probe) {
        const unsigned h = mix(key, probe, 41);
        const int x = bx + 28 + int(h % 200), y = by + 28 + int((h >> 11) % 200);
        const int ground = fieldcraft::visibleFloor(w, z, x, y);
        if (ground < 1 || !mushroomAt(x, y) || !fieldcraft::clearPlot(w, z, x, y, ground)) continue;
        if (plot(w, z, x, y, ground, k, level, h)) return;
    }
}

void dress(Spawn &s)
{
    const int k = kind(s.questZone[2]);
    if (k < 0) return;
    auto &a = s.appearance;
    // An elite tint doubles the size at spawn; these keep their own proportions.
    a.appearanceFlags &= ~(1 << AppearanceFlagTinted);
    scaleAll(a, kinds[k].scale);
    auto &m = s.multipliers;
    switch (k) {
    case Hopper: m.hp *= .7f; m.damage *= .7f; break;
    case Crawler: m.hp *= 1.3f; m.armor *= 1.4f; s.specialSkills.push_back(AbilityShellBlock); break;
    case Stalker: m.damage *= 1.15f; s.specialSkills.push_back(AbilityAmbush); break;
    case Bloater: m.hp *= .9f; break;
    case Moth: m.hp *= .45f; m.damage *= .5f; break;
    case Elder: m.hp *= 1.8f; m.armor *= 1.3f; m.damage *= 1.15f; m.attackSpeed *= .8f;
        s.specialSkills.push_back(AbilityQuake); break;
    }
    if (hidden(s.questZone[2])) guise(a);
}

void step(World &w, Creature &c, int ms, ServerUpdates &out, std::set<Zone *> &changed)
{
    auto &e = c.m_entityData;
    const int k = kind(e.questZone[2]);
    if (k < 0 || w.m_client) return;
    if (e.hp <= 0) {
        // A bloater bursts where it falls: a cloud of bitter spores four and a half blocks wide.
        if (k == Bloater && !(e.questZone[2] & Burst)) {
            e.questZone[2] |= Burst;
            cloud(w, e.position, 4.6f, c.attackPower() * .12f, 3600, c.m_id, true, out, .9f);
        }
        states().erase(c.m_id);
        return;
    }
    State &s = states()[c.m_id];
    float best = 0;
    switch (k) {
    case Stalker:
        if (hidden(e.questZone[2])) {
            // Standing still as caps. A blow, or a traveler within five blocks, wakes it.
            e.acceleration = {0, 0, 0};
            e.velocity[0] = e.velocity[1] = 0;
            // Caps do not wander: held where they took root.
            if (!s.anchored) { s.anchored = true; s.ax = e.position[0]; s.ay = e.position[1]; }
            e.position[0] = s.ax; e.position[1] = s.ay;
            if (!c.m_aggro.empty()) {
                Creature *attacker = w.creatureByID(c.m_aggro.begin()->first);
                reveal(w, c, attacker && attacker->m_entityData.hostilityType == HostilityPlayer ? attacker : nullptr, s, out);
                break;
            }
            if ((s.timer += ms) < 250) break;
            s.timer = 0;
            if (Creature *p = nearestPlayer(w, c, 5.f, best))
                if (w.inRange(e.position, p->m_entityData.position, false, 6.f)) reveal(w, c, p, s, out);
            break;
        }
        // The lunge lands once, 380 ms after the caps burst open; Alpha's ambush poisons.
        if (s.timer > 0 && s.timer < 380-tell::FlashLeadMs && s.timer+ms >= 380-tell::FlashLeadMs)
            tell::flashBody(&out,c,w.getClock());
        if (s.timer > 0 && (s.timer += ms) >= 380) {
            s.timer = 0;
            Creature *p = w.creatureByID(s.target);
            if (p && p->m_entityData.hp > 0) {
                Vec d(p->m_entityData.position - e.position);
                if (d.squaredLength() < 3.4f * 3.4f && w.inRange(e.position, p->m_entityData.position, false, 4.f))
                    w.attackCreature(p, &c, c.attackPower() * 1.35f, false, false, 0.f, p->m_entityData.position,
                                     Vec(d[0] * .3f, d[1] * .3f, .2f), &out, &changed, false, AbilityAmbush, nullptr, true);
            }
        }
        // With no fight for 30 s, no traveler within 16 blocks and home within six, it settles
        // back into caps where it stands.
        if ((s.calm += ms) >= 1000) {
            const int elapsed = s.calm;
            s.calm = 0;
            const Vec home(e.position - e.origin);
            if (!c.m_aggro.empty() || nearestPlayer(w, c, 16.f, best) || home.squaredLength() > 36.f) s.cooldown = 0;
            else if ((s.cooldown += elapsed) >= 30000) hide(c, s);
        }
        break;
    case Bloater:
        // Struck, it coughs a small puff of spores (at most every 3.5 s).
        if (s.lastHp < 0) s.lastHp = e.hp;
        s.cooldown = (std::max)(0, s.cooldown - ms);
        if (e.hp < s.lastHp - .5f && s.cooldown == 0) {
            tell::bodyMotion(&out,c,tell::Puff,420);
            s.timer = 420;
            s.cooldown = 3500;
        }
        if (s.timer > 0) {
            if (s.timer > tell::FlashLeadMs && s.timer-ms <= tell::FlashLeadMs) tell::flashBody(&out,c,w.getClock());
            s.timer -= ms;
            if (s.timer <= 0 && e.stunTime <= 0)
                cloud(w,e.position,2.8f,c.attackPower()*.05f,2000,c.m_id,true,out,1.15f);
        }
        s.lastHp = e.hp;
        break;
    case Moth: {
        // A faint blue-green glow after dusk; nothing by day.
        const int t = w.getTime();
        if (t > 5 * 3600000 && t < 19 * 3600000) break;
        if ((s.timer += ms) < 1400 + int(c.m_id & 255)) break;
        s.timer = 0;
        ServerUpdates::ParticlePacket glow;
        glow.position = e.position; glow.type = ParticleGlow; glow.color = Vec4(.42f, 1.f, .84f, .85f);
        glow.acceleration = {0, 0, .18f}; glow.size = .13f; glow.count = 3; glow.spread = .55f;
        out.particles.push_back(glow);
        break;
    }
    case Elder:
        // In a fight, every 9-12 s it draws breath (a deep hiss and a ring of dust) and 1.1 s
        // later breathes out a ring of spores six blocks wide.
        if (c.m_aggro.empty()) { s.timer = 0; break; }
        s.timer += ms;
        if (s.cooldown == 0) s.cooldown = 9000 + int((unsigned(c.m_id) * 2654435761u >> 20) % 3000);
        if (s.timer >= s.cooldown && s.target == 0) {
            s.target = 1;
            tell::bodyMotion(&out,c,tell::Breathe,1100,1.2f);
            ServerUpdates::SoundPacket breath{};
            breath.position = Vec(e.position); breath.sound = SoundSwirl; breath.volume = .7f; breath.pitch = .55f;
            out.sounds.push_back(breath);
        }
        if (s.target == 1 && s.timer-ms < s.cooldown+1100-tell::FlashLeadMs &&
            s.timer >= s.cooldown+1100-tell::FlashLeadMs) tell::flashBody(&out,c,w.getClock());
        if (s.target == 1 && s.timer >= s.cooldown + 1100) {
            cloud(w, e.position - Pos(Fixed(0), Fixed(0), Fixed(e.appearance.size[2] * .3f)), 6.f,
                  c.attackPower() * .09f, 3200, c.m_id, true, out, .7f);
            s.timer = 0; s.target = 0; s.cooldown = 0;
        }
        break;
    default:
        break;
    }
}

bool drop(World &w, Creature &victim, Creature *owner, std::set<Zone *> *changed)
{
    auto &e = victim.m_entityData;
    const int k = kind(e.questZone[2]);
    if (k < 0) return false;
    if (w.m_client) return true;
    // The species' part: always while one of its recipes is unknown to the killer, otherwise
    // one kill in two (stalker and elder always, bloater two in three).
    bool firstFind = false;
    if (owner && owner->m_playerData)
        for (const auto &r : recipes)
            if (r.key == kinds[k].drop &&
                !owner->knowsFormula(kin::of(goods(r.result), owner->m_entityData.classType))) firstFind = true;
    const int roll = std::rand() % 6;
    const bool falls = firstFind || k == Stalker || k == Elder || (k == Bloater ? roll < 4 : roll < 3);
    if (falls) w.dropReservedItem(goods(kinds[k].drop), e.position, 0.f, 1.f, changed, owner);
    if (k == Stalker && std::rand() % 3 == 0) w.dropReservedItem(goods(Thread), e.position, 0.f, 1.f, changed, owner);
    if (k == Elder) {
        for (int n = 0; n < 2; ++n) w.dropReservedItem(goods(CapSlice), e.position, 0.f, 1.f, changed, owner);
        w.dropReservedItem(goods(Thread), e.position, 0.f, 1.f, changed, owner);
    }
    return true;
}

void armBomb(Creature &bomb, const Creature &thrower)
{
    bomb.m_entityData.questZone[2] = BombTag;
    throwers()[bomb.m_id] = thrower.m_id;
}
void burstBomb(World &w, Creature &bomb, ServerUpdates &out, std::set<Zone *> &)
{
    if (w.m_client || bomb.m_entityData.questZone[2] != BombTag) return;
    bomb.m_entityData.questZone[2] = BombSpent;
    long long source = 0;
    auto found = throwers().find(bomb.m_id);
    if (found != throwers().end()) { source = found->second; throwers().erase(found); }
    Creature *thrower = w.creatureByID(source);
    const float strength = (thrower ? thrower->attackPower() : 20.f) * .1f;
    cloud(w, bomb.m_entityData.position, 5.5f, strength, 4800, thrower ? source : 0, false, out, .8f);
}

bool formula(const Item &item, Formula &f)
{
    const Recipe *r = recipeFor(itemIndex(item));
    if (!r) return false;
    for (const auto &use : r->uses)
        if (use.goods >= 0) f.ingredients.push_back({goods(use.goods), use.quantity});
    if (r->flask) {
        Ingredient water;
        water.item.category = ItemCategoryMaterial; water.item.id = MaterialItemWaterFlask; water.item.level = 1;
        water.quantity = 1;
        f.ingredients.push_back(water);
    }
    f.workstationRequired = kinCalling(item) > 0 ? kin::bench(item) : Workstation(r->bench);
    return true;
}
} }
