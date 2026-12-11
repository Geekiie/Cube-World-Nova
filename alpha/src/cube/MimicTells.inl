// Included beside the local wildlife movement routines.
struct MawVoice {
    int whisper, crash;
    float pitch, damage;
    Color flecks;
};

const MawVoice &mawVoice(Role role) {
    static const MawVoice voices[]={
        {SoundSwingSlow2,SoundSwing,.77f,.59f,{.69f,.59f,.41f,1}},
        {SoundGate,SoundSmashHit2,.66f,.81f,{.62f,.61f,.54f,1}},
        {SoundStep2,SoundArrowDestroy,.69f,.65f,{.44f,.54f,.28f,1}},
        {SoundPickup,SoundBlock,1.18f,.59f,{.83f,.65f,.32f,1}},
        {SoundGate,SoundSlamGround,.50f,.83f,{.60f,.49f,.40f,1}},
        {SoundBlock,SoundShieldSlam,1.29f,.72f,{.76f,.57f,.27f,1}},
        // 2.2.39: the heaped coffer chinks like a purse; the stair grinds like a slab.
        {SoundPickup,SoundShieldSlam,.86f,.78f,{.86f,.68f,.26f,1}},
        {SoundGate,SoundSmashHit2,.54f,.84f,{.45f,.43f,.42f,1}},
    };
    return voices[mawIndex(role)];
}
static_assert(tell::ZoneBurn==16 && tell::ZoneCaltrop==23 && tell::Ring==2 && tell::Line==4,
              "MimicTells.h mawSpecial uses the tell:: shape and prop numbers");
// 2.2.39 the musk of a waiting mimic: now and then a faint sour haze leaves the disguise and drifts
// downwind (underground, it creeps along the floor). Irregular: about one breath in four of the
// 2.5 s windows, and only while a traveler is within twenty blocks. The false stair instead draws
// the floor's dust in toward its arch: it breathes in, where a real way down breathes out.
void mawMusk(World &w,const Creature &c,Role r,const Creature &watcher,ServerUpdates &out) {
    const auto &e=c.m_entityData;
    const unsigned window=unsigned(w.getClock()/2500);
    if(unsigned(w.getClock()-500)/2500u==window)return;
    if(wollay::landHash(unsigned(c.m_id)^0x6d75736bu,int(window),0)%4u)return;
    if(Vec(watcher.m_entityData.position-e.position).squaredLength()>20.f*20.f)return;
    static const float tones[MawForms][3]={{.56f,.58f,.33f},{.50f,.52f,.47f},{.47f,.55f,.29f},{.60f,.55f,.36f},
                                         {.55f,.52f,.36f},{.62f,.56f,.34f},{.66f,.60f,.34f},{.42f,.42f,.44f}};
    const auto &tone=tones[mawIndex(r)];
    ServerUpdates::ParticlePacket haze;
    haze.type=ParticleGlow;haze.count=2;haze.size=.30f;haze.spread=.45f;
    haze.color={tone[0],tone[1],tone[2],.20f};
    const Fixed sole=e.position[2]-Fixed(e.appearance.size[2]*.5f);
    haze.position={e.position[0],e.position[1],sole+Fixed(e.appearance.size[2]*.45f)};
    if(r==StairJaw) {
        // A little dust a few paces out, sliding toward the dark of the arch.
        const float yaw=e.rotation[2]*.017453293f,fx=-std::sin(yaw),fy=std::cos(yaw);
        haze.position={e.position[0]+Fixed(fx*3.6f),e.position[1]+Fixed(fy*3.6f),sole+Fixed(.5f)};
        haze.acceleration={-fx*.55f,-fy*.55f,.02f};haze.color={tone[0],tone[1],tone[2],.26f};
        out.particles.push_back(haze);
        return;
    }
    const bool open=!w.ceilingBetween(e.position,e.position+Pos(0,0,Fixed(12)));
    const auto wind=prevailing(w.m_generationSeed,int(e.position[0]),int(e.position[1]));
    haze.acceleration=open?Vec(wind.x*.42f,wind.y*.42f,.10f):Vec(0.f,0.f,-.04f);
    out.particles.push_back(haze);
}

