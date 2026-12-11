#include "cube/WollayLegends.h"
#include "cube/DragonFlight.h"
#include "cube/MoonwakeFlight.h"
#include "cube/WollayHeights.h"
#include "cube/Interaction.h"
#include "cube/WollayWard.h"
#include "Nova.h"
#include "cube/FieldSightings.h"
#include "cube/WollayCaves.h"
#include "cube/WollayOldVoices.h"
#include "cube/WollayPilgrims.h"
#include "cube/WorldBlocks.h"
#include "cube/Behavior.h"
#include "cube/HitPacket.h"
#include "cube/SoundingCoil.h"
#include "cube/ClaimedDrop.h"
#include "cube/TravelerIdentity.h"
#include <map>
#include "cube/CoilSpine.h"
#include <filesystem>
#include <fstream>
#include <set>
#include "cube/WalkPathBehavior.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/Spawn.h"
#include "cube/SoundIds.h"
#include "cube/SpriteIds.h"
#include "cube/ServerUpdates.h"
#include "cube/BytesIO.h"
#include "cube/ItemIds.h"
#include <cstdio>

namespace cube { namespace legends {
namespace {
using Pos=plasma::Vector<3,Fixed>;
using Vec=plasma::Vector<3,float>;
const char *names[]={"Moonwake Whale","Crownback","Cindertrail Fox","Obsidian Wyrm","Sleeping Hill","Sounding Coil"};
const int races[]={RaceShark,RaceTurtle,RaceWolf,RaceDragon,RaceGolem,RaceShark};
unsigned track(World &w,int zx,int zy,Species s) { return wollay::landHash(unsigned(w.m_generationSeed)+unsigned(s)*191u,zx,zy); }
int surface(World &w,int x,int y) {
    auto *f=w.getField(x,y);
    if(!f) return int(w.terrainHeight(x,y,nullptr))+9;
    int z=f->m_baseZ+f->m_size;
    // Ignore floating architecture when tracing a ground-bound migrating animal.
    int top=(std::min)(z,f->m_groundZ+34);
    for(int h=top;h>=f->m_baseZ;--h) {
        auto type=w.getBlock(x,y,h,nullptr).blockType();
        if(type!=BlockAir && type!=BlockWater && type!=BlockLeaves && type!=BlockTree) return h+1;
    }
    return f->m_groundZ+9;
}
// Read the exterior ground from a loaded, finished column. A tree can arch
// above a route. A stone roof, deep water or suspended ledge cannot be a bed.
bool trailColumn(const Field *field,int &feet) {
    if(!field || !field->m_size)return false;
    const int top=(std::min)(field->m_baseZ+field->m_size-1,field->m_groundZ+34);
    const int bottom=(std::max)(field->m_baseZ,field->m_groundZ-32);
    for(int z=top;z>=bottom;--z) {
        const auto &block=field->m_blocks[z-field->m_baseZ];
        const int material=block.blockType();
        if(material==BlockAir || material==BlockLeaves || material==BlockTree)continue;
        if(block.isInterior() || !(material==BlockRock || material==BlockGround || material==BlockGrass ||
           material==BlockSand || material==BlockSnow || material==BlockWet || material==BlockRoad))return false;
        feet=z+1;return true;
    }
    return false;
}
bool trailBed(World &world,int x,int y,const Vec &body,Pos &foot) {
    const Fixed px=Fixed(x)+.5f,py=Fixed(y)+.5f;
    int highest=0,lowest=0;
    if(!trailColumn(world.getField(x,y),highest))return false;
    lowest=highest;
    const int x0=int(px-Fixed(body[0]*.5f)),x1=int(px+Fixed(body[0]*.5f));
    const int y0=int(py-Fixed(body[1]*.5f)),y1=int(py+Fixed(body[1]*.5f));
    for(int iy=y0;iy<=y1;++iy)for(int ix=x0;ix<=x1;++ix) {
        int height=0;
        if(!trailColumn(world.getField(ix,iy),height))return false;
        highest=(std::max)(highest,height);lowest=(std::min)(lowest,height);
        if(highest-lowest>1)return false;
    }
    foot={px,py,Fixed(highest)+.08f};
    const Pos center=foot+Pos(0,0,body[2]*.5f);
    return !world.isBlocked(center,body,true);
}
// The crests can break the surface while the animal's head and each
// swimming segment remain over open seawater. This inexpensive survey runs
// only in the small fraction of ocean zones chosen for a coil.
bool openWater(World &w,Zone *zone,int x,int y) {
    return w.getBlock(x,y,-1,zone).blockType()==BlockWater &&
           w.getBlock(x,y,-8,zone).blockType()==BlockWater &&
           w.getBlock(x,y,1,zone).blockType()==BlockAir;
}
bool serpentRange(World &w,Zone &z,int x,int y) {
    for (int u=-60;u<=60;u+=6) for (int v=-48;v<=48;v+=6) {
        if (u*u*48*48+v*v*60*60>60*60*48*48) continue;
        if (!openWater(w,&z,x+u,y+v)) return false;
    }
    return true;
}
void disturbSeal(World &w,Zone &zone,int x,int y,int h,ServerUpdates &out) {
    for(int a=-2;a<=2;++a) for(int b=-2;b<=2;++b) {
        if(!wollay::isCaveSeal(w.getBlock(x+a,y+b,h,&zone))) continue;
        Zone::CubeChange c;
        c.position={x+a,y+b,h}; c.day=-1; c.block=airCube;
        w.setBlock(x+a,y+b,h,c.block,&zone);
        zone.recordBlock(c); zone.m_modified=true; out.blocks.push_back(c);
    }
}
// Work from the completed surface, including cuts through hills and canopy.
int openMountainColumn(const Zone &z,int x,int y) {
    if(x/256!=z.m_position[0] || y/256!=z.m_position[1])return -1;
    const auto &field=z.m_fields[(y&255)*256+(x&255)];
    for(int i=field.m_size-1;i>=0;--i) {
        const auto &block=field.m_blocks[i];
        int kind=block.blockType();
        if(kind==BlockAir)continue;
        if(block.isInterior() || (kind!=BlockGrass && kind!=BlockGround && kind!=BlockSnow && kind!=BlockRock))return -1;
        return field.m_baseZ+i+1;
    }
    return -1;
}
int flightFoot(const Field &field,int minimum) {
    for(int i=field.m_size-1;i>=0;--i)
        if(field.m_blocks[i].isSolid())return (std::max)(minimum,field.m_baseZ+i+1);
    return minimum;
}
bool sleepingShelf(const Zone &z,int x,int y,int &foot) {
    foot=openMountainColumn(z,x,y);
    if(foot<60)return false;
    // Folded wings, belly and snout all need support. A treetop or roof under
    // just one wing disqualifies the ledge.
    for(int dx:{-4,0,4})for(int dy:{-4,0,4}) {
        int h=openMountainColumn(z,x+dx,y+dy);
        if(h<0 || std::abs(h-foot)>3)return false;
    }
    int lower=foot;
    for(const auto &d:{std::pair<int,int>{24,0},{-24,0},{0,24},{0,-24},{32,24},{-32,-24},{32,-24},{-32,24}}) {
        int h=openMountainColumn(z,x+d.first,y+d.second);
        if(h>0)lower=(std::min)(lower,h);
    }
    int ax,ay,az;
    return foot-lower>=14 && roostLookout(z,x,y,foot,ax,ay,az);
}

// 2.2.39: what the wanderers give a traveler who stays with them. Each kind of keepsake is
// given at most once in so many days for one home range; the day sits in its own optional key
// beside the save (nothing in the zone or the spawn changes), so old saves need nothing.
Creature *nearestTraveler(World &w,const Pos &at,float &d2) {
    Creature *best=nullptr;d2=1e30f;
    for(const auto id:w.m_fieldTravelers) {
        auto *p=w.creatureByID(id);
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0)continue;
        const float d=Vec(p->m_entityData.position-at).squaredLength();
        if(d<d2){d2=d;best=p;}
    }
    return best;
}
std::string rangeKey(const char *kind,int zx,int zy) {
    return std::string("nova/legends/v1/keepsake/")+kind+"/"+std::to_string(zx)+"_"+std::to_string(zy);
}
enum class Offering { Retry, Resting, Given };
Offering leaveKeepsake(World &w,const std::string &key,int days,const Item &item,Pos &at,
                       const Creature &owner,ServerUpdates &out) {
    if(w.m_client || key.empty() || w.m_day<0)return Offering::Retry;
    std::set<Zone *> changed;
    bool claimed=false;
    if(!leaveClaimedDrop(w,key,item,at,0.f,&owner,false,claimed,changed,days))
        return claimed?Offering::Resting:Offering::Retry;
    auto *zone=*changed.begin();
    at=zone->m_items.back().position;
    out.items.emplace_back(*zone);
    return Offering::Given;
}
// A witness shares this stretch of trail above ground, with a clear view of the animal.
bool seesWalker(World &w,Creature &person,Creature &animal,float reach) {
    const auto &e=person.m_entityData;
    return e.hostilityType==HostilityPlayer && e.hp>0 && !person.m_awaitingField &&
           std::abs(float(e.position[2]-animal.m_entityData.position[2]))<12.f &&
           w.interactionLine(person.sightPosition(),animal.sightPosition(),reach);
}
Creature *trailWitness(World &w,Creature &animal,std::map<long long,int> &attended,float radius,int required,int ms,bool moving) {
    Creature *best=nullptr;
    // Drop disconnected witnesses and let a missed stretch fade.
    for(auto it=attended.begin();it!=attended.end();) {
        auto *p=w.creatureByID(it->first);
        if(!p || p->m_entityData.hp<=0)it=attended.erase(it);
        else {
            if(!moving || !seesWalker(w,*p,animal,radius))it->second=(std::max)(0,it->second-ms/3);
            if(it->second==0)it=attended.erase(it);else ++it;
        }
    }
    if(moving)for(auto id:w.m_fieldTravelers) {
        auto *p=w.creatureByID(id);
        if(!p || !seesWalker(w,*p,animal,radius))continue;
        int &time=attended[id];time=(std::min)(required,time+ms);
        if(time==required && (!best || p->m_id<best->m_id))best=p;
    }
    return best;
}

bool giftGround(World &w,int x,int y,Pos &at) {
    int feet=0;
    if(!trailColumn(w.getField(x,y),feet))return false;
    at={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(feet)+.08f};
    return w.getBlock(x,y,feet,nullptr).blockType()==BlockAir &&
        !w.isBlocked(at+Pos(0,0,Fixed(.35f)),Vec(.45f,.45f,.50f),true);
}
struct FlightPage {
    int day=-1,x=0,y=0,z=0,bearing=0;
    bool valid() const {
        return day>=0 && x>=0 && x<ZonesPerWorld*BlocksPerZone && y>=0 && y<ZonesPerWorld*BlocksPerZone &&
               z>=-32768 && z<=32767 && bearing>=0 && bearing<4;
    }
};
bool loadFlight(World &w,const std::string &key,FlightPage &page) {
    BytesIO bytes;bool found=false;
    if(key.empty() || !w.m_database.readOptional(key,bytes,found))return false;
    page={};if(!found)return true;
    if(bytes.size()!=sizeof(page))return false;
    bytes.read(&page,sizeof(page));return page.valid();
}
void sendFlightPage(World &w,Creature &p,const FlightPage &page,int tag,ServerUpdates &out) {
    ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=tag;
    e.discoveries=traveler::stamp(p.m_legacySeal.data());e.archiveDone=page.day;e.layer=page.bearing;
    e.position={page.x,page.y,page.z};out.scarPassages.push_back(e);
}
bool fileFlight(World &w,Creature &p,float yaw,ServerUpdates &out) {
    const auto key=traveler::key("nova/moonwake/first-flight/v1/",p.m_legacySeal.data());
    FlightPage page;
    if(w.m_client || !w.m_database.writeAtomically([&] {
        if(!loadFlight(w,key,page))return false;
        if(page.day>=0)return true;
        const auto &at=p.m_entityData.position;
        page={w.m_day,int(at[0]),int(at[1]),int(at[2]),(int(std::floor(std::remainder(yaw,360.f)/90.f+.5f))+4)%4};
        return page.valid() && w.m_database.write(key,reinterpret_cast<const char*>(&page),sizeof(page));
    }))return false;
    sendFlightPage(w,p,page,MoonwakePage,out);return true;
}
bool plumeLanding(World &w,const Pos &release,Pos &at) {
    for(const auto &shift:{std::pair<int,int>{0,0},{2,0},{-2,0},{0,2},{0,-2}}) {
        const int x=int(release[0])+shift.first,y=int(release[1])+shift.second;
        auto *field=w.getField(x,y);
        if(!field || field->m_size<=0)continue;
        const int high=(std::min)(int(release[2]),field->m_baseZ+field->m_size-1);
        const int low=(std::max)(field->m_baseZ,high-320);
        for(int h=high;h>=low;--h) {
            const auto &block=field->m_blocks[h-field->m_baseZ];const int kind=block.blockType();
            if(kind==BlockAir)continue;
            if(!block.isSolid() || block.isInterior() || kind==BlockLeaves || kind==BlockTree)break;
            const Pos ground(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h+1)+.08f);
            if(ground[2]>=release[2] || w.isBlocked(ground+Pos(0,0,.35f),Vec(.45f,.45f,.5f),true) ||
               !w.interactionLine(release,ground,320.f))break;
            at=ground;return true;
        }
    }
    return false;
}
// The open natural top of a mountain column: a fissure can open there.
int ventTop(const Field &field) {
    for(int i=field.m_size-1;i>=0;--i) {
        const auto &block=field.m_blocks[i];
        const int kind=block.blockType();
        if(kind==BlockAir)continue;
        if(block.isInterior() || (kind!=BlockRock && kind!=BlockGround && kind!=BlockSnow && kind!=BlockGrass))return -1;
        return field.m_baseZ+i+1;
    }
    return -1;
}

#include "SoundingCoil.inl"
#include "RoostCountry.inl"

class Wander final : public Behavior {
public:
    Wander(Species k,int px,int py,int pz):s(k),x(px),y(py),height(pz) {}
    Behavior *clone() override {
        auto *copy=new Wander(s,x,y,height);copy->facing=facing;return copy;
    }
    void roost(int rx,int ry,int rz,float heading) { x=rx;y=ry;height=rz;facing=heading; }
    void wyrmBed(World &w,int zx,int zy,Pos &out,float &yaw) const {
        const auto r=aboveCliff(track(w,zx,zy,Dragon),w.m_day,w.m_time,facing);
        out={Fixed(x)+.5f+r.x,Fixed(y)+.5f+r.y,Fixed(height)+r.z};yaw=r.yaw;
        if(r.z<=0.f)return;
        if(auto *field=w.getField(int(out[0]),int(out[1])))
            out[2]=(std::max)(out[2],Fixed(flightFoot(*field,height))+.08f);
    }
    bool air(World &world,int zx,int zy,Pos &out,float &yaw) {
        const unsigned now=unsigned(world.getClock());
        if(!cacheSet || now-lastCheck>=240u) {
            lastBed=whalePosition(world,zx,zy,lastYaw);lastCheck=now;cacheSet=true;
        }
        out=lastBed;yaw=lastYaw;return true;
    }
    bool bed(World &world,int zx,int zy,const Vec &body,Pos &out,float &yaw) {
        const auto position=route(s,track(world,zx,zy,s),world.m_day,world.m_time);
        yaw=position.yaw;
        const int wantedX=x+int(std::floor(position.x)),wantedY=y+int(std::floor(position.y));
        const unsigned now=unsigned(world.getClock());
        if(cacheSet && wantedX==lastX && wantedY==lastY && now-lastCheck<2400u) {
            if(cacheValid)out=lastBed;
            return cacheValid;
        }
        cacheSet=true;cacheValid=false;lastX=wantedX;lastY=wantedY;lastCheck=now;
        // Feet and full body have to fit on the same connected footprint.
        // Search a small shoulder of the scheduled track, not a remote plain.
        constexpr int compass[][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1}};
        for(int radius:{0,2,5,9,15}) {
            const int count=radius?8:1;
            for(int i=0;i<count;++i) {
                const int px=wantedX+radius*compass[i][0],py=wantedY+radius*compass[i][1];
                if(trailBed(world,px,py,body,lastBed)) {
                    out=lastBed; cacheValid=true;return true;
                }
            }
        }
        return false;
    }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        if(!out || w->m_client) return true;
        auto &e=c->m_entityData;
        const bool walks=s==Castle || s==Fox || s==Titan;
        if(!walks) { e.velocity={0,0,0}; e.acceleration={0,0,0}; }
        elapsed+=ms;
        if(s!=Dragon && elapsed<185) return true;
        const float dt=(std::min)(.4f,elapsed*.001f); elapsed=0;
        const int zx=e.questZone[0],zy=e.questZone[1];
        const auto r=route(s,track(*w,zx,zy,s),w->m_day,w->m_time);
        Pos target(Fixed(x)+r.x,Fixed(y)+r.y,0);
        if(s==Whale) {
            float yaw=0; target=whalePosition(*w,zx,zy,yaw);
        } else if(s==Dragon) {
            float heading=0;wyrmBed(*w,zx,zy,target,heading);
            target[2]+=Fixed(e.appearance.size[2]*.5f+.1f);
            const float oldHeading=e.rotation[2];
            turnCoil(e.rotation[2],heading,70.f*dt);
            const float turn=std::remainder(e.rotation[2]-oldHeading,360.f)/(std::max)(.001f,dt);
            const float lift=dragonAirWeight(w->m_time),ease=1.f-std::exp(-3.f*dt);
            const float bank=std::clamp(-1.3f*turn,-24.f,24.f)*lift;
            const Vec movement(target-e.position);
            const float angle=std::atan2(movement[2],std::hypot(movement[0],movement[1]))*57.2957795f;
            const float pitch=movement.squaredLength()>.0004f?std::clamp(angle,-17.f,22.f)*lift:0.f;
            e.rotation[1]+=(bank-e.rotation[1])*ease;
            e.rotation[0]+=(pitch-e.rotation[0])*ease;
        } else if(s==Serpent) target[2]=Fixed(r.z);
        else if(s==Castle || s==Fox) {
            float heading=r.yaw;
            if(!bed(*w,zx,zy,e.appearance.size,target,heading)) {
                c->clearPath();e.acceleration={0,0,0};return true;
            }
        } else {
            if(s==Titan && !stirs(w->m_time) && !wollay::isCaveSeal(w->getBlock(x,y,height,nullptr)))
                target[0]+=Fixed(6);
            const int h=surface(*w,int(target[0]),int(target[1]));
            target[2]=Fixed(h)+(walks?0.f:e.appearance.size[2]*.5f)+r.z;
        }
        if(s==Castle && hasFootprint) {
            const Vec step(e.position-lastFootprint);
            if(step[0]*step[0]+step[1]*step[1]>=6.25f) {
                lastFootprint=e.position;
                tread(*c,*w,*out);
                // The small bell at the gate only rocks when the animal walks.
                if(++steps%5==0) {
                    ServerUpdates::SoundPacket bell;
                    bell.position=Vec(e.position+Pos(0,0,e.appearance.size[2]*.6f));
                    bell.sound=wollay::WardBellPeal;bell.volume=.19f;bell.pitch=steps%10?1.38f:1.24f;
                    out->sounds.push_back(bell);
                }
            }
        } else if(s==Castle) {lastFootprint=e.position;hasFootprint=true;}
        if(s==Serpent) {
            if(!coil.update(*w,*c,*out,target,dt)) {
                swimCoil(*w,e.position,target,5.8f*dt);
                turnCoil(e.rotation[2],r.yaw,66.f*dt);
                swimmingCrests(*w,*c,*out,dt);
            }
        } else if(s==Whale) e.position=target;
        else if(walks && s==Fox && pauseUntil && static_cast<int>(pauseUntil-unsigned(w->getClock()))>0) {
            // It stops where the trail ends and looks back at whoever came after it.
            c->clearPath();e.acceleration={0,0,0};
        }
        else if(walks) {
            if(!c->m_path.empty() && Vec(c->m_pathGoal-target).squaredLength()>16.f) c->clearPath();
            WalkPathBehavior walker(1.5f);
            walker.m_timer=0; walker.m_path.push_back(target); walker.Update(c,w,int(dt*1000.f),out);
        }
        else {
            Vec direction(target-e.position);
            float d=std::sqrt(direction.squaredLength());
            if(d>.03f) {
                const auto next=e.position+Pos(direction*((std::min)(1.f,6.f*dt/d)));
                e.position=next;
            }
        }
        if(!walks && s!=Serpent && s!=Dragon) e.rotation[2]=r.yaw;
        if(s==Titan && stirs(w->m_time) && (int(e.position[0])-x)>7) {
            auto *zone=w->zone(zx,zy);
            if(zone) disturbSeal(*w,*zone,x,y,height,*out);
        }
        if(s==Serpent && float(e.position[2])>-1.7f && !aboveSwell) {
            ServerUpdates::ParticlePacket wake;
            wake.position=e.position; wake.position[2]=Fixed(1);
            wake.acceleration={0,0,1.25f}; wake.type=ParticleGlow; wake.count=8;
            wake.size=.14f; wake.spread=1.9f; wake.color={.62f,.82f,.83f,.72f};
            out->particles.push_back(wake);
            ServerUpdates::SoundPacket breath; breath.position=Vec(wake.position);
            breath.sound=SoundWatersplash;breath.pitch=.59f;breath.volume=.52f;out->sounds.push_back(breath);
        }
        if(s==Serpent) aboveSwell=float(e.position[2])>-1.7f;
        if(s==Dragon &&
#ifdef NOVA_DRAGON_AIR_WEIGHT
           dragonAirWeight(w->m_time)<=.001f &&
#else
           !night(w->m_time) &&
#endif
           ridge_dragon::crosses(w->m_time,c->m_id,unsigned(dt*1000.f),5200,0) &&
           Vec(e.position-Pos(x,y,height)).squaredLength()<121.f) {
            ServerUpdates::ParticlePacket breath;
            const auto frame=ridge_dragon::pose(*w,*c,e.position,e.rotation[2],e.attackRotation);
            breath.position=frame.world(frame.nose);
            breath.acceleration=ridge_dragon::yaw({0,.59f,.64f},e.rotation[2]+frame.look);breath.count=3;breath.spread=.24f;breath.size=.23f;
            breath.color={.53f,.62f,.71f,.37f};breath.type=ParticleGlow;out->particles.push_back(breath);
            if(((w->m_time+unsigned(c->m_id&1023)*10u)/52000u)%3==0) {
                ServerUpdates::SoundPacket exhale;exhale.position=Vec(breath.position);exhale.sound=DragonExhale;
                exhale.pitch=.89f;exhale.volume=.14f;out->sounds.push_back(exhale);
            }
        }
        if(s==Fox) {
            if(night(w->m_time))leaveTrail(*c,*w,*out);
            else {pawCount=0;hasListener=false;hasFootprint=false;}
        }
        // 2.2.39: presence at traveling distance and a small keepsake for those who follow.
        if(s==Whale) whaleLife(*c,*w,*out,dt);
        else if(s==Castle) castleFollowers(*c,*w,*out,dt);
        else if(s==Fox) {
            if(night(w->m_time) || pauseUntil)foxFollowers(*c,*w,*out,dt);
            else attended.clear();
        }
        else if(s==Dragon) lair(*c,*w,*out);
        return true;
    }
