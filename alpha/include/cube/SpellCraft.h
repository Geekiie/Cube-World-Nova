// 2.2.18 spell kinds (the player: "I did some mage gameplay and all of it feels pretty same same. Its the same
// tempo of throwing spells with the bangles. I don't like how it doesn't feel like they interact with the
// environment at all ... I think you should just make different magic blasts. The tornadoes are for
// staffs").
//
// A caster's step (CombatCombos.h spellStep) names a kind; the cast (WorldUpdate's spell case, on the
// caster's own client as in Alpha) shapes the magic projectile by it and tags it in
// BulletPacket::unused30 (Mark | jumps << 4 | kind), which travels with the packet, so every client
// flies, bursts and draws it alike. Untagged spells (enemies, skills, old builds) keep Alpha's flight and
// five-block burst. The impacts are drawn by NovaFx.inl from the same tag.
//   Bolt      bangles' rapid bolt and the quick wand bolt: fast, small, a three-block splash
//   Burst     bangles' charged burst: a big bolt, a 5.5-block burst
//   Pellet    one of the bangles' spread of three: hits what it touches, no burst, fizzles after 30 blocks
//   Ring      bangles' ring blast: goes off at once around the caster (5.5 blocks), throws foes away
//   Precise   the wand's precise bolt: fastest, a tight 2.5-block burst
//   Chain     the wand's chain bolt: on a direct hit it arcs on to the nearest other foe (two jumps)
//   Orb       the staff's heavy orb: slow (20 b/s), big, a 6.5-block burst
//   Eruption  the staff's area spell: lobbed, it falls and bursts over 7.5 blocks
//   Jump      a chain's arc from one foe to the next (70% each time)
// 2.2.19 (the player: "lets just keep those attacks vanilla"): the bangles' spread (Pellet) and short beam are no
// longer cast (the kinds stay readable for old projectiles in flight). New for the earth and electric arts
// (ElementArts.h):
//   Spike     an earth spike bursting from the ground where it was placed, after jumps x 70 ms
//   Strike    a bolt of lightning (or a rock) falling from the sky, bursting where it lands
//   Ball      ball lightning: slow, zaps every foe within four blocks each quarter second as it flies
// The element (BulletPacket element, MageSchools.h) shapes a tagged spell too: earth flies a little slower
// and bigger and throws harder (and staggers: stagger()), electric flies faster and now and then arcs on to
// a second foe from a direct hit (arcOn). Water's heals are scaled by mend() (the player: "Make the healing for the
// water mage less strong starting out. It heals way too well. It should be pretty bad and basic at first").
#pragma once
#include "cube/BulletPacket.h"
#include "cube/CombatCombos.h"
#include "cube/Creature.h"
#include "cube/ItemIds.h"
#include "cube/SkillTreeFx.h"
#include "plasma/Vector.h"
#include <algorithm>
#include <list>
#include <cmath>

