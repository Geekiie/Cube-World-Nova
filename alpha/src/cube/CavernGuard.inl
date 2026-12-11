namespace {
Point footPosition(const Creature &creature) {
    auto p=creature.m_entityData.position;
    // Native collision and the grounded flag use the bottom of the racial body.
    p[2]-=Fixed(creature.m_entityData.appearance.size[2]*.5f);
    return p;
}
Point aboveFeet(Point point,float height) {
    point[2]+=Fixed(height);
    return point;
}
float breathHeight(const Creature &c) {
    return std::clamp(c.m_entityData.appearance.size[2]*.44f,.24f,1.45f);
}
bool plottedFloor(World &w,const Point &origin,float vx,float vy,Point &mark) {
    int x=int(origin[0]+Fixed(vx)),y=int(origin[1]+Fixed(vy)),z=int(origin[2]);
    auto *zone=w.zone(x/256,y/256);if(!zone)return false;
    // Choose the nearest supported floor. Looking down from above first could
    // select a walkable balcony over an entirely different combat space.
    for(int turn=0;turn<=11;++turn) {
        const int candidate=(turn+1)/2;
        const int h=z-1+(turn%2?-candidate:candidate);
        if(h>z+4 || h<z-6)continue;
        const Block &b=w.getBlock(x,y,h,zone);
        if(!b.isSolid() && b.blockType()!=BlockWater)continue;
        if(w.getBlock(x,y,h+1,zone).blockType()!=BlockAir ||
           w.getBlock(x,y,h+2,zone).blockType()!=BlockAir)continue;
        mark={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h)+1.12f};
        if(clearRay(w,aboveFeet(origin,.54f),aboveFeet(mark,.42f)))return true;
    }
    return false;
}
void guardTurn(World &w,Creature &boss,int floor,int biome,bool scar,int elapsed,ServerUpdates &out,std::set<Zone*> &changed) {
    if(w.m_client || boss.m_entityData.hp<=0)return;
    int &timer=boss.m_fieldcraftTime;
    // 2.2.18: a stun window (a parry knockdown, a broken guard) breaks off the stroke being wound up.
    if(boss.m_entityData.stunTime>0) {
        if(timer>0){timer=-600;boss.m_cavernBeat=0;}
        return;
    }
    if(timer<0) {timer=std::min(0,timer+elapsed);return;}
    bool angered=boss.m_entityData.hp<=boss.maxHP()*.5f;
    const auto absolute=scar?wollay::scarCombatDepth(w,boss):std::int64_t(floor);
    auto pace=guard::cadence(absolute,scar,angered);
    const bool echo=scar && boss.m_cavernBeat==3;
    bool start=timer==0;
    if(start) {
        Creature *target=nullptr,*second=nullptr;
        float weight=-1.f,secondWeight=-1.f;
        const Point origin=footPosition(boss);
        for(const auto &mark:boss.m_aggro) {
            auto *candidate=w.creatureByID(mark.first);
            if(!candidate || candidate->m_entityData.hp<=0 || candidate->m_entityData.hostilityType!=HostilityPlayer)continue;
            if(!scar && town_depths::campTruce(w,&boss,candidate))continue;
            const Point feet=footPosition(*candidate);
            auto d=plasma::Vector<3,float>(feet-origin);
            if(std::abs(d[2])>5.5f || d.squaredLength()>245.f ||
                !clearRay(w,aboveFeet(origin,breathHeight(boss)),aboveFeet(feet,breathHeight(*candidate))))continue;
            if(mark.second>=weight) {second=target;secondWeight=weight;target=candidate;weight=mark.second;}
            else if(mark.second>secondWeight) {second=candidate;secondWeight=mark.second;}
        }
        if(!target) {timer=-440;boss.m_cavernBeat=0;return;}
        // A second expedition member can draw the follow-up. Its ground marks
        // always appear at the new target before the blow lands.
        if(scar && second && boss.m_cavernBeat==1)target=second;
        boss.m_fieldcraftOrigin=origin;boss.m_fieldcraftAim=footPosition(*target);
    }
    auto delta=plasma::Vector<3,float>(boss.m_fieldcraftAim-boss.m_fieldcraftOrigin);
    float len=std::sqrt(delta[0]*delta[0]+delta[1]*delta[1]);
    float dx=len>.1f?delta[0]/len:1.f,dy=len>.1f?delta[1]/len:0.f;
    float reach=std::clamp(len,3.f,14.f);
    int pattern=guard::imprint(biome,boss.m_cavernBeat,boss.m_cavernSequence,floor);
    const int work=scar?scarworks::read(boss.m_entityData.questZone[1]):-1;
    const int court=town_depths::townSentinel(boss.m_entityData.questZone[2])?
        deep_work::born(floor-1,biome,boss.m_entityData.race):-1;
    const bool oldGiant=work==9 && boss.m_entityData.race==RaceRuneGiant;
    auto reaches=[&](float along,float side) {
        if(echo) {
            const float radius=along*along+side*side;
            return radius>36.f && radius<113.f && !(along<0 && std::abs(side)<2.8f);
        }
        if(court>=0)return deep_work::stroke(court,boss.m_cavernBeat,along,side,reach);
        if(work<0)return guard::threatened(pattern,along,side,reach);
        const int pulse=oldGiant?(boss.m_cavernBeat+boss.m_cavernSequence)%3:boss.m_cavernBeat;
        return scarworks::struck(work,pulse,along,side,reach);
    };
    int windup=pace.warning-(boss.m_cavernBeat?100:0);
    if(work>=0)windup+=work==4?170:work==3?-65:40*(work%3);
    if(court>=0)windup+=deep_work::courts[court].delay;
    if(echo)windup=pace.warning+320;
    bool refresh=timer<windup/2 && timer+elapsed>=windup/2;
    bool rising=(scar || court>=0) && timer<windup/4 && timer+elapsed>=windup/4;
    bool finalCue=(scar || court>=0) && timer<windup*4/5 && timer+elapsed>=windup*4/5;
    auto impact=[&](const Point &at,int count,float speed) {
        dust(out,at,biome,count);
        if(court>=0) {
            auto &spark=out.particles.back();const auto &t=deep_work::courts[court].light;
            spark.color={t[0]/255.f,t[1]/255.f,t[2]/255.f,.92f};spark.size=.26f;
        }
        if(work>=0){
            auto &spark=out.particles.back();const auto &t=scarworks::works[work].color;
            spark.color={t[0]/255.f,t[1]/255.f,t[2]/255.f,.90f};
            if(work==4 || work==6 || work==8)spark.type=ParticleLitCube;
        }
        if(echo) {
            auto &spark=out.particles.back();spark.type=ParticleLitCube;
            spark.color={.61f,.80f,.88f,.94f};spark.size=.26f;
        }
        if(speed>1.f) out.particles.back().acceleration[2]=speed;
    };
    const auto stroke=guardian_substance::stroke(biome,work,court,oldGiant,echo);
    auto fragments=[&](const Point &at,float forward,float across,float up,int count,float scale) {
        ServerUpdates::ParticlePacket part;
        part.position=at;part.type=guardian_substance::First+stroke.grain;part.count=count;
        part.color={stroke.color[0]/255.f,stroke.color[1]/255.f,stroke.color[2]/255.f,.96f};
        part.size=stroke.weight*scale;part.spread=.32f+.13f*scale;
        part.acceleration={forward*dx-across*dy,forward*dy+across*dx,up};
        out.particles.push_back(part);
    };
    const float bearing=std::atan2(dy,dx)*57.29578f;
    if(start) {
        // The first flecks drag into the loaded foot on the contact side.
        for(int side:{-1,1}) {
            Point sole;
            if(plottedFloor(w,boss.m_fieldcraftOrigin,side*dy*1.5f,-side*dx*1.5f,sole))
                fragments(sole,-.35f,side*.65f,.62f,2,.46f);
        }
    }
    if(start || rising || refresh || finalCue) {
        // Project only the real damage footprint onto visible terrain. The
        // stationary origin/aim survive native AI movement during the wind-up.
        int raised=0;
        // 2.2.222: the dust footprint keeps to the same late window as the decal (tell::markWindow), so a high
        // level or hard world keeper stays a reaction test; earlier beats keep their sound only.
        const bool footprintShown=windup-(timer+std::max(elapsed,1))<=tell::markWindow(boss,windup);
        if(footprintShown) for(int a=-16;a<=16;a+=2) for(int b=-16;b<=16;b+=2) {
            if(!reaches(float(a),float(b)))continue;
            Point mark;
            if(!plottedFloor(w,boss.m_fieldcraftOrigin,a*dx-b*dy,a*dy+b*dx,mark))continue;
            impact(mark,1,finalCue?2.4f:refresh?1.6f:.6f);
            if(scar && !finalCue) {
                auto &spark=out.particles.back();
                spark.size=rising?.27f:.24f;
            }
            // Patch 701 (the player: no flat overlay to show an attack): the last beat no longer lays coloured tiles over
            // the footprint; the ground itself works there (tell::mark below, drawn as the keeper's own stuff).
            if((rising || refresh) && raised<12 && guardian_light::shoulderMark(boss.m_entityData.appearance.size[2],a,b) &&
               (!reaches(float(a),float(b-2)) || !reaches(float(a),float(b+2)) ||
                !reaches(float(a-2),float(b)) || !reaches(float(a+2),float(b)))) {
                auto shoulder=out.particles.back();
                const int sx=int(mark[0]),sy=int(mark[1]),sz=int(mark[2]);
                auto *air=w.zone(sx/256,sy/256);
                if(air && w.getBlock(sx,sy,sz+2,air).blockType()==BlockAir) {
                    shoulder.position[2]+=refresh?1.65f:.82f;
                    shoulder.size=refresh?.19f:.16f;
                    out.particles.push_back(shoulder);
                    ++raised;
                }
            }
        }
        constexpr int cues[]={SoundMagic02,SoundLever,SoundWatersplash,SoundChannelHit,SoundFireHit,SoundLichScream};
        ServerUpdates::SoundPacket audio{};audio.position=plasma::Vector<3,float>(boss.m_fieldcraftOrigin);
        audio.volume=finalCue?.46f:rising?.22f:refresh?.34f:.62f;audio.pitch=(finalCue?1.19f:refresh?1.05f:.68f)+.05f*boss.m_cavernBeat;
        audio.sound=court>=0?deep_work::courts[court].call:echo?SoundSlamGround:work<0?cues[biome]:scarworks::works[work].warn;
        if(echo)audio.pitch=finalCue?.71f:.49f;
        cries::voiceCue(boss,audio.sound,audio.pitch); // 2.2.19: no big roar from a small or non-roaring keeper
        out.sounds.push_back(audio);
    }
    // 2.2.18 (the player: "for like the ground circle aoe attacks enemies do, there's still no indicator that it's
    // happening or when it causes damage"): the struck ground is laid out as a decal that fills over the wind-up
    // and flashes as the blow lands (FoeTelegraph.h Stroke; the client rebuilds the very same `reaches`).
    if(start) tell::bodyMotion(&out,boss,echo?tell::Stamp:pattern%3==0?tell::Plant:pattern%3==1?tell::SweepBody:tell::CastDown,windup,1.25f);
    const float strokeHeading=std::atan2(dy,dx);
    const float strokePack=float((pattern&15)|((boss.m_cavernBeat&3)<<4)|((boss.m_cavernSequence&3)<<6)|(int(echo)<<8)|
        (int(oldGiant)<<9)|(((court+1)&255)<<10)|(((work+1)&31)<<18));
    const float strokeR=stroke.color[0]/255.f,strokeG=stroke.color[1]/255.f,strokeB=stroke.color[2]/255.f;
    // Patch 701: what the stroke is made of, by the keeper's ground (flint, brass, pool, root, cinder, vellum).
    static constexpr int strokeStuffs[6]={tell::Stone,tell::Spark,tell::Water,tell::Thorn,tell::Fire,tell::Dust};
    const int strokeStuff=echo?int(tell::Earth):strokeStuffs[(biome%6+6)%6];
    // 2.2.20: the mark shows for the last tell::markWindow of the wind-up (short at high level and difficulty).
    const int strokeWindow=tell::markWindow(boss,windup),strokeLeft=windup-timer;
    if(strokeLeft<=strokeWindow && (timer/100!=(timer+std::max(elapsed,1))/100 || start ||
                                    strokeLeft+std::max(elapsed,1)>strokeWindow))
        tell::mark(&out,tell::Stroke,boss.m_fieldcraftOrigin,reach,
            std::clamp(1.f-float(strokeLeft)/float(std::max(1,strokeWindow)),0.f,1.f),strokeHeading,strokePack,
            .35f+.65f*strokeR,.35f+.65f*strokeG,.35f+.65f*strokeB,tell::clarity(boss),strokeStuff);
    if(strokeLeft>tell::FlashLeadMs && strokeLeft-std::max(elapsed,1)<=tell::FlashLeadMs)
        tell::flashBody(&out,boss,w.getClock()); // 2.2.20: the keeper's outline flashes as it lets go
    timer+=std::max(elapsed,1);
    if(timer<windup)return;
    tell::flash(&out,tell::Stroke,boss.m_fieldcraftOrigin,reach,strokeHeading,strokePack,
        .35f+.65f*strokeR,.35f+.65f*strokeG,.35f+.65f*strokeB,tell::clarity(boss),strokeStuff);
    // A missed strike still hits terrain. Every ground response is fitted to
    // the very same held aim, exposed top and pressure shape as the attack.
    Point soundAt=boss.m_fieldcraftOrigin;
    float nearestAim=1e10f;
    for(const auto &site:guardian_substance::contactFloor(boss.m_cavernBeat,boss.m_cavernSequence,reaches)) {
        if(site.rank==~0u)continue;
        float a=float(site.along),b=float(site.side);
        Point mark;
        if(!plottedFloor(w,boss.m_fieldcraftOrigin,a*dx-b*dy,a*dy+b*dx,mark))continue;
        float da=a-reach;float distance=da*da+b*b;
        if(distance<nearestAim){nearestAim=distance;soundAt=mark;}
        const float sign=b<0.f?-1.f:1.f;
        const float drift=.67f+.10f*(site.rank%6);
        fragments(mark,stroke.kick*drift,sign*stroke.tangent*drift,stroke.rise,3,1.f);
        if((site.rank&1u)==0u) {
            auto residue=out.particles.back();
            residue.type=guardian_substance::Imprint;residue.count=1;
            residue.acceleration={bearing+sign*(16+site.rank%29),0,0};residue.spread=0;
            residue.size=.46f;residue.color[3]=.62f;
            out.particles.push_back(residue);
        }
    }
    // Damage everyone standing inside the marked space just once per beat.
    // Moving beyond it, dodging, changing level or sheltering behind rock all work.
    for(auto &entry:w.m_creatures) {
        auto *player=entry.second;
        if(!player || player->m_entityData.hostilityType!=HostilityPlayer || player->m_entityData.hp<=0 ||
           player->m_entityData.rollTime>0 || player->m_entityData.binaryToggles.dodge)continue;
        if(!scar && town_depths::campTruce(w,&boss,player))continue;
        const Point feet=footPosition(*player);
        auto d=plasma::Vector<3,float>(feet-boss.m_fieldcraftOrigin);
        if(std::abs(d[2])>5.5f || !reaches(d[0]*dx+d[1]*dy,-d[0]*dy+d[1]*dx) ||
           !clearRay(w,aboveFeet(boss.m_fieldcraftOrigin,breathHeight(boss)),aboveFeet(feet,breathHeight(*player))))continue;
        const bool physical=court>=0?deep_work::courts[court].physical:work>=0?(work==0 || work==4 || work==6 || work==7 || work==8):(biome==1 || biome==3);
        const bool deep=scar || court>=0;
        float strength=guard::signature(boss.attackPower(),0.f,pace,boss.m_cavernBeat,deep);
        if(deep)player->m_skillCooldowns[guard::ContactRecovery]=1300;
        const auto before=out.hits.size();
        const bool landed=w.attackCreature(player,&boss,strength,false,!deep && (biome==2 || biome==4),
            !deep && biome==1?.14f:!deep && biome==3?.09f:0.f,player->m_entityData.position,
            {dx,dy,biome==2?.40f:.08f},&out,&changed,!physical,guard::GroundPulse,nullptr,true);
        if(landed)fragments(aboveFeet(feet,breathHeight(*player)),stroke.kick*.7f,
            (d[1]*dx-d[0]*dy<0?-1.f:1.f)*stroke.tangent,stroke.rise*.75f,6,.78f);
        else if(out.hits.size()>before && out.hits.back().targetId==player->m_id &&
                out.hits.back().hitType==HitTypeBlock)
            fragments(aboveFeet(feet,breathHeight(*player)),-stroke.kick,.5f,1.65f,4,.66f);
    }
    ServerUpdates::SoundPacket crash{};crash.position=plasma::Vector<3,float>(soundAt);
    constexpr int impacts[]={SoundMagic02,SoundSpikeTrap,SoundWatersplash,SoundChannelHit,SoundFireHit,SoundLichScream};
    crash.sound=court>=0?deep_work::courts[court].blow:work<0?impacts[biome]:scarworks::works[work].impact;crash.volume=.65f;crash.pitch=.95f+boss.m_cavernBeat*.10f;cries::voiceCue(boss,crash.sound,crash.pitch);out.sounds.push_back(crash);
    // Sample once at the end of the regular train. The extra beat announces
    // its own ground, waits longer to strike and cannot trigger another echo.
    if(!echo && scar && boss.m_cavernBeat+1==pace.beats && absolute>wollay::ScarSlots) {
        const auto moment=(std::uint64_t(std::uint32_t(w.m_day))<<32)|std::uint32_t(w.m_time);
        const auto draw=wollay::scar_atlas::fault(moment^std::uint64_t(boss.m_id));
        if(guard::returningShock(absolute,draw)) {
            boss.m_cavernBeat=3;timer=-760;return;
        }
    }
    if(++boss.m_cavernBeat<pace.beats)timer=-550;
    else {
        timer=-pace.recovery;boss.m_cavernBeat=0;boss.m_cavernSequence=(boss.m_cavernSequence+1)%3;
        if(scar || court>=0) {
            // The floor glow falls away and the guardian briefly lowers its guard.
            Point settled;
            if(plottedFloor(w,footPosition(boss),0,0,settled))
                fragments(settled,-.28f,0,.64f,4,.49f);
            ServerUpdates::SoundPacket settle{};settle.position=plasma::Vector<3,float>(boss.m_entityData.position);
            settle.sound=court>=0?deep_work::courts[court].call:SoundLever;settle.volume=.36f;settle.pitch=.61f;out.sounds.push_back(settle);
        }
    }
}
}
