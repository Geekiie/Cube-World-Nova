#pragma once
#include "cube/Interaction.h"
#include "cube/RoadStories.h"
namespace cube { class Behavior; namespace roadstory {
constexpr int EscortOffer=0x52444531;
inline bool offersWalk(int tagValue) {
    const int state=stateOf(tagValue);
    return actor(tagValue) && kindOf(tagValue)==Survivor && (auxOf(tagValue)&8) &&
           (state==Waiting || state==Stayed);
}
Behavior *droverWay();
bool acceptWalk(World &,Creature &traveler,const Interaction &);
}}
