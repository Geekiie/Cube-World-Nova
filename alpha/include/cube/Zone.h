// Zone owns 256-by-256 terrain columns, generated objects and creatures, plants, houses and cell object lists. Its critical section protects concurrent updates. Unidentified state remains opaque.
#pragma once
#include <atomic>
#include <memory>
#include "cube/CountrySurface.h"
#include "cube/CrownGatehouse.h"
#include "cube/WollayMarket.h"
#include "cube/RedWatch.h"
#include "cube/BlockJournalIndex.h"
#include "cube/Typefoundry.h"
#include "cube/BellCasting.h"
#include "cube/PitchCourt.h"
#include "cube/WollayEcology.h"
#include "cube/WollaySky.h"
#include "cube/WollayOmens.h"
#include "cube/HerdTracks.h"
#include "cube/WollayOldVoices.h"
#include "cube/WollayLocal.h"
#include <windows.h>
#include <array>
#include <list>
#include <map>
#include "cube/CountryCircuits.h"
#include "cube/RoadSignPost.h"
#include "cube/BridgeDeck.h"
#include <set>
#include <string>
#include <vector>
#include "cube/Field.h"
#include "cube/SleepingHill.h"
#include "cube/Fixed.h"
#include "cube/Inventory.h"
#include "cube/Region.h"
#include "cube/TownDepthPlan.h"
#include "cube/TownFixtureSlots.h"

