#include "cube/CaravanEscort.h"
#include "cube/RaidPost.h"
#include "cube/WollayEcology.h"
#include "cube/TravelSnow.h"
#include "cube/LivingCompanions.h"
#include "cube/WildCompanion.h"
#include "cube/TravelingCanvas.h"
#include "cube/MimicTells.h"
#include "cube/DepthMimicMusic.h"
#include "Nova.h"
#include "cube/ItemIds.h"
#include "cube/MeadowFeeding.h"
#include "cube/FoodWeb.h"
#include "cube/BeaconBoundary.h"
#include "cube/DungeonBossRuntime.h"
#include "cube/WollayCaves.h"
#include "cube/WollaySky.h"
#include "cube/WollayMarket.h"
#include "cube/WollayLandGeneration.h"
#include "cube/WollayWard.h"
#include "cube/Behavior.h"
#include "cube/CreatureIds.h"
#include "cube/WalkPathBehavior.h"
#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/CreatureRarity.h"
#include "cube/SpriteIds.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include "cube/BytesIO.h"
#include "cube/FoeTelegraph.h"
#include "cube/TownDepths.h"
#include "cube/StatCurves.h"
#include "cube/WildStories.h"
#include "cube/FoeSpawns.h" // 2.2.222: night groups leave out of sight (RoadAmbush.inl)
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <unordered_map>

