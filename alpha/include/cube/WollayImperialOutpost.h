#pragma once

namespace cube::wollay {
// These two persisted quest nodes share the deck, descent and ground garrison.
constexpr bool imperialReliefTrooper(int node) {
    return node==0x51540605 || node==0x51540606;
}
}
