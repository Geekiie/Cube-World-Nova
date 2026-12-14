#include "cube/WollayFishing.h"
#include "cube/TackleMenu.h"
#include "LinePressure.h"
#include "cube/BoatMooring.h"
#include "cube/SkillTreeFx.h" // 2.2.18: Angler, Patient Line
#include "cube/BankAndHearth.h"
#include "cube/AnglersBook.h"
#include "cube/ReachableDrops.h"
#include "cube/TownWorkTiming.h"
#include "cube/FieldMaterialSound.h"
#include "cube/SchoolWater.h"
#include "cube/SpriteIds.h"
#include "cube/WollayEcology.h"
#include "cube/FishingIce.h"
#include "cube/ShoalPredation.h"
#include "cube/WollayCaves.h"
#include "cube/WollayHeights.h"
#include "cube/WollayWard.h"
#include "cube/WollaySky.h"
#include "cube/WollayOmens.h"
#include "cube/WollayFishSites.h"
#include "cube/WollaySwim.h"
#include "cube/WollayPond.h"
#include "cube/ShoreBanks.h"
#include "cube/WollayFishingSurvey.h"
#include "cube/WollayMarket.h"
#include "cube/WorldBlocks.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/SoundIds.h"
#include "cube/Spawn.h"
#include "cube/Behavior.h"
#include "cube/CombatBehavior.h"
#include "cube/RandomWalkBehavior.h"
#include "cube/SequentialBehavior.h"
#include "cube/ServerUpdates.h"
#include "cube/Serializer.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "MoonGoods.h"
namespace cube { namespace angling {
namespace {
using Pos=plasma::Vector<3,Fixed>;
using Vec=plasma::Vector<3,float>;
using Color=plasma::Vector<3,unsigned char>;
const char *names[]={"Storm Fish","Lantern Koi","Abyss Fish","Sky Fish","Tide Leviathan","Silver Perch","Deepwater Char"};
const int races[]={RaceSapphireFish,RaceLanternFish,RaceMawFish,RaceLemonFish,RaceShark,RaceLemonFish,RaceMawFish};
bool netGear(const Creature &p) {
    const auto &e=p.m_entityData;
    return e.equipment.special.category==ItemCategorySpecial && e.equipment.special.id==SpecialItemHangGlider &&
           e.hp>0 && e.stunTime<=0 && !(e.flags&(1<<CreatureFlagInWater));
}
bool netFlight(const Creature &p) {
    const auto &e=p.m_entityData;
    return netGear(p) && e.binaryToggles.gliding && !(e.flags&(1<<CreatureFlagOnGround));
}
bool heldInNet(const Creature &owner,long long fish) {
    const auto &l=owner.m_line;
    return l.active && l.net && netGear(owner) && (l.biting==fish || l.hooked==fish);
}
bool tendingLine(const Creature &owner,long long fish) {
    const auto &line=owner.m_line;
    return owner.m_entityData.hp>0 && line.active && (line.hooked==fish || line.biting==fish);
}
int species(const Creature &c) {
    const int tag=c.m_entityData.questZone[2];
    return schoolKind(tag);
}
bool water(World &w, const Pos &p) { return w.getBlock(p[0],p[1],p[2],nullptr).blockType()==BlockWater; }
float distance(const Pos &a,const Pos &b) { return std::sqrt(Vec(a-b).squaredLength()); }

Pos wildFishCentre(const Pos &bed,const Vec &size) {
    // Original ambient spawns stand on the bed. World::update lifts their
    // centre by the final collision height, including elite scaling.
    return bed+Pos(0,0,size[2]*.5f+.1f);
}
bool wildFishHabitat(World &w,const Pos &centre,const Vec &size) {
    auto wet=[&](int x,int y,int z){return w.getBlock(x,y,z,nullptr).blockType()==BlockWater;};
    const auto at=toBlock(centre);
    if(!wet(at[0],at[1],at[2])) return false;
    const Pos half(size*.5f);
    const auto lo=toBlock(centre-half),hi=toBlock(centre+half);
    // The native swimmer collides with every non-water voxel in this box.
    for(int x=lo[0];x<=hi[0];++x) for(int y=lo[1];y<=hi[1];++y)
        for(int z=lo[2];z<=hi[2];++z) if(!wet(x,y,z)) return false;
    return reachesShoalWater(at[0],at[1],at[2],wet);
}

bool schoolHabitat(World &w,const Pos &p,int kind,float yaw,Zone *zone=nullptr,bool inNet=false) {
    const auto at=toBlock(p);
    if(!zone) zone=w.zone(at[0]/256,at[1]/256);
    if(!zone) return false;
    auto cell=[&](int x,int y,int z) {
        Zone *hint=x/256==zone->m_position[0] && y/256==zone->m_position[1]?zone:nullptr;
        const int block=w.getBlock(x,y,z,hint).blockType();
        return block==BlockWater?WetCell:block==BlockAir?DryCell:ClosedCell;
    };
    if(!insideMedium(p,kind,yaw,cell)) return false;
    if(kind==Sky) {
        if(inNet) return true; // A closed, attended mesh can carry its fish away from the free school.
        if(!zone->m_skyFloor) return false;
        const auto &shelf=heights::islands[3];
        const int ox=zone->m_position[0]*256+shelf.u-10;
        const int oy=zone->m_position[1]*256+shelf.v+5;
        const int oz=zone->m_skyFloor+shelf.h+6;
        // The three physical spawn centres are consecutive cells along X.
        // A fish can glide up to its ordinary 22-block home leash.
        const Pos home(Fixed((std::clamp)(at[0],ox,ox+2))+.5f,Fixed(oy)+.5f,Fixed(oz)+.25f);
        return distance(p,home)<=22.01f;
    }
    return reachesShoalWater(at[0],at[1],at[2],[&](int x,int y,int z){return cell(x,y,z)==WetCell;});
}

bool schoolVisible(World &w,int kind,const Pos &home) {
    if(kind!=Storm && kind!=Leviathan)return true;
    const auto weather=sky::at(w.m_generationSeed,w.m_day,w.m_time);
    const bool storm=stormAt(weather,w.m_generationSeed,int(home[0]),int(home[1]));
    if (kind==Storm) return storm;
    if (kind==Leviathan) {
        const int moonDay=weather.minute<5*60 ? w.m_day-1 : w.m_day;
        const bool highTide=sky::phaseDay(w.m_generationSeed,moonDay)==4 &&
            (weather.minute>=19*60 || weather.minute<5*60);
        return highTide || storm;
    }
    return true;
}

bool ordinarySwimmer(int flags,int tag) {
    const int authored=(1<<AppearanceFlagMissionLevel)|(1<<AppearanceFlagMissionResident);
    return (flags&(1<<AppearanceFlagFish)) && !(flags&authored) && (tag==0 || tag==-1);
}

bool surfaceRipple(World &w,Pos &p) {
    const auto b=toBlock(p);
    if (!water(w,p)) return false;
    for (int z=b[2]+1;z<=b[2]+14;++z) {
        const auto &cell=w.getBlock(b[0],b[1],z,nullptr);
        if (cell.blockType()==BlockWater) continue;
        if (cell.blockType()!=BlockAir) return false;
        p[2]=Fixed(z)+.03f;
        return true;
    }
    return false;
}
void sound(ServerUpdates &out,const Pos &p,int id,float volume) {
    ServerUpdates::SoundPacket s; s.position=Vec(p); s.sound=id; s.volume=volume; out.sounds.push_back(s);
}
void trace(ServerUpdates &out,const Pos &from,const Pos &to,float size,const plasma::Vector<4,float> &color,float sag) {
    ServerUpdates::ParticlePacket p;
    p.type=ParticleFishingLine; p.count=1; p.position=from; p.acceleration=Vec(to-from);
    p.size=size; p.spread=sag; p.color=color; out.particles.push_back(p);
}
void ripple(World &w,ServerUpdates &out,const Pos &source,float size,bool splash,float reach=2.4f) {
    Pos surface=source;
    if(!surfaceRipple(w,surface) || float(surface[2]-source[2])>reach)return;
    ServerUpdates::ParticlePacket crest;
    crest.position=surface;crest.acceleration={0,0,0};crest.size=size;crest.spread=0;crest.count=1;
    crest.type=ParticleFishingRipple;crest.color={.52f,.8f,.89f,1.f};out.particles.push_back(crest);
    if(splash) {
        auto drop=crest;
        drop.acceleration={0,0,1.65f};drop.size=.075f;drop.spread=1.2f;drop.count=4;
        drop.type=ParticleLitCube;out.particles.push_back(drop);
    }
}
bool passable(World &w,Creature &fish,const Vec &travel,float &yaw) {
    auto &e=fish.m_entityData;
    Pos next=e.position+Pos(travel);
    const bool flying=species(fish)==Sky;
    if (flying && !fish.m_fishingOwner && distance(next,e.origin)>22.f) return false;
    // A mostly vertical or tiny step keeps the heading. Turning the body to the noise of a
    // dive or a 0.003-block nudge made free fish flick round between server steps.
    const float flat=travel[0]*travel[0]+travel[1]*travel[1];
    yaw=flat>.0004f && flat>.1f*travel.squaredLength() ?
        std::atan2(-travel[0],travel[1])*57.2957795f:e.rotation[2];
    const int kind=species(fish);
    if (!flying && kind>=0 && !fish.m_fishingOwner && travel[2]>0) {
        // A free swimmer rises no higher than its back at the waterline. insideMedium lets
        // the upper hull leave the water, so rises and riffles used to bob the fish half out.
        const Pos back=next+Pos(Vec(0,0,fishBodies[kind].height*.42f));
        if (w.getBlock(back[0],back[1],back[2],nullptr).blockType()!=BlockWater) return false;
    }
    auto medium=[&](int x,int y,int z) {
        const int block=w.getBlock(x,y,z,nullptr).blockType();
        return block==BlockWater?WetCell:block==BlockAir?DryCell:ClosedCell;
    };
    return swimCourse(e.position,travel,species(fish),yaw,medium);
}
bool swim(World &w,Creature &fish,const Vec &travel) {
    float yaw;
    if(!passable(w,fish,travel,yaw)) return false;
    fish.m_entityData.position+=Pos(travel);
    fish.m_entityData.rotation[2]=yaw;
    return true;
}
void steer(World &w,Creature &fish,Vec goal,float stride,int elapsed) {
    if(goal.squaredLength()<.0001f || stride<=0) return;
    goal.normalize();
    if(fish.m_shoalTurnMs>0) {
        fish.m_shoalTurnMs=(std::max)(0,fish.m_shoalTurnMs-elapsed);
        if(swim(w,fish,fish.m_shoalCourse*stride))return;
        fish.m_shoalTurnMs=0;
    }
    if(swim(w,fish,goal*stride))return;
    if(goal[2]>0) {
        // Held at the waterline: carry on level toward the goal rather than veer aside.
        Vec level(goal[0],goal[1],0);
        if(level.squaredLength()>.01f) {
            level.normalize();
            if(swim(w,fish,level*stride))return;
        }
    }
    float yaw;
    const auto canTravel=[&](const Vec &direction){return passable(w,fish,direction*(std::max)(.8f,stride),yaw);};
    const auto course=escapeCourse(goal,(fish.m_id&1)!=0,species(fish)==Sky,canTravel);
    if(course.squaredLength()>0 && swim(w,fish,course*stride)) {
        fish.m_shoalTurnMs=700;
        fish.m_shoalCourse=course;
    }
}
bool reedyWater(World &w,const Pos &surface) {
    const auto p=toBlock(surface);
    static const int shore[][2]={{-4,0},{4,0},{0,-4},{0,4},{-3,-3},{3,3}};
    for(const auto &offset:shore) {
        const int x=p[0]+offset[0],y=p[1]+offset[1];
        if(!w.getField(x,y))continue;
        for(int z=p[2]+1;z>=p[2]-1;--z) {
            const auto kind=w.getBlock(x,y,z,nullptr).blockType();
            if(kind==BlockGrass || kind==BlockWet || kind==BlockTree || kind==BlockLeaves)return true;
        }
    }
    // Schools can feed alongside a rooted bank in the neighboring zone too.
    // This path operates only on loaded zones and follows actual living plants.
    for(int zy=(p[1]-5)/BlocksPerZone;zy<=(p[1]+5)/BlocksPerZone;++zy)
        for(int zx=(p[0]-5)/BlocksPerZone;zx<=(p[0]+5)/BlocksPerZone;++zx) {
            if(zx<0 || zy<0 || zx>=ZonesPerWorld || zy>=ZonesPerWorld)continue;
            auto *zone=w.zone(zx,zy);
            if(!zone)continue;
            for(const auto &plant:zone->m_plants)
                if((shore_banks::bankPlant(plant.type) || (plant.flags&(1<<PlantFlagRiverRoot))) &&
                   std::abs(int(plant.position[0])-p[0])<=5 && std::abs(int(plant.position[1])-p[1])<=5 &&
                   std::abs(int(plant.position[2])-p[2])<=3 && shore_banks::rooted(w,*zone,plant))return true;
        }
    return false;
}
void hatchAt(ServerUpdates &out,const Pos &surface,SurfaceFood food,unsigned key) {
    if(food==MinnowRise)return;
    ServerUpdates::ParticlePacket packet;
    packet.type=food==MayflyRise?HatchWing:HatchSeed;
    packet.position=surface+Pos(0,0,.025f);packet.count=1;packet.size=1.f;
    packet.spread=0.f;packet.acceleration={float(key%360u),0.f,0.f};
    packet.color={1.f,1.f,1.f,1.f};out.particles.push_back(packet);
}

class School final : public Behavior {
public:
    Behavior *clone() override { return new School; }

