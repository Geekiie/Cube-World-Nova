#pragma once
// 2.2.15 (the player: "bring in and improve on the weapon builder system, like where you place the cubes
// on the weapon and the spirit cubes ... I haven't been able to find that anywhere in any of the
// villages"). Alpha's customization bench (StaticObjectCustomizationBench, VoxelWidget) stood in the
// smithy of a town's native outskirts (WorldGeneration placeSprite, PlacementSmithy colour 0,0,127)
// and its adapter (ClassAdapter, the adaption panel) in an outskirts hall of its own. Revision-7
// towns build no native outskirts (House.cpp generateHouse returns early), so neither existed in a
// new world outside the crown city's artificer lot.
//
// Revision 7 (organic::active) and not a hamlet (a hamlet has no forge): the ward forge keeps a
// customization bench inside its open bay, front left, beside the door. In a market town, city or
// seat the forge's bench also adapts gear (Alpha's adaption: a piece is brought up to its owner's
// level for platinum coins, once). The bench object carries Tag (| AdaptFlag) in unused38; the
// rule is fixed by the town plan, so client and server agree and no packet changes.
//
// Patch 744 (the player, 2026-12-11: "I think I remember seeing a blacksmith that didn't have the weapon customizer
// station in the building. Fix that. All blacksmiths should have that station."): every forge keeps one, not
// the ward forge alone: each street forge (the armourer's and the weaponsmith's, OrganicFrontage.inl
// smithyBench), the Royal Armourer's smithy in a capital's citadel (CapitalCastle.inl smithBench) and the
// road smithy of a relay stop (WollayCrown.cpp furnishRingHouses; cubes and spirits only).
//
// The mechanics and the item record stay Alpha's: a cube of the weapon's own material or a spirit
// cube is set onto a free face of the model (Item::addSpirit, at most 16, 32 two-handed); every
// set cube adds a tenth of a level to the piece's stats (Item.cpp, level + spiritCount * 0.1) and a
// spirit adds its element to combo strikes (World.cpp hit: fire damage, unholy damage and healing,
// ice damage and a slow, wind damage and a sprint). Spirit cubes fit a piece of level n from n/2
// to p. Only weapons take cubes (Alpha refused the rest with a voice); Nova also refuses arrows,
// the iron pickaxe and the torch, which are tools, and any piece without a model to work on.
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include <algorithm>
#include <cmath>
#include <climits>

