// Host choreography for the campaign. No AI timer or mutable cast is shared
// between worlds. Spawn::clone gives each living foe its own Fight below.
#include "cube/VigilCombatPlan.h"
#include "cube/VigilAttention.h"
#include "cube/VigilAffinities.h"
#include "cube/VigilDelivery.h"
#include "cube/VigilReach.h"
#include "cube/Venom.h"
#include "cube/VigilLand.h"
#include "cube/VigilRoster.h"
#include "cube/VigilRosterSpec.h"
#include "cube/VigilRuntime.h"
#include "cube/VigilRules.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/World.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include "cube/FoeTactics.h"
#include "cube/FoeCries.h"
#include "cube/PackCall.h"
#include "cube/PartyDowned.h"
#include "cube/FoeBolt.h"
#include "cube/SmokeCover.h"
#include "cube/Elixirs.h"
#include <algorithm>
#include <cmath>

namespace cube::vigil {
namespace fight {
using Point = plasma::Vector<3,Fixed>;
using Vec = plasma::Vector<3,float>;
using Body = Creature::EntityData;
constexpr float Tau=6.28318530718f;

Vec tint(int site) {
    // Impact colors follow the weapons and environmental lighting.
    static const Vec colors[Count]={
        {.95f,.6f,.28f},{1.f,.7f,.35f},{.53f,.84f,1.f},{.92f,.64f,.15f},{.71f,.34f,1.f},
        {.95f,.16f,.1f},{1.f,.31f,.12f},{.95f,.81f,.16f},{1.f,.22f,.03f},{.75f,.23f,1.f},
        {.27f,.66f,1.f},{.64f,.75f,.53f},{1.f,.23f,.09f},{1.f,.53f,.12f},{1.f,.87f,.17f},
        {.98f,.6f,.26f},{.33f,.92f,.83f},{1.f,.13f,.04f},{.96f,.61f,.23f},{1.f,.94f,.31f},
        {1.f,.4f,.03f},{.7f,.81f,1.f},{.43f,.73f,1.f},{.66f,.43f,1.f},{.81f,.58f,.42f},
        {1.f,.33f,.06f},{.87f,.86f,.5f},{.92f,.87f,.23f},{.52f,.33f,1.f},{1.f,.15f,.18f}
    };
    return colors[site];
}
Vec warning(int site) {
    switch(site) {
    case 0:case 2:case 4:case 16:case 22:case 23:return {1.f,.23f,.13f};
    case 6:case 7:case 10:case 11:case 12:case 28:return {1.f,.71f,.18f};
    case 3:case 14:case 19:case 27:return {.47f,.33f,1.f};
    default:return {.24f,.86f,1.f};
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
float faceYaw(float current,float target,int milliseconds,bool guest) {
    // Opposite players often occupy the same attack chain. The signed
    // shortest arc also turns at 180 degrees, where asin(sin(delta)) stalls.
    if(milliseconds<=0)return current;
    const float arc=std::remainder(target-current,360.f);
    const float dt=float((std::clamp)(milliseconds,0,80));
    const float cap=(guest?1.08f:1.32f)*dt;
    const float follow=1.f-std::exp(-(guest?.027f:.042f)*dt);
    const float step=std::abs(arc)<.05f?arc:arc*follow;
    return std::remainder(current+(std::clamp)(step,-cap,cap),360.f);
}
bool floorUnder(World &w,const Point &center,const Body &e) {
    const Fixed z=center[2]-Fixed(.5f*e.appearance.size[2]);
    for(int i=0;i<3;++i)
        if(w.getBlock(center[0],center[1],z-(i+.25f),nullptr).isSolid())return true;
    return false;
}
bool inCourt(const World &w,int s,const Body &e,float radius) {
    const auto &site=sites[s];
    return distance(e.position,Point(site.x(),site.y()-48,site.z))<=radius &&
           std::abs(float(feet(e)[2]-courtBase(*w.m_vigil,s)))<18.f;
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

// Cap the body before the 32-block rescue boundary, not the attack. A
// supported target on the outer lip still gets the telegraph and impact.
// Never extend the impact past a blocked gate or unsupported end of a path.
template<class Clearance>
Point travelRoute(Footprint &field,Move move,const Point &start,const Point &launch,
                  const Vec &dir,float reach,float body,int site,bool bounded,Clearance open) {
    const auto &area=sites[site];
    const Point center(area.x(),area.y()-48,area.z);
    const float limit=bounded?(std::max)(31.25f,distance(start,center)):0.f;
    Point landing=start,contact=start;
    for(float i=.45f;i<=reach+.1f;i+=.45f) {
        const Point step=start+Point(dir*i);
        const int state=open(step);
        if(state<0)break;
        if(!state)continue;
        contact=step;
        if(!bounded || distance(step,center)<=limit)landing=step;
    }
    const float length=distance(start,contact);
    if(move==Rush || move==Rampage)
        field.put(Stamp::Bar,launch,dir,length+body+1.f,(move==Rush?1.22f:2.25f)+body*.5f);
    else field.put(Stamp::Disc,launch+Point(dir*length),dir,body+(move==Dive?4.9f:3.4f));
    return landing;
}
Point travelFrame(const Point &start,const Point &destination,Move move,float t) {
    const float height=move==Dive?4.9f:move==Pounce?2.4f:0.f;
    return start+Point(Vec(destination-start)*flightDistance(t))+Point(0,0,height*4.f*t*(1.f-t));
}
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
    const bool first=boss && area(actor.m_entityData.questZone[2])==0;
    const float base=std::clamp(raw,full*(first?.10f:boss?.125f:.08f),full*(first?.14f:boss?.17f:.118f));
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
    const int id=kind(e.questZone[2]);
    const bool magic=m==Hex || (m==VolleyFire && id==152);
    using F=atelier::Form;
    const auto shape=atelier::castList[id].form;
    const bool wet=shape==F::Toad || shape==F::Spider || shape==F::Slug || shape==F::Basilisk ||
                   shape==F::Serpent || shape==F::Eel || shape==F::Salamander;
    const Vec glow=id>=160 && id<=162?Vec(.15f,.72f,1.f):tint(s);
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
            shot.element=(s==6 || s==12)?ElementEarth:ElementElectric;
            shot.unused38=cube::foe::bolt::pack(glow,(s==6 || s==12)?cube::foe::bolt::Liquid:cube::foe::bolt::Magic);
        } else {
            shot.unused38=cube::foe::bolt::pack(glow,wet?cube::foe::bolt::Liquid:cube::foe::bolt::Mineral);
        }
        if(s==22 || s==23)shot.slowedTime=640;
        w.m_projectiles.push_back(shot);
        out.projectiles.push_back(shot);
    }
    sound(out,at,magic?SoundMagic02:wet?SoundWaterSplash01:SoundSalvo2,m==Draw?.78f:1.07f);
}

// Hand timing offsets in milliseconds. Heavy bodies commit longer. Fury
// chains shorten their recovery between swings and yield at the finisher.
Rhythm cadence(int k,int stage,Move m,unsigned cursor) {
    const bool thrust=m==Pierce || m==Rush || m==Rampage;
    const bool high=m==Crush || m==Sunder;
    switch(k) {
    case 0:return stage==1?Rhythm{m==Pierce?115:40,m==Slash?-65:60}:Rhythm{m==Talons?75:0,m==Dive?140:60};
    case 2:return stage==2 && m==Rush?Rhythm{cursor==1?240:-90,cursor<=2?-355:35}:Rhythm{50,m==Torrent?310:0};
    case 3:return {m==Grasp?175:210,high?195:110};
    case 4:return {m==Shards?110:-45,m==Hex?-125:85};
    case 5:return {m==Eclipse?365:0,m==Choir?215:80};
    case 6:return {m==Dive?35:-55,m==Slash || thrust?-115:m==Dive?140:0};
    case 7:return {high?225:180,m==Hook?70:190};
    case 8:return {high?150:95,stage==2?240:90};
    case 9:return {m==Backcut?-75:m==Dive?30:0,m==Slash || thrust?-155:0};
    case 10:return {m==Rain?260:90,m==Lance?225:50};
    case 12:return {high?280:120,high?355:160};
    case 13:return {m==Grasp?330:m==Wheel?215:60,m==Slash?-70:m==Maelstrom?165:0};
    case 14:return {high?180:m==Lightning?120:30,high?110:35};
    case 15:return {m==Slash?-80:30,m==Cinders?65:-40};
    case 16:return stage==2?Rhythm{-55,thrust?-260:70}:Rhythm{155,150};
    case 17:return {m==Kick?-145:m==Uppercut?-95:0,thrust || m==Kick?-165:m==Wheel?160:0};
    case 18:return {280,210};
    case 19:return stage==1?Rhythm{85,150}:Rhythm{m==Pierce?295:180,50};
    case 20:return {m==Uppercut?-65:0,stage==2 && (m==Slash || m==Backcut || m==Uppercut)?-130:50};
    case 22:return {20,m==Pierce?40:10};
    case 23:return {m==Hook?150:stage==3?-50:20,m==Hook?-70:m==Dive?110:15};
    case 25:return {m==Lance?320:25,m==Dive?190:10};
    case 27:return {m==Seams?140:0,thrust?-70:15};
    case 28:return {m==Lance?380:85,m==Lance?650:m==Flame?315:150};
    case 29:return {m==Dive?45:0,m==Slash && stage>1?160:m==Wingbeat?15:35};
    case 180:return {m==Pierce?145:25,m==Backcut?-90:55};
    case 181:case 186:return {m==Hex?-60:20,m==Hex?-80:115};
    case 182:case 184:return {-35,thrust?-175:-70};
    case 183:case 188:case 189:case 190:return {high?190:70,high?165:0};
    case 185:case 187:return {m==Draw?35:-45,arrow(m)?-130:15};
    case 35:case 39:case 46:case 47:case 52:case 55:case 57:case 61:case 65:case 66:
    case 71:case 75:case 82:case 84:case 88:case 94:case 99:case 101:case 119:case 121:
    case 123:case 130:case 134:case 135:case 141:case 150:case 156:case 174:return {high?160:100,145};
    case 34:case 41:case 56:case 58:case 60:case 64:case 73:case 79:case 81:case 95:
    case 106:case 107:case 114:case 125:case 126:case 139:case 144:case 147:case 148:
    case 158:case 159:case 171:case 172:case 173:return {-65,m==Rush?-175:-50};
    case 44:case 45:case 83:case 93:case 103:case 109:case 111:case 133:case 154:
    case 155:return {m==Kick?-60:thrust?105:0,thrust?-85:10};
    case 97:case 98:case 105:case 118:case 120:case 124:case 127:case 149:case 152:
    case 153:case 157:case 178:case 179:return {130,190};
    default:return {};
    }
}

Rhythm duration(int t,int stage,Move m,unsigned cursor,bool hot) {
    const int site=area(t),id=kind(t);
    const bool lead=principal(t),member=subordinate(t);
    Rhythm span{motion[m].wind,motion[m].rest};
    if(m==Rise && !lead)span.wind=410;
    if(m==Molt)span.wind=id==3?2300:lead?1450:870;
    if(motion[m].power<=0.f)return span;
    // Only the approach accelerates in a later phase. Preserve each
    // authored recovery window, including the introductory openings.
    const int pace=site==0?127:stage==3?86:stage==2?93:lead?100:member?116:107;
    const auto timing=cadence(id,stage,m,cursor);
    span.wind=(std::max)(330,span.wind*pace/100+timing.wind);
    span.rest=(std::max)(145,span.rest+timing.rest);
    if(site==0 && lead)span.rest+=185;
    if(member)span.rest+=420;
    if((id==25 && stage==1) || id==175) {
        if(hot)span.rest=(std::max)(240,span.rest-130);
        else {span.wind+=180;span.rest+=395;}
    }
    return span;
}
Repeats repeats(int id,int stage,Move m) {
    switch(m) {
    case Hail:case Rain:return {3,470};
    case Maelstrom:return {3,420};
    case Flail:return {2,395};
    case Frenzy:return {1,360};
    case Ashfall:return {2,510};
    case Lightning:return {1,570};
    case VolleyFire:return {2,345};
    case Inward:return {2,475};
    case Hammerfall:return {3,285};
    case Lance:if(id==28)return {1,715};break;
    case Slash:case Backcut:if(id==29 && stage>=2)return {1,240};break;
    default:break;
    }
    return {0,1};
}
int actionByte(Rhythm span,int elapsed,Repeats beats) {
    if(elapsed<=0 || !span.wind)return 0;
    if(elapsed>=span.wind+span.rest)return 255;
    if(!span.rest)return 255*elapsed/span.wind;
    if(elapsed<span.wind)return 160*elapsed/span.wind;
    const int past=elapsed-span.wind;
    int byte=95*past/span.rest;
    // Crossing a non-integer sub-hit must advance the wire sample on
    // this tick, not one packet later when integer truncation catches up.
    if(beats.count) {
        const int last=(std::min)(beats.count,past/beats.spacing)*beats.spacing;
        byte=(std::max)(byte,(95*last+span.rest-1)/span.rest);
    }
    return 160+byte;
}
float frame(MotionTrack &track,const void *owner,unsigned long long now,int milliseconds,
            int stage,Move move,int wire,Rhythm span,Repeats beats) {
    // Never mutate the entity or age the clock during after-image draws.
    // A first sighting, new action or reappearance starts at the observed
    // byte even in the middle of a long windup.
    const bool same=track.owner==owner && now>=track.stamp && now-track.stamp<=180 &&
                    track.move==move && track.stage==stage && wire>=track.wire;
    if(milliseconds<=0)return same?track.progress:float(wire);
    const int dt=(std::min)(80,milliseconds);
    if(!same || !stage || move==Wait || !span.wind) {
        track={owner,now,int(move),stage,wire,0,float(wire)};
        return track.progress;
    }
    const bool loading=span.rest && wire<160;
    const float speed=span.rest?(loading?160.f/span.wind:95.f/span.rest):255.f/span.wind;
    float boundary=loading?159.f:255.f;
    float edge=0.f;
    if(span.rest && !loading) {
        edge=160.f;
        for(int i=1;i<=beats.count;++i) {
            const float due=160.f+95.f*(i*beats.spacing)/span.rest;
            if(due>wire) {
                boundary=(std::max)(float(wire),due-.05f);
                break;
            }
            edge=due;
        }
    }
    // Advance through quantization, but coast for no more than 32 ms on
    // packet loss. Preserve a monotone clock through a late correction.
    track.age=wire==track.wire?(std::min)(32,track.age+dt):0;
    const float ceiling=(std::min)(boundary,wire+32.f*speed);
    const float target=(std::min)(ceiling,wire+track.age*speed);
    const float predicted=track.progress+dt*speed;
    const float corrected=target+(predicted-target)*std::exp(-.030f*dt);
    float floor=(std::max)(track.progress,wire-23.f*speed);
    floor=(std::max)(edge,floor);
    track.progress=(std::max)(floor,(std::min)(corrected,ceiling));
    track.stamp=now;track.wire=wire;
    return track.progress;
}

// A contact pose is a crossing, not the end of a tween. First sink the
// haunches, then drive the chest through the target and let the extremity
// overtake it. Like the native combo curves, the active arc has velocity at
// impact. All offsets use the rig's own units (the model scales them once).
Stroke strikePose(int id,int stage,Move move,float progress,Rhythm span,Repeats beats) {
    Stroke s;
    if(unsigned(id)>=castSize || unsigned(move)>=MoveCount || !span.wind)return s;
    using F=atelier::Form;
    const auto &animal=atelier::castList[id];
    const auto form=animal.form;
    const bool low=atelier::crawler(form);
    // Match the dormant moth and unfeathered chick sculptures.
    const bool wings=atelier::winged(form) && id!=143 && id!=175 &&
        ((id!=25 && id!=62) || stage>1);
    const bool fore=atelier::hasHands(form),hind=atelier::hasLegs(form);
    const bool linked=(id==169 && stage>=2) || (id==170 && stage==1);
    const Pose pose=motion[move].pose;
    auto clamp=[](float t){return std::clamp(t,0.f,1.f);};
    auto ease=[&](float t){t=clamp(t);return t*t*(3.f-2.f*t);};
    const float t=clamp(progress/255.f);
    constexpr float pi=Tau*.5f;
    if(move==Hallow) {
        // The heal has no impact byte. The creature draws its limbs
        // inward and rises in the very same interval as the host effect.
        const float open=ease(t*3.f)*(1.f-ease((t-.64f)/.36f));
        const float lift=std::sin(pi*t)*open;
        s.root[2]=1.72f*lift;s.body[0]=9.f*open;s.head[0]=24.f*lift;
        s.left={2.f*open,1.3f*lift,3.1f*open};s.right=s.left;s.right[0]*=-1;
        s.wing=wings?-27.f*lift:0.f;s.jaw=15.f*open;s.active=open;s.inflate=.08f*lift;
        return s;
    }
    if(!span.rest || !motion[move].power || progress<=0.f || progress>=255.f)return s;
    const bool spit=(pose==Pose::Shoot && move!=Rain) || move==Hex || move==Cinders;
    const bool cast=pose==Pose::Cast || pose==Pose::Breath || move==Rain;
    const bool leap=pose==Pose::Leap;
    const bool ram=pose==Pose::Charge;
    const bool heavy=pose==Pose::Slam || leap;
    const bool arc=pose==Pose::Cut || pose==Pose::Reverse || pose==Pose::Sweep;
    const bool swat=arc && move!=Kick && move!=Bite && move!=Tail && move!=Wingbeat;
    const bool returnCut=move==Flail || move==Frenzy || move==Maelstrom ||
        ((move==Slash || move==Backcut) && beats.count);
    const bool breath=pose==Pose::Breath || move==Fog;
    const float bulk=clamp((animal.scale-.74f)*.50f);
    const float side=pose==Pose::Reverse || move==Hook || move==Grasp?-1.f:1.f;
    const float power=(1.f+.065f*clamp(float(stage-1)))*(.92f+.10f*bulk);
    // Hook, spray and falling shards are already in the air 300 ms
    // before contact. Show the launch, then sustain or catch the spell.
    const bool launched=breath || move==Hook || move==Choir || move==Rime ||
        move==Bell || move==Shards || move==Lightning || move==Rain ||
        move==Hail || move==Ashfall;
    const float swing=move==Bite?92.f:move==Kick?104.f:move==Uppercut?152.f:
        move==Wheel || move==Maelstrom?184.f:move==Draw?100.f:spit?86.f:
        heavy?174.f:cast?173.f:ram?122.f:pose==Pose::Lunge?111.f:130.f;
    const float release=(std::min)(span.wind*.53f,swing+bulk*(heavy?43.f:20.f));
    const float pre=span.wind*(progress/160.f-1.f);
    const float post=(std::max)(0.f,(progress-160.f)*span.rest/95.f);
    const float ms=pre<0.f?pre:post;
    const float cycle=beats.count?std::clamp(post/beats.spacing,0.f,float(beats.count)):0.f;
    const float beat=cycle-std::floor(cycle);
    const float last=float(beats.count*beats.spacing);
    const float recovery=(std::max)(1.f,span.rest-last);
    const float after=post-last;
    const float stall=(std::min)(recovery*.24f,heavy?92.f:spit?35.f:55.f);
    const float relax=ease((after-stall)/(recovery-stall));
    const float fade=1.f-relax;
    const float approach=clamp((span.wind+pre)/(span.wind-release));
    // Two beats of anticipation leave a readable pause before release,
    // without freezing a long cast on its fully cocked key.
    const float ready=.71f*ease(approach*1.49f)+.29f*ease((approach-.38f)/.62f);
    const float plant=std::sin(pi*ease(approach*1.56f));
    const float u=clamp(1.f+pre/release);
    const float sweep=u*u*(2.f-u);
    const float step=ease(1.f+pre/(release+(heavy?91.f:62.f)));
    const float lead=(step-sweep)*ready;
    const float rebound=std::sin(pi*beat);
    const float reload=rebound*rebound*(returnCut?.75f:spit?.86f:move==Lightning?.65f:.36f);
    const float forward=(sweep-reload)*fade;
    const float back=(ready*(1.f-sweep)+reload)*fade;
    const float active=back+forward;
    const float lag=std::sin(pi*u)*ready+rebound*rebound;
    const float delta=ms<0.f?ms:post-beats.spacing*std::round(cycle);
    const float punch=ease(1.f-std::abs(delta)/(delta<0?46.f:heavy?139.f:96.f))*fade;
    const float past=beats.count && cycle<beats.count?beat*beats.spacing:post-last;
    const float carry=(std::min)(recovery*.50f,heavy?151.f:spit?104.f:125.f);
    // Velocity continuing past the target and a slower counter-swing.
    // Going into the next repeat, return to the loaded side early.
    const float trail=clamp(past/carry);
    const float over=trail*(2.f-trail)*(1.f-.77f*trail)*fade*
        (beats.count && cycle<beats.count?1.f-ease(beat*1.94f):1.f);
    const float catchUp=std::sin(pi*relax);
    const float bounce=over-.38f*catchUp;
    const float air=travel(move)?clamp(1.f+pre/flightTime(move)):0.f;
    const float sail=4.f*air*(1.f-air);
    const float sling=launched?ease((ms+435.f)/166.f)*(1.f-ease((ms+295.f)/282.f)):0.f;
    const float roll=returnCut?std::cos(pi*cycle):1.f;
    const float hand=side*roll;
    const float cross=hand*(forward-back+1.25f*lead+.51f*bounce);
    const float push=forward+lead+.37f*bounce;
    const float spread=low?.86f:1.f;
    const float torso=linked?.26f:1.f;
    s.load=back;s.drive=forward;s.active=active;s.impact=punch;
    s.root={-.51f*cross,1.14f*push-1.23f*back,
            -.54f*plant-.59f*back-.72f*punch+.35f*catchUp};
    s.body={7.f*(back-push)-5.f*lead,4.6f*cross,8.f*cross};
    s.head={4.f*(push-back),-2.8f*cross,-5.f*cross};
    s.neck={.32f*cross,.68f*push-.58f*back,-.54f*lead+.39f*bounce};
    s.tail={-14.f*back+8.f*push,0.f,-18.f*cross+11.f*hand*bounce};
    s.squash=.066f*back+.062f*punch-.036f*lag;
    s.inflate=.032f*back-.017f*punch;
    s.heelL=1.12f*plant+.86f*catchUp;
    s.heelR=1.36f*lag+.48f*over;
    s.swingL=16.f*back-11.f*push;s.swingR=-11.f*back+16.f*push;
    // Keep one paw on the ground. The other sweeps an outside arc,
    // through the forward plane, then folds back under the shoulders.
    s.left={-.37f*back,.8f*back-.99f*push,.92f*plant+.4f*catchUp};
    s.right={.37f*back,-.98f*back+.74f*push,1.04f*lag+.55f*over};
    if(swat) {
        const float radius=pose==Pose::Sweep?1.30f:move==Talons?1.17f:.96f;
        const float lift=move==Uppercut?6.f*push-2.2f*back:move==Talons?
            4.5f*back-1.3f*push:move==Seams?3.6f*push:2.35f*back+.5f*push;
        const float drag=move==Reprisal?1.37f:1.f;
        const float twist=(move==Maelstrom?14.f:24.f)*radius;
        s.body[2]+=twist*cross;s.head[2]-=twist*.48f*cross;
        s.body[1]+=6.3f*hand*(lag-bounce);
        s.neck+={-1.53f*cross,2.04f*push+.96f*lag,.53f*lift};
        s.jaw+=20.f*back+11.f*lag;
        for(float sign:{-1.f,1.f}) {
            auto &paw=sign>0?s.right:s.left;
            auto &claw=sign>0?s.turnR:s.turnL;
            const float strike=.5f+.5f*sign*hand;
            paw+=Vec(sign*(1.8f*back+2.9f*lag-3.7f*push)*radius,
                     5.3f*push*drag+2.2f*lag-1.6f*back,lift+2.6f*lag+.77f*over)*strike;
            paw[1]-=1.42f*push*(1.f-strike);
            claw+=Vec(33.f*back-53.f*push+21.f*lag,sign*21.f*back,
                      sign*35.f*(push-back))*strike;
        }
        if(move==Maelstrom) {
            // One full turn per server sweep. Retain the final whole
            // turn through recovery for native shortest-arc rotation.
            s.spin=360.f*(cycle+.045f*std::sin(Tau*beat));
            s.heelL+=1.48f*rebound;s.heelR+=1.39f*rebound;
            s.left[0]-=3.11f*active;s.right[0]+=3.11f*active;
        }
    } else if(move==Bite) {
        // Neck reaches first. The upper and lower jaws meet at the
        // contact tick and separate again as the head recoils.
        s.neck+={.98f*cross,4.3f*forward+1.32f*punch-1.68f*back,.9f*back-.8f*punch};
        s.head[0]+=21.f*back-17.f*push+14.f*bounce;
        s.body[0]-=8.f*lead;s.jaw+=43.f*back+17.f*lag+21.f*over;
        s.left[0]-=1.1f*back;s.right[0]+=1.1f*back;
    } else if(move==Kick) {
        s.body[1]-=11.f*push;s.body[0]+=23.f*push;
        s.swingR+=72.f*forward-25.f*back-28.f*over;
        s.heelR+=2.62f*back+2.2f*lag+.88f*push;
        s.right[1]-=2.8f*push;s.left[1]+=1.55f*push;
    } else if(move==Tail && form==F::Toad) {
        // Plant the forefeet and scatter grit into the same rear fan as
        // a sweeping tail. The second webbed foot follows the first.
        const float tuck=back+.55f*lag;
        s.root[1]+=.87f*push;s.root[2]+=.62f*tuck;s.body[2]+=12.f*cross;
        s.left[1]+=1.26f*tuck;s.right[1]+=1.08f*tuck;
        s.rearL={1.6f*back-2.6f*push,2.4f*tuck-4.4f*push,1.34f*lag+1.21f*push};
        s.rearR={-1.6f*back+2.6f*push,2.9f*tuck-4.1f*push-1.24f*over,1.61f*lag+1.21f*push};
        s.swingL*=.32f;s.swingR*=.32f;
    } else if(move==Tail) {
        s.tail[2]+=93.f*cross;s.tail[0]+=23.f*back-18.f*push;
        s.body[2]-=56.f*cross;s.head[2]+=31.f*cross;
        s.root[0]-=1.42f*cross;s.swingR+=21.f*cross;
    } else if(move==Wingbeat && !wings) {
        // Grounded creatures produce the forward gust with a tusk toss
        // or by fanning their scales and striking the ground together.
        const bool tusks=form==F::Mammoth;
        const float gather=back+.48f*lag;
        s.body[0]+=(tusks?-16.f:17.f)*(gather-push);
        s.head[0]+=tusks?28.f*push-21.f*back:-13.f*push;
        s.neck[1]+=1.77f*push;s.neck[2]+=tusks?1.7f*push-1.43f*back:.74f*back;
        s.root[2]+=1.31f*back-.59f*punch;
        s.left+={-2.25f*lag,2.76f*push,4.28f*gather-.81f*punch};
        s.right+={2.25f*lag,2.76f*push,4.28f*gather-.81f*punch};
        s.tail[0]+=28.f*push;s.jaw+=20.f*punch;
        s.inflate+=.09f*back;s.squash+=.07f*punch;
    } else if(move==Wingbeat) {
        s.neck[1]-=1.33f*back;s.head[0]+=15.f*push;
        s.root[2]+=1.3f*back-.71f*punch;s.body[0]-=13.f*push;
        s.wing+=20.f*push-38.f*back-21.f*lag-30.f*over;
        s.left[0]-=2.f*back;s.right[0]+=2.f*back;
    } else if(spit) {
        const float draw=move==Draw?1.4f:move==Cinders?1.25f:1.f;
        const float recoil=draw*(1.36f*over-.53f*catchUp);
        s.body[0]+=7.f*back-10.f*push+13.f*recoil;
        s.root[1]-=1.5f*recoil;
        s.neck+={0.f,2.47f*forward-1.8f*back-1.94f*recoil,1.31f*back+.81f*recoil};
        s.head[0]+=12.f*back-7.f*punch+12.f*recoil;
        s.jaw+=13.f*back+33.f*punch+15.f*over;
        s.inflate+=.11f*back*draw-.05f*punch;
        s.left[0]-=1.7f*back;s.right[0]+=1.7f*back;
        if(move==Volley || move==VolleyFire) {
            s.head[2]+=18.f*(move==Volley?cross:rebound*std::sin(pi*cycle));
            s.tail[2]-=23.f*lag;
        }
    } else if(cast) {
        const float channel=std::sin(Tau*(approach+cycle))*active;
        const float high=move==Hail || move==Rain || move==Ashfall ||
                         move==Bell || move==Choir || move==Howl || move==Eclipse?1.f:0.f;
        const float circle=move==Sigils || move==Halo || move==Inward?1.f:0.f;
        const float reach=move==Siphon?-forward:push;
        const float gather=back-.75f*sling;
        s.root[2]+=high*1.64f*gather+.83f*rebound-.41f*punch;
        s.body[0]+=11.f*gather-(breath?14.f:9.f)*reach;
        s.body[2]+=circle*29.f*channel+(move==Torrent?24.f*cross:0.f);
        s.head[0]+=(high*19.f+11.f)*gather+10.f*rebound-13.f*reach;
        s.head[2]+=8.f*channel+(move==Lance?26.f*std::sin(pi*cycle)*forward:0.f);
        s.neck+={1.32f*channel,(breath?2.93f:1.95f)*reach+2.f*sling,1.43f*gather+.94f*rebound};
        s.jaw+=14.f*back+20.f*sling+(breath?33.f:19.f)*forward+8.f*punch;
        s.inflate+=(move==Howl?.15f:.09f)*back+.06f*rebound;
        s.wing-=24.f*gather+14.f*rebound;
        s.left+={-2.f*gather+3.6f*circle*push,3.48f*reach,3.8f*back+1.33f*channel+1.44f*rebound};
        s.right+={2.f*gather-3.6f*circle*push,3.48f*reach,3.8f*back-1.33f*channel+1.44f*rebound};
        s.turnL[1]-=37.f*back+29.f*channel;s.turnR[1]+=37.f*back-29.f*channel;
    } else if(heavy) {
        const float weight=move==Sunder?1.25f:move==Coin?.84f:1.f;
        const float rise=back+.48f*lag+.32f*sail;
        const float drop=weight*(push+.43f*punch);
        s.body[0]+=16.f*rise-13.f*drop;
        s.head[0]-=12.f*rise+6.f*punch;
        s.root[2]+=1.36f*rise-.46f*drop+.31f*rebound;
        s.neck[2]+=1.1f*rise-.97f*punch;
        s.jaw+=25.f*back+13.f*lag;
        s.squash+=.063f*punch-.064f*lag;
        s.left+={-1.34f*rise,3.55f*push+2.4f*lag,5.2f*rise-.85f*drop+1.22f*rebound};
        s.right+={1.34f*rise,4.1f*push+2.7f*lag,6.1f*rise-.85f*drop+1.36f*rebound};
        s.turnR[0]+=52.f*rise-56.f*push;s.turnL[0]+=47.f*rise-50.f*push;
        if(move==Lightning) {
            // Launch the falling shard 300 ms before the ground strike.
            s.head[0]+=22.f*sling;s.neck[2]+=1.42f*sling;
            s.right[2]+=2.8f*sling;s.jaw+=15.f*sling;
        }
        if(move==Lightning || move==Hammerfall) {
            s.turnR[1]+=22.f*cross;s.right[2]+=2.4f*rebound;
            s.head[2]+=13.f*std::sin(pi*cycle)*active;
        }
        if(move==Grave || move==Cell) {
            s.left[0]-=3.44f*push;s.right[0]+=3.44f*push;s.root[2]-=.67f*punch;
        }
    } else {
        // Straight thrust, hook, charge or a two-claw snare.
        const bool hook=move==Hook;
        s.neck[1]+=3.45f*push-1.11f*back+1.2f*sling-1.73f*over;
        s.head[0]-=11.f*push;s.body[0]-=(ram?16.f:9.f)*push;
        s.body[2]+=hook?22.f*cross:6.f*cross;
        s.jaw+=18.f*back+13.f*punch;
        s.right+={hook?3.27f*lag:0.f,(ram?1.7f:4.1f)*push-1.55f*back,1.7f*lag+.7f*back};
        if(hook || move==Grasp) {
            s.left+={-3.1f*back+4.34f*push,6.1f*push+2.f*sling-4.4f*over,3.14f*lag+1.1f*back};
            s.turnL[2]+=51.f*cross;s.turnR[2]-=39.f*cross;
            if(!hook)s.right[0]-=3.8f*push;
        }
    }
    if(leap) {
        // Flight and touchdown follow the host's swept trajectory.
        // No second visual jump: only tuck, extension and absorption.
        const float reach=sail*(2.f*air-1.f);
        s.neck[1]+=1.2f*sail;s.head[0]-=19.f*reach;
        s.body[0]-=39.f*reach;s.tail[0]+=27.f*sail;
        s.swingL+=36.f*sail;s.swingR+=39.f*sail;
        s.heelL+=2.19f*sail;s.heelR+=2.06f*sail;
        s.left[1]+=3.f*reach;s.right[1]+=3.f*reach;
        s.squash+=.14f*back*(1.f-sail)-.18f*sail+.07f*punch;
        s.wing-=29.f*sail;s.jaw+=14.f*sail;
    } else if(ram) {
        const float gait=air*Tau*(move==Rampage?2.8f:2.f);
        const float forefoot=std::sin(gait)*sail,rearfoot=std::sin(gait-1.18f)*sail;
        s.body[0]+=6.f*(forefoot-rearfoot);s.root[2]+=.72f*rearfoot;
        s.swingL+=34.f*rearfoot;s.swingR+=33.f*rearfoot;
        s.left[1]-=2.55f*forefoot;s.right[1]-=2.29f*forefoot;
        s.heelL+=1.8f*std::abs(rearfoot);s.heelR+=1.7f*std::abs(rearfoot);
        s.left[2]+=1.52f*std::abs(forefoot);s.right[2]+=1.4f*std::abs(forefoot);
    }
    const float wave=std::sin(pi*(approach+cycle))*active;
    // Shape-specific leverage. The same footprint can be struck by a
    // hooked beak, antlers, a pincer, a burrowing head or a pair of paws.
    switch(form) {
    case F::Toad:
        s.inflate+=.13f*back;s.jaw+=14.f*back+12.f*forward;
        s.root[2]-=.65f*back;s.squash+=.08f*back;
        s.heelR+=2.1f*sail;s.heelL+=2.1f*sail;
        s.neck[1]+=(id==0?1.81f:1.04f)*punch;
        if(id==8) {s.body[0]+=8.f*back;s.root[1]+=.71f*push;}
        else if(id==5 || (id>=163 && id<=165))s.head[0]+=16.f*wave;
        break;
    case F::Frostwolf:case F::Hound:case F::Wolf:case F::Lycan:case F::Beast:case F::Lynx:
        s.neck[1]+=1.07f*push;s.head[2]+=9.f*cross;s.body[0]-=6.f*lead;
        s.left[1]+=1.77f*lag;s.right[1]+=2.09f*lag;
        if(form==F::Lynx) {s.body[1]+=9.f*cross;s.swingL+=13.f*lag;}
        else if(id==2) {s.root[2]-=.53f*back;s.jaw+=14.f*forward;}
        break;
    case F::Spider:case F::Mantis:case F::Locust:case F::Crab:case F::Palm:
        s.left[0]+=2.28f*push-2.02f*back;s.right[0]-=2.28f*push-2.02f*back;
        s.turnL[1]-=37.f*(push-back);s.turnR[1]+=37.f*(push-back);
        if(form==F::Spider) {s.body[1]+=9.f*wave;s.heelR+=1.2f*wave;s.right[2]+=1.8f*wave;}
        if(form==F::Mantis) {s.left[2]+=3.f*back;s.right[2]+=3.f*back;s.body[2]+=11.f*cross;}
        break;
    case F::Mammoth:case F::Boar:case F::Ram:case F::Stag:case F::Beetle:
        s.neck[1]+=.8f*push;s.head[0]-=21.f*back-12.f*push;
        s.body[2]-=5.f*cross;s.root[2]-=.56f*back;
        if(form==F::Mammoth) {s.head[2]+=19.f*cross;s.jaw+=13.f*wave;}
        if(form==F::Beetle) {s.squash+=.078f*back;s.left[0]-=1.8f*push;s.right[0]+=1.8f*push;}
        if(form==F::Ram) {s.head[0]-=23.f*lead;s.neck[2]+=1.8f*punch;}
        break;
    case F::Plume:case F::Wyvern:case F::Briarback:case F::Gryphon:
        s.tail[0]+=18.f*wave;s.neck[0]+=.89f*hand*lag;
        s.head[2]+=(id==28?19.f:11.f)*wave;s.jaw+=11.f*push;
        if(form==F::Plume) {s.body[1]+=9.f*cross;s.wing-=16.f*back;}
        if(form==F::Gryphon) {s.swingR+=21.f*push;s.heelR+=1.22f*lag;}
        if(form==F::Briarback) {s.squash+=.07f*back;s.root[2]-=.47f*back;}
        break;
    case F::Crane:case F::Raven:case F::Owl:case F::Bat:
        s.head[2]+=(form==F::Owl?43.f:13.f)*(wave-bounce);
        s.neck[1]+=(form==F::Crane?2.84f:1.44f)*push-1.3f*back;
        s.head[0]+=12.f*back-21.f*punch;s.swingL+=23.f*lag;
        break;
    case F::Fly:case F::Moth:case F::Butterfly:case F::Wasp:
        s.root[2]+=1.5f*wave;s.wing+=14.f*std::sin(4.f*pi*(approach+cycle))*active;
        s.body[1]-=14.f*cross;
        if(form==F::Wasp) {s.tail[0]+=51.f*push;s.body[0]+=16.f*push;}
        if(form==F::Moth)s.wing-=11.f*lag+13.f*rebound;
        break;
    case F::Birch:case F::OldRoot:case F::Marrowbinder:case F::Mimic:
        s.left[2]+=2.f*back;s.right[2]+=2.f*back;
        s.root[1]*=.34f;s.body[2]+=19.f*cross;s.head[2]-=13.f*cross;
        if(form==F::Marrowbinder)s.left[1]+=2.38f*push;
        if(form==F::Mimic)s.jaw+=18.f*back;
        break;
    case F::Porcupine:case F::Pangolin:
        s.body[0]-=23.f*back;s.tail[0]+=24.f*push;s.squash+=.07f*back;
        s.body[2]-=(spit?31.f:11.f)*wave;s.head[0]+=17.f*back;
        break;
    case F::Rat:case F::Mole:case F::Lizard:case F::Basilisk:case F::Salamander:case F::Accursed:
        s.neck[2]-=.57f*back;s.jaw+=8.f*back;s.neck[1]+=.7f*push;
        s.body[1]+=9.f*wave;s.tail[2]+=24.f*cross;
        if(form==F::Salamander)s.inflate+=.05f*back;
        break;
    case F::Eel:case F::Orra:case F::Serpent:case F::Slug:case F::Grub:case F::Worm:case F::Centipede:
        s.neck[2]+=2.46f*back;s.neck[0]+=1.88f*wave;
        s.body[1]+=18.f*wave;s.head[1]-=12.f*wave;s.tail[2]-=29.f*cross;
        s.root[1]+=1.21f*push;
        break;
    case F::Wheel:case F::Boulder:case F::Orb:case F::Cage:case F::Rock:
        s.body[0]+=39.f*back-57.f*push;s.head[0]+=27.f*back-38.f*push;
        s.root[2]+=.85f*wave;
        break;
    }
    if(wings) {
        s.wing+=10.f*punch-13.f*plant-16.f*lead+7.f*catchUp;
        s.wing=std::clamp(s.wing,-45.f,12.f);
    } else s.wing=0.f;
    if(!atelier::longTail(form))s.tail={0,0,0};
    if(!fore) {
        s.neck[1]+=.72f*push;s.head[0]-=9.f*punch;
        s.left=s.right=s.turnL=s.turnR=Vec(0,0,0);
    }
    if(!hind)s.heelL=s.heelR=s.swingL=s.swingR=0.f;
    s.left*=spread;s.right*=spread;
    s.root*=torso;s.body*=power*torso;
    s.jaw=std::clamp(s.jaw,0.f,57.f);
    s.squash=std::clamp(s.squash,-.23f,.26f);
    return s;
}

Creature *anchor(World &,int);
struct Fight final : Behavior {
    // No owning fields. Native Spawn and Creature destroy a Behavior through
    // their common, non-virtual interface.
    int id=0,site=0,phase=0;
    bool boss=false,member=false,spent=false,burning=false;
    int joined=0,waitFor=0,anger=0;
    unsigned cursor=0;
    int wind=0,rest=0,elapsed=0,wipe=0,evade=0,stuck=0,search=0,trail=0;
    int patrol=0,patrolDir=1,markIndex=0;
    Move move=Wait;
    long long focus=0,previous=0;
    Attention attention;
    bool enticed=false;
    Point launch{0,0,0},aim{0,0,0},destination{0,0,0},start{0,0,0};
    Vec dir{0,1,0};
    Footprint field;
    int pool=0;
    Point stain{0,0,0};
    Behavior *clone() override {return new Fight;}
    bool Update(Creature *,World *,int,ServerUpdates *) override;
    Creature *choose(World &,Creature &,bool &occupied);
    bool scent(World &,Creature &,int);
    void idle(World &,Creature &,ServerUpdates &,int,bool);
    void seek(World &,Creature &,const Point &,const Point &,float,int,bool);
    void shape(World &,Creature &,Creature &,Move);
    void begin(World &,Creature &,Creature &,ServerUpdates &,Move);
    void proceed(World &,Creature &,Creature &,ServerUpdates &,int);
    void rush(World &,Body &,ServerUpdates &);
    void strike(World &,Creature &,Creature &,ServerUpdates &,bool=false);
    void residual(World &,Creature &,ServerUpdates &,int);
    void clear(Creature &);
    void clock(Body &e,Rhythm interval) {
        wind=interval.wind;rest=interval.rest;
        e.manaCubeCount=spanWord(interval);
    }
    bool company(World &,Creature &,int,ServerUpdates &);
    void accent(World &,Creature &,int,ServerUpdates &);
    void signature(World &,Creature &,Creature &,int,ServerUpdates &);
};

Creature *Fight::choose(World &w,Creature &c,bool &occupied) {
    const auto &e=c.m_entityData;
    const auto type=role(e.questZone[2]);
    const bool ranged=type==Role::Archer || type==Role::Mage || id==135 || id==99 || id==100;
    Creature *best=nullptr;
    float high=-1.e8f;
    std::array<Attention::Option,Attention::capacity> eligible{};
    unsigned candidates=0;
    for(const auto key:w.m_fieldTravelers) {
        Creature *p=w.creatureByID(key);
        if(!p || p->m_awaitingField)continue;
        const auto &v=p->m_entityData;
        if(!player(p)) {
            // A body which the party can still revive holds the attempt,
            // but cannot be selected to absorb another sequence of blows.
            if(phase && (boss || member) && downed::holds(*p) && inCourt(w,site,v,33.f))
                occupied=true;
            continue;
        }
        if(district(int(v.position[0])/256,int(v.position[1])/256)!=site)continue;
        const float gap=distance(e.position,v.position);
        if(boss || member) {
            if(!inCourt(w,site,v,phase || site==2?33.f:28.5f))continue;
        } else {
            // A lookout can guard the entrance without shooting through the
            // reveal. Guests approaching from the street still have to evade it.
            if(vigil::phase(w.m_vigil->phases,site) && inCourt(w,site,v,31.f))continue;
            const bool hit=c.m_aggro.count(p->m_id)!=0;
            const float notice=hit?40.f:phase?29.f:ambush(id)?7.6f:ranged?26.f:17.f;
            if(gap>notice || distance(e.origin,v.position)>43.f || std::abs(float(v.position[2]-e.position[2]))>13.f)continue;
            if(!phase && !hit) {
                // Preserve Nova camouflage and the branch disguise on
                // approach. Neither drops a live engagement or a taunt.
                const float hidden=std::clamp(p->m_stealth,0.f,1.f);
                const float detect=(std::min)(v.binaryToggles.sneaking?.58f:1.f,1.f-.9f*hidden);
                if(gap>notice*detect && !cube::foe::taunting(*p))continue;
            }
        }
        occupied=true; // smoke cannot reset the fight or restore a boss
        if(smoke_cover::hidden(*p) || !w.isHostile(&c,p))continue;
        // A fresh entrance requires an unobstructed view, including the
        // enclosed arenas below walkways. Once started, a pillar or a
        // disappearing target can break a projectile, never the encounter.
        if(!phase && (boss || !c.m_aggro.count(p->m_id)) &&
           !w.inRange(e.position,v.position,true,45.f))continue;
        if(focus==p->m_id && move!=Wait)return p;
        if(boss || member) {
            if(candidates<eligible.size())
                if(auto *r=attention.find(p->m_id))
                    eligible[candidates++]={r,gap,cube::foe::taunting(*p)};
            continue;
        }
        const auto found=c.m_aggro.find(p->m_id);
        float score=30.f-gap;
        if(found!=c.m_aggro.end())score+=(std::min)(10.f,16.f*found->second/(std::max)(1.f,e.hp));
        if(cube::foe::taunting(*p))score+=18.f;
        // Ordinary patrols still respond to nearby support and native threat.
        if(cube::foe::reviving(*p,w.getClock()))score+=3.f;
        if(p->m_id==focus)score+=2.f;
        if(score>high){high=score;best=p;}
    }
    if(boss || member) {
        auto key=attention.pick(eligible.data(),candidates,unsigned(id));
        return key?w.creatureByID(key):nullptr;
    }
    return best;
}

void Fight::clear(Creature &c) {
    auto &e=c.m_entityData;
    // Campaign enemies cannot earn XP. Their otherwise idle network field
    // carries the attack for rig-specific jaws, claws and tail response.
    move=Wait;e.xp=Wait;elapsed=0;clock(e,{0,0});trail=0;field.count=0;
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
        attention={};w.m_vigil->ailments.erase(c.m_id);
        c.m_buffs.remove_if([](const auto &b){return b.type==BuffPoisoned;});
        e.hp=share*c.maxHP();
        if(boss) {
            if(site==2)tundraArrival(w.m_vigil->record,false);
            engage(w,site,0,out);
            if(site==3)e.origin[2]=Fixed(sites[3].z);
            e.hp=c.maxHP();
            mote(out,feet(e),tint(site),.18f,12,1.8f,1.8f);
            e.position=home(e);e.velocity={0.f,0.f,0.f};e.retreat=e.velocity;
        }
        clear(c);phase=0;e.speechExpression=0;pool=0;cursor=0;previous=focus=0;anger=0;
        if(boss && site==2)gesture(e,Pose::Dormant);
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
    if(!still && id!=99 && id!=100 && id!=135) {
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

bool Fight::scent(World &w,Creature &c,int ms) {
    // The skull redirects susceptible ordinary enemies between attacks.
    if(boss || member || move!=Wait || w.m_vigil->lures.empty())return false;
    switch(id) {
    case 32:case 33:case 34:case 37:case 38:case 39:case 40:case 41:case 42:
    case 50:case 51:case 52:case 53:case 54:case 55:case 56:case 57:
    case 65:case 79:case 80:case 106:case 107:case 115:case 159:break;
    default:return false;
    }
    auto &e=c.m_entityData;
    const Point *lure=nullptr;
    float closest=16.f;
    for(const auto &item:w.m_vigil->lures) {
        const auto &p=item.second;
        const float d=distance(e.position,p);
        if(d>closest || distance(e.origin,p)>41.f ||
           (vigil::phase(w.m_vigil->phases,site) && distance(p,Point(sites[site].x(),sites[site].y()-48,sites[site].z))<33.f) ||
           !w.inRange(e.position,p+Point(0,0,.45f),true,17.f))continue;
        closest=d;lure=&p;
    }
    if(!lure)return false;
    if(!enticed)c.clearPath();
    enticed=true;wipe=0;c.m_opponentId=0;
    if(closest>1.8f) {
        if(e.xp!=Wait)clear(c);
        seek(w,c,*lure+Point(0,0,.5f),*lure,.3f,ms,true);
    } else {
        // An empty swipe at the distraction never hits a traveler.
        c.clearPath();e.acceleration=Vec(0,0,0);
        e.binaryToggles.faceAim=true;e.attackRotation=Vec(*lure-e.position);
        const auto m=id==34 || id==107?Bite:Slash;
        const auto span=duration(e.questZone[2],1,m,0,false);
        const int t=(w.getClock()+id*37)%(span.wind+span.rest);
        e.xp=m;clock(e,span);
        gesture(e,motion[m].pose,actionByte(span,t,repeats(id,1,m)));
    }
    return true;
}

void Fight::seek(World &w,Creature &c,const Point &center,const Point &ground,float width,int ms,bool visible) {
    auto &e=c.m_entityData;
    Vec face(center-e.position);
    e.binaryToggles.faceAim=true;e.attackRotation=face;
    const float pace=id==7?31.f:id==3 || id==12?42.f:
        id==139 || id==34 || id==171?86.f:phase>1?77.f:63.f;
    e.acceleration=unit(face)*(flat(face)>7.f?pace:pace*.75f);
    if(visible && !(e.flags&(1<<CreatureFlagMovementBlocked)) &&
       w.canWalkStraight(&c,e.position,center,1.6f)) {
        c.clearPath();search=0;return;
    }
    // Leave waypoint following and stepping to the native movement update.
    if(!c.m_path.empty())return;
    if((search-=ms)<=0) {
        c.clearPath();
        c.m_pathStart=feet(e);c.m_pathGoal=ground;
        c.m_pathRadius=e.appearance.size[0]+width;
        w.beginPathSearch(&c);search=880;
    }
    for(int i=0;i<4 && !c.m_pathNodes.empty() && c.m_path.empty() && c.m_pathStart!=c.m_pathGoal;++i) {
        w.continuePathSearch(&c);
        w.finishPathSearch(&c);
    }
}

int stuff(int s,Move m) {
    if(m==Grave)return tell::Thorn;
    if(m==Fog || m==Siphon)return tell::Slime;
    if(m==Rime || m==Shards || (s==2 && m==Torrent))return tell::Frost;
    if(m==Flame || m==Hammerfall || m==Cinders || (m==Ashfall && s!=29))return tell::Fire;
    if(m==Eclipse || m==Talons || m==Grasp)return tell::Shadow;
    if(m==Cell || m==Hook || m==Sunder)return tell::Stone;
    if(m==Seams || m==Lightning || m==Lance || m==Ashfall)return tell::Spark;
    if(m==Slash || m==Backcut || m==Pierce || m==Reprisal || m==Wingbeat)return tell::Wind;
    switch(s) {
    case 2:case 22:case 23:return tell::Frost;
    case 6:case 12:return tell::Slime;
    case 8:case 13:case 20:return tell::Fire;
    case 25:return m==Wait?tell::Slime:tell::Fire;
    case 4:case 7:case 9:case 10:case 28:case 29:return tell::Shadow;
    case 14:case 19:case 27:return tell::Spark;
    default:return tell::Earth;
    }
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
    case Tail:field.put(Stamp::Fan,launch,-dir,body+7.f,std::cos(2.28f));break;
    case Talons:
        for(int side=-1;side<=1;++side)bar(launch,rotated(dir,side*.58f),body+7.6f,.97f);
        break;
    case Hail:case Rain:blast(mark,3.3f);break;
    case Maelstrom:arc(body+7.f,2.48f);break;
    case Lightning:bar(launch,dir,body+22.f,1.44f);blast(mark,3.f);break;
    case Grasp:bar(launch,dir,body+6.7f,1.47f);break;
    case Lance:
        if(id==28) {
            for(int i=-1;i<=1;++i)bar(launch,rotated(dir,i*.46f),body+31.f,1.38f);
        } else bar(launch,dir,body+31.f,1.65f);
        break;
    case Kick:arc(body+3.6f,.85f);break;
    case Howl:band(body+12.f,2.2f);break;
    case Sigils:
        for(int n=-2;n<=2;++n) {
            const Point point=launch+Point(cross*(n*3.6f));
            bar(point,unit(Vec(mark-point)),distance(point,mark)+3.3f,.66f);
        }
        break;
    case Sunder:blast(launch,body+7.4f);break;
    case Cinders:bar(launch,dir,body+18.f,1.78f);break;
    case Uppercut:arc(body+4.9f,.9f);break;
    case Frenzy:case Flail:arc(body+5.1f,1.42f);break;
    case Ashfall:case Shards:
        blast(mark,3.16f);
        for(int n=0;n<6;++n)blast(mark+Point(rotated(dir,n*Tau/6.f)*7.5f),2.32f);
        break;
    case Wingbeat:arc(body+16.f,1.54f);break;
    case Siphon:arc(body+9.9f,.7f);break;
    case Rush:case Pounce:case Dive:case Rampage:{
        // Sample the body's route now. Keep the last supported landing short
        // of a ledge, and stop the charge on the near side of a closed gate.
        const float reach=(std::min)(d+(m==Rush?2.f:0.f),motion[m].range+body);
        destination=travelRoute(field,m,start,launch,dir,reach,body,site,boss || member,[&](const Point &step){
            if(w.isBlocked(step,e.appearance.size,true))return -1;
            return floorUnder(w,step,e)?1:0;
        });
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
    case Eclipse:
        if(id==20 || id==8)blast(launch,body+(id==20?10.5f:12.f));
        else band(64.f,5.3f);
        break;
    case Seams:case Bell:{
        const float length=boss?16.f:10.f;
        // Spear seams cross at the target. The overhead strike aligns with the vault.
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
            if(player(it.second) && inCourt(w,site,it.second->m_entityData,32.f))++count;
        if(count) {
            int index=0;
            for(const auto &it:w.m_creatures) {
                auto *p=it.second;
                if(!player(p) || !inCourt(w,site,p->m_entityData,32.f))continue;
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
    clear(c);c.clearPath();search=0;
    if(id==2 && m==Rise) {
        // The gate is at the far end. The frostwolf materializes behind
        // the entrant, starting on the hidden side of the dark aperture.
        e.position=home(e)+Point(0,21,0);
        e.rotation[2]=180.f;
        e.velocity=e.retreat=Vec(0,0,0);
    }
    shape(w,c,target,m);
    move=m;e.xp=m;focus=target.m_id;
    e.binaryToggles.faceAim=true;e.attackRotation=Vec(aim-e.position);
    gesture(e,motion[m].pose);
    const auto span=duration(e.questZone[2],phase,m,cursor,(w.getClock()/6100)%2==int(id==175));
    clock(e,span);
    const Vec ink=tint(site);
    switch(m) {
    case Rise:case Molt:
        if(id==3 && m==Molt) {
            pool=0;wipe=0;
            e.velocity=e.retreat=e.acceleration=Vec(0,0,0);
            c.m_foe.staggered=false;
            // Old missiles may not follow the party through the court.
            w.m_projectiles.remove_if([&](const auto &b){return b.ownerId==c.m_id;});
        }
        if(boss)engage(w,site,phase,out);
        sound(out,e.position,m==Molt?SoundDisenchant2:SoundChannel2,.60f+site*.018f,boss?.91f:.52f);
        mote(out,launch,ink,.19f,boss?18:5,e.appearance.size[0]*.66f,3.4f);
        break;
    case Brace:
        // Commit the guard to the selected heading before it rises. Native
        // guard checks read yaw, while a newly woken body still has its
        // spawn rotation and a blended look vector from the previous move.
        e.rotation[2]=std::atan2(-dir[0],dir[1])*360.f/Tau;
        c.m_drawnAim=e.attackRotation;
        e.currentAbility=AbilityBlock;e.timeSinceAbility=0;
        // Guard strength drains even if nobody attacks. Only actual
        // blocked hits feed mana, including a remote player's block packet.
        e.blockPower=.75f;e.mp=0.f;
        sound(out,e.position,SoundBlock,.8f);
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
        sound(out,e.position,SoundBlock,.65f);
        mote(out,e.position,ink,.16f,5,.7f,1.65f);
        break;
    case Blink: {
        // Keep the destination in the arena. Drift marks let players
        // follow a vanishing spellcaster without tracking through walls.
        const bool close=site==15 || site==23;
        destination=start;
        for(int i=0;i<8;++i) {
            const float angle=Tau*float((cursor*3+i)%8)/8.f;
            Point next=close?target.m_entityData.position:home(e);
            next+=Point(rotated(dir,angle)*(close?4.6f:12.f));
            next[2]=home(e)[2];
            if(!inCourt(w,site,e,33.f) || distance(next,home(e))>24.f ||
               !floorUnder(w,next,e) || w.isBlocked(next,e.appearance.size,true))continue;
            destination=next;break;
        }
        mote(out,launch,ink,.16f,9,1.27f,3.25f,ParticleLitCube);
        break;
    }
    default:
        if(wind>650)sound(out,e.position,spell(m)?SoundChannel2:m==Dive?SoundSmashJump:SoundSwingSlow2,
                          .68f,.54f);
        break;
    }
}
void Fight::rush(World &w,Body &e,ServerUpdates &out) {
    const int flight=flightTime(move);
    const int air=elapsed-(wind-flight);
    if(air<0)return;
    const float t=std::clamp(float(air)/flight,0.f,1.f);
    const Point next=travelFrame(start,destination,move,t);
    const Vec d(next-e.position);
    const int steps=int(d.length()/.43f)+1;
    const Point from=e.position;
    for(int i=1;i<=steps;++i) {
        const Point step=from+Point(d*(float(i)/steps));
        if(w.isBlocked(step,e.appearance.size,true)) {
            // A player pulling a door shut or a low ceiling can interrupt a
            // leap after the target reticle was placed. Never hit through it.
            move=Stagger;e.xp=Stagger;clock(e,{740,0});elapsed=0;field.count=0;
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
    if(heavy || move==Fog || move==Rime || move==Inward || move==Hook || move>=Tail)
        field.trace(out,warning(site),1.f,material,true,surface);
    if(heavy && !surface)
        tell::impact(&out,field.marks[0].at,4.8f,boss?.49f:.26f);
    if(move==Fog || move==Hammerfall || move==Cinders ||
       (move==Rush && id==6 && phase==2) || (move==Dive && id==23 && phase==3)) {
        burning=move!=Fog;
        pool=burning?3200:4400;stain=field.marks[0].at;
        if(move==Cinders || move==Rush)stain+=Point(dir*6.f);
    }
    // Use Nova's creature and body-contact samples. A shell turning,
    // a fan of wings and the snap of jaws need no steel blade sounds.
    const auto form=atelier::castList[id].form;
    const int note=move==Flame?SoundFireTrap:move==Torrent?SoundWatersplash:
        spell(move)?SoundChannelHit:
        move==Wingbeat?(atelier::winged(form)?SoundSwingSlow:SoundSlamGround):
        move==Wheel || move==Maelstrom || move==Tail?SoundSwing:
        move==Bite || move==Hook || move==Grasp?SoundHit2:
        move==Kick || move==Uppercut?SoundPunch2:
        move==Talons || move==Pierce?SoundHit1:
        heavy?SoundSlamGround:move==Backcut?SoundPunch2:SoundPunch1;
    if(move==Howl && form==atelier::Form::Wolf) {
        if(pack_hunt::call(w,c,target,&out))sound(out,e.position,cries::WolfHowl,id==171?.89f:.98f,.84f);
    } else sound(out,field.marks[0].at,note,boss?.73f:.98f,echo?.53f:.8f);
    if(!heavy) {
        const float length=(std::min)(field.marks[0].extent,e.appearance.size[0]*.5f+3.f);
        const Point tip=e.position+Point(dir*length);
        mote(out,tip,ink,.11f,4,.57f,.58f);
    }
    for(const auto &entry:w.m_creatures) {
        Creature *v=entry.second;
        if(!player(v) && !ally(v))continue;
        auto &enemy=v->m_entityData;
        if((boss || member) && !inCourt(w,site,enemy,33.f))continue;
        if(!boss && !member && vigil::phase(w.m_vigil->phases,site) && inCourt(w,site,enemy,31.f))continue;
        if(!field.touches(feet(enemy),enemy.appearance.size[0]*.38f))continue;
        if(!w.inRange(e.position,enemy.position,true,66.f))continue;
        const bool pull=move==Hook || move==Grasp;
        Vec push=unit(Vec(enemy.position-e.position))*(pull?-15.f:move==Kick || move==Wingbeat?14.f:heavy?8.f:3.8f);
        push[2]=move==Uppercut?10.f:pull?1.f:heavy?3.6f:1.3f;
        const bool magic=spell(move);
        const float power=motion[move].power*(echo?.68f:1.f)*(member?.68f:site==0?.83f:1.f);
        if(hit(w,c,*v,out,push,power,boss,magic,heavy && !echo?300:0)) {
            const bool cold=move==Rime || ((site==2 || site==22 || site==23) && magic);
            if(cold && !elixir::active(*v,elixir::Frostward))tell::afflict(w,*v,tell::StatusSlow,850,&out);
            if(move==Siphon)tell::afflict(w,*v,tell::StatusSlow,1500,&out);
            if((id==5 && move==Eclipse) || (id==76 && move==Fog))
                tell::afflict(w,*v,tell::StatusBlind,id==5?1350:720,&out);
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
    const bool ash=burning;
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
        const affinity::Origin poolHit(&c,p,ash?fight::Flame:fight::Fog);
        hit(w,c,*p,out,Vec(0,0,0),ash?.32f*elixir::groundWard(*p):.28f,boss,true,0);
    }
}
// The opening in a guard or a boss's anatomy has to be readable at
// character-camera height. These cues share the hit resolver's local axes.
bool openFrame(const Body &e) {
    const auto pose=Pose(e.buildingModel);
    return pose==Pose::Recoil || (e.interactionState>=160 && pose!=Pose::Guard &&
        pose!=Pose::Transform && pose!=Pose::Waken && pose!=Pose::Displace);
}
void Fight::accent(World &w,Creature &c,int prior,ServerUpdates &out) {
    auto &e=c.m_entityData;
    const int impact=id==3?1000:wind/2;
    const bool turnOver=move==Molt && prior<impact && elapsed>=impact;
    const bool once=prior/185!=elapsed/185;
    if(!once && !turnOver && !(move==Blink && prior<wind/2 && elapsed>=wind/2))return;
    const auto p=e.position;
    const float radius=e.appearance.size[0]*.55f,z=e.appearance.size[2];
    const auto facing=unit(e.attackRotation),side=turn(facing);
    const auto edge=p+Point(facing*radius);
    const float beat=elapsed*.009f;
    const auto top=p+Point(0,0,z*.45f);
    const auto glow=Vec(1.f,.8f,.27f);
    const auto ember=Vec(1.f,.29f,.045f);
    const auto ice=Vec(.25f,.87f,1.f);
    const auto dark=Vec(.34f,.16f,.61f);
    const auto dust=[&](const Point &at,Vec hue,float size=.14f) {
        mote(out,at,hue,size,3,.44f,.8f,ParticleLitCube);
    };
    switch(id) {
    case 0:case 43:
        if(phase==2)dust(top+Point(side*radius),dark,.24f);
        if(id==0 && openFrame(e))ring(out,edge,glow,.84f,5,beat,.12f);
        break;
    case 2:
        if(phase==2 && move==Rush)
            ring(out,feet(e),ice,radius,5,beat,.16f);
        break;
    case 3:
        dust(p+Point(facing*(phase==1?radius:-radius))-Point(0,0,z*.31f),glow,.21f);
        if(turnOver) {
            // The body may already be below the slab when this behavior
            // runs. Fractures start at the last upper-floor contact point.
            tell::impact(&out,launch,10.f,.75f);
            for(int r=0;r<9;++r) {
                const auto root=launch+Point(rotated(dir,r*Tau/9.f)*8.f);
                tell::hurl(&out,tell::BodySeed,tell::Thorn,root,root+Point(0,0,4+r%4),720,
                    .55f,.82f,.59f,.41f,.13f);
            }
        }
        break;
    case 4:case 127:
        if(move==Blink) {
            const Point floor=destination-Point(0,0,z*.5f-.2f);
            ring(out,floor,Vec(.65f,.24f,1.f),2.3f,5,beat,.13f);
            if(elapsed>=wind/2 && prior<wind/2)
                for(int i=0;i<5;++i) {
                    const auto ray=floor+Point(rotated(dir,i*Tau/5.f)*2.5f);
                    tell::hurl(&out,tell::BodyShard,tell::Frost,ray,ray+Point(0,0,2+i%2),300,
                        .34f,.06f,.57f,.26f,1.f);
                }
        } else if(move==Sigils)
            ring(out,top+Point(0,0,1),Vec(.58f,.17f,1.f),2.4f,5,beat,.22f);
        break;
    case 5:
        if(phase==2) {
            ring(out,top+Point(0,0,.45f),Vec(.97f,.08f,.05f),.95f,5,beat,.1f);
            if(move==Eclipse && elapsed<wind) {
                for(int slot=22;slot<=24;++slot) {
                    auto *f=w.creatureByID(0x5647000000000000LL|tag(site,slot));
                    if(f && !concealed(*f))
                        tell::hurl(&out,tell::BodyGlob,tell::Shadow,f->m_entityData.position,top,480,
                                   .24f,1.f,.51f,.11f,.57f);
                }
            }
        }
        break;
    case 6:
        if(phase==2 && (move==Rush || move==Dive || move==Wheel))
            dust(p-Point(facing*radius),ember,.23f);
        break;
    case 7:{
        const auto wrist=[&](float sign) {
            return p+Point(side*(sign*radius*1.1f)+facing*(radius*.45f))-Point(0,0,z*.22f);
        };
        const auto live=wrist(phase==2?-1.f:1.f);
        ring(out,live,glow,1.1f,7,beat,.17f);
        if(turnOver) {
            const auto broken=wrist(phase==2?1.f:-1.f);
            mote(out,broken,glow,.25f,15,1.2f,4.1f);
            sound(out,broken,SoundDisenchant2,1.2f);
        }
        break;
    }
    case 8:
        if(phase==2 && move==Eclipse)ring(out,p,ember,radius*1.2f,6,beat,.27f);
        break;
    case 9:case 168:
        dust(p+Point(side*radius),id==9?ember:dark);
        dust(p-Point(side*radius),dark);
        break;
    case 10:
        if(move==Blink || phase==2)ring(out,feet(e),move==Blink?dark:ember,radius*1.1f,6,beat,.12f);
        break;
    case 12:
        if(openFrame(e)) {
            ring(out,edge,ice,1.3f,6,beat,.16f);
            dust(top,ice);
        } else if(phase==2)dust(edge,ember,.25f);
        break;
    case 13:case 29:
        if(phase>=2 && (move==Wheel || move==Maelstrom || move==Backcut || move==Slash)) {
            const auto trailing=feet(e)+Point(rotated(dir,beat*.65f)*(radius+2.8f))+Point(0,0,1.25f);
            dust(trailing,id==29?Vec(1,.04f,.04f):ember,.21f);
            dust(p-Point(side*radius),id==29?Vec(.72f,.1f,.06f):dark,.19f);
        }
        break;
    case 14:case 19:
        if(move==Lightning || move==Lance)dust(top+Point(dir*radius),glow,.26f);
        break;
    case 15:
        if(phase==2 && (move==Sigils || move==Lance))
            ring(out,top+Point(0,0,1.3f),glow,2.45f,5,beat,.16f);
        break;
    case 20:
        if(turnOver) {
            tell::impact(&out,feet(e),8.5f,.55f);
            tell::spray(&out,tell::Fire,p,10.f,3.14f,0.f,770,1.f,.24f,.05f);
        }
        if(phase==2 || move==Flame || move==Cinders)dust(edge,ember,.22f);
        else if(move==Lance || move==Sigils)dust(top,ice,.19f);
        break;
    case 23:
        if(move==Blink) {
            // The low snow trail resolves before the scythe grab commits.
            const Point puff=start+Point(Vec(destination-start)*(float(elapsed)/wind));
            dust(puff-Point(0,0,z*.34f),ice,.27f);
        } else if(move==Hallow) {
            const auto *father=w.creatureByID(0x5647000000000000LL|tag(site,24));
            if(father && !concealed(*father))
                tell::hurl(&out,tell::BodyShard,tell::Spark,edge,father->m_entityData.position,475,
                           .25f,1.8f,.94f,.8f,.3f);
        } else if(phase==3)dust(edge,dark,.26f);
        break;
    case 25:case 175:
        if(phase==2 || (w.getClock()/6100)%2==int(id==175))dust(edge,ember,.31f);
        break;
    case 28:case 135:
        if(openFrame(e))ring(out,edge,glow,1.25f,6,beat,.14f);
        else if(move==Lance)dust(edge,dark,.32f);
        break;
    case 160:case 161:case 162:dust(top,ice,.17f);break;
    case 180:case 181:case 182:case 183:case 184:case 185:case 186:case 187:case 188:case 189:
        if(move==Rise)ring(out,feet(e),id==180 || id==181?dark:Vec(.94f,.05f,.1f),1.5f,7,beat,.2f);
        if(id==182 && move==Slip)dust(edge,ember);
        break;
    default:break;
    }
}
// Movement and repeats run on the combat clock, so a delayed packet or a
// throttled server update cannot turn one flash into multiple damages.
void Fight::signature(World &w,Creature &c,Creature &victim,int prior,ServerUpdates &out) {
    auto &e=c.m_entityData;
    const auto passed=[&](int at){return prior<at && elapsed>=at;};
    const auto ink=tint(site);
    if(move==Blink) {
        if(prior/95!=elapsed/95) {
            const Vec path(destination-start);
            mote(out,start+Point(path*std::clamp(float(elapsed)/(wind*.68f),0.f,1.f)),ink,.12f,4,.47f,2.8f);
        }
        if(passed(wind*2/3) && !w.isBlocked(destination,e.appearance.size,true)) {
            e.position=destination;e.velocity=e.retreat=Vec(0,0,0);
            e.attackRotation=Vec(victim.m_entityData.position-e.position);
            sound(out,e.position,SoundDisenchant2,1.25f);
        }
        return;
    }
    if(move==Hallow) {
        if(prior/175!=elapsed/175)ring(out,e.position,ink,1.2f,5,elapsed*.008f,.11f);
        if(!passed(wind))return;
        Creature *patient=&c;
        if(id==177)patient=anchor(w,site);
        else if(id!=86 && !boss) {
            float lowest=e.hp/(std::max)(1.f,c.maxHP());
            for(const auto &entry:w.m_creatures) {
                auto *f=entry.second;
                if(!f || !foe(f->m_entityData.questZone[2]) || vigil::boss(f->m_entityData.questZone[2]) ||
                   f->m_entityData.hp<=0.f || distance(e.position,f->m_entityData.position)>14.f ||
                   !w.inRange(e.position,f->m_entityData.position,true,16.f))continue;
                const float hp=f->m_entityData.hp/(std::max)(1.f,f->maxHP());
                if(hp<lowest){lowest=hp;patient=f;}
            }
        }
        if(!patient || patient->m_entityData.hp<=0.f || !affinity::allowHealing(w,*patient) ||
           Pose(patient->m_entityData.buildingModel)==Pose::Transform)return;
        auto &p=patient->m_entityData;
        const float full=patient->maxHP();
        const int stage=id==177?joined:phase;
        const int cut=(boss || id==177) && stage>1?boundary(site,stage-1):100;
        const float limit=full*(cut*.01f);
        p.hp=(std::max)(p.hp,(std::min)(limit,p.hp+full*(id==177?.035f:.095f)));
        tell::hurl(&out,tell::BodyShard,stuff(site,move),e.position,p.position,280,
                   .25f,1.4f,ink[0],ink[1],ink[2]);
        return;
    }
    if(elapsed<wind)return;
    if(id==13 && move==Maelstrom && elapsed<wind+1250) {
        // The second blade steps forward instead of orbiting an idle body.
        // Keep each marked swing fixed to the floor through its release.
        const Vec step=unit(Vec(victim.m_entityData.position-e.position))*(.0038f*(elapsed-prior));
        const auto to=e.position+Point(step);
        if(distance(e.position,victim.m_entityData.position)>2.3f && distance(to,home(e))<27.f &&
           floorUnder(w,to,e) && !w.isBlocked(to,e.appearance.size,true))e.position=to;
    }
    if(move==Inward || move==Hammerfall)return; // floor waves use their own marks below
    const auto beats=repeats(id,phase,move);
    const int count=beats.count,spacing=beats.spacing;
    for(int i=1;i<=count;++i) {
        const int due=wind+i*spacing;
        if(prior>=due || elapsed<due-spacing)continue;
        if(passed(due-spacing)) {
            field.count=0;
            const Vec bearing=unit(Vec(victim.m_entityData.position-e.position));
            if(move==Hail || move==Rain || move==Lightning || move==Ashfall) {
                const Point mark=feet(victim.m_entityData);
                field.put(Stamp::Disc,mark,bearing,move==Rain?3.9f:3.2f);
                if(move==Ashfall)for(float side:{-1.f,1.f})
                    field.put(Stamp::Disc,mark+Point(turn(bearing)*(6.f*side)),bearing,2.7f);
                for(int n=0;n<field.count;++n) {
                    const Point to=field.marks[n].at;
                    tell::hurl(&out,tell::BodyShard,stuff(site,move),to+Point(0,0,11),to,spacing,
                               move==Rain?.22f:.43f,0,ink[0],ink[1],ink[2]);
                }
            } else if(move==Lance && id==28) {
                for(float side:{-1.f,1.f})field.put(Stamp::Bar,launch,rotated(dir,side*.23f),31.f,1.39f);
            } else if(move==VolleyFire)aim=victim.m_entityData.position;
            else {
                const bool whirl=move==Maelstrom;
                const Vec row=whirl?rotated(dir,i*Tau*.37f):id==29?dir:bearing;
                field.put(Stamp::Fan,feet(e),row,e.appearance.size[0]*.5f+(whirl?7.4f:5.4f),
                          std::cos(whirl?2.38f:1.5f));
            }
        }
        if(passed(due))strike(w,c,victim,out,true);
        else if(prior/90!=elapsed/90)
            field.trace(out,warning(site),1.f-float(due-elapsed)/spacing,stuff(site,move),false);
    }
}
void Fight::proceed(World &w,Creature &c,Creature &target,ServerUpdates &out,int ms) {
    auto &e=c.m_entityData;
    const int prior=elapsed;
    elapsed+=ms;
    const Vec ink=tint(site);
    const auto passed=[&](int at){return prior<at && elapsed>=at;};
    const bool special=motion[move].power==0.f;
    accent(w,c,prior,out);
    const int material=stuff(site,move);
    if(special) {
        signature(w,c,target,prior,out);
        gesture(e,motion[move].pose,255*elapsed/wind);
        if(move==Rise || move==Molt) {
            if(move==Rise && id==2) {
                const float t=std::clamp(float(elapsed)/wind,0.f,1.f);
                const float walk=std::clamp((t-.09f)/.86f,0.f,1.f);
                const float ease=walk*walk*(3.f-2.f*walk);
                e.position=home(e)+Point(0,21.f*(1.f-ease),0);
                e.attackRotation=Vec(0,-1,0);e.rotation[2]=180.f;
                e.acceleration=e.velocity=e.retreat=Vec(0,0,0);
                if(t<.85f && prior/90!=elapsed/90) {
                    // A vertical spiral fixed in the court. Networked motes
                    // peel away from the rim while the frostwolf pushes through.
                    const auto center=e.origin+Point(0,15,3.5f);
                    for(int n=0;n<5;++n) {
                        const float angle=Tau*(t+n*.2f);
                        const float radius=4.95f*(1.f-(std::max)(0.f,t-.53f)*2.55f);
                        const auto p=center+Point(radius*std::cos(angle),-.2f,radius*std::sin(angle));
                        mote(out,p,n%2?Vec(.32f,.44f,.68f):Vec(.1f,.11f,.22f),.2f,3,.88f,.65f);
                    }
                }
                if(passed(wind*3/5)) {
                    sound(out,e.position,SoundSlamGround,.61f,.82f);
                    tell::spray(&out,material,feet(e),5.5f,2.4f,0.f,720,.75f,.9f,1.f);
                }
            }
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
        } else if(move==Slip && id==182 && passed(wind/2)) {
            // Jory's thorned roll has a single contact, never a hit on
            // every movement step or on the far side of a wall.
            for(auto traveler:w.m_fieldTravelers) {
                auto *p=w.creatureByID(traveler);
                if(player(p) && w.inRange(e.position,p->m_entityData.position,true,2.6f))
                    hit(w,c,*p,out,dir*4.f,.57f,false,false,0);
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
    gesture(e,motion[move].pose,actionByte({wind,rest},elapsed,repeats(id,phase,move)));
    if(travel(move) && prior<wind) {
        rush(w,e,out);
        if(move==Stagger)return;
    }
    // Show the body through the early windup. Reserve ground effects for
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
        } else if(move==Choir || move==Rime || move==Bell || move==Shards || move==Lightning ||
                  move==Rain || move==Hail || move==Ashfall) {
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
    signature(w,c,target,prior,out);
    // A single hit per target at crossings. Each echo is a fresh, marked
    // attack with enough time to move out of its radius.
    if((move==Inward || move==Hammerfall) && elapsed>=wind) {
        const bool cold=move==Inward;
        const auto beats=repeats(id,phase,move);
        const int echoes=beats.count,spacing=beats.spacing;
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
// The anchor owns phase, shared life, kill credit and rewards. A companion
// keeps its own guard, aim, recovery and brief personal endurance. Leaving
// the arena never reactivates an exhausted companion while a peer fights.
Creature *anchor(World &w,int s) {
    return w.creatureByID(0x5647000000000000LL|tag(s,Boss));
}
bool boundPair(int k) {return k==169 || k==170;}
bool shared(int k) {return boundPair(k) || k==171 || k==174 || k==175;}
int redMantle(World &w) {
    // The light skips depleted hosts. A full wipe starts the procession
    // again and leaves no invisible invulnerability around the archdeacon.
    for(int n=0;n<3;++n) {
        const int offset=((w.getClock()/3600)%3+3+n)%3;
        auto *f=w.creatureByID(0x5647000000000000LL|tag(5,24-offset));
        if(f && f->m_entityData.hp>.015f && !concealed(*f))return 163+offset;
    }
    return -1;
}
bool Fight::company(World &w,Creature &c,int ms,ServerUpdates &out) {
    auto &e=c.m_entityData;
    auto *lead=anchor(w,site);
    const int stage=lead && lead->m_entityData.hp>0.f && !defeated(w,site)?
        int(lead->m_entityData.speechExpression):0;
    const auto hide=[&](){
        if(Pose(e.buildingModel)!=Pose::Dormant) {
            clear(c);c.clearPath();c.m_aggro.clear();c.m_fightingPlayers.clear();
            c.m_buffs.clear();e.extraAttackers=0;pool=0;focus=previous=0;
            attention={};w.m_vigil->ailments.erase(c.m_id);
        }
        e.position=home(e);e.acceleration=e.velocity=e.retreat=Vec(0,0,0);
        c.m_opponentId=0;e.speechExpression=0;gesture(e,Pose::Dormant);
        return true;
    };
    if(joined!=stage) {
        joined=stage;phase=0;cursor=0;spent=false;anger=0;
        waitFor=id==167?4400:id==166?1800:boundPair(id)?0:260+330*(24-slot(e.questZone[2]));
        e.hp=c.maxHP();
        hide();
    }
    if(!stage || !allotted(id,stage) || !awakened(w.m_vigil->record,site))return hide();
    const auto &a=lead->m_entityData;
    const bool entrance=Pose(a.buildingModel)==Pose::Waken || Pose(a.buildingModel)==Pose::Transform;
    const bool choir=id>=163 && id<=165;
    if(entrance && !boundPair(id) && !choir)return hide();
    if(entrance && choir)waitFor=0;
    if(!shared(id) && e.hp<=.015f && !spent) {
        spent=true;
        mote(out,e.position,tint(site),.15f,12,e.appearance.size[0],3.1f);
        if(id==168 || id<163)waitFor=id==168?12000:8500;
        else if(id>=163 && id<=165 && stage==1)waitFor=6400;
    }
    if((waitFor-=ms)>0)return hide();
    if(spent) {
        if(id!=168 && id>=163 && !(id<=165 && stage==1))return hide();
        spent=false;e.hp=c.maxHP();phase=0;
    }
    if(Pose(e.buildingModel)==Pose::Dormant) {
        clear(c);phase=1;cursor=0;e.speechExpression=static_cast<unsigned char>(joined);
        mote(out,e.position,tint(site),.14f,8,1.f,2.1f);
    }
    if(boundPair(id)) {
        // A linked pair shares locomotion and one attack clock.
        e.position=a.position+Point(0,0,.5f*(e.appearance.size[2]-a.appearance.size[2]));
        e.acceleration=e.velocity=e.retreat=Vec(0,0,0);e.attackRotation=a.attackRotation;
        e.binaryToggles.faceAim=true;e.rotation=a.rotation;
        e.buildingModel=a.buildingModel;e.interactionState=a.interactionState;e.xp=a.xp;
        e.manaCubeCount=a.manaCubeCount;
        c.m_opponentId=lead->m_opponentId;
        return true;
    }
    if(entrance && choir) {
        e.velocity=e.retreat=e.acceleration=Vec(0,0,0);
        e.buildingModel=a.buildingModel;e.interactionState=a.interactionState;e.xp=a.xp;
        e.manaCubeCount=a.manaCubeCount;
        return true;
    }
    if(choir && (Pose(e.buildingModel)==Pose::Waken || Pose(e.buildingModel)==Pose::Transform))clear(c);
    anger+=ms;
    if(id==167 && anger>=4900 && move==Wait) {
        // A red eye is as dangerous to the other Watchers as to the player.
        auto *rival=w.creatureByID(0x5647000000000000LL|tag(site,24));
        if(!rival || Pose(rival->m_entityData.buildingModel)==Pose::Dormant)rival=lead;
        if(distance(e.position,rival->m_entityData.position)<=12.f) {
            begin(w,c,*rival,out,Rush);anger=0;return true;
        }
    }
    if(id==167 && move==Rush && (focus==lead->m_id || focus==(0x5647000000000000LL|tag(site,24)))) {
        auto *rival=w.creatureByID(focus);
        if(!rival){clear(c);return true;}
        if(elapsed<wind && elapsed+ms>=wind && field.touches(feet(rival->m_entityData),.5f))
            rival->m_foe.staggered=true;
        proceed(w,c,*rival,out,ms);return true;
    }
    if(id>=163 && id<=165 && stage==1 && anger/200!=(anger-ms)/200 &&
       redMantle(w)==id)
        ring(out,e.position+Point(0,0,e.appearance.size[2]*.58f),Vec(1.f,.03f,.02f),.73f,6,anger*.005f,.14f);
    return false;
}
bool Fight::Update(Creature *actor,World *world,int dt,ServerUpdates *updates) {
    if(!world || !updates || !actor || world->m_client || !active(*world))return false;
    auto &w=*world;auto &c=*actor;auto &out=*updates;auto &e=c.m_entityData;
    const int t=e.questZone[2];
    id=kind(t);site=area(t);boss=principal(t);member=subordinate(t);
    if(id<0 || id>=castSize || e.hp<=0.f || e.hostilityType!=HostilityEnemy)return false;
    const int ms=std::clamp(dt,1,180);
    const bool gone=slain(w,t);
    if(gone || ((boss || member) && !awakened(w.m_vigil->record,site))) {
        clear(c);c.clearPath();c.m_opponentId=0;c.m_aggro.clear();
        e.speechExpression=0;phase=0;e.position=home(e);e.velocity=e.retreat=Vec(0,0,0);
        gesture(e,Pose::Dormant);
        return true;
    }
    if(id==48) {
        // A Hush Charm closes the Treasure Maw back into a chest.
        // Wounds end its sleep. Otherwise it wakes on the host timer.
        const auto &map=w.m_vigil->ailments;
        const auto it=map.find(c.m_id);
        if(it!=map.end() && it->second.effects[int(affinity::Type::Sleep)-int(affinity::Type::Bleed)].active) {
            clear(c);c.clearPath();phase=0;cursor=0;pool=0;focus=0;
            e.speechExpression=0;e.velocity=e.retreat=Vec(0,0,0);c.m_opponentId=0;
            return true;
        }
    }
    if(id==3 && move==Molt) {
        // The host ticks the court before AI. Use that same countdown even
        // if no target is selectable midway through the drop, or a slow
        // frame has coalesced several movement and behavior updates.
        auto &v=*w.m_vigil;
        const int left=v.scene[3]==2?v.director[3]:0;
        e.origin[2]=Fixed(courtBase(v,3));
        e.acceleration=e.velocity=e.retreat=Vec(0,0,0);
        c.m_fallStartHeight=float(e.position[2]);wipe=0;
        const int advance=std::clamp(wind-left-elapsed,0,wind);
        if(advance)proceed(w,c,c,out,advance);
        return true;
    }
    if(member && company(w,c,ms,out))return true;
    if(Pose(e.buildingModel)==Pose::Dormant)clear(c);
    evade=(std::max)(0,evade-ms);
    if(pool>0)residual(w,c,out,ms);
    if(boss || member)attention.advance(ms);
    if(scent(w,c,ms))return true;
    if(enticed){enticed=false;clear(c);c.clearPath();}
    bool occupied=false;
    Creature *enemy=choose(w,c,occupied);
    if(!enemy) {
        if(member){clear(c);return true;}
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
        if(atelier::castList[id].form==atelier::Form::Hound && pack_hunt::call(w,c,*enemy,&out))
            sound(out,e.position,cries::WolfHowl,id==34?1.11f:1.02f,.78f);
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
    if(move==Brace && w.m_vigil->dispel.count(c.m_id)) {
        e.blockPower=0.f;e.mp=.25f;
    }
    if(move==Brace && e.mp>.001f && (e.blockPower<=0.f || e.actionLockTime>0)) {
        const bool broken=e.blockPower<=0.f;
        begin(w,c,*enemy,out,Stagger);
        clock(e,{broken?740:340,0});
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
    if((boss || member) && (!inCourt(w,site,e,32.f) || std::abs(float(feet(e)[2]-e.origin[2]))>10.f)) {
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
    if(wanted==Brace && w.m_vigil->dispel.count(c.m_id))wanted=Slash;
    const float half=e.appearance.size[0]*.5f;
    if(!visible || gap>motion[wanted].range+half) {
        // Break a kiting loop with the fighter's own distance closer. Preserve
        // the pending attack in its sequence rather than skipping a combo.
        stuck+=ms;
        if(visible && stuck>=1750 && gap<29.f && boss) {
            static constexpr Move chase[Count]={
                Rush,Wait,Rush,Rampage,Hex,Fog,Dive,Hook,Ashfall,Dive,
                Hail,Wait,Hook,Cinders,Lightning,Blink,Rush,Dive,Flame,Lightning,
                Lance,Wait,Rush,Blink,Wait,Dive,Wait,Arrow,Lance,VolleyFire
            };
            const Move reply=chase[site];
            if(reply!=Wait && gap<=motion[reply].range+half) {
                begin(w,c,*enemy,out,reply);stuck=0;return true;
            }
        }
        if(id==135 || id==99 || id==100) {
            // A bridge sentry or buried worm cannot chase someone into
            // the street. Keep firing when the preferred attack falls short.
            e.acceleration=Vec(0,0,0);e.attackRotation=Vec(v.position-e.position);
            e.binaryToggles.faceAim=true;
            if(visible && stuck>=650 && gap<30.f) {
                begin(w,c,*enemy,out,id==135?Flame:id==99?Lightning:Hex);stuck=0;
            }
            return true;
        }
        seek(w,c,v.position,feet(v),v.appearance.size[0],ms,visible);
        return true;
    }
    stuck=0;++cursor;
    begin(w,c,*enemy,out,wanted);
    return true;
}
#ifdef CUBE_SERVER
bool edgeSweep(int &paths,int &contacts,int &airborne) {
    const Point center(sites[0].x(),sites[0].y()-48,sites[0].z);
    bool good=true;
    paths=contacts=airborne=0;
    for(Move move:{Rush,Rampage,Pounce,Dive})for(int n=0;n<16;++n) {
        const Vec dir=rotated(Vec(0,1,0),n*Tau/16.f);
        const Point from=center+Point(dir*24.f),victim=center+Point(dir*32.8f);
        const float reach=move==Rush?10.8f:8.8f;
        auto free=[](const Point &){return 1;};
        Footprint field;
        const Point end=travelRoute(field,move,from,from,dir,reach,1.f,0,true,free);
        ++paths;
        if(field.touches(victim,.42f))++contacts;
        good&=distance(end,center)>30.75f && distance(end,center)<=31.251f;
        for(int i=0;i<=20;++i) {
            const Point p=travelFrame(from,end,move,i*.05f);
            good&=distance(p,center)<=31.251f;
            if(i==10 && float(p[2]-from[2])>2.f)++airborne;
            if(i==20)good&=distance(p,end)<.001f && p[2].raw==from[2].raw;
        }
        field.count=0;
        const Point open=travelRoute(field,move,from,from,dir,reach,1.f,0,false,free);
        good&=distance(open,center)>32.f && field.touches(victim,.42f);
        field.count=0;
        const Point stop=travelRoute(field,move,from,from,dir,reach,1.f,0,true,
            [&](const Point &p){return distance(p,from)>=1.f?-1:1;});
        good&=distance(stop,from)<1.f && !field.touches(victim,.42f);
        field.count=0;
        const Point back=travelRoute(field,move,end,end,dir*(-1.f),7.f,1.f,0,true,free);
        good&=distance(back,center)<25.f && field.touches(from,.42f);
    }
    return good && paths==64 && contacts==paths && airborne==32;
}
bool sample(const Creature &c,Sample &out) {
    auto *fight=dynamic_cast<const Fight *>(c.m_behavior);
    if(!fight)return false;
    out={fight->move,fight->elapsed,fight->wind,fight->focus,fight->wipe,fight->rest};
    return true;
}
#endif
} // namespace fight

#include "VigilAffinity.inl"

Behavior *combatBehavior() {return new fight::Fight;}

bool concealed(const Creature &c) {
    const auto &e=c.m_entityData;
    return foe(e.questZone[2]) && Pose(e.buildingModel)==Pose::Dormant;
}
bool apart(World &w,const Creature &a,const Creature &b) {
    if(concealed(a) || concealed(b))return true;
    auto separates=[&](const Creature &actor,const Creature &recipient) {
        const auto &e=actor.m_entityData;
        const int t=e.questZone[2];
        if(!foe(t))return false;
        const int s=area(t);
        const auto &r=recipient.m_entityData;
        if(r.hostilityType!=HostilityPet && r.hostilityType!=HostilityPlayer)return false;
        if(s==3 && courtFalling(*w.m_vigil))return true;
        if(boss(t)) {
            const bool opened=awakened(w.m_vigil->record,s) ||
                (w.m_client && s==2 && phase(w.m_vigil->viewPhases,s)>0);
            return !opened || defeated(w,s) || !fight::inCourt(w,s,r,33.f);
        }
        const auto live=w.m_client?w.m_vigil->viewPhases:w.m_vigil->phases;
        return phase(live,s) && fight::inCourt(w,s,r,31.f);
    };
    return separates(a,b) || separates(b,a);
}
Creature *relay(World &w,Creature &body,Creature *attacker,HitPacket &hit,ServerUpdates *out) {
    const int t=body.m_entityData.questZone[2],k=kind(t);
    if(!subordinate(t))return &body;
    auto *lead=fight::anchor(w,area(t));
    if(!lead || !attacker || !body.canBeDamaged() || !attacker->canBeDamaged() ||
       !lead->canBeDamaged() || !lead->m_entityData.speechExpression ||
       body.m_entityData.speechExpression!=lead->m_entityData.speechExpression ||
       !fight::allotted(k,lead->m_entityData.speechExpression))return nullptr;
    // The red light marks the Choir Singer bearing the soul. Deflecting a blow
    // onto a projected image disperses it but barely wounds the caster.
    const bool lit=k>=163 && k<=165 && lead->m_entityData.speechExpression==1 &&
        fight::redMantle(w)==k;
    const float transfer=lit?1.9f:k<163?.12f:fight::shared(k)?1.f:.48f;
    const float accepted=wound(w,*lead,attacker,hit.damage*transfer);
    if(!(accepted>0.f))return nullptr;
    if(!fight::shared(k)) {
        auto &e=body.m_entityData;
        e.hp=k<163 || lit?.01f:(std::max)(.01f,e.hp-hit.damage);
        if(out)fight::mote(*out,e.position,fight::tint(area(t)),.13f,4,.8f,2.f);
    }
    hit.damage=accepted;hit.targetId=lead->m_id;
    return lead;
}
bool contact(World &w,const HitPacket &hit) {
    if(!w.m_vigil || !(hit.damage>0.f) ||
       (hit.hitType!=HitTypeDamage && hit.hitType!=HitTypeBlock))return false;
    const auto *c=w.creatureByID(hit.targetId);
    if(!c)return false;
    if(marked(c->m_entityData.questZone[2]))return true;
    if(w.m_client || c!=w.m_localPlayer || hit.hitType!=HitTypeDamage)return false;
    // An environmental status has no attacker. Let applyHit commit its
    // actual loss before publishing, just as for a direct campaign blow.
    if(!hit.attackerId && venom::tick(hit))return true;
    const auto *source=w.creatureByID(hit.attackerId);
    return source && foe(source->m_entityData.questZone[2]);
}
// Threat is deliberately transient. Smoke, blocks and noticing a traveler
// alter threat without changing who helped bring down an enemy.
Creature *contributor(World &w,Creature &enemy,Creature *attacker) {
    if(!attacker)return nullptr;
    auto *p=attacker;
    if(p->m_entityData.hostilityType==HostilityPet) {
        p=w.creatureByID(attacker->m_entityData.ownerId);
        if(!p || (p->m_companionId!=attacker->m_id && p->m_petId!=attacker->m_id))return nullptr;
    }
    const auto &v=p->m_entityData;
    const int t=enemy.m_entityData.questZone[2];
    if(v.hostilityType!=HostilityPlayer || p->m_awaitingField || where(v.position)!=area(t))return nullptr;
    if(boss(t) && !fight::inCourt(w,area(t),v,33.f))return nullptr;
    return p;
}
void support(World &w,Creature &patient,Creature *healer) {
    if(!healer || healer==&patient || patient.m_entityData.hostilityType!=HostilityPlayer ||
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
    if(w.m_vigil) {
        // Saved passports and unacknowledged deliveries are seal-based.
        // Neither an in-flight cage nor a collapse anchor follows a slot.
        w.m_vigil->falling.erase(id);
        w.m_vigil->lures.erase(id);
        w.m_vigil->ailments.erase(id);
        w.m_vigil->party.erase(id);
    }
    // Slot numbers can immediately be assigned to a different traveler.
    // A lingering projectile or poison must never enlist that new guest.
    const auto *p=w.creatureByID(id);
    const auto owned=[&](long long who) {
        return who && (who==id || (p && (who==p->m_companionId || who==p->m_petId)));
    };
    w.m_projectiles.remove_if([&](const auto &b){return owned(b.ownerId);});
    if(w.m_vigil)for(auto &entry:w.m_vigil->ailments)
        for(auto &a:entry.second.effects)if(owned(a.source))a={};
    for(const auto &row:w.m_creatures) {
        auto *c=row.second;
        if(!c || !foe(c->m_entityData.questZone[2]))continue;
        c->m_fightingPlayers.erase(id);
        c->m_aggro.erase(id);
        if(c->m_opponentId==id)c->m_opponentId=0;
        if(auto *ai=dynamic_cast<fight::Fight *>(c->m_behavior)) {
            ai->attention.forget(id);
            if(ai->focus==id)ai->focus=0;
        }
        c->m_buffs.remove_if([&](const auto &b){return b.type==BuffPoisoned && owned(b.sourceId);});
    }
}
void counter(World &w,Creature &target,Creature &attacker,const HitPacket &h,ServerUpdates &out) {
    const auto &e=target.m_entityData;
    if(w.m_client || !principal(e.questZone[2]) || !(e.hp>0.f) || !(h.damage>0.f))return;
    auto *state=dynamic_cast<fight::Fight *>(target.m_behavior);
    if(!state || !state->phase)return;
    if(auto *owner=contributor(w,target,&attacker))
        state->attention.hurt(owner->m_id,h.damage,!venom::tick(h));
    if(state->move==fight::Stagger || venom::tick(h))return;
    const auto &a=attacker.m_entityData;
    const int s=state->site;
    const auto front=fight::unit(e.attackRotation);
    const float dot=fight::dot(front,fight::unit(fight::Vec(a.position-e.position)));
    const float full=target.maxHP();
    const bool charged=h.powered==1 || a.mp>.62f || h.damage>full*.043f;
    bool interrupt=false;
    switch(s) {
    case 5:
        // Removing the possessing light breaks the curse even when a
        // companion's body, rather than the priest, took the blow.
        interrupt=state->move==fight::Eclipse && h.damage>=full*.026f;
        break;
    case 7:
        interrupt=(state->move==fight::Fog || state->move==fight::Hook) &&
                  std::abs(dot)<.66f && h.damage>full*.038f;
        break;
    case 12:
        if(charged && fight::openFrame(e)) {
            tell::hurl(&out,tell::BodyLash,tell::Wind,a.position,e.position,280,.61f,1.5f,.61f,.91f,1.f);
            tell::impact(&out,fight::feet(e),7.f,.48f);
            interrupt=true;
        }
        break;
    case 23:
        interrupt=state->move==fight::Hallow && state->elapsed<state->wind;
        break;
    case 28:
        if(dot>.64f && fight::openFrame(e) && e.hp<=full*.22f && !state->anger) {
            state->anger=1;interrupt=true;
        }
        break;
    default:break;
    }
    if(interrupt) {
        state->begin(w,target,attacker,out,fight::Stagger);
        state->clock(target.m_entityData,{s==28?2400:s==12?1270:840,0});
    }
}
float wound(World &w,Creature &target,Creature *attacker,float damage,bool charged) {
    const auto &e=target.m_entityData;
    const int t=e.questZone[2];
    if(!active(w) || !marked(t) || damage<=0.f)return damage;
    if(w.m_client || !foe(t) || e.hostilityType!=HostilityEnemy || slain(w,t) ||
       !std::isfinite(damage))return 0.f;
    if(attacker) {
        const auto &who=attacker->m_entityData;
        if(attacker->m_awaitingField || apart(w,target,*attacker) || who.hostilityType==HostilityEnemy ||
           (who.hostilityType==HostilityPet && !contributor(w,target,attacker)) ||
           (who.hostilityType==HostilityFriendlyNpc && marked(who.questZone[2])) ||
           district(int(who.position[0])/256,int(who.position[1])/256)!=area(t))return 0.f;
    }
    const bool boss=vigil::boss(t);
    const Pose pose=Pose(e.buildingModel);
    const float full=target.maxHP();
    if(pose==Pose::Dormant)return 0.f;
    if(boss) {
        if(!awakened(w.m_vigil->record,area(t)) || (subordinate(t) && e.hp<=.015f))return 0.f;
        // The outer causeway is a way past the arena, not a firing position.
        if(!e.speechExpression || pose==Pose::Waken)return 0.f;
        if(attacker && attacker!=&target && !fight::inCourt(w,area(t),attacker->m_entityData,33.f))return 0.f;
    }
    if(attacker && boss && !subordinate(t) && pose!=Pose::Transform) {
        const auto &a=attacker->m_entityData;
        const bool recovering=fight::openFrame(e);
        const auto facing=fight::unit(e.attackRotation);
        const auto relative=fight::unit(fight::Vec(a.position-e.position));
        const float front=fight::dot(facing,relative);
        const float flank=fight::dot(fight::turn(facing),relative);
        switch(area(t)) {
        case 0: // The bright, exposed seam rewards a well-timed punish.
            // A committed close punish can reach the seam even when a
            // fast primary lands just before the back half of the swing.
            // This reward depends on spacing and timing for every class.
            if(fight::distance(a.position,e.position)<e.appearance.size[0]*.5f+3.6f) {
                if(recovering)damage*=2.12f;
                else if(front<-.28f || e.interactionState>=115)damage*=1.38f;
            } else if(recovering)damage*=1.52f;
            break;
        case 3: // Abscesses move from the belly to the back after the fall.
            if((e.speechExpression==1?front:-front)>.42f)damage*=1.65f;
            break;
        case 7: // Broken bracelets leave the opposite wrist exposed.
            if((e.speechExpression==2?-flank:flank)>.23f || recovering)damage*=1.88f;
            break;
        case 12:
            if(recovering && (charged || a.mp>=.62f || damage>full*.043f))damage*=2.2f;
            break;
        case 18: // The high approach offers a plunging kill, never a ranged skip.
            if(attacker->m_entityData.hostilityType==HostilityPlayer &&
               float(fight::feet(a)[2]-sites[18].z)>3.8f &&
               fight::distance(a.position,e.position)<e.appearance.size[0]*.5f+4.9f &&
               a.velocity[2]<-1.f)return e.hp;
            break;
        case 28:if(front>.67f && recovering)damage*=1.75f;break;
        default:break;
        }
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
    w.m_vigil->ailments.erase(enemy.m_id);
    w.m_vigil->silence.erase(enemy.m_id);
    w.m_vigil->dispel.erase(enemy.m_id);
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
    affinity::update(w,ms,out,zones);
    // Each plate ticks from first contact. A newcomer always gets the same
    // warning, even when a remote party member triggered a different vent.
    constexpr int Exposure=-48324;
    for(auto *p:players) {
        if(!fight::player(p))continue;
        auto &e=p->m_entityData;
        const auto foot=fight::feet(e);
        const int x=int(foot[0]),y=int(foot[1]),s=district(x/256,y/256);
        auto &cd=p->m_skillCooldowns;
        const auto found=cd.find(Exposure);
        if(s<0 || !hazard(s,x,y) || std::abs(float(foot[2]-Fixed(ground(x,y))))>1.6f ||
           !(e.flags&(1<<CreatureFlagOnGround)) || e.rollTime>0) {
            if(found!=cd.end())cd.erase(found);
            continue;
        }
        const auto ink=fight::warning(s);
        const bool lava=s==8,frost=s==22;
        const int period=lava?1030:frost?1180:s==12?950:1120;
        const int material=fight::stuff(s,fight::Wait);
        if(found==cd.end()) {
            cd[Exposure]=period;
            fight::sound(out,foot,lava?SoundFireTrap:frost?SoundMagic02:SoundStepWater,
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
        fight::sound(out,foot,lava?SoundFireHit:frost?SoundChannelHit:SoundWatersplash,.93f,.74f);
        const bool cold=frost && elixir::active(*p,elixir::Frostward);
        if(!lava && !frost && elixir::active(*p,elixir::Antidote))continue;
        const float scale=lava?.12f*elixir::groundWard(*p):frost?(cold?.033f:.068f):s==12?.074f:.052f;
        HitPacket burn;
        burn.attackerId=0;burn.targetId=p->m_id;burn.position=foot;
        const auto type=lava?affinity::Type::Fire:frost?affinity::Type::Frost:
                        s==12?affinity::Type::Toxic:affinity::Type::Poison;
        burn.damage=p->maxHP()*scale*affinity::defense(w,*p,type);
        if(!lava)affinity::afflicted(w,*p,type,frost?30.f:20.f);
        if(frost && !cold)tell::afflict(w,*p,tell::StatusSlow,950,&out);
        w.applyHit(burn,&out,&zones);
    }
}
} // namespace cube::vigil