    // Each fish owns a cloned School. A missed hook startles this specimen
    // across every nearby line without changing another member of the shoal.
    bool wary() const { return recoveryMs>0; }
    void miss(Creature &fish,const Pos &lure) {
        const int kind=species(fish);
        if(kind<0 || fish.m_fishingOwner || wary()) return;
        const int restMs[SchoolCount]={7000,9500,12500,5500,14500,8700,10700};
        const float dive[SchoolCount]={-.3f,-.18f,-.14f,.36f,-.38f,-.22f,-.44f};
        recoveryMs=restMs[kind];
        burstMs=kind==Leviathan?1200:900;
        dart=Vec(fish.m_entityData.position-lure);
        dart[2]=0;
        if(dart.squaredLength()<.04f) {
            // A fish on top of the hook darts toward its own side of the school.
            dart=Vec(fish.m_entityData.origin-lure); dart[2]=0;
            if(dart.squaredLength()<.04f) {
                const float bearing=float(fish.m_id&31)*.19635f;
                dart=Vec(std::cos(bearing),std::sin(bearing),0);
            }
        }
        dart.normalize();dart[2]=dive[kind];
        fish.m_shoalLureMs=0;fish.m_shoalTurnMs=0;
    }
    bool Update(Creature *c,World *w,int elapsed,ServerUpdates *out) override {
        if (!out || w->m_client) return true;
        const int kind=species(*c);
        auto &e=c->m_entityData;
        if(kind==Sky) {
            e.appearance.appearanceFlags &= ~(1<<AppearanceFlagFish);
            e.appearance.appearanceFlags |= 1<<AppearanceFlagFlying;
        }
        e.velocity={0,0,0}; e.acceleration={0,0,0};
        timer+=elapsed;
        if(timer<150) return true;
        const int sampleMs=timer;
        const float seconds=(std::min)(.35f,timer*.001f);
        timer=0;
        c->m_shoalLureMs=(std::max)(0,c->m_shoalLureMs-sampleMs);
        recoveryMs=(std::max)(0,recoveryMs-sampleMs);
        if(c->m_fishingOwner) {
            Creature *owner=w->creatureByID(c->m_fishingOwner);
            if(owner && tendingLine(*owner,c->m_id)) return true;
            c->m_fishingOwner=0;
        }
        const unsigned time=unsigned(w->getClock());
        const auto day=sky::at(w->m_generationSeed,w->m_day,w->m_time);
        const auto habit=waterRhythm(kind,day.season);
        const unsigned individual=unsigned(c->m_id);
        const unsigned phase=time+individual*719u;
        const float t=float(phase%31000u)*.000203f;
        const float riffle=std::sin(t*2.f+float(individual&7u));
        const float lift=kind==Sky?habit.depth*std::sin(t):habit.depth+.18f*riffle;
        Pos goal=e.origin+Pos(Vec(std::cos(t)*habit.width,std::sin(t)*habit.length,lift));
        const bool pondPerch=kind==Perch && e.questZone[0]==Shore && (e.questZone[1]&~7)==pond::PerchRun;
        // Patch 723 (the player: "Currently fish don't really travel very far, and they always stick in a group
        // which is weird. Fix that."): the fish of open water (perch, char, storm fish) each range on their
        // own. Every fish has its own slow course, 9 to 22 blocks out from where it was spawned and a couple
        // of minutes round, at its own speed and from its own starting point, so a school is no longer five
        // fish turning one small circle together. The course keeps to water: where it would leave the
        // water the fish takes the nearest heading that does not, or a shorter reach.
        const unsigned own=wollay::landHash(unsigned(w->m_generationSeed)^0x726f616du,int(individual&0xffffu),int(individual>>16));
        const bool ranging=(kind==Perch || kind==Deep || kind==Storm) && !pondPerch;
        // The player: "make sure in really big lakes and the ocean that there are still some fish that stay in
        // schools". A shoal of the open water (openWaterShoals) keeps one course for all its fish, wider than
        // a lone fish's, so the whole school travels the lake or the sea together.
        const bool shoal=ranging && (e.questZone[1]&~0xff)==ShoalRun;
        if(ranging) {
            const unsigned band=shoal?wollay::landHash(unsigned(w->m_generationSeed)^0x73686f6cu^unsigned(kind),
                int(e.origin[0])/256,int(e.origin[1])/256):own;
            const float reach=shoal?24.f+float(band%16u):(kind==Deep?12.f:9.f)+float(own%14u);
            const double clock=double(time)*.001;
            const float ax=float(std::fmod(clock*(.040+double((band>>8)%16u)*.0018)+double((band>>12)%628u)*.01,6.283185307));
            const float ay=float(std::fmod(clock*(.053+double((band>>16)%16u)*.0021)+double((band>>20)%628u)*.01,6.283185307));
            float wx=std::cos(ax)*reach,wy=std::sin(ay)*reach*.85f;
            // Each fish of a shoal keeps its own place in it: the spawn row is spread to a loose cluster.
            if(shoal){wx+=float((own>>4)%5u)-2.f;wy+=float((own>>7)%7u)-3.f;}
            static const float turn[][2]={{1.f,0.f},{.7071f,.7071f},{.7071f,-.7071f},{0.f,1.f},{0.f,-1.f}};
            bool found=false;
            for(const float s:{1.f,.6f,.3f}) {
                for(const auto &r:turn) {
                    const Pos at=e.origin+Pos(Vec((wx*r[0]-wy*r[1])*s,(wx*r[1]+wy*r[0])*s,lift));
                    if(water(*w,at)) {goal=at;found=true;break;}
                }
                if(found)break;
            }
        }
        if(pondPerch) {
            // From the shaded western inlet along the deep side of the gravel
            // bar, then home. All movement still sweeps the fish's real hull.
            float turn=std::cos(t);
            float across=std::sin(t);
            const int originX=(e.questZone[1]&7)-3;
            goal=e.origin+Pos(-2.4f-originX*.48f+turn*4.3f,across*2.3f-(1.f-turn)*.85f,
                              habit.depth+riffle*.22f);
        }
        // A rise happens in one real column. Revisits reconstruct its feeding
        // window from the school and sky, and no quiet baited cast is displaced.
        const int interval=habit.interval*3;
        const unsigned feedingRound=phase/unsigned(interval);
        const int part=int(phase%unsigned(interval));
        if(feedingRound!=lastMeal) {
            lastMeal=feedingRound;food=NoRise;tasted=false;shown=false;
            const unsigned bend=wollay::landHash(w->m_generationSeed,int(individual),int(feedingRound));
            const float a=float(bend%628u)*.01f;
            // Patch 723: a ranging fish rises where it is, not back at the school's first water.
            feedingPlace=(ranging?e.position:e.origin)+Pos(std::cos(a)*1.8f,std::sin(a)*1.8f,0);
            if(pondPerch) {
                // Follow an open patch along one of the wetted margins. An
                // iced-over or obstructed reach cannot advertise a surface rise.
                const int banks[][2]={{-4,-5},{-7,-4},{-6,2},{2,-5}};
                const int spawnOffset=(e.questZone[1]&7)-3;
                for(int i=0;i<4;++i) {
                    const auto &lip=banks[(bend+i)%4];
                    Pos patch=e.origin+Pos(lip[0]-spawnOffset,lip[1],0);
                    if(!surfaceRipple(*w,patch) || !reedyWater(*w,patch))continue;
                    const auto cell=toBlock(patch);
                    if(!ecology::sheltered(*w,cell[0],cell[1],cell[2])){feedingPlace=patch;break;}
                }
            }
            if(kind!=Sky && kind!=Abyss && kind!=Leviathan && surfaceRipple(*w,feedingPlace)) {
                const auto column=toBlock(feedingPlace);
                const bool open=!ecology::sheltered(*w,column[0],column[1],column[2]);
                const float rain=sky::rainfall(day,w->m_generationSeed,column[0],column[1]);
                const bool shore=kind!=Deep && reedyWater(*w,feedingPlace);
                food=surfaceFood(kind,e.questZone[0],day,rain,shore,open);
            }
        }
        const bool rising=food!=NoRise && part<6500 && !c->m_shoalLureMs && !wary();
        if(rising)goal=feedingPlace-Pos(0,0,kind==Deep?.92f:.69f);
        Vec dir(goal-e.position);
        float speed=rising?habit.pace*1.45f:habit.pace,nearest=81.f;
        bool observed=false;
        Creature *schoolmate=nullptr;
        float nearestSchoolmate=36.f;
        bool chased=false;
        // Patch 725 (the player: "Make it so the little fish swim away from you when you get near them underwater.
        // Like naturally though, not just like beline it super far, just like they keep their slight distance
        // and try to avoid touching you. If you splash on the water on them they like go faster to get in that
        // safe distance"): a traveler in the water has a few blocks of room about them that a fish keeps out
        // of, sidling off at little more than its own pace and faster the closer they come; a traveler who
        // drops into the water beside a fish sends it off in a short dart to that distance.
        const float room=kind==Leviathan || kind==Sky?0.f:3.3f+float(individual%5u)*.28f;
        float crowd=room*room;
        Vec crowdFrom(0,0,0);
        bool shy=false;
        if(burstMs>0) {
            const float pace[SchoolCount]={4.1f,3.4f,2.9f,5.6f,3.3f,4.8f,4.4f};
            dir=dart;speed=pace[kind];chased=true;
            burstMs=(std::max)(0,burstMs-sampleMs);
        }
        for(const auto &entry:w->m_creatures) {
            Creature *other=entry.second;
            if(!other || other->m_entityData.hp<=0) continue;
            if(other->m_entityData.hostilityType==HostilityPlayer &&
               Vec(e.position-other->m_entityData.position).squaredLength()<36.f*36.f)observed=true;
            if(room>0.f && other->m_entityData.hostilityType==HostilityPlayer && !c->m_fishingOwner) {
                const auto &swimmer=other->m_entityData;
                const Vec off(e.position-swimmer.position);
                const float gap=off.squaredLength();
                if(gap>.0004f && gap<81.f && water(*w,swimmer.position)) {
                    if(gap<crowd){crowd=gap;crowdFrom=off;shy=true;}
                    // A splash: coming down into the water, the air still over their head.
                    if(swimmer.velocity[2]<-3.5f && !water(*w,swimmer.position+Pos(Vec(0,0,1.6f))) && burstMs<=0 &&
                       gap<room*room*4.f) {
                        dart=off;dart[2]=0;
                        if(dart.squaredLength()<.01f)dart=Vec(1,0,0);
                        dart.normalize();dart[2]=-.22f;
                        burstMs=420+int(individual%4u)*90;
                    }
                }
            }
            if(other!=c && kind!=Leviathan && species(*other)==kind && !other->m_fishingOwner &&
               other->m_entityData.questZone[0]==e.questZone[0]) {
                const float gap=Vec(other->m_entityData.position-e.position).squaredLength();
                if(gap>.0025f && gap<nearestSchoolmate){schoolmate=other;nearestSchoolmate=gap;}
            }
            const bool hunter=naturalPredator(*other,kind) && !other->m_shoalFedMs;
            const bool noise=other->m_entityData.hostilityType==HostilityPlayer &&
                other->m_entityData.velocity.squaredLength()>=36.f;
            if(!hunter && !noise) continue;
            Vec away(e.position-other->m_entityData.position);
            const float separation=away.squaredLength();
            if(separation<.01f || separation>=nearest || (noise && separation>=49.f)) continue;
            nearest=separation;
            // Stay just beneath the cap and dart sideways, fanning around
            // obstacles in opposite directions instead of fleeing into a wall.
            away[2]=(std::clamp)(away[2],-.8f,.35f);
            dir=away;speed=hunter?5.8f:3.6f;chased=true;
        }
        if(schoolmate && !chased && !rising && !c->m_shoalLureMs) {
            const auto &other=schoolmate->m_entityData;
            const Vec across(other.position-e.position);
            bool shared=w->inRange(e.position,other.position,false,6.f);
            for(int i=1;i<4 && shared && kind!=Sky;++i)
                shared=water(*w,e.position+Pos(across*(.25f*float(i))));
            // Patch 723: one ranging fish in four keeps company; the others only give a neighbour room.
            const bool loner=ranging && !shoal && (own&3u)!=0u;
            if(shared && loner) {
                if(nearestSchoolmate<1.8f)dir+=across*-1.7f;
            } else if(shared) {
                const float yaw=other.rotation[2]*.01745329f;
                const float spacing=nearestSchoolmate<1.8f?-1.7f:nearestSchoolmate>7.f?.55f:0.f;
                dir+=across*spacing+Vec(-std::sin(yaw),std::cos(yaw),0)*.82f;
            }
        }
        if(shy && !chased) {
            // Out of the traveler's room: mostly away, a little of its own course still in it, level with
            // where it swims (a fish does not bolt for the bed or the surface).
            const float gap=std::sqrt(crowd),press=1.f-gap/room;
            Vec away=crowdFrom;away[2]=(std::clamp)(away[2],-.5f,.25f);
            if(away.squaredLength()>.0001f)away.normalize();
            Vec course=dir;
            if(course.squaredLength()>.0001f)course.normalize();
            dir=course*((1.f-press)*.55f)+away*(.55f+press*1.5f);
            speed=(std::max)(speed,1.5f+press*2.9f);
        }
        // Do not swim home and toward a live lure in the same simulation step.
        if((chased || shy || !c->m_shoalLureMs) && dir.squaredLength()>.05f)
            steer(*w,*c,dir,seconds*speed,sampleMs);
        if(rising && !chased && observed && !tasted && !c->m_shoalLureMs) {
            const auto bank=toBlock(feedingPlace);
            const bool atWater=w->getBlock(bank[0],bank[1],bank[2],nullptr).blockType()==BlockAir &&
                w->getBlock(bank[0],bank[1],bank[2]-1,nullptr).blockType()==BlockWater;
            if(!shown && atWater && distance(e.position,goal)<3.5f) {
                shown=true;hatchAt(*out,feedingPlace,food,individual+feedingRound);
            }
            if(atWater && distance(e.position,goal)<1.2f) {
                tasted=true;ripple(*w,*out,e.position,kind==Deep?.90f:.55f,true,2.5f);
                sound(*out,feedingPlace,food==MinnowRise?SoundWatersplash:SoundStepWater3,.14f);
            }
        }
        if(kind==Lantern && (w->m_time>=19*sky::Hour || w->m_time<5*sky::Hour) && w->getClock()%1250<160) {
            Pos shine=e.position+Pos(Vec(.15f,.05f,.72f));
            trace(*out,shine,shine+Pos(Vec(.08f,.9f,.02f)),.065f,{.92f,.65f,.27f,.68f},.02f);
        }
        if(kind==Abyss && w->getClock()%2600<160) {
            auto p=e.position; trace(*out,p,p+Pos(Vec(.20f,.08f,.05f)),.05f,{.45f,.79f,.78f,.62f},0);
        }
        if (kind!=Sky && observed && !tasted && int(phase%unsigned(habit.interval))<sampleMs)
            ripple(*w,*out,e.position,chased?.85f:.60f,false);
        return true;
    }
private:
    unsigned lastMeal=~0u;
    SurfaceFood food=NoRise;
    Pos feedingPlace{0,0,0};
    bool tasted=false,shown=false;
    int timer=0;
    int recoveryMs=0,burstMs=0;
    Vec dart{0,0,0};
};

School *schoolOf(Creature &fish) { return dynamic_cast<School *>(fish.m_behavior); }

void retiredSchool(Zone &zone,int count);
void school(World &w,Zone &z,int x,int y,int height,Species kind,int count,WaterHome home) {
    for(int i=0;i<count;i++) {
        const Pos pos{Fixed(x+i)+.5f,Fixed(y)+.5f,Fixed(height)+.25f};
        if (!schoolHabitat(w,pos,kind,0,&z)) {
            const int u=(x+i)%256,v=y%256;
            const bool seam=u<4 || v<4 || u>=252 || v>=252;
            // A neighbouring zone may still be generating. Retain the spawn
            // ordinal and let admission inspect both sides once they stream.
            if(kind==Sky || !seam || w.getBlock(x+i,y,height,&z).blockType()!=BlockWater) {
                retiredSchool(z,1); continue;
            }
        }
        auto *s=new Spawn;
        s->position=pos;
        s->race=races[kind]; s->level=1; s->spawnRadius=100.f;
        s->hostilityType=HostilityFriendlyNpc; s->questZone={int(home),0,FishTag|int(kind)};
        s->setName(names[kind]);
        s->m_behavior=new School;
        z.m_spawns.push_back(s);
    }
}
// Zone saves address generated spawns by ordinal. Keep the old number of
// entries at retired locations without activating actors or shifting later families.
void retiredSchool(Zone &zone,int count) {
    for(int i=0;i<count;++i) {
        auto *s=new Spawn;
        s->position={Fixed(zone.m_position[0]*256+1),Fixed(zone.m_position[1]*256+1),Fixed(0)};
        s->race=RaceLemonFish; s->activeFrom=2; s->activeUntil=1;
        zone.m_spawns.push_back(s);
    }
}
bool clearSweep(World &w,const Pos &from,const Pos &to) {
    const Vec shift(to-from);
    const float length=shift.length();
    if(length>12.f)return false;
    const int samples=(std::max)(1,int(std::ceil(length*3.f)));
    for(int i=1;i<=samples;++i) {
        const Pos at=from+Pos(shift*(float(i)/samples));
        if(w.getBlock(at[0],at[1],at[2],nullptr).blockType()!=BlockAir)return false;
    }
    return true;
}
bool spectralNight(World &w);
void broadcastRod(World &w,Creature &p,ServerUpdates &out) {
    const auto &l=p.m_line;
    RodCue cue;
    cue.actor=p.m_id; cue.worldSeed=w.getSeed(); cue.age=l.age;
    if(l.active && l.net) {
        cue.flags=ShowingNet|(l.hooked?HasFish:0)|(l.biting?MeshTug:0);
        cue.age=l.age; cue.aim=l.aim; cue.lure=l.lure;
        cue.strain=l.hooked?netTuck(l.age-l.biteAt):0.f;
    } else if(l.active) {
        cue.flags=ShowingRod|(l.longRod?ReedPole:0)|(l.hooked?HasFish:0)|(l.luminous?GlowBait:0);
        if(l.hooked)cue.flags|=int(fishMark(l.hooked)<<17)|(l.measureRelease?Measuring:0);
        if(l.commandMs>0) cue.flags|=l.command==Feed?PayOut:ReelIn;
        if(l.biting && !l.hooked) cue.flags|=Biting;
        cue.aim=l.aim; cue.strain=l.fight.strain; cue.lure=l.lure;
        if(l.hooked)if(auto *caught=w.creatureByID(l.hooked)){
            int k=species(*caught);
            bool giant=k==Leviathan || (k==Lantern && spectralNight(w));
            packGauge(cue,{fishDepth(k,l.age-l.biteAt,unsigned(l.hooked)^unsigned(l.biteAt)),l.fight.strain,
                           band(k,l.braided,giant),1.f-l.fight.stamina});
        }
        Pos cork=l.lure;
        if(!l.hooked && surfaceRipple(w,cork)) {
            const int rise=toBlock(cork[2])-toBlock(l.lure[2]);
            cue.flags|=SurfaceCork|(l.biting?DippedCork:0)|((std::clamp)(rise,0,31)<<10);
        }
    }
    receiveRod(p,cue);
    out.rods.push_back(cue);
}
void release(World &w,Creature &player,ServerUpdates &out) {
    auto &l=player.m_line;
    observeLine(w,player,"released");
    if(l.approaching) {
        if(auto *fish=w.creatureByID(l.approaching);fish && !fish->m_fishingOwner)
            fish->m_shoalLureMs=fish->m_shoalTurnMs=0;
    }
    const auto held=l.hooked?l.hooked:l.biting;
    if(held) {
        Creature *fish=w.creatureByID(held);
        if(fish && fish->m_fishingOwner==player.m_id) {
            fish->m_fishingOwner=0; fish->m_shoalTurnMs=0; fish->m_shoalLureMs=0;
        }
    }
    l=Line{}; l.cooldown=400;
    broadcastRod(w,player,out);
}
struct LooseTackle {Zone *zone=nullptr;int index=-1;};
LooseTackle nearestTackle(World &w,Creature &player,int material) {
    const auto &p=player.m_entityData.position;
    constexpr float reach=4.f;
    LooseTackle nearest;
    float best=reach;
    for (int y=int(p[1]-Fixed(4))/256;y<=int(p[1]+Fixed(4))/256;++y) {
        for (int x=int(p[0]-Fixed(4))/256;x<=int(p[0]+Fixed(4))/256;++x) {
            Zone *zone=w.zone(x,y);
            if(!zone)continue;
            for(auto it=zone->m_items.begin();it!=zone->m_items.end();++it) {
                if(it->dropDay<0 || it->flags || it->hiddenTimeRemaining>0 || it->item.level<1 || !it->availableTo(player.m_id,player.m_entityData.name) ||
                   it->item.category!=ItemCategoryMaterial || it->item.id!=material)continue;
                const float span=distance(it->position,p);
                if(span>best || (nearest.zone && span==best) ||
                   !w.interactionLine(player.sightPosition(),it->position+Pos(0,0,.18f),reach+1.f))continue;
                nearest={zone,int(it-zone->m_items.begin())};best=span;
            }
        }
    }
    return nearest;
}
LooseTackle glowBait(World &w,Creature &p) {
    auto bait=nearestTackle(w,p,GlowPaste);
    return bait.zone?bait:nearestTackle(w,p,MaterialItemShimmerMushroom);
}
void spendTackle(const LooseTackle &piece) {
    auto &items=piece.zone->m_items;auto &part=items[piece.index];
    if(part.item.level>1)--part.item.level;else items.erase(items.begin()+piece.index);
    piece.zone->m_modified=true;
}
bool commitRig(World &w,const LooseTackle &glow,const LooseTackle &braid,Zone *ice,
               const Zone::CubeChange &opening,std::set<Zone*> &changed) {
    if(!glow.zone && !braid.zone && !ice)return true;
    struct Before {bool dirty;std::vector<Zone::ZoneItem> items;};
    std::map<Zone*,Before> prior;
    for(auto *z:{glow.zone,braid.zone,ice})if(z && !prior.count(z))prior.emplace(z,Before{z->m_modified,z->m_items});
    const auto &at=opening.position;
    Block sheet;size_t previousEdits=0;
    if(ice){sheet=w.getBlock(at[0],at[1],at[2],ice);previousEdits=ice->m_blockChanges.size();}
    bool saved=false;
    try {
        saved=w.m_database.writeAtomically([&]{
            if(glow.zone && glow.zone==braid.zone && glow.index<braid.index){spendTackle(braid);spendTackle(glow);}
            else {if(glow.zone)spendTackle(glow);if(braid.zone)spendTackle(braid);}
            if(ice){w.setBlock(at[0],at[1],at[2],opening.block,ice);ice->recordBlock(opening);ice->m_modified=true;}
            for(const auto &entry:prior)if(!w.saveZone(entry.first))return false;
            return true;
        });
    } catch(...) {saved=false;}
    if(!saved) {
        if(ice){w.setBlock(at[0],at[1],at[2],sheet,ice);ice->m_blockChanges.resize(previousEdits);ice->m_blockIndex=BlockJournalIndex{};}
        for(auto &entry:prior){entry.first->m_items.swap(entry.second.items);entry.first->m_modified=entry.second.dirty;}
        return false;
    }
    for(const auto &entry:prior)changed.insert(entry.first);
    return true;
}
// On a night when the Veil hangs over the world, the koi that rise to the
// lamps are not all of this side. Such a koi fights like a legend and lands
// as the Spectral Koi: the same record page, its own name and worth.
bool spectralNight(World &w) {
    return w.m_livingGeography && omen::window(unsigned(w.m_generationSeed),w.m_day,w.m_time).kind==omen::Veil;
}
Item measuredFish(World &w,const Creature &fish,int kind) {
    const auto slot=fish.m_entityData.spawnSlot;
    Item catchItem;
    catchItem.category=ItemCategoryMaterial; catchItem.id=static_cast<unsigned char>(catchId(kind));
    catchItem.level=1; catchItem.modifier=lengthCm(Species(kind),wollay::landHash(unsigned(fish.m_id),w.m_day,slot[2]));
    if(kind==Lantern && spectralNight(w)) {
        // The upper fifth of the koi's measured range, and a legendary mark.
        const int span=minLengthCm[Lantern];
        catchItem.modifier=minLengthCm[Lantern]+span*4/5+int(wollay::landHash(unsigned(fish.m_id),w.m_day,7)%unsigned(span/5));
        catchItem.rarity=ItemRarityYellow;
    }
    return catchItem;
}
bool letFishSwim(World &w,Creature &p,Creature &fish,int kind,ServerUpdates &out) {
    if(!releaseMark(kind) || fish.m_entityData.hp<=0 || fish.m_fishingOwner!=p.m_id ||
       p.m_line.hooked!=fish.m_id || !p.m_line.measureRelease)return false;
    const auto caught=measuredFish(w,fish,kind);
    Zone::ZoneItem note;note.item=caught;note.dropDay=w.m_day;note.position=fish.m_entityData.position;
    angler_book::Index book;
    if(!w.m_database.writeAtomically([&]{return angler_book::record(w.m_database,p,note,book,true);}))return false;
    angler_book::notice(w,p,book,out,true);
    ServerUpdates::ScarPassage page{};page.player=p.m_id;page.worldSeed=w.getSeed();page.reply=LiveMeasure;
    page.layer=caught.id;page.deepest=caught.modifier;page.anchor=angler_book::datedGrade(w.m_day,caught.rarity);
    page.position=fish.m_entityData.position;page.discoveries=traveler::stamp(p.m_legacySeal.data());
    out.scarPassages.push_back(page);const auto away=p.m_entityData.position;
    release(w,p,out);
    if(auto *school=schoolOf(fish))school->miss(fish,away);
    ripple(w,out,fish.m_entityData.position,1.1f,true);
    return true;
}
bool finishedCatch(World &w,Creature &player,Creature &fish,int kind,std::set<Zone*> &changed,ServerUpdates &out) {
    town_work::Measure landing(town_work::CatchLanding,player.m_id);
    if(!w.m_database.isOpen() || fish.m_entityData.hp<=0 || kind<0 || kind>=SchoolCount)return false;
    auto slot=fish.m_entityData.spawnSlot;
    Zone *home=w.zone(slot[0],slot[1]);
    auto pos=player.m_entityData.position;
    if(reachable_drops::applies(w))reachable_drops::settle(w,pos);
    Zone *bank=w.zone(int(pos[0])/BlocksPerZone,int(pos[1])/BlocksPerZone);
    if(!home || !bank || slot[2]<0 || slot[2]>=int(home->m_spawns.size())) return false;
    if ((!home->m_bankHistoryReady && !bank_catch::restore(w.m_database,*home,w.m_day)) ||
        (!bank->m_bankHistoryReady && !bank_catch::restore(w.m_database,*bank,w.m_day))) return false;
    if(!home->m_spawns[slot[2]])return false;
    Spawn &s=*home->m_spawns[slot[2]];
    if(s.creatureId!=fish.m_id) return false;
    const bool dirtyHome=home->m_modified,dirtyBank=bank->m_modified;
    const int delay=s.respawnTimeRemaining,day=s.deathDay;
    const Item catchItem=measuredFish(w,fish,kind);
    // Drop beneath the angler's hand even over deep water. The native pickup packet and inventory save handle the catch.
    std::set<Zone*> placed;
    const size_t first=bank->m_items.size();
    w.dropReservedItem(catchItem,pos,0.f,1.f,&placed,&player,false);
    if(placed.size()!=1 || !placed.count(bank) || bank->m_items.size()!=first+1) {
        for(auto *z:placed)if(z && !z->m_items.empty())z->m_items.pop_back();
        return false;
    }
    bank->m_items.back().flags |= bank_catch::CatchFlag;
    home->m_modified=bank->m_modified=true; s.respawnTimeRemaining=240000; s.deathDay=w.m_day;
    if(kind==Leviathan) {
        // The tide leviathan is landed once per tide or storm night. An evening
        // catch also rests through the small hours of the same high tide.
        s.respawnTimeRemaining=2000000000;
        if(w.m_time>=12*3600000)s.deathDay=w.m_day+1;
    }
    angler_book::Index book;
    bool saved;
    {
        town_work::Measure storage(town_work::CatchStorage,player.m_id);
        saved=bank_catch::commit(w.m_database,*home,*bank,s,slot[2],bank->m_items.back(),[&] {
            return angler_book::record(w.m_database,player,bank->m_items.back(),book);
        });
    }
    if(!saved) {
        bank->m_items.pop_back(); s.respawnTimeRemaining=delay; s.deathDay=day;
        home->m_modified=dirtyHome; bank->m_modified=dirtyBank; return false;
    }
    // Reading the illustrated page and saving the character happen on a later
    // request. The world can supply it again if the angler disconnects here.
    changed.insert(bank);changed.insert(home);
    skill_tree::practice(player,skill_tree::PracticeCraft,skill_tree::pace::Fish);
    angler_book::notice(w,player,book,out);
    if(w.m_livingGeography && glade::at(w.m_generationSeed,int(pos[0]),int(pos[1]))) {
        unsigned roll=glade::hash(unsigned(fish.m_id),w.m_day,w.m_time/1000)%100;
        int n=glade::Butter;
        if(roll<8 && sky::rainfall(sky::at(w.m_generationSeed,w.m_day,w.m_time),w.m_generationSeed,int(pos[0]),int(pos[1]))>.1f)n=glade::Button;
        else if(roll<(glade::has(player,glade::Lure)?40u:18u))n=glade::Pike;
        else if(roll<55 && (glade::night(w.m_time) || glade::has(player,glade::Nectar)))n=glade::Saucer;
        else if(roll>=(glade::has(player,glade::Rattle)?56u:82u))n=glade::Eel;
        w.dropReservedItem(glade::good(n),pos,0.f,1.f,&changed,&player,false);
    }
    fish.m_entityData.hp=0;
    return true;
}
}

bool landingPath(World &w,const Pos &hand,const Pos &tip,const Pos &fish,const Pos *iceOpening) {
    if(iceOpening) {
        const auto cell=toBlock(*iceOpening);
        auto *zone=w.zone(cell[0]/BlocksPerZone,cell[1]/BlocksPerZone);
        if(!zone || w.getBlock(cell[0],cell[1],cell[2],zone).blockType()!=BlockWater ||
           w.getBlock(cell[0],cell[1],cell[2]+1,zone).blockType()!=BlockAir)return false;
        const auto rim=*iceOpening+Pos(0,0,.7f);
        return w.interactionLine(hand,rim,10.f) && w.interactionLine(rim,fish,4.f);
    }
    if(w.interactionLine(hand,fish,4.6f))return true;
    if(!w.interactionLine(hand,tip,5.f))return false;
    if(w.interactionLine(tip,fish,12.f))return true;
    // Lift the fish to the rod height before crossing the lip of a steep bank.
    const Pos lifted(fish[0],fish[1],tip[2]);
    return w.interactionLine(fish,lifted,12.f) && w.interactionLine(lifted,tip,12.f);
}
bool admit(World &w,const Spawn &spawn) {
    const int tag=spawn.questZone[2],kind=schoolKind(tag);
    if(kind>=0) return schoolVisible(w,kind,spawn.position) && schoolHabitat(w,spawn.position,kind,spawn.rotation);
    if (kind<0 && (spawn.missionResident || !ordinarySwimmer(spawn.appearance.appearanceFlags,tag))) return true;
    const bool elite=(spawn.appearance.appearanceFlags&(1<<AppearanceFlagTinted))!=0;
    const Vec size=spawn.appearance.size*(elite?2.f:1.f);
    return wildFishHabitat(w,wildFishCentre(spawn.position,size),size);
}

bool stay(World &w,Creature &fish) {
    auto &e=fish.m_entityData;
    const int kind=species(fish);
    if (kind<0 && (fish.m_dungeonMissionTarget ||
        !ordinarySwimmer(e.appearance.appearanceFlags,e.questZone[2]))) return true;
    if (kind>=0 && !schoolVisible(w,kind,e.origin)) {
        const auto *owner=fish.m_fishingOwner?w.creatureByID(fish.m_fishingOwner):nullptr;
        if(!owner || !tendingLine(*owner,fish.m_id)) return false;
    }
    if(kind>=0) {
        bool inNet=false;
        if(kind==Sky && fish.m_fishingOwner) {
            const auto *owner=w.creatureByID(fish.m_fishingOwner);
            inNet=owner && heldInNet(*owner,fish.m_id) &&
                distance(owner->m_entityData.position,e.position)<8.f;
        }
        if(schoolHabitat(w,e.position,kind,e.rotation[2],nullptr,inNet)) return true;
        // An interrupted fight releases naturally. Never move an attached
        // fish through a wall or return an idle fish to a drained home.
        if(fish.m_fishingOwner || !schoolHabitat(w,e.origin,kind,e.rotation[2])) return false;
        e.position=e.origin;
    } else {
        if(wildFishHabitat(w,e.position,e.appearance.size)) return true;
        const auto home=wildFishCentre(e.origin,e.appearance.size);
        if(!wildFishHabitat(w,home,e.appearance.size)) return false;
        e.position=home;
    }
    e.velocity={0,0,0}; e.acceleration={0,0,0};
    return true;
}

void fordSchool(World &w,Zone &z) {
    const auto &ford=z.m_skyFeature;
    if(ford.kind!=sky::Site::Ford || ford.z<=0)return;
    struct Reach {int x,y,steps;};
    std::vector<Reach> waterway;
    std::vector<Pos> pools;
    std::set<std::pair<int,int>> surveyed;
    auto wetBelow=[&](int a,int b,int h) {
        const bool here=a/256==z.m_position[0] && b/256==z.m_position[1];
        return h<ford.z && w.getBlock(a,b,h,here?&z:nullptr).blockType()==BlockWater;
    };
    auto visit=[&](int x,int y,int steps) {
        if(x/256==z.m_position[0] && y/256==z.m_position[1] && surveyed.emplace(x,y).second &&
           wetBelow(x,y,ford.z-1))waterway.push_back({x,y,steps});
    };
    for(const auto &cell:z.m_skyCells) {
        if(cell.z!=ford.z || cell.ordinary.blockType()!=BlockWater || !fishingIce(cell.changed))continue;
        visit(cell.x,cell.y,0);
    }
    // Flood outward from beneath the actual freeze cells. A deeper pocket
    // around a shoreline bend counts. An isolated basin across dry land cannot.
    for(size_t i=0;i<waterway.size();++i) {
        const auto at=waterway[i];
        if(at.steps<6) {
            visit(at.x-1,at.y,at.steps+1);visit(at.x+1,at.y,at.steps+1);
            visit(at.x,at.y-1,at.steps+1);visit(at.x,at.y+1,at.steps+1);
        }
        if(wetBelow(at.x,at.y,ford.z-2))pools.emplace_back(Fixed(at.x)+.5f,Fixed(at.y)+.5f,Fixed(ford.z-1)+.25f);
    }
    std::sort(pools.begin(),pools.end(),[&](const Pos &a,const Pos &b) {
        return wollay::landHash(w.m_generationSeed,int(a[0]),int(a[1]))<
               wollay::landHash(w.m_generationSeed,int(b[0]),int(b[1]));
    });
    Pos first;
    int count=0;
    for(const auto &p:pools) {
        if(count && distance(p,first)<2.5f)continue;
        if(!schoolHabitat(w,p,Perch,0,&z) || !reachesShoalWater(int(p[0]),int(p[1]),ford.z-1,wetBelow))continue;
        school(w,z,int(p[0]),int(p[1]),ford.z-1,Perch,1,RiverFord);
        if(++count==2)break;
        first=p;
    }
}

// Revision 7 (2.2.8): schools in the open water of rivers and brooks. Silver perch hold in
// a connected reach at least three blocks deep (in about two river zones in three); a
// deepwater char keeps to the spine of a broad river four deep (about one such zone in
// four). Both take an ordinary line from the bank (home RiverFord). Spots are read from the
// finished blocks of this zone only, in a seeded order, so host and client agree.
void riverSchools(World &w,Zone &z) {
    const int ox=z.m_position[0]*256,oy=z.m_position[1]*256;
    const unsigned key=wollay::landHash(unsigned(w.m_generationSeed)^0x52495652u,z.m_position[0],z.m_position[1]);
    const bool perch=key%3u!=0u,charZone=((key>>8)%4u)==0u;
    if(!perch && !charZone) return;
    auto wetAt=[&](int x,int y,int h) {
        if(x<ox || y<oy || x>=ox+256 || y>=oy+256) return false;
        const Block b=w.getBlock(x,y,h,&z);
        return b.blockType()==BlockWater && !b.isInterior();
    };
    // The open water surface of a column and the depth of water under it, or false.
    auto surface=[&](int x,int y,int &top,int &depth) {
        const Field *f=w.getField(x,y,&z);
        if(!f || !f->m_size) return false;
        top=f->m_baseZ+f->m_size-1;
        while(top>=f->m_baseZ && w.getBlock(x,y,top,&z).blockType()==BlockAir) --top;
        if(top<1 || !wetAt(x,y,top)) return false;
        depth=0;
        while(depth<8 && wetAt(x,y,top-depth)) ++depth;
        return true;
    };
    struct Spot { int x,y,top; unsigned order; };
    std::vector<Spot> shallow,deep;
    const int sx=int((key>>12)&7u),sy=int((key>>15)&7u);
    for(int y=oy+8+sy;y<oy+248;y+=8) for(int x=ox+8+sx;x<ox+248;x+=8) {
        if(w.riverDistance(x,y,&z)>=.016f) continue;
        int top=0,depth=0;
        if(!surface(x,y,top,depth) || depth<3) continue;
        const Spot spot{x,y,top,wollay::landHash(key,x,y)};
        shallow.push_back(spot);
        if(depth<4) continue;
        bool broad=true;
        for(int d:{-8,8}) {
            int t=0,e=0;
            if(!surface(x+d,y,t,e) || e<3 || !surface(x,y+d,t,e) || e<3) broad=false;
        }
        if(broad) deep.push_back(spot);
    }
    int takenX=-1000,takenY=-1000;
    auto pick=[&](std::vector<Spot> &spots,Species kind,int count) {
        std::sort(spots.begin(),spots.end(),[](const Spot &a,const Spot &b){return a.order<b.order;});
        for(const auto &s:spots) {
            if(std::abs(s.x-takenX)<12 && std::abs(s.y-takenY)<12) continue;
            bool room=true;
            for(int i=0;i<count && room;++i)
                room=schoolHabitat(w,Pos(Fixed(s.x+i)+.5f,Fixed(s.y)+.5f,Fixed(s.top-1)+.25f),kind,0,&z);
            if(!room) continue;
            school(w,z,s.x,s.y,s.top-1,kind,count,RiverFord);
            takenX=s.x;takenY=s.y;
            return;
        }
    };
    if(perch) pick(shallow,Perch,2);
    if(charZone) pick(deep,Deep,1);
}

// Patch 723 (the player: "make sure in really big lakes and the ocean that there are still some fish that stay in
// schools ... Like in big big groups"): a zone that is mostly deep open water (the sea, a great lake) holds, one
// zone in two, a shoal of 18 to 26 perch of one breed under the surface, and where the whole zone is water,
// one zone in three, eight char lower down. Their fish keep together (School::Update, ShoalRun). Called after
// every older spawn of the zone; a zone either adds its whole count or nothing, by its own water alone.
// These waters are dug after the regular open-water pass. Use the same
// depth and obstruction tests, AI and hook state as a natural ford.
void gladePool(World &w,Zone &z,int x,int y,int top) {
    school(w,z,x-1,y,top-2,Perch,3,RiverFord);
}
void openWaterShoals(World &w,Zone &z) {
    const int ox=z.m_position[0]*256,oy=z.m_position[1]*256;
    const unsigned key=wollay::landHash(unsigned(w.m_generationSeed)^0x53484f4cu,z.m_position[0],z.m_position[1]);
    const bool perch=(key&1u)==0u,chars=((key>>4)%3u)==0u;
    if(!perch && !chars) return;
    struct Spot { int x,y,top; unsigned order; };
    std::vector<Spot> open;
    for(int y=oy+20;y<oy+256;y+=36) for(int x=ox+20;x<ox+256;x+=36) {
        const Field *f=w.getField(x,y,&z);
        if(!f || !f->m_size) continue;
        int top=f->m_baseZ+f->m_size-1;
        // The sea is not in its columns: over a column that ends under the sea's surface, all is water up to 0.
        if(top<0) top=0;
        else while(top>=f->m_baseZ && w.getBlock(x,y,top,&z).blockType()==BlockAir) --top;
        int depth=0;
        for(;depth<9;++depth) {
            const Block b=w.getBlock(x,y,top-depth,&z);
            if(b.blockType()!=BlockWater || b.isInterior()) break;
        }
        if(depth<9) continue;
        open.push_back({x,y,top,wollay::landHash(key,x,y)});
    }
    // Seven by seven samples: seven tenths of the zone is deep water, or (for the char) nearly all of it.
    if(open.size()<34) return;
    std::sort(open.begin(),open.end(),[](const Spot &a,const Spot &b){return a.order<b.order;});
    int takenX=-1000,takenY=-1000;
    auto seat=[](const Spot &s,int i,int under) {
        return Pos(Fixed(s.x+i%6-3)+.5f,Fixed(s.y+i/6-2)+.5f,Fixed(s.top-under-i%3)+.25f);
    };
    auto shoal=[&](Species kind,int count,int under,WaterHome home,int breed) {
        const Spot *place=&open.front();
        for(const auto &s:open) {
            if(std::abs(s.x-takenX)<40 && std::abs(s.y-takenY)<40) continue;
            bool room=true;
            for(int i=0;i<count && room;i+=5) room=schoolHabitat(w,seat(s,i,under),kind,0,&z);
            if(room){place=&s;break;}
        }
        // Six abreast, row behind row, on three levels; a seat that is not open water stays an empty entry.
        for(int i=0;i<count;++i) {
            const Pos pos=seat(*place,i,under);
            if(!schoolHabitat(w,pos,kind,0,&z)) { retiredSchool(z,1); continue; }
            auto *s=new Spawn;
            s->position=pos;
            s->race=races[kind]; s->level=1; s->spawnRadius=100.f;
            s->hostilityType=HostilityFriendlyNpc; s->questZone={int(home),ShoalRun|breed,FishTag|int(kind)};
            s->setName(names[kind]);
            s->m_behavior=new School;
            z.m_spawns.push_back(s);
        }
        takenX=place->x;takenY=place->y;
    };
    if(perch) shoal(Perch,18+int((key>>16)%9u),2,Shore,int((key>>8)%6u));
    if(chars && open.size()>=46) shoal(Deep,8,5,Offshore,int((key>>12)%3u));
}

void caveSchool(World &w,Zone &z,int x,int y,int fishZ) {
    school(w,z,x,y,fishZ,Abyss,2,CaveLake);
}

// Patch 723 (the player: "add more kinds of fish than just lemon fish"): every perch of the shores, ponds and rivers
// was Alpha's lemon fish, and every char its maw fish. A school is now mixed: the body of each fish is one of
// Alpha's own fish models, sized to the same small swimmer, under its own name. The kind the rod knows (and so
// the bait, the record page and the dish) is unchanged.
void breed(Spawn &s) {
    const int kind=schoolKind(s.questZone[2]);
    if(kind!=Perch && kind!=Deep) return;
    unsigned h=unsigned(s.creatureId)^unsigned(s.creatureId>>32)*0x9e3779b9u^0x62726564u;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;
    // A shoal of the open water is all one breed (openWaterShoals wrote which).
    if((s.questZone[1]&~0xff)==ShoalRun) h=unsigned(s.questZone[1]&0xff);
    auto &a=s.appearance;
    if(kind==Perch) {
        switch(h%6u) {
        case 2: a.chestModel=SpriteFish1;s.setName("Blue Perch");break;
        case 3: a.chestModel=SpritePiranha;a.chestScale=.66f;s.setName("Redfin Perch");break;
        case 4: a.chestModel=SpriteBlowfish;a.chestScale=.58f;s.setName("Round Perch");break;
        case 5: a.chestModel=SpriteMawfish;a.chestScale=.58f;s.setName("Bullhead Perch");break;
        default: break;   // the silver perch
        }
    } else if(h%3u==1u) {
        a.chestModel=SpritePiranha;a.chestScale=1.1f;s.setName("Pike Char");
    } else if(h%3u==2u) {
        a.chestModel=SpriteShark;a.chestScale=.8f;s.setName("Grey Char");
    }
}
void populate(World &w,Zone &z) {
    const int x=z.m_position[0]*256,y=z.m_position[1]*256;
    if(z.m_skyFloor) {
        const auto &s=heights::islands[3];
        school(w,z,x+s.u-10,y+s.v+5,z.m_skyFloor+s.h+6,Sky,3,SkyIsle);
    }
    const auto cave=wollay::caveSite(w,z);
    if(cave.valid && w.getBlock(x+84,cave.blastY+14,cave.floorZ,&z).blockType()==BlockWater)
        retiredSchool(z,2);
    const unsigned key=wollay::landHash(w.m_generationSeed,z.m_position[0],z.m_position[1]);
    const int u=64+int(key%128),v=64+int((key>>8)%128);
    const auto &field=z.m_fields[u+v*256];
    if(w.getBlock(x+u,y+v,-3,&z).blockType()==BlockWater && w.getBlock(x+u,y+v,1,&z).blockType()==BlockAir) {
        if(field.temperature<.2f) {
            for(int a=-5;a<=5;++a) for(int b=-5;b<=5;++b)
                if(a*a+b*b<=25 && w.getBlock(x+u+a,y+v+b,0,&z).blockType()==BlockWater)
                    w.setBlock(x+u+a,y+v+b,0,Block(floeColor(a,b,key),BlockSnow),&z);
        }
        school(w,z,x+u,y+v,-2,Perch,3,field.temperature<.2f?IceHole:Shore);
        if(w.getBlock(x+u+5,y+v,-8,&z).blockType()==BlockWater) {
            bool offshore=true;
            const int edges[][2]={{-15,0},{15,0},{0,-15},{0,15}};
            for(const auto &d:edges) if(w.getBlock(x+u+d[0],y+v+d[1],-10,&z).blockType()!=BlockWater) offshore=false;
            if(offshore) school(w,z,x+u+5,y+v,-6,Deep,2,Offshore);
            else retiredSchool(z,2);
            if((key>>22)%9==0) {
                if(offshore) school(w,z,x+u+7,y+v,-7,Leviathan,1,Offshore);
                else retiredSchool(z,1);
            }
        }
    } else if(field.m_groundZ>24 && z.cell.kind==Region::Cell::StructureNone && (key>>18)%3==0) {
        retiredSchool(z,3);
    }
}


void newWaters(World &w,Zone &z,int townSeed,int centerX,int centerY,float radius,int recordFloor,bool city) {
    const int ox=z.m_position[0]*256,oy=z.m_position[1]*256;
    // The zone under construction is not yet in World::zone. All reads and writes use the supplied zone.
    auto read=[&](int x,int y,int h) {
        int type=w.getBlock(x,y,h,&z).blockType(); return type==BlockWater?OpenWater:type==13?Lamp:Other;
    };
    if(city) {
        const auto town=wollay::townPlan(townSeed,centerX,centerY,radius);
        if (w.m_livingGeography && town.compact && wollay::openMarketTown(town.size)) {
            // All occupied shores agree on this town's inlet, deep pool and return treads.
            const wollay::WardPoint garden{-town.spacing/2,town.spacing/2};
            const int cx=wollay::wardX(town,garden), cy=wollay::wardY(town,garden);
            const int grade=wollay::wardFloor(town,recordFloor,garden);
            for(int dx=-pond::parkTreeReach;dx<=pond::parkTreeReach;++dx)
                for(int dy=-12;dy<=12;++dy) {
                    const int x=cx+dx,y=cy+dy;
                    if(x/256!=z.m_position[0] || y/256!=z.m_position[1] || !pond::basin(dx,dy,town.key))continue;
                    const int depth=pond::depth(dx,dy,town.key),bed=grade-1-depth;
                    const unsigned grit=wollay::landHash(town.key,x/2,y/2);
                    const int shade=int(grit%13)-6;
                    Color ground=depth<3 ? Color(145+shade,137+shade,113+shade) :
                        depth>4 ? Color(77+shade,91+shade,86+shade) : Color(115+shade,119+shade,98+shade);
                    w.setBlock(x,y,bed,Block(ground,depth<3?BlockSand:BlockGround),&z);
                    for(int h=bed+1;h<grade;++h)w.setBlock(x,y,h,waterCube,&z);
                    const auto *field=w.getField(x,y,&z);
                    if(field)for(int h=field->m_baseZ+field->m_size-1;h>=grade;--h)w.setBlock(x,y,h,airCube,&z);
                }
            for(auto it=z.m_plants.begin();it!=z.m_plants.end();) {
                const int dx=int(it->position[0])-cx,dy=int(it->position[1])-cy;
                if(std::abs(dx)<=pond::parkTreeReach && std::abs(dy)<=12 && pond::basin(dx,dy,town.key))
                    it=z.m_plants.erase(it);
                else ++it;
            }
            for (int offset : {-3,0,2}) {
                const int x=cx+offset;
                if(x/256==z.m_position[0] && cy/256==z.m_position[1]) {
                    school(w,z,x,cy,grade-3,Perch,1,Shore);
                    auto *perch=z.m_spawns.back();
                    if(perch->questZone[2]==(FishTag|Perch))perch->questZone[1]=pond::PerchRun+offset+3;
                }
            }
        }
        auto site=fountain(town,recordFloor,z.m_position[0],z.m_position[1],read);
        if(site.valid) school(w,z,site.x,site.y,site.h,Lantern,2,LitFountain);
    }
    auto cave=wollay::caveSite(w,z);
    if(cave.valid) {
        auto site=caveLake(ox,cave.blastY,cave.floorZ,read);
        if(site.valid) school(w,z,site.x,site.y,site.h,Abyss,2,CaveLake);
    }
    unsigned key=wollay::landHash(w.m_generationSeed,z.m_position[0],z.m_position[1]);
    auto ground=[&](int x,int y) {
        const auto &col=z.m_fields[(x-ox)+(y-oy)*256];
        int h=col.m_baseZ+col.m_size-1;
        for(;h>=col.m_baseZ;--h) {
            int type=w.getBlock(x,y,h,&z).blockType();
            if(type==BlockAir) continue;
            return type==BlockGrass || type==BlockGround || type==BlockSnow || type==BlockRock?h:-1024;
        }
        return -1024;
    };
    auto set=[&](int x,int y,int h,BasinCell cell) {
        Block b=cell==Bed?Block(Color(92,99,103),BlockRock):cell==Water?waterCube:airCube;
        w.setBlock(x,y,h,b,&z);
    };
    auto tarn=mountainTarn(key,ox,oy,!city && z.cell.kind==Region::Cell::StructureNone,ground,set);
    if(tarn.valid && read(tarn.x,tarn.y,tarn.h)==OpenWater) school(w,z,tarn.x,tarn.y,tarn.h,Storm,3,HighTarn);

}

#include "PondShore.inl"

static void growBankAlder(World &w,Zone &zone,int cx,int cy,int grade,unsigned seed) {
    const int x=cx+pond::alderX,y=cy+pond::alderY;
    // Generate a whole tree from supported soil in one zone. A garden at a
    // seam can keep its open water without a severed half-crown on either bank.
    if((cx-12)/BlocksPerZone!=zone.m_position[0] || (cx+2)/BlocksPerZone!=zone.m_position[0] ||
       (cy-1)/BlocksPerZone!=zone.m_position[1] || (cy+10)/BlocksPerZone!=zone.m_position[1])return;
    const auto soil=w.getBlock(x,y,grade,&zone).blockType();
    if(soil!=BlockGrass && soil!=BlockGround && soil!=BlockRock && soil!=BlockSand)return;
    bool clear=true;
    pond::bankAlder(seed,[&](int dx,int dy,int h,bool,int) {
        if(clear && w.getBlock(cx+dx,cy+dy,grade+h,&zone).blockType()!=BlockAir)clear=false;
    });
    if(!clear)return;
    const int warm=(seed>>9)%9;
    const bool grey=wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,true).biome==wollay::DeadLands;
    pond::bankAlder(seed,[&](int dx,int dy,int h,bool wood,int light) {
        // The sheltered Deadlands inlet carries a lean, dull-wine alder;
        // the same high fork stays recognizable on ordinary green lowlands.
        if(grey && !wood && h>8 && (dx<-8 || dy>7))return;
        const Color tint=wood?(grey?Color(86+light,77+light,84+light):Color(91+light,77+light,53+light)):
            (grey?Color(119+light,94+warm+light,103+light):Color(88+warm+light,129+light,62+light));
        const int type=(wood?BlockTree:BlockLeaves)|(1<<BlockFlagDestructible);
        w.setBlock(cx+dx,cy+dy,grade+h,Block(tint,type),&zone);
    });
    const int toes[][3]={{-8,6,1},{-9,6,1},{-9,5,1},{-10,5,1},{-10,5,0},
                         {-6,6,1},{-5,6,1},{-5,5,1},{-4,5,1},{-4,5,0},{-4,4,0}};
    for(const auto &toe:toes) {
        const int ax=cx+toe[0],ay=cy+toe[1],az=grade+toe[2];
        const auto beneath=w.getBlock(ax,ay,az-1,&zone);
        const auto space=w.getBlock(ax,ay,az,&zone).blockType();
        if((space==BlockAir || space==BlockWater) && (beneath.isSolid() || beneath.blockType()==BlockWater))
            w.setBlock(ax,ay,az,Block(grey?Color(85,74,83):Color(95,75,54),BlockTree|(1<<BlockFlagDestructible)),&zone);
    }
    Zone::Plant leaves;
    leaves.type=PlantLeafEmitter;leaves.position=Pos(cx-3,cy+2,grade+7);
    leaves.color=grey?Vec(.47f,.38f,.41f):Vec(float(88+warm)/255.f,129.f/255.f,62.f/255.f);
    leaves.rotation=0;leaves.scale=1;leaves.daylight=255;
    zone.m_plants.push_back(leaves);
    Zone::Plant birds=leaves;
    birds.type=PlantBirdAndOwlEmitter;birds.position=Pos(x,y,grade+10);
    zone.m_plants.push_back(birds);
}

void pondKeeper(World &w,Zone &zone,int seed,int centerX,int centerY,float radius,int recordFloor) {
    const auto town=wollay::townPlan(seed,centerX,centerY,radius);
    if(!town.compact) return;
    if(!wollay::openMarketTown(town.size)) {
        // The canal lantern is a lit plant on a timber post. Older
        // block-lit basins were populated in newWaters at their original save ordinals.
        auto visible=[&](int x,int y,int height) {
            const auto type=w.getBlock(x,y,height,&zone).blockType();
            if(type==BlockWater) return OpenWater;
            if(type!=BlockAir) return Other;
            return hasCanalLamp(zone.m_plants,PlantLantern02,1<<PlantFlagEmissive,x,y,height)?Lamp:Other;
        };
        const auto site=fountain(town,recordFloor,zone.m_position[0],zone.m_position[1],visible);
        if(site.valid) school(w,zone,site.x,site.y,site.h,Lantern,2,LitFountain);
        return;
    }
    const wollay::WardPoint garden{-town.spacing/2,town.spacing/2};
    const int cx=wollay::wardX(town,garden),cy=wollay::wardY(town,garden);
    const int grade=wollay::wardFloor(town,recordFloor,garden);
    // The original park tree grows at the exact centre of this pond. Its
    // outer whorls can extend past the paths and even cross the zone boundary.
    // The reserved garden excludes other trees. Remove that entire crown
    // while keeping the original generation draws and all saved actor slots.
    constexpr int reach=pond::parkTreeReach;
    for (int dx=-reach;dx<=reach;++dx) for(int dy=-reach;dy<=reach;++dy) {
        const int a=cx+dx,b=cy+dy;
        if(a/256!=zone.m_position[0] || b/256!=zone.m_position[1]) continue;
        Field *field=w.getField(a,b,&zone);
        if(!field) continue;
        int top=field->m_baseZ+field->m_size;
        const bool deck=pond::decking(dx,dy),basin=pond::basin(dx,dy,town.key);
        const bool footing=pond::dryLanding(dx,dy);
        if(footing && !deck) {
            // Grade just the awning posts and the approach from the street.
            const auto native=w.terrainBlock(a,b,grade,field->humidity,field->temperature,&zone);
            for(int h=field->m_baseZ+field->m_size;h<grade;++h)
                w.setBlock(a,b,h,Block(native.color,BlockGround),&zone);
            const int wear=int(wollay::landHash(town.key,a/2,b/2)%11)-5;
            Color path=native.color;
            const int soil[]={137+wear,117+wear,87+wear};
            for(int k=0;k<3;++k)path[k]=static_cast<unsigned char>((int(path[k])+2*soil[k])/3);
            w.setBlock(a,b,grade,Block(path,BlockGround),&zone);
        }
        for(int h=grade+1;h<top;++h) {
            const int type=w.getBlock(a,b,h,&zone).blockType();
            if(type==BlockTree || type==BlockLeaves || ((deck || basin || footing) && h<=grade+6 && type!=BlockAir))
                w.setBlock(a,b,h,airCube,&zone);
        }
        if(deck) {
            // The old three-wide pier ended inside the ellipse. A splayed
            // landing and a timber face connect it to the dry stall approach
            // and prevent swimmers from slipping into a false underdeck path.
            const int bed=basin?grade-1-pond::depth(dx,dy,town.key):grade-2;
            for(int h=bed+1;h<grade;++h)
                w.setBlock(a,b,h,Block((dx==4 || dx==8 || dx==12)?Color(90,65,43):Color(111,82,53),BlockBuilding),&zone);
            const int grain=((dx+3)%4)*5;
            w.setBlock(a,b,grade,Block(Color(139+grain,105+grain,68+grain),BlockBuilding),&zone);
            if(dy==-2 && (dx==5 || dx==10))
                w.setBlock(a,b,grade+1,Block(Color(109,83,57),BlockBuilding),&zone);
        } else if(const int tread=pond::returnTread(dx,dy)) {
            const int step=grade+tread,bed=(std::min)(grade-1-pond::depth(dx,dy,town.key),step-1);
            w.setBlock(a,b,bed,Block(Color(104,97,72),BlockGround),&zone);
            for(int h=bed+1;h<=step;++h)
                w.setBlock(a,b,h,Block(h==step?Color(135+2*dx,110+2*dx,79+dx):Color(97,77,56),BlockBuilding),&zone);
            for(int h=step+1;h<grade;++h)w.setBlock(a,b,h,waterCube,&zone);
            w.setBlock(a,b,grade,airCube,&zone);
        }
    }
    for(auto it=zone.m_plants.begin();it!=zone.m_plants.end();) {
        int dx=int(it->position[0])-cx,dy=int(it->position[1])-cy;
        const bool oldCrown=pond::clearing(dx,dy) &&
                            (it->type==PlantLeafEmitter || it->type==PlantBirdAndOwlEmitter);
        if(oldCrown || pond::decking(dx,dy) || pond::dryLanding(dx,dy) || (pond::clearing(dx,dy) && pond::basin(dx,dy,town.key))) it=zone.m_plants.erase(it);
        else ++it;
    }
    const int coilX=cx+10,coilY=cy-1;
    if(coilX/256==zone.m_position[0] && coilY/256==zone.m_position[1]) {
        Zone::Plant line;
        line.type=PlantLandingLine;line.position={Fixed(coilX)+.5f,Fixed(coilY)+.35f,Fixed(grade+1)};
        line.rotation=24.f;line.scale=.061f;line.daylight=255.f;
        zone.m_plants.push_back(line);
    }
    finishPondBank(w,zone,cx,cy,grade,town.key);
    growBankAlder(w,zone,cx,cy,grade,town.key);
    const int x=cx+14,y=cy+3;
    if (std::abs(zone.m_position[0]*256+128-x)>134 || std::abs(zone.m_position[1]*256+128-y)>134) return;
    auto lay=[&](int dx,int dy,int dz,Color shade) {
        int a=x+dx,b=y+dy;
        if (a/256==zone.m_position[0] && b/256==zone.m_position[1]) w.setBlock(a,b,grade+dz,Block(shade,BlockBuilding),&zone);
    };
    const Color oak(111,81,49),rim(153,116,73),linen(188,176,132),teal(79,126,121);
    // Open-front tackle stall. Its counter faces the rough landing to the west.
    for(int dx=-2;dx<=3;++dx) for(int dy=-3;dy<=3;++dy) {
        lay(dx,dy,0,(dx&1)?oak:rim);
        lay(dx,dy,dy==-3 || dy==3?5:6,dy%3==0?teal:linen);
        if ((dx==-2 || dx==3) && (dy==-3 || dy==3))
            for(int h=1;h<=4;++h) lay(dx,dy,h,oak);
    }
    for(int dy=-1;dy<=2;++dy) lay(1,dy,2,rim);
    for(int dy : {-1,2}) lay(1,dy,1,oak);
    lay(1,-1,3,Color(118,141,106));lay(1,0,3,Color(144,156,114));
    lay(2,3,1,Color(109,97,66));lay(2,3,2,Color(144,128,84));
    for(int dz=2;dz<=5;++dz) lay(3,2,dz,Color(157,127,81));
    if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1]) return;
    // Append after all older spawn families. Zone saves address those actors by slot.
    auto *keeper=new Spawn;
    keeper->position=Pos(x,y,grade)+Pos(.5f,.5f,1.f);
    keeper->race=RaceHumanFemale;keeper->level=1;keeper->hostilityType=HostilityFriendlyNpc;
    keeper->classType=ClassItemVendor;keeper->rotation=90.f;keeper->spawnRadius=100.f;
    keeper->activeFrom=6*sky::Hour;keeper->activeUntil=19*sky::Hour;
    const char *names[]={"Nell Reed","Orla Rush","Miri Fen","Sela Pike","Una Wick","Tilda Rill"};
    int name=town.cx==wollay::StarterX && town.cy==wollay::StarterY?0:int((town.key>>4)%6);
    keeper->setName(names[name]);
    Item rod;rod.category=ItemCategorySpecial;rod.id=ReedRod;rod.material=ItemMaterialWood;
    keeper->inventory.add(rod,0);
    Item bait;bait.category=ItemCategoryMaterial;bait.id=GlowPaste;bait.level=8;
    keeper->inventory.add(bait,0);
    bait.id=MaterialItemFiber;bait.level=6;keeper->inventory.add(bait,0);
    // 2.2.5: the morning's catch. A bought perch (and, at one stall in three, a deepwater
    // char) teaches its campfire dish the next time the crafting window opens, exactly as a
    // landed fish does, so the fish dishes are not hidden until a first catch. Rare waters'
    // fish are never sold.
    for(int k=0;k<2;++k) {
        Item fresh;fresh.category=ItemCategoryMaterial;fresh.level=1;
        const Species kind=k==0?Perch:Deep;
        if(k==1 && (town.key>>17)%3u!=0)break;
        fresh.id=static_cast<unsigned char>(catchId(kind));
        for(int n=0;n<(k==0?2:1);++n) {
            fresh.modifier=lengthCm(kind,wollay::landHash(unsigned(town.key),k,n));
            keeper->inventory.add(fresh,0);
        }
    }
    zone.m_spawns.push_back(keeper);

    // Some reed beds shelter one wild slime. It keeps its ordinary Alpha body,
    // five-bite courtship and pet identity; the keeper knows its local jelly.
    const bool firstGarden=town.cx==wollay::StarterX && town.cy==wollay::StarterY;
    if(!firstGarden && (town.key>>12)%3!=0) return;
    const int colour=firstGarden?0:int((town.key>>22)&3);
    const int feet[][2]={{-6,5},{-5,6},{-6,-9},{2,6},{4,-7}};
    for(const auto &offset:feet) {
        const int a=x+offset[0],b=y+offset[1];
        if(a/256!=zone.m_position[0] || b/256!=zone.m_position[1]) continue;
        int h=grade+3;
        while(h>=grade-4 && w.getBlock(a,b,h,&zone).blockType()==BlockAir) --h;
        if(h<grade-4) continue;
        const int soil=w.getBlock(a,b,h,&zone).blockType();
        if((soil!=BlockGrass && soil!=BlockGround && soil!=BlockSnow) ||
           w.getBlock(a,b,h+1,&zone).blockType()!=BlockAir ||
           w.getBlock(a,b,h+2,&zone).blockType()!=BlockAir) continue;
        auto *slime=new Spawn;
        slime->race=RaceGreenSlime+colour;
        slime->hostilityType=HostilityPet;
        slime->spawnRadius=90.f;
        slime->position=Pos(a,b,h)+Pos(.5f,.5f,1.f);
        slime->rotation=float((town.key>>11)%360);
        auto *walk=new SequentialBehavior;
        walk->m_behaviors.push_back(new CombatBehavior(12.f));
        walk->m_behaviors.push_back(new RandomWalkBehavior);
        slime->m_behavior=walk;
        zone.m_spawns.push_back(slime);

        shore_banks::Habitat fringe;
        if(!w.m_livingGeography || shore_banks::habitat(w,zone,a,b,false,fringe)) {
            Zone::Plant reeds;
            reeds.type=PlantReed; reeds.position=Pos(a,b,h)+Pos(.2f,.1f,1.f);
            reeds.rotation=slime->rotation; reeds.scale=.08f; reeds.daylight=255.f;
            if(w.m_livingGeography)reeds.flags=(1<<PlantFlagSway)|(1<<PlantFlagRiverRoot);
            zone.m_plants.push_back(reeds);
        }
        // 2.2.8: pet food is sold only at the stable (new worlds); the pond slime still lives here.
        if(!(w.m_livingGeography && w.m_marketTerritories>=7)) {
            Item jelly;
            jelly.category=ItemCategoryPetFood; jelly.id=slime->race; jelly.level=1;
            keeper->inventory.add(jelly,0);
        }
        break;
    }
}