namespace cube {

class House;
struct Spawn;

// Zone object types (Zone::ObjectState::type) named by World's static object keys
// (World:m_staticKeys: L"FireTrap" for 6,...). World::update seats creatures on the stools and
// benches, lays them on the beds and mats, and lets the traps hurt them. The building generators
// use this same ID domain; World's static keys name their furniture variants.
enum StaticObjectType {
    StaticObjectCastleShelf1 = 35,
    StaticObjectCastleShelf2 = 36,
    StaticObjectCastleShelf3 = 37,
    StaticObjectStoneShelf1 = 38,
    StaticObjectStoneShelf2 = 39,
    StaticObjectStoneShelf3 = 40,
    StaticObjectSandstoneShelf1 = 41,
    StaticObjectSandstoneShelf2 = 42,
    StaticObjectSandstoneShelf3 = 43,
    StaticObjectStatue = 0,
    StaticObjectDoor = 1,
    StaticObjectBigDoor = 2,
    StaticObjectWindow = 3,
    StaticObjectGate = 5,
    StaticObjectFireTrap = 6,
    StaticObjectSpikeTrap = 7,
    StaticObjectStompTrap = 8,
    StaticObjectLever = 9,
    StaticObjectChest = 10,
    StaticObjectTable = 12,
    StaticObjectStool = 16,
    StaticObjectBench = 18,
    StaticObjectBed = 19,
    StaticObjectBedTable = 20,
    StaticObjectMarketStand1 = 21,
    StaticObjectBarrel = 24,
    StaticObjectCrate = 25,
    StaticObjectOpenCrate = 26,
    StaticObjectSack = 27,
    StaticObjectShelter = 28,
    StaticObjectCupboard = 29,
    StaticObjectDesktop = 30,
    StaticObjectCounter = 31,
    StaticObjectShelf1 = 32,
    StaticObjectRuneStone = 45,
    StaticObjectStreetLight = 50,
    StaticObjectFence1 = 52,
    StaticObjectVase1 = 56,
    StaticObjectCampfire = 65,
    StaticObjectTent = 66,
    StaticObjectBeachTowel = 68,
    StaticObjectSleepingMat = 69,
    // The crafting stations (GameController::update's "[R] Use..." prompts).
    StaticObjectFurnace = 71,
    StaticObjectAnvil = 72,
    StaticObjectSpinningWheel = 73,
    StaticObjectLoom = 74,
    StaticObjectSaw = 75,
    StaticObjectWorkbench = 76,
    StaticObjectCustomizationBench = 77,
    StaticObjectCastleWindow = 4,
    StaticObjectTable14 = 14,
    StaticObjectStoneTable = 13,
    StaticObjectStoneStool = 15,
    StaticObjectSandstoneStool = 17,
    StaticObjectMarketStand2 = 22,
    StaticObjectMarketStand3 = 23,
    StaticObjectShelf2 = 33,
    StaticObjectShelf3 = 34,
    StaticObjectCorpse = 44,
    StaticObjectArtifact = 46,
    StaticObjectFlowerBox1 = 47,
    StaticObjectFlowerBox2 = 48,
    StaticObjectFlowerBox3 = 49,
    StaticObjectFireStreetLight = 51,
    StaticObjectFence2 = 53,
    StaticObjectFence3 = 54,
    StaticObjectFence4 = 55,
    StaticObjectVase2 = 57,
    StaticObjectVase3 = 58,
    StaticObjectVase4 = 59,
    StaticObjectVase5 = 60,
    StaticObjectVase6 = 61,
    StaticObjectVase7 = 62,
    StaticObjectVase8 = 63,
    StaticObjectVase9 = 64,
    StaticObjectBeachUmbrella = 67,
    // GameController constructor: the chest-top sprite has its own table slot.
    StaticObjectChestLid = 11
};
// Number of entries, not an ID.
enum {
    StaticObjectTypeCount = 78
};
// The nine vases, StaticObjectVase1.. StaticObjectVase9 (a house's and a dungeon's random vase).
enum {
    StaticObjectVaseCount = StaticObjectVase9 - StaticObjectVase1 + 1
};

// Object states: a generated chest in state 2 spills its inventory on first use.
enum StaticObjectState {
    StaticObjectInactive = 0,
    StaticObjectActive = 1,
    StaticObjectStockedChest = 2
};

// The update's four airship courses.
enum AirshipFlightState {
    AirshipFlyBehindHome = 0,
    AirshipReturnHome = 1,
    AirshipFlyAheadOfHome = 2,
    AirshipFlyToDestination = 3
};

// Plant type indexes GameController's plant-sprite table; these values differ from SpriteId.
enum PlantType {
    PlantFlowers2 = 0,
    PlantFlowers = 1,
    PlantGrass = 2,
    PlantGrass2 = 3,
    PlantGrass3 = 4,
    PlantUnderwaterPlant = 5,
    PlantCoral = 6,
    PlantAlga = 7,
    PlantLavaFlower = 8,
    PlantLavaGrass = 9,
    PlantThornPlant = 10,
    PlantEchinacea2 = 11,
    PlantLeaf = 12,
    PlantLantern02 = 13,
    PlantPlantTorch = 14,
    PlantStone = 15,
    PlantStone2 = 16,
    PlantChristmasTree = 17,
    PlantTendril = 19,
    PlantTulipsColorful = 20,
    PlantCornflower = 21,
    PlantReed = 22,
    PlantPumpkinLeaves = 23,
    PlantPineappleLeaves = 24,
    PlantSunflower = 25,
    PlantBeanTendril = 26,
    PlantDesertFlower01 = 27,
    PlantDesertFlower02 = 28,
    PlantWheat = 29,
    PlantCorn = 30,
    PlantWaterLily01 = 31,
    PlantWaterLily02 = 32,
    PlantInnSign = 33,
    PlantShopSign = 34,
    PlantWeaponShopSign = 35,
    PlantArmorShopSign = 36,
    PlantIdentifierSign = 37,
    PlantSmithySign = 38,
    PlantCarpentersshopSign = 39,
    PlantWeavingmillSign = 40,
    PlantIvy = 41,
    PlantWallRosesRed = 42,
    PlantWallRosesWhite = 43,
    PlantIncaArt1 = 44,
    PlantIncaArt2 = 45,
    PlantIncaArt3 = 46,
    PlantIncaArt4 = 47,
    PlantCrest1 = 48,
    PlantWallSkull = 49,
    PlantCastleChain = 50,
    PlantTorchRead = 51,
    PlantTorchGreen = 52,
    PlantTorchBlue = 53,
    PlantTorchYellow = 54,
    PlantLiana = 55,
    PlantChandelier = 56,
    PlantCobwebs = 57,
    PlantCobwebs2 = 58,
    // Effect-only plants: render emits leaves and ambient calls, not sprites.
    PlantLeafEmitter = 60,
    PlantBirdAndOwlEmitter = 61,
    PlantBird2Emitter = 62,
    PlantBird3Emitter = 63,
    PlantMeadowBell = 64,
    PlantMeadowPoppy = 65,
    PlantMoonShell = 66,
    PlantInnRoadBoots = 67,
    PlantInnRoadMap = 68,
    PlantInnStewPot = 69,
    PlantMarshRush = 70, PlantFloweringSedge = 71,
    PlantFrostedSeedheads = 72, PlantTideWrack = 73, PlantLandingLine = 74,
    // 2.2.226: the dungeon looks' own growths, 80..199 (CaveFoliage.h: look index * 3 + kind).
    PlantCaveGrowth = 80,
};

// The serializer removes unsupported plants; the light pass tests bit 0. Individual flags are bit
// indices; use (1 << flag) to form a mask.
enum PlantFlag {
    PlantFlagEmissive = 0,
    PlantFlagNeedsSupport = 1,
    PlantFlagSway = 2,
    PlantFlagNeedsLitBracket = 3,
    PlantFlagUndergroundLamp = 4,
    PlantFlagRiverRoot = 5
};

// A fixed item stays where the generator places it instead of settling on terrain. Individual
// flags are bit indices; use (1 << flag) to form a mask.
enum ZoneItemFlag {
    ZoneItemFlagFixed = 0,
    ZoneItemFlagGeneratedMaterial = 1,
    ZoneItemFlagCivicCargo = 2,
    ZoneItemFlagAngledCatch = 3,
    ZoneItemFlagVillageCrop = 4
};

// Generation records emitted for entrances, guards, resource and creature groups.
enum GenerationMarkerKind {
    GenerationMarkerNone = 0,
    GenerationMarkerEntrance = 5,
    GenerationMarkerGuard = 6,
    GenerationMarkerItemGroup = 9,
    GenerationMarkerCreatureGroup = 10
};

class Zone {
public:
    // A saved block change; loading verifies terrain support.
    struct Plant {
        Plant()
            : color(1.0f, 1.0f, 1.0f),
              flags((1 << PlantFlagNeedsSupport))
        {}

