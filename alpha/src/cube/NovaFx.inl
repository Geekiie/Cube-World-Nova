// Nova's particle effects (2.2.16, the player: "add another graphics setting for particle effects, and add
// a shit ton of new particle effects and things ... low just goes back to how the game was
// originally"), and the campfire's crackle ("make a faint gentle campfire sound to campfires").
//
// Included by GameControllerRender.cpp inside namespace cube, after FrameLight. Client only: no
// packet, no save, no rand() (its own xorshift), so the host's and Alpha's rand() order is kept.
// Options::particles scales every rate: 0 Original (nothing here spawns), 1 Low (x.35), 2 Medium
// (x.65), 3 High (x1). Each effect has a reason in the place it shows:
//   - fires (campfires, fire lamps): rising embers, smoke and a faint heat haze over a campfire;
//   - steps: a puff of the ground's own colour under a running foot on dry ground;
//   - wading and swimming: droplets thrown from the water's surface;
//   - hits: a spray of hot sparks where a blow lands (a creature's health drops);
//   - magic: glowing motes trailing a spell in its element's colour;
//   - rain: drops ringing and splashing on open ground around the traveler;
//   - the land's air by day: dust in the desert, pollen in the jungle, seed fluff over meadows,
//     glittering ice in the cold, slow dust in caverns;
//   - leaves loosed from the canopy overhead;
//   - heat haze and embers over lava;
//   - breath in the cold.
// Sparks, embers, magic and ice glitter are drawn self-lit (material alpha > 1 saturates the lighting
// at its cap), so the bloom picks them up at night. NOVA_SCOPE(NovaFx) times the spawning;
// NOVA_DISABLE=nova_fx turns it off. The crackle plays at any particle level.
#include "cube/NovaFxIds.h"   // (<unordered_map> comes from GameControllerRender.cpp, outside the namespace)