namespace cube { namespace ecology {
namespace {
using Pos=plasma::Vector<3,Fixed>;
using Vec=plasma::Vector<3,float>;
using Color=plasma::Vector<4,float>;
float distance(const Pos &a,const Pos &b) { return Vec(a-b).squaredLength(); }
const char *names[]={"","Hill Hare","Hill Wolf","Boundary Ranger","Fen Raider","Grove Fawn","Listening Rook",
    "Quiet Camp","Cold Arch","Old Pollard","Wayside Peddler","Crofters' Rest","Brass-bound Strongbox","","",
    "Gilded Hoard","Worn Stairway"};
const char *maws[]={"Canvas Maw","Lintel Maw","Hollow Pollard","Toll Collector","Walking Croft","Giltjaw Coffer",
    "Hoard Maw","Stair Maw"};
int races[]={0,RaceBunny,RaceWolf,RaceElfFemale,RaceGnoll,RaceHorse,RaceCrow,RaceTroll,RaceGolem,
    RacePlantCreature,RaceGnoll,RaceTroll,RaceBiter,0,0,RaceBiter,RaceGolem};
std::string key(const Zone &z) { return "nova/ecology/v1/"+std::to_string(z.m_position[0])+"_"+std::to_string(z.m_position[1]); }
bool readSite(World &w,Zone &z) {
    auto &a=z.m_ecology;
    if (a.loaded || !a.available) return a.loaded;
    if (!w.m_database.isOpen()) return false;
    unsigned char *raw=nullptr; int size=0;
    if (!w.m_database.read(key(z),raw,size)) {
        Memory m; m.born=w.m_day;
        if (!w.m_database.insertIfMissing(key(z),reinterpret_cast<const char*>(&m),sizeof(m)) ||
            !w.m_database.read(key(z),raw,size)) return false;
    }
    std::unique_ptr<unsigned char[]> data(raw);
    if (size!=sizeof(Memory)) { a.available=false; return false; }
    Memory m; std::memcpy(&m,raw,sizeof(m));
    if (!valid(m)) { a.available=false; return false; }
    a.book=m; a.loaded=true; return true;
}
bool writeSite(World &w,Zone &z,const Memory &m) {
    if (!w.m_database.write(key(z),reinterpret_cast<const char*>(&m),sizeof(m))) return false;
    z.m_ecology.book=m; return true;
}
class Stay final:public Behavior {
public:
    Behavior *clone() override { return new Stay; }
    bool Update(Creature *,World *,int,ServerUpdates *) override { return true; }
};
int ground(World &w,Zone &z,int x,int y) {
    const auto &f=z.m_fields[(y&255)*256+(x&255)];
    int h=(std::min)(f.m_groundZ+18,f.m_baseZ+f.m_size-1);
    for (;h>=f.m_baseZ;--h) {
        int t=w.getBlock(x,y,h,&z).blockType();
        if (t!=BlockAir && t!=BlockLeaves && t!=BlockWater && t!=BlockTree) return h+1;
    }
    return -10000;
}
// A campsite, stall or cottage must have enough level soil to hold its whole
// silhouette. At least one walkable approach lets a suspicious traveler circle it.
int woodlandFoot(World &w, Zone &zone, int x, int y) {
    const int foot=ground(w,zone,x,y);
    if(foot<1)return -1;
    const Block soil=w.getBlock(x,y,foot-1,&zone);
    const int kind=soil.blockType();
    if(soil.isInterior() || (kind!=BlockGrass && kind!=BlockGround && kind!=BlockSand &&
        kind!=BlockSnow && kind!=BlockRock))return -1;
    for(int z=foot;z<foot+3;++z)if(w.getBlock(x,y,z,&zone).blockType()!=BlockAir)return -1;
    return foot;
}
bool woodlandPitch(World &w,Zone &zone,Role role,int &x,int &y,int &height) {
    const int radius=role==HouseJaw?3:role==CampJaw?2:1;
    const auto *record=w.getRecord(x/BlocksPerSceneryRecord,y/BlocksPerSceneryRecord);
    int walls=0,centerX=0,centerY=0;
    if(record && record->kind==Region::Record::SceneryCity) {
        centerX=int(record->center[0]);centerY=int(record->center[1]);
        walls=wollay::townPlan(record->seed,centerX,centerY,record->radius).extent+16;
    }
    const int directions[][2]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1}};
    // Reuse the familiar site whenever it works. The fixed outward search also
    // preserves the original spawn ID across host restart and guest arrival.
    for(int ring=0;ring<=16;++ring)for(int side=0;side<(ring?8:1);++side) {
        const int bx=x+directions[side][0]*ring*4,by=y+directions[side][1]*ring*4;
        if(walls && (std::max)(std::abs(bx-centerX),std::abs(by-centerY))<=walls)continue;
        const int foot=woodlandFoot(w,zone,bx,by);
        if(foot<1)continue;
        bool fits=true;
        for(int dx=-radius;dx<=radius && fits;++dx)for(int dy=-radius;dy<=radius;++dy) {
            const int support=woodlandFoot(w,zone,bx+dx,by+dy);
            if(support<foot-1 || support>foot) {fits=false; break;}
        }
        if(!fits)continue;
        for(const auto &direction:directions) {
            int previous=foot,step=1;
            for(;step<=10;++step) {
                const int next=woodlandFoot(w,zone,bx+step*direction[0],by+step*direction[1]);
                if(next<1 || std::abs(next-previous)>1 || std::abs(foot-next)>4)break;
                previous=next;
            }
            if(step>10) {x=bx;y=by;height=foot;return true;}
        }
    }
    return false;
}
// 2.2.39: the wayside peddler keeps to a lonely road. The nearest country road in its zone (a road
// block under open sky, outside any town plan, which woodlandPitch keeps clear of), and a pitch a few
// paces off its edge with the counter turned toward the road. False: no road near enough.
bool roadside(World &w,Zone &zone,int &x,int &y,int &roadX,int &roadY) {
    const int baseX=zone.m_position[0]*256,baseY=zone.m_position[1]*256;
    long long best=-1;
    for(int dy=-72;dy<=72;dy+=3)for(int dx=-72;dx<=72;dx+=3) {
        const int bx=x+dx,by=y+dy;
        if(bx<baseX+8 || by<baseY+8 || bx>baseX+247 || by>baseY+247)continue;
        const long long d=1ll*dx*dx+1ll*dy*dy;
        if(best>=0 && d>=best)continue;
        const int foot=ground(w,zone,bx,by);
        if(foot<1 || w.getBlock(bx,by,foot-1,&zone).blockType()!=BlockRoad)continue;
        best=d;roadX=bx;roadY=by;
    }
    if(best<0)return false;
    const int directions[][2]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1}};
    const unsigned turn=wollay::landHash(w.m_generationSeed^0x70656464u,roadX,roadY);
    for(int n=0;n<8;++n) {
        const auto &d=directions[(turn+unsigned(n))%8u];
        const int px=roadX+d[0]*5,py=roadY+d[1]*5;
        if(px<baseX+4 || py<baseY+4 || px>baseX+251 || py>baseY+251)continue;
        bool clear=woodlandFoot(w,zone,px,py)>0;
        for(int u=-2;u<=2 && clear;++u)for(int v=-2;v<=2;++v) {
            const int f=ground(w,zone,px+u,py+v);
            if(f>0 && w.getBlock(px+u,py+v,f-1,&zone).blockType()==BlockRoad) {clear=false;break;}
        }
        if(clear) {x=px;y=py;return true;}
    }
    return false;
}
void add(Zone &z,Role r,int x,int y,int h,int level) {
    auto *s=new Spawn;
    s->race=races[r]; s->position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h)};
    s->hostilityType=(r==Raider || r==Wolf || r==Fawn)?HostilityEnemy:HostilityFriendlyNpc;
    s->level=(std::max)(1,level); s->spawnRadius=88; s->questZone={z.m_position[0],z.m_position[1],tag(r,Quiet)};
    s->setName(names[r]); s->m_behavior=new Stay;
    z.m_spawns.push_back(s); ++z.m_ecology.count;
}
void walk(World &w,Creature &c,Pos goal,ServerUpdates &out) {
    if (distance(c.m_entityData.origin,goal)>36.f*36.f) goal=c.m_entityData.origin;
    if (distance(c.m_entityData.position,goal)<2.f) { c.clearPath(); c.m_entityData.acceleration={0,0,0}; return; }
    if (!c.m_path.empty() && distance(c.m_pathGoal,goal)>12.f) c.clearPath();
    WalkPathBehavior mover(1.25f); mover.m_timer=0; mover.m_path.push_back(goal); mover.Update(&c,&w,500,&out);
}
void halt(Creature &c) { c.clearPath(); c.m_entityData.acceleration={0,0,0}; }
Pos away(const Creature &c,const Pos &from,float reach) {
    Vec d(c.m_entityData.position-from); d[2]=0; float len=std::sqrt(d.squaredLength());
    return c.m_entityData.position+Pos(len>.05f?d*(reach/len):Vec(reach,0,0));
}
void strike(World &w,Creature &actor,Creature &victim,ServerUpdates &out,std::set<Zone *> &changed) {
    const unsigned now=static_cast<unsigned>(w.getClock());
    const Role species=role(actor.m_entityData.questZone[2]);
    const bool wolf=species==Wolf;
    auto &body=actor.m_entityData;
    const float reach=wolf?2.75f:3.25f;
    const bool exposed=victim.m_entityData.hp>0 && w.inRange(body.position,victim.m_entityData.position,true,reach);
    if(actor.m_woodlandOpponent) {
        const auto elapsed=now-actor.m_woodlandStarted;
        if(elapsed<2400u) {
            if(!actor.m_woodlandReleased && elapsed>=450u) {
                actor.m_woodlandReleased=true;
                if(actor.m_woodlandOpponent==victim.m_id && elapsed<1250u && exposed && body.stunTime<=0) {
                    auto impulse=Vec(victim.m_entityData.position-body.position);
                    const float length=std::sqrt(impulse.squaredLength());
                    if(length>.01f)impulse/=length;
                    const float force=(std::min)(victim.maxHP()*.12f,(std::max)(1.f,actor.attackPower()*.3f));
                    w.attackCreature(&victim,&actor,force,false,false,0.f,victim.m_entityData.position,
                                     impulse,&out,&changed,false,WildStroke,nullptr,true);
                }
            }
            return;
        }
        actor.m_woodlandOpponent=0;
    }
    if(!exposed) {walk(w,actor,victim.m_entityData.position,out);return;}
    if(body.stunTime>0)return;
    halt(actor);
    const auto offset=Vec(victim.m_entityData.position-body.position);
    if(offset[0]*offset[0]+offset[1]*offset[1]>.001f)
        body.rotation[2]=std::atan2(-offset[0],offset[1])*57.29578f;
    body.currentAbility=wolf?AbilityBite:species==Ranger?AbilityRangerKick:AbilityRightSweep;
    body.timeSinceAbility=0;
    actor.m_woodlandOpponent=victim.m_id;actor.m_woodlandStarted=now;actor.m_woodlandReleased=false;
    ServerUpdates::SoundPacket start{}; start.position=Vec(body.position);
    start.sound=wolf?SoundSwingSlow2:SoundSwing;start.volume=.31f;start.pitch=wolf?.74f:1.06f;
    out.sounds.push_back(start);
}
#include "MimicTells.inl"
bool danger(const Creature &c) {
    auto &e=c.m_entityData;
    return e.velocity.squaredLength()>35.f || (e.currentAbility!=AbilityNone && e.currentAbility!=AbilitySneak &&
        e.currentAbility!=AbilitySit && e.currentAbility!=AbilitySleep && e.currentAbility!=AbilityRidePet);
}
void guise(Creature::Appearance &a,Role r) {
    a.headModel=a.hairModel=a.handsModel=a.feetModel=a.shoulderModel=a.wingsModel=-1;
    const char *models[]={"zzzzz-mimic-tree.cub","zzzzz-mimic-peddler.cub","zzzzz-mimic-cottage.cub","zzzzz-mimic-coffer.cub"};
    const int fallback[]={SpriteFirTree,SpriteOpenCrate,SpriteFrameHouse01,SpriteChestBase02};
    // 2.2.39: the deep hoard keeps the coffer's shell, the false stair the lintel's (drawn larger).
    const Role shellOf=r==VaultJaw?HoardJaw:r==StairJaw?DoorJaw:r;
    a.chestModel=shellOf>=TreeJaw?nova::modelSlot("zz-nova-fieldcraft",models[shellOf-TreeJaw],fallback[shellOf-TreeJaw]):shellOf==CampJaw?
        nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzz-maw-canvas.cub",SpriteTent):
        nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzz-maw-lintel.cub",SpriteGate);
    a.chestScale=r==HouseJaw?.37f:r==TreeJaw?.30f:r==PeddlerJaw?.24f:r==HoardJaw?.15f:r==CampJaw?.35f:
        r==VaultJaw?.22f:r==StairJaw?.38f:.30f;
    a.chestPosition={0,0,0};
    const auto &shape=foldedMaw[mawIndex(r)];
    a.size={shape[0],shape[1],shape[2]};
    // A pair of cold eyes under the flap or lintel gives both disguises away.
    a.tailModel=-1; // The cold eyes are stitched or carved directly into the disguise.
}
// Keep the Alpha four-legged gait. Both front and rear hoof sockets use the same leg.
void meadowBody(Creature::Appearance &a,bool deer,bool grown) {
    const std::string prefix=deer?"meadow-fawn-":"meadow-horse-";
    auto part=[&](const char *name,int fallback) {
        return nova::modelSlot("zz-nova-fieldcraft",prefix+name+".cub",fallback);
    };
    a.chestModel=part("body",a.chestModel);
    a.headModel=part(deer && grown?"hart-head":"head",a.headModel);
    a.handsModel=a.feetModel=part("hoof",a.feetModel);
    a.tailModel=part("tail",a.tailModel);
    // Patch 725 (the player: "Can you shrink the horses a bit and remake the 3d model. They look wonky"): the wild
    // horse is a new sculpt (.nova-work/races/horse725.py: a barrel with withers and a rump, a neck and head
    // with mane, forelock, ears and a blaze, legs with knee, sock and hoof, a hanging tail) drawn at one scale,
    // and stands a seventh smaller: its back is about a traveler's height, where it was a third taller.
    // The places are that script's, in model units. The deer keeps its parts and places.
    if(!deer) {
        const float width=1.55f;
        a.size={width,width*1.42f,width*1.74f};
        a.chestPosition={0,0,2.24f};
        a.headPosition={0,9.6f,8.64f};
        a.handsPosition={2.f,2.3f,-5.36f}; // the walk draws the fore legs 2.1 further forward
        a.feetPosition={2.f,-4.4f,-5.36f};
        a.tailPosition={0,-8.4f,.24f};
        a.chestScale=a.headScale=a.handsScale=a.feetScale=a.tailScale=.8f;
        return;
    }
    const float width=deer?(grown?1.58f:1.16f):1.80f;
    a.size={width,width*1.42f,width*1.74f};
    a.chestPosition={0,0,2.35f};
    a.headPosition={0,7.5f,deer && grown?8.35f:6.8f};
    a.handsPosition={3.35f,5.1f,-4.6f};
    a.feetPosition={3.35f,-5.7f,-4.6f};
    a.tailPosition={0,-8.f,deer?2.8f:.5f};
    a.chestScale=.95f;a.headScale=.86f;a.handsScale=a.feetScale=.85f;a.tailScale=.90f;
}
void change(Creature &c,Role r,State s) {
    auto &e=c.m_entityData;
    if (state(e.questZone[2])==s && role(e.questZone[2])==r) return;
    if (state(e.questZone[2])==Sleeping && s!=Sleeping) { e.currentAbility=AbilityNone; e.timeSinceAbility=0; }
    if (mimic(r) && s==Revealed) {
        // Its health share is measured before it turns hostile (an enemy's maxHP carries the difficulty).
        const float wasMax=(std::max)(1.f,c.maxHP());
        const auto sole=e.position[2]-Fixed(e.appearance.size[2]*.5f);
        fillAppearance(e.race,e.appearance,0);
        auto &body=e.appearance;
        const char *families[]={"canvas","lintel","pollard","peddler","croft","coffer","coffer","lintel"};
        const int index=mawIndex(r);
        const std::string costume=std::string("zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-maw-")+families[index]+"-";
        const char *shells[]={"zzzzzzzzzzzzzzzzzzzzz-maw-canvas.cub","zzzzzzzzzzzzzzzzzzzzz-maw-lintel.cub",
            "zzzzz-mimic-tree.cub","zzzzz-mimic-peddler.cub","zzzzz-mimic-cottage.cub","zzzzz-mimic-coffer.cub",
            "zzzzz-mimic-coffer.cub","zzzzzzzzzzzzzzzzzzzzz-maw-lintel.cub"};
        // Keep the roof, arch or chest on its back. Native walking and attack
        // joints now move the matching toothed face, striking tool and feet.
        body.chestModel=nova::modelSlot("zz-nova-fieldcraft",shells[index],body.chestModel);
        body.headModel=nova::modelSlot("zz-nova-fieldcraft",costume+"face.cub",body.headModel);
        body.handsModel=nova::modelSlot("zz-nova-fieldcraft",costume+"hand.cub",body.handsModel);
        body.feetModel=nova::modelSlot("zz-nova-fieldcraft",costume+"foot.cub",body.feetModel);
        body.hairModel=body.shoulderModel=body.tailModel=body.wingsModel=-1;
        const Vec extent[]={{2.8f,3.2f,3.7f},{3.1f,2.3f,4.9f},{2.1f,2.3f,4.3f},
            {1.7f,1.5f,2.9f},{3.8f,3.6f,4.9f},{1.8f,1.9f,2.1f},{2.6f,2.6f,2.9f},{3.6f,2.6f,5.6f}};
        body.size=extent[index];
        body.chestScale=r==HouseJaw?.43f:r==DoorJaw || r==StairJaw?.52f:r==TreeJaw?.60f:.5f;
        body.headScale=r==HoardJaw || r==VaultJaw?.76f:.63f;
        body.handsScale=.62f;body.feetScale=.66f;
        body.chestPosition={0,-1.f,.55f};body.headPosition={0,5.f,1.2f};
        body.feetPosition={4.f,-1.4f,-5.f};body.handsPosition={6.f,2.f,-.6f};
        e.position[2]=sole+Fixed(body.size[2]*.5f);
        e.hostilityType=HostilityEnemy;
        strncpy_s(e.name,maws[index],_TRUNCATE);
        // 2.2.39: an unmasked maw is a real fight. It keeps the share of health it had when it woke
        // (a blow that opened it still counts) on a body two and a half times as tough, three on the
        // deep floors.
        const float share=std::clamp(e.hp/wasMax,0.f,1.f);
        e.multipliers.hp*=deepMaw(r)?3.f:2.5f;
        e.hp=share*c.maxHP();
    }
    if (r==Fawn && s==Grown) {
        const auto sole=e.position[2]-Fixed(e.appearance.size[2]*.5f);
        meadowBody(e.appearance,true,true);
        e.position[2]=sole+Fixed(e.appearance.size[2]*.5f);
        strcpy_s(e.name,sizeof e.name,"Grove Hart");
    }
    e.questZone[2]=tag(r,s);
}
}
#include "WhisperRoost.inl"
#include "WhisperingWood.inl"

