#include "cube/SleepingHill.h"
#include "cube/WollayCaves.h"
#include "cube/WollayDifficulty.h"
#include "cube/WollayJourney.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include "cube/Spawn.h"
#include "cube/CombatBehavior.h"
#include "cube/Interaction.h"
#include "cube/TravelerIdentity.h"
#include "cube/HitPacket.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include "cube/SoundIds.h"
#include "cube/SpriteIds.h"
#include "Nova.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace cube { namespace hill {
namespace {
using Color=plasma::Vector<3,unsigned char>;
using Point=plasma::Vector<3,Fixed>;
using Vec=plasma::Vector<3,float>;
constexpr int HalfX=21,HalfY=23;
constexpr int WakeMs=2050;
int column(int dx,int dy) { return dx+HalfX+(dy+HalfY)*(2*HalfX+1); }
bool contains(int dx,int dy) { return std::abs(dx)<=HalfX && std::abs(dy)<=HalfY; }
std::string key(const Zone &z) {
    return "nova/sleeping-hill/v1/"+std::to_string(z.m_position[0])+"/"+std::to_string(z.m_position[1]);
}
// A prone body tucked into a slope. The brow and chin rise from one shoulder,
// one hand curls into the chest, and the other lies open in the bracken.
int relief(int x,int y) {
    struct Mass { int x,y,a,b,h; };
    constexpr Mass masses[]={{-2,1,8,10,10},{-2,10,6,6,8},{-4,15,5,5,7},
        {-8,4,5,6,7},{6,5,5,6,9},{9,0,4,7,6},{8,-5,5,4,5},
        {-12,1,4,7,5},{-14,-4,4,4,3},{-5,-10,4,8,6},{3,-9,4,8,5},
        {-7,-17,5,5,4},{6,-16,4,6,3}};
    int top=0;
    for (const auto &m:masses) {
        float a=float(x-m.x)/m.a, b=float(y-m.y)/m.b;
        float r=1-a*a-b*b;
        if (r>0) top=(std::max)(top,int(.6f+m.h*std::sqrt(r)));
    }
    return top;
}
Color pigment(int x,int y,int h,int top,unsigned seed) {
    const int fleck=int(wollay::landHash(seed,(x+40)/2,(y+40)/3)%9);
    // A pale broken coil on the near shoulder stays recognizable once it rises.
    if(h==top && x>=-9 && x<=-5 && y>=4 && y<=8) {
        constexpr const char *coil[]={" XXX ","X   X","X XX ","X X  "," XXX "};
        if(coil[y-4][x+9]=='X')return Color(170+fleck,161+fleck,129+fleck);
    }
    if (y>=14 && y<=16 && x>=-7 && x<=-1 && h==top && x!=-4)
        return {86,87,71}; // Closed eyelids beneath the projecting forehead.
    if (h==top && (x+2*y+32)%11!=0)
        return Color(92+fleck,126+fleck,69+fleck);
    if (h>=top-1 && (x+y)%4)
        return Color(115+fleck,126+fleck,87+fleck);
    if ((2*h+(x+42)/4+(y+47)/5)%9==0)
        return Color(144+fleck,141+fleck,117+fleck);
    return Color(103+fleck,104+fleck,93+fleck);
}
void sound(ServerUpdates &out,const Point &where,int id,float pitch,float volume=1) {
    ServerUpdates::SoundPacket s; s.position=Vec(where); s.sound=id;s.pitch=pitch;s.volume=volume;
    out.sounds.push_back(s);
}
void dust(ServerUpdates &out,const Point &where,int count,float size,float spread,bool glow=false) {
    ServerUpdates::ParticlePacket p; p.position=where; p.acceleration={0,0,glow?.8f:4.5f};
    p.color=glow?plasma::Vector<4,float>(.78f,.88f,.54f,.92f):plasma::Vector<4,float>(.53f,.52f,.40f,.83f);
    p.size=size;p.count=count;p.spread=spread;p.type=glow?ParticleGlow:ParticleLitCube;
    out.particles.push_back(p);
}
Point foot(const Site &s) {return {Fixed(s.x)+.5f,Fixed(s.y)+.5f,Fixed(s.ground+1)};}
bool writePhase(World &w,Zone &z,int phase) {
    const int memory[]={phase,phase==Fallen ? 0 : z.m_sleepingHill.hpPermille};
    return w.m_database.write(key(z),reinterpret_cast<const char*>(memory),sizeof memory);
}
void setPhase(Zone &z,int phase,ServerUpdates *out) {
    auto &s=z.m_sleepingHill;
    s.phase=phase;s.elapsed=0;s.beat=0;
    if(phase==Fallen)s.hpPermille=0;
    auto &heart=z.m_objects[s.heart];
    heart.unused38=HeartTag|phase;
    heart.transitionTime=0;
    if (phase>=Rising) heart.position[2]=Fixed(s.heartFloor+1);
    if (out) out->objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],s.heart),heart);
}
void change(World &w,Zone &z,int x,int y,int h,Block value,ServerUpdates *out) {
    w.setBlock(x,y,h,value,&z);
    Zone::CubeChange b; b.position={x,y,h}; b.day=-1;b.block=value;
    z.recordBlock(b);
    z.m_modified=true;
    if(out) out->blocks.push_back(b);
}
bool releaseSkin(World &w,Zone &z,const Voxel &v,ServerUpdates *out) {
    if(z.m_blockIndex.last(z.m_blockChanges,{v.x,v.y,v.z}))return false;
    const auto &current=w.getBlock(v.x,v.y,v.z,&z);
    if(current.type!=v.cover.type || current.color!=v.cover.color)return false;
    change(w,z,v.x,v.y,v.z,v.original,out);
    return true;
}
void uncover(World &w,Zone &z,int count,ServerUpdates &out) {
    auto &s=z.m_sleepingHill;
    if(s.removed || count<=s.exposedBands)return;
    int minX=s.x+HalfX,maxX=s.x-HalfX,minY=s.y+HalfY,maxY=s.y-HalfY;
    for(const auto &v:s.skin) {
        const int band=riseBand(v.x-s.x,v.y-s.y);
        if(band<s.exposedBands || band>=count)continue;
        if(!releaseSkin(w,z,v,&out))continue;
        minX=(std::min)(minX,v.x);maxX=(std::max)(maxX,v.x);
        minY=(std::min)(minY,v.y);maxY=(std::max)(maxY,v.y);
    }
    s.exposedBands=count;s.removed=count>=PeelBands;
    if(maxX>=minX)w.computeLight(minX,minY,maxX+1,maxY+1,1,&z);
    const int shoulder=count%2?5:-6;
    const int along=(std::max)(-17,18-(count-1)*6);
    const int top=s.surface[column(shoulder,along)];
    if(top>=1) {
        const Point crack(Fixed(s.x+shoulder)+.5f,Fixed(s.y+along)+.5f,Fixed(top+1));
        sound(out,crack,SoundSlamGround,.63f+.035f*count,.36f);
        dust(out,crack,7,.22f,1.15f);
    }
}
void openShaft(World &w,Zone &z,ServerUpdates *out) {
    const auto &s=z.m_sleepingHill;
    for (int x=s.x-5;x<=s.x+5;++x) for(int y=s.y-5;y<=s.y+5;++y)
        if (wollay::isCaveSeal(w.getBlock(x,y,s.ground,&z)))
            change(w,z,x,y,s.ground,airCube,out);
}
void fling(World &w,Zone &z,ServerUpdates &out) {
    const Site &s=z.m_sleepingHill;
    for (const auto &it:w.m_creatures) {
        Creature *r=it.second;
        if(!r || r->m_entityData.hp<=0 || r->m_entityData.questZone[2]==BossTag)continue;
        const auto &e=r->m_entityData;
        const int dx=int(e.position[0])-s.x,dy=int(e.position[1])-s.y;
        if (!contains(dx,dy))continue;
        int top=s.surface[column(dx,dy)];
        if(top<1 || std::abs(float(e.position[2]-Fixed(top+1))-e.appearance.size[2]*.5f)>.38f)continue;
        const int x=s.x+dx,y=s.y+dy;
        if(z.m_blockIndex.last(z.m_blockChanges,{x,y,top}))continue;
        auto surface=std::find_if(s.skin.begin(),s.skin.end(),[&](const Voxel &v){return v.x==x && v.y==y && v.z==top;});
        if(surface==s.skin.end())continue;
        const auto &soil=w.getBlock(x,y,top,&z);
        if(soil.type!=surface->cover.type || soil.color!=surface->cover.color)continue;
        Vec dir={float(dx),float(dy),0};
        float len=dir.length();
        if (len<.5f) dir={1,0,0}; else dir*=1.f/len;
        bool room=true;
        for(int step=1;step<=6 && room;++step) {
            const float travel=step*.3f;
            const Point toward=e.position+Point(Fixed(dir[0]*travel),Fixed(dir[1]*travel),Fixed(travel*.86f));
            room=!w.isBlocked(toward,e.appearance.size,true);
        }
        if(!room)continue;
        journey::Cue cue{};cue.actor=r->m_id;cue.worldSeed=w.getSeed();
        // Throw across the loosening shoulder, low enough to see its planted feet again.
        // A player on the very edge needs less travel than someone atop the spine.
        const float side=std::clamp(16.f-len*.34f,10.f,16.f);
        cue.impulse={dir[0]*side,dir[1]*side,11.5f};
        journey::receive(*r,cue,true);out.journeyCues.push_back(cue);
    }
}
// Follow the exposed stone, soil or road from the giant's planted foot. A
// ground fault can climb a step and dip into a hollow; a curtain wall, tree
// trunk, cliff or unsupported crossing interrupts that spoke of the wave.
bool nextFaultFloor(World &w,int x,int y,int from,int &to) {
    auto *zone=w.zone(x/256,y/256);
    if(!zone)return false;
    for(int z=from+1;z>=from-2;--z) {
        const auto &rock=w.getBlock(x,y,z,zone);
        if(rock.isSolid() && rock.blockType()!=BlockTree && rock.blockType()!=BlockLeaves &&
           w.getBlock(x,y,z+1,zone).blockType()==BlockAir && w.getBlock(x,y,z+2,zone).blockType()==BlockAir) {
            to=z;return true;
        }
    }
    return false;
}
bool faultSurface(World &w,const Site &site,float dx,float dy,Point &contact) {
    const int steps=(std::max)(1,int(std::ceil((std::max)(std::abs(dx),std::abs(dy)))));
    int floor=site.strikeZ-1,lastX=0,lastY=0;
    for(int step=0;step<=steps;++step) {
        const float t=float(step)/steps;
        const int x=site.originX+int(std::floor(.5f+t*dx)),y=site.originY+int(std::floor(.5f+t*dy));
        if(step && x==lastX && y==lastY)continue;
        if(step && x!=lastX && y!=lastY) {
            int shoulder=0,next=0;
            const bool throughX=nextFaultFloor(w,x,lastY,floor,shoulder) && nextFaultFloor(w,x,y,shoulder,next);
            if(!throughX && !(nextFaultFloor(w,lastX,y,floor,shoulder) && nextFaultFloor(w,x,y,shoulder,next)))return false;
            floor=next;
        } else if(!nextFaultFloor(w,x,y,floor,floor))return false;
        lastX=x;lastY=y;
    }
    contact={Fixed(site.originX)+Fixed(.5f+dx),Fixed(site.originY)+Fixed(.5f+dy),Fixed(floor)+1.1f};
    return true;
}
void faultAttack(World &w,Site &s,Creature &boss,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &b=boss.m_entityData;
    int previous=s.attackMs;
    s.attackMs+=ms;
    constexpr int tell=1600, sweep=1080, interval=7600;
    if (previous<interval && s.attackMs>=interval) {
        Creature *nearest=nullptr;float best=55.f*55.f;
        for (auto &entry:w.m_creatures) {
            auto *c=entry.second;
            if (!c || c->m_entityData.hp<=0 || c->m_entityData.hostilityType!=HostilityPlayer)continue;
            float distance=Vec(c->m_entityData.position-b.position).squaredLength();
            if (distance<best) {best=distance;nearest=c;}
        }
        if (!nearest) {s.attackMs=interval-1000;return;}
        ++s.pattern;s.struck.clear();
        s.originX=int(b.position[0]);s.originY=int(b.position[1]);
        s.strikeZ=int(std::floor(double(b.position[2]-Fixed(b.appearance.size[2]*.5f))+.18));
        s.targetX=int(nearest->m_entityData.position[0]);s.targetY=int(nearest->m_entityData.position[1]);
        b.currentAbility=AbilityNone;b.timeSinceAbility=0;
        b.velocity[0]=b.velocity[1]=0;
        // 2.2.14: no groan before each pattern (FEEDBACK 11); the ground tell below is the warning.
    }
    if (s.attackMs<interval)return;
    boss.m_travelCalmMs=240;
    int elapsed=s.attackMs-interval;
    bool line=(s.pattern&1)!=0;
    float vx=float(s.targetX-s.originX),vy=float(s.targetY-s.originY);
    float length=(std::max)(1.f,std::sqrt(vx*vx+vy*vy));vx/=length;vy/=length;
    if (!vx && !vy)vy=1;
    const float distance=4.f+28.f*(std::max)(0,(std::min)(sweep,elapsed-tell))/sweep;
    const float priorDistance=4.f+28.f*std::clamp(previous-interval-tell,0,sweep)/sweep;
    const bool warning=elapsed<tell;
    auto seam=[&](float along,float side,int count,float size,float spread,bool glow) {
        Point contact;
        if(faultSurface(w,s,along,side,contact))dust(out,contact,count,size,spread,glow);
    };
    if ((s.attackMs-ms)/180!=s.attackMs/180) {
        if (line) {
            if(warning) {
                for(int i=4;i<=32;i+=4)seam(vx*i,vy*i,2,.15f,.35f,true);
            } else seam(vx*distance,vy*distance,18,.48f,2.1f,false);
        } else {
            const float ring=warning?4.f+25.f*elapsed/tell:distance;
            for(int i=0;i<16;++i) {
                const float angle=i*.39269908f;
                seam(std::cos(angle)*ring,std::sin(angle)*ring,warning?1:3,
                     warning?.17f:.36f,warning?.45f:.65f,warning);
            }
        }
    }
    if (elapsed< tell)return;
    if (elapsed-ms<tell)sound(out,b.position,SoundSlamGround,line?.80f:.59f);
    for(auto &entry:w.m_creatures) {
        Creature *c=entry.second;
        if(!c || c->m_entityData.hp<=0 || (c->m_entityData.hostilityType!=HostilityPlayer &&
                                           c->m_entityData.hostilityType!=HostilityPet))continue;
        const auto &e=c->m_entityData;
        const float dx=float(e.position[0]-Fixed(s.originX)-Fixed(.5f));
        const float dy=float(e.position[1]-Fixed(s.originY)-Fixed(.5f));
        const auto feet=e.position[2]-Fixed(e.appearance.size[2]*.5f);
        if(e.rollTime>0 || e.binaryToggles.dodge)continue;
        const float radius=std::sqrt(dx*dx+dy*dy);
        const float lane=dx*vx+dy*vy;
        bool inside=line ? lane>=2 && lane>priorDistance-3.3f && lane<distance+3.3f && std::abs(dx*vy-dy*vx)<2.8f :
                           radius>priorDistance-2.7f && radius<distance+2.7f;
        Point contact;
        if(!inside || !faultSurface(w,s,dx,dy,contact))continue;
        const float lift=float(feet-contact[2]);
        if(lift>2.25f || lift<-.40f || !s.struck.insert(c->m_id).second)continue;
        const float force=(std::max)(1.f,boss.attackPower()*(line?1.3f:1.05f));
        w.attackCreature(c,&boss,force,false,false,0.f,e.position,
                         {dx/(std::max)(1.f,radius)*6.f,dy/(std::max)(1.f,radius)*6.f,5.f},
                         &out,&changed,false,FaultStrike,nullptr,true);
    }
    if(elapsed>=tell+sweep)s.attackMs=0;
}
}

