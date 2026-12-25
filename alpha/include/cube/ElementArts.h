// 2.2.19 the earth and electric mages' class abilities (the player: "Add an earth mage type and an electric mage
// type"). Alpha's mage schools have their own art (Fire Explosion, Healing Stream); the two new schools have
// six each, learned in their skill trees (SkillTree.h, TreeSpecC / TreeSpecD) and put on the ability keys
// like any learned active. Ability ids 3200-3239: on the hotbar only, never in currentAbility (no wire or
// animation impact), clear of the skill book's techniques (3000-3199).
//
// Each art casts tagged magic projectiles (SpellCraft.h kinds: the boulder is an Eruption, the spikes Spike,
// the rockfall and storm Strike, the ball Ball...), so every peer flies, bursts and draws them alike and the
// caster's client judges the damage as for any spell; buffs go through World::applyBuff (Granite Skin is
// Alpha's mana shield, Overcharge Alpha's Instant Fire); the static field ticks on its caster's client.
//
// The owner calls use() from the ability key (GameController's bar loop), tick() every frame.
#pragma once
#include "cube/BulletPacket.h"
#include "cube/CombatCombos.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/HitPacket.h"
#include "cube/ParticleIds.h"
#include "cube/ServerUpdates.h"
#include "cube/SkillTreeFx.h"
#include "cube/AttackMotion.h"
#include "cube/SpellCraft.h"
#include "cube/SpellGround.h"
#include "cube/SpellSounds.h"
#include "cube/Zone.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <utility>
#include <vector>

