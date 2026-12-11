#pragma once
#include "cube/WollayLegendRoute.h"
#include "cube/Fixed.h"
#include <vector>
#include "plasma/Matrix.h"
namespace cube {
class Creature; class World; class Zone; struct Spawn; struct ServerUpdates; struct Interaction; class GameController;
namespace legends {
constexpr int MoonwakePage=0x57483101,WhaleRestPage=0x57483102;
bool readWhaleRest(World &,Zone &,Creature &,const Interaction &,ServerUpdates &);
void restoreMoonwake(World &,Creature &,ServerUpdates &);
constexpr int FoxPaw=26, CindertrailCall=0x4e69, CloudWhaleSong=0x4e71, DragonExhale=0x4e72;
constexpr int CoilBowwash=0x4e73, DragonDownstroke=0x4f9e;
int kind(const Creature &c);
bool passesTheCastle(const Creature &,const Creature &);
// Refresh a sleeping population slot at its present route phase on admission.
bool presentWalker(World &,Spawn &);
void populate(World &w,Zone &zone);
void settleRoosts(World &w,Zone &zone,const std::vector<RoadReach> &roads);
bool roostLookout(const Zone &,int,int,int,int &,int &,int &);
void dress(Spawn &spawn);
plasma::Vector<3,Fixed> whalePosition(World &world,int zx,int zy,float &yaw);
// 2.2.39: the air a passing Moonwake whale drags behind and below it. A glider in the wake is
// lifted (blocks per second squared, 0 outside it). wakeLift is the shape around one whale;
// whaleWake finds the whale crossing near the glider (any peer: seed, clock and loaded fields only).
float wakeLift(const plasma::Vector<3,Fixed> &whale,float yaw,const plasma::Vector<3,Fixed> &at);
float openWakeLift(World &world,const plasma::Vector<3,Fixed> &whale,float yaw,const plasma::Vector<3,Fixed> &at);
float whaleWake(World &world,const Creature &glider);
#ifndef CUBE_SERVER
// 2.2.39: a carcass the host reported (wildstories::Remains particle) and the frame's draw of them.
void noteRemains(GameController &game,const plasma::Vector<3,Fixed> &at,const plasma::Vector<3,float> &facts,float width);
void drawRemains(GameController &game,const plasma::Matrix<float> &view);
void drawStarVault(GameController &game,const Zone &zone,const plasma::Matrix<float> &view);
void drawWindglass(GameController &game,const plasma::Matrix<float> &view);
void drawWhales(GameController &game,const plasma::Matrix<float> &view);
void drawBirds(GameController &game,const plasma::Matrix<float> &view); // 2.2.222g: SkyBirds.inl
void drawDetails(GameController &game,const Creature &creature,const plasma::Matrix<float> &view,const plasma::Vector<4,float> &light);
#endif
}
}

