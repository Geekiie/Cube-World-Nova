#include "WollayCrown.cpp"
#include "sqlite3.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;using namespace cube::wollay;namespace g=cube::crownentry;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    g::Crossing c;g::Lane gate;unsigned t=0;
    auto walk=[&](float at,int lane=0,int rank=80,float feet=0.f){t+=105;return c.observe(0,lane,at,feet,2,rank,gate,t);};
    check(!walk(4) && !walk(1) && !walk(-2),"through street grille");gate.raise[0]=0;gate.raise[1]=12;
    check(walk(-5) && !walk(-6),"inside once");c.reset();check(!walk(-5),"login inside");
    check(!walk(4) && !walk(0) && !walk(-4.9f),"closed outer grille");
    gate.raise[0]=12;gate.raise[1]=0;walk(4);walk(0);check(!walk(-5),"closed inner grille");
    walk(4);walk(0);gate.raise[0]=0;gate.raise[1]=12;check(!walk(-5,1),"switch wickets");
    gate.raise[0]=12;gate.raise[1]=0;walk(4);walk(0);t+=800;gate.raise[0]=0;gate.raise[1]=12;check(!walk(-5),"long gap");
    check(!walk(4,0,79) && !walk(0,0,79) && !walk(-5,0,79),"rank");
    check(!walk(4,0,90,25) && !walk(0,0,90,25) && !walk(-5,0,90,25),"roof");
    auto w=std::make_unique<World>(nullptr,false);Creature p(19),visitor(20);p.m_legacySeal[0]=1;visitor.m_legacySeal[0]=2;
    ServerUpdates out;p.m_gateTraveler.arrive(1,9);fileGateArrival(*w,p,out,100);check(out.scarPassages.empty() && p.m_gateTraveler.waiting,"receipt failure leaves pending");
    check(w->m_database.open("roads.db"),"store");fileGateArrival(*w,p,out,2200);
    check(!p.m_gateTraveler.waiting && out.scarPassages.size()==1 && out.scarPassages.back().layer==1 && out.scarPassages.back().archiveDone==9,"original first day");
    p.m_gateTraveler.arrive(1,14);fileGateArrival(*w,p,out,3300);check(out.scarPassages.size()==1,"second visit");
    visitor.m_gateTraveler.arrive(1,15);fileGateArrival(*w,visitor,out,3400);check(out.scarPassages.size()==2 && out.scarPassages.back().player==20,"individual arrival");
    g::RoadBook book;check(readRoadBook(*w,traveler::key("nova/crown/roads/v1/",p.m_legacySeal.data()),book) && book.day[1]==9 && book.day[0]<0,"read back");
    std::puts("PASS: gate geometry, separate wickets, two grilles, rank, roof, returning body, saved day, retry and two travelers.");
}
