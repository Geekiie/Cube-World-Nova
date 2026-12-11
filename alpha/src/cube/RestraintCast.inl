namespace {
bool bindingGround(World &w,Point &at) {
    const auto here=toBlock(at);
    auto *zone=w.zone(here[0]/256,here[1]/256);
    if(!zone)return false;
    for(int z=here[2];z>=here[2]-5;--z) {
        if(!w.getBlock(here[0],here[1],z,zone).isSolid())continue;
        if(w.getBlock(here[0],here[1],z+1,zone).isSolid())return false;
        at[2]=Fixed(z+1)+.025f;return true;
    }
    return false;
}
void bindSound(ServerUpdates &out,const Point &where,int id,float pitch,float gain) {
    ServerUpdates::SoundPacket note;note.position=Direction(where);note.sound=id;note.pitch=pitch;note.volume=gain;
    out.sounds.push_back(note);
}
void sendBinding(World &w,Creature &actor,int school,binding::Phase phase,int duration,Point at,
                 const Direction &forward,ServerUpdates &out) {
    const bool grounded=phase==binding::Hold && bindingGround(w,at);
    const auto packet=binding::message(actor.m_id,w.getSeed(),school,phase,duration,at,forward,grounded);
    auto &visual=phase==binding::Hold?actor.m_bindHold:actor.m_bindCast;
    binding::read(visual,packet,unsigned(w.getClock()));out.journeyCues.push_back(packet);
    if(phase==binding::Draw) {
        const bool archer=school==schools::Entangle || school==schools::RunningSnare;
        bindSound(out,at,archer?SoundSwingSlow:school==schools::ShadowBind?SoundSwing:SoundChannelHit,
                  archer?.81f:1.17f,.22f);
    } else if(phase==binding::Spent)bindSound(out,at,SoundSwingSlow2,1.23f,.18f);
}
void spentBind(World &w,Creature &caster,int school,ServerUpdates &out) {
    const auto from=caster.sightPosition();
    Direction ray(caster.m_art.aim-from);
    float length=ray.length();
    if(length<.01f)return;
    ray/=length;length=(std::min)(22.f,length);
    const auto hit=from+Point(ray*(std::max)(.05f,w.rayLength(from,ray,length,false,true)-.08f));
    sendBinding(w,caster,school,binding::Spent,320,hit,caster.m_art.forward,out);
}
void tickBindings(World &w,Creature &c,ServerUpdates *out) {
    const unsigned now=unsigned(w.getClock());
    for(auto *p:{&c.m_bindHold,&c.m_bindCast}) {
        if(!p->duration)continue;
        if(c.m_entityData.hp<=0){p->duration=0;continue;}
        const unsigned since=now-p->start;
        if(!w.m_client && out && p->phase==binding::Hold && since>=unsigned(p->duration) && !p->released) {
            p->released=true;
            const bool vine=p->kind==schools::Entangle || p->kind==schools::RunningSnare;
            const bool shadow=p->kind==schools::ShadowBind,heat=p->kind==schools::CinderBind;
            const auto where=c.m_entityData.position;
            bindSound(*out,where,vine?SoundArrowDestroy:shadow?field_sound::BrokenThread:heat?SoundFireHit:field_sound::IceFace,
                      vine?.83f:heat?1.28f:1.10f,.33f);
            ServerUpdates::ParticlePacket debris;debris.position=where;debris.type=heat?ParticleGlow:ParticleLitCube;
            debris.acceleration=p->heading*(shadow?2.8f:.58f)+Direction(0,0,heat?2.3f:vine?.72f:1.f);
            debris.color=vine?plasma::Vector<4,float>(.41f,.62f,.17f,1):heat?plasma::Vector<4,float>(1.f,.45f,.10f,1):
                shadow?plasma::Vector<4,float>(.28f,.13f,.43f,1):plasma::Vector<4,float>(.50f,.86f,.91f,1);
            debris.count=shadow?3:5;debris.size=vine?.12f:.10f;debris.spread=.48f;out->particles.push_back(debris);
        }
        if(!p->visible(now)){p->duration=0;continue;}
        p->frameAge=int(since);
    }
}
}
