#pragma once
// Dedicated pre-listener survey, only on the disposable installation selected by
// WickSurvey.h. Drive the real host loop with two in-memory visitors. The
// separate loopback survey covers transport. The second visitor is a veteran.
#include "cube/WickCombatPlan.h"
#include "cube/WickRoster.h"
#include "cube/WickRuntime.h"
#include "cube/WickLand.h"
#include "cube/CreatureIds.h"
#include "cube/FoeTelegraph.h"
#include "cube/RaceIds.h"
#include "cube/Network.h"
#include "cube/PartyDowned.h"
#include "cube/SkillTreeFx.h"
#include "cube/CombatCombos.h"
#include "cube/CombatMoves.h"
#include "cube/StarterKit.h"
#include "cube/SmokeCover.h"
#include "cube/SoundIds.h"
#include "cube/World.h"
#include "cube/Spawn.h"
#include "../cube/PartyThreat.h"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <ostream>
#include <set>
#include <vector>

namespace cube::wick::fight_survey {
using Vec=plasma::Vector<3,float>;
using Clock=std::chrono::steady_clock;
constexpr int dt=40;
constexpr long long A=1301,B=1302;
constexpr const char *action[]={
    "wait","rise","molt","stagger","brace","slip","slash","backcut","pierce","rush",
    "wheel","crush","bite","pounce","reprisal","arrow","draw","volley","hex","fog",
    "torrent","grave","coin","seams","dive","hook","fork","rime","halo","inward",
    "cell","hammerfall","bell","choir","flame","eclipse"
};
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
            guest.extraAttackers==sent.extraAttackers && guest.currentAbility==sent.currentAbility &&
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
        bool precise=true,rested=false;
        bool validHits=true,focused[2]={},veto=false;
        float peak=0.f;
    } visit;
    void expect(bool good,const char *what) {
        log<<(good?"PASS":"FAIL")<<" site="<<s<<" kind="<<k<<" "<<what<<std::endl;
        errors+=!good;
    }
    Creature *get(long long id) {return w.creatureByID(id);}
    Creature *enemy() {return get(subject);}
    int veteran() const {
        int level=83;
        if(!standalone())for(int i=0;i<Count;++i)level=(std::max)(level,siteLevel(i)+8);
        return level;
    }
    void join(long long id) {
        auto *p=new Creature(id);
        auto &e=p->m_entityData;
        e.hostilityType=HostilityPlayer;e.race=id==A?RaceHumanMale:RaceElfFemale;
        e.classType=id==A?ClassWarrior:ClassMage;
        e.level=id==A?siteLevel(s):veteran();
        e.equipment.weaponRight.category=ItemCategoryWeapon;
        e.equipment.weaponRight.id=id==A?WeaponSword:WeaponStaff;
        e.equipment.weaponRight.level=static_cast<short>(e.level);
        e.equipment.weaponRight.material=id==A?ItemMaterialIron:ItemMaterialWood;
        fillAppearance(e.race,e.appearance,nullptr);
        e.origin=e.position=camp(s);
        e.hp=p->maxHP();
        p->m_legacySeal.fill(id==A?31:33);
        w.m_creatures[id]=p;
        ++arrivals;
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
            if(q.layer==s && q.reply==Receipt+Sync && phase(unsigned(q.move),s)>0)++visit.notices;
            if(q.reply==Receipt+Busy && q.player==B)visit.veto=true;
            if(q.reply==Receipt+Rested && q.player==B)visit.rested=true;
        }
        for(const auto &reward:out.kills)if(reward.targetId==subject && (reward.killerId==A||reward.killerId==B)) {
            const int index=reward.killerId==B;
            ++visit.rewards[index];visit.xp[index]+=reward.xp;visit.paid[index]=reward;
        }
    }
    void frames(int ms) {for(int i=0;i<ms;i+=dt)tick();}
    bool approach(const Point &center,long long id,float gap) {
        const auto &v=get(id)->m_entityData;
        const int origin=int(center[0]),row=int(center[1]);
        const float off=id==A?0.f:2.65f;
        for(int n=0;n<12;++n) {
            const float a=off+.5235988f*n;
            const int x=origin+int(std::round(std::sin(a)*gap));
            const int y=row+int(std::round(std::cos(a)*gap));
            if(hazard(s,x,y))continue;
            if(k<Count && std::hypot(float(x-sites[s].x()),float(y+48-sites[s].y()))>27.f)continue;
            for(int dz:{0,-1,1}) {
                const int z=sites[s].z+dz;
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
    bool nearby(Creature &c,long long id) {
        return approach(c.m_entityData.position,id,c.m_entityData.appearance.size[0]*.5f+2.35f);
    }
    void reviveDuringFight() {
        auto &a=*get(A),&b=*get(B);
        // A remote traveler owns the health sample. The host chooses the
        // downed verdict, holds the body, and resolves the water pulses.
        a.m_entityData.hp=0;
        tick();
        expect(downed::isDowned(a) && phase(w.m_wick->phases,s)==1,"teammate down during boss");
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
               phase(w.m_wick->phases,s)==1,"water revive with live phase and replicated verdict");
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
    void lateArrival(Zone &z) {
        if(!enemy())return;
        const float initial=enemy()->maxHP();
        expect(phase(w.m_wick->phases,s)==1,"boss arose");
        criticalPublication(true);
        tick(A,initial*3.f);
        if(!enemy())return;
        expect(std::abs(enemy()->m_entityData.hp-initial)<.001f,"entrance resists burst");
        frames(2490);
        if(!enemy())return;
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
        expect(phase(w.m_wick->phases,s)!=0 && enemy() && enemy()->m_entityData.hp<joined,
               "one present traveler keeps fight alive");
        if(!enemy())return;
        join(A);nearby(*enemy(),A);tick(0,0.f,true);
        expect(visit.first.good && visit.first.threat && visit.second.good && visit.second.threat,
               "returning traveler and late guest receive live threat");
        reviveDuringFight();
        stand(A,camp(s));stand(B,camp(s));
        frames(5900);
        expect(phase(w.m_wick->phases,s)==0 && enemy() && enemy()->m_fightingPlayers.empty() &&
               !enemy()->m_entityData.extraAttackers && std::abs(enemy()->maxHP()-initial)<.002f &&
               std::abs(enemy()->m_entityData.hp-enemy()->maxHP())<.002f,
               "entire party leaving clears encounter and restores health");
        if(!enemy())return;
        const float hp=enemy()->m_entityData.hp;
        tick(A,initial);
        expect(enemy() && enemy()->m_entityData.hp==hp,"no firing from the fire");
        if(!enemy())return;
        nearby(*enemy(),A);nearby(*enemy(),B);
        frames(2480);
    }
    bool cycle(int number) {
        using namespace fight;
        int need[MoveCount]={};
        const Move *seq=number==3?lastSea:number==2?patterns[k].late:patterns[k].open;
        int remaining=0;
        for(int i=0;i<8 && seq[i]!=Wait;++i){++need[seq[i]];++remaining;}
        int n=0,priorTime=-1;
        Move priorMove=Wait;
        bool tried=false,evaded=false;
        const int before=steps;
        while(enemy() && n++<840 && remaining>0) {
            auto &c=*enemy();
            Sample now;
            if(!sample(c,now))return false;
            if(now.move==Wait || now.move==Rise || now.move==Molt) {
                nearby(c,A);nearby(c,B);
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
                       <<" hp="<<e.hp<<std::endl;
                    if(need[now.move]>0) {--need[now.move];--remaining;}
                }
                // Exercise a real blocked attack without skipping a counter's tell.
                if(now.move==Brace && now.elapsed>=320 && !tried) {
                    tried=true;
                    auto *hitter=get(now.focus);
                    if(hitter) {
                        ServerUpdates attack;
                        std::set<Zone *> changed;
                        w.attackCreature(&c,hitter,1.f,false,false,0.f,e.position,Vec(0,0,0),
                                         &attack,&changed,false,AbilityRightSlash,nullptr,true);
                        const bool block=std::any_of(attack.hits.begin(),attack.hits.end(),
                            [&](const HitPacket &h){return h.hitType==HitTypeBlock && h.targetId==subject;});
                        expect(block,"raised shield blocks a frontal attack");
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
        frames(k<Count?1470:920);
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
                        post.appearance.size[0]*.5f+2.35f),"safe player approach");
        post.spawnRadius=radius;frames(140);
        auto *c=enemy();
        if(!c) {
            expect(false,"spawned from zone");
        } else {
            const int last=k==12?3:fight::patterns[k].threshold?2:1;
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
            expect(visit.validHits && visit.contacts>0 && visit.peak>0.f && visit.peak<1.f,
                   "finite nonlethal individual hits");
            if(role(tagForVisit)==Role::Archer)expect(visit.shots>0,"archer sends native projectiles");
            if(boss) {
                expect(visit.focused[0] && visit.focused[1] && visit.notices>0,"both targets and encounter receipts");
                expect(!phase(w.m_wick->phases,s) && defeated(w,s),"permanent defeat ends live phase");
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
        e.level=siteLevel(area(t))+(slot(t)==Boss);
        w.m_creatures[id]=dead;
        return dead;
    }
    bool credit(Creature &p,const KillPacket &packet,float bonus=0.f) {
        // This is an isolated simulation of the native recipient after a
        // packet arrives. No second authority or new save is opened.
        if(w.m_localPlayer || !enemy() || !get(packet.killerId))return false;
        if(!p.m_playerData) {
            p.m_playerData=new Creature::PlayerData;
            if(!standalone())for(int n=0;n<(veteran()+8)/4;++n)
                p.m_playerData->exploredLands.emplace(w.m_generationSeed,n);
        }
        auto &book=p.m_playerData->skills;
        book.fx[skill_tree::FxXp]=bonus;
        auto &e=p.m_entityData;
        const int level=e.level,xp=e.xp,ceilingNow=standalone()?cap(w):p.m_playerData->explorationCap();
        const float practice=book.xp[skill_tree::PracticeCombat];
        int expectedLevel=level;
        int expected=!standalone()&&level>=ceilingNow?0:xp;
        if(level<ceilingNow) {
            expected+=int(std::lround(packet.xp*(1.f+bonus)));
            while(expectedLevel<ceilingNow) {
                const int need=int((1.f-1.f/((expectedLevel-1.f)*.05f+1.f))*1000.f+50.f);
                if(expected<need)break;
                expected-=need;++expectedLevel;
                if(expectedLevel==ceilingNow)expected=0;
            }
        }
        w.setLocalPlayer(&p);
        w.onKill(packet);
        w.setLocalPlayer(nullptr);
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
            const int level=e.level,xp=j?19:k==0?1:0;
            e.xp=xp;
            valid&=credit(p,packet);
            if(j)valid&=e.level==veteran() && e.xp==19;
            if(!j && k==0 && standalone())valid&=e.level==2 && e.xp==0;
            log<<"CREDIT kind="<<k<<" player="<<p.m_id<<" base="<<packet.xp
               <<" before="<<level<<","<<xp<<" after="<<e.level<<","<<e.xp<<std::endl;
        }
        expect(valid,"native kill packet settlement and practice");
        leave(subject);
    }
    void progression() {
        // Native settling over a complete alternating route. Keep an
        // independent pair of heroes across sites and feed the first half
        // of each population, then its boss. No save or combat bypass in
        // actual play is used to set levels.
        if(get(A)||get(B)||w.m_localPlayer){expect(false,"clean XP fixture");return;}
        const Record original=w.m_wick->record;
        auto &r=w.m_wick->record;
        r=Record{};r.gates=(1u<<Roads)-1u;
        s=0;subject=1303;k=0;
        join(A);join(B);
        auto &a=*get(A),&b=*get(B);
        a.m_entityData.xp=0;b.m_entityData.xp=19;
        auto *body=corpse(subject,tag(0,Boss),RaceHumanMale);
        auto give=[&](int n,Creature &p,float bonus=0.f) {
            auto &e=body->m_entityData;
            e.questZone[2]=tag(s,n);
            e.level=siteLevel(s)+(n==Boss);
            KillPacket packet{p.m_id,subject,e.race,experience(w,e.questZone[2],p)};
            return credit(p,packet,bonus);
        };
        for(int i:{0,2,4,3,5,8,6,9,10,13,7,11,12}) {
            s=i;k=kind(tag(i,i==13?1:Boss));
            const int entered=a.m_entityData.level;
            int count=0;
            for(int n=1;n<=12;++n)if(foe(tag(i,n)))++count;
            int remaining=(count+1)/2;
            bool valid=true;
            for(int n=1;n<=12 && remaining;++n)if(foe(tag(i,n))) {
                valid&=give(n,a);valid&=give(n,b);--remaining;
                r.dead[i]|=bit(n);
            }
            if(foe(tag(i,Boss))) {
                valid&=give(Boss,a);valid&=give(Boss,b);
                r.bosses|=bit(i);
            }
            log<<"PROGRESS site="<<i<<" entered="<<entered<<" advised="<<siteLevel(i)
               <<" regulars="<<(count+1)/2<<" after="<<a.m_entityData.level<<","<<a.m_entityData.xp
               <<" veteran="<<b.m_entityData.level<<","<<b.m_entityData.xp<<std::endl;
            expect(valid && remaining==0 && (!standalone() || std::abs(entered-siteLevel(i))<=2) &&
                   b.m_entityData.level==veteran() && b.m_entityData.xp==19,"alternating native XP and veteran carry");
        }
        if(standalone())expect(a.m_entityData.level==24,"fresh alternating completion level");
        else expect(a.m_entityData.level>siteLevel(0) && a.m_entityData.level<veteran(),
                    "mixed open-country journey advances below veteran level");

        // Exact ahead-of-district breaks, a native experience bonus, and
        // crossing the current ceiling while already carrying XP.
        s=4;k=4;r=Record{};r.gates=(1u<<Roads)-1u;
        r.bosses=bit(0)|bit(2)|bit(3);
        bool slopes=true;
        for(int d:{-1,0,1,2,3,5,6}) {
            a.m_entityData.level=siteLevel(s)+d;a.m_entityData.xp=0;
            const float factor=d<0?1.55f:d==0?1.f:d<=2?.72f:d<=5?.25f:0.f;
            const int projected=int(a.maxExperience()*(standalone()?.98f:.36f)*factor+.5f);
            const int amount=experience(w,tag(s,Boss),a);
            slopes&=amount==projected && give(Boss,a,.1f);
            log<<"PACE gap="<<d<<" xp="<<amount<<" expected="<<projected<<std::endl;
        }
        expect(slopes,"level-gap awards and native ten percent XP bonus");
        r.bosses=0;
        if(standalone()) {
            auto &e=a.m_entityData;e.level=5;e.xp=a.maxExperience()-1;
            expect(give(Boss,a) && e.level==6 && e.xp==0,"crossing ceiling drops excess");
            e.xp=17;
            expect(!experience(w,tag(s,Boss),a) && give(Boss,a) && e.level==6 && e.xp==17,
                   "at ceiling preserves imported partial level");
            r.bosses=bit(0);
            expect(give(Boss,a) && e.level==6 && e.xp>17,"new victory opens next level");
        } else {
            // In open country exploration, not a valley victory, raises the cap.
            auto &e=a.m_entityData;
            auto &known=a.m_playerData->exploredLands;
            known.clear();
            for(int n=0;n<(siteLevel(s)-6)/4;++n)known.emplace(w.m_generationSeed,n);
            const int limit=a.m_playerData->explorationCap();
            e.level=limit-1;e.xp=a.maxExperience()-1;
            expect(give(Boss,a) && e.level==limit && e.xp==0,"exploration ceiling drops excess");
            r.bosses=bit(0);
            expect(give(Boss,a) && e.level==limit && e.xp==0,"victory alone never raises exploration ceiling");
            known.emplace(w.m_generationSeed,2008);
            expect(give(Boss,a) && e.level==limit && e.xp>0,"new land reopens native XP");
        }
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
        const unsigned bosses=w.m_wick->record.bosses;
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
        else if(k==16) {
            // The cycle checks a light local hit. Here a guest requests
            // a heavy block, and only the host may spend guard or apply chip.
            bool guarding=false;
            for(int n=0;n<175 && enemy();++n) {
                auto &c=*enemy();
                fight::Sample frame;
                if(fight::sample(c,frame) && frame.move==fight::Brace && frame.elapsed>=360 &&
                   c.isBlocking() && c.m_entityData.blockPower>0.f && !combat_moves::perfectBlock(w,c)) {
                    guarding=true;break;
                }
                tick();
            }
            ServerUpdates request,response;
            float before=0.f;
            if(guarding) {
                auto &c=*enemy();
                const auto &e=c.m_entityData;
                before=e.hp;
                const float power=e.blockPower;
                std::set<Zone *> changed;
                w.m_client=true;w.setLocalPlayer(get(A));
                w.attackCreature(&c,get(A),c.attackPower()*2.45f,false,false,0.f,e.position,Vec(0,0,0),
                                 &request,&changed,false,AbilityRightSlash,nullptr,true);
                w.setLocalPlayer(nullptr);w.m_client=false;
                expect(request.hits.size()==1 && request.hits.front().hitType==HitTypeBlock &&
                       contact(w,request.hits.front()) && power==e.blockPower && before==e.hp,
                       "guest sends one guard request without predicting chip");
                const auto start=Clock::now();
                w.enterRegions();w.update(dt,&response,&request);w.leaveRegions();
                cost.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
                ++steps;
            }
            int blocks=0,chips=0;float loss=0;
            for(const auto &h:response.hits)if(h.attackerId==A && h.targetId==subject) {
                blocks+=h.hitType==HitTypeBlock;
                if(h.hitType==HitTypeDamage && h.damage>0.f){++chips;loss+=h.damage;}
            }
            const auto sounds=std::count_if(response.sounds.begin(),response.sounds.end(),
                [](const auto &sound){return sound.sound==SoundBlock;});
            expect(guarding && enemy() && blocks==1 && chips==1 && sounds==1 &&
                   enemy()->m_entityData.blockPower<=0.f &&
                   std::abs(before-enemy()->m_entityData.hp-loss)<.003f,
                   "host sends one block, one impact and one real chip");
            tick();tick();
            expect(guarding && enemy() && Pose(enemy()->m_entityData.buildingModel)==Pose::Recoil &&
                   Pose(visit.second.guest.buildingModel)==Pose::Recoil,"shield break and replicated recoil");
            frames(820);
            criticalPublication(false);
        }
        if(enemy()) {
            const unsigned rests=w.m_wick->record.rests;
            const bool request=fire(z);
            expect(request && visit.veto && !visit.rested && w.m_wick->record.rests==rests && enemy() &&
                   enemy()->m_aggro.count(A) && !enemy()->m_aggro.count(B),"bystander cannot rest during ordinary combat");
            if(k==36 && enemy()) {
                // Ensure a burst stopped by a transformation cannot leave
                // the fire available or give credit to a nonparticipant.
                // Ambushers finish their opening rise before changing
                // form. The HP floor must already hold on the first hit.
                const float hp=enemy()->maxHP()*fight::boundary(k,1)*.01f;
                const int accepted=visit.accepted[0];
                tick(A,1.e6f);
                const bool floor=enemy() && std::abs(enemy()->m_entityData.hp-hp)<.003f &&
                                 visit.accepted[0]==accepted+1;
                for(int n=0;n<18 && enemy() && Pose(enemy()->m_entityData.buildingModel)!=Pose::Transform;++n)
                    tick(A,1.e6f);
                expect(floor && enemy() && Pose(enemy()->m_entityData.buildingModel)==Pose::Transform,
                       "single burst reaches transform");
                int protectedMs=0;
                while(enemy() && Pose(enemy()->m_entityData.buildingModel)==Pose::Transform && protectedMs<1280) {
                    tick(A,1.e6f);protectedMs+=dt;
                }
                log<<"TRANSFORM kind="<<k<<" ms="<<protectedMs<<" unexpected="<<(visit.accepted[0]-accepted-1)<<std::endl;
                expect(enemy() && visit.accepted[0]==accepted+1 && protectedMs>=800 && protectedMs<=1000,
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
                   bosses==w.m_wick->record.bosses,"rest unlocks ordinary posts and preserves bosses");
            stand(A,post.position+Point(0,4,0));frames(440);
            expect(enemy() && enemy()->m_entityData.hp>0 && enemy()->m_fightingPlayers.empty() &&
                   !enemy()->m_entityData.extraAttackers && bosses==w.m_wick->record.bosses,
                   "cleared soldier respawns after a legitimate rest");
        }
        post.spawnRadius=0;leave(A);leave(B);w.resetCreatures();w.m_projectiles.clear();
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
    // A separate, real-time simulation of native class primaries.
    // Both trials walk in from the same point. One presses the attack and
    // one also reacts to heavy windups. No health lock, injected damage,
    // repositioning, automatic consumables or skill bonuses after joining.
    void duel(Spawn &post,float radius,bool react,int roleClass=ClassWarrior,int kit=0) {
        auto &v=*w.m_wick;
        const auto original=v.record;
        const unsigned priorPhases=v.phases;
        v.record.bosses&=~bit(s);
        v.phases&=~(3u<<(2*s));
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
        const bool ranged=roleClass==ClassMage || roleClass==ClassRanger;
        if(!s) {
            const starter::Loadout *options=nullptr;
            starter::loadouts(roleClass,options);
            e.equipment.weaponRight=starter::piece(options[kit].right);
            if(options[kit].left>=0)e.equipment.weaponLeft=starter::piece(options[kit].left);
            if(!standalone()) {
                e.equipment.weaponRight.level=short(siteLevel(s));
                if(options[kit].left>=0)e.equipment.weaponLeft.level=short(siteLevel(s));
            }
        }
        else {
            // Same two-handed family as the new character with a found
            // blue weapon and two green pieces of iron armor at site level.
            auto dress=[&](Item &item,int category,int id,int rarity) {
                item.category=static_cast<unsigned char>(category);
                item.id=static_cast<unsigned char>(id);
                item.level=short(siteLevel(s));item.material=ItemMaterialIron;
                item.rarity=static_cast<unsigned char>(rarity);
            };
            dress(e.equipment.weaponRight,ItemCategoryWeapon,WeaponGreatsword,ItemRarityBlue);
            dress(e.equipment.chest,ItemCategoryChest,0,ItemRarityGreen);
            dress(e.equipment.feet,ItemCategoryFeet,0,ItemRarityGreen);
        }
        e.hp=hero.maxHP();
        const float initial=e.hp;
        post.spawnRadius=radius;
        stand(A,post.position+Point(0,14,0));
        hero.m_fallStartHeight=float(e.position[2]);
        w.setLocalPlayer(&hero);
        constexpr int frame=20;
        int ms=0,first=-1,firstTaken=-1,rolls=0,hits=0,taken=0,swings=0,heavy=0;
        int shortest=9999,longest=0,lastMove=-1,lastTime=-1,phaseCount=0;
        float hp=0,full=0,loss=0,received=0,peak=0;
        bool precise=true;
        while(ms<90000 && e.hp>0.f && !downed::isDowned(hero) && !defeated(w,s)) {
            auto *c=enemy();
            if(!c && ms>=1200)break;
            if(c) {
                const auto &b=c->m_entityData;
                hp=b.hp;full=c->maxHP();
                phaseCount=(std::max)(phaseCount,int(b.speechExpression));
                Vec direction(b.position-e.position);
                direction[2]=0;
                float gap=std::sqrt(direction.squaredLength());
                if(gap>.005f)direction*=1.f/gap;
                else direction={0.f,-1.f,0.f};
                e.attackRotation=direction;
                e.rotation[2]=std::atan2(-direction[0],direction[1])*57.29578f;
                e.binaryToggles.faceAim=true;
                const float edge=gap-b.appearance.size[0]*.5f;
                e.acceleration=direction*(edge>(ranged?8.f:1.55f)?80.f:0.f);
                fight::Sample a;
                if(fight::sample(*c,a)) {
                    const float power=fight::motion[a.move].power;
                    if(power>0 && (lastMove!=a.move || lastTime>a.elapsed)) {
                        shortest=(std::min)(shortest,a.wind);
                        longest=(std::max)(longest,a.wind);
                        heavy+=power>=1.25f;
                    }
                    lastMove=a.move;lastTime=a.elapsed;
                    const int left=a.wind-a.elapsed;
                    if(react && power>=1.25f && left>0 && left<=160 &&
                       e.rollTime<=0 && e.stunTime<=0 && e.actionLockTime<=0 &&
                       (e.flags&((1<<CreatureFlagOnGround)|(1<<CreatureFlagInWater))) &&
                       combat_moves::affords(hero.m_stamina,combat_moves::RollStamina) &&
                       combat_moves::evadeLockMs(hero)<=0) {
                        // Same impulse and stamina price as moveCharacter.
                        Vec side(-direction[1],direction[0],0.f);
                        const Vec offset(e.position-post.position);
                        if(side.dot(offset)>0.f)side=-side;
                        e.velocity=side*40.f+Vec(0,0,5);
                        e.rollTime=RollDurationMs;e.currentAbility=AbilityNone;
                        hero.m_stamina-=combat_moves::RollStamina;
                        ++rolls;
                    }
                }
                const auto pose=Pose(b.buildingModel);
                const bool ready=pose!=Pose::Waken && pose!=Pose::Transform && edge<(ranged?16.f:3.35f);
                if(combo::drive(hero,w.getClock(),frame,ready,false,gap<7.f,combo::DirNone))++swings;
            }
            ServerUpdates out;
            w.enterRegions();w.update(frame,&out,nullptr);w.leaveRegions();
            ms+=frame;duelMs+=frame;
            float reported=0;
            for(const auto &h:out.hits)if(h.hitType==HitTypeDamage && h.damage>0) {
                if(h.targetId==subject && h.attackerId==A) {
                    if(first<0)first=ms;
                    ++hits;loss+=h.damage;reported+=h.damage;
                }
                if(h.targetId==A && h.attackerId==subject) {
                    if(firstTaken<0)firstTaken=ms;
                    ++taken;received+=h.damage;peak=(std::max)(peak,h.damage/initial);
                }
            }
            if(c) {
                const float after=enemy()?(std::max)(0.f,enemy()->m_entityData.hp):0.f;
                if(reported>0)precise&=std::abs(hp-after-reported)<.01f;
                hp=after;
            }
        }
        const bool won=defeated(w,s);
        const char *result=won?"win":e.hp<=0.f || downed::isDowned(hero)?"fell":"timeout";
        log<<(roleClass==ClassWarrior?"DUEL ":"PRIMARY ")<<"site="<<s<<" mode="<<(react?"roll":"press")
           <<" level="<<siteLevel(s)<<" class="<<roleClass<<" weapon="
           <<(s?"blue-greatsword":roleClass==ClassMage?"staff":roleClass==ClassRogue?"daggers":
              roleClass==ClassRanger?(kit?"boomerang":"bow"):"knotted-club")<<" result="<<result<<" ms="<<ms
           <<" player="<<initial<<","<<e.hp<<" boss="<<full<<","<<hp<<" phase="<<phaseCount
           <<" swings="<<swings<<" hits="<<hits<<" dealt="<<loss<<" first_hit="<<first
           <<" taken="<<taken<<" incoming="<<received<<" peak_share="<<peak<<" first_taken="<<firstTaken
           <<" wind_ms="<<(shortest==9999?0:shortest)<<","<<longest<<" heavy="<<heavy<<" rolls="<<rolls
           <<" reports="<<precise<<std::endl;
        expect(precise && full>0 && hits>0 && std::isfinite(loss) && (won || e.hp<=0.f || downed::isDowned(hero)),
               "unassisted damage resolves with measured outcome");
        w.setLocalPlayer(nullptr);
        post.spawnRadius=0;leave(A);w.resetCreatures();w.m_projectiles.clear();
        v.record=original;v.phases=priorPhases;
        v.grace[s]=v.director[s]=v.scene[s]=0;
    }
    void dangerousFloor() {
        if(s!=5 && s!=7 && s!=8 && s!=9)return;
        const int x=sites[s].x()-25,y=sites[s].y()+34;
        expect(hazard(s,x,y),"dangerous floor tile present");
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

        // Repeat on a local hero. Neither a guest-only relay nor two
        // presentations of the same burn is a valid local result.
        auto &hero=*get(A);
        if(!hero.m_playerData)hero.m_playerData=new Creature::PlayerData;
        hero.m_inventory.m_inventoryTabs.resize(InventoryTabCount);
        hero.m_entityData.hp=hero.maxHP();
        stand(A,at);
        w.setLocalPlayer(&hero);
        const auto local=visit.contacts;
        frames(440);
        expect(visit.contacts==local,"local warning has no damage number");
        frames(960);
        expect(visit.contacts==local+1 && hero.m_entityData.hp<hero.maxHP(),
               "one local damage number on the first floor pulse");
        w.setLocalPlayer(nullptr);
        leave(A);
    }
    int run() {
        if(!active(w) || !w.m_wick->writable || w.m_client || !w.m_creatures.empty() ||
           w.m_wick->record.bosses || w.m_wick->record.gates)return 8;
        const auto began=Clock::now();
        // Set passage flags in this disposable encounter fixture. The separate
        // story survey requires actual choices and interactions on each route.
        for(int i:{0,2,4,3,5,8,6,9,10,13,7,11,12}) {
            s=i;
            const int x=sites[i].x()/256,y=sites[i].y()/256;
            w.generateZone(x,y);
            auto *z=w.zone(x,y);
            if(!z){expect(false,"missing generated zone");continue;}
            if(i)expect(slain(w,tag(i,1)),"closed gate suppresses foes");
            for(int r=0;r<Roads;++r)if(links[r].b==i)w.m_wick->record.gates|=bit(r);
            std::vector<std::pair<Spawn *,float>> actors;
            for(auto *post:z->m_spawns) {
                if(foe(post->questZone[2]))actors.emplace_back(post,post->spawnRadius);
                post->spawnRadius=0; // isolate opponents, leaving the measured spawn unchanged
            }
            for(auto &entry:actors) {
                auto *p=entry.first;
                const int id=kind(p->questZone[2]);
                if(id<0 || id>=fight::castSize || seen[id])continue;
                encounter(*z,*p,entry.second);
            }
            if(!i) {
                const auto other=std::find_if(actors.begin(),actors.end(),[&](const auto &a){
                    const int t=a.first->questZone[2];
                    return kind(t)==14 && !slain(w,t);
                });
                if(other==actors.end())expect(false,"independent specialist post");
                else specialists(*other->first,other->second);
            }
            if(i==2 || i==12) {
                const int requested=i==2?16:36;
                auto other=std::find_if(actors.begin(),actors.end(),[&](const auto &a){
                    const int t=a.first->questZone[2];
                    return kind(t)==requested && !slain(w,t);
                });
                if(other==actors.end())expect(false,"independent single fighter fixture");
                else isolated(*z,*other->first,other->second);
            }
            for(auto &entry:actors)if(slot(entry.first->questZone[2])==Boss) {
                duel(*entry.first,entry.second,false);
                duel(*entry.first,entry.second,true);
                if(!i) {
                    duel(*entry.first,entry.second,true,ClassRogue);
                    duel(*entry.first,entry.second,true,ClassMage);
                    duel(*entry.first,entry.second,true,ClassRanger);
                    duel(*entry.first,entry.second,true,ClassRanger,2);
                }
            }
            dangerousFloor();
            w.removeZone(x,y);
        }
        for(k=0;k<fight::castSize;++k)if(k!=1 && k!=13 && !seen[k])expect(false,"missing encounter");
        progression();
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
namespace cube::wick {
inline int fightSurvey(World &w,std::ostream &out) {
    fight_survey::Survey survey{w,out};
    return survey.run();
}
}
