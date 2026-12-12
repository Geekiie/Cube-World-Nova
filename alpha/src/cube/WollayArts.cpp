#include "cube/World.h"
#include "cube/ServerUpdates.h"
#include "cube/WollayCombat.h"
#include "cube/ClassSchools.h"
#include "cube/FieldMaterialSound.h"
#include "cube/SoundIds.h"
#include "cube/PartyDowned.h"
#include <algorithm>
#include <cmath>

namespace cube {
namespace {
using Direction = plasma::Vector<3, float>;
using Point = plasma::Vector<3, Fixed>;

void burst(ServerUpdates *updates, const Point &pos, float red, float green, float blue, int count)
{
    ServerUpdates::ParticlePacket effect;
    effect.position = pos;
    effect.type = ParticleGlow;
    effect.color = plasma::Vector<4, float>(red, green, blue, 1);
    effect.acceleration = Direction(0, 0, 2);
    effect.spread = 3;
    effect.size = 0.16f;
    effect.count = count;
    updates->particles.push_back(effect);
}

void cue(ServerUpdates *updates, const Point &pos, int soundId)
{
    ServerUpdates::SoundPacket sound;
    sound.position = pos;
    sound.sound = soundId;
    updates->sounds.push_back(sound);
}

Direction facing(Creature *c)
{
    plasma::Matrix<float> turn;
    turn.identity();
    turn.rotateZ(c->m_entityData.rotation[2]);
    return turn.transformDirection(Direction(0, 1, 0));
}

bool aimedArt(int ability)
{
    return ability == AbilityAssassinate || ability == AbilityEntangle ||
           ability == AbilityShadowBind || ability == AbilityArcaneBind;
}

bool pulse(int from, int to, int when)
{
    return from <= when && to > when;
}
}

#include "SchoolPractice.inl"
#include "RestraintCast.inl"

// Three actual damaging strikes charge a rune. The Warden gains a ward while the
// Seer's rune sustains the most wounded ally in sight, including the Seer.
void World::resolveRuneStrike(Creature *caster, ServerUpdates *out)
{
    if (caster->m_runeRecovery > 0 || ++caster->m_runeStrikes < 3) return;
    caster->m_runeStrikes = 0;
    caster->m_runeRecovery = 6000;
    Creature::Buff rune;
    rune.sourceId = caster->m_id;
    Creature *beneficiary = caster;
    if (caster->m_entityData.specialization == SpecializationSeer) {
        float lowest = 1.0f;
        for (const auto &entry : m_creatures) {
            Creature *ally = entry.second;
            if (!ally || ally->m_entityData.hp <= 0 || isHostile(caster, ally) ||
                !inRange(caster->sightPosition(), ally->sightPosition(), true, 10.0f)) continue;
            const float fraction = ally->m_entityData.hp / std::max(1.0f, ally->maxHP());
            if (fraction < lowest) { lowest = fraction; beneficiary = ally; }
        }
        rune.type = BuffInspired;
        rune.strength = caster->spellPower() * 0.22f;
        rune.timeRemaining = 3100;
    } else {
        rune.type = BuffManashield;
        rune.strength = caster->maxHP() * 0.10f;
        rune.timeRemaining = 4000;
    }
    // Preserve an already stronger, longer-lasting ward or inspiration.
    if (auto *existing = beneficiary->findBuff(rune.type)) {
        rune.strength = std::max(rune.strength, existing->strength);
        rune.timeRemaining = std::max(rune.timeRemaining, existing->timeRemaining);
    }
    applyBuff(beneficiary, rune, out);
    const bool guiding=caster->m_entityData.specialization==SpecializationSeer;
    if(guiding)visibleThread(out,caster->sightPosition(),beneficiary->sightPosition());
    const auto &body=beneficiary->m_entityData;
    const Point feet=body.position-Point(Direction(0,0,body.appearance.size[2]*.5f));
    schoolFootprint(out,feet,guiding?schools::GuidingRune:schools::Stoneward,std::max(.4f,body.appearance.size[0]*.55f));
}

// The owner predicts movement. Only the world authority chooses targets and commits effects.
// An independent cast clock makes incoming player snapshots unable to repeat a settled pulse.
void World::updateCombatArt(Creature *caster, int ms, ServerUpdates *out, std::set<Zone *> *zones)
{
    tickBindings(*this,*caster,out);
    auto &entity = caster->m_entityData;
    if (entity.hostilityType != HostilityPlayer || (m_client && caster != m_localPlayer)) return;
    caster->m_runeRecovery = std::max(0, caster->m_runeRecovery - ms);
    auto &cast = caster->m_art;
    cast.cooldown = std::max(0, cast.cooldown - ms);
    const int art = entity.currentAbility;
    const int school=schools::school(entity.classType,entity.specialization);
    const bool binds=binding::school(school) && art==fourthArt(entity.classType,entity.specialization);
    const bool stream = art == AbilityHealingStream &&
        ((entity.classType == ClassMage && entity.specialization == SpecializationWater) ||
         (entity.classType == ClassRunekeeper && entity.specialization == SpecializationSeer));
    const bool trained = art != AbilityNone && art == fourthArt(entity.classType, entity.specialization) &&
                         entity.skillLevels[SkillClassAbilityFourth] > 0;
    if ((!stream && !trained) || entity.stunTime > 0 || entity.actionLockTime > 0) {
        cast.active = false;
        cast.ability = AbilityNone;
        return;
    }
    const int windup = caster->anticipationTime();
    const int length = caster->strikeTime();
    const int finish = windup + length;
    const bool restarted = !cast.active && entity.timeSinceAbility < cast.lastInputTime &&
                           entity.timeSinceAbility < windup;
    cast.lastInputTime = entity.timeSinceAbility;
    if (art != cast.ability || restarted) {
        cast.active = false;
        cast.ability = art;
        if ((!stream && cast.cooldown) || (stream && entity.skillLevels[SkillClassAbilityFirst] <= 0)) return;
        Creature *target = creatureByID(entity.focusId);
        const bool eligible=!aimedArt(art) || (target && target->m_entityData.hp>0 && isHostile(caster,target) &&
            inRange(caster->sightPosition(),target->sightPosition(),true,art==AbilityAssassinate?9.5f:23.f));
        if(aimedArt(art) && !eligible && !binds)return;
        cast.origin = cast.aim = entity.position;
        cast.forward = entity.attackRotation;
        cast.forward[2] = 0;
        if (cast.forward.squaredLength() < 0.001f) cast.forward = facing(caster);
        else cast.forward.normalize();
        cast.target = eligible?entity.focusId:0;
        if(binds) {
            Direction sight=entity.attackRotation;
            if(sight.squaredLength()<.001f)sight=cast.forward;else sight.normalize();
            cast.aim=eligible?target->sightPosition():caster->sightPosition()+Point(sight*22.f);
            if(!m_client)sendBinding(*this,*caster,school,binding::Draw,(std::max)(1,windup),caster->sightPosition(),cast.forward,*out);
        }
        cast.elapsed = 0;
        cast.mana = entity.mp;
        cast.struck.clear();
        cast.active = true;
        if(!stream && eligible)cast.cooldown=caster->cooldown(art);
    }
    if (!cast.active) return;
    const int before = cast.elapsed;
    const int after = cast.elapsed + ms;
    cast.elapsed = after;
    if (after >= finish) cast.active = false;

    if (stream) {
        if (before <= windup) {
            Direction offset = entity.attackRotation;
            if (offset.squaredLength() > 24.0f * 24.0f) {
                offset.normalize();
                offset *= 24.0f;
            }
            Point aim = entity.position + Point(offset);
            Direction ray(aim - caster->sightPosition());
            const float distance = ray.length();
            if (distance > 0.01f) {
                ray /= distance;
                const float inside = std::max(0.0f, rayLength(caster->sightPosition(), ray, distance, false, true, true, nullptr) - 0.08f);
                cast.aim = caster->sightPosition() + Point(ray * inside);
            } else cast.aim = aim;
        }
        for (int i = 0; i < 8; ++i) {
            if (!pulse(before, after, windup + i * length / 8)) continue;
            const float cost = caster->manaCost(art, -1);
            if (cast.mana + 0.00001f < cost) break;
            cast.mana -= cost;
            if (caster == m_localPlayer) entity.mp = std::max(0.0f, entity.mp - cost);
            if (m_client) continue;
            cue(out, cast.aim, SoundWatersplash);
            burst(out, cast.aim, 0.12f, 0.6f, 1.0f, 14);
            for (const auto &entry : m_creatures) {
                Creature *ally = entry.second;
                // 2.2.15: the stream on a downed ally is revive progress, more with skill (PartyDowned.h).
                if (ally && ally->m_entityData.hp <= 0 && downed::isDowned(*ally)) {
                    downed::mend(*this, *ally, *caster, cast.aim, *out);
                    continue;
                }
                if (!ally || ally->m_entityData.hp <= 0 || isHostile(caster, ally) ||
                    !inRange(cast.aim, ally->sightPosition(), true, 5.0f) ||
                    ally->m_entityData.hp >= ally->maxHP()) continue;
                HitPacket heal;
                heal.attackerId = caster->m_id;
                heal.targetId = ally->m_id;
                heal.position = ally->m_entityData.position;
                heal.damage = -2.0f * caster->spellPower();
                if (m_localPlayer || ally->m_entityData.hostilityType != HostilityPlayer) out->hits.push_back(heal);
                applyHit(heal, out, zones);
            }
        }
        return;
    }

    Creature *target = creatureByID(cast.target);
    if (aimedArt(art) && (!target || target->m_entityData.hp <= 0 || !isHostile(caster,target))) {
        if(binds && !m_client && pulse(before,after,windup))spentBind(*this,*caster,school,*out);
        return;
    }
    if (art == AbilityAssassinate) {
        const float t = std::min(1.0f, float(after) / windup);
        const auto &victim = target->m_entityData;
        Direction back = facing(target) * (-(victim.appearance.size[1] + entity.appearance.size[1]) * 0.43f);
        back[2] = victim.appearance.size[2] * 0.47f;
        const Point perch = victim.position + Point(back);
        const Point dest = cast.origin + Point(Direction(perch - cast.origin) * t + Direction(0, 0, 3.6f * t * (1-t)));
        // The leap cannot pull the player through geometry or follow a target across a teleport.
        if (!inRange(entity.position, dest, true, 9.5f) || isBlocked(dest, entity.appearance.size * 0.8f, true))
            return;
        entity.position = dest;
        entity.rotation[2] = victim.rotation[2];
        entity.velocity = Direction(0, 0, 0);
        if (!m_client) {
            for (int n = 0; n < 4; ++n) {
                if (!pulse(before, after, windup + n * length / 4) || victim.hp <= 0) continue;
                attackCreature(target, caster, 0.85f * caster->attackPower(), caster->rollCritical(),
                               true, 0, victim.position, Direction(0,0,0), out, zones, false, art, nullptr, true);
                cue(out, victim.position, n % 2 ? SoundBlade2 : SoundBlade1);
                burst(out, target->sightPosition(), .74f, .37f, .95f, 5);
            }
        }
        return;
    }
    if (art == AbilityRockFist && after >= windup) {
        // Sweep the whole segment travelled during the previous simulation interval.
        const Direction segment(entity.position - cast.aim);
        const float d2 = segment.squaredLength();
        if (!m_client) {
            if (pulse(before, after, windup)) cue(out, entity.position, SoundSlamGround);
            burst(out, entity.position + Point(cast.forward), 0.58f, 0.43f, 0.27f, 2);
            for (const auto &entry : m_creatures) {
                Creature *victim = entry.second;
                if (!victim || victim == caster || victim->m_entityData.hp <= 0 || !isHostile(caster, victim) ||
                    cast.struck.count(victim->m_id)) continue;
                Direction delta(victim->m_entityData.position - cast.aim);
                float t = d2 > 0.0001f ? std::clamp(delta.dot(segment) / d2, 0.0f, 1.0f) : 0.0f;
                const float reach = 1.4f + victim->m_entityData.appearance.size[0] * 0.5f;
                Point nearest = cast.aim + Point(segment * t);
                if (!inRange(nearest, victim->m_entityData.position, true, reach)) continue;
                cast.struck.insert(victim->m_id);
                const bool contact=attackCreature(victim, caster, caster->attackPower() * 3.2f, caster->rollCritical(),
                               true, 0.2f, victim->m_entityData.position, cast.forward * 12.0f, out, zones,
                               false, art, nullptr, true);
                if(contact && entity.classType==ClassRunekeeper && !cast.struck.count(caster->m_id)) {
                    cast.struck.insert(caster->m_id);
                    if(auto *ally=pupilInReach(*this,*caster,caster->sightPosition(),5.f,false)) {
                        schoolAid(*this,*caster,*ally,BuffManashield,caster->maxHP()*.075f,3200,out);
                        const auto &body=ally->m_entityData;
                        schoolFootprint(out,body.position-Point(Direction(0,0,body.appearance.size[2]*.5f)),
                                        schools::Stoneward,std::max(.4f,body.appearance.size[0]*.56f));
                    }
                }
            }
        }
        cast.aim = entity.position;
        return;
    }
    if (m_client || !pulse(before, after, windup)) return;
    if (art == AbilityHeroicShout) {
        cue(out, entity.position, SoundSmashJump);
        burst(out, entity.position, 1.0f, 0.8f, 0.2f, 38);
        for (const auto &entry : m_creatures) {
            Creature *other = entry.second;
            if (!other || other->m_entityData.hp <= 0 ||
                !inRange(caster->sightPosition(), other->sightPosition(), true, 12.0f)) continue;
            if (isHostile(caster, other)) {
                if (other->m_entityData.hostilityType != HostilityEnemy) continue;
                float top = 0;
                for (const auto &aggro : other->m_aggro) top = std::max(top, aggro.second);
                other->m_aggro[caster->m_id] = top + caster->attackPower() * 8.0f + 1.0f;
                onAttack(caster, other, out);
            } else {
                Creature::Buff inspiration;
                inspiration.type = BuffInspired;
                inspiration.sourceId = caster->m_id;
                inspiration.strength = caster->attackPower() * 0.28f;
                inspiration.timeRemaining = 5100;
                applyBuff(other, inspiration, out);
            }
        }
    } else if (aimedArt(art) && inRange(caster->sightPosition(), target->sightPosition(), true, 22.0f)) {
        auto &victim=target->m_entityData;
        const int hold=schools::restraint(target->isBoss());
        if(school==schools::CinderBind) {
            attackCreature(target,caster,caster->spellPower()*.65f,false,false,0.f,victim.position,
                           Direction(0,0,0),out,zones,true,art,nullptr,true);
            bindSound(*out,victim.position,SoundFireHit,.92f,.66f);
        } else if(school==schools::RimeBind || school==schools::GuidingRune) {
            const bool guiding=school==schools::GuidingRune;
            if(auto *ally=pupilInReach(*this,*caster,target->sightPosition(),guiding?9.f:4.f,true)) {
                schoolAid(*this,*caster,*ally,BuffInspired,caster->spellPower()*(guiding?.16f:.10f),guiding?3100:2100,out);
                visibleThread(out,target->sightPosition(),ally->sightPosition());
            }
            bindSound(*out,victim.position,guiding?SoundMagic02:field_sound::IceFace,guiding?1.15f:.86f,.60f);
        } else if(school==schools::RunningSnare) {
            entity.sprintTime=std::max(entity.sprintTime,1700);
            bindSound(*out,victim.position,field_sound::Reed,.87f,.61f);
        } else bindSound(*out,victim.position,school==schools::Entangle?field_sound::Root:SoundSwingSlow,
                         school==schools::Entangle?.94f:.62f,.63f);
        if(victim.hp<=0)return;
        victim.stunTime=std::max(hold,victim.stunTime);
        const Point feet=victim.position-Point(Direction(0,0,victim.appearance.size[2]*.5f));
        sendBinding(*this,*target,school,binding::Hold,hold,feet,cast.forward,*out);
    } else if(binds)spentBind(*this,*caster,school,*out);
}
}
