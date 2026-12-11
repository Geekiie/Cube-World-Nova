// Standalone shared-clock and loaded terrain fixture.
#include "WollaySky.cpp"
#include <cstdlib>
using namespace cube;
namespace {
using P=plasma::Vector<3,Fixed>;
using V=plasma::Vector<3,float>;
void expect(bool ok,const char *why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
Zone &patch(World &w,int x,int y) {
    const int zx=x/256,zy=y/256;
    if(!w.getRegion(zx/64,zy/64))w.m_regions[zx/64][zy/64]=new Region;
    auto &slot=w.getRegion(zx/64,zy/64)->m_zones[zx%64][zy%64];
    if(!slot) {slot=new Zone;slot->m_position={zx,zy};}
    auto &f=slot->m_fields[(y%256)*256+x%256];
    f.temperature=.6f;f.m_groundZ=2;f.m_baseZ=2;f.resize(1,0);f.m_blocks[0]=Block({68,90,52},BlockGrass);
    return *slot;
}
Creature &person(World &w,long long id,const P &pos) {
    auto *p=new Creature(id);w.m_creatures[id]=p;w.m_fieldTravelers.push_back(id);
    auto &e=p->m_entityData;e.position=pos;e.hostilityType=HostilityPlayer;e.hp=10;e.appearance.size={1,1,2};
    p->m_legacySeal[0]=static_cast<unsigned char>(id);std::snprintf(e.name,sizeof(e.name),"Guest%lld",id);
    return *p;
}

void clockAt(World &w,long long stamp) {
    w.m_day=int(stamp/86400000LL);w.m_time=int(stamp%86400000LL);
}
void field(World &w,World &neighbor) {
    constexpr unsigned seed=617;
    auto &other=neighbor;
    storm::Bolt bolt{};
    long long time=0;
    for(long long slot=1;slot<200000 && !time;++slot) {
        if(!storm::bolt(seed,slot,0,0,bolt) || bolt.x<100 || bolt.y<100)continue;
        const auto at=slot*storm::SlotGameMs+bolt.atMs;
        if(sky::at(seed,int(at/86400000LL),int((at-storm::WarningLead)%86400000LL)).weather==sky::Weather::Thunder &&
           sky::at(seed,int(at/86400000LL),int(at%86400000LL)).weather==sky::Weather::Thunder)time=at;
    }
    expect(time>0,"real thunder calendar");
    const long long omen=time-storm::WarningLead;
    auto due=[&](long long left,long long right,int lead){
        storm::Bolt seen{};
        const bool yes=storm::due(seed,0,0,int(left/86400000LL),int(left%86400000LL),int(right/86400000LL),int(right%86400000LL),seen,lead);
        return yes && seen.x==bolt.x && seen.y==bolt.y && seen.hash==bolt.hash;
    };
    expect(due(omen-30,omen,storm::WarningLead) && due(time-30,time,0),"same strike center and seed");
    expect(!due(omen,omen+30,storm::WarningLead) && !due(time,time+30,0) && !due(time-25000,time,0),"one tick, no time-jump replay");
    for(auto *world:{&w,&other}) {
        world->m_hasMarketWard=true;world->m_livingGeography=true;world->m_marketTerritories=7;world->m_generationSeed=seed;
        for(int x=bolt.x-52;x<=bolt.x+52;++x)for(int y=bolt.y-52;y<=bolt.y+52;++y)patch(*world,x,y);
    }
    int x=0,y=0,z=0;
    expect(storm::strikePoint(w,bolt,x,y,z),"loaded storm");
    const P top(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z));
    auto &p=person(w,101,top+P(3,0,1)),&q=person(other,102,top+P(3,0,1));
    const int zx=x/256,zy=y/256;
    auto &door=w.zone(zx,zy)->m_objects.emplace_back();door.type=StaticObjectDoor;door.active=true;
    door.position=top+P(1,0,0);door.size={.55f,6.f,5.f};
    expect(!sky::exposedToBolt(w,top,p),"stone door protects flank");door.active=false;
    expect(sky::exposedToBolt(w,top,p),"open ground");
    auto *wall=w.getField(x+1,y);wall->resize(4,0);
    for(int i=1;i<4;++i)wall->m_blocks[i]=Block({70,68,65},BlockRock);
    expect(!sky::exposedToBolt(w,top,p),"actual wall");wall->resize(1,0);
    auto *roof=w.getField(x+3,y);roof->resize(7,0);roof->m_blocks[6]=Block({53,91,51},BlockLeaves);
    expect(!sky::exposedToBolt(w,top,p),"leaf cover");roof->resize(1,0);
    p.m_entityData.position=top+P(6,0,1);
    expect(!sky::exposedToBolt(w,top,p),"out of radius");
    std::set<Zone*> changed;ServerUpdates a,b;
    auto tick=[&](World &site,Creature &guest,long long at,ServerUpdates &out){
        clockAt(site,at-30);const int pd=site.m_day,pt=site.m_time;clockAt(site,at);
        sky::lightning(site,pd,pt,{&guest},&changed,out);
    };
    tick(w,p,omen,a);tick(other,q,omen,b);
    expect(a.sounds.size()==1 && a.particles.size()==1 && b.sounds.size()==1 && a.hits.empty(),"two worlds hear one advance cue each");
    expect(float(a.particles.front().position[0]-top[0])==0.f && a.particles.front().acceleration[2]>0,"spark at selected column");
    tick(w,p,time,a);expect(a.particles.size()==2 && a.hits.empty(),"escape the strike");
    auto *substrate=w.getField(x,y);
    for(int material:{BlockRock,BlockSand,BlockLeaves}){
        substrate->m_blocks[0]=Block({44,68,95},static_cast<unsigned char>(material));
        ServerUpdates debris;sky::stirStrikeGround(w,x,y,z,false,false,debris);
        const auto &grain=debris.particles.front();
        expect(std::abs(grain.color[1]-68.f/255.f)<.001f && grain.count==(material==BlockRock?4:material==BlockLeaves?8:6),"ground color and fragments");
    }
    float previous=0.f;
    for(int t=0;t<=300;++t){
        const auto light=storm::skyAfterglow(t);
        expect(light>=0 && light<=1 && (t<=45?light>=previous:light<=previous),"single sky pulse");previous=light;
    }
}
}
int main(){
    auto a=std::make_unique<World>(nullptr,false),b=std::make_unique<World>(nullptr,false);
    field(*a,*b);
    std::puts("PASS one localized warning and strike on two independent clocks, door and voxel shelter, escape radius, three terrain responses, and one sky afterglow.");
}
