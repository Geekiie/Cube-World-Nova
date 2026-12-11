#include "WollayLocal.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool value,const char *why){if(!value){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_day=11;Creature p(41);ServerUpdates out;
    local::Memory memory;reedwake::Scene fair;fair.holiday=true;fair.fiber=true;Interaction a;a.pickupKey=77;
    const int ro=reedwake::Speaker+local::Cook;
    local::readCard(*w,p,a,ro,{12,20,10},472,memory,fair,out);
    auto page=out.scarPassages.back();check(page.player==41 && page.deepest==472 && page.discoveries==77 && page.layer==ro &&
        page.depth==((1<<reedwake::Recipe)|(1<<reedwake::Meal)) && !memory.bits && out.items.empty(),"reading Ro's menu cannot claim a dish");
    auto decide=[&](int place,int choice){return reedwake::decide(place,choice,fair,11,memory);};
    check(decide(ro,reedwake::Meal)==local::FullBowl && !(memory.bits&local::Recipe),"choose bowl before learning recipe");
    check(decide(ro,reedwake::Meal)==local::AlreadyServed,"same day serving");
    local::readCard(*w,p,a,ro,{12,20,10},472,memory,fair,out);check(!(out.scarPassages.back().depth&(1<<reedwake::Meal)),"spent dish removed");
    check(decide(ro,reedwake::Recipe)==local::Taught && decide(local::Pot,reedwake::Simmer)==local::Quiet,"ingredients missing");
    fair.food=true;check(decide(local::Pot,reedwake::Simmer)==local::Dinner,"chosen dish");
    check(decide(local::Weaver,reedwake::Weave)==local::Thread,"outdoor loom");
    fair.under=true;check(decide(local::Weaver,reedwake::Weave)==local::Quiet &&
        decide(reedwake::Speaker+local::WeaverGuest,reedwake::Weave)==local::Thread,"Wen brings loom work inside");
    check(decide(local::Bath,reedwake::Bathe)==local::Quiet && decide(local::Bath,100)==local::Quiet,"dry bank or unrelated action");
    fair.pool=true;check(decide(local::Bath,reedwake::Bathe)==local::Bathstone,"soaking");
    std::puts("PASS: read-only site cards, signed recipient and request, independent festival meal and recipe, real ingredients, covered loom, dry bank and invalid choice.");
}
