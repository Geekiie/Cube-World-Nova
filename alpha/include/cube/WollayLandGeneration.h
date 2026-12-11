#pragma once
#include "cube/WollayLands.h"
#include "cube/Region.h"
#include "plasma/Vector.h"

namespace cube {
class World;
class Zone;
struct Block;
namespace wollay {
plasma::Vector<3, unsigned char> civicRoof(unsigned townKey);
plasma::Vector<3, unsigned char> grandRoof(unsigned townKey);
void tintSurface(Block &block, const Land &land, int x, int y, int z, float firelands);
float townHeight(float original, const Region::Record &record, int x, int y,bool workingLand=false);
float settlementBlend(const TownPlan &town,int x,int y);
void addTownLantern(Zone &zone,int x,int y,int z,float scale,bool sheltered=false);
void restoreLampGlass(World &,Zone &);
bool lampFitted(World &world,Zone &zone,int x,int y,int lampZ);
void furnishInnHearth(Zone &zone,const Region::Record &record);
void buildMarketWard(World &world, Zone &zone, const Region::Record &record);
void furnishHamletGateYards(World &,Zone &,const Region::Record &);
void furnishTradeProcessing(World &,Zone &,const Region::Record &);
// 2.2.15 (CustomizationBench.h): the ward forge's customization bench, the last fixed object.
void furnishCustomizationBench(World &,Zone &,const Region::Record &);
void buildCivicWorks(World &world, Zone &zone, const Region::Record &record);
// Revision 7 towns: seat every standing prop and ground plant on its column's finished ground.
void seatTownProps(World &world, Zone &zone, const Region::Record &record);
// Revision 7 towns: put back any generated house voxel a later generation pass cut or filled.
// Called once before saved edits load (last=false) and once after the closing passes (last=true).
void reassertTownBuildings(World &world, Zone &zone, bool last);
void buildBiomeLandmark(World &world, Zone &zone, const Region::Record &record);
// Revision 7: this zone's part of a great falls site (Waterfalls.h), after the furnishings.
void buildWaterfall(World &world, Zone &zone);
bool placeBiomeTree(World &world, Zone &zone, Biome biome, int x, int y, int z, int radius, int height);
bool reserveCityPlot(const TownPlan &plan, int x, int y, bool hasMarketWard);
int regionalAnimal(Biome biome, unsigned pick);
// 2.2.8: the square's fountain in a revision-7 town (organic::active): its centre on the plan
// (20,-18) and the height above the square of its top spout, or -1 when the town has none.
int organicFountainSpout(const TownPlan &plan);
}
}
