#include "cube/FieldSky.h"
#include "cube/FieldSightings.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    using namespace cube;
    assert(legends::bearing(0,100)==0 && legends::bearing(100,0)==2);
    assert(legends::bearing(0,-100)==4 && legends::bearing(-100,0)==6);
    for (auto seed:{2015,2017,763429}) {
        auto meridian=voices::site(wollay::crownPlan(seed),voices::Celestial);
        int sightings=0, quiet=0;
        bool shifted=false;
        for (int day=0;day<192;++day) {
            for (int minute=0;minute<1440;minute+=15) {
                auto star=stars::bell(seed,day,minute*60000,meridian.u-600,meridian.v);
                if (!star.visible) {++quiet;continue;}
                ++sightings;
                assert(star.dx==1.f && star.dy==0.f);
                auto other=stars::bell(seed,day,minute*60000,meridian.u+600,meridian.v);
                assert(other.visible && other.dx==-1.f && other.dy==0.f);
                assert(!stars::bell(seed,day,minute*60000,meridian.u-6500,meridian.v).visible);
                auto clapper=stars::point(star,0),rim=stars::point(star,4);
                assert(clapper[2]<rim[2] && clapper[0]==82.f);
                auto later=stars::bell(seed,day,(minute+1)*60000,meridian.u-600,meridian.v);
                if (later.visible && std::abs(star.turn-later.turn)>.001f) shifted=true;
            }
        }
        assert(shifted && sightings>0 && quiet>40*sightings);
        std::printf("Seed %d: five-star bell visible in %d of %d sampled quarters, both sides of the meridian.\n",
                    seed,sightings,quiet+sightings);
    }
}
