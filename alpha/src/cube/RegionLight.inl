// Included by GameControllerRender.cpp after FrameLight. The light character of
// each land family and gallery theme (cube/RegionPalette.h), the small mystic
// auras around ancient and magical places, and the cheap local lights that go
// with them: glowing undergrowth, drifting motes and wisps, lamp flicker,
// crystal shimmer and dust in the cave light. Client only. Placement and
// timing come from the world seed and clock; effects are budgeted per frame.
// cube/RegionPalette.h is included at the top of GameControllerRender.cpp.
namespace region_light {
using palette::Tone;
enum AuraKind { CultureAura=0, PortalAura=10, SiteAura=20, IsleAura=30 };
struct Frame {
    palette::Grade grade;   // smoothed toward the land under the camera
    palette::Aura aura;
    bool open=false;        // graded open country this frame
    float night=0.f;
    float rain=0.f;
    unsigned seed=0;
    int clock=0;
    int sampledAt=-100000;
    plasma::Vector<3,float> sampledFrom{0,0,0};
};
static Frame s_frame;

inline float rim(float daylight) { return 4.f*daylight*(1.f-daylight); }
inline float smooth01(float v) { v=(std::max)(0.f,(std::min)(1.f,v)); return v*v*(3.f-2.f*v); }
struct Dice {
    unsigned state;
    unsigned next() { state=state*1664525u+1013904223u; return state^(state>>15); }
    float unit() { return float(next()>>8)*(1.f/16777216.f); }
    float signedUnit() { return unit()*2.f-1.f; }
};

static palette::Aura findAura(GameController &g,const plasma::Vector<3,Fixed> &eye) {
    palette::Aura aura;
    World &w=g.m_world;
    const float ex=float(eye[0]),ey=float(eye[1]),ez=float(eye[2]);
    auto distance=[&](float x,float y){return std::sqrt((x-ex)*(x-ex)+(y-ey)*(y-ey));};
    // The five monuments of the old procession.
    const auto plan=wollay::crownPlan(w.m_generationSeed,true);
    constexpr Tone cultures[]={{.95f,.64f,.32f},{.94f,.82f,.55f},{.72f,.74f,1.f},{1.f,.58f,.28f},{.62f,.96f,.56f}};
    for(int k=voices::Engine;k<=voices::Grove;++k) {
        const auto mark=voices::site(plan,k);
        const float d=distance(float(mark.u),float(mark.v));
        if(d<130.f)palette::addAura(aura,.80f*palette::falloff(d,130.f),cultures[k],CultureAura+k,float(mark.u),float(mark.v),ez);
    }
    // The druids' rune portal, brighter while its field is open.
    for(const auto &entry:w.m_creatures) {
        const Creature *c=entry.second;
        if(!c || c->m_entityData.questZone[2]!=wollay::runePortalNode)continue;
        const auto &p=c->m_entityData.position;
        const float d=distance(float(p[0]),float(p[1]));
        if(d>=84.f)continue;
        const bool lit=(c->m_entityData.appearance.appearanceFlags&wollay::runePortalLit)!=0;
        palette::addAura(aura,(lit?1.f:.66f)*palette::falloff(d,84.f),{.56f,.96f,.64f},PortalAura,float(p[0]),float(p[1]),float(p[2]));
    }
    // Weather-touched sites and the sky islands of the zone overhead.
    const int zx=int(ex)/BlocksPerZone,zy=int(ey)/BlocksPerZone;
    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
        Zone *zone=w.zone(zx+dx,zy+dy);
        if(!zone)continue;
        const auto &site=zone->m_skyFeature;
        Tone tone{0,0,0};
        switch(site.kind) {
        case sky::Site::Thunderglass: tone={.64f,.60f,1.f};break;
        case sky::Site::StarVault: tone={.54f,.64f,1.f};break;
        case sky::Site::FallVault: tone={1.f,.58f,.34f};break;
        case sky::Site::Seedbed: tone={.76f,1.f,.56f};break;
        default: break;
        }
        if(tone.r+tone.g+tone.b>0.f) {
            const float d=distance(float(site.x),float(site.y));
            if(d<96.f)palette::addAura(aura,.70f*palette::falloff(d,96.f),tone,SiteAura+int(site.kind),
                                      float(site.x),float(site.y),float(site.z));
        }
        if(!dx && !dy && zone->m_skyFloor>0 && ez>float(zone->m_skyFloor-16))
            palette::addAura(aura,.75f*smooth01((ez-float(zone->m_skyFloor-16))/24.f),{1.f,.94f,.74f},IsleAura,ex,ey,ez);
    }
    return aura;
}

// Once per frame, before the cloud wash: what air the camera stands in.
static void survey(GameController &g,float daylight,bool open,float rain) {
    World &w=g.m_world;
    auto &f=s_frame;
    f.seed=unsigned(w.m_generationSeed);f.clock=w.m_clock;f.night=1.f-daylight;f.rain=rain;
    f.open=open && w.m_livingGeography;
    if(!f.open)return;
    const auto &eye=g.m_player?g.m_player->m_entityData.position:g.m_cameraPosition;
    const plasma::Vector<3,float> here{float(eye[0]),float(eye[1]),float(eye[2])};
    const float moved=(here-f.sampledFrom).squaredLength();
    const bool jump=moved>512.f*512.f;
    // The land and the auras are sampled five times a second; the colours
    // then ease toward them, so a teleport fades instead of snapping.
    static palette::Grade target;
    static palette::Aura targetAura;
    if(jump || w.m_clock-f.sampledAt>200 || w.m_clock<f.sampledAt || moved>16.f*16.f) {
        const int x=int(eye[0]),y=int(eye[1]);
        const palette::Climate climate{w.blendedTemperature(x,y),w.blendedHumidity(x,y),w.oceanShare(x,y),
                                       w.blendedFirelands(x,y)};
        target=palette::at(w.m_generationSeed,x,y,w.m_compactSettlements,climate);
        const auto glades=glade::at(w.m_generationSeed,x,y);
        if(glades.mix>0) {
            auto &air=target.air;
            auto blend=[&](float (&into)[3],float r,float g,float b) {
                const float values[]={r,g,b};
                for(int i=0;i<3;++i)into[i]+=(values[i]-into[i])*glades.mix;
            };
            blend(air.sky,.95f,1.02f,1.08f);blend(air.front,1.07f,1.f,.93f);
            blend(air.moon,.84f,1.08f,1.32f);blend(air.night,.68f,.84f,1.24f);
            blend(air.fog,.84f,.97f,1.19f);blend(air.dusk,.09f,-.02f,.055f);
            air.flora*=1.f-.82f*glades.mix;
        }
        targetAura=findAura(g,eye);
        f.sampledAt=w.m_clock;f.sampledFrom=here;
    }
    // 2.2.16: a frame after a freeze counts at most 50 ms, so the grade never leaps to a new land.
    const float ease=jump?1.f:1.f-std::exp(-.0016f*float((std::min)(50,(std::max)(0,g.m_frameMilliseconds))));
    float *to=&f.grade.air.sky[0];
    const float *from=&target.air.sky[0];
    for(int i=0;i<palette::AirFloats;++i)to[i]+=(from[i]-to[i])*ease;
    for(int i=0;i<palette::FamilyCount;++i)f.grade.share[i]+=(target.share[i]-f.grade.share[i])*ease;
    f.grade.fey+=(target.fey-f.grade.fey)*ease;
    f.grade.key=target.key;
    auto &a=f.aura;
    if(jump || targetAura.kind!=a.kind) {
        // A different site fades its predecessor out before it takes the colour.
        a.strength-=(std::min)(a.strength,ease*1.2f);
        if(a.strength<=.01f || jump){a=targetAura;a.strength=jump?targetAura.strength:0.f;}
    } else {
        a.strength+=(targetAura.strength-a.strength)*ease;
        a.x=targetAura.x;a.y=targetAura.y;a.z=targetAura.z;
    }
}

