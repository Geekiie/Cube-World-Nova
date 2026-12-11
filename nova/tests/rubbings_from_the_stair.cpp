#include "EndlessTower.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace tower=cube::endless_tower;
namespace rub=tower::rubbings;
static void check(bool yes,const char *what){if(!yes){std::fprintf(stderr,"Failed: %s\n",what);std::exit(1);}}
int main(){
    auto book=std::make_unique<World>(nullptr,false);auto &w=*book;w.m_generationSeed=108;w.m_livingGeography=true;w.m_marketTerritories=7;
    check(w.m_database.open("rubbings.db"),"storage");unsigned key=tower::towerKey(w.m_generationSeed);
    std::array<std::vector<int>,rub::Count> floors;
    for(int n=1;n<tower::Floors;++n){int i=rub::verse(tower::floorPlan(key,n));if(i>=0)floors[i].push_back(n);}
    for(const auto &list:floors)check(!list.empty(),"all eighteen verses can be found in this seeded Tower");
    int i=0;while(i<rub::Count && floors[i].size()<2)++i;check(i<rub::Count,"two real copies of a verse");int n=floors[i][0];
    int x,y;tower::floorZone(n,x,y);auto *rg=new Region;w.m_regions[x/64][y/64]=rg;auto *z=new Zone;rg->m_zones[x%64][y%64]=z;z->m_position={x,y};
    Zone::Object o;o.type=StaticObjectRuneStone;o.unused38=tower::StationMark|tower::Inscription;o.size={1,1,2};o.position={x*256+75,y*256+75,21};z->m_objects.push_back(o);
    Creature p(16),other(17);p.m_legacySeal[0]=16;other.m_legacySeal[0]=17;p.m_entityData.hostilityType=HostilityPlayer;
    p.m_entityData.hp=20;p.m_entityData.position=o.position+tower::Point(2,0,1);
    Interaction a;a.type=InteractionUseObject;a.position={x,y,0};std::memcpy(a.homeOwner,p.m_legacySeal.data(),16);ServerUpdates out;w.m_day=27;
    tower::operate(w,*z,p,a,out);check(!out.scarPassages.empty() && out.scarPassages.back().reply==tower::WordsPage &&
        out.scarPassages.back().archiveDone==1 && int(out.scarPassages.back().discoveries)==i%3,"read actual carving");
    rub::Sheet s;check(rub::read(w.m_database,p.m_legacySeal,key,s) && s.mask()==(1u<<i) && s.entries[i].floor==n && s.entries[i].day==27,"first physical floor and date");
    rub::Sheet::Entry first;check(rub::press(w.m_database,p.m_legacySeal,key,floors[i][1],32,first) && first.floor==n && first.day==27,"duplicate verse preserves origin");
    check(rub::read(w.m_database,other.m_legacySeal,key,s) && !s.mask(),"other climber's blank paper");
    for(int j=0;j<rub::Count;++j)check(rub::press(w.m_database,p.m_legacySeal,key,floors[j][0],35,first),"complete personal collection");
    w.m_database.close();check(w.m_database.open("rubbings.db") && rub::read(w.m_database,p.m_legacySeal,key,s) && s.mask()==((1u<<rub::Count)-1),"full book reread");
    check(!rub::press(w.m_database,p.m_legacySeal,key,10,42,first),"guardian floor has no verse");
    const auto row=traveler::key("nova/tower/rubbings/v1/",other.m_legacySeal.data());
    check(w.m_database.write(row,"?",1) && !rub::press(w.m_database,other.m_legacySeal,key,n,40,first),"unreadable older entry preserved");
    std::puts("PASS: actual carving, every distinct verse, repeated words on two floors, personal marks, provenance, closed book, protected damaged row and complete collection.");
}
