#pragma once
// Session-relative timing adapted from coremaze's Cube World System Time Overflow Fix
// https://github.com/coremaze/Cube-World-System-Time-Overflow-Fix
// One thread-safe origin per executable. Read a monotonic clock, so neither
// system uptime nor adjustment of the wall clock can move the simulation.
#include <chrono>
#include <cstdint>
namespace cube::session_clock {
using Clock = std::chrono::steady_clock;
inline std::uint64_t elapsed(Clock::time_point origin, Clock::time_point now)
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(now - origin).count();
}
inline std::uint64_t milliseconds()
{
    static const auto origin = Clock::now();
    return elapsed(origin, Clock::now());
}
// Legacy render APIs take a signed int, and zero means no remesh pending.
inline int stamp() { return 1 + int(milliseconds() % 2147483646ull); }
}
