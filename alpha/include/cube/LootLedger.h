#pragma once
#include "cube/Item.h"
#include <set>
namespace cube {
class World; class Creature; class Zone;
// What a found material is for. Every gathered or looted material that Nova
// places keeps its saved identity (category, id, material, modifier); this
// ledger only classifies it for the town smith, the trade window and the
// tooltip line under the item's name.
namespace loot {
enum Tier { NoTier=0, Common=1, Uncommon=2, Rare=3, Prized=4 };
// The broad kind of work a town blacksmith can do with the material.
enum Family { NoFamily=0, Ore, Gem, Hide, Bone, Crystal, Fibre, Essence, Herb };
// smith: a town blacksmith takes it (the identities smithy:: keys on:
// specimen parts, guild trophies, ore and gem nuggets, iron cubes).
struct Material { int tier=NoTier, family=NoFamily; bool smith=false; };
Material classify(const Item &);
// Smith tier: 0 for anything a blacksmith does not take (herbs, trade goods, gear).
inline int smithTier(const Item &item) {
    const auto m=classify(item);
    return m.smith ? m.tier : NoTier;
}
const wchar_t *tierName(int tier);
const wchar_t *familyName(int family);
// One short tooltip line saying what the material is for, or nullptr.
const wchar_t *hint(const Item &);
// Copper per piece at a trade window, or -1 to keep the native price.
int tradeValue(const Item &);

// Death-drop rates (one chance in N). Before 2.2.3 an ordinary armed enemy
// dropped a worn piece one time in 4 and a rolled weapon or armour one time
// in 10 (about one kill in three left gear). Elites (tinted), boss races and
// vases keep the old odds.
constexpr int OrdinaryWornGearChance=14, OrdinaryRolledGearChance=30;
constexpr int EliteRolledGearChance=10, PetFoodChance=50;
// Coins replace part of the gear value: the native coin roll is multiplied by
// CoinBonusPercent / 100 for ordinary enemies.
constexpr int CoinBonusPercent=150;
// Kill trophies and specimen parts no longer fall from every kill.
constexpr int TrophyChance=4, SpecimenChance=3;
// Smith materials a boss race or an elite leaves: boss gems, elite metal.
void spoils(World &, Creature &victim, Creature *owner, std::set<Zone *> *changed);
}
}