private:
    bool cacheSet=false,cacheValid=false;
    int lastX=0,lastY=0;
    unsigned lastCheck=0;
    Pos lastBed; float lastYaw=0;
    float facing=0;
    CoilDefense coil;
    Species s; int x,y,height,elapsed=0; bool hasListener=false,aboveSwell=false;
    Pos lastFootprint;bool hasFootprint=false;unsigned steps=0;
    struct Paw {Pos point;float yaw=0;unsigned clock=0;};
    Paw prints[12];int pawCount=0,nextPaw=0;
    unsigned lastGlow=0,lastCall=0;
    // 2.2.39 presence and keepsakes (not saved: a returning traveler starts each count afresh).
    unsigned lastBlow=0,nextBlow=21000,lastRumble=0,nextRumble=26000,lastLair=0,ventSearch=0,pauseUntil=0,rideWindow=0;
    int lairBeat=0,keepsakeDay=-1,ventCount=0;bool ventsTried=false;
    Pos vents[3];
    std::map<long long,int> attended;
    std::map<long long,MoonwakeFlight> flights;
    std::set<std::string> thanked;
    long long foxWitness=0;
    unsigned lastOffer=0;
    bool canOffer(unsigned now) {
        if(lastOffer && now-lastOffer<1200u)return false;
        lastOffer=now;return true;
    }


    // The Moonwake whale breathes: now and then a slow plume of mist from the crown of its head and a
    // long low exhale, heard only near it. A glider that rides its wake half a minute finds a
    // wind-plume drifting down to the ground below.
    void whaleLife(Creature &whale,World &w,ServerUpdates &out,float dt) {
        const auto &e=whale.m_entityData;
        const unsigned now=static_cast<unsigned>(w.getClock());
        const float turn=e.rotation[2]*.0174532925f,fx=-std::sin(turn),fy=std::cos(turn);
        float d2=0;nearestTraveler(w,e.position,d2);
        if(d2<130.f*130.f && now-lastBlow>=nextBlow) {
            lastBlow=now;nextBlow=30000u+wollay::landHash(unsigned(whale.m_id),now/1000u,0x626c6f77u)%22000u;
            const Pos crown=e.position+Pos(Fixed(fx*8.5f),Fixed(fy*8.5f),Fixed(e.appearance.size[2]*.5f+.3f));
            ServerUpdates::ParticlePacket spout;spout.type=ParticleGlow;spout.position=crown;spout.count=16;spout.spread=1.f;
            spout.size=.36f;spout.color={.88f,.93f,.98f,.5f};spout.acceleration={0,0,2.7f};out.particles.push_back(spout);
            ServerUpdates::ParticlePacket haze=spout;haze.count=9;haze.spread=2.3f;haze.size=.6f;haze.color={.82f,.88f,.95f,.28f};
            haze.acceleration={-.6f*fx,-.6f*fy,1.1f};out.particles.push_back(haze);
            ServerUpdates::SoundPacket breath;breath.position=Vec(crown);breath.sound=DragonExhale;breath.pitch=.47f;breath.volume=.2f;
            out.sounds.push_back(breath);
        }
        const auto pass=whalePassage(whaleTrack(w.m_generationSeed,e.questZone[0],e.questZone[1]),w.m_day,w.m_time);
        if(!pass.present()) {flights.clear();return;}
        if(pass.path!=rideWindow) {rideWindow=pass.path;flights.clear();thanked.clear();}
        for(auto it=flights.begin();it!=flights.end();) {
            if(now-it->second.seenAt>800u)it=flights.erase(it);else ++it;
        }
        for(const auto id:w.m_fieldTravelers) {
            auto *p=w.creatureByID(id);
            if(!p || p->m_entityData.hp<=0 || p->m_awaitingField || p->m_legacySeal==traveler::Seal{} ||
               p->m_entityData.hostilityType!=HostilityPlayer || !p->m_entityData.binaryToggles.gliding) {
                flights.erase(id);continue;
            }
            const bool inWake=openWakeLift(w,e.position,e.rotation[2],p->m_entityData.position)>0.f;
            if(!inWake && !flights.count(id))continue;
            auto &flight=flights[id];flight.sample(p->m_legacySeal,now,int(dt*1000.f),inWake);
            int &held=flight.held;
            if(!inWake || held<30000)continue;
            if(!flight.filed) {
                flight.filed=fileFlight(w,*p,e.rotation[2],out);
                if(!flight.filed){held=28700;continue;}
            }
            const auto seal=traveler::hex(p->m_legacySeal.data());
            if(seal.empty() || thanked.count(seal))continue;
            const auto &q=p->m_entityData.position;
            Pos at;
            if(!plumeLanding(w,q,at))continue;
            const auto key=rangeKey("moonwake",e.questZone[0],e.questZone[1])+"/"+seal;
            Item plume;plume.category=ItemCategoryMaterial;plume.id=87;plume.level=1;
            const auto gift=leaveKeepsake(w,key,1,plume,at,*p,out);
            if(gift==Offering::Retry){held=28700;continue;}
            thanked.insert(seal);
            if(gift!=Offering::Given)continue;
            // The plume falls out of the rider's slipstream, along the channel we just found.
            const Pos rest=at+Pos(0,0,Fixed(.5f));
            for(int i=1;i<=7;++i) {
                const float t=float(i)/8.f;
                ServerUpdates::ParticlePacket mote;mote.type=ParticleGlow;mote.count=2;mote.spread=.4f;mote.size=.18f;
                mote.position=q+Pos(Vec(rest-q)*t);mote.color={.9f,.95f,1.f,.55f};mote.acceleration={0,0,-.6f};
                out.particles.push_back(mote);
            }
        }
    }
    // Crownback's tread: each heavy footfall thuds and lifts a little dust under that foot.
    void tread(Creature &shell,World &w,ServerUpdates &out) {
        const auto &e=shell.m_entityData;
        float d2=0;nearestTraveler(w,e.position,d2);
        if(d2>84.f*84.f)return;
        const float turn=e.rotation[2]*.0174532925f,fx=-std::sin(turn),fy=std::cos(turn);
        const float side=(steps&1)?1.f:-1.f,fore=(steps&2)?1.f:-1.f;
        const float u=side*e.appearance.size[0]*.42f,v=fore*e.appearance.size[1]*.34f;
        const Pos foot=e.position+Pos(Fixed(fy*u+fx*v),Fixed(-fx*u+fy*v),Fixed(.25f-e.appearance.size[2]*.5f));
        ServerUpdates::SoundPacket thud;thud.position=Vec(foot);thud.sound=SoundSlamGround;thud.volume=.3f;
        thud.pitch=.38f+.03f*float(steps%3);out.sounds.push_back(thud);
        ServerUpdates::ParticlePacket dust;dust.type=ParticleGlow;dust.position=foot;dust.count=7;dust.spread=1.3f;dust.size=.34f;
        dust.color={.52f,.46f,.36f,.42f};dust.acceleration={0,0,.55f};out.particles.push_back(dust);
    }
    // Walk beside the walking castle long enough and a stone works loose from its old keep.
    void castleFollowers(Creature &shell,World &w,ServerUpdates &out,float dt) {
        const auto &e=shell.m_entityData;
        if(keepsakeDay==w.m_day)return;
        const bool walking=e.velocity[0]*e.velocity[0]+e.velocity[1]*e.velocity[1]>.02f;
        auto *p=trailWitness(w,shell,attended,36.f,80000,int(dt*1000.f),walking);
        if(!p || !canOffer(unsigned(w.getClock())))return;
        const int zx=e.questZone[0],zy=e.questZone[1];
        const float turn=e.rotation[2]*.0174532925f,fx=-std::sin(turn),fy=std::cos(turn);
        Pos at=e.position-Pos(Fixed(fx*e.appearance.size[1]*.62f),Fixed(fy*e.appearance.size[1]*.62f),Fixed(0));
        if(!giftGround(w,int(at[0]),int(at[1]),at) || std::abs(float(at[2]-e.position[2]))>e.appearance.size[2]*.5f+3.f)return;
        Item stone;stone.category=ItemCategoryMaterial;stone.level=1;
        stone.id=static_cast<unsigned char>(MaterialArtifactSeal+int(track(w,zx,zy,Castle)%3u));
        const auto gift=leaveKeepsake(w,rangeKey("crownback",zx,zy),3,stone,at,*p,out);
        if(gift!=Offering::Retry){keepsakeDay=w.m_day;attended.clear();}
        if(gift!=Offering::Given)return;
        ServerUpdates::SoundPacket fall;fall.position=Vec(at);fall.sound=SoundDestroy2;fall.volume=.32f;fall.pitch=.72f;
        out.sounds.push_back(fall);
        ServerUpdates::ParticlePacket grit;grit.type=ParticleLitCube;grit.position=at+Pos(0,0,Fixed(.4f));grit.count=6;
        grit.spread=.9f;grit.size=.16f;grit.color={.56f,.54f,.49f,1.f};grit.acceleration={0,0,2.f};out.particles.push_back(grit);
    }
    // Follow the spirit fox through a night and it stops where its trail ends, looks back, and
    // leaves a soulflower where it stood.
    void foxFollowers(Creature &fox,World &w,ServerUpdates &out,float dt) {
        auto &e=fox.m_entityData;
        const unsigned now=static_cast<unsigned>(w.getClock());
        if(keepsakeDay==w.m_day)return;
        if(pauseUntil) {
            auto *p=w.creatureByID(foxWitness);
            if(!p || !seesWalker(w,*p,fox,28.f)) {
                attended.erase(foxWitness);pauseUntil=0;foxWitness=0;return;
            }
            if(static_cast<int>(pauseUntil-now)>0) {
                const Vec look(p->m_entityData.position-e.position);
                if(look[0]*look[0]+look[1]*look[1]>.01f)e.rotation[2]=std::atan2(-look[0],look[1])*57.2957795f;
                return;
            }
            pauseUntil=0;foxWitness=0;
            Pos at;
            if(!giftGround(w,int(e.position[0]),int(e.position[1]),at))return;
            Item flower;flower.category=ItemCategoryMaterial;flower.id=MaterialItemSoulflower;flower.level=1;
            const auto gift=leaveKeepsake(w,rangeKey("cindertrail",e.questZone[0],e.questZone[1]),3,flower,at,*p,out);
            if(gift!=Offering::Retry){keepsakeDay=w.m_day;attended.clear();}
            if(gift!=Offering::Given)return;
            ServerUpdates::ParticlePacket glow;glow.type=ParticleGlow;glow.position=at+Pos(0,0,Fixed(.3f));glow.count=10;
            glow.spread=.6f;glow.size=.2f;glow.color={.42f,.86f,.80f,.75f};glow.acceleration={0,0,.8f};out.particles.push_back(glow);
            return;
        }
        auto *p=trailWitness(w,fox,attended,26.f,65000,int(dt*1000.f),true);
        if(!p || !canOffer(now))return;
        foxWitness=p->m_id;pauseUntil=now+5200u;
        ServerUpdates::SoundPacket call;call.sound=CindertrailCall;call.position=Vec(e.position);call.volume=.5f;call.pitch=.92f;
        out.sounds.push_back(call);
    }
    // The Obsidian Wyrm asleep in its mountain: thin smoke threads from fissures in the slope above
    // the shelf, fuller on each slow breath; a deep rumble in the rock now and then; and, once in a
    // few days, a ruby cooling in the grit beside its body for a traveler who climbs that close.
    void findVents(World &w,unsigned key) {
        ventsTried=true;ventCount=0;
        for(int k=0;k<48 && ventCount<3;++k) {
            const unsigned r=wollay::landHash(key,k,0x76656e74u);
            const float a=float(r%6283u)*.001f,reach=9.f+float((r>>13)%20u);
            const int vx=x+int(std::cos(a)*reach),vy=y+int(std::sin(a)*reach);
            const auto *field=w.getField(vx,vy);
            if(!field || !field->m_size)continue;
            const int top=ventTop(*field);
            if(top<height+3 || top>height+44)continue;
            bool spaced=true;
            for(int i=0;i<ventCount;++i) {
                const Vec gap(vents[i]-Pos(Fixed(vx),Fixed(vy),vents[i][2]));
                if(gap[0]*gap[0]+gap[1]*gap[1]<36.f)spaced=false;
            }
            if(spaced)vents[ventCount++]=Pos(Fixed(vx)+.5f,Fixed(vy)+.5f,Fixed(top));
        }
    }
    void lair(Creature &wyrm,World &w,ServerUpdates &out) {
        if(dragonAirWeight(unsigned(w.m_time))>.001f)return;
        const unsigned now=static_cast<unsigned>(w.getClock());
        const bool waking=w.m_time>=1136*60000 && w.m_time<1140*60000;
        if(now-lastLair<(waking?850u:1300u))return;
        lastLair=now;
        const Pos roost(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(height));
        float d2=0;Creature *p=nearestTraveler(w,roost,d2);
        if(!p || d2>210.f*210.f)return;
        const unsigned key=track(w,wyrm.m_entityData.questZone[0],wyrm.m_entityData.questZone[1],Dragon);
        if(!ventCount && (!ventsTried || now-ventSearch>=60000u)) {ventSearch=now;findVents(w,key);}
        const bool exhale=(++lairBeat%(waking?2:4))==0;
        for(int i=0;i<ventCount;++i) {
            ServerUpdates::ParticlePacket smoke;smoke.type=ParticleGlow;smoke.position=vents[i]+Pos(0,0,Fixed(.3f));
            smoke.count=exhale?(waking?7:5):2;smoke.size=exhale?.55f:.38f;smoke.spread=.45f;
            smoke.color={.27f,.26f,.27f,exhale?.44f:.32f};smoke.acceleration={.15f,.08f,exhale?2.2f:1.5f};
            out.particles.push_back(smoke);
        }
        if(exhale && ventCount && lairBeat%16==0) {
            ServerUpdates::ParticlePacket ember;ember.type=ParticleGlow;ember.position=vents[0]+Pos(0,0,Fixed(.2f));
            ember.count=2;ember.size=.13f;ember.spread=.25f;ember.color={.96f,.46f,.16f,.75f};ember.acceleration={0,0,2.6f};
            out.particles.push_back(ember);
        }
        if(d2<100.f*100.f && now-lastRumble>=nextRumble) {
            lastRumble=now;nextRumble=46000u+wollay::landHash(key,now/1000u,0x72756d62u)%34000u;
            ServerUpdates::SoundPacket rumble;rumble.position=Vec(roost);rumble.sound=SoundSlamGround;rumble.pitch=.3f;rumble.volume=.34f;
            out.sounds.push_back(rumble);
            for(int i=0;i<ventCount;++i) {
                ServerUpdates::ParticlePacket grit;grit.type=ParticleLitCube;grit.position=vents[i]+Pos(0,0,Fixed(.6f));grit.count=4;
                grit.spread=.6f;grit.size=.15f;grit.color={.36f,.33f,.31f,1.f};grit.acceleration={0,0,1.f};out.particles.push_back(grit);
            }
        }
        if(d2<18.f*18.f && keepsakeDay!=w.m_day) {
            Creature *climber=nullptr;
            for(auto id:w.m_fieldTravelers) {
                auto *candidate=w.creatureByID(id);
                if(candidate && seesWalker(w,*candidate,wyrm,18.f) &&
                   std::abs(float(candidate->m_entityData.position[2]-roost[2]))<9.f &&
                   (!climber || candidate->m_id<climber->m_id))climber=candidate;
            }
            if(!climber || !canOffer(now))return;
            const float turn=facing*.0174532925f,fx=-std::sin(turn),fy=std::cos(turn);
            const float reach=wyrm.m_entityData.appearance.size[0]*.6f+1.5f;
            const float offsets[][2]={{fy*reach,-fx*reach},{-fy*reach,fx*reach},{-fx*reach*1.4f,-fy*reach*1.4f}};
            for(const auto &o:offsets) {
                const int gx=x+int(std::lround(o[0])),gy=y+int(std::lround(o[1]));
                const auto *field=w.getField(gx,gy);
                if(!field || !field->m_size)continue;
                const int top=ventTop(*field);
                if(top<0 || std::abs(top-height)>3)continue;
                Item ruby;ruby.category=ItemCategoryMaterial;ruby.id=MaterialItemNugget;ruby.material=ItemMaterialRuby;ruby.level=1;
                Pos at;
                if(!giftGround(w,gx,gy,at) ||
                   !w.interactionLine(climber->sightPosition(),at+Pos(0,0,Fixed(.2f)),24.f))continue;
                const auto gift=leaveKeepsake(w,rangeKey("wyrm",wyrm.m_entityData.questZone[0],wyrm.m_entityData.questZone[1]),4,ruby,at,*climber,out);
                if(gift!=Offering::Retry)keepsakeDay=w.m_day;
                if(gift!=Offering::Given)return;
                ServerUpdates::ParticlePacket warm;warm.type=ParticleGlow;warm.position=at+Pos(0,0,Fixed(.2f));warm.count=3;
                warm.size=.12f;warm.spread=.3f;warm.color={.95f,.42f,.18f,.7f};warm.acceleration={0,0,.9f};out.particles.push_back(warm);
                break;
            }
        }
    }

    void leaveTrail(Creature &fox,World &world,ServerUpdates &updates) {
        const auto &e=fox.m_entityData;
        const unsigned now=static_cast<unsigned>(world.getClock());
        const Vec step=hasFootprint?Vec(e.position-lastFootprint):Vec(0,0,0);
        if(!hasFootprint || step[0]*step[0]+step[1]*step[1]>2.56f) {
            const float yaw=hasFootprint?std::atan2(-step[0],step[1])*57.2957795f:e.rotation[2];
            const float angle=yaw*.0174532925f,side=(steps++%2?.18f:-.18f);
            const Fixed x=e.position[0]+Fixed(std::cos(angle)*side);
            const Fixed y=e.position[1]+Fixed(std::sin(angle)*side);
            const int sole=int(e.position[2]-Fixed(e.appearance.size[2]*.5f)+Fixed(.4f));
            for(int h=sole+1;h>=sole-3;--h) {
                if(!world.getBlock(int(x),int(y),h,nullptr).isSolid())continue;
                if(world.getBlock(int(x),int(y),h+1,nullptr).blockType()==BlockAir) {
                    prints[nextPaw]={{x,y,Fixed(h+1)+.04f},yaw,now};
                    nextPaw=(nextPaw+1)%12;
                    pawCount=(std::min)(12,pawCount+1);
                }
                break;
            }
            lastFootprint=e.position;hasFootprint=true;
        }
        bool withinEarshot=false;
        for(const auto id:world.m_fieldTravelers) {
            const auto *walker=world.creatureByID(id);
            if(walker && walker->m_entityData.hostilityType==HostilityPlayer && walker->m_entityData.hp>0 &&
               Vec(walker->m_entityData.position-e.position).squaredLength()<38.f*38.f) {withinEarshot=true;break;}
        }
        if(withinEarshot && !hasListener && (!lastCall || now-lastCall>24000)) {
            ServerUpdates::SoundPacket call;call.sound=CindertrailCall;call.position=Vec(e.position);
            call.volume=.43f;call.pitch=.97f+.02f*(steps%4);updates.sounds.push_back(call);lastCall=now;
        }
        hasListener=withinEarshot;
        if(!withinEarshot || now-lastGlow<4500)return;
        lastGlow=now;
        // Repeat the recent trail for an arriving walker. Old impressions fade
        // from the bank, and the freshest pair points along the actual pursuit.
        for(int i=0;i<pawCount;++i) {
            const Paw &paw=prints[(nextPaw+11-i)%12];
            const unsigned age=now-paw.clock;
            if(age>54000)continue;
            const float fresh=1.f-float(age)/54000.f;
            ServerUpdates::ParticlePacket mark;mark.position=paw.point;mark.type=FoxPaw;
            mark.count=1;mark.size=.22f;mark.spread=0;mark.acceleration={paw.yaw,0,0};
            mark.color={.26f+.14f*fresh,.54f+.33f*fresh,.56f+.23f*fresh,.46f+.43f*fresh};
            updates.particles.push_back(mark);
        }
    }
};
void add(World &w,Zone &z,Species kind,int x,int y,int h) {
    int zx=z.m_position[0],zy=z.m_position[1];
    auto r=route(kind,track(w,zx,zy,kind),w.m_day,w.m_time);
    auto *s=new Spawn;
    s->level=8+int(kind)*2; s->race=races[kind]; s->hostilityType=HostilityFriendlyNpc;
    s->position={Fixed(x)+r.x,Fixed(y)+r.y,Fixed(h)+r.z};
    if(kind==Serpent) s->position[2]-=Fixed(sounding::BodyHeight*.5f);
    if(kind==Whale) s->position=whalePosition(w,zx,zy,r.yaw);
    s->spawnRadius=220; s->questZone={zx,zy,Tag|int(kind)}; s->rotation=r.yaw;
    s->setName(names[kind]);
    s->m_behavior=new Wander(kind,x,y,h);
    z.m_spawns.push_back(s);
}
}