bool candidate(World &w,Zone &z) {
    if (!w.m_livingGeography || !w.shownWorld() || z.cell.kind!=Region::Cell::StructureNone) return false;
    const int zx=z.m_position[0],zy=z.m_position[1];
    if (wollay::landHash(unsigned(w.m_generationSeed)+191u,zx,zy)%3!=0) return false;
    const auto cave=wollay::caveSite(w,z);
    if (!cave.valid) return false;
    auto *r=w.getRecord(zx/8,zy/8);
    if(r && r->kind==Region::Record::SceneryCity) return false;
    for(int x=-16;x<=16;x+=8) for(int y=-16;y<=16;y+=8) {
        const int wx=cave.blastX+x,wy=cave.blastY+y;
        const int ground=w.getField(wx,wy,&z)->m_groundZ+9;
        if(ground<4 || std::abs(ground-cave.blastZ)>8 || w.roadDistance(wx,wy,&z)<.025f) return false;
    }
    return true;
}
void build(World &w,Zone &z) {
    if(!candidate(w,z))return;
    const auto cave=wollay::caveSite(w,z);
    Site &s=z.m_sleepingHill;
    s.x=cave.blastX;s.y=cave.blastY;s.ground=cave.blastZ;
    wollay::carveTideSeam(z,cave);
    s.surface.assign((2*HalfX+1)*(2*HalfY+1),-1);
    const unsigned seed=wollay::landHash(w.m_generationSeed,s.x,s.y);
    for(int dy=-HalfY;dy<=HalfY;++dy) for(int dx=-HalfX;dx<=HalfX;++dx) {
        const int height=relief(dx,dy);
        if (!height) continue;
        const int x=s.x+dx,y=s.y+dy;
        Field *f=w.getField(x,y,&z);
        int ground=f->m_groundZ+9;
        // Sample the local surface. Tall tree tops and a sealed shaft are not
        // elevation datums. Reserve this entire footprint before placing scenery.
        int z0=ground+5;
        while(z0>ground-7 && !w.getBlock(x,y,z0,&z).isSolid()) --z0;
        ground=(std::max)(z0,ground-2);
        const int top=ground+height;
        if(dx==-6 && dy==1)s.heartFloor=ground;
        s.surface[column(dx,dy)]=top;
        for(int h=ground+1;h<=top;++h) {
            Block old=w.getBlock(x,y,h,&z);
            w.setBlock(x,y,h,Block(pigment(dx,dy,h-ground,height,seed),h==top?BlockGrass:BlockRock),&z);
            s.skin.push_back({x,y,h,old,w.getBlock(x,y,h,&z)});
        }
    }
    Zone::Object heart;
    heart.type=StaticObjectRuneStone;heart.unused38=HeartTag;
    heart.position={Fixed(s.x-6)+.5f,Fixed(s.y+1)+.5f,Fixed(s.surface[column(-6,1)]+1)};
    heart.size={2.f,2.f,3.f};
    s.heart=int(z.m_objects.size());z.m_objects.push_back(heart);
    auto *boss=new Spawn;
    boss->race=RaceGolem;boss->hostilityType=HostilityEnemy;
    boss->level=(std::max)(15,wollay::encounterLevel(w.m_generationSeed,s.x,s.y,seed,true,true)+5);
    boss->rarity=ItemRarityYellow;boss->spawnRadius=240;
    boss->multipliers.hp=2.4f;
    boss->position=foot(s);
    boss->questZone={z.m_position[0],z.m_position[1],BossTag};
    boss->setName("The Riven Hill");
    boss->m_behavior=new CombatBehavior(55.f);
    s.spawn=int(z.m_spawns.size());z.m_spawns.push_back(boss);
}

