#include "WollayEcology.cpp"
#include <cstdio>
#include <cstdlib>

using namespace cube;
namespace wild=cube::wildstories;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
static int startMinute(unsigned seed,unsigned lane,int day) {
    unsigned inSeason=(unsigned(day)+((seed>>4)&31u))%8u;
    return 420+int(((lane>>9)+inSeason*37u)%300u);
}
static void lanes() {
    unsigned tested=0;
    for(unsigned seed:{2015u,882u,64914u}) for(int x=0;x<7;++x)for(int y=0;y<7;++y) {
        if(!wild::laneExists(seed,x,y))continue;
        const auto key=wild::laneKey(seed,x,y);
        int spring=-1,autumn=-1;
        for(int day=10;day<100;++day) {
            const int noon=(startMinute(seed,key,day)+120)*60000;
            if(!wild::passage(seed,x,y,day,noon).on)continue;
            if(sky::at(seed,day,noon).season==sky::Season::Spring)spring=day;
            else autumn=day;
        }
        check(spring>=0 && autumn>=0,"both seasonal passages");
        float lastY=1.e12f;
        for(int walk=12;walk<240;walk+=18) {
            const auto s=wild::passage(seed,x,y,spring,(startMinute(seed,key,spring)+walk)*60000);
            const auto a=wild::passage(seed,x,y,autumn,(startMinute(seed,key,autumn)+240-walk)*60000);
            check(s.on && a.on && s.y<lastY,"spring heads map north");
            check(std::abs(s.x-a.x)<.02f && std::abs(s.y-a.y)<.02f,"autumn reverses the same trail");
            check(std::abs(std::abs(std::remainder(a.yaw-s.yaw,360.f))-180.f)<.02f,"opposite headings");
            lastY=s.y;
        }
        ++tested;
    }
    check(tested>20,"enough seeded lanes sampled");
    for(int x:{0,1,63,8191}) for(int y:{0,1,63,8191}) {
        auto id=wild::herdIds(x,y,80);
        check(id!=wild::herdIds(x^64,y,80) && id!=wild::herdIds(x,y^64,80) && id!=wild::herdIds(x,y,81),"distant multiplayer herds have separate IDs");
        check((id&15)==0,"room for every member");
    }
    std::printf("PASS %u spring and autumn lanes, mirrored positions, reciprocal headings and far party identity.\n",tested);
}
static void trackbook() {
    using namespace herd_tracks;
    for(int surface:{BlockGround,BlockSand,BlockSnow,BlockGrass}) {
        check(lasting(surface,BlockAir,0)>lasting(surface,BlockAir,1) && lasting(surface,BlockAir,1)>=2000,"rain wears loose ground");
        check(!lasting(surface,BlockWater,0),"no print below water");
    }
    for(int hard:{BlockRock,BlockRoad,BlockBuilding,BlockTree})check(!lasting(hard,BlockAir,0),"hard ground holds no print");
    check(bearing(0)==4 && bearing(90)==6 && bearing(180)==0 && bearing(-90)==2,"map directions");
    std::vector<Mark> steps;
    for(int i=0;i<80;++i)remember(steps,{i,20,3,Deer,0,1000u+unsigned(i),5000});
    check(steps.size()==24 && steps.front().x==56 && steps.back().x==79,"bounded trail");
    int best=26;auto *m=nearest(steps,77,20,3,1100,best);check(m && m->x==77,"nearest actual print");
    best=26;check(!nearest(steps,77,20,8,1100,best),"track not read through another storey");
    best=26;check(!nearest(steps,77,20,3,7000,best),"weathered trail gone");
    steps.clear();remember(steps,{63,63,5,Horse,4,0xfffffff0u,5300});
    best=26;check(nearest(steps,63,63,5,40,best),"clock wrap preserves fresh tracks");
    std::puts("PASS soft soil, rain, standing water, stone and paved roads, bounded prints, expiry, vertical range and wrapped clock.");
}
static void alarm() {
    auto host=std::make_unique<World>(nullptr,false);auto &w=*host;
    auto *region=new Region;auto *meadow=new Zone;
    w.m_regions[0][0]=region;region->m_zones[0][0]=meadow;
    for(int x=36;x<=110;++x)for(int y=40;y<88;++y) {
        auto &f=meadow->m_fields[y*256+x];f.m_baseZ=2;f.resize(1,0);
        f.m_blocks[0]=Block(plasma::Vector<3,unsigned char>(62,92,59),BlockGrass);
    }
    auto make=[&](int id,int x,bool traveler) {
        auto *c=new Creature(id);w.m_creatures[id]=c;
        c->m_entityData.hp=20;c->m_entityData.appearance.size={1,1,2};
        c->m_entityData.position={Fixed(x),Fixed(64),Fixed(4)};
        c->m_entityData.hostilityType=traveler?HostilityPlayer:HostilityEnemy;
        return c;
    };
    auto *observer=make(41,63,true),*lead=make(800,70,false),*next=make(801,81,false);
    w.m_fieldTravelers.push_back(observer->m_id);
    delete lead->m_behavior;lead->m_behavior=new wild::Drift(0,0,1,0,2,0,0,true);
    delete next->m_behavior;next->m_behavior=new wild::Drift(0,0,1,1,2,1,2,true);
    ServerUpdates out;
    auto beat=[&]{w.m_clock+=320;lead->m_behavior->Update(lead,&w,320,&out);next->m_behavior->Update(next,&w,320,&out);};
    beat();
    check(lead->m_wildRunning && next->m_wildRunning,"neighbor follows a firsthand alarm");
    observer->m_entityData.position[0]=Fixed(98);
    for(int i=0;i<24;++i)beat();
    check(!lead->m_wildRunning && !next->m_wildRunning,"neighbors stop relaying the spent alarm");
    observer->m_entityData.position[0]=Fixed(63);
    for(int y=61;y<68;++y) {
        auto &wall=meadow->m_fields[y*256+67];wall.resize(8,0);
        for(int z=0;z<8;++z)wall.m_blocks[z]=Block(plasma::Vector<3,unsigned char>(60,60,55),BlockRock);
    }
    beat();check(!lead->m_wildRunning,"a traveler behind stone does not spook the lead animal");
    std::puts("PASS visible approach, neighbor alarm, settling in sight of a distant traveler, and cover.");
}
int main() {
    lanes();trackbook();alarm();
    auto a=std::make_unique<World>(nullptr,false),b=std::make_unique<World>(nullptr,false);
    wild::country(*a).wanderers[25].roadMs=3000;
    ambush::roads(*a).walkers[25].roadMs=600;
    check(wild::country(*b).wanderers.empty() && ambush::roads(*b).walkers.empty(),"independent road encounters");
    check(wild::freshIds(*a,wild::Caravan)==wild::freshIds(*b,wild::Caravan),"separate world actor counters");
    a->setup(2015,"");
    check(wild::country(*a).wanderers.empty() && ambush::roads(*a).walkers.empty(),"reused world clears country and road encounters");
    std::puts("PASS isolated country and road histories on two hosts and on a world change.");
}
