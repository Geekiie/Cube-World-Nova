#pragma once
// Dedicated pre-listener survey, only on the disposable installation selected by
// VigilSurvey.h. Drive the real host loop with two in-memory visitors. The
// separate loopback survey covers transport. The second visitor is a veteran.
#include "cube/VigilCombatPlan.h"
#include "cube/VigilAffinities.h"
#include "cube/VigilAttention.h"
#include "cube/VigilReach.h"
#include "cube/VigilDelivery.h"
#include "cube/VigilReceive.h"
#include "cube/VigilForge.h"
#include "cube/VigilSip.h"
#include "cube/SoundIds.h"
#include "cube/Venom.h"
#include "cube/VigilRoster.h"
#include "cube/VigilRuntime.h"
#include "cube/VigilLand.h"
#include "cube/CreatureIds.h"
#include "cube/FoeTelegraph.h"
#include "cube/FoeTactics.h"
#include "cube/RaceIds.h"
#include "cube/Network.h"
#include "cube/PartyDowned.h"
#include "cube/SkillTreeFx.h"
#include "cube/SkillIds.h"
#include "cube/CombatCombos.h"
#include "cube/MageSchools.h"
#include "cube/SpellCraft.h"
#include "cube/CombatMoves.h"
#include "cube/StarterKit.h"
#include "cube/SmokeCover.h"
#include "cube/World.h"
#include "cube/Spawn.h"
#include "../cube/PartyThreat.h"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <ostream>
#include <set>
#include <vector>

