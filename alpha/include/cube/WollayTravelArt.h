#pragma once
#include "cube/Creature.h"
namespace cube { class GameController;
namespace travel {
void wear(GameController &,Creature &,Creature::AnimationState &,const plasma::Matrix<float> &,bool cameraInside);
} }

