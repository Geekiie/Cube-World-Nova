#pragma once
// 2.2.223 the cooking pot's meal at work on the eater (CookingPot.h has the dish rules).
//
// The host decides: when it sees a traveler eat a pot dish (EntityData::actionItem, replicated like every
// eaten thing) it publishes MealBuff to that traveler with the dish's 24 effect bits and the time left
// (CookingMeal.inl, beside the remedies). Creature::setBuff takes it into m_mealBits / m_mealMs on every
// peer, so the effects below read the same meal everywhere. A new dish's meal replaces the last one.
//
// Where each effect acts:
//  - the skill book's channels (attack, damage taken, run, stamina, sneak, mana cost, glide, swim, xp,
//    finds, regen, climb, max HP), added on top of the book every frame (SkillTreeView.inl tick) by
//    addFx, so they act exactly where the book's own nodes act;
//  - a remedy's effect bits (warm thaw, cool ember, quiet, mana, rest, breath, poison, recovery), added to
//    remedies::active and the remedy tick (TravelRemedies.inl), so hot ground, frost and poison read them;
//  - the downsides Sickly and Leaden on the eater's own frame (CookingMeal.inl), Queasy as a slow sway of
//    the eater's view (GameController's view matrix).
#include "cube/CookingPot.h"
#include "cube/Creature.h"
#include "cube/SkillTreeBook.h"
#include <cmath>

namespace cube { namespace cooking {

inline bool meal(const Creature &who, Dish &d) {
    return who.m_mealMs > 0 && who.m_mealBits >= 0 && readEffects(unsigned(who.m_mealBits), d);
}
inline unsigned mealRemedy(const Creature &who) {
    Dish d;
    return meal(who, d) ? remedyBits(d) : 0u;
}
// The meal's share of the skill book's channels (fx is Book::fx, already base plus boons).
inline void addFx(const Creature &who, float *fx) {
    using namespace skill_tree;
    Dish d;
    if (!fx || !meal(who, d)) return;
    for (int k = 0; k < 2; ++k) {
        const int p = d.potency[k];
        const float v = value(d.effect[k], p);
        switch (d.effect[k]) {
        case Mighty: fx[FxDamage] += v; break;
        case Tough: fx[FxDamageTaken] += v; break;
        case Hasty: fx[FxRunSpeed] += v; break;
        case Energizing: fx[FxStaminaRegen] += v; break;
        case Spicy: if (p >= 2) fx[FxStunResist] += .10f * float(p - 1); break;
        case Sneaky: fx[FxSneakSpeed] += v; break;
        case Mystic: fx[FxManaCost] += v; break;
        case Breezy: fx[FxGlideSpeed] += v; fx[FxGlideCost] += 2.f * v; break;
        case Tidal: fx[FxSwimSpeed] += v; break;
        case Wise: fx[FxXp] += v; break;
        case Lucky: fx[FxForage] += v; fx[FxOreYield] += v; fx[FxCritChance] += .01f * float(p); break;
        case Mending: fx[FxRegen] += v; break;
        case Nimble: fx[FxClimbCost] += v; break;
        case Hearty: fx[FxMaxHp] += v; break;
        default: break;
        }
    }
    const float bad = penalty(d.downside, d.severity);
    if (d.downside == Sluggish) fx[FxRunSpeed] -= bad;
    if (d.downside == Brittle) fx[FxDamageTaken] -= bad;
}
// Queasy: degrees the eater's view drifts, two slow cosines (0 with no queasy meal).
inline float swayDegrees(const Creature &who, long long clock, int axis) {
    Dish d;
    if (!meal(who, d) || d.downside != Queasy) return 0.f;
    const float a = penalty(Queasy, d.severity);
    const double t = double(clock);
    // Fades in over the first seconds and out over the last ten.
    const float fade = (std::min)(1.f, float(who.m_mealMs) / 10000.f);
    return axis == 0 ? a * fade * float(std::cos(t * .0011) * .7 + std::cos(t * .00047) * .3)
                     : a * fade * float(std::sin(t * .00083) * .6 + std::sin(t * .00031) * .4);
}

} }
