#pragma once
#include <cstdint>
#include <string>
#include <atomic>
#include "cube/Frontier.h"
namespace cube {
class World;
class Zone;
class Creature;
struct ServerUpdates;
namespace vigil {
struct State;
void fixtures(World &,Zone &);
void enter(World &);
constexpr int Count=30;
constexpr int SiteRadius=384;
// Landmark centres are on the wild corners of the land grid, away from
// the settlement at the middle. Four local pairs share a cable crossing.
// The first two coordinates still orient the masonry in its own space.
int siteLevel(int);
void placeSites(int seed);
inline std::atomic<int> detours[256]{};
struct Site {
    const char *name;
    int col,row,z,level,east,south;
    int offset() const {return detours[(col+5)+16*(row+5)].load(std::memory_order_relaxed);}
    int x() const {return wollay::StarterX-1024+256*east+2048*int(short(offset()&65535));}
    int y() const {return wollay::StarterY-1024+256*south+2048*(offset()>>16);}
};
constexpr Site sites[Count]={
 {"Quiet Barrows",0,1,109,1,-48,32},
 {"Hearthstead",0,0,132,3,40,-72},
 {"Rookwall",-3,1,117,4,104,56},
 {"Ciderfall",-1,5,124,7,-98,144},
 {"Lantern Fen",0,5,70,10,-95,144},
 {"Saltglass Abbey",0,4,106,12,16,232},
 {"Reedwatch",1,5,56,14,-280,-48},
 {"Chalk Warrens",2,5,36,17,-216,-288},
 {"Copperlake",2,6,19,19,432,-136},
 {"Shivergate",2,4,80,20,294,-456},
 {"Starwell",2,3,124,23,-608,64},
 {"Sluice Prison",3,4,30,23,297,-456},
 {"Copperdeep",4,4,21,25,-584,496},
 {"Rook Chapel",-3,0,130,27,856,312},
 {"Redspire",-3,-1,155,30,176,1185},
 {"Cloud Library",-3,-2,202,34,176,1182},
 {"Glasshouse",-4,0,107,28,-1272,-344},
 {"Gloam Hollow",-5,0,85,31,992,-1240},
 {"Kite Ridge",5,0,169,33,1728,-648},
 {"Thunder Roost",5,-1,194,37,-1888,752},
 {"Sunforge",3,-3,103,40,4096,-5312},
 {"Frostleaf Vale",0,-4,104,30,-560,2160},
 {"Snowmelt Basin",-1,-4,67,33,-2328,-672},
 {"Winter Mill",0,-5,134,36,1536,2264},
 {"Tumbledown",6,-4,119,38,-2800,1304},
 {"Claypit",7,-4,76,41,1680,-3040},
 {"Cairn Rise",9,2,126,42,3088,2544},
 {"Gilded Arcade",9,1,142,44,-4082,-1856},
 {"Inkstone Rift",10,1,83,47,-4079,-1856},
 {"Sundial Court",9,0,147,48,360,5472}
};
struct Link {int a,b;};
constexpr Link links[]={{0,1},{1,2},{2,3},{3,4},{4,5},{4,6},{6,7},{7,8},{7,9},{9,10},{9,11},{11,12},{2,13},{13,14},{14,15},{13,16},{16,17},{11,18},{18,19},{1,20},{5,21},{21,22},{21,23},{20,24},{24,25},{25,26},{26,27},{27,28},{27,29},{23,24},{13,15}};
constexpr int Roads=sizeof(links)/sizeof(Link);
constexpr bool warp(int n){return n==1||n==2||n==17||n==19||n==20||n==23||n==25||n==29||n==30;}
constexpr bool door(int n){return n==0||n==6||n==8||n==13||n==14||n==22||n==27||n==28;}
constexpr bool elevator(int n){return n==3||n==10||n==14||n==27;}
// Only the local lifts still join their two banks on the open map.
constexpr bool joined(int n){return elevator(n);}
static_assert(Count<=32 && Roads<=32);
constexpr int Actor=0x56470000;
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
