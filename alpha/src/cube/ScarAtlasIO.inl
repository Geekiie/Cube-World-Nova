// Included with the other local Scar generators. World and zone mutation run
// under the same region lock as the existing winding lift.
using Depth=scar_atlas::Depth;
bool readAtlas(World &w)
{
    std::lock_guard<std::recursive_mutex> guard(w.m_scarAtlasLock);
    if(w.m_scarAtlasReady)return true;
    if(w.m_client)return true;
    BytesIO file;bool exists=false;
    if(!w.m_database.readOptional("nova/scar/atlas/v1",file,exists))return false;
    scar_atlas::Chart chart;
    if(exists) {
        if(file.size()!=int(chart.depths.size()*sizeof(Depth)))return false;
        for(int i=0;i<scar_atlas::berths;++i) {
            Depth floor=0;file.read(&floor,sizeof(floor));
            if(floor && !chart.assign(i,floor))return false;
        }
    }
    w.m_scarAtlas=std::move(chart);
    w.m_scarAtlasReady=true;
    return true;
}
bool deepPosition(World &w,const CrownPlan &crown,Depth depth,WardPoint &zone)
{
    std::lock_guard<std::recursive_mutex> guard(w.m_scarAtlasLock);
    if(depth<=ScarSlots || !readAtlas(w))return false;
    const auto base=scarZoneAt(crown,1);
    const auto address=[&](int n){return scar_atlas::approach(base.u,base.v,n);};
    auto &chart=w.m_scarAtlas;
    int n=chart.propose(depth,[&](int candidate) {
        const auto pos=address(candidate);
        if(w.zone(pos.first,pos.second))return true;
        // During streaming the owner may already be at the new position and
        // still have no generated zone. Protect that request as well.
        for(const auto &entry:w.m_creatures) {
            const auto *c=entry.second;
            if(!c || c->m_entityData.hostilityType!=HostilityPlayer)continue;
            const auto &p=c->m_entityData.position;
            if(std::abs(int(p[0])/256-pos.first)<=3 && std::abs(int(p[1])/256-pos.second)<=3)return true;
        }
        return false;
    });
    if(n<0)return false;
    if(chart.depths[n]!=depth) {
        if(w.m_client)return false;
        auto next=chart;
        if(!next.assign(n,depth) ||
           !w.m_database.write("nova/scar/atlas/v1",reinterpret_cast<const char*>(next.depths.data()),
                               int(next.depths.size()*sizeof(Depth))))return false;
        chart=std::move(next);
    }
    const auto pos=address(n);zone={pos.first,pos.second};return true;
}

constexpr int oldPageMagic=0x31465053,pageMagic=0x32465053;
std::string pageKey(const Zone &z){return "nova/scar/stratum/"+std::to_string(z.m_scarInstance);}
Point pageOrigin(const Zone &z) {
    return {Fixed(z.m_position[0]*256+128),Fixed(z.m_position[1]*256+128),Fixed(z.m_scarBed)};
}

template<class T> bool takePage(BytesIO &stream,T &t) {
    if(stream.m_offset<0 || stream.size()-stream.m_offset<int(sizeof(T)))return false;
    stream.read(&t,sizeof(T));return true;
}
template<class T> void putPage(BytesIO &stream,const T &t){stream.write(&t,sizeof(T));}
struct SavedDrop {
    Item item;
    Point offset;
    float rotation=0,scale=0;
    int dropTime=0,hiddenTime=0,day=0;
    unsigned flags=0;
};
struct DropClaim {
    long long owner=0;
    int remaining=0, day=0;
    char name[16]{};
};
struct SavedCut {
    plasma::Vector<3,int> offset;
    Block block;
    int day=0;
};
struct SavedCourse {
    std::vector<SavedDrop> drops;
    std::vector<DropClaim> claims;
    std::vector<SavedCut> cuts;
    std::vector<std::pair<int,int>> timers;
    std::vector<unsigned char> stations;
};

