namespace {
enum RegisterPhase { Bound, Reading, Listening };
constexpr int LeafMs=9600,ListenMs=4400,PageWaitMs=7200;

void pageDust(ServerUpdates &out,const Point &at,int page,int count) {
    constexpr float color[][3]={{.55f,.88f,.96f},{.62f,.58f,.90f},{.96f,.76f,.48f}};
    ServerUpdates::ParticlePacket sheet;
    sheet.type=ParticleLitCube;sheet.position=at;sheet.count=count;sheet.size=.20f;sheet.spread=.73f;
    sheet.color={color[page][0],color[page][1],color[page][2],.94f};
    sheet.acceleration={.16f,0,1.7f};out.particles.push_back(sheet);
}
void turnLeaf(Zone &z,RegisterPhase phase,ServerUpdates &out) {
    auto &s=z.m_archiveApparatus;s.age=0;s.phase=phase;
    for(int i=0;i<3;++i) {
        auto &desk=z.m_objects[s.first+i];
        const auto active=phase==Reading && i==s.station?StaticObjectActive:StaticObjectInactive;
        if(desk.active==active)continue;
        desk.active=active;desk.transitionTime=0;
        out.objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],s.first+i),desk);
    }
}
bool nameInRegister(World &w,Zone &z,Creature &hero,const Interaction &use,ServerUpdates &out,S role,const ScarLedger &ledger) {
    const int page=int(role)-int(S::WaterLedger);
    if(page<0 || page>2)return false;
    auto &s=z.m_archiveApparatus;
    if(s.first<0 || use.position[2]!=s.first+page)return true;
    auto say=[&](R answer) {
        ServerUpdates::ScarPassage word{};word.player=hero.m_id;word.worldSeed=w.getSeed();
        word.reply=int(answer);word.layer=16+ash::Wings-1;word.depth=-ash::Rooms;out.scarPassages.push_back(word);
    };
    if(s.phase!=Reading || s.station!=page || z.m_scarGate!=1) {say(R::NameWaiting);return true;}
    if((ledger.reserved&(7u<<24))!=(7u<<24)) {say(R::Incomplete);return true;}
    Creature *witness=nullptr;
    for(const auto *spawn:z.m_spawns)if(spawn && spawn->questZone[0]==-ash::Rooms && spawn->questZone[2]==ScarGuardian) {
        witness=w.creatureByID(spawn->creatureId);break;
    }
    if(!witness || witness->m_entityData.hp<=0) {say(R::NameRule);return true;}
    auto &e=witness->m_entityData;
    const auto leaf=z.m_objects[s.first+page].position+Point(0,0,2);
    const auto body=plasma::Vector<3,float>(leaf-e.position);
    if(body.squaredLength()>48.f*48.f){say(R::NameWaiting);return true;}
    // Commit the reading on the authority before another listener's action
    // arrives. Every witness sees the same page fold and the same real hit.
    turnLeaf(z,Listening,out);
    ironVoice(out,leaf,ArchivePaper,.87f+.12f*page,.78f);
    for(int i=0;i<10;++i)pageDust(out,leaf+(e.position-leaf)*Fixed(i/9.f),page,2);
    HitPacket hit;hit.attackerId=hero.m_id;hit.targetId=witness->m_id;
    hit.position=e.position;hit.damage=witness->maxHP()*.18f;
    std::set<Zone*> changes;w.applyHit(hit,&out,&changes);
    if(e.hp>0) {
        e.currentAbility=AbilityNone;e.timeSinceAbility=0;e.acceleration={0,0,0};e.velocity={0,0,0};
        e.stunTime=(std::max)(e.stunTime,ListenMs);
    }
    for(auto *area:changes){area->m_modified=true;out.items.emplace_back(*area);}
    say(static_cast<R>(int(R::NameWater)+page));return true;
}
}
bool witnessStep(World &w,Creature &witness,int elapsed,ServerUpdates &out) {
    auto &e=witness.m_entityData;
    if(w.m_client || e.questZone[0]!=-ash::Rooms || e.questZone[2]!=ScarGuardian)return false;
    auto *z=w.zone(e.spawnSlot[0],e.spawnSlot[1]);
    if(!z || z->m_scarBasin!=-ash::Rooms)return false;
    auto &s=z->m_archiveApparatus;
    if(s.first<0 || s.first+2>=int(z->m_objects.size()))return false;
    const auto &middle=z->m_objects[s.first+1].position;
    bool company=false;
    for(const auto &entry:w.m_creatures) {
        const auto *c=entry.second;
        if(!c || c->m_entityData.hostilityType!=HostilityPlayer || c->m_entityData.hp<=0)continue;
        const auto local=plasma::Vector<3,float>(c->m_entityData.position-middle);
        if(std::abs(local[2])<11.f && local.squaredLength()<47.f*47.f){company=true;break;}
    }
    if(!company || e.hp<=0 || z->m_scarGate!=1) {
        // A retreat ends the actor's commitment. A name already answered
        // during this fight stays in the register until the giant recovers.
        if(s.phase==Listening)++s.station;
        if(s.phase!=Bound)turnLeaf(*z,Bound,out);
        if(e.hp<=0 || z->m_scarGate!=1 || e.hp>=witness.maxHP()-.02f)s.station=-1;
        s.quiet=900;
        return false;
    }
    if(s.station<0)s.station=0;
    if(s.station>=3)return false;
    const int page=s.station;
    const Point stand=z->m_objects[s.first+page].position+Point(0,0,2);
    if(s.phase==Bound) {
        s.quiet-=elapsed;
        if(s.quiet>0 || e.hp>witness.maxHP()*ash::nameThreshold(page)+.05f)return false;
        turnLeaf(*z,Reading,out);
        ironVoice(out,stand,ArchivePaper,.90f+.1f*page,.84f);
    }
    const int before=s.age;s.age+=elapsed;
    if(s.phase==Reading) {
        if(!before || before/820!=s.age/820) {
            pageDust(out,stand+Point(0,0,1),page,8);
            // A ribbon of lighter type locates each book from either aisle.
            for(int i=1;i<8;++i)pageDust(out,stand+(e.position-stand)*Fixed(i/8.f),page,1);
        }
        if(s.age>=LeafMs) {turnLeaf(*z,Bound,out);s.quiet=PageWaitMs;return false;}
        // The giant follows the light while the paper is turning. Other
        // inhabitants keep their own attacks. An unanswered leaf shuts.
        e.rotation[2]=-std::atan2(float(stand[0]-e.position[0]),float(stand[1]-e.position[1]))*57.29578f;
    } else if(s.phase==Listening && s.age>=ListenMs) {
        ++s.station;turnLeaf(*z,Bound,out);s.quiet=PageWaitMs;return false;
    }
    e.currentAbility=AbilityNone;e.timeSinceAbility=0;e.actionLockTime=0;
    e.velocity[0]=0;e.velocity[1]=0;e.acceleration={0,0,0};
    return true;
}