// The region's grade over the climate sky: sky gradient, haze colour,
// sun and bounce, golden hour and the night hue. Nights never get darker.
static void gradeSky(float daylight,bool morning,plasma::Vector<4,float> &sky0,plasma::Vector<4,float> &sky1,
                     plasma::Vector<4,float> &sky2,plasma::Vector<4,float> &front,plasma::Vector<4,float> &back,
                     plasma::Vector<4,float> &fog) {
    const auto &f=s_frame;
    if(!f.open)return;
    const auto &a=f.grade.air;
    const float d=daylight,n=1.f-daylight,glow=rim(daylight);
    float dusk[3]={a.dusk[0],a.dusk[1],a.dusk[2]};
    if(morning){dusk[0]*=.70f;dusk[1]=dusk[1]*.90f+.01f;dusk[2]=dusk[2]*1.10f+.02f;}
    const float keep=.94f+.06f*n;
    auto skyGrade=[&](plasma::Vector<4,float> &c,float horizon,float sunset) {
        const float before=palette::luminance(&c[0]);
        for(int i=0;i<3;++i)c[i]*=a.night[i]+(a.sky[i]-a.night[i])*d;
        if(n>.5f)palette::keepLuminance(&c[0],before,1.f);
        for(int i=0;i<3;++i)c[i]=(std::max)(0.f,c[i]+a.horizon[i]*d*horizon+dusk[i]*glow*sunset);
    };
    skyGrade(sky0,.6f,1.f);
    skyGrade(sky1,1.f,.35f);
    skyGrade(sky2,0.f,.5f);
    auto lightGrade=[&](plasma::Vector<4,float> &c,const float *mul,float sunset) {
        const float before=palette::luminance(&c[0]);
        for(int i=0;i<3;++i)c[i]=(std::max)(0.f,c[i]*mul[i]+dusk[i]*glow*sunset);
        palette::keepLuminance(&c[0],before,keep);
    };
    lightGrade(front,a.front,.6f);
    lightGrade(back,a.back,0.f);
    lightGrade(fog,a.fog,.25f);
    // Ancient places: a faint hue in the haze and bounce, a little more at night.
    const auto &aura=f.aura;
    if(aura.strength>.002f) {
        const float s=aura.strength*(.55f+.45f*n);
        const float level=palette::luminance(&fog[0]);
        for(int i=0;i<3;++i) {
            fog[i]+=(aura.color[i]*level*1.5f-fog[i])*.14f*s;
            back[i]+=aura.color[i]*.05f*s;
            sky2[i]+=aura.color[i]*.03f*s;
            sky1[i]+=(aura.color[i]*palette::luminance(&sky1[0])*1.4f-sky1[i])*.06f*s;
        }
        if(aura.kind==IsleAura)for(int i=0;i<3;++i)front[i]*=1.f+.04f*s;
    }
}

// After the night floor: the region's grade on all materials, its moon
// colour on the diffuse sky return, and the view distance.
static float finish(plasma::Vector<4,float> &tint,plasma::Vector<4,float> &moonBounce,
                    plasma::Vector<4,float> &terrainAmbient,float daylight) {
    const auto &f=s_frame;
    if(!f.open)return 1.f;
    const auto &a=f.grade.air;
    const float stars=(1.f-daylight)*(1.f-daylight);
    for(int i=0;i<3;++i) {
        tint[i]*=a.grade[i];
        moonBounce[i]*=a.moon[i];
        terrainAmbient[i]*=1.f+(a.moon[i]-1.f)*stars;
    }
    return a.haze;
}

// Galleries, chambers and water keep their own palettes; the surface grade stops.
static float closed() { s_frame.open=false; return 1.f; }

// Underground air: each gallery theme breathes with its own light.
static void depthAir(int theme,int clock,plasma::Vector<4,float> &front,plasma::Vector<4,float> &back,
                     plasma::Vector<4,float> &fog) {
    const float s1=std::sin(clock*.0007f),s2=std::sin(clock*.0011f+1.f);
    switch(theme) {
    case 0: back[0]*=1.f+.04f*s1;back[1]*=1.f+.02f*s2;back[2]*=1.f+.05f*s1;break;
    case 1: {const float k=palette::flicker(0x4b1du,clock)-.92f;for(int i=0;i<3;++i)front[i]*=1.f+.30f*k;break;}
    case 2: fog[1]*=1.f+.03f*s1;fog[2]*=1.f+.04f*s1;back[2]*=1.f+.02f*s2;break;
    case 3: back[1]*=1.f+.03f*std::sin(clock*.0005f);break;
    case 4: {const float k=palette::flicker(0x93c7u,clock)-.92f;front[0]*=1.f+.50f*k;front[1]*=1.f+.30f*k;break;}
    case 5: {const float k=1.f+.03f*std::sin(clock*.0004f);for(int i=0;i<3;++i)fog[i]*=k;break;}
    default: break;
    }
}

