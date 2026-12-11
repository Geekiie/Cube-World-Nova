// Standalone test of the authoritative instrument and lair paths.
#include "WollayEcology.cpp"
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

void music(World &w) {
    using namespace ecology;
    for(int x=40;x<95;++x)for(int y=57;y<72;++y)patch(w,x,y);
    auto place=[](float x){return P(Fixed(x),Fixed(64.5f),Fixed(4));};
    auto &singer=person(w,16,place(54.5f));
    auto &second=person(w,17,place(55.5f));
    auto &maw=person(w,200,place(68.5f));
    maw.m_entityData.hostilityType=HostilityFriendlyNpc;
    for(auto form:{StairJaw,VaultJaw}) {
        maw.m_entityData.questZone[2]=tag(form,Quiet);
        DeepVisit visit;ServerUpdates out;
        w.m_clock=10000;
        auto &door=w.zone(0,0)->m_objects.emplace_back();door.type=StaticObjectDoor;door.active=true;
        door.position=place(62.5f);door.position[2]=Fixed(3);door.size={1,5,6};
        expect(!hearDeepPhrase(w,singer,maw,form,visit,SoundMagic02,.8f),"closed crypt door");
        door.active=false;
        auto *wall=w.getField(62,64);wall->resize(3,0);wall->m_blocks[2]=Block({83,78,74},BlockRock);
        expect(!hearDeepPhrase(w,singer,maw,form,visit,SoundMagic02,.8f),"solid cave wall");
        wall->m_blocks[2]=Block({0,0,0},BlockAir);
        singer.m_entityData.position=place(42.5f);
        expect(!hearDeepPhrase(w,singer,maw,form,visit,SoundMagic02,.8f),"range");
        singer.m_entityData.position=place(54.5f);
        expect(hearDeepPhrase(w,singer,maw,form,visit,SoundMagic02,.8f),"first phrase");
        expect(!hearDeepPhrase(w,second,maw,form,visit,SoundGate,1.f),"shared downbeat");
        answerDeepPhrase(w,maw,form,false,visit,out);expect(out.sounds.empty(),"answer waits a beat");
        w.m_clock+=500;answerDeepPhrase(w,maw,form,false,visit,out);
        expect(out.sounds.size()==1 && out.particles.size()==2 && !visit.pending,"two-sided cue");
        const auto &sound=out.sounds.front();const auto &a=out.particles.front();const auto &b=out.particles.back();
        if(form==StairJaw)expect(sound.sound==SoundMagic02 && std::abs(sound.pitch-.6f)<.01f &&
            a.acceleration[1]>0 && b.acceleration[1]>0,"flat note and outward breath");
        else expect(sound.sound==SoundPickup && a.acceleration[0]>0 && b.acceleration[0]<0,"coins pull toward seam");
        answerDeepPhrase(w,maw,form,false,visit,out);
        expect(out.sounds.size()==1 && state(maw.m_entityData.questZone[2])==Quiet,"one answer, still disguised");
        w.m_clock+=2000;expect(hearDeepPhrase(w,second,maw,form,visit,SoundGate,.8f),"partner can investigate");
        answerDeepPhrase(w,maw,form,true,visit,out);expect(!visit.pending && out.sounds.size()==1,"awakening cancels response");
        w.m_clock+=2000;expect(hearDeepPhrase(w,singer,maw,form,visit,SoundMagic02,.8f),"new performance");
        w.m_clock+=8000;answerDeepPhrase(w,maw,form,false,visit,out);expect(out.sounds.size()==1,"old reply expires");
    }
}
void worlds(World &a,World &b) {
    using namespace ecology;
    a.m_day=b.m_day=22;
    expect(a.m_database.open(":memory:") && b.m_database.open(":memory:"),"separate ledgers");
    auto key=deepKey(32,48,11,StairJaw);
    DeepRecord slain;slain.slain=22;expect(writeDeep(a,key,slain),"save first world");
    expect(readDeep(a,key).slain==22 && readDeep(b,key).slain<0,"same day and coordinates, different worlds");
    deepMemory(a).retry[77]=12;deepMemory(a).sites[77].pending=true;
    expect(!deepMemory(b).sites.count(77) && !deepMemory(b).retry.count(77),"separate waiting rooms");
    a.m_roadAmbushes.reset();expect(readDeep(a,key).slain==22 && deepMemory(a).sites.empty(),"cold return to original ledger");
    a.m_database.close();slain.slain=44;expect(!writeDeep(a,key,slain) && readDeep(a,key).slain==22,"failed write retains prior cached day");
}
}
int main() {
    auto a=std::make_unique<World>(nullptr,false),b=std::make_unique<World>(nullptr,false);
    a->m_livingGeography=true;a->m_marketTerritories=7;
    music(*a);worlds(*a,*b);
    std::puts("PASS two disguises, pitch and direction, co-op and stale responses, stone, doors, range, separate world caches and old-format lair recovery.");
}
