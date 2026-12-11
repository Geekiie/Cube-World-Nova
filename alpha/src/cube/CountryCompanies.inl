// Retain the eight-road v1 layout when opening an older traveler's history.
constexpr int StandingShift=10,FriendBit=0x2000,BestedBit=0x4000,BestedToday=0x8000;
constexpr int AmbushBeaten=0x400,LoadLost=0x800;
struct Standing { long long road=0;int meets=0,lastMeet=-1,helped=0,lastHelp=-1,bested=0,lastBested=-1; };
struct Standings { int magic=0x52564c31;Standing entry[8]; };
struct History { Standings past;int raceDay[8]={-1,-1,-1,-1,-1,-1,-1,-1}; };
} // unnamed namespace
struct CompanyBook {
    std::map<std::string,History> visitors;
    std::map<long long,int> losses;
};
namespace {
CompanyBook &companies(World &w) {
    if(!w.m_countryBook)w.m_countryBook=std::make_shared<CompanyBook>();
    return *w.m_countryBook;
}
bool validHistory(const History &h) {
    if(h.past.magic!=Standings().magic)return false;
    for(int i=0;i<8;++i) {
        const auto &s=h.past.entry[i];
        if(s.meets<0 || s.helped<0 || s.bested<0 || s.lastMeet< -1 || s.lastHelp< -1 ||
           s.lastBested< -1 || h.raceDay[i]< -1)return false;
        for(int j=0;s.road && j<i;++j)if(h.past.entry[j].road==s.road)return false;
    }
    return true;
}
History *history(World &w,const Creature &p) {
    if(!w.m_database.isOpen())return nullptr;
    const auto key=traveler::key("nova/rivals/v2/",p.m_legacySeal.data());
    if(key.empty())return nullptr;
    auto &cache=companies(w).visitors;
    auto it=cache.find(key);
    if(it!=cache.end())return &it->second;
    History h;BytesIO data;bool found=false;
    if(!w.m_database.readOptional(key,data,found))return nullptr;
    if(found) {
        if(data.size()!=sizeof(h) || !data.take(h))return nullptr;
    } else {
        if(!w.m_database.readOptional(traveler::key("nova/rivals/v1/",p.m_legacySeal.data()),data,found))return nullptr;
        if(found && (data.size()!=sizeof(h.past) || !data.take(h.past)))return nullptr;
    }
    if(!validHistory(h))return nullptr;
    if(cache.size()>=256)cache.erase(cache.begin());
    return &cache.emplace(key,h).first->second;
}
int page(const History &h,long long road) {
    int oldest=0;
    for(int i=0;i<8;++i) {
        if(h.past.entry[i].road==road)return i;
        if(h.past.entry[i].lastMeet<h.past.entry[oldest].lastMeet)oldest=i;
    }
    return oldest;
}
enum Mark { Meet, Help, Accept, Arrive };
bool remember(World &w,const Creature &p,long long road,Mark mark) {
    auto *saved=history(w,p);
    if(!saved || !road || w.m_day<0)return false;
    auto next=*saved;const int i=page(next,road);auto &s=next.past.entry[i];
    if(s.road!=road) {
        if(mark==Arrive)return false;
        s=Standing();s.road=road;next.raceDay[i]=-1;
    }
    auto stamp=[&](int &last,int &count) {
        if(last>=w.m_day)return;
        last=w.m_day;if(count<2147483647)++count;
    };
    if(mark==Arrive) {
        if(next.raceDay[i]!=w.m_day || s.lastBested>=w.m_day)return false;
        stamp(s.lastBested,s.bested);
    } else {
        stamp(s.lastMeet,s.meets);
        if(mark==Help)stamp(s.lastHelp,s.helped);
        if(mark==Accept)next.raceDay[i]=w.m_day;
    }
    if(std::memcmp(&next,saved,sizeof(next))==0)return true;
    if(!w.m_database.write(traveler::key("nova/rivals/v2/",p.m_legacySeal.data()),
                           reinterpret_cast<const char*>(&next),sizeof(next)))return false;
    *saved=next;return true;
}
bool friends(const Standing &s){return s.helped>=2 && s.helped>=s.bested;}
int standingBits(const Standing &s,int day) {
    return ((std::min)(s.meets,7)<<StandingShift)|(friends(s)?FriendBit:0)|(s.bested>0?BestedBit:0)|
           (s.lastBested==day?BestedToday:0);
}
Creature *nearestTraveler(World &w,const Point &at,float reach) {
    Creature *best=nullptr;float nearest=reach*reach;
    for(auto id:w.m_fieldTravelers) {
        auto *p=w.creatureByID(id);
        if(!p || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer)continue;
        const float d=plasma::Vector<3,float>(p->m_entityData.position-at).squaredLength();
        if(d<nearest){nearest=d;best=p;}
    }
    return best;
}
// A load lost to the road is remembered for three days: that carrier stays
// off the road for the rest of the day, and its next walks speak of it.
std::string lossKey(const Road &r) {
    char text[40];std::snprintf(text,sizeof(text),"nova/country/v1/lost/%016llx",static_cast<unsigned long long>(r.identity));
    return text;
}
int lostDay(World &w,const Road &r) {
    auto &cache=companies(w).losses;
    auto it=cache.find(r.identity);
    if(it!=cache.end())return it->second;
    int day=-1000;BytesIO data;bool found=false;
    if(!w.m_database.isOpen() || !w.m_database.readOptional(lossKey(r),data,found))return day;
    if(found && (data.size()!=sizeof(day) || !data.take(day)))return -1000;
    return cache[r.identity]=day;
}
void loseLoad(World &w,const Road &r) {
    if(w.m_database.isOpen() && w.m_database.write(lossKey(r),reinterpret_cast<const char*>(&w.m_day),sizeof(w.m_day)))
        companies(w).losses[r.identity]=w.m_day;
}
// Road bandits who wait for an escorted load on one escorted trip in two.
long long banditId(const Road &r,int i){return (r.identity&0x00ffffffffffffffll)|0x4200000000000000ll|(8+i);}
Creature *ambusher(World &w,const Road &r,int i,int level,const Point &at,long long carrier,long long escort) {
    const long long id=banditId(r,i);
    if(auto *c=w.creatureByID(id))return c;
    Spawn s;s.race=RaceBandit;s.level=(std::max)(1,level);s.classType=i==1?ClassRanger:ClassWarrior;
    fillAppearance(s.race,s.appearance,nullptr);w.equip(&s,false);
    auto *c=new Creature(id);c->reset();
    auto &d=c->m_entityData;
    d.race=s.race;d.classType=s.classType;d.appearance=s.appearance;d.equipment=s.equipment;d.multipliers=s.multipliers;
    d.level=s.level;d.hostilityType=HostilityEnemy;
    d.questZone={r.firstSeed,r.secondSeed,0};
    d.position=at;d.position[2]+=Fixed(d.appearance.size[2]*.5f);d.origin=d.position;
    d.spawnSlot={int(at[0])/256,int(at[1])/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
    strncpy_s(d.name,i==1?"Road Bandit Archer":"Road Bandit",_TRUNCATE);
    d.hp=c->maxHP();
    c->m_despawnDistance=95.f;
    c->m_behavior=new CombatBehavior(24.f);
    c->m_aggro[carrier]=2.f;
    if(escort)c->m_aggro[escort]=1.f;
    w.m_creatures[id]=c;
    return c;
}