// Flowers that answer the night in mushroom woods, marsh and jungle (and in a
// fey country). The share comes from the blended grade, so glowing flora thin
// out across a border. Returns the tone index or -1.
inline bool glowable(int type) {
    switch(type) {
    case PlantFlowers2: case PlantFlowers: case PlantEchinacea2: case PlantTendril: case PlantTulipsColorful:
    case PlantCornflower: case PlantDesertFlower01: case PlantDesertFlower02: case PlantWaterLily01:
    case PlantWaterLily02: case PlantLiana: case PlantMeadowBell: case PlantMoonShell: case PlantFloweringSedge:
        return true;
    default: return false;
    }
}
inline bool foliage(int type) {
    return (type>=PlantFlowers2 && type<=PlantEchinacea2 && type!=PlantLavaFlower && type!=PlantLavaGrass) ||
        type==PlantLeaf || (type>=PlantTendril && type<=PlantWaterLily02) || (type>=PlantIvy && type<=PlantWallRosesWhite) ||
        type==PlantLiana || type==PlantMeadowBell || type==PlantMeadowPoppy || type==PlantMoonShell ||
        (type>=PlantMarshRush && type<=PlantFrostedSeedheads);
}
static bool floraGlow(const Plant &p,Tone &tone,float &pulse) {
    const auto &f=s_frame;
    if(!f.open || f.night<.35f || f.grade.air.flora<=0.f || (p.flags&(1<<PlantFlagEmissive)) || !glowable(p.type))
        return false;
    const unsigned h=wollay::landHash(f.seed^0x676c6f77u,int(p.position[0]),int(p.position[1])*7+int(p.position[2]));
    float u=float(h&0xffffu)/65536.f;
    int chosen=-1;
    for(int k=0;k<palette::FamilyCount && chosen<0;++k) {
        const float part=f.grade.share[k]*palette::family(k).flora;
        if(u<part)chosen=k;
        u-=part;
    }
    if(chosen<0) {
        // Whatever the fey mood adds to the blended share glows teal-violet.
        float fey=f.grade.air.flora;
        for(int k=0;k<palette::FamilyCount;++k)fey-=f.grade.share[k]*palette::family(k).flora;
        if(f.grade.fey<=0.f || u>=fey)return false;
        tone=(h>>17)&1?Tone{.52f,.96f,1.f}:Tone{.80f,.62f,1.f};
    } else tone=palette::floraTone(chosen,h>>17);
    const float wake=smooth01((f.night-.35f)/.30f);
    pulse=wake*(.55f+.45f*std::sin(f.clock*.0017f+float((h>>16)&1023u)*.0061f));
    return pulse>.01f;
}
// The plant's material colour: a small patch-wise hue drift in the region's
// grass and leaves, and the glow of a night flower.
static plasma::Vector<4,float> plantColor(const Plant &p,plasma::Vector<4,float> color) {
    const auto &f=s_frame;
    if(!f.open)return color;
    if(foliage(p.type)) {
        const unsigned h=wollay::landHash(f.seed^f.grade.key^0x76656730u,int(p.position[0])>>3,int(p.position[1])>>3);
        color[0]*=1.f+.025f*(float(h&15u)-7.5f)/7.5f;
        color[1]*=1.f+.020f*(float((h>>4)&15u)-7.5f)/7.5f;
        color[2]*=1.f+.025f*(float((h>>8)&15u)-7.5f)/7.5f;
    }
    Tone tone;float pulse;
    if(floraGlow(p,tone,pulse)) {
        const float k=.55f*pulse;
        color[0]=color[0]*(1.f-k)+tone.r*1.2f*k;
        color[1]=color[1]*(1.f-k)+tone.g*1.2f*k;
        color[2]=color[2]*(1.f-k)+tone.b*1.2f*k;
        color[3]+=4.f*pulse;
    }
    return color;
}

// Firefly-type motes glow by their alpha (server fireflies carry .8) and fade
// in and out instead of popping.
inline float moteEnvelope(const Particle &p) {
    const float in=float(p.age)/350.f,out=float(p.lifetime-p.age)/600.f;
    return (std::max)(0.f,(std::min)(1.f,(std::min)(in,out)));
}
inline float moteGlow(const Particle &p,float daylight,bool cavern) {
    return 1.f+(std::max)(0.f,p.color[3])*4.f*(cavern?1.f:1.f-.75f*daylight);
}

static void pushLight(GameController &g,std::vector<FrameLight> &lights,const plasma::Vector<3,Fixed> &at,
                      float radius,plasma::Vector<3,float> color,float range) {
    if(!g.isSphereVisible(at,radius,range))return;
    FrameLight light;light.position=at;light.radius=radius*1.48f;light.color=color;
    light.distanceSquared=plasma::Vector<3,float>(g.m_cameraPosition-at).squaredLength();
    lights.push_back(light);
}

