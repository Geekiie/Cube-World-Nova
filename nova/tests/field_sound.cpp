#include "cube/FieldSound.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main() {
    using namespace cube::fieldsound;
    assert(bearing(0,0,107)==0 && bearing(0,-24,0)==0);
    assert(bearing(7,0,0)<-.8f && bearing(-7,0,0)>.8f);
    assert(bearing(7,0,180)>.8f && bearing(0,7,90)<-.8f);
    assert(std::abs(bearing(60,80,0)+.6f)<.001f);
    float mono[]{.707f,.707f,.125f,.08f,.19f,.22f};
    balance(mono,1,.75f);
    assert(std::abs(mono[0]-.3535f)<.0001f && mono[1]==.707f && mono[4]==.19f);
    float stereo[]{1,0,0,1,0,0};
    balance(stereo,2,-.75f);
    assert(stereo[0]<1 && stereo[0]>.6f && stereo[1]>.3f);
    assert(stereo[2]==0 && stereo[3]==.5f && stereo[4]==0 && stereo[5]==0);
    std::puts("Centered sounds, opposite sides, camera turns, stereo instrument transfer and surround sends retain their intended bearings.");
}
