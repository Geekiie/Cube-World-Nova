#pragma once
// 2.2.40: the Endless Tower (notes2240/endless-tower.md). One per living world, far out from the first village: a
// colossal spire that rises out of the country and comes apart into floating stones somewhere above the clouds.
// Townsfolk mention it now and then (StreetExchanges.h); nothing marks it on the map.
//
// Inside, a stair climbs floor after floor. Each floor is a hall of its own kind (hanging gardens, silent stacks,
// clockwork halls, wind galleries open to the sky, mirror halls, storm floors), dressed in one of the 40 kept deep
// biomes (DeepFloors.h) whose roster creatures (DungeonBosses.h) hold it. Every tenth floor is a round hall with a
// guardian (one of that biome's five dungeon bosses, fighting with its 2.2.18 moves) and an attunement crystal: a
// traveler who attunes there can come back to that floor from the crystal in the Tower's ground hall. Some floors open
// onto balconies with the world far below. The thousandth floor has no roof.
//
// Like the World's Scar, every floor stands in a zone of its own (an atlas of zones far from any road), high over the
// land there; the stair carries a traveler between them. Everything here is a pure function of the world seed and the
// floor number: host and clients agree without packets. Revision-7 living worlds only (world()).
#include "plasma/Vector.h"
#include "plasma/Matrix.h"
#include "cube/Fixed.h"
#include <algorithm>
#include <cstdint>
#include <list>
#include <set>
#include <string>

