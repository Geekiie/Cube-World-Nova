// Included in the guild authority's private storage helpers.
struct ReturnedExpedition {
    char traveler[16]{};
    int day=0,townSeed=0,kind=0,floor=-1,theme=-1;
};
static_assert(sizeof(ReturnedExpedition)==36,"Regional register entry layout");

struct ArchiveDistrict {int band,group;};
ArchiveDistrict districtOf(World &w,int townX,int townY) {
    const auto land=wollay::landAt(w.m_generationSeed,townX,townY,w.m_compactSettlements,true);
    int band=land.y;
    int group=wollay::floorLand(land.x,3);
    if(w.m_marketTerritories) {
        const int index=wollay::seatIndex(w.m_generationSeed,land,band);
        group=wollay::floorLand(index+1,3);
    }
    return {band,group};
}
std::string archiveKey(ArchiveDistrict district) {
    return "nova/guild/regional-register/v1/"+std::to_string(district.band)+"_"+std::to_string(district.group);
}
bool leafCount(World &w,const std::string &key,int &count) {
    BytesIO data;
    bool found=false;
    count=0;
    if(!w.m_database.readOptional(key,data,found)) return false;
    if(!found) return true;
    if(data.size()!=sizeof(count))return false;
    data.read(&count,sizeof(count));
    return count>=0;
}
std::string dispatchKey(int x,int y) {
    return "nova/guild/raven-fold/v1/"+std::to_string(x)+"_"+std::to_string(y);
}
bool loadDispatch(World &w,int x,int y,Dispatch &paper) {
    BytesIO data;bool found=false;
    if(!w.m_database.readOptional(dispatchKey(x,y),data,found))return false;
    if(!found){paper={};return true;}
    if(data.size()!=sizeof(Dispatch))return false;
    Dispatch saved;data.read(&saved,sizeof(saved));
    if(saved.page<1 || saved.day<0 || saved.time<0 || saved.time>=86400000)return false;
    paper=saved;return true;
}
bool sendDispatch(World &w,const Job &job,int page) {
    // The hall sends news only when people return, an illness is treated or a
    // deep expedition succeeds. The same hall keeps at least three quiet days.
    if(job.kind!=Rescue && job.kind!=Remedy && job.kind!=Delve)return true;
    Dispatch last;if(!loadDispatch(w,job.x,job.y,last))return false;
    if(last.page && static_cast<long long>(w.m_day)-last.day<=3)return true;
    Dispatch paper{page,w.m_day,w.m_time};
    return w.m_database.write(dispatchKey(job.x,job.y),reinterpret_cast<const char*>(&paper),sizeof(paper));
}
bool appendReturn(World &w,const Creature &traveler,const Job &job) {
    const auto *town=w.getRecord(job.x/2048,job.y/2048);
    if(!town || town->kind!=Region::Record::SceneryCity) return false;
    const auto key=archiveKey(districtOf(w,job.x,job.y));
    int count;
    if(!leafCount(w,key,count) || count==(std::numeric_limits<int>::max)()) return false;
    ReturnedExpedition leaf;
    std::memcpy(leaf.traveler,traveler.m_entityData.name,sizeof(leaf.traveler)-1);
    leaf.day=w.m_day;
    leaf.townSeed=town->seed;
    leaf.kind=job.kind;
    if(job.kind>=Delve || (job.kind==Supply && mineSpecimen(job.subject)>=0)) {
        leaf.floor=job.floor;
        leaf.theme=contractTheme(job);
    }
    ++count;
    return w.m_database.write(key+"/"+std::to_string(count),reinterpret_cast<const char*>(&leaf),sizeof(leaf)) &&
           w.m_database.write(key,reinterpret_cast<const char*>(&count),sizeof(count)) && sendDispatch(w,job,count);
}
