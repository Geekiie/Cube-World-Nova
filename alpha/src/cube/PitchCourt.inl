namespace {
void pipeMotes(ServerUpdates &out,const Point &at,int pipe,int count,float size) {
    ServerUpdates::ParticlePacket steam;
    steam.type=ParticleGlow;steam.position=at;steam.count=count;steam.size=size;steam.spread=.57f;
    steam.acceleration={0,0,1.9f};steam.color=pipe?plasma::Vector<4,float>(.68f,.89f,1.f,.9f):
                                                 plasma::Vector<4,float>(.93f,.72f,.37f,.9f);
    out.particles.push_back(steam);
}
void pipeStage(Zone &z,int phase,ServerUpdates &out) {
    auto &s=z.m_archiveApparatus;s.age=0;s.phase=phase;
    if(s.station<0)return;
    const int index=s.first+s.station;
    auto &lever=z.m_objects[index];lever.active=phase==pitchcourt::Stopped?StaticObjectInactive:StaticObjectActive;
    lever.transitionTime=0;out.objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],index),lever);
    static const wchar_t *obs=_wgetenv(L"NOVA_VISIBLE_CAVERN_CUES");
    if(obs && *obs) {
        static std::ofstream stream(std::filesystem::path(std::wstring(obs)+L".reed-stops.tsv"),std::ios::app);
        if(stream.tellp()==0)stream<<"tick_ms\tphase\tpipe\tblock_x\tblock_y\n";
        stream<<GetTickCount64()<<'\t'<<phase<<'\t'<<s.station<<'\t'<<int(lever.position[0])<<'\t'<<int(lever.position[1])<<'\n';stream.flush();
    }
}
Creature *courtKeeper(World &w,const Zone &z) {
    for(auto *spawn:z.m_spawns)if(spawn && spawn->questZone[0]==pitchcourt::Sector && spawn->questZone[2]==ScarGuardian)
        return w.creatureByID(spawn->creatureId);
    return nullptr;
}
bool drawStop(World &w,Zone &z,Creature &player,const Interaction &use,ServerUpdates &out,S role) {
    if(role!=S::BassStop && role!=S::TrebleStop)return false;
    auto &s=z.m_archiveApparatus;
    if(z.m_scarBasin!=pitchcourt::Sector || s.first<0)return true;
    const int pipe=role==S::TrebleStop?1:0;
    if(use.position[2]!=s.first+pipe)return true;
    auto *keeper=courtKeeper(w,z);
    const bool singing=keeper && keeper->m_entityData.hp>0 && pitchcourt::ringing(s.phase,s.station,pipe);
    ServerUpdates::ScarPassage clue{};
    clue.player=player.m_id;clue.worldSeed=w.getSeed();clue.depth=pitchcourt::Sector;clue.layer=22;
    clue.reply=int(singing?R::SoundReturns:R::PipeRule);out.scarPassages.push_back(clue);
    if(!singing)return true;
    const auto &mouth=z.m_objects[s.first+pipe].position;
    auto &e=keeper->m_entityData;
    pipeStage(z,pitchcourt::Stopped,out);
    ironVoice(out,mouth,pitchcourt::Release,pipe?1.18f:.9f,.91f);
    for(int i=1;i<=10;++i)pipeMotes(out,mouth+(e.position-mouth)*Fixed(i*.1f),pipe,3,.23f);
    HitPacket backwash;backwash.attackerId=player.m_id;backwash.targetId=keeper->m_id;
    backwash.position=e.position;backwash.damage=keeper->maxHP()*.14f;
    std::set<Zone*> changed;w.applyHit(backwash,&out,&changed);
    for(auto *drop:changed) {drop->m_modified=true;out.items.emplace_back(*drop);}
    if(e.hp>0) {
        e.currentAbility=AbilityNone;e.timeSinceAbility=0;e.velocity={0,0,0};e.acceleration={0,0,0};
        e.stunTime=std::max(e.stunTime,pitchcourt::HeldMs);e.actionLockTime=0;
    }
    return true;
}
}
bool pipeCourtStep(World &w,Creature &keeper,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &e=keeper.m_entityData;
    if(w.m_client || e.questZone[0]!=pitchcourt::Sector || e.questZone[2]!=ScarGuardian)return false;
    auto *z=w.zone(int(e.position[0])/256,int(e.position[1])/256);
    if(!z || z->m_scarBasin!=pitchcourt::Sector)return false;
    auto &s=z->m_archiveApparatus;
    if(s.first<0 || s.first+1>=int(z->m_objects.size()))return false;
    if(e.hp<=0 || z->m_scarGate!=1) {
        if(s.phase!=pitchcourt::Quiet)pipeStage(*z,pitchcourt::Quiet,out);
        return false;
    }
    if(s.phase==pitchcourt::Stopped) {
        s.age+=ms;
        if(s.age>=pitchcourt::HeldMs) {
            pipeStage(*z,pitchcourt::Quiet,out);s.quiet=pitchcourt::RestMs;return false;
        }
        // The actor visibly reels while the wind exhausts. Native casters
        // can choose an attack on any thinking tick, so reserve this turn.
        e.currentAbility=AbilityNone;e.timeSinceAbility=0;e.actionLockTime=0;
        e.acceleration={0,0,0};e.velocity[0]=0.f;e.velocity[1]=0.f;
        return pitchcourt::keeperCommitted(s.phase);
    }
    const int cx=z->m_position[0]*256+128,cy=z->m_position[1]*256+128;
    if(s.phase==pitchcourt::Quiet) {
        s.quiet-=ms;if(s.quiet>0)return false;
        s.quiet=220;
        float best=1e9f;int nearest=-1;
        for(const auto &entry:w.m_creatures) {
            if(!entry.second)continue;
            const auto &hero=entry.second->m_entityData;
            if(hero.hostilityType!=HostilityPlayer || hero.hp<=0)continue;
            const float u=float(hero.position[0]-(Fixed(cx)+.5f)),v=float(hero.position[1]-(Fixed(cy)+.5f));
            if(!pitchcourt::audible(u,v,float(hero.position[2]-z->m_objects[s.first].position[2])))continue;
            const int side=pitchcourt::nearest(u,v);
            const float dx=u-pitchcourt::x(side),dy=v-pitchcourt::y(side),dist=dx*dx+dy*dy;
            if(dist<best){best=dist;nearest=side;}
        }
        if(nearest<0)return false;
        s.station=s.station<0?nearest:1-s.station;
        pipeStage(*z,pitchcourt::Singing,out);
        e.currentAbility=AbilityNone;e.timeSinceAbility=0;e.acceleration={0,0,0};e.velocity={0,0,0};
    }
    const auto &mouth=z->m_objects[s.first+s.station].position;const auto vent=mouth+Point(0,s.station?2:-2,s.station?5:4);
    const int elapsed=s.age; s.age+=ms;
    e.currentAbility=AbilityNone;e.timeSinceAbility=0;e.actionLockTime=0;
    e.acceleration={0,0,0};
    if(!elapsed || elapsed/850!=s.age/850) {
        const float swell=.61f+.24f*float(s.age)/pitchcourt::CallMs;
        ironVoice(out,vent,s.station?pitchcourt::Treble:pitchcourt::Bass,1.f,swell);
        pipeMotes(out,vent,s.station,6,.32f);
        for(int i=1;i<=6;++i)pipeMotes(out,vent+(e.position-vent)*Fixed(i/6.f),s.station,1,.23f);
    }
    if(s.age<pitchcourt::CallMs)return pitchcourt::keeperCommitted(s.phase);
    ironVoice(out,mouth,pitchcourt::Release,s.station?1.42f:1.18f,.83f);
    pipeMotes(out,vent,s.station,20,.54f);
    for(const auto &entry:w.m_creatures) {
        auto *hero=entry.second;if(!hero)continue;const auto &h=hero->m_entityData;
        if(h.hostilityType!=HostilityPlayer || h.hp<=0 || h.rollTime>0 || h.binaryToggles.dodge)continue;
        const auto gap=plasma::Vector<3,float>(h.position-mouth);
        if(std::abs(gap[2])>5.f || gap[0]*gap[0]+gap[1]*gap[1]>100.f)continue;
        HitPacket blast;blast.attackerId=keeper.m_id;blast.targetId=hero->m_id;blast.position=h.position;
        blast.damage=hero->maxHP()*.10f;w.applyHit(blast,&out,&changed);
    }
    pipeStage(*z,pitchcourt::Quiet,out);s.quiet=pitchcourt::RestMs;
    return false;
}
