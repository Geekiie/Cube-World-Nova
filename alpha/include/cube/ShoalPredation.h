#pragma once
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/WollaySwim.h"

namespace cube { namespace angling {
inline bool naturalPredator(const Creature &hunter,int prey)
{
    if (prey<0 || prey==Leviathan || hunter.m_entityData.hostilityType!=HostilityEnemy ||
        schoolKind(hunter.m_entityData.questZone[2])>=0) return false;
    const int race=hunter.m_entityData.race;
    if (prey==Sky) return race==RaceOwl || race==RaceSeagull;
    return race==RacePiranha || race==RaceShark || race==RaceMawFish;
}
inline bool smellsShoal(const Creature &hunter,const Creature &fish)
{
    const int kind=schoolKind(fish.m_entityData.questZone[2]);
    if (kind<0 || hunter.m_entityData.hostilityType!=HostilityEnemy) return true;
    if (!naturalPredator(hunter,kind) || hunter.m_shoalFedMs>0) return false;
    const plasma::Vector<3,float> offset(fish.m_entityData.position-hunter.m_entityData.position);
    return std::abs(offset[2])<5.f && offset.squaredLength()<100.f;
}
} }