// Anglers learn the rare waters by word of mouth. Each line states the actual
// rule takesLure() applies, in a keeper's words, so a curious player can act
// on it. No marker, no direction: they still have to find the water.
const wchar_t *keeperTip(const World &w,const Creature &npc) {
    if(npc.m_entityData.classType!=ClassItemVendor || npc.m_entityData.race!=RaceHumanFemale)return nullptr;
    static const char *keepers[]={"Nell Reed","Orla Rush","Miri Fen","Sela Pike","Una Wick","Tilda Rill"};
    int who=-1;
    for(int i=0;i<6;++i) if(std::strncmp(npc.m_entityData.name,keepers[i],sizeof(npc.m_entityData.name))==0) who=i;
    if(who<0)return nullptr;
    static const wchar_t *tips[]={
        L"Storm fish live in the high mountain tarns. They only rise while it thunders.",
        L"Lantern koi rise in lamp-lit water in town, but only after dark.",
        L"Down in the cave lakes, use glow paste and cast deep. Reel in a little now and then. They listen.",
        L"Out past the shore, the big ones only bite from a drifting boat over deep water.",
        L"When ice covers the water, cut a hole. The perch wait right under it.",
        L"They say sky fish circle the floating isles. Glide low over them with your glider.",
        L"Walk softly on the bank. Fish feel heavy steps and scatter.",
        L"On a night when the Veil is over the world, watch the lamp-lit koi. Not all of them are from this side."
    };
    const auto local=sky::at(w.m_generationSeed,w.m_day,w.m_time);
    const auto &bank=npc.m_entityData.position;
    if(stormAt(local,w.m_generationSeed,int(bank[0]),int(bank[1])))
        return L"Hear that? This is when I would take my rod up to a mountain tarn.";
    if(local.minute>=17*60 && local.minute<20*60)
        return L"Keep a little bait for the lamps in town. Watch the fountain after dark.";
    if((unsigned(w.m_day)+unsigned(who))%5u==0)
        return L"I keep one fish for the walk home. Set it beside a camp kettle and cook it there.";
    return tips[(unsigned(w.m_day)+unsigned(who)*3u+unsigned(local.minute/360))%8u];
}

