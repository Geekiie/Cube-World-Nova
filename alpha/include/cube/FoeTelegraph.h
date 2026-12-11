// 2.2.18 enemy telegraphs, stun windows and the out-of-combat mend (the player on 2.2.17: "Please make enemy attacks
// more telegraphed in some way, so its easier to parry ... All of their abilities and attacks are like instant,
// its hard to dodge and parry ... Maybe depending on the level, their attacks can be less telegraphed, but easy
// low level enemies should be more obvious"; "For like the ground circle aoe attacks enemies do, there's still no
// indicator that it's happening or when it causes damage"; "The boss only gets stunned for like a second";
// "If an enemy loses aggro, instead of instantly getting full health, it should start slowly regenerating").
//
// Shared by the host and every client. Everything that both sides compute (the clarity of a telegraph, the
// lengthened native wind-up, the strike moment, the outline pulse) reads synced creature data only (hostility,
// level, rarity, race, size, tag, ability and its clock), and the living-world gate is wollay::townRevision(),
// which the host and the clients set identically. So the wind-up the client animates is the wind-up whose hit
// the host lands, and a parry timed to the visible strike catches it.
//
//  - Native attacks: Creature::anticipationTime() returns windup() for hostile enemies (CreatureStats.cpp). The
//    pose is held longer (Alpha's poses switch on the anticipation), by clarity and by how heavy the blow is.
//  - The host draws each wind-up (FoeTelegraph.inl, tell::native from WorldUpdate): a glint at the weapon or the
//    jaws that grows and flares just before the hit, a filling ground mark for every area attack (and in front of
//    big or heavy melee), a charge glow for shots and casts, a flash at the damage moment.
//  - The client adds a coloured outline pulse (rimPulse, GameControllerRender creatureRim) and draws the ground
//    marks as flat translucent decals (FoeTelegraphFx.h).
//  - A parry knockdown, a broken wind-up or a charge into a wall stuns a boss for a real window (2.5-3 s,
//    knockdownMs, stagger). 2.2.18b: no poise meter and no bar (the player: "I don't want a poise bar").
#pragma once
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/ParticleIds.h"
#include "cube/SoundIds.h"
#include "cube/ServerUpdates.h"
#include "cube/WollayLands.h"
#include "cube/TownDepths.h"
#include "cube/RareElites.h"
#include "cube/SleepingHill.h"
#include "cube/WorldDifficulty.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iterator>
#include <string>
#include <unordered_map>

