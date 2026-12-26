#include "AmberGarden.h"
#include "cube/WollayLandGeneration.h"
#include "cube/FoeBolt.h"
#include "cube/KeeperView.h"
#include "cube/WollayAtlas.h"
#include "cube/WalkPathBehavior.h"
#include "cube/CavernWorksites.h"
#include "cube/UnderlandLight.h"
#include "cube/CavernPools.h"
#include "cube/CaveFoliage.h"
#include "cube/FoeContrast.h"
#include <cwctype>
#include <cwchar>
#include "cube/CombatBehavior.h"
#include "cube/CampAid.h"   // patch 755: a camp's adventurers answer a fight near their fire (Underfolk.inl)
#include "cube/SequentialBehavior.h"
#include "cube/MineShift.h"
#include "cube/Fieldcraft.h"
#include "cube/Mycology.h"
#include "cube/TownDepths.h"
#include "cube/DepthEncounter.h"
#include "DepthRun.h"
#include "cube/CavernRefrain.h"
#include "cube/Lifeways.h"
#include "cube/GalleryFossils.h"
#include "cube/DungeonBossRuntime.h"
#include "cube/CaveWildlife.h"
#include "cube/DungeonHabitat.h"
#include "cube/CavernSocial.h"
#include "cube/MineCounter.h"
#include "cube/DeepTownWorks.h"
#include "cube/GuildSurveyFinds.h"
#include "cube/WollayScar.h"
#include "cube/Abyss.h" // 2.2.39 the Abyss
#include "cube/WollayFishing.h"
#include "cube/CavernRelief.h"
#include "cube/FloorSkyLine.h"   // 2.2.12: the floor skies' cut (skyHideTable)
#include <climits>
#include "cube/DeepVeins.h"
#include "cube/DepthCover.h"
#include "cube/WollayCaves.h"
#include "cube/OreBlocks.h"
#include "cube/MinerStock.h"
#include "cube/CavernBands.h"
#include "cube/CavernGuard.h"
#include "cube/MineLamplight.h"
#include "cube/CavernTraps.h"
#include "cube/ParticleIds.h"
#include "cube/TownGuild.h"
#include "cube/TownGuildGoods.h"
#include "cube/SurfaceShrines.h"
#include "cube/WollayLands.h"
#include "cube/WollayResidents.h"
#include "cube/SettlementTier.h"
#include "cube/World.h"
#include "cube/SpellSounds.h"
#include "cube/WorldBlocks.h"
#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/CreatureIds.h"
#include "cube/SoundIds.h"
#include "cube/ServerUpdates.h"
#include "cube/BytesIO.h"
#include <algorithm>
#include <mutex>
#include <memory>
#include <filesystem>
#include <fstream>
#include <cmath>
#include <cstring>
#include <string>
#include <string_view>

