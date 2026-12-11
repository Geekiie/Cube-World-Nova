#pragma once
#include "cube/World.h"

namespace cube::wollay {
inline bool witnessedVictory(World &world, Creature &owner, Creature &pet, Creature &enemy)
{
    const auto offset = plasma::Vector<3,float>(pet.m_entityData.position - enemy.m_entityData.position);
    if (offset.squaredLength() < 20.f * 20.f)
        return world.interactionLine(pet.sightPosition(), enemy.sightPosition(), 20.f);
    // A traveling pet can stand beside an archer or mage and see a great
    // beast fall beyond melee range. Rock, buildings and distance hide it.
    const auto fromOwner = plasma::Vector<3,float>(pet.m_entityData.position - owner.m_entityData.position);
    return enemy.isBoss() && fromOwner.squaredLength() <= 8.f * 8.f &&
           world.interactionLine(pet.sightPosition(), enemy.sightPosition(), 56.f);
}
}
