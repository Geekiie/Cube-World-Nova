#include "cube/WollayCampMusic.h"
#if __has_include("cube/FieldMusic.h")
#include "cube/FieldMusic.h"
#endif
#include <cassert>
#include <cstdio>
using namespace cube::campmusic;
int main() {
    assert(bedside(true,true,7,7,true,true,true));
    assert(!bedside(false,true,7,7,true,true,true));
    assert(!bedside(true,false,7,7,true,true,true));
    assert(!bedside(true,true,7,8,true,true,true));
    assert(!bedside(true,true,7,7,false,true,true));
    assert(!bedside(true,true,7,7,true,false,true));
    assert(!bedside(true,true,7,7,true,true,false));
    assert(weather(true,1.38f)==Rain && weather(false,1.38f)==Wind && weather(false,.65f)==Quiet);
    for(auto air:{Wind,Rain}) {
        Player c;
        int count=0;
        for(int t=100;t<=94000;t+=100) {
            auto a=c.advance(100,true,12,air);
            if(a.weather==Quiet) continue;
            assert(t>=2800 && t<=7000 && a.weather==air && a.gain>0 && a.gain<=.30f);
            assert(a.pitch==(air==Wind?windNotes:rainNotes)[count].pitch); ++count;
        }
        assert(count==(air==Wind?4:5));
    }
    Player c;
    for(int i=0;i<1000;++i) assert(c.advance(100,false,1,Rain).weather==Quiet);
    for(int i=0;i<1000;++i) assert(c.advance(100,true,1,Quiet).weather==Quiet);
    assert(c.advance(100,true,1,Wind).weather==Wind);
    assert(c.advance(10,true,1,Rain).weather==Quiet && c.playing==Quiet);
    for(int i=0;i<10;++i) assert(c.advance(50,true,1,Rain).weather==Quiet);
    Player leaving;
    for(int i=0;i<28;++i) leaving.advance(100,true,2,Rain);
    assert(leaving.playing==Rain);
    assert(leaving.advance(100,false,2,Rain).weather==Quiet && leaving.playing==Quiet);
    for(int i=0;i<100;++i) assert(leaving.advance(100,true,3,Rain).weather==Quiet);
#if __has_include("cube/FieldMusic.h")
    using namespace cube::fieldmusic;
    assert(choose(true,true,true,true,true,true)==Theme::Peril);
    assert(choose(false,true,true,true,true,true)==Theme::Wonder);
    assert(choose(false,false,true,true,true,true)==Theme::Hollow);
    assert(choose(false,false,false,true,true,true)==Theme::Rain);
    assert(choose(false,false,false,false,true,true)==Theme::Water);
    assert(choose(false,false,false,false,false,true)==Theme::Hearth);
    assert(choose(false,false,false,false,false,false)==Theme::Meadow);
    Score journey;
    assert(!journey.listen(1000,2015) && journey.listen(800,2015));
    assert(!journey.available(Theme::Water));
    assert(journey.listen(23000,2015) && !journey.available(Theme::Water));
    assert(journey.listen(1200,2015) && journey.available(Theme::Water));
    journey.heard(Theme::Water,7u);
    assert(!journey.available(Theme::Water) && !journey.available(Theme::Meadow));
    assert(journey.listen(12000,2015));
    assert(!journey.available(Theme::Hearth));
    assert(journey.listen(31000,2015) && !journey.available(Theme::Hearth));
    assert(journey.listen(150000,2015) && journey.available(Theme::Hearth));
    journey.heard(Theme::Hearth,7u);
    assert(journey.available(Theme::Peril));journey.heard(Theme::Peril,7u);
    assert(!journey.available(Theme::Peril) && journey.listen(24000,2015) && journey.available(Theme::Peril));
    assert(journey.available(Theme::Wonder));journey.heard(Theme::Wonder,7u);
    assert(journey.listen(32000,2015) && !journey.available(Theme::Wonder));
    assert(journey.listen(39000,2015) && journey.available(Theme::Wonder));
    assert(!journey.listen(300,691) && journey.last==Theme::None);
#endif
    std::puts("Camp bed, hearth, occupant, weather, both note sequences, interruption and silence passed.");
}
