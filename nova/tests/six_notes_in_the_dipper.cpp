#include "WollayLocal.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool value,const char *why){if(!value){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);check(w->m_database.open("lesson.db"),"open");
    w->m_regions[0][0]=new Region;auto *z=new Zone;w->m_regions[0][0]->m_zones[0][0]=z;
    auto person=[&](int id,float x){auto *p=new Creature(id);w->m_creatures[id]=p;p->m_entityData.position={x,62.5f,18.5f};
        p->m_entityData.appearance.size={1,1,1};p->m_entityData.hp=50;p->m_entityData.hostilityType=HostilityPlayer;p->m_legacySeal[0]=id;return p;};
    auto *aven=person(31,64.5f),*a=person(35,65.5f),*b=person(36,62.5f),*late=person(37,65.5f);
    local::listen(*z,*a);local::listen(*z,*a);local::listen(*z,*b);ServerUpdates out;
    auto beat=[&](int time){w->m_clock=time;local::teach(*w,*z,aven,true,true,out);};
    beat(500);beat(510);check(out.sounds.size()==1 && z->m_alderListeners.size()==2,"one note for both");
    local::listen(*z,*late);w->setBlock(63,62,int(b->sightPosition()[2]),solidCube,z);beat(910);
    check(z->m_alderListeners.size()==2,"wall cancels one listener");for(int n=2;n<5;++n)beat(500+n*410);
    check(out.scarPassages.empty() && out.sounds.size()==5,"no early receipt");beat(2550);
    check(out.scarPassages.size()==1 && out.scarPassages.back().player==35 && z->m_alderListeners.size()==1,"one completed audience member");
    local::Memory saved;check(traveler::load(w->m_database,traveler::key("nova/living-world/alder-bath/",a->m_legacySeal.data()),saved) &&
        (saved.bits&(local::Song|local::Festival))==(local::Song|local::Festival),"signed lesson");
    beat(2960);beat(3370);beat(5300);check(z->m_alderListeners.front().heard==1,"stalled verse restarts");
    for(int n=1;n<=5;++n)beat(5300+n*410);
    check(out.scarPassages.size()==2 && out.scarPassages.back().player==37,"late arrival hears next complete verse");
    local::listen(*z,*a);a->m_legacySeal[3]=8;beat(8000);check(z->m_alderListeners.empty(),"changed character");
    std::puts("PASS: one audible performance, signed listeners, walls, late arrivals, stalled clock and full six-note persistence.");
}
