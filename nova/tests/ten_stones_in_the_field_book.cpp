#include "cube/MineralBook.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool yes,const char *s){if(!yes){std::fprintf(stderr,"Failed: %s\n",s);std::exit(1);}}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_name="Ten stones";check(w.m_database.open("minerals.db"),"db");
    Creature p(37),guest(38);p.m_legacySeal[0]=24;guest.m_legacySeal[0]=25;mineral_book::Book book;bool fresh=false;
    for(int k=0;k<ore_blocks::KindCount;++k){
        check(w.m_database.writeAtomically([&]{return mineral_book::record(w.m_database,p,k,{2048*k,19,-120+k,3+k},book,fresh);}) && fresh,"first sample");
        auto e=mineral_book::page(w,p,book,k);
        check(mineral_book::addressed(e,w,p) && !mineral_book::addressed(e,w,guest) && e.move==(k==9),"signed cut");
    }
    check(book.mask==1023 && mineral_book::record(w.m_database,p,0,{71,33,45,18},book,fresh) && !fresh && book.samples[0].day==3,"original cut");
    check(!mineral_book::record(w.m_database,guest,10,{2,2,2,2},book,fresh),"invalid mineral");
    w.m_database.close();check(w.m_database.open("minerals.db"),"cold");
    ServerUpdates out;mineral_book::restore(w,guest,out);check(out.scarPassages.empty(),"other traveler");
    mineral_book::restore(w,p,out);check(out.scarPassages.size()==10,"ten recovered pages");mineral_book::restore(w,p,out);check(out.scarPassages.size()==10,"no redundant replay");
    int completions=0;for(const auto &e:out.scarPassages){completions+=e.move;check(e.depth==3+e.layer && int(e.position[2])==-120+e.layer,"first depth and date");}
    check(completions==1,"single completion site");
    auto &e=out.scarPassages.front();e.layer=11;check(!mineral_book::addressed(e,w,p),"invalid packet");
    std::puts("PASS: ten minerals, different regions and depths, first-day persistence, private records, single completion site, bounded reunion on cold join.");
}