namespace cube::vigil::fight_survey {
using Vec=plasma::Vector<3,float>;
using Clock=std::chrono::steady_clock;
constexpr int dt=40;
constexpr long long A=1301,B=1302;
constexpr const char *action[]={
    "wait","rise","molt","stagger","brace","slip","slash","backcut","pierce","rush",
    "wheel","crush","bite","pounce","reprisal","arrow","draw","volley","hex","fog",
    "torrent","grave","coin","seams","dive","hook","fork","rime","halo","inward",
    "cell","hammerfall","bell","choir","flame","eclipse","tail","blink","talons","hail",
    "maelstrom","lightning","volleyfire","grasp","lance","kick","howl","sigils","rampage","sunder",
    "cinders","uppercut","flail","hallow","frenzy","ashfall","shards","wingbeat","rain","siphon"
};
constexpr int route[]={0,1,2,3,4,5,6,7,8,9,11,10,12,13,16,14,21,17,18,22,15,23,19,24,20,25,26,27,28,29};
static_assert(sizeof(route)/sizeof(*route)==Count);
static_assert(sizeof(action)/sizeof(*action)==fight::MoveCount);
struct Readback {
    Creature::EntityData guest;
    int snapshots=0, bytes=0;
    bool good=true, threat=false;
    Readback(){guest.origin={0,0,0};}
    void observe(World &w,Creature &c,bool fresh) {
        Creature::EntityData sent;
        boss_hud::snapshot(w,c,sent);
        BytesIO packet;
        writeEntityData(packet,guest,sent,fresh || !snapshots);
        packet.m_offset=0;
        readEntityData(packet,guest);
        good&=packet.atEnd() && guest.hp==sent.hp && guest.questZone==sent.questZone &&
            guest.position==sent.position && guest.appearance.appearanceFlags==sent.appearance.appearanceFlags &&
            guest.extraAttackers==sent.extraAttackers && guest.currentAbility==sent.currentAbility && guest.xp==sent.xp &&
            guest.manaCubeCount==sent.manaCubeCount &&
            guest.buildingModel==sent.buildingModel && guest.interactionState==sent.interactionState &&
            guest.speechExpression==sent.speechExpression && guest.rollTime==sent.rollTime;
        threat|=(guest.appearance.appearanceFlags&boss_hud::partyThreat)!=0;
        bytes+=packet.size();++snapshots;
    }
};

struct Survey {
    World &w;
    std::ostream &log;
    int errors=0,steps=0,s=0,k=0,casts=0,duelMs=0;
    bool seen[fight::castSize]={};
    long long subject=0;
    unsigned arrivals=0;
    std::vector<double> cost;
    struct Visit {
        Readback first,second;
        int contacts=0,shots=0,tells=0,notices=0,struck[2]={};
        int rewards[2]={},xp[2]={},accepted[2]={};
        KillPacket paid[2]={};
        bool precise=true,rested=false,gestures=true;
        bool validHits=true,focused[2]={},veto=false;
        float peak=0.f;
    } visit;
    void expect(bool good,const char *what) {
        log<<(good?"PASS":"FAIL")<<" site="<<s<<" kind="<<k<<" "<<what<<std::endl;
        errors+=!good;
    }
    static bool restrained(const Creature::EntityData &e) {
        return kind(e.questZone[2])==0 && e.hp>0.f && !e.speechExpression &&
               e.xp==fight::Rise && Pose(e.buildingModel)==Pose::Waken &&
               !e.interactionState && !e.manaCubeCount && e.currentAbility==AbilityNone;
    }
    Creature *get(long long id) {return w.creatureByID(id);}
    Creature *enemy() {return get(subject);}
    void join(long long id) {
        auto *p=new Creature(id);
        auto &e=p->m_entityData;
        e.hostilityType=HostilityPlayer;e.race=id==A?RaceHumanMale:RaceElfFemale;
        e.classType=id==A?ClassWarrior:ClassMage;
        e.level=id==A?sites[s].level:83;
        e.equipment.weaponRight.category=ItemCategoryWeapon;
        e.equipment.weaponRight.id=id==A?WeaponSword:WeaponStaff;
        e.equipment.weaponRight.level=static_cast<short>(e.level);
        e.equipment.weaponRight.material=id==A?ItemMaterialIron:ItemMaterialWood;
        fillAppearance(e.race,e.appearance,nullptr);
        e.origin=e.position=camp(s);
        e.hp=p->maxHP();
        p->m_legacySeal.fill(id==A?31:id==B?33:34);
        w.m_creatures[id]=p;
        ++arrivals;
    }
    // A district spans nine independent object/spawn arrays. Preserve each
    // fixture's true zone address in interactions, even across a seam.
    std::vector<Zone *> rooms;
    Zone *ownerOf(int key,bool character=false) {
        for(auto *room:rooms) {
            if(character) {
                for(auto *p:room->m_spawns)if(p->questZone[2]==key)return room;
            } else {
                for(const auto &o:room->m_objects)if(o.unused38==key)return room;
            }
        }
        return nullptr;
    }
    void withdraw() {
        // Leave the encounter but stay inside its streaming distance. This
        // checks the wipe on the same living actor. At the new distant camp
        // normal despawning could remove a healthy actor after the reset.
        const int x=sites[s].x(),y=sites[s].y()+7;
        for(long long id:{A,B}) {
            const int xx=x+(id==A?-3:3);
            stand(id,Point(xx,y,ground(xx,y))+Point(.5f,.5f,0));
        }
    }
    void leave(long long id) {
        auto *p=get(id);
        if(!p)return;
        if(p->m_entityData.hostilityType==HostilityPlayer)departed(w,id);
        w.m_creatures.erase(id);
        delete p;
        for(auto &entry:w.m_creatures)
            if(entry.second)entry.second->m_fightingPlayers.erase(id);
    }
    void stand(long long id,const Point &foot,bool roll=false) {
        auto &e=get(id)->m_entityData;
        e.position=foot+Point(0,0,e.appearance.size[2]*.5f+.08f);
        e.velocity=e.acceleration=e.retreat=Vec(0,0,0);
        e.flags=1u<<CreatureFlagOnGround;
        e.rollTime=roll?400:0;
    }
    // Only supply player inputs. The server's native update, AI, collision,
    // hit resolver, projectile sim, timers, packet and loot paths do the rest.
    void tick(long long striker=0,float strength=0.f,bool fresh=false) {
        ServerUpdates out,in;
        const auto *start=striker?enemy():nullptr;
        const float before=start?start->m_entityData.hp:0.f;
        const float budget=start?enemy()->maxHP():0.f;
        const int stage=start?start->m_entityData.speechExpression:0;
        if(striker && enemy()) {
            HitPacket h;
            h.targetId=subject;h.attackerId=striker;
            h.position=enemy()->m_entityData.position;h.damage=strength;
            in.hits.push_back(h);
        }
        const auto begin=Clock::now();
        w.enterRegions();w.update(dt,&out,&in);w.leaveRegions();
        cost.push_back(std::chrono::duration<double,std::milli>(Clock::now()-begin).count());
        ++steps;
        if(cost.back()>dt)log<<"SLOW site="<<s<<" kind="<<k<<" step="<<steps
                             <<" ms="<<cost.back()<<" visitors="<<w.m_fieldTravelers.size()<<std::endl;
        if(striker && before>0.f) {
            int messages=0;float total=0;
            for(const auto &hit:out.hits)if(hit.targetId==subject && hit.attackerId==striker &&
                    hit.hitType==HitTypeDamage) {
                ++messages;total+=hit.damage;
                visit.precise&=hit.damage>0 && std::isfinite(hit.damage);
            }
            auto *current=enemy();
            const float after=current?(std::max)(0.f,current->m_entityData.hp):0.f;
            const float full=current?current->maxHP():budget;
            const float loss=before*full/budget-after;
            if(total>0)++visit.accepted[striker==B];
            // The host publishes no number for a refused strike. Check the
            // scaled loss, so a second player's larger pool is not healing.
            visit.precise&=messages==int(loss>.003f) && std::abs(loss-total)<.003f;
            log<<"HIT kind="<<k<<" attacker="<<striker<<" phase="<<stage<<" input="<<strength
               <<" hp="<<before<<","<<after<<" max="<<budget<<","<<full<<" reports="<<messages
               <<" accepted="<<total<<" loss="<<loss<<" member="<<(current && current->m_fightingPlayers.count(striker))
               <<" threat="<<(current && current->m_aggro.count(striker))<<std::endl;
        }
        if(auto *c=enemy()) {
            if(get(A))visit.first.observe(w,*c,fresh);
            if(get(B))visit.second.observe(w,*c,fresh);
            fight::Sample status;
            if(fight::sample(*c,status)) {
                const auto &e=c->m_entityData;
                if(k==0 && !awakened(w.m_vigil->record,0) && !slain(w,e.questZone[2]))
                    visit.gestures&=restrained(e) && status.move==fight::Wait &&
                                    !status.wind && !status.rest;
                else
                    visit.gestures&=e.xp==status.move &&
                        e.manaCubeCount==fight::spanWord({status.wind,status.rest}) &&
                        (Pose(e.buildingModel)==fight::motion[status.move].pose ||
                         (status.move==fight::Wait && Pose(e.buildingModel)==Pose::Dormant));
                visit.focused[0]|=status.focus==A;
                visit.focused[1]|=status.focus==B;
            }
        }
        for(const auto &p:out.hits) {
            if(p.attackerId!=subject || p.hitType!=HitTypeDamage)continue;
            if(p.targetId!=A && p.targetId!=B)continue;
            auto *victim=get(p.targetId);
            visit.validHits&=victim && std::isfinite(p.damage) && p.damage>=0;
            if(!victim || !(p.damage>0))continue;
            ++visit.contacts;
            ++visit.struck[p.targetId==B];
            visit.peak=(std::max)(visit.peak,p.damage/victim->maxHP());
        }
        for(const auto &b:out.projectiles)if(b.ownerId==subject)++visit.shots;
        for(const auto &p:out.particles)if(p.type==tell::MarkPacket)++visit.tells;
        for(const auto &q:out.scarPassages) {
            if(q.layer==s && q.reply==Receipt+Sync && phase((std::uint64_t(q.depth)&0xffffffff00000000ULL)|unsigned(q.move),s)>0)++visit.notices;
            if(q.reply==Receipt+Busy && q.player==B)visit.veto=true;
            if(q.reply==Receipt+Rested && q.player==B)visit.rested=true;
        }
        for(const auto &reward:out.kills)if(reward.targetId==subject && (reward.killerId==A||reward.killerId==B)) {
            const int index=reward.killerId==B;
            ++visit.rewards[index];visit.xp[index]+=reward.xp;visit.paid[index]=reward;
        }
    }
    void frames(int ms) {for(int i=0;i<ms;i+=dt)tick();}
    bool approach(const Point &center,long long id,float gap,int bearing=0) {
        const auto &v=get(id)->m_entityData;
        const int origin=int(center[0]),row=int(center[1]);
        const float off=id==A?0.f:2.65f;
        for(int n=0;n<12;++n) {
            const float a=off+.5235988f*((bearing+n)%12);
            const int x=origin+int(std::round(std::sin(a)*gap));
            const int y=row+int(std::round(std::cos(a)*gap));
            if(hazard(s,x,y))continue;
            if(k<Count && std::hypot(float(x-sites[s].x()),float(y+48-sites[s].y()))>27.f)continue;
            for(int dz:{0,-1,1,-2,2}) {
                const int z=(k==3?courtBase(*w.m_vigil,3):ground(x,y))+dz;
                if(!w.getBlock(x,y,z-1,nullptr).isSolid())continue;
                Point at=Point(x,y,z)+Point(.5f,.5f,0);
                const Point eye=at+Point(0,0,v.appearance.size[2]*.5f+.08f);
                if(w.isBlocked(eye,v.appearance.size,true) || !w.inRange(center,eye,true,45.f))continue;
                stand(id,at);
                return true;
            }
        }
        return false;
    }
    bool nearby(Creature &c,long long id,int bearing=0) {
        return approach(c.m_entityData.position,id,c.m_entityData.appearance.size[0]*.5f+2.35f,bearing);
    }
    void reviveDuringFight() {
        auto &a=*get(A),&b=*get(B);
        // A remote traveler owns the health sample. The host chooses the
        // downed verdict, holds the body, and resolves the water pulses.
        a.m_entityData.hp=0;
        tick();
        expect(downed::isDowned(a) && phase(w.m_vigil->phases,s)==1,"teammate down during boss");
        b.m_entityData.specialization=SpecializationWater;
        b.m_entityData.skillLevels[SkillClassAbilityFirst]=15;
        int signals=0;
        for(int pulse=0;pulse<8 && downed::isDowned(a);++pulse) {
            ServerUpdates out;
            downed::mend(w,a,b,a.m_entityData.position,out);
            for(const auto &msg:out.buffs) if(msg.targetId==A && msg.buff.type==downed::Signal)++signals;
            frames(120);
        }
        expect(a.m_entityData.hp>0.f && signals>0 && !downed::isDowned(a) &&
               phase(w.m_vigil->phases,s)==1,"water revive with live phase and replicated verdict");
    }
    void criticalPublication(bool protectedPose) {
        // Use the real local attack resolver here. The incoming packet path
        // elsewhere exercises remote requests to the same host.
        if(!enemy() || !get(A)){expect(false,"critical subject present");return;}
        auto &c=*enemy();
        const float hp=c.m_entityData.hp,full=c.maxHP();
        ServerUpdates output;
        std::set<Zone *> changed;
        w.attackCreature(&c,get(A),full*20.f,true,true,0.f,c.m_entityData.position,Vec(0,0,0),
                         &output,&changed,false,protectedPose?AbilityAmbush:AbilityRightSlash,nullptr,false);
        float value=0;int labels=0;
        for(const auto &h:output.hits)if(h.targetId==subject && h.attackerId==A && h.hitType==HitTypeDamage) {
            ++labels;value+=h.damage;
        }
        const float loss=hp-(std::max)(0.f,c.m_entityData.hp);
        log<<"CRITICAL kind="<<k<<" protected="<<protectedPose<<" labels="<<labels
           <<" loss="<<loss<<" shown="<<value<<std::endl;
        expect(protectedPose?(!labels && loss==0.f && !c.findBuff(BuffPoisoned)):
               (labels==1 && loss>0 && loss<=full*.721f && std::abs(value-loss)<.002f),
               protectedPose?"no predicted entrance damage":"critical report honors ordinary hit ceiling");
    }
    // Rehearse a first fall and wipe before the ordinary attempt. Once
    // the slab gives way no stand/nearby calls move either participant.
    void collapse() {
        auto &v=*w.m_vigil;
        const auto &site=sites[3];
        const int x=site.x(),y=site.y()-48,low=site.z-GreatwoodDrop;
        const Point upper(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(site.z)+.1f);
        auto feetOf=[](const Creature &c){
            return float(c.m_entityData.position[2])-c.m_entityData.appearance.size[2]*.5f;
        };
        const auto slab=[&](){return w.getBlock(x,y,site.z-1,nullptr).isSolid();};
        expect(slab() && !brokenCourt(v),"intact upper paving before Greatwood impact");
        for(int n=0;n<50 && enemy() && phase(v.phases,3)==1;++n) {
            if(n%5==0){nearby(*enemy(),A);nearby(*enemy(),B);}
            tick(n%2?A:B,enemy()->maxHP());
        }
        if(!enemy() || v.scene[3]!=2){expect(false,"Greatwood descent triggered");return;}
        auto *tree=enemy();
        auto &a=*get(A),&b=*get(B);
        const auto hp=tree->m_entityData.hp;
        const float health=a.m_entityData.hp;
        const auto start=v.director[3];
        constexpr long long spectator=1304,turtle=1305;
        join(spectator);stand(spectator,upper+Point(0,39,0));
        auto *pet=new Creature(turtle);
        auto &animal=pet->m_entityData;
        animal.hostilityType=HostilityPet;animal.race=RaceTurtle;animal.ownerId=A;
        fillAppearance(animal.race,animal.appearance,nullptr);
        animal.hp=pet->maxHP();animal.origin=upper+Point(-4,8,0);
        w.m_creatures[turtle]=pet;a.m_companionId=turtle;
        // Keep the native pet maintenance pass attached to this actor.
        auto &worn=a.m_entityData.equipment.pet;
        worn.category=ItemCategoryPet;worn.id=RaceTurtle;worn.level=1;
        a.m_lastPetItem=worn;a.m_lastPetSkillLevel=a.m_entityData.skillLevels[SkillPetTaming];
        stand(turtle,animal.origin);
        b.m_entityData.hp=0;
        int impact=-1,landing=-1,total=0;
        bool stable=true,moving=false,anchored=false,protectedHP=true;
        for(;total<2800 && v.scene[3]==2 && enemy();total+=dt) {
            tick(total==1240?A:0,total==1240?1.e5f:0.f);
            if(!enemy())break;
            const int time=start-v.director[3];
            if(!slab() && impact<0)impact=time;
            if(feetOf(a)<low+.9f && landing<0)landing=time;
            if(courtFalling(v) && feetOf(a)>low+2 && feetOf(a)<site.z-4) {
                moving=true;
                anchored|=std::abs(feetOf(a)-feetOf(*enemy()))<1.f;
            }
            stable&=tree==enemy() && phase(v.phases,3)==2 && !defeated(w,3) &&
                    (v.director[3]>1300)==slab();
            protectedHP&=a.m_entityData.hp==health && enemy()->m_entityData.hp==hp;
        }
        const bool party=enemy() && std::abs(feetOf(a)-low)<1.f && std::abs(feetOf(b)-low)<1.f &&
            std::abs(feetOf(*enemy())-low)<1.f && int(enemy()->m_entityData.origin[2])==low &&
            downed::holds(b) && get(turtle) && std::abs(feetOf(*get(turtle))-low)<1.5f &&
            feetOf(*get(spectator))>site.z-1;
        log<<"COURT site=3 start="<<start<<" impact="<<impact<<" landed="<<landing
           <<" total="<<total<<" anchored="<<anchored<<" stable="<<stable<<" protected="<<protectedHP
           <<" party="<<party<<" feet="<<feetOf(a)<<","<<feetOf(b)<<","
           <<(get(turtle)?feetOf(*get(turtle)):-1.f)<<","<<(enemy()?feetOf(*enemy()):-1.f)
           <<","<<feetOf(*get(spectator))<<std::endl;
        expect(start==2300 && impact>=1000 && impact<1000+dt && landing>=1960 && landing<=2040 &&
               total>=2300 && total<2300+dt && moving && anchored,"single host clock and paired descent");
        expect(stable && protectedHP && party,"court transports downed rider and companion, leaving spectator above");
        a.m_companionId=0;worn=Item{};a.m_lastPetItem=Item{};leave(turtle);
        if(enemy()) {
            // Send the old altitude over the active court, separating a
            // tier rejection from an out-of-radius rejection.
            stand(spectator,upper+Point(9,3,0));
            expect(wound(w,*enemy(),get(spectator),1.f)==0.f,"court blocks upper spectator damage");
            stand(spectator,upper+Point(0,39,0));
            leave(B);join(B);stand(B,upper+Point(17,19,0));tick(0,0,true);
            expect(enemy() && phase(v.phases,3)==2 && std::abs(feetOf(*get(B))-low)<1.f &&
                   !enemy()->m_fightingPlayers.count(B),"late guest enters lower court without credit");
        }
        leave(spectator);
    }
    void flaskChecks() {
        Creature traveler(1307);
        auto &e=traveler.m_entityData;
        e.level=1;e.classType=ClassWarrior;e.hostilityType=HostilityPlayer;
        e.hp=traveler.maxHP()*.08f;e.mp=.10f;
        e.currentAbility=AbilityDrink;e.rollTime=0;e.stunTime=0;
        auto &item=e.actionItem;
        item.category=ItemCategoryConsumable;
        for(bool blue:{false,true}) {
            const int id=blue?goods::Ashen:goods::Estus;
            item.id=blue?ConsumableManaPotion:ConsumableLifePotion;
            item.modifier=blue?0x56474632u:0x56474631u;
            const int duration=item.cooldown();
            int left=duration,before=0;
            auto portions=[&](int time) {
                e.timeSinceAbility=time;
                if(!advanceSip(e,left,id,before))return 0;
                return (std::min)(time,duration)/200-before/200;
            };
            // Polling twice cannot award the same tick. A slow frame can
            // cross multiple boundaries, including the end of the bottle.
            expect(duration==(blue?2800:3000) && portions(199)==0 && portions(200)==1 &&
                   portions(200)==0 && portions(415)==1 && portions(duration+75)==duration/200-2 &&
                   !left && portions(duration+400)==0,"one receipt covers exactly one potion clock");
            const auto base=flaskDose(blue,0,100.f), plus=flaskDose(blue,3,100.f), cap=flaskDose(blue,11,100.f);
            expect(blue ? (base.hp==0 && plus.hp==0 && cap.hp==0 && std::abs(base.mp-.7f)<.001f &&
                           std::abs(plus.mp-.79f)<.001f && std::abs(cap.mp-1.f)<.001f) :
                          (base.mp==0 && plus.mp==0 && cap.mp==0 && std::abs(base.hp-46.f)<.001f &&
                           std::abs(plus.hp-55.9f)<.001f && std::abs(cap.hp-79.f)<.001f),
                   "reinforcement scales only the intended resource, capped at ten");
            left=duration;
            expect(portions(200)==1,"interrupted drink begins normally");
            e.stunTime=1;
            expect(portions(400)==0 && !left,"stun cancels remaining potion ticks");
            e.stunTime=0;
            expect(portions(600)==0,"stun recovery cannot restart the old drink");
            left=duration;e.rollTime=1;
            expect(portions(200)==0 && !left,"roll cancels the drink");
            e.rollTime=0;left=duration;
            expect(portions(400)==2 && portions(200)==0 && !left,"clock rewind invalidates the receipt");
            item.modifier=0;left=duration;
            expect(portions(200)==0 && !left,"an ordinary potion cannot spend a flask receipt");
        }
    }
    void attentionAndAffinities() {
        using fight::Attention;
        using fight::Priority;
        using affinity::Type;
        Attention tracker;
        Attention::Option travelers[]={{tracker.find(A),1.f},{tracker.find(B),6.f},{tracker.find(1303),4.f}};
        const auto first=tracker.pick(travelers,3,0);
        bool steady=first==A && tracker.selected==Priority::Nearest;
        for(int i=0;i<24;++i) {
            tracker.advance(100);tracker.hurt(i%2?B:1303,1.f,true);
            steady&=tracker.pick(travelers,3,0)==first;
        }
        tracker.hurt(B,25.f,false);tracker.hurt(1303,2.f,true);
        tracker.advance(1700);
        const bool last=tracker.pick(travelers,3,0)==1303 && tracker.selected==Priority::Recent;
        tracker.advance(4000);
        const bool high=tracker.pick(travelers,3,0)==B && tracker.selected==Priority::Damage;
        const auto replacement=tracker.pick(travelers,1,0);
        tracker.forget(B);
        const auto *renewed=tracker.find(B);
        const bool fresh=renewed && !renewed->damage && !renewed->recent && !renewed->served;
        expect(steady && last && high && replacement==A && fresh,
               "nearest, stable hold through 24 hits, recent, cumulative, unavailable, rejoin");
        int bodies=0,elements=0,immune=0;
        bool wellFormed=true;
        for(int id=0;id<fight::castSize;++id) {
            const auto &data=affinity::profiles[id];
            if(!data.defined)continue;
            ++bodies;
            for(int stage=1;stage<=3;++stage) {
                for(int i=0;i<int(Type::Bleed);++i) {
                    const auto t=Type(i);
                    const auto x=affinity::multiplier(id,stage,t);
                    wellFormed&=std::isfinite(x) && x>=0 && x<=2.6f &&
                        (x==0.f)==(affinity::reduction(id,stage,t)>=100.f);
                    ++elements;
                }
                const auto &body=affinity::profile(id,stage);
                for(auto t:{Type::Bleed,Type::Frost,Type::Poison,Type::Toxic})immune+=!body.onset(t);
            }
        }
        auto ratio=[](int body,int stage,Type type){return affinity::multiplier(body,stage,type);};
        expect(wellFormed && bodies==186 && ratio(2,1,Type::Dark)>ratio(2,1,Type::Slash) &&
               ratio(12,1,Type::Fire)==0.f && ratio(3,2,Type::Fire)>1.f &&
               ratio(29,2,Type::Dark)<ratio(29,1,Type::Dark) &&
               ratio(19,1,Type::Lightning)==ratio(170,1,Type::Lightning),
               "all body profiles, absolute immunity, phased and rider defenses");
        log<<"AFFINITIES bodies="<<bodies<<" elements="<<elements<<" immune="<<immune
           <<" commitment="<<steady<<" recent="<<last<<" cumulative="<<high<<" rejoin="<<fresh<<std::endl;
    }
    void arrivalTest() {
        auto &v=*w.m_vigil;
        if(!enemy())return;
        const auto &wall=sites[2];
        expect(!awakened(v.record,2) && concealed(*enemy()) && !phase(v.phases,2) &&
               !wound(w,*enemy(),get(A),1000.f),"Vordt sealed before the door");
        stand(A,Point(wall.x(),wall.y()-74,wall.z)+Point(.5f,.5f,0));
        frames(160);
        if(!enemy()){expect(false,"Vordt entry actor retained");return;}
        const auto &e=enemy()->m_entityData;
        const float y=float(e.position[1]-Fixed(wall.y()));
        expect(awakened(v.record,2) && !concealed(*enemy()) && phase(v.phases,2)==1 &&
               Pose(e.buildingModel)==Pose::Waken && y>=-33.f && y< -24.f &&
               e.position[1]>get(A)->m_entityData.position[1],"Vordt crosses behind entrant");
    }
    void wyvernTest() {
        if(!enemy())return;
        const auto &body=*enemy();
        const head::Reach reach(body);
        const Point aim=reach.snout;
        const float before=body.m_entityData.hp;
        const bool isolated=!head::torso(body,aim,.15f) && head::contact(w,body,aim,.15f) &&
            !head::contact(w,body,aim+Point(0,0,20),.15f);
        BulletPacket projectile;
        projectile.ownerId=A;projectile.position=aim;projectile.projectileType=ProjectileMagic;
        projectile.velocity={0.f,0.f,-4.f};projectile.sizeInBlocks=.15f;
        projectile.visualSize=1.f;projectile.damage=before*.09f;
        projectile.element=ElementElectric;projectile.powered=0;
        w.m_projectiles.push_back(projectile);
        tick();
        const float loss=enemy()?before-enemy()->m_entityData.hp:0.f;
        expect(isolated && loss>0 && enemy()->m_fightingPlayers.count(A),
               "magic strikes the exposed High Wall snout outside the rotated torso");
        if(!enemy())return;
        // A separate pair of unpowered wand bolts from the actual walkable
        // ledge to the west. Use the same origin, width and native velocity
        // as a tap. The first passes above the snout, the next meets it.
        auto &mage=get(A)->m_entityData;
        const auto job=mage.classType;
        const auto gear=mage.equipment;
        mage.classType=ClassMage;
        mage.equipment.weaponRight.id=WeaponWand;
        mage.equipment.weaponRight.material=ItemMaterialWood;
        const bool ledge=approach(enemy()->m_entityData.position,A,12.f,9);
        fight::Sample sample;
        for(int n=0;n<280 && enemy();++n) {
            if(fight::sample(*enemy(),sample) && sample.move==fight::Flame &&
               sample.elapsed>=120 && sample.elapsed<sample.wind/2)break;
            tick();
        }
        if(!enemy()) {expect(false,"living High Wall target");return;}
        const bool live=sample.move==fight::Flame && Pose(enemy()->m_entityData.buildingModel)==Pose::Breath;
        const Point origin=mage.position;
        const auto center=head::Reach(*enemy()).snout;
        const float range=Vec(center-origin).length();
        const bool sight=head::visible(w,*enemy(),origin,68.f) && !head::visible(w,*enemy(),origin,1.f);
        auto launch=[&](const Point &at) {
            BulletPacket shot;
            shot.ownerId=A;shot.position=origin;shot.projectileType=ProjectileMagic;
            shot.velocity=Vec(at-origin).normalized()*50.f;
            shot.sizeInBlocks=.5f;shot.visualSize=.5f;shot.knockback=0.f;
            shot.damage=before*.055f;shot.element=ElementElectric;
            w.m_projectiles.push_back(shot);
        };
        const float starting=enemy()->m_entityData.hp;
        head::ShotTrace high{A,subject},jaw{A,subject};
        head::watch=&high;
        launch(center+Point(0,0,5.5f));
        const float crossing=std::hypot(float(center[0]-origin[0]),float(center[1]-origin[1]));
        float flown=0.f;
        for(int i=0;i<14 && flown<=crossing && !high.ms && !high.blockedMs;++i) {
            tick();
            for(const auto &b:w.m_projectiles)if(b.ownerId==A && b.projectileType==ProjectileMagic)
                flown=std::hypot(float(b.position[0]-origin[0]),float(b.position[1]-origin[1]));
        }
        head::watch=nullptr;
        w.m_projectiles.remove_if([](const BulletPacket &b){return b.ownerId==A;});
        const float remaining=enemy()?enemy()->m_entityData.hp:0.f;
        const float miss=starting-remaining;
        auto measured=[](const head::ShotTrace &t) {
            return t.samples>1 && t.firstStride>0.f && std::abs(t.firstStride-t.firstSweep)<.001f &&
                   t.firstSweep<=t.firstBack+.0001f && t.firstSweep<t.legacyRange;
        };
        const bool clear=ledge && live && sight && crossing>3.f && flown>crossing && !high.ms &&
                         !high.blockedMs && measured(high) && miss==0.f;
        expect(clear,"wand bolt clears the High Wall jaw without a hit");
        if(!enemy())return;
        head::watch=&jaw;
        launch(head::Reach(*enemy()).snout);
        for(int i=0;i<14 && !jaw.ms && enemy();++i)tick();
        head::watch=nullptr;
        const float landed=enemy()?remaining-enemy()->m_entityData.hp:0.f;
        const float traveled=jaw.ms?Vec(jaw.impact-origin).length():0.f;
        const bool contact=live && ledge && sight && jaw.skull && !jaw.body && jaw.ms>=80 &&
            traveled>2.f && landed>0.f && enemy() && enemy()->m_fightingPlayers.count(A);
        expect(contact,"wand bolt from the ledge strikes the breathing head outside the torso");
        log<<"WYVERN kind=47 separate="<<isolated<<" loss="<<loss<<" range="<<range
           <<" crossing="<<crossing<<" high="<<flown<<" miss="<<miss<<" flight_ms="<<jaw.ms
           <<" travel="<<traveled<<" jaw="<<jaw.skull<<" torso="<<jaw.body
           <<" approach="<<landed<<" live="<<live<<" ledge="<<ledge<<" clear="<<clear<<std::endl;
        // A downward control must still stop at solid ground. A stationary
        // spell must neither advance nor run a backward test.
        auto flying=[&]() {
            return std::any_of(w.m_projectiles.begin(),w.m_projectiles.end(),[](const BulletPacket &b) {
                return b.ownerId==A && b.projectileType==ProjectileMagic;
            });
        };
        auto retire=[&]() {
            w.m_projectiles.remove_if([](const BulletPacket &b){return b.ownerId==A && b.projectileType==ProjectileMagic;});
        };
        head::ShotTrace earth{A,subject},still{A,subject};
        head::watch=&earth;
        launch(origin+Point(0,0,-4));
        tick();head::watch=nullptr;
        const bool stopped=earth.solid && earth.blockedMs==dt && !earth.ms && !flying();
        retire();
        head::watch=&still;
        launch(origin+Point(0,0,4));
        w.m_projectiles.back().velocity=Vec(0.f,0.f,0.f);
        tick();head::watch=nullptr;
        bool hover=false;
        for(const auto &b:w.m_projectiles)if(b.ownerId==A && b.projectileType==ProjectileMagic)
            hover=!still.samples && !still.ms && !still.blockedMs && b.currentTime==dt &&
                  Vec(b.position-origin).squaredLength()==0.f;
        retire();
        expect(stopped && hover && measured(jaw),"solid ground stops wand flight while a stationary spell stays put");
        log<<"SWEEP kind=47 samples="<<high.samples<<" stride="<<high.firstStride<<" sweep="<<high.firstSweep
           <<" clearance="<<high.firstBack<<" legacy="<<high.legacyRange<<" legacy_clear="<<high.legacyBack
           <<" blocked="<<high.blockedMs<<" floor="<<stopped<<" floor_ms="<<earth.blockedMs
           <<" stationary="<<hover<<" aimed="<<measured(jaw)<<std::endl;

        // Exercise Nova's actual wand beat, school multiplier and flight
        // shape as well as the untagged Alpha bolt above. Acquire the live
        // muzzle again before each cast. Never move or pin the target.
        auto school=[&](int spec,int beat,float speed,const char *label) {
            if(!enemy())return false;
            auto &hero=*get(A);
            const auto comboBefore=hero.m_combo;
            const auto ability=mage.currentAbility;
            const auto age=mage.timeSinceAbility;
            const auto previous=mage.specialization;
            mage.specialization=spec;
            const int element=cube::mage::elementOf(mage);
            combo::startStep(hero,combo::tempoBeat(combo::Wand,element,combo::DirNone,beat,false));
            const auto start=mage.position;
            const auto muzzle=head::Reach(*enemy()).snout;
            BulletPacket bolt,spread[2];
            bolt.ownerId=A;bolt.home=mage.spawnSlot;bolt.position=start;
            bolt.projectileType=ProjectileMagic;bolt.element=element;
            bolt.velocity=Vec(muzzle-start).normalized()*50.f;
            bolt.sizeInBlocks=.5f;bolt.visualSize=.5f;bolt.knockback=0.f;
            bolt.damage=before*.045f*combo::shotFactor(hero);
            const int extra=spellcraft::shapeCast(hero,bolt,spread);
            hero.m_combo=comboBefore;
            mage.currentAbility=ability;mage.timeSinceAbility=age;
            const float hp=enemy()->m_entityData.hp;
            head::ShotTrace traced{A,subject};
            head::watch=&traced;
            w.m_projectiles.push_back(bolt);
            for(int n=0;n<8 && !traced.ms && !traced.blockedMs && enemy();++n)tick();
            head::watch=nullptr;retire();
            mage.specialization=previous;
            const float amount=enemy()?hp-enemy()->m_entityData.hp:0.f;
            const float distance=traced.ms?Vec(traced.impact-start).length():0.f;
            const bool passed=!extra && spellcraft::kindOf(bolt)==combo::SpellBolt &&
                std::abs(bolt.velocity.length()-speed)<.01f && measured(traced) &&
                !traced.blockedMs && traced.skull && !traced.body && distance>2.f && amount>0.f;
            log<<label<<" kind=47 speed="<<bolt.velocity.length()<<" radius="<<bolt.sizeInBlocks
               <<" travel="<<distance<<" ms="<<traced.ms<<" jaw="<<traced.skull<<" torso="<<traced.body
               <<" loss="<<amount<<" step="<<traced.firstSweep<<" result="<<passed<<std::endl;
            return passed;
        };
        const bool electric=school(SpecializationElectric,0,112.5f,"ELECTRIC_BOLT");
        const bool fire=school(SpecializationFire,1,90.f,"FIRE_BOLT");
        expect(electric && fire,"native fire and electric wand beats reach the moving jaw");
        mage.classType=job;mage.equipment=gear;
    }
    void statusTest() {
        using affinity::Type;
        auto &actor=*enemy();
        auto &hero=*get(A);
        const auto &data=affinity::profile(k,1);
        const auto id=actor.m_id;
        const auto hp=actor.m_entityData.hp;
        auto &map=w.m_vigil->ailments;
        affinity::Channel ch;
        ch.status=Type::Poison;ch.buildup=1000;
        affinity::landed(w,actor,&hero,ch);
        const bool immunity=!data.poison && !map.count(id);
        ch.status=Type::Frost;
        affinity::landed(w,actor,&hero,ch);
        ServerUpdates out;
        std::set<Zone *> changed;
        affinity::update(w,dt,out,changed);
        // Vordt is immune to both. A living traveler can be afflicted,
        // cleansed, exposed again and allowed to recover naturally.
        const bool cold=!data.frost && !map.count(id) && actor.m_entityData.hp==hp;
        affinity::afflicted(w,hero,Type::Poison,1000.f);
        affinity::update(w,dt,out,changed);
        const auto count=out.hits.size();
        affinity::cleanse(w,hero,Type::Poison);
        affinity::update(w,1200,out,changed);
        const bool cured=count>0 && out.hits.size()==count && !map.count(A);
        affinity::afflicted(w,hero,Type::Bleed,1000.f);
        affinity::update(w,dt,out,changed);
        const bool burst=map.count(A) && out.hits.size()==count+1;
        affinity::update(w,1200,out,changed);
        expect(immunity && cold && cured && burst && !map.count(A) && out.hits.size()==count+1,
               "Vordt immune, traveler poison tick and cure, bleed burst expires");
        affinity::cleanse(w,hero,Type::Count);
    }
    void lateArrival(Zone &z) {
        if(!enemy())return;
        const float initial=enemy()->maxHP();
        expect(phase(w.m_vigil->phases,s)==1,"boss arose");
        criticalPublication(true);
        tick(A,initial*3.f);
        if(!enemy())return;
        expect(std::abs(enemy()->m_entityData.hp-initial)<.001f,"entrance resists burst");
        frames(2490);
        if(!enemy())return;
        if(k==2)statusTest();
        tick(A,initial*.031f);
        join(B);stand(B,camp(s));
        for(int i=0;i<int(z.m_objects.size());++i) {
            const auto &o=z.m_objects[i];
            if(o.unused38!=tag(s,Flame))continue;
            Interaction q;q.type=InteractionUseObject;q.homeRevision=Request;
            q.position={z.m_position[0],z.m_position[1],i};
            stand(B,o.position+Point(0,2,0));
            get(B)->m_interactions.push_back(q);
            break;
        }
        tick(0,0.f,true);
        expect(visit.veto,"rest veto during live boss");
        if(!enemy())return;
        nearby(*enemy(),B);
        tick(B,initial*.031f);
        if(!enemy())return;
        const float joined=enemy()->maxHP();
        expect(joined>initial && std::abs(joined/initial-1.14f)<.002f &&
            enemy()->m_entityData.extraAttackers==1 && enemy()->m_entityData.hp<joined*.985f,
            "party health scaling preserves wounds");
        leave(A);
        frames(6100);
        expect(phase(w.m_vigil->phases,s)!=0 && enemy() && enemy()->m_entityData.hp<joined,
               "one present traveler keeps fight alive");
        if(!enemy())return;
        join(A);nearby(*enemy(),A);tick(0,0.f,true);
        expect(visit.first.good && visit.first.threat && visit.second.good && visit.second.threat,
               "returning traveler and late guest receive live threat");
        reviveDuringFight();
        if(k==3)collapse();
        withdraw();
        frames(5900);
        expect(phase(w.m_vigil->phases,s)==0 && enemy() && enemy()->m_fightingPlayers.empty() &&
               !enemy()->m_entityData.extraAttackers && std::abs(enemy()->maxHP()-initial)<.002f &&
               std::abs(enemy()->m_entityData.hp-enemy()->maxHP())<.002f,
               "entire party leaving clears encounter and restores health");
        if(!enemy())return;
        if(k==3) {
            const auto &site=sites[3];
            expect(!brokenCourt(*w.m_vigil) && int(enemy()->m_entityData.origin[2])==site.z &&
                   w.getBlock(site.x(),site.y()-48,site.z-1,nullptr).isSolid() &&
                   float(enemy()->m_entityData.position[2])>=site.z,"Greatwood wipe restores paved upper court");
        }
        const float hp=enemy()->m_entityData.hp;
        stand(A,camp(s));
        tick(A,initial);
        expect(enemy() && enemy()->m_entityData.hp==hp,"no firing from the fire");
        if(!enemy())return;
        if(k==2)arrivalTest();
        if(!enemy())return;
        nearby(*enemy(),A);nearby(*enemy(),B);
        frames(2480);
    }
    bool cycle(int number) {
        using namespace fight;
        int need[MoveCount]={};
        const Move *seq=sequence(k,number);
        int remaining=0;
        for(int i=0;i<8 && seq[i]!=Wait;++i){++need[seq[i]];++remaining;}
        int n=0,priorTime=-1,bearing=0;
        Move priorMove=Wait;
        bool tried=false,evaded=false;
        const int before=steps;
        while(enemy() && n++<840 && remaining>0) {
            auto &c=*enemy();
            Sample now;
            if(!sample(c,now))return false;
            if(now.move==Stagger && now.wind==740 &&
               (priorMove==Pounce || priorMove==Rush || priorMove==Dive || priorMove==Rampage)) {
                // Approach from another side after a wall or ceiling actually
                // stops the charge. Require the original move to land in time.
                bearing=(bearing+5)%12;
                const auto &at=c.m_entityData.position;
                const auto *target=get(now.focus);
                const Vec gap=target?Vec(target->m_entityData.position-at):Vec(0,0,0);
                log<<"TRAVEL_RETRY kind="<<k<<" phase="<<number<<" move="<<action[priorMove]
                   <<" x="<<float(at[0]-sites[s].x())<<" y="<<float(at[1]-sites[s].y())<<" z="<<float(at[2])
                   <<" dx="<<gap[0]<<" dy="<<gap[1]<<" dz="<<gap[2]<<" bearing="<<bearing<<std::endl;
            }
            if(now.move==Wait || now.move==Rise || now.move==Molt) {
                nearby(c,A,bearing);nearby(c,B,bearing);
            }
            auto &e=c.m_entityData;
            int rolling=-1,contacts=0;
            if(e.speechExpression==number && now.move!=Wait) {
                const bool opened=priorMove!=now.move || now.elapsed<priorTime;
                const bool release=motion[now.move].power>0.f &&
                    now.elapsed>=now.wind && (opened || priorTime<now.wind);
                if(release || (opened && !motion[now.move].power)) {
                    ++casts;
                    log<<"ACTION kind="<<k<<" phase="<<number<<" "<<action[now.move]
                       <<" focus="<<now.focus<<" wind_ms="<<now.wind<<" time_ms="<<(steps-before)*dt
                       <<" hp="<<e.hp<<" pose="<<int(e.buildingModel)<<" move="<<e.xp
                       <<" progress="<<int(e.interactionState)<<" guest="<<visit.second.guest.xp
                       <<" rest_ms="<<now.rest<<" span="<<visit.second.guest.manaCubeCount<<std::endl;
                    if(need[now.move]>0) {--need[now.move];--remaining;}
                }
                // Exercise a real blocked attack without skipping a counter's tell.
                if(now.move==Brace && now.elapsed>=320 && !tried) {
                    tried=true;
                    auto *hitter=get(now.focus);
                    if(hitter) {
                        // Classify the real angle instead of assuming a
                        // post's positive y side is the shield's front.
                        const bool covering=cube::foe::shieldCovers(c,*hitter);
                        bool rear=true;
                        if(k==189) {
                            auto &source=hitter->m_entityData;
                            const auto at=source.position;
                            const float angle=e.rotation[2]*.017453293f;
                            source.position=e.position+Point(std::sin(angle)*2.55f,-std::cos(angle)*2.55f,0);
                            rear=!cube::foe::shieldCovers(c,*hitter);source.position=at;
                        }
                        const float power=e.blockPower;
                        const bool guard=c.isBlocking() && power>0.f;
                        ServerUpdates attack;
                        std::set<Zone *> changed;
                        w.attackCreature(&c,hitter,1.f,false,false,0.f,e.position,Vec(0,0,0),
                                         &attack,&changed,false,AbilityRightSlash,nullptr,true);
                        const bool block=std::any_of(attack.hits.begin(),attack.hits.end(),
                            [&](const HitPacket &h){return h.hitType==HitTypeBlock && h.targetId==subject;});
                        log<<"GUARD kind="<<k<<" stage="<<number<<" ability="<<guard
                           <<" power="<<power<<" covered="<<covering<<" rear="<<rear
                           <<" yaw="<<e.rotation[2]<<" blocked="<<block<<std::endl;
                        expect(block && covering && guard && rear,"raised shield blocks a frontal attack");
                        if(block){++need[Reprisal];++remaining;}
                    }
                }
                if(!evaded && number==1 && k<Count && now.move>=Slash && now.move<=Reprisal &&
                   now.elapsed<now.wind && now.elapsed+dt>=now.wind && get(now.focus)) {
                    get(now.focus)->m_entityData.rollTime=RollDurationMs;
                    rolling=now.focus==B;contacts=visit.struck[rolling];evaded=true;
                }
            }
            priorMove=now.move;priorTime=now.elapsed;
            tick();
            if(rolling>=0)expect(visit.struck[rolling]==contacts,"roll crosses release frame");
        }
        if(remaining) {
            log<<"MISSING kind="<<k<<" phase="<<number;
            for(int i=1;i<MoveCount;++i)if(need[i])log<<" "<<action[i]<<" x"<<need[i];
            log<<std::endl;
        }
        // Wait for the projectile and the final recoil.
        for(int i=0;i<45 && enemy();++i) {
            Sample current;
            if(sample(*enemy(),current) && current.move==Wait)break;
            tick();
        }
        return remaining==0;
    }
    void enlist(float base) {
        // Two real, small contributions in recovery before testing the much
        // larger strikes. A single actor can otherwise finish both stages
        // without once admitting the second traveler to the threat list.
        for(auto who:{A,B}) {
            auto *c=enemy();
            if(!c)break;
            nearby(*c,who);
            tick(who,base*.031f);
        }
        auto *c=enemy();
        const bool both=c && visit.accepted[0] && visit.accepted[1] &&
            c->m_aggro.count(A) && c->m_aggro.count(B) &&
            c->m_fightingPlayers.count(A) && c->m_fightingPlayers.count(B);
        expect(both,"both ordinary contributors registered");
        expect(both && c->m_entityData.extraAttackers==1 && std::abs(c->maxHP()/base-1.14f)<.002f,
            "ordinary co-op health scaling");
    }
    bool defeatPhase(int number,int last) {
        // Native incoming hit packets, far stronger than the normal damage
        // budget, to exercise anti-burst thresholds and duplicate deliveries.
        const int boundary=fight::boundary(k,number);
        for(int n=0;n<95 && enemy() && enemy()->m_entityData.hp>0;++n) {
            auto &c=*enemy();
            const auto &e=c.m_entityData;
            if(e.speechExpression>number)break;
            if(n%6==0){nearby(c,A);nearby(c,B);}
            const float full=c.maxHP();
            tick(n%2?B:A,full*3.f);
            if(boundary && (!enemy() || enemy()->m_entityData.hp+.002f<full*boundary*.01f))
                return false;
        }
        if(last==number) {
            const bool dead=slain(w,tagForVisit);
            tick(A,1.e6f);tick(B,1.e6f);frames(1170);
            return dead && !enemy() && slain(w,tagForVisit);
        }
        if(!enemy() || enemy()->m_entityData.speechExpression!=number+1 ||
           Pose(enemy()->m_entityData.buildingModel)!=Pose::Transform)return false;
        const float before=enemy()->m_entityData.hp;
        if(k<Count) {
            const auto bars=fight::health(k,before,enemy()->maxHP());
            expect(bars.total==last && bars.left==last-number && bars.fill>.995f,
                   "health layer changes at exact phase boundary");
            tick(A,1.e6f);
            expect(enemy() && enemy()->m_entityData.hp==before,"transition blocks an over-level burst");
        }
        frames(k==3?2350:k<Count?1470:920);
        return enemy() && enemy()->m_entityData.hp>0;
    }
    int tagForVisit=0;
    void encounter(Zone &z,Spawn &post,float radius) {
        tagForVisit=post.questZone[2];k=kind(tagForVisit);subject=post.creatureId;
        seen[k]=true;visit=Visit{};
        const bool boss=slot(tagForVisit)==Boss;
        log<<"ENCOUNTER "<<actorName(tagForVisit)<<" site="<<s<<" kind="<<k<<" slot="<<slot(tagForVisit)<<std::endl;
        join(A);stand(A,post.position+Point(0,4,0));
        expect(approach(post.position+Point(0,0,post.appearance.size[2]*.5f+.1f),A,
                        k==47?19.f:post.appearance.size[0]*.5f+2.35f,k==47?9:0),"safe player approach");
        if(k==0)w.m_vigil->record.story&=~Drawn;
        if(k==2)vordtArrival(w.m_vigil->record,false);
        post.spawnRadius=radius;frames(140);
        if(k==0) {
            expect(enemy() && !concealed(*enemy()) && !phase(w.m_vigil->phases,0) &&
                   Pose(enemy()->m_entityData.buildingModel)==Pose::Waken &&
                   enemy()->m_entityData.interactionState==0 &&
                   !wound(w,*enemy(),get(A),100.f),"Iudex physical and inert before the withdrawal");
            expect(enemy() && restrained(enemy()->m_entityData) && visit.first.snapshots>0 &&
                   visit.first.good && restrained(visit.first.guest) && visit.gestures,
                   "restrained Iudex has a mirrored kneeling pose and no active attack clock");
            w.m_vigil->record.story|=Drawn;
            frames(140);
        }
        if(k==2)arrivalTest();
        if(k==47)wyvernTest();
        auto *c=enemy();
        if(!c) {
            expect(false,"spawned from zone");
        } else {
            const int last=fight::stages(k);
            expect(c->isBoss()==boss && !c->isPeaceful(),"hostility and encounter classification");
            const float full=c->maxHP();
            expect(full>0.f && std::isfinite(full),"finite health budget");
            if(boss) {
                const auto bars=fight::health(k,full,full);
                expect(bars.total==last && bars.left==last && bars.fill>.995f,"full phase gauge at entrance");
                lateArrival(z);
            } else {
                join(B);
                if(enemy()) {nearby(*enemy(),A);nearby(*enemy(),B);}
                tick(0,0,true);
            }
            bool complete=get(A) && get(B) && enemy();
            for(int i=1;i<=last && complete;++i) {
                const bool all=cycle(i);
                expect(all,"all phase actions and recoveries");
                if(!boss && i==1)enlist(full);
                complete=defeatPhase(i,last);
                expect(complete,i==last?"defeat and no replay":"actual transformed phase");
            }
            expect(visit.first.good && visit.second.good && visit.first.snapshots && visit.second.snapshots &&
                visit.first.threat && visit.second.threat,"host-to-guest entity and threat round trip");
            expect(visit.gestures,"gesture and movement identifier agree");
            if(k==69)expect((w.m_vigil->record.quests&Horace)!=0,"Horace defeat is persistent");
            if(k==135)expect((w.m_vigil->record.story&Bridge)!=0,"bridge retreat unlocks the chasm");
            expect(visit.validHits && visit.contacts>0 && visit.peak>0.f && visit.peak<1.f,
                   "finite nonlethal individual hits");
            if(role(tagForVisit)==Role::Archer)expect(visit.shots>0,"archer sends native projectiles");
            if(boss) {
                expect(visit.focused[0] && visit.focused[1] && visit.notices>0,"both targets and encounter receipts");
                expect(!phase(w.m_vigil->phases,s) && defeated(w,s),"permanent defeat ends live phase");
                expect(visit.tells>0,"host sent combat effects");
            }
            expect(visit.rewards[0]==1 && visit.rewards[1]==1 && visit.xp[0]>0 && visit.xp[1]==0,
                   "one reward per fighter, veteran XP suppressed");
            expect(visit.precise && visit.accepted[0] && visit.accepted[1],
                   "reported damage equals accepted health loss");
            if(visit.rewards[0] && visit.rewards[1])settle();
            log<<"TOTAL kind="<<k<<" hits="<<visit.contacts<<" peak_share="<<visit.peak
               <<" shots="<<visit.shots<<" effects="<<visit.tells<<" xp="<<visit.xp[0]<<","<<visit.xp[1]
               <<" rewards="<<visit.rewards[0]<<","<<visit.rewards[1]
               <<" accepted="<<visit.accepted[0]<<","<<visit.accepted[1]
               <<" samples="<<visit.first.snapshots+visit.second.snapshots
               <<" bytes="<<visit.first.bytes+visit.second.bytes<<std::endl;
        }
        post.spawnRadius=0;leave(A);leave(B);
        w.resetCreatures();w.m_projectiles.clear();
    }
    Creature *corpse(long long id,int t,int race) {
        auto *dead=new Creature(id);
        auto &e=dead->m_entityData;
        e.hp=0;e.hostilityType=HostilityEnemy;e.questZone[2]=t;e.race=race;
        e.level=sites[area(t)].level+(slot(t)==Boss);
        w.m_creatures[id]=dead;
        return dead;
    }
    bool credit(Creature &p,const KillPacket &packet,float bonus=0.f,bool retired=false) {
        // This is an isolated simulation of the native recipient after a
        // packet arrives. No second authority or new save is opened.
        if(w.m_localPlayer || (retired?enemy()!=nullptr:!enemy()) || !get(packet.killerId))return false;
        if(!p.m_playerData)p.m_playerData=new Creature::PlayerData;
        auto &book=p.m_playerData->skills;
        book.fx[skill_tree::FxXp]=bonus;
        auto &e=p.m_entityData;
        const int level=e.level,xp=e.xp,ceilingNow=cap(w);
        const float practice=book.xp[skill_tree::PracticeCombat];
        int expectedLevel=level;
        int expected=xp;
        if(level<ceilingNow) {
            expected+=int(std::lround(packet.xp*(1.f+bonus)));
            while(expectedLevel<ceilingNow) {
                const int need=int((1.f-1.f/((expectedLevel-1.f)*.05f+1.f))*1000.f+50.f);
                if(expected<need)break;
                expected-=need;++expectedLevel;
                if(expectedLevel==ceilingNow)expected=0;
            }
        }
        const bool old=w.m_client;
        if(retired)w.m_client=true;
        w.setLocalPlayer(&p);
        w.onKill(packet);
        w.setLocalPlayer(nullptr);
        w.m_client=old;
        return e.level==expectedLevel && e.xp==expected && book.xp[skill_tree::PracticeCombat]>practice;
    }
    void settle() {
        // The 1.17 s replay check already retired the corpse. Present the
        // original two kill packets to the native handler with its required
        // corpse identity, race and role. Do not resolve the host kill twice.
        if(enemy()){expect(false,"corpse retired before credit replay");return;}
        corpse(subject,tagForVisit,visit.paid[0].targetRace);
        bool valid=true;
        for(int j=0;j<2;++j) {
            auto &p=*get(j?B:A);
            auto &e=p.m_entityData;
            const auto &packet=visit.paid[j];
            const int level=e.level,xp=j?19:k==0?p.maxExperience()-packet.xp:0;
            e.xp=xp;
            valid&=credit(p,packet);
            if(j)valid&=e.level==83 && e.xp==19;
            if(!j && k==0)valid&=e.level==2 && e.xp==0;
            log<<"CREDIT kind="<<k<<" player="<<p.m_id<<" base="<<packet.xp
               <<" before="<<level<<","<<xp<<" after="<<e.level<<","<<e.xp<<std::endl;
        }
        expect(valid,"native kill packet settlement and practice");
        leave(subject);
        // A fresh disposable recipient sees the same authoritative packet
        // after the corpse is already gone. The fallback must leave no body.
        leave(A);join(A);
        expect(credit(*get(A),visit.paid[0],0.f,true) && !enemy(),
               "delayed guest receipt after corpse retirement");
    }
    void progression(int percent=0) {
        // Native settling over a complete alternating route. Keep an
        // independent pair of heroes across sites and feed the first half
        // of each population, then its boss. No save or combat bypass in
        // actual play is used to set levels.
        if(get(A)||get(B)||w.m_localPlayer){expect(false,"clean XP fixture");return;}
        const Record original=w.m_vigil->record;
        auto &r=w.m_vigil->record;
        r=Record{};
        s=0;subject=1303;k=0;
        join(A);join(B);
        auto &a=*get(A),&b=*get(B);
        a.m_entityData.xp=0;b.m_entityData.xp=19;
        auto *body=corpse(subject,tag(0,Boss),RaceHumanMale);
        auto give=[&](int n,Creature &p,float bonus=0.f) {
            auto &e=body->m_entityData;
            e.questZone[2]=tag(s,n);
            e.level=sites[s].level+(n==Boss);
            KillPacket packet{p.m_id,subject,e.race,experience(w,e.questZone[2],p)};
            return credit(p,packet,bonus);
        };
        for(int i:route) {
            if(percent && !((i>=0 && i<=7) || (i>=9 && i<=15) || i==20))continue;
            s=i;k=kind(tag(i,hasBoss(i)?Boss:1));
            for(int link=0;link<shortcut;++link)if(links[link].b==i)r.gates|=bit(link);
            const int entered=a.m_entityData.level;
            int count=0;
            for(int n=1;n<=LastRegularSlot;++n)if(foe(tag(i,n)))++count;
            const int posts=(count*(percent?percent:50)+99)/100;
            int remaining=posts;
            bool valid=true;
            for(int n=1;n<=LastRegularSlot && remaining;++n)if(foe(tag(i,n))) {
                valid&=give(n,a);valid&=give(n,b);--remaining;
                r.dead[i]|=bit(n);
            }
            if(foe(tag(i,Boss))) {
                valid&=give(Boss,a);valid&=give(Boss,b);
                r.bosses|=bit(i);
            }
            if(percent)log<<"DIRECT percent="<<percent<<" ";
            else log<<"PROGRESS ";
            log<<"site="<<i<<" entered="<<entered<<" advised="<<sites[i].level
               <<" regulars="<<posts<<" after="<<a.m_entityData.level<<","<<a.m_entityData.xp
               <<" veteran="<<b.m_entityData.level<<","<<b.m_entityData.xp<<std::endl;
            const bool routePace=percent?(i!=20 || (entered>=38 && entered<=40)):
                                        entered+3>=sites[i].level && entered<=sites[i].level+6;
            expect(valid && remaining==0 && routePace &&
                   b.m_entityData.level==83 && b.m_entityData.xp==19,
                   percent?"direct throne XP and veteran carry":"alternating native XP and veteran carry");
        }
        if(percent) {
            leave(subject);leave(A);leave(B);r=original;
            return;
        }
        expect(a.m_entityData.level>=sites[29].level-2 && a.m_entityData.level<=cap(w),"fresh alternating completion level");

        // Exact ahead-of-district breaks, a native experience bonus, and
        // crossing the current ceiling while already carrying XP.
        s=4;k=4;r=Record{};r.gates=(1u<<Roads)-1u;
        r.bosses=bit(0)|bit(2)|bit(3);
        bool slopes=true;
        for(int d:{-1,0,1,2,3,5,6}) {
            a.m_entityData.level=sites[s].level+d;a.m_entityData.xp=0;
            const float factor=d<0?1.55f:d==0?1.f:d<=2?.72f:d<=5?.25f:0.f;
            const int projected=int(a.maxExperience()*.81f*factor+.5f);
            const int amount=experience(w,tag(s,Boss),a);
            slopes&=amount==projected && give(Boss,a,.1f);
            log<<"PACE gap="<<d<<" xp="<<amount<<" expected="<<projected<<std::endl;
        }
        expect(slopes,"level-gap awards and native ten percent XP bonus");
        r=Record{};s=0;k=0;
        auto &e=a.m_entityData;e.level=cap(w)-1;e.xp=a.maxExperience()-1;
        expect(give(Boss,a) && e.level==5 && e.xp==0,"crossing ceiling drops excess");
        e.xp=17;
        expect(!experience(w,tag(s,Boss),a) && give(Boss,a) && e.level==5 && e.xp==17,
               "at ceiling preserves imported partial level");
        r.bosses=bit(0);r.gates=bit(0);s=1;k=36;
        expect(give(1,a) && e.level==5 && e.xp>17,"new road opens next level");
        leave(subject);leave(A);leave(B);r=original;
    }
    bool fire(Zone &z) {
        for(int i=0;i<int(z.m_objects.size());++i) {
            auto &o=z.m_objects[i];if(o.unused38!=tag(s,Flame))continue;
            Interaction q;q.type=InteractionUseObject;q.homeRevision=Request;
            q.position={z.m_position[0],z.m_position[1],i};
            stand(B,o.position+Point(0,2,0));
            get(B)->m_interactions.push_back(q);
            tick();return true;
        }
        return false;
    }
    void isolated(Zone &z,Spawn &post,float radius) {
        tagForVisit=post.questZone[2];k=kind(tagForVisit);subject=post.creatureId;
        visit=Visit{};
        log<<"SOLO kind="<<k<<" slot="<<slot(tagForVisit)<<std::endl;
        const unsigned bosses=w.m_vigil->record.bosses;
        join(B);stand(B,camp(s));
        post.spawnRadius=radius;frames(780);
        expect(!enemy() || enemy()->m_aggro.empty(),"unprovoked camp approach is safe");
        join(A);
        stand(A,post.position+Point(0,4,0));
        const auto center=post.position+Point(0,0,post.appearance.size[2]*.5f+.1f);
        expect(approach(center,A,post.appearance.size[0]*.5f+2.35f),"single fighter approach");
        frames(160);
        if(enemy())nearby(*enemy(),A);
        frames(240);
        if(!enemy()){expect(false,"single opponent spawned");}
        else if(k==37) {
            auto &c=*enemy();
            bool guarded=false;
            for(int i=0;i<175 && enemy();++i) {
                fight::Sample frame;
                if(fight::sample(c,frame) && frame.move==fight::Brace && frame.elapsed>=360 &&
                   c.isBlocking() && c.m_entityData.blockPower>0.f && !combat_moves::perfectBlock(w,c)) {
                    guarded=true;break;
                }
                tick();
            }
            const auto &e=c.m_entityData;
            const float before=e.hp;
            ServerUpdates attack;
            std::set<Zone *> changed;
            if(guarded)w.attackCreature(&c,get(A),c.attackPower()*2.45f,false,false,0.f,e.position,Vec(0,0,0),
                                       &attack,&changed,false,AbilityRightSlash,nullptr,true);
            int blocks=0,chip=0;float reported=0.f;
            for(const auto &h:attack.hits)if(h.targetId==subject) {
                blocks+=h.hitType==HitTypeBlock;
                if(h.hitType==HitTypeDamage && h.damage>0){++chip;reported+=h.damage;}
            }
            expect(guarded && blocks==1 && chip==1 && std::abs(before-e.hp-reported)<.002f &&
                   e.blockPower<=0.f,"heavy strike sends one block and one real chip");
            tick();tick();
            if(enemy())log<<"STANCE kind="<<k<<" phase=1 host="<<int(e.buildingModel)
                <<" guest="<<int(visit.second.guest.buildingModel)<<" progress="<<int(e.interactionState)
                <<" incoming="<<int(HitTypeBlock)<<" blocks="<<blocks<<" chips="<<chip<<std::endl;
            expect(guarded && enemy() && Pose(e.buildingModel)==Pose::Recoil &&
                   Pose(visit.second.guest.buildingModel)==Pose::Recoil,"shield break and replicated recoil");
            frames(820);
            criticalPublication(false);
        }
        if(enemy()) {
            const unsigned rests=w.m_vigil->record.rests;
            const bool request=fire(z);
            expect(request && visit.veto && !visit.rested && w.m_vigil->record.rests==rests && enemy() &&
                   enemy()->m_aggro.count(A) && !enemy()->m_aggro.count(B),"bystander cannot rest during ordinary combat");
            if(k==62 && enemy()) {
                // Ensure a burst stopped by a transformation cannot leave
                // the fire available or give credit to a nonparticipant.
                const float hp=enemy()->maxHP()*fight::boundary(k,1)*.01f;
                tick(A,1.e6f);
                const bool floor=enemy() && std::abs(enemy()->m_entityData.hp-hp)<.003f;
                for(int i=0;i<18 && enemy() && Pose(enemy()->m_entityData.buildingModel)!=Pose::Transform;++i)
                    tick(A,1.e6f);
                expect(floor && enemy() && Pose(enemy()->m_entityData.buildingModel)==Pose::Transform,
                       "single burst reaches transform");
                const int n=visit.accepted[0];int protectedMs=0;
                while(enemy() && Pose(enemy()->m_entityData.buildingModel)==Pose::Transform && protectedMs<1280) {
                    tick(A,1.e6f);protectedMs+=dt;
                }
                log<<"TRANSFORM kind="<<k<<" ms="<<protectedMs<<" unexpected="<<(visit.accepted[0]-n)<<std::endl;
                expect(enemy() && visit.accepted[0]==n && protectedMs>=800 && protectedMs<=1000,
                       "transformation refuses a second number");
            }
            for(int i=0;i<32 && enemy() && enemy()->m_entityData.hp>0;++i)tick(A,1.e6f);
            frames(1240);
            expect(slain(w,tagForVisit) && !enemy() && visit.precise && visit.rewards[0]==1 &&
                   visit.xp[0]>0 && !visit.rewards[1] && !visit.xp[1],"only one participating fighter earns credit");
            log<<"SOLO_RESULT kind="<<k<<" counts="<<visit.rewards[0]<<","<<visit.rewards[1]
               <<" xp="<<visit.xp[0]<<","<<visit.xp[1]<<std::endl;
            if(get(A))stand(A,camp(s));
            expect(fire(z) && visit.rested && !slain(w,tagForVisit) &&
                   bosses==w.m_vigil->record.bosses,"rest unlocks ordinary posts and preserves bosses");
            stand(A,post.position+Point(0,4,0));frames(440);
            expect(enemy() && enemy()->m_entityData.hp>0 && enemy()->m_fightingPlayers.empty() &&
                   !enemy()->m_entityData.extraAttackers && bosses==w.m_vigil->record.bosses,
                   "cleared soldier respawns after a legitimate rest");
        }
        post.spawnRadius=0;leave(A);leave(B);w.resetCreatures();w.m_projectiles.clear();
    }
    // Controlled deliveries at the independent specialist post. Leave both
    // the smoke/aid test and the traveler's persistent forge order untouched.
    void deliveries(Creature &caster,Creature &hero) {
        using affinity::Type;
        auto &session=w.m_vigil->party[hero.m_id];
        auto &bag=session.book.bag;
        const auto savedBag=bag;
        const int red=session.boost[goods::RedPellet],blue=session.boost[goods::BluePellet];
        const int embered=session.ember;
        auto &e=hero.m_entityData;
        const auto gear=e.equipment;
        const auto job=e.classType;
        const auto ability=e.currentAbility;
        auto &a=caster.m_entityData;
        const int prior=a.xp;
        session.ember=0;
        session.boost[goods::BluePellet]=2000;session.boost[goods::RedPellet]=0;
        a.xp=fight::Wait;
        float blueHit=100.f,redHit=100.f,ordinary=100.f,inner=100.f;
        {
            const affinity::Origin bolt(&caster,&hero,fight::Hex);
            affinity::incoming(w,hero,caster,blueHit);
            a.xp=fight::Slash;
            session.boost[goods::BluePellet]=0;session.boost[goods::RedPellet]=2000;
            {
                const affinity::Origin burn(&caster,&hero,fight::Flame);
                affinity::incoming(w,hero,caster,redHit);
            }
            // After the nesting, Blue still protects from the first bolt.
            session.boost[goods::BluePellet]=2000;session.boost[goods::RedPellet]=0;
            affinity::incoming(w,hero,caster,inner);
        }
        affinity::incoming(w,hero,caster,ordinary);
        const bool wards=std::abs(blueHit-78.f)<.001f && std::abs(redHit-78.f)<.001f &&
            std::abs(inner-78.f)<.001f && std::abs(ordinary-100.f)<.001f;
        expect(wards,"late magic and burning floor retain their wards across new gestures");
        a.xp=prior;session.ember=embered;
        session.boost[goods::RedPellet]=red;session.boost[goods::BluePellet]=blue;

        auto &right=e.equipment.weaponRight,&left=e.equipment.weaponLeft;
        const auto order=[&](Item &item,int index,int gem,int id) {
            item=Item();item.category=ItemCategoryWeapon;item.id=static_cast<unsigned char>(id);
            item.level=5;item.material=ItemMaterialIron;item.modifier=0x3456+index;
            auto &work=bag.work[index];
            work=smith::identity(item);work.gem=static_cast<unsigned char>(gem);
            work.rank=1;work.count=4;
            for(int j=0;j<4;++j)work.xyz[j][2]=static_cast<signed char>(j+1);
            smith::apply(item,work);
        };
        Readback entity;
        e.currentAbility=AbilityRightDaggerPierce;
        order(right,0,goods::Crystal,WeaponDagger);
        entity.observe(w,hero,true);
        order(left,1,goods::Lightning,WeaponDagger);
        e.currentAbility=AbilityLeftDaggerPierce;
        entity.observe(w,hero,false);
        const bool mirrored=entity.good && !(entity.guest.equipment!=e.equipment) &&
            right.spiritCount==4 && left.spiritCount==4 &&
            entity.guest.currentAbility==AbilityLeftDaggerPierce;
        const auto resolve=[&](int skill) {
            float raw=100.f;
            const affinity::Origin use(&hero,&caster,-1,skill);
            return affinity::outgoing(w,caster,&hero,raw);
        };
        const auto main=resolve(AbilityRightDaggerPierce);
        const auto off=resolve(AbilityLeftDaggerPierce);
        float raw=100.f;
        const auto replicated=affinity::outgoing(w,caster,&hero,raw);
        left=Item();
        const auto single=resolve(AbilityLeftSlash);
        order(left,1,goods::Lightning,WeaponShield);
        e.currentAbility=AbilityShieldAttack;
        const bool shield=affinity::native(hero)==Type::Strike &&
            resolve(AbilityShieldAttack).element==Type::Lightning && resolve(AbilityBlockJab).element==Type::Magic;
        const bool hands=main.element==Type::Magic && off.element==Type::Lightning &&
            main.share==.65f && off.share==.60f && replicated.element==off.element &&
            single.element==main.element && shield;
        expect(mirrored && hands,"right and offhand forge orders survive the native gear delta");

        // Exercise the same receiver used for signed owner requests. A
        // later animation may not rewrite a live bolt or retain its tag.
        e.classType=ClassMage;
        order(right,0,goods::Crystal,WeaponBracelet);
        order(left,1,goods::Lightning,WeaponBracelet);
        e.currentAbility=AbilityFirebolt;
        affinity::CastTrace receiver;
        receiver.launch(hero,500);
        BulletPacket spell;
        spell.projectileType=ProjectileMagic;affinity::markLeft(spell);
        e.currentAbility=AbilityBraceletFirebolt;
        HitPacket request;request.damage=40.f;request.attackerId=hero.m_id;request.targetId=caster.m_id;
        const int mark=affinity::hand(hero,&spell,AbilityNone);
        request.supportRayLight=affinity::handFlag(mark);
        receiver.receive(request,hero,1250);
        const int held=affinity::takeHand(request);
        const bool pending=!request.supportRayLight && held==AbilityFirebolt &&
            resolve(held).element==Type::Lightning;
        request.supportRayLight=affinity::handFlag(mark);
        receiver.receive(request,hero,5501);
        const int stale=affinity::takeHand(request);
        const bool expired=!request.supportRayLight && stale==AbilityBraceletFirebolt &&
            resolve(stale).element==Type::Magic;
        request.supportRayLight=1;receiver.receive(request,hero,1250);
        const bool lamp=affinity::takeHand(request)==AbilityNone && request.supportRayLight==1;
        expect(pending && expired && lamp,"paired magic keeps its cast hand and clears request metadata");
        log<<"DELIVERY kind="<<k<<" spell="<<blueHit<<" floor="<<redHit<<" nested="<<inner
           <<" normal="<<ordinary<<" hands="<<hands<<" mirror="<<mirrored<<" shield="<<shield
           <<" pending="<<pending<<" expired="<<expired<<" lamp="<<lamp<<std::endl;
        bag=savedBag;e.classType=job;e.currentAbility=ability;e.equipment=gear;
    }
    // One post remains alive through a smoke veil, genuine aid, a guest
    // disconnect and slot reuse, then a pet attack and the finishing blow.
    void specialists(Spawn &post,float radius) {
        tagForVisit=post.questZone[2];subject=post.creatureId;k=kind(tagForVisit);
        visit=Visit{};
        join(A);stand(A,post.position+Point(0,4,0));
        post.spawnRadius=radius;frames(160);
        if(!enemy())expect(false,"specialist post present");
        else {
            constexpr long long guest=1304,petId=-1305;
            auto &c=*enemy(),&rogue=*get(A);
            nearby(c,A);join(B);nearby(c,B);
            rogue.m_entityData.classType=ClassRogue;
            rogue.m_entityData.equipment.weaponRight=rogue.m_entityData.equipment.weaponLeft=starter::piece(starter::BoneKnife);
            deliveries(c,rogue);
            Creature::Buff veil;
            veil.type=smoke_cover::Veil;veil.sourceId=A;veil.timeRemaining=800;
            rogue.setBuff(veil);
            std::set<Zone *> changed;
            ServerUpdates out;
            const auto max=c.maxHP();
            const auto strike=[&](long long source,long long victim,float damage) {
                HitPacket h;
                h.attackerId=source;h.targetId=victim;h.damage=damage;
                h.position=get(victim)->m_entityData.position;
                w.applyHit(h,&out,&changed);
            };
            strike(A,subject,max*.05f);
            expect(smoke_cover::hidden(rogue) && c.m_fightingPlayers.count(A) && !c.m_aggro.count(A),
                   "smoke conceals threat without removing earned credit");
            auto *mage=get(B);
            mage->m_entityData.specialization=SpecializationWater;
            rogue.m_entityData.hp=rogue.maxHP();
            strike(B,A,-1.f);
            expect(!c.m_fightingPlayers.count(B),"overhealing gives no participation");
            rogue.m_entityData.hp*=.75f;
            strike(B,A,-1.f);
            expect(c.m_fightingPlayers.count(B),"water mage healing a wounded fighter participates");
            Creature::Buff toxin;
            toxin.type=BuffPoisoned;toxin.sourceId=B;toxin.strength=1.f;toxin.timeRemaining=2000;
            c.setBuff(toxin);
            BulletPacket pending;
            pending.ownerId=B;
            w.m_projectiles.push_back(pending);
            const bool pendingVenom=c.findBuff(BuffPoisoned)!=nullptr;
            leave(B);join(B);nearby(c,B);
            c.m_aggro[B]=1.f;
            expect(!c.m_fightingPlayers.count(B) && pendingVenom && !c.findBuff(BuffPoisoned) &&
                   std::none_of(w.m_projectiles.begin(),w.m_projectiles.end(),[](const auto &shot){return shot.ownerId==B;}),
                   "reassigned guest slot inherits no contribution, poison or flight");
            join(guest);nearby(c,guest);
            auto *ranger=get(guest);
            ranger->m_entityData.classType=ClassRanger;
            ranger->m_entityData.equipment.weaponRight=starter::piece(starter::SaplingBow);
            // Compare the originating client with a spectator simulating
            // the same arrow. No world ticks, routing or clocks are changed.
            auto observe=[&](Creature *viewer) {
                w.m_client=true;w.setLocalPlayer(viewer);
                BulletPacket arrow;
                arrow.ownerId=guest;arrow.position=c.m_entityData.position;
                arrow.damage=max;arrow.velocity=Vec(0,20,0);
                ServerUpdates local;
                w.attackCreature(&c,ranger,max,false,false,0.f,arrow.position,Vec(0,0,0),
                                 &local,&changed,false,AbilityNone,&arrow,false);
                w.setLocalPlayer(nullptr);w.m_client=false;
                return std::count_if(local.hits.begin(),local.hits.end(),[&](const auto &h){
                    return h.attackerId==guest && h.targetId==subject && h.damage>0.f;
                });
            };
            const float before=c.m_entityData.hp;
            expect(observe(ranger)==1 && !observe(&rogue) && c.m_entityData.hp==before,
                   "only the arrow owner emits a request and neither client changes health");
            auto *pet=new Creature(petId);
            auto &e=pet->m_entityData;
            e.hostilityType=HostilityPet;e.race=RaceTurtle;e.ownerId=guest;
            fillAppearance(e.race,e.appearance,nullptr);
            e.position=e.origin=ranger->m_entityData.position;e.hp=pet->maxHP();
            w.m_creatures[petId]=pet;
            strike(petId,subject,max*.05f);
            expect(!c.m_fightingPlayers.count(guest),"unattached pet cannot claim credit");
            ranger->m_companionId=petId;
            strike(petId,subject,max*.05f);
            expect(c.m_fightingPlayers.count(guest) && !c.m_fightingPlayers.count(petId) &&
                   c.m_entityData.extraAttackers==1,"pet claims a single place for its owner");
            for(int i=0;i<3 && c.m_entityData.hp>0.f;++i)strike(A,subject,max*3.f);
            int paid=0,hidden=0,owner=0;
            for(const auto &msg:out.kills)if(msg.targetId==subject) {
                ++paid;hidden+=msg.killerId==A;owner+=msg.killerId==guest;
            }
            expect(slain(w,tagForVisit) && paid==2 && hidden==1 && owner==1,
                   "only hidden finisher and active pet owner receive one kill each");
            log<<"SPECIALISTS kind="<<k<<" paid="<<paid<<" rogue="<<hidden<<" owner="<<owner<<std::endl;
            ranger->m_companionId=0;leave(petId);leave(guest);leave(B);
        }
        post.spawnRadius=0;leave(A);w.resetCreatures();w.m_projectiles.clear();
    }
    // A complete group rehearsal is independent of the isolated principal
    // trials. Observe simultaneous companions on both sides of every cut.
    void group(const std::vector<std::pair<Spawn *,float>> &actors) {
        std::vector<Spawn *> members;
        Spawn *chief=nullptr;
        for(const auto &p:actors) {
            const int t=p.first->questZone[2];
            if(principal(t))chief=p.first;
            if(subordinate(t))members.push_back(p.first);
        }
        if(!chief || members.empty())return;
        for(const auto &p:actors)if(boss(p.first->questZone[2]))p.first->spawnRadius=p.second;
        const auto state=w.m_vigil->record;
        subject=chief->creatureId;k=s;visit=Visit{};
        join(A);join(B);
        stand(A,chief->position+Point(0,6,0));stand(B,chief->position+Point(0,-6,0));
        frames(340);
        auto strike=[&](Creature &target,long long source,float strength) {
            ServerUpdates out;std::set<Zone *> changed;
            HitPacket h;
            h.attackerId=source;h.targetId=target.m_id;h.damage=strength;
            h.position=target.m_entityData.position;
            w.applyHit(h,&out,&changed);
            float delta=0;
            for(const auto &p:out.hits)if(p.hitType==HitTypeDamage && p.targetId==subject)delta+=p.damage;
            return delta;
        };
        for(auto *p:members) {
            auto *body=get(p->creatureId);
            const bool visible=s==5 || s==19;
            expect(body && concealed(*body)!=visible && !strike(*body,A,60000.f),
                   "entrance companion visibility and immunity");
            if(visible)expect(body && enemy() && body->m_entityData.buildingModel==enemy()->m_entityData.buildingModel,
                              "opening companions follow lead pose");
        }
        frames(2220);
        for(int stage=1;stage<=fight::stages(s) && enemy();++stage) {
            if(stage>1) {
                for(int i=0;i<30 && enemy() && enemy()->m_entityData.speechExpression<stage;++i) {
                    strike(*enemy(),A,enemy()->maxHP()*2.f);
                    tick();
                }
                if(s==15 || s==5) {
                    frames(300);
                    for(auto *p:members) {
                        auto *body=get(p->creatureId);
                        expect(body && !concealed(*body) && Pose(body->m_entityData.buildingModel)==Pose::Transform &&
                               !strike(*body,A,60000.f),"phase companions visible and protected during change");
                    }
                    frames(1350);
                } else frames(1650);
            }
            expect(enemy() && enemy()->m_entityData.speechExpression==stage,"shared phase advanced");
            if(!enemy())break;
            // Observe a complete attack cycle. Mounted bodies source their
            // action from the principal's gesture rather than a second blow.
            using Array=std::array<int,fight::MoveCount>;
            Array needed[3]={};
            Readback wire[3];
            int previous[3]={-1,-1,-1},last[3]={-1,-1,-1};
            int work=0;
            for(int j=0;j<int(members.size());++j) {
                const int id=kind(members[j]->questZone[2]);
                if(!fight::allotted(id,stage) || id==169 || id==170)continue;
                for(const auto m:fight::patterns[id].open)if(m!=fight::Wait){++needed[j][m];++work;}
            }
            for(int n=0;n<860 && enemy() && (n<140 || work);++n) {
                if(n==70)leave(B);
                if(n==97) {
                    join(B);nearby(*enemy(),B);
                    expect(phase(w.m_vigil->phases,s)==stage && !enemy()->m_fightingPlayers.count(B),
                           "group reconnect preserves encounter and clears old participant");
                }
                for(int j=0;j<int(members.size());++j) {
                    auto *p=members[j];const int id=kind(p->questZone[2]);
                    auto *body=get(p->creatureId);
                    if(!body)continue;
                    wire[j].observe(w,*body,n==0 || n==97);
                    if(concealed(*body) || !fight::allotted(id,stage) || id==169 || id==170)continue;
                    fight::Sample sample;
                    if(!fight::sample(*body,sample))continue;
                    const auto m=sample.move;
                    if(m==fight::Wait && n%6==j*2) {
                        nearby(*body,A);if(get(B))nearby(*body,B);
                    }
                    if(m!=fight::Wait && (int(m)!=previous[j] || sample.elapsed<last[j])) {
                        log<<"SUPPORT_ACTION kind="<<id<<" phase="<<stage<<" move="<<action[m]
                           <<" focus="<<sample.focus<<" wind_ms="<<sample.wind
                           <<" rest_ms="<<sample.rest<<" span="<<wire[j].guest.manaCubeCount
                           <<" guest="<<wire[j].guest.xp<<std::endl;
                        if(needed[j][m]){--needed[j][m];--work;}
                    }
                    previous[j]=m;last[j]=sample.elapsed;
                }
                tick();
            }
            for(int j=0;j<int(members.size()) && enemy();++j) {
                const int t=members[j]->questZone[2];
                k=kind(t);
                auto *body=get(members[j]->creatureId);
                const bool enabled=fight::allotted(k,stage);
                expect(body && concealed(*body)!=enabled && wire[j].good && wire[j].snapshots>0,
                       "subsidiary visibility and guest snapshot");
                if(!body || !enabled)continue;
                seen[k]=true;
                const bool linked=k==169 || k==170;
                auto &e=body->m_entityData;
                const Vec delta(e.position-enemy()->m_entityData.position);
                if(linked)expect(std::hypot(delta[0],delta[1])<3.f,"linked bodies stay together");
                const bool acted=std::none_of(needed[j].begin(),needed[j].end(),[](int count){return count>0;});
                expect(acted,"subsidiary move list observed");
                nearby(*body,B);
                const auto hp=enemy()->m_entityData.hp,full=enemy()->maxHP();
                const float accepted=strike(*body,B,full*.008f);
                const float loss=hp*enemy()->maxHP()/full-enemy()->m_entityData.hp;
                expect(accepted>0.f && std::abs(loss-accepted)<.01f && enemy()->m_fightingPlayers.count(B) &&
                       !experience(w,t,*get(B)) && !slain(w,t),"shared injury with no companion kill or XP");
                log<<"SUPPORT site="<<s<<" kind="<<k<<" phase="<<stage<<" linked="<<linked
                   <<" samples="<<wire[j].snapshots<<" accepted="<<accepted<<" loss="<<loss<<std::endl;
            }
            k=s;
        }
        withdraw();frames(6100);
        bool clean=enemy() && !phase(w.m_vigil->phases,s) && enemy()->m_fightingPlayers.empty();
        for(auto *p:members)if(auto *c=get(p->creatureId))clean&=concealed(*c);
        expect(clean,"wipe clears entire group and shared participants");
        leave(A);leave(B);w.resetCreatures();w.m_projectiles.clear();
        for(const auto &p:actors)p.first->spawnRadius=0;
        w.m_vigil->record=state;
        w.m_vigil->phases&=~(std::uint64_t(3)<<(s*2));
        w.m_vigil->grace[s]=w.m_vigil->director[s]=w.m_vigil->scene[s]=0;
    }
    // Assisted checks for optional boss openings. Use serialized-style
    // hits against the actual host resolver. The separate duels below never
    // inject damage or placements into a live fight.
    void opening(Spawn &post,float radius) {
        if(s!=5 && s!=7 && s!=12 && s!=18 && s!=23 && s!=28)return;
        auto &v=*w.m_vigil;
        const auto original=v.record;
        const auto flags=v.phases;
        v.record.bosses&=~bit(s);
        v.phases&=~(std::uint64_t(3)<<(s*2));
        subject=post.creatureId;tagForVisit=post.questZone[2];k=s;visit=Visit{};
        join(A);stand(A,post.position+Point(0,4,0));
        post.spawnRadius=radius;
        if(s==7 || s==23 || s==28) {
            const unsigned key=s==7?Chalice:s==23?Winch:Bridge;
            v.record.story&=~key;
            frames(320);tick(A,3.e5f);
            expect(enemy() && concealed(*enemy()) && !phase(v.phases,s) && !visit.accepted[0],
                   "sleeping principal ignores premature attacks");
            v.record.story|=key;
        }
        frames(2510);
        const int target=(s==5 || s==23 || s==28)?2:1;
        for(int i=0;i<24 && enemy() && enemy()->m_entityData.speechExpression<target;++i)
            tick(A,enemy()->maxHP()*2.f);
        if(target==2)frames(1570);
        if(s==28)for(int i=0;i<24 && enemy() && enemy()->m_entityData.hp>enemy()->maxHP()*.211f;++i)
            tick(A,enemy()->maxHP()*.057f);
        bool found=false,responded=false;
        float dealt=0.f;
        int beat=-1;
        for(int i=0;i<560 && enemy();++i) {
            auto &c=*enemy();const auto &e=c.m_entityData;
            fight::Sample frame;
            if(!fight::sample(c,frame))break;
            const auto move=frame.move;
            if(move==fight::Wait)nearby(c,A);
            const bool recover=frame.elapsed>=frame.wind && fight::motion[move].power>0.f;
            const bool winding=frame.elapsed>=185 && frame.elapsed<frame.wind;
            if(!(s==5?move==fight::Eclipse && winding:
                 s==7?move==fight::Hook && winding:
                 s==23?move==fight::Hallow && winding:
                 s==18?move==fight::Flame:recover)){tick();continue;}
            found=true;beat=frame.elapsed;
            auto &hero=get(A)->m_entityData;
            Vec face=e.attackRotation;face[2]=0;
            if(face.squaredLength()<.001f)face={0,1,0};else face.normalize();
            if(s==7)face=Vec(-face[1],face[0],0);
            const auto where=e.position+Point(face*(e.appearance.size[0]*.5f+2.5f));
            stand(A,Point(where[0],where[1],Fixed(sites[s].z)));
            const float before=e.hp;
            if(s==18) {
                const float groundHit=wound(w,c,get(A),3.f);
                hero.position[2]+=Fixed(5);
                const float rising=wound(w,c,get(A),3.f);
                hero.velocity[2]=-3.f;
                dealt=wound(w,c,get(A),3.f);
                responded=rising==groundHit && groundHit<before && dealt==before;
            } else {
                ServerUpdates out;
                std::set<Zone *> zones;
                HitPacket h;h.attackerId=A;h.targetId=subject;h.powered=s==12?1:0;
                h.position=e.position;h.damage=c.maxHP()*(s==28?.008f:s==12?.015f:.07f);
                w.applyHit(h,&out,&zones);dealt=before-e.hp;
                fight::Sample result;
                responded=dealt>0.f && fight::sample(c,result) && result.move==fight::Stagger &&
                    result.wind>=(s==28?2000:s==12?1200:800) && e.hp>0.f;
            }
            break;
        }
        log<<"OPENING site="<<s<<" found="<<found<<" response="<<responded
           <<" offset_ms="<<beat<<" damage="<<dealt<<std::endl;
        expect(found && responded,"signature counter window");
        post.spawnRadius=0;leave(A);w.resetCreatures();w.m_projectiles.clear();
        v.record=original;v.phases=flags;
        v.grace[s]=v.director[s]=v.scene[s]=0;
    }
    // Isolated traveler, retained across the Shrine, Archives and Kiln. Claim
    // one real shard, reinforcement and boss coffer. Keep the first roll,
    // including shield rewards, apart from the controlled same-family trial.
    static constexpr unsigned char pilgrim=49;
    Item archiveWeapon,archiveArmor;
    int archiveFlasks=0;
    bool request(Creature &hero,int index,int code,Notice expected,ServerUpdates &out,Zone *room=nullptr) {
        Interaction q;
        q.type=expected==Reinforced?InteractionTalk:InteractionUseObject;
        q.homeRevision=code;
        const auto &at=hero.m_entityData.position;
        q.position={room?room->m_position[0]:int(at[0])/256,room?room->m_position[1]:int(at[1])/256,index};
        std::set<Zone *> changed;
        interact(w,hero,q,out,changed);
        int receipts=0;
        for(const auto &p:out.scarPassages)
            if(p.reply==Receipt+expected && p.player==A && p.layer==s)++receipts;
        return receipts==1;
    }
    void provisions(Zone &z) {
        join(A);
        auto &hero=*get(A);
        hero.m_legacySeal.fill(pilgrim);
        if(s==15)hero.m_entityData.level=38;
        hero.m_entityData.hp=hero.maxHP();
        const int fixtureTag=tag(s,s==1?Shard:Coffer);
        ServerUpdates gear;
        bool claimed=false;
        for(int j=0;j<int(z.m_objects.size());++j) {
            const auto &o=z.m_objects[j];
            if(o.unused38!=fixtureTag)continue;
            stand(A,o.position+Point(0,2,0));
            claimed=request(hero,j,Request,s==1?Found:Remember,gear,&z);
            break;
        }
        if(s==1) {
            bool reinforced=false;
            auto *forge=ownerOf(tag(1,Andre),true);
            for(int j=0;forge && j<int(forge->m_spawns.size());++j) {
                auto *smith=forge->m_spawns[j];
                if(smith->questZone[2]!=tag(1,Andre))continue;
                smith->spawnRadius=72;
                stand(A,smith->position+Point(0,2,0));
                hero.m_fallStartHeight=float(hero.m_entityData.position[2]);
                frames(480);
                ServerUpdates receipt;
                reinforced=request(hero,j,Request+1,Reinforced,receipt,forge);
                smith->spawnRadius=0;
                break;
            }
            const auto &book=w.m_vigil->party[A].book;
            archiveFlasks=int(book.charges);
            log<<"SUPPLY site=1 shard="<<claimed<<" reinforced="<<reinforced
               <<" upgrades="<<book.upgrades<<" flasks="<<archiveFlasks<<std::endl;
            expect(claimed && reinforced && book.upgrades==1 && archiveFlasks==4,
                   "actual shard earns one reinforcement at the smith");
        } else {
            for(const auto &p:gear.pickedUpItems)if(p.creatureId==A) {
                if(p.item.category==ItemCategoryWeapon)archiveWeapon=p.item;
                else archiveArmor=p.item;
            }
            const auto &b=w.m_vigil->party[A].book;
            log<<"SUPPLY site=15 coffer="<<claimed<<" count="<<gear.pickedUpItems.size()
               <<" weapon="<<int(archiveWeapon.id)<<" armor="<<int(archiveArmor.category)
               <<" level="<<archiveWeapon.level<<","<<archiveArmor.level
               <<" flasks="<<b.charges<<" chunks="<<int(b.bag.quantity[goods::Chunk])<<std::endl;
            expect(claimed && gear.pickedUpItems.size()==2 && archiveWeapon.level==38 &&
                   archiveArmor.level==38 && archiveWeapon.rarity==ItemRarityPurple &&
                   archiveArmor.rarity==ItemRarityBlue && b.charges==4 && b.upgrades==1 &&
                   (b.honors&bit(15)) && (b.chests&bit(15)) && b.bag.quantity[goods::Chunk]==2,
                   "one actual Archives coffer pays an upgraded visitor blue armor and a purple weapon");
        }
        leave(A);w.resetCreatures();w.m_projectiles.clear();
    }
    enum Supply { Standard,Matched,Claimed,FieldGear,Maneuver };
    // A separate, real-time simulation of native class primaries.
    // Press and heavy-roll runs remain unassisted. The deliberate policy
    // can circle during windups and drink three native life potions, or
    // spend a charge through the host on the reinforced-flask run.
    void duel(Spawn &post,float radius,bool react,int roleClass=ClassWarrior,int kit=0,
              bool deliberate=false,int directedLevel=0,Supply supply=Standard) {
        auto &v=*w.m_vigil;
        const auto original=v.record;
        const auto priorPhases=v.phases;
        v.record.bosses&=~bit(s);
        if(s==2)vordtArrival(v.record,true); // Door crossing is checked separately, above.
        v.phases&=~(std::uint64_t(3)<<(2*s));
        v.grace[s]=v.director[s]=v.scene[s]=0;
        tagForVisit=post.questZone[2];subject=post.creatureId;k=kind(tagForVisit);
        visit=Visit{};
        join(A);
        auto &hero=*get(A);
        if(!hero.m_playerData)hero.m_playerData=new Creature::PlayerData;
        hero.m_inventory.m_inventoryTabs.resize(InventoryTabCount);
        auto &e=hero.m_entityData;
        e.equipment=Equipment();
        e.classType=roleClass;
        if(directedLevel)e.level=directedLevel;
        const bool maneuver=supply==Maneuver;
        const bool earned=supply==Claimed,late=supply==FieldGear || maneuver;
        if(earned)hero.m_legacySeal.fill(pilgrim);
        const int startLevel=e.level;
        const bool ranged=roleClass==ClassMage || roleClass==ClassRanger;
        if(!s) {
            const starter::Loadout *options=nullptr;
            starter::loadouts(roleClass,options);
            e.equipment.weaponRight=starter::piece(options[kit].right);
            if(options[kit].left>=0)e.equipment.weaponLeft=starter::piece(options[kit].left);
        }
        else {
            // Same two-handed family as the new character with a found
            // blue weapon and two green pieces of iron armor at site level.
            auto dress=[&](Item &item,int category,int id,int rarity) {
                item.category=static_cast<unsigned char>(category);
                item.id=static_cast<unsigned char>(id);
                item.level=short(startLevel);item.material=ItemMaterialIron;
                item.rarity=static_cast<unsigned char>(rarity);
            };
            dress(e.equipment.weaponRight,ItemCategoryWeapon,WeaponGreatsword,
                  supply==Matched?ItemRarityPurple:ItemRarityBlue);
            dress(e.equipment.chest,ItemCategoryChest,0,supply==Matched?ItemRarityBlue:ItemRarityGreen);
            dress(e.equipment.feet,ItemCategoryFeet,0,ItemRarityGreen);
            if(late) {
                // A fixed late-game warrior kit. No specific coffer roll,
                // skill choices or character import is assumed by this run.
                auto &gear=e.equipment;
                dress(gear.weaponRight,ItemCategoryWeapon,WeaponGreatsword,ItemRarityYellow);
                dress(gear.chest,ItemCategoryChest,0,ItemRarityPurple);
                dress(gear.hands,ItemCategoryHands,0,ItemRarityBlue);
                dress(gear.shoulder,ItemCategoryShoulder,0,ItemRarityBlue);
                dress(gear.feet,ItemCategoryFeet,0,ItemRarityBlue);
            }
            if(earned) {
                auto &gear=e.equipment;
                if(archiveWeapon.id==WeaponShield) {
                    gear.weaponLeft=archiveWeapon;
                    dress(gear.weaponRight,ItemCategoryWeapon,WeaponSword,ItemRarityBlue);
                } else gear.weaponRight=archiveWeapon;
                Item *piece=nullptr;
                switch(archiveArmor.category) {
                case ItemCategoryHands:piece=&gear.hands;break;
                case ItemCategoryShoulder:piece=&gear.shoulder;break;
                case ItemCategoryFeet:piece=&gear.feet;break;
                case ItemCategoryChest:piece=&gear.chest;break;
                case ItemCategoryNeck:piece=&gear.neck;break;
                case ItemCategoryRing:piece=&gear.ringLeft;break;
                }
                if(piece)*piece=archiveArmor;
                const auto &weapon=archiveWeapon.id==WeaponShield?gear.weaponLeft:gear.weaponRight;
                const bool matched=piece && !(*piece!=archiveArmor) && !(weapon!=archiveWeapon);
                expect(matched,"both earned items in their exact equipment slots");
                log<<"EQUIPPED kind="<<k<<" weapon="<<int(weapon.id)
                   <<" armor="<<(piece?int(piece->category):-1)<<" exact="<<matched<<std::endl;
            }
        }
        e.hp=hero.maxHP();
        const float initial=e.hp;
        post.spawnRadius=radius;
        stand(A,post.position+Point(0,14,0));
        hero.m_fallStartHeight=float(e.position[2]);
        w.setLocalPlayer(&hero);
        constexpr int frame=20;
        int lastDrink=-4000,drinks=0,delivered=0,drinkSounds=0;
        const auto priorStrength=v.carried.bag.strength;
        const int reserve=earned?archiveFlasks:deliberate?3:0;
        int charges=reserve,lastHit=0,maxGap=0,rimMs=0,reachMs=0,readyMs=0,lockedMs=0;
        int rimRolls=0,prayers=0,interrupts=0;
        int ms=0,first=-1,firstTaken=-1,rolls=0,hits=0,taken=0,swings=0,heavy=0;
        int shortest=9999,longest=0,lastMove=-1,lastTime=-1,phaseCount=0;
        float hp=0,full=0,loss=0,received=0,peak=0,healing=0;
        int maxIdle=0,resets=0,fallSamples=0;
        float radiusPeak=0;
        bool precise=true,upper=false,lower=false,riding=false;
        // Extra fixed-gear comparison. Leave every original control intact.
        // Decisions are sampled more slowly than simulation or attack input.
        constexpr int cadence=100;
        int decisions=0,nextDecision=0,parries=0,caught=0,dashes=0,retreats=0;
        int lowMs=0,candidates=0,locked=0,unsafe=0,nearby=0,sipped=0,broken=0;
        bool holding=false,press=true,staminaOK=true;
        Vec steer(0.f,0.f,0.f);
        const float startingStamina=hero.m_stamina;
        float minimum=startingStamina,spent=0.f;
        while(ms<90000 && e.hp>0.f && !downed::isDowned(hero) && !defeated(w,s)) {
            auto *c=enemy();
            bool prayer=false;
            if(!c && ms>=1200)break;
            if(c) {
                const auto &b=c->m_entityData;
                hp=b.hp;full=c->maxHP();
                if(s==3) {
                    upper|=b.speechExpression==1 && !brokenCourt(v);
                    if(courtFalling(v))++fallSamples;
                    const float base=float(e.position[2])-e.appearance.size[2]*.5f;
                    riding|=courtFalling(v) && base>91 && base<121;
                    lower|=brokenCourt(v) && base<90 && b.speechExpression==2 &&
                           Pose(b.buildingModel)!=Pose::Transform;
                }
                phaseCount=(std::max)(phaseCount,int(b.speechExpression));
                Vec direction(b.position-e.position);
                direction[2]=0;
                float gap=std::sqrt(direction.squaredLength());
                if(gap>.005f)direction*=1.f/gap;
                else direction={0.f,-1.f,0.f};
                e.attackRotation=Vec(b.position-e.position);
                e.rotation[2]=std::atan2(-direction[0],direction[1])*57.29578f;
                e.binaryToggles.faceAim=true;
                const float edge=gap-b.appearance.size[0]*.5f;
                e.acceleration=direction*(edge>(ranged?8.f:1.55f)?80.f:0.f);
                bool commit=true;
                fight::Sample a;
                if(fight::sample(*c,a)) {
                    maxIdle=(std::max)(maxIdle,a.idleMs);
                    const float power=fight::motion[a.move].power;
                    const bool changed=lastMove!=a.move || lastTime>a.elapsed;
                    prayer=a.move==fight::Hallow && a.elapsed<a.wind;
                    if(prayer && changed)++prayers;
                    if(power>0 && changed) {
                        shortest=(std::min)(shortest,a.wind);
                        longest=(std::max)(longest,a.wind);
                        heavy+=power>=1.25f;
                    }
                    lastMove=a.move;lastTime=a.elapsed;
                    const int left=a.wind-a.elapsed;
                    const bool exposed=power>0 && edge<fight::motion[a.move].range+2.5f;
                    const bool flurry=a.move==fight::Maelstrom || a.move==fight::Flail || a.move==fight::Hail ||
                        a.move==fight::Rain || a.move==fight::Frenzy || a.move==fight::Ashfall;
                    const bool danger=exposed && (left>0 || (flurry && -left<fight::motion[a.move].rest-240));
                    Vec side(-direction[1],direction[0],0.f);
                    Vec offset(e.position-post.position);offset[2]=0;
                    const float fromCenter=offset.length();
                    radiusPeak=(std::max)(radiusPeak,fromCenter);
                    if(fromCenter>20.f)rimMs+=frame;
                    if(side.dot(offset)>0.f)side=-side;
                    if(maneuver) {
                        const bool low=e.hp<initial*.53f;
                        if(low)lowMs+=frame;
                        if(ms>=nextDecision) {
                            nextDecision=ms+cadence;++decisions;
                            // Only the currently displayed move and its progress
                            // byte inform this policy. No access to future attacks
                            // or exact elapsed/wind times for the decision.
                            const auto move=fight::Move(a.move);
                            const auto &motion=fight::motion[move];
                            const int shown=b.interactionState;
                            const bool attacking=motion.power>0.f && shown<160;
                            const bool threatened=attacking && edge<motion.range+1.f;
                            const bool barrage=flurry || move==fight::VolleyFire;
                            const bool follow=barrage && shown>=160 && shown<227;
                            const bool closeHit=threatened && !barrage && !fight::spell(move) &&
                                                (edge<4.1f || fight::travel(move));
                            const bool recent=threatened && shown>=160-(160*175)/(std::max)(200,motion.wind);
                            const bool needsDrink=low && charges>0 && ms-lastDrink>3800 && !holding;
                            const bool fixed=e.rollTime>0 || e.stunTime>0 || e.actionLockTime>0 ||
                                             hero.m_moves.dashMs>0 || e.currentAbility==AbilityParry;
                            const bool free=!fixed && !holding;
                            const bool clear=!threatened && !follow;
                            const float before=hero.m_stamina;
                            const int priorRoll=rolls,priorDash=dashes;
                            bool reacted=false;
                            if(free && recent && closeHit && combat_moves::startParry(w,hero)) {
                                ++parries;reacted=true;
                            } else if(free && recent && combat_moves::evadeLockMs(hero)<=0 &&
                                      (e.flags&((1<<CreatureFlagOnGround)|(1<<CreatureFlagInWater))) &&
                                      combat_moves::affords(hero.m_stamina,combat_moves::RollStamina)) {
                                Vec path=side;
                                if(!barrage && edge<4.f && !needsDrink)path=side*.6f+direction*.8f;
                                if(fromCenter>17.f) {
                                    ++rimRolls;
                                    if((offset+path*8.f).length()>26.f)path=side;
                                }
                                e.velocity=path*40.f+Vec(0,0,5);
                                e.rollTime=RollDurationMs;e.currentAbility=AbilityNone;
                                hero.m_stamina-=combat_moves::RollStamina;
                                hero.m_moves.evadeQueued=0;++rolls;reacted=true;
                            }
                            if(needsDrink) {
                                ++candidates;
                                if(!free || reacted || (e.currentAbility!=AbilityNone &&
                                    e.timeSinceAbility<hero.attackDuration()))++locked;
                                else if(!clear)++unsafe;
                                else if(edge<=3.f)++nearby;
                                else {
                                    // Same three L45 potions as the fixed gear
                                    // control. The host owns all healing ticks.
                                    Item drink;drink.category=ItemCategoryConsumable;
                                    drink.id=ConsumableLifePotion;drink.level=short(1+4*((startLevel-1)/4));
                                    e.actionItem=drink;e.currentAbility=AbilityDrink;e.timeSinceAbility=0;
                                    ++drinks;--charges;lastDrink=ms;holding=true;
                                }
                            }
                            const bool retreat=needsDrink && edge<=3.f && fromCenter<18.f;
                            const bool closeGap=!needsDrink && edge>6.f && edge<13.f &&
                                                hero.m_stamina>=.44f && (offset+direction*5.f).length()<25.f;
                            if(free && !holding && !reacted && clear && (retreat || closeGap)) {
                                const Vec dash=retreat?side*.6f-direction*.8f:direction;
                                if(combat_moves::startDash(w,hero,dash[0],dash[1],nullptr)) {
                                    ++dashes;if(retreat)++retreats;reacted=true;
                                }
                            }
                            const float debit=(rolls-priorRoll)*combat_moves::RollStamina+
                                             (dashes-priorDash)*combat_moves::DashStamina;
                            spent+=debit;
                            staminaOK&=std::isfinite(hero.m_stamina) &&
                                combat_moves::affords(before,debit) &&
                                std::abs((before-hero.m_stamina)-debit)<=combat_moves::StaminaSlack+.00001f;
                            steer=direction*(edge>1.55f?80.f:0.f);
                            if((holding || needsDrink) && edge<10.f)
                                steer=side*48.f-direction*60.f;
                            else if(barrage && (threatened || follow))
                                steer=side*70.f+direction*(edge>4.f?35.f:0.f);
                            else if(threatened && !closeHit && edge<4.f)steer=side*65.f;
                            if(fromCenter>21.f) {
                                const Vec radial=offset*(1.f/fromCenter);
                                steer-=radial*((std::max)(0.f,steer.dot(radial))+
                                               (std::min)(52.f,(fromCenter-21.f)*10.f));
                                if(steer.length()>80.f)steer*=80.f/steer.length();
                            }
                            press=!reacted && !holding && !needsDrink && !fixed && !recent;
                        }
                        e.acceleration=steer;commit=press;
                    } else if(deliberate) {
                        // Movement and attack choices use only the current
                        // tell and visible recovery. No forecast of the next move.
                        const bool thirsty=!prayer && charges>0 && e.hp<initial*.53f && ms-lastDrink>3800;
                        if(thirsty && !danger && e.currentAbility==AbilityNone && e.rollTime<=0 &&
                           e.stunTime<=0 && e.actionLockTime<=0 && edge>3.f) {
                            bool accepted=true;
                            if(earned) {
                                ServerUpdates receipt;
                                accepted=request(hero,0,Drink,Drank,receipt);
                                const auto &book=v.party[A].book;
                                expect(accepted && int(book.charges)==charges-1 && book.upgrades==1,
                                       "each drink spends one persisted reinforced charge");
                                // As in the client's Drank receipt, only switch
                                // the item and ability below. stopActions() would
                                // refill stamina and clear the player's counters.
                            }
                            if(accepted) {
                                Item flask;flask.category=ItemCategoryConsumable;flask.id=ConsumableLifePotion;
                                flask.level=short(earned?startLevel:1+4*((startLevel-1)/4));
                                if(earned) {
                                    flask.modifier=0x56474631u;
                                    v.sip=flask.cooldown();v.sipId=goods::Estus;
                                    v.carried.bag.strength=v.party[A].book.bag.strength;
                                }
                                e.actionItem=flask;e.currentAbility=AbilityDrink;e.timeSinceAbility=0;
                                ++drinks;--charges;
                            }
                            lastDrink=ms;
                        }
                        const bool quaff=e.currentAbility==AbilityDrink;
                        const bool guard=a.move==fight::Brace;
                        if((thirsty || quaff || (flurry && danger)) && edge<10.f && fromCenter<20.f)
                            e.acceleration=side*48.f-direction*60.f;
                        else if((danger || guard) && edge<5.f)e.acceleration=side*72.f+direction*(edge>2.f?24.f:0.f);
                        if(quaff || guard || (danger && left<220 && edge<6.f))commit=false;
                        // Pursue out to the foe's own movement limit. Taper the
                        // outward component only, preserving lateral pursuit
                        // and the opportunity to interrupt a visible heal.
                        if(fromCenter>26.f) {
                            const Vec radial=offset*(1.f/fromCenter);
                            const float outward=(std::max)(0.f,e.acceleration.dot(radial));
                            const float brake=(std::min)(1.f,(fromCenter-26.f)*.5f);
                            e.acceleration-=radial*(outward*brake);
                            if(fromCenter>28.f) {
                                e.acceleration-=radial*(std::min)(78.f,(fromCenter-28.f)*30.f);
                                const float force=e.acceleration.length();
                                if(force>80.f)e.acceleration*=80.f/force;
                            }
                        }
                    }
                    if(!maneuver && react && (deliberate?(danger && power>=1.f):power>=1.25f) &&
                       left>0 && left<=(deliberate?210:160) &&
                       e.rollTime<=0 && e.stunTime<=0 && e.actionLockTime<=0 &&
                       (e.flags&((1<<CreatureFlagOnGround)|(1<<CreatureFlagInWater))) &&
                       combat_moves::affords(hero.m_stamina,combat_moves::RollStamina) &&
                       combat_moves::evadeLockMs(hero)<=0) {
                        if(deliberate && !flurry && edge<4.f)side=side*.6f+direction*.8f;
                        if(deliberate && fromCenter>17.f) {
                            ++rimRolls;
                            const Vec radial=offset*(1.f/fromCenter);
                            // A dodge near the wall should still finish near
                            // the opponent. Take a tangent instead of diving
                            // straight back across the center on every tell.
                            if((offset+side*8.f).length()>27.f ||
                               (side.dot(direction)<0.f && side.dot(radial)<-.7f)) {
                                Vec tangent(-radial[1],radial[0],0.f);
                                if(tangent.dot(side)<0.f)tangent=-tangent;
                                const float inward=std::clamp((fromCenter-21.f)*.08f,.12f,.68f);
                                side=tangent*std::sqrt(1.f-inward*inward)-radial*inward;
                            }
                        }
                        e.velocity=side*40.f+Vec(0,0,5);
                        e.rollTime=RollDurationMs;e.currentAbility=AbilityNone;
                        hero.m_stamina-=combat_moves::RollStamina;
                        ++rolls;
                    }
                }
                const auto pose=Pose(b.buildingModel);
                if(s==3 && courtFalling(v))e.acceleration=Vec(0,0,0);
                const bool reachable=pose!=Pose::Waken && pose!=Pose::Transform && edge<(ranged?16.f:3.35f);
                const bool ready=commit && reachable;
                if(reachable)reachMs+=frame;
                if(ready)readyMs+=frame;
                if(e.rollTime>0 || e.stunTime>0 || e.actionLockTime>0 || e.currentAbility==AbilityDrink)lockedMs+=frame;
                if(combo::drive(hero,w.getClock(),frame,ready,false,gap<7.f,combo::DirNone))++swings;
            }
            ServerUpdates out;
            const float hpStart=e.hp;
            const auto parryAt=hero.m_moves.parriedAt;
            const int sipBefore=v.sip;
            w.enterRegions();w.update(frame,&out,nullptr);w.leaveRegions();
            ms+=frame;duelMs+=frame;
            if(earned) {
                // World::update already paid the tick and queued the sound.
                // Mirror only the client's release of a finished or broken action.
                if(e.currentAbility!=AbilityDrink || e.hp<=0) v.sip=0;
                else if(sipBefore>0) {
                    const int duration=e.actionItem.cooldown();
                    if((duration-sipBefore)/400!=e.timeSinceAbility/400 && e.rollTime<=0) {
                        const bool heard=std::any_of(out.sounds.begin(),out.sounds.end(),[](const auto &cue) {
                            return cue.sound==SoundDrink2 && cue.volume>0;
                        });
                        expect(heard,"regular potion sound on an Estus drinking beat");
                        drinkSounds+=heard;
                    }
                    if(e.timeSinceAbility>=duration) {
                        expect(!v.sip,"completed drink exhausts the receipt");
                        ++delivered;e.currentAbility=AbilityNone;e.actionItem=Item{};
                    }
                }
            }
            if(maneuver) {
                if(hero.m_moves.parriedAt!=parryAt)++caught;
                minimum=(std::min)(minimum,hero.m_stamina);
                staminaOK&=std::isfinite(hero.m_stamina) && hero.m_stamina>=0.f && hero.m_stamina<=1.f;
                if(holding) {
                    if(e.currentAbility!=AbilityDrink){++broken;holding=false;}
                    else if(e.timeSinceAbility>=e.actionItem.cooldown()) {
                        // The normal client releases its completed drink here.
                        e.currentAbility=AbilityNone;e.actionItem=Item{};
                        ++sipped;holding=false;
                    }
                }
            }
            float reported=0,reportedIn=0;
            for(const auto &h:out.hits)if(h.hitType==HitTypeDamage && h.damage>0) {
                if(h.targetId==subject && h.attackerId==A) {
                    if(first<0)first=ms;
                    maxGap=(std::max)(maxGap,ms-lastHit);lastHit=ms;
                    ++hits;loss+=h.damage;reported+=h.damage;
                }
                if(h.targetId==A && (h.attackerId==subject || (h.attackerId==0 && venom::tick(h)))) {
                    if(firstTaken<0)firstTaken=ms;
                    ++taken;received+=h.damage;reportedIn+=h.damage;peak=(std::max)(peak,h.damage/initial);
                }
            }
            const float actual=hpStart-(std::max)(0.f,e.hp);
            if(actual<0.f || (drinks && ms-lastDrink<3500 && actual<reportedIn))healing+=reportedIn-actual;
            else if(reportedIn>0.f) {
                const bool matched=std::abs(actual-reportedIn)<.01f;
                precise&=matched;
                if(!matched) {
                    log<<"DAMAGE_MISMATCH site="<<s<<" ms="<<ms<<" target="<<A
                       <<" before="<<hpStart<<" after="<<e.hp<<" lost="<<actual
                       <<" reported="<<reportedIn;
                    for(const auto &h:out.hits)if(h.targetId==A)
                        log<<" hit="<<h.attackerId<<","<<int(h.hitType)<<","<<venom::tick(h)<<","<<h.damage;
                    log<<std::endl;
                }
            }
            if(c) {
                const float after=enemy()?(std::max)(0.f,enemy()->m_entityData.hp):0.f;
                if(reported>0) {
                    const bool matched=std::abs(hp-after-reported)<.01f;
                    precise&=matched;
                    if(!matched)log<<"DAMAGE_MISMATCH site="<<s<<" ms="<<ms<<" target="<<subject
                                   <<" before="<<hp<<" after="<<after<<" lost="<<hp-after
                                   <<" reported="<<reported<<std::endl;
                    fight::Sample next;
                    if(prayer && enemy() && fight::sample(*enemy(),next) && next.move==fight::Stagger)++interrupts;
                }
                if(after>hp+.01f) {
                    ++resets;
                    const auto &foe=enemy()->m_entityData;
                    auto relative=[&](const auto &at) {
                        const Vec point(at-post.position);
                        log<<point[0]<<","<<point[1]<<","<<point[2];
                    };
                    log<<"RESTORED site="<<s<<" ms="<<ms<<" class="<<roleClass<<" kit="<<kit
                       <<" before="<<hp<<" after="<<after<<" stage="<<int(foe.speechExpression)
                       <<" longest_idle="<<maxIdle<<" player=";
                    relative(e.position);log<<" boss=";relative(foe.position);log<<std::endl;
                }
                hp=after;
            }
        }
        const bool won=defeated(w,s);
        const char *result=won?"win":e.hp<=0.f || downed::isDowned(hero)?"fell":"timeout";
        const bool baseline=roleClass==ClassWarrior && kit==0;
        maxGap=(std::max)(maxGap,ms-lastHit);
        if(maneuver) {
            if(holding)++broken;
            log<<"TACTICS site="<<s<<" cadence="<<cadence<<" decisions="<<decisions
               <<" low_ms="<<lowMs<<" candidates="<<candidates<<" locked="<<locked
               <<" unsafe="<<unsafe<<" nearby="<<nearby<<" finished="<<sipped<<" broken="<<broken
               <<" parries="<<parries<<" caught="<<caught<<" dashes="<<dashes<<" retreats="<<retreats
               <<" start="<<startingStamina<<" minimum="<<minimum<<" end="<<hero.m_stamina
               <<" spent="<<spent<<" verified="<<staminaOK<<std::endl;
            expect(decisions>0 && candidates==locked+unsafe+nearby+drinks && drinks==sipped+broken &&
                   staminaOK && caught<=parries && charges+drinks==reserve,
                   "maneuver drinks, server parries and stamina costs reconcile");
        }
        log<<(maneuver?"MANEUVER ":late?"GAEL ":earned?"EARNED ":supply==Matched?"MATCHED ":directedLevel?"KILN ":baseline?"DUEL ":deliberate?"LOADOUT ":"PRIMARY ")<<"site="<<s<<" mode="<<(deliberate?"deliberate":react?"roll":"press")
           <<" level="<<startLevel<<" class="<<roleClass<<" weapon="
           <<(late?"yellow-greatsword":earned?(archiveWeapon.id==WeaponShield?"blue-sword+purple-shield":"purple-roll"):
              supply==Matched?"purple-greatsword":s?"blue-greatsword":roleClass==ClassMage?(kit==1?"wand":kit==2?"bangles":"staff"):
              roleClass==ClassRogue?(kit==1?"longsword":kit==2?"wraps":"daggers"):
              roleClass==ClassRanger?(kit==1?"crossbow":kit==2?"boomerang":"bow"):
              roleClass==ClassRunekeeper?"cudgel":kit==2?"dual-blades":kit==1?"sword-shield":"knotted-club")
           <<" result="<<result<<" ms="<<ms
           <<" player="<<initial<<","<<e.hp<<" boss="<<full<<","<<hp<<" phase="<<phaseCount
           <<" swings="<<swings<<" hits="<<hits<<" dealt="<<loss<<" first_hit="<<first
           <<" taken="<<taken<<" incoming="<<received<<" peak_share="<<peak<<" first_taken="<<firstTaken
           <<" wind_ms="<<(shortest==9999?0:shortest)<<","<<longest<<" heavy="<<heavy<<" rolls="<<rolls
           <<" kit="<<kit<<" drinks="<<drinks<<" healed="<<healing<<" reports="<<precise
           <<" max_radius="<<radiusPeak<<" max_idle="<<maxIdle<<" restored="<<resets
           <<" reach_ms="<<reachMs<<" ready_ms="<<readyMs<<" lock_ms="<<lockedMs<<" gap_ms="<<maxGap
           <<" rim_ms="<<rimMs<<" rim_rolls="<<rimRolls<<" prayers="<<prayers<<" interrupts="<<interrupts
           <<" reserve="<<reserve<<" left="<<charges<<" armor="<<(late?"purple-chest+blue-set":earned?"blue-roll":supply==Matched?"blue-chest":s?"green":"starter")
           <<" claim="<<(earned?int(archiveWeapon.id):-1)<<","<<(earned?int(archiveArmor.category):-1)<<std::endl;
        if(earned) {
            const auto &book=v.party[A].book;
            log<<"SWALLOW drinks="<<drinks<<" restored="<<delivered<<" interrupted="<<drinks-delivered
               <<" sounds="<<drinkSounds<<std::endl;
            v.sip=0;v.carried.bag.strength=priorStrength;
            expect(delivered<=drinks && reserve==4 && book.upgrades==1 && int(book.charges)==charges && charges+drinks==reserve,
                   "reinforced balance persists through actual combat");
        }
        if(!s)expect(!resets,"opening duel retains wounds");
        if(s==3 && phaseCount>=2 && (won || lower)) {
            log<<"DESCENT site=3 samples="<<fallSamples<<" upper="<<upper<<" riding="<<riding
               <<" lower="<<lower<<std::endl;
            expect(upper && riding && lower && fallSamples>=48 && fallSamples<=52,
                   "native Greatwood duel crosses the same physical court");
        }
        expect(precise && full>0 && hits>0 && std::isfinite(loss) && (won || e.hp<=0.f || downed::isDowned(hero)),
               deliberate?"deliberate damage resolves with measured outcome":"unassisted damage resolves with measured outcome");
        w.setLocalPlayer(nullptr);
        post.spawnRadius=0;leave(A);w.resetCreatures();w.m_projectiles.clear();
        v.record=original;v.phases=priorPhases;
        v.grace[s]=v.director[s]=v.scene[s]=0;
    }
    // Controlled doses, separate from the real Demon Prince duel. A remote
    // player's current HP is an unchanged host snapshot until that owner
    // consumes its packets. Exercise the same health reducer as the client.
    void statusReceipts() {
        using affinity::Type;
        const int previous=k;
        k=25;
        struct Case {const char *name;bool poison;float fraction;int accepted;};
        static constexpr Case cases[]={
            {"expiry",false,1.f,11}, {"lethal",false,0.f,1},
            {"stack",true,.010f,2}, {"early",true,.003f,1},
            {"rejoin",false,1.f,1}
        };
        for(bool remote:{false,true})for(const auto &trial:cases) {
            const auto id=remote?B:A;
            join(A);
            if(remote)join(B);
            auto &hero=*get(id);
            if(!hero.m_playerData)hero.m_playerData=new Creature::PlayerData;
            auto &e=hero.m_entityData;
            const float full=hero.maxHP(),first=full*.015f;
            // Recreate the 6.58 HP discrepancy independently of AI and RNG.
            const float start=trial.fraction>0.f?full*trial.fraction:first-6.58f;
            e.hp=start;
            const float hostHP=get(A)->m_entityData.hp;
            const bool expires=trial.accepted==11,lethal=trial.fraction<1.f;
            const int expected=remote && trial.poison?2:trial.accepted;
            w.setLocalPlayer(get(A));
            if(trial.poison)affinity::afflicted(w,hero,Type::Poison,1000.f);
            affinity::afflicted(w,hero,Type::Toxic,1000.f);
            std::set<Zone *> changed;
            int packets=0,accepted=0,echoes=0;
            float reported=0.f;
            bool exact=start>0.f && w.m_vigil->ailments.count(id)==1;
            for(int elapsed=0;elapsed<(expires?12200:dt);elapsed+=dt) {
                ServerUpdates out,reply;
                const float before=e.hp;
                affinity::update(w,dt,out,changed);
                const int due=elapsed%1000==0 && elapsed<11000?(expires?1:expected):0;
                exact&=int(out.hits.size())==due;
                if(remote) {
                    exact&=before==e.hp && get(A)->m_entityData.hp==hostHP;
                    w.m_client=true;w.setLocalPlayer(&hero);
                }
                float loss=0.f;
                for(auto h:out.hits) {
                    const float raw=trial.poison && packets==0?full*.006f:first;
                    const float spent=(std::min)(raw,(std::max)(0.f,before-loss));
                    ++packets;
                    exact&=h.hitType==HitTypeDamage && venom::tick(h) && !h.attackerId &&
                           h.targetId==id && get(h.targetId)==&hero;
                    if(remote) {
                        exact&=std::abs(h.damage-raw)<.01f;
                        receiveHealth(w,hero,h,reply);
                    }
                    exact&=std::abs(h.damage-spent)<.01f;
                    if(h.damage>0.f)++accepted;
                    loss+=h.damage;
                }
                if(remote){w.setLocalPlayer(get(A));w.m_client=false;}
                echoes+=int(reply.hits.size());
                exact&=std::abs(before-e.hp-loss)<.01f;
                reported+=loss;
            }
            const float lost=start-e.hp;
            exact&=packets==expected && accepted==trial.accepted && echoes==0 &&
                   std::abs(lost-reported)<.01f && (lethal?e.hp==0.f:e.hp>0.f);
            if(expires)exact&=!w.m_vigil->ailments.count(id);
            if(lethal) {
                // A remote death is visible to the host on its next update.
                if(!remote)exact&=!w.m_vigil->ailments.count(id);
                ServerUpdates dead;
                affinity::update(w,dt,dead,changed);
                exact&=dead.hits.empty() && !w.m_vigil->ailments.count(id);
                e.hp=full;
            }
            if(!lethal && !expires) {
                exact&=w.m_vigil->ailments.count(id)==1;
                w.setLocalPlayer(nullptr);
                leave(id);
                join(id);
                w.setLocalPlayer(get(A));
            }
            const float restored=get(id)->m_entityData.hp;
            ServerUpdates later;
            affinity::update(w,1200,later,changed);
            exact&=later.hits.empty() && !w.m_vigil->ailments.count(id) &&
                   get(id)->m_entityData.hp==restored && (!remote || get(A)->m_entityData.hp==hostHP);
            log<<"PULSES site="<<s<<" kind="<<k<<" remote="<<remote<<" case="<<trial.name
               <<" toxic="<<first<<" start="<<start<<" packets="<<packets<<" accepted="<<accepted
               <<" lost="<<lost<<" reported="<<reported<<" echoes="<<echoes
               <<" stale="<<later.hits.size()<<" exact="<<exact<<std::endl;
            expect(exact,"source-zero pulses match the health owner and end with the dose");
            w.setLocalPlayer(nullptr);
            if(remote)leave(B);
            leave(A);
        }
        k=previous;
    }
    void dangerousFloor() {
        if(s!=6 && s!=8 && s!=12 && s!=22 && s!=25)return;
        int x=0,y=0;
        for(int r=-352;r<=352 && !x;r+=4)for(int a=-352;a<=352;a+=4) {
            const int xx=sites[s].x()+a,yy=sites[s].y()+r;
            if(!hazard(s,xx,yy) || !hazard(s,xx-1,yy) || !hazard(s,xx,yy+1))continue;
            int z=ground(xx,yy);
            if(!w.getBlock(xx,yy,z-1,nullptr).isSolid() || w.getBlock(xx,yy,z,nullptr).isSolid() ||
               w.getBlock(xx,yy,z+1,nullptr).isSolid() || w.getBlock(xx,yy,z+2,nullptr).isSolid())continue;
            x=xx;y=yy;break;
        }
        expect(x!=0,"dangerous floor tile present");
        if(!x)return;
        join(A);
        const Point at=Point(x,y,ground(x,y))+Point(.5f,.5f,0);
        stand(A,at);
        const auto before=visit.contacts;
        subject=0;
        frames(440);
        expect(visit.contacts==before,"floor warning before damage");
        frames(960);
        expect(visit.contacts>before,"sustained exposure deals damage");
        stand(A,camp(s));
        const auto after=visit.contacts;
        frames(1360);
        expect(visit.contacts==after,"exiting floor clears exposure");
        leave(A);
    }
    // Numerical presentation-clock checks only. The pose renderer and the
    // real network route are exercised separately in the combined pass.
    void motionClocks() {
        using namespace fight;
        auto wing=[](int x,int y,int z){return x==1 && y==2 && z==2;};
        auto ray=[&](Vec eye,Vec end){return head::occupied(eye,end,5,5,5,wing);};
        const bool geometry=ray({1.5f,-3.f,2.5f},{1.5f,12.f,2.5f}) &&
            ray({1.5f,2.5f,2.5f},{1.5f,-2.f,2.5f}) && ray({0.f,1.f,1.f},{4.f,5.f,5.f}) &&
            !ray({1.5f,-3.f,2.5f},{1.5f,1.5f,2.5f}) &&
            !ray({3.f,-3.f,2.5f},{3.f,12.f,2.5f}) &&
            !ray({1.5f,2.5f,2.5f},{1.5f,2.5f,2.5f});
        bool visible=head::opacity(0)==1.f;
        for(unsigned mask=1;mask<32;++mask)
            visible&=head::opacity(mask)>=.25f && head::opacity(mask)<1.f;
        expect(geometry && visible,"foreground voxels, wing gaps and solid enemies past the traveler");
        log<<"FOREGROUND rays=6 masks=32 geometry="<<geometry<<" visible="<<visible<<std::endl;
        int paths=0,hits=0,airborne=0;
        const bool edge=edgeSweep(paths,hits,airborne);
        log<<"EDGE paths="<<paths<<" contacts="<<hits<<" airborne="<<airborne<<" valid="<<edge<<std::endl;
        expect(edge,"radial travel, clipped landings, blocked paths and rim contacts");
        int turns=0;
        bool facing=true;
        for(bool guest:{false,true})for(int step:{8,16,40,125})
            for(float from:{-179.f,0.f,179.f})for(float arc:{-359.f,-180.f,-179.f,0.f,179.f,180.f,359.f}) {
                const float target=std::remainder(from+arc,360.f);
                float at=from;
                const float limit=(guest?1.08f:1.32f)*(std::min)(step,80);
                for(int j=0;j<1000;j+=step) {
                    const float delta=std::remainder(target-at,360.f);
                    const float next=faceYaw(at,target,step,guest);
                    const float advance=std::remainder(next-at,360.f);
                    facing&=std::isfinite(next) && advance*delta>=-.0001f &&
                              std::abs(advance)<=(std::min)(std::abs(delta),limit)+.001f;
                    at=next;
                }
                facing&=std::abs(std::remainder(target-at,360.f))<.05f;
                ++turns;
            }
        log<<"FACING turns="<<turns<<" valid="<<facing<<std::endl;
        expect(facing,"host and guest shortest turns through seams and reversals");
        bool exact=true;
        int samplesClocked=0;
        auto validate=[&](Rhythm actual,Rhythm fallback) {
            const Rhythm seen=readSpan(spanWord(actual),fallback);
            exact&=seen.wind==actual.wind && seen.rest==actual.rest && spanWord(actual)!=0;
            ++samplesClocked;
        };
        for(int site:{2,25})for(bool hot:{false,true})for(unsigned i=1;i<=8;++i) {
            const int stage=site==2?2:1;
            for(int m=Rise;m<MoveCount;++m)
                validate(duration(tag(site,0),stage,Move(m),i,hot),duration(tag(site,0),stage,Move(m),1,true));
        }
        const Rhythm first=duration(tag(2,0),2,Rush,1,true);
        const Rhythm second=duration(tag(2,0),2,Rush,2,true);
        const Rhythm third=duration(tag(2,0),2,Rush,3,true);
        const Rhythm hot=duration(tag(25,0),1,Dive,1,true);
        const Rhythm cold=duration(tag(25,0),1,Dive,1,false);
        exact&=second.wind<first.wind && third.rest>second.rest && hot.wind<cold.wind && hot.rest<cold.rest;
        for(int ms:{340,740,840,1270,2400})validate({ms,0},{580,0});
        for(int legacy:{0,1,-1,0x56000000,0x56000001}) {
            const Rhythm nominal=readSpan(legacy,{480,310});
            exact&=nominal.wind==480 && nominal.rest==310;
        }
        log<<"CADENCE samples="<<samplesClocked<<" valid="<<exact<<std::endl;
        expect(exact,"per-move clocks, guard breaks and legacy fallback");
        for(int hz:{30,60,120}) {
            int runs=0,samples=0,subframes=0,contacts=0,restarts=0;
            float ahead=0,behind=0;
            bool accurate=true;
            for(int actionId=Rise;actionId<MoveCount;++actionId) {
                const Move move=Move(actionId);
                // Use a fast later-stage clock and a slow opening. Hold one
                // packet at 120 ms to exercise catch-up across a lost sample.
                for(int site:{0,29}) {
                    const int stage=site?3:1;
                    const Rhythm span=duration(tag(site,0),stage,move,1,true);
                    const int total=span.wind+span.rest;
                    MotionTrack track;
                    float last=-1.f;
                    int byte=-1;
                    bool landed=false;
                    for(int n=0,elapsed=0;elapsed<total;elapsed=(++n*1000)/hz) {
                        int packet=elapsed/40*40;
                        if(packet==120)packet=80;
                        const bool loading=packet<span.wind;
                        const int wire=!span.rest?255*packet/span.wind:loading?160*packet/span.wind:
                                       160+95*(packet-span.wind)/span.rest;
                        const float rate=!span.rest?255.f/span.wind:loading?160.f/span.wind:95.f/span.rest;
                        const int step=n?elapsed-(n-1)*1000/hz:1;
                        const float shown=fight::frame(track,this,elapsed,step,stage,move,wire,span);
                        const float ghost=fight::frame(track,this,elapsed,0,stage,move,wire,span);
                        accurate&=std::isfinite(shown) && shown>=last && shown<=255.f && shown==ghost;
                        if(span.rest) {
                            accurate&=(shown<160.f)==loading;
                            if(!loading && !landed){++contacts;landed=true;}
                        }
                        ahead=(std::max)(ahead,(shown-wire)/rate);
                        behind=(std::max)(behind,(wire-shown)/rate);
                        if(wire==byte && shown>last)++subframes;
                        byte=wire;last=shown;++samples;
                    }
                    // A change of identity, a guard break and a late guest
                    // should all resume directly at the new sample.
                    const float entry=fight::frame(track,&track,total+1,8,stage,move,89,span);
                    const float reset=fight::frame(track,&track,total+9,8,stage,Stagger,0,{740,0});
                    const float late=fight::frame(track,&track,total+299,8,stage,Stagger,115,{740,0});
                    if(entry==89.f && reset==0.f && late==115.f)++restarts;
                    accurate&=!span.rest || landed;
                    ++runs;
                }
            }
            log<<"MOTION hz="<<hz<<" runs="<<runs<<" frames="<<samples<<" interposed="<<subframes
               <<" contacts="<<contacts<<" resumed="<<restarts<<" lead_ms="<<ahead
               <<" lag_ms="<<behind<<" valid="<<accurate<<std::endl;
            expect(accurate && subframes>0 && runs==restarts && ahead<32.01f && behind<23.01f,
                   "bounded pose clock resumes smoothly and never crosses a contact early");
        }
    }
    int run() {
        if(!active(w) || !w.m_vigil->writable || w.m_client || !w.m_creatures.empty() ||
           w.m_vigil->record.bosses || w.m_vigil->record.gates)return 8;
        const auto began=Clock::now();
        motionClocks();
        attentionAndAffinities();
        flaskChecks();
        // Set passage flags in this disposable encounter fixture. The separate
        // story survey requires actual choices and interactions on each route.
        w.m_vigil->record.story=~(Contraption|Mimic|Bridge|End);
        for(int i:route) {
            s=i;
            const int x=sites[i].x()/256,y=sites[i].y()/256;
            rooms.clear();
            for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy) {
                if(!w.zone(x+dx,y+dy))w.generateZone(x+dx,y+dy);
                auto *room=w.zone(x+dx,y+dy);
                if(room && district(x+dx,y+dy)==s)rooms.push_back(room);
            }
            if(i)expect(slain(w,tag(i,1)),"closed gate suppresses foes");
            for(int r=0;r<Roads;++r)if(links[r].b==i)w.m_vigil->record.gates|=bit(r);
            std::vector<std::pair<Spawn *,float>> actors;
            int edge=0;
            bool slots[LastActorSlot+1]={};
            bool validPosts=true;
            for(auto *room:rooms)for(auto *post:room->m_spawns) {
                const int t=post->questZone[2];
                if(foe(t)) {
                    actors.emplace_back(post,post->spawnRadius);
                    const int zx=room->m_position[0],zy=room->m_position[1];
                    validPosts&=area(t)==s && !slots[slot(t)] && int(post->position[0])/256==zx &&
                                int(post->position[1])/256==zy && (!boss(t) || core(i,zx,zy));
                    slots[slot(t)]=true;
                    edge+=!core(i,zx,zy);
                }
                post->spawnRadius=0; // isolate opponents, leaving the measured spawn unchanged
            }
            for(int n=0;n<=LastActorSlot;++n)validPosts&=slots[n]==foe(tag(i,n));
            // Keep the prior ordering across generation and ownership changes.
            std::sort(actors.begin(),actors.end(),[](const auto &a,const auto &b){
                return slot(a.first->questZone[2])<slot(b.first->questZone[2]);
            });
            auto *z=ownerOf(tag(i,Flame));
            log<<"DISTRICT site="<<s<<" rooms="<<rooms.size()<<" posts="<<actors.size()
               <<" outer="<<edge<<" valid="<<validPosts<<" camp="<<bool(z)<<std::endl;
            expect(rooms.size()==9 && validPosts && z,"nine zones own all posts and the active fire");
            if(!z) {
                for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)
                    if(w.zone(x+dx,y+dy))w.removeZone(x+dx,y+dy);
                continue;
            }
            if(i==28)w.m_vigil->record.story|=Bridge;
            group(actors);
            for(auto &entry:actors) {
                auto *p=entry.first;
                const int id=kind(p->questZone[2]);
                if(id<0 || subordinate(p->questZone[2]) || id>=fight::castSize || seen[id])continue;
                encounter(*z,*p,entry.second);
            }
            if(!i) {
                const auto other=std::find_if(actors.begin(),actors.end(),[&](const auto &a){
                    const int t=a.first->questZone[2];
                    return kind(t)==32 && !slain(w,t);
                });
                if(other==actors.end())expect(false,"independent specialist post");
                else specialists(*other->first,other->second);
            }
            if(i==2 || i==4) {
                const int requested=i==2?37:62;
                auto other=std::find_if(actors.begin(),actors.end(),[&](const auto &a){
                    const int t=a.first->questZone[2];
                    return kind(t)==requested && !slain(w,t);
                });
                if(other==actors.end())expect(false,"independent single fighter fixture");
                else isolated(*z,*other->first,other->second);
            }
            for(auto &entry:actors)if(slot(entry.first->questZone[2])==Boss) {
                opening(*entry.first,entry.second);
                duel(*entry.first,entry.second,false);
                duel(*entry.first,entry.second,true);
                duel(*entry.first,entry.second,true,ClassWarrior,0,true);
                if(i==20) {
                    duel(*entry.first,entry.second,true,ClassWarrior,0,false,38);
                    duel(*entry.first,entry.second,true,ClassWarrior,0,true,38);
                    duel(*entry.first,entry.second,true,ClassWarrior,0,true,38,Matched);
                    duel(*entry.first,entry.second,true,ClassWarrior,0,true,38,Claimed);
                }
                if(i==29)duel(*entry.first,entry.second,true,ClassWarrior,0,true,48,FieldGear);
                if(i==29)duel(*entry.first,entry.second,true,ClassWarrior,0,true,48,Maneuver);
                if(!i) {
                    duel(*entry.first,entry.second,true,ClassRogue);
                    duel(*entry.first,entry.second,true,ClassMage);
                    duel(*entry.first,entry.second,true,ClassRanger);
                    duel(*entry.first,entry.second,true,ClassRanger,2);
                    for(int role:{int(ClassWarrior),int(ClassRanger),int(ClassRogue),int(ClassMage),int(ClassRunekeeper)}) {
                        const starter::Loadout *options=nullptr;
                        const int number=starter::loadouts(role,options);
                        for(int kit=0;kit<number;++kit)
                            if(role!=ClassWarrior || kit!=0)duel(*entry.first,entry.second,true,role,kit,true);
                    }
                }
            }
            dangerousFloor();
            if(i==25)statusReceipts();
            if(i==1 || i==15) {
                auto *goods=ownerOf(tag(i,i==1?Shard:Coffer));
                if(goods)provisions(*goods);
                else expect(false,"missing traveler provisions");
            }
            rooms.clear();
            for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)w.removeZone(x+dx,y+dy);
        }
        for(k=0;k<fight::castSize;++k)if(fight::stages(k) && !seen[k])expect(false,"missing encounter");
        progression();
        for(int percent:{35,50,75,100})progression(percent);
        std::sort(cost.begin(),cost.end());
        const auto elapsed=std::chrono::duration<double>(Clock::now()-began).count();
        log<<"RESULT fight actors="<<std::count(std::begin(seen),std::end(seen),true)
           <<" ticks="<<steps<<" simulated_ms="<<steps*dt<<" actions="<<casts<<" joins="<<arrivals
           <<" duel_ms="<<duelMs<<" wall_s="<<elapsed<<" p95_update_ms="<<(steps?cost[cost.size()*95/100]:0.)
           <<" max_update_ms="<<(steps?cost.back():0.)<<" failures="<<errors<<std::endl;
        return errors!=0;
    }
};
}
namespace cube::vigil {
inline int fightSurvey(World &w,std::ostream &out) {
    fight_survey::Survey survey{w,out};
    return survey.run();
}
}