bool showingTackle(const Creature &p) {
    return (p.m_rodCue.flags&(ShowingRod|ShowingNet)) && p.m_entityData.hp>0 && GetTickCount64()-p.m_rodSeen<1800;
}
bool showingRod(const Creature &p) {
    return (p.m_rodCue.flags&ShowingRod) && showingTackle(p);
}
void receiveRod(Creature &p,const RodCue &cue) {
    p.m_rodCue=cue;
    p.m_rodSeen=GetTickCount64();
}
Vec castAim(World &w,const Creature &player,const Pos &camera,const Vec &ray) {
    const auto &e=player.m_entityData;
    if (e.binaryToggles.gliding || (e.equipment.special.id!=ReedRod && e.currentAbility!=AbilitySailBoat)) return ray;
    const float reach=e.equipment.special.id==ReedRod?40.f:30.f;
    auto sample=[&](const Pos &spot) {
        const auto &cell=w.getBlock(spot[0],spot[1],spot[2],nullptr);
        if (cell.blockType()==BlockAir) return ClearRay;
        return cell.blockType()==BlockWater || fishingIce(cell)?CastSurface:SolidRay;
    };
    Vec direction=ray;
    for(int i=0;i<2;++i) {
        const Pos grip=e.position+Pos(castingGrip(direction,e.appearance.size[2]));
        direction=sightedCast(camera,grip,ray,reach,sample);
    }
    return direction;
}

