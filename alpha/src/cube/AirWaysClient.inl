// 2.2.39 mid-air traversal, the traveler's side (AirWays.h, notes2239\air-traversal.md). Included by
// GameController.cpp inside namespace cube, after SpecialItemUse.inl. Client only: its own xorshift (never
// rand()), no packets, nothing saved.
//   - the keys a rider reads next update (airways::intent);
//   - streaks: an air dash (the Shift dash in the air, the weapon art's air dash) leaves a short trail of
//     pale cubes behind the body; a glider dive a warmer one; a wing surge a brief one. Any traveler in
//     sight, from their synced pose or their speed, so a friend's dash shows too;
//   - the air a glider can ride: a few slow motes rising in a warm thermal (seen with the glider in the
//     special slot, by day), leaves lifting along a cliff face under a glider riding its ridge;
//   - the old lifts' stone grinding and settling, the line's whirr, the ladder's creak;
//   - the reticle words (prompt).
namespace airways {
struct ClientAir {
    unsigned rng=0x2545f491u;
    std::unordered_map<long long,int> streakMs;
    int moteMs=0, leafMs=0, airMs=0, ropeMs=0, liftMs=0, promptMs=0, catchMs=0;
    Air air;
    int lastRide=None;
    float lastFeet=0.f, ladderRise=0.f;
    std::map<long long,int> liftSeen;
    std::wstring hookWords;
    float unit() { rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return float(rng>>8)*(1.f/16777216.f); }
    float range(float a,float b) { return a+(b-a)*unit(); }
};
inline ClientAir &clientAir() { static ClientAir s; return s; }
inline void clearCues() {clientAir()=ClientAir{};}

inline void streak(GameController &g,const Creature &c,const Vec3 &heading,float size,const plasma::Vector<4,float> &tone,
                   ClientAir &s) {
    Particle p;
    p.type=StreakPart; p.motionDisabled=1; p.lifetime=int(s.range(230.f,300.f)); p.age=0;
    const auto &e=c.m_entityData;
    p.position=e.position+plasma::Vector<3,Fixed>(heading*-.35f+Vec3(s.range(-.18f,.18f),s.range(-.18f,.18f),
                                                     s.range(-.25f,.35f)*e.appearance.size[2]));
    p.rotation=heading; p.size=size; p.color=tone; p.matrix.identity();
    g.m_particles.push_front(p);
}

inline void frame(GameController &g,int ms) {
    if(!g.m_player || !active(g.m_world)) return;
    auto &s=clientAir();
    auto &w=g.m_world;
    Creature &me=*g.m_player;
    const auto &mine=me.m_entityData;
    // The rider's keys for the next update.
    {
        auto &in=intent();
        const bool cursor=g.isCursorVisible();
        in.up=!cursor && (g.m_inputs[InputKeyW] || g.m_moveStick[1]>16000);
        in.down=!cursor && (g.m_inputs[InputKeyS] || g.m_moveStick[1]<-16000);
        in.jump=!cursor && g.m_inputs[InputKeySpace];
    }
    const int level=g.m_options.particles;
    // --- Streaks ---------------------------------------------------------------------------
    const int every=level<=0?40:level==1?30:22;
    for(auto it=s.streakMs.begin();it!=s.streakMs.end();) {
        if(!w.creatureByID(it->first)) it=s.streakMs.erase(it); else ++it;
    }
    for(const auto &entry:w.m_creatures) {
        Creature *c=entry.second;
        if(!c || c->m_entityData.hostilityType!=HostilityPlayer || c->m_entityData.hp<=0.f || c->m_stealth>0.f) continue;
        const auto &e=c->m_entityData;
        if(Vec3(e.position-g.m_cameraPosition).squaredLength()>70.f*70.f) continue;
        const bool airborne=!(e.flags&((1u<<CreatureFlagOnGround)|(1u<<CreatureFlagInWater)));
        if(!airborne) continue;
        const auto &j=c->m_journey;
        const Vec3 v=e.velocity;
        const float flat=std::sqrt(v[0]*v[0]+v[1]*v[1]);
        const int since=j.poseLength-j.poseMs;
        int kind=0;
        if(j.pose==journey::GliderDive && j.poseMs>0 && v[2]<-6.f) kind=2;
        else if(j.pose==journey::WingSurge && j.poseMs>0 && since<240) kind=3;
        else if(!e.binaryToggles.gliding && ((c==&me && me.m_moves.dashMs>0) ||
                (j.pose==journey::AirDash && j.poseMs>0 && since<200) ||
                (c!=&me && flat>15.5f && e.stunTime<=0 && c->m_petId==0 && e.currentAbility!=AbilityRidePet))) kind=1;
        if(!kind) continue;
        int &clock=s.streakMs[entry.first];
        clock-=ms;
        if(clock>0) continue;
        clock=every;
        Vec3 heading=kind==2?v:Vec3(v[0],v[1],kind==3?v[2]:0.f);
        if(heading.squaredLength()<.01f) continue;
        heading.normalize();
        if(kind==1) streak(g,*c,heading,.15f,{.86f,.93f,1.f,.62f},s);
        else if(kind==2) streak(g,*c,heading,.19f,{1.f,.92f,.76f,.66f},s);
        else streak(g,*c,heading,.14f,{.92f,.95f,1.f,.55f},s);
    }
    // --- The air a glider can ride ---------------------------------------------------------
    const bool gliding=mine.binaryToggles.gliding && !(mine.flags&(1u<<CreatureFlagOnGround));
    const bool wings=mine.equipment.special.category==ItemCategorySpecial && mine.equipment.special.id==SpecialItemHangGlider;
    const float moteRate=level<=0?.45f:level==1?.7f:1.f;
    if(wings && warmth(w.m_time)>.1f) {
        s.moteMs-=ms;
        if(s.moteMs<=0) {
            s.moteMs=int(150.f/moteRate);
            const auto &p=mine.position;
            const int px=int(p[0]),py=int(p[1]);
            for(int cx=px/80-1;cx<=px/80+1;++cx) for(int cy=py/80-1;cy<=py/80+1;++cy) {
                int tx,ty,ground,radius;
                if(!thermalColumn(w,cx,cy,tx,ty,ground,radius)) continue;
                const float dx=float(p[0]-Fixed(tx)),dy=float(p[1]-Fixed(ty));
                if(dx*dx+dy*dy>60.f*60.f || s.unit()>.55f*warmth(w.m_time)) continue;
                const float a=s.range(0.f,6.2832f),r=std::sqrt(s.unit())*radius*.7f;
                const float top=(std::min)(float(ground)+44.f,float(p[2])+14.f);
                Particle mote;
                mote.type=fx::Mote; mote.age=0; mote.lifetime=int(s.range(3000.f,4200.f));
                mote.position=plasma::Vector<3,Fixed>(Fixed(tx)+Fixed(.5f+std::cos(a)*r),Fixed(ty)+Fixed(.5f+std::sin(a)*r),
                                                     Fixed(s.range(float(ground)+1.5f,(std::max)(float(ground)+3.f,top))));
                mote.velocity=Vec3(s.range(-.25f,.25f),s.range(-.25f,.25f),s.range(2.1f,3.2f));
                mote.color={.97f,.94f,.84f,1.f}; mote.size=s.range(.045f,.065f); mote.matrix.identity();
                g.m_particles.push_front(mote);
            }
        }
    }
    if(gliding) {
        s.airMs-=ms;
        if(s.airMs<=0) { s.airMs=200; s.air=glideAir(w,me); }
        if(s.air.kind==Ridge) {
            s.leafMs-=ms;
            if(s.leafMs<=0) {
                s.leafMs=int(260.f/moteRate);
                const float n=std::sqrt(s.air.pushX*s.air.pushX+s.air.pushY*s.air.pushY);
                const float ax=n>.01f?s.air.pushX/n:1.f,ay=n>.01f?s.air.pushY/n:0.f;
                for(int k=0;k<2;++k) {
                    const float along=s.range(-4.f,4.f);
                    Particle leaf;
                    leaf.type=ParticleLeaf; leaf.age=0; leaf.lifetime=int(s.range(2200.f,2900.f));
                    leaf.position=s.air.source+plasma::Vector<3,Fixed>(Vec3(ax*along,ay*along,-s.range(1.f,4.f)));
                    leaf.velocity=Vec3(ax*s.range(.4f,1.f),ay*s.range(.4f,1.f),s.range(3.2f,4.4f));
                    leaf.spin=Vec3(s.range(-4.f,4.f),s.range(-4.f,4.f),s.range(-4.f,4.f));
                    leaf.color={s.range(.55f,.66f),s.range(.66f,.76f),s.range(.42f,.50f),1.f};
                    leaf.size=.10f; leaf.matrix.identity();
                    g.m_particles.push_front(leaf);
                }
            }
        }
    } else s.air=Air{};
    // --- The old lifts' stone and chain ----------------------------------------------------
    s.liftMs-=ms;
    if(s.liftMs<=0) {
        s.liftMs=100;
        std::map<long long,int> nearby;
        const auto &p=mine.position;
        for(int zx=int(p[0])/256-1;zx<=int(p[0])/256+1;++zx) for(int zy=int(p[1])/256-1;zy<=int(p[1])/256+1;++zy) {
            const Zone *z=w.zone(zx,zy);
            if(!z) continue;
            for(size_t i=0;i<count(z->m_airWays);++i) {
                const Way l=way(z->m_airWays,i);
                if(l.kind!=Lift) continue;
                float h,v,wait;
                const int phase=liftPhase(w,l,h,v,&wait);
                const plasma::Vector<3,Fixed> at(Fixed(l.x)+Fixed(1.5f),Fixed(l.y)+Fixed(1.5f),Fixed(h));
                const long long key=(static_cast<long long>(l.x)<<32)^static_cast<long long>(unsigned(l.y));
                const auto seen=s.liftSeen.find(key);
                const bool heard=Vec3(at-g.m_cameraPosition).squaredLength()<48.f*48.f;
                if(!heard)continue;
                // Patch 713: an old lift is heard only by someone who can see its car within 30 blocks (its drum,
                // gate and settling stone sounded through walls all over a town), and it settles with a clunk, not
                // a smash.
                bool sightKnown=false,sight=false;
                auto inSight=[&](){if(!sightKnown){sightKnown=true;sight=plain_sight::heard(g,at,30.f);}return sight;};
                // Just before the drum takes the load, a pawl clicks at the head of the frame.
                const int stage=(phase==0 || phase==2) && wait<=900.f?phase+4:phase;
                if(seen!=s.liftSeen.end() && seen->second==phase && stage!=phase && inSight()) {
                    auto drum=at;drum[2]=Fixed(l.z1)+4.f;
                    g.playSound(SoundLever,drum,.35f,phase==0?.90f:.76f);
                }
                if(seen!=s.liftSeen.end() && (seen->second%4)!=phase && inSight()) {
                    if(phase==1 || phase==3) g.playSound(SoundGate,at,.4f,.62f);
                    else g.playSound(SoundLever,at,.3f,.58f);
                }
                // 2.2.222 (polish, sound): an occasional chain tick while the car runs (was about one a second
                // per lift in earshot, on top of the drum's pawl).
                if((phase==1 || phase==3) && s.unit()<.035f && inSight()) g.playSound(SoundLever,at,.18f,s.range(.62f,.72f));
                nearby[key]=stage;
            }
        }
        s.liftSeen.swap(nearby);
    }
    // --- The rider's sounds ------------------------------------------------------------------
    const auto &r=ride();
    const float feet=float(mine.position[2])-mine.appearance.size[2]*.5f;
    if(r.kind!=s.lastRide) {
        if(r.kind==Line) { g.playSound(SoundSwingSlow2,mine.position,.62f,.78f); g.playSound(SoundLever,mine.position,.4f,1.32f); }
        else if(r.kind==Ladder) g.playSound(SoundStep2,mine.position,.35f,1.28f);
        else if(s.lastRide==Line) g.playSound(SoundSwing,mine.position,.4f,.9f);
        s.lastRide=r.kind; s.ladderRise=0.f; s.ropeMs=0;
    }
    if(r.kind==Line) {
        s.ropeMs-=ms;
        if(s.ropeMs<=0) { s.ropeMs=320; g.playSound(SoundSwingSlow,mine.position,.18f+r.speed*.018f,.66f+r.speed*.03f); }
    } else if(r.kind==Ladder) {
        s.ladderRise+=std::abs(feet-s.lastFeet);
        if(s.ladderRise>.62f) { s.ladderRise=0.f; g.playSound(SoundStep2,mine.position,.3f,s.range(1.22f,1.34f)); }
    }
    s.lastFeet=feet;
}

// The reticle's words for the old ways and the cliff hook ("" when there is nothing to say).
inline std::wstring prompt(GameController &g,const Vec3 &aim,int ms) {
    if(!g.m_player || !active(g.m_world)) return L"";
    auto &s=clientAir();
    auto &w=g.m_world;
    Creature &me=*g.m_player;
    const auto &e=me.m_entityData;
    const auto &r=ride();
    // Letting go: said once as the ride begins, not for the whole ride.
    if(r.kind==Ladder || r.kind==Line) return r.heldMs<1500?controls::interactionPrompt("jump",L"Let go"):L"";
    const int bx=int(e.position[0])/256*256,by=int(e.position[1])/256*256;
    const Vec3 pos(float(e.position[0]-Fixed(bx)),float(e.position[1]-Fixed(by)),float(e.position[2]));
    const float feet=pos[2]-e.appearance.size[2]*.5f;
    const bool ground=(e.flags&(1u<<CreatureFlagOnGround))!=0;
    if(const Zone *z=w.zone(bx/256,by/256)) {
        for(size_t i=0;i<count(z->m_airWays);++i) {
            const Way way=airways::way(z->m_airWays,i);
            if(way.kind==Line && ground) {
                const Vec3 a=linePoint(way,0.f,bx,by);
                const float dx=pos[0]-a[0],dy=pos[1]-a[1];
                if(dx*dx+dy*dy<3.2f*3.2f && feet>a[2]-5.f && feet<a[2]-2.f) return controls::interactionPrompt("jump",L"Ride");
            }
            if(way.kind==Ladder) {
                const float fx=float(way.x-bx)+.5f-way.ox*.5f,fy=float(way.y-by)+.5f-way.oy*.5f;
                const float dx=pos[0]-fx,dy=pos[1]-fy;
                // Walking into a ladder's foot takes it, as in Alpha: no words needed there.
                if(dx*dx+dy*dy<1.6f*1.6f && ground && (std::abs(feet-float(way.z))<.6f || std::abs(feet-float(way.z1))<.6f))
                    return L"";
            }
        }
    }
    // The cliff hook: its actual target under the reticle.
    const Item &tool=e.equipment.special;
    if(tool.category!=ItemCategorySpecial || tool.id!=journey::Hook || me.m_journey.hookViewMs>0 ||
       me.m_journey.hookRest>0 || e.hp<=0 || e.stunTime>0 || e.actionLockTime>0) {
        s.hookWords.clear();s.promptMs=0;return L"";
    }
    s.promptMs-=ms;if(s.promptMs>0)return s.hookWords;
    s.promptMs=150;cliff_hook::Seat seat{};
    // Only a ledge to haul up onto earns the words; any rock face would keep them up all over hill country.
    s.hookWords=cliff_hook::find(w,me,me.sightPosition(),cliff_hook::sightAim(w,me,g.m_cameraPosition,aim),seat)?controls::interactionPrompt("tool",L"Hook"):L"";
    return s.hookWords;
}
}
