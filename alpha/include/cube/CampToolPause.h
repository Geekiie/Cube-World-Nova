#pragma once
#include <cstdint>

namespace cube { namespace wollay {
// A held camp tool briefly names its action when the traveler stops to use it.
// A new look or a new stop can offer it again. World geometry is inspected once.
struct CampToolPause {
    int gesture = -1;
    std::uint64_t since = 0;
    bool checked = false, clear = false;

    template<class Ground>
    bool visible(int next, std::uint64_t now, Ground ground) {
        if (next != gesture || now < since) {
            gesture=next;
            since=now;
            checked=false;
            clear=false;
        }
        if (next < 0 || now-since < 650 || now-since >= 3250) return false;
        if (!checked) {
            clear=ground();
            checked=true;
        }
        return clear;
    }
};
} }
