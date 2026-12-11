#pragma once
// 2.2.8: experience for a kill, per player (the player: "a proper amount of XP depending on the kind of
// enemy and the level").
//
// Alpha gave every player the same xp for a kill: levelBonus(level+rarity)*20, at most 20, 1 for
// anything of level 1 or 2, x20 for a boss race. With Alpha's level curve (50 xp at level 1, 216
// at 5, 360 at 10, 537 at 20, 711 at 40, 848 at 80) that was 50 kills for level 1, 95 for level 2,
// ~70 at level 5 and ~55 from level 10 on, whatever the enemy's level against the player's, and a
// level-30 player gained as much from a level-30 wolf as from a level-1 bunny with its rarity.
//
// 2.2.9 retune (the player: level 1 -> 2 from three kills; notes229/ui-dialogue.md has the table):
//   base     = need(E) / K(E),  K(L) = 10 + 0.96*(L-1)^0.75   (E = the enemy's level)
//              so a same-level common enemy is one K-th of the level: 10 kills at level 1, 11 at
//              2, 13 at 5, 15 at 10, 19 at 20, 25 at 40, 35 at 80 (2.2.8: 6/12/15/19/25/33).
//   x rarity   1 + 0.35 per point of the creature's own rarity (Alpha's tougher variants; was 0.5)
//   x level    by the name colour: red (+4 and up) 1.6 rising 0.1 a level to 2.5; orange (+1..+3)
//              1.15/1.3/1.45; blue (0..-3) 1/0.92/0.84/0.76; white (-4 and down) 0.4 falling by a
//              quarter a level to 0.05.
//   x kind     common 1, uncommon 1.3, rare 2.5, very rare 5, legendary 12 (CreatureRarity.h tiers;
//              2.2.8: 1/1.5/3/6/15);
//              a boss race x3 more, a tinted mission giant x5 more.
//   one-off    a floor keeper is worth 40% of the player's level, a Scar guardian 25%, a Scar boss
//              60%, the Riven Hill titan a whole level (each scaled by the level factor, so a keeper
//              far below the player still gives little), never less than the formula.
//              2.2.10 (RareElites.h): a rare elite is worth at least 20% of the player's level, a
//              legendary beast a whole level (which is also the cap).
//   cap       never more than one level from one kill (2.2.8: 1.5). The exploration cap still discards xp at
//              the cap (Creature::applyLevelUps). Summons give nothing.
// The packet layout is unchanged: KillPacket.xp now carries the value for its own killer.
//
// 2.2.19 retune (the player on 2.2.18b: "I also feel like you could tone down the xp gain a lot. Im leveling up super
// fast"; a designed dungeon floor holds 60-90 beasts at its posts, so a floor was worth five to ten levels): every
// experience source is about 2.6-3x slower (notes2219\rosters.md has the table).
//   K(L) = 28 + 2.6*(L-1)^0.8 same-level common kills a level: 28 at level 1, 36 at 5, 43 at 10, 55 at 20, 77 at
//              40, 114 at 80 (2.2.18: 10/13/15/19/25/35), i.e. x2.8 at the start rising to x3.2 late.
//   one-off    keeper 16% of a level (was 40), Scar guardian 10% (25), Scar boss 24% (60), the titan 40% (100), a rare
//              elite 8% (20), a legendary beast 40% (100): the old shares x Pace.
//   cap        never more than 40% of a level from one kill (was a whole level).
//   elsewhere  Alpha's mission reward 4 xp a coin level (was 10, GameController.cpp), a charted zone's skill share x
//              Pace (SkillTreeView.inl); the level curve itself (Creature::maxExperience, Alpha's) is unchanged.
//
// 2.2.20 retune (the player on 2.2.19: "I still leveled up and got xp too fast"; notes2220\pacing.md has the tables):
// every source about 2x slower again, and the world's difficulty scales them all.
//   K(L) = 56 + 5.6*(L-1)^0.8 same-level common kills a level: 56 at level 1, 73 at 5, 88 at 10, 120 at 20, 165 at
//              40, 240 at 80 (2.2.19: 28/36/43/55/77/114).
//   one-off    keeper 10% of a level (16), Scar guardian 6% (10), Scar boss 15% (24), the titan 25% (40), a rare
//              elite 5% (8), a legendary beast 25% (40). A keeper's own formula (rarity 2, boss race) is close to it.
//   roster     a dungeon roster elite x1.8, a mini-boss x3, a guard x1.2 (2-3x the health of a common kind:
//              DungeonBossRuntime.h temper; World.cpp passes it as `toughness`).
//   cap        never more than 25% of a level from one kill (40%).
//   elsewhere  Alpha's mission reward 2 xp a coin level (4), a charted zone's skill share x .2 (x .4), a first catch
//              x .2 of its old worth (2-9 xp); quests, guild jobs, rumours and crafting give no level experience
//              (only general-tree practice, SkillTreeFx.h pace).
//   difficulty the world's difficulty (worldPace, set by the world's loader from its saved difficulty): Story x.85
//              (gentler foes are worth less), Normal x1, Hard x1.2, Brutal x1.45 (harder foes are worth more).
#include "cube/CreatureRarity.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace cube { namespace kill_xp {

