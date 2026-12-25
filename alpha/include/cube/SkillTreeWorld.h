#pragma once
// 2.2.18 skill trees: the hooks that need the world (hits, kills, techniques). See SkillTree.h.
// Who decides what (Alpha's split, unchanged): a player's own hits are judged on its own client, the
// hits a player takes are applied by that player's process (applyHit for the local player on a local or
// hosting world, the received-hit loop on a remote client), so every hook here acts only for the book's
// owner (world.m_localPlayer).
#include "cube/World.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/ParticleIds.h"
#include "cube/SoundIds.h"
#include "cube/BuffPacket.h"
#include "cube/HitPacket.h"
#include "cube/ServerUpdates.h"
#include "cube/SkillTree.h"
#include "cube/ChargeTravel.h"
#include "cube/SmokeCover.h"
#include "cube/SpellSounds.h"
#include "cube/SpellCraft.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>

namespace cube {
namespace skill_tree {

inline bool owns(const World &w, const Creature *c) { return c && c == w.m_localPlayer && c->m_playerData; }
inline float roll01() { return float(std::rand()) / float(RAND_MAX); }

inline void burst(ServerUpdates *out, const plasma::Vector<3, Fixed> &at, float r, float g, float b, int count,
                  float spread = 1.2f, float size = .14f, float rise = 2.f)
{
    if (!out) return;
    ServerUpdates::ParticlePacket p;
    p.position = at;
    p.type = ParticleGlow;
    p.color = plasma::Vector<4, float>(r, g, b, 1.f);
    p.acceleration = plasma::Vector<3, float>(0.f, 0.f, rise);
    p.spread = spread;
    p.size = size;
    p.count = count;
    out->particles.push_back(p);
}
inline void cue(ServerUpdates *out, const plasma::Vector<3, Fixed> &at, int sound, float pitch = 1.f, float volume = 1.f)
{
    if (!out || sound < 0) return;
    ServerUpdates::SoundPacket s;
    s.position = plasma::Vector<3, float>(at);
    s.sound = sound;
    s.pitch = pitch;
    s.volume = volume;
    out->sounds.push_back(s);
}

// The weapon family bonus of what the creature holds.
inline float weaponFx(const Creature &c, bool magical)
{
    const Item &right = c.m_entityData.equipment.weaponRight, &left = c.m_entityData.equipment.weaponLeft;
    const bool armed = right.category == ItemCategoryWeapon;
    const bool shield = left.category == ItemCategoryWeapon && left.id == WeaponShield;
    float v = 0.f;
    if (shield) v += fx(c, FxShield);
    if (!armed) return v + fx(c, FxFist);
    switch (right.id) {
    case WeaponSword: case WeaponAxe: case WeaponMace:
        v += fx(c, FxOneHanded);
        if (left.category == ItemCategoryWeapon && !shield) v += fx(c, FxDual);
        break;
    case WeaponGreatsword: case WeaponGreataxe: case WeaponGreatmace: v += fx(c, FxTwoHanded); break;
    case WeaponLongsword: v += fx(c, FxLongsword) + fx(c, FxTwoHanded) * .5f; break;
    case WeaponDagger:
        v += fx(c, FxDagger);
        if (left.category == ItemCategoryWeapon && !shield) v += fx(c, FxDual);
        break;
    case WeaponFist: v += fx(c, FxFist); break;
    case WeaponBow: v += fx(c, FxBow); break;
    case WeaponCrossbow: v += fx(c, FxCrossbow); break;
    case WeaponBoomerang: v += fx(c, FxBoomerang); break;
    case WeaponStaff: v += fx(c, FxStaff); break;
    case WeaponWand: v += fx(c, FxWand); break;
    case WeaponBracelet: v += fx(c, FxBracelet); break;
    default: break;
    }
    (void)magical;
    return v;
}
// Whether `a` strikes `t` from behind (outside the front half of t's facing) or out of hiding.
inline bool fromShadow(const Creature &a, const Creature &t)
{
    if (a.m_entityData.currentAbility == AbilitySneak || a.m_stealth > .2f) return true;
    const float yaw = t.m_entityData.rotation[2] * 3.14159265f / 180.f;
    const float fx0 = -std::sin(yaw), fy0 = std::cos(yaw);
    const float dx = float(a.m_entityData.position[0] - t.m_entityData.position[0]);
    const float dy = float(a.m_entityData.position[1] - t.m_entityData.position[1]);
    const float d = std::sqrt(dx * dx + dy * dy);
    if (d < .01f) return false;
    return (dx * fx0 + dy * fy0) / d < -.25f;
}

// ---- the owner's outgoing hits (World::attackCreature, before any defence) -------------------------
inline float outgoing(World &w, Creature &a, Creature &t, float damage, bool critical, bool magical, int ability,
                      bool projectile)
{
    if (!owns(w, &a) || damage <= 0.f) return damage;
    float more = fx(a, FxDamage) + weaponFx(a, magical);
    if (magical) more += fx(a, FxSpell);
    else if (projectile || a.isAttackingFromRange()) more += fx(a, FxRanged);
    else more += fx(a, FxMelee);
    if (t.isBoss()) more += fx(a, FxBossDamage);
    const float maxHp = (std::max)(1.f, t.maxHP());
    const float share = t.m_entityData.hp / maxHp;
    if (share < .30f) more += fx(a, FxExecute);
    if (share >= .999f) more += fx(a, FxFirstStrike);
    const float own = a.m_entityData.hp / (std::max)(1.f, a.maxHP());
    if (own < 1.f) more += fx(a, FxRage) * std::floor((1.f - own) * 10.f);
    if (fx(a, FxBackstab) > 0.f && fromShadow(a, t)) more += fx(a, FxBackstab);
    if (fx(a, FxFarShot) > 0.f) {
        const plasma::Vector<3, float> gap(t.m_entityData.position - a.m_entityData.position);
        if (gap.squaredLength() > 14.f * 14.f) more += fx(a, FxFarShot);
    }
    const int used = ability > 0 && ability < 256 ? ability : a.m_entityData.currentAbility;
    more += abilityFx(a, used, AbDamage);
    float scaled = damage * (std::max)(.1f, 1.f + more);
    if (critical) scaled *= 1.f + (std::max)(0.f, fx(a, FxCritDamage));
    return scaled;
}

// ---- the owner's incoming hits -------------------------------------------------------------------
// The share of a blow that the book takes off (0 none .. .8); `evaded` when it is shrugged off whole.
inline float defence(const Creature &t, bool &evaded)
{
    evaded = false;
    const float evasion = std::clamp(fx(t, FxEvasion), 0.f, .45f);
    if (evasion > 0.f && roll01() < evasion) { evaded = true; return 1.f; }
    float less = fx(t, FxDamageTaken);
    const float share = t.m_entityData.hp / (std::max)(1.f, const_cast<Creature &>(t).maxHP());
    if (share < .35f) less += fx(t, FxLowGuard);
    Creature &me = const_cast<Creature &>(t);
    if (me.isBlocking() || me.findBuff(BuffBulwark)) less += fx(t, FxGuardDR);
    return std::clamp(less, -.5f, .8f);
}
// World::attackCreature: true when the blow was shrugged off (published as a miss by the caller).
inline bool incoming(World &w, Creature &t, float &damage)
{
    if (!owns(w, &t) || damage <= 0.f) return false;
    bool evaded = false;
    const float less = defence(t, evaded);
    if (evaded) return true;
    damage *= 1.f - less;
    return false;
}
inline int stunFor(const Creature &t, int stunMs)
{
    if (stunMs <= 0 || !t.m_playerData) return stunMs;
    return int(float(stunMs) * (1.f - std::clamp(fx(t, FxStunResist), 0.f, .8f)));
}
// A killing blow on a book with Last Stand: it leaves that share of health instead (every 180 s).
inline float lastStand(World &w, Creature &t, float damage, ServerUpdates *out)
{
    Book *b = bookOf(t);
    if (!b || damage <= 0.f || damage < t.m_entityData.hp || fx(t, FxLastStand) <= 0.f) return damage;
    const int now = w.getClock();
    if (b->lastStandReadyAt && now < b->lastStandReadyAt) return damage;
    b->lastStandReadyAt = now + 180000;
    const float keep = t.maxHP() * std::clamp(fx(t, FxLastStand), .02f, .6f);
    burst(out, t.m_entityData.position, 1.f, .85f, .35f, 30, 1.4f, .16f, 4.f);
    cue(out, t.m_entityData.position, SoundLevelUp2, .8f);
    return (std::max)(0.f, t.m_entityData.hp - keep);
}
// The received-hit loop on a remote client (the host already armoured the blow; the book's own share
// and Last Stand are the owner's).
inline void received(World &w, Creature &me, HitPacket &hit, ServerUpdates *out)
{
    if (!me.m_playerData || hit.hitType != HitTypeDamage) return;
    hit.stunTime = stunFor(me, hit.stunTime);
    if (hit.damage <= 0.f) return;
    bool evaded = false;
    const float less = defence(me, evaded);
    if (evaded) { hit.damage = 0.f; burst(out, me.m_entityData.position, .9f, .95f, 1.f, 8, .8f, .10f, 3.f); return; }
    hit.damage *= 1.f - less;
    hit.damage = lastStand(w, me, hit.damage, out);
}

// ---- after the owner's blow landed (lifesteal, mana, burning) --------------------------------------
// Only a direct blow counts (not a poison tick or other lingering harm: `direct` is attackCreature's
// allowBlocking).
inline void afterStrike(World &w, Creature &a, Creature &t, const HitPacket &hit, ServerUpdates *out, bool direct = true)
{
    if (!direct || !owns(w, &a) || hit.hitType != HitTypeDamage || hit.damage <= 0.f || &a == &t) return;
    // 2.2.19: a landed blow is Combat practice (a critical one a little more).
    if (Book *own = bookOf(a)) own->combatMs = 0;
    if (t.m_entityData.hostilityType == HostilityEnemy) practice(a, PracticeCombat, hit.critical ? pace::Critical : pace::Blow); // 2.2.20: SkillTreeFx.h pace
    const float steal = fx(a, FxLifeSteal);
    if (steal > 0.f && a.m_entityData.hp > 0.f) {
        const float heal = (std::min)(hit.damage * steal, (std::max)(0.f, a.maxHP() - a.m_entityData.hp));
        if (heal > .5f) {
            a.m_entityData.hp += heal;
            if (out) {
                HitPacket mend;
                mend.position = a.m_entityData.position;
                mend.attackerId = a.m_id;
                mend.targetId = a.m_id;
                mend.damage = -heal;
                out->hits.push_back(mend);
            }
        }
    }
    const float mana = fx(a, FxManaOnHit);
    if (mana > 0.f) a.m_entityData.mp = (std::min)(1.f, a.m_entityData.mp + mana);
    const float burn = std::clamp(fx(a, FxBurn), 0.f, .9f);
    if (burn > 0.f && t.m_entityData.hp > 0.f && t.m_entityData.hostilityType != HostilityAttackableObject && roll01() < burn) {
        Creature::Buff buff;
        buff.type = BuffPoisoned;
        buff.timeRemaining = 3200;
        buff.sourceId = a.m_id;
        buff.strength = hit.damage * .10f;
        if (t.findBuff(BuffPoisoned)) return; // already burning: no second dose
        t.m_buffs.push_back(buff);
        if (out) {
            BuffPacket packet;
            packet.sourceId = a.m_id;
            packet.targetId = t.m_id;
            packet.buff = buff;
            out->buffs.push_back(packet);
        }
        const bool fire = a.m_entityData.classType == ClassMage;
        burst(out, t.m_entityData.position, fire ? 1.f : .45f, fire ? .45f : .95f, fire ? .12f : .30f, 6, .6f, .10f, 3.f);
    }
}
// Healing the owner gives (a negative hit by the owner), stronger with the book.
inline void healing(World &w, const Creature *healer, HitPacket &hit)
{
    if (!owns(w, healer) || hit.damage >= 0.f || hit.hitType != HitTypeDamage) return;
    hit.damage *= 1.f + (std::max)(0.f, fx(*healer, FxHealPower));
}

// ---- kills ----------------------------------------------------------------------------------------
inline int killXp(const Creature &killer, int xp)
{
    if (xp <= 0) return xp;
    return int(std::lround(float(xp) * (1.f + (std::max)(0.f, fx(killer, FxXp)))));
}
// The owner felled an enemy: combat practice and Battle Hunger.
inline void felled(World &w, Creature &killer, Creature &target, bool keeper, ServerUpdates *out)
{
    Book *b = bookOf(killer);
    if (!owns(w, &killer) || !b || target.m_entityData.hostilityType != HostilityEnemy) return;
    if (keeper) { burst(out, target.m_entityData.position, 1.f, .9f, .45f, 24, 2.f, .16f, 4.f); }
    else if (target.isBoss()) { burst(out, target.m_entityData.position, 1.f, .9f, .45f, 16, 1.6f, .14f, 4.f); }
    // 2.2.19: a felled enemy is Combat practice; Battle Rhythm and friends take time off every recovery.
    practice(killer, PracticeCombat, keeper ? pace::KeeperKill : target.isBoss() ? pace::BossKill : pace::Kill); // 2.2.20: pace
    if (const int refresh = int(fx(killer, FxKillRefresh)))
        for (auto &cd : killer.m_skillCooldowns)
            if (!ultimateAbility(cd.first)) cd.second = (std::max)(0, cd.second - refresh); // 2.2.222: an ultimate keeps its own
    const float heal = fx(killer, FxKillHeal) * killer.maxHP();
    if (heal > 0.f && killer.m_entityData.hp > 0.f) {
        killer.m_entityData.hp = (std::min)(killer.maxHP(), killer.m_entityData.hp + heal);
        if (out) {
            HitPacket mend;
            mend.position = killer.m_entityData.position;
            mend.attackerId = killer.m_id;
            mend.targetId = killer.m_id;
            mend.damage = -heal;
            out->hits.push_back(mend);
        }
    }
}

// ---- techniques -----------------------------------------------------------------------------------
// 2.2.19: a technique is cast (useTechnique: its costs, its boon, heal, ward, buff, leap and taunt, then its
// first strike or a field for the later ones), and its strikes land by shape (strike). Fields pulse from
// stepFields, every frame of the owner's tick (SkillTreeView.inl). Every cast and pulse is also written to
// Book::casts for the client's look (SkillTreeView.inl), and the caster's pose to Book::pose*.
typedef plasma::Vector<3, float> V3f;
typedef plasma::Vector<3, Fixed> V3x;
inline V3x fromRaw(long long x, long long y, long long z) { return V3x(Fixed(x), Fixed(y), Fixed(z)); }
// The caster's aim on the ground plane (unit).
inline V3f groundAim(const Creature &c)
{
    V3f aim = c.m_entityData.attackRotation;
    aim[2] = 0.f;
    if (aim.squaredLength() < .01f) {
        const float yaw = c.m_entityData.rotation[2] * 3.14159265f / 180.f;
        aim = V3f(-std::sin(yaw), std::cos(yaw), 0.f);
    }
    aim.normalize();
    return aim;
}
inline bool foeOf(World &w, Creature &c, Creature *foe)
{
    return foe && foe != &c && foe->m_entityData.hp > 0.f && w.isHostile(&c, foe) &&
           foe->m_entityData.hostilityType != HostilityAttackableObject;
}
// The foe nearest the aim (within `reach` and `degrees` of it), or null.
inline Creature *aimedFoe(World &w, Creature &c, const V3f &aim, float reach, float degrees)
{
    Creature *best = nullptr;
    float bestScore = 1.e9f;
    const float cosLimit = std::cos(degrees * 3.14159265f / 180.f);
    for (auto &entry : w.m_creatures) {
        Creature *foe = entry.second;
        if (!foeOf(w, c, foe)) continue;
        V3f gap(foe->m_entityData.position - c.m_entityData.position);
        const float up = gap[2];
        gap[2] = 0.f;
        const float d = gap.length();
        if (d > reach || std::fabs(up) > reach * .6f + 4.f) continue;
        const float facing = d > .01f ? (gap[0] * aim[0] + gap[1] * aim[1]) / d : 1.f;
        if (facing < cosLimit) continue;
        if (!w.inRange(c.sightPosition(), foe->sightPosition(), true, reach + 2.f)) continue;
        const float score = d * (2.f - facing);
        if (score < bestScore) { bestScore = score; best = foe; }
    }
    return best;
}
inline void poison(World &w, Creature &a, Creature &t, float damage, ServerUpdates *out)
{
    if (t.m_entityData.hp <= 0.f || t.findBuff(BuffPoisoned)) return;
    Creature::Buff buff;
    buff.type = BuffPoisoned;
    buff.timeRemaining = 3200;
    buff.sourceId = a.m_id;
    buff.strength = (std::max)(1.f, damage * .10f);
    t.m_buffs.push_back(buff);
    if (out) {
        BuffPacket packet;
        packet.sourceId = a.m_id;
        packet.targetId = t.m_id;
        packet.buff = buff;
        out->buffs.push_back(packet);
    }
    (void)w;
}
inline void mendOne(World &w, Creature &healer, Creature &who, float amount, ServerUpdates &out, std::set<Zone *> *mended)
{
    const float give = (std::min)(amount, (std::max)(0.f, who.maxHP() - who.m_entityData.hp));
    if (give <= .5f) return;
    HitPacket mend;
    mend.position = who.m_entityData.position;
    mend.attackerId = healer.m_id;
    mend.targetId = who.m_id;
    mend.damage = -give;
    if (&who == &healer) {
        who.m_entityData.hp += give;
        out.hits.push_back(mend);
    } else {
        out.hits.push_back(mend);
        if (!w.m_client && mended) w.applyHit(mend, &out, mended);
    }
}
// A ward (Alpha's mana shield) worth `share` of the caster's health.
inline void ward(World &w, Creature &c, float share, int ms, ServerUpdates &out, int index)
{
    if (share <= 0.f) return;
    Creature::Buff buff;
    buff.type = BuffManashield;
    buff.visualId = static_cast<unsigned short>(tid(index));
    buff.timeRemaining = ms;
    buff.sourceId = c.m_id;
    buff.strength = c.maxHP() * (std::min)(share, .8f);
    w.applyBuff(&c, buff, &out);
}
inline void noteCast(Book &b, int index, bool pulse, const V3x &from, const V3x &to, const V3f &aim, float reach, float width)
{
    Cast &k = b.casts[b.castSerial % CastCount];
    k.serial = ++b.castSerial;
    k.technique = short(index);
    k.pulse = pulse;
    k.ox = from[0].raw; k.oy = from[1].raw; k.oz = from[2].raw;
    k.tx = to[0].raw; k.ty = to[1].raw; k.tz = to[2].raw;
    k.ax = aim[0]; k.ay = aim[1];
    k.reach = reach; k.width = width;
}
inline bool queueField(Book &b, int index, int waitMs, int pulses, const V3x &at, const V3f &aim, float power, bool follow, bool echo,
                       bool windup = false)
{
    for (auto &f : b.fields) {
        if (f.technique >= 0 && f.pulsesLeft > 0) continue;
        f.technique = short(index);
        f.waitMs = waitMs;
        f.pulsesLeft = pulses;
        f.x = at[0].raw; f.y = at[1].raw; f.z = at[2].raw;
        f.ax = aim[0]; f.ay = aim[1];
        f.power = power;
        f.follow = follow;
        f.echo = echo;
        f.windup = windup;
        return true;
    }
    return false;
}
// 2.2.222: an ultimate's next phase, from where this one went off (its own delay after `thenMs`).
inline void queueThen(Book &b, const Technique &t, const V3x &at, const V3f &aim, float power)
{
    if (t.then < 0 || t.then >= TechniqueTotal) return;
    const Technique &next = technique(t.then);
    queueField(b, t.then, (std::max)(1, t.thenMs + (std::max)(0, next.delayMs)), (std::max)(1, next.pulses), at, aim, power, next.follow, false);
}
// One strike of a technique: every foe its shape holds is struck (centre: the caster for a cone, a line and a
// chain; the area's middle for a ring or a spot). Returns how many foes it struck.
// Directional release motes and a localized contact accent. Never consume a combat
// RNG roll for cosmetics. A crowd or chain produces only one extra sound per beat.
inline void attackFx(ServerUpdates &out, const Technique &t, const attack_motion::Profile &motion,
                     const V3x &at, const V3f &aim, bool contact, bool audible)
{
    using E = attack_motion::Accent;
    using A = attack_motion::Action;
    int sound = SoundSwordHit03;
    int type = ParticleGlow;
    float gravity = -2.f, size = .095f;
    switch (motion.accent) {
    case E::Stone: sound = spellsound::EarthCrunch; type = ParticleLitCube; gravity = -10.f; size = .16f; break;
    case E::Shield: sound = SoundShieldSlam; size = .13f; break;
    case E::Arrow: sound = SoundHitArrow; gravity = -4.f; break;
    case E::Ember: sound = SoundFireHit; type = ParticleFire; gravity = 4.f; break;
    case E::Water: sound = SoundWatersplashHit; gravity = -8.f; break;
    case E::Spark: sound = spellsound::ElectricZap; size = .075f; break;
    case E::Rune: sound = SoundMagic02; gravity = 3.f; break;
    case E::Shadow: sound = SoundBlade2; gravity = 1.f; break;
    case E::Thorn: sound = SoundSpikeTrap; type = ParticleLitCube; gravity = -5.f; break;
    case E::Arcane: sound = SoundChannelHit; gravity = 2.f; break;
    case E::Steel: break;
    }
    if (contact && audible && t.landSound < 0 && t.hitSound < 0)
        cue(&out, at, sound, t.pulses > 1 ? 1.08f : .95f, t.pulses > 1 ? .35f : .58f);
    const bool ground = motion.action == A::Stamp || motion.action == A::LowCut;
    const bool fan = motion.action == A::Scatter || motion.action == A::Sweep || motion.action == A::Open;
    const V3f side(-aim[1], aim[0], 0.f);
    for (int i = contact ? 0 : -1; i <= (contact ? 0 : 1); ++i) {
        const float lateral = fan ? .78f*i : .19f*i;
        const float height = ground ? .22f : motion.action == A::Sky ? 1.7f + .34f*i : 1.06f + .12f*i;
        ServerUpdates::ParticlePacket p{};
        p.position = contact ? at : at + V3x(aim * (.75f - .18f*i*i) + side * lateral + V3f(0.f,0.f,height));
        p.color = plasma::Vector<4,float>(t.r,t.g,t.b,1.f);
        p.type = type;
        p.size = size;
        p.count = contact ? 6 : 3;
        p.spread = contact ? .85f : .36f;
        p.acceleration = aim * (contact ? 1.5f : 3.f) + side * (i * 3.f) + V3f(0.f,0.f,gravity);
        out.particles.push_back(p);
    }
}

#include "cube/ArcaneMissiles.inl"

inline int strike(World &w, Creature &c, int index, const V3x &centre, const V3f &aim, float power, ServerUpdates &out,
                  Creature *contact = nullptr)
{
    const Technique &t = technique(index);
    Book *b = bookOf(c);
    if (!b || c.m_entityData.hp <= 0.f) return 0;
    const float wider = 1.f + (std::max)(-.5f, techMod(c, index, AbRadius));
    if(index==TkArcaneMissiles && !contact) {
        if(&c!=w.m_localPlayer)return 0;
        World::MissileFlight flight;
        flight.reach=t.range*wider;
        flight.leap=8.f*wider;
        const auto origin=c.sightPosition();
        auto *target=missiles::pick(w,c,origin,groundAim(c),flight);
        if(!target)return 0;
        const int jumps=int(std::lround(t.width+techMod(c,index,AbExtra)));
        missiles::launch(w,c,origin,*target,power,jumps,flight,out);
        return 1;
    }
    const float knock = t.knock + techMod(c, index, AbKnock);
    const int slowMs = t.slowMs + int(techMod(c, index, AbSlow));
    const float stun = (std::min)(1.f, t.stun + techMod(c, index, AbStun));
    const float burnChance = (std::min)(.95f, t.burn + techMod(c, index, AbBurn));
    const float drain = (std::min)(.8f, t.drain + techMod(c, index, AbDrain));
    const float base = t.magical ? c.spellPower() : c.attackPower();
    const auto &me = c.m_entityData;
    std::set<Zone *> changed;
    int struck = 0;
    float drained = 0.f;
    const bool ult = (t.flags & TkUltimate) != 0;
    V3x lastStruck = centre;
    auto hitOne = [&](Creature *foe, float scale, const V3f &pushDir) {
        lastStruck = foe->m_entityData.position;
        // 2.2.222: a boss takes seven tenths of an ultimate's blow, shrugs off its stun and is barely moved by it.
        const bool resists = ult && foe->isBoss();
        V3f push = pushDir;
        push[2] = 0.f;
        if (push.squaredLength() > .0001f) push.normalize();
        // The shape has already chosen the direction of a pull. Applying a
        // negative magnitude again used to push targets out of a vortex.
        push *= std::fabs(knock) * (resists ? .4f : 1.f);
        push[2] = knock > 0.f ? 4.f : 1.f;
        const bool finish=index==TkHeadshot && foe->m_entityData.hp<foe->maxHP()/3.f;
        if(index==TkFlamePillar && !foe->isBoss())push[2]=8.f;
        if(index==TkWhirlpool) {
            const float x=push[0];push[0]-=.62f*push[1];push[1]+=.62f*x;
        }
        const float damage = base * t.power * power * scale * (1.15f - roll01() * .3f) * (resists ? .7f : 1.f);
        const bool critical = c.rollCritical();
        float dealt = critical ? damage * 2.f : damage;
        // Patch 730 (the player: "on an enemy it just made them slow, didn't do any damage"): armour takes a flat amount
        // off every blow, which left a light ability's cut (Hamstring, a field's beats) at almost nothing; at
        // least half of what the ability deals gets through. And an enemy finding its way round something
        // (Alpha marks it dodging, so every blow on it missed) is still caught by an ability's area.
        if (!w.m_client && foe->m_entityData.hostilityType != HostilityPlayer) {
            const float guard = t.magical ? foe->resistance() : foe->armor();
            if (guard > 0.f && dealt - guard < dealt * .5f) dealt = dealt * .5f + guard;
        }
        const bool dodging = foe->m_entityData.binaryToggles.dodge != 0;
        if (dodging) foe->m_entityData.setToggles(1 << CreatureToggleDodge, false);
        const bool landed = w.attackCreature(foe, &c, dealt, critical, true, resists ? 0.f : index==TkFrostNova && !foe->isBoss()?1.f:stun, foe->m_entityData.position, push, &out,
                                             &changed, t.magical, AbilityNone, nullptr, true);
        if (dodging) foe->m_entityData.setToggles(1 << CreatureToggleDodge, true);
        // The slow, the burning and the drain only follow a blow that landed (a parried or warded one does neither).
        if (!landed) return;
        if(finish)c.m_skillCooldowns[tid(index)]/=2;
        if(index==TkRuneBlade && struck<3)c.m_entityData.mp=(std::min)(1.f,c.m_entityData.mp+.045f);
        if (slowMs > 0 && !w.m_client) foe->m_entityData.slowedTime = (std::max)(foe->m_entityData.slowedTime, slowMs);
        if (burnChance > 0.f && roll01() < burnChance) poison(w, c, *foe, dealt, &out);
        drained += dealt * drain;
        const auto motion = attack_motion::profile(tid(index));
        if (motion) attackFx(out, t, motion, foe->sightPosition(), aim, true, struck == 0);
        else burst(&out, foe->m_entityData.position, t.r, t.g, t.b, 6, .6f, .11f, 3.f);
        if (t.landSound >= 0) { // Patch 733: the cut is seen and heard where it lands
            burst(&out, foe->m_entityData.position, .86f, .10f, .08f, 9, .5f, .10f, -3.f);
            // Patch 749: under the weapon's own hit sound (World::attackCreature), which is now heard as well.
            cue(&out, foe->m_entityData.position, t.landSound, .94f + roll01() * .12f, .7f);
        }
        ++struck;
    };
    if(index==TkArcaneMissiles && contact) {
        hitOne(contact,1.f,aim);
    } else if (t.flags & TkHit) {
        switch (t.shape) {
        case ShRing: case ShPoint: case ShSelf: {
            const float radius = (t.shape == ShSelf ? 3.f : t.width) * wider;
            V3x eye = centre;
            eye[2] += Fixed(1.2f);
            for (auto &entry : w.m_creatures) {
                Creature *foe = entry.second;
                if (!foeOf(w, c, foe)) continue;
                if (t.flags & TkHop) {
                    // Patch 730: a hop's beat goes off as the caster comes down (Worldbreaker struck nothing:
                    // its ring was measured from the caster still in the air, above the foes it landed on).
                    V3f gap(foe->m_entityData.position - centre);
                    const float up = gap[2];
                    gap[2] = 0.f;
                    if (gap.length() > radius + .8f || up > 4.f || up < -(radius + 9.f)) continue;
                } else if (!w.inRange(eye, foe->sightPosition(), true, radius + .8f)) continue;
                V3f away(foe->m_entityData.position - centre);
                if(index==TkRingOfFire && std::hypot(away[0],away[1])<2.f)continue;
                if(index==TkEarthenWall) {
                    if(std::fabs(away[0]*aim[0]+away[1]*aim[1])>1.55f)continue;
                    away=aim;
                }
                if (knock < 0.f) away = away * -1.f;
                hitOne(foe, 1.f, away);
            }
            break;
        }
        case ShCone: {
            const float reach = t.range * wider, cosLimit = std::cos((std::min)(170.f, t.width * wider) * 3.14159265f / 180.f);
            for (auto &entry : w.m_creatures) {
                Creature *foe = entry.second;
                if (!foeOf(w, c, foe)) continue;
                V3f gap(foe->m_entityData.position - centre);
                const float up = gap[2];
                gap[2] = 0.f;
                const float d = gap.length();
                if (d > reach + .8f || std::fabs(up) > 5.f) continue;
                if (d > 1.2f && (gap[0] * aim[0] + gap[1] * aim[1]) / d < cosLimit) continue;
                if (!w.inRange(c.sightPosition(), foe->sightPosition(), true, reach + 2.f)) continue;
                hitOne(foe, 1.f, knock < 0.f ? gap * -1.f : gap);
            }
            break;
        }
        case ShLine: {
            auto &run=attack_motion::chargeTravel();
            const bool charging=index==TkCharge;
            const float length=charging?V3f(me.position-centre).length():t.range*wider, half=t.width;
            for (auto &entry : w.m_creatures) {
                Creature *foe = entry.second;
                if (!foeOf(w, c, foe)) continue;
                V3f gap(foe->m_entityData.position - centre);
                const float up = gap[2];
                gap[2] = 0.f;
                const float along = gap[0] * aim[0] + gap[1] * aim[1];
                const float side = std::fabs(gap[0] * aim[1] - gap[1] * aim[0]);
                if (along < -1.f || along > length + .8f || side > half + .9f || std::fabs(up) > 5.f) continue;
                if (!(t.flags & TkLeap) && !w.inRange(c.sightPosition(), foe->sightPosition(), true, length + 2.f)) continue;
                if(charging && (!w.inRange(c.sightPosition(),foe->sightPosition(),true,length+4.f) ||
                   !run.struck.insert(foe->m_id).second))continue;
                V3f side3(gap[0] - aim[0] * along, gap[1] - aim[1] * along, 0.f);
                hitOne(foe, 1.f, (t.flags & TkLeap) ? side3 + aim * .5f : aim);
            }
            break;
        }
        case ShChain: {
            const int jumps = (std::max)(0, int(std::lround(t.width + techMod(c, index, AbExtra))));
            // 2.2.222: a chain `around` the caster takes the nearest foe on any side.
            const bool around = (t.flags & TkAround) != 0;
            Creature *at = aimedFoe(w, c, aim, t.range * wider, around ? 180.f : 35.f);
            if (!at && !around) at = aimedFoe(w, c, aim, t.range * wider * .6f, 80.f);
            std::set<Creature *> done;
            Creature *from = &c;
            float scale = 1.f;
            for (int k = 0; at && k <= jumps; ++k) {
                done.insert(at);
                V3f push(at->m_entityData.position - from->m_entityData.position);
                if (knock < 0.f) push = push * -1.f;
                hitOne(at, scale, push);
                noteCast(*b, index, true, from->m_entityData.position, at->m_entityData.position, aim, 0.f, 0.f);
                scale *= .85f;
                from = at;
                Creature *next = nullptr;
                float bestD = 8.f * wider;
                for (auto &entry : w.m_creatures) {
                    Creature *foe = entry.second;
                    if (!foeOf(w, c, foe) || done.count(foe)) continue;
                    const float d = V3f(foe->m_entityData.position - from->m_entityData.position).length();
                    if (d < bestD && w.inRange(from->sightPosition(), foe->sightPosition(), true, bestD)) { bestD = d; next = foe; }
                }
                at = next;
            }
            break;
        }
        default: break;
        }
    }
    // A mending field heals you and the friends inside it.
    if (t.flags & TkMend) {
        const float heal = (t.heal + techMod(c, index, AbHeal)) * power * (1.f + (std::max)(0.f, fx(c, FxHealPower)));
        const float radius = (t.shape == ShRing || t.shape == ShPoint ? t.width : 6.f) * wider;
        std::set<Zone *> mended;
        V3x eye = centre;
        eye[2] += Fixed(1.2f);
        for (auto &entry : w.m_creatures) {
            Creature *ally = entry.second;
            if (!ally || ally->m_entityData.hp <= 0.f || (ally != &c && w.isHostile(&c, ally))) continue;
            const int h = ally->m_entityData.hostilityType;
            if (h != HostilityPlayer && h != HostilityPet) continue;
            if (!w.inRange(eye, ally->sightPosition(), true, radius + .8f)) continue;
            mendOne(w, c, *ally, ally->maxHP() * heal, out, &mended);
            burst(&out, ally->m_entityData.position, t.r, t.g, t.b, 6, .6f, .10f, 3.f);
        }
    }
    if (drained > .5f) mendOne(w, c, c, drained, out, nullptr);
    for (Zone *z : changed) {
        z->m_modified = true;
        out.items.push_back(ServerUpdates::ItemListPacket(*z));
    }
    // 2.2.222: an ultimate's strike is heard where it lands (and by everyone near it), and a strike far from the
    // caster's spot of the moment still shows where it went off (a delayed line from where it was cast).
    if (t.hitSound >= 0) {
        const V3x heard = t.shape == ShRing || t.shape == ShPoint || t.shape == ShSelf ? centre : t.shape == ShChain ? lastStruck : me.position;
        cue(&out, heard, t.hitSound, .92f + roll01() * .12f, ult ? 1.f : .8f);
        if (ult) burst(&out, heard, t.r, t.g, t.b, 18, 1.6f, .16f, 3.f);
    }
    if(index!=TkArcaneMissiles && (index!=TkCharge || struck))noteCast(*b, index, true, ult && (t.shape == ShLine || t.shape == ShCone) ? centre : me.position, centre, aim, t.range * wider,
             t.width * (t.shape == ShCone ? 1.f : wider));
    return struck;
}
// Patch 749: what the owner was doing as its technique's pose began (the owner's own client only; never saved
// or sent). An ordinary attack stays the creature's current ability for ten seconds after its swing (Alpha
// rests in it with the weapon out), so "no ability running" cannot be the test for showing a pose: in a fight
// it is never true. The pose takes the figure from a swing, a shot or a cast (running or over), never from a
// seat, a mount, a guard, a charge being held or a ray, and gives it back to an ability begun after it
// (SkillTreeView.inl pose).
struct PoseMark {
    int ability = 0, clock = 0; // the current ability and its clock as the pose began
    int holdMs = 0;             // Technique::strokeMs: the left button's attacks wait this long
    int lastTechnique = -1;
    bool shows = true;
};
inline PoseMark &poseMark() { static PoseMark mark; return mark; }
inline void markPose(const Creature &c, int holdMs)
{
    const auto &e = c.m_entityData;
    PoseMark &mark = poseMark();
    mark.ability = e.currentAbility;
    mark.clock = e.timeSinceAbility;
    mark.holdMs = holdMs;
    mark.shows = true;
    mark.lastTechnique = -1;
    switch (e.currentAbility) { // what lasts as long as it is held or chosen keeps its own pose
    case AbilitySit: case AbilitySleep: case AbilityEat: case AbilityDrink: case AbilityRidePet: case AbilitySailBoat:
    case AbilityOfferPetFood: case AbilityPetFood: case AbilityPresentItem: case AbilityTeleportToCity:
    case AbilityIntercept: case AbilityParry: case AbilityBlock: case AbilitySneak: case AbilitySupportRay:
    case AbilityHealingStream: case Ability29: case Ability35: case AbilityChargeFireball: case AbilityCrush:
    case AbilitySwirl: case AbilityMonsterCharge: case AbilityChargedShot: case AbilitySalvo:
    case AbilityChargeBoomerang:
        mark.shows = false;
        break;
    default: break;
    }
}
// Whether the owner's pose is drawn over its current ability this frame.
inline bool poseShows(const Creature &c, const Book &b)
{
    if (!b.poseAnimation || b.poseMs >= b.poseLength) return false;
    const auto &e = c.m_entityData;
    if (isTechnique(b.poseAnimation) && e.stunTime<=0 && e.actionLockTime<=0 &&
        b.poseMs<(std::max)(poseMark().holdMs,attack_motion::profile(b.poseAnimation).commit()))return true;
    if (e.currentAbility == AbilityNone) return true;
    const PoseMark &mark = poseMark();
    return mark.shows && e.currentAbility == mark.ability && e.timeSinceAbility >= mark.clock;
}
// Whether the owner's stroke is still being made (GameController: the left button's next attack waits for it).
inline bool strokeHeld(const Creature &c)
{
    const Book *b = bookOf(c);
    return b && c.m_entityData.hp > 0.f && b->poseMs < poseMark().holdMs && poseShows(c, *b);
}
// The middle of a ring (the caster) or of a spot ahead (the foe nearest the aim within its reach, else the
// ground that far along the aim).
inline V3x areaCentre(World &w, Creature &c, const Technique &t, const V3f &aim, float wider)
{
    V3x at = c.m_entityData.position;
    if (t.shape != ShPoint) return at;
    const float reach = t.range * wider;
    if (Creature *foe = aimedFoe(w, c, aim, reach + t.width, 30.f)) return foe->m_entityData.position;
    at[0] += Fixed(aim[0] * reach);
    at[1] += Fixed(aim[1] * reach);
    return at;
}
// One frame of the owner's fields (SkillTreeView.inl tick).
inline void stepFields(World &w, Creature &c, int ms, ServerUpdates &out)
{
    Book *b = bookOf(c);
    if (!b) return;
    auto &run=attack_motion::chargeTravel();
    if(run.owner==&c) {
        if(b->poseAnimation!=tid(TkCharge) || c.m_entityData.hp<=0 || c.m_entityData.stunTime>0)run.owner=nullptr;
        else if(run.elapsed>=attack_motion::ChargeStart) {
            const V3f direction(run.x,run.y,0);
            strike(w,c,TkCharge,run.last,direction,run.power,out);
            if(V3f(c.m_entityData.position-run.last).squaredLength()>.01f)
                burst(&out,run.last,.72f,.61f,.48f,3,.4f,.08f,1.6f);
            run.last=c.m_entityData.position;
            if(run.elapsed>=attack_motion::ChargeEnd)run.owner=nullptr;
        }
    }
    if (b->poseAnimation) {
        const auto motion = attack_motion::profile(b->poseAnimation);
        // Use interval crossings so slow frames cannot miss a beat or play it twice.
        if (motion && isTechnique(b->poseAnimation) && poseShows(c, *b) &&
            c.m_entityData.hp > 0.f && c.m_entityData.stunTime <= 0) {
            const auto &t = technique(techniqueIndex(b->poseAnimation));
            for (int beat = 0; beat < motion.beats; ++beat) {
                const int when = motion.release + beat * motion.period;
                if (b->poseMs >= when || b->poseMs + ms < when) continue;
                const int index=techniqueIndex(b->poseAnimation);
                auto releaseAim=groundAim(c);
                auto origin=c.m_entityData.position,landing=origin;
                // A planted spell already chose its landing and direction
                // on press. Don't retarget it by turning during the pose.
                // Sustained attacks and hops explicitly steer in stepFields.
                for(const auto &field:b->fields) {
                    if(!field.windup || field.technique!=index || field.pulsesLeft<=0 || field.echo)continue;
                    if(index!=TkBarrage && index!=TkDragonBreath && !(t.flags&TkHop))
                        releaseAim={field.ax,field.ay,0.f};
                    if(!field.follow) {
                        landing=fromRaw(field.x,field.y,field.z);
                        if(t.shape==ShLine || t.shape==ShCone)origin=landing;
                    }
                    break;
                }
                if(index==TkCharge && run.owner==&c)releaseAim={run.x,run.y,0.f};
                if(!beat && !(t.flags&TkUltimate)) {
                    const float stretch=1.f+(std::max)(-.5f,techMod(c,index,AbRadius));
                    noteCast(*b,index,false,origin,landing,releaseAim,t.range*stretch,
                        t.width*(t.shape==ShCone?1.f:stretch));
                    if(t.sound>=0)cue(&out,c.m_entityData.position,t.sound,index==TkReave?.70f:index==TkHamstring?.88f:1.f);
                }
                attackFx(out, t, motion, origin, releaseAim, false, false);
                if (t.hitSound < 0 && (beat > 0 || t.sound<0)) {
                    using E = attack_motion::Accent;
                    const int sound = motion.accent == E::Arrow ? SoundSalvo2 :
                                      motion.accent == E::Steel ? SoundSwing :
                                      motion.accent == E::Ember ? SoundFireball :
                                      motion.accent == E::Water ? SoundWatersplash :
                                      motion.accent == E::Stone ? SoundSlamGround :
                                      motion.accent == E::Spark ? int(spellsound::ElectricZap) : int(SoundChannel2);
                    cue(&out, c.m_entityData.position, sound, 1.f + .07f * (beat % 2), .52f);
                }
            }
        }
        b->poseMs += ms;
        if (b->poseMs >= b->poseLength) b->poseAnimation = 0;
    }
    if (c.m_entityData.hp <= 0.f) {
        for (auto &f : b->fields) { f.technique = -1; f.pulsesLeft = 0; }
        return;
    }
    for (auto &f : b->fields) {
        if (f.technique < 0 || f.pulsesLeft <= 0) continue;
        if(f.windup && !(technique(f.technique).flags&TkUltimate)) {
            if(c.m_entityData.stunTime>0 || (b->poseAnimation!=tid(f.technique) && b->poseMs<attack_motion::profile(tid(f.technique)).release)) {
                f.technique=-1;f.pulsesLeft=0;
                if(c.m_entityData.stunTime>0)b->poseAnimation=0;
                continue;
            }
            if(f.waitMs<=ms || b->poseMs>=attack_motion::profile(tid(f.technique)).release)
                f.windup=false;
        }
        // 2.2.222: a stun before an ultimate's first strike breaks it: half its mana comes back, it recovers in 20 s
        // at most, and its wind-up pose ends.
        if (f.windup && c.m_entityData.stunTime > 0) {
            const int ability = TechniqueFirst + f.technique;
            c.m_entityData.mp = (std::min)(1.f, c.m_entityData.mp + techniqueMana(c, ability) * .5f);
            int &recovery = c.m_skillCooldowns[ability];
            recovery = (std::min)(recovery, 20000);
            burst(&out, f.follow ? c.m_entityData.position : fromRaw(f.x, f.y, f.z), .55f, .55f, .60f, 16, 1.2f, .14f, 2.f);
            cue(&out, c.m_entityData.position, SoundAbsorb, .8f);
            f.technique = -1;
            f.pulsesLeft = 0;
            f.windup = false;
            if (b->poseAnimation) b->poseMs = b->poseLength;
            continue;
        }
        f.waitMs -= ms;
        if (f.waitMs > 0) continue;
        f.windup = false;
        const Technique &t = technique(f.technique);
        V3x at = f.follow ? c.m_entityData.position : fromRaw(f.x, f.y, f.z);
        V3f aim(f.ax, f.ay, 0.f);
        const int index = f.technique;
        const bool echo = f.echo;
        const float power = f.power;
        if(!echo && (index==TkDragonBreath || index==TkBarrage)) {
            // An actively maintained attack tracks aim. Ground fields stay
            // where the caster put them and survive an ordinary change of aim.
            if(c.m_entityData.stunTime>0) { f.technique=-1; f.pulsesLeft=0; continue; }
            aim=groundAim(c);
        }
        if(index==TkSnareTrap && !echo) {
            // A snare waits for a body to enter. Its dormant period is stored
            // as negative elapsed time on this one-shot field.
            if (f.waitMs + ms <= 0 && (f.waitMs+ms)/100 == f.waitMs/100) continue;
            V3x eye = at;
            eye[2] += Fixed(1.2f);
            const float radius = t.width * (1.f + (std::max)(-.5f, techMod(c,index,AbRadius)));
            bool sprung=false;
            for(auto &entry:w.m_creatures) {
                if(foeOf(w,c,entry.second) && w.inRange(eye,entry.second->sightPosition(),true,radius+.8f)){
                    sprung=true;break;
                }
            }
            if(!sprung) {
                if(f.waitMs<=-6000){f.technique=-1;f.pulsesLeft=0;}
                continue;
            }
        }
        --f.pulsesLeft;
        const int left = f.pulsesLeft;
        // 2.2.222: a hop steers by the caster's aim of the moment, swinging from side to side.
        if (t.flags & TkHop) {
            aim = groundAim(c);
            if (t.zigzag != 0.f) {
                const float turn = (left % 2 ? 1.f : -1.f) * t.zigzag * 3.14159265f / 180.f;
                const float cs = std::cos(turn), sn = std::sin(turn);
                aim = V3f(aim[0] * cs - aim[1] * sn, aim[0] * sn + aim[1] * cs, 0.f);
            }
        }
        f.waitMs += t.pulseMs > 0 ? t.pulseMs : 450;
        if (f.pulsesLeft <= 0) f.technique = -1;
        // (strike may queue an echo into this array; the field was updated first.)
        const int released=strike(w, c, index, at, aim, power, out);
        if(index==TkArcaneMissiles && !released) {
            // A party member may finish the last foe during the wind-up.
            if(!echo && left==t.pulses-1) {
                const auto ability=tid(index);
                c.m_entityData.mp=(std::min)(1.f,c.m_entityData.mp+techniqueMana(c,ability));
                c.m_skillCooldowns[ability]=0;
                f.pulsesLeft=0;
                f.technique=-1;
            }
            continue;
        }
        if (index == TkSmokeBomb && !echo && left == 0)
            smoke_cover::release(w, c, int(t.buffMs * (1.f + techMod(c,index,AbDuration))), out);
        if (!echo && !(t.flags & TkUltimate) && fx(c, FxEcho) > 0.f && roll01() < (std::min)(.6f, fx(c, FxEcho)))
            queueField(*b, index, 350, 1, at, aim, power * .7f, false, true);
        // A secondary explosion can outlive the caster's animation. Never steal
        // the body back from a newer action or repeat the gesture on field ticks.
        const int parent = poseMark().lastTechnique;
        if (!echo && parent >= 0 && technique(parent).then == index &&
            c.m_entityData.stunTime <= 0 && c.m_entityData.hp > 0.f &&
            (c.m_entityData.currentAbility == AbilityNone ||
             (poseMark().shows && c.m_entityData.currentAbility == poseMark().ability &&
              c.m_entityData.timeSinceAbility >= poseMark().clock))) {
            const auto motion = attack_motion::profile(tid(index));
            if (motion) {
                b->poseAnimation = tid(index);
                b->poseMs = 0;
                b->poseLength = motion.length;
                markPose(c, 0);
                poseMark().lastTechnique = index;
            }
        }
        // The hop: on along the aim, and the pose again.
        if ((t.flags & TkHop) && left > 0 && c.m_entityData.hp > 0.f) {
            c.m_entityData.retreat = aim * t.leap;
            c.m_entityData.retreat[2] = t.lift > 0.f ? t.lift : 3.f;
            const auto motion = attack_motion::profile(tid(index));
            b->poseAnimation = motion ? tid(index) : t.pose;
            b->poseMs = 0;
            b->poseLength = motion ? motion.length : t.poseMs;
            markPose(c, 0);
            poseMark().lastTechnique = index;
        }
        // The next phase, once the last beat went off.
        if (left <= 0 && !echo) queueThen(*b, t, at, aim, power);
    }
}
// Runs a technique for its owner (the ability key's press, GameController). False when it cannot start.
// The normal reticle ray looks through water. For a rain of arrows the
// first visible surface, rather than a fish off to one side, is the target.
struct CastRay { V3x origin; V3f direction; float clear; };
template<class Water>
inline bool volleySurface(const CastRay &ray, const V3x &caster, float reach, Water water, V3x &hit)
{
    if (ray.direction[2] >= 0.f || water(ray.origin)) return false;
    const float limit = (std::min)(ray.clear, reach + 4.f);
    for (float d = .125f; d <= limit; d += .125f) {
        const V3x p = ray.origin + V3x(ray.direction * d);
        if (!water(p)) continue;
        if (V3f(p - caster).squaredLength() > reach * reach) return false;
        hit = p;
        return true;
    }
    return false;
}
inline bool useTechnique(World &w, Creature &c, int ability, ServerUpdates &out, const CastRay *ray = nullptr)
{
    const int i = techniqueIndex(ability);
    Book *b = bookOf(c);
    if (i < 0 || i >= TechniqueTotal || !b || !b->knowsTechnique[i] || c.m_entityData.hp <= 0.f) return false;
    if (c.m_entityData.actionLockTime>0 || c.m_entityData.binaryToggles.gliding || c.m_entityData.stunTime > 0 || c.m_skillCooldowns[ability] > 0) return false;
    if(strokeHeld(c))return false;
    const auto motion=attack_motion::profile(ability);
    const float mana = techniqueMana(c, ability);
    if (c.m_entityData.mp + .0001f < mana) return false;
    const Technique &t = technique(i);
    if(motion && i!=TkCharge && std::none_of(b->fields.begin(),b->fields.end(),
        [](const auto &f){return f.technique<0 || f.pulsesLeft<=0;}))return false;
    // An empty or obstructed target pool costs neither mana nor cooldown.
    if(i==TkArcaneMissiles) {
        World::MissileFlight search;
        search.reach=t.range*(1.f+(std::max)(-.5f,techMod(c,i,AbRadius)));
        if(&c!=w.m_localPlayer || !missiles::pick(w,c,c.sightPosition(),groundAim(c),search))return false;
    }
    const float power = techniquePower(c, i);
    c.m_entityData.mp = (std::max)(0.f, c.m_entityData.mp - mana);
    c.m_skillCooldowns[ability] = techniqueCooldown(c, ability);
    auto &me = c.m_entityData;
    const V3x at = me.position;
    const V3f aim = groundAim(c);
    const float wider = 1.f + (std::max)(-.5f, techMod(c, i, AbRadius));
    b->combatMs = (std::min)(b->combatMs, 4000);
    if (t.flags & TkBoon) {
        int slot = 0;
        for (int s = 0; s < BoonCount; ++s) if (b->boons[s].technique == i || b->boons[s].ms <= 0) { slot = s; break; }
        b->boons[slot].technique = short(i);
        b->boons[slot].ms = boonMs(c, i);
        b->boons[slot].scale = power;
    }
    if (t.flags & TkMana) me.mp = (std::min)(1.f, me.mp + t.buffStrength * power);
    // Heals on cast: the technique's own, an upgrade's (Rallying Roar, Adrenaline) and a keystone's.
    const float healPower = 1.f + (std::max)(0.f, fx(c, FxHealPower));
    float selfHeal = ((t.flags & TkHeal) ? t.heal * power : 0.f) + (!(t.flags & TkMend) ? techMod(c, i, AbHeal) : 0.f) +
                     (std::max)(0.f, fx(c, FxCastHeal));
    if (selfHeal > 0.f) mendOne(w, c, c, c.maxHP() * selfHeal * healPower, out, nullptr);
    if ((t.flags & TkHeal) && (t.flags & TkAllies) && t.aura > 0.f) {
        std::set<Zone *> mended;
        const float share = (t.heal * power + techMod(c, i, AbHeal)) * .6f * healPower;
        for (auto &entry : w.m_creatures) {
            Creature *ally = entry.second;
            if (!ally || ally == &c || ally->m_entityData.hp <= 0.f || w.isHostile(&c, ally)) continue;
            const int h = ally->m_entityData.hostilityType;
            if (h != HostilityPlayer && h != HostilityPet) continue;
            if (!w.inRange(c.sightPosition(), ally->sightPosition(), true, t.aura)) continue;
            mendOne(w, c, *ally, ally->maxHP() * share, out, &mended);
            burst(&out, ally->m_entityData.position, t.r, t.g, t.b, 10, .8f, .12f, 3.f);
        }
    }
    // Wards from an upgrade (Unstoppable, Afterimage...) and from a keystone (Iron Resolve, Mountain Heart).
    const float wardShare = techMod(c, i, AbWard) + (std::max)(0.f, fx(c, FxCastWard));
    if (wardShare > 0.f) ward(w, c, wardShare, 6000, out, i);
    if (t.flags & TkTaunt) {
        for (auto &entry : w.m_creatures) {
            Creature *foe = entry.second;
            if (!foeOf(w, c, foe) || !w.inRange(c.sightPosition(), foe->sightPosition(), true, t.aura)) continue;
            if (!w.m_client) {
                float top = 0.f;
                for (const auto &a : foe->m_aggro) top = (std::max)(top, a.second);
                foe->m_aggro[c.m_id] = top + 100.f;
            }
            burst(&out, foe->m_entityData.position, 1.f, .80f, .30f, 4, .5f, .10f, 3.f);
        }
    }
    // The strikes: at once, after a delay, or pulsing for a while (a field).
    if(i==TkCharge) {
        auto &run=attack_motion::chargeTravel();
        run.owner=&c;run.last=at;run.power=power;run.struck.clear();run.elapsed=0;
        run.x=aim[0];run.y=aim[1];
    } else if (t.flags & (TkHit | TkMend)) {
        V3x centre;
        if (i != TkVolley || !ray || !volleySurface(*ray, at, t.range * wider, [&](const V3x &p) {
                return w.getBlock(p[0], p[1], p[2], nullptr).blockType() == BlockWater;
            }, centre))
            centre = areaCentre(w, c, t, aim, wider);
        const int pulses = (std::max)(1, t.pulses + (t.shape == ShChain ? 0 : int(std::lround(techMod(c, i, AbExtra)))));
        int left = pulses;
        const bool ult = (t.flags & TkUltimate) != 0;
        const int delay=(std::max)(t.delayMs,motion.release);
        const bool carried=t.follow || i==TkBloodLeap || i==TkTumbleShot ||
            (!(t.flags&TkLeap) && (t.shape==ShCone || (t.shape==ShRing && t.pulses==1)));
        if (delay <= 0) {
            strike(w, c, i, centre, aim, power, out);
            if (i == TkSmokeBomb)
                smoke_cover::release(w, c, int(t.buffMs * (1.f + techMod(c,i,AbDuration))), out);
            --left;
            if (!ult && fx(c, FxEcho) > 0.f && roll01() < (std::min)(.6f, fx(c, FxEcho)))
                queueField(*b, i, 350, 1, centre, aim, power * .7f, t.follow, true);
        }
        // 2.2.222: an ultimate's wait before its first strike is its wind-up (a stun breaks it: stepFields).
        if (left > 0)
            queueField(*b, i, delay > 0 ? delay : (t.pulseMs > 0 ? t.pulseMs : 450), left, centre, aim, power, carried, false, delay>0 && (ult || bool(motion)));
        else queueThen(*b, t, centre, aim, power);
        if(!motion || ult)noteCast(*b, i, false, at, centre, aim, t.range * wider, t.width);
    } else {
        if (!motion || (t.flags & TkUltimate)) noteCast(*b, i, false, at, at, aim, 0.f, 0.f);
    }
    // Patch 730: a buff goes on after the strikes (Smoke Bomb's camouflage, put on first, hid the caster from
    // the very foes its cloud was to catch, so they were never struck or slowed).
    if ((t.flags & TkBuff) && t.buffType && i!=TkSmokeBomb) {
        Creature::Buff buff;
        buff.type = t.buffType;
        if (t.buffType == BuffManashield) buff.visualId = static_cast<unsigned short>(tid(i));
        buff.timeRemaining = int(float(t.buffMs) * (1.f + techMod(c, i, AbDuration)));
        buff.sourceId = c.m_id;
        buff.strength = t.buffType == BuffManashield ? c.maxHP() * t.buffStrength * power : t.buffStrength;
        w.applyBuff(&c, buff, &out);
    }
    // The leap goes last so a dash's line is measured from where it began.
    if ((t.flags & TkLeap) && i!=TkCharge) {
        // The world update carries the creature along `retreat` as it does for Alpha's Retreat and the
        // Assassinate art's leap (forward for a dash, back for a spring away).
        me.retreat = aim * t.leap;
        me.retreat[2] = t.lift > 0.f ? t.lift : t.leap >= 0.f ? 3.f : 8.f; // 2.2.222: an ultimate's own height
    }
    b->poseAnimation = motion ? ability : t.pose ? t.pose : AnimationPresentItem;
    b->poseMs = 0;
    const int fieldMs = t.pulses > 1 ? t.delayMs + t.pulses * (t.pulseMs > 0 ? t.pulseMs : 450) : 0;
    // 2.2.222: an ultimate holds its pose for its own wind-up (its hops pose again: stepFields).
    b->poseLength = (t.flags & TkUltimate) ? t.poseMs : (std::max)(t.poseMs, t.follow ? (std::min)(fieldMs, 4000) : 0);
    if (motion) b->poseLength = motion.length;
    markPose(c, (std::max)(t.strokeMs, motion.commit()));
    poseMark().lastTechnique = i;
    if (!motion) burst(&out, at, t.r, t.g, t.b, 14, 1.f, .14f, 3.f);
    else if (motion.release >= 200) burst(&out, c.sightPosition(), t.r, t.g, t.b, 7, .6f, .10f, 2.f);
    // Patch 749: a weapon's swing is pitched as Alpha pitches it at the start of a strike (WorldUpdate.cpp: 1.35
    // to 1.65, an octave lower for a two-handed weapon).
    if(motion && !(t.flags&TkUltimate)) {
        if(i==TkCharge)cue(&out,at,SoundSmashJump,.72f);
        if(motion.accent==attack_motion::Accent::Arrow)cue(&out,at,SoundChannel2,.76f,.24f);
    }
    else if (t.sound == SoundSwing) cue(&out, at, t.sound, (.9f + roll01() * .2f) * (c.hasTwoHandedWeapon() ? .75f : 1.5f));
    else cue(&out, at, t.sound, 1.f + (power - 1.f) * .2f);
    return true;
}
} // namespace skill_tree
} // namespace cube