bool presentWalker(World &world,Spawn &spawn) {
    const int tag=spawn.questZone[2];
    if(tag==(Tag|Whale)) {
        auto pass=whalePassage(whaleTrack(world.m_generationSeed,spawn.questZone[0],spawn.questZone[1]),world.m_day,world.m_time);
        if(spawn.spawnRadius<=0 || !pass.present())return false;
        if(auto *routeState=dynamic_cast<Wander*>(spawn.m_behavior))
            return routeState->air(world,spawn.questZone[0],spawn.questZone[1],spawn.position,spawn.rotation);
        spawn.position=whalePosition(world,spawn.questZone[0],spawn.questZone[1],spawn.rotation);
        return true;
    }
    if(tag==(Tag|Dragon)) {
        if(spawn.spawnRadius<=0)return false;
        auto *wander=dynamic_cast<Wander*>(spawn.m_behavior);
        if(wander)wander->wyrmBed(world,spawn.questZone[0],spawn.questZone[1],spawn.position,spawn.rotation);
        return true;
    }
    if(tag!=(Tag|Castle) && tag!=(Tag|Fox))return true;
    if(!spawn.m_behavior || spawn.spawnRadius<=0)return false;
    auto *routeState=dynamic_cast<Wander*>(spawn.m_behavior);
    if(!routeState)return true; // A mod may supply its own behavior for this slot.
    return routeState->bed(world,spawn.questZone[0],spawn.questZone[1],spawn.appearance.size,spawn.position,spawn.rotation);
}

