// Patch 726: the choir's bird (ChoirBird.h). Included by WollayHeights.cpp after SkyReaches.inl, inside
// namespace cube::heights. The host's side: what the bird answers, how it travels with the traveler who
// carries it, where it sings, what the last verse wakes, and the record of the verses sung.
namespace {
using ChoirPoint=plasma::Vector<3,Fixed>;
using ChoirMove=plasma::Vector<3,float>;
enum ChoirPhase { ChoirRide=1, ChoirSing, ChoirFinale, ChoirHome };

unsigned choirRealm(World &w,const Creature &p) {
    unsigned realm=traveler::stamp(p.m_legacySeal.data())^unsigned(w.getSeed());
    for(char c:w.getName()) realm=(realm^static_cast<unsigned char>(c))*16777619u;
    return realm?realm:1u;
}
bool loadChoir(World &w,const Creature &p,int &stage) {
    BytesIO bytes; bool found=false;
    stage=0;
    if(!w.m_database.readOptional(traveler::key("nova/choir-bird/v1/",p.m_legacySeal.data()),bytes,found)) return false;
    if(!found) return true;
    if(bytes.size()!=sizeof(int)) return false;
    bytes.read(&stage,sizeof(stage));
    stage=std::clamp(stage,0,choir::Verses);
    return true;
}
void choirNotice(World &w,const Creature &p,int reply,int layer,long long bird,ServerUpdates &out,long long depth=0) {
    ServerUpdates::ScarPassage e{};
    e.player=p.m_id; e.worldSeed=w.getSeed(); e.reply=reply; e.layer=layer; e.anchor=bird; e.depth=depth;
    out.scarPassages.push_back(e);
}
// The bird speaks to every traveler in earshot (their own screens show the bubble within 12 blocks).
void choirSay(World &w,const Creature &bird,int line,ServerUpdates *out) {
    if(!out) return;
    for(const auto &entry:w.m_creatures) {
        const Creature *p=entry.second;
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer) continue;
        if(ChoirMove(p->m_entityData.position-bird.m_entityData.position).squaredLength()>40.f*40.f) continue;
        choirNotice(w,*p,choir::Say,line,bird.m_id,*out);
    }
}
// The verses this traveler has heard to the end, read once for the character and world (ChoirBird.h Memo).
int choirStage(World &w,Creature &p) {
    if(p.m_legacySeal==traveler::Seal{}) return 0;
    const unsigned realm=choirRealm(w,p);
    choir::Memo m=choir::recall(&w,p.m_id,w.getSeed());
    if(m.realm!=realm) {
        int stage=0;
        if(!loadChoir(w,p,stage)) return 0;
        m.realm=realm; m.stage=stage; m.told=false;
        choir::keep(&w,p.m_id,w.getSeed(),m);
    }
    return m.stage;
}
void choirSung(World &w,Creature &p,int stage) {
    choir::Memo m=choir::recall(&w,p.m_id,w.getSeed());
    m.realm=choirRealm(w,p); m.stage=stage;
    choir::keep(&w,p.m_id,w.getSeed(),m);
}
// Where a verse is sung: the inscription stone before the Choir Court's leader, the lip of the Halo Crown's
// star-well, the white cairn beside the whale's skull. The bird's own centre when it sits there.
ChoirPoint choirPulpit(const Zone &z,int site,float tall) {
    const auto &s=reaches[site];
    const int F=reachFloor(z,site);
    if(site==ChoirCourt) return {Fixed(worldX(z,s.u+1))+.5f,Fixed(worldY(z,s.v))+.5f,Fixed(F+2)+tall*.5f+.12f};
    if(site==HaloCrown) return {Fixed(worldX(z,s.u-1))+.5f,Fixed(worldY(z,s.v))+.5f,Fixed(F+2)+tall*.5f+.06f};
    return {Fixed(worldX(z,s.u+8))+.5f,Fixed(worldY(z,spineV(s.v,8)-6))+.5f,Fixed(F+4)+tall*.5f+.06f};
}
void choirNotes(const ChoirPoint &at,int count,float rise,ServerUpdates *out) {
    if(!out) return;
    ServerUpdates::ParticlePacket notes;
    notes.position=at; notes.count=count; notes.size=.16f; notes.spread=.7f;
    notes.acceleration={0.f,0.f,rise}; notes.color={.98f,.88f,.52f,.9f};
    out->particles.push_back(notes);
}
void choirCall(const ChoirPoint &at,int sound,float pitch,float volume,ServerUpdates *out) {
    if(!out) return;
    ServerUpdates::SoundPacket call{};
    call.position=at; call.sound=sound; call.pitch=pitch; call.volume=volume;
    out->sounds.push_back(call);
}
// The place answers a finished verse: the court's pillars, the crown's halo.
void choirEcho(const Zone &z,int site,ServerUpdates *out) {
    const auto &s=reaches[site];
    const int F=reachFloor(z,site);
    const int ring=site==ChoirCourt?10:8;
    const float radius=site==ChoirCourt?9.f:6.9f,height=site==ChoirCourt?float(F+9):float(F+10);
    for(int k=0;k<ring;++k) {
        const float a=float(k)*6.2831853f/float(ring);
        choirNotes({Fixed(worldX(z,s.u))+.5f+radius*std::cos(a),Fixed(worldY(z,s.v))+.5f+radius*std::sin(a),Fixed(height)},5,1.4f,out);
    }
    choirCall({Fixed(worldX(z,s.u))+.5f,Fixed(worldY(z,s.v))+.5f,Fixed(F+4)},SoundMagic0256,site==ChoirCourt?.84f:1.f,.5f,out);
}
// A step through the air toward a point; true when it is reached.
bool choirWing(Creature &bird,const ChoirPoint &target,float speed,float seconds) {
    auto &e=bird.m_entityData;
    const ChoirMove gap(target-e.position);
    const float span=gap.length();
    if(span<.05f || span>70.f) { e.position=target; return true; }
    const float step=(std::min)(span,speed*seconds);
    e.position=e.position+ChoirPoint(gap*(step/span));
    return step>=span-.001f;
}