        // The zone generator's plants : 0..4 and 9..12 on land, 5..7 under water, 22 reeds, 27/28 rare
        // plants, 31/32 floating on water.
        int type; // index into GameController's plant sprites at
        plasma::Vector<3, Fixed> position;
        float scale;
        float rotation;                 // degrees about z
        float daylight;                 // cubeLight, 0..255
        plasma::Vector<3, float> color; // Initially white; light color of a lit plant.
        // Bit zero emits light, bit one requires terrain support and starts set, bit two identifies reeds
        // and some plants.
        unsigned int flags;
        // Padding excluded from copies.
    };
    // Shared object state, including the occupant creature identifier.
    struct ObjectState {
        ObjectState()
            : active(StaticObjectActive),
              transitionTime(0),
              unused38(0),
              occupantId(0)
        {}

        int type;
        plasma::Vector<3, Fixed> position;
        int rotation;
        plasma::Vector<3, float> size;
        // State one enables door collision; state two spills the inventory of a stocked chest.
        unsigned char active;
        // Milliseconds since active last changed (World::update counts it up; setObjectActive reverses a
        // transition in progress; render moves doors, gates, traps and lids by it).
        int transitionTime;
        int unused38; // zeroed by the constructor, copied with the state; nothing reads it
        long long occupantId;
    };
    // A placed object combines shared state, inventory and four integers.
    struct Object : ObjectState {
        Object()
            : linkedObjectIndex(-1),
              unused17c(-1),
              unused180(-1),
              unused184(0)
        {}

        Inventory inventory;
        int linkedObjectIndex; // Lever or rune-stone target index.
        // Unused integers initialized to (-1, -1, 0) and retained by copies.
        int unused17c;
        int unused180;
        int unused184;
    };

    // Native PacketObjects uses this exact state layout for the moving hulls near a player.
    struct AirshipState {
        // Everything zero, state 1.
        AirshipState()
            : id(0),
              unused08(0),
              position(Fixed(0), Fixed(0), Fixed(0)),
              velocity(0, 0, 0),
              rotation(0),
              home(Fixed(0), Fixed(0), Fixed(0)),
              heading(0),
              destination(Fixed(0), Fixed(0), Fixed(0)),
              state(AirshipReturnHome)
        {}

