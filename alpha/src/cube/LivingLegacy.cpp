#include "cube/Server.h"
#include "cube/WollayScar.h"
#include "cube/LivingLegacy.h"
#include "cube/LegacyChoice.h"
#include "cube/Lifeways.h"
#include "cube/CelestialFarewell.h"
#include "Nova.h"
#include "cube/WalkPathBehavior.h"
#include "cube/SoundIds.h"
#include "cube/BuffPacket.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/Interaction.h"
#include "cube/ItemIds.h"
#include "cube/Serializer.h"
#include "cube/LivingCompanions.h"
#include "cube/PartyDowned.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/SpriteIds.h"
#include "cube/TravelCamp.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/WollayResidents.h"
#include <algorithm>
#include <cstring>
#include <cwchar>
#include <cmath>
#include <memory>
#ifndef CUBE_SERVER
#include "cube/GameController.h"
#include "cube/NovaSkin.h"
#include "cube/WollayControls.h"
#include "cube/widgets/ChatWidget.h"
#include "plasma/Node.h"
#include "cube/WollayHome.h"
#endif

namespace cube { namespace legacy {
namespace {
constexpr int Mark=0x4c480000, Magic=0x3146494c, Capacity=4096;
constexpr int Day=24*World::MillisecondsPerHour;
const char *key="nova/life-histories/v1";
struct Header { int magic=Magic,count=0; };
bool terminal(int p) { return p==Dead || p==Retired; }
long long stamp(int day,int time) { return static_cast<long long>(day)*Day+time; }
bool expired(const Life &l,int day,int time) { return l.phase==Wounded && stamp(day,time)>=stamp(l.expiryDay,l.expiryTime); }
void wound(Life &l,int day,int time) {
    l.phase=Wounded;
    // Three game hours, or long enough to keep a dusk casualty under cover through dawn.
    long long limit=stamp(day,time)+3LL*World::MillisecondsPerHour;
    // An afternoon wound whose three hours run into dusk is covered the same way.
    // Otherwise a shelter watch, which can only begin at 17:00, never reaches dawn.
    if (time>=14*World::MillisecondsPerHour || time<6*World::MillisecondsPerHour)
        limit=stamp(day+(time>=14*World::MillisecondsPerHour),7*World::MillisecondsPerHour);
    l.expiryDay=int(limit/Day); l.expiryTime=int(limit%Day);
}
bool rescue(Life &l) {
    if (l.phase!=Wounded) return false;
    l.phase=Vowed; l.memories|=Rescued;
    return true;
}
bool lastStand(Life &helper,Life &patient) {
    if (&helper==&patient || helper.phase!=Vowed || patient.phase!=Wounded) return false;
    rescue(patient); helper.phase=Dead; helper.memories|=LastStand; return true;
}
bool inherit(Life &heir,const Life &elder,int index) {
    if (heir.owner==elder.owner || heir.ancestor || terminal(heir.phase) || heir.phase==Wounded || !terminal(elder.phase)) return false;
    heir.ancestor=index+1; heir.memories|=Inherited|(elder.phase==Retired?Mentored:0); return true;
}
bool decode(Book &book,const unsigned char *raw,int bytes) {
    Header h;
    if (bytes<int(sizeof(h))) return false;
    std::memcpy(&h,raw,sizeof(h));
    if (h.magic!=Magic || h.count<0 || h.count>Capacity) return false;
    const size_t original=sizeof(h)+sizeof(Life)*size_t(h.count);
    const size_t withJournals=original+sizeof(Journal)*size_t(h.count);
    if(size_t(bytes)!=original && size_t(bytes)!=withJournals) return false;
    Book value; value.lives.resize(h.count); value.journals.resize(h.count);
    if (h.count) std::memcpy(value.lives.data(),raw+sizeof(h),sizeof(Life)*h.count);
    if (h.count && size_t(bytes)==withJournals)
        std::memcpy(value.journals.data(),raw+original,sizeof(Journal)*h.count);
    std::map<Seal,int> owners;
    for (int i=0;i<h.count;++i) {
        const auto &l=value.lives[i];
        const Journal &leaf=value.journals[i];
        if(leaf.day< -1 || leaf.companion< -1 || leaf.companion>254 || leaf.profession<0 || leaf.profession>profession(255,Trader) ||
            (l.phase!=Retired && occupation(leaf.profession)!=Mentor) ||
            leaf.notebooks<0 || leaf.notebooks>100000) return false;
        bool playable=(l.race>=0 && l.race<=16) || (l.race>=184 && l.race<=195);
        if (l.owner==Seal{} || !owners.emplace(l.owner,i).second || l.phase<Regular || l.phase>Retired ||
            (l.memories&~31) || !std::memchr(l.name,0,sizeof(l.name)) || l.x<0 || l.x>=0x1000000 ||
            l.y<0 || l.y>=0x1000000 || l.z< -1000000 || l.z>1000000 || l.ancestor<0 || l.ancestor>h.count ||
            !playable || l.level<1 || l.level>100000 || l.ancestor==i+1 || l.expiryDay<0 || l.expiryTime<0 || l.expiryTime>=Day) return false;
        if (l.phase>=Wounded) value.sites[{l.x/256,l.y/256}].push_back(i);
    }
    value.loaded=true; book=std::move(value); return true;
}
bool load(World &w) {
    auto &b=w.m_legacy;
    if (b.loaded) return true;
    if (!w.m_database.isOpen()) return false;
    unsigned char *raw=nullptr; int bytes=0;
    if (!w.m_database.read(key,raw,bytes)) {
        Header h;
        if (!w.m_database.insertIfMissing(key,reinterpret_cast<const char*>(&h),sizeof(h)) ||
            !w.m_database.read(key,raw,bytes)) return false;
    }
    std::unique_ptr<unsigned char[]> data(raw);
    return decode(b,raw,bytes);
}
std::string portraitKey(int index){return "nova/life-histories/portrait/"+std::to_string(index);}
struct Portrait { int head,hair; unsigned char red,green,blue,version; };
std::string lastLightKey(int index) {return "nova/life-histories/last-light/"+std::to_string(index);}
bool commit(World &w,Book &b,Zone *changed=nullptr,const Creature *sitter=nullptr,int portraitIndex=-1,
            const LastLight *farewell=nullptr) {
    Header h; h.count=int(b.lives.size());
    BytesIO data; data.write(&h,sizeof(h));
    if (h.count) {
        b.journals.resize(h.count);
        data.write(b.lives.data(),sizeof(Life)*h.count);
        data.write(b.journals.data(),sizeof(Journal)*h.count);
    }
    if (farewell) {
        BytesIO leaf;leaf.write(farewell,sizeof(*farewell));
        if(!w.m_database.writePair(key,data,lastLightKey(portraitIndex),leaf))return false;
    } else if (changed) {
        BytesIO zoneData; Serializer(&zoneData).saveZone(changed);
        auto pos=changed->m_position;
        if (!w.m_database.writePair(key,data,"zone"+std::to_string(pos[0])+"_"+std::to_string(pos[1]),zoneData)) return false;
    } else if(sitter) {
        const auto &a=sitter->m_entityData.appearance;
        Portrait portrait{a.headModel,a.hairModel,a.hairColor[0],a.hairColor[1],a.hairColor[2],2};
        char petName[16]{};
        const auto &pet=sitter->m_entityData.equipment.pet;
        if(pet.category==ItemCategoryPet && pet.spiritCount>0 && pet.spiritCount<16)
            for(int j=0;j<pet.spiritCount;++j)petName[j]=static_cast<char>(pet.spirits[j].material);
        BytesIO image;image.write(&portrait,sizeof(portrait));image.write(petName,sizeof(petName));
        if(!w.m_database.writePair(key,data,portraitKey(portraitIndex),image))return false;
    } else if (!w.m_database.write(key,data)) return false;
    // The index contains only memorials, rebuilt only when something durably changes.
    b.sites.clear();
    for (int i=0;i<h.count;++i) if (b.lives[i].phase>=Wounded) {
        auto &l=b.lives[i]; b.sites[{l.x/256,l.y/256}].push_back(i);
    }
    w.m_legacy=std::move(b); return true;
}
int ordinal(const Book &b,const Seal &owner) {
    for (int i=0;i<int(b.lives.size());++i) if (b.lives[i].owner==owner) return i;
    return -1;
}
using Pos=plasma::Vector<3,Fixed>;
void place(Life &l,const Creature &c) {
    const auto &p=c.m_entityData.position;
    l.x=int(p[0]); l.y=int(p[1]); l.z=int(p[2]);
    std::memcpy(l.name,c.m_entityData.name,15); l.name[15]=0;
    l.race=c.m_entityData.race; l.level=c.m_entityData.level;
}
unsigned int petSignature(const Item &);
void enterJournal(Book &b,int i,Creature &c,int day) {
    b.journals.resize(b.lives.size());
    auto &leaf=b.journals[i]; auto &e=c.m_entityData;
    leaf.day=day; leaf.profession=e.classType;
    const auto &pet=e.equipment.pet;
    leaf.companion=pet.category==ItemCategoryPet && isPet(pet.id) &&
        (!b.lives[i].partingSignature || petSignature(pet)!=b.lives[i].partingSignature)?pet.id:-1;
    if(c.m_playerData)leaf.notebooks=notebookPages(notebookReport(c.m_playerData->knownFormulas.size()));
    else if(c.m_legacyNotebookCount>=0)leaf.notebooks=c.m_legacyNotebookCount;
}
int bind(Book &b,Creature &c) {
    int i=ordinal(b,c.m_legacySeal);
    if (i>=0 || b.lives.size()>=Capacity) return i;
    Life l; l.owner=c.m_legacySeal; place(l,c); b.lives.push_back(l); return int(b.lives.size())-1;
}
bool withinReach(const Creature &a,const Creature &b,float reach=5.f) {
    return plasma::Vector<3,float>(a.m_entityData.position-b.m_entityData.position).squaredLength()<=reach*reach;
}
bool shelter(World &w,const Creature &c) {
    const auto &p=c.m_entityData.position;
    int cx=int(p[0])/8,cy=int(p[1])/8;
    for (int x=cx-1;x<=cx+1;++x) for (int y=cy-1;y<=cy+1;++y) {
        auto *cell=w.getCellObjects(x,y); if (!cell) continue;
        for (const auto &s:*cell) if (s.object && (s.object->type==StaticObjectTent || s.object->type==StaticObjectShelter ||
            s.object->type==StaticObjectBed || s.object->type==StaticObjectSleepingMat) &&
            plasma::Vector<3,float>(s.object->position-p).squaredLength()<36.f &&
            w.inRange(p+Pos(0,0,.65f),s.object->position+Pos(0,0,.65f),false,6.f)) return true;
    }
    return false;
}
bool keepingWatch(World &w,const Creature &patient) {
    // Player slots are bounded even when the neighboring town has hundreds of residents.
    // A helper can lay the patient down, trade watches or stand guard at the entrance.
    for(int id=1;id<=MaxPlayers;++id) {
        auto *helper=w.creatureByID(id);
        if(!helper || helper==&patient || helper->m_entityData.hostilityType!=HostilityPlayer ||
           helper->m_entityData.hp<=0 || immobilized(*helper) || !withinReach(patient,*helper)) continue;
        const Pos eye=helper->m_entityData.position+Pos(0,0,.8f);
        if(w.inRange(eye,patient.m_entityData.position+Pos(0,0,.6f),false,5.5f)) return shelter(w,patient);
    }
    return false;
}

struct Medicine {Zone *zone=nullptr;size_t index=0;};

Medicine bedsidePotion(World &w,const Creature &patient,const Creature &helper) {
    const auto &p=patient.m_entityData.position;
    const int x=int(p[0]),y=int(p[1]);
    Medicine chosen;
    float best=16.f;
    for(int zx=(std::max)(0,x-4)/256;zx<=(x+4)/256;++zx) {
        for(int zy=(std::max)(0,y-4)/256;zy<=(y+4)/256;++zy) {
            auto *zone=w.zone(zx,zy);
            if(!zone) continue;
            for(size_t i=0;i<zone->m_items.size();++i) {
                const auto &drop=zone->m_items[i];
                if(drop.item.category!=ItemCategoryConsumable || drop.item.id!=ConsumableLifePotion ||
                   drop.hiddenTimeRemaining || drop.dropDay<0 || drop.flags ||
                   !drop.availableTo(helper.m_id,helper.m_entityData.name)) continue;
                const float distance=plasma::Vector<3,float>(drop.position-p).squaredLength();
                if(distance>best || (chosen.zone && distance==best)) continue;
                if(!w.inRange(p+Pos(0,0,.65f),drop.position+Pos(0,0,.25f),false,4.5f)) continue;
                chosen={zone,i};
                best=distance;
            }
        }
    }
    return chosen;
}

unsigned int petSignature(const Item &pet) {
    if (wollay::slimeForm(pet)!=wollay::SlimeForm::Celestial) return 0;
    unsigned int h=2166136261u;
    for (unsigned int n:{unsigned(pet.id),unsigned(pet.level),pet.modifier,unsigned(pet.formulaCategory)}) h=(h^n)*16777619u;
    for (int i=0;i<pet.spiritCount && i<Item::SpiritCapacity;++i) h=(h^pet.spirits[i].material)*16777619u;
    return (h&0x7fffffffu)|1;
}
void signal(World &w,Creature &c,const Life *l,ServerUpdates &out) {
    BuffPacket p{};
    p.targetId=c.m_id; p.sourceId=0; p.buff.type=Signal;
    p.buff.strength=float((l?l->memories:0)*8+(l?l->phase:Regular));
    p.buff.sourceId=c.m_legacyCarrier; p.buff.timeRemaining=l?int(l->partingSignature):0;
    receive(w,p); out.buffs.push_back(p);
}
bool hold(Creature &actor,int cmd,int clock,long long sponsor=0) {
    const bool same=actor.m_legacyConfirm==cmd && actor.m_legacyConfirmTarget==sponsor;
    if (same && clock-actor.m_legacyConfirmAt>=250 && clock-actor.m_legacyConfirmAt<=9000) {
        actor.m_legacyConfirm=0; return true;
    }
    if (!same || clock<actor.m_legacyConfirmAt || clock-actor.m_legacyConfirmAt>9000) {
        actor.m_legacyConfirm=cmd; actor.m_legacyConfirmAt=clock; actor.m_legacyConfirmTarget=sponsor;
    }
    return false;
}
long long addressed(const Interaction &a) {
    unsigned long long id=(static_cast<unsigned long long>(static_cast<unsigned int>(a.position[1]))<<32) |
                          static_cast<unsigned int>(a.position[0]);
    return static_cast<long long>(id);
}
void endLife(Life &l,const Creature &c) {
    place(l,c);
    if (c.m_entityData.equipment.pet.category==ItemCategoryPet) l.memories|=Parted;
}
}
Phase phase(const Creature &c){ return static_cast<Phase>(c.m_legacyPhase); }
int memories(const Creature &c){ return c.m_legacyMemories; }
Phase memorial(const Creature &c) {
    int tag=c.m_entityData.questZone[2];
    return (tag&~7)==Mark && terminal(tag&7) ? static_cast<Phase>(tag&7):Regular;
}
Occupation livelihood(const Creature &c) {
    if(memorial(c)==Retired) {
        if(c.m_entityData.classType==ClassItemVendor)return Trader;
        if(c.m_entityData.classType==ClassInnkeeper)return Innkeeper;
    }
    return Mentor;
}
constexpr unsigned TravelersBowlStamp=0x42574c31u;
bool travelersBowl(const Item &item) {
    return item.category==ItemCategoryConsumable && item.modifier==TravelersBowlStamp &&
        (item.id==ConsumableGinsengSoup || item.id==ConsumableSnowBerryMash || item.id==ConsumableMushroomSpit);
}
bool stockCounter(Creature &host,int day,Creature *guest) {
    if(memorial(host)!=Retired || livelihood(host)==Mentor)return false;
    // Dynamic residents have no generated vendor spawn slot. Reconstruct their
    // ordinary stock tab from fields replicated to every client at the counter.
    auto &inv=host.m_inventory;
    inv.m_inventoryTabs.resize(2);inv.m_inventoryTabs[0].clear();
    const auto &e=host.m_entityData;
    const int level=std::clamp(e.level,1,1000);
    const int course=(int(e.questZone[0]&4095)+std::max(0,day))%3;
    auto offer=[&](int category,int id,int rank=1) {
        Item item;item.category=category;item.id=id;item.level=rank;inv.add(item,0);
    };
    if(livelihood(host)==Innkeeper) {
        const int dinner[]={ConsumableGinsengSoup,ConsumableSnowBerryMash,ConsumableMushroomSpit};
        Item fullServing;
        fullServing.category=ItemCategoryConsumable;
        fullServing.id=dinner[course];
        fullServing.level=level;
        inv.add(fullServing,0);
        offer(ItemCategoryConsumable,ConsumablePumpkinMuffin,level);
        offer(ItemCategoryConsumable,wollay::FirstTea+course,level);
        offer(ItemCategoryMaterial,MaterialItemGinsengRoot);
        // The full dinner and its first four counter slots survive an upgrade. A traveler
        // who cannot eat that serving can buy the same day's dish in a smaller bowl.
        if (guest && !guest->canEquipItem(fullServing)) {
            Item bowl=fullServing;
            bowl.level=std::clamp(guest->m_entityData.level,1,level);
            bowl.modifier=TravelersBowlStamp;
            inv.add(bowl,0);
        }
    } else {
        const int produce[]={MaterialItemHeartflower,MaterialItemMushroom,MaterialItemGinsengRoot};
        offer(ItemCategoryConsumable,ConsumableLifePotion,level);
        offer(ItemCategorySpecial,wollay::CampKit);offer(ItemCategorySpecial,wollay::ReedPipe);
        offer(ItemCategoryMaterial,produce[course]);
        offer(ItemCategorySpecial,OathItem);
    }
    return true;
}
bool immobilized(const Creature &c) { return phase(c)>=Wounded; }
void receive(World &w,const BuffPacket &p) {
    Creature *c=w.creatureByID(p.targetId);
    if (!c || p.buff.type!=Signal) return;
    int value=int(p.buff.strength), next=value&7;
    if (next>Retired || value<0 || value>255) return;
    // 2.2.39: the traveler's own record keeps a character-wide oath and how the journey ended (Lifeways.h).
    if (c->m_playerData) lifeway::sawPhase(w,*c,c->m_legacyKnown?c->m_legacyPhase:-1,next);
    if (next!=c->m_legacyPhase) {
        c->m_legacyVigil=0;
        c->m_legacyWatchSample=0;
        c->m_legacyWatchDay=-1;
    }
    if (c->m_legacyPhase==Wounded && next==Vowed && (value/8&Rescued)) {
        c->m_entityData.hp=(std::max)(1.f,c->maxHP()*.35f); c->m_legacyGrace=1700;
        if(c->m_entityData.currentAbility==AbilitySleep) {
            c->m_entityData.currentAbility=AbilityNone;
            c->m_entityData.timeSinceAbility=0;
        }
    }
    if(c->m_legacyCarrier && (c->m_legacyCarrier!=p.buff.sourceId || next!=Wounded)) {
        auto *former=w.creatureByID(c->m_legacyCarrier);
        if(former && former->m_legacyPassenger==c->m_id)former->m_legacyPassenger=0;
    }
    if (next==Wounded && c->m_legacyCarrier && !p.buff.sourceId) {
        if(c->m_hasCarryFooting)c->m_legacyAnchor=c->m_carryFooting;
        auto *helper=w.creatureByID(c->m_legacyCarrier);
        if(helper && withinReach(*c,*helper)) c->m_legacyAnchor=helper->m_entityData.position;
    }
    if (next!=c->m_legacyPhase || !c->m_legacyKnown) c->m_legacyAnchor=c->m_entityData.position;
    c->m_legacyKnown=true; c->m_legacyPhase=next; c->m_legacyMemories=value/8; c->m_legacyCarrier=p.buff.sourceId;
    if(!p.buff.sourceId || next!=Wounded)c->m_hasCarryFooting=false;
    if (p.buff.timeRemaining>0 && petSignature(c->m_entityData.equipment.pet)==unsigned(p.buff.timeRemaining))
        c->m_entityData.equipment.pet=Item();
    lockPosition(w,*c);
}
bool carriesPatient(World &w,Creature &helper) {
    if(!helper.m_legacyPassenger)return false;
    auto *patient=w.creatureByID(helper.m_legacyPassenger);
    if(patient && patient->m_legacyCarrier==helper.m_id && phase(*patient)==Wounded)return true;
    helper.m_legacyPassenger=0;
    return false;
}
void lockPosition(World &w,Creature &c) {
    if (!immobilized(c)) return;
    // Patch 715 (the player: "I just turn white"): the blow that felled the traveler left its white flash on the body.
    c.m_hitFlash=0.f;
    auto &e=c.m_entityData;
    if (c.m_legacyCarrier && phase(c)==Wounded) {
        auto *ally=w.creatureByID(c.m_legacyCarrier);
        if(ally && ally->m_entityData.hp>0 && !immobilized(*ally)) {
            const auto &helper=ally->m_entityData;
            const float yaw=helper.rotation[2]*.0174532925f;
            const float back=.52f*helper.appearance.size[1],side=.19f*helper.appearance.size[0];
            const float lift=.33f*helper.appearance.size[2];
            c.m_carryFooting=helper.position;c.m_hasCarryFooting=true;
            c.m_legacyAnchor=helper.position+Pos(side*std::cos(yaw)+back*std::sin(yaw),
                                                  side*std::sin(yaw)-back*std::cos(yaw),lift);
            e.rotation[2]=helper.rotation[2];
            ally->m_legacyPassenger=c.m_id;
        } else if(c.m_hasCarryFooting)c.m_legacyAnchor=c.m_carryFooting;
    }
    e.position=c.m_legacyAnchor; e.velocity={0,0,0}; e.acceleration={0,0,0};
    if (phase(c)==Wounded) {
        e.currentAbility=AbilitySleep; e.timeSinceAbility=1500; c.m_drawnPosition=e.position;
    } else e.currentAbility=AbilityNone;
    e.stunTime=0; e.hp=0.f;
}
namespace {
#include "RetiredLivelihood.inl"
class MemorialWalk final : public Behavior {
public:
    MemorialWalk(Pos point,bool pet,int job=-1):home(point),companion(pet),job(job),work(point){}
    Behavior *clone() override {return new MemorialWalk(home,companion,job);}
    bool Update(Creature *actor,World *w,int elapsed,ServerUpdates *out) override {
        timer+=elapsed;if(timer<320) return true;
        int step=timer;timer=0; auto &e=actor->m_entityData;
        int hour=w->m_time/World::MillisecondsPerHour;
        const int offsets[4][2]={{2,0},{-1,2},{1,1},{0,1}};
        const bool swimming=companion && (e.questZone[1]&FloatingMarker)!=0;
        int station=companion?(hour<6 || hour>=20?2:(w->m_time/1200000)%2):(hour<6 || hour>=19?3:(w->m_time/1800000)%3);
        auto target=home+Pos(offsets[station][0],offsets[station][1],0);
        if(swimming) {
            // Slow strokes just beyond the lashing leave the journal face free for a reader.
            const float tide=(w->m_time%600000)*(6.2831853f/600000.f);
            target=home+Pos(Fixed(1.9f+.45f*std::cos(tide)),Fixed(1.9f*std::sin(tide)),0);
            target[2]=e.position[2];
        }
        if(job>=0) {
            const int next=workStation(static_cast<Occupation>(job),hour);
            if(next!=lastStation || retry<=0) {
                auto place=closestFurniture(*w,home,next,next==StaticObjectBed?StaticObjectSleepingMat:next,false,16.f);
                Pos at=place.object?place.object->position:home;
                const Pos previous=work;
                work=home;facing=at;
                const int sides[][2]={{2,0},{-2,0},{0,2},{0,-2}};
                for(const auto &side:sides)if(safeFooting(*w,*actor,at+Pos(side[0],side[1],0),work))break;
                if(previous!=work)actor->clearPath();
                furnishing=place.object!=nullptr && work!=home;
                lastStation=next;retry=8000;
            }
            retry-=step;target=work;
        }
        if(job>=0)e.questZone[1]&=~WorkingCounter;
        if(!w->getField(int(target[0]),int(target[1]))) return true;
        if(plasma::Vector<3,float>(target-e.position).squaredLength()>2.8f) {
            if(e.currentAbility==AbilitySleep || e.currentAbility==AbilitySit) e.currentAbility=AbilityNone;
            WalkPathBehavior walk(1.15f);walk.m_timer=0;walk.m_path.push_back(target);
            walk.Update(actor,w,step,out);
        }else {
            actor->clearPath(); e.acceleration={0,0,0};
            int pose=hour<6 || hour>=20?(companion?AbilitySleep:AbilitySit):companion || station==1?AbilitySit:AbilityNone;
            if(swimming)pose=AbilityNone;
            if(job>=0)pose=lastStation==StaticObjectBed?AbilitySleep:lastStation==StaticObjectBench?AbilitySit:AbilityNone;
            if(job>=0 && furnishing && pose==AbilityNone)e.questZone[1]|=WorkingCounter;
            if(e.currentAbility!=pose){e.currentAbility=static_cast<unsigned char>(pose);e.timeSinceAbility=0;}
            auto delta=plasma::Vector<3,float>((job>=0 && furnishing?facing:home)-e.position);
            e.rotation[2]=std::atan2(-delta[0],delta[1])*57.29578f;
        }
        return true;
    }
private:
    Pos home; bool companion; int job; Pos work,facing; bool furnishing=false; int timer=0,lastStation=-1,retry=0;
};
#include "MemorialFooting.inl"
StoneSite reservedStone(World &w,const Life &life,int index) {
    const std::string key="nova/life-histories/stone/v1/"+std::to_string(index);
    BytesIO encoded;bool found=false;
    if(w.m_database.readOptional(key,encoded,found) && found && encoded.size()==sizeof(StoneSite)) {
        StoneSite site;encoded.read(&site,sizeof(site));
        if(site.x>=life.x-14 && site.x<=life.x+14 && site.y>=life.y-14 && site.y<=life.y+14 &&
            (site.floating==0 || site.floating==1) && site.floor>=-32768 && site.floor<=32767 &&
            (site.floating || !w.getField(site.x,site.y) || (groundForMarker(w,site.x,site.y,site.floor) && placeForReader(w,site.x,site.y,site.floor))))
            return site;
    }
    StoneSite site=chooseStoneSite(w,life);
    if(found)w.m_database.write(key,reinterpret_cast<const char*>(&site),sizeof(site));
    else w.m_database.insertIfMissing(key,reinterpret_cast<const char*>(&site),sizeof(site));
    return site;
}

int gravestone(const Journal &leaf,int day,bool floating) {
    const int age=leaf.day<0 ? 0 : std::max(0,day-leaf.day);
    if(floating) {
        const std::string model=std::string(71,'z')+"-journal-float-"+(age>=8?"weed":age>=2?"salt":"new")+".cub";
        return nova::modelSlot("zz-nova-fieldcraft",model,SpriteObelisk);
    }
    const char *model=age>=8 ? "zzzzzzzzzzz-grave-ivy.cub" : age>=2 ? "zzzzzzzzzzz-grave-lichen.cub" : "zzzzz-legacy-waystone.cub";
    return nova::modelSlot("zz-nova-fieldcraft",model,SpriteObelisk);
}
// Readers take the same public account home, including readers who already
// inherited an earlier ribbon. Personal notes never enter the world journal.
void copyJournal(World &w,Creature &reader,const Creature &marker,int index,ServerUpdates &out) {
    const auto &life=w.m_legacy.lives[index];
    const auto &journal=w.m_legacy.journals[index];
    const auto &position=marker.m_entityData.origin;
    NamedPlace page;
    page.x=int(position[0]);page.y=int(position[1]);page.z=int(position[2]);
    page.day=journal.day>=0?journal.day:w.m_day;
    auto send=[&](const NamedPlace &leaf,int kind,int species=-1,bool unnamed=false) {
        if(!leaf.valid())return;
        auto packet=namedPlacePage(leaf,reader.m_id,w.getSeed(),kind);
        packet.archiveDone=index+1;
        packet.anchor=life.phase+8*int(occupation(journal.profession));
        packet.discoveries=companyDetails(static_cast<unsigned>(life.memories),species,unnamed);
        out.scarPassages.push_back(packet);
    };
    std::memcpy(page.name,life.name,sizeof(page.name));
    send(page,JourneyLifePage);
    if(journal.companion>=0) {
        const auto *companion=w.creatureByID(0x6300000000000000LL+index);
        if(companion && companion->m_entityData.race==journal.companion) {
            const char *name=companion->m_entityData.name;
            // When the animal has no personal name, the reader still sees its
            // true species. The writer's name identifies the unsigned drawing.
            if(name[0])std::memcpy(page.name,name,sizeof(page.name));
            send(page,JourneyCompanionPage,journal.companion,!name[0]);
        }
    }
    // A waiting companion and a companion that gave its life are separate
    // events. Only the saved witness to a sacrifice supplies a parting page.
    if(life.partingSignature) {
        BytesIO bytes;bool found=false;
        if(w.m_database.readOptional(lastLightKey(index),bytes,found) && found && bytes.size()==sizeof(LastLight)) {
            LastLight farewell;bytes.read(&farewell,sizeof(farewell));
            send(farewell,JourneyPartingPage);
        }
    }
}
void vigil(World &w,const Life &l,const Journal &leaf,int i,const Pos &point,bool floating) {
    if(!terminal(l.phase) || leaf.companion<0 || !isPet(leaf.companion)) return;
    long long id=0x6300000000000000LL+i;
    if (w.creatureByID(id)) return;
    auto *pet=new Creature(id);auto &e=pet->m_entityData;
    e.race=leaf.companion;e.hostilityType=HostilityFriendlyNpc;e.level=(std::max)(1,l.level/2);
    BytesIO portrait;bool found=false;
    if(w.m_database.readOptional(portraitKey(i),portrait,found) && found && portrait.size()==sizeof(Portrait)+16) {
        Portrait header;char name[16];
        portrait.read(&header,sizeof(header));portrait.read(name,sizeof(name));
        if(header.version==2 && std::memchr(name,0,sizeof(name)))std::memcpy(e.name,name,sizeof(name));
    }
    fillAppearance(e.race,e.appearance,nullptr);e.hp=pet->maxHP();
    e.origin=point;e.position=point+Pos(1,0,0);
    e.questZone={i,l.memories|(floating?FloatingMarker:0),Mark|6};
    // The fallen player's companion keeps its own species, posture and calls.
    // A companion which spent its life in a last parting cannot return here.
    pet->m_behavior=new MemorialWalk(point,true); pet->m_despawnDistance=128.f;w.m_creatures.emplace(id,pet);
}
}
const Life *regionalLoss(const Book &b,int day,int x,int y) {
    constexpr int reach=2048; // roughly one landscape across, even across a chart boundary.
    const Life *chosen=nullptr;int recent=-1,bestDistance=reach*reach+1;
    for(auto at=b.sites.lower_bound({(std::max)(0,x-reach)/256,0});at!=b.sites.end() && at->first.first<=(x+reach)/256;++at) {
        if(at->first.second<(std::max)(0,y-reach)/256 || at->first.second>(y+reach)/256)continue;
        for(int i:at->second) {
            const auto &life=b.lives[i];const int date=b.journals[i].day,age=day-date,dx=life.x-x,dy=life.y-y;
            const int squaredDistance=dx*dx+dy*dy;
            // A local loss is known at this inn even if the traveler had only
            // just set out. News of a veteran or a last stand carries farther.
            if(life.phase!=Dead || date<0 || age<0 || (age>=3 && age%32!=0) || squaredDistance>reach*reach)continue;
            if(life.level<20 && !(life.memories&LastStand) && squaredDistance>LocalVigilReach*LocalVigilReach)continue;
            if(date<recent || (date==recent && squaredDistance>=bestDistance))continue;
            recent=date;bestDistance=squaredDistance;chosen=&life;
        }
    }
    return chosen;
}
// 2.2.39: what the stone will say. The traveler's epithet and how the oath was sworn, as the
// traveler's own client last reported them on Sync (Lifeways.h); kept per life, rewritten on change.
namespace {
struct Epitaph { unsigned magic=0x31545045u; unsigned char title=0,flags=0; short spare=0; int day=-1; };
static_assert(sizeof(Epitaph)==12,"Epitaph record size");
std::string epitaphKey(int index) {return "nova/life-histories/epitaph/"+std::to_string(index);}
bool readEpitaph(World &w,int index,Epitaph &out) {
    BytesIO bytes;bool found=false;
    if(!w.m_database.readOptional(epitaphKey(index),bytes,found) || !found || bytes.size()!=int(sizeof(Epitaph)))return false;
    bytes.read(&out,sizeof(out));
    return out.magic==0x31545045u && out.title<lifeway::TitleCount;
}
void keepEpitaph(World &w,int index,int title,int flags) {
    static std::map<int,std::pair<int,int>> written;
    // Life indices are per world: a host that opens another world (the in-process one) starts afresh.
    static std::string writtenFor;
    const std::string world=w.getName()+"#"+std::to_string(w.getSeed());
    if(world!=writtenFor){written.clear();writtenFor=world;}
    if(title<0 || title>=lifeway::TitleCount)title=0;
    flags&=lifeway::SyncSworn|lifeway::SyncFirstDay;
    auto known=written.find(index);
    if(known!=written.end() && known->second==std::make_pair(title,flags))return;
    Epitaph e;
    if(readEpitaph(w,index,e) && e.title==title && e.flags==flags){written[index]={title,flags};return;}
    e=Epitaph{};e.title=static_cast<unsigned char>(title);e.flags=static_cast<unsigned char>(flags);e.day=w.m_day;
    if(w.m_database.write(epitaphKey(index),reinterpret_cast<const char*>(&e),sizeof(e)))written[index]={title,flags};
}
int epitaphMark(World &w,int index) {
    Epitaph e;
    if(!readEpitaph(w,index,e))return 0;
    return 0x10|e.title|((e.flags&lifeway::SyncFirstDay)?8:0);
}
}
void stream(World &w,Zone &z) {
    if (w.m_client || !load(w)) return;
    auto at=w.m_legacy.sites.find({z.m_position[0],z.m_position[1]});
    if (at==w.m_legacy.sites.end()) return;
    const auto indices=at->second;
    for (int i:indices) {
        if (w.m_legacy.lives[i].phase==Wounded) {
            const auto &wound=w.m_legacy.lives[i];
            if (!expired(wound,w.m_day,w.m_time)) continue;
            bool connected=false;
            for (const auto &it:w.m_creatures) if (it.second && it.second->m_legacyIndex==i) { connected=true; break; }
            if (connected) continue;
            Book b=w.m_legacy; b.lives[i].phase=Dead;
            b.journals[i].day=wound.expiryDay;
            if(b.journals[i].companion>=0)b.lives[i].memories|=Parted;
            if (!commit(w,b)) continue;
        }
        const Life &l=w.m_legacy.lives[i];
        long long id=0x6200000000000000LL+i;
        bool close=false;
        Pos point(l.x+.5f,l.y+.5f,l.z+.5f);
        // Open sea can be deeper than the streaming radius. A vessel at the
        // surface must still find the journal of a traveler lost below it.
        const bool deepWater=l.phase==Dead && l.z<-80 && w.getBlock(l.x,l.y,0,&z).blockType()==BlockWater;
        for(const auto &it:w.m_creatures) {
            if(!it.second || it.second->m_entityData.hostilityType!=HostilityPlayer)continue;
            auto delta=plasma::Vector<3,float>(it.second->m_entityData.position-point);
            if(deepWater && std::abs(float(it.second->m_entityData.position[2]))<20.f)delta[2]=0;
            if(delta.squaredLength()<120.f*120.f){close=true;break;}
        }
        if(!close)continue;
        const Journal &leaf=w.m_legacy.journals[i];
        if(auto *existing=w.creatureByID(id)) {
            if(l.phase==Dead) {
                auto &e=existing->m_entityData;
                e.appearance.chestModel=static_cast<short>(gravestone(leaf,w.m_day,(e.questZone[1]&FloatingMarker)!=0));
                point=e.origin;
            }
            vigil(w,l,leaf,i,point,l.phase==Dead && (existing->m_entityData.questZone[1]&FloatingMarker)!=0);
            continue;
        }
        bool floating=false;
        if(l.phase==Dead) {
            const auto site=reservedStone(w,l,i);
            floating=site.floating!=0;
            point=Pos(Fixed(site.x)+.5f,Fixed(site.y)+.5f,Fixed(site.floor)+(floating?FloatingJournalHeight:1.30f));
        }
        vigil(w,l,leaf,i,point,floating);
        auto *actor=new Creature(id); auto &e=actor->m_entityData;
        e.race=l.phase==Retired?l.race:RaceHumanMale; e.hostilityType=HostilityFriendlyNpc;
        e.position=point; e.origin=point; e.level=(std::max)(1,l.level);
        fillAppearance(e.race,e.appearance,0);
        if (l.phase==Dead) {
            auto &a=e.appearance; a.headModel=a.hairModel=a.handsModel=a.feetModel=a.wingsModel=-1;
            a.chestModel=static_cast<short>(gravestone(leaf,w.m_day,floating));
            a.chestPosition={0,0,0}; a.chestScale=.13f; a.size={1.5f,1.5f,2.6f};
            a.tailModel=(l.memories&Parted)?SpriteFlowers:-1; a.tailScale=.25f;
            e.specialization=static_cast<unsigned char>(epitaphMark(w,i)); // 2.2.39: the carved epitaph (Lifeways.h)
        } else {
            const auto job=occupation(leaf.profession);
            BytesIO image;bool found=false;
            if(w.m_database.readOptional(portraitKey(i),image,found) && found && (image.size()==sizeof(Portrait) || image.size()==sizeof(Portrait)+16)) {
                Portrait p;image.read(&p,sizeof(p));
                if((p.version==1 || p.version==2) && p.head>=0 && p.head<=32767 && p.hair>=-1 && p.hair<=32767) {
                    e.appearance.headModel=static_cast<short>(p.head);e.appearance.hairModel=static_cast<short>(p.hair);
                    e.appearance.hairColor={p.red,p.green,p.blue};
                }
            }
            e.classType=static_cast<unsigned char>(job==Trader?ClassItemVendor:job==Innkeeper?ClassInnkeeper:(leaf.profession&255));
            if(job==Innkeeper)e.appearance.chestModel=SpriteInnkeeperChest;
            if(job==Trader) {
                e.appearance.tailModel=SpriteBackpack;e.appearance.tailScale=.73f;
                e.appearance.tailPosition={0,-4.6f,2.2f};
            }
            actor->m_behavior=new MemorialWalk(point,false,job);
        }
        int record=(floating?FloatingMarker:0) | l.memories | ((leaf.companion+1)<<5) | ((leaf.day<0?0:1+leaf.day%65534)<<13);
        int leaves=i|((std::min)(65535,leaf.notebooks)<<12)|((leaf.profession&7)<<28);
        e.hp=actor->maxHP(); e.questZone={leaves,record,Mark|l.phase}; std::memcpy(e.name,l.name,sizeof(e.name));
        stockCounter(*actor,w.m_day);
        actor->m_despawnDistance=128.f; w.m_creatures.emplace(id,actor);
    }
}
#include "SuccessorMemento.inl"
// Patch 715 (the player, on a hardcore death: "I just turn white. I don't disintegrate, I don't disappear, and
// there's no press r thing to go back to the main menu"): the wound's wait is for a rescuer, so somebody has
// to be able to come: another traveler on their feet somewhere in this world, or the fallen one's own
// companion with its final light still to give. With nobody, the journey ends where it fell.
bool helpAtHand(World &w,const Creature &c,const Life &l) {
    for(int id=1;id<=MaxPlayers;++id) {
        auto *other=w.creatureByID(id);
        if(other && other!=&c && other->m_entityData.hostilityType==HostilityPlayer &&
           other->m_entityData.hp>0 && !immobilized(*other))return true;
    }
    if(l.partingSignature || !petSignature(c.m_entityData.equipment.pet))return false;
    auto *pet=w.creatureByID(c.m_companionId);
    return pet && pet->m_entityData.hp>0 && pet->m_entityData.ownerId==c.m_id;
}
// Patch 715 (the player: "Now that I died, none of the world continued moving ... all enemies just froze"): whatever
// was fighting the fallen lets go of them and goes back to its own life, as it does when a creature it fought
// leaves the world (WorldUpdate's despawn).
void leaveInPeace(World &w,const Creature &fallen) {
    for(auto &entry:w.m_creatures) {
        Creature *o=entry.second;
        if(!o || o==&fallen || o->m_entityData.hostilityType==HostilityPlayer)continue;
        bool held=o->m_aggro.erase(fallen.m_id)>0;
        o->m_hitCounts.erase(fallen.m_id);
        if(o->m_opponentId==fallen.m_id){o->m_opponentId=0;held=true;}
        if(held && o->m_aggro.empty())o->clearPath();
    }
}
void tick(World &w,Creature &c,int elapsed,ServerUpdates &out) {
    if (c.m_entityData.hostilityType!=HostilityPlayer) return;
    if (c.m_legacyGrace>0) {
        c.m_legacyGrace=(std::max)(0,c.m_legacyGrace-elapsed);
        if (phase(c)==Vowed && c.m_entityData.hp<=0) c.m_entityData.hp=(std::max)(1.f,c.maxHP()*.35f);
    }
    if (w.m_client) { lockPosition(w,c); return; }
    if (w.getClock()/1000!=(w.getClock()-elapsed)/1000 && w.m_legacy.loaded) visitGrave(w,c,out);
    if (c.m_legacyIndex<0 || !w.m_legacy.loaded) return;
    const int i=c.m_legacyIndex;
    const Life &life=w.m_legacy.lives[i];
    // 2.2.15: with a party up, a sworn traveler goes down first (PartyDowned.h); the oath's wound
    // follows only an ordinary death: the bleed run out, given in, or the whole party down.
    if (life.phase>=Wounded && w.getClock()/1000!=(w.getClock()-elapsed)/1000) leaveInPeace(w,c);
    if (life.phase==Vowed && c.m_entityData.hp<=0 && !downed::holds(c)) {
        Book b=w.m_legacy; auto &l=b.lives[i]; place(l,c); enterJournal(b,i,c,w.m_day);
        // Patch 715: with nobody who could come, there is no wait: the body breaks up now and the stone stands.
        if (helpAtHand(w,c,l)) wound(l,w.m_day,w.m_time);
        else { endLife(l,c); l.phase=Dead; b.journals[i].day=w.m_day; }
        if (commit(w,b,nullptr,&c,i)) { leaveInPeace(w,c); signal(w,c,&w.m_legacy.lives[i],out); }
        return;
    }
    if (life.phase==Wounded) {
        lockPosition(w,c);
        auto *ally=w.creatureByID(c.m_legacyCarrier);
        if(c.m_legacyCarrier && (!ally || ally->m_entityData.hp<=0 || immobilized(*ally))) {
            c.m_legacyCarrier=0;
            signal(w,c,&life,out);
        }
        c.m_legacyWatchSample+=elapsed;
        if(c.m_legacyWatchSample>=250) {
            const int sample=(std::min)(500,c.m_legacyWatchSample);
            c.m_legacyWatchSample=0;
            if(!keepingWatch(w,c)) {
                c.m_legacyWatchDay=-1;
                c.m_legacyVigil=0;
            } else {
                const int hour=w.m_time/World::MillisecondsPerHour;
                if(c.m_legacyWatchDay<0 && (hour>=17 || hour<5))
                    c.m_legacyWatchDay=w.m_day+(hour>=17);
                c.m_legacyVigil=(std::min)(60000,c.m_legacyVigil+sample);
                if(c.m_legacyWatchDay==w.m_day && hour>=5 && hour<7 &&
                   c.m_legacyVigil>=15000 && !expired(life,w.m_day,w.m_time)) {
                    Book b=w.m_legacy; rescue(b.lives[i]);
                    if(commit(w,b)) {
                        c.m_legacyCarrier=0;
                        signal(w,c,&w.m_legacy.lives[i],out);
                    }
                    return;
                }
            }
        }
        if (c.m_legacyCarrier && w.getClock()/5000!=(w.getClock()-elapsed)/5000) {
            const auto &p=c.m_entityData.position;
            if(std::abs(int(p[0])-life.x)+std::abs(int(p[1])-life.y)+std::abs(int(p[2])-life.z)>=8) {
                Book b=w.m_legacy;place(b.lives[i],c);
                if(commit(w,b))return;
            }
        }
        if (expired(life,w.m_day,w.m_time)) {
            Book b=w.m_legacy; auto &l=b.lives[i]; endLife(l,c); l.phase=Dead; b.journals[i].day=w.m_day;
            if (commit(w,b)) { c.m_legacyCarrier=0; signal(w,c,&w.m_legacy.lives[i],out); } return;
        }
    }
    if (immobilized(c)) lockPosition(w,c);
    if (life.phase!=Regular && w.getClock()/2000!=(w.getClock()-elapsed)/2000) signal(w,c,&life,out);
}

// The route an elder never finished: one marked place in the country around
// the record cell where the life ended or was put down, chosen by the life
// itself. The authority writes it into the inherited ribbon; a reader of the
// journal derives the same place from the same cell.
struct UnfinishedRoute { int x=0,y=0,kind=-1; };
UnfinishedRoute unfinishedRoute(World &w,int life,int x,int y) {
    UnfinishedRoute best;
    const int rx=x/2048,ry=y/2048;
    const unsigned pick=wollay::landHash(unsigned(w.m_generationSeed)^0x726f7574u,life,rx*4096+ry);
    int found=0;
    for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy) {
        if(!dx && !dy)continue;
        auto *r=w.getRecord(rx+dx,ry+dy);
        if(!r || r->kind==Region::Record::SceneryNone || r->kind==Region::Record::SceneryCity ||
           r->kind<0 || r->kind>Region::Record::SceneryIsland)continue;
        ++found;
        if(wollay::landHash(pick,dx+2,dy+2)%unsigned(found)==0)best={int(r->center[0]),int(r->center[1]),r->kind};
    }
    if(best.kind<0) {
        // No marked place nearby: the sketch simply runs on to the next ridge.
        const float a=float(pick%6283u)*.001f;
        best.x=std::clamp(x+int(1100.f*std::cos(a)),64,0xffffff-64);
        best.y=std::clamp(y+int(1100.f*std::sin(a)),64,0xffffff-64);
    }
    return best;
}
constexpr int RouteX=29,RouteY=30,RouteKind=28;

void command(World &w,Creature &actor,const Interaction &a,ServerUpdates &out) {
    if (w.m_client || actor.m_entityData.hostilityType!=HostilityPlayer || !load(w)) return;
    Seal seal{}; std::memcpy(seal.data(),a.homeOwner,16);
    if (seal==Seal{} || (actor.m_legacySeal!=Seal{} && actor.m_legacySeal!=seal)) return;
    actor.m_legacySeal=seal;
    int i=ordinal(w.m_legacy,seal); actor.m_legacyIndex=i;
    if(!actor.m_playerData && (a.type==Sync || a.type==Oath || a.type==Retire || a.type==Stand)) {
        const int pages=notebookPages(a.pickupKey);
        if(pages>=0)actor.m_legacyNotebookCount=pages;
    }
    if (a.type==Sync) {
        if(!actor.m_legacyKnown && i>=0 && w.m_legacy.lives[i].partingSignature) {
            BytesIO data;bool found=false;
            if(w.m_database.readOptional(lastLightKey(i),data,found) && found && data.size()==sizeof(LastLight)) {
                LastLight leaf;data.read(&leaf,sizeof(leaf));
                if(leaf.valid())out.scarPassages.push_back(lastLightPage(leaf,actor.m_id,w.getSeed()));
            }
        }
        if(!actor.m_legacyKnown && (i<0 || w.m_legacy.lives[i].phase<Wounded))
            wollay::resumeDeepScar(w,actor,out);
        // Older dedicated hosts could not see a remote player's locally stored
        // recipes. Only that traveler's authenticated return can supply this
        // missing journal caption. The authority owns every life and reward.
        if(i>=0 && terminal(w.m_legacy.lives[i].phase) && w.m_legacy.journals[i].notebooks==0 &&
           actor.m_legacyNotebookCount>0) {
            Book repaired=w.m_legacy;repaired.journals[i].notebooks=actor.m_legacyNotebookCount;
            commit(w,repaired);
        }
        // On reconnect restore the saved location for a fallen traveler; a later owner
        // snapshot must not move the corpse or renew the deadline.
        if (i>=0 && !actor.m_legacyKnown && w.m_legacy.lives[i].phase>=Wounded) {
            const auto &l=w.m_legacy.lives[i]; actor.m_entityData.position=Pos(l.x+.5f,l.y+.5f,l.z+.5f);
        }
        // 2.2.39: a traveler sworn to a mortal journey (on the creation screen, or at a keeper since
        // 2.2.39) arrives sworn in every world; the epithet is kept for the stone (Lifeways.h).
        if ((unsigned(a.homeRevision)&0xffff0000u)==lifeway::SyncTag) {
            const int flags=(a.homeRevision>>8)&255,title=a.homeRevision&255;
            if ((flags&lifeway::SyncSworn) && actor.m_entityData.hp>0 && (i<0 || w.m_legacy.lives[i].phase==Regular)) {
                Book b=w.m_legacy;
                const int n=i<0?bind(b,actor):i;
                if (n>=0) {
                    auto &l=b.lives[n]; place(l,actor); enterJournal(b,n,actor,w.m_day); l.phase=Vowed;
                    if (commit(w,b)) { i=n; actor.m_legacyIndex=n; }
                }
            }
            if (i>=0 && w.m_legacy.lives[i].phase<Wounded) keepEpitaph(w,i,title,flags);
        }
        signal(w,actor,i<0?nullptr:&w.m_legacy.lives[i],out); return;
    }
    if (a.type==Farewell) {
        if (i<0 || w.m_legacy.lives[i].phase!=Wounded || w.m_legacy.lives[i].partingSignature ||
            expired(w.m_legacy.lives[i],w.m_day,w.m_time)) return;
        auto *pet=w.creatureByID(actor.m_companionId);
        auto sig=petSignature(actor.m_entityData.equipment.pet);
        if (!sig || !pet || pet->m_entityData.hp<=0 || pet->m_entityData.ownerId!=actor.m_id ||
            !withinReach(actor,*pet,12.f) ||
            (a.homeRevision==ExplicitDecision ?
                (addressed(a)!=pet->m_id || petSignature(a.item)!=sig) : !hold(actor,Farewell,w.getClock()))) return;
        Book b=w.m_legacy;
        rescue(b.lives[i]); b.lives[i].partingSignature=sig; b.lives[i].memories|=Parted;
        const auto &from=pet->m_entityData.position;
        const auto &to=actor.m_entityData.position;
        LastLight leaf;
        std::memcpy(leaf.name,pet->m_entityData.name,sizeof(leaf.name)-1);
        if(!leaf.name[0])std::memcpy(leaf.name,"Celestial slime",15);
        leaf.x=int(to[0]);leaf.y=int(to[1]);leaf.z=int(to[2]);leaf.day=w.m_day;
        if(!commit(w,b,nullptr,nullptr,i,&leaf))return;
        // The last motes follow the space between the two actual bodies.
        auto span=plasma::Vector<3,float>(to-from);
        for(int n=0;n<=8;++n) {
            float t=n/8.f;
            auto arc=span*t;
            arc[2]+=.6f+3.2f*t*(1.f-t);
            ServerUpdates::ParticlePacket mote;
            mote.position=from+Pos(arc);mote.acceleration={0,0,.9f};
            mote.color={.55f+.41f*t,.65f+.22f*t,1.f-.22f*t,1.f};
            mote.type=ParticleGlow;mote.size=n==0 || n==8?.18f:.11f;
            mote.count=n==0 || n==8?5:2;mote.spread=.18f;
            out.particles.push_back(mote);
        }
        cue(out,from,SoundChannel2,.64f);
        cue(out,to,SoundMagic02,1.22f);
        out.scarPassages.push_back(lastLightPage(leaf,actor.m_id,w.getSeed()));
        pet->m_entityData.hp=0;
        actor.m_legacyCarrier=0;
        signal(w,actor,&w.m_legacy.lives[i],out);
        return;
    }
    if (a.type==Yield) {
        // Patch 715: the wounded traveler gives in (LegacyChoice.inl's confirmed card): the wait ends as it
        // does when its time runs out.
        if (i<0 || w.m_legacy.lives[i].phase!=Wounded || a.homeRevision!=ExplicitDecision) return;
        Book b=w.m_legacy; auto &l=b.lives[i]; endLife(l,actor); l.phase=Dead; b.journals[i].day=w.m_day;
        if (commit(w,b)) { actor.m_legacyCarrier=0; signal(w,actor,&w.m_legacy.lives[i],out); }
        return;
    }
    if (actor.m_entityData.hp<=0 || immobilized(actor)) return;
    Creature *target=w.creatureByID(addressed(a));
    if (!target || !withinReach(actor,*target) || !w.inRange(actor.sightPosition(),target->sightPosition(),false,6.f)) return;
    Book b=w.m_legacy;
    if (a.type==Oath || a.type==Retire) {
        if (!wollay::campTool(actor.m_entityData.equipment.special,OathItem))return;
        const int selected=a.position[2];
        if(selected<Mentor || selected>Trader)return;
        const auto job=static_cast<Occupation>(selected);
        if(a.type==Oath && (selected!=Mentor || wollay::wardRole(*target)!=wollay::Keeper))return;
        if(!sponsorFor(*target,job) || !w.inRange(actor.m_entityData.position+Pos(0,0,1),
            target->m_entityData.position+Pos(0,0,1),false,5.f))return;
        // Any living traveler may put down the road for good: a sworn one, or
        // an ordinary one who has never taken the oath.
        if ((a.type==Oath && i>=0 && b.lives[i].phase!=Regular) ||
            (a.type==Retire && i>=0 && b.lives[i].phase!=Vowed && b.lives[i].phase!=Regular)) return;
        if (a.homeRevision!=ExplicitDecision && !hold(actor,a.type+256*selected,w.getClock(),target->m_id))return;
        if (i<0) i=bind(b,actor);
        if (i<0) return;
        auto &l=b.lives[i]; place(l,actor); enterJournal(b,i,actor,w.m_day); l.phase=a.type==Oath?Vowed:Retired;
        if(a.type==Retire)b.journals[i].profession=profession(actor.m_entityData.classType,job);
        if (commit(w,b,nullptr,a.type==Retire?&actor:nullptr,i)) {
            actor.m_legacyIndex=i;signal(w,actor,&w.m_legacy.lives[i],out);
            cue(out,target->m_entityData.position,job==Trader?SoundDropCoin:job==Innkeeper?SoundDrink2:SoundCraftProc,.85f);
        }
        return;
    }
    if (a.type==Visit) {
        const auto kind=memorial(*target);
        int n=target->m_entityData.questZone[0]&4095;
        if (kind==Regular || n<0 || n>=int(b.lives.size()) || b.lives[n].phase!=kind ||
            target->m_id!=0x6200000000000000LL+n)return;
        if(a.position[2]==1) {
            if(kind!=Retired || occupation(b.journals[n].profession)!=Innkeeper)return;
            const auto &p=actor.m_entityData.position;
            const auto bed=closestFurniture(w,target->m_entityData.position,StaticObjectBed,StaticObjectSleepingMat,true,18.f);
            if(!bed.object || !w.inRange(p+Pos(0,0,1),bed.object->position+Pos(0,0,1),false,5.f))return;
            Interaction rest;rest.type=InteractionUseObject;rest.position=bed.id;
            actor.m_interactions.push_back(rest);
            cue(out,bed.object->position,SoundMenuOpen2,.80f);
            return;
        }
        if(a.position[2]!=0)return;
        copyJournal(w,actor,*target,n,out);
        if (i<0) i=bind(b,actor);
        if (i<0 || !inherit(b.lives[i],b.lives[n],n)) return;
        const auto &pos=actor.m_entityData.position; auto *z=w.zone(int(pos[0])/256,int(pos[1])/256);
        if (!z) return;
        Zone::ZoneItem drop; drop.item.category=ItemCategorySpecial; drop.item.id=Ribbon; drop.item.level=1;
        {
            // The ribbon carries the elder's unfinished route for the successor.
            const auto route=unfinishedRoute(w,n,b.lives[n].x,b.lives[n].y);
            drop.item.modifier=unsigned(n+1);
            drop.item.spirits[RouteX].level=route.x;drop.item.spirits[RouteY].level=route.y;
            drop.item.spirits[RouteKind].level=route.kind+1;
            markGrave(drop.item,b.lives[n]); // The trail goes on to where the elder rests (SuccessorMemento.inl).
        }
        drop.position=pos; drop.rotation=0.f; drop.dropDay=w.m_day; drop.reservedId=actor.m_id;
        drop.reservationMs=15000; std::memcpy(drop.reservedName,actor.m_entityData.name,16);
        drop.spawnKey=0x74000000u+static_cast<unsigned>(i); z->m_items.push_back(drop);
        bool dirty=z->m_modified; z->m_modified=true;
        if (!commit(w,b,z)) { z->m_items.pop_back(); z->m_modified=dirty; return; }
        actor.m_legacyIndex=i; out.items.emplace_back(*z); signal(w,actor,&w.m_legacy.lives[i],out);
        return;
    }
    int j=target->m_legacyIndex;
    if (target==&actor || target->m_entityData.hostilityType!=HostilityPlayer || j<0 || j>=int(b.lives.size()) ||
        b.lives[j].phase!=Wounded || expired(b.lives[j],w.m_day,w.m_time)) return;
    if (a.type==Carry) {
        if(target->m_legacyCarrier!=actor.m_id && carriesPatient(w,actor))return;
        if (target->m_legacyCarrier==actor.m_id) {
            auto &patient=b.lives[j];
            const auto &rest=actor.m_entityData.position;
            place(patient,*target);
            patient.x=int(rest[0]);patient.y=int(rest[1]);patient.z=int(rest[2]);
            if (!commit(w,b))return;
            target->m_legacyAnchor=target->m_entityData.position=rest;
        }
        if (target->m_legacyCarrier && target->m_legacyCarrier!=actor.m_id) return;
        const bool lifting=!target->m_legacyCarrier;
        target->m_legacyCarrier=lifting?actor.m_id:0;
        actor.m_legacyPassenger=lifting?target->m_id:0;
        cue(out,actor.m_entityData.position,SlingCloth,lifting?1.03f:.83f);
        signal(w,*target,&w.m_legacy.lives[j],out); return;
    }
    if (a.type==Stand) {
        if (i<0 || (a.homeRevision!=ExplicitDecision && !hold(actor,Stand,w.getClock(),target->m_id)) || !lastStand(b.lives[i],b.lives[j])) return;
        endLife(b.lives[i],actor); enterJournal(b,i,actor,w.m_day);
        if (!commit(w,b,nullptr,&actor,i)) return;
        signal(w,actor,&w.m_legacy.lives[i],out);
    } else if (a.type==Treat) {
        // A real life potion is dropped at the casualty. The medicine and the rescue
        // share one SQLite transaction, so a crash cannot duplicate either.
        const Medicine bottle=bedsidePotion(w,*target,actor);
        if(!bottle.zone) return;
        auto &z=*bottle.zone;
        auto at=z.m_items.begin()+bottle.index;
        auto original=*at;
        z.m_items.erase(at);
        rescue(b.lives[j]);
        const bool dirty=z.m_modified;
        z.m_modified=true;
        if(!commit(w,b,&z)) {
            z.m_items.insert(z.m_items.begin()+bottle.index,original);
            z.m_modified=dirty;
            return;
        }
        out.items.emplace_back(z);
        cue(out,target->m_entityData.position,SoundDrink2,.87f);
    } else return;
    target->m_legacyCarrier=0; signal(w,*target,&w.m_legacy.lives[j],out);
}
#ifndef CUBE_SERVER
// A successor who carries the elder's ribbon to the end of its sketched route
// finishes the journey. The ribbon is tied off; nothing else announces it.
static void followRibbon(GameController &g) {
    auto *p=g.m_player;
    if(!p || p->m_entityData.hp<=0 || immobilized(*p))return;
    static int lastLook=0;
    const int clock=g.m_world.getClock();
    if(clock>=lastLook && clock-lastLook<2000)return;
    lastLook=clock;
    const auto &q=p->m_entityData.position;
    const Item *tied=nullptr;
    auto arrive=[&](Item &item) {
        if(!wollay::campTool(item,Ribbon) || item.level!=1 || !item.modifier)return false;
        const int x=item.spirits[RouteX].level,y=item.spirits[RouteY].level;
        if(x<=0 || y<=0)return false;
        const float dx=float(int(q[0])-x),dy=float(int(q[1])-y);
        if(dx*dx+dy*dy>56.f*56.f)return false;
        item.level=2;tied=&item;return true;
    };
    bool done=arrive(p->m_entityData.equipment.special);
    for(auto &tab:p->m_inventory.m_inventoryTabs)for(auto &stack:tab)
        if(!done && stack.quantity>0)done=arrive(stack.item);
    if(done) {
        // The last note in the margin points on to where the elder rests (SuccessorMemento.inl).
        std::wstring line=L"This is where the old map ends. I walked the rest of their route.";
        const int gx=tied?tied->spirits[GraveX].level:0,gy=tied?tied->spirits[GraveY].level:0;
        if(gx>0 && gy>0) {
            static const wchar_t *const ways[]={L"south",L"southeast",L"east",L"northeast",L"north",L"northwest",L"west",L"southwest"};
            const int ex=gx-int(q[0]),ey=gy-int(q[1]);
            const int way=(int(std::lround(std::atan2(double(ex),double(-ey))*4./3.141592653589793))+8)%8;
            const int blocks=int(std::sqrt(float(ex)*ex+float(ey)*ey)/10.f)*10;
            line+=std::wstring(L" The last note in the margin points ")+ways[way]+
                (tied->spirits[GravePhase].level==Retired?L", to where they settled":L", to where they rest")+
                L", about "+std::to_wstring((std::max)(10,blocks))+L" blocks on. I'll carry the ribbon there.";
        }
        g.speakNearby(p->m_id,line,true);
    }
    // At the elder's stone (or seat) the ribbon's carrier says so once; the host leaves their keepsake there.
    static int lastGrave=-1;
    const Item &held=p->m_entityData.equipment.special;
    if(wollay::campTool(held,Ribbon) && held.modifier && held.spirits[GraveX].level>0 && lastGrave!=int(held.modifier)) {
        const float dx=float(int(q[0])-held.spirits[GraveX].level),dy=float(int(q[1])-held.spirits[GraveY].level);
        if(dx*dx+dy*dy<9.f*9.f) {
            lastGrave=int(held.modifier);
            g.speakNearby(p->m_id,held.spirits[GravePhase].level==Retired?L"So this is where the road brought them in the end.":
                L"Here they are. I brought the ribbon the whole way.",true);
        }
    }
}
void handshake(GameController &g) {
    followRibbon(g);
    auto *p=g.m_player;
    if (!p || g.m_world.getName().empty() || !g.m_gameScreen->isVisible()) return;
    const int clock=g.m_world.getClock();
    if (p->m_legacySync>=0 && clock>=p->m_legacySync && clock-p->m_legacySync<(p->m_legacyKnown?30000:1500)) return;
    Interaction a; a.type=static_cast<InteractionType>(Sync);
    if(p->m_playerData)a.pickupKey=notebookReport(p->m_playerData->knownFormulas.size());
    a.homeRevision=int(lifeway::syncWord(*p)); // 2.2.39: the mortal oath and epithet (Lifeways.h)
    if (wollay::signHomeAction(g,a)) { p->m_interactions.push_back(a); p->m_legacySync=clock; }
}
#include "LegacyChoice.inl"
#endif
} }