namespace cube { namespace town_depths {
namespace worksites { const char *floorSpecialist(int look); const wchar_t *advice(const char *name); }
namespace {
using Color = plasma::Vector<3,unsigned char>;
struct Gallery {
    const char *name, *warden, *swarm, *hunter, *crew;
    int bossRace, swarmRace, hunterRace;
    Color wall, ground, vein, glow;
    float haze;
};
const Gallery galleries[ThemeCount] = {
    {"Prism Quarry", "Violet Resonator", "Glassback Beetle", "Chime Rockling", "Facet Cutter",
     RaceGolem,RaceBarkBeetle,RaceRockling,{63,56,90},{93,84,116},{91,137,170},{126,227,254},.37f},
    {"The Brass Works", "Keeper of Teeth", "Ratchet Bones", "Blind Locksmith", "Spring Winder",
     RaceMinotaur,RaceSkeleton,RaceInsectGuard,{78,62,45},{104,87,60},{148,108,59},{245,184,79},.23f},
    {"Stillwater Reach", "Pearlback Matron", "Cistern Crab", "Blind Spitter", "Ferry Keeper",
     RaceSeaCrab,RaceCrab,RaceSpitter,{44,66,87},{64,100,116},{74,140,146},{111,239,199},.29f},
    {"The Root Commons", "Rootbound Elder", "Pollen Runner", "Knotted Bramble", "Root Tender",
     RaceDevourer,RaceLeafRunner,RacePlantCreature,{55,70,52},{79,88,55},{101,138,81},{189,229,127},.24f},
    {"Cinder Exchange", "Bellows Regent", "Coal Flea", "Soot Imp", "Bellows Smith",
     RaceEmberGolem,RaceFireBeetle,RaceImp,{72,51,55},{93,68,61},{142,79,50},{253,145,66},.32f},
    {"The Midnight Vault", "The Last Notary", "Inkwing Bat", "Veiled Mourner", "Archive Warden",
     RaceLich,RaceBat,RaceFrightener,{48,48,73},{70,72,94},{95,100,146},{160,173,253},.20f}
};

constexpr int Width = 70, Length = 49, Pitch = 20, First = 24;
// 2.2.17: a floor beast kept at one of its floor's foe posts (CavernSignature.inl): it appears when a
// traveler comes within this many blocks of the post (under 90, so FoeSpawns never holds it back; the client
// fades it in), and patrolPlace sets it about the post (CavernPatrols.inl).
constexpr float PostRadius = 76.f;
// The foe posts of a designed floor (floor-local), in the grid's order: x, y, and 1 for a post of harder beasts
// (2.2.18: a side region's hoard; Spot owner bit 0x40, CavernSignature.inl).
std::vector<std::array<int,3>> postsOf(const caverns::Plan &p) {
    std::vector<std::array<int,3>> posts;
    if(!p.landscape || p.look<0)return posts;
    for(const auto &q:caverns::landscape::grid(p,false).spots)
        if(q.kind==caverns::landscape::Post)posts.push_back({q.x,q.y,(q.owner&0x40)?1:0});
    return posts;
}
int actorTag(const Zone &z,int floor,Role role) {
    int theme=z.m_depthPlan.themes[floor];
    return ActorMark | ((theme==floor ? 0 : theme+1)<<12) | (floor<<8) | role;
}
Plan recordPlan(World &w,const Region::Record &r) {
    int cx=int(r.center[0]),cy=int(r.center[1]);
    const int footprintSeed=r.radius==300.f?r.seed:w.m_generationSeed;
    Plan plan=makePlan(w.m_generationSeed,wollay::townPlan(footprintSeed,cx,cy,r.radius),
                       w.usesLegacyTownDepths(cx,cy));
    plan.world=w.getSeed(); // 2.2.20: the theme deal's salt mixes it (TownDepthPlan.h dealSalt)
    // 2.2.8 tall lands (landscape worlds): each floor is twice as tall, so a town keeps fewer of
    // them within the same column budget, still deepest under the great cities: villages 3,
    // towns 4-5, cities 6-8 (was 3-5, 6-9, 10-14). Themes keep their dealt order.
    if(w.m_livingGeography && w.m_marketTerritories>=7 && plan.count>3)
        plan.count=std::min(plan.count,3+(plan.count-3)*5/11);
    // 2.2.11 (the player: "each floor one fixed theme ... floor 1 basic and simple, deeper floors more
    // awesome"): each floor of a revision-7 town is dealt one theme of the deep_floors catalog for its
    // depth tier (DeepFloors.h), seeded by the town; the floor's habitat is that theme's.
    if(w.m_livingGeography && w.m_marketTerritories>=7 && !w.usesLegacyTownDepths(cx,cy)) {
        const unsigned key=deep_floors::townKey(cx,cy,dealSalt(plan));
        for(int f=0;f<plan.count;++f) {
            const int look=deep_floors::themeOf(key,f,plan.count);
            if(look>=0)plan.themes[std::size_t(f)]=static_cast<unsigned char>(deep_floors::themes[look].base);
        }
    }
    return plan;
}
// 2.2.11: the catalog theme of a revision-7 town's floor, or -1 (older worlds).
int lookOf(const Zone &z,int floor) {
    if(!z.m_cavernLandscape || floor<0 || floor>=z.m_depthPlan.count)return -1;
    // relief() asks for every column carved; the deal is remembered per town (per thread).
    struct Dealt {int x=-1,y=-1,salt=0,count=0;signed char look[MaxFloors]{};};
    thread_local Dealt last;
    const int dealt=dealSalt(z.m_depthPlan); // 2.2.20: the generation seed and the world's own seed
    if(last.x!=z.m_depthTownX || last.y!=z.m_depthTownY || last.salt!=dealt || last.count!=z.m_depthPlan.count) {
        const unsigned key=deep_floors::townKey(z.m_depthTownX,z.m_depthTownY,dealSalt(z.m_depthPlan));
        for(int f=0;f<z.m_depthPlan.count && f<MaxFloors;++f)
            last.look[f]=static_cast<signed char>(deep_floors::themeOf(key,f,z.m_depthPlan.count));
        last.x=z.m_depthTownX;last.y=z.m_depthTownY;last.salt=dealt;last.count=z.m_depthPlan.count;
    }
    return last.look[floor];
}
const deep_floors::Theme *themeAt(const Zone &z,int floor) {
    const int look=lookOf(z,floor);
    return look>=0?&deep_floors::themes[look]:nullptr;
}
// The theme's foe or keeper a town actor of a themed floor is (by its role and race), or null
// (older worlds, field specimens, people).
const deep_floors::Foe *themedFoe(int look,unsigned key,int floor,const plasma::Vector<3,int> &home,int race) {
    const int tag=home[2];
    if(look<0 || look>=deep_floors::Count || !combatActor(tag))return nullptr;
    const auto &t=deep_floors::themes[look];
    if(roleOf(tag)==Sentinel) {
        const auto &k=t.keepers[deep_floors::keeperOf(key,floor)];
        return k.race==race?&k:nullptr;
    }
    // A race match with a retired floor variant must not repaint a native
    // visitor or replace its body. Named roster bodies are resolved first.
    if(fieldcraft::kind(home)>=0 || cave_wildlife::nativeRace(look,race))return nullptr;
    for(const auto &f:t.foes)if(f.race==race)return &f;
    return nullptr;
}
const deep_floors::Foe *themedFoe(const Zone &z,const plasma::Vector<3,int> &home,int race) {
    if(!marked(home[2]) || !z.m_cavernLandscape)return nullptr;
    const int f=floorOf(home[2]);
    return themedFoe(lookOf(z,f),deep_floors::townKey(z.m_depthTownX,z.m_depthTownY,dealSalt(z.m_depthPlan)),f,home,race);
}
// The floor's rock, ground, vein and glow: its theme's, over its habitat's gallery.
const Gallery &themedGallery(int look) {
    static const std::vector<Gallery> made=[]{
        std::vector<Gallery> all;
        for(int i=0;i<deep_floors::Count;++i) {
            const auto &t=deep_floors::themes[i];
            Gallery g=galleries[std::clamp(t.base,0,ThemeCount-1)];
            g.name=t.name;
            g.wall=Color(t.wall[0],t.wall[1],t.wall[2]);g.ground=Color(t.ground[0],t.ground[1],t.ground[2]);
            g.vein=Color(t.vein[0],t.vein[1],t.vein[2]);g.glow=Color(t.glow[0],t.glow[1],t.glow[2]);
            all.push_back(g);
        }
        return all;
    }();
    return made[std::size_t(std::clamp(look,0,deep_floors::Count-1))];
}
const Gallery &paletteOf(const caverns::Plan &p) {
    if(p.look>=0 && p.look<deep_floors::Count)return themedGallery(p.look);
    return galleries[std::clamp(p.theme,0,ThemeCount-1)];
}
Plan townPlanAt(World &w,int cx,int cy) {
    if (w.m_layoutSource==LayoutSource::LegacyHost || (!w.m_client && !w.shownWorld())) return {};
    if (auto *zone=w.zone(cx/256,cy/256)) {
        if (zone->m_depthTownX==cx && zone->m_depthTownY==cy) return zone->m_depthPlan;
    }
    auto *r=w.getRecord(cx/2048,cy/2048);
    if (!r || r->kind!=Region::Record::SceneryCity || int(r->center[0])!=cx || int(r->center[1])!=cy) return {};
    return recordPlan(w,*r);
}
int sign(int floor) { return floor % 2 ? -1 : 1; }
// 2.2.8: landscape floors are 72 apart, the first 72 under the grade (caverns::landPitch).
int pitchOf(const Zone &z) { return caverns::floorPitch(z.m_cavernLandscape); }
int base(const Zone &z,int floor) {
    return z.m_cavernRelief ? z.m_depthGrade-caverns::floorToe(z.m_cavernLandscape)-floor*pitchOf(z) : z.m_depthGrade-First-floor*Pitch;
}
int ax(const Zone &z,int floor,int x) { return z.m_depthTownX+sign(floor)*x; }
// Patch 712 (the player, 2026-12-07): the floors of a town with themed floors are linked end to end (GrandStair.inl
// link_stair; CavernLandscape.inl linkedLand). Each floor is laid out about its own origin, the head of its stair,
// and runs the opposite way to the floor over it; its grid is stored in town-relative rows (landscape::setDown),
// so whatever reads a floor's grid needs nothing new. Only what is worked out from a row itself (how far along the
// stair it is, which way the land runs) asks here.
bool linked(const Zone &z) { return z.m_cavernLandscape && z.m_depthPlan.count>0 && lookOf(z,0)>=0; }
int linkScale(int level) { return std::clamp((std::max(1,level)-1)/12,0,4); }
const caverns::landscape::LinkedLand &linkedLandOf(int floors,int scale) {
    struct Held {int floors=-1,scale=-1;caverns::landscape::LinkedLand land;};
    thread_local Held held;
    if(held.floors!=floors || held.scale!=scale) {
        held.land=caverns::landscape::linkedLand(floors,scale);held.floors=floors;held.scale=scale;
    }
    return held.land;
}
// Which way floor f's land runs from its origin (toward +y), and the town-relative row of that origin.
bool northOf(const Zone &z,int f) {
    const bool town=mine_country::northernTown(z.m_depthTownY);
    return linked(z)?town!=((f&1)!=0):town;
}
int originOf(const Zone &z,int f) {
    if(!linked(z))return 0;
    const auto &land=linkedLandOf(z.m_depthPlan.count,z.m_depthScale);
    return (mine_country::northernTown(z.m_depthTownY)?1:-1)*land.shift[std::size_t(std::clamp(f,0,MaxFloors-1))];
}
// The town-relative row v rows along floor f's stair from its origin, and how far along a row is.
int stairRow(const Zone &z,int f,int v) { return originOf(z,f)+caverns::grand_stair::yAt(northOf(z,f),v); }
int stairAlong(const Zone &z,int f,int y) { return caverns::grand_stair::along(northOf(z,f),y-originOf(z,f)); }
// Patch 712 (the player: "Make it so enemies aren't literally right outside the safe camp area for the dungeons"): the
// foe posts a linked floor's beasts keep, none within sixty rows of the far side of its Landing.
std::vector<std::array<int,3>> postsFor(const Zone &z,int f);
// The scale of a town's linked floors by its record (-1: its floors are not linked).
int townLinkScale(World &w,const Region::Record &r,const Plan &plan) {
    if(!w.m_livingGeography || w.m_marketTerritories<7 || plan.count<=0)return -1;
    const unsigned key=deep_floors::townKey(int(r.center[0]),int(r.center[1]),dealSalt(plan));
    return deep_floors::themeOf(key,0,plan.count)>=0?linkScale(r.level):-1;
}
bool owns(const Zone &z,int x,int y) { return x/256==z.m_position[0] && y/256==z.m_position[1]; }
caverns::Plan relief(const Zone &z,int floor);
// A linked floor's keeper's gate (KeeperGate.inl).
struct GateSite {bool valid=false,below=false;int gateW=0;};
GateSite gateSite(const Zone &z,int f);
int gateRow(const Zone &z,int f,const GateSite &s,int w);
std::vector<std::array<int,3>> postsFor(const Zone &z,int f) {
    auto posts=postsOf(relief(z,f));
    if(!linked(z))return posts;
    const int clear=caverns::grand_stair::Foot+caverns::grand_stair::Reach+60;
    std::vector<std::array<int,3>> kept;
    for(const auto &p:posts)if(stairAlong(z,f,p[1])>=clear)kept.push_back(p);
    return kept.size()>=4?kept:posts;
}
bool box(int x,int y,int a,int b,int halfX,int halfY) { return std::abs(x-a)<=halfX && std::abs(y-b)<=halfY; }
bool oval(int x,int y,int a,int b,int rx,int ry) {
    const int dx=x-a,dy=y-b;
    return dx*dx*ry*ry+dy*dy*rx*rx<=rx*rx*ry*ry;
}
bool lake(int x,int y) {
    return oval(x,y,2,-22,15,8) || oval(x,y,20,25,10,7);
}
int floorHeight(int f,int x,int y) {
    if(f==2 && lake(x,y)) return -3;
    if ((f==0 || f==3 || f==4) && oval(x,y,2,-22,18,10))
        return std::min(3,(10-std::abs(y+22))/3);
    return 0;
}
// Excavated spaces form two loops between the miners' landing and the sentinel's hall.
bool openColumn(int f,int x,int y,unsigned townKey) {
    const int bend = (int)((townKey>>(f*3))&7)-3;
    if (std::abs(y)<=3 && x>=-52 && x<=53) return true;
    if (oval(x,y,-40,0,15,15) || oval(x,y,39,0,15,17)) return true;
    if (box(x,y,-36,7,6,17) || box(x,y,37,-5,6,22)) return true;
    if (std::abs(y-(23+bend))<=4 && x>=-43 && x<=38) return true;
    if (std::abs(y-(-22+bend))<=4 && x>=-39 && x<=42) return true;
    if ((std::abs(x+35)<=4 || std::abs(x-35)<=4) && std::abs(y)<=27) return true;
    return oval(x,y,1,-22,23,13) || oval(x,y,16,25,20,12) || box(x,y,-24,23,14,9);
}
bool feature(int f,int x,int y,int k,unsigned key) {
    if (std::abs(y)<=4 || std::abs(x)>24 || y>0 || std::abs(y+22)>10) return false;
    const int nx=(x+77)%12-6, ny=(y+67)%13-6;
    if (f==0) return nx*nx+ny*ny <= std::max(0,9-k) && k<=6;
    if (f==1 || f==5) return ((x+63)%12==0 && (y+55)%8==0) || (k==8 && (x+63)%12==0);
    if (f==3) return (nx*nx+ny*ny<=2 && k<7) || (nx*nx+ny*ny<=12 && k>=6 && k<=7);
    if (f==4) return (nx==0 && ny==0 && k<=7) || (k==7 && nx==0);
    return false;
}
// The floor-local box a town's floors may use (x is mirrored per floor, so the box is
// symmetric in x). 2.2.6 landscape worlds: the underlands' reach (the first floor's,
// the widest); otherwise the 2.2.5 country.
struct LandBox {int wide,south,north;};
LandBox landBox(bool living,bool landscape,bool northMine,int floors,int scale=-1) {
    LandBox b{living?mine_country::width:Width,living && !northMine?mine_country::south:Length,
              northMine?mine_country::north:living?underway::north:Length};
    if(!living || !landscape || floors<=0)return b;
    if(scale>=0) {
        // Patch 712: linked floors zigzag; the box is everything any of them reaches.
        const auto &land=linkedLandOf(floors,scale);
        const int ahead=land.hi+2,behind=2-land.lo;
        b.wide=std::max(b.wide,land.wide);
        if(northMine){b.north=std::max(b.north,ahead);b.south=std::max(b.south,std::max(46,behind));}
        else {b.south=std::max(b.south,ahead);b.north=std::max(b.north,std::max(74,behind));}
        return b;
    }
    const auto r=caverns::landscape::reach(floors,true);
    b.wide=std::max(b.wide,r.wide);
    if(northMine){b.north=std::max(b.north,44+r.ahead);b.south=std::max(b.south,std::max(46,44+r.behind));}
    else {b.south=std::max(b.south,44+r.ahead);b.north=std::max(b.north,std::max(74,52+r.behind));}
    return b;
}
LandBox landBox(const Zone &z) {
    return landBox(z.m_cavernRelief,z.m_cavernLandscape,z.m_cavernRelief && mine_country::northernTown(z.m_depthTownY),
                   z.m_depthPlan.count,linked(z)?int(z.m_depthScale):-1);
}
caverns::Plan relief(const Zone &z,int floor) {
    const int theme=z.m_depthPlan.themes[floor];
    unsigned key=caverns::hash(unsigned(z.m_depthTownX),z.m_depthTownY,z.m_depthPlan.salt);
    key=caverns::hash(key,floor,theme);
    int variant=(floor<ThemeCount || (key&1)==0)?theme:6+int((key>>12)%4);
    if(z.m_cavernVariety && floor>=ThemeCount) {
        // A gallery family met again below never repeats its upper formation, and
        // each later return takes the next deep landform in a town-seeded rotation.
        const unsigned town=caverns::hash(unsigned(z.m_depthTownX),z.m_depthTownY,z.m_depthPlan.salt);
        variant=6+int((caverns::hash(town,theme,0x5d)+unsigned(floor/ThemeCount-1))%4u);
    }
    auto p=caverns::plan(key,theme,variant);
    p.countryNorth=mine_country::northernTown(z.m_depthTownY);
    p.varied=z.m_cavernVariety;
    p.landscape=z.m_cavernLandscape;
    p.top=floor==0;
    p.depth=floor;
    p.look=lookOf(z,floor);
    if(p.landscape && linked(z)) {
        // Patch 712: a linked floor's own reach, direction and origin.
        const auto &land=linkedLandOf(z.m_depthPlan.count,z.m_depthScale);
        const auto &r=land.floor[std::size_t(std::clamp(floor,0,MaxFloors-1))];
        p.wide=r.wide;p.ahead=r.ahead;p.behind=r.behind;
        p.linked=true;p.below=floor+1<z.m_depthPlan.count;
        p.countryNorth=northOf(z,floor);p.originY=originOf(z,floor);
    } else if(p.landscape) {
        // 2.2.6 underlands: each floor is a land; the first reaches further round its settlement.
        const auto r=caverns::landscape::reach(z.m_depthPlan.count,floor==0);
        p.wide=r.wide;p.ahead=r.ahead;p.behind=r.behind;
    }
    return p;
}
int surface(const Zone &z,int floor,int x,int y) {
    if(z.m_cavernRelief) return caverns::townColumn(relief(z,floor),x,y).ground;
    return floorHeight(z.m_depthPlan.themes[floor],x,y);
}
Color variation(Color c,unsigned key,int amplitude) {
    int amount=int(key%unsigned(amplitude*2+1))-amplitude;
    for (int i=0;i<3;++i) c[i]=static_cast<unsigned char>(std::clamp(int(c[i])+amount,0,255));
    return c;
}
Block stone(Color c,int type=BlockRock) { return Block(c,static_cast<unsigned char>(type|(1<<BlockFlagInterior))); }
Block air() { return stone({0,0,0},BlockAir); }
Block water() { return Block({69,134,163},BlockWater|(1<<BlockFlagInterior)|(1<<BlockFlagUnderwater)); }

void support(Field &field,int low,int high) {
    int oldBase=field.m_baseZ, oldEnd=oldBase+field.m_size;
    int a=std::min(low,oldBase), b=std::max(high+1,oldEnd);
    if (a==oldBase && b==oldEnd) return;
    field.resize(b-a,oldBase-a);
    // Prior to resizing, the implicit material beneath the original column was solid rock.
    for(int h=a;h<oldBase;++h) field.m_blocks[h-a]=stone({72,70,75});
}
// Patch 704 (the player, 2026-12-07: "I ran it and my game crashed instantly"): making a new world ended in a heap
// fault when the starting town's floors were trimmed (DepthResidency.inl trim). put() wrote wherever it was
// told, so a height outside the column's stored blocks landed in the heap beside them; Windows found the damage
// when the column was freed. A block outside its column is now left unwritten, which is what such a write came
// to before (under a column is rock and over it is open air; the block never became part of the column). The
// first few are recorded in nova\logs\generation.log with the calling line, so the carving that asks for them
// can be found and given its room.
void strayPut(const Field &field,int h,const char *file,int line) {
    static std::atomic<int> seen{0};
    if(seen.fetch_add(1,std::memory_order_relaxed)>=24)return;
    const char *name=file?file:"?";
    for(const char *p=name;*p;++p)if(*p=='\\' || *p=='/')name=p+1;
    if(FILE *f=std::fopen("nova\\logs\\generation.log","ab")) {
        std::fprintf(f,"town_depths::put outside its column: height %d, column holds %d to %d, asked by %s line %d\r\n",
                     h,int(field.m_baseZ),int(field.m_baseZ+field.m_size-1),name,line);
        std::fclose(f);
    }
}
void put(Field &field,int h,const Block &block,const char *file=__builtin_FILE(),int line=__builtin_LINE()) {
    const int at=h-field.m_baseZ;
    if(at<0 || at>=field.m_size){strayPut(field,h,file,line);return;}
    field.m_blocks[at]=block;
}

bool landingLink(int x,int y,bool entry) {
    return box(x,y,entry?-52:52,entry?10:-10,3,2);
}
bool trapCell(int f,int x,int y);
void excavate(Field &field,int baseZ,int f,int x,int y,unsigned key,bool hasDescent) {
    const auto &g=galleries[f];
    const bool entry=landingLink(x,y,true), exit=landingLink(x,y,false);
    if ((x>=50 && x<=53 && y>=-10 && y<=0) || (x>=-53 && x<=-50 && y>=0 && y<=10) ||
        entry || exit || openColumn(f,x,y,key)) {
        const unsigned noise=wollay::landHash(key,x,y);
        const int h=floorHeight(f,x,y), top=9+int((noise>>9)%3);
        const auto floorColor=variation(g.ground,wollay::landHash(key,x/3,y/3),7);
        const bool seam=trapCell(f,x,y) && ((x+y+300)%4==0);
        put(field,baseZ+h,stone(seam?variation(g.vein,noise,5):floorColor));
        for (int n=h+1;n<top;++n) {
            Block b=air();
            if (n<=0 && f==2 && lake(x,y)) b=water();
            if (n>h && feature(f,x,y,n-h,key)) b=stone((n>=5 || (noise&7)==0)?g.glow:g.vein);
            // A pair of timbered bivouacs at the crew landing, with open doors onto the lane.
            if (box(x,y,-37,23,5,5) || box(x,y,-22,23,4,5)) {
                const int cx=x< -30?-37:-22, hw=cx==-37?5:4;
                if ((n==6 && std::abs(y-23)<=5) ||
                    (n<=5 && (std::abs(x-cx)==hw || std::abs(y-23)==5) && !(y==18 && std::abs(x-cx)<=2)))
                    b=stone(n==6?g.vein:Color(119,88,62),BlockBuilding);
            }
            put(field,baseZ+n,b);
        }
        put(field,baseZ+top,stone((x%9==0 && y%11==0)?g.glow:g.wall));
        if (exit && x==54 && hasDescent)
            for (int n=1;n<=11;++n) put(field,baseZ+n,stone(g.vein,BlockBuilding));
    }
}
// A closed stair sleeve connects only the two doorways, never the roof of the landing below.
void descending(Field &field,int high,int y,int x,Color c) {
    if (x<55 || x>59 || y< -10 || y>10) return;
    int h=high-(y+10);
    put(field,h,stone(c,BlockRoad));
    for (int k=1;k<=6;++k) put(field,h+k,air());
    put(field,h+7,stone(c));
}
// backY (2.2.11, land towers): the sign of y on the face at the head of the straight stair, 0 none.
// Patch 731 (the player, 2026-12-09, of a grand capital: the "city dungeon tower ... look[s] the same as like a basic
// ass level 1 town"): with `spire` (the city's own roof colour) the tower over a wide capital's dungeon is
// its great tower. The gatehouse stage every town has is cut in the city's cream stone and roofed with a
// walk behind merlons; a second stage stands on it, seventeen across and twenty tall, with tall windows lit
// from within on every face and a pinnacle at each corner; over that an open crown holds a beacon; and a
// spire in the city's colour, its hips gilded, ends in a gilded point sixty-eight blocks over the street.
constexpr int GrandTowerTop=68;
void tower(Field &field,int grade,int x,int y,bool oldFlights=true,int style=0,int backY=0,const Color *spire=nullptr) {
    int ring=std::max(std::abs(x),std::abs(y));
    if (ring>12) return;
    const bool grand=spire!=nullptr;
    const Color masonry=grand?Color(226,214,186):Color(156,150,133),trim=grand?Color(190,178,152):Color(112,100,84);
    if(!oldFlights) {
        const Color roofs[]={{75,91,104},{111,72,62},{76,106,92},{98,84,105}};
        const Color root=grand?*spire:roofs[unsigned(style)%4], beam=grand?Color(244,236,216):Color(93,70,50), brass(169,138,75),
                    dressed=grand?Color(244,236,216):Color(181,170,143);
        const int lateral=std::min(std::abs(x),std::abs(y));
        const bool corner=lateral>=9;
        auto upper=[&](int h)->Block {
            const Color course(212,200,172),chalk(244,236,216),gold(222,180,72),lamp(255,214,130);
            if(h==20) return ring<=1?stone(gold,BlockBuilding):stone(ring>=9?chalk:course,BlockBuilding);
            if(h==21 && ring==12) return ((x+y)&1)?stone(chalk,BlockBuilding):air();
            if(h<=40) {
                if(ring!=8) return ring<8 && h==40?stone(course,BlockBuilding):air();
                const bool pier=lateral>=7;
                if(!pier && lateral<=1 && h>=25 && h<=33) return stone(lamp,13);
                if(!pier && lateral==2 && h>=24 && h<=34) return stone(chalk,BlockBuilding);
                return stone(h==39?gold:(pier || h==21 || h==34 || h==40)?chalk:h%3==0?course:masonry,BlockBuilding);
            }
            if(h==41) return ring<=9?stone(chalk,BlockBuilding):air();
            if(h<=50) {
                if(ring==8 && lateral==8 && h<=46) return stone(h==46?gold:chalk,BlockBuilding);
                if(ring==6) return lateral<=3 && h<=48-(lateral==3?1:0)?air():stone(h>=49 || lateral>=5?chalk:masonry,BlockBuilding);
                if(ring<=1 && h==42) return stone(gold,BlockBuilding);
                if(ring==0 && h>=43 && h<=47) return stone(h==45?Color(255,236,170):lamp,13);
                if(ring<6 && h==50) return stone(course,BlockBuilding);
                return air();
            }
            if(h<=65) {
                const int reach=7-(h-51)/2;
                if(ring>reach || ring<reach-1) return air();
                return stone(lateral==ring?gold:root,BlockBuilding);
            }
            return ring==0?stone(gold,BlockBuilding):air();
        };
        for(int h=0;h<=(grand?GrandTowerTop:34);++h) {
            Block material=air();
            if(h==0) material=stone(trim,BlockRoad);
            if(ring>=10 && h>0 && h<=19) {
                // Recessed arches on all four faces. Piers carry the box beam
                // above the street, with open paired windows in the gallery.
                bool opening=lateral<=3 && h<=7-lateral/2;
                bool window=(lateral==2 || lateral==3 || lateral==6 || lateral==7) && h>=12 && h<=15;
                if(!opening && !window && (ring<12 || corner || lateral==4 || h==1 || h==9 || h>=18)) {
                    int course=(h/2)%2;
                    bool joint=((lateral+2*course)%5==0 || h%4==0);
                    Color shade=joint?(grand?Color(212,200,172):Color(139,135,120)):masonry;
                    if(h<=2 || (lateral==4 && h<=8) || (h>=5 && h<=8 && lateral<4)) shade=dressed;
                    if(h==9 || h==18 || h==19) shade=beam;
                    material=stone(shade,BlockBuilding);
                }
                if(ring==12 && (lateral==6 || lateral==7) && h>=5 && h<=7)
                    material=stone(h==6?Color(244,193,103):brass,h==6?13:BlockBuilding);
            }
            if(y<=-10 && x>=-8 && x<=-5 && h>=3 && h<=8) {
                // A narrow shuttered opening opposite the bench gives a view
                // of the head of the shaft from the street.
                material=h==8 || x==-8?stone(beam,BlockBuilding):air();
                if(h==3 && y==-12)material=stone(dressed,BlockBuilding);
            }
            // The outer corners have open side lights instead of a solid blind pier.
            if(ring>=10 && lateral>=5 && lateral<=7 && h>=3 && h<=5 &&
               !(y<0 && std::abs(y)>=std::abs(x)))material=air();
            if(grand) {
                if(h>=20) material=upper(h);
                if(ring==0 && h==19) material=stone(Color(255,214,130),13);       // a lamp under the vault
            } else {
            // A stepped slate roof leaves an open lantern at its crown.
            if(ring>=4 && h==20+(12-ring)/2) material=stone(root,BlockBuilding);
            if(ring==4 && h>=24 && h<=28 && lateral>=3) material=stone(beam,BlockBuilding);
            if(ring==0 && h>=25 && h<=27) material=stone(h==26?Color(255,207,109):brass,h==26?13:BlockBuilding);
            if(ring==0 && h>=28 && h<=33) material=stone(brass,BlockBuilding);
            if(ring<=5 && h==29+(5-ring)) material=stone(ring==0?brass:root,BlockBuilding);
            }
            if(corner && ring>=11 && h>=19 && h<=22 && lateral>=10)
                material=stone(h==22?root:dressed,BlockBuilding);
            // 2.2.11 (the player: "the ceiling going down the tower stairs is still super low"): a land's
            // tower has a tall arch the stair's own width at the head of its stair (its back face),
            // ten clear over the street (nine at its shoulders), under a dressed lintel.
            if(backY && ring>=10 && y*backY>=10 && lateral<=5 && h>=1 && h<=11) {
                const int clear=lateral<=3?10:9;
                if(h<=clear)material=air();
                else if(h==clear+1)material=stone(beam,BlockBuilding);
            }
            put(field,grade+h,material);
        }
        return;
    }
    for(int h=0;h<=23;++h) {
        bool door=(std::abs(x)<=3 || std::abs(y)<=3) && h<=7;
        bool walls=ring>=10 && !door && !(h>11 && h<17 && (std::abs(x)<=1 || std::abs(y)<=1));
        bool crenel=h==23 && ((x+15)/3+(y+15)/3)%2==0;
        if(h==0 || (walls && (h<22 || crenel))) put(field,grade+h,stone(h==6 || h==21?trim:masonry,BlockBuilding));
        else put(field,grade+h,air());
    }
    if(!oldFlights) return;
    // Two opposing stone flights share a half landing along the west wall.
    if (std::abs(y)<=5 && x>=-6 && x<=6) {
        int high=y<=-1?grade:grade-12;
        int drop=y<=-1 ? 6-x : x+6;
        int h=high-drop;
        if(y==0 && x!= -6) return;
        put(field,h,stone(trim,BlockRoad));
        for(int k=1;k<=6;++k) put(field,h+k,air());
        if(y<0) for(int k=h+7;k<=grade;++k) put(field,k,air());
    }
}


Color basinColor(basin_craft::Part part,const Gallery &g,int theme) {
    using namespace basin_craft;
    switch(part) {
    case Wood:return {111,83,58};
    case Leaf:return {93,134,87};
    case Gill:return {191,148,105};
    case Copper:return theme==4?Color(168,87,64):Color(172,124,69);
    case Iron:return {92,100,104};
    case Light:return g.glow;
    case Cut:return g.vein;
    default:return g.wall;
    }
}
Color fixtureColor(caverns::Fixture feature,const Gallery &g) {
    using F=caverns::Fixture;
    switch(feature) {
    case F::Wood: return {105,82,67};
    case F::Leaf: return {69,115,76};
    case F::Cap: return {177,90,82};
    case F::Metal: return g.vein;
    case F::Glow: return g.glow;
    default: return g.vein;
    }
}
Color countryColor(underway::Material material,const Gallery &g) {
    switch(material) {
    case underway::Quartz:return {136,123,166};
    case underway::Clay:return {120,86,72};
    case underway::Moss:return {76,111,65};
    case underway::Silt:return {73,110,111};
    case underway::Timber:return {119,87,61};
    case underway::Copper:return {150,108,61};
    case underway::Calcite:return {162,165,137};
    case underway::Cap:return {155,93,79};
    case underway::Gill:return {209,192,129};
    case underway::Ember:return {204,109,62};
    case underway::Slate:return {87,91,112};
    case underway::Wick:return g.glow;
    default:return g.ground;
    }
}
#include "MineBasinCountry.inl"
#include "CavernLandscapeRender.inl"
void cavernColumn(Field &field,int baseZ,const caverns::Plan &p,int x,int y,bool down,int floor,int roofCap=1000) {
    // Polish-revision floors are open country; only the kept fixtures below are classic.
    // 2.2.17: roofCap, the cover cap over the column (carveFloors), for the open landscape columns.
    if(p.landscape && !caverns::landscape::kept(p,x,y)){landscapeColumn(field,baseZ,p,x,y,roofCap);return;}
    const auto c=caverns::townColumn(p,x,y);
    if(!c.open) return;
    // 2.2.8: a land's marks standing on kept columns (the haven's warning signs).
    const caverns::landscape::Grid *keptMarks=p.landscape?&caverns::landscape::grid(p,false):nullptr;
    const auto &countryPlan=caverns::countryOf(p);
    if(!p.landscape && countryPlan.depthY(y)>=29 && !caverns::originalShaft(x,y)){
        const auto outer=mine_country::column(countryPlan,x,y);
        if(outer.region!=mine_country::None){
            outerWorking(field,baseZ,p,countryPlan,outer,c,x,y,floor);
            return;
        }
    }
    const auto &g=paletteOf(p);   // 2.2.11: a themed floor's own rock
    const unsigned hue=caverns::hash(p.seed,x/3,y/3);
    auto growth=caverns::growth(p,x,y);
    const auto &opening=cavern_traps::crossings[p.theme];
    if(std::abs(x-growth.x-opening.x)<=opening.radiusX+4 &&
       std::abs(y-growth.y-opening.y)<=opening.radiusY+4) growth.enabled=false;
    const bool canal=p.theme==2 && stillwater::protectedSpace(x,y);
    const bool shore=p.theme==2 && stairfoot::shape(p.seed,x,y).open;
    if(canal || shore || (p.theme!=2 && caverns::galleryWay(p,x,y)<=3))growth.enabled=false;
    const auto work=caverns::workedBasin(p,x,y);
    if(p.theme!=2 && (work.active || work.road<=4))growth.enabled=false;
    const bool country=!p.landscape && (y>stairfoot::northLimit ||
        (y>=50 && !caverns::originalTownColumn(p,x,y).open));
    if(p.landscape)growth.enabled=false;
    underway::Ground rolling;
    underway::Feature feature{-1,0,0,0,0};
    if(country) {
        const auto &s=caverns::countrySurvey(p);
        rolling=underway::shape(s,x,y);
        feature=underway::feature(s,x,y);
        growth.enabled=false;
    }
    const bool floorboards=canal && stillwater::dock(x,y);
    // The divided cup: dressed rock faces and each district's landmark.
    const auto *quarter=(p.theme!=2 && !p.landscape && !country && caverns::districts::inside(x,y))?&caverns::districts::layout(p):nullptr;
    int lamp=-1,wickFloor=0;
    for(int side=0;side<2;++side) {
        const auto socket=mine_light::sockets[p.theme][side];
        if(std::abs(x-socket.x)+std::abs(y-socket.y)>1)continue;
        lamp=side;
        wickFloor=caverns::townColumn(p,socket.x,socket.y).ground;
        growth.enabled=false;
        break;
    }
    const bool seam=cavern_traps::marked(p.theme,x,y,floor/ThemeCount) && (x+y+240)%3!=0;
    put(field,baseZ+c.ground,stone(variation(seam?g.vein:g.ground,hue,7)));
    // Each old ledge keeps its native grade. The fault crosses the arrival
    // lane into the far rock without displacing a saved fixture.
    const int breakY=(x+14)/4+caverns::wave(x+int(p.seed&15),23)/6;
    const int stratum=std::abs(y-breakY);
    const bool band=!country && (p.theme==0 || p.theme==5) && x>=-46 && x<=40 && stratum<=2;
    if(band && !floorboards && !caverns::arena(x,y))
        put(field,baseZ+c.ground,stone(variation(stratum==0?g.vein:g.wall,hue,6)));
    const int court=deep_work::which(floor,p.theme);
    if(court>=0 && deep_work::emblem(court,x-39,y+9)) {
        const auto &light=deep_work::courts[court].light;
        put(field,baseZ+c.ground,stone(variation(Color(light[0],light[1],light[2]),hue,3),BlockRoad));
    }
    if(work.active) {
        const auto ground=basin_craft::groundMark(p.theme,x-work.site.x,y-work.site.y,work.site.variant);
        if(ground!=basin_craft::Empty)
            put(field,baseZ+c.ground,stone(variation(basinColor(ground,g,p.theme),hue,7)));
    }
    if(shore && c.water<=c.ground && !stairfoot::camp(x,y)) {
        const int mixed=(2*x+y+int(p.seed&15))/5;
        const Color limestone=(mixed&1)?Color(114,131,128):Color(105,117,123);
        put(field,baseZ+c.ground,stone(variation(limestone,hue,8)));
    }
    if(shore && c.water>c.ground) {
        const Color gravel=(hue%5==0)?Color(88,123,122):Color(73,105,111);
        put(field,baseZ+c.ground,stone(variation(gravel,hue,5)));
    }
    if(country && rolling.open) {
        auto soil=underway::soil(p.theme,x,y,c.ground,c.water,rolling.trail);
        put(field,baseZ+c.ground,stone(variation(countryColor(soil,g),hue,6)));
    }
    if(floorboards) {
        const Color pine=(x+65)%3?Color(139,105,73):Color(113,82,61);
        put(field,baseZ,stone(variation(pine,hue,3),BlockRoad));
    }
    for(int h=c.ground+1;h<c.roof;++h) {
        auto material=h<=c.water ? water() : air();
        auto detail=caverns::arena(x,y)?caverns::Fixture::None:caverns::fixture(p.theme,growth,h-c.ground);
        if(detail!=caverns::Fixture::None) material=stone(fixtureColor(detail,g));
        if(band && !work.active && !caverns::arena(x,y) && c.roof-c.ground>=10 &&
           (x+53)%17<=3 && stratum<=1 && h>=c.roof-(stratum?1:3)) {
            material=stone(variation(h==c.roof-3?g.glow:g.vein,hue,3),
                           h==c.roof-3 && (x+53)%17==1?13:BlockRock);
        }
        if(work.active) {
            const auto part=caverns::workedStone(p,work,x,y,c.ground,h);
            if(part!=basin_craft::Empty)
                material=stone(variation(basinColor(part,g,p.theme),hue,5),part==basin_craft::Light?13:BlockBuilding);
        }
        // An open timber lean-to on the far bank. A cutaway eave leaves the
        // crew, their lamp and workbench visible from the other shore.
        if(box(x,y,-37,24,5,4) || box(x,y,-22,24,4,4)) {
            const int center=x< -29?-37:-22,width=center==-37?5:4;
            int eave=6+(y-20)/3;
            bool post=std::abs(x-center)==width && (y==20 || y==28);
            if(p.theme==2) {
                const auto truss=stairfoot::shoreRoof(x,y,h,center,width);
                if(truss!=stairfoot::NoTimber) {
                    const bool tile=truss==stairfoot::Slate || truss==stairfoot::Ridge;
                    const auto wood=truss==stairfoot::Knee?Color(144,108,72):Color(105,77,56);
                    material=stone(variation(tile?(truss==stairfoot::Ridge?g.wall:g.vein):wood,hue,4),BlockBuilding);
                }
            } else if ((post && h<eave) || h==eave || (y==28 && h<=3))
                material=stone(h==eave?g.vein:Color(117,88,65),BlockBuilding);
        }
        // An illuminated plate hangs from the outer roof of the court. The
        // inlaid floor mark has the same shape. The stone under a traveler
        // and the headroom for high-bodied combatants both stay clear.
        if(court>=0 && y==-12 && std::abs(x-39)<=3 && h>=13 && h<=c.roof-1) {
            const auto &lamp=deep_work::courts[court].light;
            if(h<=19 && deep_work::emblem(court,x-39,h-13))
                material=stone(Color(lamp[0],lamp[1],lamp[2]),13);
            else if(std::abs(x-39)==3 || h==13 || h==19)
                material=stone(variation(g.vein,hue,4),BlockBuilding);
        }
        if(canal) {
            const bool pile=std::abs(x)==28 && (y==stillwater::shoreY-4 || y==stillwater::shoreY+3);
            if(pile && h<=4)material=stone(h==4?Color(195,154,91):Color(102,76,56),BlockBuilding);
            if(stillwater::overhead(x,y)) {
                if(std::abs(x)==28 && h<=7)material=stone(h==6?g.glow:Color(108,79,60),BlockBuilding);
                const int sag=std::abs(x)<12?5:std::abs(x)<24?6:7;
                if(h==sag)material=stone({138,113,75},BlockBuilding);
            }
        }
        if(lamp>=0) {
            const auto spot=mine_light::sockets[p.theme][lamp];
            switch(mine_light::part(p.theme,x-spot.x,y-spot.y,h-wickFloor)) {
                case mine_light::Foot: material=stone(g.wall,BlockBuilding);break;
                case mine_light::Stand:material=stone(variation(g.ground,hue,4),BlockBuilding);break;
                case mine_light::Collar:material=stone(g.vein,BlockBuilding);break;
                case mine_light::Pane:material=stone(g.glow,BlockBuilding);break;
                case mine_light::Cap:material=stone(g.vein,BlockBuilding);break;
                default:break;
            }
        }
        // Four waist-high minersÃ¢â‚¬â„¢ lamps mark the camp bounds without closing the view.
        if(caverns::watchlampDistance(x,y)==0 && h<=c.ground+3)
            material=stone(h==c.ground+2?g.glow:h==c.ground+3?g.vein:g.wall,BlockBuilding);
        if(shore) {
            auto bluff=stairfoot::cliff(p.seed,x,y,h);
            if(bluff!=stairfoot::ClearRock) {
                const Color pale(159,155,132),rock(103,120,116),seam(66,83,84),fern(75,104,77);
                const auto tint=bluff==stairfoot::Calcite?pale:bluff==stairfoot::DarkSeam?seam:
                                bluff==stairfoot::FernPocket?fern:rock;
                material=stone(variation(tint,caverns::hash(hue,h/3,y/4),6));
            }
            const auto furnishing=stairfoot::dressing(x,y,h);
            const auto detail=furnishing==stairfoot::None?stairfoot::islet(p.seed,x,y,h,c.ground):furnishing;
            switch(detail) {
            case stairfoot::Timber:material=stone({105,78,58},BlockBuilding);break;
            case stairfoot::Canvas:material=stone(y<36?Color(134,129,92):Color(113,134,116),BlockBuilding);break;
            case stairfoot::Stripe:material=stone(y<36?Color(188,158,99):Color(151,169,136),BlockBuilding);break;
            case stairfoot::Lantern:material=stone({250,181,88},BlockBuilding);break;
            case stairfoot::Fastening:material=stone({130,109,72},BlockBuilding);break;
            case stairfoot::Bedroll:material=stone({114,91,72},BlockBuilding);break;
            case stairfoot::Limestone:material=stone(variation({135,145,139},hue,6));break;
            case stairfoot::Reed:material=stone(variation({101,117,79},hue,5),BlockBuilding);break;
            case stairfoot::Moss:material=stone({126,173,135});break;
            default:break;
            }
        }
        if(p.theme!=2 && !p.landscape && y>=44) {
            auto landmark=caverns::chamberFixture(p,x,y,h-c.ground);
            if(landmark!=caverns::Fixture::None)
                material=stone(variation(fixtureColor(landmark,g),hue,5),BlockBuilding);
        }
        if(quarter) {
            using P=caverns::districts::Piece;
            const auto part=caverns::districts::piece(*quarter,x,y,h,c.ground,c.roof);
            if(part!=P::None) {
                Color tint=g.vein;int type=BlockBuilding;
                switch(part) {
                case P::Stalk:tint={199,187,162};break;
                case P::CapRust:tint={164,72,61};break;
                case P::CapOchre:tint={186,137,72};break;
                case P::CapViolet:tint={106,90,152};break;
                case P::Gill:tint={229,205,146};break;
                case P::Lamp:tint=g.glow;type=13;break;
                case P::Shard:tint={136,123,166};type=BlockRock;break;
                case P::Glint:tint=g.glow;type=BlockRock;break;
                case P::Rib:tint=g.vein;break;
                case P::Root:tint={105,82,67};break;
                case P::Leaf:tint={69,115,76};break;
                case P::Plank:tint={119,87,61};break;
                default:tint=g.wall;type=BlockRock;break;
                }
                material=stone(type==13?tint:variation(tint,hue,5),type);
            }
        }
        if(country && rolling.open) {
            const auto &s=caverns::countrySurvey(p);
            auto part=underway::structure(p.theme,feature,h,c.ground,rolling.trail);
            if(part==underway::Empty)part=underway::floorLife(s,x,y,h,c.ground,rolling.trail);
            // On the fungus stream both rail-free banks carry a living root.
            // Crossing on the root and moving through the water use the same volume.
            if(p.theme==3 && rolling.trail>=3 && h==underway::bridge(p.seed,x,y))
                part=underway::Timber;
            if(part!=underway::Empty)
                material=stone(variation(countryColor(part,g),hue,5),part==underway::Wick?13:BlockBuilding);
        }
        if(down && x==caverns::shaftX && std::abs(y+36)<=3)
            material=stone((h==3 || h==7)?g.glow:g.vein,BlockBuilding);
        if(keptMarks) {
            const auto mark=caverns::landscape::piece(*keptMarks,x,y,h);
            if(mark!=caverns::landscape::Part::None)material=land_paint::part(mark,g,p.theme,caverns::hash(hue,h,7));
        }
        put(field,baseZ+h,material);
    }
    put(field,baseZ+c.roof,stone(variation(g.wall,hue,5)));
}
// These lights belong to the old rail caps and the roof of the descending
// sleeve. The tread and turn area retain their original collision surfaces.
struct StairLamp { int x,y,z; };
constexpr StairLamp turnWicks[]={{-13,5,-6},{18,-5,-14},{-13,-5,-24}};
constexpr StairLamp watchWicks[]={{5,-12,5},{6,-8,4}};
constexpr StairLamp sleeveWicks[]={{58,-35,0},{60,-11,0},{56,12,0},{58,35,0}};
int sleeveLightHeight(int y,int drop=caverns::pitch) {return caverns::stairHeight(y,drop)+8;}
void switchback(Field &field,int high,int x,int y,Color trim,bool quartz,int drop=caverns::pitch) {
    // The sleeve has one opening at either end, on opposite floors. The rest
    // is sealed even when a natural lobe runs alongside it.
    if(x<55 || x>61 || y< -39 || y>39) return;
    int step=high+caverns::stairHeight(std::clamp(y,-36,36),drop);
    put(field,step,stone(trim,BlockRoad));
    if(quartz && x>=60 && std::abs(y)<30) {
        // Twin courses step back into the rock along the outer fault wall.
        // The inner six-wide lane and both cross-floor landings stay free.
        const int course=x==61?3+(y+33)%8/2:1;
        for(int k=1;k<=course;++k)
            put(field,step-k,stone((y+33)%8==0?Color(114,123,150):Color(84,88,104),BlockRock));
    }
    for(int k=1;k<=8;++k) put(field,step+k,air());
    put(field,step+9,stone(trim));
    for(const auto &fixture:sleeveWicks)if(x==fixture.x && y==fixture.y) {
        put(field,step+8,stone({234,182,107},13));
        break;
    }
    if((x==56 || x==60) && (y==-35 || y==-34 || y==34 || y==35))
        put(field,step,stone({165,142,101},BlockRoad));
}
bool westBalconyEdge(int x,int y) {
    return (x==-13 && std::abs(y)<=8) || (x>=-12 && x<=-10 && std::abs(y)==8);
}
void balconyParapet(Field &field,int bed,int y) {
    // A short return at each end catches the turn without narrowing the
    // four original landing columns or closing either adjoining flight.
    const bool pier=(y==0 || std::abs(y)==7);
    put(field,bed-1,stone({104,91,83},BlockBuilding));
    put(field,bed,stone({127,114,99},BlockBuilding));
    put(field,bed+1,stone({137,123,104},BlockBuilding));
    put(field,bed+2,stone(pier?Color(182,148,98):Color(153,137,116),BlockBuilding));
}
#include "TowerGallery.inl"
void towerFlights(Field &field,int grade,int x,int y) {
    if(std::abs(x)>12 || std::abs(y)>7) return;
    const Color stonework(138,126,108), worn(178,158,129), lip(159,141,113), brass(186,151,96);
    // Nine rises per flight, two blocks of tread and six blocks of clear width.
    // Both west balconies wrap around the dividing newel.
    auto stair=[&](int h,bool openTop) {
        put(field,h-1,stone(stonework,BlockBuilding));
        const bool tread=std::abs(x)<9;
        const bool front=tread && ((y<0?(9-x):(x+9))&1)==0;
        const bool boot=std::abs(std::abs(y)-4)<=1;
        const Color nose=front?(boot?worn:lip):stonework;
        put(field,h,stone(!tread && (y==-6 || y==6)?brass:nose,BlockRoad));
        int head=openTop ? grade+6-h : 8;
        for(int k=1;k<=head;++k) put(field,h+k,air());
    };
    int u=std::clamp(x,-9,9);
    if(x<=-9) { stair(grade-27,false); stair(grade-9,true); }
    else if(x>=9) {
        stair(grade-36,false); stair(grade-18,false); stair(grade,false);
    } else if(y<0) {
        int drop=(9-u)/2;
        stair(grade-18-drop,false); stair(grade-drop,true);
    } else if(y>0) {
        int drop=(u+9)/2;
        stair(grade-27-drop,false); stair(grade-9-drop,false);
    }
}

// 2.2.9 (the player on 2.2.8's spiral: "coming down the staircase you face a wall"; "a single
// super-wide staircase that does NOT spiral, straight down into the cave"): one straight stair,
// 11 wide (caverns::grand_stair), from the tower's back arch toward the land to the first
// floor's Landing. Under the tower (its footprint, |x|,|y| <= 12) it is laid here, block by
// block: the tower's foot is solid masonry from the bed to the deck, the lane drops one block a
// row under the deck, the deck is open over its first five treads, with a post-and-rail on the
// open edges, and lamps stand in its walls. Beyond the tower the lane is the land's own ground
// (CavernLandscape.inl) cut through a spine of rock, with lamps in its walls (grandStairLamp).
// The solid blocks under the tower carry no interior flag, so the head of the stair is meshed
// while the camera is still on the street.
void grandStair(Field &field,int grade,int bed,int x,int v) {
    namespace S=caverns::grand_stair;
    if(std::abs(x)>12 || std::abs(v)>12)return;
    const Color stonework(138,126,108),worn(178,158,129),footing(121,114,104),newel(112,104,96);
    auto solid=[&](Color c,int type=BlockBuilding){return Block(c,static_cast<unsigned char>(type));};
    support(field,bed-1,grade+2);
    if(!S::lane(x,v)) {
        if(!S::underTower(x,v))return;
        // The tower's foot; lamps in the lane's walls, four over its treads.
        for(int h=bed;h<grade;++h)put(field,h,solid(((h/3+x+v)&1)?footing:newel));
        if(std::abs(x)==S::Half+1 && v>S::Head && (v-S::Head)%6==3) {
            const int h=grade-S::depth(v)+4;
            if(h<grade-1)put(field,h,solid({246,190,104},13));
        }
        return;
    }
    const int d=S::depth(v),t=grade-d;
    for(int h=bed;h<t;++h)put(field,h,solid(stonework));
    put(field,t,solid((v&1)?worn:stonework,BlockRoad));
    for(int h=t+1;h<grade;++h)put(field,h,air());
    if(d>0 && d<=S::Opening)put(field,grade,air());
}
// The post-and-rail round the deck's opening over the head of the stair (after the tower is laid).
void grandStairRail(Field &field,int grade,int x,int v) {
    namespace S=caverns::grand_stair;
    const bool side=std::abs(x)==S::Half+1 && v>S::Head && v<=S::Head+S::Opening+1;
    const bool end=v==S::Head+S::Opening+1 && std::abs(x)<=S::Half;
    if(!side && !end)return;
    const bool post=((x+v)&1)==0 || (side && v==S::Head+S::Opening+1);
    put(field,grade+1,Block(post?Color(110,78,52):Color(162,117,69),BlockBuilding));
    if(post)put(field,grade+2,Block({121,115,101},BlockBuilding));
}
// The wall lamps of the lane beyond the tower (in the spine's rock, four over the tread).
void grandStairLamp(Field &field,int bed,int x,int v) {
    namespace S=caverns::grand_stair;
    if(!S::wallLamp(x,v))return;
    const int h=bed+S::tread(v)+4;
    if(h>=field.m_baseZ && h<field.m_baseZ+field.m_size && field.m_blocks[h-field.m_baseZ].isSolid())
        put(field,h,stone({246,190,104},13));
}

#include "ExpeditionLedger.inl"
std::string ledgerKey(int x,int y) {
    return "nova/town-depths/v1/"+std::to_string(x)+"/"+std::to_string(y);
}
bool readLedger(World &w,int x,int y,Ledger &ledger) {
    BytesIO bytes;
    bool found=false;
    if (!w.m_database.readOptional(ledgerKey(x,y),bytes,found)) return false;
    if (!found) return true;
    if(!unpackLedger(bytes,ledger))return false;
    // A plan with fewer floors (another layout or depth setting) ignores the
    // higher bits instead of refusing the whole town's clears. apply() and the
    // cache use only floors below the current count; the bits stay saved.
    return floorCount(w,x,y)>0;
}
bool saveLedger(World &w,int x,int y,const Ledger &ledger) {
    return w.m_database.write(ledgerKey(x,y),reinterpret_cast<const char*>(&ledger),sizeof(ledger));
}
template<class F> void sections(World &world,int cx,int cy,F fn) {
    const bool northMine=world.m_livingGeography && mine_country::northernTown(cy);
    const auto townPlan=townPlanAt(world,cx,cy);
    const auto *record=world.getRecord(cx/2048,cy/2048);
    const auto box=landBox(world.m_livingGeography,world.m_livingGeography && world.m_marketTerritories>=7,northMine,
                           townPlan.count,record?townLinkScale(world,*record,townPlan):-1);
    const int north=box.north,south=box.south,wide=box.wide;
    for(int j=(cy-south)/256;j<=(cy+north)/256;++j)
        for(int i=(cx-wide)/256;i<=(cx+wide)/256;++i) {
            auto *z=world.zone(i,j);
            if(z && z->m_depthTownX==cx && z->m_depthTownY==cy) fn(*z);
        }
}
#include "CavernHabitats.inl"
#include "GalleryShift.inl"
#include "Underfolk.inl"
Behavior *keeperRange();   // 2.2.8, KeeperRange.inl
void actor(Zone &z,int f,int x,int y,int race,const char *name,Role role,int level,const int *moveTo=nullptr,bool champion=false) {
    // Where the actor stands: the country seats, the keeper's den, and (2.2.6) the
    // first floor's wild ground away from its settlement or a given route point.
    int fx=x,fy=y,denSlotX=x,denSlotY=y;
    float radius=140.f;
    bool moved=false;
    if(z.m_cavernRelief) {
        const auto p=relief(z,f);
        const auto &land=caverns::countryOf(p);
        if(role==Wanderer) {
            const int seat=(x==-23 && y==0)?2:(x==-16 && y==-22)?5:(x==16 && y==-21)?6:-1;
            int node=seat;
            // The settlement floor keeps its beasts out in the far country.
            if(p.landscape && f==0){constexpr int wild[]={6,7,8,10};node=wild[(unsigned(x*7+y*13+64))%4u];}
            if(node>=0){const auto point=land.nodes[std::size_t(node)].p;fx=point.x;fy=land.worldY(point.y);radius=47.f;moved=true;}
        }
        if(role==Sentinel) {
            const auto den=land.keeper();
            fx=denSlotX=den.x;fy=denSlotY=den.y;radius=34.f;moved=true;
            if(p.landscape) {
                const auto &arena=caverns::landscape::grid(p,false);
                fx=arena.lairX;fy=arena.lairY;
                // Patch 712 (the player: "I explored the entire first floor of the dungeon, and I can't find the boss"):
                // the keeper belonged to the zone of the old den by the stair, several zones from its arena at
                // the far end of the land, so no zone near the arena ever made it. On linked floors it belongs
                // to the zone it stands in.
                if(linked(z)){denSlotX=fx;denSlotY=fy;}
            }
        }
        // Patch 712: the camp's people of every linked floor keep its Landing, and belong to its zone.
        if(linked(z) && (role==Surveyor || (role==Quartermaster && x==-22 && y==19) || role==LakeGuide || role==LakeCook)) {
            fx=role==Surveyor?8:role==Quartermaster?15:role==LakeGuide?-13:-9;
            fy=stairRow(z,f,caverns::grand_stair::Foot+(role==Surveyor?24:role==Quartermaster?19:role==LakeGuide?15:19));
            moved=true;
        }
        if(moveTo){fx=moveTo[0];fy=moveTo[1];radius=47.f;moved=true;}
    }
    // 2.2.6: on an open land the spawn belongs to the zone it stands in, which is the
    // zone kept active round a traveler there (the lands reach several zones out).
    // Older relief worlds keep the 2.2.5 ownership (the enrolment's zone).
    const bool ownedWhereItStands=z.m_cavernLandscape && moved;
    // The original den node and the inset arena centre are at most a short walk apart.
    // Keep the original enrollment zone/ordinal for saved timers; simulation covers its
    // 3x3 zone neighbourhood, including the true centre used for the spawn below.
    const int ownerX=role==Sentinel?denSlotX:fx,ownerY=role==Sentinel?denSlotY:fy;
    int px=ax(z,f,ownedWhereItStands?ownerX:x),py=z.m_depthTownY+(ownedWhereItStands?ownerY:y);
    if (!owns(z,px,py)) return;
    auto *s=new Spawn;
    s->position={Fixed(ax(z,f,x))+.5f,Fixed(z.m_depthTownY+y)+.5f,Fixed(base(z,f)+surface(z,f,x,y)+1)};
    s->questZone={z.m_depthTownX,z.m_depthTownY,actorTag(z,f,role)};
    s->hostilityType=(role==Wanderer || role==Sentinel)?HostilityEnemy:HostilityFriendlyNpc;
    // An empty title requests Alpha's localized species name. Do this at
    // enrollment so nests, patrols and guards share the same rule.
    if(role==Wanderer && race==RaceGnobold && cave_wildlife::habitat(lookOf(z,f))) {
        race=cave_wildlife::resident(lookOf(z,f),race,caverns::hash(unsigned(f),x,y));
        name="";
    }
    s->race=race;
    s->setName(name);
    if(z.m_cavernRelief && role==Wanderer && name[0] && !champion) {
        unsigned key=caverns::hash(relief(z,f).seed,x,y);
        // 2.2.11: a themed floor keeps to its theme's beasts; only a theme of the habitat's own
        // country (native) is home to that habitat's field species.
        const auto *look=themeAt(z,f);
        // A native country has occasional visiting field wildlife. Its post formations and body
        // shapes come from the named floor roster; one location roll must not overwrite an entire pack.
        const bool visitor=look && look->native && z.m_cavernLandscape
            ? caverns::hash(key,level,race)%13u==0u : key%4 && (!look || look->native);
        if(visitor)fieldcraft::identify(*s,rarity::pickSpecies(z.m_depthPlan.themes[f],key>>8));
    }
    s->level=level;
    s->spawnRadius=radius;
    if(moved) {
        // Keep the owning spawn ordinal and all personal/world clear keys.
        const auto p=relief(z,f);
        s->position={Fixed(ax(z,f,fx))+.5f,Fixed(z.m_depthTownY+fy)+.5f,
                     Fixed(base(z,f)+caverns::townColumn(p,fx,fy).ground+1)};
    }
    if (role==Quartermaster) s->classType=ClassItemVendor;
    if (role==LakeGuide) s->classType=ClassRanger;
    if(z.m_cavernRelief && (role==Surveyor || role==Quartermaster || role==LakeGuide || role==LakeCook))
        s->m_behavior=new GalleryShift(z,f,role,z.m_depthPlan.themes[f]);
    if(z.m_cavernLandscape && (f==0 || linked(z))) {
        const bool survey=role==Surveyor;
        const bool cook=role==Quartermaster && x==-22 && y==19;
        const bool shore=role==LakeGuide || role==LakeCook;
        if(survey || cook || shore) {
            // Keep each original spawn slot. The new station stays on the flat, lit landing,
            // on the visitor's side of the stair and clear of the path out.
            const auto ground=relief(z,f);
            const int cx=survey?8:cook?15:role==LakeGuide?-13:-9;
            const int row=survey?24:cook?19:role==LakeGuide?15:19;
            const int cy=stairRow(z,f,caverns::grand_stair::Foot+row);
            underfolk::groundPoint(z,f,ground,cx,cy,s->position);
            if(cook)s->setName("Camp Cook");
            delete s->m_behavior;s->m_behavior=new underfolk::TownRound;
        }
    }
    // Patch 713 (the player, 2026-12-08: "Make it so the further down in floors you go, the way less friendly adventurer
    // npc's there are. Like first floor there can be a couple. but after that there basically shouldn't be any"):
    // below a linked town's first floor nobody keeps a camp at the foot of the stair. The surveyor and the camp
    // cook keep their spawn slots (so every later slot keeps its identity) but are never called up.
    if(linked(z) && f>0 && (role==Surveyor || role==Quartermaster || role==LakeGuide || role==LakeCook || role==Resident))
        s->spawnRadius=0.f;
    // Only the entrance counter is staffed. Keep the cook's original spawn slot.
    if(linked(z) && f==0 && (role==Surveyor || role==LakeGuide || role==LakeCook))
        s->spawnRadius=0.f;
    if (role==Sentinel) {
        s->rarity=2;
        // 2.2.8: on a town land the keeper ranges round its den (KeeperRange.inl), so it
        // stays while a traveler is anywhere near that range.
        if(z.m_cavernLandscape){s->m_behavior=keeperRange();s->spawnRadius=112.f;}
    }
    z.m_spawns.push_back(s);
}
// 2.2.9: the old Stillwater stairfoot camp lies under a northern land's straight stair.
bool stairfootBuried(const Zone &z,int f) {return z.m_cavernLandscape && f==0 && relief(z,0).countryNorth;}
void furnish(Zone &z,int f,int x,int y,int type,float span=1.4f,int rise=0,int mark=0) {
    int px=ax(z,f,x),py=z.m_depthTownY+y;
    if(!owns(z,px,py)) return;
    Zone::Object item;
    item.type=type; item.position={Fixed(px)+.5f,Fixed(py)+.5f,Fixed(base(z,f)+rise+1)};
    item.rotation=type==StaticObjectFurnace?((x*sign(f)>0)?3:1):f%4; item.size={span,span,1.5f}; item.unused38=mark;
    // 2.2.9 (the player: "a campfire in the dungeon that is super small"): a campfire is Alpha's own
    // camp size (World::placeCamp, 2.4 x 2.4 x .5), not drawn into a 1.4 block box.
    if(type==StaticObjectCampfire)item.size={2.4f,2.4f,.5f};
    if(type==StaticObjectSleepingMat)item.size={1.65f,3.17f,.25f};
    if(type==StaticObjectTent)item.size={span,span*18.f/19.f,span*11.f/19.f};
    if(type==StaticObjectBench)item.size={span,span*5.f/13.f,span*2.f/13.f};
    if(type==StaticObjectAnvil)item.size={1.1f,2.2f,1.26f};
    if(type==StaticObjectCounter && mark>=mine_counter::Mark && mark<mine_counter::Mark+ThemeCount) {
        item.size={4.6f,4.6f*7.f/26.f,4.6f*7.f/26.f};
        item.rotation=0;
    }
    z.m_objects.push_back(item);
}
// Patch 700 (the player: "Chests keep spawning in collision and turning black"): a dungeon chest is a
// big piece (three blocks long, two deep, two high) set at one cell of a hidden room or a point of
// interest, so wherever that cell was filled or a wall or prop stood beside it the chest was drawn
// inside the blocks (and read their darkness). Called while the floors are carved (host and client
// build the same blocks, so both seat it alike): the chest rises out of a filled cell, turns to the
// way that has room for its length, steps half a block off a wall at its back, and where there is
// no room for the big chest it is the small one-cell chest of the houses and camps.
void seatChest(World &w,Zone &z,Zone::Object &chest) {
    const int x=int(chest.position[0]),y=int(chest.position[1]);
    int h=int(chest.position[2]);
    auto solid=[&](int a,int b,int c){return owns(z,a,b) && w.getBlock(a,b,c,&z).isSolid();};
    for(int n=0;n<3 && solid(x,y,h);++n)++h;
    if(solid(x,y,h))return;   // buried deeper than a prop: its own code's business
    chest.position[2]=Fixed(h);
    // Whether the cell `step` along (or across) the chest is open at both of its levels.
    auto open=[&](bool alongX,int step){
        const int a=x+(alongX?step:0),b=y+(alongX?0:step);
        return !solid(a,b,h) && !solid(a,b,h+1);
    };
    bool alongX=!(chest.rotation&1);
    if(!(open(alongX,1) && open(alongX,-1)) && open(!alongX,1) && open(!alongX,-1)) {
        chest.rotation=(chest.rotation+1)&3;alongX=!alongX;
    }
    const bool ahead=open(!alongX,1),behind=open(!alongX,-1);
    if(!open(alongX,1) || !open(alongX,-1) || (!ahead && !behind)) {
        chest.size={1.4f,1.f,1.f};
        return;
    }
    if(ahead!=behind)chest.position[alongX?1:0]+=Fixed(ahead?.5f:-.5f);
    // The corners its length reaches, on the side it was stepped toward.
    for(int end=-1;end<=1;end+=2)for(int side=-1;side<=1;side+=2) {
        const int a=x+(alongX?end:side),b=y+(alongX?side:end);
        if((ahead!=behind && side!=(ahead?1:-1)))continue;
        if(solid(a,b,h) || solid(a,b,h+1)){chest.size={1.4f,1.f,1.f};chest.position[alongX?1:0]=Fixed(alongX?y:x)+.5f;return;}
    }
}
void stockLake(World &w,Zone &z,int floor) {
    const auto geology=relief(z,floor);
    int bestDepth=4,bestX=0,bestY=0,bestWater=0;
    for(int y=-38;y<=34;++y) for(int x=-42;x<=42;++x) {
        const auto c=caverns::mineBed(geology,x,y);
        const int depth=c.water-c.ground;
        if(!c.open || depth<=bestDepth) continue;
        bool clear=true;
        for(int dy=-2;dy<=2 && clear;++dy) for(int dx=-2;dx<=2;++dx) {
            auto neighbor=caverns::mineBed(geology,x+dx,y+dy);
            if(!neighbor.open || neighbor.water!=c.water || neighbor.water-neighbor.ground<4) { clear=false; break; }
        }
        if(clear) { bestDepth=depth; bestX=x; bestY=y; bestWater=c.water; }
    }
    if(bestDepth<5) return;
    int wx=ax(z,floor,bestX),wy=z.m_depthTownY+bestY;
    if(!owns(z,wx,wy) || !owns(z,wx+1,wy)) return;
    int fishZ=base(z,floor)+bestWater-2;
    for(int x=wx;x<=wx+1;++x) {
        const int oldX=(x-z.m_depthTownX)*sign(floor);
        if(geology.theme==2 && (stillwater::protectedSpace(oldX,bestY) || stairfoot::shape(geology.seed,oldX,bestY).open)) {
            // Preserve the original two spawn ordinals even if a dock now
            // occupies their pool. The school checks the new habitat itself.
            const auto bed=caverns::mineBed(geology,oldX,bestY);
            auto weed=caverns::growth(geology,oldX,bestY);
            const auto &sluice=cavern_traps::crossings[2];
            if(std::abs(oldX-weed.x-sluice.x)<=sluice.radiusX+4 &&
               std::abs(bestY-weed.y-sluice.y)<=sluice.radiusY+4)weed.enabled=false;
            for(int dz=-1;dz<=2;++dz) {
                const int h=fishZ+dz-base(z,floor);
                if(!bed.open || h<=bed.ground || h>bed.water ||
                   caverns::fixture(2,weed,h-bed.ground)!=caverns::Fixture::None)return;
            }
        } else for(int dz=-1;dz<=2;++dz) {
            if(w.getBlock(x,wy,fishZ+dz,&z).blockType()!=BlockWater)return;
        }
    }
    angling::caveSchool(w,z,wx,wy,fishZ);
}
// 2.2.9: a town land's veins are ore voxels in the rock (OreBlocks.h, drawn by veinSeam in
// CavernLandscapeRender.inl), no longer one of Alpha's deposit creatures standing at each
// (2.2.8 addVeins). The Vein role stays reserved in TownDepths.h.
// 2.2.8 mining: the land's supply stall and every camp's provisioner sell picks (white and
// green from the first floor, blue from the third, purple from the fifth; a legendary pick is
// only ever found), a better lamp, and buy ore and gems at the ordinary trade window.
void stockMiner(Spawn &s,int floor) {
    const int level=std::max(1,int(s.level));
    const int best=std::min(int(ItemRarityPurple),1+std::max(0,floor)/2);
    for(int rarity=ItemRarityWhite;rarity<=best;++rarity) {
        Item pick;
        pick.category=ItemCategoryWeapon;pick.id=WeaponIronPickaxe;pick.material=ItemMaterialIron;
        pick.level=short(level);pick.rarity=static_cast<unsigned char>(rarity);
        pick.modifier=1+int(caverns::hash(unsigned(s.creatureId),floor,rarity)%99u);
        s.inventory.add(pick,0);
    }
    Item lamp;
    lamp.category=ItemCategoryLamp;lamp.id=LampLamp;lamp.material=ItemMaterialIron;
    lamp.level=short(level);lamp.rarity=static_cast<unsigned char>(std::min(int(ItemRarityBlue),1+std::max(0,floor)/3));
    s.inventory.add(lamp,0);
}
// 2.2.18 (the player: "For being called glowworm grotto, there were no worms anywhere"): a kept biome's floor spawn is one
// of its roster creatures (DungeonBosses.h: 4-8 a biome, each with a body of its own), by the spawn's swarm /
// hunter / brute slot, varied by `n`; a retired theme keeps its three 2.2.11 foes.
const deep_floors::Foe &castFoe(const Zone &z,int f,const deep_floors::Theme &t,int slot,int n) {
    if(const auto *b=depth_encounter::packFoe(lookOf(z,f),slot,n))return b->foe;
    return t.foes[std::clamp(slot,0,2)];
}
void addPopulation(World &w, Zone &z,int level) {
    const int castStart=int(z.m_spawns.size());
    constexpr int positions[][2]={{-23,0},{-33,-11},{-16,-22},{16,-21},{29,0},{27,24},{1,24}};
    constexpr int forage[][2]={{-39,8},{-30,21},{-12,24},{12,18},{31,5},{-8,-14},{28,-19},{20,1}};
    for (int f=0;f<z.m_depthPlan.count;++f) {
        const int theme=z.m_depthPlan.themes[f];
        const auto &g=galleries[theme];
        int rank=std::max(1,level)+f*3;
        static const int benches[]={StaticObjectAnvil,StaticObjectWorkbench,StaticObjectOpenCrate,
                                    StaticObjectLoom,StaticObjectFurnace,StaticObjectShelf1};
        if(z.m_cavernLandscape && (f==0 || linked(z))) {
            auto provision=[&](int x,int row,int type,float width,int mark=0){
                const int y=stairRow(z,f,caverns::grand_stair::Foot+row);
                furnish(z,f,x,y,type,width,surface(z,f,x,y),mark);
            };
            provision(10,25,benches[theme],2.f);
            provision(-17,19,StaticObjectSleepingMat,2.f);
            provision(15,21,StaticObjectCounter,3.4f,mine_counter::Mark+theme);
            provision(-15,24,StaticObjectTent,3.2f);
            provision(-12,23,StaticObjectBench,2.2f);
            provision(16,25,StaticObjectStreetLight,1.4f);
        } else {
            furnish(z,f,-39,24,benches[theme],2.f);
            if(z.m_cavernLandscape)
                furnish(z,f,-24,24,StaticObjectSleepingMat,2.f,surface(z,f,-24,24));
            else furnish(z,f,-24,24,StaticObjectBed);
            if(z.m_cavernRelief)
                furnish(z,f,-20,22,StaticObjectCounter,3.4f,surface(z,f,-20,22),mine_counter::Mark+theme);
            else furnish(z,f,-20,22,StaticObjectSack);
            furnish(z,f,-40,12,StaticObjectCampfire);
            furnish(z,f,-34,13,StaticObjectBench,2.2f);
            furnish(z,f,-29,16,StaticObjectStreetLight);
        }
        const int court=z.m_cavernRelief?deep_work::which(f,theme):-1;
        int race=court>=0?deep_work::courts[court].race:g.bossRace;
        const char *keeper=court>=0?deep_work::courts[court].keeper:g.warden;
        // 2.2.11: a themed floor's keeper is one of its theme's three, chosen by the town; its
        // beasts are the theme's swarm, hunter and brute (same spawn slots and order as before).
        const auto *look=themeAt(z,f);
        if(look) {
            const auto &held=look->keepers[deep_floors::keeperOf(deep_floors::townKey(z.m_depthTownX,z.m_depthTownY,dealSalt(z.m_depthPlan)),f)];
            race=held.race;keeper=held.name;
            // 2.2.18: a kept biome's floor is kept by one of its five bosses of its own (DungeonBosses.h).
            if(const auto *boss=dungeon_bosses::bossFor(lookOf(z,f),deep_floors::townKey(z.m_depthTownX,z.m_depthTownY,dealSalt(z.m_depthPlan)),f)) {
                race=boss->body.foe.race;keeper=boss->body.foe.name;
            }
        }
        const auto *habitat=look?cave_wildlife::habitat(lookOf(z,f)):nullptr;
        const unsigned wildlifeSeed=caverns::hash(unsigned(z.m_depthTownX),z.m_depthTownY,f);
        // 2.2.17 (the player: "I ran around the dungeon and I also didn't find a single enemy at all"): a land's
        // first floor sent every wanderer to three or four country nodes in its far third (47 blocks round
        // each), and a deeper floor's to random ground about its arrival cup; nothing stood along the way. On
        // a designed floor they keep the foe posts along its way (same slots, same order; only where they
        // stand changes), in turn.
        auto posts=(w.m_livingGeography && w.m_marketTerritories>=7 && look)?postsFor(z,f):std::vector<std::array<int,3>>{};
        auto postOf=[&](int n)->const int*{return posts.empty()?nullptr:posts[std::size_t((n*3+f)%int(posts.size()))].data();};
        actor(z,f,40,0,race,keeper,Sentinel,rank+2);
        actor(z,f,-37,16,f%2?RaceElfFemale:RaceDwarfMale,g.crew,Surveyor,rank);
        actor(z,f,-22,19,f%2?RaceGoblinMale:RaceDwarfFemale,"Provisioner",Quartermaster,rank);
        for (int i=0;i<int(sizeof(positions)/sizeof(*positions));++i) {
            const auto previous=z.m_spawns.size();
            const int slot=i%2?0:(i%4==0?1:2);
            const int *post=postOf(i);
            // Reserve two of the seven patrol positions for local Alpha species.
            // Preserve actor order and count so existing worlds keep their timers.
            const auto *foe=look?&castFoe(z,f,*look,slot,i):nullptr;
            const bool native=habitat && (i==1 || i==4);
            const int patrolRace=native?habitat->race[(wildlifeSeed%3u+(i==4))%3u]:
                                 foe?foe->race:i%2?g.swarmRace:g.hunterRace;
            const char *title=native?"":foe?foe->name:i%2?g.swarm:g.hunter;
            actor(z,f,positions[i][0],positions[i][1],patrolRace,title,Wanderer,rank+i%2,post);
            if(post){if(z.m_spawns.size()!=previous)z.m_spawns.back()->spawnRadius=PostRadius;continue;}
            // Two old, slot-stable denizens forage on opposite branches. Their
            // species and drops still use the original roll and saved identity.
            if(!z.m_cavernRelief || (i!=1 && i!=4) || z.m_spawns.size()==previous || (z.m_cavernLandscape && f==0))continue;
            auto shelf=caverns::countrySurvey(relief(z,f)).bench[i==4];
            const int wx=ax(z,f,shelf.x),wy=z.m_depthTownY+shelf.y;
            if(!owns(z,wx,wy))continue;
            const int foot=base(z,f)+surface(z,f,shelf.x,shelf.y)+1;
            if(!w.getBlock(wx,wy,foot-1,&z).isSolid() ||
                w.getBlock(wx,wy,foot,&z).blockType()!=BlockAir ||
                w.getBlock(wx,wy,foot+1,&z).blockType()!=BlockAir)continue;
            z.m_spawns.back()->position={Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(foot)};
        }
        constexpr int shifts[]={0,1,-1,2,-2,3,-3};
        // 2.2.3: eight forage spots with a guild pair each (plus a fieldcraft
        // herb at three of them) left about nineteen pickups on every floor.
        // Now two branch ends hold the floor's guild pair and one damp shelf
        // its fieldcraft herb: five pickups, all regrowing after picking.
        // Patch 750 (the player: "I keep finding these blind morel next to the flowers every single time"): each
        // gathering spot grows one of the floor's two growths, not both on one block. Two more spots are
        // planted so the floor still holds as many of each; which growth a spot holds starts from the floor's
        // own roll and alternates.
        const int firstGrowth=int(wollay::landHash(unsigned(w.m_generationSeed)+unsigned(f)*977u,z.m_depthTownX,z.m_depthTownY)&1u);
        for (const auto &v:forage) {
            const int spot=int(&v-forage);
            const bool guildPair=spot==1 || spot==5 || spot==2 || spot==6, herb=z.m_cavernRelief && spot==3;
            if(!guildPair && !herb) continue;
            for (int offset:shifts) {
                int x=v[0]+offset,y=v[1];
                // Patch 712: a linked lower floor has no cup about the tower; its gathering lies just past its Landing.
                if(linked(z))y=stairRow(z,f,caverns::grand_stair::Foot+caverns::grand_stair::Reach+8+(v[1]+22));
                const int wx=ax(z,f,x),wy=z.m_depthTownY+y;
                if(!owns(z,wx,wy)) continue;
                int ground=base(z,f)+surface(z,f,x,y);
                // The top floor's old gathering shelf overlaps the descending grand stair.
                if(z.m_cavernLandscape && f==0 && ground>base(z,f)+10)continue;
                if(!w.getBlock(wx,wy,ground,&z).isSolid() ||
                   w.getBlock(wx,wy,ground+1,&z).blockType()!=BlockAir ||
                   w.getBlock(wx,wy,ground+2,&z).blockType()!=BlockAir) continue;
                if(guildPair) guild::harvest(w,z,wx,wy,ground+1,theme,firstGrowth+(spot==2 || spot==5?1:0));
                if(herb) fieldcraft::harvest(z,wx,wy,ground+1,theme);
                // The spore-kiln floors' damp shelf also grows the woods' amber chanterelle.
                if(herb && theme==4) mycology::sprout(z,wx,wy,ground+1,mycology::Chanterelle);
                break;
            }
        }

        // Sparse understory alongside the existing harvest sites. Use the
        // native material and plant paths so picking and regrowth work in co-op.
        if(look && z.m_cavernRelief) {
            const std::string habitatName=look->name;
            const bool fungi=habitatName=="Glowcap Grotto" || habitatName=="Spore Garden" ||
                habitatName=="Glowworm Grotto" || habitatName=="Troll Grottos";
            const bool lush=(look->trees!=0 && habitatName!="Petrified Forest" && habitatName!="Ironroot Fortress") || habitatName=="Mossy Grotto" || habitatName=="Overgrown Caverns";
            if(lush || fungi) for(int i=0;i<5;++i) {
                const auto &site=forage[i];
                const int x=site[0]+(i%2?5:-5);
                const int y=linked(z)?stairRow(z,f,caverns::grand_stair::Foot+caverns::grand_stair::Reach+8+site[1]+22):site[1];
                const int wx=ax(z,f,x),wy=z.m_depthTownY+y;
                if(!owns(z,wx,wy))continue;
                const int foot=base(z,f)+surface(z,f,x,y)+1;
                if(!w.getBlock(wx,wy,foot-1,&z).isSolid() ||
                   w.getBlock(wx,wy,foot,&z).blockType()!=BlockAir ||
                   w.getBlock(wx,wy,foot+1,&z).blockType()!=BlockAir)continue;
                const plasma::Vector<3,Fixed> at{Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(foot)};
                if(lush && (i==1 || i==4)) {
                    auto *plant=new Spawn;
                    plant->position=at;plant->race=i==1?RaceBush:RaceGinseng;
                    plant->multipliers.hp=25.f;plant->hostilityType=HostilityAttackableObject;
                    z.m_spawns.push_back(plant);
                } else {
                    Zone::ZoneItem flower;
                    flower.item.category=ItemCategoryMaterial;
                    flower.item.id=(fungi || i==2)?MaterialItemMushroom:MaterialItemHeartflower;
                    flower.scale=.1f;flower.item.level=1;flower.position=at;
                    flower.flags=1<<ZoneItemFlagGeneratedMaterial;
                    z.m_items.push_back(flower);
                }
            }
        }
        // Patch 712 (the player: "I couldn't find those flowers from that quest in the dungeon"): a designed floor is a
        // whole country, and its guild pair grew at two spots about the old tower cup. It now also grows in a stand
        // a few steps off every second foe post along the floor's way, so a gatherer who walks the floor meets it.
        // Patch 750: a stand grows one of the two growths, so there is a stand by every post and they alternate.
        if(!posts.empty()) {
            for(std::size_t n=0;n<posts.size();++n) {
                const unsigned roll=wollay::landHash(unsigned(w.m_generationSeed)+unsigned(f),posts[n][0],posts[n][1]);
                bool grown=false;
                for(int turn=0;turn<8 && !grown;++turn) {
                    constexpr int ring[8][2]={{6,0},{4,4},{0,6},{-4,4},{-6,0},{-4,-4},{0,-6},{4,-4}};
                    const int *step=ring[(int(roll%8u)+turn)%8];
                    const int x=posts[n][0]+step[0],y=posts[n][1]+step[1];
                    const int wx=ax(z,f,x),wy=z.m_depthTownY+y;
                    if(!owns(z,wx,wy))continue;
                    const int ground=base(z,f)+surface(z,f,x,y);
                    if(!w.getBlock(wx,wy,ground,&z).isSolid() ||
                       w.getBlock(wx,wy,ground+1,&z).blockType()!=BlockAir ||
                       w.getBlock(wx,wy,ground+2,&z).blockType()!=BlockAir)continue;
                    guild::harvest(w,z,wx,wy,ground+1,theme,firstGrowth+int(n));
                    grown=true;
                }
            }
        }
    }
    if(z.m_cavernRelief) {
        const int f=z.m_depthPlan.count-1;
        int x=ax(z,f,24),y=z.m_depthTownY+43;
        // Patch 712: a linked town's prize lies in the treasury behind its last keeper's doors.
        const auto treasury=gateSite(z,f);
        if(treasury.valid){x=ax(z,f,0);y=z.m_depthTownY+gateRow(z,f,treasury,caverns::link_stair::LegTop+5);}
        if(owns(z,x,y)) {
            Zone::ZoneItem cache;
            cache.item=fieldcraft::expeditionPrize(z.m_depthPlan.themes[f],int(relief(z,f).seed),level+3*f+3);
            // The prize answers the descent: a short village mine leaves a
            // blue piece, a town's full depth a purple one, and only a city
            // of ten or more floors a legendary one.
            const int floors=z.m_depthPlan.count;
            cache.item.rarity=static_cast<unsigned char>(floors>=10?ItemRarityYellow:floors>=6?ItemRarityPurple:ItemRarityBlue);
            cache.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(base(z,f)+2)};
            cache.rotation=35.f; cache.flags=CacheFlag|(1<<ZoneItemFlagFixed);
            z.m_items.push_back(cache);
        }
    }
    // Keep town actor slots in their original order. Fish are appended after
    // the full mine roster and receive this zone's reserved identity range.
    if(z.m_cavernRelief) for(int f=0;f<z.m_depthPlan.count;++f)
        if(z.m_depthPlan.themes[f]==2 && !(f && linked(z))) stockLake(w,z,f);
    if(z.m_cavernRelief) for(int f=1;f<z.m_depthPlan.count;++f) {
        const int theme=z.m_depthPlan.themes[f];const auto &g=galleries[theme];
        // 2.2.17: on a designed floor the patrols keep its foe posts too (the country's nodes may lie in its
        // rock now), from the far end of the list, so they and the wanderers share the posts out.
        const auto posts=(w.m_livingGeography && w.m_marketTerritories>=7 && themeAt(z,f))?postsFor(z,f):std::vector<std::array<int,3>>{};
        for(int i=0;i<guard::extraPatrols(f+1);++i) {
            unsigned k=caverns::hash(relief(z,f).seed,i,175);
            int x=-24+int(k%48),y=-18+int((k>>8)%40);
            const auto previous=z.m_spawns.size();
            if(!posts.empty()) {
                const auto &post=posts[std::size_t(int(posts.size())-1-(i*2+f)%int(posts.size()))];
                const auto *look=themeAt(z,f);
                const int slot=i%2?(i%5==4?2:1):0;
                actor(z,f,x,y,castFoe(z,f,*look,slot,i*3+1).race,castFoe(z,f,*look,slot,i*3+1).name,Wanderer,std::max(1,level)+f*3+(i%2),post.data());
                if(z.m_spawns.size()!=previous)z.m_spawns.back()->spawnRadius=PostRadius;
                continue;
            }
            // 2.2.6 lands: the route patrols are owned by the zone of their chamber.
            int routePoint[2]={0,0};
            const bool routed=z.m_cavernLandscape && i%3!=0;
            if(routed) {
                constexpr int route[]={2,3,4,5,6,7,8,10};
                const auto rock=relief(z,f);
                const auto &land=caverns::countryOf(rock);
                const auto point=land.nodes[route[(i*3+f)%8]].p;
                routePoint[0]=point.x;routePoint[1]=land.worldY(point.y);
            }
            // 2.2.11: a themed floor's patrols are its theme's hunters (every fifth a brute) and swarm.
            const auto *look=themeAt(z,f);
            const int slot=i%2?(i%5==4?2:1):0;
            actor(z,f,x,y,look?castFoe(z,f,*look,slot,i*3+2).race:i%2?g.hunterRace:g.swarmRace,
                  look?castFoe(z,f,*look,slot,i*3+2).name:i%2?g.hunter:g.swarm,Wanderer,
                  std::max(1,level)+f*3+(i%2),routed?routePoint:nullptr);
            if(routed)continue;
            // Most of the added pressure works the long road to the keeper,
            // not the cup below the stair. The spawn ordinal is unchanged.
            if(z.m_spawns.size()==previous || i%3==0)continue;
            constexpr int route[]={2,3,4,5,6,7,8,10};
            const auto rock=relief(z,f);
            const auto &land=caverns::countryOf(rock);
            const auto point=land.nodes[route[(i*3+f)%8]].p;
            const int v=land.worldY(point.y);
            auto *s=z.m_spawns.back();
            s->position={Fixed(ax(z,f,point.x))+.5f,Fixed(z.m_depthTownY+v)+.5f,
                         Fixed(base(z,f)+caverns::townColumn(rock,point.x,v).ground+1)};
            s->spawnRadius=47.f;
        }
    }
    // 2.2.6 underlands: the settlement's people on the first floor and expedition
    // parties at the camps of every land. They are friendly NPCs, appended after the
    // whole 2.2.5 cast, so every older spawn slot keeps its identity.
    if(z.m_cavernLandscape) for(int f=0;f<z.m_depthPlan.count;++f) {
        namespace L=caverns::landscape;
        const auto p=relief(z,f);
        const auto &G=L::grid(p,false);
        const int rank=std::max(1,level)+f*3;
        if(f==0) {
            // 2.2.9: the Landing's two stand keepers (CavernLandscape.inl: Market spot 0 the miner,
            // stocked by mining::stockMinerStand in populate, 1 the provisioner). Each keeps to the
            // front of its own counter, steps a pace aside now and then, and turns to a traveler.
            for(const auto &q:G.spots) {
                if(q.kind!=L::Market || q.owner>1)continue;
                const bool miner=q.owner==0;
                const auto previous=z.m_spawns.size();
                actor(z,0,q.x,q.y,miner?RaceDwarfMale:RaceHumanFemale,miner?"Miner":"Provisioner",Quartermaster,rank);
                if(z.m_spawns.size()==previous)continue;
                auto *s=z.m_spawns.back();
                auto *round=new underfolk::TownRound;
                auto &r=round->route;
                r.leg(z,0,p,G,q.x,q.y,q.x,q.y+2,5000);
                r.leg(z,0,p,G,q.x,q.y+2,q.x,q.y,26000);
                // Never GalleryShift here: its stops are the cup camp's. Without a walk it stands.
                if(!r.points.empty()){s->position=r.points.back();r.next=0;}
                delete s->m_behavior;s->m_behavior=round;
                s->spawnRadius=96.f;
            }
        }
        if(f==0) {
            std::vector<L::Spot> homes,works[6];
            for(const auto &q:G.spots) {
                switch(q.kind) {
                case L::Door:homes.push_back(q);break;
                case L::Work:works[1].push_back(q);break;
                case L::Market:works[2].push_back(q);break;
                case L::Inn:works[3].push_back(q);break;
                case L::GuildDoor:works[4].push_back(q);break;
                case L::Lift:works[5].push_back(q);break;
                default:break;
                }
            }
            for(int j=1;j<6;++j)works[0].insert(works[0].end(),works[j].begin(),works[j].end());
            const int people=homes.empty()?0:std::min<int>(int(sizeof(underfolk::folk)/sizeof(*underfolk::folk)),int(homes.size())+3);
            for(int i=0;i<people;++i) {
                const auto &who=underfolk::folk[i];
                const auto &home=homes[std::size_t((i*5)%int(homes.size()))];
                const auto &pool=works[who.job].empty()?works[0]:works[who.job];
                if(pool.empty())break;
                const auto &work=pool[std::size_t(i%int(pool.size()))];
                const auto &market=works[2].empty()?work:works[2][std::size_t((i*3)%int(works[2].size()))];
                const auto &inn=works[3].empty()?home:works[3][std::size_t(i%int(works[3].size()))];
                const auto previous=z.m_spawns.size();
                // Two stallholders keep shops; the others walk their rounds.
                const bool vendor=who.job==2 && i<6;
                actor(z,0,home.x,home.y,who.race,who.name,vendor?Quartermaster:Resident,rank);
                if(z.m_spawns.size()==previous)continue;
                auto *s=z.m_spawns.back();
                auto *round=new underfolk::TownRound;
                auto &r=round->route;
                // 2.2.8: legs found on the land's grid; pauses only at the real stops (ms;
                // negative sits). Stallholders keep to their stall and step out briefly.
                if(vendor) {
                    const int cx=i==4?18:-18;
                    const int cy=caverns::grand_stair::yAt(p.countryNorth,caverns::grand_stair::Foot+(i==4?18:14));
                    underfolk::groundPoint(z,0,p,cx,cy,s->position);
                } else {
                    r.leg(z,0,p,G,home.x,home.y,work.x,work.y,14000);
                    r.leg(z,0,p,G,work.x,work.y,market.x,market.y,6000);
                    r.leg(z,0,p,G,market.x,market.y,inn.x,inn.y,-12000);
                    r.leg(z,0,p,G,inn.x,inn.y,home.x,home.y,6000);
                }
                if(r.points.size()>=2) {
                    // Stagger the town: people start at different places along their rounds
                    // (a point in this zone, so the walker appears with its zone).
                    s->position=r.points.back();r.next=0;
                    const int pick=int(caverns::hash(p.seed,i,0x7f)%unsigned(r.points.size()));
                    const auto &from=r.points[std::size_t((pick+int(r.points.size())-1)%int(r.points.size()))];
                    if(owns(z,int(from[0]),int(from[1]))){s->position=from;r.next=pick;}
                }
                delete s->m_behavior;s->m_behavior=round;
                s->spawnRadius=96.f;   // seen about the streets from across the settlement
            }
        }
        // 2.2.8: the land's finds. A nest's beasts live round it (three of its habitat's own
        // swarm and hunters, placed about the nest by patrolPlace); a cache or ruin holds a
        // stocked chest, richer the deeper the floor.
        for(const auto &q:G.spots) {
            if(q.kind==L::Nest) {
                const auto &home=galleries[std::clamp<int>(q.owner,0,ThemeCount-1)];
                const int point[2]={q.x,q.y};
                const auto *look=themeAt(z,f);   // 2.2.11: a themed floor's nest holds its own swarm and hunter
                for(int m=0;m<3;++m) {
                    const auto previous=z.m_spawns.size();
                    const int slot=m==2?1:0;
                    actor(z,f,q.x+m,q.y,look?castFoe(z,f,*look,slot,m+q.x).race:m==2?home.hunterRace:home.swarmRace,
                          look?castFoe(z,f,*look,slot,m+q.x).name:m==2?home.hunter:home.swarm,Wanderer,rank+(m==2),point);
                    if(z.m_spawns.size()!=previous)z.m_spawns.back()->spawnRadius=52.f;
                }
            } else if(q.kind==L::Cache) {
                const int px=ax(z,f,q.x),py=z.m_depthTownY+q.y;
                if(!owns(z,px,py))continue;
                Zone::Object chest;
                chest.type=StaticObjectChest;
                chest.position={Fixed(px)+.5f,Fixed(py)+.5f,Fixed(base(z,f)+caverns::townColumn(p,q.x,q.y).ground+1)};
                chest.size={3.f,2.f,2.f};chest.rotation=int(caverns::hash(p.seed,q.x,q.y)%4u);
                chest.active=StaticObjectStockedChest;
                chest.inventory.m_inventoryTabs.resize(5);
                const unsigned luck=caverns::hash(p.seed,q.x,q.y*3+1)%100u;
                int rarity=f>=4 && luck<25u?3:f>=2 && luck<45u?ItemRarityBlue:luck<70u?ItemRarityGreen:ItemRarityWhite;
                // 2.2.17: a hidden room's chest (CavernSignature.inl, the owner's high bit on a designed floor)
                // is the floor's best: a grade better, blue at least, and always a second find.
                const bool hidden=themeAt(z,f) && (q.owner&0x80u);
                if(hidden)rarity=std::min(3,std::max(int(ItemRarityBlue),rarity+1));
                chest.inventory.add(w.randomItem(rank+1,rarity));
                if(luck%3u==0 || hidden)chest.inventory.add(w.randomItem(rank,hidden?ItemRarityGreen:ItemRarityWhite));
                if(themeAt(z,f) && !hidden) {
                    // Existing saves address later fixtures by index. Retire this former open-air
                    // loot slot below solid ground, with no chest interaction or map symbol.
                    chest.type=StaticObjectStoneStool; chest.active=StaticObjectInactive;
                    chest.position[2]-=Fixed(3); chest.size={.25f,.25f,.25f};
                    chest.inventory.m_inventoryTabs.clear();
                } else seatChest(w,z,chest);
                z.m_objects.push_back(chest);
            }
        }
        // 2.2.9: every camp's hearth (the Landing's, the expedition camps', the ferry landing's:
        // Fire marks of style 1) carries an Alpha campfire at Alpha's camp size, where the
        // carved floor really has air over its ground (the surface cover may have filled it).
        for(const auto &m:G.marks) {
            if(m.kind!=L::Fire || m.style!=1)continue;
            const int px=ax(z,f,m.x),py=z.m_depthTownY+m.y;
            if(!owns(z,px,py))continue;
            const Field &column=z.m_fields[(py&255)*256+(px&255)];
            const int at=base(z,f)+m.ground+1-column.m_baseZ;
            if(at<1 || at+1>=column.m_size || column.m_blocks[at].isSolid() || column.m_blocks[at+1].isSolid() ||
               !column.m_blocks[at-1].isSolid())continue;
            furnish(z,f,m.x,m.y,StaticObjectCampfire,2.4f,m.ground);
        }
        // Two parties a floor, at different camps.
        if(G.camps<=0)continue;
        const unsigned roll=caverns::hash(p.seed,f,0x5a);
        for(int n=0;n<std::min(2,G.camps);++n) {
            const int c=int((roll+unsigned(n)*(1u+roll%2u))%unsigned(G.camps));
            if(n==1 && c==int(roll%unsigned(G.camps)))continue;
            const auto &camp=G.camp[c];
            const unsigned h=caverns::hash(roll,c,n);
            Point at;
            if(!underfolk::groundPoint(z,f,p,camp.x,camp.y,at))continue;
            const bool hurt=f>0 && (h>>8)%4u==0;
            // 2.2.8: the leg out and back is found on the land's grid once, for the first
            // member this zone holds (the other zones of the town skip the search).
            underfolk::Route walkway;
            bool routed=false;
            for(int m=0;m<3;++m) {
                const auto previous=z.m_spawns.size();
                const int race=underfolk::scouts[(h+unsigned(m))%9u];
                const char *scout=underfolk::scoutNames[(h*3u+unsigned(m))%12u];
                if(!hurt && !n && !m && lookOf(z,f)>=0)scout=worksites::floorSpecialist(lookOf(z,f));
                actor(z,f,camp.x+(m-1)*2,camp.y+((m&1)?2:-2),race,scout,
                      hurt?Wounded:Adventurer,rank+1);
                if(z.m_spawns.size()==previous)continue;
                if(!routed) {
                    routed=true;
                    // A surveyor checks the edge of this camp and comes back to the fire.
                    const int edge=camp.x+((h&1u)?5:-5);
                    walkway.leg(z,f,p,G,camp.x,camp.y,edge,camp.y+2,15000);
                    walkway.leg(z,f,p,G,edge,camp.y+2,camp.x,camp.y,-36000);
                }
                auto *s=z.m_spawns.back();
                s->classType=underfolk::classes[(h+unsigned(m))%4u];
                auto *walk=new underfolk::Expedition;
                walk->route=walkway;
                walk->route.next=0;
                // A party in trouble keeps to its fire, worn down, until someone helps;
                // one healthy partner keeps the fire while the scout makes a local circuit.
                walk->route.hold=hurt?600000:1000+int((h>>12)%11000u)+m*700;
                walk->stay=hurt || m==1;
                walk->route.sitting=true;
                delete s->m_behavior;s->m_behavior=walk;
                // Keep the original enrollment and equipment draws for every saved slot.
                // One campsite has a scout and a companion. The other party is away.
                s->spawnRadius=(n==0 && m<2)?64.f:0.f;
                // Patch 713 (the player: "first floor there can be a couple. but after that there basically shouldn't
                // be any"): below a linked town's first floor the parties are away too. On about one such floor
                // in four a single adventurer who came down alone is still at a fire.
                if(linked(z) && f>0)s->spawnRadius=(n==0 && m==0 && caverns::hash(p.seed,f,0x10e)%4u==0 &&
                                                  !warrenCamp(z,f,p,camp))?64.f:0.f;
            }
        }
    }
    (void)castStart;   // 2.2.9: no deposit creatures at the veins (see above)
    // 2.2.9 (the player: "respawn point outside the dungeon should be an angel statue like everywhere
    // else"): a land's tower has Alpha's statue on the street before the arch at the head of its
    // stair, a road statue's size (surface_shrines::roadStatue), so townRevival wakes a fallen
    // traveler beside it. It stands on the street's own ground; settle() moves it to dry ground
    // within 45 blocks if a house stands there.
    if(z.m_cavernLandscape) {
        const bool north=relief(z,0).countryNorth;
        for(const auto &c:{std::array<int,2>{7,-17},std::array<int,2>{-7,-17},std::array<int,2>{17,-7},std::array<int,2>{-17,-7}}) {
            const int px=z.m_depthTownX+c[0],py=z.m_depthTownY+caverns::grand_stair::yAt(north,c[1]);
            if(!owns(z,px,py))break;   // the tower's zone places it, or no zone does
            const Field &column=z.m_fields[(py&255)*256+(px&255)];
            int ground=-1;
            for(int h=z.m_depthGrade+8;h>=z.m_depthGrade-4;--h) {
                const int i=h-column.m_baseZ;
                if(i<0 || i+2>=column.m_size)continue;
                if(column.m_blocks[i].isSolid() && !column.m_blocks[i+1].isSolid() && !column.m_blocks[i+2].isSolid()){ground=h;break;}
            }
            if(ground<0)continue;
            Zone::Object statue;
            statue.type=StaticObjectStatue;
            statue.position={Fixed(px)+.5f,Fixed(py)+.5f,Fixed(ground+1)};
            statue.size={2.f,2.f,8.f};statue.rotation=north?2:0;statue.unused38=0;
            z.m_objects.push_back(statue);
            break;
        }
    }
    // 2.2.16 (the player: "I cant find any enemies in the dungeon, its big but it feels empty"): a floor kept
    // 7 wanderers plus one patrol per floor of depth (at most 10), single beasts on a land that spans
    // several zones. Each floor of a revision-7 town now keeps 5 more of its theme's beasts, one more
    // per floor of depth (at most 10 more): swarm, hunter, swarm, brute. They are ordinary wanderers, so
    // patrolPlace (or rollPosition on older floors) sets each on open footing in one of the floor's
    // five camps when it is made, where they gather as bands. Appended after the whole cast and before
    // the lakeshore range; m_floorPackFirst/Count let older saves keep their timers (Serializer.cpp).
    z.m_floorPackFirst=int(z.m_spawns.size());z.m_floorPackCount=0;
    if(w.m_livingGeography && w.m_marketTerritories>=7) {
        for(int f=0;f<z.m_depthPlan.count;++f) {
            const int theme=z.m_depthPlan.themes[f];
            const auto &g=galleries[theme];
            const auto *look=themeAt(z,f);
            const int rank=std::max(1,level)+f*3;
            const int extra=5+std::min(5,f);
            // 2.2.17: on a designed floor they keep its foe posts (above), after the seven wanderers.
            const auto posts=look?postsFor(z,f):std::vector<std::array<int,3>>{};
            for(int i=0;i<extra;++i) {
                // A zone's depth ids are its depth-range index under 256: never run past it.
                if(int(z.m_spawns.size())-castStart>=224)break;
                const unsigned key=wollay::landHash(unsigned(z.m_depthTownX)^0x7061636bu,f*37+i,z.m_depthTownY);
                int x=-30+int(key%61u),y=-20+int((key>>8)%43u);
                if((x==-23 && y==0) || (x==-16 && y==-22) || (x==16 && y==-21))++x; // not an old seat
                const int slot=i%4==3?2:i%2;
                const int race=look?castFoe(z,f,*look,slot,i+5).race:slot==1?g.hunterRace:g.swarmRace;
                const char *name=look?castFoe(z,f,*look,slot,i+5).name:slot==1?g.hunter:g.swarm;
                const int *post=posts.empty()?nullptr:posts[std::size_t(((7+i)*3+f)%int(posts.size()))].data();
                const auto previous=z.m_spawns.size();
                actor(z,f,x,y,race,name,Wanderer,rank+(i%2),post);
                if(post && z.m_spawns.size()!=previous)z.m_spawns.back()->spawnRadius=PostRadius;
            }
            // 2.2.18 (the player: "all of the enemies just spawned in one spot as well as the friendly npcs and the rest of
            // the dungeon was entirely empty"; "fighting the regular enemies down there for xp"): every foe post of a
            // designed floor keeps a pack of its own, two of the theme's beasts (a hunter or brute and its swarm), a
            // side hoard's three harder ones (a brute and two hunters, three levels up). The posts fill every
            // territory region of the floor (CavernRoute.inl), so its beasts are met all along the way. At most 90 a
            // floor; each stands in (and belongs to) the zone of its post, under the zone's depth range.
            // 2.2.19 (the player: "they ALL fight pretty similar ... They all just feel like wild creatures"): a post's
            // pack is a mixed group of the biome's 8-14 kinds by duty (DungeonBosses.h Role): a front-liner with a
            // spitter or caster behind it, a guard with a mender, a brute with its swarm, a pair of ambushers... A
            // side hoard holds one of the biome's elites with a mid-liner and a ranged escort.
            if(look && !posts.empty()) {
                const auto *habitat=cave_wildlife::habitat(lookOf(z,f));
                const unsigned wildlifeSeed=caverns::hash(unsigned(z.m_depthTownX),z.m_depthTownY,f);
                namespace dbr=dungeon_bosses;
                static const signed char groups[7][3]={{dbr::Hunter,dbr::Swarm,-1},{dbr::Guard,dbr::Ranged,-1},
                    {dbr::Brute,dbr::Support,dbr::Swarm},{dbr::Ambusher,dbr::Ambusher,-1},{dbr::Hunter,dbr::CasterRole,-1},
                    {dbr::Swarm,dbr::Swarm,dbr::Ranged},{dbr::Guard,dbr::CasterRole,dbr::Hunter}};
                int made=0,here=0;   // here: this zone's share of the floor (at most 40, so every floor keeps room)
                // Patch 712 (the player: "Weaker enemies being closer to the stairs and tougher more difficult or skilled
                // enemies being closer to the direction of the boss"): on a linked floor a post's place along the
                // way from the stair to the keeper sets its pack. The first quarter holds plain pairs (a hunter and
                // its swarm, or swarm with a spitter) and no hoard's elite; the levels rise by up to three toward
                // the arena; in the last quarter every third ordinary post is led by an elite too.
                const bool graded=linked(z);
                const int wayFrom=caverns::grand_stair::Foot+caverns::grand_stair::Reach;
                const int wayTo=graded?std::max(wayFrom+60,stairAlong(z,f,caverns::landscape::grid(relief(z,f),false).lairY)-40):wayFrom+60;
                for(std::size_t k=0;k<posts.size() && made<90;++k) {
                    const float way=graded?std::clamp(float(stairAlong(z,f,posts[k][1])-wayFrom)/float(wayTo-wayFrom),0.f,1.f):.5f;
                    const bool hard=graded?((posts[k][2]!=0 && way>=.3f) || (way>.75f && k%3u==0u)):posts[k][2]!=0;
                    const unsigned pick=(unsigned(posts[k][0])*73856093u^unsigned(posts[k][1])*19349663u^unsigned(f))%7u;
                    const auto &group=groups[(graded && way<.25f)?(pick%2u?5u:0u):pick];
                    const int pack=hard?3:(group[2]<0 || (graded && way<.25f))?2:3;
                    const int lift=graded?int(std::lround(way*3.f)):0;
                    for(int m=0;m<pack;++m,++made) {
                        if(int(z.m_spawns.size())-castStart>=224 || here>=40)break;
                        const int slot=hard?(m==0?int(dbr::Elite):m==1?int(dbr::Hunter):int(k%2u?dbr::CasterRole:dbr::Ranged)):int(group[m]);
                        const auto previous=z.m_spawns.size();
                        const deep_floors::Foe *foe=&castFoe(z,f,*look,slot,int(k)*3+m);
                        // Every other ordinary post shows the next resident species of this biome.
                        // Escorts and guarded hoards retain their assigned tactical duties.
                        if(!hard && m==0 && k%2==0)if(const auto *biome=dbr::biomeOf(lookOf(z,f))) {
                            if(const auto *lead=depth_encounter::commonLead(*biome,wildlifeSeed+unsigned(k/2)))foe=&lead->foe;
                        }
                        // Mix one ordinary Alpha creature into two posts in three.
                        // Leave the rotating roster lead, hoards and their escorts intact.
                        const unsigned local=caverns::hash(wildlifeSeed,posts[k][0],posts[k][1]);
                        const bool native=habitat && !hard && m==1 && local%3u!=0u;
                        const int nativeSlot=graded && way<.25f?int((local>>9)%2u):int((local>>9)%3u);
                        actor(z,f,posts[k][0],posts[k][1],native?habitat->race[nativeSlot]:foe->race,
                              native?"":foe->name,Wanderer,rank+(hard?3:0)+(m%2)+lift,posts[k].data());
                        if(z.m_spawns.size()!=previous){z.m_spawns.back()->spawnRadius=PostRadius;++here;}
                    }
                }
            }
            // 2.2.224: a point of interest's guards (CavernPoi.inl b.guard; Spot PoiGuard, owner role | site<<2): 0 a
            // pair of the biome's beasts, 1 one of its elites with an escort, 2 its mini-boss (the roster's champion)
            // with two escorts, well above the floor's level. At most 16 a floor in a zone, under the depth range.
            if(look) {
                namespace dbr=dungeon_bosses;
                const auto *biome=dbr::biomeOf(lookOf(z,f));
                auto tiered=[&](int tier)->const deep_floors::Foe*{
                    if(!biome)return nullptr;
                    for(int i=0;i<biome->foeCount;++i)if(dbr::foes[biome->foeFirst+i].tier==tier)return &dbr::foes[biome->foeFirst+i].foe;
                    return nullptr;
                };
                int guards=0;
                for(const auto &q:caverns::landscape::grid(relief(z,f),false).spots) {
                    if(q.kind!=caverns::landscape::PoiGuard)continue;
                    const int role=q.owner&3;
                    const int point[3]={q.x,q.y,1};
                    const int pack=role==2?3:2;
                    for(int m=0;m<pack && guards<16;++m) {
                        if(int(z.m_spawns.size())-castStart>=224)break;
                        const deep_floors::Foe *foe=m==0 && role>0?tiered(role):nullptr;
                        const bool champion=role==2 && foe;
                        if(!foe)foe=&castFoe(z,f,*look,m==0?int(role>0?dbr::Elite:dbr::Hunter):m==1?int(dbr::Swarm):int(dbr::Ranged),q.x*7+q.y+m);
                        const int lift=role==2?(m==0?5:3):role==1?(m==0?3:2):1;
                        const auto previous=z.m_spawns.size();
                        actor(z,f,q.x,q.y,foe->race,foe->name,Wanderer,rank+lift,point,champion);
                        if(z.m_spawns.size()!=previous){z.m_spawns.back()->spawnRadius=PostRadius;++guards;}
                    }
                }
            }
        }
    }
    z.m_floorPackCount=int(z.m_spawns.size())-z.m_floorPackFirst;
    // Preserve all earlier inhabitant identities. The save loader recognizes
    // this extra range between the fixed dungeon cast and the surface patrols.
    const int first=int(z.m_spawns.size());
    if(z.m_cavernRelief)for(int f=0;f<z.m_depthPlan.count;++f)if(z.m_depthPlan.themes[f]==2) {
        // 2.2.9: a northern land's straight stair runs out over the old stairfoot camp (x -5..5,
        // y 22..54) on a lake first floor; its guide and cook no longer keep a camp there.
        if(!stairfootBuried(z,f)) {
            actor(z,f,0,stairfoot::guideY,RaceElfFemale,"Mira Farshore",LakeGuide,std::max(1,level)+f*3);
            actor(z,f,2,stairfoot::cookY,RaceDwarfMale,"Orin Fenhook",LakeCook,std::max(1,level)+f*3);
        }
        constexpr int schoolX=-24;
        const int wx=ax(z,f,schoolX),wy=z.m_depthTownY+stairfoot::center(relief(z,f).seed,schoolX);
        if(owns(z,wx,wy) && owns(z,wx+1,wy) && !(f && linked(z)))
            angling::caveSchool(w,z,wx,wy,base(z,f)-2);
    }
    z.m_lakeshoreSpawnCount=int(z.m_spawns.size())-first;
}
void edit(Zone &z,int x,int y,int h,const Block &b,ServerUpdates *out,int day=-1) {
    if (!owns(z,x,y)) return;
    Field &field=z.m_fields[(y%256)*256+x%256];
    int idx=h-field.m_baseZ;
    if (idx<0 || idx>=field.m_size) return;
    auto &current=field.m_blocks[idx];
    if (current.type==b.type && current.color==b.color) return;
    current=b;
    Zone::CubeChange delta;
    delta.position={x,y,h}; delta.block=b; delta.day=day;
    z.m_modified=true;
    // A traveler arriving after the live cut receives the zone's recorded edits.
    z.recordBlock(delta);
    if (out) out->blocks.push_back(delta);
}
// 2.2.18 (the lead: "after the boss, a shortcut back to the down stair"): a designed floor's way back from the
// keeper's arena to the cup (CavernRoute.inl) is closed at the arena by a gate of rock (Spot ReturnGate); when the
// keeper falls it opens (seven high over the tunnel's floor), as the stair gate does; its edits are recorded, so it
// stays open over a deepen and for a traveler arriving later.
void openReturnWay(Zone &z,int f,ServerUpdates *out) {
    if(!z.m_cavernLandscape || f<0 || f>=z.m_depthPlan.count)return;
    const auto p=relief(z,f);
    if(p.look<0 || !floor_design::of(p.look))return;
    const auto &G=caverns::landscape::grid(p,false);
    for(const auto &q:G.spots) {
        if(q.kind!=caverns::landscape::ReturnGate)continue;
        const int r=std::max<int>(2,q.owner);
        // The floor: the lowest open ground beside the gate (the arena's and the tunnel's are level).
        int floorH=1<<20;
        for(int dy=-r-3;dy<=r+3;++dy)for(int dx=-r-3;dx<=r+3;++dx) {
            const auto &c=G.at(q.x+dx,q.y+dy);
            if(c.flags&caverns::landscape::Open)floorH=std::min(floorH,int(c.ground));
        }
        if(floorH==(1<<20))continue;
        for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx) {
            if(dx*dx+dy*dy>r*r)continue;
            const auto &c=G.at(q.x+dx,q.y+dy);
            if(c.flags&caverns::landscape::Open)continue;
            const int wx=ax(z,f,q.x+dx),wy=z.m_depthTownY+q.y+dy;
            if(!owns(z,wx,wy))continue;
            for(int h=1;h<=7;++h)edit(z,wx,wy,base(z,f)+floorH+h,air(),out);
        }
    }
}
#include "ExpeditionVault.inl"
#include "KeeperGate.inl"
void openGate(Zone &z,int f,ServerUpdates *out) {
    // Patch 712: on linked floors the way on is the keeper's doors (KeeperGate.inl); no vault, no gate by the stair.
    if(linked(z)){openReturnWay(z,f,out);startGate(z,f,out);return;}
    if(z.m_cavernLandscape)startVault(z,f,out);
    if(z.m_cavernRelief)openReturnWay(z,f,out);   // 2.2.18: the way back opens on every floor, the last one too
    if(f+1>=z.m_depthPlan.count) return;
    if(z.m_cavernRelief) {
        for(int y=-39;y<=-33;++y) for(int h=1;h<=8;++h)
            edit(z,ax(z,f,caverns::shaftX),z.m_depthTownY+y,base(z,f)+h,air(),out);
        // 2.2.15: on a land the opened way wears a lamp in each jamb, so the way down shows across the
        // cup once its keeper has fallen (and stays lit, the gate's own recorded edits).
        if(z.m_cavernLandscape) {
            const auto &g=paletteOf(relief(z,f));
            for(const int y:{-40,-32})for(const int h:{3,6})
                edit(z,ax(z,f,caverns::shaftX),z.m_depthTownY+y,base(z,f)+h,stone(g.glow,13),out);
        }
        return;
    }
    for (int y=-11;y<=-9;++y) for(int h=1;h<=6;++h)
        edit(z,ax(z,f,54),z.m_depthTownY+y,base(z,f)+h,air(),out);
}
int archiveLamplight(int x,int y,int h) {
    const int distance=std::abs(x-12)+std::abs(y-45);
    return distance>8?0:std::max(0,218-12*distance-14*std::abs(h-4));
}
void carveSurvey(Zone &z,int f,ServerUpdates *out) {
    // The little archive is cut into virgin stone beyond the spring gallery.
    // A stone desk and a luminous lintel survive the excavation.
    const bool assay=z.m_cavernRelief && z.m_depthPlan.themes[f]==0;
    for (int x=assay?5:8;x<=(assay?20:16);++x) for(int y=32;y<=(assay?49:45);++y) {
        if(y<39 && std::abs(x-12)>1) continue;
        const auto &g=galleries[z.m_depthPlan.themes[f]];
        int px=ax(z,f,x),py=z.m_depthTownY+y,ground=base(z,f);
        if (!owns(z,px,py)) continue;
        edit(z,px,py,ground,stone(y==39?g.vein:g.ground),out);
        for(int k=1;k<=5;++k) {
            bool desk=y==44 && x>=11 && x<=13 && k<=(assay?1:2);
            bool lamp=assay?(y==49 && k==3 && (x==9 || x==17)):y==45 && x==12 && k==4;
            Block material=desk?stone(g.vein,BlockBuilding):lamp?stone(g.glow):air();
            if(assay && y==49 && k<=2+(x-5)/6)
                material=stone(x==13 && k==2?g.glow:g.vein,BlockRock);
            // A live opening and its late-join voxel snapshot may precede a
            // lighting rebuild. Send the lamp's work light with the cut itself.
            if(z.m_cavernRelief && !material.isSolid())
                material.color[0]=static_cast<unsigned char>(archiveLamplight(x,y,k));
            edit(z,px,py,ground+k,material,out);
        }
    }
}
void revealTreasury(Zone &z,int floor,ServerUpdates *out) {
    // A guild survey can open the earlier archive. Its eastern lintel is
    // solid until this town's final guardian dies.
    const auto &stonework=galleries[z.m_depthPlan.themes[floor]];
    for(int x=17;x<=27;++x) for(int y=39;y<=46;++y) {
        if(x<20 && std::abs(y-42)>1) continue;
        const int wx=ax(z,floor,x),wy=z.m_depthTownY+y,h=base(z,floor);
        edit(z,wx,wy,h,stone(stonework.ground),out);
        for(int k=1;k<=6;++k) {
            bool pedestal=(x==24 || x==25) && y==43 && k==1;
            bool inlay=y==46 && x%3==0 && k==4;
            edit(z,wx,wy,h+k,pedestal?stone(stonework.vein):inlay?stone(stonework.glow):air(),out);
        }
    }
}
std::string cacheKey(const Zone &z) {
    return "nova/town-depths/cache/"+std::to_string(z.m_depthTownX)+"/"+std::to_string(z.m_depthTownY);
}
void apply(Zone &z,const Ledger &state,ServerUpdates *out,bool recarving=false) {
    syncJourney(z,state,out);
    // Recarving replaces terrain only. The retained waystones already have
    // their live activation flags, which the temporary terrain ledger lacks.
    if(!recarving)syncWaystones(z,state,out);
    for (int f=0;f<z.m_depthPlan.count;++f) {
        if ((state.clear & ~z.m_depthCleared) & (1<<f)) {
            openGate(z,f,out);
            // Patch 712: a linked town's treasury is its last floor's door hall, and only its first floor keeps
            // the old survey archive (the others have no cup to cut it in).
            if(z.m_cavernRelief && f+1==z.m_depthPlan.count && !linked(z)) revealTreasury(z,f,out);
        }
        if (((state.survey & ~z.m_depthSurveys) & (1<<f)) && (!f || !linked(z))) carveSurvey(z,f,out);
    }
    z.m_depthCleared=state.clear;
    z.m_depthSurveys=state.survey;
    z.m_depthLedgerReady=true;
}
int elevationFloor(const Zone &z,const Point &pos) {
    const int x=int(pos[0])-z.m_depthTownX,y=int(pos[1])-z.m_depthTownY;
    if(z.m_depthTownX<0 || z.m_depthTrimmed)return -1;
    const auto box=landBox(z);
    if(std::abs(x)>box.wide || y>box.north || y< -box.south)return -1;
    const float h=float(pos[2]);
    if(z.m_cavernLandscape) {
        // 2.2.6: a land reaches under open country; a point with nothing solid over it
        // is on the surface, whatever slab its height falls in.
        const int px=int(pos[0]),py=int(pos[1]);
        if(owns(z,px,py)) {
            const auto &column=z.m_fields[(py&255)*256+(px&255)];
            int top=column.m_size-1;
            // 2.2.9: a tree's crown or trunk over the point is open sky, not a cave roof. Under a
            // tree in a town's land the point fell into the top floor's slab, so the whole scene
            // took the cavern palette (full sky light, no night) until the traveler stepped out.
            while(top>=0 && (!column.m_blocks[top].isSolid() || column.m_blocks[top].blockType()==BlockLeaves ||
                             column.m_blocks[top].blockType()==BlockTree))--top;
            if(float(column.m_baseZ+top)<h)return -1;
        }
        // Each floor owns the slab from 10 below to pitch-9 above its datum, lowered
        // by the descent all floors share; only the matching floors are sampled.
        const int drop=linked(z)?0:caverns::landscape::descent(mine_country::northernTown(z.m_depthTownY),y);
        int slab=-1;
        for(int f=0;f<z.m_depthPlan.count;++f) {
            const int datum=base(z,f),bed=datum-drop;
            // Ridges, shelves and recessed banks can leave the old nominal slab. A visitor in
            // an actually excavated column belongs to its floor at every point along that column.
            if(h>=datum-83.f && h<=datum+74.f) {
                const auto c=caverns::townColumn(relief(z,f),x*sign(f),y);
                if(c.open && h>=datum+c.ground-.5f && h<=datum+c.roof+.3f)return f;
            }
            if(slab<0 && h>=bed-10.5f && h<=bed+float(pitchOf(z)-9))slab=f;
        }
        return slab;
    }
    if(z.m_cavernRelief && (y< -24 || y>=94 || std::abs(x)>Width)){
        for(int f=0;f<z.m_depthPlan.count;++f){
            const int bed=base(z,f);
            if(h<bed-38 || h>bed+28)continue;
            const auto p=relief(z,f);
            const auto c=caverns::townColumn(p,x*sign(f),y);
            if(c.open && h>=bed+c.ground-.5f && h<=bed+c.roof+.3f)return f;
        }
        if(y< -Length || y>underway::north || std::abs(x)>Width)return -1;
    }
    for(int f=0;f<z.m_depthPlan.count;++f) if (h>=base(z,f)-(z.m_cavernRelief?7.f:3.f) && h<=base(z,f)+(z.m_cavernRelief?27.f:12.f)) return f;
    return -1;
}
}
// Patch 712: the frame of a linked floor for the renderer (FloorSky.inl, the stair veils): which way its land runs
// and the town-relative row of its origin, the head of its own stair.
FloorFrame floorFrame(const Zone &z,int floor) {
    FloorFrame r;
    if(z.m_depthTownX<0 || floor<0 || floor>=z.m_depthPlan.count)return r;
    r.linked=linked(z);r.north=northOf(z,floor);r.origin=originOf(z,floor);
    return r;
}
#include "KeeperFrame.inl"
int reachableFloors(World &w,int cx,int cy) {
    int count=townPlanAt(w,cx,cy).count;
    if(!w.m_livingGeography || !count) return count;
    Ledger saved;
    if(!readLedger(w,cx,cy,saved)) return 0;
    int available=1;
    while(available<count && (saved.clear&(1<<(available-1)))) ++available;
    return available;
}
int openedThemes(World &w,int x,int y,int *themes,int capacity) {
    // Reads only loaded voxels, so a client can ask: a floor below the first
    // counts once the sealed shaft above it stands open in this world.
    const Zone *home=w.zone(x/256,y/256);
    if(!w.m_livingGeography || !home || home->m_depthTownX<0 || home->m_depthPlan.count<2) return 0;
    const Zone &z=*home;
    int n=0;
    for(int f=0;f+1<z.m_depthPlan.count && n<capacity;++f) {
        const int gx=z.m_cavernRelief?ax(z,f,caverns::shaftX):ax(z,f,54);
        const int gy=z.m_depthTownY+(z.m_cavernRelief?-36:-10);
        const int gh=base(z,f)+4;
        Zone *gate=w.zone(gx/256,gy/256);
        if(!gate || !gate->m_fields || gate->m_depthPlan.count!=z.m_depthPlan.count) break;
        if(w.getBlock(gx,gy,gh,gate).blockType()!=BlockAir) break;
        themes[n++]=z.m_depthPlan.themes[f+1];
    }
    return n;
}
bool claimCache(World &w,const Zone &z,const Point &p) {
    if(w.m_client || !z.m_cavernRelief || z.m_depthPlan.count<=0) return false;
    int f=z.m_depthPlan.count-1;
    if(!(z.m_depthCleared&(1<<f)) || elevationFloor(z,p)!=f) return false;
    BytesIO read; bool claimed=false;
    if(!w.m_database.readOptional(cacheKey(z),read,claimed) || claimed) return false;
    const char receipt=1;
    return w.m_database.write(cacheKey(z),&receipt,sizeof(receipt));
}
// 2.2.39 (WollayEcology DepthMimics.inl): where a designed floor's mimics may wait. Both stand in a side
// cave whose expedition chest was retired (CavernSignature lights such a cave from its mouth, so its lamp
// still burns over bare ground): kind 0 a false treasure room, kind 1 a false stair in another such cave.
// Read only from the published grid (never built here); the front faces the nearest stretch of the way.
bool mimicLair(World &w,const Zone &z,int f,int kind,Point &foot,float &yaw) {
    if(w.m_client || z.m_depthTownX<0 || f<0 || f>=z.m_depthPlan.count || !z.m_cavernLandscape || !themeAt(z,f) ||
       kind<0 || kind>1)return false;
    namespace L=caverns::landscape;
    const auto p=relief(z,f);
    const auto held=L::cachedGrid(p,false);
    if(!held || held->art.empty())return false;
    const auto &G=*held;
    std::vector<const L::Spot*> side;
    for(const auto &q:G.spots)if(q.kind==L::Cache && !(q.owner&0x80u) && G.inside(q.x,q.y))side.push_back(&q);
    if(int(side.size())<=kind)return false;
    const unsigned pick=caverns::hash(p.seed,f,0x6d696d)%unsigned(side.size());
    const auto &q=*side[(pick+unsigned(kind))%unsigned(side.size())];
    int bestX=q.x,bestY=q.y;long long best=-1;
    for(int dy=-40;dy<=40;dy+=2)for(int dx=-40;dx<=40;dx+=2) {
        const int x=q.x+dx,y=q.y+dy;
        if(!G.inside(x,y) || !(G.art[std::size_t((y-G.y0)*G.w+(x-G.x0))]&L::ArtRoute))continue;
        const long long d=1ll*dx*dx+1ll*dy*dy;
        if(best<0 || d<best){best=d;bestX=x;bestY=y;}
    }
    foot={Fixed(ax(z,f,q.x))+.5f,Fixed(z.m_depthTownY+q.y)+.5f,Fixed(base(z,f)+G.at(q.x,q.y).ground+1)};
    const float fx=float(sign(f)*(bestX-q.x)),fy=float(bestY-q.y);
    yaw=best>0?std::atan2(-fx,fy)*57.29578f:0.f;
    return true;
}
namespace {
// The section at the tower is often streamed out by the time we reach
// the lower stairs. Any loaded section of this town describes its layout.
const Zone *rescueMap(World &w,int cx,int cy,int f) {
    if(f<0 || f>=MaxFloors)return nullptr;
    const Zone *map=nullptr;
    sections(w,cx,cy,[&](Zone &z) {
        if(!map && z.m_cavernRelief && f<z.m_depthPlan.count)map=&z;
    });
    return map;
}
bool refuge(const Zone &z,int f,int branch,int &u,int &v) {
    const auto rock=relief(z,f);
    if(!linked(z)) {
        const auto &land=caverns::countryOf(rock);
        const auto lamp=mine_country::wick(land,4+branch);
        u=lamp.x+(branch?-6:6);v=lamp.y;
        return true;
    }
    // Walk the actual, painted main way beyond the safe camp. The floor
    // frame changes direction at every stair. Choose the same crossing
    // whether or not the zone containing it has streamed in yet.
    namespace L=caverns::landscape;
    const auto &g=L::grid(rock,false);
    const int edge=caverns::grand_stair::Foot+caverns::grand_stair::Reach;
    const int start=edge+68+24*branch;
    auto dry=[&](int x,int y) {
        if(!g.inside(x,y))return false;
        const auto &c=g.at(x,y);
        return (c.flags&L::Open) && !(c.more&(L::Haven|L::Town)) &&
               c.water<=c.ground && c.roof-c.ground>=5;
    };
    for(int n=0;n<80;++n) {
        const int y=stairRow(z,f,start+n);
        for(int i=0;i<g.w;++i) {
            const int x=((i+1)/2)*(i&1?-1:1);
            if(g.art.empty() || !g.inside(x,y))continue;
            const unsigned art=g.art[std::size_t((y-g.y0)*g.w+x-g.x0)];
            if(!(art&L::ArtRoute) || (art&(L::ArtHidden|L::ArtSeal|L::ArtLow)) || !dry(x,y))continue;
            if(!dry(x-2,y) || !dry(x+2,y) || !dry(x,y-2) || !dry(x,y+2))continue;
            u=x;v=y;return true;
        }
    }
    // Earlier grids can lack painted route cells. Their patrol posts
    // still belong to this floor, unlike the old tower-relative lamps.
    int best=INT_MAX;
    for(const auto &q:g.spots)if(q.kind==L::Post && dry(q.x,q.y)) {
        const int row=stairAlong(z,f,q.y),dist=std::abs(row-start);
        if(row>=edge+60 && dist<best){best=dist;u=q.x;v=q.y;}
    }
    return best!=INT_MAX;
}
}
bool rescueGuide(World &w,int cx,int cy,int f,int branch,Point &p) {
    const auto *map=rescueMap(w,cx,cy,f);
    int u=0,v=0;
    if(!map || !refuge(*map,f,branch,u,v))return false;
    p={Fixed(ax(*map,f,u))+.5f,Fixed(cy+v)+.5f,Fixed(base(*map,f)+surface(*map,f,u,v)+1)};
    return true;
}
bool lostPartyPoint(World &w,int cx,int cy,int f,int branch,int actor,Point &foot) {
    if(branch<0 || branch>1 || actor<0 || actor>3)return false;
    const Zone *map=rescueMap(w,cx,cy,f);
    int a=0,b=0;
    if(!map || !refuge(*map,f,branch,a,b))return false;
    const auto rock=relief(*map,f);
    const int pads[][2]={{-2,-1},{-3,4},{3,4},{2,-1}};
    const int u=a+pads[actor][0],v=b+pads[actor][1]*(northOf(*map,f)?1:-1);
    for(int ring=0;ring<=12;++ring)for(int dy=-ring;dy<=ring;++dy)for(int dx=-ring;dx<=ring;++dx) {
        if(std::max(std::abs(dx),std::abs(dy))!=ring)continue;
        // Separate the four searches even when a boulder covers a pad.
        if(((u+dx)<a)!=(actor<=1) || ((v+dy-b)*(northOf(*map,f)?1:-1)>1)!=(actor==1 || actor==2))continue;
        const int x=ax(*map,f,u+dx),y=cy+v+dy;
        auto *zone=w.zone(x/256,y/256);
        if(!zone || zone->m_depthTownX!=cx || zone->m_depthTownY!=cy || zone->m_depthTrimmed ||
           !zone->m_fields || f>=zone->m_depthPlan.count)continue;
        const auto floor=caverns::townColumn(rock,u+dx,v+dy);
        if(!floor.open || floor.water>floor.ground)continue;
        const int z=base(*zone,f)+floor.ground;
        if(!w.getBlock(x,y,z,zone).isSolid())continue;
        const Point center{Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)+2.25f};
        if(w.isBlocked(center,{1.14f,1.14f,2.40f},true) ||
           w.getBlock(x,y,z+1,zone).blockType()!=BlockAir)continue;
        foot={center[0],center[1],Fixed(z)+1.05f};
        return true;
    }
    return false;
}
int journalStair(World &w,const Point &from,int floor,int goal,Point &way) {
    namespace G=caverns::grand_stair;
    namespace L=caverns::link_stair;
    const auto *z=w.zone(int(from[0])/256,int(from[1])/256);
    if(!z || floor<0 || floor>=z->m_depthPlan.count)return 0;
    const int cx=z->m_depthTownX,cy=z->m_depthTownY;
    const int x=int(from[0])-cx,y=int(from[1])-cy;
    auto aim=[&](int dx,int dy,int h,int direction) {
        way={Fixed(cx+dx)+.5f,Fixed(cy+dy)+.5f,Fixed(h+1)};
        return direction;
    };
    if(z->m_cavernLandscape && !floor && onTownStair(w,from)) {
        if(goal<0)return aim(0,stairRow(*z,0,G::Head),z->m_depthGrade,-1);
        return aim(0,stairRow(*z,0,G::Foot+2),base(*z,0),1);
    }
    if(linked(*z)) {
        // Both legs and the central flight use the LOWER floor's frame.
        // Check the actual tread elevation: a gallery may pass directly
        // above this XY, and the floor index can change partway down.
        for(int lower=std::max(1,floor);lower<=floor+1 && lower<z->m_depthPlan.count;++lower) {
            const int row=stairAlong(*z,lower,y),bed=base(*z,lower);
            const bool leg=L::leg(x,row),turn=L::turnHall(x,row),lane=L::lane(x,row),hall=L::doorHall(x,row);
            if(!leg && !turn && !lane && !hall)continue;
            const int h=bed+(lane?G::tread(row):L::legRise(row));
            if(std::abs(float(from[2])-h)>9.f)continue;
            const int side=(x<0?-1:1)*((L::LegIn+L::LegOut)/2);
            const int bend=(L::TurnNear+L::TurnFar)/2;
            if(goal>=lower) {
                if(hall || leg)return aim(side,stairRow(*z,lower,bend),bed+L::LegLevel,1);
                if(turn && std::abs(x)>G::Half)return aim(0,stairRow(*z,lower,bend),bed+L::LegLevel,1);
                return aim(0,stairRow(*z,lower,G::Foot+2),bed,1);
            }
            if(hall)break; // Already back at the upper floor.
            if(lane)return aim(0,stairRow(*z,lower,bend),bed+L::LegLevel,-1);
            if(turn && std::abs(x)<L::LegIn)return aim(side,stairRow(*z,lower,bend),bed+L::LegLevel,-1);
            return aim(side,stairRow(*z,lower,L::LegTop+3),base(*z,lower-1),-1);
        }
    }
    if(floor<=goal)return 0;
    if(z->m_cavernLandscape && (!floor || linked(*z)))
        return aim(0,stairRow(*z,floor,G::Foot-1),base(*z,floor)+G::tread(G::Foot-1),-1);
    // Older floors have a mirrored side stair. Its lower landing is
    // on the preceding floor's east side, opposite this floor's exit.
    if(floor)return aim(sign(floor-1)*52,36,base(*z,floor),-1);
    return aim(15,0,base(*z,0),-1);
}
bool departurePoint(World &w,int cx,int cy,int f,int stage,int member,Point &p) {
    constexpr int steps[3][2]={{12,31},{-15,23},{-34,15}};
    if(stage<0 || stage>=3)return false;
    const auto *z=rescueMap(w,cx,cy,f);
    if(!z)return false;
    int dx=steps[stage][0],dy=steps[stage][1]+(member==3?2:0);
    if(z->m_cavernLandscape && (!f || linked(*z))) {
        // Two open seats beside the camp bench, clear of the tent and mat.
        constexpr int camp[3][2]={{8,28},{-4,24},{-10,20}};
        dx=camp[stage][0]+(member==3?2:0);
        dy=stairRow(*z,f,caverns::grand_stair::Foot+camp[stage][1]);
    }
    p={Fixed(ax(*z,f,dx))+.5f,Fixed(cy+dy)+.5f,Fixed(base(*z,f)+surface(*z,f,dx,dy)+1)};
    return true;
}
int floorCount(World &w,int cx,int cy) { return townPlanAt(w,cx,cy).count; }
int floorTheme(World &w,int cx,int cy,int floor) {
    const Plan plan=townPlanAt(w,cx,cy);
    return floor>=0 && floor<plan.count ? plan.themes[floor] : -1;
}
int floorLook(World &w,int cx,int cy,int floor) {
    if(!w.m_livingGeography || w.m_marketTerritories<7)return -1;
    const Plan plan=townPlanAt(w,cx,cy);
    if(floor<0 || floor>=plan.count)return -1;
    return deep_floors::themeOf(deep_floors::townKey(cx,cy,dealSalt(plan)),floor,plan.count);
}
void surfaceTowerColumn(Field &column,int x,int y,unsigned style) {
    // The caller owns 35 voxels beginning at height zero.
    tower(column,0,x,y,false,int(style));
}
// The floors' columns of one zone (into `fields`: the zone's own, or a copy being
// deepened off the zone lock). `opening`: each column's lowest surface opening before any
// floor was carved (empty for older relief worlds).
void carveFloors(World &w,Zone &z,Field *fields,const std::vector<int> &opening) {
    const int cx=z.m_depthTownX,cy=z.m_depthTownY;
    const int zx=z.m_position[0]*256, zy=z.m_position[1]*256;
    const auto box=landBox(z);
    const int north=box.north,south=box.south,wide=box.wide;
    const int grade=z.m_depthGrade;
    const unsigned key=wollay::landHash(w.m_generationSeed,cx,cy);
    // Patch 731: a wide capital's great tower (tower), in the city's own colour.
    const auto cityRoof=wollay::grandRoof(wollay::townPlan(w.m_generationSeed,cx,cy,704.f).key);
    const Color spireColor(cityRoof[0],cityRoof[1],cityRoof[2]);
    const Color *spire=z.m_depthGrand?&spireColor:nullptr;
    caverns::Plan plans[MaxFloors];
    for(int f=0;f<z.m_depthPlan.count;++f)plans[f]=relief(z,f);
    // 2.2.9: no floor comes up through the country over it (DepthCover.h).
    const bool sealed=z.m_cavernLandscape && !opening.empty();
    std::vector<int> sky;
    if(sealed) {
        sky.assign(256*256,depth_cover::Unbounded);
        for(int i=0;i<256*256;++i)sky[std::size_t(i)]=depth_cover::openHeight(fields[i],opening[std::size_t(i)]);
    }
    auto skyOver=[&](int lx,int ly) {
        int best=depth_cover::Unbounded;
        if(!sealed)return best;
        for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx) {
            const int ax2=lx+dx,ay2=ly+dy;
            if(ax2<0 || ay2<0 || ax2>255 || ay2>255)continue;
            best=std::min(best,sky[std::size_t(ay2*256+ax2)]);
        }
        return best;
    };
    // 2.2.17 (the player: "a big random wall that looks like an error in the generation", screenshot d1b3acee):
    // where a floor's vault rose into the surface cover (under a valley, a river or a cut beside the town),
    // DepthCover's seal kept the cover's own blocks there, and the vault ended against them: a smooth,
    // untextured slab of the overworld's underground (or the shell's flat colour) following the ground far
    // overhead, arching across the cave. The roof is now brought down under the cover in the floor's own
    // rock (CavernLandscapeRender.inl landscapeColumn roofCap): the cap is the lowest sky round each column
    // less the cover and two blocks, eased outward two blocks a block (a cone), so the vault curves down to
    // meet the low places instead of being cut flat by them.
    std::vector<int> cone;
    if(sealed) {
        cone.assign(256*256,depth_cover::Unbounded);
        for(int ly=0;ly<256;++ly)for(int lx=0;lx<256;++lx)cone[std::size_t(ly*256+lx)]=skyOver(lx,ly);
        auto ease=[&](int i,int j,int add){if(cone[std::size_t(j)]<depth_cover::Unbounded/2)cone[std::size_t(i)]=std::min(cone[std::size_t(i)],cone[std::size_t(j)]+add);};
        for(int ly=0;ly<256;++ly)for(int lx=0;lx<256;++lx) {
            const int i=ly*256+lx;
            if(lx>0)ease(i,i-1,2);
            if(ly>0){ease(i,i-256,2);if(lx>0)ease(i,i-257,3);if(lx<255)ease(i,i-255,3);}
        }
        for(int ly=255;ly>=0;--ly)for(int lx=255;lx>=0;--lx) {
            const int i=ly*256+lx;
            if(lx<255)ease(i,i+1,2);
            if(ly<255){ease(i,i+256,2);if(lx<255)ease(i,i+257,3);if(lx>0)ease(i,i+255,3);}
        }
    }
    auto coverCap=[&](int lx,int ly,int bed) {
        if(cone.empty())return 1000;
        const int v=cone[std::size_t((ly&255)*256+(lx&255))];
        return v>=depth_cover::Unbounded/2?1000:v-depth_cover::Cover-2-bed;
    };
    // Patch 712: the links between a linked town's floors (KeeperGate.inl), drawn over each column once every
    // floor has drawn its own. A floor's two stairs down lie in the slab of the floor under them, whose rock
    // faces beside its own turning hall would close their first rows; they are drawn again, last. Then the
    // keeper's doors, shut, and the lamps of the halls and stairs.
    const bool chained=linked(z);
    std::array<GateSite,MaxFloors> gates{};
    if(chained)for(int f=0;f<z.m_depthPlan.count;++f) {
        auto &gate=gates[std::size_t(f)];gate=gateSite(z,f);
        // A residency recarve writes private field copies off-lock. Publish
        // this immutable hint only during the original zone construction.
        if(fields==z.m_fields && gate.valid && gateInZone(z,f,gate))
            z.m_keeperRows[f]=z.m_depthTownY+gateRow(z,f,gate,caverns::link_stair::DoorNear+1);
    }
    auto linkPass=[&](Field &field,int x,int y,int lx,int ly) {
        if(!chained)return;
        namespace K=caverns::link_stair;
        for(int f=0;f<z.m_depthPlan.count;++f) {
            const auto &site=gates[std::size_t(f)];
            const int a=x*sign(f),bed=base(z,f);
            if(f) {
                const int v=stairAlong(z,f,y);
                if(v>=K::LegStart)grandStairLamp(field,bed,a,v);
            }
            if(!site.valid || std::abs(a)>K::LegOut+2)continue;
            const int w=site.gateW-stairAlong(z,f,y);
            if(w<K::TurnFar-2 || w>K::ArenaGap+10)continue;
            if(site.below && K::leg(a,w) && w>K::TurnNear+K::FootRows)
                landscapeColumn(field,bed,plans[f],a,y,coverCap(lx,ly,bed));
            keeperGateColumn(field,bed,paletteOf(plans[f]),plans[f].seed,a,w,site.below);
        }
    };
    std::array<caverns::landscape::Vault,MaxFloors> vaults{};
    if(z.m_cavernLandscape && !chained)for(int f=0;f<z.m_depthPlan.count;++f) {
        const auto &g=caverns::landscape::grid(plans[f],false);
        const auto *lower=f+1<z.m_depthPlan.count?&caverns::landscape::grid(plans[f+1],false):nullptr;
        vaults[f]=caverns::landscape::expeditionVault(g,sign(f),lower,pitchOf(z));
    }
    using depth_cover::Pristine;
    thread_local std::vector<Block> kept;
    auto keep=[&](const Field &field,int lx,int ly){return depth_cover::keep(field,skyOver(lx,ly),kept);};
    auto shellAt=[&](int h) {
        int f=0;
        while(f+1<z.m_depthPlan.count && base(z,f)>h)++f;
        return stone(paletteOf(plans[f]).wall);
    };
    auto seal=[&](Field &field,const Pristine &p){depth_cover::seal(field,p,kept,shellAt);};
        for(int py=std::max(zy,cy-south);py<=std::min(zy+255,cy+north);++py)
            for(int px=std::max(zx,cx-wide);px<=std::min(zx+255,cx+wide);++px) {
                const int x=px-cx,y=py-cy;
                auto &field=fields[(py%256)*256+px%256];
                // Support each northern branch within its own floor. Solid
                // rock still separates the galleries, the surface and other mines.
                if(y>caverns::halfLength || y< -caverns::halfLength || std::abs(x)>caverns::halfWidth) {
                    const Pristine was=keep(field,px%256,py%256);
                    for(int f=0;f<z.m_depthPlan.count;++f) {
                        const int u=x*sign(f),bed=base(z,f);
                        const auto &plan=plans[f];
                        const auto wing=caverns::townColumn(plan,u,y);
                        if(plan.landscape) {
                            // Open ground and the rock faces beside it, within this floor's slab.
                            const auto span=caverns::landscape::span(caverns::landscape::grid(plan,false),u,y);
                            if(!span.draw)continue;
                            int low=span.low,high=span.high;
                            if(wing.open){low=std::min(low,wing.ground-1);high=std::max(high,wing.roof);}
                            support(field,bed+low,bed+high);
                            cavernColumn(field,bed,plans[f],u,y,false,f,coverCap(px%256,py%256,bed));
                            continue;
                        }
                        if(!wing.open)continue;
                        support(field,bed+wing.ground-1,bed+wing.roof);
                        cavernColumn(field,bed,plans[f],u,y,false,f);
                    }
                    for(int f=0;f<z.m_depthPlan.count;++f)if(vaults[f].valid)
                        expeditionColumn(field,base(z,f),vaults[f],x,y,galleries[plans[f].theme]);
                    linkPass(field,x,y,px%256,py%256);
                    if(z.m_cavernLandscape)grandStairLamp(field,base(z,0),x,caverns::grand_stair::along(plans[0].countryNorth,y));
                    seal(field,was);
                    continue;
                }
                bool entrance=std::abs(x)<=12 && std::abs(y)<=12;
                int bottom=base(z,z.m_depthPlan.count-1)-12;const int cap=grade-9;
                // Patch 704: since patch 701's terrain a floor's ground can lie deeper than twelve under its bed
                // (seed 90210's starting town: fourteen). landscapeColumn then drew ground under the column's
                // foot, into the heap (see put). The column now reaches down to every floor's own span.
                for(int f=0;f<z.m_depthPlan.count;++f)if(plans[f].landscape) {
                    const auto reach=caverns::landscape::span(caverns::landscape::grid(plans[f],false),x*sign(f),y);
                    if(reach.draw)bottom=std::min(bottom,base(z,f)+reach.low);
                }
                const Pristine was=entrance?Pristine{}:keep(field,px%256,py%256);
                const bool westRail=westBalconyEdge(x,y);
                const bool eastRail=westBalconyEdge(-x,y);
                const int top=entrance?grade+(spire?GrandTowerTop:34):cap;
                support(field,bottom,westRail?std::max(top,grade-7):top);
                std::fill(field.m_blocks+bottom-field.m_baseZ,field.m_blocks+cap+1-field.m_baseZ,stone({67,65,70}));
                for(int f=0;f<z.m_depthPlan.count;++f)
                    cavernColumn(field,base(z,f),plans[f],x*sign(f),y,f+1<z.m_depthPlan.count,f,
                                 entrance?1000:coverCap(px%256,py%256,base(z,f)));
                if(!chained)for(int f=0;f+1<z.m_depthPlan.count;++f)
                    switchback(field,base(z,f),x*sign(f),y,galleries[plans[f].theme].vein,plans[f].theme==0,pitchOf(z));
                linkPass(field,x,y,px%256,py%256);
                if(entrance && z.m_cavernLandscape) {
                    // 2.2.9: the head of the one straight stair (grandStair); no spiral, flights,
                    // balconies, street bridge, bay or sample trestle.
                    const int v=caverns::grand_stair::along(plans[0].countryNorth,y);
                    tower(field,grade,x,y,false,int(key),plans[0].countryNorth?-1:1,spire);
                    grandStair(field,grade,base(z,0),x,v);
                    grandStairRail(field,grade,x,v);
                    continue;
                }
                if(entrance) { tower(field,grade,x,y,false,int(key),0,spire); towerFlights(field,grade,x,y); }
                if(z.m_cavernLandscape) {
                    grandStairLamp(field,base(z,0),x,caverns::grand_stair::along(plans[0].countryNorth,y));
                    seal(field,was);continue;
                }
                if(westRail) {
                    balconyParapet(field,grade-27,y);
                    balconyParapet(field,grade-9,y);
                }
                // Only the middle east balcony turns back. Both through
                // landings keep their doorways to the street and first floor.
                if(eastRail && x<12)balconyParapet(field,grade-18,y);
                if(entrance)streetGallery(field,grade,x,y);
                if(x>=12 && x<=25 && std::abs(y)<=8)
                    landingBay(field,grade,x,y,base(z,0)+caverns::townColumn(plans[0],x,y).ground);
                if(westRail && std::abs(y)==5)
                    for(const auto &wick:turnWicks)if(x==wick.x && y==wick.y) {
                        support(field,grade+wick.z-1,grade+wick.z+1);
                        put(field,grade+wick.z,stone({239,180,96},13));
                        put(field,grade+wick.z+1,stone({102,87,68},BlockBuilding));
                    }
            }}