namespace cube {
class World; class Zone; class Creature; class GameController; struct ServerUpdates; struct Interaction; struct Item;
namespace endless_tower {

template<class W> inline bool world(const W &w) { return w.m_livingGeography && w.m_marketTerritories>=7; }

constexpr int Floors=1000;   // the topmost floor: no roof, no stair above it
constexpr int Every=10;      // a guardian and an attunement crystal on every tenth floor

inline unsigned mix(unsigned a,int b,int c)
{
    unsigned h=a^(unsigned(b)*0x9e3779b9u)^(unsigned(c)*0x85ebca6bu);
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16);
}

// ---- tags ------------------------------------------------------------------------------------------------
constexpr int StationMark=0x45540000;   // Zone::Object::unused38 = StationMark | role
enum Role { Door=1, Crystal, Tally, Up, Leave, Attune, Inscription, Summit };
inline bool tagged(int tag) { return (tag&0xffffff00)==StationMark && (tag&255)>=Door && (tag&255)<=Summit; }
inline int roleOf(int tag) { return tag&255; }
constexpr int KeeperTag=0x4554474b;     // a floor's guardian (questZone = {floor, look, KeeperTag})
constexpr int FoeMark=0x4554;           // an ordinary tower creature: questZone = {floor, FoeMark, SummonMark|0xE7}
constexpr int FoeTag=0x444253E7;        // town_depths::SummonMark | 0xE7 (DungeonBossRuntime.h bodyOf dresses it)
inline bool foe(const int *questZone) { return questZone[2]==FoeTag && questZone[1]==FoeMark; }

// ---- the atlas: one floor in each 16 x 16-zone cell, far from every road and town ---------------------------
constexpr int AtlasX=12288, AtlasY=1024, Cell=16, Columns=32;
inline void floorZone(int floor,int &zx,int &zy)
{
    const int i=floor-1;
    zx=AtlasX+Cell*(i%Columns)+1; zy=AtlasY+Cell*(i/Columns)+1;
}
inline int floorOfZone(int zx,int zy)
{
    int x=zx-AtlasX-1,y=zy-AtlasY-1;
    if(x<0 || y<0 || x%Cell || y%Cell) return 0;
    x/=Cell; y/=Cell;
    if(x>=Columns) return 0;
    const int n=1+x+y*Columns;
    return n<=Floors?n:0;
}

// ---- a floor -------------------------------------------------------------------------------------------------
enum Kind { Garden, Library, Clockwork, Wind, Mirror, Storm, Kinds, Arena=Kinds, Top };
// The hall's footprint (zone-local, round the zone's middle): x runs from the landing (west) to the stair up (east).
constexpr int HalfX=56, HalfY=40, Balcony=48, Reach=64;
struct Floor {
    int n=0, kind=Garden, dress=Garden, look=-1, height=22;
    unsigned key=0;
    bool guardian=false, top=false, north=false, south=false, inscription=false;
};
// The kept DeepFloors.h biomes each kind of hall is dressed in, gentlest first (a floor draws from the first
// two, and from one more every forty floors).
inline int biomes(int kind,const unsigned char *&list)
{
    static constexpr unsigned char garden[]={0,9,8,33,65,99,72}, library[]={10,35,68,85,78,87},
        clockwork[]={17,24,52,67,13}, wind[]={25,27,53,98,72}, mirror[]={11,34,27,76,95}, storm[]={28,18,45,71,96};
    switch(kind) {
    case Garden: list=garden; return int(sizeof(garden));
    case Library: list=library; return int(sizeof(library));
    case Clockwork: list=clockwork; return int(sizeof(clockwork));
    case Wind: list=wind; return int(sizeof(wind));
    case Mirror: list=mirror; return int(sizeof(mirror));
    default: list=storm; return int(sizeof(storm));
    }
}
inline int biomeFor(int kind,unsigned key,int floor)
{
    const unsigned char *list=nullptr;
    const int count=biomes(kind,list);
    const int open=(std::min)(count,2+floor/40);
    return list[mix(key^0x42494f4du,floor,kind)%unsigned(open)];
}
inline Floor floorPlan(unsigned towerKey,int n)
{
    Floor f;
    f.n=n; f.key=mix(towerKey^0x464c4f52u,n,77);
    const int segment=(n-1)/Every;
    // The segment's own kind dresses its guardian's round hall; the other floors step through the kinds,
    // never the same kind twice running.
    const int signature=int(mix(towerKey^0x5345474du,segment,3)%unsigned(Kinds));
    if(n>=Floors) {
        f.kind=f.dress=Top; f.top=true; f.height=0;
        f.look=biomeFor(Wind,towerKey,n);
        return f;
    }
    if(n%Every==0) {
        f.kind=Arena; f.dress=signature; f.guardian=true; f.height=28;
        f.look=biomeFor(signature,towerKey,n);
        return f;
    }
    // Each run of nine shows every kind, in its own order (the first three twice), never one twice running.
    int order[Kinds];
    for(int i=0;i<Kinds;++i) order[i]=i;
    for(int i=Kinds-1;i>0;--i) {
        const int j=int(mix(towerKey^0x53544550u,segment,i)%unsigned(i+1));
        const int t=order[i]; order[i]=order[j]; order[j]=t;
    }
    const int k=order[((n-1)%Every)%Kinds];
    f.kind=f.dress=k;
    static constexpr int heights[Kinds]={22,20,24,18,22,24};
    f.height=heights[k];
    f.look=biomeFor(k,towerKey,n);
    // About one floor in three opens onto a balcony (the wind galleries are open all along).
    if(k!=Wind) {
        const unsigned b=mix(f.key,0x42414c,1);
        if(b%3u==0) { f.north=(b>>4)%3u!=1; f.south=(b>>4)%3u!=0; }
    }
    f.inscription=mix(f.key,0x494e53,2)%5u==0;
    return f;
}

// ---- the tower outside (local to its middle; h from the plinth's top) --------------------------------------
constexpr int Shaft=360, Crown=440, HallR=22, HallH=22, Plinth=46, Apron=50;
enum Part : unsigned char { Keep, Air, Stone, Trim, Glow, Dark, Step, HallAir, Fill };
inline int octagon(int x,int y)
{
    const int ax=x<0?-x:x, ay=y<0?-y:y;
    return (std::max)((std::max)(ax,ay),(ax+ay)*29/41);
}
inline int shaftRadius(int h) { return 30-16*(std::max)(0,(std::min)(h,Shaft))/Shaft; }
// door: the face the door opens on (0 +x, 1 +y, 2 -x, 3 -y). (u, v): u out through the door, v across it.
inline void toUV(int door,int x,int y,int &u,int &v)
{
    u=x; v=y;
    if(door==1){u=y;v=-x;} else if(door==2){u=-x;v=-y;} else if(door==3){u=-y;v=x;}
}
inline void fromUV(int door,int u,int v,int &x,int &y)
{
    x=u; y=v;
    if(door==1){x=-v;y=u;} else if(door==2){x=-u;y=-v;} else if(door==3){x=v;y=-u;}
}
// The ground hall's fittings, in (u, v): the first stair climbs from u=-12 to the dark arch at u=-21.
constexpr int StairFoot=-12, StairTop=-19, CrystalV=12, TallyV=-14;
inline Part towerPart(int x,int y,int h,unsigned key,int door)
{
    const int o=octagon(x,y), ax=x<0?-x:x, ay=y<0?-y:y;
    int u=0,v=0;
    toUV(door,x,y,u,v);
    const int av=v<0?-v:v;
    // The plinth: an octagon of dressed stone on a deep foundation, a step round its edge.
    if(h<=0) {
        if(o>Apron || h<-14) return Keep;
        if(o>Plinth) return h==0?Air:h==-1?Step:Fill;
        return h==0?((x+y)%7==0 || o==Plinth?Trim:Stone):Fill;
    }
    if(h<=Shaft) {
        const int r=shaftRadius(h);
        if(o>r) {
            // Eight buttresses on the corners, sloping off below the first gallery.
            const int fin=ax-ay;
            if(fin>=-1 && fin<=1 && o<=r+5 && h<=64-(o-r)*8) return h%24==0?Trim:Stone;
            // Four galleries ring the shaft; a low parapet holds their edge.
            static constexpr int galleries[]={64,144,224,304};
            for(int g:galleries) if(h>=g && h<=g+2 && o<=r+3) return h==g?Trim:(o==r+3?Stone:Air);
            // The country is cut back round the foot, so no hill buries the plinth.
            return o<=Apron && h<=40?Air:Keep;
        }
        // The ground hall.
        if(o<=HallR && h<=HallH) {
            // The dark arch the first stair climbs into, cut into the back wall.
            if(u<=-HallR+1 && av<=4 && h>=StairFoot-StairTop && h<=HallH-5)
                return av<=3 && h>StairFoot-StairTop && h<HallH-5?Dark:Trim;
            if(u>0 && av<=2 && h<=9) return HallAir;   // the door's passage through the hall's own wall
            if(o>=HallR-1 || h==HallH) return Stone;
            // The first stair, against the back wall, up to a dark arch.
            if(u<=StairFoot && u>=StairTop-1 && av<=3) {
                const int top=(std::min)(StairFoot-u+1,StairFoot-StairTop+1);
                return h<=top?Step:HallAir;
            }
            // Eight pillars, none in the way of the door or the stair.
            if(o==16 && (ax==0 || ay==0 || ax==ay) && av>4) return h==HallH-1?Trim:Stone;
            // The crystal's pedestal and the climbers' wall.
            if(u>=-1 && u<=1 && v>=CrystalV-1 && v<=CrystalV+1 && h==1) return Trim;
            return HallAir;
        }
        // The door: a passage through the wall, framed at its face.
        if(u>0 && av<=2 && h<=9 && o>HallR-3) return HallAir;
        if(u>0 && av<=3 && h<=10 && o>=r-1) return Trim;
        // Each story: a band, and windows lit from inside on the four great faces.
        const int story=h%24;
        if(o>=r-1 && (story==0 || story==1)) return Trim;
        if(o==r && h>=24 && story>=9 && story<=14) {
            int along=-1;
            if(ax==o && ax>=ay+3) along=ay; else if(ay==o && ay>=ax+3) along=ax;
            if(along>=0 && along<=r-6 && along%7==3) return (h/24)%3==2?Dark:Glow;
        }
        return Stone;
    }
    // The crown: broken battlements, then stones that float apart, each ring higher, smaller and sparser.
    if(h<=Shaft+6) {
        const int r=shaftRadius(Shaft);
        if(o>r) return Keep;
        if(o>=r-1) return ((x+y+h)&3)<2 || h<=Shaft+2?Stone:Keep;
        return h==Shaft+1?Trim:Keep;
    }
    static constexpr int rings[][3]={{374,15,3},{390,12,4},{408,10,5},{424,7,7},{438,4,11}};
    for(const auto &ring:rings) {
        if(h<ring[0] || h>ring[0]+1) continue;
        if(o<ring[1]-2 || o>ring[1]) return Keep;
        const unsigned cell=mix(key^0x464c4f41u,(x+64)/3+ring[0],(y+64)/3);
        return cell%unsigned(ring[2])==0?((cell>>8)%5u==0?Glow:Stone):Keep;
    }
    return Keep;
}
// ---- passages (ServerUpdates::ScarPassage reply, host to one traveler) ------------------------------------
// Arrive:   move 1 (the traveler is carried; position), depth the floor, deepest the highest floor reached,
//           anchor the attuned floor, layer the kind, archiveDone the biome, discoveries ArriveFlags.
// Leave:    move 1, position the ground hall, depth the floor left (0 the ground hall).
// Sealed:   depth the floor (its guardian still stands).
// Attune:   move 0 attuned (archiveDone the relic given + 1, 0 none), 1 the guardian still stands, 2 already;
//           depth the floor, anchor the attuned floor.
// Crystal:  the ground hall's crystal, move 0: no attuned floor yet (the carry is an Arrive page).
// Tally:    deepest, anchor, discoveries the guardians felled.
// Words:    an inscription: depth the floor, layer the kind, discoveries a line.
// Guardian: depth the floor, archiveDone the biome (the guardian fell on the traveler's floor).
// Topmost:  depth Floors, archiveDone the relic given + 1 (0 none).
// Waiting:  the stair could not find its floor (the zone never came).
constexpr int ArrivePage=0x45545001, LeavePage=0x45545002, SealedPage=0x45545003, AttunePage=0x45545004,
    CrystalPage=0x45545005, TallyPage=0x45545006, WordsPage=0x45545007, GuardianPage=0x45545008,
    TopmostPage=0x45545009, WaitingPage=0x4554500a, FloorsPage=0x4554500b, RubbingPage=0x4554500c;
inline bool page(int reply) { return reply>=ArrivePage && reply<=RubbingPage; }
enum ArriveFlags { NewHighest=1, NewKind=2, ByCrystal=4, FirstClimb=8 };

// ---- relics: one for each milestone, given on attuning there (the last at the top) ---------------------------
constexpr unsigned RelicMark=0x45545200u;
constexpr int Relics=18;
inline int relicFloor(int i)
{
    static constexpr short floors[Relics]={10,20,30,40,50,70,100,150,200,250,300,400,500,600,700,800,900,1000};
    return i>=0 && i<Relics?floors[i]:0;
}
inline int relicAt(int floor) { for(int i=0;i<Relics;++i) if(relicFloor(i)==floor) return i; return -1; }

// ---- host and generation (EndlessTower.cpp) ----------------------------------------------------------------
using Point=plasma::Vector<3,Fixed>;
// The world's one tower (on=false: none). x, y its middle (a zone's middle), grade its plinth's top, door the face
// its door opens on (towards the first village), level the country's encounter level there.
struct Site { bool on=false; int x=0,y=0,zx=0,zy=0,grade=0,door=0,level=1; unsigned key=0; };
unsigned towerKey(int generationSeed);
Site site(World &);
void build(World &,Zone &);                            // WorldGeneration: the tower's zone and the floors' zones
void operate(World &,Zone &,Creature &,const Interaction &,ServerUpdates &,std::set<Zone *> *changed=nullptr);    // host: a station used
void step(World &,const std::list<Creature *> &players,ServerUpdates &);         // host, every update
void forget(World &);
void guardianFell(World &,const Creature &,ServerUpdates &);                     // host, World::applyHit
bool revival(World &,const Point &position,Point &out);  // World::respawnPosition: a fall on a floor
Item relic(int index,int level);
const wchar_t *relicName(const Item &);
const wchar_t *relicNameAt(int index);
const wchar_t *label(int tag);
const wchar_t *kindName(int kind);
int onFloor(World &,const Point &position);            // the floor a point stands on (0: none)
bool floorMusic(World &,const Point &position,int &look,int &tier);
bool place(World &,const Point &position,std::wstring &placeName,std::wstring &detail);
// ---- client (EndlessTowerView.inl, compiled in GameController.cpp): endless_tower::receive(GameController&,
// passage) and endless_tower::view(GameController&,ms) are defined there; drawFar (the spire seen from far off,
// GameControllerRender.cpp after the whales) too. ----
void drawFar(GameController &,const plasma::Matrix<float> &view);
}}
