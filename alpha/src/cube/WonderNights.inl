// Rare wonders as changed worlds (2.2.5). Included once, at the end of
// WollayOmens.cpp, so it shares that unit's ground helpers. See WonderNights.h.
#include "cube/WonderNights.h"
#include "cube/TravelCamp.h"
#include "cube/StarVault.h"
#include "cube/WollayResidents.h"
#include "cube/FieldSightings.h"
#include "cube/WollayEcology.h"
#include "cube/RoadAmbush.h"
#include "cube/WildStories.h"
#include "cube/RareElites.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/Item.h"
#include "cube/SequentialBehavior.h"
#include "cube/CombatBehavior.h"
#include "cube/LookAtPlayerBehavior.h"
#include "cube/RandomWalkBehavior.h"
#include "cube/LivingLegacy.h"
#include "cube/WorldBlocks.h"
#include "cube/BytesIO.h"
#include <map>
#include <unordered_map>

namespace cube { namespace wonders {
namespace {
using Point=plasma::Vector<3,Fixed>;
using Glow=plasma::Vector<4,float>;
struct Walker { int race; int hostility; const char *name; int levelDelta; float scale; float glow[4]; int count; };
// Who walks while each wonder is up. Every one keeps to its own sky: the
// ordinary creature sweep removes it the moment that sky ends.
const Walker ambientOf[Count]={
    {RaceSeaCrab,HostilityEnemy,"Pale Tidecrab",0,1.15f,{.70f,.86f,.90f,.70f},3},
    {RaceUndeadMale,HostilityEnemy,"Eclipse Shade",1,1.f,{.30f,.26f,.44f,.80f},2},
    {RaceLumenMoth,HostilityFriendlyNpc,"Veil Wisp",0,.85f,{.55f,.85f,.92f,.80f},3},
    {RaceFireBeetle,HostilityEnemy,"Star-touched Beetle",1,1.1f,{1.f,.62f,.25f,.80f},2},
    {RaceLumenMoth,HostilityFriendlyNpc,"Blossom Moth",0,.9f,{1.f,.76f,.72f,.75f},2},
    {RaceCinderHart,HostilityFriendlyNpc,"Aurora Hart",0,1.f,{.45f,.95f,.76f,.70f},2},
    {RaceUndeadFemale,HostilityFriendlyNpc,"Waiting Passenger",0,1.f,{.42f,.81f,.77f,.60f},2},
    {RaceSeagull,HostilityFriendlyNpc,"Windglass Swift",0,1.f,{.57f,.78f,.91f,.60f},2},
    {RaceBumblebee,HostilityFriendlyNpc,"Migrant Bee",0,1.f,{.96f,.79f,.57f,.60f},3},
    {RaceWerewolf,HostilityEnemy,"Red Moon Howler",2,1.05f,{.90f,.25f,.20f,.70f},2},
    // 2.2.39: a charged storm's elementals come only on summits (stormStep), so none roam here.
    {RaceDjinn,HostilityEnemy,"Storm Elemental",1,1.f,{.66f,.58f,1.f,.85f},0},
    {RaceFrightener,HostilityEnemy,"Fog Stalker",1,1.05f,{.66f,.70f,.76f,.40f},2},
};
// The heart of a wonder with nothing fixed to find walks the open country
// near each traveler once per occurrence; site wonders keep theirs at the site.
const Walker heartOf[Count]={
    {0,0,nullptr,0,1.f,{0,0,0,0},0},
    {RaceCinderHart,HostilityEnemy,"Umbral Hart",3,1.35f,{.25f,.20f,.40f,.90f},1},
    {0,0,nullptr,0,1.f,{0,0,0,0},0},
    {RaceEmberGolem,HostilityEnemy,"Fallen Star Warden",3,1.2f,{1.f,.55f,.20f,.90f},1},
    {0,0,nullptr,0,1.f,{0,0,0,0},0},
    {0,0,nullptr,0,1.f,{0,0,0,0},0},
    {0,0,nullptr,0,1.f,{0,0,0,0},0},
    {0,0,nullptr,0,1.f,{0,0,0,0},0},
    {RaceBush,HostilityAttackableObject,"Wanderbloom",0,1.3f,{.98f,.82f,.60f,.85f},1},
    {RaceVampire,HostilityEnemy,"Red Moon Reaver",4,1.15f,{.95f,.20f,.15f,.90f},1},
    {RaceDjinn,HostilityEnemy,"Thunderhead",3,1.45f,{.74f,.62f,1.f,.95f},1},
    {RaceUndeadMale,HostilityFriendlyNpc,"The Lamplighter",0,1.f,{1.f,.78f,.42f,.95f},1},
};
const wchar_t *const names[Count]={L"Hollow Moon",L"eclipse",L"Veil",L"meteor shower",L"World Tree bloom",
    L"aurora",L"phantom ferry",L"windglass fracture",L"flower migration",L"red moon",L"charged storm",L"fog night"};
const wchar_t *const keepsakes[Count]={L"Hollow Moon Pearl",L"Corona Locket",L"Veilwalker's Charm",L"Starfall Brooch",
    L"Bloomheart Seed",L"Aurora Prism",L"Ferryman's Token",L"Windglass Feather",L"Wanderbloom Garland",L"Bloodmoon Fang",
    L"Stormglass Pendant",L"Mistlight Locket"};
const char *const keepsakeFiles[Count]={"zzzzzzzzzz-wonder-hollow-pearl.cub","zzzzzzzzzz-wonder-corona-locket.cub",
    "zzzzzzzzzz-wonder-veil-charm.cub","zzzzzzzzzz-wonder-starfall-brooch.cub","zzzzzzzzzz-wonder-bloomheart-seed.cub",
    "zzzzzzzzzz-wonder-aurora-prism.cub","zzzzzzzzzz-wonder-ferry-token.cub","zzzzzzzzzz-wonder-windglass-feather.cub",
    "zzzzzzzzzz-wonder-wanderbloom-garland.cub","zzzzzzzzzz-wonder-bloodmoon-fang.cub",
    "zzzzzzzzzz-wonder-stormglass-pendant.cub","zzzzzzzzzz-wonder-mistlight-locket.cub"};
long long actorId(int kind,unsigned owner,int day,int slot) {
    return 0x5700000000000000ll|(static_cast<long long>(kind&15)<<52)|(static_cast<long long>(owner&0xfffffu)<<32)|
           (static_cast<long long>(unsigned(day)&0xffffffu)<<8)|(slot&255);
}
// Per-occurrence memory on the host: which walkers have already come (a dead
// or wandered-off walker does not return in the same wave).
struct BridgeWalk {
    int x=0,y=0,night=0,heading=0,last=0,notes=0;
    unsigned seen=0;
};
struct FerryPassage {
    long long hull=0;
    traveler::Seal traveler{};
    int night=0,journey=0;
    unsigned seen=0;
    float farthest=0;
    bool reachedMiddle=false,arrived=false;
};
struct Claims { int day=-100000;int kinds[Count]{}; };
struct SiteGround { int z=0;bool ok=false; };
}
struct Ledger {
    int day=-1000;
    unsigned tick=0;
    std::set<long long> spawned;
    std::vector<long long> live;
    std::map<std::string,Claims> claims;
    std::map<long long,BridgeWalk> crossings;
    std::map<long long,FerryPassage> passengers;
    std::map<long long,SiteGround> sites;
    std::map<long long,int> answering,told;
    std::unordered_map<long long,int> moved;
    std::unordered_map<long long,float> led;
};
namespace {
Ledger &ledger(World &world) {
    if(!world.m_wonderLedger)world.m_wonderLedger=std::make_shared<Ledger>();
    return *world.m_wonderLedger;
}
bool inTown(World &w,int x,int y) {
    auto *r=w.getRecord(x/BlocksPerSceneryRecord,y/BlocksPerSceneryRecord);
    if(!r || r->kind!=Region::Record::SceneryCity)return false;
    const float dx=float(x-int(r->center[0])),dy=float(y-int(r->center[1]));
    return dx*dx+dy*dy<(r->radius+96.f)*(r->radius+96.f);
}
int surfaceAt(World &w,int x,int y) {
    if(x<0 || y<0)return -3000;
    auto *z=w.zone(x/256,y/256);
    return z?omen::ground(*z,x,y):-3000;
}
bool outdoors(World &w,const Creature &p) {
    const auto &q=p.m_entityData.position;
    const int top=surfaceAt(w,int(q[0]),int(q[1]));
    return top>-3000 && int(q[2])>=top-3 && !inTown(w,int(q[0]),int(q[1]));
}
bool placeNear(World &w,const Point &center,unsigned h,float inner,float outer,bool shore,Point &out) {
    for(int attempt=0;attempt<10;++attempt) {
        const unsigned k=wollay::landHash(h,attempt,77);
        const float turn=float(k%360)*.0174533f,reach=inner+float((k>>9)%100)*(outer-inner)/100.f;
        const int x=int(center[0])+int(std::lround(std::cos(turn)*reach)),y=int(center[1])+int(std::lround(std::sin(turn)*reach));
        auto *z=x>=0 && y>=0?w.zone(x/256,y/256):nullptr;
        if(!z)continue;
        const int top=omen::ground(*z,x,y);
        if(top<-14 || std::abs(top-int(center[2]))>16)continue;
        if(shore?(top<0 || top>3):top<1)continue;
        if(!omen::natural(w.getBlock(x,y,top,z).blockType()) || w.getBlock(x,y,top+1,z).blockType()!=BlockAir ||
           w.getBlock(x,y,top+2,z).blockType()!=BlockAir || inTown(w,x,y))continue;
        out=Point(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1));
        return true;
    }
    return false;
}
Creature *bring(World &w,long long id,const Walker &k,int kind,int role,int level,const Point &feet,float despawn) {
    Spawn s;
    s.race=k.race;s.level=(std::max)(1,level);
    s.classType=k.hostility==HostilityEnemy?ClassWarrior:ClassNone;
    fillAppearance(s.race,s.appearance,nullptr);w.equip(&s,false);
    auto *c=new Creature(id);c->reset();
    auto &d=c->m_entityData;
    d.race=s.race;d.classType=s.classType;d.appearance=s.appearance;d.equipment=s.equipment;d.multipliers=s.multipliers;
    d.appearance.size*=k.scale;d.appearance.chestScale*=k.scale;d.appearance.headScale*=k.scale;
    d.level=s.level;d.hostilityType=static_cast<unsigned char>(k.hostility);
    d.questZone={int(feet[0]),int(feet[1]),Tag|((kind&15)<<4)|role};
    d.position=feet;d.position[2]+=Fixed(d.appearance.size[2]*.5f);d.origin=d.position;
    d.spawnSlot={int(feet[0])/256,int(feet[1])/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
    strncpy_s(d.name,k.name,_TRUNCATE);
    if(role==Heart && k.hostility==HostilityEnemy)d.multipliers.hp*=3.f;
    d.hp=c->maxHP();
    c->m_despawnDistance=despawn;
    if(k.hostility!=HostilityAttackableObject) {
        auto *b=new SequentialBehavior();
        if(k.hostility==HostilityEnemy)b->m_behaviors.push_back(new CombatBehavior(20.f));
        b->m_behaviors.push_back(new LookAtPlayerBehavior());
        // 2.2.39: the Lamplighter moves only as he leads (lamplighter()), and a
        // fallen traveler's echo (slot 100) keeps by its stone.
        if(!(kind==Fog && role==Heart) && !(role==Echo && (id&255)==100))b->m_behaviors.push_back(new RandomWalkBehavior());
        c->m_behavior=b;
    }
    w.m_creatures[id]=c;
    ledger(w).spawned.insert(id);ledger(w).live.push_back(id);
    return c;
}
Item keepsake(int kind,int level) {
    Item item;
    item.category=ItemCategoryNeck;item.id=0;
    item.material=(kind==Eclipse || kind==Meteor || kind==Flowers || kind==Bloom || kind==Fog)?ItemMaterialGold:ItemMaterialSilver;
    item.modifier=int(KeepsakeMark)+kind;item.rarity=4;item.level=short((std::max)(1,level));
    return item;
}
std::string claimKey(const Creature &p){return traveler::key("nova/wonders/v1/claims/",p.m_legacySeal.data());}
// The claims are read once a day per traveler and kept beside the database.
constexpr int LegacyClaims=10; // kinds before the charged storm and the fog night
bool readClaims(World &w,const Creature &p,int (&claims)[Count],bool fresh=false) {
    const auto key=claimKey(p);
    if(key.empty())return false;
    auto &cache=ledger(w).claims;
    auto entry=cache.find(key);
    if(!fresh && entry!=cache.end() && entry->second.day==w.m_day) {
        std::copy(entry->second.kinds,entry->second.kinds+Count,claims);return true;
    }
    for(auto &c:claims)c=-1000;
    BytesIO data;bool found=false;
    if(!w.m_database.readOptional(key,data,found))return false;
    if(found && data.size()==int(sizeof(claims)))data.read(claims,sizeof(claims));
    else if(found && data.size()==int(sizeof(int))*LegacyClaims)data.read(claims,int(sizeof(int))*LegacyClaims); // 2.2.5-2.2.38
    else if(found)return false;
    for(auto value:claims)if(value< -1 && value!= -1000)return false;
    auto &cached=cache[key];cached.day=w.m_day;std::copy(claims,claims+Count,cached.kinds);
    return true;
}
// One keepsake for each occurrence a traveler actually reaches. Song-opened
// star vaults give their prism only to someone who has never held one.
bool grant(World &w,Creature &p,int kind,int day,const Point &at,std::set<Zone*> *changed,ServerUpdates *out,bool firstOnly=false) {
    if(w.m_client || !w.m_database.isOpen() || p.m_entityData.hostilityType!=HostilityPlayer || p.m_entityData.hp<=0)return false;
    int claims[Count];
    if(!readClaims(w,p,claims))return false;
    if(firstOnly?claims[kind]!=-1000:claims[kind]==day)return false;
    std::set<Zone*> staged;
    bool wasDirty=false;
    const auto key=claimKey(p);
    const bool saved=w.m_database.writeAtomically([&] {
        if(!readClaims(w,p,claims,true) || (firstOnly?claims[kind]!=-1000:claims[kind]==day))return false;
        claims[kind]=day;
        w.dropReservedItem(keepsake(kind,p.m_entityData.level),at,0.f,1.f,&staged,&p,true);
        if(staged.empty())return false;
        auto *zone=*staged.begin();wasDirty=zone->m_modified;zone->m_modified=true;
        return w.saveZone(zone) && w.m_database.write(key,reinterpret_cast<const char*>(claims),sizeof(claims));
    });
    if(!saved) {
        if(!staged.empty()){auto *zone=*staged.begin();zone->m_items.pop_back();zone->m_modified=wasDirty;}
        return false;
    }
    auto &cached=ledger(w).claims[key];cached.day=w.m_day;std::copy(claims,claims+Count,cached.kinds);
    if(changed)changed->insert(*staged.begin());
    const auto landing=(*staged.begin())->m_items.back().position;
    if(out) {
        ServerUpdates::SoundPacket bell;bell.sound=SoundMagic0256;bell.position=landing;bell.pitch=1.32f;bell.volume=.42f;
        out->sounds.push_back(bell);
        ServerUpdates::ParticlePacket burst;burst.type=ParticleGlow;burst.position=landing+Point(0,0,.6f);
        const auto &tone=kind==RedMoon?ambientOf[RedMoon].glow:heartOf[kind].name?heartOf[kind].glow:ambientOf[kind].glow;
        burst.color={tone[0],tone[1],tone[2],.9f};burst.count=18;burst.spread=1.1f;burst.size=.18f;burst.acceleration={0,0,.8f};
        out->particles.push_back(burst);
    }
    return true;
}
// A passenger must stay with this hull from its slip to its outer sounding.
// Its actual position lags the sky clock slightly while the boat settles.
bool rodeToSounding(Ledger &book,const Zone::Airship &ship,const Creature &p,const omen::Window &sky,int night) {
    const int minute=(sky.minute+1440-1150)%1440;
    const float phase=float(minute%75)+sky.fraction;
    const int journey=minute/75+(phase>=71.f?1:0);
    const auto route=plasma::Vector<3,float>(ship.destination-ship.home);
    const auto offset=plasma::Vector<3,float>(ship.currentPosition-ship.home);
    const float length=route.squaredLength();
    if(length<1.f || !ship.riders.count(p.m_id) || sky.kind!=omen::Phantom ||
       p.m_entityData.hostilityType!=HostilityPlayer || p.m_entityData.hp<=0 ||
       p.m_legacySeal==traveler::Seal{})return false;
    const float progress=(offset[0]*route[0]+offset[1]*route[1]+offset[2]*route[2])/length;
    auto entry=book.passengers.find(p.m_id);
    if(entry!=book.passengers.end()) {
        const auto &last=entry->second;
        if(last.hull!=ship.id || last.night!=night || last.journey!=journey ||
           last.traveler!=p.m_legacySeal || book.tick-last.seen>1u ||
           progress+.04f<last.farthest || progress>last.farthest+.28f) {
            book.passengers.erase(entry);entry=book.passengers.end();
        }
    }
    if(entry==book.passengers.end()) {
        if(progress<-.03f || progress>.025f || (phase>7.f && phase<71.f))return false;
        entry=book.passengers.emplace(p.m_id,FerryPassage{ship.id,p.m_legacySeal,night,journey,book.tick}).first;
    }
    auto &ride=entry->second;
    ride.seen=book.tick;
    ride.farthest=(std::max)(ride.farthest,progress);
    if(progress>=.39f && progress<=.71f)ride.reachedMiddle=true;
    return !ride.arrived && ride.reachedMiddle && progress>=.975f && phase>=29.f && phase<=42.f;
}
void publish(std::set<Zone*> &changed,ServerUpdates &out) {
    for(auto *z:changed){z->m_modified=true;out.items.emplace_back(*z);}
}
// 2.2.39 the great falls of a meteor night (sky::greatFall). Where one lands in
// open country it opens a crater: a scorched bowl, a ring of thrown earth and,
// down a short shaft, a glass-walled hollow round the fallen star itself, with
// lodes of star-metal in its walls. By dawn the glass has cooled and crumbled
// and the ground is whole again. The host keeps every block it replaced in the
// database first (nova/starfall/v1/<x>_<y>) and lists the craters not yet
// healed (nova/starfall/v1/open); its own block changes carry the day, so a
// crater the host never got to heal is gone from the zone's journal within
// SavedZoneDays anyway.
struct Crater {
    int night=-1,x=0,y=0,top=0;
    bool carved=false,healed=false,known=false;
    std::vector<Zone::CubeChange> original;
};
struct Starfall { bool read=false; std::map<long long,Crater> sites; const World *world=nullptr; long long seed=0; std::string name; };
Starfall &starfall(){static Starfall s;return s;}
long long siteKey(int x,int y){return (static_cast<long long>(x)<<32)|unsigned(y);}
std::string craterKey(int x,int y){return "nova/starfall/v1/"+std::to_string(x)+"_"+std::to_string(y);}
const char *const OpenCraters="nova/starfall/v1/open";
void writeOpen(World &w) {
    std::vector<int> list;
    for(const auto &e:starfall().sites)
        if(e.second.carved && !e.second.healed){list.push_back(e.second.x);list.push_back(e.second.y);list.push_back(e.second.night);}
    const int count=int(list.size()/3);
    if(!count){w.m_database.erase(OpenCraters);return;}
    BytesIO data;data.write(&count,sizeof(count));data.write(list.data(),int(sizeof(int)*list.size()));
    w.m_database.write(OpenCraters,data);
}
void readOpen(World &w) {
    auto &book=starfall();
    if(book.read || !w.m_database.isOpen())return;
    book.read=true;
    BytesIO data;bool found=false;
    if(!w.m_database.readOptional(OpenCraters,data,found) || !found || data.size()<int(sizeof(int)))return;
    int count=0;data.read(&count,sizeof(count));
    if(count<0 || count>4096 || data.size()!=int(sizeof(int))*(1+3*count))return;
    for(int i=0;i<count;++i) {
        int v[3];data.read(v,sizeof(v));
        Crater c;c.x=v[0];c.y=v[1];c.night=v[2];c.carved=true;
        book.sites[siteKey(c.x,c.y)]=c;
    }
}
bool recallCrater(World &w,Crater &c) {
    if(c.known)return true;
    BytesIO data;bool found=false;
    if(!w.m_database.readOptional(craterKey(c.x,c.y),data,found))return false;
    c.known=true;c.original.clear();
    if(!found || data.size()<int(3*sizeof(int)))return true;
    int night=0,top=0,count=0;
    data.read(&night,sizeof(night));data.read(&top,sizeof(top));data.read(&count,sizeof(count));
    if(count<0 || count>8192 || data.size()!=int(3*sizeof(int)+sizeof(Zone::CubeChange)*size_t(count)))return true;
    c.original.resize(size_t(count));c.top=top;
    if(count)data.read(c.original.data(),int(sizeof(Zone::CubeChange))*count);
    return true;
}
bool carveCrater(World &w,Zone &zone,Crater &c,ServerUpdates &out) {
    std::vector<Zone::CubeChange> was,now;
    const int x0=c.x,y0=c.y,top=c.top,floor=top-11;
    const unsigned grain=wollay::landHash(unsigned(w.m_generationSeed)^0x63726174u,x0,y0);
    const unsigned char in=static_cast<unsigned char>(1<<BlockFlagInterior);
    const Block hollow(plasma::Vector<3,unsigned char>(28,32,46),static_cast<unsigned char>(BlockAir|in));
    const Block open(plasma::Vector<3,unsigned char>(0,0,0),BlockAir);
    auto put=[&](int x,int y,int z,const Block &b) {
        Zone::CubeChange a;a.position={x,y,z};a.block=w.getBlock(x,y,z,&zone);a.day=w.m_day;
        Zone::CubeChange n=a;n.block=b;
        was.push_back(a);now.push_back(n);
    };
    using C=plasma::Vector<3,unsigned char>;
    // The bowl, its scorched floor with a few seams still hot, and the thrown rim.
    for(int dy=-9;dy<=9;++dy)for(int dx=-9;dx<=9;++dx) {
        const float r=std::sqrt(float(dx*dx+dy*dy));
        if(r>8.6f)continue;
        const int x=x0+dx,y=y0+dy,ground=surfaceAt(w,x,y);
        if(ground<=-3000)continue;
        const unsigned g=wollay::landHash(grain,dx,dy);
        const unsigned char speck=static_cast<unsigned char>(g%9u);
        if(r<=6.f) {
            const int depth=(std::max)(1,int(std::lround(3.4f*(1.f-r*r/42.25f))));
            const int bed=ground-depth;
            for(int z=bed+1;z<=ground;++z)put(x,y,z,open);
            Block b(C(56+speck,48+speck,50+speck),BlockRock);
            if(r<2.6f)b=Block(C(62+speck,72+speck,108+speck),BlockRock);
            else if(g%7u==0 && r<4.6f)b=Block(C(255,136,46),13);
            put(x,y,bed,b);
        } else if(r<=7.4f || g%3u==0) {
            put(x,y,ground,Block(C(66+speck,56+speck,50+speck),BlockGround));
            put(x,y,ground+1,Block(C(104+speck,90+speck,74+speck),BlockGround));
        } else put(x,y,ground,Block(C(78+speck,68+speck,58+speck),BlockGround));
    }
    // The hollow: fused glass round the stone, flecked with cold light.
    for(int dy=-4;dy<=4;++dy)for(int dx=-4;dx<=4;++dx)for(int z=floor;z<=floor+6;++z) {
        const bool shell=std::abs(dx)==4 || std::abs(dy)==4 || z==floor || z==floor+6;
        if(!shell){put(x0+dx,y0+dy,z,hollow);continue;}
        const unsigned g=wollay::landHash(grain^0x5157u,dx*16+dy,z-floor);
        const unsigned char tone=static_cast<unsigned char>(g%7u);
        Block b(C(44+tone,50+tone,76+tone+g%3u),static_cast<unsigned char>(BlockRock|in));
        if(g%11u==0)b=Block(C(140,190,255),static_cast<unsigned char>(13|in));
        else if(z==floor && g%5u==0)b=Block(C(88,128,196),static_cast<unsigned char>(13|in));
        put(x0+dx,y0+dy,z,b);
    }
    // The fallen star, glowing on the hollow's floor under the shaft.
    for(int dx=0;dx<=1;++dx)for(int dy=0;dy<=1;++dy) {
        put(x0+dx,y0+dy,floor+1,Block(C(255,224,148),static_cast<unsigned char>(13|in)));
        for(int z=floor+6;z<=top-3;++z)put(x0+dx,y0+dy,z,hollow);
    }
    // Keep what was there before touching anything.
    BytesIO record;const int count=int(was.size());
    record.write(&c.night,sizeof(c.night));record.write(&c.top,sizeof(c.top));record.write(&count,sizeof(count));
    record.write(was.data(),int(sizeof(Zone::CubeChange))*count);
    if(!w.m_database.write(craterKey(c.x,c.y),record))return false;
    c.original=std::move(was);c.known=true;c.carved=true;c.healed=false; // a spot reused by a later night heals again
    writeOpen(w);
    for(const auto &n:now) {
        w.setBlock(n.position[0],n.position[1],n.position[2],n.block,&zone);
        out.blocks.push_back(n);
    }
    w.removeUnsupportedPlants(x0-10,y0-10,x0+10,y0+10);
    zone.m_modified=true;
    // The strike: thrown earth, embers and a deep blast for anyone near.
    const Point at(Fixed(x0)+1.f,Fixed(y0)+1.f,Fixed(top+1));
    ServerUpdates::ParticlePacket earth;earth.type=ParticleLitCube;earth.position=at;earth.count=34;earth.spread=3.2f;
    earth.size=.28f;earth.color={.42f,.35f,.28f,1.f};earth.acceleration={0,0,-9.f};out.particles.push_back(earth);
    ServerUpdates::ParticlePacket embers;embers.type=ParticleGlow;embers.position=at;embers.count=26;embers.spread=2.6f;
    embers.size=.20f;embers.color={1.f,.58f,.24f,.92f};embers.acceleration={0,0,1.1f};out.particles.push_back(embers);
    ServerUpdates::SoundPacket blast;blast.sound=SoundExplosion;blast.position=at;blast.pitch=.42f;blast.volume=1.f;
    out.sounds.push_back(blast);
    return true;
}
void healCrater(World &w,Zone &zone,Crater &c,std::set<Zone*> &changed,ServerUpdates &out) {
    for(auto it=c.original.rbegin();it!=c.original.rend();++it) {
        Zone::CubeChange back=*it;back.day=w.m_day;
        w.setBlock(back.position[0],back.position[1],back.position[2],back.block,&zone);
        out.blocks.push_back(back);
    }
    // Star-metal nobody carried off crumbles with the glass.
    bool removed=false;
    for(auto it=zone.m_items.begin();it!=zone.m_items.end();) {
        const auto &q=it->position;
        if(sky::relicIndex(it->item)>=0 && std::abs(int(q[0])-c.x)<=10 && std::abs(int(q[1])-c.y)<=10 && int(q[2])<=c.top+4)
            {it=zone.m_items.erase(it);removed=true;}
        else ++it;
    }
    if(removed)changed.insert(&zone);
    if(!c.original.empty()) {
        const Point at(Fixed(c.x)+1.f,Fixed(c.y)+1.f,Fixed(c.top+1));
        ServerUpdates::ParticlePacket dust;dust.type=ParticleLitCube;dust.position=at;dust.count=18;dust.spread=4.f;
        dust.size=.16f;dust.color={.46f,.47f,.52f,1.f};dust.acceleration={0,0,-4.f};out.particles.push_back(dust);
        ServerUpdates::SoundPacket crumble;crumble.sound=SoundDestroy2;crumble.position=at;crumble.pitch=.62f;crumble.volume=.45f;
        out.sounds.push_back(crumble);
    }
    zone.m_modified=true;
    c.healed=true;c.original.clear();c.original.shrink_to_fit();
    w.m_database.erase(craterKey(c.x,c.y));
    writeOpen(w);
}
// A fallen star's warden keeps to the crater's bowl rather than the open country.
bool craterWarden(World &w,const Point &closest,int day,Point &feet) {
    for(const auto &e:starfall().sites) {
        const Crater &c=e.second;
        if(!c.carved || c.healed || c.night!=day)continue;
        if(std::abs(c.x-int(closest[0]))>220 || std::abs(c.y-int(closest[1]))>220)continue;
        const int ground=surfaceAt(w,c.x,c.y+4);
        if(ground<=-3000)continue;
        feet=Point(Fixed(c.x)+.5f,Fixed(c.y+4)+.5f,Fixed(ground+1));
        return true;
    }
    return false;
}
// Walkers for one traveler. A wave lasts half an hour of game time.
void tendWalkers(World &w,Creature &p,int kind,int day,float strength,const Point *site,ServerUpdates &out) {
    const auto &pos=p.m_entityData.position;
    if(!outdoors(w,p))return;
    if(site && plasma::Vector<3,float>(*site-pos).squaredLength()>190.f*190.f)return;
    const unsigned seal=traveler::stamp(p.m_legacySeal.data());
    const int wave=(w.m_time/60000)/30;
    const auto &walker=ambientOf[kind];
    const int level=p.m_entityData.level+walker.levelDelta;
    // A new wave only tops the company up: never more than one wave's worth about a traveler.
    int about=0;
    for(auto id:ledger(w).live) {
        const auto *c=w.creatureByID(id);
        if(c && roleOf(c->m_entityData.questZone[2])==Ambient && kindOf(c->m_entityData.questZone[2])==kind &&
           plasma::Vector<3,float>(c->m_entityData.position-pos).squaredLength()<120.f*120.f)++about;
    }
    if(kind!=Ferry)for(int slot=0;slot<walker.count && about<walker.count;++slot) {
        const long long id=actorId(kind,seal,day,wave*4+slot);
        if(ledger(w).spawned.count(id) || w.creatureByID(id))continue;
        Point feet;
        // Never at the edge of sight: a walker arrives behind the next rise.
        if(!placeNear(w,site && kind!=Flowers?*site:pos,unsigned(id^(id>>29)),site && kind!=Flowers?8.f:28.f,site && kind!=Flowers?30.f:42.f,
                      kind==HollowMoon,feet)) {ledger(w).spawned.insert(id);continue;}
        bring(w,id,walker,kind,Ambient,level,feet,92.f);
        break; // One arrival per half second keeps a wave from appearing at once.
    }
    const auto &heart=heartOf[kind];
    if(!heart.name || kind==Flowers || kind==Storm || strength<.5f || !roams(kind))return;
    // A fog night lifts at 04:30, after the 04:00 occurrence change: no second Lamplighter then.
    if(kind==Fog && w.m_time>=4*60*60000 && w.m_time<5*60*60000)return;
    const long long id=actorId(kind,seal,day,255);
    if(w.creatureByID(id) || !w.m_database.isOpen())return;
    int claims[Count];
    if(!readClaims(w,p,claims) || claims[kind]==day)return;
    Point feet;
    if(kind==Meteor && craterWarden(w,pos,day,feet)) {
        bring(w,id,heart,kind,Heart,p.m_entityData.level+heart.levelDelta,feet,150.f);
        return;
    }
    if(placeNear(w,pos,unsigned(id^w.m_clock),40.f,56.f,false,feet))
        bring(w,id,heart,kind,Heart,p.m_entityData.level+heart.levelDelta,feet,120.f);
}
// The vault's stones keep one phrase. On a clear night they hum it, slowly,
// to anyone standing at the barrow; answered on a pipe, they sing it back a
// fifth above and the door opens.
const float melodies[][4]={{.75f,.94f,1.12f,.94f},{.8f,1.f,.9f,1.2f},{.7f,.84f,.94f,.7f},{.88f,1.05f,.93f,1.18f}};
void vaultHum(World &w,Zone &z,const std::list<Creature*> &players,ServerUpdates &out) {
    auto &f=z.m_skyFeature;
    if(f.kind!=sky::Site::StarVault || !w.m_livingGeography)return;
    const int minute=w.m_time/60000;
    if(minute<18*60 && minute>=5*60)return;
    const int song=sky::vaultSong(unsigned(w.m_generationSeed),f);
    auto &answering=ledger(w).answering;
    const long long site=(static_cast<long long>(f.x)<<32)|unsigned(f.y);
    const Point door(Fixed(f.x)+.5f,Fixed(f.y-4)+.5f,Fixed(f.z+3));
    bool listener=false;
    for(auto *p:players) {
        const auto &q=p->m_entityData.position;
        if(std::abs(int(q[0])-f.x)>18 || std::abs(int(q[1])-f.y)>18 || std::abs(int(q[2])-f.z)>9 || p->m_entityData.hp<=0)continue;
        listener=true;
        const int since=w.getClock()-p->m_travelSongStart;
        if(p->m_travelHasPlayed && p->m_travelMelody==song && since>=0 && since<900) {
            auto it=answering.find(site);
            if(it==answering.end() || w.getClock()-it->second>6000)answering[site]=w.getClock()+900;
        }
    }
    auto it=answering.find(site);
    if(it!=answering.end()) {
        const int beat=(w.getClock()-it->second)/500;
        if(beat>=0 && beat<4) {
            ServerUpdates::SoundPacket note;note.sound=wollay::FieldReedNote;note.position=door;
            note.pitch=melodies[song][beat]*1.5f;note.volume=.34f;out.sounds.push_back(note);
            ServerUpdates::ParticlePacket ribbon;ribbon.type=ParticleGlow;ribbon.count=5;ribbon.size=.16f;ribbon.spread=.6f;
            ribbon.position=door+Point(Fixed(-2+beat),0,Fixed(1+beat/2));
            ribbon.color={.45f+.12f*beat,.95f-.1f*beat,.80f,.85f};ribbon.acceleration={0,0,.9f};out.particles.push_back(ribbon);
            return;
        }
        if(beat>=4)answering.erase(it);
    }
    if(!listener || (f.last&1))return;
    // The hum: four slow notes every forty seconds, low and quiet.
    const int phase=(w.getClock()%40000)/500;
    if(phase<4) {
        ServerUpdates::SoundPacket note;note.sound=wollay::FieldReedNote;note.position=door;
        note.pitch=melodies[song][phase]*.84f;note.volume=.15f;out.sounds.push_back(note);
        ServerUpdates::ParticlePacket mote;mote.type=ParticleGlow;mote.count=1;mote.size=.09f;mote.spread=.25f;
        mote.position=door;mote.color={.54f,.64f,1.f,.55f};mote.acceleration={0,0,.35f};out.particles.push_back(mote);
    }
}
// Bearing and a plain distance to a place, as a townsperson would give it.
std::wstring heading(int dx,int dy) {
    static const wchar_t *const ways[]={L"north",L"northeast",L"east",L"southeast",L"south",L"southwest",L"west",L"northwest"};
    const float d=std::sqrt(float(dx)*dx+float(dy)*dy);
    const wchar_t *span=d<700.f?L"not far":d<1600.f?L"a good walk":L"a long day's walk";
    return std::wstring(L", ")+span+L" to the "+ways[legends::bearing(dx,dy)];
}
// The nearest sector that keeps this omen's site, from the seed alone.
bool omenSite(unsigned seed,omen::Kind kind,int x,int y,int &dx,int &dy) {
    int best=1<<30;
    for(int sx=x/1024-3;sx<=x/1024+3;++sx)for(int sy=y/1024-3;sy<=y/1024+3;++sy) {
        if(sx<0 || sy<0)continue;
        const unsigned sector=wollay::landHash(seed^0x736561u,sx,sy);
        if(sector%5!=0 || omen::Kind(1+((sector>>8)%6))!=kind)continue;
        int zx=sx*4+2,zy=sy*4+2;
        if(kind!=omen::Flowers){zx=sx*4+int((sector>>14)&3);zy=sy*4+int((sector>>16)&3);}
        const int ex=zx*256+128-x,ey=zy*256+128-y,d=ex*ex/4+ey*ey/4;
        if(d<best){best=d;dx=ex;dy=ey;}
    }
    return best<(1<<30);
}
bool starVault(unsigned seed,int x,int y,int &dx,int &dy,int &song) {
    int best=1<<30;
    for(int zx=x/256-5;zx<=x/256+5;++zx)for(int zy=y/256-5;zy<=y/256+5;++zy) {
        if(zx<0 || zy<0)continue;
        const unsigned key=wollay::landHash(seed^0x515ad3u,zx,zy);
        if(key%11>2 || sky::Site(1+(key/11)%6)!=sky::Site::StarVault)continue;
        const int ex=zx*256+128-x,ey=zy*256+128-y,d=ex*ex/4+ey*ey/4;
        if(d<best){best=d;dx=ex;dy=ey;song=int(wollay::landHash(seed^0x534f4e47u,zx,zy)%4u);}
    }
    return best<(1<<30);
}
const wchar_t *const foretell[Count]={
    L"The tide tables say the sea goes out farther than it should tonight. The old folk call it the Hollow Moon.",
    L"My grandmother kept a count of the years. By her count the sun goes dark at midday today.",
    L"Mist is lying low in the hollows already. On nights like this the dead walk the old roads, and they mean no harm.",
    L"The swallows came in early. That's a sign of falling stars, if you believe the herders.",
    L"The bees are restless today. Somewhere the great tree is about to flower.",
    L"The sky over the north ridge went green at dusk last time it was this still. Watch tonight.",
    L"My uncle swore a ship with no crew puts out from the old slip on nights like this.",
    L"The wind keeps changing its mind. My mother said that's how the sky splits into stairs.",
    L"The meadows are humming. The flowers will walk today, mark my words.",
    L"The moon is rising the color of rust. Bar your door after dark.",
    L"The weathervane spins with no wind and the hair on my arms won't lie down. There's a charged storm coming this afternoon.",
    L"The cows came in on their own and the pond's gone flat as glass. Fog tonight, thick as wool."};
const wchar_t *const during[Count][2]={
    {L"The sea went out past the rocks. My brother found a shell as big as his head down there once.",
     L"Don't stay in the sea caves when the moon turns. The water comes back fast."},
    {L"Midday and dark as dusk. The shades come up out of the long shadows. Stay near the lamps.",
     L"A black stag walks the hills when the sun goes out. Hunters who brought one down never forgot it."},
    {L"Look at the mist on the road. If you see someone walking ahead of you, let them pass.",
     L"They say a bridge forms out of the mist on Veil nights. Whoever crosses it carries something back."},
    {L"Did you see that one? It came down behind the hills, burning.",
     L"Something walks where the stars fall. My cousin saw its eyes, red as coals."},
    {L"You can smell it from here. The great tree has flowered.",
     L"The blossom under the great tree heals more than the body. Take only what falls."},
    {L"Green light over the whole sky. The old barrows wake on nights like this.",
     L"Harts come down out of the high country when the lights are out. Pale ones. Don't hunt them."},
    {L"I heard the ferry bell. You hear it too? Nobody rings that bell.",
     L"The ghost ship takes passengers out to the far sounding and brings them back. Most of them."},
    {L"See the sky over there, split like glass? There's a stair of stone in the air under it.",
     L"Swifts ride the wind up the broken stair. If you can climb it, there's something at the top."},
    {L"Here they come, all the flowers walking. Follow the front and you'll find the queen bloom.",
     L"The bees follow the walking flowers. Where they gather thickest, something blooms that only blooms today."},
    {L"Red moon. The howlers are out. Keep your weapon in your hand.",
     L"Something walks under the red moon that isn't a wolf. It wears a man's shape. Don't follow it."},
    {L"See the violet in those clouds? That's no ordinary storm. Keep off the hilltops till it breaks.",
     L"When a storm comes charged like this, the lightning stays where it strikes. On the high ground it walks."},
    {L"I can't see the well from my own door. Don't go past the fences in this. Things walk in it that aren't there.",
     L"Some fog nights there's a light out past the fields. My grandfather followed it once. He'd never say where."}};
const wchar_t *const after[Count]={
    L"The sea came back in the night. There's weed on the high rocks still.",
    L"The sun came back. The chickens still won't lay.",
    L"The mist burned off at dawn. Someone left flowers on the old road.",
    L"Folk went out looking for the fallen stars this morning. Most came back with nothing but burnt grass.",
    L"The great tree is still dropping petals, they say. It won't flower again for a long while.",
    L"The barrow on the hill was humming all night during the lights. My dog wouldn't stop barking.",
    L"Someone heard the ferry bell again. My aunt says it means somebody crossed over.",
    L"The sky's mended. Those stones up there, though, I swear they're still floating.",
    L"The meadows look trampled, but nobody walked through them.",
    L"Two sheep gone in the night. Nobody's going out under that moon again soon.",
    L"The stones on the hilltop are fused to glass this morning. The storm walked up there all afternoon.",
    L"The fog's lifted. There were tracks in the dew right up to the fence, then nothing at all."};
const wchar_t *const veilWords[]={
    L"I used to cross this road to the orchard. It was light under the trees, even at night.",
    L"Is it already the Veil again? It feels like one night to me.",
    L"Walk with me. Hear those stones? My sister could tell which bank I was coming from.",
    L"There was a lamp at the far end, once. Somebody left it for me. I never found out who.",
    L"When the sun comes up I won't be here. Don't wait."};
const wchar_t *const passengerWords[]={
    L"Is this the ferry? I've been waiting a long while.",
    L"The ferryman takes no coin. Only the ones who stay aboard all the way out to the sounding.",
    L"The bell has a different voice over deep water. You'll hear it turn for home.",
    L"I had a ticket once. I think I lost it in the water."};
const wchar_t *const songNames[]={L"woodland",L"savanna",L"emberroot",L"marsh"};
const wchar_t *const songCountry[]={L"the green woods",L"the dry grass country",L"the dead lands",L"the marshes"};
// ---- 2.2.39 weather magic ------------------------------------------------
const Walker risenOf[2]={
    {RaceSkeleton,HostilityEnemy,"Restless Dead",1,1.f,{.85f,.22f,.18f,.50f},1},
    {RaceZombie,HostilityEnemy,"Grave-risen",1,1.f,{.80f,.26f,.20f,.50f},1}};
const Walker echoOf[2]={
    {RaceUndeadMale,HostilityFriendlyNpc,"Faded Villager",0,1.f,{.55f,.85f,.92f,.70f},1},
    {RaceUndeadFemale,HostilityFriendlyNpc,"Faded Villager",0,1.f,{.55f,.85f,.92f,.70f},1}};
const Walker lodeWalker={RaceSilverDeposit,HostilityAttackableObject,"Star-metal Lode",0,.85f,{.62f,.80f,1.f,.80f},1};
constexpr int LegacyEchoSlot=100;
// The tone a walker's glow takes (step's glow tick).
const float *glowOf(int tag) {
    static const float lode[4]={.62f,.80f,1.f,.75f};
    const int k=kindOf(tag),role=roleOf(tag);
    if(role==Lode)return lode;
    if(role==Risen)return risenOf[0].glow;
    return role==Heart?heartOf[k].glow:ambientOf[k].glow;
}
// Phantom places: their ground, read once when their zone is first near.
bool phantomAt(World &w,Phantom &p,int reach) {
    auto &cache=ledger(w).sites;
    const long long key=siteKey(p.x,p.y)^(static_cast<long long>(reach)<<60);
    auto it=cache.find(key);
    if(it!=cache.end()){p.z=it->second.z;return it->second.ok;}
    if(!w.zone(p.x/256,p.y/256))return false;
    if(cache.size()>512)cache.clear();
    SiteGround g;g.ok=phantomGround(w,p,reach);g.z=p.z;cache[key]=g;
    return g.ok;
}
// Charged storm: the high ground near a traveler, walked up to its crown.
bool summit(World &w,const Point &from,unsigned h,Point &out,int &rise) {
    const int fx=int(from[0]),fy=int(from[1]);
    const int base=surfaceAt(w,fx,fy);
    rise=-1;
    if(base<=-3000)return false;
    static constexpr int around[8][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}};
    for(int i=0;i<12;++i) {
        const unsigned k=wollay::landHash(h,i,0x73756d);
        const float turn=float(k%360u)*.0174533f,reach=45.f+float((k>>9)%96u);
        int x=fx+int(std::lround(std::cos(turn)*reach)),y=fy+int(std::lround(std::sin(turn)*reach));
        int top=surfaceAt(w,x,y);
        if(top<=-3000)continue;
        for(int step=0;step<8;++step) {
            int bx=x,by=y,bt=top;
            for(const auto &d:around) {
                const int t=surfaceAt(w,x+d[0]*4,y+d[1]*4);
                if(t>bt){bt=t;bx=x+d[0]*4;by=y+d[1]*4;}
            }
            if(bt==top)break;
            x=bx;y=by;top=bt;
        }
        if(top-base<12 || top<20 || top-base<=rise || inTown(w,x,y))continue;
        auto *z=w.zone(x/256,y/256);
        if(!z || !omen::natural(w.getBlock(x,y,top,z).blockType()) || w.getBlock(x,y,top+1,z).blockType()!=BlockAir ||
           w.getBlock(x,y,top+2,z).blockType()!=BlockAir)continue;
        bool taken=false;
        for(auto id:ledger(w).live) {
            const auto *c=w.creatureByID(id);
            if(c && kindOf(c->m_entityData.questZone[2])==Storm && std::abs(int(c->m_entityData.position[0])-x)<10 &&
               std::abs(int(c->m_entityData.position[1])-y)<10){taken=true;break;}
        }
        if(taken)continue;
        rise=top-base;out=Point(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1));
    }
    return rise>=12;
}
void stormArrival(const Point &at,bool heart,ServerUpdates &out) {
    ServerUpdates::ParticlePacket bolt;bolt.type=ParticleGlow;bolt.count=3;bolt.spread=.25f;bolt.size=heart?.36f:.28f;
    bolt.acceleration={0,0,0};bolt.color={.82f,.74f,1.f,.95f};
    for(int h=0;h<30;h+=3) {
        bolt.position=at+Point(Fixed(float((h*7)%5-2)*.3f),Fixed(float((h*11)%5-2)*.3f),Fixed(h));
        out.particles.push_back(bolt);
    }
    ServerUpdates::ParticlePacket ring;ring.type=ParticleGlow;ring.count=heart?28:16;ring.spread=1.6f;ring.size=.2f;
    ring.position=at+Point(0,0,.4f);ring.color={.66f,.58f,1.f,.85f};ring.acceleration={0,0,.5f};out.particles.push_back(ring);
    ServerUpdates::ParticlePacket chips;chips.type=ParticleLitCube;chips.count=10;chips.spread=1.2f;chips.size=.16f;
    chips.position=at;chips.color={.40f,.38f,.44f,1.f};chips.acceleration={0,0,-9.f};out.particles.push_back(chips);
    ServerUpdates::SoundPacket crack;crack.sound=SoundExplosion;crack.position=at;crack.pitch=heart?.40f:.50f;crack.volume=.85f;
    out.sounds.push_back(crack);
    ServerUpdates::SoundPacket hum;hum.sound=SoundMagic0256;hum.position=at;hum.pitch=.46f;hum.volume=.40f;out.sounds.push_back(hum);
}
// A charged storm calls an elemental down onto a summit near each traveler in
// the open, a new summit every six game minutes while the storm is strong, at
// most three about anyone. The first that lands on high ground at full storm
// is the Thunderhead, once per storm for each traveler who has not bested it.
void stormStep(World &w,const std::list<Creature*> &players,int kind,int day,float strength,ServerUpdates &out) {
    if(kind!=Storm || !w.m_livingGeography || strength<.45f)return;
    const int wave=(std::min)(239,(w.m_time/60000)/6);
    for(auto *p:players) {
        if(p->m_entityData.hp<=0 || !outdoors(w,*p))continue;
        const auto &pos=p->m_entityData.position;
        const unsigned seal=traveler::stamp(p->m_legacySeal.data());
        const long long id=actorId(Storm,seal,day,wave);
        if(ledger(w).spawned.count(id))continue;
        ledger(w).spawned.insert(id);
        int about=0;
        for(auto other:ledger(w).live) {
            const auto *c=w.creatureByID(other);
            if(c && kindOf(c->m_entityData.questZone[2])==Storm &&
               plasma::Vector<3,float>(c->m_entityData.position-pos).squaredLength()<180.f*180.f)++about;
        }
        if(about>=3)continue;
        Point top;int rise=0;
        if(!summit(w,pos,unsigned(id^(id>>31)),top,rise))continue;
        const long long hid=actorId(Storm,seal,day,255);
        bool heart=false;
        if(strength>=.7f && rise>=18 && !w.creatureByID(hid) && !ledger(w).spawned.count(hid) && w.m_database.isOpen()) {
            int claims[Count];
            heart=readClaims(w,*p,claims) && claims[Storm]!=day;
        }
        if(heart)bring(w,hid,heartOf[Storm],Storm,Heart,p->m_entityData.level+heartOf[Storm].levelDelta,top,160.f);
        else bring(w,id,ambientOf[Storm],Storm,Ambient,p->m_entityData.level+ambientOf[Storm].levelDelta,top,160.f);
        stormArrival(top,heart,out);
    }
}
// Fog: a breath of mist where something thins out or gathers again.
void puff(const Point &at,ServerUpdates &out,float volume) {
    ServerUpdates::ParticlePacket mist;mist.type=ParticleGlow;mist.count=10;mist.spread=1.1f;mist.size=.42f;
    mist.position=at;mist.color={.60f,.64f,.68f,.28f};mist.acceleration={0,0,.25f};out.particles.push_back(mist);
    if(volume>0.f) {
        ServerUpdates::SoundPacket hush;hush.sound=SoundSwirl;hush.position=at;hush.pitch=.55f;hush.volume=volume;
        out.sounds.push_back(hush);
    }
}
// The Lamplighter waits at the edge of the fog with his light. Followed, he
// walks on ahead, a little slower than a running traveler, for a good way;
// whoever reaches him finds only his keepsake where the light went out.
void lamplighter(World &w,Creature &c,const std::list<Creature*> &players,int day,std::set<Zone*> &changed,ServerUpdates &out) {
    auto &e=c.m_entityData;
    if((w.m_clock/500)%2==0) {
        ServerUpdates::ParticlePacket lamp;lamp.type=ParticleGlow;lamp.count=2;lamp.spread=.12f;lamp.size=.22f;
        lamp.position=e.position+Point(Fixed(.45f),0,Fixed(e.appearance.size[2]*.12f));
        lamp.color={1.f,.80f,.45f,.92f};lamp.acceleration={0,0,.2f};out.particles.push_back(lamp);
    }
    Creature *closest=nullptr;float best=1e12f;
    for(auto *p:players) {
        if(p->m_entityData.hp<=0)continue;
        const float d=plasma::Vector<3,float>(p->m_entityData.position-e.position).squaredLength();
        if(d<best){best=d;closest=p;}
    }
    if(!closest)return;
    const float d=std::sqrt(best);
    if(d<3.5f) {
        auto feet=e.position;feet[2]-=Fixed(e.appearance.size[2]*.5f);
        grant(w,*closest,Fog,day,feet,&changed,&out);
        puff(e.position,out,.30f);
        c.m_despawnDistance=-20.f; // the sweep takes him at once
        return;
    }
    auto &led=ledger(w).led;
    if(led.size()>64)led.clear(); // before taking the reference below (clear would leave it dangling)
    float &walked=led[c.m_id];
    if(d>26.f || walked>=96.f)return;
    const unsigned h=wollay::landHash(unsigned(c.m_id),int(walked)/24,0x6c616d70);
    float turn=std::atan2(float(e.position[1]-closest->m_entityData.position[1]),float(e.position[0]-closest->m_entityData.position[0]));
    turn+=(float(h%61u)-30.f)*.0174533f;
    for(int tries=0;tries<4;++tries,turn+=.9f) {
        const int x=int(e.position[0]+Fixed(std::cos(turn)*1.25f)),y=int(e.position[1]+Fixed(std::sin(turn)*1.25f));
        const int top=surfaceAt(w,x,y);
        const int feet=int(e.position[2]-Fixed(e.appearance.size[2]*.5f));
        if(top<1 || top+1-feet>2 || feet-(top+1)>3 || inTown(w,x,y))continue;
        e.position[0]+=Fixed(std::cos(turn)*1.25f);e.position[1]+=Fixed(std::sin(turn)*1.25f);
        e.position[2]=Fixed(top+1)+Fixed(e.appearance.size[2]*.5f);e.origin=e.position;
        walked+=1.25f;
        break;
    }
}
// A fog stalker thins into the fog in its window (WonderNights.h) and stands
// somewhere else near the nearest traveler when it gathers again.
void fogStep(World &w,const std::list<Creature*> &players,int day,std::set<Zone*> &changed,ServerUpdates &out) {
    if(!w.m_livingGeography || fogStrength(unsigned(w.m_generationSeed),w.m_day,w.m_time)<.12f)return;
    auto &moved=ledger(w).moved;
    if(moved.size()>256)moved.clear();
    auto &live=ledger(w).live;
    for(size_t i=0;i<live.size();++i) {
        const long long id=live[i];
        auto *c=w.creatureByID(id);
        if(!c || c->m_entityData.hp<=0)continue;
        const int tag=c->m_entityData.questZone[2];
        if(!actor(tag) || kindOf(tag)!=Fog)continue;
        if(roleOf(tag)==Heart){lamplighter(w,*c,players,day,changed,out);continue;}
        int cycle=0;
        if(!fadeWindow(id,w.m_time,&cycle))continue;
        int &last=moved[id];
        if(last==cycle+1)continue;
        last=cycle+1;
        auto &e=c->m_entityData;
        const Creature *closest=nullptr;float best=70.f*70.f;
        for(auto *p:players) {
            if(p->m_entityData.hp<=0)continue;
            const float d=plasma::Vector<3,float>(p->m_entityData.position-e.position).squaredLength();
            if(d<best){best=d;closest=p;}
        }
        puff(e.position,out,closest?.22f:0.f);
        if(!closest)continue;
        Point to;
        if(!placeNear(w,closest->m_entityData.position,unsigned(id^(id>>31))^(unsigned(cycle)*0x9e3779b9u),8.f,15.f,false,to))continue;
        e.position=to;e.position[2]+=Fixed(e.appearance.size[2]*.5f);e.origin=e.position;
        e.velocity={0,0,0};
        puff(e.position,out,0.f);
    }
}
// Red moon: the dead rise at old graveyards (the stairs under Alpha's
// catacombs) and old battlefields (its ruined castles) near a traveler, one
// every few seconds, at most four about a place and eight in a night. Undead
// that already walk show a dull red light in their eyes (they hit harder under
// this moon, World.cpp).
void rise(const Point &feet,bool zombie,ServerUpdates &out) {
    ServerUpdates::ParticlePacket soil;soil.type=ParticleLitCube;soil.position=feet+Point(0,0,.3f);soil.count=12;soil.spread=.9f;
    soil.size=.16f;soil.color={.36f,.28f,.20f,1.f};soil.acceleration={0,0,-7.f};out.particles.push_back(soil);
    ServerUpdates::ParticlePacket glint;glint.type=ParticleGlow;glint.position=feet+Point(0,0,1.2f);glint.count=4;glint.spread=.5f;
    glint.size=.10f;glint.color={.95f,.22f,.16f,.80f};glint.acceleration={0,0,.6f};out.particles.push_back(glint);
    ServerUpdates::SoundPacket groan;groan.sound=zombie?SoundZombieGroan:SoundUndeadMaleGroan;groan.position=feet;
    groan.pitch=.74f;groan.volume=.50f;out.sounds.push_back(groan);
}
bool graveyard(const Region::Record *r) {
    return r && r->kind==Region::Record::SceneryCastle &&
           (r->style==Region::Record::DungeonCatacombs || r->style==Region::Record::DungeonRuins);
}
void graveStep(World &w,const std::list<Creature*> &players,int kind,int day,ServerUpdates &out) {
    if(kind!=RedMoon || !w.m_livingGeography)return;
    const unsigned beat=unsigned(w.m_clock/500);
    for(auto *p:players) {
        if(p->m_entityData.hp<=0 || !outdoors(w,*p))continue;
        const auto &q=p->m_entityData.position;
        const int px=int(q[0]),py=int(q[1]);
        const int rx=px/BlocksPerSceneryRecord,ry=py/BlocksPerSceneryRecord;
        for(int ax=rx-1;ax<=rx+1;++ax)for(int ay=ry-1;ay<=ry+1;++ay) {
            if(ax<0 || ay<0)continue;
            const auto *r=w.getRecord(ax,ay);
            if(!graveyard(r))continue;
            const int cx=int(r->center[0]),cy=int(r->center[1]);
            const float reach=r->radius+110.f;
            if(float(px-cx)*float(px-cx)+float(py-cy)*float(py-cy)>reach*reach)continue;
            const unsigned site=wollay::landHash(unsigned(cx),cy,0x67726176);
            if((beat+site)%5u!=0)continue;
            int up=0;
            for(auto id:ledger(w).live) {
                const auto *c=w.creatureByID(id);
                if(c && roleOf(c->m_entityData.questZone[2])==Risen && kindOf(c->m_entityData.questZone[2])==RedMoon &&
                   std::abs(int(c->m_entityData.position[0])-cx)<int(r->radius)+70 &&
                   std::abs(int(c->m_entityData.position[1])-cy)<int(r->radius)+70)++up;
            }
            if(up>=4)continue;
            const int ground=surfaceAt(w,cx,cy);
            if(ground<=-3000)continue;
            for(int slot=0;slot<8;++slot) {
                const long long id=actorId(RedMoon,site,day,16+slot);
                if(ledger(w).spawned.count(id) || w.creatureByID(id))continue;
                ledger(w).spawned.insert(id);
                Point feet;
                if(!placeNear(w,Point(Fixed(cx)+.5f,Fixed(cy)+.5f,Fixed(ground)),unsigned(id^(id>>27)),
                              r->radius*.35f+6.f,r->radius+26.f,false,feet))break;
                const bool zombie=slot%3==2;
                bring(w,id,risenOf[zombie?1:0],RedMoon,Risen,p->m_entityData.level+1,feet,110.f);
                rise(feet,zombie,out);
                break;
            }
        }
    }
    if(beat%3u!=1u)return;
    int shown=0;
    for(const auto &entry:w.m_creatures) {
        const Creature *c=entry.second;
        if(!c || c->m_entityData.hp<=0 || c->m_entityData.hostilityType!=HostilityEnemy)continue;
        const int race=c->m_entityData.race;
        if(race!=RaceSkeleton && race!=RaceZombie && race!=RaceLich && race!=RaceVampire)continue;
        bool seen=false;
        for(auto *p:players)
            if(plasma::Vector<3,float>(p->m_entityData.position-c->m_entityData.position).squaredLength()<44.f*44.f){seen=true;break;}
        if(!seen)continue;
        ServerUpdates::ParticlePacket eyes;eyes.type=ParticleGlow;eyes.count=1;eyes.spread=.08f;eyes.size=.08f;
        eyes.position=c->m_entityData.position+Point(0,0,Fixed(c->m_entityData.appearance.size[2]*.32f));
        eyes.color={.95f,.18f,.12f,.80f};eyes.acceleration={0,0,.15f};out.particles.push_back(eyes);
        if(++shown>=12)break;
    }
}
// Meteor night: the great falls near each traveler open their craters as
// their minute comes (or when the traveler later comes near enough for the
// host to hold the place); after the shower they heal.
void starfallStep(World &w,const std::list<Creature*> &players,const sky::Sky &s,std::set<Zone*> &changed,ServerUpdates &out) {
    if(!w.m_livingGeography || !w.m_database.isOpen())return;
    auto &book=starfall();
    // Another world loaded in this process keeps none of the last one's craters.
    if(book.world!=&w || book.seed!=w.m_generationSeed || book.name!=w.getName()) {
        book=Starfall();book.world=&w;book.seed=w.m_generationSeed;book.name=w.getName();
    }
    readOpen(w);
    if(book.sites.empty() && s.weather!=sky::Weather::Meteor)return;
    const unsigned seed=unsigned(w.m_generationSeed);
    const bool shower=s.weather==sky::Weather::Meteor;
    const int night=sky::showerDay(s),minute=sky::showerMinute(s);
    if(shower && minute>=21*60+30) for(auto *p:players) {
        const auto &q=p->m_entityData.position;
        const int cx=wollay::floorLand(int(q[0]),sky::GreatFallCell),cy=wollay::floorLand(int(q[1]),sky::GreatFallCell);
        for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy) {
            sky::GreatFall f;
            if(!sky::greatFall(seed,night,cx+dx,cy+dy,f) || minute<f.minute)continue;
            auto &c=book.sites[siteKey(f.x,f.y)];
            if(c.night==night && (c.carved || c.healed))continue;
            if(c.carved && !c.healed)continue; // an older crater on the same spot still waits to heal
            Zone *zone=w.zone(f.x/256,f.y/256);
            if(!zone)continue;
            c.x=f.x;c.y=f.y;
            int top=0;
            if(!sky::craterGround(w,*zone,f.x,f.y,top)){c.night=night;c.healed=true;continue;}
            bool clear=true;
            for(auto *o:players)
                if(std::abs(int(o->m_entityData.position[0])-f.x)<12 && std::abs(int(o->m_entityData.position[1])-f.y)<12)clear=false;
            if(!clear)continue;
            c.night=night;c.top=top;
            if(!carveCrater(w,*zone,c,out))c.healed=true;
        }
    }
    for(auto &entry:book.sites) {
        Crater &c=entry.second;
        if(!c.carved || c.healed)continue;
        Zone *zone=w.zone(c.x/256,c.y/256);
        if(!zone)continue;
        if(shower && night==c.night) {
            // The hollow's lodes and its star-touched beetles, once someone is near.
            Creature *closest=nullptr;
            for(auto *p:players)
                if(p->m_entityData.hp>0 && std::abs(int(p->m_entityData.position[0])-c.x)<70 &&
                   std::abs(int(p->m_entityData.position[1])-c.y)<70){closest=p;break;}
            if(!closest)continue;
            const unsigned site=wollay::landHash(unsigned(c.x),c.y,0x7374);
            const int floor=c.top-11,level=closest->m_entityData.level;
            static constexpr int lodes[3][2]={{-2,-2},{2,-1},{-1,2}},beetles[2][2]={{3,2},{-3,0}};
            for(int i=0;i<5;++i) {
                const long long id=actorId(Meteor,site,c.night,200+i);
                if(ledger(w).spawned.count(id) || w.creatureByID(id))continue;
                const int *at=i<3?lodes[i]:beetles[i-3];
                const Point feet(Fixed(c.x+at[0])+.5f,Fixed(c.y+at[1])+.5f,Fixed(floor+1));
                if(i<3)bring(w,id,lodeWalker,Meteor,Lode,level,feet,140.f);
                else bring(w,id,ambientOf[Meteor],Meteor,Ambient,level+ambientOf[Meteor].levelDelta,feet,140.f);
                break;
            }
            continue;
        }
        bool inside=false;
        for(auto *p:players)
            if(std::abs(int(p->m_entityData.position[0])-c.x)<13 && std::abs(int(p->m_entityData.position[1])-c.y)<13)inside=true;
        if(inside || !recallCrater(w,c))continue;
        healCrater(w,*zone,c,changed,out);
    }
}
// Aurora: the ring of light-built stones on open ground (drawn by the client,
// WonderSky.inl) keeps an Aurora Prism at its heart, one per aurora, the same
// claim as the blue barrow's. The stones hum now and then to anyone inside.
void auroraStep(World &w,const std::list<Creature*> &players,int kind,float strength,ServerUpdates &out) {
    if(kind!=Aurora || strength<.3f || !w.m_livingGeography)return;
    std::set<long long> heard;
    const unsigned seed=unsigned(w.m_generationSeed);
    for(auto *p:players) {
        if(p->m_entityData.hp<=0)continue;
        const auto &q=p->m_entityData.position;
        const int px=int(q[0]),py=int(q[1]),pz=int(q[2]);
        const int cx=wollay::floorLand(px,AuroraRuinCell),cy=wollay::floorLand(py,AuroraRuinCell);
        for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy) {
            Phantom r;
            if(!auroraRuin(seed,cx+dx,cy+dy,r) || std::abs(px-r.x)>40 || std::abs(py-r.y)>40 || !phantomAt(w,r,9))continue;
            const int ex=px-r.x,ey=py-r.y;
            if(ex*ex+ey*ey<81 && std::abs(pz-r.z)<7 &&
               wollay::landHash(r.hash,int(w.m_clock/500),9)%23u==0 && heard.insert(siteKey(r.x,r.y)).second) {
                static constexpr int ring[8][2]={{6,0},{4,4},{0,6},{-4,4},{-6,0},{-4,-4},{0,-6},{4,-4}};
                const unsigned stone=wollay::landHash(r.hash,int(w.m_clock/500),3)%8u;
                const int one=(stone+unsigned(r.turn)*2u)%8u;
                const int x=r.x+ring[one][0],y=r.y+ring[one][1];
                const int top=surfaceAt(w,x,y);
                if(std::abs(top-r.z)>4)continue;
                ServerUpdates::SoundPacket chime;chime.sound=sky::stars::Chime;
                chime.position=Point(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+2));
                chime.pitch=.74f+.06f*float(stone%4u);chime.volume=.22f;
                out.sounds.push_back(chime);
            }
        }
    }
}
// Both banks start the same walk. Samples arrive from the host every half second.
void walkVeil(World &w,const omen::Spot &site,Creature &p,int night,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &book=ledger(w);
    auto &body=p.m_entityData;
    const int x=int(body.position[0]),y=int(body.position[1]);
    const int dx=x-site.x,dy=y-site.y;
    const int along=dx*site.stepX+dy*site.stepY,across=dy*site.stepX-dx*site.stepY;
    const int span=site.span;
    if(span<8 || along< -2 || along>span+2 || std::abs(across)>1)return;
    const int tread=site.z+site.bankRise*std::clamp(along,0,span)/span;
    const float feet=float(body.position[2])-body.appearance.size[2]*.5f;
    if(body.hp<=0 || body.hostilityType!=HostilityPlayer || p.m_awaitingField ||
       body.binaryToggles.gliding || body.currentAbility==AbilitySailBoat ||
       feet<float(tread)+.65f || feet>float(tread)+2.05f || !w.getBlock(x,y,tread,nullptr).isSolid())return;
    const bool first=along<=1,last=along>=span-1;
    auto it=book.crossings.find(p.m_id);
    if(it!=book.crossings.end()) {
        const auto &old=it->second;
        if(old.x!=site.x || old.y!=site.y || old.night!=night || book.tick-old.seen>1 ||
           std::abs(along-old.last)>8) {
            book.crossings.erase(it);it=book.crossings.end();
        }
    }
    if(it==book.crossings.end()) {
        if(!first && !last)return;
        book.crossings[p.m_id]={site.x,site.y,night,first?1:-1,along,0,book.tick};
        return;
    }
    auto &walk=it->second;
    // Every intermediate tread must still exist, even during a quick sprint.
    const int sign=along>=walk.last?1:-1;
    for(int u=walk.last;u!=along;u+=sign) {
        if(u<1 || u>=span)continue;
        const int bx=site.x+u*site.stepX-across*site.stepY,by=site.y+u*site.stepY+across*site.stepX;
        if(!w.getBlock(bx,by,site.z+site.bankRise*u/span,nullptr).isSolid()){
            book.crossings.erase(it);return;
        }
    }
    walk.last=along;walk.seen=book.tick;
    const int progress=walk.heading>0?along:span-along;
    const int note=std::clamp(progress*4/span,0,3);
    if(note>walk.notes) {
        walk.notes=note;
        const int ahead=std::clamp(along+walk.heading,0,span);
        const Point next(Fixed(site.x+ahead*site.stepX-across*site.stepY)+.5f,
                         Fixed(site.y+ahead*site.stepY+across*site.stepX)+.5f,
                         Fixed(site.z+site.bankRise*ahead/span+1)+.16f);
        ServerUpdates::ParticlePacket mote;mote.type=ParticleGlow;mote.count=3;mote.position=next;
        mote.size=.07f;mote.spread=.37f;mote.color={.55f,.84f,.79f,.68f};mote.acceleration={0,0,.26f};
        out.particles.push_back(mote);
        ServerUpdates::SoundPacket chime;chime.sound=sky::stars::Chime;chime.position=next;
        chime.volume=.17f;chime.pitch=walk.heading>0?.72f+.09f*note:1.08f-.09f*note;
        out.sounds.push_back(chime);
    }
    if((walk.heading>0?last:first) && walk.notes==3)
        grant(w,p,Veil,night,body.position,&changed,&out);
    else if((walk.heading>0?first:last) && walk.notes>0)walk.notes=0;
}
// The Veil: the folk of a hamlet that is not there walk its outline, and the
// fallen whose stones stand nearby (LivingLegacy) come back for the night.
void veilStep(World &w,const std::list<Creature*> &players,int kind,int day,ServerUpdates &out) {
    if(kind!=Veil || !w.m_livingGeography)return;
    (void)out;
    const unsigned seed=unsigned(w.m_generationSeed);
    for(auto *p:players) {
        if(p->m_entityData.hp<=0)continue;
        const auto &q=p->m_entityData.position;
        const int px=int(q[0]),py=int(q[1]);
        const int cx=wollay::floorLand(px,VeilHamletCell),cy=wollay::floorLand(py,VeilHamletCell);
        for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy) {
            Phantom h;
            if(!veilHamlet(seed,cx+dx,cy+dy,h) || std::abs(px-h.x)>140 || std::abs(py-h.y)>140 || !phantomAt(w,h,8))continue;
            for(int slot=0;slot<3;++slot) {
                const long long id=actorId(Veil,h.hash&0xfffffu,day,40+slot);
                if(ledger(w).spawned.count(id) || w.creatureByID(id))continue;
                Point feet;
                if(placeNear(w,Point(Fixed(h.x)+.5f,Fixed(h.y)+.5f,Fixed(h.z+1)),unsigned(id^(id>>25)),2.f,9.f,false,feet))
                    bring(w,id,echoOf[slot&1],Veil,Echo,p->m_entityData.level,feet,130.f);
                else ledger(w).spawned.insert(id);
                break;
            }
        }
    }
    if(!w.m_legacy.loaded)return;
    for(size_t i=0;i<w.m_legacy.lives.size();++i) {
        const auto &l=w.m_legacy.lives[i];
        if(l.phase!=legacy::Dead || l.z<-60)continue;
        bool closest=false;
        for(auto *p:players)
            if(p->m_entityData.hp>0 && std::abs(int(p->m_entityData.position[0])-l.x)<110 &&
               std::abs(int(p->m_entityData.position[1])-l.y)<110){closest=true;break;}
        if(!closest)continue;
        const long long id=actorId(Veil,0xec000u|unsigned(i&0xfff),day,LegacyEchoSlot);
        if(ledger(w).spawned.count(id) || w.creatureByID(id))continue;
        Point feet;
        if(!placeNear(w,Point(Fixed(l.x)+.5f,Fixed(l.y)+.5f,Fixed(l.z)),unsigned(id^(id>>23)),2.f,5.f,false,feet)) {
            ledger(w).spawned.insert(id);continue;
        }
        Walker k=echoOf[0];
        if(l.race>=RaceElfMale && l.race<=RaceUndeadFemale)k.race=l.race;
        auto *echo=bring(w,id,k,Veil,Echo,(std::max)(1,l.level),feet,130.f);
        if(echo) {
            char name[16]{};
            for(int c=0;c<15 && l.name[c];++c)name[c]=l.name[c];
            if(name[0])strncpy_s(echo->m_entityData.name,name,_TRUNCATE);
        }
        break; // one each half second
    }
}
// The nearest great fall already down tonight.
bool greatFallSeen(unsigned seed,int day,int time,int x,int y,int &dx,int &dy) {
    const auto s=sky::at(seed,day,time);
    if(s.weather!=sky::Weather::Meteor)return false;
    const int night=sky::showerDay(s),minute=sky::showerMinute(s);
    int best=1<<30;
    const int cx=wollay::floorLand(x,sky::GreatFallCell),cy=wollay::floorLand(y,sky::GreatFallCell);
    for(int ax=cx-1;ax<=cx+1;++ax)for(int ay=cy-1;ay<=cy+1;++ay) {
        sky::GreatFall f;
        if(!sky::greatFall(seed,night,ax,ay,f) || minute<f.minute)continue;
        const int ex=f.x-x,ey=f.y-y,d=ex/4*ex/4+ey/4*ey/4;
        if(d<best){best=d;dx=ex;dy=ey;}
    }
    return best<(1<<30);
}
// Bearing toward the nearest of a few kinds of place, for townsfolk.
bool nearestGraveyard(World &w,int x,int y,int &dx,int &dy) {
    int best=1<<30;
    const int rx=x/BlocksPerSceneryRecord,ry=y/BlocksPerSceneryRecord;
    for(int ax=rx-1;ax<=rx+1;++ax)for(int ay=ry-1;ay<=ry+1;++ay) {
        if(ax<0 || ay<0)continue;
        const auto *r=w.getRecord(ax,ay);
        if(!graveyard(r))continue;
        const int ex=int(r->center[0])-x,ey=int(r->center[1])-y,d=ex/4*ex/4+ey/4*ey/4;
        if(d<best){best=d;dx=ex;dy=ey;}
    }
    return best<(1<<30);
}
template<class Find> bool nearestPhantom(unsigned seed,int cell,Find find,int x,int y,int &dx,int &dy) {
    int best=1<<30;
    const int cx=wollay::floorLand(x,cell),cy=wollay::floorLand(y,cell);
    for(int ax=cx-1;ax<=cx+1;++ax)for(int ay=cy-1;ay<=cy+1;++ay) {
        Phantom p;
        if(!find(seed,ax,ay,p))continue;
        const int ex=p.x-x,ey=p.y-y,d=ex/4*ex/4+ey/4*ey/4;
        if(d<best){best=d;dx=ex;dy=ey;}
    }
    return best<(1<<30);
}
const wchar_t *const echoWords[]={
    L"The bakery was just there. You can still smell the bread, can't you?",
    L"We left our lamps lit so travelers could find the road.",
    L"Follow the lanterns. They go down to where the mist makes a bridge.",
    L"Nobody has lived here in a hundred winters. We don't mind company."};
