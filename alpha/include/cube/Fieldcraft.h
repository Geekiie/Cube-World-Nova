#pragma once
#include "cube/Fixed.h"
#include "cube/Region.h"
#include "cube/FieldcraftCatalog.h"
#include "cube/CreatureRarity.h"
#include <set>
namespace cube {
class Creature; class World; class Zone; struct Inventory; struct Item; struct Spawn; struct Formula; struct ServerUpdates;
namespace fieldcraft {
constexpr int Count=100,Herb=100,FirstPattern=110,Pairs=210,ItemCount=260, Mark=0x4e460000,Wild=0x4a560000;
static_assert(sizeof(species)/sizeof(species[0])==Count);
#define NOVA_FIELD_PULSE_DEFENCES 1
constexpr int PoseSignal=239,FieldRecovery=360;
constexpr int fieldWindup(int pattern) {return 1020+pattern*32;}
// Directed wakes and projected wells test resistance. The other silhouettes
// strike with their bodies, except in the ember, tomb and frost workings.
inline bool elementalPulse(int index) {
    const int pattern=index%10,habitat=index/10;
    return pattern==7 || pattern==5 || ((habitat==4 || habitat==5 || habitat==7) && (pattern==3 || pattern==6 || pattern==9));
}
inline bool dazingPulse(int index) {
    const int habitat=index/10;
    return index>=0 && (habitat==1 || habitat==3 || habitat==7);
}
int kind(const plasma::Vector<3,int> &tag);
void identify(Spawn &,int kind);
void dress(Spawn &);
void encounter(World &,Creature &,int,ServerUpdates &,std::set<Zone*> &);
void plots(World &,Zone &,const Region::Record &);
Item catalogItem(int index);
void provisions(Spawn &,int biome);
void stockMineCounter(Inventory &,int theme);
Item expeditionPrize(int biome,int townSeed,int level);
void harvest(Zone &,int x,int y,int z,int biome);
void drop(World &,Creature &,Creature *,std::set<Zone*> *);
const wchar_t *name(const Item &);
int model(const Item &);
void learn(Creature &);
bool formula(const Item &,Formula &);
int itemIndex(const Item &);
// 2.2.15: the pattern as a traveler of this calling is taught it (ClassKin.h).
Item lesson(int recipe,int classType);
}
}