namespace cube {
namespace bench {
constexpr int Tag = 0x42454E00;   // "BEN" | flags: a Nova customization bench (Zone::Object::unused38)
constexpr int AdaptFlag = 1;      // this bench also adapts gear (market towns and up)
// Patch 725 (the player, of the fletching table on the guild hall's loft: "This table upstairs has no collision. Can you
// make this table upstairs the weapon modification station to add cubes and stuff"): that table is a real
// customization bench now (TownGuildHall.cpp furnishHall), drawn with its own fletcher's-bench model.
constexpr int HallFlag = 2;       // the guild hall's loft bench
inline bool is(int tag) { return (unsigned(tag) & 0xFFFFFF00u) == unsigned(Tag); }
inline bool adapts(int tag) { return is(tag) && (tag & AdaptFlag) != 0; }
// The bench in the ward forge, as built (WollayWard wardHouses: forge (76,47), half 9 x 10, its
// open front at v=37): six blocks left of the door and four in from the front, clear of the
// anvil (79,45), the furnace (79,55), the workbench (70,53), the door aisle and the delivery
// stops at (75..76,43..45). Rotation 1 faces it into the room (+u), as the ward's stools.
constexpr int WardU = 70, WardV = 41, WardRotation = 1;

enum Element { Fire, Unholy, Ice, Wind, ElementCount };
inline int element(int material)
{
    return material >= ItemMaterialFireSpirit && material <= ItemMaterialWindSpirit ? material - ItemMaterialFireSpirit : -1;
}
inline bool spirit(const Item &i) { return i.category == ItemCategoryMaterial && i.id == MaterialItemSpirit && element(i.material) >= 0; }
inline bool cube(const Item &i) { return i.category == ItemCategoryMaterial && i.id == MaterialItemCube; }
inline const wchar_t *elementName(int e)
{
    static const wchar_t *const names[] = {L"Fire", L"Unholy", L"Ice", L"Wind"};
    return e >= 0 && e < ElementCount ? names[e] : L"";
}
// What a set spirit does in a strike made with a combo (World.cpp hit).
inline const wchar_t *elementEffect(int e)
{
    static const wchar_t *const effects[] = {
        L"Combo strikes burn for extra damage.",
        L"Combo strikes hurt a little more and heal the wielder.",
        L"Combo strikes hurt a little more and slow the foe.",
        L"Combo strikes hurt a little more and quicken the wielder."};
    return e >= 0 && e < ElementCount ? effects[e] : L"";
}
// The bag tooltip's line for a spirit cube (LootLedger hint).
inline const wchar_t *spiritLore(int material)
{
    static const wchar_t *const lore[] = {
        L"A cube of bottled flame, as elite beasts carry. Set into a weapon at a smith's bench, it makes combo strikes burn.",
        L"A cube of cold green shadow, as elite beasts carry. Set into a weapon at a smith's bench, its strikes drink a little life back.",
        L"A cube of frost that never melts, as elite beasts carry. Set into a weapon at a smith's bench, its strikes slow the foe.",
        L"A cube of restless air, as elite beasts carry. Set into a weapon at a smith's bench, its strikes quicken the wielder."};
    const int e = element(material);
    return e >= 0 ? lore[e] : nullptr;
}
// Why a piece cannot be worked at the bench, or nullptr when it can (hasModel: the sprite manager
// has a model for it).
inline const wchar_t *refusal(const Item &i, bool hasModel)
{
    if (i.category == ItemCategoryNone) return L"Nothing to work.";
    if (i.category != ItemCategoryWeapon) return L"Only weapons take cubes.";
    if (i.id == WeaponArrow || i.id == WeaponArrows) return L"Arrows are too slight to take a cube.";
    if (i.id == WeaponIronPickaxe || i.id == WeaponTorch) return L"A tool, not a weapon: it takes no cubes.";
    if (i.spiritCount < 0 || i.spiritCount > Item::SpiritCapacity) return L"This piece's work can't be read.";
    if (!hasModel) return L"This piece has no shape the bench can work.";
    return nullptr;
}
// Spirit cubes fit a piece from half its level up to its own (patch 752; Alpha: from two power bands below the
// piece's up to its own, which half the level takes in up to about level 100).
inline int lowestSpiritLevel(const Item &piece) { return (std::max)(1, int(piece.level) / 2); }
inline bool spiritFits(const Item &piece, const Item &s) { return s.level >= lowestSpiritLevel(piece) && s.level <= (std::max)(1, int(piece.level)); }

// Alpha's adaption (AdaptionWidget getCost and GameController's Adapt button): for each level the
// piece lacks, 2 * 2^((rarity - 1 + its level) / 4) platinum coins; it takes the owner's level and
// the adapted flag, which the adaption then refuses.
inline bool adaptable(const Item &i)
{
    return i.category == ItemCategoryWeapon || i.category == ItemCategoryShoulder || i.category == ItemCategoryHands ||
           i.category == ItemCategoryChest || i.category == ItemCategoryFeet || i.category == ItemCategoryNeck ||
           i.category == ItemCategoryRing;
}
inline int adaptionCost(const Item &item, int ownerLevel)
{
    if(ownerLevel<=item.level)return 0;
    if(item.level<1 || ownerLevel>SHRT_MAX)return -1;
    const double per=std::floor(std::exp2((int(item.rarity)-1+item.level)*.25)*2.);
    const int steps=ownerLevel-item.level;
    if(!std::isfinite(per) || per<1. || per>INT_MAX/steps)return -1;
    return int(per)*steps;
}
inline const wchar_t *adaptRefusal(const Item &i, int ownerLevel)
{
    if (i.category == ItemCategoryNone) return L"Nothing to adapt.";
    if (!adaptable(i)) return L"Only weapons, armour, amulets and rings are adapted.";
    if (i.flags & (1 << ItemFlagAdapted)) return L"Already adapted: made or fitted for its owner once.";
    if (i.level >= ownerLevel) return L"Already a match for its owner.";
    if (adaptionCost(i,ownerLevel)<0) return L"This fitting exceeds a full platinum purse.";
    return nullptr;
}
inline bool fit(Item &item,int ownerLevel,int &purse) {
    if(adaptRefusal(item,ownerLevel))return false;
    const int cost=adaptionCost(item,ownerLevel);
    if(cost<=0 || purse<cost)return false;
    purse-=cost;item.level=short(ownerLevel);item.flags|=1<<ItemFlagAdapted;
    return true;
}
}
}
