// Standalone two-player kettle using the shipped native interaction and database.
#include "TravelCamp.cpp"
#include "sqlite3.h"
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
    f.m_groundZ=2;f.m_baseZ=2;f.resize(1,0);f.m_blocks[0]=Block({68,90,52},BlockGrass);
    return *slot;
}
Creature &person(World &w,long long id,const P &pos) {
    auto *p=new Creature(id);w.m_creatures[id]=p;w.m_fieldTravelers.push_back(id);
    auto &e=p->m_entityData;e.position=pos;e.hostilityType=HostilityPlayer;e.hp=10;e.appearance.size={1,1,2};
    p->m_legacySeal[0]=static_cast<unsigned char>(id);std::snprintf(e.name,sizeof(e.name),"Guest%lld",id);
    return *p;
}

void sql(const char *statement) {
    sqlite3 *db=nullptr;
    expect(sqlite3_open("stew.db",&db)==SQLITE_OK,"second connection");
    expect(sqlite3_exec(db,statement,nullptr,nullptr,nullptr)==SQLITE_OK,"rule on scratch ledger");sqlite3_close(db);
}
void kitchen(World &w) {
    using namespace wollay;
    std::remove("stew.db");expect(w.m_database.open("stew.db"),"open scratch kitchen");
    w.m_day=3;w.m_time=100000;w.m_livingGeography=true;w.m_marketTerritories=7;
    for(int x=45;x<94;++x)for(int y=45;y<94;++y)patch(w,x,y);
    auto &zone=*w.zone(0,0);Camp c;c.owner[0]=1;c.x=c.y=64;
    for(int &e:c.elevation)e=3;
    std::vector<Camp> camps{c};expect(saveCamps(w,zone,camps),"old camp ledger");
    prepareCamp(w,zone);
    const int k=zone.m_travelCampBase+Kettle;
    auto rim=zone.m_objects[k].position;
    auto &host=person(w,100,rim+P(0,1.2f,1.1f));
    auto &guest=person(w,101,rim+P(.7f,1.4f,1.1f));
    host.m_entityData.level=9;guest.m_entityData.level=12;
    auto drop=[&](int id,const P &at){
        Zone::ZoneItem d;d.dropDay=w.m_day;d.position=at;d.item.category=ItemCategoryMaterial;d.item.id=id;zone.m_items.push_back(d);
    };
    auto rev=[&]{return campRevision(zone.m_objects[k]);};
    auto display=[&]{return zone.m_objects[k].occupantId;};
    ServerUpdates out;std::set<Zone*> changed;
    auto use=[&](Creature &who,int revision){
        Interaction a;a.type=InteractionUseObject;a.homeOwner[0]=who.m_id==host.m_id?1:2;
        a.position={0,0,k};a.homeRevision=revision;operateCamp(w,who,a,out,changed);
    };
    const P offer=rim+P(.3f,1.f,.25f);
    drop(MaterialItemPumpkin,offer);
    sql("CREATE TRIGGER refuse_saved_zone BEFORE INSERT ON blobs WHEN NEW.key='zone0_0' BEGIN SELECT RAISE(ABORT,'retry supper'); END");
    use(host,rev());stew::Pot pot;
    expect(readPot(w,c.owner,pot) && pot.recipe==stew::Empty && zone.m_items.size()==1 && !display(),"ingredient and pot roll back");
    sql("DROP TRIGGER refuse_saved_zone");
    use(host,rev());expect(zone.m_items.empty() && display()==stew::Pumpkin,"pumpkin on old kettle");
    drop(MaterialItemOnionSlice,offer);const int previous=rev();use(guest,previous);const auto cooking=display();
    expect(stew::portions(cooking)==2 && !stew::ready(cooking,stew::clock(w.m_day,w.m_time)) && zone.m_items.empty(),"guest starts shared stew");
    use(guest,rev());expect(rev()==previous+1 && display()==cooking,"cannot ladle too early");
    w.m_time+=90000;
    use(host,previous);expect(zone.m_items.empty(),"stale action after simmer");
    use(host,rev());expect(zone.m_items.size()==1 && stew::portions(display())==1,"first reserved ladle");
    const auto &bowl=zone.m_items.front();expect(bowl.reservedId==host.m_id && bowl.item.level==12 && stew::label(bowl.item) &&
        bowl.item.modifier==stew::BowlMark+stew::Onion && campSupper(bowl.item),"actual edible savory bowl");
    const auto firstDisplay=display();const int lastRev=rev();
    w.m_database.close();expect(w.m_database.open("stew.db") && readCamps(w,camps,false),"cold return");
    showCamp(w,zone,camps.front(),&out);expect(display()==firstDisplay,"one serving survives return");
    use(guest,lastRev);expect(zone.m_items.size()==2 && !display() && zone.m_items.back().reservedId==guest.m_id,"friend's own bowl");
    use(guest,lastRev);use(guest,rev());expect(zone.m_items.size()==2 && !display(),"replay and freshly served bowls do not cook themselves");
    zone.m_items.clear();
    drop(MaterialItemMushroom,offer);use(host,rev());expect(zone.m_items.size()==1 && campTea(zone.m_items.front().item),"ordinary mushroom tea");
    zone.m_items.clear();drop(MaterialItemPumpkin,offer);use(guest,rev());drop(MaterialItemMushroom,offer);use(host,rev());
    expect((display()&3)==stew::Mushroom,"woodland variation");
    expect(readCamps(w,camps,false),"repacking");camps.front().x+=12;
    showCamp(w,zone,camps.front(),&out);rim=zone.m_objects[k].position;
    expect((display()&3)==stew::Mushroom && int(rim[0])==78,"pot moves with this camp");
    // Ingredient behind a closed partition, on the far side of a kettle.
    auto &door=zone.m_objects.emplace_back();door.type=StaticObjectDoor;door.active=true;
    door.size={6,.45f,5};door.position=rim+P(0,1.8f,0);
    host.m_entityData.position=rim+P(0,1.2f,1);
    drop(MaterialItemMushroom,rim+P(0,3.f,.45f));
    expect(offering(w,zone,zone.m_objects[k],host,Kettle,0,false)<0,"closed door blocks dropped ingredient");
    door.active=false;expect(offering(w,zone,zone.m_objects[k],host,Kettle,0,false)>=0,"visible ingredient");
    w.m_database.close();
}
}
int main(){
    auto world=std::make_unique<World>(nullptr,false);kitchen(*world);
    std::puts("PASS pumpkin, onion and mushroom, ordinary tea, co-op portions and reservations, stale revisions, closed door, cold return, moved camp and forced write rollback.");
    return 0;
}
