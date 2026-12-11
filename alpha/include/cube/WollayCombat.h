#pragma once
#include "cube/CreatureIds.h"
#include "cube/Runekeeper.h"

namespace cube {
inline int fourthArt(int classType, int specialization)
{
    switch (classType) {
    case ClassRunekeeper: return runekeeperSkill(SkillClassAbilityFourth, specialization);
    case ClassRogue:
        return specialization == SpecializationAssassin ? AbilityAssassinate : AbilityShadowBind;
    case ClassWarrior:
        return specialization == SpecializationGuardian ? AbilityHeroicShout : AbilityRockFist;
    case ClassMage: return AbilityArcaneBind;
    case ClassRanger: return AbilityEntangle;
    default: return AbilityNone;
    }
}

inline const wchar_t *artName(int ability)
{
    switch (ability) {
    case AbilityAssassinate: return L"Assassinate";
    case AbilityHeroicShout: return L"Heroic Shout";
    case AbilityRockFist: return L"Rock Fist";
    case AbilityEntangle: return L"Entangle";
    case AbilityArcaneBind: return L"Arcane Bind";
    case AbilityShadowBind: return L"Shadow Bind";
    case AbilityCyclone: return L"Cyclone";
    default: return L"";
    }
}

inline bool hasArtCastBar(int ability)
{
    return ability == AbilityCyclone || (ability >= AbilityAssassinate && ability <= AbilityShadowBind);
}
}
