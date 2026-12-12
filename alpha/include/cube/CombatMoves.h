// 2.2.15 combat movement: the dash (Shift), the sneak key (Ctrl), the guard (a shield block) and the
// parry (both mouse buttons together). The player: "Maybe add a dash to the game ... it should move you
// further, and you should be able to do it in the air ... you still keep the arc"; "Blocking as a
// warrior ... you can only block like 1 hit"; "every class should have a parry".
//
// Everything here works on any creature, so the enemies' AI (host) and the local player (its own
// client) share it. Who owns what (Alpha's split, unchanged):
// - a creature's motion, stamina, guard (blockPower) and ability belong to the process that
//   simulates it: the local player's client, the host for everyone else;
// - a hit is resolved where the attacker's attack runs (World::attackCreature): enemy hits on
//   players on the host, a player's hits on its own client. A parried or guarded hit travels as an
//   ordinary HitTypeBlock packet; `powered` carries ParryMark or PerfectMark so the target's owner
//   applies the same outcome (old builds read it as a plain block).
// State: Creature::m_moves (CombatMovesState.h). Clocks: World::getClock().
#pragma once
#include "cube/World.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/ParticleIds.h"
#include "cube/SoundIds.h"
#include "cube/Item.h"
#include "cube/ServerUpdates.h"
#include "cube/BuffPacket.h"
#include "cube/HitPacket.h"
#include "cube/PartyDowned.h"
#include "cube/SkillTreeFx.h"
#include "cube/FoeTelegraph.h"
#include "plasma/Matrix.h"
#include <algorithm>
#include <cmath>

namespace cube {
namespace combat_moves {

// 2.2.16 (the player: "Dashing goes way to fast and far ... Its just meant to be like a positioning
// adjustment thing"; "the parry should make your character quickly flash white ... You also shouldnt
// be able to spam it. If you miss a parry, your character should have some decent end lag ... if you
// parry a weak attack, it shouldnt knock the enemy down, it should just negate the damage. If you
// parry a strong attack, then maybe it could cause a knockdown"): the dash is a short step (about
// 4.5 blocks over 200 ms, was 10 blocks at 40 b/s); the parry has a cooldown, a longer miss lock, a
// white flash, and only a strong blow knocks the attacker down.
// 2.2.17 (the player: "Dashing is still too fast and it goes too far"; "cancel out of an attack with a dash
// at any point"; "dash 6 times on a full bar as opposed to the 4 times you can roll"): a short
// positioning step, about 2.7 blocks over 180 ms, slowing from 22 b/s to 8 b/s; it cuts any attack at
// any frame; a dash costs a sixth of the stamina bar (m_stamina runs 0..1), a roll a quarter.
enum : int {
    DashDriveMs = 180,        // the burst
    DashCooldownMs = 480,     // between dashes
    DashComboWindowMs = 380,  // "just dashed" for the combos
    DashAttackCutMs = 60,     // an attack this far into the drive ends it
    ParryChordMs = 90,        // both buttons within this (60 ms missed many real presses)
    ParryMissRecoveryMs = 550,// a parry that caught nothing locks the parrier this long
    ParryStaggerMs = 1300,    // a strong blow parried: the attacker is knocked down this long
    ParryCritMs = 1500,       // the parrier's guaranteed critical (strong parries)
    ParryRemoteGraceMs = 50,  // the host's allowance for a remote parrier's network delay
    ParryCooldownMs = 1000,   // from a parry's start to the next
    ParryLandedCooldownMs = 250, // after a landed parry (the next blow of a flurry can be parried)
    ParryFlashMs = 220,       // the parrier's white flash
    PerfectBlockMs = 150,     // a block raised this close to the hit costs nothing
    GuardRegenDelayMs = 650,  // the guard rests this long after a blocked hit before it refills
    GuardStaggerMs = 260,     // a heavy hit knocks the guard down this long
    GuardBreakMs = 600        // the hit that empties the guard
};
constexpr float DashSpeed = 22.f;    // blocks per second as the drive starts, easing down to the carry
constexpr float DashCarry = 8.f;     // horizontal speed left when the drive ends (below run speed)
constexpr float DashStamina = 1.f / 6.f; // six dashes on a full bar (m_stamina is 0..1)
constexpr float RollStamina = 0.25f;     // four rolls (GameControllerMovement's dodge)
constexpr float StaminaSlack = 0.001f;   // the sixth dash of a full bar is not lost to rounding
inline bool affords(float stamina, float cost) { return stamina + StaminaSlack >= cost; }
// ParryMark: a weak blow parried (negated); ParryStrongMark: a strong one (the attacker knocked down);
// CounterMark: a remote client judged its own parry of a blow (player -> attacker, `critical` = strong).
constexpr unsigned char ParryMark = 0x50, PerfectMark = 0x51, ParryStrongMark = 0x52, CounterMark = 0x53;
inline bool isParryMark(unsigned char powered) { return powered == ParryMark || powered == ParryStrongMark; }
// The crawl (Alt + Ctrl) is AbilitySneak with timeSinceAbility at or past this mark (synced like any
// ability clock, so every client sees the low pose; no new field).
constexpr int CrawlMark = 100000000;

inline int now(const World &world) { return world.getClock(); }
inline bool owned(const World &world, const Creature &c)
{
    return &c == world.m_localPlayer || (!world.m_client && c.m_entityData.hostilityType != HostilityPlayer);
}
inline bool airborne(const Creature &c)
{
    return !(c.m_entityData.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater)));
}
inline bool hasShield(const Creature &c)
{
    const Item &left = c.m_entityData.equipment.weaponLeft;
    return left.category == ItemCategoryWeapon && left.id == WeaponShield;
}
inline bool hasLongsword(const Creature &c)
{
    const Item &right = c.m_entityData.equipment.weaponRight;
    return right.category == ItemCategoryWeapon && right.id == WeaponLongsword;
}