static bool wetReach(World &,const Pos &,const Pos &);
// A shallow connected pool is sufficient. Use a bounded flood at the float, so
// two puddles on opposite sides of a bank cannot count as a single pond.
static void stockCast(World &w,const Pos &at) {
    auto origin=toBlock(at);
    const int z=origin[2];
    std::vector<std::pair<int,int>> pool{{origin[0],origin[1]}};
    const int dirs[][2]={{1,0},{0,1},{-1,0},{0,-1}};
    for(size_t i=0;i<pool.size() && pool.size()<220;++i)for(auto &dir:dirs) {
        int x=pool[i].first+dir[0],y=pool[i].second+dir[1];
        auto next=std::make_pair(x,y);
        if(x<0 || y<0 || x/256!=origin[0]/256 || y/256!=origin[1]/256 || !w.zone(x/256,y/256) || std::find(pool.begin(),pool.end(),next)!=pool.end())continue;
        if(w.getBlock(x,y,z,nullptr).blockType()==BlockWater)pool.push_back(next);
    }
    if(pool.size()<12)return;
    for(auto &entry:w.m_creatures) {
        auto *fish=entry.second;
        if(!fish || fish->m_entityData.hp<=0 || species(*fish)<0 || species(*fish)==Sky)continue;
        const auto pos=fish->m_entityData.position;
        if(distance(pos,at)>21.f)continue;
        const Pos below(at[0],at[1],pos[2]);
        if(wetReach(w,pos,at) || (wetReach(w,pos,below) && wetReach(w,below,at)))return;
    }
    // Only a genuinely empty connected pool gets a late arrival. It
    // enters from the far bank with a clear swim to the lure.
    Pos entry=at;float best=1.45f;
    for(auto &cell:pool){
        Pos spot(Fixed(cell.first)+.5f,Fixed(cell.second)+.5f,Fixed(z)+.48f);
        float d=distance(spot,at);
        if(d>best && d<11.f && wetReach(w,spot,at)){entry=spot;best=d;}
    }
    if(best<=1.45f)return;
    auto *zone=w.zone(origin[0]/256,origin[1]/256);
    if(!zone)return;
    // Append after generated slots. Reuse spent local slots, never renumber
    // the existing school, since landings are receipted by zone and slot.
    constexpr unsigned long long tag=0x6d51000000000000ULL;
    Spawn *slot=nullptr;
    for(auto *s:zone->m_spawns)if(s && (static_cast<unsigned long long>(s->creatureId)>>48)==(tag>>48)) {
        if(w.creatureByID(s->creatureId))continue;
        if(s->respawnTimeRemaining<=0 && distance(s->position,at)<18.f && wetReach(w,s->position,at))return;
        if(!slot)slot=s;
    }
    if(!slot) {
        slot=new Spawn;
        slot->creatureId=static_cast<long long>(tag | ((static_cast<unsigned long long>(origin[0]/256)&65535)<<32) |
            ((static_cast<unsigned long long>(origin[1]/256)&65535)<<16) | (zone->m_spawns.size()&65535));
        slot->race=races[Perch];slot->level=1;slot->spawnRadius=70.f;
        slot->hostilityType=HostilityFriendlyNpc;slot->questZone={int(Shore),0,FishTag|int(Perch)};
        slot->setName(names[Perch]);slot->m_behavior=new School;
        fillAppearance(slot->race,slot->appearance,nullptr);w.equip(slot,false);
        zone->m_spawns.push_back(slot);
    }
    slot->respawnTimeRemaining=0;slot->deathDay=-1;
    slot->position=entry;
}
void input(World &w,Creature &player,const Interaction &e,ServerUpdates &out,std::set<Zone*> &changed) {
    if(w.m_client || !w.m_hasMarketWard || player.m_entityData.hostilityType!=HostilityPlayer ||
       player.m_entityData.hp<=0 || e.pickupKey>KeepLanding) return;
    Vec aim(e.position);
    const float norm=aim.squaredLength();
    if(norm<950000.f || norm>1050000.f) return;
    aim.normalize();
    auto &l=player.m_line;
    if(!tackle_menu::accepts(e.homeRevision,l.active,l.net))return;
    if(e.pickupKey==MeasureRelease || e.pickupKey==KeepLanding) {
        if(e.homeRevision!=tackle_menu::OnLine || !l.active || l.net || !l.hooked || e.item.modifier!=fishMark(l.hooked))return;
        l.measureRelease=e.pickupKey==MeasureRelease;broadcastRod(w,player,out);return;
    }
    if(e.pickupKey==Cut) {
        auto *fish=l.hooked?w.creatureByID(l.hooked):nullptr;
        const bool ours=fish && fish->m_fishingOwner==player.m_id;
        if(l.active)release(w,player,out);
        if(ours)if(auto *school=schoolOf(*fish))school->miss(*fish,player.m_entityData.position);
        return;
    }
    if(l.hooked && !l.net && e.pickupKey==Feed) {
        l.command=Feed;l.commandMs=l.cooldown=0;return;
    }
    if(l.cooldown>0) return;
    l.cooldown=l.hooked && !l.net?30:140;
    if(l.active) {
        l.command=Command(e.pickupKey); l.commandMs=l.hooked && !l.net?102:e.homeRevision==tackle_menu::OnLine?320:275; l.rod=aim[2]; l.aim=aim;
        if (l.biting && e.pickupKey==Pull && (l.net || l.age>l.biteAt+StrikeAfterMs) && l.age<=l.biteAt+(l.net?1350:StrikeWindowMs+int(skill_tree::fx(player,skill_tree::FxFishWindow)))) {
            auto *fish=w.creatureByID(l.biting);
            const School *school=fish?schoolOf(*fish):nullptr;
            const bool ours=fish && fish->m_fishingOwner==player.m_id;
            if (ours && (!school || !school->wary()) && fish->m_entityData.hp>0 &&
                (l.net || w.inRange(fish->m_entityData.position,l.lure,false,2.5f))) {
                l.hooked=fish->m_id; fish->m_fishingOwner=player.m_id;
                l.fight.line=distance(player.m_entityData.position,fish->m_entityData.position)+.9f;
                l.biteAt=l.age;
                if(!l.net){l.fight.strain=.32f;l.fight.stamina=.72f;l.fight.overload=0;l.commandMs=0;l.cooldown=0;}
                observeLine(w,player,"hooked");
                sound(out,l.lure,l.net?field_sound::WingNet:SoundWaterSplash01,.42f);
            } else if(ours) {
                fish->m_fishingOwner=0;
                if(auto *shoal=schoolOf(*fish))shoal->miss(*fish,l.lure);
            }
            l.biting=0;
        }
        return;
    }
    if(e.pickupKey!=Pull) return;
    Pos hand=player.m_entityData.position;
    const bool glide=netFlight(player);
    const auto &gear=player.m_entityData.equipment;
    const bool longRod=gear.special.category==ItemCategorySpecial && gear.special.id==ReedRod;
    const bool boat=gear.special.category==ItemCategorySpecial && gear.special.id==SpecialItemBoat &&
        player.m_entityData.currentAbility==AbilitySailBoat;
    if (!longRod && !glide && !boat) return;
    if((e.homeRevision==tackle_menu::OnWater && !boat) || (e.homeRevision==tackle_menu::OnShore && !longRod))return;
    const int rig=(e.homeRevision==tackle_menu::OnWater || e.homeRevision==tackle_menu::OnShore)?int(e.unused12a)-1:0;
    if(rig<0 || rig>3)return;
    if(e.homeRevision==tackle_menu::OnWing) {
        const unsigned long long id=(static_cast<unsigned long long>(unsigned(e.item.formulaCategory))<<32)|e.item.modifier;
        if(!glide || !tackle_menu::skyInReach(w,player,w.creatureByID(static_cast<long long>(id))))return;
    }
    LooseTackle glow,braid;
    if(rig&tackle_menu::Glow){glow=glowBait(w,player);if(!glow.zone)return;}
    if(rig&tackle_menu::Braid){braid=nearestTackle(w,player,MaterialItemFiber);if(!braid.zone)return;}
    if(glide) {
        const Vec reach=netReach(aim,false,0.f);
        hand+=Pos(0,0,.4f);
        for(int i=1;i<=8;++i) {
            const Pos sample=hand+Pos(reach*(i/8.f));
            if(w.getBlock(sample[0],sample[1],sample[2],nullptr).blockType()!=BlockAir) return;
        }
        l.active=l.net=true; l.lure=hand+Pos(reach); l.aim=aim; l.fight.line=reach.length();
        observeLine(w,player,"cast"); broadcastRod(w,player,out);
        sound(out,l.lure,SoundSwingSlow,.25f);
        return;
    }
    hand+=Pos(castingGrip(aim,player.m_entityData.appearance.size[2]));
    for(float range=.5f;range<=(longRod?40.f:30.f);range+=.25f) {
        const Pos spot=hand+Pos(aim*range);
        const auto cell=toBlock(spot);
        const int x=cell[0],y=cell[1],z=cell[2];
        Zone *zone=w.zone(x/256,y/256);
        if(!zone) return;
        const auto block=w.getBlock(x,y,z,zone);
        const bool cutting=fishingIce(block);
        bool ice=cutting;
        Zone::CubeChange change{};
        int openingZ=z;
        if(ice) {
            if(distance(hand,spot)>8 || w.getBlock(x,y,z-1,zone).blockType()!=BlockWater) return;
            change.day=w.m_day;change.position={x,y,z};change.block=waterCube;
        } else if(block.isSolid()) return;
        if(!ice && block.blockType()!=BlockWater) continue;
        if(!ice) {
            const int offsets[][2]={{-1,0},{1,0},{0,-1},{0,1}};
            for(int rimZ=z+1;rimZ>=z && !ice;--rimZ) {
                for(const auto &offset:offsets) {
                    if(!fishingIce(w.getBlock(x+offset[0],y+offset[1],rimZ,nullptr))) continue;
                    if(w.getBlock(x,y,rimZ,zone).blockType()!=BlockWater ||
                       w.getBlock(x,y,rimZ+1,zone).blockType()!=BlockAir) continue;
                    ice=true;openingZ=rimZ;break;
                }
            }
        }
        if(!commitRig(w,glow,braid,cutting?zone:nullptr,change,changed))return;
        if(cutting) {
            out.blocks.push_back(change);
            const Pos impact(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)+1.05f);
            ServerUpdates::ParticlePacket chips;
            chips.position=impact; chips.acceleration={0.f,0.f,3.2f}; chips.spread=1.35f;
            chips.color={.73f,.85f,.98f,1.f}; chips.size=.12f; chips.count=7; chips.type=ParticleLitCube;
            out.particles.push_back(chips);
            sound(out,impact,field_sound::IceFace,.44f);
        }
        if(ice) player.m_iceOpening={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(openingZ)+.5f};
        l.active=true; l.aim=aim; l.rod=aim[2]; l.ice=ice; l.lure=spot; l.fight.line=float(range)+1.f;
            l.luminous=bool(glow.zone);l.braided=bool(braid.zone);l.longRod=longRod;
        broadcastRod(w,player,out);
        observeLine(w,player,"cast");
        ripple(w,out,spot,.95f,true); sound(out,spot,SoundStepWater,.24f);
        return;
    }
}

