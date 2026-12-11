#include "WollayFishing.cpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_day=9;w->m_name="The deep";check(w->m_database.open("released.db"),"db");
    auto *r=new Region;w->m_regions[0][0]=r;r->m_zones[0][0]=new Zone;Creature p(33);p.m_legacySeal[0]=33;
    auto *f=new Creature(83);w->m_creatures[f->m_id]=f;f->m_entityData.hp=20;f->m_entityData.position={64,62,20};f->m_fishingOwner=p.m_id;
    p.m_line.active=p.m_line.measureRelease=true;p.m_line.hooked=f->m_id;ServerUpdates out;
    const auto key=angler_book::ownerKey(p,true);check(w->m_database.write(key,"bad",3),"stall book");
    check(!angling::letFishSwim(*w,p,*f,angling::Perch,out) && f->m_fishingOwner==33 && out.scarPassages.empty(),"failure leaves fish in hand");
    check(w->m_database.erase(key) && angling::letFishSwim(*w,p,*f,angling::Perch,out),"retry");
    angler_book::Index saved,kept;check(angler_book::index(w->m_database,key,saved) && saved.latest==1 &&
        angler_book::index(w->m_database,angler_book::ownerKey(p),kept) && !kept.latest,"separate pages");
    w->m_database.close();check(w->m_database.open("released.db"),"cold");out.scarPassages.clear();
    check(angler_book::offerOnJoin(*w,p,out) && out.scarPassages.size()==1 && out.scarPassages.front().reply==angler_book::ReleaseIndex,"only release book noticed");
    angler_book::requestNext(p,saved.realm,0,1,true);check(!p.m_interactions.empty(),"request");const auto req=p.m_interactions.front();
    out.scarPassages.clear();angler_book::sendPage(*w,p,req,out);check(out.scarPassages.size()==1 && out.scarPassages.front().reply==angler_book::ReleasePage &&
        out.scarPassages.front().position==f->m_entityData.position && int(out.scarPassages.front().anchor)==9,"authentic signed page");
    Creature other(44);other.m_legacySeal[0]=44;out.scarPassages.clear();angler_book::sendPage(*w,other,req,out);
    check(out.scarPassages.empty(),"another traveler cannot read");std::puts("PASS: failed measurement save, retry, separate retained and released books, cold receipt and a different angler.");
}
