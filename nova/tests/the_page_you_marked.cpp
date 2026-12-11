#include "cube/GuildJournalPage.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace page=cube::guild::journal_page;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    auto full=page::fit(4,3,201.f,50.f,28.f);
    check(!full.paged && full.first==0 && full.end==4,"four full rows");
    check(page::fit(0,0,10,50,30).end==0,"empty book");
    for(int selected=0;selected<23;++selected){
        auto s=page::fit(23,selected,209.f,50.f,29.f);
        check(s.paged && s.capacity==3 && s.first<=selected && selected<s.end && s.end<=23,"selected row visible");
    }
    auto low=page::fit(14,88,41.f,52.f,27.f);check(low.first==13 && low.end==14,"short window and list shrink");
    ServerUpdates::ScarPassage job{};job.position={125,245,31};job.layer=3;job.move=2;job.discoveries=17;job.archiveDone=7;
    auto pack=[](unsigned reward,int state,int count,int slot){return static_cast<long long>(reward|(static_cast<unsigned long long>(state)<<32)|(static_cast<unsigned long long>(count)<<40)|(static_cast<unsigned long long>(slot)<<48));};
    job.anchor=pack(850,1,6,2);const auto mark=page::notice(job);
    Interaction ask{};ask.position=mark.place;ask.pickupKey=mark.stamp;
    check(page::matches(job,ask,2) && !page::matches(job,ask,3),"chosen slot");
    job.depth=3;job.deepest=-57;job.anchor=pack(850,9,6,2);
    check(page::matches(job,ask,2),"progress, readiness and return route can change");
    auto other=job;other.position[2]+=1;check(!page::matches(other,ask,2),"new posting day");
    other=job;other.position[0]+=1;check(!page::matches(other,ask,2),"different hall");
    other=job;other.discoveries++;check(!page::matches(other,ask,2),"different subject");
    other=job;other.archiveDone++;check(!page::matches(other,ask,2),"different floor");
    other=job;other.anchor=pack(850,9,4,2);check(!page::matches(other,ask,2),"different quota");
    other=job;other.anchor=pack(853,9,6,2);check(!page::matches(other,ask,2),"different purse");
    std::puts("PASS: full, cramped and empty books, every selected page, signed notice identity, replacement and genuine progress.");
}
