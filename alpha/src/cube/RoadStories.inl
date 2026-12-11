#include "cube/RoadStories.h"
#include "cube/WollayDungeonState.h"
#include "cube/FieldSightings.h"
#include "cube/OrdinaryRoads.h"
#include <map>
#include <mutex>
#include <set>
#include <cstring>
#include <string>
#include <vector>
#include <cstdio>
// Road stories, rival companies, wanderers and world memory (2.2.39). Included at the end of
// WollayEcology.cpp, after RoadAmbush.inl, whose ground, cover and bandit helpers it shares.
// RoadStories.h describes the tag and the calls; notes2239/road-stories.md the design.
//
// Host only, revision-7 living worlds with a save. Every actor is a runtime creature (no zone
// spawn, nothing saved with a zone) and every scene is runtime blocks laid only in air over
// natural ground, re-laid while a traveler is inReach. What must outlast a session is kept in new
// keys under nova/roadstories/v1/ (old worlds simply have none):
//   safe/<cx>_<cy>   a road cell's quiet days            company/<i>  a rival company's memory
//   carcasses        the last twelve big beasts' bodies  wrecks       the last eight wagon wrecks
//   wanderer/<i>     a wanderer's road, meetings and camps
// No rand() is drawn: every choice is a hash of the world seed, the day and the place.
namespace cube { namespace roadstory {
namespace {
using APos=plasma::Vector<3,Fixed>;
using AVec=plasma::Vector<3,float>;
using Tone=plasma::Vector<3,unsigned char>;
using Piece=ambush::Piece;
constexpr unsigned Salt=0x72647374u;               // "rdst"
constexpr long long IdBase=0x5253000000000000ll;   // runtime ids: IdBase | kind << 40 | serial << 8 | member
constexpr int NoGround=-100000;
constexpr int Hour=3600000;
constexpr int StoryGap=90*60000,CompanyGap=50*60000; // real ms between one traveler's stories, companies
constexpr int Companies=6,Wanderers=3;
enum IdKind { StoryId=1,CampId,CompanyId,HollowId,WandererId,BanditId,CarpenterId };

long long makeId(int kind,unsigned serial,int member) {
    return IdBase|(static_cast<long long>(kind&15)<<40)|(static_cast<long long>(serial&0xffffffu)<<8)|(member&255);
}
unsigned nextSerial(World &w);
bool hosted(World &w){return !w.m_client && w.m_livingGeography && w.m_marketTerritories>=7 && w.m_database.isOpen();}
float flat2(const APos &a,const APos &b){const float dx=float(a[0]-b[0]),dy=float(a[1]-b[1]);return dx*dx+dy*dy;}
APos standOn(int x,int y,int top){return APos(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1));}
int restate(int t,int state){return (t&~0xf00)|((state&15)<<8);}
float facing(float dx,float dy){return float(std::atan2(double(-dx),double(dy))*57.2957795);}

// Natural dry ground of column x,y between high and low, looking through runtime building blocks
// (a scene's own pieces), so the same cells come back each time a scene is re-laid; else NoGround.
int floorOf(World &w,int x,int y,int high,int low) {
    for(int z=high;z>=low;--z) {
        const Block &b=w.getBlock(x,y,z,nullptr);
        const int t=b.blockType();
        if(t==BlockWater || t==BlockWet) return NoGround;
        if(!b.isSolid() || t==BlockBuilding) continue;
        if(!ambush::natural(t) || b.isInterior()) return NoGround;
        const int above=w.getBlock(x,y,z+1,nullptr).blockType();
        if(above==BlockWater || above==BlockWet) return NoGround;
        return z;
    }
    return NoGround;
}
// The top solid block of a loaded column (RaiderCamp's reading of the zone fields), else NoGround.
int columnTop(World &w,int x,int y) {
    auto *z=x>=0 && y>=0?w.zone(x/256,y/256):nullptr;
    if(!z) return NoGround;
    const auto &f=z->m_fields[(y%256)*256+(x%256)];
    for(int i=f.m_size-1;i>=0;--i) if(f.m_blocks[i].isSolid()) return f.m_baseZ+i;
    return NoGround;
}
bool openAbove(World &w,int x,int y,int z) {
    for(int h=1;h<=3;++h) if(w.getBlock(x,y,z+h,nullptr).blockType()!=BlockAir) return false;
    return true;
}
// A road block with three open blocks above it within reach columns of x,y and dz of z.
bool roadNear(World &w,int x,int y,int z,int reach,int dz,int &rx,int &ry,int &rz) {
    for(int r=0;r<=reach;++r) for(int dx=-r;dx<=r;++dx) for(int dy=-r;dy<=r;++dy) {
        if((std::max)(std::abs(dx),std::abs(dy))!=r) continue;
        for(int k=z+dz;k>=z-dz;--k) {
            const Block &b=w.getBlock(x+dx,y+dy,k,nullptr);
            if(!b.isSolid()) continue;
            if(b.blockType()==BlockRoad && openAbove(w,x+dx,y+dy,k)) { rx=x+dx;ry=y+dy;rz=k;return true; }
            break;
        }
    }
    return false;
}

void sendBlock(World &w,int x,int y,int z,const Block &b,ServerUpdates &out) {
    Zone::CubeChange change;change.position={x,y,z};change.block=b;change.day=w.m_day;out.blocks.push_back(change);
}
bool mine(const Block &now,const Block &b){return now.blockType()==BlockBuilding && now.color==b.color;}
void layPieces(World &w,const std::vector<Piece> &pieces,bool resend,ServerUpdates &out) {
    for(const auto &p:pieces) {
        const Block now=w.getBlock(p.x,p.y,p.z,nullptr);
        if(mine(now,p.block)) { if(resend) sendBlock(w,p.x,p.y,p.z,p.block,out); continue; }
        if(now.blockType()!=BlockAir) continue;
        w.setBlock(p.x,p.y,p.z,p.block,nullptr);sendBlock(w,p.x,p.y,p.z,p.block,out);
    }
}
void clearPieces(World &w,const std::vector<Piece> &pieces,ServerUpdates &out) {
    const Block air(Tone(0,0,0),BlockAir);
    for(const auto &p:pieces) {
        if(!mine(w.getBlock(p.x,p.y,p.z,nullptr),p.block)) continue;
        w.setBlock(p.x,p.y,p.z,air,nullptr);sendBlock(w,p.x,p.y,p.z,air,out);
    }
}
// Pieces of a scene not wanted now (another stage of it) are taken away, cell by cell.
void clearExcept(World &w,const std::vector<Piece> &old,const std::vector<Piece> &want,ServerUpdates &out) {
    std::vector<Piece> drop;
    for(const auto &p:old) {
        bool kept=false;
        for(const auto &q:want) if(q.x==p.x && q.y==p.y && q.z==p.z && q.block.color==p.block.color) { kept=true;break; }
        if(!kept) drop.push_back(p);
    }
    clearPieces(w,drop,out);
}
// A scene's plan: pieces on the natural ground inReach zRef, one to a cell.
struct Plan {
    World &w;int zRef;std::vector<Piece> pieces;
    Plan(World &world,int z):w(world),zRef(z){}
    void put(int x,int y,int lift,const Tone &tone) {
        const int top=floorOf(w,x,y,zRef+3,zRef-3);
        if(top==NoGround) return;
        for(const auto &p:pieces) if(p.x==x && p.y==y && p.z==top+lift) return;
        pieces.push_back({x,y,top+lift,Block(tone,BlockBuilding)});
    }
};

void purse(World &w,int copper,const APos &at,const Creature *owner,ServerUpdates &out) {
    std::set<Zone*> changed;
    const int amounts[]={copper%100,copper/100%100,copper/10000};
    const int metals[]={ItemMaterialCopper,ItemMaterialSilver,ItemMaterialGold};
    for(int i=0;i<3;++i) if(amounts[i]>0) {
        Item coin;coin.category=ItemCategoryCoin;coin.id=CoinCoin;coin.material=(unsigned char)metals[i];coin.level=(short)amounts[i];
        w.dropReservedItem(coin,at,0.f,1.f,&changed,owner);
    }
    for(auto *z:changed){z->m_modified=true;out.items.emplace_back(*z);}
}
void gift(World &w,int level,int rarity,unsigned h,const APos &at,const Creature *owner,ServerUpdates &out) {
    Item thing=(h>>3)&1?w.randomWeapon(level,rarity,owner?int(owner->m_entityData.classType):-1):w.randomArmor(level,rarity,owner?int(owner->m_entityData.classType):-1);
    std::set<Zone*> changed;
    w.dropReservedItem(thing,at,0.f,1.f,&changed,owner);
    for(auto *z:changed){z->m_modified=true;out.items.emplace_back(*z);}
}
void smoke(const APos &fire,int clock,ServerUpdates &out) {
    ServerUpdates::ParticlePacket s;s.type=ParticleGlow;s.count=2;s.size=.5f;s.spread=.7f;
    s.position=fire+APos(0,0,Fixed(2+int((clock/1000)%6)));
    s.color={.36f,.34f,.33f,.5f};s.acceleration={.2f,.1f,1.6f};out.particles.push_back(s);
}
void embers(const APos &fire,ServerUpdates &out) {
    ServerUpdates::ParticlePacket e;e.type=ParticleFire;e.count=3;e.size=.2f;e.spread=.3f;
    e.position=fire+APos(0,0,Fixed(.4f));e.acceleration={0,0,.9f};e.color={1.f,.5f,.2f,.9f};out.particles.push_back(e);
}
Region::Record *townAt(World &w,int x,int y,float margin) {
    const int rx=x/BlocksPerSceneryRecord,ry=y/BlocksPerSceneryRecord;
    for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) {
        auto *r=w.getRecord(rx+dx,ry+dy);
        if(!r || r->kind!=Region::Record::SceneryCity) continue;
        const float ex=float(x-int(r->center[0])),ey=float(y-int(r->center[1])),reach=r->radius+margin;
        if(ex*ex+ey*ey<reach*reach) return r;
    }
    return nullptr;
}
// A humanoid runtime actor (ambush::raise's way, with its own behaviour and gear).
Creature *raiseHumanoid(World &w,long long id,int race,int classType,int level,bool hostile,const APos &ground,
                        const char *name,int q0,int q1,int t,float hpScale,const Equipment *gear,Behavior *how,float despawn) {
    if(auto *old=w.creatureByID(id)) { delete how;return old; }
    Spawn s;s.race=race;s.level=level;s.hostilityType=hostile?HostilityEnemy:HostilityFriendlyNpc;s.classType=(unsigned char)classType;
    fillAppearance(s.race,s.appearance,nullptr);w.equip(&s,false);
    auto *c=new Creature(id);c->reset();
    auto &d=c->m_entityData;
    d.race=s.race;d.classType=(unsigned char)classType;d.specialization=0;d.appearance=s.appearance;
    d.equipment=gear?*gear:s.equipment;d.multipliers=s.multipliers;d.multipliers.hp*=hpScale;
    d.level=level;d.hostilityType=(unsigned char)s.hostilityType;d.rarity=0;
    d.questZone={q0,q1,t};
    d.position=ground;d.position[2]+=Fixed(d.appearance.size[2]*.5f+.05f);d.origin=d.position;
    d.spawnSlot={int(ground[0])/256,int(ground[1])/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
    strncpy_s(d.name,name,_TRUNCATE);
    d.hp=c->maxHP();
    c->m_despawnDistance=despawn;
    c->m_behavior=how;
    w.m_creatures[id]=c;
    return c;
}
void stride(Creature *c,World *w,int ms,ServerUpdates *out,const APos &to,bool run) {
    auto &e=c->m_entityData;
    if(e.currentAbility==AbilitySit) e.currentAbility=AbilityNone;
    e.binaryToggles.fastMovement=run;
    WalkPathBehavior walk(1.f);walk.m_timer=0;walk.m_path.push_back(to);walk.Update(c,w,ms,out);
}
void halt(Creature *c,bool sit) {
    auto &e=c->m_entityData;
    c->clearPath();e.acceleration={0,0,0};e.binaryToggles.fastMovement=false;
    e.currentAbility=sit?AbilitySit:(e.currentAbility==AbilitySit?AbilityNone:e.currentAbility);
}
void faceTo(Creature *c,const APos &at) {
    const AVec d(at-c->m_entityData.position);
    if(d[0]*d[0]+d[1]*d[1]>.04f) c->m_entityData.rotation[2]=facing(d[0],d[1]);
}
Creature *nearestTraveler(World &w,const APos &at,float reach) {
    Creature *best=nullptr;float nearest=reach*reach;
    for(auto id:w.m_fieldTravelers) {
        auto *p=w.creatureByID(id);
        if(!p || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer) continue;
        const float d=AVec(p->m_entityData.position-at).squaredLength();
        if(d<nearest){nearest=d;best=p;}
    }
    return best;
}
bool hostileNear(World &w,const APos &at,float reach) {
    for(const auto &entry:w.m_creatures) {
        const auto *f=entry.second;
        if(f && f->m_entityData.hostilityType==HostilityEnemy && f->m_entityData.hp>0 &&
           AVec(f->m_entityData.position-at).squaredLength()<reach*reach) return true;
    }
    return false;
}

// ---- Records ------------------------------------------------------------------------------
struct Safety { int magic=0x53414631,day=-1,kills=0,until=-1; };
struct Carcass { int x=0,y=0,z=0,day=-1000,race=0,length=10,turn=0,spare=0; }; // length: body width in tenths
struct CarcassBook { int magic=0x43524331,count=0;Carcass entry[12]; };
struct WreckMark { int x=0,y=0,z=0,day=-1000;float hx=0,hy=1;int side=1;unsigned seed=0; };
struct WreckBook { int magic=0x57524b31,count=0;WreckMark entry[8]; };
struct OldCompany {
    int magic=0x52434f31,generation=0,met=0,rescued=0,bested=0,won=0,lastDay=-100;
    int fallen=0,rested=0,fallX=0,fallY=0,fallZ=0,fallDay=-100,brokenDay=-100;
    int bitter=-1,bitterGen=0,bitterDay=-100,bitterUsed=0;
};
struct FallenPlace { int x=0,y=0,z=0,day=-100; };
struct Company : OldCompany {
    FallenPlace places[4];int hollowNight=-100;
};
struct Wander {
    int magic=0x574e4431,started=0;
    int townX=0,townY=0,townSeed=0,prevSeed=0,toX=0,toY=0,toSeed=0;
    int legDay=-1,legTime=0,length=0,stayUntil=0,legSerial=0;
    int met=0,lastMetDay=-100,lastMetSeed=0,rescuedDay=-100,gifted=0,robbedDay=-100,besetSerial=-1;
    int campCount=0;int camp[4][4]={};
};
struct Knot { float x,y,z,mile; };

// ---- Runtime --------------------------------------------------------------------------------
struct Story {
    unsigned seed=0;WreckMark mark;std::vector<Piece> wreck,trail;int level=1;
    bool camp=false;int fx=0,fy=0,fz=0;long long campFirst=0;int campRaised=0,campKilled=0,campResend=0;
    bool campUp=false,campLaid=false,campCleared=false;long long campOwner=0;
    long long survivor=0;int escortMs=0,ambushAt=0;bool escortAmbush=false,ambushed=false;
    int ageMs=0,awayMs=0,resendMs=0,doneMs=0;bool over=false,cleaned=false;
};
struct Outing {
    int company=0;unsigned cs=0;int size=2,generation=0,level=1;long long first=0;int raised=0;
    bool race=false;APos goal;int siteCode=0;long long boss=0;
    int state=Racing;int memberState[4]={-1,-1,-1,-1};int speaker=0;
    bool fought=false,resolved=false,over=false,metBefore=false,rescuedBefore=false;
    int quietMs=0,ageMs=0,holdMs=0,farMs=0,walkMs=0;
    int down=0,lost=0,gone=0;APos last[4];int lastFloor[4]={};
    long long recruitPlayer=0;int recruitMember=-1;
    traveler::Seal recruitSeal{};
    std::map<traveler::Seal,float> aid;
};
struct WanderLive {
    long long id=0;int mode=InTown;APos target;bool present=false,run=false;APos fire;bool hasFire=false;
    int laneSerial=-1;std::vector<Knot> lane;float walkMile=0;
    int spotTown=0;APos spot;bool hasSpot=false;
    int greetAux=0;
    std::set<long long> beaten;
    std::map<long long,int> helpers;
    long long rescuedBy=0;
    long long bandit[3]={0,0,0};int bandits=0,besetMs=0,modeMs=0;bool hit=false;
};
struct Walker { int storyMs=StoryGap-20*60000,companyMs=CompanyGap-25*60000,roadMs=0,sessionMs=0; };
}
struct Memory {
    unsigned serial=0,clock=0;
    std::map<long long,Safety> safe;
    CarcassBook carcass;bool carcassLoaded=false;
    WreckBook wrecks;bool wrecksLoaded=false;
    Company company[Companies];bool companyLoaded[Companies]={};
    Wander wander[Wanderers];bool wanderLoaded[Wanderers]={};
    WanderLive live[Wanderers];
    std::vector<Story> stories;std::vector<Outing> outings;std::map<long long,Walker> walkers;

};
namespace {
Memory &memory(World &w) {
    auto &book=ambush::roads(w).stories;
    if(!book)book=std::make_shared<Memory>();
    return *book;
}
unsigned nextSerial(World &w){return ++memory(w).serial;}
template<class T> bool readRecord(World &w,const std::string &key,T &value) {
    BytesIO data;bool found=false;
    if(!w.m_database.isOpen() || !w.m_database.readOptional(key,data,found) || !found || data.size()!=int(sizeof(T))) return false;
    T read;data.read(&read,sizeof(read));
    if(read.magic!=T().magic) return false;
    value=read;return true;
}
template<class T> void writeRecord(World &w,const std::string &key,const T &value) {
    if(w.m_database.isOpen()) w.m_database.write(key,reinterpret_cast<const char*>(&value),sizeof(value));
}
std::string indexedKey(const char *what,int i){char t[64];std::snprintf(t,sizeof(t),"nova/roadstories/v1/%s/%d",what,i);return t;}

// ---- Safer roads ----------------------------------------------------------------------------
long long cellOf(int x,int y){return (static_cast<long long>(x/512)<<32)|unsigned(y/512);}
std::string safetyKey(long long cell) {
    char t[64];std::snprintf(t,sizeof(t),"nova/roadstories/v1/safe/%d_%d",int(cell>>32),int(cell&0xffffffff));return t;
}
Safety &safety(World &w,int x,int y) {
    auto &m=memory(w).safe;
    if(m.size()>256) m.clear();
    const long long cell=cellOf(x,y);
    auto it=m.find(cell);
    if(it!=m.end()) return it->second;
    Safety s;readRecord(w,safetyKey(cell),s);
    return m[cell]=s;
}
// The dead lay within three blocks of an open road (outside towns).
bool besideRoad(World &w,const Creature &c) {
    const auto &p=c.m_entityData.position;
    const int x=int(p[0]),y=int(p[1]),feet=ambush::feetOf(c);
    for(int dx=-3;dx<=3;++dx) for(int dy=-3;dy<=3;++dy) for(int z=feet;z>=feet-3;--z) {
        const int t=w.getBlock(x+dx,y+dy,z,nullptr).blockType();
        if(t==BlockRoad) return !ambush::inTown(w,x,y);
        if(t!=BlockAir) break;
    }
    return false;
}

// ---- Carcasses ------------------------------------------------------------------------------
// A felled boss or big beast in the open stays where it fell for a week (WildStories' small hunt
// kills stay minutes; these are the big ones, and they outlast the session).
CarcassBook &carcasses(World &w) {
    auto &m=memory(w);
    if(!m.carcassLoaded){m.carcassLoaded=true;readRecord(w,"nova/roadstories/v1/carcasses",m.carcass);}
    return m.carcass;
}
bool fleshy(int race) {
    return race!=RaceGolem && race!=RaceEmberGolem && race!=RaceSnowGolem && race!=RaceLich && race!=RaceSkeleton &&
           race!=RaceRockling && race!=RaceSpectrino && race!=RaceVase && race!=RaceDummy;
}
void rememberCarcass(World &w,Creature &c) {
    // Patch 713 (the player: dead enemies are "just supposed to fizzle into all of their individual voxels"): a big
    // enemy killed in the wild no longer leaves a carcass that lies for a week (tendCarcasses clears the old ones).
    if(true) return;
    auto &e=c.m_entityData;
    if(e.hostilityType!=HostilityEnemy || !fleshy(e.race) || (e.appearance.appearanceFlags&(1<<AppearanceFlagSummoned))) return;
    const bool big=c.isBoss() || (e.appearance.size[2]>=2.2f && e.appearance.size[0]>=1.5f);
    if(!big) return;
    const int x=int(e.position[0]),y=int(e.position[1]),feet=ambush::feetOf(c);
    const int top=ambush::groundTop(w,x,y,feet+1,feet-4);
    if(top==NoGround || ambush::inTown(w,x,y)) return;
    auto &book=carcasses(w);
    for(int i=0;i<book.count;++i) if(std::abs(book.entry[i].x-x)<6 && std::abs(book.entry[i].y-y)<6 && book.entry[i].day==w.m_day) return;
    Carcass k;k.x=x;k.y=y;k.z=top;k.day=w.m_day;k.race=e.race;k.turn=int(e.rotation[2]);
    k.length=std::clamp(int(std::lround(e.appearance.size[0]*10.f)),5,39); // the body's width in tenths (Remains' size)
    int slot=book.count;
    if(book.count==12) { slot=0;for(int i=1;i<12;++i) if(book.entry[i].day<book.entry[slot].day) slot=i; }
    else ++book.count;
    book.entry[slot]=k;
    writeRecord(w,"nova/roadstories/v1/carcasses",book);
}
// The body is drawn by each client from its own race's model (WildStories' Remains packet and
// legends::drawRemains): on its side, then the ribs bared, then bones and the skull. A packet is
// sent every five seconds while a traveler is within 150 blocks (the client forgets one after nine).
// Its age runs over the week: the hide goes by the third day, the bones lie white from the sixth.
void tendCarcasses(World &w,const std::list<Creature *> &players,bool send,ServerUpdates &out) {
    auto &book=carcasses(w);
    bool changed=false;
    // Patch 713: no carcasses lie in the wild any more; those a world saved before are forgotten here.
    if(book.count>0){book.count=0;writeRecord(w,"nova/roadstories/v1/carcasses",book);}
    (void)players;(void)send;(void)out;
    for(int i=0;i<book.count;) {
        const Carcass k=book.entry[i];
        const float age=(float(w.m_day-k.day)+float(w.m_time)/float(24*Hour))/7.f;
        if(age<0.f || age>=1.f) { book.entry[i]=book.entry[--book.count];changed=true;continue; }
        ++i;
        if(!send) continue;
        const APos at(Fixed(k.x)+.5f,Fixed(k.y)+.5f,Fixed(k.z+1));
        float d2;ambush::nearestPlayer(w,players,at,d2);
        if(d2>150.f*150.f) continue;
        ServerUpdates::ParticlePacket body;
        body.type=wildstories::Remains;body.count=1;body.spread=0;body.size=float(k.length)*.1f;body.position=at;
        body.acceleration={float(k.turn),float(k.race),age};body.color={1.f,1.f,1.f,1.f};
        out.particles.push_back(body);
    }
    if(changed) writeRecord(w,"nova/roadstories/v1/carcasses",book);
}

// ---- Wagon wrecks ----------------------------------------------------------------------------
// u runs along the road, v away from it (the wreck's side); the bed lies on its side 5..8
// blocks off the road's line, a wheel against its end, the shaft snapped toward the road.
std::vector<Piece> wagonPieces(World &w,const WreckMark &k,bool fresh) {
    Plan plan(w,k.z);
    const float nx=-k.hy*float(k.side),ny=k.hx*float(k.side);
    const Tone timber=fresh?Tone(112,82,54):Tone(92,74,58),dark=fresh?Tone(70,52,38):Tone(60,50,42),
               plank=fresh?Tone(128,96,62):Tone(102,86,70);
    const Tone crate(140,106,68),tarp(190,178,146),sack(196,176,120),rope(150,128,90);
    auto put=[&](float u,float v,int lift,const Tone &t) {
        plan.put(k.x+int(std::lround(k.hx*u+nx*v)),k.y+int(std::lround(k.hy*u+ny*v)),lift,t);
    };
    for(int u=0;u<5;++u) {
        put(float(u),1,1,(u%2)?plank:timber);put(float(u),2,1,timber);
        put(float(u),3,1,dark);put(float(u),3,2,u==2?dark:plank);
    }
    put(5,2,1,dark);put(5,2,2,dark);put(5,3,1,dark);
    put(-1,1,1,timber);put(-2,1,1,timber);put(-3,0,1,timber);
    if(!fresh) { put(-1,4,1,dark);return plan.pieces; }
    // Fresh: the other wheel in the grass, the torn cover, spilled crates and a split sack.
    put(-1,5,1,dark);put(0,5,1,dark);
    put(1,2,2,tarp);put(2,2,2,tarp);put(3,2,2,tarp);put(2,1,2,tarp);
    put(2,0,1,crate);put(6,4,1,crate);put(6,4,2,crate);put(7,1,1,sack);put(4,5,1,rope);
    return plan.pieces;
}
WreckBook &wrecks(World &w) {
    auto &m=memory(w);
    if(!m.wrecksLoaded){m.wrecksLoaded=true;readRecord(w,"nova/roadstories/v1/wrecks",m.wrecks);}
    return m.wrecks;
}
void rememberWreck(World &w,const WreckMark &k) {
    auto &book=wrecks(w);
    int slot=book.count;
    if(book.count==8) { slot=0;for(int i=1;i<8;++i) if(book.entry[i].day<book.entry[slot].day) slot=i; }
    else ++book.count;
    book.entry[slot]=k;
    writeRecord(w,"nova/roadstories/v1/wrecks",book);
}
// Old wrecks stay at the verge six days, the cargo long gone.
void tendWrecks(World &w,const std::list<Creature *> &players,bool resend,ServerUpdates &out) {
    auto &book=wrecks(w);auto &m=memory(w);
    bool changed=false;
    for(int i=0;i<book.count;) {
        const WreckMark k=book.entry[i];
        bool live=false;
        for(const auto &s:m.stories) if(!s.cleaned && s.mark.x==k.x && s.mark.y==k.y) live=true;
        float d2;ambush::nearestPlayer(w,players,standOn(k.x,k.y,k.z),d2);
        const bool inReach=d2<170.f*170.f;
        const int age=w.m_day-k.day;
        if(age>=6 || age<0) {
            if(inReach || age>=12 || age<0) {
                if(inReach && !live) clearPieces(w,wagonPieces(w,k,false),out);
                book.entry[i]=book.entry[--book.count];changed=true;continue;
            }
            ++i;continue;
        }
        if(inReach && !live) layPieces(w,wagonPieces(w,k,false),resend,out);
        ++i;
    }
    if(changed) writeRecord(w,"nova/roadstories/v1/wrecks",book);
}

// ---- Lost caravans -----------------------------------------------------------------------------
// The drover by the wreck: hurt, sitting. A traveler who stays beside them a few seconds is
// followed to the nearest walls (any town), where the drover pays what they can.
class SurvivorWay final : public Behavior {
public:
    Behavior *clone() override { return new SurvivorWay(*this); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        auto &e=c->m_entityData;
        if(w->m_client || !out || e.hp<=0) return false;
        c->m_aggro.clear();c->m_opponentId=0;
        if((clock+=ms)<350) return true;
        const int dt=clock;clock=0;
        int t=e.questZone[2];
        const int st=stateOf(t);
        if(e.hp<c->maxHP()*.8f) e.hp=(std::min)(c->maxHP()*.8f,e.hp+c->maxHP()*.0015f*float(dt)/350.f);
        auto *lead=leader?w->creatureByID(leader):nullptr;
        if(st==Waiting || st==Stayed) {
            halt(c,true);
            auto *p=nearestTraveler(*w,e.position,4.5f);
            if(p)faceTo(c,p->m_entityData.position);
            if(st==Stayed)c->m_despawnDistance=40.f;
            return true;
        }
        if(st==Following || st==Sheltering) {
            if(!lead || lead->m_entityData.hp<=0) {
                leader=0;farMs=0;e.questZone[2]=restate(t,Stayed);halt(c,true);return true;
            }
            const auto &q=lead->m_entityData.position;
            if(flat2(q,e.position)<=16.f*16.f && ambush::inTown(*w,int(e.position[0]),int(e.position[1]))) {
                e.questZone[2]=restate(t,Arrived);halt(c,false);faceTo(c,q);
                const int copper=40+e.level*25+((auxOf(t)&0x20)?e.level*30:0);
                purse(*w,copper,e.position,lead,*out);
                return true;
            }
            const float d=std::sqrt(flat2(q,e.position));
            if(d>60.f){ if((farMs+=dt)>45000){leader=0;farMs=0;e.questZone[2]=restate(t,Stayed);halt(c,true);return true;} } else farMs=0;
            const bool threat=hostileNear(*w,e.position,12.f);
            e.questZone[2]=restate(t,threat?Sheltering:Following);
            if(threat || d<3.2f) { halt(c,false);faceTo(c,q);return true; }
            float hx,hy;ambush::heading(*lead,hx,hy);
            APos behind=q;behind[0]-=Fixed(hx*2.4f);behind[1]-=Fixed(hy*2.4f);
            stride(c,w,dt,out,behind,d>8.f);
            return true;
        }
        if(st==Arrived) {
            halt(c,false);
            if((doneMs+=dt)>40000) c->m_despawnDistance=24.f;
            if(lead) faceTo(c,lead->m_entityData.position);
            return true;
        }
        halt(c,true);c->m_despawnDistance=40.f; // Stayed: alone at the verge until the traveler has gone
        return true;
    }
    long long leader=0;
private:
    int clock=0,farMs=0,doneMs=0;
};

bool beginStory(World &w,Creature &p,unsigned roll,ServerUpdates &out) {
    auto &m=memory(w);
    const unsigned h=wollay::landHash(roll,0x73746f72,3);
    const auto &e=p.m_entityData;
    float hx,hy;ambush::heading(p,hx,hy);
    const int feet=ambush::feetOf(p);
    APos eye=e.position;eye[2]+=Fixed(e.appearance.size[2]*.35f);
    // The road ahead, 38..62 blocks on, and a spot beside it the traveler cannot yet see.
    WreckMark k;bool found=false;bool seen=true;WreckMark fallback;bool haveFallback=false;
    const int side=(h&1u)?1:-1;
    for(int d:{48,56,40,62}) {
        int rx,ry,rz;
        const int cx=int(e.position[0])+int(std::lround(hx*float(d))),cy=int(e.position[1])+int(std::lround(hy*float(d)));
        if(!roadNear(w,cx,cy,feet-1,6,8,rx,ry,rz)) continue;
        for(int off:{5,7}) {
            const int ax=rx+int(std::lround(-hy*float(side*off))),ay=ry+int(std::lround(hx*float(side*off)));
            const int top=ambush::groundTop(w,ax,ay,rz+3,rz-3);
            if(top==NoGround || ambush::inTown(w,ax,ay) || ambush::starterDistance2(ax,ay)<1400ll*1400ll) continue;
            WreckMark c;c.x=ax;c.y=ay;c.z=top;c.day=w.m_day;c.hx=hx;c.hy=hy;c.side=side;c.seed=h;
            if(ambush::hidden(w,eye,standOn(ax,ay,top+1))) { k=c;found=true;seen=false;break; }
            if(!haveFallback){fallback=c;haveFallback=true;}
        }
        if(found) break;
    }
    if(!found && haveFallback){k=fallback;found=true;}
    if(!found) return false;
    (void)seen;
    Story s;s.seed=h;s.mark=k;
    const int P=(std::max)(1,int(e.level));
    const int region=wollay::encounterLevel(w.m_generationSeed,k.x,k.y,h>>11,w.m_compactSettlements,w.m_livingGeography);
    s.level=std::clamp(region,(std::max)(1,P-2),P+1);
    s.wreck=wagonPieces(w,k,true);
    if(s.wreck.size()<14) return false;
    layPieces(w,s.wreck,false,out);
    // The bandits' fire, 80..120 blocks off the road on the wreck's side, and what they dropped
    // on the way: a crate, a split sack, spilled grain, a spoke.
    const float nx=-hy*float(side),ny=hx*float(side);
    const float bend=(float(int((h>>3)%61))-30.f)*.0174533f;
    const float dx=nx*std::cos(bend)-ny*std::sin(bend),dy=nx*std::sin(bend)+ny*std::cos(bend);
    const float reach=80.f+float((h>>9)%40);
    const int tx=k.x+int(std::lround(dx*reach)),ty=k.y+int(std::lround(dy*reach));
    const int ttop=columnTop(w,tx,ty);
    if(ttop!=NoGround && ambush::groundTop(w,tx,ty,ttop,ttop-1)!=NoGround &&
       ambush::campSite(w,tx,ty,ttop,h^0x63616d70u,s.fx,s.fy,s.fz)) {
        s.camp=true;
        const float fdx=float(s.fx-k.x),fdy=float(s.fy-k.y),len=std::sqrt(fdx*fdx+fdy*fdy);
        const Tone goods[]={Tone(140,106,68),Tone(196,176,120),Tone(214,190,122),Tone(70,52,38)};
        int prev=k.z;
        for(float t=7.f;t<len-13.f;t+=7.f+float((wollay::landHash(h,int(t),0x74726c)>>4)%3)) {
            const int x=k.x+int(std::lround(fdx/len*t)),y=k.y+int(std::lround(fdy/len*t));
            const int top=floorOf(w,x,y,prev+5,prev-6);
            if(top==NoGround || ambush::inTown(w,x,y)) continue;
            prev=top;
            const unsigned g=wollay::landHash(h,int(t),0x676473);
            s.trail.push_back({x,y,top+1,Block(goods[g%4],BlockBuilding)});
        }
        layPieces(w,s.trail,false,out);
    }
    // Three times in five a drover lived through it.
    if(h%5u<3u) {
        const float u=2.f,v=-1.5f;
        const int sx=k.x+int(std::lround(hx*u+nx*v)),sy=k.y+int(std::lround(hy*u+ny*v));
        const int top=floorOf(w,sx,sy,k.z+3,k.z-3);
        if(top!=NoGround) {
            int townSeed=0;float best=3200.f*3200.f;
            const int rx=k.x/BlocksPerSceneryRecord,ry=k.y/BlocksPerSceneryRecord;
            for(int ix=rx-2;ix<=rx+2;++ix) for(int iy=ry-2;iy<=ry+2;++iy) {
                auto *r=w.getRecord(ix,iy);
                if(!r || r->kind!=Region::Record::SceneryCity) continue;
                const float ex=float(int(r->center[0])-k.x),ey=float(int(r->center[1])-k.y);
                if(ex*ex+ey*ey<best){best=ex*ex+ey*ey;townSeed=r->seed;}
            }
            int sector=0;
            if(s.camp) sector=legends::bearing(s.fx-k.x,k.y-s.fy);
            const int aux=(sector&7)|(townSeed?8:0)|(s.camp?0x10:0);
            static const char *const callings[]={"Drover","Wagoner","Caravan Hand","Muleteer"};
            Spawn dress;dress.race=(h>>11)&1?RaceHumanFemale:RaceHumanMale;
            Equipment plain;
            plain.chest.category=ItemCategoryChest;plain.chest.material=ItemMaterialClothing;plain.chest.level=(short)s.level;
            const long long id=makeId(StoryId,nextSerial(w),0);
            auto *c=raiseHumanoid(w,id,dress.race,ClassNone,s.level,false,standOn(sx,sy,top),callings[(h>>13)%4],
                                  int(h&0x7fffffff),townSeed,tag(Survivor,Waiting,true,aux),2.f,&plain,droverWay(),110.f);
            if(c) {
                auto &d=c->m_entityData;
                d.hp=c->maxHP()*.4f;d.currentAbility=AbilitySit;
                d.rotation[2]=facing(float(k.x)-float(sx),float(k.y)-float(sy));
                s.survivor=id;
                s.escortAmbush=(h>>17)%3u==0u;s.ambushAt=60000+int((h>>19)%90)*1000;
            }
        }
    }
    rememberWreck(w,k);
    m.stories.push_back(std::move(s));
    return true;
}
void endStory(World &w,Story &s) {
    s.over=true;
    for(int i=0;i<s.campRaised;++i) if(auto *c=w.creatureByID(s.campFirst+i)) if(c->m_entityData.hp>0) c->m_despawnDistance=1.f;
    if(auto *c=s.survivor?w.creatureByID(s.survivor):nullptr) {
        const int st=stateOf(c->m_entityData.questZone[2]);
        if(st==Waiting || st==Stayed) c->m_despawnDistance=30.f;
    }
}
void tendStories(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    auto &m=memory(w);
    for(auto &s:m.stories) {
        s.ageMs=(std::min)(s.ageMs+500,3600500);
        const APos at=standOn(s.mark.x,s.mark.y,s.mark.z);
        float d2;ambush::nearestPlayer(w,players,at,d2);
        if(s.over) {
            // The scene goes once nobody is close enough to watch it go; the cold wreck stays (tendWrecks).
            s.doneMs+=500;
            if(!s.cleaned && (d2>48.f*48.f || s.doneMs>180000)) {
                clearPieces(w,s.wreck,out);clearPieces(w,s.trail,out);
                if(s.camp && s.campLaid) ambush::unlayCamp(w,s.fx,s.fy,s.fz,s.seed^0x63616d70u,out);
                s.cleaned=true;
            }
            continue;
        }
        if(d2<260.f*260.f)s.awayMs=0;else s.awayMs=(std::min)(s.awayMs+500,150500);
        if(d2<260.f*260.f && (s.resendMs+=500)>=10000) { s.resendMs=0;layPieces(w,s.wreck,true,out);layPieces(w,s.trail,true,out); }
        if(s.camp) {
            const APos fire=standOn(s.fx,s.fy,s.fz);
            float f2;Creature *inReach=ambush::nearestPlayer(w,players,fire,f2);
            if(f2<230.f*230.f) {
                if(s.campResend==0) { ambush::layCamp(w,s.fx,s.fy,s.fz,s.seed^0x63616d70u,out,s.campLaid);s.campLaid=true; }
                s.campResend=(s.campResend+500)%20000;
                // Their smoke over the trees, until the fire goes cold.
                if(!s.campCleared && (w.m_clock/500)%2==0) { smoke(fire,w.m_clock,out);if(f2<60.f*60.f) embers(fire,out); }
            }
            if(!s.campUp && inReach && f2<90.f*90.f) {
                const int P=(std::max)(1,int(inReach->m_entityData.level));
                s.campFirst=makeId(CampId,nextSerial(w),0);
                s.campRaised=ambush::raiseCampBand(w,s.fx,s.fy,s.fz,std::clamp(s.level,(std::max)(1,P-2),P+1),P<=4?2:P<=9?3:4,s.seed^unsigned(w.m_day),s.campFirst);
                s.campUp=true;
            }
            if(s.campUp && !s.campCleared && s.campRaised>0 && s.campKilled>=s.campRaised) {
                // The caravan's strongbox, by the cold fire.
                s.campCleared=true;
                auto *owner=s.campOwner?w.creatureByID(s.campOwner):nullptr;
                const APos box=standOn(s.fx+1,s.fy,s.fz);
                purse(w,60+s.level*40,box,owner,out);
                gift(w,s.level,(s.seed>>21)%3u==0u?2:1,s.seed>>5,box,owner,out);
                roadstory::roadCleared(w,s.mark.x,s.mark.y);
                if(auto *c=s.survivor?w.creatureByID(s.survivor):nullptr) c->m_entityData.questZone[2]|=0x20;
            }
        }
        bool walking=false;
        if(auto *c=s.survivor?w.creatureByID(s.survivor):nullptr) {
            const int st=stateOf(c->m_entityData.questZone[2]);
            if((st==Following || st==Sheltering) && c->m_entityData.hp>0) {
                const auto *way=dynamic_cast<const SurvivorWay *>(c->m_behavior);
                auto *lead=way && way->leader?w.creatureByID(way->leader):nullptr;
                walking=lead && lead->m_entityData.hp>0;
                if(walking)s.escortMs+=500;
                // On one escort in three the band comes back for the drover on the road.
                if(s.escortAmbush && !s.ambushed && s.escortMs>s.ambushAt && lead && lead->m_entityData.hp>0 &&
                   ambush::onOpenRoad(w,*lead) && !roadstory::safeRoad(w,int(lead->m_entityData.position[0]),int(lead->m_entityData.position[1]))) {
                    bool hunted=false;
                    for(const auto &b:ambush::roads(w).bands) if(!b.over && b.target==lead->m_id) hunted=true;
                    if(!hunted) ambush::begin(w,*lead,wollay::landHash(s.seed,w.m_day,0x65736372),out);
                    s.ambushed=true;
                }
            }
        }
        if(!walking && (s.awayMs>150000 || s.ageMs>3600000))endStory(w,s);
    }
    for(size_t i=0;i<m.stories.size();) {
        if(m.stories[i].over && m.stories[i].cleaned){m.stories[i]=std::move(m.stories.back());m.stories.pop_back();}
        else ++i;
    }
}

// ---- Rival companies ------------------------------------------------------------------------------
unsigned companySeed(World &w,int i){return wollay::landHash(unsigned(w.m_generationSeed)^Salt,i,0x636f6d70)|1u;}
int companySize(unsigned cs){return 2+int((cs>>8)%3u);}
struct Member { char name[16];int race=RaceHumanMale,classType=ClassWarrior;bool female=false;unsigned h=0; };
Member member(unsigned cs,int m,int generation) {
    static const char *const first[]={"Riva","Daro","Avel","Nima","Senn","Kiri","Orla","Rusk","Alva","Tern","Mila","Jem",
                                      "Una","Sila","Bram","Ives","Talia","Corm","Hob","Liss","Marek","Petra","Yorin","Fen"};
    static const char *const house[]={"Merrow","Flint","Reed","Venn","Larch","Dale","Cray","Yew","Dun","Moss","Brill","Atter",
                                      "Vine","Orr","Vale","Ashby"};
    Member r;r.h=wollay::landHash(cs+unsigned(generation)*0x9e3779b9u,m,0x6d656d62);
    std::snprintf(r.name,sizeof(r.name),"%s %s",first[r.h%24u],house[(r.h>>5)%16u]);
    r.female=((r.h>>11)&1u)!=0;
    static const int males[]={RaceHumanMale,RaceElfMale,RaceDwarfMale},females[]={RaceHumanFemale,RaceElfFemale,RaceDwarfFemale};
    r.race=(r.female?females:males)[(r.h>>9)%3u];
    static const int callings[]={ClassRanger,ClassMage,ClassRogue,ClassWarrior};
    r.classType=m==0?((r.h>>12)&1u?ClassWarrior:ClassRogue):callings[((r.h>>12)+unsigned(m))&3u];
    return r;
}
Equipment memberGear(const Member &m,int level,bool leader) {
    Equipment e;
    auto piece=[&](Item &it,int category,int material,int id) {
        it=Item();it.category=(unsigned char)category;it.material=(unsigned char)material;it.id=(unsigned char)id;
        it.level=(short)level;it.modifier=int(m.h>>3);it.rarity=(unsigned char)(leader?2:1);
    };
    const int cloth=m.classType==ClassWarrior?ItemMaterialIron:m.classType==ClassMage?ItemMaterialSilk:
                    m.classType==ClassRanger?ItemMaterialLinen:ItemMaterialCotton;
    piece(e.chest,ItemCategoryChest,cloth,0);piece(e.feet,ItemCategoryFeet,cloth,0);piece(e.hands,ItemCategoryHands,cloth,0);
    if((m.h>>14)&1u) piece(e.shoulder,ItemCategoryShoulder,cloth,0);
    const bool alt=((m.h>>15)&1u)!=0;
    if(m.classType==ClassWarrior) {
        piece(e.weaponRight,ItemCategoryWeapon,ItemMaterialIron,alt?WeaponSword:WeaponAxe);
        piece(e.weaponLeft,ItemCategoryWeapon,ItemMaterialIron,WeaponShield);
    } else if(m.classType==ClassRanger) piece(e.weaponRight,ItemCategoryWeapon,ItemMaterialWood,alt?WeaponBow:WeaponCrossbow);
    else if(m.classType==ClassMage) piece(e.weaponRight,ItemCategoryWeapon,ItemMaterialWood,alt?WeaponStaff:WeaponWand);
    else { piece(e.weaponRight,ItemCategoryWeapon,ItemMaterialIron,WeaponDagger);piece(e.weaponLeft,ItemCategoryWeapon,ItemMaterialIron,WeaponDagger); }
    return e;
}
Company &company(World &w,int i) {
    auto &m=memory(w);
    if(!m.companyLoaded[i]) {
        const auto key=indexedKey("company",i);auto &current=m.company[i];
        if(!readRecord(w,key,current)) {
            OldCompany old;
            if(readRecord(w,key,old)) {
                static_cast<OldCompany &>(current)=old;
                for(int j=0;j<4;++j)if(old.fallen&(1<<j))
                    current.places[j]={old.fallX,old.fallY,old.fallZ,old.fallDay};
            }
        }
        m.companyLoaded[i]=true;
    }
    return m.company[i];
}
void keepCompany(World &w,int i){writeRecord(w,indexedKey("company",i),memory(w).company[i]);}
int living(const Company &c,int size){int n=0;for(int i=0;i<size;++i) if(!(c.fallen&(1<<i))) ++n;return n;}
Outing *outingOf(World &w,long long first) {
    for(auto &o:memory(w).outings) if(o.first==first) return &o;
    return nullptr;
}
int memberStateOf(const Outing &o,int m,bool fighting) {
    if(o.memberState[m]>=0) return o.memberState[m];
    if(fighting && (o.state==Racing || o.state==Won || o.state==Bested || o.state==Fighting || o.state==Resting)) return Fighting;
    return o.state==Fighting?Resting:o.state;
}

// One member of a company out on the road. The company's state is the outing's; a member may
// have its own (the one who walks with a traveler, the one who was left to die).
class RivalWay final : public Behavior {
public:
    RivalWay(long long first,int member):first(first),index(member),fight(20.f) {}
    Behavior *clone() override { return new RivalWay(*this); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        auto &e=c->m_entityData;
        if(w->m_client || !out) return false;
        Outing *o=outingOf(*w,first);
        if(e.hp<=0)return false;
        if(!o) { c->m_despawnDistance=24.f;return true; }
        const bool fighting=!c->m_aggro.empty() || c->m_opponentId!=0;
        const int st=memberStateOf(*o,index,fighting);
        const int aux=(index&3)|((o->company&7)<<2)|(o->metBefore?0x20:0)|(o->rescuedBefore?0x40:0);
        const bool call=index==o->speaker || o->memberState[index]>=0;
        e.questZone[0]=int(o->cs);e.questZone[1]=o->siteCode;
        if(st==Walking || st==Parting || st==Offering || st==Thankful) {
            const long long recipient=st==Thankful || index==o->recruitMember?o->recruitPlayer:0;
            std::memcpy(&e.questZone[0],&recipient,sizeof(recipient));
        }
        e.questZone[2]=tag(Rival,st,call,aux);
        const bool armed=st!=Parting && st!=Bitter && st!=Mourning;
        if(armed && fighting && fight.Update(c,w,ms,out)) return true;
        if((clock+=ms)<350) return true;
        const int dt=clock;clock=0;
        // Armed travelers take on what comes at them on the way (CountryCircuits' LaneWalk look).
        if(armed && (seekMs+=dt)>1200) {
            seekMs=0;
            for(const auto &entry:w->m_creatures) {
                auto *foe=entry.second;
                if(!foe || foe->m_entityData.hostilityType!=HostilityEnemy || foe->m_entityData.hp<=0 ||
                   AVec(foe->m_entityData.position-e.position).squaredLength()>16.f*16.f ||
                   !w->inRange(c->sightPosition(),foe->sightPosition(),false,17.f)) continue;
                // Racing, they stop only for what is already at someone's throat; the wild's own scenes
                // (crows at a body, a herd, a skirmish) are left alone.
                if((st==Racing && foe->m_aggro.empty()) || wildstories::actor(foe->m_entityData.questZone[2])) continue;
                c->m_aggro[foe->m_id]=2.f;foe->m_aggro[c->m_id]+=1.f;break;
            }
        }
        if(st==Walking) return walk(c,*w,*o,dt,out);
        if(st==Racing) return race(c,*w,*o,dt,out);
        if(o->state==Fighting && o->boss) {
            if(auto *boss=w->creatureByID(o->boss)) if(boss->m_entityData.hp>0) {
                c->m_aggro[boss->m_id]+=1.f;boss->m_aggro[c->m_id]+=.5f;
                stride(c,w,dt,out,boss->m_entityData.position,true);return true;
            }
        }
        if(st==Parting) {
            c->m_despawnDistance=36.f;
            auto *p=nearestTraveler(*w,e.position,60.f);
            if(!p) { halt(c,false);return true; }
            AVec away(e.position-p->m_entityData.position);away[2]=0;
            if(away.squaredLength()<.01f) away=AVec(1,0,0);
            away.normalize();
            APos to=e.position;to[0]+=Fixed(away[0]*8.f);to[1]+=Fixed(away[1]*8.f);
            stride(c,w,dt,out,to,false);return true;
        }
        // Holding where they stopped: by the site's edge, round a fallen beast, at rest.
        if(!anchored){anchor=e.position;anchored=true;}
        const bool sit=st==Resting || st==Mourning || st==Bested;
        if(flat2(anchor,e.position)>3.f*3.f) { stride(c,w,dt,out,anchor,false);return true; }
        // 2.2.21: each rests and rises at a moment of their own (hashed id phase), not the party at once.
        const unsigned restPhase=wollay::landHash(unsigned(c->m_id)^unsigned(c->m_id>>32),index,0x72657374)%20000u;
        halt(c,sit && ((unsigned(w->getClock())+restPhase)/20000u+unsigned(index))%3u!=0u);
        if(auto *p=nearestTraveler(*w,e.position,10.f)) faceTo(c,p->m_entityData.position);
        return true;
    }
private:
    bool race(Creature *c,World &w,Outing &o,int dt,ServerUpdates *out) {
        auto &e=c->m_entityData;
        AVec to(o.goal-e.position);to[2]=0;
        const float dist=std::sqrt(to[0]*to[0]+to[1]*to[1]);
        if(dist<3.f) { halt(c,false);return true; }
        to=to*(1.f/dist);
        // The member's place in the company's file: the others a few strides to each side.
        const float lane=float(index-1)*1.8f;
        const float step=(std::min)(12.f,dist);
        const int x=int(e.position[0])+int(std::lround(to[0]*step-to[1]*lane)),y=int(e.position[1])+int(std::lround(to[1]*step+to[0]*lane));
        const int feet=ambush::feetOf(*c);
        int top=ambush::groundTop(w,x,y,feet+6,feet-8);
        if(top==NoGround) top=floorOf(w,x,y,feet+6,feet-8);
        APos spot=top==NoGround?APos(Fixed(x)+.5f,Fixed(y)+.5f,e.position[2]):standOn(x,y,top);
        if(dist<progress-.6f || progress<0.f){progress=dist;stuckMs=0;} else stuckMs+=dt;
        if(stuckMs>3500 && top!=NoGround) {
            stuckMs=0;
            if(WalkPathBehavior::unseen(&w,e.position,28.f) && WalkPathBehavior::unseen(&w,spot,28.f)) {
                // Out of sight they know a way through; in sight, they scramble over.
                e.position=spot;e.position[2]+=Fixed(e.appearance.size[2]*.5f+.05f);e.velocity={0,0,0};progress=dist-step;
                return true;
            }
            e.velocity=AVec(to[0]*4.f,to[1]*4.f,9.f);
        }
        stride(c,&w,dt,out,spot,true);
        return true;
    }
    // Walks with the traveler who stood with the company, takes on what comes for them, and
    // parts at the first town or after a while.
    bool walk(Creature *c,World &w,Outing &o,int dt,ServerUpdates *out) {
        auto &e=c->m_entityData;
        o.walkMs+=dt;
        auto *p=o.recruitPlayer?w.creatureByID(o.recruitPlayer):nullptr;
        if(!p || p->m_entityData.hp<=0 || p->m_legacySeal!=o.recruitSeal || o.walkMs>10*60000 ||
           (o.walkMs>60000 && ambush::inTown(w,int(p->m_entityData.position[0]),int(p->m_entityData.position[1])))) {
            o.memberState[index]=Parting;return true;
        }
        const auto &q=p->m_entityData.position;
        if((lookMs+=dt)>1000) {
            lookMs=0;
            for(const auto &entry:w.m_creatures) {
                auto *foe=entry.second;
                if(!foe || foe->m_entityData.hostilityType!=HostilityEnemy || foe->m_entityData.hp<=0 || !foe->m_aggro.count(p->m_id) ||
                   AVec(foe->m_entityData.position-q).squaredLength()>14.f*14.f ||
                   !w.interactionLine(c->sightPosition(),foe->sightPosition(),17.f)) continue;
                c->m_aggro[foe->m_id]=2.f;foe->m_aggro[c->m_id]+=1.f;break;
            }
        }
        const float d=std::sqrt(flat2(q,e.position));
        if(d>150.f){ if((farMs+=dt)>30000){o.memberState[index]=Parting;return true;} } else farMs=0;
        if(d<3.5f){halt(c,false);faceTo(c,q);return true;}
        float hx,hy;ambush::heading(*p,hx,hy);
        APos behind=q;behind[0]-=Fixed(hx*2.f-hy*1.6f);behind[1]-=Fixed(hy*2.f+hx*1.6f);
        if(d>40.f && WalkPathBehavior::unseen(&w,e.position,26.f)) {
            const int top=floorOf(w,int(behind[0]),int(behind[1]),int(q[2])+3,int(q[2])-6);
            if(top!=NoGround && openAbove(w,int(behind[0]),int(behind[1]),top)){e.position=standOn(int(behind[0]),int(behind[1]),top);e.position[2]+=Fixed(e.appearance.size[2]*.5f+.05f);e.velocity={0,0,0};}
            return true;
        }
        stride(c,&w,dt,out,behind,d>7.f);
        return true;
    }
    long long first;int index;CombatBehavior fight;
    int clock=0,stuckMs=0,lookMs=0,seekMs=0,farMs=0;float progress=-1.f;bool anchored=false;APos anchor{};
};

bool saveCompany(World &w,int ci,const Company &next) {
    if(!w.m_database.write(indexedKey("company",ci),reinterpret_cast<const char*>(&next),sizeof(next)))return false;
    company(w,ci)=next;return true;
}
bool rememberFall(World &w,const Outing &o,int mi) {
    Company c=company(w,o.company);
    if(c.generation!=o.generation)return false;
    if(c.fallen&(1<<mi))return true;
    c.fallen|=1<<mi;
    c.fallX=int(o.last[mi][0]);c.fallY=int(o.last[mi][1]);c.fallZ=o.lastFloor[mi];c.fallDay=w.m_day;
    c.places[mi]={c.fallX,c.fallY,c.fallZ,c.fallDay};
    if(living(c,o.size)<2 && c.brokenDay<0) c.brokenDay=w.m_day;
    return saveCompany(w,o.company,c);
}
void noteFall(World &w,Outing &o,int mi,Creature &dead) {
    o.down|=1<<mi;o.last[mi]=dead.m_entityData.position;o.lastFloor[mi]=ambush::feetOf(dead)-1;
    rememberFall(w,o,mi);
}
void leaveLastWeapon(World &w,Outing &o,int mi,ServerUpdates &out) {
    if(o.lost==o.raised && !living(company(w,o.company),o.size)) {
        const Member mem=member(o.cs,mi,o.generation);
        Item arm=memberGear(mem,o.level,mi==0).weaponRight;arm.rarity=1;
        std::set<Zone*> changed;
        w.dropReservedItem(arm,o.last[mi],0.f,1.f,&changed,nullptr);
        for(auto *z:changed){z->m_modified=true;out.items.emplace_back(*z);}
    }
}
Creature *rescuer(const Outing &o,const std::list<Creature *> &players,const APos &at) {
    Creature *best=nullptr;float most=0;
    for(auto *p:players) {
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0 ||
           AVec(p->m_entityData.position-at).squaredLength()>48.f*48.f)continue;
        const auto found=o.aid.find(p->m_legacySeal);
        if(found!=o.aid.end() && (!best || found->second>most ||
           (found->second==most && p->m_legacySeal<best->m_legacySeal))) {
            best=p;most=found->second;
        }
    }
    return best;
}
void resolveOuting(World &w,Outing &o,Creature *p,ServerUpdates &out) {
    o.resolved=true;o.holdMs=0;
    std::vector<int> alive;
    for(int i=0;i<o.size;++i) if((o.raised&(1<<i)) && !(o.lost&(1<<i)) && !(o.gone&(1<<i))) alive.push_back(i);
    if(alive.empty()) return;
    auto &c=company(w,o.company);
    if(p) {
        o.recruitPlayer=p->m_id;o.recruitSeal=p->m_legacySeal;
        ++c.rescued;o.state=Thankful;o.speaker=alive[0];
        if(auto *who=w.creatureByID(o.first+alive[0]))
            gift(w,(std::max)(1,int(p->m_entityData.level)),o.rescuedBefore?2:1,o.cs^unsigned(w.m_day),who->m_entityData.position,p,out);
        if(o.lost || alive.size()<=2u) {
            const int walker=alive.size()>1u?alive[1]:alive[0];
            o.memberState[walker]=Offering;o.recruitMember=walker;o.walkMs=0;
        }
    } else {
        o.state=o.lost?Mourning:Resting;o.speaker=alive[0];
    }
    keepCompany(w,o.company);
}
void tendOutings(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    auto &m=memory(w);
    for(auto &o:m.outings) {
        if(o.over) continue;
        o.ageMs+=500;
        int alive=0;Creature *lead=nullptr;bool fighting=false;
        for(int i=0;i<o.size;++i) {
            if(!(o.raised&(1<<i)) || (o.lost&(1<<i))) continue;
            auto *c=w.creatureByID(o.first+i);
            if(c && c->m_entityData.hp<=0 && !(o.down&(1<<i)))noteFall(w,o,i,*c);
            if(o.down&(1<<i)) {
                if(rememberFall(w,o,i)) { o.lost|=1<<i;leaveLastWeapon(w,o,i,out); }
                continue;
            }
            if(!c) { o.gone|=1<<i;continue; }
            o.gone&=~(1<<i);
            ++alive;if(!lead || i==o.speaker) lead=c;
            o.last[i]=c->m_entityData.position;
            if(!c->m_aggro.empty() || c->m_opponentId) fighting=true;
        }
        if(!alive) { o.over=(o.down&~o.lost)==0;continue; }
        if((o.lost&(1<<o.speaker)) || (o.gone&(1<<o.speaker)))
            for(int i=0;i<o.size;++i) if((o.raised&(1<<i)) && !(o.lost&(1<<i)) && !(o.gone&(1<<i))){o.speaker=i;break;}
        float d2;Creature *p=ambush::nearestPlayer(w,players,lead->m_entityData.position,d2);
        if(fighting) {
            o.fought=o.fought || o.state!=Racing;o.quietMs=0; // a scuffle on the way does not end the race
        } else if(o.fought && !o.resolved && (o.quietMs+=500)>=5000)
            resolveOuting(w,o,rescuer(o,players,lead->m_entityData.position),out);
        if(o.state==Racing) {
            auto &c=company(w,o.company);
            if(flat2(lead->m_entityData.position,o.goal)<36.f*36.f) { o.state=Won;++c.won;keepCompany(w,o.company); }
            else for(auto *q:players) if(q && q->m_entityData.hp>0 && flat2(q->m_entityData.position,o.goal)<36.f*36.f) {
                o.state=Bested;++c.bested;keepCompany(w,o.company);break;
            }
            if(o.ageMs>12*60000) o.state=Parting;
        } else if(o.state!=Parting && !fighting) {
            o.holdMs+=500;
            const int hold=o.state==Won?6*60000:o.state==Thankful?45000:o.state==Fighting?20000:90000;
            if(o.holdMs>hold) {
                if(o.recruitMember>=0 && o.memberState[o.recruitMember]==Offering) {
                    o.memberState[o.recruitMember]=-1;o.recruitMember=-1;
                }
                o.state=o.state==Won && !o.fought?Resting:Parting;o.holdMs=0;
            }
        }
        bool walking=false;
        for(int i=0;i<o.size;++i) if(o.memberState[i]==Walking) walking=true;
        if(!p || d2>200.f*200.f) o.farMs+=500; else if(!walking) o.farMs=0;
        if(o.ageMs>(walking?40:25)*60000 || (!walking && o.farMs>60000)) {
            for(int i=0;i<o.size;++i) if(auto *c=w.creatureByID(o.first+i)) if(c->m_entityData.hp>0) c->m_despawnDistance=1.f;
            o.over=true;
        }
    }
    for(size_t i=0;i<m.outings.size();) {
        if(m.outings[i].over){m.outings[i]=m.outings.back();m.outings.pop_back();}
        else ++i;
    }
}
bool startOuting(World &w,Creature &p,int ci,bool race,const APos &goal,int siteCode,Creature *boss) {
    auto &m=memory(w);
    auto &c=company(w,ci);
    Outing o;o.company=ci;o.cs=companySeed(w,ci);o.size=companySize(o.cs);o.generation=c.generation;
    o.race=race;o.goal=goal;o.siteCode=siteCode;o.boss=boss?boss->m_id:0;o.state=race?Racing:Fighting;
    o.metBefore=c.met>0;o.rescuedBefore=c.rescued>0;
    const auto &e=p.m_entityData;
    const int P=(std::max)(1,int(e.level));
    const auto &at=boss?boss->m_entityData.position:e.position;
    const int region=wollay::encounterLevel(w.m_generationSeed,int(at[0]),int(at[1]),o.cs>>11,w.m_compactSettlements,w.m_livingGeography);
    o.level=boss?std::clamp(int(boss->m_entityData.level)-1,(std::max)(1,P-2),P+1):std::clamp(region,(std::max)(1,P-1),P+1);
    // Where they come from: beside the traveler a little ahead (a race), or beyond the beast.
    AVec dir(goal-e.position);dir[2]=0;
    if(dir.squaredLength()<.01f) dir=AVec(0,1,0);
    dir.normalize();
    const float side=(o.cs>>3)&1u?1.f:-1.f;
    APos base=e.position;
    if(race){base[0]+=Fixed(dir[0]*5.f-dir[1]*side*16.f);base[1]+=Fixed(dir[1]*5.f+dir[0]*side*16.f);}
    else {base=at;base[0]+=Fixed(dir[0]*11.f);base[1]+=Fixed(dir[1]*11.f);}
    const int feet=boss?ambush::feetOf(*boss):ambush::feetOf(p);
    o.first=makeId(CompanyId,nextSerial(w),0);
    const unsigned serialSalt=unsigned(o.first>>8);
    bool speakerSet=false;
    for(int i=0;i<o.size;++i) {
        if(c.fallen&(1<<i)) continue; // the dead stay dead
        const Member mem=member(o.cs,i,o.generation);
        const float along=race?-float(i)*1.6f:float(i%2)*2.f,across=race?float(i%2)*1.8f:(float(i)-1.5f)*2.6f;
        const int x=int(base[0])+int(std::lround(dir[0]*along-dir[1]*across)),y=int(base[1])+int(std::lround(dir[1]*along+dir[0]*across));
        int top=ambush::groundTop(w,x,y,feet+5,feet-6);
        if(top==NoGround) top=floorOf(w,x,y,feet+5,feet-6);
        if(top==NoGround || ambush::inTown(w,x,y)) continue;
        if(!speakerSet){o.speaker=i;speakerSet=true;}
        const Equipment gear=memberGear(mem,o.level,i==0);
        const int aux=(i&3)|((ci&7)<<2)|(o.metBefore?0x20:0)|(o.rescuedBefore?0x40:0);
        auto *a=raiseHumanoid(w,o.first+i,mem.race,mem.classType,o.level,false,standOn(x,y,top),mem.name,int(o.cs),siteCode,
                              tag(Rival,o.state,i==o.speaker,aux),boss?2.4f:1.6f,&gear,new RivalWay(o.first,i),110.f);
        if(!a) continue;
        o.raised|=1<<i;o.last[i]=a->m_entityData.position;
        a->m_entityData.rotation[2]=facing(dir[0],dir[1]);
        if(boss){a->m_aggro[boss->m_id]=2.f;boss->m_aggro[a->m_id]=1.f+.1f*float(i);}
    }
    (void)serialSalt;
    if(!o.raised) return false;
    ++c.met;c.lastDay=w.m_day;keepCompany(w,ci);
    m.outings.push_back(o);
    return true;
}
void tryCompany(World &w,Creature &p,Walker &k) {
    auto &m=memory(w);
    const auto &e=p.m_entityData;
    if(k.companyMs<CompanyGap || k.sessionMs<20*60000 || m.outings.size()>=2u || e.level<3 ||
       !ambush::roadQuietLongEnough(w,p.m_id)) return;
    const int x=int(e.position[0]),y=int(e.position[1]);
    if(ambush::starterDistance2(x,y)<1400ll*1400ll || ambush::inTown(w,x,y)) return;
    // A company free today.
    int pick=-1;
    const unsigned h0=wollay::landHash(unsigned(w.m_generationSeed)^Salt,w.m_day,int(p.m_id&0xffff));
    for(int a=0;a<Companies && pick<0;++a) {
        const int i=int((h0+unsigned(a))%unsigned(Companies));
        auto &c=company(w,i);
        const int size=companySize(companySeed(w,i));
        if(c.brokenDay>=0 && w.m_day>=c.brokenDay+20) {
            // A broken company takes on new hands after a while.
            bool stillOut=false;for(const auto &outing:m.outings)if(outing.company==i)stillOut=true;
            if(stillOut)continue;
            Company next=c;++next.generation;next.fallen=next.rested=0;next.brokenDay=-100;
            next.hollowNight=-100;for(auto &place:next.places)place=FallenPlace{};
            if(!saveCompany(w,i,next))continue;
        }
        if(living(c,size)<2 || c.lastDay==w.m_day) continue;
        bool out=false;
        for(const auto &o:m.outings) if(o.company==i) out=true;
        if(!out) pick=i;
    }
    if(pick<0) return;
    // A wild boss nobody is fighting, 50..120 blocks off in the open.
    for(const auto &entry:w.m_creatures) {
        auto *b=entry.second;
        if(!b || b->m_entityData.hostilityType!=HostilityEnemy || b->m_entityData.hp<=0 || !b->isBoss() ||
           b->m_entityData.questZone[2]!=0 || b->m_entityData.ownerId || !b->m_aggro.empty()) continue;
        const float d2=AVec(b->m_entityData.position-e.position).squaredLength();
        if(d2<50.f*50.f || d2>120.f*120.f) continue;
        const int bx=int(b->m_entityData.position[0]),by=int(b->m_entityData.position[1]),bf=ambush::feetOf(*b);
        if(ambush::groundTop(w,bx,by,bf+1,bf-3)==NoGround || ambush::inTown(w,bx,by)) continue;
        if(wollay::landHash(unsigned(b->m_id),w.m_day,0x626f7373)%3u) continue;
        if(startOuting(w,p,pick,false,b->m_entityData.position,0,b)) { k.companyMs=0;ambush::roadHappened(w,p.m_id);return; }
    }
    // A castle or ruin ahead that nobody has cleared: a race.
    AVec v(e.velocity);v[2]=0;
    const float speed=std::sqrt(v.squaredLength());
    if(speed<3.f) return;
    const int rx=x/BlocksPerSceneryRecord,ry=y/BlocksPerSceneryRecord;
    for(int ix=rx-1;ix<=rx+1;++ix) for(int iy=ry-1;iy<=ry+1;++iy) {
        auto *r=w.getRecord(ix,iy);
        if(!r || (r->kind!=Region::Record::SceneryCastle && r->kind!=Region::Record::SceneryRuins)) continue;
        if(r->mission.kind==MissionDungeon && r->mission.progress==MissionCompleted) continue;
        const float gx=float(int(r->center[0])-x),gy=float(int(r->center[1])-y),d=std::sqrt(gx*gx+gy*gy);
        if(d<150.f || d>320.f || (gx*v[0]+gy*v[1])<.6f*d*speed) continue;
        if(wollay::landHash(unsigned(r->seed),w.m_day/3,0x72616365)%3u) continue;
        const APos goal(r->center[0],r->center[1],e.position[2]);
        if(startOuting(w,p,pick,true,goal,(r->kind<<4)|(r->style&15),nullptr)) { k.companyMs=0;ambush::roadHappened(w,p.m_id);return; }
    }
}

// ---- Hollows ----------------------------------------------------------------------------------
// A fallen member walks again on some later nights inReach where they fell, a hollow of
// themselves in their own kit, until a traveler lays them to rest.
class HollowWay final : public Behavior {
public:
    HollowWay():fight(16.f) {}
    Behavior *clone() override { return new HollowWay(*this); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        auto &e=c->m_entityData;
        if(w->m_client || !out || e.hp<=0) return false;
        const int t=e.questZone[2];
        if((moteMs+=ms)>1000) {
            moteMs=0;
            ServerUpdates::ParticlePacket g;g.type=ParticleGlow;g.count=2;g.size=.2f;g.spread=e.appearance.size[0]*.5f;
            g.position=e.position+APos(0,0,Fixed(e.appearance.size[2]*.3f));g.color={.62f,.58f,.86f,.45f};g.acceleration={0,0,.5f};
            out->particles.push_back(g);
        }
        const bool night=w->m_time>=20*Hour || w->m_time<5*Hour;
        if(fight.Update(c,w,ms,out)) { e.questZone[2]=restate(t,Struck);return true; }
        if(!night) { c->m_despawnDistance=1.f;halt(c,false);return true; }
        if((clock+=ms)<350) return true;
        const int dt=clock;clock=0;
        auto *p=nearestTraveler(*w,e.position,40.f);
        if(!p) { halt(c,false);return true; }
        stride(c,w,dt,out,p->m_entityData.position,false);
        return true;
    }
private:
    CombatBehavior fight;int clock=0,moteMs=0;
};
int nearestGrave(World &w,const Company &c,int night,const std::list<Creature *> &players,Creature *&watcher) {
    float nearest=150.f*150.f;int chosen=-1;watcher=nullptr;
    for(int i=0;i<4;++i) {
        const auto &site=c.places[i];
        if(!((c.fallen&~c.rested)&(1<<i)) || site.day<0 || night-site.day<2 || night-site.day>16)continue;
        float distance;auto *p=ambush::nearestPlayer(w,players,standOn(site.x,site.y,site.z),distance);
        if(p && distance<=nearest && (chosen<0 || distance<nearest)){chosen=i;nearest=distance;watcher=p;}
    }
    return chosen;
}
void tendHollows(World &w,const std::list<Creature *> &players) {
    if(!(w.m_time>=21*Hour || w.m_time<4*Hour)) return;
    const int night=w.m_time<4*Hour?w.m_day-1:w.m_day;
    for(int ci=0;ci<Companies;++ci) {
        auto &c=company(w,ci);
        if(!(c.fallen&~c.rested) || c.hollowNight==night)continue;
        const unsigned cs=companySeed(w,ci);
        if(wollay::landHash(cs,night,0x686f6c6c)%3u)continue;
        Creature *p=nullptr;const int mi=nearestGrave(w,c,night,players,p);
        if(mi<0)continue;
        const auto &site=c.places[mi];
        const Member mem=member(cs,mi,c.generation);
        for(int a=0;a<10;++a) {
            const unsigned k=wollay::landHash(cs,night*10+a,0x73706f74);
            const float turn=float(k%360u)*.0174533f,reach=4.f+float((k>>9)%7u);
            const int x=site.x+int(std::lround(std::cos(turn)*reach)),y=site.y+int(std::lround(std::sin(turn)*reach));
            int top=ambush::groundTop(w,x,y,site.z+4,site.z-4);
            if(top==NoGround)top=floorOf(w,x,y,site.z+4,site.z-4);
            if(top==NoGround || !openAbove(w,x,y,top) || ambush::inTown(w,x,y)) continue;
            const int level=(std::max)(1,int(p->m_entityData.level));
            char name[16];std::snprintf(name,sizeof(name),"Hollow %.8s",mem.name);
            for(char *s=name;*s;++s) if(*s==' ' && s>name+6){*s=0;break;}
            const Equipment gear=memberGear(mem,level,false);
            Company next=c;next.hollowNight=night;
            if(!saveCompany(w,ci,next))break;
            raiseHumanoid(w,makeId(HollowId,nextSerial(w),mi),mem.female?RaceUndeadFemale:RaceUndeadMale,mem.classType,level,true,
                          standOn(x,y,top),name,int(cs),c.generation,tag(Hollow,Drifting,true,(mi&3)|((ci&7)<<2)),1.3f,&gear,new HollowWay(),90.f);
            break;
        }
    }
}

// ---- Wanderers ---------------------------------------------------------------------------------
// They walk the surveyed roads (roads::routeBook) by day at a traveler's pace with stops, about
// 2,400 blocks between eight in the morning and half past six, camp beside the road where night
// finds them, and stay two to four days in each town.
constexpr int WalkFrom=8*Hour,WalkTo=18*Hour+30*60000;
constexpr float DayWalk=2400.f;
unsigned wanderSeed(World &w,int i){return wollay::landHash(unsigned(w.m_generationSeed)^Salt,i,0x77616e64);}
struct Calling { const char *names[4];int races[4]; };
const Calling &callingOf(int i) {
    static const Calling list[]={
        {{"Ottilie","Marga","Hesper","Fenna"},{RaceHumanFemale,RaceHumanFemale,RaceHumanFemale,RaceHumanFemale}},
        {{"Brannoc","Odo","Tobias","Gunnar"},{RaceDwarfMale,RaceDwarfMale,RaceDwarfMale,RaceDwarfMale}},
        {{"Wren","Liesel","Corin","Ysolde"},{RaceElfFemale,RaceElfFemale,RaceElfMale,RaceElfFemale}}};
    return list[i%3];
}
Wander &wanderer(World &w,int i) {
    auto &m=memory(w);
    if(!m.wanderLoaded[i]){m.wanderLoaded[i]=true;readRecord(w,indexedKey("wanderer",i),m.wander[i]);}
    return m.wander[i];
}
void keepWanderer(World &w,int i){writeRecord(w,indexedKey("wanderer",i),memory(w).wander[i]);}
long long walkClock(int day,int time){const int span=WalkTo-WalkFrom;return static_cast<long long>(day)*span+std::clamp(time-WalkFrom,0,span);}
float walked(const Wander &r,int day,int time) {
    return float(walkClock(day,time)-walkClock(r.legDay,r.legTime))*DayWalk/float(WalkTo-WalkFrom);
}
bool nearTown(int a,int b){return std::abs(a-b)<=96;}
struct Way { int x,y,seed;float length; };
std::vector<Way> waysFrom(World &w,int x,int y) {
    std::vector<Way> ways;
    const auto owner=std::uintptr_t(static_cast<const void *>(&w));
    std::lock_guard<std::mutex> hold(roads::routeLock());
    for(const auto &entry:roads::routeBook()) {
        if(entry.first.owner!=owner) continue;
        const auto &r=entry.second;
        if(r.points.size()<3u) continue;
        const roads::Town *other=nullptr;
        if(nearTown(r.a.plan.cx,x) && nearTown(r.a.plan.cy,y)) other=&r.b;
        else if(nearTown(r.b.plan.cx,x) && nearTown(r.b.plan.cy,y)) other=&r.a;
        if(!other || (nearTown(other->plan.cx,x) && nearTown(other->plan.cy,y))) continue; // a quay road (a==b) leads to no town
        bool known=false;
        for(const auto &k:ways) if(k.x==other->plan.cx && k.y==other->plan.cy) known=true;
        if(known) continue;
        float length=0.f;
        for(size_t i=1;i<r.points.size();++i) length+=float(roads::length(r.points[i-1],r.points[i]));
        ways.push_back({other->plan.cx,other->plan.cy,other->nameSeed,length});
    }
    return ways;
}
bool laneBetween(World &w,int ax,int ay,int bx,int by,std::vector<Knot> &lane) {
    const auto owner=std::uintptr_t(static_cast<const void *>(&w));
    std::vector<roads::Point> points;
    {
        std::lock_guard<std::mutex> hold(roads::routeLock());
        for(const auto &entry:roads::routeBook()) {
            if(entry.first.owner!=owner) continue;
            const auto &r=entry.second;
            const bool forward=nearTown(r.a.plan.cx,ax) && nearTown(r.a.plan.cy,ay) && nearTown(r.b.plan.cx,bx) && nearTown(r.b.plan.cy,by);
            const bool back=nearTown(r.b.plan.cx,ax) && nearTown(r.b.plan.cy,ay) && nearTown(r.a.plan.cx,bx) && nearTown(r.a.plan.cy,by);
            if(!forward && !back) continue;
            points=r.points;
            if(back) std::reverse(points.begin(),points.end());
            break;
        }
    }
    if(points.size()<3u) return false;
    lane.clear();float mile=0.f;
    for(size_t i=0;i<points.size();++i) {
        if(i) mile+=float(roads::length(points[i-1],points[i]));
        lane.push_back({float(points[i].x),float(points[i].y),float(points[i].z),mile});
    }
    return true;
}
Knot laneAt(const std::vector<Knot> &lane,float mile,float &nx,float &ny) {
    auto end=std::lower_bound(lane.begin()+1,lane.end(),mile,[](const Knot &a,float b){return a.mile<b;});
    if(end==lane.end()) end=lane.end()-1;
    const auto &a=*(end-1),&b=*end;
    const float run=(std::max)(.01f,b.mile-a.mile),f=std::clamp((mile-a.mile)/run,0.f,1.f);
    nx=-(b.y-a.y)/run;ny=(b.x-a.x)/run;
    return {a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f,a.z+(b.z-a.z)*f,mile};
}
bool laneFoot(World &w,const std::vector<Knot> &lane,float mile,APos &out) {
    if(lane.size()<2u) return false;
    float nx,ny;const Knot k=laneAt(lane,mile,nx,ny);
    int rx,ry,rz;
    if(roadNear(w,int(k.x),int(k.y),int(k.z),3,6,rx,ry,rz)) { out=standOn(rx,ry,rz);return true; }
    const int top=ambush::groundTop(w,int(k.x),int(k.y),int(k.z)+6,int(k.z)-6);
    if(top==NoGround) return false;
    out=standOn(int(k.x),int(k.y),top);
    return true;
}
bool townSpot(World &w,int cx,int cy,unsigned h,APos &out) {
    for(int a=0;a<48;++a) {
        const unsigned k=wollay::landHash(h,a,0x73706f74);
        const float turn=float(k%360u)*.0174533f,reach=8.f+float((k>>9)%32u);
        const int x=cx+int(std::lround(std::cos(turn)*reach)),y=cy+int(std::lround(std::sin(turn)*reach));
        const int top=columnTop(w,x,y);
        if(top==NoGround || w.getBlock(x,y,top,nullptr).blockType()!=BlockRoad || !openAbove(w,x,y,top)) continue;
        out=standOn(x,y,top);
        return true;
    }
    return false;
}
// The cold fire ring a wanderer leaves (and the lit one while they sit at it): eight stones,
// the hearth, a log to sit on; a bedroll only while they sleep there. Two days on the ash pales;
// from the fourth the stones start to scatter; after six the ground forgets it.
std::vector<Piece> wanderCampPieces(World &w,const int camp[4],int age,bool lit) {
    Plan plan(w,camp[2]);
    const int x=camp[0],y=camp[1];
    const unsigned h=wollay::landHash(unsigned(camp[3]),x,y);
    const int ring[][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};
    for(int i=0;i<8;++i) {
        if(age>=4 && ((h>>i)&1u)) continue;
        const int shade=int((h>>(i*2))%12u);
        plan.put(x+ring[i][0]*2,y+ring[i][1]*2,1,Tone(static_cast<unsigned char>(110+shade),static_cast<unsigned char>(106+shade),static_cast<unsigned char>(98+shade)));
    }
    plan.put(x,y,1,lit || age<=1?Tone(40,32,28):age<=3?Tone(88,84,78):Tone(116,112,104));
    if(age<=3) plan.put(x+3,y+((h&1u)?1:-1),1,Tone(96,72,50));
    if(lit) { plan.put(x-3,y,1,Tone(150,120,84));plan.put(x-3,y+1,1,Tone(150,120,84)); }
    return plan.pieces;
}
bool besideCamp(World &w,const WanderLive &live) {
    auto *speaker=live.id?w.creatureByID(live.id):nullptr;
    if(!speaker || !live.hasFire || !live.present || live.mode!=Camping || speaker->m_entityData.hp<=0)return false;
    auto glow=live.fire;glow[2]+=Fixed(1.3f);
    return w.interactionLine(speaker->sightPosition(),glow,5.f);
}
void recordCamp(World &w,int i,Wander &r,const WanderLive &L,float mile,int night) {
    if(r.campCount>0 && r.camp[(r.campCount-1)%4][3]==night) return;
    if(L.lane.size()<2u) return;
    float nx,ny;const Knot k=laneAt(L.lane,mile,nx,ny);
    const float len=(std::max)(.01f,std::sqrt(nx*nx+ny*ny));
    for(float off:{7.f,-7.f,9.f,-9.f}) {
        const int x=int(k.x+nx/len*off),y=int(k.y+ny/len*off);
        const int top=ambush::groundTop(w,x,y,int(k.z)+4,int(k.z)-4);
        int sx,sy,sz;
        if(top==NoGround || ambush::inTown(w,x,y) || !campSeat(w,x,y,top,sx,sy,sz)) continue;
        int *slot=r.camp[r.campCount%4];
        slot[0]=x;slot[1]=y;slot[2]=top;slot[3]=night;
        ++r.campCount;keepWanderer(w,i);
        return;
    }
}
// Advances a wanderer's road: first appearance, departures, arrivals.
void advanceWanderer(World &w,int i,const std::list<Creature *> &players) {
    auto &r=wanderer(w,i);auto &m=memory(w);
    const unsigned ws=wanderSeed(w,i);
    if(!r.started) {
        for(auto *p:players) {
            if(!p || p->m_entityData.hp<=0) continue;
            auto *town=townAt(w,int(p->m_entityData.position[0]),int(p->m_entityData.position[1]),20.f);
            if(!town) continue;
            const int cx=int(town->center[0]),cy=int(town->center[1]);
            if(ambush::starterDistance2(cx,cy)<900ll*900ll || wollay::landHash(ws,town->seed,0x696e74)%3u) continue;
            bool taken=false;
            for(int j=0;j<Wanderers;++j) if(j!=i && m.wanderLoaded[j] && m.wander[j].started && m.wander[j].legDay<0 &&
                                            nearTown(m.wander[j].townX,cx) && nearTown(m.wander[j].townY,cy)) taken=true;
            if(taken) continue;
            r.started=1;r.townX=cx;r.townY=cy;r.townSeed=town->seed;r.legDay=-1;r.stayUntil=w.m_day+1+int(ws%2u);
            keepWanderer(w,i);
            return;
        }
        return;
    }
    bool dirty=false;
    for(int guard=0;guard<6;++guard) {
        if(r.legDay<0) {
            if(w.m_day<r.stayUntil || (w.m_day==r.stayUntil && w.m_time<WalkFrom)) break;
            auto ways=waysFrom(w,r.townX,r.townY);
            if(ways.size()>1u) ways.erase(std::remove_if(ways.begin(),ways.end(),[&](const Way &k){return k.seed==r.prevSeed;}),ways.end());
            if(ways.empty()) { r.stayUntil=w.m_day+1;dirty=true;break; }
            const auto &to=ways[wollay::landHash(ws,r.legSerial,0x77617973)%unsigned(ways.size())];
            r.toX=to.x;r.toY=to.y;r.toSeed=to.seed;r.length=(std::max)(200,int(to.length));
            r.legDay=w.m_day;r.legTime=(std::max)(w.m_time,WalkFrom);
            if(r.legTime>=WalkTo){r.legDay=w.m_day+1;r.legTime=WalkFrom;}
            ++r.legSerial;dirty=true;
            continue;
        }
        if(walked(r,w.m_day,w.m_time)<float(r.length)) break;
        r.prevSeed=r.townSeed;r.townX=r.toX;r.townY=r.toY;r.townSeed=r.toSeed;r.legDay=-1;
        r.stayUntil=w.m_day+2+int(wollay::landHash(ws,r.legSerial,0x73746179)%3u);
        dirty=true;
    }
    if(dirty) keepWanderer(w,i);
}
class WandererWay final : public Behavior {
public:
    explicit WandererWay(int index):index(index) {}
    Behavior *clone() override { return new WandererWay(*this); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        auto &e=c->m_entityData;
        if(w->m_client || !out || e.hp<=0) return false;
        if(e.hp<c->maxHP()*.3f) e.hp=c->maxHP()*.3f; // beaten and robbed, never killed
        c->m_aggro.clear();c->m_opponentId=0;
        if((clock+=ms)<350) return true;
        const int dt=clock;clock=0;
        auto &L=memory(*w).live[index];
        if(L.id!=c->m_id || !L.present) { c->m_despawnDistance=12.f;halt(c,false);return true; }
        if(L.mode==Beset) {
            // Backs off from the knives, never far from the pack.
            const Creature *foe=nullptr;float best=10.f*10.f;
            for(const auto &entry:w->m_creatures) {
                const auto *f=entry.second;
                if(!f || f->m_entityData.hostilityType!=HostilityEnemy || f->m_entityData.hp<=0) continue;
                const float d=AVec(f->m_entityData.position-e.position).squaredLength();
                if(d<best){best=d;foe=f;}
            }
            if(foe && flat2(e.position,L.target)<7.f*7.f) {
                AVec away(e.position-foe->m_entityData.position);away[2]=0;
                if(away.squaredLength()>.01f) { away.normalize();APos to=e.position;to[0]+=Fixed(away[0]*3.f);to[1]+=Fixed(away[1]*3.f);stride(c,w,dt,out,to,true);return true; }
            }
            halt(c,false);if(foe) faceTo(c,foe->m_entityData.position);
            return true;
        }
        if(L.mode==OnRoad) {
            // Step by step along the road (LaneWalk's way): a step the walk gave up on counts as made.
            if(L.lane.size()>=2u) {
                const float want=wantMile;
                const float next=L.walkMile+std::clamp(want-L.walkMile,-4.f,4.f);
                APos place;
                if(laneFoot(*w,L.lane,next,place)) {
                    const bool passed=WalkPathBehavior::blocked(c,w,place);
                    if(passed || flat2(place,e.position)<=1.9f*1.9f) L.walkMile=next;
                    if(std::abs(want-L.walkMile)>.5f && !passed) { stride(c,w,dt,out,place,false);return true; }
                } else L.walkMile=next;
            }
            halt(c,false);
            if(auto *p=nearestTraveler(*w,e.position,6.f)) faceTo(c,p->m_entityData.position);
            return true;
        }
        // In town, a few steps about the square now and then, sitting a spell.
        // 2.2.21: a hashed phase and a 6.5-11.5 s beat of their own, so the party never steps off together.
        const unsigned own=wollay::landHash(unsigned(c->m_id)^unsigned(c->m_id>>32),index,0x73717561);
        const unsigned stepMs=6500u+own%5000u;
        const unsigned turn=(unsigned(w->getClock())+(own>>9))/stepMs+unsigned(index);
        APos goal=L.target;
        if(L.mode==InTown) {
            static const float round[][2]={{0.f,0.f},{1.6f,.8f},{-1.2f,1.4f},{.6f,-1.6f}};
            goal=L.spot;goal[0]+=Fixed(round[turn%4u][0]);goal[1]+=Fixed(round[turn%4u][1]);
        }
        if(flat2(goal,e.position)>1.4f*1.4f) { stride(c,w,dt,out,goal,flat2(goal,e.position)>20.f*20.f);return true; }
        if(L.mode==Camping) {
            halt(c,true);
            Creature *guest=nullptr;float nearest=6.f*6.f;
            for(auto id:w->m_fieldTravelers) {
                auto *p=w->creatureByID(id);
                if(!p || p->m_entityData.hp<=0 || p->m_entityData.currentAbility!=AbilitySit)continue;
                const float d=AVec(p->m_entityData.position-e.position).squaredLength();
                if(d<nearest && w->interactionLine(c->sightPosition(),p->sightPosition(),6.f)){nearest=d;guest=p;}
            }
            if(guest)faceTo(c,guest->m_entityData.position);else if(L.hasFire)faceTo(c,L.fire);
            return true;
        }
        halt(c,L.mode==InTown && (turn/4u)%3u==0u);
        if(auto *p=nearestTraveler(*w,e.position,6.f)) faceTo(c,p->m_entityData.position);
        return true;
    }
    float wantMile=0.f;
private:
    int index,clock=0;
};
void rescueCredit(WanderLive &live,long long bandit,const Creature *owner) {
    if(live.mode!=Beset || std::find(live.bandit,live.bandit+live.bandits,bandit)==live.bandit+live.bandits ||
       !live.beaten.insert(bandit).second)return;
    if(owner && owner->m_entityData.hostilityType==HostilityPlayer)++live.helpers[owner->m_id];
}
Creature *rescuer(World &w,const WanderLive &live,Creature &speaker) {
    if(!live.bandits || live.beaten.size()!=size_t(live.bandits))return nullptr;
    Creature *best=nullptr;int score=0;float closest=0.f;
    for(const auto &[id,count]:live.helpers) {
        auto *p=w.creatureByID(id);
        if(!p || p->m_entityData.hp<=0 || !w.interactionLine(speaker.sightPosition(),p->sightPosition(),40.f))continue;
        const float d=AVec(speaker.m_entityData.position-p->m_entityData.position).squaredLength();
        if(count>score || (count==score && d<closest)){best=p;score=count;closest=d;}
    }
    return best;
}
void tendWanderers(World &w,const std::list<Creature *> &players,bool slow,ServerUpdates &out) {
    auto &m=memory(w);
    for(int i=0;i<Wanderers;++i) {
        if(slow) advanceWanderer(w,i,players);
        auto &r=wanderer(w,i);
        if(!r.started) continue;
        auto &L=m.live[i];
        const unsigned ws=wanderSeed(w,i);
        const bool waiting=r.legDay<0 || (w.m_day==r.legDay && w.m_time<r.legTime);
        const bool walkingHours=w.m_time>=WalkFrom && w.m_time<WalkTo;
        float mile=0.f;
        if(!waiting) {
            mile=std::clamp(walked(r,w.m_day,w.m_time),0.f,float(r.length));
            if(L.laneSerial!=r.legSerial && slow) {
                if(laneBetween(w,r.townX,r.townY,r.toX,r.toY,L.lane)) L.laneSerial=r.legSerial; else L.lane.clear();
            }
        }
        // Where they should be now.
        int mode=InTown;APos want;bool present=false;
        if(waiting) {
            present=w.m_time>=WalkFrom && w.m_time<19*Hour+30*60000;
            if(L.spotTown!=r.townSeed || !L.hasSpot) {
                if(slow){L.hasSpot=townSpot(w,r.townX,r.townY,ws^unsigned(r.townSeed),L.spot);if(L.hasSpot) L.spotTown=r.townSeed;}
            }
            present=present && L.hasSpot && L.spotTown==r.townSeed;
            want=L.spot;
        } else if(L.laneSerial==r.legSerial && L.lane.size()>=2u) {
            if(walkingHours) { mode=OnRoad;present=laneFoot(w,L.lane,mile,want); }
            else {
                mode=Camping;
                const int night=w.m_time<WalkFrom?w.m_day-1:w.m_day;
                if(slow) recordCamp(w,i,r,L,mile,night);
                const int *last=r.campCount?r.camp[(r.campCount-1)%4]:nullptr;
                int sx,sy,sz;
                L.hasFire=last && last[3]==night && campSeat(w,last[0],last[1],last[2],sx,sy,sz);
                if(L.hasFire) {L.fire=standOn(last[0],last[1],last[2]);want=standOn(sx,sy,sz);present=true;}
                else present=laneFoot(w,L.lane,mile,want);
            }
        }
        auto *c=L.id?w.creatureByID(L.id):nullptr;
        if(c && c->m_entityData.hp<=0) c=nullptr;
        if(!present) { if(c) c->m_despawnDistance=12.f;L.present=false;continue; }
        float d2;Creature *p=ambush::nearestPlayer(w,players,want,d2);
        if(!c) {
            if(!p || d2>(waiting?100.f:120.f)*(waiting?100.f:120.f)) { L.present=false;continue; }
            const auto &call=callingOf(i);
            const int pick=int(ws%4u);
            Equipment kit;
            kit.chest.category=ItemCategoryChest;kit.chest.material=i==2?ItemMaterialSilk:ItemMaterialLinen;kit.chest.level=1;
            kit.feet.category=ItemCategoryFeet;kit.feet.material=ItemMaterialCotton;kit.feet.level=1;
            if(i==0){kit.shoulder.category=ItemCategoryShoulder;kit.shoulder.material=ItemMaterialCotton;kit.shoulder.level=1;}
            const int level=(std::max)(3,p?int(p->m_entityData.level):3);
            L.id=makeId(WandererId,nextSerial(w),i);
            const int ground=int(want[2])-1;
            c=raiseHumanoid(w,L.id,call.races[pick],ClassNone,level,false,standOn(int(want[0]),int(want[1]),ground),call.names[pick],
                            r.townSeed,waiting?r.townSeed:r.toSeed,tag(Wanderer,mode,true,i),4.f,&kit,new WandererWay(i),120.f);
            if(!c) { L.id=0;continue; }
            L.walkMile=mile;L.mode=mode;L.modeMs=0;L.hit=false;L.bandits=0; // a beset left unseen is over
            L.greetAux=i&3;
        }
        L.present=true;L.target=want;c->m_despawnDistance=120.f;
        if(auto *way=dynamic_cast<WandererWay *>(c->m_behavior)) way->wantMile=mile;
        // Beset: on one leg in three, a band waits on the road midway (only ever with a traveler inReach).
        L.modeMs+=500;
        if(mode==OnRoad && L.mode==OnRoad && r.besetSerial!=r.legSerial && (wollay::landHash(ws,r.legSerial,0x62657374)%3u)==0u &&
           mile>float(r.length)*.25f && mile<float(r.length)*.75f && p && d2<70.f*70.f && L.bandits==0) {
            const auto &q=c->m_entityData.position;
            APos eye=q;eye[2]+=Fixed(1.2f);
            float hx=1,hy=0;
            float nx,ny;const Knot k0=laneAt(L.lane,mile,nx,ny),k1=laneAt(L.lane,(std::min)(float(r.length),mile+4.f),nx,ny);
            hx=k1.x-k0.x;hy=k1.y-k0.y;const float hl=std::sqrt(hx*hx+hy*hy);if(hl>.01f){hx/=hl;hy/=hl;}else{hx=1;hy=0;}
            const int P=(std::max)(1,int(p->m_entityData.level));
            const int count=P>=8?3:2;
            const unsigned serial=nextSerial(w);
            for(int b=0;b<count;++b) {
                const unsigned h=wollay::landHash(ws^unsigned(r.legSerial),b,0x62616e64);
                APos spot;
                if(!ambush::cover(w,q,ambush::feetOf(*c),hx,hy,h,b,false,eye,spot)) continue;
                const long long id=makeId(BanditId,serial,b);
                auto *band=ambush::raise(w,id,ambush::Knife,(std::max)(1,P-(b?1:0)),spot,ambush::tag(ambush::Knife,ambush::Sprung,b==0,int((h>>17)%0x7fu)),
                                         true,h,std::string(ambush::knives[h%6u]),P<=3?.75f:.9f,P<=3?.6f:.85f,(h>>20)&1u);
                if(!band) continue;
                band->m_aggro[c->m_id]=2.f;
                L.bandit[L.bandits++]=id;
            }
            r.besetSerial=r.legSerial;keepWanderer(w,i);
            if(L.bandits){L.mode=Beset;L.besetMs=0;L.hit=false;L.beaten.clear();L.helpers.clear();L.rescuedBy=0;}
        }
        if(L.mode==Beset) {
            L.besetMs+=500;
            int alive=0;bool engaged=false;
            for(int b=0;b<L.bandits;++b) if(auto *band=w.creatureByID(L.bandit[b])) if(band->m_entityData.hp>0) {
                ++alive;
                for(auto *q:players) if(q && band->m_aggro.count(q->m_id)) engaged=true;
            }
            if(engaged) L.hit=true;
            if(!alive) {
                if(auto *helper=rescuer(w,L,*c)) {
                    L.rescuedBy=helper->m_id;
                    L.mode=Rescued;r.rescuedDay=w.m_day;
                    const int P=(std::max)(1,int(helper->m_entityData.level));
                    if(!r.gifted){r.gifted=1;gift(w,P,2,ws^unsigned(r.legSerial),c->m_entityData.position,helper,out);}
                    else purse(w,30+P*20,c->m_entityData.position,helper,out);
                    keepWanderer(w,i);
                } else L.mode=OnRoad;
                L.bandits=0;L.modeMs=0;
            } else if(L.besetMs>100000 && !L.hit) {
                // Nobody came: the band leaves with the pack.
                for(int b=0;b<L.bandits;++b) if(auto *band=w.creatureByID(L.bandit[b])) band->m_despawnDistance=1.f;
                r.robbedDay=w.m_day;keepWanderer(w,i);
                L.mode=Robbed;L.bandits=0;L.modeMs=0;
            }
        } else if(L.mode==Rescued || L.mode==Robbed) {
            if(L.modeMs>40000){L.mode=mode;L.modeMs=0;}
        } else L.mode=mode;
        // The words follow the moment: the greeting as met, the road's state as walked.
        int aux=L.greetAux;
        const bool atHearth=besideCamp(w,L) && mine(w.getBlock(int(L.fire[0]),int(L.fire[1]),int(L.fire[2]),nullptr),Block(Tone(40,32,28),BlockBuilding));
        if(atHearth)aux|=AtLitCamp;
        if(L.mode==Robbed || (w.m_day>=r.robbedDay && w.m_day-r.robbedDay<=6))aux|=16;
        if(L.mode==Rescued) aux|=8;
        if(!waiting && roadstory::safeRoad(w,int(c->m_entityData.position[0]),int(c->m_entityData.position[1]))) aux|=0x20;
        auto &t=c->m_entityData.questZone;
        t[0]=r.townSeed;t[1]=waiting?r.townSeed:r.toSeed;t[2]=tag(Wanderer,L.mode,true,aux);
        if(L.mode==Rescued)std::memcpy(&t[0],&L.rescuedBy,sizeof(L.rescuedBy));
        // Catching up a schedule that has run ahead (a long stall, a camp across the road), out of sight.
        if(flat2(c->m_entityData.position,want)>70.f*70.f && WalkPathBehavior::unseen(&w,c->m_entityData.position,30.f) &&
           WalkPathBehavior::unseen(&w,want,30.f)) {
            auto &e=c->m_entityData;e.position=want;e.position[2]+=Fixed(e.appearance.size[2]*.5f+.05f);e.velocity={0,0,0};L.walkMile=mile;
        }
        if(atHearth && (w.m_clock/500)%2==0 && d2<120.f*120.f) embers(L.fire,out);
    }
}
// Every wanderer's last four camps, lit while they sit at one, cold for days after.
void tendWanderCamps(World &w,const std::list<Creature *> &players,bool resend,ServerUpdates &out) {
    auto &m=memory(w);
    for(int i=0;i<Wanderers;++i) {
        if(!m.wanderLoaded[i] || !m.wander[i].started) continue;
        const auto &r=m.wander[i];const auto &L=m.live[i];
        for(int k=0;k<(std::min)(4,r.campCount);++k) {
            const int *camp=r.camp[k];
            const int age=w.m_day-camp[3];
            float d2;ambush::nearestPlayer(w,players,standOn(camp[0],camp[1],camp[2]),d2);
            if(d2>150.f*150.f || age<0) continue;
            const bool lit=besideCamp(w,L) && int(L.fire[0])==camp[0] && int(L.fire[1])==camp[1];
            const int shown=lit?0:(w.m_time<WalkFrom && age==1?0:age); // the morning after is still last night's
            std::vector<Piece> want;
            if(shown<6) want=wanderCampPieces(w,camp,shown,lit);
            for(int s:{0,2,4,6}) if(s!=shown) clearExcept(w,wanderCampPieces(w,camp,s,false),want,out);
            if(!lit) clearExcept(w,wanderCampPieces(w,camp,0,true),want,out);
            layPieces(w,want,resend,out);
        }
    }
}

// ---- Raided towns: the carpenter ------------------------------------------------------------------
struct PostToSet {int slot=-1,x=0,y=0,z=0;APos stand;};
bool freePost(World &w,int x,int y,int z) {
    auto *zone=w.zone(x/256,y/256);if(!zone)return false;
    for(int h=0;h<2;++h) {
        const auto &b=w.getBlock(x,y,z+h,zone);
        const auto *last=zone->m_blockIndex.last(zone->m_blockChanges,{x,y,z+h});
        if(last && last->day<0)return false;
        if(b.blockType()==BlockAir)continue;
        if(!ecology::raidTone(b) || !last || last->block.color!=b.color || last->block.type!=b.type)return false;
    }
    return true;
}
void workWord(World &w,const Creature &c,const Creature &p,int result,ServerUpdates &out) {
    ServerUpdates::ScarPassage e{};e.reply=BraceReply;e.move=result;e.player=p.m_id;e.anchor=c.m_id;e.worldSeed=w.getSeed();
    out.scarPassages.push_back(e);
}
class CarpenterWay final : public Behavior {
public:
    CarpenterWay(int x,int y,float ax,float ay,float edge,int started):townX(x),townY(y),ax(ax),ay(ay),edge(edge),started(started) {}
    Behavior *clone() override { return new CarpenterWay(*this); }
    int offer(World &w,Creature &c,Creature &p) {
        if(helper)return helper==p.m_id && signer==p.m_legacySeal?AlreadyHelping:OccupiedPost;
        const auto age=static_cast<long long>(w.m_day)-started;
        if(age<1 || age>=5 || w.m_time<7*Hour || w.m_time>=18*Hour)return NoPost;
        auto *book=raids::fence(w,townX,townY);
        if(!book || book->start>started)return NoPost;
        const unsigned helped=book->start==started?book->posts:0;
        const auto parts=ecology::wreckage(w,townX,townY,edge+6.f,started);
        std::array<bool,13> visited{};PostToSet best;float bestDistance=16.f*16.f;
        for(const auto &part:parts) {
            const int bay=part.bay;
            if(bay<0 || visited[bay])continue;
            visited[bay]=true;
            if(part.from<=age || (helped&(1u<<bay)) || !freePost(w,part.x,part.y,part.z))continue;
            const int sx=part.x-int(std::lround(1.75f*ax)),sy=part.y-int(std::lround(1.75f*ay));
            const int ground=floorOf(w,sx,sy,part.z+3,part.z-4);
            if(ground==NoGround || !openAbove(w,sx,sy,ground))continue;
            const auto stand=standOn(sx,sy,ground);const float dist=flat2(stand,c.m_entityData.position);
            if(dist<bestDistance){bestDistance=dist;best={bay,part.x,part.y,part.z,stand};}
        }
        if(best.slot<0)return NoPost;
        post=best;helper=p.m_id;signer=p.m_legacySeal;workAge=0;held=0;beats=0;return TakingPost;
    }
    bool tend(World &w,Creature &c,int elapsed,ServerUpdates &out) {
        if(!helper) {
            if(stateOf(c.m_entityData.questZone[2])!=Bracing)return false;
            if(c.m_entityData.timeSinceAbility<1250){halt(&c,false);return true;}
            c.m_entityData.questZone[2]=restate(c.m_entityData.questZone[2],Working);return false;
        }
        auto *p=w.creatureByID(helper);workAge+=elapsed;
        auto clear=[&](int answer){
            if(p && p->m_legacySeal==signer)workWord(w,c,*p,answer,out);
            c.m_entityData.questZone[2]=restate(c.m_entityData.questZone[2],answer==SetPost?Bracing:Working);
            helper=0;held=0;beats=0;
        };
        const auto age=static_cast<long long>(w.m_day)-started;
        if(!p || p->m_legacySeal!=signer || p->m_entityData.hp<=0 || age<1 || age>=3+post.slot%3 ||
           w.m_time<7*Hour || w.m_time>=18*Hour || workAge>=45000 ||
           flat2(p->m_entityData.position,c.m_entityData.position)>16.f*16.f) {clear(LeftPost);return true;}
        if(flat2(post.stand,c.m_entityData.position)>1.6f*1.6f) {
            held=0;beats=0;stride(&c,&w,elapsed,&out,post.stand,false);return true;
        }
        halt(&c,false);const APos head(Fixed(post.x)+.5f,Fixed(post.y)+.5f,Fixed(post.z)+1.f);faceTo(&c,head);
        if(flat2(p->m_entityData.position,head)>3.5f*3.5f ||
           !w.interactionLine(c.sightPosition(),p->sightPosition(),5.f) ||
           std::abs(float(p->m_entityData.position[2]-head[2]))>3.f) {
            held=0;beats=0;c.m_entityData.questZone[2]=restate(c.m_entityData.questZone[2],Working);return true;
        }
        held+=(std::min)(elapsed,400);
        if(held<(beats+1)*1050)return true;
        if(!freePost(w,post.x,post.y,post.z)){clear(LeftPost);return true;}
        if(beats==1 && !raids::brace(w,townX,townY,started,post.slot)){clear(LeftPost);return true;}
        ++beats;c.m_entityData.questZone[2]=restate(c.m_entityData.questZone[2],Bracing);
        c.m_entityData.timeSinceAbility=0;
        ServerUpdates::SoundPacket tap;tap.sound=SoundCraft;tap.volume=.35f;tap.pitch=beats==1?1.06f:.91f;
        tap.position=head;out.sounds.push_back(tap);
        ServerUpdates::ParticlePacket chips;chips.type=ParticleGlow;chips.count=2;chips.size=.09f;chips.spread=.18f;
        chips.position=head;chips.color={.70f,.51f,.31f,.75f};chips.acceleration={0,0,-1.2f};out.particles.push_back(chips);
        if(beats==2) {
            ecology::raidDamage(w,townX,townY,edge+6.f,started,out);
            clear(SetPost);
        }
        return true;
    }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        auto &e=c->m_entityData;
        if(w->m_client || !out || e.hp<=0) return false;
        if((clock+=ms)<350) return true;
        const int dt=clock;clock=0;
        if(tend(*w,*c,dt,*out))return true;
        if(w->m_day>started+6 || w->m_time>=18*Hour || w->m_time<7*Hour) { c->m_despawnDistance=16.f;halt(c,false);return true; }
        // Along the fence over the day, post by post, on the town side of it.
        const int post=std::clamp((w->m_time-7*Hour)/(11*Hour/13),0,12);
        const float side=float((post-6)*2),along=edge+3.4f;
        const APos spot(Fixed(townX)+Fixed(ax*along-ay*side)+.5f,Fixed(townY)+Fixed(ay*along+ax*side)+.5f,e.position[2]);
        if(flat2(spot,e.position)>1.3f*1.3f) {
            const int top=floorOf(*w,int(spot[0]),int(spot[1]),int(e.position[2])+3,int(e.position[2])-5);
            stride(c,w,dt,out,top==NoGround?spot:standOn(int(spot[0]),int(spot[1]),top),false);return true;
        }
        e.rotation[2]=facing(ax,ay);
        if((workMs+=dt)>1250+int(wollay::landHash(unsigned(c->m_id),int(blows),0x6b6e6f63u)%1100u)) { // no steady beat
            workMs=0;++blows;
            halt(c,blows%6u>=2u);
            ServerUpdates::SoundPacket knock;knock.sound=SoundCraft;knock.pitch=.9f+.05f*float(blows%4u);knock.volume=.3f;
            knock.position=e.position;out->sounds.push_back(knock);
            ServerUpdates::ParticlePacket dust;dust.type=ParticleGlow;dust.count=2;dust.size=.08f;dust.spread=.3f;
            dust.position=e.position+APos(Fixed(ax*1.2f),Fixed(ay*1.2f),Fixed(.2f));dust.color={.78f,.66f,.48f,.6f};dust.acceleration={0,0,-.4f};
            out->particles.push_back(dust);
        }
        return true;
    }
private:
    int townX,townY;float ax,ay,edge;int started,clock=0,workMs=0;unsigned blows=0;
    PostToSet post;long long helper=0;traveler::Seal signer{};int workAge=0,held=0,beats=0;
};
}

