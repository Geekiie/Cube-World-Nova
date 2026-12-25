// Host choreography for the wick roads. No AI timer or mutable cast is shared
// between worlds. Spawn::clone gives each living foe its own Fight below.
#include "cube/WickCombatPlan.h"
#include "cube/WickLand.h"
#include "cube/WickRoster.h"
#include "cube/WickRuntime.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/World.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include "cube/FoeTactics.h"
#include "cube/FoeBolt.h"
#include "cube/SmokeCover.h"
#include "cube/Elixirs.h"
#include <algorithm>
#include <cmath>

namespace cube::wick {
namespace fight {
using Point = plasma::Vector<3,Fixed>;
using Vec = plasma::Vector<3,float>;
using Body = Creature::EntityData;
constexpr float Tau=6.28318530718f;

Vec tint(int site) {
    // Bone, candle, brass, slate, madder, venom, marsh-light, rime,
    // hot iron, lava, downpour, throat-fire, twilight, mineral.
    static const Vec colors[Count]={
        {1.f,.78f,.43f},{1.f,.65f,.2f},{1.f,.84f,.16f},{.44f,.86f,1.f},
        {1.f,.26f,.43f},{.72f,.96f,.12f},{.42f,.92f,.73f},{.52f,.95f,1.f},
        {1.f,.47f,.29f},{1.f,.23f,.07f},{.58f,.7f,1.f},{1.f,.56f,.12f},
        {.76f,.4f,1.f},{.19f,.93f,.88f}
    };
    return colors[site];
}
// Ground warnings must read over the inlay and the local hazard. A cold
// spark against hot iron and hot sparks against ice preserve the visible
// edge even when bloom washes the whole floor with the district's color.
// Body, weapon and impact particles retain the original material palette.
Vec warning(int site) {
    switch(site) {
    case 0: return {1.f,.36f,.18f};
    case 2: case 11: return {.38f,.36f,1.f};
    case 4: case 5: return {1.f,.16f,.42f};
    case 6: case 10: return {1.f,.57f,.18f};
    case 7: return {1.f,.14f,.10f};
    case 8: case 9: return {.34f,.94f,1.f};
    default:return tint(site);
    }
}
Point feet(const Body &e) {
    return e.position-Point(0,0,e.appearance.size[2]*.5f-.13f);
}
Point home(const Body &e) {
    return e.origin+Point(0,0,e.appearance.size[2]*.5f+.10f);
}
float flat(const Vec &v) {return std::hypot(v[0],v[1]);}
float distance(const Point &a,const Point &b) {return flat(Vec(a-b));}
Vec unit(Vec v) {
    v[2]=0;
    const float d=flat(v);
    return d<.001f?Vec(0,1,0):v/d;
}
Vec turn(Vec v) {return Vec(-v[1],v[0],0);}
Vec rotated(const Vec &v,float radians) {
    return v*std::cos(radians)+turn(v)*std::sin(radians);
}
float dot(const Vec &a,const Vec &b) {return a[0]*b[0]+a[1]*b[1];}
bool floorUnder(World &w,const Point &center,const Body &e) {
    const Fixed z=center[2]-Fixed(.5f*e.appearance.size[2]);
    for(int i=0;i<3;++i)
        if(w.getBlock(center[0],center[1],z-(i+.25f),nullptr).isSolid())return true;
    return false;
}
bool inCourt(int s,const Body &e,float radius) {
    const auto &site=sites[s];
    return distance(e.position,Point(site.x(),site.y()-48,site.z))<=radius &&
           std::abs(float(feet(e)[2]-site.z))<18.f;
}
void sound(ServerUpdates &out,const Point &p,int id,float pitch=1.f,float gain=.75f) {
    ServerUpdates::SoundPacket note;
    note.position=Vec(p);note.sound=id;note.pitch=pitch;note.volume=gain;
    out.sounds.push_back(note);
}
void mote(ServerUpdates &out,const Point &p,const Vec &ink,float size,
          int n=1,float spread=.08f,float lift=.35f,int type=ParticleGlow) {
    ServerUpdates::ParticlePacket sparks;
    sparks.position=p;sparks.type=type;sparks.size=size;sparks.count=n;
    sparks.acceleration={0.f,0.f,lift};sparks.spread=spread;
    sparks.color={ink[0],ink[1],ink[2],.92f};
    out.particles.push_back(sparks);
}
void ring(ServerUpdates &out,const Point &center,Vec ink,float radius,int n,float angle,float size) {
    for(int i=0;i<n;++i) {
        const float a=Tau*i/n+angle;
        mote(out,center+Point(radius*std::cos(a),radius*std::sin(a),0),ink,size);
    }
}
void gesture(Body &e,Pose pose,int progress=0) {
    e.buildingModel=static_cast<unsigned char>(pose);
    e.interactionState=static_cast<unsigned char>(std::clamp(progress,0,255));
}

struct Stamp {
    // In the committed local frame, a player may read the same shapes that are
    // tested on release. Distances remain fixed-point until after subtraction.
    enum Form { Disc, Band, Bar, Fan, Fence };
    Form form;
    Point at;
    Vec forward;
    float extent, width; // radius, inner radius / half-width / cosine of half-angle

