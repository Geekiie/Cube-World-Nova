#pragma once
#include <vector>

namespace cube::ore_mining {
struct Glint {int x,y,z,kind,distance;};
struct Survey {
    std::vector<Glint> seen,next;
    int band=0,lastTick=-1,x=0,y=0,z=0;
    unsigned dice=0x51a7u;
};
}
