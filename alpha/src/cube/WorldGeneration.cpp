#include <thread>
#include "cube/SurfaceShrines.h"
#include "cube/VigilRuntime.h"
#include "cube/WickRuntime.h"
#include "cube/SmithStock.h"
#include "cube/CavernWorksites.h"
#include "cube/HouseDoors.h"
#include "cube/Mycology.h"
#include "cube/NovaPerf.h"
#include "cube/TownGuild.h"
#include <limits>
#include <vector>
#include "cube/BankCatchLog.h"
#include "cube/Fieldcraft.h"
#include "cube/RedWatch.h"
#include "cube/WollayWard.h"
#include "cube/WollayScar.h"
#include "cube/WollayCrown.h"
#include "cube/CustomizationBench.h"   // patch 744: the castle smithy's bench (CapitalCastle.inl)
#include "cube/AncientLayers.h"
#include "cube/WorldLandmarks.h" // 2.2.40 world-scale landmarks
#include "cube/WildPlaces.h" // patch 708: the overworld places
#include "cube/TravelCamp.h"
#include "Nova.h"
#include "cube/WollayResidents.h"
#include "cube/TownDepths.h"
#include "cube/WollayHeights.h"
#include "cube/AirWays.h"
#include "cube/EndlessTower.h" // 2.2.40 the Endless Tower
#include "cube/FoldedGorges.h"
#include "cube/WollayLegends.h"
#include "cube/WollayArena.h"
#include "cube/BeaconBoundary.h"
#include "cube/WorldDimensions.h"
#include "cube/WollayLandGeneration.h"
#include "cube/TownApproach.h"
#include "cube/OrdinaryRoads.h"
#include "cube/ParcelRoads.h"
#include "cube/RoyalRoadJunction.h"
#include "cube/RegionalFreight.h"
#include "cube/CivilianPatrol.h"
#include "cube/RiverTerrace.h"
#include "cube/RiverChannel.h"
#include "cube/SeatConfluence.h"
#include "cube/LandRelief.h"
#include "cube/ShoreBanks.h"
#include "cube/WollayCaves.h"
#include "cube/WollayFauna.h"
#include "cube/WanderingBands.h"
#include "cube/NightRoster.h"
#include "cube/FrontierEncounters.h"
#include "cube/FoeSpawns.h" // 2.2.222: the drawn creature range (refreshZonePopulation)
#include "cube/LateSpawns.h" // patch 723: the works' people and stock outlive the refresh
#include "cube/FoeRest.h"   // 2.2.222: a sealed rest survives the dawn's rebuild
#include "cube/NightTrace.h"
#include "cube/RareElites.h"
#include "cube/WollayHome.h"
// World generation builds regions, terrain, dungeons, buildings, plants and creature spawns.
#include "cube/Dungeon.h"
#include "cube/Region.h"
#include "cube/WorldBlocks.h"
#include "cube/Item.h"
#include "cube/WorldGeneration.h"
#include "cube/RaceIds.h"
#include "cube/CreatureIds.h"
#include "cube/Spawn.h"
#include "cube/StatCurves.h"
#include "cube/WollayDifficulty.h"
#include "cube/GrandSeats.h"
#include "cube/RoyalNames.h"   // patch 731
#include "cube/CapitalAuction.h" // patch 731: the sale's hours (GrandLandmarks.inl)
#include "cube/WardFamilies.h"   // patch 742: the names of the sale's people (GrandLandmarks.inl)
#include "cube/WollayGoods.h"  // patch 731: the crowns (CityQuarters.inl dress)
#include <cstring>
#include "cube/WollayDungeonState.h"
#include "cube/Noise.h"
#include "cube/SeaCountry.h"
#include "cube/ReefResidents.h"
#include "cube/KeeperNames.h"
#include "cube/OrganicTown.h"
#include "cube/ShopWares.h"
#include "cube/FarmPlots.h"
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <sstream>
#include "cube/Serializer.h"
#include "cube/Sprite.h"
#include "cube/House.h"
#include "cube/WalkPathBehavior.h"
#include "cube/SequentialBehavior.h"
#include "cube/CompanionBehavior.h"
#include "cube/CombatBehavior.h"
#include "cube/RandomInteractionBehavior.h"
#include "cube/RandomWalkBehavior.h"
#include "cube/LookAtPlayerBehavior.h"
#include "cube/PostBehavior.h"
#include "cube/PenBehavior.h"
#include "cube/StreetParcels.h"   // patch 725: the trading stable's horses (SettlementWorks.inl stableHorses)
#include "cube/TradeShells.h"
#include "cube/ServerUpdates.h"
#include "cube/CreatureRarity.h"
#include "cube/WildCamps.h"
#include <string.h>

#include "cube/SpriteIds.h"

#include "MoonGoods.h"
namespace cube {

#include "MoonWorld.inl"

Dungeon::Dungeon(int sizeX, int sizeY, int sizeZ)
    : m_rotation(0),
      m_reflectY(false),
      m_sizeX(sizeX),
      m_sizeY(sizeY),
      m_sizeZ(sizeZ)
{
    m_cells = new Cell[sizeX * sizeY * sizeZ];
}

Zone::GenerationMarker::GenerationMarker()
    : kind(GenerationMarkerNone),
      spawnIndex(-1),
      race(-1)
{
    position[0] = 0;
    position[1] = 0;
    position[2] = 0;
}

Region::Region()
    : m_needsServerUpdate(true),
      m_level(1),
      m_rarity(ItemRarityWhite),
      m_style(0),
      m_populated(false)
{
    for (int x = 0; x < 64; x++) {
        for (int y = 0; y < 64; y++)
            m_zones[x][y] = 0;
    }
}

Dungeon::~Dungeon()
{
    delete[] m_cells;
}

Region::~Region()
{
    for (int x = 0; x < 64; x++) {
        for (int y = 0; y < 64; y++)
            delete m_zones[x][y];
    }
}

plasma::Vector<3, float> World::beachColor(int x, int y)
// Beach brightness/blend noise frequencies.
{
    float light = (noise(m_sandColorNoiseOffsets[0] + x * 0.03, m_sandColorNoiseOffsets[1] + y * 0.03) + 1.0f) * 0.5f;
    // Procedural RGB palette and brightness coefficients for this surface.
    float blend = (noise(m_sandColorNoiseOffsets[2] + x * 0.01, m_sandColorNoiseOffsets[3] + y * 0.01) + 1.0f) * 0.5f;
    return clampColor(plasma::Vector<3, float>(240.0f, 240.0f, 100.0f) * (1.0f - blend) +
                      plasma::Vector<3, float>(240.0f, 180.0f, 50.0f) * blend +
                      plasma::Vector<3, float>(light, light, light) * 80.0f);
}

Dungeon::Cell &Dungeon::cell(int x, int y, int z)
{
    transform(x, y, z);
    if (x >= 0 && y >= 0 && z >= 0 && x < m_sizeX && y < m_sizeY && z < m_sizeZ)
        return m_cells[(z * m_sizeY + y) * m_sizeX + x];
    static Cell outside;
    outside.kind = DungeonCellRoom;
    return outside;
}

plasma::Vector<3, float> clampColor(const plasma::Vector<3, float> &color)
{
    plasma::Vector<3, float> result = color;
    if (result[0] < 0.0f)
        result[0] = 0.0f;
    else if (result[0] > 255.0f)
        result[0] = 255.0f;
    if (result[1] < 0.0f)
        result[1] = 0.0f;
    if (result[1] > 255.0f)
        result[1] = 255.0f;
    if (result[2] < 0.0f)
        result[2] = 0.0f;
    if (result[2] > 255.0f)
        result[2] = 255.0f;
    return result;
}

// 2.2.9: farm animals and pets of the open country are tame stock, not a region's fighters. In a
// living world they stay near the bottom of the land's level (a cow in level-30 country is about 8).
static int farmAnimalLevel(int race, int level, bool living)
{
    if (!living) return level;
    switch (race) {
    case RaceCow: case RaceSheep: case RacePig: case RaceChicken: case RaceHorse: case RaceAlpaca:
    case RaceBrownAlpaca: case RaceBunny: case RaceCat: case RaceBrownCat: case RaceWhiteCat: case RaceCollie:
    case RaceShepherdDog: case RaceTerrier: case RaceScottishTerrier:
        return (std::max)(1, (std::min)(level, 1 + level / 4));
    default:
        return level;
    }
}

// Generation caches (2.2.5 performance). Each holds pure functions of the block column only, so
// every value is exactly the one the uncached code computes.
namespace {
// The landscape warp's two one-axis noises (World::landscapeOffset and terrainProfile's jitter):
// noise(y * 0.0005, 3423) depends on y alone and noise(x * 0.0005, 23421) on x alone. A small
// direct-mapped cache per thread serves the 256 rows and columns a zone asks for many times.
struct AxisNoise { int key[512]; float value[512]; bool used[512]; };
inline float axisNoise(AxisNoise &cache,int t,double salt) {
    const unsigned slot=unsigned(t)&511u;
    if(cache.used[slot] && cache.key[slot]==t) return cache.value[slot];
    const float v=noise(t * 0.0005, salt);
    cache.key[slot]=t; cache.value[slot]=v; cache.used[slot]=true;
    return v;
}
thread_local AxisNoise rowWarp{}, columnWarp{};
inline float rowWarpNoise(int y) { return axisNoise(rowWarp,y,3423.0); }
inline float columnWarpNoise(int x) { return axisNoise(columnWarp,x,23421.0); }

// While World::generateZone runs on this thread: riverDistance, roadDistance and
// vegetationDensity of the zone's 257 x 257 column corners, each computed once. The cache
// starts after the zone's columns hold their climate (riverDistance reads Field::firelands,
// which equals blendedFirelands there) and ends with the generation; region records do not
// change in between.
struct ColumnCache {
    const World *world=nullptr;
    int x0=0,y0=0;
    bool active=false;
    std::vector<float> river,road,vegetation;
    void begin(const World *w,int bx,int by) {
        world=w;x0=bx;y0=by;active=true;
        const float unset=std::numeric_limits<float>::quiet_NaN();
        river.assign(257*257,unset);road.assign(257*257,unset);vegetation.assign(257*257,unset);
    }
    float *slot(std::vector<float> &values,const World *w,int x,int y) {
        if(!active || w!=world)return nullptr;
        const unsigned dx=unsigned(x-x0),dy=unsigned(y-y0);
        if(dx>256u || dy>256u)return nullptr;
        return &values[dx+dy*257];
    }
};
thread_local ColumnCache ownColumnCache;
// 2.2.222c: the corner survey's helper threads fill the zone thread's cache (each its own cells).
thread_local ColumnCache *lentColumnCache=nullptr;
inline ColumnCache &columnCacheHere() { return lentColumnCache?*lentColumnCache:ownColumnCache; }
struct ColumnCacheScope {
    bool armed=false;
    void begin(const World *w,int bx,int by) { ownColumnCache.begin(w,bx,by); armed=true; }
    ~ColumnCacheScope() { if(armed)ownColumnCache.active=false; }
};
}

// Blends humidity from the surrounding three-by-three region records at the displaced block column. Each weight falls with the squared distance beyond the nearest record, scaled by 5e-7 and clamped at zero. Missing records supply 0.5. The zone generator stores the result in Field::humidity.
float World::blendedHumidity(int x, int y)
{
    int minimumX = (x - BlocksPerRegion) / BlocksPerRegion;
    int minimumY = (y - BlocksPerRegion) / BlocksPerRegion;
    int maximumX = (x + BlocksPerRegion) / BlocksPerRegion;
    int maximumY = (y + BlocksPerRegion) / BlocksPerRegion;
    plasma::Vector<2, float> offset = landscapeOffset(x, y);
    int offsetX = (int)(x + offset[0]);
    int offsetY = (int)(y + offset[1]);
    RegionRecord *nearest = 0;
    int nearestDistance = 0;
    for (int i = minimumX; i <= maximumX; i++) {
        for (int j = minimumY; j <= maximumY; j++) {
            RegionRecord *record = getRegionRecord(i, j);
            if (!record)
                return 0.5f;
            int distance = (int)distanceSquared(record->column, offsetX, offsetY);
            if (!nearest || distance < nearestDistance) {
                nearest = record;
                nearestDistance = distance;
            }
        }
    }
    if (!nearest)
        return 0.5f;
    float weights = 0.0f;
    float value = 0.0f;
    for (int i = minimumX; i <= maximumX; i++) {
        for (int j = minimumY; j <= maximumY; j++) {
            RegionRecord *record = getRegionRecord(i, j);
            if (!record)
                return 0.5f;
            int distance = (int)distanceSquared(record->column, offsetX, offsetY);
            float excess = (distance - nearestDistance) * 5e-7f;
            if (excess > 1.0f)
                excess = 1.0f;
            float weight = 1.0f - excess;
            weights += weight;
            value += record->humidity * weight;
        }
    }
    if (weights > 0.0f) {
        float blended = value / weights;
        float result = blended;
        // Low values rise inside records of kind 3.
        Region::Record *square = getRecord(x / BlocksPerSceneryRecord, y / BlocksPerSceneryRecord);
        if (blended < 0.2f && square && square->kind == Region::Record::SceneryForest) {
            float inside = 1.0f - square->shapeDistance(Fixed(x), Fixed(y));
            float weight = 0.0f >= inside ? 0.0f : inside * inside;
            result = weight * 0.3f + blended;
            if (result > 1.0f)
                result = 1.0f;
        }
        if (!m_compactSettlements) return result;
        const float wet = wollay::localClimate(wollay::landAt(m_generationSeed,x,y,true,m_livingGeography),result,false);
        // Revision 7: the first town's country is temperate meadow (wollay::starterMeadow).
        return m_livingGeography && m_marketTerritories >= 7 ? wollay::meadowClimate(wet,wollay::starterMeadow(x,y),false) : wet;
    }
    return 0.5f;
}

// Blends temperature from the surrounding three-by-three region records at the displaced block column. Each weight falls with the squared distance beyond the nearest record, scaled by 5e-7 and clamped at zero. Missing records supply 0.5. The zone generator stores the result in Field::temperature.
float World::blendedTemperature(int x, int y)
{
    int minimumX = (x - BlocksPerRegion) / BlocksPerRegion;
    int minimumY = (y - BlocksPerRegion) / BlocksPerRegion;
    int maximumX = (x + BlocksPerRegion) / BlocksPerRegion;
    int maximumY = (y + BlocksPerRegion) / BlocksPerRegion;
    plasma::Vector<2, float> offset = landscapeOffset(x, y);
    int offsetX = (int)(x + offset[0]);
    int offsetY = (int)(y + offset[1]);
    RegionRecord *nearest = 0;
    int nearestDistance = 0;
    for (int i = minimumX; i <= maximumX; i++) {
        for (int j = minimumY; j <= maximumY; j++) {
            RegionRecord *record = getRegionRecord(i, j);
            if (!record)
                return 0.5f;
            int distance = (int)distanceSquared(record->column, offsetX, offsetY);
            if (!nearest || distance < nearestDistance) {
                nearest = record;
                nearestDistance = distance;
            }
        }
    }
    if (!nearest)
        return 0.5f;
    float weights = 0.0f;
    float value = 0.0f;
    for (int i = minimumX; i <= maximumX; i++) {
        for (int j = minimumY; j <= maximumY; j++) {
            RegionRecord *record = getRegionRecord(i, j);
            if (!record)
                return 0.5f;
            int distance = (int)distanceSquared(record->column, offsetX, offsetY);
            float excess = (distance - nearestDistance) * 5e-7f;
            if (excess > 1.0f)
                excess = 1.0f;
            float weight = 1.0f - excess;
            weights += weight;
            value += record->temperature * weight;
        }
    }
    if (weights > 0.0f) {
        if (!m_compactSettlements) return value / weights;
        const float warm = wollay::localClimate(wollay::landAt(m_generationSeed,x,y,true,m_livingGeography),value / weights,true);
        return m_livingGeography && m_marketTerritories >= 7 ? wollay::meadowClimate(warm,wollay::starterMeadow(x,y),true) : warm;
    }
    return 0.5f;
}

// Joins two rooms (cell positions and sizes) by corridors: along y where they overlap in x, else
// along x where they overlap in y, from the middle of the target room, clamped to the source room,
// sometimes with a second and third corridor beside it.
void Dungeon::connect(const plasma::Vector<3, int> &fromPosition, const plasma::Vector<3, int> &fromSize,
                      const plasma::Vector<3, int> &toPosition, const plasma::Vector<3, int> &toSize)
{
    int fromEndX = fromPosition[0] + fromSize[0];
    if (toPosition[0] < fromEndX && fromPosition[0] < toPosition[0] + toSize[0]) {
        int cx = toPosition[0] + toSize[0] / 2;
        if (cx < fromPosition[0])
            cx = fromPosition[0];
        if (cx >= fromEndX)
            cx = fromEndX - 1;
        if (toPosition[1] < fromPosition[1]) {
            carveCorridor(plasma::Vector<3, int>(cx, fromPosition[1], fromPosition[2]),
                          plasma::Vector<3, int>(cx, toPosition[1] + toSize[1], toPosition[2]));
            if (rand() % 2 && cx > fromPosition[0] && cx > toPosition[0])
                carveCorridor(plasma::Vector<3, int>(cx - 1, fromPosition[1], fromPosition[2]),
                              plasma::Vector<3, int>(cx - 1, toPosition[1] + toSize[1], toPosition[2]));
            if (rand() % 2 && cx < fromPosition[0] + fromSize[0] - 1 && cx < toPosition[0] + toSize[0] - 1)
                carveCorridor(plasma::Vector<3, int>(cx + 1, fromPosition[1], fromPosition[2]),
                              plasma::Vector<3, int>(cx + 1, toPosition[1] + toSize[1], toPosition[2]));
        } else {
            carveCorridor(plasma::Vector<3, int>(cx, fromPosition[1] + fromSize[1] - 1, fromPosition[2]),
                          plasma::Vector<3, int>(cx, toPosition[1] - 1, toPosition[2]));
            if (rand() % 2 && cx > fromPosition[0] && cx > toPosition[0])
                carveCorridor(plasma::Vector<3, int>(cx - 1, fromPosition[1] + fromSize[1] - 1, fromPosition[2]),
                              plasma::Vector<3, int>(cx - 1, toPosition[1] - 1, toPosition[2]));
            if (rand() % 2 && cx < fromPosition[0] + fromSize[0] - 1 && cx < toPosition[0] + toSize[0] - 1)
                carveCorridor(plasma::Vector<3, int>(cx + 1, fromPosition[1] + fromSize[1] - 1, fromPosition[2]),
                              plasma::Vector<3, int>(cx + 1, toPosition[1] - 1, toPosition[2]));
        }
    } else {
        int fromEndY = fromSize[1] + fromPosition[1];
        if (toPosition[1] < fromEndY && fromPosition[1] < toPosition[1] + toSize[1]) {
            int cy = toPosition[1] + toSize[1] / 2;
            if (cy < fromPosition[1])
                cy = fromPosition[1];
            if (cy >= fromEndY)
                cy = fromEndY - 1;
            // The bounds of the third corridors compare y with x extents.
            if (toPosition[0] < fromPosition[0]) {
                carveCorridor(plasma::Vector<3, int>(fromPosition[0], cy, fromPosition[2]),
                              plasma::Vector<3, int>(toPosition[0] + toSize[0], cy, toPosition[2]));
                if (rand() % 2 && cy > fromPosition[1] && cy > toPosition[1])
                    carveCorridor(plasma::Vector<3, int>(fromPosition[0], cy - 1, fromPosition[2]),
                                  plasma::Vector<3, int>(toPosition[0] + toSize[0], cy - 1, toPosition[2]));
                if (rand() % 2 && cy < fromPosition[1] + fromSize[1] - 1 && cy < toPosition[0] + toSize[0] - 1)
                    carveCorridor(plasma::Vector<3, int>(fromPosition[0], cy + 1, fromPosition[2]),
                                  plasma::Vector<3, int>(toPosition[0] + toSize[0], cy + 1, toPosition[2]));
            } else {
                carveCorridor(plasma::Vector<3, int>(fromEndX - 1, cy, fromPosition[2]),
                              plasma::Vector<3, int>(toPosition[0] - 1, cy, toPosition[2]));
                if (rand() % 2 && cy > fromPosition[1] && cy > toPosition[1])
                    carveCorridor(plasma::Vector<3, int>(fromPosition[0] + fromSize[0] - 1, cy - 1, fromPosition[2]),
                                  plasma::Vector<3, int>(toPosition[0] - 1, cy - 1, toPosition[2]));
                if (rand() % 2 && cy < fromPosition[0] + fromSize[0] - 1 && cy < toPosition[0] + toSize[0] - 1)
                    carveCorridor(plasma::Vector<3, int>(fromPosition[0] + fromSize[0] - 1, cy + 1, fromPosition[2]),
                                  plasma::Vector<3, int>(toPosition[0] - 1, cy + 1, toPosition[2]));
            }
        }
    }
}

// Selects the surface block from column humidity, temperature, firelands and height: soil, hot rock, dry sand, shore sand near sea level or snow in cold terrain. River influence and some region kinds fade the sand selection.
Block World::terrainBlock(int x, int y, int z, float humidity, float temperature, Zone *zone)
{
    NOVA_GEN_SPAN(DTerrainBlock);
    Block block;
    block.type = BlockGrass;
    plasma::Vector<3, float> color;
    color = soilColor(x, y);
    float river = (riverDistance(x, y, zone) * 10.0f - 0.3f) * 1.5f;
    if (river < 0.0f)
        river = 0.0f;
    else if (river > 1.0f)
        river = 1.0f;
    if (temperature > 0.8f) {
        float t = (temperature - 0.8f) / 0.1f;
        if (t > 1.0f)
            t = 1.0f;
        float n = noise(x * 0.03, y * 0.03);
        if (n > 1.0f)
            n = 1.0f;
        else if (n < 0.0f)
            n = 0.0f;
        float weight = (1.0f - (1.0f - n * n) * (1.0f - n * n)) * 0.8f * t;
        color = rockColor(x, y, z, zone) * weight + color * (1.0f - weight);
    }
    if (humidity < 0.2f && temperature > 0.75f) {
        block.type = BlockSand;
        float sand = (1.0f - humidity / 0.2f) * (temperature - 0.75f) * 4.0f * 10.0f;
        if (sand > 1.0f)
            sand = 1.0f;
        else if (sand < 0.0f)
            sand = 0.0f;
        Region::Record *record = getRecord(x / BlocksPerSceneryRecord, y / BlocksPerSceneryRecord);
        if (record && record->kind == Region::Record::SceneryLake) {
            float s = record->shapeDistance(Fixed(x), Fixed(y)) - 0.5f;
            if (s < 0.0f)
                s = 0.0f;
            else if (s > 1.0f)
                s = 1.0f;
            sand *= 1.0f - (1.0f - s * s) * (1.0f - s * s);
        }
        sand *= river;
        if (sand > 1.0f)
            sand = 1.0f;
        else if (sand < 0.5f)
            block.type = BlockGrass;
        color = sandColor(x, y) * sand + color * (1.0f - sand);
        // Shore noise frequency/offsets, altitude fade width, noise bias and cold suppression cutoff.
    }
    float shore = noise(x * 0.01 + 854.0, y * 0.01 + 985.0) + (15 - z) / 10.0f - 0.5f;
    if (shore > 1.0f)
        shore = 1.0f;
    else if (shore < 0.0f)
        shore = 0.0f;
    shore = 1.0f - (1.0f - shore * shore) * (1.0f - shore * shore);
    if (temperature < 0.2f)
        shore *= temperature / 0.2f;
    if (shore > 0.0f) {
        color = beachColor(x, y) * shore + color * (1.0f - shore);
        block.type = BlockSand;
    }
    if (temperature < 0.3f) {
        block.type = BlockSnow;
        float snow = 1.0f - (temperature - 0.29f) / 0.01f;
        if (snow > 1.0f)
            snow = 1.0f;
        color = snowColor(x, y) * snow + color * (1.0f - snow);
    }
    Field *field = getField(x, y, zone);
    float firelands = field ? field->firelands : blendedFirelands(x, y);
    if (firelands > 0.0f) {
        color = rockColor(x, y, z, zone) * firelands + color * (1.0f - firelands);
        if (firelands > 0.5f)
            block.type = BlockRock;
    }
    block.color = color;
    wollay::tintSurface(block, wollay::landAt(m_generationSeed, x, y,m_compactSettlements,m_livingGeography), x, y, z, firelands);
    if(m_livingGeography && shownWorld())glade::surface(block,glade::at(m_generationSeed,x,y),x,y,z);
    block.type |= (1 << BlockFlagDestructible);
    return block;
}

// The terrain's surface height at a block column. The base height is the regions' heights
// (RegionRecord::height) weighted by distance from a jittered point, falling off within 4,500
// blocks of the nearest; hills of two broad noises rise on land; three detail noises add bumps,
// flattened along rivers and roads, inside settlements and near the regions' records. A record
// square's scenery then shapes it: a lake below a sunken landscape (kind other than 11), a basin
// (kind 4), walls of a crater (kinds 6 and 7, never below the base height) or a peak (kind 13).
float World::terrainHeight(int x, int y, Zone *zone)
{
    return surveyedTerrainHeight(x,y,zone,nullptr);
}

float World::surveyedTerrainHeight(int x, int y, Zone *zone, float *wildRelief)
{
    return terrainProfile(x,y,zone,wildRelief,true);
}

float World::terrainProfile(int x,int y,Zone *zone,float *wildRelief,bool sampleGorge)
// Broad hill and detail noise frequencies.
{
    if (wick::standalone()) {
        const float floor = float(wick::ground(x,y)-1);
        if (wildRelief) *wildRelief = floor;
        return floor;
    }
    NOVA_GEN_SPAN(DTerrain);
    float hills1 = (noise(m_heightNoiseOffsets[0] + x * 0.0001, m_heightNoiseOffsets[1] + y * 0.0001) + 1.0f) * 0.5f;
    float hills2 = (noise(m_heightNoiseOffsets[2] + x * 0.0001, m_heightNoiseOffsets[3] + y * 0.0001) + 1.0f) * 0.5f;
    float detail1 = (noise(m_heightNoiseOffsets[4] + x * 0.001, m_heightNoiseOffsets[5] + y * 0.001) + 1.0f) * 0.5f;
    float detail2 = (noise(m_heightNoiseOffsets[6] + x * 0.001, m_heightNoiseOffsets[7] + y * 0.001) + 1.0f) * 0.5f;
    float detail3 = (noise(m_heightNoiseOffsets[8] + x * 0.002, m_heightNoiseOffsets[9] + y * 0.002) + 1.0f) * 0.5f;
    hills1 *= hills1;
    hills2 *= hills2;
    detail1 *= detail1;
    detail2 *= detail2;
    detail3 *= detail3;

    // Rivers flatten the details (a smoothstep of the distance).
    float river = riverDistance(x, y, zone) * 4.0f;
    if (river > 1.0f)
        river = 1.0f;
    float bank = river * 3.0f * river - river * 2.0f * river * river;
    bank *= bank;
    detail1 *= bank;
    detail2 *= bank;
    detail3 *= bank;

    // The regions around the column, nearest first to a jittered point.
    int minX = (x - BlocksPerRegion) / BlocksPerRegion;
    int minY = (y - BlocksPerRegion) / BlocksPerRegion;
    int maxX = (x + BlocksPerRegion) / BlocksPerRegion;
    // Terrain sampling warp: 0.0005 noise with independent channel salts, scaled by three zones.
    int maxY = (y + BlocksPerRegion) / BlocksPerRegion;
    float jitterX = rowWarpNoise(y) * 3.0f * 256.0f;
    float jitterY = columnWarpNoise(x) * 3.0f * 256.0f;
    Fixed blockX = x;
    Fixed blockY = y;
    plasma::Vector<2, Fixed> point(blockX + Fixed(jitterX), blockY + Fixed(jitterY));
    RegionRecord *nearest = 0;
    float nearestDistance = 0.0f;
    // The second pass reuses the first pass's records and distances, in the same order (the
    // 64-bit fixed to float conversions were computed twice per record and corner).
    RegionRecord *around[16];
    float aroundDistance[16];
    int aroundCount = 0;
    for (int i = minX; i <= maxX; i++) {
        for (int j = minY; j <= maxY; j++) {
            RegionRecord *region = getRegionRecord(i, j);
            if (!region)
                continue;
            plasma::Vector<2, float> offset(plasma::Vector<2, Fixed>(region->column[0], region->column[1]) - point);
            float distance = offset[1] * offset[1] + offset[0] * offset[0];
            if (aroundCount < 16) {
                around[aroundCount] = region;
                aroundDistance[aroundCount++] = distance;
            }
            if (!nearest || distance < nearestDistance) {
                nearest = region;
                nearestDistance = distance;
            }
        }
    }
    float baseHeight = 0.0f;
    float landShare = 1.0f;
    if (nearest) {
        float weights = 0.0f;
        float heights = 0.0f;
        float land = 0.0f;
        for (int k = 0; k < aroundCount; k++) {
            {
                RegionRecord *region = around[k];
                float distance = aroundDistance[k];
                float falloff = (distance - nearestDistance) * 5e-8f;
                if (falloff > 1.0f)
                    falloff = 1.0f;
                float weight = 1.0f - falloff;
                weight *= weight;
                weights += weight;
                heights += region->height * weight;
                if (region->height > 0)
                    land += weight;
            }
        }
        baseHeight = heights / weights;
        landShare = land / weights;
    }
    // 2.2.12 seas and coasts (SeaCountry.h; crownsurvey::wild lays the same ones).
    const bool seaCountry = m_livingGeography && m_marketTerritories >= 7 && shownWorld();
    sea::Column seaColumn;
    if (seaCountry) {
        seaColumn = sea::column(m_generationSeed, x, y);
        sea::home(seaColumn, baseHeight, landShare);
    }

    // Hill noise frequency and amplitude.
    float hills =
        (noise(m_heightNoiseOffsets[12] + x * 0.0002, m_heightNoiseOffsets[13] + y * 0.0002) + 1.0f) * 100.0f * hills2;
    hills +=
        (noise(m_heightNoiseOffsets[10] + x * 0.0002, m_heightNoiseOffsets[11] + y * 0.0002) + 1.0f) * 100.0f * hills1;
    float height = hills * landShare + baseHeight;

    // Near the regions' records the finest detail fades out.
    float influence = recordInfluence(x, y);
    if (influence > 0.5f) {
        float t = (influence - 0.5f) * 2.0f;
        if (t > 1.0f)
            t = 1.0f;
        detail3 *= 1.0f - (t * 3.0f * t - t * 2.0f * t * t);
    }
    // Roads flatten the details.
    float road = roadDistance(x, y, zone);
    if (road < 0.02f)
        road = 0.02f;
    road *= 2.0f;
    if (road > 1.0f)
        road = 1.0f;
    float closeness = 1.0f - road;
    float away = 1.0f - closeness * closeness * closeness * closeness;
    detail1 *= away * 0.1f + 0.9f;
    detail2 *= away * 0.1f + 0.9f;
    detail3 *= away * 0.5f + 0.5f;
    // So does a settlement (kind 1), by its shape.
    Region::Record *square = getRecord(x / BlocksPerSceneryRecord, y / BlocksPerSceneryRecord);
    if (square && square->kind == Region::Record::SceneryCity) {
        float inside = 1.0f - square->shapeDistance(blockX, blockY);
        if (inside > 0.0f)
            inside *= inside;
        else
            inside = 0.0f;
        float scale = 1.0f - inside * 0.5f;
        detail1 *= scale;
        detail2 *= scale;
        detail3 *= scale;
        // Detail noise frequencies and height amplitudes.
    }
    float bumps =
        (noise(m_heightNoiseOffsets[16] + x * 0.002, m_heightNoiseOffsets[17] + y * 0.002) + 1.0f) * 50.0f * detail2;
    bumps +=
        (noise(m_heightNoiseOffsets[14] + x * 0.002, m_heightNoiseOffsets[15] + y * 0.002) + 1.0f) * 50.0f * detail1;
    height += bumps + (noise(m_heightNoiseOffsets[18] + x * 0.01, m_heightNoiseOffsets[19] + y * 0.01) + 1.0f) * 20.0f *
                          detail3;
    if (seaCountry) height = sea::coast(seaColumn, height);
    if (m_livingGeography && m_marketTerritories >= 6 && shownWorld() && height > 0.f) {
        // Relief country (LandRelief.h): ridges, knolls, valleys and tablelands on wild
        // land. Rivers, coasts and the sites of most records keep their own ground; the
        // towns blend it out below (townHeight), roads and Crown works further down.
        const auto country = wollay::landAt(m_generationSeed, x, y, m_compactSettlements, true);
        float calm = bank * away * landShare * relief::smooth((height - 2.f) / 22.f);
        if (square) {
            const int kind = square->kind;
            if (kind != Region::Record::SceneryNone && kind != Region::Record::SceneryForest &&
                kind != Region::Record::SceneryCity && kind != Region::Record::SceneryPeak &&
                kind != Region::Record::SceneryCanyon && kind != Region::Record::SceneryValley &&
                kind != Region::Record::SceneryMountain)
                calm *= relief::smooth((square->shapeDistance(blockX, blockY) - .3f) / .9f);
        }
        if (calm > 0.f) {
            NOVA_GEN_SPAN(DRelief);
            // Never move a city, its surveyed Crown seat or a landmark
            // because country artwork changed in the next unvisited region.
            auto habitat=country.mixWild[0];
            if(!square || (square->kind!=Region::Record::SceneryForest && square->kind!=Region::Record::SceneryNone))
                habitat=wollay::WildForm::None;
            height += calm * relief::lift(m_generationSeed, x, y, height, country.biome, country.edge, habitat);
        }
    }

    if (m_livingGeography && shownWorld()) {
        const auto moon=glade::at(m_generationSeed,x,y);
        if(moon.mix>0)height=glade::relief(moon,x,y,height);
    }
    const float naturalHeight=height;
    if (square && square->kind != Region::Record::SceneryNone) {
        // A lake: a sunken landscape lowers the ground around the record's centre (a noisy disc of the
        // record's radius plus 256 blocks).
        RegionRecord *landscape = nearestRegionRecord((int)square->center[0], (int)square->center[1]);
        // Lake outline warp: independent 0.0025 noise channels displace x/y by up to 100 blocks.
        if (landscape && landscape->height < 0 && square->kind != Region::Record::SceneryRock) {
            float dx = (float)(Fixed(noise(x * 0.0025 + 8432984.0, y * 0.0025 + 90493.0) * 100.0f) - square->center[0] +
                               blockX);
            float dy = (float)(Fixed(noise(x * 0.0025 + 3423.0, y * 0.0025 + 112.0) * 100.0f + y) - square->center[1]);
            float t = (dy * dy + dx * dx) / ((square->radius + 256.0f) * (square->radius + 256.0f));
            if (t > 1.0f)
                t = 1.0f;
            t = 1.0f - t;
            if (t > 0.0f) {
                t *= 1.1f;
                if (t > 1.0f)
                    t = 1.0f;
                height -= (t * 3.0f * t - t * 2.0f * t * t) * landscape->height;
            }
        }
        int kind = square->kind;
        if (kind == Region::Record::SceneryLake) {
            // Lake profile inner radius squared and depth offsets.
            float distance = square->shapeDistance(blockX, blockY);
            if (distance <= 0.25f) {
                float t = 1.0f - distance * 4.0f;
                t *= t;
                height = (1.0f - t) * (square->height - 25.0f) + (square->height - 50.0f) * t;
            } else if (distance < 1.0f) {
                float root = sqrt(distance);
                float t = (root - 0.5f) * 2.0f;
                t = 1.0f - t * t;
                height = (square->height - 25.0f - height) * (t * t) + height;
            }
        }
        if (kind == Region::Record::SceneryCanyon || kind == Region::Record::SceneryValley) {
            float distance = square->shapeDistance(blockX, blockY);
            if (distance <= 0.25f) {
                float t = 1.0f - distance * 4.0f;
                // Canyon/valley profile radius squared, rim rise and centre depth.
                t *= t;
                height = (1.0f - t) * (height + 10.0f) + (height - 30.0f) * t;
            } else if (distance < 1.0f) {
                float root = sqrt(distance);
                float t = (root - 0.5f) * 2.0f;
                t = 1.0f - t * t;
                height = t * t * 10.0f + height;
            }
            if (baseHeight > height)
                height = baseHeight;
        }
        if (kind == Region::Record::SceneryPeak) {
            // Peak height and plateau radius.
            float distance = square->shapeDistance(blockX, blockY);
            if (distance <= 0.1f * 0.1f) {
                height += 150.0f;
            } else if (distance < 1.0f) {
                float root = sqrt(distance);
                float t = (root - 0.1f) / 0.9f;
                t = 1.0f - t * t;
                height = t * t * t * t * 150.0f + height;
            }
        }
    }
    // The survey and live terrain share this calculation. A warped lake
    // can reach the edge of its 2048-block record. Fade into the underlying
    // surface before switching records instead of cutting a straight shore.
    float rim=1.f;
    if(m_livingGeography && square) {
        constexpr int side=BlocksPerSceneryRecord;
        const int u=x%side,v=y%side;
        const int edge=(std::min)({u,v,side-1-u,side-1-v});
        if(edge<200) {
            const float spread=145.f+50.f*noise(x*.012+33.,y*.012+12.);
            rim=relief::smooth(float(edge)/spread);
            if(square->kind==Region::Record::SceneryLake || square->kind==Region::Record::SceneryCanyon ||
               square->kind==Region::Record::SceneryPeak || square->kind==Region::Record::SceneryValley)
                height=naturalHeight+(height-naturalHeight)*rim;
        }
    }
    if (rim<1.f || !square || square->kind == Region::Record::SceneryNone || square->kind == Region::Record::SceneryForest) {
        NOVA_GEN_SPAN(DBiome);
        wollay::Land land = wollay::landAt(m_generationSeed,x,y,m_compactSettlements,m_livingGeography);
        if (land.biome != wollay::Native && height > 0.f) {
            float blend = (std::min)(1.f, land.edge/150.f) * (std::min)(1.f, height/18.f);
            if(square && square->kind!=Region::Record::SceneryNone && square->kind!=Region::Record::SceneryForest)
                blend*=1.f-rim;
            float ripple = noise(x*0.0085+317.0, y*0.0085+742.0);
            if (land.biome == wollay::Swamp)
                height += blend * (-0.38f * height + 3.f*ripple);
            if (land.biome == wollay::Savanna)
                height += blend * (-0.35f * std::fmod(height,9.f) + ripple*2.f);
            if(land.biome==wollay::DeadLands) {
                height+=blend*(12.f*std::fabs(ripple)-5.f);
                if(m_livingGeography) {
                    // Broken shale crests, low pale washes and broad saddles above both
                    // water and the approach roads. The ridges taper toward each pass.
                    const float diagonal=float(wollay::wave(unsigned(x+y*2)+(land.organic?unsigned(m_generationSeed):land.key))) / 512.f;
                    const float bend=float(wollay::wave(unsigned(x*3-y)+(land.organic?unsigned(m_generationSeed):land.key)/7)) / 512.f;
                    const float crest=(std::max)(0.f,1.f-std::abs(diagonal+.17f*bend)*3.7f);
                    const float gully=(std::max)(0.f,1.f-std::abs(diagonal-.56f-.11f*bend)*6.f);
                    const float pass=.40f+.60f*std::abs(bend);
                    const float approach=std::clamp((road-.05f)*1.6f,0.f,1.f);
                    const float bank=std::clamp((river-.08f)*1.8f,0.f,1.f);
                    height+=blend*approach*bank*(crest*crest*(24.f+8.f*ripple)*pass-7.f*gully*gully);
                }
            }
            if (land.biome == wollay::Mushroom)
                height += blend * (4.f + 6.f*ripple);
        }
    }
    // Sea records can be much deeper than the regional lift, especially when
    // a flooded valley becomes an island. Raise a dry core at the map pin.
    if (seaCountry && square && square->kind == Region::Record::SceneryIsland) {
        const float dx = float(blockX - square->center[0]);
        const float dy = float(blockY - square->center[1]);
        const float radius = square->radius * .60f;
        const float d2 = dx * dx + dy * dy;
        if (d2 < radius * radius) {
            const float r = std::sqrt(d2) / radius;
            const float hills = std::clamp(float(noise(x * .009 + 173., y * .009 + 691.)), -1.f, 1.f);
            const float coves = std::clamp(float(noise(x * .021 + 831., y * .021 + 347.)), -1.f, 1.f);
            const float shore = r * (1.f + .20f * hills + .08f * coves);
            const float top = 17.f + 6.f * hills + 2.f * coves - 32.f * relief::smooth(shore / .97f);
            // Leave higher natural land intact and taper the submerged shelf
            // back into the original seabed well inside this record.
            const float weight = 1.f - relief::smooth((r - .80f) * 5.f);
            height += weight * (std::max)(0.f, top - height);
        }
    }
    if (square && square->kind == Region::Record::SceneryCity && !wollay::organic::bareTerrain()) {
        NOVA_GEN_SPAN(DTown);
        height = wollay::townHeight(height, *square, x, y,m_livingGeography);
    }
    height=static_cast<float>(nova::fire(nova::Terrain,height,{this},{{"x",x},{"y",y}}));
    if (wildRelief) {
        float nearRoute=(std::min)(1.f,(std::max)(0.f,(road-.04f)*2.f));
        float waterBank=(std::min)(1.f,(std::max)(0.f,(river-.08f)*1.8f));
        *wildRelief=nearRoute*nearRoute*(3.f-2.f*nearRoute)*waterBank;
    }
    bool royalCrossing=false;
    if (m_hasMarketWard && shownWorld()) {
        NOVA_GEN_SPAN(DCrown);
        auto plan=wollay::crownPlan(m_generationSeed,m_livingGeography);
        const auto column=wollay::crownColumn(plan,x,y);
        royalCrossing=wollay::gorge::builtRoad(column.ground);
        if (column.ground!=wollay::RoadSurface::Wild) {
            // Region metadata is being constructed during unzoned samples.
            // Loaded-zone terrain can also follow nearby public road grades.
            const float grade=float(zone?wollay::crownTravelGrade(*this,plan,x,y):wollay::crownGrade(plan,x,y));
            // Surveyed roads lie close to the ground, so their verge only needs to
            // reach as far as the cut or fill is deep (12..160 blocks).
            const float shoulder=wollay::crownsurvey::endedRadials(plan)
                ?std::clamp(12.f+1.5f*std::abs(height-grade),16.f,float(wollay::CrownShoulder)):float(wollay::CrownShoulder);
            float t=float(column.edge)/(m_livingGeography?shoulder:16);
            if (m_livingGeography) t=std::clamp(t,0.f,1.f);
            if (m_livingGeography) t=t*t*(3.f-2.f*t);
            height=grade+(height-grade)*t;
            if (wildRelief) *wildRelief*=t;
        }
        const int edge=wollay::pilgrimEdge(plan,wollay::crownLocal(plan,x,y));
        height=wollay::pilgrimApproach(plan,x,y,edge,height);
        if (wildRelief && edge<84) *wildRelief*=std::clamp((edge-12.f)/72.f,0.f,1.f);
    }
    if(sampleGorge && m_marketTerritories>=4 && square && square->kind==Region::Record::SceneryCanyon &&
       !wollay::crownCivicGround(x,y)) {
        const auto ridge=wollay::gorge::plan(m_generationSeed,int(square->center[0]),int(square->center[1]));
        const auto cut=wollay::gorge::section(ridge,x,y,height,road*.5f,river,royalCrossing);
        height-=float(cut.deck?cut.lip:cut.drop);
    }
    return height;
}

// Colors open ground with five noise layers and a vertical shade, blending towards rock in heat, snow in cold and burnt rock in firelands.
plasma::Vector<3, float> World::groundColor(int x, int y, int z, Zone *zone)
// Ground shade channel offsets/frequencies and RGB noise amplitude.
{
    NOVA_GEN_SPAN(DGroundColor);
    float shade = ((noise(y * 0.1 + 98984.0, z * 0.4 + 8437.0) + noise(x * 0.1, z * 0.4)) * 0.5f + 1.0f) * 0.5f;
    float red = noise(m_groundColorNoiseOffsets[4] + x * 0.01, m_groundColorNoiseOffsets[5] + y * 0.01) * 20.0f;
    // Ground base and shade palette.
    float green = noise(m_groundColorNoiseOffsets[6] + x * 0.01, m_groundColorNoiseOffsets[7] + y * 0.01) * 20.0f;
    // Procedural RGB palette and brightness coefficients for this surface.
    float blue = noise(m_groundColorNoiseOffsets[8] + x * 0.01, m_groundColorNoiseOffsets[9] + y * 0.01) * 20.0f;
    plasma::Vector<3, float> light = plasma::Vector<3, float>(60.0f, 60.0f, 0.0f) * shade;
    float baseRed =
        noise(m_groundColorNoiseOffsets[0] + x * 0.01, m_groundColorNoiseOffsets[1] + y * 0.01) * 20.0f + 180.0f;
    float baseGreen =
        noise(m_groundColorNoiseOffsets[2] + x * 0.01, m_groundColorNoiseOffsets[3] + y * 0.01) * 20.0f + 100.0f;
    plasma::Vector<3, float> color = clampColor(light + plasma::Vector<3, float>(baseRed, baseGreen, 60.0f) +
                                                plasma::Vector<3, float>(red, green, blue));
    float temperature = terrainTemperature(x, y, zone);
    if (temperature > 0.75f) {
        float t = (temperature - 0.75f) * 4.0f;
        if (t < 0.0f)
            temperature = 0.0f; // the code clamps the wrong variable (t is positive here anyway)
        color = rockColor(x, y, z, zone) * t * 0.9f + color * (1.0f - t);
    }
    if (temperature < 0.2f) {
        float t = 1.0f - temperature * 4.0f;
        color = (snowColor(x, y) + rockColor(x, y, z, zone)) * (t * 0.5f) + color * (1.0f - t);
    }
    Field *field = getField(x, y, zone);
    float firelands = field ? field->firelands : blendedFirelands(x, y);
    if (firelands > 0.0f)
        color = rockColor(x, y, z, zone) * firelands + color * (1.0f - firelands);
    return color;
}

namespace {
enum {
    JewelryEquipChanceDenominator = 10
};
enum {
    WarriorWeaponLoadoutCount = 3
};
}

// Dresses and arms a spawn: vendors get clothes and fixed multipliers; other creatures lose their
// weapons and armour, and get the weapons and abilities of their race or, for humanoids, of a
// random class, and armour matching the weapon. Unless keepMultipliers, the race sets the stat
// multipliers, and a tinted enemy is made stronger and gets a random special ability and summons.
// The items' levels are the spawn's, their modifiers random.
void World::equip(Spawn *spawn, bool keepMultipliers)
{
    if (spawn->appearance.appearanceFlags & (1 << AppearanceFlagClassMaster))
        return;
    if (spawn->classType == ClassArchaeologist || spawn->classType == ClassInnkeeper ||
        spawn->classType == ClassItemVendor || spawn->classType == ClassWeaponVendor ||
        spawn->classType == ClassArmorVendor || spawn->classType == ClassAnalyzer || spawn->classType == ClassSmith ||
        spawn->classType == ClassCarpenter || spawn->classType == ClassTailor || spawn->classType == ClassAdapter) {
        // Clothes; the archaeologist's chest piece is a random one of five (both arms are spelled out: the
        // code repeats the stores in each).
        if (spawn->classType == ClassArchaeologist) {
            spawn->equipment.chest.category = ItemCategoryChest;
            spawn->equipment.chest.id = 0;
            spawn->equipment.chest.material = ItemMaterialClothing;
            spawn->equipment.chest.id = rand() % 5 + 2;
        } else {
            spawn->equipment.chest.category = ItemCategoryChest;
            spawn->equipment.chest.id = 0;
            spawn->equipment.chest.material = ItemMaterialClothing;
        }
        spawn->multipliers.damage = 0.1f;
        spawn->multipliers.attackSpeed = 0.3f;
        spawn->multipliers.armor = 10.0f;
        spawn->multipliers.resistance = 10.0f;
        return;
    }

    spawn->equipment.weaponLeft.category = ItemCategoryNone;
    spawn->equipment.weaponLeft.id = WeaponSword;
    spawn->equipment.weaponRight.category = ItemCategoryNone;
    spawn->equipment.weaponRight.id = WeaponSword;
    spawn->equipment.shoulder.category = ItemCategoryNone;
    spawn->equipment.shoulder.id = 0;
    spawn->equipment.chest.category = ItemCategoryNone;
    spawn->equipment.chest.id = 0;
    spawn->equipment.feet.category = ItemCategoryNone;
    spawn->equipment.feet.id = 0;
    spawn->equipment.hands.category = ItemCategoryNone;
    spawn->equipment.hands.id = 0;
    spawn->equipment.neck.category = ItemCategoryNone;
    spawn->equipment.neck.id = 0;

    if (!(spawn->appearance.appearanceFlags & ((1 << AppearanceFlagHandAttacks) | (1 << AppearanceFlagBiteAttack)))) {
        if (spawn->hostilityType == HostilityAttackableObject) {
        } else if (spawn->race == RaceRuneGiant) {
            spawn->equipment.weaponLeft.category = ItemCategoryNone;
            spawn->equipment.weaponLeft.id = WeaponSword;
            spawn->equipment.weaponRight.category = ItemCategoryNone;
            spawn->equipment.weaponRight.id = WeaponSword;
        } else if (spawn->race == RaceLich) {
            spawn->specialSkills.push_back(AbilitySummon);
            spawn->summonAppearanceMode = SummonSelectedRace;
            spawn->summonRaces.push_back(RaceSkeleton);
            spawn->summonRaces.push_back(RaceZombie);
        } else if (spawn->race == RaceTroll || spawn->race == RaceYeti || spawn->race == RaceOgre) {
            if (spawn->race == RaceTroll || spawn->race == RaceYeti) {
                spawn->specialSkills.push_back(AbilityQuake);
                spawn->specialSkills.push_back(Ability93);
            }
            spawn->equipment.weaponRight.category = ItemCategoryWeapon;
            spawn->equipment.weaponRight.id = WeaponGreatmace;
            spawn->equipment.weaponRight.material = ItemMaterialWood;
            spawn->equipment.weaponLeft.category = ItemCategoryNone;
            spawn->equipment.weaponLeft.id = WeaponSword;
        } else if (spawn->race == RaceCyclops) {
            spawn->specialSkills.push_back(AbilityCyclone);
            spawn->specialSkills.push_back(Ability93);
            spawn->equipment.weaponRight.category = ItemCategoryWeapon;
            spawn->equipment.weaponRight.id = WeaponFist;
            spawn->equipment.weaponRight.material = ItemMaterialIron;
            spawn->equipment.weaponLeft.category = ItemCategoryWeapon;
            spawn->equipment.weaponLeft.id = WeaponFist;
            spawn->equipment.weaponLeft.material = ItemMaterialIron;
        } else if (spawn->race == RaceDarkTroll) {
            spawn->specialSkills.push_back(AbilityCyclone);
            spawn->specialSkills.push_back(Ability93);
            spawn->specialSkills.push_back(AbilityQuake);
            spawn->equipment.weaponRight.category = ItemCategoryWeapon;
            spawn->equipment.weaponRight.id = WeaponMace;
            spawn->equipment.weaponRight.material = ItemMaterialBone;
            spawn->equipment.weaponLeft.category = ItemCategoryWeapon;
            spawn->equipment.weaponLeft.id = WeaponMace;
            spawn->equipment.weaponLeft.material = ItemMaterialBone;
        } else if (spawn->race == RaceDjinn) {
            spawn->specialSkills.push_back(AbilityExplosion);
            spawn->equipment.weaponRight.category = ItemCategoryWeapon;
            spawn->equipment.weaponRight.id = WeaponBracelet;
            spawn->equipment.weaponRight.material = ItemMaterialGold;
            spawn->equipment.weaponLeft.category = ItemCategoryWeapon;
            spawn->equipment.weaponLeft.id = WeaponBracelet;
            spawn->equipment.weaponLeft.material = ItemMaterialGold;
        } else if (spawn->race == RaceMinotaur) {
            spawn->equipment.weaponRight.category = ItemCategoryWeapon;
            spawn->equipment.weaponRight.id = WeaponSword;
            spawn->equipment.weaponRight.material = ItemMaterialIron;
            spawn->equipment.weaponLeft.category = ItemCategoryWeapon;
            spawn->equipment.weaponLeft.id = WeaponSword;
            spawn->equipment.weaponLeft.material = ItemMaterialIron;
        } else if (spawn->race == RaceRockling || spawn->race == RaceGolem || spawn->race == RaceSnowGolem ||
                   spawn->race == RaceEmberGolem) {
        } else if (spawn->race == RaceWitch || spawn->race == RaceWizard) {
            spawn->specialSkills.push_back(AbilityFireRay);
            spawn->specialization = Specialization2;
            spawn->equipment.weaponRight.category = ItemCategoryWeapon;
            spawn->equipment.weaponRight.id = rand() % 2 + WeaponStaff;
            spawn->equipment.weaponRight.material = ItemMaterialWood;
            spawn->equipment.weaponLeft.category = ItemCategoryNone;
            spawn->equipment.weaponLeft.id = WeaponSword;
        } else {
            spawn->classType = rand() % (ClassRogue - ClassWarrior + 1) + ClassWarrior;
            if (spawn->race == RaceVampire)
                spawn->classType = ClassRogue;
            switch (spawn->classType) {
            case ClassWarrior:
                spawn->specialization = rand() % 2;
                switch (rand() % WarriorWeaponLoadoutCount) {
                case 0:
                    // A two-handed weapon.
                    spawn->equipment.weaponRight.category = ItemCategoryWeapon;
                    spawn->equipment.weaponRight.id =
                        rand() % (WeaponGreatmace - WeaponGreatsword + 1) + WeaponGreatsword;
                    spawn->equipment.weaponRight.material = ItemMaterialIron;
                    spawn->equipment.weaponLeft.category = ItemCategoryNone;
                    spawn->equipment.weaponLeft.id = WeaponSword;
                    break;
                case 1:
                    // Two one-handed weapons.
                    spawn->equipment.weaponRight.category = ItemCategoryWeapon;
                    spawn->equipment.weaponRight.id = rand() % (WeaponMace - WeaponSword + 1);
                    spawn->equipment.weaponRight.material = ItemMaterialIron;
                    spawn->equipment.weaponLeft.category = ItemCategoryWeapon;
                    spawn->equipment.weaponLeft.id = rand() % (WeaponMace - WeaponSword + 1);
                    spawn->equipment.weaponLeft.material = ItemMaterialIron;
                    break;
                case 2:
                    // A one-handed weapon and a shield.
                    spawn->equipment.weaponRight.category = ItemCategoryWeapon;
                    spawn->equipment.weaponRight.id = rand() % (WeaponMace - WeaponSword + 1);
                    spawn->equipment.weaponRight.material = ItemMaterialIron;
                    spawn->equipment.weaponLeft.category = ItemCategoryWeapon;
                    spawn->equipment.weaponLeft.id = WeaponShield;
                    spawn->equipment.weaponLeft.material = ItemMaterialIron;
                    break;
                }
                break;
            case ClassRanger:
                spawn->specialization = rand() % 2;
                spawn->equipment.weaponRight.category = ItemCategoryWeapon;
                spawn->equipment.weaponRight.id = rand() % (WeaponBoomerang - WeaponBow + 1) + WeaponBow;
                spawn->equipment.weaponRight.material = ItemMaterialWood;
                break;
            case ClassMage:
                spawn->specialization = rand() % 2;
                switch (rand() % 3) {
                case 0:
                    spawn->equipment.weaponRight.category = ItemCategoryWeapon;
                    spawn->equipment.weaponRight.id = WeaponStaff;
                    spawn->equipment.weaponRight.material = ItemMaterialWood;
                    spawn->equipment.weaponLeft.category = ItemCategoryNone;
                    spawn->equipment.weaponLeft.id = WeaponSword;
                    break;
                case 1:
                    spawn->equipment.weaponRight.category = ItemCategoryWeapon;
                    spawn->equipment.weaponRight.id = WeaponWand;
                    spawn->equipment.weaponRight.material = ItemMaterialWood;
                    spawn->equipment.weaponLeft.category = ItemCategoryNone;
                    spawn->equipment.weaponLeft.id = WeaponSword;
                    break;
                case 2:
                    spawn->equipment.weaponRight.category = ItemCategoryWeapon;
                    spawn->equipment.weaponRight.id = WeaponBracelet;
                    spawn->equipment.weaponRight.material = ItemMaterialGold;
                    spawn->equipment.weaponLeft.category = ItemCategoryWeapon;
                    spawn->equipment.weaponLeft.id = WeaponBracelet;
                    spawn->equipment.weaponLeft.material = ItemMaterialGold;
                    break;
                }
                break;
            case ClassRogue:
                spawn->specialization = rand() % 2;
                spawn->equipment.weaponRight.category = ItemCategoryWeapon;
                spawn->equipment.weaponRight.id = rand() % (WeaponLongsword - WeaponDagger + 1) + WeaponDagger;
                spawn->equipment.weaponRight.material = ItemMaterialIron;
                if (spawn->equipment.weaponRight.id == WeaponLongsword) {
                    spawn->equipment.weaponLeft.category = ItemCategoryNone;
                    spawn->equipment.weaponLeft.id = WeaponSword;
                    spawn->equipment.weaponLeft.material = 0;
                } else {
                    // The same weapon in the other hand.
                    spawn->equipment.weaponLeft.category = ItemCategoryWeapon;
                    spawn->equipment.weaponLeft.id = spawn->equipment.weaponRight.id;
                    spawn->equipment.weaponLeft.material = ItemMaterialIron;
                }
                break;
            }

            if (!(spawn->appearance.appearanceFlags & (1 << AppearanceFlagUnarmored))) {
                // Armour of the weapon's kind: cloth for magic weapons, linen for ranged ones, cotton for daggers,
                // fists and longswords.
                int material = ItemMaterialIron;
                if (spawn->equipment.weaponRight.id == WeaponStaff || spawn->equipment.weaponRight.id == WeaponWand ||
                    spawn->equipment.weaponRight.id == WeaponBracelet)
                    material = ItemMaterialSilk;
                else if (spawn->equipment.weaponRight.id == WeaponBow ||
                         spawn->equipment.weaponRight.id == WeaponCrossbow ||
                         spawn->equipment.weaponRight.id == WeaponBoomerang)
                    material = ItemMaterialLinen;
                else if (spawn->equipment.weaponRight.id == WeaponDagger ||
                         spawn->equipment.weaponRight.id == WeaponFist ||
                         spawn->equipment.weaponRight.id == WeaponLongsword)
                    material = ItemMaterialCotton;
                spawn->equipment.chest.category = ItemCategoryChest;
                spawn->equipment.chest.level = spawn->level;
                spawn->equipment.chest.material = material;
                if (rand() % 2) {
                    spawn->equipment.shoulder.category = ItemCategoryShoulder;
                    spawn->equipment.shoulder.level = spawn->level;
                    spawn->equipment.shoulder.material = material;
                }
                if (rand() % 2) {
                    spawn->equipment.hands.category = ItemCategoryHands;
                    spawn->equipment.hands.level = spawn->level;
                    spawn->equipment.hands.material = material;
                }
                if (rand() % 2) {
                    spawn->equipment.feet.category = ItemCategoryFeet;
                    spawn->equipment.feet.level = spawn->level;
                    spawn->equipment.feet.material = material;
                }
                if (rand() % JewelryEquipChanceDenominator == 0) {
                    spawn->equipment.neck.category = ItemCategoryNeck;
                    spawn->equipment.neck.level = spawn->level;
                    spawn->equipment.neck.material = rand() % 2 ? ItemMaterialGold : ItemMaterialSilver;
                }
                if (rand() % 10 == 0) {
                    spawn->equipment.ringRight.category = ItemCategoryRing;
                    spawn->equipment.ringRight.level = spawn->level;
                    spawn->equipment.ringRight.material = rand() % 2 ? ItemMaterialGold : ItemMaterialSilver;
                }
                if (rand() % 10 == 0) {
                    spawn->equipment.ringLeft.category = ItemCategoryRing;
                    spawn->equipment.ringLeft.level = spawn->level;
                    spawn->equipment.ringLeft.material = rand() % 2 ? ItemMaterialGold : ItemMaterialSilver;
                }
            }
        }
    } else {
        // Creatures that attack with their hands or bite carry no weapons.
        spawn->equipment.weaponRight.category = ItemCategoryNone;
        spawn->equipment.weaponRight.id = WeaponSword;
        spawn->equipment.weaponLeft.category = ItemCategoryNone;
        spawn->equipment.weaponLeft.id = WeaponSword;
    }
    spawn->equipment.weaponRight.level = spawn->level;
    spawn->equipment.weaponLeft.level = spawn->level;

    if (!keepMultipliers) {
        Creature::StatMultipliers &multipliers = spawn->multipliers;
        switch (spawn->race) {
        case RaceSeaCrab:
        case RaceDragon:
        case RaceCinderHart:
        case RaceMireOracle:
        case RaceTroll:
        case RaceDarkTroll:
        case RaceGolem:
        case RaceEmberGolem:
        case RaceSnowGolem:
        case RaceYeti:
        case RaceCyclops:
        case RaceMammoth:
        case RaceRuneGiant:
            multipliers.hp = 2500.0f;
            multipliers.damage = 6.0f;
            multipliers.armor = 5.0f;
            multipliers.resistance = 5.0f;
            if (spawn->equipment.weaponRight.isTwoHanded())
                multipliers.attackSpeed = 0.75f;
            else
                multipliers.attackSpeed = 0.5f;
            break;
        case RaceSaurian:
            multipliers.attackSpeed = 0.5f;
            multipliers.hp = 2500.0f;
            multipliers.damage = 6.0f;
            multipliers.armor = 10.0f;
            multipliers.resistance = 10.0f;
            break;
        case RaceLich:
            multipliers.hp = 2500.0f;
            multipliers.damage = 5.0f;
            multipliers.armor = 4.0f;
            multipliers.resistance = 5.0f;
            break;
        case RaceImp:
            multipliers.hp = 1000.0f;
            multipliers.damage = 2.0f;
            multipliers.armor = 3.0f;
            multipliers.resistance = 3.0f;
            break;
        case RaceSpitter:
            spawn->classType = ClassMage;
            spawn->specialization = SpecializationWater;
            break;
        case RaceOgre:
        case RaceMinotaur:
            multipliers.hp = 250.0f;
            multipliers.armor = 3.0f;
            multipliers.resistance = 3.0f;
            spawn->specialSkills.push_back(AbilityCyclone);
            break;
        case RaceRockling:
        case RaceBiter:
            multipliers.attackSpeed *= 0.5f;
            multipliers.hp = 250.0f;
            multipliers.damage = 3.0f;
            multipliers.armor = 3.0f;
            multipliers.resistance = 3.0f;
            break;
        case RaceDjinn:
            multipliers.hp = 250.0f;
            multipliers.armor = 3.0f;
            multipliers.resistance = 3.0f;
            spawn->specialSkills.push_back(AbilitySummon);
            break;
        case RaceSkullBull:
            multipliers.hp = 250.0f;
            multipliers.damage = 2.0f;
            spawn->specialSkills.push_back(AbilityHornCharge);
            multipliers.armor = 3.0f;
            multipliers.resistance = 3.0f;
            break;
        case RaceSkeleton:
        case RaceWerewolf:
        case RaceVampire:
            multipliers.hp = 400.0f;
            multipliers.damage = 1.5f;
            multipliers.armor = 3.0f;
            multipliers.resistance = 3.0f;
            spawn->specialSkills.push_back(Ability93);
            break;
        case RaceTurtle:
            multipliers.hp = 200.0f;
            multipliers.damage = 0.5f;
            multipliers.armor = 3.0f;
            multipliers.resistance = 3.0f;
            break;
        }

        if (spawn->appearance.appearanceFlags & (1 << AppearanceFlagTinted)) {
            multipliers.hp *= 15.0f;
            if (multipliers.hp > 10000.0f)
                multipliers.hp = 10000.0f;
            multipliers.damage *= 3.0f;
            multipliers.attackSpeed *= 0.75f;
            multipliers.armor += 2.0f;
            multipliers.resistance += 2.0f;
            std::vector<int> abilities;
            abilities.push_back(AbilitySummon);
            abilities.push_back(Ability93);
            abilities.push_back(AbilityCyclone);
            abilities.push_back(AbilityLava);
            abilities.push_back(AbilityExplosion);
            spawn->specialSkills.push_back(abilities[rand() % abilities.size()]);
            spawn->summonAppearanceMode = rand() % SummonAppearanceModeCount;
            spawn->summonRaces.push_back(RaceSkeleton);
            spawn->summonRaces.push_back(RaceZombie);
        }
    }

    spawn->equipment.weaponLeft.modifier = rand();
    spawn->equipment.weaponRight.modifier = rand();
    spawn->equipment.shoulder.modifier = rand();
    spawn->equipment.chest.modifier = rand();
    spawn->equipment.hands.modifier = rand();
    spawn->equipment.feet.modifier = rand();
}

// Returns the column's humidity, or its blended value when unloaded.
float World::terrainHumidity(int x, int y, Zone *zone)
{
    Field *field = getField(x, y, zone);
    if (field)
        return field->humidity;
    return blendedHumidity(x, y);
}

// Returns the column's temperature, or its blended value when unloaded.
float World::terrainTemperature(int x, int y, Zone *zone)
{
    Field *field = getField(x, y, zone);
    if (field)
        return field->temperature;
    return blendedTemperature(x, y);
}

namespace {
enum {
    ShopStockCountRange = 3
};
// 2.2.9 (the player: "a lvl 1 provisioner selling level 60 bombs and recipes"): in revision-7 worlds an
// Alpha vendor's shelf keeps only goods within a small window around the keeper's own level
// (two under to four over) and at most `cap` of them, so a small shop carries a few things it can
// sell. Every rand() draw still happens in its old order; only what reaches the shelf changes.
struct ShopBand {
    bool on=false; int low=1,high=1,cap=0,shown=0;
    ShopBand(const World &w,const Spawn *s,int limit) {
        on=w.m_livingGeography && w.m_marketTerritories>=7;
        const int level=(std::max)(1,int(s->level));
        low=(std::max)(1,level-2);high=level+4;cap=limit;
    }
    bool take(int level) {
        if(!on) return true;
        if(level<low || level>high || shown>=cap) return false;
        ++shown;return true;
    }
};
}

// Stocks an armour vendor like fillWeaponShop: for each of 30 level steps, one to three pieces
// drawn from every armour piece of the four materials (the shoulder piece listed twice for the
// cloth materials, as in randomItem), an amulet and a ring. The release also calls this
// vendor-stock operation fillArmorShop.
void World::fillArmorShop(Spawn *spawn, int x, int y)
{
    ShopBand band(*this,spawn,8);
    for (int step = 0; step < 30; step++) {
        int minimum = (int)levelFromBonus((float)step / 30.0f);
        int maximum = (int)levelFromBonus(((float)step + 0.99999f) / 30.0f);
        int level = rand() % (maximum - minimum + 1) + minimum;
        if (level < 1)
            level = 1;
        if (step == 0)
            level = 1;

        std::vector<Item> items;
        Item item;
        item.level = level;
        item.material = ItemMaterialIron;
        item.flags = (1 << ItemFlagAdapted);
        item.category = ItemCategoryShoulder;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryChest;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryHands;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryFeet;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.material = ItemMaterialSilk;
        item.category = ItemCategoryShoulder;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryShoulder;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryChest;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryHands;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryFeet;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.material = ItemMaterialLinen;
        item.category = ItemCategoryShoulder;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryShoulder;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryChest;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryHands;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryFeet;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.material = ItemMaterialCotton;
        item.category = ItemCategoryShoulder;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryShoulder;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryChest;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryHands;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryFeet;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryNeck;
        item.material = rand() % 2 ? ItemMaterialGold : ItemMaterialSilver;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.category = ItemCategoryRing;
        item.material = rand() % 2 ? ItemMaterialGold : ItemMaterialSilver;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);

        int count = rand() % ShopStockCountRange + 1;
        for (int i = 0; i < count; i++) {
            if (items.empty())
                break;
            int index = rand() % items.size();
            if (band.take(items[index].level)) spawn->inventory.add(items[index]);
            items.erase(items.begin() + index);
        }
    }
}

namespace {
enum {
    LampRarityStockChanceScale = 10
};
enum {
    ShopPetFoodChoiceCount = 6
};
enum {
    ShopFormulaCountRange = 3
};
enum {
    RarityFirstUpgradeChanceDenominator = 100
};
enum {
    RaritySecondUpgradeChanceDenominator = 1000
};
enum {
    RarityThirdUpgradeChanceDenominator = 10000
};
}

// Stocks an item vendor like fillWeaponShop's level steps: the first step adds a glass flask, a
// lamp (and rarer lamps by chance), the two special items and one pet's food; every step adds up
// to two formulas of a weapon or armour piece and, half the time, a bomb. The release also calls
// this operation fillGeneralShop.
void World::fillGeneralShop(Spawn *spawn, int x, int y)
{
    ShopBand formulas(*this,spawn,4),bombs(*this,spawn,3);
    for (int step = 0; step < 30; step++) {
        int minimum = (int)levelFromBonus((float)step / 30.0f);
        int maximum = (int)levelFromBonus(((float)step + 0.99999f) / 30.0f);
        int level = rand() % (maximum - minimum + 1) + minimum;
        if (level < 1)
            level = 1;
        if (step == 0) {
            level = 1;
            Item item;
            item.category = ItemCategoryMaterial;
            item.id = MaterialItemFlask;
            item.material = ItemMaterialGlass;
            item.level = level;
            spawn->inventory.add(item, 0);
            item.category = ItemCategoryLamp;
            item.id = LampLamp;
            item.material = ItemMaterialIron;
            item.level = level;
            spawn->inventory.add(item, 0);
            for (int rarity = 1; rarity < ItemRarityYellow + 1; rarity++) {
                if (rand() % (rarity * LampRarityStockChanceScale) == 0) {
                    item.category = ItemCategoryLamp;
                    item.id = LampLamp;
                    item.material = ItemMaterialIron;
                    item.level = level;
                    item.rarity = rarity;
                    spawn->inventory.add(item, 0);
                }
            }
            item.rarity = ItemRarityWhite;
            item.material = ItemMaterialWood;
            item.category = ItemCategorySpecial;
            item.id = SpecialItemHangGlider;
            spawn->inventory.add(item, 0);
            item.id = legacy::OathItem;
            spawn->inventory.add(item, 0);
            item.id = wollay::CampKit;
            spawn->inventory.add(item, 0);
            item.id = wollay::ReedPipe;
            spawn->inventory.add(item, 0);
            item.id = angling::ReedRod;
            spawn->inventory.add(item, 0);
            Item bait;
            bait.category=ItemCategoryMaterial; bait.id=angling::GlowPaste; bait.level=3;
            spawn->inventory.add(bait,0);
            bait.id=MaterialItemFiber;
            spawn->inventory.add(bait,0);
            item.id = SpecialItemBoat;
            item.material = ItemMaterialWood;
            spawn->inventory.add(item, 0);
            for (int kind=0;kind<5;++kind) {
                Item head;
                head.category = ItemCategoryHeadgear;
                head.id = (unsigned char)kind;
                spawn->inventory.add(head,0);
            }
            // Food for one of the pets.
            item.category = ItemCategoryPetFood;
            item.material = 0;
            item.level = level;
            switch (rand() % ShopPetFoodChoiceCount) {
            case 0:
                item.id = RaceSheep;
                break;
            case 1:
                item.id = RaceBunny;
                break;
            case 2:
                item.id = RaceCollie;
                break;
            case 3:
                item.id = RaceTerrier;
                break;
            case 4:
                item.id = RaceCat;
                break;
            case 5:
                item.id = RaceMole;
                break;
            }
            // 2.2.8: in new worlds (revision 7) pet food is sold only at the stable. The draw
            // above still happens, so the rest of the shelf keeps its sequence.
            if (!(m_livingGeography && m_marketTerritories >= 7)) {
                spawn->inventory.add(item, 0);
                item.id = RaceShepherdDog;
                spawn->inventory.add(item, 0);
                item.id = (wollay::landHash(m_generationSeed,x,y) & 1)
                        ? RaceMammothCalf : RaceLumenMoth;
                spawn->inventory.add(item, 0);
            }
        }
        int count = rand() % ShopFormulaCountRange;
        for (int i = 0; i < count; i++) {
            int rarity = rand() % 2;
            if (rand() % RarityFirstUpgradeChanceDenominator == 0)
                rarity++;
            if (rand() % RaritySecondUpgradeChanceDenominator == 0)
                rarity++;
            if (rand() % RarityThirdUpgradeChanceDenominator == 0)
                rarity++;
            if (rarity > ItemRarityYellow)
                rarity = ItemRarityYellow;
            Item formula;
            formula = rand() % 2 ? randomWeapon(level, rarity, -1) : randomArmor(level, rarity, -1);
            formula.formulaCategory = formula.category;
            formula.category = ItemCategoryFormula;
            if (formulas.take(level)) spawn->inventory.add(formula, 0);
        }
        if (rand() % 2) {
            Item bomb;
            bomb.category = ItemCategoryConsumable;
            bomb.id = ConsumableBomb;
            bomb.level = level;
            if (bombs.take(level)) spawn->inventory.add(bomb, 0);
        }
    }
}

// Gives a creature one tab of ten random items for its level and quality (the dungeons' wall
// creatures).
void World::fillInventory(Inventory *inventory, int level, int quality)
{
    inventory->m_inventoryTabs.clear();
    inventory->m_inventoryTabs.resize(1);
    inventory->m_inventoryTabs[InventoryTabEquipment].resize(10);
    for (int i = 0; i < (int)inventory->m_inventoryTabs[InventoryTabEquipment].size(); i++) {
        inventory->m_inventoryTabs[InventoryTabEquipment][i].quantity = 1;
        inventory->m_inventoryTabs[InventoryTabEquipment][i].item = randomInventoryItem(level, quality);
    }
}

// Stocks a weapon vendor : for each of 30 level steps, one to three weapons drawn from a list of
// every kind at a level of that step, each of its own random rarity. The zone coordinates are not
// used; the release calls it fillWeaponShop.
void World::fillWeaponShop(Spawn *spawn, int x, int y)
{
    ShopBand band(*this,spawn,8);
    for (int step = 0; step < 30; step++) {
        int minimum = (int)levelFromBonus((float)step / 30.0f);
        int maximum = (int)levelFromBonus(((float)step + 0.99999f) / 30.0f);
        int level = rand() % (maximum - minimum + 1) + minimum;
        if (level < 1)
            level = 1;
        if (step == 0)
            level = 1;

        std::vector<Item> items;
        Item item;
        item.level = level;
        item.material = ItemMaterialIron;
        item.flags = (1 << ItemFlagAdapted);
        item.category = ItemCategoryWeapon;
        item.id = rand() % (WeaponMace - WeaponSword + 1);
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.material = ItemMaterialIron;
        item.id = rand() % (WeaponGreatmace - WeaponGreatsword + 1) + WeaponGreatsword;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.id = WeaponShield;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.id = WeaponDagger;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.id = WeaponLongsword;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.id = WeaponFist;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.material = ItemMaterialWood;
        item.id = WeaponBow;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        // The crossbow is drawn but never appended: the boomerang overwrites it.
        item.id = WeaponCrossbow;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        item.id = WeaponBoomerang;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.id = WeaponStaff;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.id = WeaponWand;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);
        item.id = WeaponBracelet;
        item.material = rand() % 2 ? ItemMaterialGold : ItemMaterialSilver;
        item.rarity = randomRarity(ItemRarityWhite, false);
        item.modifier = rand();
        items.push_back(item);

        int count = rand() % ShopStockCountRange + 1;
        for (int i = 0; i < count; i++) {
            if (items.empty())
                break;
            int index = rand() % items.size();
            if (band.take(items[index].level)) spawn->inventory.add(items[index]);
            items.erase(items.begin() + index);
        }
    }
    smith_stock::commonRack(spawn->inventory);
}

plasma::Vector<2, int> World::findNearestRegion(int x, int y)
{
    int minX = (x - BlocksPerRegion) / BlocksPerRegion;
    int minY = (y - BlocksPerRegion) / BlocksPerRegion;
    int maxX = (x + BlocksPerRegion) / BlocksPerRegion;
    int maxY = (y + BlocksPerRegion) / BlocksPerRegion;
    plasma::Vector<2, float> offset = landscapeOffset(x, y);
    int positionX = (int)(x + offset[0]);
    int positionY = (int)(y + offset[1]);
    plasma::Vector<2, int> region(-1, -1);
    RegionRecord *nearest = 0;
    int nearestDistance = 0;
    for (; minX <= maxX; minX++) {
        for (int j = minY; j <= maxY; j++) {
            RegionRecord *record = getRegionRecord(minX, j);
            if (!record)
                continue;
            int distance = (int)distanceSquared(record->column, positionX, positionY);
            if (!nearest || distance < nearestDistance) {
                nearest = record;
                nearestDistance = distance;
                region = plasma::Vector<2, int>(minX, j);
            }
        }
    }
    return region;
}

Region *World::regionAtColumn(int x, int y)
{
    int minX = (x - BlocksPerRegion) / BlocksPerRegion;
    int minY = (y - BlocksPerRegion) / BlocksPerRegion;
    int maxX = (x + BlocksPerRegion) / BlocksPerRegion;
    int maxY = (y + BlocksPerRegion) / BlocksPerRegion;
    plasma::Vector<2, float> offset = landscapeOffset(x, y);
    int positionX = (int)(x + offset[0]);
    int positionY = (int)(y + offset[1]);
    Region *region = 0;
    RegionRecord *nearest = 0;
    int nearestDistance = 0;
    for (; minX <= maxX; minX++) {
        for (int j = minY; j <= maxY; j++) {
            RegionRecord *record = getRegionRecord(minX, j);
            if (!record)
                continue;
            int distance = (int)distanceSquared(record->column, positionX, positionY);
            if (!nearest || distance < nearestDistance) {
                region = m_regions[minX][j];
                nearest = record;
                nearestDistance = distance;
            }
        }
    }
    return region;
}

// The box of a marker's voxels whose lowest corner is (x, y, z); defined after the zone generator.
bool markerBounds(Sprite *sprite, int x, int y, int z, int rotation, plasma::Vector<3, int> *low,
                  plasma::Vector<3, int> *high);

// Fits an object to the box of a sprite's marker voxels: centred on the box across, standing on
// its bottom, as large as the box (turned once when the box is deeper than wide), and turned on.
// False unless (x, y, z) is the box's corner, so each marker yields one object.
static bool objectFromVoxels(Sprite *sprite, const plasma::Vector<3, int> &origin, int rotation, int x, int y, int z,
                             Zone::Object *object)
{
    plasma::Vector<3, int> low;
    plasma::Vector<3, int> high;
    if (!markerBounds(sprite, x, y, z, rotation, &low, &high))
        return false;
    plasma::Vector<3, Fixed> center = plasma::Vector<3, Fixed>(low + high) * Fixed(0.5);
    object->position[0] = center[0];
    object->position[1] = center[1];
    object->position[2] = Fixed(low[2]);
    object->position += plasma::Vector<3, Fixed>(origin);
    int width = high[0] - low[0];
    int depth = high[1] - low[1];
    if (width > depth) {
        object->rotation = 0;
        object->size = plasma::Vector<3, float>((float)width, (float)depth, (float)(high[2] - low[2]));
    } else {
        object->rotation = 1;
        object->size = plasma::Vector<3, float>((float)depth, (float)width, (float)(high[2] - low[2]));
    }
    object->active = StaticObjectActive;
    return true;
}

void World::fillInteriorBox(int x, int y, int z, const plasma::Vector<3, int> &size,
                            const plasma::Vector<3, unsigned char> &color, Zone *zone)
{
    for (int i = 0; i < size[0]; i++) {
        for (int j = 0; j < size[1]; j++) {
            for (int k = size[2] - 1; k >= 0; k--) {
                int bx = x + i;
                int by = y + j;
                int bz = z + k;
                setBlock(bx, by, bz, Block(color, BlockBuilding | (1 << BlockFlagInterior)), zone);
            }
        }
    }
}

// BuildRock's sibling with a gentler outline: a noisy elliptic cylinder of radii 2 * sizeX and 2 *
// sizeY around (x, y), up to about z + sizeZ plus noise times sizeZ. The top block gets the
// terrain's surface block; below it the ground colour turns into rockColor's stone over 20 blocks
// starting 8 blocks above the column's base, all of type ground. Unlike buildRock, any submerged
// block in the shape (water too) prevents it.
void World::buildArch(int x, int y, int z, int sizeX, int sizeY, int sizeZ, Zone *zone)
{
    NOVA_GEN_SPAN(DRocks);
    for (int bx = x - sizeX * 2; bx <= x + sizeX * 2; bx++) {
        for (int by = y - sizeY * 2; by <= y + sizeY * 2; by++) {
            Field *field = getField(bx, by, zone);
            if (!field)
                continue;
            // Rock/arch outline noise: independent channels deform the section and roughen its stone.
            int bottom = field->m_baseZ;
            // |noise| <= 1: outside this margin the outline test can never pass (exact skip).
            if (std::fabs((float)(bx - x) / sizeX) > 1.401f || std::fabs((float)(by - y) / sizeY) > 1.401f)
                continue;
            for (int bz = (int)(noise(bx * 0.01 + 4394.0, by * 0.01 + 8974.0) * sizeZ + (z + sizeZ)); bz >= bottom;
                 // Arch outline noise frequency (distinct from the documented stone transition rate).
                 bz--) {
                // The block test has no side effects and is far cheaper than the two outline noises.
                if (!(getBlock(bx, by, bz, zone).type & (1 << BlockFlagUnderwater)))
                    continue;
                float u = noise(by * 0.05, bz * 0.05) * 0.4f + (float)(bx - x) / sizeX;
                float v = noise(bx * 0.05 + 4374.0, bz * 0.05 + 9898.0) * 0.4f + (float)(by - y) / sizeY;
                if (u * u + v * v <= 1.0f)
                    return;
            }
        }
    }
    for (int bx = x - sizeX * 2; bx <= x + sizeX * 2; bx++) {
        for (int by = y - sizeY * 2; by <= y + sizeY * 2; by++) {
            int top = (int)(noise(bx * 0.01 + 4394.0, by * 0.01 + 8974.0) * sizeZ + (z + sizeZ));
            Field *field = getField(bx, by, zone);
            if (!field)
                continue;
            // |noise| <= 1: no voxel of this column can fall inside the outline (exact skip).
            if (std::fabs((float)(bx - x) / sizeX) > 1.501f || std::fabs((float)(by - y) / sizeY) > 1.501f)
                continue;
            int bottom = field->m_baseZ;
            for (int bz = top; bz >= bottom; bz--) {
                const Block &block = getBlock(bx, by, bz, zone);
                int type = block.blockType();
                if ((type == BlockAir || type == BlockWater || type == BlockGrass || type == BlockSand ||
                     type == BlockGround) &&
                    !block.isInterior()) {
                    float u = noise(by * 0.05, bz * 0.02) * 0.5f + (float)(bx - x) / sizeX;
                    float v = noise(bx * 0.05 + 4374.0, bz * 0.02 + 9898.0) * 0.5f + (float)(by - y) / sizeY;
                    if (u * u + v * v <= 1.0f) {
                        Block rock;
                        if (bz == top) {
                            rock = terrainBlock(bx, by, bz, terrainHumidity(bx, by, zone),
                                                terrainTemperature(bx, by, zone), zone);
                        } else {
                            float stone = (bz - bottom - 8) * 0.05f;
                            if (stone < 0.0f)
                                stone = 0.0f;
                            else if (stone > 1.0f)
                                stone = 1.0f;
                            rock.color =
                                groundColor(bx, by, bz, zone) * (1.0f - stone) + rockColor(bx, by, bz, zone) * stone;
                            rock.type = BlockGround;
                        }
                        setBlock(bx, by, bz, rock, zone);
                    }
                }
            }
        }
    }
}

// A rock: a noisy elliptic cylinder of radii 2 * sizeX and 2 * sizeY around (x, y), from the
// ground up to about z + sizeZ, which replaces air, water, grass, sand and ground (not interiors):
// the top block gets the terrain's surface block, the rest stone of rockColor's colour. Nothing is
// built where the shape meets a submerged block that is not water.
void World::buildRock(int x, int y, int z, int sizeX, int sizeY, int sizeZ, Zone *zone)
{
    NOVA_GEN_SPAN(DRocks);
    for (int bx = x - sizeX * 2; bx <= x + sizeX * 2; bx++) {
        for (int by = y - sizeY * 2; by <= y + sizeY * 2; by++) {
            Field *field = getField(bx, by, zone);
            if (!field)
                continue;
            // Rock/arch outline noise: independent channels deform the section and roughen its stone.
            int bottom = field->m_baseZ;
            // |noise| <= 1: outside this margin the outline test can never pass (exact skip).
            if (std::fabs((float)(bx - x) / sizeX) > 1.001f + 10.0f / sizeX ||
                std::fabs((float)(by - y) / sizeY) > 1.001f + 10.0f / sizeY)
                continue;
            for (int bz = (int)(noise(bx * 0.01 + 4394.0, by * 0.01 + 8974.0) * 20.0f + (z + sizeZ)); bz >= bottom;
                 bz--) {
                // The block tests have no side effects and are far cheaper than the outline noises.
                const Block &here = getBlock(bx, by, bz, zone);
                if (here.blockType() == BlockWater || !(here.type & (1 << BlockFlagUnderwater)))
                    continue;
                float u = noise(by * 0.05, bz * 0.05) * (10.0f / sizeX) + (float)(bx - x) / sizeX;
                float v = noise(bx * 0.05 + 4374.0, bz * 0.05 + 9898.0) * (10.0f / sizeY) + (float)(by - y) / sizeY;
                if (u * u + v * v <= 1.0f)
                    return;
            }
        }
    }
    for (int bx = x - sizeX * 2; bx <= x + sizeX * 2; bx++) {
        for (int by = y - sizeY * 2; by <= y + sizeY * 2; by++) {
            int top = (int)(noise(bx * 0.01 + 4394.0, by * 0.01 + 8974.0) * 20.0f + (z + sizeZ));
            Field *field = getField(bx, by, zone);
            if (!field)
                continue;
            // |noise| <= 1: no voxel of this column can fall inside the outline (exact skip).
            if (std::fabs((float)(bx - x) / sizeX) > 1.001f + 10.0f / sizeX ||
                std::fabs((float)(by - y) / sizeY) > 1.001f + 10.0f / sizeY)
                continue;
            int bottom = field->m_baseZ;
            for (int bz = top; bz >= bottom; bz--) {
                const Block &block = getBlock(bx, by, bz, zone);
                int type = block.blockType();
                if ((type == BlockAir || type == BlockWater || type == BlockGrass || type == BlockSand ||
                     type == BlockGround) &&
                    !block.isInterior()) {
                    float u = noise(by * 0.05, bz * 0.05) * (10.0f / sizeX) + (float)(bx - x) / sizeX;
                    float v = noise(bx * 0.05 + 4374.0, bz * 0.05 + 9898.0) * (10.0f / sizeY) + (float)(by - y) / sizeY;
                    if (u * u + v * v <= 1.0f) {
                        Block rock;
                        if (bz == top) {
                            rock = terrainBlock(bx, by, bz, terrainHumidity(bx, by, zone),
                                                terrainTemperature(bx, by, zone), zone);
                        } else {
                            rock.color = rockColor(bx, by, bz, zone);
                            rock.type = BlockBuilding;
                        }
                        setBlock(bx, by, bz, rock, zone);
                    }
                }
            }
        }
    }
}

namespace {
enum {
    DungeonRoomLayoutCount = 3
};
enum {
    DungeonCorridorLayoutCount = 3
};
enum {
    RaisedRoomPlatformChanceDenominator = 3
};
enum {
    RaisedDungeonColumnChanceDenominator = 6
};
enum {
    RaisedDungeonColumnHeightRange = 3
};
enum {
    WetDungeonEntranceScorePenalty = 100
};
enum {
    TempleEntranceDepthBias = 50
};
enum {
    DungeonSpikeTrapChanceDenominator = 40
};
enum {
    DungeonSpikeTrapPhasePeriod = 4000
};
enum {
    DungeonCeilingPlantChanceDenominator = 3
};
enum {
    DungeonWallFurnishingChanceDenominator = 8
};
enum {
    ChestInventoryTabCount = 5
};
enum {
    ShelfRareLootChanceDenominator = 6
};
enum {
    ShelfCommonLootChoiceCount = 4
};
enum {
    ShelfIngredientChoiceCount = 6
};
enum {
    GuardPotionCountRange = 4
};
enum {
    SpiralStairPhaseMask = 7
};
enum {
    PatrolLeaderMinimumRoomArea = 6
};
enum {
    PatrolFollowerCountRange = 3
};
enum {
    WallCobwebChanceDenominator = 3
};
enum {
    WallFurnishingMinimumLateralOffset = 3
};
enum {
    WallFurnishingLateralRange = 4
};
}

// Lays out the dungeon of a region cell in a zone: rooms on a 3 x 3 x 3 grid of 7-block steps
// joined by corridors (one of five layouts by variant), carved into a 22 x 22 x 22 Dungeon, then
// built as blocks at (x, y) with doors, lamps, traps, chests and the creatures that guard it.
void World::generateDungeon(Zone *zone, Region *region, int x, int y, int variant, bool large)
{
    std::vector<Dungeon::Style> styles;
    std::vector<int> races;
    int dungeonRarity = zone->cell.rarity;
    int level = zone->cell.level;
    switch (variant) {
    default: {
        races.push_back(RaceOrcMale);
        races.push_back(RaceOrcFemale);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceOgre);
        style.followerRaces.push_back(RaceCollie);
        styles.push_back(style);
        break;
    }
    case Region::Record::DungeonPyramid: {
        races.push_back(RaceHorus);
        races.push_back(RaceAnubis);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceSkeleton);
        style.guardRaces.push_back(RaceDjinn);
        style.followerRaces.push_back(RaceMosquito);
        style.followerRaces.push_back(RaceCat);
        styles.push_back(style);
        break;
    }
    case Region::Record::DungeonPalace: {
        races.push_back(RaceHumanMale);
        races.push_back(RaceHumanFemale);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceHumanMale);
        style.guardRaces.push_back(RaceHumanFemale);
        style.followerRaces.push_back(RaceCollie);
        styles.push_back(style);
        break;
    }
    case Region::Record::DungeonRuins:
    case Region::Record::DungeonCatacombs: {
        races.push_back(RaceUndeadMale);
        races.push_back(RaceUndeadFemale);
        {
            Dungeon::Style style;
            style.guardRaces.push_back(RaceUndeadMale);
            style.guardRaces.push_back(RaceUndeadFemale);
            style.followerRaces.push_back(RaceZombie);
            styles.push_back(style);
        }
        switch (rand() % DungeonRoomLayoutCount) {
        case 0: {
            Dungeon::Style style;
            style.guardRaces.push_back(RaceVampire);
            styles.push_back(style);
            break;
        }
        case 1: {
            Dungeon::Style style;
            style.guardRaces.push_back(RaceWerewolf);
            styles.push_back(style);
            break;
        }
        case 2: {
            Dungeon::Style style;
            style.guardRaces.push_back(RaceSkeleton);
            styles.push_back(style);
            break;
        }
        }
        break;
    }
    }

    // The 3 x 3 x 3 room grid: each room gets a random offset and size.
    plasma::Vector<3, int> entranceCell(0, 0, 0);
    Dungeon::Room rooms[3][3][3];
    for (int rx = 0; rx < 3; rx++) {
        for (int ry = 0; ry < 3; ry++) {
            // Dungeon room lattice: random size and cell offsets for each room before corridor linking.
            for (int rz = 0; rz < 3; rz++) {
                // The original draws z, y, x in that order for both vectors.
                rooms[rx][ry][rz].size = plasma::Vector<3, int>(rand() % 3 - 1, rand() % 3 - 1, rand() % 3);
                rooms[rx][ry][rz].offset = plasma::Vector<3, int>(rand() % 2, rand() % 2, rand() % 3 - 1);
            }
        }
    }
    // Which rooms exist and the corridors between them; the first link starts at the entrance room.
    std::list<Dungeon::Link> links;
    if (large) {
        rooms[1][1][1].used = true;
        rooms[1][2][1].used = true;
        rooms[0][1][1].used = true;
        rooms[2][1][1].used = true;
        rooms[0][0][1].used = true;
        rooms[2][0][1].used = true;
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 1, 1), plasma::Vector<3, int>(1, 2, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 1, 1), plasma::Vector<3, int>(0, 1, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 1, 1), plasma::Vector<3, int>(2, 1, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 1), plasma::Vector<3, int>(0, 0, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 1, 1), plasma::Vector<3, int>(2, 0, 1)));
    } else if (variant == Region::Record::DungeonTemple || variant == Region::Record::DungeonPyramid) {
        rand();
        rooms[1][1][2].used = true;
        rooms[1][1][2].noPatrol = true;
        rooms[1][1][2].fixedSize = true;
        rooms[1][2][1].used = true;
        rooms[2][2][1].used = true;
        rooms[2][1][1].used = true;
        rooms[2][0][1].used = true;
        rooms[0][2][1].used = true;
        rooms[0][1][1].used = rand() % 2 == 0;
        rooms[0][0][0].used = true;
        rooms[0][1][0].used = true;
        rooms[0][2][0].used = rand() % 2 == 0;
        rooms[1][1][0].used = true;
        rooms[1][1][0].guard = true;
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 1, 2), plasma::Vector<3, int>(1, 2, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 2, 1), plasma::Vector<3, int>(0, 2, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 2, 1), plasma::Vector<3, int>(2, 2, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 2, 1), plasma::Vector<3, int>(0, 1, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 2, 1), plasma::Vector<3, int>(2, 1, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 1, 1), plasma::Vector<3, int>(2, 0, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 0, 1), plasma::Vector<3, int>(0, 0, 0)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 0, 0), plasma::Vector<3, int>(0, 1, 0)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 0), plasma::Vector<3, int>(0, 2, 0)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 0), plasma::Vector<3, int>(1, 1, 0)));
    } else if (variant == Region::Record::DungeonCatacombs) {
        rand();
        rooms[1][0][2].used = true;
        rooms[1][2][1].used = true;
        rooms[2][2][1].used = true;
        rooms[2][1][1].used = true;
        rooms[2][0][1].used = true;
        rooms[0][2][1].used = true;
        rooms[0][1][1].used = rand() % 2 == 0;
        rooms[0][0][0].used = true;
        rooms[0][1][0].used = true;
        rooms[0][2][0].used = rand() % 2 == 0;
        rooms[1][1][0].used = true;
        rooms[1][1][0].guard = true;
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 0, 2), plasma::Vector<3, int>(1, 2, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 2, 1), plasma::Vector<3, int>(0, 2, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 2, 1), plasma::Vector<3, int>(2, 2, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 2, 1), plasma::Vector<3, int>(0, 1, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 2, 1), plasma::Vector<3, int>(2, 1, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 1, 1), plasma::Vector<3, int>(2, 0, 1)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 0, 1), plasma::Vector<3, int>(0, 0, 0)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 0, 0), plasma::Vector<3, int>(0, 1, 0)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 0), plasma::Vector<3, int>(0, 2, 0)));
        links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 0), plasma::Vector<3, int>(1, 1, 0)));
    } else {
        rooms[1][0][1].used = true;
        switch (rand() % DungeonCorridorLayoutCount) {
        case 1:
            rooms[2][0][1].used = rand() % 2 == 0;
            rooms[1][1][1].used = true;
            rooms[0][1][1].used = true;
            rooms[0][0][1].used = rand() % 2 == 0;
            rooms[0][2][1].used = true;
            rooms[1][2][1].used = true;
            rooms[2][2][1].used = true;
            rooms[2][2][1].guard = true;
            rooms[2][1][1].used = rand() % 2 == 0;
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 0, 1), plasma::Vector<3, int>(1, 1, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 0, 1), plasma::Vector<3, int>(2, 0, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 1, 1), plasma::Vector<3, int>(0, 1, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 1), plasma::Vector<3, int>(0, 0, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 1), plasma::Vector<3, int>(0, 2, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 2, 1), plasma::Vector<3, int>(1, 2, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 2, 1), plasma::Vector<3, int>(2, 2, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 2, 1), plasma::Vector<3, int>(2, 1, 1)));
            break;
        case 2:
            rooms[2][0][1].used = rand() % 2 == 0;
            rooms[0][0][1].used = true;
            rooms[0][1][1].used = true;
            rooms[0][2][1].used = rand() % 2 == 0;
            rooms[1][1][1].used = true;
            rooms[2][1][1].used = true;
            rooms[2][2][1].used = rand() % 2 == 0;
            rooms[1][2][1].used = true;
            rooms[1][2][1].guard = true;
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 0, 1), plasma::Vector<3, int>(0, 0, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 0, 1), plasma::Vector<3, int>(2, 0, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 0, 1), plasma::Vector<3, int>(2, 1, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 0, 1), plasma::Vector<3, int>(0, 1, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 1), plasma::Vector<3, int>(1, 1, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 1), plasma::Vector<3, int>(0, 2, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 1, 1), plasma::Vector<3, int>(1, 2, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 1, 1), plasma::Vector<3, int>(2, 1, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 1, 1), plasma::Vector<3, int>(2, 2, 1)));
            break;
        default:
            rooms[2][0][1].used = rand() % 2 == 0;
            rooms[0][0][1].used = true;
            rooms[0][1][1].used = true;
            rooms[0][2][1].used = rand() % 2 == 0;
            rooms[1][1][1].used = true;
            rooms[1][2][1].used = rand() % 2 == 0;
            rooms[2][1][1].used = true;
            rooms[2][2][1].used = true;
            rooms[2][2][1].guard = true;
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 0, 1), plasma::Vector<3, int>(0, 0, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 0, 1), plasma::Vector<3, int>(2, 0, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 0, 1), plasma::Vector<3, int>(0, 1, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 1), plasma::Vector<3, int>(1, 1, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(0, 1, 1), plasma::Vector<3, int>(0, 2, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 1, 1), plasma::Vector<3, int>(1, 2, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(1, 1, 1), plasma::Vector<3, int>(2, 1, 1)));
            links.push_back(Dungeon::Link(plasma::Vector<3, int>(2, 1, 1), plasma::Vector<3, int>(2, 2, 1)));
            break;
        }
    }

    // Carve the rooms and the corridors into the cell box.
    Dungeon dungeon(22, 22, 22);
    for (int rx = 0; rx < 21; rx += 7) {
        for (int ry = 0; ry < 21; ry += 7) {
            for (int rz = 0; rz < 21; rz += 7) {
                Dungeon::Room &room = rooms[rx / 7][ry / 7][rz / 7];
                if (!room.used)
                    continue;
                if (room.fixedSize) {
                    room.offset = plasma::Vector<3, int>(0, 0, 0);
                    room.size = plasma::Vector<3, float>(0.0f, 0.0f, 1.0f);
                    // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                }
                // Object layout: per-axis dimensions and placement offsets for this model.
                plasma::Vector<3, int> position = plasma::Vector<3, int>(rx + 2, ry + 2, rz + 3) + room.offset;
                plasma::Vector<3, int> size = plasma::Vector<3, int>(3, 3, 1) + room.size;
                dungeon.addRoom(position, size,
                                !room.fixedSize && !room.guard && rand() % RaisedRoomPlatformChanceDenominator == 0);
                if (room.guard)
                    dungeon.cell(position[0] + size[0] / 2, position[1] + size[1] / 2, position[2] + size[2] / 2)
                        .flags |= (1 << DungeonCellFlagGuard);
            }
        }
    }
    for (std::list<Dungeon::Link>::iterator it = links.begin(); it != links.end(); ++it) {
        Dungeon::Room &from = rooms[it->from[0]][it->from[1]][it->from[2]];
        Dungeon::Room &to = rooms[it->to[0]][it->to[1]][it->to[2]];
        if (!from.used || !to.used)
            // Object layout: per-axis dimensions and placement offsets for this model.
            continue;
        // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
        plasma::Vector<3, int> toSize = plasma::Vector<3, int>(3, 3, 1) + to.size;
        // Object layout: per-axis dimensions and placement offsets for this model.
        plasma::Vector<3, int> toPosition =
            plasma::Vector<3, int>(it->to[0] * 7 + 2, it->to[1] * 7 + 2, it->to[2] * 7 + 3) + to.offset;
        plasma::Vector<3, int> fromSize = plasma::Vector<3, int>(3, 3, 1) + from.size;
        // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
        plasma::Vector<3, int> fromPosition =
            plasma::Vector<3, int>(it->from[0] * 7 + 2, it->from[1] * 7 + 2, it->from[2] * 7 + 3) + from.offset;
        dungeon.connect(fromPosition, fromSize, toPosition, toSize);
    }
    // The entrance: in the first link's room.
    Dungeon::Link &first = links.front();
    Dungeon::Room entrance = rooms[first.from[0]][first.from[1]][first.from[2]];
    // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
    dungeon
        .cell(first.from[0] * 7 + 2 + entrance.offset[0], first.from[1] * 7 + 1 + entrance.offset[1],
              first.from[2] * 7 + 3 + entrance.offset[2])
        .kind = DungeonCellEntrance;
    int rotation = rand() % 4;
    dungeon.m_rotation = rotation;
    dungeon.m_reflectY = rand() % 2 == 0;
    bool palace = variant == Region::Record::DungeonPalace;

    // Dungeon roof/wall/floor palette by variant.
    // Block colours and lighting by variant.
    // The original draws b, g, r in that order for every colour of this function.
    plasma::Vector<3, unsigned char> roofColor(rand() % 50 + 20, rand() % 50 + 20, rand() % 50 + 20);
    int brightness = rand() % 50;
    if (variant == Region::Record::DungeonPalace)
        brightness = rand() % 50 + 100;
    plasma::Vector<3, unsigned char> wallColor(rand() % 50 + 50 + brightness, rand() % 50 + 50 + brightness,
                                               rand() % 50 + 50 + brightness);
    plasma::Vector<3, unsigned char> floorColor(rand() % 50 + 50 + brightness, rand() % 50 + 50 + brightness,
                                                rand() % 50 + 50 + brightness);
    // The id of the category 18 items on shelves (0, or 1 in caves). Dungeon plant light palette.
    int shelfItemId = CandleItemCandle;
    // The light of the green glowing plants.
    plasma::Vector<3, float> plantColor(0.6f, 0.5f, 0.1f);
    // How rough the dungeon's stone fills are.
    float roughness = 0.005f;
    switch (variant) {
    case Region::Record::DungeonRuins:
    case Region::Record::DungeonCatacombs:
        // Procedural RGB palette and brightness coefficients for this surface.
        shelfItemId = CandleItemUndead;
        plantColor = plasma::Vector<3, float>(0.0f, 0.5f, 0.1f);
        wallColor = plasma::Vector<3, unsigned char>(rand() % 20 + 50, rand() % 50 + 50, rand() % 50 + 50);
        floorColor = plasma::Vector<3, unsigned char>(rand() % 20 + 50, rand() % 50 + 50, rand() % 50 + 50);
        roughness = 0.0015f;
        break;
    case Region::Record::DungeonTemple:
        wallColor = plasma::Vector<3, unsigned char>(rand() % 50 + 100, rand() % 50 + 80, rand() % 50 + 20);
        floorColor = plasma::Vector<3, unsigned char>(rand() % 50 + 100, rand() % 50 + 80, rand() % 50 + 20);
        roughness = 0.0025f;
        break;
    case Region::Record::DungeonPyramid:
        wallColor = plasma::Vector<3, unsigned char>(255, 210, 130);
        floorColor = plasma::Vector<3, unsigned char>(200, 180, 80);
        break;
    }

    // The stair sprite, and steps of 2..4 cells above the floor of some columns in the stone layouts.
    Sprite *stairs;
    switch (variant) {
    case Region::Record::DungeonTemple:
        stairs = m_spriteManager.sprite(SpriteTempleArc);
        break;
    case Region::Record::DungeonPyramid:
        stairs = m_spriteManager.sprite(SpriteTempleArc);
        break;
    default:
        stairs = m_spriteManager.sprite(SpriteCastleArc);
        break;
    }
    if (variant == Region::Record::DungeonCastle || variant == Region::Record::DungeonPalace ||
        variant == Region::Record::DungeonRuins || variant == Region::Record::DungeonCatacombs) {
        for (int cx = 0; cx < dungeon.sizeX(); cx++) {
            for (int cy = 0; cy < dungeon.sizeY(); cy++) {
                int height = 1;
                if (variant != Region::Record::DungeonCatacombs && rand() % RaisedDungeonColumnChanceDenominator == 0)
                    height = rand() % RaisedDungeonColumnHeightRange + 2;
                for (int cz = dungeon.m_sizeZ - 1; cz >= 0; cz--) {
                    if (dungeon.cell(cx, cy, cz).kind != DungeonCellEntrance &&
                        dungeon.cell(cx, cy, cz).kind != DungeonCellEmpty) {
                        int top = cz + height;
                        if (dungeon.m_sizeZ - 1 < top)
                            top = dungeon.m_sizeZ - 1;
                        for (int cz2 = cz + 1; cz2 <= top; cz2++)
                            dungeon.cell(cx, cy, cz2).kind = DungeonCellStairColumn;
                        break;
                    }
                }
            }
        }
    }

    // Try the four rotations: keep the one whose entrance lies lowest under the ground, preferring dry
    // ground.
    int bestRotation = -1;
    bool bestWet = false;
    int bestDepth;
    for (int attempt = 0; attempt < 4; attempt++) {
        rotation = (rotation + 1) % 4;
        dungeon.m_rotation = rotation;
        plasma::Vector<2, int> entranceColumn(0, 0);
        int entranceZ = 0;
        int width = dungeon.sizeX();
        for (int cz = dungeon.m_sizeZ - 1; cz >= 0; cz--) {
            for (int cx = 0; cx < width; cx++) {
                int depth = dungeon.sizeY();
                for (int cy = 0; cy < depth; cy++) {
                    if (dungeon.cell(cx, cy, cz).kind == DungeonCellEntrance) {
                        entranceColumn = plasma::Vector<2, int>(cx, cy);
                        entranceZ = cz;
                    }
                }
            }
        }
        int offsetX = entranceColumn[0] * 10;
        // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
        int offsetY = entranceColumn[1] * 10;
        Field *column = getField(x + 5 + offsetX, y + 5 + offsetY, zone);
        if (!column)
            return;
        // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
        int ground = column->m_baseZ + column->m_size;
        while (!(getBlock(x + 5 + offsetX, y + 5 + offsetY, ground, zone).type & BlockTypeMask))
            ground--;
        ground++;
        bool wet = false;
        for (int i = 0; i < 10; i++) {
            for (int j = 0; j < 10; j++) {
                // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                for (int k = 0; k < 10; k++) {
                    int type = getBlock(x + offsetX + i, y + offsetY + j, ground - 5 + k, zone).type & ~BlockFlagMask;
                    if (type == BlockWater || type == BlockWet)
                        wet = true;
                }
            }
        }
        int depth = ground + (wet ? WetDungeonEntranceScorePenalty : 0) - entranceZ * 10;
        if (bestRotation < 0 || depth < bestDepth) {
            bestDepth = depth;
            bestRotation = rotation;
            entranceCell = plasma::Vector<3, int>(entranceColumn[0], entranceColumn[1], entranceZ);
            bestWet = wet;
        }
    }
    if (variant == Region::Record::DungeonTemple || variant == Region::Record::DungeonPyramid)
        bestDepth += TempleEntranceDepthBias;
    if (bestWet)
        bestDepth -= 100;
    if (entranceCell[2] * 10 + bestDepth < 0)
        bestDepth = -(entranceCell[2] * 10);
    if (bestRotation < 0)
        bestRotation = 0;
    // Random carpet and border palette.
    dungeon.m_rotation = bestRotation;
    plasma::Vector<3, unsigned char> carpetColor(rand() % 180 + 50, rand() % 180 + 50, rand() % 180 + 50);
    plasma::Vector<3, unsigned char> carpetBorderColor(rand() % 180 + 50, rand() % 180 + 50, rand() % 180 + 50);
    switch (variant) {
    case Region::Record::DungeonCastle:
    case Region::Record::DungeonPalace:
        // A draw whose result is not used.
        rand();
        break;
    }

    // Build each column of cells as blocks, 10 x 10 blocks per cell, from the top down.
    for (int cx = 0; cx < dungeon.sizeX(); cx++) {
        for (int cy = 0; cy < dungeon.sizeY(); cy++) {
            int baseX = x + cx * 10;
            int baseY = y + cy * 10;
            bool started = false;
            int topDepth = 0;
            Field *column = getField(baseX, baseY, zone);
            int lowest = column->m_baseZ + column->m_size;
            for (int i = 0; i < 10; i++) {
                for (int j = 0; j < 10; j++) {
                    Field *field = getField(baseX + i, baseY + j, zone);
                    int top = field->m_baseZ + field->m_size;
                    if (top < lowest)
                        lowest = top;
                }
            }
            bool aboveEntrance = false;
            for (int cz = dungeon.m_sizeZ - 1; cz >= 0; cz--) {
                int type = dungeon.cell(cx, cy, cz).kind;
                if (type == DungeonCellEmpty)
                    continue;
                if (!started) {
                    topDepth = bestDepth + (cz + 1) * 10;
                    if (type == DungeonCellEntrance)
                        topDepth -= 10;
                }
                if (type == DungeonCellEntrance) {
                    aboveEntrance = true;
                    // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                } else {
                    if (!started && bestDepth + cz * 10 + 5 > lowest) {
                        // The top cell reaches above the ground: walls around it. Dungeon layout: cell-relative shell,
                        // battlement, roof and stepped temple profile.
                        if (variant == Region::Record::DungeonCatacombs) {
                            fillBox(baseX, baseY, bestDepth + cz * 10 + 11, plasma::Vector<3, int>(10, 10, 3),
                                    wallColor, 0.0f, zone, 0);
                        } else if (variant == Region::Record::DungeonCastle ||
                                   variant == Region::Record::DungeonPalace ||
                                   variant == Region::Record::DungeonRuins) {
                            // Battlements on the open sides.
                            if (dungeon.isFlat(cx - 1, cy, cz) && dungeon.isFlat(cx - 1, cy, cz + 1)) {
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                int top = bestDepth + (cz + 1) * 10;
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                fillBox(baseX - 3, baseY - 3, top, plasma::Vector<3, int>(2, 16, 3), wallColor, 0.0f,
                                        zone, 0);
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                for (int k = 0, by = baseY - 2; k < 8; k++, by += 2) {
                                    int above = getBlock(baseX - 3, by, top + 3, zone).type & ~BlockFlagMask;
                                    // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                    if (above == BlockAir || above == BlockWater)
                                        // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                        setBlock(
                                            baseX - 3, by, top + 3,
                                            Block(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior)),
                                            zone);
                                    fillBox(baseX - 3, by - 1, top + 3, plasma::Vector<3, int>(1, 1, 1), wallColor,
                                            0.0f, zone, 0);
                                }
                            }
                            if (dungeon.isFlat(cx + 1, cy, cz) && dungeon.isFlat(cx + 1, cy, cz + 1)) {
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                int top = bestDepth + (cz + 1) * 10;
                                fillBox(x + (cx + 1) * 10 + 1, baseY - 3, top, plasma::Vector<3, int>(2, 16, 3),
                                        wallColor, 0.0f, zone, 0);
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                int bx = x + (cx + 1) * 10 + 2;
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                for (int k = 0, by = baseY - 1; k < 8; k++, by += 2) {
                                    int above = getBlock(bx, by, top + 3, zone).type & ~BlockFlagMask;
                                    // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                    if (above == BlockAir || above == BlockWater)
                                        // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                        setBlock(
                                            bx, by, top + 3,
                                            Block(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior)),
                                            zone);
                                    fillBox(bx, by - 1, top + 3, plasma::Vector<3, int>(1, 1, 1), wallColor, 0.0f, zone,
                                            0);
                                }
                            }
                            if (dungeon.isFlat(cx, cy - 1, cz) && dungeon.isFlat(cx, cy - 1, cz + 1)) {
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                int top = bestDepth + (cz + 1) * 10;
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                fillBox(baseX - 3, baseY - 3, top, plasma::Vector<3, int>(16, 2, 3), wallColor, 0.0f,
                                        zone, 0);
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                for (int k = 0, bx = baseX - 2; k < 8; k++, bx += 2) {
                                    int above = getBlock(bx, baseY - 3, top + 3, zone).type & ~BlockFlagMask;
                                    // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                    if (above == BlockAir || above == BlockWater)
                                        // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                        setBlock(
                                            bx, baseY - 3, top + 3,
                                            Block(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior)),
                                            zone);
                                    fillBox(bx - 1, baseY - 3, top + 3, plasma::Vector<3, int>(1, 1, 1), wallColor,
                                            0.0f, zone, 0);
                                }
                            }
                            if (dungeon.isFlat(cx, cy + 1, cz) && dungeon.isFlat(cx, cy + 1, cz + 1)) {
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                int top = bestDepth + (cz + 1) * 10;
                                fillBox(baseX - 3, y + (cy + 1) * 10 + 1, top, plasma::Vector<3, int>(16, 2, 3),
                                        wallColor, 0.0f, zone, 0);
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                int by = y + (cy + 1) * 10 + 2;
                                for (int k = 0, bx = baseX - 1; k < 8; k++, bx += 2) {
                                    int above = getBlock(bx, by, top + 3, zone).type & ~BlockFlagMask;
                                    if (above == BlockAir || above == BlockWater)
                                        // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                        setBlock(
                                            bx, by, top + 3,
                                            Block(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior)),
                                            zone);
                                    fillBox(bx - 1, by, top + 3, plasma::Vector<3, int>(1, 1, 1), wallColor, 0.0f, zone,
                                            0);
                                }
                            }
                            // A palace's free-standing cell gets a stepped roof. Dungeon layout: cell-relative shell,
                            // battlement, roof and stepped temple profile.
                            if (palace && dungeon.isFlat(cx - 1, cy, cz) && dungeon.isFlat(cx + 1, cy, cz) &&
                                dungeon.isFlat(cx, cy - 1, cz) && dungeon.isFlat(cx, cy + 1, cz)) {
                                // Object layout: per-axis dimensions and placement offsets for this model.
                                fillBox(baseX - 2, baseY - 2, bestDepth + (cz + 1) * 10,
                                        plasma::Vector<3, int>(14, 14, 4), roofColor, 0.0f, zone, 0);
                                for (int size = 14, z = bestDepth + cz * 10 + 14, bx = baseX - 2, by = baseY - 2;
                                     size > 0; size -= 2, z += 2, bx++, by++)
                                    fillBox(bx, by, z, plasma::Vector<3, int>(size, size, 2), roofColor, 0.0f, zone, 0);
                            }
                            // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                            if (dungeon.isFlat(cx - 1, cy, cz) && dungeon.isFlat(cx + 1, cy, cz) &&
                                dungeon.isFlat(cx, cy - 1, cz) && dungeon.isFlat(cx, cy + 1, cz)) {
                                // The ground height at the cell's centre (not used further).
                                Field *center = getField(baseX + 5, baseY + 5, zone);
                                if (center) {
                                    int ground = center->m_size + center->m_baseZ;
                                    // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                    while (true) {
                                        int type = getBlock(baseX + 5, baseY + 5, ground, zone).type & ~BlockFlagMask;
                                        if (type != BlockAir && type != BlockWater)
                                            break;
                                        ground--;
                                    }
                                }
                            }
                        }
                        // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                    }
                    // The cell's shell.
                    fillBox(baseX - 2, baseY - 2, bestDepth + cz * 10 - 2, plasma::Vector<3, int>(14, 14, 14),
                            wallColor, roughness, zone, 0);
                }
                started = true;
            }
            if (started || variant == Region::Record::DungeonTemple || variant == Region::Record::DungeonPyramid) {
                Field *field = getField(baseX, baseY, zone);
                if (field) {
                    // The lowest column base around the cell. Dungeon layout: cell-relative shell, battlement, roof
                    // and stepped temple profile.
                    int bottom = field->m_baseZ;
                    for (int i = -2; i < 12; i++) {
                        for (int j = -2; j < 12; j++) {
                            Field *neighbour = getField(baseX + i, baseY + j, zone);
                            if (neighbour && neighbour->m_baseZ < bottom)
                                bottom = neighbour->m_baseZ;
                        }
                    }
                    // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                    if (variant == Region::Record::DungeonCastle || variant == Region::Record::DungeonPalace ||
                        variant == Region::Record::DungeonCatacombs || variant == Region::Record::DungeonRuins) {
                        // The foundation below the top cell.
                        fillBox(baseX - 2, baseY - 2, bottom, plasma::Vector<3, int>(14, 14, topDepth - bottom),
                                wallColor, roughness, zone, aboveEntrance ? (1 << BlockFlagUnderwater) : 0);
                    } else if (variant == Region::Record::DungeonTemple) {
                        // A stepped temple: each ring around the centre one cell lower.
                        plasma::Vector<2, int> center(dungeon.sizeX() / 2 - 1, dungeon.sizeY() / 2 - 1);
                        int distanceX = abs(cx - center[0]);
                        int distanceY = abs(cy - center[1]);
                        int distance = distanceX > distanceY ? distanceX : distanceY;
                        int step = dungeon.sizeX() / 2 - distance - 1;
                        if (cx == center[0] && cy == center[1])
                            // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                            step--;
                        int top = bestDepth + (entranceCell[2] - 5 + step) * 10;
                        if (distanceX <= 1 && distanceY <= 1)
                            // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                            top += 2;
                        fillBox(baseX - 2, baseY - 2, bottom, plasma::Vector<3, int>(14, 14, top - bottom - 4),
                                wallColor, roughness, zone, 0);
                        // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                        if (top - bottom > 0) {
                            // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                            fillBox(baseX - 1, baseY - 1, top - 4, plasma::Vector<3, int>(12, 12, 3), wallColor, 0.0f,
                                    zone, 0);
                            fillBox(baseX, baseY, top - 1, plasma::Vector<3, int>(10, 10, 3), wallColor, 0.0f, zone, 0);
                            // Ground blocks on the rim where the noise says so. Dungeon layout: cell-relative shell,
                            // battlement, roof and stepped temple profile.
                            for (int i = -2; i < 12; i++) {
                                for (int j = -2, by = baseY - 2; j < 12; j++, by++) {
                                    // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                    int z = top + 2;
                                    // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                    if (i == -2 || i == 11 || j == -2 || j == 11)
                                        z -= 6;
                                    // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                    else if (i == -1 || i == 10 || j == -1 || j == 10)
                                        // Dungeon exterior shell/battlement/roof/temple profile dimension: if (noise((baseX + i) * 0.02,
                                        // by * 0.02) > 0.0f) {.
                                        z -= 3;
                                    if (noise((baseX + i) * 0.02, by * 0.02) > 0.0f) {
                                        const Block &block = getBlock(baseX + i, by, z, zone);
                                        if (!(block.type & BlockTypeMask) || block.blockType() == BlockWater)
                                            setBlock(baseX + i, by, z,
                                                     terrainBlock(baseX + i, by, z,
                                                                  terrainHumidity(baseX + i, by, zone),
                                                                  terrainTemperature(baseX + i, by, zone), zone),
                                                     zone);
                                    }
                                }
                            }
                        }
                        // Stairs up the middle of each side.
                        if (abs(cx - center[0]) == 0 && abs(cy - center[1]) > 1) {
                            if (cy < center[1]) {
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                for (int k = -1, by = baseY - 1; k < 10; k++, by++)
                                    fillBox(baseX - 2, by, top, plasma::Vector<3, int>(14, 1, k + 3), wallColor,
                                            roughness, zone, 0);
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                for (int k = -1, by = baseY - 1; k < 10; k++, by++)
                                    fillBox(baseX - 2, by, top, plasma::Vector<3, int>(2, 1, k + 5), wallColor,
                                            roughness, zone, 0);
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                for (int k = -1, by = baseY - 1; k < 10; k++, by++)
                                    fillBox(x + cx * 10 + 10, by, top, plasma::Vector<3, int>(2, 1, k + 5), wallColor,
                                            roughness, zone, 0);
                            } else if (cy > center[1]) {
                                for (int k = -1, by = baseY + 10; k < 10; k++, by--)
                                    fillBox(baseX - 2, by, top, plasma::Vector<3, int>(14, 1, k + 3), wallColor,
                                            roughness, zone, 0);
                                for (int k = -1, by = baseY + 10; k < 10; k++, by--)
                                    fillBox(baseX - 2, by, top, plasma::Vector<3, int>(2, 1, k + 5), wallColor,
                                            roughness, zone, 0);
                                for (int k = -1, by = baseY + 10; k < 10; k++, by--)
                                    fillBox(x + cx * 10 + 10, by, top, plasma::Vector<3, int>(2, 1, k + 5), wallColor,
                                            roughness, zone, 0);
                            }
                        }
                        if (abs(cy - center[1]) == 0 && abs(cx - center[0]) > 1) {
                            if (cx < center[0]) {
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                for (int k = -1, bx = baseX - 1; k < 10; k++, bx++)
                                    fillBox(bx, baseY - 2, top, plasma::Vector<3, int>(1, 14, k + 3), wallColor,
                                            roughness, zone, 0);
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                for (int k = -1, bx = baseX - 1; k < 10; k++, bx++)
                                    fillBox(bx, baseY - 2, top, plasma::Vector<3, int>(1, 2, k + 5), wallColor,
                                            roughness, zone, 0);
                                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                                for (int k = -1, bx = baseX - 1; k < 10; k++, bx++)
                                    fillBox(bx, y + cy * 10 + 10, top, plasma::Vector<3, int>(1, 2, k + 5), wallColor,
                                            roughness, zone, 0);
                            } else if (cx > center[0]) {
                                for (int k = -1, bx = baseX + 10; k < 10; k++, bx--)
                                    fillBox(bx, baseY - 2, top, plasma::Vector<3, int>(1, 14, k + 3), wallColor,
                                            roughness, zone, 0);
                                for (int k = -1, bx = baseX + 10; k < 10; k++, bx--)
                                    fillBox(bx, baseY - 2, top, plasma::Vector<3, int>(1, 2, k + 5), wallColor,
                                            roughness, zone, 0);
                                for (int k = -1, bx = baseX + 10; k < 10; k++, bx--)
                                    fillBox(bx, y + cy * 10 + 10, top, plasma::Vector<3, int>(1, 2, k + 5), wallColor,
                                            roughness, zone, 0);
                            }
                        }
                    }
                }
            }
        }
    }
    if (variant == Region::Record::DungeonPyramid) {
        // A pyramid of block columns over the whole box.
        int length = dungeon.sizeY() * 10;
        // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
        int extent = dungeon.sizeX() * 10;
        plasma::Vector<2, int> apex(x + extent / 2 - 5, y + length / 2 - 5);
        for (int bx = x; bx < x + extent; bx++) {
            for (int by = y; by < y + length; by++) {
                Field *field = getField(bx, by, zone);
                if (!field)
                    continue;
                int base = field->getBaseZ();
                int distance = abs(by - apex[1]);
                if (abs(bx - apex[0]) > distance)
                    distance = abs(bx - apex[0]);
                // Dungeon layout: cell-relative shell, battlement, roof and stepped temple profile.
                fillBox(
                    bx, by, base,
                    plasma::Vector<3, int>(1, 1, entranceCell[2] * 10 - distance - 51 + extent / 2 + bestDepth - base),
                    wallColor, roughness, zone, 0);
            }
        }
        // The ground height at the apex (not used further).
        Field *top = getField(apex[0], apex[1], zone);
        int ground = top->getBaseZ() + top->size();
        while (!getBlock(apex[0], apex[1], ground, zone).isSolid())
            ground--;
    }

    // Furnish the cells: entrances, openings, bridges, lamps, chests and traps. Constructed and
    // destroyed, never used.
    std::list<plasma::Vector<3, int>> unusedPositions;
    int width = dungeon.sizeX();
    int depth = dungeon.sizeY();
    for (int cx = 0; cx < width; cx++) {
        int height = dungeon.sizeZ();
        for (int cy = 0; cy < depth; cy++) {
            for (int cz = 0; cz < height; cz++) {
                Dungeon::Cell &cell = dungeon.cell(cx, cy, cz);
                if (cell.kind != DungeonCellCorridor) {
                    if (cell.kind != DungeonCellEntrance)
                        continue;
                    // The entrance's record.
                    Zone::GenerationMarker record;
                    // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                    record.kind = GenerationMarkerEntrance;
                    record.position = plasma::Vector<3, Fixed>(x + cx * 10 + 5, y + cy * 10 + 5, bestDepth + cz * 10);
                    zone->m_generationMarkers.push_back(record);
                }
                if (variant == Region::Record::DungeonCastle || variant == Region::Record::DungeonPalace ||
                    variant == Region::Record::DungeonTemple || variant == Region::Record::DungeonPyramid ||
                    variant == Region::Record::DungeonCatacombs || variant == Region::Record::DungeonRuins)
                    cutBox(x + cx * 10, y + cy * 10, bestDepth + cz * 10, plasma::Vector<3, int>(10, 10, 10), zone,
                           variant == Region::Record::DungeonTemple || variant == Region::Record::DungeonCatacombs ||
                               variant == Region::Record::DungeonRuins);
                if (cell.kind == DungeonCellEntrance) {
                    // Constructed and not used.
                    Zone::Object entrance;
                }
                // Dungeon layout: cell-relative window and stair cuts.
                if ((variant == Region::Record::DungeonCastle || variant == Region::Record::DungeonPalace ||
                     variant == Region::Record::DungeonRuins) &&
                    cell.kind != DungeonCellEntrance && !(cell.flags & (1 << DungeonCellFlagStairsUp))) {
                    // Openings (object type 4) in walls that face nothing.
                    int px = x + cx * 10 + 5;
                    int pz = bestDepth + cz * 10 + 2;
                    // Dungeon layout: cell-relative window and stair cuts.
                    if (rand() % 2 && dungeon.cell(cx, cy - 1, cz).kind == DungeonCellEmpty &&
                        !getBlock(px, y + cy * 10 - 3, pz, zone).isSolid()) {
                        cutBox(px - 1, y + cy * 10 - 2, pz, plasma::Vector<3, int>(2, 2, 4), zone, false);
                        Zone::Object opening;
                        // Object layout: per-axis dimensions and placement offsets for this model.
                        opening.type = StaticObjectCastleWindow;
                        opening.size = plasma::Vector<3, float>(2.0f, 0.2f, 4.0f);
                        opening.rotation = 0;
                        opening.position = plasma::Vector<3, Fixed>(px, y + cy * 10 - 1, pz);
                        zone->m_objects.push_back(opening);
                    }
                    // Dungeon layout: cell-relative window and stair cuts.
                    if (rand() % 2 && dungeon.cell(cx, cy + 1, cz).kind == DungeonCellEmpty &&
                        !getBlock(px, y + (cy + 1) * 10 + 3, pz, zone).isSolid()) {
                        cutBox(px - 1, y + (cy + 1) * 10, pz, plasma::Vector<3, int>(2, 2, 4), zone, false);
                        Zone::Object opening;
                        opening.type = StaticObjectCastleWindow;
                        opening.size = plasma::Vector<3, float>(2.0f, 0.2f, 4.0f);
                        opening.rotation = 2;
                        opening.position = plasma::Vector<3, Fixed>(px, y + (cy + 1) * 10 + 1, pz);
                        zone->m_objects.push_back(opening);
                        // Dungeon layout: cell-relative window and stair cuts.
                    }
                    int py = y + cy * 10 + 5;
                    // Dungeon layout: cell-relative window and stair cuts.
                    if (rand() % 2 && dungeon.cell(cx - 1, cy, cz).kind == DungeonCellEmpty &&
                        !getBlock(x + cx * 10 - 3, py, pz, zone).isSolid()) {
                        cutBox(x + cx * 10 - 2, py - 1, pz, plasma::Vector<3, int>(2, 2, 4), zone, false);
                        Zone::Object opening;
                        opening.type = StaticObjectCastleWindow;
                        // Dungeon layout: cell-relative window and stair cuts.
                        opening.size = plasma::Vector<3, float>(2.0f, 0.2f, 4.0f);
                        opening.rotation = 3;
                        opening.position = plasma::Vector<3, Fixed>(x + cx * 10 - 1, py, pz);
                        zone->m_objects.push_back(opening);
                    }
                    // Dungeon layout: cell-relative window and stair cuts.
                    if (rand() % 2 && dungeon.cell(cx + 1, cy, cz).kind == DungeonCellEmpty &&
                        !getBlock(x + (cx + 1) * 10 + 3, py, pz, zone).isSolid()) {
                        cutBox(x + (cx + 1) * 10, py - 1, pz, plasma::Vector<3, int>(2, 2, 4), zone, false);
                        Zone::Object opening;
                        opening.type = StaticObjectCastleWindow;
                        opening.size = plasma::Vector<3, float>(2.0f, 0.2f, 4.0f);
                        opening.rotation = 1;
                        opening.position = plasma::Vector<3, Fixed>(x + (cx + 1) * 10 + 1, py, pz);
                        zone->m_objects.push_back(opening);
                    }
                }
                if ((variant == Region::Record::DungeonCastle || variant == Region::Record::DungeonPalace ||
                     variant == Region::Record::DungeonTemple || variant == Region::Record::DungeonPyramid ||
                     variant == Region::Record::DungeonCatacombs || variant == Region::Record::DungeonRuins) &&
                    (cell.flags & (1 << DungeonCellFlagStairsUp))) {
                    // Stairs up to the next level, towards the open side. Dungeon layout: cell-relative window and
                    // stair cuts.
                    if (dungeon.cell(cx + 1, cy, cz).kind != DungeonCellCorridor &&
                        dungeon.cell(cx - 1, cy, cz).kind == DungeonCellCorridor &&
                        dungeon.cell(cx + 1, cy, cz + 1).kind == DungeonCellCorridor) {
                        for (int step = 11, bx = x + cx * 10 - 1, bz = bestDepth + cz * 10 - 1; step > 0;
                             step--, bx++, bz++)
                            fillBox(bx, y + cy * 10, bz, plasma::Vector<3, int>(step, 10, 1), floorColor, roughness,
                                    zone, 0);
                    }
                    // Dungeon layout: cell-relative window and stair cuts.
                    if (dungeon.cell(cx - 1, cy, cz).kind != DungeonCellCorridor &&
                        dungeon.cell(cx + 1, cy, cz).kind == DungeonCellCorridor &&
                        dungeon.cell(cx - 1, cy, cz + 1).kind == DungeonCellCorridor) {
                        for (int step = 11, bz = bestDepth + cz * 10 - 1; step > 0; step--, bz++)
                            fillBox(x + cx * 10, y + cy * 10, bz, plasma::Vector<3, int>(step, 10, 1), floorColor,
                                    roughness, zone, 0);
                    }
                    if (dungeon.cell(cx, cy + 1, cz).kind != DungeonCellCorridor &&
                        dungeon.cell(cx, cy - 1, cz).kind == DungeonCellCorridor &&
                        dungeon.cell(cx, cy + 1, cz + 1).kind == DungeonCellCorridor) {
                        for (int step = 11, by = y + cy * 10 - 1, bz = bestDepth + cz * 10 - 1; step > 0;
                             step--, by++, bz++)
                            fillBox(x + cx * 10, by, bz, plasma::Vector<3, int>(10, step, 1), floorColor, roughness,
                                    zone, 0);
                    }
                    if (dungeon.cell(cx, cy - 1, cz).kind != DungeonCellCorridor &&
                        dungeon.cell(cx, cy + 1, cz).kind == DungeonCellCorridor &&
                        dungeon.cell(cx, cy - 1, cz + 1).kind == DungeonCellCorridor) {
                        for (int step = 11, bz = bestDepth + cz * 10 - 1; step > 0; step--, bz++)
                            fillBox(x + cx * 10, y + cy * 10, bz, plasma::Vector<3, int>(10, step, 1), floorColor,
                                    roughness, zone, 0);
                    }
                }
                if (variant == Region::Record::DungeonTemple && cell.kind == DungeonCellEntrance)
                    continue;
                if (dungeon.cell(cx, cy, cz - 1).kind != DungeonCellCorridor) {
                    if (variant == Region::Record::DungeonCastle || variant == Region::Record::DungeonPalace ||
                        variant == Region::Record::DungeonTemple || variant == Region::Record::DungeonPyramid ||
                        variant == Region::Record::DungeonCatacombs || variant == Region::Record::DungeonRuins) {
                        // The floor.
                        int bx = x + cx * 10;
                        int by = y + cy * 10;
                        int bz = bestDepth + cz * 10;
                        fillBox(bx, by, bz, plasma::Vector<3, int>(10, 10, 1), floorColor, roughness, zone, 0);
                        if ((variant == Region::Record::DungeonCastle || variant == Region::Record::DungeonPalace) &&
                            (cell.flags & (1 << DungeonCellFlagCarpet))) {
                            // A carpet over the marked cells, with a border where the marked area ends.
                            int right = bx + 10;
                            int top = by + 10;
                            bool borderWest = false;
                            bool borderEast = false;
                            bool borderSouth = false;
                            bool borderNorth = false;
                            if (!(dungeon.cell(cx - 1, cy, cz).flags & (1 << DungeonCellFlagCarpet))) {
                                bx += 2;
                                borderWest = true;
                            }
                            if (!(dungeon.cell(cx + 1, cy, cz).flags & (1 << DungeonCellFlagCarpet))) {
                                right -= 2;
                                borderEast = true;
                            }
                            if (!(dungeon.cell(cx, cy - 1, cz).flags & (1 << DungeonCellFlagCarpet))) {
                                by += 2;
                                borderSouth = true;
                            }
                            if (!(dungeon.cell(cx, cy + 1, cz).flags & (1 << DungeonCellFlagCarpet))) {
                                top -= 2;
                                borderNorth = true;
                            }
                            int sizeX = right - bx;
                            int sizeY = top - by;
                            fillInteriorBox(bx, by, bz, plasma::Vector<3, int>(sizeX, sizeY, 1), carpetColor, zone);
                            if (borderWest)
                                fillInteriorBox(bx, by, bz, plasma::Vector<3, int>(1, sizeY, 1), carpetBorderColor,
                                                zone);
                            if (borderEast)
                                fillInteriorBox(right - 1, by, bz, plasma::Vector<3, int>(1, sizeY, 1),
                                                carpetBorderColor, zone);
                            if (borderSouth)
                                fillInteriorBox(bx, by, bz, plasma::Vector<3, int>(sizeX, 1, 1), carpetBorderColor,
                                                zone);
                            if (borderNorth)
                                fillInteriorBox(bx, top - 1, bz, plasma::Vector<3, int>(sizeX, 1, 1), carpetBorderColor,
                                                zone);
                        }
                    }
                    if (cell.kind != DungeonCellEntrance && !(cell.flags & (1 << DungeonCellFlagStairsUp))) {
                        if (!large && rand() % DungeonSpikeTrapChanceDenominator == 0) {
                            // A spike trap filling the cell. Dungeon layout: cell-relative room, corridor and entrance offsets
                            // in the ten-block grid.
                            Zone::Object trap;
                            trap.position =
                                plasma::Vector<3, Fixed>(x + cx * 10 + 5, y + cy * 10 + 5, bestDepth + cz * 10 + 1);
                            trap.size = plasma::Vector<3, float>(10.0f, 10.0f, 10.0f);
                            trap.rotation = rand() % 4;
                            trap.type = StaticObjectSpikeTrap;
                            trap.transitionTime = rand() % DungeonSpikeTrapPhasePeriod;
                            zone->m_objects.push_back(trap);
                        } else {
                            int objectCount = (int)zone->m_objects.size();
                            if (dungeon.cell(cx, cy, cz + 1).isOpen()) {
                                if (rand() % DungeonCeilingPlantChanceDenominator == 0 &&
                                    (variant == Region::Record::DungeonTemple ||
                                     variant == Region::Record::DungeonCatacombs)) {
                                    // A plant hanging from the ceiling.
                                    Zone::Plant plant;
                                    plant.rotation = rand() / float(RAND_MAX) * 360.0f;
                                    // Ceiling and wall plant layout: cell-relative coordinates and sprite extent scaling.
                                    plant.scale = rand() * 0.04f / float(RAND_MAX) + 0.08f;
                                    // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                                    // The original draws y, x in that order.
                                    plant.position = plasma::Vector<3, Fixed>(
                                        x + cx * 10 + 2 + rand() % 5, y + cy * 10 + 2 + rand() % 5,
                                        (float)(bestDepth + (cz + 1) * 10) - plant.scale * 20.0f);
                                    plant.type = PlantLiana;
                                    zone->m_plants.push_back(plant);
                                }
                                if (variant == Region::Record::DungeonCatacombs ||
                                    variant == Region::Record::DungeonRuins) {
                                    // Vines on the walls.
                                    if (rand() % WallCobwebChanceDenominator == 0 &&
                                        dungeon.cell(cx - 1, cy, cz).isOpen()) {
                                        Zone::Plant vine;
                                        vine.rotation = 0.0f;
                                        vine.scale = rand() * 0.05f / float(RAND_MAX) + 0.08f;
                                        vine.position = plasma::Vector<3, Fixed>(
                                            (float)(x + cx * 10) + vine.scale * 10.0f, y + cy * 10 + 2 + rand() % 5,
                                            (float)(bestDepth + (cz + 1) * 10) - vine.scale * 20.0f);
                                        vine.type = rand() % 2 + PlantCobwebs;
                                        zone->m_plants.push_back(vine);
                                    }
                                    if (rand() % WallCobwebChanceDenominator == 0 &&
                                        dungeon.cell(cx + 1, cy, cz).isOpen()) {
                                        Zone::Plant vine;
                                        vine.rotation = 180.0f;
                                        vine.scale = rand() * 0.05f / float(RAND_MAX) + 0.08f;
                                        vine.position = plasma::Vector<3, Fixed>(
                                            (float)(x + (cx + 1) * 10) - vine.scale * 10.0f,
                                            y + cy * 10 + 2 + rand() % 5,
                                            (float)(bestDepth + (cz + 1) * 10) - vine.scale * 20.0f);
                                        vine.type = rand() % 2 + PlantCobwebs;
                                        zone->m_plants.push_back(vine);
                                    }
                                    if (rand() % WallCobwebChanceDenominator == 0 &&
                                        dungeon.cell(cx, cy + 1, cz).isOpen()) {
                                        Zone::Plant vine;
                                        vine.rotation = 270.0f;
                                        vine.scale = rand() * 0.05f / float(RAND_MAX) + 0.08f;
                                        vine.position = plasma::Vector<3, Fixed>(
                                            x + cx * 10 + 2 + rand() % 5,
                                            (float)(y + (cy + 1) * 10) - vine.scale * 10.0f,
                                            (float)(bestDepth + (cz + 1) * 10) - vine.scale * 20.0f);
                                        vine.type = rand() % 2 + PlantCobwebs;
                                        zone->m_plants.push_back(vine);
                                    }
                                    if (rand() % WallCobwebChanceDenominator == 0 &&
                                        dungeon.cell(cx, cy - 1, cz).isOpen()) {
                                        Zone::Plant vine;
                                        vine.rotation = 90.0f;
                                        vine.scale = rand() * 0.05f / float(RAND_MAX) + 0.08f;
                                        vine.position = plasma::Vector<3, Fixed>(
                                            x + cx * 10 + 2 + rand() % 5, (float)(y + cy * 10) + vine.scale * 10.0f,
                                            (float)(bestDepth + (cz + 1) * 10) - vine.scale * 20.0f);
                                        vine.type = rand() % 2 + PlantCobwebs;
                                        zone->m_plants.push_back(vine);
                                    }
                                }
                            }
                            // Against the open walls: a torch where the wall is solid, and an object, or now and then a
                            // Creature.
                            if (rand() % 3 == 0 && dungeon.cell(cx - 1, cy, cz).isOpen()) {
                                if (rand() % 2) {
                                    plasma::Vector<3, Fixed> position((double)(x + cx * 10) + 0.5,
                                                                      y + cy * 10 + WallFurnishingMinimumLateralOffset +
                                                                          rand() % WallFurnishingLateralRange,
                                                                      bestDepth + cz * 10 + 2);
                                    if (getBlock(position[0] - 1, position[1], position[2], zone).isSolid())
                                        zone->m_plants.push_back(makeTorch(variant, position, 270.0f));
                                }
                                if (rand() % DungeonWallFurnishingChanceDenominator) {
                                    zone->m_objects.push_back(makeWallObject(
                                        plasma::Vector<3, Fixed>((double)(x + cx * 10) + 0.5,
                                                                 y + cy * 10 + WallFurnishingMinimumLateralOffset +
                                                                     rand() % WallFurnishingLateralRange,
                                                                 bestDepth + cz * 10 + 1),
                                        1, zone->cell.style));
                                } else {
                                    Spawn *spawn = new Spawn;
                                    spawn->hostilityType = HostilityAttackableObject;
                                    spawn->race = RaceVase;
                                    spawn->level = level;
                                    spawn->multipliers.hp = 10.0f;
                                    spawn->position =
                                        plasma::Vector<3, Fixed>(x + cx * 10 + 1,
                                                                 y + cy * 10 + WallFurnishingMinimumLateralOffset +
                                                                     rand() % WallFurnishingLateralRange,
                                                                 bestDepth + cz * 10 + 1);
                                    spawn->spawnRadius = 150.0f;
                                    fillInventory(&spawn->inventory, level, dungeonRarity);
                                    zone->m_spawns.push_back(spawn);
                                }
                            }
                            if (rand() % 3 == 0 && dungeon.cell(cx + 1, cy, cz).isOpen()) {
                                if (rand() % 2) {
                                    plasma::Vector<3, Fixed> position((double)(x + (cx + 1) * 10) - 0.5,
                                                                      y + cy * 10 + WallFurnishingMinimumLateralOffset +
                                                                          rand() % 4,
                                                                      bestDepth + cz * 10 + 2);
                                    if (getBlock(position[0] + 1, position[1], position[2], zone).isSolid())
                                        zone->m_plants.push_back(makeTorch(variant, position, 90.0f));
                                }
                                if (rand() % 8) {
                                    zone->m_objects.push_back(makeWallObject(
                                        plasma::Vector<3, Fixed>((double)(x + (cx + 1) * 10) - 0.5,
                                                                 y + cy * 10 + WallFurnishingMinimumLateralOffset +
                                                                     rand() % 4,
                                                                 bestDepth + cz * 10 + 1),
                                        3, zone->cell.style));
                                } else {
                                    Spawn *spawn = new Spawn;
                                    spawn->hostilityType = HostilityAttackableObject;
                                    spawn->race = RaceVase;
                                    spawn->level = level;
                                    spawn->multipliers.hp = 10.0f;
                                    spawn->position = plasma::Vector<3, Fixed>(
                                        x + (cx + 1) * 10 - 1,
                                        y + cy * 10 + WallFurnishingMinimumLateralOffset + rand() % 4,
                                        bestDepth + cz * 10 + 1);
                                    fillInventory(&spawn->inventory, level, dungeonRarity);
                                    spawn->spawnRadius = 150.0f;
                                    zone->m_spawns.push_back(spawn);
                                }
                            }
                            if (rand() % 3 == 0 && dungeon.cell(cx, cy - 1, cz).isOpen()) {
                                if (rand() % 2) {
                                    plasma::Vector<3, Fixed> position(
                                        x + cx * 10 + WallFurnishingMinimumLateralOffset + rand() % 4,
                                        (double)(y + cy * 10) + 0.5, bestDepth + cz * 10 + 2);
                                    if (getBlock(position[0], position[1] - 1, position[2], zone).isSolid())
                                        zone->m_plants.push_back(makeTorch(variant, position, 0.0f));
                                }
                                if (rand() % 8) {
                                    zone->m_objects.push_back(makeWallObject(
                                        plasma::Vector<3, Fixed>(x + cx * 10 + WallFurnishingMinimumLateralOffset +
                                                                     rand() % 4,
                                                                 (double)(y + cy * 10) + 0.5, bestDepth + cz * 10 + 1),
                                        2, zone->cell.style));
                                } else {
                                    Spawn *spawn = new Spawn;
                                    spawn->hostilityType = HostilityAttackableObject;
                                    spawn->race = RaceVase;
                                    spawn->level = level;
                                    spawn->multipliers.hp = 10.0f;
                                    spawn->position = plasma::Vector<3, Fixed>(
                                        x + cx * 10 + WallFurnishingMinimumLateralOffset + rand() % 4, y + cy * 10 + 1,
                                        bestDepth + cz * 10 + 1);
                                    fillInventory(&spawn->inventory, level, dungeonRarity);
                                    spawn->spawnRadius = 150.0f;
                                    zone->m_spawns.push_back(spawn);
                                }
                            }
                            if (rand() % 3 == 0 && dungeon.cell(cx, cy + 1, cz).isOpen()) {
                                if (rand() % 2) {
                                    plasma::Vector<3, Fixed> position(
                                        x + cx * 10 + WallFurnishingMinimumLateralOffset + rand() % 4,
                                        (double)(y + (cy + 1) * 10) - 0.5, bestDepth + cz * 10 + 2);
                                    if (getBlock(position[0], position[1] + 1, position[2], zone).isSolid())
                                        zone->m_plants.push_back(makeTorch(variant, position, 180.0f));
                                } else if (rand() % 8) {
                                    zone->m_objects.push_back(makeWallObject(
                                        plasma::Vector<3, Fixed>(
                                            x + cx * 10 + WallFurnishingMinimumLateralOffset + rand() % 4,
                                            (double)(y + (cy + 1) * 10) - 0.5, bestDepth + cz * 10 + 1),
                                        0, zone->cell.style));
                                } else {
                                    Spawn *spawn = new Spawn;
                                    spawn->hostilityType = HostilityAttackableObject;
                                    spawn->race = RaceVase;
                                    spawn->level = level;
                                    spawn->multipliers.hp = 10.0f;
                                    spawn->position = plasma::Vector<3, Fixed>(
                                        x + cx * 10 + WallFurnishingMinimumLateralOffset + rand() % 4,
                                        y + (cy + 1) * 10 - 1, bestDepth + cz * 10 + 1);
                                    fillInventory(&spawn->inventory, level, dungeonRarity);
                                    spawn->spawnRadius = 150.0f;
                                    zone->m_spawns.push_back(spawn);
                                }
                            }
                            // Stock the objects placed in this cell: chests get one to four items a rarity better than the
                            // dungeon's, shelves and tables items on top.
                            for (int i = objectCount; i < (int)zone->m_objects.size(); i++) {
                                if (zone->m_objects[i].type == StaticObjectChest) {
                                    int count = rand() % 4 + 1;
                                    zone->m_objects[i].inventory.m_inventoryTabs.resize(ChestInventoryTabCount);
                                    for (int k = count; k > 0; k--)
                                        zone->m_objects[i].inventory.add(randomItem(level, dungeonRarity + 1));
                                    zone->m_objects[i].active = StaticObjectStockedChest;
                                } else if (zone->m_objects[i].type == StaticObjectStoneTable ||
                                           zone->m_objects[i].type == StaticObjectTable ||
                                           zone->m_objects[i].type == StaticObjectCastleShelf1 ||
                                           zone->m_objects[i].type == StaticObjectCastleShelf2 ||
                                           zone->m_objects[i].type == StaticObjectCastleShelf3) {
                                    for (int ix = 0; ix < zone->m_objects[i].size[0]; ix++) {
                                        for (int iy = 0; iy < zone->m_objects[i].size[1]; iy++) {
                                            if (rand() % 10 != 0)
                                                continue;
                                            Zone::ZoneItem item;
                                            item.flags = (1 << ZoneItemFlagFixed);
                                            item.scale = 0.06f;
                                            if (rand() % ShelfRareLootChanceDenominator) {
                                                switch (rand() % ShelfCommonLootChoiceCount) {
                                                case 0:
                                                    item.item.category = ItemCategoryMaterial;
                                                    item.item.id = MaterialItemWaterFlask;
                                                    break;
                                                case 1:
                                                    item.item.category = ItemCategoryCandle;
                                                    item.item.id = shelfItemId;
                                                    item.item.modifier = rand() % CandleModelVariants;
                                                    break;
                                                case 2:
                                                    item.item.category = ItemCategoryMaterial;
                                                    item.item.id = MaterialItemYarn;
                                                    item.item.material =
                                                        rand() % (ItemMaterialCotton - ItemMaterialSilk + 1) +
                                                        ItemMaterialSilk;
                                                    break;
                                                case 3:
                                                    item.item.category = ItemCategoryConsumable;
                                                    item.item.id = ConsumableBomb;
                                                    break;
                                                }
                                            } else {
                                                switch (rand() % ShelfIngredientChoiceCount) {
                                                case 0:
                                                    item.item.category = ItemCategoryConsumable;
                                                    item.item.id = ConsumableLifePotion;
                                                    break;
                                                case 1:
                                                    item.item.category = ItemCategoryConsumable;
                                                    item.item.id = ConsumableGinsengSoup;
                                                    break;
                                                case 2:
                                                    item.item.category = ItemCategoryConsumable;
                                                    item.item.id = ConsumableSnowBerryMash;
                                                    break;
                                                case 3: {
                                                    int coins =
                                                        (int)pow(2.0f, (rand() * 2.0f / float(RAND_MAX) + 1.0f) *
                                                                           (level * 0.25f));
                                                    item.item.category = ItemCategoryCoin;
                                                    item.item.material = ItemMaterialCopper;
                                                    item.item.level = (short)(rand() % (coins * 2 + 2));
                                                    break;
                                                }
                                                case 4:
                                                    item.item = randomItem(level, dungeonRarity);
                                                    break;
                                                case 5:
                                                    item.item = randomFormula(level, dungeonRarity);
                                                    break;
                                                }
                                            }
                                            item.position = zone->m_objects[i].position +
                                                            plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                                                                (float)ix - zone->m_objects[i].size[0] * 0.5f + 0.5f,
                                                                (float)iy - zone->m_objects[i].size[1] * 0.5f + 0.5f,
                                                                zone->m_objects[i].size[2]));
                                            item.rotation = rand() * 360.0f / float(RAND_MAX);
                                            zone->m_items.push_back(item);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                if (cell.kind != DungeonCellEntrance) {
                    if (dungeon.cell(cx, cy, cz + 1).kind != DungeonCellCorridor) {
                        // Under a closed ceiling, arches from the stair sprite towards each side that is not a corridor.
                        int bx = x + cx * 10;
                        int by = y + cy * 10;
                        if (stairs && getBlock(bx, by, bestDepth + (cz + 1) * 10, zone).isSolid()) {
                            if (dungeon.cell(cx - 1, cy, cz).kind != DungeonCellCorridor) {
                                plasma::Vector<4, int> placementMargins(
                                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                                placeSprite(stairs, plasma::Vector<3, int>(bx, by, bestDepth + cz * 10), 0, 70,
                                            PlacementPlain, zone, false, placementMargins, 0);
                            }
                            if (dungeon.cell(cx + 1, cy, cz).kind != DungeonCellCorridor) {
                                plasma::Vector<4, int> placementMargins(
                                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                                placeSprite(stairs, plasma::Vector<3, int>(bx, by, bestDepth + cz * 10), 2, 70,
                                            PlacementPlain, zone, false, placementMargins, 0);
                            }
                            if (dungeon.cell(cx, cy - 1, cz).kind != DungeonCellCorridor) {
                                // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                                plasma::Vector<4, int> placementMargins(
                                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                                placeSprite(stairs, plasma::Vector<3, int>(bx, by, bestDepth + cz * 10), 3, 70,
                                            PlacementPlain, zone, false, placementMargins, 0);
                            }
                            if (dungeon.cell(cx, cy + 1, cz).kind != DungeonCellCorridor) {
                                plasma::Vector<4, int> placementMargins(
                                    plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                                placeSprite(stairs, plasma::Vector<3, int>(bx, by, bestDepth + cz * 10), 1, 70,
                                            PlacementPlain, zone, false, placementMargins, 0);
                            }
                        }
                        if (variant == Region::Record::DungeonPalace && rand() % 10 == 0) {
                            // A chandelier under a palace cell's ceiling.
                            Zone::Plant plant;
                            // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                            plant.type = PlantChandelier;
                            plant.position = plasma::Vector<3, Fixed>(x + cx * 10 + 5, y + cy * 10 + 5,
                                                                      (double)(bestDepth + (cz + 1) * 10) - 2.7) +
                                             plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                            plant.scale = 0.1f;
                            plant.rotation = 0.0f;
                            plant.flags = (1 << PlantFlagEmissive);
                            plant.color = plantColor;
                            zone->m_plants.push_back(plant);
                        }
                    }
                }
                if (cell.flags & (1 << DungeonCellFlagGuard)) {
                    // An elite guard of the dungeon's races in the cell.
                    Spawn *spawn = new Spawn;
                    // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                    spawn->position = plasma::Vector<3, Fixed>((float)(x + cx * 10) + 4.5f, (float)(y + cy * 10) + 4.5f,
                                                               bestDepth + cz * 10 + 1);
                    spawn->hostilityType = HostilityEnemy;
                    spawn->appearance.appearanceFlags |= (1 << AppearanceFlagMissionLevel);
                    spawn->level = level;
                    spawn->rarity = (unsigned char)dungeonRarity;
                    if (spawn->level < 1)
                        spawn->level = 1;
                    spawn->race = races[rand() % races.size()];
                    spawn->inventory.add(randomItem(spawn->level, randomRarity(spawn->rarity, true)));
                    spawn->appearance.appearanceFlags |= (1 << AppearanceFlagTinted);
                    spawn->m_behavior = new CombatBehavior(20.0f);
                    Zone::GenerationMarker record;
                    record.kind = GenerationMarkerGuard;
                    record.position = spawn->position;
                    record.race = spawn->race;
                    record.spawnIndex = (int)zone->m_spawns.size();
                    zone->m_generationMarkers.push_back(record);
                    int count = rand() % GuardPotionCountRange;
                    Item potion;
                    potion.category = ItemCategoryConsumable;
                    potion.id = ConsumableLifePotion;
                    potion.level = (short)spawn->level;
                    for (int k = count; k > 0; k--)
                        spawn->inventory.add(potion);
                    spawn->spawnRadius = 150.0f;
                    spawn->missionResident = true;
                    zone->m_spawns.push_back(spawn);
                }
            }
        }
    }
    if (variant == Region::Record::DungeonTemple) {
        // The temple's top: a hall over the centre cell and a spiral stair down a shaft to the entrance
        // level. Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        plasma::Vector<2, int> center(width / 2 - 1, dungeon.sizeY() / 2 - 1);
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        int bottom = bestDepth + entranceCell[2] * 10 + 8;
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        int top = bestDepth + (entranceCell[2] + width / 2) * 10 - 66;
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        fillBox(x + center[0] * 10 - 2, y + center[1] * 10 - 2, top, plasma::Vector<3, int>(14, 14, 16), wallColor,
                roughness, zone, 0);
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        cutBox(x + center[0] * 10, y + center[1] * 10 - 2, top, plasma::Vector<3, int>(10, 14, 10), zone, false);
        cutBox(x + center[0] * 10 - 2, y + center[1] * 10, top, plasma::Vector<3, int>(14, 10, 10), zone, false);
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        cutBox(x + center[0] * 10, y + center[1] * 10, bottom, plasma::Vector<3, int>(10, 10, top - bottom), zone,
               false);
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        int height = 30 - bottom + top;
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        fillBox(x + center[0] * 10 + 4, y + center[1] * 10 + 4, bottom - 30, plasma::Vector<3, int>(2, 2, height),
                wallColor, roughness, zone, 0);
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        for (int z = bottom - 29; 30 - bottom + z < height; z++) {
            switch ((30 - bottom + z) & SpiralStairPhaseMask) {
                // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
                // Geometry.
            case 0:
                fillBox(x + center[0] * 10, y + center[1] * 10, z, plasma::Vector<3, int>(5, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
                // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
                // Geometry.
            case 1:
                fillBox(x + center[0] * 10 + 5, y + center[1] * 10, z, plasma::Vector<3, int>(1, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
                // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
                // Geometry.
            case 2:
                fillBox(x + center[0] * 10 + 6, y + center[1] * 10, z, plasma::Vector<3, int>(5, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
                // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
                // Geometry.
            case 3:
                fillBox(x + center[0] * 10 + 6, y + center[1] * 10 + 5, z, plasma::Vector<3, int>(5, 1, 1), wallColor,
                        roughness, zone, 0);
                break;
                // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
                // Geometry.
            case 4:
                fillBox(x + center[0] * 10 + 6, y + center[1] * 10 + 6, z, plasma::Vector<3, int>(5, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
                // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
                // Geometry.
            case 5:
                fillBox(x + center[0] * 10 + 5, y + center[1] * 10 + 6, z, plasma::Vector<3, int>(1, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
                // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
                // Geometry.
            case 6:
                fillBox(x + center[0] * 10, y + center[1] * 10 + 6, z, plasma::Vector<3, int>(5, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
                // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
                // Geometry.
            case 7:
                fillBox(x + center[0] * 10, y + center[1] * 10 + 5, z, plasma::Vector<3, int>(5, 1, 1), wallColor,
                        roughness, zone, 0);
                break;
            }
        }
    } else if (variant == Region::Record::DungeonPyramid) {
        // The pyramid's top: a chamber with two long cross passages and the same spiral stair.
        plasma::Vector<2, int> center(width / 2 - 1, dungeon.sizeY() / 2 - 1);
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        int bottom = bestDepth + entranceCell[2] * 10 + 8;
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        int top = bestDepth + (entranceCell[2] + width / 2) * 10 - 72;
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        fillBox(x + center[0] * 10 - 2, y + center[1] * 10 - 2, top, plasma::Vector<3, int>(14, 14, 14), wallColor,
                roughness, zone, 0);
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        top -= 12;
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        cutBox(x + center[0] * 10 + 2, y + center[1] * 10 - 32, top, plasma::Vector<3, int>(6, 74, 6), zone, false);
        // Dungeon layout: cell-relative spiral-stair chamber, center pillar and eight-sector step
        // Geometry.
        cutBox(x + center[0] * 10 - 32, y + center[1] * 10 + 2, top, plasma::Vector<3, int>(74, 6, 6), zone, false);
        cutBox(x + center[0] * 10, y + center[1] * 10, bottom, plasma::Vector<3, int>(10, 10, top - bottom + 6), zone,
               false);
        int height = 30 - bottom + top;
        fillBox(x + center[0] * 10 + 4, y + center[1] * 10 + 4, bottom - 30, plasma::Vector<3, int>(2, 2, height),
                wallColor, roughness, zone, 0);
        for (int z = bottom - 29; 30 - bottom + z < height; z++) {
            switch ((30 - bottom + z) & 7) {
            case 0:
                fillBox(x + center[0] * 10, y + center[1] * 10, z, plasma::Vector<3, int>(5, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
            case 1:
                fillBox(x + center[0] * 10 + 5, y + center[1] * 10, z, plasma::Vector<3, int>(1, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
            case 2:
                fillBox(x + center[0] * 10 + 6, y + center[1] * 10, z, plasma::Vector<3, int>(5, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
            case 3:
                fillBox(x + center[0] * 10 + 6, y + center[1] * 10 + 5, z, plasma::Vector<3, int>(5, 1, 1), wallColor,
                        roughness, zone, 0);
                break;
            case 4:
                fillBox(x + center[0] * 10 + 6, y + center[1] * 10 + 6, z, plasma::Vector<3, int>(5, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
            case 5:
                fillBox(x + center[0] * 10 + 5, y + center[1] * 10 + 6, z, plasma::Vector<3, int>(1, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
            case 6:
                fillBox(x + center[0] * 10, y + center[1] * 10 + 6, z, plasma::Vector<3, int>(5, 5, 1), wallColor,
                        roughness, zone, 0);
                break;
            case 7:
                fillBox(x + center[0] * 10, y + center[1] * 10 + 5, z, plasma::Vector<3, int>(5, 1, 1), wallColor,
                        roughness, zone, 0);
                break;
            }
        }
    } else if (variant == Region::Record::DungeonRuins || variant == Region::Record::DungeonCatacombs) {
        // Over a cave the ground sinks in hollows: dry interior blocks near the surface become air.
        int cells = dungeon.sizeY();
        for (int cx = 0, bx0 = x; cx < width; cx++, bx0 += 10) {
            for (int cy = 0, by0 = y; cy < cells; cy++, by0 += 10) {
                for (int bx = bx0; bx < bx0 + 10; bx++) {
                    for (int by = by0; by < by0 + 10; by++) {
                        // Ruins/catacomb ground hollow noise coefficient: float hollow = noise(bx * 0.1, by * 0.1) * 2.0f.
                        Field *field = getField(bx, by, zone);
                        // Ruins/catacomb ground hollow noise coefficient: hollow += noise(bx * 0.05, by * 0.05) * 8.0f.
                        float hollow = noise(bx * 0.1, by * 0.1) * 2.0f;
                        hollow += noise(bx * 0.05, by * 0.05) * 8.0f;
                        if (hollow > 0.0f)
                            hollow = 0.0f;
                        int bottom = (int)((float)(field->getBaseZ() + field->size()) + hollow);
                        for (int z = field->getBaseZ() + field->size(); z >= bottom; z--) {
                            if ((getBlock(bx, by, z, zone).type & (1 << BlockFlagInterior)) &&
                                getBlock(bx, by, z, zone).isAboveWater())
                                setBlock(bx, by, z, airCube, zone);
                        }
                    }
                }
            }
        }
    }

    // Creatures for each room: a guard patrolling its corners with followers, and groups of the
    // dungeon's races.
    for (int rx = 0; rx < 3; rx++) {
        for (int ry = 0; ry < 3; ry++) {
            for (int rz = 0; rz < 3; rz++) {
                Dungeon::Room &room = rooms[rx][ry][rz];
                if (!room.used || room.noPatrol)
                    continue;
                plasma::Vector<3, int> size = plasma::Vector<3, int>(3, 3, 1) + room.size;
                // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                plasma::Vector<3, int> corners[4];
                corners[0] = plasma::Vector<3, int>(rx * 7 + 2 + room.offset[0], ry * 7 + 2 + room.offset[1],
                                                    rz * 7 + 3 + room.offset[2]);
                corners[1] = plasma::Vector<3, int>(corners[0][0] + size[0] - 1, corners[0][1], corners[0][2]);
                corners[2] =
                    plasma::Vector<3, int>(corners[0][0] + size[0] - 1, corners[0][1] + size[1] - 1, corners[0][2]);
                corners[3] = plasma::Vector<3, int>(corners[0][0], corners[0][1] + size[1] - 1, corners[0][2]);
                for (int i = 0; i < 4; i++)
                    dungeon.inverseTransform(corners[i][0], corners[i][1], corners[i][2]);
                if (size[0] * size[1] > PatrolLeaderMinimumRoomArea && !styles.empty()) {
                    Dungeon::Style &style = styles[rand() % styles.size()];
                    if (!style.guardRaces.empty()) {
                        int start = rand() % 4;
                        Spawn *leader = new Spawn;
                        // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                        plasma::Vector<3, int> &corner = corners[start % 4];
                        leader->position = plasma::Vector<3, Fixed>(x + corner[0] * 10 + 5, y + corner[1] * 10 + 5,
                                                                    bestDepth + corner[2] * 10 + 1);
                        leader->level = level;
                        if (large) {
                            leader->hostilityType = HostilityFriendlyNpc;
                            leader->race = RaceElfMale + rand() % 2;
                        } else {
                            leader->hostilityType = HostilityEnemy;
                            leader->appearance.appearanceFlags |= (1 << AppearanceFlagMissionLevel);
                            leader->race = style.guardRaces[rand() % style.guardRaces.size()];
                            leader->rarity = (unsigned char)dungeonRarity;
                        }
                        SequentialBehavior *sequence = new SequentialBehavior;
                        sequence->m_behaviors.push_back(new CombatBehavior(20.0f));
                        WalkPathBehavior *walk = new WalkPathBehavior(2.0f);
                        sequence->m_behaviors.push_back(walk);
                        switch (rand() % 3) {
                        case 0:
                            for (int k = 0; k < 4; k++, start++) {
                                plasma::Vector<3, int> &point = corners[start % 4];
                                // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                                walk->m_path.push_back(plasma::Vector<3, Fixed>(
                                    x + point[0] * 10 + 5, y + point[1] * 10 + 5, bestDepth + point[2] * 10 + 1));
                            }
                            break;
                        case 1:
                            for (int k = 0; k < 4; k++, start++) {
                                plasma::Vector<3, int> &point = corners[3 - start % 4];
                                walk->m_path.push_back(plasma::Vector<3, Fixed>(
                                    x + point[0] * 10 + 5, y + point[1] * 10 + 5, bestDepth + point[2] * 10 + 1));
                            }
                            break;
                        case 2: {
                            // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                            walk->m_path.push_back(plasma::Vector<3, Fixed>(
                                x + corner[0] * 10 + 5, y + corner[1] * 10 + 5, bestDepth + corner[2] * 10 + 1));
                            plasma::Vector<3, int> &next = corners[(start + 1) % 4];
                            // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                            walk->m_path.push_back(plasma::Vector<3, Fixed>(x + next[0] * 10 + 5, y + next[1] * 10 + 5,
                                                                            bestDepth + next[2] * 10 + 1));
                            plasma::Vector<3, int> &opposite = corners[(start + 2) % 4];
                            // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                            walk->m_path.push_back(plasma::Vector<3, Fixed>(
                                x + opposite[0] * 10 + 5, y + opposite[1] * 10 + 5, bestDepth + opposite[2] * 10 + 1));
                            walk->m_path.push_back(plasma::Vector<3, Fixed>(x + next[0] * 10 + 5, y + next[1] * 10 + 5,
                                                                            bestDepth + next[2] * 10 + 1));
                            break;
                        }
                        }
                        leader->m_behavior = sequence;
                        leader->spawnRadius = 150.0f;
                        int potions = rand() % 2;
                        Item potion;
                        potion.level = (short)leader->level;
                        potion.category = ItemCategoryConsumable;
                        potion.id = ConsumableLifePotion;
                        for (int k = potions; k > 0; k--)
                            leader->inventory.add(potion);
                        leader->creatureId =
                            generationKey(zone->m_position[0], zone->m_position[1], (int)zone->m_spawns.size());
                        zone->m_spawns.push_back(leader);
                        if (!large && !style.followerRaces.empty()) {
                            // Followers of other races keep to the guard.
                            for (int k = rand() % PatrolFollowerCountRange + 1; k > 0; k--) {
                                Spawn *follower = new Spawn;
                                follower->position = leader->position;
                                follower->level = leader->level;
                                follower->hostilityType = HostilityEnemy;
                                follower->appearance.appearanceFlags |= (1 << AppearanceFlagMissionLevel);
                                follower->race = style.followerRaces[rand() % style.followerRaces.size()];
                                follower->rarity = leader->rarity;
                                SequentialBehavior *behaviors = new SequentialBehavior;
                                behaviors->m_behaviors.push_back(new CombatBehavior(20.0f));
                                CompanionBehavior *companion = new CompanionBehavior;
                                companion->m_ownerId = leader->creatureId;
                                behaviors->m_behaviors.push_back(companion);
                                WalkPathBehavior *home = new WalkPathBehavior(2.0f);
                                home->m_path.push_back(leader->position);
                                behaviors->m_behaviors.push_back(home);
                                follower->m_behavior = behaviors;
                                follower->multipliers.damage *= 0.5f;
                                follower->spawnRadius = 150.0f;
                                zone->m_spawns.push_back(follower);
                            }
                        }
                    }
                }
                if (!races.empty() && !room.guard) {
                    // Groups of two or three standing in a circle at successive corners.
                    int groups = rand() % 2 + 1;
                    int start = rand() % 4;
                    if (size[0] * size[1] > 7)
                        groups++;
                    for (int g = groups; g > 0; g--, start++) {
                        int count = rand() % 2 + 2;
                        plasma::Vector<3, int> &corner = corners[start % 4];
                        for (int i = 0; i < count; i++) {
                            float angle = (float)(i * 2 * 3.141592653589793 / count);
                            // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                            Spawn *member = new Spawn;
                            // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                            member->position = plasma::Vector<3, Fixed>(
                                (float)(x + corner[0] * 10 + 5) + cos(angle) * 2.0f,
                                (float)(y + corner[1] * 10 + 5) + sin(angle) * 2.0f, bestDepth + corner[2] * 10 + 1);
                            member->rotation = (float)(angle / 3.141592653589793 * 180.0 + 90.0);
                            member->level = level;
                            if (large) {
                                member->hostilityType = HostilityFriendlyNpc;
                                member->race = RaceElfMale + rand() % 2;
                            } else {
                                member->hostilityType = HostilityEnemy;
                                member->appearance.appearanceFlags |= (1 << AppearanceFlagMissionLevel);
                                member->race = races[rand() % races.size()];
                                member->rarity = (unsigned char)dungeonRarity;
                            }
                            SequentialBehavior *behaviors = new SequentialBehavior;
                            behaviors->m_behaviors.push_back(new CombatBehavior(20.0f));
                            WalkPathBehavior *home = new WalkPathBehavior(2.0f);
                            home->m_path.push_back(member->position);
                            behaviors->m_behaviors.push_back(home);
                            member->m_behavior = behaviors;
                            // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                            member->spawnRadius = 150.0f;
                            member->multipliers.damage *= 0.75f;
                            int potions = rand() % 2;
                            Item potion;
                            potion.level = (short)member->level;
                            potion.category = ItemCategoryConsumable;
                            potion.id = ConsumableLifePotion;
                            for (int k = potions; k > 0; k--)
                                member->inventory.add(potion);
                            zone->m_spawns.push_back(member);
                        }
                    }
                    // Another circle in the middle of a large room.
                    if (size[0] > 2 && size[1] > 2 && rand() % 2) {
                        plasma::Vector<3, int> middle = (corners[0] + corners[2]) / 2;
                        if (dungeon.cell(middle[0], middle[1], middle[2]).kind == DungeonCellCorridor) {
                            int count = rand() % 2 + 2;
                            for (int i = 0; i < count; i++) {
                                float angle = (float)(i * 2 * 3.141592653589793 / count);
                                // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                                Spawn *member = new Spawn;
                                // Dungeon layout: cell-relative room, corridor and entrance offsets in the ten-block grid.
                                member->position =
                                    plasma::Vector<3, Fixed>((float)(x + middle[0] * 10 + 5) + cos(angle) * 2.0f,
                                                             (float)(y + middle[1] * 10 + 5) + sin(angle) * 2.0f,
                                                             bestDepth + middle[2] * 10 + 1);
                                member->rotation = (float)(angle / 3.141592653589793 * 180.0 + 90.0);
                                member->level = level;
                                if (large) {
                                    member->hostilityType = HostilityFriendlyNpc;
                                    member->race = RaceElfMale + rand() % 2;
                                } else {
                                    member->hostilityType = HostilityEnemy;
                                    member->appearance.appearanceFlags |= (1 << AppearanceFlagMissionLevel);
                                    member->race = races[rand() % races.size()];
                                    member->rarity = (unsigned char)dungeonRarity;
                                }
                                member->multipliers.damage *= 0.75f;
                                SequentialBehavior *behaviors = new SequentialBehavior;
                                behaviors->m_behaviors.push_back(new CombatBehavior(20.0f));
                                WalkPathBehavior *home = new WalkPathBehavior(2.0f);
                                home->m_path.push_back(member->position);
                                behaviors->m_behaviors.push_back(home);
                                member->m_behavior = behaviors;
                                member->spawnRadius = 150.0f;
                                int potions = rand() % 2;
                                Item potion;
                                potion.level = (short)member->level;
                                potion.category = ItemCategoryConsumable;
                                potion.id = ConsumableLifePotion;
                                for (int k = potions; k > 0; k--)
                                    member->inventory.add(potion);
                                zone->m_spawns.push_back(member);
                            }
                        }
                    }
                }
            }
        }
    }
}

namespace {
enum {
    PopulationGroundEscapeStepLimit = 100
};

// Patch 723 (the player: "Make it so npc's of the new races we made can spawn. Good and bad. I don't think they
// spawn anywhere right now"): the four folk of the creation screen (Vulpine, Treant, Tideborn, Avian) had
// only a few fixed keepers and courtiers. In a living world about one in four of the people a zone is
// generated with, townsfolk, travellers, camp folk and the hostile bands alike, is now one of them, of the
// same sex (so a name still fits its body), in that folk's own colours. Which ones is a hash of the
// creature's id and the world's seed: no rand() draw, the same on every load and for every player. The
// starting ward's own cast keep the faces they were written with. `bare` is the look before Alpha's draw.
void folkAbroad(const World &w, Spawn &s, const Creature::Appearance &bare)
{
    if (!w.m_livingGeography || (s.hostilityType != HostilityFriendlyNpc && s.hostilityType != HostilityEnemy))
        return;
    if ((s.questZone[2] & 0xffff0000) == 0x57440000)   // WollayResidents.cpp ResidentTag
        return;
    int sex = 0;
    switch (s.race) {
    case RaceElfMale: case RaceHumanMale: case RaceDwarfMale: case RaceGoblinMale: case RaceOrcMale:
    case RaceLizardmanMale: case RaceFrogmanMale: sex = 0; break;
    case RaceElfFemale: case RaceHumanFemale: case RaceDwarfFemale: case RaceGoblinFemale: case RaceOrcFemale:
    case RaceLizardmanFemale: case RaceFrogmanFemale: sex = 1; break;
    default: return;
    }
    unsigned h = unsigned(s.creatureId) ^ unsigned(s.creatureId >> 32) * 0x9e3779b9u ^ unsigned(w.m_generationSeed) * 0x85ebca6bu ^ 0x666f6c6bu;
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
    if (h % 100u >= 24u)
        return;
    static const int kinds[4] = {RaceVulpinMale, RaceBarkinMale, RaceTidekinMale, RacePlumekinMale};
    static const unsigned char tones[4][3][3] = {
        {{196, 84, 32}, {142, 62, 30}, {236, 232, 224}},      // Vulpine: red, russet, arctic
        {{72, 132, 52}, {112, 150, 60}, {166, 124, 44}},      // Treant: leaf, moss, autumn
        {{40, 124, 132}, {34, 74, 144}, {222, 112, 92}},      // Tideborn: teal, deep blue, coral
        {{152, 112, 72}, {236, 236, 232}, {122, 122, 132}}};  // Avian: barn, snowy, grey
    const unsigned kind = (h >> 8) % 4u;
    const unsigned char *t = tones[kind][(h >> 11) % 3u];
    Creature::PlayerData own;
    own.race = -1;
    own.face = int((h >> 14) % 30u);
    own.haircut = int((h >> 20) % 30u);
    own.hairColor = plasma::Vector<3, unsigned char>(t[0], t[1], t[2]);
    int race = kinds[kind] + sex;
    Creature::Appearance look = bare;
    fillAppearance(race, look, &own);
    s.race = race;
    s.appearance = look;
}
}

// Populates a zone afresh with a band of humanoids: not the spawn point's zone, not while a
// creature made from one of its spawns lives, not within 100 blocks of a player, and only where
// the landscape has a record. The zone's spawns past its first m_baseSpawnCount are replaced: a
// leader of a random humanoid race at the zone's centre, walking a path of 20 random points, and
// up to three followers (rarely more than one) that keep with it. The level is drawn from the
// players' level range; days is added to the zone's m_populationDays.
void World::populateZone(Zone *zone, int days)
{
    if (wick::standalone() || (zone && ((m_vigil && vigil::district(zone->m_position[0],zone->m_position[1])>=0) ||
                                         (m_wick && wick::district(zone->m_position[0],zone->m_position[1])>=0)))) return;
    Region::Cell *cell = getCell(zone->m_position[0], zone->m_position[1]);
    if (!cell || cell->kind)
        return;
    plasma::Vector<2, int> spawnZone((int)m_spawnPoint[0] / 256, (int)m_spawnPoint[1] / 256);
    if (zone->m_position == spawnZone)
        return;
    for (int i = zone->m_baseSpawnCount; i < (int)zone->m_spawns.size(); i++) {
        std::map<long long, Creature *>::iterator it = m_creatures.find(zone->m_spawns[i]->creatureId);
        if (it != m_creatures.end() && it->second)
            return;
    }

    plasma::Vector<3, Fixed> centre(zone->m_position[0] * 256 + (BlocksPerZone / 2),
                                    zone->m_position[1] * 256 + (BlocksPerZone / 2), 0);
    int centreX = (int)centre[0];
    int centreY = (int)centre[1];
    Field *field = getField(centreX, centreY, zone);
    centre[2] = field->m_baseZ + field->m_size;
    for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); ++it) {
        if (it->second && it->second->m_entityData.hostilityType == HostilityPlayer) {
            plasma::Vector<3, float> offset(it->second->m_entityData.position - centre);
            if (offset.squaredLength() < 10000.0f)
                return;
        }
    }
    if (!nearestRegionRecord(centreX, centreY))
        return;

    int level = wollay::encounterLevel(m_generationSeed, centreX, centreY, rand(),m_compactSettlements,m_livingGeography);

    zone->m_populationDays += days;
    for (int i = zone->m_baseSpawnCount; i < (int)zone->m_spawns.size(); i++)
        delete zone->m_spawns[i];
    zone->m_spawns.resize(zone->m_baseSpawnCount);

    std::vector<int> races;
    races.push_back(RaceElfMale);
    races.push_back(RaceDwarfMale);
    races.push_back(RaceOrcMale);
    races.push_back(RaceGoblinMale);
    races.push_back(RaceLizardmanMale);
    races.push_back(RaceUndeadMale);
    races.push_back(RaceHumanMale);
    races.push_back(RaceFrogmanMale);
    races.push_back(RaceGnobold);
    races.push_back(RaceGnoll);
    races.push_back(RaceSpikeCreature);
    races.push_back(RaceWitch);
    races.push_back(RaceWizard);
    // Revision 7 reweights the same draw (casters uncommon) and thins the bands (WanderingBands.h).
    const bool weighedBands = m_livingGeography && m_marketTerritories >= 7;
    const unsigned bandDraw = unsigned(rand());
    int race = weighedBands ? bands::race(bandDraw) : races[bandDraw % races.size()];

    Spawn *leader = new Spawn;
    leader->hostilityType = rand() % 2 ? HostilityEnemy : HostilityFriendlyNpc;
    // The starter meadow is never roamed by a hostile band; it is a travelling party there.
    if (weighedBands && leader->hostilityType == HostilityEnemy && bands::starterSafe(centreX, centreY))
        leader->hostilityType = HostilityFriendlyNpc;
    const bool bandKept = !weighedBands ||
        bands::kept(unsigned(m_generationSeed), zone->m_position[0], zone->m_position[1],
                    leader->hostilityType == HostilityEnemy);
    leader->position = centre;
    leader->race =
        randomRaceVariant((int)leader->position[0], (int)leader->position[1], (int)leader->position[2], race);
    leader->level = level;
    leader->rarity = ItemRarityWhite;
    SequentialBehavior *sequence = new SequentialBehavior;
    sequence->m_behaviors.push_back(new CombatBehavior(20.0f));
    sequence->m_behaviors.push_back(new LookAtPlayerBehavior);
    WalkPathBehavior *walk = new WalkPathBehavior(10.0f);
    wollay::TownPlan ward{};
    freight::Site receiving;
    if(m_livingGeography && leader->hostilityType==HostilityEnemy) {
        auto *record=getRecord(centreX/BlocksPerSceneryRecord,centreY/BlocksPerSceneryRecord);
        if(record && record->kind==Region::Record::SceneryCity) {
            ward=wollay::townPlan(record->seed,int(record->center[0]),int(record->center[1]),record->radius);
            if(ward.compact)receiving=freight::site(*this,*record);
        }
    }
    const bool insideWard=wollay::inhabitedApproach(ward,receiving,centreX,centreY);
    const bool wildField=leader->hostilityType==HostilityEnemy && zone->m_arenaKind;
    const auto matchField=wollay::arenaSite(*zone);
    bool missingBank=false;
    if(wildField) {
        plasma::Vector<3,Fixed> foot;
        missingBank=!wollay::beacon_boundary::outsideFooting(*this,*zone,matchField,centre,foot);
        if(!missingBank) {
            centre=foot;centreX=int(foot[0]);centreY=int(foot[1]);leader->position=foot;
        }
    }
    auto safeLeg=[&](int x,int y,int tx,int ty) {
        return wollay::outsideTownRoute(ward,receiving,x,y,tx,ty) &&
               (!wildField || wollay::beacon_boundary::outsideLeg(matchField,x,y,tx,ty));
    };
    // Twenty random points of the zone (16 blocks from its edges), each raised from the centre
    // column's m_groundZ out of the ground.
    for (int i = 20; i > 0; i--) {
        plasma::Vector<3, Fixed> point;
        point[1] = zone->m_position[1] * 256 + 16 + rand() % 224;
        point[0] = zone->m_position[0] * 256 + 16 + rand() % 224;
        point[2] = getField(centreX, centreY, zone)->m_groundZ;
        for (int step = 0; step < PopulationGroundEscapeStepLimit; step++) {
            int type = getBlock(point[0], point[1], point[2], zone).type & ~BlockFlagMask;
            if (type == BlockAir || type == BlockWater)
                break;
            point[2] = point[2] + 1;
        }
        if(ward.compact || wildField) {
            const int px=int(point[0]),py=int(point[1]);
            if(insideWard || missingBank || !safeLeg(centreX,centreY,px,py))continue;
            if(!walk->m_path.empty()) {
                const auto &last=walk->m_path.back();
                if(!safeLeg(int(last[0]),int(last[1]),px,py))
                    walk->m_path.push_back(centre);
            }
        }
        walk->m_path.push_back(point);
    }
    const bool civilizedParty=insideWard || (ward.compact && walk->m_path.empty());
    const bool absentFieldParty=wildField && (missingBank || walk->m_path.empty());
    // Close the circuit along a previously checked spoke. A party may still
    // use the hunting ground outside this gate without crossing the market.
    if((ward.compact || wildField) && !civilizedParty && !absentFieldParty) {
        const auto &last=walk->m_path.back(),&first=walk->m_path.front();
        if(!safeLeg(int(last[0]),int(last[1]),int(first[0]),int(first[1])))
            walk->m_path.push_back(centre);
    }
    sequence->m_behaviors.push_back(walk);
    sequence->m_behaviors.push_back(new RandomWalkBehavior);
    leader->m_behavior = sequence;
    leader->creatureId =
        ((long long)zone->m_position[1] * 65536 + zone->m_position[0]) * 256 + (int)zone->m_spawns.size() - zone->m_crownHomeCount - zone->m_depthFixedCount - zone->m_redWatch.count - zone->m_harborCrewCount - zone->m_scarPeopleCount;
    int potions = rand() % 2;
    Item potion;
    potion.level = (short)leader->level;
    potion.category = ItemCategoryConsumable;
    potion.id = ConsumableLifePotion;
    for (int i = potions; i > 0; i--)
        leader->inventory.add(potion);
    zone->m_spawns.push_back(leader);

    int followers = (int)(pow(rand() / float(RAND_MAX), 2.0f) * 4.0f);
    for (int i = 1; i <= followers; i++) {
        Spawn *follower = new Spawn;
        follower->hostilityType = leader->hostilityType;
        follower->position = leader->position;
        // The leader's position, not the follower's, moves on by one block in x every other follower and
        // in y every second one.
        leader->position[0] += Fixed(i % 2);
        leader->position[1] += Fixed(i / 2);
        follower->race =
            randomRaceVariant((int)follower->position[0], (int)follower->position[1], (int)follower->position[2], race);
        follower->level = leader->level;
        follower->rarity = leader->rarity;
        SequentialBehavior *followerSequence = new SequentialBehavior;
        followerSequence->m_behaviors.push_back(new CombatBehavior(20.0f));
        followerSequence->m_behaviors.push_back(new LookAtPlayerBehavior);
        followerSequence->m_behaviors.push_back(new CompanionBehavior(leader->creatureId));
        followerSequence->m_behaviors.push_back(new WalkPathBehavior(*walk));
        followerSequence->m_behaviors.push_back(new RandomWalkBehavior);
        follower->m_behavior = followerSequence;
        for (int k = rand() % 2; k > 0; k--)
            follower->inventory.add(potion);
        zone->m_spawns.push_back(follower);
    }

    for (int i = zone->m_baseSpawnCount; i < (int)zone->m_spawns.size(); i++) {
        Spawn *member=zone->m_spawns[i];
        if(absentFieldParty)member->spawnRadius=0.f;
        if (m_livingGeography && member->hostilityType==HostilityEnemy &&
            (civilizedParty || wollay::crownCivicGround(int(member->position[0]),int(member->position[1])) ||
             (m_hasMarketWard && wollay::pilgrimYard(wollay::crownPlan(m_generationSeed,true),int(member->position[0]),int(member->position[1])))))
            member->spawnRadius=0.f;
        zone->m_spawns[i]->creatureId =
            ((long long)zone->m_position[1] * GeneratedCreatureZoneRadix + zone->m_position[0]) *
                GeneratedCreatureIndexRadix +
            i - zone->m_crownHomeCount - zone->m_depthFixedCount - zone->m_redWatch.count - zone->m_harborCrewCount - zone->m_scarPeopleCount;
        const Creature::Appearance bare = zone->m_spawns[i]->appearance;
        fillAppearance(zone->m_spawns[i]->race, zone->m_spawns[i]->appearance, 0);
        folkAbroad(*this, *zone->m_spawns[i], bare);
        equip(zone->m_spawns[i], false);
        if (weighedBands) {
            bands::unrobe(*member, member->creatureId);
            if (!bandKept) member->spawnRadius = 0.f;
        }
    }
}

namespace {
enum {
    FirelandsRegionChanceDenominator = 10
};
enum {
    RegionHeightRandomRange = 50
};
enum {
    RegionHeightMinimum = 20
};
enum {
    OceanHeightSubtraction = 100
};
enum {
    OceanDepthLimit = 100
};
enum {
    LandscapeCenterMargin = 512
};
enum {
    LandscapeCenterRandomRange = 15360
};
}

// Chooses the region's landscape parameters and a centre on the 2048-block grid. The spawn region
// keeps the world's spawn column and a positive count.
World::RegionRecord *World::generateRegionRecord(int x, int y)
{
    if (x < 0 || y < 0 || x >= 1024 || y >= 1024)
        return 0;
    if (m_regionRecords[x][y])
        // Region RNG seed mixes the region coordinates with multiplier 3 and salt 4234.
        return m_regionRecords[x][y];
    if (wick::standalone()) {
        auto *r=new RegionRecord{};
        r->seed=y*RegionsPerWorld+x+m_generationSeed;
        r->column={x*BlocksPerRegion+BlocksPerRegion/2,y*BlocksPerRegion+BlocksPerRegion/2};
        r->humidity=.47f;r->temperature=.49f;
        r->height=wick::ground(r->column[0],r->column[1])-1;
        m_regionRecords[x][y]=r;
        return r;
    }
    srand(y * 1024 + m_generationSeed * 3 + x + 4234);
    RegionRecord *record = new RegionRecord;
    record->seed = y * 1024 + x + m_generationSeed;
    record->firelands = false;
    bool atSpawn = x == (int)m_spawnPoint[0] / BlocksPerZone / ZonesPerRegion &&
                   y == (int)m_spawnPoint[1] / BlocksPerZone / ZonesPerRegion;
    if (rand() % 2 && !atSpawn) {
        // Climate distribution: independent humidity/temperature ranges for cold, temperate and firelands
        // regions.
        if (rand() % 2)
            record->humidity = rand() * 0.1f / float(RAND_MAX) + 0.9f;
        else
            record->humidity = rand() * 0.1f / float(RAND_MAX);
        if (rand() % 2)
            record->temperature = rand() * 0.1f / float(RAND_MAX) + 0.9f;
        else
            record->temperature = rand() * 0.1f / float(RAND_MAX);
    } else {
        record->humidity = rand() * 0.4f / float(RAND_MAX) + 0.3f;
        record->temperature = (float)(rand() * 0.4 / double(RAND_MAX) + 0.4f);
        if (!atSpawn && rand() % FirelandsRegionChanceDenominator == 0) {
            record->firelands = true;
            record->temperature = rand() * 0.2f / float(RAND_MAX) + 0.8f;
            record->humidity = rand() * 0.5f / float(RAND_MAX);
        }
    }
    if (atSpawn)
        record->column = plasma::Vector<2, int>((int)m_spawnPoint[0], (int)m_spawnPoint[1]);
    else {
        int columnY = y * BlocksPerRegion + rand() % LandscapeCenterRandomRange + LandscapeCenterMargin;
        int columnX = x * BlocksPerRegion + LandscapeCenterMargin + rand() % LandscapeCenterRandomRange;
        record->column = plasma::Vector<2, int>(columnX, columnY);
    }
    record->column[0] = record->column[0] / 2048 * 2048 + 1024;
    // Noise field coefficients: coordinate frequency, independent channel offsets and output
    // amplitude.
    record->column[1] = record->column[1] / 2048 * 2048 + 1024;
    // Noise field coefficients: coordinate frequency, independent channel offsets and output
    // amplitude.
    float baseHeight = (noise(x * 1.4 + m_generationSeed, y * 1.4 + m_generationSeed + 843.0) + 1.0f) * 100.0f - 70.0f;
    baseHeight += noise(x * 4.0 + m_generationSeed, y * 4.0 + m_generationSeed + 843.0) * 30.0f;
    record->height = (int)baseHeight;
    if (record->height <= 0) {
        record->firelands = false;
        if (atSpawn) {
            record->height = rand() % RegionHeightRandomRange + RegionHeightMinimum;
        } else {
            record->height -= OceanHeightSubtraction;
            if (record->height < -100)
                record->height = -OceanDepthLimit;
            if (rand() % 2) {
                record->humidity = rand() * 0.4f / float(RAND_MAX) + 0.3f;
                record->temperature = (float)(rand() * 0.4 / double(RAND_MAX) + 0.4f);
            } else {
                record->humidity = rand() * 0.1f / float(RAND_MAX) + 0.9f;
                record->temperature = rand() * 0.1f / float(RAND_MAX) + 0.9f;
            }
        }
    }
    m_regionRecords[x][y] = record;
    return record;
}

// A scored position in a region's 8 x 8 record grid or its 64 x 64 zone grid. Both sort instances
// compare the score alone.
struct ScoredRegionCell {
    float score;
    plasma::Vector<2, int> cell;
    ScoredRegionCell(float score, const plasma::Vector<2, int> &cell)
        : score(score),
          cell(cell)
    {}
};

namespace {
enum {
    HangingVineChanceDenominator = 20
};
enum {
    HangingVineLengthRange = 10
};
}

// A blob of foliage around (x, y, z): a flattened ellipsoid of the given radius and height whose
// top is bumped by noise, shaded from color at the bottom to lightColor at the top, of
// destructible type 8 blocks; interior blocks are kept. Foliage of kind 4 trees now and then drops
// a hanging vine below a block.
void World::growFoliage(int x, int y, int z, float radius, float height, plasma::Vector<3, float> color,
                        plasma::Vector<3, float> lightColor, int kind, Zone *zone, wollay::WildForm habitat)
{
    const auto &look=wollay::wildLook(habitat);
    double centerX = x + 0.5;
    double centerY = y + 0.5;
    double centerZ = z + 0.5;
    int seedX = rand();
    int seedY = rand();
    for (int i = (int)(centerX - radius - 1.0); i <= centerX + radius + 1.0; i++) {
        // Foliage crown outline noise scales/amplitudes.
        for (int j = (int)(centerY - radius - 1.0); j <= centerY + radius + 1.0; j++) {
            float bump = (float)(noise(i * 0.04 + seedX, j * 0.04 + seedY) * 0.5 +
                                 noise(i * 0.1 + seedX, j * 0.1 + seedY) * 0.3f);
            double across = ((j - centerY) / radius) * ((j - centerY) / radius) +
                            ((i - centerX) / radius) * ((i - centerX) / radius);
            // At a forest edge, low pendant clusters alternate with broad
            // sprays of spring flowers. Leave the native vine draw count alone.
            const unsigned patch=habitat==wollay::WildForm::None?0u:
                wollay::landHash(unsigned(seedX),i/3,j/3);
            if(kind!=4) {
                if(look.kind==wollay::Frostbloom)
                    bump+=float(across)*(look.form==wollay::Aspect::Basin?.64f:.30f);
                else if(look.kind==wollay::Emberpine)
                    bump-=float(across)*.38f;
            }
            // Tree shape profile: Foliage vertical aspect ratio.
            for (int k = (int)(centerZ + height + 1.0); k >= centerZ - height - 1.0; k--) {
                double up = (k - centerZ) / height * 1.8f + bump;
                if (up * up + across > 1.0)
                    continue;
                if (getBlock(i, j, k, zone).type & (1 << BlockFlagInterior))
                    continue;
                float shade = (float)((up + 1.0) * 0.5);
                if (shade < 0.0f)
                    shade = 0.0f;
                else if (shade > 1.0f)
                    shade = 1.0f;
                plasma::Vector<3, float> leaf = color * (1.0f - shade) + lightColor * shade;
                if((patch&7u)==3u && shade>.56f && up*up+across>.55)
                    for(int c=0;c<3;++c)leaf[c]=leaf[c]*.20f+wollay::wildChannel(look.bloom,c)*.8f;
                for (int c = 0; c < 3; c++) {
                    if (leaf[c] < 0.0f)
                        leaf[c] = 0.0f;
                    if (leaf[c] > 255.0f)
                        leaf[c] = 255.0f;
                }
                setBlock(i, j, k,
                         Block(plasma::Vector<3, unsigned char>(leaf), BlockLeaves | (1 << BlockFlagDestructible)),
                         zone);
                if (kind == 4 && rand() % HangingVineChanceDenominator == 0) {
                    // A hanging vine.
                    int length = rand() % HangingVineLengthRange;
                    if (rand() % 4 == 0)
                        length *= 2;
                    for (int h = k - 1; length > 0; length--, h--) {
                        if (getBlock(i, j, h, zone).type & (1 << BlockFlagInterior))
                            // Tree shape profile: Vine shading vertical aspect ratio.
                            continue;
                        float vineShade = (float)(((h - centerZ) / height * 1.8f + bump + 1.0) * 0.5);
                        if (vineShade < 0.0f)
                            vineShade = 0.0f;
                        else if (vineShade > 1.0f)
                            vineShade = 1.0f;
                        plasma::Vector<3, float> vine = color * (1.0f - vineShade) + lightColor * vineShade;
                        for (int c = 0; c < 3; c++) {
                            if (vine[c] < 0.0f)
                                vine[c] = 0.0f;
                            if (vine[c] > 255.0f)
                                vine[c] = 255.0f;
                        }
                        setBlock(
                            i, j, h,
                            Block(plasma::Vector<3, unsigned char>(vine), BlockLeaves | (1 << BlockFlagDestructible)),
                            zone);
                    }
                }
            }
        }
    }
}

// A region cell with its squared distance from a zone; sorting compares the integer distance.
struct CellDistance {
    plasma::Vector<2, int> cell;
    int distanceSquared;
    CellDistance(const plasma::Vector<2, int> &cell, int distanceSquared)
        : cell(cell),
          distanceSquared(distanceSquared)
    {}
};

// A zone of a square with its weight for a mission (the code sort instance compares the weight
// alone, largest first).
struct WeightedZone {
    plasma::Vector<2, int> zone;
    float weight;
    WeightedZone(const plasma::Vector<2, int> &zone, float weight)
        : zone(zone),
          weight(weight)
    {}
};

namespace {
enum {
    InvasionKillCountRange = 8
};
enum {
    InvasionMinimumKills = 25
};
enum {
    CaveInvasionKillCountRange = 5
};
enum {
    CaveInvasionMinimumKills = 10
};
enum {
    RiverInvasionMinimumKills = 15
};
enum {
    GangKillCountRange = 5
};
enum {
    GangMinimumKills = 6
};
enum {
    DefaultMissionKillCountRange = 10
};
enum {
    DefaultMissionMinimumKills = 10
};
}

// Gives an 8 x 8 zone square (x, y) a new mission (only for a named world): the creatures of its
// previous mission (AppearanceFlagTinted, home in the square) are deleted, its zones lose their
// added spawns, and the kind is drawn from the square's scenery: 1 (its monster) where it has
// none, 9, 3 or 4 for kind 1, 5 otherwise. The kinds 7, 10 and 11 target a hostile race with a
// kill count, 1 the square's monster; the others pick the zone most inside the square's shape for
// their target race. The mission goes to the clients in updates.
void World::generateMission(int x, int y, ServerUpdates *updates)
{
    if (wick::standalone()) return;
    if (m_name.empty())
        return;

    std::list<std::map<long long, Creature *>::iterator> stale;
    for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); ++it) {
        if (it->second->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagMissionResident)) {
            if (it->second->m_entityData.spawnSlot[0] / ZonesPerSceneryRecord == x &&
                it->second->m_entityData.spawnSlot[1] / ZonesPerSceneryRecord == y) {
                delete it->second;
                stale.push_back(it);
            }
        }
    }
    for (std::list<std::map<long long, Creature *>::iterator>::iterator it = stale.begin(); it != stale.end(); ++it)
        m_creatures.erase(*it);

    for (int zoneX = x * ZonesPerSceneryRecord; zoneX < x * ZonesPerSceneryRecord + ZonesPerSceneryRecord; zoneX++) {
        for (int zoneY = y * ZonesPerSceneryRecord; zoneY < y * ZonesPerSceneryRecord + ZonesPerSceneryRecord;
             zoneY++) {
            Zone *zone = this->zone(zoneX, zoneY);
            if (!zone)
                continue;
            late_spawns::Keep late(*this, *zone); // patch 723: not the works' people
            for (int i = zone->m_baseSpawnCount; i < (int)zone->m_spawns.size(); i++)
                delete zone->m_spawns[i];
            zone->m_spawns.resize(zone->m_baseSpawnCount);
        }
    }

    Region::Record *record = getRecord(x, y);
    if (!record)
        return;
    record->mission.kind = MissionNone;
    record->mission.progress = MissionNotStarted;
    record->mission.killCount = 0;
    record->mission.targetKillCount = 0;
    if (record->kind == Region::Record::SceneryPortal)
        return;

    std::vector<int> kinds;
    if (record->kind == Region::Record::SceneryCastle) {
        kinds.push_back(MissionDungeon);
    } else if (record->kind == Region::Record::SceneryCity) {
        kinds.push_back(MissionVillageInvasion);
        kinds.push_back(MissionVillageMonster);
        kinds.push_back(MissionVillageRareBoss);
    } else if (record->kind == Region::Record::SceneryNone) {
        kinds.push_back(MissionMonster);
    } else {
        kinds.push_back(MissionDungeon);
    }
    int kind = kinds[rand() % kinds.size()];

    int lowestLevel = 0;
    int highestLevel = 0;
    std::list<Creature *> players;
    for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); ++it) {
        if (it->second && it->second->m_entityData.hostilityType == HostilityPlayer) {
            players.push_back(it->second);
            if (lowestLevel == 0 || it->second->m_entityData.level < lowestLevel)
                lowestLevel = it->second->m_entityData.level;
            if (highestLevel == 0 || it->second->m_entityData.level > highestLevel)
                highestLevel = it->second->m_entityData.level;
        }
    }

    if (kind == MissionInvasion) {
        record->mission.race = randomHostileRace(x, y, highestLevel);
        record->mission.targetKillCount = rand() % InvasionKillCountRange + InvasionMinimumKills;
        record->mission.targetZone = plasma::Vector<2, int>(-1, -1);
    } else if (kind == MissionCaveInvasion) {
        record->mission.race = randomHostileRace(x, y, highestLevel);
        record->mission.targetKillCount = rand() % CaveInvasionKillCountRange + CaveInvasionMinimumKills;
        record->mission.targetZone = plasma::Vector<2, int>(-1, -1);
    } else if (kind == MissionRiverInvasion) {
        record->mission.race = randomHostileRace(x, y, highestLevel);
        record->mission.targetKillCount = rand() % 5 + RiverInvasionMinimumKills;
        record->mission.targetZone = plasma::Vector<2, int>(-1, -1);
    } else if (kind == MissionMonster) {
        record->mission.race = record->monster.race;
        record->mission.targetZone = record->monster.zone;
    } else {
        // The square's zones weighted by how far inside its shape their centres lie (doubled on every
        // other zone for kinds 12 and 13).
        std::vector<WeightedZone> zones;
        for (int i = 0; i < ZonesPerSceneryRecord; i++) {
            for (int j = 0; j < ZonesPerSceneryRecord; j++) {
                plasma::Vector<2, int> zone(x * ZonesPerSceneryRecord + i, y * ZonesPerSceneryRecord + j);
                float inside = 1.0f - record->shapeDistance(
                                          Fixed(x * BlocksPerSceneryRecord + (BlocksPerZone / 2) + i * BlocksPerZone),
                                          Fixed(y * BlocksPerSceneryRecord + (BlocksPerZone / 2) + j * BlocksPerZone));
                float weight = 0.0f >= inside ? 0.0f : inside * inside;
                if (weight > 0.0f) {
                    if ((kind == MissionGang || kind == MissionGangBoss) && (zone[1] + zone[0]) % 2 != 0)
                        weight *= 2.0f;
                    zones.push_back(WeightedZone(zone, weight));
                }
            }
        }
        if (zones.empty())
            return;
        std::sort(zones.begin(), zones.end(),
                  [](const WeightedZone &a, const WeightedZone &b) { return a.weight > b.weight; });
        plasma::Vector<2, int> target = zones[0].zone;
        if (kind == MissionVillageMonster) {
            record->mission.race = randomMonsterRace(x, y, highestLevel);
        } else if (kind == MissionRareBoss || kind == MissionVillageRareBoss) {
            record->mission.race =
                randomCreatureRace(target[0] * BlocksPerZone + (BlocksPerZone / 2),
                                   target[1] * BlocksPerZone + (BlocksPerZone / 2), (int)record->height, false);
        } else if (kind == MissionGang || kind == MissionGangBoss) {
            record->mission.race =
                randomCreatureRace(target[0] * BlocksPerZone + (BlocksPerZone / 2),
                                   target[1] * BlocksPerZone + (BlocksPerZone / 2), (int)record->height, true);
            if (kind == MissionGang)
                record->mission.targetKillCount = rand() % GangKillCountRange + GangMinimumKills;
        } else {
            record->mission.race = randomHostileRace(x, y, highestLevel);
            record->mission.targetKillCount = rand() % DefaultMissionKillCountRange + DefaultMissionMinimumKills;
        }
        record->mission.targetZone = target;
    }

    record->mission.seed = rand();
    record->mission.rarity = record->rarity;
    record->mission.level = kind == MissionDungeon ? record->level : highestLevel;
    record->mission.kind = kind;
    ServerUpdates::MissionPacket packet;
    packet.position = plasma::Vector<2, int>(x, y);
    packet.mission = record->mission;
    updates->missions.push_back(packet);
}

namespace {
enum {
    MonsterWeaponUpgradeChanceDenominator = 20
};
enum {
    MonsterArmorUpgradeChanceDenominator = 100
};
enum {
    MonsterSecondArmorUpgradeChanceDenominator = 1000
};
}

// Brings a loaded zone's spawns up to date (only for a named world): the spawns past the zone's
// first m_baseSpawnCount go, with the creatures made from them. Where the zone holds its 8 x 8
// square's monster, the monster is added as a new spawn in the zone's centre, with a weapon and an
// armour piece of its rarity or better; any other zone is populated afresh.
void World::refreshZonePopulation(Zone *zone)
{
    if (wick::standalone() || (zone && ((m_vigil && vigil::district(zone->m_position[0],zone->m_position[1])>=0) ||
                                         (m_wick && wick::district(zone->m_position[0],zone->m_position[1])>=0)))) return;
    if (m_name.empty())
        return;
    // Patch 723: a town's works, people and stock and the other late fixed spawns are not the bands'; they
    // are set aside here and stand again after the new bands (LateSpawns.h).
    late_spawns::Keep late(*this, *zone);

    // 2.2.19 (the player: "enemies can respawn in an area you just cleared"): the dawn's refresh makes these spawns
    // anew; one a traveler killed keeps resting (World::applyHit's rest of days) under the same creature id.
    std::map<long long, std::pair<int, int>> resting;
    if (m_livingGeography && m_marketTerritories >= 7)
        for (int i = zone->m_baseSpawnCount; i < (int)zone->m_spawns.size(); i++) {
            const Spawn *s = zone->m_spawns[i];
            if ((s->respawnTimeRemaining > 0 && s->deathDay >= m_day) || foe_rest::sealed(*s)) // 2.2.222: FoeRest.h
                resting[s->creatureId] = std::make_pair(s->respawnTimeRemaining, s->deathDay);
        }
    struct Rest {
        World &w;
        Zone *zone;
        std::map<long long, std::pair<int, int>> &held;
        ~Rest()
        {
            for (int i = zone->m_baseSpawnCount; i < (int)zone->m_spawns.size() && !held.empty(); i++) {
                auto found = held.find(zone->m_spawns[i]->creatureId);
                if (found == held.end()) continue;
                zone->m_spawns[i]->respawnTimeRemaining = found->second.first;
                zone->m_spawns[i]->deathDay = found->second.second;
            }
            (void)w;
        }
    } keep{*this, zone, resting};

    // 2.2.222 (the player: "I don't want them to just appear near"): a living creature a traveler could be looking
    // at is not taken away by the dawn's rebuild; it stays until it is let go out of sight, and the slot's new
    // spawn (the same creature id) stands only after that (FoeSpawns.h).
    std::vector<plasma::Vector<3, Fixed>> watchers;
    if (m_livingGeography)
        for (const auto &entry : m_creatures)
            if (entry.second && entry.second->m_entityData.hostilityType == HostilityPlayer)
                watchers.push_back(entry.second->m_entityData.position);
    const float watched = foe_spawn::widest();
    for (int i = zone->m_baseSpawnCount; i < (int)zone->m_spawns.size(); i++) {
        std::map<long long, Creature *>::iterator it = m_creatures.find(zone->m_spawns[i]->creatureId);
        bool seen = false;
        if (it != m_creatures.end() && it->second && it->second->m_entityData.hp > 0.f)
            for (const auto &at : watchers) {
                const float dx = float(it->second->m_entityData.position[0] - at[0]);
                const float dy = float(it->second->m_entityData.position[1] - at[1]);
                if (dx * dx + dy * dy < watched * watched) { seen = true; break; }
            }
        if (seen) it->second->m_despawnDistance = (std::max)(it->second->m_despawnDistance, watched);
        if (it != m_creatures.end() && it->second && !seen) {
            delete it->second;
            m_creatures.erase(zone->m_spawns[i]->creatureId);
        }
        delete zone->m_spawns[i];
    }
    zone->m_spawns.resize(zone->m_baseSpawnCount);

    // The players' level range (not used further).
    int lowestLevel = 0;
    int highestLevel = 0;
    for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); ++it) {
        Creature *creature = it->second;
        if (creature && creature->m_entityData.hostilityType == HostilityPlayer) {
            if (lowestLevel == 0 || creature->m_entityData.level < lowestLevel)
                lowestLevel = creature->m_entityData.level;
            if (highestLevel == 0 || creature->m_entityData.level > highestLevel)
                highestLevel = creature->m_entityData.level;
        }
    }

    Region::Record *record =
        getRecord(zone->m_position[0] / ZonesPerSceneryRecord, zone->m_position[1] / ZonesPerSceneryRecord);
    if (record && record->monster.race != MonsterState::NoRace && record->monster.zone == zone->m_position) {
        Spawn *monster = new Spawn;
        monster->hostilityType = HostilityEnemy;
        if (record->mission.kind == MissionMonster)
            monster->appearance.appearanceFlags |= (1 << AppearanceFlagMissionResident);
        monster->position = plasma::Vector<3, Fixed>(zone->m_position[0] * BlocksPerZone + (BlocksPerZone / 2),
                                                     zone->m_position[1] * BlocksPerZone + (BlocksPerZone / 2), 0);
        Field *field = getField((int)monster->position[0], (int)monster->position[1], zone);
        monster->position[2] = field->m_baseZ + field->m_size;
        monster->race = record->monster.race;
        monster->level = record->monster.level;
        monster->rarity = record->monster.rarity;

        int rarity = monster->rarity + 1;
        if (rand() % MonsterWeaponUpgradeChanceDenominator == 0)
            rarity++;
        if (rand() % MonsterArmorUpgradeChanceDenominator == 0)
            rarity++;
        if (rarity > ItemRarityYellow)
            rarity = ItemRarityYellow;
        monster->inventory.add(randomWeapon(monster->level, rarity, -1));
        rarity = monster->rarity + 1;
        if (rand() % 100 == 0)
            rarity++;
        if (rand() % MonsterSecondArmorUpgradeChanceDenominator == 0)
            rarity++;
        if (rarity > ItemRarityYellow)
            rarity = ItemRarityYellow;
        monster->inventory.add(randomArmor(monster->level, rarity, -1));

        SequentialBehavior *behavior = new SequentialBehavior;
        behavior->m_behaviors.push_back(new CombatBehavior(20.0f));
        behavior->m_behaviors.push_back(new RandomWalkBehavior);
        monster->m_behavior = behavior;
        fillAppearance(monster->race, monster->appearance, 0);
        equip(monster, false);
        monster->creatureId = ((long long)zone->m_position[1] * GeneratedCreatureZoneRadix + zone->m_position[0]) *
                                  GeneratedCreatureIndexRadix +
                              (int)zone->m_spawns.size() - zone->m_crownHomeCount - zone->m_depthFixedCount - zone->m_redWatch.count - zone->m_harborCrewCount - zone->m_scarPeopleCount;
        zone->m_spawns.push_back(monster);
    } else {
        populateZone(zone, 0);
    }
}

namespace {
enum {
    MonsterTargetZoneRandomRange = 4
};
enum {
    EasyMissionChanceDenominator = 6
};
enum {
    CityMissionEligibilityChanceDenominator = 50
};
enum {
    TemperateMinimumGenerationLevel = 1
};
enum {
    TemperateMaximumGenerationLevel = 10
};
enum {
    ColdMinimumGenerationLevel = 10
};
enum {
    ColdMaximumGenerationLevel = 20
};
enum {
    DesertMinimumGenerationLevel = 15
};
enum {
    DesertMaximumGenerationLevel = 25
};
enum {
    JungleMinimumGenerationLevel = 10
};
enum {
    JungleMaximumGenerationLevel = 20
};
enum {
    FirelandsMinimumGenerationLevel = 20
};
enum {
    FirelandsMaximumGenerationLevel = 30
};
}

// Populates a loaded region for the day (not when the world saves nothing or has no name). Each of
// its 8 x 8 squares loses its mission and monster; a square without scenery gets a new monster of
// a level for its landscape, placed in one of its zones; squares with scenery the strongest player
// can manage become mission candidates. Two missions go to candidate squares (favouring the ones
// near the strongest player's level) and two to monster squares (generateMission). Then every zone
// is brought up to date.
void World::populateRegion(int x, int y, ServerUpdates *updates)
{
    if (wick::standalone()) return;
    if (m_client || m_name.empty())
        return;
    Region *region = m_regions[x][y];
    if (!region)
        return;

    int lowestLevel = 0;
    int highestLevel = 0;
    std::list<Creature *> players;
    for (std::map<long long, Creature *>::const_iterator it = m_creatures.begin(); it != m_creatures.end(); ++it) {
        if (it->second && it->second->m_entityData.hostilityType == HostilityPlayer) {
            players.push_back(it->second);
            if (lowestLevel == 0 || it->second->m_entityData.level < lowestLevel)
                lowestLevel = it->second->m_entityData.level;
            if (highestLevel == 0 || it->second->m_entityData.level > highestLevel)
                highestLevel = it->second->m_entityData.level;
        }
    }

    std::vector<plasma::Vector<2, int>> easySquares;
    std::vector<plasma::Vector<2, int>> fittingSquares;
    std::vector<plasma::Vector<2, int>> monsterSquares;
    // The region's 8 x 8 squares: 64 zones a side, 8 zones a square.
    for (int i = 0; i < SceneryRecordsPerRegionAxis; i++) {
        for (int j = 0; j < SceneryRecordsPerRegionAxis; j++) {
            plasma::Vector<2, int> square(x * ZonesPerRegion / ZonesPerSceneryRecord + i,
                                          y * ZonesPerRegion / ZonesPerSceneryRecord + j);
            Region::Record *record = getRecord(square[0], square[1]);
            if (regionAtColumn((int)record->center[0], (int)record->center[1]) != region)
                continue;

            if (wollay::hasDungeon(record->kind)) {
                if (wollay::prepareDungeon(*record, m_day)) {
                    ServerUpdates::MissionPacket packet;
                    packet.position = square;
                    packet.mission = record->mission;
                    updates->missions.push_back(packet);
                }
                continue;
            }
            if (record->mission.kind != MissionNone) {
                record->mission.kind = MissionNone;
                record->mission.killCount = 0;
                ServerUpdates::MissionPacket packet;
                packet.position = square;
                packet.mission = record->mission;
                updates->missions.push_back(packet);
            }
            if (record->monster.race != MonsterState::NoRace) {
                record->monster.race = MonsterState::NoRace;
                record->monster.level = 0;
                record->monster.rarity = ItemRarityWhite;
            }

            if (record->kind == Region::Record::SceneryNone) {
                record->monster.level = wollay::encounterLevel(m_generationSeed,
                    square[0] * BlocksPerSceneryRecord + BlocksPerSceneryRecord / 2,
                    square[1] * BlocksPerSceneryRecord + BlocksPerSceneryRecord / 2, rand(),m_compactSettlements,m_livingGeography);
                record->monster.rarity = ItemRarityWhite;
                record->monster.race = randomMonsterRace(x, y, record->monster.level);
                int zoneY = square[1] * ZonesPerSceneryRecord + 2 + rand() % MonsterTargetZoneRandomRange;
                int zoneX = square[0] * ZonesPerSceneryRecord + 2 + rand() % MonsterTargetZoneRandomRange;
                record->monster.zone = plasma::Vector<2, int>(zoneX, zoneY);
                // Living worlds: the square's brute follows its rarity tier (CreatureRarity.h):
                // a rare troll, yeti or saurian holds one square in three on a given day, a
                // very rare golem, lich or demon one in four. The draws above are unchanged.
                if (m_livingGeography &&
                    !rarity::keeps(rarity::ofRace(record->monster.race),
                                   wollay::landHash(unsigned(m_generationSeed) ^ 0x524d4f4eu ^ unsigned(m_day) * 0x9e3779b9u,
                                                    square[0], square[1]))) {
                    record->monster.race = MonsterState::NoRace;
                    record->monster.level = 0;
                } else
                    monsterSquares.push_back(square);
            }
            if (record->kind != Region::Record::SceneryNone && record->kind != Region::Record::SceneryPortal &&
                record->level <= highestLevel + 2) {
                if (record->kind != Region::Record::SceneryCity ||
                    rand() % CityMissionEligibilityChanceDenominator == 0)
                    if (record->level < highestLevel - 2)
                        easySquares.push_back(square);
                    else
                        fittingSquares.push_back(square);
            }
        }
    }

    // Two missions: a fitting one, except one time in six (or when none fits) an easy one.
    for (int i = 0; i < 2; i++) {
        if ((rand() % EasyMissionChanceDenominator != 0 || easySquares.empty()) && !fittingSquares.empty()) {
            int index = rand() % fittingSquares.size();
            plasma::Vector<2, int> square = fittingSquares[index];
            fittingSquares.erase(fittingSquares.begin() + index);
            generateMission(square[0], square[1], updates);
        } else if (!easySquares.empty()) {
            int index = rand() % easySquares.size();
            plasma::Vector<2, int> square = easySquares[index];
            easySquares.erase(easySquares.begin() + index);
            generateMission(square[0], square[1], updates);
        }
    }
    for (int i = 0; i < 2 && !monsterSquares.empty(); i++) {
        int index = rand() % monsterSquares.size();
        plasma::Vector<2, int> square = monsterSquares[index];
        monsterSquares.erase(monsterSquares.begin() + index);
        generateMission(square[0], square[1], updates);
    }

    // 2.2.17 (freezes): the region's loaded zones are refreshed over the next steps, a few a step
    // (continuePopulation), instead of all on this frame. The region counts as populated at once.
    populationQueue()[this].push_back({x, y, 0});
    region->m_populated = true;
}

std::map<const World *, std::deque<World::PendingPopulation>> &World::populationQueue()
{
    static std::map<const World *, std::deque<PendingPopulation>> queue;
    return queue;
}

void World::continuePopulation()
{
    auto found = populationQueue().find(this);
    if (found == populationQueue().end()) return;
    auto &queue = found->second;
    int refreshed = 0;
    while (!queue.empty() && refreshed < 6) {
        auto &next = queue.front();
        Region *region = (next.x >= 0 && next.y >= 0 && next.x < 0x400 && next.y < 0x400) ? m_regions[next.x][next.y] : nullptr;
        if (!region || m_client || m_name.empty()) { queue.pop_front(); continue; }
        // The zones in the order the old loop visited them; a zone unloaded meanwhile is skipped.
        while (next.cell < 64 * 64 && refreshed < 6) {
            Zone *zone = region->m_zones[next.cell / 64][next.cell % 64];
            ++next.cell;
            if (zone) { refreshZonePopulation(zone); ++refreshed; }
        }
        if (next.cell >= 64 * 64) queue.pop_front();
    }
    if (queue.empty()) populationQueue().erase(found);
}

namespace {
enum {
    RegionSeedRange = 10000
};
enum {
    CityRadiusRandomRange = 200
};
enum {
    DungeonSeedRange = 10000000
};
enum {
    ScenerySeedIncrementRange = 50
};
enum {
    MaximumPortalRecords = 5
};
enum {
    RegionRarityLevelThreshold = 4
};
enum {
    RegionRarityChoiceCount = 5
};
enum {
    SceneryLevelProgressionDivisor = 64
};
enum {
    DungeonWhiteRarityLevelLimit = 5
};
enum {
    DungeonGreenRarityLevelLimit = 10
};
enum {
    DungeonBlueRarityLevelLimit = 15
};
enum {
    DungeonMidlevelRarityRange = 3
};
enum {
    DungeonPurpleRarityLevelLimit = 19
};
enum {
    DungeonHighlevelRarityRange = 4
};
enum {
    SceneryKindChoiceCount = 8
};
enum {
    RuinsRadiusRandomRange = 256
};
enum {
    SceneryMidlevelRarityRange = 3
};
enum {
    SceneryHighlevelRarityRange = 4
};
enum {
    CityQuarterCount = 4
};
enum {
    RuinsCenterEdgeMarginBlocks = 256
};
enum {
    CityMinimumRadius = 512
};
enum {
    CityCenterEdgeMarginBlocks = 256
};
enum {
    RuinsMinimumRadius = 256
};
}

// 2.2.12 (seas): a town's ground stands above the sea all round, 40 blocks past most of its
// radius, so no street or wall runs into the water. The sea beyond is its harbour.
static bool dryTownGround(World &w, int x, int y, float radius)
{
    const float reach = radius * .85f + 40.f;
    for (int i = 0; i < 12; ++i) {
        const float a = float(i) * 0.5235988f;
        if (w.terrainHeight(x + int(std::cos(a) * reach), y + int(std::sin(a) * reach), nullptr) < 3.f) return false;
        if (w.terrainHeight(x + int(std::cos(a) * reach * .5f), y + int(std::sin(a) * reach * .5f), nullptr) < 3.f) return false;
    }
    return true;
}

static wollay::crownsurvey::SeedGround seedGroundOf(const World &w);
static bool grandRealms(World &w);

// Builds a region's scenery records and special zones, then restores saved mission and monster
// state. Region coordinates cover 64 x 64 zones.
Region *World::generateRegion(int x, int y)
{
    if (x < 0 || y < 0 || x >= 1024 || y >= 1024)
        return 0;
    if (m_regions[x][y])
        return m_regions[x][y];
    publishCrownGround();
    for (int i = -2; i <= 2; i++)
        for (int j = -2; j <= 2; j++)
            generateRegionRecord(x + i, y + j);
    srand(m_generationSeed + y * RegionsPerWorld + x);
    Region *region = new Region;
    if (wick::standalone()) {
        // No procedural towns, lairs, missions or wandering refresh over authored spawns.
        region->m_populated = true;
        for (int i=0; i<8; ++i) for (int j=0; j<8; ++j) {
            auto &r = region->m_records[i*8+j];
            const int bx=(x*8+i)*BlocksPerSceneryRecord + BlocksPerSceneryRecord/2;
            const int by=(y*8+j)*BlocksPerSceneryRecord + BlocksPerSceneryRecord/2;
            r.center={Fixed(bx),Fixed(by)};
            r.height=float(wick::ground(bx,by)-1);
            r.radius=1.f;
        }
        for(const auto &site:wick::sites) {
            const int zx=site.x()/256,zy=site.y()/256;
            if(zx/64==x && zy/64==y)region->m_cells[(zx%64)*64+zy%64].level=site.level;
        }
#ifndef CUBE_SERVER
        constexpr int side=country_view::regionSide;
        region->m_countryRidges.resize(side*side);
        for(int j=0;j<side;++j) for(int i=0;i<side;++i)
            region->m_countryRidges[i+side*j]=short(wick::ground(x*BlocksPerRegion+128*i,y*BlocksPerRegion+128*j)-1);
#endif
        m_regions[x][y] = region;
        return region;
    }
    region->m_level = regionLevel(x, y);
    region->m_rarity = ItemRarityWhite;
    if (region->m_level > RegionRarityLevelThreshold)
        region->m_rarity = rand() % RegionRarityChoiceCount;
    region->m_style = rand() % 4;
    int seed = rand() % RegionSeedRange;
    RegionRecord *landscape = m_regionRecords[x][y];
    if (landscape->temperature > 0.81f)
        region->m_style = CityClay + rand() % 2;
    int minimum = 1;
    int maximum;
    landscape->generationRange(minimum, maximum);
    std::vector<ScoredRegionCell> candidates;
    plasma::Vector<2, int> origin(landscape->column[0] / BlocksPerSceneryRecord % SceneryRecordsPerRegionAxis,
                                  landscape->column[1] / BlocksPerSceneryRecord % SceneryRecordsPerRegionAxis);
    int baseX = x * BlocksPerRegion;
    int baseY = y * BlocksPerRegion;
    // Patch 731 (GrandSeats.h; the player: grand cities are "only 1 every few regions/continents" and "absolutely
    // not supposed to be even close to first region"): of a realm's seat lands one is its grand capital
    // (record radius 704); the others keep their towns as fortified cities (radius 400).
    const bool realms = grandRealms(*this);
    const wollay::crownsurvey::SeedGround seedGround = realms ? seedGroundOf(*this) : wollay::crownsurvey::SeedGround{};
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Region::Record &record = region->m_records[i * 8 + j];
            int siteX = baseX + i * BlocksPerSceneryRecord + BlocksPerSceneryRecord / 2;
            int siteY = baseY + j * BlocksPerSceneryRecord + BlocksPerSceneryRecord / 2;
            wollay::Land land = wollay::landAt(m_generationSeed, siteX, siteY,m_compactSettlements,m_livingGeography);
            bool originalTown = i == origin[0] && j == origin[1];
            int townX=siteX+(m_compactSettlements ? 128 : 0), townY=siteY+(m_compactSettlements ? 128 : 0);
            bool landTown = land.centerX == siteX && land.centerY == siteY &&
                            terrainHeight(townX,townY,0)>12.f;
            const bool seatCandidate=m_marketTerritories?wollay::spacedRegionalSeat(m_generationSeed,land):
                                                          wollay::regionalSeat(m_generationSeed,land);
            if (m_livingGeography && landTown)
                landTown = seatCandidate || land.key % 4 == 0;
            const bool grandSeat = !realms || (seatCandidate && landTown && wollay::grandseat::is(seedGround, land.x, land.y));
            // 2.2.12: a town stands clear of the sea; a coast past its walls makes it a port.
            if (landTown && m_livingGeography && m_marketTerritories >= 7 && shownWorld())
                landTown = dryTownGround(*this, townX, townY, seatCandidate ? (grandSeat ? 704.f : 400.f) :
                    wollay::marketRadius(land.key % 5 < 2, land.key, m_marketTerritories));
            if (shownWorld() && (originalTown || landTown)) {
                record.kind = Region::Record::SceneryCity;
                record.style = region->m_style;
                record.seed = originalTown ? landscape->seed : int(land.key & 0x3fffffffu);
                bool startingCapital = originalTown &&
                    int(m_spawnPoint[0]) / BlocksPerRegion == x &&
                    int(m_spawnPoint[1]) / BlocksPerRegion == y;
                unsigned size = startingCapital ? 3 : ((land.key >> 3) & 3);
                record.radius = size == 3 ? 750.f : size == 2 ? 470.f : 280.f;
                record.center = originalTown ? plasma::Vector<2, Fixed>(landscape->column) :
                                               plasma::Vector<2, Fixed>(Fixed(siteX), Fixed(siteY));
                if (record.center[0] - Fixed(record.radius) - Fixed(CityCenterEdgeMarginBlocks) <
                    Fixed(baseX + i * BlocksPerSceneryRecord))
                    record.center[0] = Fixed(baseX + i * BlocksPerSceneryRecord + record.radius + 256.0f);
                if (record.center[1] - Fixed(record.radius) - Fixed(256) < Fixed(baseY + j * BlocksPerSceneryRecord))
                    record.center[1] = Fixed(baseY + j * BlocksPerSceneryRecord + record.radius + 256.0f);
                if (record.center[0] + Fixed(record.radius) + Fixed(256) >
                    Fixed(baseX + (i + 1) * BlocksPerSceneryRecord))
                    record.center[0] = Fixed(baseX + (i + 1) * BlocksPerSceneryRecord - record.radius - 256.0f);
                if (record.center[1] + Fixed(record.radius) + Fixed(256) >
                    Fixed(baseY + (j + 1) * BlocksPerSceneryRecord))
                    record.center[1] = Fixed(baseY + (j + 1) * BlocksPerSceneryRecord - record.radius - 256.0f);
                if (m_compactSettlements) {
                    const bool seat = landTown && seatCandidate && !startingCapital;
                    record.radius=startingCapital ? 180.f : seat ? (grandSeat ? 704.f : 400.f) :
                        wollay::marketRadius(land.key%5<2,land.key,m_marketTerritories);
                    record.center = {Fixed(townX), Fixed(townY)};
                }
                record.height = terrainHeight((int)record.center[0], (int)record.center[1], 0);
                if (record.height < 0.0f)
                    record.height = 0.0f;
                // Patch 731: a wide capital's old city stands on a height over its outer wards
                // (WollayLands.h grandRise; OrganicStreets.inl buildGround steps the ground down to the wall).
                if (m_compactSettlements && realms && record.radius == 704.f)
                    record.height += float(wollay::grandRise());
            } else if (nearestRegionRecord(baseX + i * BlocksPerSceneryRecord + (BlocksPerSceneryRecord / 2),
                                           baseY + j * BlocksPerSceneryRecord + (BlocksPerSceneryRecord / 2)) ==
                       landscape) {
                record.radius = (float)(rand() % 256 + 512);
                Fixed positionY =
                    Fixed(baseY) + Fixed(j * BlocksPerSceneryRecord) + Fixed(record.radius) + Fixed(256) +
                    Fixed(rand() * (float(BlocksPerSceneryRecord) - (record.radius + 256.0f) * 2.0f) / float(RAND_MAX));
                record.center[0] =
                    Fixed(baseX) + Fixed(i * BlocksPerSceneryRecord) + Fixed(record.radius + 256.0f) +
                    Fixed(rand() * (float(BlocksPerSceneryRecord) - (record.radius + 256.0f) * 2.0f) / float(RAND_MAX));
                record.center[1] = positionY;
                record.height = terrainHeight((int)record.center[0], (int)record.center[1], 0);
                record.level = minimum;
                if (nearestRegionRecord((int)record.center[0], (int)record.center[1]) == landscape) {
                    float distance = plasma::Vector<2, float>(origin - plasma::Vector<2, int>(i, j)).length();
                    candidates.push_back(ScoredRegionCell(distance + rand() * 4.0f / float(RAND_MAX) - 2.0f,
                                                          plasma::Vector<2, int>(i, j)));
                }
            }
        }
    }
    std::sort(candidates.begin(), candidates.end(),
              [](const ScoredRegionCell &a, const ScoredRegionCell &b) { return a.score < b.score; });
    for (int i = 0; i < 64 && !candidates.empty(); i++) {
        if (i % 2 != 0)
            continue;
        plasma::Vector<2, int> cell = candidates.front().cell;
        candidates.erase(candidates.begin());
        Region::Record &record = region->m_records[cell[0] * 8 + cell[1]];
        if (record.height < 0.0f)
            record.height = 0.0f;
        record.level = wollay::encounterLevel(m_generationSeed, (int)record.center[0], (int)record.center[1],
            wollay::landHash(m_generationSeed, (int)record.center[0], (int)record.center[1]),m_compactSettlements,m_livingGeography);
        const unsigned siteKey=wollay::landHash(m_generationSeed, x*8+cell[0], y*8+cell[1]);
        if (m_livingGeography ? siteKey%5==0 : (i / 2) % 2 != 0) {
            record.kind = Region::Record::SceneryCastle;
            record.radius = 150.0f;
            if (m_livingGeography) {
                // Keep the native dungeon roster and footprint; select among the 36 interior zones.
                int zx=1+int((siteKey>>4)%6), zy=1+int((siteKey>>14)%6);
                record.center={Fixed(baseX+cell[0]*BlocksPerSceneryRecord+zx*BlocksPerZone+128),
                               Fixed(baseY+cell[1]*BlocksPerSceneryRecord+zy*BlocksPerZone+128)};
                record.height=(std::max)(0.f,terrainHeight(int(record.center[0]),int(record.center[1]),nullptr));
            }
            record.center[1] = Fixed((int)record.center[1] / BlocksPerZone * BlocksPerZone + (BlocksPerZone / 2));
            record.center[0] = Fixed((int)record.center[0] / 256 * 256 + (BlocksPerZone / 2));
            int zoneX = (int)Fixed((long long)((double)record.center[0].raw * (1.0 / BlocksPerZone))) % ZonesPerRegion;
            int zoneY = (int)Fixed((long long)((double)record.center[1].raw * (1.0 / BlocksPerZone))) % ZonesPerRegion;
            Region::Cell &zone = region->m_cells[zoneX * 64 + zoneY];
            zone.kind = Region::Cell::StructureDungeon;
            zone.style = rand() % (Region::Record::DungeonPalace - Region::Record::DungeonCastle + 1);
            int blockX = (x * ZonesPerRegion + zoneX) * BlocksPerZone + (BlocksPerZone / 2);
            int blockY = (y * ZonesPerRegion + zoneY) * BlocksPerZone + (BlocksPerZone / 2);
            if (blendedTemperature(blockX, blockY) > 0.8f)
                zone.style = blendedHumidity(blockX, blockY) > 0.8f ? int(Region::Record::DungeonTemple)
                                                                    : int(Region::Record::DungeonPyramid);
            zone.seed = rand() % DungeonSeedRange + 1;
            zone.level = record.level;
            record.seed = seed;
            seed += rand() % ScenerySeedIncrementRange + 1;
            record.style = zone.style;
            if (record.level < DungeonWhiteRarityLevelLimit)
                zone.rarity = ItemRarityWhite;
            else if (record.level < DungeonGreenRarityLevelLimit)
                zone.rarity = rand() % 2;
            else if (record.level < DungeonBlueRarityLevelLimit)
                zone.rarity = rand() % DungeonMidlevelRarityRange;
            else if (record.level < DungeonPurpleRarityLevelLimit)
                zone.rarity = rand() % 3 + 1;
            else
                zone.rarity = rand() % DungeonHighlevelRarityRange + 1;
            record.rarity = zone.rarity;
        } else {
            switch (rand() % SceneryKindChoiceCount) {
            case 0:
                record.kind = Region::Record::SceneryMountain;
                break;
            case 1:
                record.kind = Region::Record::SceneryForest;
                record.style = rand() % 3;
                break;
            case 2:
                record.kind =
                    landscape->height < 0 ? int(Region::Record::SceneryIsland) : int(Region::Record::SceneryLake);
                break;
            case 3:
                record.kind = Region::Record::SceneryRuins;
                if (landscape->temperature > 0.8f && landscape->humidity > 0.8f)
                    record.style = RuinJungle;
                else if (landscape->temperature > 0.8f && landscape->humidity < 0.2f)
                    record.style = RuinDesert;
                else
                    record.style = RuinAntique;
                record.radius = (float)(rand() % RuinsRadiusRandomRange + RuinsMinimumRadius);
                {
                    Fixed positionY = Fixed(baseY) + Fixed(cell[1] * BlocksPerSceneryRecord) + Fixed(record.radius) +
                                      Fixed(RuinsCenterEdgeMarginBlocks) +
                                      Fixed(rand() * (float(BlocksPerSceneryRecord) - (record.radius + 256.0f) * 2.0f) /
                                            float(RAND_MAX));
                    record.center[0] =
                        Fixed(baseX) + Fixed(cell[0] * BlocksPerSceneryRecord) + Fixed(record.radius + 256.0f) +
                        Fixed(rand() * (float(BlocksPerSceneryRecord) - (record.radius + 256.0f) * 2.0f) /
                              float(RAND_MAX));
                    record.center[1] = positionY;
                }
                break;
            case 4:
                record.kind =
                    landscape->height < 0 ? int(Region::Record::SceneryIsland) : int(Region::Record::SceneryCanyon);
                if(m_marketTerritories>=4 && record.kind==Region::Record::SceneryCanyon &&
                   !wollay::gorge::foldedCountry(m_generationSeed,x*8+cell[0],y*8+cell[1]))record.kind=Region::Record::SceneryValley;
                break;
            case 5:
                record.kind =
                    landscape->height < 0 ? int(Region::Record::SceneryIsland) : int(Region::Record::SceneryValley);
                break;
            case 6:
                record.kind = Region::Record::SceneryRock;
                record.radius = 128.0f;
                record.center[1] = Fixed((int)record.center[1] / 256 * 256 + (BlocksPerZone / 2));
                record.center[0] = Fixed((int)record.center[0] / 256 * 256 + (BlocksPerZone / 2));
                break;
            case 7:
                record.kind = Region::Record::SceneryTree;
                record.radius = 128.0f;
                record.center[1] = Fixed((int)record.center[1] / 256 * 256 + (BlocksPerZone / 2));
                record.center[0] = Fixed((int)record.center[0] / 256 * 256 + (BlocksPerZone / 2));
                break;
            }
            if (record.level < 5)
                record.rarity = ItemRarityWhite;
            else if (record.level < 10)
                record.rarity = rand() % 2;
            else if (record.level < 15)
                record.rarity = rand() % SceneryMidlevelRarityRange;
            else if (record.level < 19)
                record.rarity = rand() % 3 + 1;
            else
                record.rarity = rand() % SceneryHighlevelRarityRange + 1;
            record.seed = seed;
            seed += rand() % 50 + 1;
        }
    }
    for (int i = 0; i < MaximumPortalRecords && !candidates.empty(); i++) {
        unsigned int index = rand() % candidates.size();
        plasma::Vector<2, int> cell = candidates[index].cell;
        candidates.erase(candidates.begin() + index);
        Region::Record &record = region->m_records[cell[0] * 8 + cell[1]];
        record.kind = Region::Record::SceneryPortal;
        record.seed = rand() % DungeonSeedRange + 1;
        int zoneX = (int)record.center[0] / BlocksPerZone % ZonesPerRegion;
        int zoneY = (int)record.center[1] / BlocksPerZone % ZonesPerRegion;
        Region::Cell &zone = region->m_cells[zoneX * 64 + zoneY];
        zone.kind = Region::Cell::StructurePortal;
        zone.seed = record.seed;
    }
    // First preserve every native dungeon, ruin, portal and landscape chosen
    // above. A market can support a small settlement on a still-unclaimed plot.
    // This pass uses no global random draws or edits to any encounter roster.
    if(m_marketTerritories>=2)for(int i=0;i<SceneryRecordsPerRegionAxis;++i)for(int j=0;j<SceneryRecordsPerRegionAxis;++j) {
        auto &record=region->m_records[i*SceneryRecordsPerRegionAxis+j];
        if(record.kind!=Region::Record::SceneryNone)continue;
        int x0=baseX+i*BlocksPerSceneryRecord+BlocksPerSceneryRecord/2;
        int y0=baseY+j*BlocksPerSceneryRecord+BlocksPerSceneryRecord/2;
        auto land=wollay::landAt(m_generationSeed,x0,y0,true,true);
        if(land.centerX!=x0 || land.centerY!=y0 || wollay::spacedRegionalSeat(m_generationSeed,land))continue;
        int cx=x0+128,cy=y0+128;
        const unsigned charter=wollay::landHash(m_generationSeed^0x6d696c6cu,land.x,land.y);
        const float grade=terrainHeight(cx,cy,nullptr);
        if(grade<=12 || (charter&7)==0 || wollay::crownCivicGround(cx,cy))continue;
        if(m_marketTerritories>=7 && shownWorld() &&
           !dryTownGround(*this,cx,cy,wollay::marketRadius(charter%7<2,charter,m_marketTerritories)))continue;
        // A village follows a passable valley. Steep ridges break the chain
        // of markets and keep their quiet approaches.
        int exits=0;
        for(const auto &d:{std::pair<int,int>{92,0},{-92,0},{0,92},{0,-92}}) {
            float edge=terrainHeight(cx+d.first,cy+d.second,nullptr);
            if(edge>2 && std::abs(edge-grade)<=36.f)++exits;
        }
        if(exits<2)continue;
        record.kind=Region::Record::SceneryCity;record.style=region->m_style;
        record.seed=int(land.key&0x3fffffffu);record.center={Fixed(cx),Fixed(cy)};
        record.radius=wollay::marketRadius(charter%7<2,charter,m_marketTerritories);record.height=grade;
        record.level=wollay::encounterLevel(m_generationSeed,cx,cy,charter,true,true);
    }
    // 2.2.9: towns had grown to most lands (a traveler passed three in ten minutes). In a
    // revision-7 living world each block of 2 x 2 lands keeps at most one settlement: the block's
    // regional seat if it has one, else the land the block's hash picks. The region's own first
    // town always stays. The cleared lands become open country; this pass draws no rand().
    if(m_livingGeography && m_marketTerritories>=7 && shownWorld()) {
        auto cityAt=[&](int i,int j)->Region::Record*{
            if(i<0||j<0||i>=SceneryRecordsPerRegionAxis||j>=SceneryRecordsPerRegionAxis)return nullptr;
            auto &r=region->m_records[i*SceneryRecordsPerRegionAxis+j];
            return r.kind==Region::Record::SceneryCity?&r:nullptr;
        };
        for(int i=0;i<SceneryRecordsPerRegionAxis;i+=2)for(int j=0;j<SceneryRecordsPerRegionAxis;j+=2) {
            int keepI=-1,keepJ=-1;
            // Patch 731: a realm has one grand capital, so the block that holds it keeps it before any other
            // town of the block (two seat lands can share a block, and the first of them used to stay).
            if(realms) for(int a=0;a<2&&keepI<0;++a)for(int b=0;b<2&&keepI<0;++b)
                if(auto *r=cityAt(i+a,j+b)) if(r->radius==704.f){keepI=i+a;keepJ=j+b;}
            for(int a=0;a<2&&keepI<0;++a)for(int b=0;b<2&&keepI<0;++b)
                if(cityAt(i+a,j+b) && i+a==origin[0] && j+b==origin[1]){keepI=i+a;keepJ=j+b;}
            for(int a=0;a<2&&keepI<0;++a)for(int b=0;b<2&&keepI<0;++b) {
                if(!cityAt(i+a,j+b))continue;
                const int sx=baseX+(i+a)*BlocksPerSceneryRecord+BlocksPerSceneryRecord/2;
                const int sy=baseY+(j+b)*BlocksPerSceneryRecord+BlocksPerSceneryRecord/2;
                const auto land=wollay::landAt(m_generationSeed,sx,sy,true,true);
                if(wollay::spacedRegionalSeat(m_generationSeed,land)){keepI=i+a;keepJ=j+b;}
            }
            if(keepI<0) {
                const unsigned pick=wollay::landHash(m_generationSeed^0x746f776eu,(baseX/BlocksPerSceneryRecord+i)/2,
                                                     (baseY/BlocksPerSceneryRecord+j)/2);
                for(int n=0;n<4&&keepI<0;++n) {
                    const int k=int((pick+unsigned(n))%4u);
                    if(cityAt(i+k/2,j+k%2)){keepI=i+k/2;keepJ=j+k%2;}
                }
            }
            for(int a=0;a<2;++a)for(int b=0;b<2;++b)
                if(auto *r=cityAt(i+a,j+b))
                    if(i+a!=keepI || j+b!=keepJ) { r->kind=Region::Record::SceneryNone; r->radius=0.f; }
        }
    }
    // 2.2.12 (seas, revision 7): a dungeon, ruin or portal whose site the sea now covers is not
    // built; a lake, canyon or valley there becomes an island record, as in Alpha's sea regions.
    if (m_livingGeography && m_marketTerritories >= 7 && shownWorld()) {
        for (int i = 0; i < 64; i++) {
            Region::Record &record = region->m_records[i];
            const int kind = record.kind;
            if (kind == Region::Record::SceneryNone || kind == Region::Record::SceneryCity ||
                kind == Region::Record::SceneryIsland)
                continue;
            if (terrainHeight((int)record.center[0], (int)record.center[1], nullptr) >= 3.f)
                continue;
            if (kind == Region::Record::SceneryLake || kind == Region::Record::SceneryCanyon ||
                kind == Region::Record::SceneryValley) {
                record.kind = Region::Record::SceneryIsland;
                continue;
            }
            if (kind != Region::Record::SceneryCastle && kind != Region::Record::SceneryPortal &&
                kind != Region::Record::SceneryRuins)
                continue;
            const int zoneX = (int)record.center[0] / BlocksPerZone % ZonesPerRegion;
            const int zoneY = (int)record.center[1] / BlocksPerZone % ZonesPerRegion;
            Region::Cell &cell = region->m_cells[zoneX * 64 + zoneY];
            if (cell.kind == Region::Cell::StructureDungeon || cell.kind == Region::Cell::StructurePortal)
                cell.kind = Region::Cell::StructureNone;
            record.kind = Region::Record::SceneryNone;
            record.radius = 0.f;
        }
    }
    // 2.2.17 (the player: "Make sure you didn't delete any of the original cube world dungeons"): Alpha
    // makes every other scenery site of a region a castle dungeon (about half of them); living
    // worlds picked one site in five (siteKey%5==0), and the seas and towns took more, so a region
    // held about a third of Alpha's dungeons (notes2216/world-content.md). Revision 7 now turns
    // further plain landscape sites (mountain, forest, rock, tree or valley; never a lake, canyon,
    // ruin, portal, island or town) into castles until half of the region's scenery sites are
    // dungeons again, as in Alpha. Hashes only: no rand() draw moves.
    if (m_livingGeography && m_marketTerritories >= 7 && shownWorld()) {
        int sites = 0, castles = 0;
        for (int i = 0; i < 64; i++) {
            const int kind = region->m_records[i].kind;
            if (kind == Region::Record::SceneryNone || kind == Region::Record::SceneryCity ||
                kind == Region::Record::SceneryPortal || kind == Region::Record::SceneryIsland)
                continue;
            ++sites;
            castles += kind == Region::Record::SceneryCastle;
        }
        std::vector<std::pair<unsigned, int>> order;
        for (int i = 0; i < 64; i++) {
            const int kind = region->m_records[i].kind;
            if (kind == Region::Record::SceneryMountain || kind == Region::Record::SceneryForest ||
                kind == Region::Record::SceneryRock || kind == Region::Record::SceneryTree ||
                kind == Region::Record::SceneryValley)
                order.push_back({wollay::landHash(m_generationSeed ^ 0x6b656570u, x * 8 + i / 8, y * 8 + i % 8), i});
        }
        std::sort(order.begin(), order.end());
        for (const auto &pick : order) {
            if (castles * 2 >= sites) break;
            Region::Record &record = region->m_records[pick.second];
            const int ci = pick.second / 8, cj = pick.second % 8;
            const unsigned key = pick.first;
            // One of the cell's 36 interior zones, on dry ground clear of the Crown and of towns.
            const int zx = 1 + int((key >> 4) % 6), zy = 1 + int((key >> 14) % 6);
            const int cx = baseX + ci * BlocksPerSceneryRecord + zx * BlocksPerZone + BlocksPerZone / 2;
            const int cy = baseY + cj * BlocksPerSceneryRecord + zy * BlocksPerZone + BlocksPerZone / 2;
            if (wollay::crownCivicGround(cx, cy)) continue;
            const float ground = terrainHeight(cx, cy, nullptr);
            if (ground < 3.f) continue;
            bool nearTown = false;
            for (int k = 0; k < 64 && !nearTown; k++) {
                const auto &town = region->m_records[k];
                if (town.kind != Region::Record::SceneryCity) continue;
                const float dx = float(int(town.center[0]) - cx), dy = float(int(town.center[1]) - cy);
                nearTown = dx * dx + dy * dy < (town.radius + 520.f) * (town.radius + 520.f);
            }
            if (nearTown) continue;
            const int zoneX = cx / BlocksPerZone % ZonesPerRegion, zoneY = cy / BlocksPerZone % ZonesPerRegion;
            Region::Cell &cell = region->m_cells[zoneX * 64 + zoneY];
            if (cell.kind != Region::Cell::StructureNone) continue;
            record.kind = Region::Record::SceneryCastle;
            record.radius = 150.0f;
            record.center = {Fixed(cx), Fixed(cy)};
            record.height = ground;
            cell.kind = Region::Cell::StructureDungeon;
            const int styles = Region::Record::DungeonPalace - Region::Record::DungeonCastle + 1;
            cell.style = int((key >> 20) % unsigned(styles));
            if (blendedTemperature(cx, cy) > 0.8f)
                cell.style = blendedHumidity(cx, cy) > 0.8f ? int(Region::Record::DungeonTemple)
                                                             : int(Region::Record::DungeonPyramid);
            cell.seed = int(wollay::landHash(key, zoneX, zoneY) % unsigned(DungeonSeedRange)) + 1;
            cell.level = record.level;
            record.style = cell.style;
            const unsigned roll = (key >> 26) & 63u;
            if (record.level < DungeonWhiteRarityLevelLimit) cell.rarity = ItemRarityWhite;
            else if (record.level < DungeonGreenRarityLevelLimit) cell.rarity = int(roll % 2u);
            else if (record.level < DungeonBlueRarityLevelLimit) cell.rarity = int(roll % unsigned(DungeonMidlevelRarityRange));
            else if (record.level < DungeonPurpleRarityLevelLimit) cell.rarity = int(roll % 3u) + 1;
            else cell.rarity = int(roll % unsigned(DungeonHighlevelRarityRange)) + 1;
            record.rarity = cell.rarity;
            ++castles;
        }
    }
    for (int i = 0; i < 64; i++) {
        Region::Record &record = region->m_records[i];
        int zoneX = (int)record.center[0] / BlocksPerZone % ZonesPerRegion;
        int zoneY = (int)record.center[1] / BlocksPerZone % ZonesPerRegion;
        region->m_cells[zoneX * 64 + zoneY].level = record.level;
    }
    const bool surveyCountry=m_client && m_livingGeography && !m_name.empty();
    // Preserve the original terrain callbacks for older layouts. The living
    // client spends that sampling work once on distinct, useful coordinates.
    if(!surveyCountry) {
        for(int i=0;i<64;++i)for(int j=0;j<64;++j) {
            const int bx=baseX+i*BlocksPerZone,by=baseY+j*BlocksPerZone;
            terrainHeight(bx,by,nullptr);terrainHeight(bx+256,by,nullptr);
            terrainHeight(bx,by+256,nullptr);terrainHeight(bx+256,by+256,nullptr);
        }
    }
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Region::Record &record = region->m_records[i * 8 + j];
            if (record.kind != Region::Record::SceneryCity)
                continue;
            std::vector<ScoredRegionCell> zones;
            for (int zoneX = 0; zoneX < ZonesPerSceneryRecord; zoneX++) {
                for (int zoneY = 0; zoneY < 8; zoneY++) {
                    float weight =
                        1.0f - record.shapeDistance(
                                   Fixed((x * ZonesPerSceneryRecord + i) * BlocksPerSceneryRecord +
                                         (BlocksPerZone / 2) + zoneX * BlocksPerZone),
                                   Fixed((y * ZonesPerSceneryRecord + j) * 2048 + 128 + zoneY * BlocksPerZone));
                    if (weight <= 0.0f)
                        weight = 0.0f;
                    else
                        weight *= weight;
                    if(m_compactSettlements && weight<=0.f) {
                        int dx=int(record.center[0])-((x*8+i)*2048+zoneX*256+128);
                        int dy=int(record.center[1])-((y*8+j)*2048+zoneY*256+128);
                        weight=-float(dx*dx+dy*dy);
                    }
                    zones.push_back(
                        ScoredRegionCell(weight, plasma::Vector<2, int>(zoneX + i * ZonesPerSceneryRecord,
                                                                        zoneY + j * ZonesPerSceneryRecord)));
                }
            }
            std::sort(zones.begin(), zones.end(),
                      [](const ScoredRegionCell &a, const ScoredRegionCell &b) { return a.score > b.score; });
            int quarters=CityQuarterCount;
            if(m_compactSettlements) {
                auto tier=wollay::townSize(record.radius);
                quarters=tier==wollay::Village ? 1 : tier==wollay::Capital ? CityQuarterCount : 2;
            }
            for (int k = 0; k < quarters; k++) {
                Region::Cell &zone = region->m_cells[zones[k].cell[0] * 64 + zones[k].cell[1]];
                zone.kind = Region::Cell::StructureQuarter;
                zone.style = k + Region::Cell::DistrictTrade;
            }
        }
    }
    if (!m_client && !m_name.empty()) {
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                Region::Record &record = region->m_records[i * 8 + j];
                {
                    std::stringstream key;
                    key << "mission" << x * ZonesPerSceneryRecord + i << "_" << y * ZonesPerSceneryRecord + j;
                    BytesIO savedMissionData;
                    if (m_database.read(key.str(), savedMissionData)) {
                        Serializer(&savedMissionData).loadMission(record.mission);
                        region->m_populated = true;
                    }
                }
                {
                    std::stringstream key;
                    key << "monster" << x * ZonesPerSceneryRecord + i << "_" << y * ZonesPerSceneryRecord + j;
                    BytesIO savedMonsterData;
                    if (m_database.read(key.str(), savedMonsterData))
                        Serializer(&savedMonsterData).loadMonster(record.monster);
                }
                wollay::prepareDungeon(record, m_day);
            }
        }
    }
    m_regions[x][y] = region;
    if(surveyCountry) {
        // The scenery records must already be reachable by terrainHeight:
        // they carry the actual peaks, lakes, canyon cuts and settlement grades.
        constexpr int side=country_view::regionSide;
        std::vector<short> relief(side*side);
        for(int j=0;j<side;++j)for(int i=0;i<side;++i) {
            const int bx=baseX+128*i,by=baseY+128*j;
            relief[j*side+i]=static_cast<short>((std::clamp)(int(terrainHeight(bx,by,nullptr)),-32768,32766));
        }
        enterRegions();region->m_countryRidges.swap(relief);leaveRegions();
    }
    return region;
}

namespace {
enum {
    CampfireSettleSearchWidth = 3
};
enum {
    CampFollowerCountRange = 3
};
enum {
    EncounterFollowerCountRange = 3
};
enum {
    HumanoidClassChoiceCount = 4
};
enum {
    MageWeaponLoadoutChoiceCount = 3
};
}

// Puts creatures and camps on a region record's places in a zone (the zone generator passes the
// places it found on a grid inside the record's shape; count is never read). The record's kind
// offers a list of themes and its picks one. A theme gives the races of the creatures that stand
// about a place and the group styles (Dungeon:Style: a leader's races, then its followers');
// themes 1..5 and the default also light a camp fire. Each place is used at random, except the one
// the record weighs most on when its centre lies in this zone.
void World::populateRecord(Zone *zone, Region::Record *record, std::vector<plasma::Vector<3, Fixed>> &places, int count)
{
    if (record->kind == Region::Record::SceneryNone)
        return;
    std::vector<Dungeon::Style> styles;
    std::vector<int> races;
    bool camp = false;
    std::vector<int> themes;
    if (record->kind == Region::Record::SceneryLake) {
        themes.push_back(EncounterLakeCreatures);
    } else {
        themes.push_back(EncounterOrcs);
        themes.push_back(EncounterUndead);
        themes.push_back(EncounterHumans);
        themes.push_back(EncounterDwarves);
        themes.push_back(EncounterLizardmen);
        themes.push_back(EncounterGoblins);
        themes.push_back(EncounterUndead);
        themes.push_back(EncounterInsectoids);
        themes.push_back(EncounterBeetles);
        if (record->kind != Region::Record::SceneryPeak && record->kind != Region::Record::SceneryMountain)
            themes.push_back(EncounterPlantCreatures);
        if (record->kind == Region::Record::SceneryForest)
            themes.push_back(EncounterForestAnimals);
    }
    switch (themes[record->seed % themes.size()]) {
    case EncounterUndead: {
        camp = true;
        races.push_back(RaceUndeadMale);
        races.push_back(RaceUndeadFemale);
        Dungeon::Style style;
        switch (rand() % HumanoidClassChoiceCount) {
        case 0:
            style.guardRaces.push_back(RaceSkeleton);
            break;
        case 1:
            style.guardRaces.push_back(RaceFrightener);
            break;
        case 2:
            style.guardRaces.push_back(RaceVampire);
            break;
        }
        switch (rand() % 4) {
        case 0:
            style.followerRaces.push_back(RaceBlueSlime);
            style.followerRaces.push_back(RaceGreenSlime);
            style.followerRaces.push_back(RacePinkSlime);
            style.followerRaces.push_back(RaceYellowSlime);
            break;
        case 1:
            style.followerRaces.push_back(RaceBat);
            break;
        case 2:
            style.followerRaces.push_back(RaceFrightener);
            break;
        case 3:
            style.followerRaces.push_back(RaceZombie);
            break;
        }
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceUndeadMale);
        style.guardRaces.push_back(RaceUndeadFemale);
        style.followerRaces.push_back(RaceUndeadMale);
        style.followerRaces.push_back(RaceUndeadFemale);
        styles.push_back(style);
        break;
    }
    case EncounterHumans: {
        camp = true;
        races.push_back(RaceHumanMale);
        races.push_back(RaceHumanFemale);
        Dungeon::Style style;
        switch (rand() % MageWeaponLoadoutChoiceCount) {
        case 0:
            style.guardRaces.push_back(RaceWerewolf);
            break;
        case 1:
            style.guardRaces.push_back(RaceJester);
            break;
        case 2:
            style.guardRaces.push_back(RaceMinotaur);
            break;
        }
        // Cases 4 and 5 are never reached: the code draws rand % 4.
        switch (rand() % 4) {
        case 0:
            style.followerRaces.push_back(RaceCat);
            break;
        case 1:
            style.followerRaces.push_back(RaceTerrier);
            break;
        case 2:
            style.followerRaces.push_back(RaceCollie);
            break;
        case 3:
            style.followerRaces.push_back(RacePig);
            break;
        case 4:
            style.followerRaces.push_back(RaceBrownCat);
            break;
        case 5:
            style.followerRaces.push_back(RaceWhiteCat);
            break;
        }
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceHumanMale);
        style.guardRaces.push_back(RaceHumanFemale);
        style.followerRaces.push_back(RaceHumanMale);
        style.followerRaces.push_back(RaceHumanFemale);
        styles.push_back(style);
        break;
    }
    case EncounterDwarves: {
        camp = true;
        races.push_back(RaceDwarfMale);
        races.push_back(RaceDwarfFemale);
        Dungeon::Style style;
        switch (rand() % 2) {
        case 0:
            style.guardRaces.push_back(RaceRockling);
            break;
        case 1:
            style.guardRaces.push_back(RaceBiter);
            break;
        }
        switch (rand() % 3) {
        case 0:
            style.followerRaces.push_back(RaceMole);
            break;
        case 1:
            style.followerRaces.push_back(RaceRaccoon);
            break;
        case 2:
            style.followerRaces.push_back(RacePig);
            break;
        }
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceDwarfMale);
        style.guardRaces.push_back(RaceDwarfFemale);
        style.followerRaces.push_back(RaceDwarfMale);
        style.followerRaces.push_back(RaceDwarfFemale);
        styles.push_back(style);
        break;
    }
    case EncounterLizardmen: {
        camp = true;
        races.push_back(RaceLizardmanMale);
        races.push_back(RaceLizardmanFemale);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceLizardmanMale);
        style.guardRaces.push_back(RaceLizardmanFemale);
        switch (rand() % 3) {
        case 0:
            style.followerRaces.push_back(RaceFly);
            break;
        case 1:
            style.followerRaces.push_back(RaceHornet);
            break;
        case 2:
            style.followerRaces.push_back(RaceParrot);
            break;
        }
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceLizardmanMale);
        style.guardRaces.push_back(RaceLizardmanFemale);
        style.followerRaces.push_back(RaceLizardmanMale);
        style.followerRaces.push_back(RaceLizardmanFemale);
        styles.push_back(style);
        break;
    }
    case EncounterGoblins: {
        camp = true;
        races.push_back(RaceGoblinMale);
        races.push_back(RaceGoblinFemale);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceBiter);
        style.followerRaces.push_back(RaceMole);
        style.followerRaces.push_back(RaceCrow);
        style.followerRaces.push_back(RaceFly);
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceGoblinMale);
        style.guardRaces.push_back(RaceGoblinFemale);
        style.followerRaces.push_back(RaceGoblinMale);
        style.followerRaces.push_back(RaceGoblinFemale);
        styles.push_back(style);
        break;
    }
    case EncounterPlantCreatures: {
        races.push_back(RaceRadishCreature);
        races.push_back(RacePlantCreature);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceOnionling);
        style.followerRaces.push_back(RaceOnionling);
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceRadishCreature);
        style.guardRaces.push_back(RacePlantCreature);
        style.followerRaces.push_back(RaceRadishCreature);
        style.followerRaces.push_back(RacePlantCreature);
        styles.push_back(style);
        break;
    }
    case EncounterInsectoids: {
        races.push_back(RaceInsectoid);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceMosquito);
        style.followerRaces.push_back(RaceMosquito);
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceFly);
        style.followerRaces.push_back(RaceFly);
        styles.push_back(style);
        // Only the followers are cleared: the third style's leaders are races 60 and 52.
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceInsectoid);
        style.followerRaces.push_back(RaceInsectoid);
        styles.push_back(style);
        break;
    }
    case EncounterBeetles: {
        races.push_back(RaceBarkBeetle);
        races.push_back(RaceLemonBeetle);
        races.push_back(RaceSnoutBeetle);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceSnoutBeetle);
        style.followerRaces.push_back(RaceSnoutBeetle);
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceBarkBeetle);
        style.followerRaces.push_back(RaceBarkBeetle);
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceLemonBeetle);
        style.followerRaces.push_back(RaceLemonBeetle);
        styles.push_back(style);
        break;
    }
    case EncounterLakeCreatures: {
        races.push_back(RaceSpitter);
        races.push_back(RaceCrab);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceSpitter);
        style.followerRaces.push_back(RaceSpitter);
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceCrab);
        style.followerRaces.push_back(RaceCrab);
        styles.push_back(style);
        break;
    }
    case EncounterForestAnimals: {
        races.push_back(RaceBunny);
        races.push_back(RaceSquirrel);
        races.push_back(RaceRaccoon);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceBunny);
        style.followerRaces.push_back(RaceBunny);
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceSquirrel);
        style.followerRaces.push_back(RaceSquirrel);
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceRaccoon);
        style.followerRaces.push_back(RaceRaccoon);
        styles.push_back(style);
        break;
    }
    default: {
        camp = true;
        races.push_back(RaceOrcMale);
        races.push_back(RaceOrcFemale);
        Dungeon::Style style;
        style.guardRaces.push_back(RaceOgre);
        style.followerRaces.push_back(RaceCollie);
        style.followerRaces.push_back(RacePig);
        style.followerRaces.push_back(RaceTerrier);
        styles.push_back(style);
        style.guardRaces.clear();
        style.followerRaces.clear();
        style.guardRaces.push_back(RaceOrcMale);
        style.guardRaces.push_back(RaceOrcFemale);
        style.followerRaces.push_back(RaceOrcMale);
        style.followerRaces.push_back(RaceOrcFemale);
        styles.push_back(style);
        break;
    }
    }

    // The place the record weighs most on (its squared influence), when the record's centre lies in
    // this zone.
    int chosen = -1;
    int centerX = (int)record->center[0];
    int centerY = (int)record->center[1];
    if (plasma::Vector<2, int>(centerX / BlocksPerZone, centerY / BlocksPerZone) == zone->m_position) {
        int placeCount = (int)places.size();
        float best = 0.0f;
        for (int i = 0; i < placeCount; i++) {
            float weight = 1.0f - record->shapeDistance(places[i][0], places[i][1]);
            weight = weight > 0.0f ? weight * weight : 0.0f;
            if (weight > best) {
                best = weight;
                chosen = i;
            }
        }
    }

    for (int i = 0; i < (int)places.size(); i++) {
        plasma::Vector<3, Fixed> place = places[i];
        // The other places 5 to 128 blocks away: a group leader walks between some of them.
        std::vector<plasma::Vector<3, Fixed>> nearby;
        for (std::vector<plasma::Vector<3, Fixed>>::iterator it = places.begin(); it != places.end(); ++it) {
            plasma::Vector<3, float> offset(*it - place);
            float distance = plasma::Vector<2, float>(offset[0], offset[1]).squaredLength();
            if (distance > 25.0f && distance < 16384.0f)
                nearby.push_back(*it);
        }
        if (i != chosen && rand() % 2 != 0)
            continue;
        if ((i == chosen || rand() % 2 != 0) && !races.empty()) {
            if (camp) {
                // A camp fire on the first spot of a 3 x 3 square where it settles; the place moves to it. Four
                // objects stand at the corners 3.5 blocks around.
                Zone::Object fire;
                // Object layout: per-axis dimensions and placement offsets for this model.
                fire.type = StaticObjectCampfire;
                fire.size = plasma::Vector<3, float>(2.4f, 2.4f, 0.5f);
                fire.rotation = rand() % 4;
                for (int x = 0; x < CampfireSettleSearchWidth; x++) {
                    for (int y = 0; y < 3; y++) {
                        fire.position = plasma::Vector<3, Fixed>(place[0] + Fixed(x), place[1] + Fixed(y), place[2]);
                        if (settleObject(fire, zone, true)) {
                            zone->m_objects.push_back(fire);
                            place = fire.position;
                            goto firePlaced;
                        }
                    }
                }
            firePlaced:
                for (int x = 0; x < 14; x += 7) {
                    for (int y = 0; y < 14; y += 7) {
                        Zone::Object object;
                        switch (rand() % 4) {
                        case 1:
                            object.type = StaticObjectStool;
                            object.size = plasma::Vector<3, float>(1.0f, 1.0f, 0.5f);
                            break;
                        case 2:
                            // Camp furniture layout: stool, bedroll and mat model dimensions.
                            object.type = StaticObjectTable;
                            object.size = plasma::Vector<3, float>(3.0f, 3.0f, 1.0f);
                            break;
                        case 3:
                            object.type = StaticObjectSleepingMat;
                            object.size = plasma::Vector<3, float>(2.0f, 2.0f, 0.1f);
                            break;
                        default:
                            object.type = StaticObjectTent;
                            object.size = plasma::Vector<3, float>(4.0f, 4.0f, 3.0f);
                            break;
                        }
                        object.rotation = rand() % 4;
                        object.position = plasma::Vector<3, Fixed>(place[0] + (Fixed(x) - Fixed(3.5)),
                                                                   place[1] + (Fixed(y) - Fixed(3.5)), place[2]);
                        if (settleObject(object, zone, true))
                            zone->m_objects.push_back(object);
                    }
                }
            }
            // One to three creatures of the theme's races in a circle of three blocks around the place, facing
            // outwards.
            float start = (float)(rand() * 6.283185307179586 / double(RAND_MAX));
            int n = rand() % CampFollowerCountRange + 1;
            for (int k = 0; k < n; k++) {
                float angle = (float)(k * 2 * 3.141592653589793 / n + start);
                Spawn *spawn = new Spawn;
                spawn->hostilityType = HostilityEnemy;
                spawn->appearance.appearanceFlags |= (1 << AppearanceFlagMissionLevel);
                spawn->rotation = (float)(angle * 180.0f / 3.141592653589793 + 90.0);
                spawn->position = plasma::Vector<3, Fixed>(place[0] + Fixed(cos(angle) * 3.0f),
                                                           place[1] + Fixed(sin(angle) * 3.0f), place[2]);
                spawn->race = races[rand() % races.size()];
                spawn->level = record->level;
                spawn->rarity = (unsigned char)record->rarity;
                SequentialBehavior *behavior = new SequentialBehavior;
                Behavior *combat = new CombatBehavior(20.0f);
                behavior->m_behaviors.push_back(combat);
                WalkPathBehavior *home = new WalkPathBehavior(2.0f);
                home->m_path.push_back(spawn->position);
                behavior->m_behaviors.push_back(home);
                if (i == chosen && k == 0) {
                    spawn->appearance.appearanceFlags |= (1 << AppearanceFlagTinted);
                    spawn->missionResident = true;
                }
                Behavior *interaction = new RandomInteractionBehavior;
                behavior->m_behaviors.push_back(interaction);
                Behavior *wander = new RandomWalkBehavior;
                behavior->m_behaviors.push_back(wander);
                spawn->m_behavior = behavior;
                fillAppearance(spawn->race, spawn->appearance, 0);
                equip(spawn, false);
                zone->m_spawns.push_back(spawn);
            }
        } else if (!styles.empty()) {
            // A group: a leader walking from the place to up to three nearby places, and one to three
            // followers.
            int index = rand() % styles.size();
            if (styles[index].guardRaces.empty())
                continue;
            Spawn *leader = new Spawn;
            leader->hostilityType = HostilityEnemy;
            leader->appearance.appearanceFlags |= (1 << AppearanceFlagMissionLevel);
            leader->rotation = (float)(rand() % 360);
            leader->position = place;
            leader->race = styles[index].guardRaces[rand() % styles[index].guardRaces.size()];
            leader->level = record->level;
            leader->rarity = (unsigned char)record->rarity;
            SequentialBehavior *behavior = new SequentialBehavior;
            Behavior *combat = new CombatBehavior(20.0f);
            behavior->m_behaviors.push_back(combat);
            WalkPathBehavior *walk = new WalkPathBehavior(2.0f);
            walk->m_path.push_back(leader->position);
            behavior->m_behaviors.push_back(walk);
            if (!nearby.empty()) {
                for (int k = 0; k < 3; k++) {
                    plasma::Vector<3, Fixed> point = nearby[rand() % nearby.size()];
                    Field *column = getField((int)point[0], (int)point[1], zone);
                    if (!column)
                        continue;
                    point[2] = column->m_groundZ;
                    while (getBlock(point[0], point[1], point[2], zone).isSolid())
                        point[2] += Fixed(1);
                    walk->m_path.push_back(point);
                }
            }
            Behavior *wander = new RandomWalkBehavior;
            behavior->m_behaviors.push_back(wander);
            leader->m_behavior = behavior;
            zone->m_spawns.push_back(leader);
            if (!styles[index].followerRaces.empty()) {
                int followers = rand() % EncounterFollowerCountRange + 1;
                for (int k = 0; k < followers; k++) {
                    Spawn *follower = new Spawn;
                    follower->position = leader->position;
                    follower->hostilityType = HostilityEnemy;
                    follower->appearance.appearanceFlags |= (1 << AppearanceFlagMissionLevel);
                    follower->race = styles[index].followerRaces[rand() % styles[index].followerRaces.size()];
                    follower->level = record->level;
                    follower->rarity = (unsigned char)record->rarity;
                    SequentialBehavior *behaviors = new SequentialBehavior;
                    Behavior *combat = new CombatBehavior(20.0f);
                    behaviors->m_behaviors.push_back(combat);
                    CompanionBehavior *companion = new CompanionBehavior;
                    companion->m_ownerId = leader->creatureId;
                    behaviors->m_behaviors.push_back(companion);
                    Behavior *wander = new RandomWalkBehavior;
                    behaviors->m_behaviors.push_back(wander);
                    follower->m_behavior = behaviors;
                    zone->m_spawns.push_back(follower);
                }
            }
        }
    }
}

// A colour clamped to 0..255 in each component, as a block colour.
static plasma::Vector<3, unsigned char> toBlockColor(plasma::Vector<3, float> color)
{
    for (int i = 0; i < 3; i++) {
        if (color[i] < 0.0f)
            color[i] = 0.0f;
        if (color[i] > 255.0f)
            color[i] = 255.0f;
    }
    return plasma::Vector<3, unsigned char>(color);
}

// Fills a box with stone of a colour, each block shaded from a small random table and tinted
// towards green where colorBlend says; rough blocks (type 13, a share given by roughness) and
// plain ones (type 6) are both interior blocks, with the given flags added.
void World::fillBox(int x, int y, int z, const plasma::Vector<3, int> &size,
                    const plasma::Vector<3, unsigned char> &color, float roughness, Zone *zone, int flags)
// Stone shade table: 23 entries, every eighth drawn from 0..19; block-coordinate hashing selects
// each shade.
{
    int shades[23];
    for (int i = 0; i < 23; i++) {
        if (i % 8 == 0)
            shades[i] = rand() % 20;
        else
            shades[i] = 0;
    }
    for (int i = 0; i < size[0]; i++) {
        for (int j = 0; j < size[1]; j++) {
            for (int k = size[2] - 1; k >= 0; k--) {
                int bx = x + i;
                int by = y + j;
                int bz = z + k;
                int shade = shades[((i + k * 7) / 2 + (j + k * 7) / 2 * 7) % 23];
                plasma::Vector<3, float> placementMargins(color[0] + shade, color[1] + shade, color[2] + shade);
                float blend = colorBlend(bx, by, bz, zone);
                placementMargins[1] = blend * (120.0f - placementMargins[1]) + placementMargins[1];
                // Read and not used.
                getBlock(bx, by, bz, zone);
                if (roughness >= rand() / float(RAND_MAX)) {
                    plasma::Vector<3, unsigned char> blockColor = toBlockColor(placementMargins);
                    Block block(blockColor, flags | (1 << BlockFlagInterior) | 13);
                    setBlock(bx, by, bz, block, zone);
                } else {
                    plasma::Vector<3, unsigned char> blockColor = toBlockColor(placementMargins);
                    Block block(blockColor, flags | (1 << BlockFlagInterior) | BlockBuilding);
                    setBlock(bx, by, bz, block, zone);
                }
            }
        }
    }
}

// 3t^2 - 2t^3: an eased step from 0 to 1.
static float smoothStep(float t)
{
    return t * 3.0f * t - t * 2.0f * t * t;
}

// A colour clamped to 0..255 in each component.
static plasma::Vector<3, float> clampChannels(plasma::Vector<3, float> color)
{
    for (int i = 0; i < 3; i++) {
        if (color[i] < 0.0f)
            color[i] = 0.0f;
        else if (color[i] > 255.0f)
            color[i] = 255.0f;
    }
    return color;
}

namespace {
enum {
    SnowTrunkDarkPatchChanceDenominator = 8
};
enum {
    BroadTreeRootCountRange = 4
};
enum {
    BroadTreeMinimumRoots = 5
};
enum {
    PalmLeafCrownDrop = 5
};
enum {
    PalmLeafCrownJitterRange = 3
};
enum {
    PalmInnerCrownJitterRange = 3
};
enum {
    PalmFruitChanceDenominator = 10
};
enum {
    PalmDiagonalFrondOmissionDenominator = 3
};
enum {
    RoundTreeBranchCountRange = 5
};
enum {
    RoundTreeMinimumBranches = 4
};
enum {
    BroadTreeBranchCountRange = 5
};
enum {
    BroadTreeMinimumBranches = 8
};
enum {
    PalmFrondFoliageStep = 4
};
enum {
    PalmFrondFoliageChanceDenominator = 3
};
}

// Raises a tree with a narrowing trunk and a crown selected by kind: rounded foliage for kinds
// zero, two and four, a conifer for one, leaning leaves for three, palm fronds for five and roots
// and branches for six. Colors follow temperature, cold trees get snow, and some produce fruit
// plants.
void World::buildTree(int x, int y, int z, int radius, int height, int kind, Zone *zone,
                      wollay::WildForm habitat)
{
    NOVA_GEN_SPAN(DTrees);
    float size = (float)radius;
    float footRadius = size * 0.25f;
    float topRadius = size * 0.25f;
    Fixed centerX = Fixed(x) - Fixed(-0.5);
    Fixed centerY = Fixed(y) - Fixed(-0.5);
    // Tree trunk and leaf palette by climate/kind.
    float temperature = terrainTemperature(x, y, zone);
    float green = temperature * 50.0f + 120.0f;
    float blue = temperature * 100.0f + 50.0f;
    // The trunk's colours at its foot and at its top.
    // The original draws g, b in that order for both colours.
    plasma::Vector<3, float> trunkFoot(240.0f, green + rand() % 80, blue + rand() % 50);
    plasma::Vector<3, float> trunkTop(240.0f, green + rand() % 80, blue + rand() % 50);
    // Trunk shape profile: palm height/radius transforms, per-kind radius overrides and minimum
    // radius.
    if (kind == 5) {
        height = (int)(height * 0.7f);
        radius = (int)(size * 0.2f);
        if (radius > 3)
            radius = 3;
        float tall = (float)(radius * 8);
        if (tall > (float)height)
            height = (int)tall;
    } else if (kind == 1) {
        footRadius *= 0.5f;
        topRadius = 0.1f;
        height *= 2;
    } else if (kind == 6) {
        topRadius = footRadius * 0.5f;
        // Procedural RGB palette and brightness coefficients for this surface.
    } else if (kind == 3) {
        trunkFoot = plasma::Vector<3, float>(240.0f, 180.0f, 120.0f);
        footRadius = 2.0f;
        trunkTop = plasma::Vector<3, float>(220.0f, 100.0f, 50.0f);
        topRadius = 2.0f;
    } else if (kind == 2) {
        footRadius = 1.5f;
        topRadius = 1.5f;
        trunkFoot = plasma::Vector<3, float>(255.0f, 255.0f, 255.0f);
        trunkTop = plasma::Vector<3, float>(255.0f, 255.0f, 255.0f);
    }
    if (footRadius < 0.3f)
        footRadius = 0.3f;
    if (topRadius < 0.3f)
        topRadius = 0.3f;

    // The foliage colours: green in warm columns (and for kinds 3 and 4), otherwise red, orange or
    // pale; fruit only with the latter.
    plasma::Vector<3, float> leaves;
    plasma::Vector<3, float> leavesLight;
    bool emitLeaves = false;
    float greenChance = (temperature - 0.5f) * 10.0f;
    if (temperature < 0.0f)
        temperature = 0.0f;
    else if (temperature > 1.0f)
        // Tree trunk and leaf palette by climate/kind.
        temperature = 1.0f;
    if (greenChance > rand() / float(RAND_MAX) || kind == 4 || kind == 3) {
        // The original draws r, g, b in that order for every leaf colour below.
        leaves = plasma::Vector<3, float>(rand() % 20, rand() % 155 + 50, rand() % 100);
        leaves = clampChannels(leaves);
        float light = rand() % 100 + 50;
        leavesLight = clampChannels(leaves + plasma::Vector<3, float>(light, light, 0.0f));
    } else if (terrainHumidity(x, y, zone) > 0.5f) {
        leaves = plasma::Vector<3, float>(rand() % 55 + 200, rand() % 100, rand() % 50);
        float light = rand() % 100 + 50;
        leavesLight = clampColor(leaves + plasma::Vector<3, float>(light, light, 0.0f));
        emitLeaves = true;
    } else {
        switch (rand() % 2) {
        case 0: {
            leaves = clampColor(plasma::Vector<3, float>(rand() % 55 + 200, 0.0f, rand() % 200));
            float light = rand() % 100 + 100;
            leavesLight = clampColor(leaves + plasma::Vector<3, float>(light, light, light));
            emitLeaves = true;
            break;
        }
        case 1: {
            leaves = clampColor(plasma::Vector<3, float>(rand() % 20, rand() % 100 + 120, rand() % 100));
            float light = rand() % 150 + 100;
            leavesLight = clampColor(leaves + plasma::Vector<3, float>(light, light, 0.0f));
            break;
        }
        }
    }
    if (kind == 2) {
        leaves = plasma::Vector<3, float>(150.0f, 255.0f, 0.0f);
        leavesLight = plasma::Vector<3, float>(244.0f, 255.0f, 0.0f);
        emitLeaves = false;
        // Tree trunk and leaf palette by climate/kind.
    }
    // Cold columns: snow on the foliage and the trunk.
    if (temperature < 0.2f) {
        float snow = 1.0f - (temperature - 0.1f) / 0.1f;
        if (snow > 1.0f)
            snow = 1.0f;
        float rest = 1.0f - snow;
        leaves = snowColor(x, y) * snow + leaves * rest;
        // Snow-covered trunk base color palette (120,120,80).
        leavesLight = snowColor(x, y) * snow + leavesLight * rest;
        trunkFoot = plasma::Vector<3, float>(120.0f, 120.0f, 80.0f) * snow + trunkFoot * rest;
    }

    // Use the native root, branch and emitter builder, with pigment from
    // this particular grove. No extra draws from the zone's random stream.
    const auto &look=wollay::wildLook(habitat);
    plasma::Vector<3,float> bloom;
    if(look.kind!=wollay::NoWildBiome) {
        const auto h=wollay::landHash(0x72756e65u,x/36,y/36);
        const float wash=(h%13)*.011f;
        for(int k=0;k<3;++k) {
            bloom[k]=wollay::wildChannel(look.bloom,k);
            const float wood=wollay::wildChannel(look.bark,k);
            const float tips=wollay::wildChannel(look.tips,k);
            trunkFoot[k]=wood*(.79f+wash);
            trunkTop[k]=wood*.74f+tips*.26f;
            leaves[k]=wollay::wildChannel(look.shade,k)*(1.f-wash)+tips*wash;
            leavesLight[k]=tips*(1.f-wash)+bloom[k]*wash;
        }
    }

    // A leaning trunk's top stays inside the zone.
    float leanX = 0.0f;
    float leanY = 0.0f;
    if (kind == 3) {
        leanX = (0.5f - rand() / float(RAND_MAX)) * height;
        leanY = (0.5f - rand() / float(RAND_MAX)) * height;
        float topX = x + leanX;
        if (zone->m_position[0] * BlocksPerZone > topX - radius ||
            topX + radius >= zone->m_position[0] * BlocksPerZone + BlocksPerZone)
            leanX = 0.0f;
        float topY = y + leanY;
        if (zone->m_position[1] * BlocksPerZone > topY - radius ||
            topY + radius >= zone->m_position[1] * BlocksPerZone + BlocksPerZone)
            leanY = 0.0f;
    }

    // The trunk, column by column from its top down to two blocks below the ground; its radius blends
    // from the foot's to the top's.
    for (int i = (int)(x - footRadius - 1.0f); i <= x + footRadius + 1.0f; i++) {
        for (int j = (int)(y - footRadius - 1.0f); j <= y + footRadius + 1.0f; j++) {
            for (int k = z + height; k >= z - 2; k--) {
                float along = (k - z + 2) / (height + 2.0f);
                if (along < 0.0f)
                    along = 0.0f;
                float curve = along * along;
                float r = (1.0f - curve) * footRadius + curve * topRadius;
                int columnX = i;
                int columnY = j;
                if (kind == 3) {
                    columnX = (int)(leanX * curve + i);
                    columnY = (int)(leanY * curve + j);
                }
                // Trunk outline method threshold and gnarled-trunk noise coefficients.
                plasma::Vector<2, double> offset;
                if (r > 0.8f) {
                    double dy = toBlocks(Fixed(j) - centerY);
                    double dx = toBlocks(Fixed(i) - centerX);
                    if (kind == 6) {
                        // A gnarled trunk: the outline wanders with noise.
                        float wobble = 5.0f / r;
                        offset = plasma::Vector<2, double>(noise(j * 0.025, k * 0.025) * wobble + dx / r,
                                                           noise(i * 0.025, k * 0.025 + 8473.0) * wobble + dy / r);
                    } else {
                        offset = plasma::Vector<2, double>(dx / r, dy / r);
                    }
                } else {
                    offset = plasma::Vector<2, double>((double)(i - (int)centerX) / r, (double)(j - (int)centerY) / r);
                }
                // Inside the trunk's outline only. A height of -2 makes the blend 0/0 and the outline NaN, which
                // holds nothing.
                if (offset[1] * offset[1] + offset[0] * offset[0] <= 1.0) {
                    if (getBlock(columnX, columnY, k, zone).type & (1 << BlockFlagInterior))
                        continue;
                    plasma::Vector<3, float> color = trunkFoot * (1.0f - along) + trunkTop * along;
                    if (kind == 2 && rand() % SnowTrunkDarkPatchChanceDenominator == 0)
                        color = plasma::Vector<3, float>(50.0f, 50.0f, 50.0f);
                    color = (plasma::Vector<3, float>(50.0f, 120.0f, 60.0f) - color) *
                                colorBlend(columnX, columnY, k, zone) +
                            color;
                    if (kind == 6)
                        setBlock(columnX, columnY, k, Block(plasma::Vector<3, unsigned char>(color), BlockTree), zone);
                    else
                        setBlock(
                            columnX, columnY, k,
                            Block(plasma::Vector<3, unsigned char>(color), BlockTree | (1 << BlockFlagDestructible)),
                            zone);
                }
            }
        }
    }

    if (kind == 6) {
        // Five to eight roots, each a chain of shrinking spheres reaching out and down from the foot.
        int roots = rand() % BroadTreeRootCountRange + BroadTreeMinimumRoots;
        float start = (float)(rand() * 6.283185307179586 / double(RAND_MAX));
        double footX = toBlocks(centerX);
        // Tree shape profile: Broad-tree root reach/step/drop and sphere taper schedule.
        double footY = toBlocks(centerY);
        float reach = footRadius * 0.75f;
        for (int b = 0; b < roots; b++) {
            float angle = (float)(b * 3.141592653589793 * 2.0 / roots + start);
            plasma::Vector<3, float> direction = plasma::Vector<3, float>(cos(angle), sin(angle), 0.0f) * footRadius;
            plasma::Vector<3, float> half = direction * 0.5f;
            plasma::Vector<3, double> point(footX + half[0], footY + half[1], z + half[2]);
            float stepX = reach * cos(angle) * 0.1f;
            float stepY = sin(angle) * reach * 0.1f;
            float drop = reach * 0.05f;
            for (int s = 0; s <= 140; s += 7) {
                fillSphere((int)point[0], (int)point[1], (int)point[2], (float)(10 - s / 20),
                           Block(plasma::Vector<3, unsigned char>(trunkFoot), BlockTree | (1 << BlockFlagDestructible)),
                           zone, true, true);
                point[0] += stepX;
                point[1] += stepY;
                point[2] -= rand() * drop / float(RAND_MAX);
            }
        }
    } else {
        if (kind != 1 && kind != 3) {
            // The foot flares out over the two lowest levels; each level's spheres sit further out than the
            // one above.
            float offset = -1.0f;
            // Tree shape profile: Two-level trunk flare radius profile offsets/divisor.
            for (int k = z; k > z - 2; k--) {
                float r = (k - z + 4) * footRadius / 5.0f;
                offset += r;
                fillSphere((int)(x - offset), y, k, r,
                           Block(plasma::Vector<3, unsigned char>(trunkFoot), BlockTree | (1 << BlockFlagDestructible)),
                           zone, true, true);
                fillSphere((int)(x + 1 + offset), y, k, r,
                           Block(plasma::Vector<3, unsigned char>(trunkFoot), BlockTree | (1 << BlockFlagDestructible)),
                           zone, true, true);
                fillSphere(x, (int)(y - offset), k, r,
                           Block(plasma::Vector<3, unsigned char>(trunkFoot), BlockTree | (1 << BlockFlagDestructible)),
                           zone, true, true);
                fillSphere(x, (int)(y + 1 + offset), k, r,
                           Block(plasma::Vector<3, unsigned char>(trunkFoot), BlockTree | (1 << BlockFlagDestructible)),
                           zone, true, true);
            }
        }
        if (kind == 3) {
            // The leaning trunk's top: the leaf sprites in four turns.
            int topX = (int)(centerX + Fixed(leanX));
            int topY = (int)(centerY + Fixed(leanY));
            int crown = z + height - PalmLeafCrownDrop;
            Sprite *leafSprite = m_spriteManager.sprite(SpritePalmLeaf);
            if (leafSprite) {
                plasma::Vector<4, int> placementMargins(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                placeSprite(leafSprite,
                            plasma::Vector<3, int>(topX - leafSprite->m_size[0] / 2, topY + 1,
                                                   crown + rand() % PalmLeafCrownJitterRange),
                            0, 40, PlacementPlain, zone, false, placementMargins, 0);
                plasma::Vector<4, int> placementMargins1(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                placeSprite(leafSprite,
                            plasma::Vector<3, int>(topX + 1, topY - leafSprite->m_size[0] / 2, crown + rand() % 3), 1,
                            40, PlacementPlain, zone, false, placementMargins1, 0);
                plasma::Vector<4, int> placementMargins2(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                placeSprite(leafSprite,
                            plasma::Vector<3, int>(topX - leafSprite->m_size[0] / 2, topY - leafSprite->m_size[1],
                                                   crown + rand() % 3),
                            2, 40, PlacementPlain, zone, false, placementMargins2, 0);
                plasma::Vector<4, int> placementMargins3(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                placeSprite(leafSprite,
                            plasma::Vector<3, int>(topX - leafSprite->m_size[1], topY - leafSprite->m_size[0] / 2,
                                                   crown + rand() % 3),
                            3, 40, PlacementPlain, zone, false, placementMargins3, 0);
            }
            Sprite *innerSprite = m_spriteManager.sprite(SpritePalmLeafDiagonal);
            if (innerSprite) {
                plasma::Vector<4, int> placementMargins(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                placeSprite(innerSprite,
                            plasma::Vector<3, int>(topX + 1, topY + 1, crown + rand() % PalmInnerCrownJitterRange), 0,
                            40, PlacementPlain, zone, false, placementMargins, 0);
                plasma::Vector<4, int> placementMargins1(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                placeSprite(innerSprite,
                            plasma::Vector<3, int>(topX + 1, topY - innerSprite->m_size[1],
                                                   crown + rand() % PalmInnerCrownJitterRange),
                            1, 40, PlacementPlain, zone, false, placementMargins1, 0);
                plasma::Vector<4, int> placementMargins2(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                placeSprite(innerSprite,
                            plasma::Vector<3, int>(topX - innerSprite->m_size[1], topY - innerSprite->m_size[1],
                                                   crown + rand() % PalmInnerCrownJitterRange),
                            2, 40, PlacementPlain, zone, false, placementMargins2, 0);
                plasma::Vector<4, int> placementMargins3(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
                placeSprite(innerSprite,
                            plasma::Vector<3, int>(topX - innerSprite->m_size[1], topY + 1,
                                                   crown + rand() % PalmInnerCrownJitterRange),
                            PalmInnerCrownJitterRange, 40, PlacementPlain, zone, false, placementMargins3, 0);
            }
        }
    }
    // Now and then a plant of type 61 at the top of a tree above the snow temperature.
    if (rand() % PalmFruitChanceDenominator == 0 && temperature > 0.2f) {
        Zone::Plant plant;
        plant.type = PlantBirdAndOwlEmitter;
        plant.position = plasma::Vector<3, Fixed>(centerX, centerY, Fixed(z + height));
        zone->m_plants.push_back(plant);
    }

    // Tree shape profile: Palm frond count, vertical origin and length profile.
    if (kind == 5) {
        // A palm: fronds arching out from the upper part of the trunk, every other one only now and then,
        // each ending in foliage.
        int fronds = (int)(height / 4 + 6 + radius * 0.5f);
        // Two draws are not used.
        rand();
        rand();
        float start = (float)(rand() % 8 * 0.7853981633974483);
        for (int b = 0; b < fronds; b++) {
            if (b % 2 != 0 && rand() % PalmDiagonalFrondOmissionDenominator != 0)
                continue;
            double footX = toBlocks(centerX);
            double footY = toBlocks(centerY);
            float along = b * 0.6f / (fronds - 1) + 0.6f;
            // Tree shape profile: branch angle and crown placement coefficients.
            double footZ = height * along + z;
            float angle = (float)(b * 3.141592653589793 * 0.25 + start);
            float s = sin(angle);
            float c = cos(angle);
            plasma::Vector<3, float> direction = plasma::Vector<3, float>(c, s, 0.0f) * footRadius;
            plasma::Vector<3, double> root(direction[0] + footX, direction[1] + footY, direction[2] + footZ);
            plasma::Vector<3, float> color = trunkFoot * (1.0f - along) + trunkTop * along;
            for (int i = 0; i < 3; i++) {
                if (color[i] < 0.0f)
                    color[i] = 0.0f;
                if (color[i] > 255.0f)
                    color[i] = 255.0f;
            }
            int segments = height / 2 + rand() % (height / 2) + b * height / 4 / fronds;
            float length = radius * 8.0f * (1.0f - along) + radius;
            float lengthY = length * s;
            float lengthX = length * c;
            for (int i = 0; i <= segments * 2; i++) {
                float t = 1.0f - (float)i / (segments * 2);
                float arc = 1.0f - t * t;
                Fixed fz(i * 0.5f + root[2]);
                Fixed fy(arc * lengthY + root[1]);
                Fixed fx(arc * lengthX + root[0]);
                if (getBlock(fx, fy, fz, zone).type & (1 << BlockFlagInterior))
                    continue;
                Fixed above = fz + Fixed(1);
                if (getBlock(fx, fy, above, zone).type & (1 << BlockFlagInterior))
                    continue;
                setBlock((int)fx, (int)fy, (int)fz,
                         Block(plasma::Vector<3, unsigned char>(color), BlockTree | (1 << BlockFlagDestructible)),
                         zone);
                setBlock((int)fx, (int)fy, (int)above,
                         Block(plasma::Vector<3, unsigned char>(color), BlockTree | (1 << BlockFlagDestructible)),
                         zone);
                if (i != segments * 2 &&
                    (i % PalmFrondFoliageStep != 0 || rand() % PalmFrondFoliageChanceDenominator != 0))
                    // Tree shape profile: Palm foliage chance, radius and placement profiles. Tree shape profile:
                    // branch angle and crown placement coefficients.
                    continue;
                // Foliage, kept inside the zone.
                float blob = (rand() * (arc * 0.75f) / float(RAND_MAX) + 0.25f) * (segments * 0.5f) + 2.0f;
                // Tree shape profile: branch angle and crown placement coefficients.
                float inner = (rand() * 0.5f / float(RAND_MAX) + 0.5f) * blob;
                plasma::Vector<3, Fixed> center(fx + Fixed(blob * c * 0.25f), fy + Fixed(blob * s * 0.25f), above);
                Fixed extent(blob);
                if (center[0] - extent - Fixed(1) < Fixed(zone->m_position[0] * BlocksPerZone))
                    center[0] = Fixed(zone->m_position[0] * BlocksPerZone + blob + 1.0f);
                if (center[1] - extent - Fixed(1) < Fixed(zone->m_position[1] * BlocksPerZone))
                    center[1] = Fixed(zone->m_position[1] * BlocksPerZone + blob + 1.0f);
                if (center[0] + extent + Fixed(1) >= Fixed(zone->m_position[0] * BlocksPerZone + BlocksPerZone))
                    center[0] = Fixed(zone->m_position[0] * BlocksPerZone + BlocksPerZone - blob - 2.0f);
                if (center[1] + extent + Fixed(1) >= Fixed(zone->m_position[1] * BlocksPerZone + BlocksPerZone))
                    center[1] = Fixed(zone->m_position[1] * BlocksPerZone + BlocksPerZone - blob - 2.0f);
                growFoliage((int)center[0], (int)center[1], (int)center[2], blob, inner, leaves, leavesLight, 5, zone, habitat);
                if (emitLeaves) {
                    Zone::Plant leafEmitter;
                    leafEmitter.type = PlantLeafEmitter;
                    leafEmitter.position = center;
                    leafEmitter.color = leaves / 255.0f;
                    zone->m_plants.push_back(leafEmitter);
                }
            }
        }
    } else if (kind == 0 || kind == 4 || kind == 2) {
        // A round crown on top, and four to eight branches each ending in a smaller crown.
        int branches = rand() % RoundTreeBranchCountRange + RoundTreeMinimumBranches;
        // Tree shape profile: Round crown density, radius and branch reach profiles.
        float start = (float)(rand() * 6.283185307179586 / double(RAND_MAX));
        float density = rand() * 0.8f / float(RAND_MAX) + 0.6f;
        float crown = (float)((rand() * 1.25f / float(RAND_MAX) + 2.0) * footRadius);
        growFoliage((int)centerX, (int)centerY, z + height, crown, crown * density, leaves, leavesLight, kind, zone, habitat);
        double footY = toBlocks(centerY);
        double footX = toBlocks(centerX);
        float reach = footRadius * 0.75f;
        for (int b = 0; b < branches; b++) {
            float along = rand() * 0.5f / float(RAND_MAX) + 0.5f;
            double footZ = along * height + z;
            float angle = (float)(b * 3.141592653589793 * 2.0 / branches + start);
            float s = sin(angle);
            float c = cos(angle);
            plasma::Vector<3, float> direction = plasma::Vector<3, float>(c, s, 0.0f) * footRadius;
            plasma::Vector<3, float> half = direction * 0.5f;
            plasma::Vector<3, double> point(half[0] + footX, half[1] + footY, half[2] + footZ);
            plasma::Vector<3, float> color = trunkFoot * (1.0f - along) + trunkTop * along;
            float stepX = c * reach * 0.5f;
            float stepY = s * reach * 0.5f;
            // Tree shape profile: Round branch segment budget, thickness threshold and crown lift.
            float climb = reach * 0.5f;
            for (int step = 6; step > 0; step--) {
                if (kind != 2 && kind != 4 && footRadius > 1.5f)
                    fillSphere((int)point[0], (int)point[1], (int)point[2], 2.0f,
                               Block(plasma::Vector<3, unsigned char>(color), BlockTree | (1 << BlockFlagDestructible)),
                               zone, true, true);
                point[0] += stepX;
                point[1] += stepY;
                point[2] += rand() * climb / float(RAND_MAX);
                // Object layout: per-axis dimensions and placement offsets for this model.
            }
            float size = (float)((rand() * 1.25f / float(RAND_MAX) + 2.0) * footRadius);
            if (zone->m_position[0] * BlocksPerZone > point[0] - size - 1.0)
                point[0] = zone->m_position[0] * BlocksPerZone + size + 1.0f;
            if (zone->m_position[1] * BlocksPerZone > point[1] - size - 1.0)
                point[1] = zone->m_position[1] * BlocksPerZone + size + 1.0f;
            if (size + point[0] + 1.0 >= zone->m_position[0] * BlocksPerZone + BlocksPerZone)
                point[0] = zone->m_position[0] * BlocksPerZone + BlocksPerZone - size - 2.0f;
            if (size + point[1] + 1.0 >= zone->m_position[1] * BlocksPerZone + BlocksPerZone)
                point[1] = zone->m_position[1] * BlocksPerZone + BlocksPerZone - size - 2.0f;
            if (b > 4)
                // Tree shape profile: branch angle and crown placement coefficients.
                point[2] += density * size * 0.5f;
            float lift = density * size * 0.25f;
            growFoliage((int)point[0], (int)point[1], (int)(lift + point[2]), size, density * size, leaves, leavesLight,
                        kind, zone, habitat);
            if (emitLeaves) {
                Zone::Plant leafEmitter;
                leafEmitter.type = PlantLeafEmitter;
                leafEmitter.position = plasma::Vector<3, Fixed>(
                    plasma::Vector<3, double>(point[0] + 0.0, point[1] + 0.0, point[2] + lift));
                leafEmitter.color = leaves / 255.0f;
                zone->m_plants.push_back(leafEmitter);
            }
        }
    } else if (kind == 6) {
        // A broad tree: eight to twelve long branches climbing from the trunk, thinning as they go, with
        // foliage along their outer part.
        int branches = rand() % BroadTreeBranchCountRange + BroadTreeMinimumBranches;
        float start = (float)(rand() * 6.283185307179586 / double(RAND_MAX));
        // Two draws are not used.
        rand();
        rand();
        double footY = toBlocks(centerY);
        double footX = toBlocks(centerX);
        float reach = footRadius * 0.75f;
        for (int b = 0; b < branches; b++) {
            float along = rand() * 0.5f / float(RAND_MAX) + 0.5f;
            double footZ = height * along + z;
            float angle = (float)(b * 3.141592653589793 * 2.0 / branches + start);
            float s = sin(angle);
            plasma::Vector<3, float> direction(cos(angle), s, 0.0f);
            float side = (float)(angle + 1.5707963267948966);
            float sideY = sin(side);
            float sideX = cos(side);
            plasma::Vector<3, float> half = direction * footRadius * 0.5f;
            plasma::Vector<3, double> point(half[0] + footX, half[1] + footY, half[2] + footZ);
            // Tree shape profile: Broad branches: step/taper schedule and outer foliage density/placement.
            plasma::Vector<3, float> color = trunkFoot * (1.0f - along) + trunkTop * along;
            for (int step = 0, length = 0; step <= 200; step += 5, length++) {
                float thickness = 6.5f - step / 40.0f;
                fillSphere((int)point[0], (int)point[1], (int)point[2], thickness,
                           Block(plasma::Vector<3, unsigned char>(color), BlockTree | (1 << BlockFlagDestructible)),
                           zone, true, true);
                if (length > 10) {
                    // Foliage on both sides of the branch, more of it further out.
                    for (int tries = 5; tries > 0; tries--) {
                        // The original draws inner, radius, z, y, x in that order for both calls.
                        if (rand() % 120 < length - 10)
                            growFoliage((int)(rand() % 20 + point[0] - 10.0 + sideX * 4.0f),
                                        (int)(rand() % 20 + point[1] - 10.0 + sideY * 4.0f),
                                        (int)(rand() % (2 - (int)(thickness * -2.0f)) + (point[2] - 3.0)),
                                        (float)(rand() % 4 + 4), (float)(rand() % 4 + 4), leaves, leavesLight, 6, zone);
                        // The other side's foliage rises twice as high: (1 - t) * 2.
                        if (rand() % 120 < length - 10)
                            growFoliage((int)(rand() % 20 + point[0] - 10.0 - sideX * 4.0f),
                                        (int)(rand() % 20 + point[1] - 10.0 - sideY * 4.0f),
                                        (int)(rand() % ((1 - (int)(thickness * -2.0f)) * 2) + (point[2] - 3.0)),
                                        (float)(rand() % 4 + 4), (float)(rand() % 4 + 4), leaves, leavesLight, 6, zone);
                    }
                    if (emitLeaves) {
                        Zone::Plant leafEmitter;
                        leafEmitter.type = PlantLeafEmitter;
                        leafEmitter.position = plasma::Vector<3, Fixed>(point);
                        leafEmitter.color = leaves / 255.0f;
                        zone->m_plants.push_back(leafEmitter);
                    }
                    // Tree shape profile: Broad branch lateral and vertical growth rates.
                }
                point[0] += direction[0] * reach * 0.075f;
                point[1] += direction[1] * reach * 0.075f;
                point[2] += reach * 0.1f * length / 40.0f;
            }
        }
    } else if (kind == 1) {
        // A conifer: thirty layers of discs spiralling up the trunk, each layer a slanting line of discs
        // from the rim inwards, shaded from the needle colour at the trunk to the tip colour at the rim,
        // snowy in cold columns; two needle blocks on top.
        float angle = (float)(rand() * 6.283185307179586 / double(RAND_MAX));
        // The original draws b, g, r in that order for both colours.
        plasma::Vector<3, float> needles(
            plasma::Vector<3, unsigned char>(rand() % 100, rand() % 50 + 100, rand() % 100));
        plasma::Vector<3, float> tips(plasma::Vector<3, unsigned char>(rand() % 100, rand() % 50 + 100, rand() % 100));
        // Tree shape profile: Conifer droop, disc sampling, layer angle step and crown height fraction.
        float spread = (float)radius;
        float droop = -radius * 0.3f;
        if(look.kind!=wollay::NoWildBiome) {
            needles=leaves;
            tips=leavesLight;
            // Rime curls down over the next whorl. In the pine hills each
            // tier turns upwards, revealing the dark underside of the bough.
            droop=radius*(look.kind==wollay::Frostbloom?-.49f:.14f);
            if(look.form==wollay::Aspect::Basin)droop-=radius*.14f;
            if(look.form==wollay::Aspect::Crags)spread*=.74f;
        }
        int segments = height / 3;
        for (int layer = 0; layer < 30; layer++) {
            angle = (float)(angle + 0.9424778335276408);
            float along = layer * 0.7f / 30.0f + 0.3f;
            float c = cos(angle) * spread;
            float s = sin(angle) * spread;
            float out = (1.0f - along) * 2.0f;
            if(look.kind!=wollay::NoWildBiome) {
                const int whorl=look.form==wollay::Aspect::Steps?6:4;
                out*=1.f-.055f*(layer%whorl);
            }
            double layerZ = along * height + z;
            double rimX = x + (double)(out * c);
            double rimY = y + (double)(out * s);
            double rimZ = layerZ + (double)(out * droop);
            // Each disc lies on the line from the rim to the trunk, interpolated in double precision.
            for (int i = segments; i > 0; i--) {
                float t = (float)i / segments;
                float u = 1.0f - t;
                double px = t * rimX + u * (double)x;
                double py = t * rimY + u * (double)y;
                double pz = t * rimZ + u * layerZ;
                if(look.kind==wollay::Emberpine)pz-=radius*out*u*t*.69f;
                if(look.kind==wollay::Frostbloom)pz+=radius*out*u*t*.46f;
                const bool flowers=look.kind!=wollay::NoWildBiome && t>.83f &&
                    (wollay::landHash(unsigned(layer),x,y)&3u)==1u;
                if (temperature < 0.3f && !flowers)
                    fillCircle((int)px, (int)py, (int)(pz + 1.0), 2.0f,
                               Block(plasma::Vector<3, unsigned char>(snowColor(x, y)),
                                     BlockLeaves | (1 << BlockFlagDestructible)),
                               zone, true, false);
                plasma::Vector<3, float> color = needles * u + tips * t;
                if(flowers)color=bloom*.86f+tips*.14f;
                fillCircle((int)px, (int)py, (int)pz, 2.0f,
                           Block(plasma::Vector<3, unsigned char>(color), BlockLeaves | (1 << BlockFlagDestructible)),
                           zone, true, false);
            }
            setBlock(x, y, z + height + 1,
                     Block(plasma::Vector<3, unsigned char>(needles), BlockLeaves | (1 << BlockFlagDestructible)),
                     zone);
            setBlock(x, y, z + height,
                     Block(plasma::Vector<3, unsigned char>(needles), BlockLeaves | (1 << BlockFlagDestructible)),
                     zone);
        }
    }
}

namespace {
enum {
    LedgeMushroomChanceDenominator = 4
};
enum {
    RiverbankReedChanceDenominator = 200
};
enum {
    DungeonPlacementInset = 32
};
enum {
    ReedMoundRadiusRange = 3
};
enum {
    TreeGridRows = 8
};
enum {
    TreeGridSampleCenterOffset = 8
};
enum {
    TreeHumiditySampleOffset = 8
};
enum {
    TreeGridRowInset = 8
};
enum {
    SignpostZoneMargin = 16
};
enum {
    SignpostZoneRandomRange = 224
};
enum {
    WildCreatureGridWidth = 3
};
enum {
    WildCreatureGridHeight = 3
};
enum {
    ZoneSeedRowShift = 16
};
enum {
    LedgeSpawnChanceDenominator = 30
};
enum {
    LedgeSpawnKindChoiceCount = 4
};
enum {
    OreChoiceBucketCount = 10
};
enum {
    GemChoiceBucketCount = 100
};
enum {
    CanyonRockLatticeExtent = 0x300
};
enum {
    CanyonRockLatticeStep = 0x100
};
enum {
    CanyonRockChanceDenominator = 4
};
enum {
    CanyonRockLatticeDivisor = 3
};
enum {
    CanyonRockLatticeInset = 42
};
enum {
    LandmarkRockHeightRange = 100
};
enum {
    LandmarkTreeHeight = 80
};
enum {
    BoulderCountRange = 4
};
enum {
    BoulderRadiusRange = 40
};
enum {
    BoulderMinimumRadius = 10
};
enum {
    BoulderHeightRange = 25
};
enum {
    CampPlacementAttempts = 10
};
enum {
    CampPlacementMargin = 48
};
enum {
    CampPlacementRandomRange = 160
};
enum {
    MoundCountRange = 10
};
enum {
    MoundRadiusRange = 8
};
enum {
    MoundMinimumRadius = 3
};
enum {
    PortalPillarCountRange = 3
};
enum {
    PortalMinimumPillars = 6
};
enum {
    EncounterLatticeExtent = 0xfc
};
enum {
    EncounterLatticeStep = 18
};
enum {
    EncounterZoneInset = 4
};
enum {
    WildGroupGridInset = 24
};
enum {
    WildGroupGridStep = 85
};
enum {
    WildGroupGridJitterRange = 10
};
enum {
    WildGroupColdRejectionDenominator = 4
};
enum {
    HarvestablePlantChanceDenominator = 3
};
enum {
    HarvestablePlantKindChoiceCount = 4
};
enum {
    RoadLampLatticeYPhase = 90
};
enum {
    RoadLampLatticeModulus = 470
};
enum {
    RoadLampChanceDenominator = 16
};
enum {
    UnderwaterDecorationDepthLimit = 4
};
enum {
    LedgeSpawnRowMultiplier = 3
};
enum {
    LedgeSpawnGridModulus = 7
};
enum {
    InitialGroundDepth = 8
};
enum {
    CanyonRockHorizontalSizeRange = 10
};
enum {
    CanyonRockMinimumHorizontalSize = 20
};
enum {
    CanyonRockVerticalSizeRange = 16
};
enum {
    PortalPillarBaseLift = 4
};
enum {
    PortalPillarVerticalSampleExtent = 20
};
enum {
    EncounterLatticeColumnStep = 3
};
enum {
    EncounterLatticeSelectionModulus = 5
};
enum {
    LandmarkRockMinimumHeight = 100
};
enum {
    LandmarkTreeRadius = 80
};
}

// Generates the zone at zone coordinates (256 x 256 block columns): the regions around it first,
// then the terrain columns, the region record's special structures, plants, objects, spawns and
// the saved state.
namespace {
// Sparse ruin plots and open encounter grids can produce defenders without
// designating a leader. Retain their established species, behavior and spawn
// slots whenever possible. Only the centre zone owns a surface dungeon boss.
void ensureSurfaceDungeonLeader(World &world, Zone &zone, const Region::Record &site)
{
    if (!wollay::hasDungeon(site.kind) || site.kind == Region::Record::SceneryCastle)
        return;
    const int x = static_cast<int>(site.center[0]);
    const int y = static_cast<int>(site.center[1]);
    if (x / BlocksPerZone != zone.m_position[0] || y / BlocksPerZone != zone.m_position[1])
        return;

    Spawn *leader = nullptr;
    int nearest = 0;
    for (Spawn *resident : zone.m_spawns) {
        if (resident->hostilityType != HostilityEnemy)
            continue;
        if (resident->missionResident)
            return;
        if (!(resident->appearance.appearanceFlags & (1 << AppearanceFlagMissionLevel)))
            continue;
        const int dx = static_cast<int>(resident->position[0]) - x;
        const int dy = static_cast<int>(resident->position[1]) - y;
        const int distance = dx * dx + dy * dy;
        if (!leader || distance < nearest) {
            leader = resident;
            nearest = distance;
        }
    }
    if (!leader) {
        // An empty site still needs a reachable target. Inspect the actual
        // floor, including caves, flooded basins and built ruins.
        const int directions[][2] = {{0,0},{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};
        for (int radius = 0; radius <= 112 && !leader; radius += 16) {
            for (const auto &direction : directions) {
                const int px = x + radius * direction[0], py = y + radius * direction[1];
                if (px / BlocksPerZone != zone.m_position[0] || py / BlocksPerZone != zone.m_position[1])
                    continue;
                Field *field = world.getField(px, py, &zone);
                if (!field) continue;
                int z = field->m_groundZ;
                while (z > field->m_baseZ && !world.getBlock(px, py, z, &zone).isSolid()) --z;
                while (z < field->m_baseZ + field->m_size && world.getBlock(px, py, z, &zone).isSolid()) ++z;
                if (!world.getBlock(px, py, z-1, &zone).isSolid() ||
                    world.getBlock(px, py, z, &zone).isSolid() || world.getBlock(px, py, z+1, &zone).isSolid())
                    continue;
                leader = new Spawn;
                leader->position = plasma::Vector<3,Fixed>(Fixed(px)+0.5f, Fixed(py)+0.5f, Fixed(z));
                leader->race = world.getBlock(px, py, z, &zone).blockType() == BlockWater ? RaceFrogmanMale : RaceSkeleton;
                leader->hostilityType = HostilityEnemy;
                leader->level = site.level;
                leader->rarity = static_cast<unsigned char>(site.rarity);
                leader->m_behavior = new CombatBehavior(20.0f);
                zone.m_spawns.push_back(leader);
                break;
            }
        }
    }
    if (leader) {
        leader->appearance.appearanceFlags |= (1 << AppearanceFlagTinted) | (1 << AppearanceFlagMissionLevel);
        leader->missionResident = true;
    }
}
}

namespace shore_banks {
struct Reach { int x,y; river::Terrace terrace; float edge; };

static void drainShelf(World &w,Zone &z,const Reach &reach)
{
    const int x=reach.x,y=reach.y;
    const auto &t=reach.terrace;
    const int lip=t.bed;
    const Block original=w.getBlock(x,y,lip,&z);
    if(original.isInterior() || (original.blockType()!=BlockWet && original.blockType()!=BlockWater))return;
    const unsigned grain=wollay::landHash(w.m_generationSeed,x/3,y/3);
    const int tone=int(grain%15u)-7;
    const plasma::Vector<3,unsigned char> sediment(113+tone,103+tone,75+tone);
    const auto deposit=[&](int h) {
        w.setBlock(x,y,h,Block(sediment,BlockGround),&z);
    };
    const bool spine=reach.edge>.62f;
    if(t.wetLayers()>0) {
        const int floor=t.firstWet-1;
        const Block bed=w.getBlock(x,y,floor,&z);
        // Pool height stays shared with the harbor survey. The edge of a
        // supported bank shoals in steps toward the open swimming channel.
        const int layers=river::poolDepth(t,reach.edge);
        if(bed.isSolid() && !bed.isInterior() && bed.blockType()!=BlockRoad &&
           bed.blockType()!=BlockTree && bed.blockType()!=BlockLeaves && t.wetLayers()<=5) {
            const int shoal=t.water-layers;
            bool clear=true;
            for(int h=floor+1;h<=shoal;++h) {
                const Block above=w.getBlock(x,y,h,&z);
                if(above.isInterior() || above.blockType()!=BlockWater)clear=false;
            }
            if(clear)for(int h=floor;h<=shoal;++h)deposit(h);
        }
        return;
    }
    if(original.blockType()!=BlockWet)return;
    if(!spine) {
        if(lip>t.water+1) {
            // BlockWet draws an actual reflective film. Exposed upper rock
            // courses keep their native rock color and carry no water material.
            w.setBlock(x,y,lip,Block(original.color,BlockRock),&z);
        } else deposit(lip);
        return;
    }
    // Join the last full pool to the next one only along the narrow natural
    // drainage line. The shoulder rises through the five-block terrace;
    // changing grade gives a stepped run, while a level stretch stays a pool.
    const float phase=t.ground-float(t.water);
    const int water=t.water+int(std::clamp((phase-3.0f)*2.5f,0.f,5.f));
    const int floor=water-(reach.edge>.84f?3:2);
    if(water<=1 || !w.getBlock(x,y,floor-1,&z).isSolid())return;
    const int head=(std::max)(water+1,lip);
    for(int h=floor;h<=head;++h) {
        const Block block=w.getBlock(x,y,h,&z);
        const int type=block.blockType();
        if(block.isInterior() || type==BlockRoad || type==BlockTree || type==BlockLeaves ||
           (h>lip && block.isSolid()))return;
    }
    deposit(floor);
    for(int h=floor+1;h<=water;++h)
        w.setBlock(x,y,h,Block(plasma::Vector<3,unsigned char>(0,0,218),BlockWater),&z);
    for(int h=water+1;h<=lip;++h)w.setBlock(x,y,h,airCube,&z);
}
}

static void growRiverMargin(World &world,Zone &zone)
{
    const int ox=zone.m_position[0]*256,oy=zone.m_position[1]*256;
    // World-aligned pockets can cross an ownership boundary. Each plant is
    // decided by its own two-block cell; there is no zone-wide first-bank cap.
    for(int gy=oy;gy<oy+256;gy+=2)for(int gx=ox;gx<ox+256;gx+=2) {
        const unsigned key=wollay::landHash(world.m_generationSeed^0x83a61bu,gx,gy);
        const int x=gx+int(key&1),y=gy+int((key>>1)&1);
        const unsigned bed=wollay::landHash(world.m_generationSeed^0x32fb1u,x/12,y/12);
        // A patch has an off-center nucleus and an uneven thin rim; shared
        // twelve-block cells are independent of the 256-block zone origins.
        const int dx=x%12-(3+int(bed%6u)),dy=y%12-(3+int((bed>>5)%6u));
        const int radius=3+int((bed>>9)%4u);
        if(dx*dx+dy*dy>radius*radius || (key>>6)%7u>1u+((bed>>17)%3u))continue;
        const bool pad=((key>>19)%5u)<2u;
        shore_banks::Habitat at;
        if(!shore_banks::habitat(world,zone,x,y,pad,at)) {
            // At an edge the missing half of the pool may be owned by an
            // unloaded neighbor. Reserve this seed only on suitable local
            // roots; drawing and feeding require the complete live habitat.
            if(x-ox>=6 && y-oy>=6 && x-ox<250 && y-oy<250)continue;
            shore_banks::Surface local;
            if(!shore_banks::surface(world,zone,x,y,local) || local.top<=0 ||
               !shore_banks::soil(local.material) || local.material==BlockSnow ||
               world.getField(x,y,&zone)->temperature<=.2f || (pad && !local.water) ||
               local.depth()>(pad?4:2))continue;
            if(!local.water && x!=ox && y!=oy && x!=ox+255 && y!=oy+255) {
                bool wet=false;
                for(const auto &d:shore_banks::edge) {
                    const int nx=x+d[0],ny=y+d[1];
                    if(shore_banks::openWater(world,zone,nx,ny,local.top) ||
                       shore_banks::openWater(world,zone,nx,ny,local.top-1))wet=true;
                }
                if(!wet)continue;
            }
            at={local.bed,local.top,local.depth(),pad};
        }
        bool crowded=false;
        for(const auto &obj:zone.m_objects) {
            const float clearance=(std::max)(obj.size[0],obj.size[1])*.5f+1.f;
            if(std::abs(int(obj.position[0])-x)<=clearance && std::abs(int(obj.position[1])-y)<=clearance &&
               std::abs(int(obj.position[2])-at.water)<=4+obj.size[2]){crowded=true;break;}
        }
        if(crowded)continue;
        for(const auto &other:zone.m_plants) {
            if(std::abs(int(other.position[0])-x)<=1 && std::abs(int(other.position[1])-y)<=1 &&
               std::abs(int(other.position[2])-at.water)<=3){crowded=true;break;}
        }
        if(crowded)continue;
        Zone::Plant plant;
        plant.flags=1<<PlantFlagRiverRoot;
        if(pad) {
            plant.type=(key>>10)%4u?PlantWaterLily02:PlantWaterLily01;
            plant.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(at.water+1)-.1f};
            plant.scale=.058f+.0035f*float((key>>14)%9u);
        } else {
            const bool young=at.depth<=1 && ((key>>12)%4u==0 || dx*dx+dy*dy>radius*radius/2);
            plant.type=young?PlantMarshRush:PlantReed;
            plant.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(at.root+1)};
            plant.scale=(young?.047f:.070f)+.0035f*float((key>>14)%7u)+.021f*at.depth;
            plant.flags|=1<<PlantFlagSway;
        }
        plant.rotation=float((key>>21)%360u);
        plant.daylight=255.f;
        zone.m_plants.push_back(plant);
    }
}

void shore_banks::grow(World &world,Zone &zone)
{
    const int ox=zone.m_position[0]*256,oy=zone.m_position[1]*256;
    int placed=0;
    auto plantAt=[&](int x,int y,unsigned key) {
        if(placed>=48)return false;
        Bank bank{};
        if(!sample(world,zone,x,y,bank))return false;
        for(const auto &p:zone.m_plants){
            if(std::abs(x-int(p.position[0]))<=1 && std::abs(y-int(p.position[1]))<=1 &&
               std::abs(bank.floor+1-int(p.position[2]))<=2)return false;
        }
        for(const auto &f:zone.m_objects){
            // Also protect rectangular tables/berths turned a quarter turn.
            const float reach=(std::max)(f.size[0],f.size[1])*.5f+1.0f;
            if(std::abs(x-int(f.position[0]))<=reach && std::abs(y-int(f.position[1]))<=reach &&
               std::abs(bank.floor+1-int(f.position[2]))<=3+f.size[2])return false;
        }
        Zone::Plant plant;
        plant.type=kind(bank,key);
        plant.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(bank.floor+1)};
        plant.scale=.066f+.003f*float((key>>9)%9u);
        plant.daylight=255.f;
        if(plant.type==PlantTideWrack) {
            // The strand lies across the incoming wave, with a small variation.
            plant.rotation=float(std::atan2(float(bank.dy),float(bank.dx))*57.29578+90.)+float(int(key%31u)-15);
        } else {
            plant.rotation=float(key%360u);
            plant.flags|=1<<PlantFlagSway;
        }
        zone.m_plants.push_back(plant);++placed;return true;
    };
    // A world-aligned five-block sample grid includes the first and last
    // columns of the zone. Shuffle the visit order to share the planting budget.
    unsigned cell=wollay::landHash(world.m_generationSeed,ox,oy)%2704u;
    for(int i=0;i<2704 && placed<48;++i,cell=(cell+503u)%2704u) {
        const int rootX=(ox/5+int(cell%52u))*5,rootY=(oy/5+int(cell/52u))*5;
        const unsigned key=wollay::landHash(world.m_generationSeed^0x947b53u,rootX,rootY);
        if(key%7u>2u)continue;
        const int x=rootX+int((key>>7)%5u),y=rootY+int((key>>11)%5u);
        if(plantAt(x,y,key) && (key&256u)){
            const int dx=int((key>>18)%5u)-2,dy=int((key>>21)%5u)-2;
            plantAt(x+dx,y+dy,key>>3);
        }
    }
}

#include "RoadSignPlanting.inl"
#include "GroundSeat.inl"
#include "LooseGround.inl" // patch 770: nothing generated hangs in the air
#include "CliffSteps.inl" // patch 725: sheer walls get a rim step, a ledge and a foot
#include "RareElites.inl"
#include "FrontierEncounters.inl"
#include "CityQuarters.inl"
#include "FoeDensity.inl" // 2.2.16: roaming wild groups (the player: the overworld "feels empty")
float World::wildSurfaceAt(int wx,int wy)
{
    NOVA_GEN_SPAN(DWild);
    float route=1.f;
    const float h=terrainProfile(wx,wy,nullptr,&route,false);
    if(h<=1.f)return h;
    const float wet=vegetationDensity(wx,wy,nullptr);
    const float r1=float(1.0-fabs(noise(wx*0.04+432.0,wy*0.04+432.0)+noise(wx*0.08+432.0,wy*0.08+432.0)*0.05));
    const float r2=float(1.0-fabs(noise(wx*0.08+4234.0,wy*0.08+234.0)*0.05+noise(wx*0.05+423432.0,wy*0.05+54352.0)));
    const float rough=(1.f-r2*r2*r2)*(1.f-r2*r2*r2)+(1.f-r1*r1*r1)*(1.f-r1*r1*r1);
    const float raw=float((noise(wx*0.01+34432.0,wy*0.01+8992.0)+1.5)*60.0)*wet+wet*rough*8.f+h;
    const int zx=wx/256*256,zy=wy/256*256;
    const float fx=float(wx-zx)/256,fy=float(wy-zy)/256;
    auto belt=[&](int i,int j){return noise(m_cliffNoiseOffsets[0]+(zx+256*i)*.00024,m_cliffNoiseOffsets[1]+(zy+256*j)*.00024);};
    const float b=(belt(0,0)*(1-fx)+belt(1,0)*fx)*(1-fy)+(belt(0,1)*(1-fx)+belt(1,1)*fx)*fy;
    const float hard=(std::min)(1.f,(std::max)(0.f,(std::abs(b)-.37f)*5.f));
    const float calm=glade::at(m_generationSeed,wx,wy).mix;
    return h+(raw-h)*cube::relief::share(m_generationSeed,wx,wy,hard)*route*(1-.94f*calm);
}

// Patch 711: the same seed-only wild surface for the readers that know only a town's plan (WollayLands.h
// wildSurface: whether a capital's land has a valley for a river). The running world's inputs are looked up
// by its Crown plan's key, as organicBareGround does.
static std::atomic<unsigned> g_wildPlan{0};
static std::atomic<bool> g_wildOn{false};
static bool worldWild(int x,int y,float &height)
{
    if(!g_wildOn.load())return false;
    thread_local unsigned seenEpoch=0, seenKey=0;
    thread_local bool known=false;
    thread_local wollay::crownsurvey::SeedGround ground;
    const unsigned key=g_wildPlan.load();
    const unsigned epoch=wollay::crownsurvey::epoch().load();
    if(!known || seenEpoch!=epoch || seenKey!=key) {
        auto &book=wollay::crownsurvey::book();
        std::lock_guard<std::mutex> hold(book.lock);
        auto it=book.ground.find(key);
        if(it==book.ground.end())return false;
        ground=it->second;known=true;seenEpoch=epoch;seenKey=key;
    }
    height=wollay::crownsurvey::wild(ground,x,y);
    return true;
}

// The world's generation inputs, as the seed-only surveys read them (CrownSurvey.h, GrandSeats.h).
static wollay::crownsurvey::SeedGround seedGroundOf(const World &w)
{
    wollay::crownsurvey::SeedGround g;
    g.seed=w.m_generationSeed; g.spawnX=wollay::StarterX; g.spawnY=wollay::StarterY; g.compact=w.m_compactSettlements;
    for(int i=0;i<4;++i){g.river[i]=w.m_riverNoiseOffsets[i];g.cliff[i]=w.m_cliffNoiseOffsets[i];}
    for(int i=0;i<20;++i)g.height[i]=w.m_heightNoiseOffsets[i];
    for(int i=0;i<2;++i)g.vegetation[i]=w.m_vegetationNoiseOffsets[i];
    return g;
}
// Patch 731: a living revision-7 world keeps its grand capitals few and far (GrandSeats.h).
static bool grandRealms(World &w)
{
    return w.m_livingGeography && w.m_marketTerritories>=7 && w.shownWorld() && wollay::grandWide();
}
bool World::grandSeatNear(int x,int y,int &cx,int &cy)
{
    if(!grandRealms(*this))return false;
    const auto seat=wollay::grandseat::nearest(seedGroundOf(*this),x,y);
    if(!seat.any)return false;
    cx=seat.cx;cy=seat.cy;
    return true;
}

// Harness only: why the land that should hold the realm's capital at (cx, cy) does or does not.
std::string World::grandSeatWhy(int cx,int cy)
{
    const int siteX=cx-128,siteY=cy-128;
    const wollay::Land land=wollay::landAt(m_generationSeed,siteX,siteY,m_compactSettlements,m_livingGeography);
    const auto g=seedGroundOf(*this);
    std::string s="land"+std::to_string(land.x)+"_"+std::to_string(land.y);
    s+=land.centerX==siteX && land.centerY==siteY?"-own":"-other";
    s+="-h"+std::to_string(int(terrainHeight(cx,cy,nullptr)))+"-wild"+std::to_string(int(wollay::crownsurvey::wild(g,cx,cy)));
    s+=wollay::spacedRegionalSeat(m_generationSeed,land)?"-seat":"-noseat";
    s+=wollay::grandseat::is(g,land.x,land.y)?"-is":"-isnot";
    s+=dryTownGround(*this,cx,cy,704.f)?"-dry":"-wet";
    s+="-rev"+std::to_string(m_marketTerritories)+(m_compactSettlements?"-compact":"-wide")+(shownWorld()?"-shown":"-hidden");
    return s;
}

void World::publishCrownGround()
{
    if (wick::standalone()) return;
    if(!m_livingGeography || m_marketTerritories<7 || !shownWorld())return;
    // Seed-only inputs: every zone and every peer surveys the same Crown ground.
    const wollay::crownsurvey::SeedGround g=seedGroundOf(*this);
    const unsigned plan=wollay::crownPlan(m_generationSeed,true).key;
    wollay::crownsurvey::publish(plan,g);
    if(g_wildPlan.exchange(plan)!=plan) wollay::wildEpoch().fetch_add(1);
    g_wildOn.store(true);
    wollay::wildSurface().store(&worldWild);
}

// Revision 7 towns follow the bare hillside (OrganicStreets.inl). The survey reads the
// seed-only wild surface the Crown roads use (crownsurvey::wild, published by
// publishCrownGround), never loaded regions or records, so every zone of a town and every
// peer builds the same town ground in any load order.
static bool organicBareGround(void *world,int x,int y,float &height)
{
    auto &w=*static_cast<World *>(world);
    thread_local unsigned seenEpoch=0, seenKey=0;
    thread_local bool known=false;
    thread_local wollay::crownsurvey::SeedGround ground;
    const unsigned key=wollay::crownPlan(w.m_generationSeed,true).key;
    const unsigned epoch=wollay::crownsurvey::epoch().load();
    if(!known || seenEpoch!=epoch || seenKey!=key) {
        auto &book=wollay::crownsurvey::book();
        std::lock_guard<std::mutex> hold(book.lock);
        auto it=book.ground.find(key);
        if(it==book.ground.end())return false;
        ground=it->second;known=true;seenEpoch=epoch;seenKey=key;
    }
    height=wollay::crownsurvey::wild(ground,x,y);
    return true;
}

// Revision 7 town gates face the roads that actually leave the town (OrganicStreets.inl,
// organic::links). The links are the road planner's own set: roads::linked over the town
// records within four record squares of the town, which all lie in the 3x3 regions this
// zone's generation has just generated, so the answer never depends on what else is loaded.
// A Crown lane meeting an axis adds a fixed exit (2.2.8: the ward bell has no trail). The
// town's main streets are routed over the seed-only wild ground (organicBareGround).
static bool organicTownLinks(void *world,const wollay::TownPlan &plan,wollay::organic::Links &out)
{
    auto &w=*static_cast<World *>(world);
    if(!w.m_livingGeography || w.m_marketTerritories<7 || !w.shownWorld())return false;
    const int rx=plan.cx/BlocksPerSceneryRecord,ry=plan.cy/BlocksPerSceneryRecord;
    for(int i=rx-4;i<=rx+4;++i)for(int j=ry-4;j<=ry+4;++j)
        if(i>=0 && j>=0 && i<0x2000 && j<0x2000 && !w.getRecord(i,j))return false;
    const auto places=roads::towns(rx,ry,[&](int i,int j){return w.getRecord(i,j);});
    const roads::Town *self=nullptr;
    for(const auto &t:places) if(t.plan.cx==plan.cx && t.plan.cy==plan.cy) self=&t;
    if(!self)return false;
    for(const auto &other:places) {
        if(&other==self || !roads::linked(*self,other,places))continue;
        out.towns.push_back({other.plan.cx,other.plan.cy});
    }
    if(w.m_hasMarketWard) {
        const auto crown=wollay::crownPlan(w.m_generationSeed,true);
        for(int side=0;side<4;++side) {
            const auto p=wollay::gatePoint(side,plan.extent+wollay::TownRoadApron+6,0);
            const auto ground=wollay::crownColumn(crown,wollay::wardX(plan,p),wollay::wardY(plan,p)).ground;
            if(ground!=wollay::RoadSurface::Wild && ground!=wollay::RoadSurface::Shoulder)out.fixedSides.push_back(side);
        }
        // 2.2.8: no fixed east exit for the ward bell; it hangs in the ward belfry now
        // (WollayWard.h wardBelfry), so a town has gates only where real roads leave.
    }
    constexpr int cell=wollay::organic::Links::Cell;
    out.lo=-(plan.extent+24);out.n=(2*(plan.extent+24))/cell+2;
    out.ground.assign(size_t(out.n)*size_t(out.n),0.f);
    for(int i=0;i<out.n;++i)for(int j=0;j<out.n;++j) {
        const int u=out.lo+i*cell,v=out.lo+j*cell;
        if(!organicBareGround(world,plan.cx+(plan.turn?v:u),plan.cy+(plan.turn?u:v),out.ground[size_t(i)*size_t(out.n)+size_t(j)]))
            return false;
    }
    // 2.2.9 (the player: "A building spawned on the river the bridge is going over"): where river or
    // brook water and its banks run through the town (the river pass's own field, sampled
    // without a zone as RiverChannel.h does), so the lot planner leaves the channel open.
    if(river::continuous(w)) {
        constexpr int wc=wollay::organic::Links::WaterCell;
        out.wlo=-(plan.extent+8);out.wn=(2*(plan.extent+8))/wc+2;
        out.water.assign(size_t(out.wn)*size_t(out.wn),0);
        for(int i=0;i<out.wn;++i)for(int j=0;j<out.wn;++j) {
            const int u=out.wlo+i*wc,v=out.wlo+j*wc;
            const int wx=plan.cx+(plan.turn?v:u),wy=plan.cy+(plan.turn?u:v);
            if(wx>=0 && wy>=0 && w.riverDistance(wx,wy,nullptr)<wollay::organic::Links::WaterField)
                out.water[size_t(i)*size_t(out.wn)+size_t(j)]=1;
        }
    }
    return true;
}

// A zone holds 256 native spawn ids (generationKey). A zone over a town's dungeon, or with a crowded
// quarter, is past them when the late generators add theirs (the reef, the old peoples' ruins, a landmark),
// and such a spawn shared the id of a spawn of the next zone: past the native ids it takes an id of a
// range of its own.
static long long lateSpawnKey(int x, int y, int index)
{
    if (index < GeneratedCreatureIndexRadix) return generationKey(x, y, index);
    return 0x4c54000000000000LL + ((long long)y * GeneratedCreatureZoneRadix + x) * GeneratedCreatureIndexRadix +
           (index - GeneratedCreatureIndexRadix) % GeneratedCreatureIndexRadix;
}

void World::generateZone(int x, int y)
{
    if (x < 0 || y < 0 || x >= ZonesPerWorld || y >= ZonesPerWorld)
        return;
    ::cube::nova_perf::zoneBegin();
    wollay::organic::GroundScope organicGround(this,&organicBareGround);
    wollay::organic::LinkScope organicLinks(this,&organicTownLinks);
    // Crown roads in revision 7 worlds survey a seed-only ground (CrownSurvey.h).
    publishCrownGround();
    int regionX = x / ZonesPerRegion;
    int regionY = y / ZonesPerRegion;
    for (int i = -1; i <= 1; i++)
        for (int j = -1; j <= 1; j++)
            generateRegion(regionX + i, regionY + j);
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenRegions);
    Region *region = m_regions[regionX][regionY];
    if (this->zone(x, y))
        return;
    Zone *zone = new Zone;
    srand(m_generationSeed + (y << ZoneSeedRowShift) + x);
    zone->m_position[0] = x;
    zone->m_position[1] = y;
    int baseY = y * 256;
    int baseX = x * 256;
    const int district=m_vigil?vigil::district(x,y):-1;
    const int valleySite=m_wick?wick::district(x,y):-1;
    if (wick::standalone() || district>=0 || valleySite>=0) {
        zone->cell = region->m_cells[(x%64)*64+y%64];
        if(wick::standalone() || valleySite>=0)wick::landscape(*this,*zone);
        else vigil::landscape(*this,*zone);
        ::cube::nova_perf::zoneMark(::cube::nova_perf::GenFurnish);
        if(valleySite>=0) {
            zone->cell.level=wick::siteLevel(valleySite);
            wick::populate(*this,*zone);
            wick::fixtures(*this,*zone);
            zone->m_baseSpawnCount=int(zone->m_spawns.size());
        } else if(district>=0) {
            zone->cell.level=vigil::siteLevel(district);
            vigil::populate(*this,*zone);
            vigil::fixtures(*this,*zone);
            zone->m_baseSpawnCount = int(zone->m_spawns.size());
        }
        ::cube::nova_perf::zoneMark(::cube::nova_perf::GenSpawns);
        // Restore only after all object slots and spawn ids have their deterministic order.
        if (!m_client && !m_name.empty()) {
            std::stringstream key;
            key << (wick::standalone() || valleySite>=0?"nova/wick/terrain1/":"nova/ranges/terrain1/") << x << "_" << y;
            BytesIO changes;
            bool present=false;
            if(m_database.readOptional(key.str(),changes,present)) {
                // Only a validated original valley ledger can import the old
                // shared key. Never overlay an ordinary world's native edits.
                if(!present && wick::standalone() && m_wick && m_wick->legacy && m_wick->writable)
                    present=m_database.read("zone"+std::to_string(x)+"_"+std::to_string(y),changes);
                if(present)Serializer(&changes).loadZone(this,zone);
            }
            // Legacy object slots could include a removed tablet. Always
            // derive doors from the ledger before a guest receives the zone.
            if(valleySite>=0)for(auto &o:zone->m_objects) {
                if(!wick::fixture(o.unused38))continue;
                const int road=wick::slot(o.unused38)-wick::Gate;
                if(unsigned(road)<wick::Roads)o.active=!(m_wick->record.gates&wick::bit(road));
            }
        }
        // Sets the immutable object prefix required by host and guest zone receipts,
        // even on empty sea columns. Reserve camp slots before building cell pointers.
        wollay::prepareCamp(*this,*zone);
        ::cube::nova_perf::zoneMark(::cube::nova_perf::GenRestore);
        computeLight(baseX,baseY,baseX+256,baseY+256,0,zone);
        ::cube::nova_perf::zoneMark(::cube::nova_perf::GenLight);
        for(auto &p:zone->m_plants)
            p.daylight=float(cubeLight(int(p.position[0]),int(p.position[1]),int(p.position[2]),zone,0));
        for(int i=0; i<int(zone->m_objects.size()); ++i) {
            auto &o=zone->m_objects[i];
            auto *cell=getCellObjects(int(o.position[0]/8),int(o.position[1]/8),zone);
            if(cell) cell->push_back(Zone::CellRecord(&o,plasma::Vector<3,int>(x,y,i)));
        }
#ifndef CUBE_SERVER
        auto skyline=std::make_shared<country_view::Surface>();
        for(int i=0;i<64;++i) country_view::refreshChunk(*skyline,zone->m_fields,i);
        zone->m_countrySurface=std::move(skyline);
#endif
        ::cube::nova_perf::zoneMark(::cube::nova_perf::GenFinish);
        region->m_zones[x%64][y%64]=zone;
        return;
    }
    // The zone's centre column; the two lookups' results are not used.
    plasma::Vector<2, int> center(baseX + (BlocksPerZone / 2), baseY + (BlocksPerZone / 2));
    nearestRegionRecord(center[0], center[1]);
    jitter(center[0], center[1]);
    int minimumZ = 0;
    int maximumZ = 0;
    int grassColumnCount = 0;
    int vegetationCount = 0;
    Region::Record &record = region->m_records[(x / 8 % 8) * 8 + y / 8 % 8];
    std::list<plasma::Vector<3, int>> plants;
    const bool townRecord=record.kind==Region::Record::SceneryCity;
    const auto folded=m_marketTerritories>=4 && record.kind==Region::Record::SceneryCanyon ?
        wollay::gorge::plan(m_generationSeed,int(record.center[0]),int(record.center[1])):wollay::gorge::Shape{};
    const auto roadTown=wollay::townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius,m_livingGeography);
    const int apronLimit=roadTown.extent+wollay::TownRoadCollar;
    const bool nearbyTown=m_livingGeography && townRecord && roadTown.compact &&
        std::abs(baseX+128-roadTown.cx)<=roadTown.extent+248 && std::abs(baseY+128-roadTown.cy)<=roadTown.extent+248;
    const auto pilgrimPlan=wollay::crownPlan(m_generationSeed,m_livingGeography);
    const bool nearPilgrim=m_hasMarketWard && shownWorld() &&
        wollay::pilgrimEdge(pilgrimPlan,wollay::crownLocal(pilgrimPlan,baseX+128,baseY+128))<wollay::PilgrimCatchment+128;
    const auto freightYard=freight::site(*this,record);
    std::vector<roads::Cell> cartRoad;
    roads::RoadCutGround roadCut;
    std::vector<legends::RoadReach> roostRoads;
    const unsigned worldSalt=unsigned(m_generationSeed);
    const bool surveyRoost=(wollay::landHash(worldSalt^0x4d6771u,x,y)%12==0 && legends::dragonTerritory(worldSalt,x,y,false)) ||
        (wollay::landHash(worldSalt+191u,x,y)%103==3 && legends::dragonTerritory(worldSalt,x,y,true));
    const bool reliefCountry=m_livingGeography && m_marketTerritories>=6 && shownWorld();
    // Revision 7 cart roads carry signposts (RoadSignPlanting.inl), planted after the zone is built.
    const bool signedRoads=reliefCountry && m_marketTerritories>=roadsign::Revision;
    std::vector<roads::Route> signRoutes;
    // Revision 7: everything in the open country is seated on the finished ground (GroundSeat.inl).
    const bool seatedGround=m_livingGeography && m_marketTerritories>=ground_seat::Revision && shownWorld();
    std::vector<ground_seat::Tree> seatTrees;
    std::vector<loose_ground::Tree> grownTrees;
    ground_seat::Watch canopyCuts;
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenPlans);
    // The finished wild surface of a column: the column relief of the loop below without
    // towns, the Crown or roads. Relief worlds grade their cart roads on this ground.
    auto wildSurface=[&](int wx,int wy)->float { return wildSurfaceAt(wx,wy); };
    if(m_livingGeography && shownWorld()) {
        const auto crown=wollay::crownPlan(m_generationSeed,true);
        zone->m_ropeSpans.clear();
        cartRoad=roads::region(m_generationSeed,baseX,baseY,
            [&](int i,int j){return getRecord(i,j);},
            [&](int wx,int wy){
                const auto ground=wollay::crownColumn(crown,wx,wy).ground;
                // The route carries its own deck across a folded gorge. Survey
                // the banks before carving so the cartway never follows the
                // trough beneath the arch it is about to build.
                return wollay::gorge::builtRoad(ground)
                    ?float(wollay::crownTravelGrade(*this,crown,wx,wy)):
                     reliefCountry?wildSurface(wx,wy):terrainProfile(wx,wy,nullptr,nullptr,false);
            },[&](const roads::Route &road){
                country::retain(zone->m_countryRoads,road,m_generationSeed,baseX,baseY);
                if(signedRoads)signRoutes.push_back(road);
                // 2.2.17b: the rope bridges the client sways (RopeSway.inl).
                if(signedRoads)roads::ropeSpans(road,baseX,baseY,zone->m_ropeSpans);
                // Wagons use only some roads. Every surveyed road keeps a dragon away from its verges.
                if(!surveyRoost)return;
                for(size_t i=1;i<road.points.size();++i) {
                    const auto &a=road.points[i-1],&b=road.points[i];const double pad=road.width+legends::RoadClearance;
                    if((std::max)(a.x,b.x)+pad<baseX || (std::min)(a.x,b.x)-pad>baseX+255 ||
                       (std::max)(a.y,b.y)+pad<baseY || (std::min)(a.y,b.y)-pad>baseY+255)continue;
                    roostRoads.push_back({a.x,a.y,b.x,b.y,road.width});
                }
            },signedRoads?roads::Engineered:reliefCountry?roads::Contour:roads::Straight,this,
            // Engineered routes (revision 7) bridge river and brook channels, which the
            // wild surface does not show (the column loop digs where 1-50*river > 0).
            [&](int wx,int wy){ return riverDistance(wx,wy,nullptr)<.024f; });
        // Revision 7 (2.2.8): a city's waterfront road (RoadEngineer.inl quayRoad) joins the cart
        // roads here, so the same passes grade, verge, bridge and surface it and keep it off
        // buildings. It leaves by a real gate and ends on the quay deck. The neighbouring
        // squares are read too, since a surveyed road may leave its city's square.
        if(signedRoads) {
            const int sx=(baseX+128)/2048,sy=(baseY+128)/2048;
            for(int i=sx-1;i<=sx+1;++i) for(int j=sy-1;j<=sy+1;++j) {
                // Only squares of this zone's own region: a quay survey reads the ground round its
                // city, and that ground is complete exactly when this zone's ground is.
                if(i<0 || j<0 || i/8!=sx/8 || j/8!=sy/8) continue;
                Region::Record *seat=getRecord(i,j);
                if(!seat || seat->kind!=Region::Record::SceneryCity) continue;
                const auto yard=freight::site(*this,*seat);
                const auto &quay=yard.port;
                // 2.2.12: a sea port's road runs to its pier as a city's does to its quay.
                if(!yard.active || (!yard.city && !yard.seaPort) || (!quay.ux && !quay.uy)) continue;
                const auto plan=wollay::townPlan(seat->seed,int(seat->center[0]),int(seat->center[1]),seat->radius);
                const int deckX=quay.x-2*quay.ux,deckY=quay.y-2*quay.uy;
                // The survey corridor reaches at most 40 lattice steps (1,280 blocks) aside.
                const double ax=plan.cx,ay=plan.cy,qx=deckX-ax,qy=deckY-ay,cx=baseX+128-ax,cy=baseY+128-ay;
                const double t=std::clamp((cx*qx+cy*qy)/(std::max)(1.,qx*qx+qy*qy),0.,1.);
                if(std::hypot(cx-t*qx,cy-t*qy)>1500.) continue;
                const roads::Town from{plan,wollay::townPublicFloor(plan,int(seat->height)),i,j,seat->seed};
                const roads::RouteKey key{std::uintptr_t(this),m_generationSeed,plan.cx,plan.cy,deckX,deckY,from.grade,-100000-quay.water};
                roads::Route road;bool known=false;
                {
                    std::lock_guard<std::mutex> hold(roads::routeLock());
                    auto it=roads::routeBook().find(key);
                    if(it!=roads::routeBook().end()){road=it->second;known=true;}
                }
                if(!known) {
                    road=roads::quayRoad(from,deckX,deckY,quay.ux,quay.uy,quay.water+2,
                        [&](int a,int b){return getRecord(a,b);},
                        [&](int wx,int wy){
                            const auto ground=wollay::crownColumn(crown,wx,wy).ground;
                            return wollay::gorge::builtRoad(ground)?float(wollay::crownTravelGrade(*this,crown,wx,wy)):wildSurface(wx,wy);
                        },
                        [&](int wx,int wy){ return riverDistance(wx,wy,nullptr)<.024f; });
                    std::lock_guard<std::mutex> hold(roads::routeLock());
                    if(roads::routeBook().size()>=1024) roads::routeBook().clear();
                    roads::routeBook().emplace(key,road);
                }
                // Patch 728: out of the gate the quay road keeps to the cart roads it shares the gate with.
                roads::shareWays(m_generationSeed,road,[&](int a,int b){return getRecord(a,b);},
                    [&](int wx,int wy){
                        const auto ground=wollay::crownColumn(crown,wx,wy).ground;
                        return wollay::gorge::builtRoad(ground)?float(wollay::crownTravelGrade(*this,crown,wx,wy)):wildSurface(wx,wy);
                    },roads::Engineered,this,[&](int wx,int wy){ return riverDistance(wx,wy,nullptr)<.024f; },true);
                roads::lay(road,baseX,baseY,cartRoad,26);
                roads::ropeSpans(road,baseX,baseY,zone->m_ropeSpans);
            }
        }
        const bool nearRoyal=wollay::nearRoyalJunction(crown,baseX+128,baseY+128,128);
        if ((nearRoyal || nearPilgrim) && !cartRoad.empty()) {
            // Each projected anchor is shared by many columns across the road.
            // Cache within generation of this zone; independent zones derive
            // identical elevations from the same surrounding region records.
            std::map<std::pair<int,int>,int> royalHeights;
            const auto royalGrade=[&](int x,int y) {
                const auto key=std::make_pair(x,y);
                auto it=royalHeights.lower_bound(key);
                if(it==royalHeights.end() || it->first!=key)
                    it=royalHeights.emplace_hint(it,key,wollay::crownTravelGrade(*this,crown,x,y));
                return it->second;
            };
            for (int j=0;j<256;++j) for (int i=0;i<256;++i) {
                auto &lane=cartRoad[i+j*256];
                if(!lane.verge)continue;
                const int wx=baseX+i,wy=baseY+j;
                if(nearRoyal)lane.grade=short(wollay::cartJunctionGrade(crown,wx,wy,lane.grade,royalGrade));
                if(nearPilgrim) {
                    const int edge=wollay::pilgrimEdge(pilgrimPlan,wollay::crownLocal(pilgrimPlan,wx,wy));
                    lane.grade=short(std::lround(wollay::pilgrimApproach(pilgrimPlan,wx,wy,edge,float(lane.grade))));
                }
            }
        }
    }

    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenWildSurface);
    // The terrain parameters of each column.
    {
    NOVA_GEN_SPAN(DClimate);
    // blendedHumidity and blendedTemperature share their record search and weights: both are
    // evaluated here in one pass with the same expressions in the same order (identical values).
    auto climate=[&](int bx,int by,float &humidity,float &temperature) {
        humidity=temperature=0.5f;
        int minimumX = (bx - BlocksPerRegion) / BlocksPerRegion;
        int minimumY = (by - BlocksPerRegion) / BlocksPerRegion;
        int maximumX = (bx + BlocksPerRegion) / BlocksPerRegion;
        int maximumY = (by + BlocksPerRegion) / BlocksPerRegion;
        plasma::Vector<2, float> offset = landscapeOffset(bx, by);
        int offsetX = (int)(bx + offset[0]);
        int offsetY = (int)(by + offset[1]);
        RegionRecord *nearest = 0;
        int nearestDistance = 0;
        RegionRecord *seen[16];
        int seenDistance[16];
        int seenCount = 0;
        for (int i = minimumX; i <= maximumX; i++) {
            for (int j = minimumY; j <= maximumY; j++) {
                RegionRecord *entry = getRegionRecord(i, j);
                if (!entry)
                    return;
                int distance = (int)distanceSquared(entry->column, offsetX, offsetY);
                if (seenCount < 16) {
                    seen[seenCount] = entry;
                    seenDistance[seenCount++] = distance;
                }
                if (!nearest || distance < nearestDistance) {
                    nearest = entry;
                    nearestDistance = distance;
                }
            }
        }
        if (!nearest)
            return;
        float weights = 0.0f, wet = 0.0f, warm = 0.0f;
        for (int k = 0; k < seenCount; k++) {
            {
                RegionRecord *entry = seen[k];
                int distance = seenDistance[k];
                float excess = (distance - nearestDistance) * 5e-7f;
                if (excess > 1.0f)
                    excess = 1.0f;
                float weight = 1.0f - excess;
                weights += weight;
                wet += entry->humidity * weight;
                warm += entry->temperature * weight;
            }
        }
        if (!(weights > 0.0f))
            return;
        float blended = wet / weights;
        float result = blended;
        Region::Record *square = getRecord(bx / BlocksPerSceneryRecord, by / BlocksPerSceneryRecord);
        if (blended < 0.2f && square && square->kind == Region::Record::SceneryForest) {
            float inside = 1.0f - square->shapeDistance(Fixed(bx), Fixed(by));
            float weight = 0.0f >= inside ? 0.0f : inside * inside;
            result = weight * 0.3f + blended;
            if (result > 1.0f)
                result = 1.0f;
        }
        if (m_compactSettlements) {
            const auto land = wollay::landAt(m_generationSeed, bx, by, true, m_livingGeography);
            humidity = wollay::localClimate(land, result, false);
            temperature = wollay::localClimate(land, warm / weights, true);
            if (m_livingGeography && m_marketTerritories >= 7) {
                // The same meadow band as blendedHumidity / blendedTemperature (identical values).
                const float meadow = wollay::starterMeadow(bx, by);
                humidity = wollay::meadowClimate(humidity, meadow, false);
                temperature = wollay::meadowClimate(temperature, meadow, true);
            }
        } else {
            humidity = result;
            temperature = warm / weights;
        }
    };
    for (int bx = baseX; bx < baseX + 256; bx++) {
        for (int by = baseY; by < baseY + 256; by++) {
            Field &field = zone->m_fields[(by % 256) * 256 + bx % 256];
            climate(bx, by, field.humidity, field.temperature);
            field.firelands = blendedFirelands(bx, by);
        }
    }
    }
    // From here every column holds its climate: river, road and vegetation fields are cached.
    ColumnCacheScope columnFields;
    if (shownWorld()) columnFields.begin(this, baseX, baseY);
    // Terrain heights of the 257 x 257 column corners.
    float *heights = new float[257 * 257];
    const bool surveyed=m_livingGeography && shownWorld();
    std::vector<float> corridor;
    if (surveyed) corridor.resize(257*257);
    // 2.2.222c (the player: "World gen is still slow"): the 66,049 corner samples are independent pure
    // functions of the column (terrainProfile reads loaded records, the zone's climate fields and
    // locked or thread-local caches), so they are shared out over helper threads, each column of
    // corners to one thread. Each helper takes the zone thread's town ground and road-link sources
    // and writes the zone's column cache, so every value and cache entry is the one the single
    // thread made.
    {
        const auto ground=wollay::organic::groundSource();
        const auto links=wollay::organic::linkSource();
        ColumnCache *zoneCache=&ownColumnCache;
        const unsigned cores=std::thread::hardware_concurrency();
        const int lanes=cores>=4?(std::min)(6,int(cores)-2):1;
        auto lane=[&](int first) {
            const auto savedGround=wollay::organic::groundSource();
            const auto savedLinks=wollay::organic::linkSource();
            ColumnCache *savedCache=lentColumnCache;
            wollay::organic::groundSource()=ground;
            wollay::organic::linkSource()=links;
            if(zoneCache!=&ownColumnCache)lentColumnCache=zoneCache;
            for (int bx = baseX + first; bx <= baseX + 256; bx += lanes)
                for (int by = baseY; by <= baseY + 256; by++) {
                    int cell=(by-baseY)*257+bx-baseX;
                    heights[cell]=terrainProfile(bx,by,zone,surveyed?&corridor[cell]:nullptr,false);
                }
            wollay::organic::groundSource()=savedGround;
            wollay::organic::linkSource()=savedLinks;
            lentColumnCache=savedCache;
        };
        std::vector<std::thread> helpers;
        for (int k = 1; k < lanes; ++k) helpers.emplace_back(lane, k);
        lane(0);
        for (auto &h : helpers) h.join();
    }
    // Long geological belts share the same corner samples on both sides of a zone seam.
    // Between the belts, woodland rises in low hummocks and river banks keep their slope.
    float strata[2][2]={};
    if (surveyed) for (int i=0;i<2;++i) for (int j=0;j<2;++j)
        strata[i][j]=noise(m_cliffNoiseOffsets[0]+(baseX+256*i)*.00024,
                            m_cliffNoiseOffsets[1]+(baseY+256*j)*.00024);

    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenCorners);
    bool unused1330 = true; // never read
    for (int bx = baseX; bx < baseX + 256; bx++) {
        for (int by = baseY; by < baseY + 256; by++) {
            Field *field = &zone->m_fields[(by % 256) * 256 + bx % 256];
            float height = heights[(by - baseY) * 257 + bx - baseX];
            bool steep = fabs(height - heights[(by - baseY) * 257 + bx - baseX + 1]) > 0.3f ||
                         fabs(height - heights[(by - baseY) * 257 + bx - baseX + 257]) > 0.3f;
            float moisture = vegetationDensity(bx, by, zone);
            if (moisture > 0.25f)
                // Column ridge noise frequencies and channel offsets.
                vegetationCount++;
            float ridge1 = (float)(1.0 - fabs(noise(bx * 0.04 + 432.0, by * 0.04 + 432.0) +
                                              noise(bx * 0.08 + 432.0, by * 0.08 + 432.0) * 0.05));
            float ridges = 0.0f;
            ridges += (1.0f - ridge1 * ridge1 * ridge1) * (1.0f - ridge1 * ridge1 * ridge1);
            float ridge2 = (float)(1.0 - fabs(noise(bx * 0.08 + 4234.0, by * 0.08 + 234.0) * 0.05 +
                                              noise(bx * 0.05 + 423432.0, by * 0.05 + 54352.0)));
            float roughness = (1.0f - ridge2 * ridge2 * ridge2) * (1.0f - ridge2 * ridge2 * ridge2) + ridges;
            float grass = moisture;
            if (record.kind == Region::Record::SceneryCanyon || record.kind == Region::Record::SceneryPeak) {
                float distance = 1.0f - record.shapeDistance(Fixed(bx), Fixed(by));
                if (distance <= 0.0f)
                    distance = 0.0f;
                else
                    distance *= distance;
                distance *= 2.0f;
                if (distance > 1.0f)
                    distance = 1.0f;
                // Canyon/peak grass blend noise parameters.
                float edge = 1.0f - (1.0f - distance * distance) * (1.0f - distance * distance);
                float blend = noise(bx * 0.01 + 985.0, by * 0.01 + 98584.0) * 1.3f + 1.0f;
                if (blend < 0.0f)
                    blend = 0.0f;
                else if (blend > 1.0f)
                    blend = 1.0f;
                grass = smoothStep(blend) * edge * 0.4f + moisture;
            }
            // Relief flattening scale and column elevation noise profile.
            float relief = grass * roughness;
            float flat = relief * 1.25f;
            if (flat < 0.0f)
                flat = 0.0f;
            else if (flat > 1.0f)
                flat = 1.0f;
            float sand = smoothStep(flat);
            float level = (float)((noise(bx * 0.01 + 34432.0, by * 0.01 + 8992.0) + 1.5) * 60.0) * moisture +
                          relief * 8.0f + height;
            float outcrop=1.f;
            // Revision 7 caves (the cliff pass below): Alpha's own hump over the terrain, and the
            // relief's weight, so the share that roads, rivers, towns and Crown works leave is known.
            const float alphaRise=level-height;
            float outcropBase=1.f;
            if (surveyed) {
                float fx=float(bx-baseX)/256, fy=float(by-baseY)/256;
                float belt=(strata[0][0]*(1-fx)+strata[1][0]*fx)*(1-fy)+
                           (strata[0][1]*(1-fx)+strata[1][1]*fx)*fy;
                float hard=(std::min)(1.f,(std::max)(0.f,(std::abs(belt)-.37f)*5.f));
                float route=corridor[(by-baseY)*257+bx-baseX];
                outcropBase=reliefCountry?cube::relief::outcrop(m_generationSeed,bx,by,hard):hard;
                outcrop=outcropBase*route;
                level=height+(level-height)*(reliefCountry?cube::relief::share(m_generationSeed,bx,by,hard):.16f+.84f*hard)*route;
                const float calm=glade::at(m_generationSeed,bx,by).mix;
                level+=(height-level)*(.94f*calm);
                outcrop*=1.f-calm;sand*=1.f-calm;
                if(nearbyTown) {
                    // Commit the town grade after relief and terrain callbacks.
                    // The field under the square, gate and verges must meet the
                    // exact surface used by doors, streets and the stair tower.
                    const float blend=wollay::settlementBlend(roadTown,bx,by);
                    const int u=roadTown.turn?by-roadTown.cy:bx-roadTown.cx,v=roadTown.turn?bx-roadTown.cx:by-roadTown.cy;
                    // Revision 7: the column's top block lies at the grade itself (a column
                    // tops out one above its level), flush with streets, paths and floors.
                    const float grade=float(wollay::townPublicFloor(roadTown,int(record.height))+wollay::terraceAt(roadTown,u,v))-
                                      (wollay::organic::active(roadTown)?1.f:0.f);
                    // Patch 700 (the player: "There's a random cliff edge here that looks really ugly", "A
                    // river went through", "The road is also cutting through the land"): a revision 7
                    // town's grade is already in `height` (terrainProfile lays it with this same
                    // blend), so blending toward the grade a second time left the ground round a
                    // town standing up to a quarter of the town's rise above the surface every
                    // other pass reads. The river beside a village then cut a sheer-walled canyon
                    // down to its own level and the country road ran in a trench. The ground now
                    // lies on that one surface; only the wild relief fades out toward the town.
                    // The town's own ground (blend 0) and its rim keep the exact grade, whatever a
                    // Crown lane's verge did to the profile there.
                    if(wollay::organic::active(roadTown)) {
                        level=height+(level-height)*blend;
                        level+=(grade-level)*(std::max)(0.f,1.f-8.f*blend);
                    } else level=grade+(level-grade)*blend;
                    outcrop*=blend;
                }
                if(!cartRoad.empty()) {
                    const auto &lane=cartRoad[bx-baseX+(by-baseY)*256];
                    // A bridge span (revision 7) leaves the valley or water beneath it as it
                    // is; only ground standing above the deck is cut back.
                    if(lane.verge && height>1.f && (!lane.bridge || level>float(lane.grade))) {
                        // Relief worlds widen the verge with the height to be met, so a
                        // cutting or embankment slopes back into the hillside.
                        const float span=reliefCountry?std::clamp(6.f+std::abs(level-float(lane.grade))*1.25f,8.f,26.f):10.f;
                        float t=std::clamp(lane.distance/span,0.f,1.f);
                        t=t*t*(3.f-2.f*t);level=lane.grade+(level-lane.grade)*t;outcrop*=t;
                    }
                }
            }
            if (nearPilgrim) {
                const int edge=wollay::pilgrimEdge(pilgrimPlan,wollay::crownLocal(pilgrimPlan,bx,by));
                level=wollay::pilgrimApproach(pilgrimPlan,bx,by,edge,level);
                outcrop*=std::clamp((edge-12.f)/72.f,0.f,1.f);
            }
            wollay::gorge::Column fissure;
            const int oldSurface=int(level);
            if(folded && std::abs(bx-folded.cx)<=folded.reach && std::abs(by-folded.cy)<=folded.reach &&
               !wollay::crownCivicGround(bx,by)) {
                const bool royal=wollay::gorge::builtRoad(wollay::crownColumn(pilgrimPlan,bx,by).ground);
                const bool cart=!cartRoad.empty() && cartRoad[bx-baseX+(by-baseY)*256].verge;
                const float road=royal || cart?0.f:roadDistance(bx,by,zone);
                fissure=wollay::gorge::section(folded,bx,by,level,road,riverDistance(bx,by,zone)*4.f,royal||cart);
                if(fissure.drop) {level-=float(fissure.drop);outcrop=0;}
            }
            int z = (int)level;
            Block block = terrainBlock(bx, by, z, field->humidity, field->temperature, zone);
            if (sand > 0.5f)
                block.type = BlockBuilding;
            const plasma::Vector<3, float> surfaceRock = rockColor(bx, by, z, zone);
            block.color = plasma::Vector<3, unsigned char>(surfaceRock * sand +
                                                           plasma::Vector<3, float>(block.color) * (1.0f - sand));
            field->m_baseZ = z;
            if ((float)minimumZ > level)
                minimumZ = z;
            if (level > (float)maximumZ)
                maximumZ = z;
            grass *= 8.0f;
            if (grass > 1.0f)
                grass = 1.0f;
            if (steep) {
                field->setBlock(0, block);
            } else {
                plasma::Vector<3, float> color = groundColor(bx, by, z, zone) * (1.0f - grass);
                field->setBlock(
                    0, Block(plasma::Vector<3, unsigned char>(
                                 (plasma::Vector<3, float>(block.color) + surfaceRock) * (grass * 0.5f) +
                                 color),
                             BlockBuilding));
            }
            field->setBlock(1, block);
            if(fissure.drop) {
                const Block surface=block;
                auto stone=[&](int h) {
                    const int band=wollay::gorge::exposedCourse(bx,by,h,folded.salt);
                    const int grain=int(wollay::landHash(folded.salt,bx/2,by/2)%11)-5;
                    const int pale=band==3?19:band==4?10:band==9?-12:0;
                    return Block(plasma::Vector<3,unsigned char>(static_cast<unsigned char>(119+pale+grain),static_cast<unsigned char>(106+pale+grain),
                                  static_cast<unsigned char>(89+pale+grain)),BlockRock);
                };
                // Exposed sides retain bedding even where the neighbor falls several cells in a single step.
                field->resize(field->m_size+8,8);
                for(int h=field->m_baseZ;h<=z+1;++h)field->setBlock(h-field->m_baseZ,stone(h));
                if(fissure.deck) {
                    const int top=oldSurface-fissure.lip+1;
                    for(int h=(std::max)(z+2,top-fissure.arch);h<top;++h)field->setBlock(h-field->m_baseZ,stone(h));
                    field->setBlock(top-field->m_baseZ,surface);
                    maximumZ=(std::max)(maximumZ,top);
                }
            }
            if ((block.type & BlockTypeMask) == BlockGrass)
                grassColumnCount++;
            // Cliff base noise, ridges, slope transition, rise and shelf tuning.
            field->m_groundZ = field->m_baseZ - InitialGroundDepth;
            // Rock rises above the terrain where the cliff noise allows it.
            float cliffBase = (noise(bx * 0.01 + 435.0, by * 0.01 + 847.0) + 1.0f) * 20.0f + height;
            // 2.2.9 (revision 7): Alpha's overworld caves. The ledges, overhangs and caves are shaped
            // over Alpha's own ground (cliffLevel) and laid into the calmer real ground by the same
            // ratio (relief::caveDepth), away from roads, rivers, towns and Crown works (caveGuard).
            // Older revisions keep the pass exactly as it was (cliffLevel is their level).
            const bool alphaCaves=surveyed && m_marketTerritories>=7;
            const float caveGuard=alphaCaves && outcropBase>0.f ? outcrop/outcropBase : 0.f;
            const float cliffLevel=alphaCaves ? height+alphaRise : level;
            if (alphaCaves ? (cliffLevel > cliffBase && caveGuard>.15f) : (level > cliffBase && outcrop>.15f)) {
                NOVA_GEN_SPAN(DCliff);
                float ridge =
                    1.0f - (float)fabs(noise(bx * 0.005 + m_cliffNoiseOffsets[0], by * 0.005 + m_cliffNoiseOffsets[1]) +
                                       noise(m_cliffNoiseOffsets[0] + bx * 0.01, m_cliffNoiseOffsets[1] + by * 0.01)) *
                               4.0f;
                if (ridge >= 0.0f) {
                    ridge *= ridge*(alphaCaves ? cube::relief::caveWeight(bx,by,caveGuard,outcropBase,true) : outcrop);
                    float rise = 1.0f - (1.0f - ridge) * (1.0f - ridge);
                    float rest = 1.0f - ridge;
                    float overhang = 1.0f - rest * rest * rest * rest;
                    float steepness =
                        (noise(bx * 0.03 + 7635.0, by * 0.03 + 123847.0) * 10.0f + (cliffLevel - cliffBase - 20.0f)) / 10.0f;
                    if (steepness < 0.0f)
                        steepness = 0.0f;
                    else if (steepness > 1.0f)
                        steepness = 1.0f;
                    float cover = 1.0f - (1.0f - steepness * steepness) * (1.0f - steepness * steepness);
                    float fall = 1.0f - steepness;
                    float fall7 = fall * fall * fall * fall * fall * fall * fall;
                    float top =
                        ((moisture * 20.0f + 4.0f) * rise + cliffBase) * (1.0f - fall7) + (cliffLevel + 2.0f) * fall7;
                    float shelf = roughness * moisture * 6.0f + cliffBase;
                    float bottom = (1.0f - overhang) * cliffLevel + overhang * shelf + 2.0f;
                    if (alphaCaves) {
                        // 2.2.17: a cave keeps most of Alpha's headroom under a sound roof
                        // (LandRelief.h caveSpan), and the weight above no longer counts the
                        // river field twice (notes2216/world-content.md).
                        shelf = cube::relief::caveDepth(shelf, height, alphaRise, level - height);
                        cube::relief::caveSpan(top, bottom, height, alphaRise, level - height);
                        // A roofed seam too low to walk (a cave's thin rim pressed flat) stays rock.
                        if (level > top && level - top < 3.f) top = level + 2.f;
                        if (level > top && top - bottom < 3.0f) bottom = top;
                    }
                    if (level - 2.0f > shelf) {
                        int z = (int)level;
                        for (int i = 0; i < 2; i++, z++) {
                            Block below = getBlock(bx, by, z, zone);
                            plasma::Vector<3, float> color = rockColor(bx, by, (int)(i + level), zone);
                            below.color = plasma::Vector<3, unsigned char>(
                                plasma::Vector<3, float>(below.color) * cover + color * (1.0f - cover));
                            setBlock(bx, by, z, below, zone);
                        }
                    }
                    if (bottom < top) {
                        Block air(plasma::Vector<3, unsigned char>(0, 0, 0),
                                  level > top ? (1 << BlockFlagInterior) : 0);
                        int first = (int)bottom;
                        for (int z = first; (float)z < top; z++)
                            setBlock(bx, by, z,
                                     z > 0 ? air : Block(plasma::Vector<3, unsigned char>(0, 0, 0), BlockWater), zone);
                        int z = (int)(bottom - 1.0f);
                        Block rock = terrainBlock(bx, by, z, field->humidity, field->temperature, zone);
                        if (sand > 0.5f || cover > 0.5f)
                            rock.type = BlockBuilding;
                        plasma::Vector<3, float> color = plasma::Vector<3, float>(rock.color) * (1.0f - cover);
                        plasma::Vector<3, float> placementMargins = rockColor(bx, by, z, zone);
                        rock.color = plasma::Vector<3, unsigned char>(
                            (groundColor(bx, by, z, zone) + placementMargins) * (cover * 0.4f) + color);
                        color = plasma::Vector<3, float>(rock.color) * (1.0f - sand);
                        rock.color = plasma::Vector<3, unsigned char>(rockColor(bx, by, z, zone) * sand + color);
                        setBlock(bx, by, z, rock, zone);
                        // Now and then something lives on a high ledge.
                        if (top - bottom > 2.0f && (bx + by * LedgeSpawnRowMultiplier) % LedgeSpawnGridModulus == 0) {
                            if (rand() % LedgeSpawnChanceDenominator == 0) {
                                switch (rand() % LedgeSpawnKindChoiceCount) {
                                case 0:
                                    if (top <= level && rand() % LedgeMushroomChanceDenominator == 0) {
                                        Zone::ZoneItem item;
                                        item.item.category = ItemCategoryMaterial;
                                        item.item.id = MaterialItemShimmerMushroom;
                                        item.item.material = 9;
                                        item.item.level = 1;
                                        item.position = plasma::Vector<3, Fixed>(Fixed(bx) - Fixed(-0.5),
                                                                                 Fixed(by) - Fixed(-0.5), Fixed(first));
                                        item.rotation = (float)(rand() * 6.283185307179586 / double(RAND_MAX));
                                        item.scale = 0.1f;
                                        zone->m_items.push_back(item);
                                    }
                                    break;
                                case 1:
                                    if (top <= level) {
                                        Spawn *spawn = new Spawn;
                                        spawn->position = plasma::Vector<3, Fixed>(
                                            Fixed(bx) - Fixed(-0.5), Fixed(by) - Fixed(-0.5), Fixed(first));
                                        spawn->level = 1;
                                        spawn->hostilityType = HostilityAttackableObject;
                                        spawn->multipliers.hp = 25.0f;
                                        switch (rand() % OreChoiceBucketCount) {
                                        case 0:
                                            spawn->race = RaceGoldDeposit;
                                            break;
                                        case 1:
                                            spawn->race = RaceSilverDeposit;
                                            break;
                                        case 3:
                                            switch (rand() % GemChoiceBucketCount) {
                                            case 0:
                                                spawn->race = RaceDiamondDeposit;
                                                break;
                                            case 1:
                                            case 2:
                                            case 3:
                                                spawn->race = RaceRubyDeposit;
                                                break;
                                            case 4:
                                            case 5:
                                            case 6:
                                            case 7:
                                            case 8:
                                                spawn->race = RaceSapphireDeposit;
                                                break;
                                            default:
                                                spawn->race = RaceEmeraldDeposit;
                                                break;
                                            }
                                            break;
                                        default:
                                            spawn->race = RaceIronDeposit;
                                            break;
                                        }
                                        zone->m_spawns.push_back(spawn);
                                    }
                                    break;
                                case 2:
                                    if (top <= level) {
                                        Spawn *spawn = new Spawn;
                                        spawn->position = plasma::Vector<3, Fixed>(
                                            Fixed(bx) - Fixed(-0.5), Fixed(by) - Fixed(-0.5), Fixed(first));
                                        spawn->level = levelAt(Fixed(bx), Fixed(by));
                                        spawn->hostilityType = HostilityEnemy;
                                        spawn->race = RaceBat;
                                        zone->m_spawns.push_back(spawn);
                                    }
                                    break;
                                case 3:
                                    plants.push_back(plasma::Vector<3, int>(bx, by, (int)(bottom + 2.0f)));
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if(signedRoads && !cartRoad.empty()) {
                const auto &lane=cartRoad[(bx-baseX)+(by-baseY)*256];
                if(lane.distance<=6.f)roadCut.remember(bx,by,lane.grade,*field);
            }
            // Region structures that cover this column.
            if (record.kind == Region::Record::SceneryLake) {
                if (record.shapeDistance(Fixed(bx), Fixed(by)) < 0.25f) {
                    for (int z = (int)(record.height - 25.0f); z >= field->m_baseZ; z--) {
                        if (getBlock(bx, by, z, zone).isSolid()) {
                            setBlock(bx, by, z,
                                     Block(plasma::Vector<3, unsigned char>(rockColor(bx, by, z, zone)), BlockWet),
                                     zone);
                        } else {
                            setBlock(bx, by, z, waterCube, zone);
                        }
                    }
                }
            }
        }
    }
    delete[] heights;
    // Patch 770: rock the overworld cave carving left hanging free of every neighbour goes before anything
    // is built on it (LooseGround.inl).
    if (seatedGround ) loose_ground::settle(*this,*zone);
    // Patch 725 (CliffSteps.inl): the terrain's own tops, before anything is built on them.
    std::vector<short> cliffGround;
    if (seatedGround) cliff_steps::survey(*zone, cliffGround);

    int cellIndex = (x % ZonesPerRegion) * ZonesPerRegion + y % ZonesPerRegion;
    zone->cell = region->m_cells[cellIndex];
    std::list<plasma::Vector<3, Fixed>> structures;
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenColumns);
    // A summed-area table lets every obstacle reserve its complete footprint.
    // Road distances are reused by the paving pass. No per-tree scan of the world.
    std::vector<int> clearance;
    std::vector<float> paved;
    std::vector<int> approachFloors;
    const bool compactTerrain=m_compactSettlements && shownWorld();
    wollay::TownApproaches approaches;
    const bool atTown = m_livingGeography && townRecord && roadTown.compact &&
        std::abs(baseX+128-roadTown.cx)<=apronLimit+128 && std::abs(baseY+128-roadTown.cy)<=apronLimit+128;
    if (atTown && m_marketTerritories>=7 && shownWorld()) {
        // Revision 7: aprons only where a linked cart road or a Crown lane leaves the
        // town. Every zone of the town derives the same exits from its own record.
        approaches.exitsOnly=true;
        const int rx=baseX/BlocksPerSceneryRecord,ry=baseY/BlocksPerSceneryRecord;
        const auto places=roads::towns(rx,ry,[&](int i,int j){return getRecord(i,j);});
        for(const auto &self:places) {
            if(self.rx!=rx || self.ry!=ry)continue;
            for(const auto &other:places) {
                if(&other==&self || !roads::linked(self,other,places))continue;
                const auto gate=roads::end(self,other,0);
                approaches.exitAt(roadTown,wollay::wardLocal(roadTown,int(gate.x),int(gate.y)));
            }
        }
        if(m_hasMarketWard) {
            const auto crown=wollay::crownPlan(m_generationSeed,true);
            for(int side=0;side<4;++side)for(int avenue=-1;avenue<=1;++avenue) {
                const auto p=wollay::gatePoint(side,roadTown.extent+wollay::TownRoadApron+6,avenue*roadTown.spacing);
                const auto ground=wollay::crownColumn(crown,wollay::wardX(roadTown,p),wollay::wardY(roadTown,p)).ground;
                if(ground!=wollay::RoadSurface::Wild && ground!=wollay::RoadSurface::Shoulder)
                    approaches.exitAt(roadTown,wollay::gatePoint(side,roadTown.extent,avenue*roadTown.spacing));
            }
        }
        approachFloors.assign(256*256,-1);
    } else if (atTown) {
        approaches.survey(roadTown,
            [&](int x,int y) { return roadDistance(x,y,nullptr)<=.02f; },
            [&](int x,int y) { return (std::max)(1,int(terrainHeight(x,y,nullptr))); });
        approachFloors.assign(256*256,-1);
    }
    if (compactTerrain) {
        const bool hillSite=hill::candidate(*this,*zone);
        const auto cave=hillSite ? wollay::caveSite(*this,*zone) : wollay::CaveSite{};
        clearance.resize(257*257);
        paved.resize(256*256);
        const auto crown=wollay::crownPlan(m_generationSeed,m_livingGeography);
        const bool nearCrown=wollay::crownZone(crown,baseX,baseY);
        const int sx=int(m_spawnPoint[0]), sy=int(m_spawnPoint[1]);
        const int gateX=sx/2048*2048+1152, gateY=sy/2048*2048+1152;
        for (int by=0;by<256;++by) for (int bx=0;bx<256;++bx) {
            const int wx=baseX+bx,wy=baseY+by;
            float edge=1.f-roadDistance(wx,wy,zone)*50.f;
            // The starting road previously ended at the arrival clearing, over a thousand
            // blocks short of the settlement. The bridleway joins its west avenue.
            const int along=wy-sy;
            const int bend=along>=0 && along<=gateY-sy ? (along<512 ? along : gateY-sy-along)/8 : 0;
            if (!m_livingGeography && ((wy>=sy && wy<=gateY && std::abs(wx-(sx+bend))<=3) ||
                (wx>=sx && wx<=gateX && std::abs(wy-gateY)<=3))) edge=1.f;
            bool built=hillSite && std::abs(wx-cave.blastX)<=21 && std::abs(wy-cave.blastY)<=23;
            if(townRecord) {
                const auto c=wollay::streetAt(roadTown,wx,wy);
                // Revision 7: the country (its trees and rocks) comes up to the town's own outline.
                const bool townLand=!wollay::organic::active(roadTown) || c.road || c.wall ||
                                    wollay::organic::outside(roadTown,c.u,c.v)<=12.f;
                built|=(c.within && townLand) || wollay::wardApproach(roadTown,{c.u,c.v});
                if(c.within) edge=-1.f; // Authored streets meet the country paths at their outer lane.
                if (atTown && wollay::largest(std::abs(c.u),std::abs(c.v))<=apronLimit) {
                    int floor=approaches.floor(roadTown,{c.u,c.v},wollay::townPublicFloor(roadTown,int(record.height)));
                    approachFloors[bx+by*256]=floor;
                    built |= floor>=0;
                    edge=-1.f;
                }
            }
            if(nearCrown) {
                const auto ground=wollay::crownColumn(crown,wx,wy).ground;
                built |= ground!=wollay::RoadSurface::Wild && ground!=wollay::RoadSurface::Shoulder;
                const auto q=wollay::crownLocal(crown,wx,wy);
                if (m_livingGeography && wollay::pilgrimWorks(crown,q.u,q.v)) built=true;
            }
            if(freightYard.active && freight::reserved(freightYard,wx,wy))built=true;
            paved[bx+by*256]=edge;
            // Trees keep clear of a bridge deck as well as of the roadway (revision 7 spans).
            if(!cartRoad.empty() && cartRoad[bx+by*256].distance<=(cartRoad[bx+by*256].bridge?9.f:2.f)) built=true;
            const int k=bx+1+(by+1)*257;
            clearance[k]=int(built || edge>=0.f)+clearance[k-1]+clearance[k-257]-clearance[k-258];
        }
    }
    auto obstructsRoad=[&](int px,int py,int rx,int ry) {
        if (!compactTerrain) return false;
        int x0=(std::max)(0,px-baseX-rx), y0=(std::max)(0,py-baseY-ry);
        int x1=(std::min)(256,px-baseX+rx+1), y1=(std::min)(256,py-baseY+ry+1);
        if(x0>=x1 || y0>=y1) return false;
        return clearance[x1+y1*257]-clearance[x1+y0*257]-clearance[x0+y1*257]+clearance[x0+y0*257]>0;
    };
    terrainHumidity(baseX + (BlocksPerZone / 2), baseY + (BlocksPerZone / 2), zone);
    float temperature = terrainTemperature(baseX + (BlocksPerZone / 2), baseY + (BlocksPerZone / 2), zone);
    float humidity = terrainHumidity(baseX + (BlocksPerZone / 2), baseY + (BlocksPerZone / 2), zone);
    if (record.kind == Region::Record::SceneryCanyon) {
        // Rocks around the record's centre.
        for (int i = 0; i < CanyonRockLatticeExtent; i += CanyonRockLatticeStep) {
            for (int j = 0; j < 0x300; j += 0x100) {
                if (rand() % CanyonRockChanceDenominator == 0)
                    continue;
                int px = zone->m_position[0] * 256 + i / CanyonRockLatticeDivisor + CanyonRockLatticeInset;
                int py = zone->m_position[1] * 256 + j / CanyonRockLatticeDivisor + CanyonRockLatticeInset;
                if(folded && std::abs(px-folded.cx)<=folded.reach+25 && std::abs(py-folded.cy)<=folded.reach+25) {
                    const int u=folded.reverse?-(folded.turns?py-folded.cy:px-folded.cx):(folded.turns?py-folded.cy:px-folded.cx);
                    const int v=folded.turns?px-folded.cx:py-folded.cy;
                    if(std::abs(v)<folded.width+64 && (std::abs(u-folded.rib)<28 || roadDistance(px,py,zone)<.3f))continue;
                }
                float inside = 1.0f - record.shapeDistance(Fixed(px), Fixed(py));
                if (inside <= 0.0f || inside * inside < 0.5f)
                    continue;
                bool crowded = false;
                for (std::list<plasma::Vector<3, Fixed>>::iterator it = structures.begin(); it != structures.end();
                     ++it) {
                    float dx = (float)(Fixed(px) - (*it)[0]);
                    float dy = (float)(Fixed(py) - (*it)[1]);
                    if (dx * dx + dy * dy < 6400.0f) {
                        crowded = true;
                        break;
                    }
                }
                if (crowded)
                    continue;
                int sizeX = rand() % CanyonRockHorizontalSizeRange + CanyonRockMinimumHorizontalSize;
                int sizeY = rand() % 10 + 20;
                int sizeZ = rand() % CanyonRockVerticalSizeRange + 20;
                float sx = px - m_spawnPoint[0];
                float sy = py - m_spawnPoint[1];
                if (sx * sx + sy * sy < 3600.0f)
                    continue;
                if(obstructsRoad(px,py,2*sizeX,2*sizeY)) continue;
                // Revision 7: the river pass would cut the rock's foot and leave it hanging.
                if(seatedGround && ground_seat::rockOverWater(*this,zone,px,py,sizeX+10.f,sizeY+10.f)) continue;
                Field *ground = getField(px, py, zone);
                buildRock(px, py, ground->m_baseZ + ground->m_size, sizeX, sizeY, sizeZ, zone);
            }
        }
    }
    if (record.kind == Region::Record::SceneryPeak || record.kind == Region::Record::SceneryLake) {
        int cx = (int)record.center[0];
        int cy = (int)record.center[1];
        if (plasma::Vector<2, int>(cx / 256, cy / 256) == zone->m_position) {
            Field *ground = getField(cx, cy, zone);
            int z = ground->m_baseZ + ground->m_size;
            while (!getBlock(cx, cy, z, zone).isSolid())
                z--;
        }
    }
    int recordType = record.kind;
    bool placed = false;
    if (recordType == Region::Record::SceneryRock) {
        int cx = (int)record.center[0];
        int cy = (int)record.center[1];
        if (plasma::Vector<2, int>(cx / 256, cy / 256) == zone->m_position) {
            int px = zone->m_position[0] * 256 + (BlocksPerZone / 2);
            int py = zone->m_position[1] * 256 + (BlocksPerZone / 2);
            int height = rand() % LandmarkRockHeightRange + LandmarkRockMinimumHeight;
            Field *ground = getField(px, py, zone);
            if(!obstructsRoad(px,py,200,200))
                buildRock(px, py, ground->m_baseZ + ground->m_size, 100, 100, height, zone);
            placed = true;
        }
    } else if (recordType == Region::Record::SceneryTree) {
        int cx = (int)record.center[0];
        int cy = (int)record.center[1];
        if (plasma::Vector<2, int>(cx / 256, cy / 256) == zone->m_position) {
            int px = zone->m_position[0] * 256 + (BlocksPerZone / 2);
            int py = zone->m_position[1] * 256 + (BlocksPerZone / 2);
            rand();
            Field *ground = getField(px, py, zone);
            if(!obstructsRoad(px,py,LandmarkTreeRadius*2,LandmarkTreeRadius*2))
                buildTree(px, py, ground->m_baseZ + ground->m_size, LandmarkTreeRadius, LandmarkTreeHeight, 6, zone);
            int z = ground->m_baseZ + ground->m_size;
            while (!getBlock(px, py, z, zone).isSolid())
                z--;
            placed = true;
        }
    }
    if (!placed) {
        int cellType = region->m_cells[cellIndex].kind;
        if (cellType != Region::Cell::StructurePortal && cellType != Region::Cell::StructureQuarter &&
            cellType != Region::Cell::StructureDungeon) {
            // Boulders, more of them outside the mild temperature range. Boulder density climate curve:
            // temperature and humidity bands add a second count draw.
            int count = rand() % BoulderCountRange;
            if (temperature > 0.6f || temperature < 0.3f) {
                if (humidity > 0.7f || (humidity < 0.4f && (humidity > 0.2f || temperature < 0.8f)))
                    count += 2;
            }
            for (; count > 0; count--) {
                int sizeX = rand() % BoulderRadiusRange + BoulderMinimumRadius;
                int sizeY = rand() % 40 + 10;
                // Mound/boulder placement layout: radius-dependent bounds keep the generated ellipsoid inside the
                // Zone.
                int sizeZ = rand() % BoulderHeightRange + 10;
                int px = rand() % ((64 - sizeX) * 4) + (zone->m_position[0] * 128 + sizeX) * 2;
                int py = rand() % ((64 - sizeY) * 4) + (zone->m_position[1] * 128 + sizeY) * 2;
                float sx = px - m_spawnPoint[0];
                float sy = py - m_spawnPoint[1];
                if (sx * sx + sy * sy < 3600.0f)
                    continue;
                bool crowded = false;
                for (std::list<plasma::Vector<3, Fixed>>::iterator it = structures.begin(); it != structures.end();
                     ++it) {
                    float dx = (float)(Fixed(px) - (*it)[0]);
                    float dy = (float)(Fixed(py) - (*it)[1]);
                    if (dx * dx + dy * dy < 6400.0f) {
                        crowded = true;
                        break;
                    }
                }
                if (crowded)
                    // Boulder placement gate curve: scenery influence, river proximity and vegetation density.
                    continue;
                if (recordInfluence(px, py) > 0.6f)
                    continue;
                if (1.0f - riverDistance(px, py, zone) * 50.0f >= 0.0f)
                    continue;
                if(obstructsRoad(px,py,2*sizeX,2*sizeY)) continue;
                // Revision 7: no boulder or arch over a river or brook channel (the river pass
                // below clears only the channel, leaving the rock above it in the air).
                if(seatedGround && ground_seat::rockOverWater(*this,zone,px,py,sizeX*1.5f+10.f,sizeY*1.5f+10.f)) continue;
                float moisture = vegetationDensity(px, py, zone);
                Field *ground = getField(px, py, zone);
                int top = ground->m_baseZ + ground->m_size;
                if (rand() % 2 != 0 && moisture < 0.25f)
                    buildArch(px, py, top, sizeX, sizeY, sizeZ / 2, zone);
                else
                    buildRock(px, py, top, sizeX, sizeY, sizeZ, zone);
            }
        }
    }

    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenLandforms);
    // Paved paths: stone along the path, cleared above it.
    for (int bx = baseX; bx < baseX + 256; bx++) {
        for (int by = baseY; by < baseY + 256; by++) {
            float edge = compactTerrain ? paved[bx-baseX+(by-baseY)*256] : 1.0f-roadDistance(bx,by,zone)*50.0f;
            float influence = recordInfluence(bx, by);
            if (edge < 0.0f)
                continue;
            float ground = terrainHeight(bx, by, zone);
            if (ground < 0.0f)
                ground = 0.0f;
            int z = (int)(ground + 1.0f);
            float rest = 1.0f - edge;
            // Noise field coefficients: coordinate frequency, independent channel offsets and output
            // amplitude.
            float lift = 1.0f - rest * rest * rest;
            // The lift is added to the ground before the noise.
            int top = (int)((noise(bx * 0.02 + 55432.0, by * 0.02 + 974.0) + 1.0f) * 4.0f + (lift * 5.0f + ground));
            const auto &atGrade=getBlock(bx,by,z,zone);
            if (atGrade.isInterior()) continue;
            if (!atGrade.isSolid()) {
                if (!compactTerrain || atGrade.blockType()==BlockWater) continue;
                // At a crest the surveyed road may be one or two blocks above the solid
                // hillside. Follow that surface instead of punching holes in the bridleway.
                const auto *field=getField(bx,by,zone);
                int surface=z-1;
                const int limit=(std::max)(field->m_baseZ,z-16);
                while(surface>=limit && getBlock(bx,by,surface,zone).blockType()==BlockAir) --surface;
                if(surface<limit || !getBlock(bx,by,surface,zone).isSolid() ||
                   getBlock(bx,by,surface,zone).isInterior()) continue;
                z=surface+1;
            }
            // Paved-road stone starts from neutral gray RGB (140, 140, 140).
            plasma::Vector<3, float> stone =
                plasma::Vector<3, float>(40.0f, 40.0f, 40.0f) * noise(bx * 0.05 + 843.0, by * 0.05 + 984.0) +
                plasma::Vector<3, float>(140.0f, 140.0f, 140.0f);
            if (noise(bx / 2 * 234 + 4834, by / 2 * 234 + 49434) > 0.5f)
                stone += plasma::Vector<3, float>(20.0f, 20.0f, 20.0f) * noise(bx / 2 * 234, by / 2 * 234 + 49);
            if (region->m_style == 1 || region->m_style == 4 || region->m_style == 5)
                stone = groundColor(bx, by, z, zone);
            plasma::Vector<3, float> color = stone * influence + groundColor(bx, by, z, zone) * (1.0f - influence);
            for (int i = 0; i < 3; i++) {
                if (color[i] < 0.0f)
                    color[i] = 0.0f;
                if (color[i] > 255.0f)
                    color[i] = 255.0f;
            }
            // Road width scale, headroom noise and centre clearing threshold.
            setBlock(bx, by, z - 1, Block(plasma::Vector<3, unsigned char>(color), BlockRoad), zone);
            if (compactTerrain || influence > 0.92f) {
                Field *column = getField(bx, by, zone);
                top = column->m_baseZ + column->m_size;
            }
            for (; z < top; z++) {
                if (!(getBlock(bx, by, z, zone).type & (1 << BlockFlagInterior)))
                    setBlock(bx, by, z, airCube, zone);
            }
        }
    }

    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenPaths);
    // Rivers: water in steps of five blocks, banks of wet earth.
    std::list<plasma::Vector<3, int>> reeds;
    std::vector<shore_banks::Reach> riverReaches;
    // Revision 7: every channel column holds water, its surface falling in single blocks
    // along the channel and identical across zone seams (RiverChannel.h).
    const bool continuousRivers=river::continuous(*this);
    river::ChannelGrid channelGround(*this,baseX,baseY);
    if(continuousRivers){channelGround.surveyBanks(baseX,baseY);channelGround.surveyLaid(baseX,baseY);}
    // Patch 731: a wide capital with no river of its own lets the country's rivers through its outer ground:
    // only its heart (where the field is lifted, riverDistance) is the town's to keep dry.
    const bool naturalSeatWater=townRecord && roadTown.extent>=wollay::GrandExtent && wollay::grandCapital(roadTown) &&
        !wollay::townriver::flows(roadTown);
    auto townKeepsDry=[&](int bx,int by,float limit) {
        if(recordInfluence(bx,by)<=limit)return false;
        if(townRecord && wollay::townriver::flows(roadTown))return false;
        if(naturalSeatWater) {
            const float dx=float(bx-roadTown.cx),dy=float(by-roadTown.cy);
            const float core=float(wollay::GrandDryCore+wollay::GrandDryFade);
            return dx*dx+dy*dy<core*core;
        }
        return true;
    };
    for (int bx = baseX; bx < baseX + 256; bx++) {
        for (int by = baseY; by < baseY + 256; by++) {
            float edge = continuousRivers?channelGround.edgeAt(bx,by):1.0f-riverDistance(bx,by,zone)*50.0f;
            if(continuousRivers && channelGround.native[(by&255)*256+(bx&255)]<0.f) {
                const int dist=channelGround.distanceAt(bx,by);
                const bool nearBank=dist<3*(river::BankReach+5);
                // Patch 707: a grand capital's river keeps its low bank through the city too.
                if(dist>=63 || townKeepsDry(bx,by,.82f) || obstructsRoad(bx,by,1,1))continue;
                if(edge<0.f) {
                    // A rising bank outside the last wet cell meets the undisturbed grass over five
                    // blocks. Leave occupied land and steep rock bluffs alone.
                    Field *bank=getField(bx,by,zone);
                    if(!bank || !bank->m_blocks || bank->m_size<1)continue;
                    int top=bank->m_size-1;
                    while(top>0 && !bank->m_blocks[top].isSolid())--top;
                    const auto cap=bank->m_blocks[top];
                    if(cap.isInterior() || (cap.blockType()!=BlockGrass && cap.blockType()!=BlockGround &&
                       cap.blockType()!=BlockSand && cap.blockType()!=BlockSnow && cap.blockType()!=BlockRock))continue;
                    const int old=bank->m_baseZ+top;
                    if(nearBank) {
                        const auto profile=channelGround.channel(bx,by,terrainHeight(bx,by,zone),0.f);
                        const int level=profile.water+(dist-3*river::BankReach)/3+1;
                        if(level<1 || old<=level)continue;
                        if(old-level<=7) {
                            for(int z=level+1;z<=old;++z)setBlock(bx,by,z,airCube,zone);
                            setBlock(bx,by,level,cap,zone);continue;
                        }
                    }
                    // Patch 700: a taller soil bank (the uphill side of a river on a slope) is laid
                    // back from the water instead of standing as a sheer wall (RiverChannel.h
                    // surveyLaid): a block up for each block out, in ledges broken two blocks at a
                    // time, the country's own turf on top. Rock bluffs, town ground, town
                    // approaches and a road's own bank are left as they are.
                    int level=channelGround.laidLevel(bx,by);
                    if(level>=river::ChannelGrid::Unlaid || level<1 || cap.blockType()==BlockRock)continue;
                    level+=int(wollay::landHash(unsigned(m_generationSeed)^0x6c616964u,bx/3,by/3)%2u);
                    if(old<=level+1)continue;
                    const int cell=bx-baseX+(by-baseY)*256;
                    if(!approachFloors.empty() && approachFloors[cell]>=0)continue;
                    if(!cartRoad.empty() && (cartRoad[cell].bridge || cartRoad[cell].distance<=4.f))continue;
                    if(townRecord && wollay::streetAt(roadTown,bx,by).within)continue;
                    for(int z=level+1;z<=old;++z)setBlock(bx,by,z,airCube,zone);
                    setBlock(bx,by,level,cap,zone);continue;
                }
            }
            if (edge < 0.0f)
                continue;
            // Patch 707: no wild river reaches a city's heart (its field is lifted there); a grand capital's
            // own river (TownRiver.inl) runs straight through it.
            if (townKeepsDry(bx, by, 0.95f))
                continue;
            if (continuousRivers) {
                const auto t=channelGround.channel(bx,by,terrainHeight(bx,by,zone),edge);
                if(t.water>0 && t.water>=t.firstWet)zone->markRiverWater(bx,by);
                if(t.water>0 && !obstructsRoad(bx,by,1,1))
                    riverReaches.push_back({bx,by,t,edge});
                const plasma::Vector<3,unsigned char> blue(plasma::Vector<3,float>(0.0f,0.0f,255.0f)*(1.0f-t.depth));
                for (int z=t.firstWet;z<=t.water;++z)
                    if (!(getBlock(bx,by,z,zone).type & (1<<BlockFlagInterior)))
                        setBlock(bx,by,z,Block(blue,BlockWater),zone);
                // Where the finished ground lies lower than the bed (a cut), the water reaches
                // down to it rather than hang over an air gap.
                for (int z=t.firstWet-1;z>t.firstWet-16;--z) {
                    const Block below=getBlock(bx,by,z,zone);
                    if (below.isSolid() || below.isInterior() || below.blockType()==BlockWater) break;
                    setBlock(bx,by,z,Block(blue,BlockWater),zone);
                }
                // Open air above the water up to Alpha's headroom over the ground. Ground a
                // verge or terrace raised over the channel (at most 24 above) is cut back too,
                // so a road over the water meets it and builds a span instead of a dam.
                const float rest=1.0f-edge;
                int top=(int)((noise(bx*0.02+55432.0,by*0.02+974.0)+1.0f)*2.0f+((1.0f-rest*rest*rest)*5.0f+t.ground));
                if (const Field *column=getField(bx,by,zone)) {
                    const int raised=column->m_baseZ+column->m_size;
                    if(raised>top && raised<=int(t.ground)+24) top=raised;
                }
                for (int z=t.water+1;z<top;z++)
                    if (!(getBlock(bx,by,z,zone).type & (1<<BlockFlagInterior)))
                        setBlock(bx,by,z,airCube,zone);
                continue;
            }
            const auto terrace=river::column(terrainHeight(bx,by,zone));
            if(terrace.water>0 && terrace.water>=terrace.firstWet)zone->markRiverWater(bx,by);
            if(m_livingGeography && terrace.water>0 && !obstructsRoad(bx,by,1,1))
                riverReaches.push_back({bx,by,terrace,edge});
            const auto ground=terrace.ground,depth=terrace.depth;
            const int surface=terrace.water,bed=terrace.bed;
            for (int z=terrace.firstWet;z<=surface;++z) {
                if (!(getBlock(bx, by, z, zone).type & (1 << BlockFlagInterior))) {
                    // River water blue endpoint palette.
                    setBlock(bx, by, z,
                             Block(plasma::Vector<3, unsigned char>(plasma::Vector<3, float>(0.0f, 0.0f, 0.0f) * depth +
                                                                    plasma::Vector<3, float>(0.0f, 0.0f, 255.0f) *
                                                                        (1.0f - depth)),
                                   BlockWater),
                             zone);
                }
            }
            if (bed >= surface && (getBlock(bx, by, bed, zone).type & BlockTypeMask) != BlockWater &&
                !(getBlock(bx, by, bed, zone).type & (1 << BlockFlagInterior))) {
                setBlock(bx, by, bed, Block(plasma::Vector<3, unsigned char>(rockColor(bx, by, bed, zone)), BlockWet),
                         zone);
                if (rand() % RiverbankReedChanceDenominator == 0)
                    reeds.push_back(plasma::Vector<3, int>(bx, by, bed));
            }
            // River width, scenery suppression, terraced bed profile and headroom noise.
            float rest = 1.0f - edge;
            // As for the paths, the lift is added to the ground first.
            int top = (int)((noise(bx * 0.02 + 55432.0, by * 0.02 + 974.0) + 1.0f) * 2.0f +
                            ((1.0f - rest * rest * rest) * 5.0f + ground));
            for (int z = bed + 1; z < top; z++) {
                if (!(getBlock(bx, by, z, zone).type & (1 << BlockFlagInterior)))
                    setBlock(bx, by, z, airCube, zone);
            }
        }
    }

    // Patch 725 (CliffSteps.inl; the player: sheer walls "look buggy instead of intentional"): once the ground
    // is shaped and before anything is planted or built on it, every sheer wall of the open country gets
    // a rim that steps back, a ledge part way down and a step at its foot. Roads, bridges, towns, Crown
    // works and yards keep their ground.
    if (seatedGround) {
        const bool crownWorks=m_hasMarketWard && shownWorld();
        cliff_steps::grade(*this,*zone,baseX,baseY,cliffGround,[&](int lx,int ly)->bool {
            const int cell=lx+ly*256,wx=baseX+lx,wy=baseY+ly;
            if(!clearance.empty()) {
                const int k=lx+1+(ly+1)*257;
                if(clearance[k]-clearance[k-1]-clearance[k-257]+clearance[k-258])return true;
            } else if(roadDistance(wx,wy,zone)*50.f<1.f)return true;
            if(!cartRoad.empty() && (cartRoad[cell].verge || cartRoad[cell].distance<=6.f))return true;
            if(nearbyTown && wollay::settlementBlend(roadTown,wx,wy)<1.f)return true;
            if(wollay::crownCivicGround(wx,wy))return true;
            if(crownWorks) {
                if(wollay::crownColumn(pilgrimPlan,wx,wy).ground!=wollay::RoadSurface::Wild)return true;
                if(nearPilgrim && wollay::pilgrimEdge(pilgrimPlan,wollay::crownLocal(pilgrimPlan,wx,wy))<84)return true;
            }
            return false;
        });
    }
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenRivers);
    // The cell's dungeon.
    if (region->m_cells[cellIndex].kind == Region::Cell::StructureDungeon)
        generateDungeon(zone, region, baseX + DungeonPlacementInset, baseY + DungeonPlacementInset,
                        region->m_cells[cellIndex].style, false);
    if (region->m_cells[cellIndex].kind == Region::Cell::StructurePalace)
        generateDungeon(zone, region, baseX + 32, baseY + 32, Region::Record::DungeonPalace, true);

    // Lumps of earth around the river reeds and the ledge plants.
    for (std::list<plasma::Vector<3, int>>::iterator it = reeds.begin(); it != reeds.end(); ++it) {
        int cx = (*it)[0];
        int cy = (*it)[1];
        int cz = (*it)[2];
        int radiusX = rand() % ReedMoundRadiusRange + 2;
        int radiusY = rand() % ReedMoundRadiusRange + 2;
        int radiusZ = rand() % ReedMoundRadiusRange + 2;
        if(obstructsRoad(cx,cy,radiusX,radiusY)) continue;
        // Patch 770: a lump the zone's edge would cut flat along the zone line is left out.
        if(seatedGround && (cx-radiusX<baseX || cy-radiusY<baseY || cx+radiusX>=baseX+256 || cy+radiusY>=baseY+256)) continue;
        for (int i = cx - radiusX; i <= cx + radiusX; i++) {
            // Noise field coefficients: coordinate frequency, independent channel offsets and output
            // amplitude.
            for (int j = cy - radiusY; j <= cy + radiusY; j++) {
                float wobble = noise(i * 0.05, j * 0.05) * 0.8f;
                float dx = (float)(i - cx) / radiusX;
                float dy = (float)(j - cy) / radiusY;
                for (int k = cz + radiusZ * 2; k >= cz - radiusZ * 2; k--) {
                    float dz = (float)(k - cz) / radiusZ + wobble;
                    if (dz * dz + (dx * dx + dy * dy) > 1.0f)
                        continue;
                    const Block &block = getBlock(i, j, k, zone);
                    if (block.isAboveWater() && !(block.type & (1 << BlockFlagInterior)))
                        setBlock(i, j, k,
                                 Block(plasma::Vector<3, unsigned char>(rockColor(i, j, k, zone)), BlockBuilding),
                                 zone);
                }
            }
        }
    }
    for (std::list<plasma::Vector<3, int>>::iterator it = plants.begin(); it != plants.end(); ++it) {
        int cx = (*it)[0];
        int cy = (*it)[1];
        // Reed/ledge mound radii and outline noise parameters.
        int cz = (*it)[2];
        int radiusX = rand() % 4 + 4;
        int radiusY = rand() % 4 + 4;
        int radiusZ = rand() % 6 + 4;
        if(obstructsRoad(cx,cy,radiusX,radiusY)) continue;
        // Patch 770: a lump the zone's edge would cut flat along the zone line is left out.
        if(seatedGround && (cx-radiusX<baseX || cy-radiusY<baseY || cx+radiusX>=baseX+256 || cy+radiusY>=baseY+256)) continue;
        for (int i = cx - radiusX; i <= cx + radiusX; i++) {
            for (int j = cy - radiusY; j <= cy + radiusY; j++) {
                float wobble = noise(i * 0.05, j * 0.05) * 0.8f;
                float dx = (float)(i - cx) / radiusX;
                float dy = (float)(j - cy) / radiusY;
                for (int k = cz + radiusZ * 2; k >= cz - radiusZ * 2; k--) {
                    float dz = (float)(k - cz) / radiusZ + wobble;
                    if (dz * dz + (dx * dx + dy * dy) > 1.0f)
                        continue;
                    // Unlike the reeds' lumps, these cover interiors too.
                    if (getBlock(i, j, k, zone).isAboveWater())
                        setBlock(i, j, k,
                                 Block(plasma::Vector<3, unsigned char>(rockColor(i, j, k, zone)),
                                       BlockBuilding | (1 << BlockFlagDestructible)),
                                 zone);
                }
            }
        }
    }

    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenDungeons);
    // The world's start: a statue at the spawn point of a nameless world.
    if (m_name.empty() && !m_showcase && x == (int)m_spawnPoint[0] / 256 && y == (int)m_spawnPoint[1] / 256) {
        Field *ground = getField((int)m_spawnPoint[0], (int)m_spawnPoint[1], zone);
        Sprite *statue = m_spriteManager.sprite(SpriteCharacterPlatform);
        if (ground && statue) {
            int top = ground->m_baseZ + ground->m_size;
            plasma::Vector<4, int> placementMargins(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f));
            plasma::Vector<3, int> position((int)m_spawnPoint[0] - statue->m_size[0] / 2,
                                            (int)m_spawnPoint[1] - statue->m_size[1] / 2, top);
            placeSprite(statue, position, 0, 6, PlacementPlain, zone, true, placementMargins, 0);
        }
    }
    // Every other zone tries to put up a camp.
    if ((x + y) % 2 != 0) {
        for (int attempt = 0; attempt < CampPlacementAttempts; attempt++) {
            Fixed positionY = Fixed(baseY + CampPlacementMargin + rand() % CampPlacementRandomRange) - Fixed(-0.5);
            Fixed positionX = Fixed(baseX + CampPlacementMargin + rand() % CampPlacementRandomRange) - Fixed(-0.5);
            plasma::Vector<3, Fixed> position(positionX, positionY, Fixed((long long)0));
            if (record.kind == Region::Record::SceneryCity || record.kind == Region::Record::SceneryRuins) {
                float inside = 1.0f - record.shapeDistance(position[0], position[1]);
                if (inside > 0.0f && inside * inside > 0.0f)
                    continue;
            }
            Field *ground = getField((int)position[0], (int)position[1], zone);
            if (ground)
                position[2] = Fixed(ground->m_baseZ + ground->m_size);
            if (obstructsRoad(int(position[0]),int(position[1]),16,16)) continue;
            if (placeCamp(zone, position)) {
                structures.push_back(position);
                break;
            }
        }
    }
    // Mounds of earth.
    int mounds = 0;
    {
        int cellType = region->m_cells[cellIndex].kind;
        if (cellType != Region::Cell::StructurePortal && cellType != Region::Cell::StructureQuarter &&
            cellType != Region::Cell::StructureDungeon) {
            mounds = rand() % MoundCountRange;
            if (temperature > 0.6f || temperature < 0.3f) {
                if (humidity > 0.7f || (humidity < 0.4f && (humidity > 0.2f || temperature < 0.8f)))
                    mounds += 10;
            }
        }
    }
    for (; mounds > 0; mounds--) {
        int radiusX = rand() % MoundRadiusRange + MoundMinimumRadius;
        int radiusY = rand() % MoundRadiusRange + MoundMinimumRadius;
        int radiusZ = rand() % MoundRadiusRange + MoundMinimumRadius;
        int px = rand() % ((64 - radiusX) * 4) + (x * (BlocksPerZone / 2) + radiusX) * 2;
        int py = rand() % ((64 - radiusY) * 4) + (y * (BlocksPerZone / 2) + radiusY) * 2;
        float sx = px - m_spawnPoint[0];
        // Mound spawn/structure spacing, scenery gate and noise outline.
        float sy = py - m_spawnPoint[1];
        if (sx * sx + sy * sy < 400.0f)
            continue;
        bool crowded = false;
        for (std::list<plasma::Vector<3, Fixed>>::iterator it = structures.begin(); it != structures.end(); ++it) {
            float dx = (float)(Fixed(px) - (*it)[0]);
            float dy = (float)(Fixed(py) - (*it)[1]);
            if (dx * dx + dy * dy < 1600.0f) {
                crowded = true;
                break;
            }
        }
        if (crowded)
            continue;
        if (obstructsRoad(px,py,radiusX,radiusY)) continue;
        if (recordInfluence(px, py) > 0.25f)
            continue;
        Field *ground = getField(px, py, zone);
        int top = ground->m_baseZ + ground->m_size;
        for (int i = ground->m_size - 1; i >= 0; i--, top--) {
            if (ground->getMutableBlock(i).isSolid())
                break;
        }
        int below = getBlock(px, py, top - 1, zone).type & BlockTypeMask;
        if (below == BlockRoad || below == BlockLeaves || below == BlockTree)
            continue;
        if (getBlock(px, py, top - 1, zone).type & (1 << BlockFlagInterior))
            continue;
        for (int i = px - radiusX; i <= px + radiusX; i++) {
            for (int j = py - radiusY; j <= py + radiusY; j++) {
                float wobble = noise(i * 0.05, j * 0.05) * 0.8f;
                float dx = (float)(i - px) / radiusX;
                float dy = (float)(j - py) / radiusY;
                int lowest = (std::numeric_limits<int>::max)();
                for (int k = top + radiusZ * 2; k >= top - radiusZ * 2; k--) {
                    float dz = (float)(k - top) / radiusZ + wobble;
                    if (dz * dz + (dx * dx + dy * dy) > 1.0f)
                        continue;
                    if (!(getBlock(i, j, k, zone).type & (1 << BlockFlagInterior))) {
                        setBlock(i, j, k,
                                 Block(plasma::Vector<3, unsigned char>(rockColor(i, j, k, zone)),
                                       BlockBuilding | (1 << BlockFlagDestructible)),
                                 zone);
                        lowest = k;
                    }
                }
                // Revision 7: on a slope the downhill side of the mound reaches the ground
                // instead of hanging over it.
                if (seatedGround && lowest != (std::numeric_limits<int>::max)()) {
                    int floor = lowest - 1;
                    const int limit = lowest - 2 * radiusZ - 8;
                    while (floor > limit && !getBlock(i, j, floor, zone).isSolid() &&
                           !getBlock(i, j, floor, zone).isInterior())
                        floor--;
                    if (floor > limit && getBlock(i, j, floor, zone).isSolid() &&
                        !getBlock(i, j, floor, zone).isInterior())
                        for (int k = floor + 1; k < lowest; k++)
                            setBlock(i, j, k,
                                     Block(plasma::Vector<3, unsigned char>(rockColor(i, j, k, zone)),
                                           BlockBuilding | (1 << BlockFlagDestructible)),
                                     zone);
                }
            }
        }
    }
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenCamps);
    // Settlements.
    if (record.kind == Region::Record::SceneryCity || record.kind == Region::Record::SceneryRuins)
        generateHouse(zone, &record, approachFloors.empty() ? nullptr : &approachFloors);
    zone->m_plotBeingBuilt=-1;
    // A ring of earth pillars around a cell of type 4, with a shrine.
    if (region->m_cells[cellIndex].kind == Region::Cell::StructurePortal) {
        int cx = baseX + (BlocksPerZone / 2);
        int cy = baseY + (BlocksPerZone / 2);
        Field *ground = getField(cx, cy, zone);
        int top = ground->m_baseZ + ground->m_size;
        plasma::Vector<3, Fixed> center = plasma::Vector<3, Fixed>(Fixed(cx), Fixed(cy), Fixed(top));
        structures.push_back(center);
        int pillars = rand() % PortalPillarCountRange + PortalMinimumPillars;
        double count = pillars;
        for (int i = 0; pillars > 0; pillars--, i += 2) {
            float angle = (float)(i * 3.141592653589793 / count);
            float s = sin(angle);
            float c = cos(angle);
            plasma::Vector<3, int> base(cx + (int)(c * 25.0f), cy + (int)(s * 25.0f), top);
            Field *column = getField(base[0], base[1], zone);
            if (column)
                base[2] = column->m_baseZ + column->m_size;
            base[2] += PortalPillarBaseLift;
            int radiusX = rand() % 4 + 3;
            int radiusY = rand() % 4 + 3;
            for (int px = base[0] - radiusX * 2; px <= base[0] + radiusX * 2; px++) {
                // Portal pillar outline: 0.05 noise deforms normalized cross-sections by amplitude 0.3.
                for (int py = base[1] - radiusY * 2; py <= base[1] + radiusY * 2; py++) {
                    // Both coordinates of this noise are y.
                    float wobble = noise(py * 0.05, py * 0.05) * 0.3f;
                    for (int pz = base[2] + PortalPillarVerticalSampleExtent;
                         pz >= base[2] - PortalPillarVerticalSampleExtent; pz--) {
                        float dz = (float)(pz - base[2]) / 10.0f;
                        float dy = (float)(py - base[1]) / radiusY + wobble;
                        float dx = (float)(px - base[0]) / radiusX + noise(px * 0.05, pz * 0.05) * 0.3f;
                        if (dy * dy + dx * dx + dz * dz > 1.0f)
                            continue;
                        if (!(getBlock(px, py, pz, zone).type & (1 << BlockFlagInterior)))
                            setBlock(
                                px, py, pz,
                                Block(plasma::Vector<3, unsigned char>(rockColor(px, py, pz, zone)), BlockBuilding),
                                zone);
                    }
                }
            }
        }
        // Rune-stone layout: placement offset and per-axis object dimensions.
        Zone::Object shrine;
        shrine.position = center + plasma::Vector<3, Fixed>(Fixed(3.5f), Fixed(3.5f), Fixed((long long)0));
        while (!getBlock(shrine.position[0], shrine.position[1], shrine.position[2], zone).isSolid())
            shrine.position[2] -= Fixed(1);
        while (getBlock(shrine.position[0], shrine.position[1], shrine.position[2], zone).isSolid())
            shrine.position[2] += Fixed(1);
        shrine.type = StaticObjectRuneStone;
        shrine.rotation = rand() % 4;
        shrine.size = plasma::Vector<3, float>(4.0f, 4.0f, 5.0f);
        zone->m_objects.push_back(shrine);
    }

    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenSettlements);
    // Trees on a jittered grid of 14 x 14 places.
    for (int gx = 0, cx = baseX; gx < 14; gx++, cx += 18) {
        for (int gy = 0, cy = baseY + TreeGridRows; gy < 14; gy++, cy += 18) {
            float forest = 0.0f;
            if (record.kind == Region::Record::SceneryForest) {
                forest = 1.0f - record.shapeDistance(Fixed(cx + TreeGridSampleCenterOffset), Fixed(cy));
                if (forest <= 0.0f)
                    forest = 0.0f;
                else
                    forest *= forest;
            }
            // Tree silhouette distribution: radius and height depend on humidity and forest influence.
            float humidity = terrainHumidity(cx + TreeHumiditySampleOffset, cy, zone);
            int radius = (int)(rand() % 5 + (humidity * 2.0f + 6.0f) + forest * 4.0f);
            int height = (int)((rand() * 8.0f / float(RAND_MAX) + (forest * 6.0f + 8.0f)) * (humidity * 0.5f + 1.0f));
            int py = cy - TreeGridRowInset + radius;
            int px = cx + radius;
            // Not within 20 blocks of the spawn point.
            float sx = px - m_spawnPoint[0];
            float sy = py - m_spawnPoint[1];
            if (sx * sx + sy * sy < 400.0f)
                continue;
            if (px > baseX + 256 - radius / 2)
                px = baseX + 256 - radius / 2;
            if (py > baseY + 256 - radius / 2)
                py = baseY + 256 - radius / 2;
            bool crowded = false;
            for (std::list<plasma::Vector<3, Fixed>>::iterator it = structures.begin(); it != structures.end(); ++it) {
                float dx = (float)(Fixed(py) - (*it)[1]);
                float dy = (float)(Fixed(px) - (*it)[0]);
                if (dx * dx + dy * dy < 1600.0f) {
                    crowded = true;
                    break;
                }
            }
            if (crowded)
                // Tree-kind climate/noise/chance policy.
                continue;
            float variety = noise(m_treeKindNoiseOffsets[0] + px * 0.001, m_treeKindNoiseOffsets[1] + py * 0.001);
            int kind = rand() % 2 != 0 ? 5 : 0;
            if (variety > 0.3f) {
                if (rand() % 10 != 0)
                    kind = 1;
            } else if (rand() % 10 == 0) {
                kind = 1;
            }
            if (rand() % 10 == 0)
                kind = 2;
            float temperature = terrainTemperature(px, py, zone);
            if (temperature > 0.8f && humidity > 0.7f) {
                kind = (rand() % 2 != 0) + 4;
                if (rand() % 4 == 0)
                    kind = 3;
            }
            bool tall = false;
            if (temperature < 0.3f) {
                if (temperature > 0.2f && noise(px * 0.001 + 8473.0, py * 0.001 + 9438.0) > 0.6f && rand() % 5 != 0)
                    tall = true;
                else
                    kind = 1;
            } else if (temperature < 0.7f && noise(px * 0.001 + 8473.0, py * 0.001 + 9438.0) > 0.8f &&
                       rand() % 5 != 0) {
                tall = true;
            }
            if (tall) {
                kind = 2;
                height += rand() % (height / 2);
            } else if (kind == 1) {
                if ((float)radius > height * 0.5f)
                    radius = (int)(height * 0.5f);
                if (radius < 1)
                    radius = 1;
            } else if (kind == 2) {
                height += rand() % (height / 2);
            }
            terrainHumidity(px, py, zone);
            if (px + radius > baseX + 256)
                px = baseX - radius + 256;
            if (py + radius > baseY + 256)
                py = baseY - radius + 256;
            // Forests grow denser towards their record's centre.
            float density = vegetation(px, py, zone) + forest;
            if (rand() / float(RAND_MAX) > density)
                continue;
            Field *column = getField(px, py, zone);
            if (!column)
                continue;
            int z = column->m_baseZ + column->m_size - 1;
            while (!getBlock(px, py, z, zone).isSolid())
                z--;
            if (z < 0)
                continue;
            int ground = getBlock(px, py, z, zone).type & BlockTypeMask;
            z++;
            if (terrainTemperature(px, py, zone) > 0.8f && terrainHumidity(px, py, zone) < 0.2f)
                kind = 3;
            // Revision 7: inside a country border belt the trees of both sides mingle.
            const auto treeLand = wollay::landAt(m_generationSeed, px, py,m_compactSettlements,m_livingGeography);
            const unsigned treePick=wollay::landHash(0x54524545u,px,py);
            wollay::Biome biome=wollay::scatterBiome(treeLand,treePick);
            const auto habitat=(column->firelands>.4f || z<4 || kind==3)?wollay::WildForm::None:
                treeLand.mixWild[wollay::scatterCountry(treeLand,treePick)];
            if(wollay::wildLook(habitat).kind==wollay::Emberpine && (kind==0 || kind==5) && ((treePick>>11)&3u)) {
                kind=1;
                radius=(std::max)(1,(std::min)(radius,height/2));
            }
            if (column->firelands > 0.4f || z < 4) biome = wollay::Native;
            if(m_livingGeography && shownWorld() && glade::at(m_generationSeed,px,py))continue;
            // Palm crowns lean as much as half their height. Use their entire
            // envelope when reserving a later cut, including the hanging foliage.
            int spread=(std::max)(16,radius*2);
            if (m_livingGeography && kind==3) spread=(std::max)(spread,radius+height/2+4);
            if (obstructsRoad(px,py,spread,spread)) continue;
            if (ground == BlockGrass || ground == BlockSnow || (ground == BlockSand && z <= 2) ||
                (biome == wollay::DeadLands && ground == BlockRock)) {
                // Patch 770: a crown that runs past the zone's edge would stand sliced flat along the zone
                // line (the next zone never grows the rest of it). Such a tree is taken back and grown again
                // five blocks further in, up to three times, else left out (LooseGround.inl Take).
                auto seatTree=[&](int tx,int ty,int &tz)->bool {
                    Field *at=getField(tx,ty,zone);
                    if (!at) return false;
                    int top=at->m_baseZ+at->m_size-1;
                    while (!getBlock(tx,ty,top,zone).isSolid()) top--;
                    if (top<0) return false;
                    const int g=getBlock(tx,ty,top,zone).type & BlockTypeMask;
                    if (!(g==BlockGrass || g==BlockSnow || (g==BlockSand && top<2) || (biome==wollay::DeadLands && g==BlockRock)))
                        return false;
                    if (obstructsRoad(tx,ty,spread,spread)) return false;
                    tz=top+1;
                    return true;
                };
                bool biomeTreeMade=false,planted=true;
                for (int attempt=0;;++attempt) {
                    loose_ground::Take take(*zone);
                    biomeTreeMade=wollay::placeBiomeTree(*this,*zone,biome,px,py,z,radius,height);
                    if (!biomeTreeMade)
                        buildTree(px, py, z, radius < 1 ? 1 : radius, height, kind, zone, habitat);
                    if (!seatedGround || !take.clipped()) break;
                    int sx=0,sy=0,nz=0;
                    take.side(baseX,baseY,sx,sy);
                    take.undo(*this);
                    biomeTreeMade=false;
                    if (attempt==3 || !seatTree(px-5*sx,py-5*sy,nz)) { planted=false;break; }
                    px-=5*sx;py-=5*sy;z=nz;
                }
                if (!planted) continue;
                if (seatedGround) seatTrees.push_back({px,py,z,(std::max)(radius,9),kind==1 ? 2*height : height});
                if (seatedGround && kind!=3) grownTrees.push_back({px,py,z,kind==1 ? 2*height : height});
            }
        }
    }
    // Patch 770: a crown the grower set apart from its tree gets a bough to the trunk (LooseGround.inl).
    if (seatedGround ) loose_ground::joinTrees(*this,*zone,grownTrees);
    // A signpost in every other zone.
    // 2.2.9: this is Alpha's goddess (angel) statue, the respawn shrine of the open country
    // (surface_shrines::revival), not the hated block waypost; 2.2.8 skipped it in revision 7
    // worlds, which left the wilds with no statue to wake at. Revision 7 builds it again, with
    // the same rand() draws, but appends it after every other object of the zone (below, before
    // the cell lists) so the object ordinals of 2.2.8 revision 7 saves stay where they were.
    std::vector<Zone::Object> lateStatues;
    if ((x + y) % 2 == 0) {
        int px = baseX + SignpostZoneMargin + rand() % SignpostZoneRandomRange;
        int py = baseY + 16 + rand() % 224;
        Field *column = getField(px, py, zone);
        const bool appendedStatue = m_livingGeography && m_marketTerritories >= 7;
        if (column && !obstructsRoad(px,py,2,2)) {
            int z = column->m_baseZ + column->m_size;
            while (!getBlock(px, py, z, zone).isSolid())
                z--;
            Zone::Object sign;
            sign.type = StaticObjectStatue;
            // Signpost and street-lamp model dimensions by object type.
            sign.position = plasma::Vector<3, Fixed>(Fixed(px) - Fixed(-0.5), Fixed(py) - Fixed(-0.5), Fixed(z + 1));
            sign.size = plasma::Vector<3, float>(2.0f, 2.0f, 8.0f);
            sign.rotation = rand() % 4;
            if (appendedStatue) lateStatues.push_back(sign);
            else zone->m_objects.push_back(sign);
        }
    }
    // From here on, every pass that cuts a trunk or foliage marks its column (GroundSeat.inl).
    if (seatedGround) canopyCuts.arm(baseX, baseY);
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenTrees);
    // The record's creatures, on a grid inside its shape.
    if (record.kind != Region::Record::SceneryNone && record.kind != Region::Record::SceneryPortal &&
        record.kind != Region::Record::SceneryCastle && record.kind != Region::Record::SceneryCity &&
        record.kind != Region::Record::SceneryRuins) {
        std::vector<plasma::Vector<3, Fixed>> places;
        for (int i = 0, gi = 0; i < EncounterLatticeExtent; i += EncounterLatticeStep, gi++) {
            for (int j = 0, step = gi; j < EncounterLatticeExtent;
                 j += EncounterLatticeStep, step += EncounterLatticeColumnStep) {
                if (step % EncounterLatticeSelectionModulus != 0)
                    continue;
                int px = zone->m_position[0] * 256 + EncounterZoneInset + i;
                int py = zone->m_position[1] * 256 + EncounterZoneInset + j;
                float inside = 1.0f - record.shapeDistance(Fixed(px), Fixed(py));
                if (0.0f >= inside)
                    inside = 0.0f;
                else
                    inside = inside * inside;
                if (rand() / float(RAND_MAX) > inside * 0.75f)
                    continue;
                Field *column = getField(px, py, zone);
                if (!column)
                    continue;
                int z = column->m_groundZ;
                while (getBlock(px, py, z, zone).isSolid())
                    z++;
                places.push_back(plasma::Vector<3, Fixed>(Fixed(px) - Fixed(-0.5), Fixed(py) - Fixed(-0.5), Fixed(z)));
            }
        }
        populateRecord(zone, &record, places, 5);
    }
    // A record of kind 9 keeps one creature at its centre.
    if (record.kind == Region::Record::SceneryCave) {
        int cx = (int)record.center[0];
        int cy = (int)record.center[1];
        if (plasma::Vector<2, int>(cx / 256, cy / 256) == zone->m_position) {
            Spawn *keeper = new Spawn;
            keeper->position[0] = record.center[0];
            keeper->position[1] = record.center[1];
            keeper->position[2] = Fixed(getField((int)keeper->position[0], (int)keeper->position[1], zone)->m_baseZ);
            keeper->hostilityType = HostilityEnemy;
            keeper->race = RaceSeaCrab;
            keeper->level = record.level;
            keeper->rarity = (unsigned char)record.rarity;
            zone->m_spawns.push_back(keeper);
        }
    }
    // The region's populated cells by distance from this zone, nearest first; nothing reads the list
    // after the sort.
    std::vector<CellDistance> nearby;
    for (int i = 0; i < 64; i++) {
        for (int j = 0; j < 64; j++) {
            if (!region->m_cells[i * 64 + j].kind)
                continue;
            plasma::Vector<2, int> cell(regionX * ZonesPerRegion + i, regionY * ZonesPerRegion + j);
            nearby.push_back(CellDistance(cell, (cell - plasma::Vector<2, int>(x, y)).squaredLength()));
        }
    }
    std::sort(nearby.begin(), nearby.end(),
              [](const CellDistance &a, const CellDistance &b) { return a.distanceSquared < b.distanceSquared; });
    // Keep the original vector indices (including saved deaths and quest occupants)
    // when a completed Crown street occupies an old wilderness spawn.
    const std::size_t firstWildernessSpawn=zone->m_spawns.size();
    // Wild creatures and their groups, at most one per ninth of the zone.
    for (int gi = 0; gi < WildCreatureGridWidth; gi++) {
        for (int gj = 0; gj < WildCreatureGridHeight; gj++) {
            if (rand() % 4 == 0)
                continue;
            int px = baseX + WildGroupGridInset + gi * WildGroupGridStep + rand() % WildGroupGridJitterRange;
            int py = baseY + WildGroupGridInset + gj * WildGroupGridStep + rand() % WildGroupGridJitterRange;
            if (record.kind != Region::Record::SceneryNone && record.kind != Region::Record::SceneryPortal) {
                float inside = 1.0f - record.shapeDistance(Fixed(px), Fixed(py));
                if (inside > 0.0f && inside * inside > 0.3f)
                    continue;
            }
            float temperature = terrainTemperature(px, py, zone);
            if (temperature < 0.2f && rand() % WildGroupColdRejectionDenominator == 0)
                continue;
            float humidity = terrainHumidity(px, py, zone);
            if (humidity < 0.2f && rand() % 4 == 0)
                continue;
            bool crowded = false;
            for (std::list<plasma::Vector<3, Fixed>>::iterator it = structures.begin(); it != structures.end(); ++it) {
                float dx = (float)(Fixed(px) - (*it)[0]);
                float dy = (float)(Fixed(py) - (*it)[1]);
                if (dx * dx + dy * dy < 400.0f) {
                    crowded = true;
                    break;
                }
            }
            if (crowded)
                continue;
            int z = getField(px, py, zone)->m_groundZ;
            while (getBlock(px, py, z, zone).isSolid())
                z++;
            int ground = getBlock(px, py, z - 1, zone).type & BlockTypeMask;
            if (recordInfluence(px, py) > 0.0f)
                continue;
            if (roadDistance(px, py, zone) < 1.0f)
                continue;
            const bool aquatic=getBlock(px,py,z,zone).blockType()==BlockWater;
            if (compactTerrain && z<0 && (!aquatic || getBlock(px,py,z+1,zone).blockType()!=BlockWater)) continue;
            Spawn *leader = new Spawn;
            leader->position = plasma::Vector<3, Fixed>(Fixed(px) + Fixed(0.5f), Fixed(py) + Fixed(0.5f), Fixed(z));
            leader->rotation = rand() * 360.0f / float(RAND_MAX);
            leader->level = 1;
            leader->race = randomCreatureRace(px,py,z,false,zone);
            if (ground == BlockRock) {
                leader->race = rand() % 2 != 0 ? RaceFireScrub : RaceThornTree;
                leader->hostilityType = HostilityAttackableObject;
                zone->m_spawns.push_back(leader);
                continue;
            }
            if (z >= 0) {
                if (ground == BlockGrass || ground == BlockGround || ground == BlockSand) {
                    if (rand() % HarvestablePlantChanceDenominator != 0 && temperature > 0.8f && humidity < 0.1f) {
                        switch (rand() % 2) {
                        case 0:
                            leader->race = RaceScrub;
                            break;
                        case 1:
                            leader->race = RaceCactus;
                            break;
                        }
                        leader->hostilityType = HostilityAttackableObject;
                        zone->m_spawns.push_back(leader);
                        continue;
                    }
                    if (ground == BlockGrass && rand() % 3 != 0 && terrainHumidity(px, py, zone) > 0.1f) {
                        switch (rand() % 4) {
                        case 1:
                            leader->race = RaceCottonPlant;
                            break;
                        case 2:
                            leader->race = RaceGinseng;
                            break;
                        case 3:
                            leader->race = RaceCobwebScrub;
                            break;
                        default:
                            leader->race = RaceBush;
                            break;
                        }
                        leader->multipliers.hp = 25.0f;
                        leader->hostilityType = HostilityAttackableObject;
                        zone->m_spawns.push_back(leader);
                        continue;
                    }
                } else if (ground == BlockSnow && rand() % HarvestablePlantKindChoiceCount == 0) {
                    switch (rand() % 4) {
                    case 1:
                        leader->race = RaceCottonPlant;
                        break;
                    case 2:
                        leader->race = RaceCobwebScrub;
                        break;
                    case 3:
                        leader->race = RaceSnowBerryBush;
                        break;
                    default:
                        leader->race = RaceSnowBush;
                        break;
                    }
                    leader->multipliers.hp = 25.0f;
                    leader->hostilityType = HostilityAttackableObject;
                    zone->m_spawns.push_back(leader);
                    continue;
                }
            }
            if (leader->hostilityType == HostilityEnemy &&
                !(leader->appearance.appearanceFlags & (1 << AppearanceFlagMissionLevel)) && rand() % 100 == 0)
                leader->appearance.appearanceFlags |= (1 << AppearanceFlagTinted);
            Region::Record *square = getRecord((int)leader->position[0] / 256 / ZonesPerSceneryRecord,
                                               (int)leader->position[1] / 256 / ZonesPerSceneryRecord);
            if (leader->hostilityType != HostilityAttackableObject) {
                int minimum;
                int maximum;
                raceLevelRange(leader->race, minimum, maximum);
                leader->level = wollay::encounterLevel(m_generationSeed, (int)leader->position[0],
                                                       (int)leader->position[1], rand(),m_compactSettlements,m_livingGeography);
                leader->level = farmAnimalLevel(leader->race, leader->level, m_livingGeography);
                if (square && square->kind) {
                    float inside = 1.0f - square->shapeDistance(leader->position[0], leader->position[1]);
                    if (inside > 0.0f && inside * inside > 0.0f)
                        leader->rarity = (unsigned char)square->rarity;
                }
            }
            if (leader->hostilityType == HostilityEnemy) {
                // Active from 6:00 to 24:00 (milliseconds of the day).
                leader->activeFrom = 21600000;
                leader->activeUntil = 86400000;
            }
            zone->m_spawns.push_back(leader);
            int minimum;
            int maximum;
            raceGroupSizeRange(leader->race, minimum, maximum);
            int followers = rand() % (maximum - minimum + 1) + minimum - 1;
            for (int i = 0; i < followers; i++) {
                Spawn *follower = new Spawn;
                follower->hostilityType = HostilityEnemy;
                float angle = (float)(i * 6.283185307179586 / followers);
                plasma::Vector<3, Fixed> offset(Fixed(cos(angle) * 8.0f), Fixed(sin(angle) * 8.0f),
                                                Fixed((long long)0));
                follower->position = leader->position + offset;
                if(compactTerrain && aquatic && getBlock(follower->position[0],follower->position[1],follower->position[2],zone).blockType()!=BlockWater) {
                    delete follower;
                    continue;
                }
                follower->race = randomRaceVariant((int)follower->position[0], (int)follower->position[1],
                                                   (int)follower->position[2], leader->race);
                follower->appearance.appearanceFlags &= ~(1 << AppearanceFlagTinted);
                if (follower->hostilityType != HostilityAttackableObject) {
                    raceLevelRange(follower->race, minimum, maximum);
                    follower->level = wollay::encounterLevel(m_generationSeed, (int)follower->position[0],
                                                             (int)follower->position[1], rand(),m_compactSettlements,m_livingGeography);
                    follower->level = farmAnimalLevel(follower->race, follower->level, m_livingGeography);
                    follower->rarity = leader->rarity;
                }
                follower->rotation = rand() * 360.0f / float(RAND_MAX);
                zone->m_spawns.push_back(follower);
            }
        }
    }
    // 2.2.9, revision 7: Alpha turns two grass cells in three into a harvestable bush, cotton,
    // ginseng or cobweb plant, so the open meadow (all grass) kept about two wild groups a zone
    // against one zone-wide humanoid band. Every other such plant cell (seeded by its place)
    // holds a wild group of the country instead: one draw of World::randomCreatureRace and its
    // Alpha group size, appended at the end of the wilderness range (notes229/ambushes.md).
    if (m_livingGeography && m_marketTerritories >= 7 && shownWorld()) {
        const std::size_t gridEnd = zone->m_spawns.size();
        for (std::size_t i = firstWildernessSpawn; i < gridEnd; ++i) {
            Spawn *plant = zone->m_spawns[i];
            const int kind = plant->race;
            if (plant->hostilityType != HostilityAttackableObject ||
                (kind != RaceBush && kind != RaceCottonPlant && kind != RaceGinseng && kind != RaceCobwebScrub))
                continue;
            const int px = int(plant->position[0]), py = int(plant->position[1]), pz = int(plant->position[2]);
            const unsigned key = wollay::landHash(unsigned(m_generationSeed) ^ 0x77696c64u, px, py);
            if (key % 4u) continue;
            plant->race = randomCreatureRace(px, py, pz, false, zone);
            plant->hostilityType = HostilityEnemy;
            plant->multipliers = Spawn().multipliers;
            plant->level = farmAnimalLevel(plant->race, wollay::encounterLevel(m_generationSeed, px, py, key >> 3,
                                           m_compactSettlements, m_livingGeography), m_livingGeography);
            if (record.kind && record.shapeDistance(plant->position[0], plant->position[1]) < 1.0f)
                plant->rarity = (unsigned char)record.rarity;
            plant->activeFrom = 21600000;
            plant->activeUntil = 86400000;
            int minimum, maximum;
            raceGroupSizeRange(plant->race, minimum, maximum);
            const int followers = int((key >> 7) % unsigned(maximum - minimum + 1)) + minimum - 1;
            for (int f = 0; f < followers; ++f) {
                Spawn *follower = new Spawn;
                const float angle = float(f) * 6.2831853f / float(followers) + float(key % 360) * .0174533f;
                follower->position = plant->position + plasma::Vector<3, Fixed>(Fixed(std::cos(angle) * 6.0f),
                                                                                Fixed(std::sin(angle) * 6.0f), Fixed(0));
                follower->race = plant->race;
                follower->level = plant->level;
                follower->rarity = plant->rarity;
                follower->activeFrom = plant->activeFrom;
                follower->activeUntil = plant->activeUntil;
                follower->rotation = float((key >> (11 + f)) % 360u);
                zone->m_spawns.push_back(follower);
            }
        }
        // Day and night (NightRoster.h): the day's fighters keep 5:00-20:00; the night's own
        // groups follow in six appended slots (2.2.11; four before), half at dusk and half in the
        // small hours, 2-4 levels above the country, each led by its first member.
        for (std::size_t i = firstWildernessSpawn; i < zone->m_spawns.size(); ++i) {
            Spawn *wild = zone->m_spawns[i];
            if (wild->hostilityType == HostilityEnemy && !night::peaceful(wild->race) &&
                wild->activeFrom == 21600000 && wild->activeUntil == 86400000) {
                wild->activeFrom = night::DayFrom;
                wild->activeUntil = night::DayUntil;
            }
        }
        for (int slot = 0; slot < night::NightSlots; ++slot) {
            const unsigned key = wollay::landHash(unsigned(m_generationSeed) ^ 0x6e696768u, x * 8 + slot, y);
            const int px = baseX + 24 + int(key % 208u), py = baseY + 24 + int((key >> 8) % 208u);
            const auto dropped = [&](const char *why) {
                if (night::tracing()) night::trace("gen\t%d\t%d\t%d\t%s\t\t\t\t\t%d\t%d", x, y, slot, why, px, py);
            };
            if (record.kind != Region::Record::SceneryNone && record.kind != Region::Record::SceneryPortal) {
                const float inside = 1.0f - record.shapeDistance(Fixed(px), Fixed(py));
                if (inside > 0.0f && inside * inside > 0.3f) { dropped("record"); continue; }
            }
            if (recordInfluence(px, py) > 0.0f) { dropped("town"); continue; }
            Field *column = getField(px, py, zone);
            if (!column) { dropped("field"); continue; }
            int pz = column->m_groundZ;
            while (getBlock(px, py, pz, zone).isSolid()) pz++;
            const int floor = getBlock(px, py, pz - 1, zone).blockType();
            if (getBlock(px, py, pz, zone).blockType() == BlockWater || (compactTerrain && pz < 0)) { dropped("water"); continue; }
            if (floor != BlockGrass && floor != BlockGround && floor != BlockSand && floor != BlockSnow && floor != BlockRock) {
                dropped("floor");
                continue;
            }
            const bool starter = bands::starterSafe(px, py);
            // 2.2.11: in the starter meadow the odd slots hold a gentle hostile row, held back
            // while a traveler below level 3 is near (WorldUpdate.cpp); the even ones owls and moths.
            const bool starterRow = starter && slot % 2 == 1;
            const night::Country country = starter ? (starterRow ? night::StarterNight : night::Starter) :
                night::countryOf(wollay::landAt(m_generationSeed, px, py, m_compactSettlements, m_livingGeography).biome,
                                 terrainTemperature(px, py, zone), terrainHumidity(px, py, zone), column->firelands);
            int members = 1;
            const night::Pick kind = night::pick(country, key >> 5, members);
            const bool gentle = night::peaceful(kind.race);
            const int level = wollay::encounterLevel(m_generationSeed, px, py, key >> 3, m_compactSettlements,
                                                     m_livingGeography) + night::levelOffset(key, starterRow, gentle);
            const bool dusk = slot % 2 == 0;
            if (night::tracing())
                night::trace("gen\t%d\t%d\t%d\tplaced\t%d\t%d\t%d\t%s\t%d\t%d\t%d", x, y, slot, kind.race, members,
                             (std::max)(1, level), dusk ? "dusk" : "deep", px, py, pz);
            for (int m = 0; m < members; ++m) {
                Spawn *walker = new Spawn;
                const float angle = float(m) * 6.2831853f / float(members) + float(key % 360u) * .0174533f;
                const float reach = m ? 5.0f : 0.0f;
                walker->position = plasma::Vector<3, Fixed>(Fixed(px) + Fixed(0.5f) + Fixed(std::cos(angle) * reach),
                                                            Fixed(py) + Fixed(0.5f) + Fixed(std::sin(angle) * reach), Fixed(pz));
                walker->race = kind.race;
                walker->level = (std::max)(1, level);
                walker->rotation = float((key >> (9 + m)) % 360u);
                walker->activeFrom = dusk ? night::DuskFrom : night::DeepFrom;
                walker->activeUntil = dusk ? night::DuskUntil : night::DeepUntil;
                walker->questZone = plasma::Vector<3, int>(x, y, night::Tag | slot | (m == 0 ? night::LeaderBit : 0) |
                                                                 (starterRow ? night::StarterHostileBit : 0));
                if (record.kind && record.shapeDistance(walker->position[0], walker->position[1]) < 1.0f)
                    walker->rarity = (unsigned char)record.rarity;
                zone->m_spawns.push_back(walker);
            }
        }
    }
    if (m_livingGeography) {
        for (std::size_t i=firstWildernessSpawn;i<zone->m_spawns.size();++i) {
            Spawn *spawn=zone->m_spawns[i];
            const int wx=int(spawn->position[0]),wy=int(spawn->position[1]);
            // This range contains only the native surface wilderness groups created above.
            // Native strongholds, mine wildlife, named shopkeepers and event parties own
            // separate slots. Keep this slot (and saved respawn timers) in the same order.
            const bool inTown=townRecord && roadTown.compact && spawn->hostilityType==HostilityEnemy &&
                              wollay::inhabitedApproach(roadTown,freightYard,wx,wy);
            const bool atCouncil=nearPilgrim && spawn->hostilityType==HostilityEnemy && wollay::pilgrimYard(pilgrimPlan,wx,wy);
            if(inTown || atCouncil || wollay::crownCivicGround(wx,wy))
                spawn->spawnRadius=0.f;
        }
    }
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenSpawns);
    // Decoration of the surface blocks: lamps beside paved paths, reeds on wet ground, water plants,
    // plants on the grass, sand, snow and underwater ground, and materials lying on grass and snow.
    for (int bx = baseX; bx < baseX + 256; bx++) {
        for (int by = baseY; by < baseY + 256; by++) {
            Field *column = getField(bx, by, zone);
            for (int i = 0; i < column->size(); i++) {
                if (i < column->size() - 1 && column->getMutableBlock(i + 1).isSolid())
                    continue;
                int type = column->getMutableBlock(i).blockType();
                int above = column->getMutableBlock(i + 1).blockType();
                int z = column->getBaseZ() + i + 1;
                if (above == BlockAir && type == BlockRoad) {
                    if(compactTerrain && paved[bx-baseX+(by-baseY)*256]>.2f) continue;
                    // A street lamp on some paved columns near a record's centre, where seven blocks above are free.
                    if (recordInfluence(bx, by) <= 0.75f ||
                        (by * RoadLampLatticeYPhase + bx) % RoadLampLatticeModulus != 0 ||
                        rand() % RoadLampChanceDenominator != 0)
                        continue;
                    bool blocked = false;
                    for (int k = 0; k < 7; k++) {
                        if (getBlock(bx, by, z + k, zone).isSolid()) {
                            blocked = true;
                            break;
                        }
                    }
                    if (blocked)
                        continue;
                    Zone::Object lamp;
                    if (terrainTemperature(bx, by, zone) > 0.8f) {
                        lamp.type = StaticObjectFireStreetLight;
                        lamp.size = plasma::Vector<3, float>(1.0f, 1.0f, 8.0f);
                    } else {
                        lamp.type = StaticObjectStreetLight;
                        lamp.size = plasma::Vector<3, float>(2.0f, 2.0f, 8.0f);
                    }
                    lamp.position = plasma::Vector<3, Fixed>(bx, by, z);
                    lamp.rotation = rand() % 4;
                    zone->m_objects.push_back(lamp);
                } else if (above == BlockAir && type == BlockWet) {
                    // Reeds on wet ground.
                    if (terrainTemperature(bx, by, zone) <= 0.2f)
                        // Surface decoration noise channels, thresholds and probability denominators.
                        continue;
                    if (fabs(noise(bx * 0.05f + 9843.0f, by * 0.05f + 8437.0f)) <= 0.5f || rand() % 8 != 0)
                        continue;
                    Zone::Plant reed;
                    reed.position[0] = Fixed(bx) + 0.5;
                    reed.position[1] = Fixed(by) + 0.5;
                    reed.position[2] = z;
                    reed.scale = 0.09f;
                    reed.rotation = rand() * 360.0f / float(RAND_MAX);
                    reed.type = PlantReed;
                    reed.flags = (1 << PlantFlagSway);
                    // Keep the native random draws for later scenery and spawns.
                    // Living worlds grow these plants from the finished shore below.
                    if(!m_livingGeography)zone->m_plants.push_back(reed);
                } else if (above == BlockAir && type == BlockWater) {
                    // Plants floating on the water surface above ground.
                    if (terrainTemperature(bx, by, zone) <= 0.2f || z <= 0)
                        continue;
                    if (fabs(noise(bx * 0.05f + 24234.0f, by * 0.05f + 53565.0f)) <= 0.7f || rand() % 10 != 0)
                        continue;
                    Zone::Plant lily;
                    lily.position[0] = Fixed(bx) + 0.5;
                    lily.position[1] = Fixed(by) + 0.5;
                    lily.position[2] = Fixed(z) - 0.1;
                    lily.scale = 0.09f;
                    lily.rotation = rand() * 360.0f / float(RAND_MAX);
                    lily.type = rand() % 2 + PlantWaterLily01;
                    if(!m_livingGeography)zone->m_plants.push_back(lily);
                } else if (type == BlockGrass || type == BlockSand || type == BlockRock || type == BlockSnow) {
                    if (fabs(noise(bx * 0.05f + 9843.0f, by * 0.05f + 8437.0f)) <= 0.6f || rand() % 8 != 0)
                        continue;
                    if (z > 0) {
                        if (type == BlockRock) {
                            Zone::Plant plant;
                            plant.position[0] = Fixed(bx) + 0.5;
                            plant.position[1] = Fixed(by) + 0.5;
                            plant.position[2] = z;
                            plant.rotation = (float)(rand() % 4 * 90);
                            // Surface decoration noise channels, thresholds and probability denominators.
                            plant.scale = 0.075f;
                            plant.type = noise(bx * 0.01 + 9843.0, by * 0.01 + 8437.0) > 0.0f ? int(PlantLavaGrass)
                                                                                              : int(PlantThornPlant);
                            if (plant.type == PlantLavaGrass)
                                plant.flags |= (1 << PlantFlagSway);
                            else if (plant.type == PlantThornPlant)
                                plant.scale = (float)(rand() * 0.02 / double(RAND_MAX) + 0.03);
                            zone->m_plants.push_back(plant);
                            continue;
                        }
                        if (type != BlockSnow) {
                            if (terrainTemperature(bx, by, zone) > 0.75f) {
                                if (terrainHumidity(bx, by, zone) > 0.25f) {
                                    Zone::Plant plant;
                                    plant.position[0] = Fixed(bx) + 0.5;
                                    plant.position[1] = Fixed(by) + 0.5;
                                    plant.position[2] = z;
                                    plant.rotation = rand() * 360.0f / float(RAND_MAX);
                                    plant.scale = 0.075f;
                                    if (noise(bx * 0.01 + 9843.0, by * 0.01 + 8437.0) > 0.0f)
                                        plant.type = noise(bx * 0.01f + 34234.0f, by * 0.01f + 234234.0f) > 0.0f
                                                         ? int(PlantGrass3)
                                                         : int(PlantGrass2);
                                    else
                                        plant.type = noise(bx * 0.01 + 34234.0, by * 0.01 + 234234.0) > 0.5f
                                                         ? int(PlantEchinacea2)
                                                         : int(PlantLeaf);
                                    if (plant.type == PlantGrass || plant.type == PlantGrass2)
                                        plant.flags |= (1 << PlantFlagSway);
                                    if (plant.type == PlantEchinacea2) {
                                        plant.flags |= (1 << PlantFlagSway);
                                        plant.scale = rand() * 0.05f / float(RAND_MAX) + 0.05f;
                                    }
                                    if (plant.type == PlantLeaf) {
                                        plant.flags |= (1 << PlantFlagSway);
                                        plant.scale = rand() * 0.02f / float(RAND_MAX) + 0.1f;
                                    }
                                    if (type == BlockGrass || plant.type == PlantGrass || plant.type == PlantGrass2)
                                        // Surface decoration noise channels, thresholds and probability denominators.
                                        zone->m_plants.push_back(plant);
                                } else if (rand() % 100 == 0) {
                                    Zone::Plant plant;
                                    plant.position[0] = Fixed(bx) + 0.5;
                                    plant.position[1] = Fixed(by) + 0.5;
                                    plant.position[2] = z;
                                    plant.scale = 0.075f;
                                    plant.rotation = (float)(rand() % 4 * 90);
                                    plant.type = rand() % 2 ? int(PlantDesertFlower01) : int(PlantDesertFlower02);
                                    zone->m_plants.push_back(plant);
                                }
                            } else {
                                Zone::Plant plant;
                                plant.position[0] = Fixed(bx) + 0.5;
                                plant.position[1] = Fixed(by) + 0.5;
                                plant.position[2] = z;
                                plant.rotation = (float)(rand() % 4 * 90);
                                plant.scale = 0.075f;
                                if (terrainHumidity(bx, by, zone) > 0.5f) {
                                    if (noise(bx * 0.01 + 9843.0, by * 0.01 + 8437.0) > 0.0f)
                                        plant.type = noise(bx * 0.01f + 34234.0f, by * 0.01f + 234234.0f) > 0.0f
                                                         ? int(PlantLeaf)
                                                         : int(PlantGrass3);
                                    else
                                        plant.type = noise(bx * 0.01 + 34234.0, by * 0.01 + 234234.0) > 0.0f
                                                         ? int(PlantFlowers2)
                                                         : int(PlantFlowers);
                                } else {
                                    if (noise(bx * 0.01 + 9843.0, by * 0.01 + 8437.0) > 0.0f)
                                        plant.type = noise(bx * 0.01f + 34234.0f, by * 0.01f + 234234.0f) > 0.0f
                                                         ? int(PlantGrass)
                                                         : int(PlantGrass2);
                                    else
                                        plant.type = noise(bx * 0.01 + 34234.0, by * 0.01 + 234234.0) > 0.0f
                                                         ? int(PlantFlowers2)
                                                         : int(PlantFlowers);
                                }
                                if (plant.type == PlantGrass || plant.type == PlantGrass2 ||
                                    plant.type == PlantGrass3 || plant.type == PlantLeaf) {
                                    plant.flags |= (1 << PlantFlagSway);
                                    if (plant.type == PlantLeaf)
                                        plant.scale = rand() * 0.02f / float(RAND_MAX) + 0.1f;
                                }
                                if (type == BlockGrass || plant.type == PlantGrass || plant.type == PlantGrass2 ||
                                    plant.type == PlantGrass3)
                                    zone->m_plants.push_back(plant);
                            }
                        }
                        // Materials to pick up: mushrooms and heartflowers on grass, frozen heartflowers on snow. Surface
                        // decoration noise channels, thresholds and probability denominators.
                        if (type == BlockGrass) {
                            if (rand() % 150 != 0)
                                continue;
                            Zone::ZoneItem flower;
                            flower.item.category = ItemCategoryMaterial;
                            flower.position[0] = Fixed(bx) + 0.5;
                            flower.position[1] = Fixed(by) + 0.5;
                            flower.position[2] = z;
                            flower.rotation = rand() / float(RAND_MAX) * 360.0f;
                            switch (rand() % 2) {
                            case 0:
                                flower.item.id = MaterialItemMushroom;
                                break;
                            case 1:
                                flower.item.id = MaterialItemHeartflower;
                                flower.scale = 0.1f;
                                break;
                            }
                            flower.item.level = 1;
                            flower.flags = (1 << ZoneItemFlagGeneratedMaterial);
                            zone->m_items.push_back(flower);
                        } else if (type == BlockSnow) {
                            if (rand() % 300 != 0)
                                continue;
                            Zone::ZoneItem flower;
                            flower.item.category = ItemCategoryMaterial;
                            flower.position[0] = Fixed(bx) + 0.5;
                            flower.position[1] = Fixed(by) + 0.5;
                            flower.position[2] = z;
                            flower.rotation = rand() / float(RAND_MAX) * 360.0f;
                            switch (rand() % 2) {
                            case 0:
                            case 1:
                                flower.item.id = MaterialItemFrozenHeartflower;
                                flower.scale = 0.1f;
                                break;
                            }
                            flower.item.level = 1;
                            flower.flags = (1 << ZoneItemFlagGeneratedMaterial);
                            zone->m_items.push_back(flower);
                        }
                    } else if (z < -UnderwaterDecorationDepthLimit) {
                        // Plants on the ground deep under water.
                        Zone::Plant plant;
                        plant.position[0] = Fixed(bx) + 0.5;
                        plant.position[1] = Fixed(by) + 0.5;
                        plant.position[2] = z;
                        plant.rotation = (float)(rand() % 4 * 90);
                        plant.scale = 0.1f;
                        if (noise(bx * 0.01 + 9843.0, by * 0.01 + 8437.0) > 0.0f)
                            plant.type = rand() % 2 + PlantUnderwaterPlant;
                        else
                            plant.type = PlantAlga;
                        if (plant.type == PlantUnderwaterPlant) {
                            plant.scale = 0.075f;
                            plant.flags |= (1 << PlantFlagSway);
                        } else if (plant.type == PlantAlga) {
                            plant.scale = 0.1f;
                            plant.flags |= (1 << PlantFlagSway);
                        }
                        plant.scale *= rand() / float(RAND_MAX) + 1.0f;
                        zone->m_plants.push_back(plant);
                    }
                }
            }
        }
    }

    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenDecoration);
    // All native random placement is done. Preserve the original positions
    // and save slots of the fauna; road and building footprints take priority.
    for(const auto &reach:riverReaches) {
        bool reserved=false;
        for(const auto &r:zone->m_builtParcels) {
            if(reach.x>=r[0]-1 && reach.x<=r[2]+1 && reach.y>=r[1]-1 && reach.y<=r[3]+1) {
                reserved=true;break;
            }
        }
        if(!reserved)shore_banks::drainShelf(*this,*zone,reach);
    }
    if(compactTerrain) {
        zone->m_plants.remove_if([&](const Zone::Plant &plant) {
            return (plant.type<PlantInnSign || plant.type==PlantLiana || plant.type>=PlantLeafEmitter) && obstructsRoad(int(plant.position[0]),int(plant.position[1]),1,1);
        });
    }
    roads::ParcelRoads publicWays;
    if(m_livingGeography && compactTerrain) {
        std::vector<wollay::StreetParcel> parcels;
        for(const auto &r:zone->m_builtParcels)parcels.push_back({r[0],r[1],r[2],r[3]});
        if(atTown && m_hasMarketWard) {
            const auto low=wollay::wardLocal(roadTown,baseX,baseY);
            const auto claim=[&](const wollay::StreetParcel &r){
                if(r.left<=baseX+259 && r.right>=baseX-4 && r.bottom<=baseY+259 && r.top>=baseY-4)parcels.push_back(r);
            };
            for(const auto &h:wollay::wardBuildings(roadTown))
                claim(wollay::streetParcel(roadTown,h.u-h.halfU-1,h.v-h.halfV-1,h.u+h.halfU+1,h.v+h.halfV+1));
            wollay::frontageSeats(roadTown,low,6,[&](const wollay::FrontageSeat &s){wollay::protectFrontage(parcels,roadTown,s);});
            // 2.2.9: a revision-7 town's guild hall is 32 x 22 (WollayLands.h guildHall*).
            if(roadTown.revision>=7)claim(wollay::streetParcel(roadTown,wollay::townGuildU-22,wollay::townGuildV+wollay::guildHallSouth-1,-5,wollay::townGuildV+9));
            else claim(wollay::streetParcel(roadTown,wollay::townGuildU-10,wollay::townGuildV-9,-5,wollay::townGuildV+9));
            // This tower stands at the center of four public avenues. Mark the building,
            // not the entire square, so five-block pilings need no miles of detour.
            claim(wollay::streetParcel(roadTown,-12,-11,12,11));
            if(wollay::startingCapital(roadTown)) {
                const int x=wollay::homeX(roadTown),y=wollay::homeY(roadTown);
                claim({x-16,y-14,x+16,y+14});
            }
        }
        const bool royalEstate=m_hasMarketWard && shownWorld() && wollay::crownZone(pilgrimPlan,baseX,baseY);
        if((royalEstate || freightYard.active) && (!cartRoad.empty() || !parcels.empty())) {
            // Include a halo so both halves of a building that straddles a zone agree
            // where the road leaves that boundary. A row span is cheaper than a parcel
            // per column and keeps the real footprint of a porch, eave or cargo scale.
            for(int y=baseY-4;y<baseY+260;++y) {
                int start=-1;
                for(int x=baseX-4;x<=baseX+260;++x) {
                    bool built=false;
                    if(x<baseX+260) {
                        if(royalEstate) {
                            const auto c=wollay::crownColumn(pilgrimPlan,x,y);
                            built=c.house || c.ruin || c.awning || c.coveredBerth || c.rearCourt;
                        }
                        if(freightYard.active) {
                            int u=freightYard.turn?y-freightYard.tableY:x-freightYard.tableX;
                            int v=freightYard.turn?x-freightYard.tableX:y-freightYard.tableY;
                            built|=std::abs(u)<=(freightYard.city?9:6) && v>=-4 && v<=12;
                        }
                    }
                    if(built && start<0)start=x;
                    if(!built && start>=0){parcels.push_back({start,y,x-1,y});start=-1;}
                }
            }
        }
        if(!parcels.empty()) {
            std::vector<short> grade(256*256,roads::ParcelRoads::None);
            const bool royal=wollay::crownZone(pilgrimPlan,baseX,baseY);
            for(int i=0;i<256*256;++i) {
                const int x=baseX+i%256,y=baseY+i/256;
                if(!paved.empty() && paved[i]>=0)grade[i]=short(terrainHeight(x,y,zone));
                if(!approachFloors.empty() && approachFloors[i]>=0)grade[i]=short(approachFloors[i]);
                if(!cartRoad.empty() && cartRoad[i].distance<=0)grade[i]=cartRoad[i].grade;
                if(atTown) {
                    const auto c=wollay::streetAt(roadTown,x,y);
                    if(c.within && (c.road || c.crossing) && !wollay::townPublicPlot(c.u,c.v) && !wollay::civicHallPlot(roadTown,c.u,c.v))
                        grade[i]=short(wollay::townPublicFloor(roadTown,int(record.height))+(c.crossing?wollay::bridgeLift(c):wollay::terraceAt(roadTown,c.u,c.v)));
                }
                if(royal) {
                    const auto c=wollay::crownColumn(pilgrimPlan,x,y);
                    if(!c.house && !c.ruin && !c.outerWall && (c.ground==wollay::RoadSurface::Track || c.ground==wollay::RoadSurface::Paving || c.ground==wollay::RoadSurface::Setts))
                        grade[i]=short(wollay::crownTravelGrade(*this,pilgrimPlan,x,y));
                }
                if(nearPilgrim) {
                    const auto q=wollay::crownLocal(pilgrimPlan,x,y);
                    if(wollay::pilgrimWorks(pilgrimPlan,q.u,q.v) && wollay::pilgrimEdge(pilgrimPlan,q)==0 && q.v>=3 && q.v<=9)
                        grade[i]=short(wollay::pilgrimFloor(pilgrimPlan,x,y));
                }
            }
            publicWays=roads::divertStreets(baseX,baseY,grade,parcels);
            zone->m_roadProtected=std::move(publicWays.protectedColumns);
        }
        zone->m_builtParcels.clear();
    }
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenCompact);
    if (atTown) {
        using Color = plasma::Vector<3,unsigned char>;
        for (int by=0; by<256; ++by) for (int bx=0; bx<256; ++bx) {
            const int floor=approachFloors[bx+by*256];
            if (floor<0 || zone->roadParcel(baseX+bx,baseY+by)) continue;
            const int wx=baseX+bx, wy=baseY+by;
            Field &field=zone->m_fields[bx+by*256];
            int top=field.m_baseZ+field.m_size-1;
            for (int z=top; z>floor; --z) setBlock(wx,wy,z,airCube,zone);
            int bed=(std::min)(top,floor-1);
            while (bed>=field.m_baseZ && !getBlock(wx,wy,bed,zone).isSolid()) --bed;
            bool water=false;
            for(int z=bed+1;z<=floor && !water;++z) {
                const int type=getBlock(wx,wy,z,zone).blockType();
                water=type==BlockWater || type==BlockWet;
            }
            // Revision 7: the approach spans any water below it instead of filling it.
            const bool span=water && bed<floor-(signedRoads?1:3);
            // Stone abutments when the grade meets the bank. Timber spans leave
            // water flowing between full-height trestles instead of damming it.
            if (!span || wx%9==0 || wy%9==0)
                for (int z=bed+1; z<floor; ++z)
                    setBlock(wx,wy,z,Block(span?Color(100,78,56):Color(137,119,91),span?BlockBuilding:BlockGround),zone);
            const int shade=int(wollay::landHash(roadTown.key,wx/2,wy/2)%10);
            const Color surface=span ? Color(128+(wx+wy)%3*4,100,70) :
                                       Color(164+shade,150+shade,123+shade);
            setBlock(wx,wy,floor,Block(surface,BlockRoad),zone);
        }
    }
    // 2.2.9 (the player, FEEDBACK 55: "The guild ... spawned inside of a bridge ... The building got
    // cut into stripes"): inside a revision 7 town's own outline only its streets, square and
    // crossings carry a road. A cart road, quay road, bridge or later diversion never carves
    // the town's lots, yards or halls (the guild hall is built after the carve; the diversion
    // pass below ran after it and cut every column without a fixed roof, its span posts
    // standing on every eighth row).
    auto townInterior=[&](int wx,int wy)->bool {
        if(!signedRoads || !atTown || !wollay::organic::active(roadTown)) return false;
        const auto c=wollay::streetAt(roadTown,wx,wy);
        // 2.2.9: the guild hall stands on public ground (townPublicPlot marks it plaza), so it is
        // kept out by its own box (WollayLands.h guildHallColumn, two blocks to spare).
        if(wollay::guildHallColumn(roadTown,c.u,c.v,2)) return true;
        if(c.road || c.plaza || c.crossing) return false;
        return wollay::organic::outside(roadTown,c.u,c.v)<0.f;
    };
    if(!cartRoad.empty()) {
        using Color=plasma::Vector<3,unsigned char>;
        // Revision 7 (2.2.8): the road takes its country's surface and its towns' rank, and
        // wears into the verge (RoadSurface.h). Older worlds keep the plain gravel below.
        const bool countrySurface=signedRoads;
        const unsigned surfaceSalt=unsigned(m_generationSeed)^0x524f4144u;
        // The natural top block of a column (the colour a road blends into), or false.
        auto naturalTop=[&](int wx,int wy,const Field &f,int &z,Block &out) {
            for(z=f.m_baseZ+f.m_size-1;z>=f.m_baseZ && z>=f.m_baseZ+f.m_size-4;--z) {
                const auto &b=getBlock(wx,wy,z,zone);
                if(!b.isSolid()) { if(b.blockType()==BlockWater) return false; continue; }
                const int t=b.blockType();
                if(t==BlockBuilding && roadCut.natural(wx,wy,z,b)) {
                    out=Block(b.color,BlockRock);return true;
                }
                if(b.isInterior() || (t!=BlockGrass && t!=BlockSnow && t!=BlockSand && t!=BlockRock &&
                                      t!=BlockGround && t!=BlockWet)) return false;
                out=b;return true;
            }
            return false;
        };
        auto countryOf=[&](int wx,int wy,const Field &f,int top) {
            const int biome=wollay::landAt(m_generationSeed,wx,wy,m_compactSettlements,m_livingGeography).biome;
            return roadsurf::classify(top,f.temperature,f.humidity,f.firelands,biome);
        };
        for(int by=0;by<256;++by) for(int bx=0;bx<256;++bx) {
            const auto &lane=cartRoad[bx+by*256];
            if(lane.distance>0) {
                // The worn verge: a noisy band of soil, gravel and the odd stone that fades into the
                // natural ground; its inner edge is trodden down flush with the road (rev 7 only).
                if(!countrySurface || !seatedGround || !lane.verge || lane.bridge) continue;
                const int wx=baseX+bx,wy=baseY+by,grade=lane.grade;
                const float wobble=roadsurf::edgeWobble(wx,wy,surfaceSalt);
                const float band=roadsurf::vergeBand(lane.rank,lane.trail!=0)+wobble*.6f;
                if(lane.distance>band) continue;
                if(zone->roadParcel(wx,wy) || townInterior(wx,wy) || roads::standingBuilding(*this,*zone,wx,wy,grade,&roadCut))continue;
                auto &f=zone->m_fields[bx+by*256];
                int z;Block ground;
                if(!naturalTop(wx,wy,f,z,ground) || z<grade)continue;
                // Where the cartway cuts native stone, grade its shoulders outwards
                // one course at a time. A roof, river or constructed wall stays intact.
                const int slope=grade+int(std::floor(lane.distance+.45f));
                if(z>slope && roadCut.natural(wx,wy,z,getBlock(wx,wy,z,zone))) {
                    for(int h=z;h>slope;--h)setBlock(wx,wy,h,airCube,zone);
                    z=slope;
                } else if(z>grade+2)continue;
                const auto country=countryOf(wx,wy,f,ground.blockType());
                const float out=std::clamp(lane.distance/(std::max)(.5f,band),0.f,1.f);
                const Block worn(roadsurf::verge(country,lane.rank,out,wx,wy,surfaceSalt,ground.color,lane.trail!=0),ground.type);
                const bool flush=z==grade+1 && lane.distance<.6f+(wobble+1.f)*.55f &&
                                 !getBlock(wx,wy,z+1,zone).isSolid() && getBlock(wx,wy,z+1,zone).blockType()!=BlockWater;
                if(flush) { setBlock(wx,wy,z,airCube,zone); setBlock(wx,wy,grade,worn,zone); }
                else setBlock(wx,wy,z,worn,zone);
                continue;
            }
            const int wx=baseX+bx,wy=baseY+by,grade=lane.grade;
            if(zone->roadParcel(wx,wy) || townInterior(wx,wy) || roads::standingBuilding(*this,*zone,wx,wy,grade,&roadCut))continue;
            auto &f=zone->m_fields[bx+by*256];
            int top=f.m_baseZ+f.m_size-1,bed=(std::min)(top,grade-1);
            int naturalZ=0;Block natural;
            const bool hasNatural=countrySurface && !lane.bridge && naturalTop(wx,wy,f,naturalZ,natural);
            bool water=bed<0;
            while(bed>=f.m_baseZ) {
                const auto &block=getBlock(wx,wy,bed,zone);
                if(block.blockType()==BlockWater || block.blockType()==BlockWet) water=true;
                if(block.isSolid()) break;
                --bed;
            }
            if(lane.bridge && lane.deck!=roads::NoDeck) {
                // 2.2.9: the span is built by the civilization its road serves (OrdinaryRoads.h
                // spanStyle): a sagging rope bridge for hamlets and villages, a railed timber
                // trestle for a market town, stone arches for a city. Supports are spaced evenly
                // between the two abutments (spanAt/spanLength), every abutment stands on the
                // ground, every pier and bent reaches the bed, and the water runs on beneath.
                // The highest water under the grade (else the bed): no deck or beam goes below it.
                int surface=bed;
                for(int z=grade-1;z>bed;--z) {
                    const int type=getBlock(wx,wy,z,zone).blockType();
                    if(type==BlockWater || type==BlockWet) { surface=z; break; }
                }
                bridge::Column deck;
                deck.style=static_cast<bridge::Deck>(lane.deck);deck.length=lane.spanLength;deck.at=lane.spanAt;deck.sag=lane.sag;
                deck.rail=lane.distance>-1.f;deck.inner=lane.distance<-2.f && lane.distance>-3.f;
                deck.grade=grade;deck.bed=bed;deck.surface=surface;deck.top=top;
                deck.shade=int(wollay::landHash(m_generationSeed,wx/3,wy/3)%9)-4;deck.plankTone=(wx+wy)%4;
                bridge::column(deck,[&](int z,bridge::Kind kind,bridge::Rgb c) {
                    if(kind==bridge::Air) setBlock(wx,wy,z,airCube,zone);
                    else setBlock(wx,wy,z,Block(Color(c.r,c.g,c.b),kind==bridge::Deckway?BlockRoad:BlockBuilding),zone);
                });
                continue;
            }
            if(lane.bridge) {
                // Revision 7 bridge spans (RoadEngineer.inl): a timber trestle on bents every
                // 12 blocks, or stone arches on piers every 28, with rails on both sides.
                for(int z=top;z>grade;--z) setBlock(wx,wy,z,airCube,zone);
                const int shade=int(wollay::landHash(m_generationSeed,wx/3,wy/3)%9)-4;
                const bool rail=lane.distance>-1.f;
                const int mile=lane.mile;
                if(lane.bridge==2) {
                    const Color ashlar(146+shade,141+shade,131+shade),cap(171+shade,167+shade,155+shade);
                    const int p=mile%28,e=(std::min)(p,28-p);
                    int under=grade-bed;                      // a pier stands on the ground
                    if(e>2) { const int c=14-e; under=1+(c*c)/11; } // the arch rises to midspan
                    for(int z=(std::max)(bed+1,grade-under);z<grade;++z) setBlock(wx,wy,z,Block(ashlar,BlockBuilding),zone);
                    setBlock(wx,wy,grade,Block(rail?cap:Color(152+shade,146+shade,134+shade),BlockRoad),zone);
                    if(rail) setBlock(wx,wy,grade+1,Block(cap,BlockBuilding),zone);
                } else {
                    const Color beam(100,76,54),post(86,64,44);
                    const int p=mile%12;
                    if(bed<grade-1) setBlock(wx,wy,grade-1,Block(beam,BlockBuilding),zone);
                    if(p==0 && bed<grade-2) setBlock(wx,wy,grade-2,Block(beam,BlockBuilding),zone);
                    if(p<2 && (rail || (lane.distance<-2.f && lane.distance>-3.f)))
                        for(int z=bed+1;z<grade-1;++z) setBlock(wx,wy,z,Block(post,BlockBuilding),zone);
                    const Color plank(142+(wx+wy)%4*4,111+(wx+wy)%4*2,76);
                    setBlock(wx,wy,grade,Block(plank,BlockRoad),zone);
                    if(rail) {
                        setBlock(wx,wy,grade+1,Block(beam,BlockBuilding),zone);
                        if(mile%4==0) setBlock(wx,wy,grade+2,Block(post,BlockBuilding),zone);
                    }
                }
                continue;
            }
            for(int z=top;z>grade;--z) setBlock(wx,wy,z,airCube,zone);
            // Revision 7: any water under the grade keeps flowing beneath planks (a single
            // course of water used to be filled with ground, damming the brook at the road).
            bool bridge=water && bed<grade-(countrySurface?1:2);
            // 2.2.9: a brook under cobbled or dressed road near a city passes a stone culvert
            // (stone piers and a flagged deck); every humbler road keeps its plank crossing.
            const bool culvert=bridge && countrySurface && lane.rank>=roadsurf::Dressed;
            const Color pierStone(132+(wx*7+wy)%3*4,128+(wx*7+wy)%3*4,120+(wx*7+wy)%3*4);
            // 2.2.9 (the player, FEEDBACK 64: "This bridge that goes over a river looks really ugly"): the
            // 2.2.8 crossing was a dark slab flush on the water, posts on a world grid, no edge. A
            // revision 7 crossing is a built little bridge: pilings under both edges every 4 blocks
            // along the road (none across the channel), boards laid across in alternating tones,
            // and a log kerb (a stone parapet on a culvert) along both sides over the water.
            const bool edgeCell=lane.distance>-1.f;
            const bool built=countrySurface && bridge;
            if(!bridge || (built ? edgeCell && lane.mile%4==0 : ((wx%9==0 && wy%3==0) || (wy%9==0 && wx%3==0))))
                for(int z=bed+1;z<grade;++z)
                    setBlock(wx,wy,z,Block(culvert?pierStone:bridge?Color(100,76,54):Color(123,107,83),bridge?BlockBuilding:BlockGround),zone);
            if(built && edgeCell) {
                const Color kerb=culvert?Color(160,156,146):Color(96+(lane.mile%3)*4,72+(lane.mile%3)*3,48);
                if(!getBlock(wx,wy,grade+1,zone).isSolid()) setBlock(wx,wy,grade+1,Block(kerb,BlockBuilding),zone);
            }
            const int shade=int(wollay::landHash(m_generationSeed,wx/3,wy/3)%13)-6;
            Color gravel=lane.distance>-.9f?Color(141+shade,133+shade,98+shade):Color(163+shade,147+shade,117+shade);
            // A minor road thins to a trodden footpath between villages.
            if(lane.trail)gravel=lane.distance>-.9f?Color(112+shade,100+shade,70+shade):Color(124+shade,107+shade,77+shade);
            Color plank(142+(wx+wy)%4*4,111+(wx+wy)%4*2,76);
            if(built) { const int board=lane.mile%3; plank=board==2?Color(118,88,58):Color(160+board*8,126+board*6,86+board*4); }
            if(countrySurface && !bridge) {
                const auto country=countryOf(wx,wy,f,hasNatural?natural.blockType():-1);
                const Color local=hasNatural?natural.color:roadsurf::soil(country);
                const float half=(std::max)(1.f,lane.half/8.f);
                const float wobble=roadsurf::edgeWobble(wx,wy,surfaceSalt)*.6f;
                const float across=(lane.distance+half-wobble)/half;
                gravel=roadsurf::tread(country,lane.rank,lane.trail!=0,false,across,half,wx,wy,surfaceSalt,local,lane.mile);
            }
            setBlock(wx,wy,grade,Block(culvert?Color(150+(wx+wy)%3*4,146+(wx+wy)%3*4,136+(wx+wy)%3*4):bridge?plank:gravel,BlockRoad),zone);
        }
    }
    if (record.kind == Region::Record::SceneryCity) {
        wollay::buildCivicWorks(*this, *zone, record);
        // Patch 725: the supply orders' herbs round the town (TownGuildGoods.cpp orderStands). A town's zones
        // never reached wildHarvest, which is why none grew within a town's own square of the map.
        ::cube::guild::wildHarvest(*this, *zone, record);
    } else
        wollay::buildBiomeLandmark(*this, *zone, record);
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenTownRoads);
    wollay::generateCaves(*this,*zone);
    if(m_hasMarketWard) heights::buildSky(*this,*zone);
    // Retire the painted wilderness pitch and its wildlife truce together.
    zone->m_arenaKind=0;zone->m_arenaFloor=0;
    // Patch 697 (the player: "This road into the village went over water and there's no support beams
    // under it"): any paved deck left hanging over water, whoever laid it (cart road, ward street,
    // frontage lane), stands on joists every fourth block and piles driven to the bed where the
    // joists cross. Styled bridge spans (OrdinaryRoads.h) keep their own trestles, arches and ropes.
    for(int by=0;by<256;++by) for(int bx=0;bx<256;++bx) {
        if(!cartRoad.empty()) { const auto &lane=cartRoad[bx+by*256]; if(lane.distance<=0 && lane.bridge) continue; }
        const int wx=baseX+bx,wy=baseY+by;
        const bool joist=wx%4==0 || wy%4==0;
        if(!joist) continue;
        auto &f=zone->m_fields[bx+by*256];
        for(int z=f.m_baseZ+f.m_size-1;z>f.m_baseZ+1;--z) {
            const auto &deck=getBlock(wx,wy,z,zone);
            if(deck.blockType()!=BlockRoad || deck.isInterior()) continue;
            if(getBlock(wx,wy,z-1,zone).isSolid()) break;
            int bed=z-1,surface=-1;
            for(;bed>=f.m_baseZ && z-bed<=48;--bed) {
                const auto &b=getBlock(wx,wy,bed,zone);
                if(b.isSolid()) break;
                if(surface<0 && (b.blockType()==BlockWater || b.blockType()==BlockWet)) surface=bed;
            }
            if(surface<0 || bed<f.m_baseZ || z-bed>48) break;
            const auto c=deck.color;
            const bool stone=std::abs(int(c[0])-int(c[1]))<16 && std::abs(int(c[1])-int(c[2]))<22 && c[0]>104;
            using Tone=plasma::Vector<3,unsigned char>;
            const Tone beam=stone?Tone(128,124,116):Tone(100,76,54),pile=stone?Tone(116,112,105):Tone(86,64,44);
            if(z-1>surface) setBlock(wx,wy,z-1,Block(beam,BlockBuilding),zone);
            if(wx%4==0 && wy%4==0)
                for(int h=bed+1;h<z-1 || (h==z-1 && h<=surface);++h) setBlock(wx,wy,h,Block(pile,BlockBuilding),zone);
            break;
        }
    }
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenCaves);
    nova::fire(nova::Zone,0,{this,nullptr,zone},{{"x",x},{"y",y}});
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenLua);
    // Append after pre-existing native and Lua spawns so their persistent slot indices survive.
    unsigned faunaKey = wollay::landHash(unsigned(m_generationSeed) ^ 0x4d6771u, x, y);
    if (faunaKey % 12 == 0) {
        int reserved=-1;
        for (int probe = 0; probe <= 12; ++probe) {
            // Prefer a natural habitat outside a guarded ruin. If the zone offers
            // no replacement, keep the original save slot dormant.
            if (probe==12 && reserved<0) break;
            unsigned key = wollay::landHash(faunaKey, probe==12?reserved:probe, 39);
            int bx = baseX + 24 + int(key % 208);
            int by = baseY + 24 + int((key >> 16) % 208);
            Field *field = getField(bx, by, zone);
            if (!field) continue;
            int z = field->m_baseZ + field->m_size - 1;
            while (z >= field->m_baseZ && !getBlock(bx,by,z,zone).isSolid()) --z;
            if (z < field->m_baseZ) continue;
            int floor = getBlock(bx, by, z, zone).blockType();
            if (floor != BlockGrass && floor != BlockRock && floor != BlockSand && floor != BlockSnow)
                continue;
            bool space = true;
            for (int h = 1; h <= 10; ++h)
                if (getBlock(bx,by,z+h,zone).isSolid()) { space = false; break; }
            if (!space) continue;
            bool shore = z <= 0;
            const int offsets[][2] = {{18,0},{-18,0},{0,18},{0,-18}};
            for (const auto &offset : offsets) {
                Field *bank = getField(bx + offset[0], by + offset[1], zone);
                if (bank && getBlock(bx+offset[0],by+offset[1],0,zone).blockType() == BlockWater)
                    shore = true;
            }
            const auto land = wollay::landAt(m_generationSeed,bx,by,m_compactSettlements,m_livingGeography);
            float inside = record.shapeDistance(Fixed(bx),Fixed(by));
            wollay::Habitat site = {land.biome,z,shore,field->firelands > 0.4f,
                record.kind == Region::Record::SceneryRuins && inside < 1.1f,
                record.kind == Region::Record::SceneryCity && inside < 1.0f};
            int race = wollay::encounterSpecies(site,faunaKey >> 8);
            if (race < 0) continue;
            const bool claimed=m_livingGeography && wollay::isReconstructionBoss(race) &&
                voices::occupiesProcession(wollay::crownPlan(m_generationSeed,true),bx,by);
            if (claimed && probe<12) {
                if (reserved<0) reserved=probe;
                continue;
            }
            auto *animal = new Spawn;
            animal->race = race;
            // Keep the historical slot; admission is decided against the finished landscape.
            if(race==RaceDragon)animal->questZone={x,y,legends::HighlandRoost};
            if (claimed || (m_livingGeography && wollay::crownCivicGround(bx,by)) ||
                (nearPilgrim && wollay::isReconstructionBoss(race) && wollay::pilgrimYard(pilgrimPlan,bx,by)))
                animal->spawnRadius=0.f;
            // A habitat holds its species only one time in the tier's KeepOneIn
            // (rare 1/3, very rare 1/4). Dragons follow legends::settleRoosts.
            if (race!=RaceDragon &&
                !rarity::keeps(rarity::ofRace(race),wollay::landHash(unsigned(m_generationSeed)^0x74696572u,x,y)))
                animal->spawnRadius=0.f;
            animal->position = plasma::Vector<3,Fixed>(Fixed(bx)+0.5f,Fixed(by)+0.5f,Fixed(z+1));
            animal->rotation = float(key % 360);
            animal->level = (std::max)(1,record.level);
            const char *name = race == RaceSeaCrab ? "Reefbreaker" : race == RaceRuneGiant ? "Rune Giant" :
                race == RaceDragon ? "Highland Dragon" : race == RaceMireOracle ? "Mire Oracle" :
                race == RaceCinderHart ? "Cinder Hart" : race == RaceMammothCalf ? "Mammoth Calf" :
                race == RaceLumenMoth ? "Lumen Moth" : "Shepherd Dog";
            animal->setName(name);
            if (wollay::isReconstructionBoss(race)) {
                animal->rarity = ItemRarityBlue;
                animal->appearance.appearanceFlags |= (1 << AppearanceFlagTinted);
                Item spirit;
                spirit.category = ItemCategoryMaterial;
                spirit.id = MaterialItemSpirit;
                spirit.material = race == RaceSeaCrab ? ItemMaterialIceSpirit :
                    race == RaceMireOracle ? ItemMaterialUnholySpirit :
                    race == RaceRuneGiant ? ItemMaterialWindSpirit : ItemMaterialFireSpirit;
                spirit.level = (short)animal->level;
                spirit.rarity = ItemRarityBlue;
                animal->inventory.add(spirit);
                if (race == RaceSeaCrab) {
                    Item egg;
                    egg.category = ItemCategoryPet;
                    egg.id = PetItemEgg;
                    egg.level = 1;
                    animal->inventory.add(egg);
                }
            }
            zone->m_spawns.push_back(animal);
            break;
        }
    }
    ensureSurfaceDungeonLeader(*this, *zone, record);
    if(m_livingGeography && wollay::hasDungeon(record.kind)) {
        const auto name=keeper_names::name(m_generationSeed,keeper_names::siteCode(int(record.center[0]),int(record.center[1])));
        for(auto *resident:zone->m_spawns)
            if(resident && resident->missionResident && resident->hostilityType==HostilityEnemy)resident->setName(name.c_str());
    }

    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenFauna);
    // Append after 1.0 land, quest, dungeon and animal spawns to preserve their save slots.
    if (m_hasMarketWard)
        wollay::spawnWardResidents(*this,*zone,record);
    wollay::buildCrownRoads(*this,*zone);
    if (m_hasMarketWard)
        angling::populate(*this,*zone);
    if(m_hasMarketWard) heights::populate(*this,*zone);
    if(m_hasMarketWard) legends::populate(*this,*zone);
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenCrown);
    hill::build(*this,*zone);
    if(m_hasMarketWard) journey::furnish(*this,*zone);
    wollay::buildScar(*this,*zone);
    bool townGround=record.kind==Region::Record::SceneryCity;
    if(townGround && m_marketTerritories>=2) {
        auto plan=wollay::townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius);
        int dx=std::abs(baseX+BlocksPerZone/2-plan.cx),dy=std::abs(baseY+BlocksPerZone/2-plan.cy);
        // The farthest outlying pavilion is the bell beyond the town wall.
        // A town's 2,048-block cadastral square also contains ordinary wilderness.
        int keep=plan.extent+104+BlocksPerZone/2;
        townGround=(std::max)(dx,dy)<=keep;
    }
    sky::seedSite(*this,*zone,townGround,record.level);
    omen::seed(*this,*zone,townGround,record.level);
    wollay::buildPilgrimRoad(*this,*zone);
    if(!publicWays.diversion.empty()) {
        using Color=plasma::Vector<3,unsigned char>;
        for(int i=0;i<256*256;++i) {
            const auto floor=publicWays.diversion[i];if(floor==roads::ParcelRoads::None)continue;
            const int x=baseX+i%256,y=baseY+i/256;
            // Pilgrim, crown and landmark builders ran after the survey; never cut them.
            if(zone->roadParcel(x,y) || townInterior(x,y) || roads::standingBuilding(*this,*zone,x,y,floor,&roadCut))continue;
            auto &f=zone->m_fields[i];const int top=f.m_baseZ+f.m_size-1;
            int bed=(std::min)(top,int(floor));
            while(bed>=f.m_baseZ && !getBlock(x,y,bed,zone).isSolid())--bed;
            const bool span=bed<floor-3 && (getBlock(x,y,(std::min)(top,int(floor)),zone).blockType()==BlockWater || getBlock(x,y,(std::min)(top,int(floor)),zone).blockType()==BlockWet);
            for(int z=top;z>floor;--z)setBlock(x,y,z,airCube,zone);
            if(!span || x%8==0 || y%8==0)for(int z=bed+1;z<floor;++z)
                setBlock(x,y,z,Block(span?Color(103,78,55):Color(128,112,88),span?BlockBuilding:BlockGround),zone);
            int grain=int(wollay::landHash(m_generationSeed,x/3,y/3)%9);
            setBlock(x,y,floor,Block(span?Color(143,110,73):Color(160+grain,147+grain,119+grain),BlockRoad),zone);
        }
    }
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenHillScar);
    voices::build(*this,*zone);
    ecology::populate(*this,*zone,record.level);
    local::build(*this,*zone);
    if(m_hasMarketWard) angling::newWaters(*this,*zone,record.seed,int(record.center[0]),int(record.center[1]),
        record.radius,int(record.height),record.kind==Region::Record::SceneryCity);
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenEcology);
    // Wild ground pickups are a separate vector from decorative plants. Their original
    // height belongs to the grass column, which the road builders can raise or lower.
    auto clearPavedForage=[&] {
        if (!m_livingGeography) return false;
        const auto pavedWildPlant=[&](const Zone::ZoneItem &drop) {
            if (drop.flags!=(1<<ZoneItemFlagGeneratedMaterial) || drop.dropDay!=-1 ||
                drop.item.category!=ItemCategoryMaterial ||
                (drop.item.id!=MaterialItemHeartflower && drop.item.id!=MaterialItemFrozenHeartflower &&
                 drop.item.id!=MaterialItemMushroom)) return false;
            const int wx=int(drop.position[0]),wy=int(drop.position[1]),z=int(drop.position[2]);
            if (wx<baseX || wx>=baseX+BlocksPerZone || wy<baseY || wy>=baseY+BlocksPerZone)
                return false;
            // This also covers country paths and weathered stones outside town plans.
            if (getBlock(wx,wy,z-1,zone).blockType()==BlockRoad ||
                getBlock(wx,wy,z,zone).blockType()==BlockRoad) return true;
            if(freight::reserved(freightYard,wx,wy) && z>=-1)return true;
            if (!atTown) return false;
            const auto column=wollay::streetAt(roadTown,wx,wy);
            int grade=approachFloors[wx-baseX+(wy-baseY)*BlocksPerZone];
            if (column.within && (column.road || column.plaza || column.crossing)) {
                const int base=wollay::townPublicFloor(roadTown,int(record.height));
                grade=base+(column.crossing ? wollay::bridgeLift(column) : wollay::terraceAt(roadTown,column.u,column.v));
            }
            if (grade<0 || std::abs(z-grade-1)>6) return false;
            const int footing=getBlock(wx,wy,grade,zone).blockType();
            return footing==BlockRoad || footing==BlockBuilding;
        };
        auto &drops=zone->m_items;
        const auto end=std::remove_if(drops.begin(),drops.end(),pavedWildPlant);
        if (end==drops.end()) return false;
        drops.erase(end,drops.end());
        return true;
    };
    // Migration of pre-cavern loot records depends on the subsequent depth-item range.
    clearPavedForage();
    town_depths::build(*this,*zone,record);
    fieldcraft::plots(*this,*zone,record);
    if (m_livingGeography && record.kind==Region::Record::SceneryCity)
        angling::pondKeeper(*this,*zone,record.seed,int(record.center[0]),int(record.center[1]),record.radius,int(record.height));
    ecology::seedRoostVisitors(*this,*zone,record.level);
    // Append this new school after the existing actors so their saved spawn slots keep their identities.
    if(m_livingGeography && m_hasMarketWard)angling::fordSchool(*this,*zone);
    // The Mushroom Woods' own creatures and forage (Mycology.h), after every other actor.
    mycology::populate(*this,*zone,record.level,zone->cell.kind==Region::Cell::StructureNone && record.kind!=Region::Record::SceneryCity);
    // Revision 7: river and brook schools follow, again after every existing actor.
    if(m_hasMarketWard && river::continuous(*this))angling::riverSchools(*this,*zone);
    // Revision 7: a hostile settlement in the wild (WildCamps.h), its people after every other actor.
    wildcamps::build(*this,*zone);
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenDepths);
    // Keys for the airships and the spawns, then the spawns' looks and gear.
    for (int i = 0; i < (int)zone->m_airships.size(); i++) {
        if (zone->m_airships[i]->id == 0)
            zone->m_airships[i]->id = generationKey(x, y, i);
    }
    for (int i = 0; i < (int)zone->m_spawns.size(); i++) {
        if (zone->m_spawns[i]->creatureId == 0)
            zone->m_spawns[i]->creatureId = generationKey(x, y, i);
        if(zone->m_spawns[i]->questZone[2]==(legends::Tag|legends::Whale))
            zone->m_moonwakeId=zone->m_spawns[i]->creatureId;
        const Creature::Appearance bare = zone->m_spawns[i]->appearance;
        fillAppearance(zone->m_spawns[i]->race, zone->m_spawns[i]->appearance, 0);
        folkAbroad(*this, *zone->m_spawns[i], bare);
        if (zone->m_spawns[i]->questZone[2]==(angling::FishTag|angling::Leviathan)) {
            auto &a=zone->m_spawns[i]->appearance;
            a.size*=1.7f;
            a.chestScale*=1.7f;
            a.headScale*=1.7f;
        }
        angling::breed(*zone->m_spawns[i]);   // patch 723: mixed breeds of perch and char
        auto &siteSpawn=*zone->m_spawns[i];
        if(siteSpawn.questZone[2]==sky::SandFlower) {
            siteSpawn.appearance.chestModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzz-painted-pear.cub",siteSpawn.appearance.chestModel);
            siteSpawn.appearance.size={2.3f,1.3f,2.8f};
        } else if(siteSpawn.questZone[2]==omen::Pollen) {
            siteSpawn.appearance.chestModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzz-orchard-spray.cub",siteSpawn.appearance.chestModel);
            siteSpawn.appearance.size={1.8f,1.4f,1.8f};
        } else if(siteSpawn.questZone[2]==omen::TideQuartz) {
            siteSpawn.appearance.chestModel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzz-moonwash-crystal.cub",siteSpawn.appearance.chestModel);
        }
        legends::dress(*zone->m_spawns[i]);
        ecology::dress(*zone->m_spawns[i],m_livingGeography && m_marketTerritories>=7);
        equip(zone->m_spawns[i], false);
        night::dress(*zone->m_spawns[i]); // 2.2.11: night groups' stats, leader size and name; no rand()
        wollay::dressScar(*zone->m_spawns[i]);
        fieldcraft::dress(*zone->m_spawns[i]);
        mycology::dress(*zone->m_spawns[i]);
        wildcamps::dress(*this,*zone->m_spawns[i]);
        // Elite creatures (AppearanceFlagTinted) carry a coin.
        if (zone->m_spawns[i]->appearance.appearanceFlags & (1 << AppearanceFlagTinted)) {
            Item coin;
            coin.category = ItemCategoryMaterial;
            coin.id = MaterialItemSpirit;
            coin.level = (short)zone->m_spawns[i]->level;
            coin.material = (unsigned char)(rand() % (ItemMaterialWindSpirit - ItemMaterialFireSpirit + 1) +
                                            ItemMaterialFireSpirit);
            coin.rarity = ItemRarityBlue;
            zone->m_spawns[i]->inventory.add(coin);
        }
        Spawn *spawn = zone->m_spawns[i];
        bool elite = (spawn->appearance.appearanceFlags >> AppearanceFlagTinted) & 1;
        spawn->equipment.weaponRight.rarity = randomRarity(spawn->rarity, elite);
        spawn->equipment.weaponLeft.rarity = randomRarity(spawn->rarity, elite);
        spawn->equipment.shoulder.rarity = randomRarity(spawn->rarity, elite);
        spawn->equipment.chest.rarity = randomRarity(spawn->rarity, elite);
        spawn->equipment.hands.rarity = randomRarity(spawn->rarity, elite);
        spawn->equipment.feet.rarity = randomRarity(spawn->rarity, elite);
        spawn->equipment.neck.rarity = randomRarity(spawn->rarity, elite);
        if (!(spawn->appearance.appearanceFlags & (1 << AppearanceFlagTinted))) {
            spawn->equipment.weaponRight.varyLevel(0.05f, false);
            spawn->equipment.weaponLeft.varyLevel(0.05f, false);
            spawn->equipment.shoulder.varyLevel(0.05f, false);
            spawn->equipment.chest.varyLevel(0.05f, false);
            spawn->equipment.hands.varyLevel(0.05f, false);
            spawn->equipment.feet.varyLevel(0.05f, false);
            spawn->equipment.neck.varyLevel(0.05f, false);
            spawn->equipment.ringLeft.varyLevel(0.05f, false);
            spawn->equipment.ringRight.varyLevel(0.05f, false);
        }
        if (zone->m_spawns[i]->hostilityType == HostilityEnemy &&
            !(zone->m_spawns[i]->appearance.appearanceFlags & (1 << AppearanceFlagTinted)))
            rand();
    }
    // 2.2.11 census: a town resident's clothes, tools and age follow their job (WollayResidents.cpp
    // dressCensus, revision 7 only, no rand()).
    for (auto *spawn : zone->m_spawns) wollay::dressCensus(*this, *spawn);
    // 2.2.10, revision 7: rare elite groups, a region's legendary beast and night hunters above the
    // region's band (RareElites.h), after every base spawn and without a rand() draw.
    elites::populate(*this, *zone, compactTerrain, townRecord && (!roadTown.compact || nearbyTown), [&](int wx, int wy) {
        return (townRecord && roadTown.compact && wollay::inhabitedApproach(roadTown, freightYard, wx, wy)) ||
               (nearPilgrim && wollay::pilgrimYard(pilgrimPlan, wx, wy));
    });
    // 2.2.16, revision 7: roaming day groups of the country's fighting wildlife (FoeDensity.inl), after the
    // elites and still before the base count, without a rand() draw.
    roam::populate(*this, *zone, compactTerrain, townRecord && (!roadTown.compact || nearbyTown), structures,
                   [&](int wx, int wy) {
        return (townRecord && roadTown.compact && wollay::inhabitedApproach(roadTown, freightYard, wx, wy)) ||
               (nearPilgrim && wollay::pilgrimYard(pilgrimPlan, wx, wy));
    });
    // Materials lying in the zone, counted by kind; the loose ones (bit 0 of flags clear) drop until
    // they rest on a solid block. A kind of category 1 or 11 lying eight or more times becomes a type
    // 9 record at the zone centre.
    std::map<std::pair<std::pair<int, int>, int>, int> itemCounts;
    for (std::vector<Zone::ZoneItem>::iterator it = zone->m_items.begin(); it != zone->m_items.end(); it++) {
        Zone::ZoneItem &item = *it;
        itemCounts[std::make_pair(std::make_pair(item.item.category, item.item.id), item.item.material)]++;
        if (item.flags & (1 << ZoneItemFlagFixed))
            continue;
        Fixed &z = item.position[2];
        Fixed &y = item.position[1];
        Fixed &x = item.position[0];
        while (!getBlock(x, y, z - 0.5f, zone).isSolid())
            z -= Fixed(1);
    }
    for (std::map<std::pair<std::pair<int, int>, int>, int>::iterator it = itemCounts.begin(); it != itemCounts.end();
         it++) {
        if ((it->first.first.first == ItemCategoryConsumable || it->first.first.first == ItemCategoryMaterial) &&
            it->second >= 8) {
            Zone::GenerationMarker record;
            record.kind = GenerationMarkerItemGroup;
            record.item.category = it->first.first.first;
            record.item.id = it->first.first.second;
            record.item.material = it->first.second;
            record.position = plasma::Vector<3, Fixed>(center[0], center[1], 0);
            zone->m_generationMarkers.push_back(record);
        }
    }
    // Spawns present all day, counted by hostility type and race; five or more of a race of hostility
    // type 1, 5 or 6 become a type 10 record.
    std::map<std::pair<int, int>, int> groupCounts;
    for (std::vector<Spawn *>::iterator it = zone->m_spawns.begin(); it != zone->m_spawns.end(); it++) {
        Spawn *spawn = *it;
        if (spawn->activeUntil == 24 * World::MillisecondsPerHour)
            groupCounts[std::make_pair(spawn->hostilityType, spawn->race)]++;
    }
    for (std::map<std::pair<int, int>, int>::iterator it = groupCounts.begin(); it != groupCounts.end(); it++) {
        if ((it->first.first == HostilityEnemy || it->first.first == HostilityAttackableObject ||
             it->first.first == HostilityPet) &&
            it->second >= 5) {
            Zone::GenerationMarker record;
            record.kind = GenerationMarkerCreatureGroup;
            record.race = it->first.second;
            record.position = plasma::Vector<3, Fixed>(center[0], center[1], 0);
            zone->m_generationMarkers.push_back(record);
        }
    }

    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenSpawnGear);
    wollay::beacon_boundary::moveSurfaceDens(*this,*zone);
    wollay::installHome(*this,*zone,record);
    zone->m_baseSpawnCount = (int)zone->m_spawns.size();
    refreshZonePopulation(zone);
    wollay::populateCrownHomes(*this,*zone);
    town_depths::populate(*this,*zone,record);
    if(m_hasMarketWard && m_livingGeography && townRecord)redwatch::furnish(*this,*zone,roadTown,record.level);
    // All native and dungeon slots precede this new station, including on old town saves.
    if (m_hasMarketWard && record.kind==Region::Record::SceneryCity)
        wollay::furnishInnHearth(*zone,record);
    hill::furnishGallery(*this,*zone);
    // Keep all older fixed object indices. The portable camp assigns its dynamic range afterward.
    town_depths::furnishSurveyFinds(*zone);
    // Append after existing permanent furnishings so earlier saved object slots still match.
    wollay::furnishTradeProcessing(*this,*zone,record);
    if (m_hasMarketWard && townRecord && (roadTown.compact || roadTown.size!=wollay::Village)) {
        const auto bell=wollay::wardBell(roadTown);
        const int wx=wollay::wardX(roadTown,bell),wy=wollay::wardY(roadTown,bell);
        if (wx/BlocksPerZone==x && wy/BlocksPerZone==y) {
            Zone::Object rope;
            rope.type=StaticObjectLever;
            rope.unused38=wollay::WardBellRope;
            rope.position={Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(wollay::wardFloor(roadTown,int(record.height),bell)+1)};
            rope.size={.65f,.65f,2.8f};
            rope.rotation=roadTown.turn?1:0;
            rope.active=StaticObjectInactive;
            zone->m_objects.push_back(rope);
        }
    }
    // New stationary furnishings follow the complete pre-cove object prefix.
    town_depths::furnishShoreCamp(*zone);
    freight::furnish(*this,*zone,record);
    wollay::furnishHamletGateYards(*this,*zone,record);
    country::planFittings(*this,*zone);
    wollay::fitCrossingWork(*this,*zone,record);
    // Revision 7: great falls (Waterfalls.h), built after every object before them is placed.
    wollay::buildWaterfall(*this,*zone);
    // 2.2.9: a sky cluster's sanctuary chest follows them.
    if(m_hasMarketWard) heights::furnish(*this,*zone);
    // Signposts stand on the finished ground, before saved edits can take them down.
    if(signedRoads)roadsign::plant(*this,*zone,signRoutes);
    // 2.2.9: a revision-7 guild hall's tables and benches, after every older object of the zone.
    if(townRecord)::cube::guild::furnishHall(*this,*zone,record);
    // Revision 7 towns: every standing prop and ground plant sits on its column's finished ground.
    if(townRecord)wollay::reassertTownBuildings(*this,*zone,false);
    if(townRecord)wollay::seatTownProps(*this,*zone,record);
    // Revision 7 open country, roadsides and caverns: trees cut by later passes lose their loose
    // canopy; plants, pickups, small props and bushes rest on the finished ground.
    if(seatedGround) {
        const bool organicTown=townRecord && wollay::organic::active(roadTown);
        ground_seat::finish(*this,*zone,seatTrees,canopyCuts,[&](int wx,int wy) {
            return organicTown && (wollay::streetAt(roadTown,wx,wy).within ||
                                   wollay::wardApproach(roadTown,wollay::wardLocal(roadTown,wx,wy)));
        });
    }
    // 2.2.15: the ward forge's customization bench (CustomizationBench.h), the last fixed object
    // before the saved changes, so a zone saved before it still reads its object states.
    if(m_hasMarketWard && townRecord)wollay::furnishCustomizationBench(*this,*zone,record);
    // 2.2.17: a grand walled city's squares, finds, sewers and night streets, and wild produce in
    // open country (CityQuarters.inl), after every other fixed object and spawn of the zone.
    const std::size_t lateFirst=zone->m_spawns.size();   // patch 723: every spawn from here on is kept by a refresh
    if(townRecord) city_quarters::furnish(*this,*zone,record);
    else wild_produce::grow(*this,*zone,false);
    // 2.2.16: the doors of the zone's houses, shops, inn and smithies (HouseDoors.h), after it, so a
    // zone saved before them still reads every other object's state (Serializer.cpp).
    house_doors::finish(*zone);
    town_depths::furnishWorksites(*this,*zone);
    if(m_livingGeography && m_marketTerritories>=7) {
        const auto first=zone->m_spawns.size();
        reef::populate(*this,*zone);
        for(auto i=first;i<zone->m_spawns.size();++i) {
            auto *s=zone->m_spawns[i];
            s->creatureId=lateSpawnKey(x,y,int(i));
            fillAppearance(s->race,s->appearance,0);
            equip(s,true);
        }
    }
    // 2.2.39: the old peoples' ruins, keystones and sealed gates (AncientLayers.h), after every older
    // object and spawn and before the saved changes (an opened door is a saved change).
    if(m_livingGeography && m_marketTerritories>=7) {
        const auto first=zone->m_spawns.size(),firstObject=zone->m_objects.size();
        ancients::build(*this,*zone,record.level);
        if(zone->m_objects.size()>firstObject)zone->m_ancientFirstObject=int(firstObject); // Serializer::loadZone
        if(zone->m_spawns.size()>first)zone->m_ancientFirstSpawn=int(first);
        for(auto i=first;i<zone->m_spawns.size();++i) {
            auto *s=zone->m_spawns[i];
            s->creatureId=lateSpawnKey(x,y,int(i));
            fillAppearance(s->race,s->appearance,0);
            equip(s,true);
        }
    }
    // 2.2.40: a world-scale landmark (WorldLandmarks.h): the Elder Tree, the Stair to Nowhere, the Hanging
    // Keep, the Long Span or a Bone Field, one of a handful per world, after every older object and spawn,
    // before the airways (which skip its zone) and the saved changes.
    if(m_livingGeography && m_marketTerritories>=7) {
        const auto first=zone->m_spawns.size(),firstObject=zone->m_objects.size();
        landmarks::build(*this,*zone,record.level);
        if(zone->m_objects.size()>firstObject)zone->m_landmarkFirstObject=int(firstObject); // Serializer::loadZone
        if(zone->m_spawns.size()>first)zone->m_landmarkFirstSpawn=int(first);
        for(auto i=first;i<zone->m_spawns.size();++i) {
            auto *s=zone->m_spawns[i];
            s->creatureId=lateSpawnKey(x,y,int(i));
            fillAppearance(s->race,s->appearance,0);
            equip(s,true);
        }
    }
    // 2.2.39: a rare rope ladder, old stone lift or zipline in the open country (AirWays.h). Blocks
    // only, from hashes, after every object and spawn and before the saved changes.
    if(!townRecord)airways::build(*this,*zone);
    // 2.2.40: a sky cluster's upper reaches (WollayHeights.h, SkyReaches.inl): blocks, plants, pickups, two
    // chests and two inscription stones, after every older object and spawn and before the saved changes.
    if(m_hasMarketWard) {
        const int firstReach=int(zone->m_objects.size());
        heights::buildReaches(*this,*zone);
        if(int(zone->m_objects.size())>firstReach)zone->m_reachFirstObject=firstReach; // Serializer::loadZone
    }
    // 2.2.40: the Endless Tower (EndlessTower.h): the tower in its one zone, a floor in each of its atlas zones
    // (blocks, its stations, lamps and creatures), after every older object and spawn and before the saved changes.
    if(m_hasMarketWard) {
        const int firstObject=int(zone->m_objects.size()), firstSpawn=int(zone->m_spawns.size());
        endless_tower::build(*this,*zone);
        if(int(zone->m_objects.size())>firstObject)zone->m_towerFirstObject=firstObject; // Serializer::loadZone
        if(int(zone->m_spawns.size())>firstSpawn)zone->m_towerFirstSpawn=firstSpawn;
    }
    // Patch 708: an overworld place (WildPlaces.h): one of fifty kinds of place to explore, five to each kind of
    // country, in about one open wild zone in ten (it keeps clear of towns itself); after every older object and
    // spawn and before the saved changes.
    if(m_hasMarketWard) {
        const auto first=zone->m_spawns.size();
        wildplaces::build(*this,*zone,record.level);
        for(auto i=first;i<zone->m_spawns.size();++i) {
            auto *s=zone->m_spawns[i];
            s->creatureId=lateSpawnKey(x,y,int(i));
            fillAppearance(s->race,s->appearance,0);
            equip(s,true);
        }
    }
    // Patch 723: shoals of the sea and the great lakes (WollayFishing.cpp openWaterShoals), after every older spawn.
    if(m_hasMarketWard && m_livingGeography) {
        const auto first=zone->m_spawns.size();
        angling::openWaterShoals(*this,*zone);
        if(zone->m_spawns.size()>first)zone->m_shoalFirstSpawn=int(first); // Serializer::loadZone
        for(auto i=first;i<zone->m_spawns.size();++i) {
            auto *s=zone->m_spawns[i];
            // Ids of their own range: a band's ids are slot numbers and could reach a late slot's.
            s->creatureId=0x5348000000000000LL+((long long)y*GeneratedCreatureZoneRadix+x)*GeneratedCreatureIndexRadix+(long long)(i-first);
            fillAppearance(s->race,s->appearance,0);
            equip(s,true);
            angling::breed(*s);
        }
    }
    // Patch 723: the late fixed spawns, which a population refresh keeps (LateSpawns.h).
    if(m_livingGeography && shownWorld() && zone->cell.kind==Region::Cell::StructureNone &&
       !nearbyTown && !nearPilgrim && !wollay::crownCivicGround(baseX+128,baseY+128)) {
        auto moon=glade::at(m_generationSeed,baseX+128,baseY+128);
        if(moon && (record.kind==Region::Record::SceneryNone || record.influence(Fixed(baseX+128),Fixed(baseY+128))<.25f)) {
            const auto first=zone->m_spawns.size();
            glade::Grove land{*this,*zone,baseX+128,baseY+128,0,std::max(1,int(record.level)),moon,
                               glade::hash(moon.key,x,y),glade::place(moon)};
            land.make();
            for(auto i=first;i<zone->m_spawns.size();++i) {
                auto *s=zone->m_spawns[i];
                s->creatureId=0x474c000000000000LL+((long long)y*GeneratedCreatureZoneRadix+x)*GeneratedCreatureIndexRadix+(long long)(i-first);
                fillAppearance(s->race,s->appearance,0);
                equip(s,true);
                angling::breed(*s);
                glade::dress(*s);
            const int resident=glade::kind(s->questZone[2]);
            if(resident==glade::Miri || resident==glade::Sailor)s->classType=ClassItemVendor;
            }
        }
    }
    if(zone->m_spawns.size()>lateFirst && lateFirst>=std::size_t((std::max)(0,zone->m_baseSpawnCount)))
        zone->m_lateSpawns.assign(zone->m_spawns.begin()+lateFirst,zone->m_spawns.end());
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenFurnish);
    // Patch 770: crumbs of the open country that the passes above left in the air go (LooseGround.inl).
    if (seatedGround ) loose_ground::sweep(*this,*zone);
    // The zone's saved changes.
    if (!m_client && !m_name.empty()) {
        std::stringstream key;
        key << "zone" << x << "_" << y;
        BytesIO savedZoneData;
        if (m_database.read(key.str(), savedZoneData)) {
            Serializer(&savedZoneData).loadZone(this, zone);
            if(m_hasMarketWard && m_livingGeography)wollay::restoreLampGlass(*this,*zone);
            // Read the historic item list and saved terrain first. Player drops, goods
            // on the market tables, underground caches and garden harvests keep their places.
            if (clearPavedForage()) zone->m_modified=true;
            if (m_hasMarketWard && journey::restoreHollowHook(*this,*zone)) zone->m_modified=true;
        }
    }
    wollay::restoreHome(*this,*zone);
    town_depths::restore(*this,*zone);
    hill::restore(*this,*zone);
    sky::moveWeather(*this,*zone,sky::at(m_generationSeed,m_day,m_time),nullptr,false);
    omen::tick(*this,*zone,omen::window(m_generationSeed,m_day,m_time),false,nullptr);
    freight::restore(*this,*zone);
    wollay::installDeepScar(*this,*zone);
    if (!m_client && !m_name.empty()) bank_catch::restore(m_database,*zone,m_day);
    wollay::furnishFoundryPump(*this,*zone);
    country::furnish(*this,*zone);
    // 2.2.39: the Crown ring houses' furniture (never saved: Zone::m_townLifeFirst caps the save).
    wollay::furnishRingHouses(*this,*zone);
    wollay::prepareCamp(*this,*zone);
    legends::settleRoosts(*this,*zone,roostRoads);
    if(m_livingGeography)surface_shrines::settle(*this,*zone);
    if(m_hasMarketWard)shore_banks::grow(*this,*zone);
    if(m_livingGeography)growRiverMargin(*this,*zone);
    // Revision 7 towns: the closing passes never leave a generated house cut open.
    wollay::reassertTownBuildings(*this,*zone,true);
    // The player, 2026-12-06: "Chests keep spawning in collision and turning black". After everything is
    // built, a plain chest whose own block is filled, that is buried, or that is boxed in on three
    // sides or more moves to the nearest open floor within three blocks (same list slot, so a saved
    // chest's state still matches). Tagged chests (caches, quest and town fittings) stay where
    // their own code put them; the dungeon's own chests are seated by town_depths::seatChest. Done
    // while a town's floors are still carved, so a chest below reads the same blocks every time.
    for (auto &chest : zone->m_objects) {
        if (chest.type != StaticObjectChest || chest.unused38) continue;
        const int cx = int(chest.position[0]), cy = int(chest.position[1]), cz = int(chest.position[2]);
        if (cx < baseX + 4 || cy < baseY + 4 || cx >= baseX + 252 || cy >= baseY + 252) continue;
        auto solid = [&](int bx, int by, int bz) { return getBlock(bx, by, bz, zone).isSolid(); };
        const int walls = int(solid(cx + 1, cy, cz)) + int(solid(cx - 1, cy, cz)) + int(solid(cx, cy + 1, cz)) +
                          int(solid(cx, cy - 1, cz));
        if (!solid(cx, cy, cz) && !solid(cx, cy, cz + 1) && walls < 3) continue;
        auto open = [&](int bx, int by, int bz) {
            if (!solid(bx, by, bz - 1)) return false;
            for (int dx = -1; dx <= 1; ++dx)
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dz = 0; dz <= 1; ++dz)
                        if (solid(bx + dx, by + dy, bz + dz) || getBlock(bx + dx, by + dy, bz + dz, zone).blockType() == BlockWater)
                            return false;
            return true;
        };
        int best = 1 << 30, mx = 0, my = 0, mz = 0;
        for (int dz : {0, 1, -1, 2})
            for (int dx = -3; dx <= 3; ++dx)
                for (int dy = -3; dy <= 3; ++dy) {
                    const int cost = dx * dx + dy * dy + 3 * dz * dz;
                    if (cost < best && open(cx + dx, cy + dy, cz + dz)) { best = cost; mx = dx; my = dy; mz = dz; }
                }
        if (best == 1 << 30) continue;
        chest.position[0] += Fixed(mx); chest.position[1] += Fixed(my); chest.position[2] += Fixed(mz);
    }
    // Give the public descent and its landing final say after saved edits and town buildings.
    town_depths::secureStair(*zone);
    town_depths::growFoliage(*this,*zone);   // 2.2.226: dungeon ground growth, while the floors are carved
    // A town's carved floors stay stored only while a traveler is near its tower or below.
    town_depths::settleDepths(*this,*zone);
    // Patch 700 (the player: "there's a hole in the bridge"): a road deck over water is made whole. Where
    // a town's approach, a cart road and a river meet, each pass leaves the other's columns alone
    // and a few deck columns over the water could be left open. An open column over water that is
    // ringed by deck (five of its eight neighbours carry road at one height, two of them square on)
    // takes a deck block of its neighbour's make; a wider hole closes from its rim inward. Only
    // columns the road plans call roadway are closed.
    if(!cartRoad.empty() || !approachFloors.empty()) {
        std::vector<short> deckTop(256*256,short(-1));
        bool anyDeck=false;
        for(int by=0;by<256;++by)for(int bx=0;bx<256;++bx) {
            const Field &f=zone->m_fields[bx+by*256];
            if(!f.m_blocks || f.m_size<1)continue;
            int seen=0;
            for(int i=f.m_size-1;i>=0 && seen<5;--i) {
                if(!f.m_blocks[i].isSolid())continue;
                ++seen;
                if(f.m_blocks[i].blockType()==BlockRoad){deckTop[bx+by*256]=short(f.m_baseZ+i);anyDeck=true;break;}
                if(f.m_blocks[i].blockType()!=BlockBuilding)break; // a rail or kerb may stand on the deck
            }
        }
        static const int ring[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
        for(int pass=0;anyDeck && pass<6;++pass) {
            struct Plank{int cell,z;Block block;};
            std::vector<Plank> planks;
            for(int by=1;by<255;++by)for(int bx=1;bx<255;++bx) {
                if(deckTop[bx+by*256]>=0)continue;
                // Only a column the road plans themselves call roadway (never a well or a fountain).
                const int cell=bx+by*256;
                if(!((!cartRoad.empty() && cartRoad[cell].distance<=0.f) ||
                     (!approachFloors.empty() && approachFloors[cell]>=0) || zone->roadParcel(baseX+bx,baseY+by)))continue;
                int level=-1,count=0,square=0,from=-1;
                for(int n=0;n<8;++n) {
                    const int h=deckTop[bx+ring[n][0]+(by+ring[n][1])*256];
                    if(h<0)continue;
                    if(level<0)level=h;
                    if(h!=level)continue;
                    ++count;
                    if(n<4){++square;if(from<0)from=n;}
                }
                if(count<5 || square<2 || from<0)continue;
                const int wx=baseX+bx,wy=baseY+by;
                if(getBlock(wx,wy,level,zone).isSolid() || getBlock(wx,wy,level+1,zone).isSolid())continue;
                // Only over open water: nothing solid between the deck and the water under it.
                bool water=false;
                for(int z=level;z>=level-16 && z>0;--z) {
                    const Block below=getBlock(wx,wy,z,zone);
                    if(below.blockType()==BlockWater){water=true;break;}
                    if(below.isSolid())break;
                }
                if(!water)continue;
                planks.push_back({bx+by*256,level,getBlock(wx+ring[from][0],wy+ring[from][1],level,zone)});
            }
            if(planks.empty())break;
            for(const auto &plank:planks) {
                setBlock(baseX+plank.cell%256,baseY+plank.cell/256,plank.z,plank.block,zone);
                deckTop[plank.cell]=short(plank.z);
            }
        }
    }
    if(atTown && m_livingGeography) {
        // Recheck the actual street deck after late terrain, tree and bank passes.
        const int common=wollay::townPublicFloor(roadTown,int(record.height));
        for(int j=0;j<256;++j)for(int i=0;i<256;++i) {
            const int x=baseX+i,y=baseY+j;
            const auto &field=zone->m_fields[i+256*j];
            if(!field.m_blocks || !field.m_size || zone->roadParcel(x,y))continue;
            const auto street=wollay::streetAt(roadTown,x,y);
            if(!street.within || !(street.road || street.plaza) || street.channel || street.crossing ||
               street.wall || wollay::townPublicPlot(street.u,street.v) || wollay::civicHallPlot(roadTown,street.u,street.v))continue;
            const int ground=common+wollay::terraceAt(roadTown,street.u,street.v);
            const auto type=getBlock(x,y,ground,zone).blockType();
            if(type==BlockBuilding || type==BlockWater)continue;
            bool obstructed=false;
            for(int h=1;h<=5;++h) {
                const auto b=getBlock(x,y,ground+h,zone).blockType();
                if(b==BlockSolid || b==BlockTree || b==BlockLeaves || b==BlockGrass || b==BlockRock ||
                   b==BlockGround || b==BlockSand || b==BlockSnow || b==BlockRoad) {
                    setBlock(x,y,ground+h,airCube,zone);obstructed=true;
                }
            }
            if(obstructed && type!=BlockRoad && getBlock(x,y,ground-1,zone).isSolid())
                setBlock(x,y,ground,Block({118,114,106},BlockRoad),zone);
        }
    }
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenRestore);
    computeLight(baseX, baseY, baseX + 256, baseY + 256, 0, zone);
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenLight);
    for (std::list<Zone::Plant>::iterator it = zone->m_plants.begin(); it != zone->m_plants.end(); ++it)
        it->daylight = (float)cubeLight((int)it->position[0], (int)it->position[1], (int)it->position[2], zone, 0);
    // 2.2.9: revision 7's goddess statue (see lateStatues above) joins last, seated on dry,
    // level ground off every road and street.
    for (auto &statue : lateStatues) {
        zone->m_objects.push_back(statue);
        surface_shrines::seat(*this,*zone,zone->m_objects.back(),true);
    }
    // Every placed object joins the list of its 8 x 8 column cell.
    for (int i = 0; i < (int)zone->m_objects.size(); i++) {
        std::list<Zone::CellRecord> *cell =
            getCellObjects((int)(zone->m_objects[i].position[0] / 8), (int)(zone->m_objects[i].position[1] / 8), zone);
        if (cell)
            cell->push_back(Zone::CellRecord(&zone->m_objects[i], plasma::Vector<3, int>(x, y, i)));
    }
    // The skyline the far-terrain pass draws in place of any chunk without a mesh. A local
    // (hosting) game draws too: without it every chunk not yet meshed, or past the chunk
    // vertex budget, inside a partly meshed zone showed the sky straight through the land.
#ifndef CUBE_SERVER
    if(m_livingGeography && shownWorld()) {
#else
    if(m_client && m_livingGeography && !m_name.empty()) {
#endif
        auto skyline=std::make_shared<country_view::Surface>();
        for(int i=0;i<64;++i)country_view::refreshChunk(*skyline,zone->m_fields,i);
        zone->m_countrySurface=std::move(skyline);
    }
    ::cube::nova_perf::zoneMark(::cube::nova_perf::GenFinish);
    region->m_zones[x % 64][y % 64] = zone;
}

// In 2.1.1 physics lifted the zero-height launch point onto a road voxel.
// The column itself can be open while all of its exits are cut into a slope.
static int obstructedLaunchRoad(World &w,int x,int y)
{
    // The old spawn is a zone corner. Test all terrain around that corner even on
    // the first load, when the streaming worker has only generated the origin zone.
    constexpr int reach=14;
    for(int zx=(x-reach-3)/256;zx<=(x+reach+3)/256;++zx)
        for(int zy=(y-reach-3)/256;zy<=(y+reach+3)/256;++zy)
            if(!w.zone(zx,zy)) w.generateZone(zx,zy);
    auto *zone=w.zone(x/256,y/256);
    auto *field=w.getField(x,y,zone);
    if (!field || !zone) return -1;
    const int top=field->m_baseZ+field->m_size-1;
    for (int h=top;h>=field->m_baseZ && h>=0;--h) {
        if (w.getBlock(x,y,h,zone).blockType()!=BlockRoad) continue;
        int townX=0,townY=0,floor=0;
        if (town_depths::locate(w,{Fixed(x),Fixed(y),Fixed(h+2)},townX,townY,floor)) continue;
        // The historical position lies at a four-column corner, not a cell center.
        for (int i=-1;i<=0;++i) for (int j=-1;j<=0;++j) {
            const Field *adjacent=w.getField(x+i,y+j);
            if (!adjacent) continue;
            for (int z=h+2;z<adjacent->m_baseZ+adjacent->m_size;++z)
                if (w.getBlock(x+i,y+j,z,nullptr).isSolid()) return h;
        }
        // A road cut into a steep bowl can lead out through one narrow notch
        // while almost every camera bearing looks into a wall. Count continuous
        // rock faces on distinct bearings, ignoring trunks, foliage and water.
        int walls=0;
        for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) {
            if(!dx && !dy) continue;
            bool wall=false;
            for(int d=2;d<=12 && !wall;++d) {
                const int wx=x+d*dx,wy=y+d*dy;
                wall=true;
                for(int z=h+2;z<=h+6 && wall;++z) {
                    const auto &b=w.getBlock(wx,wy,z,nullptr);
                    wall=b.isSolid() && b.blockType()!=BlockTree && b.blockType()!=BlockLeaves;
                }
            }
            if(wall) ++walls;
        }
        if(walls>=5) return h;
        // A roofed shaft or a cliff with no walkable open-sided exit is unsafe too.
        constexpr int width=2*reach+1;
        bool visited[width][width]={};
        struct Step {int dx,dy,z;};
        std::vector<Step> queue{{0,0,h}};
        visited[reach][reach]=true;
        for(size_t n=0;n<queue.size();++n) {
            const auto at=queue[n];
            if (std::abs(at.dx)==reach || std::abs(at.dy)==reach) {
                int open=0;
                for (int ax=-1;ax<=1;++ax) for(int ay=-1;ay<=1;++ay) {
                    int wx=x+at.dx+ax*3,wy=y+at.dy+ay*3;
                    const auto *f=w.getField(wx,wy);
                    if (!f) continue;
                    bool sky=true;
                    for(int z=at.z+4;z<f->m_baseZ+f->m_size && sky;++z) sky=!w.getBlock(wx,wy,z,nullptr).isSolid();
                    open+=sky;
                }
                if (open>=7) return -1;
                continue;
            }
            constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
            for(int i=0;i<4;++i) {
                int nx=at.dx+dx[i],ny=at.dy+dy[i];
                if(visited[nx+reach][ny+reach]) continue;
                const int wx=x+nx,wy=y+ny;
                // Adjacent ground must support a normal player's clearance, not just a head ray.
                for(int z=at.z+1;z>=at.z-1;--z) {
                    if (!w.getBlock(wx,wy,z,nullptr).isSolid()) continue;
                    bool clear=true;
                    for(int hz=1;hz<=3 && clear;++hz) clear=w.getBlock(wx,wy,z+hz,nullptr).blockType()==BlockAir;
                    if(clear) {visited[nx+reach][ny+reach]=true;queue.push_back({nx,ny,z});}
                    break;
                }
            }
        }
        return h;
    }
    return -1;
}

#include "ArrivalStreets.inl"
void World::prepareArrival()
{
    // Generation uses m_spawnPoint as an immutable regional anchor. A player's
    // standing position is a different value and must retain sub-block precision.
    m_obstructedLegacyRoad=-1;
    m_arrivalPosition = plasma::Vector<3,Fixed>(m_spawnPoint);
    if (wick::standalone()) {
        const auto &start=wick::sites[0];
        m_arrivalPosition={Fixed(start.x()-8)+.5f,Fixed(start.y()+56)+.5f,Fixed(start.z)};
        return;
    }
    if (m_name.empty()) return;
    const int cx=int(m_spawnPoint[0]), cy=int(m_spawnPoint[1]);
    auto ensureField=[&](int x,int y) {
        if (!zone(x/256,y/256)) generateZone(x/256,y/256);
        return getField(x,y);
    };
    auto settle=[&](int x,int y,int z) {
        m_arrivalPosition={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z+1)};
    };
    auto outsideSurface=[&](int x,int y) {
        return surface_shrines::exterior(ensureField(x,y));
    };
    if (m_compactSettlements && !m_livingGeography) {
        ensureField(cx,cy);
        const int failedRoad=obstructedLaunchRoad(*this,cx,cy);
        auto *record=getRecord(cx/BlocksPerSceneryRecord,cy/BlocksPerSceneryRecord);
        if (failedRoad>=0 && record && record->kind==Region::Record::SceneryCity) {
            const auto town=wollay::townPlan(record->seed,int(record->center[0]),int(record->center[1]),record->radius);
            // A legacy town has its own footprint and streets. Search its existing
            // avenue, with a five-wide open-air lane continuing in both directions.
            for (int side=0;side<4;++side) for (int out=town.extent-18;out>20;out-=10) {
                int center=-1,prev=-1;
                bool clear=true;
                for (int d=-8;d<=8 && clear;++d) {
                    int row=-1;
                    for (int v=-2;v<=2 && clear;++v) {
                        const auto local=wollay::gatePoint(side,out+d,v);
                        const int wx=wollay::wardX(town,local),wy=wollay::wardY(town,local);
                        const int z=outsideSurface(wx,wy);
                        clear=z>=1 && getBlock(wx,wy,z,nullptr).blockType()==BlockRoad &&
                              (row<0 || std::abs(row-z)<=1) && (prev<0 || std::abs(prev-z)<=1);
                        if (v==0) {row=z;if(d==0) center=z;}
                        else if(row<0) row=z;
                    }
                    prev=row;
                }
                if (clear && center>=1) {
                    const auto point=wollay::gatePoint(side,out,0);
                    settle(wollay::wardX(town,point),wollay::wardY(town,point),center);
                    m_obstructedLegacyRoad=failedRoad;
                    return;
                }
            }
        }
    }
    if (m_livingGeography) {
        // A new traveller wakes in open country, a few hundred blocks from the first
        // town, and finds it on the map. The spot is dry, open to the sky, level enough to
        // stand on, off every road and inside the starting land. Deterministic per world;
        // the host sends it to clients with the seed. Saved positions are untouched.
        generateRegion(cx/BlocksPerRegion,cy/BlocksPerRegion);
        const auto *home=getRecord(cx/BlocksPerSceneryRecord,cy/BlocksPerSceneryRecord);
        int extent=130;
        if(home && home->kind==Region::Record::SceneryCity)
            extent=wollay::townPlan(home->seed,int(home->center[0]),int(home->center[1]),home->radius,true).extent;
        const auto crown=wollay::crownPlan(m_generationSeed,true);
        const int homeLevel=levelAt(Fixed(cx),Fixed(cy));
        const unsigned key=wollay::landHash(unsigned(m_generationSeed)^0x57494c44u,cx/64,cy/64);
        auto openCountry=[&](int x,int y) {
            if(x/BlocksPerSceneryRecord!=cx/BlocksPerSceneryRecord || y/BlocksPerSceneryRecord!=cy/BlocksPerSceneryRecord)return false;
            if(wollay::crownCivicGround(x,y) || wollay::crownColumn(crown,x,y).ground!=wollay::RoadSurface::Wild)return false;
            if(wollay::pilgrimEdge(crown,wollay::crownLocal(crown,x,y))<96)return false;
            if(levelAt(Fixed(x),Fixed(y))>homeLevel+1)return false;
            const float h=terrainHeight(x,y,nullptr);
            if(h<6.f || 1.f-riverDistance(x,y,nullptr)*50.f>-3.f)return false;
            for(int d:{-10,10})
                if(std::abs(terrainHeight(x+d,y,nullptr)-h)>7.f || std::abs(terrainHeight(x,y+d,nullptr)-h)>7.f)return false;
            for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j) {
                const auto *other=getRecord(x/BlocksPerSceneryRecord+i,y/BlocksPerSceneryRecord+j);
                if(!other || other==home || other->kind!=Region::Record::SceneryCity)continue;
                const auto town=wollay::townPlan(other->seed,int(other->center[0]),int(other->center[1]),other->radius,true);
                if((std::max)(std::abs(x-town.cx),std::abs(y-town.cy))<town.extent+220)return false;
            }
            return true;
        };
        auto wildBank=[&](int x,int y) {
            const int z=outsideSurface(x,y);
            if(z<3 || getBlock(x,y,z,nullptr).blockType()==BlockRoad)return false;
            const int above=getBlock(x,y,z+1,nullptr).blockType();
            if(above==BlockWater || above==BlockWet)return false;
            for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b) {
                const int next=outsideSurface(x+a,y+b);
                if(next<1 || std::abs(next-z)>1)return false;
            }
            for(int a=-8;a<=8;a+=4)for(int b=-8;b<=8;b+=4) {
                const int g=outsideSurface(x+a,y+b);
                if(g>=1 && getBlock(x+a,y+b,g,nullptr).blockType()==BlockRoad)return false;
            }
            if(!arrival_streets::bodyFits(*this,x,y,z) ||
               !arrival_streets::outdoorWalk(*this,x,y,z,outsideSurface,false))return false;
            settle(x,y,z);return true;
        };
        // The map reveals Alpha's regions (the landscape cells around each region record's
        // column, World::findNearestRegion). The first town stands at its region's column,
        // but the neighbouring columns can lie only a few thousand blocks off, so a spot on
        // the wrong side of the town woke the traveler where three or four regions meet.
        // Rank every candidate by how far inside the town's region it lies (blocks to the
        // nearest region border, on the same warped point findNearestRegion measures):
        // first only spots at least InteriorWanted inside, nearest-the-middle first, then
        // any spot inside the region, then the old order as a last resort.
        const auto homeCell=findNearestRegion(cx,cy);
        const RegionRecord *homeSite=homeCell[0]>=0 ? getRegionRecord(homeCell[0],homeCell[1]) : nullptr;
        auto interior=[&](int x,int y)->double {
            if(!homeSite)return 0.;
            const auto warp=landscapeOffset(x,y);
            const double px=int(x+warp[0]),py=int(y+warp[1]);
            const double ax=homeSite->column[0],ay=homeSite->column[1];
            double margin=1e9;
            const int rx=x/BlocksPerRegion,ry=y/BlocksPerRegion;
            for(int i=rx-2;i<=rx+2;++i)for(int j=ry-2;j<=ry+2;++j) {
                const RegionRecord *site=getRegionRecord(i,j);
                if(!site || site==homeSite)continue;
                const double bx=site->column[0],by=site->column[1];
                const double gap=std::sqrt((bx-ax)*(bx-ax)+(by-ay)*(by-ay));
                if(gap<1.)continue;
                margin=(std::min)(margin,((px-bx)*(px-bx)+(py-by)*(py-by)-(px-ax)*(px-ax)-(py-ay)*(py-ay))/(2.*gap));
            }
            return margin;
        };
        constexpr double InteriorWanted=1200.,InteriorEnough=2400.;
        struct Spot { double inside; int x,y,order; };
        auto rank=[&](std::vector<Spot> &spots) {
            for(auto &s:spots)s.inside=(std::min)(interior(s.x,s.y),InteriorEnough);
            std::stable_sort(spots.begin(),spots.end(),[](const Spot &a,const Spot &b){return a.inside>b.inside;});
        };
        std::vector<Spot> roadside,rings;
        if(m_marketTerritories>=roadsign::Revision) {
            // Revision 7: wake within sight of a cart road, beside one of the approach
            // signposts about 250 blocks out from the first town, so the signs (not the
            // map) show the way. Generating the town's own zone surveys all its roads.
            ensureField(cx,cy);
            const auto ways=roadsign::approaches(*this,cx/BlocksPerSceneryRecord,cy/BlocksPerSceneryRecord);
            for(size_t n=0;n<ways.size();++n) {
                const auto &way=ways[(n+key%7u)%ways.size()];
                const double nx=-way.uy,ny=way.ux;
                for(int side:{1,-1})for(double off:{36.,48.,62.})for(double along:{0.,-18.,18.}) {
                    const int x=int(std::floor(way.x+nx*side*(way.width+off)+way.ux*along));
                    const int y=int(std::floor(way.y+ny*side*(way.width+off)+way.uy*along));
                    roadside.push_back({0.,x,y,int(roadside.size())});
                }
            }
            rank(roadside);
        }
        for(int ring:{380,440,330,500,560,300}) {
            const int reach=(std::max)(ring,extent+190);
            for(int k=0;k<16;++k) {
                const int bearing=int((key+unsigned(k)*5u)%16u);
                const double angle=(bearing*22.5+double((key>>8)%13))*3.14159265358979/180.0;
                const int x=cx+int(std::lround(std::cos(angle)*reach)),y=cy+int(std::lround(std::sin(angle)*reach));
                rings.push_back({0.,x,y,int(rings.size())});
            }
        }
        rank(rings);
        auto tryRoadside=[&](double least) {
            for(const auto &s:roadside)
                if(s.inside>=least && openCountry(s.x,s.y) && wildBank(s.x,s.y))return true;
            return false;
        };
        auto tryRings=[&](double least) {
            for(const auto &s:rings) {
                if(s.inside<least || !openCountry(s.x,s.y))continue;
                for(const auto &step:{std::make_pair(0,0),std::make_pair(6,0),std::make_pair(-6,0),std::make_pair(0,6),std::make_pair(0,-6)})
                    if(wildBank(s.x+step.first,s.y+step.second))return true;
            }
            return false;
        };
        if(tryRoadside(InteriorWanted) || tryRings(InteriorWanted) ||
           tryRoadside(0.) || tryRings(0.))return;
        std::sort(roadside.begin(),roadside.end(),[](const Spot &a,const Spot &b){return a.order<b.order;});
        std::sort(rings.begin(),rings.end(),[](const Spot &a,const Spot &b){return a.order<b.order;});
        if(tryRoadside(-1e18) || tryRings(-1e18))return;
    }
    if (m_livingGeography) {
        generateRegion(cx/BlocksPerRegion,cy/BlocksPerRegion);
        Region::Record *record=getRecord(cx/BlocksPerSceneryRecord,cy/BlocksPerSceneryRecord);
        if (record && record->kind==Region::Record::SceneryCity) {
            const auto town=wollay::townPlan(record->seed,int(record->center[0]),int(record->center[1]),record->radius);
            const int base=wollay::townPublicFloor(town,int(record->height));
            // Revision 7 gates face the town's roads (organic::Gate), in any direction.
            const bool organicGates=wollay::organic::active(town);
            auto exitPoint=[&](int side,int out,int across)->wollay::WardPoint {
                if(!organicGates) return wollay::gatePoint(side,out,across);
                const auto q=wollay::organic::gateFrame(town,wollay::organic::net(town).gates[size_t(side)],out-town.extent,across);
                return {q.u,q.v};
            };
            const int exits=organicGates?int(wollay::organic::net(town).gates.size()):4;
            for (int side=0;side<exits;++side) for (int offset : {0,-2,2}) {
                const auto start=exitPoint(side,town.extent+19,offset);
                const int sx=wollay::wardX(town,start), sy=wollay::wardY(town,start);
                int arrival=outsideSurface(sx,sy);
                if (arrival<1) continue;
                bool clear=true;
                int previous=arrival;
                for (int out=town.extent+19;out>=town.extent-15 && clear;--out) {
                    int centerHeight=previous;
                    for (int i=-1;i<=1 && clear;++i) {
                        const auto p=exitPoint(side,out,offset+i);
                        const int x=wollay::wardX(town,p), y=wollay::wardY(town,p);
                        ensureField(x,y);
                        // Restrict the search to the street grade. A tower roof or
                        // an underground floor below an empty column cannot pass.
                        const int grade=base+wollay::terraceAt(town,p.u,p.v);
                        int z=grade+1;
                        while (z>=grade-1 && getBlock(x,y,z,nullptr).blockType()!=BlockRoad) --z;
                        clear=z>=grade-1 && std::abs(z-previous)<=1;
                        for (int h=1;clear && h<=5;++h)
                            clear=getBlock(x,y,z+h,nullptr).blockType()==BlockAir;
                        if(clear && i==0)clear=arrival_streets::bodyFits(*this,x,y,z,true);
                        if (i==0) centerHeight=z;
                    }
                    previous=centerHeight;
                }
                if (clear && arrival_streets::bodyFits(*this,sx,sy,arrival)) {
                    settle(sx,sy,arrival);return;
                }
            }
            // A cut or a cart can block the middle avenue while the next
            // street remains open. Follow the finished public road out from
            // well inside the walls, including turns around a saved edit.
            plasma::Vector<3,Fixed> bank;
            if(arrival_streets::gateWalk(*this,town,int(record->height),bank)) {
                m_arrivalPosition=bank;return;
            }
        }
    }
    // A surviving outside road can still serve a town whose gates were all
    // deliberately sealed. It must offer a real walk beyond the standing spot.
    const int distance=m_livingGeography?168:0;
    auto walkBank=[&](int x,int y,bool needRoad) {
        if(x<35 || y<35 || x>=BlocksPerWorld-35 || y>=BlocksPerWorld-35)return false;
        const int z=outsideSurface(x,y);
        if(z<1 || (needRoad && getBlock(x,y,z,nullptr).blockType()!=BlockRoad))return false;
        for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b) {
            const int next=outsideSurface(x+a,y+b);
            if(next<1 || std::abs(next-z)>1)return false;
        }
        if(!arrival_streets::bodyFits(*this,x,y,z) ||
           !arrival_streets::outdoorWalk(*this,x,y,z,outsideSurface,needRoad))return false;
        settle(x,y,z);return true;
    };
    auto perimeter=[&](int x,int y,int radius,int step,bool needRoad) {
        for(int t=-radius;t<=radius;t+=step) {
            if(walkBank(x-radius,y+t,needRoad) || walkBank(x+radius,y+t,needRoad))return true;
            if(t!=-radius && t!=radius && (walkBank(x+t,y-radius,needRoad) || walkBank(x+t,y+radius,needRoad)))return true;
        }
        return false;
    };
    for(int ring=distance;ring<=distance+96;ring+=4)
        if(perimeter(cx,cy,ring,4,m_livingGeography))return;
    // If every local road was removed, try a neighboring settlement before
    // settling on open country. The records are cheap; generate a street
    // only for an existing city record, using its own seed, turn and size.
    if(m_livingGeography) {
        const int rx=cx/BlocksPerSceneryRecord,ry=cy/BlocksPerSceneryRecord;
        for(int ring=1;ring<=2;++ring)for(int dx=-ring;dx<=ring;++dx)for(int dy=-ring;dy<=ring;++dy) {
            if((std::max)(std::abs(dx),std::abs(dy))!=ring)continue;
            generateRegion((rx+dx)/SceneryRecordsPerRegionAxis,(ry+dy)/SceneryRecordsPerRegionAxis);
            const auto *other=getRecord(rx+dx,ry+dy);
            if(!other || other->kind!=Region::Record::SceneryCity || other->level>4)continue;
            const auto town=wollay::townPlan(other->seed,int(other->center[0]),int(other->center[1]),other->radius);
            plasma::Vector<3,Fixed> bank;
            if(arrival_streets::gateWalk(*this,town,int(other->height),bank)){m_arrivalPosition=bank;return;}
        }
    }
    // Probe actual generated land in expanding rings. Nothing is placed in
    // the saved world. A flooded or enclosed island must yield to the next
    // candidate; an unchecked zero-height world anchor is never accepted.
    for(int radius=0;radius<=640;radius+=32) {
        if(perimeter(cx,cy,radius,radius<256?8:24,false))return;
    }
    m_arrivalPosition[2]=Fixed(NoOutdoorArrival);

}

// The box of a marker's voxels: from (x, y, z), which must be the box's lowest corner (no voxel of
// the colour below it in x, y or z), as far as the colour runs along each axis; both corners
// turned by the rotation like placeSprite turns voxels, ordered, and high made exclusive.
bool markerBounds(Sprite *sprite, int x, int y, int z, int rotation, plasma::Vector<3, int> *low,
                  plasma::Vector<3, int> *high)
{
    *low = plasma::Vector<3, int>(x, y, z);
    *high = plasma::Vector<3, int>(x, y, z);
    plasma::Vector<3, unsigned char> color = sprite->voxel(x, y, z);
    if (sprite->voxel(x - 1, y, z) == color)
        return false;
    if (sprite->voxel(x, y - 1, z) == color)
        return false;
    if (sprite->voxel(x, y, z - 1) == color)
        return false;
    for (int i = x; i < sprite->m_size[0]; i++) {
        if (sprite->voxel(i, y, z) != color)
            break;
        (*high)[0] = i;
    }
    for (int j = y; j < sprite->m_size[1]; j++) {
        if (sprite->voxel(x, j, z) != color)
            break;
        (*high)[1] = j;
    }
    for (int k = z; k < sprite->m_size[2]; k++) {
        if (sprite->voxel(x, y, k) != color)
            break;
        (*high)[2] = k;
    }
    int turn = rotation % 4;
    switch (turn) {
    case 1:
        *low = plasma::Vector<3, int>((*low)[1], sprite->m_size[0] - (*low)[0] - 1, (*low)[2]);
        break;
    case 2:
        *low = plasma::Vector<3, int>(sprite->m_size[0] - (*low)[0] - 1, sprite->m_size[1] - (*low)[1] - 1, (*low)[2]);
        break;
    case 3:
        *low = plasma::Vector<3, int>(sprite->m_size[1] - (*low)[1] - 1, (*low)[0], (*low)[2]);
        break;
    }
    switch (turn) {
    case 1:
        *high = plasma::Vector<3, int>((*high)[1], sprite->m_size[0] - (*high)[0] - 1, (*high)[2]);
        break;
    case 2:
        *high =
            plasma::Vector<3, int>(sprite->m_size[0] - (*high)[0] - 1, sprite->m_size[1] - (*high)[1] - 1, (*high)[2]);
        break;
    case 3:
        *high = plasma::Vector<3, int>(sprite->m_size[1] - (*high)[1] - 1, (*high)[0], (*high)[2]);
        break;
    }
    for (int i = 0; i < 3; i++) {
        if ((*low)[i] > (*high)[i])
            std::swap((*low)[i], (*high)[i]);
    }
    (*high)[0]++;
    (*high)[1]++;
    (*high)[2]++;
    return true;
}

void World::RegionRecord::generationRange(int &minimum, int &maximum)
{
    minimum = TemperateMinimumGenerationLevel;
    maximum = TemperateMaximumGenerationLevel;
    if (temperature < 0.2f) {
        minimum = ColdMinimumGenerationLevel;
        maximum = ColdMaximumGenerationLevel;
    }
    if (humidity < 0.2f && temperature > 0.8f) {
        minimum = DesertMinimumGenerationLevel;
        maximum = DesertMaximumGenerationLevel;
    }
    if (humidity > 0.8f && temperature > 0.8f) {
        minimum = JungleMinimumGenerationLevel;
        maximum = JungleMaximumGenerationLevel;
    }
    if (firelands == true) {
        minimum = FirelandsMinimumGenerationLevel;
        maximum = FirelandsMaximumGenerationLevel;
    }
}

plasma::Vector<3, float> World::soilColor(int x, int y)
// Soil palette noise parameters.
{
    float blend = (noise(x * 0.04, y * 0.04) + 1.0f) * 0.5f;
    float blue = noise(x * 0.005 + 45645.0, y * 0.005 + 456456.0) * 120.0f;
    float red = -blue;
    if (red > 0.0f)
        red = 0.0f;
    float light = noise(x * 0.02 + 89648.0, y * 0.02 + 1649.0) * 80.0f + 1.0f;
    // Procedural RGB palette and brightness coefficients for this surface.
    float green = noise(x * 0.005 + 342.0, y * 0.005 + 23423.0) * 30.0f;
    plasma::Vector<3, float> color = plasma::Vector<3, float>(light, 120.0f, light) * blend +
                                     plasma::Vector<3, float>(200.0f, 230.0f, light) * (1.0f - blend);
    color += plasma::Vector<3, float>(red, green, blue);
    return clampColor(color);
}

void World::initCompanion(long long ownerId, Creature *companion)
{
    SequentialBehavior *behavior = new SequentialBehavior;
    behavior->m_behaviors.push_back(new CombatBehavior(20.0f));
    CompanionBehavior *follow = new CompanionBehavior;
    follow->m_ownerId = ownerId;
    behavior->m_behaviors.push_back(follow);
    if (companion->m_behavior)
        delete companion->m_behavior;
    companion->m_entityData.multipliers = Creature::StatMultipliers();
    companion->m_behavior = behavior;
    switch (companion->m_entityData.race) {
    case RaceTurtle:
        companion->m_entityData.multipliers.hp = 300.0f;
        companion->m_entityData.multipliers.armor = 5.0f;
        companion->m_entityData.multipliers.resistance = 5.0f;
        companion->m_entityData.multipliers.damage = 0.1f;
        break;
    case RaceLumenMoth:
    case RaceSpitter:
        companion->m_entityData.classType = ClassMage;
        companion->m_entityData.specialization = SpecializationWater;
        break;
    case RaceMammothCalf:
        companion->m_entityData.multipliers.hp *= 1.5f;
        companion->m_entityData.multipliers.armor *= 1.5f;
        break;
    case RaceSnoutBeetle:
        companion->m_entityData.classType = ClassRanger;
        companion->m_entityData.specialization = SpecializationScout;
        break;
    }
    // A pet is no stronger than its owner's level and grows with the owner's first skill.
    std::map<long long, Creature *>::iterator it = m_creatures.find(ownerId);
    if (it != m_creatures.end() && it->second) {
        Creature *owner = it->second;
        if (companion->m_entityData.level > owner->m_entityData.level)
            companion->m_entityData.level = owner->m_entityData.level;
        companion->m_entityData.ownerId = ownerId;
        companion->m_entityData.multipliers.hp *=
            skillBonus(owner->m_entityData.skillLevels[SkillPetTaming]) * 0.5f + 1.0f;
        owner->m_companionId = companion->m_id;
    }
}

static float segmentDistanceSquared(const plasma::Vector<2, double> &a, const plasma::Vector<2, double> &b,
                                    const plasma::Vector<2, double> &point);

// The distance from a block column, displaced by noise, to the nearest of the roads that join its
// region's record to the four neighbouring records, scaled by 0.0002 (1 when the record is
// missing).
float World::roadNetworkDistance(int x, int y)
{
    // Relief worlds keep only roads with two real ends: cart roads between towns, the
    // Crown roads and the pilgrim lane. Alpha's region-to-region network joined jittered
    // region centres and crossed open country to nowhere.
    if (m_livingGeography && m_marketTerritories >= 6 && shownWorld())
        return 1.0e4f;
    plasma::Vector<2, int> cell = findNearestRegion(x, y);
    RegionRecord *record = getRegionRecord(cell[0], cell[1]);
    if (!record)
        return 1.0f;
    float nearest = -1.0f;
    // Road coordinate warp: fine noise weighted by 0.1 plus broad noise, scaled to 500 blocks.
    plasma::Vector<2, double> point;
    point[0] = (noise(m_coordinateWarpOffsets[2] + x * 0.01, m_coordinateWarpOffsets[3] + y * 0.01) * 0.1 +
                noise(m_coordinateWarpOffsets[0] + x * 0.0005, m_coordinateWarpOffsets[1] + y * 0.0005)) *
                   500.0 +
               x;
    point[1] = (noise(m_coordinateWarpOffsets[6] + x * 0.01, m_coordinateWarpOffsets[7] + y * 0.01) * 0.1 +
                noise(m_coordinateWarpOffsets[4] + x * 0.0005, m_coordinateWarpOffsets[5] + y * 0.0005)) *
                   500.0 +
               y;
    RegionRecord *neighbour;
    int cellX = cell[0];
    int cellY = cell[1];
    neighbour = getRegionRecord(cellX - 1, cellY);
    if (neighbour) {
        float distance = segmentDistanceSquared(plasma::Vector<2, double>(record->column),
                                                plasma::Vector<2, double>(neighbour->column), point);
        if (nearest < 0.0f || nearest > distance)
            nearest = distance;
    }
    neighbour = getRegionRecord(cellX + 1, cellY);
    if (neighbour) {
        float distance = segmentDistanceSquared(plasma::Vector<2, double>(record->column),
                                                plasma::Vector<2, double>(neighbour->column), point);
        if (nearest < 0.0f || nearest > distance)
            nearest = distance;
    }
    neighbour = getRegionRecord(cellX, cellY - 1);
    if (neighbour) {
        float distance = segmentDistanceSquared(plasma::Vector<2, double>(record->column),
                                                plasma::Vector<2, double>(neighbour->column), point);
        if (nearest < 0.0f || nearest > distance)
            nearest = distance;
    }
    neighbour = getRegionRecord(cellX, cellY + 1);
    if (neighbour) {
        float distance = segmentDistanceSquared(plasma::Vector<2, double>(record->column),
                                                plasma::Vector<2, double>(neighbour->column), point);
        if (nearest < 0.0f || nearest > distance)
            nearest = distance;
    }
    if (nearest < 0.0f)
        return 1.0f;
    return nearest * 0.0002f;
}

float World::distanceSquared(const plasma::Vector<2, int> &column, Fixed x, Fixed y)
{
    plasma::Vector<2, Fixed> offset = plasma::Vector<2, Fixed>(column) - plasma::Vector<2, Fixed>(x, y);
    return plasma::Vector<2, float>(offset).squaredLength();
}

plasma::Vector<2, float> World::landscapeOffset(int x, int y)
{
    // Landscape coordinate jitter noise and amplitude.
    plasma::Vector<2, float> offset;
    offset[0] = rowWarpNoise(y) * 3.0f * 256.0f;
    offset[1] = columnWarpNoise(x) * 3.0f * 256.0f;
    return offset;
}

// Blends the firelands flags of the surrounding three-by-three region records, using the same weights as temperature. Missing records give zero; the field stores the result.
float World::blendedFirelands(int x, int y)
{
    int minimumX = (x - BlocksPerRegion) / BlocksPerRegion;
    int minimumY = (y - BlocksPerRegion) / BlocksPerRegion;
    int maximumX = (x + BlocksPerRegion) / BlocksPerRegion;
    int maximumY = (y + BlocksPerRegion) / BlocksPerRegion;
    bool flagged = false;
    for (int i = minimumX; i <= maximumX; i++) {
        for (int j = minimumY; j <= maximumY; j++) {
            RegionRecord *record = getRegionRecord(i, j);
            if (!record)
                return 0.0f;
            if (record->firelands == true) {
                flagged = true;
                break;
            }
        }
    }
    if (!flagged)
        return 0.0f;
    plasma::Vector<2, float> offset = landscapeOffset(x, y);
    int offsetX = (int)(x + offset[0]);
    int offsetY = (int)(y + offset[1]);
    RegionRecord *nearest = 0;
    int nearestDistance = 0;
    for (int i = minimumX; i <= maximumX; i++) {
        for (int j = minimumY; j <= maximumY; j++) {
            RegionRecord *record = getRegionRecord(i, j);
            if (!record)
                return 0.0f;
            int distance = (int)distanceSquared(record->column, offsetX, offsetY);
            if (!nearest || distance < nearestDistance) {
                nearest = record;
                nearestDistance = distance;
            }
        }
    }
    if (!nearest)
        return 0.0f;
    float weights = 0.0f;
    float value = 0.0f;
    for (int i = minimumX; i <= maximumX; i++) {
        for (int j = minimumY; j <= maximumY; j++) {
            RegionRecord *record = getRegionRecord(i, j);
            if (!record)
                return 0.0f;
            int distance = (int)distanceSquared(record->column, offsetX, offsetY);
            float excess = (distance - nearestDistance) * 5e-7f;
            if (excess > 1.0f)
                excess = 1.0f;
            float weight = 1.0f - excess;
            weights += weight;
            if (record->firelands == true)
                value += weight;
        }
    }
    if (weights > 0.0f) {
        // Revision 7: a neighbouring fire-land region never reaches the first town's meadow.
        if (m_livingGeography && m_marketTerritories >= 7)
            return value / weights * (1.0f - wollay::starterMeadow(x, y));
        return value / weights;
    }
    return 0.0f;
}

static float segmentDistanceSquared(const plasma::Vector<2, double> &a, const plasma::Vector<2, double> &b,
                                    const plasma::Vector<2, double> &point)
{
    plasma::Vector<2, double> offset = point - a;
    plasma::Vector<2, double> direction = b - a;
    double lengthSquared = direction[1] * direction[1] + direction[0] * direction[0];
    if (lengthSquared < 1.0e-20f)
        return (float)(offset[0] * offset[0] + offset[1] * offset[1]);
    double fraction = offset.dot(direction) / lengthSquared;
    if (fraction <= 0.0)
        return (float)(offset[0] * offset[0] + offset[1] * offset[1]);
    if (fraction >= 1.0)
        return (float)(point - b).squaredLength();
    direction *= fraction;
    offset -= direction;
    return (float)offset.squaredLength();
}

// Marks the cells of a straight line from one cell to another as hall (type 3); where the line
// changes level, the cell above or below joins it and becomes a stair cell (bit 0).
void Dungeon::carveCorridor(const plasma::Vector<3, int> &from, const plasma::Vector<3, int> &to)
{
    plasma::Vector<3, int> delta = to - from;
    int steps = std::max(std::max(abs(delta[0]), abs(delta[1])), abs(delta[2]));
    if (steps == 0)
        return;
    plasma::Vector<3, int> previous = from;
    for (int i = 0; i <= steps; i++) {
        plasma::Vector<3, int> position = from + delta * i / steps;
        cell(position[0], position[1], position[2]).kind = DungeonCellCorridor;
        if (position[2] < previous[2]) {
            cell(position[0], position[1], position[2] + 1).kind = DungeonCellCorridor;
            cell(position[0], position[1], position[2]).flags |= (1 << DungeonCellFlagStairsUp);
        }
        if (position[2] > previous[2]) {
            cell(position[0], position[1], position[2] - 1).kind = DungeonCellCorridor;
            cell(position[0], position[1], position[2] - 1).flags |= (1 << DungeonCellFlagStairsUp);
        }
        previous = position;
    }
}

// Marks a room's cells as hall (type 3); half the rooms get a carpet (bit 1) on part of the floor,
// and on request a raised platform (type 2) inside the walls.
void Dungeon::addRoom(const plasma::Vector<3, int> &position, const plasma::Vector<3, int> &size, bool platform)
{
    if (size[0] < 1 || size[1] < 1 || size[2] < 1)
        return;
    for (int x = position[0]; x < position[0] + size[0]; x++)
        for (int y = position[1]; y < position[1] + size[1]; y++)
            for (int z = position[2]; z < position[2] + size[2]; z++)
                cell(x, y, z).kind = DungeonCellCorridor;
    if (rand() % 2) {
        int carpetX = rand() % size[0] + 1;
        int carpetY = rand() % size[1] + 1;
        int startX = position[0];
        int startY = position[1];
        if (size[0] - carpetX > 0)
            startX += rand() % (size[0] - carpetX + 1);
        if (size[1] - carpetY > 0)
            startY += rand() % (size[1] - carpetY + 1);
        for (int x = startX; x < startX + carpetX; x++)
            for (int y = startY; y < startY + carpetY; y++)
                cell(x, y, position[2]).flags |= (1 << DungeonCellFlagCarpet);
    }
    if (platform && size[0] > 2 && size[1] > 2) {
        int platformX = rand() % (size[0] - 2) + 1;
        int platformY = rand() % (size[1] - 2) + 1;
        int startX = position[0] + 1;
        int startY = position[1] + 1;
        if (size[0] - platformX > 1)
            startX += rand() % (size[0] - platformX - 1);
        if (size[1] - platformY > 1)
            startY += rand() % (size[1] - platformY - 1);
        for (int x = startX; x < startX + platformX; x++)
            for (int y = startY; y < startY + platformY; y++)
                for (int z = position[2]; z < position[2] + size[2]; z++)
                    cell(x, y, z).kind = DungeonCellStairColumn;
    }
}

// Controls how green stone becomes: the column's humidity scaled by noise and clamped from zero to one.
float World::colorBlend(int x, int y, int z, Zone *zone)
{
    // Stone green-tint noise frequencies/channels and gain/bias.
    return std::max(0.0f,
                    std::min(1.0f, terrainHumidity(x, y, zone) * ((noise(y * 0.2f + 534.0f, z * 0.2f + 13.0f) * 0.1f +
                                                                   noise(x * 0.05 + 4343.0, z * 0.1 + 84734.0)) *
                                                                      0.7f +
                                                                  0.2f)));
}

// How densely plants grow at a block column (0..1): ridged noise, thinned by rivers, roads and
// record centres, cleared or ringed by some record kinds.
float World::vegetationDensity(int x, int y, Zone *zone)
// Vegetation ridge/patch noise parameters.
{
    float *memo=columnCacheHere().slot(columnCacheHere().vegetation,this,x,y);
    if(memo && *memo==*memo) return *memo;
    const float result=[&]()->float {
    NOVA_GEN_SPAN(DVegetation);
    float ridge = noise(x * 0.01, y * 0.01);
    float edge = 1.0f - ridge * ridge;
    float patches = (float)fabs(
        noise(m_vegetationNoiseOffsets[0] + x * 0.01 + 843.0, m_vegetationNoiseOffsets[1] + y * 0.01 + 984.0) * 0.1f +
        noise(x * 0.0025 + m_vegetationNoiseOffsets[0], y * 0.0025 + m_vegetationNoiseOffsets[1]));
    float density = (1.0f - patches * ((1.0f - edge * edge) * 1.3f + 2.0f)) *
                    (noise(x * 0.005 + 94.0, y * 0.005 + 874.0) * 0.4f + 0.6f);
    if (m_livingGeography && m_marketTerritories >= 7 && shownWorld())
        density = relief::grove(m_generationSeed, x, y, density); // groves and glades near the start
    Region::Record *record = getRecord(x / BlocksPerSceneryRecord, y / BlocksPerSceneryRecord);
    if (record && (record->kind == Region::Record::SceneryCanyon || record->kind == Region::Record::SceneryValley)) {
        // Dense towards the record's centre, thinning out at its edge.
        float distance = record->shapeDistance(Fixed(x), Fixed(y));
        float rise = 0.5f;
        if (density >= 1.0f)
            rise = 0.0f;
        else if (density + 0.5f > 1.0f)
            // Vegetation canyon annulus and lake/ruins clearing radii.
            rise = 1.0f - density;
        if (distance <= 0.36f) {
            float t = (1.0f - distance / 0.36f) * 1.5f;
            if (t > 1.0f)
                t = 1.0f;
            t *= t;
            density = (rise + density) * (1.0f - t) + t * 0.0f;
        } else if (distance < 1.0f) {
            float u = ((float)sqrt(distance) - 0.6f) / (1.0f - 0.6f);
            u = 1.0f - u * u;
            density += u * u * rise;
        }
    }
    if (density < 0.0f) {
        density = 0.0f;
    } else {
        float river = riverDistance(x, y, zone) * 2.0f;
        if (river > 1.0f)
            river = 1.0f;
        float dry = smoothStep(river) * density;
        float road = roadDistance(x, y, zone);
        if (road > 1.0f)
            road = 1.0f;
        float open = smoothStep(road) * dry;
        float influence = recordInfluence(x, y) * 2.0f;
        if (influence > 1.0f)
            influence = 1.0f;
        float clear = 1.0f - smoothStep(influence);
        density = clear * clear * clear * open;
    }
    if (record) {
        if (record->kind == Region::Record::SceneryMountain) {
            float inside = 1.0f - record->shapeDistance(Fixed(x), Fixed(y));
            float square = 0.0f >= inside ? 0.0f : inside * inside;
            return smoothStep(density) + square;
        }
        if (record->kind == Region::Record::SceneryPortal && record->radius > 0.0f) {
            plasma::Vector<2, float> offset(record->center - plasma::Vector<2, Fixed>(x, y));
            float ratio = offset.squaredLength() / (record->radius * record->radius);
            if (ratio < 1.0f)
                density *= 1.0f - (1.0f - ratio) * (1.0f - ratio);
        }
        if (record->kind == Region::Record::SceneryLake || record->kind == Region::Record::SceneryRuins) {
            // Vegetation canyon annulus and lake/ruins clearing radii.
            float distance = record->shapeDistance(Fixed(x), Fixed(y));
            if (distance <= 0.25f) {
                density = 0.0f;
            } else if (distance < 1.0f) {
                float q = ((float)sqrt(distance) - 0.5f) * 2.0f;
                q = 1.0f - q * q;
                density *= 1.0f - q * q;
            }
        }
    }
    return smoothStep(density);
    }();
    if(memo) *memo=result;
    return result;
}

#ifndef CUBE_SERVER
// The share of the region records around block column (x, y) below sea level (a negative base
// height), blended like blendedFirelands, whose body this is but for the test (0 when none of the
// 3 x 3 records is, or a record is missing). Cube only: the sky's lighting reads the weighted
// ocean share.
float World::oceanShare(int x, int y)
{
    int minimumX = (x - BlocksPerRegion) / BlocksPerRegion;
    int minimumY = (y - BlocksPerRegion) / BlocksPerRegion;
    int maximumX = (x + BlocksPerRegion) / BlocksPerRegion;
    int maximumY = (y + BlocksPerRegion) / BlocksPerRegion;
    bool ocean = false;
    for (int i = minimumX; i <= maximumX; i++) {
        for (int j = minimumY; j <= maximumY; j++) {
            RegionRecord *record = getRegionRecord(i, j);
            if (!record)
                return 0.0f;
            if (record->height < 0) {
                ocean = true;
                break;
            }
        }
    }
    if (!ocean)
        return 0.0f;
    plasma::Vector<2, float> offset = landscapeOffset(x, y);
    int offsetX = (int)(x + offset[0]);
    int offsetY = (int)(y + offset[1]);
    RegionRecord *nearest = 0;
    int nearestDistance = 0;
    for (int i = minimumX; i <= maximumX; i++) {
        for (int j = minimumY; j <= maximumY; j++) {
            RegionRecord *record = getRegionRecord(i, j);
            if (!record)
                return 0.0f;
            int distance = (int)distanceSquared(record->column, offsetX, offsetY);
            if (!nearest || distance < nearestDistance) {
                nearest = record;
                nearestDistance = distance;
            }
        }
    }
    if (!nearest)
        return 0.0f;
    float weights = 0.0f;
    float value = 0.0f;
    for (int i = minimumX; i <= maximumX; i++) {
        for (int j = minimumY; j <= maximumY; j++) {
            RegionRecord *record = getRegionRecord(i, j);
            if (!record)
                return 0.0f;
            int distance = (int)distanceSquared(record->column, offsetX, offsetY);
            float excess = (distance - nearestDistance) * 5e-7f;
            if (excess > 1.0f)
                excess = 1.0f;
            float weight = 1.0f - excess;
            weights += weight;
            if (record->height < 0)
                value += weight;
        }
    }
    if (weights > 0.0f)
        return value / weights;
    return 0.0f;
}
#endif

void World::clearRegionPopulationState(ServerUpdates *updates)
{
    if (!m_client) {
        for (int x = 0; x < 1024; ++x) {
            for (int y = 0; y < 1024; ++y) {
                Region *region = m_regions[x][y];
                if (region)
                    region->m_populated = false;
            }
        }
    }
}

namespace {
enum {
    WallPlantChanceDenominator = 5
};
enum {
    WallPlantVariantCount = 3
};
enum {
    AdapterResidentLevel = 20
};
}

// Builds a sprite into the world as blocks: the sprite's voxels turned by rotation quarter turns,
// with origin at position and the margins cropped (left, top, right, bottom before the turn). With
// foundation, the column under each bottom voxel is filled down to the ground. Empty voxels
// between a column's lowest and highest voxel become interior air. In the building styles (1..7,
// 9..15), voxels of marker colours become zone objects (doors, beds, lamps, chests and the like,
// measured from the marker's voxels), plants, or a creature, and leave interior air behind. When
// updates is given, every block placed is also queued for the clients.
void World::placeSprite(Sprite *sprite, const plasma::Vector<3, int> &position, int rotation, int blockType, int style,
                        Zone *zone, bool foundation, const plasma::Vector<4, int> &margins, ServerUpdates *updates)
{
    int sizeX = sprite->m_size[0];
    int sizeY = sprite->m_size[1];
    if (rotation % 2 != 0)
        std::swap(sizeX, sizeY);
    plasma::Vector<3, int> origin = position;
    if (zone) {
        if (origin[0] + sizeX <= zone->m_position[0] * BlocksPerZone ||
            origin[1] + sizeY <= zone->m_position[1] * BlocksPerZone ||
            origin[0] >= zone->m_position[0] * BlocksPerZone + BlocksPerZone ||
            origin[1] >= zone->m_position[1] * BlocksPerZone + BlocksPerZone)
            return;
    }
    if(zone && zone->m_plotBeingBuilt>=0 && sizeX>0 && sizeY>0) {
        // Eaves and the original rotated entrance stair can extend past the general
        // plot inset. Capture the actual native kit that this house emitted.
        auto &lot=zone->m_builtParcels[zone->m_plotBeingBuilt];
        lot[0]=(std::min)(lot[0],int(origin[0])); lot[1]=(std::min)(lot[1],int(origin[1]));
        lot[2]=(std::max)(lot[2],int(origin[0])+sizeX-1); lot[3]=(std::max)(lot[3],int(origin[1])+sizeY-1);
    }
    float temperature = terrainTemperature(position[0], position[1], zone);
    bool tintedRoof = false;
    plasma::Vector<3,unsigned char> roofColor;
    if (zone && style == PlacementHouse && blockType == 14) {
        auto *r = getRecord(zone->m_position[0]/8,zone->m_position[1]/8);
        if (r && r->kind == Region::Record::SceneryCity && wollay::townSize(r->radius)==wollay::Capital) {
            auto town = wollay::townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius);
            roofColor = wollay::civicRoof(town.key);
            tintedRoof = true;
        }
    }
    int startX = 0;
    int startY = 0;
    int endX = sprite->m_size[0];
    int endY = sprite->m_size[1];
    int turn = rotation % 4;
    switch (turn) {
    case 0:
        startX = margins[0];
        startY = margins[1];
        endX -= margins[2];
        endY -= margins[3];
        break;
    case 3:
        startX = margins[1];
        startY = margins[2];
        endX -= margins[3];
        endY -= margins[0];
        break;
    case 2:
        startX = margins[2];
        startY = margins[3];
        endX -= margins[0];
        endY -= margins[1];
        break;
    case 1:
        startX = margins[3];
        startY = margins[0];
        endX -= margins[1];
        endY -= margins[2];
        break;
    }
    plasma::Vector<3, int> column;
    for (int i = startX; i < endX; i++) {
        for (int j = startY; j < endY; j++) {
            // The column's lowest and highest voxel.
            int lowest = sprite->m_size[2];
            int highest = 0;
            for (int k = 0; k < sprite->m_size[2]; k++) {
                if (sprite->voxel(i, j, k) != Sprite::s_emptyVoxel) {
                    lowest = std::min(k, lowest);
                    highest = std::max(k, highest);
                }
            }
            if (foundation && sprite->voxel(i, j, 0) != Sprite::s_emptyVoxel) {
                switch (turn) {
                case 0:
                    column = plasma::Vector<3, int>(origin[0] + i, origin[1] + j, origin[2]);
                    break;
                case 1:
                    column = plasma::Vector<3, int>(origin[0] + j, origin[1] + sprite->m_size[0] - i - 1, origin[2]);
                    break;
                case 2:
                    column = plasma::Vector<3, int>(origin[0] + sprite->m_size[0] - i - 1,
                                                    origin[1] + sprite->m_size[1] - j - 1, origin[2]);
                    break;
                case 3:
                    column = plasma::Vector<3, int>(origin[0] + sprite->m_size[1] - j - 1, origin[1] + i, origin[2]);
                    break;
                }
                Field *field = getField(column[0], column[1], zone);
                if (field) {
                    for (int z = origin[2] - 1; z > field->m_baseZ; z--) {
                        if (getBlock(column[0], column[1], z, zone).isSolid())
                            break;
                        setBlock(column[0], column[1], z, Block(sprite->voxel(i, j, 0), BlockBuilding), zone);
                    }
                }
            }
            for (int k = sprite->m_size[2] - 1; k >= 0; k--) {
                plasma::Vector<3, int> target;
                switch (turn) {
                case 0:
                    target = plasma::Vector<3, int>(origin[0] + i, origin[1] + j, origin[2] + k);
                    break;
                case 1:
                    target =
                        plasma::Vector<3, int>(origin[0] + j, origin[1] + sprite->m_size[0] - i - 1, origin[2] + k);
                    break;
                case 2:
                    target = plasma::Vector<3, int>(origin[0] + sprite->m_size[0] - i - 1,
                                                    origin[1] + sprite->m_size[1] - j - 1, origin[2] + k);
                    break;
                case 3:
                    target =
                        plasma::Vector<3, int>(origin[0] + sprite->m_size[1] - j - 1, origin[1] + i, origin[2] + k);
                    break;
                }
                plasma::Vector<3, unsigned char> &color = sprite->voxel(i, j, k);
                if (color == Sprite::s_emptyVoxel) {
                    // A hollow inside the sprite. Air/water stored RGB palette.
                    if (k > lowest && k < highest) {
                        Block air(plasma::Vector<3, unsigned char>(255, 255, 255),
                                  (1 << BlockFlagUnderwater) | (1 << BlockFlagInterior));
                        if (updates) {
                            ServerUpdates::BlockPacket packet;
                            packet.position = target;
                            packet.block = air;
                            updates->blocks.push_back(packet);
                        }
                        setBlock(target[0], target[1], target[2], air, zone);
                    }
                    continue;
                }
                // Solid blocks inside buildings stay.
                if ((getBlock(target[0], target[1], target[2], zone).type & (1 << BlockFlagInterior)) &&
                    getBlock(target[0], target[1], target[2], zone).isSolid())
                    continue;
                // Sprite marker RGB palette.
                if (style == PlacementHouse || style == PlacementInn || style == PlacementAnalyzer ||
                    style == PlacementItemShop || style == PlacementWeaponShop || style == PlacementArmorShop ||
                    style == PlacementAdapter || style == PlacementWarriorHall || style == PlacementRangerHall ||
                    style == PlacementRogueHall || style == PlacementMageHall || style == PlacementSmithy ||
                    style == PlacementCarpentersShop || style == PlacementWeavingMill) {
                    if (color == plasma::Vector<3, unsigned char>(255, 0, 0)) {
                        // A door (type 2 in style 7).
                        Zone::Object door;
                        if (objectFromVoxels(sprite, origin, rotation, i, j, k, &door)) {
                            door.type = style == PlacementAdapter ? StaticObjectBigDoor : StaticObjectDoor;
                            zone->m_objects.push_back(door);
                        }
                        Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                        if (updates) {
                            ServerUpdates::BlockPacket packet;
                            packet.position = target;
                            packet.block = air;
                            updates->blocks.push_back(packet);
                        }
                        setBlock(target[0], target[1], target[2], air, zone);
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(0, 255, 0)) {
                        Zone::Object object;
                        if (objectFromVoxels(sprite, origin, rotation, i, j, k, &object)) {
                            object.type = StaticObjectWindow;
                            zone->m_objects.push_back(object);
                        }
                        Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                        if (updates) {
                            ServerUpdates::BlockPacket packet;
                            packet.position = target;
                            packet.block = air;
                            updates->blocks.push_back(packet);
                        }
                        setBlock(target[0], target[1], target[2], air, zone);
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(0, 127, 127)) {
                        // A plant on wet, open ground now and then.
                        if (temperature <= 0.5f || getBlock(target[0], target[1], target[2], zone).isSolid())
                            continue;
                        if (rand() % WallPlantChanceDenominator == 0) {
                            Zone::Plant plant;
                            plant.type = rand() % WallPlantVariantCount + PlantIvy;
                            plant.position =
                                plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.503, 0.503, 0.003);
                            plant.scale = 0.15f;
                            plant.rotation = (float)(rotation * -90);
                            plant.flags = 0;
                            zone->m_plants.push_back(plant);
                        }
                        Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                        if (updates) {
                            ServerUpdates::BlockPacket packet;
                            packet.position = target;
                            packet.block = air;
                            updates->blocks.push_back(packet);
                        }
                        setBlock(target[0], target[1], target[2], air, zone);
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(255, 127, 0)) {
                        // Two objects of types 19 and 20 side by side.
                        Zone::Object first;
                        first.type = StaticObjectBed;
                        first.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                        // Object layout: per-axis dimensions and placement offsets for this model.
                        first.rotation = 0;
                        first.size = plasma::Vector<3, float>(2.0f, 3.0f, 1.0f);
                        zone->m_objects.push_back(first);
                        Zone::Object second;
                        second.type = StaticObjectBedTable;
                        second.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(2.25, 0.5, 0);
                        second.rotation = 0;
                        second.size = plasma::Vector<3, float>(1.0f, 1.0f, 1.0f);
                        zone->m_objects.push_back(second);
                        if (k > lowest && k < highest) {
                            Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                            if (updates) {
                                ServerUpdates::BlockPacket packet;
                                packet.position = target;
                                packet.block = air;
                                updates->blocks.push_back(packet);
                            }
                            setBlock(target[0], target[1], target[2], air, zone);
                        }
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(255, 127, 127)) {
                        Zone::Object object;
                        object.type = rand() % 3 + StaticObjectShelf1;
                        object.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                        object.rotation = rotation;
                        object.size = plasma::Vector<3, float>(2.0f, 3.0f, 1.0f);
                        zone->m_objects.push_back(object);
                        if (k > lowest && k < highest) {
                            Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                            if (updates) {
                                ServerUpdates::BlockPacket packet;
                                packet.position = target;
                                packet.block = air;
                                updates->blocks.push_back(packet);
                            }
                            setBlock(target[0], target[1], target[2], air, zone);
                        }
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(127, 127, 0)) {
                        Zone::Object table;
                        table.type = StaticObjectTable;
                        table.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                        table.rotation = rand() % 4;
                        table.size = plasma::Vector<3, float>(3.0f, 3.0f, 1.0f);
                        zone->m_objects.push_back(table);
                        // Type 16 on either side of it.
                        Zone::Object seat;
                        // Object layout: per-axis dimensions and placement offsets for this model.
                        seat.type = StaticObjectStool;
                        seat.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(2.7, 0.5, 0);
                        seat.rotation = rand() % 4;
                        seat.size = plasma::Vector<3, float>(1.0f, 1.0f, 0.5f);
                        zone->m_objects.push_back(seat);
                        seat.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(-1.7, 0.5, 0);
                        zone->m_objects.push_back(seat);
                        // Drawn after the second copy is stored: it changes nothing.
                        seat.rotation = rand() % 4;
                        if (k > lowest && k < highest) {
                            Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                            if (updates) {
                                ServerUpdates::BlockPacket packet;
                                packet.position = target;
                                packet.block = air;
                                updates->blocks.push_back(packet);
                            }
                            setBlock(target[0], target[1], target[2], air, zone);
                        }
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(255, 255, 0)) {
                        // A lamp.
                        Zone::Plant lamp;
                        lamp.type = PlantLantern02;
                        // Marker lantern warm-light RGB palette.
                        lamp.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                        lamp.color = plasma::Vector<3, float>(0.6f, 0.5f, 0.4f);
                        lamp.scale = 0.1f;
                        lamp.rotation = 0.0f;
                        lamp.flags = (1 << PlantFlagEmissive);
                        zone->m_plants.push_back(lamp);
                        if (k > lowest && k < highest) {
                            Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                            if (updates) {
                                ServerUpdates::BlockPacket packet;
                                packet.position = target;
                                packet.block = air;
                                updates->blocks.push_back(packet);
                            }
                            setBlock(target[0], target[1], target[2], air, zone);
                        }
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(63, 0, 0)) {
                        Zone::Plant plant;
                        plant.type = PlantCrest1;
                        plant.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0.5);
                        plant.scale = 0.065f;
                        plant.rotation = (float)(rotation * -90);
                        plant.flags = 0;
                        zone->m_plants.push_back(plant);
                        if (k > lowest && k < highest) {
                            Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                            if (updates) {
                                ServerUpdates::BlockPacket packet;
                                packet.position = target;
                                packet.block = air;
                                updates->blocks.push_back(packet);
                            }
                            setBlock(target[0], target[1], target[2], air, zone);
                        }
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(0, 0, 255)) {
                        // A plant of the style's kind, turned with the sprite.
                        if (style == PlacementInn) {
                            Zone::Plant plant;
                            plant.type = PlantInnSign;
                            plant.position =
                                plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, -0.5);
                            plant.scale = 0.1f;
                            plant.rotation = (float)((-1 - rotation) * 90);
                            plant.flags = 0;
                            zone->m_plants.push_back(plant);
                        } else if (style == PlacementAnalyzer) {
                            Zone::Plant plant;
                            plant.type = PlantIdentifierSign;
                            plant.position =
                                plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, -0.5);
                            plant.scale = 0.1f;
                            plant.rotation = (float)((-1 - rotation) * 90);
                            plant.flags = 0;
                            zone->m_plants.push_back(plant);
                        } else if (style == PlacementItemShop) {
                            Zone::Plant plant;
                            plant.type = PlantShopSign;
                            plant.position =
                                plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, -0.5);
                            plant.scale = 0.1f;
                            plant.rotation = (float)((-1 - rotation) * 90);
                            plant.flags = 0;
                            zone->m_plants.push_back(plant);
                        } else if (style == PlacementArmorShop) {
                            Zone::Plant plant;
                            plant.type = PlantArmorShopSign;
                            plant.position =
                                plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, -0.5);
                            plant.scale = 0.1f;
                            plant.rotation = (float)((-1 - rotation) * 90);
                            plant.flags = 0;
                            zone->m_plants.push_back(plant);
                        } else if (style == PlacementWeaponShop) {
                            Zone::Plant plant;
                            plant.type = PlantWeaponShopSign;
                            plant.position =
                                plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, -0.5);
                            plant.scale = 0.1f;
                            plant.rotation = (float)((-1 - rotation) * 90);
                            plant.flags = 0;
                            zone->m_plants.push_back(plant);
                        } else if (style == PlacementSmithy) {
                            Zone::Plant plant;
                            plant.type = PlantSmithySign;
                            plant.position =
                                plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, -0.5);
                            plant.scale = 0.1f;
                            plant.rotation = (float)((-1 - rotation) * 90);
                            plant.flags = 0;
                            zone->m_plants.push_back(plant);
                        } else if (style == PlacementCarpentersShop) {
                            Zone::Plant plant;
                            plant.type = PlantCarpentersshopSign;
                            plant.position =
                                plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, -0.5);
                            plant.scale = 0.1f;
                            plant.rotation = (float)((-1 - rotation) * 90);
                            plant.flags = 0;
                            zone->m_plants.push_back(plant);
                        } else if (style == PlacementWeavingMill) {
                            Zone::Plant plant;
                            plant.type = PlantWeavingmillSign;
                            plant.position =
                                plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, -0.5);
                            plant.scale = 0.1f;
                            plant.rotation = (float)((-1 - rotation) * 90);
                            plant.flags = 0;
                            zone->m_plants.push_back(plant);
                        }
                        if (k > lowest && k < highest) {
                            Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                            if (updates) {
                                ServerUpdates::BlockPacket packet;
                                packet.position = target;
                                packet.block = air;
                                updates->blocks.push_back(packet);
                            }
                            setBlock(target[0], target[1], target[2], air, zone);
                        }
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(255, 0, 255)) {
                        if (temperature <= 0.5f)
                            continue;
                        Zone::Object object;
                        if (objectFromVoxels(sprite, origin, rotation, i, j, k, &object)) {
                            object.type = rand() % 3 + StaticObjectFlowerBox1;
                            zone->m_objects.push_back(object);
                        }
                        if (k > lowest && k < highest) {
                            Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                            if (updates) {
                                ServerUpdates::BlockPacket packet;
                                packet.position = target;
                                packet.block = air;
                                updates->blocks.push_back(packet);
                            }
                            setBlock(target[0], target[1], target[2], air, zone);
                        }
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(0, 255, 255)) {
                        if (style == PlacementSmithy) {
                            Zone::Object object;
                            object.type = StaticObjectFurnace;
                            object.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                            // Object layout: per-axis dimensions and placement offsets for this model.
                            object.rotation = -rotation;
                            object.size = plasma::Vector<3, float>(3.0f, 3.0f, 6.0f);
                            zone->m_objects.push_back(object);
                            if (k > lowest && k < highest) {
                                Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                                if (updates) {
                                    ServerUpdates::BlockPacket packet;
                                    packet.position = target;
                                    packet.block = air;
                                    updates->blocks.push_back(packet);
                                }
                                setBlock(target[0], target[1], target[2], air, zone);
                            }
                        } else if (style == PlacementCarpentersShop) {
                            Zone::Object object;
                            object.type = StaticObjectSaw;
                            object.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                            object.rotation = -rotation;
                            object.size = plasma::Vector<3, float>(1.5f, 1.5f, 1.0f);
                            zone->m_objects.push_back(object);
                            if (k > lowest && k < highest) {
                                Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                                if (updates) {
                                    ServerUpdates::BlockPacket packet;
                                    packet.position = target;
                                    packet.block = air;
                                    updates->blocks.push_back(packet);
                                }
                                setBlock(target[0], target[1], target[2], air, zone);
                            }
                        } else if (style == PlacementWeavingMill) {
                            Zone::Object object;
                            object.type = StaticObjectSpinningWheel;
                            object.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                            object.rotation = -rotation;
                            object.size = plasma::Vector<3, float>(1.5f, 1.5f, 1.0f);
                            zone->m_objects.push_back(object);
                            if (k > lowest && k < highest) {
                                Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                                if (updates) {
                                    ServerUpdates::BlockPacket packet;
                                    packet.position = target;
                                    packet.block = air;
                                    updates->blocks.push_back(packet);
                                }
                                setBlock(target[0], target[1], target[2], air, zone);
                            }
                        } else {
                            // A training target (an aiming dummy in style 10).
                            Spawn *dummy = new Spawn;
                            dummy->hostilityType = HostilityAttackableObject;
                            dummy->race = style == PlacementRangerHall ? RaceAim : RaceDummy;
                            dummy->rotation = (float)((2 - rotation) * 90);
                            dummy->position = plasma::Vector<3, Fixed>(target) +
                                              plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.5f, 0.5f, 0.5f));
                            dummy->level = levelAt(Fixed(target[0]), Fixed(target[1]));
                            zone->m_spawns.push_back(dummy);
                            Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                            if (updates) {
                                ServerUpdates::BlockPacket packet;
                                packet.position = target;
                                packet.block = air;
                                updates->blocks.push_back(packet);
                            }
                            setBlock(target[0], target[1], target[2], air, zone);
                        }
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(0, 0, 127)) {
                        if (style != PlacementSmithy)
                            continue;
                        Zone::Object object;
                        object.type = StaticObjectCustomizationBench;
                        object.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                        // Object layout: per-axis dimensions and placement offsets for this model.
                        object.rotation = -rotation;
                        object.size = plasma::Vector<3, float>(1.8f, 1.8f, 1.2f);
                        zone->m_objects.push_back(object);
                        Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                        if (updates) {
                            ServerUpdates::BlockPacket packet;
                            packet.position = target;
                            packet.block = air;
                            updates->blocks.push_back(packet);
                        }
                        setBlock(target[0], target[1], target[2], air, zone);
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(0, 255, 127)) {
                        if (style == PlacementSmithy) {
                            Zone::Object object;
                            object.type = StaticObjectAnvil;
                            object.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                            object.rotation = -rotation;
                            object.size = plasma::Vector<3, float>(1.0f, 1.0f, 1.0f);
                            zone->m_objects.push_back(object);
                            if (k > lowest && k < highest) {
                                Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                                if (updates) {
                                    ServerUpdates::BlockPacket packet;
                                    packet.position = target;
                                    packet.block = air;
                                    updates->blocks.push_back(packet);
                                }
                                setBlock(target[0], target[1], target[2], air, zone);
                            }
                        } else if (style == PlacementCarpentersShop) {
                            Zone::Object object;
                            object.type = StaticObjectWorkbench;
                            object.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                            object.rotation = -rotation;
                            object.size = plasma::Vector<3, float>(1.8f, 1.8f, 1.2f);
                            zone->m_objects.push_back(object);
                            if (k > lowest && k < highest) {
                                Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                                if (updates) {
                                    ServerUpdates::BlockPacket packet;
                                    packet.position = target;
                                    packet.block = air;
                                    updates->blocks.push_back(packet);
                                }
                                setBlock(target[0], target[1], target[2], air, zone);
                            }
                        } else if (style == PlacementWeavingMill) {
                            Zone::Object object;
                            object.type = StaticObjectLoom;
                            object.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                            object.rotation = -rotation;
                            object.size = plasma::Vector<3, float>(1.5f, 1.5f, 3.0f);
                            zone->m_objects.push_back(object);
                            if (k > lowest && k < highest) {
                                Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                                if (updates) {
                                    ServerUpdates::BlockPacket packet;
                                    packet.position = target;
                                    packet.block = air;
                                    updates->blocks.push_back(packet);
                                }
                                setBlock(target[0], target[1], target[2], air, zone);
                            }
                        }
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(0, 127, 0)) {
                        Zone::Object object;
                        object.type = rand() % StaticObjectVaseCount + StaticObjectVase1;
                        object.position = plasma::Vector<3, Fixed>(target) + plasma::Vector<3, Fixed>(0.5, 0.5, 0);
                        object.rotation = rand() % 4;
                        if (object.type < StaticObjectVase5)
                            object.size = plasma::Vector<3, float>(0.5f, 0.5f, 0.5f);
                        else
                            object.size = plasma::Vector<3, float>(1.0f, 1.0f, 1.0f);
                        zone->m_objects.push_back(object);
                        if (k > lowest && k < highest) {
                            Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                            if (updates) {
                                ServerUpdates::BlockPacket packet;
                                packet.position = target;
                                packet.block = air;
                                updates->blocks.push_back(packet);
                            }
                            setBlock(target[0], target[1], target[2], air, zone);
                        }
                        continue;
                    }
                    if (color == plasma::Vector<3, unsigned char>(127, 0, 127)) {
                        // A resident: the style decides the class and, for styles 9..12, an outfit of level 20.
                        Spawn *resident = new Spawn;
                        resident->hostilityType = HostilityFriendlyNpc;
                        resident->race = rand() % (RaceHumanFemale - RaceElfMale + 1);
                        resident->rotation = (float)((2 - rotation) * 90);
                        resident->position = plasma::Vector<3, Fixed>(target) +
                                             plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.5f, 0.5f, 0.5f));
                        resident->equipment.chest.category = ItemCategoryChest;
                        resident->equipment.chest.id = 0;
                        resident->equipment.chest.material = ItemMaterialClothing;
                        resident->level = levelAt(Fixed(target[0]), Fixed(target[1]));
                        switch (style) {
                        case PlacementAnalyzer:
                            resident->classType = ClassAnalyzer;
                            break;
                        case PlacementSmithy:
                            resident->classType = ClassSmith;
                            break;
                        case PlacementCarpentersShop:
                            resident->classType = ClassCarpenter;
                            break;
                        case PlacementWeavingMill:
                            resident->classType = ClassTailor;
                            break;
                        case PlacementAdapter:
                            resident->level = AdapterResidentLevel;
                            resident->race = rand() % 2 + 2;
                            resident->classType = ClassAdapter;
                            break;
                        case PlacementWarriorHall:
                            resident->appearance.appearanceFlags = (1 << AppearanceFlagClassMaster);
                            resident->level = 20;
                            resident->race = RaceHumanMale;
                            resident->classType = ClassWarrior;
                            resident->equipment.weaponRight.category = ItemCategoryWeapon;
                            resident->equipment.weaponRight.id =
                                rand() % (WeaponGreatmace - WeaponGreatsword + 1) + WeaponGreatsword;
                            resident->equipment.weaponRight.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.weaponRight.level = (short)resident->level;
                            resident->equipment.weaponRight.material = ItemMaterialIron;
                            resident->equipment.shoulder.category = ItemCategoryShoulder;
                            resident->equipment.shoulder.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.shoulder.level = (short)resident->level;
                            resident->equipment.shoulder.material = ItemMaterialIron;
                            resident->equipment.chest.category = ItemCategoryChest;
                            resident->equipment.chest.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.chest.level = (short)resident->level;
                            resident->equipment.chest.material = ItemMaterialIron;
                            resident->equipment.feet.category = ItemCategoryFeet;
                            resident->equipment.feet.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.feet.level = (short)resident->level;
                            resident->equipment.feet.material = ItemMaterialIron;
                            resident->equipment.hands.category = ItemCategoryHands;
                            resident->equipment.hands.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.hands.level = (short)resident->level;
                            resident->equipment.hands.material = ItemMaterialIron;
                            break;
                        case PlacementRangerHall:
                            resident->appearance.appearanceFlags = (1 << AppearanceFlagClassMaster);
                            resident->level = 20;
                            resident->race = RaceHumanMale;
                            resident->classType = ClassRanger;
                            resident->equipment.weaponRight.category = ItemCategoryWeapon;
                            resident->equipment.weaponRight.id = rand() % 2 + WeaponBow;
                            resident->equipment.weaponRight.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.weaponRight.level = (short)resident->level;
                            resident->equipment.weaponRight.material = ItemMaterialWood;
                            resident->equipment.shoulder.category = ItemCategoryShoulder;
                            resident->equipment.shoulder.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.shoulder.level = (short)resident->level;
                            resident->equipment.shoulder.material = ItemMaterialLinen;
                            resident->equipment.chest.category = ItemCategoryChest;
                            resident->equipment.chest.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.chest.level = (short)resident->level;
                            resident->equipment.chest.material = ItemMaterialLinen;
                            resident->equipment.feet.category = ItemCategoryFeet;
                            resident->equipment.feet.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.feet.level = (short)resident->level;
                            resident->equipment.feet.material = ItemMaterialLinen;
                            resident->equipment.hands.category = ItemCategoryHands;
                            resident->equipment.hands.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.hands.level = (short)resident->level;
                            resident->equipment.hands.material = ItemMaterialLinen;
                            break;
                        case PlacementRogueHall:
                            resident->appearance.appearanceFlags = (1 << AppearanceFlagClassMaster);
                            resident->level = 20;
                            resident->race = RaceHumanMale;
                            resident->classType = ClassRogue;
                            resident->equipment.weaponRight.category = ItemCategoryWeapon;
                            resident->equipment.weaponRight.id = WeaponLongsword;
                            resident->equipment.weaponRight.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.weaponRight.level = (short)resident->level;
                            resident->equipment.weaponRight.material = ItemMaterialIron;
                            resident->equipment.shoulder.category = ItemCategoryShoulder;
                            resident->equipment.shoulder.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.shoulder.level = (short)resident->level;
                            resident->equipment.shoulder.material = ItemMaterialCotton;
                            resident->equipment.chest.category = ItemCategoryChest;
                            resident->equipment.chest.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.chest.level = (short)resident->level;
                            resident->equipment.chest.material = ItemMaterialCotton;
                            resident->equipment.feet.category = ItemCategoryFeet;
                            resident->equipment.feet.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.feet.level = (short)resident->level;
                            resident->equipment.feet.material = ItemMaterialCotton;
                            resident->equipment.hands.category = ItemCategoryHands;
                            resident->equipment.hands.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.hands.level = (short)resident->level;
                            resident->equipment.hands.material = ItemMaterialCotton;
                            break;
                        case PlacementMageHall:
                            resident->appearance.appearanceFlags = (1 << AppearanceFlagClassMaster);
                            resident->level = 20;
                            resident->race = RaceHumanMale;
                            resident->classType = ClassMage;
                            resident->equipment.weaponRight.category = ItemCategoryWeapon;
                            resident->equipment.weaponRight.id = WeaponStaff;
                            resident->equipment.weaponRight.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.weaponRight.level = (short)resident->level;
                            resident->equipment.weaponRight.material = ItemMaterialWood;
                            resident->equipment.shoulder.category = ItemCategoryShoulder;
                            resident->equipment.shoulder.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.shoulder.level = (short)resident->level;
                            resident->equipment.shoulder.material = ItemMaterialSilk;
                            resident->equipment.chest.category = ItemCategoryChest;
                            resident->equipment.chest.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.chest.level = (short)resident->level;
                            resident->equipment.chest.material = ItemMaterialSilk;
                            resident->equipment.feet.category = ItemCategoryFeet;
                            resident->equipment.feet.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.feet.level = (short)resident->level;
                            resident->equipment.feet.material = ItemMaterialSilk;
                            resident->equipment.hands.category = ItemCategoryHands;
                            resident->equipment.hands.rarity = rand() % (ItemRarityYellow + 1);
                            resident->equipment.hands.level = (short)resident->level;
                            resident->equipment.hands.material = ItemMaterialSilk;
                            break;
                        }
                        SequentialBehavior *behavior = new SequentialBehavior;
                        Behavior *combat = new CombatBehavior(20.0f);
                        behavior->m_behaviors.push_back(combat);
                        Behavior *look = new LookAtPlayerBehavior;
                        behavior->m_behaviors.push_back(look);
                        WalkPathBehavior *home = new WalkPathBehavior(2.0f);
                        home->m_path.push_back(resident->position);
                        Behavior *walk = home;
                        behavior->m_behaviors.push_back(walk);
                        resident->m_behavior = behavior;
                        zone->m_spawns.push_back(resident);
                        if (k > lowest && k < highest) {
                            Block air(plasma::Vector<3, unsigned char>(0, 0, 0), (1 << BlockFlagInterior));
                            if (updates) {
                                ServerUpdates::BlockPacket packet;
                                packet.position = target;
                                packet.block = air;
                                updates->blocks.push_back(packet);
                            }
                            setBlock(target[0], target[1], target[2], air, zone);
                        }
                        continue;
                    }
                }
                if (style == PlacementWater && color == plasma::Vector<3, unsigned char>(0, 0, 255)) {
                    // Water in style 8.
                    Block water(plasma::Vector<3, unsigned char>(255, 255, 255), BlockWater);
                    if (updates) {
                        ServerUpdates::BlockPacket packet;
                        packet.position = target;
                        packet.block = water;
                        updates->blocks.push_back(packet);
                    }
                    setBlock(target[0], target[1], target[2], water, zone);
                } else {
                    Block block(color, (unsigned char)(blockType | (1 << BlockFlagInterior)));
                    if (tintedRoof) {
                        int brightness = (int(color[0])+int(color[1])+int(color[2]))/3;
                        for (int channel=0;channel<3;++channel)
                            block.color[channel]=static_cast<unsigned char>(roofColor[channel]*(135+brightness)/270);
                    }
                    if (updates) {
                        ServerUpdates::BlockPacket packet;
                        packet.position = target;
                        packet.block = block;
                        updates->blocks.push_back(packet);
                    }
                    setBlock(target[0], target[1], target[2], block, zone);
                }
            }
        }
    }
}

// Settles an object on the ground at its position: lowers it while its footprint (its size, turned
// by an odd rotation) is free, then raises it while the footprint is blocked, 50 blocks at most
// each way. Fails at or below sea level, where the whole footprint must rest on solid blocks and
// does not, and in water.
bool World::settleObject(Zone::ObjectState &object, Zone *zone, bool needsFloor)
{
    plasma::Vector<2, float> size(object.size[0], object.size[1]);
    if (object.rotation % 2 != 0)
        std::swap(size[0], size[1]);
    Fixed halfX(size[0] * 0.5f);
    int x0 = (int)(object.position[0] - halfX);
    int x1 = (int)(object.position[0] + halfX);
    Fixed halfY(size[1] * 0.5f);
    int y0 = (int)(object.position[1] - halfY);
    int y1 = (int)(object.position[1] + halfY);
    // Down while nothing under the footprint is solid.
    for (int i = 0; i < 50; i++) {
        int z = (int)object.position[2];
        for (int x = x0; x <= x1; x++) {
            for (int y = y0; y <= y1; y++) {
                if (getBlock(x, y, z, zone).isSolid())
                    goto grounded;
            }
        }
        object.position[2] -= Fixed(1);
    }
grounded:
    // Up while something in the footprint is solid.
    for (int i = 0; i < 50; i++) {
        int z = (int)object.position[2];
        bool blocked = false;
        for (int x = x0; x <= x1; x++) {
            for (int y = y0; y <= y1; y++) {
                if (getBlock(x, y, z, zone).isSolid()) {
                    blocked = true;
                    goto checked;
                }
            }
        }
    checked:
        if (!blocked)
            break;
        object.position[2] += Fixed(1);
    }
    if (object.position[2].raw <= 0)
        return false;
    if (needsFloor) {
        int z = (int)(object.position[2] - Fixed(1));
        for (int x = x0; x <= x1; x++) {
            for (int y = y0; y <= y1; y++) {
                if (!getBlock(x, y, z, zone).isSolid())
                    return false;
            }
        }
    }
    if ((getBlock(object.position[0], object.position[1], object.position[2], zone).type & BlockTypeMask) == BlockWater)
        return false;
    return true;
}

namespace {
enum {
    ArmorModifierRange = 100
};
}

Item World::randomArmor(int level, int rarity, int classType)
{
    std::vector<Item> items;
    Item item;
    item.level = level;
    item.rarity = rarity;
    if (classType == ClassWarrior || classType < 0) {
        item.material = ItemMaterialIron;
        item.category = ItemCategoryShoulder;
        item.modifier = rand() % ArmorModifierRange;
        items.push_back(item);
        item.category = ItemCategoryChest;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryHands;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryFeet;
        item.modifier = rand() % 100;
        items.push_back(item);
    }
    if (classType == ClassMage || classType < 0) {
        item.material = ItemMaterialSilk;
        item.category = ItemCategoryShoulder;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryShoulder;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryChest;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryHands;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryFeet;
        item.modifier = rand() % 100;
        items.push_back(item);
    }
    if (classType == ClassRanger || classType == ClassRunekeeper || classType < 0) {
        item.material = ItemMaterialLinen;
        item.category = ItemCategoryShoulder;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryShoulder;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryChest;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryHands;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryFeet;
        item.modifier = rand() % 100;
        items.push_back(item);
    }
    if (classType == ClassRogue || classType < 0) {
        item.material = ItemMaterialCotton;
        item.category = ItemCategoryShoulder;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryShoulder;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryChest;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryHands;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.category = ItemCategoryFeet;
        item.modifier = rand() % 100;
        items.push_back(item);
    }
    item.material = rand() % 2 == 0 ? ItemMaterialGold : ItemMaterialSilver;
    item.category = ItemCategoryNeck;
    item.modifier = rand() % 100;
    items.push_back(item);
    item.material = rand() % 2 == 0 ? ItemMaterialGold : ItemMaterialSilver;
    item.category = ItemCategoryRing;
    item.modifier = rand() % 100;
    items.push_back(item);
    return items[rand() % items.size()];
}

// The candidates follow the terrain: blendedTemperature acts as the temperature (snow fauna below
// 0.2, desert fauna from 0.8 where blendedHumidity, the humidity, is below 0.2, jungle fauna where
// both reach 0.6) and blendedFirelands as the fire lands (fire creatures above 0.1). Sea-level
// blocks (z below 4) get shore creatures. A fly when no candidate applies.
int World::randomCreatureRace(int x, int y, int z, bool humanoids, Zone *site)
{
    float temperature = blendedTemperature(x, y);
    float humidity = blendedHumidity(x, y);
    float firelands = blendedFirelands(x, y);
    if (z >= 4 && !humanoids && firelands <= 0.4f) {
        const auto land=wollay::landAt(m_generationSeed,x,y,m_compactSettlements,m_livingGeography);
        const auto biome=land.biome;
        // Preserve some local wildlife and regional rarity. A small grove
        // favours the same flock, including for a mission placed before the
        // terrain streams. Aquatic and humanoid picks never use this branch.
        const auto &look=wollay::wildLook(land.mixWild[0]);
        if(look.kind!=wollay::NoWildBiome && firelands<=.1f &&
           (wollay::landHash(land.country,x/48,y/48)&3u)!=0) {
            static constexpr int flocks[][6]={
                {RaceBunny,RaceSnowRunner,RaceSquirrel,RaceSnowRunner,RaceWolf,RaceOwl},
                {RaceBunny,RaceRaccoon,RaceSnowRunner,RaceSquirrel,RaceOwl,RaceBarkBeetle},
                {RaceSnowRunner,RaceBunny,RaceBunny,RaceWolf,RaceOwl,RacePolarGnoll},
                {RaceSquirrel,RaceSnowRunner,RaceOwl,RaceBunny,RaceAlpaca,RaceWolf},
                {RaceSnowRunner,RaceOwl,RaceWolf,RacePolarGnoll,RaceSnowGolem,RaceSkullBull},
                {RaceBarkBeetle,RaceSquirrel,RacePorcupine,RaceCrow,RaceWolf,RaceFireBeetle},
                {RaceBarkBeetle,RaceRaccoon,RaceSquirrel,RaceLeafRunner,RacePorcupine,RaceBumblebee},
                {RacePorcupine,RaceBarkBeetle,RaceCrow,RaceFireBeetle,RaceRockling,RaceWolf},
                {RaceCrow,RaceBarkBeetle,RaceFireBeetle,RaceSquirrel,RaceAlpaca,RaceBumblebee},
                {RaceCrow,RaceFireBeetle,RaceRockling,RaceWolf,RaceEmberGolem,RacePorcupine}
            };
            static_assert(sizeof(flocks)/sizeof(*flocks)==unsigned(wollay::WildForm::Suncoal));
            return rarity::pickRace(flocks[unsigned(land.mixWild[0])-1],6,unsigned(rand()));
        }
        if (biome != wollay::Native && rand() % 4 != 0)
            return wollay::regionalAnimal(biome, (unsigned)rand());
    }
    float vegetation = vegetationDensity(x, y, 0);
    std::vector<int> races;
    bool wet=z<0;
    if (m_compactSettlements && wet) {
        // A mission can select a race before its target zone has streamed. Verify its
        // actual terrain there; ordinary wild groups already have the completed column.
        if (site || getField(x,y))
            wet=getBlock(x,y,z,site).blockType()==BlockWater && getBlock(x,y,z+1,site).blockType()==BlockWater;
        else wet=terrainHeight(x,y,nullptr)<-3.f;
    }
    if (wet && (!m_compactSettlements || !humanoids)) {
        races.push_back(RaceSapphireFish);
        races.push_back(RaceLemonFish);
        races.push_back(RaceSeahorse);
        races.push_back(RaceShark);
        races.push_back(RaceLanternFish);
        races.push_back(RaceMawFish);
        races.push_back(RaceBlowfish);
        races.push_back(RacePiranha);
    } else if (humanoids) {
        races.push_back(RaceHumanMale);
        races.push_back(RaceGoblinMale);
        races.push_back(RaceLizardmanMale);
        races.push_back(RaceDwarfMale);
        races.push_back(RaceOrcMale);
        races.push_back(RaceUndeadMale);
        races.push_back(RaceGnobold);
        races.push_back(RaceGnoll);
        races.push_back(RaceSpikeCreature);
    } else if (firelands > 0.1f) {
        races.push_back(RaceDevourer);
        races.push_back(RaceMinotaur);
        races.push_back(RaceImp);
        races.push_back(RaceEmberGolem);
        races.push_back(RaceFireBeetle);
        races.push_back(RaceMosquito);
        races.push_back(RaceHellDemon);
    } else {
        races.push_back(RaceSkullBull);
        races.push_back(RaceOgre);
        if (vegetation > 0.3f)
            races.push_back(RaceRockling);
        if (z < 4) {
            races.push_back(RaceCrab);
            races.push_back(RaceSeagull);
            races.push_back(RaceSpitter);
            races.push_back(RaceTurtle);
        } else if (temperature >= 0.2f && temperature < 0.8f) {
            races.push_back(RaceInsectGuard);
            races.push_back(RaceDuckbill);
            races.push_back(RaceWolf);
            races.push_back(RaceChicken);
            races.push_back(RaceTurtle);
            races.push_back(RaceHornet);
            races.push_back(RaceCrow);
            races.push_back(RaceFly);
            races.push_back(RacePlainRunner);
            races.push_back(RacePeacock);
            races.push_back(RacePlantCreature);
            races.push_back(RaceRadishCreature);
            races.push_back(RaceOnionling);
            races.push_back(RaceMole);
            races.push_back(RaceBiter);
            races.push_back(RaceCow);
            races.push_back(RaceSquirrel);
            races.push_back(RaceRaccoon);
            races.push_back(RaceOwl);
            races.push_back(RaceBunny);
            races.push_back(RaceBarkBeetle);
            races.push_back(RaceSnoutBeetle);
            races.push_back(RaceLemonBeetle);
            races.push_back(RaceSheep);
            races.push_back(RacePig);
            races.push_back(RaceCat);
            races.push_back(RaceBrownCat);
            races.push_back(RaceWhiteCat);
            races.push_back(RaceCollie);
            races.push_back(RaceShepherdDog);
            races.push_back(RaceTerrier);
            races.push_back(RaceScottishTerrier);
            races.push_back(RaceHorse);
            races.push_back(RaceAlpaca);
            races.push_back(RaceBrownAlpaca);
            races.push_back(RaceBumblebee);
        } else if (temperature >= 0.8f && humidity < 0.2f) {
            races.push_back(RaceInsectGuard);
            races.push_back(RaceMidge);
            races.push_back(RaceDesertOnionling);
            races.push_back(RaceSandHorror);
            races.push_back(RaceDevourer);
            races.push_back(RaceDesertRunner);
            races.push_back(RaceNomadMale);
            races.push_back(RaceNomadFemale);
            races.push_back(RaceBarkBeetle);
            races.push_back(RaceFireBeetle);
            races.push_back(RaceBiter);
            races.push_back(RaceMosquito);
            races.push_back(RacePorcupine);
            races.push_back(RaceCamel);
        } else if (temperature >= 0.6f && humidity >= 0.6f) {
            races.push_back(RaceInsectGuard);
            races.push_back(RaceKoala);
            races.push_back(RaceCrocodile);
            races.push_back(RaceDuckbill);
            races.push_back(RaceOnionling);
            races.push_back(RaceLeafRunner);
            races.push_back(RaceFrog);
            races.push_back(RaceFly);
            races.push_back(RaceParrot);
            races.push_back(RacePeacock);
            races.push_back(RaceNomadMale);
            races.push_back(RaceNomadFemale);
            races.push_back(RaceTurtle);
            races.push_back(RaceBarkBeetle);
            races.push_back(RaceSnoutBeetle);
            races.push_back(RaceLemonBeetle);
            races.push_back(RaceBiter);
            races.push_back(RaceMosquito);
            races.push_back(RacePorcupine);
            races.push_back(RaceMonkey);
            races.push_back(RaceAlpaca);
            races.push_back(RaceBrownAlpaca);
        } else if (temperature < 0.2f) {
            races.push_back(RaceWolf);
            races.push_back(RaceChicken);
            races.push_back(RaceSnowRunner);
            races.push_back(RaceSquirrel);
            races.push_back(RacePenguin);
            races.push_back(RaceSkullBull);
            races.push_back(RacePolarGnoll);
            races.push_back(RaceAlpaca);
            races.push_back(RaceBrownAlpaca);
            races.push_back(RaceBunny);
        }
    }
    if (races.empty())
        return RaceFly;
    // One draw, as before, weighted by each species' rarity tier: wildlife is
    // the norm and an ogre or skull bull an occasional surprise.
    return rarity::pickRace(races.data(), int(races.size()), unsigned(rand()));
}

Item World::randomFormula(int level, int rarity)
{
    Item item;
    if (rand() % 2)
        item = randomWeapon(level, rarity, -1);
    else
        item = randomArmor(level, rarity, -1);
    item.formulaCategory = item.category;
    item.category = ItemCategoryFormula;
    return item;
}

namespace {
enum {
    WallChestChanceDenominator = 50
};
}

// An object against a dungeon wall facing the given way: rarely a chest, else shelves, a table or
// a stool of the dungeon variant's kind, moved a little off the wall.
Zone::Object World::makeWallObject(const plasma::Vector<3, Fixed> &position, int rotation, int variant)
{
    Zone::Object object;
    object.position = position;
    object.rotation = rotation;
    if (rand() % WallChestChanceDenominator == 0) {
        // Object layout: per-axis dimensions and placement offsets for this model.
        object.type = StaticObjectChest;
        object.size = plasma::Vector<3, float>(1.5f, 1.0f, 1.0f);
        object.rotation = (rotation + 2) % 4;
        switch (rotation) {
        case 0:
            object.position[1] += Fixed(-0.5);
            break;
        case 1:
            object.position[0] += Fixed(0.5);
            break;
        case 2:
            object.position[1] += Fixed(0.5);
            break;
        case 3:
            object.position[0] += Fixed(-0.5);
            break;
        }
        return object;
    }
    switch (rand() % 3) {
    case 0:
        // Shelves: three kinds per variant.
        if (variant == Region::Record::DungeonPalace)
            object.type = rand() % 3 + StaticObjectShelf1;
        else if (variant == Region::Record::DungeonTemple)
            object.type = rand() % 3 + StaticObjectStoneShelf1;
        else if (variant == Region::Record::DungeonPyramid)
            object.type = rand() % 3 + StaticObjectSandstoneShelf1;
        else
            object.type = rand() % 3 + StaticObjectCastleShelf1;
        object.size = plasma::Vector<3, float>(2.0f, 1.0f, 1.57f);
        break;
    case 1:
        // A table, one to two blocks off the wall.
        if (variant == Region::Record::DungeonTemple)
            object.type = StaticObjectStoneTable;
        else
            object.type = variant == Region::Record::DungeonPyramid ? StaticObjectTable14 : StaticObjectTable;
        object.size = plasma::Vector<3, float>(3.0f, 3.0f, 1.0f);
        switch (rotation) {
        case 0:
            object.position[1] -= Fixed(rand() / float(RAND_MAX) + 1.0f);
            break;
        case 1:
            object.position[0] += Fixed(rand() / float(RAND_MAX) + 1.0f);
            break;
        case 2:
            object.position[1] += Fixed(rand() / float(RAND_MAX) + 1.0f);
            break;
        case 3:
            object.position[0] -= Fixed(rand() / float(RAND_MAX) + 1.0f);
            break;
        }
        break;
    case 2:
        // A stool, up to a block off the wall.
        if (variant == Region::Record::DungeonTemple)
            object.type = StaticObjectStoneStool;
        else
            object.type = variant == Region::Record::DungeonPyramid ? StaticObjectSandstoneStool : StaticObjectStool;
        object.size = plasma::Vector<3, float>(1.0f, 1.0f, 0.5f);
        switch (rotation) {
        case 0:
            object.position[1] -= Fixed(rand() / float(RAND_MAX));
            break;
        case 1:
            object.position[0] += Fixed(rand() / float(RAND_MAX));
            break;
        case 2:
            object.position[1] += Fixed(rand() / float(RAND_MAX));
            break;
        case 3:
            object.position[0] -= Fixed(rand() / float(RAND_MAX));
            break;
        }
        break;
    }
    return object;
}

int World::randomHostileRace(int x, int y, int level)
{
    std::vector<int> races;
    races.push_back(RaceGnoll);
    races.push_back(RaceGnobold);
    races.push_back(RaceZombie);
    races.push_back(RaceSpectrino);
    races.push_back(RaceSpikeCreature);
    races.push_back(RaceBlueSlime);
    races.push_back(RaceWizard);
    races.push_back(RaceWitch);
    races.push_back(RaceInsectoid);
    return rarity::pickRace(races.data(), int(races.size()), unsigned(rand()));
}

namespace {
enum {
    ManaCubeModifierRange = 200
};
}

Item World::randomManaCube(int level, int rarity)
{
    Item item;
    item.category = ItemCategoryManaCube;
    item.modifier = rand() % ManaCubeModifierRange;
    return item;
}

namespace {
enum {
    CyclopsUnlockLevel = 10
};
enum {
    LichUnlockLevel = 20
};
enum {
    GolemUnlockLevel = 50
};
enum {
    HellDemonUnlockLevel = 70
};
}

int World::randomMonsterRace(int x, int y, int level)
{
    RegionRecord *region = getRegionRecord(x, y);
    if (!region)
        return RaceTroll;
    std::vector<int> races;
    if (region->temperature > 0.2f)
        races.push_back(RaceTroll);
    else
        races.push_back(RaceYeti);
    if (region->temperature > 0.2f)
        races.push_back(RaceSaurian);
    else
        races.push_back(RaceMammoth);
    if (level > CyclopsUnlockLevel)
        races.push_back(RaceCyclops);
    if (level > LichUnlockLevel)
        races.push_back(RaceLich);
    if (level > GolemUnlockLevel) {
        if (region->temperature < 0.2f)
            races.push_back(RaceSnowGolem);
        else if (region->firelands == true)
            races.push_back(RaceEmberGolem);
        else
            races.push_back(RaceGolem);
        races.push_back(RaceDarkTroll);
    }
    if (level > HellDemonUnlockLevel)
        races.push_back(RaceHellDemon);
    // A troll, yeti or saurian is the usual regional brute; a lich, golem or
    // demon is the exceptional one.
    return rarity::pickRace(races.data(), int(races.size()), unsigned(rand()));
}

Item World::randomPetFood(int level, int rarity)
{
    Item item;
    item.category = ItemCategoryPetFood;
    // An empty pet-food list retains  division by zero.
    item.id = m_petFoodRaces[rand() % m_petFoodRaces.size()];
    return item;
}

// A weapon or a piece of armour of any class (each at its own random rarity), or a formula.
Item World::randomItem(int level, int rarity)
{
    std::vector<Item> items;
    Item item;
    item.level = level;
    // Drawn and then replaced by the first candidate's own draw.
    item.rarity = randomRarity(rarity, false);
    item.material = ItemMaterialIron;
    item.category = ItemCategoryWeapon;
    item.id = rand() % (WeaponMace - WeaponSword + 1);
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    // This candidate is overwritten before it is appended.
    item.id = rand() % (WeaponGreatmace - WeaponGreatsword + 1) + WeaponGreatsword;
    item.rarity = randomRarity(rarity, false);
    item.id = WeaponShield;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.material = ItemMaterialWood;
    item.id = WeaponBow;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.id = WeaponCrossbow;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.id = WeaponStaff;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.id = WeaponWand;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryShoulder;
    item.id = WeaponSword;
    item.material = ItemMaterialIron;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryChest;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryHands;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryFeet;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.material = ItemMaterialSilk;
    item.category = ItemCategoryShoulder;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryShoulder;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryChest;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryHands;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryFeet;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.material = ItemMaterialLinen;
    item.category = ItemCategoryShoulder;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryShoulder;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryChest;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryHands;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryFeet;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.material = ItemMaterialCotton;
    item.category = ItemCategoryShoulder;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryShoulder;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryChest;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryHands;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    item.category = ItemCategoryFeet;
    item.rarity = randomRarity(rarity, false);
    items.push_back(item);
    items.push_back(randomFormula(level, rarity));
    return items[rand() % items.size()];
}

int World::randomRarity(int rarity, bool increase)
{
    int result = rand() % (rarity + 1);
    if (rand() % RarityFirstUpgradeChanceDenominator == 0)
        ++result;
    if (rand() % RaritySecondUpgradeChanceDenominator == 0)
        ++result;
    if (rand() % RarityThirdUpgradeChanceDenominator == 0)
        ++result;
    if (increase)
        result = rarity + 1;
    if (result > ItemRarityYellow)
        result = ItemRarityYellow;
    return result;
}

int World::randomRaceVariant(int x, int y, int level, int race)
{
    switch (race) {
    case RaceOrcMale:
    case RaceOrcFemale:
        return rand() % 2 + RaceOrcMale;
    case RaceGoblinMale:
    case RaceGoblinFemale:
        return rand() % 2 + RaceGoblinMale;
    case RaceDwarfMale:
    case RaceDwarfFemale:
        return rand() % 2 + RaceDwarfMale;
    case RaceHumanMale:
    case RaceHumanFemale:
        return rand() % 2 + RaceHumanMale;
    case RaceElfMale:
    case RaceElfFemale:
        return RaceElfMale + rand() % 2;
    case RaceLizardmanMale:
    case RaceLizardmanFemale:
        return rand() % 2 + RaceLizardmanMale;
    case RaceUndeadMale:
    case RaceUndeadFemale:
        return rand() % 2 + RaceUndeadMale;
    case RaceFrogmanMale:
    case RaceFrogmanFemale:
        return rand() % 2 + RaceFrogmanMale;
    case RaceAlpaca:
    case RaceBrownAlpaca:
        return rand() % 2 + RaceAlpaca;
    case RaceNomadMale:
    case RaceNomadFemale:
        return rand() % 2 + RaceNomadMale;
    case RaceGreenSlime:
    case RacePinkSlime:
    case RaceYellowSlime:
    case RaceBlueSlime:
        return rand() % 4 + RaceGreenSlime;
    default:
        return race;
    }
}

namespace {
enum {
    InventoryCommonLootChanceDenominator = 6
};
enum {
    InventoryIngredientChoiceCount = 5
};
}

Item randomInventoryItem(int level, int rarity)
{
    Item item;
    if (rand() % 2) {
        float amount = (float)pow(2.0, (double)(level * 0.25f * (1.0f + 2.0f * rand() / RAND_MAX)));
        item.level = rand() % (2 * (int)amount + 2);
        item.category = ItemCategoryCoin;
        item.material = ItemMaterialCopper;
        return item;
    } else {
        item.level = level;
        if (rand() % InventoryCommonLootChanceDenominator) {
            // The second case is unreachable for rand % 2 in the code.
            switch (rand() % 2) {
            case 1:
                item.category = ItemCategoryCandle;
                item.modifier = rand() % 3;
                item.material = 0;
                break;
            case 2:
                item.level = 1;
                item.category = ItemCategoryMaterial;
                item.id = MaterialItemFlask;
                item.material = ItemMaterialGlass;
                break;
            }
        } else {
            switch (rand() % InventoryIngredientChoiceCount) {
            case 0:
                item.level = level;
                item.category = ItemCategoryConsumable;
                item.id = ConsumableLifePotion;
                break;
            case 1:
                item.category = ItemCategoryConsumable;
                item.id = ConsumableGinsengSoup;
                item.level = level;
                // The soup case falls through to the silver-currency case.
            case 2: {
                float amount = (float)pow(2.0, (double)(level * 0.25f * (1.0f + 2.0f * rand() / RAND_MAX)));
                item.level = rand() % (2 * (int)amount + 2);
                item.category = ItemCategoryCoin;
                item.material = ItemMaterialSilver;
                break;
            }
            case 3:
                item.level = level;
                item.category = ItemCategoryConsumable;
                item.id = ConsumableBomb;
                // 2.2.222: a dungeon's bombs are as strong as its finds (a bomb's rarity is its
                // strength against ore, MiningStrike.h). No rand() is drawn.
                item.rarity = static_cast<unsigned char>((std::clamp)(rarity, 0, int(ItemRarityYellow)));
                break;
            case 4:
                item.category = ItemCategoryConsumable;
                item.id = ConsumableSnowBerryMash;
                item.level = level;
                break;
            }
        }
    }
    return item;
}

namespace {
enum {
    TorchVariantCount = 4
};
enum {
    RandomArmorCategoryChoiceCount = 3
};
}

// The torch on a dungeon wall for a variant: a plain or lit object plant (lit ones give light,
// PlantFlagEmissive, in their colour).
Zone::Plant World::makeTorch(int variant, const plasma::Vector<3, Fixed> &position, float rotation)
{
    Zone::Plant torch;
    torch.position = position;
    torch.rotation = rotation;
    torch.scale = 0.0625f;
    switch (variant) {
    case Region::Record::DungeonTemple:
        if (rand() % 2) {
            torch.type = rand() % TorchVariantCount + PlantIncaArt1;
            break;
        }
        // Otherwise the lit torch of variant 5.
    case Region::Record::DungeonPyramid:
        torch.type = PlantTorchYellow;
        // Procedural RGB palette and brightness coefficients for this surface.
        torch.flags = (1 << PlantFlagEmissive);
        torch.color = plasma::Vector<3, float>(0.8f, 0.7f, 0.2f);
        break;
    case Region::Record::DungeonPalace:
        torch.type = PlantCrest1;
        break;
    case Region::Record::DungeonCastle:
        switch (rand() % 2) {
        case 0:
            torch.type = PlantCastleChain;
            torch.position[2] += Fixed(2);
            break;
        case 1:
            torch.type = PlantTorchYellow;
            torch.flags = (1 << PlantFlagEmissive);
            torch.color = plasma::Vector<3, float>(0.8f, 0.7f, 0.2f);
            break;
        }
        break;
    case Region::Record::DungeonRuins:
    case Region::Record::DungeonCatacombs:
        switch (rand() % RandomArmorCategoryChoiceCount) {
        case 0:
            torch.type = PlantCastleChain;
            break;
        case 1:
            torch.type = PlantWallSkull;
            break;
        case 2:
            torch.type = PlantTorchGreen;
            torch.flags = (1 << PlantFlagEmissive);
            torch.color = plasma::Vector<3, float>(0.0f, 0.5f, 0.1f);
            break;
        }
        break;
    }
    return torch;
}

namespace {
enum {
    WeaponModifierRange = 100
};
}

Item World::randomWeapon(int level, int rarity, int classType)
{
    std::vector<Item> items;
    Item item;
    item.level = level;
    item.rarity = rarity;
    item.material = ItemMaterialIron;
    item.category = ItemCategoryWeapon;
    if (classType == ClassRunekeeper) {
        item.id = rand() % 2 == 0 ? WeaponMace : WeaponStaff;
        item.material = item.id == WeaponMace ? ItemMaterialIron : ItemMaterialWood;
        item.modifier = rand() % WeaponModifierRange;
        return item;
    }
    if (classType == ClassWarrior || classType < 0) {
        item.id = rand() % (WeaponMace - WeaponSword + 1);
        item.modifier = rand() % WeaponModifierRange;
        items.push_back(item);
        item.material = ItemMaterialIron;
        item.id = rand() % (WeaponGreatmace - WeaponGreatsword + 1) + WeaponGreatsword;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.id = WeaponShield;
        item.modifier = rand() % 100;
        items.push_back(item);
    }
    if (classType == ClassRogue || classType < 0) {
        item.id = WeaponDagger;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.id = WeaponLongsword;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.id = WeaponFist;
        item.modifier = rand() % 100;
        items.push_back(item);
    }
    item.material = ItemMaterialWood;
    if (classType == ClassRanger || classType < 0) {
        item.id = WeaponBow;
        item.modifier = rand() % 100;
        items.push_back(item);
        // The crossbow candidate is overwritten before it is appended.
        item.id = WeaponCrossbow;
        item.modifier = rand() % 100;
        item.id = WeaponBoomerang;
        item.modifier = rand() % 100;
        items.push_back(item);
    }
    if (classType == ClassMage || classType < 0) {
        item.id = WeaponStaff;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.id = WeaponWand;
        item.modifier = rand() % 100;
        items.push_back(item);
        item.id = WeaponBracelet;
        item.material = rand() % 2 == 0 ? ItemMaterialSilver : ItemMaterialGold;
        item.modifier = rand() % 100;
        items.push_back(item);
    }
    // A nonnegative, unsupported class leaves the candidate list empty in the code.
    return items[rand() % items.size()];
}

// The squared distance from the record's centre relative to its radius (1 on the rim). Records of
// kinds 11, 12 and 14 are round; the others' shapes are warped by noise, 100 blocks deep for kind
// 13 and 256 blocks for the rest. 0 for a record without a radius.
// The outline warp's two noises depend on the column alone (not on the record), and
// terrainProfile, recordInfluence, riverDistance and others ask for the same column's shape
// distance several times in a row. A four-entry memo per thread returns the identical values.
static void shapeWarp(const Fixed &x, const Fixed &y, float &first, float &second)
{
    struct Entry { long long x, y; float first, second; bool used; };
    thread_local Entry entries[4] = {};
    thread_local unsigned next = 0;
    for (const auto &e : entries)
        if (e.used && e.x == x.raw && e.y == y.raw) {
            first = e.first;
            second = e.second;
            return;
        }
    first = noise(toBlocks(Fixed(8432984) - scaled(x, -0.0025)), toBlocks(Fixed(90493) - scaled(y, -0.0025)));
    second = noise(toBlocks(Fixed(3423) - scaled(x, -0.0025)), toBlocks(Fixed(112) - scaled(y, -0.0025)));
    entries[next] = {x.raw, y.raw, first, second, true};
    next = (next + 1) & 3u;
}

float Region::Record::shapeDistance(const Fixed &x, const Fixed &y)
{
    float radius = this->radius;
    if (radius < 0.001f)
        return 0.0f;
    // Patch 709: a revision-7 seat's wall stands 800 to 820 from its square, past the 704 its record keeps
    // (which names it on disk and on the wire). What the record's shape decides - the quiet country of a
    // town, its gentler ground, no wild river through it - covers the wide city.
    if (kind == Region::Record::SceneryCity && radius == wollay::confluence::SeatRadius && wollay::grandWide()) {
        // A round shape with no warp: town all the way to the wall, and eased out over the ninety blocks past
        // it, so that none of it is left at the short sides of the seat's square (896 from its middle).
        const float dx = x - center[0], dy = y - center[1];
        const float d = std::sqrt(dx * dx + dy * dy), in = d / float(wollay::GrandExtent);
        if (in <= 1.f) return .1f * in * in;
        const float t = std::clamp((d - float(wollay::GrandExtent)) / 90.f, 0.f, 1.f);
        return .1f + .9f * t * t * (3.f - 2.f * t);
    }
    if (kind == Region::Record::SceneryRock || kind == Region::Record::SceneryTree ||
        kind == Region::Record::SceneryCastle) {
        float dx = x - center[0];
        float dy = y - center[1];
        return (dx * dx + dy * dy) / (radius * radius);
    }
    // Scenery outline warp noise channel offsets/frequency.
    if (kind == Region::Record::SceneryPeak) {
        float warpX, warpY;
        shapeWarp(x, y, warpX, warpY);
        float dx =
            x +
            Fixed(warpX *
                  100.0f) -
            center[0];
        float dy = y +
                   Fixed(warpY *
                         100.0f) -
                   center[1];
        return (dx * dx + dy * dy) / (radius * radius);
    }
    float warpX, warpY;
    shapeWarp(x, y, warpX, warpY);
    float dx = x +
               Fixed(warpX *
                     256.0f) -
               center[0];
    float dy =
        y +
        Fixed(warpY * 256.0f) -
        center[1];
    return (dx * dx + dy * dy) / (radius * radius);
}

// The river field combines two coordinate-warped noise channels scaled by a third. Roads, certain region kinds and the column firelands parameter raise it. The generator digs where 1 - 50 * value is positive.
float World::riverDistance(int x, int y, Zone *zone)
// River field noise frequencies, width modulation and road-network suppression.
{
    float *memo=columnCacheHere().slot(columnCacheHere().river,this,x,y);
    if(memo && *memo==*memo) return *memo;
    const float result=[&]()->float {
    NOVA_GEN_SPAN(DRiver);
    // Patch 746 (the player: the wagon camp's ground "intersects a river and it looks really ugly"): where a
    // channel would cross a pilgrim court's terrace, the field is read through a bend that carries the
    // river round the court (CourtRiverBend.h); courtLift keeps the terrace itself dry. Every other
    // column, and every world whose courts no channel comes near, reads Alpha's field as before.
    const bool pilgrimCourts = m_livingGeography && m_marketTerritories >= 7 && m_hasMarketWard && shownWorld();
    float river = 0.0f, courtLift = 0.0f;
    if (!(pilgrimCourts && wollay::courtbend::bent(m_riverNoiseOffsets, x, y, river, courtLift))) {
        river = (float)fabs(noise(m_riverNoiseOffsets[2] + x * 0.01, m_riverNoiseOffsets[3] + y * 0.01) * 0.1f +
                            noise(m_riverNoiseOffsets[0] + x * 0.001, m_riverNoiseOffsets[1] + y * 0.001));
        river *= (noise(x * 0.001, y * 0.001) + 1.0f) * 0.1f + 0.8f;
    }
    float road = 1.0f - roadNetworkDistance(x, y) * 0.75f;
    if (road > 0.0f)
        river += road * road * 0.05f;
    if (pilgrimCourts) {
        // Revision 7: brooks in the first country (LandRelief.h). They fade out
        // across the Crown lane verges and the pilgrim courts so no road is cut.
        float brook = relief::brook(m_generationSeed, x, y);
        if (brook < river && brook < .3f) {
            const auto crown = wollay::crownPlan(m_generationSeed, true);
            const auto lane = wollay::crownColumn(crown, x, y);
            if (lane.ground != wollay::RoadSurface::Wild)
                brook += lane.ground == wollay::RoadSurface::Shoulder ? .3f * (std::max)(0.f, 1.f - lane.edge / 24.f) : .3f;
            const int court = wollay::pilgrimEdge(crown, wollay::crownLocal(crown, x, y));
            brook += .3f * (std::max)(0.f, 1.f - court / 72.f);
            river = (std::min)(river, brook);
        }
    }
    river += courtLift;
    Region::Record *record = getRecord(x / BlocksPerSceneryRecord, y / BlocksPerSceneryRecord);
    // Patch 731: a wide capital makes no water of its own and keeps the country's rivers out of its heart only
    // (WollayLands.h GrandDryCore); past that they run where the land sends them, through its outer ground.
    const bool naturalSeat = record && record->kind == Region::Record::SceneryCity &&
        record->radius == wollay::confluence::SeatRadius && m_livingGeography && wollay::grandWide() &&
        !wollay::townriver::flows(wollay::townPlan(record->seed, int(record->center[0]), int(record->center[1]),
                                                   record->radius, m_livingGeography));
    if (record) {
        int kind = record->kind;
        if (naturalSeat) {
            const float dx = float(x) - float(record->center[0]), dy = float(y) - float(record->center[1]);
            const float inside = std::clamp((float(wollay::GrandDryCore + wollay::GrandDryFade) - std::sqrt(dx * dx + dy * dy)) /
                                            float(wollay::GrandDryFade), 0.f, 1.f);
            river += inside * inside;
        } else
        if (kind == Region::Record::SceneryCity || kind == Region::Record::SceneryMountain ||
            kind == Region::Record::SceneryLake || kind == Region::Record::SceneryPeak) {
            float inside = 1.0f - record->shapeDistance(Fixed(x), Fixed(y));
            river += 0.0f >= inside ? 0.0f : inside * inside;
        }
        if (kind == Region::Record::SceneryCanyon || kind == Region::Record::SceneryValley) {
            float inside = 1.0f - record->shapeDistance(Fixed(x), Fixed(y));
            float square = 0.0f >= inside ? 0.0f : inside * inside;
            river += square * 0.5f;
        }
    }
    // Confluence worlds: a regional seat's outflow and tributaries meet beside it.
    // Roads still lift the field, so crossings stay dry exactly as for wild rivers.
    if (m_marketTerritories >= 5 && record && record->kind == Region::Record::SceneryCity &&
        record->radius == wollay::confluence::SeatRadius && !naturalSeat) {
        const auto seat = wollay::confluence::plan(unsigned(m_generationSeed), int(record->center[0]),
                                                   int(record->center[1]), record->seed);
        river = (std::min)(river, wollay::confluence::field(seat, x, y) + (road > 0.0f ? road * road * 0.05f : 0.0f));
        // Patch 707 (the player: "Why is it isolated within the kingdom? Shouldn't it be flowing through the
        // land??"): a grand capital's river (TownRiver.inl) comes down from a spring in the hills, runs
        // through the city and on to the confluence pool. Beyond the walls the old roads still ford it
        // dry, as they do every wild river; inside, the streets cross on their bridges.
        const auto town = wollay::townPlan(record->seed, int(record->center[0]), int(record->center[1]), record->radius,
                                           m_livingGeography);
        if (m_livingGeography && wollay::townriver::flows(town)) {
            const int u = town.turn ? y - town.cy : x - town.cx, v = town.turn ? x - town.cx : y - town.cy;
            if (wollay::magnitude(u) < 1160 && wollay::magnitude(v) < 1160) {
                const float dx = seat.px - float(town.cx), dy = seat.py - float(town.cy);
                const float gap = wollay::townriver::gap(town, seat.active, seat.active ? (town.turn ? dy : dx) : 0.f,
                                                         seat.active ? (town.turn ? dx : dy) : 0.f, u, v);
                if (gap < 200.f) {
                    const bool inTown = wollay::magnitude(u) <= wollay::townriver::reach(town) &&
                                        wollay::magnitude(v) <= town.extent + 60;
                    river = (std::min)(river, wollay::townriver::fieldOf(gap) +
                                                  (road > 0.0f && !inTown ? road * road * 0.05f : 0.0f));
                }
            }
        }
    }
    Field *field = getField(x, y, zone);
    // Widen existing drainage lines in swamp country, retaining their connections.
    river *= wollay::marshDrainage(m_generationSeed,x,y,m_compactSettlements,m_livingGeography);
    return (field ? field->firelands : blendedFirelands(x, y)) + river;
    }();
    if(memo) *memo=result;
    return result;
}

// Rock color combines gray stone and vertical noise shading, shifting blue in cold terrain, red in heat and burnt orange in firelands.
plasma::Vector<3, float> World::rockColor(int x, int y, int z, Zone *zone)
// Rock palette noise parameters.
{
    NOVA_GEN_SPAN(DRockColor);
    float shade = ((noise(y * 0.1 + 98984.0, z * 0.4) + noise(x * 0.1, z * 0.4)) * 0.5f + 1.0f) * 0.5f;
    float temperature = terrainTemperature(x, y, zone);
    // Rock climate/firelands palette.
    terrainHumidity(x, y, zone); // the code reads it and discards it
    plasma::Vector<3, float> stone(120.0f, 120.0f, 130.0f);
    if (temperature < 0.5f) {
        // Procedural RGB palette and brightness coefficients for this surface.
        float t = temperature * 2.0f;
        // Hot-rock palette transition temperature cutoff.
        stone = plasma::Vector<3, float>(10.0f, 20.0f, 50.0f) * (1.0f - t) +
                plasma::Vector<3, float>(160.0f, 160.0f, 170.0f) * t;
        // Hot-rock palette temperature cutoff and blend slope.
    } else if (temperature > 0.75f) {
        float t = (temperature - 0.75f) * 4.0f;
        float green = noise(t * 0.001 + 6544.0, y * 0.001 + 123.0) * 20.0f + 130.0f;
        stone = plasma::Vector<3, float>(120.0f, 120.0f, 130.0f) * (1.0f - t) +
                plasma::Vector<3, float>(200.0f, green, 100.0f) * t;
    }
    float blue = noise(m_rockColorNoiseOffsets[4] + x * 0.005, m_rockColorNoiseOffsets[5] + y * 0.005) + 1.0f;
    plasma::Vector<3, float> color = clampColor(plasma::Vector<3, float>(shade, shade, shade) * 160.0f + stone +
                                                plasma::Vector<3, float>(0.0f, 0.0f, blue) * 10.0f);
    Field *field = getField(x, y, zone);
    float firelands = field ? field->firelands : blendedFirelands(x, y);
    if (firelands > 0.0f) {
        float patches = noise(x * 0.05, y * 0.05) * 0.1f + noise(x * 0.02, y * 0.02);
        if (patches > 1.0f)
            patches = 1.0f;
        float bare = 1.0f - (float)fabs(patches);
        float density = bare * bare * bare * bare * bare;
        color = plasma::Vector<3, float>(density * 200.0f + 10.0f,
                                         (noise(x * 0.1, y * 0.1) + 1.0f) * density * 50.0f + 10.0f, 10.0f) *
                    firelands +
                color * (1.0f - firelands);
    }
    return color;
}

plasma::Vector<3, float> World::sandColor(int x, int y)
// Sand noise frequencies, channel offsets and green amplitude.
{
    float light = (noise(m_sandColorNoiseOffsets[0] + x * 0.03, m_sandColorNoiseOffsets[1] + y * 0.03) + 1.0f) * 0.5f;
    // Procedural RGB palette and brightness coefficients for this surface.
    float blend = (noise(m_sandColorNoiseOffsets[2] + x * 0.003, m_sandColorNoiseOffsets[3] + y * 0.003) + 1.0f) * 0.5f;
    return clampColor(
        plasma::Vector<3, float>(255.0f, noise(x * 0.01 + 493.0, y * 0.01 + 789.0) * 40.0f + 200.0f, 100.0f) *
            (1.0f - blend) +
        plasma::Vector<3, float>(255.0f, 150.0f, 50.0f) * blend +
        plasma::Vector<3, float>(light, light, light) * 80.0f);
}

int Dungeon::sizeX() const
{
    return m_rotation % 2 ? m_sizeY : m_sizeX;
}

int Dungeon::sizeY() const
{
    return m_rotation % 2 ? m_sizeX : m_sizeY;
}

int Dungeon::sizeZ() const
{
    return m_sizeZ;
}

plasma::Vector<3, float> World::snowColor(int x, int y)
// Snow palette blend noise frequency.
{
    // Procedural RGB palette and brightness coefficients for this surface.
    float blend = (noise(x * 0.04, y * 0.04) + 1.0f) * 0.5f;
    return clampColor(plasma::Vector<3, float>(190.0f, 220.0f, 255.0f) * blend +
                      plasma::Vector<3, float>(100.0f, 180.0f, 255.0f) * (1.0f - blend));
}

// Coordinates in the rotated dungeon become coordinates in its stored cells. The paved-road field
// at a block column (the zone generator paves where 1 - 50 * value > 0): the distance to the road
// network, cut down near a record's centre along two noisy directions, faded out at its very
// centre, and raised inside records of kinds 2 and 4.
float World::roadDistance(int x, int y, Zone *zone)
{
    float *memo=columnCacheHere().slot(columnCacheHere().road,this,x,y);
    if(memo && *memo==*memo) return *memo;
    NOVA_GEN_SPAN(DRoad);
    float influence = recordInfluence(x, y);
    float distance = roadNetworkDistance(x, y);
    // Revision 7 living towns are fully authored: Alpha's two noisy street lines
    // through each city's influence (and its paved centre) no longer pave, flatten
    // or clear a grid of stripes through the country around them.
    if (m_livingGeography && m_marketTerritories >= 7 && shownWorld())
        influence = 0.0f;
    if (influence > 0.0f) {
        // The street jitter is read only here (four noises), not for every column.
        const plasma::Vector<2, double> direction = jitter(x, y);
        float t = influence * 3.0f;
        if (t > 1.0f)
            t = 1.0f;
        float weight = 1.0f - (1.0f - t * t) * (1.0f - t * t);
        float a = (float)(cos(direction[0] * 360.0) * weight + 1.0);
        if (distance > a)
            distance = a;
        float b = (float)(cos(direction[1] * 360.0) * weight + 1.0);
        if (distance > b)
            distance = b;
    }
    if (influence > 0.65f) {
        double fade = (0.7 - influence) / 0.05f;
        if (!(fade > 0.0))
            fade = 0.0;
        distance *= (float)fade;
    }
    Region::Record *record = getRecord(x / BlocksPerSceneryRecord, y / BlocksPerSceneryRecord);
    if (record && (record->kind == Region::Record::SceneryMountain || record->kind == Region::Record::SceneryLake)) {
        float inside = 1.0f - record->shapeDistance(Fixed(x), Fixed(y));
        float square = 0.0f >= inside ? 0.0f : inside * inside;
        distance += square * 2.0f;
    }
    if (memo) *memo = distance;
    return distance;
}

plasma::Vector<3, float> World::pavingColor(int x, int y, int z)
// Paving color noise frequencies, offsets and amplitudes.
{
    float shade = ((noise(y * 0.01 + 98984.0, z * 0.3 + 8437.0) + noise(x * 0.01, z * 0.3)) * 0.5f + 1.0f) * 0.5f;
    float red = noise(m_pavingColorNoiseOffsets[0] + x * 0.005, m_pavingColorNoiseOffsets[1] + y * 0.005) * 20.0f;
    float green = noise(m_pavingColorNoiseOffsets[2] + x * 0.005, m_pavingColorNoiseOffsets[3] + y * 0.005) * 20.0f;
    // Procedural RGB palette and brightness coefficients for this surface.
    float blue = noise(m_pavingColorNoiseOffsets[4] + x * 0.005, m_pavingColorNoiseOffsets[5] + y * 0.005) * 20.0f;
    return clampColor(
        plasma::Vector<3, float>(red, green, blue) +
        (plasma::Vector<3, float>(200.0f, 200.0f, 200.0f) * shade + plasma::Vector<3, float>(50.0f, 50.0f, 50.0f)));
}

void Dungeon::transform(int &x, int &y, int &z) const
{
    switch (m_rotation % 4) {
    case 1:
        std::swap(x, y);
        x = m_sizeX - x - 1;
        break;
    case 2:
        x = m_sizeX - x - 1;
        y = m_sizeY - y - 1;
        break;
    case 3:
        std::swap(x, y);
        y = m_sizeY - y - 1;
        break;
    }
    if (m_reflectY)
        y = m_sizeY - y - 1;
}

void Dungeon::inverseTransform(int &x, int &y, int &z) const
{
    if (m_reflectY)
        y = m_sizeY - y - 1;
    switch (m_rotation % 4) {
    case 1:
        std::swap(x, y);
        y = m_sizeY - y - 1;
        break;
    case 2:
        x = m_sizeX - x - 1;
        y = m_sizeY - y - 1;
        break;
    case 3:
        std::swap(x, y);
        x = m_sizeX - x - 1;
        break;
    }
}

// The record's weight at a block column: the square of one less the normalized shape distance, 0
// outside the shape.
float Region::Record::influence(const Fixed &x, const Fixed &y)
{
    float weight = 1.0f - shapeDistance(x, y);
    if (weight <= 0.0f)
        return 0.0f;
    return weight * weight;
}

}
