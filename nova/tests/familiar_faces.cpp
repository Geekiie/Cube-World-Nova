// Runs in a temporary directory with an independent SQLite database.
#include "WollayEcology.cpp"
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
void encounters(World &w) {
    using namespace roadstory;
    auto &db=w.m_database;
    Creature speaker(8901);
    auto &q=speaker.m_entityData.questZone;
    auto role=[&](int state,int who=0){q[0]=0;q[1]=0;q[2]=tag(Wanderer,state,true,who|(state==Camping?AtLitCamp:0));};
    Meeting a,b;auto get=[&](const char *owner,Meeting &v){return readMeeting(db,owner,0,v);};
    role(Camping);expect(get("A",a) && a.day<0,"first meeting");
    std::set<std::wstring> stories;
    for(int i=0;i<3;++i){role(Camping,i);stories.insert(line(w,speaker,true));}
    expect(stories.size()==3,"three camp stories");role(Camping);
    expect(keepMeeting(db,"A",speaker,12,11) && get("A",a) && a.where==Camping,"share a fire");
    role(InTown);
    expect(get("B",b) && b.day<0 && line(w,speaker,false,&a).find(L"fire")!=std::wstring::npos &&
       line(w,speaker,false,&b)!=line(w,speaker,false,&a),"separate introductions");
    q[1]=225;expect(keepMeeting(db,"A",speaker,16,11),"remember real town");
    Database again;expect(again.open("faces.db") && readMeeting(again,"A",0,b) && b.place==225 && b.day==16,"read town from independent connection");
    expect(!keepMeeting(db,"blocked",speaker,13,13) && get("blocked",b) && b.day<0,"write rejected");
    const char damaged=7;expect(db.write("damaged/road-faces/v1/0",&damaged,1) && !keepMeeting(db,"damaged",speaker,13,13),"damaged book retained");
    for(int x=52;x<70;++x)for(int y=60;y<66;++y)patch(w,x,y);
    speaker.m_entityData.position={Fixed(60),Fixed(63),Fixed(4)};speaker.m_entityData.appearance.size={1,1,2};
    auto &firstHelper=person(w,11,{Fixed(63),Fixed(63),Fixed(4)});
    auto &otherHelper=person(w,0x10000000bLL,{Fixed(68),Fixed(63),Fixed(4)});
    person(w,15,{Fixed(60),Fixed(63),Fixed(4)});
    WanderLive encounter;encounter.mode=Beset;encounter.bandits=2;encounter.bandit[0]=401;encounter.bandit[1]=402;
    rescueCredit(encounter,401,&firstHelper);rescueCredit(encounter,401,&otherHelper);rescueCredit(encounter,500,&otherHelper);
    expect(!rescuer(w,encounter,speaker),"missing bandit is not a rescue");
    rescueCredit(encounter,402,&otherHelper);expect(rescuer(w,encounter,speaker)==&firstHelper,"nearest actual helper in a tie");
    firstHelper.m_entityData.hp=0;expect(rescuer(w,encounter,speaker)==&otherHelper,"second living helper");
    role(Rescued);std::memcpy(&q[0],&otherHelper.m_id,sizeof(otherHelper.m_id));
    w.m_localPlayer=&firstHelper;auto publicLine=line(w,speaker,false);
    expect(!keepMeeting(db,"A",speaker,17,firstHelper.m_id),"same low ID cannot claim rescue");
    w.m_localPlayer=&otherHelper;
    expect(line(w,speaker,false)!=publicLine && keepMeeting(db,"B",speaker,17,otherHelper.m_id) && get("B",b) && b.rescued,"private thanks");
    role(Camping);expect(keepMeeting(db,"B",speaker,20,otherHelper.m_id) && get("B",b) && b.rescued,"rescue persists after camp");
    q[2]=tag(Rival,Parting,true,2<<2);std::memcpy(&q[0],&otherHelper.m_id,sizeof(otherHelper.m_id));
    expect(!letter(w,speaker).empty(),"companion's letter");
    w.m_localPlayer=&firstHelper;expect(letter(w,speaker).empty(),"bystander hears no letter");
    w.m_localPlayer=nullptr;
    auto other=std::make_unique<World>(nullptr,false);other->m_generationSeed=w.m_generationSeed;
    memory(w).walkers[58].roadMs=16;
    expect(memory(*other).walkers.empty() && memory(w).walkers[58].roadMs==16,"separate same-seed roads");
    std::puts("PASS three camp stories, separate listeners, town reload, damaged and blocked records, rescue ownership, private full-ID letters and independent roads.");
}
}
int main() {
    auto world=std::make_unique<World>(nullptr,false);
    expect(world->m_database.open("faces.db"),"scratch database");encounters(*world);
}