// The bird while it is away from its roost on a traveler's errand. False hands it back to RookeryFlight.
bool choirFlight(ChoirLead &lead,int homeX,int homeY,int homeFloor,Creature &bird,World &w,int ms,ServerUpdates *out) {
    auto &e=bird.m_entityData;
    const auto size=e.appearance.size;
    const float seconds=(std::min)(ms,350)*.001f;
    const ChoirPoint before=e.position;
    const int zx=homeX/256,zy=homeY/256;
    Zone *zone=w.zone(zx,zy);
    Creature *leader=lead.phase==ChoirHome?nullptr:w.creatureByID(lead.leader);
    bool perched=false;
    float facing=e.rotation[2];
    bool faced=false;
    if(lead.phase!=ChoirHome) {
        if(!zone || !zone->m_skyFloor || !leader || leader->m_entityData.hp<=0.f ||
           leader->m_entityData.hostilityType!=HostilityPlayer) lead.phase=ChoirHome;
        else {
            // The traveler has left the islands: it does not follow below them.
            const auto &p=leader->m_entityData.position;
            const float dx=float(p[0])-float(zx*256+128),dy=float(p[1])-float(zy*256+128);
            if(std::abs(dx)>200.f || std::abs(dy)>200.f || float(p[2])<float(zone->m_skyFloor)-30.f) {
                choirSay(w,bird,choir::TooLow,out); lead.phase=ChoirHome;
            }
        }
        if(lead.phase==ChoirHome) leader=nullptr;
    }
    if(lead.phase==ChoirRide) {
        const auto &L=leader->m_entityData;
        const ChoirMove pace3(L.velocity);
        const float pace=std::hypot(pace3[0],pace3[1]);
        const bool settled=pace<2.4f && std::abs(pace3[2])<2.f && (L.flags&(1u<<CreatureFlagOnGround)) &&
                           !L.binaryToggles.gliding;
        const float yaw=L.rotation[2]*.0174532925f;
        const ChoirMove right(std::cos(yaw),std::sin(yaw),0.f),ahead(-std::sin(yaw),std::cos(yaw),0.f);
        const auto body=L.appearance.size;
        if(settled) {
            // On the shoulder.
            const ChoirPoint seat=L.position+ChoirPoint(right*(.5f*body[0]+.04f))+ChoirPoint(0,0,body[2]*.30f+size[2]*.5f);
            const bool on=choirWing(bird,seat,9.f,seconds);
            perched=on; if(on){facing=L.rotation[2];faced=true;}
        } else {
            // Beside the glider, the runner, the climber.
            const ChoirPoint wingtip=L.position+ChoirPoint(right*1.6f-ahead*.5f)+ChoirPoint(0,0,body[2]*.5f+.8f);
            choirWing(bird,wingtip,(std::max)(15.f,pace*1.3f+7.f),seconds);
        }
        lead.remarkMs=(std::max)(0,lead.remarkMs-ms);
        if(settled) {
            const int u=int(L.position[0])-zx*256,v=int(L.position[1])-zy*256,h=int(L.position[2]);
            int site=-1;
            for(int i=ChoirCourt;i<=WhaleRest;++i) {
                const auto &s=reaches[i];
                const int du=u-s.u,dv=v-s.v,dz=h-reachFloor(*zone,i);
                if(du*du+dv*dv<=(s.r+1)*(s.r+1) && dz>=-3 && dz<=13) site=i;
            }
            const int stage=choirStage(w,*leader);
            if(site<0) lead.seen=-1;
            else if(site-ChoirCourt!=stage) {
                if(lead.seen!=site && !lead.remarkMs) {
                    lead.seen=site; lead.remarkMs=6000;
                    choirSay(w,bird,site-ChoirCourt<stage?choir::Sung:choir::NotYet,out);
                }
            } else {
                const ChoirPoint pulpit=choirPulpit(*zone,site,size[2]);
                const float px=float(L.position[0]-pulpit[0]),py=float(L.position[1]-pulpit[1]);
                if(px*px+py*py<=8.f*8.f) {
                    lead.phase=ChoirSing; lead.site=site; lead.step=0; lead.ms=0; lead.arrived=false;
                } else if(lead.seen!=site && !lead.remarkMs) {
                    lead.seen=site; lead.remarkMs=6000;
                    choirSay(w,bird,choir::Near0+stage,out);
                }
            }
        }
    } else if(lead.phase==ChoirSing || lead.phase==ChoirFinale) {
        const ChoirPoint pulpit=choirPulpit(*zone,lead.site,size[2]);
        lead.ms+=ms;
        if(!lead.arrived) {
            if(choirWing(bird,pulpit,11.f,seconds) || lead.ms>7000) { e.position=pulpit; lead.arrived=true; lead.ms=0; }
        } else {
            e.position=pulpit; perched=true; facing=90.f; faced=true; // it sings to the west, as the figures look
            const int verse=lead.site-ChoirCourt;
            if(lead.phase==ChoirSing) {
                static const int at[]={600,5400,10200};
                if(lead.step<3 && lead.ms>=at[lead.step]) {
                    choirSay(w,bird,choir::Verse0+3*verse+lead.step,out);
                    choirCall(pulpit,SoundBird1+(verse+lead.step)%3,1.f+.09f*float(lead.step)-.06f*float(verse),.55f,out);
                    choirNotes(pulpit+ChoirPoint(0,0,.4f),6+2*lead.step,1.1f,out);
                    ++lead.step;
                } else if(lead.step==3 && lead.ms>=15000) {
                    // The verse is sung: kept for this traveler whatever happens next.
                    const int sung=verse+1;
                    if(choirStage(w,*leader)<sung) {
                        const auto key=traveler::key("nova/choir-bird/v1/",leader->m_legacySeal.data());
                        w.m_database.writeAtomically([&]{ return w.m_database.write(key,reinterpret_cast<const char*>(&sung),sizeof(sung)); });
                        choirSung(w,*leader,sung);
                    }
                    if(out) choirNotice(w,*leader,choir::Stage,choirStage(w,*leader),bird.m_id,*out);
                    if(lead.site!=WhaleRest) {
                        choirEcho(*zone,lead.site,out);
                        choirSay(w,bird,choir::Next0+verse,out);
                        lead.phase=ChoirRide; lead.seen=lead.site; lead.remarkMs=6000;
                    } else {
                        // The one that came down before them answers.
                        const auto &s=reaches[WhaleRest];
                        const ChoirPoint rest(Fixed(worldX(*zone,s.u))+.5f,Fixed(worldY(*zone,s.v))+.5f,Fixed(reachFloor(*zone,WhaleRest)));
                        if(out) for(const auto &entry:w.m_creatures) {
                            const Creature *p=entry.second;
                            if(!p || p->m_entityData.hostilityType!=HostilityPlayer ||
                               ChoirMove(p->m_entityData.position-rest).squaredLength()>260.f*260.f) continue;
                            ServerUpdates::ScarPassage answer{};
                            answer.player=p->m_id; answer.worldSeed=w.getSeed(); answer.reply=choir::Answer;
                            answer.position=rest; answer.anchor=bird.m_id;
                            out->scarPassages.push_back(answer);
                        }
                        choirCall(pulpit,choir::AnswerSong,1.f,.9f,out);
                        lead.phase=ChoirFinale; lead.step=0; lead.ms=0;
                    }
                }
            } else {
                static const int at[]={7000,15000,24000};
                static const int words[]={choir::Heard,choir::Gift,choir::Farewell};
                if(lead.step<3 && lead.ms>=at[lead.step]) {
                    choirSay(w,bird,words[lead.step],out);
                    if(lead.step==0) choirCall(pulpit,choir::AnswerSong,.94f,.8f,out);
                    if(lead.step==1) {
                        // What the sky leaves: a thing of the old makers at the traveler's feet, and the bird's own plume.
                        const auto &at2=leader->m_entityData.position;
                        const int level=landLevel(w,int(at2[0]),int(at2[1]));
                        Item relic=w.randomItem(level,ItemRarityYellow); relic.rarity=ItemRarityYellow; // always gold: the sky's own gift
                        w.dropReservedItem(relic,at2+ChoirPoint(.8f,.3f,.5f),0.f,1.f,nullptr,leader);
                        w.dropReservedItem(skyGood(87),at2+ChoirPoint(-.6f,.7f,.5f),0.f,1.f,nullptr,leader);
                        choirNotes(at2+ChoirPoint(0,0,1.2f),14,1.6f,out);
                        choirCall(at2,SoundLevelUp2,1.f,.5f,out);
                    }
                    ++lead.step;
                } else if(lead.step==3 && lead.ms>=29000) lead.phase=ChoirHome;
            }
        }
    }
    if(lead.phase==ChoirHome) {
        // Level over the islands to its own garden, then down to the roost.
        const ChoirPoint roost(Fixed(homeX)+.5f,Fixed(homeY)+.5f,Fixed(homeFloor)+size[2]*.5f+3.f);
        const float dx=float(roost[0]-e.position[0]),dy=float(roost[1]-e.position[1]);
        const float wide=std::hypot(dx,dy);
        ChoirPoint target=roost;
        if(wide>9.f) target[2]=(std::max)(e.position[2],roost[2]+Fixed(9.f));
        if((choirWing(bird,target,14.f,seconds) && wide<=9.f) || !zone) { lead=ChoirLead{}; return false; }
    }
    e.velocity=ChoirMove(e.position-before)*(1.f/(ms*.001f));
    e.acceleration={0,0,0};
    if(perched) e.velocity={0,0,0};
    if(faced) e.rotation[2]=facing;
    else if(e.velocity[0]*e.velocity[0]+e.velocity[1]*e.velocity[1]>.025f) {
        const float targetYaw=std::atan2(-e.velocity[0],e.velocity[1])*57.2957795f;
        const float turn=std::remainder(targetYaw-e.rotation[2],360.f);
        e.rotation[2]+=std::clamp(turn,-seconds*320.f,seconds*320.f);
    }
    e.questZone[2]=perched?rookery::Perched:rookery::Flying;
    return true;
}
} // namespace

