#pragma once
#include "cube/Creature.h"
#include "cube/MoonBond.h"
#include "cube/Fieldcraft.h"
#include "cube/WollayEcology.h"

#include <set>

namespace cube { class Zone; class World; struct ServerUpdates; }
namespace cube::wollay {
void updateCompanionBond(World &,Creature &pet,int elapsed,ServerUpdates *,std::set<Zone*> &changed);
// Authored wildlife may share an Alpha skeleton. Pet items persist the race
// alone, so a borrowed silhouette or a temporary summon cannot become that pet.
inline bool acceptsPetFood(const Creature::EntityData &animal,const Item &food) {
    return food.category==ItemCategoryPetFood && food.id==animal.race && glade::accepts(animal.questZone[2],food) &&
        !(animal.appearance.appearanceFlags&(1<<AppearanceFlagSummoned)) &&
        (fieldcraft::kind(animal.questZone)<0 || (fieldcraft::kind(animal.questZone)==72 && food.id==PetFoodCarrot)) && ecology::role(animal.questZone[2])!=ecology::Fawn &&
        !ecology::roostSpirit(ecology::role(animal.questZone[2]));
}
}
