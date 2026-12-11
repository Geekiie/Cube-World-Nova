// Kept beside the archive room so the physical plinths, the guardian's charge,
// and the falling casting all share the room's original floor coordinates.
namespace {
void pressPhase(Zone &z,int phase,ServerUpdates &out) {
    auto &s=z.m_typefoundry;
    s.stage=phase;s.age=0;
    if(s.post<0 || s.first<0 || s.first+s.post>=int(z.m_objects.size()))return;
    auto &casting=z.m_objects[s.first+s.post];
    casting.active=static_cast<unsigned char>(phase+1);
    casting.transitionTime=0;
    out.objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],s.first+s.post),casting);
    static const wchar_t *observer=_wgetenv(L"NOVA_VISIBLE_CAVERN_CUES");
    if(observer && *observer) {
        static std::ofstream log(std::filesystem::path(std::wstring(observer)+L".typefounder.tsv"),std::ios::app);
        if(log.tellp()==0)log<<"tick_ms\tstage\tplinth\tbait\tobject_x\tobject_y\tobject_z\n";
        log<<GetTickCount64()<<'\t'<<phase<<'\t'<<s.post<<'\t'<<s.bait<<'\t'<<int(casting.position[0])
           <<'\t'<<int(casting.position[1])<<'\t'<<int(casting.position[2])<<'\n';
        log.flush();
    }
}
void rewindPress(Zone &z,ServerUpdates &out,int quiet) {
    auto &s=z.m_typefoundry;
    pressPhase(z,foundry::Waiting,out);
    s.post=-1;s.bait=0;s.quiet=quiet;
}
void ironVoice(ServerUpdates &out,const Point &at,int id,float pitch,float gain) {
    ServerUpdates::SoundPacket sound;
    sound.position=at;sound.sound=id;sound.pitch=pitch;sound.volume=gain;
    out.sounds.push_back(sound);
}
void ironSpark(ServerUpdates &out,const Point &where,bool hot,int count,float size) {
    ServerUpdates::ParticlePacket spark;
    spark.type=hot?ParticleGlow:ParticleLitCube;spark.position=where;spark.count=count;
    spark.color=hot?plasma::Vector<4,float>(.99f,.64f,.24f,.94f):plasma::Vector<4,float>(.62f,.50f,.39f,.92f);
    spark.size=size;spark.spread=hot?.36f:2.8f;spark.acceleration={0,0,hot?1.f:3.9f};
    out.particles.push_back(spark);
}
void pressDebris(ServerUpdates &out,const Point &at,float dx,float dy,bool dropping) {
    // Two opposed timber knees release splinters. The casting strikes the
    // actual foot of the iron standard, displacing the sand around that foot.
    for(int k=0;k<(dropping?7:2);++k) {
        const float angle=dropping?k*.8975979f:float(k)*3.14159265f;
        const float x=dx*std::cos(angle)-dy*std::sin(angle),y=dy*std::cos(angle)+dx*std::sin(angle);
        ServerUpdates::ParticlePacket chip;
        chip.position=at+Point(.55f*x,.55f*y,dropping?.20f:1.1f);
        chip.type=guardian_substance::First+(dropping?(k%3?guardian_substance::Gravel:guardian_substance::Rivet):guardian_substance::Splinter);
        chip.color=dropping?plasma::Vector<4,float>(.74f,.62f,.43f,.94f):plasma::Vector<4,float>(.64f,.44f,.29f,.95f);
        chip.acceleration={x*(dropping?4.1f:2.7f),y*(dropping?4.1f:2.7f),dropping?2.65f:3.9f};
        chip.count=3;chip.spread=.58f;chip.size=dropping?.40f:.34f;out.particles.push_back(chip);
    }
}
void markLine(ServerUpdates &out,const Point &start,const Point &mark) {
    for(int i=1;i<=9;++i) {
        auto at=start+(mark-start)*Fixed(float(i)/9.f);
        at[2]=mark[2]+Fixed(.5f);
        ironSpark(out,at,true,2,.19f);
    }
}
}
void foundryStep(World &w,Creature &boss,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &e=boss.m_entityData;
    if(w.m_client || e.questZone[0]!=foundry::sector || e.questZone[2]!=ScarGuardian)return;
    auto *z=w.zone(int(e.position[0])/256,int(e.position[1])/256);
    if(!z || z->m_scarBasin!=foundry::sector || z->m_typefoundry.first<0)return;
    auto &s=z->m_typefoundry;
    if(e.hp<=0 || z->m_scarGate!=1) {
        if(s.stage!=foundry::Waiting)rewindPress(*z,out,1100);
        return;
    }
    int cx=z->m_position[0]*256+128,cy=z->m_position[1]*256+128;
    const float bx=float(e.position[0]-(Fixed(cx)+.5f)),by=float(e.position[1]-(Fixed(cy)+.5f));
    if(s.stage==foundry::Waiting) {
        s.quiet-=ms;
        if(s.quiet>0)return;
        s.quiet=150;
        for(const auto &entry:w.m_creatures) {
            if(!entry.second)continue;
            const auto &hero=entry.second->m_entityData;
            if(hero.hostilityType!=HostilityPlayer || hero.hp<=0 || std::abs(float(hero.position[2]-e.position[2]))>7.f)continue;
            const float px=float(hero.position[0]-(Fixed(cx)+.5f)),py=float(hero.position[1]-(Fixed(cy)+.5f));
            const int post=foundry::offer(bx,by,px,py);
            if(post<0)continue;
            s.post=post;s.bait=entry.first;
            const float ax=foundry::x(post)-bx,ay=foundry::y(post)-by,n=std::sqrt(ax*ax+ay*ay);
            s.dx=ax/n;s.dy=ay/n;
            const auto &casting=z->m_objects[s.first+post];
            ironVoice(out,casting.position,SoundCraft,.71f,.92f);
            markLine(out,e.position,casting.position);
            e.currentAbility=AbilityNone;e.timeSinceAbility=0;
            pressPhase(*z,foundry::Warning,out);break;
        }
        return;
    }
    const int prev=s.age;s.age+=ms;
    auto *bait=w.creatureByID(s.bait);
    const auto &casting=z->m_objects[s.first+s.post];
    const auto &anchor=casting.position;
    if(s.stage==foundry::Warning || s.stage==foundry::Running) {
        if(!bait || bait->m_entityData.hp<=0 ||
           plasma::Vector<3,float>(bait->m_entityData.position-anchor).squaredLength()>1800.f) {
            rewindPress(*z,out,1250);return;
        }
    }
    if(s.stage==foundry::Warning) {
        e.actionLockTime=ms+100;
        if(prev<690 && s.age>=690) {
            ironVoice(out,anchor,SoundDropCoin,.53f,.75f);
            markLine(out,e.position,anchor);
        }
        if(s.age>=foundry::warningMs) {
            e.actionLockTime=0;e.currentAbility=AbilityHornCharge;e.timeSinceAbility=0;
            boss.m_struckCreatures.clear();
            pressPhase(*z,foundry::Running,out);
        }
    } else if(s.stage==foundry::Running) {
        const float reach=std::max(e.appearance.size[0],e.appearance.size[1])*.5f+1.1f;
        if(foundry::strike(s.post,bx,by,reach)) {
            e.currentAbility=AbilityNone;e.actionLockTime=foundry::fallMs+150;
            pressDebris(out,anchor,s.dx,s.dy,false);
            ironVoice(out,anchor,SoundSlamGround,.78f,.91f);
            pressPhase(*z,foundry::Falling,out);
        } else if(s.age>=foundry::runMs) {
            ironVoice(out,anchor,SoundDropItem,.78f,.47f);
            rewindPress(*z,out,1900);
        }
    } else if(s.stage==foundry::Falling && s.age>=foundry::fallMs) {
        pressPhase(*z,foundry::Pinned,out);
        pressDebris(out,anchor,s.dx,s.dy,true);
        ironSpark(out,anchor+Point(0,0,2),true,14,.35f);
        ironVoice(out,anchor,SoundSlamGround,.63f,1.f);
        // All bodies under the press can be struck. The traveller who drew the
        // charge receives the normal kill credit if the casting defeats its keeper.
        for(const auto &entry:w.m_creatures) {
            auto *hero=entry.second;if(!hero)continue;
            const auto &h=hero->m_entityData;
            if(h.hostilityType!=HostilityPlayer || h.hp<=0 || h.rollTime>0 || h.binaryToggles.dodge ||
               std::abs(float(h.position[2]-anchor[2]))>6.f)continue;
            const auto gap=plasma::Vector<3,float>(h.position-anchor);
            if(gap[0]*gap[0]+gap[1]*gap[1]>13.f)continue;
            HitPacket blow;blow.attackerId=boss.m_id;blow.targetId=hero->m_id;blow.position=h.position;
            blow.damage=hero->maxHP()*.16f;blow.stunTime=550;w.applyHit(blow,&out,&changed);
        }
        HitPacket impact;
        impact.attackerId=s.bait;impact.targetId=boss.m_id;impact.position=e.position;impact.damage=boss.maxHP()*.165f;
        w.applyHit(impact,&out,&changed);
        e.currentAbility=AbilityNone;
        e.stunTime=std::max(e.stunTime,foundry::pinnedMs);e.actionLockTime=std::max(e.actionLockTime,foundry::pinnedMs);
    } else if(s.stage==foundry::Pinned) {
        if(s.age>=foundry::pinnedMs) {
            ironVoice(out,anchor,SoundCraft,.53f,.52f);
            pressPhase(*z,foundry::Lifting,out);
        } else {
            e.actionLockTime=std::max(e.actionLockTime,foundry::pinnedMs-s.age);
        }
    } else if(s.stage==foundry::Lifting && s.age>=foundry::liftMs) {
        rewindPress(*z,out,2700);
    }
}
bool foundryMotion(World &w,Creature &boss,plasma::Vector<3,float> &step,float &speed,float &turn) {
    const auto &e=boss.m_entityData;
    if(w.m_client || e.questZone[0]!=foundry::sector || e.questZone[2]!=ScarGuardian)return false;
    const auto *z=w.zone(int(e.position[0])/256,int(e.position[1])/256);
    if(!z || z->m_scarBasin!=foundry::sector)return false;
    const auto &s=z->m_typefoundry;
    if(s.stage!=foundry::Warning && s.stage!=foundry::Running && s.stage!=foundry::Falling && s.stage!=foundry::Pinned)return false;
    turn=std::atan2(-s.dx,s.dy)*57.2957795f;
    boss.m_entityData.attackRotation={s.dx,s.dy,0.f};
    if(s.stage==foundry::Running) {step={20.f*s.dx,20.f*s.dy,0};speed=27.f;}
    else {step={0,0,0};speed=0;}
    return true;
}
