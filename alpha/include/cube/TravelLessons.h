#pragma once
#include "cube/SkillIds.h"
#include <algorithm>
#include <limits>
namespace cube::lessons {
inline int availablePoints(int level,int cubes) {
    const long long raised=std::max(0LL,static_cast<long long>(level)-1)*SkillPointsPerLevel;
    return static_cast<int>(std::min<long long>(std::numeric_limits<int>::max(),raised+std::max(0,cubes)/4));
}
// Discontinuous travel starts a new walk inside the current region. This threshold tolerates a
// slow frame in a moving boat or on a glider as well as ordinary ground speed.
inline bool interruptedWalk(int x,int y,int previousX,int previousY,int frameMs) {
    const int reach=24+std::clamp(frameMs,0,1200)/16;
    const long long dx=static_cast<long long>(x)-previousX,dy=static_cast<long long>(y)-previousY;
    return dx>reach || dx<-reach || dy>reach || dy<-reach;
}
}
