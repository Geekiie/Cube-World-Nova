#pragma once
// 2.2.18 (FEEDBACK DUNGEONS J; the player: "I wanted these dungeons to have completely new unique bosses based on their
// biome, not just a reused asset. And there should be at least 5 unique bosses for each biome"; "For being called
// glowworm grotto, there were no worms anywhere. Just slimes and bats."): the lookups over DungeonBosses.h.
//
// - Which of a kept biome's five bosses keeps a town's floor (bossFor: by town and floor, so the same biome under
//   another town or at another depth meets another of the five).
// - Which roster creature stands at a floor spawn (foeFor: by the spawn's swarm / hunter / brute slot, cycling
//   through every roster creature of that role).
// - Who a creature is, on any peer: its synced name (15 characters, unique over the tables) on a town-depth actor
//   or a boss's summon (bodyOf).
// - The appearance a body is drawn with (shape, host at spawn): its box, part seats and scales from the generator,
//   the parts it does not have hidden, and no worn gear (its parts are its own). The Alpha people of a roster keep
//   their race's appearance and gear.
// Host and client; no rand(), nothing saved (a floor's spawns keep their slots and order).
#include "cube/DungeonBosses.h"
#include "cube/PackHunt.h"
#include "cube/DungeonBodyFit.h" // patch 753
#include "cube/TownDepths.h"
#include "cube/EndlessTower.h" // 2.2.40: its guardians fight with these moves
#include "cube/SpriteIds.h"
#include "cube/Creature.h"
#include "cube/Equipment.h"
#include "cube/ItemIds.h"
#include "cube/CreatureIds.h"
#include <algorithm>
#include <cstring>
#include <type_traits>
#include <string>
#include <unordered_map>

