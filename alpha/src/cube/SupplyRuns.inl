// Patch 733: a cook's supply run, host side (SupplyRuns.h). Included by RoadAmbush.inl inside
// cube::ambush, after its helpers (raise, cover, groundTop, inTown, the camp calls) and before tick.
#include "cube/SupplyRuns.h"
#include "cube/CookOrders.h"
#include "cube/TravelerIdentity.h"
#include "cube/SeaCountry.h"
#include <array>
#include <cstring>

namespace cube { namespace ambush { namespace supply {
namespace {
constexpr int RunMagic=0x53555031;
constexpr long long BandBase=IdBase|0x0000535500000000ll; // | serial << 8 | member
enum RunFlags { CampSited=1, Waylaid=2, CampLaid=4, BandRaised=8 };
// One traveler's run, kept in the world's database under their seal.
struct Run {
    int magic=RunMagic;
    int kind=NoKind,stage=Idle;
    int spot[3]={-1,-1,-1};   // the cook's spawnSlot
    int role=0;
    int townX=0,townY=0;      // the cook's town
    int hx=0,hy=0;            // where the cook was asked (the way back)
    int sx=0,sy=0,sz=0;       // where the crate is to be fetched: the camp's fire or a market
    int cx=0,cy=0,cz=0;       // the crate while it lies on the ground
    int serial=0,day=0,flags=0,level=1,doneDay=-1000,turn=0;
};
struct Live {
    Run run,offer;
    long long holder=0;       // who carries the crate (a traveler or a robber)
    long long band=0;int bandCount=0;
    int downSince=0,grabMs=0,layAt=0,tries=0,toldStage=-1,toldAt=0,toldX=0,toldY=0;
    long long toldHolder=-1;
    APos holderAt{};
};
struct Site { APos market{},depot{};int townX=0,townY=0,role=0; };
struct State {
    int seed=0;std::string name;
    std::map<std::string,Live> runs;
    std::map<std::array<int,3>,Site> sites;
};
State &state(World &w) {
    static State s;
    if(s.seed!=w.getSeed() || s.name!=w.getName()) { s=State{};s.seed=w.getSeed();s.name=w.getName(); }
    return s;
}
bool active(const Run &r) { return r.stage==Fetch || r.stage==Carried || r.stage==Dropped || r.stage==Taken; }
unsigned seedOf(const Run &r) { return wollay::landHash(Salt^0x73757070u,r.serial,r.day); }
std::string keyOf(const std::string &owner) { return "nova/supply/v1/run/"+owner; }
Live *liveOf(World &w,const Creature &p) {
    const auto owner=traveler::hex(p.m_legacySeal.data());
    if(owner.empty()) return nullptr;
    auto &runs=state(w).runs;
    auto it=runs.find(owner);
    if(it==runs.end()) {
        Live l;BytesIO b;bool found=false;
        if(w.m_database.isOpen() && w.m_database.readOptional(keyOf(owner),b,found) && found && b.size()==sizeof(Run)) {
            Run r;
            if(b.take(r) && r.magic==RunMagic) l.run=r;
        }
        // A crate in someone's arms when the world closed lies where it was last on the ground.
        if(l.run.stage==Carried || l.run.stage==Taken) l.run.stage=Dropped;
        it=runs.emplace(owner,l).first;
    }
    return &it->second;
}
void keep(World &w,const Creature &p,const Run &r) {
    const auto owner=traveler::hex(p.m_legacySeal.data());
    if(!owner.empty() && w.m_database.isOpen()) w.m_database.write(keyOf(owner),reinterpret_cast<const char *>(&r),sizeof(r));
}
bool near2(int ax,int ay,int bx,int by,int reach) { return sq((long long)ax-bx)+sq((long long)ay-by)<=sq((long long)reach); }
void tell(World &w,const Creature &p,const Live &l,ServerUpdates &out,int stage=-1,int coin=0,unsigned extra=0,const Run *shown=nullptr) {
    const Run &r=shown?*shown:l.run;
    ServerUpdates::ScarPassage e{};
    e.reply=Reply;e.player=p.m_id;e.worldSeed=w.getSeed();
    e.move=stage>=0?stage:r.stage;e.layer=r.kind;
    APos at(Fixed(r.sx)+.5f,Fixed(r.sy)+.5f,Fixed(r.sz));
    if(e.move==Dropped) at=APos(Fixed(r.cx)+.5f,Fixed(r.cy)+.5f,Fixed(r.cz));
    if(e.move==Taken) at=l.holderAt;
    if(e.move==Carried) at=APos(Fixed(r.hx)+.5f,Fixed(r.hy)+.5f,Fixed(0));
    e.position=at;e.deepest=shown?0:l.holder;
    e.anchor=(static_cast<long long>(r.spot[0])<<32)|static_cast<long long>(unsigned(r.spot[1]));e.depth=r.spot[2];
    e.discoveries=extra|((r.flags&CampSited)?unsigned(Sited):0u);
    e.archiveDone=coin;
    out.scarPassages.push_back(e);
}
// ---- the crate on the ground ------------------------------------------------------------------------
Zone *zoneAt(World &w,int x,int y) { return x<0 || y<0?nullptr:w.zone(x/256,y/256); }
int crateIndex(const Zone &z,int serial) {
    for(size_t i=0;i<z.m_items.size();++i)
        if(crate(z.m_items[i].item) && (z.m_items[i].item.modifier&0xffffu)==(unsigned(serial)&0xffffu)) return int(i);
    return -1;
}
void changed(Zone &z,ServerUpdates &out) { z.m_modified=true;out.items.push_back(ServerUpdates::ItemListPacket(z)); }
void removeCrate(World &w,const Run &r,ServerUpdates &out) {
    Zone *z=zoneAt(w,r.cx,r.cy);
    if(!z) return;
    bool any=false;
    for(int i=crateIndex(*z,r.serial);i>=0;i=crateIndex(*z,r.serial)) { z->m_items.erase(z->m_items.begin()+i);any=true; }
    if(any) changed(*z,out);
}
// The crate lies at cx,cy,cz whenever its zone is loaded (a zone saved without it gets it back).
bool layCrate(World &w,const Run &r,ServerUpdates &out) {
    Zone *z=zoneAt(w,r.cx,r.cy);
    if(!z) return false;
    if(crateIndex(*z,r.serial)>=0) return true;
    Zone::ZoneItem d;
    d.item=crateItem(unsigned(r.serial));
    d.position={Fixed(r.cx)+.5f,Fixed(r.cy)+.5f,Fixed(r.cz)+.05f};
    d.rotation=float((r.serial*37)%360);d.scale=.09f;d.dropDay=w.m_day;
    z->m_items.push_back(d);
    changed(*z,out);
    return true;
}
// The first floor of any kind under high in this column with room for a crate on it, or NoGround.
int floorTop(World &w,int x,int y,int high,int low) {
    if(w.getBlock(x,y,high,nullptr).isSolid()) return NoGround;
    for(int z=high-1;z>=low;--z) {
        const Block &b=w.getBlock(x,y,z,nullptr);
        if(b.blockType()==BlockWater || b.blockType()==BlockWet) return NoGround;
        if(b.isSolid()) return z;
    }
    return NoGround;
}
// A free place to stand a crate near x,y about height z (z becomes the crate's own level).
bool settle(World &w,int &x,int &y,int &z,int reach) {
    for(int ring=0;ring<=reach;++ring) for(int k=0;k<(ring?8:1);++k) {
        const float a=float(k)*.7854f;
        const int px=x+int(std::lround(std::cos(a)*float(ring))),py=y+int(std::lround(std::sin(a)*float(ring)));
        const int top=floorTop(w,px,py,z+2,z-6);
        if(top==NoGround) continue;
        x=px;y=py;z=top+1;
        return true;
    }
    return false;
}
void setDownAt(World &w,const Creature &p,Live &l,const APos &at,int feet,ServerUpdates &out) {
    Run &r=l.run;
    int x=int(at[0]),y=int(at[1]),z=feet;
    if(!settle(w,x,y,z,2)) { x=int(at[0]);y=int(at[1]);z=feet; }
    r.cx=x;r.cy=y;r.cz=z;r.stage=Dropped;
    l.holder=0;l.downSince=w.getClock();l.grabMs=0;
    layCrate(w,r,out);
    keep(w,p,r);
    ServerUpdates::SoundPacket thud;
    thud.sound=SoundDrop;thud.pitch=.8f;thud.volume=.7f;thud.position=AVec(at);
    out.sounds.push_back(thud);
}
// ---- what a cook asks ------------------------------------------------------------------------------
// The nearest other town by land whose market the order could be waiting at.
bool farMarket(World &w,const Site &s,int &x,int &y,int &z) {
    const int rx=s.townX/BlocksPerSceneryRecord,ry=s.townY/BlocksPerSceneryRecord;
    long long best=-1;
    for(int dx=-2;dx<=2;++dx) for(int dy=-2;dy<=2;++dy) {
        const auto *r=w.getRecord(rx+dx,ry+dy);
        if(!r || r->kind!=Region::Record::SceneryCity) continue;
        const int ox=int(r->center[0]),oy=int(r->center[1]);
        const long long d=sq((long long)ox-s.townX)+sq((long long)oy-s.townY);
        if(d<500ll*500ll || d>5200ll*5200ll || sea::crossesSea(s.townX,s.townY,ox,oy)) continue;
        const auto plan=wollay::townPlan(r->seed,ox,oy,r->radius);
        if(wollay::grandCapital(plan)) continue;
        int mx=ox,my=oy,mz=wollay::townPublicFloor(plan,int(r->height))+1;
        if(plan.compact && wollay::organic::active(plan)) {
            const wollay::WardPoint stall{72,13};
            mx=wollay::wardX(plan,stall);my=wollay::wardY(plan,stall);
            mz=wollay::wardFloor(plan,wollay::townPublicFloor(plan,int(r->height)),stall)+1;
        }
        if(best<0 || d<best) { best=d;x=mx;y=my;z=mz; }
    }
    return best>=0;
}
void campPoint(const Run &r,int &x,int &y) {
    const unsigned h=wollay::landHash(seedOf(r),r.turn,0x63616d70);
    const float a=float(h%360u)*.0174533f,reach=250.f+float((h>>9)%90u);
    x=r.townX+int(std::lround(std::cos(a)*reach));y=r.townY+int(std::lround(std::sin(a)*reach));
}
// Test harness only (NOVA_PLAYTEST_UI): NOVA_SUPPLY_RUN=1..3 makes every cook ask, for that kind of run.
int forcedKind() {
    static const int kind=[] {
        const wchar_t *ui=_wgetenv(L"NOVA_PLAYTEST_UI"),*v=_wgetenv(L"NOVA_SUPPLY_RUN");
        return ui && *ui && v?_wtoi(v):0;
    }();
    return kind>=Stolen && kind<=PickupFar?kind:0;
}
// Rare: on about one day in nine a given cook is short of a delivery, until someone sees to it.
bool offerFor(World &w,const Creature &p,const Creature &cook,const Run &last,Run &o) {
    const auto &slot=cook.m_entityData.spawnSlot;
    const auto &sites=state(w).sites;
    const auto found=sites.find({slot[0],slot[1],slot[2]});
    if(found==sites.end()) return false;
    const Site &s=found->second;
    const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^0x73757070u^(unsigned(w.m_day)*2654435761u),slot[0]*8+(slot[2]&7),slot[1]);
    const int forced=forcedKind();
    if(!forced && (last.doneDay==w.m_day || h%9u)) return false;
    o=Run{};
    o.spot[0]=slot[0];o.spot[1]=slot[1];o.spot[2]=slot[2];
    o.role=s.role;o.townX=s.townX;o.townY=s.townY;
    o.hx=int(cook.m_entityData.position[0]);o.hy=int(cook.m_entityData.position[1]);
    o.level=(std::max)(1,int(p.m_entityData.level));
    o.serial=int(((h>>5)^unsigned(w.getClock()))&0xffffu);o.day=w.m_day;
    int kind=forced?forced:Stolen+int((h>>8)%3u);
    if(kind==PickupFar && !farMarket(w,s,o.sx,o.sy,o.sz)) kind=Pickup;
    if(kind==Pickup) {
        // The baker's and the keeper's crate waits among the market stalls; the grill keeper's own at the depot.
        const APos &at=s.role==wollay::Merchant?s.depot:s.market;
        o.sx=int(at[0]);o.sy=int(at[1]);o.sz=int(at[2]);
    }
    o.kind=kind;
    if(kind==Stolen) campPoint(o,o.sx,o.sy);
    o.cx=o.sx;o.cy=o.sy;o.cz=o.sz;
    return true;
}
// ---- the robbers ------------------------------------------------------------------------------------
Creature *grabber(World &w,const Live &l) {
    for(int i=l.bandCount-1;i>=0;--i)
        if(auto *c=w.creatureByID(l.band+i); c && c->m_entityData.hp>0 && phaseOf(c->m_entityData.questZone[2])!=Fled) return c;
    return nullptr;
}
void raiseRobbers(World &w,Creature &p,Live &l,int count,bool fromCover,ServerUpdates &out) {
    Run &r=l.run;
    const auto &e=p.m_entityData;
    const int P=(std::max)(1,int(e.level)),roadZ=feetOf(p);
    const float hpScale=P<=2?.75f:P<=5?.9f:1.f,damageScale=P<=2?.55f:P<=5?.8f:1.f;
    APos eye=e.position;eye[2]+=Fixed(e.appearance.size[2]*.35f);
    float hx=0,hy=1;heading(p,hx,hy);
    l.band=BandBase|(static_cast<long long>(r.serial&0xffff)<<8);l.bandCount=0;
    const unsigned seed=seedOf(r);
    for(int i=0;i<count;++i) {
        const unsigned h=wollay::landHash(seed,i,0x726f62);
        APos spot;
        bool placed=fromCover && cover(w,e.position,roadZ,hx,hy,h,i,false,eye,spot);
        for(int a=0;a<10 && !placed;++a) {
            const float turn=float((h>>4)%360u)*.0174533f+float(a)*.9f,reach=9.f+float(a%3)*3.f;
            const int x=int(e.position[0])+int(std::lround(std::cos(turn)*reach)),y=int(e.position[1])+int(std::lround(std::sin(turn)*reach));
            const int top=groundTop(w,x,y,roadZ+4,roadZ-4);
            if(top==NoGround) continue;
            spot=APos(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1));placed=true;
        }
        if(!placed) continue;
        const long long id=l.band+l.bandCount;
        auto *c=raise(w,id,Robber,(std::max)(1,P-int((h>>3)&1)*(P>2?1:0)),spot,tag(Robber,Sprung,l.bandCount==0,int(h>>17)&0x7f),true,h,
                      knives[h%6],hpScale,damageScale,false);
        if(!c) continue;
        ++l.bandCount;
        c->m_aggro[p.m_id]=2.f;
        auto &d=c->m_entityData;
        AVec to(e.position-d.position);to[2]=0;
        if(to.squaredLength()>.01f) to.normalize();
        d.velocity=AVec(to[0]*5.f,to[1]*5.f,11.f);
        d.rotation[2]=float(std::atan2(double(-to[0]),double(to[1]))*57.2957795);
        dust(spot,out);
    }
}
// The stolen shipment's camp: laid at the first camp site near its point once its owner comes near.
bool siteCamp(World &w,Creature &p,Live &l,ServerUpdates &out) {
    Run &r=l.run;
    if(++l.tries%4) return false; // every two seconds
    const int feet=feetOf(p);
    const unsigned seed=seedOf(r);
    const int ground=groundTop(w,r.sx,r.sy,feet+60,feet-60);
    int fx=0,fy=0,fz=0;
    if(ground!=NoGround && campSite(w,r.sx,r.sy,ground,seed,fx,fy,fz)) {
        r.sx=fx;r.sy=fy;r.sz=fz;r.flags|=CampSited|CampLaid;
        layCamp(w,fx,fy,fz,seed,out,true);
        int x=fx+2,y=fy+2,z=fz+1;
        if(!settle(w,x,y,z,3)) { x=fx+2;y=fy+2;z=fz+1; }
        r.cx=x;r.cy=y;r.cz=z;
        l.tries=0;
        keep(w,p,r);
        return true;
    }
    if(l.tries<24) return false;
    l.tries=0;
    if(ground!=NoGround && !inTown(w,r.sx,r.sy)) {
        // No room for tents there: the thieves stand over the crate in the open.
        int x=r.sx,y=r.sy,z=ground+1;
        if(settle(w,x,y,z,5)) {
            r.sx=x;r.sy=y;r.sz=z;r.cx=x;r.cy=y;r.cz=z;r.flags|=CampSited;
            keep(w,p,r);
            return true;
        }
    }
    // Water or a cliff: they camped somewhere else round the town.
    ++r.turn;campPoint(r,r.sx,r.sy);
    r.cx=r.sx;r.cy=r.sy;
    keep(w,p,r);
    return true;
}
void campLife(World &w,Creature &p,Live &l,ServerUpdates &out) {
    Run &r=l.run;
    const int clock=w.getClock();
    if(unsigned(clock)-unsigned(l.layAt)<4000u) return;
    l.layAt=clock;
    const unsigned seed=seedOf(r);
    if(r.flags&CampLaid) layCamp(w,r.sx,r.sy,r.sz,seed,out,false);
    if(r.flags&BandRaised) return;
    r.flags|=BandRaised;
    const int count=r.level<3?2:3;
    if(r.flags&CampLaid) {
        l.band=BandBase|(static_cast<long long>(r.serial&0xffff)<<8);
        l.bandCount=raiseCampBand(w,r.sx,r.sy,r.sz,r.level,count,seed,l.band);
        // Camp bandits (Camper, Leader) guard their fire; they are not the crate-snatchers of the road.
        l.bandCount=0;
    } else raiseRobbers(w,p,l,count,false,out);
    keep(w,p,r);
}
// On the road home with another town's crate: thieves who watch for carried goods.
void waylay(World &w,Creature &p,Live &l,ServerUpdates &out) {
    Run &r=l.run;
    const auto &e=p.m_entityData;
    const int x=int(e.position[0]),y=int(e.position[1]);
    if(near2(x,y,r.sx,r.sy,300) || near2(x,y,r.townX,r.townY,340) || inTown(w,x,y) || (e.flags&(1<<CreatureFlagInWater))) return;
    r.flags|=Waylaid;
    keep(w,p,r);
    if(!forcedKind() && wollay::landHash(seedOf(r),r.day,0x616d62)%10u>=7u) return; // seven runs in ten
    raiseRobbers(w,p,l,r.level<3?2:3,true,out);
}
}

void seen(World &w,const Creature &cook,int role,const APos &market,const APos &depot,int townX,int townY) {
    if(!hosted(w)) return;
    const auto &slot=cook.m_entityData.spawnSlot;
    auto &site=state(w).sites[{slot[0],slot[1],slot[2]}];
    site.market=market;site.depot=depot;site.townX=townX;site.townY=townY;site.role=role;
}

bool lift(World &w,Creature &p,Zone &z,int index,ServerUpdates &out) {
    if(!hosted(w) || index<0 || index>=int(z.m_items.size()) || !crate(z.m_items[size_t(index)].item)) return false;
    const unsigned serial=z.m_items[size_t(index)].item.modifier&0xffffu;
    Live *l=liveOf(w,p);
    const bool mine=l && (l->run.stage==Fetch || l->run.stage==Dropped) && (unsigned(l->run.serial)&0xffffu)==serial;
    if(!mine) {
        // Another traveler's crate stays where it is. Nobody's (a run given up or finished while it lay out
        // of sight) is cleared away.
        for(const auto &entry:state(w).runs)
            if(active(entry.second.run) && (unsigned(entry.second.run.serial)&0xffffu)==serial) return false;
        z.m_items.erase(z.m_items.begin()+index);
        return true;
    }
    z.m_items.erase(z.m_items.begin()+index);
    l->run.stage=Carried;l->holder=p.m_id;l->holderAt=p.m_entityData.position;l->grabMs=0;
    keep(w,p,l->run);
    ServerUpdates::SoundPacket sound;
    sound.sound=SoundPickup;sound.pitch=.85f;sound.volume=1.f;sound.position=AVec(p.m_entityData.position);
    out.sounds.push_back(sound);
    return true;
}

void request(World &w,Creature &p,const Interaction &a,ServerUpdates &out) {
    if(!hosted(w) || p.m_entityData.hostilityType!=HostilityPlayer || std::memcmp(a.homeOwner,p.m_legacySeal.data(),16)) return;
    Live *l=liveOf(w,p);
    if(!l) return;
    Run &r=l->run;
    const int verb=a.unused12a;
    Creature *cook=nullptr;
    if(verb==Ask || verb==Accept || verb==Deliver)
        for(const auto &entry:w.m_creatures) {
            auto *c=entry.second;
            const wollay::cookorders::Dish *d=nullptr;
            if(c && c->m_entityData.hp>0 && c->m_entityData.spawnSlot==a.position && wollay::cookorders::menu(wollay::wardRole(*c),d)>0 &&
               w.interactionLine(p.sightPosition(),c->sightPosition(),9.f)) { cook=c;break; }
        }
    const bool sameCook=cook && r.spot[0]==a.position[0] && r.spot[1]==a.position[1] && r.spot[2]==a.position[2];
    switch(verb) {
    case Poll:
        tell(w,p,*l,out);
        return;
    case Ask: {
        if(!cook) return;
        if(active(r)) { tell(w,p,*l,out,-1,0,Asked|(sameCook?unsigned(ThisCook):0u));return; }
        Run offer;
        if(!offerFor(w,p,*cook,r,offer)) { tell(w,p,*l,out,Idle,0,Asked);return; }
        l->offer=offer;
        tell(w,p,*l,out,Offered,0,Asked|ThisCook,&l->offer);
        return;
    }
    case Accept:
        if(!cook || active(r) || l->offer.kind==NoKind || l->offer.spot[0]!=a.position[0] || l->offer.spot[1]!=a.position[1] ||
           l->offer.spot[2]!=a.position[2]) return;
        r=l->offer;r.stage=Fetch;l->offer=Run{};
        l->holder=0;l->band=0;l->bandCount=0;l->tries=0;l->toldStage=-1;
        keep(w,p,r);
        return;
    case SetDown:
        if(r.stage!=Carried || l->holder!=p.m_id) return;
        setDownAt(w,p,*l,p.m_entityData.position,feetOf(p),out);
        return;
    case Deliver: {
        if(!cook || !sameCook || r.stage!=Carried || l->holder!=p.m_id) return;
        // A free meal of the cook's own, and coin for the trouble (more for the camp and the long road).
        const int coin=(r.kind==Pickup?30:60)+(r.kind==Pickup?12:28)*r.level;
        auto give=[&](const Item &item) {
            ServerUpdates::ItemPickupPacket g;
            g.creatureId=p.m_id;g.item=item;
            out.pickedUpItems.push_back(g);
            if(&p==w.m_localPlayer) p.m_inventory.add(item);
        };
        const int metals[]={ItemMaterialCopper,ItemMaterialSilver,ItemMaterialGold};
        const int amounts[]={coin%100,coin/100%100,coin/10000};
        for(int i=0;i<3;++i) if(amounts[i]>0) {
            Item c;c.category=ItemCategoryCoin;c.id=CoinCoin;c.material=(unsigned char)metals[i];c.level=(short)amounts[i];
            give(c);
        }
        const int *list=nullptr;
        if(const int n=wollay::cookorders::specials(r.role,list))
            give(cooking::pack(cooking::specialDish(list[seedOf(r)%unsigned(n)]),(std::max)(1,int(p.m_entityData.level))));
        Run done=r;
        r=Run{};r.doneDay=w.m_day;
        l->holder=0;l->toldStage=Idle;l->toldHolder=0;
        keep(w,p,r);
        tell(w,p,*l,out,Done,coin,ThisCook,&done);
        return;
    }
    case Abandon:
        if(!active(r)) return;
        removeCrate(w,r,out);
        for(int i=0;i<l->bandCount;++i)
            if(auto *c=w.creatureByID(l->band+i)) c->m_despawnDistance=1.f;
        r=Run{};r.doneDay=w.m_day;
        l->holder=0;l->bandCount=0;
        keep(w,p,r);
        return;
    default:
        return;
    }
}

// A robber of a run: one of them goes for a crate that has been set down, and the one who has it
// makes off with it at a walk. False: it fights like any bandit.
bool robberStep(Creature *c,World *w,int ms,ServerUpdates *out) {
    for(auto &entry:state(*w).runs) {
        Live &l=entry.second;
        if(!l.bandCount || c->m_id<l.band || c->m_id>=l.band+l.bandCount) continue;
        const Run &r=l.run;
        auto &d=c->m_entityData;
        if(r.stage==Taken && l.holder==c->m_id) {
            c->m_aggro.clear();c->m_opponentId=0;c->clearPath();
            if(d.currentAbility!=AbilityNone) d.currentAbility=AbilityNone;
            const Creature *from=nullptr;float best=1e30f;
            for(auto &other:w->m_creatures) {
                auto *p=other.second;
                if(!p || p->m_entityData.hostilityType!=HostilityPlayer) continue;
                const float gap=AVec(p->m_entityData.position-d.position).squaredLength();
                if(gap<best) { best=gap;from=p; }
            }
            if(!from) return true;
            AVec away(d.position-from->m_entityData.position);away[2]=0;
            if(away.squaredLength()<.01f) away=AVec(1,0,0);
            away.normalize();
            d.acceleration=away*38.f;
            d.binaryToggles.fastMovement=false;
            d.rotation[2]=float(std::atan2(double(-away[0]),double(away[1]))*57.2957795);
            return true;
        }
        if(r.stage==Dropped && grabber(*w,l)==c) {
            const APos at(Fixed(r.cx)+.5f,Fixed(r.cy)+.5f,Fixed(r.cz));
            AVec gap(at-d.position);gap[2]=0;
            c->m_aggro.clear();c->m_opponentId=0;
            if(d.currentAbility!=AbilityNone) d.currentAbility=AbilityNone;
            if(gap.squaredLength()>1.5f*1.5f) {
                d.binaryToggles.fastMovement=true;
                WalkPathBehavior walk(.8f);walk.m_timer=0;walk.m_path.push_back(at);walk.Update(c,w,ms,out);
            } else {
                c->clearPath();d.acceleration={0,0,0};
                if(gap.squaredLength()>.04f) d.rotation[2]=float(std::atan2(double(-gap[0]),double(gap[1]))*57.2957795);
            }
            return true;
        }
        return false;
    }
    return false;
}

void tick(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    if(!hosted(w)) return;
    const int clock=w.getClock();
    for(auto *p:players) {
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer) continue;
        Live *l=liveOf(w,*p);
        if(!l) continue;
        Run &r=l->run;
        if(active(r)) {
            const auto &e=p->m_entityData;
            const int px=int(e.position[0]),py=int(e.position[1]);
            switch(r.stage) {
            case Fetch:
                if(r.kind==Stolen && !(r.flags&CampSited)) {
                    if(near2(px,py,r.sx,r.sy,100) && siteCamp(w,*p,*l,out)) l->toldStage=-1;
                    break;
                }
                if(r.kind==Stolen && near2(px,py,r.sx,r.sy,110)) campLife(w,*p,*l,out);
                if(near2(px,py,r.cx,r.cy,150)) layCrate(w,r,out);
                break;
            case Carried:
                l->holder=p->m_id;l->holderAt=e.position;
                if(e.hp<=0) { setDownAt(w,*p,*l,e.position,feetOf(*p),out);break; }
                if(r.kind==PickupFar && !(r.flags&Waylaid)) waylay(w,*p,*l,out);
                break;
            case Dropped: {
                if(near2(px,py,r.cx,r.cy,150)) layCrate(w,r,out);
                Creature *g=grabber(w,*l);
                bool at=false;
                if(g) {
                    AVec gap(APos(Fixed(r.cx)+.5f,Fixed(r.cy)+.5f,Fixed(r.cz))-g->m_entityData.position);gap[2]=0;
                    at=gap.squaredLength()<=2.f*2.f && unsigned(clock)-unsigned(l->downSince)>1000u;
                }
                l->grabMs=at?l->grabMs+500:0;
                if(at && l->grabMs>=1500) {
                    removeCrate(w,r,out);
                    r.stage=Taken;l->holder=g->m_id;l->holderAt=g->m_entityData.position;l->grabMs=0;
                    g->m_entityData.questZone[2]=rephase(g->m_entityData.questZone[2],Hauling)|0x80;
                    keep(w,*p,r);
                }
                break;
            }
            case Taken: {
                Creature *h=w.creatureByID(l->holder);
                const bool gone=!h || h->m_entityData.hp<=0;
                if(!gone) l->holderAt=h->m_entityData.position;
                const bool lost=!gone && AVec(l->holderAt-e.position).squaredLength()>55.f*55.f;
                if(gone || lost) {
                    // The crate is dropped where the thief fell, or where they gave up carrying it.
                    const int feet=int(l->holderAt[2])-1;
                    if(lost) { h->m_entityData.questZone[2]=rephase(h->m_entityData.questZone[2],Fled);h->m_despawnDistance=1.f; }
                    setDownAt(w,*p,*l,l->holderAt,feet,out);
                }
                break;
            }
            default: break;
            }
        }
        // The owner hears of every change, and each second where a thief is carrying the crate.
        const bool moved=r.stage==Taken && unsigned(clock)-unsigned(l->toldAt)>=1000u;
        if(l->toldStage!=r.stage || l->toldHolder!=l->holder || l->toldX!=r.sx || l->toldY!=r.sy || moved) {
            l->toldStage=r.stage;l->toldHolder=l->holder;l->toldX=r.sx;l->toldY=r.sy;l->toldAt=clock;
            tell(w,*p,*l,out);
        }
    }
}
} } }