struct CastStep {
    Creature *owner;
    float seconds=0;
    bool pulling=false,swept=false;
    Pos from{0,0,0};
    int cover=-1; // structure features around the lure, counted once per step
};
static void advanceLine(World &w,CastStep &cast,int elapsed,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &p=*cast.owner;
    auto &l=p.m_line;
    l.cooldown=(std::max)(0,l.cooldown-elapsed);
    if(!l.active) return;
    if(l.net && l.age==0 && netFlight(p)) {
        cast.from=p.m_entityData.position+Pos(0,0,.4f);cast.swept=true;
    }
    l.age+=elapsed; l.clock+=elapsed;
    const auto &gear=p.m_entityData.equipment.special;
    const bool equippedRod=gear.category==ItemCategorySpecial && gear.id==ReedRod;
    const bool afloat=gear.category==ItemCategorySpecial && gear.id==SpecialItemBoat &&
        p.m_entityData.currentAbility==AbilitySailBoat;
    if(!l.net && !(l.longRod?equippedRod:afloat)) {release(w,p,out);return;}
    if(p.m_entityData.hp<=0 || l.age>150000 || (!l.hooked && distance(p.m_entityData.position,l.lure)>44.f)) {
        release(w,p,out); return;
    }
    if(l.clock<(l.net?65:l.hooked?34:160)) return;
    const float step=(std::min)(.4f,l.clock*.001f);
    const bool pulling=l.commandMs>0 && l.command==Pull;
    const bool feeding=l.commandMs>0 && l.command==Feed;
    cast.seconds=step;cast.pulling=pulling;
    l.commandMs=(std::max)(0,l.commandMs-l.clock); l.clock=0;
    const bool glide=netFlight(p);
    const Pos hand=p.m_entityData.position+(l.net?Pos(0,0,.4f):Pos(castingGrip(l.aim,p.m_entityData.appearance.size[2])));
    RodCue pullPose=p.m_rodCue;
    pullPose.age=l.age; pullPose.aim=l.aim; pullPose.strain=l.fight.strain;
    const Pos rod=hand+Pos(rodShape(Vec(0,0,0),pullPose).tip);
    const bool gathered=l.net && (l.biting || l.hooked);
    const bool onBank=(p.m_entityData.flags&(1<<CreatureFlagOnGround))!=0;
    if(l.net && !glide && !(gathered && onBank && netGear(p))) { release(w,p,out); return; }
    if(l.net && l.hooked) {
        auto *fish=w.creatureByID(l.hooked);
        if(!fish || fish->m_entityData.hp<=0 || fish->m_fishingOwner!=p.m_id) { release(w,p,out);return; }
        // A second pull closes the mouth of the trailing basket. During the
        // short haul the real fish moves with the glider, subject to clearance.
        const float tuck=netTuck(l.age-l.biteAt);
        const Pos target=hand+Pos(onBank?bearing(l.aim)*(.65f+.4f*(1.f-tuck))+Vec(0,0,.12f):
                                            netReach(l.aim,false,tuck))+
            Pos(Vec(-l.aim[1],l.aim[0],0.f)*((onBank?0.f:.48f)*(1.f-tuck)*
                std::sin(float(l.age-l.biteAt)*.013f)));
        const Vec toward(target-fish->m_entityData.position);
        const float d=toward.length();
        if(d>7.5f || (d>.01f && !swim(w,*fish,toward*(std::min)(1.f,step*22.f/d)))) {
            release(w,p,out);return;
        }
        l.lure=fish->m_entityData.position; l.fight.stamina=1.f-tuck;
        l.fight.line=distance(hand,l.lure);
        if(tuck>=1.f && l.fight.line<2.2f && finishedCatch(w,p,*fish,Sky,changed,out)) {
            observeLine(w,p,"landed");sound(out,hand,SoundDropItem,.36f);release(w,p,out);return;
        }
        observeLine(w,p,"net-closing");broadcastRod(w,p,out);return;
    }
    if(!l.hooked) {
        const Pos beforeMoving=l.lure;
        if(l.net) {
            const Pos previous=l.lure;
            const Pos target=hand+Pos(onBank?bearing(l.aim)*1.05f+Vec(0,0,.12f):netReach(l.aim,feeding,0.f));
            if(!clearSweep(w,previous,target)) {release(w,p,out);return;}
            l.lure=target;l.fight.line=distance(hand,target);
            if(glide && !cast.swept) {cast.from=previous;cast.swept=true;}
            if(l.biting) {
                auto *fish=w.creatureByID(l.biting);
                if(!fish || fish->m_entityData.hp<=0 || fish->m_fishingOwner!=p.m_id) {release(w,p,out);return;}
                // The fish has crossed the willow rim. It flutters in the
                // trailing basket briefly, giving the pilot time to draw it shut.
                if(l.age-l.biteAt>1350) {
                    fish->m_fishingOwner=0;
                    if(auto *school=schoolOf(*fish))school->miss(*fish,target);
                    l.biting=0;l.biteAt=l.age+200;
                    if(!glide) {release(w,p,out);return;}
                } else {
                    const Pos pocket=target+Pos(bearing(l.aim)*-.46f+Vec(0,0,-.14f));
                    const Vec offset(pocket-fish->m_entityData.position);
                    const float distance=offset.length();
                    if(distance>8.f || (distance>.04f && !swim(w,*fish,offset*(std::min)(1.f,step*25.f/distance)))) {
                        release(w,p,out);return;
                    }
                }
            }
        } else if(feeding) {
            const Pos down=l.lure+Pos(Vec(0,0,-2.4f*step));
            if(water(w,down) || glide) { l.lure=down; l.depth+=2.4f*step; }
        } else if(pulling) {
            Vec toward(rod-l.lure);
            if(toward.squaredLength()<4.f || distance(hand,l.lure)<2.3f) { release(w,p,out); return; }
            toward.normalize();
            const float travel=step*6.5f;
            const Pos next=l.lure+Pos(toward*travel);
            const Pos surface(next[0],next[1],l.lure[2]);
            if(water(w,next)||glide) { l.lure=next; l.depth=(std::max)(0.f,l.depth-toward[2]*travel); }
            else if(water(w,surface))l.lure=surface;
            else {release(w,p,out);return;}
            l.fight.line=distance(rod,l.lure);
        }
        if(!l.net && !l.ice && !l.biting && !pulling && !feeding) {
            const auto current=w.riverCurrent(l.lure);
            const Pos next=l.lure+Pos(Vec(current[0],current[1],0.f)*(.72f*step));
            if(distance(rod,next)<40.f && water(w,next)) l.lure=next;
        }
        if(!l.net && (pulling || feeding) && l.age>=l.nextReelSound && distance(l.lure,beforeMoving)>.10f) {
            sound(out,hand,field_sound::Ratchet,feeding?.11f:.17f);
            l.nextReelSound=l.age+(feeding?660:470);
        }
        if(!l.net && l.biting && l.age>l.biteAt+StrikeWindowMs+int(skill_tree::fx(p,skill_tree::FxFishWindow))) {
            if(auto *fish=w.creatureByID(l.biting);fish && fish->m_fishingOwner==p.m_id) {
                fish->m_fishingOwner=0;
                if(auto *school=schoolOf(*fish)) school->miss(*fish,l.lure);
            }
            l.biting=0;l.biteAt=l.age+3000;
        }
        // A real bite belongs to one mouth and one cork. Until it slips or the
        // angler strikes, other casts cannot steer the fish or signal its bite.
        if(l.biting) {
            auto *biting=w.creatureByID(l.biting);
            if(!biting || biting->m_entityData.hp<=0 || biting->m_fishingOwner!=p.m_id)l.biting=0;
        }
    } else {
        Creature *fish=w.creatureByID(l.hooked);
        if(!fish || fish->m_entityData.hp<=0 || fish->m_fishingOwner!=p.m_id) { release(w,p,out); return; }
        int kind=species(*fish);
        if(kind<0) { release(w,p,out); return; }
        const bool giant=kind==Leviathan || (kind==Lantern && spectralNight(w));
        // The ice itself carries no line. Reel through the actual opening, with
        // room for the submerged body below the narrow surface cell.
        const Pos landing=l.ice?p.m_iceOpening+Pos(Vec(0,0,-1.25f)):rod;
        Vec toward(landing-fish->m_entityData.position);
        const float d=std::sqrt(toward.squaredLength());
        if(d>.01f) toward.normalize();
        const auto &run=runs[kind];
        const float phase=l.age*.001f*run.fightBeat+float(fish->m_id&7);
        const auto stroke=runStroke(kind,phase);
        const float surge=stroke.pull*l.fight.stamina;
        Vec sideways(-toward[1],toward[0],0.f);
        const float sign=stroke.side;
        const float priorLine=l.fight.line;
        const bool tracking=track(l.fight,l.age-l.biteAt,step,kind,unsigned(l.hooked)^unsigned(l.biteAt),pulling,l.braided,giant);
        const bool landed=l.fight.stamina<=0.f;
        if(l.fight.stamina>=1.f || d>(l.braided?50.f:44.f)) { observeLine(w,p,"line-broke"); ripple(w,out,fish->m_entityData.position,1.15f,true); sound(out,rod,field_sound::BrokenThread,.37f);
            // The fish that parted the line bolts and stays shy for a while.
            const Pos parted=l.lure; release(w,p,out);
            if(auto *school=schoolOf(*fish)) school->miss(*fish,parted);
            return; }
        if(tracking && l.age>=l.nextReelSound && l.fight.line<priorLine) {
            sound(out,hand,field_sound::Ratchet,.14f);l.nextReelSound=l.age+540;
            if(giant && glade::has(p,glade::Reel))sound(out,hand,SoundCraft,.18f);
        }
        if(landed)l.fight.line=std::max(1.35f,l.fight.line-step*22);
        const float inward=landed?std::min(22.f,d/step):tracking?std::min(d/step,5.f):.15f;
        Vec movement=(toward*(inward-surge*2.f)+sideways*(sign*surge*run.crossing))*step;
        // Species that sound below the angler spend their strongest pull on
        // depth. swim() still sweeps the complete hull across the real cells.
        movement[2]+=run.dive*surge*step*(pulling?.55f:1.f);
        const int now=l.age,prior=now-int(step*1000.f);
        if(giant && now/2400!=prior/2400 && surge>.55f) {
            Pos surface=fish->m_entityData.position;
            if(surfaceRipple(w,surface) && float(surface[2]-fish->m_entityData.position[2])<3.f) {
                ripple(w,out,fish->m_entityData.position,1.8f,true,3.f);
                sound(out,surface,field_sound::Wake,.42f);
            }
        }
        if(!swim(w,*fish,movement)) {
            const Vec flat(movement[0],movement[1],0);
            if(!swim(w,*fish,flat)) {
                // Slide along a quay rather than burrow through a narrow side.
                if(!swim(w,*fish,Vec(flat[0],0,0))) swim(w,*fish,Vec(0,flat[1],0));
                // A stepped bed can require a short rise; under an ice shelf the
                // same swept check rejects the cap. Never snap onto its surface.
                if((pulling || landed) && movement[2]>0) swim(w,*fish,Vec(0,0,(std::min)(movement[2],step*.9f)));
            }
        }
        l.lure=fish->m_entityData.position;
        const bool landingReady=l.ice?distance(l.lure,landing)<1.55f && distance(hand,p.m_iceOpening)<9.f:
            withinLandingReach(Vec(rod-l.lure),l.fight.line,l.longRod) ||
            // A spent fish under the angler's own bank is lifted out from the hand, even where
            // the tip stands too high over the water for the tip test above.
            (distance(hand,l.lure)<4.6f && float(hand[2]-l.lure[2])>-1.f);
        if(landed && (landingReady || (l.fight.line<=1.36f && d<12.f)) && landingPath(w,hand,rod,l.lure,l.ice?&p.m_iceOpening:nullptr)) {
            if(l.measureRelease && letFishSwim(w,p,*fish,kind,out))return;
            if(!l.measureRelease && finishedCatch(w,p,*fish,kind,changed,out)) {
                observeLine(w,p,"landed");
                ripple(w,out,l.lure,1.32f,true); sound(out,hand,SoundDrop,.4f); release(w,p,out); return;
            }
        }
    }
    if(l.net) {
        observeLine(w,p,l.biting?"mesh-tug":"net-in-air");
        broadcastRod(w,p,out);return;
    }
    // A two-colour cork sits at its waterline even while bait sinks below.
    Pos cork=l.lure;
    const bool showingCork=!l.hooked && surfaceRipple(w,cork);
    if (showingCork) {
        cork[2]+=Fixed(l.biting?-.20f:.05f);
    }
    observeLine(w,p,l.hooked?"fighting":l.biting?"float-dipped":"waiting",showingCork?&cork:nullptr);
    broadcastRod(w,p,out);
}
#include "SharedCasts.inl"
} }