namespace cube {
namespace spellcraft {

constexpr int Mark = 0x4E535000, MarkMask = 0x7FFFF000; // "NSP" in unused30 of a magic projectile
constexpr float BeamReach = 14.f;    // the bangles' short beam (AbilityFireBeam held in bracelets)
constexpr float ChainReach = 9.f;    // how far a chain looks for its next foe
constexpr float ChainFalloff = 0.7f; // each jump's share of the last

inline int kindOf(const BulletPacket &p)
{
    return p.projectileType == ProjectileMagic && (p.unused30 & MarkMask) == Mark ? (p.unused30 & 15) : 0;
}
inline int jumpsOf(const BulletPacket &p) { return (p.unused30 >> 4) & 15; }
inline void tag(BulletPacket &p, int kind, int jumps = 0) { p.unused30 = Mark | ((jumps & 15) << 4) | (kind & 15); }

// Jump packets have two spare words. Keep the material word in a private range
// so a creature ID can never be mistaken for the colour of an enemy's bolt.
inline bool arcSource(const BulletPacket &p,long long id) {
    if(kindOf(p)!=combo::SpellJump)return false;
    const auto bits=static_cast<unsigned long long>(id);
    if((unsigned(p.unused38)&0xf0000000u)==0x10000000u)
        return unsigned(p.unused34)==unsigned(bits) &&
               (unsigned(p.unused38)&0x0fffffffu)==unsigned((bits>>32)&0x0fffffffu) &&
               ((unsigned(p.unused30)>>8)&15u)==unsigned(bits>>60);
    return p.unused34!=0 && unsigned(p.unused34)==unsigned(bits&0x7fffffffu);
}
inline void rememberArcSource(BulletPacket &p,long long id) {
    const auto bits=static_cast<unsigned long long>(id);
    p.unused34=int(unsigned(bits));
    p.unused38=int(0x10000000u|unsigned((bits>>32)&0x0fffffffu));
    p.unused30|=int((bits>>60)<<8);
}

// A seeking missile uses the same two words and high nibble for the destination.
inline long long destination(const BulletPacket &p) {
    return static_cast<long long>(static_cast<unsigned long long>(unsigned(p.unused34)) |
           (static_cast<unsigned long long>(unsigned(p.unused38)&0x0fffffffu)<<32) |
           (static_cast<unsigned long long>((unsigned(p.unused30)>>8)&15u)<<60));
}

// An orbiting Arcane missile has its own caster as the destination.
// Arcane bypasses ordinary projectile slow effects, so its spare slow
// word can pair that orbit with its release without changing the wire.
constexpr int OrbitMs=4000;
inline bool orbiting(const BulletPacket &p) {
    return kindOf(p)==combo::SpellArcane && p.slowedTime>0 && destination(p)==p.ownerId;
}
inline float orbitFade(const BulletPacket &p) {
    return orbiting(p)?std::clamp((float(OrbitMs)-float(p.currentTime))/320.f,0.f,1.f):1.f;
}
inline void receiveMissile(std::list<BulletPacket> &shots,const BulletPacket &p) {
    if(p.slowedTime>0) {
        for(auto &shot:shots) {
            if(shot.ownerId!=p.ownerId || shot.slowedTime!=p.slowedTime || kindOf(shot)!=combo::SpellArcane)continue;
            // Only the caster chooses a target. Replace the waiting visual
            // in-place, ignoring duplicate or delayed copies of the orbit.
            if(orbiting(shot) && !orbiting(p))shot=p;
            return;
        }
    }
    shots.push_back(p);
}

// speed (blocks/s; 0 stays put), the hit box (sizeInBlocks) and drawn size, the burst's reach in
// blocks (0: none), the fuse (ms: it goes off or fizzles then; 0: never), the lob (upward speed added; it
// then falls), whether it is powered (it bursts on touching a foe, with no direct hit first).
struct Shape {
    float speed, size, visual, burst;
    int fuse;
    float lob;
    bool powered;
};
inline const Shape &shape(int kind)
{
    static const Shape table[] = {
        //  speed   size  visual burst  fuse  lob  powered
        {0.f, 0.f, 0.f, 5.0f, 0, 0.f, false},    // untagged: Alpha
        {90.f, .45f, .55f, 3.0f, 0, 0.f, false}, // Bolt
        {55.f, .9f, 1.6f, 5.5f, 0, 0.f, true},   // Burst
        {75.f, .35f, .45f, 0.f, 420, 0.f, false},// Pellet
        {0.f, .5f, 0.f, 5.5f, 1, 0.f, true},     // Ring
        {95.f, .4f, .6f, 2.5f, 0, 0.f, false},   // Precise
        {80.f, .45f, .6f, 2.0f, 0, 0.f, false},  // Chain
        {20.f, 1.1f, 2.4f, 6.5f, 0, 0.f, true},  // Orb
        {26.f, .9f, 1.9f, 7.5f, 0, 9.f, true},   // Eruption
        {60.f, .4f, .5f, 1.5f, 600, 0.f, false}, // Jump
        {0.f, .6f, 1.2f, 2.6f, 1, 0.f, true},    // Spike (fuse: 1 + jumps x 70 ms, see fuseOf)
        {110.f, .7f, 1.4f, 3.2f, 0, 0.f, true},  // Strike
        {14.f, .9f, 1.8f, 4.0f, 2600, 0.f, true},// Ball
        {29.f, .30f, .68f, 0.f, 1300, 0.f, false},// Arcane
    };
    static_assert(sizeof(table) / sizeof(table[0]) == combo::SpellKindLast + 1, "one shape per kind");
    return table[kind < 0 || kind > combo::SpellKindLast ? 0 : kind];
}
inline float seekerScore(const plasma::Vector<3,float> &gap,const plasma::Vector<3,float> &aim,float reach) {
    const float distance=gap.length();
    const float flat=std::sqrt(gap[0]*gap[0]+gap[1]*gap[1]);
    const float alignment=flat>.01f?(gap[0]*aim[0]+gap[1]*aim[1])/flat:0.f;
    return distance-reach*.8f*alignment;
}
// Fixed-space subtraction before conversion keeps distant volleys precise.
// Truncate at the near surface on long frames, never sail past a moving foe.
inline bool seekerStep(BulletPacket &p,const plasma::Vector<3,Fixed> &to,float radius,int ms) {
    using F=plasma::Vector<3,float>;
    const F gap(to-p.position);
    const float distance=gap.length();
    if(distance<=radius)return true;
    const float speed=shape(combo::SpellArcane).speed;
    p.velocity=gap*(speed/distance);
    const float travel=speed*.001f*(std::max)(0,ms);
    p.position+=plasma::Vector<3,Fixed>(gap*((std::min)(travel,distance-radius)/distance));
    return distance<=radius+travel;
}
inline float burstRadius(const BulletPacket &p) { return shape(kindOf(p)).burst; }
// The fuse of this projectile (a spike waits its turn in the line: jumps x 70 ms).
inline int fuseOf(const BulletPacket &p)
{
    const int kind = kindOf(p);
    if (kind == combo::SpellSpike)
        return 1 + 70 * jumpsOf(p);
    return kind ? shape(kind).fuse : 0;
}
// It goes off (or fizzles) where it is this update.
inline bool fused(const BulletPacket &p)
{
    const int fuse = fuseOf(p);
    return fuse > 0 && p.currentTime >= fuse;
}
// A lobbed spell falls (the projectile loop gives magic no gravity otherwise).
inline bool falls(const BulletPacket &p) { return kindOf(p) == combo::SpellEruption; }
// A blast throws the foes in its burst away from where it went off.
inline bool blast(const BulletPacket &p)
{
    const int kind = kindOf(p);
    return kind == combo::SpellRing || kind == combo::SpellBurst || kind == combo::SpellOrb ||
           kind == combo::SpellEruption || kind == combo::SpellSpike || kind == combo::SpellStrike ||
           kind == combo::SpellBall;
}
// 2.2.19: an earth spell's stagger (the stun chance its hit carries; attackCreature's stunChance); an
// electric blast or sky strike stuns too (Thunderclap, Storm Call).
inline float stagger(const BulletPacket &p)
{
    if (p.projectileType == ProjectileMagic && p.element == ElementElectric)
        return kindOf(p) == combo::SpellRing ? .30f : kindOf(p) == combo::SpellStrike ? .25f : 0.f;
    if (p.projectileType != ProjectileMagic || p.element != ElementEarth)
        return 0.f;
    switch (kindOf(p)) {
    case combo::SpellBolt: return .08f;
    case combo::SpellPrecise: return .15f;
    case combo::SpellSpike: return .40f;
    case combo::SpellStrike: return .30f;
    case combo::SpellBurst: case combo::SpellOrb: case combo::SpellEruption: case combo::SpellRing: return .35f;
    default: return .10f;
    }
}
// 2.2.19: a water mage's healing, scaled by the skill book's heal power (FxHealPower): 30% of Alpha's for a
// new water mage, Alpha's whole at +1.4 (the Water tree's heal nodes). Everyone else (enemies, old builds'
// remote players on the host, Alpha's other healers) heals as Alpha.
inline float mend(const Creature *owner)
{
    if (!owner || owner->m_entityData.hostilityType != HostilityPlayer || !owner->m_playerData)
        return 1.f;
    const float power = (std::max)(0.f, skill_tree::fx(*owner, skill_tree::FxHealPower));
    return (std::min)(1.f, .30f + .5f * power);
}
// Whether a water spell of this kind becomes Alpha's lingering healing cloud where it ends: the light bolts
// of the bars (each cast a cloud, so a quick bar healed in a carpet) only splash.
inline bool clouds(const BulletPacket &p)
{
    const int kind = kindOf(p);
    return kind != combo::SpellBolt && kind != combo::SpellPellet && kind != combo::SpellJump &&
           kind != combo::SpellChain && kind != combo::SpellPrecise;
}

// The bangles' short beam (2.2.18). 2.2.19: gone (the player: "lets just keep those attacks vanilla"); a ray keeps
// Alpha's reach.
inline bool shortBeam(const Creature &) { return false; }

// The kind the caster's step in progress casts (0 for anyone else, or a skill).
inline int castKind(const Creature &caster)
{
    const auto &e = caster.m_entityData;
    const combo::State &s = caster.m_combo;
    if (e.hostilityType != HostilityPlayer || !s.spellKind || s.spellAbility != e.currentAbility)
        return 0;
    return s.spellKind;
}

// Shapes a magic projectile as it is cast (after Alpha has built it: aim, charge, damage and element).
// extra receives the spread's two outer pellets; the count is returned.
inline int shapeCast(const Creature &caster, BulletPacket &spell, BulletPacket extra[2])
{
    const int kind = castKind(caster);
    if (!kind || spell.projectileType != ProjectileMagic)
        return 0;
    const Shape &k = shape(kind);
    plasma::Vector<3, float> aim = spell.velocity;
    const float length = aim.length();
    if (length > 0.0001f)
        aim *= 1.f / length;
    // The charge widened Alpha's bolt (size .5 + 4 x charge, drawn .5 + charge): kept on top of the kind's.
    const float widen = (std::max)(0.f, spell.sizeInBlocks - 0.5f);
    spell.sizeInBlocks = k.size + widen;
    spell.visualSize = (std::max)(0.3f, k.visual + widen * 0.25f);
    spell.velocity = aim * k.speed;
    spell.velocity[2] += k.lob;
    if (k.powered)
        spell.powered = 1;
    switch (kind) {
    case combo::SpellRing: spell.knockback = (std::max)(spell.knockback, 1.4f); break;
    case combo::SpellBurst: case combo::SpellOrb: case combo::SpellEruption:
        spell.knockback = (std::max)(spell.knockback, 0.6f);
        break;
    default: break;
    }
    // 2.2.19: the school's flight: earth a little slower, bigger and heavier; electric quicker, its chain
    // leaping on once more.
    int jumps = kind == combo::SpellChain ? 2 : 0;
    if (spell.element == ElementEarth) {
        spell.velocity *= .82f;
        spell.sizeInBlocks *= 1.15f;
        spell.visualSize *= 1.2f;
        spell.knockback += .35f;
    } else if (spell.element == ElementElectric) {
        spell.velocity *= 1.25f;
        if (kind == combo::SpellChain)
            jumps = 3;
    }
    tag(spell, kind, jumps);
    if (kind != combo::SpellPellet)
        return 0;
    // The spread: two more pellets 11 degrees to either side.
    int n = 0;
    for (float turn : {-11.f, 11.f}) {
        BulletPacket p = spell;
        const float r = turn * 0.017453292f, cr = cosf(r), sr = sinf(r);
        p.velocity = plasma::Vector<3, float>(spell.velocity[0] * cr - spell.velocity[1] * sr,
                                              spell.velocity[0] * sr + spell.velocity[1] * cr, spell.velocity[2]);
        extra[n++] = p;
    }
    return n;
}

// A chain's next arc, from the foe it just struck (World: m_creatures and isHostile). The arc starts just
// past the struck foe toward the next one; it skips the one struck before (unused34 holds the low word
// of its id). Returns false when there is no jump left or no foe in reach.
template <class WorldT>
bool chainOn(WorldT &world, const BulletPacket &shot, const Creature &struck, Creature *attacker, BulletPacket &out)
{
    const int kind = kindOf(shot);
    if ((kind != combo::SpellChain && kind != combo::SpellJump) || jumpsOf(shot) <= 0 || !attacker)
        return false;
    Creature *best = nullptr;
    float bestDistance = ChainReach * ChainReach;
    for (auto &entry : world.m_creatures) {
        Creature *other = entry.second;
        if (!other || other == &struck || other == attacker || !(other->m_entityData.hp > 0.f) ||
            other->m_id == attacker->m_petId || arcSource(shot,other->m_id) ||
            !world.isHostile(attacker, other))
            continue;
        const float d = plasma::Vector<3, float>(other->m_entityData.position - struck.m_entityData.position).squaredLength();
        if (d>.000001f && d<bestDistance &&
            world.interactionLine(struck.m_entityData.position,other->m_entityData.position,ChainReach)) {
            bestDistance = d;
            best = other;
        }
    }
    if (!best)
        return false;
    plasma::Vector<3, float> to(best->m_entityData.position - struck.m_entityData.position);
    const float length = to.length();
    if (length < 0.001f)
        return false;
    to *= 1.f / length;
    out = shot;
    out.currentTime = 0;
    out.position = struck.m_entityData.position +
                   plasma::Vector<3, Fixed>(to * (std::min)(.22f,length*.4f));
    out.velocity = to * shape(combo::SpellJump).speed;
    out.damage = shot.damage * ChainFalloff;
    out.sizeInBlocks = shape(combo::SpellJump).size;
    out.visualSize = shape(combo::SpellJump).visual;
    out.powered = 0;
    tag(out, combo::SpellJump, jumpsOf(shot) - 1);
    rememberArcSource(out,struck.m_id);
    return true;
}

// 2.2.19: an electric spell's arc from the foe it struck to the nearest other (chainOn's reach and search),
// one jump at `share` of its damage; the caller rolls the chance.
template <class WorldT>
bool arcOn(WorldT &world, const BulletPacket &shot, const Creature &struck, Creature *attacker, BulletPacket &out,
           float share)
{
    if (shot.projectileType != ProjectileMagic || shot.element != ElementElectric)
        return false;
    BulletPacket seed = shot;
    tag(seed, combo::SpellJump, 1);
    seed.unused34=0;seed.unused38=0;
    seed.damage = shot.damage * share / ChainFalloff;
    return chainOn(world, seed, struck, attacker, out);
}
// The chance an electric spell's direct hit arcs on (a light bolt now and then, a heavy one surely).
inline float arcChance(const BulletPacket &p)
{
    switch (kindOf(p)) {
    case combo::SpellChain: case combo::SpellJump: return 0.f; // they chain already
    case combo::SpellBolt: return .25f;
    case combo::SpellPrecise: return .45f;
    case 0: return .15f;
    default: return .6f;
    }
}
}
}
