#pragma once
#define NOVA_HERD_TRAIL 1
#include "cube/Block.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace cube::herd_tracks {
constexpr int Hoof=0x575348;
enum Species { Deer=1, Horse=2 };
struct Mark {
    int x,y,z,species,direction;
    unsigned born,life;
};
// The tracks are shallow depressions in loose ground. A storm shortens their useful life.
inline int lasting(int surface,int above,float rain) {
    if(above!=BlockAir)return 0;
    int life=0;
    switch(surface) {
    case BlockSnow: life=18500;break;
    case BlockGround: life=15500;break;
    case BlockSand: life=13500;break;
    case BlockGrass: life=9200;break;
    default:return 0;
    }
    return int(life*(1.f-.68f*std::clamp(rain,0.f,1.f)));
}
inline int bearing(float yaw) {
    // Creature forward is +y at zero yaw. Chart north is -y.
    return (4+int(std::lround(std::remainder(yaw,360.f)/45.f))+8)%8;
}
inline void remember(std::vector<Mark> &marks,const Mark &step) {
    marks.erase(std::remove_if(marks.begin(),marks.end(),[&](const Mark &m){return step.born-m.born>=m.life;}),marks.end());
    if(marks.size()>=24)marks.erase(marks.begin());
    marks.push_back(step);
}
inline const Mark *nearest(const std::vector<Mark> &marks,int x,int y,int z,unsigned now,int &best) {
    const Mark *found=nullptr;
    for(auto it=marks.rbegin();it!=marks.rend();++it) {
        const int dx=it->x-x,dy=it->y-y,dz=it->z-z;
        if(now-it->born>=it->life || std::abs(dx)>5 || std::abs(dy)>5 || std::abs(dz)>2)continue;
        const int d=dx*dx+dy*dy+2*dz*dz;
        if(d<best){best=d;found=&*it;}
    }
    return found;
}
}
