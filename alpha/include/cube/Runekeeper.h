#pragma once
#include "cube/CreatureIds.h"
#include "cube/SkillIds.h"

namespace cube {
inline int runekeeperSkill(int skill, int specialization)
{
    const bool seer = specialization == SpecializationSeer;
    switch (skill) {
    case SkillClassAbilityFirst: return seer ? AbilityHealingStream : AbilitySmash;
    case SkillClassAbilitySecond: return AbilityManaShield;
    case SkillClassAbilityThird: return seer ? AbilityTeleport : AbilityBulwark;
    case SkillClassAbilityFourth: return seer ? AbilityArcaneBind : AbilityRockFist;
    default: return AbilityNone;
    }
}
}