const wchar_t *const fallenWords[]={
    L"I remember this hill. It was the last thing I saw.",
    L"You kept walking. I hoped someone would.",
    L"Don't stay long. The mist goes back where it came from by morning.",
    L"Tell them at the inn I'm not sorry I came this way."};
}
const wchar_t *name(int kind){return kind>=0 && kind<Count?names[kind]:L"";}
bool phantomGround(World &w,Phantom &p,int reach) {
    auto *z=p.x>=0 && p.y>=0?w.zone(p.x/256,p.y/256):nullptr;
    if(!z)return false;
    const int h=omen::ground(*z,p.x,p.y);
    if(h<2 || h>1600 || !omen::natural(w.getBlock(p.x,p.y,h,z).blockType()) || inTown(w,p.x,p.y))return false;
    if(w.getBlock(p.x,p.y,h+1,z).blockType()!=BlockAir || w.getBlock(p.x,p.y,h+2,z).blockType()!=BlockAir)return false;
    const auto &site=z->m_skyFeature;
    if(site.kind!=sky::Site::None && std::abs(site.x-p.x)<40 && std::abs(site.y-p.y)<40)return false;
    for(int i=0;i<8;++i) {
        const float a=float(i)*.785398f;
        const int x=p.x+int(std::lround(std::cos(a)*float(reach))),y=p.y+int(std::lround(std::sin(a)*float(reach)));
        const int t=surfaceAt(w,x,y);
        if(t<=-3000 || std::abs(t-h)>3 || w.getBlock(x,y,t+1,nullptr).blockType()!=BlockAir)return false;
    }
    p.z=h;
    return true;
}
int prismSprite() {
    return nova::modelSlot("zz-nova-fieldcraft",keepsakeFiles[Aurora],SpriteQuestItemAmulet02);
}
bool nearPrism(World &w,Creature &p,Prism &result) {
    if(!w.m_livingGeography || !w.m_hasMarketWard || p.m_entityData.hp<=0)return false;
    const auto &feet=p.m_entityData.position;
    const int x=int(feet[0]),y=int(feet[1]);
    auto *z=x>=0 && y>=0?w.zone(x/256,y/256):nullptr;
    if(!z)return false;
    const auto &f=z->m_skyFeature;
    if(f.kind==sky::Site::StarVault && sky::stars::chamber(x-f.x,y-f.y,int(feet[2])-f.z) &&
       (w.m_client || (f.last&1)) && w.getBlock(f.x,f.y-3,f.z+2,z).blockType()==BlockAir) {
        result={{f.x,f.y,f.z},vaultLight(f.x,f.y,f.z),true};
    } else {
        const unsigned seed=unsigned(w.m_generationSeed);
        Phantom r;
        if(!auroraRuin(seed,x/AuroraRuinCell,y/AuroraRuinCell,r) ||
           std::abs(x-r.x)>5 || std::abs(y-r.y)>5 || now(seed,w.m_day,w.m_time)!=Aurora ||
           !phantomAt(w,r,9))return false;
        result={{r.x,r.y,r.z},{Fixed(r.x)+.5f,Fixed(r.y)+.5f,Fixed(r.z+2)+.5f},false};
    }
    return w.interactionLine(p.sightPosition(),result.light,4.25f);
}
bool touchPrism(World &w,Creature &p,const Interaction &a,ServerUpdates &out,std::set<Zone *> &changed) {
    const int night=occurrence(w.m_day,w.m_time);
    if(w.m_client || a.homeRevision!=LiftPrism || a.pickupKey!=unsigned(night) ||
       p.m_legacySeal==traveler::Seal{} || std::memcmp(a.homeOwner,p.m_legacySeal.data(),16))return false;
    Prism target;
    if(!nearPrism(w,p,target) || target.site!=a.position)return false;
    const bool firstOnly=target.inVault && now(unsigned(w.m_generationSeed),w.m_day,w.m_time)!=Aurora;
    return grant(w,p,Aurora,night,target.light,&changed,&out,firstOnly);
}
bool omenSiteNear(unsigned seed,omen::Kind kind,int x,int y,int &sx,int &sy) {
    int dx=0,dy=0;
    if(!omenSite(seed,kind,x,y,dx,dy))return false;
    sx=x+dx;sy=y+dy;
    return true;
}
int keepsakeIndex(const Item &item) {
    if(item.category!=ItemCategoryNeck || unsigned(item.modifier)<KeepsakeMark || unsigned(item.modifier)>=KeepsakeMark+Count)return -1;
    return int(unsigned(item.modifier)-KeepsakeMark);
}
// An elder's keepsake left at their stone for a successor (LivingLegacy SuccessorMemento.inl):
// Neck, modifier 0x4d454d00 | elder index, the elder's name in the first spirit material bytes.
bool memento(const Item &item) {return item.category==ItemCategoryNeck && (unsigned(item.modifier)&0xffffff00u)==0x4d454d00u;}
const wchar_t *keepsakeName(const Item &item) {
    if(memento(item)) {
        static thread_local std::wstring text;
        std::wstring who;
        for(int i=0;i<16 && item.spirits[i].material;++i)who+=wchar_t(item.spirits[i].material);
        text=(who.empty()?std::wstring(L"An Elder"):who)+L"'s Keepsake";
        return text.c_str();
    }
    const int k=keepsakeIndex(item);return k<0?nullptr:keepsakes[k];
}
int keepsakeSprite(const Item &item) {
    if(memento(item))return nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzz-legacy-memento.cub",SpriteQuestItemAmulet01);
    const int k=keepsakeIndex(item);
    return k<0?-1:nova::modelSlot("zz-nova-fieldcraft",keepsakeFiles[k],SpriteQuestItemAmulet02);
}
void step(World &w,const std::list<Creature *> &players,const std::set<Zone *> &zones,
          const omen::Window &sign,const sky::Sky &skyState,ServerUpdates &out)
{
    if(w.m_client || !w.m_hasMarketWard)return;
    auto &book=ledger(w);
    float strength=0.f;
    const int sighted=now(unsigned(w.m_generationSeed),w.m_day,w.m_time,&strength);
    // 2.2.39's charged storm and fog night are revision 7's (the client draws them only there).
    const int kind=(sighted==Storm || sighted==Fog) && !w.m_livingGeography?-1:sighted;
    const int day=occurrence(w.m_day,w.m_time);
    ++book.tick;
    if(book.day!=day){book.day=day;book.spawned.clear();book.crossings.clear();}
    for(auto it=book.crossings.begin();it!=book.crossings.end();) {
        if(kind!=Veil || book.tick-it->second.seen>1)it=book.crossings.erase(it);else ++it;
    }
    // Forget walkers that have left the world; light the ones still in it.
    const bool glowTick=(w.m_clock/500)%3==0;
    for(size_t i=0;i<book.live.size();) {
        auto *c=w.creatureByID(book.live[i]);
        if(!c || c->m_entityData.hp<=0){book.live[i]=book.live.back();book.live.pop_back();continue;}
        const int tag=c->m_entityData.questZone[2];
        // 2.2.39: a fog stalker gives no light while it is thinned into the fog.
        if(glowTick && !(stalker(tag) && fadeWindow(book.live[i],w.m_time))) {
            const float *tone=glowOf(tag);
            ServerUpdates::ParticlePacket g;g.type=ParticleGlow;g.count=1;g.size=.12f;g.spread=.5f;
            g.position=c->m_entityData.position+Point(0,0,Fixed(c->m_entityData.appearance.size[2]*.3f));
            g.color={tone[0],tone[1],tone[2],tone[3]};g.acceleration={0,0,.4f};out.particles.push_back(g);
        }
        // A storm elemental crackles now and then, never on a beat.
        if(kindOf(tag)==Storm && wollay::landHash(unsigned(book.live[i]),int(w.m_clock/500),0x7a7a)%9u==0) {
            ServerUpdates::ParticlePacket spark;spark.type=ParticleGlow;spark.count=5;spark.size=.09f;spark.spread=.9f;
            spark.position=c->m_entityData.position;spark.color={.80f,.72f,1.f,.95f};spark.acceleration={0,0,0};
            out.particles.push_back(spark);
            if(wollay::landHash(unsigned(book.live[i]),int(w.m_clock/500),0x7a7b)%3u==0) {
                ServerUpdates::SoundPacket snap;snap.sound=SoundMagic0256;snap.position=c->m_entityData.position;
                snap.pitch=.58f+.04f*float(w.m_clock/500%4);snap.volume=.22f;out.sounds.push_back(snap);
            }
        }
        ++i;
    }
    for(auto *z:zones)vaultHum(w,*z,players,out);
    ecology::raiderCamps(w,players,out); // The raiders' camp outside a threatened town (RaiderCamp.inl).
    ambush::tick(w,players,out); // Road ambushes and roadside bandit camps (RoadAmbush.inl).
    wildstories::tick(w,players,out); // 2.2.39: remains, herds, skirmishes, a caravan beset (WildStories.inl).
    elites::tick(w,players,out); // Rare elites' and legendary beasts' growls and aura (RareElites.inl).
    // Site hearts and walkers.
    std::set<Zone*> changed;
    // 2.2.39 weather magic: summit elementals, the fog's stalkers and its
    // lamplighter, the red moon's risen dead, the great falls' craters, the
    // aurora's ring of stones and the Veil's echoes.
    stormStep(w,players,kind,day,strength,out);
    fogStep(w,players,day,changed,out);
    graveStep(w,players,kind,day,out);
    starfallStep(w,players,skyState,changed,out);
    auroraStep(w,players,kind,strength,out);
    veilStep(w,players,kind,day,out);
    for(auto *z:zones) {
        const auto &f=z->m_omen;
        if(kind>=0 && fromOmen(f.kind)==kind && f.revision>0) {
            const Point center(Fixed(f.x)+.5f,Fixed(f.y)+.5f,Fixed(f.z+1));
            for(auto *p:players) {
                const auto &q=p->m_entityData.position;
                const int dx=int(q[0])-f.x,dy=int(q[1])-f.y,dz=int(q[2])-f.z;
                if(std::abs(dx)>200 || std::abs(dy)>200)continue;
                if(!global(kind))tendWalkers(w,*p,kind,day,strength,&center,out);
                if(f.kind==omen::Veil) {
                    walkVeil(w,f,*p,day,out,changed);
                } else if(f.kind==omen::Fracture) {
                    if(dx>=21 && dx<=28 && dy>=-4 && dy<=3 && dz>=23)grant(w,*p,Fracture,day,q,&changed,&out);
                } else if(f.kind==omen::Flowers && !f.cells.empty()) {
                    const long long id=actorId(Flowers,traveler::stamp(p->m_legacySeal.data()),day,255);
                    if(!w.creatureByID(id) && !book.spawned.count(id)) {
                        const int front=omen::flowerFront(sign,z->m_position[0]/4);
                        const sky::Cell *best=nullptr;int nearest=1<<30;
                        for(const auto &c:f.cells) {
                            const int lead=std::abs(c.x-front)<40?0:1<<20;
                            const int d=lead+(c.x-int(q[0]))*(c.x-int(q[0]))+(c.y-int(q[1]))*(c.y-int(q[1]));
                            if(d<nearest){nearest=d;best=&c;}
                        }
                        if(best && nearest<(1<<20) && std::abs(best->x-int(q[0]))<90 && std::abs(best->y-int(q[1]))<90)
                            bring(w,id,heartOf[Flowers],Flowers,Heart,p->m_entityData.level,
                                  Point(Fixed(best->x)+.5f,Fixed(best->y)+.5f,Fixed(best->z+1)),110.f);
                    }
                }
            }
            if(f.kind==omen::Phantom) {
                // The passengers wait on the slip; the ferry gives its token to
                // whoever rides all the way to the outer sounding.
                const unsigned slip=wollay::landHash(unsigned(f.x),f.y,0x6665);
                bool nearby=false;
                for(auto *p:players)nearby|=std::abs(int(p->m_entityData.position[0])-f.x)<120 &&
                                            std::abs(int(p->m_entityData.position[1])-f.y)<120;
                for(int slot=0;nearby && slot<2;++slot) {
                    const long long id=actorId(Ferry,slip,day,slot);
                    if(w.creatureByID(id) || book.spawned.count(id))continue;
                    const int u=-2+slot*3;
                    const Point feet(Fixed(f.x+u*f.stepX+f.stepY)+.5f,Fixed(f.y+u*f.stepY-f.stepX)+.5f,Fixed(2));
                    auto *ghost=bring(w,id,ambientOf[Ferry],Ferry,Passenger,1,feet,130.f);
                    if(ghost && ghost->m_behavior){delete ghost->m_behavior;auto *b=new SequentialBehavior();
                        b->m_behaviors.push_back(new LookAtPlayerBehavior());ghost->m_behavior=b;}
                }
                auto ship=w.m_airships.find(f.hull);
                if(ship!=w.m_airships.end() && ship->second) {
                    for(const auto rider:ship->second->riders) {
                        auto *p=w.creatureByID(rider);
                        if(!p || !rodeToSounding(book,*ship->second,*p,sign,day))continue;
                        // Only mark delivery after the reserved keepsake and claim both save.
                        if(grant(w,*p,Ferry,day,p->m_entityData.position,&changed,&out))
                            book.passengers.at(rider).arrived=true;
                    }
                }
            }
        }

    }
    for(auto it=book.passengers.begin();it!=book.passengers.end();) {
        if(it->second.seen!=book.tick)it=book.passengers.erase(it);else ++it;
    }
    // The wide sky: walkers and hearts near each traveler in the open.
    if(kind>=0 && roams(kind))
        for(auto *p:players)if(p->m_entityData.hp>0)tendWalkers(w,*p,kind,day,strength,nullptr,out);
    publish(changed,out);
}
void fallen(World &w,Creature &c,Creature *owner,std::set<Zone *> *changed) {
    if(w.m_client || !owner || owner->m_entityData.hostilityType!=HostilityPlayer)return;
    const int tag=c.m_entityData.questZone[2];
    const int day=occurrence(w.m_day,w.m_time);
    if(tag==omen::TideQuartz)grant(w,*owner,HollowMoon,day,c.m_entityData.position,changed,nullptr);
    else if(tag==omen::Pollen)grant(w,*owner,Bloom,day,c.m_entityData.position,changed,nullptr);
    else if(actor(tag) && roleOf(tag)==Heart)grant(w,*owner,kindOf(tag),day,c.m_entityData.position,changed,nullptr);
    else if(actor(tag) && kindOf(tag)==Meteor && roleOf(tag)==Lode) {
        // 2.2.39: a crater's lode of star-metal breaks into one of the three
        // fragments that make the Meridian Pendulum (WollaySky.cpp).
        const int part=int(wollay::landHash(unsigned(c.m_id),int(c.m_id>>32),0x6c6f6465)%3u);
        w.dropReservedItem(sky::meteorRelic(part),c.m_entityData.position,0.f,1.f,changed,owner);
    }
}
std::wstring talk(World &w,const Creature &speaker) {
    if(!w.m_hasMarketWard)return {};
    const int tag=speaker.m_entityData.questZone[2];
    auto &told=ledger(w).told;
    if(actor(tag) && kindOf(tag)==Ferry && roleOf(tag)==Passenger)return passengerWords[unsigned(told[speaker.m_id]++)%4u];
    if(tag==omen::Spirit)return veilWords[unsigned(told[speaker.m_id]++)%5u];
    // 2.2.39: the Veil's echoes, and the Lamplighter if anyone ever speaks to him.
    if(actor(tag) && kindOf(tag)==Veil && roleOf(tag)==Echo) {
        const unsigned turn=unsigned(told[speaker.m_id]++);
        if((speaker.m_id&255)==LegacyEchoSlot)return fallenWords[turn%4u];
        std::wstring line=echoWords[turn%4u];
        int sx=0,sy=0;
        const auto &here=speaker.m_entityData.position;
        if(turn%4u==2u && omenSite(unsigned(w.m_generationSeed),omen::Veil,int(here[0]),int(here[1]),sx,sy))
            line=L"Follow the lanterns down to where the mist makes a bridge"+heading(sx,sy)+L".";
        return line;
    }
    if(actor(tag) && kindOf(tag)==Fog && roleOf(tag)==Heart)return L"Keep the light in sight. The road's only here tonight.";
    // Rescued guild scouts at the inn (TownGuildHall GuildHomes.inl, guild::CrewTag 0x43524530|member).
    if((tag&~3)==0x43524530) {
        static constexpr const wchar_t *crew[][3]={
            {L"You came down for us when nobody else would. Sit. The first round is mine.",
             L"I still dream about that floor. The dark, and those things scratching.",
             L"We sign out again next week. Not that deep, though."},
            {L"I owe you my legs. The guild owes you a good deal more than coin.",
             L"Nobody listened when we said the lower galleries were moving. They'll listen now.",
             L"If you ever need a second blade below ground, ask at the hall for me."}};
        return crew[tag&1][unsigned(told[speaker.m_id]++)%3u];
    }
    const int role=wollay::wardRole(speaker);
    const bool keeper=role==wollay::Keeper || speaker.m_entityData.classType==ClassInnkeeper;
    if(role<0 && !keeper && !wollay::householdLine(w,speaker))return {};
    const unsigned seed=unsigned(w.m_generationSeed);
    const unsigned mood=wollay::landHash(seed^0x776f6e64u,w.m_day,int(speaker.m_id&0x7fffffff));
    const auto &at=speaker.m_entityData.position;
    const int x=int(at[0]),y=int(at[1]);
    // A town shut in by raiders (its guard holds the gate, RaiderCamp.inl):
    // half its people talk of the smoke on the fields and where it rises.
    if(role!=wollay::Guard && (mood>>9)%2u==0) {
        bool raided=false;
        for(const auto &entry:w.m_creatures) {
            const auto *guard=entry.second;
            if(!guard || wollay::wardRole(*guard)!=wollay::Guard || !(wollay::wardActions(*guard)&wollay::InDispute))continue;
            const float gx=float(guard->m_entityData.position[0]-at[0]),gy=float(guard->m_entityData.position[1]-at[1]);
            if(gx*gx+gy*gy<140.f*140.f){raided=true;break;}
        }
        const auto *town=raided?w.getRecord(x/BlocksPerSceneryRecord,y/BlocksPerSceneryRecord):nullptr;
        if(town && town->kind==Region::Record::SceneryCity) {
            const int tx=int(town->center[0]),ty=int(town->center[1]);
            const unsigned h=wollay::landHash(seed^0x63616d70u,tx/64,ty/64);
            const float turn=float((h>>4)%360)*.0174533f;
            static const wchar_t *const ways[]={L"north",L"northeast",L"east",L"southeast",L"south",L"southwest",L"west",L"northwest"};
            const wchar_t *way=ways[legends::bearing(int(std::cos(turn)*100.f),int(std::sin(turn)*100.f))];
            const wchar_t *said[]={L"Raiders have made camp on the fields to the ",L"You can see their smoke from the wall, out to the ",
                L"The carts won't go out while those raiders sit to the "};
            const wchar_t *tail[]={L". Until somebody drives them off, the gate stays shut.",L". Three of them, and one big as a door.",
                L". My brother's field is out there."};
            const unsigned pick=(mood>>11)%3u;
            return std::wstring(said[pick])+way+tail[pick];
        }
    }
    // Wonder talk: one townsperson in three speaks of it on the day it comes,
    // while it is up, and for two days after. Nobody mentions it otherwise.
    if(mood%3u==0) {
        const int minute=w.m_time/60000;
        const int up=now(seed,w.m_day,w.m_time);
        // 2.2.39: the charged storm and the fog night are revision 7's only.
        auto known=[&](int wonder){return wonder>=Storm && !w.m_livingGeography?-1:wonder;};
        int k=known(up);
        bool before=false;
        if(k<0 && minute>=4*60) {
            k=known(carried(seed,w.m_day));
            const bool daylight=k==Eclipse || k==Fracture || k==Flowers;
            before=k>=0 && minute<(k==Storm?720:daylight?650:1150);
            if(!before)k=-1;
        }
        if(k>=0 && !before && w.m_livingGeography) {
            // 2.2.39: what the wonder has stirred up somewhere near, in a word or two of direction.
            int dx=0,dy=0;
            const unsigned pick=(mood>>6)%3u;
            if(k==RedMoon && pick==0 && nearestGraveyard(w,x,y,dx,dy))
                return std::wstring(L"The dead don't lie still under a red moon. Keep away from the old graveyard")+heading(dx,dy)+L".";
            if(k==Aurora && pick==1 && nearestPhantom(seed,AuroraRuinCell,auroraRuin,x,y,dx,dy))
                return std::wstring(L"When the lights are up, a ring of old stones shows itself on the open ground")+heading(dx,dy)+
                    L". It's gone by morning.";
            if(k==Veil && pick==1 && nearestPhantom(seed,VeilHamletCell,veilHamlet,x,y,dx,dy))
                return std::wstring(L"On Veil nights the old hamlet stands again")+heading(dx,dy)+L". Its lamps burn till dawn.";
            if(k==Meteor && pick!=2 && greatFallSeen(seed,w.m_day,w.m_time,x,y,dx,dy))
                return std::wstring(L"A big one came down")+heading(dx,dy)+L". You could see the glow from the wall. It'll be cold by morning.";
        }
        if(k>=0) {
            std::wstring line=before?foretell[k]:during[k][(mood>>3)&1];
            const omen::Kind site=k==HollowMoon?omen::Hollow:k==Veil?omen::Veil:k==Bloom?omen::Bloom:
                k==Ferry?omen::Phantom:k==Fracture?omen::Fracture:k==Flowers?omen::Flowers:omen::Quiet;
            int dx=0,dy=0,song=0;
            if(site!=omen::Quiet && omenSite(seed,site,x,y,dx,dy))line+=L" They say the place is"+heading(dx,dy)+L".";
            else if(k==Aurora && starVault(seed,x,y,dx,dy,song))line+=L" The blue barrow is"+heading(dx,dy)+L".";
            return line;
        }
        for(int back=1;back<=2;++back) {
            const int past=known(carried(seed,w.m_day-back));
            if(past>=0)return after[past];
        }
    }
    // A keeper remembers what the blue barrow answers to, and where that tune is taught.
    if(keeper && (mood>>5)%2u==0) {
        int dx=0,dy=0,song=0;
        if(starVault(seed,x,y,dx,dy,song))
            return std::wstring(L"There's an old barrow of blue stone")+heading(dx,dy)+
                L". My mother said it hums at night, and opens only to the "+songNames[song]+
                L" song. Any keeper in "+songCountry[song]+L" will teach it to a reed pipe.";
    }
    return {};
}
} }