void buildTown(World &w,Zone &z,const Region::Record &r);
// Patch 712: a zone was given only the town of its own record square, so a land that ran past the square's
// edge ended there in a flat wall (a linked town's land runs up to seven hundred rows from its tower, and
// its keeper's arena lies at the far end). A zone with no land of its own square's town now takes a
// neighbouring square's, if that town's land reaches it. Every record within the 3x3 regions is generated
// before a zone is (WorldGeneration.cpp organicTownLinks), so the answer does not depend on what is loaded.
void build(World &w,Zone &z,const Region::Record &r) {
    buildTown(w,z,r);
    if(z.m_depthTownX>=0 || !w.m_livingGeography || w.m_marketTerritories<7)return;
    const int sx=z.m_position[0]/ZonesPerSceneryRecord,sy=z.m_position[1]/ZonesPerSceneryRecord;
    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
        if((!dx && !dy) || sx+dx<0 || sy+dy<0)continue;
        const auto *n=w.getRecord(sx+dx,sy+dy);
        if(!n || n==&r)continue;
        buildTown(w,z,*n);
        if(z.m_depthTownX>=0)return;
    }
}
void buildTown(World &w,Zone &z,const Region::Record &r) {
    if (w.m_layoutSource==LayoutSource::LegacyHost || r.kind!=Region::Record::SceneryCity || (!w.m_client && !w.shownWorld())) return;
    int cx=int(r.center[0]),cy=int(r.center[1]);
    int zx=z.m_position[0]*256, zy=z.m_position[1]*256;
    const bool northMine=w.m_livingGeography && mine_country::northernTown(cy);
    const auto recorded=recordPlan(w,r);
    const int scale=townLinkScale(w,r,recorded);
    const auto box=landBox(w.m_livingGeography,w.m_livingGeography && w.m_marketTerritories>=7,northMine,
                           recorded.count,scale);
    const int north=box.north,south=box.south,wide=box.wide;
    if (cx+wide<zx || cy+north<zy || cx-wide>zx+255 || cy-south>zy+255) return;
    z.m_depthScale=static_cast<unsigned char>(std::max(0,scale));
    z.m_cavernRelief=w.m_livingGeography;
    z.m_cavernVariety=w.m_livingGeography && w.m_marketTerritories>=5;
    // New (polish-revision) worlds carve every floor as an open landscape; older worlds keep their layouts.
    z.m_cavernLandscape=w.m_livingGeography && w.m_marketTerritories>=7;
    z.m_depthTownX=cx; z.m_depthTownY=cy;
    z.m_depthGrade=wollay::townPublicFloor(wollay::townPlan(w.m_generationSeed,cx,cy,r.radius),int(r.height));
    z.m_depthGrand=r.radius==704.f && wollay::grandWide();   // patch 731: the great tower (tower)
    z.m_depthPlan=recordPlan(w,r);
    int grade=z.m_depthGrade;
    unsigned key=wollay::landHash(w.m_generationSeed,cx,cy);
    if(z.m_cavernRelief) {
        caverns::Plan plans[MaxFloors];
        for(int f=0;f<z.m_depthPlan.count;++f) {
            plans[f]=relief(z,f);
            if(plans[f].theme==2 && plans[f].landscape) {
                // 2.2.8: a land's punt crosses its great lake between two piers (FerryRoute.inl),
                // from near the way in to a camp on the far shore. A land without a clear
                // crossing has no ferry; a punt this zone held from an older layout is replaced.
                const long long id=stillwater::key(cx,cy,f);
                const auto &G=caverns::landscape::grid(plans[f],false);
                const int hx=ax(z,f,G.ferryA[0]),hy=cy+G.ferryA[1];
                const bool here=G.ferry && owns(z,hx,hy);
                auto held=std::find_if(z.m_airships.begin(),z.m_airships.end(),[id](const Zone::Airship *a){return a && a->id==id;});
                if(held!=z.m_airships.end() && !here){delete *held;z.m_airships.erase(held);held=z.m_airships.end();}
                if(!here)continue;
                auto *punt=held!=z.m_airships.end()?*held:new Zone::Airship;
                const Fixed deck=Fixed(base(z,f))+Fixed(int(G.ferryWater))+stillwater::hullAboveBase;
                punt->id=id;punt->unused08=stillwater::hull;
                punt->home={Fixed(hx)+.5f,Fixed(hy)+.5f,deck};
                punt->destination={Fixed(ax(z,f,G.ferryB[0]))+.5f,Fixed(cy+G.ferryB[1])+.5f,deck};
                const float dx=float(sign(f)*(G.ferryB[0]-G.ferryA[0])),dy=float(G.ferryB[1]-G.ferryA[1]);
                punt->rotation=punt->currentRotation=float(std::atan2(dy,dx)*180.0/3.141592653589793);
                punt->position=punt->currentPosition=punt->home;punt->heading=0;
                if(held==z.m_airships.end())z.m_airships.push_back(punt);
                continue;
            }
            if(plans[f].theme!=2 || !owns(z,ax(z,f,-stillwater::berth),cy+stillwater::shoreY))continue;
            const long long id=stillwater::key(cx,cy,f);
            if(std::any_of(z.m_airships.begin(),z.m_airships.end(),[id](const Zone::Airship *a){return a && a->id==id;}))continue;
            auto *punt=new Zone::Airship;
            punt->id=id;punt->unused08=stillwater::hull;
            punt->home={Fixed(ax(z,f,-stillwater::berth))+.5f,Fixed(cy+stillwater::shoreY)+.5f,
                        Fixed(base(z,f))+stillwater::hullAboveBase};
            punt->destination={Fixed(ax(z,f,stillwater::berth))+.5f,punt->home[1],punt->home[2]};
            punt->position=punt->currentPosition=punt->home;
            z.m_airships.push_back(punt);
        }
        // 2.2.6: the lowest open block of every surface column as generated (a valley
        // floor, a river or sea bed, a cave), before any floor is carved. An underland's
        // roof stays two blocks under the lowest of a column and its neighbours there.
        // The surface base and opening are kept so the floors can be trimmed away and
        // carved again (depth residency).
        std::vector<int> opening;
        if(z.m_cavernLandscape) {
            opening.assign(256*256,1<<30);
            z.m_depthBase.assign(256*256,0);z.m_depthOpening.assign(256*256,32767);
            const bool eastGallery=wollay::eastWestGallery(w.m_generationSeed,z.m_position[1]);
            const bool northGallery=wollay::northSouthGallery(w.m_generationSeed,z.m_position[0]);
            for(int i=0;i<256*256;++i) {
                const auto &column=z.m_fields[i];
                const int lx=i%256,ly=i/256;
                const bool gallery=(eastGallery && std::abs(ly-128)<=3) ||
                                   (northGallery && std::abs(lx-128)<=3);
                z.m_depthBase[std::size_t(i)]=static_cast<short>(std::clamp(column.m_baseZ,-32000,32000));
                for(int k=0;k<column.m_size;++k) {
                    const Block &b=column.m_blocks[k];
                    if(b.isSolid())continue;
                    // The old miners' trunk has six enclosed air blocks under a rock lid.
                    // Treating its floor as daylight restores a wall across the new dungeon.
                    // Leave a surface break or an unroofed entrance protected as before.
                    if(gallery && b.isInterior() && b.blockType()==BlockAir) {
                        int end=k+1;
                        while(end<column.m_size && column.m_blocks[end].isInterior() &&
                              column.m_blocks[end].blockType()==BlockAir)++end;
                        if(end-k<=6 && end<column.m_size && column.m_blocks[end].isSolid() &&
                           column.m_blocks[end].isInterior()) {
                            k=end;
                            continue;
                        }
                    }
                    opening[std::size_t(i)]=column.m_baseZ+k;
                    break;
                }
                if(opening[std::size_t(i)]<(1<<30))
                    z.m_depthOpening[std::size_t(i)]=static_cast<short>(std::clamp(opening[std::size_t(i)],-32000,32000));
            }
        }
        carveFloors(w,z,z.m_fields,opening);
        return;
    }
    for(int py=std::max(zy,cy-46);py<=std::min(zy+255,cy+46);++py)
        for(int px=std::max(zx,cx-60);px<=std::min(zx+255,cx+60);++px) {
            int x=px-cx,y=py-cy;
            auto &field=z.m_fields[(py%256)*256+px%256];
            bool entrance=std::abs(x)<=12 && std::abs(y)<=12;
            int low=base(z,z.m_depthPlan.count-1)-4, cap=grade-12;
            support(field,low,entrance?grade+23:cap);
            // Retain the surface column, including roads, then seal the underground rooms independently.
            std::fill(field.m_blocks+low-field.m_baseZ,field.m_blocks+cap+1-field.m_baseZ,stone({67,65,70}));
            for(int f=0;f<z.m_depthPlan.count;++f)
                excavate(field,base(z,f),z.m_depthPlan.themes[f],x*sign(f),y,key,f+1<z.m_depthPlan.count);
            for(int f=0;f+1<z.m_depthPlan.count;++f)
                descending(field,base(z,f),y,x*sign(f),galleries[z.m_depthPlan.themes[f]].vein);
            if(entrance) tower(field,grade,x,y);
        }
}
// 2.2.6: the tower stair is validated after every generation pass. Each tread of the
// spiral (towerFlights) is solid and has five blocks of clear headroom (four under
// the street bridge's edge beam), and on open-landscape floors the last landing runs
// out level into the arrival hall under the bay (x 13..26). Whatever a later pass
// set down there (a terrace, plinth, fixture, floor-0 relief) is cleared again.
void secureStair(Zone &z) {
    if(!z.m_cavernRelief || z.m_depthTownX<0 || z.m_depthPlan.count<=0)return;
    const int G=z.m_depthGrade;
    const Color worn(138,126,108);
    auto keep=[&](Field &field,int h,int head,int cap) {
        support(field,h-1,h+head);
        if(!field.m_blocks[h-field.m_baseZ].isSolid())put(field,h,stone(worn,BlockRoad));
        if(!field.m_blocks[h-1-field.m_baseZ].isSolid())put(field,h-1,stone(worn,BlockBuilding));
        for(int k=1;k<=head && h+k<=cap;++k)
            if(field.m_blocks[h+k-field.m_baseZ].blockType()!=BlockAir)put(field,h+k,air());
    };
    if(z.m_cavernLandscape) {
        // 2.2.9: the straight stair (caverns::grand_stair): every tread solid with its headroom
        // clear (through the open deck at its head, to the deck under the tower, to the lane's
        // ceiling beyond it), and the first rows of the Landing level at the bed, eight clear.
        // This also reopens whatever the surface cover (DepthCover.h) closed over the lane.
        namespace S=caverns::grand_stair;
        const bool north=relief(z,0).countryNorth;
        const int bed=base(z,0);
        for(int v=S::Head;v<=S::Foot+S::Reach;++v)for(int a=-S::Half;a<=S::Half;++a) {
            const int px=z.m_depthTownX+a,py=z.m_depthTownY+S::yAt(north,v);
            if(!owns(z,px,py))continue;
            auto &field=z.m_fields[(py%256)*256+px%256];
            if(v>S::Foot){keep(field,bed,8,1<<30);continue;}
            const int d=S::depth(v),h=G-d;
            int cap=v<=S::Tower?(d<=S::Opening?G+5:G-1):bed+S::ceiling(v)-1;
            if(v>S::Tower) {
                // 2.2.11: the lane's headroom never opens into the surface cover (DepthCover.h): ten
                // blocks under the lowest open height round the column as generated (a cellar, a
                // cut) stay as they were; under a flat street that is the lane's own ceiling.
                int sky=1<<30;
                for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx) {
                    const int qx=px+dx,qy=py+dy;
                    if(!owns(z,qx,qy))continue;
                    const std::size_t i=std::size_t((qy%256)*256+qx%256);
                    const Field &column=z.m_fields[i];
                    if(column.m_size>0)sky=std::min(sky,column.m_baseZ+column.m_size);
                    if(i<z.m_depthOpening.size() && z.m_depthOpening[i]!=32767)sky=std::min(sky,int(z.m_depthOpening[i]));
                }
                if(sky<(1<<30))cap=std::max(h+9,std::min(cap,sky-depth_cover::Cover-1));
            }
            keep(field,h,std::max(0,cap-h),cap);
        }
        return;
    }
    for(int y=-7;y<=7;++y)for(int x=-12;x<=26;++x) {
        const int px=z.m_depthTownX+x,py=z.m_depthTownY+y;
        if(!owns(z,px,py))continue;
        auto &field=z.m_fields[(py%256)*256+px%256];
        constexpr int open=1<<30;
        if(x>12) {
            if(z.m_cavernLandscape)keep(field,G-36,6,open);
            continue;
        }
        const int u=std::clamp(x,-9,9);
        const bool deck=x>=-6 && x<=-1;
        if(x<=-9){keep(field,G-9,5,G-1);keep(field,G-27,5,open);}
        else if(x>=9){keep(field,G,5,open);keep(field,G-18,5,open);keep(field,G-36,5,open);}
        else if(y<0){keep(field,G-(9-u)/2,5,deck?G-1:open);keep(field,G-18-(9-u)/2,5,open);}
        else if(y>0){keep(field,G-9-(u+9)/2,5,G-1);keep(field,G-27-(u+9)/2,5,open);}
    }
}
namespace {
Point surveyStand(const Zone &z,int f,bool landing) {
    const int u=landing?10:12;
    const int v=landing?stairRow(z,f,caverns::grand_stair::Foot+16):44;
    const int h=landing?1:(z.m_depthPlan.themes[f]==0?2:3);
    return {Fixed(ax(z,f,u))+.5f,Fixed(z.m_depthTownY+v)+.5f,Fixed(base(z,f)+h)};
}
void addFinds(Zone &z,bool landing) {
    if(!z.m_cavernRelief || z.m_depthTownX<0 || (landing && !linked(z)))return;
    for(int floor=0;floor<z.m_depthPlan.count;++floor) {
        const Point at=surveyStand(z,floor,landing);
        if(!owns(z,int(at[0]),int(at[1])))continue;
        const int theme=z.m_depthPlan.themes[floor];
        const auto &find=guild::surveyFinds[theme];
        Zone::Object object;
        object.type=StaticObjectSack;
        object.rotation=theme==0 && sign(floor)<0?2:0;
        object.position=at;
        object.size={find.width,find.depth,find.height};
        object.unused38=guild::SurveyFindTag|(floor<<8)|theme|(landing?guild::LandingFind:0);
        z.m_objects.push_back(object);
    }
}
}
void furnishSurveyFinds(Zone &z) { addFinds(z,false); }
// The old annex can be inside virgin rock or isolated from today's linked
// stairs. Keep its instrument usable, and put the working one beside camp.
void furnishLandingFinds(Zone &z) { addFinds(z,true); }
bool surveyPoint(World &w,int cx,int cy,int f,Point &p) {
    bool found=false;
    sections(w,cx,cy,[&](Zone &z){
        if(!found && f>=0 && f<z.m_depthPlan.count) {
            p=surveyStand(z,f,linked(z));
            found=true;
        }
    });
    return found;
}
void populate(World &w,Zone &z,const Region::Record &r) {
    if(z.m_depthTownX<0) return;
    int oldSize=int(z.m_spawns.size());
    z.m_depthFixedFirst=z.m_baseSpawnCount;
    z.m_depthObjectFirst=int(z.m_objects.size());
    z.m_depthItemFirst=int(z.m_items.size());
    // Patch 712: the level of the town whose land this is (it may be a neighbouring square's: build).
    const auto *own=w.getRecord(z.m_depthTownX/BlocksPerSceneryRecord,z.m_depthTownY/BlocksPerSceneryRecord);
    addPopulation(w,z,own?own->level:r.level);
    z.m_depthItemCount=int(z.m_items.size())-z.m_depthItemFirst;
    z.m_depthObjectCount=int(z.m_objects.size())-z.m_depthObjectFirst;
    z.m_depthFixedCount=int(z.m_spawns.size())-oldSize;
    // Native generation allocates 256 IDs per zone. Depths have a separate ID range.
    for(int i=oldSize;i<int(z.m_spawns.size());++i) {
        Spawn &s=*z.m_spawns[i];
        const int shoreFirst=int(z.m_spawns.size())-z.m_lakeshoreSpawnCount;
        const long long zoneId=(static_cast<long long>(z.m_position[1])*65536+z.m_position[0])*256;
        s.creatureId=i<shoreFirst?0x5444000000000000LL+zoneId+i-oldSize:
                                  0x4c53000000000000LL+zoneId+i-shoreFirst;
        fillAppearance(s.race,s.appearance,nullptr);
        w.equip(&s,false);
        dress(s);
        fieldcraft::dress(s);
        // 2.2.11: a themed floor's beasts and keeper at their theme's size (DeepFloors.h). The tint
        // is drawn by the client (foeTint).
        // 2.2.18: a dungeon boss or floor creature wears a body of its own (DungeonBosses.h): its box, part seats
        // and scales, the parts it lacks hidden, no worn gear. A boss stands longer (its phases at half and a
        // quarter health need the time).
        if(const auto *body=dungeon_bosses::bodyOf(s.questZone,s.race,s.name)) {
            dungeon_bosses::shapeSpawn(*body,s);
            if(roleOf(s.questZone[2])==Sentinel)s.multipliers.hp*=1.8f;
            // 2.2.19: an Alpha person of a faction carries its duty's weapons (an archer's bow, a shaman's staff);
            // elites, mini-bosses and guards are tougher (DungeonBossRuntime.h kit, temper).
            else {dungeon_bosses::kit(*body,s);dungeon_bosses::temper(*body,s);}
        } else if(const auto *foe=themedFoe(z,s.questZone,s.race)) {
            const float scale=std::clamp(float(foe->scale)/100.f,.5f,4.5f);
            s.appearance.size*=scale;
            if(s.race==RaceBiter)if(const auto rat=pack_hunt::rat(s.name)) {
                pack_hunt::seat(s.appearance,pack_hunt::width(rat));
                s.appearance.appearanceFlags|=(1<<AppearanceFlagBiteAttack)|(1<<AppearanceFlagQuadruped);
            }
        }
        if(marked(s.questZone[2]) && roleOf(s.questZone[2])==Quartermaster) {
            // 2.2.8 (the player: "an 'herb seller' in the dungeon ... sells random materials and tools"):
            // in new worlds the settlement's stallholders sell what their title says, the herb
            // seller herbs and the stallholder the general store's lamps, flasks and road gear.
            // 2.2.9: the settlement's miner's stand (MinerStock.h).
            if(w.m_livingGeography && w.m_marketTerritories>=7 && mining::minerStand(s)) {
                mining::stockMinerStand(s,floorOf(s.questZone[2]));
                continue;
            }
            if(std::strcmp(s.name,"Camp Cook")==0) {
                fieldcraft::stockMineCounter(s.inventory,themeOf(s.questZone[2]));
                continue;
            }
            const bool herbs=std::strncmp(s.name,"Herb Seller",sizeof(s.name))==0;
            const bool stall=std::strncmp(s.name,"Stallholder",sizeof(s.name))==0;
            if(w.m_livingGeography && w.m_marketTerritories>=7 && (herbs || stall)) {
                wollay::stockShop(w,s,herbs?wollay::settlement::Herbalist:wollay::settlement::Grocer,
                                  int(wollay::settlement::TownTier),int(wollay::Mushroom),false,(std::max)(1,int(s.level)),
                                  wollay::landHash(unsigned(w.m_generationSeed),z.m_position[0]*7+(herbs?1:2),z.m_position[1]));
                if(stall && z.m_cavernLandscape)stockMiner(s,floorOf(s.questZone[2]));
                continue;
            }
            w.fillGeneralShop(&s,z.m_position[0],z.m_position[1]);
            if(z.m_cavernRelief) fieldcraft::provisions(s,themeOf(s.questZone[2]));
            if(z.m_cavernLandscape)stockMiner(s,floorOf(s.questZone[2]));
        }
    }
    // Keep the old fixed population and its random equipment rolls intact. Refreshed
    // overworld patrols follow the new fixed range and retain their historical IDs.
    if(w.m_livingGeography && w.m_marketTerritories>=7 && z.m_cavernLandscape)
        for(int f=0;f<z.m_depthPlan.count;++f) {
            const auto p=relief(z,f);
            if(p.look>=0)settleFloorBands(z,oldSize,int(z.m_spawns.size())-z.m_lakeshoreSpawnCount,f,p);
        }
    std::rotate(z.m_spawns.begin()+z.m_baseSpawnCount,z.m_spawns.begin()+oldSize,z.m_spawns.end());
    z.m_baseSpawnCount+=z.m_depthFixedCount;
    // 2.2.16: the added floor beasts' range, where the rotation put it.
    if(z.m_floorPackCount>0)z.m_floorPackFirst=z.m_depthFixedFirst+(z.m_floorPackFirst-oldSize);
    else z.m_floorPackFirst=z.m_floorPackCount=0;
}
void restore(World &w,Zone &z) {
    if(z.m_depthTownX<0 || w.m_client || w.m_name.empty()) return;
    if(z.m_cavernLandscape && z.m_depthPlan.count>0) {
        // Old generated guild sprigs are saved with their exact original positions. Only the
        // pair on the sloping upper stair is retired, including copies due to regrow.
        const int material=guild::galleryMaterial(z.m_depthPlan.themes[0],0);
        const auto end=std::remove_if(z.m_items.begin(),z.m_items.end(),[&](const Zone::ZoneItem &item) {
            const int dx=int(item.position[0])-z.m_depthTownX,dy=int(item.position[1])-z.m_depthTownY;
            return item.flags==(1<<ZoneItemFlagGeneratedMaterial) && item.item.category==ItemCategoryMaterial &&
                   (item.item.id==material || item.item.id==material+1) && dy==-14 && dx>=-11 && dx<=-5 &&
                   item.position[2]>Fixed(base(z,0)+11);
        });
        if(end!=z.m_items.end()){z.m_items.erase(end,z.m_items.end());z.m_modified=true;}
    }
    Ledger state;
    if(readLedger(w,z.m_depthTownX,z.m_depthTownY,state)) apply(z,state,nullptr);
    if(z.m_cavernRelief) {
        BytesIO receipt; bool claimed=false;
        if(w.m_database.readOptional(cacheKey(z),receipt,claimed) && claimed)
            z.m_items.erase(std::remove_if(z.m_items.begin(),z.m_items.end(),[](const Zone::ZoneItem &item){
                return (item.flags&CacheFlag)!=0;
            }),z.m_items.end());
    }
}
// Old saves already have a sack on this exact slot. Draw the regenerated wares
// there without reordering old camp, rescue, bed or survey interactions.
int savedCounterTheme(World &w,const Point &position) {
    auto *z=w.zone(int(position[0])/256,int(position[1])/256);
    if(!z || !z->m_cavernRelief || int(position[1])!=z->m_depthTownY+22)return -1;
    const int floor=elevationFloor(*z,position);
    if(floor<0 || int(position[0])!=ax(*z,floor,-20) || int(position[2])!=base(*z,floor)+1)return -1;
    return z->m_depthPlan.themes[floor];
}
bool locate(World &w,const Point &pos,int &townX,int &townY,int &floor) {
    auto *z=w.zone(int(pos[0])/256,int(pos[1])/256);
    if (!z) return false;
    floor=elevationFloor(*z,pos);
    if (floor<0) return false;
    townX=z->m_depthTownX; townY=z->m_depthTownY;
    return true;
}
// 2.2.12: the floor under a traveler for the soundtrack: its catalogue theme (-1 on older worlds and
// untheme'd floors) and its depth tier (the theme's tier, else the floor's place in the stack).
#include "ChartCanopies.inl"
bool onTownStair(World &w,const Point &pos) {
    const auto *z=w.zone(int(pos[0])/256,int(pos[1])/256);
    if(!z || !z->m_cavernLandscape || !z->m_depthPlan.count)return false;
    const int x=int(pos[0])-z->m_depthTownX,y=int(pos[1])-z->m_depthTownY;
    const int v=caverns::grand_stair::along(mine_country::northernTown(z->m_depthTownY),y);
    if(v>=caverns::grand_stair::Foot || !caverns::grand_stair::lane(x,v))return false;
    return std::abs(float(pos[2])-(z->m_depthGrade-caverns::grand_stair::depth(v)))<8.f;
}
bool floorMusic(World &w,const Point &pos,int &look,int &tier) {
    auto *z=w.zone(int(pos[0])/256,int(pos[1])/256);
    if(!z || z->m_depthTownX<0 || z->m_depthPlan.count<=0) return false;
    const int floor=elevationFloor(*z,pos);
    if(floor<0 || floor>=z->m_depthPlan.count) return false;
    look=lookOf(*z,floor);
    tier=look>=0?deep_floors::themes[look].tier:deep_floors::tierOf(floor,z->m_depthPlan.count);
    return true;
}
// 2.2.14 (the player: "in the dungeon it still plays the happy village music"): the soundtrack's floor for a point
// well under a town's streets that elevationFloor leaves on the surface: an open shaft over it, or a column
// whose blocks are not here yet on arrival. The floor whose slab (the same slabs elevationFloor samples)
// is nearest the height, within 24 blocks, inside the town's land box. updateScore asks it only for a
// traveler inside the town's footprint and more than 24 blocks under its grade.
bool floorMusicBelow(World &w,const Point &pos,int &look,int &tier) {
    auto *z=w.zone(int(pos[0])/256,int(pos[1])/256);
    if(!z || z->m_depthTownX<0 || z->m_depthTrimmed || z->m_depthPlan.count<=0) return false;
    const int x=int(pos[0])-z->m_depthTownX,y=int(pos[1])-z->m_depthTownY;
    const auto box=landBox(*z);
    if(std::abs(x)>box.wide || y>box.north || y< -box.south) return false;
    const float h=float(pos[2]);
    const int drop=z->m_cavernLandscape && !linked(*z)?caverns::landscape::descent(mine_country::northernTown(z->m_depthTownY),y):0;
    int best=-1;
    float gap=1e9f;
    for(int f=0;f<z->m_depthPlan.count && f<MaxFloors;++f) {
        const float bed=float(base(*z,f)-drop);
        const float low=bed-10.5f,high=bed+float(pitchOf(*z)-9);
        const float d=h<low?low-h:h>high?h-high:0.f;
        if(d<gap){gap=d;best=f;}
    }
    if(best<0 || gap>24.f) return false;
    look=lookOf(*z,best);
    tier=look>=0?deep_floors::themes[look].tier:deep_floors::tierOf(best,z->m_depthPlan.count);
    return true;
}
// 2.2.12 (floor skies, FloorSkyLine.h): for the chunk mesher while the viewer stands on a sky floor of
// the town at (townX, townY): the absolute height from which each column of a width x height window at
// (x0, y0) is left out of the mesh: the sky line, or an open cell's own roof where the sky is open (its
// overhang curving into the walls), whichever is lower; INT_MAX where nothing is (the arrival's rock);
// until: up to where the floor above may begin (the clip plane hides what is higher, and the surface
// keeps its mesh). roofCut (may be null) marks the columns whose own roof is left out. Render only. False while the
// town's land is not loaded here or the floor keeps its cave.
bool skyHideTable(World &w,int townX,int townY,int floor,int x0,int y0,int width,int height,int *out,
                  int *until,unsigned char *roofCut) {
    Zone *z=w.zone(townX/256,townY/256);
    if(!z || z->m_depthTownX!=townX || z->m_depthTownY!=townY) {
        z=w.zone(x0/256,y0/256);
        if(!z || z->m_depthTownX!=townX || z->m_depthTownY!=townY) return false;
    }
    if(!z->m_cavernLandscape || z->m_depthTrimmed || floor<0 || floor>=z->m_depthPlan.count) return false;
    const int look=lookOf(*z,floor);
    if(look<0 || deep_floors::skies[look].mode==deep_floors::SkyCave) return false;
    // A town shows one sky at most (FloorSky.inl survey: the same rule).
    if(deep_floors::skyFloorOf(deep_floors::townKey(townX,townY,dealSalt(z->m_depthPlan)),z->m_depthPlan.count)!=floor) return false;
    const int line=deep_floors::skies[look].line;
    // Patch 712: a linked floor is laid out about its own origin, like a first floor, and is level.
    const bool level=linked(*z),top0=level || floor==0;
    const bool north=northOf(*z,floor);
    const int origin=originOf(*z,floor);
    const int bed=base(*z,floor);
    const auto &rock=caverns::landscape::grid(relief(*z,floor),false);
    for(int j=0;j<height;++j) {
        const int v=y0+j-townY,sv=v-origin;
        const float cut=floor_sky_line::cut(north,sv,line,top0,level);
        const bool shut=cut>=floor_sky_line::Shut;
        const int top=bed+floor_sky_line::above(north,sv,level);
        for(int i=0;i<width;++i) {
            int &hide=out[j*width+i];
            until[j*width+i]=top;
            if(roofCut)roofCut[j*width+i]=0;
            if(shut){hide=INT_MAX;continue;}
            hide=bed+int(std::ceil(cut));
            const int u=(x0+i-townX)*sign(floor);
            if(!rock.inside(u,v) || !floor_sky_line::roofless(north,u,sv,top0))continue;
            const auto &c=rock.at(u,v);
            // An open cell's air runs from over its ground to under its roof (CavernLandscapeRender.inl).
            if((c.flags&caverns::landscape::Open) && bed+c.roof<hide) {
                hide=bed+c.roof;
                if(roofCut)roofCut[j*width+i]=1;   // the mesher also leaves out what hangs from that roof
            }
        }
    }
    return true;
}
bool rescuePoint(World &w,int cx,int cy,int f,Point &result) {
    if(f<0 || f>=MaxFloors) return false;
    int x=cx+sign(f)*27,y=cy+24;
    auto *z=w.zone(x/256,y/256);
    // Patch 712: on a linked lower floor the point is on its Landing (the zone under the tower knows the town).
    if(f && z && z->m_depthTownX==cx && z->m_depthTownY==cy && linked(*z) && f<z->m_depthPlan.count) {
        const int ly=stairRow(*z,f,caverns::grand_stair::Foot+12);
        x=cx+sign(f)*10;y=cy+ly;
        auto *land=w.zone(x/256,y/256);
        if(!land || land->m_depthTownX!=cx || land->m_depthTownY!=cy)return false;
        result={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(base(*land,f)+surface(*land,f,10,ly)+1)};
        return true;
    }
    if(!z || z->m_depthTownX!=cx || z->m_depthTownY!=cy || f>=z->m_depthPlan.count) return false;
    result={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(base(*z,f)+surface(*z,f,27,24)+1)};
    return true;
}
bool canopyAbove(World &w,const Zone &zone,int floor,int x,int y,int foot,bool fungus,int &height) {
    namespace L=caverns::landscape;
    if(floor<0 || floor>=zone.m_depthPlan.count || !zone.m_cavernLandscape || zone.m_depthTrimmed) return false;
    const auto grid=L::cachedGrid(relief(zone,floor),false);
    const int u=(x-zone.m_depthTownX)*sign(floor),v=y-zone.m_depthTownY;
    if(!grid || !grid->inside(u,v) || !w.getField(x,y)) return false;
    const int bed=base(zone,floor);
    for(int z=foot+2;z<=foot+20;++z) {
        if(!w.getBlock(x,y,z,nullptr).isSolid()) continue;
        const auto part=L::piece(*grid,u,v,z-bed);
        const bool matches=fungus?
            part==L::Part::Gill || part==L::Part::GillGlow || part==L::Part::CapOchre ||
                part==L::Part::CapRust || part==L::Part::CapViolet:
            part==L::Part::Leaf || part==L::Part::LeafShade || part==L::Part::LeafGlow ||
                part==L::Part::LeafTip || part==L::Part::LeafGrey;
        if(!matches || w.getBlock(x,y,z-1,nullptr).blockType()!=BlockAir) return false;
        height=z;
        return true;
    }
    return false;
}
EnvironmentCell environmentAt(const Zone &z,int floor,int worldX,int worldY) {
    namespace L=caverns::landscape;
    EnvironmentCell result;
    if(!z.m_cavernLandscape || z.m_depthTownX<0 || z.m_depthTrimmed || floor<0 || floor>=z.m_depthPlan.count)return result;
    const auto g=L::cachedGrid(relief(z,floor),false);
    const int x=(worldX-z.m_depthTownX)*sign(floor),y=worldY-z.m_depthTownY;
    if(!g || g->landCover.empty() || !g->inside(x,y))return result;
    const auto &c=g->at(x,y);
    if(!(c.flags&L::Open))return result;
    const int bed=base(z,floor);
    result.look=g->look;result.ground=bed+c.ground;result.roof=bed+c.roof;
    result.habitat=int(L::habitatsAt(*g,x,y));result.cover=g->landCover[(y-g->y0)*g->w+x-g->x0];
    result.flow=L::waterRun(*g,x,y);
    if(result.flow && !g->currentTile.empty()){
        const int tile=((y-g->y0)/8)*((g->w+7)/8)+(x-g->x0)/8;
        if(int sample=g->currentTile[tile]){
            const auto &v=g->current[sample-1];
            const float length=std::max(1.f,std::hypot(float(v[2]),float(v[3])));
            result.currentX=v[2]*sign(floor)/length;result.currentY=v[3]/length;
        }
    }
    if(c.water>c.ground){result.water=bed+L::streamSurface(*g,x,y);result.receiveWater=bed+c.water;}
    return result;
}
void hearLandmark(World &w,Creature &player,int instrument,float pitch) {
    namespace L=caverns::landscape;
    if(w.m_client || !w.m_livingGeography || player.m_entityData.hp<=0 || !std::isfinite(pitch))return;
    const auto position=player.m_entityData.position;
    const int x=int(position[0]),y=int(position[1]);
    auto *z=w.zone(x/256,y/256);if(!z || !z->m_cavernLandscape || z->m_depthTownX<0 || z->m_depthTrimmed)return;
    const int f=elevationFloor(*z,position);if(f<0)return;
    const auto &rock=L::grid(relief(*z,f),false);
    const int cx=z->m_depthTownX,cy=z->m_depthTownY,turn=sign(f),floorZ=base(*z,f);
    const int k=L::wonderAt(rock,(x-cx)*turn,y-cy,0);if(k<0)return;
    const auto &wd=rock.wonder[k];
    const bool crystal=wd.kind==L::Cathedral;
    if(!(crystal && (instrument==lifeway::Pipe || instrument==lifeway::Lute)) &&
       !(wd.kind==L::Colossus && instrument==lifeway::Drum))return;
    refrain::Answer a;a.room={cx+wd.x*turn,cy+wd.y,floorZ};a.start=unsigned(w.getClock());
    a.crystal=crystal;a.pitch=std::clamp(pitch,.65f,1.4f);
    if(w.m_refrains)for(const auto &r:w.m_refrains->rooms)if(r.room==a.room && a.start-r.start<3600u)return;
    const auto eye=player.sightPosition();
    std::vector<std::pair<float,refrain::Face>> heard;
    for(const auto &m:rock.marks) {
        if(crystal?m.kind!=L::Spire:(m.kind!=L::Statue && m.kind!=L::Stele))continue;
        const int dx=m.x-wd.x,dy=m.y-wd.y;
        if(dx*dx+dy*dy>wd.r*wd.r)continue;
        for(float level:{.36f,.58f,.20f}) {
            const Point aim(Fixed(cx+turn*m.x)+.5f,Fixed(cy+m.y)+.5f,Fixed(floorZ+m.ground+(m.top-m.ground)*level)+.5f);
            refrain::Face face;
            auto belongs=[&](const plasma::Vector<3,int> &v){
                const auto part=L::markPart(m,(v[0]-cx)*turn,v[1]-cy,v[2]-floorZ);
                return crystal?(part==L::Part::Crystal || part==L::Part::Glow):
                    (part==L::Part::Stone || part==L::Part::Rock || part==L::Part::Glow);
            };
            if(!refrain::strikeFace(w,eye,aim,belongs,face))continue;
            heard.emplace_back(plasma::Vector<3,float>(face.air-eye).squaredLength(),face);break;
        }
    }
    std::stable_sort(heard.begin(),heard.end(),[](const auto &a,const auto &b){return a.first<b.first;});
    for(const auto &hit:heard) {
        if(a.count && plasma::Vector<3,float>(hit.second.air-a.faces[0].air).squaredLength()<25.f)continue;
        a.faces[a.count++]=hit.second;if(a.count==2)break;
    }
    rememberRefrain(w,a);
}
int wonderHere(World &w,const Point &position) {
    const int x=int(position[0]),y=int(position[1]);
    const Zone *z=w.zone(x/256,y/256);
    if(!z || !z->m_cavernLandscape || z->m_depthTownX<0 || z->m_depthTrimmed)return -1;
    const int floor=elevationFloor(*z,position);
    if(floor<0)return -1;
    const auto &rock=caverns::landscape::grid(relief(*z,floor),false);
    if(rock.wonders<=0)return -1;
    const int k=caverns::landscape::wonderAt(rock,(x-z->m_depthTownX)*sign(floor),y-z->m_depthTownY,4);
    return k<0?-1:int(rock.wonder[k].kind);
}
bool townRevival(World &w,int cx,int cy,Point &result) {
    const auto *z=w.zone(cx/256,cy/256);
    if(!z || z->m_depthTownX!=cx || z->m_depthTownY!=cy) return false;
    const int street=z->m_depthGrade+1;
    if(z->m_cavernLandscape) {
        // 2.2.9: beside the tower's angel statue (addPopulation), on its forecourt.
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
            auto *around=w.zone(cx/256+dx,cy/256+dy);
            if(!around)continue;
            for(const auto &s:around->m_objects) {
                if(!surface_shrines::roadStatue(s))continue;
                const int sx=int(s.position[0]),sy=int(s.position[1]);
                if(std::abs(sx-cx)>48 || std::abs(sy-cy)>48)continue;
                constexpr int sides[][2]={{0,-3},{3,0},{0,3},{-3,0},{2,2},{2,-2},{-2,2},{-2,-2}};
                for(const auto &step:sides) {
                    const int h=surface_shrines::footing(w,sx+step[0],sy+step[1],around);
                    if(h<1 || std::abs(h+1-int(s.position[2]))>2)continue;
                    result={Fixed(sx+step[0])+.5f,Fixed(sy+step[1])+.5f,Fixed(h+1)};
                    return true;
                }
            }
        }
    }
    // The tower stands to ring 12 round the town's centre with an arch in each face.
    // Wake on open street ground just outside one of them, south face first.
    constexpr int arches[][2]={{0,-15},{0,15},{15,0},{-15,0}};
    for(const auto &arch:arches) {
        Point step;
        if(surface_shrines::findPatch(w,cx+arch[0],cy+arch[1],4,nullptr,step) &&
           std::abs(float(step[2])-float(street))<=4.f) {
            result=step;
            return true;
        }
    }
    if(!z->m_cavernRelief) return false;
    // The plank bridge across the shaft (TowerGallery.inl) is laid at street grade in
    // every relief tower, so it holds even before the street columns stream in.
    result={Fixed(cx-3)+.5f,Fixed(cy-6)+.5f,Fixed(street)};
    return true;
}
bool openSurvey(World &w,int cx,int cy,int f,ServerUpdates &out) {
    if(w.m_client || w.m_name.empty() || f<0 || f>=floorCount(w,cx,cy)) return false;
    Ledger s;
    if(!readLedger(w,cx,cy,s)) return false;
    if(!(s.survey&(1<<f))) {
        s.survey|=1<<f;
        if(!saveLedger(w,cx,cy,s)) return false;
    }
    sections(w,cx,cy,[&](Zone &z){apply(z,s,&out);});
    return true;
}
bool inSurvey(World &w,const Point &pos,int cx,int cy,int f) {
    int x,y,n;
    if(!locate(w,pos,x,y,n) || x!=cx || y!=cy || n!=f) return false;
    auto *z=w.zone(int(pos[0])/256,int(pos[1])/256);
    return (z->m_depthSurveys&(1<<f)) && box((int(pos[0])-cx)*sign(f),int(pos[1])-cy,12,42,4,3);
}
void retry(World &w,Zone &z,ServerUpdates &out) {
    if(!w.m_client && z.m_openingVaults){if(linked(z))tickGates(z,unsigned(w.getClock()),out);else tickVaults(z,unsigned(w.getClock()),out);}
    if(w.m_client || z.m_depthTownX<0 || (z.m_depthLedgerReady && !z.m_depthPending)) return;
    if(z.m_depthRetryAt && unsigned(w.getClock())-z.m_depthRetryAt<1500u) return;
    z.m_depthRetryAt=unsigned(w.getClock());
    Ledger s;
    if(!readLedger(w,z.m_depthTownX,z.m_depthTownY,s)) return;
    if(z.m_depthPending) {
        s.clear|=z.m_depthPending;
        const int finalBit=1<<(z.m_depthPlan.count-1);
        if (s.clear&finalBit) s.survey|=finalBit;
        if(!saveLedger(w,z.m_depthTownX,z.m_depthTownY,s)) return;
        z.m_depthPending=0;
    }
    sections(w,z.m_depthTownX,z.m_depthTownY,[&](Zone &other){apply(other,s,&out);});
}
void defeat(World &w,const Creature &c,ServerUpdates &out) {
    auto q=c.m_entityData.questZone;
    if(w.m_client || !marked(q[2]) || roleOf(q[2])!=Sentinel || floorOf(q[2])>=MaxFloors) return;
    auto slot=c.m_entityData.spawnSlot;
    auto *z=w.zone(slot[0],slot[1]);
    if(!z) {
        // The guardian outlived its streamed home zone. Record the clear for
        // its own town anyway: hand it to another loaded section of that town
        // (which retries a failed write), or write the town ledger directly.
        // Setting a clear bit twice is harmless, so a later kill cannot double it.
        const int f=floorOf(q[2]),count=floorCount(w,q[0],q[1]);
        if(f>=count) return;
        Zone *holder=nullptr;
        sections(w,q[0],q[1],[&](Zone &other){if(!holder && other.m_depthPlan.count==count)holder=&other;});
        if(holder) {
            holder->m_depthPending|=1<<f; holder->m_depthRetryAt=0;
            retry(w,*holder,out);
            return;
        }
        Ledger s;
        if(!readLedger(w,q[0],q[1],s)) return;
        s.clear|=1<<f;
        if(f==count-1) s.survey|=1<<f;
        saveLedger(w,q[0],q[1],s);
        return;
    }
    if(z->m_depthTownX!=q[0] || z->m_depthTownY!=q[1] || floorOf(q[2])>=z->m_depthPlan.count) return;
    z->m_depthPending|=1<<floorOf(q[2]); z->m_depthRetryAt=0;
    retry(w,*z,out);
}
bool keeperWay(World &w,const plasma::Vector<3,int> &home,Point &way,int &floor,int &floors) {
    if(!townSentinel(home[2]))return false;
    floor=floorOf(home[2]);
    const Zone *town=nullptr;
    sections(w,home[0],home[1],[&](Zone &z){if(!town && z.m_depthPlan.count>0 && z.m_cavernRelief)town=&z;});
    if(!town)return false;
    const Zone &z=*town;
    floors=z.m_depthPlan.count;
    if(floor>=floors)return false;
    const auto plan=relief(z,floor);
    // The way down: the head of the floor's down stair beside its sealed shaft. On the last floor,
    // where there is nothing further, the old archive whose lintel the last keeper's fall opens.
    if(z.m_cavernLandscape) {
        // Patch 712: on a linked floor the way on is the hall behind the keeper's doors.
        const auto gate=gateSite(z,floor);
        if(gate.valid) {
            way={Fixed(ax(z,floor,0))+.5f,Fixed(z.m_depthTownY+gateRow(z,floor,gate,caverns::link_stair::LegTop+8))+.5f,Fixed(base(z,floor)+1)};
            return true;
        }
        const auto v=vaultAt(z,floor);
        if(v.valid){way={Fixed(z.m_depthTownX+v.x)+.5f,Fixed(z.m_depthTownY+v.y)+.5f,Fixed(base(z,floor)+v.h+1)};return true;}
    }
    const int x=floor+1<floors?49:24,y=floor+1<floors?-36:43;
    const auto c=caverns::townColumn(plan,x,y);
    way={Fixed(ax(z,floor,x))+.5f,Fixed(z.m_depthTownY+y)+.5f,Fixed(base(z,floor)+(c.open?c.ground:1))};
    return true;
}
const wchar_t *compassWord(float dx,float dy) {
    // Patch 725 (the player: "It said enemies were northwest of me, so I looked at the compass and headed northwest, but it was the opposite direction"): Alpha's compass on the screen reads north at +y and east at +x (measured: looking along +y it shows N, along +x it shows E), so these words had north and south the wrong way round. The words follow the compass now; the sector index is unchanged.
    static const wchar_t *const words[8]={L"east",L"north-east",L"north",L"north-west",L"west",L"south-west",L"south",L"south-east"};
    const float a=std::atan2(dy,dx);
    const int k=int(std::lround(a/0.78539816f));
    return words[((k%8)+8)%8];
}
bool pointWay(World &w,const Point &from,const std::wstring &line,float &yaw,const wchar_t *&compass) {
    int townX,townY,floor;
    if(!w.m_livingGeography || !locate(w,from,townX,townY,floor))return false;
    auto *z=w.zone(int(from[0])/256,int(from[1])/256);
    if(!z || !z->m_cavernLandscape || floor>=z->m_depthPlan.count)return false;
    std::wstring said(line);
    for(auto &c:said)c=wchar_t(std::towlower(c));
    // 2.2.222 (writing pass): whole words only (a plural s allowed). A bare substring pointed every
    // "innkeeper", "garden", "hidden" or "golden" line at the keeper's den, with a direction tacked on.
    auto has=[&](const wchar_t *word){
        const size_t len=std::wcslen(word);
        for(size_t at=said.find(word);at!=std::wstring::npos;at=said.find(word,at+1)) {
            const size_t end=at+len;
            const bool before=at==0 || !std::iswalpha(said[at-1]);
            const bool after=end>=said.size() || !std::iswalpha(said[end]) ||
                             (said[end]==L's' && (end+1>=said.size() || !std::iswalpha(said[end+1])));
            if(before && after)return true;
        }
        return false;
    };
    const auto plan=relief(*z,floor);
    const auto &G=caverns::landscape::grid(plan,false);
    namespace L=caverns::landscape;
    const int u=(int(std::floor(float(from[0])))-townX)*sign(floor),v=int(std::floor(float(from[1])))-townY;
    int tx=0,ty=0;bool named=false;
    // A set-piece by its kind's words, then a camp, the way down, the keeper.
    static const wchar_t *const wonderWords[L::WonderKinds]={L"lantern",L"cathedral",L"falls",L"gorge",L"colossus",
                                                              L"rime",L"pools",L"garden",L"chasm"};
    for(int k=0;k<G.wonders && !named;++k)
        if(has(wonderWords[G.wonder[k].kind])){tx=G.wonder[k].x;ty=G.wonder[k].y;named=true;}
    if(!named && has(L"camp")) {
        long long best=1ll<<60;
        for(int c=0;c<G.camps;++c) {
            const long long d=caverns::districts::square(G.camp[c].x-u,G.camp[c].y-v);
            if(d>14*14 && d<best){best=d;tx=G.camp[c].x;ty=G.camp[c].y;named=true;}
        }
    }
    if(!named && floor+1<z->m_depthPlan.count &&
       (has(L"stair") || has(L"way down") || has(L"shaft") || has(L"floor below") || has(L"deeper") || has(L"next floor")))
    {
        tx=49;ty=-36;named=true;
        // Patch 712: a linked floor's way down is through the keeper's doors at the far end.
        const auto gate=gateSite(*z,floor);
        if(gate.valid){tx=0;ty=gateRow(*z,floor,gate,caverns::link_stair::ArenaGap+2);}
    }
    if(!named && (has(L"keeper") || has(L"boss") || has(L"den") || has(L"lair") || has(L"hollow") || has(L"beast") ||
                  has(L"far end") || has(L"just ahead")))
        {tx=G.lairX;ty=G.lairY;named=true;}
    if(!named || !G.inside(u,v))return false;
    // The shortest walk over the floor: four ways, a block up or any short drop, swimming at the surface.
    // 2.2.17 (freezes): a breadth-first search over the whole floor grid ran for every line spoken
    // underground. Now one search per floor and place, run backwards from the place (every cell then
    // knows its next step toward it), is kept (the last 8) and serves every speaker and every line
    // about that place; the answer is the same shortest walk.
    const int W=G.w,H=G.h,N=W*H;
    auto stand=[&](int i)->int{
        const auto &c=G.cells[std::size_t(i)];
        if(!(c.flags&L::Open) || c.roof-c.ground<3)return -999;
        return (c.water!=-128 && c.water>c.ground)?int(c.water):int(c.ground);
    };
    struct WayField { const void *grid=nullptr; int town[3]={0,0,0},w=0,h=0,x0=0,y0=0,tx=0,ty=0; std::vector<int> next; };
    thread_local std::vector<WayField> fields;
    WayField *field=nullptr;
    for(auto &f:fields)
        if(f.grid==&G && f.town[0]==townX && f.town[1]==townY && f.town[2]==floor && f.w==W && f.h==H && f.x0==G.x0 && f.y0==G.y0 && f.tx==tx && f.ty==ty){field=&f;break;}
    if(!field) {
        if(fields.size()>=8)fields.erase(fields.begin());
        fields.emplace_back();
        field=&fields.back();
        field->grid=&G;field->town[0]=townX;field->town[1]=townY;field->town[2]=floor;field->w=W;field->h=H;field->x0=G.x0;field->y0=G.y0;field->tx=tx;field->ty=ty;
        auto &next=field->next;
        next.assign(std::size_t(N),-2);
        std::vector<int> queue;
        // Every standing cell within 3 of the place is a goal (-1).
        for(int y=(std::max)(0,ty-3-G.y0);y<=(std::min)(H-1,ty+3-G.y0);++y)
            for(int x=(std::max)(0,tx-3-G.x0);x<=(std::min)(W-1,tx+3-G.x0);++x) {
                const int i=y*W+x;
                if(stand(i)!=-999){next[std::size_t(i)]=-1;queue.push_back(i);}
            }
        for(std::size_t q=0;q<queue.size();++q) {
            const int i=queue[q],x=i%W,y=i/W;
            const int b=stand(i);
            const int d[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &e:d) {
                const int nx=x+e[0],ny=y+e[1];
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                if(next[std::size_t(j)]!=-2)continue;
                const int a=stand(j);
                // A step from j to i: up at most a block, down at most four.
                if(a==-999 || b>a+1 || b<a-4)continue;
                next[std::size_t(j)]=i;queue.push_back(j);
            }
        }
    }
    const int s0=(v-G.y0)*W+(u-G.x0);
    float du=float(tx-u),dv=float(ty-v);
    if(s0>=0 && s0<N && field->next[std::size_t(s0)]!=-2) {
        // The point about twenty steps out along the walk (or the place itself when nearer).
        int at=s0;
        for(int k=0;k<20 && field->next[std::size_t(at)]>=0;++k)at=field->next[std::size_t(at)];
        du=float(G.x0+at%W-u);dv=float(G.y0+at/W-v);
    }
    if(du*du+dv*dv<.5f)return false;
    const float dx=du*float(sign(floor)),dy=dv;
    yaw=std::atan2(-dx,dy)*57.29578f;
    compass=compassWord(dx,dy);
    return true;
}
void keeperFallen(World &w,const Creature &keeper,const Creature *killer,ServerUpdates &out,std::set<Zone*> *changed) {
    const auto &q=keeper.m_entityData.questZone;
    if(w.m_client || !w.m_livingGeography || !townSentinel(q[2]))return;
    const int f=floorOf(q[2]);
    // Only the fall that clears the floor (a later keeper of a cleared floor never stands again).
    bool cleared=false,sliding=false;
    sections(w,q[0],q[1],[&](Zone &z){
        if((z.m_depthCleared|z.m_depthPending)&(1<<f))cleared=true;
        if(linked(z))sliding=true;
    });
    if(cleared)return;
    Point way;int floor=0,floors=0;
    const bool known=keeperWay(w,q,way,floor,floors);
    const bool last=known && floor+1>=floors;
    // A chime over the body.
    ServerUpdates::SoundPacket chime;
    chime.position=plasma::Vector<3,float>(keeper.m_entityData.position);
    chime.sound=SoundMagic02;chime.pitch=.62f;chime.volume=.95f;
    out.sounds.push_back(chime);
    ServerUpdates::ParticlePacket motes;
    motes.position=keeper.m_entityData.position;motes.position[2]+=Fixed(1.5f);
    motes.color={1.f,.86f,.52f,.95f};motes.type=WakeGlow;motes.count=36;motes.size=.32f;motes.spread=2.4f;
    motes.acceleration={0.f,0.f,2.6f};
    out.particles.push_back(motes);
    if(known && !sliding) {
        // The sealed way opening: a low rumble and a rising shimmer of gold at it.
        ServerUpdates::SoundPacket rumble;
        rumble.position=plasma::Vector<3,float>(way);rumble.sound=SoundSlamGround;rumble.pitch=.55f;rumble.volume=1.f;
        out.sounds.push_back(rumble);
        for(int k=0;k<4;++k) {
            ServerUpdates::ParticlePacket glow;
            glow.position=way;glow.position[2]+=Fixed(1.f+1.6f*float(k));
            glow.color={1.f,.84f,.46f,.9f};glow.type=WakeGlow;glow.count=14;glow.size=.36f;glow.spread=1.8f;
            glow.acceleration={0.f,0.f,1.8f};
            out.particles.push_back(glow);
        }
    }
    // The reward, to the traveler who struck the blow (or the owner of the pet that did).
    const Creature *winner=killer;
    if(winner && winner->m_entityData.hostilityType==HostilityPet)winner=w.creatureByID(winner->m_entityData.ownerId);
    if(winner && winner->m_entityData.hostilityType!=HostilityPlayer)winner=nullptr;
    const int level=std::max(1,int(keeper.m_entityData.level));
    const unsigned key=caverns::hash(unsigned(q[0]),q[1],f);
    Item spirit;spirit.category=ItemCategoryMaterial;spirit.id=MaterialItemSpirit;
    spirit.material=static_cast<unsigned char>(ItemMaterialFireSpirit+((key>>7)%4u));
    spirit.rarity=ItemRarityBlue;spirit.level=static_cast<short>(level);
    Item piece=w.randomItem(level,last?ItemRarityYellow:ItemRarityPurple);
    piece.category=ItemCategoryWeapon;piece.rarity=last?ItemRarityYellow:ItemRarityPurple;
    if(const auto *boss=dungeon_bosses::bossOf(keeper)){piece.id=boss->lootWeapon;piece.material=boss->lootMaterial;}
    else {piece.id=WeaponGreatsword;piece.material=ItemMaterialIron;}
    std::set<Zone*> local;
    auto *changes=changed?changed:&local;
    Point spot=keeper.m_entityData.position;spot[2]+=Fixed(1);
    for(const Item &prize:{spirit,piece}) {
        w.dropReservedItem(prize,spot,0.f,1.f,changes,winner,true);
        spot[0]+=Fixed(.75f);
    }
    if(!changed)for(const auto *section:local)out.items.emplace_back(*section);
}


