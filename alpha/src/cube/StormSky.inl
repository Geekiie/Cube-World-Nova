// Included by GameControllerRender.cpp after MeteorSky.inl. Client only.
// Thunderstorm sky (2.2.6). The strikes come from the shared schedule in
// StormWeather.h, the same one the server uses to apply the damage, so every
// peer sees a bolt where it lands without a packet:
//  - spawn(): finds strikes in the 3x3 cells of 1,024 blocks around the
//    traveler, starts the bolt and flash, and queues the thunder with a delay
//    that grows with distance (about 1 s at 150 blocks, 5 s at 1,000). A
//    storm's first rumble is heard as it builds, before any bolt.
//  - flash(): brightens sky, fog and light for the strike's flicker
//    (three pulses within a quarter second, fainter with distance).
//  - drawBolts(): a jagged white-blue column from the cloud base to the
//    struck column, drawn unlit and fogged to 2,600 blocks so it reads across
//    the country.
// StormWeather.h and Audio.h are included at the top of GameControllerRender.cpp.
namespace storm_sky {
struct Strike {
    float x=0,y=0,z=0,distance=0;
    unsigned seed=0;
    unsigned long long start=0;
};
struct Rumble { unsigned long long at=0; float volume=0,pitch=1,pan=0; };
struct State {
    const World *world=nullptr;
    const Creature *traveler=nullptr;
    int seed=0;
    Strike bolts[4];
    int count=0;
    Rumble rumbles[6];
    int pending=0;
    int day=0,time=0;
    bool known=false;
    float lastIntensity=0.f;
    unsigned long long lastTick=0;   // 2.2.16: the real time of the last spawn pass
    bool charged=false;              // 2.2.39: a charged storm (sky::charged) strikes violet
};
static State &state() { static State s; return s; }

static void bind(GameController &g) {
    auto &s=state();
    if(s.world!=&g.m_world || s.traveler!=g.m_player || s.seed!=g.m_world.getSeed() ||
       (s.known && !storm::continuousClock(s.day,s.time,g.m_world.m_day,g.m_world.m_time))) {
        s=State{};
        s.world=&g.m_world;
        s.traveler=g.m_player;
        s.seed=g.m_world.getSeed();
    }
}

static float pulse(unsigned long long age) {
    if(age<70)return 1.f;
    if(age<120)return 0.f;
    if(age<175)return .65f;
    if(age<215)return 0.f;
    if(age<270)return .35f;
    return 0.f;
}

static void queueThunder(State &s,unsigned long long at,float volume,float pitch,float pan) {
    if(s.pending>=6)return;
    s.rumbles[s.pending++]={at,volume,pitch,pan};
}

static void spawn(GameController &g,bool cavernAir,bool underwater) {
    World &w=g.m_world;
    State &s=state();
    const unsigned long long now=GetTickCount64();
    // Queued thunder plays even if the traveler steps inside meanwhile.
    const float gain=g.m_options.soundVolume*.01f;
    for(int i=0;i<s.pending;) {
        if(s.rumbles[i].at>now){++i;continue;}
        const auto r=s.rumbles[i];
        s.rumbles[i]=s.rumbles[--s.pending];
        const int roll=gain>0.f?spellsound::load(*g.m_audio, spellsound::StormRoll):0;
        const bool roof=g.m_player && g.m_player->m_ecoCovered;
        if(roll)g.m_audio->play(roll,gain*r.volume*(roof?.6f:1.f),r.pan,r.pitch,false);
    }
    for(int i=0;i<s.count;) {
        if(now-s.bolts[i].start>400)s.bolts[i]=s.bolts[--s.count];
        else ++i;
    }
    if(!w.m_hasMarketWard || !g.m_player) {s.known=false;return;}
    // 2.2.16 (the player: "just after it unfreezes, I get the white flash"): after a freeze the game clock
    // has run on, so every strike due over the whole stall came due in this one pass and flashed at
    // once. A pass more than 400 ms after the last one catches the clock up without strikes.
    const bool catchUp=s.lastTick && now-s.lastTick>400;
    s.lastTick=now;
    const int dayBefore=s.day,timeBefore=s.time;
    const bool known=s.known;
    s.day=w.m_day;s.time=w.m_time;s.known=true;
    if(!known)return;
    const auto weather=sky::at(w.m_generationSeed,w.m_day,w.m_time);
    if(weather.weather!=sky::Weather::Thunder) {s.lastIntensity=0.f;s.charged=false;return;}
    s.charged=w.m_livingGeography && sky::charged(w.m_generationSeed,weather.day);
    const auto &pos=g.m_player->m_entityData.position;
    const float px=float(pos[0]),py=float(pos[1]),pz=float(pos[2]);
    auto *here=w.getField(int(px),int(py));
    const float snowHere=here?storm::snowShare(here->temperature):0.f;
    // The storm announces itself: one low, far roll as the front builds.
    if(s.lastIntensity<.22f && weather.intensity>=.22f && snowHere<.5f)
        queueThunder(s,now+1500,.20f,.70f,float(int(wollay::landHash(w.m_generationSeed,weather.day,3)%61u)-30)*.01f);
    s.lastIntensity=weather.intensity;
    const int col=wollay::floorLand(int(px),storm::Cell),row=wollay::floorLand(int(py),storm::Cell);
    for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) {
        storm::Bolt bolt;
        if(!storm::due(w.m_generationSeed,col+dx,row+dy,dayBefore,timeBefore,w.m_day,w.m_time,bolt))continue;
        if(catchUp)continue;
        int x=bolt.x,y=bolt.y,z=0;
        const bool loaded=w.zone(bolt.x/BlocksPerZone,bolt.y/BlocksPerZone)!=nullptr;
        if(loaded) {
            if(!storm::strikePoint(w,bolt,x,y,z))continue;
        } else {
            // Beyond the loaded country: the server cannot strike there, but a
            // far flash and its roll still carry, unless this is snow country.
            if(snowHere>.5f)continue;
            z=int(w.terrainHeight(x,y,nullptr));
        }
        const float distance=std::hypot(float(x)+.5f-px,float(y)+.5f-py);
        if(distance>1700.f)continue;
        if(loaded && s.count<4 && !cavernAir && !underwater && here && weather.intensity>.32f &&
           distance<g.m_visibleTerrainSight && w.getField(x,y)) {
            Strike &strike=s.bolts[s.count++];
            strike.x=float(x)+.5f;strike.y=float(y)+.5f;strike.z=float(z);
            strike.distance=distance;strike.seed=bolt.hash;strike.start=now;
        }
        // Thunder: a sharp near crack, a long low roll from far off.
        const float closeness=1.f-(std::min)(1.f,distance/1600.f);
        const float volume=.10f+.42f*closeness*closeness;
        const float pitch=.70f+.36f*closeness*closeness+float(bolt.hash&7u)*.008f;
        // 2.2.14: pan by the camera's facing (FieldSound.h), not by the
        // compass; the old cos(world bearing) put every eastern strike in
        // the right ear whichever way the traveler looked.
        const float pan=.6f*fieldsound::bearing(float(x)+.5f-float(g.m_cameraPosition[0]),
                                                float(y)+.5f-float(g.m_cameraPosition[1]),g.m_cameraRotation[2]);
        queueThunder(s,now+300+(unsigned long long)(distance*4.5f),volume,pitch,pan);
        if(distance<40.f)g.m_screenShake=(std::max)(g.m_screenShake,.6f*(1.f-distance/40.f));
        (void)pz;
    }
}

