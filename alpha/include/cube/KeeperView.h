#pragma once
#include "cube/KeeperMotion.h"
#include "plasma/Vector.h"
struct IDirect3DDevice9;
namespace cube {
class World;
namespace town_depths::shutter {
using Paint=plasma::Vector<3,unsigned char>;
struct Frame {
    int x=0,y=0,bed=0,sign=1,columns=0;
    unsigned seed=0,elapsed=0;
    Paint wall,glow;
    bool awake=false;
};
bool nearDoor(World &,int x,int y,int z,Frame &);
void sculpt(const Frame &,int side,int width,Paint *rock,Paint *inlay);
void discard(IDirect3DDevice9 *);
}
}