// ---- Shared calls ---------------------------------------------------------------------------------
bool safeRoad(World &w,int x,int y) {
    if(!hosted(w)) return false;
    return safety(w,x,y).until>=w.m_day;
}
void roadCleared(World &w,int x,int y) {
    if(!hosted(w)) return;
    auto &s=safety(w,x,y);
    if(s.until>=w.m_day+6) return;
    s.until=w.m_day+6;
    writeRecord(w,safetyKey(cellOf(x,y)),s);
}
bool bitterLeader(World &w,std::string &name) {
    if(!hosted(w)) return false;
    for(int i=0;i<Companies;++i) {
        auto &c=company(w,i);
        if(c.bitter<0 || c.bitterUsed || w.m_day<c.bitterDay+2 || w.m_day>c.bitterDay+40) continue;
        name=member(companySeed(w,i),c.bitter,c.bitterGen).name;
        c.bitterUsed=1;keepCompany(w,i);
        return true;
    }
    return false;
}
void carpenter(World &w,long long id,int townX,int townY,float radius,int started,int townSeed) {
    if(!hosted(w) || w.creatureByID(id)) return;
    const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^0x63616d70u,townX/64,townY/64);
    const float turn=float((h>>4)%360u)*.0174533f,ax=std::cos(turn),ay=std::sin(turn);
    const float edge=radius-6.f,along=edge+3.4f;
    for(int a=0;a<6;++a) {
        const float side=float(a*4-10);
        const int x=townX+int(std::lround(ax*along-ay*side)),y=townY+int(std::lround(ay*along+ax*side));
        const int top=columnTop(w,x,y);
        if(top==NoGround || !openAbove(w,x,y,top) || !ambush::natural(w.getBlock(x,y,top,nullptr).blockType())) continue;
        Equipment kit;
        kit.chest.category=ItemCategoryChest;kit.chest.material=ItemMaterialLinen;kit.chest.level=1;
        kit.weaponRight.category=ItemCategoryWeapon;kit.weaponRight.id=WeaponMace;kit.weaponRight.material=ItemMaterialWood;kit.weaponRight.level=1;
        raiseHumanoid(w,id,(h>>9)&1u?RaceDwarfMale:RaceHumanMale,ClassNone,3,false,standOn(x,y,top),"Town Carpenter",0,townSeed,
                      tag(Carpenter,Working,true,0),2.f,&kit,new CarpenterWay(townX,townY,ax,ay,edge,started),60.f);
        return;
    }
}
void fallen(World &w,Creature &dead,Creature *owner) {
    if(!hosted(w)) return;
    auto &m=memory(w);
    const int t=dead.m_entityData.questZone[2];
    if(actor(t) && kindOf(t)==Rival && dead.m_entityData.hp<=0) {
        const int i=auxOf(t)&3;
        for(auto &o:m.outings)if(i<o.size && (o.raised&(1<<i)) && o.first+i==dead.m_id &&
            !((o.lost|o.down)&(1<<i))) { noteFall(w,o,i,dead);break; }
    }
    Creature *helper=owner;
    if(helper && helper->m_entityData.hostilityType!=HostilityPlayer && helper->m_entityData.ownerId)
        helper=w.creatureByID(helper->m_entityData.ownerId);
    for(auto &live:m.live)rescueCredit(live,dead.m_id,helper);
    // (campFirst+5: the ids skip a member raiseCampBand could not place, so the raised count is no bound)
    for(auto &s:m.stories)
        if(s.campRaised && dead.m_id>=s.campFirst && dead.m_id<s.campFirst+5) { ++s.campKilled;if(owner) s.campOwner=owner->m_id; }
    if(actor(t) && kindOf(t)==Hollow) {
        const int ci=(auxOf(t)>>2)&7,mi=auxOf(t)&3;
        if(ci<Companies) {
            Company next=company(w,ci);
            if(dead.m_entityData.hp<=0 && dead.m_entityData.questZone[1]==next.generation &&
               (next.fallen&(1<<mi)) && !(next.rested&(1<<mi))) {
                next.rested|=1<<mi;saveCompany(w,ci,next);
            }
        }
    }
    rememberCarcass(w,dead);
    // A traveler putting down what haunts a road: six kills on one road cell in a day keep it quiet.
    if(owner && owner->m_entityData.hostilityType==HostilityPlayer && dead.m_entityData.hostilityType==HostilityEnemy && besideRoad(w,dead)) {
        const int x=int(dead.m_entityData.position[0]),y=int(dead.m_entityData.position[1]);
        auto &s=safety(w,x,y);
        if(s.day!=w.m_day){s.day=w.m_day;s.kills=0;}
        if(++s.kills>=6 && s.until<w.m_day) roadCleared(w,x,y);
    }
}
void outingAid(World &w,Creature &source,Creature &target,float before) {
    if(!w.m_roadAmbushes || !w.m_roadAmbushes->stories || !hosted(w))return;
    Creature *helper=&source;
    if(source.m_entityData.hostilityType==HostilityPet)helper=w.creatureByID(source.m_entityData.ownerId);
    if(!helper || helper->m_entityData.hostilityType!=HostilityPlayer || helper->m_entityData.hp<=0 ||
       helper->m_legacySeal==traveler::Seal{} || !std::isfinite(before) || !std::isfinite(target.m_entityData.hp))return;
    const float change=(std::max)(0.f,target.m_entityData.hp)-before;
    if(change==0.f)return;
    for(auto &o:w.m_roadAmbushes->stories->outings) {
        if(o.over || o.resolved)continue;
        for(int i=0;i<o.size;++i) {
            if(!(o.raised&(1<<i)) || ((o.down|o.lost|o.gone)&(1<<i)))continue;
            auto *member=w.creatureByID(o.first+i);
            if(!member || member->m_entityData.hp<=0 ||
               AVec(member->m_entityData.position-helper->m_entityData.position).squaredLength()>56.f*56.f)continue;
            bool aids=change>0.f && member==&target && (o.fought || o.state==Fighting || !member->m_aggro.empty());
            if(change<0.f && target.m_entityData.hostilityType==HostilityEnemy &&
               AVec(member->m_entityData.position-target.m_entityData.position).squaredLength()<=40.f*40.f)
                aids=o.boss==target.m_id || target.m_aggro.count(member->m_id) || member->m_aggro.count(target.m_id) ||
                     member->m_opponentId==target.m_id || target.m_opponentId==member->m_id;
            if(!aids)continue;
            o.aid[helper->m_legacySeal]+=std::abs(change);
            if(o.state!=Racing)o.fought=true;
            break;
        }
    }
}
bool offersCompany(const Creature &member,long long listener) {
    const int t=member.m_entityData.questZone[2];long long recipient=0;
    std::memcpy(&recipient,&member.m_entityData.questZone[0],sizeof(recipient));
    return listener && recipient==listener && actor(t) && kindOf(t)==Rival && stateOf(t)==Offering;
}
bool answerCompany(World &w,Creature &p,const Interaction &a) {
    if(!hosted(w) || a.type!=InteractionTalk || a.homeRevision!=CompanyOffer ||
       (a.unused12a!=1 && a.unused12a!=2) || p.m_entityData.hp<=0 || p.m_entityData.hostilityType!=HostilityPlayer ||
       p.m_legacySeal==traveler::Seal{} || std::memcmp(a.homeOwner,p.m_legacySeal.data(),16))return false;
    const auto id=(static_cast<unsigned long long>(unsigned(a.position[1]))<<32)|unsigned(a.position[0]);
    auto *member=w.creatureByID(static_cast<long long>(id));
    if(!member || member->m_entityData.hp<=0 || !offersCompany(*member,p.m_id) ||
       member->m_entityData.questZone[2]!=a.position[2] ||
       !w.interactionLine(p.sightPosition(),member->sightPosition(),5.f))return false;
    for(auto &o:memory(w).outings) {
        const int i=o.recruitMember;
        if(o.over || i<0 || i>=o.size || o.first+i!=member->m_id || o.memberState[i]!=Offering ||
           o.recruitSeal!=p.m_legacySeal || o.recruitPlayer!=p.m_id)continue;
        const bool join=a.unused12a==1;
        o.memberState[i]=join?Walking:-1;o.walkMs=0;
        if(!join)o.recruitMember=-1;
        member->m_entityData.questZone[2]=restate(a.position[2],join?Walking:o.state);
        member->clearPath();faceTo(member,p.m_entityData.position);return true;
    }
    return false;
}
Behavior *droverWay(){return new SurvivorWay;}
void offerBrace(World &w,Creature &p,const Interaction &a,ServerUpdates &out) {
    if(!hosted(w) || p.m_legacySeal==traveler::Seal{} || std::memcmp(a.homeOwner,p.m_legacySeal.data(),16) ||
       p.m_entityData.hp<=0 || p.m_entityData.hostilityType!=HostilityPlayer)return;
    const auto id=(static_cast<unsigned long long>(unsigned(a.position[1]))<<32)|unsigned(a.position[0]);
    auto *c=w.creatureByID(static_cast<long long>(id));
    if(!c || c->m_entityData.hp<=0 || c->m_entityData.hostilityType!=HostilityFriendlyNpc ||
       !actor(c->m_entityData.questZone[2]) || kindOf(c->m_entityData.questZone[2])!=Carpenter ||
       !w.interactionLine(p.sightPosition(),c->sightPosition(),5.f))return;
    auto *way=dynamic_cast<CarpenterWay*>(c->m_behavior);
    if(way)workWord(w,*c,p,way->offer(w,*c,p),out);
}
bool acceptWalk(World &w,Creature &traveler,const Interaction &a) {
    if(!hosted(w) || a.type!=InteractionTalk || a.homeRevision!=EscortOffer ||
       traveler.m_entityData.hostilityType!=HostilityPlayer || traveler.m_entityData.hp<=0)return false;
    const auto id=(static_cast<unsigned long long>(unsigned(a.position[1]))<<32)|unsigned(a.position[0]);
    auto *drover=w.creatureByID(static_cast<long long>(id));
    if(!drover || drover->m_entityData.hp<=0 || drover->m_entityData.hostilityType!=HostilityFriendlyNpc ||
       !offersWalk(drover->m_entityData.questZone[2]) || drover->m_entityData.questZone[2]!=a.position[2] ||
       !w.interactionLine(traveler.sightPosition(),drover->sightPosition(),5.f))return false;
    auto *way=dynamic_cast<SurvivorWay *>(drover->m_behavior);
    if(!way || way->leader)return false;
    way->leader=traveler.m_id;
    auto &e=drover->m_entityData;e.questZone[2]=restate(e.questZone[2],Following);e.currentAbility=AbilityNone;
    drover->m_despawnDistance=110.f;drover->clearPath();faceTo(drover,traveler.m_entityData.position);
    return true;
}
void tick(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    if(!hosted(w)) return;
    auto &m=memory(w);
    m.clock+=500;
    const bool slow=m.clock%2500==0;
    if(m.walkers.size()>64) m.walkers.clear();
    for(auto *p:players) {
        if(!p || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer) continue;
        auto &k=m.walkers[p->m_id];
        k.storyMs+=500;k.companyMs+=500;k.sessionMs+=500;
        if(slow) tryCompany(w,*p,k);
        if(!ambush::onOpenRoad(w,*p)) continue;
        k.roadMs+=500;
        if(k.roadMs%10000) continue;
        const auto &e=p->m_entityData;
        const int x=int(e.position[0]),y=int(e.position[1]);
        if(k.storyMs<StoryGap || k.sessionMs<15*60000 || e.level<3 || m.stories.size()>=3u) continue;
        if(w.m_time<6*Hour || w.m_time>=19*Hour || e.hp<p->maxHP()*.6f || (e.flags&(1<<CreatureFlagInWater))) continue;
        if(ambush::starterDistance2(x,y)<1400ll*1400ll || ambush::inTown(w,x,y)) continue;
        const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^Salt^unsigned(w.m_day*1440+w.m_time/60000),x/24,y/24);
        if(h%800u) continue;
        bool hunted=false;
        for(const auto &b:ambush::roads(w).bands) if(!b.over && b.target==p->m_id) hunted=true;
        // Spaced from WildStories' caravan beset (a live fight on the road): none while one is out,
        // none within 45 minutes of one for this traveler, and theirs waits its own spell after ours.
        for(const auto &other:wildstories::country(w).stories) if(!other.over && other.kind==wildstories::Caravan) hunted=true;
        auto beset=wildstories::country(w).wanderers.find(p->m_id);
        if(beset!=wildstories::country(w).wanderers.end() && beset->second.sinceCaravan<45*60000) hunted=true;
        if(hunted || roadstory::safeRoad(w,x,y) || !ambush::roadQuietLongEnough(w,p->m_id)) continue;
        if(beginStory(w,*p,h,out)) {
            k.storyMs=0;ambush::roadHappened(w,p->m_id);
            wildstories::country(w).wanderers[p->m_id].sinceCaravan=0;
        }
    }
    tendStories(w,players,out);
    tendOutings(w,players,out);
    tendWanderers(w,players,slow,out);
    if(slow) {
        const bool resend=m.clock%20000==0;
        tendHollows(w,players);
        tendCarcasses(w,players,m.clock%5000==0,out);
        tendWrecks(w,players,resend,out);
        tendWanderCamps(w,players,resend,out);
        // A carpenter at a raided town's mending yard by day while the new fence goes up
        // (RaiderCamp.inl / TownRaids.h lay the yard on days 1..6 and the posts from day 3).
        for(auto *p:players) {
            if(!p || p->m_entityData.hp<=0 || w.m_time<7*Hour || w.m_time>=18*Hour) continue;
            auto *town=townAt(w,int(p->m_entityData.position[0]),int(p->m_entityData.position[1]),160.f);
            if(!town) continue;
            const int cx=int(town->center[0]),cy=int(town->center[1]);
            const auto threat=ecology::readThreat(w,cx,cy);
            if(threat.started<0 || w.m_day<threat.started+1 || w.m_day>threat.started+6) continue;
            carpenter(w,makeId(CarpenterId,unsigned(cx/8)^(unsigned(cy/8)<<12),0),cx,cy,town->radius,threat.started,town->seed);
        }
    }
}

