#pragma once
#include <cstdint>
#include <string>
namespace cube {
class World;
class Zone;
class Creature;
struct ServerUpdates;
namespace vigil {
struct State;
// Neither a positive numeric seed nor the text fallback hash can produce this catalog value.
constexpr int CatalogSeed=-1454382919;
// Keep the text out of the distributed header and string table. Compare
// every code unit, including case and spacing, before any normalization.
template<class Char> inline bool chosen(const std::basic_string<Char> &word) {
    constexpr signed char steps[]={84,20,-3,-69,38,35,9,-13,-69,38,27,3,1,14};
    if(word.size()!=sizeof(steps))return false;
    int last=0;
    for(std::size_t n=0;n<sizeof(steps);++n) {
        const int now=int(word[n]);
        if(now-last!=steps[n])return false;
        last=now;
    }
    return true;
}
int cap(const World &);
void fixtures(World &,Zone &);
void enter(World &);
constexpr int Origin=8396928, Count=30;
constexpr int SiteRadius=384;
struct Site { const char *name; int col,row,z,level; constexpr int x() const {return Origin+768*col;} constexpr int y() const {return Origin+768*row;} };
constexpr Site sites[Count]={
 {"Cemetery of Ash",0,1,109,1},
 {"Firelink Shrine",0,0,132,3},
 {"High Wall of Lothric",-3,1,117,4},
 {"Undead Settlement",-1,5,124,7},
 {"Road of Sacrifices",0,5,70,10},
 {"Cathedral of the Deep",0,4,106,12},
 {"Farron Keep",1,5,56,14},
 {"Catacombs of Carthus",2,5,36,17},
 {"Smouldering Lake",2,6,19,19},
 {"Irithyll of the Boreal Valley",2,4,80,20},
 {"Anor Londo",2,3,124,23},
 {"Irithyll Dungeon",3,4,30,23},
 {"Profaned Capital",4,4,21,25},
 {"Chapel of the High Wall",-3,0,130,27},
 {"Lothric Castle",-3,-1,155,30},
 {"Grand Archives",-3,-2,202,34},
 {"Consumed King's Garden",-4,0,107,28},
 {"Untended Graves",-5,0,85,31},
 {"Archdragon Peak",5,0,169,33},
 {"Great Belfry",5,-1,194,37},
 {"Kiln of the First Flame",3,-3,103,40},
 {"Painted World of Ariandel",0,-4,104,30},
 {"Depths of the Painting",-1,-4,67,33},
 {"Ariandel Chapel",0,-5,134,36},
 {"The Dreg Heap",6,-4,119,38},
 {"Earthen Peak Ruins",7,-4,76,41},
 {"Mausoleum Lookout",9,2,126,42},
 {"Ringed Inner Wall",9,1,142,44},
 {"Chasm of the Abyss",10,1,83,47},
 {"Filianore's Rest",9,0,147,48}
};
struct Link {int a,b;};
constexpr Link links[]={{0,1},{1,2},{2,3},{3,4},{4,5},{4,6},{6,7},{7,8},{7,9},{9,10},{9,11},{11,12},{2,13},{13,14},{14,15},{13,16},{16,17},{11,18},{18,19},{1,20},{5,21},{21,22},{21,23},{20,24},{24,25},{25,26},{26,27},{27,28},{27,29},{23,24},{13,15}};
constexpr int Roads=sizeof(links)/sizeof(Link);
constexpr bool warp(int n){return n==1||n==2||n==17||n==19||n==20||n==23||n==25||n==29||n==30;}
constexpr bool door(int n){return n==0||n==6||n==8||n==13||n==14||n==22||n==27||n==28;}
constexpr bool elevator(int n){return n==3||n==10||n==14||n==27;}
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