void furnishGallery(World &w,Zone &z) {
    auto &site=z.m_sleepingHill;
    if(site.heart<0)return;
    const auto cave=wollay::caveSite(w,z);
    Zone::Object face;
    face.type=StaticObjectRuneStone;face.rotation=0;face.unused38=ShellTag;
    face.position={Fixed(site.x+22)+.5f,Fixed(site.y-13)+.65f,Fixed(cave.floorZ)+1};
    face.size={5.f,1.28f,3.21f};
    site.fossil=int(z.m_objects.size());
    z.m_objects.push_back(face);
}
void dress(Spawn &s) {
    if (s.questZone[2]!=BossTag) return;
    auto &a=s.appearance;
    // Every rendered joint inherits size.x / 11.2 exactly once. The long
    // turf back overlaps its neck and the shoulder and haunch at each stride.
    a.size={16.f,23.f,13.5f};
    a.chestScale=.58f;a.headScale=.53f;a.feetScale=.54f;a.handsScale=.55f;a.shoulderModelScale=.59f;
    a.appearanceFlags|=(1<<AppearanceFlagQuadruped)|(1<<AppearanceFlagUnarmored);
    a.chestPosition={0,0,1.1f};a.headPosition={0,7.9f,.85f};
    a.handsPosition={5.1f,3.55f,-2.2f};a.feetPosition={4.6f,-5.65f,-2.6f};
    a.handsRotation={0,0,0};a.feetRotation=0;
    a.wingsModel=a.hairModel=a.tailModel=-1;
    a.chestModel=nova::modelSlot("zz-nova-fieldcraft","zzzzz-riven-body.cub",SpriteGolemBody);
    a.headModel=nova::modelSlot("zz-nova-fieldcraft","zzzzz-riven-head.cub",SpriteGolemHead);
    a.handsModel=nova::modelSlot("zz-nova-fieldcraft","zzzzz-riven-hand.cub",SpriteGolemHand);
    a.feetModel=nova::modelSlot("zz-nova-fieldcraft","zzzzz-riven-foot.cub",SpriteGolemFoot);
    a.shoulderModel=nova::modelSlot("zz-nova-fieldcraft","zzzzz-riven-arm.cub",SpriteGolemArm);
}
bool allowed(const Zone &z,const Spawn &spawn) {
    if (spawn.questZone[2]!=BossTag) return true;
    const auto &s=z.m_sleepingHill;
    return s.phase==Rising || s.phase==Fighting;
}
bool nearShell(World &w,Creature &p,const Zone::Object &face,const Point &lip) {
    return p.m_entityData.hostilityType==HostilityPlayer && p.m_entityData.hp>0 && !p.m_awaitingField &&
           p.m_legacySeal!=traveler::Seal{} && w.interactionLine(p.sightPosition(),lip,6.f,&face);
}
void use(World &w,Zone &z,Creature &player,const Interaction &i,ServerUpdates &out) {
    Site &s=z.m_sleepingHill;
    if(w.m_client || s.heart<0 || player.m_entityData.hp<=0 || player.m_entityData.hostilityType!=HostilityPlayer) return;
    if(i.position[2]==s.fossil && s.fossil>=0) {
        if(s.phase!=Fallen || s.echoMs>0)return;
        auto &face=z.m_objects[s.fossil];
        const Point lip=face.position+Point(0,1,2);
        if(!w.interactionLine(player.sightPosition(),lip,6.f,&face))return;
        const bool newlyUncovered=face.unused38==ShellTag;
        if(newlyUncovered) {
            const char brushed=1;
            if(!w.m_database.write(key(z)+"/tide-shell",&brushed,1))return;
            face.unused38=ShellTag|1;
            out.objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],s.fossil),face);
            dust(out,lip,10,.12f,.7f);
        }
        ServerUpdates::ScarPassage observation{};
        observation.player=player.m_id;observation.worldSeed=w.getSeed();
        observation.reply=ShellTag|(newlyUncovered?0:1);
        out.scarPassages.push_back(observation);
        sound(out,lip,SoundChannelHit,.76f,.46f);
        s.shellListeners.clear();
        for(const auto &entry:w.m_creatures) {
            auto *listener=entry.second;
            if(listener && nearShell(w,*listener,face,lip))s.shellListeners[listener->m_id]=listener->m_legacySeal;
        }
        s.echoMs=1250;
        return;
    }
    if(i.position[2]!=s.heart || s.phase!=Sleeping || (i.homeRevision!=LoosenKeystone && i.homeRevision!=ListenAtHeart) ||
       i.pickupKey!=keystoneStamp(w.getSeed(),z.m_position[0],z.m_position[1],s.heart) ||
       player.m_legacySeal==traveler::Seal{} || std::memcmp(i.homeOwner,player.m_legacySeal.data(),16))return;
    const auto &where=z.m_objects[s.heart].position;
    if(!w.canTouch(player.sightPosition(),z.m_objects[s.heart],5.f))return;
    if(i.homeRevision==ListenAtHeart) {
        auto &ear=s.listeners[player.m_id];
        if(ear.seal!=player.m_legacySeal){ear={};ear.seal=player.m_legacySeal;}
        return;
    }
    if(!writePhase(w,z,Stirring))return;
    s.listeners.clear();
    // 2.2.14 (FEEDBACK 11): the waking hill sounds as earth (Alpha's slam), not a monster groan.
    setPhase(z,Stirring,&out);sound(out,where,SoundSlamGround,.48f);dust(out,where,7,.24f,1.2f,true);
}
void restore(World &w,Zone &z) {
    auto &s=z.m_sleepingHill;
    if(w.m_client || s.heart<0)return;
    BytesIO b;bool found=false;
    if(!w.m_database.readOptional(key(z),b,found) || !found || b.size()!=2*sizeof(int))return;
    int phase=0,hp=1000;b.read(&phase,sizeof phase);b.read(&hp,sizeof hp);
    if(phase<Stirring || phase>Fallen)return;
    s.hpPermille=phase==Fallen ? 0 : (std::max)(1,(std::min)(1000,hp));
    // Older defeated hills retained the final nonlethal sample. Correct only
    // that completed journal. A failed write is safe to retry on another load.
    if(phase==Fallen && hp!=0) writePhase(w,z,Fallen);
    if(phase>=Rising) {
        // On ordinary reload the voxel journal already contains the shed skin.
        // Replay only missing edits after an interrupted save, preserving later
        // edits made in the opened space.
        for(const auto &v:s.skin)releaseSkin(w,z,v,nullptr);
        s.removed=true;s.exposedBands=PeelBands;
    }
    setPhase(z,phase,nullptr);
    if(phase==Fallen) {
        openShaft(w,z,nullptr);
        if(s.fossil>=0) {
            BytesIO shellMemory;bool brushed=false;
            if(w.m_database.readOptional(key(z)+"/tide-shell",shellMemory,brushed) && brushed && shellMemory.size()==1) {
                char mark=0;shellMemory.read(&mark,1);
                if(mark==1)z.m_objects[s.fossil].unused38=ShellTag|1;
            }
        }
    }
}
static void checkpointHealth(World &w,Zone &z,Creature &boss) {
    auto &s=z.m_sleepingHill;
    const auto &body=boss.m_entityData;
    if(body.hp<=0.f || (s.phase!=Fighting && s.phase!=Rising)) return;
    const int hp=(std::max)(1,(std::min)(1000,int(std::lround(1000.f*body.hp/boss.maxHP()))));
    if(hp==s.hpPermille) return;
    const int previous=s.hpPermille;
    s.hpPermille=hp;
    if(!writePhase(w,z,s.phase)) s.hpPermille=previous;
}
void recordDamage(World &w,Creature &boss) {
    const auto &home=boss.m_entityData.questZone;
    if(w.m_client || home[2]!=BossTag) return;
    if(auto *zone=w.zone(home[0],home[1])) checkpointHealth(w,*zone,boss);
}
void listenAtHill(World &w,Zone &z,int ms,ServerUpdates &out) {
    auto &s=z.m_sleepingHill;
    if(w.m_client || s.listeners.empty() || ms<=0)return;
    if(s.phase!=Sleeping){s.listeners.clear();return;}
    const auto &heart=z.m_objects[s.heart];
    const unsigned phase=heartClock(unsigned(w.getClock()),s.x,s.y);
    const bool first=ms<=500 && phase<unsigned(ms);
    const bool second=ms<=500 && (phase+PulsePeriod-PulseAfter)%PulsePeriod<unsigned(ms);
    bool audible=false;
    for(auto it=s.listeners.begin();it!=s.listeners.end();) {
        auto *p=w.creatureByID(it->first);auto &ear=it->second;
        if(!p || p->m_legacySeal!=ear.seal || p->m_entityData.hp<=0 || p->m_awaitingField ||
           p->m_entityData.velocity.squaredLength()>1.f || !w.canTouch(p->sightPosition(),heart,5.f)){
            it=s.listeners.erase(it);continue;
        }
        audible|=first || second;
        if(ms>500)ear.first=false;
        if(first)ear.first=true;
        if(second && ear.first) {
            ServerUpdates::ScarPassage e{};e.player=p->m_id;e.worldSeed=w.getSeed();e.reply=HeartHeard;e.position=heart.position;
            e.discoveries=traveler::stamp(ear.seal.data());e.archiveDone=w.m_day;out.scarPassages.push_back(e);
            it=s.listeners.erase(it);
        } else ++it;
    }
    if(audible) {
        // 2.2.222 (polish, sound): slam-ground pitched to .48/.57 lasted over 3 s a beat, two beats a
        // 2.6 s pulse: one continuous stacked rumble. Higher pitch (shorter), softer second beat.
        sound(out,heart.position,SoundSlamGround,first?.74f:.84f,first?.24f:.13f);
        dust(out,heart.position+Point(0,0,1),first?3:2,.08f,.34f);
    }
}
void tick(World &w,Zone &z,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    Site &s=z.m_sleepingHill;
    if(s.heart<0)return;
    int phase=z.m_objects[s.heart].unused38&7;
    listenAtHill(w,z,ms,out);
    if(phase==Fallen && s.echoMs>0 && s.fossil>=0 && !w.m_client) {
        const int previous=s.echoMs;
        s.echoMs=std::max(0,s.echoMs-ms);
        const auto &face=z.m_objects[s.fossil];
        const Point lip=face.position+Point(0,1,2);
        const bool lastNote=previous>360 && s.echoMs<=360;
        for(auto ear=s.shellListeners.begin();ear!=s.shellListeners.end();) {
            auto *p=w.creatureByID(ear->first);
            if(ms>400 || !p || p->m_legacySeal!=ear->second || !nearShell(w,*p,face,lip)) {
                ear=s.shellListeners.erase(ear);continue;
            }
            if(lastNote) {
                ServerUpdates::ScarPassage heard{};heard.player=p->m_id;heard.worldSeed=w.getSeed();heard.reply=ShellHeard;
                heard.position=lip;heard.depth=int(z.m_objects[s.heart].position[0]);heard.deepest=int(z.m_objects[s.heart].position[1]);
                heard.discoveries=traveler::stamp(ear->second.data());heard.archiveDone=w.m_day;out.scarPassages.push_back(heard);
                ear=s.shellListeners.erase(ear);
            } else ++ear;
        }
        if(previous>840 && s.echoMs<=840)sound(out,lip,SoundChannelHit,.96f,.28f);
        if(previous>360 && s.echoMs<=360) {
            sound(out,lip,SoundChannelHit,1.14f,.16f);
            dust(out,lip,3,.09f,.3f,true);
        }
    }
    if (phase==Sleeping || phase==Fallen)return;
    Creature *boss=s.spawn>=0 && s.spawn<int(z.m_spawns.size()) ? w.creatureByID(z.m_spawns[s.spawn]->creatureId) : nullptr;
    if(w.m_client && (!boss || boss->m_entityData.questZone[2]!=BossTag)) {
        boss=nullptr;
        for(const auto &entry:w.m_creatures) {
            auto *candidate=entry.second;
            if(candidate && candidate->m_entityData.questZone==plasma::Vector<3,int>(z.m_position[0],z.m_position[1],BossTag)) {
                boss=candidate;break;
            }
        }
    }
    if (boss && phase==Fighting) {
        if (w.m_client) {
            if (w.m_localPlayer) pushOutside(w,*w.m_localPlayer,*boss);
        } else {
            for(auto &a:w.m_creatures) if (a.second && a.second!=boss && a.second->m_entityData.hostilityType==HostilityPlayer)
                pushOutside(w,*a.second,*boss);
            faultAttack(w,s,*boss,ms,out,changed);
            // Also retain environmental damage and retry a failed journal write.
            s.lastWriteMs+=ms;
            if (s.lastWriteMs>=1200) {
                checkpointHealth(w,z,*boss);
                s.lastWriteMs=0;
            }
        }
    }
    if(w.m_client || (s.phase!=Stirring && s.phase!=Rising))return;
    s.elapsed+=ms;
    const auto where=z.m_objects[s.heart].position;
    if(s.phase==Stirring) {
        if(s.elapsed/490>s.beat) {
            s.beat=s.elapsed/490;sound(out,where,SoundSlamGround,.48f,.65f);
            dust(out,where+Point((s.beat%3-1)*5,2-s.beat,0),13,.38f,2.8f);
        }
        if(s.elapsed>=WakeMs && writePhase(w,z,Rising)) {
            fling(w,z,out);setPhase(z,Rising,&out);uncover(w,z,1,out);
            sound(out,where,SoundSmashJump,.56f);dust(out,where,15,.30f,1.8f);
        }
    } else if(s.phase==Rising) {
        if(boss) {boss->m_travelCalmMs=300;boss->m_entityData.acceleration={0,0,0};}
        uncover(w,z,(std::min)(PeelBands,1+s.elapsed*PeelBands/RiseMs),out);
        if(s.elapsed>=RiseMs && writePhase(w,z,Fighting)) setPhase(z,Fighting,&out);
    }
}
bool finish(World &w,Creature &boss,ServerUpdates &out) {
    if (w.m_client || boss.m_entityData.questZone[2]!=BossTag) return true;
    const auto &key=boss.m_entityData.questZone;
    Zone *z=w.zone(key[0],key[1]);if(!z)return false;
    auto &s=z->m_sleepingHill;
    if(s.phase<Rising || s.phase==Fallen || !writePhase(w,*z,Fallen))return false;
    setPhase(*z,Fallen,&out);openShaft(w,*z,&out);
    // 2.2.14 (FEEDBACK 11): the fall sounds as earth (Alpha's slam), not a monster groan.
    sound(out,boss.m_entityData.position,SoundSlamGround,.42f);dust(out,foot(s),32,.52f,4.4f);
    return true;
}
void pushOutside(World &w,Creature &c,const Creature &boss) {
    if(c.m_entityData.hp<=0 || boss.m_entityData.hp<=0 || boss.m_entityData.questZone[2]!=BossTag)return;
    auto &body=c.m_entityData;const auto &stone=boss.m_entityData;
    const Vec offset(body.position-stone.position);
    if(std::abs(offset[2])>=(body.appearance.size[2]+stone.appearance.size[2])*.5f)return;
    // Measure the actual shoulder in the approach direction. Along the narrow
    // axis a melee traveler can still reach the giant's ordinary hit volume.
    const float rx=(std::max)(.5f,stone.appearance.size[0]*.44f+body.appearance.size[0]*.5f);
    const float ry=(std::max)(.5f,stone.appearance.size[1]*.44f+body.appearance.size[1]*.5f);
    const float distance=std::sqrt(offset[0]*offset[0]+offset[1]*offset[1]);
    const float bearing=distance>.02f?std::atan2(offset[1],offset[0]):0.f;
    const auto outside=[&](float dx,float dy) {return dx*dx/(rx*rx)+dy*dy/(ry*ry);};
    if(outside(offset[0],offset[1])>=1.f)return;
    Point best=body.position;
    const float startRadius=outside(offset[0],offset[1]);
    float bestRadius=startRadius;
    for(float turn:{0.f,.52f,-.52f,1.05f,-1.05f,1.57f,-1.57f,3.14159f}) {
        const float dx=std::cos(bearing+turn),dy=std::sin(bearing+turn);
        for(float travel=.22f;travel<=2*(std::max)(rx,ry)+.22f;travel+=.22f) {
            Point step=body.position+Point(Fixed(dx*travel),Fixed(dy*travel),Fixed(0));
            const float r=outside(offset[0]+dx*travel,offset[1]+dy*travel);
            if(r<startRadius || w.isBlocked(step,body.appearance.size,true))break;
            if(r>bestRadius){bestRadius=r;best=step;}
            if(r>=1.f){body.position=step;return;}
        }
    }
    body.position=best;
}

} }