namespace cube {
namespace element_arts {

struct Info {
    int id;
    int spec;        // the mage specialization whose tree holds it
    int cooldownMs;  // before the skill book's recovery
    float mana;      // share of the mana bar
    wchar_t glyph;   // a letter for a procedural icon
    const wchar_t *name, *text;
};
inline const Info *info(int id)
{
    static const Info arts[] = {
        {BoulderToss, SpecializationEarth, 9000, .18f, L'B', L"Boulder Toss",
         L"Heave a boulder that crashes down and bursts across 6.5 blocks, staggering what it hits."},
        {Tremor, SpecializationEarth, 12000, .20f, L'T', L"Tremor",
         L"The ground heaves around you: foes within 5.5 blocks are thrown, staggered and slowed."},
        {StoneSpikes, SpecializationEarth, 10000, .20f, L'S', L"Stone Spikes",
         L"Five stone spikes burst from the ground one after another in a line ahead of you."},
        {GraniteSkin, SpecializationEarth, 30000, .15f, L'G', L"Granite Skin",
         L"Stone closes over your skin for 8 seconds, absorbing damage worth 30% of your health."},
        {Rockfall, SpecializationEarth, 16000, .25f, L'R', L"Rockfall",
         L"Rocks crash down from above on up to five foes within 16 blocks."},
        {FaultLine, SpecializationEarth, 18000, .25f, L'F', L"Fault Line",
         L"A crack runs out along the ground toward your aim, splitting it open under every foe in its path."},
        {ChainLightning, SpecializationElectric, 7000, .15f, L'C', L"Chain Lightning",
         L"A bolt of lightning that leaps on to four more foes."},
        {Thunderclap, SpecializationElectric, 12000, .20f, L'T', L"Thunderclap",
         L"A clap of thunder around you: foes within 5.5 blocks are blasted away and often stunned."},
        {StormCall, SpecializationElectric, 16000, .25f, L'S', L"Storm Call",
         L"Lightning strikes down on up to five foes within 16 blocks."},
        {Overcharge, SpecializationElectric, 30000, .10f, L'O', L"Overcharge",
         L"For 6 seconds your spells leave your hands with no windup."},
        {BallLightning, SpecializationElectric, 14000, .22f, L'B', L"Ball Lightning",
         L"A slow ball of lightning that zaps every foe within 4 blocks as it drifts, then bursts."},
        {StaticField, SpecializationElectric, 20000, .25f, L'F', L"Static Field",
         L"A crackling field around you shocks every foe within 5.5 blocks twice a second for 4 seconds."},
    };
    for (const Info &a : arts)
        if (a.id == id)
            return &a;
    return nullptr;
}
inline bool isArt(int id) { return id >= First && id <= Last && info(id) != nullptr; }
inline int elementOf(int id)
{
    const Info *a = info(id);
    return a && a->spec == SpecializationElectric ? ElementElectric : ElementEarth;
}
// The recovery and the cost, with the skill book's quicker recovery and cheaper spells (FxCooldown, FxManaCost).
inline int cooldownMs(const Creature &c, int id)
{
    const Info *a = info(id);
    if (!a) return 0;
    const float quicker = (std::min)(.5f, (std::max)(0.f, skill_tree::fx(c, skill_tree::FxCooldown)));
    return int(float(a->cooldownMs) * (1.f - quicker));
}
inline float mana(const Creature &c, int id)
{
    const Info *a = info(id);
    if (!a) return 0.f;
    const float cheaper = (std::min)(.5f, (std::max)(0.f, skill_tree::fx(c, skill_tree::FxManaCost)));
    return a->mana * (1.f - cheaper);
}

// ---- the casting ------------------------------------------------------------------------------------
namespace detail {
inline float roll()
{
    static unsigned s = 0x6d2b79f5u;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return float(s >> 8) * (1.f / 16777216.f);
}
inline plasma::Vector<3, float> aimOf(const Creature &c)
{
    plasma::Vector<3, float> aim = c.m_entityData.attackRotation;
    if (aim.squaredLength() < .0001f) {
        const float yaw = c.m_entityData.rotation[2] * 0.017453292f;
        aim = plasma::Vector<3, float>(-std::sin(yaw), std::cos(yaw), 0.f);
    }
    return aim.normalized();
}
// A tagged magic projectile of this art's element.
inline BulletPacket spell(Creature &c, int element, int kind, float factor, int jumps = 0)
{
    BulletPacket p;
    p.ownerId = c.m_id;
    p.home = c.m_entityData.spawnSlot;
    p.position = c.m_entityData.position;
    p.velocity = plasma::Vector<3,float>(0.f,0.f,0.f);
    p.projectileType = ProjectileMagic;
    p.element = (unsigned char)element;
    const spellcraft::Shape &k = spellcraft::shape(kind);
    p.sizeInBlocks = k.size;
    p.visualSize = (std::max)(.3f, k.visual);
    p.powered = k.powered ? 1 : 0;
    p.knockback = 1.f;
    p.currentTime = 0;
    p.damage = c.spellPower() * factor * (1.25f - roll() * .5f);
    spellcraft::tag(p, kind, jumps);
    return p;
}
template <class WorldT> void fire(WorldT &w, ServerUpdates &out, const BulletPacket &p)
{
    w.m_projectiles.push_back(p);
    out.projectiles.push_back(p);
}
inline void cue(ServerUpdates &out, const plasma::Vector<3, Fixed> &at, int sound, float pitch = 1.f, float volume = 1.f)
{
    if (!sound) return;
    ServerUpdates::SoundPacket s;
    s.position = at;
    s.sound = sound;
    s.pitch = pitch;
    s.volume = volume;
    out.sounds.push_back(s);
}
inline void motes(ServerUpdates &out, const plasma::Vector<3, Fixed> &at, int element, int count, float spread)
{
    ServerUpdates::ParticlePacket p;
    p.position = at;
    const bool spark = element == ElementElectric;
    p.color = spark ? plasma::Vector<4, float>(.75f, .85f, 1.f, 1.f) : plasma::Vector<4, float>(.55f, .43f, .28f, 1.f);
    p.size = spark ? .10f : .16f;
    p.count = count;
    p.type = spark ? ParticleGlow : ParticleLitCube; // a self-lit spark; a lit grain of stone
    p.spread = spread;
    p.acceleration = plasma::Vector<3, float>(0.f, 0.f, spark ? 1.f : -8.f);
    out.particles.push_back(p);
}
// Up to `most` hostile foes within `reach` of the caster, nearest first.
template <class WorldT> std::vector<Creature *> foes(WorldT &w, Creature &c, float reach, int most)
{
    std::vector<std::pair<float, Creature *>> found;
    for (auto &entry : w.m_creatures) {
        Creature *foe = entry.second;
        if (!foe || foe == &c || !(foe->m_entityData.hp > 0.f) || !w.isHostile(&c, foe) ||
            foe->m_id == c.m_petId || foe->m_entityData.hostilityType == HostilityAttackableObject)
            continue;
        const float d = plasma::Vector<3, float>(foe->m_entityData.position - c.m_entityData.position).squaredLength();
        if (d > reach * reach || !w.inRange(c.sightPosition(), foe->sightPosition(), true, reach))
            continue;
        found.push_back({d, foe});
    }
    std::sort(found.begin(), found.end(), [](const std::pair<float, Creature *> &a, const std::pair<float, Creature *> &b) {
        return a.first < b.first;
    });
    std::vector<Creature *> list;
    for (int i = 0; i < (int)found.size() && i < most; ++i)
        list.push_back(found[i].second);
    return list;
}
// Light the actual short connection to the nearest body using the normal glow cubes.
inline void sparkPath(ServerUpdates &out,const Creature &caster,const Creature &struck) {
    const auto &from=caster.m_entityData.position;
    const auto delta=struck.m_entityData.position-from;
    for(int i=1;i<=3;++i) {
        auto at=from+delta*Fixed(.25f*i);
        at[2]+=Fixed(i==2?.13f:.03f);
        motes(out,at,ElementElectric,1,.07f);
    }
}
}

// Casts an art for its owner (power: 1 + 0.2 a rank past the first). False when it cannot start.
// A local cast pays once. Recheck ground and aim at release so an interrupted
// cast cannot leave a projectile in flight or fire through a new obstruction.
struct PendingArt {
    const Creature *owner=nullptr;
    int id=0;
    float power=0;
};
inline PendingArt &pendingArt(){static PendingArt pending;return pending;}
template <class WorldT>
bool use(WorldT &w, Creature &c, int id, float power, ServerUpdates &out,bool releasing=false)
{
    const Info *a = info(id);
    auto &e = c.m_entityData;
    if (!a || !(e.hp > 0.f) || e.stunTime > 0)
        return false;
    auto cd = c.m_skillCooldowns.find(id);
    if (!releasing && cd != c.m_skillCooldowns.end() && cd->second > 0)
        return false;
    const float cost = mana(c, id);
    if (!releasing && e.mp + .0001f < cost)
        return false;
    using namespace detail;
    const int element = elementOf(id);
    const plasma::Vector<3, float> aim = aimOf(c);
    plasma::Vector<3, float> flat(aim[0], aim[1], 0.f);
    if (flat.squaredLength() < .0001f) flat = plasma::Vector<3, float>(0.f, 1.f, 0.f);
    flat.normalize();
    const plasma::Vector<3, Fixed> at = e.position;
    spell_ground::Point ground;
    std::vector<spell_ground::Point> sites;
    if(id==Tremor || id==StoneSpikes || id==FaultLine) {
        if(!spell_ground::footing(w,c,ground))return false;
        if(id!=Tremor) {
            const bool fault=id==FaultLine;
            sites=spell_ground::fissure(w,ground,flat,1.6f,fault?1.6f:2.2f,fault?9:5);
            // Patch 700 (the player: "half the time it doesn't come out"): a wall or a drop right ahead used
            // to refuse the cast without a word. The line now starts closer in, and with no room at all
            // the first spike bursts at the caster's own feet.
            if(sites.empty())sites=spell_ground::fissure(w,ground,flat,.8f,fault?1.6f:2.2f,fault?9:5);
            if(sites.empty())sites.push_back(ground);
        }
    }
    if(id==Rockfall || id==StormCall) {
        const float rise=id==Rockfall?10.f:12.f;
        for(auto *target:foes(w,c,16.f,5)) {
            spell_ground::Point start;
            if(spell_ground::overhead(w,target->m_entityData.position,rise,start))sites.push_back(start);
        }
        if(sites.empty() && spell_ground::footing(w,c,ground)) {
            const auto path=spell_ground::fissure(w,ground,flat,1.f,1.f,7);
            spell_ground::Point start;
            if(!path.empty() && spell_ground::overhead(w,path.back(),rise,start))sites.push_back(start);
        }
        if(sites.empty())return false;
    }
    if(!releasing) {
        e.mp = (std::max)(0.f, e.mp - cost);
        c.m_skillCooldowns[id] = cooldownMs(c, id);
        power = (std::max)(1.f, power);
        // Patch 730 (the player: "make sure every single ability in the skill tree actually has an animation tied to it"):
        // each art is cast with a pose of the caster's (the skill book's pose, drawn as a technique's is).
        if (auto *book = skill_tree::bookOf(c)) {
            const auto motion = attack_motion::profile(id);
            book->poseAnimation = motion ? id : id == GraniteSkin ? AnimationBulwark : AnimationCastSpell;
            book->poseMs = 0;
            book->poseLength = motion ? motion.length : id == GraniteSkin ? 700 : 650;
            if (motion && id!=Overcharge) {
                // Lift fragments from the ground. Sparks jump from the casting hand.
                const auto origin = element == ElementEarth ? at : c.sightPosition();
                motes(out, origin, element, 7, .55f);
                motes(out, origin + plasma::Vector<3,Fixed>(aim * .78f), element, 4, .28f);
                if(!c.findBuff(BuffInstantFire)){
                    pendingArt()={&c,id,power};
                    return true;
                }
                book->poseMs=motion.release;
            }
        }
    }
    cue(out, at, spellsound::castOf(element), .95f + roll() * .1f);
    switch (id) {
    case BoulderToss: {
        BulletPacket p = spell(c, element, combo::SpellEruption, 2.4f * power);
        p.position = c.sightPosition();
        p.velocity = aim * 24.f;
        p.velocity[2] += 9.f;
        p.sizeInBlocks = 1.2f;
        p.visualSize = 2.8f;
        p.knockback = 1.7f;
        fire(w, out, p);
        break;
    }
    case Tremor: {
        BulletPacket p = spell(c, element, combo::SpellRing, 1.6f * power);
        p.position=ground;
        p.knockback = 1.3f;
        p.slowedTime = int(2000.f * power);
        fire(w, out, p);
        cue(out, at, spellsound::EarthRumble);
        motes(out, ground, element, 40, 6.f);
        break;
    }
    case StoneSpikes:
    case FaultLine: {
        const bool fault = id == FaultLine;
        for(int k=0;k<int(sites.size());++k) {
            const auto &spot=sites[k];
            BulletPacket p = spell(c, element, combo::SpellSpike, (fault ? .85f : 1.05f) * power, (std::min)(15, fault ? k * 1 + 1 : k * 2));
            p.position = spot;
            p.velocity = plasma::Vector<3, float>(0.f, 0.f, 0.f);
            // Render the split as lower outcrops along a crack. Only the visual
            // diameter distinguishes them on the wire. Contact sizes stay native.
            if(fault) p.visualSize=.78f;
            p.knockback = fault ? .8f : 1.1f;
            fire(w, out, p);
        }
        break;
    }
    case GraniteSkin: {
        Creature::Buff buff;
        buff.type = BuffManashield;
        buff.visualId = GraniteSkin;
        buff.timeRemaining = 8000;
        buff.sourceId = c.m_id;
        buff.strength = c.maxHP() * .30f * power;
        w.applyBuff(&c, buff, &out);
        cue(out, at, spellsound::EarthCrunch, .72f, .74f);
        motes(out, at, element, 30, 1.4f);
        break;
    }
    case Rockfall:
    case StormCall: {
        const bool storm = id == StormCall;
        int n = 0;
        for(const auto &start:sites) {
            BulletPacket p = spell(c, element, combo::SpellStrike, (storm ? 1.4f : 1.5f) * power);
            p.position=start;
            p.velocity = plasma::Vector<3, float>(0.f, 0.f, storm ? -140.f : -90.f);
            p.currentTime = -120 * n; // one after another (a negative age waits; it moves on currentTime >= 0)
            p.knockback = storm ? .8f : 1.4f;
            if (!storm) p.visualSize = 2.2f;
            fire(w, out, p);
            ++n;
        }
        break;
    }
    case ChainLightning: {
        BulletPacket p = spell(c, element, combo::SpellChain, 1.3f * power, 4);
        p.position = c.sightPosition();
        p.velocity = aim * 100.f;
        p.powered = 0; // a direct hit, then the leaps
        fire(w, out, p);
        break;
    }
    case Thunderclap: {
        BulletPacket p = spell(c, element, combo::SpellRing, 1.5f * power);
        p.knockback = 1.5f;
        fire(w, out, p);
        cue(out, at, spellsound::ElectricThunder);
        break;
    }
    case Overcharge: {
        Creature::Buff buff;
        buff.type = BuffInstantFire;
        buff.visualId = Overcharge;
        buff.timeRemaining = int(6000.f * (1.f + .15f * (power - 1.f) * 5.f));
        buff.sourceId = c.m_id;
        buff.strength = 1.f;
        w.applyBuff(&c, buff, &out);
        // The electrical cast already supplies the contact snap.
        motes(out, at, element, 30, 1.2f);
        break;
    }
    case BallLightning: {
        BulletPacket p = spell(c, element, combo::SpellBall, 1.0f * power);
        p.position = c.sightPosition();
        p.velocity = aim * spellcraft::shape(combo::SpellBall).speed;
        fire(w, out, p);
        break;
    }
    case StaticField: {
        w.m_staticField={&c,c.m_id,c.m_legacySeal,0,0,power};
        break;
    }
    default:
        break;
    }
    return true;
}

// Every frame on the owner's process: the static field's shocks.
template <class WorldT>
void tick(WorldT &w, Creature &c, int ms, ServerUpdates &out)
{
    auto &pending=pendingArt();
    if(pending.owner) {
        const auto *book=skill_tree::bookOf(c);
        if(pending.owner!=&c || !book || book->poseAnimation!=pending.id ||
           c.m_entityData.hp<=0 || c.m_entityData.stunTime>0)pending={};
        else if(book->poseMs+ms>=attack_motion::profile(pending.id).release) {
            const auto art=pending;pending={};
            if(!use(w,c,art.id,art.power,out,true)) {
                c.m_skillCooldowns[art.id]=0;
                c.m_entityData.mp=(std::min)(1.f,c.m_entityData.mp+mana(c,art.id));
            }
        }
    }
    auto &field=w.m_staticField;
    if(!field.caster)return;
    if(field.caster!=&c || field.id!=c.m_id || field.seal!=c.m_legacySeal || !(c.m_entityData.hp>0.f)) {
        field={};return;
    }
    if(ms<=0)return;
    const int end=field.elapsed+(std::min)(4000-field.elapsed,ms);
    const bool due=field.nextBeat<end && !(end==4000 && ms>1000);
    field.elapsed=end;
    if(due) {
        field.nextBeat=((end-1)/500+1)*500;
        std::set<Zone *> changed;
        const auto inReach = detail::foes(w, c, 5.5f, 12);
        for (Creature *foe : inReach) {
            plasma::Vector<3, float> push(foe->m_entityData.position - c.m_entityData.position);
            push[2] = 0.f;
            if (push.squaredLength() > .01f) push.normalize();
            push *= 2.f;
            push[2] = 1.f;
            const float damage = c.spellPower() * .45f * field.power * (1.25f - detail::roll() * .5f);
            const bool critical = c.rollCritical();
            w.attackCreature(foe, &c, critical ? damage * 2.f : damage, critical, true, .1f, foe->m_entityData.position,
                             push, &out, &changed, true, AbilityNone, nullptr, true);
            detail::motes(out, foe->m_entityData.position, ElementElectric, 6, .6f);
        }
        for (Zone *z : changed) {
            z->m_modified = true;
            out.items.push_back(ServerUpdates::ItemListPacket(*z));
        }
        if(!inReach.empty()) {
            detail::sparkPath(out,c,*inReach.front());
            detail::cue(out,c.m_entityData.position,spellsound::ElectricZap,.9f+detail::roll()*.3f,.7f);
        }
        detail::motes(out,c.m_entityData.position,ElementElectric,inReach.empty()?2:9,inReach.empty()?.45f:2.f);
    }
    if(end==4000)field={};
}

}
}
