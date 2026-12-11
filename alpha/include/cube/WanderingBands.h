#pragma once
// Wandering humanoid bands (World::populateZone), revision-7 living worlds (2.2.9).
//
// Alpha gives every open zone one band at its centre: a leader of one of thirteen
// humanoid races, chosen uniformly (two of them, Witch and Wizard, are casters), half
// of them hostile, walking a 20-point loop across the whole zone with up to three
// followers. Each member's class is drawn by World::equip, so one hostile humanoid in
// four is also a mage in purple silk with a staff. Wild fauna, by contrast, is thinned
// by Alpha itself (a quarter of the cells empty, two grass cells in three become
// harvestable plants, hostile wildlife sleeps from midnight to six), so on the open
// meadow the zone-wide humanoid band, roaming at all hours, is the encounter a
// traveler meets most, and about a third of its members are casters
// (notes229/ambushes.md has the measured table).
//
// Revision 7 keeps every rand() draw of populateZone in its old order and only
// reinterprets what was drawn:
//  * race: the drawn value picks with weights, casters 2 against 6 for each other race
//    (Witch/Wizard bands 15% -> 6%);
//  * presence: a hostile band holds its zone one time in three, a friendly travelling
//    band two times in three (seeded by the zone, the slots stay, at zero radius);
//  * classes: a hostile band's mage-class members of non-caster races take up bow
//    (linen) or sword and shield (iron), decided by the creature id;
//  * the starter meadow: a hostile band within StarterSafeRadius of the first town is
//    a friendly travelling party instead, so a level-1 start is never jumped by one.
#include "cube/WollayLands.h"
#include "cube/RaceIds.h"
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/CreatureIds.h"
#include "cube/Spawn.h"

namespace cube { namespace bands {

constexpr int StarterSafeRadius = 900;

inline int race(unsigned draw)
{
    static const int races[13] = {RaceElfMale, RaceDwarfMale, RaceOrcMale, RaceGoblinMale, RaceLizardmanMale,
                                  RaceUndeadMale, RaceHumanMale, RaceFrogmanMale, RaceGnobold, RaceGnoll,
                                  RaceSpikeCreature, RaceWitch, RaceWizard};
    // 11 x 6 + 2 x 2 = 70 shares.
    unsigned roll = draw % 70u;
    for (int i = 0; i < 13; ++i) {
        const unsigned share = i >= 11 ? 2u : 6u;
        if (roll < share) return races[i];
        roll -= share;
    }
    return races[0];
}

inline bool caster(int race) { return race == RaceWitch || race == RaceWizard; }

inline bool starterSafe(int x, int y)
{
    const long long dx = (long long)x - wollay::StarterX, dy = (long long)y - wollay::StarterY;
    return dx * dx + dy * dy < (long long)StarterSafeRadius * StarterSafeRadius;
}

inline bool kept(unsigned seed, int zoneX, int zoneY, bool hostile)
{
    const unsigned h = wollay::landHash(seed ^ 0x62616e64u, zoneX, zoneY);
    return hostile ? (h >> 5) % 3u == 0u : (h >> 5) % 3u != 0u;
}

// A hostile band member that equip() made a mage: a ranger with a bow in linen, or a
// warrior with sword and shield in iron (no rand() draw; the creature id decides).
inline void unrobe(Spawn &s, long long id)
{
    if (s.hostilityType != HostilityEnemy || caster(s.race) || s.classType != ClassMage) return;
    const bool archer = ((unsigned long long)id >> 1) & 1u;
    s.classType = archer ? ClassRanger : ClassWarrior;
    s.specialization = 0;
    s.equipment.weaponRight.category = ItemCategoryWeapon;
    s.equipment.weaponRight.id = archer ? WeaponBow : WeaponSword;
    s.equipment.weaponRight.material = archer ? ItemMaterialWood : ItemMaterialIron;
    s.equipment.weaponLeft.category = archer ? ItemCategoryNone : ItemCategoryWeapon;
    s.equipment.weaponLeft.id = archer ? WeaponSword : WeaponShield;
    s.equipment.weaponLeft.material = archer ? 0 : ItemMaterialIron;
    s.equipment.weaponLeft.level = s.equipment.weaponRight.level;
    Item *worn[] = {&s.equipment.chest, &s.equipment.shoulder, &s.equipment.hands, &s.equipment.feet};
    for (Item *piece : worn)
        if (piece->category != ItemCategoryNone && piece->material == ItemMaterialSilk)
            piece->material = archer ? ItemMaterialLinen : ItemMaterialIron;
}

} }