// Deterministic thinning of rare encounter sites, independent of the habitat roll.
static bool occupiedSite(unsigned seed,int zx,int zy,unsigned keepOneIn) {
    return wollay::landHash(seed^0x7175696eu,zx,zy)%keepOneIn==0;
}
void populate(World &w,Zone &z,int level) {
    if (!w.m_hasMarketWard) return;
    int zx=z.m_position[0],zy=z.m_position[1];
    const auto cave=wollay::caveSite(w,z);
    int x=zx*256+112,y=zy*256+132;
    float influence=w.recordInfluence(x,y);
    auto site=habitat(w.m_generationSeed,zx,zy,z.cell.kind!=Region::Cell::StructureNone || influence>.25f,
                      influence>0.f,cave.valid);
    if (site==Empty) return;
    if (site==FalseDoor) { x=cave.chamberX+5; y=cave.chamberY; }
    int h=site==FalseDoor?cave.floorZ+1:ground(w,z,x,y);
    if (h<1 && site!=FalseDoor && !(site==FalseCamp && w.m_livingGeography)) return;
    z.m_ecology.site=site; z.m_ecology.first=int(z.m_spawns.size());
    if (site==Meadow || site==Border) {
        int h2=ground(w,z,x+9,y-2);
        if (h2<1 || std::abs(h2-h)>4) { z.m_ecology.site=Empty; return; }
        add(z,site==Meadow?Hare:Ranger,x,y,h,level);
        add(z,site==Meadow?Wolf:Raider,x+9,y-2,h2,level);
        // Half of the town-edge clashes are quiet ground. Both slots stay in
        // place at zero radius so later saved ordinals and timers line up.
        if (site==Border && w.m_livingGeography &&
            !occupiedSite(w.m_generationSeed,zx,zy,rarity::keepOneIn(rarity::Uncommon)))
            for (int i=z.m_ecology.first;i<int(z.m_spawns.size());++i) z.m_spawns[i]->spawnRadius=0;
    } else {
        Role r=site==Nursery?Fawn:site==Roost?Rook:site==FalseCamp?CampJaw:DoorJaw;
        if (w.m_livingGeography && mimic(r)) {
            unsigned layout=wollay::landHash(w.m_generationSeed^0x6d6177u,zx,zy);
            if(r==DoorJaw && layout%2) r=HoardJaw;
            if(r==CampJaw) {
                const Role country[]={CampJaw,TreeJaw,PeddlerJaw,HouseJaw};
                r=country[layout%4];
                if(r==HouseJaw) for(int xd:{-3,3}) for(int yd:{-2,2})
                    if(std::abs(ground(w,z,x+xd,y+yd)-h)>1) r=TreeJaw;
            }
        }
        int roadX=0,roadY=0;
        const bool road=w.m_livingGeography && w.m_marketTerritories>=7 && r==PeddlerJaw && roadside(w,z,x,y,roadX,roadY);
        const bool supported=site!=FalseCamp || !w.m_livingGeography || woodlandPitch(w,z,r,x,y,h);
        add(z,r,x,y,h,level);
        // Its counter faces the road it waits beside (a pitch moved far from it keeps Alpha's turn).
        if(road && supported && std::abs(roadX-x)<=12 && std::abs(roadY-y)<=12 && (roadX!=x || roadY!=y))
            z.m_spawns.back()->rotation=std::atan2(-float(roadX-x),float(roadY-y))*57.29578f;
        // Most disguised sites stand empty: a roadside camp, tree, peddler or
        // house is genuine far more often than not. Keep one wild mimic in four
        // (very rare: about 1 in 88 open zones) and one cave mimic in three (rare).
        const bool tenant=!w.m_livingGeography || !mimic(r) ||
            occupiedSite(w.m_generationSeed,zx,zy,rarity::keepOneIn(site==FalseCamp?rarity::VeryRare:rarity::Rare));
        // Keep historical spawn ordinals for other creatures in the same zone.
        if(!supported || !tenant)z.m_spawns.back()->spawnRadius=0;
    }
}
void dress(Spawn &s,bool living) {
    Role r=role(s.questZone[2]);
    if (mimic(r)) guise(s.appearance,r);
    if (roostSpirit(r)) dressVisitor(s,r);
    if (r==Fawn) meadowBody(s.appearance,true,false);
    if (living && s.race==RaceHorse && s.questZone[2]==0 && !s.missionResident && !s.name[0] && s.classType==ClassNone &&
        (s.hostilityType==HostilityEnemy || (s.hostilityType==HostilityFriendlyNpc && !s.m_behavior))) {
        s.hostilityType=HostilityEnemy; // Alpha's peaceful, targetable wild animal faction
        meadowBody(s.appearance,false,true);
    }
}
bool present(World &w,Zone &z,int t) {
    auto r=role(t);
    if (roostSpirit(r)) return z.m_ecology.spirit==r && z.m_ecology.flightTicks>0;
    if (r==None || !readSite(w,z)) return true;
    return !(r==Raider && z.m_ecology.book.wonUntil>=w.m_day);
}
// A hill wolf a traveller wounded badly but did not kill remembers it. Three
// days later the same wolf of that site comes back larger and scarred. The
// mark is its own small record beside the site memory, so old saves keep
// their Memory layout; only the first escape is written.
static std::string survivorKey(const Zone &z) { return key(z)+"/survivor"; }
static std::unordered_map<std::string,std::pair<int,int>> &survivorCache() {
    static std::unordered_map<std::string,std::pair<int,int>> cache; // key -> (read on day, escape day)
    return cache;
}
static int survivorDay(World &w,const Zone &z) {
    auto &cache=survivorCache();
    const auto k=survivorKey(z);
    auto found=cache.find(k);
    if (found!=cache.end() && found->second.first==w.m_day) return found->second.second;
    int day=-1; BytesIO data; bool exists=false;
    if (w.m_database.readOptional(k,data,exists) && exists && data.size()==int(sizeof(int))) data.read(&day,sizeof(int));
    cache[k]={w.m_day,day};
    return day;
}
static void scarWolf(Creature &c) {
    auto &e=c.m_entityData;
    if (std::strncmp(e.name,"Scarred",7)==0) return;
    e.level+=4; e.appearance.size*=1.15f; e.appearance.chestScale*=1.12f; e.appearance.headScale*=1.08f;
    strncpy_s(e.name,"Scarred Hill Wolf",_TRUNCATE);
    e.hp=c.maxHP();
}
// Threatened settlements. When the fen raiders beat the town's border ranger,
// the nearby town shuts in for two days: its guard holds the gate, the market
// cart waits and the hall's growth stops. A traveller who kills the raider
// lifts it. A town is raided at most once a week and only on one raider
// victory in two, so most clashes at the edge stay what they were. The record
// is its own key beside the site memory; older worlds simply have none.
using ThreatRecord=raids::Threat;
static std::string threatKey(int x,int y) { return "nova/ecology/v1/threat/"+std::to_string(x)+"_"+std::to_string(y); }
static ThreatRecord readThreat(World &w,int x,int y) {
    const auto k=threatKey(x,y);
    auto &cache=raids::records(w).threats;
    auto found=cache.find(k);
    if(found!=cache.end() && found->second.first==w.m_day) return found->second.second;
    ThreatRecord t; BytesIO data; bool exists=false;
    if(w.m_database.isOpen() && w.m_database.readOptional(k,data,exists) && exists && data.size()==int(sizeof(t))) {
        data.read(&t,sizeof(t));
        if(t.magic!=ThreatRecord().magic)t=ThreatRecord();
    }
    if(cache.size()>=128)cache.clear();
    cache[k]={w.m_day,t};
    return t;
}
static void writeThreat(World &w,int x,int y,const ThreatRecord &t) {
    const auto k=threatKey(x,y);
    if(w.m_database.write(k,reinterpret_cast<const char*>(&t),sizeof(t))) raids::records(w).threats[k]={w.m_day,t};
}
static bool borderTown(World &w,const Zone &z,int &x,int &y) {
    const auto *r=w.getRecord(z.m_position[0]*256/BlocksPerSceneryRecord,z.m_position[1]*256/BlocksPerSceneryRecord);
    if(!r || r->kind!=Region::Record::SceneryCity) return false;
    x=int(r->center[0]);y=int(r->center[1]);return true;
}
int settlementThreat(World &w,int x,int y) {
    if(w.m_client || !w.m_livingGeography || !w.m_database.isOpen()) return -1;
    const auto t=readThreat(w,x,y);
    return t.until>=w.m_day ? t.until : -1;
}
int settlementRelief(World &w,int x,int y) {
    if(w.m_client || !w.m_livingGeography || !w.m_database.isOpen()) return -1;
    return readThreat(w,x,y).relieved;
}
void deepHit(World &,Creature &,bool killed); // DepthMimics.inl
void hit(World &w,Creature &c,Creature *attacker,bool killed) {
    Role r=role(c.m_entityData.questZone[2]);
    if (w.m_client || r==None) return;
    if (deepMaw(r)) {deepHit(w,c,killed);return;} // a deep floor's mimic keeps its own record
    auto p=c.m_entityData.spawnSlot; Zone *z=w.zone(p[0],p[1]);
    if (!z || !readSite(w,*z)) return;
    Memory prior=z->m_ecology.book,m=prior;
    if (killed && r==Fawn) m.born=w.m_day;
    if (killed && r==Raider) m.wonUntil=w.m_day+1;
    if (killed && r==Ranger) m.taintUntil=w.m_day+2;
    int townX=0,townY=0;
    if (w.m_livingGeography && killed && (r==Ranger || r==Raider) && borderTown(w,*z,townX,townY)) {
        auto t=readThreat(w,townX,townY);
        const bool raiders=r==Ranger && attacker && role(attacker->m_entityData.questZone[2])==Raider;
        if (raiders && t.until<w.m_day && w.m_day>=t.started+7 &&
            wollay::landHash(w.m_generationSeed^0x52414944u,townX/256+w.m_day,townY/256)%2u==0) {
            t.started=w.m_day; t.until=w.m_day+2; writeThreat(w,townX,townY,t);
        } else if (r==Raider && attacker && attacker->m_entityData.hostilityType==HostilityPlayer && t.until>=w.m_day) {
            t.until=-1; t.relieved=w.m_day; writeThreat(w,townX,townY,t);
        }
    }
    if (attacker && attacker->m_entityData.hostilityType==HostilityPlayer && (r==Rook || r==Fawn || r==Hare)) m.waryUntil=w.m_day+1;
    if (w.m_livingGeography && !killed && r==Wolf && attacker && attacker->m_entityData.hostilityType==HostilityPlayer &&
        c.m_entityData.hp>0 && c.m_entityData.hp<c.maxHP()*.35f && survivorDay(w,*z)<0) {
        const int day=w.m_day;
        if (w.m_database.write(survivorKey(*z),reinterpret_cast<const char*>(&day),sizeof(day))) survivorCache().erase(survivorKey(*z));
    }
    if (w.m_livingGeography && killed && r==Wolf && survivorDay(w,*z)>=0 && std::strncmp(c.m_entityData.name,"Scarred",7)==0) {
        const int laid=-2; // The scarred wolf is gone; a later escape can mark the site again.
        if (w.m_database.write(survivorKey(*z),reinterpret_cast<const char*>(&laid),sizeof(laid))) survivorCache().erase(survivorKey(*z));
    }
    if (mimic(r)) {
        if(!prior.revealed && !killed)signalMaw(w,c,r,MawOpens);
        // A slain mimic leaves its site; whatever later settles there wears
        // the disguise again instead of standing as an open maw forever.
        m.revealed=killed?0:1;
    }
    if (std::memcmp(&prior,&m,sizeof(m))!=0) writeSite(w,*z,m);
}
// The quiet disguise and the unmasked maw, for a zone's wayside site and a deep floor's lair alike.
// `revealed` is the lair's remembered state; `persist` records a fresh discovery (true when saved).
template<class Persist>
static void tendMaw(World &w,Creature &c,Role r,Local &a,bool revealed,Persist persist,Creature *traveler,float best,
                    const std::list<Creature *> &players,const sky::Sky &sky,ServerUpdates &out,std::set<Zone *> &changed) {
    auto &e=c.m_entityData;
    const auto cue=mawCue(e.questZone[2]);
    if(cue!=MawRest && cue!=MawBraces && cue!=MawRears && mawAge(w.m_day,w.m_time,e.buildingModel,e.interactionState)>1400u)
        signalMaw(w,c,r,MawRest);
    if (!revealed && traveler && best<256.f && w.m_clock/3000!=(w.m_clock-500)/3000) {
        const auto &amulet=traveler->m_entityData.equipment.neck;
        if(amulet.modifier==ChimeMark && amulet.category==ItemCategoryNeck) {
            ServerUpdates::SoundPacket note;note.sound=SoundMagic0256;note.position=Vec(e.position);
            note.pitch=.89f;note.volume=.24f;out.sounds.push_back(note);
        }
    }
    // One tell per approach: the first time a traveler comes within reach
    // of the quiet disguise, its own fitting (knot, keystone, toe, weight,
    // shutter or clasp) twitches once. Afterwards it only stirs rarely.
    const unsigned clock=static_cast<unsigned>(w.getClock());
    bool told=false;
    if(!revealed && traveler && best<144.f &&
       w.inRange(e.position,traveler->m_entityData.position,false,12.f)) {
        if(a.hinted!=traveler->m_id || clock-a.hintedAt>90000u) {
            a.hinted=traveler->m_id;a.hintedAt=clock;
            signalMaw(w,c,r,MawStirs);
            unseatMaw(c,r,false,out);
        } else if(best>9.f && (w.getClock()/750)%16==int(c.m_id&15) &&
                  w.getClock()/750!=(w.getClock()-500)/750) {
            signalMaw(w,c,r,MawStirs);
            unseatMaw(c,r,false,out);
        }
        told=clock-a.hintedAt>=950u;
    }
    bool brushed=false;
    if(!revealed && traveler) {
        const Vec d(traveler->m_entityData.position-e.position);
        const auto &size=e.appearance.size;
        brushed=atDisguise(d[0],d[1],d[2],e.rotation[2],size[0],size[1],size[2],
                           traveler->m_entityData.appearance.size[2]);
    }
    // 2.2.39: the waiting thing's musk drifts off it now and then.
    if(!revealed && traveler)mawMusk(w,c,r,*traveler,out);
    // 2.2.39: a quiet camp sleeps through the day (its hearth is cold ash) and comes alive
    // only after dark, when its fire burns without light. By day only a blow wakes it.
    const bool wakeful=r!=CampJaw || roosting(sky.minute);
    // Proximity or a brush springs it only after that tell was visible.
    // A blow still opens it at once (see hit()).
    const bool discovered=!revealed && traveler && told && wakeful && awakes(best,danger(*traveler),brushed) &&
        w.inRange(e.position,traveler->m_entityData.position,false,12.f);
    if (discovered && persist()) revealed=true;
    if (revealed) {
        const bool opening=state(e.questZone[2])!=Revealed && (discovered || mawCue(e.questZone[2])==MawOpens);
        change(c,r,Revealed);
        if(opening) {
            signalMaw(w,c,r,MawOpens);
            unseatMaw(c,r,true,out);
        }
        workMaw(w,c,r,a,traveler,best,players,out,changed);
    }
}
void step(World &w,Zone &z,const std::list<Creature *> &players,const sky::Sky &sky,ServerUpdates &out) {
    auto &a=z.m_ecology;
    if (a.site==Empty || !a.count || !readSite(w,z)) return;
    if (a.site==Roost && w.m_livingGeography) attendRoost(w,z,players,out);
    Creature *group[2]{};
    for (int n=0;n<a.count && n<2;++n) {
        group[n]=w.creatureByID(z.m_spawns[a.first+n]->creatureId);
        if (group[n] && group[n]->m_entityData.hp<=0) group[n]=nullptr;
    }
    std::set<Zone *> changed;
    for (int n=0;n<a.count && n<2;++n) {
        Creature *c=group[n]; if (!c) continue;
        auto &e=c->m_entityData; Role r=role(e.questZone[2]); auto s=state(e.questZone[2]);
        if (r==Wolf && w.m_livingGeography) {
            const int escaped=survivorDay(w,z);
            if (escaped>=0 && w.m_day>=escaped+3 && !c->m_opponentId && c->m_aggro.empty()) scarWolf(*c);
        }
        Creature *traveler=nullptr; float best=52.f*52.f;
        for (auto *p:players) if (p->m_entityData.hp>0) {
            float d=distance(e.position,p->m_entityData.position);
            if (d<best) {best=d; traveler=p;}
        }
        auto other=group[1-n];
        if (r==Hare && other && !roosting(sky.minute) && distance(e.position,other->m_entityData.position)<121.f) {
            change(*c,r,Fleeing); walk(w,*c,away(*c,other->m_entityData.position,10),out); continue;
        }
        if ((r==Wolf || r==Ranger || r==Raider) && other && (r!=Wolf || !roosting(sky.minute))) {
            if (w.m_livingGeography && w.m_marketTerritories >= 7 && w.fightAboveTravelers(*c, players)) continue;
            change(*c,r,a.book.taintUntil>=w.m_day && r==Raider?Blighted:Hunting);
            strike(w,*c,*other,out,changed); continue;
        }
        if (mimic(r)) {
            tendMaw(w,*c,r,a,a.book.revealed!=0,[&]{Memory m=a.book;m.revealed=1;return writeSite(w,z,m);},
                    traveler,best,players,sky,out,changed);
            continue;
        }
        if (r==Fawn && matures(a.book,w.m_day)) { change(*c,r,Grown); walk(w,*c,e.origin+Pos(6,0,0),out); continue; }
        if (r==Rook && traveler && best<100.f && (danger(*traveler) || a.book.waryUntil>=w.m_day) &&
            !w.ceilingBetween(e.position, traveler->m_entityData.position)) {
            change(*c,r,Fleeing);
            const Vec awayFrom(e.position - traveler->m_entityData.position);
            c->m_wildEscapeYaw = std::atan2(awayFrom[1], awayFrom[0]);
            continue;
        }
        if (r==Rook && traveler && best<64.f && traveler->m_entityData.currentAbility==AbilitySneak) {
            change(*c,r,Trusting); walk(w,*c,traveler->m_entityData.position+Pos(2,0,0),out); continue;
        }
        if (roosting(sky.minute) && r!=Raider) { change(*c,r,Sleeping); halt(*c); e.currentAbility=AbilitySleep; continue; }
        if (s==Sleeping) e.currentAbility=AbilityNone;
        change(*c,r,r==Raider && a.book.taintUntil>=w.m_day?Blighted:Quiet);
        const int offset=sky.season==sky::Season::Winter?-13:sky.season==sky::Season::Autumn?8:2;
        // 2.2.17 (the player: NPCs "just standing in a forest ... They dont do anything"): the ranger (and
        // the hare and the fawn) stood on one spot all season. They now keep a round about that
        // spot, a few blocks each way, a new leg every fifteen seconds.
        static const int roundU[]={0,3,-3,1},roundV[]={0,2,1,-3};
        // 2.2.21: each keeps legs of their own (hashed phase, 10.5-19.5 s), not all at the same moment.
        const unsigned own=wollay::landHash(unsigned(c->m_id)^unsigned(c->m_id>>32),0x6c6567,int(c->m_id&3));
        const unsigned leg=(unsigned(w.getClock())+(own>>9))/(10500u+own%9000u)+unsigned(c->m_id&3);
        walk(w,*c,e.origin+Pos(offset+roundU[leg%4u],offset/2+roundV[leg%4u],0),out);
    }
    for (auto *zone:changed) { zone->m_modified=true; out.items.emplace_back(*zone); }
}

