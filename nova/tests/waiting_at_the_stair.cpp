#include "EndlessTower.cpp"
#include <cstdlib>
#include <cstdio>
#include <memory>
using namespace cube;
namespace tower=cube::endless_tower;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
static Zone &station(World &w,int floor,int role){
    int x=0,y=0;if(floor)tower::floorZone(floor,x,y);
    auto &region=w.m_regions[x/64][y/64];if(!region)region=new Region;
    auto *z=new Zone;region->m_zones[x%64][y%64]=z;z->m_position={x,y};
    Zone::Object o;o.type=StaticObjectRuneStone;o.unused38=tower::StationMark|role;o.size={1,1,2};
    o.position={x*256+64,y*256+64,27};z->m_objects.push_back(o);return *z;
}
int main(){
    auto h=std::make_unique<World>(nullptr,false);auto &w=*h;w.m_livingGeography=true;w.m_marketTerritories=7;
    check(w.m_database.open("steps.db"),"storage");
    auto &ground=station(w,0,tower::Crystal);auto &o=ground.m_objects[0];
    Creature p(29);p.m_entityData.hostilityType=HostilityPlayer;p.m_entityData.hp=35;p.m_legacySeal[0]=68;
    w.m_creatures[p.m_id]=&p;auto *s=tower::session(w,p);check(s!=nullptr,"signed climb");
    auto b=s->book;b.highest=b.attuned=20;b.marks.remember(10);b.marks.remember(20);check(tower::keep(w,p,*s,b),"saved stones");
    ServerUpdates out;auto &wait=tower::waits();
    auto touch=[&](int n,bool signedUse=true){
        Interaction i;i.type=InteractionUseObject;i.homeRevision=tower::ChooseFloor;i.position={0,0,0};i.pickupKey=n;
        if(signedUse)std::memcpy(i.homeOwner,p.m_legacySeal.data(),16);
        tower::operate(w,ground,p,i,out);
    };
    auto beside=[&]{p.m_entityData.position=o.position+tower::Point(2,0,1);};
    auto tick=[&]{for(auto &v:wait)v.next=0;tower::step(w,{&p},out);};
    beside();touch(10,false);check(wait.empty(),"unsigned choice");
    touch(10);check(wait.size()==1 && wait[0].floor==10,"unstreamed destination queued");
    const auto since=wait[0].since;touch(10);check(wait.size()==1 && wait[0].since==since,"repeat does not extend timer");
    touch(20);check(wait.size()==1 && wait[0].floor==20,"latest choice");
    p.m_entityData.position[0]+=14;p.m_entityData.velocity={3,2,0};auto walking=p.m_entityData.position;
    tick();check(wait.empty() && p.m_entityData.position==walking && p.m_entityData.velocity[0]==3,"step away keeps motion");
    beside();touch(20);o.unused38=tower::StationMark|tower::Tally;tick();check(wait.empty(),"replaced station");
    o.unused38=tower::StationMark|tower::Crystal;touch(20);++p.m_legacySeal[0];tick();check(wait.empty(),"different traveler");
    --p.m_legacySeal[0];touch(20);auto &arrived=station(w,20,tower::Attune);tick();
    check(wait.empty() && !out.scarPassages.empty() && out.scarPassages.back().reply==tower::ArrivePage &&
        int(p.m_entityData.position[0])/256==arrived.m_position[0],"one real landing after streaming");
    beside();touch(10);check(!wait.empty(),"second journey");tower::forget(w);
    check(wait.empty() && tower::sessions().empty(),"release world state");
    w.m_creatures.clear();std::puts("PASS: unsigned crystal, streaming, repeated choice, newer choice, walking away, changed furniture and signer, one landing and world close.");
}