// ---- Words (both sides) -------------------------------------------------------------------------
namespace {
std::wstring townOf(World &w,int seed){return seed?w.randomName(unsigned(seed),-1):std::wstring(L"the next town");}
std::wstring companyName(unsigned cs) {
    static const wchar_t *const adjectives[]={L"Ashen",L"Copper",L"Grey",L"Bramble",L"Salt",L"Thistle",L"Lantern",L"Iron",
                                              L"Red",L"Hollin",L"Amber",L"Wayward"};
    static const wchar_t *const nouns[]={L"Larks",L"Hounds",L"Crows",L"Pikes",L"Badgers",L"Wardens",L"Kites",L"Foxes",
                                         L"Stags",L"Otters",L"Ravens",L"Wolves"};
    return std::wstring(L"the ")+adjectives[cs%12u]+L" "+nouns[(cs>>4)%12u];
}
std::wstring siteWord(int code) {
    if(!code) return L"high ground";
    if((code>>4)==Region::Record::SceneryCastle) {
        static const wchar_t *const styles[]={L"castle",L"ruins",L"catacombs",L"palace",L"temple",L"pyramid"};
        return styles[(code&15)%6];
    }
    return L"ruins";
}
const wchar_t *compass(int s) {
    static const wchar_t *const dirs[]={L"south",L"southeast",L"east",L"northeast",L"north",L"northwest",L"west",L"southwest"};
    return dirs[s&7];
}
}
namespace {
std::string faceKey(const std::string &owner,int who){return owner+"/road-faces/v1/"+std::to_string(who);}
long long rescueOwner(const Creature &c) {
    long long id=0;std::memcpy(&id,&c.m_entityData.questZone[0],sizeof(id));return id;
}
}
bool campSeat(World &w,int x,int y,int floor,int &sx,int &sy,int &sz) {
    if(x<3 || y<3 || !w.zone(x/256,y/256) || floorOf(w,x,y,floor+2,floor-2)!=floor)return false;
    const auto hearth=w.getBlock(x,y,floor+1,nullptr);
    if(hearth.blockType()!=BlockAir && !mine(hearth,Block(Tone(40,32,28),BlockBuilding)))return false;
    if(w.getBlock(x,y,floor+2,nullptr).blockType()!=BlockAir)return false;
    constexpr int seats[][2]={{2,1},{1,2},{-2,1},{-1,-2},{2,-1},{1,-2},{-2,-1},{-1,2}};
    for(const auto &offset:seats) {
        const int xx=x+offset[0],yy=y+offset[1];
        if(!w.zone(xx/256,yy/256))continue;
        const int top=ambush::groundTop(w,xx,yy,floor+1,floor-1);
        if(top==NoGround)continue;
        auto face=standOn(xx,yy,top),flame=standOn(x,y,floor);face[2]+=Fixed(1.3f);flame[2]+=Fixed(1.3f);
        if(!w.interactionLine(face,flame,5.f))continue;
        sx=xx;sy=yy;sz=top;return true;
    }
    return false;
}
bool readMeeting(Database &db,const std::string &owner,int calling,Meeting &out) {
    out=Meeting{};
    if(owner.empty() || calling<0 || calling>=Wanderers || !db.isOpen())return false;
    BytesIO data;bool found=false;
    if(!db.readOptional(faceKey(owner,calling),data,found))return false;
    if(!found)return true;
    if(data.size()!=sizeof(Meeting))return false;
    Meeting r;data.read(&r,sizeof(r));
    if(r.tag!=Meeting{}.tag || r.day<0 || r.where<InTown || r.where>Camping || (r.rescued!=0 && r.rescued!=1))return false;
    out=r;return true;
}
bool keepMeeting(Database &db,const std::string &owner,const Creature &speaker,int day,long long listener) {
    const auto &q=speaker.m_entityData.questZone;
    const int who=auxOf(q[2])&3,st=stateOf(q[2]);
    if(!actor(q[2]) || kindOf(q[2])!=Wanderer || who>=Wanderers || day<0 || st==Beset || st==Robbed)return false;
    const bool rescued=st==Rescued;
    if(rescued && (!listener || listener!=rescueOwner(speaker)))return false;
    return db.writeAtomically([&]{
        Meeting previous;
        if(!readMeeting(db,owner,who,previous))return false;
        Meeting next=previous;next.day=day;next.where=rescued?OnRoad:st;next.place=rescued?0:q[1];
        next.rescued=previous.rescued || rescued;
        if(previous.day==day && previous.place==next.place && previous.where==next.where &&
           previous.rescued==next.rescued)return true;
        return db.write(faceKey(owner,who),reinterpret_cast<const char*>(&next),sizeof(next));
    });
}
namespace {
struct RoadTale {int version=1, town=0, first=-1, last=-1;};
bool readTale(Database &db,const std::string &owner,RoadTale &tale) {
    if(owner.empty() || !db.isOpen())return false;
    BytesIO data;bool found=false;
    if(!db.readOptional(owner+"/road-tale/v1",data,found))return false;
    if(!found)return true;
    if(data.size()!=sizeof(tale))return false;
    data.read(&tale,sizeof(tale));
    return tale.version==1 && tale.first>=0 && (tale.last==-1 || tale.last>=tale.first);
}
TaleTopic nextTale(const RoadTale &tale,const Creature &speaker) {
    const auto &q=speaker.m_entityData.questZone;const int tag=q[2],state=stateOf(tag);
    if(!actor(tag) || kindOf(tag)!=Wanderer || (auxOf(tag)&3)!=2 || speaker.m_entityData.hp<=0 ||
       (state!=Camping && state!=InTown && state!=OnRoad))return NoTale;
    if(tale.last>=0)return HeardEnding;
    if(tale.first<0)return state==Camping && (auxOf(tag)&AtLitCamp)?CampOpening:NoTale;
    if(state==InTown && q[1]==tale.town)return TownEnding;
    return state==Camping && (auxOf(tag)&AtLitCamp) && q[1]==tale.town?CampOpening:PromisedTown;
}
}
TaleTopic taleTopic(Database &db,const std::string &owner,const Creature &speaker) {
    RoadTale tale;return readTale(db,owner,tale)?nextTale(tale,speaker):NoTale;
}
std::wstring tellTale(World &w,Database &db,const std::string &owner,const Creature &speaker,int day,TaleTopic topic) {
    if(topic==NoTale || day<0)return {};
    RoadTale tale;
    if(!db.writeAtomically([&]{
        if(!readTale(db,owner,tale) || nextTale(tale,speaker)!=topic)return false;
        if(topic==CampOpening && tale.first<0){tale.town=speaker.m_entityData.questZone[1];tale.first=day;}
        else if(topic==TownEnding && day>=tale.first)tale.last=day;
        else return topic!=TownEnding;
        return db.write(owner+"/road-tale/v1",reinterpret_cast<const char*>(&tale),sizeof(tale));
    }))return {};
    const auto town=townOf(w,tale.town);
    if(topic==CampOpening)return L"A bell once rang under the well at "+town+
        L". The rope came up dry, with a little brass clapper tied to the bucket. That's as far as my page goes. Someone there will know the rest.";
    if(topic==PromisedTown)return L"I still have the clapper story folded up. I'll hear the rest at "+town+L".";
    return L"The well rope at "+town+L" ran through an old sheep bell. When the shepherd's girl heard it, she took the bucket home and milked the flock. All those years the village thought it had a haunted well!";
}
std::wstring line(World &w,const Creature &c,bool talking,const Meeting *personal) {
    const auto &q=c.m_entityData.questZone;
    const int t=q[2];
    if(!actor(t)) return {};
    const int kind=kindOf(t),st=stateOf(t),aux=auxOf(t);
    const unsigned v=unsigned(c.m_id^(c.m_id>>17))*2654435761u>>28;
    if(kind==Survivor) {
        const bool town=(aux&8)!=0,camp=(aux&0x10)!=0,back=(aux&0x20)!=0;
        const std::wstring there=townOf(w,q[1]);
        switch(st) {
        case Waiting:
            if(!talking) {
                static const wchar_t *const first[]={L"They hit the wagon at first light and took the mules.",
                    L"Thank the stars. I thought you were them, coming back.",L"Careful. They might still be out there in the trees."};
                return first[v%3u];
            }
            return std::wstring(back?L"You found the strongbox? Then they won't be back for me.":
                                camp?std::wstring(L"They dragged the strongbox off to the ")+compass(aux)+L". Whatever fell off their backs shows the way.":
                                std::wstring(L"It was over before I got down off the box."))+
                   (town?L" I only want to see "+there+L" again. Walk me there?":std::wstring(L" I'll wait here for the next wagon."));
        case Following:
            return talking?(town?L"Not far to "+there+L", I hope. My legs aren't what they were this morning.":
                                 std::wstring(L"Any town will do. Any walls at all.")):
                           std::wstring(L"Stay close. Every bush looks like a bandit to me now.");
        case Sheltering:return L"They've come back for me!";
        case Arrived:return back?L"Walls at last. And the strongbox back besides! Take this, you've earned it.":
                                 L"Walls at last. Here, it isn't much, but it's yours.";
        case Stayed:if(town && talking)return L"I lost the road when we parted. Could I walk with you from here?";
            [[fallthrough]];
        default:return L"I'll wait here for the next wagon. Someone always comes along, sooner or later.";
        }
    }
    if(kind==Rival) {
        const bool addressed=w.m_localPlayer && w.m_localPlayer->m_id==rescueOwner(c);
        const std::wstring name=companyName(companySeed(w,(aux>>2)&7)),site=siteWord(q[1]);
        const bool met=(aux&0x20)!=0,saved=(aux&0x40)!=0;
        switch(st) {
        case Racing:
            if(talking) return L"Can't stop! The "+site+L" won't wait!";
            return met?L"You again! The "+site+L" is ours this time. Race you there!":
                       L"We're "+name+L", bound for the "+site+L". Last one there buys the ale!";
        case Won:return talking?std::wstring(L"We got here first, fair and square. Mind you don't trip over our leftovers."):
                                L"Too slow, friend! The "+site+L" belongs to "+name+L" today.";
        case Bested:return talking?std::wstring(L"Next time we start before breakfast."):std::wstring(L"You've the faster legs. We'll take what you leave.");
        case Fighting:
            if(talking) return L"Not now!";
            if(!q[1]) return v%2u?L"Hold the line! Keep it off the healer!":L"It's too strong! Fall back to me!";
            return L"There's more of them in here! Back to back!";
        case Offering:return addressed?L"Got room for one more until the next town? I could walk with you.":
                                              L"I owe a word to the traveler who helped us.";
        case Thankful:
            if(!addressed)return L"We had help out there. We're taking a moment before we move on.";
            if(talking) return L"Whatever we find on this road, a share of it is yours.";
            return saved?L"That's twice now you've pulled us out. "+name+L" owe you more than ale.":
                         L"We'd be carrion without you. "+name+L" won't forget it.";
        case Walking:return talking?std::wstring(L"Lead on. I'll watch what comes up behind you."):
                                    std::wstring(L"Let me walk with you a while. I owe you that much.");
        case Parting:return talking?std::wstring(L"Safe roads, friend."):L"This is where I leave you. Look for "+name+L" on the roads.";
        case Bitter:return talking?std::wstring(L"Go on. Walk away. You're good at it."):std::wstring(L"You just stood there and watched.");
        case Resting:return talking?L"We had it in hand. "+name+L" have seen worse.":std::wstring(L"Good fight. We'll rest a while before we move on.");
        case Mourning:return talking?std::wstring(L"Not now. Please."):std::wstring(L"We lost one of ours today. Leave us be a while.");
        default:return {};
        }
    }
    if(kind==Hollow) {
        if(st==Struck) return v%2u?L"Why didn't anyone come?":L"Cold... it's so cold...";
        return v%2u?L"Is someone there? I can't find the others.":L"So cold out here. Which way is the fire?";
    }
    if(kind==Wanderer) {
        const int who=aux&3;
        const bool met=personal && personal->day>=0,saved=met && personal->rescued;
        const bool robbed=(aux&16)!=0,quiet=(aux&0x20)!=0,inTown=met && personal->where==InTown;
        const std::wstring here=st==Rescued?std::wstring():townOf(w,q[1]);
        if(met && !talking && personal->where==Camping && (st==InTown || st==OnRoad))
            return L"We shared a fire on the road to "+townOf(w,personal->place)+L". Is your cloak still smelling of smoke?";
        switch(st) {
        case InTown:
            if(talking) {
                static const wchar_t *const stay[]={L"Business is slow in ",L"Every kettle in ",L"The children in "};
                static const wchar_t *const rest[]={L". In a day or two I'll walk on to the next town.",
                    L" has a dent in it. I'll be here a few days yet.",L" have heard my stories twice. Soon the road will give me new ones."};
                return stay[who%3]+here+rest[who%3];
            }
            if(robbed) return L"Bandits had my pack on the road here. I'm starting over with what's in my pockets.";
            if(saved) return L"There's my rescuer! I tell that story at every inn now.";
            if(met && inTown && personal->place==q[1]) return L"Back again? I'll be moving on soon.";
            if(met && inTown) return L"Well met again! Last I saw you was in "+townOf(w,personal->place)+L".";
            if(met) return L"Didn't we pass each other on the road once? I never forget a face.";
            {
                static const wchar_t *const intro[]={L"Needles, salt, lamp oil, a little news. I carry what the next town is short of.",
                    L"Pots mended, hinges straightened, locks coaxed. I walk my tools from town to town.",
                    L"I trade stories for supper. Every road between the towns has given me one."};
                return intro[who%3];
            }
        case OnRoad:
            if(talking) return quiet?std::wstring(L"Quiet on this road lately. Someone's been clearing it."):
                               L"Bound for "+here+L". Walk a way with me if you like.";
            if(robbed) return L"Walking to "+here+L" with an empty pack. Bandits had the rest.";
            if(met && inTown) return L"Well met again! Last I saw you was in "+townOf(w,personal->place)+L".";
            if(met) return L"You again! The road's a small place.";
            return q[0]?L"I left "+townOf(w,q[0])+L" behind me. "+here+L" is next, if the road's kind.":
                        L"Walking to "+here+L", if my feet hold out.";
        case Camping:
            if(!(aux&AtLitCamp))return L"I'll rest by the road tonight. There's a dry stretch ahead.";
            if(!talking)return L"Sit if you like. The fire's small, but it's warm.";
            if(who==0)return L"Salt in waxed linen, needles in cork. If it rains on the way to "+here+L", both will arrive dry.";
            if(who==1)return L"Hear that tin sing? The seam holds now. I can put my hammer away until "+here+L".";
            return L"I left a page for the ending. Ask me again in "+here+L". Someone there may know it.";
        case Beset:return L"Help! Thieves on the road!";
        case Rescued:
            if(w.m_localPlayer && w.m_localPlayer->m_id==rescueOwner(c))
                return talking?L"I'll remember who brought me back my pack.":L"You came back for me. Here, take this.";
            return L"I thought I'd lost the pack. Someone turned those thieves off the road.";
        case Robbed:return talking?std::wstring(L"I'll manage. I always do."):L"They took the pack. Everything I was carrying to "+here+L".";
        default:return {};
        }
    }
    if(kind==Carpenter)
        return talking?std::wstring(L"New posts, new rails. Let them come back and try it now."):
                       std::wstring(L"Burned half the fence, they did. It'll stand again by the week's end.");
    return {};
}
std::wstring letter(World &w,const Creature &c) {
    const int t=c.m_entityData.questZone[2];
    if(!actor(t) || kindOf(t)!=Rival || stateOf(t)!=Parting || !w.m_localPlayer || w.m_localPlayer->m_id!=rescueOwner(c))return {};
    const unsigned v=unsigned(c.m_id^(c.m_id>>13))%3u;
    static const wchar_t *const news[]={L"Made it to an inn in one piece.",L"Found a healer and a dry bed.",
                                        L"Back with the others, and mending."};
    return std::wstring(news[v])+L" The company drinks to you most nights. If you're ever short a blade on the road, ask for "+
           companyName(companySeed(w,(auxOf(t)>>2)&7))+L".";
}

} }
