#include "cube/StormWeather.h"
#include "cube/Region.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool ok,const char *what) { if(!ok){puts(what);std::exit(1);} }
int main(){
    Region::Record town{}; town.kind=Region::Record::SceneryCity;
    constexpr int edge=BlocksPerSceneryRecord*20;
    town.center[0]=edge-12; town.center[1]=edge+40; town.radius=190;
    auto record=[&](int x,int y)->Region::Record* {return x==19 && y==20?&town:nullptr;};
    check(storm::inTownShelter(edge+110,edge+60,record),"neighbor record protects town gate");
    check(storm::inTownShelter(edge+304,edge+40,record),"individual candidate inside shelter");
    check(!storm::inTownShelter(edge+335,edge+40,record),"wilderness beyond shelter accepts weather");
    check(storm::continuousClock(6,86399000,7,800),"midnight");
    check(!storm::continuousClock(7,20000,7,3000) && !storm::continuousClock(7,7000,7,32000),"reject clock jumps");
    float last=1.f;
    for(int d=0;d<=250;++d){
        const float a=storm::boltVisibility(float(d),220.f);
        check(a>=0 && a<=last && (d<220 || a==0),"continuous horizon");last=a;
    }
    int strikes=0;
    int fronts=0;
    for(int stormDay=0;stormDay<4096 && fronts<4;++stormDay) {
      if(sky::at(733u,stormDay,15*3600000).weather!=sky::Weather::Thunder)continue;
      ++fronts;
      for(int local=0;local<storm::SlotsPerDay;++local)for(int col=1;col<=5;++col)for(int row=2;row<=6;++row){
        const int slot=stormDay*storm::SlotsPerDay+local;
        storm::Bolt bolt{};
        if(!storm::bolt(733u,slot,col,row,bolt))continue;
        const int day=slot/storm::SlotsPerDay,when=(slot%storm::SlotsPerDay)*storm::SlotGameMs+bolt.atMs;
        if(when<28000)continue;
        storm::Bolt b{};
        check(storm::due(733u,col,row,day,when-1,day,when,b),"on-time scheduled strike");
        check(!storm::due(733u,col,row,day,when-28000,day,when,b),"stale strike after clock correction");
        ++strikes;
      }
    }
    check(fronts==4 && strikes>0,"four actual thunder fronts schedule real strikes");
    printf("PASS %d scheduled wilderness strikes, settlement edge, midnight, stale clock and continuous fog horizon.\n",strikes);
}
