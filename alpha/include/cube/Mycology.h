#pragma once
// The Mushroom Woods ecology (2.2.8, notes228/mushroom-content.md).
//
// The player: "Make mushroom enemies and drops and recipes and stuff for it too." The Mushroom Woods
// (wollay::Mushroom lands) had only Alpha's insect guards, hornets, bark beetles and bumblebees.
// Six creatures of their own now live there, each on a native Alpha rig (so every joint, walk
// swing, attack pose and death burst is Alpha's) with a body of its own drawn on the client:
//
//   Sporeling         frog rig      common    shy, hops in little groups; spores
//   Cap Crawler       bark beetle   common    slow beetle under a red cap shell, shells up; cap slice
//   Thread Stalker    wolf rig      uncommon  stands as a cluster of pale caps, lunges when a traveler
//                                             comes close (poisoning ambush), settles again later; thread
//   Puffcap Bloater   slime rig     uncommon  puffs bitter spores when struck, bursts into a poison
//                                             cloud when it dies; spore sac
//   Glowcap Moth      midge rig     rare      a small glowing swarm on the evening, harmless; gills
//   Elder Myconid     golem rig     rare      a walking mushroom giant, slow and very tough, exhales a
//                                             ring of spores in a fight; heartwood
//
// Their parts and the two woodland forage caps feed seven recipes (three stews, an antidote, a
// glowcap lantern, a mycelium mantle and a spore bomb), each learnt the first time its key
// ingredient is in the bag (RecipeLore.h learnHeld), and the heartwood and thread are smith
// stock (SmithTempers.h). Every identity is new and appended: creatures carry Tag in questZone[2],
// items carry Mark+index in Item::modifier on existing Alpha categories, so no save layout,
// packet or older item changes. Spawns are appended after every other actor of a zone.
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include "cube/CreatureRarity.h"
#include "cube/ClassKin.h"
#include "Nova.h"
#include <set>
#include <string>

