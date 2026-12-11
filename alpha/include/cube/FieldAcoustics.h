#pragma once
#include <algorithm>
#include <cmath>

namespace cube { namespace acoustics {
enum Call { Insects, Bird, Drop, Gravel, Wing, Ice, Timber, Ember };
struct Habitat { Call first, second, third; };
inline Habitat floorVoices(int look) {
    switch(look) {
    case 0: case 8: case 72: case 99: return {Insects,Bird,Drop};
    case 9: case 12: case 33: case 49: case 65: return {Insects,Drop,Wing};
    case 13: case 26: case 71: return {Insects,Gravel,Wing};
    case 17: case 24: case 52: case 85: case 87: return {Timber,Gravel,Wing};
    case 25: case 35: case 68: case 78: return {Wing,Drop,Gravel};
    case 44: case 77: return {Ember,Gravel,Ember};
    case 45: case 95: return {Ice,Gravel,Ice};
    case 18: case 28: case 47: case 64: case 96: return {Drop,Wing,Drop};
    case 34: case 53: case 76: case 98: return {Gravel,Ice,Gravel};
    case 27: case 81: return {Gravel,Wing,Gravel};
    default: return {Drop,Gravel,Wing};
    }
}
// Patch 713 (the player, 2026-12-08: "Idk why there's the echo cave drips in the mudroot burrows. this is like dirt,
// and stuff, there's no water drops and it's not a cave. Make sure those sounds only appear in appropriate areas"):
// what a floor is made of decides what is heard in it. dripping: a wet cave whose roof drips everywhere;
// family: the theme's base gallery (deep_floors Theme::base: 0 stone and crystal, 1 works and mines, 2 wet caves,
// 3 roots and earth, 4 fungus and fire, 5 ruins and crypts). Hard walls answer a sound; earth, roots and fungus
// swallow it.
inline bool dripping(int look) {
    switch(look) {
    case 1: case 2: case 4: case 10: case 11: case 18: case 22: case 28: case 31: case 35: case 36: case 41:
    case 43: case 47: case 54: case 60: case 64: case 75: case 96: return true;
    default: return false;
    }
}
inline float resonance(int family) { return family==0 || family==2 || family==5?1.f:family==1?.5f:0.f; }
struct Source {
    float strength=0,dx=0,dy=0,mass=0;
    void offer(float x,float y,float z,float radius,float weight=1.f) {
        const float dist=std::sqrt(x*x+y*y+z*z);
        const float share=(std::max)(0.f,1.f-dist/radius);
        const float gain=weight*share*share*(3.f-2.f*share);
        mass+=gain;
        if(gain>strength){strength=gain;dx=x;dy=y;}
    }
    // The player, 2026-12-06: "The volume of the water should be proportional to the amount of water that's
    // flowing and at what steepness." Each sample is offered with its steepness as its weight; this
    // then scales the loudest of them by how much water was heard in all: one thread of water is
    // under half as loud as a broad reach of the same grade.
    // Returns how thin the water was (1: a single thread, 0: a broad reach). `floor` is what a thread
    // keeps of the bed's own level; the rest of a thread is heard as a trickle instead.
    float settle(float floor=.42f) {
        if(strength<=0.f)return 0.f;
        const float others=(std::max)(0.f,mass/strength-1.f);
        const float thin=std::exp(-others/3.5f);
        strength*=floor+(1.f-floor)*(1.f-thin);
        return thin;
    }
};
inline int reefVoice(int kind) {
    switch(kind) {
    case 1: case 4: case 6: return 0; // bottom dwellers: shell and gravel contact
    case 5: case 8: case 10: return 1; // a low sound carries from the deeper swimmers
    case 0: case 2: case 3: case 7: case 9: return 2;
    default: return -1;
    }
}
struct Soundscape {
    int seed=0, poll=0, nextCall=2700, look=-1;
    unsigned random=1;
    bool active=false, underground=false, outdoors=false, submerged=false, station=false;
    Habitat calls={Insects,Bird,Insects};
    // The player, 2026-12-06: "The type of water sound should also change from like light flowing, trickling,
    // rough rivers, waterfalls, etc". stream: level river water; brook: water stepping down a block or
    // two; rapids: spills of three to six blocks; falls: higher ones and the great falls; trickle: how
    // much of the stream or brook was only a thread of water.
    Source brook,falls,shore,stream,rapids;
    float trickle=0,trickleDx=0,trickleDy=0;
    float current[8]{},pan[6]{};
    // Patch 712 (the player: a cave "sounds like I'm at a beach, but I should be hearing more cave drop sounds",
    // "bugs more constant background chirps depending on if I'm like near areas where they should be",
    // "add some kind of echo ... a wet cave"). pool: still water near the listener underground, heard as
    // drips; green: grown ground near them, heard as insects (0..1 in greenLevel); damp: how wet the place
    // is (smoothed), which deepens the echo; cave: the two beds' current levels (drips, insects).
    Source pool,green;
    float greenLevel=0,damp=0,cave[2]{};
    int family=-1;   // patch 713: the floor's base gallery (-1: no themed floor: a natural cave, a cellar, a stair)
    unsigned draw() {random=random*1664525u+1013904223u;return random>>8;}
};
} }
