#pragma once
#include "cube/Vigil.h"
namespace cube {
struct Spawn;
namespace vigil {
void speakerRig(Spawn &);
enum class Role { Guard, Blade, Pike, Archer, Mage, Maul, Beast, Shade };
// Spawn addresses are local to a district. Actor kinds are shared across
// districts and must never be narrowed to a signed byte.
constexpr int FirstRegular=32, FirstSubordinate=160, FirstInvader=180, EndInvader=190, CastCount=193;
constexpr int LastRegularSlot=21, LastActorSlot=24;
int kind(int tag);
Role role(int tag);
const char *actorName(int tag);
inline bool foe(int t) { return marked(t) && area(t)<Count && slot(t)<=LastActorSlot && kind(t)>=0; }
inline bool principal(int t) { return slot(t)==Boss && foe(t); }
inline bool subordinate(int t) { return kind(t)>=FirstSubordinate&&kind(t)<FirstInvader; }
inline unsigned invasion(int t) {
    const int k=kind(t);
    return k<FirstInvader || k>=EndInvader ? 0u : 1u<<(k==188?26:25);
}
inline bool boss(int t) { return principal(t)||subordinate(t); }
namespace art {
// Native friendly joints. Each returning visitor reuses the same set of
// neutral pieces in the shrine, in the field, and on the other side of a gate.
enum class Friend { Keeper, Smith, Thief, Knight, Anri, Horace, Gael, Patches, Pilgrim,
                    Emma, Painter, Corvian, Lapp, Shira, Handmaid, Ludleth, Hag };
inline Friend traveler(int t) {
    int i=area(t),k=slot(t)-FirstNPC;
    switch(i) {
    case 1:return k==1?Friend::Smith:k==2||k==6?Friend::Thief:k==4?Friend::Handmaid:k==5?Friend::Ludleth:Friend::Keeper;
    case 2:return Friend::Thief;
    case 3:case 11:case 12:return Friend::Knight;
    case 4:return k?Friend::Horace:Friend::Anri;
    case 5:return k==3?Friend::Patches:k==2?Friend::Knight:Friend::Gael;
    case 7:return Friend::Anri;
    case 9:return k==3?Friend::Pilgrim:k==2?Friend::Knight:Friend::Anri;
    case 13:return Friend::Emma;
    case 20:return Friend::Keeper;
    case 21:case 23:return k?Friend::Corvian:Friend::Painter;
    case 22:return Friend::Corvian;
    case 24:case 26:return k?Friend::Hag:Friend::Lapp;
    default:return k?Friend::Lapp:Friend::Shira;
    }
}
}
} }
