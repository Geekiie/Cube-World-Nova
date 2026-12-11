#pragma once
// Patch 748: what a drunk potion does (ElixirItems.h has the bottles and recipes).
//
// A working potion is a buff of the drinker's own (Creature::m_buffs, type FirstBuff + kind, strength 1,
// source and target the drinker), so it needs no new field, packet or save layout: the host grants it when
// it sees the drink finish (TravelRemedies.inl, the same watch as the remedies), publishes it as a
// BuffPacket and repeats that every four seconds for a late observer; Creature::setBuff takes it on every
// peer; every peer's buff loop counts it down and drops it (WorldUpdate.cpp). Several potions work at once,
// one of each kind; a second bottle of a kind starts its time again.
//
// Where each acts:
//   Antidote    venom::dose refuses a new poison and setBuff and advance() drop a carried one
//   Fireward    ward() in World::attackCreature (a fire blow, a fire trap) and the hot-ground burn
//   Frostward   ward() for a frost blow; advance() clears a slow on every peer
//   Ironhide    Creature::armor(), Spellward: Creature::resistance() (read on whoever judges the blow)
//   Might, Swiftness, Hawkeye: the skill book's channels on the drinker's own process (addFx)
#include "cube/ElixirItems.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/BulletPacket.h"
#include "cube/FoeTelegraph.h"
#include "cube/SkillTreeBook.h"
#include <string>

namespace cube {
class World;
struct ServerUpdates;
namespace elixir {
constexpr unsigned char FirstBuff = 220; // 220..227, beside the remedies' 217 and the meal's 218
static_assert(FirstBuff + Count <= 237, "the potion buffs stay clear of the other custom buff types");

inline int buffKind(int type) { return type >= FirstBuff && type < FirstBuff + Count ? type - FirstBuff : -1; }
inline int durationMs(int k) { return k >= 0 && k < Count ? sorts[k].seconds * 1000 : 0; }
// Milliseconds a potion still works on this creature (0 when it does not).
inline int left(const Creature &who, int k)
{
    for (const auto &b : who.m_buffs)
        if (b.type == FirstBuff + k) return b.timeRemaining > 0 ? b.timeRemaining : 0;
    return 0;
}
inline bool active(const Creature &who, int k) { return !who.m_buffs.empty() && left(who, k) > 0; }
inline float armorScale(const Creature &who) { return active(who, Ironhide) ? HideScale : 1.f; }
inline float resistScale(const Creature &who) { return active(who, Spellward) ? HideScale : 1.f; }

// The drinker's share of the skill book's channels (fx is Book::fx; SkillTreeView.inl, each frame).
inline void addFx(const Creature &who, float *fx)
{
    using namespace skill_tree;
    if (!fx || who.m_buffs.empty()) return;
    if (active(who, Might)) fx[FxDamage] += MightBonus;
    if (active(who, Swiftness)) fx[FxRunSpeed] += SwiftBonus;
    if (active(who, Hawkeye)) fx[FxCritChance] += HawkBonus;
}

// What the blow now being judged is made of (a tell::Stuff), set round World::attackCreature by the
// scripted strikes that know it (FoeTelegraph.inl, FoeArts.inl); -1 when the caller did not say. A blow
// said to be of neither fire nor frost is still its dealer's own nature (an ember golem's fist burns).
inline int &blowStuff()
{
    static int stuff = -1;
    return stuff;
}
// A creature whose own blows are fire or frost, by its race and then its name.
inline int nature(const Creature &c)
{
    const auto &e = c.m_entityData;
    if (e.hostilityType == HostilityPlayer) return tell::NoStuff;
    switch (e.race) {
    case RaceFireBeetle: case RaceHellDemon: case RaceEmberGolem: case RaceCinderHart: return tell::Fire;
    case RaceSnowGolem: case RaceYeti: case RaceSnowRunner: return tell::Frost;
    default: break;
    }
    const int named = tell::stuffByName(e.name, tell::NoStuff);
    return named == tell::Fire || named == tell::Frost ? named : int(tell::NoStuff);
}
// The share of a blow's damage a ward lets through (1 with no ward against it). A blow with no attacker
// that counts as magical is a fire trap's jet.
inline float ward(const Creature &target, const Creature *attacker, bool magical, const BulletPacket *shot)
{
    if (target.m_buffs.empty()) return 1.f;
    const bool fire = active(target, Fireward), frost = active(target, Frostward);
    if (!fire && !frost) return 1.f;
    int stuff = blowStuff();
    if (stuff != tell::Fire && stuff != tell::Frost) {
        if (shot && shot->element == ElementFire) stuff = tell::Fire;
        else if (!attacker) stuff = magical ? int(tell::Fire) : int(tell::NoStuff);
        else stuff = nature(*attacker);
    }
    return (stuff == tell::Fire && fire) || (stuff == tell::Frost && frost) ? WardShare : 1.f;
}
// Hot ground (the lava burn of WorldUpdate.cpp).
inline float groundWard(const Creature &walker) { return active(walker, Fireward) ? WardShare : 1.f; }

// The open bag's title: what works and for how long, at most two named ("Antidote 2:41, Might 3:05 +1").
inline std::wstring benefitText(const Creature &who)
{
    std::wstring text;
    int shown = 0, more = 0;
    for (int k = 0; k < Count; ++k) {
        const int ms = left(who, k);
        if (ms <= 0) continue;
        if (shown == 2) { ++more; continue; }
        const int seconds = (ms + 999) / 1000;
        if (!text.empty()) text += L", ";
        text += sorts[k].brief;
        text += L" " + std::to_wstring(seconds / 60) + (seconds % 60 < 10 ? L":0" : L":") + std::to_wstring(seconds % 60);
        ++shown;
    }
    if (more) text += L" +" + std::to_wstring(more);
    return text;
}

// Host (Elixirs.inl, compiled with WorldUpdate.cpp): a finished drink, and the potions' step beside the
// remedies' for every traveler on every peer.
void grant(World &, Creature &, int kind, ServerUpdates &, bool uncork = true);
void advance(World &, Creature &, int milliseconds, ServerUpdates &);
} }
