#include "WollayCrown.cpp"
#include "sqlite3.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;using namespace cube::wollay;namespace g=cube::crownentry;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
static void sql(const char *q){sqlite3 *db{};check(sqlite3_open("home.db",&db)==SQLITE_OK,"db");check(sqlite3_exec(db,q,nullptr,nullptr,nullptr)==SQLITE_OK,"trigger");sqlite3_close(db);}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_livingGeography=true;w->m_day=39;check(w->m_database.open("home.db"),"world");
    int x=StarterX,y=StarterY-166,zx=x/256,zy=y/256;auto *r=new Region;w->m_regions[zx/64][zy/64]=r;auto *z=new Zone;
    r->m_zones[zx%64][zy%64]=z;z->m_position={zx,zy};
    Creature p(20),iria(22),visitor(24);for(auto *c:{&p,&iria,&visitor}){
        c->m_entityData.appearance.size={1,1,2};c->m_entityData.position={x,y,30};c->m_entityData.hp=28;
        c->m_entityData.hostilityType=HostilityPlayer;c->m_legacySeal[0]=static_cast<unsigned char>(c->m_id);}
    iria.m_entityData.questZone[2]=CrownTravelerTag;p.m_entityData.position={x+3,y,30};ServerUpdates out;
    check(!greetIria(*w,p,iria,out),"unfinished book");for(int i=0;i<4;++i)p.m_gateTraveler.arrive(i,19+i);
    fileGateArrival(*w,p,out,200);out.scarPassages.clear();iria.m_entityData.questZone[2]++;
    check(!greetIria(*w,p,iria,out),"wrong speaker");iria.m_entityData.questZone[2]--;p.m_entityData.position={x+10,y,30};
    check(!greetIria(*w,p,iria,out),"beyond earshot");p.m_entityData.position={x+3,y,30};
    sql("CREATE TRIGGER closed BEFORE INSERT ON blobs WHEN NEW.key LIKE 'nova/crown/homecoming/v1/%' BEGIN SELECT RAISE(ABORT,'closed'); END");
    check(!greetIria(*w,p,iria,out) && out.scarPassages.empty(),"failed write leaves gift available");sql("DROP TRIGGER closed");
    check(greetIria(*w,p,iria,out) && out.scarPassages.back().reply==g::HomePage && out.scarPassages.back().archiveDone==39,"real meeting");
    w->m_day=52;check(greetIria(*w,p,iria,out) && out.scarPassages.back().archiveDone==39,"same day as original");
    p.m_gateTraveler={};out.scarPassages.clear();offerCrownRoads(*w,p,out,100);
    check(out.scarPassages.size()==6 && out.scarPassages.back().reply==g::HomePage && int(out.scarPassages.back().position[0])==x,"reconnect and original village");
    check(!greetIria(*w,visitor,iria,out),"other traveler not entitled");
    std::puts("PASS: unfinished map, other speaker, distant meeting, failed save, return to Iria and original page on cold join.");
}