bool sheltered(World &w,int x,int y,int z)
{
    const auto *field=w.getField(x,y);
    if (!field) return false;
    for (int i=(std::max)(0,z+2-field->m_baseZ);i<field->m_size;++i)
        if (field->m_blocks[i].isSolid()) return true;
    auto *objects=w.getCellObjects(x/8,y/8);
    if (!objects) return false;
    for (const auto &record:*objects) {
        const auto *o=record.object;
        if (!o || (o->type!=StaticObjectTent && o->type!=StaticObjectShelter)) continue;
        Vec delta(Pos(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z))-o->position);
        // Model shelters can face across the street or along it.
        float u=delta[0],v=delta[1];
        if (o->rotation&1) std::swap(u,v);
        if (std::abs(u)<=o->size[0]*.5f && std::abs(v)<=o->size[1]*.5f &&
            delta[2]>=-1.f && delta[2]<=o->size[2]+1.f) return true;
    }
    return false;
}
#include "MeadowWeather.inl"
#include "WildHunts.inl"
bool wildRoutine(World &w,Creature &c,const std::list<Creature *> &players,const sky::Sky &s,int elapsed,ServerUpdates &out,
                 const std::vector<long long> *hunters)
{
    auto &e=c.m_entityData;
    const int marker=e.questZone[2];
    if(!w.m_client && w.m_marketTerritories>=7 && huntWildlife(w,c,players,elapsed,out))return true;
    const bool migrant=marker==sky::SpringBird || marker==sky::AutumnBird;
    if (role(marker) == Rook && state(marker) == Fleeing && e.hp > 0.f && e.stunTime <= 0) {
        if (!c.m_path.empty()) c.clearPath();
        const float climb = std::clamp(float(e.origin[2] + Fixed(5) - e.position[2]), -2.f, 3.f);
        steerBird(c, Vec(4.f * std::cos(c.m_wildEscapeYaw), 4.f * std::sin(c.m_wildEscapeYaw), climb), elapsed);
        return true;
    }
    if (e.hostilityType==HostilityPet || (!migrant && (marker>0 || !(e.hostilityType==HostilityEnemy || e.hostilityType==HostilityFriendlyNpc)))) return false;
    const bool bird=e.race==RaceCrow || e.race==RaceParrot || e.race==RaceSeagull;
    const bool grazer=e.race==RaceSheep || e.race==RaceCow || e.race==RaceBunny || e.race==RacePig ||
        e.race==RaceChicken || e.race==RaceHorse;
    if (!bird && !grazer) return false;
    if (!c.m_aggro.empty() || e.currentAbility==AbilityPetFood || e.hp<=0 || e.stunTime>0) {
        if (c.m_wildAsleep && e.currentAbility==AbilitySleep) e.currentAbility=AbilityNone;
        if(c.m_wildRunning){c.clearPath();e.binaryToggles.fastMovement=false;c.m_wildRunning=false;}
        c.m_wildAsleep=false;c.m_wildAlarm=0;return false;
    }
    if(c.m_wildRunning && !c.m_wildAlarm) {c.m_wildRunning=false;c.clearPath();e.binaryToggles.fastMovement=false;}
    c.m_foodCalmMs=(std::max)(0,c.m_foodCalmMs-elapsed);
    c.m_wildScan-=elapsed;
    c.m_wildAlarm=(std::max)(0,c.m_wildAlarm-elapsed);
    if (c.m_wildScan<=0) {
        c.m_wildScan=320;
        for (const auto *p:players) {
            if (p->m_entityData.hp<=0) continue;
            Vec offset(e.position-p->m_entityData.position);
            float sq=offset.squaredLength();
            const auto &visitor=p->m_entityData;
            if(sq<=10.f*10.f && visitor.currentAbility==AbilityOfferPetFood &&
               wollay::acceptsPetFood(e,visitor.equipment.pet) && w.inRange(e.position,visitor.position,false,10.f)) {
                if(c.m_wildRunning)c.clearPath();
                c.m_wildRunning=false;c.m_wildAlarm=0;c.m_wildAsleep=false;c.m_foodCalmMs=470;
                e.binaryToggles.fastMovement=false;
                if(e.currentAbility==AbilitySleep)e.currentAbility=AbilityNone;
                return false; // Allow the ordinary animal's feeder-approach behavior to take over.
            }
            float reach=danger(*p)?14.f:visitor.currentAbility==AbilitySneak?1.7f:
                        visitor.velocity.squaredLength()>.6f?3.8f:1.15f;
            if (sq>=reach*reach || !w.inRange(e.position,p->m_entityData.position,false,reach)) continue;
            if (!c.m_wildAlarm && bird) {
                ServerUpdates::SoundPacket call;
                call.position=Vec(e.position); call.sound=alarmVoice(e.race,SoundBird2); call.volume=.23f;
                call.pitch=(e.race==RaceCrow?.92f:.80f)+float(c.m_id&3)*.06f;
                out.sounds.push_back(call);
            }
            if (!c.m_wildAlarm || sq<9.f)
                c.m_wildEscapeYaw=std::atan2(offset[1],offset[0])+float(int(c.m_id%5)-2)*.14f;
            c.m_wildAlarm=bird?4000:8500;
            break;
        }
        // The active world's ordinary creature pass collected only living hunters.
        // Re-resolve their IDs after zone changes. An animal on another ledge or
        // a wolf passing behind a wall cannot scatter the flock by proximity.
        if(hunters && !c.m_wildAlarm)for(long long id:*hunters){
            const auto *predator=w.creatureByID(id);
            if(!predator || predator->m_entityData.hp<=0)continue;
            const auto &hound=predator->m_entityData;
            const Vec from(e.position-hound.position);
            if(!closingOnPrey(from[0],from[1],from[2],hound.velocity[0],hound.velocity[1]) ||
               !w.inRange(e.position,hound.position,true,14.f))continue;
            c.m_wildEscapeYaw=std::atan2(from[1],from[0])+float(int(c.m_id%5)-2)*.11f;
            c.m_wildAlarm=bird?3900:7000;
            if(bird) {
                ServerUpdates::SoundPacket call;
                call.position=Vec(e.position);call.sound=alarmVoice(e.race,SoundBird2);call.volume=.20f;
                call.pitch=e.race==RaceCrow?1.f:1.10f;
                out.sounds.push_back(call);
            }
            break;
        }
    }
    if(c.m_foodCalmMs>0 && !c.m_wildAlarm)return false;
    if(grazer && c.m_wildAlarm) {
        c.m_wildAsleep=false;
        if(e.currentAbility==AbilitySleep)e.currentAbility=AbilityNone;
        fleeMeadow(w,c,elapsed,out);return true;
    }
    if (bird && c.m_wildAlarm) {
        c.m_perchGoalSet=false;
        if(!c.m_path.empty())c.clearPath();
        c.m_wildAsleep=false;
        if (e.currentAbility==AbilitySleep) e.currentAbility=AbilityNone;
        float dx=std::cos(c.m_wildEscapeYaw),dy=std::sin(c.m_wildEscapeYaw);
        int targetX=int(e.position[0])+int(dx*2),targetY=int(e.position[1])+int(dy*2);
        bool ahead=w.getBlock(targetX,targetY,int(e.position[2]),nullptr).isSolid();
        steerBird(c, Vec(dx*5.f, dy*5.f, ahead ? 6.f : c.m_wildAlarm > 2300 ? 3.5f : .45f), elapsed);
        return true;
    }
    const int minute=(s.minute+int(c.m_id&15))%1440;
    if (roosting(minute) && !c.m_wildAlarm) {
        if(bird && !nightPerch(w,c,elapsed)) {
            if(e.currentAbility==AbilitySleep)e.currentAbility=AbilityNone;
            c.m_wildAsleep=false;return true;
        }
        c.clearPath(); e.acceleration={0,0,0};
        if (!c.m_wildAsleep) { e.currentAbility=AbilitySleep; e.timeSinceAbility=0; c.m_wildAsleep=true; }
        return true;
    }
    c.m_perchGoalSet=false;
    if (c.m_wildAsleep) { c.m_wildAsleep=false; if(e.currentAbility==AbilitySleep) e.currentAbility=AbilityNone; }
    if(!migrant && e.currentAbility==AbilityNone && c.m_path.empty() &&
       e.velocity.squaredLength()<.40f && (e.flags&(1<<CreatureFlagOnGround))) {
        const int x=int(e.position[0]),y=int(e.position[1]);
        const int sole=toBlock(e.position[2]-Fixed(e.appearance.size[2]*.5f)-Fixed(.12f));
        const int soil=w.getBlock(x,y,sole,nullptr).blockType();
        const float dip=feedingDip(e.race,soil,w.m_time,unsigned(c.m_id),w.getClock());
        if(dip>1.f && sky::rainfall(s,w.m_generationSeed,x,y)<.68f) {
            e.acceleration[0]=e.acceleration[1]=0.f;
            e.headRotation=-dip;
            return true;
        }
    }
    if (!migrant) return false;
    // The flock feeds on the low ground, flies an outward crossing, and
    // circles back to its original site before roosting. The three birds
    // share a heading while retaining their spacing and individual wingbeat.
    // Where the three crows go follows the season and hour. Their speed in
    // the air follows the shorter crossing, so they travel past real landmarks.
    const int crossing = sky::Hour / 14;
    const unsigned flockKey = wollay::landHash(w.m_generationSeed, toBlock(e.origin[0])/256, toBlock(e.origin[1])/256);
    const float phase = float((w.m_time % crossing) + int(flockKey % crossing)) / float(crossing) * 6.2831853f;
    const bool morning=minute>=330 && minute<465, evening=minute>=1005 && minute<1195;
    int lane=int(c.m_id%3)-1;
    float dx=morning || evening ? std::sin(phase)*31.f:std::sin(phase+lane*.5f)*6.f;
    float dy=morning || evening ? std::cos(phase)*16.f:std::cos(phase+lane*.5f)*4.f;
    if (!c.m_path.empty()) c.clearPath(); // A ground walk never steers an airborne migrant.
    const Fixed pathX=e.origin[0]+Fixed(dx+lane*2.f), pathY=e.origin[1]+Fixed(dy);
    const int tx=toBlock(pathX), ty=toBlock(pathY);
    auto *z=w.zone(tx/256,ty/256); if (!z) return false;
    auto &column=z->m_fields[(ty&255)*256+(tx&255)];
    int h=column.m_baseZ+column.m_size-1;
    for (;h>=column.m_baseZ;--h) {
        auto type=w.getBlock(tx,ty,h,z).blockType();
        if (type!=BlockAir && type!=BlockWater) break;
    }
    if (h<column.m_baseZ) return false;
    const float lift=morning || evening?9.f+float(lane):1.f;
    Pos goal(pathX,pathY,Fixed(h)+lift+e.appearance.size[2]*.5f);
    Vec delta(goal-e.position);
    float length=std::sqrt(delta.squaredLength());
    if (length>.4f) {
        Vec flight=delta*(1.f/length); float speed=(std::min)(5.f,length*1.4f);
        if (w.getBlock(int(e.position[0])+int(flight[0]*2),int(e.position[1])+int(flight[1]*2),int(e.position[2]),nullptr).isSolid())
            flight[2]=(std::max)(.9f,flight[2]);
        steerBird(c, flight*speed, elapsed);
    } else {
        steerBird(c, Vec(0, 0, 0), elapsed);
    }
    return true;
}

