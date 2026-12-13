#include "cube/ClaimedDrop.h"
#include "cube/ReachableDrops.h"
#include "cube/SpiritFolio.h"
#include "cube/WollayJourney.h"
#include "cube/CliffHook.h"
#include "Nova.h"
#include "cube/TravelCamp.h"
#include "cube/LivingLegacy.h"
#include "cube/Lifeways.h"
#include "cube/WollayCaves.h"
#include "cube/WollayLandGeneration.h"
#include "cube/WollayHeights.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include "cube/TravelerIdentity.h"
#include "cube/CelestialFarewell.h"
#include "cube/FoeTelegraph.h" // 2.2.39 (AirArts.inl): tell::impact for a glider dive's landing
#include "cube/WeaponSpirits.h" // 2.2.39: kindred weapons (WeaponSpirits.inl, at the end of this file)
#include "cube/FoeTelegraph.h"  // 2.2.39: tell::impact, the charged arts' landing sized to their power
#include "cube/StarVault.h"     // 2.2.39: a star vault's chamber (a kindred weapon found on its open night)
#include "cube/CombatCombos.h"  // 2.2.40: a chain's finisher (CoopConcord.inl)
#include "cube/CoopConcord.h"   // 2.2.40: co-op concords (CoopConcord.inl)
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>

