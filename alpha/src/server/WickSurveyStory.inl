#pragma once
// Included at file scope by the opt-in, pre-listener host survey only.
#include "cube/WickRuntime.h"
#include "cube/WickMail.h"
#include "cube/WickRoster.h"
#include "cube/Spawn.h"
#include "cube/World.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include <algorithm>
#include <ostream>
#include <string>

namespace cube::wick {
namespace story_detail {
struct Log {
    std::ostream &out;
    int errors=0;
    void check(bool good,int site,const char *what,int detail=-1) {
        out<<(good?"PASS":"FAIL")<<" site="<<site<<" "<<what;
        if(detail>=0)out<<" "<<detail;
        out<<std::endl;
        if(!good)++errors;
    }
};

inline Zone *generate(World &w,int i) {
    int x=sites[i].x()/256,y=sites[i].y()/256;
    if(!w.zone(x,y))w.generateZone(x,y);
    return w.zone(x,y);
}

// Drive actual host requests and the persistent ledgers. The combat survey
// exercises live fights separately. Here kill() marks their resolved outcome
// so the state/interaction checks remain deterministic under both choices.
inline void story(World &w,Log &log,bool right,bool reload) {
    auto &v=*w.m_wick;
    auto &r=v.record;
    auto player=[&](long long id,int seal) {
        auto *p=new Creature(id);
        auto &e=p->m_entityData;
        e.hostilityType=HostilityPlayer;e.position=camp(0);
        e.level=seal==1?1:31;
        e.hp=20.f;e.classType=seal==1?ClassWarrior:ClassMage;
        e.appearance.size={1.f,1.f,2.f};
        p->m_awaitingField=false;
        p->m_legacySeal.fill(static_cast<unsigned char>(seal));
        w.m_creatures[id]=p;
        return p;
    };
    Creature *a=player(reload?131:31,1),*b=player(reload?133:33,2);
    std::list<Creature *> party{a,b};
    std::set<Zone *> changed;
    ServerUpdates out;
    auto step=[&](int ms) {
        while(ms>0) {
            const int dt=(std::min)(ms,50);
            w.m_clock+=dt;
            tick(w,party,dt,out,changed);
            ms-=dt;
        }
    };
    generate(w,0);
    step(800);
    log.check(standalone()&&active(w),0,"campaign authority");
    log.check(cap(w)==ceiling(r),0,"campaign level schedule");
    Stamp undelivered;
    auto act=[&](Creature *p,int i,int k,int answer,Notice expected) {
        Zone *zone=generate(w,i);
        if(!zone){log.check(false,i,"zone for request",k);return;}
        Interaction q;
        q.homeRevision=Request+answer;
        q.type=k==FirstNPC ? InteractionTalk:InteractionUseObject;
        q.position={zone->m_position[0],zone->m_position[1],-1};
        if(k==FirstNPC) {
            for(int n=0;n<int(zone->m_spawns.size());++n) {
                auto *s=zone->m_spawns[n];
                if(s->questZone[2]!=tag(i,FirstNPC))continue;
                if(!w.creatureByID(s->creatureId)) {
                    auto *c=new Creature(s->creatureId);
                    auto &body=c->m_entityData;
                    body.hostilityType=s->hostilityType;body.questZone=s->questZone;
                    body.position=s->position;body.hp=20;
                    w.m_creatures[c->m_id]=c;
                }
                p->m_entityData.position=s->position;
                q.position[2]=n;break;
            }
        } else {
            for(int n=0;n<int(zone->m_objects.size());++n) {
                const auto &o=zone->m_objects[n];
                if(o.unused38!=tag(i,k))continue;
                Point at=o.position;
                if(k>=Gate && k<Lift) {
                    const int axis=o.rotation?0:1;
                    const int center=axis?sites[i].y():sites[i].x();
                    at[axis]+=Fixed(int(at[axis])<center?2:-2);
                } else at[1]+=Fixed(2);
                p->m_entityData.position=at;
                q.position[2]=n;break;
            }
        }
        if(q.position[2]<0){log.check(false,i,"missing subject",k);return;}
        const auto count=out.scarPassages.size(),awards=out.pickedUpItems.size();
        interact(w,*p,q,out,changed);
        auto gift=out.pickedUpItems.rbegin();
        for(size_t sent=awards;sent<out.pickedUpItems.size();++sent,++gift) {
            const auto stamp=ticket(gift->item);
            log.check(stamp.valid() && gift->creatureId==p->m_id,i,"gift receipt",k);
            if(stamp.valid()) {
                if(!reload && p==a && i==12 && k==Coffer && gift->item.modifier==0x5749000c) {
                    // Acknowledge only the other half of the last delivery.
                    undelivered=stamp;continue;
                }
                const auto ack=confirm(stamp);
                interact(w,*p,ack,out,changed);
                interact(w,*p,ack,out,changed);
            }
        }
        const bool replied=out.scarPassages.size()>count;
        const int result=replied?out.scarPassages.back().reply-Receipt:-1;
        log.check(replied && result==expected && out.scarPassages.back().player==p->m_id,i,"reply for subject",k);
        if(result!=expected)log.out<<" expected="<<int(expected)<<" actual="<<result<<" choice="<<answer<<std::endl;
        step(400);
    };
    constexpr unsigned all=bit(Count)-1,besieged=all&~(bit(1)|bit(13)),roads=bit(Roads)-1;
    constexpr unsigned pledges=bit(2)|bit(5)|bit(6)|bit(8);
    auto token=[&](int i){return i==2?0:i==5?1:i==8?2+int(right):4+int(right);};
    auto receipt=[&](Creature *p,int i,size_t prior) {
        const bool one=out.pickedUpItems.size()==prior+1;
        bool validItem=false;
        if(one) {
            const auto &got=out.pickedUpItems.back();
            const auto &item=got.item;
            validItem=got.creatureId==p->m_id && item.category==ItemCategoryQuestItem &&
                      item.modifier==0x57490100+token(i) && relicName(item)!=nullptr;
        }
        log.check(one && validItem && (v.party[p->m_id].book.memories&bit(i)),i,
                  p==a?"first quest token":"guest quest token",token(i));
    };
    const unsigned expectedStory=Copy|Iron|Ferry|Rain|Return|Roost|
        (right?Forgive|Bury|Release:Publish|Ring|Inherit);
    auto finalState=[&]() {
        log.check(r.fires==all && r.gates==roads && r.bosses==besieged,-1,"all fires gates and bosses");
        log.check(r.story==expectedStory && ceiling(r)>=sites[12].level,-1,"choice and cap");
        auto &passport=v.party[a->m_id].book;
        log.check(passport.checkpoint==12 && passport.chests==all && passport.honors==besieged,-1,"primary ledger");
        log.check(v.party[b->m_id].book.chests==bit(0) && v.party[b->m_id].book.honors==bit(0),-1,"separate visitor ledger");
        log.check(has(passport.memories,pledges) && has(v.party[b->m_id].book.memories,pledges),-1,"both visitors retain pledges");
    };
    if(reload) {
        finalState();
        log.check(out.pickedUpItems.size()==1,12,"only the unacknowledged half reappears");
        if(!out.pickedUpItems.empty()) {
            const auto &first=out.pickedUpItems.front();
            const auto id=ticket(first.item);
            log.check(id.valid() && first.creatureId==a->m_id && first.item.modifier==0x5749000c,
                12,"restored original final ring");
            const auto ack=confirm(id);
            interact(w,*b,ack,out,changed);
            step(5200);
            const auto retry=ticket(out.pickedUpItems.back().item);
            log.check(out.pickedUpItems.size()==2 && id.lo==retry.lo && id.hi==retry.hi,
                12,"other visitor cannot acknowledge this delivery");
            interact(w,*a,ack,out,changed);
            interact(w,*a,ack,out,changed);
            step(5200);
            log.check(out.pickedUpItems.size()==2,12,"owner receipt stops delivery retries");
        }
        for(int i=0;i<Count;++i) {
            int count=int(out.pickedUpItems.size());
            act(a,i,Coffer,0,Empty);
            if(pledges&bit(i)) {
                act(a,i,FirstNPC,int(!right),Spoken);
                act(b,i,FirstNPC,int(!right),Spoken);
                log.check(r.story==expectedStory,i,"token branch survives reopen",token(i));
            }
            log.check(int(out.pickedUpItems.size())==count,i,"no replay after cold reopen");
        }
        return;
    }
    log.check(r.fires==1 && !r.story && !r.bosses && !r.gates,-1,"initial state");
    log.check(cap(w)==6,0,"initial limit");
    const int initialLevel=b->m_entityData.level;
    b->m_entityData.level=cap(w);
    log.check(experience(w,tag(0,Boss),*b)==0,0,"limit stops experience");
    b->m_entityData.level=initialLevel;
    act(a,0,Gate,0,Locked);
    act(a,0,Flame,Count,Locked);
    a->m_entityData.position=camp(12);
    step(800);
    log.check(where(a->m_entityData.position)==0,12,"skip recovery");
    engage(w,0,1,out);
    act(b,0,Flame,0,Busy);
    log.check(phase(v.phases,0)==1,0,"rest veto leaves boss alone");
    engage(w,0,0,out);
    for(int slotNo=1;slotNo<=12;++slotNo) {
        const int t=tag(0,slotNo);
        if(!foe(t))continue;
        kill(w,t,out);
        log.check(slain(w,t),0,"ordinary death",slotNo);
        act(a,0,Flame,0,Rested);
        log.check(!slain(w,t) && a->m_entityData.hp==a->maxHP(),0,"healed and reset",slotNo);
        break;
    }
    for(int i:{0,1,2,3,8,9,4,5,6,10,13,11,7,12}) {
        log.check(accessible(r,i),i,"entry");
        auto *zone=generate(w,i);
        if(!zone){log.check(false,i,"missing district");return;}
        log.check(std::none_of(zone->m_objects.begin(),zone->m_objects.end(),[](const auto &o){
            return marked(o.unused38)&&slot(o.unused38)==130;
        }),i,"no old guide tablet");
        act(a,i,Flame,0,Rested);
        const bool encounter=(besieged&bit(i))!=0;
        if(encounter) {
            const int t=tag(i,Boss);
            engage(w,i,1,out);engage(w,i,2,out);
            log.check(phase(v.phases,i)==2,i,"second phase");
            kill(w,t,out);kill(w,t,out);
            log.check(defeated(w,i) && !phase(v.phases,i),i,"permanent boss result");
            log.check(cap(w)==ceiling(r),i,"guardian increases limit");
        }
        auto prior=out.pickedUpItems.size();
        act(a,i,FirstNPC,int(right),Spoken);
        if(pledges&bit(i))receipt(a,i,prior);
        const auto old=r.story;
        prior=out.pickedUpItems.size();
        act(a,i,FirstNPC,int(!right),Spoken);
        log.check(out.pickedUpItems.size()==prior,i,"no repeat speaker reward");
        if(pledges&bit(i)) {
            act(b,i,FirstNPC,int(!right),Spoken);
            receipt(b,i,prior);
            act(b,i,FirstNPC,int(right),Spoken);
            log.check(out.pickedUpItems.size()==prior+1,i,"no duplicate guest token",token(i));
        }
        log.check(r.story==old,i,"choice holds");
        auto count=out.pickedUpItems.size();
        act(a,i,Coffer,0,encounter?Remember:Granted);
        act(a,i,Coffer,0,Empty);
        log.check(out.pickedUpItems.size()==count+(encounter?2:1),i,"once-only claims");
        if(i==0) {
            act(b,0,Coffer,0,Remember);
            party.remove(b);w.m_creatures.erase(b->m_id);
            step(900);
            log.check(!v.party.count(b->m_id),0,"disconnect cleanup");
            delete b;b=player(36,2);party.push_back(b);
            step(900);act(b,0,Coffer,0,Empty);
        }
        if(i==9 || i==11 || i==13)act(a,i,Wheel,0,Opened);
        for(int j=0;j<shortcut;++j) {
            if(links[j].a!=i || j==9 || j==10)continue;
            act(a,i,Gate+j,0,Opened);
            log.check(has(r.gates,bit(j)),i,"gate held",j);
            if(j==6 || j==7) {
                const int other=links[j].b;generate(w,other);
                for(int from:{i,other}) {
                    act(a,from,Lift+j,0,Ascend);
                    step(3900);
                    log.check(where(a->m_entityData.position)==(from==i?other:i) && !v.party[a->m_id].transit,
                              i,"lift arrival",j);
                }
            }
        }
        if(i==9)act(a,0,Flame,2,Travelled);
    }
    finalState();
    act(a,12,Flame,1,Travelled);
    log.check(where(a->m_entityData.position)==0,0,"return to first fire");
    act(a,0,Flame,13,Travelled);
    log.check(where(a->m_entityData.position)==12,12,"return to ending");
    const auto acknowledged=out.pickedUpItems.size();
    step(38000);
    const auto repeat=ticket(out.pickedUpItems.back().item);
    log.check(undelivered.valid() && out.pickedUpItems.size()>acknowledged &&
        repeat.lo==undelivered.lo && repeat.hi==undelivered.hi,12,"failed delivery keeps original stamp");
    log.check(!v.scene[12] && !v.director[12],12,"ending resolves");
    finalState();
}
}

inline int surveyStory(World &w,const std::string &mode,std::ostream &out) {
    if(!active(w)||!standalone()||!w.m_wick->writable||w.m_client)return 6;
    if(mode!="wick-left"&&mode!="wick-right"&&mode!="wick-reload-left"&&mode!="wick-reload-right")return 7;
    story_detail::Log log{out};
    out<<"SURVEY "<<mode<<" seed="<<w.getSeed()<<" standalone="<<standalone()<<std::endl;
    w.prepareArrival();
    story_detail::story(w,log,mode.find("right")!=std::string::npos,mode.find("reload")!=std::string::npos);
    out<<"RESULT "<<mode<<" failures="<<log.errors<<std::endl;
    return log.errors!=0;
}
}