// The frame's small local lights: two nearest glowing flowers, two nearest
// wisps or site motes, and up to three animated landmark pools underground.
static void addLights(GameController &g,std::vector<FrameLight> &lights,float range,Zone *viewerZone,
                      bool mineAir,int mineFloor) {
    auto &f=s_frame;
    World &w=g.m_world;
    const auto &camera=g.m_cameraPosition;
    struct Near { float d=1e9f; plasma::Vector<3,Fixed> at; plasma::Vector<3,float> color; float radius=0; };
    auto keep=[](Near *best,int n,const Near &c) {
        for(int i=0;i<n;++i)if(c.d<best[i].d){for(int j=n-1;j>i;--j)best[j]=best[j-1];best[i]=c;return;}
    };
    if(f.open && f.night>.35f && f.grade.air.flora>0.f) {
        Near best[2];
        const int cx=int(camera[0])/BlocksPerChunk,cy=int(camera[1])/BlocksPerChunk;
        for(int y=cy-1;y<=cy+1;++y)for(int x=cx-1;x<=cx+1;++x) {
            if(x<g.m_chunkOrigin[0] || y<g.m_chunkOrigin[1] || x>=g.m_chunkOrigin[0]+g.m_viewDistance ||
               y>=g.m_chunkOrigin[1]+g.m_viewDistance || x<0 || y<0 || x>=ChunksPerWorld || y>=ChunksPerWorld)continue;
            Chunk *chunk=&g.m_chunks[(y%g.m_viewDistance)*g.m_viewDistance+x%g.m_viewDistance];
            EnterCriticalSection(&chunk->lock);
            if(chunk->drawPosition==plasma::Vector<2,int>(x,y))for(const auto &plant:chunk->plants) {
                const float d=plasma::Vector<3,float>(plant.position-camera).squaredLength();
                if(d>28.f*28.f || d>=best[1].d)continue;
                Tone tone;float pulse;
                if(!floraGlow(plant,tone,pulse))continue;
                Near c;c.d=d;c.at=plant.position+plasma::Vector<3,Fixed>(Fixed(0),Fixed(0),Fixed(.6f));
                c.color=plasma::Vector<3,float>(tone.r,tone.g,tone.b)*(.30f*pulse);c.radius=3.4f;
                keep(best,2,c);
            }
            LeaveCriticalSection(&chunk->lock);
        }
        for(const auto &b:best)if(b.radius>0)pushLight(g,lights,b.at,b.radius,b.color,range);
    }
    {
        // Patch 761: the four nearest within 26 blocks, each dimmed by its own distance (full to 12, none at 26), so
        // when the nearest ones change places the one that drops out was already faint (two at full strength out
        // to 36 blocks swapped visibly).
        Near best[4];
        for(const Particle &p:g.m_particles) {
            if(p.type!=ecology::Firefly || p.age<0 || p.size<.095f || p.color[3]<.5f)continue;
            const float d=plasma::Vector<3,float>(p.position-camera).squaredLength();
            if(d>26.f*26.f || d>=best[3].d)continue;
            Near c;c.d=d;c.at=p.position;c.radius=p.size>=.13f?4.5f:3.f;
            const float fade=1.f-smooth01((std::sqrt(d)-12.f)/14.f);
            c.color=plasma::Vector<3,float>(p.color[0],p.color[1],p.color[2])*(.30f*moteEnvelope(p)*fade);
            keep(best,4,c);
        }
        for(const auto &b:best)if(b.radius>0)pushLight(g,lights,b.at,b.radius,b.color,range);
    }
    // Patch 761 (the player: "When I walk towards light sources or away from them, rather than them fading in so it feels
    // more natural walking towards them, they just instantly pop-in making the lighting feel glitchy"): the floor's
    // lit landmarks were the eight nearest within 64 blocks, each at full strength from the frame it was chosen, so
    // a lamp came on at once as the traveler walked into its range or past a nearer one, and went out as suddenly.
    // Now each one's strength eases (in over about 0.8 s, out over about 1.1 s) and also thins with its distance
    // from 52 blocks to 78, so a lamp swells up out of the dark ahead and fades behind.
    struct Kept { plasma::Vector<3,Fixed> at; plasma::Vector<3,float> color; float radius=0.f, shown=0.f; bool seen=false; };
    static std::vector<Kept> kept;
    static int keptFloor=-99; static const Zone *keptZone=nullptr; static int keptClock=0;
    const float ms=float((std::min)(100,(std::max)(0,w.m_clock-keptClock)));
    keptClock=w.m_clock;
    if(!(mineAir && viewerZone && g.m_player) || viewerZone!=keptZone || mineFloor!=keptFloor) {
        kept.clear(); keptZone=mineAir?viewerZone:nullptr; keptFloor=mineFloor;
    }
    if(mineAir && viewerZone && g.m_player) {
        town_depths::CrossingLamp marks[12];
        const int count=town_depths::districtLights(*viewerZone,mineFloor,g.m_player->m_entityData.position,
                                                    marks,viewerZone->m_cavernLandscape?12:3);
        const int theme=viewerZone->m_depthPlan.themes[mineFloor];
        for(auto &k:kept)k.seen=false;
        const auto &feet=g.m_player->m_entityData.position;
        for(int i=0;i<count;++i) {
            const unsigned phase=wollay::landHash(f.seed,int(marks[i].position[0]),int(marks[i].position[1]));
            const auto color=marks[i].color*((viewerZone->m_cavernLandscape?.94f:.24f)*palette::depthBreath(theme,phase,w.m_clock));
            Kept *slot=nullptr;
            for(auto &k:kept)if(plasma::Vector<3,float>(k.at-marks[i].position).squaredLength()<.25f){slot=&k;break;}
            if(!slot){kept.push_back({});slot=&kept.back();slot->at=marks[i].position;slot->shown=0.f;}
            slot->color=color;slot->radius=marks[i].radius;slot->seen=true;
        }
        for(auto &k:kept) {
            const float away=std::sqrt(float(plasma::Vector<3,float>(k.at-feet).squaredLength()));
            const float want=k.seen?1.f-smooth01((away-52.f)/26.f):0.f;
            const float rate=want>k.shown?ms/800.f:ms/1100.f;
            k.shown=want>k.shown?(std::min)(want,k.shown+rate):(std::max)(want,k.shown-rate);
            if(k.shown>.003f)pushLight(g,lights,k.at,k.radius,k.color*k.shown,range);
        }
        kept.erase(std::remove_if(kept.begin(),kept.end(),[](const Kept &k){return !k.seen && k.shown<=.003f;}),kept.end());
    }
}