namespace cube { namespace journey {
namespace {
using Point=plasma::Vector<3,Fixed>;
using Tint=plasma::Vector<4,float>;
bool onGround(const Creature &c) { return (c.m_entityData.flags & (1u<<CreatureFlagOnGround))!=0; }
bool player(const Creature &c) { return c.m_entityData.hostilityType==HostilityPlayer && c.m_entityData.hp>0; }
bool change(Item &item,const Cue &cue) {
    if(item.category!=ItemCategoryWeapon || item.flags!=cue.before || fingerprint(item)!=cue.gear) return false;
    item.flags=static_cast<unsigned char>(cue.after); return true;
}
void observeJourney(World &world, Creature &actor, int art, int pose, const char *event, float previousHP,
                    long long partner, const Creature *victim=nullptr, float startingVictimHP=0.f)
{
    static const wchar_t *file = _wgetenv(L"NOVA_FIELD_SURVEY");
    if (!file || !*file || art <= None || art > LastArt) return;
    static std::mutex guard;
    const std::lock_guard<std::mutex> lock(guard);
    static std::ofstream log(std::filesystem::path(std::wstring(file)+L".journey.tsv"), std::ios::app);
    if (!log) return;
    if (log.tellp()==std::streampos(0))
        log << "tick_ms\tsim_ms\tseed\trole\tevent\tactor\tart\tpose_ms\tlocal_owner\tx\ty\tz"
               "\thp_before\thp_after\tpartner\tvictim\tvictim_hp_before\tvictim_hp_after\n";
    const auto &e=actor.m_entityData;
    log << GetTickCount64() << '\t' << world.getClock() << '\t' << world.getSeed() << '\t'
        << (world.m_client?"peer":"authority") << '\t' << event << '\t' << actor.m_id << '\t' << art
        << '\t' << pose << '\t' << (world.m_localPlayer==&actor) << '\t'
        << std::fixed << (e.position[0].raw/65536.0) << '\t' << (e.position[1].raw/65536.0) << '\t' << (e.position[2].raw/65536.0)
        << '\t' << previousHP << '\t' << e.hp << '\t' << partner << '\t'
        << (victim?victim->m_id:0) << '\t' << startingVictimHP << '\t' << (victim?victim->m_entityData.hp:0.f)
        << '\n' << std::flush;
}
#include "SpiritWitness.inl"
void emit(World &w,Creature &c,Art art,int pose,const Vec &push,ServerUpdates &out,unsigned flags=256,bool companyReply=false) {
    Cue cue{};
    cue.actor=c.m_id; cue.worldSeed=w.getSeed(); cue.art=art; cue.time=pose; cue.impulse=push;
    if(art==Finisher || art==FollowUp || art==Fusion)cue.before=companyReply?1:0;
    if(art==AirCombo && flags>=256)cue.before=unsigned(std::clamp(c.m_journey.combo,1,3));
    if(art==BladeTornado && flags>=256)cue.before=unsigned(c.m_journey.twinYaw*1000.f);
    if(art==Windup && onGround(c) && !c.m_journey.shift && !c.m_journey.control) {
        const auto &e=c.m_entityData;
        cue.before=equippedArt(e.classType,e.equipment.weaponRight,e.equipment.weaponLeft);
    }
    if(flags<256) {
        auto &blade=c.m_entityData.equipment.weaponRight;
        cue.gear=fingerprint(blade); cue.before=blade.flags; cue.after=flags;
    }
    if (flags<256 && !(cue.before&Awake) && (cue.after&Awake)) {
        spiritVoice(w,c,cue.gear,out);
        c.m_journey.whisperCooldown=6000;
    }
    receiveWorldCue(w,c,cue,true);
    out.journeyCues.push_back(cue);
}
void line(ServerUpdates &out,const Point &start,Vec length,Tint tint,float width) {
    ServerUpdates::ParticlePacket p;
    p.type=ParticleFishingLine; p.position=start; p.acceleration=length; p.size=width;
    p.count=1; p.spread=0; p.color=tint; out.particles.push_back(p);
}
void noise(ServerUpdates &out,const Point &pos,int sound,float pitch) {
    ServerUpdates::SoundPacket s; s.position=pos; s.sound=sound; s.volume=.32f; s.pitch=pitch; out.sounds.push_back(s);
}
void chips(ServerUpdates &out,const Point &pos,const Vec &velocity,const Tint &color,float size,int count,int type) {
    ServerUpdates::ParticlePacket p;
    p.type=type; p.position=pos; p.acceleration=velocity; p.color=color;
    p.size=size; p.count=count; p.spread=.38f; out.particles.push_back(p);
}
void groundBurst(ServerUpdates &out,const Point &centre,float radius,int count,bool holy) {
    for(int i=0;i<count;++i) {
        const float angle=6.28318f*i/count;
        Vec direction(std::cos(angle),std::sin(angle),0);
        Point foot=centre+Point(direction*radius*.55f);
        chips(out,foot,direction*3.5f+Vec(0,0,3),Tint(.48f,.36f,.23f,1),.20f,2,ParticleLitCube);
        if(holy) chips(out,foot,direction*1.7f+Vec(0,0,1),Tint(1,.80f,.32f,1),.10f,1,ParticleGlow);
    }
}
#include "FordContact.inl"
#include "AerialContact.inl"
#include "CompanyContact.inl"
struct EruptionFoot {
    Point top;
    Tint stone;
    int material=BlockRock;
    float headroom=0;
};

bool eruptionFoot(World &w,const Point &target,EruptionFoot &foot,int reach=6) {
    const auto cell=toBlock(target);
    const int x=cell[0],y=cell[1],start=cell[2];
    auto *zone=w.zone(x/256,y/256);
    if(!zone)return false;
    for(int z=start;z>=start-reach;--z) {
        const auto &block=w.getBlock(x,y,z,zone);
        const int type=block.blockType();
        if(type==BlockAir)continue;
        if(type==BlockWater || type==BlockTree || type==BlockLeaves ||
           w.getBlock(x,y,z+1,zone).blockType()!=BlockAir)return false;
        int room=1;
        while(room<4 && w.getBlock(x,y,z+room+1,zone).blockType()==BlockAir)++room;
        foot.top={target[0],target[1],Fixed(z+1)+.025f};
        foot.headroom=float(room)-.10f;
        foot.material=type;
        if(type==BlockGrass || type==BlockGround || type==BlockWet) {
            foot.stone=Tint(.47f,.34f,.23f,1);
        } else {
            foot.stone=Tint((std::clamp)(block.color[0]/255.f,.18f,.84f),
                            (std::clamp)(block.color[1]/255.f,.16f,.83f),
                            (std::clamp)(block.color[2]/255.f,.14f,.88f),1);
        }
        return true;
    }
    return false;
}
void erupt(World &w,ServerUpdates &out,const EruptionFoot &centre,const Vec &aim) {
    Vec side(aim[1],-aim[0],0);
    if(side.squaredLength()>.001f)side.normalize();else side=Vec(1,0,0);
    const Vec forward(-side[1],side[0],0);
    // Start on the broken edge and drive two lower teeth out of the same bed.
    for(int i=0;i<3;++i) {
        EruptionFoot foot=centre;
        const float across=i==1?-1.26f:i==2?1.52f:0.f;
        const Point sample=centre.top+Point(side*across+forward*(i*.37f)+Vec(0,0,.40f));
        if(i && (!eruptionFoot(w,sample,foot) || std::abs(float(foot.top[2]-centre.top[2]))>1.08f))continue;
        const float height=(std::min)(foot.headroom,i==0?3.8f:i==1?2.45f:1.62f);
        const int kind=TurfFault+(plateType(foot.material)-SodPlate);
        Vec axis=forward+side*(across*.21f);
        axis.normalize();
        fordCue(out,kind,foot.top,axis,height,foot.stone,i*42.f);
        chips(out,foot.top,axis*(i?1.2f:2.2f)+Vec(0,0,height*1.4f),foot.stone,.15f+.035f*(2-i),i?4:8,ParticleLitCube);
        if(!i)fordCue(out,HammerFlash,foot.top,axis,.64f,Tint(1.f,.73f,.31f,1));
    }
    noise(out,centre.top,RiftingStone,.93f);
}
void flourish(ServerUpdates &out,Art art,const Point &from,const Point &impact) {
    Tint gold(.95f,.78f,.32f,.82f),steel(.68f,.85f,1,.75f),red(.96f,.31f,.13f,.85f);
    if(art==Link) {
        line(out,from,Vec(impact-from),steel,.09f);
    } else if(art==FollowUp) {
        for(int i=-2;i<=2;++i) {
            Point base=impact+Point(i*.43f,(i%2)*.27f,-.7f);
            const float height=3.4f-std::abs(i)*.72f;
            chips(out,base,Vec(i*.3f,0,height*2),Tint(.43f,.33f,.23f,1),.30f,4,ParticleLitCube);
            chips(out,base+Point(0,0,height*.68f),Vec(i*.15f,0,2.4f),gold,.10f,2,ParticleGlow);
        }
        noise(out,impact,SoundSlamGround,.82f);
    } else if(art==BladeTornado || art==Fusion) {
        for(int band=0;band<2;++band) for(int i=0;i<8;++i) {
            const float a=.7854f*i+band*3.14159f,b=a+.7854f;
            const float radius=1.04f+.12f*i;
            Vec step(std::cos(a)*radius,std::sin(a)*radius,-.6f+.21f*i);
            Vec next(std::cos(b)*(radius+.12f),std::sin(b)*(radius+.12f),step[2]+.21f);
            line(out,impact+Point(step),next-step,art==Fusion?red:steel,.10f);
        }
        noise(out,impact,SoundSwirl,art==Fusion?.70f:1.17f);
    } else {
        int count=art==BladeTornado || art==Fusion?8:5;
        float radius=art==Forbidden?4.f:art==HolyHammer?2.6f:1.25f;
        for(int i=0;i<count;++i) {
            float a=i*6.28318f/count,b=(i+1)*6.28318f/count;
            Vec v(std::cos(a)*radius,std::sin(a)*radius,(art==Fusion||art==BladeTornado)?i*.19f:0);
            Vec n(std::cos(b)*radius,std::sin(b)*radius,v[2]+.10f);
            line(out,impact+Point(v),n-v,art==Fusion||art==Forbidden?red:gold,.075f);
        }
    }
    if(art!=EarthPillar && art!=FollowUp && art!=HolyHammer && art!=GliderDive && art!=BladeTornado && art!=Fusion)
        noise(out,impact,SoundMagic02,art==Forbidden?.65f:1.12f);
}
// An arena opponent is still a player in EntityData. The arena alone knows
// whether both travelers have enlisted in opposing teams at this instant.
bool artOpponent(World &w,Creature &caster,Creature &target) {
    if (target.m_entityData.hostilityType==HostilityPlayer)
        return nova::teamRelation(w,&caster,&target)==1;
    return target.m_entityData.hostilityType==HostilityEnemy && w.isHostile(&caster,&target);
}

bool partners(World &w,Creature &first,Creature &second) {
    const int relation=nova::teamRelation(w,&first,&second);
    return relation==0 || (relation<0 && !w.isHostile(&first,&second));
}

Creature *nearest(World &w,Creature &c,const Vec &aim,float range,bool radial) {
    Creature *chosen=nullptr; float best=range*range;
    for(const auto &entry:w.m_creatures) {
        auto *e=entry.second;
        if(!e || e->m_entityData.hp<=0 || !artOpponent(w,c,*e)) continue;
        Vec off(e->sightPosition()-c.sightPosition());
        float d=off.squaredLength();
        if(d>=best) continue;
        if(!radial && d>.01f) {
            float forward=off[0]*aim[0]+off[1]*aim[1]+off[2]*aim[2];
            if(forward<0 || d-forward*forward>1.8f+.014f*d) continue;
        }
        if(!w.inRange(c.sightPosition(),e->sightPosition(),true,range)) continue;
        chosen=e; best=d;
    }
    return chosen;
}
void ward(World &w,Creature &c,ServerUpdates &out,float strength,int duration) {
    Creature::Buff b; b.type=BuffManashield; b.sourceId=c.m_id; b.strength=c.maxHP()*strength; b.timeRemaining=duration;
    if(auto *old=c.findBuff(b.type)) {
        b.strength=(std::max)(b.strength,old->strength); b.timeRemaining=(std::max)(b.timeRemaining,old->timeRemaining);
    }
    w.applyBuff(&c,b,&out);
}
#include "SpiritScars.inl"
// The host resolves every strike. A remote player applies the resulting packet
// on their own controller, so their replicated HP does not change in this tick.
bool strike(World &w,Creature &c,Creature &enemy,float damage,const Vec &push,bool magic,ServerUpdates &out,std::set<Zone*> &changed,const Point *contact=nullptr) {
    if (enemy.m_entityData.hostilityType==HostilityPlayer && enemy.m_entityData.rollTime>0) return false;
    const auto before=out.hits.size();
    const float initial=enemy.m_entityData.hp, maximum=enemy.maxHP();
    w.attackCreature(&enemy,&c,damage,c.rollCritical(),true,0,contact?*contact:enemy.sightPosition(),push,&out,&changed,magic,AbilityNone,nullptr,true);
    if (enemy.m_entityData.hp<initial+(enemy.maxHP()-maximum)) return true;
    if (enemy.m_entityData.hostilityType!=HostilityPlayer || &enemy==w.m_localPlayer ||
        out.hits.size()==before) return false;
    const auto &hit=out.hits.back();
    return hit.attackerId==c.m_id && hit.targetId==enemy.m_id && hit.hitType==HitTypeDamage && hit.damage>0;
}

bool hit(World &w,Creature &c,Creature &enemy,float power,const Vec &push,bool magic,ServerUpdates &out,std::set<Zone*> &changed,const Point *contact=nullptr) {
    return strike(w,c,enemy,(magic?c.spellPower():c.attackPower())*power,push,magic,out,changed,contact);
}
#include "CoopConcord.inl" // 2.2.40: co-op concords, the host's side (CoopConcord.h)
void pairStrike(World &w,Creature &c,Creature &target,Art art,unsigned cast,float initialHP,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &s=c.m_journey;
    s.last=art; s.victim=target.m_id; s.lastClock=w.getClock(); s.paired=false;
    observeJourney(w,c,art,0,"contact",c.m_entityData.hp,0,&target,initialHP);
    auto &history=c.m_partyStrikes;
    const unsigned now=unsigned(w.getClock());
    if(!history.record(cast,art,target.m_id,now))return;
    for(auto &entry:w.m_creatures) {
        auto *ally=entry.second;
        if(!ally || ally==&c || !player(*ally) || !partners(w,c,*ally) ||
           Vec(ally->sightPosition()-c.sightPosition()).squaredLength()>14*14) continue;
        auto &a=ally->m_journey;
        const auto result=history.match(ally->m_partyStrikes,cast,art,target.m_id,now,
             initialHP<target.maxHP()*.32f,!onGround(c) || art==GliderDive);
        if(result==None) {
            if(concordCharged(w,c,*ally,target,art,cast,now,out)) break; // 2.2.40 (CoopConcord.inl)
            continue;
        }
        a.paired=s.paired=true;
        if (result==Fusion) s.storm.start(target.sightPosition());
        else if (target.m_entityData.hp>0) hit(w,c,target,result==Finisher?3.1f:2.0f,Vec(0,0,4),false,out,changed);
        observeJourney(w,c,result,400,"paired-strike",c.m_entityData.hp,ally->m_id,&target,initialHP);
        emit(w,*ally,result,400,Vec(0,0,0),out);emit(w,c,result,400,Vec(0,0,0),out,256,true);
        companyContact(w,*ally,c,target,result,out);
        recordCompany(w,*ally,c,target,result,out);
        break;
    }
}
void burn(World &w,Creature &caster,const Firestorm &storm,int beat,ServerUpdates &out,std::set<Zone*> &changed) {
    // Three short sweeps around the joint point of impact, with space between the embers.
    for(int i=0;i<4;++i) {
        const float angle=1.5708f*i+beat*.83f;
        const float radius=.48f+float(beat-1)*.28f+.11f*i;
        float x=std::cos(angle),y=std::sin(angle);
        ServerUpdates::ParticlePacket embers;
        embers.type=ParticleFire; embers.position=storm.centre+Point(radius*x,radius*y,-.6f+.22f*(beat-1)+i*.11f);
        embers.acceleration=Vec(-y*3,x*3,3); embers.size=.14f; embers.count=2; embers.spread=.35f;
        embers.color=Tint(.95f,.47f,.10f,.8f); out.particles.push_back(embers);
    }
    int count=0;
    for (auto &entry:w.m_creatures) {
        auto *target=entry.second;
        if (!target || target->m_entityData.hp<=0 || !artOpponent(w,caster,*target) || !w.inRange(storm.centre,target->sightPosition(),true,4.25f)) continue;
        hit(w,caster,*target,.72f,Vec(0,0,1.2f),true,out,changed);
        if (++count==5) break;
    }
}
void link(World &w,Creature &c,ServerUpdates &out) {
    auto &s=c.m_journey;
    if(s.linkMs && s.partner) {
        auto *fallen=w.creatureByID(s.partner);
        if(fallen && partners(w,c,*fallen) && legacy::phase(*fallen)==legacy::Regular && fallen->m_journey.partner==c.m_id && fallen->m_entityData.hp<=0 &&
           w.inRange(c.sightPosition(),fallen->sightPosition(),true,5.f)) {
            s.partner=fallen->m_journey.partner=0; s.linkMs=fallen->m_journey.linkMs=0;
            const float before=fallen->m_entityData.hp;
            emit(w,*fallen,Revive,650,Vec(0,0,0),out);
            observeJourney(w,*fallen,Revive,650,"linked-revival",before,c.m_id);
            flourish(out,Link,c.sightPosition(),fallen->sightPosition());
            return;
        }
    }
    recallCompany(w,c,out);
    s.last=Link; s.lastClock=w.getClock(); s.victim=0; s.paired=false;
    for(auto &hit:c.m_partyStrikes.recent)hit.paired=true;
    for(auto &entry:w.m_creatures) {
        auto *a=entry.second;
        if(!a || a==&c || !player(*a) || !partners(w,c,*a) || a->m_journey.last!=Link || a->m_journey.paired ||
           unsigned(w.getClock())-unsigned(a->m_journey.lastClock)>1600 ||
           !w.inRange(c.sightPosition(),a->sightPosition(),true,9)) continue;
        s.partner=a->m_id; a->m_journey.partner=c.m_id;
        s.linkMs=a->m_journey.linkMs=16000; s.paired=a->m_journey.paired=true;
        emit(w,c,Link,520,Vec(0,0,0),out);
        emit(w,*a,Link,520,Vec(0,0,0),out);
        flourish(out,Link,c.sightPosition(),a->sightPosition());
        break;
    }
}
void gear(Zone &z,int x,int y,int h,int id) {
    Zone::ZoneItem it; it.item.category=ItemCategorySpecial; it.item.id=static_cast<unsigned char>(id); it.item.level=1;
    it.flags=1<<ZoneItemFlagGeneratedMaterial; it.rotation=22.f; it.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h)+.3f};
    z.m_items.push_back(it);
}

// ---- 2.2.39 charge attacks ------------------------------------------------------------------------
// The colour a charge gathers in: a kindred weapon's own spirit once it stirs, otherwise the art's.
Tint artTone(const Creature &c,int art) {
    const auto &wear=c.m_entityData.equipment;
    if(const Item *k=art==SpiritArt?spirits::answering(wear):spirits::wielded(wear); k && spirits::stage(*k)>=1) {
        const auto &sp=spirits::spirit(spirits::identity(*k));
        return Tint(sp.r,sp.g,sp.b,.9f);
    }
    switch(art) {
    case SwordBeam: case AwakenedWave: return Tint(.62f,.86f,1.f,.9f);
    case ThrownSpear: return Tint(.86f,.93f,.80f,.9f);
    case EarthPillar: return Tint(.90f,.70f,.40f,.9f);
    case BladeTornado: return Tint(.82f,.91f,1.f,.9f);
    case HolyHammer: return Tint(1.f,.80f,.36f,.9f);
    case CometShot: return Tint(1.f,.86f,.56f,.9f);
    case GreatOrb: return Tint(.68f,.60f,1.f,.9f);
    default: return Tint(.90f,.90f,.92f,.9f);
    }
}
// x attack power (spell power for the magic ones) at charge share t (0 at MinCharge, 1 at FullCharge).
// A full charge takes about 2.7 s from press to recovery and half a stamina bar, so on one foe it is worth
// less than steady swinging; its worth is reach, the crowd it meets and the moment it was saved for.
float chargedPower(int art,float t) {
    switch(art) {
    case SwordBeam: return 1.6f+1.8f*t;
    case ThrownSpear: return 2.0f+2.2f*t;
    case EarthPillar: return 1.6f+1.6f*t;
    case HolyHammer: return 1.8f+1.8f*t;
    case CometShot: return 1.8f+2.0f*t;
    case GreatOrb: return 2.0f+1.8f*t;
    case AwakenedWave: return 2.65f;
    case SpiritArt: return 3.2f;
    default: return 1.05f+.9f*t;
    }
}
// The commit: from the release to the moment the art leaves the weapon. A stun or a hard blow inside it
// breaks the art (its cost is already spent).
int commitTime(int art) {
    switch(art) {
    case SwordBeam: case AwakenedWave: return 160;
    case ThrownSpear: return 180;
    case EarthPillar: return 200;
    case BladeTornado: return 100;
    case HolyHammer: return 120;
    case CometShot: return 170;
    case GreatOrb: return 220;
    case SpiritArt: return 260;
    default: return 0;
    }
}
bool signable(const Creature &c) {
    return spirits::answering(c.m_entityData.equipment) && !c.m_journey.signatureRest;
}
// Where a charged art lands: tell::impact's rings, debris, thud and (heavy) camera shake, sized by the blow.
void landing(ServerUpdates &out,const Point &at,float radius,float power) {
    tell::impact(&out,at,radius,std::clamp(tell::impactWeight(power*.62f,radius),.12f,.95f));
}
void pay(World &w,Creature &c,const Cost &cost,ServerUpdates &out) {
    if(cost.stamina<=0.f && cost.mana<=0.f)return;
    Cue cue{};
    cue.actor=c.m_id; cue.worldSeed=w.getSeed(); cue.art=ArtCostCue;
    cue.time=int(cost.stamina*1000.f+.5f); cue.before=unsigned(cost.mana*1000.f+.5f);
    receiveWorldCue(w,c,cue,true);
    out.journeyCues.push_back(cue);
}
// The build-up, every 110 ms of a held charge: motes drawn in toward the weapon from a ring that tightens
// as the charge fills, and past MinCharge the ground's own grit stirring round the feet.
void gather(World &w,Creature &c,ServerUpdates &out) {
    auto &s=c.m_journey;
    const auto &e=c.m_entityData;
    const int art=equippedArt(e.classType,e.equipment.weaponRight,e.equipment.weaponLeft);
    const Tint tone=artTone(c,art);
    const float t=chargeShare(s.held);
    const Point chest=c.sightPosition()-Point(0,0,.35f);
    const int motes=s.held<MinCharge?1:2;
    for(int i=0;i<motes;++i) {
        const float angle=float(s.chargeBeat)*2.39996f+float(i)*3.14159f;
        const float radius=1.9f-.6f*t;
        const Vec off(std::cos(angle)*radius,std::sin(angle)*radius,-.35f+.18f*float((s.chargeBeat+i)%5));
        chips(out,chest+Point(off),-off*1.7f+Vec(0,0,.35f),tone,.065f+.05f*t,1,ParticleGlow);
    }
    if(s.held>=MinCharge && s.chargeBeat%3==0 && onGround(c)) {
        FordSurface ground;
        if(fordSurface(w,e.position+Point(0,0,.3f),1.5f,ground) && ground.material!=BlockWater) {
            for(int i=0;i<3;++i) {
                const float a=float(s.chargeBeat)*.9f+float(i)*2.0944f;
                const Vec out2(std::cos(a),std::sin(a),0);
                chips(out,ground.position+Point(out2*(.7f+.6f*t)),out2*(1.f+1.4f*t)+Vec(0,0,.5f+.6f*t),
                      ground.tint,.07f+.03f*t,1,ParticleLitCube);
            }
        }
    }
    ++s.chargeBeat;
}
// The charge's thresholds, each heard and seen once: ready (MinCharge), full (FullCharge) and, for a
// stage-3 spirit, its answer (SignatureCharge). Soft glows, never a white flash.
void chargeMark(World &w,Creature &c,int step,ServerUpdates &out) {
    const auto &e=c.m_entityData;
    const int art=step>=3?SpiritArt:equippedArt(e.classType,e.equipment.weaponRight,e.equipment.weaponLeft);
    const Tint tone=artTone(c,art);
    const Point feet=e.position+Point(0,0,.15f);
    if(step==1) {
        noise(out,c.sightPosition(),SoundCharge2,.82f);
    } else if(step==2) {
        for(int i=0;i<10;++i) {
            const float a=float(i)*.62832f;
            chips(out,feet+Point(std::cos(a)*1.25f,std::sin(a)*1.25f,0),Vec(std::cos(a)*.8f,std::sin(a)*.8f,1.1f),
                  tone,.09f,1,ParticleGlow);
        }
        noise(out,c.sightPosition(),SoundMagic0256,1.24f);
    } else {
        for(int i=0;i<6;++i)
            chips(out,feet+Point(0,0,.4f*float(i)),Vec(0,0,1.6f),tone,.11f,2,ParticleGlow);
        ServerUpdates::SoundPacket words;words.position=c.sightPosition();
        const Item *k=spirits::answering(e.equipment);
        words.sound=k && spirits::spirit(spirits::identity(*k)).shape==spirits::Wave?DawnWhisper:NightWhisper;
        words.volume=.5f;out.sounds.push_back(words);
    }
}
// A charge or a commit broken (a stun, a hard blow, a roll) or spilled (held too long): the gathered light
// lets go in a small grey puff.
void breakCharge(World &w,Creature &c,ServerUpdates &out) {
    auto &s=c.m_journey;
    s.charging=false; s.commitMs=0; s.commitArt=None; s.chargeStep=0;
    emit(w,c,None,0,Vec(0,0,0),out);
    chips(out,c.sightPosition()-Point(0,0,.3f),Vec(0,0,.7f),Tint(.66f,.66f,.70f,.55f),.07f,4,ParticleGlow);
    noise(out,c.sightPosition(),SoundSwingSlow2,.72f);
}
// The great orb's (and the end of a comet's) burst: every foe within `radius` of `at` but the one struck.
void burstAt(World &w,Creature &c,const Point &at,float radius,float power,long long spared,bool magic,
             const Tint &tone,ServerUpdates &out,std::set<Zone*> &changed) {
    int count=0;
    for(auto &entry:w.m_creatures) {
        auto *other=entry.second;
        if(!other || other->m_id==spared || other->m_entityData.hp<=0 || !artOpponent(w,c,*other) ||
           !w.inRange(at,other->sightPosition(),true,radius)) continue;
        Vec shove(other->sightPosition()-at); shove[2]=0;
        if(shove.squaredLength()>.01f)shove.normalize();
        hit(w,c,*other,power,shove*5.f+Vec(0,0,3.5f),magic,out,changed);
        if(++count>=6)break;
    }
    for(int i=0;i<12;++i) {
        const float a=float(i)*.5236f;
        const Vec ray(std::cos(a),std::sin(a),.25f*float(i%3));
        chips(out,at+Point(ray*(.4f*radius)),ray*(2.f+.5f*radius),tone,.10f+.012f*radius,1,ParticleGlow);
    }
    landing(out,at,radius,power*1.4f);
}
struct WaveTouch {float distance=0;long long id=0;};
struct WaveTargets {
    WaveTouch hits[6]{};int count=0;
    void add(float distance,long long id,int maximum) {
        int i=0;while(i<count && (hits[i].distance<distance || (hits[i].distance==distance && hits[i].id<id)))++i;
        if(i>=maximum)return;
        if(count<maximum)++count;
        for(int j=count-1;j>i;--j)hits[j]=hits[j-1];
        hits[i]={distance,id};
    }
};
// ---- 2.2.39 the spirits' signatures (stage 3) ----------------------------------------------------------
// Ring: the ground round the bearer answers in two rings of thrown plates and the spirit's light, and every
// foe within 6.5 blocks is struck and thrown out.
bool ringPath(World &w,const FordSurface &origin,const Point &target,FordSurface &ground) {
    Vec delta(target-origin.position);delta[2]=0;
    const int steps=(std::max)(1,int(std::ceil(delta.length()/.35f)));
    ground=origin;
    for(int i=1;i<=steps;++i) {
        Point sample=origin.position+Point(delta*(float(i)/float(steps)));
        sample[2]=ground.position[2];FordSurface next;
        if(!fordSurface(w,sample,1.2f,next) || std::abs(float(next.position[2]-ground.position[2]))>1.01f)return false;
        auto from=ground.position+Point(0,0,.35f),to=next.position+Point(0,0,.35f);
        auto top=from,across=to;top[2]=across[2]=(std::max)(from[2],to[2]);
        if(!w.interactionLine(from,top,1.1f) || !w.interactionLine(top,across,.5f) || !w.interactionLine(across,to,1.1f))return false;
        ground=next;
    }
    return true;
}
void spiritRing(World &w,Creature &c,int id,ServerUpdates &out,std::set<Zone*> &changed) {
    const auto &sp=spirits::spirit(id);
    const Tint tone(sp.r,sp.g,sp.b,.92f);
    const auto sole=c.m_entityData.position-Point(0,0,c.m_entityData.appearance.size[2]*.5f);
    FordSurface origin;
    if(!fordSurface(w,sole,1.3f,origin) || std::abs(float(origin.position[2]-sole[2]))>1.15f ||
       !w.interactionLine(c.sightPosition(),origin.position+Point(0,0,.3f),4.f+c.m_entityData.appearance.size[2]))return;
    const Point feet=origin.position;
    constexpr float Reach=6.5f;
    for(int band=0;band<2;++band) for(int i=0;i<10;++i) {
        const float a=float(i)*.62832f+float(band)*.31416f, r=2.2f+2.6f*float(band);
        const Vec radial(std::cos(a),std::sin(a),0);
        FordSurface ground;
        if(!ringPath(w,origin,feet+Point(radial*r),ground))continue;
        if(ground.material==BlockWater)fordCue(out,WaterWing,ground.position,radial,1.f,Tint(.6f,.84f,1.f,1),float(band)*90.f);
        else fordCue(out,plateType(ground.material),ground.position,Vec(radial[0],radial[1],1.f),.95f,ground.tint,
                     float(band)*90.f+float(i)*5.f);
        chips(out,ground.position+Point(0,0,.3f),Vec(0,0,2.2f)+radial*.6f,tone,.12f,1,ParticleGlow);
    }
    WaveTargets touched;
    for(const auto &entry:w.m_creatures) {
        auto *foe=entry.second;
        if(!foe || foe->m_entityData.hp<=0 || !artOpponent(w,c,*foe))continue;
        const Point footing=foe->m_entityData.position-Point(0,0,foe->m_entityData.appearance.size[2]*.5f);
        const float square=Vec(footing-feet).squaredLength();FordSurface ground;
        if(square>Reach*Reach || !ringPath(w,origin,footing,ground) || std::abs(float(footing[2]-ground.position[2]))>1.15f ||
           !w.interactionLine(ground.position+Point(0,0,.25f),foe->sightPosition(),3.f+foe->m_entityData.appearance.size[2]))continue;
        touched.add(square,foe->m_id,6);
    }
    for(int i=0;i<touched.count;++i) {
        auto *foe=w.creatureByID(touched.hits[i].id);if(!foe || foe->m_entityData.hp<=0)continue;
        Vec shove(foe->m_entityData.position-feet); shove[2]=0;
        if(shove.squaredLength()>.01f)shove.normalize();
        const float hp=foe->m_entityData.hp;
        if(hit(w,c,*foe,chargedPower(SpiritArt,1.f),shove*7.f+Vec(0,0,5.f),true,out,changed))
            pairStrike(w,c,*foe,SpiritArt,c.m_partyStrikes.serial,hp,out,changed);
    }
    landing(out,feet,Reach,4.f);
    noise(out,feet,RiftingStone,.78f);
}
// Rain: five strikes fall about the place the bearer aimed at, a quarter second apart.
bool rainFloor(World &w,const Point &from,const Point &sampleAt,int above,int below,FordSurface &floor) {
    const int x=int(sampleAt[0]),y=int(sampleAt[1]),z=int(sampleAt[2]);Zone *zone=w.zone(x/256,y/256);
    if(!zone || x<0 || y<0)return false;
    for(int h=z+above;h>=z-below;--h) {
        const auto &b=w.getBlock(x,y,h,zone);const int mat=b.blockType();
        if((mat!=BlockWater && !b.isSolid()) || mat==BlockTree || mat==BlockLeaves ||
           w.getBlock(x,y,h+1,zone).blockType()!=BlockAir)continue;
        Point spot(sampleAt[0],sampleAt[1],Fixed(h+1)+.025f);
        if(!w.interactionLine(from,spot+Point(0,0,.16f),20.f))continue;
        floor.position=spot;floor.material=mat;
        floor.tint=Tint(std::clamp(b.color[0]/255.f,.12f,1.f),std::clamp(b.color[1]/255.f,.12f,1.f),
                        std::clamp(b.color[2]/255.f,.12f,1.f),1.f);return true;
    }
    return false;
}
bool aimRain(World &w,const Point &from,const Vec &aim,Point &centre) {
    const float ray=w.interactionRay(from,aim,14.f);
    if(ray<.5f)return false;
    const float end=(std::max)(0.f,ray-.2f);
    for(float d=end;d>=.25f;d-=.5f) {
        FordSurface target;
        if(rainFloor(w,from,from+Point(aim*d),0,6,target)){centre=target.position;return true;}
    }
    return false;
}
void spiritRainBeat(World &w,Creature &c,int beat,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &rain=c.m_journey.rain;
    const auto &sp=spirits::spirit(rain.spirit);
    const Tint tone(sp.r,sp.g,sp.b,.92f);
    Vec side(rain.aim[1],-rain.aim[0],0);
    if(side.squaredLength()>.01f)side.normalize();else side=Vec(1,0,0);
    const Vec ahead(-side[1],side[0],0);
    constexpr float across[5]={0.f,-2.2f,2.f,-1.1f,1.3f}, along[5]={0.f,1.6f,1.2f,-1.8f,-1.5f};
    const int n=std::clamp(beat,0,4);
    Point spot=rain.centre+Point(side*across[n]+ahead*along[n]);
    FordSurface ground{};
    if(!rainFloor(w,rain.castFrom,spot,1,3,ground))return;
    spot=ground.position;
    const auto bottom=spot+Point(0,0,.12f);
    const float height=(std::min)(11.f,w.interactionRay(bottom,Vec(0,0,1),11.f)-.08f);
    if(height<.35f)return;
    line(out,bottom+Point(0,0,height),Vec(0,0,-height),tone,.10f);
    chips(out,spot+Point(0,0,.2f),Vec(0,0,3.f),tone,.12f,3,ParticleGlow);
    if(ground.material!=BlockWater)chips(out,spot,Vec(0,0,3.4f),ground.tint,.13f,4,ParticleLitCube);
    else fordCue(out,WaterWing,spot,side,.8f,tone);
    int count=0;
    for(auto &entry:w.m_creatures) {
        auto *foe=entry.second;
        if(!foe || foe->m_entityData.hp<=0 || !artOpponent(w,c,*foe) || !w.interactionLine(bottom,foe->sightPosition(),2.6f)) continue;
        hit(w,c,*foe,rain.power,Vec(0,0,3.f),true,out,changed);
        if(++count>=4)break;
    }
    landing(out,spot,2.4f,2.2f);
    noise(out,spot,SoundSlamGround,1.1f);
}
void waveCrest(World &w,ServerUpdates &out,const Point &centre,const Vec &direction,Art art,bool night,float length,const Tint *spiritTone=nullptr) {
    const Tint face=spiritTone?*spiritTone:art==AwakenedWave ? (night?Tint(.82f,.68f,1.f,1.f):Tint(1.f,.81f,.51f,1.f)) : Tint(1.f,1.f,1.f,1.f);
    if(length>.02f)fordCue(out,BladeFront,centre,direction,length,face);
    FordSurface skim;
    if(fordSurface(w,centre,1.8f,skim) && float(centre[2]-skim.position[2])<=1.65f) {
        if(skim.material==BlockWater)fordCue(out,WaterWing,skim.position,direction,.70f,Tint(.62f,.86f,1.f,1));
        else chips(out,skim.position,-direction*.7f+Vec(0,0,1.5f),skim.tint,.11f,3,ParticleLitCube);
    }
    Vec side(direction[1],-direction[0],0);
    if(side.squaredLength()<.01f) side=Vec(1,0,0);
    else side.normalize();
    // The leading edge bows forward. A shifted weapon leaves two crossing wakes.
    const bool awakened=art==AwakenedWave;
    for(int band=0;band<(awakened?2:1);++band) {
        const Tint color=spiritTone?(band?*spiritTone:Tint(.25f+.75f*(*spiritTone)[0],.25f+.75f*(*spiritTone)[1],.25f+.75f*(*spiritTone)[2],.96f)):
            band?(night?Tint(.72f,.61f,.95f,.94f):Tint(1,.68f,.29f,.94f)):Tint(.52f,.84f,1,.96f);
        const float rise=band?-.58f:.58f;
        for(int i=-2;i<=2;++i) {
            const float across=i*.48f;
            Point tip=centre+Point(side*across+Vec(0,0,rise*across)-direction*(across*across*.6f));
            chips(out,tip,direction*(-1.6f),color,i==0?.19f:.13f,1,ParticleGlow);
        }
    }
}
// 2.2.39: the comet's head (a hot point with a long tail of sparks) and the great orb (a ball of the
// mage's light, turning as it rolls on), drawn at each crest of their flight.
void cometCrest(ServerUpdates &out,const Point &spot,const Vec &direction,const Tint &tone,float size) {
    line(out,spot,-direction*(2.2f+1.6f*size),Tint(tone[0],tone[1],tone[2],.75f),.05f+.04f*size);
    chips(out,spot,direction*1.5f,tone,.10f+.06f*size,2,ParticleGlow);
    chips(out,spot-Point(direction*.8f),-direction*1.2f+Vec(0,0,.4f),Tint(1.f,.62f,.28f,.85f),.06f,1,ParticleFire);
}
void orbCrest(ServerUpdates &out,const Point &spot,const Vec &direction,const Tint &tone,float size,float turn) {
    for(int i=0;i<6;++i) {
        const float a=turn+float(i)*1.0472f;
        const Vec ring(std::cos(a)*size,std::sin(a)*size,std::sin(a*1.7f)*size*.6f);
        chips(out,spot+Point(ring),-ring*.9f+direction*.6f,tone,.11f+.04f*size,1,ParticleGlow);
    }
    chips(out,spot,direction*.4f,Tint(tone[0]*.6f+.4f,tone[1]*.6f+.4f,tone[2]*.6f+.4f,.9f),.18f+.08f*size,1,ParticleGlow);
}
WaveTargets waveTargets(World &w,Creature &c,const State::MovingWave &wave,const Point &from,float clear,int remaining) {
    WaveTargets result;
    for(const auto &entry:w.m_creatures) {
        auto *foe=entry.second;
        if(!foe || foe->m_entityData.hp<=0 || !artOpponent(w,c,*foe) ||
           std::find(wave.struck,wave.struck+wave.count,foe->m_id)!=wave.struck+wave.count)continue;
        const auto target=foe->sightPosition();const Vec delta(target-from);
        const float radius=wave.radius+.45f*foe->m_entityData.appearance.size[0];
        const float along=delta[0]*wave.direction[0]+delta[1]*wave.direction[1]+delta[2]*wave.direction[2];
        if(along < -radius || along>clear+radius)continue;
        const float side=(delta-wave.direction*along).squaredLength();
        if(side>radius*radius)continue;
        const float half=std::sqrt((std::max)(0.f,radius*radius-side));
        const float contact=(std::max)(0.f,along-half);
        if(along+half<0 || contact>clear || !w.interactionLine(from,target,clear+radius+.1f))continue;
        result.add(contact,foe->m_id,remaining);
    }
    return result;
}
void advanceWave(World &w,Creature &c,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &wave=c.m_journey.wave;
    if(wave.art==None) return;
    const float step=(std::min)(wave.reach-wave.distance,ms*wave.speed*.001f);
    if(step<=0) { wave.art=None; return; }
    const Point from=wave.origin+Point(wave.direction*wave.distance);
    const float clear=w.interactionRay(from,wave.direction,step);
    const float end=wave.distance+clear;
    const bool comet=wave.art==CometShot, orb=wave.art==GreatOrb, signature=wave.art==SpiritArt;
    const int cap=comet?6:5;
    if(wave.count<0 || wave.count>=cap){wave.art=None;return;}
    const auto targets=waveTargets(w,c,wave,from,clear,cap-wave.count);
    float lightEnd=end;
    if(targets.count && (orb || (wave.art==AwakenedWave && !nightSpirit(wave.weapon) && !wave.count)))
        lightEnd=wave.distance+targets.hits[0].distance;
    else if(wave.count+targets.count==cap)lightEnd=wave.distance+targets.hits[targets.count-1].distance;
    const float t=chargeShare(wave.charge);
    const Tint tone=signature?Tint(spirits::spirit(wave.spirit).r,spirits::spirit(wave.spirit).g,spirits::spirit(wave.spirit).b,.92f):
                    artTone(c,wave.art);
    const float spacing=comet?1.6f:orb?1.1f:signature?2.6f:3.2f;
    while(wave.nextCrest<=lightEnd) {
        const auto spot=wave.origin+Point(wave.direction*wave.nextCrest);
        if(comet)cometCrest(out,spot,wave.direction,tone,t);
        else if(orb)orbCrest(out,spot,wave.direction,tone,.45f+.35f*t,wave.nextCrest*.9f);
        else {
            const float limit=clear<step || lightEnd<end?lightEnd:wave.reach;
            const float length=(std::min)(3.2f,limit-wave.nextCrest);
            waveCrest(w,out,spot,wave.direction,signature?AwakenedWave:wave.art,signature?wave.spirit%2==1:nightSpirit(wave.weapon),
                      w.interactionRay(spot,wave.direction,length),signature?&tone:nullptr);
            if(signature || t>.5f)chips(out,spot,wave.direction*1.2f+Vec(0,0,.5f),tone,.10f+.05f*t,signature?3:1,ParticleGlow);
        }
        wave.nextCrest+=spacing;
    }
    for(int i=0;i<targets.count;++i) {
        Creature *foe=w.creatureByID(targets.hits[i].id);
        if(!foe || foe->m_entityData.hp<=0 || !artOpponent(w,c,*foe))continue;
        wave.struck[wave.count++]=foe->m_id;
        const float hp=foe->m_entityData.hp;
        if(orb) {
            // The great orb bursts where its front first touches the foe.
            const Point at=from+Point(wave.direction*targets.hits[i].distance);
            hit(w,c,*foe,wave.power,wave.direction*5.f+Vec(0,0,3.f),true,out,changed);
            pairStrike(w,c,*foe,GreatOrb,c.m_partyStrikes.wave,hp,out,changed);
            burstAt(w,c,at,3.5f+2.f*t,wave.power*.8f,foe->m_id,true,tone,out,changed);
            noise(out,at,SoundExplosion,1.15f-.2f*t);
            wave.art=None; return;
        }
        if(hit(w,c,*foe,wave.power,wave.direction*(comet?6.f:4.f),wave.art==AwakenedWave || signature,out,changed)) {
            if(comet || signature)landing(out,foe->sightPosition(),1.2f+.6f*t,wave.power*.6f);
            fordCue(out,BladeFlash,foe->sightPosition(),wave.direction,.57f,Tint(.63f,.91f,1.f,1));
            auto &weapon=c.m_entityData.equipment.weaponRight;
            if((wave.art==SwordBeam || wave.art==AwakenedWave) &&
               foe->m_entityData.hostilityType==HostilityEnemy && wave.count==1 && wave.charge>=720 && fingerprint(weapon)==wave.weapon && weapon.category==ItemCategoryWeapon &&
               weapon.rarity>=ItemRarityBlue && !(weapon.flags&Awake)) {
                unsigned flags=rememberBlow(w,c,weapon,*foe);
                if(weapon.flags!=flags) emit(w,c,wave.art,140,Vec(0,0,0),out,flags);
            }
            pairStrike(w,c,*foe,wave.art,c.m_partyStrikes.wave,hp,out,changed);
            if(wave.count==1 && wave.art==AwakenedWave && !nightSpirit(wave.weapon)) {
                // Dawncleft breaks a charge at first contact. Nightskein's narrower
                // edge keeps its strength through the rest of the enemy line.
                groundBurst(out,foe->sightPosition(),1.7f,6,true);
                noise(out,foe->sightPosition(),SoundShieldSwing,.85f);
                for(const auto &nearby:w.m_creatures) {
                    auto *other=nearby.second;
                    if(!other || other==foe || other->m_entityData.hp<=0 ||
                       !artOpponent(w,c,*other) ||
                       !w.inRange(foe->sightPosition(),other->sightPosition(),true,2.25f)) continue;
                    hit(w,c,*other,.55f,Vec(0,0,3),true,out,changed);
                }
                wave.art=None; return;
            }
        }
        if(wave.count>=cap) break;
    }
    wave.distance=end;
    if(wave.count>=cap || clear<step || end>=wave.reach-.01f) {
        // A great orb that met a wall or ran its course bursts where it stopped; a comet strikes sparks.
        const Point stop=wave.origin+Point(wave.direction*end);
        if(orb) {
            burstAt(w,c,stop,3.5f+2.f*t,wave.power*.8f,0,true,tone,out,changed);
            noise(out,stop,SoundExplosion,1.15f-.2f*t);
        } else if(comet && clear<step) {
            chips(out,stop,-wave.direction*2.5f+Vec(0,0,1.5f),tone,.09f,5,ParticleGlow);
            landing(out,stop,1.4f,1.f);
        }
        wave.art=None;
    }
}
#include "AirArts.inl" // 2.2.39: the hook's ledge and rest, the dive's strike and landing, one air dash a jump
void advanceDive(World &w,Creature &c,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &s=c.m_journey;
    if(s.diveTime<=0) return;
    if(c.m_entityData.stunTime>0 || c.m_entityData.actionLockTime>0) {
        s.diveTime=0;aerialCue(w,c,DiveLandingCue,0,out);return;
    }
    s.diveTime-=ms;
    if((c.m_entityData.binaryToggles.gliding && s.diveTime<2050) || s.diveTime<=0) { s.diveTime=0; aerialCue(w,c,DiveLandingCue,0,out);return; }
    const Point body=c.m_entityData.position;
    const Point previous=s.diveSample?s.divePrevious:body;
    s.divePrevious=body;s.diveSample=true;
    if(!plausibleDive(previous,body,ms)) {s.diveTime=0;aerialCue(w,c,DiveLandingCue,0,out);return;}
    if(diveContact(w,c,previous,onGround(c),out,changed))return;
    const Point sole=travelSole(c);
    FordSurface surface{};
    bool touched=false;
    if(fordSurface(w,sole,1.20f,surface)) {
        const float gap=float(sole[2]-surface.position[2]);
        touched=gap>=-.85f && gap<=.30f && (onGround(c) || surface.material==BlockWater);
    }
    if(!touched && onGround(c)) {
        // A bridge, dock or furniture sprite can support a player above the
        // terrain. Resolve its collision face without sampling a floor below it.
        const Point ray=sole+Point(0,0,.48f);
        const float distance=w.rayLength(ray,Vec(0,0,-1),.94f,false,true);
        if(distance<.94f) {
            surface.position=ray-Point(0,0,distance-.02f);
            const auto sample=toBlock(surface.position-Point(0,0,.07f));
            const auto &support=w.getBlock(sample[0],sample[1],sample[2],nullptr);
            surface.material=support.isSolid()?support.blockType():BlockSolid;
            surface.tint=support.isSolid()?Tint(support.color[0]/255.f,support.color[1]/255.f,support.color[2]/255.f,1):
                                           Tint(.54f,.50f,.43f,1);
            touched=true;
        }
    }
    if(!touched) return;
    s.diveTime=0;
    const auto &data=c.m_entityData;
    const float descent=(std::max)(0.f,float(s.diveStart-data.position[2]));
    const float radius=2.3f+(std::min)(descent*.22f,3.5f);
    scatterUnderfoot(out,surface,airForward(s.direction),std::clamp(.6f+descent*.09f,.6f,1.65f),true);
    aerialCue(w,c,DiveLandingCue,270,out);
    // A plunge into open water spends the landing on its surface.
    if(surface.material==BlockWater)return;
    diveImpact(out,surface.position,descent,radius);
    const Point origin=surface.position+Point(0,0,.24f);
    const unsigned cast=++c.m_partyStrikes.serial;
    for(auto &entry:w.m_creatures) {
        Creature *foe=entry.second;
        if(!foe || foe->m_entityData.hp<=0 || !artOpponent(w,c,*foe)) continue;
        const Point contact=nearestBody(*foe,origin);
        if(!w.interactionLine(origin,contact,radius))continue;
        Vec shove(foe->m_entityData.position-data.position);
        shove[2]=0;
        if(shove.squaredLength()>.01f) shove.normalize();
        const float hp=foe->m_entityData.hp;
        if(hit(w,c,*foe,1.f+(std::min)(1.6f,descent*.12f),shove*4.f+Vec(0,0,4),false,out,changed,&contact))
            pairStrike(w,c,*foe,GliderDive,cast,hp,out,changed);
    }
}
void pullHook(World &w,Creature &c,int ms,ServerUpdates &out) {
    auto &s=c.m_journey;
    if(s.hookTime<=0) return;
    if(c.m_entityData.stunTime>0 || c.m_entityData.actionLockTime>0) {
        s.hookTime=0;aerialCue(w,c,HookSeatCue,0,out);return;
    }
    s.hookTime-=ms; s.hookBeat-=ms;
    if(s.hookTime<=0) {aerialCue(w,c,HookSeatCue,0,out);return;}
    if(s.hookBeat>0) return;
    s.hookBeat=55;
    const Point start=c.sightPosition();
    Vec delta(s.hookPoint-start);
    const float length=std::sqrt(delta.squaredLength());
    if(length>cliff_hook::Snap || c.m_entityData.equipment.special.category!=ItemCategorySpecial ||
       c.m_entityData.equipment.special.id!=Hook || !w.interactionLine(start,s.hookPoint,cliff_hook::Snap) ||
       !cliff_hook::holds(w,s.hookPoint,s.hookNormal) || !cliff_hook::clearObjects(w,start,s.hookPoint,{0,0,0})) { s.hookTime=0; aerialCue(w,c,HookSeatCue,0,out);return; }
    if(s.hookLedge && mantle(w,c,out)) return; // 2.2.39: up and over the lip
    if(length<1.35f) {s.hookTime=0;aerialCue(w,c,HookSeatCue,0,out);return;}
    delta.normalize();
    const Vec &v=c.m_entityData.velocity;
    const float speed=v[0]*delta[0]+v[1]*delta[1]+v[2]*delta[2];
    const float wanted=(std::min)(23.f,4.f+length*3.f);
    Vec impulse=delta*(wanted-speed)-(v-delta*speed)*.30f;
    const float magnitude=impulse.length();
    if(magnitude>8.f)impulse*=8.f/magnitude;
    if(magnitude>.05f)emit(w,c,Grapple,120,impulse,out);
    aerialCue(w,c,HookSeatCue,(std::min)(s.hookTime,240),out);
}
}