bool allowed(const Zone &z,const Spawn &s,const Point &viewer) {
    int tag=s.questZone[2];
    if(wollay::scarCombat(tag)) {
        if(tag==wollay::ScarGuardian && z.m_scarGate!=1) return false;
        return float(viewer[2])>=z.m_scarBed-8 && float(viewer[2])<=z.m_scarBed+36;
    }
    if(!marked(tag)) return true;
    int f=floorOf(tag);
    // Patch 712 (the player: "there's absolutely no enemies down here on the second floor. Not even friendly npcs"): a
    // linked floor is reached only through the doors of the floor over it (or by a waystone already found), so its
    // people and beasts no longer wait on that floor's ledger.
    if (f>=z.m_depthPlan.count || !z.m_depthLedgerReady || elevationFloor(z,viewer)!=f || (f && !linked(z) && !(z.m_depthCleared&(1<<(f-1))))) return false;
    if(roleOf(tag)!=Sentinel)return true;
    // Progress keeps the door open. A return trip can fight the keeper again.
    if((z.m_depthPending&(1<<f)) || ((z.m_depthCleared&(1<<f)) && !z.m_cavernLandscape))return false;
    if(z.m_cavernLandscape && int(z.m_journeyStage[f])<10) {
        const auto &g=caverns::landscape::grid(relief(z,f),false);
        if(int(z.m_journeyStage[f])<int(g.journey.size()))return false;
    }
    return true;
}
#include "CavernPatrols.inl"
#include "KeeperAnswer.inl"
#include "KeeperRange.inl"
namespace {
Behavior *keeperRange() {return new KeeperRange;}
}
bool campTruce(World &w,const Creature *first,const Creature *second) {
    if(!w.m_livingGeography || !first || !second)return false;
    const auto *foe=first,*visitor=second;
    if(foe->m_entityData.hostilityType!=HostilityEnemy)std::swap(foe,visitor);
    if(foe->m_entityData.hostilityType!=HostilityEnemy)return false;
    const auto &e=visitor->m_entityData;
    const auto &q=e.questZone;
    if(e.hostilityType==HostilityFriendlyNpc && marked(q[2]) &&
       (roleOf(q[2])==Adventurer || roleOf(q[2])==Wounded)) {
        // Patch 755: an adventurer who has left the fire to help a traveler is in that fight, both ways,
        // until they turn back (Underfolk.inl, Expedition::lend).
        const auto *party=dynamic_cast<const underfolk::Expedition*>(visitor->m_behavior);
        return !party || !party->helping;
    }
    const bool crew=e.hostilityType==HostilityFriendlyNpc && marked(q[2]) &&
                    (roleOf(q[2])==Surveyor || roleOf(q[2])==Quartermaster ||
                     roleOf(q[2])==LakeGuide || roleOf(q[2])==LakeCook || roleOf(q[2])==Resident);
    // Travelers can leave the sanctuary and fight. Ambient survey parties keep their own counsel.
    if(!crew && e.hostilityType!=HostilityPlayer && e.hostilityType!=HostilityPet)return false;
    const auto &home=foe->m_entityData.questZone;
    // The keeper's leash binds the keeper only: it never answers, pursues or strikes
    // a traveler beyond its walled hollow, but an arrow, bolt or companion sent from
    // outside still lands on it (the traveler acts when it is the first creature).
    // A traveler who struck it from outside rouses it (KeeperAnswer.inl): within a
    // bounded reach of its hollow on its own floor, that traveler may be answered.
    if(foe==first && townSentinel(home[2])) {
        const int beyond=beyondHollow(w,home,e.position);
        if(beyond==2 || (beyond==1 && !roused(w,*foe,*visitor)))return true;
    }
    // A stray can follow a previous shift down the stair, and field fauna do
    // not carry the miners' floor tag. Find the room under this visitor's feet.
    auto atRefuge=[&](const Point &p) {
        const int x=int(p[0]),y=int(p[1]);
        const auto *zone=w.zone(x/256,y/256);
        if(!zone || !zone->m_cavernRelief || zone->m_depthTownX<0)return false;
        const int floor=elevationFloor(*zone,p);
        if(floor<0)return false;
        const int u=(x-zone->m_depthTownX)*sign(floor),v=y-zone->m_depthTownY;
        const int theme=zone->m_depthPlan.themes[floor];
        const bool firstSteps=floor==0 && std::abs(u-17)<=5 && std::abs(v-3)<=4;
        // 2.2.6: the first floor's settlement is a refuge from end to end. 2.2.8: so is every
        // land's haven (floor 0's cup and outpost, a deeper floor's stair camp), within its signs.
        bool settled=false;
        if(zone->m_cavernLandscape) {
            const auto &rock=caverns::landscape::grid(relief(*zone,floor),false);
            settled=(rock.at(u,v).more&(caverns::landscape::Town|caverns::landscape::Haven))!=0 ||
                    (floor==0 && std::abs(u-17)<=10 && std::abs(v)<=7);
        }
        // Patch 712: a linked lower floor has no cup about the tower; its refuge is its Landing (the grid's haven).
        const bool cup=!(floor && linked(*zone));
        if(!(cup && firstSteps) && !settled && !(cup && caverns::refuge(u,v)) && !(cup && theme==2 && stairfoot::camp(u,v)))return false;
        const float ground=float(base(*zone,floor)+surface(*zone,floor,u,v));
        return float(p[2])>=ground-1.f && float(p[2])<=ground+7.f;
    };
    if(atRefuge(e.position))return true;
    if(e.hostilityType!=HostilityPet)return false;
    const auto *owner=w.creatureByID(e.ownerId);
    return owner && owner->m_entityData.hostilityType==HostilityPlayer && atRefuge(owner->m_entityData.position);
}
bool confinedGuardian(const plasma::Vector<3,int> &home) {
    return townSentinel(home[2]) || (home[2]==wollay::ScarGuardian && home[0]<0 && home[0]>=-ash::Rooms);
}
bool sentinelLanding(World &w,const plasma::Vector<3,int> &home,const plasma::Vector<3,float> &body,
                     const Point &aim,Point &standing) {
    if(!w.m_livingGeography || !confinedGuardian(home))return false;
    const bool archive=home[2]==wollay::ScarGuardian;
    const caverns::landscape::Grid *arena=nullptr;
    int arenaBase=0;
    int cx,cy,dir,h;
    Zone *z=nullptr;
    if(archive) {
        const auto crown=wollay::crownPlan(w.m_generationSeed,true);
        const auto sector=wollay::scarZoneAt(crown,home[0]);
        z=w.zone(sector.u,sector.v);
        if(!z || z->m_scarBasin!=home[0])return false;
        const auto plan=ash::plan(crown.key,-home[0]);
        if(plan.sector!=ash::Sectors-1)return false;
        cx=sector.u*256+128+ash::CounterweightX;
        cy=sector.v*256+128;
        h=z->m_scarBed+ash::courtFloor(plan);
        dir=1;
    } else {
        const int f=floorOf(home[2]);
        z=w.zone(int(aim[0])/256,int(aim[1])/256);
        if(!z || z->m_depthTownX!=home[0] || z->m_depthTownY!=home[1])
            z=w.zone(home[0]/256,home[1]/256);
        if(!z || !z->m_cavernRelief || z->m_depthTownX!=home[0] || z->m_depthTownY!=home[1] || f>=z->m_depthPlan.count)return false;
        const auto plan=relief(*z,f);
        const auto den=caverns::countryOf(plan).keeper();
        dir=sign(f);cx=ax(*z,f,den.x);cy=home[1]+den.y;
        h=base(*z,f)+caverns::townColumn(plan,den.x,den.y).ground;
        if(plan.landscape) {
            // 2.2.8: a ranging keeper settles where it is (kept within its range), not in its den.
            const auto &rock=caverns::landscape::grid(plan,false);
            arena=&rock;arenaBase=base(*z,f);
            cx=ax(*z,f,rock.lairX);cy=home[1]+rock.lairY;h=arenaBase+rock.lairGround;
            if(rock.territory>0) {
                int au=(int(aim[0])-home[0])*dir,av=int(aim[1])-home[1];
                const float du=float(au-rock.lairX),dv=float(av-rock.lairY),d=std::sqrt(du*du+dv*dv);
                const float edge=float(rock.territory);
                if(d>edge){au=rock.lairX+int(du*edge/d);av=rock.lairY+int(dv*edge/d);}
                const auto &col=rock.at(au,av);
                if((col.flags&caverns::landscape::Open) && !(col.flags&caverns::landscape::Wet)) {
                    cx=ax(*z,f,au);cy=home[1]+av;h=base(*z,f)+col.ground;
                }
            }
        }
        z=w.zone(cx/256,cy/256);
        if(!z || z->m_depthTownX!=home[0] || z->m_depthTownY!=home[1])return false;
    }
    const int u=std::clamp((int(aim[0])-cx)*dir,-6,5),v=std::clamp(int(aim[1])-cy,-5,5);
    const int pads[][2]={{u,v},{0,0},{-4,-4},{4,4},{-4,4},{4,-4},{-1,5},{2,-4}};
    const Point half(body*.5f);
    auto settle=[&](int x,int y,int ground) {
        if(arena) {
            const auto &cell=arena->at((x-home[0])*dir,y-home[1]);
            if(!(cell.flags&caverns::landscape::Open) || (cell.flags&caverns::landscape::Wet))return false;
            ground=arenaBase+cell.ground;
        }
        Point center{Fixed(x)+.5f,Fixed(y)+.5f,Fixed(ground)+1.1f+half[2]};
        const auto low=toBlock(center-half),high=toBlock(center+half);
        bool clear=true;
        for(int py=low[1];py<=high[1] && clear;++py)for(int px=low[0];px<=high[0] && clear;++px) {
            Zone *supportZone=owns(*z,px,py)?z:w.zone(px/256,py/256);
            if(!supportZone || (!archive && (supportZone->m_depthTownX!=home[0] ||
               supportZone->m_depthTownY!=home[1] || supportZone->m_depthTrimmed)) ||
               !w.getBlock(px,py,ground,supportZone).isSolid()){clear=false;break;}
            for(int pz=low[2];pz<=high[2];++pz)
                if(w.getBlock(px,py,pz,supportZone).blockType()!=BlockAir){clear=false;break;}
        }
        if(clear && !w.isBlocked(center,body,true)) {standing=center;return true;}
        return false;
    };
    for(const auto &pad:pads)if(settle(cx+dir*pad[0],cy+pad[1],h))return true;
    if(arena) {
        // A keeper with a broad footprint may straddle a step or a fixture at any
        // particular pad. Search the flat arena from its centre outward.
        for(int radius=0;radius<=16;radius+=2)for(int y=-radius;y<=radius;y+=2)for(int x=-radius;x<=radius;x+=2)
            if(std::max(std::abs(x),std::abs(y))==radius &&
               settle(home[0]+(arena->lairX+x)*dir,home[1]+arena->lairY+y,h))return true;
    }
    return false;
}
bool rollPosition(World &w,Zone &z,Spawn &s) {
    int tag=s.questZone[2];
    if((z.m_cavernRelief || z.m_scarBasin<0) && confinedGuardian(s.questZone)) {
        auto body=s.appearance.size;
        if(s.appearance.appearanceFlags&(1<<AppearanceFlagTinted))body*=2.f;
        Point center;
        if(!sentinelLanding(w,s.questZone,body,s.position,center))return false;
        s.position=center;s.position[2]-=Fixed(body[2]*.5f+.1f);
        return true;
    }
    if(w.m_livingGeography && tag==wollay::ScarDenizen && z.m_scarBasin>0)return patrolPlace(w,z,s);
    if(!marked(tag) || roleOf(tag)!=Wanderer)return true;
    const int f=floorOf(tag);
    if (f>=z.m_depthPlan.count)return false;
    if(z.m_cavernRelief)return patrolPlace(w,z,s);
    const int theme=z.m_depthPlan.themes[f];
    unsigned key=wollay::landHash(w.m_generationSeed,z.m_depthTownX,z.m_depthTownY);
    unsigned roll=wollay::landHash(unsigned(s.creatureId)^unsigned(w.getClock()),w.m_time,w.m_day);
    for(int i=0;i<80;++i) {
        roll=wollay::landHash(roll,i,f);
        int x=int(roll%74)-33,y=int((roll>>12)%60)-29;
        if(!openColumn(theme,x,y,key) || x< -30 || (y>=15 && x< -13) || (theme==2 && lake(x,y)) ||
            feature(theme,x,y,1,key) || feature(theme,x,y,2,key)) continue;
        int px=ax(z,f,x),py=z.m_depthTownY+y;
        if(!owns(z,px,py)) continue;
        int h=base(z,f)+surface(z,f,x,y);
        if(w.getBlock(px,py,h+1,&z).isSolid() || w.getBlock(px,py,h+2,&z).isSolid() ||
           !w.getBlock(px,py,h,&z).isSolid()) continue;
        s.position={Fixed(px)+.5f,Fixed(py)+.5f,Fixed(h+1)};
        return true;
    }
    return true; // Legacy saves retain the spawn authored at generation when no alternate is found.
}

