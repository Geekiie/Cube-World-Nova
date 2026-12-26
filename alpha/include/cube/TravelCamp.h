#pragma once
#include "cube/Interaction.h"
#include "cube/CampRoll.h"
#include "cube/CampStew.h"
#include "cube/WollayAngling.h"
#include "cube/Zone.h"
#include "cube/LifewayRecord.h"
#include <array>
#include <string>

namespace cube {
class GameController;
class World;
class Creature;
struct ServerUpdates;
namespace wollay {
#define NOVA_CAMP_JOURNEY_FURNISHINGS 1
inline bool campSupper(const Item &item) {
    return item.category==ItemCategoryConsumable && (angling::dishId(item.id) ||
        item.id==ConsumableGinsengSoup || item.id==ConsumableSnowBerryMash ||
        item.id==ConsumableMushroomSpit || item.id==ConsumablePumpkinMuffin);
}
enum CampKeepsake { Snowshoes=1, ShadeCloth=2, SpareLead=4, GuidePennant=8 };
enum CampRole { Tent, FirstBed, SecondBed, Hearth, Lamp, Store, Retrieve, Keepsake, PetMat, LaunchRack, Kettle, CampRoles };
constexpr int ReedPipe = 203, FirstTea = 204, TeaCount = 4;
constexpr int CampMark = 0x6c000000;
constexpr int FieldReedNote=0x4e6e, ReedGesture=0x52454544, FirstBreath=4;
constexpr int CampPitch = 223, CampPlay = 224, CampLesson = 225;
#define NOVA_PERSONAL_CAMP_DREAM 1
constexpr int CampDreamPage=0x4344524d;
enum CampNotice { CampGround=0x43415010, CampElsewhere, CampNeighbour, CampCleared, CampWrongOffer, CampLift, CampWings, CampSupper,
                  CampFull, CampLantern, CampBedding, CampChest, CampSeasonPot, CampSimmerPot, CampPitched, CampDeclined };
inline bool campNotice(int reply) { return reply>=CampGround && reply<=CampDeclined; }
// 2.2.39 camp comforts: the camp grows with the road. Each is made once from a dropped material at its
// station (a crystal hung in the lantern, a log to deepen the full crate, soft fibre for the pet mat)
// and kept in an optional per-traveller row. The Lamp and PetMat stations carry the bits to every peer
// in their occupantId; the Store's occupantId is the count of everything packed (up to twelve).
enum CampComfort { ComfortLantern=1, ComfortChest=2, ComfortBedding=4 };
void launchFromRack(Creature &);
inline bool isTravelCamp(const Zone::ObjectState &o) { return (o.unused38 & 0xff000000) == CampMark; }
inline int campRole(const Zone::ObjectState &o) { return o.unused38 & 15; }
inline int campRevision(const Zone::ObjectState &o) { return (o.unused38 >> 4) & 0xfffff; }
inline int campComforts(const Zone::ObjectState &o) {
    return isTravelCamp(o) && (campRole(o)==Lamp || campRole(o)==PetMat) ? int(o.occupantId&7) : 0;
}
// The low bit was the entire original keepsake display state (a remembered dream, no longer read).
// The higher bits carry the material's appearance on the ordinary zone object snapshot.
inline long long campDisplayState(const Item &specimen,bool dreamed) {
    long long value=dreamed?1:0;
    if(specimen.category!=ItemCategoryMaterial)return value;
    return value|2|(static_cast<long long>(specimen.id)<<2)|(static_cast<long long>(specimen.material)<<10)|
           (static_cast<long long>(specimen.modifier)<<18)|(static_cast<long long>(specimen.rarity)<<50);
}
inline bool campSpecimen(const Zone::ObjectState &o,Item &item) {
    if(!isTravelCamp(o) || campRole(o)!=Keepsake || !(o.occupantId&2))return false;
    const auto display=static_cast<unsigned long long>(o.occupantId);
    item.category=ItemCategoryMaterial;
    item.id=static_cast<unsigned char>(display>>2);
    item.material=static_cast<unsigned char>(display>>10);
    item.modifier=static_cast<unsigned int>(display>>18);
    item.rarity=static_cast<unsigned char>(display>>50);
    return true;
}
inline bool campTea(const Item &i) { return i.category == ItemCategoryConsumable && i.id >= FirstTea && i.id < FirstTea+TeaCount; }
constexpr int OrchardCupMark=0x4f524348;
inline bool blossomTea(const Item &i) {return campTea(i) && i.modifier==OrchardCupMark;}
inline bool campTool(const Item &i, int id) { return i.category == ItemCategorySpecial && i.id == id; }
inline const wchar_t *campGoods(const Item &i) {
    if (campTool(i, CampKit)) return L"Traveler's Camp Roll";
    if (campTool(i, ReedPipe)) return L"Reed Pipe";
    if (campTool(i, lifeway::LuteItem)) return L"Traveler's Lute";  // 2.2.39 (Lifeways.h)
    if (campTool(i, lifeway::DrumItem)) return L"Hand Drum";
    if(const auto *dish=stew::label(i))return dish;
    if (blossomTea(i)) return L"Moonblossom Orchard Tea";
    if (campTea(i)) {
        const wchar_t *tea[] = {L"Woodland Ginseng Tea", L"Savanna Mint Tea", L"Emberroot Tea", L"Marsh Blossom Tea"};
        return tea[i.id-FirstTea];
    }
    return nullptr;
}
void campTick(World &, Creature &, int, ServerUpdates &);
void replayCampRoll(World &,const Creature &,ServerUpdates &);
void acknowledgeCampRoll(World &,const Creature &,const Interaction &);
// 2.2.223: the region tea a cooking pot brews here (0 woodland, 1 savanna, 2 emberroot, 3 marsh), as a camp kettle did.
int campTeaRegion(World &, int x, int y);
bool campDream(World &, Creature &);
void prepareCamp(World &, Zone &);
void receiveCampObject(World &, Zone &, int, const Zone::ObjectState &);
void operateCamp(World &, Creature &, const Interaction &, ServerUpdates &, std::set<Zone *> &);
// 2.2.39: a regional tune taught by townsfolk after a good set (Lifeways.h) becomes the traveler's
// carried tune, exactly as a keeper's lesson does; melody 0..3, played back once.
bool learnTune(World &, Creature &, const Interaction &, int melody, ServerUpdates &);
bool campGroundAtAim(World &,const Creature &,const plasma::Vector<3,Fixed> &camera,
                     const plasma::Vector<3,float> &direction);
#ifndef CUBE_SERVER
const wchar_t *campPrompt(const Zone::ObjectState &,long long worldSeconds=0);
const wchar_t *campNoticeLine(int reply,int role);
#endif
} }