    bool touches(const Point &p,float bodyRadius) const {
        const Vec v(p-at);
        if(std::abs(v[2])>3.6f)return false;
        const float d=flat(v),along=dot(forward,v),across=std::abs(dot(turn(forward),v));
        switch(form) {
        case Disc: return d<=extent+bodyRadius;
        case Band: return d<=extent+bodyRadius && d>=width-bodyRadius;
        case Bar: return along>=-bodyRadius && along<=extent+bodyRadius && across<=width+bodyRadius;
        case Fan: return d<=extent+bodyRadius && along+bodyRadius>=d*width;
        case Fence: {
            const float side=(std::max)(across,std::abs(along));
            return side<=extent+bodyRadius && side>=width-bodyRadius;
        }
        }
        return false;
    }
    void trace(ServerUpdates &out,const Vec &ink,float fraction,int material,bool land,bool surface) const {
        const float heading=std::atan2(forward[1],forward[0]);
        auto show=[&](int shape,const Point &p,float length,float angle,float extra) {
            if(land)tell::flash(&out,shape,p,length,angle,extra,ink[0],ink[1],ink[2],.88f,material,0,
                                surface?tell::SurfaceOnly:0);
            else tell::mark(&out,shape,p,length,fraction,angle,extra,ink[0],ink[1],ink[2],.78f,material);
        };
        if(form==Fence) {
            for(int i=0;i<4;++i) {
                const Vec axis=rotated(forward,Tau*i/4.f);
                const Point corner=at+Point(axis*((extent+width)*.5f)-turn(axis)*extent);
                show(tell::Line,corner,extent*2,heading+Tau*(i+1)/4.f,(extent-width)*.5f);
            }
            return;
        }
        const int shapes[]={tell::Circle,tell::Ring,tell::Line,tell::Arc};
        show(shapes[form],at,extent,heading,form==Fan?std::acos(width):width);
    }
};

// This also limits simultaneous marked travelers. Rotate the first mark each
// cast in a large party. The rest of the party can still be hit by every mark.
struct Footprint {
    Stamp marks[8];
    int count=0;
    void put(Stamp::Form f,const Point &p,const Vec &dir,float a,float b=0.f) {
        if(count<8)marks[count++]={f,p,dir,a,b};
    }
    bool touches(const Point &p,float radius) const {
        for(int i=0;i<count;++i)if(marks[i].touches(p,radius))return true;
        return false;
    }
    void trace(ServerUpdates &out,Vec ink,float fraction,int material,bool land,bool surface=false) const {
        for(int i=0;i<count;++i)
            marks[i].trace(out,ink,fraction,material,land,surface);
    }
};

bool player(const Creature *c) {
    return c && c->m_entityData.hostilityType==HostilityPlayer && cube::foe::targetable(*c);
}
bool ally(const Creature *c) {
    return c && c->m_entityData.hostilityType==HostilityPet && cube::foe::targetable(*c);
}

// Use attackPower for equipment differences, with a floor for veteran travelers.
// The existing engine applies mitigation, toughness, parry and the level gap.
float force(Creature &actor,Creature &victim,float power,bool boss,bool magic) {
    const float full=(std::max)(1.f,victim.maxHP());
    const float raw=actor.attackPower()*(boss?1.13f:1.f);
    const float base=std::clamp(raw,full*(boss?.125f:.08f),full*(boss?.17f:.118f));
    const float armor=magic?victim.resistance():victim.armor();
    return base*power+(std::min)(armor*.42f,full*.08f);
}
bool hit(World &w,Creature &actor,Creature &victim,ServerUpdates &out,Vec push,
         float power,bool boss,bool magic,int stagger) {
    const auto &v=victim.m_entityData;
    if(v.rollTime>0 || v.binaryToggles.dodge || !w.isHostile(&actor,&victim))return false;
    std::set<Zone *> touched;
    auto &pending=cube::foe::pendingStagger();
    const int prior=pending;
    pending=stagger;
    const bool landed=w.attackCreature(&victim,&actor,force(actor,victim,power,boss,magic),
        false,false,0.f,v.position,push,&out,&touched,magic,cube::foe::SpecialBlow,nullptr,true);
    pending=prior;
    return landed;
}
void loose(World &w,Creature &actor,Creature &victim,ServerUpdates &out,
           const Point &aim,Move m,int s,bool boss) {
    auto &e=actor.m_entityData;
    const bool magic=m==Hex;
    const float speed=magic?27.f:m==Draw?49.f:36.f;
    const Point at=e.position+Point(0,0,e.appearance.size[2]*.12f);
    Vec d(aim-at);
    if(!magic)d[2]+=3.75f*d.squaredLength()/(speed*speed);
    if(d.squaredLength()<.001f)d={0,1,0};
    d.normalize();
    const int extra=m==Volley?1:0;
    for(int i=-extra;i<=extra;++i) {
        BulletPacket shot;
        shot.ownerId=actor.m_id;shot.home=e.spawnSlot;shot.position=at;
        shot.projectileType=magic?ProjectileMagic:ProjectileArrow;
        shot.velocity=rotated(d,i*.19f)*speed;
        shot.sizeInBlocks=m==Draw?.42f:.31f;
        shot.visualSize=magic?1.6f:m==Draw?1.45f:1.f;
        shot.knockback=m==Draw?.41f:.095f;
        shot.powered=0; // A drawn shot trades draw time for speed and damage, not an explosive radius.
        shot.damage=force(actor,victim,motion[m].power,boss,magic);
        if(magic) {
            shot.element=s==5?ElementEarth:ElementElectric;
            shot.unused38=cube::foe::bolt::pack(tint(s),s==5?cube::foe::bolt::Liquid:cube::foe::bolt::Magic);
        }
        if(s==7)shot.slowedTime=640;
        w.m_projectiles.push_back(shot);
        out.projectiles.push_back(shot);
    }
    sound(out,at,magic?SoundMagic02:SoundSalvo2,m==Draw?.78f:1.07f);
}

struct Fight final : Behavior {
    // No owning fields. Native Spawn and Creature destroy a Behavior through
    // their common, non-virtual interface.
    int id=0,site=0,phase=0;
    bool boss=false;
    unsigned cursor=0;
    int wind=0,rest=0,elapsed=0,wipe=0,evade=0,stuck=0,search=0,trail=0;
    int patrol=0,patrolDir=1,markIndex=0;
    Move move=Wait;
    long long focus=0,previous=0;
    Point launch{0,0,0},aim{0,0,0},destination{0,0,0},start{0,0,0};
    Vec dir{0,1,0};
    Footprint field;
    int pool=0;
    Point stain{0,0,0};
    Behavior *clone() override {return new Fight;}
    bool Update(Creature *,World *,int,ServerUpdates *) override;
    Creature *choose(World &,Creature &,bool &occupied);
    void idle(World &,Creature &,ServerUpdates &,int,bool);
    void seek(World &,Creature &,const Body &,int,bool);
    void shape(World &,Creature &,Creature &,Move);
    void begin(World &,Creature &,Creature &,ServerUpdates &,Move);
    void proceed(World &,Creature &,Creature &,ServerUpdates &,int);
    void rush(World &,Body &,ServerUpdates &);
    void strike(World &,Creature &,Creature &,ServerUpdates &,bool=false);
    void residual(World &,Creature &,ServerUpdates &,int);
    void clear(Creature &);
};

Creature *Fight::choose(World &w,Creature &c,bool &occupied) {
    const auto &e=c.m_entityData;
    const auto type=role(e.questZone[2]);
    const bool ranged=type==Role::Archer || type==Role::Mage;
    Creature *best=nullptr;
    float high=-1.e8f;
    for(const auto key:w.m_fieldTravelers) {
        Creature *p=w.creatureByID(key);
        if(!player(p) || p->m_awaitingField)continue;
        const auto &v=p->m_entityData;
        if(district(int(v.position[0])/256,int(v.position[1])/256)!=site)continue;
        const float gap=distance(e.position,v.position);
        if(boss) {
            if(!inCourt(site,v,phase?32.f:28.5f))continue;
        } else {
            // A lookout can guard the entrance without shooting through the
            // reveal. Guests approaching from the street still have to evade it.
            if(wick::phase(w.m_wick->phases,site) && inCourt(site,v,31.f))continue;
            const bool hit=c.m_aggro.count(p->m_id)!=0;
            const float notice=hit?40.f:phase?29.f:ambush(id)?7.6f:ranged?26.f:17.f;
            if(gap>notice || distance(e.origin,v.position)>43.f || std::abs(float(v.position[2]-e.position[2]))>13.f)continue;
            if(!phase && v.binaryToggles.sneaking && !hit && gap>notice*.58f)continue;
        }
        occupied=true; // smoke cannot reset the fight or restore a boss
        if(smoke_cover::hidden(*p) || !w.isHostile(&c,p))continue;
        if(!boss && !phase && !c.m_aggro.count(p->m_id) && !w.inRange(e.position,v.position,true,45.f))continue;
        if(focus==p->m_id && move!=Wait)return p;
        const auto found=c.m_aggro.find(p->m_id);
        float score=30.f-gap;
        if(found!=c.m_aggro.end())score+=(std::min)(10.f,16.f*found->second/(std::max)(1.f,e.hp));
        if(cube::foe::taunting(*p))score+=18.f;
        if(p->m_id==previous && boss)score-=16.f;
        if(cube::foe::reviving(*p,w.getClock()))score+=3.f;
        if(p->m_id==focus)score+=2.f;
        if(score>high){high=score;best=p;}
    }
    return best;
}

void Fight::clear(Creature &c) {
    auto &e=c.m_entityData;
    move=Wait;elapsed=wind=rest=0;trail=0;field.count=0;
    e.currentAbility=AbilityNone;e.binaryToggles.faceAim=false;
    e.acceleration={0.f,0.f,0.f};
    gesture(e,Pose::Idle);
}

void Fight::idle(World &w,Creature &c,ServerUpdates &out,int ms,bool occupied) {
    auto &e=c.m_entityData;
    if(move==Rise || move==Molt)proceed(w,c,c,out,ms);
    else if(move!=Wait)clear(c);
    e.acceleration={0.f,0.f,0.f};
    if(phase || !c.m_fightingPlayers.empty()) {
        if(occupied){wipe=0;c.m_foe.calmMs=0;return;}
        if((wipe+=ms)<(boss?5500:3200))return;
        // Clear credit and the enlarged pool together. A new, smaller
        // party should find the original foe, with its previous wounds
        // preserved only on ordinary posts.
        const float share=e.hp/(std::max)(1.f,c.maxHP());
        c.m_fightingPlayers.clear();e.extraAttackers=0;wipe=0;
        c.m_buffs.remove_if([](const auto &b){return b.type==BuffPoisoned;});
        e.hp=share*c.maxHP();
        if(boss) {
            engage(w,site,0,out);
            e.hp=c.maxHP();
            mote(out,feet(e),tint(site),.18f,12,1.8f,1.8f);
            e.position=home(e);e.velocity={0.f,0.f,0.f};e.retreat=e.velocity;
        }
        clear(c);phase=0;e.speechExpression=0;pool=0;cursor=0;previous=focus=0;
        c.clearPath();search=0;
    }
    c.m_opponentId=0;c.m_aggro.clear();
    if(boss)return;
    const int t=e.questZone[2];
    if(patrol<=0) {
        patrol=3950+(slot(t)*271)%2400;
        patrolDir=-patrolDir;
    }
    patrol-=ms;
    Point point=home(e);
    const bool still=ambush(id) || role(t)==Role::Archer || role(t)==Role::Mage;
    if(!still) {
        const int route=patrolDir*(4+slot(t)%4);
        point+=Point(slot(t)%2?route:0,slot(t)%2?0:route,0);
    }
    const Vec delta(point-e.position);
    if(flat(delta)<1.25f)return;
    const Vec direction=unit(delta);
    const auto next=e.position+Point(direction*1.55f);
    if(floorUnder(w,next,e) && !w.isBlocked(next+Point(0,0,.45f),e.appearance.size,true))
        e.acceleration=direction*21.f;
    else if(!still && patrol>1800)patrol=1350;
}

void Fight::seek(World &w,Creature &c,const Body &v,int ms,bool visible) {
    auto &e=c.m_entityData;
    Vec face(v.position-e.position);
    e.binaryToggles.faceAim=true;e.attackRotation=face;
    const float pace=phase>1?77.f:63.f;
    e.acceleration=unit(face)*(flat(face)>7.f?pace:pace*.75f);
    if(visible && !(e.flags&(1<<CreatureFlagMovementBlocked)) &&
       w.canWalkStraight(&c,e.position,v.position,1.6f)) {
        c.clearPath();search=0;return;
    }
    // Leave waypoint following and stepping to the native movement update.
    if(!c.m_path.empty())return;
    if((search-=ms)<=0) {
        c.clearPath();
        c.m_pathStart=feet(e);c.m_pathGoal=feet(v);
        c.m_pathRadius=e.appearance.size[0]+v.appearance.size[0];
        w.beginPathSearch(&c);search=880;
    }
    for(int i=0;i<4 && !c.m_pathNodes.empty() && c.m_path.empty() && c.m_pathStart!=c.m_pathGoal;++i) {
        w.continuePathSearch(&c);
        w.finishPathSearch(&c);
    }
}

int stuff(int s,Move m) {
    if(m==Grave)return tell::Thorn;
    if(m==Fog)return tell::Slime;
    if(m==Rime)return tell::Frost;
    if(m==Flame || m==Hammerfall)return tell::Fire;
    if(m==Bell || m==Choir)return tell::Water;
    if(m==Eclipse)return tell::Shadow;
    if(m==Cell || m==Hook)return tell::Stone;
    if(m==Seams)return s==4?tell::Web:tell::Spark;
    if(m==Slash || m==Backcut || m==Pierce || m==Reprisal)return tell::Wind;
    static const int material[Count]={tell::Earth,tell::Fire,tell::Spark,tell::Wind,
        tell::Dust,tell::Slime,tell::Water,tell::Frost,tell::Stone,tell::Fire,
        tell::Water,tell::Fire,tell::Shadow,tell::Crystal};
    return material[s];
}
void Fight::shape(World &w,Creature &c,Creature &target,Move m) {
    const auto &e=c.m_entityData;
    const auto &v=target.m_entityData;
    const float body=e.appearance.size[0]*.5f;
    launch=feet(e);aim=v.position;dir=unit(Vec(aim-e.position));
    const Vec cross=turn(dir);
    const Point mark=feet(v);
    const float d=distance(launch,mark);
    start=e.position;destination=start;
    field.count=0;
    auto bar=[&](Point first,Vec heading,float len,float half){
        field.put(Stamp::Bar,first,heading,len,half);
    };
    auto band=[&](float outer,float inner){field.put(Stamp::Band,launch,dir,outer,inner);};
    auto blast=[&](const Point &p,float radius){field.put(Stamp::Disc,p,dir,radius);};
    auto arc=[&](float range,float angle){field.put(Stamp::Fan,launch,dir,range,std::cos(angle));};
    switch(m) {
    case Slash: arc(body+4.f,1.23f);break;
    case Backcut:arc(body+4.3f,1.82f);break;
    case Bite:arc(body+4.1f,1.f);break;
    case Pierce:bar(launch,dir,body+6.6f,1.11f);break;
    case Reprisal:arc(body+6.3f,1.4f);break;
    case Wheel:arc(body+6.4f,2.55f);break;
    case Crush:blast(launch+Point(dir*(body+2.25f)),4.45f);break;
    case Rush:case Pounce:case Dive:{
        // Sample the body's route now. Keep the last supported landing short
        // of a ledge, and stop the charge on the near side of a closed gate.
        const float reach=(std::min)(d+(m==Rush?2.f:0.f),motion[m].range+body);
        for(float i=.45f;i<=reach+.1f;i+=.45f) {
            const Point step=start+Point(dir*i);
            if(w.isBlocked(step,e.appearance.size,true))break;
            if(floorUnder(w,step,e))destination=step;
        }
        const float distanceRun=distance(start,destination);
        if(m==Rush)bar(launch,dir,distanceRun+body+1.f,1.22f+body*.5f);
        else blast(launch+Point(dir*distanceRun),body+(m==Dive?4.9f:3.4f));
        break;
    }
    case Torrent:arc(body+14.f,.67f);break;
    case Flame:arc(body+20.f,.57f);break;
    case Grave:
        for(int n=-1;n<=1;++n)bar(launch,rotated(dir,.49f*n),body+20.f,1.22f);
        break;
    case Coin:band(12.3f,4.3f);break;
    case Halo:band(19.4f,6.2f);break;
    case Inward:band(22.5f,16.4f);break;
    case Eclipse:band(64.f,5.3f);break;
    case Seams:case Bell:{
        const float length=boss?16.f:10.f;
        // The shears cross at the target; the abbess drops rain from the
        // cardinal vaults, independent of the direction she faces.
        Vec heading=m==Bell?Vec(1,0,0):dir;
        bar(mark-Point(heading*length),heading,length*2.f,1.36f);
        heading=turn(heading);
        bar(mark-Point(heading*length),heading,length*2.f,1.36f);
        break;
    }
    case Hook:bar(launch,dir,body+17.5f,1.26f);break;
    case Fork:
        for(float sign:{-1.f,1.f})bar(launch+Point(cross*(sign*4.f)),dir,24.f,2.43f);
        break;
    case Fog:blast(mark,boss?5.3f:3.8f);break;
    case Rime:blast(mark,boss?5.f:3.7f);break;
    case Cell:field.put(Stamp::Fence,mark,dir,6.6f,3.65f);break;
    case Hammerfall:blast(launch+Point(dir*4.f),3.25f);break;
    case Choir:{
        int count=0;
        for(const auto &it:w.m_creatures)
            if(player(it.second) && inCourt(site,it.second->m_entityData,32.f))++count;
        if(count) {
            int index=0;
            for(const auto &it:w.m_creatures) {
                auto *p=it.second;
                if(!player(p) || !inCourt(site,p->m_entityData,32.f))continue;
                if(((index++ + count - markIndex%count)%count)<8)
                    blast(feet(p->m_entityData),4.65f);
            }
            markIndex=(markIndex+8)%count;
        }
        break;
    }
    default:break;
    }
}
void Fight::begin(World &w,Creature &c,Creature &target,ServerUpdates &out,Move m) {
    auto &e=c.m_entityData;
    const bool blocked=move==Brace && e.mp>.001f;
    clear(c);c.clearPath();search=0;
    shape(w,c,target,m);
    move=m;focus=target.m_id;
    e.binaryToggles.faceAim=true;e.attackRotation=Vec(aim-e.position);
    gesture(e,motion[m].pose);
    wind=motion[m].wind;rest=motion[m].rest;
    if(motion[m].power>0.f) {
        // The opening teaches readable actions. Later phases shorten the
        // approach, not the window a player earns after evading a big swing.
        const int pace=site==0?115:phase==3?85:phase==2?91:boss?100:107;
        wind=(std::max)(330,wind*pace/100);
    }
    const Vec ink=tint(site);
    switch(m) {
    case Rise:case Molt:
        if(!boss)wind=m==Rise?410:870;
        if(boss)engage(w,site,phase,out);
        sound(out,e.position,m==Molt?SoundDisenchant2:SoundChannel2,.60f+site*.018f,boss?.91f:.52f);
        mote(out,launch,ink,.19f,boss?18:5,e.appearance.size[0]*.66f,3.4f);
        break;
    case Brace:
        // Guard tests read yaw immediately, even on the first frame after waking.
        e.rotation[2]=std::atan2(-dir[0],dir[1])*360.f/Tau;
        c.m_drawnAim=e.attackRotation;
        e.currentAbility=AbilityBlock;e.timeSinceAbility=0;
        // Guard strength drains even if nobody attacks. Only actual
        // blocked hits feed mana, including a remote player's block packet.
        // A full heavy hit spends up to .85 guard. Leave a deliberate
        // break window once the perfect block interval has elapsed.
        e.blockPower=.75f;e.mp=0.f;
        sound(out,e.position,SoundShieldSwing,.8f);
        break;
    case Slip:{
        evade=3800;
        const bool ranged=role(e.questZone[2])==Role::Archer || role(e.questZone[2])==Role::Mage;
        Vec side=turn(dir)*(((cursor+id)&1)?1.f:-1.f);
        if(ranged)side=unit(side-dir*1.5f);
        auto space=[&](const Vec &v){
            const auto next=e.position+Point(v*3.f);
            return floorUnder(w,next,e) && !w.isBlocked(next,e.appearance.size,true) &&
                (!boss || distance(next,e.origin)<26.f);
        };
        if(!space(side))side=-side;
        if(space(side)) {
            e.rollTime=RollDurationMs;e.retreat=side*17.f;
            mote(out,launch,ink,.095f,6,.6f,1.6f,ParticleLitCube);
        }
        sound(out,e.position,SoundRoll,.88f,.49f);
        break;
    }
    case Stagger:
        if(!blocked)sound(out,e.position,SoundBlock,.65f);
        mote(out,e.position,ink,.16f,5,.7f,1.65f);
        break;
    default:
        if(wind>650)sound(out,e.position,spell(m)?SoundChannel2:m==Dive?SoundSmashJump:SoundSwingSlow2,
                          .68f,.54f);
        break;
    }
}
void Fight::rush(World &w,Body &e,ServerUpdates &out) {
    const int flight=move==Dive?530:move==Rush?315:395;
    const int air=elapsed-(wind-flight);
    if(air<0)return;
    const float t=std::clamp(float(air)/flight,0.f,1.f);
    const float height=move==Dive?4.9f:move==Pounce?2.4f:0.f;
    Point next=start+Point(Vec(destination-start)*t)+Point(0,0,height*4.f*t*(1.f-t));
    const Vec d(next-e.position);
    const int steps=int(d.length()/.43f)+1;
    const Point from=e.position;
    for(int i=1;i<=steps;++i) {
        const Point step=from+Point(d*(float(i)/steps));
        if(w.isBlocked(step,e.appearance.size,true)) {
            // A player pulling a door shut or a low ceiling can interrupt a
            // leap after the target reticle was placed. Never hit through it.
            move=Stagger;wind=740;rest=elapsed=0;field.count=0;
            gesture(e,Pose::Recoil);
            sound(out,e.position,SoundSmash1,.71f);
            return;
        }
        e.position=step;
    }
    e.velocity={0.f,0.f,0.f};e.retreat=e.velocity;
    if(air>=trail) {
        trail=air+75;
        mote(out,feet(e),tint(site),.14f,3,.38f,1.2f,ParticleLitCube);
    }
}
void Fight::strike(World &w,Creature &c,Creature &target,ServerUpdates &out,bool echo) {
    auto &e=c.m_entityData;
    previous=focus;
    if(arrow(move) || move==Hex) {
        loose(w,c,target,out,aim,move,site,boss);
        return;
    }
    const bool heavy=motion[move].power>1.28f;
    const Vec ink=tint(site);
    const int material=stuff(site,move);
    const bool surface=move==Flame || move==Torrent || move==Wheel || move==Rush;
    if(!field.count)return;
    if(heavy || move==Fog || move==Rime || move==Inward || move==Hook)
        field.trace(out,warning(site),1.f,material,true,surface);
    if(heavy && !surface)
        tell::impact(&out,field.marks[0].at,4.8f,boss?.49f:.26f);
    if(move==Fog || move==Hammerfall) {
        pool=move==Fog?4400:3200;stain=field.marks[0].at;
    }
    const int note=move==Hook?SoundGate:move==Flame?SoundFireTrap:
        move==Torrent?SoundWatersplash:move==Wheel?SoundLongBlade2:
        spell(move)?SoundChannelHit:heavy?SoundSlamGround:move==Bite?SoundHit2:SoundBlade2;
    sound(out,field.marks[0].at,note,boss?.73f:.98f,echo?.53f:.8f);
    if(!heavy) {
        const float length=(std::min)(field.marks[0].extent,e.appearance.size[0]*.5f+3.f);
        const Point tip=e.position+Point(dir*length);
        mote(out,tip,ink,.11f,4,.57f,.58f);
    }
    for(const auto &entry:w.m_creatures) {
        Creature *v=entry.second;
        if(!player(v) && !ally(v))continue;
        auto &enemy=v->m_entityData;
        if(boss && !inCourt(site,enemy,33.f))continue;
        if(!boss && wick::phase(w.m_wick->phases,site) && inCourt(site,enemy,31.f))continue;
        if(!field.touches(feet(enemy),enemy.appearance.size[0]*.38f))continue;
        if(!w.inRange(e.position,enemy.position,true,66.f))continue;
        Vec push=unit(Vec(enemy.position-e.position))*(move==Hook?-15.f:heavy?8.f:3.8f);
        push[2]=move==Hook?1.f:heavy?3.6f:1.3f;
        const bool magic=spell(move);
        const float power=motion[move].power*(echo?.8f:1.f);
        if(hit(w,c,*v,out,push,power,boss,magic,heavy && !echo?300:0)) {
            const bool cold=move==Rime || (site==7 && magic);
            if(cold && !elixir::active(*v,elixir::Frostward))tell::afflict(w,*v,tell::StatusSlow,850,&out);
            mote(out,enemy.position,ink,.13f,5,.45f,1.9f);
        }
        if(e.stunTime>0)break; // a parry breaks a sweeping strike
    }
}
void Fight::residual(World &w,Creature &c,ServerUpdates &out,int ms) {
    if(pool<=0)return;
    const int before=pool;
    pool=(std::max)(0,pool-ms);
    const Vec ink=tint(site);
    const bool ash=id==9 || id==31;
    const float r=ash?3.25f:boss?5.3f:3.8f;
    if(pool/180!=before/180 || !pool)
        tell::prop(&out,ash?tell::ZoneBurn:tell::ZoneAcid,stain,r,1.f,0.f,ink[0],ink[1],ink[2],
                   pool?.85f:0.f,ash?tell::Fire:tell::Slime);
    if(pool/750==before/750 || !pool)return;
    for(const auto key:w.m_fieldTravelers) {
        auto *p=w.creatureByID(key);
        if(!player(p) || distance(feet(p->m_entityData),stain)>r ||
           std::abs(float(feet(p->m_entityData)[2]-stain[2]))>1.2f)continue;
        if(!ash && elixir::active(*p,elixir::Antidote))continue;
        hit(w,c,*p,out,Vec(0,0,0),ash?.32f*elixir::groundWard(*p):.28f,boss,true,0);
    }
}
void Fight::proceed(World &w,Creature &c,Creature &target,ServerUpdates &out,int ms) {
    auto &e=c.m_entityData;
    const int prior=elapsed;
    elapsed+=ms;
    const Vec ink=tint(site);
    const auto passed=[&](int at){return prior<at && elapsed>=at;};
    const bool special=motion[move].power==0.f;
    const int material=stuff(site,move);
    if(special) {
        gesture(e,motion[move].pose,255*elapsed/wind);
        if(move==Rise || move==Molt) {
            // Distinct opening silhouettes share the animation clock. The
            // material travels from the floor to the face before it bursts.
            if(prior/235!=elapsed/235) {
                const float t=std::clamp(float(elapsed)/wind,0.f,1.f);
                const float radius=e.appearance.size[0]*(1.13f-.84f*t);
                ring(out,launch+Point(0,0,t*e.appearance.size[2]),ink,radius,boss?7:3,
                    t*Tau*((site&1)?-1.f:1.f),.14f);
            }
            if(passed(wind*3/4)) {
                tell::spray(&out,material,e.position,e.appearance.size[0]+1.f,3.2f,0.f,
                            wind/3,ink[0],ink[1],ink[2]);
                sound(out,e.position,move==Rise?SoundCharge2:SoundBulwark,.69f,.7f);
            }
        } else if(move==Brace) {
            if(e.mp>.001f) {
                begin(w,c,target,out,e.blockPower<=0.f?Stagger:Reprisal);
                return;
            }
            if(elapsed<wind/2)e.acceleration=dir*14.f;
            else e.acceleration={0,0,0};
        }
        if(elapsed>=wind)clear(c);
        return;
    }
    gesture(e,motion[move].pose,elapsed<wind?elapsed*160/wind:160+95*(elapsed-wind)/rest);
    if(travel(move) && prior<wind) {
        rush(w,e,out);
        if(move==Stagger)return;
    }
    // Show the weapon through the early windup. Reserve ground effects for
    // exceptional attacks. On a filled mark the damage uses this same shape.
    if(elapsed<wind) {
        const int window=tell::markWindow(c,wind);
        if(prior/105!=elapsed/105) {
            if(wind-elapsed<=window && (move>=Fog || move==Crush || travel(move) || (boss && move==Wheel)))
                field.trace(out,warning(site),1.f-float(wind-elapsed)/window,material,false);
            if(arrow(move) || move==Hex || move==Flame || move==Torrent) {
                const auto hand=e.position+Point(dir*(e.appearance.size[0]*.5f));
                mote(out,hand,ink,.085f+.10f*elapsed/wind,2,.2f,1.f);
            }
        }
        if(passed(wind-tell::FlashLeadMs) && wind>535)tell::flashBody(&out,c,w.getClock());
    }
    if(passed(wind-300)) {
        const auto &effect=field.marks[0];
        if(move==Flame || move==Torrent) {
            tell::spray(&out,material,e.position,effect.extent,std::acos(effect.width),
                std::atan2(dir[1],dir[0]),410,ink[0],ink[1],ink[2]);
        } else if(move==Fog || move==Hook) {
            const Point to=move==Fog?effect.at:launch+Point(dir*effect.extent)+Point(0,0,1);
            tell::hurl(&out,move==Fog?tell::BodyGlob:tell::BodyLash,material,e.position,to,300,
                       move==Fog?.58f:.21f,move==Fog?3.2f:.2f,ink[0],ink[1],ink[2]);
        } else if(move==Choir || move==Rime || move==Bell) {
            for(int i=0;i<field.count;++i) {
                const auto &stamp=field.marks[i];
                auto aimAt=stamp.at;
                if(stamp.form==Stamp::Bar)aimAt+=Point(stamp.forward*(stamp.extent*.5f));
                tell::hurl(&out,tell::BodyShard,material,aimAt+Point(0,0,12),aimAt,300,
                           .55f,0,ink[0],ink[1],ink[2]);
            }
        }
    }
    if(passed(wind))strike(w,c,target,out);
    // A single hit per target at crossings. Each echo is a fresh, marked
    // attack with enough time to move out of its radius.
    if((move==Inward || move==Hammerfall) && elapsed>=wind) {
        const bool cold=move==Inward;
        const int echoes=cold?2:3;
        const int spacing=cold?475:285;
        for(int i=1;i<=echoes;++i) {
            const int due=wind+i*spacing;
            if(elapsed<due && due-elapsed>spacing)break;
            if(prior>=due)continue;
            field.count=0;
            if(cold)field.put(Stamp::Band,launch,dir,22.5f-6.f*i,16.4f-6.f*i);
            else field.put(Stamp::Disc,launch+Point(dir*(4.f+5.1f*i)),dir,3.25f);
            if(passed(due))strike(w,c,target,out,true);
            else if(prior/90!=elapsed/90)
                field.trace(out,warning(site),1.f-float(due-elapsed)/spacing,material,false);
        }
    }
    if(elapsed>=wind+rest)clear(c);
}
bool Fight::Update(Creature *actor,World *world,int dt,ServerUpdates *updates) {
    if(!world || !updates || !actor || world->m_client || !active(*world))return false;
    auto &w=*world;auto &c=*actor;auto &out=*updates;auto &e=c.m_entityData;
    const int t=e.questZone[2];
    id=kind(t);site=area(t);boss=slot(t)==Boss;
    if(id<0 || id>=castSize || e.hp<=0.f || e.hostilityType!=HostilityEnemy)return false;
    if(slain(w,t)) {
        clear(c);c.clearPath();c.m_opponentId=0;c.m_aggro.clear();return true;
    }
    const int ms=std::clamp(dt,1,180);
    evade=(std::max)(0,evade-ms);
    if(pool>0)residual(w,c,out,ms);
    bool occupied=false;
    Creature *enemy=choose(w,c,occupied);
    if(!enemy) {
        idle(w,c,out,dt,occupied);
        return true;
    }
    auto &v=enemy->m_entityData;
    wipe=0;c.m_opponentId=enemy->m_id;
    if(!c.m_aggro.count(enemy->m_id)) {
        c.m_aggro[enemy->m_id]=1.f;
        w.onAttack(enemy,&c,&out);
    }
    if(!phase) {
        phase=1;e.speechExpression=1;
        if(boss || ambush(id)) {
            begin(w,c,*enemy,out,Rise);
            return true;
        }
    }
    const int limit=boundary(id,phase);
    if(limit && e.hp<=c.maxHP()*limit*.01f+.001f && move!=Molt && move!=Rise) {
        ++phase;cursor=0;e.speechExpression=static_cast<unsigned char>(phase);
        begin(w,c,*enemy,out,Molt);
        return true;
    }
    // A guard break sets the native action lock in applyHit. Resolve
    // the recoil first so the lock cannot silently cancel that pose.
    if(move==Brace && e.mp>.001f && (e.blockPower<=0.f || e.actionLockTime>0)) {
        const bool broken=e.blockPower<=0.f;
        begin(w,c,*enemy,out,Stagger);
        wind=broken?740:340;
        return true;
    }
    if(move==Stagger) {proceed(w,c,*enemy,out,ms);return true;}
    if(e.actionLockTime>0) {
        if(move!=Rise && move!=Molt)clear(c);
        return true;
    }
    if(move!=Wait && move!=Rise && move!=Molt && (dt>520 || c.m_foe.staggered)) {
        c.m_foe.staggered=false;
        begin(w,c,*enemy,out,Stagger);
        return true;
    }
    if(move!=Wait) {
        proceed(w,c,*enemy,out,ms);
        return true;
    }
    c.m_foe.staggered=false;
    const float gap=distance(e.position,v.position);
    const bool visible=w.inRange(e.position,v.position,true,67.f);
    if(boss && (!inCourt(site,e,32.f) || std::abs(float(feet(e)[2]-e.origin[2]))>10.f)) {
        // Recover a knockback over the parapet without resetting phase or life.
        e.position=home(e);e.velocity=e.retreat=Vec(0,0,0);
        begin(w,c,*enemy,out,Stagger);
        return true;
    }
    if(elusive(id) && !evade && visible && gap<5.f && v.currentAbility!=AbilityNone &&
       v.timeSinceAbility>=0 && v.timeSinceAbility<310 && !e.rollTime) {
        begin(w,c,*enemy,out,Slip);
        return true;
    }
    Move wanted=instruction(id,phase,cursor);
    const float half=e.appearance.size[0]*.5f;
    if(!visible || gap>motion[wanted].range+half) {
        // Break a kiting loop with the fighter's own distance closer. Preserve
        // the pending attack in its sequence rather than skipping a combo.
        stuck+=ms;
        if(visible && stuck>=1750 && gap<29.f && boss) {
            static constexpr Move chase[Count]={Grave,Wait,Rush,Dive,Seams,Fog,Hook,Rime,Cell,
                                                 Hammerfall,Bell,Dive,Grave,Wait};
            const Move reply=chase[site];
            if(reply!=Wait && gap<=motion[reply].range+half) {
                begin(w,c,*enemy,out,reply);stuck=0;return true;
            }
        }
        seek(w,c,v,ms,visible);
        return true;
    }
    stuck=0;++cursor;
    begin(w,c,*enemy,out,wanted);
    return true;
}
#ifdef CUBE_SERVER
bool sample(const Creature &c,Sample &out) {
    auto *fight=dynamic_cast<const Fight *>(c.m_behavior);
    if(!fight)return false;
    out={fight->move,fight->elapsed,fight->wind,fight->focus};
    return true;
}
#endif
} // namespace fight

Behavior *combatBehavior() {return new fight::Fight;}

bool contact(World &w,const HitPacket &hit) {
    if(!w.m_wick || !(hit.damage>0.f) ||
       (hit.hitType!=HitTypeDamage && hit.hitType!=HitTypeBlock))return false;
    const auto *c=w.creatureByID(hit.targetId);
    return c && marked(c->m_entityData.questZone[2]);
}
// Threat is deliberately transient. Smoke, blocks and noticing a traveler
// alter threat without changing who helped bring down an enemy.
Creature *contributor(World &w,Creature &enemy,Creature *attacker) {
    if(!attacker || !foe(enemy.m_entityData.questZone[2]))return nullptr;
    auto *p=attacker;
    if(p->m_entityData.hostilityType==HostilityPet) {
        p=w.creatureByID(attacker->m_entityData.ownerId);
        if(!p || (p->m_companionId!=attacker->m_id && p->m_petId!=attacker->m_id))return nullptr;
    }
    const auto &v=p->m_entityData;
    const int t=enemy.m_entityData.questZone[2];
    if(v.hostilityType!=HostilityPlayer || p->m_awaitingField || where(v.position)!=area(t))return nullptr;
    if(slot(t)==Boss && !fight::inCourt(area(t),v,33.f))return nullptr;
    return p;
}
void support(World &w,Creature &patient,Creature *healer) {
    if(!healer || healer==&patient || patient.m_entityData.hostilityType!=HostilityPlayer ||
       !inside(w,patient.m_entityData.position) ||
       patient.m_entityData.hp<=0.f || patient.m_entityData.hp>=patient.maxHP())return;
    for(const auto &item:w.m_creatures) {
        auto *c=item.second;
        if(!c || !foe(c->m_entityData.questZone[2]) || c->m_entityData.hp<=0.f ||
           !c->m_fightingPlayers.count(patient.m_id))continue;
        auto *p=contributor(w,*c,healer);
        if(p && fight::distance(c->m_entityData.position,p->m_entityData.position)<55.f)
            c->m_fightingPlayers.insert(p->m_id);
    }
}
void departed(World &w,long long id) {
    // Slot numbers can immediately be assigned to a different traveler.
    // A lingering projectile or poison must never enlist that new guest.
    const auto *p=w.creatureByID(id);
    const auto owned=[&](long long who) {
        return who && (who==id || (p && (who==p->m_companionId || who==p->m_petId)));
    };
    w.m_projectiles.remove_if([&](const auto &b){return owned(b.ownerId);});
    for(const auto &row:w.m_creatures) {
        auto *c=row.second;
        if(!c || !foe(c->m_entityData.questZone[2]))continue;
        c->m_fightingPlayers.erase(id);
        c->m_aggro.erase(id);
        if(c->m_opponentId==id)c->m_opponentId=0;
        c->m_buffs.remove_if([&](const auto &b){return b.type==BuffPoisoned && owned(b.sourceId);});
    }
}
float wound(World &w,Creature &target,Creature *attacker,float damage) {
    const auto &e=target.m_entityData;
    const int t=e.questZone[2];
    if(!active(w) || !marked(t) || damage<=0.f)return damage;
    if(w.m_client || !foe(t) || e.hostilityType!=HostilityEnemy || slain(w,t) ||
       !std::isfinite(damage))return 0.f;
    if(attacker) {
        const auto &who=attacker->m_entityData;
        if(attacker->m_awaitingField || who.hostilityType==HostilityEnemy ||
           (who.hostilityType==HostilityPet && !contributor(w,target,attacker)) ||
           (who.hostilityType==HostilityFriendlyNpc && marked(who.questZone[2])) ||
           district(int(who.position[0])/256,int(who.position[1])/256)!=area(t))return 0.f;
    }
    const bool boss=slot(t)==Boss;
    const Pose pose=Pose(e.buildingModel);
    const float full=target.maxHP();
    if(boss) {
        // The outer causeway is a way past the arena, not a firing position.
        if(!e.speechExpression || pose==Pose::Waken)return 0.f;
        if(attacker && attacker!=&target && !fight::inCourt(area(t),attacker->m_entityData,33.f))return 0.f;
    }
    // More than one hit may arrive between decisions. Once a foe is engaged,
    // preserve its transformation even against simultaneous finishing blows.
    if(pose==Pose::Transform)return 0.f;
    // A ranged opener or two simultaneous hits may arrive one tick before
    // the ambush wakes. Preserve the first cut even on that initial packet.
    const int stop=fight::boundary(kind(t),e.speechExpression?e.speechExpression:1);
    if(stop)damage=(std::min)(damage,(std::max)(0.f,e.hp-full*stop*.01f));
    // Preserve differences between builds below the ceiling. A traveler with
    // late-game gear can end ordinary encounters fast, while a transformed
    // boss always has an opportunity to telegraph its second moveset.
    const float hitCeiling=boss?(pose==Pose::Recoil || e.stunTime>0?.18f:.105f):.72f;
    return (std::min)(damage,full*hitCeiling);
}
void fall(World &w,Creature &enemy,ServerUpdates &out) {
    const auto &e=enemy.m_entityData;
    const int t=e.questZone[2];
    if(!active(w) || !foe(t))return;
    const int s=area(t);
    const auto ink=fight::tint(s);
    const auto floor=fight::feet(e);
    const float width=e.appearance.size[0];
    fight::mote(out,floor,ink,.115f,7,width*.49f,2.6f,ParticleLitCube);
    if(slot(t)!=Boss)return;
    const int material=fight::stuff(s,fight::Wait);
    tell::impact(&out,floor,width+3.f,.55f);
    tell::spray(&out,material,e.position,width+4.f,3.2f,0.f,1050,ink[0],ink[1],ink[2]);
    fight::sound(out,floor,SoundDisenchant2,.47f+.014f*s,.97f);
    // A procession of fragments rises from the body to the broken halo.
    for(int i=0;i<9;++i) {
        const float a=i*fight::Tau/9.f;
        const float radius=1.2f+.2f*i;
        const auto top=e.position+fight::Point(std::cos(a)*radius,std::sin(a)*radius,4.f+.5f*i);
        tell::hurl(&out,s==0?tell::BodySeed:s==6?tell::BodyBone:tell::BodyShard,material,
                   floor,top,820+115*i,.31f,.66f,ink[0],ink[1],ink[2]);
    }
}
void hazards(World &w,const std::list<Creature *> &players,int ms,ServerUpdates &out,std::set<Zone *> &zones) {
    if(!active(w) || w.m_client || ms<=0)return;
    // Each plate ticks from first contact. A newcomer always gets the same
    // warning, even when a remote party member triggered a different vent.
    constexpr int Exposure=-48325; // Independent of the other overworld hazard timer.
    for(auto *p:players) {
        if(!fight::player(p))continue;
        auto &e=p->m_entityData;
        const auto foot=fight::feet(e);
        const int x=int(foot[0]),y=int(foot[1]),s=district(x/256,y/256);
        auto &cd=p->m_skillCooldowns;
        const auto found=cd.find(Exposure);
        if(s<0 || !hazard(s,x,y) || std::abs(float(foot[2]-sites[s].z))>1.6f ||
           !(e.flags&(1<<CreatureFlagOnGround)) || e.rollTime>0) {
            if(found!=cd.end())cd.erase(found);
            continue;
        }
        const auto ink=fight::warning(s);
        const int period=s==5?1120:s==7?1180:s==8?900:1030;
        const int material=fight::stuff(s,fight::Wait);
        if(found==cd.end()) {
            cd[Exposure]=period;
            fight::sound(out,foot,s==8?SoundLever:s==9?SoundFireTrap:s==7?SoundMagic02:SoundStepWater,
                         .66f,.5f);
            fight::mote(out,foot,ink,.11f,5,.78f,1.3f);
            continue;
        }
        const int left=found->second;
        if(left>0) {
            if(left/150!=(left+ms)/150)
                tell::mark(&out,tell::Circle,foot,1.5f,1.f-float(left)/period,0.f,0.f,ink[0],ink[1],ink[2],.7f,material);
            continue;
        }
        found->second=period;
        tell::flash(&out,tell::Circle,foot,1.5f,0.f,0.f,ink[0],ink[1],ink[2],.87f,material);
        fight::sound(out,foot,s==8?SoundSpikeTrap:s==9?SoundFireHit:s==7?SoundChannelHit:SoundWatersplash,.93f,.74f);
        const bool cold=s==7 && elixir::active(*p,elixir::Frostward);
        if(s==5 && elixir::active(*p,elixir::Antidote))continue;
        const float scale=s==9?.12f*elixir::groundWard(*p):s==8?.12f:s==5?.052f:cold?.033f:.068f;
        HitPacket burn;
        burn.attackerId=0;burn.targetId=p->m_id;burn.position=foot;
        burn.damage=p->maxHP()*scale;
        if(s==7 && !cold)tell::afflict(w,*p,tell::StatusSlow,950,&out);
        if(s==8)burn.stunTime=180;
        // A guest receives this packet through applyHit. The local hero
        // instead needs one floating number for the HP actually lost.
        const float before=e.hp;
        w.applyHit(burn,&out,&zones);
        if(p==w.m_localPlayer) {
            burn.damage=before-(std::max)(0.f,e.hp);
            if(burn.damage>0.f)out.hits.push_back(burn);
        }
    }
}
} // namespace cube::wick