void mawNoise(ServerUpdates &out,const Pos &p,int sound,float pitch,float volume) {
    ServerUpdates::SoundPacket cue;
    cue.position=Vec(p);cue.sound=sound;cue.pitch=pitch;cue.volume=volume;
    out.sounds.push_back(cue);
}

void signalMaw(World &world,Creature &c,Role r,MawCue cue) {
    auto &e=c.m_entityData;
    e.questZone[2]=tag(r,state(e.questZone[2]))|(int(cue)<<11);
    const unsigned stamp=mawStamp(world.m_day,world.m_time);
    e.buildingModel=static_cast<unsigned char>(stamp>>8);
    e.interactionState=static_cast<unsigned char>(stamp);
}

void unseatMaw(const Creature &c,Role r,bool opening,ServerUpdates &out) {
    const auto &e=c.m_entityData;
    const auto &v=mawVoice(r);
    const auto &shell=foldedMaw[mawIndex(r)];
    const float yaw=e.rotation[2]*.017453293f,si=std::sin(yaw),co=std::cos(yaw);
    // Same cloth knot, key, toe, counterweight, shutter and clasp as the rig.
    const float offset[][3]={{.20f,.39f,.4f},{0,.45f,.91f},{.12f,.34f,.09f},
        {-.27f,.35f,.75f},{.13f,.42f,.36f},{0,.46f,.76f},{0,.46f,.76f},{0,.45f,.91f}};
    const auto &k=offset[mawIndex(r)];
    const float cross=k[0]*shell[0],along=k[1]*shell[1];
    const Pos pin={e.position[0]+Fixed(co*cross-si*along),e.position[1]+Fixed(si*cross+co*along),
        e.position[2]+Fixed(k[2]*shell[2]-e.appearance.size[2]*.5f)};
    mawNoise(out,pin,opening?v.crash:v.whisper,opening?v.pitch:v.pitch*.9f,opening?.48f:.11f);
    if(!opening && r!=DoorJaw && r!=TreeJaw && r!=StairJaw)return;
    ServerUpdates::ParticlePacket chip;
    chip.type=ParticleLitCube;chip.color=v.flecks;chip.position=pin;
    chip.count=opening?(r==HouseJaw || deepMaw(r)?8:4):1;chip.size=opening?.12f:.08f;
    chip.spread=opening?.35f:.10f;chip.acceleration={0,0,opening?.6f:-.45f};
    out.particles.push_back(chip);
}

void sweepDust(World &w,const Local &site,Role role,ServerUpdates &out,bool impact) {
    const auto &voice=mawVoice(role);
    for(int along=-5;along<=8;++along) for(int side=-5;side<=5;++side) {
        if(!inMawSweep(role,float(along),float(side)))continue;
        // The shell and cottage throw dust at the edge of the hazard.
        if(inMawSweep(role,along+1.f,float(side)) && inMawSweep(role,along-1.f,float(side)) &&
           inMawSweep(role,float(along),side+1.f) && inMawSweep(role,float(along),side-1.f))continue;
        const auto x=site.castX+Fixed(site.facingX*along-site.facingY*side);
        const auto y=site.castY+Fixed(site.facingY*along+site.facingX*side);
        int h=int(site.castZ)+2;
        for(;h>=int(site.castZ)-5;--h)if(w.getBlock(int(x),int(y),h,nullptr).isSolid())break;
        if(h<int(site.castZ)-5 || w.getBlock(int(x),int(y),h+1,nullptr).blockType()!=BlockAir)continue;
        ServerUpdates::ParticlePacket dust;dust.type=ParticleLitCube;dust.count=impact?3:1;
        dust.color=voice.flecks;dust.position={x,y,Fixed(h+1)+.12f};dust.spread=.17f;
        dust.size=impact?.19f:.12f;dust.acceleration={0,0,impact?2.4f:.62f};
        out.particles.push_back(dust);
    }
}