namespace cube { namespace tackle_menu {
int stock(World &w,Creature &p) {
    return (angling::glowBait(w,p).zone?Glow:0)|(angling::nearestTackle(w,p,MaterialItemFiber).zone?Braid:0);
}
bool skyInReach(World &w,Creature &p,const Creature *fish) {
    return angling::netFlight(p) && fish && fish->m_entityData.hp>0 && !fish->m_fishingOwner &&
        angling::schoolKind(fish->m_entityData.questZone[2])==angling::Sky &&
        w.interactionLine(p.sightPosition(),fish->m_entityData.position,22.f);
}
long long skyTarget(World &w,Creature &p) {
    if(!angling::netFlight(p))return 0;
    long long best=0;float distance=22.f*22.f;
    for(const auto &entry:w.m_creatures) {
        const auto *fish=entry.second;
        if(!fish || angling::schoolKind(fish->m_entityData.questZone[2])!=angling::Sky)continue;
        const auto delta=plasma::Vector<3,float>(fish->m_entityData.position-p.m_entityData.position);
        const float d=delta.squaredLength();
        if(d>distance || (best && d==distance && fish->m_id>=best) || !skyInReach(w,p,fish))continue;
        best=fish->m_id;distance=d;
    }
    return best;
}
Place place(const World &w,const Creature &p,bool shore,bool sky) {
    const auto &e=p.m_entityData;const auto &tool=e.equipment.special;
    if(!w.m_hasMarketWard || e.hp<=0 || e.stunTime>0 || tool.category!=ItemCategorySpecial)return Away;
    const bool boat=tool.id==SpecialItemBoat && e.currentAbility==AbilitySailBoat;
    if(angling::showingTackle(p)) {
        if(p.m_rodCue.flags&angling::ShowingNet)
            return tool.id==SpecialItemHangGlider && e.binaryToggles.gliding?Net:Away;
        return boat || tool.id==angling::ReedRod?Line:Away;
    }
    return boat?Boat:shore && tool.id==angling::ReedRod?Shore:sky && angling::netFlight(p)?Wing:Away;
}
bool canLower(World &w,const Creature &p) {
    const auto &e=p.m_entityData;
    return place(w,p)==Boat && !e.binaryToggles.moored && e.velocity[0]*e.velocity[0]+e.velocity[1]*e.velocity[1]<1.6f &&
           angling::anchorDrop(w,e.position)>0;
}
bool anchor(World &w,Creature &p,bool lower) {
    auto &e=p.m_entityData;
    if(place(w,p)!=Boat || (lower?!canLower(w,p):!e.binaryToggles.moored))return false;
    e.setToggles(1<<CreatureToggleMoored,lower);return true;
}
bool accepts(int revision,bool active,bool net) {
    if(revision==OnWater || revision==OnShore || revision==OnWing)return !active;
    if(revision==OnLine)return active && !net;
    if(revision==InNet)return active && net;
    return revision==0;
}
} }
