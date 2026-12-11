#include "WollayJourney.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace j=cube::journey;
static void check(bool ok,const char *why){if(!ok){std::puts(why);std::exit(2);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);
    auto other=std::make_unique<World>(nullptr,false);
    Creature first(11),second(94),foe(107);
    check(j::concordPair(11,94)==j::concordPair(94,11),"pair symmetric");
    check(j::concordPair(11,94)!=j::concordPair(11,94+(1LL<<32)),"full-width partner id");
    check(j::concordQueue(*w,first,second,foe,j::ConcordCircle,1.f,251),"queue new pair");
    auto &b=j::concordBook(*w);
    check(b.running.size()==1 && b.pairRest.size()==1 && b.foeRest.size()==1,"queue reserves pair and foe");
    check(j::concordBook(*other).running.empty(),"another world has no pending attack");
    ServerUpdates out;std::set<Zone*> changed;
    concord::step(*w,16,out,changed);
    check(b.running.empty() && b.pairRest.empty() && b.foeRest.empty(),"interrupted before release");
    check(out.particles.empty() && out.sounds.empty(),"interrupted windup is quiet");
    for(int n=0;n<8;++n){
        Creature a(501LL+n),f(701LL+n);
        check(j::concordQueue(*w,a,second,f,j::ConcordSkyfall,1.f,300),"available effect slot");
    }
    const size_t pairs=b.pairRest.size(),targets=b.foeRest.size();
    check(!j::concordQueue(*w,first,second,foe,j::ConcordCross,1.f,300),"full effects queue");
    check(b.pairRest.size()==pairs && b.foeRest.size()==targets && !b.foeRest.count(foe.m_id),"no fictitious cooldown");
    concord::step(*w,16,out,changed);
    check(b.running.empty() && b.pairRest.empty() && b.foeRest.empty(),"all canceled together");
    for(int n=0;n<110;++n)b.pairRest[{n+1000,3000}]=1;
    check(j::concordQueue(*w,first,second,foe,j::ConcordCross,1.f,100000),"new fight");
    check(b.pairRest.size()==1,"expired pairs pruned");
    puts("PASS world isolation, 64-bit party identity, queue capacity, eight interrupted windups, both cooldown refunds, stale pair cleanup.");
}
