#pragma once
// 2.2.18 skill trees: the one-line readers the hooks use (no catalog, no allocation). A creature with
// no player data (every NPC, and a remote player on the host) reads 0 everywhere, so Alpha's numbers
// stand for them. The cache is filled by skill_tree::refresh/tick (SkillTree.h) on the owner's process.
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/SkillTreeBook.h"
#include <chrono>
#include <cmath>
#include <cstdlib>

namespace cube {
namespace skill_tree {

inline const Book *bookOf(const Creature &c) { return c.m_playerData ? &c.m_playerData->skills : nullptr; }
inline Book *bookOf(Creature &c) { return c.m_playerData ? &c.m_playerData->skills : nullptr; }
// The effect total (0 when the creature keeps no book).
inline float fx(const Creature &c, Fx e)
{
    const Book *b = bookOf(c);
    return b && e < FxCount ? b->fx[e] : 0.f;
}
// A per-ability total (Alpha ability ids below 256; 0 otherwise).
inline float abilityFx(const Creature &c, int ability, AbilityChannel channel)
{
    const Book *b = bookOf(c);
    if (!b || ability < 0 || ability > 255) return 0.f;
    return b->ab[channel][ability];
}
inline bool isTechnique(int ability) { return ability >= TechniqueFirst && ability < TechniqueFirst + TechniqueCapacity; }
// 2.2.18: only a rogue who learned Sneak sneaks (the sneak key does nothing for anyone else); Crawl is a
// later rogue node. Ctrl walking is for everyone.
inline bool canSneak(const Creature &c) { return c.m_entityData.classType == ClassRogue && fx(c, FxSneak) > 0.f; }
inline bool canCrawl(const Creature &c) { return canSneak(c) && fx(c, FxCrawl) > 0.f; }
// 2.2.20 (the player on 2.2.19: "I'm getting the other skill points from the other actions way too fast"): what each
// deed is worth toward its general tree's next point (SkillTree.h practiceFor: 360 for the first point, so about
// 15-20 minutes of focused play at the ~20 a minute these give; notes2220\pacing.md has the table). Passive
// things (walking, riding, sailing, sitting) give a fraction of the focused ones. 2.2.19's values in brackets.
namespace pace {
// Movement, per block travelled (on foot ~10 blocks a second, so a minute's run is ~600 blocks).
constexpr float Foot = .012f;      // (.06)
constexpr float Sneak = .03f;      // (.09)
constexpr float Climb = .08f;      // (.35)
constexpr float Swim = .05f;       // (.20)
constexpr float Glide = .015f;     // (.05)
constexpr float Ride = .004f;      // (.03)
constexpr float Sail = .003f;      // (.04)
constexpr float MovePerSecond = .4f; // never more Movement than this a second (speed boosts, falls, launches)
// Exploration.
constexpr float Underground = .008f; // per block walked where the surface map cannot chart (.02)
constexpr float Zone = 1.5f;         // a newly charted zone, the first ChartedFull of one sweep (5, first 20)
constexpr int ChartedFull = 10;
constexpr float ZoneMore = .1f;      // each zone beyond them (a map's sweep) (.5)
// Survival.
constexpr float Hurt = 20.f;         // a whole health bar of damage taken (60)
constexpr float RestPerSecond = .04f; // sitting or asleep, out of combat (.25)
constexpr float Meal = 2.f;          // a meal or a drink (5)
// Combat.
constexpr float Blow = .2f, Critical = .3f; // a landed blow on an enemy (.8 / 1.2)
constexpr float Dodge = .5f;         // a dash or a roll in a fight (1.5)
constexpr float Parry = 2.f;         // a landed parry (6)
constexpr float Kill = 1.5f, BossKill = 15.f, KeeperKill = 30.f; // (3 / 25 / 50)
// Crafting & Gathering.
constexpr float Strike = .08f;       // a pick strike on ore (.4)
constexpr float Ore = 1.2f;          // an ore voxel broken out (3)
constexpr float Gather = 1.5f;       // a plant or mineral picked up (4)
constexpr float Fish = 8.f;          // a landed fish (15)
constexpr float Craft = 3.f, CraftPer5Levels = .6f; // a craft (8 + 2 per 5 item levels)
// Trade & Social.
constexpr float DealShare = .35f;    // of SkillTree.h dealPractice's 2.2.19 worth (3 + 2 log10(copper))
constexpr float Chat = 1.2f;         // a conversation, once a minute for the same person (3)
constexpr float Rumour = 4.f;        // a rumour lead heard (8)
constexpr float GuildJob = 15.f;     // a guild job handed in (30)
constexpr float Mission = 20.f;      // an Alpha mission finished (40)
// Any tree: practice beyond this much in a rolling minute is damped (the gain falls as SoftPerMinute over the
// minute's total, so a flood of hits from a wide spell or a mining frenzy counts about as its square root).
constexpr double SoftPerMinute = 30.0;
}
// Guild Favor (Trade & Social): a handed-in job now and then counts twice toward the guild rank.
inline void practice(const Creature &c, int what, float amount);
inline int guildCredit(const Creature &c)
{
    practice(c, PracticeTrade, pace::GuildJob); // 2.2.19: a guild job handed in is Trade & Social practice
    const float favor = fx(c, FxGuildFavor);
    if (favor <= 0.f) return 1;
    return 1 + (float(std::rand()) / float(RAND_MAX) < (favor < .9f ? favor : .9f) ? 1 : 0);
}
// Gossip (Trade & Social): leads one teller shares with the traveler in a day.
inline int leadsPerDay(const Creature &c) { return 1 + (int)(fx(c, FxRumors) + .5f); }

// 2.2.19 (the player: "you should get movement xp while you run around, crafting and gathering xp you get from
// obviously crafting and gathering. I want all of them to improve as you play the game"): practice toward a
// general tree's next point (SkillTree.h generalEarned turns it into points on a growing curve). Only a
// creature that keeps a book (the local player) practises; every other call is a no-op, so the hooks can sit
// in shared code. The book's practice is bookkeeping, so a const creature may still practise.
inline void practice(const Creature &c, int what, float amount)
{
    if (what < 0 || what >= PracticeCount || !(amount > 0.f) || !c.m_playerData) return;
    if (c.m_entityData.hostilityType != HostilityPlayer) return;
    Book &b = const_cast<Creature &>(c).m_playerData->skills;
    float add = amount < 5000.f ? amount : 5000.f;
    // 2.2.20: a tree's practice beyond pace::SoftPerMinute in the last minute counts for less.
    const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    double &recent = b.paceRecent[what];
    double &at = b.paceAt[what];
    if (at > 0.0 && now > at) recent *= std::exp(-(now - at) / 60.0);
    at = now;
    if (recent > pace::SoftPerMinute) add = float(double(add) * pace::SoftPerMinute / recent);
    recent += double(add);
    b.xp[what] = b.xp[what] + add < 1.e9f ? b.xp[what] + add : 1.e9f;
}
// A conversation is worth a little Trade & Social practice (once a minute for the same person).
inline void chatted(const Creature &c, int with, int clock)
{
    if (!c.m_playerData || !with) return;
    Book &b = const_cast<Creature &>(c).m_playerData->skills;
    if (b.lastTalkId == with && clock - b.lastTalkAt >= 0 && clock - b.lastTalkAt < 60000) return;
    b.lastTalkId = with;
    b.lastTalkAt = clock;
    practice(c, PracticeTrade, pace::Chat);
}

} // namespace skill_tree
} // namespace cube