// --- Ambient motes -------------------------------------------------------
struct Ground { bool found=false; int z=0; bool water=false; };
static Ground groundAt(World &w,int x,int y,int feet,bool wantWater) {
    Ground g;
    for(int h=feet+5;h>=feet-7;--h) {
        const auto below=w.getBlock(x,y,h-1,nullptr);
        const auto here=w.getBlock(x,y,h,nullptr);
        if(here.blockType()!=BlockAir)continue;
        if(below.blockType()==BlockWater){if(wantWater){g.found=true;g.z=h;g.water=true;}return g;}
        if(below.isSolid()){if(!wantWater){g.found=true;g.z=h;}return g;}
    }
    return g;
}
static void emit(GameController &g,double x,double y,float z,plasma::Vector<3,float> velocity,
                 plasma::Vector<4,float> color,float size,int lifetime) {
    Particle mote;
    mote.type=ecology::Firefly;mote.age=0;
    mote.position=plasma::Vector<3,Fixed>(Fixed(x),Fixed(y),Fixed(z));mote.startPosition=mote.position;
    mote.velocity=velocity;mote.color=color;mote.size=size;mote.lifetime=lifetime;
    mote.collidesWithBlocks=false;mote.motionDisabled=0;mote.matrix.identity();
    g.m_particles.push_front(mote);
}
// Firefly Hollow's lights breed in fixed reed beds. A clutch blinks in three beats,
// followed by a pause. The next stretch of bank answers at its own phase.
static void hollowBanks(GameController &g,Zone &zone,int floor,int px,int py,int feet,int tick) {
    World &w=g.m_world;
    int made=0;
    for(int gy=py/14-2;gy<=py/14+2 && made<4;++gy)
        for(int gx=px/14-2;gx<=px/14+2 && made<4;++gx) {
            const unsigned nest=wollay::landHash(s_frame.seed+unsigned(floor)*109u,gx,gy);
            if(nest%5u>1u) continue;
            const unsigned beat=(unsigned(tick)+unsigned(gx*2+gy*3)+(nest>>24)%3u)%32u;
            if(beat!=0 && beat!=2 && beat!=4) continue;
            const int ax=gx*14+3+int((nest>>5)%8),ay=gy*14+3+int((nest>>11)%8);
            const int dx=px-ax,dy=py-ay,range=dx*dx+dy*dy;
            if(range>35*35 || ax<0 || ay<0 || !w.getField(ax,ay)) continue;
            const auto site=town_depths::environmentAt(zone,floor,ax,ay);
            if(site.look!=8 || !site.cover || !(site.habitat&2) || site.flow==2) continue;
            const int h=std::max(site.water,site.ground);
            if(h<feet-12 || h>feet+6 || site.roof-h<5) continue;
            Dice swarm{nest+unsigned(tick/32)*31u+beat};
            // A passing body lifts a few insects. The rest of the bank stays low.
            for(int i=0;i<2 && made<4;++i) {
                const double x=ax+.5+1.6*swarm.signedUnit(),y=ay+.5+1.6*swarm.signedUnit();
                const float z=h+1.55f+swarm.unit()*.85f;
                if(w.getBlock(int(x),int(y),int(z),nullptr).blockType()!=BlockAir) continue;
                const bool close=range<6*6;
                const float glow=std::clamp((35.f-std::sqrt(float(range)))/8.f,0.f,1.f);
                emit(g,x,y,z,{close?-.10f*dx:.08f*swarm.signedUnit(),close?-.10f*dy:.08f*swarm.signedUnit(),
                              close?.70f:.12f},{.97f,.84f+.10f*swarm.unit(),.38f,.84f*glow},
                     i?.084f:.099f,760+int(300*swarm.unit()));
                ++made;
            }
        }
}
// Patch 761 (the player: "This place is called firefly hollow, but I don't see any fireflies anywhere"): the hollow's own
// fireflies bred only in a few reed beds on wet banks, three short blinks every four and a half seconds, so most of
// the floor had none. Now its open ground everywhere has them: each tick (140 ms) up to three lights rise somewhere
// within 26 blocks (more of them near), mostly a block or two over the ground and a few higher, drift slowly for
// three to six seconds and go out (RegionLight moteEnvelope fades them, the draw pulses them), so some fifty are in
// the air round the traveler, each a small light of its own (addLights: the four nearest light the ground).
static void hollowSwarm(GameController &g,Zone &zone,int floor,int px,int py,int feet,Dice &dice) {
    World &w=g.m_world;
    if(town_depths::environmentAt(zone,floor,px,py).look!=8)return;
    for(int k=0;k<3;++k) {
        const float a=6.2831853f*dice.unit(),r=3.f+23.f*std::sqrt(dice.unit())*dice.unit();
        const int x=px+int(std::lround(std::cos(a)*r)),y=py+int(std::lround(std::sin(a)*r));
        const auto site=town_depths::environmentAt(zone,floor,x,y);
        if(site.look!=8 || site.flow==2)continue;
        const int h=std::max(site.water,site.ground);
        if(h<feet-10 || h>feet+8 || site.roof-h<4)continue;
        const float lift=dice.unit();
        const float z=float(h)+1.f+(std::min)(float(site.roof-h)-2.5f,.6f+3.4f*lift*lift*lift);
        const double fx=x+.5+.45*dice.signedUnit(),fy=y+.5+.45*dice.signedUnit();
        if(w.getBlock(int(std::floor(fx)),int(std::floor(fy)),int(std::floor(z)),nullptr).blockType()!=BlockAir)continue;
        const float warm=dice.unit();
        emit(g,fx,fy,z,{.22f*dice.signedUnit(),.22f*dice.signedUnit(),.07f*dice.signedUnit()},
             {.84f+.12f*warm,.93f-.06f*warm,.30f+.10f*warm,.86f},.072f+.03f*dice.unit(),3000+int(3000.f*dice.unit()));
    }
}
// Both forests shed material from the first actual overhang in a column. A stone
// roof, trunk, building or empty lane produces neither leaf litter nor a spore shower.
static void shedCanopy(GameController &g,Zone &zone,int floor,int x,int y,int feet,bool fungus,Dice &dice) {
    int h=0;
    if(!town_depths::canopyAbove(g.m_world,zone,floor,x,y,feet,fungus,h)) return;
    const auto source=g.m_world.getBlock(x,y,h,nullptr);
    const int count=fungus?3:1;
    for(int n=0;n<count;++n) {
        Particle p;
        p.type=ParticleLeaf;p.age=0;p.motionDisabled=0;p.collidesWithBlocks=true;
        p.position={Fixed(x)+Fixed(.5+.32*dice.signedUnit()),Fixed(y)+Fixed(.5+.32*dice.signedUnit()),Fixed(h)-Fixed(.16)};
        p.startPosition=p.position;
        p.velocity={.18f+.14f*dice.signedUnit(),.12f*dice.signedUnit(),fungus?-.34f:-.82f};
        p.spin={0,0,fungus?8.f:42.f};p.rotation={0,0,360.f*dice.unit()};p.matrix.identity();
        if(fungus) {p.size=.061f;p.color={.86f,.81f,.65f,.58f};p.lifetime=3300+int(dice.unit()*700.f);}
        else {
            p.size=.14f;p.matrix.scale(1.f,.64f,.21f);
            p.color={source.color[0]/255.f,source.color[1]/255.f,source.color[2]/255.f,1.f};
            p.lifetime=4200;
        }
        g.m_particles.push_front(p);
    }
}

static void caveDrip(GameController &g,int x,int y,int ceiling,int surface,bool wet) {
    const float start=ceiling-.16f,end=surface+1.02f,speed=9.f;
    if(start<=end)return;
    const int flight=int((start-end)/speed*1000.f);
    Particle p;p.type=ParticleLeaf;p.position={Fixed(x)+Fixed(.5),Fixed(y)+Fixed(.5),Fixed(start)};
    p.startPosition=p.position;p.size=.063f;p.color={.59f,.75f,.77f,.72f};
    p.velocity={0,0,-speed};p.matrix.identity();p.matrix.scale(.7f,.7f,1.7f);
    p.motionDisabled=0;p.collidesWithBlocks=true;p.age=0;p.lifetime=flight;
    g.m_particles.push_front(p);
    if(wet) {
        Particle ring;ring.type=ParticleFishingRipple;ring.position={p.position[0],p.position[1],Fixed(end)};
        ring.age=-flight;ring.lifetime=760;ring.size=.40f;ring.motionDisabled=1;
        g.m_particles.push_front(ring);
    }
}