// The south threshold has planks across the lip of the shaft. The previous
// drop was above open air and the normal settling pass sent it to the bottom.
static Point hookThreshold(const wollay::CaveSite &cave) {
    return Point(Fixed(cave.treeX+1)+.5f,Fixed(cave.treeY+4)+.5f,Fixed(cave.treeZ+1)+.3f);
}
bool restoreHollowHook(World &w,Zone &z) {
    const auto cave=wollay::caveSite(w,z);
    if (!cave.valid || !cave.hasTree) return false;
    const auto entry=hookThreshold(cave);
    if (!w.getBlock(int(entry[0]),int(entry[1]),int(entry[2])-1,&z).isSolid() ||
        w.getBlock(int(entry[0]),int(entry[1]),int(entry[2]),&z).isSolid()) return false;
    for (auto &drop:z.m_items) {
        if (drop.item.category==ItemCategorySpecial && drop.item.id==Hook &&
            drop.flags==(1<<ZoneItemFlagGeneratedMaterial) && drop.dropDay<0 &&
            int(drop.position[0])==cave.treeX+2 && int(drop.position[1])==cave.treeY) {
            drop.position=entry;
            return true;
        }
    }
    return false;
}
void furnish(World &w,Zone &z) {
    const auto cave=wollay::caveSite(w,z);
    if (cave.valid && cave.hasTree) {
        auto entry=hookThreshold(cave);
        gear(z,int(entry[0]),int(entry[1]),int(entry[2]),Hook);
        // A small timber shoulder supports the warm lamp off to the side of the door.
        // Both ground-level planks and three blocks of overhead clearance stay open.
        w.setBlock(cave.treeX+2,cave.treeY+5,cave.treeZ+4,Block({91,65,43},BlockTree),&z);
        wollay::addTownLantern(z,cave.treeX+2,cave.treeY+5,cave.treeZ+5,.075f,true);
    }
    if(z.m_skyFloor) {
        const auto &r=heights::islands[4];
        gear(z,256*z.m_position[0]+r.u+7,256*z.m_position[1]+r.v+2,z.m_skyFloor+r.h+1,Wing);
    }
}
void receiveWorldCue(World &w,Creature &c,const Cue &cue,bool owner)
{
    if(binding::isCue(cue.art)) {
        auto &pose=(cue.art-binding::FirstCue)/16==binding::Hold?c.m_bindHold:c.m_bindCast;
        binding::read(pose,cue,unsigned(w.getClock()));
        return;
    }
    const float before=c.m_entityData.hp;
    receive(c,cue,owner);
    observeJourney(w,c,cue.art,cue.time,"cue",before,c.m_journey.partner);
}
// 2.2.39: a kindred weapon's stage, wherever its bearer keeps it. Only its spirit bits change, and only
// on the weapon the host meant (its signature and the bits it last saw), so a late or repeated cue is safe.
static bool restage(Item &item,const Cue &cue) {
    if(!spirits::kindred(item) || spirits::signature(item)!=cue.gear ||
       (item.flags&spirits::Bits)!=(cue.before&spirits::Bits)) return false;
    item.flags=static_cast<unsigned char>((item.flags&~spirits::Bits)|(cue.after&spirits::Bits));
    return true;
}
void receive(Creature &c,const Cue &cue,bool owner) {
    if(cue.art==SpiritSpeechCue)return;
    if(cue.art==ArtCostCue) {
        // The owner pays a committed art (Creature::m_stamina is the owner's own).
        if(owner) {
            c.m_stamina=(std::max)(0.f,c.m_stamina-std::clamp(cue.time,0,1000)*.001f);
            c.m_entityData.mp=(std::max)(0.f,c.m_entityData.mp-float((std::min)(cue.before,1000u))*.001f);
        }
        return;
    }
    if(cue.art==SpiritStageCue) {
        auto &e=c.m_entityData;
        if(restage(e.equipment.weaponRight,cue) || restage(e.equipment.weaponLeft,cue) ||
           restage(c.m_inventory.m_cursor.item,cue)) return;
        for(auto &tab:c.m_inventory.m_inventoryTabs) for(auto &stack:tab) if(restage(stack.item,cue)) return;
        return;
    }
    if(cue.art==HookSeatCue) {
        auto &s=c.m_journey;
        if(s.hookViewMs || cue.time>0)s.hookRest=cliff_hook::Rest;
        s.hookViewMs=std::clamp(cue.time,0,760);
        if(s.hookViewMs) {
            const auto &p=c.m_entityData.position;
            s.visibleHook={readHookCell(cue.gear,p[0]),readHookCell(cue.before,p[1]),readHookCell(cue.after,p[2])};
        }
        return;
    }
    if(cue.art==DiveLandingCue) {
        c.m_journey.landingMs=std::clamp(cue.time,0,270);
        if(c.m_journey.pose==GliderDive)c.m_journey.poseMs=0;
        return;
    }
    if(cue.art==wollay::ReedGesture) {
        if(lifeway::instrument(c.m_entityData.equipment.special)!=lifeway::NoInstrument) // 2.2.39: lute and drum too
            c.m_reedGestureMs=std::clamp(cue.time,0,1080);
        return;
    }
    if(cue.art<None || cue.art>LastArt) return;
    auto &s=c.m_journey;
    if(cue.art==AirCombo && !cue.gear)s.airBeat=int(std::clamp(cue.before,1u,3u));
    if(cue.art==Finisher || cue.art==FollowUp || cue.art==Fusion)s.companyReply=cue.before!=0;
    if(cue.art==FormShift)s.formGear=cue.gear;
    if(cue.art==Limit) {s.wardViewMs=6500;s.wardHitMs=0;s.wardLastStrength=0;}
    if(cue.art==Windup)s.windupArt=(cue.before>=SwordBeam && cue.before<=AwakenedWave) || cue.before==CometShot ||
                                   cue.before==GreatOrb?Art(cue.before):None;
    if(cue.art==BladeTornado && !cue.gear)s.twinYaw=float(cue.before%360000u)*.001f;
    const bool hammerGearOnly=(cue.art==HolyHammer || cue.art==BladeTornado) && cue.gear && cue.time==0;
    const bool pullOnly=cue.art==Grapple && cue.time==120 && s.pose==Grapple && s.poseMs>120;
    if(!hammerGearOnly && !pullOnly) {
        s.pose=cue.art;
        s.poseLength=s.poseMs=std::clamp(cue.time,0,WindupPoseMs);
    }
    if(!owner) return;
    if(cue.art==GliderDive) c.m_entityData.binaryToggles.gliding=0;
    if(cue.art==AirDash && cue.time>=400) c.m_moves.airDashUsed=true; // 2.2.39: the jump's one dash
    if(cue.art==Revive && legacy::phase(c)==legacy::Regular && c.m_entityData.hp<=0) {
        c.stopActions();
        c.m_entityData.hp=c.maxHP()*.30f;
    }
    c.m_entityData.velocity+=cue.impulse;
    if(!cue.gear || cue.before==cue.after) return;
    if(change(c.m_entityData.equipment.weaponRight,cue) || change(c.m_entityData.equipment.weaponLeft,cue) ||
       change(c.m_inventory.m_cursor.item,cue)) return;
    for(auto &tab:c.m_inventory.m_inventoryTabs) for(auto &stack:tab) if(change(stack.item,cue)) return;
}
static void finishArt(World &w,Creature &c,Art art,const Vec &aim,Vec push,bool air,bool radial,float range,
                      ServerUpdates &out,std::set<Zone*> &changed);
