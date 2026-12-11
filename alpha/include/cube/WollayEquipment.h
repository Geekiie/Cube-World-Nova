#pragma once
#include "cube/Item.h"
#include <cmath>

namespace cube { namespace wollay {

enum GearStat { Damage, Armor, Resistance, Health, Haste, Critical, Regeneration, GearStatCount };

inline bool comparesEquipment(const Item &item)
{
    return (item.category >= ItemCategoryWeapon && item.category <= ItemCategoryRing) ||
           item.category == ItemCategoryHeadgear;
}

// Values and differences use the same displayed tenth, including percentage points.
inline int gearTenths(const Item &item, GearStat stat)
{
    float value = 0;
    switch (stat) {
    case Damage: if (item.category == ItemCategoryWeapon) value = item.weaponDamage(); break;
    case Armor: value = item.armor(); break;
    case Resistance: value = item.resistance(); break;
    case Health: value = item.hp(); break;
    case Haste: value = 100.f * item.tempo(); break;
    case Critical: value = 100.f * item.critical(); break;
    case Regeneration: value = item.regeneration(); break;
    default: break;
    }
    return static_cast<int>(std::round(value * 10.f));
}

inline GearStat mainGearStat(const Item &item)
{
    if (item.category == ItemCategoryWeapon) return Damage;
    if (gearTenths(item, Armor)) return Armor;
    if (gearTenths(item, Health)) return Health;
    if (gearTenths(item, Critical)) return Critical;
    return Haste;
}
} }
