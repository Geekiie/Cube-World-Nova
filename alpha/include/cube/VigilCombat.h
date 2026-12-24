#pragma once
#include <list>
#include <set>
#include "cube/Vigil.h"

namespace cube {
class Behavior;
struct HitPacket;
namespace vigil {
// Three NPC-only bytes in the native entity stream. An attack lands at 160.
// Rest, transition, guard and dodge poses instead use the entire 0..255 interval.
enum class Pose : unsigned char {
    Idle, Waken, Cut, Reverse, Lunge, Sweep, Slam, Charge, Leap, Shoot,
    Cast, Breath, Guard, Displace, Transform, Recoil, Dormant
};
Behavior *combatBehavior();
// Campaign strikes are submitted as requests by the owning traveler.
// Only the authoritative HP loss should drive a number or damage tally.
bool contact(World &,const HitPacket &);
bool concealed(const Creature &);
bool apart(World &,const Creature &,const Creature &);
Creature *relay(World &,Creature &,Creature *attacker,HitPacket &,ServerUpdates *);
Creature *contributor(World &,Creature &enemy,Creature *attacker);
void support(World &,Creature &patient,Creature *healer);
void departed(World &,long long id);
float wound(World &,Creature &target,Creature *attacker,float damage,bool charged=false);
void counter(World &,Creature &,Creature &,const HitPacket &,ServerUpdates &);
void fall(World &,Creature &,ServerUpdates &);
void hazards(World &,const std::list<Creature *> &,int milliseconds,ServerUpdates &,std::set<Zone *> &);
}
}