        long long id;                      // the World map's key
        unsigned char unused08;            // zeroed by the constructor, copied with the state; nothing reads it
        plasma::Vector<3, Fixed> position; // Compared with the player position.
        // Airship motion state: circle out, fly home, circle, then fly to the destination, with velocity,
        // heading and two target places.
        plasma::Vector<3, float> velocity; // Velocity in blocks per second.
        // Copied into currentRotation when the world adopts the airship state.
        float rotation;
        plasma::Vector<3, Fixed> home;        // states 0..2 circle it
        float heading;                        // degrees
        plasma::Vector<3, Fixed> destination; // state 3 flies there
        unsigned char state;
    };
    // An airship with current and target pose and its rider set. Collision checks use the transformed airship sprite.
    struct Airship : AirshipState {
        Airship()
            : currentPosition(Fixed(0), Fixed(0), Fixed(0)),
              currentRotation(0),
              unused9c(0)
        {}

        // The ids of the creatures riding it: World::update carries them along.
        std::set<long long> riders;
        // The adopted state initializes current position and rotation; update interpolates the pose and carries riders with it.
        plasma::Vector<3, Fixed> currentPosition;
        float currentRotation; // degrees about z
        int unused9c;          // zeroed by the constructor; nothing reads it
    };
    // An item lying on the ground in a zone.
    struct ZoneItem {
        ZoneItem()
            : scale(1.0f / 14.0f),
              flags(0),
              dropTime(0),
              hiddenTimeRemaining(0),
              dropDay(-1),
              spawnKey(0), reservedId(0), reservationMs(0), reservedName{}
        {}

        bool operator==(const ZoneItem &other) const
        {
            return item == other.item && position == other.position && rotation == other.rotation &&
                   scale == other.scale && flags == other.flags && dropTime == other.dropTime &&
                   hiddenTimeRemaining == other.hiddenTimeRemaining && dropDay == other.dropDay && spawnKey == other.spawnKey &&
                   reservedId == other.reservedId && (reservationMs > 0) == (other.reservationMs > 0);
        }

        unsigned int pickupKey() const
        {
            if (spawnKey) return spawnKey;
            // Generated items exist on both peers before their first zone snapshot.
            const auto x = static_cast<unsigned long long>(position[0].raw);
            const auto y = static_cast<unsigned long long>(position[1].raw);
            return (static_cast<unsigned int>(x ^ (x >> 32)) * 16777619u) ^
                   static_cast<unsigned int>(y ^ (y >> 32));
        }
        bool availableTo(long long playerId, const char *name) const
        {
            // A cold join can see the carried crop before the resident streams in.
            if(flags & (1<<ZoneItemFlagCivicCargo))return false;
            return reservationMs <= 0 || (reservedId == playerId &&
                   strncmp(reservedName, name, sizeof(reservedName)) == 0);
        }

        Item item;
        plasma::Vector<3, Fixed> position;
        float rotation;
        float scale;         // initially 1/14
        unsigned char flags; // 1 << ZoneItemFlagGeneratedMaterial for generated materials
        int dropTime;
        int hiddenTimeRemaining;
        int dropDay;
        unsigned int spawnKey;
        long long reservedId;
        int reservationMs;
        char reservedName[16];
    };
    // An item-bearing generation record with world position.
    struct GenerationMarker {
        GenerationMarker();
        // Initializes the record.
        GenerationMarker(const GenerationMarker &other)
            : kind(other.kind),
              item(other.item),
              spawnIndex(other.spawnIndex),
              race(other.race),
              position(other.position)
        {}

        int kind;
        Item item;
        int spawnIndex; // -1 initially
        int race;       // -1 initially
        plasma::Vector<3, Fixed> position;
    };
    // A changed block and its world coordinates.
    struct CubeChange {
        CubeChange()
            : day(0)
        {}