void dress(Spawn &s) {
    int tag=s.questZone[2];
    if(!marked(tag) || floorOf(tag)>=MaxFloors || themeOf(tag)>=ThemeCount) return;
    const int theme=themeOf(tag), depth=floorOf(tag);
    const auto &g=galleries[theme];
    if (combatActor(tag)) {
        // Native race multipliers differ by more than an order of magnitude. Set the
        // encounter budget after equipment rolls so changing gallery cannot invert it.
        const bool boss=roleOf(tag)==Sentinel;
        // Regional missions must never overwrite the level or equipment of a town encounter.
        s.appearance.appearanceFlags &= ~(1 << AppearanceFlagMissionLevel);
        s.multipliers.hp=boss?470.f*(1.f+.12f*depth):155.f*(1.f+.19f*depth);
        s.multipliers.damage=(boss?11.f:6.f)*(1.f+.15f*depth);
        s.multipliers.armor=(boss?3.f:1.5f)+.17f*depth;
        s.multipliers.resistance=s.multipliers.armor;
    }
    auto &a=s.appearance;
    if(roleOf(tag)==Sentinel) {
        const int sentryArts[]={AbilityQuake,AbilityHornCharge,AbilityWaterSplash,AbilityScream,AbilityFireRay,AbilityTeleport};
        const int court=deep_work::born(depth,theme,s.race);
        s.specialSkills.push_back(court>=0?deep_work::courts[court].skill:sentryArts[theme]);
        if(court>=0) {
            // Retain the race's articulated body and its natural part drop. The
            // smaller quarry keepers have heavier working limbs and headpieces.
            if(court==0 || court==3 || court==4 || court==9) {
                a.headScale*=1.18f; a.feetScale*=1.12f; a.chestScale*=1.16f;
            }
            if(court==2 || court==8)a.tailScale*=1.17f;
        }
        a.size*=1.18f; a.headScale*=1.2f; a.chestScale*=1.13f; a.handsScale*=1.15f;
    } else if (roleOf(tag)==Wanderer) {
        if(!s.name[0])return; // Alpha anatomy and equipment, no generic gallery skill
        const int hunters[]={AbilitySmash,AbilityIntercept,AbilityWaterSplash,AbilityAmbush,AbilityFireball,AbilityScream};
        const int swarms[]={AbilityRetreat,AbilityKick,AbilityMonsterCharge,AbilityForwardRoll,AbilityExplosion,AbilityRetreat};
        s.specialSkills.push_back(s.race==g.hunterRace?hunters[theme]:swarms[theme]);
        a.headScale*=s.race==g.hunterRace?1.14f:.91f;
        a.chestScale*=s.race==g.hunterRace?.94f:1.12f;
    } else if(roleOf(tag)==LakeGuide) a.hairColor={112,65,38};
    else if(roleOf(tag)==LakeCook) a.hairColor={153,136,111};
    else if(roleOf(tag)==Resident || roleOf(tag)==Adventurer || roleOf(tag)==Wounded) {}
    else a.hairColor=g.vein;
}
const wchar_t *dialogue(const Creature &c,bool carvedCavern) {
    int tag=c.m_entityData.questZone[2];
    // 2.2.6 underlands: the settlement's people and the expedition parties.
    if(marked(tag) && (roleOf(tag)==Resident || roleOf(tag)==Adventurer || roleOf(tag)==Wounded)) {
        const unsigned pick=unsigned(c.m_id^(c.m_id>>17))*2654435761u>>7;
        static const wchar_t *folk[]={
            L"Mind the rails. The carts come down from the face whether you're on them or not.",
            L"Up top they call this the Deepway. We call it home. The lamps are ours, the dark past the yards isn't.",
            L"The inn keeps a pot on all night. Nobody down here sleeps the same hours twice.",
            L"Ore goes up the lift, bread comes down it. Some weeks that's all the news there is.",
            L"Past the last houses it's wild ground. Folk who go out there come back with stories, or they don't.",
            L"The guild posts its notices by the door. Half of them are for people who went further than they meant to.",
            L"My grandmother dug the first cellar here. Now there's a street over it.",
            L"Listen for the cart bells. If they stop ringing, someone's hurt down the line."};
        static const wchar_t *party[]={
            L"We camp where the lamps are and walk where they aren't. Keeps the counting simple.",
            L"There's a whole country down here. Rivers, forests of the stuff, a sky of rock. You'll see.",
            L"The keeper dens right out at the far end. We've watched it come down to drink from the ridge. That's close enough.",
            L"Mind the borders between the caverns. The ground changes, and so does whatever lives on it.",
            L"If you're heading out, the next fire is farther than it looks. Everything is, down here.",
            L"We came down for ore and stayed for the view. Don't tell the guild.",
            L"I played a tune by a stair once. It played the first note back, flat. We took the long way home.",
            L"Old Wen played his drum by a heap of gold. Every penny rolled uphill. He kept his purse shut."};
        static const wchar_t *hurt[]={
            L"Something came out of the dark and kept coming. We're not moving until our legs work again.",
            L"If you're going on, thin out what's following us. We'll be here. We haven't much choice.",
            L"Our healer's spent. Every shadow past the fire looks like teeth tonight.",
            L"We got turned around past the ridge. Took the long way back, and the long way bit."};
        if(roleOf(tag)==Resident)return folk[pick%8u];
        if(roleOf(tag)==Adventurer)if(const auto *tip=worksites::advice(c.m_entityData.name))return tip;
        if(roleOf(tag)==Wounded)return hurt[pick%4u];
        return party[pick%(sizeof(party)/sizeof(*party))];
    }
    if(marked(tag) && carvedCavern) {
        if(roleOf(tag)==LakeGuide)return L"Both banks lead to the amber stair lamp. Swim over the dark gravel if you like. Abyss fish gather in the middle of the cut.";
        if(roleOf(tag)==LakeCook)return L"Leave the wet boots by the tally. The kettle is yours if you brought something to cook; there's a dry roll under the striped fly.";
    }
    if(!marked(tag) || floorOf(tag)>=MaxFloors || themeOf(tag)>=ThemeCount || (roleOf(tag)!=Surveyor && roleOf(tag)!=Quartermaster)) return nullptr;
    static const wchar_t *lines[ThemeCount]={
        L"Boots quiet, friend. The blue seams sing back.",
        L"Count the teeth. A missing cog means the next one is moving.",
        L"The ferry line goes slack before the cistern surges.",
        L"Keep to the pale roots. The flowering ones sleep lightly.",
        L"The coals turn white before the bellows draw.",
        L"We keep a lamp for everyone who went past the last shelf."};
    static const wchar_t *livingLines[ThemeCount]={
        L"The first blue seam rings before its twin. Beyond the wash, follow the chipped blue lamps down the split face. The Resonator is past the last bend.",
        L"Two rows of brass teeth snap in turn. Wait in a broken tooth. The old haulage drops past the crosscut to the wheel the keeper still turns.",
        L"Hear that intake? The north sluice lifts before the south. Beyond it, board the punt between its lamps. The brass knock means cast off.",
        L"When the cap breathes, its neighbour follows. The pale roots lead past the brook and under the canopy. Their thick ends meet in the elder's den.",
        L"When one grate hisses the other will flare. Take the cold strip. Follow the clinker downhill, past the flue lamps, to the last brazier.",
        L"Dust falls before the shelves let go. Walk between the piles. Past the ink wash, the shelf lamps lead to the buried reading room."};
    if(roleOf(tag)==Quartermaster && std::strncmp(c.m_entityData.name,"Miner",sizeof(c.m_entityData.name))==0)
        return L"The good seams catch the light, even down here. Iron gives to any honest pick. The bright stones laugh at soft steel.";
    if(roleOf(tag)==Quartermaster && carvedCavern)return mine_counter::greeting(themeOf(tag));
    if(roleOf(tag)==Quartermaster) return L"Dry wick and a bed by the stove. Keep inside the four lamps to rest.";
    const int court=carvedCavern?deep_work::which(floorOf(tag),themeOf(tag)):-1;
    if(court>=0 && roleOf(tag)==Surveyor)return deep_work::courts[court].advice;
    if(carvedCavern && themeOf(tag)==2 && roleOf(tag)==Surveyor)
        return L"Mira and Orin tend the striped tents. The rope punt serves the sluice. For the Matron, follow the lower lamp-cut watercourse to the old lock.";
    return carvedCavern?livingLines[themeOf(tag)]:lines[themeOf(tag)];
}
namespace {
bool trapCell(int f,int x,int y) {
    // Six crossings have different footprints. An untrapped lane always remains.
    switch(f) {
    case 0:return box(x,y,-11,0,3,2);
    case 1:return box(x,y,9,-21,5,1);
    case 2:return oval(x,y,3,-22,7,5);
    case 3:return oval(x,y,13,24,4,4);
    case 4:return box(x,y,19,0,2,3);
    default:return box(x,y,-4,23,5,2);
    }
}
void burst(ServerUpdates &out,const Point &p,Color color,int count,int sound,float pitch,float spread) {
    ServerUpdates::ParticlePacket particle;
    particle.position=p;
    particle.acceleration={0,0,2.2f};
    particle.color={color[0]/255.f,color[1]/255.f,color[2]/255.f,.85f};
    particle.count=count; particle.size=.20f; particle.type=WakeGlow; particle.spread=spread;
    out.particles.push_back(particle);
    ServerUpdates::SoundPacket effect;
    effect.position=plasma::Vector<3,float>(p);
    effect.sound=sound;
    effect.volume=sound==spellsound::Waystone?.36f:sound==spellsound::Waygate?.28f:.52f;
    effect.pitch=pitch;
    out.sounds.push_back(effect);
}
bool crossed(unsigned now,int elapsed,unsigned period,unsigned phase) {
    return (now+period-phase)%period<unsigned(std::max(0,elapsed));
}
bool strikeShape(int f,float x,float y) {
    float d=x*x+y*y;
    switch(f) {
    case 0:return d>=12.f && d<=94.f;
    case 1:return std::abs(x)<2.f || std::abs(y)<2.f;
    case 2:return d<56.f;
    case 3:return std::abs(x+y)<3.f || std::abs(x-y)<3.f;
    case 4:return d>17.f && d<117.f;
    default:return d>=45.f;
    }
}
struct TrapVoice { int warning, impact, particle; float size; };
const TrapVoice trapVoices[] = {
    {SoundMagic02,SoundChannelHit,ParticleGlow,.18f},
    {SoundDropCoin,SoundSpikeTrap,ParticleLitCube,.25f},
    {SoundStepWater3,SoundWatersplashHit,ParticleRain,.22f},
    {SoundSwirl,SoundAbsorb,ParticleLeaf,.22f},
    {SoundSwingSlow2,SoundFireTrap,ParticleFire,.26f},
    {SoundDropItem,SoundSlamGround,ParticleLitCube,.26f}
};
bool nearCrossing(const Point &p,const Point &origin) {
    return std::abs(float(p[0]-origin[0]))<=25.f && std::abs(float(p[1]-origin[1]))<=24.f &&
           std::abs(float(p[2]-origin[2]))<=15.f;
}
void crossingCue(ServerUpdates &out,const Zone &zone,int f,const caverns::Plan &rock,
                 int beat,bool warning,bool sound=true) {
    const int kind=rock.theme;
    const auto &site=cavern_traps::crossings[kind];
    const auto &voice=trapVoices[kind];
    const auto &color=galleries[kind].glow;
    Point soundAt;
    int emitted=0;
    for(int x=site.x-site.radiusX;x<=site.x+site.radiusX;++x) {
        for(int y=site.y-site.radiusY;y<=site.y+site.radiusY;++y) {
            if(!cavern_traps::covers(kind,x,y,beat,f/ThemeCount) || (x+y+200)%2) continue;
            const auto col=caverns::townColumn(rock,x,y);
            if(!col.open) continue;
            const int high=kind==2 ? (std::max)(col.ground,col.water) : col.ground;
            const float level=kind==5 ? (warning ? 4.5f : 2.7f) : warning ? .85f : 1.25f;
            ServerUpdates::ParticlePacket cue;
            cue.position={Fixed(ax(zone,f,x))+.5f,Fixed(zone.m_depthTownY+y)+.5f,
                          Fixed(base(zone,f)+high)+level};
            cue.color={color[0]/255.f,color[1]/255.f,color[2]/255.f,warning?.84f:.98f};
            cue.type=warning ? (kind==5?ParticleLitCube:ParticleGlow) : voice.particle;
            cue.count=warning ? 1 : kind==2 || kind==4 ? 3 : 2;
            cue.size=warning ? .23f : voice.size*1.45f;
            cue.spread=warning ? .24f : .56f;
            const float rising=kind==5 ? (warning?-1.3f:-5.8f) : kind==4?6.2f:2.1f;
            cue.acceleration={0.f,kind==2?(beat==0?5.f:8.f):0.f,warning && kind!=5?.45f:rising};
            out.particles.push_back(cue);
            if(!emitted++) soundAt=cue.position;
        }
    }
    if(!emitted || !sound) return;
    ServerUpdates::SoundPacket note;
    note.position=plasma::Vector<3,float>(soundAt);note.sound=warning?voice.warning:voice.impact;
    note.pitch=(warning?.72f:.97f)+(beat?.13f:0.f);note.volume=warning?.47f:.65f;
    out.sounds.push_back(note);
}
void liveCrossing(World &w,const Zone &z,Creature &c,int f,int x,int y,int elapsed,
                  ServerUpdates &out,std::set<Zone*> &changed) {
    const int kind=z.m_depthPlan.themes[f];
    const auto &site=cavern_traps::crossings[kind];
    if(std::abs(x-site.x)>26 || std::abs(y-site.y)>25) return;
    const unsigned cycle=cavern_traps::period(kind,f),clock=unsigned(w.getClock());
    const unsigned offset=caverns::hash(z.m_depthPlan.salt,f,kind)%cycle;
    const bool warn=cavern_traps::crossed(clock,elapsed,cycle,offset,0);
    const bool first=cavern_traps::crossed(clock,elapsed,cycle,offset,site.warning);
    const bool last=cavern_traps::crossed(clock,elapsed,cycle,offset,site.warning+site.second);
    const bool ring=cavern_traps::crossed(clock,elapsed,cycle,offset,site.warning/2);
    const bool answer=cavern_traps::crossed(clock,elapsed,cycle,offset,site.warning+site.second/2);
    if(!warn && !first && !last && !ring && !answer) return;
    const auto rock=relief(z,f);
    const auto at=caverns::townColumn(rock,site.x,site.y);
    const Point origin={Fixed(ax(z,f,site.x))+.5f,Fixed(z.m_depthTownY+site.y)+.5f,
                        Fixed(base(z,f)+at.ground)+1.f};
    if(!nearCrossing(c.m_entityData.position,origin)) return;
    bool voice=true;
    // The server relays one physical event to the party. Each traveller still
    // resolves their own footing, jump, roll and damage on the appropriate beat.
    for(const auto &entry:w.m_creatures) {
        if(entry.first>=c.m_id) break;
        const auto &other=entry.second->m_entityData;
        if(other.hostilityType==HostilityPlayer && other.hp>0 && nearCrossing(other.position,origin)) {
            voice=false;
            break;
        }
    }
    if(voice && warn) crossingCue(out,z,f,rock,0,true);
    if(voice && ring) crossingCue(out,z,f,rock,0,true,false);
    if(voice && answer) crossingCue(out,z,f,rock,1,true,false);
    if(voice && first) {
        crossingCue(out,z,f,rock,0,false);
        crossingCue(out,z,f,rock,1,true);
    }
    if(voice && last) crossingCue(out,z,f,rock,1,false);
    if(voice && (first || last)) {
        // The working strikes whatever stands in it, not only travellers.
        // Denizens do not read the warning, so one led across on the beat
        // takes the full blow (bosses keep their arena and are spared).
        std::vector<long long> struck;
        for(const auto &entry:w.m_creatures) {
            const Creature *other=entry.second;
            if(!other || other->m_entityData.hostilityType!=HostilityEnemy || other->m_entityData.hp<=0 ||
               other->m_entityData.rarity>=2 || !nearCrossing(other->m_entityData.position,origin) ||
               elevationFloor(z,other->m_entityData.position)!=f) continue;
            const int ox=(int(other->m_entityData.position[0])-z.m_depthTownX)*sign(f);
            const int oy=int(other->m_entityData.position[1])-z.m_depthTownY;
            const auto ground=caverns::townColumn(rock,ox,oy);
            if(!ground.open) continue;
            const int level=base(z,f)+(kind==2?(std::max)(ground.ground,ground.water):ground.ground);
            const float lift=float(other->m_entityData.position[2])-float(level);
            if((first && cavern_traps::exposed(kind,ox,oy,lift,0,f/ThemeCount)) ||
               (last && cavern_traps::exposed(kind,ox,oy,lift,1,f/ThemeCount)))
                struck.push_back(entry.first);
        }
        for(long long id:struck) {
            Creature *other=w.creatureByID(id);
            if(!other || other->m_entityData.hp<=0) continue;
            HitPacket blow;
            blow.attackerId=-1;blow.targetId=id;blow.position=other->m_entityData.position;
            blow.damage=(std::max)(1.f,other->maxHP()*(std::min)(.6f,3.f*(site.damage+.004f*f)));
            blow.stunTime=(std::max)(site.stun,600);blow.actionLockTime=site.recovery;
            w.applyHit(blow,&out,&changed);
        }
    }
    if((!first && !last) || c.m_entityData.rollTime>0 || c.m_entityData.binaryToggles.dodge) return;
    const auto foot=caverns::townColumn(rock,x,y);
    if(!foot.open) return;
    const int floor=base(z,f)+(kind==2?(std::max)(foot.ground,foot.water):foot.ground);
    const float height=float(c.m_entityData.position[2])-float(floor);
    const int beat=first && cavern_traps::exposed(kind,x,y,height,0,f/ThemeCount)?0:
                   last && cavern_traps::exposed(kind,x,y,height,1,f/ThemeCount)?1:-1;
    if(beat<0) return;
    HitPacket hit;
    hit.attackerId=-1;hit.targetId=c.m_id;hit.position=c.m_entityData.position;
    hit.damage=(std::max)(1.f,c.maxHP()*(site.damage+.004f*f));
    hit.stunTime=site.stun;hit.actionLockTime=site.recovery;
    if(kind==1) hit.direction[0]=float(sign(f)*(beat?1:-1))*7.f;
    if(kind==2) hit.direction={0.f,beat?15.f:12.f,2.f};
    if(kind==4) hit.direction[2]=6.f;
    const float before=c.m_entityData.hp;
    w.applyHit(hit,&out,&changed);
    static const wchar_t *observer=_wgetenv(L"NOVA_VISIBLE_CAVERN_CUES");
    if(observer && *observer) {
        static std::ofstream sample(std::filesystem::path(std::wstring(observer)+L".crossing-hits.tsv"),std::ios::app);
        if(sample.tellp()==0)sample<<"world_clock_ms\tplayer\tfloor\ttheme\tbeat\tx\ty\theight\thp_before\thp_after\n";
        sample<<w.getClock()<<'\t'<<c.m_id<<'\t'<<f+1<<'\t'<<kind<<'\t'<<beat<<'\t'<<x<<'\t'<<y
              <<'\t'<<height<<'\t'<<before<<'\t'<<c.m_entityData.hp<<'\n';
        sample.flush();
    }
}

void hurt(World &w,Creature &player,long long attacker,float fraction,int stun,ServerUpdates &out,std::set<Zone*> &changed) {
    if(player.m_entityData.rollTime>0 || player.m_entityData.binaryToggles.dodge) return;
    HitPacket hit;
    hit.targetId=player.m_id; hit.attackerId=attacker; hit.position=player.m_entityData.position;
    hit.damage=std::max(1.f,player.maxHP()*fraction); hit.stunTime=stun;
    w.applyHit(hit,&out,&changed);
}
}
void treadPlates(World &w,Zone &z,Creature &c,int f,ServerUpdates &out);   // DungeonPoi.inl
void step(World &w,Creature &c,int elapsed,ServerUpdates &out,std::set<Zone*> &changed) {
    // Patch 755: a camp's adventurer who is held in talk still hears a traveler's fight by the fire.
    if(!w.m_client && c.m_talkHoldMs>0 && c.m_entityData.hostilityType==HostilityFriendlyNpc &&
       marked(c.m_entityData.questZone[2]))
        if(auto *party=dynamic_cast<underfolk::Expedition*>(c.m_behavior))party->rouse(c,w,elapsed);
    if(w.m_client || c.m_entityData.hostilityType!=HostilityPlayer || c.m_entityData.hp<=0) return;
    const auto &pos=c.m_entityData.position;
    int cx,cy,f;
    if(!locate(w,pos,cx,cy,f)) return;
    auto *z=w.zone(int(pos[0])/256,int(pos[1])/256);
    // An older save can put someone in the former room behind the stairs.
    // Only relocate a completely buried character, never a stair traveller.
    if(z && linked(*z) && !z->m_depthTrimmed && std::abs(int(pos[2])-base(*z,f))<=15) {
        namespace S=caverns::grand_stair;
        const int px=toBlock(pos[0]),py=toBlock(pos[1]),pz=toBlock(pos[2]);
        const int v=S::along(northOf(*z,f),py-cy-originOf(*z,f));
        const int side=std::abs(px-cx);
        if(v>=-49 && v<=S::Foot+8 && side<=68 && !S::landing(side,v) &&
           w.getBlock(px,py,pz,z).isSolid() && w.getBlock(px,py,pz+1,z).isSolid()) {
            const int y=cy+stairRow(*z,f,S::Foot+4),h=base(*z,f)+1;
            auto *land=w.zone(cx/256,y/256);
            if(land && !land->m_depthTrimmed && w.getBlock(cx,y,h-1,land).isSolid() &&
               !w.getBlock(cx,y,h,land).isSolid() && !w.getBlock(cx,y,h+1,land).isSolid()) {
                auto &e=c.m_entityData;
                e.position={Fixed(cx)+.5f,Fixed(y)+.5f,Fixed(h)};
                e.velocity={0.f,0.f,0.f};e.acceleration={0.f,0.f,0.f};
                c.m_fallStartHeight=float(h);
                ServerUpdates::ScarPassage cue{};
                cue.worldSeed=w.getSeed();cue.player=c.m_id;cue.reply=WaystoneArrive;
                cue.position=e.position;cue.layer=f+1;out.scarPassages.push_back(cue);
                return;
            }
        }
    }
    if(z && z->m_cavernLandscape)treadPlates(w,*z,c,f,out);   // patch 712
    unsigned t=unsigned(w.getClock()),period=4700u-unsigned(f)*150u;
    const int theme=z->m_depthPlan.themes[f];
    const auto &g=galleries[theme];
    int x=(int(pos[0])-cx)*sign(f),y=int(pos[1])-cy;
    const int sounds[]={SoundMagic02,SoundSpikeTrap,SoundWatersplash,SoundChannelHit,SoundFireHit,SoundLichScream};
    // Patch 712 (the player: "a lot of random background/ambience sound effects when I'm in the dungeon that don't
    // fit at all. Like it sounds like things breaking, things being thrown. Remove them"): an open floor with
    // its own look has neither the old worksites nor the old trapped crossing, but their sounds (cracking
    // crystal, a pump axle, a chain) and the crossing's beats (dropped coins, spikes, a slam) still played
    // where those used to stand, and the crossing still struck. Both are off there.
    const bool openFloor=linked(*z);
    if(z->m_cavernRelief && theme!=2 && !openFloor) {
        const auto rock=relief(*z,f);
        const int side=y>12?0:1;
        const auto site=basin_craft::site(rock.seed,side);
        const unsigned interval=17000u+(rock.seed%6900u)+side*3500u;
        if(basin_craft::squared(x-site.x,y-site.y)<22*22 &&
           crossed(t,elapsed,interval,(rock.seed/7)%interval)) {
            const auto lamp=crossingLamp(*z,f,4+side);
            bool firstHearer=true;
            for(const auto &entry:w.m_creatures) {
                if(entry.first>=c.m_id)break;
                const auto &other=entry.second->m_entityData;
                if(other.hostilityType!=HostilityPlayer || other.hp<=0 ||
                   elevationFloor(*z,other.position)!=f)continue;
                const int dx=(int(other.position[0])-cx)*sign(f)-site.x,dy=int(other.position[1])-cy-site.y;
                if(basin_craft::squared(dx,dy)<22*22){firstHearer=false;break;}
            }
            if(firstHearer) {
                ServerUpdates::SoundPacket sound{};
                sound.position=plasma::Vector<3,float>(lamp.position);
                sound.sound=basin_craft::firstSound+theme;
                sound.volume=.29f;sound.pitch=.91f+.04f*site.variant;
                out.sounds.push_back(sound);
            }
        }
    }
    if(z->m_cavernRelief && y>=70 && !z->m_cavernLandscape) {
        const auto rock=relief(*z,f);
        const auto &s=caverns::countrySurvey(rock);
        const auto voice=underway::marker(s,1);
        unsigned cadence=14300u+rock.seed%4800;
        auto audible=[&](const Creature &listener) {
            auto &e=listener.m_entityData;
            if(e.hostilityType!=HostilityPlayer || e.hp<=0 || elevationFloor(*z,e.position)!=f)return false;
            int a=(int(e.position[0])-cx)*sign(f)-voice.p.x,b=int(e.position[1])-cy-voice.p.y;
            return std::abs(a)<24 && std::abs(b)<24 && a*a+b*b<24*24;
        };
        if(audible(c) && crossed(t,elapsed,cadence,rock.seed%cadence)) {
            bool first=true;
            for(const auto &entry:w.m_creatures) {
                if(entry.first>=c.m_id)break;
                if(entry.second && audible(*entry.second)){first=false;break;}
            }
            if(first) {
                ServerUpdates::SoundPacket sound{};
                auto at=crossingLamp(*z,f,(theme==2?4:6)+1);
                sound.position=plasma::Vector<3,float>(at.position);
                sound.sound=basin_craft::firstSound+theme;sound.volume=.31f;sound.pitch=.83f+.025f*rock.span;
                out.sounds.push_back(sound);
            }
        }
    }
    // 2.2.8: floor 0's cup is the haven on a land; its old trapped crossing lies quiet.
    if(z->m_cavernRelief){if(!(z->m_cavernLandscape && f==0) && !openFloor)liveCrossing(w,*z,c,f,x,y,elapsed,out,changed);}
    else if(trapCell(theme,x,y)) {
        bool warning=crossed(t,elapsed,period,0), sprung=crossed(t,elapsed,period,940);
        if(warning || sprung)
            burst(out,Point(pos[0],pos[1],base(*z,f)+surface(*z,f,x,y)+1),g.glow,sprung?13:4,sounds[theme],sprung?1.03f:.63f,1.4f);
        if(sprung && float(pos[2])<float(base(*z,f)+surface(*z,f,x,y)+3))
            hurt(w,c,-1,.075f+.009f*f,theme==1?380:0,out,changed);
    }
    // Living sentinels own their cast timer, aim and sound across all viewers.
    if (w.m_livingGeography || (z->m_depthCleared&(1<<f)) || x<20 || std::abs(y)>23) return;
    period=6500u-unsigned(f)*180u;
    bool forewarn=crossed(t,elapsed,period,0),strike=crossed(t,elapsed,period,1250);
    if(!forewarn && !strike) return;
    // The sentinel's position is authoritative even when it moves away from its dais.
    const int wx=ax(*z,f,40),wy=cy;
    auto *owner=w.zone(wx/256,wy/256);
    if(!owner) return;
    for(auto *s:owner->m_spawns) {
        if(s->questZone[2]!=actorTag(*z,f,Sentinel) || s->questZone[0]!=cx || s->questZone[1]!=cy) continue;
        auto *boss=w.creatureByID(s->creatureId);
        if(!boss || boss->m_entityData.hp<=0) return;
        const auto &origin=boss->m_entityData.position;
        auto d=plasma::Vector<3,float>(pos-origin);
        if(d.squaredLength()>145.f || std::abs(d[2])>5) return;
        if(forewarn) {
            // Trace the footprint on the floor before the area becomes dangerous.
            for(int by=-10;by<=10;by+=3) for(int bx=-10;bx<=10;bx+=3) {
                if(bx*bx+by*by>134 || !strikeShape(theme,float(bx),float(by))) continue;
                ServerUpdates::ParticlePacket glint;
                glint.position=origin+Point(bx,by,0); glint.acceleration={0,0,.3f};
                glint.color={g.glow[0]/255.f,g.glow[1]/255.f,g.glow[2]/255.f,.68f};
                glint.count=1; glint.size=.27f; glint.type=ParticleGlow; glint.spread=.25f;
                out.particles.push_back(glint);
            }
            burst(out,origin,g.glow,4,sounds[theme],.53f,.8f);
        }
        if(strike && strikeShape(theme,d[0],d[1])) {
            burst(out,pos,g.glow,11,sounds[theme],.88f,.76f);
            hurt(w,c,boss->m_id,.12f+.01f*f,theme==3?260:0,out,changed);
        }
        return;
    }
}
void furnishShoreCamp(Zone &z) {
    if(!z.m_cavernRelief)return;
    const int first=int(z.m_objects.size());
    for(int f=0;f<z.m_depthPlan.count;++f)if(z.m_depthPlan.themes[f]==2 && !stairfootBuried(z,f)) {
        auto place=[&](int x,int y,int type) {
            furnish(z,f,x,y,type,1.4f,surface(z,f,x,y));
        };
        place(stairfoot::hearthX,stairfoot::hearthY,StaticObjectCampfire);
        place(3,stairfoot::firstRollY,StaticObjectSleepingMat);
        place(3,stairfoot::secondRollY,StaticObjectSleepingMat);
    }
    z.m_lakeshoreFurniture=int(z.m_objects.size())-first;
}
CrossingLamp crossingLamp(const Zone &z,int floor,int side) {
    const int theme=z.m_depthPlan.themes[floor];
    const int firstCountry=theme==2?4:6;
    if(z.m_cavernLandscape && (side>=firstCountry || (theme!=2 && (side==2 || side==3)))) {
        // The old side chambers and country markers are gone; the brightest
        // landmarks of the open floor (the keeper's braziers first) carry the lights.
        const auto rock=relief(z,floor);
        const auto &land=caverns::landscape::grid(rock,false);
        const int k=side>=firstCountry?(theme==2?side-firstCountry:2+side-firstCountry):side-2;
        const auto *design=land.look>=0?floor_design::of(land.look):nullptr;
        const auto &natural=galleries[theme].glow;
        const Color tint=design?Color(design->shine[0],design->shine[1],design->shine[2]):natural;
        if(k>=land.beacons)return {{Fixed(ax(z,floor,land.lairX))+.5f,Fixed(z.m_depthTownY+land.lairY)+.5f,
                                    Fixed(base(z,floor)+land.lairGround+8)},{0.f,0.f,0.f},0.f};
        const auto &b=land.beacon[k];
        return {{Fixed(ax(z,floor,b.x))+.5f,Fixed(z.m_depthTownY+b.y)+.5f,Fixed(base(z,floor)+b.z)+.6f},
                {tint[0]/255.f,tint[1]/255.f,tint[2]/255.f},k==0?20.f:15.f};
    }
    if(side>=firstCountry && side<firstCountry+3) {
        const auto rock=relief(z,floor);
        const auto site=underway::marker(caverns::countrySurvey(rock),side-firstCountry);
        const auto &tint=galleries[theme].glow;
        const int h=base(z,floor)+surface(z,floor,site.p.x,site.p.y)+site.height;
        return {{Fixed(ax(z,floor,site.p.x))+.5f,Fixed(z.m_depthTownY+site.p.y)+.5f,Fixed(h)+.65f},
                {tint[0]/255.f,tint[1]/255.f,tint[2]/255.f},theme==3?16.f:14.f};
    }
    if(theme!=2 && side>=4) {
        const auto rock=relief(z,floor);
        const auto site=basin_craft::site(rock.seed,side-4);
        const auto &glow=galleries[theme].glow;
        const int h=base(z,floor)+surface(z,floor,site.x,site.y)+basin_craft::wickHeight[theme];
        return {{Fixed(ax(z,floor,site.x))+.5f,Fixed(z.m_depthTownY+site.y)+.5f,Fixed(h)+1.125f},
                {glow[0]/255.f,glow[1]/255.f,glow[2]/255.f},theme==0?18.f:14.f};
    }
    if(theme==2 && side>=2) {
        const int x=side==2?0:-46,y=side==2?37:29;
        return {{Fixed(ax(z,floor,x))+.5f,Fixed(z.m_depthTownY+y)+.5f,Fixed(base(z,floor)+surface(z,floor,x,y)+5)},
                {.96f,.57f,.24f},side==2?21.f:12.f};
    }
    const auto &tint=galleries[theme].glow;
    if(side>=2) {
        const auto geology=relief(z,floor);
        const auto wick=caverns::chamberLamp(theme,side-2);
        const int x=caverns::fromWingX(geology,wick.u),y=wick.v+geology.offset/4;
        const int h=base(z,floor)+surface(z,floor,x,y)+wick.h;
        constexpr float radius[ThemeCount]={22.f,21.f,0.f,20.f,20.f,17.f};
        // A little forward of the lit voxel so the facet, underside and
        // people passing below share its light, without tinting the whole cavern.
        return {{Fixed(ax(z,floor,x))+.5f,Fixed(z.m_depthTownY+y)-.40f,Fixed(h)+.55f},
                {tint[0]/252.f,tint[1]/252.f,tint[2]/252.f},radius[theme]};
    }
    const auto spot=mine_light::sockets[theme][side];
    const int h=base(z,floor)+surface(z,floor,spot.x,spot.y)+mine_light::wick[theme];
    return {{Fixed(ax(z,floor,spot.x))+.5f,Fixed(z.m_depthTownY+spot.y)+.5f,Fixed(h)+.65f},
            {tint[0]/280.f,tint[1]/280.f,tint[2]/280.f},float(mine_light::radii[theme])};
}
// The lit landmarks of a divided cup (crystal tips, wheel hubs, seed bands,
// lantern gills, reading lamps) nearest the viewer, nearest first. Their
// voxel light is baked; the client adds a small animated pool on top.
#include "CavernSources.inl"