namespace cube { namespace dungeon_bosses {

// The biome row of a DeepFloors.h theme index, or null (a retired or older theme keeps its 2.2.17 cast).
inline const Biome *biomeOf(int look)
{
    if (look < 0) return nullptr;
    for (const auto &b : biomes)
        if (b.look == look) return &b;
    return nullptr;
}

inline unsigned mixKey(unsigned a, unsigned b)
{
    unsigned h = a * 2654435761u ^ (b + 0x9e3779b9u + (a << 6) + (a >> 2));
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    return h;
}

// The boss keeping floor `floor` of the town `key` (deep_floors::townKey) when its theme is `look`.
inline const Boss *bossFor(int look, unsigned key, int floor)
{
    const Biome *b = biomeOf(look);
    if (!b) return nullptr;
    return &bosses[b->bossFirst + mixKey(key, unsigned(floor * 977 + look)) % 5u];
}

// The roster creature for a floor spawn of the swarm (0), hunter (1) or brute (2) slot; `n` varies it (each
// spawn's own index), so a floor shows every creature of that role. Null when the theme has no roster.
// 2.2.19 (notes2219\rosters.md): a biome has 8-14 kinds with a duty each (DungeonBosses.h Role). Slot 1 ("hunter")
// is any mid-line duty (hunters, ranged, casters, support, guards, ambushers) and slot 2 a brute or guard, so the old
// wanderers, patrols and nests meet the whole roster; slot 3 (Elite: elites and mini-bosses, side hoards) and slots
// 4-8 (Ranged, CasterRole, Support, Guard, Ambusher: the post groups) ask for that duty itself, falling back to the
// mid-line pool, then to any kind.
inline bool fills(int slot, int role)
{
    switch (slot) {
    case Swarm: return role == Swarm;
    case Hunter:
        return role == Hunter || role == Ranged || role == CasterRole || role == Support || role == Guard || role == Ambusher;
    case Brute: return role == Brute || role == Guard;
    default: return role == slot;
    }
}
inline const Body *foeFor(int look, int slot, int n)
{
    const Biome *b = biomeOf(look);
    if (!b || !b->foeCount) return nullptr;
    auto pickOf = [&](int want) -> const Body * {
        int matching = 0;
        for (int i = 0; i < b->foeCount; ++i)
            if (fills(want, foes[b->foeFirst + i].role)) ++matching;
        if (!matching) return nullptr;
        int pick = int(unsigned(n * 7 + slot) % unsigned(matching));
        for (int i = 0; i < b->foeCount; ++i)
            if (fills(want, foes[b->foeFirst + i].role) && pick-- == 0) return &foes[b->foeFirst + i];
        return nullptr;
    };
    // 2.2.225 (the player, again: Glowworm Grotto "has more fish and aquatic enemies than worms or glowworms"): its
    // roster is mostly eels, crabs, jellies and anglers, so six spawns in ten there are its glowworms instead (the
    // Great Glowworm for a brute's or guard's place), the rest drawn as before. Elites keep their own picks.
    if (b->look == 11 && slot != Elite) {
        const unsigned h = (unsigned(n) * 2654435761u) ^ (unsigned(slot) * 40503u);
        if ((h >> 7) % 10u < 6u) {
            const bool big = slot == Brute || slot == Guard || (h >> 3) % 7u == 0u;
            const char *want = big ? "Great Glowworm" : "Glowworm";
            for (int i = 0; i < b->foeCount; ++i) {
                const char *name = foes[b->foeFirst + i].foe.name;
                int k = 0;
                while (want[k] && name[k] == want[k]) ++k;
                if (!want[k] && !name[k]) return &foes[b->foeFirst + i];
            }
        }
    }
    if (const Body *f = pickOf(slot)) return f;
    if (slot > Brute)
        if (const Body *f = pickOf(slot == Elite ? int(Brute) : int(Hunter))) return f;
    return &foes[b->foeFirst + unsigned(n) % b->foeCount];
}

// A boss's summon carries this tag (it is no town actor: never a keeper, a clear or a guild count).
constexpr int SummonTag = town_depths::SummonMark; // 'DBS' | slot in the low byte (unused)

inline std::string key15(const char *name)
{
    std::size_t n = 0;
    while (n < 15 && name[n]) ++n;
    return std::string(name, n);
}
struct Index {
    std::unordered_map<std::string, const Body *> body;
    std::unordered_map<std::string, const Boss *> boss;
};
inline const Index &index()
{
    static const Index made = [] {
        Index i;
        for (const auto &b : bosses) { i.body[key15(b.body.foe.name)] = &b.body; i.boss[key15(b.body.foe.name)] = &b; }
        for (const auto &f : foes) i.body[key15(f.foe.name)] = &f;
        return i;
    }();
    return made;
}
inline const Body *bodyNamed(const char *name)
{
    if (!name || !name[0]) return nullptr;
    const auto &i = index().body;
    auto it = i.find(key15(name));
    return it == i.end() ? nullptr : it->second;
}
inline const Boss *bossNamed(const char *name)
{
    if (!name || !name[0]) return nullptr;
    const auto &i = index().boss;
    auto it = i.find(key15(name));
    return it == i.end() ? nullptr : it->second;
}
// The original generated row describes a troll-shaped model. Retain its
// table slot, encounter role, contact box and lookup for existing saves.
inline bool goblinBrute(const Body *b)
{
    return b && b->base && std::strcmp(b->base,"den-goblin-brute")==0;
}
inline int spawnRace(const Body &b) { return goblinBrute(&b)?RaceGoblinMale:b.foe.race; }
inline void seatBrute(Creature::Appearance &a)
{
    a.headModel=SpriteGoblinHeadM03;
    a.chestModel=SpriteBody2Slot0;
    a.handsModel=SpriteGoblinHand;
    a.feetModel=SpriteFoot;
    a.headPosition={0.f,1.25f,4.55f};
    a.chestPosition={0.f,-.45f,-2.1f};
    a.handsPosition={6.85f,1.50f,2.65f};
    a.feetPosition={3.15f,.16f,-7.50f};
    a.headScale=.74f; a.chestScale=.72f; a.handsScale=.756f; a.feetScale=.731f;
    a.appearanceFlags|=1<<AppearanceFlagUnarmored;
}
// The body a creature wears, from its synced tag and name (a themed floor's actor or a boss's summon).
inline const Body *bodyOf(const plasma::Vector<3, int> &home, int race, const char *name)
{
    const int tag = home[2];
    if (!town_depths::combatActor(tag) && (tag & ~0xff) != SummonTag && tag != endless_tower::KeeperTag) return nullptr;
    const Body *b = bodyNamed(name);
    return b && (b->foe.race==race || (race==RaceGoblinMale && goblinBrute(b))) ? b : nullptr;
}
inline const Body *bodyOf(const Creature &c)
{
    const auto &d = c.m_entityData;
    return bodyOf(d.questZone, d.race, d.name);
}
// The boss record of a creature (host: the fight; both: loot, plates), only for a floor keeper.
inline const Boss *bossOf(const Creature &c)
{
    const auto &d = c.m_entityData;
    // 2.2.40: an Endless Tower guardian (EndlessTower.h) is one of these bosses too.
    if (!town_depths::townSentinel(d.questZone[2]) && d.questZone[2] != endless_tower::KeeperTag) return nullptr;
    const Boss *b = bossNamed(d.name);
    return b && b->body.foe.race == d.race ? b : nullptr;
}

// Patch 753: a table body's measured row (DungeonBodyFit.h: its footprint, whether its head and chest are one trunk).
inline const Fit &fitOf(const Body &b)
{
    const Boss *boss = bossNamed(b.foe.name);
    return boss && &boss->body == &b ? bossFit[boss - bosses] : foeFit[&b - foes];
}
// Patch 753 (the player, 2026-12-11: "the voxels on this boss are glitching out because they're intersecting with other
// voxels that're a part of his body, so it doesn't know which to render on top"): a body's parts are all cut from
// one sculpt at one scale, so wherever a head sinks into its chest with the walk, or a chest rises past its feet,
// their flush sides lie in one plane and the picture flickers between the two. Alpha never has two parts of one
// size (its head is 1.01, its feet 0.98); each part here is likewise a touch larger than the chest, by its own
// amount, so one of two flush sides is always in front. A trunk head keeps the chest's scale: it never moves on it.
constexpr float HeadOver = 1.010f, TailOver = 1.012f, HandsOver = 1.014f, FeetOver = 1.018f, ShoulderOver = 1.022f;
// The appearance a body is drawn with (its own parts are swapped in by VariantBodies.h on the client).
inline void shape(const Body &b, Creature::Appearance &a, Equipment *gear)
{
    const Shape &s = b.shape;
    if (!s.own) return;
    auto v = [](const float (&f)[3]) { return plasma::Vector<3, float>(f[0], f[1], f[2]); };
    a.size = v(s.size);
    a.headPosition = v(s.head);
    a.chestPosition = v(s.chest);
    a.handsPosition = v(s.hands);
    a.feetPosition = v(s.feet);
    a.tailPosition = v(s.tail);
    a.wingsPosition = v(s.wings);
    a.headScale = s.headScale * (fitOf(b).trunk ? 1.f : HeadOver);
    a.chestScale = s.chestScale;
    // Plain slime recolors use the original 12x12x8 Alpha chest and its seating.
    // The roster's size still controls encounter scale. Bespoke slime-rig bosses keep their own parts.
    if (b.base && std::strncmp(b.base, "den-", 4) == 0 && std::strstr(b.base, "-slime")) {
        a.chestScale = 1.5f;
        a.chestPosition = plasma::Vector<3,float>(0.f,0.f,0.f);
    }
    a.handsScale = s.handsScale * HandsOver;
    a.feetScale = s.feetScale * FeetOver;
    a.tailScale = s.tailScale * TailOver;
    a.wingScale = s.wingScale;
    a.shoulderModelScale = s.shoulderScale * ShoulderOver;
    a.chestRotation = 0.f;
    a.tailRotation = 0.f;
    a.feetRotation = 0.f;
    a.wingsRotation = s.wingsRotation;
    a.handsRotation = plasma::Vector<3, float>(0.f, 0.f, 0.f);
    // A drawn part keeps a model (the race's own where it has one, else an Alpha part of that kind): the client
    // swaps its own part in, and draws nothing while that part is still loading. A part it lacks is hidden.
    auto keep = [&](auto &model, unsigned bit, int fallback) {
        if (s.parts & bit) { if (model < 0) model = static_cast<std::remove_reference_t<decltype(model)>>(fallback); }
        else model = SpriteNone;
    };
    keep(a.headModel, PHead, SpriteTrollHead);
    keep(a.chestModel, PBody, SpriteTrollBody);
    keep(a.handsModel, PHand, SpriteTrollHand);
    keep(a.feetModel, PFoot, SpriteTrollFoot);
    keep(a.tailModel, PTail, SpriteWolfTail);
    keep(a.wingsModel, PWing, SpriteBatHand);
    keep(a.shoulderModel, PShoulder, SpriteTrollArm);
    a.hairModel = SpriteNone;
    if(goblinBrute(&b))seatBrute(a);
    if(const auto r=pack_hunt::rat(b.foe.name))pack_hunt::seat(a,pack_hunt::width(r));
    if (gear) *gear = Equipment();
}
template <class S> inline void shapeSpawn(const Body &b, S &spawn)
{
    if(goblinBrute(&b))spawn.race=RaceGoblinMale;
    shape(b,spawn.appearance,&spawn.equipment);
}

// 2.2.19: an Alpha person's weapons for its duty (a goblin archer's bow, a crypt shieldbearer's sword and shield, a
// shaman's staff), over World::equip's roll (no rand(): its armour and item modifiers stay). Only races that hold
// weapons (not hand- or bite-attack bodies); kitMaterial is the blade's (bone for the dead, obsidian for a dead knight).
template <class S> inline void kit(const Body &b, S &s)
{
    if (!b.kit || b.kit >= KitCount || b.shape.own) return;
    if (s.appearance.appearanceFlags & ((1 << AppearanceFlagHandAttacks) | (1 << AppearanceFlagBiteAttack))) return;
    auto &R = s.equipment.weaponRight;
    auto &L = s.equipment.weaponLeft;
    const int blade = b.kitMaterial ? b.kitMaterial : ItemMaterialIron;
    auto arm = [&](decltype(R) &item, int id, int material) {
        item.category = ItemCategoryWeapon;
        item.id = static_cast<decltype(item.id)>(id);
        item.material = static_cast<decltype(item.material)>(material);
        item.level = static_cast<decltype(item.level)>((std::max)(1, int(s.level)));
    };
    auto bare = [&](decltype(R) &item) {
        item.category = ItemCategoryNone;
        item.id = WeaponSword;
    };
    switch (b.kit) {
    case KitArcher: s.classType = ClassRanger; s.specialization = SpecializationSniper; arm(R, WeaponBow, ItemMaterialWood); bare(L); break;
    case KitCrossbow: s.classType = ClassRanger; s.specialization = SpecializationSniper; arm(R, WeaponCrossbow, ItemMaterialWood); bare(L); break;
    case KitThrower: s.classType = ClassRanger; s.specialization = SpecializationScout; arm(R, WeaponBoomerang, ItemMaterialWood); bare(L); break;
    case KitFireMage: s.classType = ClassMage; s.specialization = SpecializationFire; arm(R, WeaponStaff, ItemMaterialWood); bare(L); break;
    case KitWaterMage: s.classType = ClassMage; s.specialization = SpecializationWater; arm(R, WeaponWand, ItemMaterialWood); bare(L); break;
    case KitWarlock: s.classType = ClassMage; s.specialization = SpecializationFire; arm(R, WeaponBracelet, ItemMaterialSilver); arm(L, WeaponBracelet, ItemMaterialSilver); break;
    case KitWand: s.classType = ClassMage; s.specialization = SpecializationFire; arm(R, WeaponWand, ItemMaterialWood); bare(L); break;
    case KitShield: s.classType = ClassWarrior; s.specialization = SpecializationGuardian; arm(R, WeaponSword, blade); arm(L, WeaponShield, ItemMaterialIron); break;
    case KitTwoHand: s.classType = ClassWarrior; s.specialization = SpecializationBerserker; arm(R, WeaponGreataxe, blade); bare(L); break;
    case KitDual: s.classType = ClassWarrior; s.specialization = SpecializationBerserker; arm(R, WeaponSword, blade); arm(L, WeaponAxe, blade); break;
    case KitRogue: s.classType = ClassRogue; s.specialization = SpecializationAssassin; arm(R, WeaponDagger, blade); arm(L, WeaponDagger, blade); break;
    case KitBrawler: s.classType = ClassRogue; s.specialization = SpecializationNinja; arm(R, WeaponFist, ItemMaterialIron); arm(L, WeaponFist, ItemMaterialIron); break;
    default: break;
    }
}
// 2.2.19: an elite (tier 1) or a side hoard's mini-boss (tier 2) is tougher than its kin, and a guard sturdier
// (host at spawn). Health is raised toward a ceiling so the Alpha giant rigs (2,500 already) stay as they were.
template <class S> inline void temper(const Body &b, S &s)
{
    auto &m = s.multipliers;
    if (b.tier >= 2) {
        m.hp = (std::max)(m.hp, (std::min)(m.hp * 3.2f, 2600.f));
        m.damage *= 1.4f;
        m.armor += 1.5f;
        m.resistance += 1.5f;
    } else if (b.tier == 1) {
        m.hp = (std::max)(m.hp, (std::min)(m.hp * 2.f, 1600.f));
        m.damage *= 1.25f;
        m.armor += .75f;
        m.resistance += .75f;
    }
    if (b.role == Guard) {
        m.hp = (std::max)(m.hp, (std::min)(m.hp * 1.35f, 2600.f));
        m.armor *= 1.6f;
    }
}

}}
