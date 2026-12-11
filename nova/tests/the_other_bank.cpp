// Runs in a temporary directory with an independent SQLite database.
#include "WollayOmens.cpp"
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
Creature &person(World &w,long long id,const P &pos) {
    auto *p=new Creature(id);w.m_creatures[id]=p;w.m_fieldTravelers.push_back(id);
    auto &e=p->m_entityData;e.position=pos;e.hostilityType=HostilityPlayer;e.hp=10;e.appearance.size={1,1,2};
    p->m_legacySeal[0]=static_cast<unsigned char>(id);std::snprintf(e.name,sizeof(e.name),"Guest%lld",id);
    return *p;
}
void crossing(World &w) {
    using namespace wonders;
    auto &zone=patch(w,63,60);
    omen::Spot bridge;bridge.kind=omen::Veil;bridge.x=62;bridge.y=62;bridge.z=2;bridge.span=16;bridge.bankRise=4;
    for(int u=-2;u<=18;++u)for(int v=-1;v<=1;++v) {
        const int h=2+std::clamp(u,0,16)*4/16;
        patch(w,62+u,62+v);
        auto &f=zone.m_fields[(62+v)*256+62+u];f.m_baseZ=h;f.m_groundZ=h;
    }
    auto &a=person(w,10,{Fixed(62),Fixed(62),Fixed(4)});
    auto &b=person(w,11,a.m_entityData.position);
    ServerUpdates out;std::set<Zone*> changed;
    w.m_day=8;
    auto walk=[&](Creature &who,int u,int z=0) {
        auto &e=who.m_entityData;
        e.position={Fixed(bridge.x+u)+.5f,Fixed(bridge.y)+.5f,Fixed(4+bridge.bankRise*std::clamp(u,0,bridge.span)/bridge.span+z)};
        ++ledger(w).tick;walkVeil(w,bridge,who,8,out,changed);
    };
    walk(a,16);walk(a,16);expect(zone.m_items.empty() && out.sounds.empty(),"arrival alone");
    walk(a,12);walk(a,8);walk(a,8);walk(a,4);expect(out.sounds.size()==3 && out.particles.size()==3,"three notes, no repeat on pause");
    auto start=out.sounds.front(),end=out.sounds.back();
    expect(start.pitch>end.pitch && int(end.position[0])==bridge.x+3,"reverse melody on next tread");
    walk(a,0);expect(zone.m_items.size()==1 && zone.m_items.back().reservedId==a.m_id,"finish from the higher bank");
    walk(a,0);expect(zone.m_items.size()==1,"same landing once");
    walk(b,0);walk(b,4);walk(b,0);expect(zone.m_items.size()==1,"return to original bank");
    b.m_entityData.binaryToggles.gliding=1;walk(b,6);walk(b,12);b.m_entityData.binaryToggles.gliding=0;walk(b,16);
    expect(zone.m_items.size()==1,"fly over");
    walk(b,15);walk(b,8,-6);walk(b,5);walk(b,0);expect(zone.m_items.size()==1,"fall under bridge");
    walk(b,4);walk(b,8);walk(b,12);walk(b,16);expect(zone.m_items.size()==2 && zone.m_items.back().reservedId==b.m_id,"second independent walker");
    auto &c=person(w,12,a.m_entityData.position);
    walk(c,0);walk(c,7);bridge.y+=1;walk(c,12);walk(c,16);bridge.y-=1;
    expect(zone.m_items.size()==2,"separate bridge");
    walk(c,0);walk(c,5);walk(c,16);expect(zone.m_items.size()==2,"missed middle treads");
    walk(c,0);walk(c,4);
    auto &f=zone.m_fields[62*256+68];const Block old=f.m_blocks[0];f.m_blocks[0]=Block({0,0,0},BlockAir);
    walk(c,10);walk(c,15);f.m_blocks[0]=old;
    expect(zone.m_items.size()==2,"broken span");
    auto &d=person(w,238,b.m_entityData.position);
    const auto at=b.m_entityData.position;
    auto offer=[&](Creature &who,const P &here){return grant(w,who,Veil,8,here,&changed,&out);};
    expect(!offer(d,at) && zone.m_items.size()==2,"rejected claim retracts pickup");
    int claims[Count];expect(readClaims(w,d,claims,true) && claims[Veil]==-1000,"rejected claim has no receipt");
    expect(!offer(c,P(Fixed(2000),Fixed(2000),Fixed(60))) && readClaims(w,c,claims,true) && claims[Veil]==-1000,"unloaded landing retries");
    const char damaged=3;w.m_database.write(claimKey(c),&damaged,1);
    expect(!offer(c,at) && zone.m_items.size()==2,"damaged ledger intact");
    auto &oldFriend=person(w,13,at);int ten[10];std::fill(ten,ten+10,-1000);ten[0]=4;
    w.m_database.write(claimKey(oldFriend),reinterpret_cast<const char*>(ten),sizeof(ten));
    expect(offer(oldFriend,at) && readClaims(w,oldFriend,claims,true) && claims[0]==4 && claims[Veil]==8,"older claim book grows on reward");
    auto other=std::make_unique<World>(nullptr,false);other->m_day=8;other->m_generationSeed=w.m_generationSeed;
    expect(other->m_database.open("neighbor.db") && readClaims(*other,a,claims) && claims[Veil]==-1000 &&
       ledger(*other).crossings.empty(),"same identity and seed, different world");
    std::puts("PASS both banks of a sloped deck, spatial notes, rests, return, flight, falls, separate sites and walkers, broken treads, failed and legacy claims.");
}
}
int main() {
    auto world=std::make_unique<World>(nullptr,false);world->m_name="veil";
    expect(world->m_database.open("veil.db"),"scratch database");crossing(*world);
}