// A negative floor selects the separate scar basin grid. Its origin and bed
// are relative to the zone, whereas linked Deepway floors alternate east/west.
int districtLights(const Zone &z,int floor,const Point &viewer,CrossingLamp *out,int capacity) {
    const bool basin=floor==-1 && z.m_scarBasin>0 && z.m_scarLandscape;
    if(capacity<=0 || (!basin && (!z.m_cavernRelief || z.m_depthTownX<0 ||
       floor<0 || floor>=z.m_depthPlan.count)))return 0;
    const int theme=basin?z.m_scarBiome:z.m_depthPlan.themes[floor];
    const int cx=basin?z.m_position[0]*256+128:z.m_depthTownX;
    const int cy=basin?z.m_position[1]*256+128:z.m_depthTownY;
    const int dir=basin?1:sign(floor);
    const int vx=(int(viewer[0])-cx)*dir,vy=int(viewer[1])-cy;
    if(basin || z.m_cavernLandscape) {
        namespace P=cavern_pools;
        const auto plan=basin?caverns::scar(z.m_scarKey,z.m_scarBasin,true).rock:relief(z,floor);
        const int bed=basin?z.m_scarBed:base(z,floor);
        struct Map {
            std::weak_ptr<const caverns::landscape::Grid> grid;
            std::vector<P::Pool> pools;
        };
        static thread_local Map map;
        auto land=map.grid.lock();
        if(!land || !caverns::landscape::sameGrid(*land,plan,basin)) {
            // Use the immutable published survey. Never build terrain in a
            // lighting pass or pin an evicted floor just to keep its lights.
            land=caverns::landscape::cachedGrid(plan,basin);
            if(!land)return 0;
            std::vector<P::Source> anchors;
            gatherPools(*land,anchors);
            P::arrange(P::style(land->look,theme),anchors,map.pools);
            std::sort(map.pools.begin(),map.pools.end(),[](const P::Pool &a,const P::Pool &b) {
                return a.at.y<b.at.y || (a.at.y==b.at.y && a.at.x<b.at.x);
            });
            map.grid=land;
        }
        capacity=(std::min)(capacity,P::Limit);
        int count=0;
        float distance[P::Limit];
        const float x=float(viewer[0]-Fixed(cx))*dir,y=float(viewer[1]-Fixed(cy)),h=float(viewer[2]-Fixed(bed));
        auto it=std::lower_bound(map.pools.begin(),map.pools.end(),vy-85,
            [](const P::Pool &a,int row){return a.at.y<row;});
        for(;it!=map.pools.end() && it->at.y<=vy+85;++it) {
            const auto &a=it->at;
            const float dx=a.x+.5f*dir-x,dy=a.y+.5f-y,dz=a.z+.5f-h;
            const float d=dx*dx+dy*dy+dz*dz;
            if(d>=84.f*84.f || (count==capacity && d>=distance[capacity-1]))continue;
            int k=count<capacity?count++:capacity-1;
            while(k && distance[k-1]>d) {out[k]=out[k-1];distance[k]=distance[k-1];--k;}
            distance[k]=d;
            out[k]={{Fixed(cx+dir*a.x)+.5f,Fixed(cy+a.y)+.5f,Fixed(bed+a.z)+.5f},
                    {it->r,it->g,it->b},it->radius};
        }
        return count;
    }
    if(theme==2)return 0;
    if(std::abs(vx)>caverns::districts::maxX+40 || vy<caverns::districts::minY-40 || vy>caverns::districts::maxY+40)
        return 0;
    const auto rock=relief(z,floor);
    const auto &marks=caverns::districts::layout(rock).marks;
    const auto &glow=galleries[theme].glow;
    capacity=(std::min)(capacity,8);
    int count=0,distance[8]={};
    for(const auto &m:marks) {
        if(!m.light)continue;
        const int d=std::abs(m.lx-vx)+std::abs(m.ly-vy);
        if(d>36)continue;
        int slot;
        if(count<capacity)slot=count++;
        else if(d>=distance[capacity-1])continue;
        else slot=capacity-1;
        while(slot>0 && distance[slot-1]>d){out[slot]=out[slot-1];distance[slot]=distance[slot-1];--slot;}
        distance[slot]=d;
        out[slot]={{Fixed(ax(z,floor,m.lx))+.5f,Fixed(z.m_depthTownY+m.ly)+.5f,Fixed(base(z,floor)+m.lz)+.5f},
                   {glow[0]/255.f,glow[1]/255.f,glow[2]/255.f},13.f};
    }
    return count;
}
void illuminate(const Zone &z,Field &field,int px,int py) {
    int x=px-z.m_depthTownX,y=py-z.m_depthTownY;
    if(z.m_depthTrimmed)return;
    {
        const auto box=landBox(z);
        if(std::abs(x)>box.wide || y< -box.south || y>box.north)return;
    }
    // The vertex shader samples the red light byte in adjacent air. Bake coloured cave
    // materials against pools of light after native sunlight propagation on each mesh rebuild.
    if(z.m_cavernRelief) {
        // Only the air around an actual wick receives its reflected light.
        // Saved excavation and inter-floor roofs remain visible boundaries.
        auto spill=[&](int wx,int wy,int wz) {
            const int horizontal=std::abs(x-wx)+std::abs(y-wy);
            if(horizontal>=11 || !owns(z,z.m_depthTownX+wx,z.m_depthTownY+wy))return;
            const auto &source=z.m_fields[((z.m_depthTownY+wy)&255)*256+((z.m_depthTownX+wx)&255)];
            const int index=wz-source.m_baseZ;
            if(index<0 || index>=source.m_size || source.m_blocks[index].blockType()!=13)return;
            const int lo=std::max(0,wz-9-field.m_baseZ),hi=std::min(field.m_size,wz+9-field.m_baseZ);
            for(int i=lo;i<hi;++i) {
                auto &air=field.m_blocks[i];
                if(air.blockType()!=BlockAir || !air.isInterior())continue;
                const int light=223-10*horizontal-8*std::abs(i+field.m_baseZ-wz);
                if(light<=air.color[0])continue;
                const int h=i+field.m_baseZ;
                const int span=std::max({std::abs(x-wx),std::abs(y-wy),std::abs(h-wz)});
                bool clear=true;
                for(int step=1;step<span && clear;++step) {
                    const int px=z.m_depthTownX+x+int(std::lround(float((wx-x)*step)/span));
                    const int py=z.m_depthTownY+y+int(std::lround(float((wy-y)*step)/span));
                    const int ph=h+int(std::lround(float((wz-h)*step)/span));
                    const auto &column=z.m_fields[(py&255)*256+(px&255)];
                    const int at=ph-column.m_baseZ;
                    clear=at>=0 && at<column.m_size && !column.m_blocks[at].isSolid();
                }
                if(clear)air.color[0]=static_cast<unsigned char>(light);
            }
        };
        if(z.m_cavernLandscape && std::abs(x)<=caverns::grand_stair::Half && std::abs(y)<=12 &&
           caverns::grand_stair::lane(x,caverns::grand_stair::along(relief(z,0).countryNorth,y))) {
            // 2.2.9: the straight stair under the tower is lamplit (beyond it the land's light holds).
            const int bed=base(z,0);
            for(int h=std::max(bed+1,field.m_baseZ);h<std::min(z.m_depthGrade,field.m_baseZ+field.m_size);++h) {
                auto &air=field.m_blocks[h-field.m_baseZ];
                if(air.blockType()==BlockAir)air.color[0]=std::max<unsigned char>(air.color[0],168);
            }
        }
        if(z.m_cavernLandscape) {
            // Each open column samples its vault, neighboring walls and physical lamps.
            const int luminance[ThemeCount]={136,118,142,128,122,108};
            for(int f=0;f<z.m_depthPlan.count;++f) {
                const auto p=relief(z,f);
                const auto &rock=caverns::landscape::grid(p,false);
                const int sx=x*sign(f);
                const auto &cell=rock.at(sx,y);
                if(!(cell.flags&caverns::landscape::Open) || (cell.flags&caverns::landscape::Kept))continue;
                const auto glow=caverns::landscape::glowNear(rock,sx,y);
                const int bed=base(z,f);
                // 2.2.8 wonders carry their own light: the cathedral and the gorge blaze, the
                // lantern wood and the pools glow, the chasm falls into shadow.
                int marvel=0;
                if(rock.wonders>0) {
                    const int wk=caverns::landscape::wonderAt(rock,sx,y,6);
                    constexpr int bonus[caverns::landscape::WonderKinds]={26,44,16,40,14,34,30,22,-24};
                    if(wk>=0)marvel=bonus[rock.wonder[wk].kind];
                }
                // 2.2.12 layouts: a lava bed glows; the hollow under a deck (a bridge, a floating
                // island) holds the land's light a little dimmer, in the island's shadow.
                const int mat=cell.deco&caverns::landscape::DecoMaterial;
                if(mat==caverns::landscape::DecoLava)marvel+=34;
                const floor_design::Design *design=rock.look>=0?floor_design::of(rock.look):nullptr;
                int ambient=luminance[std::clamp<int>(cell.biome,0,ThemeCount-1)];

                namespace L=caverns::landscape;
                // Patch 761: how dark this look keeps the ground between its lights (UnderlandLight.h gloom); the
                // landing, the camps and the streets keep most of their light, so a traveler arrives in the light.
                // Patch 771: and the rest of the look's own contrast (UnderlandLight.h contrast): how hard its lights
                // shine, how much its open rooms brighten, how pale or dim its air is; a camp eases toward plain light.
                const auto tone=underland_light::contrast(design?rock.look:-1);
                float dark=design?tone.dark:0.f,gain=design?tone.glow:0.f;
                if(cell.more&(L::Town|L::Street|L::Camp|L::Haven)){dark*=.35f;gain*=.35f;}
                if(design) {
                    const auto *profile=L::underland(rock.look);
                    const auto sample=[&](int u,int v) {
                        const auto &n=rock.at(u,v);
                        return (n.flags&L::Open) && n.ground<cell.ground+6 && n.roof>cell.ground+8;
                    };
                    // Patch 701 (the player: "In crevices and corners it should be much darker and shaded, while more open
                    // areas are brighter"): the open air is sampled in six rings from one block out to eleven (two
                    // before, at four and ten), the near ones weighing most, so the light falls off in small steps
                    // toward rock: the foot of a wall is shaded, a corner or a three-wide crack is deep in shadow, and
                    // the middle of a chamber is the brightest ground (sixty steps between them; forty before).
                    int faces=0;
                    for(int dir=0;dir<8;++dir) {
                        const int dx[]={1,1,0,-1,-1,-1,0,1},dy[]={0,1,1,1,0,-1,-1,-1};
                        int score=0;
                        for(int d=1;d<=10;++d) {
                            if(!sample(sx+dx[dir]*d,y+dy[dir]*d))break;
                            score+=d<=3?3:1;
                        }
                        faces+=score;
                    }
                    faces=(faces+1)/2;
                    const auto i=std::size_t((y-rock.y0)*rock.w+(sx-rock.x0));
                    const int marks=rock.art.empty()?0:rock.art[i];
                    const bool path=(!rock.lanes.empty() && rock.lanes[i]) || (cell.more&(L::Trail|L::Street));
                    const bool water=cell.water!=-128 || (cell.flags&L::Shore) || mat==L::DecoIceSheet;
                    const int shine=water?(profile && profile->water==L::FrozenWater?12:6):0;
                    const int way=path?8:(marks&L::ArtRoute)?5:0;
                    ambient=underland_light::exposure(*design,int(cell.roof)-cell.ground,faces,way,shine,(cell.more&L::Town)?16:0,dark,tone.room,tone.lift);
                    marvel/=2;
                    // Do not bake light from a noise mask. It used to light empty
                    // ground, road edges and fixtures where growth never spawned.
                }
                const int from=cell.under!=-128?bed+cell.under+1:bed+cell.ground+1;
                for(int h=std::max(from,field.m_baseZ);h<std::min(bed+cell.roof,field.m_baseZ+field.m_size);++h) {
                    auto &air=field.m_blocks[h-field.m_baseZ];
                    if(air.blockType()!=BlockAir || !air.isInterior())continue;
                    const int above=h-bed-cell.ground;
                    // Patch 761: a lit landmark's pool is strongest at the thing itself and falls away fast
                    // (underland_light::pool), so it reads as a source; it fades as fast above and below it.
                    const int lamp=design?underland_light::pool(glow.distance+.5f*float(std::abs(h-bed-glow.z))):
                        glow.value-4*std::abs(h-bed-glow.z);
                    const int pool=lamp;
                    const int light=design?underland_light::air(ambient,above,bed+cell.roof-h,pool,marvel,above<=0,dark,gain,tone.lift):
                        std::min(232,ambient+((cell.more&L::Town)?18:0)+marvel-(above<=0?26:0)+std::max(0,pool));
                    air.color[0]=static_cast<unsigned char>(design?light:std::max<int>(air.color[0],light));
                }
            }
        }
        if((y<=-20 || y>=94) && !z.m_cavernLandscape)for(int f=0;f<z.m_depthPlan.count;++f){
            const auto p=relief(z,f);
            const auto &land=caverns::countryOf(p);
            if(land.depthY(y)<29)continue;
            const int sx=x*sign(f);
            const auto cut=mine_country::column(land,sx,y);
            if(cut.region==mine_country::None)continue;
            for(int node=2;node<=10;++node){
                const auto wick=mine_country::wick(land,node);
                if(std::abs(wick.x-sx)+std::abs(wick.y-y)>=11)continue;
                spill(sign(f)*wick.x,wick.y,base(z,f)+surface(z,f,wick.x,wick.y)+4);
            }
            const int bed=base(z,f);
            for(int h=std::max(bed+cut.ground+1,field.m_baseZ);
                h<std::min(bed+cut.roof,field.m_baseZ+field.m_size);++h){
                auto &air=field.m_blocks[h-field.m_baseZ];
                if(air.blockType()==BlockAir && air.isInterior())
                    air.color[0]=std::max<unsigned char>(air.color[0],112);
            }
        }
        if(y>=69 && y<=underway::north && !z.m_cavernLandscape)for(int f=0;f<z.m_depthPlan.count;++f) {
            const auto rock=relief(z,f);
            const auto &s=caverns::countrySurvey(rock);
            for(int m=0;m<3;++m) {
                const auto source=underway::marker(s,m);
                if(std::abs(x-sign(f)*source.p.x)+std::abs(y-source.p.y)>=11)continue;
                spill(sign(f)*source.p.x,source.p.y,base(z,f)+surface(z,f,source.p.x,source.p.y)+source.height);
            }
        }
        if(std::abs(x)<30 && std::abs(y)<24) {
            if(!z.m_cavernLandscape)for(const auto &wick:turnWicks)spill(wick.x,wick.y,z.m_depthGrade+wick.z);
            for(const auto &wick:watchWicks)spill(wick.x,wick.y,z.m_depthGrade+wick.z);
        }
        if(std::abs(x)>=46 && std::abs(x)<=71 && std::abs(y)<=46)
            for(int f=0;f+1<z.m_depthPlan.count;++f)
                if(x*sign(f)>=46)for(const auto &wick:sleeveWicks)
                    spill(sign(f)*wick.x,wick.y,base(z,f)+sleeveLightHeight(wick.y,pitchOf(z)));
        // Crystal tips, hub lamps, seed bands, lantern gills and reading lamps
        // in the divided cup each light their own district.
        if(std::abs(x)<=caverns::districts::maxX+10 && y>=caverns::districts::minY-10 &&
           y<=caverns::districts::maxY+10 && !z.m_cavernLandscape)
            for(int f=0;f<z.m_depthPlan.count;++f) {
                if(z.m_depthPlan.themes[f]==2)continue;
                for(const auto &m:caverns::districts::layout(relief(z,f)).marks)
                    if(m.light && std::abs(x-sign(f)*m.lx)+std::abs(y-m.ly)<11)
                        spill(sign(f)*m.lx,m.ly,base(z,f)+m.lz);
            }
    }
    if(std::abs(x)>caverns::halfWidth || y< -caverns::halfLength || y>underway::north)return;
    const int luminance[ThemeCount]={101,79,110,90,85,64};
    for(int f=0;f<z.m_depthPlan.count;++f) {
        const int theme=z.m_depthPlan.themes[f];
        int sx=x*sign(f);
        if(y>caverns::halfLength) {
            const auto rock=relief(z,f);
            if(!caverns::townColumn(rock,sx,y).open)continue;
        }
        int glow=0;
        if(theme==0) glow=std::max(0,103-4*(std::abs(sx)+std::abs(y+22)));
        if(theme==1) glow=std::max(0,85-8*std::abs((sx+64)%15-7));
        if(theme==2) {
            if(z.m_cavernRelief) {
                const auto geology=relief(z,f);
                const auto c=caverns::townColumn(geology,sx,y);
                glow=c.open && c.ground<c.water?111:38;
                if(stairfoot::shape(geology.seed,sx,y).open) {
                    const int campDistance=std::abs(sx-1)+std::abs(y-37);
                    glow=std::max(glow,146-4*campDistance);
                    const int shelf=stairfoot::islandMetric(geology.seed,sx,y);
                    glow=std::max(glow,119-3*shelf);
                }
            } else glow=lake(sx,y)?111:38;
        }
        if(theme==3) glow=std::max(0,95-6*std::abs((sx+64)%17-8)-4*std::abs(y+20));
        if(theme==4) glow=std::max(0,124-3*std::abs(sx-18)-6*std::abs(y));
        if(theme==5) glow=std::max(0,100-6*std::abs((sx+64)%18-9)-5*std::abs(y));
        glow=std::max(glow,115-4*(std::abs(sx+40)+std::abs(y-12)));
        if(z.m_cavernRelief)glow=std::max(glow,137-12*caverns::watchlampDistance(sx,y));
        // The archive's stone lamp stands behind the desk at floor height +4.
        // Illuminate its work surface and the reader's side of the sample.
        const bool byDesk=z.m_cavernRelief && std::abs(sx-12)+std::abs(y-45)<=8;
        const int bed=base(z,f);
        int lampXY[2]={64,64},lampFloor[2]={0,0};
        if(z.m_cavernRelief) for(int side=0;side<2;++side) {
            const auto socket=mine_light::sockets[theme][side];
            lampXY[side]=std::abs(sx-socket.x)+std::abs(y-socket.y);
            if(lampXY[side]<=16)lampFloor[side]=surface(z,f,socket.x,socket.y);
        }
        int workedDistance=50,workedWick=0;
        if(z.m_cavernRelief && theme!=2) {
            const auto geology=relief(z,f);
            const auto site=basin_craft::site(geology.seed,y>12?0:1);
            workedDistance=std::abs(sx-site.x)+std::abs(y-site.y);
            if(workedDistance<18)
                workedWick=bed+surface(z,f,site.x,site.y)+basin_craft::wickHeight[theme];
        }
        int chamberDistance[2]={32,32},chamberWick[2]={0,0};
        if(z.m_cavernRelief && theme!=2 && y>=40 && !z.m_cavernLandscape) {
            const auto geology=relief(z,f);
            for(int side=0;side<2;++side) {
                const auto source=caverns::chamberLamp(theme,side);
                const int lx=caverns::fromWingX(geology,source.u),ly=source.v+geology.offset/4;
                chamberDistance[side]=std::abs(sx-lx)+std::abs(y-ly);
                if(chamberDistance[side]<19)chamberWick[side]=bed+surface(z,f,lx,ly)+source.h;
            }
        }
        int start=std::max(0,base(z,f)-(z.m_cavernRelief?8:4)-field.m_baseZ);
        int end=std::min(field.m_size,base(z,f)+(z.m_cavernRelief?27:15)-field.m_baseZ);
        for(int i=start;i<end;++i) {
            auto &b=field.m_blocks[i];
            if(!b.isSolid() && b.isInterior()) {
                int light=luminance[theme]+glow;
                for(int side=0;side<2;++side)if(lampXY[side]<=16) {
                    const int h=field.m_baseZ+i-bed-lampFloor[side];
                    light=std::max(light,mine_light::lampByte(theme,lampXY[side],0,h));
                }
                for(int side=0;side<2;++side)if(chamberDistance[side]<19)
                    light=std::max(light,217-7*chamberDistance[side]-5*std::abs(field.m_baseZ+i-chamberWick[side]));
                if(workedDistance<18)
                    light=std::max(light,221-6*workedDistance-6*std::abs(field.m_baseZ+i-workedWick));
                if(byDesk) light=std::max(light,archiveLamplight(sx,y,field.m_baseZ+i-bed));
                b.color[0]=static_cast<unsigned char>(std::max(int(b.color[0]),light));
            }
        }
    }
}
bool inScarChamber(const Zone *z,const Point &position)
{
    if (!z || !z->m_scarBasin) return false;
    const int x=int(position[0])-z->m_position[0]*256-128;
    const int y=int(position[1])-z->m_position[1]*256-128;
    const int height=int(position[2])-z->m_scarBed;
    if (std::abs(x)>105 || std::abs(y)>89 || height < -12 || height > 55) return false;
    if (z->m_scarBasin<0) {
        const auto column=ash::column(ash::plan(z->m_scarKey,-z->m_scarBasin),x,y);
        return column.open && height>=column.floor-2 && height<=column.roof+2;
    }
    const auto column=caverns::scarColumn(caverns::scar(z->m_scarKey,z->m_scarBasin,z->m_scarLandscape),x,y);
    return column.open && height>=column.ground-2 && height<=column.roof+2;
}

