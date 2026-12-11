#pragma once
#include <atomic>
namespace cube {
// Runtime pickup gestures refer to the current incarnation of a loose item.
inline unsigned freshPickupKey() {
    static std::atomic<unsigned> last{0};
    unsigned key;
    do { key=last.fetch_add(1,std::memory_order_relaxed)+1u; } while(!key);
    return key;
}
}
