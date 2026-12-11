#include "WollayLocal.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool value,const char *why){if(!value){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);check(w->m_database.open("reed.db"),"open");
    w->m_regions[0][0]=new Region;auto *z=new Zone;w->m_regions[0][0]->m_zones[0][0]=z;
    auto person=[&](long long id,float x,int kind){auto *p=new Creature(id);w->m_creatures[id]=p;p->m_entityData.position={x,62.5f,18.5f};
        p->m_entityData.appearance.size={1,1,1};p->m_entityData.hp=50;p->m_entityData.hostilityType=kind;return p;};
    auto *p=person(30,64.5f,HostilityPlayer),*b=person(35,64.5f,HostilityPlayer),*wolf=person(local::SpringWolfId,70.5f,HostilityEnemy);
    p->m_legacySeal[0]=30;b->m_legacySeal[0]=35;
    local::Memory known;known.bits=local::Song;auto key=traveler::key("nova/living-world/alder-bath/",p->m_legacySeal.data());
    check(w->m_database.write(key,reinterpret_cast<const char*>(&known),sizeof(known)),"learned song");
    Zone::Object rack;rack.position={65.5f,62.5f,18};rack.size={1,1,1};rack.type=StaticObjectLever;rack.unused38=local::Marker|local::ReedPipe;z->m_objects.push_back(rack);
    ServerUpdates out;auto tick=[&](int t){w->m_clock=t;local::playPipe(*w,*z,false,out);};
    local::beginPipe(*z,*p,0);local::beginPipe(*z,*b,0);tick(100);p->m_entityData.position[0]=90;tick(200);
    check(z->m_alderTune<0 && out.sounds.size()==1 && out.scarPassages.empty(),"one player takes rack, leaving stops");
    p->m_entityData.position[0]=64.5f;local::beginPipe(*z,*p,0);tick(1000);wolf->m_entityData.position[0]=100;tick(1100);wolf->m_entityData.position[0]=70.5f;
    for(int k=1;k<=5;++k)tick(1000+k*390);check(out.scarPassages.back().reply==local::ReplyBase+local::Music &&
        wolf->m_entityData.hostilityType==HostilityEnemy,"wolf missed part of song");
    local::beginPipe(*z,*p,0);for(int k=0;k<5;++k)tick(4000+k*390);
    check(wolf->m_entityData.hostilityType==HostilityEnemy && out.scarPassages.size()==1,"no early title");
    tick(5950);check(wolf->m_entityData.hostilityType==HostilityFriendlyNpc && z->m_alderWolfQuiet && z->m_alderWolfStart==5950 &&
        out.scarPassages.back().reply==local::ReplyBase+local::WolfListens && out.scarPassages.back().player==30,"last note calms Bristle");
    local::Memory ending;check(traveler::load(w->m_database,key,ending) && (ending.bits&local::Title),"signed Springfriend");
    local::beginPipe(*z,*p,0);tick(7000);tick(8600);check(z->m_alderTune<0 && out.scarPassages.size()==2,"no skipped audio after stall");
    std::puts("PASS: actual rack, exclusive musician, interrupted song, moving wolf, sixth note, signed title and single visible breath per beat.");
}
