// Campaign-specific defenses and weapon scaling are resolved on the same
// host that resolves the contact. Client selection never changes a hit.
namespace affinity {
Channel attuned(World &w,Creature &p,const Item &weapon) {
    Channel c;
    if(!w.m_vigil)return c;
    auto it=w.m_vigil->party.find(p.m_id);if(it==w.m_vigil->party.end())return c;
    auto &s=it->second;
    const auto &bag=s.book.bag;
    int at=smith::find(bag,smith::identity(weapon));
    const int gem=at<0?0:bag.work[at].gem;
    const int job=p.m_entityData.classType;
    const bool dex=job==ClassRanger||job==ClassRogue,heavy=job==ClassWarrior;
    const bool caster=job==ClassMage;
    const float skill=std::clamp((p.m_entityData.level-1)/38.f,0.f,1.f);
    auto split=[&](Type t,float part,float base) {c.element=t;c.share=part;c.scale=base;};
    switch(gem) {
    case goods::Refined:c.scale=.94f+.22f*skill;break;
    case goods::Raw:c.scale=1.28f-.38f*skill;break;
    case goods::Heavy:c.scale=.89f+(heavy?.35f:.06f)*skill;break;
    case goods::Sharp:c.scale=.89f+(dex?.35f:.06f)*skill;break;
    case goods::Fire:split(Type::Fire,.53f,1.25f-.32f*skill);break;
    case goods::Deep:split(Type::Dark,.53f,1.25f-.32f*skill);break;
    case goods::Venom:c.status=Type::Poison;c.buildup=34;c.scale=.86f;break;
    case goods::BloodGem:c.status=Type::Bleed;c.buildup=30;c.scale=.83f;break;
    case goods::Crystal:split(Type::Magic,.65f,.94f+(caster?.36f:.16f)*skill);break;
    case goods::Blessed:c.scale=.82f+.14f*skill;break;
    case goods::Lightning:split(Type::Lightning,.60f,.91f+.32f*skill);break;
    case goods::Simple:split(Type::Magic,.56f,.83f+.15f*skill);break;
    case goods::Chaos:split(Type::Fire,.63f,.84f+.42f*skill);break;
    case goods::Dark:split(Type::Dark,.63f,.84f+.42f*skill);break;
    case goods::HollowGem:c.scale=.91f+.12f*skill;break;
    }
    if(!gem||gem<=goods::Sharp&&gem!=goods::Fire||gem==goods::HollowGem) {
        const int resin=s.coating;
        if(resin&&s.boost[resin]) {
            if(resin==goods::Rouge||resin==goods::PineRot) {
                c.status=resin==goods::Rouge?Type::Bleed:Type::Poison;c.buildup=36;
            } else {
                const Type t=resin==goods::PineHuman?Type::Dark:resin==goods::PinePale?Type::Magic:
                    resin==goods::GoldBundle||resin==goods::PineGold?Type::Lightning:Type::Fire;
                const float bonus=resin==goods::GoldBundle||resin==goods::CoalBundle?.38f:.23f;
                split(t,bonus/(1+bonus),c.scale*(1+bonus));
            }
        }
    }
    if(at>=0)c.scale*=1.f+bag.work[at].rank*(bag.work[at].tier?.10f:.05f);
    return c;
}
float received(World &w,Creature &p,Type t) {
    if(!w.m_vigil)return 1.f;
    auto it=w.m_vigil->party.find(p.m_id);if(it==w.m_vigil->party.end())return 1.f;
    auto &s=it->second;const auto *b=s.boost;
    const bool ward=(t==Type::Fire&&b[goods::RedPellet])||(t==Type::Lightning&&b[goods::YellowPellet])||
        (t==Type::Dark&&b[goods::BlackPellet])||(t==Type::Magic&&b[goods::BluePellet]);
    if(t>=Type::Bleed)return (b[goods::Fruit]?.68f:1.f)*(t==Type::Frost&&b[goods::Brew]?.48f:1.f);
    return (ward?.78f:1.f)*(s.ember?.77f:1.f);
}
bool allowHealing(World &w,Creature &c) {
    return !w.m_vigil||!w.m_vigil->silence.count(c.m_id);
}
}
int discovery(World &w,Creature *p) {
    if(!w.m_vigil||!p)return 0;
    auto it=w.m_vigil->party.find(p->m_id);if(it==w.m_vigil->party.end())return 0;
    auto &s=it->second;
    auto &bag=s.book.bag;
    const int index=smith::find(bag,smith::identity(p->m_entityData.equipment.weaponRight));
    return (s.boost[goods::GoldCoin]?10:s.boost[goods::Coin]?5:0)+
        (index>=0&&bag.work[index].gem==goods::HollowGem?5:0);
}
namespace {
using Ray=plasma::Vector<3,float>;
void shine(ServerUpdates &out,Point at,unsigned rgb,float size,int count,float spread) {
    ServerUpdates::ParticlePacket p;
    p.position=at;p.color={float((rgb>>16)&255)/255.f,float((rgb>>8)&255)/255.f,float(rgb&255)/255.f,1.f};
    p.acceleration={0,0,1.5f};p.size=size;p.count=count;p.spread=spread;
    out.particles.push_back(p);
}
// Only the host advances a flight. Give each throw two positional cues,
// independent of witness count, repeated flight snapshots and targets hit.
// Fire hits avoid the full camera shake that SoundExplosion gives distant peers.
struct ThrowCue { int sound; float volume,pitch; };
struct ThrowSounds { ThrowCue release,impact; };
constexpr ThrowSounds throwSounds(int id) {
    switch(id) {
    case goods::Bomb:       return {{SoundFireball,.58f,1.28f}, {SoundFireHit,.97f,.82f}};
    case goods::BlackBomb:  return {{SoundFireball,.65f,1.04f}, {SoundFireHit,1.f,.62f}};
    case goods::Rope:       return {{SoundFireTrap,.49f,1.32f}, {SoundFireHit,.97f,.82f}};
    case goods::RopeBlack:  return {{SoundFireTrap,.54f,1.08f}, {SoundFireHit,1.f,.62f}};
    case goods::Urn:        return {{SoundSwingSlow,.52f,1.16f},{SoundChannelHit,.91f,1.24f}};
    case goods::Knife:      return {{SoundSwing,.45f,1.42f},    {SoundHitArrow,.62f,1.18f}};
    case goods::ToxicKnife: return {{SoundSwing,.44f,1.31f},    {SoundHitArrow,.62f,.95f}};
    case goods::Kukri:      return {{SoundBlade1,.51f,1.12f},   {SoundSwordHit03,.69f,.82f}};
    case goods::Shiv:       return {{SoundSwirl,.45f,1.36f},    {SoundChannelHit,.64f,1.42f}};
    case goods::DivineSpear:return {{SoundChannel2,.58f,1.12f}, {SoundSmashHit2,.83f,.88f}};
    case goods::RitualSpear:return {{SoundChannel2,.51f,.92f},  {SoundSmashHit2,.75f,1.13f}};
    case goods::Hunter:     return {{SoundSwing,.41f,1.08f},    {SoundAbsorb,.63f,.87f}};
    case goods::Duel:       return {{SoundSwing,.41f,1.16f},    {SoundDisenchant2,.64f,1.12f}};
    case goods::Skull:      return {{SoundSwingSlow,.45f,1.18f},{SoundMagic02,.68f,.75f}};
    case goods::Dung:       return {{SoundSwing,.43f,.89f},     {SoundWatersplashHit,.59f,.66f}};
    case goods::Stalk:      return {{SoundSwing,.37f,.77f},     {SoundWatersplashHit,.53f,.71f}};
    default:return {};
    }
}
static_assert([] {
    for(int id=0;id<goods::Total;++id)
        if(goods::projectile(id) && (throwSounds(id).release.volume<=0 || throwSounds(id).impact.volume<=0))return false;
    return true;
}(), "Every thrown supply needs release and impact sounds");
void throwSound(ServerUpdates &out,const Point &at,ThrowCue cue) {
    playAt(out,at,cue.sound,cue.pitch,cue.volume);
}
void impact(World &w,Creature &owner,Flight &f,ServerUpdates &out,std::set<Zone *> &changed) {
    using affinity::Type;
    auto &v=*w.m_vigil;
    const int id=f.kind;
    const bool spear=id==goods::DivineSpear||id==goods::RitualSpear;
    float radius=4.8f,damage=1.2f;
    affinity::Channel c;
    switch(id) {
    case goods::Skull:v.lures[owner.m_id]=f.at;v.party[owner.m_id].boost[id]=7000;break;
    case goods::Knife:radius=1.1f;damage=.54f;break;
    case goods::Shiv:radius=1.5f;damage=.82f;c={Type::Magic,Type::Standard,1};break;
    case goods::Kukri:radius=1.45f;damage=.93f;c.status=Type::Bleed;c.buildup=46;break;
    case goods::ToxicKnife:radius=1.1f;damage=.46f;c.status=Type::Poison;c.buildup=51;break;
    case goods::Dung:case goods::Stalk:damage=0;c.status=Type::Toxic;c.buildup=88;break;
    case goods::Hunter:case goods::Duel:damage=0;radius=6.f;break;
    case goods::Urn:c={Type::Lightning,Type::Standard,1};damage=1.52f;break;
    case goods::DivineSpear:case goods::RitualSpear:
        c={Type::Lightning,Type::Standard,.78f};damage=id==goods::DivineSpear?2.15f:1.6f;radius=3.4f;break;
    default:c={Type::Fire,Type::Standard,1};damage=id==goods::BlackBomb||id==goods::RopeBlack?1.9f:1.26f;break;
    }
    const unsigned rgb=c.element==Type::Fire?0xf65b20:goods::book[id].color;
    shine(out,f.at,rgb,.18f,radius<2?6:28,radius*.68f);
    if(id==goods::Skull)return;
    if(spear)for(int z=0;z<7;++z)shine(out,f.at+Point(0,0,z),rgb,.23f,4,.33f);
    std::vector<long long> list;
    for(const auto &e:w.m_creatures) {
        auto *enemy=e.second;
        if(!enemy||enemy->m_entityData.hp<=0||!foe(enemy->m_entityData.questZone[2]))continue;
        auto &body=enemy->m_entityData;
        float size=radius+.5f*body.appearance.size[0];
        if(!head::contact(w,*enemy,f.at,radius)&&
           (distance2(body.position,f.at)>size*size||!w.inRange(f.at,body.position,true,size+1.f)))continue;
        list.push_back(e.first);
    }
    for(auto key:list)if(auto *enemy=w.creatureByID(key)) {
        if(!f.hit.insert(key).second)continue;
        auto &e=enemy->m_entityData;
        if(id==goods::Hunter) {
            v.silence[key]=25000;
            if(kind(e.questZone[2])==48) {
                affinity::cast(w,owner,*enemy,{Type::Standard,Type::Sleep,0,500},0,out,changed);
                if(area(e.questZone[2])==11){v.record.story|=Mimic;v.dirty=true;}
            }
        } else if(id==goods::Duel) {
            v.dispel[key]=30000;
            e.blockPower=0;
        } else affinity::cast(w,owner,*enemy,c,owner.attackPower()*damage,out,changed);
    }
}
// Changed already carries the hand gesture in positive layers. A
// negative layer is a sighting of the item in the air. Older clients
// ignore it. Timed sightings also let a late observer see a moving cast.
void showFlight(World &w,const Flight &f,ServerUpdates &out,bool finished) {
    if(!goods::projectile(f.kind))return;
    ServerUpdates::ScarPassage frame{};
    frame.worldSeed=w.getSeed();frame.reply=Receipt+Changed;
    frame.position=f.at;frame.layer=-f.kind;frame.anchor=f.owner;
    frame.discoveries=f.serial;
    frame.depth=finished?0:f.life;
    frame.move=int(f.velocity[0]*1024.f);
    frame.archiveDone=int(f.velocity[1]*1024.f);
    frame.deepest=int(f.velocity[2]*1024.f);
    for(const auto &entry:w.m_vigil->party) {
        const auto *who=w.creatureByID(entry.first);
        if(!who||distance2(who->m_entityData.position,f.at)>96*96)continue;
        frame.player=entry.first;
        out.scarPassages.push_back(frame);
    }
}
void flying(World &w,int ms,ServerUpdates &out,std::set<Zone *> &zones) {
    auto &v=*w.m_vigil;
    for(auto *states:{&v.silence,&v.dispel})for(auto it=states->begin();it!=states->end();)
        if((it->second-=ms)<=0||!w.creatureByID(it->first))it=states->erase(it);else ++it;
    for(auto it=v.shots.begin();it!=v.shots.end();) {
        auto &f=*it;
        auto *p=w.creatureByID(f.owner);
        if(!p||p->m_legacySeal!=f.seal||p->m_entityData.hp<=0) {
            showFlight(w,f,out,true);it=v.shots.erase(it);continue;
        }
        bool done=false;
        const int id=f.kind;
        const bool spear=id==goods::DivineSpear||id==goods::RitualSpear;
        const bool knife=id==goods::Knife||id==goods::ToxicKnife||id==goods::Shiv||id==goods::Kukri;
        if(id==goods::Prism) {
            if(f.life/300!=(f.life-ms)/300)shine(out,f.at,goods::book[goods::Refined+f.tint].color,.17f,3,.08f);
            done=(f.life-=ms)<=0;
        } else for(int left=(std::min)(ms,200);left>0&&!done;) {
            int step=(std::min)(left,12);left-=step;
            if(f.delay>0) {
                f.delay-=step;
                if(f.delay<=0) {
                    throwSound(out,f.at,throwSounds(id).release);
                    showFlight(w,f,out,false);f.nextFrame=48;
                }
                continue;
            }
            f.nextFrame-=step;
            f.life-=step;
            float dt=step*.001f;
            if(!knife&&!spear)f.velocity[2]-=dt*23.f;
            if(id==goods::Shiv&&f.target)if(auto *enemy=w.creatureByID(f.target)) {
                Ray dir(enemy->m_entityData.position-f.at);
                if(dir.squaredLength()>1.f){dir.normalize();f.velocity=f.velocity*(1.f-6*dt)+dir*(62.f*6*dt);}
            }
            const auto next=f.at+Point(f.velocity*dt);
            bool struck=w.isBlocked(next,{.2f,.2f,.2f},true);
            if(!struck)f.at=next;
            if(!spear&&!struck)for(auto &entry:w.m_creatures) {
                auto *body=entry.second;
                if(!body||body->m_entityData.hp<=0||!foe(body->m_entityData.questZone[2]))continue;
                const auto &e=body->m_entityData;
                const float hit=.42f+e.appearance.size[0]*.5f;
                Ray d(e.position-f.at);
                if((d[0]*d[0]+d[1]*d[1]<hit*hit&&std::abs(d[2])<.4f+e.appearance.size[2]*.5f)
                    ||head::contact(w,*body,f.at,.42f)){struck=true;break;}
            }
            if(f.life/45!=(f.life+step)/45)shine(out,f.at,goods::book[id].color,knife?.093f:.17f,3,.05f);
            done=struck||f.life<=0;
            // A line of spears applies damage every 100 ms, but ends only once.
            if(done)throwSound(out,f.at,throwSounds(id).impact);
            if(done||(spear&&f.life/100!=(f.life+step)/100))impact(w,*p,f,out,zones);
        }
        if(done) {
            showFlight(w,f,out,true);
            it=v.shots.erase(it);
        } else {
            if(f.delay<=0&&f.nextFrame<=0&&goods::projectile(id)) {
                showFlight(w,f,out,false);f.nextFrame=48;
            }
            ++it;
        }
    }
}
void launch(World &w,Creature &p,const Interaction &q,int n) {
    auto &v=*w.m_vigil;
    Flight f;f.kind=n;f.owner=p.m_id;f.seal=p.m_legacySeal;f.at=p.sightPosition();
    Ray forward(q.item.spirits[0].position);
    if(forward.squaredLength()<.1f)forward={0,1,0};
    forward.normalize();
    bool backward=n==goods::RopeBlack||n==goods::Rope||n==goods::Stalk;
    bool knife=n==goods::Knife||n==goods::ToxicKnife||n==goods::Shiv||n==goods::Kukri;
    if(n==goods::Shiv) {
        float best=.68f;
        for(const auto &pair:w.m_creatures) {
            auto *enemy=pair.second;
            if(!enemy||enemy->m_entityData.hp<=0||!foe(enemy->m_entityData.questZone[2]))continue;
            Ray diff(enemy->m_entityData.position-f.at);
            if(diff.squaredLength()>46.f*46.f||diff.squaredLength()<.1f)continue;
            diff.normalize();float dot=0;
            for(int i=0;i<3;++i)dot+=forward[i]*diff[i];
            if(dot>best){f.target=pair.first;best=dot;}
        }
    }
    f.velocity=forward*(backward?-10.f:knife?62.f:36.f);
    if(backward)f.velocity[2]=-1.4f;else if(!knife)f.velocity[2]+=6.7f;
    f.delay=knife?120:265;f.life=knife?990:1620;
    if(n==goods::DivineSpear||n==goods::RitualSpear) {
        f.at=p.m_entityData.position;forward[2]=0;f.velocity=forward*29.f;f.life=810;
    }
    if(n==goods::Prism) {
        f.at=p.m_entityData.position;f.at[2]-=Fixed(.4f*p.m_entityData.appearance.size[2]);
        f.life=120000;f.tint=q.pickupKey%15;
    }
    if(!++v.nextShot)++v.nextShot;
    f.serial=v.nextShot;
    v.shots.push_back(f);
}
}
