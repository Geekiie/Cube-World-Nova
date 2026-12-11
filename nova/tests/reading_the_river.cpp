#include "TravelWays.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace t=cube::travelways;
namespace {
void expect(bool ok,const char *why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
void column(Zone &zone,int x,int y,int top,int type) {
    auto &f=zone.m_fields[(y&255)*256+(x&255)];f.m_baseZ=top-1;f.m_groundZ=80-x;
    f.resize(2,0);f.m_blocks[0]=Block({91,94,62},BlockRock);
    f.m_blocks[1]=Block({58,110,184},type);
    if(type==BlockWater)zone.markRiverWater(x,y);
}
Zone &reach(World &w) {
    w.m_livingGeography=true;w.m_hasMarketWard=true;w.m_marketTerritories=7;
    auto *r=new Region;auto *z=new Zone;w.m_regions[0][0]=r;r->m_zones[0][0]=z;
    for(int x=48;x<=85;++x)for(int y=60;y<=68;++y)column(*z,x,y,x<70?8:4,BlockWater);
    return *z;
}
t::RiverRun survey(World &w,double x,double y,int here=8) {
    t::RiverRun r;r.cx=1;r.cy=0;t::readReach(w,r,x,y,here);return r;
}
void readings(World &w,Zone &zone) {
    auto r=survey(w,61.5,64.5);expect(r.falls && r.lipX==70. && r.lipTop==9 && r.rapid==0,"distant brink before stronger current");
    r=survey(w,67.5,64.5);expect(r.falls && r.rapid==1,"approaching real rapid");
    column(zone,70,64,3,BlockRock);r=survey(w,64.5,64.5);
    expect(r.falls && r.lipX==70. && r.lipTop==9,"river drops onto dry shelf");
    column(zone,70,64,10,BlockRock);expect(!survey(w,64.5,64.5).falls,"dry bank is no waterfall");
    column(zone,70,64,4,BlockWater);
    expect(!survey(w,77.5,64.5,4).falls,"loaded flat reach ending at unstreamed ground");
    column(zone,60,64,10,BlockRock);expect(survey(w,63.5,64.5).eddy,"shelter downstream of rock with water passing it");
    expect(!survey(w,57.5,64.5).eddy && !survey(w,66.5,64.5).eddy,"upstream and beyond the lee");
    column(zone,60,64,8,BlockWater);
    std::puts("PASS upstream lip, dry landing, solid bank, distant water, unstreamed ground and the extent of a real eddy.");
}
void hull(World &w,Zone &zone) {
    Creature c(92);w.m_localPlayer=&c;auto &e=c.m_entityData;e.appearance.size={1,1,2};e.hp=60;
    e.flags=1<<CreatureFlagInWater;e.currentAbility=AbilitySailBoat;e.position={Fixed(64.5f),Fixed(64.5f),Fixed(9)};
    auto travel=[&](float x,float y,int skill){
        t::clearLocalTravel();e.skillLevels[SkillBoatDriving]=skill;e.acceleration={x,y,0};
        t::Vec3 v{0,0,0};for(int i=0;i<20;++i)t::riverBoat(w,c,v,45);return v;
    };
    auto drift=travel(0,0,0),novice=travel(-1,1,0),trained=travel(-1,1,12),left=travel(-1,-1,12);
    expect(drift[0]>novice[0] && novice[0]>trained[0] && trained[1]>novice[1] && left[1]<0,"ferry angle and earned handling");
    e.binaryToggles.moored=true;t::Vec3 still{0,0,0};t::riverBoat(w,c,still,120);
    expect(still.squaredLength()==0 && !t::riverRun().river,"stone anchor holds");
    e.binaryToggles.moored=false;e.position[0]=Fixed(63.5);
    auto free=travel(0,0,0);column(zone,60,64,10,BlockRock);auto sheltered=travel(0,0,0);
    expect(t::riverRun().eddy && sheltered[0]<free[0]*.4f && !t::riverRun().splashes,"quiet water behind the rock");
    column(zone,60,64,8,BlockWater);e.position[0]=Fixed(67.5);t::clearLocalTravel();
    t::Vec3 run{2,0,0};t::riverBoat(w,c,run,20);
    expect(t::riverRun().splashes==1 && t::riverRun().crestMs>0,"ordinary crest");
    e.position[0]=Fixed(69.5);run={3,0,0};t::riverBoat(w,c,run,20);
    expect(e.currentAbility==AbilityNone && t::riverRun().capsized==1 && e.hp>=1 && e.hp<60,"crossing brim immediately after crest");
    e.position[0]=Fixed(67.5);e.position[1]=Fixed(64.5);e.currentAbility=AbilitySailBoat;e.hp=1.2f;
    column(zone,67,65,9,BlockRock);t::clearLocalTravel();run={0,7,0};t::riverBoat(w,c,run,20);
    expect(e.currentAbility==AbilityNone && e.hp==1 && t::riverRun().capsized==1,"nonlethal hard rock impact");
    e.currentAbility=AbilitySailBoat;t::clearLocalTravel();run={0,4,0};t::riverBoat(w,c,run,20);
    expect(e.currentAbility==AbilitySailBoat && t::riverRun().bumps==1,"a slow knock stays a knock");
    w.m_localPlayer=nullptr;
    std::puts("PASS two steering directions, novice and trained handling, mooring, lee drift, independent waves and hazards, fast and slow impact.");
}
}
int main(){auto w=std::make_unique<World>(nullptr,false);auto &z=reach(*w);readings(*w,z);hull(*w,z);}
