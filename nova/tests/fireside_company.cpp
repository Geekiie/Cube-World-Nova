#include "cube/CampfireRest.h"
#include <cstdlib>
#include <cstdio>
using namespace cube::campfire;
static void check(bool condition,const char *message) {
    if (!condition) { std::puts(message); std::exit(2); }
}
int main() {
    Rest r;
    for (int i=0;i<4000;++i) gather(r,1,false,true,0,false);
    check(r.restMs==3000 && r.nightMs==0,"fractional daylight sleep");
    for (int i=0;i<1000;++i) gather(r,17,true,false,987,false);
    check(r.sharedMs==17000 && r.nightMs==17000,"companion shares seventeen seconds");
    gather(r,250,true,false,987,true);
    check(r.sharedMs==17000 && r.restMs==20000,"combat earns no rest");
    gather(r,250,true,false,0,false);
    gather(r,120,true,false,988,false);
    check(r.sharedMs==120,"a newly arrived pet starts at arrival");
    auto &hearth=rest(); hearth=Rest();
    for(int i=0;i<2000;++i) gather(hearth,200,false,false,0,false);
    hearth.ownCamp=hearth.lantern=true;
    gather(hearth,16,true,false,988,false);
    check(finish(1000) && hearth.tier==1 && hearth.until==361000,"daylight is not a full night");
    check(hearth.sharedMs==0 && hearth.companion==0 && hearth.restMs==0 && !hearth.lantern,"leaving the hearth");
    hearth=Rest(); hearth.ownCamp=hearth.lantern=true; hearth.meal=Hearty;
    for(int i=0;i<400;++i) gather(hearth,250,true,false,988,false);
    check(finish(3000) && hearth.tier==3 && hearth.until==1803000,"lantern and hearty supper");
    check(!active(1803000) && benefitText(1803000).empty(),"benefit expires at deadline");
    puts("PASS actual companion time, swap and arrival, combat interruptions, four-millisecond precision, dusk, lantern, fish supper and expiry.");
}
