#pragma once
#include "cube/Vigil.h"
namespace cube { namespace vigil {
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
} }
