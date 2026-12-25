#pragma once
#define NOVA_SOLE_WEATHER 1
#define NOVA_WILD_FOOTING 1
#define NOVA_ROOST_VISITORS 1
#include "cube/WollayLands.h"
#include <algorithm>
#include <cmath>
#include <list>
#include <set>
#include <vector>
#include "cube/Fixed.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
namespace cube {
class World; class Zone; class Creature; struct Spawn; struct ServerUpdates;
namespace sky { struct Sky; }
namespace ecology {
enum Role { None, Hare, Wolf, Ranger, Raider, Fawn, Rook, CampJaw, DoorJaw, TreeJaw, PeddlerJaw, HouseJaw, HoardJaw, LanternHart, BriarMoth,
            // 2.2.39: the two mimics of the deep floors (DepthMimics.inl), runtime actors only:
            // a false treasure room (a heaped coffer) and a false stair (a stair-head arch).
            VaultJaw, StairJaw };
constexpr int ChimeMark=0x4d690100;
constexpr int MawSweep=-38102, WildStroke=-38103, HuntBite=-38104;
inline bool mimic(Role r) { return (r>=CampJaw && r<=HoardJaw) || r==VaultJaw || r==StairJaw; }
// The eight disguises in one table order: the six wayside forms, then the two deep ones.
constexpr int MawForms=8;
inline int mawIndex(Role r) { return r>=VaultJaw ? 6+int(r-VaultJaw) : int(r-CampJaw); }
inline bool deepMaw(Role r) { return r==VaultJaw || r==StairJaw; }
// A passerby gets no encounter. A standing listener must stop near the actual
// perch for eight half-second beats before the usual seven-beat invitation.
inline bool staysByPerch(long long &previous,int &beats,long long listener) {
    if(listener<0 || listener!=previous)beats=0;
    previous=listener;
    if(listener<0)return false;
    beats=(std::min)(9,beats+1);
    return beats>=9;
}
inline bool disturbsPerch(int ability) {
    if(ability==AbilityBlock || ability==AbilitySupportRay)return false;
    return (ability>=AbilityRightSlash && ability<=AbilityWaterVortex) ||
           (ability>=AbilityChargeFireball && ability<=AbilityFireSalvo) ||
           (ability>=AbilityTwoHandedSweep && ability<=AbilityGuardianCrushStrike) ||
           (ability>=AbilityTwoHandedSpin && ability<=AbilityTwoHandedSwing) ||
           (ability>=AbilityCyclone && ability<=AbilityQuake && ability!=AbilityWaterCloud) ||
           (ability>=AbilityFireBeam && ability<=AbilityShuriken) ||
           (ability>=AbilityAssassinate && ability<=AbilityShadowBind) ||
           ability==AbilityIntercept || ability==AbilitySmash || ability==AbilitySalvoRelease ||
           ability==AbilitySwirl || ability==AbilityAim || ability==AbilityBlockStrike || ability==AbilityThrowRock;
}
inline Role listenAtRoost(int &still,int &noise,bool quiet,bool armed) {
    noise=armed?(std::min)(8,noise+2):(std::max)(0,noise-1);
    still=quiet && !armed?(std::min)(9,still+1):0;
    return noise>=5?BriarMoth:still>=7?LanternHart:None;
}
inline bool roostSpirit(Role r) { return r==LanternHart || r==BriarMoth; }
constexpr int HartVoice=0x5261, MothVoice=0x5262;
// 2.2.9: a crow's or raven's caw (nova-crow-caw.wav); Alpha's sound bank has no crow, and the
// crows had been given songbird chirps.
constexpr int CrowVoice=0x5263;
// The alarm call of a startled wild bird: crows caw, seagulls and parrots keep Alpha's sharp chirp.
inline int alarmVoice(int race,int songbird) { return race==55 /*RaceCrow*/?CrowVoice:songbird; }
enum State { Quiet, Sleeping, Fleeing, Hunting, Grown, Trusting, Revealed, Blighted };
enum Site { Empty, Meadow, Border, Nursery, Roost, FalseCamp, FalseDoor };
constexpr unsigned WearMark=0x57450000u; constexpr int Footprint=21, Firefly=22, Snowflake=23, RoadSheen=24;
constexpr int Mark=0x45430000;
inline Role role(int tag) {
    return (tag&0xffff0000)==Mark && (tag&255)<=StairJaw ? Role(tag&255):None;
}
inline State state(int tag) { return role(tag)!=None ? State((unsigned(tag)>>8)&7):Quiet; }
inline int tag(Role r,State s) { return Mark|(int(s)<<8)|r; }
inline Site habitat(unsigned seed,int zx,int zy,bool urban,bool nearTown,bool cave) {
    unsigned h=wollay::landHash(seed^0x6475636bu,zx,zy);
    if (urban) return Empty;
    if (cave && h%3==0) return FalseDoor;
    if (nearTown && h%5==1) return Border;
    if (h%11>1) return Empty;
    constexpr Site sites[]={Meadow,Nursery,Roost,FalseCamp};
    return sites[(h/11)%4];
}
inline float wind(unsigned seed,int x,int y,int clock) {
    unsigned gust=wollay::landHash(seed,x/384,y/384);
    return .55f+float(wollay::wave(unsigned(clock/37)+gust)+512)/1070.f;
}
// These coordinates also work below the surface where an integer cast truncates toward zero.
inline int voxelFloor(Fixed value) {
    const long long whole=value.raw/65536;
    return int(whole-(value.raw<0 && value.raw%65536!=0));
}
inline float clothAbsorption(int material) {
    switch(material) {
        case ItemMaterialClothing: return .90f;
        case ItemMaterialSilk: return .66f;
        case ItemMaterialFilament: return .78f;
        case ItemMaterialRivet: return .34f;
        case ItemMaterialCotton: return 1.f;
        case ItemMaterialLinen: return .82f;
        default: return 0.f;
    }
}
struct Breeze {float x,y;};
inline Breeze prevailing(unsigned seed,int x,int y) {
    // A continuous valley wind field. Adjacent leaves and coats share its
    // direction, including across both zone and larger weather boundaries.
    constexpr int span=1024;
    constexpr Breeze directions[]={{1.f,0.f},{.7071f,.7071f},{0.f,1.f},{-.7071f,.7071f},
                                  {-1.f,0.f},{-.7071f,-.7071f},{0.f,-1.f},{.7071f,-.7071f}};
    const int sx=x/span-(x%span<0),sy=y/span-(y%span<0);
    const float tx=float(x-sx*span)/span,ty=float(y-sy*span)/span;
    const float u=tx*tx*(3.f-2.f*tx),v=ty*ty*(3.f-2.f*ty);
    const auto bearing=[&](int dx,int dy){return directions[wollay::landHash(seed^0xb36dba59u,sx+dx,sy+dy)&7];};
    const auto a=bearing(0,0),b=bearing(1,0),c=bearing(0,1),d=bearing(1,1);
    return {(1-v)*((1-u)*a.x+u*b.x)+v*((1-u)*c.x+u*d.x),
            (1-v)*((1-u)*a.y+u*b.y)+v*((1-u)*c.y+u*d.y)};
}
inline bool insects(bool covered,bool rain,bool vegetation,bool winter,bool night,float heat,float humidity) {
    return !covered && !rain && vegetation && !winter && night && heat>=.49f && humidity>=.32f;
}
inline bool track(bool walking,bool snow,bool road,bool rain,bool covered) {
    return walking && (snow || (road && rain && !covered));
}
struct Memory { int magic=0x314f4345,born=-1,waryUntil=-1,wonUntil=-1,taintUntil=-1,revealed=0; };
struct Local { Site site=Empty; int first=-1,count=0; bool loaded=false,available=true; Memory book;
    // At most one mimic belongs to a site. Its wind-up stays with the host.
    int spiritSlot[2]={-1,-1};
    Role spirit=None;
    int quietTicks=0, disturbance=0, flightTicks=0, restTicks=0;
    int standingBeats=0;
    long long standingListener=-1;
    long long caster=0;
    unsigned toldAt=0;
    // A grab belongs to one opener and one host tick sequence, never a
    // passing teammate, reloaded area or subsequent incarnation of the maw.
    long long opener=0;
    unsigned grabbedAt=0;
    // 2.2.39: the revealed maw's big special (MimicTells.inl): when it last began one. Runtime only.
    unsigned specialAt=0;
    int beat=0;
    Fixed castX=0,castY=0,castZ=0;
    float facingX=0,facingY=1;
};
inline bool valid(const Memory &m) { return m.magic==0x314f4345 && m.born>=0 && m.waryUntil>=-1 && m.wonUntil>=-1 &&
    m.taintUntil>=-1 && m.revealed>=0 && m.revealed<=1; }
inline bool matures(const Memory &m,int day) { return day>=m.born && day-m.born>=3; }
inline bool roosting(int minute) { return minute<320 || minute>=1210; }
// A still shelter has a physical outline. A visitor can brush its canvas
// without entering the center of the model, including on the uphill side.
inline bool atDisguise(float dx,float dy,float dz,float yaw,float width,float depth,float height,float visitorHeight) {
    const float angle=yaw*.01745329252f,s=std::sin(angle),c=std::cos(angle);
    const float u=(std::max)(0.f,std::abs(dx*c+dy*s)-width*.5f);
    const float v=(std::max)(0.f,std::abs(dy*c-dx*s)-depth*.5f);
    const float up=(std::max)(0.f,std::abs(dz)-(height+visitorHeight)*.5f);
    return u*u+v*v+up*up<1.35f*1.35f;
}
constexpr int OpenMaw=0x4d415751;
inline bool dormant(int key) {return mimic(role(key)) && state(key)!=Revealed;}
inline const wchar_t *mawVerb(Role r) {
    switch (r) {
    case HoardJaw:case VaultJaw:case DoorJaw:return L"Open";
    case StairJaw:return L"Descend";
    case HouseJaw:return L"Enter";
    case PeddlerJaw:return L"Talk";
    case CampJaw:return L"Rest";
    default:return L"Examine";
    }
}
inline bool biting(unsigned age,long long opener,long long id,bool alive) {
    return age>=370u && age<=1400u && opener==id && alive;
}
bool canOpenMaw(World &,Creature &traveler,Creature &maw);
void wakeMaw(World &,Creature &maw,Creature &traveler,bool opened,ServerUpdates &,std::set<Zone *> &);
inline int lightStyle(int biome,unsigned regionKey) {
    return biome>=wollay::Savanna && biome<=wollay::Mushroom ? biome-1:int(regionKey%4);
}
struct Lantern { unsigned char r,g,b; };
inline Lantern glow(int style) {
    constexpr Lantern colors[]={{250,183,94},{241,119,68},{146,210,173},{157,170,236}}; return colors[style&3];
}
// Palette indices of four original models in a 13 by 13 by 26 voxel volume.
// Reed basket, vented brazier, hanging marsh cage and a shelf-fungus lamp.
inline int lanternVoxel(int style,int x,int y,int z) {
    int u=x-6,v=y-6,ax=u<0?-u:u,ay=v<0?-v:v,r=ax>ay?ax:ay;
    if (z<2 && r<=3) return 1;
    if (style==0) {
        if (z<=13 && r<=1) return 2;
        int width=z>=19?3:2;
        if (z>=13 && z<=22 && r<=width) return z==13 || z==22 || (r==width && ((u+v+z)&3)==0)?2:3;
        return z==23 && r<=2 ? 2:0;
    }
    if (style==1) {
        if (z<12 && r<=2) return 1;
        if (z>=11 && z<=16 && r<=2+(z-11)/2) return 2;
        if (z>=17 && z<=21 && r<=3 && ((u+v+z)&3)!=0) return 3;
        return z>=16 && z<24 && ax==4 && ay==4 ? 1:0;
    }
    if (style==2) {
        if (z<23 && ax<=1 && v>=2 && v<=4) return 2;
        if (z>=21 && z<=23 && ax<=1 && v>=-4 && v<=4) return 2;
        if (z>18 && z<22 && !ax && v==-3) return 1;
        int b=v+3; if (b<0) b=-b;
        if (z>=13 && z<=18 && ax<=2 && b<=2) return z==13 || z==18 || (ax==2 && b==2)?1:3;
        return 0;
    }
    if (z<=16 && (u+(z/7)-1)*(u+(z/7)-1)+v*v<=3) return 2;
    if (z>=15 && z<=19 && u*u+v*v<=32-(z-15)*5) return z==15?3:1;
    if (z>=9 && z<=12 && (u-3)*(u-3)+(v+1)*(v+1)<13-(z-9)*2) return z==9?3:1;
    return 0;
}
void populate(World &, Zone &,int);
// 2.2.39 (DepthMimics.inl): host, every 500 ms: the deep floors' false hoards and false stairs near travelers.
void depthMimics(World &,const std::list<Creature *> &players,const sky::Sky &,ServerUpdates &);
// 2.2.39: host, a slain revealed mimic's hoard (World::dropLoot): the chime on the first, a piece of gear and coin.
void spoils(World &,Creature &,Creature *owner,std::set<Zone *> *changed);
void seedRoostVisitors(World &,Zone &,int);
void dress(Spawn &,bool living);
void step(World &,Zone &,const std::list<Creature *> &,const sky::Sky &,ServerUpdates &);
void hit(World &,Creature &,Creature *,bool);
bool present(World &,Zone &,int tag);
// A town whose border ranger fell to the fen raiders is threatened until the
// returned day (inclusive), else -1. Server only; read from a small daily cache.
int settlementThreat(World &,int townX,int townY);
// The last day a traveller drove the raiders off this town's fields, else -1.
int settlementRelief(World &,int townX,int townY);
// Host, every 500 ms: the raiders' camp outside a threatened town (RaiderCamp.inl).
void raiderCamps(World &,const std::list<Creature *> &players,ServerUpdates &);
// Host, on a named death: true for a camp raider; the last one down lifts the threat.
bool campFallen(World &,Creature &,Creature *owner);
bool sheltered(World &,int x,int y,int z);
void ambient(World &,Creature &,const sky::Sky &,int,ServerUpdates &);
bool wildRoutine(World &,Creature &,const std::list<Creature *> &,const sky::Sky &,int elapsed,ServerUpdates &,
                 const std::vector<long long> *hunters=nullptr);
} }
