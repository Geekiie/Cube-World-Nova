// 2.2.40 travel (notes2240\travel.md): rivers you can run in a boat, wagons you can ride between towns,
// and a few ways across the country that are only there under the right sky.
//
// - Rivers. Alpha's small boat (the special item) now feels the river under it: on generated river water
//   (Zone::riverWater) the current carries it downstream (World::riverCurrent), about 2 blocks a second on
//   a quiet reach. Where the surface steps down (a rapid) the water runs faster, the hull kicks and
//   spray flies; strike a rock or a bank fast in a rapid, or go over a fall of three blocks or more, and the
//   boat rolls you out (a small hurt, never a kill; the boat stays in the special slot). Even an untrained
//   helmsman drifts with the current. Portage: step ashore from a river boat and you carry it over your
//   head along the bank for a while (a little slower), every peer derives it from the synced pose.
//   A river hamlet's or village's general store sells the boat, and now and then an old one lies pulled up
//   on a bank near a town, free to whoever finds it (host, once per bank, kept in the world's save).
// - Wagons. A town's ostler or the ward's hauler sends a wagon down a real road to a town this traveler
//   has visited, for a small fare. The wagon waits just outside the gate; Interact at it to pay and climb
//   on, and sit while the ox pulls you along the road at a good pace. The day runs twice as fast while
//   every traveler in the world rides (a lone rider, or a whole party aboard). The carter says a few words
//   on the way; now and then there is a short stop on the road. Interact on the bench asks to get down
//   (as does a blow); the wagon waits a few minutes for you to climb back on. Client-driven: the
//   passenger's own client moves its traveler along the route (roads::routeBook, built by every peer's
//   zone generation); every peer draws a wagon under a seated traveler moving at a wagon's pace.
// - Hidden ways (host): about one zone in fifteen holds a place for one, if its ground fits; each shows
//   only under its own sky and is laid in runtime blocks (never saved), taken back when the sky passes:
//     Dawn      a bridge of pale light across a gap between two high points, from about 5:10 to 6:50
//               on a clear morning, growing out from both ends. A worn sun stone marks the near end.
//     Mist      a path of pale stones over a still lake to a little island that is only there in the
//               morning mist. A tall grey stone stands on the shore.
//     LowWater  after two dry days a river runs low: an old ford's stepping stones and a sand bar break
//               the surface. Two weathered posts mark the ford's banks.
//     Moon      under the full moon (night 4 of the moon's 8) a door of pale stone opens in a cliff,
//               a short passage into a small moonlit chamber. A pale carving marks the face.
//   Each has one keepsake for the first traveler to reach its far end while it is open (a piece of gear,
//   kept in nova/travelways/v1/claim/...). No markers, no words; rare by design.
#pragma once
#include "plasma/Vector.h"
#include "cube/Fixed.h"
#include <list>
#include <string>
#include <vector>

