// Spawn describes a creature to be created by a zone.
#include "cube/Spawn.h"
#include <cstring>

#include "cube/Behavior.h"
#include "cube/RaceIds.h"
#include "cube/DefaultBlocks.h"
#include "cube/World.h"

namespace cube {

// Spawn defaults to a proximity radius of 200, hostility 1, race 4 and level 1, with no behavior or schedule.
Spawn::Spawn()
    : spawnRadius(200.0f),
      hostilityType(HostilityEnemy),
      race(RaceGoblinMale),
      classType(ClassNone),
      specialization(SpecializationFirst),
      level(1),
      respawnTimeRemaining(0),
      deathDay(0),
      activeFrom(0),
      activeUntil(0),
      creatureId(0),
      unknown050(0),
      rotation(0.0f),
      rarity(ItemRarityWhite),
      speechExpression(0),
      questZone(-1, -1, 0),
      unused06c(-1),
      frontierDuty(frontier::Duty::Native),
      m_behavior(0),
      summonAppearanceMode(SummonSelectedRace),
      unused10c8(-1),
      generationKey(0),
      missionResident(false)
{
    name[0] = 0;
}

void Spawn::setName(const char *title)
{
    constexpr size_t capacity=sizeof(Creature::EntityData::name);
    static_assert(sizeof(name)>=capacity);
    fullTitle=std::strlen(title)>=capacity ? title : "";
    strncpy_s(name,capacity,title,_TRUNCATE);
}

Spawn::~Spawn()
{
    if (m_behavior)
        delete m_behavior;
}

}
