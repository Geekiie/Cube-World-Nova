// These short-lived cues reuse the authenticated journey stream. Only the
// authority owns the contact point, hit, impulse and equipment checks.
constexpr int HookSeatCue=0x417201, DiveLandingCue=0x417202;
unsigned hookCell(Fixed position) { return static_cast<unsigned>(position.raw>>8); }
Fixed readHookCell(unsigned wire,Fixed nearby) {
    // Unwrap a 1/256-block coordinate about the creature, even west of zero.
    const long long local=nearby.raw>>8;
    const int difference=static_cast<int>(wire-static_cast<unsigned>(local));
    Fixed position;
    position.raw=(local+difference)*256;
    return position;
}
void aerialCue(World &w,Creature &c,int kind,int duration,ServerUpdates &out) {
    Cue cue{};
    cue.actor=c.m_id;cue.worldSeed=w.getSeed();cue.art=kind;cue.time=duration;
    if(kind==HookSeatCue && duration>0) {
        const auto &point=c.m_journey.hookPoint;
        cue.gear=hookCell(point[0]);cue.before=hookCell(point[1]);cue.after=hookCell(point[2]);
    }
    receive(c,cue,true);out.journeyCues.push_back(cue);
}
Vec airForward(const Vec &direction) {
    Vec horizontal(direction[0],direction[1],0);
    if(horizontal.squaredLength()<.001f)return {0,1,0};
    horizontal.normalize();
    return horizontal;
}
Point travelSole(const Creature &c) {
    return c.m_entityData.position-Point(0,0,c.m_entityData.appearance.size[2]*.5f);
}
void scatterUnderfoot(ServerUpdates &out,const FordSurface &surface,const Vec &forward,float force,bool landing) {
    const Vec side(forward[1],-forward[0],0);
    const bool water=surface.material==BlockWater;
    const bool damp=surface.material==BlockWet;
    const bool fine=surface.material==BlockSnow || surface.material==BlockSand;
    const bool turf=surface.material==BlockGrass || surface.material==BlockGround;
    const bool wood=surface.material==BlockTree;
    if(water || damp) {
        for(int i:{-1,1})
            fordCue(out,WaterWing,surface.position,side*float(i),force*(water?.64f:.27f),
                    Tint(.55f,.78f,.91f,1),i>0?18.f:0.f);
    }
    if(!water) {
        // A scuff throws grains back, a landing drives two small fans apart.
        const Vec motion=landing?forward*.75f:-forward*1.55f;
        for(int i:{-1,1}) {
            const Vec v=motion+side*(i*force)+(Vec(0,0,(fine?1.4f:2.1f)*force));
            const float size=fine?.075f:wood?.115f:turf?.105f:.13f;
            chips(out,surface.position+Point(side*(i*.07f)),v,surface.tint,size,landing?(fine?5:3):2,ParticleLitCube);
        }
    }
    if(landing)noise(out,surface.position,water?SoundWaterSplash01:damp?SoundStepWater:
                     fine || turf?SoundStep2:wood?BarkSplit:SoundSlamGround,fine?1.12f:wood?.91f:.86f);
}
void dashWake(World &w,Creature &c,const Vec &aim,ServerUpdates &out) {
    const auto direction=airForward(aim);
    const Point sole=travelSole(c)-Point(direction*.28f);
    FordSurface ground;
    if(fordSurface(w,sole,1.4f,ground)) {
        const float gap=float(sole[2]-ground.position[2]);
        if(gap>=-.17f && gap<=1.15f)scatterUnderfoot(out,ground,direction,.66f,false);
    }
    noise(out,c.m_entityData.position,SoundSwing,1.19f);
}
void hookBite(World &w,Creature &c,ServerUpdates &out) {
    const auto &s=c.m_journey;
    const Point strike=s.hookPoint+Point(s.hookNormal*.145f);
    const auto b=toBlock(strike);
    const auto &block=w.getBlock(b[0],b[1],b[2],nullptr);
    const int material=block.blockType();
    if(material!=BlockAir && material!=BlockWater) {
        const Tint tint(block.color[0]/255.f,block.color[1]/255.f,block.color[2]/255.f,1);
        chips(out,s.hookPoint,-s.hookNormal*1.25f+Vec(0,0,.55f),tint,.09f,3,ParticleLitCube);
    }
    noise(out,s.hookPoint,material==BlockTree?BarkSplit:SkippingShaft,1.18f);
    aerialCue(w,c,HookSeatCue,(std::min)(760,s.hookTime),out);
}
void airStrike(ServerUpdates &out,Creature &caster,const Creature *victim,int beat) {
    if(!victim) {noise(out,caster.sightPosition(),SoundSwing,1.15f);return;}
    const auto &v=victim->m_entityData;
    const Point chest=v.position+Point(0,0,v.appearance.size[2]*.10f);
    Vec toward(caster.sightPosition()-chest);
    // Intersect the actual creature bounds along the approach, including
    // steep and side-on hits. A large fly and boulder have different faces.
    float extent=1.f;
    for(int k=0;k<3;++k) if(std::abs(toward[k])>.001f) {
        const float half=(std::max)(.09f,v.appearance.size[k]*(k==2?.4f:.5f));
        extent=(std::min)(extent,half/std::abs(toward[k]));
    }
    const Point touch=chest+Point(toward*extent);
    const Vec forward=airForward(-toward);
    const Vec slash=beat==1?Vec(forward[0],forward[1],.6f):beat==2?
        Vec(forward[1],-forward[0],.12f):Vec(forward[0],forward[1],-.7f);
    fordCue(out,BladeFlash,touch,slash,beat==3?.67f:.43f,Tint(.96f,.82f,.60f,1));
    noise(out,touch,beat==3?SoundSwordHit03:beat==2?SoundBlade2:SoundBlade1,1.12f-.065f*beat);
}
