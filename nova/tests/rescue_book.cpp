#include "cube/GuildContracts.h"
#include <cstdio>
#include <cstring>

int main() {
    using namespace cube::guild;
    Book book;
    auto &job=book.jobs[4];
    job.kind=Rescue;job.floor=6;job.needed=1;job.flags=(1<<1)|(1<<2)|(4<<3);
    const int original=job.flags;
    for(int member:{0,3}) {
        job.flags|=scoutWound(member);
        if(!needsCare(job,member))return 1;
        job.flags|=scoutCare(member);
        if(needsCare(job,member))return 2;
    }
    job.flags|=EscortFlag;
    for(int a=0;a<=3;++a) for(int b=0;b<=3;++b) {
        setTrailStage(job,0,a);setTrailStage(job,3,b);
        Book restored;std::memcpy(&restored,&book,sizeof(book));
        auto &again=restored.jobs[4];
        if(trailStage(again,0)!=a || trailStage(again,3)!=b || (again.flags&255)!=original ||
           !(again.flags&EscortFlag) || needsCare(again,0) || needsCare(again,3))return 3;
    }
    job.flags&=~(scoutCare(3)|EscortFlag);
    if(!needsCare(job,3) || needsCare(job,0) || trailStage(job,0)!=3 || trailStage(job,3)!=3)return 4;
    std::puts("Both scout wounds, separate dressings and independent three-stage escort paths survive guild-book serialization.");
}
