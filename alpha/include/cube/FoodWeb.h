#pragma once
#include "cube/RaceIds.h"

namespace cube::ecology {
enum Food {HareFood=1,SquirrelFood=2,MoleFood=4,RunnerFood=8,BatFood=16,FlyFood=32,
           BeetleFood=64,FrogFood=128,SpitterFood=256,DuckbillFood=512};
inline int animalFood(int race) {
    switch(race) {
    case RaceBunny:return HareFood;
    case RaceSquirrel:return SquirrelFood;
    case RaceMole:return MoleFood;
    case RacePlainRunner:case RaceLeafRunner:case RaceSnowRunner:case RaceDesertRunner:return RunnerFood;
    case RaceBat:return BatFood;
    case RaceFly:case RaceMidge:case RaceMosquito:return FlyFood;
    case RaceBarkBeetle:case RaceLemonBeetle:case RaceSnoutBeetle:return BeetleFood;
    case RaceFrog:return FrogFood;
    case RaceSpitter:return SpitterFood;
    case RaceDuckbill:return DuckbillFood;
    default:return 0;
    }
}
inline int animalDiet(int race) {
    switch(race) {
    case RaceWolf:case RacePanther:return HareFood|SquirrelFood|MoleFood|RunnerFood;
    case RaceOwl:return HareFood|MoleFood|BatFood|FlyFood;
    case RaceBat:case RaceFrog:case RaceDuckbill:return FlyFood;
    case RaceSpitter:return FlyFood|BeetleFood;
    case RaceCrocodile:return FrogFood|SpitterFood|DuckbillFood;
    case RaceBiter:return MoleFood|BeetleFood;
    case RacePlainRunner:case RaceLeafRunner:case RaceSnowRunner:case RaceDesertRunner:return FlyFood|BeetleFood;
    default:return 0;
    }
}
}
