// Runs in a temporary directory with an independent SQLite database.
#include "WollayLegends.cpp"
#include <cstdlib>
#include <memory>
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
    f.m_groundZ=2;f.m_baseZ=2;f.resize(1,0);f.m_blocks[0]=Block({68,90,52},BlockGrass);
    return *slot;
}
Creature &person(World &w,int id,const P &pos) {
    auto *p=new Creature(id);w.m_creatures[id]=p;w.m_fieldTravelers.push_back(id);
    auto &e=p->m_entityData;e.position=pos;e.hostilityType=HostilityPlayer;e.hp=10;e.appearance.size={1,1,2};
    p->m_legacySeal[0]=static_cast<unsigned char>(id);std::snprintf(e.name,sizeof(e.name),"Rider%d",id);
    return *p;
}
void trailAndGround(World &w) {
    for(int x=58;x<74;++x)for(int y=58;y<72;++y)patch(w,x,y);
    Creature fox(500);
    fox.m_entityData.position={Fixed(65),Fixed(63),Fixed(4)};fox.m_entityData.appearance.size={1,1,2};
    auto &a=person(w,21,{Fixed(62),Fixed(63),Fixed(4)});
    auto &b=person(w,22,{Fixed(140),Fixed(63),Fixed(4)});
    std::map<long long,int> clock;
    auto watch=[&]{return legends::trailWitness(w,fox,clock,26,1000,250,true);};
    expect(!watch() && !watch(),"first half of a walk");
    a.m_entityData.position[0]=Fixed(150);b.m_entityData.position[0]=Fixed(62);
    expect(!watch() && !watch(),"second visitor cannot finish another walker's time");
    expect(!watch() && watch()==&b,"patient second traveler earns the invitation");
    auto &field=w.zone(0,0)->m_fields[63*256+64];field.resize(7,0);
    for(int i=0;i<7;++i)field.m_blocks[i]=Block({50,50,50},BlockRock);
    expect(!watch(),"stone blocks a witness");
    P floor;expect(legends::giftGround(w,67,65,floor),"clear trail bed");
    Item stone;stone.category=ItemCategoryMaterial;stone.id=MaterialItemNugget;stone.level=1;
    auto &items=w.zone(0,0)->m_items;ServerUpdates out;
    w.m_day=12;
    auto give=[&](const char *key){return legends::leaveKeepsake(w,key,3,stone,floor,b,out);};
    expect(give("reject-keepsake")==legends::Offering::Retry && items.empty() && out.items.empty(),"rejected receipt rolls back physical gift");
    expect(give("old-range")==legends::Offering::Given && items.size()==1,"gift and day commit");
    w.m_day=14;expect(give("old-range")==legends::Offering::Resting && items.size()==1,"range still resting");
    w.m_day=15;expect(give("old-range")==legends::Offering::Given && items.size()==2,"old range can offer again on third day");
    const char corrupt=0;w.m_database.write("damaged-range",&corrupt,1);
    expect(give("damaged-range")==legends::Offering::Retry && items.size()==2,"damaged day keeps its evidence");
    std::puts("PASS individual followers, rock cover, safe footing, physical rewards, legacy day interval, failure and damaged receipt.");
}
void wakeAndRiders(World &w) {
    const int seed=2015;w.m_generationSeed=seed;
    int zx=-1,zy=-1;
    for(int x=5;x<240 && zx<0;++x)for(int y=5;y<240;++y)if(legends::whaleZone(seed,x,y)){zx=x;zy=y;break;}
    expect(zx>0,"seeded whale range");
    const auto key=legends::whaleTrack(seed,zx,zy);
    bool present=false;
    for(int day=16;day<48 && !present;++day)for(int minute=360;minute<1320;minute+=3) {
        const auto pass=legends::whalePassage(key,day,minute*60000);
        if(pass.progress>.45f && pass.progress<.55f){w.m_day=day;w.m_time=minute*60000;present=true;break;}
    }
    expect(present,"daylight passage");
    float yaw=0;auto at=legends::whalePosition(w,zx,zy,yaw);
    const float turn=yaw*.01745329252f;
    const P ride=at+P(Fixed(22.f*std::sin(turn)),Fixed(-22.f*std::cos(turn)),Fixed(-8));
    Creature distantGlider(109);distantGlider.m_entityData.position={Fixed(400),Fixed(400),Fixed(7)};
    // The air corridor must be streamed even when there is no suitable landing below.
    for(int step=0;step<=22;++step) {
        P cell=at+P(plasma::Vector<3,float>(ride-at)*(float(step)/22));
        const int ax=int(cell[0]),ay=int(cell[1]);
        auto &zone=patch(w,ax,ay);
        zone.m_fields[(ay&255)*256+(ax&255)].m_blocks[0]=Block({40,70,102},BlockWater);
    }
    auto &first=person(w,31,ride);
    expect(legends::whaleWake(w,distantGlider)==0 && legends::whaleWake(w,first)>0 && legends::whaleWake(w,distantGlider)==0,"distant glider cannot mask a rider at the same instant");
    for(int k=32;k<=36;++k)person(w,k,ride);
    for(int k=31;k<=36;++k)w.creatureByID(k)->m_entityData.binaryToggles.gliding=true;
    Creature whale(901);auto &e=whale.m_entityData;
    e.appearance.size={11.f,33.f,7.f};e.hp=30;e.questZone={zx,zy,legends::Tag|legends::Whale};
    legends::Wander crossing(legends::Whale,zx*256+128,zy*256+128,0);
    ServerUpdates out;
    for(int i=0;i<82;++i){w.m_clock+=400;crossing.Update(&whale,&w,400,&out);}
    // Everybody has flown long enough, but the landing field has yet to stream.
    auto &meadow=patch(w,int(ride[0]),int(ride[1]));
    for(int x=int(ride[0])-3;x<=int(ride[0])+3;++x)for(int y=int(ride[1])-3;y<=int(ride[1])+3;++y)patch(w,x,y);
    for(int i=0;i<8;++i){w.m_clock+=400;crossing.Update(&whale,&w,400,&out);}
    expect(meadow.m_items.size()==6,"six gliders get their own plume after the terrain arrives");
    std::set<long long> owners;for(const auto &item:meadow.m_items)owners.insert(item.reservedId);
    expect(owners.size()==6,"plumes belong to the actual riders");
    legends::Wander reloaded(legends::Whale,zx*256+128,zy*256+128,0);
    for(int i=0;i<84;++i){w.m_clock+=400;reloaded.Update(&whale,&w,400,&out);}
    expect(meadow.m_items.size()==6,"reloaded whale honors the same crossing");
    std::puts("PASS simultaneous distant and nearby gliders, six independent riders, deferred plume landing and cold crossing receipts.");
}
}
int main() {
    auto w=std::make_unique<World>(nullptr,false);expect(w->m_database.open("wanderers.db"),"scratch database");
    w->m_name="wanderers";trailAndGround(*w);wakeAndRiders(*w);
}