bool restorePage(World &w,Zone &z) {
    BytesIO input;bool found=false;
    if(!w.m_database.readOptional(pageKey(z),input,found))return false;
    if(!found)return true;
    int magic=0,nd=0,nc=0,ns=0,no=0;Depth floor=0;
    // Older absolute pages ended just before the optional shrine or cache.
    auto stationCountMatches=[&](int count) {
        if(count==z.m_scarStationsCount) return true;
        if(count<0 || count!=z.m_scarStationsCount-1) return false;
        const auto tag=z.m_objects[z.m_scarStationsFirst+count].unused38;
        return scarTagged(tag) && (S(tag&255)==S::Shrine || S(tag&255)==S::Cache);
    };
    if(!takePage(input,magic) || (magic!=pageMagic && magic!=oldPageMagic) || !takePage(input,floor) || floor!=z.m_scarInstance ||
       !takePage(input,nd) || !takePage(input,nc) || !takePage(input,ns) || !takePage(input,no) ||
       nd<0 || nc<0 || ns!=z.m_scarPeopleCount || !stationCountMatches(no))return false;
    const int64_t want=int64_t(nd)*(sizeof(SavedDrop)+(magic==pageMagic?sizeof(DropClaim):0))+int64_t(nc)*sizeof(SavedCut)+int64_t(ns)*2*sizeof(int)+no;
    if(want!=input.size()-input.m_offset)return false;
    SavedCourse page;
    page.drops.resize(nd);page.cuts.resize(nc);page.timers.resize(ns);page.stations.resize(no);
    for(auto &d:page.drops) {
        if(!takePage(input,d) || d.item.spiritCount<0 || d.item.spiritCount>Item::SpiritCapacity ||
           !std::isfinite(d.rotation) || !std::isfinite(d.scale) || d.flags>255u ||
           std::abs(float(d.offset[0]))>=128.f || std::abs(float(d.offset[1]))>=128.f ||
           (float(d.offset[2])< -65536.f || float(d.offset[2])>50.f))return false;
    }
    page.claims.resize(nd);
    if(magic==pageMagic)for(auto &claim:page.claims)
        if(!takePage(input,claim) || claim.remaining<0)return false;
    for(auto &b:page.cuts)if(!takePage(input,b) || b.offset[0]<-128 || b.offset[0]>=128 ||
        b.offset[1]<-128 || b.offset[1]>=128 || (b.offset[2]<-65536 || b.offset[2]>50))return false;
    for(auto &s:page.timers)if(!takePage(input,s.first) || !takePage(input,s.second))return false;
    for(auto &state:page.stations)if(!takePage(input,state))return false;
    const auto origin=pageOrigin(z);
    for(size_t i=0;i<page.drops.size();++i) {
        const auto &d=page.drops[i];const auto &claim=page.claims[i];
        if(d.day>=0 && d.day<w.m_day-3)continue;
        Zone::ZoneItem drop;drop.item=d.item;drop.position=origin+d.offset;
        drop.rotation=d.rotation;drop.scale=d.scale;drop.dropTime=d.dropTime;
        drop.hiddenTimeRemaining=d.hiddenTime;drop.dropDay=d.day;drop.flags=static_cast<unsigned char>(d.flags);
        drop.spawnKey=freshPickupKey();
        if(claim.remaining>0 && claim.day==w.m_day && claim.name[0]) {
            drop.reservedId=claim.owner;drop.reservationMs=claim.remaining;
            std::memcpy(drop.reservedName,claim.name,sizeof(drop.reservedName));
        }
        z.m_items.push_back(drop);
    }
    for(const auto &saved:page.cuts) {
        if(saved.day>=0 && saved.day<w.m_day-3)continue;
        Zone::CubeChange cut;cut.position=saved.offset+plasma::Vector<3,int>(origin);
        cut.block=saved.block;cut.day=saved.day;
        if(z.recordBlock(cut))w.setBlock(cut.position[0],cut.position[1],cut.position[2],cut.block,&z);
    }
    for(int i=0;i<ns;++i) {
        auto *s=z.m_spawns[z.m_scarPeopleFirst+i];
        s->respawnTimeRemaining=page.timers[i].first;s->deathDay=page.timers[i].second;
    }
    for(int i=0;i<no;++i)z.m_objects[z.m_scarStationsFirst+i].active=page.stations[i];
    return true;
}
