#pragma once
#include "cube/Zone.h"
#include <array>
#include <cstddef>
#include <cstring>

namespace cube { namespace hull_snapshot {
constexpr int limit=16384;
constexpr unsigned heartbeat=240;
// Send initial/membership changes immediately, refresh moving positions four
// times a second, and send just one empty snapshot after the last departure.
inline bool due(unsigned tick,unsigned previous,int count,int previousCount) {
    return count!=previousCount || (count>0 && tick-previous>=heartbeat);
}
using State=Zone::AirshipState;
using Record=std::array<unsigned char,sizeof(State)>;
inline Record encode(const State &state) {
    // Preserve Alpha's contiguous PacketObjects ABI. The gaps between members
    // are zero, independent of the allocator that furnished the live hull.
    Record bytes{};
    auto put=[&](std::size_t at,const auto &value) {std::memcpy(bytes.data()+at,&value,sizeof(value));};
    put(offsetof(State,id),state.id);
    put(offsetof(State,unused08),state.unused08);
    put(offsetof(State,position),state.position);
    put(offsetof(State,velocity),state.velocity);
    put(offsetof(State,rotation),state.rotation);
    put(offsetof(State,home),state.home);
    put(offsetof(State,heading),state.heading);
    put(offsetof(State,destination),state.destination);
    put(offsetof(State,state),state.state);
    return bytes;
}
}}