// --- Parry ---------------------------------------------------------------------------------------
// Medium overall; rogues and warriors easier, mages and rangers harder; a shield or a longsword
// (Alpha's katana) the easiest, still a deliberate read of the swing.
inline int parryWindowMs(const Creature &c)
{
    // 2.2.16: 20 ms wider each (the press is read from the screen, a frame or two after the swing).
    int window = 190;
    switch (c.m_entityData.classType) {
    case ClassWarrior:
    case ClassRogue: window = 220; break;
    case ClassMage:
    case ClassRanger: window = 160; break;
    default: break;
    }
    if (hasShield(c) || hasLongsword(c))
        window += 40;
    // 2.2.18: the skill book's wider parry (Parry Training, Duelist...; SkillTreeFx.h).
    window += (int)skill_tree::fx(c, skill_tree::FxParryWindow);
    return window;
}
inline bool parryActive(const Creature &c) { return c.m_entityData.currentAbility == AbilityParry; }
// Whether this parry (the one now running) already caught a hit. Judged by the clock, so the host's
// copy of a remote parrier (which never sees startParry) is fresh for each new parry.
inline bool landedThisParry(const World &world, const Creature &c)
{
    const int since = now(world) - c.m_moves.parriedAt;
    return since >= 0 && since <= c.m_entityData.timeSinceAbility;
}
inline bool inParryWindow(const World &world, const Creature &c, int graceMs = 0)
{
    const auto &e = c.m_entityData;
    return parryActive(c) && !landedThisParry(world, c) && e.timeSinceAbility >= 0 &&
           e.timeSinceAbility <= parryWindowMs(c) + graceMs && e.hp > 0.f && !downed::isDowned(c);
}
inline bool justParried(const World &world, const Creature &c, int windowMs = 900)
{
    const int since = now(world) - c.m_moves.parriedAt;
    return since >= 0 && since <= windowMs;
}
inline bool canParry(const Creature &c)
{
    const auto &e = c.m_entityData;
    if (e.hp <= 0.f || downed::isDowned(c) || e.stunTime > 0 || e.actionLockTime > 0 || e.rollTime != 0)
        return false;
    if (c.m_moves.parryCooldownMs > 0) // 2.2.16: no spamming
        return false;
    switch (e.currentAbility) {
    case AbilitySit: case AbilitySleep: case AbilityRidePet: case AbilitySailBoat: case AbilityEat:
    case AbilityDrink: case AbilityTeleportToCity: case AbilityPresentItem: case AbilityParry:
        return false;
    default:
        return true;
    }
}
// Starts a parry (the player's chord, or an AI's read of a swing). The ability that a first button
// started a moment earlier is replaced: it is still in its windup, nothing has struck yet.
inline bool startParry(World &world, Creature &c)
{
    if (!canParry(c))
        return false;
    auto &e = c.m_entityData;
    e.currentAbility = AbilityParry;
    e.timeSinceAbility = 0;
    e.charge = 0.f;
    c.m_moves.parryAt = now(world);
    c.m_moves.parryWindowMs = parryWindowMs(c);
    c.m_moves.parryLanded = false;
    c.m_moves.parryCooldownMs = ParryCooldownMs;
    c.m_moves.keySneak = false;
    c.m_moves.sneakLatched = false;
    return true;
}
// 2.2.16: a strong blow (the parry knocks its attacker down): a scripted special (combat-enemy passes
// foe::SpecialBlow as `special`), a boss or a veteran, a long windup (a heavy or charged attack), a
// charged blow, a combo finisher, or a hit worth a fifth of the target's health. Everything else is
// weak: the parry only negates it. Reads synced state only, so a remote client agrees with the host.
inline bool strongBlow(Creature &attacker, Creature &target, float damage, bool special = false)
{
    if (special)
        return true;
    auto &a = attacker.m_entityData;
    // 2.2.18b: every boss body (floor keepers, legends, the scar's boss: tell::bossBody, synced) is strong too;
    // before, a keeper on a rig outside Alpha's boss races was only negated and never knocked down.
    if (attacker.isBoss() || a.rarity >= 3 || (tell::living() && tell::bossBody(attacker)))
        return true;
    if (damage > 0.f && damage >= 0.2f * target.maxHP())
        return true;
    if (a.charge >= 0.5f)
        return true;
    switch (a.currentAbility) {
    case AbilitySmash: case AbilityCrush: case AbilityStomp: case AbilityQuake: case AbilityHornCharge:
    case AbilityMonsterCharge: case AbilityIntercept:
        return true;
    default:
        break;
    }
    if (a.currentAbility >= 160 && a.currentAbility <= 229 && a.currentAbility != 199) {
        // A combo finisher (CombatCombos.h ids; 199 is the weak roll strike).
        switch (a.currentAbility) {
        case 163: case 164: case 165: case 174: case 175: case 179: case 183: case 184: case 188: case 189:
        case 200: case 203: case 206: case 209: case 210: case 212: // 2.2.17: slam, launcher, spins, dive
        case 226: case 228: // greatsword cleave and wheel
        case 220: case 221: case 222: // 2.2.18: the crescents, the heavy chop
            return true;
        default:
            break;
        }
    }
    // 2.2.18: Alpha's own wind-up (an enemy's telegraph lengthens it, FoeTelegraph.h; that is not heavier).
    return a.currentAbility != AbilityNone && tell::natural(attacker) >= 550;
}
// The parrier's reward, applied by its owner (applyHit on the host or for the local player, the
// client's received-hit loop for a remote player): breath and the white flash; a strong parry also
// gives mana and a critical opening. The parry ends at once so the counter can start.
inline void parryReward(World &world, Creature &c, ServerUpdates *updates, bool strong = false)
{
    auto &e = c.m_entityData;
    c.m_moves.parryLanded = true;
    c.m_moves.parriedAt = now(world);
    c.m_moves.flashAt = now(world);
    c.m_moves.parryCooldownMs = (std::min)(c.m_moves.parryCooldownMs, (int)ParryLandedCooldownMs);
    c.m_stamina = (std::min)(1.f, c.m_stamina + (strong ? 0.3f : 0.15f));
    if (strong)
        e.mp = (std::min)(1.f, e.mp + 0.2f);
    if (e.actionLockTime > 0 && e.actionLockTime <= ParryMissRecoveryMs)
        e.actionLockTime = 0; // a late notice on a client: the miss lock it applied is lifted
    if (e.currentAbility == AbilityParry) {
        e.currentAbility = AbilityNone;
        e.timeSinceAbility = 0;
    }
    if (!strong)
        return;
    Creature::Buff buff;
    buff.type = BuffGuaranteedCritical;
    buff.timeRemaining = ParryCritMs;
    c.setBuff(buff);
    if (updates) {
        BuffPacket packet;
        packet.buff = buff;
        packet.sourceId = c.m_id;
        packet.targetId = c.m_id;
        updates->buffs.push_back(packet);
    }
}
// A strong blow parried: the attacker is knocked down (stunned, thrown back and up a little), by
// the attacker's owner. A weak blow is only negated (2.2.16).
inline void parryKnockdown(Creature &attacker, const Creature &parrier)
{
    auto &a = attacker.m_entityData;
    a.stunTime = (std::max)(a.stunTime, (int)ParryStaggerMs);
    // 2.2.18 (the player: "The boss only gets stunned for like a second ... I cant get any damage in"): a boss is
    // knocked down for a real window (3 s), a veteran for 1.8 s (FoeTelegraph.h).
    const int held = tell::knockdownMs(attacker);
    if (held) {
        a.stunTime = (std::max)(a.stunTime, held);
        tell::noteStagger(attacker, a.stunTime);
    }
    a.currentAbility = AbilityNone;
    a.charge = 0.f;
    plasma::Vector<3, float> away(a.position - parrier.m_entityData.position);
    away[2] = 0.f;
    if (away.squaredLength() > 0.01f) {
        away.normalize();
        // 2.2.18b: a boss falls where it stands (the 9 b/s throw carried it out of reach for half its stun).
        a.retreat = held >= tell::BossStunFloorMs ? away * 2.5f + plasma::Vector<3, float>(0.f, 0.f, 2.f)
                                                  : away * 9.f + plasma::Vector<3, float>(0.f, 0.f, 5.f);
    }
}
// The resolving side (World::attackCreature): the clang, the sparks, the flash and, for a strong
// blow, the attacker's knockdown (by the attacker's owner). The returned packet is published like a
// block.
inline HitPacket landParry(World &world, Creature &target, Creature *attacker, ServerUpdates *updates,
                           float damage = 0.f, bool special = false)
{
    target.m_moves.parryLanded = true;
    target.m_moves.parriedAt = now(world);
    target.m_moves.flashAt = now(world);
    const bool strong = attacker && attacker != &target && strongBlow(*attacker, target, damage, special);
    HitPacket hit;
    hit.position = target.m_entityData.position;
    hit.attackerId = attacker ? attacker->m_id : -1;
    hit.targetId = target.m_id;
    hit.damage = 0.f;
    hit.hitType = HitTypeBlock;
    hit.critical = 0;
    hit.stunTime = 0;
    hit.powered = strong ? ParryStrongMark : ParryMark;
    if (strong && owned(world, *attacker))
        parryKnockdown(*attacker, target);
    if (updates) {
        ServerUpdates::SoundPacket clang;
        clang.position = plasma::Vector<3, float>(target.m_entityData.position);
        clang.sound = SoundShieldSlam;
        clang.pitch = 1.3f;
        updates->sounds.push_back(clang);
        ServerUpdates::SoundPacket ring;
        ring.position = clang.position;
        ring.sound = SoundSwordHit03;
        ring.pitch = strong ? 1.25f : 1.6f;
        ring.volume = strong ? 1.f : 0.8f;
        updates->sounds.push_back(ring);
        ServerUpdates::ParticlePacket sparks;
        sparks.position = target.m_entityData.position;
        if (attacker) {
            plasma::Vector<3, float> half(attacker->m_entityData.position - target.m_entityData.position);
            half *= 0.35f;
            sparks.position = sparks.position + plasma::Vector<3, Fixed>(half);
        }
        sparks.position[2] += Fixed(target.m_entityData.appearance.size[2] * 0.2f);
        sparks.color = plasma::Vector<4, float>(1.f, 0.92f, 0.6f, 1.f);
        sparks.acceleration = plasma::Vector<3, float>(0.f, 0.f, 4.f);
        sparks.size = 0.11f;
        sparks.count = strong ? 24 : 14;
        sparks.spread = strong ? 0.7f : 0.45f;
        sparks.type = ParticleGlow;
        updates->particles.push_back(sparks);
    }
    return hit;
}
// The white flash of a landed parry (the renderer: GameControllerRender's setWhite), 0..1.
inline float parryFlash(const World &world, const Creature &c)
{
    const int since = now(world) - c.m_moves.flashAt;
    if (since < 0 || since >= ParryFlashMs)
        return 0.f;
    const float t = (float)since / (float)ParryFlashMs;
    return 0.95f * (1.f - t * t);
}
// 2.2.16: a remote client's own judgement of a parry, against a blow that the host resolved as a hit
// (the parry reached the host after the blow; the client sees the swing and its own press at the same
// moment, so it judges with no network delay). Only a near melee blow of a creature that is not
// a caster or a ranged attacker qualifies, as on the host (no projectile, no spell).
inline bool parriesReceived(World &world, Creature &me, Creature *attacker, const HitPacket &hit)
{
    if (!attacker || attacker == &me || hit.hitType != HitTypeDamage || hit.damage <= 0.f)
        return false;
    if (!inParryWindow(world, me, 30))
        return false;
    if (attacker->isCaster() || attacker->isAttackingFromRange())
        return false;
    const plasma::Vector<3, float> gap(attacker->m_entityData.position - me.m_entityData.position);
    const float reach = 3.f + 2.5f * (std::max)(attacker->m_entityData.appearance.size[0],
                                                attacker->m_entityData.appearance.size[1]);
    return gap.squaredLength() <= reach * reach;
}
// The notice the client sends the host for that parry (player -> attacker): the host's applyHit gives
// the attacker the knockdown of a strong blow (`critical` = strong) and stops there.
inline HitPacket counterNotice(const Creature &me, const Creature &attacker, bool strong)
{
    HitPacket notice;
    notice.position = attacker.m_entityData.position;
    notice.attackerId = me.m_id;
    notice.targetId = attacker.m_id;
    notice.damage = 0.f;
    notice.hitType = HitTypeBlock;
    notice.critical = strong ? 1 : 0;
    notice.stunTime = 0;
    notice.powered = CounterMark;
    return notice;
}

