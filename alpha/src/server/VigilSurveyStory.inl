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
    if(reload) {
        // This visitor left one genuine, unacknowledged award on disk. Hold
        // the rejoining socket in its loading phase across several heartbeats.
        a->m_awaitingField=true;
        step(4500);
        log.check(a!=w.m_localPlayer&&out.pickedUpItems.empty(),20,"pending parcel withheld before field readiness");
        a->m_awaitingField=false;
    }
    step(800);
    Stamp undelivered;
    auto act=[&](Creature *p,int i,int k,int answer,Notice expected) {
        // Generate the subject's owning sector, not a synthetic center address.
        Pad pos{0,0};
        if(k>=FirstNPC&&k<=FirstNPC+6)pos=npc(i,k-FirstNPC);
        if(k>=Cache&&k<=CacheEnd){const auto &c=goods::caches[i][k-Cache];pos={c.x,c.y};}
        if(k==Flame)pos=campPad(i);
        if(k==Shard)pos=shard(i);
        if(k==Find)pos=relic(i);
        if(k==Coffer)pos=coffer(i);
        if(k==Trail||k==Trail2)pos=outpost(i,k-Trail);
        if(k>=Beacon&&k<=Beacon3)pos=brazier(k-Beacon);
        if(k>=Passage&&k<Passage+Roads)pos=portal(i);
        if(k>=Gate&&k<Gate+Roads)pos=axis(i,k-Gate,360);
        if(k>=Lift&&k<Lift+Roads)pos=axis(i,k-Lift,351);
        if(k==Wheel)pos=lever(i);
        Zone *zone=sector(w,i,pos.x,pos.y);
        if(!zone){log.check(false,i,"zone for request",k);return;}
        Interaction q;
        q.homeRevision=Request+answer;
        if(k==Andre&&answer>=100&&answer<200)q.pickupKey=v.party.at(p->m_id).book.bag.action;
        q.type=k>=FirstNPC&&k<=FirstNPC+6 ? InteractionTalk:InteractionUseObject;
        q.position={zone->m_position[0],zone->m_position[1],-1};
        if(k>=FirstNPC&&k<=FirstNPC+6) {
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
                // Use the same body origin as a standing player and the
                // wire client. The approach can be in a neighbouring zone.
                const int u=int(at[0])-sites[i].x(),vpos=int(at[1])-sites[i].y();
                if(!sector(w,i,u,vpos)){log.check(false,i,"missing approach",k);return;}
                at[2]+=Fixed(p->m_entityData.appearance.size[2]*.5f+.09f);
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
                log.check(gift->item.category!=ItemCategoryQuestItem,i,"world keys never enter tradable deliveries");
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
            if(message->player!=p->m_id||code==Sync||code==Pack||code==Carriage||code==Stores)continue;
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
        log.check(book.checkpoint==20&&book.shards==Shards&&!book.loose()&&book.capacity()==15&&book.charges==14&&book.bag.blue==1,20,"visitor flask");
        log.check(r.gifts==(1u<<(goods::Yuria-goods::Farron+1))-1,1,"every coal and trade inheritance");
        for(int i=0;i<Count;++i)for(int j=0;j<14&&goods::caches[i][j].amount;++j)
            log.check((book.bag.claimed[i]&bit(j))!=0,i,"individual collectible survives",j);
        log.check(book.chests==all&&book.honors==besieged,20,"one claim per reward");
        log.check((book.memories&bit(27))&&(r.quests&(Pardon|Refuse))==(right?Refuse:Pardon),
                  27,"Shira gift and Patches decision persist separately");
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
        generate(w,3);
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
        // A passport from the single-sector release has no terrain marker.
        // Only the disposable survey database gets this third visitor.
        auto *older=player(135,42);
        Passport old;old.checkpoint=2;old.shards=bit(1);old.charges=1;
        const auto oldKey=traveler::key("nova/ash/2/visitors/",older->m_legacySeal.data());
        log.check(w.m_database.write(oldKey,reinterpret_cast<const char *>(&old),40),2,"legacy visitor fixture");
        party.push_back(older);
        step(200);
        const auto here=arrival(2);
        const auto &seen=v.party[older->m_id].book;
        auto &at=older->m_entityData.position;
        log.check(at[0].raw==here[0].raw&&at[1].raw==here[1].raw&&int(at[2])==int(here[2])+1&&
            seen.checkpoint==2&&seen.charges==1&&seen.loose()==1,2,"legacy visitor at preserved fire with shards");
        v.party.erase(older->m_id);
        at=camp(0);
        step(200);
        log.check(where(at)==0,0,"visitor relocates only once");
        older->m_entityData.hp=0;
        step(150);
        old.shards|=bit(2);old.chests|=bit(1);
        log.check(w.m_database.write(oldKey,reinterpret_cast<const char *>(&old),sizeof(old)),2,"overlapping reconnect claim");
        older->m_entityData.hp=10;
        step(200);
        const auto &restored=v.party[older->m_id].book;
        log.check(where(at)==2&&restored.loose()==2&&restored.chests==bit(1)&&restored.charges==3,
            2,"death refill preserves other session claims");
        #include "VigilSupplySurvey.inl"
        return;
    }
    auto road=[&](int j) {
        auto [i,dest]=links[j];
        if(j==1||j==19) {
            log.check(travel(r,1,dest),i,"new shrine destination visible",j);
            act(a,i,Flame,dest+1,Travelled);
        } else if(warp(j)||door(j))act(a,i,(warp(j)?Passage:Gate)+j,0,warp(j)?Travelled:Opened);
        else {
            const auto p=axis(i,j,352);
            const int x=sites[i].x()+p.x,y=sites[i].y()+p.y;
            a->m_entityData.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(ground(x,y))+1.15f};
            step(450);
        }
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
        for(int j=0;j<14&&goods::caches[i][j].amount;++j) {
            const auto &c=goods::caches[i][j];
            int before=v.party[a->m_id].book.bag.quantity[c.item];
            act(a,i,Cache+j,0,Found);
            log.check(v.party[a->m_id].book.bag.quantity[c.item]==before+c.amount,i,"physical supply added",j);
        }
        act(a,i,Flame,0,Rested);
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
            if(i==2) {
                log.check(!awakened(r,2),2,"empty nave before crossing");
                const auto &wall=sites[2];
                auto &body=a->m_entityData;
                const auto home=arrival(2);
                const auto book=v.party.at(a->m_id).book;
                for(int y:{vordtDoor().y,portal(2).y}) {
                    v.party.erase(a->m_id);
                    body.position={Fixed(wall.x())+.5f,Fixed(wall.y()+y)+.5f,Fixed(wall.z+1)};
                    step(100);
                    const auto &saved=v.party.at(a->m_id).book;
                    log.check(body.position[0].raw==home[0].raw && body.position[1].raw==home[1].raw &&
                              !awakened(r,2) && saved.checkpoint==book.checkpoint && saved.charges==book.charges &&
                              saved.shards==book.shards,2,"closed ledge reconnect returns to saved fire",y);
                }
                v.party.erase(a->m_id);
                body.position={Fixed(wall.x()),Fixed(wall.y()-66),Fixed(wall.z+1)};
                step(100);
                log.check(int(body.position[1])==wall.y()-66&&!awakened(r,2),2,"legal approach reconnect stays put");
                a->m_entityData.position={Fixed(sites[2].x()),Fixed(sites[2].y()-74),Fixed(sites[2].z+1)};
                step(100);
            }
            log.check(awakened(r,i),i,"ritual performed");
            engage(w,i,1,out);
            if(i==0||i==28) {
                const Point arena{Fixed(sites[i].x()),Fixed(sites[i].y()-44),Fixed(sites[i].z+1)};
                a->m_entityData.position=b->m_entityData.position=arena;
                b->m_downState=downed::Out;b->m_entityData.hp=0;
                step(80);
                log.check(v.party.at(b->m_id).spectator==i&&v.fallen.count(b->m_legacySeal),i,"expired player watches survivor");
                const auto id=b->m_id;
                v.party.erase(id);b->m_entityData.hp=1;step(100);
                log.check(b->m_entityData.hp==0&&v.party.at(id).spectator==i,i,"spectator exclusion survives reconnect");
                if(i==0) {
                    auto *ally=player(157,72);party.push_back(ally);
                    ally->m_entityData.position=arena;
                    a->m_entityData.position=arena+Point(42,0,0);
                    step(50);
                    log.check(v.party.at(id).spectatorTarget==ally->m_id,i,"live fighter replaces bystander immediately");
                    party.remove(ally);w.m_creatures.erase(ally->m_id);v.party.erase(ally->m_id);delete ally;
                    step(50);
                    const auto &viewer=v.party.at(id);
                    const auto notice=std::find_if(out.scarPassages.rbegin(),out.scarPassages.rend(),[&](const auto &msg) {
                        return msg.player==id&&msg.reply==Receipt+Observer;
                    });
                    log.check(phase(v.phases,i)&&viewer.spectator<0&&!viewer.spectatorTarget&&
                              notice!=out.scarPassages.rend()&&!notice->anchor&&!v.fallen.count(b->m_legacySeal),
                              i,"last fighter disconnect releases before boss grace ends");
                    a->m_entityData.position=arena;step(50);
                    log.check(viewer.spectator<0,i,"late arrival cannot revoke respawn");
                    // New solo death, with the encounter still active.
                    party.remove(a);v.party.erase(id);step(50);
                    log.check(phase(v.phases,i)&&v.party.at(id).spectator<0&&!v.fallen.count(b->m_legacySeal),
                              i,"solo death never enters spectator mode");
                    party.push_front(a);
                }
                engage(w,i,0,out);step(80);
                log.check(v.party.at(id).spectator==-1&&!v.fallen.count(b->m_legacySeal),i,"wipe releases spectator");
                b->m_downState=downed::None;b->m_entityData.hp=20;step(180);
                engage(w,i,1,out);
            }
            if(i==0||i==28)act(b,0,Flame,0,Busy);
            engage(w,i,2,out);
            log.check(phase(v.phases,i)==2,i,"phase projection");
            kill(w,t,out);kill(w,t,out);
            log.check(defeated(w,i)&&!phase(v.phases,i),i,"persistent victory");
            if(i==2)log.check(!(r.embers&bit(31))&&awakened(r,i),i,"arrival cleared on victory");
            act(a,i,Trophy,0,Rested);
            if(i==2) {
                // Wait longer than a door update and its full leaf travel.
                // Walk the central line into the spot where the cliff action
                // is offered with no passage or unlock command in between.
                step(1850);
                const auto &site=sites[2];
                const plasma::Vector<3,float> size(.92f,.92f,2.2f);
                v.party.erase(a->m_id);
                auto &atLedge=a->m_entityData.position;
                atLedge={Fixed(site.x())+.5f,Fixed(site.y()+portal(2).y)+.5f,Fixed(site.z+1)};
                step(100);
                log.check(int(atLedge[1])==site.y()+portal(2).y && defeated(w,2),2,"open ledge reconnect stays put");
                const int nearY=vordtDoor().y+6;
                int last=site.z;
                for(int y=nearY;y>=portal(2).y;--y) {
                    const int height=ground(site.x(),site.y()+y);
                    Point at{Fixed(site.x())+.5f,Fixed(site.y()+y)+.5f,Fixed(height)+1.15f};
                    log.check(std::abs(last-height)<=1&&!w.isBlocked(at,size,true)&&w.isOnGround(at,size),
                              i,"clear after Vordt",nearY-y);
                    last=height;
                }
            }
        }
        auto old=out.pickedUpItems.size();
        act(a,i,Coffer,0,hasBoss(i)?Remember:Granted);
        act(a,i,Coffer,0,Empty);
        log.check(out.pickedUpItems.size()==old+(hasBoss(i)?(i==0||i==15?2:1):0),i,"native claim exactly once");
        if(i==0||i==2||i==3||i==11||i==14||i==16||i==17||i==25)
            act(a,i,Find,0,Found);
        else act(a,i,Find,0,Found);
    };
    auto visit=[&](int i){explore(i);settle(i);};
    auto talk=[&](int i,int k=FirstNPC){act(a,i,k,int(right),Spoken);};
    log.check(!r.fires&&!r.story&&!r.bosses&&!r.gates,-1,"initial state");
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
    Interaction sip;sip.type=InteractionUseObject;sip.position={int(a->m_entityData.position[0])/256,int(a->m_entityData.position[1])/256,0};sip.homeRevision=Drink;
    interact(w,*a,sip,out,changed);interact(w,*a,sip,out,changed);
    log.check(v.party[a->m_id].book.charges==2,0,"one debit under repeated input");
    a->m_entityData.hp=0;step(200);a->m_entityData.hp=10;step(700);
    log.check(v.party[a->m_id].book.charges==3&&where(a->m_entityData.position)==0,0,"death refill");
    road(0);log.check(!lit(r,2),1,"High Wall hidden before embedding");visit(1);
    log.check(lit(r,2)&&travel(r,1,2),1,"High Wall open on embed");
    act(a,1,Andre,0,Smith);act(b,1,Shard,0,Found);
    const auto actionBeforeSplit=v.party.at(a->m_id).book.bag.action;
    act(b,1,Andre,101,Rejected); // No Ashen flask on this guest.
    act(a,1,Andre,105,Rejected); // Four charges available.
    act(a,1,Andre,103,Prepared);
    log.check(v.party[a->m_id].book.charges==1&&v.party[a->m_id].book.bag.blue==3,1,"allot blue");
    log.check(v.party.at(a->m_id).book.bag.action==actionBeforeSplit+1,1,"one committed flask allocation");
    act(a,1,Andre,101,Prepared);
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
    act(a,1,Flame,21,Locked);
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
    if(right)talk(27,Secondary);
    settle(27);road(27);visit(28);
    if(right)talk(27,Secondary);
    log.check(!(v.party[a->m_id].book.memories&bit(27)),27,"no substitute for Shira");
    talk(27);
    log.check((v.party[a->m_id].book.memories&bit(27))&&
              (r.quests&(Pardon|Refuse))==(right?unsigned(Refuse):0u),27,"Shira leaves the Lapp choice alone");
    if(!right)talk(27,Secondary);
    talk(27);
    act(a,27,Ritual,0,Invoked);road(28);visit(29);talk(23);
    visit(20);
    for(int n=goods::Farron;n<=goods::Yuria;++n) {
        act(a,1,n<goods::Captain?Andre:FirstNPC+4,200+n,Handed);
        log.check((r.gifts&goods::giftBit(n))&&!v.party[a->m_id].book.bag.quantity[n],1,"gift receipt",n);
    }
    act(a,20,Flame,0,Rested);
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