static void advanceTwinCut(World &w,Creature &caster,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &s=caster.m_journey;
    auto &cut=s.twinCut;
    const auto &e=caster.m_entityData;
    if(!player(caster) || legacy::immobilized(caster) || e.stunTime>0 ||
       fingerprint(e.equipment.weaponRight)!=cut.weapon) {
        cut.turning=false;emit(w,caster,None,0,Vec(0,0,0),out);return;
    }
    const int from=cut.elapsed;
    const int to=(std::min)(TurnDuration,from+ms);
    cut.elapsed=to;
    const Point eye=caster.sightPosition();
    for(int band=0;band<2;++band) {
        if(to<arcStart(band) || from>=arcEnd(band))continue;
        const float first=arcAngle(band,arcProgress(band,from));
        const float last=arcAngle(band,arcProgress(band,to));
        const float middle=(s.twinYaw+.5f*(first+last))*.017453293f;
        const Vec facing(-std::sin(middle),std::cos(middle),0);
        const float edge=std::cos((std::min)(179.f,.5f*std::abs(last-first)+18.f)*.017453293f);
        if(band && from<arcStart(band))noise(out,e.position,KnifeTurn,1.16f);
        if(!band && to/63!=from/63) {
            FordSurface ground;
            const auto bank=e.position+Point(facing*3.35f+Vec(0,0,.62f));
            if(fordSurface(w,bank,1.1f,ground) && std::abs(float(ground.position[2]-bank[2]))<1.15f) {
                if(ground.material==BlockWater)fordCue(out,WaterWing,ground.position,facing,.64f,Tint(.65f,.91f,1.f,1));
                else chips(out,ground.position,facing*2.f+Vec(0,0,1.4f),ground.tint,.10f,3,ParticleLitCube);
            }
        }
        for(auto &actor:w.m_creatures) {
            Creature *foe=actor.second;
            if(cut.counts[band]>=5)break;
            if(!foe || foe==&caster || !artOpponent(w,caster,*foe) || foe->m_entityData.hp<=0)continue;
            auto *start=cut.struck[band];
            if(std::find(start,start+cut.counts[band],foe->m_id)!=start+cut.counts[band])continue;
            const auto target=foe->sightPosition();
            const Vec delta(target-eye);
            const float radius=std::sqrt(delta[0]*delta[0]+delta[1]*delta[1]);
            const float reach=4.05f+1.1f*chargeShare(cut.charge)+std::clamp(foe->m_entityData.appearance.size[0]*.42f,.18f,1.35f);
            if(radius>reach || std::abs(delta[2])>1.5f+foe->m_entityData.appearance.size[2]*.55f)continue;
            if(radius>.8f && (delta[0]*facing[0]+delta[1]*facing[1])<radius*edge)continue;
            const float distance=delta.length();
            if(distance>.01f && w.rayLength(eye,delta/distance,distance,false,true)<distance-.45f)continue;
            const float before=foe->m_entityData.hp;
            // 2.2.39: two crossing cuts of up to about 1.1 each at a full charge.
            const float power=(band?.62f:.56f)*(1.1f+.75f*chargeShare(cut.charge));
            Vec sweep(facing[1],-facing[0],.35f);if(band){sweep[0]*=-1;sweep[1]*=-1;}
            // A blocked or dodged crossing has already passed this target.
            cut.struck[band][cut.counts[band]++]=foe->m_id;
            if(!hit(w,caster,*foe,power,sweep*4.6f,false,out,changed))continue;
            fordCue(out,BladeFlash,target,sweep,.46f,Tint(.95f,.93f,.62f,1));
            auto &blade=caster.m_entityData.equipment.weaponRight;
            if(cut.charge>=720 && foe->m_entityData.hostilityType==HostilityEnemy &&
               blade.category==ItemCategoryWeapon && blade.rarity>=ItemRarityBlue && !(blade.flags&Awake)) {
                const auto next=rememberBlow(w,caster,blade,*foe);
                if(next!=blade.flags)emit(w,caster,BladeTornado,0,Vec(0,0,0),out,next);
            }
            pairStrike(w,caster,*foe,BladeTornado,cut.serial,before,out,changed);
        }
    }
    if(to>=TurnDuration)cut.turning=false;
}