void workMaw(World &w,Creature &c,Role role,Local &site,Creature *nearest,float range2,
             const std::list<Creature *> &travelers,ServerUpdates &out,std::set<Zone *> &changed) {
    auto &e=c.m_entityData;
    const auto &voice=mawVoice(role);
    // A fresh arrival, a new spawn or a server restart always gets a complete tell.
    const auto now=static_cast<unsigned>(w.getClock());
    if(site.caster!=c.m_id) {
        site.caster=c.m_id;site.beat=0;site.toldAt=now;site.specialAt=0;
        if(mawCue(e.questZone[2])==MawBraces)signalMaw(w,c,role,MawRest);
    }
    const auto elapsed=now-site.toldAt;
    if(site.beat==2) {
        // The big special: tell::strike owns its ground mark, the flash and the blow (native tick).
        halt(c);
        if(elapsed<unsigned(MawSpecialMs)+700u)return;
        site.beat=0;site.toldAt=now;e.currentAbility=AbilityNone;e.timeSinceAbility=0;
        signalMaw(w,c,role,MawRest);
        return;
    }
    if(site.beat) {
        halt(c);
        if(elapsed<MawWindupMs-240)return; // tolerate frame jitter around the third 500 ms ecology tick
        site.beat=0;site.toldAt=now;e.currentAbility=AbilityNone;e.timeSinceAbility=0;
        if(e.stunTime>0) {signalMaw(w,c,role,MawRest);return;}
        signalMaw(w,c,role,MawStrikes);
        sweepDust(w,site,role,out,true);
        mawNoise(out,e.position,voice.crash,voice.pitch,.58f);
        for(auto *p:travelers) {
            const auto &v=p->m_entityData;
            if(v.hp<=0 || v.rollTime>0 || v.binaryToggles.dodge)continue;
            const float x=float(v.position[0]-site.castX),y=float(v.position[1]-site.castY);
            const float along=x*site.facingX+y*site.facingY,side=y*site.facingX-x*site.facingY;
            const Fixed sole=v.position[2]-Fixed(v.appearance.size[2]*.5f);
            if(std::abs(float(sole-site.castZ))>3.7f || !inMawSweep(role,along,side))continue;
            if(!w.inRange(e.position,v.position,false,11.f))continue;
            w.attackCreature(p,&c,(std::max)(1.f,c.attackPower()*voice.damage),false,false,0.f,
                             v.position,{site.facingX,site.facingY,.08f},&out,&changed,false,MawSweep,nullptr,true);
        }
        return;
    }
    if(!nearest || range2>14.f*14.f) {walk(w,c,e.origin,out);return;}
    if(elapsed<1050u || e.stunTime>0) {halt(c);return;}
    const auto &target=nearest->m_entityData.position;
    float dx=float(target[0]-e.position[0]),dy=float(target[1]-e.position[1]);
    float length=std::sqrt(dx*dx+dy*dy);
    const float reach=role==PeddlerJaw?8.f:role==TreeJaw?6.f:role==HouseJaw?5.f:role==VaultJaw?5.f:4.3f;
    // 2.2.39: now and then (never as its first move, never on a steady beat) the maw lets go of its
    // one big special instead: the only one of its moves with a mark on the ground.
    const auto &special=mawSpecial(role);
    const unsigned rest=11000u+wollay::landHash(unsigned(c.m_id),int(site.specialAt/1000u),0x6d61)%7000u;
    if(!site.specialAt)site.specialAt=now-rest+5000u; // the first comes some seconds into the fight
    if(e.stunTime<=0 && elapsed>=1600u && now-site.specialAt>=rest && length<=special.reach &&
       w.inRange(e.position,target,false,special.reach+2.f)) {
        tell::Strike s;
        s.markGround=true;s.shape=special.shape;s.exact=true;s.windupMs=MawSpecialMs;
        s.size=special.size;s.extra=special.extra;s.damage=special.damage;s.staggerMs=special.staggerMs;
        s.effect=special.status;s.effectMs=special.statusMs;s.linger=special.linger;s.lingerMs=special.lingerMs;
        s.lingerR=special.size*.7f;s.pull=special.pull;s.r=special.r;s.g=special.g;s.b=special.b;
        s.sound=voice.crash;s.pitch=voice.pitch*.86f;
        const float fx=length>.01f?dx/length:0.f,fy=length>.01f?dy/length:1.f;
        s.heading=std::atan2(fy,fx);
        const Fixed sole=e.position[2]-Fixed(e.appearance.size[2]*.5f);
        if(special.atQuarry) {
            s.at=target;s.at[2]=nearest->m_entityData.position[2]-Fixed(nearest->m_entityData.appearance.size[2]*.5f);
        } else {
            s.at={e.position[0],e.position[1],sole};
            if(special.shape==tell::Line || special.shape==tell::Arc) {
                // A lane or a fan from the front of the body.
                const float lead=foldedMaw[mawIndex(role)][1]*.5f;
                // (The stair's lane is pulled: whoever stands in it is drawn back toward the arch.)
                s.at[0]+=Fixed(fx*lead);s.at[1]+=Fixed(fy*lead);
            }
        }
        // Patch 701: each maw's special is made of what it is (drawn as that, FoeAttackFx.h), not a tinted mark.
        switch(mawIndex(role)) {
        case 0:s.stuff=tell::Dust;s.surface=true;break;                                    // canvas: the pitch falls
        case 1:s.stuff=tell::Stone;s.flight=tell::DescendingShot;s.body=tell::BodyBoulder;break; // lintel stones
        case 2:s.stuff=tell::Thorn;s.flight=tell::GroundSpikes;s.stirMs=420;s.holdMs=special.staggerMs;break; // roots
        case 3:s.stuff=tell::Earth;s.flight=tell::DescendingShot;s.body=tell::BodyBoulder;s.surface=true;break; // weight
        case 4:s.stuff=tell::Fire;s.flight=tell::LobShot;s.body=tell::BodyGlob;s.surface=true;break; // hearth spills
        case 5:s.stuff=tell::Dust;s.surface=true;break;                                    // coffer lid slams
        case 6:s.stuff=tell::Crystal;s.surface=true;break;                                 // the heap spills out
        default:s.stuff=tell::Wind;s.surface=true;break;                                   // the stair draws breath
        }
        e.rotation[2]=std::atan2(-fx,fy)*57.29578f;
        if(tell::strike(w,c,s,&out)>0) {
            halt(c);e.currentAbility=AbilityMonsterCharge;e.timeSinceAbility=0;
            signalMaw(w,c,role,MawRears);
            site.beat=2;site.toldAt=now;site.specialAt=now;
            mawNoise(out,e.position,voice.whisper,voice.pitch*.8f,.62f);
            return;
        }
        site.specialAt=now;
    }
    if(length>reach || !w.inRange(e.position,target,false,10.f)) {walk(w,c,target,out);return;}
    if(elapsed<3100u) {halt(c);return;}
    site.castX=e.position[0];site.castY=e.position[1];
    // The tell and the impact belong to the same terrain under both actors.
    site.castZ=e.position[2]-Fixed(e.appearance.size[2]*.5f);
    site.facingX=length>.01f?dx/length:0.f;site.facingY=length>.01f?dy/length:1.f;
    e.rotation[2]=std::atan2(-site.facingX,site.facingY)*57.29578f;
    // The braced pose only winds up. The single release above owns damage for every guest.
    halt(c);e.currentAbility=AbilityMonsterCharge;e.timeSinceAbility=0;
    signalMaw(w,c,role,MawBraces);
    site.beat=1;site.toldAt=now;
    mawNoise(out,e.position,voice.whisper,voice.pitch,.45f);

}
