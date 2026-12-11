#pragma once
// Test harness only (NOVA_PLAYTEST_UI "slay", PlaytestUi.h): blows the harness asks the local host to land, so a
// route test can fell a floor's keeper and watch what follows. The host's world step takes them among the
// frame's incoming hits (WorldUpdate.cpp); nothing fills the queue in play.
#include "cube/HitPacket.h"
#include <list>
#include <mutex>
namespace cube::playtest_slay {
inline std::mutex &guard() { static std::mutex m; return m; }
inline std::list<HitPacket> &queue() { static std::list<HitPacket> q; return q; }
inline void ask(const HitPacket &hit) { std::lock_guard<std::mutex> lock(guard()); queue().push_back(hit); }
inline std::list<HitPacket> take() {
    std::lock_guard<std::mutex> lock(guard());
    std::list<HitPacket> out; out.swap(queue());
    return out;
}
}
