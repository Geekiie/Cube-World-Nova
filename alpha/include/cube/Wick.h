#pragma once
#include <cstdint>
#include <string>
#include <atomic>
namespace cube {
class World;
class Zone;
class Creature;
struct ServerUpdates;
namespace wick {
struct State;
void placeSites(int seed);
int district(int zoneX,int zoneY);
int siteLevel(int i);
int cap(const World &);
void fixtures(World &,Zone &);
void enter(World &);
constexpr int Origin=8396928,Count=14;
inline std::atomic<bool> oldLayout{false};
inline bool standalone(){return oldLayout.load(std::memory_order_relaxed);}
constexpr unsigned fixedAnchor=unsigned(Origin/256)|(unsigned(Origin/256)<<16);
// One packed pair of zone coordinates keeps every crossing aligned.
// A zero anchor means this world has no valley.
inline std::atomic<unsigned> valley{0};
inline unsigned anchor(){return standalone()?fixedAnchor:valley.load(std::memory_order_relaxed);}
inline bool placed(){return anchor()!=0;}
struct Site {
    const char *name;
    int col,row,z,level;
    int x() const {return (int(anchor()&65535u)+col)*256+128;}
    int y() const {return (int(anchor()>>16)+row)*256+128;}
};
constexpr Site sites[Count]={
 {"Orchard of Names",0,1,88,1}, {"House of Wicks",0,0,104,3},
 {"The Broken Mint",-1,0,96,4}, {"Kestrel Hold",-2,0,130,8},
 {"Tiltmarket",1,0,95,4}, {"Saffron Mire",2,0,72,8},
 {"Sepulchre of Oars",2,-1,48,12}, {"City Under Rime",0,-2,122,18},
 {"The Listening Gaol",-2,-1,65,12}, {"Redglass Foundry",-1,-1,94,15},
 {"Basilica of Rain",1,-1,110,15}, {"Roost of Ages",-1,-2,152,20},
 {"The Unlit Sea",0,-3,144,23}, {"The Dry Cistern",0,-1,91,17}
};
struct Link {int a,b;}; // cardinal neighbours; 0-14 paths; 15+ shortcuts
constexpr Link links[]={{0,1},{1,2},{2,3},{1,4},{4,5},{5,6},{3,8},{8,9},{6,10},{9,11},{11,7},{7,12},{9,13},{10,13},{13,7},{13,1}};
constexpr int Actor=0x574b0000;
inline bool marked(int tag){return (tag & 0xffff0000)==Actor;}
inline int tag(int site,int slot){return Actor|(site<<8)|slot;}
inline int area(int t){return (t>>8)&255;}
inline int slot(int t){return t&255;}
constexpr int Boss=0, FirstNPC=64;
bool active(const World &);
void landscape(World &,Zone &);
void populate(World &,Zone &);
bool defeated(const World &,int site);
bool slain(const World &,int tag);
void kill(World &,int tag,ServerUpdates &);
void engage(World &,int site,int phase,ServerUpdates &);
} }