// The verses a traveler has heard, sent once when they arrive so their own screen knows whether the bird
// still has anything to ask of them (WorldUpdate.cpp, beside the moonwake pages).
void restoreChoir(World &w,Creature &p,ServerUpdates &out) {
    if(w.m_client || p.m_legacySeal==traveler::Seal{}) return;
    const unsigned realm=choirRealm(w,p);
    choir::Memo m=choir::recall(&w,p.m_id,w.getSeed());
    if(m.realm==realm && m.told) return;
    const int stage=choirStage(w,p);
    m=choir::recall(&w,p.m_id,w.getSeed());
    if(m.realm!=realm) return; // the record could not be read; asked again next time
    m.told=true; choir::keep(&w,p.m_id,w.getSeed(),m);
    choirNotice(w,p,choir::Stage,stage,0,out);
}
// Patch 726: the reward. A traveler who has heard the whole song surges twice in one leap (WollayJourney.cpp).
bool choirWings(World &w,Creature &p) { return !w.m_client && choirStage(w,p)>=choir::Verses; }
// The traveler's answer to the bird (GameController's CloudParrotView.inl sends it).
void choirTalk(World &w,Creature &p,const Interaction &i,ServerUpdates &out) {
    if(w.m_client || p.m_entityData.hp<=0.f || p.m_entityData.hostilityType!=HostilityPlayer ||
       p.m_legacySeal==traveler::Seal{} || std::memcmp(i.homeOwner,p.m_legacySeal.data(),16)) return;
    Creature *bird=nullptr;
    for(const auto &entry:w.m_creatures) {
        Creature *c=entry.second;
        if(!c || c->m_entityData.spawnSlot!=i.position) continue;
        const auto &e=c->m_entityData;
        if(e.hp>0.f && choir::bird(e.race,e.questZone[2],e.hostilityType,e.name)) { bird=c; break; }
    }
    auto *flight=bird?dynamic_cast<RookeryFlight*>(bird->m_behavior):nullptr;
    if(!flight || ChoirMove(bird->m_entityData.position-p.m_entityData.position).squaredLength()>8.f*8.f) return;
    Zone *zone=w.zone(flight->homeX()/256,flight->homeY()/256);
    if(!zone || !reachesStand(w,*zone)) return;
    const int stage=choirStage(w,p);
    auto &lead=flight->lead;
    const bool mine=lead.leader==p.m_id && lead.phase!=0;
    const bool taken=lead.phase!=0 && lead.phase!=ChoirHome && !mine;
    if(i.homeRevision==choir::Ask) {
        if(stage>=choir::Verses) { choirNotice(w,p,choir::Stage,stage,bird->m_id,out); return; }
        if(taken) { choirNotice(w,p,choir::Say,choir::Busy,bird->m_id,out); return; }
        if(mine && lead.phase!=ChoirRide) return;
        choirNotice(w,p,choir::Offer,stage,bird->m_id,out,mine?1:0);
    } else if(i.homeRevision==choir::Carry) {
        if(stage>=choir::Verses || taken || mine) return;
        lead=ChoirLead{}; lead.leader=p.m_id; lead.phase=ChoirRide;
        choirSay(w,*bird,choir::Go0+stage,&out);
        choirCall(bird->m_entityData.position,SoundBird2,1.12f,.4f,&out);
    } else if(i.homeRevision==choir::Release) {
        if(!mine || lead.phase!=ChoirRide) return;
        choirSay(w,*bird,choir::GoHome,&out);
        lead.phase=ChoirHome;
    }
}
