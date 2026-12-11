#include "EndlessTower.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace tower=cube::endless_tower;
static void check(bool ok,const char *name){if(!ok){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}}
static Zone *station(World &w,int zx,int zy,int role) {
    auto &region=w.m_regions[zx/64][zy/64];if(!region)region=new Region;
    auto *z=new Zone;region->m_zones[zx%64][zy%64]=z;z->m_position={zx,zy};
    Zone::Object crystal;crystal.type=StaticObjectRuneStone;crystal.unused38=tower::StationMark|role;
    crystal.position={Fixed(zx*256+64),Fixed(zy*256+64),Fixed(28)};crystal.size={1,1,2};
    z->m_objects.push_back(crystal);return z;
}
int main() {
    tower::Attunements all;
    for(int n=10;n<=1000;n+=10)check(all.remember(n) && !all.remember(n),"unique crystal");
    long long lo,hi;all.pack(lo,hi);const auto wire=tower::Attunements::unpack(lo,hi);
    const auto floors=wire.floors();check(floors.size()==100 && floors.front()==1000 && floors.back()==10,"all one hundred floors");
    for(int i=0;i<100;++i)check(floors[i]==1000-10*i,"descending page order");
    check(!all.has(7) && !all.remember(1010) && !all.fits(990),"limits");
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;
    w.m_livingGeography=true;w.m_marketTerritories=7;
    check(w.m_database.open("tower-marks.db"),"temporary journal database");
    Creature climber(17),guest(18);climber.m_legacySeal[0]=11;guest.m_legacySeal[0]=12;
    for(auto *c:{&climber,&guest}){c->m_entityData.hostilityType=HostilityPlayer;c->m_entityData.hp=20;c->m_entityData.appearance.size={1,1,2};}
    tower::Book old;old.highest=30;old.attuned=20;old.guardians=2;old.relics=1;
    const auto key=tower::bookKey(climber.m_legacySeal.data());
    check(w.m_database.write(key,reinterpret_cast<const char*>(&old),sizeof(old)),"original book");
    auto *ground=station(w,0,0,tower::Crystal);int zx,zy;tower::floorZone(10,zx,zy);auto *lower=station(w,zx,zy,tower::Attune);
    ServerUpdates out;
    auto touch=[&](Creature &c,Zone &z,int wanted=0,bool sign=true) {
        Interaction a;a.type=InteractionUseObject;a.position={z.m_position[0],z.m_position[1],0};
        if(sign)std::memcpy(a.homeOwner,c.m_legacySeal.data(),16);
        if(wanted){a.homeRevision=tower::ChooseFloor;a.pickupKey=wanted;}
        tower::operate(w,z,c,a,out);
    };
    auto beside=[](Creature &c,Zone &z){c.m_entityData.position=z.m_objects.front().position+tower::Point(2,0,1);};
    beside(climber,*ground);const auto before=climber.m_entityData.position;touch(climber,*ground);
    check(!out.scarPassages.empty() && out.scarPassages.back().reply==tower::FloorsPage && before==climber.m_entityData.position,"reading does not move traveler");
    auto page=out.scarPassages.back();check(tower::Attunements::unpack(page.depth,page.deepest).floors()==std::vector<int>{20},"only genuine legacy checkpoint");
    out.scarPassages.clear();touch(climber,*ground,10);check(out.scarPassages.empty(),"unearned destination refused");
    beside(climber,*lower);touch(climber,*lower);auto *s=tower::session(w,climber);
    check(s && s->book.marks.has(10) && s->book.marks.has(20) && s->book.attuned==20 && s->book.guardians==2 && s->book.relics==1,"earlier stone adds travel without rewards");
    tower::sessions().clear();check(tower::session(w,climber)->book.marks.has(10),"lower destination persists");
    beside(guest,*ground);out.scarPassages.clear();touch(guest,*ground);
    check(out.scarPassages.size()==1 && out.scarPassages.back().reply==tower::CrystalPage,"second traveler sees their own crystal");
    out.scarPassages.clear();touch(climber,*ground,10);check(out.scarPassages.empty(),"far station refused");
    beside(climber,*ground);touch(climber,*ground,10,false);check(out.scarPassages.empty(),"unmatched traveler seal refused");
    touch(climber,*ground,10);
    check(out.scarPassages.size()==1 && out.scarPassages.back().reply==tower::ArrivePage && out.scarPassages.back().depth==10,"chosen old landing reached");
    std::puts("PASS: 100 marks, packed pages, old books, physical lower crystals, cold return, co-op identity, reach and chosen destination.");
    return 0;
}