// --- Guard (blocking) ----------------------------------------------------------------------------
// Holding guard gradually spends block power. A hit also costs guard according to its
// strength. A well-timed block avoids the hit cost, and heavy blows can break the guard.
inline bool guarding(const Creature &c) { return c.m_entityData.currentAbility == AbilityBlock; }
inline bool perfectBlock(const World &, const Creature &c, int graceMs = 0)
{
    return guarding(c) && c.m_entityData.timeSinceAbility >= 0 &&
           c.m_entityData.timeSinceAbility <= PerfectBlockMs + graceMs;
}
// One blocked hit: spends the guard and returns the share of the hit's damage that still gets
// through (0 for a perfect block). Used by World::attackCreature and by the remote client's
// received-hit loop alike, so both copies of the guard agree.
inline float guardHit(World &world, Creature &c, float damage, bool perfect, bool *heavyOut = nullptr,
                      bool *brokenOut = nullptr)
{
    auto &e = c.m_entityData;
    c.m_moves.guardHitAt = now(world);
    if (heavyOut) *heavyOut = false;
    if (brokenOut) *brokenOut = false;
    if (perfect || damage <= 0.f)
        return 0.f;
    const bool shield = hasShield(c);
    const float power = (std::max)(0.001f, c.blockPower());
    const float ratio = damage / power;
    float cost = std::clamp(ratio * (shield ? 0.45f : 0.6f), 0.05f, 0.7f);
    const bool heavy = ratio > (shield ? 1.3f : 1.0f);
    if (heavy)
        cost += 0.15f;
    float chip = heavy ? 0.16f : shield ? 0.06f : 0.1f;
    e.blockPower -= cost;
    if (e.blockPower <= 0.f) {
        // The guard breaks: this hit is still turned, but the arms are down for a moment.
        e.blockPower = -0.3f;
        chip = 0.3f;
        e.actionLockTime = (std::max)(e.actionLockTime, (int)GuardBreakMs);
        if (brokenOut) *brokenOut = true;
    } else if (heavy) {
        e.actionLockTime = (std::max)(e.actionLockTime, (int)GuardStaggerMs);
    }
    if (heavyOut) *heavyOut = heavy;
    return chip;
}
// World::update spends held guard. Released guard and the brief parry recover after the hit delay.
inline bool guardRest(const World &world, Creature &c, float elapsed, bool blocking)
{
    auto &e = c.m_entityData;
    if (blocking && !parryActive(c))
        return false;
    if (now(world) - c.m_moves.guardHitAt < GuardRegenDelayMs)
        return true;
    e.blockPower += elapsed / (blocking ? 3000.f : 1600.f);
    if (e.blockPower > 1.f)
        e.blockPower = 1.f;
    return true;
}

