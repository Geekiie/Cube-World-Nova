// 2.2.39 mid-air traversal (notes2239\air-traversal.md): the air a glider rides, and the old ways
// up and across the open country.
//
// - Glide air. Ridge lift where a cliff face or a sky island's rim meets open air below the glider,
//   and warm thermals over open plains by day. Both are pure functions of the terrain, the seed and
//   the synced time of day, so the local glider's own client reads them (WorldUpdate.cpp, after the
//   island thermals). Gentle on purpose: a thermal climbs about 3 blocks a second, a ridge holds a
//   glider level along the face and lets it rise a little over the lip.
// - Old ways, placed rarely by `build` (WorldGeneration.cpp, after the reef pass and before the zone's
//   saved changes; hashes only, no rand(), no objects, no spawns; revision 7 living worlds):
//     Ladder  a rope ladder hung from two stakes at a cliff lip (about one zone in sixteen with a
//             fitting cliff). Walk into it to climb; jump to let go. No stamina.
//     Lift    an old stone lift against a tall cliff: a slab in a stone frame that rises and sinks on
//             its own slow counterweight cycle (about one zone in sixty). Stand on it.
//     Line    a zipline between two ruined stone posts, high ground to low (about one zone in forty).
//             Jump from the high post's plinth into the line to catch it; jump again to let go.
//   Their places live in Zone::m_airWays (generation-only, never saved, like m_skySteps). Every client
//   generates the same zones, so nothing is sent; a lift's height comes from the world's day and time.
#pragma once
#include "plasma/Vector.h"
#include "cube/Fixed.h"
#include <vector>

namespace cube {
class World; class Zone; class Creature;
namespace airways {
using Vec3=plasma::Vector<3,float>;
using Point=plasma::Vector<3,Fixed>;

enum Kind { None=0, Ladder=1, Lift=2, Line=3 };
// The client's streak particle (AirWaysClient.inl spawns it, AirWaysDraw.inl draws it; never in a packet):
// rotation holds its heading, color its tone and opacity.
constexpr int StreakPart=0x41575931;
constexpr int WayInts=10;
// One way, stored as WayInts ints in Zone::m_airWays.
//   Ladder: (x, y) the open column at the foot of the face, z the standing height at the foot, z1 the
//           standing height on the lip, (ox, oy) the way out of the cliff (a unit axis).
//   Lift:   (x, y) the shaft's corner (3x3 columns from it, towards +x +y), z / z1 the platform's
//           standing height at the foot and the lip, (ox, oy) the way out of the cliff.
//   Line:   (x, y, z) the high end of the line, (x1, y1, z1) the low end, in tenths of a block.
struct Way { int kind=None,x=0,y=0,z=0,x1=0,y1=0,z1=0,ox=0,oy=0,salt=0; };
inline Way way(const std::vector<int> &all,size_t index) {
    Way w;
    if((index+1)*WayInts>all.size()) return w;
    const int *v=&all[index*WayInts];
    w.kind=v[0];w.x=v[1];w.y=v[2];w.z=v[3];w.x1=v[4];w.y1=v[5];w.z1=v[6];w.ox=v[7];w.oy=v[8];w.salt=v[9];
    return w;
}
inline size_t count(const std::vector<int> &all) { return all.size()/WayInts; }

// --- Generation ------------------------------------------------------------------------------
bool active(const World &w);   // revision 7 living world with the market ward
void build(World &w,Zone &z);

// --- Glide air (the local glider) ----------------------------------------------------------
enum AirKind { StillAir=0, Ridge=1, Thermal=2 };
struct Air {
    int kind=StillAir;
    float lift=0.f;      // upward push, blocks/s^2
    float ceiling=0.f;   // the rise it allows, blocks/s
    float pushX=0.f, pushY=0.f; // a slight drift along a ridge, blocks/s^2
    Point source{0,0,0};          // where its leaves show (along the face, below the glider)
};
// Daylight warmth for thermals, 0 at night, 1 from late morning to mid afternoon (World::m_time).
float warmth(int time);
// A thermal column of the 80-block cell (cx, cy), if it has one: its foot and radius.
bool thermalColumn(World &w,int cx,int cy,int &x,int &y,int &ground,int &radius);
Air glideAir(World &w,Creature &c);
void glide(World &w,Creature &c,Vec3 &motion,float seconds);

// --- Old ways (the local traveler) ---------------------------------------------------------
struct Intent { bool up=false, down=false, jump=false; };
Intent &intent();   // the frame's keys, set by the client (AirWaysClient.inl) before the next update
struct Ride {
    int kind=None;
    int zx=0, zy=0; size_t index=0;
    float t=0.f, speed=0.f;    // the line: its parameter and the speed along it
    bool jumpHeld=false;        // the jump that caught the line is still held
    int heldMs=0;               // how long this ride has lasted
    bool lifted=false;          // stood on a lift's platform this update
};
const Ride &ride();
// A lift platform's standing height and vertical speed now; returns 0 resting low, 1 rising, 2 resting
// high, 3 sinking.
int liftPhase(const World &w,const Way &lift,float &height,float &speed,float *waitMs=nullptr);
void clearRide();
#ifndef CUBE_SERVER
void clearCues();
#endif
bool clearRim(World &,Creature &,const plasma::Vector<3,Fixed> &top,const Vec3 &outside);
bool topRung(World &w,Creature &c,const Vec3 &aim,bool take);
void carry(World &w,Creature &c,Vec3 &motion,int ms);
void settle(World &w,Creature &c);
// The traveler hangs from a line or a ladder (the climbing pose; GameController keeps the toggle).
bool hanging(const Creature &c);
// The camera's hint: a line ride, a lift, a ladder, or a glider dive.
bool travelling(const Creature &c);
// The line's point at parameter t (with its sag): x and y in blocks from the world block (ox, oy), so
// floats stay exact far from the world's origin; z in world blocks.
Vec3 linePoint(const Way &line,float t,int ox,int oy);
}
}