enum Kind { Ordinary, Keeper, ScarGuardian, ScarBoss, Titan, Elite, Legend };

// 2.2.19: the share of the 2.2.18 experience the one-off rewards, missions and charting now give.
// 2.2.20: halved again (.4 -> .2): missions, charting and first catches.
// Patch 712: with the kills, a third faster (.2 -> .27).
constexpr float Pace = .27f;

// 2.2.20: the world difficulty's experience factor. Difficulty index: 0 Story, 1 Normal, 2 Hard, 3 Brutal (any other
// value reads as Normal). One value for the process, shared by every translation unit (a function-local static
// of an inline function): the world's loader calls setDifficulty when a world is opened (and 1 when it closes).
inline float difficultyScale(int difficulty)
{
    constexpr float scale[] = {.85f, 1.f, 1.2f, 1.45f}; // 2.2.20: WorldDifficulty.h xp row
    return difficulty >= 0 && difficulty < 4 ? scale[difficulty] : 1.f;
}
inline float &worldPace()
{
    static float pace = 1.f;
    return pace;
}
inline void setDifficulty(int difficulty) { worldPace() = difficultyScale(difficulty); }
// Any non-kill experience (missions, charting, catches) after the pace and the world's difficulty.
inline int scaled(float xp) { return xp > 0.f ? (std::max)(1, int(xp * worldPace() + .5f)) : 0; }

inline float need(int level)
{
    const float l = float((std::max)(1, level));
    return (1.f - 1.f / ((l - 1.f) * .05f + 1.f)) * 1000.f + 50.f;
}

inline float killsPerLevel(int level)
{
    // Patch 712 (the player: "XP also feels a bit too slow now"): about a third faster, 42 + 4.2 ... (2.2.20: 56 + 5.6;
    // 2.2.19: 28 + 2.6): 42 same-level common kills at level 1, 55 at 5, 66 at 10, 90 at 20, 124 at 40.
    return 42.f + 4.2f * std::pow(float((std::max)(1, level) - 1), .8f);
}

inline float levelFactor(int difference)
{
    if (difference >= 4) return (std::min)(2.5f, 1.6f + .1f * float(difference - 4));
    if (difference >= 1) return 1.f + .15f * float(difference);
    if (difference >= -3) return 1.f + .08f * float(difference);
    return (std::max)(.05f, .4f * std::pow(.75f, float(-difference - 4)));
}

inline float tierFactor(rarity::Tier tier)
{
    constexpr float factors[rarity::TierCount] = {1.f, 1.3f, 2.5f, 5.f, 12.f};
    return factors[tier];
}

// `toughness`: 2.2.20, a dungeon roster kind's extra worth (rosterToughness; 1 for everything else).
inline float rosterToughness(int tier, bool guard)
{
    return tier >= 2 ? 3.f : tier == 1 ? 1.8f : guard ? 1.2f : 1.f;
}
inline int award(int enemyLevel, int enemyRarity, int playerLevel, rarity::Tier tier, bool boss, bool tinted,
                 Kind kind, float toughness = 1.f)
{
    const int enemy = (std::max)(1, enemyLevel), player = (std::max)(1, playerLevel);
    const float factor = levelFactor(enemy - player);
    float xp = need(enemy) / killsPerLevel(enemy);
    xp *= 1.f + .35f * float((std::max)(0, enemyRarity));
    xp *= factor * tierFactor(tier);
    if (boss) xp *= 3.f;
    if (tinted) xp *= 5.f;
    xp *= std::clamp(toughness, 1.f, 4.f);
    // 2.2.20: Ordinary, Keeper, ScarGuardian, ScarBoss, Titan, Elite, Legend (2.2.19: 0/.16/.10/.24/.40/.08/.40).
    constexpr float share[] = {0.f, .10f, .06f, .15f, .25f, .05f, .25f};
    if (kind != Ordinary) xp = (std::max)(xp, share[kind] * need(player) * (std::min)(1.f, factor));
    xp = (std::min)(xp, need(player) * .25f);
    xp *= worldPace();
    // The fraction of a point is given by chance (a level-5 kill is worth about 3.5 xp: rounding alone made it 3
    // or 4 every time). Never less than 1 (World.cpp and the pet's witnessed victory read a kill's xp > 0).
    const float whole = std::floor(xp);
    const float chance = xp - whole;
    return (std::max)(1, int(whole) + (float(std::rand()) / (float(RAND_MAX) + 1.f) < chance ? 1 : 0));
}

}}
