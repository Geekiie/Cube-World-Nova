// Drive actual host requests and the persistent ledgers. The combat survey
// exercises live fights separately. Here kill() marks their resolved outcome
// so the state/interaction checks remain deterministic under both choices.
inline void story(World &w,Log &log,bool right,bool reload) {
    auto &v=*w.m_vigil;
    auto &r=v.record;
    auto player=[&](long long id,int seal) {
        auto *p=new Creature(id);
        auto &e=p->m_entityData;
        e.hostilityType=HostilityPlayer;e.position=camp(0);
        e.level=seal==1?1:31;
        e.hp=20.f;e.classType=seal==1?ClassWarrior:ClassMage;
        e.appearance.size={1.f,1.f,2.f};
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
    Stamp undelivered;
    auto act=[&](Creature *p,int i,int k,int answer,Notice expected) {
        Zone *zone=generate(w,i);
        if(!zone){log.check(false,i,"zone for request",k);return;}
        Interaction q;
        q.homeRevision=Request+answer;
        q.type=k>=FirstNPC&&k<=Tertiary ? InteractionTalk:InteractionUseObject;
        q.position={zone->m_position[0],zone->m_position[1],-1};
        if(k>=FirstNPC&&k<=Tertiary) {
            for(int n=0;n<int(zone->m_spawns.size());++n) {
                auto *s=zone->m_spawns[n];
                if(s->questZone[2]!=tag(i,k))continue;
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
                log.check(gift->item.category!=ItemCategoryQuestItem,i,"world keys never enter native inventory");
                if(!reload && p==a && i==20 && k==Coffer && !undelivered.valid()) {
                    // Acknowledge only the other half of the last delivery.
                    undelivered=stamp;continue;
                }
                const auto ack=confirm(stamp);
                interact(w,*p,ack,out,changed);
                interact(w,*p,ack,out,changed);
            }
        }
        // A crossing sends a director sync after the action, and the
        // traveler's personal book precedes both. Only inspect new replies.
        int result=-1;
        auto message=out.scarPassages.rbegin();
        for(auto n=out.scarPassages.size();n>count;--n,++message) {
            const int code=message->reply-Receipt;
            if(message->player!=p->m_id||code==Sync||code==Pack||code==Carriage)continue;
            result=code;break;
        }
        log.check(result==expected,i,"reply for subject",k);
        if(result!=expected)log.out<<" expected="<<int(expected)<<" actual="<<result<<" choice="<<answer<<std::endl;
        step(400);
    };
    constexpr unsigned all=bit(Count)-1,roads=bit(Roads)-1;
    constexpr unsigned besieged=all&~(bit(1)|bit(11)|bit(21)|bit(24)|bit(26));
    auto finalState=[&](){
        log.check(r.gates==roads&&r.bosses==besieged&&r.fires==all&&r.embers==besieged,-1,"territories and encounters");
        for(int n=0;n<Fires;++n)if(validFire(n))log.check(lit(r,n),n%Count,"fire persists",n);
        log.check((r.story&End)==(right?Release:Inherit)&&has(r.story,Flames|Contraption|Mimic|Pigment|Doll|Sword|Winch|Envoy|Crown|Egg|Return),20,"ending and campaign keys");
        log.check(has(r.quests,0xf0000000u|PromiseKept|(right?Stay|Tell|Nameless:Saved|Quiet|Vengeance|Name)),1,"linked visitor choices");
        const auto &book=v.party[a->m_id].book;
        log.check(book.checkpoint==20&&book.shards==Shards&&!book.loose()&&book.capacity()==15&&book.charges==15,20,"visitor flask");
        log.check(book.chests==all&&book.honors==besieged,20,"one claim per reward");
        const auto &guest=v.party[b->m_id].book;
        log.check(guest.chests==1&&guest.honors==1&&guest.shards==bit(1)&&guest.capacity()==3&&guest.checkpoint==0,0,"independent guest progression");
    };
    if(reload) {
        finalState();
        log.check(out.pickedUpItems.size()==1,20,"only one pending delivery");
        if(!out.pickedUpItems.empty()) {
            const auto id=ticket(out.pickedUpItems.front().item);
            auto ack=confirm(id);
            interact(w,*b,ack,out,changed);step(5200);
            auto retry=ticket(out.pickedUpItems.back().item);
            log.check(id.valid()&&out.pickedUpItems.size()==2&&id.lo==retry.lo&&id.hi==retry.hi,20,"cannot acknowledge another visitor's item");
            interact(w,*a,ack,out,changed);interact(w,*a,ack,out,changed);step(5200);
            log.check(out.pickedUpItems.size()==2,20,"owner receipt stops retries");
        }
        for(int i=0;i<Count;++i) {
            act(a,i,Coffer,0,Empty);
            if(Shards&bit(i))act(a,i,Shard,0,Empty);
            if(hasBoss(i))log.check(slain(w,tag(i,Boss)),i,"no revived boss");
        }
        const auto &court=sites[3];
        step(800);
        log.check(brokenCourt(v) && !w.getBlock(court.x(),court.y()-48,court.z-1,nullptr).isSolid() &&
            w.getBlock(court.x(),court.y()-48,court.z-GreatwoodDrop-1,nullptr).isSolid(),
            3,"lower court persists after reload");
        act(a,20,Flame,Count+3+1,Travelled);
        log.check(where(a->m_entityData.position)==3 &&
            int(a->m_entityData.position[2])==court.z-GreatwoodDrop+1,
            3,"restored victory fire reaches the pit");
        act(a,3,Trophy,21,Travelled);
        log.check(where(a->m_entityData.position)==20 && v.party[a->m_id].book.checkpoint==20,
            20,"return from restored pit");
        const auto end=r.story&End;
        act(a,20,Ritual,0,Missing);
        log.check((r.story&End)==end,20,"ending branch immutable");
        return;
    }
    auto road=[&](int j) {
        auto [i,dest]=links[j];
        act(a,i,(warp(j)?Passage:Gate)+j,0,warp(j)?Travelled:Opened);
        log.check(accessible(r,dest)&&(r.gates&bit(j)),i,"unlocked destination",j);
        if(warp(j))log.check(where(a->m_entityData.position)==dest,i,"passage arrival",j);
        if(elevator(j))for(int from:{i,dest}) {
            act(a,from,Lift+j,0,Ascend);
            if(from==i)act(b,0,Flame,0,Busy);
            step(3900);
            log.check(where(a->m_entityData.position)==(from==i?dest:i)&&!v.party[a->m_id].transit,from,"lift destination",j);
        }
    };
    auto explore=[&](int i) {
        log.check(accessible(r,i),i,"unlocked before arrival");
        act(a,i,Flame,0,Rested);act(a,i,Stone,0,Read);
        for(int k=0;k<outposts(i);++k) {
            act(a,i,Trail+k,0,Rested);
            act(a,i,Trail+k,i+1,Travelled);
            log.check(where(a->m_entityData.position)==i,i,"return from outpost",k);
        }
        if(i==11) {
            act(a,i,Shard,0,Missing);
            kill(w,tag(11,10),out);
        }
        if(Shards&bit(i)) {
            act(a,i,Shard,0,Found);act(a,i,Shard,0,Empty);
        }
    };
    auto settle=[&](int i) {
        if(hasBoss(i)) {
            const int t=tag(i,Boss);
            log.check(awakened(r,i),i,"ritual performed");
            engage(w,i,1,out);
            if(i==0||i==28)act(b,0,Flame,0,Busy);
            engage(w,i,2,out);
            log.check(phase(v.phases,i)==2,i,"phase projection");
            kill(w,t,out);kill(w,t,out);
            log.check(defeated(w,i)&&!phase(v.phases,i),i,"persistent victory");
            act(a,i,Trophy,0,Rested);
        }
        auto old=out.pickedUpItems.size();
        act(a,i,Coffer,0,hasBoss(i)?Remember:Granted);
        act(a,i,Coffer,0,Empty);
        log.check(out.pickedUpItems.size()==old+(hasBoss(i)?2:1),i,"native claim exactly once");
        if(i==0||i==2||i==3||i==11||i==14||i==16||i==17||i==25)
            act(a,i,Find,0,Found);
        else act(a,i,Find,0,Granted);
    };
    auto visit=[&](int i){explore(i);settle(i);};
    auto talk=[&](int i,int k=FirstNPC){act(a,i,k,int(right),Spoken);};
    log.check(r.fires==1&&!r.story&&!r.bosses&&!r.gates,-1,"initial state");
    act(a,0,Gate,0,Locked);act(a,0,Flame,Count,Locked);
    a->m_entityData.position=camp(12);step(800);
    log.check(where(a->m_entityData.position)==0,12,"skip recovery");
    explore(0);
    kill(w,tag(0,1),out);
    log.check(slain(w,tag(0,1)),0,"ordinary death");
    act(a,0,Flame,0,Rested);
    log.check(!slain(w,tag(0,1)),0,"ordinary reset");
    act(a,0,Ritual,0,Invoked);settle(0);
    act(b,0,Coffer,0,Remember);
    party.remove(b);w.m_creatures.erase(b->m_id);step(900);
    log.check(!v.party.count(b->m_id),0,"disconnect cleanup");
    delete b;b=player(36,2);party.push_back(b);step(900);act(b,0,Coffer,0,Empty);
    a->m_entityData.hp=1;
    Interaction sip;sip.type=InteractionUseObject;sip.position={sites[0].x()/256,sites[0].y()/256,0};sip.homeRevision=Drink;
    interact(w,*a,sip,out,changed);interact(w,*a,sip,out,changed);
    log.check(v.party[a->m_id].book.charges==3,0,"one debit under repeated input");
    a->m_entityData.hp=0;step(200);a->m_entityData.hp=10;step(700);
    log.check(v.party[a->m_id].book.charges==4&&where(a->m_entityData.position)==0,0,"death refill");
    road(0);act(a,1,Passage+1,0,Locked);visit(1);
    act(a,1,Andre,0,Smith);act(b,1,Shard,0,Found);
    road(1);visit(2);talk(2);act(a,2,Passage+2,0,Locked);
    road(12);talk(13);act(a,13,Ritual,0,Missing);road(2);
    visit(3);talk(3);talk(1,Secondary);talk(1,Secondary);road(3);
    visit(4);talk(4);road(5);explore(6);
    for(int j=0;j<3;++j) {
        log.check(!awakened(r,6),6,"requires all three beacons",j);
        act(a,6,Beacon+j,0,Invoked);
    }
    settle(6);road(6);explore(7);act(a,7,Ritual,0,Invoked);settle(7);
    act(a,7,Gate+8,0,Locked);road(7);visit(8);kill(w,tag(8,21),out);talk(7);
    road(4);visit(5);talk(5);talk(5,Secondary);talk(5,Tertiary);talk(5,Secondary);
    road(8);explore(9);talk(9,Secondary);talk(9,Tertiary);if(!right)talk(9);settle(9);
    road(10);visit(11);talk(11);act(a,11,Passage+17,0,Locked);road(11);
    visit(12);talk(12);road(9);visit(10);
    explore(13);talk(13);act(a,13,Ritual,0,Invoked);settle(13);
    road(13);explore(14);act(a,14,Gate+14,0,Locked);settle(14);
    road(15);visit(16);road(16);visit(17);
    road(14);explore(15);act(a,15,Wheel,0,Invoked);settle(15);road(30);
    act(a,11,Wheel,0,Invoked);road(17);visit(18);road(18);
    explore(19);act(a,19,Ritual,0,Invoked);settle(19);
    act(a,1,Passage+19,0,Locked);
    const int seats[]={Throne,Throne2,Throne3,Throne4};
    for(int k:seats)act(a,1,k,0,Invoked);
    if(right)talk(1);
    act(a,1,FirstNPC,0,Spoken);
    for(int j=0;j<11;++j)act(a,1,Andre,1,Reinforced);
    act(a,1,Andre,1,Missing);
    road(19);if(right)road(23);
    road(20);explore(21);act(a,21,Wheel,0,Missing);
    kill(w,tag(21,21),out);act(a,21,Wheel,0,Invoked);settle(21);
    road(21);visit(22);road(22);explore(23);act(a,23,Wheel,0,Invoked);settle(23);
    road(29);if(!right)road(23);
    visit(24);talk(24);road(24);visit(25);road(25);visit(26);talk(26);
    road(26);explore(27);act(a,27,Gate+27,0,Locked);kill(w,tag(27,19),out);
    talk(27,Secondary);settle(27);road(27);visit(28);talk(27);
    act(a,27,Ritual,0,Invoked);road(28);visit(29);talk(23);
    visit(20);
    if(right)talk(20);else act(a,20,Ritual,0,Invoked);
    log.check(v.scene[20]==5&&v.director[20]>0,20,"ending begins");
    act(a,20,Trophy,1,Busy);
    const auto acknowledged=out.pickedUpItems.size();
    step(38000);const auto repeat=ticket(out.pickedUpItems.back().item);
    log.check(undelivered.valid()&&out.pickedUpItems.size()>acknowledged&&repeat.lo==undelivered.lo&&repeat.hi==undelivered.hi,20,"failed delivery keeps original stamp");
    log.check(!v.scene[20]&&!v.director[20],20,"ending resolves");
    act(a,20,Trophy,1,Travelled);act(a,0,Flame,21,Travelled);
    finalState();
}