// --- Dash -----------------------------------------------------------------------------------------
inline bool dashing(const Creature &c) { return c.m_moves.dashMs > 0; }
inline int sinceDash(const World &world, const Creature &c)
{
    const int since = now(world) - c.m_moves.dashAt;
    return since < 0 ? 1000000 : since;
}
inline bool justDashed(const World &world, const Creature &c, int windowMs = DashComboWindowMs,
                       float *dirX = nullptr, float *dirY = nullptr)
{
    const int since = now(world) - c.m_moves.dashAt;
    if (since < 0 || since > windowMs)
        return false;
    if (dirX) *dirX = c.m_moves.dashX;
    if (dirY) *dirY = c.m_moves.dashY;
    return true;
}
// An action in its windup or strike, or a state that cannot be left with a dash.
inline bool committed(Creature &c)
{
    auto &e = c.m_entityData;
    switch (e.currentAbility) {
    case AbilityNone:
    case AbilitySneak:
    // Held skills: a dash lets go of them.
    case AbilityBlock: case AbilityChargedShot: case AbilitySalvo: case AbilityChargeBoomerang:
    case AbilityCrush: case AbilitySwirl: case AbilityMonsterCharge: case AbilityChargeFireball:
    case AbilitySupportRay: case Ability35: case Ability29:
        return false;
    case AbilitySit: case AbilitySleep: case AbilityRidePet: case AbilitySailBoat: case AbilityEat:
    case AbilityDrink: case AbilityTeleportToCity: case AbilityPresentItem: case AbilityOfferPetFood:
    case AbilityParry:
        return true;
    case AbilityIntercept:
    case AbilitySmash:
        return e.timeSinceAbility < c.attackDuration();
    default:
        break;
    }
    if (e.timeSinceAbility < 0 || e.timeSinceAbility >= c.attackDuration())
        return false;
    // The endlag (hold) may be dashed out of; the windup and the strike may not. (The parry chord reads
    // this; since 2.2.17 a dash itself may cut any attack, see dashLocked.)
    return e.timeSinceAbility < c.anticipationTime() + c.strikeTime();
}
// 2.2.17: the states a dash may not leave: resting, riding, eating, a teleport, presenting an item and
// the parry (its miss has its own lag). Every attack (windup, strike, follow-through, a finisher's
// lock, an aerial move or its landing) may be cut by a dash at any frame.
inline bool dashLocked(const Creature &c)
{
    switch (c.m_entityData.currentAbility) {
    case AbilitySit: case AbilitySleep: case AbilityRidePet: case AbilitySailBoat: case AbilityEat:
    case AbilityDrink: case AbilityTeleportToCity: case AbilityPresentItem: case AbilityOfferPetFood:
    case AbilityParry:
        return true;
    default:
        return false;
    }
}
// An attack (or a skill) still running: the dash key cuts it at once, even standing still.
inline bool attacking(Creature &c)
{
    const auto &e = c.m_entityData;
    if (e.currentAbility == AbilityNone || e.currentAbility == AbilitySneak || dashLocked(c))
        return false;
    return e.timeSinceAbility >= 0 && e.timeSinceAbility < c.attackDuration();
}
// Patch 729 (the player: "If I dash right after an attack, it cancels the animation, and the start-up for the
// next attack is so fast that I can attack in rapid succession if I attack, dash, attack, dash on repeat. I
// should be able to cancel the start-up animations of an attack with dash, but there should be a few frames
// after the attack frames where I can't dash. If I do hit dash during those attack frames though, it should
// buffer a dash to come out as soon as it's possible to dash again. Same should be true for dodge rolling"):
// 2.2.17 let a dash cut any frame of an attack. Now a dash or a roll may cut an attack's windup and the late
// part of its follow-through, but not its strike or the EvadeAfterMs after it; one pressed then is queued
// (queueEvade) and comes out the moment the lock ends, if that is within EvadeQueueMs of the press.
enum { EvadeAfterMs = 120, EvadeQueueMs = 600 };
// The ms left before a dash or a roll may cut what the creature is doing (0: it may now).
inline int evadeLockMs(Creature &c)
{
    const auto &e = c.m_entityData;
    switch (e.currentAbility) {
    case AbilityNone: case AbilitySneak:
    case AbilityBlock: case AbilityChargedShot: case AbilitySalvo: case AbilityChargeBoomerang:
    case AbilityCrush: case AbilitySwirl: case AbilityMonsterCharge: case AbilityChargeFireball:
    case AbilitySupportRay: case Ability35: case Ability29:
    case AbilityIntercept: case AbilitySmash:
        return 0;
    default:
        break;
    }
    if (dashLocked(c))
        return 0; // a state no dash leaves at all (canDash refuses it)
    const int t = e.timeSinceAbility, a = c.anticipationTime();
    const int end = (std::min)(a + c.strikeTime() + EvadeAfterMs, c.attackDuration());
    return t >= a && t < end ? end - t : 0;
}
inline void queueEvade(World &world, Creature &c, int kind, float x, float y)
{
    c.m_moves.evadeQueued = kind;
    c.m_moves.evadeQueuedAt = now(world);
    c.m_moves.evadeX = x;
    c.m_moves.evadeY = y;
}
// The queued dash or roll whose moment has come (1 or 2; it is taken off the queue), or 0.
inline int dueEvade(World &world, Creature &c)
{
    auto &m = c.m_moves;
    if (!m.evadeQueued)
        return 0;
    const int age = now(world) - m.evadeQueuedAt;
    if (age < 0 || age > EvadeQueueMs || c.m_entityData.hp <= 0.f) {
        m.evadeQueued = 0;
        return 0;
    }
    if (evadeLockMs(c) > 0)
        return 0;
    const int kind = m.evadeQueued;
    m.evadeQueued = 0;
    return kind;
}
inline bool canDash(Creature &c)
{
    const auto &e = c.m_entityData;
    if (e.hp <= 0.f || downed::isDowned(c) || e.stunTime > 0 || e.actionLockTime > 0 || e.rollTime != 0)
        return false;
    if (c.m_moves.dashCooldownMs > 0 || c.m_moves.dashMs > 0 || !affords(c.m_stamina, DashStamina))
        return false;
    if (e.flags & (1 << CreatureFlagInWater))
        return false;
    if (e.binaryToggles.climbing && (e.flags & (1 << CreatureFlagAtWall)))
        return false;
    if (c.isGliding() || c.m_petId != 0)
        return false;
    if (airborne(c) && c.m_moves.airDashUsed)
        return false;
    return !dashLocked(c);
}
// Starts a dash along (dirX, dirY) (world space; zero: the way the creature faces). Only the
// horizontal velocity is driven, so a dash in the air keeps the jump's or the fall's arc.
inline bool startDash(World &world, Creature &c, float dirX, float dirY, ServerUpdates *out)
{
    if (!canDash(c))
        return false;
    auto &e = c.m_entityData;
    float length = std::sqrt(dirX * dirX + dirY * dirY);
    if (length < 0.001f) {
        plasma::Matrix<float> turn;
        turn.identity();
        turn.rotateZ(e.rotation[2]);
        const plasma::Vector<3, float> ahead = turn.transformDirection(plasma::Vector<3, float>(0.f, 1.f, 0.f));
        dirX = ahead[0];
        dirY = ahead[1];
        length = std::sqrt(dirX * dirX + dirY * dirY);
        if (length < 0.001f)
            return false;
    }
    dirX /= length;
    dirY /= length;
    if (e.currentAbility != AbilityNone) {
        e.currentAbility = AbilityNone;
        e.timeSinceAbility = c.attackDuration() + 1;
    }
    e.charge = 0.f;
    c.m_moves.keySneak = false;
    c.m_moves.hopMs = 0;
    c.m_moves.dashMs = DashDriveMs;
    c.m_moves.dashCooldownMs = DashCooldownMs;
    c.m_moves.dashAt = now(world);
    c.m_moves.dashX = dirX;
    c.m_moves.dashY = dirY;
    if (airborne(c))
        c.m_moves.airDashUsed = true;
    c.m_stamina -= DashStamina;
    if (c.m_stamina < 0.f)
        c.m_stamina = 0.f;
    if (out) {
        ServerUpdates::SoundPacket whoosh;
        whoosh.position = plasma::Vector<3, float>(e.position);
        whoosh.sound = SoundSwingSlow;
        whoosh.pitch = 1.45f;
        whoosh.volume = 0.8f;
        out->sounds.push_back(whoosh);
        if (!airborne(c)) {
            ServerUpdates::ParticlePacket dust;
            dust.position = e.position;
            dust.position[2] -= Fixed(e.appearance.size[2] * 0.45f);
            dust.color = plasma::Vector<4, float>(0.82f, 0.78f, 0.7f, 0.7f);
            dust.acceleration = plasma::Vector<3, float>(0.f, 0.f, 1.5f);
            dust.size = 0.16f;
            dust.count = 6;
            dust.spread = 0.6f;
            out->particles.push_back(dust);
        }
    }
    return true;
}
// 2.2.17: a short driven step along (dirX, dirY) (world, unit): a ranged sidestep or backstep shot, the
// air backflip's drift. No stamina, no cooldown, not a dash for the combos; it eases off like the dash.
inline void startHop(Creature &c, float dirX, float dirY, float speed, int ms)
{
    const float length = std::sqrt(dirX * dirX + dirY * dirY);
    if (length < 0.001f || ms <= 0 || c.m_moves.dashMs > 0)
        return;
    c.m_moves.hopX = dirX / length;
    c.m_moves.hopY = dirY / length;
    c.m_moves.hopSpeed = speed;
    c.m_moves.hopMs = c.m_moves.hopTotal = ms;
}
// The drive (World::update, after the horizontal speed cap, by the creature's owner). Sets the
// horizontal velocity only.
inline void drive(const World &world, Creature &c, plasma::Vector<3, float> &motion, int milliseconds)
{
    auto &st = c.m_moves;
    if (st.hopMs > 0 && st.dashMs <= 0) {
        if (c.m_entityData.stunTime > 0 || c.m_entityData.hp <= 0.f || c.isGliding()) {
            st.hopMs = 0;
        } else {
            st.hopMs -= milliseconds;
            const float left = st.hopMs > 0 ? (float)st.hopMs / (float)(std::max)(1, st.hopTotal) : 0.f;
            const float speed = st.hopSpeed * (0.45f + 0.55f * left);
            motion[0] = st.hopX * speed;
            motion[1] = st.hopY * speed;
            if (st.hopMs < 0)
                st.hopMs = 0;
        }
    }
    if (st.dashMs <= 0)
        return;
    const auto &e = c.m_entityData;
    const int since = now(world) - st.dashAt;
    const bool attacking = e.currentAbility != AbilityNone && e.currentAbility != AbilitySneak &&
                           e.timeSinceAbility >= 0 && e.timeSinceAbility < since;
    if (e.stunTime > 0 || e.hp <= 0.f || (attacking && since > DashAttackCutMs) || c.isGliding()) {
        st.dashMs = 0;
        plasma::Vector<2, float> flat(motion[0], motion[1]);
        if (flat.squaredLength() > DashCarry * DashCarry) {
            flat.normalize();
            motion[0] = flat[0] * DashCarry;
            motion[1] = flat[1] * DashCarry;
        }
        return;
    }
    st.dashMs -= milliseconds;
    // 2.2.17: eases from DashSpeed down to the carry over the drive (a step that settles, not a burst).
    const float remaining = st.dashMs > 0 ? (float)st.dashMs / (float)DashDriveMs : 0.f;
    const float speed = DashCarry + (DashSpeed - DashCarry) * remaining;
    motion[0] = st.dashX * speed;
    motion[1] = st.dashY * speed;
    if (st.dashMs < 0)
        st.dashMs = 0;
}

