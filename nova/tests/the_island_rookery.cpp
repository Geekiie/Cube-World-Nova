#include "WollayHeights.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
using Point=plasma::Vector<3,Fixed>;
using Move=plasma::Vector<3,float>;
static void check(bool ok,const char *reason) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",reason);std::exit(1);}
}
int main() {
    auto holder=std::make_unique<World>(nullptr,false);auto &w=*holder;
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    w.m_generationSeed=2015;
    const unsigned key=wollay::landHash(2015,50,50);
    bool staggered=false,owlOut=false,parrotOut=false;
    for(unsigned t=0;t<90000;t+=200) {
        const auto day=rookery::route(key,t,false,720),night=rookery::route(key,t,true,1320);
        owlOut|=night.out;parrotOut|=day.out;
        check(!rookery::route(key,t,true,720).out && !rookery::route(key,t,false,1320).out,"opposite hours");
        staggered|=day.out!=rookery::route(wollay::landHash(2015,65,62),t,false,720).out;
    }
    check(staggered && owlOut && parrotOut,"individual daylight and night circuits");
    for(int dx=-9;dx<=9;++dx)for(int dy=-9;dy<=9;++dy)w.setBlock(50+dx,50+dy,20,solidCube,z);
    Creature parrot(7);auto &e=parrot.m_entityData;e.race=RaceParrot;e.hostilityType=HostilityFriendlyNpc;e.hp=10;
    e.appearance.size={.6f,.65f,1.f};e.questZone[2]=rookery::Perched;e.position={Fixed(50)+.5f,Fixed(50)+.5f,Fixed(21)+.56f};
    const Point home=e.position;heights::RookeryFlight bird(50,50,21,false);ServerUpdates out;
    w.m_time=720*60000;bool flew=false,returned=false,hasVelocity=false;
    for(int t=0;t<100000;t+=100) {
        w.m_clock=t;const auto old=e.position;bird.Update(&parrot,&w,100,&out);
        check(Move(e.position-old).length()<.55f && !w.isBlocked(e.position,e.appearance.size,true),"swept flight");
        flew|=e.questZone[2]==rookery::Flying;returned|=flew && e.questZone[2]==rookery::Perched;
        hasVelocity|=e.velocity[2]>.25f;
    }
    check(flew && returned && hasVelocity && out.sounds.size()<=2,"takeoff, physical return, co-op velocity, sparse calls");
    w.m_time=1320*60000;
    for(int i=0;i<200;++i){w.m_clock+=100;bird.Update(&parrot,&w,100,&out);}
    check(e.questZone[2]==rookery::Perched && Move(e.position-home).length()<.14f,"night perch");
    rookery::Circuit highestPoint;
    for(unsigned t=0;t<70000;t+=100) {
        const auto sample=rookery::route(key,t,false,720);
        if(sample.rise>highestPoint.rise)highestPoint=sample;
    }
    const int wallX=int(home[0]+Fixed(highestPoint.x)),wallY=int(home[1]+Fixed(highestPoint.y));
    for(int h=21;h<=25;++h)w.setBlock(wallX,wallY,h,solidCube,z);
    w.m_time=720*60000;
    for(int i=0;i<650;++i) {
        const Point start=e.position;w.m_clock+=100;bird.Update(&parrot,&w,100,&out);
        check(!w.isBlocked(e.position,e.appearance.size,true) && Move(e.position-start).length()<.55f,
              "new stone pillar cannot be crossed by a jump in position");
    }
    for(int h=21;h<=25;++h)w.setBlock(wallX,wallY,h,airCube,z);
    w.m_time=1320*60000;
    for(int dx=-9;dx<=9;++dx)for(int dy=-9;dy<=9;++dy)w.setBlock(50+dx,50+dy,20,airCube,z);
    for(int i=0;i<60;++i){w.m_clock+=100;bird.Update(&parrot,&w,100,&out);}
    check(e.questZone[2]==rookery::Flying && Move(e.position-home).length()>1.f,"removed perch enters search");
    w.setBlock(53,50,20,solidCube,z);
    for(int i=0;i<180;++i){w.m_clock+=100;bird.Update(&parrot,&w,100,&out);}
    check(e.questZone[2]==rookery::Perched && int(e.position[0])==53,"a neighboring ledge receives the bird");
    check(!rookery::resident(RaceParrot,rookery::Flying,HostilityPet) &&
          !rookery::resident(RaceParrot,0,HostilityFriendlyNpc),"companion and countryside retain native movement");
    CrowFlightPose pose;pose.floorDistance=4.f;
    for(int i=0;i<45;++i)pose.update(7,true,3.f,.5f,float(i),30);
    check(pose.tuck>.9f && pose.bank<-.5f,"tucked feet and bank");
    for(int i=0;i<75;++i)pose.update(7,false,0,0,45.f,30);
    check(pose.tuck<.01f && pose.wingOpening>-10.f,"folded roost silhouette");
    std::puts("PASS: two species, individual circuits, swept flight, takeoff and landing, real alternative perch, co-op motion, sparse calls and Alpha flight poses.");
    return 0;
}