namespace cube {
class World;
namespace tell {
using Pos = plasma::Vector<3, Fixed>;

// ParticlePacket.type of a ground mark (host -> client; FoeTelegraphFx.h expands it), and the client's own
// decal pieces. Clear of Alpha's particle ids, NovaFx (0x4e4658..) and the other Nova packets.
constexpr int MarkPacket = 0x46540001;
constexpr int DecalPart = 0x46540002;
enum Shape { Circle = 1, Ring = 2, Arc = 3, Line = 4, Stroke = 5,
             // 2.2.19: an area blow's impact (shockwave rings and a camera shake sized by `extra` = weight 0..1), a
             // curated ability's prop (`extra` = PropKind, `fill` its phase), a status on the traveler standing there
             // (`fill` = StatusKind, `heading` = ms, `extra` = strength).
             Impact = 6, Prop = 7, Status = 8,
             // 2.2.20: a charged attack is about to be released: the creature standing at the centre flashes (its
             // outline, rimPulse) for a moment. `size` = its width.
             BodyFlash = 9, BodyMotion = 10,
             // Patch 701 (FoeAttackFx.h): something thrown or shot that the client flies along its whole path
             // (`extra` slots hold the path, see hurl), a spray out of a mouth across a wedge (spray), and a
             // cord between a caster and what it holds (cord).
             Throw = 11, Spray = 12, Cord = 13 };
// Patch 701 (the player, 2026-12-06: "for EVERY SINGLE enemy special attack, you have this just transparent overlay thing
// to show where it is and to show the 'attack'. I hate that, if they have an attack, make it an actual effect, not
// just a transparent overlay. Like if it's a mud sink pit special attack or something where it slows you down, have
// it spit or throw a ball of mud to that spot, and then make that spot of the ground all muddy, not just a glowing
// overlay. Do it for every single attack."). Every mark, strike, prop and zone now names what it is made of, and
// the client (FoeAttackFx.h) builds it out of that: the ground stirring before it lands, the thing flying there,
// the burst where it lands and what it leaves on the ground. A packet's count is shape | stuff << 8 | body << 16.
enum Stuff { NoStuff = 0, Earth, Stone, Mud, Slime, Fire, Frost, Water, Web, Spore, Dust, Smoke, Ink, Shadow, Arcane,
             Spark, Wind, Sound, Thorn, Crystal, Bone, Sting, StuffCount };
// What a Throw packet flies (FoeAttackFx.h drawFlight). Append only.
enum Body { BodyGlob = 1, BodyBoulder, BodyBomb, BodyArrow, BodyStinger, BodySeed, BodyPod, BodyEgg, BodyNet,
            BodyLash,   // a tongue, a chain or a thread run out from the body to the far end (and a tongue back)
            BodyBeam,   // a beam standing along its whole lane at once
            BodyStream, // a jet: a run of drops one after another
            BodyShard, BodyBone, BodyCaltrop, BodyCount };
// A danger mark's third byte: SurfaceOnly = nothing stands up out of the ground when it lands (a breath, a spray,
// a sweep or a cry passed over it): only what it throws about.
enum MarkFlag { SurfaceOnly = 1 };
inline int shapeOf(int count) { return count & 255; }
inline int stuffOf(int count) { return (count >> 8) & 255; }
inline int bodyOf(int count) { return (count >> 16) & 255; }
// 2.2.19 (FoeArts.h): what a prop packet draws (client FoeTelegraphFx.h drawProp). Append only.
enum PropKind {
    PropBubble = 1, PropRubble, PropWeb, PropTotem, PropDrone, PropBoulder, PropMine, PropEgg, PropBomb, PropOrb,
    PropCrystal, PropLure, PropThorn, PropFlame,
    // ground zones (a calm edge and the zone's own stuff scattered inside)
    ZoneSticky, ZoneBurn, ZoneFrost, ZoneSmoke, ZoneSpore, ZoneInk, ZoneDust, ZoneStatic, ZoneCaltrop, ZoneWeb,
    PropArrowFlight, PropFallingStone, PropSporeCap, PropSporePod, PropChain, PropSeedFlight, PropStingFlight, PropGlobFlight,
    ZoneAcid, // patch 701: a pool of acid or venom lying on the ground (ZoneSpore is the cloud of a burst pod)
    PropKindLast
};
enum StatusKind { StatusSlow = 1, StatusDaze = 2, StatusBlind = 3 };
// = foe::Art (FoeTactics.inl Phase; checked there): a curated ability is running (FoeArts.inl).
constexpr unsigned char TacticsArtPhase = 13;
// The ability id of a telegraphed ground strike (World::attackCreature): never parried (jump, roll or leave the
// mark); its stagger is foe::pendingStagger(), as for foe::SpecialBlow.
constexpr int GroundBlow = -38302;
// = wollay::ScarBoss / wollay::ScarGuardian (WollayScar.h; checked in FoeTelegraph.inl).
constexpr int ScarBossTag = 0x5342f001, ScarGuardianTag = 0x5342f003;
constexpr int BossKnockdownMs = 3000, VeteranKnockdownMs = 1800, BossStunFloorMs = 2500;
// = foe::Special (FoeTactics.inl Phase; checked there): FoeTactics draws its own specials' marks.
constexpr unsigned char TacticsSpecialPhase = 11;
constexpr int MendDelayMs = 5000;
constexpr float MendPerSecond = .02f;

inline bool living() { return wollay::townRevision() > 0; }

// A boss by its synced body (the client agrees): Alpha's boss races, floor keepers, legends, the scar's boss and
// guardian, the sleeping hill, and anything rarity 4 or more.
inline bool bossBody(const Creature &c)
{
    const auto &e = c.m_entityData;
    const int tag = e.questZone[2];
    return const_cast<Creature &>(c).isBoss() || town_depths::townSentinel(tag) || elites::legend(tag) ||
           tag == ScarBossTag || tag == ScarGuardianTag || tag == hill::BossTag || e.rarity >= 4;
}
// bossBody, or a creature the dungeon code marked (host: markBoss).
inline bool bossLike(const Creature &c) { return bossBody(c) || c.m_foe.markedBoss; }
inline void markBoss(Creature &c) { c.m_foe.markedBoss = true; }
inline bool veteranBody(const Creature &c)
{
    return elites::marked(c.m_entityData.questZone[2]) || c.m_entityData.rarity >= 3;
}

// 0.12..1: how obvious this enemy's telegraphs are. A level 1 common foe 1; it falls with level (to 0.15 by
// level 37), rarity and boss tier, and is never 0.
inline float clarity(const Creature &c)
{
    const auto &e = c.m_entityData;
    const float level = float((std::max)(1, int(e.level)));
    float k = .15f + .85f * std::clamp(1.f - (level - 1.f) / 36.f, 0.f, 1.f);
    k -= .06f * float((std::min)(4, (std::max)(0, int(e.rarity))));
    if (bossBody(c))
        k -= .08f;
    return std::clamp(k, .12f, 1.f);
}
// A scripted wind-up (FoeTactics' specials, a boss mechanic) by clarity: x1.45 at level 1, x0.9 late, >= x0.85.
inline int scaleTell(const Creature &c, int ms)
{
    return int(float(ms) * (std::max)(.85f, .82f + .63f * clarity(c)));
}

// ---- 2.2.20 ground marks only for big specials, and short ones at high level / high difficulty -------------
// (the player on 2.2.19: "its fine for like big special attacks that enemies do, but any kind of average attacks or
// abilities it doesn't make a lot of sense, ESPECIALLY if its melee based. Just have the enemy flash or something
// right before they release the attack they're charging. Regular hits dont need any indication. Make sure harder
// type enemies and high level enemies dont give you a lot of time for that anticipation marker on the ground, it
// should be fast so its a reaction test at higher difficulties.")
//
// The world's difficulty (worlds, notes2220\worlds.md, WorldDifficulty.h): Story, Normal, Hard, Brutal; known on
// the host and every guest. Its telegraphScale (1.40 / 1 / .72 / .50) shortens a big special's ground mark.
inline int worldDifficulty() { return difficulty::level(); }
constexpr int MinMarkMs = 260;
// 0.12..1: the share of a big special's wind-up its ground mark shows for. Level 1 on Normal: all of it; it falls
// to about a quarter by level 36 (x telegraphScale: Hard .72, Brutal .5, Story 1.4), rarity takes a little more.
inline float markPace(const Creature &c)
{
    const auto &e = c.m_entityData;
    const float level = float((std::max)(1, int(e.level)));
    float p = (1.f - .72f * std::clamp((level - 1.f) / 35.f, 0.f, 1.f)) * difficulty::telegraphScale();
    p -= .04f * float((std::min)(4, (std::max)(0, int(e.rarity))));
    return std::clamp(p, .12f, 1.f);
}
// How long before a big special lands its mark shows (the wind-up itself, and so the fight, is unchanged: the
// pose and the flash come first, the mark is the last-moment reaction test).
inline int markWindow(const Creature &c, int windupMs)
{
    if (windupMs <= MinMarkMs)
        return (std::max)(1, windupMs);
    return std::clamp(int(float(windupMs) * markPace(c)), MinMarkMs, windupMs);
}
// The bodies that may use heavy area attacks at all (= foe::aoeFits, FoeTactics.inl; kept identical).
inline bool heavyBody(const Creature &c)
{
    const auto &e = c.m_entityData;
    if (bossLike(c) || e.appearance.size[0] >= 2.2f || (veteranBody(c) && e.appearance.size[0] >= 1.5f))
        return true;
    switch (e.race) {
    case RaceMammoth: case RaceSaurian: case RaceTroll: case RaceDarkTroll: case RaceOgre: case RaceYeti:
    case RaceCyclops: case RaceRuneGiant: case RaceHellDemon: case RaceGolem: case RaceEmberGolem: case RaceSnowGolem:
    case RaceMinotaur: case RaceCinderHart:
        return true;
    default:
        return false;
    }
}
// Whether a scripted ground blow (tell::strike) is a big special that shows its ground: every move of a boss (floor
// keepers, dungeon bosses, legends), and a heavy area blow of a heavy body. Everything else (curated abilities,
// roster specials, lines, small circles) lands with no mark: its pose and its flash are the telegraph.
inline bool bigStrike(const Creature &owner, int shape, float size, float damage, float weight)
{
    if (bossLike(owner))
        return true;
    if (!heavyBody(owner) || shape == Line || size < 4.5f)
        return false;
    const float heavy = weight >= 0.f ? weight : std::clamp((damage - .3f) / 1.9f, 0.f, 1.f);
    return heavy >= .45f;
}

// ---- 2.2.20 the flash before a charged release ------------------------------------------------------------
// The host sends a BodyFlash packet ~FlashLeadMs before a scripted charge (a special's brace, an art's wind-up, a
// boss move) lets go; the client notes it and rimPulse lights the creature's outline for FlashMs. Alpha's own heavy
// native attacks are timed on the client from synced data (rimPulse). Client registry: render/update thread.
constexpr int FlashLeadMs = 140, FlashMs = 135;
inline long long tellNowMs()
{
    return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}
inline std::unordered_map<long long, long long> &bodyFlashes()
{
    static std::unordered_map<long long, long long> flashes;
    return flashes;
}
inline void noteBodyFlash(long long id)
{
    auto &list = bodyFlashes();
    const long long now = tellNowMs();
    if (list.size() > 48)
        for (auto it = list.begin(); it != list.end();)
            it = now - it->second > 2000 ? list.erase(it) : std::next(it);
    list[id] = now;
}
// 0..1: a quick rise and a softer fall.
inline float flashEnvelope(int ms)
{
    if (ms < 0 || ms > FlashMs)
        return 0.f;
    return ms < 55 ? float(ms) / 55.f : 1.f - float(ms - 55) / float(FlashMs - 55);
}
inline float noted(const Creature &c)
{
    const auto &list = bodyFlashes();
    if (list.empty())
        return 0.f;
    auto it = list.find(c.m_id);
    if (it == list.end())
        return 0.f;
    const long long d = tellNowMs() - it->second;
    return d > FlashMs ? 0.f : flashEnvelope(int(d));
}

// Alpha's native attacks whose wind-up is lengthened (and drawn). Held charges (crush, swirl, the monster brace,
// drawn bows), their releases, the golem's smash jump, the dive roll and the scream are not: the charge or the
// jump is their tell.
inline bool lengthened(int a)
{
    if (a >= 160 && a < 230)
        return true; // the weapon chains enemies run too (CombatCombos.h)
    switch (a) {
    case AbilityRightSlash: case AbilityLeftSlash: case Ability3: case Ability4: case AbilityPerforate:
    case AbilityRightStab: case AbilityLeftStab: case AbilityShieldAttack: case AbilityBlockJab:
    case AbilityCrossedWeaponSweep: case AbilityLeftSweep: case AbilityRightSweep: case AbilityOverheadChop:
    case AbilityAmbush: case AbilityLeftDaggerPierce: case AbilityRightDaggerPierce: case AbilityKick:
    case AbilityRangerKick: case AbilityTwoHandedSweep: case AbilityTwoHandedThrust: case AbilityTwoHandedSpin:
    case AbilityTwoHandedSlam: case AbilityTwoHandedSwing: case AbilityHeadbutt: case AbilityHornCharge:
    case AbilityTailStrike: case AbilityStomp: case AbilityBite: case AbilityDashForward: case AbilityDashLeft:
    case AbilityDashRight: case AbilityCyclone: case AbilityShellSpin: case Ability93: case AbilityQuake:
    case AbilityShoot: case AbilityThrowBoomerang: case AbilityFireball: case AbilityWaterSplash: case AbilityLava:
    case AbilityWaterCloud: case AbilityFirebolt: case AbilityBraceletFirebolt: case AbilityWaterDrop:
    case AbilityBraceletWaterDrop: case AbilityWandFirebolt: case AbilityWandWaterDrop: case AbilityFireSwirl:
    case AbilityWaterSwirl: case AbilityFireVortex: case AbilityWaterVortex: case AbilityFireSalvo:
    case AbilityWaterSalvo: case AbilityThrowRock: case AbilityFireRay: case AbilityFireBeam:
        return true;
    default:
        return false;
    }
}
inline bool shot(int a)
{
    switch (a) {
    case AbilityShoot: case AbilityThrowBoomerang: case AbilityFireball: case AbilityWaterSplash:
    case AbilityFirebolt: case AbilityBraceletFirebolt: case AbilityWaterDrop: case AbilityBraceletWaterDrop:
    case AbilityWandFirebolt: case AbilityWandWaterDrop: case AbilityFireSalvo: case AbilityWaterSalvo:
    case AbilityThrowRock: case AbilityFireRay: case AbilityFireBeam:
        return true;
    default:
        return false;
    }
}
// Hits in pulses all through the strike (WorldUpdate's repeating windows): the first pulse is the moment.
inline bool pulsed(int a)
{
    switch (a) {
    case AbilityShellSpin: case AbilityCyclone: case AbilityFireSwirl: case AbilityFireVortex: case AbilityWaterSwirl:
    case AbilityWaterVortex: case AbilityPerforate: case AbilityQuake:
        return true;
    default:
        return false;
    }
}
// An area attack: a ground mark round its centre (FoeTelegraph.inl places and sizes it as WorldUpdate does).
inline bool area(int a)
{
    switch (a) {
    case AbilityStomp: case AbilityQuake: case AbilityCyclone: case AbilityShellSpin: case Ability93:
    case AbilityDashForward: case AbilityDashLeft: case AbilityDashRight: case AbilityFireSwirl: case AbilityWaterSwirl:
    case AbilityFireVortex: case AbilityWaterVortex: case AbilityLava: case AbilityWaterCloud:
    case AbilityTwoHandedSpin: case AbilityTwoHandedSlam:
        return true;
    default:
        return false;
    }
}

// 0..1: how heavy a native blow is (the size of its telegraph, and part of its length).
inline float strength(const Creature &c, int a)
{
    float s = .3f;
    switch (a) {
    case AbilityStomp: case AbilityQuake: case AbilityHornCharge: case Ability93: case AbilityCyclone:
    case AbilityShellSpin: case AbilityTwoHandedSlam: case AbilityTwoHandedSpin: case AbilityFireRay:
    case AbilityFireVortex: case AbilityWaterVortex:
        s = .85f;
        break;
    case AbilityOverheadChop: case AbilityTwoHandedSweep: case AbilityTwoHandedThrust: case AbilityTwoHandedSwing:
    case AbilityHeadbutt: case AbilityTailStrike: case AbilityCrossedWeaponSweep: case AbilityDashForward:
    case AbilityDashLeft: case AbilityDashRight: case AbilityFireball: case AbilityFireSwirl: case AbilityWaterSwirl:
    case AbilityLava: case AbilityWaterCloud: case AbilityFireBeam: case AbilityThrowRock: case AbilityFireSalvo:
    case AbilityWaterSalvo: case AbilityWaterSplash:
        s = .55f;
        break;
    default:
        if (a >= 160 && a < 230)
            s = .4f;
        break;
    }
    s += std::clamp((c.m_entityData.appearance.size[0] - 1.f) * .12f, 0.f, .3f);
    if (bossBody(c))
        s += .15f;
    return std::clamp(s, 0.f, 1.f);
}

// The lengthened wind-up of an enemy's native attack (Creature::anticipationTime). Alpha's own is `raw`.
// Level 1: a 100 ms slash becomes about 550 ms and a bite about 900; level 37+: about 270 and 520. Wind-ups of
// 900 ms or more (rays, vortices, explosions) are long enough already.
inline int windup(const Creature &c, int a, int raw)
{
    if (raw <= 0 || raw >= 900)
        return raw;
    const float k = clarity(c), s = strength(c, a);
    const float room = std::clamp((900.f - float(raw)) / 600.f, .3f, 1.f);
    const float extra = (110.f + 330.f * k) * (.65f + .55f * s) * room;
    const int out = int(float(raw) * (1.f + .3f * k) + extra);
    return (std::min)(out, raw + 900);
}
inline bool candidate(const Creature &c, int a)
{
    return c.m_entityData.hostilityType == HostilityEnemy && lengthened(a) && living();
}
// Alpha's own wind-up (Creature::anticipationTime without the telegraph).
inline int &rawDepth()
{
    static thread_local int depth = 0;
    return depth;
}
inline int natural(Creature &c, int a = -1)
{
    ++rawDepth();
    const int t = c.anticipationTime(a);
    --rawDepth();
    return t;
}

// From the ability's start to its first hit window: where WorldUpdate's strike lands (the flash, the end of the
// fill, the moment to parry).
inline int strikeMoment(Creature &c, int a)
{
    const int an = c.anticipationTime(a), st = c.strikeTime(a);
    if (a == AbilityHeadbutt || a == AbilityHornCharge)
        return an + st / 3;
    if (a == Ability93)
        return an + st / 5;
    if (pulsed(a) || shot(a) || a == AbilityLava || a == AbilityWaterCloud)
        return an;
    return (std::max)(an, an + st / 2 - 100);
}

// 2.2.20: Alpha's native attacks that are charged (a stomp, a quake, a spin, a slam, a horn charge, a ray, a vortex,
// an explosion, the golem's smash): the outline flashes just before they land. Everything else (slashes, bites,
// stabs, shots) has no tell but its own pose.
inline bool chargedNative(int a)
{
    switch (a) {
    case AbilityStomp: case AbilityQuake: case AbilityHornCharge: case Ability93: case AbilityCyclone:
    case AbilityShellSpin: case AbilityTwoHandedSlam: case AbilityTwoHandedSpin: case AbilityFireRay: case AbilityFireBeam:
    case AbilityFireVortex: case AbilityWaterVortex: case AbilityFireSwirl: case AbilityWaterSwirl: case AbilityLava:
    case AbilityWaterCloud: case AbilityDashForward: case AbilityDashLeft: case AbilityDashRight: case AbilityExplosion:
    case AbilityFireExplosion: case AbilitySmash:
        return true;
    default:
        return false;
    }
}

// The outline of an enemy (GameControllerRender's creatureRim adds it to the rim). 2.2.20 (the player: "Just have the
// enemy flash or something right before they release the attack they're charging. Regular hits dont need any
// indication"): no pulse while it winds up; a short warm flash of the outline (not of the screen) just before a
// charged attack lets go - a scripted charge by the host's BodyFlash packet, a charged native by its own timing.
// False when there is none.
inline float releaseWhite(Creature &c)
{
    const auto &e = c.m_entityData;
    if (e.hostilityType != HostilityEnemy || e.hp <= 0.f || e.stunTime > 0 || !living()) return 0.f;
    float amount = noted(c);
    if (e.timeSinceAbility >= 0 && chargedNative(e.currentAbility)) {
        const int moment = strikeMoment(c, e.currentAbility);
        if (moment >= FlashLeadMs)
            amount = (std::max)(amount, flashEnvelope(e.timeSinceAbility - (moment - FlashLeadMs)));
    }
    return .72f * amount;
}

// ---- stun windows ---------------------------------------------------------------------------------------
// The stun of a parry knockdown (CombatMoves.h parryKnockdown): bosses 3 s (2.5 s at the least when it comes
// again within 10 s), veterans 1.8 s; 0 leaves the traveler's ParryStaggerMs.
inline int knockdownMs(const Creature &c)
{
    if (c.m_entityData.hostilityType != HostilityEnemy || !living())
        return 0;
    const bool boss = bossLike(c);
    int ms = boss ? BossKnockdownMs : veteranBody(c) ? VeteranKnockdownMs : 0;
    if (ms && c.m_foe.staggerRecentMs > 0)
        ms = (std::max)(boss ? 2500 : 1300, ms * 4 / 5);
    return ms;
}
// A stun window opened (a knockdown, a broken wind-up): its length, the shorter next window, and FoeTactics
// resumes in a recovery when it is over.
inline void noteStagger(Creature &c, int ms)
{
    foe::Mind &m = c.m_foe;
    m.staggerTotal = (std::max)(ms, 1);
    m.staggerRecentMs = 10000;
    m.staggered = true;
}
inline void motesAt(ServerUpdates *out, const Pos &at, float r, float g, float b, int count, float size, float spread,
                    float rise)
{
    if (!out || count <= 0)
        return;
    ServerUpdates::ParticlePacket p;
    p.type = ParticleGlow;
    p.position = at;
    p.color = plasma::Vector<4, float>(r, g, b, 1.f);
    p.count = count;
    p.size = size;
    p.spread = spread;
    p.acceleration = plasma::Vector<3, float>(0.f, 0.f, rise);
    out->particles.push_back(p);
}
// Opens a stun window of ms (host): pose and charge dropped, motionless, the bar and a burst of sparks.
inline void stagger(Creature &c, int ms, ServerUpdates *out)
{
    auto &e = c.m_entityData;
    e.stunTime = (std::max)(e.stunTime, ms);
    e.currentAbility = AbilityNone;
    e.timeSinceAbility = 0;
    e.charge = 0.f;
    e.acceleration = plasma::Vector<3, float>(0.f, 0.f, 0.f);
    noteStagger(c, e.stunTime);
    if (!out)
        return;
    ServerUpdates::SoundPacket clang;
    clang.position = plasma::Vector<3, float>(e.position);
    clang.sound = SoundShieldSlam;
    clang.pitch = .62f;
    out->sounds.push_back(clang);
    ServerUpdates::SoundPacket ring;
    ring.position = clang.position;
    ring.sound = SoundSwordHit03;
    ring.pitch = .7f;
    out->sounds.push_back(ring);
    Pos top = e.position;
    top[2] += Fixed(e.appearance.size[2] * .45f);
    motesAt(out, top, 1.f, .86f, .35f, 10, .24f, e.appearance.size[0] * .45f + .4f, 1.6f); // 2.2.222: 10, was 22
}
// 2.2.18b: any stun a boss takes (a heavy blow's stun, a ground blow's stagger) lasts at least BossStunFloorMs
// (World::applyHit); a creature's own short stuns are untouched.
inline int bossStun(const Creature &target, int ms)
{
    if (ms <= 0 || target.m_entityData.hostilityType != HostilityEnemy || !living() || !bossBody(target))
        return ms;
    return (std::max)(ms, BossStunFloorMs);
}

// ---- out of combat --------------------------------------------------------------------------------------
// Replaces Alpha's instant full heal of an enemy nobody fights (WorldUpdate): after MendDelayMs out of combat it
// mends MendPerSecond of its health a second. Keepers mend in KeeperAnswer.inl by the same rule.
inline void mend(Creature &c, int ms)
{
    foe::Mind &m = c.m_foe;
    if (!c.m_aggro.empty()) {
        m.calmMs = 0;
        return;
    }
    m.calmMs = (std::min)(60000, m.calmMs + ms);
    if (m.calmMs < MendDelayMs || town_depths::townSentinel(c.m_entityData.questZone[2]))
        return;
    auto &e = c.m_entityData;
    const float full = c.maxHP();
    if (e.hp < full)
        e.hp = (std::min)(full, e.hp + full * MendPerSecond * float(ms) * .001f);
}

// A boss's arena (host): it never leaves this circle (FoeTactics arenaHold) and keeps its quarry while it stays
// within radius + 30. Keepers use their den's territory (KeeperAnswer.inl) without this.
inline void setArena(Creature &c, const Pos &centre, float radius)
{
    c.m_foe.arena = centre;
    c.m_foe.arenaR = radius;
}

// ---- ground marks (host -> client) -------------------------------------------------------------------------
// One packet: centre, size (radius / length / bar width), fill 0..1 (>= 2: the flash), heading (radians),
// extra (inner radius / half-angle / half-width / packed stroke), tint and clarity (the decal's strength).
inline void mark(ServerUpdates *out, int shape, const Pos &centre, float size, float fill, float heading, float extra,
                 float r, float g, float b, float clarity, int stuff = Earth, int flags = 0)
{
    if (!out || !(size > 0.f))
        return;
    ServerUpdates::ParticlePacket p;
    p.type = MarkPacket;
    p.position = centre;
    p.size = size;
    p.count = shape | (stuff << 8) | (flags << 16);
    p.spread = 0.f;
    p.acceleration = plasma::Vector<3, float>(fill, heading, extra);
    p.color = plasma::Vector<4, float>(r, g, b, std::clamp(clarity, .1f, 1.f));
    out->particles.push_back(p);
}
// A cue carries an exact actor ID in four integral float lanes. IDs can be negative,
// and positional matching can select the wrong actor in a packed encounter.
inline void tagActor(ServerUpdates::ParticlePacket &p, long long id)
{
    const auto bits = static_cast<unsigned long long>(id);
    for (int i = 0; i < 4; ++i)
        p.color[i] = float((bits >> (16 * i)) & 0xffffu);
}
inline long long taggedActor(const ServerUpdates::ParticlePacket &p)
{
    unsigned long long bits = 0;
    for (int i = 0; i < 4; ++i) {
        if (!(p.color[i] >= 0.f && p.color[i] <= 65535.f))
            return 0;
        bits |= static_cast<unsigned long long>(p.color[i]) << (16 * i);
    }
    return static_cast<long long>(bits);
}
enum Gesture { NoGesture, Puff, Claw, Tuck, SpinSilk, Lay, Roll, Fan, Discharge, HurlStone, SlimeDrop, Cry,
               Sow, Sprint, CastDown, Plant, Toss, Draw, Raise, Bristle, Burrow, Gulp, SpitGlob, Stab, Stamp,
               Breathe, Channel, Call, Scatter, Scoop, Rend, Vanish, Rush, Beat, SweepBody, DrainBody, LeapBody, SlimeLanding, JawSnap, TailLash, ShoulderDrive, Peck };
inline void bodyMotion(ServerUpdates *out, const Creature &c, Gesture gesture, int lead, float force = 1.f, int art = 0)
{
    if (!out) return;
    mark(out, BodyMotion, c.m_entityData.position, 1.f, float(int(gesture) + art * 64), float((std::max)(80, lead)),
         force, 1.f, 1.f, 1.f, 1.f);
    tagActor(out->particles.back(), c.m_id);
}
// The landing: the client bursts the shape open in its stuff. holdMs: how long what comes up stays up (roots that
// hold a victim, crystal that stands), 0 for the stuff's own moment.
inline void flash(ServerUpdates *out, int shape, const Pos &centre, float size, float heading, float extra, float r,
                  float g, float b, float clarity, int stuff = Earth, int holdMs = 0, int flags = 0)
{
    mark(out, shape, centre, size, 2.f + float(std::clamp(holdMs, 0, 6000)) * .001f, heading, extra, r, g, b, clarity,
         stuff, flags);
}
// Patch 701: a thing thrown, spat or shot, flown by the client from `from` to `to` in `ms` (an arc `arc` blocks high;
// 0 flies straight). It is one packet at the release, so the flight is as smooth as the frame rate (the player: "a lot of
// enemy attacks where they throw stuff aren't smooth animations. They're all choppy").
inline void hurl(ServerUpdates *out, int body, int stuff, const Pos &from, const Pos &to, int ms, float size, float arc,
                 float r, float g, float b)
{
    if (!out || ms <= 0 || !(size > 0.f))
        return;
    ServerUpdates::ParticlePacket p;
    p.type = MarkPacket;
    p.position = from;
    p.size = size;
    p.count = Throw | (stuff << 8) | (body << 16);
    p.spread = float(std::clamp(ms, 40, 4000));
    p.acceleration = plasma::Vector<3, float>(to - from);
    p.color = plasma::Vector<4, float>(r, g, b, std::clamp(arc, 0.f, 12.f));
    out->particles.push_back(p);
}
// Patch 701: a breath, a gust, a cry or a spray leaving the mouth at `from` across a wedge (half-angle `half` round
// `heading`, radians) and reaching `reach` blocks in `ms`. half >= 3.1 goes out all round.
inline void spray(ServerUpdates *out, int stuff, const Pos &from, float reach, float half, float heading, int ms, float r,
                  float g, float b)
{
    if (!out || !(reach > 0.f))
        return;
    ServerUpdates::ParticlePacket p;
    p.type = MarkPacket;
    p.position = from;
    p.size = reach;
    p.count = Spray | (stuff << 8);
    p.spread = float(std::clamp(ms, 60, 3000));
    p.acceleration = plasma::Vector<3, float>(0.f, heading, half);
    p.color = plasma::Vector<4, float>(r, g, b, 1.f);
    out->particles.push_back(p);
}
// 2.2.20: the host's "about to release" flash on a charging creature's body (client rimPulse). One a creature in
// 500 ms (several strikes of one move released together flash once). `clock` = World::getClock().
inline void flashBody(ServerUpdates *out, const Creature &c, int clock)
{
    if (!out || c.m_entityData.hp <= 0.f)
        return;
    static std::unordered_map<long long, int> last; // host thread
    auto it = last.find(c.m_id);
    if (it != last.end() && clock >= it->second && clock - it->second < 500)
        return;
    if (last.size() > 256)
        last.clear();
    last[c.m_id] = clock;
    mark(out, BodyFlash, c.m_entityData.position, 1.f, 0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 1.f);
    tagActor(out->particles.back(), c.m_id);
}

// ---- telegraphed strikes (host; FoeTelegraph.inl) -----------------------------------------------------------
// A boss's ground mechanic in one call: tell::strike draws the filling mark every 100 ms, flashes it and lands
// the blow at the end of the wind-up on every hostile inside the shape. Its owner ticks it (WorldUpdate) and a
// stun or death drops it.
enum Delivery { NoFlight, StraightShot, DescendingShot, GroundSpikes, FanShot,
                LobShot }; // patch 701: thrown from the hand in an arc to where it lands
struct Strike {
    bool markGround = false; // ground eruptions, falling hazards and remote areas without a readable body contact
    unsigned char flightModel = 0;
    Delivery flight = NoFlight; // where the substance comes from as the blow approaches
    int shape = Circle;     // Circle, Ring, Arc or Line
    Pos at{0, 0, 0};        // centre (Line: start), at the feet
    float size = 4.f;       // radius (Line: length)
    float extra = 0.f;      // Ring: inner radius; Arc: half-angle (radians); Line: half-width
    float heading = 0.f;    // Arc and Line: direction (radians, atan2(y, x))
    int windupMs = 900;     // before clarity (scaleTell) unless exact
    bool exact = false;
    float damage = 1.5f;    // x the owner's attackPower()
    int staggerMs = 600;
    float push = 10.f, lift = 6.f;
    bool groundOnly = true; // a jump clears it
    bool sight = false;     // a wall between the centre and the victim shelters it
    float r = 1.f, g = .32f, b = .14f;
    int sound = SoundSlamGround;
    float pitch = 1.f;
    // 2.2.19: what else the blow does (curated abilities, FoeArts.h), and how hard it lands.
    int ability = GroundBlow; // the blow's ability id (AbilityAmbush: Alpha's poison; foe::SpecialBlow: blockable)
    int effect = 0;           // StatusKind on whoever it catches (afflict), for effectMs
    int effectMs = 0;
    bool pull = false;        // the push draws victims toward the centre (Line: back along it)
    int linger = 0;           // a ground zone or prop left where it lands (FoeArts artsLinger): PropKind
    int lingerMs = 0;
    float lingerR = 0.f;
    int art = 0;              // the curated ability that laid it (0: none)
    float weight = -1.f;      // impact weight 0..1 (<0: from damage and size; 0: no impact)
    // Patch 701: what the blow is made of (the client stirs the ground, flies it and bursts it in that), what
    // flies there (tell::Body; 0: the flight's own default), and how long what bursts up stays up.
    // stuff NoStuff: a blow of the body itself (a claw, a tail, a shoulder): nothing comes out of the ground.
    int stuff = Earth;
    int body = 0;
    int holdMs = 0;
    bool surface = false; // it passes over the ground (a breath, a spray, a cry): nothing stands up where it lands
    // What comes out of the ground breaks it first, whoever sends it: for this long before it lands (0: a quarter
    // of a second for GroundSpikes, nothing otherwise). A big special's own window (markWindow) is separate.
    int stirMs = 0;
};
int strike(World &w, Creature &owner, const Strike &s, ServerUpdates *out);
void cancelStrikes(const Creature &owner);
// 2.2.19: a status on a creature (host). The traveler gets it on its own client (a Status packet at its feet:
// slowedTime, aim wobble, the dust veil); companions and townsfolk get the slow directly. Root = a stagger.
void afflict(World &w, Creature &victim, int status, int ms, ServerUpdates *out);
// 2.2.19 (FoeArts.inl, CombatBehavior.cpp): the curated abilities' props and zones of one owner (from native, once a
// tick) and what a strike leaves behind when it lands (Strike::linger).
void artsTick(World &w, Creature &c, int ms, ServerUpdates *out);
void artsLinger(World &w, Creature &owner, const Strike &s, ServerUpdates *out);

// ---- 2.2.19 area impact (the player: "those aoe attacks also feel like they have no impact whatsoever. There's no big
// effects, or visual to show that its an attack that does a lot of damage or not much") --------------------------
// weight 0..1: heavy (>= .55) shockwave rings rolling out, a debris burst, a cloud of dust, a deep thud and a short
// camera shake near it (client, FoeTelegraphFx.h); medium a ring and some debris; light (< .25) a small puff.
inline void impact(ServerUpdates *out, const Pos &at, float radius, float weight)
{
    if (!out || !(radius > 0.f) || !(weight > 0.f))
        return;
    weight = std::clamp(weight, 0.f, 1.f);
    radius = std::clamp(radius, .8f, 30.f);
    Pos low = at;
    low[2] += Fixed(.3f);
    if (weight >= .65f)
        mark(out, Impact, at, radius, 0.f, 0.f, weight, .86f, .8f, .68f, 1.f);
    // debris: earth-coloured chunks thrown up and out
    ServerUpdates::ParticlePacket debris;
    debris.type = ParticleLitCube;
    debris.position = low;
    debris.color = plasma::Vector<4, float>(.42f, .34f, .25f, 1.f);
    debris.count = 2 + int(7.f * weight);
    debris.size = .1f + .16f * weight;
    debris.spread = .4f + radius * (.15f + .25f * weight);
    debris.acceleration = plasma::Vector<3, float>(0.f, 0.f, 3.f + 8.f * weight);
    out->particles.push_back(debris);
    // dust: a pale cloud that hangs
    ServerUpdates::ParticlePacket dust = debris;
    dust.color = plasma::Vector<4, float>(.42f, .39f, .33f, .65f);
    dust.count = 1 + int(4.f * weight);
    dust.size = .10f + .12f * weight;
    dust.spread = .5f + radius * (.3f + .3f * weight);
    dust.acceleration = plasma::Vector<3, float>(0.f, 0.f, .8f + 1.2f * weight);
    out->particles.push_back(dust);
    ServerUpdates::SoundPacket thud;
    thud.position = plasma::Vector<3, float>(at);
    if (weight >= .55f) {
        thud.sound = SoundSlamGround;
        thud.pitch = .5f;
        thud.volume = 1.f;
        out->sounds.push_back(thud);
        thud.sound = SoundSmash1;
        thud.pitch = .55f;
        thud.volume = .75f;
        out->sounds.push_back(thud);
    } else if (weight >= .25f) {
        thud.sound = SoundSlamGround;
        thud.pitch = .8f;
        thud.volume = .65f;
        out->sounds.push_back(thud);
    } else {
        thud.sound = SoundPunch1;
        thud.pitch = .7f;
        thud.volume = .4f;
        out->sounds.push_back(thud);
    }
}
// The impact weight of a blow of `damage` x attack power over `radius` blocks.
inline float impactWeight(float damage, float radius)
{
    return std::clamp((damage - .3f) / 1.9f, 0.f, 1.f) * (.65f + .35f * std::clamp(radius / 7.f, 0.f, 1.f));
}
// A prop of a curated ability (host -> client, refreshed every ~100 ms while it stands).
// alpha 0 takes it away at once (it burst, popped or was smashed); the client keeps each one between refreshes and
// moves it smoothly to where the host last put it (FoeAttackFx.h notePatch).
inline void prop(ServerUpdates *out, int kind, const Pos &at, float size, float fill, float heading, float r, float g,
                 float b, float alpha, int stuff = NoStuff)
{
    mark(out, Prop, at, (std::max)(.1f, size), fill, heading, float(kind), r, g, b, alpha, stuff);
    if (out && alpha <= 0.f && !out->particles.empty())
        out->particles.back().color[3] = 0.f; // mark() holds a danger mark's clarity at .1 or more
}
// Patch 701: a cord between a caster and whoever it holds (a drain, a healing thread, a pull), refreshed every
// ~120 ms while it lasts. The client finds both bodies and draws the cord between them every frame.
inline void cord(ServerUpdates *out, const Creature &from, const Creature &to, int stuff, float r, float g, float b)
{
    if (!out)
        return;
    ServerUpdates::ParticlePacket p;
    p.type = MarkPacket;
    p.position = from.m_entityData.position;
    p.size = 1.f;
    p.count = Cord | (stuff << 8);
    const int packed = (int(std::clamp(r, 0.f, 1.f) * 255.f) << 16) | (int(std::clamp(g, 0.f, 1.f) * 255.f) << 8) |
                       int(std::clamp(b, 0.f, 1.f) * 255.f);
    p.spread = float(packed);
    p.acceleration = plasma::Vector<3, float>(to.m_entityData.position - from.m_entityData.position);
    tagActor(p, from.m_id);
    out->particles.push_back(p);
}
// What a creature's own stuff is, by its name (a mud wallower throws mud, a frost wraith frost); `fallback` when its
// name says nothing. Used for the blows whose substance is the body's own (FoeArts.inl, DungeonBossFight.inl).
inline int stuffByName(const char *name, int fallback)
{
    struct Word { const char *word; unsigned char stuff; };
    static constexpr Word words[] = {
        {"mud", Mud}, {"bog", Mud}, {"mire", Mud}, {"clay", Mud}, {"sludge", Mud}, {"silt", Mud}, {"wallow", Mud},
        {"magma", Fire}, {"lava", Fire}, {"cinder", Fire}, {"ember", Fire}, {"fire", Fire}, {"slag", Fire},
        {"flame", Fire}, {"hell", Fire}, {"ash", Fire}, {"char", Fire}, {"forge", Fire}, {"furnace", Fire},
        {"ice", Frost}, {"frost", Frost}, {"snow", Frost}, {"rime", Frost}, {"glacier", Frost}, {"hoar", Frost},
        {"river", Water}, {"pool", Water}, {"lake", Water}, {"brine", Water}, {"tide", Water}, {"pearl", Water},
        {"coral", Water}, {"drip", Water}, {"spring", Water}, {"reef", Water},
        {"web", Web}, {"silk", Web}, {"thread", Web}, {"spinner", Web}, {"weaver", Web},
        {"spore", Spore}, {"puff", Spore}, {"mycel", Spore}, {"fung", Spore}, {"gillcap", Spore}, {"mush", Spore},
        {"cap", Spore}, {"pollen", Spore}, {"mold", Spore},
        {"chalk", Dust}, {"sand", Dust}, {"dune", Dust}, {"dust", Dust}, {"moth", Dust},
        {"smoke", Smoke}, {"soot", Smoke}, {"ink", Ink},
        {"void", Shadow}, {"shadow", Shadow}, {"shade", Shadow}, {"grave", Shadow}, {"soul", Shadow}, {"gloam", Shadow},
        {"barrow", Shadow}, {"lich", Shadow}, {"wraith", Shadow}, {"crypt", Shadow}, {"dusk", Shadow},
        {"hex", Arcane}, {"rune", Arcane}, {"star", Arcane}, {"comet", Arcane}, {"meteor", Arcane}, {"prism", Arcane},
        {"mirror", Arcane}, {"glimmer", Arcane}, {"moon", Arcane},
        {"spark", Spark}, {"storm", Spark}, {"volt", Spark}, {"eel", Spark}, {"static", Spark}, {"thunder", Spark},
        {"gale", Wind}, {"wind", Wind}, {"gust", Wind},
        {"root", Thorn}, {"bramble", Thorn}, {"thorn", Thorn}, {"briar", Thorn}, {"vine", Thorn}, {"treant", Thorn},
        {"moss", Thorn}, {"bark", Thorn}, {"ent", Thorn}, {"nettle", Thorn},
        {"crystal", Crystal}, {"geode", Crystal}, {"quartz", Crystal}, {"amethyst", Crystal}, {"salt", Crystal},
        {"glass", Crystal}, {"calcite", Crystal}, {"gem", Crystal},
        {"resin", Slime}, {"sap", Slime}, {"amber", Slime}, {"wax", Slime}, {"slime", Slime}, {"ooze", Slime},
        {"acid", Slime}, {"toxic", Slime}, {"venom", Slime}, {"rot", Slime}, {"glow", Slime}, {"jelly", Slime},
        {"honey", Slime}, {"blood", Slime},
        {"bone", Bone}, {"fossil", Bone}, {"skull", Bone}, {"marrow", Bone}, {"rib", Bone},
        {"stone", Stone}, {"rock", Stone}, {"golem", Stone}, {"menhir", Stone}, {"granite", Stone}, {"iron", Stone},
        {"brass", Stone}, {"bronze", Stone}, {"gear", Stone}, {"cog", Stone}, {"clockwork", Stone}};
    if (!name)
        return fallback;
    char low[80]{}; // 63 letters and room for the longest word to be compared at the last of them
    for (int i = 0; i < 63 && name[i]; ++i)
        low[i] = char(name[i] >= 'A' && name[i] <= 'Z' ? name[i] + 32 : name[i]);
    // whole words first ("ent" must not match "sentinel"; "cap" not "captain")
    for (const auto &w : words) {
        const std::size_t n = std::char_traits<char>::length(w.word);
        for (const char *at = low; *at; ++at) {
            if ((at != low && at[-1] >= 'a' && at[-1] <= 'z') || std::char_traits<char>::compare(at, w.word, n) != 0)
                continue;
            if (n > 3 || !(at[n] >= 'a' && at[n] <= 'z'))
                return w.stuff;
        }
    }
    return fallback;
}
// The host's per-tick telegraph work for one creature (WorldUpdate, before its ability runs).
void native(World &w, Creature &c, int ms, ServerUpdates *out);

}
}
