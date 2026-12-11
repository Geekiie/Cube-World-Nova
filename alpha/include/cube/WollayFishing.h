#pragma once
#define NOVA_OWNED_NIBBLE 1
#include "cube/WollayAngling.h"
#include "cube/WollayRod.h"
#include "cube/Fixed.h"
#include <set>
#include <list>
#define NOVA_SHARED_CASTS 1

namespace cube {
class Creature;
class World;
class Zone;
struct Spawn;
struct Interaction;
struct ServerUpdates;
namespace angling {
struct Line {
    bool active=false, net=false, ice=false, luminous=false, braided=false, longRod=false, measureRelease=false;
    int commandMs=0, cooldown=0, clock=0, age=0;
    Command command=Pull;
    float depth=0, rod=0;
    plasma::Vector<3,float> aim{0,1,0};
    long long hooked=0, biting=0, approaching=0; // A free fish can leave this bait at any time.
    int nextReelSound=0;
    int biteAt=0;
    plasma::Vector<3,Fixed> lure{0,0,0};
    Fight fight;
};
bool showingRod(const Creature &);
bool landingPath(World &,const plasma::Vector<3,Fixed> &hand,const plasma::Vector<3,Fixed> &tip,
                 const plasma::Vector<3,Fixed> &fish,const plasma::Vector<3,Fixed> *iceOpening);
bool showingTackle(const Creature &);
void receiveRod(Creature &,const RodCue &);
bool admit(World &,const Spawn &);
bool stay(World &,Creature &);
void fordSchool(World &,Zone &);
// Revision 7: perch and char schools in deep enough river and brook water (appended actors).
void riverSchools(World &,Zone &);
void caveSchool(World &world,Zone &zone,int x,int y,int fishZ);
void populate(World &world, Zone &zone);
// Patch 723: the perch and char of one water are several breeds to look at (a spawn's look and name, after
// fillAppearance; a hash of its id, no rand()). The rod lands every perch breed as a Perch.
void breed(Spawn &);
void openWaterShoals(World &,Zone &);   // patch 723: shoals of the sea and the great lakes, after every older spawn
void pondKeeper(World &,Zone &,int seed,int centerX,int centerY,float radius,int grade);
// A tackle keeper's word on the rare waters (one per day), or nullptr for anyone else.
const wchar_t *keeperTip(const World &,const Creature &);
plasma::Vector<3,float> castAim(World &,const Creature &,const plasma::Vector<3,Fixed> &camera,const plasma::Vector<3,float> &ray);
void newWaters(World &world,Zone &zone,int townSeed,int centerX,int centerY,float radius,int floor,bool city);
void input(World &world, Creature &player, const Interaction &event, ServerUpdates &out, std::set<Zone*> &changed);
void tick(World &,const std::list<Creature *> &players,int ms,ServerUpdates &,std::set<Zone*> &changed);
}
}

