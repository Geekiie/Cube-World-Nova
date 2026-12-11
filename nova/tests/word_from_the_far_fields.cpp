#include "WollayEcology.cpp"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    auto a=std::make_unique<World>(nullptr,false),b=std::make_unique<World>(nullptr,false);World &w=*a;w.m_day=b->m_day=10;
    check(w.m_database.open("fen.db") && b->m_database.open("other.db"),"independent worlds");
    raids::Threat t;t.started=10;t.until=12;ecology::writeThreat(w,100,100,t);
    check(ecology::readThreat(w,100,100).started==10 && ecology::readThreat(*b,100,100).started<0,"same town coordinates, different histories");
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    w.setBlock(100,100,20,solidCube,z);w.setBlock(145,100,20,solidCube,z);
    Creature home(1),away(2),late(3),below(4);
    for(auto *p:{&home,&away,&late,&below}) {
        p->m_entityData.hp=10;p->m_entityData.hostilityType=HostilityPlayer;p->m_entityData.position={100,100,22};
        p->m_legacySeal[0]=static_cast<unsigned char>(p->m_id);
    }
    raids::Visit v{100,100,77,10,145,100,-1,0};
    raids::witness(w,home,v,50.f);raids::witness(w,away,v,50.f);
    below.m_entityData.position[2]=-60;raids::witness(w,below,v,50.f);
    late.m_entityData.position[0]=1000;raids::witness(w,late,v,50.f);
    check(raids::read(w,raids::address(home))->count==1 && !raids::read(w,raids::address(below))->count &&
          !raids::read(w,raids::address(late))->count,"two actual witnesses, cellar and distant stranger");
    w.m_day=12;t.until=-1;t.relieved=w.m_day;ecology::writeThreat(w,100,100,t);
    away.m_entityData.position[0]=1010;ServerUpdates out;
    auto send=[&](Creature &p){raids::deliver(w,p,out,[&](int x,int y){return ecology::readThreat(w,x,y);});};
    send(away);check(out.scarPassages.empty(),"work still in progress");
    w.m_raidRecords.reset();w.m_database.close();check(w.m_database.open("fen.db"),"cold restart");w.m_day=18;
    send(home);send(late);send(below);check(out.scarPassages.empty(),"no stranger's mail and no raven in town");
    send(away);check(out.scarPassages.size()==1 && out.scarPassages.front().player==away.m_id && out.scarPassages.front().move==1,"town sends relief news to the absent witness");
    auto word=out.scarPassages.front();out.scarPassages.clear();
    home.m_entityData.position={145,100,22};send(home);home.m_entityData.position[0]=1010;send(home);
    check(out.scarPassages.empty(),"actually visiting the mending yard answers the home witness's letter");
    auto ack=raids::receipt(word);std::memcpy(ack.homeOwner,home.m_legacySeal.data(),16);
    raids::receive(w,away,ack);send(away);check(out.scarPassages.size()==1,"wrong seal and dropped letter");
    std::memcpy(ack.homeOwner,away.m_legacySeal.data(),16);ack.position[2]++;
    raids::receive(w,away,ack);out.scarPassages.clear();send(away);check(out.scarPassages.size()==1,"old date cannot sign a later letter");
    ack.position[2]--;raids::receive(w,away,ack);w.m_raidRecords.reset();out.scarPassages.clear();send(away);
    check(out.scarPassages.empty(),"receipt survives reopening");
    const std::string path=raids::address(late);const char damaged=7;w.m_database.write(path,&damaged,1);w.m_raidRecords.reset();
    check(!raids::read(w,path),"damaged post is preserved");
    std::puts("PASS: separate worlds, genuine surface witnesses, one present and one away, work still underway, unseen relief, later reconnect, finished yard, repeated post, stale date, wrong signer and cold read receipt.");
}