// A spawn tick every 140 ms. Each tick draws a source in proportion to the
// rates below and places at most two motes; with lifetimes of 0.6-5 s this
// keeps roughly 10-25 alive in the richest places and none on an ordinary
// meadow (its fireflies stay the server's).
static void spawnMotes(GameController &g,float daylight,Zone *viewerZone,int mineFloor,bool cavernAir,bool underwater) {
    auto &f=s_frame;
    World &w=g.m_world;
    if(!w.m_livingGeography || !g.m_player || g.m_mapOpen || g.m_drawPlayerOnly)return;
    static int lastTick=0;
    const int tick=w.m_clock/140;
    if(tick==lastTick)return;
    lastTick=tick;
    const auto &body=g.m_player->m_entityData;
    const int px=int(body.position[0]),py=int(body.position[1]);
    const int feet=int(std::floor(float(body.position[2])-body.appearance.size[2]*.5f));
    const float n=1.f-daylight,glow=rim(daylight);
    const bool morning=w.m_time<12*World::MillisecondsPerHour;
    Dice dice{wollay::landHash(f.seed^0x6d6f7465u,tick,px/64*131+py/64)};
    if(underwater) {
        for(int i=0;i<2;++i) {
            const float x=px+14.f*dice.signedUnit(),y=py+14.f*dice.signedUnit();
            const float z=feet+8.f*dice.signedUnit();
            if(w.getBlock(int(x),int(y),int(std::floor(z)),nullptr).blockType()!=BlockWater)continue;
            emit(g,x,y,z,{.12f*dice.signedUnit(),.12f*dice.signedUnit(),.28f+.42f*dice.unit()},
                 {.48f,.81f,.77f,.52f},.045f+.055f*dice.unit(),1400+int(1050*dice.unit()));
        }
        return;
    }
    // The cave light: dust turning in the wedge of day between the old oak limbs.
    if(viewerZone && viewerZone->m_pumpAxisY>=0 && daylight>.15f && !underwater) {
        const auto site=wollay::caveSite(w,*viewerZone);
        if(site.valid && site.hasTree && std::abs(site.treeX-px)<48 && std::abs(site.treeY-py)<48 && dice.unit()<.55f)
            emit(g,site.treeX+1.5f+1.6f*dice.signedUnit(),site.treeY+2.5f+1.6f*dice.signedUnit(),
                 site.treeZ-3.f-8.f*dice.unit(),{.05f*dice.signedUnit(),.05f*dice.signedUnit(),-.12f},
                 {.96f,.93f,.80f,.35f*daylight},.05f,5000);
    }
    if(cavernAir) {
        // Sample the actual floor below this mote. A stream seeds spray, wet roots support
        // insects, a hot seam sheds cinders; the region's palette alone never emits a cloud.
        if(viewerZone && mineFloor>=0) {
            int x=px+int(14.f*dice.signedUnit()),y=py+int(14.f*dice.signedUnit());
            auto cell=town_depths::environmentAt(*viewerZone,mineFloor,x,y);
            if((cell.look==0 || cell.look==9) && cell.cover && dice.unit()<.55f)
                shedCanopy(g,*viewerZone,mineFloor,x,y,feet,cell.look==9,dice);
            if(cell.look==8) hollowBanks(g,*viewerZone,mineFloor,px,py,feet,tick);
            hollowSwarm(g,*viewerZone,mineFloor,px,py,feet,dice);
            if(cell.look>=0 && (cell.habitat&2) && !cell.flow){
                for(int k=0;k<3;++k){
                    const int xx=px+int(8.f*dice.signedUnit()),yy=py+int(8.f*dice.signedUnit());
                    const auto water=town_depths::environmentAt(*viewerZone,mineFloor,xx,yy);
                    if(water.flow){x=xx;y=yy;cell=water;break;}
                }
            }
            if(const auto *life=cave_life::of(cell.look)) {
                if(dice.unit()>(cell.flow?.59f:.26f) || !cell.cover)return;
                const bool wet=cell.water>cell.ground,rooted=(cell.habitat&4)!=0;
                const int h=wet?cell.water:cell.ground;
                if(h<feet-9 || h>feet+4 || cell.roof-h<4 || w.getBlock(x,y,h+1,nullptr).blockType()!=BlockAir)return;
                const float fx=x+.5f,fy=y+.5f,z=h+1.2f+.65f*dice.unit();
                const float dx=.15f*dice.signedUnit(),dy=.14f*dice.signedUnit();
                if(cell.flow){
                    const float speed=cell.flow==2?.9f:.65f;
                    const float vx=cell.currentX*speed,vy=cell.currentY*speed;
                    if(cell.flow==2)emit(g,fx,fy,cell.water+.85f,{vx,vy,-1.6f},{.66f,.78f,.79f,.43f},.068f,980);
                    else emit(g,fx,fy,cell.water+.99f,{vx,vy,.02f},{.65f,.75f,.72f,.34f},.052f,1450);
                    return;
                }
                switch(life->drift) {
                case cave_life::Fireflies:
                    if(cell.look!=8 && (rooted || (cell.habitat&2)))emit(g,fx,fy,z+.45f,{dx,dy,.10f*dice.signedUnit()},{.80f,.91f,.36f,.80f},.095f,3400);
                    break;
                case cave_life::Pollen:case cave_life::Spores:
                    if(!wet && (rooted || cell.cover==1))emit(g,fx,fy,z,{dx,dy,.20f},
                        life->drift==cave_life::Pollen?plasma::Vector<4,float>{.77f,.77f,.45f,.48f}:plasma::Vector<4,float>{.69f,.77f,.70f,.52f},.058f,2400);
                    break;
                case cave_life::Embers:
                    if(cell.cover==5)emit(g,fx,fy,z,{dx,dy,.57f},{.90f,.58f,.26f,.64f},.060f,1600);
                    break;
                case cave_life::BrineMist:
                    if(wet && dice.unit()<.18f)emit(g,fx,fy,z,{dx,dy,.10f},{.66f,.77f,.76f,.26f},.05f,1700);
                    break;
                case cave_life::Drips: {
                    if(!(cell.habitat&2))break;
                    // Release the drop directly below the lowest loaded overhang above this bank.
                    for(int at=h+4;at<=std::min(cell.roof,feet+24);++at)if(w.getBlock(x,y,at,nullptr).isSolid()){
                        if(w.getBlock(x,y,at-1,nullptr).blockType()==BlockAir)
                            caveDrip(g,x,y,at,h,wet && w.getBlock(x,y,h,nullptr).blockType()==BlockWater);
                        break;
                    }
                    break;
                }
                case cave_life::Frost:
                    if(cell.cover==6)emit(g,fx,fy,z+.7f,{dx,dy,-.19f},{.74f,.83f,.88f,.44f},.05f,2200);
                    break;
                case cave_life::Silk:
                    if((cell.habitat&8) && !wet)emit(g,fx,fy,z,{dx,dy,-.09f},{.80f,.77f,.69f,.38f},.052f,2500);
                    break;
                case cave_life::Grit:case cave_life::DryLeaves:
                    if(!wet && (cell.cover==4 || rooted) && dice.unit()<.4f)
                        emit(g,fx,fy,z,{dx,dy,-.12f},{.67f,.60f,.44f,.39f},.05f,1700);
                    break;
                }
                return;
            }
        }
        // 2.2.8 land wonders have their own air: spores, prism sparkle, mist, embers, gold dust,
        // snow, glowing insects over the pools, pollen and fireflies in the hanging gardens.
        static int marvel=-1,marvelTick=-100;
        if(tick-marvelTick>=7){marvel=town_depths::wonderHere(w,body.position);marvelTick=tick;}
        if(marvel>=0) {
            for(int q=0;q<2;++q) {
                const float x=px+.5f+16.f*dice.signedUnit(),y=py+.5f+16.f*dice.signedUnit();
                const auto ground=groundAt(w,int(std::floor(x)),int(std::floor(y)),feet+1,false);
                if(!ground.found)continue;
                const float z=ground.z+.3f+5.f*dice.unit();
                const float dx=.10f*dice.signedUnit(),dy=.10f*dice.signedUnit();
                switch(marvel) {
                case 0: emit(g,x,y,ground.z+.3f,{dx,dy,.18f},{.45f,1.f,.85f,.80f},.08f,4600);break;              // lantern spores
                // 2.2.9 (the player: "sparkles only on ores and the like"): no prism sparkle, gold dust or
                // snow out of the air; what moves has a source (spores off the caps, the falls' spray,
                // embers off the molten floor, insects over the pools and in the gardens).
                case 1: case 4: case 5: break;
                case 2: emit(g,x,y,z,{dx*2,dy*2,.05f},{.92f,.96f,1.f,.35f},.11f,2200);break;                     // spray and mist
                case 3: emit(g,x,y,ground.z+.2f,{dx*2,dy*2,1.1f},{1.f,.50f,.15f,1.f},.07f,1700);break;           // embers
                case 6: emit(g,x,y,ground.z+.8f+dice.unit(),{dx*3,dy*3,.04f*dice.signedUnit()},{.35f,1.f,.80f,1.f},.09f,3000);break; // glow insects
                case 7: emit(g,x,y,z,{dx*2,dy*2,.03f},{.85f,1.f,.40f,1.f},.08f,3200);break;                     // fireflies
                default: break;
                }
            }
            return;
        }
        // 2.2.9: no ambient motes in an ordinary cave (the crystal sparkle, brass dust, cistern
        // glints, root spores, embers and vault ink every habitat floated in its air). The ore glint
        // (mining-blocks) and the wonders above keep theirs; the glow of the rock stays.
        return;
    }
    if(!f.open)return;
    const auto &air=f.grade;
    const float dry=1.f-f.rain;
    float rates[palette::FamilyCount+3]={};
    auto share=[&](int k){return air.share[k]*palette::family(k).motes;};
    // 2.2.9 (the player: "the ground sparkles at night ... everything shouldn't sparkle"): the woodland
    // night motes floated over every wood all year, and the frost glints over all snow day and
    // night. The woodland's are now fireflies of warm, humid, rain-free summer nights only
    // (ecology::insects, the server meadow fireflies' rule), at a third of the old rate; frost
    // country keeps no ground glitter. Water glints, marsh wisps, fey nights and site auras stay.
    float warmNight=0.f;
    if(const Field *here=w.getField(px,py)) {
        const auto season=sky::at(w.m_generationSeed,w.m_day,w.m_time).season;
        warmNight=ecology::insects(false,f.rain>=.22f,true,season==sky::Season::Winter,n>.55f,
                                   here->temperature,here->humidity)?1.f:0.f;
    }
    rates[palette::Woodland]=share(palette::Woodland)*n*dry*warmNight*.33f;
    rates[palette::Frost]=0.f;
    rates[palette::Dunes]=share(palette::Dunes)*smooth01((glow-.2f)/.4f)*dry;
    rates[palette::Jungle]=share(palette::Jungle)*(daylight>.4f?daylight:.6f*n)*dry;
    rates[palette::Coast]=share(palette::Coast)*(glow+.6f*n)*dry;
    rates[palette::Savanna]=share(palette::Savanna)*smooth01((glow-.2f)/.4f)*dry;
    rates[palette::Marsh]=share(palette::Marsh)*smooth01((n-.4f)/.3f);
    rates[palette::Mushroom]=share(palette::Mushroom)*(n>.5f?1.f:.25f);
    rates[palette::Ash]=share(palette::Ash);
    rates[palette::BloomVale]=share(palette::BloomVale)*dry*glow*(morning?1.f:.33f);
    rates[palette::PineReach]=share(palette::PineReach)*dry*glow*(morning?.25f:1.f);
    const int feyIndex=palette::FamilyCount,siteIndex=feyIndex+1,shoreIndex=feyIndex+2;
    rates[feyIndex]=air.fey*.5f*smooth01((n-.4f)/.3f)*dry;
    rates[siteIndex]=f.aura.strength*(.5f+.5f*n)*1.2f;
    // A little shimmer on any water at golden hour or under a clear moon.
    rates[shoreIndex]=.12f*(glow+.4f*n)*dry;
    float total=0.f;
    for(float r:rates)total+=r;
    if(total<=0.f || dice.unit()>(std::min)(1.f,total*.55f))return;
    float pick=dice.unit()*total;
    int source=0;
    for(;source<int(sizeof(rates)/sizeof(rates[0]))-1;++source){if(pick<rates[source])break;pick-=rates[source];}
    // At dawn the pale blooms shed petals. The russet woods shed winged
    // seeds at sunset. Always release from a real canopy, never empty sky.
    if(source==palette::BloomVale || source==palette::PineReach) {
        const bool bloom=source==palette::BloomVale;
        for(int attempt=0;attempt<3;++attempt) {
            const int x=px+int(14.f*dice.signedUnit()),y=py+int(14.f*dice.signedUnit());
            if(!w.getField(x,y))continue;
            for(int z=feet+3;z<=feet+21;++z) {
                const auto block=w.getBlock(x,y,z,nullptr).blockType();
                if(block==BlockAir)continue;
                if(block==BlockLeaves && w.getBlock(x,y,z-1,nullptr).blockType()==BlockAir) {
                    const auto wind=ecology::prevailing(f.seed,x,y);
                    const auto tint=bloom?plasma::Vector<4,float>{.94f,.79f,.97f,.32f}:
                                          plasma::Vector<4,float>{.98f,.57f,.22f,.24f};
                    emit(g,x+.5,y+.5,z-.3f,{wind.x*.68f,wind.y*.68f,bloom?-.42f:-.82f},tint,.085f,3600);
                    return;
                }
                break;
            }
        }
        return;
    }
    // Wisps haunt a fixed spot in one 48-block cell of five, renewed each night.
    if(source==palette::Marsh) {
        const int night=w.m_day-(morning?1:0);
        for(int attempt=0;attempt<3;++attempt) {
            const int cx=px/48+int(dice.next()%3)-1,cy=py/48+int(dice.next()%3)-1;
            const unsigned haunt=wollay::landHash(f.seed^0x77697370u,cx,cy);
            if(haunt%5u!=0u)continue;
            const unsigned spot=wollay::landHash(haunt,night,3);
            const float x=cx*48+8+float(spot%32)+1.2f*dice.signedUnit(),y=cy*48+8+float((spot>>8)%32)+1.2f*dice.signedUnit();
            const auto ground=groundAt(w,int(std::floor(x)),int(std::floor(y)),feet,false);
            if(!ground.found)continue;
            if(w.cubeLight(int(x),int(y),ground.z+1,nullptr,0)<110)continue;
            emit(g,x,y,ground.z+.9f+1.4f*dice.unit(),{.14f*dice.signedUnit(),.14f*dice.signedUnit(),.03f*dice.signedUnit()},
                 {.55f,.95f,.85f,1.f},.15f,5200);
            return;
        }
        return;
    }
    const bool water=source==palette::Coast || source==shoreIndex;
    float x=px+.5f+16.f*dice.signedUnit(),y=py+.5f+16.f*dice.signedUnit();
    if(source==siteIndex && f.aura.kind!=IsleAura) {
        const float sx=f.aura.x-px,sy=f.aura.y-py;
        if(sx*sx+sy*sy<60.f*60.f){x=f.aura.x+10.f*dice.signedUnit();y=f.aura.y+10.f*dice.signedUnit();}
    }
    const auto ground=groundAt(w,int(std::floor(x)),int(std::floor(y)),feet,water);
    if(!ground.found)return;
    if(w.cubeLight(int(std::floor(x)),int(std::floor(y)),ground.z+1,nullptr,0)<110)return; // under a roof
    const float z=float(ground.z);
    const auto wind=ecology::prevailing(f.seed,int(x),int(y));
    const float jx=.10f*dice.signedUnit(),jy=.10f*dice.signedUnit();
    switch(source) {
    // A firefly at the wood's edge: drifts slowly at knee to head height, warm yellow-green.
    case palette::Woodland: emit(g,x,y,z+.8f+1.4f*dice.unit(),{jx*1.6f,jy*1.6f,.03f*dice.signedUnit()},
                                 {.84f,1.f,.42f,.85f},.075f,3400);break;
    case palette::Frost: emit(g,x,y,z+.15f+1.2f*dice.unit(),{0,0,0},{.86f,.93f,1.f,.55f+.45f*n},.07f,900);break;
    case palette::Dunes:
        emit(g,x,y,z+.3f+1.5f*dice.unit(),{wind.x*.7f+jx,wind.y*.7f+jy,.05f},{1.f,.80f,.52f,.30f},.06f,3200);break;
    case palette::Jungle:
        if(daylight>.4f)emit(g,x,y,z+.5f+2.2f*dice.unit(),{jx+.12f,jy+.08f,.06f},{.98f,.92f,.45f,.30f},.06f,3800);
        else emit(g,x,y,z+.4f+1.6f*dice.unit(),{jx,jy,.05f},{.45f,1.f,.80f,.85f},.08f,2600);
        break;
    case palette::Savanna:
        emit(g,x,y,z+.4f+1.6f*dice.unit(),{wind.x*.6f+jx,wind.y*.6f+jy,.12f},{1.f,.93f,.75f,.35f},.07f,4200);break;
    case palette::Mushroom:
        if(n>.5f)emit(g,x,y,z+.2f,{jx,jy,.25f},(dice.next()&1)?plasma::Vector<4,float>(.78f,.55f,1.f,.95f):
                      plasma::Vector<4,float>(.45f,.95f,.95f,.95f),.07f,4200);
        else emit(g,x,y,z+.3f,{jx,jy,.18f},{.90f,.85f,1.f,.35f},.05f,3600);
        break;
    case palette::Ash:
        emit(g,x,y,z+3.f+3.f*dice.unit(),{wind.x*.4f+jx,wind.y*.4f+jy,-.25f},{.62f,.58f,.66f,0.f},.07f,4000);break;
    case palette::FamilyCount: // the fey night
        emit(g,x,y,z+.8f+2.f*dice.unit(),{jx,jy,.06f},(dice.next()&1)?plasma::Vector<4,float>(.52f,.96f,1.f,1.f):
             plasma::Vector<4,float>(.80f,.62f,1.f,1.f),.09f,4600);
        break;
    case palette::FamilyCount+1: { // an ancient or magical site
        const auto &c=f.aura.color;
        const float swirl=dice.unit()*6.2831853f;
        emit(g,x,y,z+.5f+2.5f*dice.unit(),{.12f*std::cos(swirl),.12f*std::sin(swirl),.18f},
             {c[0],c[1],c[2],.5f+.5f*n},f.aura.kind==IsleAura?.08f:.10f,4600);
        break;}
    default: { // sun or moon glints on open water
        if(!ground.water)return;
        const bool moon=daylight<.4f;
        emit(g,x,y,z+.04f,{0,0,0},moon?plasma::Vector<4,float>(.75f,.85f,1.f,.85f):
             plasma::Vector<4,float>(1.f,.93f,.76f,.70f),.09f,600);
        break;}
    }
}
} // namespace region_light