// 2.2.14 (the player: "random white flashes covering nearly the whole screen"): a strike lit the whole sky
// toward white at any distance (up to 1,700 blocks, at least 16 % of the way), and the bloom spread
// that over the screen, while the storm itself could be too far off, or too young, to rain on the
// traveler (showers were made rarer in 2.2.9). Now the flash scales with the storm's strength
// overhead (storm, 0..1: its intensity) and falls off with the square of the distance, so a far
// strike is a faint flicker on the sky and only a near one in a full storm brightens the land.
static void flash(plasma::Vector<4,float> &sky0,plasma::Vector<4,float> &sky1,plasma::Vector<4,float> &sky2,
                  plasma::Vector<4,float> &front,plasma::Vector<4,float> &back,plasma::Vector<4,float> &fog,
                  float storm) {
    State &s=state();
    if(!s.count || storm<=0.f)return;
    const unsigned long long now=GetTickCount64();
    float light=0.f;
    const float overhead=.30f+.70f*(std::min)(1.f,(std::max)(0.f,storm));
    for(int i=0;i<s.count;++i) {
        const auto &b=s.bolts[i];
        const float close=1.f-(std::min)(1.f,b.distance/1700.f);
        const float reach=(.05f+.50f*close*close)*overhead;
        light=(std::max)(light,reach*storm::skyAfterglow(now-b.start));
    }
    if(light<=0.f)return;
    const float white[3]={s.charged?.74f:.78f,s.charged?.68f:.82f,.95f};
    for(int k=0;k<3;++k) {
        sky0[k]+=(white[k]-sky0[k])*light*.55f;
        sky1[k]+=(white[k]-sky1[k])*light*.45f;
        sky2[k]+=(white[k]-sky2[k])*light*.65f;
        fog[k]+=(white[k]-fog[k])*light*.40f;
        front[k]+=(white[k]-front[k])*light*.35f;
        back[k]+=(white[k]-back[k])*light*.30f;
    }
}

