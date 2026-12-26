#pragma once
#include "cube/Fixed.h"
#include "cube/TownDepthPlan.h"
#include "cube/Region.h"
#include <set>
#include <list>
#include <vector>
#include <string>

namespace cube {
class Creature;
class World;
class Zone;
class Field;
struct Spawn;
struct ServerUpdates;
namespace wollay {struct Survey;struct ChartBough;}
namespace deep_floors { struct Foe; }
namespace town_depths {
using Point = plasma::Vector<3, Fixed>;
struct JourneyWay {Point target,trail;int step=0,count=0;bool cleared=false,last=false;};
bool journeyWay(World &,const Point &viewer,JourneyWay &);
// Patch 712: a linked floor's frame (which way its land runs from its origin, and that origin's town-relative row).
struct FloorFrame {bool linked=false,north=false;int origin=0;};
FloorFrame floorFrame(const Zone &,int floor);
bool chartCanopies(World &,const Point &viewer,const wollay::Survey &,int x,int y,int reach,wollay::Survey &ground,std::vector<wollay::ChartBough> &);
#define NOVA_CAVERN_WORKSHOP_REFUGE 1
#define NOVA_CAVERN_STAIR_LANTERNS 1
constexpr int ActorMark = 0x54440000;
constexpr int SummonMark = 0x44425300;
// Resident, Adventurer and Wounded (2.2.6): the settlement's people and the expedition parties.
// Vein (2.2.8): an ore or gem deposit in a land's rock face (DeepVeins.h); it spawns only for a
// traveler on its own floor.
enum Role { Wanderer = 1, Sentinel, Surveyor, Quartermaster, LakeGuide, LakeCook, Resident, Adventurer, Wounded, Vein };
inline bool marked(int tag) { return (tag & 0xffff0000) == ActorMark; }
inline int floorOf(int tag) { return (tag >> 8) & 15; }
#define NOVA_WORKING_MINE_CAMPS 1
inline Role roleOf(int tag) {
    const int n=tag&255;
    if((n&0xe0)==0x80)return static_cast<Role>(n&7);
    return n>=32 && n<92?Wanderer:static_cast<Role>(n);
}
inline bool wildResident(int tag) {return marked(tag) && roleOf(tag)==Wanderer;}
// Pre-2.1.1 actor tags implicitly used the floor number as the theme.
inline int themeOf(int tag) { int n = (tag >> 12) & 15; return n ? n-1 : floorOf(tag); }
inline bool combatActor(int tag) {
    return marked(tag) && floorOf(tag)<MaxFloors && themeOf(tag)<ThemeCount &&
           (roleOf(tag)==Wanderer || roleOf(tag)==Sentinel);
}
inline bool expeditionSpeaker(int tag) {
    if(!marked(tag))return false;
    const Role role=roleOf(tag);
    return role==Adventurer || role==Resident || role==Wounded || role==Surveyor || role==LakeGuide;
}
constexpr int CacheFlag=64;
int reachableFloors(World &,int townX,int townY);
// Themes of the floors below the first whose shaft is visibly open near (x,y)
// (loaded voxels only; safe on clients). Returns how many were written.
int openedThemes(World &,int x,int y,int *themes,int capacity);
bool claimCache(World &,const Zone &,const Point &position);
// 2.2.39: a designed floor's mimic lair (kind 0 a false treasure room, 1 a false stair): its foot and the
// yaw (degrees) of its front; false when the floor has none or its grid is not yet published (host only).
bool mimicLair(World &,const Zone &,int floor,int kind,Point &foot,float &yaw);
bool lostPartyPoint(World &,int townX,int townY,int floor,int branch,int actor,Point &foot);
bool departurePoint(World &,int townX,int townY,int floor,int stage,int member,Point &);
// A stair the traveler is on, or the way back to the preceding floor.
// Returns -1 for up, 1 for down, 0 if the onward gate or job is next.
int journalStair(World &,const Point &from,int floor,int goal,Point &);
int floorCount(World &,int townX,int townY);
int floorTheme(World &,int townX,int townY,int floor);
// Patch 712: the floor's own look (deep_floors::themes; -1: an older plain floor), so a notice can call the floor by
// the name its travelers read on arriving.
int floorLook(World &,int townX,int townY,int floor);
void illuminate(const Zone &, Field &, int x, int y);
struct CrossingLamp {Point position;plasma::Vector<3,float> color;float radius;};
CrossingLamp crossingLamp(const Zone &,int floor,int side);
int districtLights(const Zone &,int floor,const Point &viewer,CrossingLamp *out,int capacity);
void build(World &, Zone &, const Region::Record &);
void populate(World &, Zone &, const Region::Record &);
void furnishSurveyFinds(Zone &);
void furnishLandingFinds(Zone &);
bool surveyPoint(World &,int townX,int townY,int floor,Point &);
bool rescueGuide(World &,int townX,int townY,int floor,int branch,Point &);
// Clears the tower stair corridor after every generation pass (2.2.6).
void secureStair(Zone &);
// 2.2.6 depth residency: a landscape town's carved floors are stored only while a traveler
// is near its tower or under its land. settleDepths trims a freshly generated zone (zone
// thread, before it is published); watchDepths (world update, once a second) decides
// which towns are wanted; serviceDepths (zone thread) trims or carves one zone per call
// and returns whether it did any work.
void settleDepths(World &,Zone &);
// 2.2.226: each dungeon look's own ground growth on its open floors (CaveFoliage.inl), before settleDepths.
void growFoliage(World &,Zone &);
void watchDepths(World &,const std::list<Creature*> &players);
bool serviceDepths(World &);
bool serviceNearbyDepths(World &);
void surfaceTowerColumn(Field &,int x,int y,unsigned style);
void furnishShoreCamp(Zone &);
void restore(World &, Zone &);
void retry(World &, Zone &, ServerUpdates &);
void defeat(World &, const Creature &, ServerUpdates &);
// 2.2.15 (the player: "I'm pretty sure I killed the boss, but nothing happened"): the keeper's fall made a
// moment. keeperFallen (host, applyHit, before defeat): when a floor keeper falls on a floor not yet
// cleared, a low rumble and a shimmer at the way down (or, on the last floor, at the old archive), a
// chime over the body, and the killer (a pet's owner) receives a reward of the keeper's level.
// keeperWay (client and host): where that way is (stair head or archive), the keeper's floor and the
// town's floor count; false when the town is not loaded here.
void keeperFallen(World &, const Creature &keeper, const Creature *killer, ServerUpdates &,std::set<Zone*> *);
bool keeperWay(World &, const plasma::Vector<3,int> &home, Point &way, int &floor, int &floors);
// 2.2.15 (the player: NPCs "should do a point animation in the direction of it ... towards the path to the
// boss, in case there's a wall between"): for a speaker on a town land whose line names a place of the
// floor (the keeper or its den, the stair or the way down, a camp, a set-piece), the drawn yaw (degrees)
// of the first leg of the walkable way there (a point about twenty blocks along the shortest walk over
// the floor's grid, or the straight bearing when no walk is found), and the compass word of that leg.
// False when the line names no place or the speaker is not on a land.
bool pointWay(World &, const Point &from, const std::wstring &line, float &yaw, const wchar_t *&compass);
bool allowed(const Zone &, const Spawn &, const Point &viewer);
bool rollPosition(World &, Zone &, Spawn &);
#define NOVA_VISITOR_WORKSHOP_REFUGE 1
bool campTruce(World &,const Creature *,const Creature *);
// A floor keeper struck from beyond its hollow answers that attacker (KeeperAnswer.inl):
// provoke from the host's applyHit; keeperHomeward from CombatBehavior (true when it took over
// the keeper's movement); keeperAnswer from the keeper's encounter turn; keeperBoltAbility gives
// the ability its bolt strikes with.
void provoke(World &,Creature &keeper,const Creature &attacker);
bool keeperHomeward(World &,Creature &keeper,int elapsed,ServerUpdates &);
void keeperAnswer(World &,Creature &keeper,int elapsed,ServerUpdates &);
int keeperBoltAbility(int projectileMark);
#define NOVA_TOWN_GUARDIAN_CLEARANCE 1
inline bool townSentinel(int tag) {return marked(tag) && roleOf(tag)==Sentinel && floorOf(tag)<MaxFloors;}
bool confinedGuardian(const plasma::Vector<3,int> &home);
bool sentinelLanding(World &,const plasma::Vector<3,int> &home,const plasma::Vector<3,float> &body,
                     const Point &aim,Point &standing);
void dress(Spawn &);
void step(World &, Creature &, int elapsed, ServerUpdates &, std::set<Zone*> &);
const wchar_t *dialogue(const Creature &,bool carvedCavern=false);
int savedCounterTheme(World &,const Point &);
bool locate(World &, const Point &, int &townX, int &townY, int &floor);
// 2.2.12: the soundtrack's floor: DeepFloors.h theme (-1: none) and depth tier 0-3; false off the floors.
bool onTownStair(World &,const Point &);
bool floorMusic(World &, const Point &, int &look, int &tier);
// 2.2.14: the same for a point under the town's streets that the floor test leaves on the surface (an open
// shaft or a column not loaded yet): the floor whose slab is nearest the height, inside the town's land box.
bool floorMusicBelow(World &, const Point &, int &look, int &tier);
// 2.2.12 floor skies (FloorSkyLine.h): per column of a width x height window at (x0, y0), the absolute
// height from which the mesher leaves a sky floor's rock out (INT_MAX: none), and whether that is the
// column's own roof (roofCut, may be null); false: nothing to leave out.
bool skyHideTable(World &, int townX, int townY, int floor, int x0, int y0, int width, int height, int *out,
                  int *until, unsigned char *roofCut = nullptr);
bool rescuePoint(World &, int townX, int townY, int floor, Point &);
// Where a traveler who fell on the town's underground floors wakes: on the street at one
// of the tower's arches, else on the tower's street bridge over the shaft.
bool townRevival(World &, int townX, int townY, Point &);
bool openSurvey(World &, int townX, int townY, int floor, ServerUpdates &);
bool inSurvey(World &, const Point &, int townX, int townY, int floor);
#define NOVA_SCAR_LAMP_COURTS 1
bool inScarChamber(const Zone *,const Point &);
bool canChartSurface(World &, const Point &);
bool describe(World &,const Point &,std::wstring &place,std::wstring &detail);
// 2.2.8: the kind of land wonder (caverns::landscape::WonderKind) at a point, or -1 (loaded zones only).
int wonderHere(World &,const Point &);
struct EnvironmentCell {
    int look=-1,ground=-32768,water=-32768,roof=-32768,habitat=0,flow=0,cover=0,receiveWater=-32768;
    float currentX=0.f,currentY=0.f;
};
// First intact canopy or mushroom cap above an open column. Returns the underside height.
bool canopyAbove(World &,const Zone &,int floor,int x,int y,int foot,bool fungus,int &height);
EnvironmentCell environmentAt(const Zone &,int floor,int worldX,int worldY);
float light(World &, const Point &, plasma::Vector<4,float> &front, plasma::Vector<4,float> &back,
            plasma::Vector<4,float> &fog);
// 2.2.11: the colour a themed town floor's beast or keeper is drawn in (questZone, race); false: none.
bool foeTint(World &, const plasma::Vector<3,int> &home, int race, float &r, float &g, float &b, int *hue = nullptr);   // patch 712: hue, the accent the hide is repainted in (FoeSkin.h)
// 2.2.17: the theme foe or keeper itself (its name keys its own body, VariantBodies.h); null: none.
const deep_floors::Foe *foeOf(World &, const plasma::Vector<3,int> &home, int race);
}
}
