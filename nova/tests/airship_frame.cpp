#include "cube/AirshipSnapshot.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace cube::hull_snapshot;
    assert(due(73,0,0,-1));
    assert(!due(840,73,0,0));
    assert(due(90,73,3,0));
    assert(!due(309,90,3,3));
    assert(due(330,90,3,3));
    assert(due(331,330,0,3));
    assert(!due(500000,331,0,0));
    assert(due(160,0xffffff00u,1,1));
    for(unsigned char type:{0,0xb7,0xb8}) {
        State active;
        active.id=0x5a128468300002ll+type;
        active.unused08=type;
        active.home={cube::Fixed(8340625)+.5f,cube::Fixed(8387676)+.5f,cube::Fixed(-55)+.5f};
        active.destination=active.home;
        active.destination[0]-=cube::Fixed(34);
        active.position=active.home;
        active.position[0]-=cube::Fixed(9.125f);
        active.velocity={-3.2f,.84f,.35f};
        active.rotation=32.75f;active.heading=17213.f;active.state=3;
        const auto frame=encode(active);
        State received;
        std::memcpy(&received,frame.data(),frame.size());
        assert(received.id==active.id && received.unused08==type && received.home==active.home);
        assert(received.position==active.position && received.destination==active.destination);
        assert(received.velocity==active.velocity && received.rotation==active.rotation);
        assert(received.heading==active.heading && received.state==active.state);
        // The legacy raw receiver ignores these bytes, regardless of native alignment.
        for(std::size_t i=offsetof(State,unused08)+1;i<offsetof(State,position);++i)assert(frame[i]==0);
        for(std::size_t i=offsetof(State,state)+1;i<sizeof(State);++i)assert(frame[i]==0);
    }
    std::printf("3 native hull kinds round-tripped across %zu-byte legacy records, including negative depth, fractional angles and phase. Snapshot cadence, removals and rollover passed.\n",sizeof(State));
}
