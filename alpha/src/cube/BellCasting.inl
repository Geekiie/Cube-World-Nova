namespace {
void castingPhase(Zone &z,int phase,ServerUpdates &out) {
    auto &s=z.m_archiveApparatus;
    s.age=0;s.phase=phase;
    for(int i=0;i<3;++i) {
        auto &o=z.m_objects[s.first+i];
        o.active=(i==bellcasting::Trough ? phase==bellcasting::Gold :
                  i==s.station && (phase==bellcasting::Wax || phase==bellcasting::Gold)) ?
                  StaticObjectActive:StaticObjectInactive;
        o.transitionTime=0;
        out.objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],s.first+i),o);
    }
    const wchar_t *path=_wgetenv(L"NOVA_VISIBLE_CAVERN_CUES");
    if(path && *path) {
        static std::ofstream log(std::filesystem::path(std::wstring(path)+L".bell-moulds.tsv"),std::ios::app);
        if(log.tellp()==0)log<<"tick_ms\tphase\tmould\tx\ty\n";
        auto &o=z.m_objects[s.first+(s.station<0?0:s.station)];
        log<<GetTickCount64()<<'\t'<<phase<<'\t'<<s.station<<'\t'<<int(o.position[0])<<'\t'<<int(o.position[1])<<'\n';
        log.flush();
    }
}
void castSteam(ServerUpdates &out,const Point &at,int count) {
    ServerUpdates::ParticlePacket cloud;
    cloud.type=ParticleGlow;cloud.position=at;cloud.count=count;cloud.size=.30f;cloud.spread=1.35f;
    cloud.acceleration={0,0,2.8f};cloud.color={.74f,.89f,.92f,.82f};out.particles.push_back(cloud);
}
void bellNote(ServerUpdates &out,const Point &at,int mark,float strength) {
    // The low note and its brighter third come from the same struck bronze.
    const float pitch=mark==bellcasting::High?1.15f:.78f;
    ironVoice(out,at,bellcasting::Bronze,pitch,strength);
    ironVoice(out,at,SoundCraft,pitch*1.23f,strength*.54f);
}
}
bool workCasting(World &w,Zone &z,Creature &hero,const Interaction &use,ServerUpdates &out,S station) {
    const int i=int(station)-int(S::TenorMould);
    if(i<0 || i>bellcasting::Trough)return false;
    auto &s=z.m_archiveApparatus;
    if(w.m_client || z.m_scarBasin!=bellcasting::Sector || hero.m_entityData.hostilityType!=HostilityPlayer ||
       hero.m_entityData.hp<=0 || s.first<0 || s.first+2>=int(z.m_objects.size()) || use.position[2]!=s.first+i)
        return true;
    const auto &object=z.m_objects[s.first+i];
    if(object.unused38!=(ScarMark|int(station)) ||
       plasma::Vector<3,float>(object.position-hero.m_entityData.position).squaredLength()>36.f)return true;
    auto reply=[&](R r){
        ServerUpdates::ScarPassage news{};news.player=hero.m_id;news.worldSeed=w.getSeed();
        news.depth=bellcasting::Sector;news.layer=23;news.reply=int(r);out.scarPassages.push_back(news);
    };
    Creature *caster=nullptr;
    for(auto *spawn:z.m_spawns) {
        if(spawn && spawn->questZone[0]==bellcasting::Sector && spawn->questZone[2]==ScarGuardian) {
            caster=w.creatureByID(spawn->creatureId);break;
        }
    }
    if(!caster || caster->m_entityData.hp<=0 || z.m_scarGate!=1) {reply(R::BellTrade);return true;}
    auto &e=caster->m_entityData;
    const auto &wheel=z.m_objects[s.first+bellcasting::Trough].position;
    // A tall founder can step onto the bronze casting. Its feet still touch
    // the court even when the middle of its body rises above the ceiling test.
    auto footing=plasma::Vector<3,float>(e.position-wheel);
    footing[2]-=e.appearance.size[2]*.5f;
    if(std::abs(footing[2])>12.f || footing.squaredLength()>58.f*58.f) {reply(R::BellTrade);return true;}
    if(i!=bellcasting::Trough) {
        if(!bellcasting::canStart(s,i)) {reply(s.phase==bellcasting::Cooling?R::BellMends:R::BellTrade);return true;}
        s.station=i;castingPhase(z,bellcasting::Wax,out);
        auto &rim=z.m_objects[s.first+i].position;
        bellNote(out,rim,i,.76f);ironSpark(out,rim+Point(0,0,1),true,12,.24f);
        e.currentAbility=AbilityNone;e.timeSinceAbility=0;
        reply(R::BellLit);return true;
    }
    if(!bellcasting::canQuench(s)) {
        if(s.phase==bellcasting::Wax) {castingPhase(z,bellcasting::Cooling,out);ironVoice(out,wheel,SoundWaterSplash01,.85f,.8f);}
        reply(R::BellCold);return true;
    }
    const Point rim=z.m_objects[s.first+s.station].position;
    castingPhase(z,bellcasting::Pealing,out);
    for(int j=1;j<=12;++j)castSteam(out,wheel+(rim-wheel)*Fixed(float(j)/12.f),2);
    castSteam(out,rim+Point(0,0,2),28);ironVoice(out,rim,SoundWatersplashHit,.78f,.87f);bellNote(out,rim,s.station,1.f);
    // Ring out across the court. The founder receives normal damage and the
    // traveler at the wheel owns the hit even when another player struck the wax.
    std::vector<Creature*> heard{caster};
    for(const auto &entry:w.m_creatures) {
        auto *body=entry.second;if(!body || body==caster || body->m_entityData.hp<=0)continue;
        const auto &b=body->m_entityData;
        if(b.questZone[2]==ScarDenizen && b.questZone[0]==bellcasting::Sector &&
           plasma::Vector<3,float>(b.position-rim).squaredLength()<19.f*19.f)heard.push_back(body);
    }
    std::set<Zone*> changed;
    for(auto *body:heard) {
        auto &b=body->m_entityData;
        HitPacket sound;sound.attackerId=hero.m_id;sound.targetId=body->m_id;sound.position=b.position;
        sound.damage=body->maxHP()*(body==caster?.18f:.48f);
        w.applyHit(sound,&out,&changed);
        if(b.hp>0) {b.currentAbility=AbilityNone;b.timeSinceAbility=0;b.velocity={0,0,0};b.acceleration={0,0,0};
            b.stunTime=std::max(b.stunTime,body==caster?bellcasting::RingMs:1400);}
    }
    for(auto *area:changed){area->m_modified=true;out.items.emplace_back(*area);}
    reply(R::BellRings);return true;
}
bool bellCourtStep(World &w,Creature &caster,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &e=caster.m_entityData;
    if(w.m_client || e.questZone[0]!=bellcasting::Sector || e.questZone[2]!=ScarGuardian)return false;
    auto *z=w.zone(int(e.position[0])/256,int(e.position[1])/256);
    if(!z || z->m_scarBasin!=bellcasting::Sector)return false;
    auto &s=z->m_archiveApparatus;
    if(s.first<0 || s.first+2>=int(z->m_objects.size()) || s.phase==bellcasting::Cold)return false;
    if(e.hp<=0 || z->m_scarGate!=1){castingPhase(*z,bellcasting::Cold,out);return false;}
    const int before=s.age;s.age+=ms;
    const Point rim=z->m_objects[s.first+s.station].position;
    const Point wheel=z->m_objects[s.first+bellcasting::Trough].position;
    if(s.phase==bellcasting::Cooling) {
        if(s.age>=bellcasting::ReheatMs)castingPhase(*z,bellcasting::Cold,out);
        return false;
    }
    // The early chime directs the flame toward the wax. An intervening
    // traveler can still be hit on the pour, and each player can leave its line.
    e.currentAbility=AbilityNone;e.timeSinceAbility=0;e.actionLockTime=0;
    e.velocity[0]=0.f;e.velocity[1]=0.f;e.acceleration={0,0,0};
    if(s.phase==bellcasting::Wax) {
        // The original golem wind-up lifts its fists while the glints show
        // the lane. The short pour itself is resolved once at the wax lip.
        e.currentAbility=AbilityMonsterCharge;e.timeSinceAbility=std::min(1500,s.age);
        e.rotation[2]=-std::atan2(float(rim[0]-e.position[0]),float(rim[1]-e.position[1]))*57.2957795f;
        const Point lip=rim+Point(0,0,1),hand=e.position+Point(0,0,6);
        if(before==0 || before/540!=s.age/540) {
            for(int j=1;j<=11;++j)ironSpark(out,hand+(lip-hand)*Fixed(float(j)/11.f),true,2,.22f);
        }
        if(s.age>=bellcasting::WaxMs) {
            ironVoice(out,lip,SoundFireHit,.67f,.93f);ironSpark(out,lip,true,23,.33f);
            for(const auto &entry:w.m_creatures) {
                auto *hero=entry.second;if(!hero)continue;
                const auto &h=hero->m_entityData;
                if(h.hostilityType!=HostilityPlayer || h.hp<=0 || h.rollTime>0 || h.binaryToggles.dodge ||
                   std::abs(float(h.position[2]-rim[2]))>5.0f)continue;
                const float dx=float(h.position[0]-rim[0]),dy=float(h.position[1]-rim[1]);
                if(bellcasting::lineGap(dx,dy,0,0,float(e.position[0]-rim[0]),float(e.position[1]-rim[1]))>1.90f)continue;
                HitPacket burn;burn.attackerId=caster.m_id;burn.targetId=hero->m_id;burn.position=h.position;
                burn.damage=hero->maxHP()*.12f;w.applyHit(burn,&out,&changed);
            }
            castingPhase(*z,bellcasting::Gold,out);
        }
        return true;
    }
    if(s.phase==bellcasting::Gold) {
        if(!before || s.age/750!=before/750) {
            ironSpark(out,rim+Point(0,0,2),true,9,.28f);castSteam(out,wheel+Point(0,0,1),3);
            if(s.age<800)bellNote(out,rim,s.station,.66f);
        }
        if(s.age>=bellcasting::GoldMs) {
            ironVoice(out,rim,SoundSlamGround,.56f,.64f);ironSpark(out,rim,false,12,.26f);
            castingPhase(*z,bellcasting::Cooling,out);
        }
        return true;
    }
    if(s.age>=bellcasting::RingMs) {castingPhase(*z,bellcasting::Cooling,out);return false;}
    return true;
}
