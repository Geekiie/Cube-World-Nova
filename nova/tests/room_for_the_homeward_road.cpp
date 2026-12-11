#include "cube/CrownGatehouse.h"
#include <cstdio>
#include <cstdlib>
namespace gate=cube::crownentry;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
static void ticks(gate::Lane &g,const gate::Traffic &t,int n){for(int i=0;i<n;++i){gate::advance(g,t);check(!(g.raise[0]&&g.raise[1]),"interlock");}}
int main(){
    gate::Lane g;gate::Traffic street,city,both,chamber;
    gate::observe(city,gate::Rear-3,0,2,1);check(city.insideRequest,"novice requests departure from city");
    ticks(g,city,30);check(g.raise[gate::City]==gate::Lift,"inner grille opens for departure");
    gate::observe(chamber,-1,0,2,1);ticks(g,chamber,30);check(g.raise[gate::Street]==gate::Lift,"novice exits");
    ticks(g,street,1);ticks(g,chamber,55);check(!g.raise[gate::City],"novice cannot board inward");
    gate::observe(both,gate::Rear-4,0,2,90);gate::observe(both,gate::Front+4,0,2,82);
    gate::Lane contested;bool inner=false,outerAgain=false;
    for(int i=0;i<185;++i){ticks(contested,both,1);inner|=contested.raise[gate::City]==gate::Lift;
        if(inner && contested.raise[gate::Street]==gate::Lift)outerAgain=true;}
    check(inner && outerAgain,"both patient queues take turns");
    gate::Lane held;both.standing[gate::Street]=true;ticks(held,both,140);check(held.raise[gate::Street]==gate::Lift,"body under sheet");
    both.standing[gate::Street]=false;ticks(held,both,58);check(held.raise[gate::City]==gate::Lift,"opposite approach after clearing");
    std::puts("PASS: novice exit, admission, two steady queues, protected sill and clear boarding window.");
}
