#include "cube/WickMail.h"
#include <random>
#include "cube/WickRoster.h"
#include "cube/WickLand.h"
#include "cube/World.h"
#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/BytesIO.h"
#include "cube/TravelerIdentity.h"
#include "cube/PartyDowned.h"
#include "cube/SoundIds.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace cube::wick {
namespace {
const char *ledger(const State &s) {
    if(!standalone())return "nova/wick/1";
    return s.legacy?"nova/vigil/1":"nova/wick/campaign/1";
}
constexpr unsigned Relic=0x57490000,Token=0x57490100;
struct Pledge { const wchar_t *name; int id; };
constexpr Pledge pledges[]={
    {L"Bess's Ledger Leaf",QuestItemJewelCase}, {L"Linn's Ferry Token",QuestItemAmulet2},
    {L"Press Key of the Named",QuestItemKey}, {L"Blank Leaf of Pardon",QuestItemJewelCase},
    {L"Clapper of the Drowned",QuestItemAmulet1}, {L"Quiet Reed",QuestItemAmulet2}
};
// Keep custody of the choice in the world, even if the bearer disconnects or
// puts the token away. Each witness may carry one copy from the giver.
int pledge(int i,unsigned story) {
    if(i==2 && (story&Copy))return 0;
    if(i==5 && (story&Ferry))return 1;
    if(i==8 && (story&(Publish|Forgive)))return story&Publish?2:3;
    if(i==6 && (story&(Ring|Bury)))return story&Ring?4:5;
    return -1;
}
constexpr const char *names[Count]={"Sexton Iril","Ama Wick","Bess in Ink","Kite Boy",
    "Old Nettle","Ferrier Linn","Oarless Io","Salt Reader","Jory the Debtor","Tinsmith Vey",
    "Little Vesper","The Molter","The Child","Drywheel Ada"};
constexpr const wchar_t *relics[Count]={L"Keeper's Loop",L"Wick Knot",L"Split Penny",L"Pinion Band",
    L"Tailor's Measure",L"Pollen Chain",L"Third Oar",L"White Meridian",L"Turnkey's Promise",
    L"Iron Tally",L"Rain Tally",L"Last Pinion",L"Unspent Morning",L"Cistern Seal"};
template<class T> bool load(World &w,const std::string &key,T &value) {
    BytesIO in; bool present=false;
    if(!w.m_database.readOptional(key,in,present))return false;
    return !present || (in.size()==sizeof(T)&&in.take(value)&&value.version==1);
}
template<class T> bool save(World &w,const std::string &key,const T &v) {
    return w.m_database.write(key,reinterpret_cast<const char *>(&v),sizeof(v));
}
// Persist the already-rolled goods and the claim in the same transaction.
// A lost connection or a full disk must never require a second loot roll.
struct Parcel {
    unsigned version=1, count=0;
    Item items[3*Count];
    bool add(Item item) {
        if(count>=3*Count || item.spiritCount<0 || item.spiritCount>Item::SpiritCapacity-2)return false;
        static thread_local std::mt19937 rng(std::random_device{}());
        Stamp id;do {id.lo=rng();id.hi=rng();}while(!id.valid());
        std::memcpy(item.spirits+Item::SpiritCapacity-2,&id,sizeof(id));
        items[count++]=item;return true;
    }
};
std::string address(const Session &s){
    return traveler::key(s.legacy?"nova/vigil/gifts/":
        standalone()?"nova/wick/campaign/1/gifts/":"nova/wick/1/gifts/",s.seal.data());
}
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
    if(q.type!=InteractionUseObject || (q.position[2]!=0x574b4d31 &&
       !(s.legacy&&q.position[2]==0x56474d31)))return;
    Parcel box;if(!pending(w,s,box))return;
    for(unsigned i=0;i<box.count;++i) {
        const auto id=ticket(box.items[i]);
        if(!id.valid() || id.begin!=unsigned(q.position[2]) || id.lo!=unsigned(q.position[0]) || id.hi!=unsigned(q.position[1]))continue;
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
    auto &v=*w.m_wick;
    if(!v.writable || !w.m_database.writeAtomically([&]{
        return save(w,ledger(v),r)&&(!s||save(w,s->key,*book))&&(!box||save(w,address(*s),*box));
    }))return false;
    v.record=r;v.dirty=false;v.beat=0;
    if(s)s->book=*book;
    return true;
}
Session *session(World &w,Creature &p) {
    auto &v=*w.m_wick;
    if(p.m_legacySeal==traveler::Seal{}||!v.writable)return nullptr;
    auto &s=v.party[p.m_id];
    if(s.loaded && s.seal!=p.m_legacySeal)s=Session{};
    if(!s.loaded) {
        s.legacy=v.legacy;
        s.key=traveler::key(s.legacy?"nova/vigil/visitors/":
            standalone()?"nova/wick/campaign/1/visitors/":"nova/wick/1/visitors/",p.m_legacySeal.data());
        if(!load(w,s.key,s.book)||s.book.checkpoint>=Count)return nullptr;
        s.seal=p.m_legacySeal;s.loaded=true;
    }
    return &s;
}
float distance2(const Point &a,const Point &b) {
    return plasma::Vector<3,float>(a-b).squaredLength();
}
Point pad(int i,int j,int edge=98) {
    const auto &a=sites[i],&b=sites[j];
    return {Fixed(a.x()+edge*(b.col-a.col))+.5f,Fixed(a.y()+edge*(b.row-a.row))+.5f,Fixed(a.z)};
}
void fx(ServerUpdates &out,const Point &at,int sound,int count) {
    ServerUpdates::ParticlePacket b;
    b.position=at;b.color={1.f,.54f,.16f,.92f};b.count=count;b.size=.16f;
    b.spread=1.25f;b.acceleration={0,0,1.8f};if(count)out.particles.push_back(b);
    ServerUpdates::SoundPacket s;s.sound=sound;s.volume=.6f;s.pitch=.85f;
    s.position=plasma::Vector<3,float>(at);out.sounds.push_back(s);
}
void send(World &w,Creature &p,ServerUpdates &out,Notice action=Sync,int site=-1,long long actor=0) {
    const auto &v=*w.m_wick;
    const auto &r=v.record;
    ServerUpdates::ScarPassage e{};
    e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Receipt+action;
    e.position=p.m_entityData.position;e.anchor=actor;e.layer=site;
    e.deepest=(static_cast<long long>(r.gates)<<32)|r.bosses;
    e.discoveries=r.fires;e.archiveDone=int(r.story);e.move=int(v.phases);
    auto it=v.party.find(p.m_id);
    const int mark=it==v.party.end()?0:int(it->second.book.checkpoint);
    e.depth=mark;
    if(valid(site))e.depth|=(v.scene[site]<<8)|(static_cast<long long>(v.director[site])<<16);
    out.scarPassages.push_back(e);
}
void move(World &w,Creature &p,ServerUpdates &out,const Point &at,int site,Notice why) {
    auto &b=p.m_entityData;b.position=at;b.position[2]+=Fixed(.5f*b.appearance.size[2]);b.velocity={0,0,0};b.acceleration={0,0,0};b.retreat={0,0,0};
    p.m_fallStartHeight=float(b.position[2]);send(w,p,out,why,site);fx(out,at,SoundMagic02,24);
}
void notify(World &w,ServerUpdates &out,int i) {
    for(const auto &entry:w.m_creatures) {
        auto *p=entry.second;
        if(p&&p->m_entityData.hostilityType==HostilityPlayer&&where(p->m_entityData.position)==i)
            send(w,*p,out,Sync,i);
    }
}
bool fighting(World &w) {
    if(w.m_wick->phases)return true;
    for(const auto &r:w.m_wick->party)if(r.second.transit)return true;
    for(const auto &entry:w.m_creatures) {
        const auto *c=entry.second;
        if(c&&c->m_entityData.hostilityType==HostilityPlayer&&downed::holds(*c)&&
           valid(where(c->m_entityData.position)))return true;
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
    for(int i=0;i<Count;++i) {
        const int x=sites[i].x()/256,y=sites[i].y()/256;
        auto *z=w.zone(x,y);if(!z)continue;
        for(int k=0;k<int(z->m_objects.size());++k) {
            auto &o=z->m_objects[k];if(!fixture(o.unused38))continue;
            const int road=slot(o.unused38)-Gate;
            if(unsigned(road)>=Roads)continue;
            const bool locked=!(w.m_wick->record.gates&bit(road));
            if(bool(o.active)==locked)continue;
            w.setObjectActive(&o,&out,locked);
            out.objects.emplace_back(plasma::Vector<3,int>(x,y,k),o);
            changed.insert(z);
        }
    }
}
Item grant(World &w,Creature &p,int i,bool keepsake,int token=-1) {
    Item item;
    if(token>=0) {
        item.category=ItemCategoryQuestItem;item.id=static_cast<unsigned char>(pledges[token].id);
        item.level=1;item.rarity=ItemRarityBlue;item.modifier=Token+token;
    } else if(keepsake) {
        item.category=i%2?ItemCategoryNeck:ItemCategoryRing;
        item.material=i>=7?ItemMaterialGold:ItemMaterialSilver;
        item.id=0;item.rarity=i==12?ItemRarityYellow:ItemRarityPurple;
        item.level=short(siteLevel(i)+1);item.modifier=Relic+i;
    } else {
        const int level=(std::max)(siteLevel(i),p.m_entityData.level);
        item=i%2?w.randomWeapon(level,ItemRarityBlue,p.m_entityData.classType):
                 w.randomArmor(level,ItemRarityBlue,p.m_entityData.classType);
    }
    return item;
}
bool award(World &w,Creature &p,ServerUpdates &out,Session &s,const Passport &b,
           const Record &r,int i,bool gear,bool relic,int token=-1) {
    Parcel box;if(!pending(w,s,box))return false;
    const unsigned first=box.count;
    if(gear && !box.add(grant(w,p,i,false,token)))return false;
    if(relic && !box.add(grant(w,p,i,true)))return false;
    if(!commit(w,r,&s,&b,&box))return false;
    s.retry=5000;post(p,out,box,first);fx(out,p.m_entityData.position,SoundPickup,0);
    return true;
}
}

bool active(const World &w){return bool(w.m_wick);}
void enter(World &w) {
    w.m_wick=std::make_shared<State>();
    auto &v=*w.m_wick;
    if(standalone()) {
        w.m_hasMarketWard=w.m_livingGeography=w.m_compactSettlements=true;
        w.m_marketTerritories=7;w.m_archivalStories=false;
        v.record.fires=bit(0);
    }
    if(!w.m_client && w.m_layoutSource==LayoutSource::LocalSave) {
        if(standalone()) {
            BytesIO prior;
            if(!w.m_database.readOptional("nova/vigil/1",prior,v.legacy))return;
        }
        Record r=v.record;
        v.writable=load(w,ledger(v),r) && !(r.bosses>>Count) && !(r.fires>>Count) && !(r.gates>>Roads);
        if(v.writable)v.record=r;
    }
}
int cap(const World &w){return standalone()&&active(w)?ceiling(w.m_wick->record):0;}
bool defeated(const World &w,int i){return active(w)&&valid(i)&&(w.m_wick->record.bosses&bit(i));}
bool slain(const World &w,int t) {
    if(!active(w)||!marked(t)||!valid(area(t)))return false;
    const auto &r=w.m_wick->record;
    if(!accessible(r,area(t)))return true;
    if(slot(t)==Boss)return defeated(w,area(t));
    return slot(t)<32&&(r.dead[area(t)]&bit(slot(t)));
}
int experience(World &w,int t,Creature &p) {
    if(!active(w)||!foe(t)||slain(w,t)||(standalone()&&p.m_entityData.level>=cap(w)))return 0;
    const int ahead=p.m_entityData.level-siteLevel(area(t));
    if(ahead>5)return 0;
    const float pace=ahead>2?.25f:ahead>0?.72f:ahead<0?1.55f:1.f;
    const float share=standalone()?(slot(t)==Boss?.98f:.16f):(slot(t)==Boss?.36f:.028f);
    return int(p.maxExperience()*share*pace+.5f);
}
const wchar_t *relicName(const Item &i) {
    // Keep the names on relics already in an original visitor's inventory.
    const unsigned number=unsigned(i.modifier);
    const bool old=(number&0xffff0000u)==0x56490000u;
    const unsigned token=number-(old?0x56490100u:Token);
    if(i.category==ItemCategoryQuestItem && token<sizeof(pledges)/sizeof(pledges[0])) {
        const auto &entry=pledges[token];
        if(i.id==entry.id)return entry.name;
    }
    const int n=int(number-(old?0x56490000u:Relic));
    return valid(n)&&i.category==(n%2?ItemCategoryNeck:ItemCategoryRing)&&i.id==0&&
        i.material==(n>=7?ItemMaterialGold:ItemMaterialSilver)?relics[n]:nullptr;
}
void engage(World &w,int i,int stage,ServerUpdates &out) {
    if(!active(w)||w.m_client||!valid(i)||unsigned(stage)>3||defeated(w,i))return;
    auto &v=*w.m_wick;
    if(phase(v.phases,i)==stage)return;
    v.phases=(v.phases&~(3u<<(2*i)))|(unsigned(stage)<<(2*i));
    v.director[i]=stage==1?2300:stage?1450:0;v.scene[i]=stage;
    v.grace[i]=7500;notify(w,out,i);
}
void kill(World &w,int t,ServerUpdates &out) {
    if(w.m_client||!foe(t)||!active(w)||slain(w,t))return;
    const int i=area(t);auto &v=*w.m_wick;
    if(slot(t)==Boss) {
        v.phases&=~(3u<<(2*i));v.record.bosses|=bit(i);
        v.director[i]=i==12?8200:3600;v.scene[i]=4;
    } else v.record.dead[i]|=bit(slot(t));
    v.dirty=true;
    commit(w,v.record);
    if(slot(t)==Boss)notify(w,out,i);
}

void fixtures(World &w,Zone &z) {
    if(!active(w))return;
    const int i=district(z.m_position[0],z.m_position[1]);
    if(!valid(i))return;
    const auto &s=sites[i];
    auto here=[&](int x,int y){return Point(Fixed(s.x()+x)+.5f,Fixed(s.y()+y)+.5f,Fixed(s.z));};
    auto put=[&](int k,int type,Point pos,float width,float depth,float height,int rot=0) {
        Zone::Object o;o.type=type;o.rotation=rot;o.position=pos;o.size={width,depth,height};
        o.unused38=tag(i,k);o.transitionTime=1000;
        if(k>=Gate&&k<Lift)o.active=!(w.m_wick->record.gates&bit(k-Gate));
        z.m_objects.push_back(o);
    };
    put(Flame,StaticObjectCampfire,here(-12,56),2.4f,2.4f,.5f);
    put(Coffer,StaticObjectChest,here(60,-32),2.8f,1.8f,1.8f);
    if(i==9||i==11||i==13)put(Wheel,StaticObjectLever,here(60,32),1.3f,1.3f,2);
    for(int n=0;n<Roads;++n) {
        const int a=links[n].a,b=links[n].b;
        if(i==(n==shortcut?b:a)) {
            int to=i==a?b:a;
            put(Gate+n,StaticObjectGate,pad(i,to),9,.8f,10,sites[i].col!=sites[to].col?1:0);
        }
        if((n==6||n==7)&&(i==a||i==b)) {
            const int j=i==a?b:a;Point at=pad(i,j,95);
            at[sites[i].col==sites[j].col?0:1]+=Fixed(3);
            put(Lift+n,StaticObjectLever,at,1.4f,1.4f,2);
        }
    }
    auto npc=[&](int k,const char *name,int race,int job,int x) {
        auto *a=new Spawn;
        a->hostilityType=HostilityFriendlyNpc;a->position=here(x,56);
        a->setName(name);a->spawnRadius=72;a->level=siteLevel(i);
        a->questZone={s.x(),s.y(),tag(i,k)};
        a->creatureId=0x574b000000000000LL|tag(i,k);
        a->race=race;a->classType=static_cast<unsigned char>(job);a->rotation=90.f;
        fillAppearance(a->race,a->appearance,nullptr);
        w.equip(a,false);
        if(k==FirstNPC) {
            auto &coat=a->equipment.chest;
            coat.category=ItemCategoryChest;coat.id=static_cast<unsigned char>(2+i%5);
            coat.material=ItemMaterialClothing;coat.level=short(siteLevel(i));coat.modifier=1783+151*i;
            if(i==12)a->appearance.size*=.82f;
        }
        if(job==ClassItemVendor)w.fillGeneralShop(a,z.m_position[0],z.m_position[1]);
        else if(job==ClassWeaponVendor)w.fillWeaponShop(a,z.m_position[0],z.m_position[1]);
        else if(job==ClassArmorVendor)w.fillArmorShop(a,z.m_position[0],z.m_position[1]);
        z.m_spawns.push_back(a);
    };
    constexpr int kin[]={15,3,10,0,5,13,16,1,4,9,3,7,2,14};
    npc(FirstNPC,names[i],kin[i],ClassAnalyzer,12);
    if(i==1||i==13) {
        npc(FirstNPC+1,"Hob",RaceGoblinMale,ClassItemVendor,5);
        npc(FirstNPC+2,"Tern",RaceElfFemale,ClassWeaponVendor,0);
        npc(FirstNPC+3,"Buckle",RaceDwarfMale,ClassArmorVendor,-5);
    }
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
    auto &v=*w.m_wick;
    if(!valid(i)||id[2]<0||where(p.m_entityData.position)!=i||downed::holds(p))return;
    auto *z=w.zone(id[0],id[1]);if(!z)return;
    auto *s=session(w,p);
    auto tell=[&](Notice n,long long who=0){send(w,p,out,n,i,who);};
    if(!s){tell(Failed);return;}
    if(s->transit||s->blocked)return;
    if(!accessible(v.record,i)){s->blocked=350;tell(Locked,-1);return;}
    // A reconnect can leave the old socket alive for a few frames. Use
    // the committed claim row for both sessions, even on the same host tick.
    Passport b;
    if(!load(w,s->key,b)||b.checkpoint>=Count){tell(Failed);return;}
    s->book=b;
    Record r=v.record;
    if(q.type==InteractionTalk) {
        if(id[2]>=int(z->m_spawns.size())||choice>1)return;
        auto *a=z->m_spawns[id[2]];if(!a||!speaker(a->questZone[2]))return;
        auto *c=w.creatureByID(a->creatureId);
        if(!c||c->m_entityData.hp<=0||distance2(c->m_entityData.position,p.m_entityData.position)>64)return;
        s->blocked=350;
        const bool newly=decide(r,i,choice);
        const int token=pledge(i,r.story);
        const bool prize=!(b.memories&bit(i))&&(token>=0||(i==9&&(r.story&Iron))||(i==10&&(r.story&Rain))||
                         (i==12&&(r.story&End))||(i==11&&(r.bosses&bit(11))));
        if(prize)b.memories|=bit(i);
        if(prize ? !award(w,p,out,*s,b,r,i,true,false,token) : newly&&!commit(w,r,s,&b)) {
            tell(Failed);return;
        }
        if(newly&&i==12){v.scene[i]=5;v.director[i]=37600;notify(w,out,i);}
        tell(Spoken,c->m_id);return;
    }
    if(q.type!=InteractionUseObject||id[2]>=int(z->m_objects.size()))return;
    auto &o=z->m_objects[id[2]];
    if(!fixture(o.unused38)||area(o.unused38)!=i||!w.canTouch(p.sightPosition(),o,5.f))return;
    const int k=slot(o.unused38);
    if(choice && k!=Flame)return;
    s->blocked=350;
    if(k==Flame) {
        if(fighting(w)){tell(Busy);return;}
        if(choice) {
            if(!travel(r,i,choice-1)){tell(Locked);return;}
            b.checkpoint=choice-1;
            if(!commit(w,r,s,&b)){tell(Failed);return;}
            fx(out,p.m_entityData.position,SoundMagic02,30);
            p.m_entityData.hp=p.maxHP();
            move(w,p,out,camp(choice-1),choice-1,Travelled);return;
        }
        r.fires|=bit(i);b.checkpoint=i;
        // Only a standalone journey revives posts throughout its valley.
        if(standalone())for(auto &mask:r.dead)mask=0;
        else r.dead[i]=0;
        if(v.cooldown<=0)++r.rests;
        if(!commit(w,r,s,&b)){tell(Failed);return;}
        v.cooldown=1750;
        p.m_entityData.hp=p.maxHP();p.m_entityData.currentAbility=AbilitySit;
        p.m_entityData.timeSinceAbility=0;
        fx(out,o.position,SoundMagic02,20);tell(Rested);return;
    }
    if(k==Coffer) {
        const bool first=!(b.chests&bit(i));
        const bool prize=(r.bosses&bit(i))&&!(b.honors&bit(i));
        if(!first&&!prize){tell(Empty);return;}
        if(prize)b.honors|=bit(i);
        b.chests|=bit(i);
        if(!award(w,p,out,*s,b,r,i,first,prize)){tell(Failed);return;}
        tell(prize?Remember:Granted);return;
    }
    if(k==Wheel) {
        int road=shortcut;
        if(i==9){r.story|=Roost;road=9;}
        if(i==11)road=10;
        if(i==13)r.story|=Return;
        if(!unlock(r,road)){tell(Locked,road);return;}
    } else if(k>=Gate&&k<Gate+Roads) {
        int road=k-Gate;
        if(!unlock(r,road)){tell(Locked,road);return;}
    } else if(k==Lift+6||k==Lift+7) {
        int road=k-Lift;
        if(!(r.gates&bit(road))){tell(Locked,road);return;}
        const auto link=links[road];int to=i==link.a?link.b:link.a;
        s->road=road;s->destination=to;s->from=pad(i,to,96);s->to=pad(to,i,96);
        s->transit=4100;fx(out,o.position,SoundGate,25);
        move(w,p,out,s->from,i,Ascend);return;
    } else return;
    if(!commit(w,r)){tell(Failed);return;}
    doors(w,out,changed);tell(Opened);
}

void tick(World &w,const std::list<Creature *> &party,int ms,ServerUpdates &out,std::set<Zone *> &changed) {
    if(!active(w)||w.m_client)return;
    auto &v=*w.m_wick;
    // A world can have a ledger without any visitors. Don't stream the
    // valley or create visitor records for people exploring elsewhere.
    if(!standalone() && v.party.empty() && !v.phases && !v.dirty && !v.cooldown &&
       std::none_of(v.director,v.director+Count,[](int n){return n>0;}) &&
       std::none_of(party.begin(),party.end(),[](auto *p){
           return p && !p->m_awaitingField && valid(where(p->m_entityData.position));
       }))return;
    v.cooldown=(std::max)(0,v.cooldown-ms);
    v.beat-=ms;
    const bool refresh=v.beat<=0;
    if(refresh) {
        if(v.dirty)commit(w,v.record);
        doors(w,out,changed);v.beat=700;
        for(auto it=v.party.begin();it!=v.party.end();) {
            auto *p=w.creatureByID(it->first);
            if(!p||p->m_legacySeal==traveler::Seal{}||it->second.seal!=p->m_legacySeal||
               (!standalone()&&!it->second.transit&&!valid(where(p->m_entityData.position))))
                it=v.party.erase(it);
            else ++it;
        }
    }
    unsigned occupied=0;
    for(auto *p:party) {
        if(!p||p->m_awaitingField)continue;
        auto &body=p->m_entityData;
        int i=where(body.position);
        const auto known=v.party.find(p->m_id);
        if(!standalone()&&!valid(i)&&(known==v.party.end()||!known->second.transit))continue;
        auto *s=session(w,*p);
        if(s)s->blocked=(std::max)(0,s->blocked-ms);
        if(s && s->retry>=0 && (s->retry-=ms)<=0)redeliver(w,*p,*s,out);
        if(s&&s->transit>0) {
            if(s->transit==4100 || s->transit/210!=(s->transit-ms)/210 || s->transit<=ms)
                for(auto *other:party) {
                    if(!other||other->m_awaitingField||!valid(where(other->m_entityData.position)))continue;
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
        // Only the closed campaign can recover a traveler from beyond the
        // valley. An overworld player may pass freely outside its boundary.
        if(standalone()&&refresh&&s&&body.hp>0&&(!accessible(v.record,i)||int(body.position[2])<4)) {
            int home=int(s->book.checkpoint);
            if(!accessible(v.record,home))home=0;
            move(w,*p,out,camp(home),home,Sealed);i=home;
        } else if(s&&body.hp>0&&accessible(v.record,i)) {
            const auto &a=sites[i];
            for(int road=0;road<Roads;++road) {
                if(v.record.gates&bit(road))continue;
                const auto link=links[road];
                if(i!=link.a&&i!=link.b)continue;
                const int j=i==link.a?link.b:link.a;
                const int dx=sites[j].col-a.col,dy=sites[j].row-a.row;
                const int x=int(body.position[0])-a.x(),y=int(body.position[1])-a.y();
                const int span=x*dx+y*dy;
                if(span<104)continue;
                if(!standalone()&&(std::abs(x*dy-y*dx)>6||std::abs(int(body.position[2])-ground(int(body.position[0]),int(body.position[1])))>8))continue;
                move(w,*p,out,pad(i,j,92),i,Sealed);
                break;
            }
        }
        if(valid(i)&&body.hp>0)occupied|=bit(i);
        if(refresh)send(w,*p,out,Sync,i);
    }
    for(int i=0;i<Count;++i) {
        if(v.director[i]>0) {
            v.director[i]=(std::max)(0,v.director[i]-ms);
            if(!v.director[i])v.scene[i]=0;
        }
        if(!phase(v.phases,i))continue;
        const auto *boss=w.creatureByID(0x574b000000000000LL|tag(i,Boss));
        if((occupied&bit(i)) && boss && boss->m_entityData.hp>0)v.grace[i]=7500;
        else if((v.grace[i]-=ms)<=0)engage(w,i,0,out);
    }
}
}
