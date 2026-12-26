// Included inside cube::skill_tree, after the common foe and aim filters.
inline int strike(World &,Creature &,int,const V3x &,const V3f &,float,ServerUpdates &,Creature *,int);

namespace missiles {
inline V3x targetPoint(Creature &c) {
    // Keep the homing point inside the torso, independent of head rotation.
    return c.m_entityData.position;
}
inline Creature *pick(World &w,Creature &caster,const V3x &from,const V3f &aim,const World::MissileFlight &flight,const V3x *launchFrom=nullptr) {
    Creature *best=nullptr;
    float bestScore=flight.reach*3.f;
    for(auto &entry:w.m_creatures) {
        auto *foe=entry.second;
        if(!foe || foe==&caster || foe->m_entityData.hp<=0.f)continue;
        const V3x to=targetPoint(*foe);
        const V3f gap(to-from);
        if(gap.squaredLength()>flight.reach*flight.reach)continue;
        if(std::find(flight.visited.begin(),flight.visited.end(),foe->m_id)!=flight.visited.end())continue;
        const float score=spellcraft::seekerScore(gap,aim,flight.reach);
        if(score>=bestScore || !foeOf(w,caster,foe) || !w.interactionLine(from,to,flight.reach))continue;
        if(launchFrom && !w.interactionLine(*launchFrom,to,flight.reach+3.f))continue;
        best=foe; bestScore=score;
    }
    return best;
}

// The three main pulses sit a third of a turn apart. Echo upgrades
// fill the gaps between them. Use relative coordinates even far from spawn.
inline void circle(World &w,Creature &caster,BulletPacket &p) {
    const float t=float(p.currentTime)*.001f;
    const float angle=t*3.9f+float(p.slowedTime&7)*1.04719755f;
    const float x=std::cos(angle),y=std::sin(angle);
    const auto &body=caster.m_entityData;
    const float lift=std::clamp(.28f*body.appearance.size[2],.32f,.82f);
    const float radius=std::clamp(1.18f+.5f*body.appearance.size[0],1.45f,2.05f);
    const V3f arm(x*radius,y*radius,lift+.24f*std::sin(2.f*angle));
    // Fold against the near side of walls and shut doors. The caster
    // and the orbiting shot must BOTH see a foe to release it.
    p.position=body.position+V3x(arm);
    if(!w.interactionLine(body.position,p.position,3.f)) {
        p.position=body.position+V3x(arm*.48f);
        if(!w.interactionLine(body.position,p.position,3.f))p.position=body.position;
    }
    p.velocity=V3f(-y*radius*3.9f,x*radius*3.9f,1.872f*std::cos(2.f*angle));
}
inline void launch(World &w,Creature &caster,const V3x &origin,Creature &target,float power,int jumps,
                   const World::MissileFlight &flight,ServerUpdates &out,int token=0,int age=0) {
    const auto &shape=spellcraft::shape(combo::SpellArcane);
    BulletPacket p;
    p.ownerId=caster.m_id;
    p.home=caster.m_entityData.spawnSlot;
    p.projectileType=ProjectileMagic;
    p.position=origin;
    p.velocity=V3f(targetPoint(target)-origin);
    if(p.velocity.squaredLength()>.0001f) {
        p.velocity.normalize();
        p.velocity*=shape.speed;
    }
    p.sizeInBlocks=shape.size;
    p.visualSize=shape.visual;
    p.damage=caster.spellPower()*technique(TkArcaneMissiles).power*power;
    p.strength=power;
    spellcraft::tag(p,combo::SpellArcane,(std::clamp)(jumps,0,4));
    spellcraft::rememberArcSource(p,target.m_id);
    p.slowedTime=token;
    if(&target==&caster) {
        // A new pulse joins the same four-second clock as its siblings.
        unsigned occupied=0;
        p.currentTime=(std::max)(0,age);
        for(const auto &shot:w.m_projectiles) {
            if(shot.ownerId!=caster.m_id || !spellcraft::orbiting(shot))continue;
            occupied|=1u<<(shot.slowedTime&7);
            p.currentTime=(std::max)(p.currentTime,shot.currentTime);
        }
        if(p.currentTime>=spellcraft::OrbitMs)return;
        int lane=-1;
        for(int i:{0,2,4,1,3,5})if(!(occupied&(1u<<i))){lane=i;break;}
        if(lane<0)return;
        static thread_local unsigned serial=0;
        serial=serial%0x0fffffffu+1;
        p.slowedTime=int((serial<<3)|unsigned(lane));
        p.damage=0.f;
        circle(w,caster,p);
    }
    // A collapsing floor can cancel a projectile outside the ordinary
    // expiry path. Trim those cancelled owners before adding a new shot.
    if(flight.visited.empty() && !flight.redirects && !w.m_missileFlights.empty()) {
        for(auto it=w.m_missileFlights.begin();it!=w.m_missileFlights.end();) {
            const auto *owned=it->first;
            if(std::none_of(w.m_projectiles.begin(),w.m_projectiles.end(),
                [owned](const BulletPacket &q){return &q==owned;}))it=w.m_missileFlights.erase(it);
            else ++it;
        }
    }
    w.m_projectiles.push_back(p);
    w.m_missileFlights[&w.m_projectiles.back()]=flight;
    out.projectiles.push_back(p);
}

inline bool advance(World &w,BulletPacket &p,int ms,ServerUpdates &out) {
    auto *caster=w.creatureByID(p.ownerId);
    if(!caster || caster->m_entityData.hp<=0.f || caster->m_downState)return true;
    const auto owned=w.m_missileFlights.find(&p);
    const bool local=caster==w.m_localPlayer && owned!=w.m_missileFlights.end();
    if(spellcraft::orbiting(p)) {
        if(p.currentTime<0 || p.currentTime>=spellcraft::OrbitMs ||
           ms>=spellcraft::OrbitMs-p.currentTime)return true;
        const int before=p.currentTime;
        p.currentTime+=ms;
        circle(w,*caster,p);
        // Stagger acquisition around the ring instead of scanning every
        // creature every frame. Guests only animate the owner's packets.
        const int offset=(p.slowedTime&7)*24;
        if(!local || (before+offset)/144==(p.currentTime+offset)/144)return false;
        const auto &flight=owned->second;
        auto *target=pick(w,*caster,caster->sightPosition(),groundAim(*caster),flight,&p.position);
        if(!target)return false;
        launch(w,*caster,p.position,*target,p.strength,spellcraft::jumpsOf(p),flight,out,p.slowedTime);
        return true;
    }
    auto *foe=w.creatureByID(spellcraft::destination(p));
    const int jumps=spellcraft::jumpsOf(p);
    const auto &shape=spellcraft::shape(combo::SpellArcane);
    p.currentTime+=ms;
    const bool timedOut=p.currentTime>shape.fuse;
    // Observers discard a leg that ran into cover too. Only a clear
    // trajectory may create a contact flash, even when a redirect is late.
    if(timedOut || !foe || foe->m_entityData.hp<=0.f ||
       (local && !foeOf(w,*caster,foe)) || !w.interactionLine(p.position,targetPoint(*foe),48.f)) {
        if(local && owned->second.redirects<2) {
            auto flight=owned->second;
            ++flight.redirects;
            flight.visited.push_back(spellcraft::destination(p));
            flight.reach=(std::min)(flight.reach,flight.leap+2.f);
            // Broadcast the revised destination as a fresh leg. Only the
            // casting client can redirect, leap onward or apply damage.
            // Carry momentum through a lost target. A nearby foe behind
            // the shot remains an option when there is nobody ahead.
            V3f course(p.velocity[0],p.velocity[1],0.f);
            if(course.squaredLength()>.0001f)course.normalize();
            if(auto *next=pick(w,*caster,p.position,course,flight))
                launch(w,*caster,p.position,*next,p.strength,jumps,flight,out);
        }
        return true;
    }
    const float radius=(std::clamp)(.32f*foe->m_entityData.appearance.size[0],.18f,.88f);
    if(!spellcraft::seekerStep(p,targetPoint(*foe),radius,ms))return false;
#ifndef CUBE_SERVER
    if(w.m_localPlayer && w.m_spellImpacts.size()<128)w.m_spellImpacts.push_back(p);
#endif
    if(local) {
        auto flight=owned->second;
        flight.visited.push_back(foe->m_id);
        flight.reach=flight.leap;
        strike(w,*caster,TkArcaneMissiles,p.position,p.velocity/shape.speed,p.strength,out,foe,0);
        if(jumps>0 && caster->m_entityData.hp>0.f)
            if(auto *next=pick(w,*caster,p.position,V3f(0,0,0),flight))
                launch(w,*caster,p.position,*next,p.strength*.85f,jumps-1,flight,out);
    }
    return true;
}
} // namespace missiles
