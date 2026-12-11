#pragma once
#include <algorithm>
#include <array>
namespace cube { namespace legends {
struct MoonwakeFlight {
    std::array<unsigned char,16> owner{};
    unsigned seenAt=0;
    int held=0;
    bool observed=false,filed=false;
    void sample(const std::array<unsigned char,16> &seal,unsigned now,int ms,bool inWake) {
        if(owner!=seal || (observed && now-seenAt>800u)){held=0;observed=false;filed=false;owner=seal;}
        if(observed && now==seenAt)return;
        const int span=std::clamp(ms,0,400);
        const int credit=observed?(std::min)(unsigned(span),now-seenAt):span;
        held=std::clamp(held+(inWake?credit:-credit/2),0,30000);
        seenAt=now;observed=true;
    }
};
}}
