#include "cube/WollayGrovePortal.h"
#include "cube/WollayImperialOutpost.h"
#include "cube/WollayFortressWraith.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace cube::wollay;
    // The occupied original far pad was two to four blocks from the two
    // native patrols. A negative-Y alternative remains near the inscribed stone.
    struct Rider {double x,y;float center,width,height;};
    const Rider riders[]={{8342348.8,8388018.46,113.41f,3.92f,8.82f},
                          {8342341.31,8388025.95,114.16f,3.70f,8.32f},
                          {8342349.97,8388026.81,113.60f,4.09f,9.20f}};
    int first=-1,index=0;
    for (const auto &pad:groveArrivalPads) {
        bool clear=true;
        for (const auto &r:riders) {
            clear&=!groveLandingOccupied(float(8342340.5+pad[0]-r.x),float(8388018.5+pad[1]-r.y),
                                         111.f,r.center,r.width,r.height,true);
        }
        if (clear && first<0) first=index;
        ++index;
    }
    assert(first>=0 && first<index && groveArrivalPads[first][1]<0);
    // The current pad order deliberately tries the safe side first. A second
    // traveler standing there still leaves a distinct landing for an arrival.
    bool alternative=false;
    for(const auto &pad:groveArrivalPads) {
        if(groveLandingOccupied(float(pad[0]-groveArrivalPads[first][0]),float(pad[1]-groveArrivalPads[first][1]),
                                111.f,112.f,1.f,2.f,false)) continue;
        bool clear=true;
        for(const auto &r:riders)
            if(groveLandingOccupied(float(8342340.5+pad[0]-r.x),float(8388018.5+pad[1]-r.y),
                                    111.f,r.center,r.width,r.height,true)) clear=false;
        if(clear) alternative=true;
    }
    assert(alternative);
    assert(!groveLandingOccupied(0,0,45,114,4,9,true));
    assert(groveLandingOccupied(.3f,.5f,110,111,1,2,false));
    assert(!groveLandingOccupied(3,0,110,111,1,2,false));
    assert(groveSaddleHeight>9 && groveSaddleForward>2);
    assert(groveStep(-2.88, .1) && groveStep(2.88, .1));
    assert(!groveStep(-3.46, .1) && !groveStep(3.46, .1) && !groveStep(0, 6.51));
    static_assert(sizeof easternGlyphs/sizeof *easternGlyphs == 9 && sizeof westernGlyphs/sizeof *westernGlyphs == 9);
    assert(easternGlyphs[4].x>easternGlyphs[0].x && westernGlyphs[4].x<westernGlyphs[0].x);
    assert(easternGlyphs[8].z==40 && westernGlyphs[8].z==40);
    assert(imperialReliefTrooper(0x51540605) && imperialReliefTrooper(0x51540606));
    assert(!imperialReliefTrooper(0x51540604) && !imperialReliefTrooper(0x51540607));
    assert(wraithReach(1.8f)==1.f && wraithReach(7.f)==0.f && wraithReach(17.f)==0.f);
    assert(wraithReach(2.7f)>wraithReach(4.f) && wraithReach(4.f)>wraithReach(5.9f));
    assert(crossesSun(-6,0,1, 6,0,1) && crossesSun(0,1,1,0,1,1));
    assert(!crossesSun(-6,3.9f,1,6,3.9f,1) && !crossesSun(-6,0,5,6,0,5));
    std::printf("Native far-rune alternate pad %d, clear vertical and peer cases, raised saddle, two troop sockets and graduated Wraith reach passed.\n",first);
}
