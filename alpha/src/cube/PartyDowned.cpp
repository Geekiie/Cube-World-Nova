// 2.2.15: the party down-and-revive system. See include/cube/PartyDowned.h for the rules.
#include "cube/PartyDowned.h"
#include "cube/BuffPacket.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/Interaction.h"
#include "cube/LivingLegacy.h"
#include "cube/ParticleIds.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/SkillIds.h"
#include "cube/SoundIds.h"
#include "cube/World.h"
#include <algorithm>
#include <cmath>
#include <string>
#ifndef CUBE_SERVER
#include "cube/GameController.h"
#include "cube/WollayControls.h"
#include "cube/NovaDialogMenu.h"
#include "cube/CubeShader.h"
#include "cube/Sprite.h"
#endif

namespace cube { namespace downed {
namespace {
using Pos=plasma::Vector<3,Fixed>;
using Dir=plasma::Vector<3,float>;
// A party member up anywhere within this reach can come back for the fallen (two zones).
constexpr float PartyReach=192.f;
// Allies this close lengthen the bleed (5 s each).
constexpr float CloseAlly=32.f;
// A hired companion stays a party member this far from its employer, and kneels this close.
constexpr float CompanionReach=96.f, CompanionKneel=4.6f;
// A held revive lapses this long after the reviver's last hold packet (they repeat every 200 ms).
constexpr int HoldSeenMs=450;
// The risen keep their 5% this long against stale snapshots from before the revive.
constexpr int GraceMs=2000;
// The owning client waits this long for the host's verdict before it falls back to a plain death.
constexpr int VerdictMs=2500;

int clock(World &w) { return w.getClock(); }
float gap(const Creature &a,const Creature &b) { return Dir(a.m_entityData.position-b.m_entityData.position).length(); }
bool playerOwned(World &w,const Creature &c) {
    if(c.m_entityData.hostilityType!=HostilityPet || !c.m_entityData.ownerId ||
       (c.m_entityData.appearance.appearanceFlags&(1<<AppearanceFlagSummoned)) || c.m_entityData.race==RaceBomb)return false;
    const Creature *owner=w.creatureByID(c.m_entityData.ownerId);
    return owner && owner->m_entityData.hostilityType==HostilityPlayer;
}
// Travelers, and the animals and hired companions travelers keep. Nobody else goes down.
bool member(World &w,const Creature &c) {
    return c.m_entityData.hostilityType==HostilityPlayer || playerOwned(w,c);
}
// Up and able to help: alive, not down, not a sworn traveler's wound, not still arriving.
bool standing(const Creature &c) {
    return c.m_entityData.hp>0.f && c.m_downState!=Down && c.m_downState!=Pending &&
           legacy::phase(c)<legacy::Wounded && !c.m_awaitingField;
}
unsigned elapsedSince(World &w,int previous) {
    return static_cast<unsigned>(clock(w))-static_cast<unsigned>(previous);
}
bool handsFree(const Creature &c) {
    return standing(c) && c.m_entityData.currentAbility==AbilityNone && c.m_entityData.stunTime<=0 &&
           !c.m_legacyPassenger && c.m_downSetbackMs==0;
}
bool withinReach(World &w,Creature &helper,Creature &patient,float reach) {
    return gap(helper,patient)<=reach &&
           w.interactionLine(helper.sightPosition(),patient.m_entityData.position,reach+1.f);
}
void releaseHands(World &w,Creature &patient) {
    if(auto *helper=w.creatureByID(patient.m_downReviver);helper && helper->m_downPatient==patient.m_id)
        helper->m_downPatient=0;
    if(patient.m_downReviver)patient.m_downSignalMs=1000000;
    patient.m_downReviver=0;
}
Creature *hired(World &w,const Creature &employer) {
    if(employer.m_entityData.hostilityType!=HostilityPlayer || !employer.m_paidGuildCompanion)return nullptr;
    Creature *h=w.creatureByID(employer.m_paidGuildCompanion);
    return h && h->m_entityData.ownerId==employer.m_id ? h : nullptr;
}
// The party members up who could still come back for this one, and how many are close.
int allies(World &w,Creature &c,int *close=nullptr) {
    int count=0,closeBy=0;
    for(const auto &entry:w.m_creatures) {
        Creature *o=entry.second;
        if(!o || o==&c || o->m_entityData.hostilityType!=HostilityPlayer || !standing(*o))continue;
        if(w.isHostile(o,&c))continue;
        const float d=gap(*o,c);
        if(d>PartyReach)continue;
        ++count;if(d<=CloseAlly)++closeBy;
    }
    if(Creature *h=hired(w,c)) {
        const float d=gap(*h,c);
        if(standing(*h) && d<=CompanionReach){++count;if(d<=CloseAlly)++closeBy;}
    }
    if(close)*close=closeBy;
    return count;
}
long long addressed(const Interaction &a) {
    const unsigned long long id=(static_cast<unsigned long long>(static_cast<unsigned int>(a.position[1]))<<32) |
                                static_cast<unsigned int>(a.position[0]);
    return static_cast<long long>(id);
}
void sound(ServerUpdates &out,const Pos &at,int id,float pitch,float volume=.7f) {
    ServerUpdates::SoundPacket s;
    s.position=Dir(at);s.sound=id;s.pitch=pitch;s.volume=volume;
    out.sounds.push_back(s);
}
void motes(ServerUpdates &out,const Creature &c,const plasma::Vector<4,float> &color,int count,float rise,float size=.08f) {
    ServerUpdates::ParticlePacket p;
    p.position=c.m_entityData.position;
    p.acceleration={0,0,rise};
    p.color=color;p.size=size;p.count=count;p.type=ParticleGlow;
    p.spread=(std::max)(.3f,c.m_entityData.appearance.size[0]*.4f);
    out.particles.push_back(p);
}
// Where the body comes to rest: straight down onto the first solid ground (a fall in mid-air
// or a stumble off a ledge ends on the ground, not hanging where the last blow landed).
void settle(World &w,Creature &c) {
    auto &e=c.m_entityData;
    c.m_downAnchor=e.position;
    const float half=e.appearance.size[2]*.5f;
    const float drop=w.rayLength(e.position,Dir(0,0,-1),24.f,false,false);
    if(drop<24.f && drop>half+.05f)c.m_downAnchor[2]=e.position[2]-Fixed(drop-half);
}
void signal(World &w,Creature &c,ServerUpdates &out) {
    BuffPacket p{};
    p.targetId=c.m_id;
    p.sourceId=c.m_downState;
    p.buff.type=static_cast<unsigned char>(Signal);
    const int fill=int(std::lround(std::clamp(c.m_downRevive,0.f,1.f)*999.f));
    p.buff.strength=float((c.m_downSerial&8191)*1000+fill);
    p.buff.timeRemaining=std::clamp(c.m_downBleedMs,0,120000);
    p.buff.sourceId=c.m_downReviver;
    out.buffs.push_back(p);
    c.m_downSignalMs=0;
    (void)w;
}
// Everyone who was fighting the fallen forgets them for now (the native death does the same);
// enemy targeting chooses again among those still standing (combat-ai's foe::targetable).
void forget(World &w,Creature &c) {
    for(const auto &entry:w.m_creatures) {
        Creature *o=entry.second;
        if(!o || o==&c)continue;
        if(o->m_opponentId==c.m_id)o->m_opponentId=0;
        o->m_aggro.erase(c.m_id);
    }
}
void begin(World &w,Creature &c,ServerUpdates &out) {
    auto &e=c.m_entityData;
    int close=0;allies(w,c,&close);
    c.m_downState=Down;
    c.m_downSerial=(c.m_downSerial+1)&8191;
    c.m_downBleedMs=(std::min)(MaxBleedMs,BaseBleedMs+close*AllyBleedMs);
    c.m_downRevive=0.f;c.m_downShown=0.f;
    c.m_downReviver=0;c.m_downPatient=0;
    c.m_downClock=clock(w);c.m_downCheckMs=0;
    settle(w,c);
    e.hp=0.f;e.timeSinceAbility=0;
    c.stopActions();
    lockPosition(w,c);
    forget(w,c);
    sound(out,e.position,SoundHumanVoice02,.72f,.8f);
    motes(out,c,{.78f,.12f,.10f,.9f},6,-.6f);
    signal(w,c,out);
}
void rise(World &w,Creature &c,ServerUpdates &out) {
    auto &e=c.m_entityData;
    releaseHands(w,c);
    c.m_downState=Rising;c.m_downClock=clock(w);
    c.m_downRevive=0.f;c.m_downReviver=0;c.m_downBleedMs=0;
    e.hp=(std::max)(e.hp,(std::max)(1.f,c.maxHP()*RevivedHealth));
    e.currentAbility=AbilityNone;e.timeSinceAbility=0;e.stunTime=0;
    e.velocity={0,0,0};e.acceleration={0,0,0};
    sound(out,e.position,SoundUpgrade2,1.05f,.75f);
    motes(out,c,{.62f,.95f,.52f,.95f},14,1.1f,.1f);
    signal(w,c,out);
}
void expire(World &w,Creature &c,ServerUpdates &out) {
    auto &e=c.m_entityData;
    releaseHands(w,c);
    c.m_downState=Out;c.m_downClock=clock(w);
    c.m_downRevive=0.f;c.m_downReviver=0;c.m_downBleedMs=0;
    e.currentAbility=AbilityNone;e.timeSinceAbility=0;
    // The ordinary death now: a traveler's animal goes with them, as it always has.
    if(e.hostilityType==HostilityPlayer && legacy::phase(c)==legacy::Regular && c.m_companionId)
        if(Creature *pet=w.creatureByID(c.m_companionId);pet && pet->m_entityData.hp>0.f && pet->m_downState!=Down) {
            pet->m_entityData.hp=0.f;pet->m_entityData.timeSinceAbility=0;pet->m_aggro.clear();
        }
    sound(out,e.position,SoundDestroy2,.85f,.8f);
    signal(w,c,out);
}
void clear(World &w,Creature &c,ServerUpdates &out) {
    releaseHands(w,c);
    c.m_downState=None;c.m_downRevive=0.f;c.m_downReviver=0;c.m_downBleedMs=0;c.m_downClock=clock(w);
    signal(w,c,out);
}
}

State state(const Creature &c) { return static_cast<State>(c.m_downState); }
bool isDowned(const Creature &c) { return c.m_downState==Down || c.m_downState==Pending; }
bool holds(const Creature &c) { return c.m_downState==Down || c.m_downState==Pending || c.m_downState==Rising; }

long long reviving(World &w,const Creature &c) {
    if(!c.m_downPatient || elapsedSince(w,c.m_downPatientSeen)>HoldSeenMs)return 0;
    const Creature *p=w.creatureByID(c.m_downPatient);
    return p && p->m_downState==Down && p->m_downReviver==c.m_id ? c.m_downPatient : 0;
}

bool wouldDown(World &w,Creature &c) {
    if(!member(w,c) || legacy::phase(c)>=legacy::Wounded || legacy::memorial(c)!=legacy::Regular ||
       c.m_awaitingField || c.m_entityData.currentAbility==AbilityRidePet)return false;
    return allies(w,c)>0;
}

bool fall(World &w,Creature &c,ServerUpdates &out) {
    if(w.m_client || c.m_entityData.hostilityType==HostilityPlayer || c.m_downState==Down || !wouldDown(w,c))return false;
    begin(w,c,out);
    return true;
}

bool strike(World &w,Creature &target,Creature *attacker,float damage,ServerUpdates &out) {
    if(w.m_client || target.m_downState!=Down || !attacker || attacker==&target || !(damage>0.f) ||
       !w.isHostile(attacker,&target))return false;
    const float share=(std::min)(1.f,damage/(std::max)(1.f,target.maxHP()));
    target.m_downBleedMs-=2500+int(share*12000.f);
    target.m_downRevive=(std::max)(0.f,target.m_downRevive-.15f);
    sound(out,target.m_entityData.position,SoundHit,.8f,.8f);
    motes(out,target,{.82f,.10f,.08f,.95f},5,-1.f);
    if(target.m_downBleedMs<=0)expire(w,target,out);
    else signal(w,target,out);
    return true;
}

void struck(World &w,Creature &target,float damage) {
    if(w.m_client || !(damage>0.f))return;
    const long long id=reviving(w,target);
    if(!id)return;
    Creature *patient=w.creatureByID(id);
    if(!patient)return;
    const float share=(std::min)(.2f,damage/(std::max)(1.f,target.maxHP()));
    patient->m_downRevive=(std::max)(0.f,patient->m_downRevive-.10f-share);
    releaseHands(w,*patient);
    target.m_downSetbackMs=HoldSeenMs;
}

bool mend(World &w,Creature &patient,Creature &caster,const Pos &splash,ServerUpdates &out) {
    if(w.m_client || patient.m_downState!=Down || &patient==&caster || !standing(caster) || w.isHostile(&caster,&patient) ||
       !w.interactionLine(splash,patient.m_entityData.position,5.f))return false;
    // Eight pulses a cast: about half a revive at the first skill point, a whole one by fifteen.
    const int skill=std::clamp(caster.m_entityData.skillLevels[SkillClassAbilityFirst],0,15);
    patient.m_downRevive+=.05f*(1.f+.12f*float(skill));
    motes(out,patient,{.45f,.78f,1.f,.9f},4,.9f);
    if(patient.m_downRevive>=1.f)rise(w,patient,out);
    else patient.m_downSignalMs=1000000;
    return true;
}

void lockPosition(World &w,Creature &c) {
    if(!isDowned(c))return;
    auto &e=c.m_entityData;
    // A health sample can have left the owner before the host decided this fall.
    if(c.m_downState==Down)e.hp=0.f;
    e.position=c.m_downAnchor;
    e.velocity={0,0,0};e.acceleration={0,0,0};e.retreat={0,0,0};
    e.currentAbility=AbilitySleep;e.timeSinceAbility=1500;e.stunTime=0;
    c.m_drawnPosition=e.position;
    (void)w;
}

void tick(World &w,Creature &c,int ms,ServerUpdates &out) {
    auto &e=c.m_entityData;
    c.m_downSetbackMs=(std::max)(0,c.m_downSetbackMs-ms);
    if(c.m_downPatient && !reviving(w,c))c.m_downPatient=0;
    if(c.m_downState==None && (e.hp>0.f || e.hostilityType!=HostilityPlayer))return;
    // The ring's drawn fill eases to the host's progress (the host draws it too).
    c.m_downShown+=(c.m_downRevive-c.m_downShown)*(std::min)(1.f,ms*.008f);
    if(w.m_client) {
        // A client holds bodies where they lie and keeps the shown clock and ring moving between signals.
        if(isDowned(c)) {
            lockPosition(w,c);
            if(c.m_downState==Down && !c.m_downReviver)c.m_downBleedMs=(std::max)(0,c.m_downBleedMs-ms);
            if(c.m_downState==Pending && (elapsedSince(w,c.m_downClock)>VerdictMs))c.m_downState=Out;
        } else if(c.m_downState==Rising) {
            if(elapsedSince(w,c.m_downClock)>=GraceMs)c.m_downState=None;
            else if(e.hp<=0.f)e.hp=(std::max)(1.f,c.maxHP()*RevivedHealth);
        } else if(c.m_downState==Out && e.hp>0.f)c.m_downState=None;
        return;
    }
    c.m_downSignalMs+=ms;
    switch(c.m_downState) {
    case None:
    case Pending:
        // A traveler's own client reported 0 hp: the verdict. A sworn traveler at the end of the
        // bleed (or alone) takes the oath's wound instead (legacy::tick runs after this).
        if(e.hp>0.f){c.m_downState=None;return;}
        if(legacy::phase(c)>=legacy::Wounded || legacy::memorial(c)!=legacy::Regular || c.m_awaitingField)return;
        if(wouldDown(w,c))begin(w,c,out);
        else {
            c.m_downSerial=(c.m_downSerial+1)&8191;
            c.m_downState=Out;c.m_downClock=clock(w);signal(w,c,out);
        }
        return;
    case Out:
        if(e.hp>0.f)clear(w,c,out);
        return;
    case Rising:
        if(elapsedSince(w,c.m_downClock)>=GraceMs){clear(w,c,out);return;}
        // A snapshot sent before the owner heard of the revive still says 0.
        if(e.hp<=0.f)e.hp=(std::max)(1.f,c.maxHP()*RevivedHealth);
        if(c.m_downSignalMs>=500)signal(w,c,out);
        return;
    default:
        break;
    }
    // Down.
    lockPosition(w,c);
    float gain=0.f;
    if(Creature *r=w.creatureByID(c.m_downReviver);r && r->m_downPatient==c.m_id &&
       r->m_entityData.hostilityType==HostilityPlayer && elapsedSince(w,c.m_downReviverSeen)<=HoldSeenMs &&
       handsFree(*r) && withinReach(w,*r,c,ReviveReach+.8f))
        gain=float(ms)/float(ReviveMs);
    else if(c.m_downReviver && c.m_downReviver!=c.m_paidGuildCompanion)
        releaseHands(w,c);
    if(gain<=0.f) {
        // A hired companion kneels beside its fallen employer (CombatBehavior brings it over).
        if(Creature *h=hired(w,c);h && handsFree(*h) && withinReach(w,*h,c,CompanionKneel)) {
            auto &he=h->m_entityData;
            const Dir to(e.position-he.position);
            he.acceleration={0,0,0};he.velocity[0]=he.velocity[1]=0.f;
            if(to[0]*to[0]+to[1]*to[1]>.01f)he.rotation[2]=std::atan2(-to[0],to[1])*57.29578f;
            if(c.m_downReviver!=h->m_id)c.m_downSignalMs=1000000;
            c.m_downReviver=h->m_id;c.m_downReviverSeen=clock(w);
            h->m_downPatient=c.m_id;h->m_downPatientSeen=clock(w);
            gain=float(ms)/float(CompanionReviveMs);
        } else if(c.m_downReviver)releaseHands(w,c);
    }
    if(gain>0.f)c.m_downRevive+=gain;
    else {
        c.m_downBleedMs-=ms;
        c.m_downRevive=(std::max)(0.f,c.m_downRevive-ms*.00004f);
        if(clock(w)/1400!=(clock(w)-ms)/1400)motes(out,c,{.70f,.09f,.08f,.85f},2,-.8f,.06f);
    }
    if(c.m_downRevive>=1.f){rise(w,c,out);return;}
    if(c.m_downBleedMs<=0){expire(w,c,out);return;}
    c.m_downCheckMs+=ms;
    if(c.m_downCheckMs>=500) {
        c.m_downCheckMs=0;
        // Everyone in the party down: the ordinary death for all of them.
        if(!allies(w,c)){expire(w,c,out);return;}
    }
    if(c.m_downSignalMs>=(c.m_downReviver?250:1000))signal(w,c,out);
}

void command(World &w,Creature &actor,const Interaction &a,ServerUpdates &out) {
    if(w.m_client)return;
    if(a.type==static_cast<InteractionType>(GiveIn)) {
        if(actor.m_downState==Down && !actor.m_downReviver && actor.m_entityData.hostilityType==HostilityPlayer &&
           (!a.homeRevision || (a.homeRevision==1+(actor.m_downSerial&8191) && addressed(a)==actor.m_id)))expire(w,actor,out);
        return;
    }
    if(a.type!=static_cast<InteractionType>(ReviveHold) || actor.m_entityData.hostilityType!=HostilityPlayer || !standing(actor))return;
    Creature *p=w.creatureByID(addressed(a));
    if(!p || p==&actor || p->m_downState!=Down || !member(w,*p) || w.isHostile(&actor,p))return;
    if(a.homeRevision && a.homeRevision!=1+(p->m_downSerial&8191))return;
    if(a.position[2]==1) {
        if(p->m_downReviver==actor.m_id)releaseHands(w,*p);
        return;
    }
    if(a.position[2]!=0 || !handsFree(actor) || !withinReach(w,actor,*p,ReviveReach+.8f))return;
    // One pair of hands at a time; a second helper waits for the first to let go.
    if(p->m_downReviver!=actor.m_id && p->m_downReviver) {
        auto *other=w.creatureByID(p->m_downReviver);
        if(other && other->m_entityData.hostilityType==HostilityPlayer && handsFree(*other) &&
           reviving(w,*other)==p->m_id && withinReach(w,*other,*p,ReviveReach+.8f))return;
        releaseHands(w,*p);
    }
    if(auto *old=w.creatureByID(actor.m_downPatient);old && old!=p && old->m_downReviver==actor.m_id)
        releaseHands(w,*old);
    if(p->m_downReviver!=actor.m_id)p->m_downSignalMs=1000000;
    p->m_downReviver=actor.m_id;p->m_downReviverSeen=clock(w);
    actor.m_downPatient=p->m_id;actor.m_downPatientSeen=clock(w);
}

void receive(World &w,const BuffPacket &p) {
    // The host holds the states itself; only a client takes them from the packet.
    if(!w.m_client || p.buff.type!=static_cast<unsigned char>(Signal))return;
    Creature *c=w.creatureByID(p.targetId);
    if(!c || p.sourceId<None || p.sourceId>Out)return;
    const float s=p.buff.strength;
    if(!(s>=0.f && s<8192000.f) || p.buff.timeRemaining<0 || p.buff.timeRemaining>120000)return;
    const int code=int(s),serial=code/1000;
    const float fill=float(code%1000)/999.f;
    const bool seen=c->m_downLastVerdict>=0;
    const unsigned advance=(unsigned(serial)-unsigned(c->m_downSerial))&8191u;
    if(seen && advance>=4096u)return;
    const bool same=seen && advance==0;
    if(same) {
        if(c->m_downState==Pending)return;
        if(c->m_downLastVerdict==None && p.sourceId!=None)return;
        if((c->m_downLastVerdict==Rising || c->m_downLastVerdict==Out) &&
           p.sourceId!=None && p.sourceId!=c->m_downLastVerdict)return;
        if(p.sourceId!=Down && p.sourceId==c->m_downLastVerdict)return;
    }
    if(p.sourceId!=Down || c->m_downReviver!=p.buff.sourceId)releaseHands(w,*c);
    c->m_downSerial=serial;
    c->m_downLastVerdict=int(p.sourceId);
    const bool mine=c==w.m_localPlayer;
    auto &e=c->m_entityData;
    switch(p.sourceId) {
    case Down:
        if(!same || c->m_downState!=Down) {
            if(c->m_downState!=Pending)settle(w,*c);
            c->m_downShown=fill;c->m_downClock=clock(w);
            if(mine)c->stopActions();
        }
        c->m_downState=Down;
        c->m_downBleedMs=p.buff.timeRemaining;c->m_downRevive=fill;c->m_downReviver=p.buff.sourceId;
        if(auto *helper=w.creatureByID(c->m_downReviver)) {
            helper->m_downPatient=c->m_id;helper->m_downPatientSeen=clock(w);
        }
        lockPosition(w,*c);
        break;
    case Rising:
        c->m_downState=Rising;c->m_downClock=clock(w);
        c->m_downRevive=c->m_downShown=0.f;c->m_downReviver=0;
        e.currentAbility=AbilityNone;e.timeSinceAbility=0;
        e.hp=(std::max)(e.hp,(std::max)(1.f,c->maxHP()*RevivedHealth));
        if(mine){e.stunTime=0;e.velocity={0,0,0};}
        break;
    case Out:
        c->m_downState=Out;c->m_downReviver=0;c->m_downRevive=0.f;
        if(e.currentAbility==AbilitySleep)e.currentAbility=AbilityNone;
        break;
    default:
        if(isDowned(*c) && e.currentAbility==AbilitySleep)e.currentAbility=AbilityNone;
        c->m_downState=None;c->m_downReviver=0;c->m_downRevive=0.f;
        break;
    }
}

#ifndef CUBE_SERVER
namespace {
bool stillThisFrame=false;
long long stillPatient=0;
std::wstring aidStatus;
std::wstring nameOf(const Creature &c) {
    std::wstring name;
    for(unsigned char ch:c.m_entityData.name){if(!ch)break;name+=wchar_t(ch);}
    return name;
}
void ask(GameController &g,int type,long long target,bool release=false) {
    Interaction a;
    a.type=static_cast<InteractionType>(type);
    if(type==GiveIn)a.homeRevision=1+(g.m_player->m_downSerial&8191);
    if(type==ReviveHold)a.homeRevision=1+(g.m_player->m_downHoldSerial&8191);
    const auto id=static_cast<unsigned long long>(target);
    a.position={int(id),int(id>>32),release?1:0};
    g.m_player->m_interactions.push_back(a);
}
struct DownChoice {dialog_menu::Menu sheet;long long actor=0;int serial=0,world=0;};
DownChoice choice;
bool canAnswer(GameController &g) {
    const auto *p=g.m_player;
    return p && !g.m_mapOpen && p->m_id==choice.actor && g.m_world.getSeed()==choice.world &&
        p->m_downSerial==choice.serial && p->m_downState==Down && !p->m_downReviver && p->m_entityData.hp<=0;
}
void answer(GameController &g,int id) {
    if(id==-1)return;
    if(id==2 && canAnswer(g))ask(g,GiveIn,g.m_player->m_id);
    closeDecision();
}
}
bool decisionOpen(){return choice.sheet.open;}
void closeDecision(){choice=DownChoice{};}
bool decisionKey(GameController &g,unsigned char key) {
    if(!decisionOpen())return false;
    answer(g,dialog_menu::key(choice.sheet,key,controls::binding("interact")));return true;
}
void decisionClick(GameController &g){if(decisionOpen() && !choice.sheet.rows.empty())answer(g,dialog_menu::click(g,choice.sheet));}
void drawDecision(GameController &g) {
    const auto *p=g.m_player;
    if(!p || !isDowned(*p) || g.m_mapOpen){
        closeDecision();
        if(p && !g.m_mapOpen && !aidStatus.empty())
            skin::text(aidStatus,float(g.m_windowWidth)*.5f,float(g.m_windowHeight)*.29f,11.f,skin::pal::ink,1,true,2.f);
        return;
    }
    const int seconds=(p->m_downBleedMs+999)/1000;
    std::wstring status=p->m_downState==Pending?L"Down":p->m_downReviver?L"Being revived":L"Down  "+std::to_wstring(seconds)+L" s";
    skin::text(status,float(g.m_windowWidth)*.5f,float(g.m_windowHeight)*.29f,11.f,skin::pal::ink,1,true,2.f);
    if(choice.sheet.open){if(canAnswer(g))dialog_menu::draw(g,choice.sheet);else closeDecision();}
}
bool controls(GameController &g,bool held,int ms,bool available,bool pressed) {
    stillThisFrame=false;stillPatient=0;aidStatus.clear();
    if(decisionOpen() && !canAnswer(g))closeDecision();
    Creature *p=g.m_player;
    if(!p)return false;
    World &w=g.m_world;
    auto &e=p->m_entityData;
    const bool moving=g.m_inputs[InputKeyW] || g.m_inputs[InputKeyS] || g.m_inputs[InputKeyA] || g.m_inputs[InputKeyD] ||
        g.m_inputs[InputKeySpace] || g.m_inputs[InputMouseLeft] || g.m_inputs[InputMouseRight] ||
        std::abs(g.m_moveStick[0])>.15f || std::abs(g.m_moveStick[1])>.15f;
    auto standUp=[&]{ask(g,ReviveHold,p->m_downHoldTarget,true);p->m_downHoldTarget=0;p->m_downHoldMs=0;};
    if(p->m_downHoldTarget && (!available || pressed || moving || !handsFree(*p))) {
        standUp();
        if(pressed && available && e.hp>0.f){g.m_livingInteractionHint.clear();return true;}
    }
    if(!available)return false;
    if(e.hp<=0.f) {
        if(legacy::immobilized(*p))return false;
        // The moment between the fall and the host's verdict: do not let R respawn yet.
        if(p->m_downState==None && wouldDown(w,*p)) {
            p->m_downState=Pending;p->m_downClock=w.getClock();p->m_downHoldMs=0;
            settle(w,*p);
        }
        if(!isDowned(*p))return false;
        const bool ready=p->m_downState==Down && !p->m_downReviver;
        if(ready && pressed && !decisionOpen()) {
            choice=DownChoice{};choice.actor=p->m_id;choice.serial=p->m_downSerial;choice.world=w.getSeed();
            auto &sheet=choice.sheet;sheet.open=true;sheet.openedAt=GetTickCount64();
            sheet.title=L"Waiting for help";sheet.body=L"An ally can still bring you back. Giving in ends this rescue.";
            sheet.choices={{1,L"Wait for help"},{2,L"Give in"}};
        }
        g.m_livingInteractionHint=ready && !decisionOpen()?controls::interactionPrompt("interact",L"Choose"):std::wstring{};
        return true;
    }
    p->m_downHoldMs=(std::min)(p->m_downHoldMs,200);
    auto candidate=[&](Creature *ally) {
        return ally && ally!=p && ally->m_downState==Down && member(w,*ally) &&
               !w.isHostile(p,ally) && withinReach(w,*p,*ally,ReviveReach);
    };
    Creature *best=nullptr;
    if(p->m_downHoldTarget) {
        best=w.creatureByID(p->m_downHoldTarget);
        if(!candidate(best) || best->m_downSerial!=p->m_downHoldSerial) {
            standUp();g.m_livingInteractionHint.clear();return false;
        }
    } else {
        Creature *aimed=w.creatureByID(g.m_interactionCreatureId);
        if(candidate(aimed))best=aimed;
        else {
            float distance=ReviveReach;
            for(const auto &entry:w.m_creatures) {
                auto *ally=entry.second;
                if(!candidate(ally))continue;
                const float reach=gap(*p,*ally);
                if(reach<distance || (reach==distance && (!best || ally->m_id<best->m_id))) {
                    best=ally;distance=reach;
                }
            }
        }
    }
    if(!best){p->m_downHoldMs=0;return false;}
    const std::wstring name=nameOf(*best);
    auto *other=w.creatureByID(best->m_downReviver);
    if(other && other!=p && other->m_entityData.hostilityType==HostilityPlayer &&
       reviving(w,*other)==best->m_id && handsFree(*other) && withinReach(w,*other,*best,ReviveReach+.8f)) {
        if(p->m_downHoldTarget)standUp();
        const auto helper=nameOf(*other);g.m_livingInteractionHint.clear();
        aidStatus=(helper.empty()?std::wstring(L"A traveler"):helper)+
            (name.empty()?L" is giving aid":L" is helping "+name);
        return true;
    }
    const bool free=handsFree(*p);
    if((p->m_downHoldTarget || (pressed && !moving)) && free) {
        p->m_downHoldTarget=best->m_id;p->m_downHoldSerial=best->m_downSerial;
        stillThisFrame=true;stillPatient=best->m_id;
        const Dir to(best->m_entityData.position-e.position);
        if(to[0]*to[0]+to[1]*to[1]>.01f)e.rotation[2]=std::atan2(-to[0],to[1])*57.29578f;
        p->m_downHoldMs-=ms;
        if(p->m_downHoldMs<=0){ask(g,ReviveHold,best->m_id);p->m_downHoldMs=200;}
        aidStatus=name.empty()?std::wstring(L"Giving aid"):L"Helping "+name;
        g.m_livingInteractionHint=controls::interactionPrompt("interact",L"Revive",true);
    } else {
        p->m_downHoldMs=0;
        g.m_livingInteractionHint=free?controls::interactionPrompt("interact",L"Revive",true):std::wstring{};
    }
    return true;
}

bool holdsStill(GameController &g) {
    if(!stillThisFrame || !g.m_player || g.m_player->m_downHoldTarget!=stillPatient)return false;
    const Creature *patient=g.m_world.creatureByID(stillPatient);
    return patient && patient->m_downState==Down;
}

bool blocksRespawn(GameController &g) {
    return g.m_player && g.m_player->m_entityData.hp<=0.f && isDowned(*g.m_player);
}

void draw(GameController &g,Creature &c,const plasma::Matrix<float> &view) {
    if(c.m_downState!=Down || !g.m_cubeSprite || !g.m_shader)return;
    const auto &e=c.m_entityData;
    // A ring of small cubes over the body, turned to the camera, filling clockwise from the top.
    const float lift=(std::max)(e.appearance.size[1],e.appearance.size[0])*.5f+1.15f;
    const Pos center=c.m_drawnPosition+Pos(Dir(0,0,lift));
    Dir look(center-g.m_cameraPosition);
    if(look.squaredLength()<.0001f)return;
    look.normalize();
    Dir right=look.cross(Dir(0,0,1));
    if(right.squaredLength()<.0001f)right=Dir(1,0,0);
    right.normalize();
    Dir up=right.cross(look);
    up.normalize();
    // Clockwise as the viewer sees it, whatever the handedness of the drawing.
    {
        const Pos origin(g.m_drawOriginX,g.m_drawOriginY,Fixed(0));
        Dir a=g.m_viewMatrix*Dir(center+origin),b=g.m_viewMatrix*Dir(center+Pos(right)+origin);
        if(a[2]>0.f && b[2]>0.f) {
            g.m_projectionMatrix.transform(a);g.m_projectionMatrix.transform(b);
            if(b[0]<a[0])right=right*-1.f;
        }
    }
    const float radius=(std::max)(.55f,e.appearance.size[0]*.42f);
    const int now=g.m_world.getClock();
    const float fill=std::clamp(c.m_downShown,0.f,1.f);
    const bool late=c.m_downBleedMs<10000;
    const float beat=.5f+.5f*std::cos(float(now%900)*(6.2831853f/900.f));
    constexpr int Count=24;
    auto *sprite=g.m_cubeSprite;
    for(int i=0;i<Count;++i) {
        const float a=(float(i)+.5f)/Count*6.2831853f;
        const Dir offset=right*(std::sin(a)*radius)+up*(std::cos(a)*radius);
        const float start=float(i)/Count,end=float(i+1)/Count;
        const float lit=std::clamp((fill-start)/(end-start),0.f,1.f);
        const bool leading=fill>start && fill<end;
        plasma::Vector<4,float> track=late?plasma::Vector<4,float>(.42f+.3f*beat,.08f,.06f,.85f):
                                            plasma::Vector<4,float>(.16f,.13f,.10f,.8f);
        const plasma::Vector<4,float> gold(1.f-.45f*fill,.78f+.22f*fill,.30f+.15f*fill,1.f);
        plasma::Vector<4,float> color=track*(1.f-lit)+gold*lit;
        float size=.055f+.03f*lit;
        if(leading){color=plasma::Vector<4,float>(1.f,.96f,.80f,1.f);size=.095f+.02f*beat;}
        g.m_shader->setMaterialColor(color);
        // Each cube tumbles about the ring as it turns; the filled ones spin faster.
        const float spin=float(now%3600)*(lit>0.f?.3f:.1f)+i*15.f;
        plasma::Matrix<float> model;
        model.identity();
        model.translate(Dir(center+Pos(offset)));
        model.translate(float(g.m_drawOriginX),float(g.m_drawOriginY),0.f);
        model.rotateZ(spin);
        model.rotateX(spin*.6f);
        model.scale(size,size,size);
        model.translate(float(sprite->sizeX())*-.5f,float(sprite->sizeY())*-.5f,float(sprite->sizeZ())*-.5f);
        g.m_shader->setMatrices(model,view,g.m_projectionMatrix);
        sprite->draw();
    }
}
#endif
} }