static void release(World &w,Creature &c,Art art,ServerUpdates &out,std::set<Zone*> &changed);
void tick(World &w,Creature &c,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &s=c.m_journey;
    // 2.2.39: a held charge gathers, and breaks under a stun, a roll or a hard blow (an eighth of the
    // bearer's health since it began); held past MaxHold it spills away.
    if(!w.m_client && s.charging) {
        const auto &e=c.m_entityData;
        if(!player(c) || legacy::immobilized(c) || e.stunTime>0 || e.actionLockTime>0 || e.rollTime>0 ||
           e.hp<s.chargeHP-c.maxHP()*.125f || s.held>=MaxHold) {
            breakCharge(w,c,out);
        } else {
            if(e.hp>s.chargeHP)s.chargeHP=e.hp;
            if(!s.shift && !s.control && onGround(c)) {
                if((s.held+ms)/110!=s.held/110)gather(w,c,out);
                const int step=s.held>=SignatureCharge && signable(c)?3:s.held>=FullCharge?2:s.held>=MinCharge?1:0;
                if(step>s.chargeStep) { s.chargeStep=step; chargeMark(w,c,step,out); }
            }
        }
    }
    if(!w.m_client && s.commitMs>0) {
        const auto &e=c.m_entityData;
        if(!player(c) || legacy::immobilized(c) || e.stunTime>0 || e.actionLockTime>0 ||
           grip(e.equipment.weaponLeft)!=s.gripLeft || grip(e.equipment.weaponRight)!=s.gripRight ||
           e.hp<s.chargeHP-c.maxHP()*.10f) {
            breakCharge(w,c,out);
        } else if(ms>=s.commitMs) {
            const Art art=s.commitArt;
            s.commitMs=0; s.commitArt=None; s.held=s.commitHeld;
            release(w,c,art,out,changed);
        } else s.commitMs-=ms;
    }
    if(!w.m_client && s.rain.beats>0) {
        if(!player(c)) s.rain.beats=0;
        else {
            s.rain.time+=ms;
            if(s.rain.beats>0 && s.rain.time>=240) {
                s.rain.time%=240;
                spiritRainBeat(w,c,5-s.rain.beats,out,changed);
                --s.rain.beats;
            }
        }
    }
    if(!w.m_client && player(c)) spirits::tick(w,c,ms,out,changed);
    if(!w.m_client && s.twinCut.turning)advanceTwinCut(w,c,ms,out,changed);
    if(!w.m_client && s.hammerDelay>0) {
        const auto &e=c.m_entityData;
        if(!player(c) || legacy::immobilized(c) || e.stunTime>0 || e.actionLockTime>0 || !onGround(c) ||
           fingerprint(e.equipment.weaponRight)!=s.hammerWeapon) {
            s.hammerDelay=0;
            emit(w,c,None,0,Vec(0,0,0),out);
        } else if(ms>=s.hammerDelay) {
            s.hammerDelay=0;
            finishArt(w,c,HolyHammer,s.direction,Vec(0,0,0),false,true,4.5f+2.f*chargeShare(s.held),out,changed);
        } else s.hammerDelay-=ms;
    }
    if(!w.m_client && (s.diveTime || s.hookTime>0 || s.wave.art!=None)) {
        if(!player(c) || legacy::immobilized(c)) {
            if(s.hookTime)aerialCue(w,c,HookSeatCue,0,out);
            if(s.diveTime)aerialCue(w,c,DiveLandingCue,0,out);
            s.diveTime=s.hookTime=0; s.wave.art=None;
        } else {
            advanceWave(w,c,ms,out,changed); advanceDive(w,c,ms,out,changed); pullHook(w,c,ms,out);
        }
    }
    if (!w.m_client && s.storm.beats) {
        if (!player(c)) s.storm.beats=0;
        else {
            int pulses=s.storm.advance(ms);
            for (int i=pulses;i>0;--i) burn(w,c,s.storm,s.storm.beats+i,out,changed);
        }
    }
    // A soft pulse follows the actual pair for the life of the bond.
    if (!w.m_client && s.linkMs>ms && s.partner>c.m_id && s.linkMs/1000!=(s.linkMs-ms)/1000) {
        Creature *partner=w.creatureByID(s.partner);
        if (partner && partners(w,c,*partner) && partner->m_journey.partner==c.m_id &&
            w.inRange(c.sightPosition(),partner->sightPosition(),true,12)) {
            const Point from=c.sightPosition();
            line(out,from,Vec(partner->sightPosition()-from),Tint(.56f,.72f,.95f,.60f),.035f);
        }
    }
    if(s.wardViewMs>0) {
        const auto *shield=c.findBuff(BuffManashield);
        const float remaining=shield?shield->strength:0.f;
        if(s.wardLastStrength>remaining+.05f)s.wardHitMs=175;
        s.wardLastStrength=remaining;
    }
    for(int *v:{&s.wardViewMs,&s.wardHitMs,&s.recover,&s.limit,&s.poseMs,&s.hookViewMs,&s.landingMs,&s.comboTimer,&s.linkMs,&s.whisperCooldown,&s.forbiddenRest,
                &s.spiritTalkMs,&s.signatureRest}) *v=(std::max)(0,*v-ms);
    airTick(c,ms); // 2.2.39: the jump's dash and surge, the hook's rest
    if(!s.comboTimer) s.combo=0;
    if(!s.linkMs) s.partner=0;
    if(s.charging) { s.held+=ms; if(s.held>MaxHold+400 || !player(c)) { s.charging=false; s.poseMs=0; } }
}
int animation(int art) {
    switch(art) {
    case Windup: return AnimationTwoHandedRest;
    case ThrownSpear: case Grapple: return AnimationThrow;
    case EarthPillar: case Fusion: case Forbidden: return AnimationRightCast;
    case BladeTornado: case AwakenedWave: return AnimationTwoHandedSpin;
    case CometShot: return AnimationShoot;
    case GreatOrb: return AnimationRightCast;
    case SpiritArt: return AnimationSmash;
    case HolyHammer: case GliderDive: case Finisher: return AnimationSmash;
    case AirCombo: case FollowUp: return AnimationCrossedWeaponSweep;
    case AirDash: case WingSurge: return AnimationIntercept;
    case FormShift: case Limit: return AnimationFireballCharge;
    // 2.2.40 co-op concords (CoopConcord.inl): the pair's flourish.
    case ConcordCircle: return AnimationRightCast;
    case ConcordSkyfall: return AnimationSmash;
    case ConcordRiposte: return AnimationCrossedWeaponSweep;
    default: return AnimationTwoHandedSweep;
    }
}
void fordArrowContact(World &w,const BulletPacket &shot,const Point &where,int material,ServerUpdates &out) {
    if(w.m_client || shot.projectileType!=ProjectileArrow || shot.velocity.squaredLength()<.01f)return;
    const auto aim=shot.velocity.normalized();
    const bool spear=thrownSpear(shot);
    if(material==BlockWater) {
        fordCue(out,WaterWing,where,aim,spear?.94f:shot.powered?1.26f:.52f,Tint(.7f,.88f,1.f,1));
        return;
    }
    const bool wood=material==BlockTree;
    const bool embed=wood || material==BlockGround || material==BlockGrass || material==BlockSnow || material==BlockSand;
    const auto contact=where+Point(aim*.08f);
    if(embed)fordCue(out,spear?StuckSpear:StuckArrow,contact,aim,1.f,Tint(1,1,1,1));
    const auto &block=w.getBlock(contact[0],contact[1],contact[2],nullptr);
    const Tint debris=wood?Tint(.80f,.62f,.39f,1):Tint(std::clamp(block.color[0]/255.f,.18f,.86f),
        std::clamp(block.color[1]/255.f,.16f,.86f),std::clamp(block.color[2]/255.f,.16f,.88f),1);
    chips(out,where,-aim*(spear?3.2f:1.9f)+Vec(0,0,1.6f),debris,spear?.17f:.085f,spear?10:5,ParticleLitCube);
    noise(out,where,wood?BarkSplit:SkippingShaft,spear?.75f:1.08f);
}
void spearContact(World &w,Creature &c,Creature &target,const BulletPacket &shot,ServerUpdates &out,std::set<Zone*> &changed) {
    if(w.m_client || !player(c) || !w.isHostile(&c,&target) || (target.m_entityData.hostilityType==HostilityPlayer && !artOpponent(w,c,target))) return;
    const float hp=target.m_entityData.hp;
    if (!strike(w,c,target,shot.damage,shot.velocity.normalized()*8.f,false,out,changed)) return;
    chips(out,target.sightPosition(),shot.velocity.normalized()*2.8f+Vec(0,0,1.5f),Tint(.72f,.82f,.76f,1),.13f,6,ParticleLitCube);
    noise(out,target.sightPosition(),SkippingShaft,.82f);
    auto &weapon=c.m_entityData.equipment.weaponRight;
    if (target.m_entityData.hostilityType==HostilityEnemy && shot.unused38>=720 && weapon.category==ItemCategoryWeapon && weapon.rarity>=ItemRarityBlue &&
        unsigned(shot.unused34)==fingerprint(weapon) && !(weapon.flags&Awake)) {
        auto next=rememberBlow(w,c,weapon,target);
        if (weapon.flags!=next) emit(w,c,ThrownSpear,100,Vec(0,0,0),out,next);
    }
    pairStrike(w,c,target,ThrownSpear,++c.m_partyStrikes.serial,hp,out,changed);
}
void input(World &w,Creature &c,const Interaction &ev,ServerUpdates &out,std::set<Zone*> &changed) {
    if(w.m_client || !w.m_hasMarketWard || !player(c) || legacy::immobilized(c)) return;
    auto &s=c.m_journey; auto &e=c.m_entityData;
    const int signal=ev.pickupKey&3;
    if(signal==Cancel) { if(s.charging) { s.charging=false; emit(w,c,None,0,Vec(0,0,0),out); } return; }
    // 2.2.39: a charge cut short here lets its 4.2 s windup stance (and its half pace) go at once.
    if(e.stunTime>0 || e.actionLockTime>0) { if(s.charging)breakCharge(w,c,out); s.charging=false; return; }
    Vec aim(ev.position); float length=aim.squaredLength(); if(length<900*900 || length>1010*1010) return;
    aim.normalize(); 
    if(signal==Begin && (ev.pickupKey&12)==4 && e.equipment.special.category==ItemCategorySpecial &&
       e.equipment.special.id==Hook) {
        s.charging=false;
        Vec impulse(0,0,0);float range=0;
        if(aimHook(w,c,c.sightPosition(),aim,impulse,range)) {
            s.direction=aim;
            emit(w,c,Grapple,s.hookTime,impulse,out);
            hookBite(w,c,out);
        } else if(!s.hookTime) {
            // Show the throw even if the ray finds only sky. Never pull toward air.
            s.direction=aim;
            emit(w,c,Grapple,270,impulse,out);
            s.hookPoint=c.sightPosition()+Point(aim*12.f);
            aerialCue(w,c,HookSeatCue,250,out);
        }
        return;
    }
    if(signal==Begin) {
        if(!beginCharge(s,(ev.pickupKey&4)!=0,(ev.pickupKey&8)!=0,aim)) return;
        s.gripLeft=grip(e.equipment.weaponLeft);s.gripRight=grip(e.equipment.weaponRight);
        s.chargeHP=e.hp; s.chargeBeat=0; s.chargeStep=0; s.commitMs=0; s.commitArt=None;
        emit(w,c,Windup,WindupPoseMs,Vec(0,0,0),out); return;
    }
    if(signal!=Release || !releaseCharge(s)) return;
    if(!s.shift && !s.control && (grip(e.equipment.weaponLeft)!=s.gripLeft || grip(e.equipment.weaponRight)!=s.gripRight)){
        breakCharge(w,c,out);return;
    }
    s.direction=aim;
    const bool air=!onGround(c);
    // 2.2.39: a grounded charge keeps its stance through the commit; every other art lets it go now.
    const bool groundedArt=!s.shift && !s.control && !air;
    if(!groundedArt)emit(w,c,None,0,Vec(0,0,0),out);
    auto &blade=e.equipment.weaponRight;
    const Item &tool=e.equipment.special;
    Art art=None; Vec push(0,0,0);
    const Point from=c.sightPosition();
    float range=13.f; bool radial=false;
    if(s.shift && s.control) {
        if(s.held<950 || e.hp<c.maxHP()*.32f || !takeForbiddenRite(w,c)) return;
        art=Forbidden; range=9; radial=true;
        HitPacket cost; cost.attackerId=0; cost.targetId=c.m_id; cost.damage=c.maxHP()*.27f; cost.position=from;
        w.applyHit(cost,&out,&changed); scar(w,e.position,out,changed);
    } else if(s.control) {
        if(e.hp<c.maxHP()*.18f && s.held>=420 && takeLastWard(w,c)) {
            art=Limit; ward(w,c,out,.36f,6500); range=5; radial=true;
        } else if(blade.category==ItemCategoryWeapon && (blade.flags&Awake) && s.held<420 && !s.whisperCooldown) {
            spiritVoice(w,c,fingerprint(blade),out); s.whisperCooldown=6000; return;
        } else if(blade.category==ItemCategoryWeapon && (blade.flags&Awake) && s.held>=420) {
            emit(w,c,FormShift,550,push,out,blade.flags^Form);
            noise(out,from,SoundLever,(blade.flags&Form)?1.16f:.89f);return;
        } else return;
    } else if(s.shift && !air && !(tool.category==ItemCategorySpecial && tool.id==Hook)) { link(w,c,out); return;
    } else if(air || (s.shift && tool.category==ItemCategorySpecial && tool.id==Hook)) {
        art=aerial(s.shift,tool.category==ItemCategorySpecial?tool.id:-1,e.binaryToggles.gliding,s.held,
                   nearest(w,c,aim,4,false)!=nullptr,s.combo);
        if(art==None) return; // 2.2.222: nothing on the art key in plain air (see aerial())
        if(art==Grapple) {
            if(!aimHook(w,c,from,aim,push,range)) return; // 2.2.39: reach 28, a rest, a ledge (AirArts.inl)
        } else if(art==WingSurge) {
            // 2.2.39: one surge a jump. Patch 726: two for a traveler who has heard the choir bird's whole song.
            if(s.wingSpent) {
                if(s.wingAgain || !heights::choirWings(w,c)) return;
                s.wingAgain=true;
            }
            s.wingSpent=true;
            art=WingSurge; push=aim*6; push[2]+=12; range=4;
        } else if(art==GliderDive) {
            s.diveTime=2400; s.diveStart=e.position[2];s.divePrevious=e.position;s.diveSample=true;
            push=aim*8; push[2]=(std::min)(-4.f,-16.f-e.velocity[2]); range=0;
        }
    } else {
        // 2.2.39: the long charge. Let go early and the gathered light only fades.
        if(s.held<MinCharge) {
            emit(w,c,None,0,Vec(0,0,0),out);
            if(s.held>=300)chips(out,from-Point(0,0,.3f),Vec(0,0,.6f),artTone(c,None),.06f,2,ParticleGlow);
            s.recover=200;
            return;
        }
        art=equippedArt(e.classType,e.equipment.weaponRight,e.equipment.weaponLeft);
        if(blade.category==ItemCategoryWeapon && (blade.flags&Awake) && s.held>=FullCharge) art=AwakenedWave;
        if(s.held>=SignatureCharge && signable(c)) art=SpiritArt;
        // The cost, paid as the art commits. The owner's client would not have begun a charge it could not
        // pay for (GameController); the host checks what it can see: the mana every peer shares, and the
        // stamina of its own traveler.
        Cost cost=costOf(art);
        if(art==SpiritArt && e.mp+.001f<cost.mana) {
            art=equippedArt(e.classType,e.equipment.weaponRight,e.equipment.weaponLeft);
            cost=costOf(art);
        }
        if(e.mp+.001f<cost.mana || (&c==w.m_localPlayer && c.m_stamina+.02f<cost.stamina)) { breakCharge(w,c,out); return; }
        pay(w,c,cost,out);
        s.chargeHP=e.hp; // the commit's own tenth counts from here, not from the charge's start
        if(art==SpiritArt)s.signatureRest=24000;
        s.commitArt=art; s.commitMs=(std::max)(1,commitTime(art)); s.commitHeld=s.held;
        s.recover=s.commitMs+900;
        // The release: the weapon lets its light go forward as the swing or the throw begins.
        const float t=chargeShare(s.held);
        chips(out,from,aim*(2.f+2.f*t)+Vec(0,0,.4f),artTone(c,art),.09f+.05f*t,3+int(3.f*t),ParticleGlow);
        noise(out,from,t>.95f?SoundSwingSlow2:SoundSwingSlow,.78f+.3f*t);
        return;
    }
    s.recover=art==AirCombo?150:art==Forbidden?3600:art==HolyHammer?820:520;
    if(art==HolyHammer) {
        s.hammerWeapon=fingerprint(blade);
        s.hammerDelay=118;
        emit(w,c,HolyHammer,480,push,out);
        return;
    }
    finishArt(w,c,art,aim,push,air,radial,range,out,changed);
}
// 2.2.39: the commit is over; the charged art goes off along the aim kept at the release.
static void release(World &w,Creature &c,Art art,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &s=c.m_journey;
    const float t=chargeShare(s.held);
    const Vec aim=s.direction;
    if(art==SpiritArt) {
        const Item *k=spirits::answering(c.m_entityData.equipment);
        if(!k){emit(w,c,None,0,Vec(0,0,0),out);return;}
        const int id=spirits::identity(*k);
        const auto &sp=spirits::spirit(id);
        ++c.m_partyStrikes.serial;
        if(sp.shape==spirits::Ring) {
            emit(w,c,SpiritArt,620,Vec(0,0,0),out);
            spiritRing(w,c,id,out,changed);
        } else if(sp.shape==spirits::Rain) {
            emit(w,c,SpiritArt,620,Vec(0,0,0),out);
            const Point from=c.sightPosition();
            auto &rain=s.rain;
            if(!aimRain(w,from,aim,rain.centre)){rain.beats=0;return;}
            rain.castFrom=from;rain.aim=aim;
            rain.time=240; rain.beats=5; rain.spirit=id; rain.power=chargedPower(SpiritArt,1.f)*.4f;
            noise(out,from,SoundMagic02,.7f);
        } else {
            c.m_partyStrikes.wave=c.m_partyStrikes.serial;
            auto &wave=s.wave;
            wave=State::MovingWave{};
            wave.art=SpiritArt; wave.origin=c.sightPosition(); wave.direction=aim; wave.reach=22.f;
            wave.weapon=fingerprint(*k); wave.charge=s.held;
            wave.power=chargedPower(SpiritArt,1.f); wave.speed=40.f; wave.radius=1.7f; wave.spirit=id;
            emit(w,c,AwakenedWave,520,Vec(0,0,0),out);
            noise(out,wave.origin,CutRush,.74f);
        }
        return;
    }
    const float range=art==BladeTornado?4.5f+1.2f*t:art==HolyHammer?4.5f+2.f*t:art==SwordBeam?16.f+6.f*t:
                      art==CometShot?30.f+8.f*t:art==GreatOrb?20.f:22.f; // the legacy AwakenedWave keeps its old 22-block reach
    const bool radial=art==HolyHammer || art==BladeTornado;
    if(art==HolyHammer) {
        s.hammerWeapon=fingerprint(c.m_entityData.equipment.weaponRight);
        s.hammerDelay=118;
        emit(w,c,HolyHammer,480,Vec(0,0,0),out);
        return;
    }
    finishArt(w,c,art,aim,Vec(0,0,0),false,radial,range,out,changed);
}
static void finishArt(World &w,Creature &c,Art art,const Vec &aim,Vec push,bool air,bool radial,float range,
                      ServerUpdates &out,std::set<Zone*> &changed) {
    auto &s=c.m_journey;
    auto &e=c.m_entityData;
    auto &blade=e.equipment.weaponRight;
    const Point from=c.sightPosition();
    const unsigned cast=++c.m_partyStrikes.serial;
    if(art==BladeTornado) {
        auto &cut=s.twinCut;
        cut={};cut.turning=true;cut.serial=cast;cut.weapon=fingerprint(blade);cut.charge=s.held;
        s.twinYaw=std::fmod(std::atan2(-aim[0],aim[1])*57.29578f+360.f,360.f);
        emit(w,c,art,TurnDuration,Vec(0,0,0),out);
        noise(out,e.position,KnifeTurn,.87f);
        // 2.2.39: a full charge throws a wind round the turn (the swirl, the ground's grit lifted).
        const float t=chargeShare(s.held);
        if(t>.3f) {
            flourish(out,BladeTornado,from,e.position+Point(0,0,.6f));
            landing(out,e.position,4.f+1.2f*t,1.2f+t);
        }
        return;
    }
    if(art==SwordBeam || art==AwakenedWave || art==CometShot || art==GreatOrb) {
        // 2.2.39: the sword's beam widens and reaches further with the charge; the comet flies fast and
        // pierces up to six; the great orb rolls slowly on and bursts on the first foe or wall it meets.
        const float t=chargeShare(s.held);
        c.m_partyStrikes.wave=cast;
        auto &wave=s.wave;
        wave=State::MovingWave{};
        wave.art=art; wave.origin=from; wave.direction=aim; wave.reach=range;
        wave.distance=wave.nextCrest=0; wave.count=0; wave.weapon=fingerprint(blade); wave.charge=s.held;
        wave.power=chargedPower(art,t);
        wave.speed=art==CometShot?70.f:art==GreatOrb?14.f:32.f;
        wave.radius=art==AwakenedWave?1.35f:art==CometShot?.55f+.25f*t:art==GreatOrb?.9f+.3f*t:.9f+.45f*t;
        if(art==CometShot) {
            emit(w,c,art,380,push,out); noise(out,from,SoundSwing,.72f); noise(out,from,SoundMagic02,1.3f);
        } else if(art==GreatOrb) {
            emit(w,c,art,520,push,out); noise(out,from,SoundFireball,.75f);
        } else {
            emit(w,c,art,420,push,out); noise(out,from,CutRush,art==AwakenedWave?.83f:1.03f-.12f*t);
        }
        return;
    }
    if (art==ThrownSpear) {
        float power=c.attackPower()*chargedPower(ThrownSpear,chargeShare(s.held));
        auto shot=castSpear(c.m_id,from,aim,s.held,power,fingerprint(blade));
        w.m_projectiles.push_back(shot); out.projectiles.push_back(shot);
        emit(w,c,art,410,push,out); noise(out,from,SoundSwing,1.12f);
        return;
    }
    const bool transport=art==WingSurge || art==AirDash || art==Grapple || art==GliderDive;
    Creature *victim=transport?nullptr:nearest(w,c,aim,range,radial);
    float reach=w.rayLength(from,aim,range,false,true);
    Point impact=victim?victim->sightPosition():from+Point(aim*reach);
    if(radial) impact=e.position+Point(0,0,.25f);
    EruptionFoot eruption;
    if(art==EarthPillar) {
        // The reticle chooses the location; the local floor chooses the root.
        // A high airborne target or an empty chasm offers no stone to raise.
        if(!eruptionFoot(w,impact,eruption)) {emit(w,c,art,190,push,out);return;}
        impact=eruption.top;
        if(victim && float(victim->sightPosition()[2]-impact[2])>eruption.headroom+1.f)victim=nullptr;
    }
    const Vec shove=art==HolyHammer?Vec(0,0,12):
        art==EarthPillar?Vec(aim[0]*3.2f,aim[1]*3.2f,(std::min)(8.f,eruption.headroom*2.15f)):aim*3.f;
    float initial=victim?victim->m_entityData.hp:0;
    bool directContact=false;
    const bool magic=art==EarthPillar||art==Forbidden||art==AwakenedWave;
    const float charge=chargeShare(s.held);
    const float power=art==Forbidden?3.6f:art==AwakenedWave?2.65f:art==AirCombo?.72f+.18f*s.combo:
                      art==Limit?1.55f:art==EarthPillar || art==HolyHammer?chargedPower(art,charge):
                      1.05f+(std::min)(s.held,1400)*.00085f;
    if(victim) {
        directContact=hit(w,c,*victim,power,shove,magic,out,changed);
        if(art==HolyHammer && directContact && victim->m_entityData.hostilityType!=HostilityPlayer)
            victim->m_entityData.velocity[2]+=9;
    }
    struct SplashContact {Creature *target; float initialHP;};
    SplashContact splashContacts[4];
    int splashCount=0;
    if(radial || art==AwakenedWave || art==EarthPillar) {
        int count=0;
        for(auto &entry:w.m_creatures) {
            auto *other=entry.second;
            if(!other || victim==other || other->m_entityData.hp<=0 || !artOpponent(w,c,*other) || !w.inRange(art==EarthPillar?impact+Point(0,0,1.1f):impact,other->sightPosition(),true,
                          art==EarthPillar?2.15f+1.1f*charge:art==AwakenedWave?3.2f:range)) continue;
            const float before=other->m_entityData.hp;
            if(hit(w,c,*other,power*.8f,shove,magic,out,changed)) {
                splashContacts[splashCount++]={other,before};
            }
            if(++count>=4) break;
        }
    }
    unsigned flags=256;
    if(directContact && victim->m_entityData.hostilityType==HostilityEnemy && s.held>=720 && !air && !s.shift && !s.control &&
       blade.category==ItemCategoryWeapon && blade.rarity>=ItemRarityBlue && !(blade.flags&Awake)) {
        const auto next=rememberBlow(w,c,blade,*victim);
        if(next!=blade.flags)flags=next;
    }
    if(art!=HolyHammer)emit(w,c,art,art==AirCombo?170:art==GliderDive?2400:art==Grapple?2600:410,push,out,flags);
    else if(flags<256)emit(w,c,HolyHammer,0,push,out,flags);
    if(art==GliderDive) noise(out,from,SoundSwingSlow,.78f);
    else if(art==Grapple)hookBite(w,c,out);
    else if(art==Limit)noise(out,e.position,SoundBlock,.76f);
    else if(art==Forbidden) {
        noise(out,e.position,RiftingStone,.69f);
        chips(out,e.position,Vec(0,0,1.3f),Tint(.37f,.25f,.44f,1),.09f,5,ParticleLitCube);
    }
    else if(art==AirDash)dashWake(w,c,aim,out);
    else if(art==AirCombo)airStrike(out,c,directContact?victim:nullptr,s.combo);
    else if(art==HolyHammer) {
        hammerBlow(w,out,impact,aim);
        // 2.2.39: the holy slam's ring of light and its landing, as wide as the charge.
        for(int i=0;i<12;++i) {
            const float a=float(i)*.5236f;
            chips(out,e.position+Point(std::cos(a)*range*.55f,std::sin(a)*range*.55f,.2f),
                  Vec(std::cos(a)*1.4f,std::sin(a)*1.4f,1.6f),Tint(1.f,.82f,.40f,.85f),.10f+.04f*charge,1,ParticleGlow);
        }
        landing(out,e.position,range,power);
    }
    else if(art==EarthPillar) {
        erupt(w,out,eruption,aim);
        landing(out,eruption.top,2.15f+1.1f*charge,power);
        // A full charge breaks two more teeth out beyond the first, along the aim.
        if(charge>.6f) for(int i=1;i<=2;++i) {
            EruptionFoot tooth=eruption;
            if(eruptionFoot(w,eruption.top+Point(aim*(1.9f*float(i))+Vec(0,0,.6f)),tooth) &&
               std::abs(float(tooth.top[2]-eruption.top[2]))<1.6f) {
                Vec axis(aim[0],aim[1],2.5f); axis.normalize();
                fordCue(out,TurfFault+(plateType(tooth.material)-SodPlate),tooth.top,axis,(std::min)(tooth.headroom,2.6f-.5f*float(i)),
                        tooth.stone,90.f+70.f*float(i));
            }
        }
    }
    else flourish(out,art,from,impact);
    if(directContact) pairStrike(w,c,*victim,art,cast,initial,out,changed);
    for(int i=0;i<splashCount;++i)
        pairStrike(w,c,*splashContacts[i].target,art,cast,splashContacts[i].initialHP,out,changed);
    if(air && s.linkMs && push.squaredLength()>0) {
        auto *partner=w.creatureByID(s.partner);
        if(partner && player(*partner) && partners(w,c,*partner) && partner->m_journey.partner==c.m_id &&
           w.inRange(from,partner->sightPosition(),true,12)) {
            emit(w,*partner,Link,220,push*.55f,out);
            line(out,from,Vec(partner->sightPosition()-from),Tint(.60f,.78f,1,.65f),.04f);
        }
    }
}
} }

namespace cube {
#include "WeaponSpirits.inl" // 2.2.39: kindred weapons, the host's part (WeaponSpirits.h)
}
