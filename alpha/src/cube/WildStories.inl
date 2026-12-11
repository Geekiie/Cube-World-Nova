#include "cube/WildStories.h"
#include "cube/WollayOldVoices.h"
#include "cube/FoodWeb.h"
#include <map>
#include <vector>
// Small stories of the wild (2.2.39). Included at the end of WollayEcology.cpp, after RoadAmbush.inl,
// whose helpers (ground, towns, roads, the staged cart, the bandit's raise and sack) it shares.
// WildStories.h describes the tag and the four kinds; notes2239/ecosystem.md the design.
//
// Host only, revision-7 living worlds. Everything here is a runtime creature or a runtime block near a
// traveler: nothing is saved, nothing is simulated where nobody is, and a herd's place is a function of
// the clock alone, so a herd met again is where its walk has taken it. Rolls use hashes, never rand().
namespace cube { namespace wildstories {
namespace {
using SPos=plasma::Vector<3,Fixed>;
using SVec=plasma::Vector<3,float>;
constexpr long long IdBase=0x5753000000000000ll; // IdBase | kind << 32 | serial << 8 | member
constexpr unsigned Salt=0x77696c64u;              // "wild"
constexpr int MaxBodies=8, MaxStories=2;

bool hosted(World &w) { return !w.m_client && w.m_livingGeography && w.m_marketTerritories>=7; }
bool daylight(int ms) { return ms>=6*3600000 && ms<19*3600000; }
struct Body {
    SPos at;float yaw=0,width=1;int race=0;
    int ageMs=0,lifeMs=480000,awayMs=0,sendMs=0,crowMs=0;
    unsigned seed=0;long long crows=0;int crowCount=0;bool crowsDone=false;
};
struct HerdMark { long long first=0;int count=0;int lx=0,ly=0,day=0; };
struct Story {
    int kind=Skirmish;long long first=0;int count=0;unsigned seed=0;int level=1;
    SPos site,wagon;float hx=0,hy=1;
    int ageMs=0,phaseMs=0,awayMs=0;int phase=Fighting;bool over=false,paid=false,helped=false;
    ambush::Band cart;
    SPos last[8];bool alive[8]={};int race[8]={};float width[8]={},yaw[8]={};
};
struct Wanderer { int wildMs=0,roadMs=0,sinceFight=0,sinceCaravan=0; };
}
struct Country {
    std::vector<Body> bodies;
    std::vector<HerdMark> herds;
    std::vector<Story> stories;
    std::map<long long,Wanderer> wanderers;
    unsigned serial=0;
};
namespace {
Country &country(World &w) {
    if(!w.m_wildCountry)w.m_wildCountry=std::make_shared<Country>();
    return *w.m_wildCountry;
}
long long freshIds(World &w,int kind) {
    return IdBase|(static_cast<long long>(kind&15)<<32)|(static_cast<long long>(++country(w).serial&0xffffff)<<8);
}
float flat2(const SPos &a,const SPos &b) { const SVec d(a-b); return d[0]*d[0]+d[1]*d[1]; }
float yawTo(const SVec &d) { return float(std::atan2(double(-d[0]),double(d[1]))*57.2957795); }
// The nearest living traveler (any height) and its squared distance.
Creature *closestTraveler(World &w,const SPos &at,float &d2) {
    Creature *best=nullptr;d2=1e30f;
    for(const auto id:w.m_fieldTravelers) {
        auto *p=w.creatureByID(id);
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0) continue;
        const float d=SVec(p->m_entityData.position-at).squaredLength();
        if(d<d2){d2=d;best=p;}
    }
    return best;
}
// No roof, ledge or cavern ceiling over a surface spot: birds come down to it.
bool openSky(World &w,const SPos &at) {
    const auto *field=w.getField(int(at[0]),int(at[1]));
    if(!field || !field->m_size) return false;
    const int from=(std::max)(0,int(at[2])+3-field->m_baseZ);
    for(int i=from;i<field->m_size;++i) if(field->m_blocks[i].isSolid()) return false;
    return true;
}
// Natural open ground near height z: the standing height (one above the top block), else NoGround.
int footAt(World &w,int x,int y,int z,int span) {
    if(!w.getField(x,y)) return ambush::NoGround;
    const int top=ambush::groundTop(w,x,y,z+span,z-span);
    return top==ambush::NoGround?ambush::NoGround:top+1;
}
void halt(Creature &c) { c.clearPath(); c.m_entityData.acceleration={0,0,0}; c.m_entityData.binaryToggles.fastMovement=false; }
void walkTo(Creature &c,World &w,const SPos &goal,int ms,ServerUpdates &out,bool run) {
    if(!c.m_path.empty() && flat2(c.m_pathGoal,goal)>9.f) c.clearPath();
    WalkPathBehavior walker(1.2f);walker.m_timer=0;walker.m_path.push_back(goal);walker.Update(&c,&w,ms,&out);
    c.m_entityData.binaryToggles.fastMovement=run;
}
// A creature that has walked off out of the story leaves the world once no traveler is close enough
// to see it vanish.
void retireUnseen(World &w,Creature &c,float reach) {
    float d2;closestTraveler(w,c.m_entityData.position,d2);
    if(d2>reach*reach) c.m_despawnDistance=1.f;
}
Creature *rise(World &w,long long id,int race,int level,const SPos &ground,int t,int hostility,const char *name,
               float hpScale,int classType=ClassNone) {
    if(auto *old=w.creatureByID(id)) return old;
    Spawn s;s.race=race;s.level=level;s.hostilityType=hostility;s.classType=(unsigned char)classType;
    fillAppearance(s.race,s.appearance,nullptr);
    if(classType!=ClassNone) w.equip(&s,false);
    auto *c=new Creature(id);c->reset();
    auto &d=c->m_entityData;
    d.race=s.race;d.classType=s.classType;d.specialization=s.specialization;d.appearance=s.appearance;
    d.equipment=s.equipment;d.multipliers=s.multipliers;d.multipliers.hp*=hpScale;
    d.level=level;d.hostilityType=hostility;d.rarity=0;
    d.questZone={-1,-1,t};
    d.position=ground;d.position[2]+=Fixed(d.appearance.size[2]*.5f+.05f);d.origin=d.position;
    d.spawnSlot={int(ground[0])/256,int(ground[1])/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
    strncpy_s(d.name,name,_TRUNCATE);
    d.hp=c->maxHP();
    c->m_despawnDistance=110.f;
    w.m_creatures[id]=c;
    return c;
}

// --------------------------------------------------------------------------------------------
// Remains: a body on the ground for a few minutes, visited by crows by day.
// --------------------------------------------------------------------------------------------
bool carrion(int race) {
    switch(race) {
    case RaceWolf:case RacePanther:case RaceHorse:case RaceCow:case RaceSheep:case RacePig:case RaceCrocodile:return true;
    default:break;
    }
    using namespace ecology;
    return (animalFood(race)&(HareFood|SquirrelFood|MoleFood|RunnerFood|FrogFood|SpitterFood|DuckbillFood))!=0;
}
void leaveBody(World &w,const SPos &where,float yaw,float width,int race,unsigned seed) {
    // Patch 713 (the player, 2026-12-08: "Wolfs don't fully disentegrate into voxels either. Box parts are left and
    // blood is out which is weird. Fix that for any and all enemies that're dying like that. They're just supposed
    // to fizzle into all of their individual voxels"): an animal that fell in a wild hunt or a skirmish left its
    // body on its side over two dark red slabs for some minutes, for the crows. Nothing leaves a body any more:
    // whatever dies breaks into its voxels and that is all (the crows that came for a body do not come).
    (void)w;(void)where;(void)yaw;(void)width;(void)race;(void)seed;
    return;
#if 0
    if(!carrion(race)) return;
    const int x=int(where[0]),y=int(where[1]);
    const int foot=footAt(w,x,y,int(where[2]),4);
    if(foot==ambush::NoGround) return;
    auto &list=country(w).bodies;
    for(const auto &b:list) if(flat2(b.at,where)<2.25f) return;
    if(int(list.size())>=MaxBodies) {
        for(int i=0;i<list[0].crowCount;++i)
            if(auto *c=w.creatureByID(list[0].crows+i)) c->m_entityData.questZone[2]=rephase(c->m_entityData.questZone[2],Leaving);
        list.erase(list.begin());
    }
    Body b;
    b.at=SPos(where[0],where[1],Fixed(foot));b.yaw=yaw;b.width=(std::clamp)(width,.4f,2.6f);b.race=race;b.seed=seed;
    b.lifeMs=width>1.3f?600000:420000;
    list.push_back(b);
#endif
}
void sendBody(const Body &b,ServerUpdates &out) {
    ServerUpdates::ParticlePacket p;
    p.type=Remains;p.count=1;p.spread=0;p.size=b.width;p.position=b.at;
    p.acceleration={b.yaw,float(b.race),(std::min)(1.f,float(b.ageMs)/float(b.lifeMs))};
    p.color={1.f,1.f,1.f,1.f};
    out.particles.push_back(p);
}

// A crow: drops out of the sky beside the body, picks at it, scatters up into a circle when a
// traveler walks up, comes back down once the traveler moves off, and leaves at dusk or when the
// body is bare. Struck, it leaves for good.
class Pick final : public Behavior {
public:
    Pick(const SPos &body,int place,unsigned key):at(body),slot(place),seed(key) {}
    Behavior *clone() override { return new Pick(at,slot,seed); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        if(!out || w->m_client) return true;
        elapsed+=ms;
        if(elapsed<100) return true;
        const int dt=elapsed;elapsed=0;
        auto &e=c->m_entityData;
        int phase=phaseOf(e.questZone[2]);
        if(!c->m_aggro.empty() && phase!=Leaving) {phase=Leaving;e.questZone[2]=rephase(e.questZone[2],Leaving);caw(*c,*out);}
        if(e.currentAbility==AbilityBite && e.timeSinceAbility>520) e.currentAbility=AbilityNone;
        if(phase==Leaving) {
            if(e.currentAbility==AbilityBite) e.currentAbility=AbilityNone;
            SVec away(e.position-at);away[2]=0;
            if(away.squaredLength()<.01f) away=SVec(1,0,0);
            away.normalize();
            ecology::steerBird(*c,SVec(away[0]*6.f,away[1]*6.f,2.6f),dt);
            retireUnseen(*w,*c,56.f);
            return true;
        }
        float d2;closestTraveler(*w,at,d2);
        if(d2<9.f*9.f) {
            if(phase!=Alarmed) {phase=Alarmed;e.questZone[2]=rephase(e.questZone[2],Alarmed);caw(*c,*out);landed=false;}
            calmMs=0;
        } else if(phase==Alarmed) {
            calmMs=d2>15.f*15.f?calmMs+dt:0;
            if(calmMs>6500) {phase=Calm;e.questZone[2]=rephase(e.questZone[2],Calm);}
        }
        if(phase==Alarmed) {
            if(e.currentAbility==AbilityBite) e.currentAbility=AbilityNone;
            orbit+=dt*(.0009f+.0002f*float(slot));
            const SPos goal=at+SPos(Fixed(std::cos(orbit)*(6.f+slot)),Fixed(std::sin(orbit)*(6.f+slot)),Fixed(9.f+1.5f*slot));
            SVec to(goal-e.position);const float len=to.length();
            ecology::steerBird(*c,len>.05f?to*((std::min)(5.5f,len*1.4f)/len):SVec(0,0,0),dt);
            return true;
        }
        static const float ring[][2]={{1.15f,.35f},{-.9f,.85f},{.2f,-1.25f}};
        const float half=e.appearance.size[2]*.5f;
        const SPos spot=at+SPos(Fixed(ring[slot%3][0]),Fixed(ring[slot%3][1]),Fixed(half+.04f));
        SVec to(spot-e.position);const float len=to.length();
        if(!landed) {
            if(len<.45f) landed=true;
            else {
                ecology::steerBird(*c,to*((std::min)(5.5f,len*1.6f+.4f)/len),dt);
                return true;
            }
        }
        if(len>1.4f) {landed=false;return true;}
        e.velocity={0,0,0};e.acceleration={0,0,0};
        const SVec body(at-e.position);
        if(body[0]*body[0]+body[1]*body[1]>.01f) e.rotation[2]=yawTo(body);
        peckMs-=dt;
        if(peckMs<=0) {
            peckMs=1200+int(wollay::landHash(seed,unsigned(w->getClock()/1000),slot)%1900u);
            e.currentAbility=AbilityBite;e.timeSinceAbility=0;
        }
        return true;
    }
private:
    SPos at;int slot;unsigned seed;
    int elapsed=0,calmMs=0,peckMs=900;float orbit=0;bool landed=false;
    void caw(Creature &c,ServerUpdates &out) const {
        ServerUpdates::SoundPacket s;s.position=SVec(c.m_entityData.position);s.sound=ecology::CrowVoice;
        s.volume=.42f;s.pitch=.94f+.05f*float(slot);out.sounds.push_back(s);
    }
};
void callCrows(World &w,Body &b,const SPos &from,ServerUpdates &out) {
    const int count=b.width>1.3f?3:2;
    b.crows=freshIds(w,Scavenging);
    const int level=(std::max)(1,wollay::encounterLevel(w.m_generationSeed,int(b.at[0]),int(b.at[1]),b.seed>>5,
                                                       w.m_compactSettlements,w.m_livingGeography)-2);
    // They come in over the body from the far side of the traveler, already low enough to be seen.
    SVec in(b.at-from);in[2]=0;
    if(in.squaredLength()<.01f) in=SVec(0,1,0);
    in.normalize();
    for(int i=0;i<count;++i) {
        const float a=std::atan2(in[1],in[0])+(float(i)-1.f)*.45f;
        SPos start=b.at+SPos(Fixed(std::cos(a)*24.f),Fixed(std::sin(a)*24.f),Fixed(14.f+2.f*i));
        for(int lift=0;lift<16 && w.getBlock(int(start[0]),int(start[1]),int(start[2]),nullptr).isSolid();++lift) start[2]+=Fixed(2);
        auto *c=rise(w,b.crows+i,RaceCrow,level,start,tag(Scavenging,Crow,Calm,int(b.seed>>(i*3))&31),HostilityEnemy,"Carrion Crow",1.f);
        c->m_entityData.position=start;c->m_entityData.origin=start;
        c->m_entityData.appearance.appearanceFlags|=1<<AppearanceFlagFlying;
        delete c->m_behavior;c->m_behavior=new Pick(b.at,i,b.seed^unsigned(i*977));
    }
    b.crowCount=count;
    ServerUpdates::SoundPacket s;s.position=SVec(b.at+SPos(0,0,Fixed(10)));s.sound=ecology::CrowVoice;
    s.volume=.38f;s.pitch=.9f;out.sounds.push_back(s);
}
void sendCrowsOff(World &w,Body &b) {
    for(int i=0;i<b.crowCount;++i)
        if(auto *c=w.creatureByID(b.crows+i)) if(c->m_entityData.hp>0)
            c->m_entityData.questZone[2]=rephase(c->m_entityData.questZone[2],Leaving);
    b.crowsDone=true;
}
void tendBodies(World &w,ServerUpdates &out) {
    auto &list=country(w).bodies;
    for(size_t i=0;i<list.size();) {
        auto &b=list[i];
        b.ageMs+=500;
        float d2;Creature *seer=closestTraveler(w,b.at,d2);
        b.awayMs=d2>160.f*160.f?b.awayMs+500:0;
        if(b.ageMs>=b.lifeMs || b.awayMs>90000) {
            sendCrowsOff(w,b);list.erase(list.begin()+long(i));continue;
        }
        const float age=float(b.ageMs)/float(b.lifeMs);
        if(d2<150.f*150.f && (b.sendMs-=500)<=0) {b.sendMs=3500;sendBody(b,out);}
        if(!b.crowCount && !b.crowsDone && seer && daylight(w.m_time) && age>.05f && age<.72f &&
           d2<110.f*110.f && d2>16.f*16.f && openSky(w,b.at)) {
            b.crowMs+=500;
            if(b.crowMs>=24000+int(b.seed%20000u)) callCrows(w,b,seer->m_entityData.position,out);
        }
        if(b.crowCount && !b.crowsDone && (age>.8f || !daylight(w.m_time))) sendCrowsOff(w,b);
        ++i;
    }
}

// --------------------------------------------------------------------------------------------
// Herds: seasonal lanes across a land (2,048 blocks).
// --------------------------------------------------------------------------------------------
constexpr int Land=2048, LaneSpan=1500, PassMinutes=240, GrazeBeats=11;
struct Passage { bool on=false;float t=0,x=0,y=0,yaw=0,pace=1;int day=0;unsigned key=0; };
unsigned laneKey(unsigned seed,int lx,int ly) { return wollay::landHash(seed^0x68657264u,lx,ly); }
bool laneExists(unsigned seed,int lx,int ly) { return lx>=0 && ly>=0 && lx<BlocksPerWorld/Land && ly<BlocksPerWorld/Land && laneKey(seed,lx,ly)%3u==0; }
// The herd's center at this moment, if it is on its lane. Spring herds walk north (-y, the map's
// north) and autumn herds back south, each lane leaning its own way; a herd covers its lane in four
// game hours (about 25 real minutes) and slows to graze about eleven times on the way.
Passage passage(unsigned seed,int lx,int ly,int day,int time) {
    Passage p;
    if(!laneExists(seed,lx,ly) || day<sky::QuietOpeningDays+2) return p;
    const auto season=sky::at(seed,day,time).season;
    if(season!=sky::Season::Spring && season!=sky::Season::Autumn) return p;
    const unsigned h=laneKey(seed,lx,ly);
    const int inSeason=int((unsigned(day)+((seed>>4)&31u))%8u);
    const int first=int((h>>5)%8u);
    if(inSeason!=first && inSeason!=(first+4)%8) return p;
    const float start=float(7*60+int(((h>>9)+unsigned(inSeason)*37u)%300u));
    const float t=(float(time)/60000.f-start)/float(PassMinutes);
    if(t<0.f || t>=1.f) return p;
    const float k=6.2831853f*float(GrazeBeats);
    const float walked=t-.85f*std::sin(k*t)/k;
    const float s=season==sky::Season::Spring?walked:1.f-walked;
    p.pace=1.f-.85f*std::cos(k*t);
    const float lean=(float(int((h>>20)%91u))-45.f)*.0174532925f;
    const float direction=season==sky::Season::Spring?1.f:-1.f;
    const float dx=std::sin(lean),dy=-std::cos(lean);
    const float bendSign=(h&1u)?1.f:-1.f;
    const float cx=float(lx*Land+Land/2+int((h>>4)%601u)-300),cy=float(ly*Land+Land/2+int((h>>14)%601u)-300);
    const float along=(s-.5f)*float(LaneSpan),bend=bendSign*110.f*std::sin(3.14159265f*s);
    p.x=cx+along*dx-bend*dy;p.y=cy+along*dy+bend*dx;
    const float vAlong=float(LaneSpan),vBend=bendSign*110.f*3.14159265f*std::cos(3.14159265f*s);
    p.yaw=yawTo(SVec(direction*(vAlong*dx-vBend*dy),direction*(vAlong*dy+vBend*dx),0));
    p.on=true;p.t=t;p.day=day;p.key=h;
    return p;
}
long long herdIds(int lx,int ly,int day) {
    // 13 bits for each of the world's 8,192 lands per axis, 14 for the season day, four for a member.
    return IdBase|(15ll<<44)|(static_cast<long long>(lx&8191)<<31)|(static_cast<long long>(ly&8191)<<18)|
           (static_cast<long long>(day&16383)<<4);
}
struct HerdShape { int count;bool deer; };
HerdShape herdShape(unsigned h,bool wet) { return {5+int((h>>24)%5u),wet}; }
// A member's place in the loose column: the leader in front, pairs behind, calves tucked inside.
void herdPlace(unsigned h,int i,float &side,float &back) {
    const unsigned k=wollay::landHash(h,i,0x706c6163u);
    back=i?2.6f+1.9f*float((i+1)/2)+float(k%100u)*.012f:0.f;
    side=i?((i&1)?1.f:-1.f)*(1.2f+float((k>>8)%100u)*.022f):0.f;
}
class Drift final : public Behavior {
public:
    Drift(int landX,int landY,int day,int member,int size,float s,float b,bool redDeer):lx(landX),ly(landY),born(day),i(member),count(size),side(s),back(b),deer(redDeer) {}
    Behavior *clone() override { return new Drift(lx,ly,born,i,count,side,back,deer); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        if(!out || w->m_client) return true;
        elapsed+=ms;
        if(elapsed<320) return true;
        const int dt=elapsed;elapsed=0;
        auto &e=c->m_entityData;
        const auto p=passage(unsigned(w->m_generationSeed),lx,ly,w->m_day,w->m_time);
        float d2;Creature *seer=closestTraveler(*w,e.position,d2);
        // An animal that saw the threat can turn its neighbors. An echo cannot keep a herd running.
        directAlarm=(std::max)(0,directAlarm-dt);
        Creature *threat=c->m_opponentId?w->creatureByID(c->m_opponentId):nullptr;
        if(!threat || threat->m_entityData.hp<=0 || !w->interactionLine(c->sightPosition(),threat->sightPosition(),20.f))
            threat=seer && d2<12.f*12.f && w->interactionLine(c->sightPosition(),seer->sightPosition(),12.f)?seer:nullptr;
        bool scared=threat!=nullptr;
        if(threat) {
            const SVec away(e.position-threat->m_entityData.position);
            if(away[0] || away[1])c->m_wildEscapeYaw=std::atan2(away[1],away[0]);
            directAlarm=1200;
        } else if(seer && d2<48.f*48.f) {
            const long long first=c->m_id-i;
            for(int j=0;j<count && !scared;++j) {
                auto *mate=j==i?nullptr:w->creatureByID(first+j);
                if(!mate || !mate->m_wildRunning || mate->m_entityData.hp<=0 ||
                   SVec(mate->m_entityData.position-e.position).squaredLength()>=14.f*14.f)continue;
                const auto *witness=dynamic_cast<const Drift*>(mate->m_behavior);
                if(witness && witness->directAlarm>0 && w->interactionLine(c->sightPosition(),mate->sightPosition(),14.f)) {
                    c->m_wildEscapeYaw=mate->m_wildEscapeYaw;scared=true;
                }
            }
        }
        if(scared) {
            calmMs=0;ecology::fleeMeadow(*w,*c,dt,*out);
            return true;
        }
        if(c->m_wildRunning) {
            calmMs+=dt;
            if(calmMs<2600) {ecology::fleeMeadow(*w,*c,dt,*out);return true;}
            c->m_wildRunning=false;c->clearPath();e.binaryToggles.fastMovement=false;
        }
        if(!p.on || p.day!=born) {
            // The lane is walked. The herd goes on over the next rise and is gone.
            e.questZone[2]=rephase(e.questZone[2],Leaving);
            const float a=e.rotation[2]*.0174532925f;
            walkTo(*c,*w,e.position+SPos(Fixed(-std::sin(a)*10.f),Fixed(std::cos(a)*10.f),Fixed(0)),dt,*out,false);
            retireUnseen(*w,*c,64.f);
            return true;
        }
        const float a=p.yaw*.0174532925f,fx=-std::sin(a),fy=std::cos(a);
        // Grazing beats loosen the column; each animal drifts to its own patch.
        const unsigned beat=unsigned(w->getClock()/13000)+unsigned(i*7);
        const float mill=p.pace<.5f?1.f:0.f;
        const float jx=mill*(float(int(wollay::landHash(beat,i,0x67727a)%5u))-2.f);
        const float jy=mill*(float(int(wollay::landHash(beat,i,0x67727b)%5u))-2.f);
        const float gx=p.x-fx*back+fy*side+jx,gy=p.y-fy*back-fx*side+jy;
        const int foot=footAt(*w,int(gx),int(gy),int(e.position[2]-Fixed(e.appearance.size[2]*.5f)),5);
        if(foot==ambush::NoGround) {halt(*c);return true;}
        const SPos goal(Fixed(gx)+.5f,Fixed(gy)+.5f,Fixed(foot));
        const float gap=std::sqrt(flat2(goal,e.position));
        if(gap<1.4f) {
            halt(*c);
            if(p.pace>.6f) e.rotation[2]=p.yaw;
        } else walkTo(*c,*w,goal,dt,*out,gap>9.f);
        // An actual stride leaves the next mark. Animals turning in place do not stamp a trail.
        if(i<3 && seer && d2<56.f*56.f) {
            const auto &where=e.position;
            if(!haveFoot) { lastFoot=where;haveFoot=true; }
            if(flat2(where,lastFoot)>=2.25f && (printMs-=dt)<=0) {
                lastFoot=where;printMs=530+95*i;leftFoot=!leftFoot;
                const float angle=e.rotation[2]*.0174532925f;
                const float side=leftFoot?-.19f:.19f;
                SPos at=where+SPos(Fixed(side*std::cos(angle)),Fixed(side*std::sin(angle)),Fixed(0));
                const int x=int(at[0]),y=int(at[1]);
                const int sole=footAt(*w,x,y,int(e.position[2]-Fixed(e.appearance.size[2]*.5f)),2);
                if(sole!=ambush::NoGround) {
                    const auto ground=w->getBlock(x,y,sole-1,nullptr);
                    const auto above=w->getBlock(x,y,sole,nullptr).blockType();
                    const auto skyNow=sky::at(unsigned(w->m_generationSeed),w->m_day,w->m_time);
                    const float rain=sky::rainfall(skyNow,unsigned(w->m_generationSeed),x,y);
                    const int life=herd_tracks::lasting(ground.blockType(),above,rain);
                    if(life && !ground.isInterior()) {
                        ServerUpdates::ParticlePacket mark;
                        mark.type=herd_tracks::Hoof;mark.count=1;mark.spread=0;
                        at[2]=Fixed(sole)+.021f;mark.position=at;
                        mark.acceleration={e.rotation[2],deer?1.f:2.f,float(life)};
                        mark.size=deer?.27f:.32f;
                        mark.color=ground.blockType()==BlockSnow?plasma::Vector<4,float>(.47f,.57f,.65f,1.f):
                            ground.blockType()==BlockSand?plasma::Vector<4,float>(.53f,.43f,.29f,1.f):plasma::Vector<4,float>(.31f,.26f,.19f,1.f);
                        out->particles.push_back(mark);
                    }
                }
            }
        }
        return true;
    }
private:
    int lx,ly,born,i,count;
    float side,back;
    bool deer,haveFoot=false,leftFoot=false;
    SPos lastFoot;
    int elapsed=0,calmMs=0,printMs=0,directAlarm=0;
};
void raiseHerd(World &w,int lx,int ly,const Passage &p) {
    const int x=int(p.x),y=int(p.y);
    const auto *field=w.getField(x,y);
    if(!field || ambush::inTown(w,x,y)) return;
    const int center=footAt(w,x,y,field->m_groundZ,14);
    if(center==ambush::NoGround) return;
    const auto home=wollay::landAt(w.m_generationSeed,lx*Land+Land/2,ly*Land+Land/2,w.m_compactSettlements,w.m_livingGeography);
    const bool deer=home.biome==wollay::Swamp || home.biome==wollay::Mushroom ||
        (home.biome==wollay::Native && (p.key&3u)!=0);
    const auto shape=herdShape(p.key,deer);
    const long long first=herdIds(lx,ly,p.day);
    const int level=(std::max)(1,wollay::encounterLevel(w.m_generationSeed,x,y,p.key>>7,w.m_compactSettlements,w.m_livingGeography)-1);
    const float a=p.yaw*.0174532925f,fx=-std::sin(a),fy=std::cos(a);
    int raised=0;
    for(int i=0;i<shape.count;++i) {
        float side,back;herdPlace(p.key,i,side,back);
        const int mx=int(p.x-fx*back+fy*side),my=int(p.y-fy*back-fx*side);
        if(w.creatureByID(first+i)) {++raised;continue;} // still walking from an earlier sighting
        const int foot=footAt(w,mx,my,center,6);
        if(foot==ambush::NoGround) continue;
        const bool calf=i>=3 && ((wollay::landHash(p.key,i,0x63616c66u)%3u)==0);
        const bool hart=shape.deer && i==0;
        const char *name=shape.deer?(hart?"Red Hart":calf?"Fawn":"Red Hind"):(calf?"Foal":"Wild Horse");
        auto *c=rise(w,first+i,RaceHorse,calf?(std::max)(1,level-2):level,SPos(Fixed(mx)+.5f,Fixed(my)+.5f,Fixed(foot)),
                     tag(Herd,calf?Calf:Grazer,Calm,i),HostilityEnemy,name,1.f);
        auto &body=c->m_entityData.appearance;
        const auto sole=c->m_entityData.position[2]-Fixed(body.size[2]*.5f);
        if(shape.deer) ecology::meadowBody(body,true,hart);
        else ecology::meadowBody(body,false,true);
        if(shape.deer && !hart && !calf) body.size*=1.22f;
        if(calf) body.size*=shape.deer?.8f:.66f;
        c->m_entityData.position[2]=sole+Fixed(body.size[2]*.5f);
        c->m_entityData.rotation[2]=p.yaw;
        c->m_despawnDistance=170.f;
        delete c->m_behavior;c->m_behavior=new Drift(lx,ly,p.day,i,shape.count,side,back,shape.deer);
        ++raised;
    }
    if(raised) country(w).herds.push_back({first,shape.count,lx,ly,p.day});
}
void tendHerds(World &w,const std::list<Creature *> &players) {
    auto &list=country(w).herds;
    for(size_t i=0;i<list.size();) {
        bool any=false;
        for(int j=0;j<list[i].count && !any;++j) any=w.creatureByID(list[i].first+j)!=nullptr;
        if(!any) {list.erase(list.begin()+long(i));continue;}
        ++i;
    }
    if((w.m_clock/500)%4) return; // every two seconds
    const unsigned seed=unsigned(w.m_generationSeed);
    for(auto *player:players) {
        if(!player || player->m_entityData.hp<=0 || player->m_entityData.hostilityType!=HostilityPlayer) continue;
        const auto &q=player->m_entityData.position;
        const int px=int(q[0]),py=int(q[1]);
        for(int lx=px/Land-1;lx<=px/Land+1;++lx) for(int ly=py/Land-1;ly<=py/Land+1;++ly) {
            const auto p=passage(seed,lx,ly,w.m_day,w.m_time);
            if(!p.on || p.t>.97f) continue;
            const float dx=p.x-float(px),dy=p.y-float(py),d2=dx*dx+dy*dy;
            // A herd comes into being at the edge of sight, never in the traveler's face.
            if(d2<70.f*70.f || d2>150.f*150.f) continue;
            bool known=false;
            for(const auto &h:list) known=known || (h.lx==lx && h.ly==ly && h.day==p.day);
            if(!known) raiseHerd(w,lx,ly,p);
        }
    }
}

// --------------------------------------------------------------------------------------------
// Fights: goblins and wolves in the wilds; a caravan and road bandits.
// --------------------------------------------------------------------------------------------
class Brawl final : public Behavior {
public:
    Brawl(long long firstId,int members,float blow):first(firstId),count(members),share(blow),fight(22.f) {}
    Behavior *clone() override { return new Brawl(first,count,share); }
    void post(const SPos &spot) { home=spot;hasHome=true; }
    void go(const SPos &spot) { goal=spot;hasGoal=true; }
    bool engaged() const { return turned; }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        if(!out || w->m_client) return true;
        auto &e=c->m_entityData;
        const int t=e.questZone[2],role=roleOf(t),phase=phaseOf(t);
        if(turned) return fight.Update(c,w,ms,out);
        // A traveler who walks into the fight or strikes into it takes an enemy's attention.
        if(e.hostilityType==HostilityEnemy && phase!=Leaving) {
            Creature *who=nullptr;
            for(const auto &a:c->m_aggro) {
                auto *p=w->creatureByID(a.first);
                if(p && p->m_entityData.hostilityType==HostilityPlayer && p->m_entityData.hp>0 && a.second>0.f){who=p;break;}
            }
            if(!who) {
                float d2;Creature *p=closestTraveler(*w,e.position,d2);
                const float reach=role==Wolf?10.f:12.f;
                if(p && d2<reach*reach) who=p;
            }
            if(who) {
                turned=true;
                for(auto it=c->m_aggro.begin();it!=c->m_aggro.end();) {
                    auto *o=w->creatureByID(it->first);
                    if(!o || o->m_entityData.hostilityType!=HostilityPlayer) it=c->m_aggro.erase(it); else ++it;
                }
                c->m_aggro[who->m_id]+=2.f;
                c->m_woodlandOpponent=0;
                if(e.currentAbility==AbilitySit) e.currentAbility=AbilityNone;
                halt(*c);
                return fight.Update(c,w,ms,out);
            }
        }
        elapsed+=ms;
        if(elapsed<150) return true;
        const int dt=elapsed;elapsed=0;
        // Blows between the two sides are the story's own; they leave no lasting feud behind.
        for(auto it=c->m_aggro.begin();it!=c->m_aggro.end();) {
            auto *o=w->creatureByID(it->first);
            if(!o || o->m_entityData.hostilityType!=HostilityPlayer) it=c->m_aggro.erase(it); else ++it;
        }
        if(phase==Fighting && role!=Master) return brawl(*c,*w,dt,*out);
        if(role==Master && phase==Fighting) {
            // The master keeps to the wagon and watches the fight.
            if(hasHome && flat2(home,e.position)>2.2f) walkTo(*c,*w,home,dt,*out,false);
            else {
                halt(*c);
                if(Creature *foe=nearestFoe(*c,*w)) e.rotation[2]=yawTo(SVec(foe->m_entityData.position-e.position));
            }
            return true;
        }
        if(phase==Robbed && role==Bandit && hasHome && !hasGoal) {
            if(flat2(home,e.position)>3.f) walkTo(*c,*w,home,dt,*out,false);
            else {halt(*c);e.rotation[2]=yawTo(SVec(home-e.position));}
            return true;
        }
        if(hasGoal) {
            if(flat2(goal,e.position)>2.5f) walkTo(*c,*w,goal,dt,*out,role==Master && phase==Robbed);
            else halt(*c);
            if(phase==Leaving || (role==Master && phase==Robbed)) retireUnseen(*w,*c,60.f);
            return true;
        }
        halt(*c);
        return true;
    }
private:
    long long first;int count;float share;
    CombatBehavior fight;
    bool turned=false,hasHome=false,hasGoal=false,landed=false;
    SPos home,goal;
    long long foeId=0;
    int elapsed=0,windup=-1,cooldown=0,plan=0,swings=0;

    bool sameStory(const Creature &o) const { return o.m_id>=first && o.m_id<first+count; }
    Creature *nearestFoe(const Creature &c,World &w) const {
        const int side=sideOf(roleOf(c.m_entityData.questZone[2]));
        Creature *best=nullptr;float score=1e30f;
        for(int j=0;j<count;++j) {
            auto *o=w.creatureByID(first+j);
            if(!o || o==&c || o->m_entityData.hp<=0) continue;
            const int r=roleOf(o->m_entityData.questZone[2]);
            if(sideOf(r)==side || phaseOf(o->m_entityData.questZone[2])==Leaving) continue;
            // Bandits go for the guards before the master.
            const float d=SVec(o->m_entityData.position-c.m_entityData.position).squaredLength()+(r==Master?900.f:0.f);
            if(d<score){score=d;best=o;}
        }
        return best;
    }
    bool brawl(Creature &c,World &w,int dt,ServerUpdates &out) {
        auto &e=c.m_entityData;
        Creature *foe=w.creatureByID(foeId);
        if(!foe || foe->m_entityData.hp<=0 || !sameStory(*foe) ||
           sideOf(roleOf(foe->m_entityData.questZone[2]))==sideOf(roleOf(e.questZone[2]))) {
            foe=nearestFoe(c,w);foeId=foe?foe->m_id:0;
        }
        if(!foe) {halt(c);windup=-1;return true;}
        const SVec delta(foe->m_entityData.position-e.position);
        const float gap=delta.length();
        const float reach=(std::clamp)(e.appearance.size[0]+foe->m_entityData.appearance.size[0]+.7f,1.9f,3.6f);
        const bool wolf=roleOf(e.questZone[2])==Wolf;
        if(windup>=0) {
            windup+=dt;
            if(!landed && windup>=330) {
                landed=true;
                if(gap<=reach+.5f && w.inRange(c.sightPosition(),foe->sightPosition(),true,reach+1.2f)) strike(c,*foe,w,delta,gap,out);
            }
            if(windup>=820) {windup=-1;cooldown=650+int(wollay::landHash(unsigned(c.m_id),++swings,0x626c77u)%1200u);}
            return true;
        }
        if(cooldown>0) {
            cooldown-=dt;
            if(gap>reach+1.6f) walkTo(c,w,foe->m_entityData.position,dt,out,gap>5.f);
            else {halt(c);if(delta[0]*delta[0]+delta[1]*delta[1]>.001f) e.rotation[2]=yawTo(delta);}
            return true;
        }
        if(gap<=reach && w.inRange(c.sightPosition(),foe->sightPosition(),true,reach+.7f)) {
            halt(c);
            if(delta[0]*delta[0]+delta[1]*delta[1]>.001f) e.rotation[2]=yawTo(delta);
            e.currentAbility=wolf?AbilityBite:(swings&1)?AbilityLeftSlash:AbilityRightSlash;
            e.timeSinceAbility=0;windup=0;landed=false;
            // The native contact of this swing is the story's own (World::attackCreature).
            c.m_woodlandOpponent=foe->m_id;c.m_woodlandStarted=static_cast<unsigned>(w.getClock());c.m_woodlandReleased=true;
            ServerUpdates::SoundPacket s;s.position=SVec(e.position);
            s.sound=wolf?SoundSwingSlow2:SoundSwing;s.volume=.3f;s.pitch=wolf?.76f:1.04f;out.sounds.push_back(s);
            return true;
        }
        plan-=dt;
        if(plan<=0 || c.m_path.empty()) {plan=450;walkTo(c,w,foe->m_entityData.position,dt,out,gap>5.f);}
        return true;
    }
    // A blow between two of the story's fighters. Living hostiles share one side (World::dungeonKin), so
    // the contact reserves this exact pair for its synchronous call, as a wild hunt's bite does.
    void strike(Creature &c,Creature &foe,World &w,const SVec &delta,float gap,ServerUpdates &out) const {
        const float damage=(std::max)(1.f,foe.maxHP()*share*(.85f+.3f*float(wollay::landHash(unsigned(c.m_id),swings,0x646d67u)%100u)*.01f));
        const auto mine=c.m_hunt;const long long theirs=foe.m_hunt.hunter;
        c.m_hunt.quarry=foe.m_id;c.m_hunt.windup=-1;c.m_hunt.biting=true;foe.m_hunt.hunter=c.m_id;
        std::set<Zone *> changed;
        w.attackCreature(&foe,&c,damage,false,false,0.f,foe.m_entityData.position,gap>.01f?delta*(1.f/gap):SVec(0,0,0),
                         &out,&changed,false,ecology::WildStroke,nullptr,true);
        c.m_hunt=mine;foe.m_hunt.hunter=theirs;
        for(auto *zone:changed){zone->m_modified=true;out.items.emplace_back(*zone);}
    }
};
Brawl *brawlOf(Creature *c) { return c?dynamic_cast<Brawl *>(c->m_behavior):nullptr; }


void setPhase(World &w,Story &s,int role,int phase) {
    for(int j=0;j<s.count;++j) if(auto *c=w.creatureByID(s.first+j)) {
        auto &q=c->m_entityData.questZone[2];
        if(c->m_entityData.hp>0 && actor(q) && (role<0 || roleOf(q)==role)) q=rephase(q,phase);
    }
}
SPos awayFrom(const SPos &at,const SPos &from,float reach) {
    SVec d(at-from);d[2]=0;
    if(d.squaredLength()<.01f) d=SVec(1,0,0);
    d.normalize();
    return at+SPos(d*reach);
}

bool fightSite(World &w,const Creature &p,unsigned h,SPos &a,SPos &b) {
    float hx,hy;ambush::heading(p,hx,hy);
    const int feet=ambush::feetOf(p);
    for(int k=0;k<10;++k) {
        const unsigned r=wollay::landHash(h,k,0x73697465u);
        const float turn=(float(int(r%121u))-60.f)*.0174532925f,reach=48.f+float((r>>8)%18u);
        const float dx=hx*std::cos(turn)-hy*std::sin(turn),dy=hx*std::sin(turn)+hy*std::cos(turn);
        const int x=int(p.m_entityData.position[0]+Fixed(dx*reach)),y=int(p.m_entityData.position[1]+Fixed(dy*reach));
        const int x2=x+int(std::lround(-dy*8.f)),y2=y+int(std::lround(dx*8.f));
        if(ambush::inTown(w,x,y) || ambush::inTown(w,x2,y2)) continue;
        const int f1=footAt(w,x,y,feet,10);
        if(f1==ambush::NoGround) continue;
        const int f2=footAt(w,x2,y2,f1,3);
        if(f2==ambush::NoGround) continue;
        a=SPos(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(f1));b=SPos(Fixed(x2)+.5f,Fixed(y2)+.5f,Fixed(f2));
        return true;
    }
    return false;
}
bool beginSkirmish(World &w,Creature &p,unsigned h) {
    SPos a,b;
    if(!fightSite(w,p,h,a,b)) return false;
    Story s;s.kind=Skirmish;s.seed=h;s.site=a;s.first=freshIds(w,Skirmish);
    const auto &q=p.m_entityData.position;
    s.level=std::clamp(wollay::encounterLevel(w.m_generationSeed,int(q[0]),int(q[1]),h>>11,w.m_compactSettlements,w.m_livingGeography),
                       (std::max)(1,int(p.m_entityData.level)-3),int(p.m_entityData.level)+1);
    const int goblins=2+int((h>>3)%2u),wolves=3;
    // The outcome is open: one side or the other has the edge in blows.
    const bool wolvesEdge=(h>>6)&1u;
    const float toWolf=wolvesEdge?.032f:.04f,toGoblin=wolvesEdge?.04f:.031f;
    static const char *const goblinNames[]={"Goblin Raider","Goblin Skulker","Goblin Scrapper"};
    for(int i=0;i<goblins+wolves;++i) {
        const bool wolf=i>=goblins;
        const unsigned k=wollay::landHash(h,i,0x6d656dbu);
        const SPos &anchor=wolf?b:a;
        int x=int(anchor[0])+int(k%5u)-2,y=int(anchor[1])+int((k>>4)%5u)-2;
        int foot=footAt(w,x,y,int(anchor[2]),3);
        if(foot==ambush::NoGround){x=int(anchor[0]);y=int(anchor[1]);foot=int(anchor[2]);}
        const int race=wolf?RaceWolf:((k>>9)&1u?RaceGoblinFemale:RaceGoblinMale);
        auto *c=rise(w,s.first+s.count,race,(std::max)(1,s.level-int((k>>11)&1u)),SPos(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(foot)),
                     tag(Skirmish,wolf?Wolf:Goblin,Fighting,int(k>>13)),HostilityEnemy,wolf?"Grey Wolf":goblinNames[k%3u],
                     wolf?1.4f:1.6f,wolf?ClassNone:ClassWarrior);
        delete c->m_behavior;c->m_behavior=new Brawl(s.first,goblins+wolves,wolf?toGoblin:toWolf);
        const SVec facing(SPos(wolf?a:b)-c->m_entityData.position);
        c->m_entityData.rotation[2]=yawTo(facing);
        ++s.count;
    }
    if(s.count<4) {
        for(int j=0;j<s.count;++j) if(auto *c=w.creatureByID(s.first+j)) c->m_despawnDistance=1.f;
        return false;
    }
    country(w).stories.push_back(s);
    return true;
}
// A country road ahead of the traveler: a road block on natural fill 40-70 blocks along its heading.
bool roadAhead(World &w,const Creature &p,float hx,float hy,SPos &at) {
    const int feet=ambush::feetOf(p);
    for(int reach=44;reach<=70;reach+=4) {
        const int bx=int(p.m_entityData.position[0]+Fixed(hx*float(reach))),by=int(p.m_entityData.position[1]+Fixed(hy*float(reach)));
        for(int u=-2;u<=2;++u) for(int v=-2;v<=2;++v) {
            const int x=bx+u,y=by+v;
            if(!w.getField(x,y) || ambush::inTown(w,x,y)) continue;
            for(int z=feet+8;z>=feet-8;--z) {
                const Block &b=w.getBlock(x,y,z,nullptr);
                if(!b.isSolid()) continue;
                if(b.blockType()!=BlockRoad || w.getBlock(x,y,z+1,nullptr).blockType()!=BlockAir) break;
                const Block &under=w.getBlock(x,y,z-1,nullptr);
                if(!under.isSolid() || under.blockType()==BlockBuilding || under.blockType()==BlockRoad || under.isInterior()) break;
                at=SPos(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z+1));
                return true;
            }
        }
    }
    return false;
}
bool beginCaravan(World &w,Creature &p,unsigned h,ServerUpdates &out) {
    Story s;s.kind=Caravan;s.seed=h;
    ambush::heading(p,s.hx,s.hy);
    SPos road;
    if(!roadAhead(w,p,s.hx,s.hy,road)) return false;
    s.cart.hx=s.hx;s.cart.hy=s.hy;
    SPos master;
    if(!ambush::stageCart(w,s.cart,road,int(road[2]),h,master,out)) return false;
    s.site=road;s.wagon=master;s.first=freshIds(w,Caravan);
    const auto &q=p.m_entityData.position;
    s.level=std::clamp(wollay::encounterLevel(w.m_generationSeed,int(q[0]),int(q[1]),h>>11,w.m_compactSettlements,w.m_livingGeography),
                       (std::max)(1,int(p.m_entityData.level)-3),int(p.m_entityData.level)+1);
    const int masterRace=(h>>9)&1u?RaceHumanFemale:RaceHumanMale;
    auto *m=rise(w,s.first,masterRace,s.level,master,tag(Caravan,Master,Fighting,int(h>>12)),HostilityFriendlyNpc,"Caravan Master",1.3f);
    {
        auto &e=m->m_entityData.equipment;
        Item *all[]={&e.weaponLeft,&e.weaponRight,&e.chest,&e.shoulder,&e.hands,&e.feet,&e.neck,&e.head};
        for(Item *it:all) *it=Item();
        e.chest.category=ItemCategoryChest;e.chest.material=ItemMaterialSilk;e.chest.level=short(s.level);
        e.feet.category=ItemCategoryFeet;e.feet.material=ItemMaterialLinen;e.feet.level=short(s.level);
        if(wollay::fitsHead(wollay::WayfarerHat,m->m_entityData.race)) {e.head.category=ItemCategoryHeadgear;e.head.id=wollay::WayfarerHat;}
    }
    delete m->m_behavior;
    auto *keep=new Brawl(s.first,6,0.f);keep->post(master);m->m_behavior=keep;
    s.count=1;
    // Two guards between the wagon and the road, three bandits come up from the far verge.
    const float sx=-s.hy,sy=s.hx;
    const float wagonSide=(SVec(master-road)[0]*sx+SVec(master-road)[1]*sy)>=0.f?1.f:-1.f;
    for(int i=0;i<5;++i) {
        const bool bandit=i>=2;
        const unsigned k=wollay::landHash(h,i,0x63617276u);
        const float along=(bandit?float(i-3)*2.2f:float(i)*2.4f-1.2f)+float(int(k%3u))-1.f;
        const float out2=bandit?-wagonSide*(4.5f+float((k>>3)%3u)):-wagonSide*1.5f;
        int x=int(master[0]+Fixed(s.hx*along+sx*out2)),y=int(master[1]+Fixed(s.hy*along+sy*out2));
        int foot=footAt(w,x,y,int(master[2]),3);
        if(foot==ambush::NoGround) {x=int(road[0]);y=int(road[1]);foot=int(road[2]);}
        const SPos spot(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(foot));
        Creature *c=nullptr;
        if(bandit) {
            c=ambush::raise(w,s.first+s.count,ambush::Knife,(std::max)(1,s.level-int((k>>6)&1u)),spot,
                            tag(Caravan,Bandit,Fighting,int(k>>13)|(i==2?16:0)),true,k,"Road Bandit",1.25f,1.f,false);
            c->m_entityData.questZone[2]=tag(Caravan,Bandit,Fighting,int((k>>13)&15u)|(i==2?16:0));
            if(i==2) ambush::sack(w,*c,s.level,k);
        } else {
            c=rise(w,s.first+s.count,(k>>5)&1u?RaceHumanMale:RaceDwarfMale,s.level,spot,tag(Caravan,Guard,Fighting,int(k>>13)),
                   HostilityFriendlyNpc,"Wagon Guard",2.3f,ClassWarrior);
        }
        delete c->m_behavior;
        c->m_behavior=new Brawl(s.first,6,bandit?.024f:.028f);
        c->m_despawnDistance=110.f;
        ++s.count;
    }
    country(w).stories.push_back(s);
    return true;
}
void endStory(World &w,Story &s,ServerUpdates &out) {
    for(int j=0;j<s.count;++j) if(auto *c=w.creatureByID(s.first+j)) if(c->m_entityData.hp>0) c->m_despawnDistance=1.f;
    if(!s.cart.wreck.empty()) ambush::clearCart(w,s.cart,out);
    s.over=true;
}
void payTraveler(World &w,Story &s,Creature &master,ServerUpdates &out) {
    float d2;Creature *p=closestTraveler(w,master.m_entityData.position,d2);
    if(!p || d2>40.f*40.f) return;
    std::set<Zone *> changed;
    const int coins=20+s.level*18+int(s.seed%23u)*(1+s.level/4);
    const int metals[]={ItemMaterialCopper,ItemMaterialSilver,ItemMaterialGold};
    const int amounts[]={coins%100,coins/100%100,coins/10000};
    for(int i=0;i<3;++i) if(amounts[i]>0) {
        Item coin;coin.category=ItemCategoryCoin;coin.id=CoinCoin;coin.material=(unsigned char)metals[i];coin.level=(short)amounts[i];
        w.dropReservedItem(coin,master.m_entityData.position,0.f,1.f,&changed,p,true);
    }
    if((s.seed>>15)%2u==0) w.dropReservedItem(w.randomItem((std::max)(1,s.level),ItemRarityGreen),master.m_entityData.position,0.f,1.f,&changed,p,true);
    for(auto *zone:changed){zone->m_modified=true;out.items.emplace_back(*zone);}
    s.paid=true;
}
void tendStory(World &w,Story &s,ServerUpdates &out) {
    s.ageMs+=500;s.phaseMs+=500;
    float d2;closestTraveler(w,s.site,d2);
    s.awayMs=d2>120.f*120.f?s.awayMs+500:0;
    if(s.awayMs>40000 || s.ageMs>15*60000) {endStory(w,s,out);return;}
    // Late arrivals (a zone loaded since, another traveler) see the wagon too, as with an ambush's cart.
    if(s.ageMs%10000==0) for(const auto &p:s.cart.wreck)
        if(w.getBlock(p.x,p.y,p.z,nullptr).color==p.block.color) ambush::sendPiece(p,p.block,w,out);
    int alive[2]={0,0},guards=0;Creature *master=nullptr;
    for(int j=0;j<s.count && j<8;++j) {
        auto *c=w.creatureByID(s.first+j);
        const bool living=c && c->m_entityData.hp>0;
        if(s.alive[j] && !living) {
            // An animal that fell in the fight stays where it fell.
            leaveBody(w,s.last[j],s.yaw[j],s.width[j],s.race[j],s.seed^unsigned(j*7919));
        }
        s.alive[j]=living;
        if(!living) continue;
        auto &e=c->m_entityData;
        s.last[j]=e.position;s.race[j]=e.race;s.width[j]=e.appearance.size[0];s.yaw[j]=e.rotation[2];
        const int role=roleOf(e.questZone[2]);
        if(role==Master) {master=c;continue;}
        if(role==Bandit) if(auto *b=brawlOf(c)) s.helped=s.helped || b->engaged();
        if(phaseOf(e.questZone[2])==Leaving) continue;
        ++alive[sideOf(role)];
        if(role==Guard) ++guards;
    }
    if(s.kind==Skirmish) {
        if(s.phase==Fighting && (!alive[0] || !alive[1])) {
            s.phase=Calm;s.phaseMs=0;setPhase(w,s,-1,Calm);
        } else if(s.phase==Calm && s.phaseMs>=22000) {
            s.phase=Leaving;s.phaseMs=0;
            for(int j=0;j<s.count;++j) if(auto *c=w.creatureByID(s.first+j)) if(c->m_entityData.hp>0)
                if(auto *b=brawlOf(c)) {b->go(awayFrom(c->m_entityData.position,s.site,46.f));}
            setPhase(w,s,-1,Leaving);
        }
        return;
    }
    // The caravan.
    if(s.phase==Fighting) {
        if(!alive[1]) {
            s.phase=Saved;s.phaseMs=0;
            setPhase(w,s,Guard,Calm);
            // Only a traveler who fought for the wagon is thanked and paid.
            if(master && s.helped) {master->m_entityData.questZone[2]=rephase(master->m_entityData.questZone[2],Saved);payTraveler(w,s,*master,out);}
            else if(master) master->m_entityData.questZone[2]=rephase(master->m_entityData.questZone[2],Calm);
        } else if(!guards) {
            s.phase=Robbed;s.phaseMs=0;
            setPhase(w,s,Bandit,Robbed);
            for(int j=0;j<s.count;++j) if(auto *c=w.creatureByID(s.first+j))
                if(c->m_entityData.hp>0 && roleOf(c->m_entityData.questZone[2])==Bandit)
                    if(auto *b=brawlOf(c)) b->post(s.wagon);
            if(master) {
                master->m_entityData.questZone[2]=rephase(master->m_entityData.questZone[2],Robbed);
                if(auto *b=brawlOf(master)) b->go(awayFrom(master->m_entityData.position,s.site,44.f));
            }
        }
    } else if(s.phase==Robbed && s.phaseMs>=16000) {
        // The cargo is loaded; the bandits go off the far side of the road.
        s.phase=Leaving;s.phaseMs=0;
        for(int j=0;j<s.count;++j) if(auto *c=w.creatureByID(s.first+j))
            if(c->m_entityData.hp>0 && roleOf(c->m_entityData.questZone[2])==Bandit &&
               phaseOf(c->m_entityData.questZone[2])==Robbed) {
                c->m_entityData.questZone[2]=rephase(c->m_entityData.questZone[2],Leaving);
                if(auto *b=brawlOf(c)) b->go(awayFrom(c->m_entityData.position,s.wagon,48.f));
            }
    }
}
void tendStories(World &w,ServerUpdates &out) {
    auto &list=country(w).stories;
    for(auto &s:list) if(!s.over) tendStory(w,s,out);
    for(size_t i=0;i<list.size();) {
        if(list[i].over) list.erase(list.begin()+long(i)); else ++i;
    }
}
bool wildGround(World &w,const Creature &p) {
    const auto &e=p.m_entityData;
    if(e.flags&(1<<CreatureFlagInWater)) return false;
    const int x=int(e.position[0]),y=int(e.position[1]),feet=ambush::feetOf(p);
    const Block &under=w.getBlock(x,y,feet-1,nullptr);
    return under.isSolid() && ambush::natural(under.blockType()) && !under.isInterior() && openSky(w,e.position);
}
void rollStories(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    auto &walkers=country(w).wanderers;
    if(walkers.size()>64) walkers.clear();
    int active=0;
    for(const auto &s:country(w).stories) if(!s.over) ++active;
    bool banditsOut=false;
    for(const auto &b:ambush::roads(w).bands) banditsOut=banditsOut || !b.over;
    for(auto *p:players) {
        if(!p || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer) continue;
        auto &k=walkers[p->m_id];
        k.sinceFight+=500;k.sinceCaravan+=500;
        const auto &e=p->m_entityData;
        const int x=int(e.position[0]),y=int(e.position[1]);
        if(ambush::inTown(w,x,y) || ambush::starterDistance2(x,y)<560ll*560ll || e.hp<p->maxHP()*.5f) continue;
        const bool road=ambush::onOpenRoad(w,*p);
        if(road) k.roadMs+=500; else if(wildGround(w,*p)) k.wildMs+=500; else continue;
        if(active>=MaxStories || banditsOut) continue;
        const unsigned minute=unsigned(w.m_day*1440+w.m_time/60000);
        if(road && k.roadMs%10000==0 && k.sinceCaravan>=4200000 && k.roadMs>=900000 && daylight(w.m_time) &&
           ambush::roadQuietLongEnough(w,p->m_id)) {
            const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^Salt^0x63617261u^minute,x/24,y/24);
            if(h%1100u==0 && beginCaravan(w,*p,wollay::landHash(h,0x77616701,3),out)) {k.sinceCaravan=0;k.roadMs=0;++active;ambush::roadHappened(w,p->m_id);}
        } else if(!road && k.wildMs%10000==0 && k.sinceFight>=3000000 && k.wildMs>=600000 &&
                  w.m_time>=6*3600000 && w.m_time<21*3600000) {
            const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^Salt^minute,x/32,y/32);
            if(h%700u==0 && beginSkirmish(w,*p,wollay::landHash(h,0x736b6972,5))) {k.sinceFight=0;k.wildMs=0;++active;}
        }
    }
}
} // namespace

void remains(World &w,const Creature &c) {
    if(!hosted(w)) return;
    const auto &e=c.m_entityData;
    leaveBody(w,e.position-SPos(Fixed(0),Fixed(0),Fixed(e.appearance.size[2]*.5f)),e.rotation[2],e.appearance.size[0],e.race,
              unsigned(c.m_id)*2654435761u);
}

void tick(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    if(!hosted(w)) return;
    tendBodies(w,out);
    tendHerds(w,players);
    tendStories(w,out);
    rollStories(w,players,out);
}

} }
