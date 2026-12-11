#include "WollayJourney.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;
    auto actor=[&](int id,float x,float y,int kind,float width){auto *p=new Creature(id);w->m_creatures[id]=p;
        p->m_entityData.position={x,y,25};p->m_entityData.appearance.size={width,.8f,1};p->m_entityData.hp=20;p->m_entityData.hostilityType=kind;return p;};
    auto *a=actor(50,60,70,HostilityPlayer,1);auto *farther=actor(2,70,70,HostilityEnemy,1);
    auto *nearer=actor(98,64,70,HostilityEnemy,1);actor(4,62,74,HostilityEnemy,.6f);
    auto &wave=a->m_journey.wave;wave.direction={1,0,0};wave.radius=.7f;auto from=a->sightPosition();
    auto all=journey::waveTargets(*w,*a,wave,from,16,5);check(all.count==2 && all.hits[0].id==nearer->m_id && all.hits[1].id==farther->m_id &&
        all.hits[0].distance<all.hits[1].distance,"physical contact order instead of actor number");
    wave.struck[0]=nearer->m_id;wave.count=1;check(journey::waveTargets(*w,*a,wave,from,16,1).hits[0].id==farther->m_id,"already struck");
    wave.count=0;w->setBlock(66,70,int(from[2]),solidCube,z);
    float clear=w->interactionRay(from,wave.direction,16);all=journey::waveTargets(*w,*a,wave,from,clear,5);
    check(clear<8 && all.count==1 && all.hits[0].id==nearer->m_id,"blocked lane");
    journey::WaveTargets ordered;for(int i=9;i>=0;--i)ordered.add(float(i/2),100+i,3);
    check(ordered.count==3 && ordered.hits[0].id==100 && ordered.hits[1].id==101 && ordered.hits[2].id==102,"bounded equal-time order");
    std::puts("PASS: actual moving art collision interval, near-first, off-axis miss, prior hit, wall and bounded tie ordering.");
}
