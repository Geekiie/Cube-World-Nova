// Inside namespace cube. Resolve once on the host after the original attack
// passed dodge and block checks. Echoes use the regular combat rules.
namespace forge_art {
static void strike(World &w,Creature &user,Creature &victim,HitPacket &hit,
                   ServerUpdates &out,std::set<Zone*> *changed) {
    auto &a=user.m_entityData;
    auto &v=victim.m_entityData;
    static thread_local bool resolving=false;
    if(resolving || a.hostilityType!=HostilityPlayer || a.hp<=0 || v.hostilityType!=HostilityEnemy ||
       hit.hitType!=HitTypeDamage || hit.damage<=0 || !victim.canBeDamaged())return;
    const auto &gear=a.equipment;
    if(read(gear.weaponRight)<0 && read(gear.weaponLeft)<0)return;
    struct Guard {bool &flag; Guard(bool &b):flag(b){flag=true;} ~Guard(){flag=false;}} guard(resolving);
    // No persisted timer or additional network state. Matching offhands share recovery.
    struct Timer {const World *world=nullptr;unsigned at=0;int seed=0;};
    static thread_local std::map<std::pair<long long,int>,Timer> timers;
    if(timers.size()>4096)timers.clear();
    using V=plasma::Vector<3,float>;
    const float impact=hit.damage;
    auto direction=[](Creature &from,Creature &to) {
        V d(to.m_entityData.position-from.m_entityData.position);
        d[2]=0;
        if(d.squaredLength()>.001f)d.normalize();
        return d;
    };
    auto flash=[&](Creature &c,int t) {
        static constexpr unsigned colors[]={0xffe493,0x98abdf,0x32b9ef,0xd79a5b,0xff6536,0xb99aff,
            0x9ae758,0x9ceaff,0xc2fffc,0xa2e990,0xf4bf68};
        const auto rgb=colors[t%smithy::TemperCount];
        ServerUpdates::ParticlePacket dust;
        dust.position=c.sightPosition();dust.count=6;dust.size=.085f;dust.spread=1.8f;
        dust.acceleration={0,0,-5.f};
        dust.color={float(rgb>>16)/255.f,float((rgb>>8)&255)/255.f,float(rgb&255)/255.f,1.f};
        out.particles.push_back(dust);
    };
    const unsigned now=unsigned(w.getClock());
    for(const Item *piece:{&gear.weaponRight,&gear.weaponLeft}) {
        const int id=read(*piece);
        if(id<0)continue;
        const int rank=smithy::grade(*piece);
        auto &timer=timers[{user.m_id,id}];
        if(timer.world==&w && timer.seed==w.getSeed() && now-timer.at<unsigned(recovery(id,rank)))continue;
        const bool heavy=victim.isBoss();
        const float k=1.f+.15f*(rank-1);
        auto mend=[&](Creature &c,float amount) {
            const float gain=(std::min)(amount,c.maxHP()-c.m_entityData.hp);
            if(gain<=.01f)return false;
            HitPacket heal;heal.damage=-gain;heal.attackerId=user.m_id;heal.targetId=c.m_id;heal.position=c.m_entityData.position;
            if(&c==w.m_localPlayer || c.m_entityData.hostilityType!=HostilityPlayer)out.hits.push_back(heal);
            w.applyHit(heal,&out,changed);if(&c==&user)flash(c,id);return true;
        };
        bool fired=false;
        // At most four actors, in deterministic nearest-first order. Only visible,
        // living targets in the same encounter can be displaced or struck.
        auto nearby=[&](Creature &center,float radius,bool allies,auto use) {
            std::vector<std::pair<float,long long>> candidates;
            for(const auto &it:w.m_creatures) {
                auto *c=it.second;
                if(!c || c->m_entityData.hp<=0 || c==&victim || c==&user)continue;
                const auto side=c->m_entityData.hostilityType;
                if(allies?(side!=HostilityPlayer && side!=HostilityPet):side!=HostilityEnemy)continue;
                const float d=V(c->m_entityData.position-center.m_entityData.position).squaredLength();
                if(d>radius*radius || w.isHostile(&user,c)==allies || !c->canBeDamaged())continue;
                if(!allies && !c->m_opponentId && (c->isPeaceful() || c->m_aggro.empty()))continue;
                if(!w.interactionLine(center.sightPosition(),c->sightPosition(),radius+1.f))continue;
                candidates.emplace_back(id==Beacon?c->m_entityData.hp/(std::max)(1.f,c->maxHP()):d,it.first);
            }
            std::sort(candidates.begin(),candidates.end());
            int n=0;
            for(auto &p:candidates)if(auto *c=w.creatureByID(p.second)) {
                if(!use(*c))continue;
                fired=true;flash(*c,id);
                if(++n>=(id==Beacon?1:id==Prism?2:4))break;
            }
        };
        const V away=direction(user,victim);
        auto splash=[&](float fraction) {
            nearby(victim,5.f,false,[&](Creature &foe){
                return w.attackCreature(&foe,&user,impact*fraction*k,false,false,0.f,foe.m_entityData.position,
                    V(0,0,0),&out,changed,true,AbilityNone,nullptr,false);
            });
        };
        auto slow=[&](Creature &c,int ms){
            auto &s=c.m_entityData.slowedTime;
            s=(std::max)(s,int(ms*k)/(c.isBoss()?3:1));
        };
        auto shove=[&](Creature &c,V d){
            if(c.isBoss())return false;
            c.m_entityData.retreat=d*k;
            return true;
        };
        switch(id) {
        case Beacon:
            nearby(user,12.f,true,[&](Creature &c){return mend(c,c.maxHP()*.065f*k);});break;
        case Reversal:
            if(a.hp<user.maxHP()*.6f) {
                nearby(user,5.f,false,[&](Creature &c){return shove(c,direction(user,c)*10.f);});
                if(!heavy){hit.direction=away*(10.f*k);fired=true;}
            }
            break;
        case Undertow:
            nearby(victim,7.f,false,[&](Creature &c){return shove(c,direction(c,victim)*11.f);});break;
        case Grapnel:
            if(!heavy && V(a.position-v.position).squaredLength()>16.f){hit.direction=away*(-13.f*k);fired=true;}break;
        case Wildfire:
            if(victim.findBuff(BuffPoisoned))nearby(victim,6.f,false,[&](Creature &c){
                if(c.findBuff(BuffPoisoned))return false;
                venom::dose(c,user.m_id,impact*.12f*k,3200,&out);return true;
            });break;
        case Ambush:
            if(v.hp>=victim.maxHP()*.9f){hit.damage*=1.f+.32f*k;hit.critical=1;hit.stunTime=(std::max)(hit.stunTime,480);fired=true;}break;
        case Nightshade:
            if(v.hp>=victim.maxHP()*.65f && !victim.findBuff(BuffPoisoned)){
                venom::dose(victim,user.m_id,impact*.14f*k,4100,&out);fired=true;
            }break;
        case Shatter:
            if(v.stunTime>0 || v.slowedTime>0){hit.damage*=1.f+.22f*k;splash(.58f);fired=true;}break;
        case Launch:
            if(hit.critical && !heavy){hit.direction=V(0,0,10.f*k);fired=true;}break;
        case Pursuit:
            if(v.velocity[0]*away[0]+v.velocity[1]*away[1]>.8f){slow(victim,2400);if(!heavy)hit.direction=away*(-6.f);fired=true;}break;
        case Fault:
            if(hit.powered)nearby(victim,5.f,false,[&](Creature &c){
                if(c.isBoss())return false;
                c.m_entityData.stunTime=(std::max)(c.m_entityData.stunTime,int(650*k));return true;
            });break;
        case Prism:splash(.46f);break;
        case Sentinel:
            if(victim.m_opponentId && victim.m_opponentId!=user.m_id) {
                if(auto *other=w.creatureByID(victim.m_opponentId);other && !w.isHostile(&user,other)) {
                    auto &threat=victim.m_aggro;
                    threat[user.m_id]=(std::max)(threat[user.m_id],threat[other->m_id]+impact*4*k);
                    victim.m_opponentId=user.m_id;fired=true;
                }
            }break;
        case Lifetide:
            if(hit.critical) {
                fired=mend(user,user.maxHP()*.034f*k);
                nearby(user,9.f,true,[&](Creature &c){return mend(c,c.maxHP()*.034f*k);});
            }break;
        case Snare:
            if(!(v.flags&(1<<CreatureFlagOnGround)) && !heavy){
                hit.direction=V(0,0,-12.f);hit.stunTime=(std::max)(hit.stunTime,int(810*k));fired=true;
            }break;
        case Cinder:
            if(v.hp<victim.maxHP()*.4f)splash(.85f);break;
        case Silence:
            if(!heavy && v.currentAbility!=AbilityNone && v.timeSinceAbility>=0 && v.timeSinceAbility<victim.anticipationTime()){
                hit.actionLockTime=(std::max)(hit.actionLockTime,int(850*k));hit.stunTime=(std::max)(hit.stunTime,360);fired=true;
            }break;
        case Siphon:
            if(a.hp<user.maxHP()*.5f)fired=mend(user,(std::min)(user.maxHP()*.085f,impact*.48f)*k);break;
        case Whiteout:
            slow(victim,1950);nearby(victim,5.f,false,[&](Creature &c){slow(c,1950);return true;});fired=true;break;
        case Plunge:
            if(a.velocity[2]<-1.f){
                if(!heavy){hit.direction=away*10.f;hit.stunTime=(std::max)(hit.stunTime,500);fired=true;}
                nearby(victim,6.f,false,[&](Creature &c){return shove(c,direction(victim,c)*12.f);});
            }break;
        case Crosswind:
            if(a.velocity.squaredLength()>4.f) {
                const V side(-away[1],away[0],0.f);
                if(!heavy){hit.direction=side*(9.f*k);fired=true;}
                nearby(user,4.f,false,[&](Creature &c){return shove(c,side*9.f);});
            }break;
        case Aftershock:
            if(a.hitCombo>0 && a.hitCombo%5==0){hit.damage*=1.f+.27f*k;splash(.36f);fired=true;}break;
        }
        if(fired){timer={&w,now,int(w.getSeed())};flash(victim,id);}
    }
}
}
