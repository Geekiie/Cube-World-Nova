#pragma once
// Patch 752 (the player: "instead of having the power rating that dictates if you're a high enough level to use gear,
// just make it a level cap instead and remove the power rating"): how a thing's level is written and coloured.
// Worn and wielded gear asks its own level of whoever puts it on (Item::requiredLevel, Creature::canEquipItem);
// food, potions and every other levelled thing ask nothing and only state their level.
#include "cube/Creature.h"
#include "cube/Item.h"
#include <string>

namespace cube { namespace gear_level {

struct Tone { float r, g, b; };

// The name colours of the country's creatures (GameController.cpp, the bars over their heads): red four or more
// levels above the viewer, orange one to three above, blue from the viewer's own level down to three below,
// white four or more below.
inline Tone tone(int level, int viewer)
{
    const int difference = level - viewer;
    if (difference >= 4) return {1.f, .23f, .22f};
    if (difference >= 1) return {1.f, .65f, .16f};
    if (difference >= -3) return {.34f, .69f, 1.f};
    return {1.f, 1.f, 1.f};
}

// A piece of gear against the traveler who would wear it; white for a thing that asks no level.
inline Tone tone(const Item &item, const Creature &viewer)
{
    const int need = item.requiredLevel();
    return need ? tone(need, viewer.gearLevel()) : Tone{1.f, 1.f, 1.f};
}

inline bool tooHigh(const Item &item, const Creature &viewer) { return item.requiredLevel() > viewer.gearLevel(); }

// "Requires Level 3" for worn and wielded gear, "Level 3" for any other levelled thing.
inline std::wstring line(const Item &item)
{
    const int need = item.requiredLevel();
    return need ? L"Requires Level " + std::to_wstring(need) : L"Level " + std::to_wstring(int(item.level));
}

// A levelled thing's name in a list row or beside the pointer: "Iron Sword  Lvl 3".
inline std::wstring tag(const Item &item)
{
    return item.scalesWithLevel() ? L"  Lvl " + std::to_wstring(int(item.level)) : std::wstring();
}

}}
