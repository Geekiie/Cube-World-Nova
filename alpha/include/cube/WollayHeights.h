#pragma once
#include "cube/WollayLands.h"
#include "cube/Fixed.h"
#include "plasma/Vector.h"
#include <algorithm>
#include <cstdlib>
#include <string>

namespace cube {
class World; class Zone; class Creature; struct ServerUpdates; struct Interaction;
namespace heights {
enum Biome { Fungi, Crystal, Lake, Machine };
constexpr int FirstNaturalVoice=0x4651;
inline constexpr const char *naturalVoiceFiles[]={"under-cap-drops.wav","facet-answer.wav",
    "limestone-bank-lap.wav","still-bearing-drip.wav"};
struct Shelf { int u,v,r,h; };
constexpr Shelf islands[]={{53,83,13,0},{91,91,12,11},{128,77,16,22},{168,88,17,33},{204,77,20,43}};
constexpr int rooms[]={195,153,111,69};
inline int tunnelFloor(int entry,int u) { return entry-14-(212-u)/4; }
inline int shaftFloor(int entry,int distance) { return entry-(distance<56?distance:56)/4; }
inline int roomAt(int u) {
    for(int i=0;i<4;++i) if(u>=rooms[i]-15 && u<=rooms[i]+15) return i;
    return -1;
}
inline int roomWidth(int u) {
    const int b=roomAt(u);
    if(b<0) return 3;
    const int d=u-rooms[b];
    const int radius[]={15,12,17,13};
    return 5+radius[b]*(225-d*d)/225;
}
inline bool skyZone(int seed,int zx,int zy) {
    unsigned quadrant=wollay::landHash(seed,zx/4,zy/4);
    return (zx&3)==int(quadrant&3) && (zy&3)==int((quadrant>>2)&3);
}
inline int thermal(int u,int v,int altitude) {
    for(int i=0;i<5;++i) {
        const Shelf &s=islands[i];
        const int dx=u-(s.u-s.r-5),dy=v-s.v;
        // Patch 723: the first island's column is the Great Vent's, as wide as its funnel.
        if(dx*dx+dy*dy<=(i?81:110) && altitude>= (i?islands[i-1].h-9:-125) && altitude<s.h+12)
            return i;
    }
    return -1;
}
int landingColumn(World &,Zone &,int island,int u,int v);
void buildSky(World &w,Zone &z);
void populate(World &w,Zone &z);
// 2.2.9: the sanctuary chest, appended after every other object of the zone.
void furnish(World &w,Zone &z);
#define NOVA_SKY_LEE_BANKS 1
struct IslandAir {
    float lift=0, toCenterX=0, toCenterY=0, ceiling=12.f;   // ceiling: the fastest climb the lift gives, blocks a second
    bool lee=false, steady=false;
};
IslandAir airAt(World &w,const Creature &c);
// The open bank ends inside the next thermal, a full storey below its destination.
struct FlightBank { int firstX,lastX,firstY,lastY,floor; };
#define NOVA_COMPLETE_SKY_TERRACES 1
inline FlightBank bankFrom(int i) {
    const auto &a=islands[i],&b=islands[i+1];
    // Adjacent islands can overlap in plan while their shelves are a storey
    // apart. Start on the meadow early enough for a full-width curved approach.
    // A diagonal step advances at most one block on either horizontal axis.
    const int last=b.u-b.r-8;
    const int run=(std::max)(8,std::abs(b.v-a.v));
    return {(std::min)(a.u+a.r-7,last-run),last,a.v,b.v,a.h};
}
inline int bankAxis(const FlightBank &b,int u) {
    return b.firstY+(u-b.firstX)*(b.lastY-b.firstY)/(b.lastX-b.firstX);
}
inline int bankBed(const FlightBank &b,int u) {
    return b.floor-(u-b.firstX)/3;
}
float lift(World &w,const Creature &c);
void atmosphere(World &w,const Creature &c,int elapsed,ServerUpdates &out);

// 2.2.40 (revision 7 sky clusters, SkyReaches.inl, notes2240\sky-islands.md): the upper reaches. Above
// the sanctuary, north of the five islands, three higher islands of the meridian astronomers' last work
// rise in a chain (the Halo Steps, the Choir Court, the Halo Crown); a fourth, off the chain, holds the
// bones of a sky whale (the Whale's Rest). There is no stair: a draft column between each pair, marked by
// a floating broken ring, lifts a glider to the next. Zone-local u, v, radius, height over m_skyFloor.
struct Reach { int u,v,r,h; };
enum ReachId { HaloSteps, ChoirCourt, HaloCrown, WhaleRest, ReachCount };
constexpr Reach reaches[ReachCount]={{206,146,11,57},{148,176,15,71},{92,212,12,87},{44,160,16,63}};
// A draft column: centre, the altitudes (over m_skyFloor) it lifts between, and its ring's altitude.
struct Draft { int u,v,from,to,ring; };
constexpr Draft drafts[3]={{205,118,3,65,52},{176,162,17,79,66},{120,196,31,95,82}};
constexpr int DraftRadius=6;
// The reaches' two inscription stones (Zone::Object::unused38 = ReachMark | role), read on the client.
constexpr int ReachMark=0x53520000;
enum ReachRole { ChoirWords=1, BoneWords };
inline bool reachMarked(int tag) { return (tag&0xffff0000)==ReachMark && (tag&0xffff)>=ChoirWords && (tag&0xffff)<=BoneWords; }
// Generation: after every older object and spawn of the zone (WorldGeneration.cpp, after airways::build).
void buildReaches(World &w,Zone &z);
// Whether this zone's upper reaches were built (a cluster too close under high ground has none).
bool reachesStand(World &w,const Zone &z);
bool skullVent(World &,Zone &,plasma::Vector<3,Fixed> &);
bool skullSigh(unsigned seed,int zx,int zy,unsigned clock,int elapsed);
// Place names on the reaches, their crosshair words and what their stones say (myth: the meridian myth
// index for the Chronicle, -1 none).
bool reachPlace(World &w,const plasma::Vector<3,Fixed> &at,std::wstring &title,std::wstring &detail);
const wchar_t *reachLabel(int tag);
const wchar_t *reachWords(int tag,int &myth);
// Patch 726 (ChoirBird.h, ChoirBird.inl): the Cloud Parrot's song. The verses a traveler has heard, sent
// once to their screen; whether they have heard all three (a second wing surge in each leap); their answer.
void restoreChoir(World &w,Creature &p,ServerUpdates &out);
bool choirWings(World &w,Creature &p);
void choirTalk(World &w,Creature &p,const Interaction &i,ServerUpdates &out);
} }
#ifndef CUBE_SERVER
#include "plasma/Matrix.h"
namespace cube { class GameController; namespace heights {
// Client: the cloud rays that circle the upper reaches (SkyReachDraw.inl, WollayLegendDraw.cpp).
void drawReachLife(GameController &g,const plasma::Matrix<float> &view);
} }
#endif