void ambient(World &w,Creature &c,const sky::Sky &s,int period,ServerUpdates &out) {
    auto &e=c.m_entityData;
    if (e.hp<=0 || e.hostilityType!=HostilityPlayer) return;
    const int x=int(e.position[0]), y=int(e.position[1]),z=int(e.position[2]);
    Zone *zone=w.zone(x/256,y/256); if (!zone) return;
    auto &field=zone->m_fields[(y&255)*256+(x&255)];
    if (!w.m_client && w.m_livingGeography) whisperWood(w,c,*zone,period,out);
    const float rainAmount=sky::rainfall(s,w.m_generationSeed,x,y);
    const bool rain=rainAmount>=.22f;
    const bool cover=sheltered(w,x,y,z) || wollay::wagonCover(w,e.position);
    c.m_ecoCovered=cover;
    c.m_clothWind=cover?0.f:wind(w.m_generationSeed,x,y,w.m_clock)*(.34f+rainAmount*.85f);
    const auto flow=prevailing(w.m_generationSeed,x,y);
    c.m_fabricWindX=flow.x*c.m_clothWind;c.m_fabricWindY=flow.y*c.m_clothWind;
    const Fixed halfHeight(e.appearance.size[2]*.5f);
    const Fixed soles=e.position[2]-halfHeight;
    const int soleZ=voxelFloor(soles);
    const bool atWater=w.getBlock(x,y,soleZ,zone).blockType()==BlockWater;
    const bool waistWet=w.getBlock(x,y,voxelFloor(e.position[2]),zone).blockType()==BlockWater;
    const bool sailing=e.currentAbility==AbilitySailBoat;
    const bool rainOnCloth=rain && !cover;
    // A campfire within four blocks warms the traveler: wet cloth and boots dry
    // four times as fast, and in cold country the warmth eases frost slows and
    // mends a little health while the traveler rests out of the fight.
    const bool warmed=wollay::fireWithin(w,e.position,4.f,nullptr);
    const bool flurry=sky::snowfall(s,w.m_generationSeed,x,y,field.temperature);
    c.m_ecoSnow=travel_snow::settle(c.m_ecoSnow,period,flurry,cover,warmed,rainOnCloth || (!sailing && waistWet));
    const auto damp=[warmed](float previous,bool exposed) {
        return exposed?(std::min)(1.f,previous+.11f):(std::max)(0.f,previous-(warmed?.104f:.026f));
    };
    c.m_ecoWet=damp(c.m_ecoWet,rainOnCloth || (!sailing && waistWet));
    c.m_ecoBootWet=damp(c.m_ecoBootWet,rainOnCloth || (!sailing && (waistWet || atWater)));
    const bool cold=field.temperature<.25f || flurry;
    // Sitting down by a fire is a rest anywhere: the same slow mending as the
    // cold-country warmth, a little gentler, while nothing is pressing the fight.
    const bool fireside=warmed && e.currentAbility==AbilitySit;
    if (warmed && (cold || fireside) && &c==w.m_localPlayer && c.m_aggro.empty() && !c.m_opponentId) {
        e.slowedTime=(std::max)(0,e.slowedTime-period);
        const float top=c.maxHP();
        if (e.hp<top) e.hp=(std::min)(top,e.hp+top*(cold?.005f:.0035f)*(period/500.f));
    }

    const Pos previous=c.m_ecoTracked?c.m_ecoLast:e.position;
    const Vec traveled(e.position-previous);
    const float walked=std::hypot(traveled[0],traveled[1]);
    const bool grounded=(e.flags&(1<<CreatureFlagOnGround)) && !sailing &&
                        e.currentAbility!=AbilityRidePet && !e.binaryToggles.gliding && !waistWet;
    const bool step=grounded && c.m_trackGrounded && walked<=12.f && std::abs(traveled[2])<3.f;
    c.m_trackGrounded=grounded; c.m_ecoLast=e.position; c.m_ecoTracked=true;
    // Polish pass: boots no longer gather wear as the traveler walks (the equipped item's own record
    // changed underfoot for a cosmetic toe mark). Boots worn before keep their old mark harmlessly.
    if (w.m_client) return;
    int tick=w.getClock()/period;
    // 2.2.8: a revision-7 town's fountain plays for anyone within 30 blocks of it: water spills
    // from its spout and bowls (a few falling drops per half second, like the rain packets) with
    // a ripple on the basin and a soft splash every three seconds. One record lookup per walker.
    if(w.m_livingGeography) {
        if(auto *rec=w.getRecord(x/256/8,y/256/8)) if(rec->kind==Region::Record::SceneryCity) {
            const auto plan=wollay::townPlan(rec->seed,int(rec->center[0]),int(rec->center[1]),rec->radius,true);
            const int spout=wollay::organicFountainSpout(plan);
            if(spout>0) {
                const int fx=wollay::wardX(plan,{20,-18}),fy=wollay::wardY(plan,{20,-18});
                const int square=wollay::townPublicFloor(plan,int(rec->height));
                const float dx=float(fx-x),dy=float(fy-y);
                if(dx*dx+dy*dy<900.f && std::abs(z-square)<16) {
                    const unsigned spin=wollay::landHash(unsigned(fx),tick,fy);
                    ServerUpdates::ParticlePacket fall;
                    fall.type=ParticleRain;fall.count=5;fall.spread=.55f;fall.size=.07f;
                    fall.position=Pos(Fixed(fx)+.5f,Fixed(fy)+.5f,Fixed(square+spout)+.9f);
                    fall.acceleration={float(int(spin%7)-3)*.25f,float(int((spin>>3)%7)-3)*.25f,-9.f};
                    fall.color={.66f,.80f,.92f,.72f};out.particles.push_back(fall);
                    // Patch 723: drops thrown out along the four arcs of the spout, every half second.
                    for(int side=0;side<4;++side) {
                        const float ox=side==0?1.f:side==1?-1.f:0.f,oy=side==2?1.f:side==3?-1.f:0.f;
                        ServerUpdates::ParticlePacket jet=fall;
                        jet.count=2;jet.spread=.3f;jet.size=.08f;
                        jet.position=Pos(Fixed(fx)+.5f+ox*.8f,Fixed(fy)+.5f+oy*.8f,Fixed(square+spout)+.4f);
                        jet.acceleration={ox*2.4f,oy*2.4f,-9.f};out.particles.push_back(jet);
                    }
                    if(spout>=8) {
                        // Water spilling over the rim of the bowl below the spout.
                        ServerUpdates::ParticlePacket spill=fall;
                        const int lip=spout>=13?11:6,reach=spout>=13?2:3;
                        spill.count=2;spill.spread=.4f;spill.acceleration={0,0,-11.f};
                        for(int side=0;side<4;++side) {   // patch 723: every notch pours, not one at a time
                            spill.position=Pos(Fixed(fx+(side==0?reach+1:side==1?-reach-1:0))+.5f,
                                               Fixed(fy+(side==2?reach+1:side==3?-reach-1:0))+.5f,Fixed(square+lip)+.6f);
                            out.particles.push_back(spill);
                        }
                    }
                    if(tick%6==0) {
                        ServerUpdates::ParticlePacket ring;ring.type=ParticleFishingRipple;ring.size=.6f;ring.count=1;ring.spread=0;
                        ring.acceleration={0,0,0};ring.color={.62f,.80f,.84f,.7f};
                        ring.position=Pos(Fixed(fx+int(spin%5)-2)+.5f,Fixed(fy+int((spin>>4)%5)-2)+.5f,Fixed(square+2)+.02f);
                        out.particles.push_back(ring);
                        ServerUpdates::SoundPacket splash{};splash.sound=SoundWaterSplash01;
                        splash.position=Vec(Pos(Fixed(fx)+.5f,Fixed(fy)+.5f,Fixed(square+2)));
                        splash.volume=.07f;splash.pitch=.85f+float(spin%5)*.06f;out.sounds.push_back(splash);
                    }
                }
            }
        }
    }
    unsigned draw=wollay::landHash(w.m_generationSeed^unsigned(c.m_id),tick/3,x/8+y/16);
    // A dry gust lifts a fleck off exposed shale, then the country goes quiet.
    if(w.m_livingGeography && !cover && rainAmount<.12f && draw%7u==0u &&
       wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,true).biome==wollay::DeadLands) {
        const int ax=x+int((draw>>5)%39)-19,ay=y+int((draw>>12)%39)-19;
        auto *shelf=w.zone(ax/256,ay/256);
        auto *bed=shelf?w.getField(ax,ay,shelf):nullptr;
        if(bed && bed->m_size && std::abs(bed->m_groundZ-z)<12) {
            const int top=bed->m_baseZ+bed->m_size-1;
            if(std::abs(top-bed->m_groundZ)<=3 && w.getBlock(ax,ay,top,shelf).blockType()==BlockRock) {
                ServerUpdates::ParticlePacket ash;
                ash.type=ParticleLitCube;ash.count=2;ash.spread=.28f;ash.size=.045f;
                ash.position=Pos(Fixed(ax)+.5f,Fixed(ay)+.5f,Fixed(top)+1.13f);
                ash.acceleration={flow.x*1.4f,flow.y*1.4f,.54f};
                ash.color={.49f,.44f,.48f,.68f};out.particles.push_back(ash);
            }
        }
    }
    if (!cover && flurry) {
        for (int i=0;i<3;++i) {
            unsigned drift=wollay::landHash(draw,tick,i);
            int dx=int(drift%9)-4,dy=int((drift>>5)%9)-4,height=3+int((drift>>12)%3);
            auto *nearby=w.zone((x+dx)/256,(y+dy)/256);
            if (!nearby || w.getBlock(x+dx,y+dy,z+height,nearby).blockType()!=BlockAir) continue;
            ServerUpdates::ParticlePacket flake;
            flake.type=Snowflake; flake.count=1; flake.spread=.15f;
            flake.position=e.position+Pos(dx,dy,height); flake.acceleration={.34f,.12f,-1.25f};
            flake.color={.87f,.93f,.98f,.88f}; flake.size=.055f;
            out.particles.push_back(flake);
        }
    }
    // Footprints are laid by each client as the foot lands (FootTrail.inl, 2.2.8). This 500 ms
    // tick used to stamp every stride walked since the last tick at once, so prints arrived in
    // batches. The stride count is still kept for anything reading the trail state.
    const float stride=(std::max)(.69f,(std::min)(1.55f,e.appearance.size[2]*.77f));
    if (!step) c.m_trackDistance=0.f;
    if (step && walked>.001f) {
        for (float next=stride-c.m_trackDistance;next<=walked;next+=stride) c.m_trackLeft=!c.m_trackLeft;
        c.m_trackDistance=std::fmod(c.m_trackDistance+walked,stride);
    }
    if(!cover)meadowLights(w,c,s,tick,out);
}
} }
#include "RaiderCamp.inl"
#include "RoadAmbush.inl"
#include "DepthMimics.inl"
#include "WildStories.inl" // 2.2.39: remains and crows, seasonal herds, skirmishes, a caravan beset (WildStories.h).
#include "RoadStories.inl" // 2.2.39: lost caravans, rival companies, wanderers, world memory (RoadStories.h).
#include "GratefulAdventurers.inl" // 2.2.225: helped adventurers thank the traveler (GratefulAdventurers.h).
