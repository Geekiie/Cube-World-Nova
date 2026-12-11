#pragma once
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include <algorithm>

namespace cube::guild::journal_page {
struct Mark {
    plasma::Vector<3,int> place{-1,-1,-1};
    unsigned stamp=0;
    bool operator==(const Mark &other) const {return stamp==other.stamp && place==other.place;}
};
inline Mark notice(const ServerUpdates::ScarPassage &e) {
    const auto anchor=static_cast<unsigned long long>(e.anchor);
    unsigned hash=2166136261u;
    const unsigned words[]={unsigned(e.layer),e.discoveries,unsigned(e.archiveDone),unsigned(e.move),
                            unsigned(anchor),unsigned((anchor>>40)&255),unsigned((anchor>>48)&255)};
    for(unsigned v:words){for(int b=0;b<4;++b){hash=(hash^(v&255))*16777619u;v>>=8;}}
    return {{int(e.position[0]),int(e.position[1]),int(e.position[2])},hash?hash:1u};
}
inline bool matches(const ServerUpdates::ScarPassage &e,const Interaction &ask,int slot) {
    const auto id=notice(e);
    return int((static_cast<unsigned long long>(e.anchor)>>48)&255)==slot && ask.position==id.place && ask.pickupKey==id.stamp;
}
struct Slice {int first=0,end=0,capacity=1;bool paged=false;};
inline Slice fit(int n,int selected,float height,float pitch,float nav) {
    int room=(std::max)(1,int(height/pitch));
    if(n<=room)return {0,n,room,false};
    room=(std::max)(1,int((height-nav)/pitch));
    const int first=std::clamp(selected,0,n-1)/room*room;
    return {first,(std::min)(first+room,n),room,true};
}
}