namespace cube {
class World; class Creature; struct ServerUpdates;
namespace travelways {
using Vec3=plasma::Vector<3,float>;

bool active(const World &w);   // revision 7 living world with the market ward

// --- Rivers (the local player's boat) --------------------------------------------------------------
struct RiverRun {
    bool river=false, falls=false,eddy=false;
    double lipX=0.,lipY=0.;
    int lipTop=0,crestMs=0;
    float rapid=0.f;            // 0 a quiet reach .. 1 a hard rapid
    float cx=0.f, cy=1.f;       // the current's heading
    int top=-100000;            // the water surface under the boat (the block above the top water block)
    int splashes=0, bumps=0, capsized=0;   // counters: the client plays what changed
    int sampleMs=0, kickMs=0;
};
const RiverRun &riverRun();
// WorldUpdate.cpp, the local player's boat afloat: the current, the rapid's kick, a capsize.
void riverBoat(World &w,Creature &c,Vec3 &motion,int ms);
// WorldUpdate.cpp, the boat's speed cap: on a river the current runs past the helm's own pace (an untrained
// helmsman still drifts); an anchored boat keeps its own.
float riverCap(const Creature &c,float speed);

// --- Portage ------------------------------------------------------------------------------------------
// Every peer: a traveler who stepped out of a boat on a river carries it overhead along the bank for a
// while (until they glide, swim, fight, wander far, or after about 90 s). The client notes each traveler
// in sight every frame (cheap: one bit of a zone per transition).
void notePortage(World &w,const Creature &c,int ms);
bool portaging(const Creature &c);

// --- Wagon rides (the passenger's client) -------------------------------------------------------------
constexpr float WagonCruise=15.f;    // blocks a second
constexpr unsigned WagonPassenger=1u<<16; // Transient bit in the replicated physics word.
constexpr float SeatedPace=3.5f;     // Minimum rolling speed for accelerated travel time.
constexpr float BedHeight=1.05f;     // the bed's top over the road
constexpr float BenchTop=1.46f;      // the passenger's bench top over the road (seated as on a stool: centre = top + half height)
struct Knot { double x=0,y=0; float z=0,mile=0; };   // doubles: far from the origin floats lose blocks
enum RideState { Idle=0, Waiting, Riding, Halted, Arrived };
struct Ride {
    int state=Idle;
    std::vector<Knot> lane;
    float length=0.f, mile=0.f, speed=0.f, target=0.f;
    double x=0, y=0; float z=0.f, hx=0.f, hy=1.f, wheel=0.f;   // the wagon's centre on the road, its heading
    bool zKnown=false, lamp=false, wantOff=false;
    int stopMs=0, stateMs=0, rideMs=0, waitMs=0;
    int fromX=0, fromY=0, toX=0, toY=0, toSeed=0;
    unsigned salt=0;
    float eventMile=-1.f; int eventKind=0; bool eventDone=false;
    // Patch 725: the lane's first townMile and everything past farMile run on a town's own streets, between
    // its wagon office and its gate (walking pace; the street under the wheels is found by streetTop).
    float townMile=0.f, farMile=1e9f;
};
Ride &ride();
void clearLocalTravel();
// The seat on the bed (world point) for a wagon at the ride's place, and where to step down.
void seat(const Ride &r,const Creature &c,double &x,double &y,float &z);
bool dismount(World &w,const Ride &r,const Creature &c,double &x,double &y,float &z);
void stepDown(const Ride &r,const Creature &c,double &x,double &y,float &z);
// The lane's point and heading at a mile.
Knot laneAt(const std::vector<Knot> &lane,float mile,float &hx,float &hy);
// The road under a lane point (z: the surveyed grade): the top of the solid block at or just around the
// grade (a bridge's deck included), else the grade's own top.
float roadTop(World &w,double x,double y,float z);
// Patch 725 (the player, 2026-12-09: "put the wagon travel person closest to the town exit and have the big wagon
// next to the building so it's easier to spot. That would be the wagon you ride in"): the wagon office is the
// town's trading stable, now the stable lot nearest a gate (StreetParcels.h homeTradeLot). Its wagon stands at
// the kerb of the street by its door, heading for the gate; a booked ride boards that wagon, which drives
// the town's streets out through the gate and on down the road to the far town's own office.
struct Yard {
    bool found=false, zKnown=false;
    int townX=0, townY=0;                 // the town's plan centre
    double x=0, y=0; float z=0.f, hx=0.f, hy=1.f;   // the parked wagon
    double doorX=0, doorY=0;              // the office's door step
};
// The wagon office of the town at or about world column (x, y). Cached per town; cheap every frame.
// Patch 765: a town's office is first found by a worker (its lot layout can take a big city a good part of a
// second to lay out), so the first calls about a new town answer false; wait=true waits for it (the harness).
bool wagonYard(World &w,int x,int y,Yard &out,bool wait=false);
// The streets from that town's office kerb out through the gate its road to the town at (otherX, otherY)
// leaves by: knots[0] is where the wagon stands for that ride (hx, hy its heading), (kerbX, kerbY) the kerb
// where the door path meets the street.
struct Leg { std::vector<Knot> knots; double kerbX=0, kerbY=0; float hx=0.f, hy=1.f; };
bool townLeg(World &w,int townX,int townY,int otherX,int otherY,Leg &leg);
// The street under a wagon: the standing level nearest nearZ (never an arch overhead or a channel's bed).
float streetTop(World &w,double x,double y,float nearZ);
// A wagon that has just set its passenger down stands where it stopped until they walk away.
struct Stand { bool on=false; double x=0, y=0; float z=0.f, hx=0.f, hy=1.f; int townX=0, townY=0; };
Stand &stand();
void carry(World &w,Creature &c,Vec3 &motion,int ms);   // WorldUpdate.cpp, beside airways::carry
void settle(World &w,Creature &c);                       // WorldUpdate.cpp, beside airways::settle
bool wagonSeated(const Creature &c);
bool hastenClock(World &w);

// --- Host ---------------------------------------------------------------------------------------------
void host(World &w,const std::list<Creature *> &players,ServerUpdates &out);
}
}
