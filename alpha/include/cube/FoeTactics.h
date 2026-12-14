// 2.2.15 enemy tactics: the small hooks other files call (World::applyHit, World::attackCreature,
// CombatBehavior's target acquisition). The tactics themselves are in src/cube/FoeTactics.inl, included by
// CombatBehavior.cpp. Everything here runs on the host; the memory is Creature::m_foe (FoeMind.h).
#pragma once
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/FoeTelegraph.h"
#include <algorithm>
#include <cmath>

namespace cube {
namespace foe {

// The ability id a scripted special passes to World::attackCreature. attackCreature gives the hit
// pendingStagger() milliseconds of stun when it is not blocked, dodged or parried.
constexpr int SpecialBlow = -38301;
inline int &pendingStagger()
{
    static int ms = 0;
    return ms;
}

enum Flag : unsigned char { Enraged = 1, Fled = 2, Engaged = 4, Airborne = 8, Called = 16, Struck = 32 };
// 2.2.16 (Mind::flags2): a style's once-a-fight and next-step marks.
enum Flag2 : unsigned char { Howled = 1, WithdrawNext = 2, SplitDone = 4, Lunged = 8, DashedIn = 16, Disengaged = 128 };

// Host-only encounter memory. Fleeing ends the fight even if the same traveler
// is still in sight. Only a new damaging hit can provoke this creature again.
inline bool disengaged(const Creature &c) {
    return c.m_entityData.hostilityType == HostilityEnemy && (c.m_foe.flags2 & Disengaged);
}

// False for a creature enemies must not pick or keep as a target: the dead and the downed (PartyDowned.h:
// m_downState is downed::None, 0, while a creature is up).
inline bool targetable(const Creature &c)
{
    return c.m_entityData.hp > 0.f && c.m_downState == 0;
}
// A teammate holding a revive right now (PartyDowned.h; host clock). Smart enemies go for them.
inline bool reviving(const Creature &c, int clock)
{
    return c.m_downPatient != 0 && clock - c.m_downPatientSeen < 600;
}

// A warrior's shield work and guardian blows pull an enemy's attention (a taunt).
inline bool taunting(const Creature &attacker)
{
    const auto &a = attacker.m_entityData;
    if (a.hostilityType != HostilityPlayer && a.hostilityType != HostilityPet && a.hostilityType != HostilityFriendlyNpc)
        return false;
    const int ability = a.currentAbility;
    if (ability == AbilityBlockJab || ability == AbilityShieldAttack || ability == AbilityBlockStrike)
        return true;
    return a.classType == ClassWarrior && a.specialization == SpecializationGuardian &&
           (ability == AbilityGuardianCrushStrike || ability == AbilityCrushStrike || ability == Ability93 ||
            ability == AbilityHeroicShout);
}

// World::applyHit (host): an enemy remembers who hurt it lately and how much (target scoring, wind-up
// interrupts), and who taunted it.
inline void noteHit(Creature &target, Creature *attacker, float damage)
{
    if (!attacker || attacker == &target || damage <= 0.f || target.m_entityData.hostilityType != HostilityEnemy)
        return;
    Mind &m = target.m_foe;
    m.flags2 &= (unsigned char)~Disengaged;
    const float full = (std::max)(1.f, target.maxHP());
    const float share = damage / full;
    m.hurt += share;
    m.hurtWindup += share;
    int slot = -1, weakest = 0;
    for (int i = 0; i < 4; ++i) {
        if (m.threat[i].id == attacker->m_id) {
            slot = i;
            break;
        }
        if (m.threat[i].recent < m.threat[weakest].recent)
            weakest = i;
    }
    if (slot < 0) {
        slot = weakest;
        m.threat[slot] = Mind::Threat();
        m.threat[slot].id = attacker->m_id;
    }
    m.threat[slot].recent += share;
    if (taunting(*attacker)) {
        m.taunter = attacker->m_id;
        m.tauntMs = 4500;
        m.rescanMs = 0;
        m.focusLockMs = 0;
    }
}

// An enemy's raised shield covers its front only (about 150 degrees). Shells, the players' guard and
// everything that is not an enemy's shield block are unchanged.
inline bool shieldCovers(const Creature &blocker, const Creature &attacker)
{
    const auto &b = blocker.m_entityData;
    if (b.hostilityType != HostilityEnemy || b.currentAbility != AbilityBlock)
        return true;
    const float dx = float(attacker.m_entityData.position[0] - b.position[0]);
    const float dy = float(attacker.m_entityData.position[1] - b.position[1]);
    const float length = std::sqrt(dx * dx + dy * dy);
    if (length < .05f)
        return true;
    const float yaw = b.rotation[2] * .017453293f;
    return (dx * -std::sin(yaw) + dy * std::cos(yaw)) / length > -.25f;
}

}
}
