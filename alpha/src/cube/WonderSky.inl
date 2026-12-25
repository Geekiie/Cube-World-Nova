// Included by GameControllerRender.cpp after FloorSky.inl. Client only.
// 2.2.39 weather magic and sky wonders as the traveler sees and hears them.
// Everything here is read from the seed and the world clock (WollaySky.h,
// WonderNights.h), so host and guests see the same sky without a packet; the
// host keeps the creatures, the crater blocks and the keepsakes.
//  - grade(): a charged storm bruises the sky violet; a fog night closes a
//    cold grey fog over the low country, thinner on high ground.
//  - fogHaze(): how far a fog night lets the eye reach (scales the haze).
//  - spawn(): a great fall's fire across the sky, its blast (thunder from
//    the distant thunder roll, later with distance) and the glow over its crater
//    until the shower ends; under an aurora the light-built stones' sparkle
//    and the faint path of motes toward them; on a Veil night the spirit
//    lanterns from a vanished hamlet down to the mist bridge; on a fog night
//    slow banks drifting past the traveler.
//  - drawCurtains(): an aurora's curtains over the northern sky (before,
//    the aurora was only a green cast to the sky).
//  - drawPhantoms(): the aurora's ring of stones and the Veil's hamlet, built
//    of light: unlit voxels that grow in with the wonder and shimmer. They
//    have no blocks and no collision.
//  - hidden(): a fog stalker in its vanish window is not drawn.
namespace wonder_sky {
using V3=plasma::Vector<3,float>;
struct State { float fog=0.f; };
static State &state() { static State s; return s; }

// The fog lies in the low country: full up to 48 blocks, thinning to about a
// third of its weight by 140.
static float lowFog(float z) { return 1.f-.62f*std::clamp((z-48.f)/92.f,0.f,1.f); }

static int topAt(World &w,int x,int y) {
    if(x<0 || y<0)return -3000;
    Zone *zone=w.zone(x/BlocksPerZone,y/BlocksPerZone);
    if(!zone)return -3000;
    const auto &f=zone->m_fields[(y%256)*256+(x%256)];
    for(int i=f.m_size-1;i>=0;--i)if(f.m_blocks[i].isSolid())return f.m_baseZ+i;
    return -3000;
}

static void grade(GameController &g,const sky::Sky &s,float daylight,bool underwater,
                  plasma::Vector<4,float> &sky0,plasma::Vector<4,float> &sky1,plasma::Vector<4,float> &sky2,
                  plasma::Vector<4,float> &front,plasma::Vector<4,float> &fog) {
    World &w=g.m_world;
    State &st=state();
    st.fog=0.f;
    if(!w.m_hasMarketWard || !w.m_livingGeography || underwater)return;
    const unsigned seed=unsigned(w.m_generationSeed);
    if(s.weather==sky::Weather::Thunder && s.intensity>0.f && sky::charged(seed,s.day)) {
        // A bruised violet under the storm's grey: enough to read as wrong, not a colour wash.
        const float t=.24f*s.intensity;
        const float violet[3]={.30f,.22f,.44f};
        for(int k=0;k<3;++k) {
            sky0[k]+=(violet[k]-sky0[k])*t;
            sky1[k]+=(violet[k]-sky1[k])*t*.8f;
            sky2[k]+=(violet[k]*1.25f-sky2[k])*t*.5f;
            fog[k]+=(violet[k]-fog[k])*t*.7f;
            front[k]+=(violet[k]*1.6f-front[k])*t*.25f;
        }
    }
    const float strength=wonders::fogStrength(seed,w.m_day,w.m_time);
    if(strength<=0.f)return;
    const float local=strength*lowFog(float(g.m_cameraPosition[2]));
    st.fog=local;
    // Cold grey, a little lighter at the edges of the day, and never more than a
    // shade brighter than the sky it covers (a fog that glows at night is wrong).
    const float lift=.38f*std::clamp(daylight,0.f,1.f);
    const float tone[3]={.07f+lift,.08f+lift,.10f+lift};
    auto toward=[&](plasma::Vector<4,float> &c,float amount) {
        for(int k=0;k<3;++k) {
            const float target=(std::min)(tone[k],c[k]+.07f);
            c[k]+=(target-c[k])*amount*local;
        }
    };
    toward(fog,.88f);
    toward(sky0,.72f);
    toward(sky1,.56f);
    toward(sky2,.36f);
}
static float fogHaze(bool closed) { return closed?1.f:1.f-.82f*state().fog; }

static bool hidden(GameController &g,const Creature &c) {
    const int tag=c.m_entityData.questZone[2];
    return wonders::stalker(tag) && wonders::fadeWindow(c.m_id,g.m_world.m_time);
}

// Whether a phantom site can stand (WonderNights.inl's phantomGround), kept
// once its zone is here; unknown (and not kept) while it is not.
static bool phantomHere(World &w,wonders::Phantom &p,int reach) {
    struct Known { int z=0; bool ok=false; };
    static std::map<long long,Known> known;
    static int seenSeed=0;
    if(seenSeed!=w.m_generationSeed){known.clear();seenSeed=w.m_generationSeed;} // another world joined
    const long long key=(static_cast<long long>(p.x)<<32)^unsigned(p.y)^(static_cast<long long>(reach)<<58);
    auto it=known.find(key);
    if(it!=known.end()){p.z=it->second.z;return it->second.ok;}
    if(!w.zone(p.x/BlocksPerZone,p.y/BlocksPerZone))return false;
    if(known.size()>256)known.clear();
    Known k;k.ok=wonders::phantomGround(w,p,reach);k.z=p.z;known[key]=k;
    return k.ok;
}

struct Rumble { unsigned long long at=0; float volume=0,pitch=1,pan=0; };

struct FallSky {
    Rumble rumbles[4];
    int pending=0,night=-1000;
    std::map<long long,sky::FallWitness> witnesses;
    std::map<long long,bool> suitable;
};
static FallSky &falls(){static FallSky memory;return memory;}
void resetFalls(){falls()=FallSky();}
static void spawn(GameController &g,bool cavernAir,bool underwater) {
    World &w=g.m_world;
    auto &memory=falls();auto &rumbles=memory.rumbles;int &pending=memory.pending;
    const unsigned long long now=GetTickCount64();
    const float gain=g.m_options.soundVolume*.01f;
    for(int i=0;i<pending;) {
        if(rumbles[i].at>now){++i;continue;}
        const Rumble r=rumbles[i];
        rumbles[i]=rumbles[--pending];
        const int roll=gain>0.f?spellsound::load(*g.m_audio, spellsound::StormRoll):0;
        if(roll)g.m_audio->play(roll,gain*r.volume,r.pan,r.pitch,false);
    }
    if(!w.m_livingGeography || !w.m_hasMarketWard || !g.m_player || g.m_mapOpen || g.m_drawPlayerOnly)return;
    static int lastTick=0;
    const int tick=w.m_clock/250;
    if(tick==lastTick)return;
    lastTick=tick;
    const unsigned seed=unsigned(w.m_generationSeed);
    const auto s=sky::at(seed,w.m_day,w.m_time);
    const auto &body=g.m_player->m_entityData;
    const float px=float(body.position[0]),py=float(body.position[1]),pz=float(body.position[2]);
    const bool open=!cavernAir && !underwater;
    region_light::Dice dice{wollay::landHash(seed^0x776f6e64u,tick,int(px)/64*131+int(py)/64)};

    // The great falls.
    if(s.weather==sky::Weather::Meteor) {
        const int night=sky::showerDay(s);
        if(memory.night!=night){memory.witnesses.clear();memory.suitable.clear();memory.night=night;}
        const int cx=wollay::floorLand(int(px),sky::GreatFallCell),cy=wollay::floorLand(int(py),sky::GreatFallCell);
        for(int ax=cx-1;ax<=cx+1;++ax)for(int ay=cy-1;ay<=cy+1;++ay) {
            sky::GreatFall f;
            if(!sky::greatFall(seed,night,ax,ay,f))continue;
            const float fx=float(f.x)+1.f,fy=float(f.y)+1.f;
            const float distance=std::hypot(fx-px,fy-py);
            if(distance>1500.f)continue;
            const long long key=(static_cast<long long>(f.x)<<32)|unsigned(f.y);
            const int left=sky::untilImpact(s,w.m_time,f.minute);
            if(left>120000)continue;
            Zone *zone=w.zone(f.x/BlocksPerZone,f.y/BlocksPerZone);
            if(left>0 && open && zone && !memory.suitable.count(key)) {
                int z=0;
                memory.suitable.emplace(key,sky::craterGround(w,*zone,f.x,f.y,z));
            }
            auto landingHeight=[&]() {
                const int ground=topAt(w,f.x,f.y);
                return (ground<=-3000?float(w.terrainHeight(f.x,f.y,nullptr)):float(ground))+1.f;
            };
            const float heading=float((f.hash>>3)%360u)*.0174533f;
            const float dx=std::cos(heading),dy=std::sin(heading);
            if(left>0 && left<=120000) {
                // The last twelve real seconds: a burning stone low across the sky.
                if(!open)continue;
                memory.witnesses[key].see(now);
                const float t=float(left)/120000.f;
                const float hx=fx+dx*420.f*t,hy=fy+dy*420.f*t,hz=landingHeight()+260.f*t;
                const float span=distance>300.f?1.6f:1.f;
                for(int i=0;i<6;++i) {
                    const plasma::Vector<4,float> hue=i==0?plasma::Vector<4,float>(1.f,.95f,.80f,1.f):
                        plasma::Vector<4,float>(1.f,.62f-.05f*i,.25f,.90f-.12f*i);
                    region_light::emit(g,hx+dx*3.4f*i,hy+dy*3.4f*i,hz+2.1f*i,{0,0,0},hue,(2.6f-.3f*i)*span,900);
                }
            } else if(left<=0) {
                auto witness=memory.witnesses.find(key);
                const bool witnessed=witness!=memory.witnesses.end() && witness->second.impact(left,now);
                if(witness!=memory.witnesses.end())memory.witnesses.erase(witness);
                int rim=0;
                const bool glowing=open && zone && (witnessed || (tick&3)==0) && sky::craterGlow(w,*zone,f.x,f.y,rim);
                if(!witnessed) {
                    if(glowing) {
                        const float span=distance>200.f?2.f:1.f;
                        region_light::emit(g,fx+dice.signedUnit()*2.f,fy+dice.signedUnit()*2.f,float(rim)+1.f+dice.unit(),
                                           {0,0,1.2f},{1.f,.55f,.22f,.80f},1.1f*span,1600);
                        if((tick&31)==0)
                            region_light::emit(g,fx,fy,float(rim)+2.f,{dice.signedUnit()*.3f,dice.signedUnit()*.3f,1.6f},
                                               {.34f,.32f,.32f,.22f},2.2f*span,3200);
                    }
                    continue;
                }
                const float closeness=1.f-(std::min)(1.f,distance/1500.f);
                if(open && (glowing || (memory.suitable.count(key) && memory.suitable.at(key)))) {
                    const float gz=glowing?float(rim)+1.f:landingHeight();
                    for(int i=0;i<24;++i)
                        region_light::emit(g,fx+dice.signedUnit(),fy+dice.signedUnit(),gz+.5f,
                            {dice.signedUnit()*7.f,dice.signedUnit()*7.f,4.f+dice.unit()*7.f},{1.f,.58f,.22f,.95f},.5f,1200);
                }
                if(pending<4) {
                    const float pan=.6f*fieldsound::bearing(fx-float(g.m_cameraPosition[0]),fy-float(g.m_cameraPosition[1]),
                                                            g.m_cameraRotation[2]);
                    rumbles[pending++]={now+300+(unsigned long long)(distance*4.5f),.25f+.75f*closeness*closeness,
                                        .50f+.12f*closeness,pan};
                }
                if(distance<70.f)g.m_screenShake=(std::max)(g.m_screenShake,.8f*(1.f-distance/70.f));
            }
        }
    }

    // Under an aurora: the stones' sparkle and the path toward them.
    if(s.weather==sky::Weather::Aurora && s.intensity>=.3f && open) {
        const int cx=wollay::floorLand(int(px),wonders::AuroraRuinCell),cy=wollay::floorLand(int(py),wonders::AuroraRuinCell);
        for(int ax=cx-1;ax<=cx+1;++ax)for(int ay=cy-1;ay<=cy+1;++ay) {
            wonders::Phantom r;
            if(!wonders::auroraRuin(seed,ax,ay,r))continue;
            const float distance=std::hypot(float(r.x)-px,float(r.y)-py);
            if(distance>420.f || !phantomHere(w,r,9))continue;
            if(distance<260.f && (tick&1)==0) {
                const float a=dice.unit()*6.2831853f;
                region_light::emit(g,float(r.x)+.5f+std::cos(a)*6.f,float(r.y)+.5f+std::sin(a)*6.f,float(r.z)+1.5f+dice.unit()*5.f,
                                   {0,0,.35f},{.45f,1.f,.72f,.75f},.22f,1400);
            }
            // The path: faint motes on the ground every ten blocks, out along one bearing.
            const float bearing=float((r.hash>>12)%360u)*.0174533f;
            for(int i=0;i<17;++i) {
                const float qx=float(r.x)+.5f+std::cos(bearing)*(14.f+10.f*i),qy=float(r.y)+.5f+std::sin(bearing)*(14.f+10.f*i);
                if(std::abs(qx-px)>64.f || std::abs(qy-py)>64.f || (tick+i)%6!=0)continue;
                const int top=topAt(w,int(qx),int(qy));
                if(top<=-3000)continue;
                region_light::emit(g,qx,qy,float(top)+1.6f,{0,0,.12f},{.40f,.95f,.65f,.55f},.42f,1500);
            }
        }
    }

    // On a Veil night: lanterns from the vanished hamlet down to the mist bridge.
    const auto sign=omen::window(seed,w.m_day,w.m_time);
    if(sign.kind==omen::Veil && sign.strength>=.3f && open) {
        const int cx=wollay::floorLand(int(px),wonders::VeilHamletCell),cy=wollay::floorLand(int(py),wonders::VeilHamletCell);
        for(int ax=cx-1;ax<=cx+1;++ax)for(int ay=cy-1;ay<=cy+1;++ay) {
            wonders::Phantom h;
            if(!wonders::veilHamlet(seed,ax,ay,h))continue;
            const float distance=std::hypot(float(h.x)-px,float(h.y)-py);
            if(distance>900.f || !phantomHere(w,h,8))continue;
            int bx=0,by=0;
            if(!wonders::omenSiteNear(seed,omen::Veil,h.x,h.y,bx,by))continue;
            const float lx=float(bx-h.x),ly=float(by-h.y),length=std::sqrt(lx*lx+ly*ly);
            if(length<20.f || length>900.f)continue;
            const int steps=int(length/14.f);
            for(int i=1;i<steps;++i) {
                const float qx=float(h.x)+.5f+lx*float(i)/float(steps),qy=float(h.y)+.5f+ly*float(i)/float(steps);
                if(std::abs(qx-px)>60.f || std::abs(qy-py)>60.f || (tick+i)%4!=0)continue;
                const int top=topAt(w,int(qx),int(qy));
                if(top<=-3000)continue;
                const float bob=.25f*std::sin(float(tick)*.21f+float(i));
                region_light::emit(g,qx,qy,float(top)+2.2f+bob,{0,0,0},{.50f,.88f,.95f,.90f},.45f,1100);
            }
        }
    }

    // On a fog night: slow banks drifting past.
    if(state().fog>.3f && open && (tick&1)==0) {
        const unsigned wind=wollay::landHash(seed^0x6d697374u,w.m_day,21);
        const float drift=float(wind%360u)*.0174533f;
        const float a=dice.unit()*6.2831853f,reach=6.f+dice.unit()*16.f;
        const float qx=px+std::cos(a)*reach,qy=py+std::sin(a)*reach;
        const int top=topAt(w,int(qx),int(qy));
        if(top>-3000 && std::abs(float(top)-pz)<12.f)
            region_light::emit(g,qx,qy,float(top)+1.f+dice.unit()*1.5f,{std::cos(drift)*.6f,std::sin(drift)*.6f,0.f},
                               {.55f,.58f,.62f,.08f+.06f*state().fog},3.2f,4000);
    }
}

// An aurora's curtains, folding slowly over the northern sky (+y), in the
// floor skies' manner (FloorSky.inl) but over the open world.
static void drawCurtains(GameController &g,IDirect3DDevice9 *device,const plasma::Matrix<float> &skyView,
                         const sky::Sky &s,float daylight,float cloudBank) {
    if(s.weather!=sky::Weather::Aurora || s.intensity<=0.f || !g.m_world.m_livingGeography)return;
    const float dark=std::clamp((.55f-daylight)/.45f,0.f,1.f);
    const float strength=s.intensity*dark*(1.f-(std::min)(1.f,cloudBank*1.2f));
    if(strength<.01f)return;
    const float clock=float(g.m_world.m_clock%3600000)/1000.f;
    auto dome=[&](float azimuth,float elevation) {
        const float a=azimuth*.0174533f,e=elevation*.0174533f;
        return skyView*(V3(std::sin(a)*std::cos(e),std::cos(a)*std::cos(e),std::sin(e))*300.f);
    };
    static floor_sky::Batch glow;
    device->SetTexture(0,nullptr);
    device->SetFVF(D3DFVF_XYZ|D3DFVF_DIFFUSE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
    device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
    const V3 foot(.28f,.95f,.60f),crown(.55f,.40f,.90f);
    static const float centres[3]={-38.f,6.f,44.f},spans[3]={70.f,110.f,80.f},feet[3]={14.f,19.f,24.f},talls[3]={20.f,26.f,16.f};
    for(int curtain=0;curtain<3;++curtain) {
        constexpr int Segments=36;
        for(int i=0;i<Segments;++i) {
            const float t0=float(i)/Segments,t1=float(i+1)/Segments;
            auto edgeAt=[&](float t,float &base,float &top,float &a) {
                const float wave=std::sin(t*9.f+clock*.21f+curtain*2.f)*3.5f+std::sin(t*23.f-clock*.37f)*1.2f;
                base=feet[curtain]+wave;
                top=base+talls[curtain]*(.75f+.25f*std::sin(t*13.f+clock*.29f+curtain));
                a=strength*.38f*std::sin(t*3.1415927f)*(.78f+.22f*std::sin(t*31.f+clock*1.3f));
            };
            float b0,h0,a0,b1,h1,a1;
            edgeAt(t0,b0,h0,a0);
            edgeAt(t1,b1,h1,a1);
            const float z0=centres[curtain]-spans[curtain]*.5f+spans[curtain]*t0,z1=centres[curtain]-spans[curtain]*.5f+spans[curtain]*t1;
            glow.quad(dome(z0,b0),dome(z1,b1),dome(z1,h1),dome(z0,h0),
                      floor_sky::argb(a0,foot[0],foot[1],foot[2]),floor_sky::argb(a1,foot[0],foot[1],foot[2]),
                      floor_sky::argb(0.f,crown[0],crown[1],crown[2]),floor_sky::argb(0.f,crown[0],crown[1],crown[2]));
            glow.quad(dome(z0,b0-1.2f),dome(z1,b1-1.2f),dome(z1,b1),dome(z0,b0),
                      floor_sky::argb(0.f,foot[0],foot[1],foot[2]),floor_sky::argb(0.f,foot[0],foot[1],foot[2]),
                      floor_sky::argb(a1*.9f,foot[0],foot[1],foot[2]),floor_sky::argb(a0*.9f,foot[0],foot[1],foot[2]));
        }
    }
    glow.draw(device);
    device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
}

// The light-built places. Each piece is a block offset (u, v, h) from the
// site, turned by the site's quarter turn; standing stones sit on their own
// ground, the rest on the site's.
struct Piece { int u,v,h; float scale; bool warm,own; };
static void ruinPieces(const wonders::Phantom &p,std::vector<Piece> &out) {
    static const int ring[8][2]={{6,0},{4,4},{0,6},{-4,4},{-6,0},{-4,-4},{0,-6},{4,-4}};
    static const int along[8][2]={{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1},{1,0},{1,1}};
    int height[8];
    for(int i=0;i<8;++i) {
        const unsigned k=wollay::landHash(p.hash,i,0x73746f6e);
        height[i]=k%5u==0?1+int((k>>4)&1u):3+int((k>>6)%4u);
        for(int h=0;h<height[i];++h) {
            out.push_back({ring[i][0],ring[i][1],h,.92f,false,true});
            if(h<height[i]-1 || height[i]>2)out.push_back({ring[i][0]+along[i][0],ring[i][1]+along[i][1],h,.92f,false,true});
        }
    }
    // Lintels over three pairs of tall stones.
    for(int i:{0,2,5}) {
        const int j=(i+1)&7;
        if(height[i]<4 || height[j]<4)continue;
        const int top=(std::min)(height[i],height[j]);
        for(int s=0;s<=4;++s) {
            const int u=ring[i][0]+(ring[j][0]-ring[i][0])*s/4,v=ring[i][1]+(ring[j][1]-ring[i][1])*s/4;
            out.push_back({u,v,top,.86f,false,false});
        }
    }
    // The altar, and the glyph that marks where the prism waits.
    for(int u=-1;u<=1;++u)for(int v=-1;v<=1;++v)out.push_back({u,v,0,.9f,false,false});
    out.push_back({0,0,1,.45f,true,false});
}
static void hamletPieces(std::vector<Piece> &out) {
    // A cottage with a door and two lit windows on its front, a gable roof and
    // a chimney; a lamppost; a well with its beam; a line of fence posts.
    for(int u=-3;u<=3;++u)for(int v=-2;v<=2;++v) {
        const bool wall=std::abs(u)==3 || std::abs(v)==2;
        for(int h=0;h<3 && wall;++h) {
            if(v==-2 && u==0 && h<2)continue;                      // the door
            if(v==-2 && std::abs(u)==2 && h==1){out.push_back({u,v,h,.62f,true,false});continue;} // windows
            out.push_back({u,v,h,.9f,false,false});
        }
        out.push_back({u,v,3+(2-std::abs(v)),.9f,false,false});    // the roof
    }
    out.push_back({2,1,6,.8f,false,false});out.push_back({2,1,7,.8f,false,false});
    for(int h=0;h<4;++h)out.push_back({6,-4,h,.45f,false,false});
    out.push_back({6,-4,4,.6f,true,false});
    for(int u=-7;u<=-5;++u)for(int v=-6;v<=-4;++v)if(u!=-6 || v!=-5)out.push_back({u,v,0,.9f,false,false});
    for(int h=1;h<=2;++h){out.push_back({-7,-5,h,.4f,false,false});out.push_back({-5,-5,h,.4f,false,false});}
    for(int u=-7;u<=-5;++u)out.push_back({u,-5,3,.4f,false,false});
    for(int u=-5;u<=7;u+=3)out.push_back({u,-8,0,.45f,false,false});
}
static void drawPhantoms(GameController &g,const plasma::Matrix<float> &view,float worldSight) {
    World &w=g.m_world;
    if(!w.m_livingGeography || !w.m_hasMarketWard || !g.m_cubeSprite || !g.m_player || g.m_mapOpen)return;
    const unsigned seed=unsigned(w.m_generationSeed);
    const auto s=sky::at(seed,w.m_day,w.m_time);
    const float aurora=s.weather==sky::Weather::Aurora?s.intensity:0.f;
    const auto sign=omen::window(seed,w.m_day,w.m_time);
    const float veil=sign.kind==omen::Veil?sign.strength:0.f;
    if(aurora<.25f && veil<.25f)return;
    const auto &eye=g.m_player->m_entityData.position;
    const float ex=float(eye[0]),ey=float(eye[1]);
    const float reach=(std::min)(worldSight,320.f);
    const float clock=float(w.m_clock%3600000)/1000.f;
    struct Site { wonders::Phantom p; bool ruin; float strength; };
    Site sites[18];
    int count=0;
    if(aurora>=.25f) {
        const int cx=wollay::floorLand(int(ex),wonders::AuroraRuinCell),cy=wollay::floorLand(int(ey),wonders::AuroraRuinCell);
        for(int ax=cx-1;ax<=cx+1;++ax)for(int ay=cy-1;ay<=cy+1;++ay) {
            wonders::Phantom p;
            if(wonders::auroraRuin(seed,ax,ay,p) && std::hypot(float(p.x)-ex,float(p.y)-ey)<reach && phantomHere(w,p,9))
                sites[count++]={p,true,aurora};
        }
    }
    if(veil>=.25f) {
        const int cx=wollay::floorLand(int(ex),wonders::VeilHamletCell),cy=wollay::floorLand(int(ey),wonders::VeilHamletCell);
        for(int ax=cx-1;ax<=cx+1;++ax)for(int ay=cy-1;ay<=cy+1;++ay) {
            wonders::Phantom p;
            if(wonders::veilHamlet(seed,ax,ay,p) && std::hypot(float(p.x)-ex,float(p.y)-ey)<reach && phantomHere(w,p,8))
                sites[count++]={p,false,veil};
        }
    }
    if(!count)return;
    g.m_shader->setFogScale(worldSight);
    g.m_shader->setMaterialColor(plasma::Vector<4,float>(1.f,1.f,1.f,0.f));
    std::vector<Piece> pieces;
    for(int n=0;n<count;++n) {
        const auto &site=sites[n];
        pieces.clear();
        if(site.ruin)ruinPieces(site.p,pieces);else hamletPieces(pieces);
        // They grow in as the wonder gathers and shrink away as it fades.
        const float grow=std::clamp((site.strength-.25f)/.35f,0.f,1.f);
        const float fade=grow*grow*(3.f-2.f*grow);
        const int turn=site.p.turn&3;
        for(size_t i=0;i<pieces.size();++i) {
            const auto &piece=pieces[i];
            int u=piece.u,v=piece.v;
            for(int q=0;q<turn;++q){const int t=u;u=-v;v=t;}
            const int x=site.p.x+u,y=site.p.y+v;
            int base=site.p.z;
            if(piece.own) {
                const int top=topAt(w,x,y);
                if(top>-3000 && std::abs(top-site.p.z)<=4)base=top;
            }
            const float phase=float(wollay::landHash(site.p.hash,int(i),0x67686f)%628u)*.01f;
            // A Veil hamlet is not all there at once: a few pieces thin out and come back.
            if(!site.ruin && !piece.warm && std::sin(clock*.9f+phase*1.3f)>.94f)continue;
            const float shimmer=.75f+.25f*std::sin(clock*1.7f+phase);
            plasma::Vector<4,float> tone=piece.warm?plasma::Vector<4,float>(.92f,.78f,.50f,1.f):
                site.ruin?plasma::Vector<4,float>(.28f,.82f,.58f,1.f):plasma::Vector<4,float>(.46f,.76f,.84f,1.f);
            const float light=(.55f+.35f*shimmer)*fade;
            g.m_shader->setDarknessColor(plasma::Vector<4,float>(tone[0]*light,tone[1]*light,tone[2]*light,1.f));
            const float size=piece.scale*(.35f+.65f*fade);
            plasma::Matrix<float> m;
            m.identity();
            // Relative to the draw origin in fixed point first: a float world coordinate (~8.4M) has no fraction.
            m.translate(float(Fixed(x)+g.m_drawOriginX)+.5f,float(Fixed(y)+g.m_drawOriginY)+.5f,float(base+1+piece.h)+(1.f-size)*.5f);
            m.scale(size,size,size);
            m.translate(-.5f,-.5f,0.f);
            g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
            g.m_cubeSprite->draw();
        }
    }
    g.m_shader->setDarknessColor(plasma::Vector<4,float>(0.f,0.f,0.f,1.f));
    g.m_shader->setMaterialColor(plasma::Vector<4,float>(1.f,1.f,1.f,1.f));
}
} // namespace wonder_sky
