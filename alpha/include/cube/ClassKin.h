#pragma once
// 2.2.15 (recipes-names): class kin of Nova's crafted gear.
//
// The player (2.2.14): "I'm a ranger but for some reason I was given a warrior crafting recipe when I got
// hollowbark knotted bark." A specimen part, guild trophy or mushroom part taught its pattern to
// every traveler, so a ranger holding a Hollowbark Toad's bark learnt the Alder Shield.
//
// Now a pattern that only some callings can wear (Item::fitsClass, the rule the tooltip and the
// equip check use: warrior swords/axes/maces/shields and iron, ranger bows/crossbows/boomerangs
// and linen, mage staffs/wands/bracelets and silk, rogue daggers/fists/longswords and cotton,
// runekeeper maces/staffs and linen) is taught to other callings as its kin: the same pattern
// made in that calling's gear, from the same ingredients. Neck, ring, food, potion and lamp
// patterns fit everyone and are taught as they are.
//
// Identity: a kin keeps the base pattern's modifier, level and rarity and changes only category,
// id and material, so (modifier, category, id, material) still names exactly one item. Saved
// base items and recipes are unchanged.
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/CreatureIds.h"
#include "cube/Formula.h"
#include <string>

namespace cube { namespace kin {

constexpr int callings[] = {ClassWarrior, ClassRanger, ClassMage, ClassRogue, ClassRunekeeper};
constexpr int CallingCount = 5;
inline int callingSlot(int cls)
{
    for (int n = 0; n < CallingCount; ++n) if (callings[n] == cls) return n;
    return -1;
}

inline bool gear(const Item &i)
{
    return i.category == ItemCategoryWeapon || i.category == ItemCategoryChest || i.category == ItemCategoryHands ||
           i.category == ItemCategoryFeet || i.category == ItemCategoryShoulder;
}
inline bool armour(const Item &i) { return gear(i) && i.category != ItemCategoryWeapon; }

// The pattern as a traveler of this calling would make it (the base itself when it fits).
inline Item of(const Item &base, int cls)
{
    if (!gear(base) || base.fitsClass(cls) || callingSlot(cls) < 0) return base;
    Item k = base;
    if (armour(base)) {
        k.material = static_cast<unsigned char>(cls == ClassWarrior ? ItemMaterialIron :
                                                cls == ClassMage ? ItemMaterialSilk :
                                                cls == ClassRogue ? ItemMaterialCotton : ItemMaterialLinen);
        return k;
    }
    int id = WeaponSword, material = ItemMaterialIron;
    switch (cls) {
    case ClassWarrior: id = base.id == WeaponBoomerang ? WeaponAxe : WeaponSword; break;
    case ClassRanger: id = base.id == WeaponMace ? WeaponCrossbow : WeaponBow; material = ItemMaterialWood; break;
    case ClassMage:
        if (base.id == WeaponShield) { id = WeaponBracelet; material = ItemMaterialSilver; }
        else { id = base.id == WeaponMace ? WeaponStaff : WeaponWand; material = ItemMaterialWood; }
        break;
    case ClassRogue: id = base.id == WeaponShield ? WeaponFist : base.id == WeaponMace ? WeaponLongsword : WeaponDagger; break;
    case ClassRunekeeper:
        if (base.id == WeaponShield) id = WeaponMace;
        else { id = WeaponStaff; material = ItemMaterialWood; }
        break;
    }
    k.id = static_cast<unsigned char>(id);
    k.material = static_cast<unsigned char>(material);
    return k;
}

// The calling whose kin of base this item is: 0 for the base itself, -1 for anything else.
inline int calling(const Item &i, const Item &base)
{
    if (i.category == base.category && i.id == base.id && i.material == base.material) return 0;
    if (!gear(base)) return -1;
    for (int cls : callings) {
        if (base.fitsClass(cls)) continue;
        const Item k = of(base, cls);
        if (i.category == k.category && i.id == k.id && i.material == k.material) return cls;
    }
    return -1;
}

// The word a kin is called by (each differs from the bases' own nouns, so no kin shares a name
// with a base pattern).
inline const wchar_t *noun(const Item &k)
{
    if (k.category == ItemCategoryWeapon) {
        switch (k.id) {
        case WeaponSword: return L"Sword";
        case WeaponAxe: return L"Axe";
        case WeaponMace: return L"Mace";
        case WeaponBow: return L"Bow";
        case WeaponCrossbow: return L"Crossbow";
        case WeaponStaff: return L"Staff";
        case WeaponWand: return L"Wand";
        case WeaponBracelet: return L"Bracelet";
        case WeaponDagger: return L"Dagger";
        case WeaponFist: return L"Knuckles";
        case WeaponLongsword: return L"Longsword";
        default: return L"Blade";
        }
    }
    const bool iron = k.material == ItemMaterialIron, silk = k.material == ItemMaterialSilk,
               cotton = k.material == ItemMaterialCotton;
    switch (k.category) {
    case ItemCategoryChest: return iron ? L"Mail" : silk ? L"Robe" : cotton ? L"Doublet" : L"Tunic";
    case ItemCategoryHands: return iron ? L"Gauntlets" : silk ? L"Handwraps" : cotton ? L"Bracers" : L"Gloves";
    case ItemCategoryFeet: return iron ? L"Sabatons" : silk ? L"Slippers" : cotton ? L"Shoes" : L"Treads";
    case ItemCategoryShoulder: return iron ? L"Pauldrons" : silk ? L"Shawl" : cotton ? L"Cowl" : L"Mantle";
    default: return L"";
    }
}
inline std::wstring name(const wchar_t *stem, const Item &k, bool lowerNoun = false)
{
    std::wstring word = noun(k);
    if (lowerNoun && !word.empty() && word[0] >= L'A' && word[0] <= L'Z') word[0] = wchar_t(word[0] - L'A' + L'a');
    return std::wstring(stem) + L" " + word;
}

// Alpha's bench for the kin's kind: iron and the bracelet at the anvil, wooden weapons at the
// workbench, cloth at the loom.
inline Workstation bench(const Item &k)
{
    if (k.category == ItemCategoryWeapon)
        return k.material == ItemMaterialWood ? WorkstationWorkbench : WorkstationAnvil;
    return k.material == ItemMaterialIron ? WorkstationAnvil : WorkstationLoom;
}

} }