bool roostLookout(const Zone &zone,int x,int y,int foot,int &ax,int &ay,int &az)
{
    // Find a shelf at eye level with a clear sightline across the resting body.
    constexpr int directions[][2]={{0,1},{1,0},{-1,0},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};
    for(int radius:{18,14,11})for(const auto &d:directions) {
        int tx=x+d[0]*radius,ty=y+d[1]*radius,height=openMountainColumn(zone,tx,ty);
        if(height<0 || std::abs(height-foot)>4)continue;
        bool clear=true;
        for(int k=1;k<radius && clear;++k)for(int side=-1;side<=1 && clear;++side) {
            int bx=x+d[0]*k-d[1]*side,by=y+d[1]*k+d[0]*side;
            if(bx/256!=zone.m_position[0] || by/256!=zone.m_position[1]){clear=false;break;}
            const auto &col=zone.m_fields[(by&255)*256+(bx&255)];
            int ray=foot+2+(height-foot)*k/radius;
            for(int z=ray;z<=ray+2;++z)if(z<col.m_baseZ || (z-col.m_baseZ<col.m_size && col.m_blocks[z-col.m_baseZ].isSolid())){clear=false;break;}
        }
        if(clear){ax=tx;ay=ty;az=height;return true;}
    }
    return false;
}
Sighting innReport(const World &w,const Creature &keeper) {
    Sighting report;
    const int x=int(keeper.m_entityData.position[0]), y=int(keeper.m_entityData.position[1]);
    int best=720*720;
    // The inn hears local news. The speaker only reports a creature that exists
    // or a sky route that actually belongs to this world.
    for (const auto &entry:w.m_creatures) {
        const auto *c=entry.second;
        if (!c || c->m_entityData.hp<=0) continue;
        const auto &e=c->m_entityData;
        int species=kind(*c);
        if (species<0 || species==Whale) continue;
        int dx=int(e.position[0])-x,dy=int(e.position[1])-y;
        if (std::abs(dx)>720 || std::abs(dy)>720) continue;
        int distance=dx*dx+dy*dy;
        if (distance<best) {best=distance;report={species,e.questZone[0],e.questZone[1],dx,dy};}
    }
    if (report.species>=0) return report;
    // Before awakening there is no actor: the hill is part of the terrain.
    // A settled forester can know a nearby hill even when it has never walked.
    for (int zx=x/256-2;zx<=x/256+2;++zx) for (int zy=y/256-2;zy<=y/256+2;++zy) {
        auto *z=const_cast<World &>(w).zone(zx,zy);
        if (!z || z->m_sleepingHill.heart<0 || (z->m_objects[z->m_sleepingHill.heart].unused38&7)!=hill::Sleeping) continue;
        int dx=z->m_sleepingHill.x-x,dy=z->m_sleepingHill.y-y,distance=dx*dx+dy*dy;
        if (distance<best) {best=distance;report={Titan,zx,zy,dx,dy};}
    }
    if (report.species>=0) return report;
    // Older news is seeded in the land itself rather than in whatever the
    // listener happens to have in view. A drover or boatman knows a home range
    // that is inhabited within three zones of the inn, awake or not.
    best=900*900;
    for (int zx=x/256-3;zx<=x/256+3;++zx) for (int zy=y/256-3;zy<=y/256+3;++zy) {
        if (zx<0 || zy<0) continue;
        auto *z=const_cast<World &>(w).zone(zx,zy);
        if (!z) continue;
        for (const auto *spawn:z->m_spawns) {
            if (!spawn || spawn->spawnRadius<=0) continue;
            const int tag=spawn->questZone[2];
            if ((tag&~255)!=Tag || (tag&255)>=Count || (tag&255)==Whale) continue;
            const int dx=zx*256+128-x,dy=zy*256+128-y,distance=dx*dx+dy*dy;
            if (distance<best) {best=distance;report={tag&255,zx,zy,dx,dy};}
        }
    }
    if (report.species>=0) return report;
    // A whale's home range is written in the seed alone. The inn only speaks of
    // one that actually crossed within the last cycle, so a new world's first
    // days and an empty sky stay without the story.
    best=1300*1300;
    for (int mx=x/1024-1;mx<=x/1024+1;++mx) for (int my=y/1024-1;my<=y/1024+1;++my) {
        if (mx<0 || my<0) continue;
        const unsigned choice=wollay::landHash(w.m_generationSeed^0x7768u,mx,my);
        const int zx=4*mx+int(choice&3),zy=4*my+int((choice>>2)&3);
        if (!whaleZone(w.m_generationSeed,zx,zy)) continue;
        const unsigned key=whaleTrack(w.m_generationSeed,zx,zy);
        bool crossed=false;
        for (int back=0;back<=WhaleCycleDays && !crossed;++back) {
            const auto pass=whalePassage(key,w.m_day-back,back?24*3600000-1:w.m_time);
            crossed=back?pass.progress>=1.f:pass.progress>=.2f;
        }
        if (!crossed) continue;
        const int dx=zx*256+128-x,dy=zy*256+128-y,distance=dx*dx+dy*dy;
        if (distance<best) {best=distance;report={Whale,zx,zy,dx,dy};}
    }
    return report;
}
std::wstring rumor(const Sighting &s) {
    if (s.species<0 || s.species>=Count) return {};
    const wchar_t *directions[]={L"south",L"southeast",L"east",L"northeast",L"north",L"northwest",L"west",L"southwest"};
    const wchar_t *line[]={L"A pale shape passed behind the far ridge. I only saw its tail.",
        L"A drover saw little turrets moving on the back of a walking turtle.",L"A night watch saw a spirit fox. Its trail glows after dusk.",
        L"A climber heard the black dragon breathing in the mountain. It stirs after dark.",
        L"A forester heard a hill breathe. The warm keystone on its mossy back sat loose.",
        L"A boatman saw a serpent break the surface far from the shore."};
    std::wstring text=line[s.species];
    return text+L" Look "+directions[bearing(s.dx,-s.dy)]+L" of this inn.";
}
int kind(const Creature &c) {
    const auto id=c.m_entityData.questZone[2];
    if (id==hill::BossTag) return Titan;
    return (id&~255)==Tag && (id&255)<Count ? id&255 : -1;
}
bool passesTheCastle(const Creature &a,const Creature &b) {
    // Wild herds graze and fight around the great shell. Keep player and
    // companion hostility independent from these natural herd encounters.
    auto herd=[](const Creature &c){return c.m_entityData.hostilityType==HostilityEnemy && !c.m_entityData.ownerId;};
    return (kind(a)==Castle && herd(b)) || (kind(b)==Castle && herd(a));
}
Pos whalePosition(World &w,int zx,int zy,float &yaw) {
    const int x=zx*256+128,y=zy*256+128;
    const auto r=route(Whale,track(w,zx,zy,Whale),w.m_day,w.m_time);
    yaw=r.yaw;
    const Fixed cx=Fixed(x)+r.x,cy=Fixed(y)+r.y;
    float center=(std::max)(5.f,w.terrainHeight(int(cx),int(cy),nullptr)+9.f)+r.z;
    const float planned=center,turn=r.yaw*.0174532925f;
    // The old geographic estimate supplies the horizon when no field is
    // streamed. At a low pass, the actual keel and fins clear canopy and bluffs.
    // Sample the end of the tail and far wingtip as well as the centerline.
    for(int along:{-19,-10,0,10,17})for(int side:{-9,0,9}) {
        const int sx=int(cx+Fixed(side*std::cos(turn)-along*std::sin(turn)));
        const int sy=int(cy+Fixed(side*std::sin(turn)+along*std::cos(turn)));
        const auto *field=w.getField(sx,sy);
        if(!field || !field->m_size)continue;
        const int low=(std::max)(field->m_baseZ,int(std::floor(planned-5.f)));
        const int high=(std::min)(field->m_baseZ+field->m_size-1,int(std::ceil(planned+5.f)));
        for(int h=low;h<=high;++h) {
            if(!field->m_blocks[h-field->m_baseZ].isSolid())continue;
            // A tower high above an open flight channel needs no detour.
            int gap=0;
            const int ceiling=field->m_baseZ+field->m_size;
            const int end=(std::min)(ceiling,h+72);
            for(;h<end && gap<11;++h) {
                if(field->m_blocks[h-field->m_baseZ].isSolid()) {gap=0;center=(std::max)(center,h+6.f);}
                else ++gap;
            }
            if(gap<11 && h<ceiling)center=(std::max)(center,float(ceiling+5));
            break;
        }
    }
    return {cx,cy,Fixed(center)};
}
// The wake trails behind and below the body: strongest close under the tail, widening and
// fading over eighty blocks. A glider riding it climbs gently and can keep pace for minutes.
float wakeLift(const Pos &whale,float yaw,const Pos &at) {
    const Vec rel(at-whale);
    const float turn=yaw*.0174532925f,fx=-std::sin(turn),fy=std::cos(turn);
    const float along=rel[0]*fx+rel[1]*fy,side=std::abs(rel[0]*fy-rel[1]*fx);
    if(along>14.f || along<-82.f || rel[2]<-36.f || rel[2]>6.f)return 0.f;
    const float behind=(std::max)(0.f,-along),width=10.f+.13f*behind;
    if(side>=width)return 0.f;
    auto smooth=[](float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);};
    const float core=1.f-side/width;
    const float reach=smooth((82.f-behind)/30.f)*smooth((14.f-along)/6.f);
    const float depth=smooth((rel[2]+36.f)/10.f)*smooth((6.f-rel[2])/4.f);
    return 15.f*core*reach*depth;
}
float openWakeLift(World &w,const Pos &whale,float yaw,const Pos &at) {
    const float lift=wakeLift(whale,yaw,at);
    if(lift<=0.f)return 0.f;
    const Vec delta(at-whale);
    // The tail's stream starts alongside the body, then follows the rider through open air.
    const float turn=yaw*.0174532925f;
    const float aft=std::clamp(delta[0]*std::sin(turn)-delta[1]*std::cos(turn),0.f,12.f);
    const Pos tail=whale+Pos(Fixed(aft*std::sin(turn)),Fixed(-aft*std::cos(turn)),Fixed(0));
    const Vec span(at-tail);
    const int steps=(std::max)(1,int(std::ceil(span.length()*1.5f)));
    for(int i=0;i<=steps;++i) {
        const Pos p=tail+Pos(span*(float(i)/steps));
        const int x=int(p[0]),y=int(p[1]);
        auto *zone=w.zone(x/256,y/256);
        if(!zone || w.getBlock(x,y,int(p[2]),zone).blockType()!=BlockAir)return 0.f;
    }
    return w.interactionLine(tail,at,100.f)?lift:0.f;
}
void restoreMoonwake(World &w,Creature &p,ServerUpdates &out) {
    if(w.m_client || p.m_legacySeal==traveler::Seal{})return;
    // 2.2.222 (polish): restored once per character and world, like the mineral book and spirit folio
    // (it re-read two rows and re-sent the pages every 30 s, and each page fired the client's Lua
    // field-record event again). A page written later is sent when it is written.
    unsigned realm=traveler::stamp(p.m_legacySeal.data())^unsigned(w.getSeed());
    for(char c:w.getName())realm=(realm^static_cast<unsigned char>(c))*16777619u;
    if(!realm)realm=1;
    if(p.m_moonwakeRealm==realm)return;
    FlightPage flight,rest;
    if(!loadFlight(w,traveler::key("nova/moonwake/first-flight/v1/",p.m_legacySeal.data()),flight))return;
    p.m_moonwakeRealm=realm;
    if(flight.day<0)return;
    sendFlightPage(w,p,flight,MoonwakePage,out);
    if(loadFlight(w,traveler::key("nova/moonwake/whale-rest/v1/",p.m_legacySeal.data()),rest) && rest.day>=0) {
        sendFlightPage(w,p,rest,WhaleRestPage,out);out.scarPassages.back().depth=flight.day;
    }
}
bool readWhaleRest(World &w,Zone &zone,Creature &p,const Interaction &i,ServerUpdates &out) {
    const int slot=i.position[2];
    if(w.m_client || w.m_day<0 || p.m_entityData.hp<=0 || p.m_awaitingField ||
       p.m_entityData.hostilityType!=HostilityPlayer || p.m_legacySeal==traveler::Seal{} ||
       std::memcmp(i.homeOwner,p.m_legacySeal.data(),16) || i.pickupKey!=unsigned(w.getSeed()) ||
       i.position[0]!=zone.m_position[0] || i.position[1]!=zone.m_position[1] || slot<0 || size_t(slot)>=zone.m_objects.size())return false;
    const auto &stone=zone.m_objects[slot];
    Pos vent;
    if(stone.type!=StaticObjectStoneTable || stone.unused38!=(heights::ReachMark|heights::BoneWords) ||
       !w.canTouch(p.sightPosition(),stone,5.f) || !heights::skullVent(w,zone,vent) ||
       int(stone.position[0])!=int(vent[0]) || int(stone.position[1])!=int(vent[1])-7 ||
       int(stone.position[2])!=int(vent[2])-4)return false;
    const auto first=traveler::key("nova/moonwake/first-flight/v1/",p.m_legacySeal.data());
    const auto second=traveler::key("nova/moonwake/whale-rest/v1/",p.m_legacySeal.data());
    FlightPage flight,memory;
    if(!w.m_database.writeAtomically([&]{
        if(!loadFlight(w,first,flight) || flight.day<0 || !loadFlight(w,second,memory))return false;
        if(memory.day>=0)return true;
        memory={w.m_day,int(stone.position[0]),int(stone.position[1]),int(stone.position[2]),flight.bearing};
        return memory.valid() && w.m_database.write(second,reinterpret_cast<const char*>(&memory),sizeof(memory));
    }))return false;
    sendFlightPage(w,p,flight,MoonwakePage,out);sendFlightPage(w,p,memory,WhaleRestPage,out);
    out.scarPassages.back().depth=flight.day;return true;
}
float whaleWake(World &w,const Creature &glider) {
    const auto &q=glider.m_entityData.position;
    const int regionX=int(q[0])/1024,regionY=int(q[1])/1024;
    float lift=0.f;
    for(int mx=regionX-1;mx<=regionX+1;++mx)for(int my=regionY-1;my<=regionY+1;++my) {
        if(mx<0 || my<0 || mx>=ZonesPerWorld/4 || my>=ZonesPerWorld/4)continue;
        const unsigned choice=wollay::landHash(w.m_generationSeed^0x7768u,mx,my);
        const int zx=4*mx+int(choice&3),zy=4*my+int((choice>>2)&3);
        if(!whaleZone(w.m_generationSeed,zx,zy))continue;
        const auto key=whaleTrack(w.m_generationSeed,zx,zy);
        if(!whalePassage(key,w.m_day,w.m_time).present())continue;
        const auto routeNow=route(Whale,key,w.m_day,w.m_time);
        const float dx=float(Fixed(zx*256+128)+routeNow.x-q[0]),dy=float(Fixed(zy*256+128)+routeNow.y-q[1]);
        if(dx*dx+dy*dy>90.f*90.f)continue;
        float yaw=0;
        const auto at=whalePosition(w,zx,zy,yaw);
        lift=(std::max)(lift,openWakeLift(w,at,yaw,q));
    }
    return lift;
}
void populate(World &w,Zone &z) {
    const int zx=z.m_position[0],zy=z.m_position[1],x=zx*256+128,y=zy*256+128;
    if(whaleZone(w.m_generationSeed,zx,zy)) add(w,z,Whale,x,y,0);
    if(z.cell.kind!=Region::Cell::StructureNone) return;
    const unsigned key=track(w,zx,zy,Castle);
    auto &field=z.m_fields[128+128*256]; const int h=field.m_groundZ+9;
    // Only some of the historical home ranges are inhabited. A vacant range
    // keeps its spawn slot at zero radius so later saved ordinals stay put.
    // Serpent: 1 in 3 of the 1-in-61 open-sea ranges. Crownback: 1 in 4 of the
    // 1-in-127 ranges. Spirit fox: 1 in 5 of the 1-in-71 humid ranges.
    const unsigned tenancy=wollay::landHash(unsigned(w.m_generationSeed)^0x72617265u,zx,zy);
    auto vacant=[&](unsigned keepOneIn){ if(tenancy%keepOneIn)z.m_spawns.back()->spawnRadius=0; };
    if (key%61==0 && serpentRange(w,z,x,y)) {add(w,z,Serpent,x,y,0);vacant(3);}
    if(h>12 && h<70 && key%127==0) {add(w,z,Castle,x,y,h);vacant(4);}
    if(h>10 && field.humidity>.3f && key%71==2) {add(w,z,Fox,x,y,h);vacant(5);}
    if(h>58 && key%103==3) add(w,z,Dragon,x,y,h);
    const auto cave=wollay::caveSite(w,z);
    if(!w.m_livingGeography && cave.valid && (key%3)==0) add(w,z,Titan,cave.blastX,cave.blastY,cave.blastZ);
}
void settleRoosts(World &w,Zone &z,const std::vector<RoadReach> &roads) {
    const int zx=z.m_position[0],zy=z.m_position[1],cx=zx*256+128,cy=zy*256+128;
    if(track(w,zx,zy,Castle)%103!=3 && wollay::landHash(unsigned(w.m_generationSeed)^0x4d6771u,zx,zy)%12!=0)return;
    for(auto *spawn:z.m_spawns) {
        if(!spawn || spawn->race!=RaceDragon || spawn->spawnRadius<=0)continue;
        const int tag=spawn->questZone[2];
        const bool wyrm=tag==(Tag|Dragon);
        if(!wyrm && tag!=HighlandRoost)continue;
        // Leave the ordinal in place for every subsequent saved resident.
        spawn->spawnRadius=0;
        if(z.cell.kind!=Region::Cell::StructureNone || !dragonTerritory(w.m_generationSeed,zx,zy,wyrm))continue;
        // Legendary tier: only every second surveyed territory is tenanted.
        if(wollay::landHash(unsigned(w.m_generationSeed)^0x6c656764u,zx,zy)%2)continue;
        auto *walker=wyrm?dynamic_cast<Wander*>(spawn->m_behavior):nullptr;
        if(wyrm && !walker)continue;
        const unsigned seed=track(w,zx,zy,Dragon);
        for(int i=0;i<=121;++i) {
            const int n=int((seed%121+unsigned((std::max)(0,i-1))*47)%121);
            const int x=i?cx+(n%11-5)*16:cx,y=i?cy+(n/11-5)*16:cy;
            int foot=0;float heading=0;
            if(!ledgeFacing(z,x,y,foot,heading) || !farFromTraffic(w,z,roads,x,y))continue;
            if(wyrm && !clearWyrmCircuit(z,x,y,foot,heading))continue;
            spawn->position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(foot)};
            spawn->rotation=heading;
            if(walker) {
                walker->roost(x,y,foot,heading);
                walker->wyrmBed(w,zx,zy,spawn->position,spawn->rotation);
            }
            spawn->spawnRadius=wyrm?164.f:96.f;
            break;
        }
    }
}
void dress(Spawn &spawn) {
    const int tag=spawn.questZone[2];
    if(tag==hill::BossTag) {hill::dress(spawn);return;}
    if((tag&~255)!=Tag || (tag&255)>=Count) return;
    const int k=tag&255;
    auto &a=spawn.appearance;
    const float scales[]={2.3f,4.4f,1.2f,2.8f,3.5f,2.1f};
    const float size=scales[k];
    // Animation measures every bone against appearance.size[0]/11.2.
    // Multiplying the local joints a second time bloats the mesh around stationary
    // sockets; a sleeper 14 blocks away then fills the entire player's view.
    a.size*=size;
    if(k==Serpent) a.size={4.9f,7.f,sounding::BodyHeight};
    if(k==Dragon) {
        a.chestModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzz-basalt-trunk.cub",SpriteDragonBody);
        a.headModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzz-basalt-skull.cub",SpriteDragonHead);
        a.tailModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzz-basalt-tail.cub",SpriteDragonTail);
        a.feetModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzz-basalt-paw.cub",SpriteDragonFoot);
        a.handsModel=a.feetModel;
        // The tail matrix pivots at the last voxel row, while the torso
        // pivots at its middle. Seat the root inside the 25-row basalt torso,
        // including the turned sleeping pose and the walking chest swing.
        a.tailPosition={0,-8.5f,-.75f};
        a.tailScale=.9f;
        // The Alpha dragon head pivots a fifth of the way along the snout.
        // Its narrower basalt neck overlaps the raised collar at this joint.
        a.headPosition={0,10.5f,.5f};
        a.headScale=.61f;
    }
    if(k==Fox) {
        a.headModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-cindertrail-mask.cub",SpriteWolfHead);
        a.chestModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-cindertrail-coat.cub",SpriteWolfBody);
        a.feetModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-cindertrail-stocking.cub",SpriteWolfFoot);
        a.handsModel=a.feetModel;
        a.tailModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-cindertrail-brush.cub",SpriteWolfTail);
        a.size={1.18f,1.6f,2.f};
        a.headPosition={0,7.4f,-.2f};a.chestPosition={0,0,-2.1f};
        a.handsPosition={2.4f,4.1f,-5.2f};a.feetPosition={2.4f,-3.8f,-5.2f};
        a.tailPosition={0,-5.4f,-1.f};
        a.headScale=.80f;a.chestScale=.94f;a.tailScale=.89f;
        a.feetScale=a.handsScale=.78f;
    }
    if(k==Whale) {
        a.size={11.f,33.f,7.f};
        a.appearanceFlags &= ~(1<<AppearanceFlagFish); a.appearanceFlags|=1<<AppearanceFlagFlying;
    }
}
} }