bool canChartSurface(World &w,const Point &position)
{
    const Zone *z=w.zone(int(position[0])/256,int(position[1])/256);
    return z && !inScarChamber(z,position);
}

bool describe(World &w,const Point &position,std::wstring &place,std::wstring &detail)
{
    auto *z=w.zone(int(position[0])/256,int(position[1])/256);
    if (!z) return false;
    if (inScarChamber(z,position)) {
        const int slot=z->m_scarBasin;
        if (slot<0) {
            int sector=-slot-1;
            place=ash::wingName(sector/ash::Sectors);
            detail=L"Ash Archive  /  "+std::to_wstring(sector%ash::Sectors+1);
        } else {
            static const wchar_t *works[]={L"The Winding House",L"The Silt Wharves",L"Broken Aqueduct",
                L"Cold Furnace Row",L"The Fallen Ribs",L"The Broken Lens",L"Pilgrims' Steps",
                L"Thunder Pylons",L"The Canal Lock",L"The Hanging Vault"};
            place=works[((slot-1)/10)%10];
            const std::int64_t landing=z->m_scarInstance?z->m_scarInstance:slot;
            detail=L"World's Scar  /  "+std::to_wstring(landing);
            // 2.2.39: below the Hush the descent is the Abyss, named by its layer (Abyss.h).
            if(wollay::abyss::world(w) && landing>=wollay::abyss::Start)
                detail=std::wstring(L"The Abyss  /  ")+wollay::abyss::layers[wollay::abyss::layerOf(landing)].name+
                    L"  /  "+std::to_wstring(landing);
        }
        return true;
    }
    const int floor=elevationFloor(*z,position);
    if (floor<0) return false;
    const int theme=z->m_depthPlan.themes[floor];
    const int court=z->m_cavernRelief?deep_work::which(floor,theme):-1;
    const char *name=court>=0?deep_work::courts[court].gallery:galleries[theme].name;
    if(const auto *look=themeAt(*z,floor))name=look->name;   // 2.2.11: the floor's theme
    place.assign(name,name+std::strlen(name));
    detail=L"The Deepway  /  "+std::to_wstring(floor+1);
    if(z->m_cavernRelief){
        const auto p=relief(*z,floor);
        const auto &land=caverns::countryOf(p);
        const int u=(int(position[0])-z->m_depthTownX)*sign(floor),v=int(position[1])-z->m_depthTownY;
        auto part=mine_country::column(land,u,v);
        int habitat=theme;
        if(p.landscape) {
            // The near cavern, the middle reach, the far cavern and the keeper's hollow.
            const auto &rock=caverns::landscape::grid(p,false);
            const auto &cell=rock.at(u,v);
            if(cell.flags&caverns::landscape::Open)habitat=std::clamp<int>(cell.biome,0,ThemeCount-1);
            // 2.2.6: the first floor's settlement and the camps have their own names.
            // 2.2.9: the straight stair and the Landing at its foot (no town is there any more).
            if(cell.more&caverns::landscape::Town) {
                detail+=(cell.more&caverns::landscape::Street)?L"  /  The Great Stair":L"  /  The Landing";
                return true;
            }
            if(cell.more&caverns::landscape::Camp){detail+=L"  /  Expedition Camp";return true;}
            // 2.2.8: the wonders have names of their own.
            if(rock.wonders>0) {
                const int wk=caverns::landscape::wonderAt(rock,u,v,4);
                if(wk>=0) {
                    static const wchar_t *const names[caverns::landscape::WonderKinds][2]={
                        {L"The Lantern Wood",L"Glowcap Forest"},{L"Cathedral of Facets",L"The Prism Nave"},
                        {L"Weeping Falls",L"The White Curtain"},{L"Ember Gorge",L"The Molten Cut"},
                        {L"The Sleeping Colossus",L"The Buried Giant"},{L"Rimefrost Hollow",L"The Frozen Vault"},
                        {L"The Glimmer Pools",L"Starwater Basin"},{L"The Hanging Gardens",L"Rootvault Grove"},
                        {L"The Rope Chasm",L"Widow's Drop"}};
                    const auto &wd=rock.wonder[wk];
                    detail+=std::wstring(L"  /  ")+names[wd.kind][caverns::hash(rock.seed,wd.x,wd.y)&1u];
                    return true;
                }
            }
            // 2.2.224: a point of interest is named on arrival (CavernPoi.inl).
            if(!rock.pois.empty()) {
                const int site=caverns::landscape::poi::siteAt(rock,u,v);
                if(site>=0)if(const auto *d=caverns::landscape::poi::def(rock.look,rock.pois[std::size_t(site)].def)) {
                    detail+=std::wstring(L"  /  ")+d->name;
                    return true;
                }
            }
            // 2.2.8: the ferry's piers and the camp at its far landing (FerryRoute.inl).
            if((cell.more&caverns::landscape::Landing) ||
               ((cell.more&caverns::landscape::Ferry) && !(cell.flags&caverns::landscape::Wet))){detail+=L"  /  Ferry Landing";return true;}
            const bool country=caverns::landscape::frontier(p.countryNorth,v)>0;
            part.region=(cell.flags&caverns::landscape::Kept) || !(cell.flags&caverns::landscape::Open) || !country?mine_country::None:
                static_cast<mine_country::Region>(int(mine_country::Watercourse)+caverns::landscape::region(rock,u,v));
        }
        static const wchar_t *districts[ThemeCount][4]={
            {L"Calcite Wash",L"The Split Face",L"Violet Seam",L"Resonance Hollow"},
            {L"Washery Tailings",L"Overhead Haulage",L"Pinion Crosscut",L"The Underwheel"},
            {L"Bluewater Narrows",L"High Tide Strand",L"The Siphon",L"The Abandoned Lock"},
            {L"Capwater Brook",L"The Root Canopy",L"The Split Taproot",L"The Woven Den"},
            {L"Clinker Run",L"Flue Terraces",L"The Cold Flue",L"The Last Brazier"},
            {L"The Ink Wash",L"The Dry Stacks",L"Binders' Crossing",L"The Buried Reading Room"}};
        // 2.2.11: a themed floor's reaches have plain names (a habitat's would not fit every theme).
        static const wchar_t *reaches[4]={L"The Near Reach",L"The Middle Deep",L"The Far Reach",L"The Keeper's Ground"};
        if(part.region>=mine_country::Watercourse && part.region<=mine_country::Den)
            detail+=std::wstring(L"  /  ")+(themeAt(*z,floor)?reaches:districts[habitat])[int(part.region)-int(mine_country::Watercourse)];
    }
    return true;
}