namespace fx {
namespace {
struct Rng {
    unsigned s=0x9e3779b9u;
    unsigned next() { s^=s<<13; s^=s>>17; s^=s<<5; return s; }
    float unit() { return float(next()>>8)*(1.f/16777216.f); }
    float range(float a,float b) { return a+(b-a)*unit(); }
};
Rng g_rng;
struct Fire { plasma::Vector<3,Fixed> at; bool camp=false; float distanceSquared=0.f; };
std::vector<Fire> g_fires;
std::unordered_map<long long,float> g_health;
float g_breathMs=0.f;
unsigned long long g_nextCrackle=0;
typedef plasma::Vector<3,float> V3;


float scale(const GameController &g)
{
    static const float levels[4]={0.f,.35f,.65f,1.f};
    const int p=g.m_options.particles;
    return levels[p<0?0:p>3?3:p];
}

// How many to spawn this frame for a rate per second.
int count(float perSecond,float ms)
{
    const float expected=perSecond*ms*.001f;
    int n=int(expected);
    if(g_rng.unit()<expected-float(n)) ++n;
    return n;
}

// 2.2.19 (RENDER C, GPU budget): every particle is its own cube draw (a matrix and a material upload
// each), and Alpha's list holds up to 5,000. Nova's effects stop adding while the list is past a budget
// of the particle level (High 1,600, Medium 1,000, Low 500), so a battle full of spell impacts, rain and
// fires cannot pile thousands of draws onto one frame; Alpha's own particles are untouched. g_added says
// whether the last add() made one, so holdStill() never takes hold of an older particle.
bool g_added=false;
size_t budget(const GameController &g)
{
    const int p=g.m_options.particles;
    return p>=3?1600u:p==2?1000u:500u;
}

void add(GameController &g,int type,const V3 &at,const V3 &velocity,const plasma::Vector<4,float> &color,
         float size,int lifetime,bool collides=false,
         const spellcraft::Frame *frame=nullptr)
{
    g_added=false;
    if(g.m_particles.size()>=budget(g)) return;
    if(!std::isfinite(at[0]) || !std::isfinite(at[1]) || !std::isfinite(at[2]) || !std::isfinite(size)) return;
    Particle p;
    p.type=type; p.age=0;
    p.position=frame?frame->world(at):plasma::Vector<3,Fixed>(at);
    if(g.m_player && g.m_world.ceilingBetween(g.m_player->sightPosition(),p.position)) return;
    g_added=true;
    p.startPosition=p.position;
    p.velocity=velocity; p.color=color; p.size=size; p.lifetime=lifetime;
    p.rotation=V3(g_rng.range(0.f,90.f),g_rng.range(0.f,90.f),g_rng.range(0.f,360.f));
    p.spin=V3(g_rng.range(-60.f,60.f),g_rng.range(-60.f,60.f),g_rng.range(-90.f,90.f));
    p.collidesWithBlocks=collides; p.motionDisabled=0; p.matrix.identity();
    g.m_particles.push_front(p);
}

V3 at(const plasma::Vector<3,Fixed> &p) { return V3(float(p[0]),float(p[1]),float(p[2])); }

// Snapshot the exact fixed-point contact, including casts released and spent
// in one simulation step (the first spike, the two ring blasts and short arcs).
struct Shot {
    spellcraft::Frame::WorldPoint position;
    V3 velocity;
    int element,kind,material;
    float visual;
};
// A stone spike standing where an earth spike burst: it shoots up, stands a moment and sinks back.
struct Spike { spellcraft::Frame::WorldPoint base; plasma::Vector<4,float> tone; float height,lean,turn; long long born; float width=1.f; int life=1250; };
std::vector<Spike> g_spikes;
struct StoneFist { spellcraft::Frame::WorldPoint base; long long born; int fall; float height; };
std::vector<StoneFist> g_fists;
inline long long spikeClock() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
float g_beamScorchMs=0.f;

void flashLight(GameController &g,const V3 &p,const V3 &color,float radius,int ms,const spellcraft::Frame *frame=nullptr)
{
    if(g.m_lights.size()>160) return;
    Light l;
    l.position=frame?frame->world(p):plasma::Vector<3,Fixed>(p);
    if(g.m_player && g.m_world.ceilingBetween(g.m_player->sightPosition(),l.position)) return;
    // 2.2.19 (RENDER C, white flashes): an impact's pulse reached (1.38, .66, .17) over 15 blocks, which
    // after dark (the lamp glow) saturated every wall and creature round a blast to full white for a
    // quarter of a second. Its brightest channel is held to .80 and its reach to 10 blocks.
    const float peak=(std::max)(color[0],(std::max)(color[1],color[2]));
    l.color=peak>.80f?color*(.80f/peak):color; l.radius=(std::min)(radius,10.f); l.age=0; l.duration=ms;
    g.m_lights.push_back(l);
}
// The newest particle, set still (a mark or a ring that stays where it was made).
void holdStill(GameController &g,float yaw,bool upright)
{
    if(!g_added || g.m_particles.empty()) return;
    Particle &p=g.m_particles.front();
    p.rotation=V3(upright?90.f:0.f,0.f,yaw);
    p.spin=V3(0.f,0.f,0.f);
    p.motionDisabled=1;
}
// The element's colours: the white-hot core and the hot rim (a chain's violet or icy arc).
void tones(int element,int kind,plasma::Vector<4,float> &core,plasma::Vector<4,float> &hot)
{
    // 2.2.19: earth's dull umber and moss, electric's white and ice blue (MageSchools.h).
    if(element==ElementEarth) { core=plasma::Vector<4,float>(.72f,.62f,.46f,1.f); hot=plasma::Vector<4,float>(.46f,.38f,.28f,1.f); return; }
    if(element==ElementElectric) { core=plasma::Vector<4,float>(1.f,1.f,1.f,4.f); hot=plasma::Vector<4,float>(.6f,.78f,1.f,4.f); return; }
    const bool water=element==ElementWater;
    const bool arc=kind==combo::SpellChain || kind==combo::SpellJump;
    if(arc) { core=water?plasma::Vector<4,float>(.85f,1.f,1.f,4.f):plasma::Vector<4,float>(1.f,.93f,1.f,4.f);
              hot=water?plasma::Vector<4,float>(.45f,.9f,1.f,4.f):plasma::Vector<4,float>(.78f,.52f,1.f,4.f); return; }
    if(water) { core=plasma::Vector<4,float>(.8f,.95f,1.f,4.f); hot=plasma::Vector<4,float>(.3f,.65f,1.f,4.f); return; }
    if(element==ElementFire) { core=plasma::Vector<4,float>(1.f,.92f,.62f,4.f); hot=plasma::Vector<4,float>(1.f,.48f,.12f,4.f); return; }
    core=plasma::Vector<4,float>(1.f,.9f,1.f,4.f); hot=plasma::Vector<4,float>(.78f,.45f,1.f,4.f);
}

// 2.2.19 (the player: "I also dont like how the impact effects of the water vs fire feels the exact same just a
// different color. The water blasts should splash on impact and feel like youre throwing water. They just feel
// like blue fire right now"): each school's impact is its own in kind, not in colour. Fire bursts: a hot
// flash, embers flung out, sparks, a smoke column, a scorch. Water splashes: no fire-flash, a crown of drops
// thrown up and out, big drops arcing and falling, a fine spray, a wet ripple spreading on the ground (or the
// water) and a wet stain, drips down a wall. Earth breaks: a dust burst, rock shards tumbling out, pebbles,
// cracks split into the ground. Electric arcs: a white flash, lightning strokes jumping to the surroundings,
// crackling arcs, bouncing sparks, a small burn; on water the arcs run out across the surface.
// The newest particle starts this many ms late (a negative age: it waits unseen, NovaFx.inl's draw).
void later(GameController &g,int ms)
{
    if(!g_added || g.m_particles.empty() || ms<=0) return;
    g.m_particles.front().age=-ms;
}
// Use the same conversion for projectiles, beams and skill effects. Stored
// particles, impact records and spikes always retain fixed world coordinates.
struct CastFx : spellcraft::Frame {
    explicit CastFx(const WorldPoint &eye):spellcraft::Frame(eye) {}
    void impact(GameController &g,const Shot &s,float q);
    void spells(GameController &g,float q,float ms);
    void add(GameController &g,int type,const V3 &p,const V3 &v,const plasma::Vector<4,float> &color,
             float size,int lifetime,bool collides=false)
    {
        fx::add(g,type,p,v,color,size,lifetime,collides,this);
    }
    void flashLight(GameController &g,const V3 &p,const V3 &color,float radius,int ms)
    {
        fx::flashLight(g,p,color,radius,ms,this);
    }
    void bolt(GameController &g,const V3 &from,const V3 &to,const plasma::Vector<4,float> &color,
              float width,int ms,int delay=0);
};

// A lightning stroke from `from` to `to` (drawn jagged, flickering).
void CastFx::bolt(GameController &g,const V3 &from,const V3 &to,const plasma::Vector<4,float> &color,float width,int ms,int delay)
{
    add(g,Bolt,from,V3(0.f,0.f,0.f),color,width,ms);
    if(!g_added || g.m_particles.empty()) return;
    Particle &p=g.m_particles.front();
    p.startPosition=world(to);
    p.motionDisabled=1; p.spin=V3(0.f,0.f,0.f);
    if(delay>0) p.age=-delay;
}
V3 outward(const V3 &normal,float lift)
{
    V3 v(g_rng.range(-1.f,1.f),g_rng.range(-1.f,1.f),g_rng.range(-1.f,1.f));
    const float d=v[0]*normal[0]+v[1]*normal[1]+v[2]*normal[2];
    if(d<0.f) v=v-normal*(2.f*d);
    return v+normal*lift;
}

void CastFx::impact(GameController &g,const Shot &s,float q)
{
    const bool land=s.element==ElementEarth && (s.kind==combo::SpellSpike || s.kind==combo::SpellRing);
    if(q<=0.f && !land) return;
    World &w=g.m_world;
    const V3 p=at(s.position);
    const int kind=s.kind;
    if(kind==combo::SpellArcane) {
        const float offset=g_rng.range(0.f,6.283185f);
        for(int i=0;i<10;++i) {
            const float a=offset+.628319f*i;
            const V3 dir(std::cos(a),std::sin(a),i%2?.42f:-.42f);
            add(g,Mote,p+dir*.08f,dir*(i%2?2.1f:4.1f),
                i%2?plasma::Vector<4,float>(.28f,.85f,1.f,3.f):plasma::Vector<4,float>(.76f,.35f,1.f,3.f),
                i%2?.095f:.075f,220+9*i);
        }
        flashLight(g,p,V3(.62f,.32f,.92f),3.8f,160);
        return;
    }
    const int element=s.element==ElementWater||s.element==ElementEarth||s.element==ElementElectric?s.element:ElementFire;
    const bool blast=kind==combo::SpellRing || kind==combo::SpellBurst || kind==combo::SpellOrb || kind==combo::SpellEruption ||
                     kind==combo::SpellSpike || kind==combo::SpellStrike || kind==combo::SpellBall;
    const float big=kind==combo::SpellOrb || kind==combo::SpellEruption || kind==combo::SpellBall ? 1.8f
                  : kind==combo::SpellBurst || kind==combo::SpellRing || kind==combo::SpellStrike ? 1.5f
                  : kind==combo::SpellSpike ? 1.2f
                  : kind==combo::SpellPellet || kind==combo::SpellJump ? .55f : kind ? .8f : 1.f;
    const float many=(.4f+.6f*q)*big;
    plasma::Vector<4,float> core,hot;
    tones(s.element,kind,core,hot); // (an untagged enemy spell keeps its violet)
    // What it met: water here or just below, a block ahead along its flight, or the ground below.
    V3 dir=s.velocity;
    const float speed=std::sqrt(dir[0]*dir[0]+dir[1]*dir[1]+dir[2]*dir[2]);
    dir=speed>.01f?dir*(1.f/speed):V3(0.f,0.f,-1.f);
    auto block=[&](const V3 &v){ return w.getBlock(xCell(v[0]),yCell(v[1]),int(std::floor(v[2])),nullptr); };
    const Block here=block(p),below=block(p-V3(0.f,0.f,.9f)),ahead=block(p+dir*.75f);
    const bool inWater=here.blockType()==BlockWater || (here.blockType()==BlockAir && below.blockType()==BlockWater);
    bool solid=false,upright=false;
    V3 normal(0.f,0.f,1.f),surface=p;
    Block met;
    if(!inWater && ahead.isSolid()) {
        solid=true; met=ahead;
        if(std::fabs(dir[2])>.6f) {
            normal=V3(0.f,0.f,dir[2]>0.f?-1.f:1.f);
            surface[2]=dir[2]>0.f?std::floor(p[2]+.75f)-.02f:std::floor(p[2]+dir[2]*.75f)+1.f+.015f;
        } else {
            upright=true;
            const bool alongX=std::fabs(dir[0])>std::fabs(dir[1]);
            normal=alongX?V3(dir[0]>0.f?-1.f:1.f,0.f,0.f):V3(0.f,dir[1]>0.f?-1.f:1.f,0.f);
            const V3 inside=p+dir*.75f;
            if(alongX) surface[0]=dir[0]>0.f?std::floor(inside[0])-.015f:std::floor(inside[0])+1.f+.015f;
            else surface[1]=dir[1]>0.f?std::floor(inside[1])-.015f:std::floor(inside[1])+1.f+.015f;
        }
    } else if(!inWater && below.isSolid()) {
        solid=true; met=below;
        surface[2]=std::floor(p[2]-.9f)+1.f+.015f;
    }
    // The ground under a burst in the air (a foe struck at chest height): within two blocks, for the
    // ground marks of the blasts.
    V3 floorAt=p; bool floorFound=solid && !upright;
    if(floorFound) floorAt=surface;
    else if(!inWater)
        for(int k=1;k<=3;++k) {
            const Block b=block(p-V3(0.f,0.f,float(k)));
            if(b.isSolid()) { floorAt=V3(p[0],p[1],std::floor(p[2]-float(k))+1.f+.015f); floorFound=true; if(!solid) met=b; break; }
            if(b.blockType()==BlockWater) break;
        }
    const float markYaw=upright?std::atan2(-normal[0],normal[1])*57.29578f:g_rng.range(0.f,90.f);
    const plasma::Vector<4,float> grit((std::min)(1.f,met.color[0]/255.f*.85f+.1f),(std::min)(1.f,met.color[1]/255.f*.85f+.1f),
                                       (std::min)(1.f,met.color[2]/255.f*.85f+.1f),1.f);
    // Where the water's surface is (fallen into water, or a blast over it).
    auto waterTop=[&]()->V3 {
        float top=std::floor(p[2])+1.f;
        if(here.blockType()!=BlockWater) top=std::floor(p[2]-.9f)+1.f;
        else for(int k=0;k<4 && block(V3(p[0],p[1],top+.1f)).blockType()==BlockWater;++k) top+=1.f;
        return V3(p[0],p[1],top+.04f);
    };

    if(foe::bolt::colored(s.material)) {
        const auto body=foe::bolt::surface(s.material);
        const auto fleck=foe::bolt::tone(s.material);
        const auto bright=foe::bolt::tone(s.material,.78f,.18f);
        const auto kindOfPart=body==foe::bolt::Mineral?Shard:body==foe::bolt::Liquid?Droplet:Spark;
        for(int i=0;i<3+int(9.f*many);++i)
            add(g,kindOfPart,p+normal*.08f,outward(normal,.75f)*g_rng.range(2.f,5.f),i%3?fleck:bright,
                g_rng.range(.06f,.13f)*big,int(g_rng.range(300.f,670.f)),true);
        if(body==foe::bolt::Liquid && solid) {
            add(g,Scorch,surface,V3(0,0,0),foe::bolt::tone(s.material,.72f),(.5f+.22f*s.visual)*big,1450);
            holdStill(g,markYaw,upright);
        }
        if(body==foe::bolt::Mineral && solid)
            for(int i=0;i<2+int(4*q);++i)
                add(g,Dust,surface,outward(normal,.15f)*g_rng.range(.3f,1.2f),grit,.22f,420);
        if(inWater) {
            add(g,Ripple,waterTop(),V3(0,0,0),bright,.7f+.3f*big,480);
            holdStill(g,0.f,false);
        }
        if(body==foe::bolt::Magic) flashLight(g,p,foe::bolt::rgb(s.material)*.55f,4.f,145);
        return;
    }
    if(element==ElementWater) {
        // ---- water: it splashes ----------------------------------------------------------------------
        const plasma::Vector<4,float> wet(.55f,.75f,.96f,1.f),pale(.82f,.92f,1.f,1.f),foam(.92f,.96f,1.f,1.f);
        const V3 base=inWater?waterTop():floorFound&&(p[2]-floorAt[2])<1.6f?floorAt:p;
        // A soft glint, no fire-flash.
        add(g,Flash,p,V3(0.f,0.f,0.f),plasma::Vector<4,float>(.75f,.9f,1.f,2.f),(.25f+.15f*s.visual)*big,110);
        flashLight(g,p,V3(.18f,.32f,.55f)*(.6f+.3f*big),4.f+3.f*big,200);
        // The crown: a ring of drops thrown up and out, collapsing.
        add(g,Crown,base+V3(0.f,0.f,.02f),V3(0.f,0.f,0.f),inWater?foam:pale,(.45f+.35f*big)*(blast?1.3f:1.f),int(420.f+120.f*big));
        holdStill(g,g_rng.range(0.f,360.f),false);
        // Big drops arcing out and falling (they land and lie a moment).
        for(int i=int(10.f*many+5.f);i>0;--i) {
            const float a=g_rng.range(0.f,6.2831853f),out=g_rng.range(1.6f,4.6f)*(.8f+.25f*big);
            V3 v(std::cos(a)*out,std::sin(a)*out,g_rng.range(3.2f,6.5f)*(.8f+.2f*big));
            if(upright) v=v*.5f+normal*g_rng.range(2.f,4.f);
            add(g,Droplet,base+V3(0.f,0.f,.15f)+normal*.1f,v,g_rng.unit()<.5f?wet:pale,g_rng.range(.08f,.15f),int(g_rng.range(700.f,1100.f)),true);
        }
        // A fine spray, flung fast.
        for(int i=int(8.f*many+3.f);i>0;--i)
            add(g,Splash,p+normal*.1f,outward(normal,1.f)*g_rng.range(4.f,8.f),foam,g_rng.range(.04f,.07f),int(g_rng.range(300.f,520.f)),true);
        // A low drifting mist.
        for(int i=int(1.5f*many+1.f);i>0;--i)
            add(g,Steam,p+V3(g_rng.range(-.4f,.4f),g_rng.range(-.4f,.4f),g_rng.range(-.2f,.2f)),
                V3(g_rng.range(-.5f,.5f),g_rng.range(-.5f,.5f),g_rng.range(.1f,.35f)),{.86f,.93f,1.f,1.f},g_rng.range(.3f,.5f)*big,int(g_rng.range(700.f,1100.f)));
        // Wet ripples spreading on the ground or the water, one after another.
        if(inWater || floorFound) {
            const V3 spot=inWater?waterTop():floorAt+V3(0.f,0.f,.01f);
            const float reach=blast?(std::min)(4.f,spellcraft::shape(kind).burst*.55f):.9f+.5f*big;
            for(int k=0;k<(inWater?3:2)+int(big>1.4f);++k) {
                add(g,Ripple,spot,V3(0.f,0.f,0.f),inWater?foam:wet,reach*(1.f+.25f*k),int(560.f+160.f*k));
                holdStill(g,0.f,false); later(g,90*k);
            }
        }
        if(solid) {
            // The wet stain (it dries in a few seconds), and on a wall drops running down.
            add(g,Scorch,surface,V3(0.f,0.f,0.f),plasma::Vector<4,float>(.20f,.27f,.34f,1.f),(.5f+.45f*big)*(blast?1.4f:1.f),int(3600.f+900.f*big));
            holdStill(g,markYaw,upright);
            if(upright)
                for(int i=int(4.f*many+2.f);i>0;--i) {
                    add(g,Droplet,surface+normal*.08f+V3(g_rng.range(-.4f,.4f)*std::fabs(normal[1]),g_rng.range(-.4f,.4f)*std::fabs(normal[0]),g_rng.range(-.3f,.3f)),
                        V3(0.f,0.f,-.4f),wet,g_rng.range(.05f,.08f),int(g_rng.range(700.f,1300.f)),true);
                    later(g,int(g_rng.range(60.f,500.f)));
                }
        }
        if(inWater) {
            const V3 top=waterTop();
            for(int i=int(10.f*many+4.f);i>0;--i)
                add(g,Splash,top,V3(g_rng.range(-1.6f,1.6f),g_rng.range(-1.6f,1.6f),g_rng.range(3.f,6.5f)*(.7f+.3f*big)),
                    foam,g_rng.range(.06f,.11f),int(g_rng.range(450.f,800.f)));
        }
        // A blast: a wave thrown out round it at the burst's reach.
        if(blast && kind!=combo::SpellSpike) {
            const float reach=spellcraft::shape(kind).burst;
            for(int i=int(14.f+12.f*q);i>0;--i) {
                const float a=g_rng.range(0.f,6.2831853f);
                const V3 out(std::cos(a),std::sin(a),0.f);
                add(g,Droplet,base+out*.5f+V3(0.f,0.f,.2f),out*g_rng.range(.9f,1.2f)*reach*1.3f+V3(0.f,0.f,g_rng.range(2.f,3.5f)),
                    g_rng.unit()<.5f?wet:pale,g_rng.range(.09f,.14f),int(g_rng.range(550.f,800.f)),true);
            }
            if((p-at(g.m_cameraPosition)).squaredLength()<40.f*40.f) g.playSound(spellsound::WaterPatter,
                world(p),.55f,g_rng.range(.9f,1.1f));
        }
        return;
    }

    if(element==ElementEarth) {
        // ---- earth: it breaks ------------------------------------------------------------------------
        const plasma::Vector<4,float> rock(.46f,.39f,.31f,1.f),dark(.30f,.25f,.20f,1.f),dust(.62f,.55f,.44f,1.f);
        const plasma::Vector<4,float> stone=solid||floorFound?grit:rock;
        const V3 base=floorFound&&(p[2]-floorAt[2])<1.6f?floorAt:p;
        const auto born=spikeClock();
        if(kind==combo::SpellSpike && g_spikes.size()<96) {
            const bool fault=s.visual<1.f;
            // Shallow water above a sampled foothold can hide the block from
            // the impact scan. The original placement is 0.45 above its floor.
            const auto top=world(floorFound?floorAt:p-V3(0,0,.43f));
            g_spikes.push_back({top,stone,fault?g_rng.range(.6f,1.2f):g_rng.range(2.0f,2.8f),
                g_rng.range(-11.f,11.f),g_rng.range(0.f,180.f),born,fault?1.37f:1.f,fault?850:1250});
            if(fault && q>0.f) {
                add(g,Crack,at(top)+V3(0,0,.04f),V3(0,0,0),dark,1.4f,1650);
                holdStill(g,markYaw,false);
            }
        }
        if(kind==combo::SpellRing) {
            // Tremor travels as two broken rings along the actual floor.
            // Skip gaps and cliffs. The second ring crests later and lower.
            for(int j=0;j<18 && g_spikes.size()<96;++j) {
                const float angle=j*2.39996f;
                const float radius=(j%2?4.65f:2.25f)+g_rng.range(-.28f,.28f);
                auto center=base+V3(std::cos(angle)*radius,std::sin(angle)*radius,0.f);
                for(int z=1;z>=-2;--z) {
                    center[2]=std::floor(base[2])+z+.04f;
                    if(block(center).isSolid() || !block(center-V3(0,0,.5f)).isSolid())continue;
                    g_spikes.push_back({world(center),stone,j%2?.63f:1.f,18.f,
                        angle*57.29578f,born+int(radius*47.f),1.35f,580});
                    break;
                }
            }
        }
        if(q<=0.f) return;
        // A dull thump of light, no glow.
        flashLight(g,p,V3(.30f,.22f,.12f)*(.6f+.3f*big),3.f+2.f*big,160);
        // The dust burst, rolling out low.
        for(int i=int(4.f*many+3.f);i>0;--i) {
            const float a=g_rng.range(0.f,6.2831853f);
            add(g,Dust,base+V3(0.f,0.f,.25f),V3(std::cos(a),std::sin(a),0.f)*g_rng.range(.8f,2.6f)*(.7f+.3f*big)+V3(0.f,0.f,g_rng.range(.2f,.9f)),
                g_rng.unit()<.5f?dust:stone,g_rng.range(.35f,.6f)*big,int(g_rng.range(800.f,1400.f)));
        }
        // Rock shards tumbling out, and pebbles.
        for(int i=int(6.f*many+3.f);i>0;--i)
            add(g,Shard,p+normal*.15f,outward(normal,1.2f)*g_rng.range(2.5f,5.5f)+V3(0.f,0.f,g_rng.range(1.5f,4.f)),
                g_rng.unit()<.6f?stone:rock,g_rng.range(.10f,.22f)*(.8f+.25f*big),int(g_rng.range(1100.f,1800.f)),true);
        for(int i=int(6.f*many+2.f);i>0;--i)
            add(g,Spark,p+normal*.1f,outward(normal,.8f)*g_rng.range(2.f,5.f),g_rng.unit()<.5f?dark:stone,
                g_rng.range(.05f,.08f),int(g_rng.range(600.f,1000.f)),true);
        // Cracks split into the ground (or the wall).
        if(solid || floorFound) {
            const V3 spot=solid?surface:floorAt;
            add(g,Crack,spot,V3(0.f,0.f,0.f),plasma::Vector<4,float>(.10f,.08f,.06f,1.f),(.6f+.55f*big)*(blast?1.5f:1.f),int(g_rng.range(6000.f,9000.f)));
            holdStill(g,solid?markYaw:g_rng.range(0.f,360.f),solid && upright);
        }
        // A blast: a ring of dust thrown out at its reach and more stone.
        if(blast) {
            const float reach=spellcraft::shape(kind).burst;
            add(g,Shock,base+V3(0.f,0.f,.05f),V3(0.f,0.f,0.f),plasma::Vector<4,float>(dust[0],dust[1],dust[2],1.f),reach*.9f,int(380.f+40.f*reach));
            holdStill(g,0.f,false);
            for(int i=int(10.f+10.f*q);i>0;--i) {
                const float a=g_rng.range(0.f,6.2831853f);
                const V3 out(std::cos(a),std::sin(a),0.f);
                add(g,Dust,base+out*g_rng.range(.4f,.9f)*reach+V3(0.f,0.f,.2f),out*g_rng.range(1.5f,3.f)+V3(0.f,0.f,.4f),
                    dust,g_rng.range(.4f,.7f),int(g_rng.range(700.f,1200.f)));
            }
            for(int i=int(5.f*many);i>0;--i)
                add(g,Shard,base+V3(g_rng.range(-.5f,.5f),g_rng.range(-.5f,.5f),.2f),V3(g_rng.range(-3.f,3.f),g_rng.range(-3.f,3.f),g_rng.range(5.f,8.f)),
                    stone,g_rng.range(.14f,.26f),int(g_rng.range(1200.f,1900.f)),true);
        }
        if(inWater) {
            const V3 top=waterTop();
            for(int i=int(8.f*many+3.f);i>0;--i)
                add(g,Splash,top,V3(g_rng.range(-1.4f,1.4f),g_rng.range(-1.4f,1.4f),g_rng.range(2.5f,5.f)),
                    plasma::Vector<4,float>(.52f,.48f,.38f,1.f),g_rng.range(.06f,.11f),int(g_rng.range(450.f,800.f)));
            add(g,Ripple,top,V3(0.f,0.f,0.f),plasma::Vector<4,float>(.6f,.58f,.5f,1.f),1.2f+.5f*big,600);
            holdStill(g,0.f,false);
        }
        return;
    }

    if(element==ElementElectric) {
        // ---- electric: it arcs -----------------------------------------------------------------------
        const plasma::Vector<4,float> white(1.f,1.f,1.f,4.f),blue(.62f,.80f,1.f,4.f),violet(.72f,.55f,1.f,4.f);
        add(g,Flash,p,V3(0.f,0.f,0.f),white,(.35f+.22f*s.visual)*big,int(90.f+50.f*big));
        flashLight(g,p,V3(.55f,.65f,.95f)*(.7f+.3f*big),5.f+4.f*big,int(120.f+60.f*big));
        if(kind==combo::SpellRing) {
            // Thunderclap splits a belt of charge outward from both hands.
            // A second, wider crown follows the pressure front.
            for(int n=0;n<12;++n) {
                const float a=n*.523599f,b=a+.523599f;
                const V3 start(std::cos(a),std::sin(a),0),end(std::cos(b),std::sin(b),0);
                const V3 tip=p+start*2.55f+V3(0,0,n%2?.26f:-.26f);
                bolt(g,p,tip,white,.105f,140);
                bolt(g,tip,p+end*5.4f,blue,.077f,185,70);
                bolt(g,p+end*5.4f,p+start*5.4f,violet,.054f,180,130);
            }
        } else if(kind==combo::SpellStrike) {
            // The column stays on the exact impact through a short afterstroke.
            const float reach=w.rayLength(s.position,V3(0,0,1),13.f,false,true);
            const V3 top=p+V3(0,0,reach);
            bolt(g,top,p,white,.15f,170);
            bolt(g,top,p,blue,.085f,110,140);
            for(int n=0;n<3;++n) {
                const float a=2.0944f*n;
                bolt(g,p+V3(0,0,.48f*reach),p+V3(2.f*std::cos(a),2.f*std::sin(a),.25f),violet,.07f,180,45);
            }
        }
        // Lightning strokes jumping out to the surroundings (the ground, a wall), flickering on and off.
        const int strokes=int((3.f+3.f*big)*(.5f+.5f*q)+1.f);
        for(int i=0;i<strokes;++i) {
            V3 v=outward(normal,.2f);
            if(!solid && g_rng.unit()<.5f) v[2]-=1.2f; // toward the ground
            const float l=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
            if(l<.01f) continue;
            const V3 to=p+v*(g_rng.range(1.2f,2.6f)*(.7f+.35f*big)/l);
            bolt(g,p,to,g_rng.unit()<.5f?white:blue,g_rng.range(.06f,.1f),int(g_rng.range(80.f,170.f)),int(g_rng.range(0.f,140.f)));
        }
        for(int i=int(4.f+4.f*q);i>0;--i)
            add(g,Arc,p+V3(g_rng.range(-.6f,.6f),g_rng.range(-.6f,.6f),g_rng.range(-.4f,.7f)),V3(0.f,0.f,0.f),
                g_rng.unit()<.5f?white:violet,g_rng.range(.35f,.75f),int(g_rng.range(90.f,220.f)));
        // Bouncing sparks.
        for(int i=int(9.f*many+3.f);i>0;--i)
            add(g,Spark,p+normal*.1f,outward(normal,1.2f)*g_rng.range(3.5f,8.f),
                g_rng.unit()<.5f?plasma::Vector<4,float>(1.f,.97f,.75f,4.f):blue,g_rng.range(.04f,.07f),int(g_rng.range(300.f,700.f)),true);
        // A faint glow drifting where it struck.
        for(int i=int(2.f*q+1.f);i>0;--i)
            add(g,Mote,p+V3(g_rng.range(-.4f,.4f),g_rng.range(-.4f,.4f),g_rng.range(-.2f,.4f)),V3(g_rng.range(-.2f,.2f),g_rng.range(-.2f,.2f),g_rng.range(.1f,.4f)),
                blue,g_rng.range(.06f,.1f),int(g_rng.range(500.f,900.f)));
        if(solid) {
            add(g,Scorch,surface,V3(0.f,0.f,0.f),plasma::Vector<4,float>(.07f,.07f,.11f,1.f),(.35f+.35f*big)*(blast?1.3f:1.f),int(4000.f+1500.f*big));
            holdStill(g,markYaw,upright);
        }
        if(inWater) {
            // The charge runs out across the surface.
            const V3 top=waterTop();
            for(int i=0;i<int(5.f+3.f*big);++i) {
                const float a=g_rng.range(0.f,6.2831853f),r=g_rng.range(2.f,4.5f);
                bolt(g,top,top+V3(std::cos(a)*r,std::sin(a)*r,0.f),g_rng.unit()<.5f?white:blue,.07f,int(g_rng.range(110.f,200.f)),int(g_rng.range(0.f,160.f)));
            }
            add(g,Ripple,top,V3(0.f,0.f,0.f),plasma::Vector<4,float>(.8f,.9f,1.f,1.f),1.4f+.6f*big,520);
            holdStill(g,0.f,false);
            for(int i=int(2.f*many+1.f);i>0;--i)
                add(g,Steam,top+V3(g_rng.range(-.4f,.4f),g_rng.range(-.4f,.4f),.1f),V3(0.f,0.f,g_rng.range(1.f,1.8f)),
                    {.92f,.95f,.98f,1.f},g_rng.range(.25f,.4f),int(g_rng.range(700.f,1200.f)));
        }
        // A blast: a ring of strokes thrown out to its reach.
        if(blast) {
            const float reach=spellcraft::shape(kind).burst;
            add(g,Shock,(floorFound?floorAt:p)+V3(0.f,0.f,.05f),V3(0.f,0.f,0.f),blue,reach,int(240.f+30.f*reach));
            holdStill(g,0.f,false);
            const int spokes=int(6.f+4.f*q);
            for(int k=0;k<spokes;++k) {
                const float a=6.2831853f*float(k)/float(spokes)+g_rng.range(-.2f,.2f);
                const V3 out(std::cos(a),std::sin(a),g_rng.range(-.25f,.15f));
                bolt(g,p,p+out*reach*g_rng.range(.6f,.95f),g_rng.unit()<.5f?white:violet,g_rng.range(.07f,.11f),int(g_rng.range(120.f,220.f)),int(g_rng.range(0.f,90.f)));
            }
        }
        return;
    }

    // ---- fire: it bursts --------------------------------------------------------------------------------
    add(g,Flash,p,V3(0.f,0.f,0.f),core,(.45f+.35f*s.visual)*big,int(160.f+90.f*big));
    flashLight(g,p,V3(hot[0],hot[1],hot[2])*(.75f+.35f*big),6.f+5.f*big,int(240.f+140.f*big));
    // Embers flung out of the burst (they drift and glow out), and falling sparks.
    for(int i=int(9.f*many+3.f);i>0;--i)
        add(g,Ember,p+normal*.1f,outward(normal,.9f)*g_rng.range(3.f,7.5f),g_rng.unit()<.5f?core:hot,g_rng.range(.07f,.13f),int(g_rng.range(450.f,900.f)));
    for(int i=int(5.f*many+2.f);i>0;--i)
        add(g,Spark,p+normal*.1f,outward(normal,1.5f)*g_rng.range(3.f,7.f),g_rng.unit()<.5f?core:hot,g_rng.range(.05f,.09f),int(g_rng.range(300.f,650.f)),true);
    if(kind==combo::SpellChain || kind==combo::SpellJump)
        for(int i=int(4.f+3.f*q);i>0;--i)
            add(g,Arc,p+V3(g_rng.range(-.5f,.5f),g_rng.range(-.5f,.5f),g_rng.range(-.4f,.6f)),V3(0.f,0.f,0.f),core,
                g_rng.range(.35f,.7f),int(g_rng.range(90.f,200.f)));
    // The smoke column, and a shimmer of heat.
    for(int i=int(2.5f*many+1.f);i>0;--i)
        add(g,Smoke,p+V3(g_rng.range(-.3f,.3f),g_rng.range(-.3f,.3f),g_rng.range(0.f,.4f)),
            V3(g_rng.range(-.35f,.35f),g_rng.range(-.35f,.35f),g_rng.range(.9f,1.7f)),plasma::Vector<4,float>(.26f,.24f,.22f,1.f),
            g_rng.range(.28f,.5f)*big,int(g_rng.range(1100.f,1900.f)));
    add(g,Haze,p+V3(0.f,0.f,.3f),V3(0.f,0.f,1.1f),{1.f,.75f,.5f,1.f},.8f*big,900);
    // A blast's shockwave and the ring blast's wheel of fire.
    if(blast) {
        const float reach=spellcraft::shape(kind).burst;
        add(g,Shock,solid&&!upright?surface:p,V3(0.f,0.f,0.f),hot,reach,int(300.f+40.f*reach));
        holdStill(g,0.f,false);
        if(kind==combo::SpellRing)
            for(int i=int(18.f+14.f*q);i>0;--i) {
                const float a=g_rng.range(0.f,6.2831853f);
                const V3 out(std::cos(a),std::sin(a),0.f);
                add(g,Ember,p+out*.6f+V3(0.f,0.f,-.4f),out*g_rng.range(7.f,11.f)+V3(0.f,0.f,g_rng.range(.2f,1.2f)),
                    g_rng.unit()<.5f?core:hot,g_rng.range(.08f,.14f),int(g_rng.range(380.f,620.f)));
            }
    }
    if(solid) {
        // Debris of the block it met, and the scorch it leaves.
        for(int i=int(4.f*many+1.f);i>0;--i)
            add(g,Spark,p+normal*.15f,normal*g_rng.range(2.f,5.f)+V3(g_rng.range(-2.5f,2.5f),g_rng.range(-2.5f,2.5f),g_rng.range(0.f,2.5f)),
                grit,g_rng.range(.07f,.13f),int(g_rng.range(700.f,1100.f)),true);
        for(int i=int(1.5f*many+1.f);i>0;--i)
            add(g,Dust,surface+normal*.2f,normal*g_rng.range(.3f,.8f)+V3(g_rng.range(-.6f,.6f),g_rng.range(-.6f,.6f),.2f),
                grit,g_rng.range(.25f,.4f)*big,int(g_rng.range(600.f,1000.f)));
        if(kind!=combo::SpellPellet || g_rng.unit()<.4f) {
            add(g,Scorch,surface,V3(0.f,0.f,0.f),plasma::Vector<4,float>(.06f,.05f,.045f,1.f),(.45f+.5f*big)*(blast?1.4f:1.f),int(7000.f+2000.f*big));
            holdStill(g,markYaw,upright);
        }
    }
    if(inWater) {
        // Fire hisses into steam on the water.
        const V3 top=waterTop();
        for(int i=int(6.f*many+2.f);i>0;--i)
            add(g,Splash,top,V3(g_rng.range(-1.5f,1.5f),g_rng.range(-1.5f,1.5f),g_rng.range(2.f,4.f)),
                {.80f,.90f,.98f,1.f},g_rng.range(.05f,.09f),int(g_rng.range(400.f,700.f)));
        for(int i=int(4.f*many+2.f);i>0;--i)
            add(g,Steam,top+V3(g_rng.range(-.5f,.5f),g_rng.range(-.5f,.5f),.1f),V3(g_rng.range(-.3f,.3f),g_rng.range(-.3f,.3f),g_rng.range(1.3f,2.2f)),
                {.92f,.95f,.98f,1.f},g_rng.range(.35f,.55f),int(g_rng.range(1000.f,1600.f)));
        add(g,Ripple,top,V3(0.f,0.f,0.f),{.85f,.9f,.96f,1.f},.9f+.5f*big,520);
        holdStill(g,0.f,false);
    }
}

void CastFx::spells(GameController &g,float q,float ms)
{
    World &w=g.m_world;
    const V3 camera=at(g.m_cameraPosition);
    for(const auto &shot:w.m_spellImpacts) {
        if ((at(shot.position)-camera).squaredLength()>=70.f*70.f) continue;
        impact(g,{shot.position,shot.velocity,foe::bolt::visualElement(shot),
                  spellcraft::kindOf(shot),shot.unused38,shot.visualSize},q);
    }
    w.m_spellImpacts.clear();
    if(q<=0.f) return;
    for(const auto &shot:w.m_projectiles) {
        if(shot.projectileType!=ProjectileMagic) continue;
        const V3 p=at(shot.position);
        const int kind=spellcraft::kindOf(shot);
        if((p-camera).squaredLength()>60.f*60.f || kind==combo::SpellRing || shot.currentTime<0) continue;
        const bool heavy=kind==combo::SpellOrb || kind==combo::SpellEruption || kind==combo::SpellBurst || kind==combo::SpellBall;
        const float spread=heavy?.25f+.15f*shot.visualSize:.25f;
        auto jitter=[&](float r){ return V3(g_rng.range(-r,r),g_rng.range(-r,r),g_rng.range(-r,r)); };
        // 2.2.19: each school trails its own: fire embers and smoke, water drops falling from it and a fine
        // mist, earth dust and falling grit, electric crackling arcs and sparks (MageSchools.h).
        if(kind==combo::SpellArcane) {
            const float rate=spellcraft::orbiting(shot)?17.f*spellcraft::orbitFade(shot):58.f;
            for(int i=count(rate*q,ms);i>0;--i) {
                const float lag=g_rng.range(0.f,(std::min)(.035f,.001f*shot.currentTime));
                add(g,Mote,p-shot.velocity*lag+jitter(.085f),jitter(.28f),
                    {.6f,.27f,1.f,3.f},g_rng.range(.045f,.105f),int(g_rng.range(110.f,215.f)));
            }
            continue;
        }
        if(foe::bolt::colored(shot.unused38)) {
            const auto body=foe::bolt::surface(shot.unused38);
            const auto particle=body==foe::bolt::Mineral?Shard:body==foe::bolt::Liquid?Droplet:Mote;
            for(int i=count((heavy?30.f:17.f)*q,ms);i>0;--i)
                add(g,particle,p+jitter(spread*.55f),shot.velocity*.035f+jitter(.32f),
                    foe::bolt::tone(shot.unused38,.82f,.06f),g_rng.range(.05f,.095f),int(g_rng.range(260.f,450.f)),
                    body!=foe::bolt::Magic);
            continue;
        }
        const int element=foe::bolt::visualElement(shot);
        if(element==ElementWater) {
            const float rate=heavy?40.f:kind==combo::SpellPellet?10.f:22.f;
            for(int i=count(rate*q,ms);i>0;--i)
                add(g,Droplet,p+jitter(spread),V3(g_rng.range(-.6f,.6f),g_rng.range(-.6f,.6f),g_rng.range(-.5f,.6f))+shot.velocity*.05f,
                    g_rng.unit()<.5f?plasma::Vector<4,float>(.55f,.75f,.96f,1.f):plasma::Vector<4,float>(.82f,.92f,1.f,1.f),
                    heavy?g_rng.range(.07f,.12f):g_rng.range(.05f,.09f),int(g_rng.range(400.f,700.f)),true);
            for(int i=count((heavy?14.f:7.f)*q,ms);i>0;--i)
                add(g,Mote,p+jitter(spread*1.2f),V3(g_rng.range(-.3f,.3f),g_rng.range(-.3f,.3f),g_rng.range(-.1f,.3f)),
                    plasma::Vector<4,float>(.6f,.85f,1.f,3.f),g_rng.range(.05f,.08f),int(g_rng.range(250.f,450.f)));
        } else if(element==ElementEarth) {
            const Block under=w.getBlock(xCell(p[0]),yCell(p[1]),int(std::floor(p[2]-.6f)),nullptr);
            if(kind==combo::SpellSpike) {
                // A spike about to burst: the ground shudders and spits grit where it waits.
                for(int i=count(26.f*q,ms);i>0;--i)
                    add(g,Dust,p+V3(g_rng.range(-.5f,.5f),g_rng.range(-.5f,.5f),-.3f),V3(g_rng.range(-.6f,.6f),g_rng.range(-.6f,.6f),g_rng.range(.4f,1.2f)),
                        under.isSolid()?plasma::Vector<4,float>((std::min)(1.f,under.color[0]/255.f*.8f+.18f),(std::min)(1.f,under.color[1]/255.f*.8f+.16f),
                                                               (std::min)(1.f,under.color[2]/255.f*.8f+.14f),1.f):plasma::Vector<4,float>(.6f,.53f,.42f,1.f),
                        g_rng.range(.2f,.35f),int(g_rng.range(400.f,700.f)));
                for(int i=count(10.f*q,ms);i>0;--i)
                    add(g,Shard,p+V3(g_rng.range(-.4f,.4f),g_rng.range(-.4f,.4f),-.2f),V3(g_rng.range(-1.f,1.f),g_rng.range(-1.f,1.f),g_rng.range(2.f,4.f)),
                        {.45f,.38f,.30f,1.f},g_rng.range(.06f,.1f),int(g_rng.range(500.f,800.f)),true);
                continue;
            }
            for(int i=count((heavy?34.f:18.f)*q,ms);i>0;--i)
                add(g,Dust,p+jitter(spread),V3(g_rng.range(-.3f,.3f),g_rng.range(-.3f,.3f),g_rng.range(-.1f,.3f)),{.6f,.53f,.42f,1.f},
                    heavy?g_rng.range(.25f,.4f):g_rng.range(.15f,.25f),int(g_rng.range(500.f,900.f)));
            for(int i=count((heavy?14.f:7.f)*q,ms);i>0;--i)
                add(g,Shard,p+jitter(spread*.8f),V3(g_rng.range(-.5f,.5f),g_rng.range(-.5f,.5f),g_rng.range(-.5f,.5f)),
                    g_rng.unit()<.5f?plasma::Vector<4,float>(.45f,.38f,.30f,1.f):plasma::Vector<4,float>(.34f,.29f,.23f,1.f),
                    heavy?g_rng.range(.08f,.14f):g_rng.range(.05f,.09f),int(g_rng.range(600.f,1000.f)),true);
        } else if(element==ElementElectric) {
            plasma::Vector<4,float> core,hot;
            tones(ElementElectric,kind,core,hot);
            for(int i=count((heavy?40.f:26.f)*q,ms);i>0;--i)
                add(g,Arc,p+jitter(spread+.1f),V3(0.f,0.f,0.f),g_rng.unit()<.5f?core:hot,g_rng.range(.25f,.5f)*(heavy?1.4f:1.f),int(g_rng.range(50.f,120.f)));
            for(int i=count(12.f*q,ms);i>0;--i)
                add(g,Spark,p+jitter(spread),V3(g_rng.range(-2.f,2.f),g_rng.range(-2.f,2.f),g_rng.range(-1.f,2.f)),hot,
                    g_rng.range(.03f,.06f),int(g_rng.range(200.f,400.f)),true);
            // Short strokes leaping off it (a heavy one more), and a strike from the sky drawn down to it.
            for(int i=count((heavy?10.f:4.f)*q,ms);i>0;--i) {
                const V3 off=jitter(1.f);
                bolt(g,p,p+off*(heavy?1.6f:.9f),core,.05f,int(g_rng.range(60.f,110.f)));
            }
            if(kind==combo::SpellStrike && shot.velocity[2]<-20.f)
                bolt(g,p+V3(g_rng.range(-.6f,.6f),g_rng.range(-.6f,.6f),9.f),p,core,.12f,70);
            // Ball lightning reaches out to the foes near it.
            if((kind==combo::SpellChain || kind==combo::SpellJump) && shot.velocity.squaredLength()>0.f) {
                const V3 tail=p-shot.velocity*((std::min)(float(shot.currentTime),ms+9.f)*.001f);
                bolt(g,p,tail,core,kind==combo::SpellJump?.044f:.065f,90);
            }
            if(kind==combo::SpellBall && g_rng.unit()<ms*.012f)
                for(auto &entry:w.m_creatures) {
                    Creature *foe=entry.second;
                    if(!foe || !(foe->m_entityData.hp>0.f) || foe->m_id==shot.ownerId) continue;
                    const V3 f=at(foe->m_drawnPosition);
                    if((f-p).squaredLength()>16.f) continue;
                    if(foe->m_entityData.hostilityType==HostilityPlayer || foe->m_entityData.hostilityType==HostilityPet) continue;
                    bolt(g,p,f,g_rng.unit()<.5f?core:hot,.08f,int(g_rng.range(90.f,160.f)));
                }
        } else {
            const plasma::Vector<4,float> tone=element==ElementFire?plasma::Vector<4,float>(1.f,.45f,.12f,4.f)
                                                                         :plasma::Vector<4,float>(.78f,.45f,1.f,4.f);
            const float rate=heavy?75.f:kind==combo::SpellPellet?18.f:kind?36.f:45.f;
            for(int i=count(rate*q,ms);i>0;--i)
                add(g,Ember,p+jitter(spread),V3(g_rng.range(-.4f,.4f),g_rng.range(-.4f,.4f),g_rng.range(-.2f,.5f)),tone,
                    heavy?g_rng.range(.09f,.18f):g_rng.range(.06f,.12f),int(g_rng.range(300.f,650.f)));
            if(heavy)
                for(int i=count(9.f*q,ms);i>0;--i)
                    add(g,Smoke,p,V3(g_rng.range(-.2f,.2f),g_rng.range(-.2f,.2f),g_rng.range(.4f,.9f)),{.32f,.30f,.28f,1.f},
                        g_rng.range(.2f,.35f),int(g_rng.range(700.f,1200.f)));
            if(kind==combo::SpellChain || kind==combo::SpellJump) {
                plasma::Vector<4,float> core,hot;
                tones(element,kind,core,hot);
                for(int i=count(30.f*q,ms);i>0;--i)
                    add(g,Arc,p+jitter(.35f),V3(0.f,0.f,0.f),g_rng.unit()<.5f?core:hot,g_rng.range(.25f,.5f),int(g_rng.range(60.f,140.f)));
            }
        }
    }
    // 2.2.18: rays where they meet something (the bangles' short beam, a skill's ray): sparks, a glow and,
    // now and then, a scorch; and the staff's tornado: a whirl of embers (or spray) and the ground's dust.
    g_beamScorchMs+=ms;
    for(auto &entry:w.m_creatures) {
        Creature *caster=entry.second;
        if(!caster || !(caster->m_entityData.hp>0.f)) continue;
        const auto &data=caster->m_entityData;
        const int ability=data.currentAbility;
        const bool ray=ability==AbilityFireBeam || ability==AbilityFireRay;
        const bool whirl=ability==AbilityFireSwirl || ability==AbilityWaterSwirl || ability==AbilityFireVortex ||
                         ability==AbilityWaterVortex;
        if(!ray && !whirl) continue;
        const V3 body=at(caster->m_drawnPosition);
        if((body-camera).squaredLength()>60.f*60.f) continue;
        const int t=data.timeSinceAbility,a=caster->anticipationTime();
        if(t<a || t>=caster->attackDuration() || data.stunTime>0) continue;
        // 2.2.19: by the caster's school (MageSchools.h): spray, embers, a dust devil or crackling arcs.
        const int school=!mage::elementOf(data) && foe::bolt::waterCast(ability) ? ElementWater :
                         mage::elementOfSpec(data.classType,data.specialization);
        const int material=foe::bolt::source(w,*caster);
        const bool own=foe::bolt::colored(material);
        const bool water=own?foe::bolt::surface(material)==foe::bolt::Liquid:school==ElementWater;
        const bool earthy=own?foe::bolt::surface(material)==foe::bolt::Mineral:school==ElementEarth;
        const bool sparky=!own && school==ElementElectric;
        plasma::Vector<4,float> core,hot;
        tones(school,0,core,hot);
        if(own) {core=foe::bolt::tone(material,.8f,.16f); hot=foe::bolt::tone(material);}
        if(ray) {
            plasma::Vector<3,float> aim=caster->m_drawnAim;
            if(aim.squaredLength()<.0001f) continue;
            aim.normalize();
            const auto eye=caster->sightPosition();
            const float cap=spellcraft::shortBeam(*caster)?spellcraft::BeamReach:100.f;
            const float reach=w.rayLength(eye,aim,cap,false,true);
            const V3 end=at(eye)+aim*reach;
            const bool met=reach<cap-.05f;
            for(int i=count((met?55.f:20.f)*q,ms);i>0;--i)
                add(g,Spark,end-aim*.1f,V3(g_rng.range(-3.f,3.f),g_rng.range(-3.f,3.f),g_rng.range(0.f,4.f))-aim*2.f,
                    g_rng.unit()<.5f?core:hot,g_rng.range(.05f,.09f),int(g_rng.range(250.f,500.f)),true);
            if(met && g_beamScorchMs>220.f) {
                g_beamScorchMs=0.f;
                flashLight(g,end-aim*.3f,V3(hot[0],hot[1],hot[2])*.8f,6.f,240);
                const Block hit=w.getBlock(xCell(end[0]+aim[0]*.2f),yCell(end[1]+aim[1]*.2f),
                                           int(std::floor(end[2]+aim[2]*.2f)),nullptr);
                if(hit.isSolid() && !water && !earthy) {
                    const bool upright=std::fabs(aim[2])<.6f;
                    V3 spot=end-aim*.05f;
                    add(g,Scorch,spot,V3(0.f,0.f,0.f),{.06f,.05f,.045f,1.f},g_rng.range(.35f,.55f),6000);
                    holdStill(g,upright?std::atan2(aim[0],-aim[1])*57.29578f:g_rng.range(0.f,90.f),upright);
                }
                if(hit.blockType()==BlockWater || w.getBlock(xCell(end[0]),yCell(end[1]),int(std::floor(end[2])),nullptr).blockType()==BlockWater)
                    for(int i=0;i<3;++i)
                        add(g,water?Splash:Steam,end,V3(g_rng.range(-.5f,.5f),g_rng.range(-.5f,.5f),g_rng.range(1.f,2.5f)),
                            {.9f,.95f,1.f,1.f},water?.08f:.35f,int(g_rng.range(600.f,1100.f)));
            }
        } else {
            const V3 vortex=body+caster->m_drawnAim;
            const float feet=vortex[2]-.65f;
            for(int i=count(46.f*q,ms);i>0;--i) {
                const float ang=g_rng.range(0.f,6.2831853f),rad=g_rng.range(.9f,2.6f),h=g_rng.range(0.f,2.6f);
                const V3 out(std::cos(ang),std::sin(ang),0.f),round(-std::sin(ang),std::cos(ang),0.f);
                add(g,water?Mote:earthy?Dust:sparky?Arc:Ember,V3(vortex[0],vortex[1],feet)+out*rad+V3(0.f,0.f,h),
                    round*g_rng.range(5.f,8.f)+out*-.8f+V3(0.f,0.f,g_rng.range(1.2f,2.6f)),
                    g_rng.unit()<.4f?core:hot,earthy?g_rng.range(.2f,.34f):sparky?g_rng.range(.25f,.45f):g_rng.range(.07f,.13f),
                    int(g_rng.range(260.f,480.f)));
                if(earthy && g_rng.unit()<.25f)
                    add(g,Shard,V3(vortex[0],vortex[1],feet)+out*rad+V3(0.f,0.f,h),round*g_rng.range(5.f,8.f)+V3(0.f,0.f,g_rng.range(2.f,4.f)),
                        own?hot:plasma::Vector<4,float>(.45f,.38f,.30f,1.f),g_rng.range(.07f,.12f),int(g_rng.range(600.f,900.f)),true);
            }
            const Block ground=w.getBlock(xCell(vortex[0]),yCell(vortex[1]),int(std::floor(feet-.3f)),nullptr);
            if(ground.isSolid())
                for(int i=count(12.f*q,ms);i>0;--i) {
                    const float ang=g_rng.range(0.f,6.2831853f);
                    const V3 out(std::cos(ang),std::sin(ang),0.f);
                    add(g,Dust,V3(vortex[0],vortex[1],std::floor(feet-.3f)+1.1f)+out*g_rng.range(1.5f,2.8f),
                        V3(-out[1],out[0],0.f)*3.f+V3(0.f,0.f,.6f),
                        {(std::min)(1.f,ground.color[0]/255.f*.8f+.18f),(std::min)(1.f,ground.color[1]/255.f*.8f+.16f),
                         (std::min)(1.f,ground.color[2]/255.f*.8f+.14f),1.f},g_rng.range(.2f,.32f),int(g_rng.range(500.f,800.f)));
                }
        }
    }
}
}

// The frame's fires, gathered by the object-light scan (GameControllerRender.cpp) before tick().
void begin() { g_fires.clear(); }
void noteFire(GameController &g,const plasma::Vector<3,Fixed> &position,bool camp)
{
    const float d=plasma::Vector<3,float>(position-g.m_cameraPosition).squaredLength();
    if(d>56.f*56.f || g_fires.size()>=24) return;
    Fire f; f.at=position; f.camp=camp; f.distanceSquared=d;
    g_fires.push_back(f);
}

// The frame's air, from GameController::render's own locals.
struct Context {
    float daylight=1.f,drizzle=0.f;
    bool cavern=false,underwater=false,skyHidden=false;
};

// The campfire's crackle: the nearest campfire within 22 blocks pops and hisses softly about every
// 1.25 s, panned by the camera's facing, quieter through a wall.
void crackleTick(GameController &g)
{
    if(!g.m_player || g.m_mapOpen || g.m_options.soundVolume<=0 || !g.m_audio) return;
    const Fire *closest=nullptr;
    for(const auto &f:g_fires) if(f.camp && f.distanceSquared<22.f*22.f && (!closest || f.distanceSquared<closest->distanceSquared)) closest=&f;
    if(!closest) return;
    const unsigned long long now=GetTickCount64();
    if(now<g_nextCrackle) return;

    // 2.2.39: seated by the fire for a rest, the crackle comes up and pops a little more often.
    const float swell=campfire::swell();
    // 2.2.222 (polish, sound): the hearth clips are bright (most of their energy above 4 kHz) and 1.4 s
    // long; at one every 0.76-1.5 s two always overlapped into a hiss. Now one at a time, a little softer.
    g_nextCrackle=now+unsigned((1400+g_rng.next()%500)*(1.f-.15f*swell));
    static const char *const sounds[]={"field-hearth-1.wav","field-hearth-2.wav","field-hearth-3.wav"};
    const int id=g.m_audio->soundId(sounds[g_rng.next()%3]);
    if(!id) return;
    const auto ear=g.m_player->sightPosition();
    const float distance=std::sqrt(plasma::Vector<3,float>(closest->at-ear).squaredLength());
    const float fall=(std::max)(0.f,1.f-distance/22.f);
    float volume=g.m_options.soundVolume*.01f*.19f*fall*(.45f+.55f*fall)*(1.f+.35f*swell);
    // Patch 713: a fire behind a wall is not heard (its pops came through rock with no fire in sight).
    if(distance>3.f && !g.m_world.inRange(ear,closest->at,true,24.f)) return;
    const float pan=.6f*fieldsound::bearing(float(closest->at[0]-g.m_cameraPosition[0]),float(closest->at[1]-g.m_cameraPosition[1]),
                                          g.m_cameraRotation[2]);
    if(volume>.002f) g.m_audio->play(id,volume,pan,g_rng.range(.92f,1.08f),false);
}

void tick(GameController &g,const Context &c)
{
    crackleTick(g);
    const float q=scale(g);
    if(!g.m_player || g.m_mapOpen || g.m_drawPlayerOnly || !NOVA_ON(NovaFx)) {
        g_health.clear(); g.m_world.m_spellImpacts.clear(); g_spikes.clear(); g_fists.clear(); return;
    }
    if(q<=0.f) {
        // The stone itself is part of the spell even with optional particles off.
        g_health.clear();
        CastFx(g.m_cameraPosition).spells(g,q,float(g.m_frameMilliseconds));
        return;
    }
    NOVA_SCOPE(NovaFx);
    const float ms=(std::min)(100.f,(std::max)(0.f,float(g.m_frameMilliseconds)));
    World &w=g.m_world;
    const V3 camera=at(g.m_cameraPosition);
    const auto &self=g.m_player->m_entityData;

    // Fires: embers, smoke and haze.
    for(const auto &f:g_fires) {
        const V3 base=at(f.at);
        const float nearby=f.distanceSquared<34.f*34.f?1.f:.4f;
        for(int i=count((f.camp?7.f:1.2f)*q*nearby,ms);i>0;--i)
            add(g,Ember,base+V3(g_rng.range(-.5f,.5f),g_rng.range(-.5f,.5f),f.camp?g_rng.range(-.4f,.2f):0.f),
                V3(g_rng.range(-.35f,.35f),g_rng.range(-.35f,.35f),g_rng.range(1.4f,3.2f)),
                {1.f,g_rng.range(.42f,.66f),.14f,4.f},g_rng.range(.06f,.11f),int(g_rng.range(900.f,2200.f)));
        if(!f.camp) continue;
        for(int i=count(3.f*q*nearby,ms);i>0;--i)
            add(g,Smoke,base+V3(g_rng.range(-.3f,.3f),g_rng.range(-.3f,.3f),g_rng.range(.4f,.9f)),
                V3(g_rng.range(-.25f,.25f),g_rng.range(-.25f,.25f),g_rng.range(.9f,1.6f)),
                {.40f,.39f,.38f,1.f},g_rng.range(.35f,.55f),int(g_rng.range(2600.f,4200.f)));
        if(f.distanceSquared<30.f*30.f)
            for(int i=count(1.5f*q,ms);i>0;--i)
                add(g,Haze,base+V3(g_rng.range(-.4f,.4f),g_rng.range(-.4f,.4f),.8f),V3(0.f,0.f,g_rng.range(.8f,1.3f)),
                    {1.f,.82f,.62f,1.f},g_rng.range(.7f,1.1f),int(g_rng.range(1100.f,1700.f)));
    }

    // Creatures near the camera: step dust, wading droplets and hit sparks.
    {
        std::unordered_map<long long,float> health;
        int walkers=0;
        for(auto &entry:w.m_creatures) {
            Creature *creature=entry.second;
            if(!creature) continue;
            const auto &data=creature->m_entityData;
            const V3 p=at(creature->m_drawnPosition);
            const V3 off=p-camera;
            if(off.squaredLength()>40.f*40.f) continue;
            const auto last=g_health.find(entry.first);
            if(last!=g_health.end() && data.hp<last->second-.5f && last->second>0.f) {
                const float loss=(std::min)(1.f,(last->second-data.hp)/(std::max)(1.f,creature->maxHP()*.25f));
                const V3 chest=p+V3(0.f,0.f,data.appearance.size[2]*.15f);
                for(int i=int((5+10*loss)*(.4f+.6f*q));i>0;--i) {
                    const V3 v(g_rng.range(-3.5f,3.5f),g_rng.range(-3.5f,3.5f),g_rng.range(1.5f,5.f));
                    add(g,Spark,chest,v,{1.f,g_rng.range(.75f,.95f),g_rng.range(.35f,.6f),4.f},g_rng.range(.05f,.09f),
                        int(g_rng.range(260.f,520.f)));
                }
            }
            health[entry.first]=data.hp;
            if(!(data.hp>0.f) || walkers>=14) continue;
            const float speed=std::hypot(data.velocity[0],data.velocity[1]);
            if(speed<2.2f) continue;
            ++walkers;
            const float feet=p[2]-data.appearance.size[2]*.5f;
            const Block under=w.getBlock(int(std::floor(p[0])),int(std::floor(p[1])),int(std::floor(feet-.3f)),nullptr);
            const Block here=w.getBlock(int(std::floor(p[0])),int(std::floor(p[1])),int(std::floor(feet+.3f)),nullptr);
            const int type=here.blockType();
            if(type==BlockWater && !c.underwater) {
                const Block above=w.getBlock(int(std::floor(p[0])),int(std::floor(p[1])),int(std::floor(feet+1.6f)),nullptr);
                if(above.blockType()!=BlockWater) {
                    float surface=std::floor(feet+.3f)+1.f;
                    for(int i=count(16.f*q*(std::min)(2.f,speed/5.f),ms);i>0;--i)
                        add(g,Splash,V3(p[0]+g_rng.range(-.5f,.5f),p[1]+g_rng.range(-.5f,.5f),surface+.05f),
                            V3(g_rng.range(-1.6f,1.6f),g_rng.range(-1.6f,1.6f),g_rng.range(2.5f,4.8f)),
                            {.78f,.88f,.98f,1.f},g_rng.range(.06f,.11f),int(g_rng.range(450.f,800.f)));
                }
                continue;
            }
            const int ground=under.blockType();
            if(type!=BlockAir || !under.isSolid() || c.drizzle>.35f) continue;
            // 2026-12-06 (the player: "I like that there's dust that gets kicked up when I run on the road, but I
            // don't like that it does it for grass too"): turf raises none.
            if(ground!=BlockGround && ground!=BlockSand && ground!=BlockSnow &&
               ground!=BlockRoad && ground!=BlockSolid) continue;
            // Nor does ground that is grown over (moss, meadow soil): anything clearly green.
            if(ground!=BlockRoad && under.color[1]>under.color[0]+under.color[0]/8 && under.color[1]>under.color[2]+under.color[2]/8) continue;
            const float puff=ground==BlockSand||ground==BlockSnow?1.4f:1.f;
            const float floor=std::floor(feet-.3f)+1.f;
            const plasma::Vector<4,float> tone((std::min)(1.f,under.color[0]/255.f*.8f+.18f),
                (std::min)(1.f,under.color[1]/255.f*.8f+.16f),(std::min)(1.f,under.color[2]/255.f*.8f+.14f),1.f);
            for(int i=count(9.f*q*puff*(std::min)(1.6f,speed/6.f),ms);i>0;--i)
                add(g,Dust,V3(p[0]+g_rng.range(-.4f,.4f),p[1]+g_rng.range(-.4f,.4f),floor+.1f),
                    V3(-data.velocity[0]*.08f+g_rng.range(-.5f,.5f),-data.velocity[1]*.08f+g_rng.range(-.5f,.5f),g_rng.range(.3f,.9f)),
                    tone,g_rng.range(.18f,.30f),int(g_rng.range(500.f,900.f)));
        }
        g_health.swap(health);
    }

    CastFx(g.m_cameraPosition).spells(g,q,ms);

    const bool open=!c.cavern && !c.underwater && !c.skyHidden;
    // Finds the first solid block going down from z0 for at most span blocks: its top, or -1e9.
    auto groundBelow=[&](int x,int y,int z0,int span,Block *hit)->float {
        for(int z=z0;z>z0-span;--z) {
            const Block b=w.getBlock(x,y,z,nullptr);
            if(b.blockType()!=BlockAir) { if(hit)*hit=b; return float(z+1); }
        }
        return -1e9f;
    };

    // Rain on open ground.
    if(open && c.drizzle>.15f) {
        for(int i=count(34.f*c.drizzle*q,ms);i>0;--i) {
            const int x=int(std::floor(camera[0]+g_rng.range(-14.f,14.f))),y=int(std::floor(camera[1]+g_rng.range(-14.f,14.f)));
            Block hit;
            const float top=groundBelow(x,y,int(camera[2])+24,44,&hit);
            if(top<-1e8f || hit.blockType()==BlockLeaves) continue;
            const float fx0=float(x)+g_rng.range(.1f,.9f),fy0=float(y)+g_rng.range(.1f,.9f);
            if(hit.blockType()!=BlockWater)
                add(g,Ring,V3(fx0,fy0,top+.03f),V3(0.f,0.f,0.f),{.80f,.86f,.95f,1.f},.2f,int(g_rng.range(320.f,480.f)));
            for(int k=0;k<2;++k)
                add(g,Splash,V3(fx0,fy0,top+.05f),V3(g_rng.range(-.9f,.9f),g_rng.range(-.9f,.9f),g_rng.range(1.4f,2.6f)),
                    {.80f,.87f,.96f,1.f},g_rng.range(.04f,.07f),int(g_rng.range(250.f,420.f)));
        }
    }

    // The land's air.
    if(const Field *field=w.getField(int(camera[0]),int(camera[1]))) {
        const float t=field->temperature,h=field->humidity;
        const int px=int(camera[0]),py=int(camera[1]);
        if(open && c.daylight>.35f && c.drizzle<.2f) {
            plasma::Vector<4,float> tone(0,0,0,0);
            float rate=0.f,size=.05f,fallSpeed=0.f;
            if(t>.6f && h<.4f) { tone={.86f,.74f,.52f,1.f}; rate=6.f; size=.05f; }
            else if(t<.2f) { tone={.85f,.93f,1.f,3.f}; rate=4.f; size=.04f; fallSpeed=-.25f; }
            else if(t>.4f && h>.6f) { tone={.82f,.92f,.35f,1.f}; rate=4.f; size=.045f; }
            else if(h>.35f) { tone={.97f,.96f,.92f,1.f}; rate=1.6f; size=.06f; fallSpeed=-.08f; }
            if(rate>0.f) {
                const auto wind=ecology::prevailing(w.m_generationSeed,px,py);
                const float gust=ecology::wind(w.m_generationSeed,px,py,w.m_clock);
                for(int i=count(rate*q,ms);i>0;--i)
                    add(g,Mote,camera+V3(g_rng.range(-14.f,14.f),g_rng.range(-14.f,14.f),g_rng.range(-3.f,7.f)),
                        V3(wind.x*gust*1.6f+g_rng.range(-.3f,.3f),wind.y*gust*1.6f+g_rng.range(-.3f,.3f),fallSpeed+g_rng.range(-.15f,.15f)),
                        tone,size,int(g_rng.range(3000.f,6000.f)));
            }
        } else if(c.cavern && !c.underwater) {
            for(int i=count(2.f*q,ms);i>0;--i)
                add(g,Mote,camera+V3(g_rng.range(-10.f,10.f),g_rng.range(-10.f,10.f),g_rng.range(-2.f,5.f)),
                    V3(g_rng.range(-.12f,.12f),g_rng.range(-.12f,.12f),g_rng.range(-.08f,.05f)),{.72f,.70f,.66f,1.f},.035f,
                    int(g_rng.range(4000.f,7000.f)));
        }
        // Breath in the cold: the traveler's own, every 2.6 s, while still or walking.
        if(t<.22f && !c.underwater) {
            g_breathMs+=ms;
            if(g_breathMs>2600.f) {
                g_breathMs=0.f;
                const auto mouth=g.m_player->sightPosition();
                const float yaw=self.rotation[2]*.0174533f;
                const V3 ahead(-std::sin(yaw),std::cos(yaw),0.f);
                const V3 m=at(mouth)+ahead*.45f-V3(0.f,0.f,.15f);
                for(int k=0;k<3;++k)
                    add(g,Breath,m+ahead*(.12f*k),ahead*g_rng.range(.5f,.9f)+V3(0.f,0.f,.25f),{.95f,.97f,1.f,1.f},
                        .16f+.05f*k,int(g_rng.range(1100.f,1500.f)));
            }
        }
    }

    // Leaves loosed from the canopy overhead.
    if(open) {
        for(int i=count(2.5f*q,ms);i>0;--i) {
            const int x=int(std::floor(camera[0]+g_rng.range(-11.f,11.f))),y=int(std::floor(camera[1]+g_rng.range(-11.f,11.f)));
            const int z0=int(camera[2]);
            for(int z=z0-3;z<z0+16;++z) {
                const Block b=w.getBlock(x,y,z,nullptr);
                if(b.blockType()!=BlockLeaves) continue;
                if(w.getBlock(x,y,z-1,nullptr).blockType()!=BlockAir) break;
                Particle leaf;
                leaf.type=ParticleLeaf; leaf.age=0;
                leaf.position=plasma::Vector<3,Fixed>(Fixed(float(x)+g_rng.unit()),Fixed(float(y)+g_rng.unit()),Fixed(float(z)-.1f));
                leaf.velocity=V3(g_rng.range(-.8f,.8f),g_rng.range(-.8f,.8f),-g_rng.range(.6f,1.2f));
                leaf.spin=V3(g_rng.range(-5.f,5.f),g_rng.range(-5.f,5.f),g_rng.range(-5.f,5.f));
                leaf.color=plasma::Vector<4,float>(b.color[0]/255.f,b.color[1]/255.f,b.color[2]/255.f,1.f);
                leaf.size=.32f; leaf.lifetime=9000; leaf.collidesWithBlocks=true; leaf.matrix.identity();
                g.m_particles.push_front(leaf);
                break;
            }
        }
    }

    // Heat haze and embers over lava (red water) near the traveler.
    for(int i=count(6.f*q,ms);i>0;--i) {
        const int x=int(std::floor(camera[0]+g_rng.range(-18.f,18.f))),y=int(std::floor(camera[1]+g_rng.range(-18.f,18.f)));
        Block hit;
        const float top=groundBelow(x,y,int(camera[2])+6,18,&hit);
        if(top<-1e8f || hit.blockType()!=BlockWater || hit.color[0]<150 || hit.color[2]>90 || hit.color[1]>140) continue;
        const V3 p(float(x)+g_rng.unit(),float(y)+g_rng.unit(),top+.2f);
        add(g,Haze,p,V3(0.f,0.f,g_rng.range(.9f,1.5f)),{1.f,.72f,.45f,1.f},g_rng.range(.9f,1.4f),int(g_rng.range(1200.f,1900.f)));
        if(g_rng.unit()<.35f)
            add(g,Ember,p,V3(g_rng.range(-.3f,.3f),g_rng.range(-.3f,.3f),g_rng.range(1.5f,3.f)),{1.f,.5f,.12f,4.f},.08f,
                int(g_rng.range(900.f,1600.f)));
    }
}

// Draws one of the kinds above (the render's particle loop calls this first); false: not ours.
bool draw(GameController &g,const Particle &p,const plasma::Matrix<float> &view,const plasma::Vector<4,float> &tint)
{
    if(!kind(p.type)) return false;
    if(p.age<0) return true; // 2.2.19: it waits its turn (later(), bolt()), unseen
    const float t=std::clamp(float(p.age)/float((std::max)(1,p.lifetime)),0.f,1.f);
    float size=p.size,alpha=1.f;
    plasma::Vector<4,float> color=p.color;
    bool lit=color[3]<=1.f;
    switch(p.type) {
    case Smoke: size*=1.f+2.4f*t; alpha=.34f*std::pow(std::sin(3.14159f*t),.8f)*(1.f-.4f*t); break;
    case Ember: {
        const float flick=.75f+.25f*std::sin(p.age*.031f+p.rotation[2]);
        size*=(1.f-.55f*t)*flick; alpha=1.f-t*t;
        color[1]*=1.f-.45f*t; color[2]*=1.f-.6f*t;
        break;
    }
    case Spark: size*=1.f-.6f*t; alpha=1.f-t*t*t; break;
    case Dust: size*=1.f+1.6f*t; alpha=.42f*(1.f-t)*(1.f-t); break;
    case Splash: size*=1.f-.4f*t; alpha=.75f*(1.f-t); break;
    case Haze: alpha=.09f*std::sin(3.14159f*t); break;
    case Mote: alpha=(lit?.75f:.9f)*std::sin(3.14159f*t); break;
    case Breath: size*=1.f+2.2f*t; alpha=.20f*std::sin(3.14159f*t); break;
    case Ring: alpha=.55f*(1.f-t); break;
    // 2.2.18: the spell impacts.
    // 2.2.19 (RENDER C): the flash grows to 2.6x (was 3.2x) at .75 (was .9); see the camera fade below.
    case Flash: size*=1.f+1.6f*t; alpha=.75f*(1.f-t)*(1.f-t); break;
    case Scorch: alpha=.62f*(1.f-t*t*t*t); break;
    case Shock: alpha=.75f*std::pow(1.f-t,1.5f); break;
    case Steam: size*=1.f+2.6f*t; alpha=.30f*std::sin(3.14159f*t); break;
    case Arc: alpha=(std::sin(p.age*.09f+p.rotation[2])>-.2f?1.f:.25f)*(1.f-t); size*=1.f-.4f*t; break;
    // 2.2.19: the schools' impacts.
    case Crown: alpha=.8f*(1.f-t*t); break;
    case Shard: alpha=1.f-t*t*t*t; break;
    case Crack: alpha=.75f*(1.f-t*t*t); break;
    case Bolt: alpha=(std::sin(p.age*.21f+p.rotation[2])>-.35f?1.f:.15f)*(1.f-t*t); break;
    case Ripple: alpha=.5f*(1.f-t); break;
    case Droplet: alpha=.85f*(1.f-t*t); break;
    default: break;
    }
    // 2.2.19 (RENDER C, white flashes): a self-lit effect drawn round the camera (a spell bursting on the
    // wall behind the traveler, a blast at the camera, a flash a few blocks across) filled the whole screen
    // with its near-white core for a quarter of a second. Every effect fades out as the camera comes
    // within its own size of it (fully gone inside half its size plus .3 block). Flat marks on the ground
    // (rings, shockwaves, scorches) and the thin arcs keep their look.
    if(p.type!=Shock && p.type!=Scorch && p.type!=Ring && p.type!=Arc && p.type!=Crack && p.type!=Ripple && p.type!=Bolt) {
        const V3 gap(float(p.position[0]-g.m_cameraPosition[0]),float(p.position[1]-g.m_cameraPosition[1]),
                     float(p.position[2]-g.m_cameraPosition[2]));
        const float d=std::sqrt(gap[0]*gap[0]+gap[1]*gap[1]+gap[2]*gap[2]);
        const float inner=.5f*size+.3f,outer=1.2f*size+1.2f;
        if(d<outer) alpha*=std::clamp((d-inner)/(outer-inner),0.f,1.f);
    }
    if(alpha<=.004f || size<=.001f) return true;
    if(lit) {
        const float light=std::clamp(g.m_world.cubeLight(int(p.position[0]),int(p.position[1]),int(p.position[2]),0,0)/255.f,.25f,1.f);
        color[3]=light;
    }
    const V3 drawn(float(p.position[0]+g.m_drawOriginX),float(p.position[1]+g.m_drawOriginY),float(p.position[2]));
    g.m_shader->setAlpha(alpha);
    if(lit) g.m_shader->setMaterialColor(color*tint);
    else {
        // Self-lit: a material alpha this high saturates the vertex lighting at its cap by day and by
        // night alike (the shader multiplies the sun and ambient by it), so the colour shows whole.
        g.m_shader->setMaterialColor(plasma::Vector<4,float>(color[0]*tint[0],color[1]*tint[1],color[2]*tint[2],14.f));
    }
    auto cube=[&](float x,float y,float z,float sx,float sy,float sz,float yaw) {
        plasma::Matrix<float> m; m.identity();
        m.translate(drawn[0]+x,drawn[1]+y,drawn[2]+z);
        m.rotateZ(yaw);
        m.scale(sx,sy,sz);
        m.translate(-.5f,-.5f,-.5f);
        g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
        g.m_cubeSprite->draw();
    };
    if(p.type==Ring) {
        const float r=.12f+.42f*t,w=.035f;
        cube(0.f,r,0.f,2.f*r,w,.02f,0.f); cube(0.f,-r,0.f,2.f*r,w,.02f,0.f);
        cube(r,0.f,0.f,w,2.f*r,.02f,0.f); cube(-r,0.f,0.f,w,2.f*r,.02f,0.f);
    } else if(p.type==Shock) {
        // A blast's ring: twelve thin pieces round a circle that widens to the burst's reach (size).
        const float r=.3f+size*std::sqrt(t),w=.10f*(1.f-t)+.03f;
        for(int k=0;k<12;++k) {
            const float a=float(k)*.5235988f;
            cube(std::cos(a)*r,std::sin(a)*r,.05f,w,r*.56f,.05f,a*57.29578f);
        }
    } else if(p.type==Scorch) {
        // A mark on the ground (or, turned upright, on a wall): a dark square and a darker core turned 45.
        for(int k=0;k<2;++k) {
            plasma::Matrix<float> m; m.identity();
            m.translate(drawn[0],drawn[1],drawn[2]);
            m.rotateZ(p.rotation[2]+(k?45.f:0.f));
            if(p.rotation[0]>45.f) m.rotateX(90.f);
            const float edge=k?size*.62f:size;
            m.scale(edge,edge,.02f);
            m.translate(-.5f,-.5f,-.5f);
            g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
            g.m_cubeSprite->draw();
        }
    } else if(p.type==Arc) {
        // A jagged spark: two thin segments at an angle.
        cube(0.f,0.f,0.f,size*.08f,size,size*.08f,p.rotation[2]);
        cube(size*.3f,size*.35f,size*.15f,size*.07f,size*.6f,size*.07f,p.rotation[2]+55.f);
    } else if(p.type==Haze) {
        const float bend=std::sin(t*6.f+p.rotation[2])*.25f;
        cube(bend,0.f,0.f,size*(.6f+.6f*t),size*.35f,size*.08f,p.rotation[2]+t*60.f);
        cube(-bend,.1f,.25f,size*(.5f+.5f*t),size*.3f,size*.07f,p.rotation[2]-t*45.f);
    } else if(p.type==Crown) {
        // 2.2.19: a splash's crown: fourteen columns of water thrown up and out round a widening ring, each
        // with its drop at the tip, rising and collapsing.
        const float r=size*(.3f+.8f*std::sqrt(t)),h=size*(.2f+1.1f*std::sin(3.14159f*(std::min)(1.f,t*1.15f)));
        const float w=.05f+.05f*size*(1.f-t);
        for(int k=0;k<14;++k) {
            const float a=float(k)*.4487989f+p.rotation[2]*.0174533f;
            const float lean=.35f*h;
            cube(std::cos(a)*(r+lean*.5f),std::sin(a)*(r+lean*.5f),h*.5f,w,w,h,a*57.29578f);
            cube(std::cos(a)*(r+lean),std::sin(a)*(r+lean),h+w,w*1.6f,w*1.6f,w*1.6f,0.f);
        }
    } else if(p.type==Ripple) {
        // A wet ring spreading on the ground or the water (sixteen thin pieces).
        const float r=.15f+size*std::sqrt(t),w=.04f+.03f*(1.f-t);
        for(int k=0;k<16;++k) {
            const float a=float(k)*.3926991f;
            cube(std::cos(a)*r,std::sin(a)*r,0.f,w,r*.42f,.02f,a*57.29578f);
        }
    } else if(p.type==Crack) {
        // Cracks split into the ground (or, turned upright, a wall): five jagged rays of three pieces each.
        plasma::Matrix<float> base; base.identity();
        base.translate(drawn[0],drawn[1],drawn[2]);
        if(p.rotation[0]>45.f) { base.rotateZ(p.rotation[2]); base.rotateX(90.f); }
        const float seed=p.rotation[2]+float(p.lifetime%97);
        for(int k=0;k<5;++k) {
            const float a=(seed*1.3f+float(k)*72.f+std::sin(seed+float(k)*2.1f)*18.f)*.0174533f;
            const float len=size*(.55f+.25f*std::sin(seed*.7f+float(k)));
            float x=0.f,y=0.f;
            for(int j=0;j<3;++j) {
                const float seg=len/3.f*(1.f-.15f*float(j));
                const float turn=a+std::sin(seed*1.7f+float(k)*3.1f+float(j)*2.3f)*.45f;
                const float nx=x+std::cos(turn)*seg,ny=y+std::sin(turn)*seg;
                plasma::Matrix<float> m=base;
                m.translate((x+nx)*.5f,(y+ny)*.5f,0.f);
                m.rotateZ(turn*57.29578f);
                m.scale(seg*1.05f,(.06f+.05f*size)*(1.f-.3f*float(j)),.025f);
                m.translate(-.5f,-.5f,-.5f);
                g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
                g.m_cubeSprite->draw();
                x=nx; y=ny;
            }
        }
    } else if(p.type==Bolt) {
        // A lightning stroke from here to its startPosition: six pieces, jagged, re-forked every 45 ms.
        const V3 a=drawn;
        const V3 b(float(p.startPosition[0]+g.m_drawOriginX),float(p.startPosition[1]+g.m_drawOriginY),float(p.startPosition[2]));
        const V3 d=b-a;
        const float len=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
        if(len>.01f) {
            const V3 along=d*(1.f/len);
            V3 side(-along[1],along[0],0.f);
            const float sl=std::sqrt(side[0]*side[0]+side[1]*side[1]);
            side=sl>.01f?side*(1.f/sl):V3(1.f,0.f,0.f);
            const V3 up(along[1]*side[2]-along[2]*side[1],along[2]*side[0]-along[0]*side[2],along[0]*side[1]-along[1]*side[0]);
            const float phase=std::floor(float(p.age)/45.f);
            V3 prev=a;
            for(int k=1;k<=6;++k) {
                V3 pt=a+d*(float(k)/6.f);
                if(k<6) {
                    const float j1=std::sin(phase*12.9898f+float(k)*78.233f+p.rotation[2]),j2=std::sin(phase*39.346f+float(k)*11.135f+p.rotation[1]);
                    pt=pt+side*(j1*len*.11f)+up*(j2*len*.11f);
                }
                const V3 seg=pt-prev;
                const float sl2=std::sqrt(seg[0]*seg[0]+seg[1]*seg[1]+seg[2]*seg[2]);
                if(sl2>.001f) {
                    plasma::Matrix<float> m; m.identity();
                    m.translate((prev[0]+pt[0])*.5f,(prev[1]+pt[1])*.5f,(prev[2]+pt[2])*.5f);
                    m.rotateTowards(plasma::Vector<3,float>(0.f,1.f,0.f),seg*(1.f/sl2));
                    m.scale(size,sl2*1.08f,size);
                    m.translate(-.5f,-.5f,-.5f);
                    g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
                    g.m_cubeSprite->draw();
                }
                prev=pt;
            }
        }
    } else if(p.type==Shard || p.type==Droplet) {
        // A rock shard tumbles, longer than wide; a drop falls upright, a little drawn out.
        plasma::Matrix<float> m; m.identity();
        m.translate(drawn[0],drawn[1],drawn[2]);
        if(p.type==Shard) {
            m.rotate(p.rotation[2],0.f,0.f,1.f);
            m.rotate(p.rotation[1],0.f,1.f,0.f);
            m.rotate(p.rotation[0],1.f,0.f,0.f);
            m.scale(size*.75f,size*.55f,size*1.45f);
        } else {
            m.scale(size*.85f,size*.85f,size*1.3f);
        }
        m.translate(-.5f,-.5f,-.5f);
        g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
        g.m_cubeSprite->draw();
    } else {
        plasma::Matrix<float> m; m.identity();
        m.translate(drawn[0],drawn[1],drawn[2]);
        m.rotate(p.rotation[2],0.f,0.f,1.f);
        m.rotate(p.rotation[1],0.f,1.f,0.f);
        m.rotate(p.rotation[0],1.f,0.f,0.f);
        m.scale(size,size,size);
        m.translate(-.5f,-.5f,-.5f);
        g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
        g.m_cubeSprite->draw();
    }
    g.m_shader->setAlpha(1.f);
    g.m_shader->setMaterialColor({1,1,1,1});
    return true;
}
}