// --- Sneak -----------------------------------------------------------------------------------------
// How well a creature sneaks, 0..~0.83: rogues best, rangers good, warriors and mages weaker;
// modest at level 1, strong at high level. A rogue's Sneak skill points still count.
inline float sneakSkill(const Creature &c)
{
    const auto &e = c.m_entityData;
    const float level = (float)(std::max)(1, e.level);
    const float grown = 1.f - 1.f / ((level - 1.f) * 0.06f + 1.f); // 0 at 1, .53 at 20, .83 at 80
    float skill;
    switch (e.classType) {
    case ClassRogue: skill = 0.25f + 0.6f * grown; break;
    case ClassRanger: skill = 0.15f + 0.47f * grown; break;
    case ClassRunekeeper: skill = 0.1f + 0.4f * grown; break;
    case ClassMage: skill = 0.05f + 0.32f * grown; break;
    default: skill = 0.05f + 0.3f * grown; break;
    }
    if (e.classType == ClassRogue) {
        const int points = e.skillLevels[SkillClassAbilitySecond];
        if (points > 0)
            skill = (std::max)(skill, 1.f - 1.f / (points * 0.1f + 1.f));
    }
    return std::clamp(skill, 0.f, 0.9f);
}
inline bool sneaking(const Creature &c) { return c.m_entityData.currentAbility == AbilitySneak; }
// 2.2.16: the crawl (Alt + Ctrl): sneaking low, very slow, quieter still (CrawlMark).
inline bool crawling(const Creature &c)
{
    return sneaking(c) && c.m_entityData.timeSinceAbility >= CrawlMark;
}
// The sneak key may (re)start AbilitySneak: nothing is running, or the last attack has finished.
inline bool sneakMayStart(Creature &c)
{
    auto &e = c.m_entityData;
    if (e.hp <= 0.f || downed::isDowned(c) || e.stunTime > 0 || c.m_petId != 0 || dashing(c))
        return false;
    switch (e.currentAbility) {
    case AbilityNone: return true;
    case AbilitySneak:
    case AbilitySit: case AbilitySleep: case AbilityRidePet: case AbilitySailBoat: case AbilityEat:
    case AbilityDrink: case AbilityTeleportToCity: case AbilityPresentItem: case AbilityOfferPetFood:
    case AbilityBlock: case AbilityChargedShot: case AbilitySalvo: case AbilityChargeBoomerang:
    case AbilityCrush: case AbilitySwirl: case AbilityMonsterCharge: case AbilityChargeFireball:
    case AbilitySupportRay: case Ability35: case Ability29: case AbilityHealingStream: case AbilityParry:
        return false;
    default:
        return e.timeSinceAbility > c.attackDuration();
    }
}
// The multiplier on the distance at which `observer` notices `observed` (1: not sneaking). Uses only
// synced state, so the host judges remote players the same way.
inline float detection(const Creature &observer, const Creature &observed)
{
    if (!sneaking(observed))
        return 1.f;
    const bool low = crawling(observed);
    // A crawl is noticed from nearer still: .57 (warrior, level 1) .. .2.
    float scale = 1.f - ((low ? 0.4f : 0.25f) + 0.5f * sneakSkill(observed)); // .72 (warrior, level 1) .. .33
    const int gap = observer.m_entityData.level - observed.m_entityData.level;
    if (gap > 0)
        scale += 0.04f * (float)gap;
    const auto &v = observed.m_entityData.velocity;
    if (v[0] * v[0] + v[1] * v[1] > 64.f)
        scale += 0.1f; // hurrying is heard
    return std::clamp(scale, low ? 0.2f : 0.3f, 1.f);
}

