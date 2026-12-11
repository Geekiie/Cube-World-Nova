// 2.2.19 the mage's four schools (the player: "Add more mage classes though. Add an earth mage type and an electric
// mage type"). Alpha's mage has two specializations, fire (0) and water (1); Nova adds earth (2) and electric
// (3), chosen at character creation (the Class row steps through the four) and in the skill book (a class
// master changes it, as Alpha's two). The specialization byte is saved and sent as Alpha's is, so an old
// save loads unchanged and an old build shows an earth or electric mage as a fire one.
//
// Earth and electric spells fly on Alpha's fire abilities (wand firebolt, fireball, the fire swirl...); the
// projectile's element (BulletPacket element 3 or 4) gives them their own look, impact, sound and on-hit
// effect: earth staggers and throws harder, electric arcs on to a second foe. Water keeps Alpha's water
// abilities (and heals). Header only, no World.
#pragma once
#include "cube/BulletPacket.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "plasma/Vector.h"

namespace cube {
namespace mage {

constexpr int SchoolCount = 4;

// The specializations a class offers, in the order the creation panel and the book show them.
inline int specCount(int classType) { return classType == ClassMage ? SchoolCount : 2; }
inline int specAt(int classType, int index)
{
    const int n = specCount(classType);
    index %= n;
    if (index < 0) index += n;
    return index; // the numbers are the order (fire, water, earth, electric)
}
inline int specIndex(int classType, int spec) { return spec >= 0 && spec < specCount(classType) ? spec : 0; }

inline bool earth(const Creature::EntityData &e) { return e.classType == ClassMage && e.specialization == SpecializationEarth; }
inline bool electric(const Creature::EntityData &e) { return e.classType == ClassMage && e.specialization == SpecializationElectric; }
// Whether the caster casts Alpha's water abilities (water drop, splash, swirl...) rather than the fire ones.
inline bool waterCarrier(const Creature::EntityData &e) { return e.specialization == SpecializationWater; }

// The element of a caster's spells (0 for a creature that is neither a mage nor a runekeeper, as Alpha).
inline int elementOf(const Creature::EntityData &e)
{
    if (e.classType != ClassMage && e.classType != ClassRunekeeper)
        return 0;
    if (e.specialization == SpecializationWater)
        return ElementWater;
    if (e.classType == ClassMage && e.specialization == SpecializationEarth)
        return ElementEarth;
    if (e.classType == ClassMage && e.specialization == SpecializationElectric)
        return ElementElectric;
    return ElementFire;
}
// For effects drawn by the specialization (rays, swirls, the hands' glow): the element it stands for.
inline int elementOfSpec(int classType, int spec)
{
    if (spec == SpecializationWater) return ElementWater;
    if (classType == ClassMage && spec == SpecializationEarth) return ElementEarth;
    if (classType == ClassMage && spec == SpecializationElectric) return ElementElectric;
    return ElementFire;
}

inline const wchar_t *schoolName(int spec)
{
    switch (spec) {
    case SpecializationWater: return L"Water";
    case SpecializationEarth: return L"Earth";
    case SpecializationElectric: return L"Lightning";
    default: return L"Fire";
    }
}
inline const wchar_t *specName(int classType, int spec)
{
    if (classType != ClassMage) return L"";
    switch (spec) {
    case SpecializationWater: return L"Water Mage";
    case SpecializationEarth: return L"Earth Mage";
    case SpecializationElectric: return L"Lightning Mage";
    default: return L"Fire Mage";
    }
}

// The element's spell colours: the core, the body and the rim of Alpha's spiral (fire red to orange, water
// blue as Alpha; earth umber to moss; electric white-violet to ice blue).
inline void palette(int element, plasma::Vector<4, float> &inner, plasma::Vector<4, float> &middle,
                    plasma::Vector<4, float> &outer)
{
    switch (element) {
    case ElementWater:
        inner = plasma::Vector<4, float>(0.0f, 0.0f, 1.0f, 1.0f);
        middle = plasma::Vector<4, float>(0.0f, 0.25f, 1.0f, 1.0f);
        outer = plasma::Vector<4, float>(0.25f, 0.5f, 1.0f, 1.0f);
        break;
    case ElementEarth:
        inner = plasma::Vector<4, float>(0.36f, 0.24f, 0.12f, 1.0f);
        middle = plasma::Vector<4, float>(0.55f, 0.42f, 0.26f, 1.0f);
        outer = plasma::Vector<4, float>(0.52f, 0.58f, 0.30f, 1.0f);
        break;
    case ElementElectric:
        inner = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
        middle = plasma::Vector<4, float>(0.62f, 0.78f, 1.0f, 1.0f);
        outer = plasma::Vector<4, float>(0.62f, 0.42f, 1.0f, 1.0f);
        break;
    default:
        inner = plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f);
        middle = plasma::Vector<4, float>(1.0f, 0.25f, 0.0f, 1.0f);
        outer = plasma::Vector<4, float>(1.0f, 0.5f, 0.0f, 1.0f);
        break;
    }
}
// A swirl's two colours (Alpha's red to yellow, blue to pale blue).
inline void swirlColors(int element, plasma::Vector<4, float> &start, plasma::Vector<4, float> &end)
{
    switch (element) {
    case ElementWater:
        start = plasma::Vector<4, float>(0.0f, 0.1f, 1.0f, 1.0f);
        end = plasma::Vector<4, float>(0.5f, 0.7f, 1.0f, 1.0f);
        break;
    case ElementEarth:
        start = plasma::Vector<4, float>(0.34f, 0.24f, 0.14f, 1.0f);
        end = plasma::Vector<4, float>(0.70f, 0.62f, 0.44f, 1.0f);
        break;
    case ElementElectric:
        start = plasma::Vector<4, float>(0.55f, 0.35f, 1.0f, 1.0f);
        end = plasma::Vector<4, float>(0.9f, 0.97f, 1.0f, 1.0f);
        break;
    default:
        start = plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f);
        end = plasma::Vector<4, float>(1.0f, 1.0f, 0.0f, 1.0f);
        break;
    }
}

}
}
