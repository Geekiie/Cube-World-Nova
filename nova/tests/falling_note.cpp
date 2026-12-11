// Native host mechanics in a console fixture. The game and server entry points are excluded.
#include "WollayJourney.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace j=cube::journey;
namespace {
using P=plasma::Vector<3,Fixed>;
void expect(bool ok,const char *why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
Creature &actor(World &w,int id,int side,float x,float y,float z) {
    auto *c=new Creature(id);w.m_creatures[id]=c;
    auto &e=c->m_entityData;e.hostilityType=side;e.hp=800;e.level=8;
    e.position={Fixed(x),Fixed(y),Fixed(z)};e.appearance.size={1,1,2};return *c;
}
void terrain(World &w) {
    auto *r=new Region;auto *z=new Zone;w.m_regions[0][0]=r;r->m_zones[0][0]=z;
    for(int x=54;x<=80;++x)for(int y=55;y<=75;++y) {
        auto &f=z->m_fields[256*y+x];f.m_baseZ=x==73?-14:2;f.m_groundZ=f.m_baseZ;
        f.resize(x==69?3:1,0);
        for(int i=0;i<f.m_size;++i)f.m_blocks[i]=Block({87,105,62},BlockRock);
    }
}
int sigils(const ServerUpdates &out,int kind){int n=0;for(const auto &p:out.particles)if(p.type==concord::SigilPacket && int(p.acceleration[0])==kind)++n;return n;}
void crossing(World &w) {
    auto &a=actor(w,202,HostilityPlayer,63.5f,64.5f,4);
    auto &b=actor(w,203,HostilityPlayer,61.5f,64.5f,4);
    auto &third=actor(w,204,HostilityPlayer,62.5f,64.5f,4);
    auto &foe=actor(w,301,HostilityEnemy,67.5f,64.5f,4);
    auto &other=actor(w,302,HostilityEnemy,67.5f,67.5f,4);
    auto bow=[](Creature &c){
        auto &e=c.m_entityData;e.classType=ClassRanger;e.equipment.weaponRight.category=ItemCategoryWeapon;
        e.equipment.weaponRight.id=WeaponBow;e.currentAbility=AbilityShoot;
    };bow(b);bow(third);
    auto &door=w.zone(0,0)->m_objects.emplace_back();door.active=true;door.type=StaticObjectDoor;
    door.size={.55f,8.f,9.f};door.position={Fixed(65.5f),Fixed(64.5f),Fixed(3)};
    expect(!j::concordEncounter(w,a,b,foe),"closed door blocks opening");door.active=false;
    expect(j::concordEncounter(w,a,b,foe),"open ground permits concord");
    ServerUpdates out;std::set<Zone*> changed;
    auto queue=[&]{expect(j::concordQueue(w,a,b,foe,j::ConcordSkyfall,1.f,0),"queued");};
    queue();concord::step(w,16,out,changed);
    auto &book=j::concordBook(w);
    expect(book.running.size()==1 && sigils(out,concord::Launch)==1,"launched foe in live queue");
    HitPacket tap;tap.damage=1;tap.hitType=HitTypeDamage;
    auto hit=[&](Creature &from,Creature &to){concord::contact(w,from,to,tap,&out,&changed);};
    hit(b,foe);expect(!book.running[0].caughtInFlight,"opening blow cannot catch");
    concord::step(w,140,out,changed);hit(b,foe);expect(!book.running[0].caughtInFlight,"a grounded body cannot be caught");
    foe.m_entityData.position[2]=Fixed(6);
    hit(third,foe);hit(b,other);expect(!book.running[0].caughtInFlight,"other traveler and other quarry");
    door.active=true;hit(b,foe);expect(!book.running[0].caughtInFlight,"arrow blocked by door");door.active=false;
    foe.m_entityData.appearance.size[0]=5;hit(b,foe);expect(!book.running[0].caughtInFlight,"heavy quarry");foe.m_entityData.appearance.size[0]=1;
    hit(b,foe);hit(b,foe);
    expect(book.running[0].caughtInFlight && sigils(out,concord::AirCatch)==1,"one catch at the lifted target");
    foe.m_entityData.position[0]=Fixed(69.5f);foe.m_entityData.position[2]=Fixed(8);
    concord::step(w,520,out,changed);
    expect(book.running.empty() && sigils(out,concord::Slam)==1,"completed slam");
    for(const auto &p:out.particles)if(p.type==concord::SigilPacket && int(p.acceleration[0])==concord::Slam)
        expect(int(p.position[0])==69 && int(p.position[2])==5 && p.color[1]>.85f,"bright ring on actual higher shelf");
    P foot;
    expect(!j::concordLanding(w,P(Fixed(73.5f),Fixed(64.5f),Fixed(7)),foot),"no ground ring hanging over a shaft");
    queue();auto &run=book.running.back();run.ms=240;run.centre={Fixed(69.5f),Fixed(64.5f),Fixed(5)};
    a.m_entityData.position={Fixed(68),Fixed(64.5f),Fixed(7)};a.m_entityData.currentAbility=combo::AirSlash;
    hit(a,foe);expect(run.caughtInFlight,"a partner's jumping cut catches the same opening");run.caughtInFlight=false;
    run.ms=651;hit(a,foe);expect(!run.caughtInFlight,"late jumping cut");
    std::puts("PASS live skyfall, both partners, close air cut, bow, one catch, other targets and players, gate, weight, timing, higher shelf and deep shaft.");
}
void circle(World &w) {
    auto &hand=actor(w,200,HostilityPlayer,62,64,4);
    const P centre{Fixed(64.5f),Fixed(64.5f),Fixed(4)};
    // Older, lower ids stand farther out; the nearest six must still be chosen.
    for(int id=1;id<10;++id)actor(w,id,HostilityEnemy,64.5f+(10-id)*.4f,64.5f,4);
    auto found=j::concordCaught(w,hand,centre,5.f,nullptr,6);
    expect(found.size()==6 && found.front()->m_id==9 && found.back()->m_id==4,"nearest six enemies");
    auto &door=w.zone(0,0)->m_objects.emplace_back();door.type=StaticObjectDoor;door.active=true;
    door.position={Fixed(66.2f),Fixed(64.5f),Fixed(3)};door.size={.3f,8.f,6.f};
    found=j::concordCaught(w,hand,centre,5.f,nullptr,6);
    expect(!found.empty() && found.size()<6 && found.front()->m_id==9,"circle stops at a closed gate");
    std::puts("PASS crowd of nine, nearest-six ordering and actual closed-gate protection.");
}
}
int main(){auto w=std::make_unique<World>(nullptr,false);terrain(*w);crossing(*w);
auto v=std::make_unique<World>(nullptr,false);terrain(*v);circle(*v);}