// --- Per update (World::update, every creature, after the ability clock) --------------------------
inline void tick(World &world, Creature &c, int milliseconds)
{
    auto &st = c.m_moves;
    auto &e = c.m_entityData;
    if (st.dashCooldownMs > 0) {
        st.dashCooldownMs -= milliseconds;
        if (st.dashCooldownMs < 0)
            st.dashCooldownMs = 0;
    }
    if (st.parryCooldownMs > 0) {
        st.parryCooldownMs -= milliseconds;
        if (st.parryCooldownMs < 0)
            st.parryCooldownMs = 0;
    }
    if (!airborne(c) || (e.binaryToggles.climbing && (e.flags & (1 << CreatureFlagAtWall))))
        st.airDashUsed = false;
    if (!owned(world, c))
        return;
    // Going down (combat-downed) ends a dash, a parry and the sneak key's sneak at once.
    if (downed::isDowned(c)) {
        st.dashMs = 0;
        if (parryActive(c) || (st.keySneak && sneaking(c))) {
            e.currentAbility = AbilityNone;
            e.timeSinceAbility = 0;
        }
        st.keySneak = false;
        return;
    }
    // A parry whose window passed without a hit: a short stagger (the risk), then it ends.
    if (parryActive(c) && !st.parryLanded) {
        const int window = st.parryWindowMs > 0 ? st.parryWindowMs : parryWindowMs(c);
        if (e.timeSinceAbility > window) {
            e.currentAbility = AbilityNone;
            e.timeSinceAbility = 0;
            e.actionLockTime = (std::max)(e.actionLockTime, (int)ParryMissRecoveryMs);
        }
    }
}

} // namespace combat_moves
} // namespace cube
