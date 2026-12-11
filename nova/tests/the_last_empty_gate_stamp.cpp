#include "WollayCrown.cpp"
#include "sqlite3.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;using namespace cube::wollay;namespace g=cube::crownentry;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);Creature p(19),visitor(20);p.m_legacySeal[0]=1;visitor.m_legacySeal[0]=2;
    ServerUpdates out;p.m_gateTraveler.arrive(1,9);fileGateArrival(*w,p,out,100);check(out.scarPassages.empty() && p.m_gateTraveler.waiting,"receipt failure leaves pending");
    check(w->m_database.open("roads.db"),"store");fileGateArrival(*w,p,out,2200);
    check(!p.m_gateTraveler.waiting && out.scarPassages.size()==1 && out.scarPassages.back().layer==1 && out.scarPassages.back().archiveDone==9,"original first day");
    p.m_gateTraveler.arrive(1,14);fileGateArrival(*w,p,out,3300);check(out.scarPassages.size()==1,"second visit");
    visitor.m_gateTraveler.arrive(1,15);fileGateArrival(*w,visitor,out,3400);check(out.scarPassages.size()==2 && out.scarPassages.back().player==20,"individual arrival");
    g::RoadBook book;check(readRoadBook(*w,traveler::key("nova/crown/roads/v1/",p.m_legacySeal.data()),book) && book.day[1]==9 && book.day[0]<0,"read back");
    p.m_gateTraveler={};out.scarPassages.clear();offerCrownRoads(*w,p,out,100);
    check(out.scarPassages.size()==1 && out.scarPassages.front().reply==g::RoadPage && out.scarPassages.front().archiveDone==9 &&
        out.scarPassages.front().discoveries==traveler::stamp(p.m_legacySeal.data()),"signed replay after reconnect");
    const auto plan=crownPlan(w->m_generationSeed,true);const auto west=crownWorld(plan,-CrownWallRadius,0);
    check(int(out.scarPassages.front().position[0])==west.u && int(out.scarPassages.front().position[1])==west.v,"record belongs at actual gate");
    offerCrownRoads(*w,p,out,1000);check(out.scarPassages.size()==1,"quiet between offers");
    offerCrownRoads(*w,p,out,30101);check(out.scarPassages.size()==2,"missed pages can be offered again");
    visitor.m_gateTraveler={};offerCrownRoads(*w,visitor,out,30110);check(out.scarPassages.back().archiveDone==15 &&
        out.scarPassages.back().discoveries==traveler::stamp(visitor.m_legacySeal.data()),"individual pages");
    p.m_gateTraveler.arrive(0,17);p.m_gateTraveler.arrive(3,19);fileGateArrival(*w,p,out,33000);
    out.scarPassages.clear();offerCrownRoads(*w,p,out,33001);check(out.scarPassages.size()==3,"three leave an empty stamp");
    p.m_gateTraveler.arrive(2,18);fileGateArrival(*w,p,out,34000);out.scarPassages.clear();offerCrownRoads(*w,p,out,34001);
    check(out.scarPassages.size()==5,"four original leaves and closing sheet");const auto &last=out.scarPassages.back();
    check(last.layer==4 && last.archiveDone==19 && int(last.position[0])==plan.cx && int(last.position[1])==plan.cy,"date of real final crossing, city location");
    p.m_gateTraveler={};out.scarPassages.clear();offerCrownRoads(*w,p,out,35000);check(out.scarPassages.back().archiveDone==19,"cold book");
    std::puts("PASS: empty fourth corner, original dates out of order, city folio and rebound journal.");
}