namespace cube {
class World; class Creature; class Zone; struct Spawn; struct ServerUpdates; struct Formula;
namespace mycology {
// 'MY': the creature tag (questZone[2]) and the item mark (Item::modifier). The low four bits
// are the species, bit 4 marks a stalker standing disguised, bit 5 a bloater that has burst.
constexpr int Tag = 0x4d590000, Mark = 0x4d590000;
constexpr int Hidden = 0x10, Burst = 0x20, BombTag = Tag | 0x0f00, BombSpent = BombTag | 1;
enum Species { Hopper, Crawler, Stalker, Bloater, Moth, Elder, SpeciesCount };
enum Goods {
    Spores, CapSlice, Thread, SporeSac, Gills, Heartwood, Button, Chanterelle, MaterialCount,
    ButtonStew = MaterialCount, CrawlerStew, GillChowder, Antidote, Lantern, Mantle, SporeBomb, GoodsCount
};
// Body part bits (the same order as field_bodies::Part).
enum Part { PHead, PBody, PHand, PFoot, PTail, PWing, PHair, PShoulder, PartCount };
constexpr unsigned H = 1u << PHead, B = 1u << PBody, N = 1u << PHand, F = 1u << PFoot, T = 1u << PTail,
                   W = 1u << PWing, S = 1u << PShoulder;

struct Kind {
    const char *name; int rig; rarity::Tier tier; int levelBonus, group; Goods drop; const char *slug;
    unsigned parts; float scale;
};
inline constexpr Kind kinds[SpeciesCount] = {
    {"Sporeling", RaceFrog, rarity::Common, 0, 3, Spores, "sporeling-hopper", H | B | F | N, .82f},
    {"Cap Crawler", RaceBarkBeetle, rarity::Common, 0, 2, CapSlice, "cap-crawler", H | F, 1.05f},
    {"Thread Stalker", RaceWolf, rarity::Uncommon, 1, 1, Thread, "mycelium-stalker", H | B | F | N | T, 1.08f},
    {"Puffcap Bloater", RaceGreenSlime, rarity::Uncommon, 0, 2, SporeSac, "puffcap-bloater", B, 1.3f},
    {"Glowcap Moth", RaceMidge, rarity::Rare, 0, 4, Gills, "glowcap-moth", H | B | F | W, .78f},
    {"Elder Myconid", RaceGolem, rarity::Rare, 3, 1, Heartwood, "elder-myconid", H | B | F | N | S, 1.22f},
};

inline int kind(int tag)
{
    return (tag & 0xffff0000) == Tag && (tag & 0xff00) == 0 && (tag & 15) < SpeciesCount ? tag & 15 : -1;
}
inline bool hidden(int tag) { return kind(tag) == Stalker && (tag & Hidden); }
// Hoppers and moths never start a fight; a stalker does not while it stands disguised. All of
// them still defend themselves when struck (Alpha's aggro on hit).
inline bool peaceful(int tag)
{
    const int k = kind(tag);
    return k == Hopper || k == Moth || hidden(tag);
}

// ---- Items ---------------------------------------------------------------------------------
inline Item goods(int n)
{
    Item i;
    if (n < 0 || n >= GoodsCount) return i;
    i.modifier = Mark + n;
    if (n < MaterialCount) { i.category = ItemCategoryMaterial; i.id = 194; return i; }
    switch (n) {
    case ButtonStew: i.category = ItemCategoryConsumable; i.id = ConsumableGinsengSoup; i.level = 2; break;
    case CrawlerStew: i.category = ItemCategoryConsumable; i.id = ConsumableMushroomSpit; i.level = 4;
        i.rarity = ItemRarityGreen; break;
    case GillChowder: i.category = ItemCategoryConsumable; i.id = ConsumableGlowcapBroth; i.level = 6;
        i.rarity = ItemRarityBlue; break;
    case Antidote: i.category = ItemCategoryConsumable; i.id = ConsumableLifePotion; i.level = 3; break;
    case Lantern: i.category = ItemCategoryLamp; i.id = LampLamp; i.material = ItemMaterialIron; i.level = 5;
        i.rarity = ItemRarityGreen; break;
    case Mantle: i.category = ItemCategoryShoulder; i.id = 0; i.material = ItemMaterialLinen; i.level = 6;
        i.rarity = ItemRarityGreen; break;
    case SporeBomb: i.category = ItemCategoryConsumable; i.id = ConsumableBomb; i.level = 4; break;
    }
    return i;
}
// 2.2.15: the calling whose kin (ClassKin.h) of the mantle this item is; 0 for the goods
// themselves, -1 for anything else.
inline int kinCalling(const Item &i)
{
    if (i.modifier < unsigned(Mark) || i.modifier >= unsigned(Mark + GoodsCount)) return -1;
    return kin::calling(i, goods(int(i.modifier - unsigned(Mark))));
}
inline int itemIndex(const Item &i)
{
    return kinCalling(i) >= 0 ? int(i.modifier - unsigned(Mark)) : -1;
}
// Forage that regrows after picking (guild::renewable).
inline bool forage(const Item &i)
{
    const int n = itemIndex(i);
    return n == Button || n == Chanterelle;
}
inline bool sporeBomb(const Item &i) { return itemIndex(i) == SporeBomb; }

inline const wchar_t *name(const Item &i)
{
    static constexpr const wchar_t *names[GoodsCount] = {
        L"Rust spores", L"Cap slice", L"Mycelium thread", L"Puffcap spore sac", L"Glowing gills",
        L"Myconid heartwood", L"Woodcap button", L"Amber chanterelle",
        L"Woodcap Stew", L"Crawler Cap Stew", L"Glowgill Chowder", L"Spore Antidote", L"Glowcap Lantern",
        L"Myceliweave Mantle", L"Spore Bomb"};
    const int n = itemIndex(i);
    switch (n >= 0 ? kinCalling(i) : 0) {
    case ClassWarrior: return L"Capshell Pauldrons";
    case ClassMage: return L"Myceliweave Shawl";
    case ClassRogue: return L"Myceliweave Cowl";
    default: break;
    }
    return n >= 0 ? names[n] : nullptr;
}
// The tooltip's line of plain description (what the thing is, never what to do with it).
inline const wchar_t *lore(const Item &i)
{
    static constexpr const wchar_t *lines[GoodsCount] = {
        L"A pinch of rust-brown spores in a papery husk. They drift up at the faintest breath.",
        L"A thick, springy slice of mushroom shell, red speckled with cream. It smells of rain on bark.",
        L"Pale threads of mycelium, finer than silk and far tougher than they look.",
        L"A puffball's leathery sac, still swollen with bitter yellow dust.",
        L"Thin ribbed gills that glow a soft blue-green long after dark.",
        L"The dense core of an old walking mushroom, ringed like a tree and heavy as oak.",
        L"A small, firm brown cap that grows in clusters on the mossy floor of the mushroom woods.",
        L"A funnel of golden-orange flesh with a faint smell of apricots.",
        L"A thick brown stew of woodcap buttons, simmered until the broth turns dark and earthy.",
        L"Chunks of crawler cap stewed with golden chanterelles. Rich, red and peppery.",
        L"A creamy chowder flecked with glowing gill, faintly luminous in the bowl.",
        L"A cloudy amber draught that tastes of bitter bark.",
        L"A little lantern of woven thread around a bundle of glowing gills. Its light is cool and steady.",
        L"Shoulder wraps of felted mycelium, light and soft, that never quite lose the smell of the woods.",
        L"A wax-sealed puffball packed tight with bitter spores. It hums faintly when shaken."};
    const int n = itemIndex(i);
    if (n >= 0 && kinCalling(i) == ClassWarrior)
        return L"Shoulder plates faced with cured cap shell, red speckled with cream, laced on with mycelium.";
    return n >= 0 ? lines[n] : nullptr;
}
// Model slot of an item (inventory icon and ground drop), or -1. The mantle keeps Alpha's linen
// shoulder model so it sits on the shoulders like every other worn piece.
inline int model(const Item &i)
{
    static constexpr const char *files[GoodsCount] = {
        "myco-item-spores.cub", "myco-item-cap-slice.cub", "myco-item-thread.cub", "myco-item-spore-sac.cub",
        "myco-item-gills.cub", "myco-item-heartwood.cub", "myco-item-button.cub", "myco-item-chanterelle.cub",
        "myco-item-button-stew.cub", "myco-item-crawler-stew.cub", "myco-item-gill-chowder.cub",
        "myco-item-antidote.cub", "myco-item-lantern.cub", nullptr, "myco-item-spore-bomb.cub"};
    const int n = itemIndex(i);
    if (n < 0 || !files[n]) return -1;
    static int cache[GoodsCount];
    static bool ready = false;
    if (!ready) { for (int &c : cache) c = -2; ready = true; }
    if (cache[n] == -2) cache[n] = nova::modelSlot("zz-nova-fieldcraft", files[n], -1);
    return cache[n];
}
// Copper per piece, or -1 for the native price rule (food by what it restores, gear by level).
inline int price(const Item &i)
{
    constexpr int values[MaterialCount] = {5, 6, 14, 14, 30, 90, 3, 5};
    const int n = itemIndex(i);
    if (n >= 0 && n < MaterialCount) return values[n];
    if (n == Lantern) return 60 + int(i.level) * 3;
    return -1;
}
// Base healing of the three stews before level and rarity (Item.cpp baseNourishment). The
// regeneration follows the Alpha dish they are served as (soup and spit 1.5, broth 2.5).
inline float nourishment(const Item &i)
{
    switch (itemIndex(i)) {
    case ButtonStew: return 220.f;  // three forage buttons, campfire
    case CrawlerStew: return 290.f; // a cap slice, a button and a chanterelle, campfire (green)
    case GillChowder: return 310.f; // glowing gills, two chanterelles and spores, campfire (blue)
    default: return 0.f;
    }
}

// The recipes and the ingredient whose first holding teaches each one.
struct Use { int goods, quantity; };
struct Recipe { int result, bench; Use uses[3]; bool flask; int key; };
// bench: Workstation values (Formula.h): 1 water, 6 loom, 8 workbench, 9 campfire.
inline constexpr Recipe recipes[] = {
    {ButtonStew, 9, {{Button, 3}, {-1, 0}, {-1, 0}}, false, Button},
    {CrawlerStew, 9, {{CapSlice, 1}, {Button, 1}, {Chanterelle, 1}}, false, CapSlice},
    {GillChowder, 9, {{Gills, 1}, {Chanterelle, 2}, {Spores, 1}}, false, Gills},
    {Antidote, 1, {{SporeSac, 1}, {Chanterelle, 1}, {-1, 0}}, true, SporeSac},
    {Lantern, 8, {{Gills, 2}, {Thread, 1}, {-1, 0}}, false, Gills},
    {Mantle, 6, {{Thread, 3}, {CapSlice, 2}, {-1, 0}}, false, Thread},
    {SporeBomb, 8, {{SporeSac, 1}, {Spores, 2}, {-1, 0}}, false, SporeSac},
};
inline const Recipe *recipeFor(int result)
{
    for (const auto &r : recipes) if (r.result == result) return &r;
    return nullptr;
}

// ---- Bodies (client drawing) --------------------------------------------------------------
// Model slot of one body part of a species, or -1. Resolved once per species and part.
inline int bodySlot(int k, int part)
{
    static int cache[SpeciesCount][PartCount + 1];
    static bool ready = false;
    if (!ready) { for (auto &row : cache) for (int &v : row) v = -2; ready = true; }
    if (k < 0 || k >= SpeciesCount || part < 0 || part > PartCount) return -1;
    int &v = cache[k][part];
    if (v == -2) {
        static const char *const names[PartCount] = {"head", "body", "hand", "foot", "tail", "wing", "hair", "shoulder"};
        if (part == PartCount) // the stalker's standing disguise
            v = k == Stalker ? nova::modelSlot("zz-nova-fieldcraft", "myco-stalker-guise.cub", -1) : -1;
        else
            v = (kinds[k].parts & (1u << part))
                ? nova::modelSlot("zz-nova-fieldcraft", std::string("myco-body-") + kinds[k].slug + "-" + names[part] + ".cub", -1)
                : -1;
    }
    return v;
}
// Swaps in the species' own parts where the native rig draws one (Animation.cpp, right after
// field_bodies::dress). A disguised stalker keeps its disguise model and nothing else.
template <class Sprites, class SpriteT>
inline void dressBody(int tag, Sprites &manager, SpriteT *&head, SpriteT *&hair, SpriteT *&chest, SpriteT *&hands,
                      SpriteT *&feet, SpriteT *&tail, SpriteT *&wings, SpriteT *&shoulders)
{
    const int k = kind(tag);
    if (k < 0 || hidden(tag)) return;
    (void)hair;
    auto swap = [&](SpriteT *&sprite, int part) {
        const int id = bodySlot(k, part);
        if (sprite && id >= 0)
            if (SpriteT *own = manager.sprite(id)) sprite = own;
    };
    swap(head, PHead);
    swap(chest, PBody);
    swap(hands, PHand);
    swap(feet, PFoot);
    swap(tail, PTail);
    swap(wings, PWing);
    swap(shoulders, PShoulder);
}

// ---- Host and generation (Mycology.inl, compiled with Fieldcraft.cpp) -----------------------
// Mushroom Woods zones: creature groups and forage, appended after every other actor.
void populate(World &, Zone &, int recordLevel, bool open);
// Per-species look, skills and multipliers after World::equip (WorldGeneration's spawn loop).
void dress(Spawn &);
// The species' own behaviour, host only, every creature step (WorldUpdate.cpp).
void step(World &, Creature &, int milliseconds, ServerUpdates &, std::set<Zone *> &);
// Death drops and the bloater's burst (guild::spoil). True when the creature is one of ours.
bool drop(World &, Creature &victim, Creature *owner, std::set<Zone *> *);
// A thrown spore bomb (WorldUpdate.cpp bomb creation) and its burst (the bomb's death).
void armBomb(Creature &bomb, const Creature &thrower);
void burstBomb(World &, Creature &bomb, ServerUpdates &, std::set<Zone *> &);
// A forage cap at a cave shelf (TownDepths.cpp, the spore-kiln floors).
void sprout(Zone &, int x, int y, int z, int goods);
// Formula for a crafted result (World::findFormula).
bool formula(const Item &, Formula &);
}
}
