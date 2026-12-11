#pragma once
#include "cube/Block.h"
#include <set>
#include <map>
#include <array>
#include <vector>

namespace cube {
class World; class Zone; class Creature; struct Spawn;
struct Interaction; struct ServerUpdates;
namespace hill {
constexpr int HeartTag=0x484c3000;
constexpr int BossTag=0x484c3100,LoosenKeystone=0x484c3301;
inline unsigned keystoneStamp(unsigned seed,int x,int y,int slot) {
    return ((seed^unsigned(x))*16777619u^unsigned(y))*16777619u^unsigned(slot)^0x6b657931u;
}
constexpr int ListenAtHeart=0x484c3302,HeartHeard=0x484c3303;
constexpr unsigned PulsePeriod=2600u,PulseAfter=650u;
inline unsigned heartClock(unsigned now,int x,int y) {return (now+unsigned(x)*17u+unsigned(y)*7u)%PulsePeriod;}
constexpr int FaultStrike=-38104;
constexpr int RiseMs=3150,PeelBands=7;
inline int riseBand(int dx,int dy) {
    // The nose at +Y emerges first. A diagonal fracture runs under the planted forepaw.
    const int cut=(24-dy+(dx+21)/9)/7;
    return cut<0?0:cut>=PeelBands?PeelBands-1:cut;
}
constexpr int ShellTag=0x484c3200,ShellHeard=0x484c3304;
inline bool shell(int tag) {return (tag & ~1)==ShellTag;}
enum Phase { Sleeping, Stirring, Rising, Fighting, Fallen };
inline bool heart(int tag) {return (tag&~7)==HeartTag;}
struct Voxel {
    int x,y,z; Block original,cover;
};
struct Site {
    int x=0,y=0,ground=0,heart=-1,heartFloor=0,phase=Sleeping,elapsed=0;
    int spawn=-1,beat=0,attackMs=0,pattern=0;
    int targetX=0,targetY=0,originX=0,originY=0,strikeZ=0;
    int hpPermille=1000,lastWriteMs=0;
    int fossil=-1,echoMs=0;
    struct Listener {std::array<unsigned char,16> seal{};bool first=false;};
    std::map<long long,Listener> listeners;
    std::map<long long,std::array<unsigned char,16>> shellListeners;
    std::set<long long> struck;
    bool removed=false;
    int exposedBands=0;
    std::vector<Voxel> skin;
    std::vector<int> surface;
};
bool candidate(World &,Zone &);
void build(World &,Zone &);
void furnishGallery(World &,Zone &);
void dress(Spawn &);
void use(World &,Zone &,Creature &,const Interaction &,ServerUpdates &);
void tick(World &,Zone &,int,ServerUpdates &,std::set<Zone*> &);
void restore(World &,Zone &);
bool allowed(const Zone &,const Spawn &);
void recordDamage(World &,Creature &);
bool finish(World &,Creature &,ServerUpdates &);
void pushOutside(World &,Creature &,const Creature &);
} }
