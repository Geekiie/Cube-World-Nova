namespace {
void schoolMark(ServerUpdates *out,const Point &at,float x,float y,float z,
                float red,float green,float blue,int type=ParticleLitCube,float size=.13f) {
    ServerUpdates::ParticlePacket mote;
    mote.position=at+Point(Direction(x,y,z));mote.type=type;mote.size=size;mote.count=1;
    mote.spread=0;mote.acceleration={0,0,.28f};mote.color={red,green,blue,1.f};
    out->particles.push_back(mote);
}
// Every point belongs to the selected victim. The other opponent remains free.
void schoolFootprint(ServerUpdates *out,const Point &at,int school,float radius) {
    for(int i=0;i<12;++i) {
        const float a=i*.5235988f;
        const float x=std::cos(a)*radius,y=std::sin(a)*radius;
        if(school==schools::GuidingRune)
            schoolMark(out,at,x,y*.48f,.24f,.45f,.92f,.74f,ParticleGlow);
        else if(school==schools::Stoneward)
            schoolMark(out,at,x,y,.62f+(i%3)*.13f,.69f,.64f,.52f);
    }
}
Creature *pupilInReach(World &world,Creature &caster,const Point &center,float range,bool healing) {
    Creature *best=nullptr;float bestHealth=2.f,bestDistance=range*range;
    for(const auto &entry:world.m_creatures) {
        auto *ally=entry.second;
        if(!ally || ally->m_awaitingField || ally->m_entityData.hp<=0 || world.isHostile(&caster,ally))continue;
        if(ally!=&caster && ally->m_entityData.hostilityType!=HostilityPlayer &&
           !(ally->m_entityData.hostilityType==HostilityPet && ally->m_entityData.ownerId==caster.m_id))continue;
        const auto point=ally->sightPosition();
        const float health=ally->m_entityData.hp/std::max(1.f,ally->maxHP());
        const float d=Direction(point-center).squaredLength();
        if(d>range*range || (healing && health>=1.f) || !world.inRange(center,point,true,range))continue;
        if(!healing && ally==&caster && best)continue;
        if(!best || (!healing && best==&caster) || health<bestHealth || (health==bestHealth && d<bestDistance)) {
            best=ally;bestHealth=health;bestDistance=d;
        }
    }
    return best;
}
void schoolAid(World &world,Creature &caster,Creature &ally,int type,float strength,int duration,ServerUpdates *out) {
    Creature::Buff buff;
    buff.type=type;buff.sourceId=caster.m_id;buff.strength=strength;buff.timeRemaining=duration;
    if(auto *previous=ally.findBuff(type)) {
        buff.strength=std::max(buff.strength,previous->strength);
        buff.timeRemaining=std::max(buff.timeRemaining,previous->timeRemaining);
    }
    world.applyBuff(&ally,buff,out);
}
void visibleThread(ServerUpdates *out,const Point &from,const Point &to) {
    const Direction length(to-from);
    for(int t=1;t<=8;++t) {
        const auto p=from+Point(length*(t/8.f));
        schoolMark(out,p,0,0,.13f*std::sin(t*.39f),.44f,.92f,.73f,ParticleGlow,.10f);
    }
}
}