float light(World &w,const Point &position,plasma::Vector<4,float> &front,plasma::Vector<4,float> &back,
            plasma::Vector<4,float> &fog) {
    int x,y,f;
    auto *scar=w.zone(int(position[0])/256,int(position[1])/256);
    if(inScarChamber(scar,position)) {
        if(scar->m_scarBasin<0) {
            // Plaster and pale stone return some of the lamp's color into
            // shadow. Cistern glass, furnace copper and archive paper differ
            // even in a gallery far from the nearest lantern.
            constexpr float bounce[][3]={{.80f,.69f,.50f},{.51f,.76f,.82f},{.86f,.64f,.52f},
                {.77f,.71f,.58f},{.61f,.76f,.51f},{.82f,.70f,.58f},{.58f,.66f,.84f},
                {.85f,.68f,.48f},{.74f,.64f,.80f}};
            const auto &color=bounce[(-scar->m_scarBasin-1)/ash::Sectors];
            for(int i=0;i<3;++i) {
                front[i]=.37f+.64f*color[i];back[i]=.19f+.39f*color[i];fog[i]=.04f+.15f*color[i];
            }
            return .73f;
        }
        const auto &g=galleries[scar->m_scarBiome];
        for(int i=0;i<3;++i) {
            front[i]=.4f+.47f*g.glow[i]/255.f; back[i]=.20f+.28f*g.vein[i]/255.f;
            fog[i]=.025f+.15f*g.wall[i]/255.f;
        }
        // Saline air closes the distance over water. Dust hangs between the
        // furnace rails. In the dry cemetery the vault can be seen farther back.
        constexpr float visibility[]={.73f,.69f,.56f,.66f,.61f,.77f};
        float reach=visibility[scar->m_scarBiome];
        // 2.2.39 the Abyss (Abyss.h): each layer turns and greys the light as it turns the stone, the lamp
        // light dims with the layer and with the traveler's weight, and from the Hollow Choir down the air
        // slowly breathes, thicker and thinner over eleven seconds.
        const std::int64_t landing=scar->m_scarInstance?scar->m_scarInstance:scar->m_scarBasin;
        if(wollay::abyss::world(w) && landing>=wollay::abyss::Start) {
            const int layer=wollay::abyss::layerOf(landing),stage=wollay::abyss::viewStage();
            const float dim=wollay::abyss::layers[layer].dim*wollay::abyss::stageDim(stage);
            wollay::abyss::tintLight(front,layer,landing,dim);
            wollay::abyss::tintLight(back,layer,landing,.5f+.5f*dim);
            wollay::abyss::tintLight(fog,layer,landing,1.f);
            if(layer>=3) {
                const float breath=std::sin(float(unsigned(w.getClock())%11000u)/11000.f*6.2831853f);
                const float swell=1.f+.10f*float(layer-2)/6.f*breath;
                for(int i=0;i<3;++i) fog[i]*=swell;
            }
            reach*=(1.f-.035f*float(layer))*wollay::abyss::stageReach(stage);
        }
        return reach;
    }
    if(!locate(w,position,x,y,f)) return 1.f;
    auto *zone=w.zone(int(position[0])/256,int(position[1])/256);
    // 2.2.11: a themed floor's light and fog come from its theme's glow, vein and rock, and its
    // tone (the frozen abyss's pale blue air, the magma heart's red).
    const auto *look=themeAt(*zone,f);
    const auto &g=look?themedGallery(lookOf(*zone,f)):galleries[zone->m_depthPlan.themes[f]];
    for(int i=0;i<3;++i) {
        front[i]=.41f+.43f*g.glow[i]/255.f;
        back[i]=.18f+.29f*g.vein[i]/255.f;
        fog[i]=.035f+.18f*g.wall[i]/255.f;
        if(look && look->toneAmount>0) {
            const float t=float(look->tone[i])/255.f,a=.04f*float(std::min(9,look->toneAmount));
            fog[i]=fog[i]*(1.f-a)+(.05f+.20f*t)*a;
        }
    }
    // 2.2.17 (the player: "clashing colors ... lighting levels"): a designed floor's light is a calm one, its
    // light colour only tinting a mostly neutral front light, its accent the shade, its rock the fog, at its
    // design's level; no set-piece tints the air on it (below).
    const floor_design::Design *design=look?floor_design::of(lookOf(*zone,f)):nullptr;
    const auto *mood=design?underland_light::mood(lookOf(*zone,f)):nullptr;
    if(mood) {
        // The vertex shader multiplies these by the corner's baked air byte and
        // the actual block pigment. The pixel shader blends distant faces toward mist.
        for(int i=0;i<3;++i) {
            front[i]=1.12f*mood->key[i]/255.f;
            back[i]=mood->bounce[i]/255.f;
            fog[i]=mood->mist[i]/255.f;
        }
    } else if(design) {
        constexpr float level[4]={.88f,.94f,1.f,1.06f};
        const float lv=level[std::min<int>(3,design->light)];
        for(int i=0;i<3;++i) {
            // The key picks up the local lamp pigment; shadow and haze take
            // the subdued rock colour so foreground silhouettes retain an edge.
            front[i]=(.48f+.39f*float(design->shine[i])/255.f)*lv;
            back[i]=(.17f+.22f*float(design->second[i])/255.f)*lv;
            fog[i]=.035f+.20f*float(design->main[i])/255.f+.055f*float(design->accent[i])/255.f;
        }
    }
    // A theme that recurs under another town, or on another floor, leans a
    // little toward its own hue (luminance kept). Deeper floors gather a
    // faint haze of their own lamp colour.
    const unsigned key=caverns::hash(unsigned(zone->m_depthTownX),zone->m_depthTownY,zone->m_depthPlan.salt+f*7919);
    float tilt[3];
    for(int i=0;i<3;++i)tilt[i]=1.f+.05f*float(int((key>>(i*5))%9u)-4)/4.f;
    const float level=.30f*tilt[0]+.55f*tilt[1]+.15f*tilt[2];
    const float deep=(std::min)(1.f,f/5.f);
    for(int i=0;i<3;++i) {
        back[i]*=tilt[i]/level;
        fog[i]=fog[i]*tilt[i]/level+.02f*deep*g.glow[i]/255.f;
    }
    if(zone->m_cavernLandscape && !design) {
        // 2.2.8 wonders tint the air round them, fading in over their last dozen blocks:
        // teal spore light, prism violet, cool spray, ember orange, old gold, ice blue,
        // pool green, garden green, the chasm's dark.
        const auto &rock=caverns::landscape::grid(relief(*zone,f),false);
        const int u=(int(position[0])-zone->m_depthTownX)*sign(f),v=int(position[1])-zone->m_depthTownY;
        const int k=rock.wonders>0?caverns::landscape::wonderAt(rock,u,v,6):-1;
        if(k>=0) {
            static const float tint[caverns::landscape::WonderKinds][3]={
                {.35f,.95f,.85f},{.80f,.62f,1.f},{.75f,.90f,1.f},{1.f,.48f,.18f},{1.f,.82f,.48f},
                {.62f,.85f,1.f},{.40f,1.f,.78f},{.62f,1.f,.45f},{.30f,.30f,.40f}};
            const auto &wd=rock.wonder[k];
            const float d=std::sqrt(float(caverns::districts::square(u-wd.x,v-wd.y)));
            const float weight=.55f*std::clamp((float(wd.r)+6.f-d)/12.f,0.f,1.f);
            for(int i=0;i<3;++i) {
                const float c=tint[wd.kind][i];
                front[i]+=(front[i]*(.6f+.6f*c)-front[i])*weight;
                fog[i]+=((.03f+.16f*c)-fog[i])*weight;
            }
        }
    }
    return zone->m_cavernRelief?.52f+.3f*g.haze:g.haze;
}
// 2.2.11: the colour a themed floor's beast or keeper is drawn in (DeepFloors.h), on any peer.
// 2.2.17: which theme foe or keeper (DeepFloors.h) the actor is, on any peer; null when none or
// the town's plan is not known here yet. Shared by the tint and the variant bodies (VariantBodies.h).
int &foeLookSeen() {thread_local int look=-1;return look;}
const deep_floors::Foe *foeOf(World &w,const plasma::Vector<3,int> &home,int race) {
    if(!w.m_livingGeography || w.m_marketTerritories<7 || !combatActor(home[2]))return nullptr;
    const int f=floorOf(home[2]);
    struct Seen {int x=-1,y=-1,f=-1,look=-1,count=0,world=0;unsigned key=0;};
    thread_local Seen seen;
    // 2.2.20: and by world (every living world's starter town stands on the same column).
    if(seen.x!=home[0] || seen.y!=home[1] || seen.f!=f || seen.world!=w.getSeed()) {
        const Plan plan=townPlanAt(w,home[0],home[1]);
        if(plan.count<=0)return nullptr;   // not known here yet: ask again next frame
        seen.x=home[0];seen.y=home[1];seen.f=f;seen.count=plan.count;seen.world=w.getSeed();
        seen.key=deep_floors::townKey(home[0],home[1],dealSalt(plan));
        seen.look=f<plan.count?deep_floors::themeOf(seen.key,f,plan.count):-1;
    }
    foeLookSeen()=seen.look;
    return themedFoe(seen.look,seen.key,f,home,race);
}
// 2.2.226 (the player: "enemies are still mostly the same colour"): a themed floor's beast wears its own kind's accent,
// well away from the floor's walls (FoeContrast.h), not the floor's colour it used to share with the rock.
// Patch 701: the kind's own tint stays under the accent. A themed beast's variant body is sculpted with its
// colours divided by that tint (VariantBodies.h), so drawing it without the tint drew every such body in the wrong
// colours. The floor's keeper keeps its sculpted colours (the tint alone, as before): it is one of a kind already.
bool foeTint(World &w,const plasma::Vector<3,int> &home,int race,float &r,float &g,float &b,int *hue) {
    const auto *foe=foeOf(w,home,race);
    if(!foe)return false;
    const bool own=!(foe->tint[0]==255 && foe->tint[1]==255 && foe->tint[2]==255);
    r=foe->tint[0]/255.f;g=foe->tint[1]/255.f;b=foe->tint[2]/255.f;
    const int look=foeLookSeen();
    int slot=-1;
    if(look>=0 && look<deep_floors::Count)for(int i=0;i<3;++i)if(foe==&deep_floors::themes[look].foes[i])slot=i;
    float ar,ag,ab;
    if(slot<0 || !foe_contrast::accent(look,slot,unsigned(home[2])*2246822519u,ar,ag,ab,hue))return own;
    r*=ar;g*=ag;b*=ab;
    return true;
}
#include "Waystones.inl"          // patch 712: the linked floors' waystones and hall chests
#include "ExpeditionFixtures.inl"
#include "DungeonPoi.inl"   // 2.2.224: the points of interest's fixtures, puzzles and keys
#include "CavernWorksites.inl"
#include "AmberGardens.inl"
#include "CaveFoliage.inl"     // 2.2.226: each dungeon look's own ground growth
#include "DepthResidency.inl"
#include "DepthRun.inl"
}} // namespace cube::town_depths
