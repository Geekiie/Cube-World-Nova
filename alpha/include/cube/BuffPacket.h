#pragma once
#include "cube/Creature.h"
#include <cstddef>

namespace cube {
// A buff message containing two creature identifiers followed by the buff payload.
struct BuffPacket {
    long long sourceId;
    long long targetId;
    Creature::Buff buff;
};
static_assert(offsetof(Creature::Buff,strength)==4 && offsetof(Creature::Buff,sourceId)==16 &&
              sizeof(BuffPacket)==40, "Buff visuals must preserve the network layout");
}