static void drawBolts(GameController &g,const plasma::Matrix<float> &view,float worldSight) {
    State &s=state();
    if(!s.count || !g.m_cubeSprite)return;
    const unsigned long long now=GetTickCount64();
    bool drawn=false;
    for(int i=0;i<s.count;++i) {
        const auto &b=s.bolts[i];
        const float on=pulse(now-b.start);
        const float visibility=storm::boltVisibility(b.distance,worldSight);
        if(on<=0.f || visibility<=.01f)continue;
        if(!drawn) {
            g.m_shader->setFogScale(worldSight);
            drawn=true;
        }
        // Unlit: material alpha 0 leaves only the darkness colour, set to the bolt's.
        g.m_shader->setDarknessColor(s.charged?plasma::Vector<4,float>(.78f+.20f*on,.64f+.20f*on,1.f,1.f):
                                               plasma::Vector<4,float>(.80f+.20f*on,.86f+.14f*on,1.f,1.f));
        g.m_shader->setMaterialColor(plasma::Vector<4,float>(1.f,1.f,1.f,0.f));
        region_light::Dice dice{b.seed};
        const float thick=(.18f+.12f*on)*visibility;
        float x=b.x,y=b.y,z=b.z+92.f;
        const int segments=14;
        for(int n=1;n<=segments;++n) {
            const float t=float(n)/segments;
            const float nx=n==segments?b.x:b.x+dice.signedUnit()*5.f*(1.f-t*.6f);
            const float ny=n==segments?b.y:b.y+dice.signedUnit()*5.f*(1.f-t*.6f);
            const float nz=b.z+92.f*(1.f-t);
            const float hx=nx-x,hy=ny-y,vz=nz-z;
            const float flat=std::sqrt(hx*hx+hy*hy);
            const float length=std::sqrt(flat*flat+vz*vz);
            plasma::Matrix<float> m;
            m.identity();
            m.translate(x+float(g.m_drawOriginX),y+float(g.m_drawOriginY),z);
            m.rotateZ(std::atan2(hx,-hy)*57.29578f);
            m.rotateX(std::atan2(flat,vz)*57.29578f);
            m.scale(thick,thick,length);
            m.translate(-.5f,-.5f,0.f);
            g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
            g.m_cubeSprite->draw();
            x=nx;y=ny;z=nz;
        }
    }
    if(drawn) {
        g.m_shader->setFogScale(worldSight);
        g.m_shader->setDarknessColor(plasma::Vector<4,float>(0.f,0.f,0.f,1.f));
        g.m_shader->setMaterialColor(plasma::Vector<4,float>(1.f,1.f,1.f,1.f));
    }
}
} // namespace storm_sky