        plasma::Vector<3, int> position;
        Block block;
        int day;
    };
    // A zone-owned object containing two wide-string-keyed trees; the second tree also owns string values.
    struct Record94 {
        std::set<std::wstring> unused00;
        std::map<std::wstring, std::wstring> unused08;
    };
    // An unexamined cell-list record.
    struct CellRecord {
        CellRecord(Object *object, plasma::Vector<3, int> id)
            : object(object),
              id(id)
        {}
        Object *object;            // placed object in this cell
        plasma::Vector<3, int> id; // zone x/y and object index
    };

    Zone();
    virtual ~Zone();

    std::list<Plant> m_plants;
    // Dynamic camp stations occupy reserved trailing slots. Vanilla save indices precede them.
    int m_innHearthSlot = -1;
    // 2.2.15 (CustomizationBench.h): the ward forge's customization bench, the last fixed object
    // generated before the zone's saved changes load; -1 elsewhere.
    int m_benchSlot = -1;
    // Set only by a successfully generated deep machine room, before its portable objects.
    int m_pumpAxisY=-1,m_pumpBed=0,m_pumpIndex=-1,m_pumpStage=0;
    int m_travelCampBase = -1;
    bool m_waitingForCampLedger = false;
    std::vector<Object> m_objects;
    TownFixtureSlots m_shopSlots;
    std::vector<std::array<int,3>> m_oldFarmProduce; // historical harvest column and material ID
    // The guild's four trade displays are regenerated beside their block counters.
    // They have no interaction or saved index in the native object table.
    std::vector<ObjectState> m_guildDisplays;
    // Owned spawns created by the zone generator.
    std::vector<Spawn *> m_spawns;
    country::Roads m_countryRoads;
    // Cart-road signposts standing in this zone (RoadSignPlanting.inl); rebuilt with the zone.
    std::vector<roadsign::Post> m_roadSigns;
    // 2.2.17b: the rope bridges over this zone (OrdinaryRoads.h ropeSpans), generation-only and never
    // saved; the client sways what it draws there (RopeSway.inl).
    std::vector<bridge::RopeSpan> m_ropeSpans;
    std::vector<country::Fixture> m_countryPlaces;
    std::vector<Object> m_countryFittings;
    int m_countryFirstObject=-1;
    // 2.2.39 (TownLife.inl): the first of the town-life fittings appended after the saved changes
    // (furnished Crown ring houses, the raid repair works); never saved, regenerated each load.
    int m_townLifeFirst=-1;
    bool m_cavernRelief=false;
    // Confluence-revision worlds vary each mine floor's outline and never repeat a family's formation.
    bool m_cavernVariety=false;
    // Polish-revision worlds (territories 7+) carve each mine floor as an open natural landscape.
    bool m_cavernLandscape=false;
    town_depths::Plan m_depthPlan;
    int m_depthTownX=-1, m_depthTownY=0, m_depthGrade=0;
    bool m_depthGrand=false;   // patch 731: the town over these floors is a wide capital (not saved; set as the floors are planned)
    // Patch 712: how far the town's level stretches its linked floors (0..4; CavernLandscape.inl linkedLand).
    unsigned char m_depthScale=0;
    // 2.2.6 depth residency (landscape towns): each column's surface base and lowest surface
    // opening before the floors were carved, and whether the floors are currently trimmed
    // away (the town's floors are stored only while a traveler is near its tower or below).
    std::vector<short> m_depthBase,m_depthOpening;
    // Seeds and seats of accepted fans, kept across column eviction. They
    // are regenerated on zone load and never added to the save or wire.
    struct AmberSeat { unsigned seed; int root; unsigned char x,y,length; bool pendant; };
    std::vector<AmberSeat> m_depthAmber;
    bool m_depthTrimmed=false;
    redwatch::Watch m_redWatch;
    int m_depthFixedFirst=0, m_depthFixedCount=0, m_depthObjectFirst=0, m_depthObjectCount=0;
    int m_depthItemFirst=0, m_depthItemCount=0;
    int m_lakeshoreSpawnCount=0, m_lakeshoreFurniture=0;
    int m_depthCleared=0, m_depthSurveys=0, m_depthPending=0;
    unsigned char m_journeyStage[town_depths::MaxFloors]={};
    unsigned char m_fieldKitHistory[town_depths::MaxFloors]={};
    // Absolute rows of linked keeper doors centred in this zone. Render hint only.
    int m_keeperRows[town_depths::MaxFloors]={};
    unsigned char m_vaultPhase[town_depths::MaxFloors]={};
    unsigned m_vaultClock[town_depths::MaxFloors]={};
    unsigned m_openingVaults=0,m_journeyPrepared=0;
    int m_journeySignalIndex[town_depths::MaxFloors]={}; // index+1 in the fixed prefix
    bool m_depthLedgerReady=false;
    unsigned m_depthRetryAt=0;
    ecology::Local m_ecology;
    std::vector<herd_tracks::Mark> m_herdTracks;
    int m_fireflyBeat=-1;unsigned long long m_fireflyVisited[4]={};
    hill::Site m_sleepingHill;
    long long m_moonwakeId=0; // derived again from the home-zone spawn on every load
    std::vector<Airship *> m_airships; // owned
    std::vector<ZoneItem> m_items;
    struct OreWear {int x,y,z,kind;float done;unsigned when;};
    std::vector<OreWear> m_oreWear;
    // Player-placed buildings, sent in BuildingListPacket updates.
    struct Building {
        int model;                       // World::lookup's index
        plasma::Vector<3, int> position; // the model's corner block
    };
    std::vector<Building> m_buildings;
    std::vector<GenerationMarker> m_generationMarkers;
    std::vector<int> unused54; // Only constructed and destroyed; intended element meaning is unknown.
    // Zone coordinates used by the save key zone<x>_<y>.
    plasma::Vector<2, int> m_position; // Initially (0, 0).
    // The zone is saved when this list is nonempty or m_modified is set.
    std::vector<CubeChange> m_blockChanges;
    bool m_needsServerUpdate; // client requests state until a reply arrives
    bool m_modified;          // false; World::saveZone saves a dirty zone when set
    bool m_homeRestorePending = false;
    bool m_objectsChanged;    // An object update is queued.
    // Region-cell level, quality and generation kind copied into this zone.
    Region::Cell cell;
    // Owned houses created by the house generator.
    std::vector<House *> m_houses;
    // Derived from the same occupied lot as the counter. Never serialized.
    struct ShopRoof { int x,y,z,trade; };
    std::vector<ShopRoof> m_shopRoofs;
    std::vector<Record94 *> unused94; // owned; nothing fills or reads it, the destructor deletes its elements
    int m_harborCrewFirst=0,m_harborCrewCount=0;
    // 2.2.10 rare elites (RareElites.h): their base slots, so a zone saved before them keeps its timers.
    int m_eliteFirst=0,m_eliteCount=0;
    // 2.2.16 roaming wild groups (FoeDensity.inl) and a town floor's added beasts (TownDepths.cpp
    // addPopulation): their slots, so a zone saved before them keeps its timers (Serializer.cpp).
    int m_roamFirst=0,m_roamCount=0;
    int m_floorPackFirst=0,m_floorPackCount=0;
    int m_crownHomeCount=0;           // Extra fixed residents and furnishings inside Crown homes.
    int m_baseSpawnCount;             // 0
    int m_populationDays;             // Days accumulated by populateZone.
    // The 256-by-256 block columns.
    Field *m_fields;
    std::shared_ptr<country_view::Surface> m_countrySurface;
    std::atomic<unsigned long long> m_countryDirty{0};
    int m_arenaKind = 0;      // Regenerated from the seed in eligible unoccupied zones.
    int m_arenaFloor = 0;
    // One object list per eight-by-eight-block cell, indexed by (y % 32) * 32 + x % 32.
    std::list<CellRecord> *m_cells;
    CRITICAL_SECTION m_lock;
    // Same zone save transaction as the goods a traveler offers for barter.
    wollay::MarketStock m_market;
    long long m_supperClaims[8]{};
    // Patch 732 (WindowPane.h): the lattice windows in this zone's walls, one per column of an opening. Found
    // from the finished blocks a few columns a step (m_windowRow: the zone's columns x below it are done), never
    // saved. m_windowPending: strips along an edge left until the zone beyond is loaded (bits W, E, S, N).
    struct WindowFrame { int x, y, z; unsigned char height, axis; };
    std::vector<WindowFrame> m_windowFrames;
    int m_windowRow = 0;
    unsigned m_windowPending = 0, m_windowRetry = 0;
    omen::Spot m_omen;
    sky::Feature m_skyFeature;
    std::vector<sky::Cell> m_skyCells;
    struct AlderListener {
        long long player=0;
        std::array<unsigned char,16> seal{};
        int heard=0;
    };
    struct AlderBather {
        long long player=0;
        std::array<unsigned char,16> seal{};
        int slot=-1;
        plasma::Vector<3,Fixed> stone{},start{};
        float hp=0;
        unsigned elapsed=0,lastTick=0;
    };
    std::vector<AlderBather> m_alderBathers;
    std::vector<AlderListener> m_alderListeners;
    bool m_alderLessonPlaying=false;
    unsigned m_alderLessonTick=0;
    int m_alderLessonNote=0;
    bool m_alderBath=false;
    long long m_alderPiper=0;
    std::array<unsigned char,16> m_alderPiperSeal{};
    plasma::Vector<3,Fixed> m_alderRackPosition{};
    unsigned m_alderPipeTick=0,m_alderWolfStart=0;
    bool m_alderWolfQuiet=false,m_alderWolfHeard=false;
    int m_alderTune=-1,m_alderNote=0,m_alderFlags=-1,m_alderVerseBeat=-1;
    int m_voiceSite=-1,m_voiceFloor=0,m_voiceWatcher=-1;
    bool m_voiceGazeLoaded=false;
    // 2.2.39 an ancient ruin or sealed gate in this zone (AncientLayers.inl): kind<<8|people<<4|relic+1.
    int m_ancientSite=-1,m_ancientX=0,m_ancientY=0,m_ancientTurn=0,m_ancientFloor=0,m_ancientStep=0;
    // The first object and spawn that site appended (-1: none), after every older one and before the saved
    // changes; Serializer::loadZone still reads a zone saved before them.
    int m_ancientFirstObject=-1,m_ancientFirstSpawn=-1;
    // 2.2.40 a world-scale landmark in this zone (WorldLandmarks.h): its kind (-1 none), frame and numbers.
    int m_landmark=-1,m_landmarkX=0,m_landmarkY=0,m_landmarkTurn=0,m_landmarkBase=0,m_landmarkA=0,m_landmarkB=0;
    int m_landmarkFirstObject=-1,m_landmarkFirstSpawn=-1; // its chest and residents (Serializer::loadZone)
    // 2.2.40: the same for the later generator tails, in generation order (a sky cluster's upper reaches,
    // SkyReaches.inl; the Endless Tower, EndlessTower.h): set around the call when it appended anything.
    int m_reachFirstObject=-1,m_towerFirstObject=-1,m_towerFirstSpawn=-1;
    // Patch 708: an overworld place in this zone (WildPlaces.h): which of the fifty (-1 none), its frame,
    // datum and key, and the first object and spawn it appended (Serializer::loadZone).
    int m_wildPlace=-1,m_wildPlaceX=0,m_wildPlaceY=0,m_wildPlaceTurn=0,m_wildPlaceBase=0;
    unsigned m_wildPlaceKey=0;
    int m_wildPlaceFirstObject=-1,m_wildPlaceFirstSpawn=-1;
    // Patch 723: the spawns appended after the population's own (a town's works, people and stock, the reef,
    // the old peoples' guardians, the wild places' people, the open water's shoals), which a population
    // refresh keeps (LateSpawns.h); and the first spawn of the shoals (Serializer::loadZone).
    std::vector<Spawn *> m_lateSpawns;
    int m_shoalFirstSpawn=-1;
    int m_roadSite=-1,m_roadMarker=-1,m_roadView=-1,m_roadWatch=-1;
    int m_medicineBay=-1;
    int m_accordBench=-1,m_accordPortions=0;
    unsigned m_accordCheck=0;long long m_accordCart=-1;
    bool m_accordLoaded=false;
    int m_crownGateFace=-1;
    int m_crownLift[2][2]={{-1,-1},{-1,-1}};
    std::vector<crownentry::Cell> m_crownSlats;
    // Generation-only land use. The original paid household, furniture and saved object
    // slots keep their parcel; independently laid travel routes walk around it.
    std::vector<std::array<int,4>> m_builtParcels;
    int m_plotBeingBuilt=-1;
    std::vector<unsigned char> m_roadProtected;
    bool roadParcel(int x,int y) const {
        const int a=x-m_position[0]*256,b=y-m_position[1]*256;
        return !m_roadProtected.empty() && unsigned(a)<256 && unsigned(b)<256 && m_roadProtected[a+b*256];
    }
    std::vector<unsigned char> m_pilgrimStreets;
    int m_scarPhase=-1;
    int m_scarBasin=0,m_scarBed=0,m_scarBiome=0;
    // Deep pages separate their edits and fixed actors from the rooted surface.
    std::int64_t m_scarInstance=0;
    bool m_scarPageLoaded=false;
    int m_scarCeiling=0;
    // Polish-revision worlds carve each Scar floor as an open natural landscape.
    bool m_scarLandscape=false;
    // Native lamps, floor-relative, indexed once while carving.
    // Positions follow their supporting masonry when an absolute page moves.
    plasma::Vector<3,int> m_scarWicks[11]{}; // 2.2.39: nine lamps, an Abyss shrine's or cache's (Abyss.h)
    int m_scarWickCount=0;
    plasma::Vector<3,int> m_scarVoiceFace{},m_scarVoiceAir{};
    unsigned m_scarVoiceEntered=0,m_scarVoiceLast=0,m_scarVoiceCheck=0;
    bool m_scarVoiceFitted=false,m_scarVoiceNear=false,m_scarVoicePlayed=false,m_scarVoiceChecked=false;
    int m_scarPeopleFirst=0,m_scarPeopleCount=0,m_scarStationsFirst=0,m_scarStationsCount=0;
    // 0 unread, 1 guarded, 2 cleared, 3 defeated pending disk commit.
    foundry::Attempt m_typefoundry;
    archivecourt::Apparatus m_archiveApparatus;
    int m_scarGate=0;
    int m_scarLiftFrame=-1;
    unsigned m_scarLiftAt=0;
    unsigned m_scarKey=0,m_scarRetry=0;
    int m_skyFloor=0, m_deepFloor=0, m_deepLane=0;
    // 2.2.9 (revision 7): the sky stair's stepping stones, world x, y and top per stone
    // (generated with the cluster, never saved). heights::airAt softens a fall beneath them.
    std::vector<int> m_skySteps;
    // 2.2.39: the zone's rope ladder, old stone lift and zipline (airways::Way, AirWays.h; generated
    // with the zone, never saved).
    std::vector<int> m_airWays;
    // Local hearing only. Revisiting the same chamber preserves its quiet interval.
    int m_listeningChamber=-1;
    unsigned m_chamberEntered=0,m_chamberHeardAt[4]={};
    bool m_chamberHeard[4]={};
    int m_bankRevision=0;
    bool m_bankHistoryReady=true;
    // Town, raid and construction day already applied to this streamed zone.
    std::vector<std::array<int,4>> m_raidYards;
    BlockJournalIndex m_blockIndex;
    bool recordBlock(const CubeChange &change) { return m_blockIndex.append(m_blockChanges,change); }
    // Only generated river columns set these bits. Still water on a separate bank stays quiet.
    std::vector<unsigned> m_flowingWater;
    void markRiverWater(int x,int y) {
        if(m_flowingWater.empty())m_flowingWater.resize(2048,0u);
        const unsigned cell=unsigned((y&255)*256+(x&255));
        m_flowingWater[cell>>5]|=1u<<(cell&31);
    }
    bool riverWater(int x,int y) const {
        const unsigned cell=unsigned((y&255)*256+(x&255));
        return !m_flowingWater.empty() && (m_flowingWater[cell>>5]&(1u<<(cell&31)))!=0;
    }
};

// A zone plant or decoration, also copied into chunk plant lists during meshing.
typedef Zone::Plant Plant;

}
