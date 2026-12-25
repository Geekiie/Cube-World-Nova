#include "cube/VigilReach.h"
#include "cube/VigilForge.h"
#include "cube/VigilPlacement.h"
#include "cube/VigilMail.h"
#include <random>
#include "cube/VigilRoster.h"
#include "cube/VigilLand.h"
#include "cube/World.h"
#include "cube/TalkHold.h"
#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/BytesIO.h"
#include "cube/TravelerIdentity.h"
#include "cube/PartyDowned.h"
#include "cube/LivingLegacy.h"
#include "cube/SoundIds.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <type_traits>
#include <cstddef>

namespace cube::vigil {
namespace {
constexpr char Ledger[]="nova/ash/2";
template<class T> bool load(World &w,const std::string &key,T &value) {
    BytesIO in; bool present=false;
    if(!w.m_database.readOptional(key,in,present))return false;
    if(!present)return true;
    // Preserve the complete v2 prefix. The former fourth health charge
    // becomes the first mana charge, without refilling a spent flask.
    if constexpr(std::is_same_v<T,Passport>) {
        if(in.size()==offsetof(Passport,bag)) {
            value=Passport{};in.read(&value,in.size());
            if(value.ashen){value.bag.allotted=1;if(value.charges){--value.charges;value.bag.blue=1;}}
            return value.version==2;
        }
    } else if constexpr(std::is_same_v<T,Record>) {
        if(in.size()==offsetof(Record,gifts)) {
            value=Record{};in.read(&value,in.size());return value.version==2;
        }
    }
    return in.size()==sizeof(T)&&in.take(value)&&value.version==2;
}
template<class T> bool save(World &w,const std::string &key,const T &v) {
    return w.m_database.write(key,reinterpret_cast<const char *>(&v),sizeof(v));
}
// Persist the already-rolled goods and the claim in the same transaction.
// A lost connection or a full disk must never require a second loot roll.
struct Parcel {
    unsigned version=2, count=0;
    Item items[3*Count];
    bool add(Item item) {
        if(count>=3*Count || item.spiritCount<0 || item.spiritCount>Item::SpiritCapacity-2)return false;
        static thread_local std::mt19937 rng(std::random_device{}());
        Stamp id;do {id.lo=rng();id.hi=rng();}while(!id.valid());
        std::memcpy(item.spirits+Item::SpiritCapacity-2,&id,sizeof(id));
        items[count++]=item;return true;
    }
};
std::string address(const Session &s){return traveler::key("nova/ash/2/gifts/",s.seal.data());}
bool pending(World &w,const Session &s,Parcel &box) {
    return load(w,address(s),box) && box.count<=3*Count;
}
void post(Creature &p,ServerUpdates &out,const Parcel &box,unsigned first=0) {
    for(unsigned i=first;i<box.count;++i) {
        ServerUpdates::ItemPickupPacket award{};
        award.creatureId=p.m_id;award.item=box.items[i];out.pickedUpItems.push_back(award);
    }
}
void acknowledge(World &w,Session &s,const Interaction &q) {
    if(q.type!=InteractionUseObject || q.position[2]!=0x56474d31)return;
    Parcel box;if(!pending(w,s,box))return;
    for(unsigned i=0;i<box.count;++i) {
        const auto id=ticket(box.items[i]);
        if(!id.valid() || id.lo!=unsigned(q.position[0]) || id.hi!=unsigned(q.position[1]))continue;
        box.items[i]=box.items[--box.count];
        box.items[box.count]=Item{};
        if(save(w,address(s),box))s.retry=box.count?5000:-1;
        return;
    }
}
void redeliver(World &w,Creature &p,Session &s,ServerUpdates &out) {
    Parcel box;s.retry=5000;
    if(!pending(w,s,box))return;
    post(p,out,box);
    if(!box.count)s.retry=-1;
}
bool commit(World &w,const Record &r,Session *s=nullptr,const Passport *book=nullptr,const Parcel *box=nullptr) {
    auto &v=*w.m_vigil;
    if(!v.writable || !w.m_database.writeAtomically([&]{
        return save(w,Ledger,r)&&(!s||save(w,s->key,*book))&&(!box||save(w,address(*s),*box));
    }))return false;
    v.record=r;v.dirty=false;v.beat=0;
    if(s)s->book=*book;
    return true;
}
Session *session(World &w,Creature &p) {
    auto &v=*w.m_vigil;
    if(p.m_legacySeal==traveler::Seal{}||!v.writable)return nullptr;
    auto &s=v.party[p.m_id];
    if(s.loaded && s.seal!=p.m_legacySeal)s=Session{};
    if(!s.loaded) {
        s.key=traveler::key("nova/ash/2/visitors/",p.m_legacySeal.data());
        if(!load(w,s.key,s.book)||!s.book.sane())return nullptr;
        s.seal=p.m_legacySeal;s.loaded=true;
        // Old saves kept exact coordinates in the one-zone plan. Keep their
        // progression and checkpoint, but never stand them inside new solids.
        BytesIO marker,prior;bool marked=false,existing=false;
        const auto key=traveler::key("nova/ash/terrain3/arrived/",s.seal.data());
        if(w.m_database.readOptional(key,marker,marked)&&!marked&&
           w.m_database.readOptional(s.key,prior,existing)) {
            s.relocate=existing;
            const char layout=3;
            w.m_database.write(key,&layout,1);
        }
        // The former open exit could leave a returning character beyond the
        // new portcullis. Recover just that entrance position via the normal
        // checkpoint receipt, even if the old terrain migration already ran.
        const auto &at=p.m_entityData.position;
        const auto &wall=sites[2];
        const int y=int(at[1])-wall.y();
        if(!(v.record.bosses&bit(2)) && std::abs(int(at[0])-wall.x())<=14 &&
           y<=vordtDoor().y && y>=portal(2).y-6 && std::abs(int(at[2])-wall.z)<=5)
            s.relocate=true;
    }
    return &s;
}
float distance2(const Point &a,const Point &b) {
    return plasma::Vector<3,float>(a-b).squaredLength();
}
Point pad(int i,int j,int edge=360) {
    const auto &a=sites[i],&b=sites[j];
    int offset=0;
    for(int n=0;n<Roads;++n) {
        auto link=links[n];
        if((link.a==i&&link.b==j)||(link.b==i&&link.a==j)){offset=seam(n);break;}
    }
    return {Fixed(a.x()+(a.col==b.col?offset:edge*(b.col-a.col)))+.5f,
            Fixed(a.y()+(a.row==b.row?offset:edge*(b.row-a.row)))+.5f,Fixed(a.z)};
}
void playAt(ServerUpdates &out,const Point &at,int id,float pitch=1.f,float volume=.75f) {
    ServerUpdates::SoundPacket s;
    s.sound=id;s.volume=volume;s.pitch=pitch;
    s.position=plasma::Vector<3,float>(at);out.sounds.push_back(s);
}
// Match WorldUpdate's ordinary ground pickup at the collector. One cue for
// the committed action, even when a coffer grants several items. Redelivery
// and inventory reconciliation never play it again.
void pickupSound(ServerUpdates &out,const Creature &p) {
    const float pitch=1.f+float(std::rand())*.1f/float(RAND_MAX);
    playAt(out,p.m_entityData.position,SoundPickup,pitch,1.f);
}
void glint(ServerUpdates &out,const Point &at,int count) {
    ServerUpdates::ParticlePacket b;
    b.position=at;b.color={1.f,.54f,.16f,.92f};b.count=count;b.size=.16f;
    b.spread=1.25f;b.acceleration={0,0,1.8f};out.particles.push_back(b);
}
void fx(ServerUpdates &out,const Point &at,int sound,int count) {
    glint(out,at,count);
    playAt(out,at,sound,.85f,.6f);
}
void send(World &w,Creature &p,ServerUpdates &out,Notice action=Sync,int site=-1,long long actor=0) {
    auto &v=*w.m_vigil;
    const auto &r=v.record;
    ServerUpdates::ScarPassage e{};
    e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Receipt+action;
    e.position=p.m_entityData.position;e.anchor=actor;e.layer=site;
    e.deepest=(static_cast<long long>(r.gates)<<32)|r.bosses;
    e.discoveries=r.fires;e.archiveDone=int(r.story);e.move=int(v.phases);
    auto it=v.party.find(p.m_id);
    const int mark=it==v.party.end()?0:int(it->second.book.checkpoint);
    e.depth=static_cast<long long>((v.phases>>32)<<32)|mark;
    if(brokenCourt(v))e.depth|=LowerCourtFlag;
    if(valid(site))e.depth|=(v.scene[site]<<8)|(static_cast<long long>(v.director[site])<<16);
    // Carry secondary fires and personal charges in a separate typed
    // receipt, preserving the wire width and signed travel coordinates.
    // Remote clients may still be showing the previous world. Until the
    // field-ready packet, send public state only and do not advance a mirror.
    if(action!=Carriage && action!=Ascend && !p.m_awaitingField &&
       it!=v.party.end() && it->second.loaded && it->second.seal==p.m_legacySeal) {
        auto &owner=it->second;
        const auto &b=owner.book;
        // Enqueuing a delta does not mean the guest applied it. Periodically
        // repeat just the pages this guest has been sent, even if they are
        // now empty. This repairs a missed count or debit without granting
        // another item, replaying an action, or rewriting a save.
        const bool repeat=action==Sync && &p!=w.m_localPlayer && owner.repeatIn<=0;
        if(repeat)owner.repeatIn=2100;
        static_assert(std::is_trivially_copyable_v<Supplies>);
        const auto *data=reinterpret_cast<const char *>(&b.bag);
        auto *mirror=reinterpret_cast<char *>(&owner.lastSent);
        for(int offset=0;offset<int(sizeof(Supplies));offset+=32) {
            const int count=(std::min)(32,int(sizeof(Supplies))-offset);
            if(!std::memcmp(data+offset,mirror+offset,count) &&
               !(offset==0 && (owner.full || owner.offered!=r.gifts)) &&
               !(repeat && owner.posted.test(offset/32)))continue;
            owner.posted.set(offset/32);
            ServerUpdates::ScarPassage page{};
            page.player=e.player;page.worldSeed=e.worldSeed;page.reply=Receipt+Stores;
            page.layer=offset;page.move=int(r.gifts);
            char bytes[32]={};std::memcpy(bytes,data+offset,count);
            std::memcpy(&page.depth,bytes,8);std::memcpy(&page.deepest,bytes+8,8);
            std::memcpy(&page.anchor,bytes+16,8);std::memcpy(&page.discoveries,bytes+24,4);
            std::memcpy(&page.archiveDone,bytes+28,4);
            out.scarPassages.push_back(page);
            std::memcpy(mirror+offset,data+offset,count);
        }
        owner.full=false;owner.offered=r.gifts;
        ServerUpdates::ScarPassage k{};
        k.player=e.player;k.worldSeed=e.worldSeed;k.reply=Receipt+Pack;
        k.depth=static_cast<long long>((std::uint64_t(r.quests)<<32)|r.embers);
        k.deepest=static_cast<long long>((std::uint64_t(r.paths[1])<<32)|r.paths[0]);
        k.discoveries=b.shards;k.move=int(b.chests);k.layer=int(b.honors);
        k.archiveDone=b.charges|(b.upgrades<<8)|(b.ashen<<16);
        k.anchor=b.finds;
        out.scarPassages.push_back(k);
    }
    out.scarPassages.push_back(e);
}
void move(World &w,Creature &p,ServerUpdates &out,const Point &at,int site,Notice why) {
    auto &b=p.m_entityData;b.position=at;b.position[2]+=Fixed(.5f*b.appearance.size[2]);b.velocity={0,0,0};b.acceleration={0,0,0};b.retreat={0,0,0};
    if(downed::isDowned(p))p.m_downAnchor=b.position;
    p.m_fallStartHeight=float(b.position[2]);send(w,p,out,why,site);fx(out,at,SoundMagic02,24);
}
void notify(World &w,ServerUpdates &out,int i) {
    for(const auto &entry:w.m_creatures) {
        auto *p=entry.second;
        if(p&&p->m_entityData.hostilityType==HostilityPlayer&&where(p->m_entityData.position)==i)
            send(w,*p,out,Sync,i);
    }
}
// Keep a short shared shot on the receiving side of a crossing. A later
// passenger may enter the shot in progress. Never restart a boss scene.
void crossing(World &w,ServerUpdates &out,int i,int reel) {
    auto &v=*w.m_vigil;
    if(!reel||v.director[i]>0||phase(v.phases,i)||(v.record.story&End&&i==20))return;
    v.scene[i]=reel;v.director[i]=reel==8?5600:3200;notify(w,out,i);
}
bool fighting(World &w) {
    if(w.m_vigil->phases)return true;
    for(const auto &r:w.m_vigil->party)if(r.second.transit)return true;
    for(const auto &entry:w.m_creatures) {
        const auto *c=entry.second;
        if(c&&c->m_entityData.hostilityType==HostilityPlayer&&downed::holds(*c))return true;
        if(!c || c->m_entityData.hp<=0 || !foe(c->m_entityData.questZone[2]))continue;
        auto nearby=[&](long long id) {
            const auto *p=w.creatureByID(id);
            return p&&p->m_entityData.hp>0&&p->m_entityData.hostilityType==HostilityPlayer&&
                distance2(c->m_entityData.position,p->m_entityData.position)<55*55;
        };
        for(const auto &a:c->m_aggro)if(nearby(a.first))return true;
        // Concealment drops threat, but the fight is still in progress.
        for(auto id:c->m_fightingPlayers)if(nearby(id))return true;
    }
    return false;
}
void doors(World &w,ServerUpdates &out,std::set<Zone *> &changed) {
    // The gate to the banner ledge opens with Vordt, without a lever.
    const int gx=sites[2].x()/256,gy=(sites[2].y()-84)/256;
    if(auto *z=w.zone(gx,gy))for(int k=0;k<int(z->m_objects.size());++k) {
        auto &o=z->m_objects[k];
        if(o.unused38!=tag(2,BasinDoor))continue;
        const bool shut=!defeated(w,2);
        if(bool(o.active)==shut)break;
        w.setObjectActive(&o,&out,shut);
        out.objects.emplace_back(plasma::Vector<3,int>(gx,gy,k),o);
        changed.insert(z);
        break;
    }
    for(int n=0;n<Roads;++n) {
        if(!door(n))continue;
        const auto at=pad(links[n].a,links[n].b);
        const int x=int(at[0])/256,y=int(at[1])/256;
        auto *z=w.zone(x,y);if(!z)continue;
        for(int k=0;k<int(z->m_objects.size());++k) {
            auto &o=z->m_objects[k];if(!fixture(o.unused38))continue;
            const int road=slot(o.unused38)-Gate;
            if(road!=n)continue;
            const bool locked=!(w.m_vigil->record.gates&bit(road));
            if(bool(o.active)==locked)continue;
            w.setObjectActive(&o,&out,locked);
            out.objects.emplace_back(plasma::Vector<3,int>(x,y,k),o);
            changed.insert(z);
        }
    }
}
Item grant(World &w,Creature &p,int i,bool bossReward) {
    const int level=(std::max)(sites[i].level,p.m_entityData.level);
    const auto quality=bossReward?(i==20||i==29||i==23?ItemRarityYellow:ItemRarityPurple):ItemRarityBlue;
    return ((i%2!=0)==bossReward)?w.randomWeapon(level,quality,p.m_entityData.classType):
                                w.randomArmor(level,quality,p.m_entityData.classType);
}
bool award(World &w,Creature &p,ServerUpdates &out,Session &s,const Passport &b,
           const Record &r,int i,bool gear,bool relic) {
    Parcel box;if(!pending(w,s,box))return false;
    const unsigned first=box.count;
    if(gear && !box.add(grant(w,p,i,false)))return false;
    if(relic && !box.add(grant(w,p,i,true)))return false;
    if(!commit(w,r,&s,&b,&box))return false;
    s.retry=5000;post(p,out,box,first);glint(out,p.m_entityData.position,18);pickupSound(out,p);
    return true;
}
}

bool active(const World &w){return bool(w.m_vigil);}
void enter(World &w) {
    w.m_vigil=std::make_shared<State>();
    auto &v=*w.m_vigil;
    v.personalReady=w.m_layoutSource!=LayoutSource::VigilHost && !w.m_client;
    w.m_hasMarketWard=w.m_livingGeography=w.m_compactSettlements=true;
    w.m_marketTerritories=7;w.m_archivalStories=false;
    if(!w.m_client && w.m_layoutSource==LayoutSource::LocalSave) {
        Record r;
        v.writable=load(w,Ledger,r) && !(r.bosses>>Count) && !(r.fires>>Count) && !(r.gates>>Roads);
        if(v.writable) {
            // Existing kindled shrines must gain the first destination as well.
            if(r.story&Kindled){unlock(r,1);light(r,2);}
            if(r.story&Crown){unlock(r,19);light(r,20);}
            vordtArrival(r,false);
            v.record=r;
        }
    }
}
int cap(const World &w){return active(w)?ceiling(w.m_vigil->record):0;}
bool defeated(const World &w,int i){return active(w)&&valid(i)&&(w.m_vigil->record.bosses&bit(i));}
bool slain(const World &w,int t) {
    if(!active(w)||!marked(t)||!valid(area(t)))return false;
    const auto &r=w.m_vigil->record;
    if(!accessible(r,area(t)))return true;
    if(r.dead[area(t)]&invasion(t))return true;
    if(slot(t)==Boss || (foe(t)&&subordinate(t)))return defeated(w,area(t));
    if(t==tag(21,21)&&(r.story&Contraption))return true;
    if(t==tag(11,10)&&(r.story&Mimic))return true;
    if(t==tag(27,19)&&(r.story&Bridge))return true;
    if(t==tag(8,21)&&(r.quests&Horace))return true;
    if(t==tag(20,FirstNPC))return !has(r.bosses,bit(20))||!(r.story&Sight);
    if(t==tag(12,FirstNPC))return !(r.quests&PromiseKept);
    if(t==tag(1,Secondary))return !(r.quests&Freed)||(r.quests&(Sent|Lost|Saved));
    if(t==tag(1,FirstNPC+6))return !(r.quests&Saved);
    if(t==tag(9,Secondary))return !(r.quests&Armour);
    if(t==tag(11,FirstNPC))return !(r.quests&Soup);
    if(t==tag(9,FirstNPC))return !(r.quests&Meeting)||(r.quests&Tell);
    if(t==tag(7,FirstNPC))return !(r.quests&Meeting);
    if(t==tag(2,FirstNPC))return r.quests&Freed;
    return slot(t)<32&&(r.dead[area(t)]&bit(slot(t)));
}
int experience(World &w,int t,Creature &p) {
    if(!foe(t)||subordinate(t)||slain(w,t)||p.m_entityData.level>=cap(w))return 0;
    const int ahead=p.m_entityData.level-sites[area(t)].level;
    if(ahead>5)return 0;
    const float pace=ahead>2?.25f:ahead>0?.72f:ahead<0?1.55f:1.f;
    // Skipping both expansions and the optional sanctuaries leaves a long
    // jump from the Archives to the Kiln. Pay it on the final two victories,
    // using the same level-gap falloff and the ordinary class XP system.
    const float share=slot(t)!=Boss?.105f:area(t)==14?1.8f:area(t)==15?4.f:.81f;
    return int(p.maxExperience()*share*pace+.5f);
}
Point arrival(int fire) {
    if(!validFire(fire))return camp(0);
    const int i=fire%Count;
    if(fire<Count)return camp(i);
    const Pad q=fire<2*Count?bossFire(i):outpost(i,fire/Count-2);
    const int x=sites[i].x()+q.x+4, y=sites[i].y()+q.y;
    return {Fixed(x)+.5f,Fixed(y)+.5f,Fixed(fire<2*Count?sites[i].z-(i==3?GreatwoodDrop:0):ground(x,y))+.1f};
}
void engage(World &w,int i,int stage,ServerUpdates &out) {
    if(!active(w)||w.m_client||!valid(i)||unsigned(stage)>3||defeated(w,i))return;
    auto &v=*w.m_vigil;
    if(i==2&&!stage)vordtArrival(v.record,false);
    if(phase(v.phases,i)==stage)return;
    if(!stage)for(auto it=v.fallen.begin();it!=v.fallen.end();) {
        if(it->second==i)it=v.fallen.erase(it);else ++it;
    }
    v.phases=(v.phases&~(std::uint64_t(3)<<(2*i)))|(std::uint64_t(stage)<<(2*i));
    v.director[i]=(stage==1||(i==3&&stage==2))?2300:stage?1450:0;v.scene[i]=stage;
    v.grace[i]=7500;notify(w,out,i);
}
void kill(World &w,int t,ServerUpdates &out) {
    if(w.m_client||!foe(t)||subordinate(t)||!active(w)||slain(w,t))return;
    const int i=area(t);auto &v=*w.m_vigil;
    if(slot(t)==Boss) {
        v.phases&=~(std::uint64_t(3)<<(2*i));v.record.bosses|=bit(i);
        v.director[i]=(i==20||i==29)?8200:3600;v.scene[i]=4;
        if(i==2)vordtArrival(v.record,false);
        if(i==0)v.record.story|=Sword;
        if(i==5)v.record.story|=Doll;
        if(i==29)v.record.story|=Blood;
        if(i==9 && (v.record.quests&Sent))
            v.record.quests|=(v.record.quests&(Armour|Patches))?Saved:Lost;
        if(i==10&&has(v.record.quests,Safe|Quiet))v.record.quests|=Vengeance;
    } else v.record.dead[i]|=bit(slot(t))|invasion(t);
    if(t==tag(21,21))v.record.story|=Contraption;
    if(t==tag(11,10))v.record.story|=Mimic;
    if(t==tag(27,19))v.record.story|=Bridge;
    if(t==tag(8,21))v.record.quests|=Horace;
    v.dirty=true;
    commit(w,v.record);
    if(slot(t)==Boss) {
        for(auto it=v.fallen.begin();it!=v.fallen.end();) {
            if(it->second==i)it=v.fallen.erase(it);else ++it;
        }
        notify(w,out,i);
    }
}

void fixtures(World &w,Zone &z) {
    const int i=district(z.m_position[0],z.m_position[1]);
    if(!valid(i))return;
    const auto &s=sites[i];
    auto here=[&](int x,int y){return Point(Fixed(s.x()+x)+.5f,Fixed(s.y()+y)+.5f,Fixed(s.z));};
    auto put=[&](int k,int type,Point pos,float width,float depth,float height,int rot=0) {
        if(int(pos[0])/256!=z.m_position[0]||int(pos[1])/256!=z.m_position[1])return;
        Zone::Object o;o.type=type;o.rotation=rot;o.position=pos;o.size={width,depth,height};
        o.unused38=tag(i,k);o.transitionTime=1000;
        if(k==BasinDoor)o.active=!defeated(w,2);
        if(k>=Gate&&k<Lift)o.active=!(w.m_vigil->record.gates&bit(k-Gate));
        z.m_objects.push_back(o);
    };
    auto surface=[&](Pad q){
        auto pos=here(q.x,q.y);pos[2]=Fixed(ground(s.x()+q.x,s.y()+q.y));return pos;
    };
    if(i==2)put(BasinDoor,StaticObjectGate,here(0,-84),13,1,22);
    put(Flame,StaticObjectCampfire,surface(campPad(i)),2.4f,2.4f,.5f);
    put(Coffer,StaticObjectChest,surface(coffer(i)),2.8f,1.8f,1.8f);
    if(hasBoss(i)) {
        auto fire=here(bossFire(i).x,bossFire(i).y);
        if(i==3)fire[2]-=Fixed(GreatwoodDrop);
        put(Trophy,StaticObjectCampfire,fire,2.2f,2.2f,.45f);
    }
    for(int n=0;n<outposts(i);++n)put(Trail+n,StaticObjectCampfire,surface(outpost(i,n)),2.2f,2.2f,.45f);
    if(Shards&bit(i))put(Shard,StaticObjectChest,surface(shard(i)),1.2f,1.f,1.f);
    for(int j=0;j<14;++j) {
        const auto &c=goods::caches[i][j];if(!c.amount)break;
        put(Cache+j,StaticObjectChest,surface({c.x,c.y}),1.15f,1.15f,1.1f);
    }
    put(Find,StaticObjectChest,surface(relic(i)),1.5f,1.f,1.f);
    if(i==6)for(int n=0;n<3;++n)
        put(Beacon+n,StaticObjectLever,surface(brazier(n)),1.25f,1.25f,2.f);
    if(i==1) {
        int n=0;
        for(int k:{Throne,Throne2,Throne3,Throne4})
            put(k,StaticObjectLever,surface(throne(n++)),1.5f,1.2f,3.5f);
    }
    if(i==0||i==7||i==13||i==19||i==20||i==27)
        put(Ritual,StaticObjectLever,here(0,i==0?-45:-18),1.4f,1.f,1.7f);
    if(i==11||i==15||i==21||i==23)
        put(Wheel,StaticObjectLever,surface(lever(i)),1.3f,1.3f,2);
    for(int n=0;n<Roads;++n) {
        const int a=links[n].a,b=links[n].b;
        if(warp(n)) {
            if(n!=1&&n!=19&&(i==a||(n==shortcut&&i==b))) {
                put(Passage+n,StaticObjectLever,surface(portal(i)),1.6f,1.2f,3.5f);
            }
            continue;
        }
        if(i==a&&door(n))put(Gate+n,StaticObjectGate,pad(i,b),9,.8f,n==14||n==27?22:12,sites[i].col!=sites[b].col?1:0);
        if(elevator(n)&&(i==a||i==b)) {
            const int j=i==a?b:a;Point at=pad(i,j,351);
            at[sites[i].col==sites[j].col?0:1]+=Fixed(3);
            put(Lift+n,StaticObjectLever,at,1.4f,1.4f,2);
        }
    }
    auto spawnSpeaker=[&](int k,const char *name,int race,int job) {
        const Point pos=surface(npc(i,k-FirstNPC));
        if(int(pos[0])/256!=z.m_position[0]||int(pos[1])/256!=z.m_position[1])return;
        auto *a=new Spawn;
        a->hostilityType=HostilityFriendlyNpc;a->position=pos;
        a->setName(name);a->spawnRadius=72;a->level=s.level;
        a->questZone={s.x(),s.y(),tag(i,k)};
        a->creatureId=0x5647000000000000LL|tag(i,k);
        a->race=race;a->classType=static_cast<unsigned char>(job);a->rotation=std::atan2(float(Fixed(s.x())-pos[0]),float(pos[1]-Fixed(s.y())))*57.2957795f;
        if(i==1&&(k==FirstNPC+4||k==FirstNPC+5||k==Andre))a->rotation=k==Andre?30.f:0.f;
        fillAppearance(a->race,a->appearance,nullptr);
        w.equip(a,false);
        if(k==FirstNPC) {
            auto &coat=a->equipment.chest;
            coat.category=ItemCategoryChest;coat.id=static_cast<unsigned char>(2+i%5);
            coat.material=ItemMaterialClothing;coat.level=short(s.level);coat.modifier=1783+151*i;
            if(i==12)a->appearance.size*=.82f;
        }
        speakerRig(*a);
        if(job==ClassItemVendor)w.fillGeneralShop(a,z.m_position[0],z.m_position[1]);
        else if(job==ClassWeaponVendor)w.fillWeaponShop(a,z.m_position[0],z.m_position[1]);
        else if(job==ClassArmorVendor)w.fillArmorShop(a,z.m_position[0],z.m_position[1]);
        z.m_spawns.push_back(a);
    };
    constexpr const char *speakers[Count]={
        nullptr,"Fire Keeper","Greirat","Siegward","Anri","Gael",nullptr,"Anri",nullptr,"Anri",
        nullptr,"Siegward","Siegward","Emma",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,
        "Fire Keeper","Painter","Corvian","Painter","Lapp",nullptr,"Lapp","Shira",nullptr,nullptr};
    if(speakers[i])spawnSpeaker(FirstNPC,speakers[i],i==1||i==4||i==7||i==9||i==13||i==20||i==21||i==23||i==27?
        RaceHumanFemale:RaceHumanMale,ClassAnalyzer);
    auto second=[&](const char *name){spawnSpeaker(Secondary,name,RaceHumanMale,ClassAnalyzer);};
    switch(i) {
    case 1:
        spawnSpeaker(Andre,"Andre",RaceDwarfMale,ClassAnalyzer);
        second("Greirat");
        spawnSpeaker(FirstNPC+4,"Shrine Handmaid",RaceHumanFemale,ClassItemVendor);
        spawnSpeaker(FirstNPC+5,"Ludleth",RaceDwarfMale,ClassArmorVendor);
        spawnSpeaker(FirstNPC+6,"Greirat",RaceHumanMale,ClassWeaponVendor);
        break;
    case 4:second("Horace");break;
    case 5:second("Siegward");spawnSpeaker(Tertiary,"Patches",RaceHumanMale,ClassAnalyzer);break;
    case 9:second("Siegward");spawnSpeaker(Tertiary,"Pilgrim",RaceHumanMale,ClassAnalyzer);break;
    case 21:second("Corvian");break;
    case 24:spawnSpeaker(FirstNPC+4,"Stone-humped Hag",RaceHumanFemale,ClassItemVendor);break;
    case 27:second("Lapp");break;
    }
}

#include "VigilQuest.inl"
#include "VigilRemedies.inl"

// Move only filled charges that no longer fit their original flask.
// Red and blue can both be partially spent. Reconfirming the same split
// must leave both counts alone, even after a lost acknowledgement.
static bool allotFlasks(Passport &b,unsigned blue,unsigned action) {
    if(!b.ashen||action!=b.bag.action||blue>b.capacity())return false;
    const unsigned filled=b.charges+b.bag.blue;
    const unsigned red=b.capacity()-blue;
    const unsigned overflow=filled>red?filled-red:0;
    const unsigned keep=(std::clamp)(unsigned(b.bag.blue),overflow,blue);
    b.charges=filled-keep;
    b.bag.blue=static_cast<unsigned char>(keep);
    b.bag.allotted=static_cast<unsigned char>(blue);
    ++b.bag.action;
    return true;
}

// Only the host writes ledgers. Resolve every address against the live zone,
// including the signed traveler and their actual distance from the subject.
void interact(World &w,Creature &p,const Interaction &q,ServerUpdates &out,std::set<Zone *> &changed) {
    if(!active(w)||w.m_client||p.m_awaitingField||p.m_entityData.hp<=0||p.m_entityData.hostilityType!=HostilityPlayer||
        (q.homeRevision&0xffff0000)!=Request)return;
    if(q.homeRevision==Acknowledge) {
        if(auto *s=session(w,p))acknowledge(w,*s,q);
        return;
    }
    const auto id=q.position;
    const int i=district(id[0],id[1]),choice=q.homeRevision&65535;
    auto &v=*w.m_vigil;
    if(!valid(i)||!accessible(v.record,i)||id[2]<0)return;
    auto *z=w.zone(id[0],id[1]);if(!z)return;
    auto *s=session(w,p);
    auto tell=[&](Notice n,long long who=0){send(w,p,out,n,i,who);};
    if(!s){tell(Failed);return;}
    const bool allot=q.type==InteractionTalk&&choice>=100&&choice<200;
    if(s->transit||s->blocked||s->spectator>=0||v.fallen.count(s->seal)) {
        if(allot)tell(Rejected);
        return;
    }
    // A reconnect can leave the old socket alive for a few frames. Use
    // the committed claim row for both sessions, even on the same host tick.
    Passport b;
    if(!load(w,s->key,b)||!b.sane()){tell(Failed);return;}
    s->book=b;
    Record r=v.record;
    if(downed::holds(p)||where(p.m_entityData.position)!=i) {
        if(allot)tell(Rejected);
        return;
    }
    if((i==20 && v.scene[i]==5) || (i==3 && courtFalling(v))){tell(Busy);return;}
    if(q.type==InteractionUseObject&&q.homeRevision>=Forge&&q.homeRevision<Forge+Recipes) {
        if(i!=1)return;
        bool close=false;
        for(auto &entry:w.m_creatures) {
            auto *smith=entry.second;
            if(smith&&smith->m_entityData.questZone[2]==tag(1,Andre)&&
                distance2(smith->m_entityData.position,p.m_entityData.position)<=64)close=true;
        }
        if(!close||!smith::forge(b,r,q)){tell(Rejected);return;}
        if(!commit(w,r,s,&b)){tell(Failed);return;}
        fx(out,p.m_entityData.position,SoundLevelUp2,10);tell(Tempered);return;
    }
    if(q.type==InteractionUseObject&&q.homeRevision>=Order&&q.homeRevision<Order+goods::Total) {
        const int n=q.homeRevision-Order;
        const auto &d=goods::book[n];
        if(i!=1||id[2]>=int(z->m_spawns.size())||!d.price||q.pickupKey!=b.bag.revision)return;
        auto *a=z->m_spawns[id[2]];
        auto *c=a?w.creatureByID(a->creatureId):nullptr;
        if(!c||a->questZone[2]!=tag(1,FirstNPC+4)||distance2(c->m_entityData.position,p.m_entityData.position)>81)return;
        if(d.after!=goods::None&&!(r.gifts&goods::giftBit(d.after)))return;
        const int price=int(q.item.modifier);
        if(price<d.price*7/10||price>d.price||b.bag.quantity[n]>=999)return;
        if(!b.bag.account)b.bag.account=std::random_device{}()|1u;
        ++b.bag.revision;b.bag.net-=price;++b.bag.quantity[n];
        if(!commit(w,r,s,&b)){tell(Failed);return;}
        playAt(out,p.m_entityData.position,SoundDrop,1.f,1.f);
        tell(Purchased,n);return;
    }
    #include "VigilSpend.inl"
    if(q.type==InteractionTalk) {
        auto *a=id[2]<int(z->m_spawns.size())?z->m_spawns[id[2]]:nullptr;
        auto *c=a&&speaker(a->questZone[2])?w.creatureByID(a->creatureId):nullptr;
        if(!c||c->m_entityData.hp<=0||distance2(c->m_entityData.position,p.m_entityData.position)>64) {
            if(allot)tell(Rejected);
            return;
        }
        if(allot&&(i!=1||a->questZone[2]!=tag(1,Andre)||c->m_entityData.questZone[2]!=tag(1,Andre)||
                   !allotFlasks(b,choice-100,q.pickupKey))) {
            tell(Rejected);return;
        }
        // Face the traveler whose signed interaction we accepted. The
        // closest player may simply be walking past a conversation.
        talkhold::begin(*c,p,true);
        const int k=slot(a->questZone[2]);
        s->blocked=350;
        if(i==1&&choice>=200&&choice<200+goods::Total) {
            int n=choice-200;
            const unsigned gift=goods::giftBit(n);
            if(!gift||(r.gifts&gift)||!b.bag.quantity[n]||
               k!=(n<goods::Captain?Andre:FirstNPC+4))return;
            r.gifts|=gift;--b.bag.quantity[n];
            if(!commit(w,r,s,&b)){tell(Failed);return;}
            pickupSound(out,p);
            tell(Handed,c->m_id);return;
        }
        if(allot) {
            if(!commit(w,r,s,&b)){tell(Failed);return;}
            playAt(out,c->m_entityData.position,SoundCraftProc);
            tell(Prepared,c->m_id);return;
        }
        if(choice>1||k>Tertiary)return;
        if(i==1&&k==Andre) {
            if(!choice){tell(Smith,c->m_id);return;}
            if(!b.loose()||b.upgrades>=11){tell(Missing,Shard);return;}
            ++b.upgrades;++b.charges;
            if(!commit(w,r,s,&b)){tell(Failed);return;}
            fx(out,c->m_entityData.position,SoundLevelUp2,18);tell(Reinforced,c->m_id);return;
        }
        const bool newly=converse(r,i,k,choice);
        const bool received=(r.story&~v.record.story&(Banner|Basin|Scrap)) ||
                            (r.quests&~v.record.quests&Patches);
        if(newly&&(r.story&Crown)&&!(v.record.story&Crown)){unlock(r,19);light(r,20);}
        // Multiple residents can share a district. Patches cannot make
        // Shira's handoff, or forgive himself on account of Midir's death.
        const bool keeperOfGift=(i==1?k==Secondary:k==FirstNPC);
        const bool prize=keeperOfGift&&!(b.memories&bit(i))&&
            ((i==12&&(r.quests&PromiseKept)&&(r.bosses&bit(12)))||
             (i==9&&(r.quests&Vengeance))||(i==27&&(r.bosses&bit(28)))||
             (i==23&&(r.story&Pigment))||(i==1&&(r.quests&Stay)));
        if(prize)b.memories|=bit(i);
        if(prize ? !award(w,p,out,*s,b,r,i,true,false) : newly&&!commit(w,r,s,&b)) {
            tell(Failed);return;
        }
        if(received&&!prize)pickupSound(out,p);
        if(newly&&i==20)finale(w,out);
        tell(Spoken,c->m_id);return;
    }
    if(q.type!=InteractionUseObject||id[2]>=int(z->m_objects.size()))return;
    auto &o=z->m_objects[id[2]];
    if(!fixture(o.unused38)||area(o.unused38)!=i||!w.canTouch(p.sightPosition(),o,5.f))return;
    const int k=slot(o.unused38);
    if(choice && !hearth(k))return;
    s->blocked=350;
    if(hearth(k)) {
        const int current=fireId(i,k);
        if(k==Trophy&&!(r.bosses&bit(i))){tell(Locked,-1);return;}
        if(fighting(w)){tell(Busy);return;}
        const bool shrine=i==1&&!(r.story&Kindled);
        if(shrine) {
            if(!(r.story&Sword)){tell(Missing,Flame);return;}
            if(choice)return;
            r.story|=Kindled;
            unlock(r,1);light(r,2);
        }
        if(choice) {
            if(!travel(r,current,choice-1)){tell(Locked,-1);return;}
            b.checkpoint=choice-1;
            b.refill();
            if(!commit(w,r,s,&b)){tell(Failed);return;}
            fx(out,p.m_entityData.position,SoundMagic02,30);
            p.m_entityData.hp=p.maxHP();
            move(w,p,out,arrival(choice-1),(choice-1)%Count,Travelled);
            out.scarPassages.back().anchor=1; // Bonfire journey also restores the receiving client's HP.
            if(choice-1==20&&i==1)crossing(w,out,20,8);
            return;
        }
        light(r,current);b.checkpoint=current;b.refill();
        for(auto &mask:r.dead)mask&=bit(25)|bit(26);
        if(v.cooldown<=0)++r.rests;
        if(!commit(w,r,s,&b)){tell(Failed);return;}
        v.cooldown=1750;
        p.m_entityData.hp=p.maxHP();p.m_entityData.currentAbility=AbilitySit;
        p.m_entityData.timeSinceAbility=0;
        if(shrine)crossing(w,out,i,6);
        fx(out,o.position,SoundMagic02,20);tell(Rested);return;
    }
    if(k>=Cache&&k<=CacheEnd) {
        const auto &c=goods::caches[i][k-Cache];
        if(!c.amount||(b.bag.claimed[i]&bit(k-Cache))||(r.gifts&goods::giftBit(c.item)))return;
        b.bag.claimed[i]|=bit(k-Cache);
        b.bag.quantity[c.item]+=c.amount;
        if(!commit(w,r,s,&b)){tell(Failed);return;}
        glint(out,o.position,6);pickupSound(out,p);tell(Found,k);return;
    }
    if(k==Shard) {
        if(!(Shards&bit(i))||(b.shards&bit(i))){tell(Empty);return;}
        if(i==11&&!(r.story&Mimic)){tell(Missing,k);return;}
        b.shards|=bit(i);
        if(!commit(w,r,s,&b)){tell(Failed);return;}
        glint(out,o.position,15);pickupSound(out,p);tell(Found,k);return;
    }
    if(k==Find) {
        if(i==0||i==2||i==3||i==11||i==14||i==16||i==17||i==25) {
            if(!take(r,i,b)){tell(Missing,k);return;}
            if(!commit(w,r,s,&b)){tell(Failed);return;}
            glint(out,o.position,15);pickupSound(out,p);tell(Found,k);return;
        }
        if(b.finds&bit(i)){tell(Empty);return;}
        b.finds|=bit(i);
        ++b.bag.quantity[goods::Soul0+(std::min)(20,i)];
        if(!commit(w,r,s,&b)){tell(Failed);return;}
        pickupSound(out,p);
        tell(Found,k);return;
    }
    if(k==Coffer) {
        const bool first=!(b.chests&bit(i));
        const bool prize=(r.bosses&bit(i))&&!(b.honors&bit(i));
        if(!first&&!prize){tell(Empty);return;}
        if(prize) {
            b.honors|=bit(i);
            if(goods::memory[i]!=goods::None)++b.bag.quantity[goods::memory[i]];
        }
        if(first)b.bag.quantity[i<6?goods::Small:i<12?goods::Large:goods::Chunk]+=2;
        b.chests|=bit(i);
        if(prize?!award(w,p,out,*s,b,r,i,i==0||i==15,true):!commit(w,r,s,&b)){tell(Failed);return;}
        if(!prize)pickupSound(out,p); // award already signals a boss prize
        tell(prize?Remember:Granted);return;
    }
    if(k>=Passage&&k<Passage+Roads) {
        const int road=k-Passage;
        if(!warp(road))return;
        if(fighting(w)){tell(Busy);return;}
        if(!unlock(r,road)){tell(Locked,road);return;}
        const int target=links[road].a==i?links[road].b:links[road].a;
        const bool first=!(v.record.gates&bit(road));
        if(!commit(w,r)){tell(Failed);return;}
        fx(out,o.position,SoundMagic02,24);
        move(w,p,out,camp(target),target,Travelled);
        if(first)crossing(w,out,target,road==2||road==25?7:road==19?8:
            road==17?9:road==20?10:road==23||road==29?11:0);
        return;
    }
    if(k==Ritual||k==Wheel||(k>=Beacon&&k<=Throne3)||k==Throne4) {
        bool success=true;
        if(k==Ritual)success=ritual(r,i);
        else if(k==Wheel)success=operate(r,i);
        else if(k<=Beacon3)r.story|=Brazier<<(k-Beacon);
        else {
            int n=k==Throne4?3:k-Throne;
            if(!(r.bosses&bit(lords[n])))success=false;
            else r.quests|=bit(28+n);
        }
        if(!success){tell(Missing,k);return;}
        if(!commit(w,r)){tell(Failed);return;}
        if(k==Ritual&&i==20)finale(w,out);
        else if(k==Wheel&&i==23)crossing(w,out,i,12);
        fx(out,o.position,SoundGate,24);tell(Invoked,k);return;
    } else if(k>=Gate&&k<Gate+Roads) {
        int road=k-Gate;
        if(!unlock(r,road)){tell(Locked,road);return;}
    } else if(elevator(k-Lift)) {
        int road=k-Lift;
        if(!(r.gates&bit(road))){tell(Locked,road);return;}
        const auto link=links[road];int to=i==link.a?link.b:link.a;
        s->road=road;s->destination=to;s->from=pad(i,to,354);s->to=pad(to,i,354);
        s->transit=4100;fx(out,o.position,SoundGate,25);
        move(w,p,out,s->from,i,Ascend);return;
    } else return;
    if(!commit(w,r)){tell(Failed);return;}
    doors(w,out,changed);tell(Opened);
}

#include "VigilCourt.inl"

// Match the boss's 33-block engagement radius and floor check. A party
// member walking past outside the ring cannot keep the dead in spectator mode.
static bool onBossFloor(const State &v,const Creature &player,int i) {
    const auto &e=player.m_entityData;
    if(!valid(i)||where(e.position)!=i)return false;
    const auto &site=sites[i];
    const float dx=float(e.position[0]-Fixed(site.x())),dy=float(e.position[1]-Fixed(site.y()-48));
    if(dx*dx+dy*dy>33.f*33.f)return false;
    const float feet=float(e.position[2])-.5f*e.appearance.size[2]+.13f;
    // The slab switches floors before the party reaches the lower arena.
    if(i==3 && (courtFalling(v)||(v.localSite==3&&v.localScene==2&&v.age<=1300)))
        return feet>site.z-GreatwoodDrop-18.f && feet<site.z+18.f;
    return std::abs(feet-courtBase(v,i))<18.f;
}
bool spectatorCandidate(const State &v,const Creature &player,int i) {
    const auto &e=player.m_entityData;
    return player.m_id && !player.m_awaitingField && e.hostilityType==HostilityPlayer && e.hp>0.f &&
           !downed::isDowned(player) && downed::state(player)!=downed::Out &&
           legacy::phase(player)<legacy::Wounded && legacy::memorial(player)==legacy::Regular &&
           onBossFloor(v,player,i);
}

void tick(World &w,const std::list<Creature *> &party,int ms,ServerUpdates &out,std::set<Zone *> &changed) {
    auto &v=*w.m_vigil;
    flying(w,ms,out,changed);
    for(int slot:{FirstNPC+4,FirstNPC+5})
        if(auto *person=w.creatureByID(0x5647000000000000LL|tag(1,slot))) {
            auto &at=person->m_entityData;
            at.rotation[2]=0.f;
            if(at.hp>0&&at.currentAbility!=AbilitySit) {
                at.currentAbility=AbilitySit;at.timeSinceAbility=0;
            }
        }
    v.cooldown=(std::max)(0,v.cooldown-ms);
    v.beat-=ms;
    const bool refresh=v.beat<=0;
    if(refresh) {
        if(v.dirty)commit(w,v.record);
        doors(w,out,changed);v.beat=700;
        for(auto it=v.party.begin();it!=v.party.end();) {
            auto *p=w.creatureByID(it->first);
            if(!p||p->m_legacySeal==traveler::Seal{}||it->second.seal!=p->m_legacySeal)
                it=v.party.erase(it);
            else ++it;
        }
    }
    for(int i=0;i<Count;++i)if(v.director[i]>0) {
        v.director[i]=(std::max)(0,v.director[i]-ms);
        if(!v.director[i])v.scene[i]=0;
    }
    if(refresh||v.courtApplied||brokenCourt(v))courtTick(w,v,party,ms,out,refresh);
    // Only a signed, field-ready player on the same active floor can
    // keep a spectator. Do not count a returning spectator's stale HP.
    const Creature *live[Count]={};
    for(auto *other:party) {
        if(!other || w.creatureByID(other->m_id)!=other || other->m_legacySeal==traveler::Seal{} ||
           v.fallen.count(other->m_legacySeal))continue;
        const int i=where(other->m_entityData.position);
        if(!phase(v.phases,i)||!spectatorCandidate(v,*other,i))continue;
        const auto *record=session(w,*other);
        if(!record || record->relocate || record->transit || record->dead)continue;
        if(!live[i]||other->m_id<live[i]->m_id)live[i]=other;
    }
    // The boss retains its ordinary leash grace. Spectators do not have
    // to wait for it after the last fighter dies, leaves or disconnects.
    for(auto it=v.fallen.begin();it!=v.fallen.end();) {
        if(!valid(it->second)||!live[it->second])it=v.fallen.erase(it);
        else ++it;
    }
    unsigned occupied=0;
    for(auto *p:party) {
        auto &body=p->m_entityData;
        // Hold private supplies, relocation and pending equipment together.
        // A joining guest must not consume a delivery while still loading.
        if(p->m_awaitingField) {
            if(refresh)send(w,*p,out,Sync,where(body.position));
            continue;
        }
        auto *s=session(w,*p);
        if(s) {
            s->repeatIn=(std::max)(0,s->repeatIn-ms);
            const int battle=where(body.position);
            // Decide once per actual death. A traveler entering after a
            // solo death or wipe cannot take the respawn prompt away.
            if(body.hp>0)s->deathDecided=false;
            if(!s->deathDecided && body.hp<=0 && downed::state(*p)==downed::Out) {
                s->deathDecided=true;
                if(onBossFloor(v,*p,battle) && live[battle] && live[battle]!=p &&
                   live[battle]->m_legacySeal!=s->seal)v.fallen[s->seal]=battle;
            }
            const auto excluded=v.fallen.find(s->seal);
            if(excluded!=v.fallen.end() && phase(v.phases,excluded->second)) {
                const int fight=excluded->second;
                body.hp=0;body.velocity=body.acceleration=body.retreat={0,0,0};
                p->m_downState=downed::Out;
                s->dead=true;s->deathDecided=true;
                const auto target=live[fight]->m_id;
                if(refresh||s->spectator!=fight||s->spectatorTarget!=target)
                    send(w,*p,out,Observer,fight,target);
                s->spectator=fight;s->spectatorTarget=target;
                continue;
            } else if(s->spectator>=0) {
                send(w,*p,out,Observer,s->spectator,0);
                s->spectator=-1;s->spectatorTarget=0;
            }
            if(s->relocate&&body.hp>0) {
                s->relocate=false;
                const int home=int(s->book.checkpoint);
                const bool known=lit(v.record,home);
                move(w,*p,out,known?arrival(home):grave(),known?home%Count:0,Arrival);
            }
            s->blocked=(std::max)(0,s->blocked-ms);
            s->drinking=(std::max)(0,s->drinking-ms);
            for(auto &clock:s->boost)clock=(std::max)(0,clock-ms);
            if(!s->boost[goods::Skull])v.lures.erase(p->m_id);
            if(body.hp<=0){
                s->ember=0;
                for(auto &clock:s->boost)clock=0;
            }
            // Zero health can arrive a tick before the host decides whether
            // the ally can still be raised. Cancel a provisional death on
            // that verdict so revival never teleports or refills the belt.
            if(downed::holds(*p))s->dead=false;
            else if(body.hp<=0)s->dead=true;
            if(s->dead&&body.hp>0&&!downed::holds(*p)) {
                // A second socket can have claimed loot between the fall and
                // the respawn. Refill the last committed inventory.
                Passport b;
                if(load(w,s->key,b)&&b.sane()) {
                    b.refill();
                    if(!commit(w,v.record,s,&b))continue;
                    s->dead=false;
                    move(w,*p,out,lit(v.record,int(b.checkpoint))?arrival(int(b.checkpoint)):grave(),int(b.checkpoint)%Count,Arrival);
                }
            }
        }
        if(s && s->retry>=0 && (s->retry-=ms)<=0)redeliver(w,*p,*s,out);
        if(s&&s->transit>0) {
            if(s->transit==4100 || s->transit/210!=(s->transit-ms)/210 || s->transit<=ms)
                for(auto *other:party) {
                    send(w,*other,out,Carriage,s->destination,p->m_id);
                    out.scarPassages.back().layer=s->transit<=ms?0:s->road;
                }
            if(body.hp<=0){s->transit=0;continue;}
            s->transit=(std::max)(0,s->transit-ms);
            if(!s->transit)move(w,*p,out,s->to,s->destination,Dismount);
            else {
                // The cage rides a steep cable above the stepped path. Send a common
                // progress sample to the rider, whose movement normally comes from the client.
                float t=1.f-float(s->transit)/4100.f;t=t*t*(3-2*t);
                Point at;
                for(int a=0;a<3;++a)at[a]=s->from[a]+Fixed(float(s->to[a]-s->from[a])*t);
                at[2]+=Fixed(carriageRise(s->road,t));
                at[2]+=Fixed(body.appearance.size[2]*.5f);
                body.position=at;body.velocity={0,0,0};body.acceleration={0,0,0};
                p->m_fallStartHeight=float(at[2]);
                if(s->transit/70!=(s->transit+ms)/70)send(w,*p,out,Ascend,s->destination);
            }
            continue;
        }
        int i=where(body.position);
        if(refresh&&s&&body.hp>0&&(!accessible(v.record,i)||int(body.position[2])<4)) {
            int home=int(s->book.checkpoint);
            if(!lit(v.record,home))home=0;
            move(w,*p,out,lit(v.record,home)?arrival(home):grave(),home%Count,Sealed);i=home%Count;
        } else if(s&&body.hp>0&&valid(i)) {
            // Open continuous paths as a party reaches the approach. Physical
            // locks belong only to specific architectural doors. Check the far
            // side as well when a second entrance is already available.
            const auto &a=sites[i];
            for(int road=0;road<Roads;++road) {
                if(warp(road)||(v.record.gates&bit(road)))continue;
                const auto link=links[road];
                if(i!=link.a && i!=link.b)continue;
                const int j=i==link.a?link.b:link.a;
                const auto &other=sites[j];
                const int dx=int(body.position[0])-a.x(),dy=int(body.position[1])-a.y();
                const int span=dx*(other.col-a.col)+dy*(other.row-a.row);
                if(span<326)continue;
                const int across=(a.col==other.col?dx:dy)-seam(road);
                if(!door(road)&&std::abs(across)<=42) {
                    Record r=v.record;
                    if(unlock(r,road)&&commit(w,r)) {
                        notify(w,out,i);notify(w,out,j);
                        continue;
                    }
                }
                if(span>=365&&std::abs(across)<=42) {
                    move(w,*p,out,pad(i,j,350),i,Sealed);
                    break;
                }
            }
        }
        if(i==2&&s&&!s->transit&&body.hp>0&&!downed::holds(*p)&&accessible(v.record,2)&&
           !awakened(v.record,2)&&!phase(v.phases,2)) {
            const auto &wall=sites[2];
            const int depth=wall.y()-int(body.position[1]);
            if(std::abs(int(body.position[0])-wall.x())<=8 && depth>=70 && depth<=80 &&
               std::abs(int(body.position[2])-wall.z)<=5) {
                vordtArrival(v.record,true);
                notify(w,out,2);
            }
        }
        if(valid(i)&&live[i])occupied|=bit(i);
        if(refresh)send(w,*p,out,Sync,i);
    }
    for(int i=0;i<Count;++i) {
        if(!phase(v.phases,i))continue;
        const auto *boss=w.creatureByID(0x5647000000000000LL|tag(i,Boss));
        if((occupied&bit(i)) && boss && boss->m_entityData.hp>0)v.grace[i]=7500;
        else if((v.grace[i]-=ms)<=0)engage(w,i,0,out);
    }
}
}
