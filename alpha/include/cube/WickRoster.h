#pragma once
#include "cube/Wick.h"
namespace cube { namespace wick {
enum class Role { Guard, Blade, Pike, Archer, Mage, Maul, Beast, Shade };
int kind(int tag);
Role role(int tag);
const char *actorName(int tag);
inline bool foe(int t) { return marked(t) && area(t)<Count && slot(t)<=12 && kind(t)>=0; }
} }
