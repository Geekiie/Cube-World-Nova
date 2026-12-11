#include "WollayEcology.cpp"
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace road=cube::roadstory;
static void need(bool ok,const char *name){if(!ok){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_livingGeography=true;w.m_marketTerritories=7;w.m_day=8;
    need(w.m_database.open("road.db"),"open world");
    road::OldCompany old;old.generation=3;old.met=7;old.fallen=3;old.rested=2;old.fallX=90;old.fallY=100;old.fallZ=19;old.fallDay=5;
    need(w.m_database.write(road::indexedKey("company",0),reinterpret_cast<const char*>(&old),sizeof(old)),"old save");
    auto &prior=road::company(w,0);need(prior.generation==3 && prior.met==7 && prior.rested==2 &&
        prior.places[0].x==90 && prior.places[1].day==5 && prior.places[2].day<0,"migrate only recorded graves");
    Creature nearest(1),first(100),other(101);ServerUpdates out;
    for(auto *p:{&nearest,&first,&other}) {
        p->m_entityData.position={Fixed(70),Fixed(80),Fixed(22)};p->m_entityData.appearance.size={1,1,2};
        p->m_entityData.hp=30;p->m_entityData.hostilityType=HostilityFriendlyNpc;w.m_creatures[p->m_id]=p;
    }
    nearest.m_entityData.hostilityType=HostilityPlayer;first.m_entityData.questZone[2]=road::tag(road::Rival,road::Fighting,true,0);
    other.m_entityData.questZone[2]=road::tag(road::Rival,road::Fighting,false,1);
    auto &m=road::memory(w);m.outings.emplace_back();auto &o=m.outings.back();
    o.company=1;o.size=3;o.first=100;o.raised=3;o.state=road::Resting;o.last[0]=first.m_entityData.position;
    std::list<Creature*> travelers{&nearest};
    w.m_creatures.erase(first.m_id);road::tendOutings(w,travelers,out);
    need(o.gone==1 && !road::company(w,1).fallen,"absent actor remains alive");
    w.m_creatures[first.m_id]=&first;road::tendOutings(w,travelers,out);need(o.gone==0,"streamed actor returns");
    first.m_entityData.hp=0;road::noteFall(w,o,0,first);w.m_creatures.erase(first.m_id);
    need(road::company(w,1).fallen==1,"death persisted before entity removal");
    road::tendOutings(w,travelers,out);need(o.lost==1,"actual defeat survives disappearance");
    w.m_day=12;other.m_entityData.position[0]=Fixed(490);other.m_entityData.hp=0;road::noteFall(w,o,1,other);
    w.m_roadAmbushes.reset();auto &book=road::company(w,1);
    need(book.fallen==3 && book.places[0].day==8 && book.places[1].day==12 && book.places[1].x==490,"independent saved sites");
    Creature *viewer=nullptr;
    need(road::nearestGrave(w,book,12,travelers,viewer)==0 && viewer==&nearest,"first member's own night");
    nearest.m_entityData.position[0]=Fixed(490);
    need(road::nearestGrave(w,book,12,travelers,viewer)==-1 && road::nearestGrave(w,book,14,travelers,viewer)==1,"second member's own place and night");
    nearest.m_entityData.position[2]+=170;need(road::nearestGrave(w,book,14,travelers,viewer)==-1,"different depth");
    auto next=book;next.hollowNight=14;need(road::saveCompany(w,1,next),"save the appearance");
    w.m_roadAmbushes.reset();need(road::company(w,1).hollowNight==14,"night survives reopening");
    w.m_creatures.clear();
    std::puts("PASS: earlier company records, returning wounded actor, confirmed death before cleanup, independent ground and nights, depth, persisted appearance and cold reload.");
}
