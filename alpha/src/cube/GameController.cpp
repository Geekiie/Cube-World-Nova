#include "cube/SessionClock.h"
#include "cube/MarketProduceDisplay.h"
#include "cube/ShopWares.h"
#include "cube/ZoneSurvey.h"
#include "cube/CaveFoliage.h"
#include "cube/OpenWaterSurface.h"
#include "cube/MountTravel.h"
#include "cube/ServerAddress.h"
#include "cube/Hosting.h"
#include "cube/DedicatedWorld.h"
#include "cube/PackIdentity.h"
#include "cube/ReefResidents.h"
#include "cube/KeeperNames.h"
#include "cube/CavernWorksites.h"
#include "cube/CampTents.h" // 2.2.18: camp tents are slept in
#include "cube/PackEquipment.h"
#include "cube/LegacyChoice.h"
#include "cube/TowerCrystal.h"
#include <climits>
#include "cube/CaravanEscort.h"
#include "FieldArrival.h"
#include <limits>
#include "BombBurst.h"
#include "cube/OreMining.h"
#include "cube/NovaFxIds.h" // 2.2.16: which effects fall (the particle update)
#include "MoonGoods.h"
#include "MoonFerry.h"
namespace cube {namespace foottrail {void reset();} namespace wonder_sky {void resetFalls();}}
#include "cube/PlainSight.h" // patch 713: work sounds are heard only from a source in sight
#include "cube/AirWays.h" // 2.2.39: rope ladders, old lifts, ziplines and the glide air (AirWaysClient.inl)
#include "cube/TravelWays.h" // 2.2.40: river boats, portage, the carter's wagons (TravelWaysClient.inl)
#include "cube/OrdinaryRoads.h"
#include "cube/RoadStories.h"
#include <unordered_map>
#include "cube/NovaUiFeel.h" // 2.2.39: runes, the raven's letters and the rumor wisp
#include "cube/TownRaids.h" // 2.2.39: a raided town's word by raven (towns)
#include <cwctype>
#include <cwchar>
#include "cube/GuildBoardView.h"
#include "cube/WollayRanger.h"
#include "cube/WollayCaves.h"
#include "cube/RedWatch.h"
#include "cube/WollayWard.h"
#include "cube/WollayWagonWitness.h"
#include "cube/Fieldcraft.h"
#include "cube/StarterKit.h"
#include "cube/LootLedger.h"
#include "cube/SmithTempers.h"
#include "cube/TravelRemedies.h"
#include "cube/CookingMeal.h" // 2.2.223: the cooking pot's dishes and meals
#include "cube/Venom.h" // patch 748: a poison's tick is a number, not a blow
#include "cube/CookingPotView.h" // 2.2.223: the cooking pot screen (CookingPotView.inl)
#include "cube/FieldMaterialSound.h"
#include "cube/FieldBench.h"
#include "cube/ClassSchools.h"
#include "cube/TravelLessons.h"
#include "cube/CountryWalk.h"
#include "cube/AnglersBook.h"
#include "cube/TownWorkTiming.h"
#include "cube/LivingLegacy.h"
#include "cube/PartyDowned.h"
#include "cube/EscortChoice.h"
#include "cube/Lifeways.h"
#include "cube/WollayResidents.h"
#include "cube/MineCounter.h"
#include "cube/NearbyFixtures.h"
#include "cube/CoinDrop.h"
#include "cube/MiningStrike.h" // 2.2.222: bombs' strength against ore (tooltip)
#include "cube/RoadWalkSurvey.h"
#include "cube/FollowCamera.h"
#include "cube/ShrineView.h"
#include "cube/ShrineOffering.h"
#include "cube/PartyRoster.h"
#include "CompanyRows.h"
#include "cube/InterfaceStyle.h"
#include "cube/TownGuild.h"
#include "cube/QuestScenarios.h"
#include "cube/GuildContracts.h"
#include "cube/GuildSurveyFinds.h"
#include "cube/ImpactGallery.h"
#include "cube/StillwaterFerry.h"
#include "cube/AirshipSnapshot.h"
#include "cube/TravelCamp.h"
#include "cube/TradingCargo.h"
#include "cube/HouseholdOrders.h"
#include "cube/TravelerIdentity.h"
#include "cube/RegionalFreight.h"
#include "cube/SeaShips.h"
#include "Nova.h"
#include "cube/LivingCompanions.h"
#include "cube/CampfireRest.h" // 2.2.39: the fireside rest and the well-rested state
#include "cube/WagonLedger.h"
#include "cube/WollayCombat.h"
#include "cube/WollayGoods.h"
#include "cube/QuickBelt.h"
#include "cube/WollayAngling.h"
#include "cube/WollayLegends.h"
#include "cube/TravelingCanvas.h"
#include "cube/StarVault.h"
#include "cube/WeaponSpirits.h" // 2.2.39: kindred weapons' words, the charge's cost
#include "cube/WollayEcology.h"
#include "cube/RoadAmbush.h"
#include "cube/WildCamps.h"
#include "cube/WildStories.h" // 2.2.39: remains, herds, skirmishes, a caravan beset
#include "cube/TownRumors.h" // 2.2.15: townsfolk who know of real places out there
#include "cube/NovaDialogMenu.h" // 2.2.16: the townsfolk's topics card (LocalConversation.inl)
#include "cube/SchoolWater.h"
#include "cube/WollayOmens.h"
#include "cube/WonderNights.h"
#include "cube/RumorSight.h"
#include "cube/FollowedStories.h"
#include "cube/WollayEquipment.h"
#include "cube/GearLevel.h"
#include "cube/WollayCrafting.h"
#include "cube/WollayPortalTravel.h"
#include "cube/WollayHome.h"
#include "cube/WorldDimensions.h"
#include "cube/WollayControls.h"
#include "cube/CombatMoves.h"
#include "cube/WallJump.h"   // patch 712: jump and jump roll off a climbed wall
#include "cube/CombatCombos.h"
#include "cube/BoomerangFlight.h"
#include "cube/WollayResidents.h"
#include "cube/WollayLandGeneration.h"
#include "cube/WollayScar.h"
#include "cube/Abyss.h" // 2.2.39 the Abyss
#include "cube/EndlessTower.h"
#include "cube/TowerTally.h"
#include "cube/TowerRubbings.h" // 2.2.40 the Endless Tower
#include "cube/DungeonBossRuntime.h" // 2.2.40: a tower guardian's name for the Chronicle
#include "cube/GuardianSubstance.h"
#include "cube/CelestialFarewell.h"
#include "cube/WollayHeights.h"
// GameController manages the game client, rendering chunks and saved-world previews.
#include "cube/GameController.h"
#include "cube/GratefulAdventurers.h"   // 2.2.225
#include "cube/PlainNames.h"   // 2.2.225
#include "cube/NovaMenuBar.h"
#include "cube/QuestItemsTab.h"
#include "cube/SupplyRunView.h" // patch 733: a cook's supply run
#include "cube/SupplyRuns.h"
#include "cube/NovaLogo.h"
#include "cube/ImpactFeel.h"
#include "cube/FieldSound.h"
#include "cube/MerchantBrowse.h"
#include "cube/NightService.h"
#include "cube/CrownShop.h"
#include "cube/SmithTempers.h"
#include "cube/SimulationTime.h"
#include "cube/FieldFrameTiming.h"
#include "cube/WollayGrovePortal.h"
#include "cube/FieldSightings.h"
#include "cube/FieldSurvey.h"
#include "cube/WorldBlocks.h"
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <iomanip>
#include <future> // 2.2.18: the menus' catalog jobs (FREEZE K)
#include <functional>
#include <chrono>
#include <memory>
#include "cube/widgets/ChatWidget.h"
#include "cube/widgets/CharacterStyleWidget.h"
#include "cube/widgets/CharacterWidget.h"
#include "cube/Audio.h"
#include "cube/widgets/AdaptionWidget.h"
#include "cube/widgets/EnchantWidget.h"
#include "cube/widgets/BlueprintPreviewWidget.h"
#include "cube/widgets/CharacterPreviewWidget.h"
#include "cube/BytesIO.h"
#include "cube/SmithStock.h"
#include "cube/Serializer.h"
#include "cube/widgets/VoxelWidget.h"
#include "BenchWorn.h"
#include "cube/Chunk.h"
#include "cube/FloorSkyLine.h"   // 2.2.12: floor skies' mesh cut (updateChunk)
#include "cube/MenuStage.h"      // 2.2.222g: the stone circle on the menu lookout
#include "cube/MeshWindow.h"     // 2.2.222g: the columns and corner sums of the chunk being meshed
#include <climits>
#include "cube/Vertex.h"
#include "cube/Field.h"
#include "cube/Region.h"
#include "cube/Noise.h"
#include "cube/CubeShader.h"
#include "cube/widgets/InventoryWidget.h"
#include "cube/widgets/SkillWidget.h"
#include "cube/SkillTreeView.h"  // 2.2.18 the skill book (SkillTreeView.inl)
#include "cube/KillExperience.h" // 2.2.20 kill_xp::scaled (missions, catches: the world's difficulty)
#include "cube/WorldDifficulty.h" // 2.2.20 the world difficulty (creation selector, catalog, seed packet)
#include "cube/ContinentPreview.h" // 2.2.20 the world list's continent preview
#include "cube/SkillTreeWorld.h" // 2.2.18 skill trees: techniques, prices, received hits
#include "cube/SkillIds.h"
#include "cube/Creature.h"
#include "cube/Network.h"
#include "cube/TownDepths.h"
#include "cube/MineCorner.h"
#include "cube/BasinCraft.h"
#include "cube/ScarStrata.h"
#include "cube/WollayOldVoices.h"
#include "cube/AncientLayers.h"
#include "cube/WorldLandmarks.h" // 2.2.40 world-scale landmarks
#include "cube/WildPlaces.h" // patch 708: the overworld places
#include "cube/Spawn.h"
#include "cube/widgets/MapOverlayWidget.h"
#include "cube/widgets/ObjectiveWidget.h"
#include "cube/widgets/OptionsWidget.h"
#include "cube/widgets/PreviewWidget.h"
#include "cube/widgets/SpeechWidget.h"
#include "cube/SpeechBubbleFrame.h"
#include "cube/RecipeLore.h"
#include "cube/DeathToll.h"
#include <random>
#include "cube/InnRegister.h"
#include "cube/CompanionBite.h"
#include "cube/RaidPost.h"
#include "cube/CliffHook.h"
#include "HookSwing.h"
#include "Inlay.h"
#include "cube/CookOrders.h"
#include "cube/KitchenSlip.h"
#include "cube/ServedDish.h"
#include "cube/CookGive.h"
#include "cube/WaystoneMenu.h" // patch 712: the waystone menu and the teleport
#include "cube/ArenaView.h"    // patch 740: the colosseum's screen
#include "cube/ArenaGames.h"
#include "cube/StandingGlow.h" // patch 712: activation effects that stand and glow
#include "cube/TackleMenu.h"
#include "cube/WollayAtlas.h"
#include "cube/WagonTicket.h"
#include "cube/CottageCard.h"
#include "cube/ForgeReview.h"
#include "cube/WareCard.h" // patch 736: the card of a ware on display (WareCardView.inl)
#include "cube/ReedwakeCard.h"
#include "cube/ChoirBird.h"
#include "cube/MineralBook.h"
#include "cube/SpiritFolio.h"
#include "cube/HiddenWayKeepsakes.h"
#include "cube/SurfaceShrines.h"
#include "cube/NovaSkin.h"
#include "cube/SpokenTongue.h"
#include "cube/NovaMenuLayout.h"
#include "cube/MenuBackdrop.h"
#include "plasma/D3D9Pool.h"
#include "cube/Sprite.h"
#include "cube/Server.h"
#include "cube/SoundIds.h"
#include "cube/WorkshopSounds.h"
#include "cube/LanrisVotive.h"
#include "cube/BoatMooring.h"
#include "cube/FishingIce.h"
#include "cube/WollaySwim.h"
#include "cube/SpriteIds.h"
#include "cube/RaceIds.h"
#include "cube/ShoreBanks.h"
#include "cube/CreatureIds.h"
#include "cube/widgets/CharacterWidget.h"
#include "cube/widgets/SpriteWidget.h"
#include "cube/StatCurves.h"
#include "cube/widgets/StartMenuWidget.h"
#include "cube/widgets/StatisticsWidget.h"
#include "cube/widgets/SystemWidget.h"
#include "cube/WorldInfo.h"
#include "cube/widgets/WorldPreviewWidget.h"
#include "plasma/Display.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/Font.h"
#include "plasma/Node.h"
#include "plasma/PLXStreamReader.h"
#include "plasma/ScalableFont.h"
#include "plasma/SmoothMeshShape.h"
#include "plasma/TextShape.h"
#include "plasma/Texture.h"
#include "plasma/Transformation.h"
#include "plasma/Widget.h"
#include "Thread.h"
#include <mmsystem.h>
#include "cube/StreetTalk.h" // 2.2.17: townsfolk talking to each other in speech bubbles
#include "cube/FoeTelegraphFx.h" // 2.2.18: enemy telegraph decals (client)
#include "cube/CoopConcord.h" // 2.2.40: co-op concords (ConcordView.inl)
#include "cube/FoeCries.h"       // 2.2.18: enemy cries made in memory
#include "cube/SpellSounds.h"    // 2.2.19: the mage schools' sounds made in memory
#include "cube/ElementArts.h"    // 2.2.19: the earth and electric mages' arts
#include "cube/RestSeat.h"
#include "cube/DropSelection.h"
#include "cube/ReachableDrops.h" // 2.2.18
#include "cube/SettlementVoices.h" // the castle court and the works' keepers speak for themselves

#include "PartyThreat.h"
namespace cube {
#include "BossEncounter.inl"
void flushSurveyWrites(WorldMap &); // 2.2.15 (WorldMap.cpp): survey tile writes held back by loadZone
// GameController's tuning values (anonymous: this file's own). Distances are in blocks, angles in
// degrees, times in milliseconds, rates per millisecond (for blend and blendFactor, cube/Noise.h).
namespace {
// 2.2.14 (freezes): the chunk and map threads run below normal priority, but the frame waits whenever
// they hold the world's zone lock. While they hold it they run at normal priority, so a busy desktop
// cannot starve them with the frame stuck behind them.
struct ZoneLockPriority {
    int was = GetThreadPriority(GetCurrentThread());
    ZoneLockPriority() { if (was != THREAD_PRIORITY_ERROR_RETURN && was < THREAD_PRIORITY_NORMAL) SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL); }
    ~ZoneLockPriority() { if (was != THREAD_PRIORITY_ERROR_RETURN && was < THREAD_PRIORITY_NORMAL) SetThreadPriority(GetCurrentThread(), was); }
    ZoneLockPriority(const ZoneLockPriority &) = delete;
    ZoneLockPriority &operator=(const ZoneLockPriority &) = delete;
};
// The camera.
enum {
    InitialCameraDistance = 16
}; // until the constructor zeroes it for the title screen
enum {
    TitleCameraPitch = 120
}; // the title screen's camera tilt
enum {
    CreationCameraDistance = 5
}; // the character and world creation screens
enum {
    CreationCameraPitch = 90
};
enum {
    WorldCreationCameraYaw = 180
}; // the world screens look at the scene from the other side
enum {
    MenuCameraDistance = 10
}; // the title, connect and list screens, the camera circling
enum {
    MenuCameraPitch = 100
};
enum {
    MaximumCameraDistance = 14
};
enum {
    CameraDistancePerWheelStep = 2
};
enum {
    CameraEscapeRayLength = 100
}; // a camera inside a block looks for open air from the player this far The map.
enum {
    MaximumMapZoom = 10
};
enum {
    MapDragSpeed = 4
}; // divided by the zoom The pointer and the lists of the start screens.
enum {
    ListDragSpeedGain = 2
}; // pointer pixels times milliseconds to scroll speed The streaming threads.
enum {
    ChunkVertexBudget = 0x2800000
}; // vertices meshed at a render distance of 100%. 2.2.222d (the player: "The render distance still doesn't go
   // very far. It's been sitting for a while and it wont go any further"): Alpha's 0x1800000 filled up
   // about 750 blocks out in wooded country, so the land stopped there whatever the setting; the
   // budget now reaches the full 1,024 blocks (the process is large-address-aware).
enum {
    ChunkThreadSleep = 5
};
enum {
    MapThreadSleep = 10
};
enum {
    ZoneThreadSleep = 20
};
enum {
    PlayableMeshRadius = 8
}; // "Please wait..." until the meshes reach this far around the camera The world and the player.
static arrival::Watch arrivalView;
enum {
    ChunkGridSide = 66
}; // chunks per side of the view square (2.2.9: 40 -> 66, room for the 1,024-block reach at 100%)
// 2.2.9: the render distance option sets the real terrain reach. Before, the 40-chunk square, the
// three-zone generation radius and the fog that ends at the meshed radius (2.2.6) held the view at
// about 618 blocks whatever the setting said; the setting only scaled a vertex budget that was not
// reached. Now 25% keeps that old ~640 blocks, the default 50% reaches 768 and 100% reaches 1,024.
// Test harness only (NOVA_PLAYTEST_UI): what the chunk thread's last pass saw, for the sight log.
struct StreamingProbe {
    std::atomic<long long> used{0}, budget{0};
    std::atomic<int> waiting{0}, evicted{0}, unmeshable{0}, nearestWaiting{0};
};
static StreamingProbe &streamingProbe() { static StreamingProbe p; return p; }
// Patch 743 (the player: NovaServer "is just going to act as a standalone server so I don't need to be in the game
// to host"; DedicatedWorld.h). Worlds that server's console added to the list (Save/worlds.db) while this
// game was open join the game's own list: they show without a restart, and a world made here afterwards
// takes the next free row instead of theirs. Called from the menus and connect(), on the game's thread.
static void adoptCatalogRows(GameController &g)
{
    if (!g.m_worldsDatabase.isOpen()) return;
    BytesIO total;
    bool found = false;
    int rows = 0;
    if (!g.m_worldsDatabase.readOptional("num", total, found) || !found || !total.take(rows)) return;
    for (int i = int(g.m_worlds.size()); i < rows && i < 4096; ++i) {
        WorldInfo *world = new WorldInfo;
        g.loadWorldInfo(i, world);
        g.m_worlds.push_back(world);
    }
}
// This game is a guest of the NovaServer running on this PC, in the world that server holds: the world
// keeps its own name here (the same place to stand and the same map as alone), and leaving it never
// opens the save while the server still has it.
static std::atomic<bool> &joinedHeldWorld() { static std::atomic<bool> joined{false}; return joined; }
static float meshReach(int preference)
{
    return 512.0f + 5.12f * (float)(std::max)(0, (std::min)(100, preference));
}
enum {
    InitialSeed = 123
}; // replaced by the menu seed before the world is set up
enum {
    PlantSpriteSlots = PlantCaveGrowth+cave_foliage::Looks*cave_foliage::Kinds
}; // m_plantSprites, by plant type
enum {
    PartyLifeBarCount = 32
}; // the other members of a party of four
enum {
    PetSearchRadiusSquared = 25
}; // the pet nearest the player, within five blocks
enum {
    RemoteSmoothingTime = 60
}; // a moved creature is drawn gliding to its new state
enum {
    ClassMasterRangeSquared = 16
}; // four blocks
enum {
    PetNameLengthLimit = 16
}; // characters; longer names are refused
enum {
    FormulaModifierCount = 11
}; // a learnt armour formula's random modifier, 0..10
enum {
    WarriorWeaponKinds = 3
}; // sword, axe, mace (one-handed or two-handed)
enum {
    SlowMotionSleep = 5
};
enum {
    GliderAcceleration = 10
}; // along the course
enum {
    AimHoldTime = 200
}; // after an attack the player keeps facing the aim this long
enum {
    RetreatSpeed = 20
}; // horizontal, plus RetreatSkillSpeed times the skill's bonus
enum {
    RetreatSkillSpeed = 15
};
enum {
    RetreatRise = 5
}; // vertical, plus RetreatSkillRise times the skill's bonus
enum {
    RetreatSkillRise = 12
};
// Particles, lights and pointing.
enum {
    VoxelParticleDelay = 1000
}; // a broken model's particles start up to this late
enum {
    VoxelParticleLifetime = 5000
};
enum {
    ImpactParticleChance = 8
}; // one in eight steps of a clipped impact sheds a particle
enum {
    ParticleGravity = 30
}; // blocks per second squared
enum {
    HitLightDuration = 400
};
enum {
    WeaponHitLightRadius = 20
};
enum {
    SupportRayLightRadius = 16
};
enum {
    CreaturePickingRange = 256
}; // in full light; the camera points at creatures within it
enum {
    CreatureLabelRange = 200
}; // in full light; the life bars show within it
enum {
    ObjectPickingRange = 200
};
enum {
    ItemPickingRange = 200
};
enum {
    ItemPickupRangeSquared = 100
}; // ten blocks The skill points: one per four mana cubes and two per level after the first.
enum {
    ManaCubesPerSkillPoint = 4
};
// The ability bar's class abilities (from AbilityBarKey1) are the class skills.
enum {
    BarSkillOffset = SkillClassAbilityFirst - AbilityBarKey1
};
}

// Reads a list the server wrote with its writeList: the count, then each element's bytes.
template<class T> void readList(BytesIO &data, std::list<T> &list)
{
    int count; // unset when the data ends early
    data.read(&count, sizeof(count));
    for (int i = 0; i < count; i++) {
        T element;
        data.read(&element, sizeof(T));
        list.push_back(element);
    }
}

// A nearby chunk records the chunk pointer, desired coordinates and squared distance from the grid center in chunk units.
struct NearbyChunk {
    Chunk *chunk;
    int distance;
    plasma::Vector<2, int> zone;
};

Chunk::Chunk()
    : position(-1, -1),
      remeshTime(0),
      needsRemesh(false),
      lightCount(0),
      vertexCount(0)
{
    for(auto &position:lightPositions)position={0.f,0.f,0.f,0.f};
    for(auto &color:lightColors)color={0.f,0.f,0.f};
    InitializeCriticalSectionAndSpinCount(&lock, 0x80000400);
}

// The reticle line for something lying within reach: "Pick up (E)", or for a stand's produce
// "Purchase (E)  3 copper" at the price the traveler would pay (MarketProduceDisplay.h).
// Patch 725 (the player: "show the name on the pop-up when you cursor over it to purchase, so you know what
// you're buying"): the line names the ware, "Purchase Camp Roll (E)  12 copper".
// Patch 736: the key opens the ware's card (WareCard.h) and the card's button pays, so the line reads
// "Inspect Camp Roll (E)  12 copper".
static std::wstring standPickupPrompt(World &world,const Creature &buyer,const Zone::ZoneItem &drop,bool living)
{
    const int cost=living?wollay::farm::standPrice(drop):0;
    if(!cost)return controls::interactionPrompt("pickup",L"Pick up");
    const std::wstring name=world.createItemName(drop.item);
    const std::wstring verb=name.empty()?std::wstring(L"Inspect"):L"Inspect "+name;
    return controls::interactionPrompt("pickup",verb.c_str())+L"  "+death_toll::coinText(skill_tree::buyPrice(buyer,cost));
}
static plasma::SmoothMeshShape *smoothMeshShape(plasma::Shape *shape);
static plasma::TextShape *textShape(plasma::Shape *shape);

// Keep each owned help shape's original wording so a second rebind or a
// return to Defaults always regenerates the legend from the same template.
static void collectHelpLabels(plasma::Node *node, std::map<plasma::TextShape *, std::wstring> &labels)
{
    if (auto *shape = textShape(node->getShape())) {
        const std::wstring &words = shape->m_string.value();
        if (!words.empty())
            labels.emplace(shape, words);
    }
    for (auto *child : node->m_children)
        collectHelpLabels(child, labels);
}

static bool livingDeveloperHud()
{
    static const bool enabled = [] {
        const char *setting = std::getenv("NOVA_DEVELOPER_HUD");
        return setting && std::strcmp(setting, "1") == 0;
    }();
    return enabled;
}

GameController::GameController(IDirect3DDevice9 *device, CubeShader *shader, plasma::Engine *engine, Audio *audio,
                               Options *options, std::vector<plasma::Vector<2, int>> *resolutions, bool server,
                               const std::string &serverAddress)
    : Controller(device),
      m_cameraPosition(10000, 10000, 60),
      m_cameraFocus(0, 0, 0),
      m_options(*options),
      m_quit(false),
      m_cameraRotation(0.0f, 0.0f, 0.0f),
      m_targetCameraRotation(0.0f, 0.0f, 0.0f),
      m_targetCameraDistance(InitialCameraDistance),
      m_cameraDistance(InitialCameraDistance),
      m_mapZoom(1.0f),
      m_targetMapZoom(1.0f),
      m_loadedMeshRadius(0),
      m_screenShake(0),
      m_viewDistance(ChunkGridSide),
      m_chunks(0),
      m_world(device, false),
      m_shader(shader),
      m_connected(false),
      m_receiveThread(0),
      m_sendThread(0),
      m_serverAddress(serverAddress),
      m_localServer(0),
      m_socket(0),
      m_target(0),
      m_shadowTexture(0),
      m_sunTexture(0),
      m_mapOpen(false),
      m_slowMotion(false),
      m_drawPlayerOnly(false),
      m_frameMilliseconds(0),
      m_buildingMode(false),
      m_engine(engine),
      m_audio(audio),
      m_showAllLifeBars(false),
      unused800870(0),
      m_tradeCreature(0),
      m_equipmentOpen(false),
      m_skillsOpen(false),
      m_gameMenuOpen(false),
      m_conversationWidget(0),
      m_showMultiplayerWorlds(false),
      m_characterListScrollSpeed(0),
      m_worldListScrollSpeed(0),
      m_selectedCharacter(0),
      m_selectedWorld(0),
      m_chatWidget(0),
      m_previewRotation(0.0f, 0.0f, 0.0f),
      m_ringMenuOpen(false),
      m_ringMenuSelection(0),
      m_ringRadius(0),
      m_ringRotation(0),
      m_seed(InitialSeed),
      m_interactionCreatureId(0),
      m_hoveredGroundItem(-1, -1, 0),
      m_hoveredObject(-1, -1, 0),
      m_worldMap(device, &m_world, m_shader),
      m_mapOffset(0.0f, 0.0f, 0.0f),
      m_spiritTimer(0),
      m_craftingProgress(-1.0f),
      m_showPathSearch(false)
{
    m_world.m_spriteManager.loadSprites("");
    // The menu world is one fixed backdrop (MenuBackdrop.h), not a random wilderness.
    m_seed = menu_backdrop::seed();
    m_world.setup(m_seed, m_worldName);
    menu_backdrop::live().store(menu_backdrop::active(m_world));

    // The screens, children of the engine's root; only the game's is shown.
    m_gameScreen = m_engine->createNode(0, 0, 0, m_engine->root());
    m_characterCreationScreen = m_engine->createNode(0, 0, 0, m_engine->root());
    m_characterCreationScreen->setVisible(false);
    m_worldCreationScreen = m_engine->createNode(0, 0, 0, m_engine->root());
    m_worldCreationScreen->setVisible(false);
    m_characterListScreen = m_engine->createNode(0, 0, 0, m_engine->root());
    m_characterListScreen->setVisible(false);
    m_connectScreen = m_engine->createNode(0, 0, 0, m_engine->root());
    m_connectScreen->setVisible(false);
    m_worldListScreen = m_engine->createNode(0, 0, 0, m_engine->root());
    m_worldListScreen->setVisible(false);
    m_startScreen = m_engine->createNode(0, 0, 0, m_engine->root());

    m_targetCameraDistance = 0.0f;
    m_cameraDistance = 0.0f;
    m_cameraRotation[0] = TitleCameraPitch;
    m_cameraRotation[2] = 0.0f;
    m_targetCameraRotation = m_cameraRotation;
    m_viewRadius = m_viewDistance * 0.5f * BlocksPerChunk;

    m_textFxNode = m_engine->createNode(0, 0, 0, m_engine->root(), L"textFX");
    m_minimapNode = m_engine->createNode(0, 0, 0, m_gameScreen, L"minimap");

    // The interface is laid out in pixels: below, the text shapes' sizes, stroke radii and line
    // spacings, the widgets' sizes (resizeTo: width, height) and places (moveTo, translations: x, y),
    // and the colours (RGBA, 0..1), are  hand-set values. The name of the landscape the
    // player is in, with its shadow.
    plasma::TextShape *shadow = m_engine->createTextShape(L"Hyara Planes");
    shadow->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    shadow->m_pixelSize = 20.0f;
    shadow->m_strokeColor = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
    shadow->m_strokeRadius = 3.0f;
    shadow->m_lineSpacing = 3.0f;
    shadow->m_fontName = L"resource1.dat";
    shadow->setFlags(1 << plasma::TEXT_CENTER);
    shadow->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_landscapeNode = m_engine->createNode(0, shadow, 0, m_gameScreen, L"landscape");
    m_landscapeNode->transformation()->m_translation =
        plasma::Vector<2, float>(20.0f, shadow->m_pixelSize + 5.0f + shadow->m_pixelSize);
    m_landscapeNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_landscapeText = m_engine->createTextShape(L"Hyara Planes");
    m_landscapeText->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    m_landscapeText->m_pixelSize = shadow->m_pixelSize;
    m_landscapeText->m_lineSpacing = shadow->m_lineSpacing;
    m_landscapeText->m_fontName = L"resource1.dat";
    m_landscapeText->setFlags(1 << plasma::TEXT_CENTER);
    m_landscapeText->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->createNode(0, m_landscapeText, 0, m_landscapeNode, L"landscape");

    plasma::TextShape *detailShadow = m_engine->createTextShape(L"Hyara Planes");
    detailShadow->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    detailShadow->m_pixelSize = 12.0f;
    detailShadow->m_strokeColor = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
    detailShadow->m_strokeRadius = 3.0f;
    detailShadow->m_lineSpacing = 3.0f;
    detailShadow->m_fontName = L"resource1.dat";
    detailShadow->setFlags(1 << plasma::TEXT_CENTER);
    detailShadow->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    plasma::Node *detail = m_engine->createNode(0, detailShadow, 0, m_landscapeNode, L"landscapedetail");
    detail->transformation()->m_translation = plasma::Vector<2, float>(0.0f, 20.0f);
    detail->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    plasma::TextShape *detailText = m_engine->createTextShape(L"Hyara Planes");
    detailText->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    detailText->m_pixelSize = detailShadow->m_pixelSize;
    detailText->m_lineSpacing = detailShadow->m_lineSpacing;
    detailText->m_fontName = L"resource1.dat";
    detailText->setFlags(1 << plasma::TEXT_CENTER);
    detailText->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->createNode(0, detailText, 0, detail, L"landscapedetail");

    // "Please wait...", on the root.
    plasma::TextShape *waitShadow = m_engine->createTextShape(L"");
    waitShadow->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    waitShadow->m_pixelSize = 12.0f;
    waitShadow->m_strokeColor = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
    waitShadow->m_strokeRadius = 3.0f;
    waitShadow->m_lineSpacing = 3.0f;
    waitShadow->m_string = L"Please wait...";
    waitShadow->m_fontName = L"resource1.dat";
    waitShadow->setFlags(1 << plasma::TEXT_CENTER);
    waitShadow->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_waitNode = m_engine->createNode(0, waitShadow, 0, m_engine->root(), L"wait");
    plasma::TextShape *waitText = m_engine->createTextShape(L"");
    waitText->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    waitText->m_pixelSize = waitShadow->m_pixelSize;
    waitText->m_lineSpacing = waitShadow->m_lineSpacing;
    waitText->m_string = waitShadow->m_string;
    waitText->m_fontName = L"resource1.dat";
    waitText->setFlags(1 << plasma::TEXT_CENTER);
    waitText->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->createNode(0, waitText, 0, m_waitNode, L"wait");

    // The name error of the character creation, in red.
    plasma::TextShape *nameErrorShadow = m_engine->createTextShape(L"");
    nameErrorShadow->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    nameErrorShadow->m_pixelSize = 12.0f;
    nameErrorShadow->m_strokeColor = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
    nameErrorShadow->m_strokeRadius = 3.0f;
    nameErrorShadow->m_lineSpacing = 3.0f;
    nameErrorShadow->m_string = L"Error";
    nameErrorShadow->m_fontName = L"resource1.dat";
    nameErrorShadow->setFlags(1 << plasma::TEXT_CENTER);
    nameErrorShadow->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_nameError = m_engine->createNode(0, nameErrorShadow, 0, m_engine->root(), L"nameError");
    plasma::TextShape *nameErrorText = m_engine->createTextShape(L"");
    nameErrorText->m_color = plasma::Vector<4, float>(1.0f, 0.25f, 0.25f, 1.0f);
    nameErrorText->m_pixelSize = nameErrorShadow->m_pixelSize;
    nameErrorText->m_lineSpacing = nameErrorShadow->m_lineSpacing;
    nameErrorText->m_string = nameErrorShadow->m_string;
    nameErrorText->m_fontName = L"resource1.dat";
    nameErrorText->setFlags(1 << plasma::TEXT_CENTER);
    nameErrorText->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->createNode(0, nameErrorText, 0, m_nameError, L"nameError");

    // The connection error, on the connect screen.
    plasma::TextShape *connectionErrorShadow = m_engine->createTextShape(L"");
    connectionErrorShadow->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    connectionErrorShadow->m_pixelSize = 12.0f;
    connectionErrorShadow->m_strokeColor = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
    connectionErrorShadow->m_strokeRadius = 3.0f;
    connectionErrorShadow->m_lineSpacing = 3.0f;
    connectionErrorShadow->m_string = L"";
    connectionErrorShadow->m_fontName = L"resource1.dat";
    connectionErrorShadow->setFlags(1 << plasma::TEXT_CENTER);
    connectionErrorShadow->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_connectionErrorNode = m_engine->createNode(0, connectionErrorShadow, 0, m_connectScreen, L"connectionError");
    plasma::TextShape *connectionErrorText = m_engine->createTextShape(L"");
    connectionErrorText->m_color = plasma::Vector<4, float>(1.0f, 0.25f, 0.25f, 1.0f);
    connectionErrorText->m_pixelSize = connectionErrorShadow->m_pixelSize;
    connectionErrorText->m_lineSpacing = connectionErrorShadow->m_lineSpacing;
    connectionErrorText->m_string = connectionErrorShadow->m_string;
    connectionErrorText->m_fontName = L"resource1.dat";
    connectionErrorText->setFlags(1 << plasma::TEXT_CENTER);
    connectionErrorText->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->createNode(0, connectionErrorText, 0, m_connectionErrorNode, L"connectionError");

    // The information text of the game screen.
    plasma::TextShape *infoShadow = m_engine->createTextShape(L"");
    infoShadow->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    infoShadow->m_pixelSize = 12.0f;
    infoShadow->m_strokeColor = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
    infoShadow->m_strokeRadius = 2.0f;
    infoShadow->m_fontName = L"resource1.dat";
    infoShadow->setFlags(1 << plasma::TEXT_RIGHT);
    infoShadow->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_infoNode = m_engine->createNode(0, infoShadow, 0, m_gameScreen, L"info");
    m_infoNode->transformation()->m_translation =
        plasma::Vector<2, float>(20.0f, infoShadow->m_pixelSize + 5.0f + infoShadow->m_pixelSize);
    m_infoNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_infoText = m_engine->createTextShape(L"");
    m_infoText->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    m_infoText->m_pixelSize = infoShadow->m_pixelSize;
    m_infoText->m_fontName = L"resource1.dat";
    m_infoText->setFlags(1 << plasma::TEXT_RIGHT);
    m_infoText->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->createNode(0, m_infoText, 0, m_infoNode, L"info");

    unsigned __int64 key = plasma::keyFromPhrase("PlasmaXGraphics");
    std::vector<unsigned __int64> keys(1, key);

    m_mapScreen = m_engine->createNode(0, 0, 0, m_engine->root());
    m_mapOverlayNode = m_engine->createNode(0, 0, 0, m_mapScreen);
    new MapOverlayWidget(m_engine, m_mapOverlayNode, this);

    // The interface's graphics; the templates are taken out of them.
    m_engine->readPlasmaFileIntoNode(L"gui.plx", m_gameScreen, (1 << plasma::LOAD_HINTED_TEXT), 0, keys);
    m_engine->readPlasmaFileIntoNode(L"quest-tag.plx", m_gameScreen, (1 << plasma::LOAD_HINTED_TEXT), 0, keys);
    m_helpNode = m_engine->createNode(0, 0, 0, m_gameScreen);
    m_engine->readPlasmaFileIntoNode(L"help.plx", m_helpNode, (1 << plasma::LOAD_HINTED_TEXT), 0, keys);
    collectHelpLabels(m_helpNode, m_helpLabelTemplates);
    m_helpNode->setHitTestable(false);
    m_helpNode->setVisible(false);
    m_questTag = m_gameScreen->findNode(L"questtag");
    m_smallQuestTag = m_gameScreen->findNode(L"smallquesttag");
    m_engine->readPlasmaFileIntoNode(L"start.plx", m_startScreen, (1 << plasma::LOAD_HINTED_TEXT), 0, keys);
    m_cubeWorldLogo = m_startScreen->findNode(L"cubeworld");
    m_picromaLogo = m_startScreen->findNode(L"picroma");

    m_landNameNode = m_gameScreen->findNode(L"landname");
    m_blackWidget = m_gameScreen->findNode(L"blackwidget");
    m_blackWidget->setParent(0);
    m_itemBox = m_gameScreen->findNode(L"itembox");
    m_itemBox->setParent(0);
    m_wideItemBox = m_gameScreen->findNode(L"wideitembox");
    m_wideItemBox->setParent(0);
    m_itemSelector = m_gameScreen->findNode(L"itemselector");
    m_itemSelector->setParent(0);
    m_comboPoints = m_gameScreen->findNode(L"combopoints");
    plasma::Node *leftButton = m_gameScreen->findNode(L"leftbutton");
    leftButton->setParent(0);
    plasma::Node *rightButton = m_gameScreen->findNode(L"rightbutton");
    rightButton->setParent(0);
    plasma::Node *upButton = m_gameScreen->findNode(L"upbutton");
    upButton->setParent(0);
    plasma::Node *downButton = m_gameScreen->findNode(L"downbutton");
    downButton->setParent(0);
    plasma::Node *scrollButton = m_gameScreen->findNode(L"scrollbutton");
    scrollButton->setParent(0);
    plasma::Node *edit = m_gameScreen->findNode(L"edit");
    edit->setParent(0);
    // The button templates' children must not take the pointer.
    plasma::Node *button = m_gameScreen->findNode(L"button");
    for (std::list<plasma::Node *>::iterator it = button->m_children.begin(); it != button->m_children.end(); it++)
        (*it)->setHitTestable(false);
    button->setParent(0);
    plasma::Node *secondaryButtonTemplate = m_gameScreen->findNode(L"button2");
    for (std::list<plasma::Node *>::iterator it = secondaryButtonTemplate->m_children.begin();
         it != secondaryButtonTemplate->m_children.end(); it++)
        (*it)->setHitTestable(false);
    secondaryButtonTemplate->setParent(0);
    plasma::Node *smallButton = m_gameScreen->findNode(L"smallbutton");
    for (std::list<plasma::Node *>::iterator it = smallButton->m_children.begin(); it != smallButton->m_children.end();
         it++)
        (*it)->setHitTestable(false);
    smallButton->setParent(0);
    m_previewNode = m_gameScreen->findNode(L"preview");
    m_equippedPreviewNode = m_gameScreen->findNode(L"equippedpreview");

    // The start menu's buttons.
    m_createCharacterButton = button->clone(m_characterCreationScreen);
    m_createCharacterButton->widget()->resizeTo(300.0f, 40.0f, true);
    m_createCharacterButton->setText(L"Create Character");
    m_createCharacterButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this,
                                               &GameController::onDoneCharacter, true, true);
    m_createWorldButton = button->clone(m_worldCreationScreen);
    m_createWorldButton->widget()->resizeTo(300.0f, 40.0f, true);
    m_createWorldButton->setText(L"Create World");
    m_createWorldButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this, &GameController::onDoneWorld,
                                           true, true);
    // 2.2.20 (the player: "when youre creating a world, you should be able to select a world difficulty"): one
    // button cycling Story, Normal, Hard and Brutal, and a line under it saying what the choice does.
    m_worldDifficultyButton = button->clone(m_worldCreationScreen);
    m_worldDifficultyButton->setText(L"");
    m_worldDifficultyButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this,
                                               &GameController::onWorldDifficulty, true, true);
    // Separate text nodes keep the panel's resize animation from stretching the type.
    auto label=[&](const wchar_t *key,float size) {
        plasma::Node *base=nullptr;
        for(int layer=0;layer<2;++layer) {
            auto *text=m_engine->createTextShape(L"");
            text->m_fontName=L"resource1.dat"; text->m_pixelSize=size;
            text->m_strokeRadius=layer?0.f:2.f;
            text->m_strokeColor={0.f,0.f,0.f,1.f}; text->m_color={1.f,1.f,1.f,1.f};
            text->m_lineSpacing=3.f; text->setFlags(1<<plasma::TEXT_CENTER);
            text->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
            auto *line=m_engine->createNode(0,text,0,base?base:m_worldCreationScreen,key);
            line->setHitTestable(false);
            if(!base)base=line;
        }
        return base;
    };
    m_worldDifficultyTitle=label(L"difficultyTitle",15.f);
    m_worldDifficultyNode=label(L"difficultyDetail",10.f);
    showWorldDifficulty();
    // 2.2.39: the mortal journey, chosen at creation (Lifeways.h): a button that toggles it and, while
    // it is sworn, a line saying what it means. Off by default; nothing else about creation changes.
    m_mortalJourneyButton = button->clone(m_characterCreationScreen);
    m_mortalJourneyButton->widget()->resizeTo(300.0f, 40.0f, true);
    m_mortalJourneyButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this,
                                             &GameController::onMortalJourney, true, true);
    for (int layer = 0; layer < 2; ++layer) {
        auto *text = m_engine->createTextShape(L"");
        text->m_fontName = L"resource1.dat"; text->m_pixelSize = 10.f;
        text->m_strokeRadius = layer ? 0.f : 2.f;
        text->m_strokeColor = {0.f, 0.f, 0.f, 1.f};
        text->m_color = layer ? plasma::Vector<4, float>(1.f, .62f, .5f, 1.f) : plasma::Vector<4, float>(1.f, 1.f, 1.f, 1.f);
        text->m_lineSpacing = 3.f; text->setFlags(1 << plasma::TEXT_CENTER);
        text->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        auto *node = m_engine->createNode(0, text, 0, m_mortalJourneyNote ? m_mortalJourneyNote : m_characterCreationScreen,
                                          L"mortalJourneyNote");
        node->setHitTestable(false);
        if (!m_mortalJourneyNote) m_mortalJourneyNote = node;
    }
    showMortalJourney();
    m_backButton = button->clone(engine->root());
    m_backButton->widget()->resizeTo(200.0f, 40.0f, true);
    m_backButton->setText(L"Back");
    m_backButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this, &GameController::onBack, true, true);
    m_worldListButton = button->clone(engine->root());
    m_worldListButton->widget()->resizeTo(300.0f, 40.0f, true);
    m_worldListButton->widget()->moveTo(40.0f, 40.0f, true);
    m_worldListButton->setText(L"Multiplayer Worlds...");
    m_worldListButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this, &GameController::onToggleWorlds,
                                         true, true);
    m_connectScreenButton = button->clone(engine->root());
    m_connectScreenButton->widget()->resizeTo(300.0f, 40.0f, true);
    m_connectScreenButton->widget()->moveTo(40.0f, 40.0f, true);
    m_connectScreenButton->setText(L"Connect to server");
    m_connectScreenButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this,
                                             &GameController::showConnectScreen, true, true);
    m_hostButton = button->clone(engine->root());
    m_hostButton->widget()->resizeTo(300.0f, 40.0f, true);
    m_hostButton->widget()->moveTo(40.0f, 40.0f, true);
    m_hostButton->setText(L"Host game: Off");
    m_hostButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this, &GameController::hostGame, true, true);
    m_connectButton = button->clone(engine->root());
    m_connectButton->widget()->resizeTo(200.0f, 40.0f, true);
    m_connectButton->widget()->moveTo(40.0f, 40.0f, true);
    m_connectButton->setText(L"Connect");
    m_connectButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this, &GameController::connectToServer,
                                       true, true);

    // The character creation's name, the world creation's name and seed and the connect screen's
    // address: each a label with an edit field.
    plasma::TextShape *characterNameShadow = m_engine->createTextShape(std::wstring());
    characterNameShadow->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    characterNameShadow->m_pixelSize = 12.0f;
    characterNameShadow->m_strokeColor = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
    characterNameShadow->m_strokeRadius = 3.0f;
    characterNameShadow->m_lineSpacing = 3.0f;
    characterNameShadow->m_string = L"Name";
    characterNameShadow->setFlags(1 << plasma::TEXT_CENTER);
    characterNameShadow->m_fontName = L"resource1.dat";
    characterNameShadow->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_characterNameNode = m_engine->createNode(0, characterNameShadow, 0, m_characterCreationScreen, L"charactername");
    plasma::TextShape *characterNameText = m_engine->createTextShape(std::wstring());
    characterNameText->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    characterNameText->m_pixelSize = characterNameShadow->m_pixelSize;
    characterNameText->m_lineSpacing = characterNameShadow->m_lineSpacing;
    characterNameText->m_string = characterNameShadow->m_string;
    characterNameText->setFlags(1 << plasma::TEXT_CENTER);
    characterNameText->m_fontName = L"resource1.dat";
    characterNameText->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->createNode(0, characterNameText, 0, m_characterNameNode, L"charactername");
    plasma::Node *nameEdit = edit->clone(m_characterNameNode);
    float x = m_characterNameNode->transformation()->m_translation.value()[0];
    nameEdit->widget()->moveTo(x - nameEdit->widget()->viewWidth() * 0.5f,
                               m_characterNameNode->transformation()->m_translation.value()[1] + 10.0f, true);
    m_characterNameNode->setText(L"edit", L"", true);

    plasma::TextShape *worldNameShadow = m_engine->createTextShape(std::wstring());
    worldNameShadow->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    worldNameShadow->m_pixelSize = 12.0f;
    worldNameShadow->m_strokeColor = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
    worldNameShadow->m_strokeRadius = 3.0f;
    worldNameShadow->m_lineSpacing = 3.0f;
    worldNameShadow->m_string = L"Name";
    worldNameShadow->setFlags(1 << plasma::TEXT_CENTER);
    worldNameShadow->m_fontName = L"resource1.dat";
    worldNameShadow->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_worldNameNode = m_engine->createNode(0, worldNameShadow, 0, m_worldCreationScreen, L"worldName");
    plasma::TextShape *worldNameText = m_engine->createTextShape(std::wstring());
    worldNameText->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    worldNameText->m_pixelSize = worldNameShadow->m_pixelSize;
    worldNameText->m_lineSpacing = worldNameShadow->m_lineSpacing;
    worldNameText->m_string = worldNameShadow->m_string;
    worldNameText->setFlags(1 << plasma::TEXT_CENTER);
    worldNameText->m_fontName = L"resource1.dat";
    worldNameText->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->createNode(0, worldNameText, 0, m_worldNameNode, L"worldName");
    nameEdit = edit->clone(m_worldNameNode);
    x = m_worldNameNode->transformation()->m_translation.value()[0];
    nameEdit->widget()->moveTo(x - nameEdit->widget()->viewWidth() * 0.5f,
                               m_worldNameNode->transformation()->m_translation.value()[1] + 10.0f, true);
    m_worldNameNode->setText(L"edit", L"", true);

    plasma::TextShape *worldSeedShadow = m_engine->createTextShape(std::wstring());
    worldSeedShadow->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    worldSeedShadow->m_pixelSize = 12.0f;
    worldSeedShadow->m_strokeColor = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
    worldSeedShadow->m_strokeRadius = 3.0f;
    worldSeedShadow->m_lineSpacing = 3.0f;
    worldSeedShadow->m_string = L"Seed (must be a number)";
    worldSeedShadow->setFlags(1 << plasma::TEXT_CENTER);
    worldSeedShadow->m_fontName = L"resource1.dat";
    worldSeedShadow->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_worldSeedNode = m_engine->createNode(0, worldSeedShadow, 0, m_worldCreationScreen, L"worldSeed");
    plasma::TextShape *worldSeedText = m_engine->createTextShape(std::wstring());
    worldSeedText->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    worldSeedText->m_pixelSize = worldSeedShadow->m_pixelSize;
    worldSeedText->m_lineSpacing = worldSeedShadow->m_lineSpacing;
    worldSeedText->m_string = worldSeedShadow->m_string;
    worldSeedText->setFlags(1 << plasma::TEXT_CENTER);
    worldSeedText->m_fontName = L"resource1.dat";
    worldSeedText->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->createNode(0, worldSeedText, 0, m_worldSeedNode, L"worldSeed");
    nameEdit = edit->clone(m_worldSeedNode);
    x = m_worldSeedNode->transformation()->m_translation.value()[0];
    nameEdit->widget()->moveTo(x - nameEdit->widget()->viewWidth() * 0.5f,
                               m_worldSeedNode->transformation()->m_translation.value()[1] + 10.0f, true);
    m_worldSeedNode->setText(L"edit", L"", true);

    plasma::TextShape *serverNameShadow = m_engine->createTextShape(std::wstring());
    serverNameShadow->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    serverNameShadow->m_pixelSize = 12.0f;
    serverNameShadow->m_strokeColor = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f);
    serverNameShadow->m_strokeRadius = 3.0f;
    serverNameShadow->m_lineSpacing = 3.0f;
    serverNameShadow->m_string = L"Join code or server address";
    serverNameShadow->setFlags(1 << plasma::TEXT_CENTER);
    serverNameShadow->m_fontName = L"resource1.dat";
    serverNameShadow->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_serverAddressNode = m_engine->createNode(0, serverNameShadow, 0, m_connectScreen, L"serverName");
    plasma::TextShape *serverNameText = m_engine->createTextShape(std::wstring());
    serverNameText->m_color = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
    serverNameText->m_pixelSize = serverNameShadow->m_pixelSize;
    serverNameText->m_lineSpacing = serverNameShadow->m_lineSpacing;
    serverNameText->m_string = serverNameShadow->m_string;
    serverNameText->setFlags(1 << plasma::TEXT_CENTER);
    serverNameText->m_fontName = L"resource1.dat";
    serverNameText->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->createNode(0, serverNameText, 0, m_serverAddressNode, L"serverName");
    nameEdit = edit->clone(m_serverAddressNode);
    x = m_serverAddressNode->transformation()->m_translation.value()[0];
    nameEdit->widget()->moveTo(x - nameEdit->widget()->viewWidth() * 0.5f,
                               m_serverAddressNode->transformation()->m_translation.value()[1] + 10.0f, true);
    m_serverAddressNode->setText(L"edit", L"", true);

    // The game quits when the fonts are missing.
    if (m_engine->getFontEngine()->getFont(L"resource1.dat") == 0)
        m_quit = true;
    if (m_engine->getFontEngine()->getFont(L"resource2.dat") == 0)
        m_quit = true;

    m_crosshair = m_gameScreen->findNode(L"crosshair");
    m_zoomCrosshair = m_gameScreen->findNode(L"zoomcrosshair");
    m_lockedEnemy = m_gameScreen->findNode(L"lockedenemy");
    m_lockedFriend = m_gameScreen->findNode(L"lockedfriend");
    m_lockedEnemy->setVisible(false);
    m_lockedFriend->setVisible(false);
    plasma::Node *abilityButton = m_gameScreen->findNode(L"abilitybutton");
    plasma::Node *skillButton = m_gameScreen->findNode(L"skillbutton");
    plasma::Node *specializationButton = m_gameScreen->findNode(L"specializationbutton");
    plasma::Node *childSkillButton = m_gameScreen->findNode(L"childskillbutton");
    plasma::Node *quickItemButton = m_gameScreen->findNode(L"quickitembutton");
    plasma::Node *menuButton = m_gameScreen->findNode(L"menubutton");

    // The icons, from data3.db (or from the files when the database does not have them).
    std::string directory;
    Database *database = new Database();
    database->openArchive("data3.db");
    m_abilityIcons[AbilityNone] = loadTexture(directory + "none.png", database);
    m_abilityIcons[AbilityTwoHandedSweep] = loadTexture(directory + "slam.png", database);
    m_abilityIcons[AbilityTwoHandedThrust] = loadTexture(directory + "slam-back.png", database);
    m_abilityIcons[AbilityTwoHandedSpin] = loadTexture(directory + "slam-left.png", database);
    m_abilityIcons[AbilityTwoHandedSlam] = loadTexture(directory + "slam-right.png", database);
    m_abilityIcons[AbilityLeftSlash] = loadTexture(directory + "attack-left.png", database);
    m_abilityIcons[AbilityRightSlash] = loadTexture(directory + "attack-right.png", database);
    m_abilityIcons[Ability4] = loadTexture(directory + "stab-left.png", database);
    m_abilityIcons[Ability3] = loadTexture(directory + "stab-right.png", database);
    m_abilityIcons[AbilityTwoHandedSwing] = loadTexture(directory + "jab.png", database);
    m_abilityIcons[AbilityCrush] = loadTexture(directory + "charge-slam.png", database);
    m_abilityIcons[AbilitySwirl] = loadTexture(directory + "swirl.png", database);
    m_abilityIcons[AbilityMonsterCharge] = loadTexture(directory + "charge-mutilate.png", database);
    m_abilityIcons[AbilityBlock] = loadTexture(directory + "block.png", database);
    m_abilityIcons[AbilityShieldAttack] = loadTexture(directory + "shield-attack.png", database);
    m_abilityIcons[AbilityBlockJab] = loadTexture(directory + "shield-slam.png", database);
    m_abilityIcons[AbilityLeftDaggerPierce] = loadTexture(directory + "pierce-left.png", database);
    m_abilityIcons[AbilityRightDaggerPierce] = loadTexture(directory + "pierce-right.png", database);
    m_abilityIcons[AbilityAmbush] = loadTexture(directory + "ambush.png", database);
    m_abilityIcons[AbilityLeftStab] = loadTexture(directory + "punch-left.png", database);
    m_abilityIcons[AbilityRightStab] = loadTexture(directory + "punch-right.png", database);
    m_abilityIcons[AbilityKick] = loadTexture(directory + "kick.png", database);
    m_abilityIcons[AbilityRangerKick] = loadTexture(directory + "ranger-kick.png", database);
    m_abilityIcons[AbilityLeftSweep] = loadTexture(directory + "slash-left.png", database);
    m_abilityIcons[AbilityRightSweep] = loadTexture(directory + "slash-right.png", database);
    m_abilityIcons[AbilityPerforate] = loadTexture(directory + "perforate.png", database);
    m_abilityIcons[AbilitySneak] = loadTexture(directory + "sneak.png", database);
    m_abilityIcons[AbilityAim] = loadTexture(directory + "aim.png", database);
    m_abilityIcons[AbilitySwiftness] = loadTexture(directory + "swiftness.png", database);
    m_abilityIcons[AbilityWandFirebolt] = loadTexture(directory + "firebolt.png", database);
    m_abilityIcons[AbilityFirebolt] = loadTexture(directory + "firebolt.png", database);
    m_abilityIcons[AbilityBraceletFirebolt] = loadTexture(directory + "firebolt.png", database);
    m_abilityIcons[AbilityFireball] = loadTexture(directory + "fireball.png", database);
    m_abilityIcons[AbilityFireSalvo] = loadTexture(directory + "fire-salvo.png", database);
    m_abilityIcons[AbilityFireExplosion] = loadTexture(directory + "fire-explosion.png", database);
    m_abilityIcons[AbilityWandWaterDrop] = loadTexture(directory + "waterbolt.png", database);
    m_abilityIcons[AbilityWaterDrop] = loadTexture(directory + "waterbolt.png", database);
    m_abilityIcons[AbilityBraceletWaterDrop] = loadTexture(directory + "waterbolt.png", database);
    m_abilityIcons[AbilityWaterSplash] = loadTexture(directory + "waterball.png", database);
    m_abilityIcons[AbilityWaterSalvo] = loadTexture(directory + "water-salvo.png", database);
    m_abilityIcons[AbilityHealingStream] = loadTexture(directory + "healing-stream.png", database);
    m_abilityIcons[AbilityFireSwirl] = loadTexture(directory + "fire-shock.png", database);
    m_abilityIcons[AbilityFireVortex] = loadTexture(directory + "fire-burst.png", database);
    m_abilityIcons[AbilityWaterSwirl] = loadTexture(directory + "water-shock.png", database);
    m_abilityIcons[AbilityWaterVortex] = loadTexture(directory + "water-burst.png", database);
    m_abilityIcons[AbilitySmash] = loadTexture(directory + "smash.png", database);
    m_abilityIcons[AbilitySwirlStrike] = loadTexture(directory + "swirl.png", database);
    m_abilityIcons[AbilityCyclone] = loadTexture(directory + "cyclone.png", database);
    m_abilityIcons[AbilityIntercept] = loadTexture(directory + "intercept.png", database);
    m_abilityIcons[AbilityTeleport] = loadTexture(directory + "teleport.png", database);
    m_abilityIcons[AbilityRetreat] = loadTexture(directory + "retreat2.png", database);
    m_abilityIcons[AbilityCrossedWeaponSweep] = loadTexture(directory + "slash.png", database);
    m_abilityIcons[AbilityMonsterChargeStrike] = loadTexture(directory + "mutilate.png", database);
    m_abilityIcons[AbilityShoot] = loadTexture(directory + "shoot.png", database);
    m_abilityIcons[AbilityChargedShotRelease] = loadTexture(directory + "shoot-fast.png", database);
    m_abilityIcons[AbilitySalvoRelease] = loadTexture(directory + "salvo.png", database);
    m_abilityIcons[AbilityThrowBoomerang] = loadTexture(directory + "boomerang.png", database);
    m_abilityIcons[AbilityChargeBoomerang] = loadTexture(directory + "charge-boomerang.png", database);
    m_abilityIcons[AbilityChargedShot] = loadTexture(directory + "charge-shoot.png", database);
    m_abilityIcons[AbilitySalvo] = loadTexture(directory + "salvo.png", database);
    m_abilityIcons[AbilitySupportRay] = loadTexture(directory + "beam.png", database);
    m_abilityIcons[AbilityFireRay] = loadTexture(directory + "beam.png", database);
    m_abilityIcons[AbilityChargeFireball] = loadTexture(directory + "charge-bullet.png", database);
    m_abilityIcons[AbilityShuriken] = loadTexture(directory + "shuriken.png", database);
    m_abilityIcons[AbilityBulwark] = loadTexture(directory + "bulwark.png", database);
    m_abilityIcons[AbilityManaShield] = loadTexture(directory + "mana-shield.png", database);
    m_abilityIcons[AbilityCamouflage] = loadTexture(directory + "camouflage.png", database);
    m_abilityIcons[AbilityWarFrenzy] = loadTexture(directory + "warfrenzy.png", database);
    // Schools share legacy ability numbers, but retain distinct hotbar and preview art.
    for(int i=0;i<schools::Count;++i)
        m_abilityIcons[schools::firstIcon+i]=loadTexture(directory+schools::lessons[i].icon,database);
    for(int element=0;element<4;++element)for(int cast=0;cast<6;++cast) {
        const auto file=directory+"mage-"+schools::elements[element]+"-"+schools::casts[cast]+".png";
        m_abilityIcons[schools::firstMageIcon+6*element+cast]=loadTexture(file,database);
    }
    m_skillIcons[SkillPetRiding] = loadTexture(directory + "pet-riding.png", database);
    m_skillIcons[SkillPetTaming] = loadTexture(directory + "pet-taming.png", database);
    m_skillIcons[SkillHangGliding] = loadTexture(directory + "hang-gliding.png", database);
    m_skillIcons[SkillClimbing] = loadTexture(directory + "climbing.png", database);
    m_skillIcons[SkillSwimming] = loadTexture(directory + "swimming.png", database);
    m_skillIcons[SkillBoatDriving] = loadTexture(directory + "ship-driving.png", database);
    m_specializationIcons[std::make_pair(ClassRunekeeper, SpecializationWarden)] =
        loadTexture(directory + "runekeeper-warden.png", database);
    m_specializationIcons[std::make_pair(ClassRunekeeper, SpecializationSeer)] =
        loadTexture(directory + "runekeeper-seer.png", database);
    m_specializationIcons[std::make_pair(ClassMage, SpecializationFire)] =
        loadTexture(directory + "mage-fire.png", database);
    m_specializationIcons[std::make_pair(ClassMage, SpecializationWater)] =
        loadTexture(directory + "mage-water.png", database);
    m_specializationIcons[std::make_pair(ClassWarrior, SpecializationBerserker)] =
        loadTexture(directory + "warrior-berserker.png", database);
    m_specializationIcons[std::make_pair(ClassWarrior, SpecializationGuardian)] =
        loadTexture(directory + "warrior-guardian.png", database);
    m_specializationIcons[std::make_pair(ClassRanger, SpecializationSniper)] =
        loadTexture(directory + "ranger-sniper.png", database);
    m_specializationIcons[std::make_pair(ClassRanger, SpecializationScout)] =
        loadTexture(directory + "ranger-scout.png", database);
    m_specializationIcons[std::make_pair(ClassRogue, SpecializationNinja)] =
        loadTexture(directory + "rogue-ninja.png", database);
    m_specializationIcons[std::make_pair(ClassRogue, SpecializationAssassin)] =
        loadTexture(directory + "rogue-assassin.png", database);
    for (std::map<int, plasma::Texture *>::iterator it = m_abilityIcons.begin(); it != m_abilityIcons.end(); it++)
        it->second->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                    plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                    plasma::TEXTURE_WRAP_REPEAT));
    for (std::map<int, plasma::Texture *>::iterator it = m_skillIcons.begin(); it != m_skillIcons.end(); it++)
        it->second->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                    plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                    plasma::TEXTURE_WRAP_REPEAT));
    for (std::map<std::pair<int, int>, plasma::Texture *>::iterator it = m_specializationIcons.begin();
         it != m_specializationIcons.end(); it++)
        it->second->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                    plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                    plasma::TEXTURE_WRAP_REPEAT));

    // The ability bar: six buttons with their cooldown overlays and keys, then the quick item button.
    for (int i = 0; i < AbilityBarQuickItem; i++) {
        plasma::Node *button = abilityButton->clone(m_gameScreen);
        m_abilityButtons.push_back(button);
        plasma::Node *cooldown = m_abilityButtons.back()->findNode(L"cooldown");
        m_cooldowns.push_back(cooldown);
        m_cooldowns.back()->transformation()->m_deformation.value().scale(1.0f, 0.0f);
        m_cooldowns.back()->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    m_abilityButtons.push_back(quickItemButton);
    m_hotbarBindingRevision = 0;
    plasma::Node *quickItemNode = m_engine->createNode(0, 0, 0, 0);
    m_quickItemWidget = new SpriteWidget(m_engine, quickItemNode, this);
    quickItemButton->moveIntoWidget(L"background", m_quickItemWidget, true);

    // The menu bar: help, skills, crafting, inventory, world map and system. Here i is the stored
    // GameMenuButton index minus one.
    for (int i = GameMenuHelp - 1; i < GameMenuSystem; i++) {
        plasma::Node *button = menuButton->clone(m_gameScreen);
        m_menuButtons.push_back(button);
        plasma::Texture *icon;
        switch (i) {
        case GameMenuSkills - 1:
            icon = loadTexture(directory + "skills.png", database);
            m_menuButtons.back()->setText(L"x");
            break;
        case GameMenuCrafting - 1:
            icon = loadTexture(directory + "crafting.png", database);
            m_menuButtons.back()->setText(L"C");
            break;
        case GameMenuInventory - 1:
            icon = loadTexture(directory + "inventory.png", database);
            m_menuButtons.back()->setText(L"B");
            break;
        case GameMenuWorldMap - 1:
            icon = loadTexture(directory + "worldmap.png", database);
            m_menuButtons.back()->setText(L"M");
            break;
        case GameMenuSystem - 1:
            icon = loadTexture(directory + "system.png", database);
            m_menuButtons.back()->setText(L"O");
            break;
        default:
            icon = loadTexture(directory + "help.png", database);
            m_menuButtons.back()->setText(L"F1");
            break;
        }
        icon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                              plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_NONE,
                                              plasma::TEXTURE_WRAP_NONE));
        int texture = icon->id();
        smoothMeshShape(m_menuButtons.back()->getShape())->m_texture = texture;
        smoothMeshShape(m_menuButtons.back()->getShape())->updateDrawingTextures();
    }
    // 2.2.12: Nova's own menus join the bar, with icons in Alpha's style (NovaMenuBar.h).
    menu_bar::create(*this, menuButton, m_gameScreen);

    // The equipment slots, alternately on the left and the right.
    plasma::Node *equipmentBoxLeft = m_gameScreen->findNode(L"equipmentboxleft");
    plasma::Node *equipmentBoxRight = m_gameScreen->findNode(L"equipmentboxright");
    for (int i = 0; i < EquipmentButtonCount; i++) {
        plasma::Node *slotNode = m_engine->createNode(0, 0, 0, 0);
        SpriteWidget *slot = new SpriteWidget(m_engine, slotNode, this);
        plasma::Node *box = (i & 1 ? equipmentBoxLeft : equipmentBoxRight)->clone(m_gameScreen);
        box->moveIntoWidget(L"background", slot, true);
        m_equipmentBoxes.push_back(box);
        m_equipmentSlots.push_back(slot);
    }
    m_engine->deleteNode(equipmentBoxLeft);
    m_engine->deleteNode(equipmentBoxRight);
    m_equipmentBoxes[EquipmentButtonWeaponLeft]->setText(L"Left\nWeapon");
    m_equipmentBoxes[EquipmentButtonWeaponRight]->setText(L"Right\nWeapon");
    m_equipmentBoxes[EquipmentButtonRingLeft]->setText(L"Left Ring");
    m_equipmentBoxes[EquipmentButtonRingRight]->setText(L"Right Ring");
    m_equipmentBoxes[EquipmentButtonNeck]->setText(L"Neck");
    m_equipmentBoxes[EquipmentButtonShoulder]->setText(L"Shoulder");
    m_equipmentBoxes[EquipmentButtonChest]->setText(L"Chest");
    m_equipmentBoxes[EquipmentButtonHands]->setText(L"Hands");
    m_equipmentBoxes[EquipmentButtonFeet]->setText(L"Feet");
    m_equipmentBoxes[EquipmentButtonLamp]->setText(L"Light");
    m_equipmentBoxes[EquipmentButtonSpecial]->setText(L"Special");
    m_equipmentBoxes[EquipmentButtonPet]->setText(L"Pet");
    m_equipmentBoxes[EquipmentButtonHead]->setText(L"Head");
    m_engine->deleteNode(abilityButton);
    m_engine->deleteNode(menuButton);

    // The bars.
    m_experienceBar = m_gameScreen->findNode(L"experiencebar");
    if (m_experienceBar) {
        m_experienceBarFill = m_experienceBar->findNode(L"bar");
        m_experienceBar->transformation()->m_translation =
            plasma::Vector<2, float>(20.0f, 30.0f) - m_experienceBar->transformation()->m_pivot.value();
        m_experienceBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_companionExperienceBar = m_experienceBar->clone(m_gameScreen);
        m_companionExperienceBarFill = m_companionExperienceBar->findNode(L"bar");
    } else {
        m_experienceBarFill = 0;
        m_companionExperienceBar = 0;
    }
    m_ridingBar = m_gameScreen->findNode(L"ridingbar");
    m_manaCubeBar = m_gameScreen->findNode(L"manacubebar");
    m_questBar = m_smallQuestTag->findNode(L"questbar");
    if (m_questBar) {
        m_questBarFill = m_questBar->findNode(L"bar");
        m_questBar->setVisible(false);
    } else {
        m_questBarFill = 0;
    }
    m_lifeBar = m_gameScreen->findNode(L"lifebar");
    if (m_lifeBar) {
        m_lifeBarFill = m_lifeBar->findNode(L"bar");
        m_lifeBar->transformation()->m_translation =
            plasma::Vector<2, float>(20.0f, 125.0f) - m_lifeBar->transformation()->m_pivot.value();
        m_lifeBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_companionLifeBar = m_lifeBar->clone(m_gameScreen);
        m_companionLifeBarFill = m_companionLifeBar->findNode(L"bar");
    } else {
        m_lifeBarFill = 0;
        m_companionLifeBar = 0;
    }
    if (m_lifeBar) {
        m_partyLifeBars.resize(PartyLifeBarCount);
        m_partyLifeBarFills.resize(PartyLifeBarCount);
        for (int i = 0; i < (int)m_partyLifeBars.size(); i++) {
            m_partyLifeBars[i] = m_lifeBar->clone(m_gameScreen);
            m_partyLifeBarFills[i] = m_partyLifeBars[i]->findNode(L"bar");
        }
    }
    m_manaBar = m_gameScreen->findNode(L"mpbar");
    if (m_manaBar) {
        m_manaBarFill = m_manaBar->findNode(L"bar");
        m_chargeBar = m_manaBar->findNode(L"chargebar");
        m_manaBar->transformation()->m_translation =
            plasma::Vector<2, float>(200.0f, 20.0f) - m_manaBar->transformation()->m_pivot.value();
        m_manaBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    } else {
        m_manaBarFill = 0;
    }

    // The life bar templates shown over the creatures.
    m_enemyLifeBar = m_gameScreen->findNode(L"enemylifebar");
    m_enemyLifeBar->setParent(0);
    m_friendLifeBar = m_gameScreen->findNode(L"friendlifebar");
    m_friendLifeBar->setParent(0);
    m_staticLifeBar = m_gameScreen->findNode(L"staticlifebar");
    m_staticLifeBar->setParent(0);
    m_neutralLifeBar = m_gameScreen->findNode(L"neutrallifebar");
    m_neutralLifeBar->setParent(0);
    m_enemyLifeBarSmall = m_gameScreen->findNode(L"enemylifebar:small");
    m_enemyLifeBarSmall->setParent(0);
    m_friendLifeBarSmall = m_gameScreen->findNode(L"friendlifebar:small");
    m_friendLifeBarSmall->setParent(0);
    m_staticLifeBarSmall = m_gameScreen->findNode(L"staticlifebar:small");
    m_staticLifeBarSmall->setParent(0);
    m_neutralLifeBarSmall = m_gameScreen->findNode(L"neutrallifebar:small");
    m_neutralLifeBarSmall->setParent(0);
    m_lifeBars = m_engine->createNode(0, 0, 0, m_gameScreen);
    m_crosshair->setParent(m_gameScreen);
    m_zoomCrosshair->setParent(m_gameScreen);
    m_zoomCrosshair->setVisible(false);

    m_hpBar = m_gameScreen->findNode(L"hpbar");
    if (m_hpBar) {
        m_hpBarFill = m_hpBar->findNode(L"bar");
        m_hpBar->transformation()->m_translation =
            plasma::Vector<2, float>(200.0f, 20.0f) - m_hpBar->transformation()->m_pivot.value();
        m_hpBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    } else {
        m_hpBarFill = 0;
    }
    m_castBar = m_gameScreen->findNode(L"castbar");
    if (m_castBar)
        m_castBarFill = m_castBar->findNode(L"bar");
    else
        m_castBarFill = 0;
    m_staminaBar = m_gameScreen->findNode(L"staminabar");
    if (m_staminaBar)
        m_staminaBarFill = m_staminaBar->findNode(L"bar");
    else
        m_staminaBarFill = 0;
    m_selector = m_gameScreen->findNode(L"selector");
    if (m_previewNode) {
        m_previewWidget = new PreviewWidget(m_engine, m_previewNode, this);
        m_previewNode->setVisible(false);
    } else {
        m_previewWidget = 0;
    }

    // The speech bubbles: four instances of "speech", each with its own display and transformation,
    // and their widgets.
    plasma::Node *speech = m_gameScreen->findNode(L"speech");
    if (speech) {
        m_speechBubbles.resize(5); // Last slot is reserved for proximity and quest speech.
        m_speechWidgets.resize(m_speechBubbles.size());
        for (int i = 0; i < (int)m_speechBubbles.size(); i++) {
            m_speechBubbles[i] = speech->instance(m_gameScreen);
            m_speechBubbles[i]->setDisplay(m_speechBubbles[i]->display()->clone());
            m_speechBubbles[i]->setTransformation(m_speechBubbles[i]->transformation()->clone());
            m_speechWidgets[i] = new SpeechWidget(m_engine, m_speechBubbles[i], this);
            m_speechBubbles[i]->setVisible(false);
        }
        street_talk::makeBubbles(*this, speech); // 2.2.17: three more for townsfolk talking among themselves
        m_engine->deleteNode(speech);
    }

    // The dialog, objective and statistics widgets.
    m_dialogNode = m_engine->createNode(0, 0, 0, m_gameScreen);
    m_dialogWidget = new SpeechWidget(m_engine, m_dialogNode, this);
    m_dialogWidget->resizeTo(400.0f, 400.0f, true);
    m_objectiveNode = m_engine->createNode(0, 0, 0, m_engine->root());
    m_objectiveWidget = new ObjectiveWidget(engine, m_objectiveNode, this);
    m_statisticsNode = m_engine->createNode(0, 0, 0, m_engine->root());
    m_statisticsWidget = new StatisticsWidget(engine, m_statisticsNode, this);
    m_statisticsNode->setVisible(livingDeveloperHud());

    m_cursorNode = m_engine->createNode(0, 0, 0, m_engine->root());
    m_engine->readPlasmaFileIntoNode(L"cursor.plx", m_cursorNode, 0, 0, keys);
    m_cursorNode->setHitTestable(false);

    InitializeCriticalSectionAndSpinCount(&m_streamingLock, 0x80000400);
    InitializeCriticalSectionAndSpinCount(&m_chunkUpdateLock, 0x80000400);
    InitializeCriticalSectionAndSpinCount(&m_mapUpdateLock, 0x80000400);
    InitializeCriticalSectionAndSpinCount(&m_updateLock2, 0x80000400);
    InitializeCriticalSectionAndSpinCount(&m_charactersLock, 0x80000400);

    m_chunks = new Chunk[m_viewDistance * m_viewDistance];

    // The cursor's sprite: one white voxel.
    m_cubeSprite = new Sprite(m_device, false);
    m_cubeSprite->resize(1, 1, 1);
    m_cubeSprite->voxel(0, 0, 0) = plasma::Vector<3, unsigned char>(255, 255, 255);
    m_cubeSprite->updateMesh();
    for (int style=0;style<4;++style) {
        auto *lamp=new Sprite(m_device,false);
        m_regionLamps[style]=lamp; lamp->resize(13,13,26);
        auto glow=ecology::glow(style);
        const plasma::Vector<3,unsigned char> palette[][2]={
            {{73,70,65},{89,85,74}},{{142,100,63},{167,123,75}},{{glow.r,glow.g,glow.b},{glow.r,glow.g,glow.b}}
        };
        for (int z=0;z<26;++z) for (int y=0;y<13;++y) for (int x=0;x<13;++x) {
            int voxel=ecology::lanternVoxel(style,x,y,z);
            if (voxel) lamp->voxel(x,y,z)=palette[voxel-1][((x+2*y+z)/3)&1];
        }
        lamp->updateMesh();
    }

    // The local player.
    m_player = new Creature(1);
    strcpy_s(m_player->m_entityData.name, "Wollay");
    // The menu character stands on the backdrop's lookout (MenuBackdrop.h), not at the spawn
    // point's height 0 inside the underground works.
    const plasma::Vector<3, float> spawnPoint(menu_backdrop::lookout(m_world, 1.8f));
    m_player->m_entityData.position = spawnPoint;
    m_player->m_entityData.rotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    m_player->m_entityData.velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    m_player->m_entityData.flags = 0;
    m_player->m_entityData.multipliers.damage = 1.0f;
    m_player->m_entityData.level = 1;
    m_player->m_entityData.hp = m_player->maxHP();
    m_player->m_entityData.equipment.weaponRight.category = ItemCategoryWeapon;
    m_player->m_entityData.equipment.weaponRight.id = WeaponSword;
    m_player->m_entityData.equipment.weaponRight.material = ItemMaterialIron;
    m_player->m_entityData.equipment.weaponLeft.category = ItemCategoryWeapon;
    m_player->m_entityData.equipment.weaponLeft.id = WeaponSword;
    m_player->m_entityData.equipment.weaponLeft.material = ItemMaterialIron;
    m_player->m_entityData.equipment.chest.material = ItemMaterialIron;
    m_player->m_entityData.hostilityType = HostilityPlayer;
    m_player->m_entityData.classType = ClassWarrior;
    m_player->m_entityData.origin = spawnPoint;
    m_player->m_entityData.race = RaceHumanMale;
    m_player->m_playerData = new Creature::PlayerData;
    fillAppearance(m_player->m_entityData.race, m_player->m_entityData.appearance, m_player->m_playerData);
    m_world.m_creatures[1] = m_player;
    m_world.setLocalPlayer(m_player);

    // The lights' textures (256 x 256): a soft white disc and a glow. The textures' curves: the disc's
    // alpha falls with the squared distance from the centre (cubed, at most 128); the glow's with the
    // distance, to the fourth power, its red from 100 to 255.
    m_device->CreateTexture(256, 256, 1, plasma::managedTextureUsage(m_device), D3DFMT_A8R8G8B8, plasma::managedPool(m_device), &m_shadowTexture, 0);
    D3DLOCKED_RECT rect;
    m_shadowTexture->LockRect(0, &rect, 0, D3DLOCK_DISCARD);
    unsigned char *row = (unsigned char *)rect.pBits;
    for (int y = 0; y < 256; y++) {
        plasma::Vector<4, unsigned char> *pixel = (plasma::Vector<4, unsigned char> *)row;
        for (int x = 0; x < 256; x++) {
            float value = 1.0f - plasma::Vector<2, float>(x - 127.5f, y - 127.5f).squaredLength() / 16384.0f;
            if (value < 0.0f)
                value = 0.0f;
            pixel[x] = plasma::Vector<4, unsigned char>(255, 255, 255, (unsigned char)(value * value * value * 128.0f));
        }
        row += rect.Pitch;
    }
    m_shadowTexture->UnlockRect(0);
    m_device->CreateTexture(256, 256, 1, plasma::managedTextureUsage(m_device), D3DFMT_A8R8G8B8, plasma::managedPool(m_device), &m_sunTexture, 0);
    m_sunTexture->LockRect(0, &rect, 0, D3DLOCK_DISCARD);
    row = (unsigned char *)rect.pBits;
    for (int y = 0; y < 256; y++) {
        plasma::Vector<4, unsigned char> *pixel = (plasma::Vector<4, unsigned char> *)row;
        for (int x = 0; x < 256; x++) {
            float value = 1.05 - plasma::Vector<2, float>(x - 127.5f, y - 127.5f).length() * 1.05f / 128.0f;
            if (value < 0.0f)
                value = 0.0f;
            else if (value > 1.0f)
                value = 1.0f;
            value = value * value * value * value;
            pixel[x] = plasma::Vector<4, unsigned char>((unsigned char)(value * 155.0f + 100.0f), 255, 255,
                                                        (unsigned char)(value * 255.0f));
        }
        row += rect.Pitch;
    }
    m_sunTexture->UnlockRect(0);

    // Sprites of the world's sprite manager by slot (the ids are sprite manager slots; their names are
    // in SpriteManager::loadSprites).
    m_plantSprites.resize(PlantSpriteSlots, 0);
    m_plantSprites[PlantMeadowBell] = m_world.m_spriteManager.sprite(nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzz-meadow-bell.cub",SpriteFlowers));
    m_plantSprites[PlantMeadowPoppy] = m_world.m_spriteManager.sprite(nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzz-meadow-poppy.cub",SpriteFlowers2));
    m_plantSprites[PlantMoonShell] = m_world.m_spriteManager.sprite(nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzz-moon-shell.cub",SpriteIceCrystal));
    static const std::string waysidePrefix=std::string(76,'z')+"-wayside-";
    for(const auto &f: {std::make_pair(PlantInnRoadBoots,"walking-boots"),
                        std::make_pair(PlantInnRoadMap,"reading-desk"),
                        std::make_pair(PlantInnStewPot,"stew-pot")}) {
        int slot=nova::modelSlot("zz-nova-fieldcraft",waysidePrefix+f.second+".cub",-1);
        if(slot>=0)m_plantSprites[f.first]=m_world.m_spriteManager.sprite(slot);
    }
    static const std::string shorePrefix=std::string(108,'z')+"-shore-";
    for(const auto &f:{std::make_pair(PlantMarshRush,"marsh-rush"),
                       std::make_pair(PlantFloweringSedge,"flowering-sedge"),
                       std::make_pair(PlantFrostedSeedheads,"frosted-seedheads"),
                       std::make_pair(PlantTideWrack,"tide-wrack")}) {
        const int slot=nova::modelSlot("zz-nova-fieldcraft",shorePrefix+f.second+".cub",-1);
        if(slot>=0)m_plantSprites[f.first]=m_world.m_spriteManager.sprite(slot);
    }
    const int mooring=nova::modelSlot("zz-nova-fieldcraft",std::string(51,'z')+"-quay-line.cub",-1);
    if(mooring>=0)m_plantSprites[PlantLandingLine]=m_world.m_spriteManager.sprite(mooring);
    // 2.2.226: three growths for each dungeon look (CaveFoliage.h).
    for(int i=0;i<cave_foliage::Looks*cave_foliage::Kinds;++i) {
        const int look=cave_foliage::looks[i/cave_foliage::Kinds];
        const std::string name=std::string("cave-growth/")+char('0'+look/10)+char('0'+look%10)+"-"+char('0'+i%cave_foliage::Kinds)+".cub";
        const int slot=nova::modelSlot("zz-nova-fieldcraft",name,-1);
        if(slot>=0)m_plantSprites[PlantCaveGrowth+i]=m_world.m_spriteManager.sprite(slot);
    }
    m_plantSprites[PlantFlowers2] = m_world.m_spriteManager.sprite(SpriteFlowers2);
    m_plantSprites[PlantFlowers] = m_world.m_spriteManager.sprite(SpriteFlowers);
    m_plantSprites[PlantGrass] = m_world.m_spriteManager.sprite(SpriteGrass);
    m_plantSprites[PlantGrass2] = m_world.m_spriteManager.sprite(SpriteGrass2);
    m_plantSprites[PlantGrass3] = m_world.m_spriteManager.sprite(SpriteGrass3);
    m_plantSprites[PlantCoral] = m_world.m_spriteManager.sprite(SpriteCoral);
    m_plantSprites[PlantUnderwaterPlant] = m_world.m_spriteManager.sprite(SpriteUnderwaterPlant);
    m_plantSprites[PlantAlga] = m_world.m_spriteManager.sprite(SpriteAlga);
    m_plantSprites[PlantLavaFlower] = m_world.m_spriteManager.sprite(SpriteLavaFlower);
    m_plantSprites[PlantLavaGrass] = m_world.m_spriteManager.sprite(SpriteLavaGrass);
    m_plantSprites[PlantThornPlant] = m_world.m_spriteManager.sprite(SpriteThornPlant);
    m_plantSprites[PlantEchinacea2] = m_world.m_spriteManager.sprite(SpriteEchinacea2);
    m_plantSprites[PlantLeaf] = m_world.m_spriteManager.sprite(SpriteLeaf);
    m_plantSprites[PlantLantern02] = m_world.m_spriteManager.sprite(SpriteLantern02);
    m_plantSprites[PlantPlantTorch] = m_world.m_spriteManager.sprite(SpritePlantTorch);
    m_plantSprites[PlantStone] = m_world.m_spriteManager.sprite(SpriteStone);
    m_plantSprites[PlantStone2] = m_world.m_spriteManager.sprite(SpriteStone2);
    m_plantSprites[PlantTendril] = m_world.m_spriteManager.sprite(SpriteTendril);
    m_plantSprites[PlantTulipsColorful] = m_world.m_spriteManager.sprite(SpriteTulipsColorful);
    m_plantSprites[PlantCornflower] = m_world.m_spriteManager.sprite(SpriteCornflower);
    m_plantSprites[PlantReed] = m_world.m_spriteManager.sprite(SpriteReed);
    m_plantSprites[PlantPumpkinLeaves] = m_world.m_spriteManager.sprite(SpritePumpkinLeaves);
    m_plantSprites[PlantPineappleLeaves] = m_world.m_spriteManager.sprite(SpritePineappleLeaves);
    m_plantSprites[PlantSunflower] = m_world.m_spriteManager.sprite(SpriteSunflower);
    m_plantSprites[PlantBeanTendril] = m_world.m_spriteManager.sprite(SpriteBeanTendril);
    m_plantSprites[PlantDesertFlower01] = m_world.m_spriteManager.sprite(SpriteDesertFlower01);
    m_plantSprites[PlantDesertFlower02] = m_world.m_spriteManager.sprite(SpriteDesertFlower02);
    m_plantSprites[PlantWheat] = m_world.m_spriteManager.sprite(SpriteWheat);
    m_plantSprites[PlantCorn] = m_world.m_spriteManager.sprite(SpriteCorn);
    m_plantSprites[PlantWaterLily01] = m_world.m_spriteManager.sprite(SpriteWaterLily01);
    m_plantSprites[PlantWaterLily02] = m_world.m_spriteManager.sprite(SpriteWaterLily02);
    m_plantSprites[PlantInnSign] = m_world.m_spriteManager.sprite(SpriteInnSign);
    m_plantSprites[PlantIdentifierSign] = m_world.m_spriteManager.sprite(SpriteIdentifierSign);
    m_plantSprites[PlantShopSign] = m_world.m_spriteManager.sprite(SpriteShopSign);
    m_plantSprites[PlantWeaponShopSign] = m_world.m_spriteManager.sprite(SpriteWeaponShopSign);
    m_plantSprites[PlantArmorShopSign] = m_world.m_spriteManager.sprite(SpriteArmorShopSign);
    m_plantSprites[PlantSmithySign] = m_world.m_spriteManager.sprite(SpriteSmithySign);
    m_plantSprites[PlantCarpentersshopSign] = m_world.m_spriteManager.sprite(SpriteCarpentersshopSign);
    m_plantSprites[PlantWeavingmillSign] = m_world.m_spriteManager.sprite(SpriteWeavingmillSign);
    m_plantSprites[PlantChristmasTree] = m_world.m_spriteManager.sprite(SpriteChristmasTree);
    m_plantSprites[PlantIvy] = m_world.m_spriteManager.sprite(SpriteIvy);
    m_plantSprites[PlantWallRosesRed] = m_world.m_spriteManager.sprite(SpriteWallRosesRed);
    m_plantSprites[PlantWallRosesWhite] = m_world.m_spriteManager.sprite(SpriteWallRosesWhite);
    m_plantSprites[PlantIncaArt1] = m_world.m_spriteManager.sprite(SpriteIncaArt1);
    m_plantSprites[PlantIncaArt2] = m_world.m_spriteManager.sprite(SpriteIncaArt2);
    m_plantSprites[PlantIncaArt3] = m_world.m_spriteManager.sprite(SpriteIncaArt3);
    m_plantSprites[PlantIncaArt4] = m_world.m_spriteManager.sprite(SpriteIncaArt4);
    m_plantSprites[PlantCrest1] = m_world.m_spriteManager.sprite(SpriteCrest1);
    m_plantSprites[PlantCastleChain] = m_world.m_spriteManager.sprite(SpriteCastleChain);
    m_plantSprites[PlantWallSkull] = m_world.m_spriteManager.sprite(SpriteWallSkull);
    m_plantSprites[PlantTorchRead] = m_world.m_spriteManager.sprite(SpriteTorchRead);
    m_plantSprites[PlantTorchGreen] = m_world.m_spriteManager.sprite(SpriteTorchGreen);
    m_plantSprites[PlantTorchBlue] = m_world.m_spriteManager.sprite(SpriteTorchBlue);
    m_plantSprites[PlantTorchYellow] = m_world.m_spriteManager.sprite(SpriteTorchYellow);
    m_plantSprites[PlantLiana] = m_world.m_spriteManager.sprite(SpriteLiana);
    m_plantSprites[PlantChandelier] = m_world.m_spriteManager.sprite(SpriteChandelier);
    m_plantSprites[PlantCobwebs] = m_world.m_spriteManager.sprite(SpriteCobwebs);
    m_plantSprites[PlantCobwebs2] = m_world.m_spriteManager.sprite(SpriteCobwebs2);
    m_staticEntitySprites.resize(StaticObjectTypeCount, 0);
    m_staticEntitySprites[StaticObjectStatue] = m_world.m_spriteManager.sprite(SpriteObjectGoddess);
    m_roadGoddess=shrine_stone::votive(m_device,m_staticEntitySprites[StaticObjectStatue]);
    m_staticEntitySprites[StaticObjectDoor] = m_world.m_spriteManager.sprite(SpriteObjectDoor);
    m_staticEntitySprites[StaticObjectBigDoor] = m_world.m_spriteManager.sprite(SpriteBigDoor);
    m_staticEntitySprites[StaticObjectWindow] = m_world.m_spriteManager.sprite(SpriteObjectWindow);
    m_staticEntitySprites[StaticObjectCastleWindow] = m_world.m_spriteManager.sprite(SpriteCastleWindow);
    m_staticEntitySprites[StaticObjectGate] = m_world.m_spriteManager.sprite(SpriteGate);
    m_staticEntitySprites[StaticObjectSpikeTrap] = m_world.m_spriteManager.sprite(SpriteSpikeTrap);
    m_staticEntitySprites[StaticObjectStompTrap] = m_world.m_spriteManager.sprite(SpriteStompTrap);
    m_staticEntitySprites[StaticObjectLever] = m_world.m_spriteManager.sprite(SpriteLever);
    m_staticEntitySprites[StaticObjectChest] = m_world.m_spriteManager.sprite(SpriteChestBase02);
    m_staticEntitySprites[StaticObjectChestLid] = m_world.m_spriteManager.sprite(SpriteChestTop02);
    m_staticEntitySprites[StaticObjectTable] = m_world.m_spriteManager.sprite(SpriteTable);
    m_staticEntitySprites[StaticObjectStoneTable] = m_world.m_spriteManager.sprite(SpriteStoneTable);
    m_staticEntitySprites[StaticObjectStoneStool] = m_world.m_spriteManager.sprite(SpriteStoneStool);
    m_staticEntitySprites[StaticObjectStool] = m_world.m_spriteManager.sprite(SpriteStool);
    m_staticEntitySprites[StaticObjectSandstoneStool] = m_world.m_spriteManager.sprite(SpriteSandstoneStool);
    m_staticEntitySprites[StaticObjectBench] = m_world.m_spriteManager.sprite(SpriteBench);
    m_staticEntitySprites[StaticObjectBed] = m_world.m_spriteManager.sprite(SpriteBed);
    m_staticEntitySprites[StaticObjectBedTable] = m_world.m_spriteManager.sprite(SpriteBedtable);
    m_staticEntitySprites[StaticObjectMarketStand1] = m_world.m_spriteManager.sprite(SpriteMarketStand1);
    m_staticEntitySprites[StaticObjectMarketStand2] = m_world.m_spriteManager.sprite(SpriteMarketStand2);
    m_staticEntitySprites[StaticObjectMarketStand3] = m_world.m_spriteManager.sprite(SpriteMarketStand3);
    m_staticEntitySprites[StaticObjectBarrel] = m_world.m_spriteManager.sprite(SpriteBarrel);
    m_staticEntitySprites[StaticObjectCrate] = m_world.m_spriteManager.sprite(SpriteCrate);
    m_staticEntitySprites[StaticObjectOpenCrate] = m_world.m_spriteManager.sprite(SpriteOpenCrate);
    m_staticEntitySprites[StaticObjectSack] = m_world.m_spriteManager.sprite(SpriteSack);
    m_staticEntitySprites[StaticObjectShelter] = m_world.m_spriteManager.sprite(SpriteShelter);
    m_staticEntitySprites[StaticObjectCupboard] = m_world.m_spriteManager.sprite(SpriteCupboard);
    m_staticEntitySprites[StaticObjectDesktop] = m_world.m_spriteManager.sprite(SpriteDesktop);
    m_staticEntitySprites[StaticObjectCounter] = m_world.m_spriteManager.sprite(SpriteCounter);
    m_staticEntitySprites[StaticObjectShelf1] = m_world.m_spriteManager.sprite(SpriteShelf1);
    m_staticEntitySprites[StaticObjectShelf2] = m_world.m_spriteManager.sprite(SpriteShelf2);
    m_staticEntitySprites[StaticObjectShelf3] = m_world.m_spriteManager.sprite(SpriteShelf3);
    m_staticEntitySprites[StaticObjectCastleShelf1] = m_world.m_spriteManager.sprite(SpriteCastleShelf1);
    m_staticEntitySprites[StaticObjectCastleShelf2] = m_world.m_spriteManager.sprite(SpriteCastleShelf2);
    m_staticEntitySprites[StaticObjectCastleShelf3] = m_world.m_spriteManager.sprite(SpriteCastleShelf3);
    m_staticEntitySprites[StaticObjectStoneShelf1] = m_world.m_spriteManager.sprite(SpriteStoneShelf1);
    m_staticEntitySprites[StaticObjectStoneShelf2] = m_world.m_spriteManager.sprite(SpriteStoneShelf2);
    m_staticEntitySprites[StaticObjectStoneShelf3] = m_world.m_spriteManager.sprite(SpriteStoneShelf3);
    m_staticEntitySprites[StaticObjectSandstoneShelf1] = m_world.m_spriteManager.sprite(SpriteSandstoneShelf1);
    m_staticEntitySprites[StaticObjectSandstoneShelf2] = m_world.m_spriteManager.sprite(SpriteSandstoneShelf2);
    m_staticEntitySprites[StaticObjectSandstoneShelf3] = m_world.m_spriteManager.sprite(SpriteSandstoneShelf3);
    m_staticEntitySprites[StaticObjectCorpse] = m_world.m_spriteManager.sprite(SpriteCorpse);
    m_staticEntitySprites[StaticObjectRuneStone] = m_world.m_spriteManager.sprite(SpriteRunestone);
    m_staticEntitySprites[StaticObjectArtifact] = m_world.m_spriteManager.sprite(SpriteArtifact);
    m_staticEntitySprites[StaticObjectFlowerBox1] = m_world.m_spriteManager.sprite(SpriteFlowerBox01);
    m_staticEntitySprites[StaticObjectFlowerBox2] = m_world.m_spriteManager.sprite(SpriteFlowerBox02);
    m_staticEntitySprites[StaticObjectFlowerBox3] = m_world.m_spriteManager.sprite(SpriteFlowerBox03);
    m_staticEntitySprites[StaticObjectStreetLight] = m_world.m_spriteManager.sprite(SpriteStreetLight02);
    m_staticEntitySprites[StaticObjectFireStreetLight] = m_world.m_spriteManager.sprite(SpriteStreetLight01);
    m_staticEntitySprites[StaticObjectVase1] = m_world.m_spriteManager.sprite(SpriteFlowerVase1);
    m_staticEntitySprites[StaticObjectVase2] = m_world.m_spriteManager.sprite(SpriteFlowerVase2);
    m_staticEntitySprites[StaticObjectVase3] = m_world.m_spriteManager.sprite(SpriteFlowerVase3);
    m_staticEntitySprites[StaticObjectVase4] = m_world.m_spriteManager.sprite(SpriteFlowerVase4);
    m_staticEntitySprites[StaticObjectVase5] = m_world.m_spriteManager.sprite(SpriteFlowerVase5);
    m_staticEntitySprites[StaticObjectVase6] = m_world.m_spriteManager.sprite(SpriteFlowerVase6);
    m_staticEntitySprites[StaticObjectVase7] = m_world.m_spriteManager.sprite(SpriteFlowerVase7);
    m_staticEntitySprites[StaticObjectVase8] = m_world.m_spriteManager.sprite(SpriteFlowerVase8);
    m_staticEntitySprites[StaticObjectVase9] = m_world.m_spriteManager.sprite(SpriteFlowerVase9);
    m_staticEntitySprites[StaticObjectFence1] = m_world.m_spriteManager.sprite(SpriteFence01);
    m_staticEntitySprites[StaticObjectFence2] = m_world.m_spriteManager.sprite(SpriteFence02);
    m_staticEntitySprites[StaticObjectFence3] = m_world.m_spriteManager.sprite(SpriteFence03);
    m_staticEntitySprites[StaticObjectFence4] = m_world.m_spriteManager.sprite(SpriteFence04);
    m_staticEntitySprites[StaticObjectFurnace] = m_world.m_spriteManager.sprite(SpriteFurnace);
    m_staticEntitySprites[StaticObjectAnvil] = m_world.m_spriteManager.sprite(SpriteAnvil);
    m_staticEntitySprites[StaticObjectSaw] = m_world.m_spriteManager.sprite(SpriteSawbench);
    m_staticEntitySprites[StaticObjectWorkbench] = m_world.m_spriteManager.sprite(SpriteWorkbench);
    m_staticEntitySprites[StaticObjectCustomizationBench] = m_world.m_spriteManager.sprite(SpriteCustomizationBench);
    m_staticEntitySprites[StaticObjectSpinningWheel] = m_world.m_spriteManager.sprite(SpriteSpinningwheel);
    m_staticEntitySprites[StaticObjectLoom] = m_world.m_spriteManager.sprite(SpriteLoom);
    m_staticEntitySprites[StaticObjectCampfire] = m_world.m_spriteManager.sprite(SpriteCampfire);
    m_staticEntitySprites[StaticObjectTent] = m_world.m_spriteManager.sprite(SpriteTent);
    m_staticEntitySprites[StaticObjectBeachUmbrella] = m_world.m_spriteManager.sprite(SpriteBeachUmbrella);
    m_staticEntitySprites[StaticObjectBeachTowel] = m_world.m_spriteManager.sprite(SpriteBeachTowel);
    m_staticEntitySprites[StaticObjectSleepingMat] = m_world.m_spriteManager.sprite(SpriteWoodMat);

    m_buildCursorSprite = new Sprite(m_device, false);
    m_buildCursorSprite->load("build-cursor.cub", 0, true);

    m_running = true;
    // The chunk thread: keeps the chunks of the grid around m_chunkOrigin loaded, nearest first,
    // within a memory budget set by the render distance, meshes at most one chunk per pass, and saves
    // the character once a minute in a local world.
    m_chunkThread = StartThread([this]() {
        static std::uint64_t lastSave;
        unsigned streetTurn=0;
        std::vector<NearbyChunk> slots;
        plasma::Vector<2,int> sortedOrigin;
        bool sorted=false;
        while (m_running) {
            if (m_deviceResetPending.load()) { Sleep(ChunkThreadSleep); continue; } // 2.2.15: let a device reset in
            bool meshedThisPass = false; // 2.2.222: a busy pass goes straight on to the next chunk
            EnterCriticalSection(&m_streamingLock);
            plasma::Vector<2, int> origin = m_chunkOrigin;
            bool worldChanged = worldChangePending();
            const auto street=m_streamStreet;
            LeaveCriticalSection(&m_streamingLock);
            if (worldChanged) {
                EnterCriticalSection(&m_chunkUpdateLock);
                for (int i = 0; i < m_viewDistance * m_viewDistance; i++)
                    m_chunks[i].reset();
                LeaveCriticalSection(&m_chunkUpdateLock);
            } else {
                // Priority depends only on the grid origin. The storage is fixed
                // for the lifetime of this worker. Read readiness, deep bands,
                // budget, street focus and zone ownership afresh on every pass.
                if (!sorted || sortedOrigin!=origin) {
                    sortedOrigin=origin;
                    sorted=true;
                    slots.clear();
                    slots.reserve(m_viewDistance*m_viewDistance);
                    for (int x = origin[0]; x < origin[0] + m_viewDistance; x++) {
                        for (int y = origin[1]; y < origin[1] + m_viewDistance; y++) {
                            if (x >= 0 && y >= 0 && x < ChunksPerWorld && y < ChunksPerWorld) {
                                plasma::Vector<2, int> zone(x, y);
                                plasma::Vector<2, int> offset(x - m_viewDistance / 2 - origin[0],
                                                              y - m_viewDistance / 2 - origin[1]);
                                int distance = offset.squaredLength();
                                NearbyChunk slot;
                                slot.zone = zone;
                                slot.distance = distance;
                                slot.chunk = &m_chunks[(y % m_viewDistance) * m_viewDistance + x % m_viewDistance];
                                slots.push_back(slot);
                            }
                        }
                    }
                    std::sort(slots.begin(), slots.end(),
                              [](const NearbyChunk &a, const NearbyChunk &b) { return a.distance < b.distance; });
                }
                long long used = 0;
                m_world.enterRegions();
                long long budget = ChunkVertexBudget;
                // 2.2.9: chunks whose centre lies beyond the chosen reach are not kept, so the meshed
                // radius (and the fog, which ends there) follows the setting. The vertex budget scales
                // with the reach's area, the whole of Alpha's budget at the 1,024-block maximum (the
                // memory cap: nearest chunks are admitted first, so a dense country only loses its rim).
                const float reach = menu_backdrop::reach(meshReach(m_options.renderDistance)); // 2.2.10: menu set
                const int reachChunks = (int)(reach / BlocksPerChunk);
                const int reachSquared = reachChunks * reachChunks;
                budget = (long long)(budget * (std::min)(1.0, (double)(reach * reach) / (1024.0 * 1024.0)));
                m_world.leaveRegions();
                bool mayMesh = true;
                EnterCriticalSection(&m_chunkUpdateLock);
                const NearbyChunk *preferred=nullptr;
                // Admission/eviction keeps the radial order and the same vertex budget.
                // After the standable surround, three out of four construction job may build
                // the bounded approach. Stop scanning outside that small radius.
                if (street.sight && streetTurn) {
                    long long admitted=0;
                    const int rings=int(street.sight/BlocksPerChunk)+3;
                    for (const auto &slot:slots) {
                        if (admitted>budget || slot.distance>rings*rings) break;
                        const bool same=slot.chunk->position==slot.zone;
                        if (same) admitted+=slot.chunk->vertexCount;
                        if (same && !slot.chunk->needsRemesh && slot.chunk->vertexCount) continue;
                        const int x=slot.zone[0], y=slot.zone[1];
                        if (slot.distance>4 && !street.covers(x*BlocksPerChunk+BlocksPerChunk/2,
                                                               y*BlocksPerChunk+BlocksPerChunk/2,BlocksPerChunk/2)) continue;
                        if (!canMesh(x,y)) continue;
                        if (slot.distance>4) preferred=&slot;
                        break;
                    }
                }
                // Sealed deep floors join a chunk's mesh only while the camera is below its ground.
                const int eye = Chunk::eyeZ().load(std::memory_order_relaxed);
                // 2.2.12: a floor sky's town lands remesh when its cut starts or stops (FloorSkyLine.h).
                const uint64_t skyHide = Chunk::skyHide().load(std::memory_order_relaxed);
                int waiting = 0, evicted = 0, unmeshable = 0, nearestWaiting = 0;
                static const bool probing = _wgetenv(L"NOVA_PLAYTEST_UI") != nullptr;
                for (std::vector<NearbyChunk>::iterator slot = slots.begin(); slot != slots.end(); ++slot) {
                    if (probing && slot->distance <= reachSquared && (slot->chunk->position != slot->zone || !slot->chunk->vertexCount)) {
                        if (!waiting) nearestWaiting = slot->distance;
                        ++waiting;
                        if (used > budget) ++evicted;
                        else if (!canMesh(slot->zone[0], slot->zone[1])) ++unmeshable;
                    }
                    if (slot->distance > reachSquared) {
                        // Beyond the reach: drop it once (this thread is the one that fills chunks).
                        if (slot->chunk->position != plasma::Vector<2, int>(-1, -1))
                            slot->chunk->reset();
                    } else if (used > budget) {
                        if (slot->chunk->position != plasma::Vector<2, int>(-1, -1))
                            slot->chunk->reset();
                    } else {
                        const bool depthStale = slot->chunk->position == slot->zone && slot->chunk->depthSplit &&
                                                (slot->chunk->wantsDeep(eye) != slot->chunk->meshedDeep ||
                                                 slot->chunk->bandStale(eye));
                        const bool skyStale = slot->chunk->position == slot->zone &&
                            slot->chunk->skyKey != (floor_sky_line::covers(skyHide, slot->zone[0], slot->zone[1]) ? skyHide : 0);
                        if (slot->chunk->position != slot->zone || slot->chunk->needsRemesh || !slot->chunk->vertexCount ||
                            depthStale || skyStale) {
                            if (slot->chunk->position != slot->zone && slot->chunk->position != plasma::Vector<2, int>(-1,-1))
                                slot->chunk->reset();
                            if (mayMesh && (!preferred || preferred==&*slot) && canMesh(slot->zone[0], slot->zone[1])) {
                                mayMesh = false;
                                meshedThisPass = true;
                                streetTurn=street.sight?(streetTurn+1)%4:0;
                                NOVA_SCOPE(ChunkMesh);
                                ::cube::nova_perf::countMesh();
                                updateChunk(slot->zone[0], slot->zone[1]);
                            }
                        }
                        used += slot->chunk->vertexCount;
                    }
                }
                LeaveCriticalSection(&m_chunkUpdateLock);
                auto &probe = streamingProbe();
                probe.used = used; probe.budget = budget; probe.waiting = waiting; probe.evicted = evicted;
                probe.unmeshable = unmeshable; probe.nearestWaiting = nearestWaiting;
            }
            std::uint64_t now = session_clock::milliseconds();
            if (now - lastSave > 60000 && !m_world.getName().empty() && m_running) {
                saveCharacter(m_selectedCharacter, m_player);
                lastSave = now;
            }
            // 2.2.222 (the player: "The chunk loading and rendering is super slow and doesn't go far at all"):
            // one chunk is meshed per pass with the lock released between them; the 5 ms rest after each
            // held meshing to about 100 chunks a second. While chunks are waiting the thread only yields.
            // 2.2.222g: the 1 ms rest was a fifth of each chunk's time; the pass now only offers its slice.
            if (meshedThisPass)
                SwitchToThread();
            else
                Sleep(ChunkThreadSleep);
        }
    });
    SetThreadPriority(m_chunkThread, THREAD_PRIORITY_BELOW_NORMAL);
    // The map thread: loads the regions and the landscapes of the 7 x 7 regions around the zone it
    // centres on, then, ten times, the nearest zone within 10 whose map tile is missing or out of
    // date, and unloads distant tiles once a second.
    m_mapThread = StartThread([this]() {
        std::uint64_t lastUnload = session_clock::milliseconds();
        while (m_running) {
            if (m_deviceResetPending.load()) { Sleep(MapThreadSleep); continue; } // 2.2.15: let a device reset in
            EnterCriticalSection(&m_mapUpdateLock);
            EnterCriticalSection(&m_streamingLock);
            plasma::Vector<2, int> base = m_cameraZone;
            plasma::Vector<2, int> centre((int)(m_mapOffset[0] / float(BlocksPerZone) + base[0]),
                                          (int)(m_mapOffset[1] / float(BlocksPerZone) + base[1]));
            bool stop = worldChangePending() || !m_running;
            LeaveCriticalSection(&m_streamingLock);
            if (!stop) {
                NOVA_SCOPE(MapThread);
                // The personal chart's database traffic lives here, not in the frame.
                m_worldMap.loadChartSheets();
                m_worldMap.flushChartSheets();
                for (int x = centre[0] / ZonesPerRegion - 3; x <= centre[0] / ZonesPerRegion + 3; x++) {
                    for (int y = centre[1] / ZonesPerRegion - 3; y <= centre[1] / ZonesPerRegion + 3; y++) {
                        EnterCriticalSection(&m_streamingLock);
                        stop = worldChangePending();
                        LeaveCriticalSection(&m_streamingLock);
                        if (stop)
                            break;
                        m_worldMap.loadRegion(x, y); // 2.2.14: takes the world's zones itself, briefly
                    }
                    if (stop)
                        break;
                }
                for (int x = centre[0] / ZonesPerRegion - 3; x <= centre[0] / ZonesPerRegion + 3; x++) {
                    for (int y = centre[1] / ZonesPerRegion - 3; y <= centre[1] / ZonesPerRegion + 3; y++) {
                        EnterCriticalSection(&m_streamingLock);
                        stop = worldChangePending();
                        LeaveCriticalSection(&m_streamingLock);
                        if (stop)
                            break;
                        {
                            ZoneLockPriority urgent; // 2.2.14: normal priority while the world's zones are held
                            m_world.enterZones();
                            m_worldMap.loadLandscape(x, y);
                            m_world.leaveZones();
                        }
                    }
                    if (stop)
                        break;
                }
                for (int pass = 0; pass < 10; pass++) {
                    m_worldMap.loadChartSheets();
                    int nearestDistance = -1;
                    plasma::Vector<2, int> nearest(-1, -1);
                    for (int x = centre[0] - 10; x < centre[0] + 10; x++) {
                        for (int y = centre[1] - 10; y < centre[1] + 10; y++) {
                            m_world.enterZones();
                            m_worldMap.enterRegions();
                            // No tile yet, or a tile without a current model that is built or whose zone is loaded.
                            ZoneTile *tile = m_worldMap.getZoneTile(x, y);
                            const bool missing=tile && (!tile->m_sprite || tile->m_needsRebuild) &&
                                (m_world.m_livingGeography || tile->visibleTerrain(false)) && tile->needsTerrain(m_world.zone(x,y)!=nullptr);
                            m_worldMap.leaveRegions();
                            m_world.leaveZones();
                            if (missing) {
                                int distance = (plasma::Vector<2, int>(x, y) - centre).squaredLength();
                                if (nearestDistance < 0 || distance < nearestDistance) {
                                    nearestDistance = distance;
                                    nearest = plasma::Vector<2, int>(x, y);
                                }
                            }
                        }
                    }
                    if (nearestDistance >= 0) {
                        {
                            ZoneLockPriority urgent; // 2.2.14
                            m_world.enterZones();
                            m_worldMap.loadZone(nearest[0], nearest[1]);
                            m_world.leaveZones();
                        }
                        flushSurveyWrites(m_worldMap); // 2.2.15: the tile's write, off the zone lock
                    }
                }
                // The shape of the local land, a few samples per pass (LandShape.inl).
                m_worldMap.surveyLandShape();
            }
            std::uint64_t now = session_clock::milliseconds();
            if (now - lastUnload > 1000) {
                lastUnload = now;
                m_worldMap.cleanUp(centre[0], centre[1]);
            }
            LeaveCriticalSection(&m_mapUpdateLock);
            Sleep(MapThreadSleep);
        }
    });
    SetThreadPriority(m_mapThread, THREAD_PRIORITY_BELOW_NORMAL);
    m_zoneGenerationRunning = true;
    // The zone thread: generates the nearest missing zone within 3 zones of a requested one (and
    // within 3 zones of the camera), and once a second (at once when the world changed) unloads the
    // zones, regions and records far from every request; after a world change it sets the world up
    // again, adds it to the saved worlds and places the player.
    m_zoneGenerationThread = StartThread([this]() {
        std::uint64_t lastCleanup = session_clock::milliseconds();
        unsigned streetTurn=0;
        // The unload sweep visits only the region box that can hold loaded regions: the regions
        // found loaded last time plus three regions around every request, and the whole
        // 1024 x 1024 table after a world change and every 30 s (regions loaded elsewhere).
        int sweepX0=0,sweepY0=0,sweepX1=0x3ff,sweepY1=0x3ff,fullSweepAt=0;
        while (m_zoneGenerationRunning) {
            bool generatedThisPass = false; // 2.2.222: a busy pass goes straight on to the next zone
            EnterCriticalSection(&m_streamingLock);
            bool worldChanged = worldChangePending();
            plasma::Vector<2, int> origin = m_chunkOrigin;
            plasma::Vector<2, int> camera = m_cameraBlock;
            const auto street=m_streamStreet;
            std::list<plasma::Vector<2, int>> requests = m_playerZones;
            LeaveCriticalSection(&m_streamingLock);
            m_world.wantedZones(requests); // 2.2.17: a Scar passage's destination stays loaded while wanted
            if(!worldChanged)wollay::restreamDeepScars(m_world);
            if (worldChanged) {
                EnterCriticalSection(&m_chunkUpdateLock);
                for (int x = origin[0]; x < origin[0] + m_viewDistance; x++) {
                    for (int y = origin[1]; y < origin[1] + m_viewDistance; y++) {
                        if (x >= 0 && y >= 0 && x < ChunksPerWorld && y < ChunksPerWorld)
                            m_chunks[(y % m_viewDistance) * m_viewDistance + x % m_viewDistance].reset();
                    }
                }
                LeaveCriticalSection(&m_chunkUpdateLock);
            } else {
                bool found = false;
                // 2.2.9: zones are generated as far as the render distance's terrain reach plus half a
                // zone's diagonal (182 blocks), so the chunks out to that reach can mesh; it was 3 zones
                // (768 blocks to a zone's centre, ~590 blocks of sure cover) for every setting.
                const int zoneReach = (int)menu_backdrop::reach(meshReach(m_options.renderDistance)) + 182; // 2.2.10: menu set
                const int zoneBox = (zoneReach + BlocksPerZone - 1) / BlocksPerZone;
                const int zoneReachSquared = zoneReach * zoneReach;
                int nearestDistance = zoneReachSquared;
                int bestPriority=-1;
                plasma::Vector<2, int> nearest;
                // 2.2.17 (freezes): a zone the host's frame is waiting for (a Scar lift's destination) is made
                // first; before, the frame generated it itself (WollayScar.cpp landing).
                const bool wanted = m_world.takeWantedZone(nearest);
                if (wanted) found = true;
                for (std::list<plasma::Vector<2, int>>::iterator it = requests.begin(); !wanted && it != requests.end(); it++) {
                    plasma::Vector<2, int> zone = *it;
                    int minX = zone[0] - zoneBox;
                    int maxX = zone[0] + zoneBox;
                    int minY = zone[1] - zoneBox;
                    int maxY = zone[1] + zoneBox;
                    if (minX < 0)
                        minX = 0;
                    if (maxX >= ZonesPerWorld)
                        maxX = ZonesPerWorld - 1;
                    if (minY < 0)
                        minY = 0;
                    if (maxY >= ZonesPerWorld)
                        maxY = ZonesPerWorld - 1;
                    for (int x = minX; x <= maxX; x++) {
                        for (int y = minY; y <= maxY; y++) {
                            int distance = (camera - plasma::Vector<2, int>(x * BlocksPerZone + BlocksPerZone / 2,
                                                                            y * BlocksPerZone + BlocksPerZone / 2))
                                               .squaredLength();
                            const bool onStreet=streetTurn && street.sight &&
                                street.covers(x*BlocksPerZone+BlocksPerZone/2,y*BlocksPerZone+BlocksPerZone/2,
                                              BlocksPerZone/2+BlocksPerChunk);
                            // Stay within the original request set and three-zone cap.
                            // A close camera zone always wins over a remote request.
                            const bool cameraZone=x==camera[0]/BlocksPerZone && y==camera[1]/BlocksPerZone;
                            const int priority=street.sight && cameraZone ? 2 : onStreet ? 1 : 0;
                            if (distance<zoneReachSquared && (priority>bestPriority ||
                                (priority==bestPriority && distance<nearestDistance)) && !m_world.zone(x,y)) {
                                bestPriority=priority;
                                nearest = plasma::Vector<2, int>(x, y);
                                nearestDistance = distance;
                                found = true;
                            }
                        }
                    }
                }
                const bool needCameraZone=found && nearest[0]==camera[0]/BlocksPerZone && nearest[1]==camera[1]/BlocksPerZone;
                const bool deepened=!wanted && !needCameraZone && town_depths::serviceNearbyDepths(m_world);
                if (found && !deepened) {
                    streetTurn=street.sight?(streetTurn+1)%4:0;
                    const long long generationBegan=::cube::nova_perf::active()?::cube::nova_perf::now():0;
                    {
                        NOVA_SCOPE(ZoneGen);
                        m_world.generateZone(nearest[0], nearest[1]);
                    }
                    generatedThisPass = true;
                    if (generationBegan)
                        ::cube::nova_perf::zoneGenerated(nearest[0],nearest[1],::cube::nova_perf::now()-generationBegan);
                    m_worldMap.enterZones();
                    ZoneTile *tile = m_worldMap.getZoneTile(nearest[0], nearest[1]);
                    if (tile)
                        tile->m_needsRebuild = true;
                    // A living tile's border walls reach down to the neighbouring zone's ground
                    // (surveyZone), so the side neighbours built before this zone existed are
                    // rebuilt against it; otherwise a slit of empty map stays between them.
                    if (m_world.m_livingGeography)
                        for (const auto &side : {plasma::Vector<2, int>(1, 0), plasma::Vector<2, int>(-1, 0),
                                                 plasma::Vector<2, int>(0, 1), plasma::Vector<2, int>(0, -1)}) {
                            ZoneTile *beside = m_worldMap.getZoneTile(nearest[0] + side[0], nearest[1] + side[1]);
                            if (beside && beside->m_sprite)
                                beside->m_needsRebuild = true;
                        }
                    m_worldMap.leaveZones();
                    EnterCriticalSection(&m_streamingLock);
                    LeaveCriticalSection(&m_streamingLock);
                } else if (!deepened) {
                    // With nothing near the traveler left to generate, service the rest of the town.
                    town_depths::serviceDepths(m_world);
                }
                // 2.2.17 (freezes): the surveys the frame asked for (a town's rumour places, great
                // falls sites), one town a pass, here instead of on the frame.
                rumors::service(m_world);
            }
            std::uint64_t now = session_clock::milliseconds();
            if (worldChanged || now - lastCleanup > 1000) {
                NOVA_SPAN(ZoneCleanup);
                lastCleanup = now;
                if (worldChanged || now - fullSweepAt > 30000) {
                    fullSweepAt = now;
                    sweepX0 = sweepY0 = 0;
                    sweepX1 = sweepY1 = 0x3ff;
                }
                int liveX0 = 0x400, liveY0 = 0x400, liveX1 = -1, liveY1 = -1;
                for (int x = sweepX0; x <= sweepX1; x++) {
                    for (int y = sweepY0; y <= sweepY1; y++) {
                        Region *region = m_world.getRegion(x, y);
                        if (!region)
                            continue;
                        // Zones farther than the generation box plus one zone from every request
                        // (2.2.9: 4 zones before, at the old 3-zone box).
                        const int keepZones = ((int)meshReach(m_options.renderDistance) + 182 + BlocksPerZone - 1) /
                                              BlocksPerZone + 1;
                        for (int i = 0; i < 64; i++) {
                            for (int j = 0; j < 64; j++) {
                                Zone *zone = region->m_zones[i][j];
                                if (!zone)
                                    continue;
                                bool keep = false;
                                if (!worldChanged) {
                                    for (std::list<plasma::Vector<2, int>>::iterator it = requests.begin();
                                         it != requests.end(); it++) {
                                        if ((zone->m_position - *it).squaredLength() < keepZones * keepZones) {
                                            keep = true;
                                            break;
                                        }
                                    }
                                }
                                if (!keep)
                                    m_world.removeZone(zone->m_position[0], zone->m_position[1]);
                            }
                        }
                        // The region farther than 2 regions, its record farther than 4, from every request.
                        bool keep = false;
                        if (!worldChanged) {
                            for (std::list<plasma::Vector<2, int>>::iterator it = requests.begin();
                                 it != requests.end(); it++) {
                                if (abs(x - (*it)[0] / ZonesPerRegion) <= 2 &&
                                    abs(y - (*it)[1] / ZonesPerRegion) <= 2) {
                                    keep = true;
                                    break;
                                }
                            }
                        }
                        if (!keep)
                            m_world.removeRegion(x, y);
                        keep = false;
                        if (!worldChanged) {
                            for (std::list<plasma::Vector<2, int>>::iterator it = requests.begin();
                                 it != requests.end(); it++) {
                                if (abs(x - (*it)[0] / ZonesPerRegion) <= 4 &&
                                    abs(y - (*it)[1] / ZonesPerRegion) <= 4) {
                                    keep = true;
                                    break;
                                }
                            }
                        }
                        if (!keep)
                            m_world.removeRecord(x, y);
                        if (m_world.getRegion(x, y)) {
                            liveX0 = (std::min)(liveX0, x); liveX1 = (std::max)(liveX1, x);
                            liveY0 = (std::min)(liveY0, y); liveY1 = (std::max)(liveY1, y);
                        }
                    }
                }
                for (const auto &request : requests) {
                    const int rx = request[0] / ZonesPerRegion, ry = request[1] / ZonesPerRegion;
                    liveX0 = (std::min)(liveX0, rx - 3); liveX1 = (std::max)(liveX1, rx + 3);
                    liveY0 = (std::min)(liveY0, ry - 3); liveY1 = (std::max)(liveY1, ry + 3);
                }
                if (liveX1 < 0 || worldChanged) {
                    sweepX0 = sweepY0 = 0;
                    sweepX1 = sweepY1 = 0x3ff;
                } else {
                    sweepX0 = (std::max)(0, liveX0); sweepX1 = (std::min)(0x3ff, liveX1);
                    sweepY0 = (std::max)(0, liveY0); sweepY1 = (std::min)(0x3ff, liveY1);
                }
                NOVA_SPAN_END(ZoneCleanup);
                if (worldChanged) {
                    NOVA_SCOPE(WorldSetup);
                    // The map worker also acquires this lock before world zones. Finish its old
                    // chart reads and cleanup before replacing the owner or closing the database.
                    EnterCriticalSection(&m_mapUpdateLock);
                    m_world.enterRegions();
                    m_world.enterZones();
                    // Patch 743: a save opened to play alone is marked while it is open, so the PC's own
                    // NovaServer console does not open the same save beside the game (DedicatedWorld.h).
                    const HANDLE aloneMark = dedicated::claim(m_requestedLayout==LayoutSource::LocalSave ? m_worldName : std::string());
                    m_world.setup(m_seed, m_worldName, m_requestedLayout, m_requestedTownDepths);
                    dedicated::settle(aloneMark);
                    menu_backdrop::live().store(menu_backdrop::active(m_world));
                    if (m_requestedLayout!=LayoutSource::LocalSave) m_world.m_archivalStories=m_requestedArchival;
                    // 2.2.20: a guest plays at the host's difficulty (a local save read its own in setup).
                    if (m_requestedLayout!=LayoutSource::LocalSave) difficulty::set(m_requestedDifficulty);
                    if (livingHost(m_requestedLayout) || m_requestedLayout==LayoutSource::CompactHost) {
                        m_world.m_arrivalPosition = m_requestedArrival;
                        m_world.m_obstructedLegacyRoad = m_requestedLegacyRoad;
                    }
                    else
                        m_world.prepareArrival();
                    m_refreshTownDepths.store(false);
                    if (m_player) {
                        m_player->m_legacyKnown=false; m_player->m_legacyPhase=legacy::Regular; m_player->m_legacyMemories=0;
                        m_player->m_countryVisit.reset();
                        m_player->m_legacySeal={}; m_player->m_legacyIndex=-1; m_player->m_legacySync=-1; m_player->m_legacyCarrier=0;
                    }
                    auto &traveler=*m_player->m_playerData;
                    auto &body=m_player->m_entityData;
                    const auto worldKey=std::make_pair(m_seed,m_worldName);
                    const auto saved=traveler.worldPositions.find(worldKey);
                    bool oldSlot=false;
                    std::string owner=m_worldName.empty() ? std::string{} : chartTraveler(&oldSlot);
                    const auto endpoint=m_requestedLayout==LayoutSource::LocalSave ? std::string{} : m_chartEndpoint;
                    m_cameraBookmarkKey=owner.empty()?std::string{}:"nova/camera/v1/"+owner+"/"+
                        std::to_string(m_seed)+"/"+std::to_string(endpoint.size())+"/"+endpoint+"/"+m_worldName;
                    m_worldMap.open(owner,endpoint,oldSlot && saved!=traveler.worldPositions.end());
                    if (!m_worldName.empty()) {
                        // Select the world among the saved ones, or save it as a new one.
                        m_selectedWorld = -1;
                        for (int i = 0; i < (int)m_worlds.size(); i++) {
                            if (m_worlds[i]->m_name == m_worldName && m_worlds[i]->m_seed == m_seed) {
                                m_selectedWorld = i;
                                break;
                            }
                        }
                        if (m_selectedWorld < 0) {
                            WorldInfo *world = new WorldInfo;
                            world->m_seed = m_seed;
                            world->m_name = m_worldName;
                            world->m_difficulty = difficulty::level(); // 2.2.20: the save's own
                            if (!addWorldInfo(world)) delete world;
                            updateWorldList();
                        }
                    }
                    // The player starts where it left this world, or at the spawn point.
                    bool arrival=saved==traveler.worldPositions.end();
                    const bool legacyStreet=!m_worldName.empty() && m_world.m_compactSettlements &&
                        !m_world.m_livingGeography && m_world.m_obstructedLegacyRoad>=0;
                    if (!arrival && !traveler.repairedLegacyArrivals.count(worldKey) &&
                        m_world.atObstructedLegacyLaunch(saved->second,body.appearance.size[2])) {
                        arrival=true;
                        traveler.repairedLegacyArrivals.insert(worldKey);
                    }
                    if(arrival && !m_worldName.empty() && m_world.m_arrivalPosition[2].raw==Fixed(World::NoOutdoorArrival).raw) {
                        // A wholly flooded or demolished launch can fail the bounded survey.
                        // Keep the traveler off the unverified anchor and out of autosaves.
                        m_arrivalUnavailable.store(1);
                        m_world.leaveZones();m_world.leaveRegions();
                        LeaveCriticalSection(&m_mapUpdateLock);
                        continue;
                    }
                    if(m_worldName.empty())m_arrivalUnavailable.store(0);
                    if (arrival) {
                        body.position=m_world.m_arrivalPosition;
                        body.position[2]+=Fixed(body.appearance.size[2]*.5f+.05f);
                        body.origin=body.position;
                        if ((m_world.m_livingGeography || legacyStreet) && !m_worldName.empty()) {
                            // A compact town occupies the center of its scenery record
                            // plus half a zone, including on a connected compact host.
                            const auto rx=int(body.position[0])/BlocksPerSceneryRecord,ry=int(body.position[1])/BlocksPerSceneryRecord;
                            const bool diverted=m_world.m_livingGeography && (std::abs(int(body.position[0])-int(m_world.m_spawnPoint[0]))>BlocksPerSceneryRecord/2 ||
                                std::abs(int(body.position[1])-int(m_world.m_spawnPoint[1]))>BlocksPerSceneryRecord/2);
                            if(diverted)m_world.generateRegion(rx/SceneryRecordsPerRegionAxis,ry/SceneryRecordsPerRegionAxis);
                            const auto *arrivalTown=diverted?m_world.getRecord(rx,ry):nullptr;
                            auto townAxis=[&](int axis) {
                                if(arrivalTown && arrivalTown->kind==Region::Record::SceneryCity)return int(arrivalTown->center[axis]);
                                const int anchor=int(m_world.m_spawnPoint[axis]);
                                return legacyStreet ? anchor/BlocksPerSceneryRecord*BlocksPerSceneryRecord+
                                    BlocksPerSceneryRecord/2+BlocksPerZone/2 : anchor;
                            };
                            const int dx=townAxis(0)-int(body.position[0]);
                            const int dy=townAxis(1)-int(body.position[1]);
                            m_arrivalCameraYaw=std::abs(dx)>std::abs(dy) ? (dx>0?90:270) : (dy>0?180:0);
                            body.rotation[2]=float((m_arrivalCameraYaw+180)%360);
                            if (saved==traveler.worldPositions.end() && m_world.m_livingGeography) {
                                m_firstStreet=stream_sight::Street::from(int(body.position[0]),int(body.position[1]),dx,dy);
                                m_streetReadySince=0;
                                m_streetCameraCovered=false;
                                m_streetReleaseReason=0;
                            }
                        }
                        if (saved!=traveler.worldPositions.end()) saved->second=body.position;
                    } else {
                        body.position=saved->second;
                        if (m_requestedLayout==LayoutSource::LocalSave &&
                            (wollay::restoreAbsoluteScar(m_world,m_charactersDatabase,m_selectedCharacter,body.position) ||
                             wollay::restoreFloodedScarStatue(m_world,m_charactersDatabase,m_selectedCharacter,body.position))) {
                            saved->second=body.position;
                            body.origin=body.position;
                        }
                        if (m_world.m_livingGeography && !m_worldName.empty()) {
                            m_arrivalCameraYaw=(int(body.rotation[2])+540)%360;
                            m_returnCamera=true;
                        }
                    }
                    if (m_worldName.empty() && m_requestedLayout == LayoutSource::LocalSave) {
                        // The menu world: the character stands on the lookout (MenuBackdrop.h),
                        // turned toward the plateau where the creation camera stands.
                        body.position = menu_backdrop::lookout(m_world, body.appearance.size[2]);
                        body.origin = body.position;
                        body.rotation[2] = menu_backdrop::faceYaw(m_world);
                    }
                    m_player->m_drawnPosition = m_player->m_entityData.position;
                    m_player->m_entityData.velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                    m_world.leaveZones();
                    m_world.leaveRegions();
                    LeaveCriticalSection(&m_mapUpdateLock);
                }
            }
            // 2.2.222: the 20 ms rest is for an idle pass; while zones are missing the thread only yields.
            Sleep(generatedThisPass ? 1 : ZoneThreadSleep);
        }
    });

    // The player's inventory has four tabs of 50 slots (the first keeps a larger size).
    m_player->m_inventory.m_inventoryTabs.resize(InventoryTabCount);
    if (m_player->m_inventory.m_inventoryTabs[InventoryTabEquipment].size() < 50)
        m_player->m_inventory.m_inventoryTabs[InventoryTabEquipment].resize(50);
    m_player->m_inventory.m_inventoryTabs[InventoryTabGeneral].resize(50);
    m_player->m_inventory.m_inventoryTabs[InventoryTabMaterials].resize(50);
    m_player->m_inventory.m_inventoryTabs[InventoryTabPets].resize(50);
    if (m_player->m_inventory.m_inventoryTabs[InventoryTabQuest].size() < 50)
        m_player->m_inventory.m_inventoryTabs[InventoryTabQuest].resize(50);
    quest_tab::gather(m_player->m_inventory);

    // The night sky: 3000 stars on the upper half sphere of radius 100, each with a size (0.01 to
    // 0.11), one in ten twice as large.
    m_stars.resize(3000);
    for (int i = 0; i < (int)m_stars.size(); i++) {
        float yaw = rand() * 6.283185307179586 / RAND_MAX;
        float pitch = rand() * 1.5707963267948966 / RAND_MAX;
        float horizontal = cos(pitch) * 100.0f;
        m_stars[i] = plasma::Vector<4, float>(cos(yaw) * horizontal, sin(yaw) * horizontal, sin(pitch) * 100.0f,
                                              rand() * 0.1f / RAND_MAX + 0.01f);
        if (rand() % 10 == 0)
            m_stars[i][3] *= 2.0f;
    }

    // The trade, crafting and inventory tab icons.
    plasma::Texture *buyIcon = loadTexture(directory + "buy.png", database);
    buyIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                             plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                             plasma::TEXTURE_WRAP_REPEAT));
    plasma::Texture *buyBackIcon = loadTexture(directory + "buy-back.png", database);
    buyBackIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                 plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                 plasma::TEXTURE_WRAP_REPEAT));
    m_craftHeavyArmorIcon = loadTexture(directory + "craft-heavy-armor.png", database);
    m_craftHeavyArmorIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                           plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                           plasma::TEXTURE_WRAP_REPEAT));
    m_craftMediumArmorIcon = loadTexture(directory + "craft-medium-armor.png", database);
    m_craftMediumArmorIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                            plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                            plasma::TEXTURE_WRAP_REPEAT));
    m_craftRogueArmorIcon = loadTexture(directory + "craft-rogue-armor.png", database);
    m_craftRogueArmorIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                           plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                           plasma::TEXTURE_WRAP_REPEAT));
    m_craftLightArmorIcon = loadTexture(directory + "craft-light-armor.png", database);
    m_craftLightArmorIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                           plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                           plasma::TEXTURE_WRAP_REPEAT));
    m_craftMeleeWeaponsIcon = loadTexture(directory + "craft-melee-weapons.png", database);
    m_craftMeleeWeaponsIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                             plasma::TEXTURE_FILTER_NEAREST,
                                                             plasma::TEXTURE_WRAP_REPEAT, plasma::TEXTURE_WRAP_REPEAT));
    m_craftRogueWeaponsIcon = loadTexture(directory + "craft-rogue-weapons.png", database);
    m_craftRogueWeaponsIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                             plasma::TEXTURE_FILTER_NEAREST,
                                                             plasma::TEXTURE_WRAP_REPEAT, plasma::TEXTURE_WRAP_REPEAT));
    m_craftRangedWeaponsIcon = loadTexture(directory + "craft-ranged-weapons.png", database);
    m_craftRangedWeaponsIcon->setFormat(
        plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_FILTER_NEAREST,
                              plasma::TEXTURE_WRAP_REPEAT, plasma::TEXTURE_WRAP_REPEAT));
    m_craftMagicWeaponsIcon = loadTexture(directory + "craft-magic-weapons.png", database);
    m_craftMagicWeaponsIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                             plasma::TEXTURE_FILTER_NEAREST,
                                                             plasma::TEXTURE_WRAP_REPEAT, plasma::TEXTURE_WRAP_REPEAT));
    m_craftAmuletsIcon = loadTexture(directory + "craft-amulets.png", database);
    m_craftAmuletsIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                        plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                        plasma::TEXTURE_WRAP_REPEAT));
    m_craftCookingIcon = loadTexture(directory + "craft-cooking.png", database);
    m_craftCookingIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                        plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                        plasma::TEXTURE_WRAP_REPEAT));
    m_craftAlchemyIcon = loadTexture(directory + "craft-alchemy.png", database);
    m_craftAlchemyIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                        plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                        plasma::TEXTURE_WRAP_REPEAT));
    m_craftIngredientsIcon = loadTexture(directory + "inventory-ingredients.png", database);
    m_craftIngredientsIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                            plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                            plasma::TEXTURE_WRAP_REPEAT));
    plasma::Texture *equipmentIcon = loadTexture(directory + "inventory-equipment.png", database);
    equipmentIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                   plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                   plasma::TEXTURE_WRAP_REPEAT));
    plasma::Texture *ingredientsIcon = loadTexture(directory + "inventory-ingredients.png", database);
    ingredientsIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                     plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                                     plasma::TEXTURE_WRAP_REPEAT));
    plasma::Texture *itemsIcon = loadTexture(directory + "inventory-items.png", database);
    itemsIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                               plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                               plasma::TEXTURE_WRAP_REPEAT));
    plasma::Texture *petsIcon = loadTexture(directory + "inventory-pets.png", database);
    petsIcon->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                              plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_REPEAT,
                                              plasma::TEXTURE_WRAP_REPEAT));

    // The start menu.
    m_startMenuNode = engine->createNode(0, 0, 0, m_startScreen);
    m_startMenuWidget = new StartMenuWidget(m_engine, m_startMenuNode, this);
    m_startMenuWidget->resizeTo(200.0f, 100.0f, true);

    // The panels: each an instance of the black widget template with its own transformation and
    // display, holding a widget on a node of its own (moved into the panel's widget by the template's
    // Name).
    if (m_blackWidget) {
        // The character sheet.
        plasma::Node *characterPanel = m_blackWidget->instance(m_gameScreen);
        characterPanel->setTransformation(characterPanel->transformation()->clone());
        characterPanel->setDisplay(characterPanel->display()->clone());
        characterPanel->widget()->resizeTo(260.0f, 200.0f, true);
        plasma::Node *characterNode = engine->createNode(0, 0, 0, characterPanel);
        m_characterWidget = new CharacterWidget(m_engine, characterNode, this);
        m_characterWidget->moveTo(0.0f, 0.0f, true);

        // The trade window (a shop's stock and the player's sold items), with the buy and buy-back tabs.
        plasma::Node *tab = m_gameScreen->findNode(L"tab");
        std::list<plasma::Node *> tabs;
        m_tradePanel = m_blackWidget->instance(m_gameScreen);
        m_tradePanel->setTransformation(m_tradePanel->transformation()->clone());
        m_tradePanel->setDisplay(m_tradePanel->display()->clone());
        m_tradePanel->setVisible(false);
        m_tradePanel->widget()->resizeTo(350.0f, 568.0f, true);
        plasma::Node *tradeNode = engine->createNode(0, 0, 0, 0);
        m_tradeWidget = new InventoryWidget(this, InventoryViewVendor, tradeNode, m_wideItemBox, upButton, downButton,
                                            scrollButton, 0);
        m_tradeWidget->m_inventory = &m_tradeInventory;
        m_tradePanel->moveIntoWidget(m_blackWidget->getName(), m_tradeWidget, true);
        tabs.clear();
        plasma::Node *tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = buyIcon->id();
        smoothMeshShape(tabNode->getShape())->updateDrawingTextures();
        tabs.push_back(tabNode);
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = buyBackIcon->id();
        smoothMeshShape(tabNode->getShape())->updateDrawingTextures();
        tabs.push_back(tabNode);
        m_tradeWidget->setTabNodes(tabs);

        // The crafting window (key C); its tabs depend on the class.
        m_craftingNode = m_blackWidget->instance(m_gameScreen);
        m_craftingNode->setTransformation(m_craftingNode->transformation()->clone());
        m_craftingNode->setDisplay(m_craftingNode->display()->clone());
        m_craftingNode->widget()->resizeTo(350.0f, 285.0f, true);
        m_craftingNode->widget()->moveTo(500.0f, 300.0f, true);
        m_craftingNode->setVisible(false);
        plasma::Node *craftingNode = engine->createNode(0, 0, 0, 0);
        m_craftingWidget = new InventoryWidget(this, InventoryViewCrafting, craftingNode, m_wideItemBox, upButton,
                                               downButton, scrollButton, m_itemSelector);
        m_craftingWidget->m_inventory = &m_craftingInventory;
        m_craftingNode->moveIntoWidget(m_blackWidget->getName(), m_craftingWidget, true);
        // The categories stand as a rail on the list's left edge (NovaMenuLayout.h).
        m_craftingWidget->m_verticalTabs = true;
        updateStyle();

        // The blueprint of the selected recipe, with its craft button.
        m_blueprintNode = m_blackWidget->instance(m_gameScreen);
        m_blueprintNode->setTransformation(m_blueprintNode->transformation()->clone());
        m_blueprintNode->setDisplay(m_blueprintNode->display()->clone());
        m_blueprintNode->setVisible(false);
        m_blueprintNode->widget()->resizeTo(350.0f, 330.0f, true);
        m_blueprintNode->widget()->moveTo(920.0f, 300.0f, true);
        plasma::Node *blueprintNode = engine->createNode(0, 0, 0, 0);
        plasma::Node *craftButton = m_gameScreen->findNode(L"craftbutton");
        smoothMeshShape(craftButton->getShape())->m_texture = m_abilityIcons[AbilityTwoHandedSweep]->id();
        smoothMeshShape(craftButton->getShape())->updateDrawingTextures();
        plasma::Node *craftBar = m_gameScreen->findNode(L"craftbar");
        m_blueprintPreview = new BlueprintPreviewWidget(m_engine, blueprintNode, this,
                                                        m_gameScreen->findNode(L"itemshadow"), craftButton, craftBar);
        m_blueprintNode->moveIntoWidget(m_blackWidget->getName(), m_blueprintPreview, true);
        tab->setParent(0);

        // The character creation's style selection.
        m_characterStylePanel = m_blackWidget->instance(m_characterCreationScreen);
        m_characterStylePanel->setTransformation(m_characterStylePanel->transformation()->clone());
        m_characterStylePanel->setDisplay(m_characterStylePanel->display()->clone());
        m_characterStylePanel->widget()->resizeTo(340.0f, 388.0f, true); // 2.2.17: + the Weapon row; 2.2.18: 40 wider for its labels
        plasma::Node *styleNode = engine->createNode(0, 0, 0, 0);
        m_characterStyleWidget = new CharacterStyleWidget(m_engine, styleNode, this, leftButton, rightButton);
        m_characterStylePanel->moveIntoWidget(m_blackWidget->getName(), m_characterStyleWidget, true);

        // The options, with the display's resolutions.
        m_optionsPanel = m_blackWidget->instance(m_gameScreen);
        m_optionsPanel->setTransformation(m_optionsPanel->transformation()->clone());
        m_optionsPanel->setDisplay(m_optionsPanel->display()->clone());
        m_optionsPanel->widget()->resizeTo(460.0f, 470.0f, true);
        m_optionsPanel->setVisible(false);
        plasma::Node *optionsNode = engine->createNode(0, 0, 0, 0);
        m_optionsWidget =
            new OptionsWidget(m_engine, optionsNode, this, leftButton, rightButton, secondaryButtonTemplate);
        m_optionsWidget->m_resolutions = *resolutions;
        m_optionsWidget->setOptions(*options);
        m_optionsPanel->moveIntoWidget(m_blackWidget->getName(), m_optionsWidget, true);

        // The system menu (key O).
        m_systemPanel = m_blackWidget->instance(m_gameScreen);
        m_systemPanel->setTransformation(m_systemPanel->transformation()->clone());
        m_systemPanel->setDisplay(m_systemPanel->display()->clone());
        m_systemPanel->widget()->resizeTo(260.0f, 262.0f, true);
        m_systemPanel->setVisible(false);
        plasma::Node *systemNode = engine->createNode(0, 0, 0, 0);
        m_systemWidget = new SystemWidget(m_engine, systemNode, this);
        m_systemPanel->moveIntoWidget(m_blackWidget->getName(), m_systemWidget, true);

        // The identifier's panel.
        m_enchantPanel = m_blackWidget->instance(m_gameScreen);
        m_enchantPanel->setTransformation(m_enchantPanel->transformation()->clone());
        m_enchantPanel->setDisplay(m_enchantPanel->display()->clone());
        m_enchantPanel->widget()->resizeTo(350.0f, 285.0f, true);
        m_enchantPanel->setVisible(false);
        plasma::Node *enchantNode = engine->createNode(0, 0, 0, 0);
        plasma::Node *itemFrame = m_gameScreen->findNode(L"itemframe");
        m_enchantWidget = new EnchantWidget(m_engine, enchantNode, this, itemFrame);
        m_enchantPanel->moveIntoWidget(m_blackWidget->getName(), m_enchantWidget, true);

        // The adapter's panel.
        m_adaptionPanel = m_blackWidget->instance(m_gameScreen);
        m_adaptionPanel->setTransformation(m_adaptionPanel->transformation()->clone());
        m_adaptionPanel->setDisplay(m_adaptionPanel->display()->clone());
        m_adaptionPanel->widget()->resizeTo(350.0f, 400.0f, true);
        m_adaptionPanel->setVisible(false);
        plasma::Node *adaptionNode = engine->createNode(0, 0, 0, 0);
        plasma::Node *rightArrow = m_gameScreen->findNode(L"rightarrow");
        m_adaptionWidget = new AdaptionWidget(m_engine, adaptionNode, this, itemFrame, rightArrow);
        m_adaptionPanel->moveIntoWidget(m_blackWidget->getName(), m_adaptionWidget, true);

        // The skills (key X).
        m_skillPanel = m_blackWidget->instance(m_gameScreen);
        m_skillPanel->setTransformation(m_skillPanel->transformation()->clone());
        m_skillPanel->setDisplay(m_skillPanel->display()->clone());
        m_skillPanel->widget()->resizeTo(300.0f, 460.0f, true);
        plasma::Node *skillNode = engine->createNode(0, 0, 0, 0);
        m_skillWidget = new SkillWidget(m_engine, skillNode, this);
        m_skillPanel->moveIntoWidget(m_blackWidget->getName(), m_skillWidget, true);
        itemFrame->setParent(0);
        rightArrow->setParent(0);

        // The saved characters ("num" counts the slots).
        // A reader may hold a short shared lock while a new personal page or
        // character save commits. Give that reader a bounded time to finish.
        m_charactersDatabase.open("Save/characters.db",200);
        BytesIO characterCount;
        int characters = 0;
        if (m_charactersDatabase.read("num", characterCount)) {
            characterCount.read(&characters, sizeof(characters));
            for (int i = 0; i < characters; i++) {
                Creature *character = new Creature(0);
                loadCharacter(i, character);
                m_characters.push_back(character);
            }
        }
        // The saved worlds.
        m_worldsDatabase.open("Save/worlds.db");
        BytesIO worldCount;
        int worlds = 0;
        if (m_worldsDatabase.read("num", worldCount)) {
            worldCount.read(&worlds, sizeof(worlds));
            for (int i = 0; i < worlds; i++) {
                WorldInfo *world = new WorldInfo;
                loadWorldInfo(i, world);
                m_worlds.push_back(world);
            }
        }

        // The hovered item's voxel preview.
        m_voxelPanel = m_blackWidget->instance(m_gameScreen);
        m_voxelPanel->setTransformation(m_voxelPanel->transformation()->clone());
        m_voxelPanel->setDisplay(m_voxelPanel->display()->clone());
        m_voxelPanel->setVisible(false);
        m_voxelPanel->widget()->resizeTo(400.0f, 624.0f, true);
        plasma::Node *voxelNode = engine->createNode(0, 0, 0, 0);
        m_voxelWidget = new VoxelWidget(m_engine, voxelNode, this);
        m_voxelPanel->moveIntoWidget(m_blackWidget->getName(), m_voxelWidget, true);

        // The inventory (keys B and I) with its four tabs.
        m_inventoryNode = m_blackWidget->instance(m_gameScreen);
        m_inventoryNode->setTransformation(m_inventoryNode->transformation()->clone());
        m_inventoryNode->setDisplay(m_inventoryNode->display()->clone());
        m_inventoryNode->setVisible(false);
        m_inventoryNode->widget()->resizeTo(400.0f, 285.0f, true);
        plasma::Node *inventoryNode = engine->createNode(0, 0, 0, 0);
        m_inventoryWidget = new InventoryWidget(this, InventoryViewBag, inventoryNode, m_itemBox, upButton, downButton,
                                                scrollButton, 0);
        m_inventoryNode->moveIntoWidget(m_blackWidget->getName(), m_inventoryWidget, true);
        tabs.clear();
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = equipmentIcon->id();
        smoothMeshShape(tabNode->getShape())->updateDrawingTextures();
        tabs.push_back(tabNode);
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = itemsIcon->id();
        smoothMeshShape(tabNode->getShape())->updateDrawingTextures();
        tabs.push_back(tabNode);
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = ingredientsIcon->id();
        smoothMeshShape(tabNode->getShape())->updateDrawingTextures();
        tabs.push_back(tabNode);
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = petsIcon->id();
        smoothMeshShape(tabNode->getShape())->updateDrawingTextures();
        tabs.push_back(tabNode);
        // Patch 733: the quest items tab (QuestItemsTab.h).
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = quest_tab::texture(engine)->id();
        smoothMeshShape(tabNode->getShape())->updateDrawingTextures();
        tabs.push_back(tabNode);
        m_inventoryWidget->setTabNodes(tabs);
    }

    // The skill screen: the two specializations and eleven skills (the even ones of the first seven
    // are main skills).
    m_specializationButtons[SpecializationFirst] = specializationButton->clone(m_gameScreen);
    m_specializationButtons[SpecializationSecond] = specializationButton->clone(m_gameScreen);
    m_engine->deleteNode(specializationButton);
    for (int i = 0; i < SkillCount; i++) {
        if (i == SkillClassAbilityFirst || i == SkillPetTaming || i == SkillClimbing || i == SkillSwimming)
            m_skillButtons.push_back(skillButton->clone(m_gameScreen));
        else
            m_skillButtons.push_back(childSkillButton->clone(m_gameScreen));
    }
    m_engine->deleteNode(skillButton);
    m_engine->deleteNode(childSkillButton);

    // The character list's buttons.
    m_selectCharacterButton = secondaryButtonTemplate->clone(m_characterListScreen);
    m_selectCharacterButton->widget()->resizeTo(200.0f, 30.0f, true);
    m_selectCharacterButton->setText(L"Select");
    m_selectCharacterButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this,
                                               &GameController::onSelectCharacter, true, true);
    m_characterMenuButton = smallButton->clone(m_characterListScreen);
    m_characterMenuButton->widget()->resizeTo(20.0f, 20.0f, true);
    m_characterMenuButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this,
                                             &GameController::onEditCharacter, true, true);
    m_characterMenuButton->setVisible(false);
    m_deleteCharacterButton = button->clone(m_characterListScreen);
    m_deleteCharacterButton->widget()->resizeTo(300.0f, 30.0f, true);
    m_deleteCharacterButton->setText(L"Delete Character");
    m_deleteCharacterButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this,
                                               &GameController::onDeleteCharacter, true, true);
    m_deleteCharacterButton->setVisible(false);
    refreshCharacterList();

    // The world list's buttons.
    m_selectWorldButton = secondaryButtonTemplate->clone(m_worldListScreen);
    m_selectWorldButton->widget()->resizeTo(200.0f, 30.0f, true);
    m_selectWorldButton->setText(L"Select");
    m_selectWorldButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this, &GameController::onSelectWorld,
                                           true, true);
    m_worldMenuButton = smallButton->clone(m_worldListScreen);
    m_worldMenuButton->widget()->resizeTo(20.0f, 20.0f, true);
    m_worldMenuButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this, &GameController::onEditWorld,
                                         true, true);
    m_worldMenuButton->setVisible(false);
    m_deleteWorldButton = button->clone(m_worldListScreen);
    m_deleteWorldButton->widget()->resizeTo(300.0f, 30.0f, true);
    m_deleteWorldButton->setText(L"Delete World");
    m_deleteWorldButton->widget()->connect(plasma::WIDGET_EVENT_POINTER_RELEASED, this, &GameController::onDeleteWorld,
                                           true, true);
    m_deleteWorldButton->setVisible(false);
    updateWorldList();

    // The chat.
    m_chatNode = m_engine->createNode(0, 0, 0, m_gameScreen);
    m_chatWidget = new ChatWidget(m_engine, m_chatNode);
    m_chatWidget->resizeTo(400.0f, 200.0f, true);

    // The equipment slots stand on the character sheet, so they are drawn (and hit) over it.
    for (plasma::Node *box : m_equipmentBoxes)
        box->setParent(box->getParent());
    // The item previews are drawn over the other children of their parents.
    m_equippedPreviewNode->setParent(m_equippedPreviewNode->getParent());
    m_previewNode->setParent(m_previewNode->getParent());
    // Nova's interface skin replaces the look of every gui.plx template and its instances (NovaSkin.h).
    skin::install(*this, {m_blackWidget, m_itemBox, m_wideItemBox, m_itemSelector, button, secondaryButtonTemplate,
                          leftButton, rightButton, upButton, downButton, scrollButton, edit, m_enemyLifeBar,
                          m_friendLifeBar, m_staticLifeBar, m_neutralLifeBar, m_enemyLifeBarSmall, m_friendLifeBarSmall,
                          m_staticLifeBarSmall, m_neutralLifeBarSmall});
    m_engine->initializeWidgets();
    m_engine->root()->initializeWidgets();
    delete database;
}

Chunk::~Chunk()
{
    for (std::list<ChunkBuffer *>::iterator it = chunkBuffers.begin(); it != chunkBuffers.end(); ++it)
        delete *it;
    for (std::list<ChunkBuffer *>::iterator it = newChunkBuffers.begin(); it != newChunkBuffers.end(); ++it)
        delete *it;
    DeleteCriticalSection(&lock);
}

// 2.2.18 (FREEZE K; the hang watch: "GameController::onDoneWorld -> addWorldInfo -> Database::writePair",
// 12.5 s in NtWriteFile on the main thread). The title menus wrote the character and world catalogs on
// the game thread, one commit each (rollback journal created, written and deleted on D:). A small
// commit normally takes milliseconds, but the first write after the drive has been idle (spun down,
// or the new journal file held by a scanner) waited 12.5 s, and the window stopped answering. The
// catalog writes of the menus now run off the game thread: a world's rows go through writeLater
// (addWorldInfo), and creating or deleting a character and deleting a world run as one menu job on a
// worker, the button reading "Creating character..." meanwhile; the menu's list buttons wait for it.
namespace {
struct MenuJob {
    std::future<bool> result;
    std::function<void(bool)> finish;
    bool active = false;
};
MenuJob &menuJob()
{
    static MenuJob job;
    return job;
}
bool menuJobBusy() { return menuJob().active; }
// work runs on a worker; finish(ok) runs later on the game thread (serviceMenuJob, every update).
void startMenuJob(const std::function<bool()> &work, std::function<void(bool)> finish)
{
    auto &job = menuJob();
    try {
        job.result = std::async(std::launch::async, work);
    } catch (...) {
        finish(work()); // no thread could be started: the old synchronous way
        return;
    }
    job.finish = std::move(finish);
    job.active = true;
}
void serviceMenuJob()
{
    auto &job = menuJob();
    if (!job.active || job.result.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) return;
    bool ok = false;
    try { ok = job.result.get(); } catch (...) { ok = false; }
    job.active = false;
    auto finish = std::move(job.finish);
    job.finish = nullptr;
    if (finish) finish(ok);
}
// Shutdown: the write in flight lands before the databases close (its finish is dropped).
void waitMenuJob()
{
    auto &job = menuJob();
    if (!job.active) return;
    try { job.result.wait(); } catch (...) {}
    job.active = false;
    job.finish = nullptr;
}
}

GameController::~GameController()
{
    hosting::session().cancel = true; // a Host game start still loading its world gives up
    waitMenuJob();
    delete m_localServer;
    m_world.enterRegions();
    // Keep the character played in the local world, and save it and the world.
    if (!m_world.getName().empty() && m_selectedCharacter >= 0 && m_selectedCharacter < (int)m_characters.size() &&
        m_loadedCharacterSlot.load()==m_selectedCharacter && !m_characters[m_selectedCharacter]->m_slotUnreadable) {
        m_characters[m_selectedCharacter]->m_entityData = m_player->m_entityData;
        *m_characters[m_selectedCharacter]->m_playerData = *m_player->m_playerData;
        m_characters[m_selectedCharacter]->m_inventory = m_player->m_inventory;
        m_characters[m_selectedCharacter]->m_ridingStamina = m_player->m_ridingStamina;
        m_characters[m_selectedCharacter]->unused119c = m_player->unused119c;
        saveCharacter(m_selectedCharacter,m_characters[m_selectedCharacter]);
    }
    if (!m_world.getName().empty() && m_selectedWorld >= 0 && m_selectedWorld < (int)m_worlds.size() &&
        m_worlds[m_selectedWorld]->m_seed == m_world.getSeed() &&
        m_worlds[m_selectedWorld]->m_name == m_world.getName())
        saveWorldInfo(m_selectedWorld, m_worlds[m_selectedWorld], true);
    m_world.leaveRegions();

    if (m_shadowTexture)
        m_shadowTexture->Release();
    if (m_sunTexture)
        m_sunTexture->Release();

    // Stop the threads and close the connection.
    m_running = false;
    m_connected = false;
    if(m_socket) { nova::detach(m_socket); shutdown(m_socket,SD_BOTH); }
    JoinThread(m_chunkThread);
    JoinThread(m_mapThread);
    JoinThread(m_receiveThread);
    JoinThread(m_sendThread);
    if (m_socket)
        closesocket(m_socket);
    hosting::stop(true); // the server this game started ends with it, and the router's port closes
    m_zoneGenerationRunning = false;
    JoinThread(m_zoneGenerationThread);

    delete[] m_chunks;
    delete m_roadGoddess;
    for (auto *lamp:m_regionLamps) delete lamp;
    delete m_cubeSprite;
    delete m_buildCursorSprite;
    for (std::vector<Creature *>::iterator it = m_characters.begin(); it != m_characters.end(); ++it)
        delete *it;
    waitMenuJob(); // 2.2.18: a menu's catalog write still in flight (FREEZE K)
    for (std::vector<WorldInfo *>::iterator it = m_worlds.begin(); it != m_worlds.end(); ++it)
        delete *it;
    DeleteCriticalSection(&m_charactersLock);
    DeleteCriticalSection(&m_streamingLock);
    DeleteCriticalSection(&m_chunkUpdateLock);
    DeleteCriticalSection(&m_mapUpdateLock);
    DeleteCriticalSection(&m_updateLock2);
}

void GameController::applyOptions(const Options &options)
{
    m_world.enterRegions();
    m_options = options;
    m_audio->setMusicVolume(options.musicVolume * 0.01f, 0.0f);
    m_world.leaveRegions();
    saveOptionsLater(options); // 2.2.18 (FREEZE K): off the game thread and outside the region lock
}

bool GameController::tryBeginUpdate()
{
    if (!TryEnterCriticalSection(&m_chunkUpdateLock))
        return false;
    if (!TryEnterCriticalSection(&m_mapUpdateLock)) {
        LeaveCriticalSection(&m_chunkUpdateLock);
        return false;
    }
    if (!TryEnterCriticalSection(&m_updateLock2)) {
        LeaveCriticalSection(&m_mapUpdateLock);
        LeaveCriticalSection(&m_chunkUpdateLock);
        return false;
    }
    return true;
}

void GameController::beginUpdate()
{
    EnterCriticalSection(&m_chunkUpdateLock);
    EnterCriticalSection(&m_mapUpdateLock);
    EnterCriticalSection(&m_updateLock2);
}

bool GameController::canMesh(int x, int y)
{
    if (x < 0 || y < 0 || x * BlocksPerChunk >= BlocksPerWorld || y * BlocksPerChunk >= BlocksPerWorld)
        return false;
    int zoneX = x * BlocksPerChunk / BlocksPerZone;
    int zoneY = y * BlocksPerChunk / BlocksPerZone;
    if (!m_world.zone(zoneX, zoneY))
        return false;
    int neighborX = 0;
    int neighborY = 0;
    if (x * BlocksPerChunk % BlocksPerZone == 0)
        neighborX = -1;
    if (y * BlocksPerChunk % BlocksPerZone == 0)
        neighborY = -1;
    if (x * BlocksPerChunk % BlocksPerZone == BlocksPerZone - BlocksPerChunk)
        neighborX = 1;
    if (y * BlocksPerChunk % BlocksPerZone == BlocksPerZone - BlocksPerChunk)
        neighborY = 1;
    if (neighborX || neighborY) {
        x += neighborX;
        y += neighborY;
        if (!m_world.zone(x * 32 / BlocksPerZone, y * 32 / BlocksPerZone))
            return false;
        if (neighborX && neighborY) {
            if (!m_world.zone(x * 32 / BlocksPerZone, zoneY))
                return false;
            if (!m_world.zone(zoneX, y * 32 / BlocksPerZone))
                return false;
        }
    }
    return true;
}

bool GameController::worldChangePending() const
{
    return m_seed != m_world.getSeed() || m_worldName != m_world.getName() ||
           m_requestedLayout != m_world.m_layoutSource || m_refreshTownDepths.load();
}

// Called on the interface thread, before starting peer workers or after joining them.
void GameController::clearChatForEntry()
{
    m_chatMessages.clear();
    m_outgoingChatQueue.clear();
    m_chatWidget->m_messageSections.clear();
    m_chatWidget->m_typeboxText.clear();
    m_chatWidget->m_typeboxCursorPosition = 0;
    m_chatWidget->m_backwardsHighlightLength = 0;
    m_chatWidget->m_typeboxActive = false;
    m_chatWidget->m_changed = true;
}

// Switches the local game to another world: the player remembers it, and every creature but the
// player leaves the world (under both locks).
namespace { namespace fireside { void reset(); } namespace travel_ui { void reset(); } }
void GameController::changeWorld(int seed, const std::string &name, LayoutSource layout,
                                 const std::vector<int> &hostTownDepths,
                                 const plasma::Vector<3,Fixed> &hostArrival, int obstructedLegacyRoad)
{
    if (seed!=m_world.getSeed() || name!=m_world.getName()) { fireside::reset(); travel_ui::reset(); }
    if (layout == LayoutSource::LocalSave) clearChatForEntry();
    clearNearbySpeech();
    m_livingInteractionHint.clear();
    m_pendingRuneZone={-1,-1};
    m_world.enterRegions();
    m_remoteVoxelDeaths.clear();
    m_world.m_projectiles.remove_if([](const BulletPacket &shot){return shot.projectileType==ProjectileBoomerang;});
    m_projectiles.remove_if([](const BulletPacket &shot){return shot.projectileType==ProjectileBoomerang;});
    m_serverUpdates.projectiles.remove_if([](const BulletPacket &shot){return shot.projectileType==ProjectileBoomerang;});
    m_player->m_boomerangFlight=0;
    // 2.2.10: the menu world hands back the clock it found (MenuBackdrop.h holds its own sky).
    if (menu_backdrop::clock().held) {
        m_world.m_day = menu_backdrop::clock().savedDay;
        m_world.m_time = menu_backdrop::clock().savedTime;
        menu_backdrop::clock().held = false;
    }
    m_arrivalCameraYaw=-1;
    escort_choice::close();downed::closeDecision();cottage_card::close();forge_review::close();ware_card::close();reedwake::close();choir::forget();m_oreSurvey={};
    legacy::closeDecision();
    endless_tower::forgetWall();
    m_weatherBeds.stop(m_audio);
    wollay::cookorders::closeOrders();
    supply_view::close(); // patch 733
    arena_view::forget(); // patch 740: no bout, duel or challenge is carried out of a world
    airways::clearRide();
    airways::clearCues();
    foottrail::reset();
    arrivalView={};
    wonder_sky::resetFalls();
    ui_feel::leaveLetters();
    m_returnCamera=false;m_fieldCameraObserved=false;m_cameraBookmarkKey.clear();
    m_firstStreet={};
    m_sceneMeshReady=false;
    m_streetReadySince=0;
    m_visibleTerrainSight=.0001f;
    m_countryView.reset();
    m_previousStreetTarget=0.f;
    m_streetCameraCovered=false;
    m_streetReleaseReason=0;
    EnterCriticalSection(&m_streamingLock);
    m_streamStreet={};
    if (name.empty() && layout == LayoutSource::LocalSave)
        seed = menu_backdrop::seed(); // the menu world: a living showcase world (MenuBackdrop.h)
    m_player->m_playerData->lastWorld = std::make_pair(seed, name);
    m_seed = seed;
    m_worldName = name;
    m_requestedLayout = layout;
    m_requestedArrival = hostArrival;
    m_requestedLegacyRoad = obstructedLegacyRoad;
    if (m_requestedTownDepths != hostTownDepths) {
        m_requestedTownDepths = hostTownDepths;
        m_refreshTownDepths.store(true);
    }
    std::list<std::map<long long, Creature *>::iterator> others;
    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin(); it != m_world.m_creatures.end();
         ++it) {
        if (it->second != m_player)
            others.push_back(it);
    }
    for (std::list<std::map<long long, Creature *>::iterator>::iterator it = others.begin(); it != others.end(); ++it) {
        delete (*it)->second;
        m_world.m_creatures.erase(*it);
    }
    LeaveCriticalSection(&m_streamingLock);
    m_world.leaveRegions();
}

Creature *GameController::closestPet()
{
    Creature *nearest = 0;
    float nearestDistance = PetSearchRadiusSquared;
    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin(); it != m_world.m_creatures.end();
         ++it) {
        Creature *creature = it->second;
        if (creature && creature->m_entityData.hostilityType == HostilityPet) {
            plasma::Vector<3, float> offset(m_player->m_entityData.position - creature->m_entityData.position);
            float distance = offset[1] * offset[1] + offset[0] * offset[0] + offset[2] * offset[2];
            if (distance < nearestDistance) {
                nearest = creature;
                nearestDistance = distance;
            }
        }
    }
    return nearest;
}

GameController::VoxelDeath::VoxelDeath(Creature &creature)
{
    const auto &data=creature.m_entityData;
    auto &rig=creature.m_animationState;
    // Take exactly the last body submitted by this client, once. Actor deletion or ID reuse is safe.
    pose.parts.swap(rig.m_bodyVoxels.parts);
    pose.originX=rig.m_bodyVoxels.originX;
    pose.originY=rig.m_bodyVoxels.originY;
    center=creature.m_drawnPosition;
    center[2]-=Fixed(creature.m_stepOffset);
    position=data.position;
    radius=data.appearance.size[2]*(data.currentAbility==AbilityRidePet?3.f:1.f);
    hiddenHair=(data.appearance.appearanceFlags&(1<<AppearanceFlagSuppressHairDebris))?rig.m_hairSprite:nullptr;
    bomb=data.race==RaceBomb;
    received=GetTickCount();
}

void GameController::retainRemoteVoxelDeath(Creature &creature)
{
    if(!(creature.m_entityData.hp<=0.f) || creature.m_animationState.m_bodyVoxels.parts.empty() ||
       downed::isDowned(creature))return;
    const auto state=legacy::phase(creature);
    if(state==legacy::Wounded || state==legacy::Retired)return;
    // A stalled renderer may see the zero-HP snapshot and subsequent removal between frames.
    // Capture while the receiver still owns a confirmed actor, without drawing on this thread.
    if(m_remoteVoxelDeaths.size()>=32)m_remoteVoxelDeaths.pop_front();
    m_remoteVoxelDeaths.emplace_back(creature);
}

static bool sameLivingSpawn(const Creature::EntityData &previous, const Creature::EntityData &next)
{
    return previous.hp > 0.f && (previous.origin == next.origin ||
           (previous.race == RaceCrow && next.race == RaceCrow &&
            guild::dispatchRaven(previous.questZone[2]) && guild::dispatchRaven(next.questZone[2])));
}

// Connects to a server (a dotted address or a host name) on port 12345: sends PacketHello with the
// protocol version and reads the answer. On PacketWelcome the server sends the player's creature
// id and entity data; the received entity data is not used: the local character's entity data,
// inventory and player data move to a creature with that id, replacing every other creature, and
// every loaded region forgets its missions. Then the receiving and sending threads start. Errors
// are shown on the connect screen.
void GameController::connect(const std::string &address)
{
    adoptCatalogRows(*this); // patch 743: a world NovaServer's console made a moment ago has its row
    server_address::Address destination;
    if(!server_address::parse(address,destination)) {
        m_connectionErrorNode->setText(L"Enter a join code, or a host name or IPv4 address with an optional port.");
        m_connectScreen->setVisible(true);return;
    }
    const auto entered=server_address::display(destination);
    m_serverAddressNode->setText(L"edit",widenString(entered),true);
    bool resolved=false;
    m_socket=server_address::dial(destination,resolved);
    if(m_socket==INVALID_SOCKET) {
        m_socket=0;
        m_connectionErrorNode->setText(resolved?L"No answer from that server.":L"That host name could not be found.");
        m_connectScreen->setVisible(true);return;
    }
    // A socket and an address exist before switching the world into guest mode.
    m_world.m_client=true;

    int packetId = PacketHello;
    if (send(m_socket, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR) {
        m_connectionErrorNode->setText(L"Connection error.");
        closesocket(m_socket);
        m_socket = 0;
        m_world.m_client = false;
        m_connectScreen->setVisible(true);
        return;
    }
    int version = ProtocolVersion;
    if (send(m_socket, (char *)&version, sizeof(version), 0) != sizeof(version) || !nova::sendFingerprint(m_socket)) {
        m_connectionErrorNode->setText(L"Connection error.");
        closesocket(m_socket);
        m_socket = 0;
        m_world.m_client = false;
        m_connectScreen->setVisible(true);
        return;
    }
    if (receiveAll(m_socket, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR) {
        m_connectionErrorNode->setText(L"Connection error.");
        closesocket(m_socket);
        m_socket = 0;
        m_world.m_client = false;
        m_connectScreen->setVisible(true);
        return;
    }

    if (packetId == PacketWelcome) {
        if (receiveAll(m_socket, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR) {
            m_connectionErrorNode->setText(L"Connection error.");
            closesocket(m_socket);
            m_socket = 0;
            m_world.m_client = false;
            return;
        }
        if (packetId != PacketEntityData)
            return;
        long long id = 0;
        if (receiveAll(m_socket, (char *)&id, sizeof(id), 0) == SOCKET_ERROR)
            return;
        Creature::EntityData received;
        if (receiveAll(m_socket, (char *)&received, sizeof(received), 0) == SOCKET_ERROR)
            return;
        if (id >= 0) {
            m_world.enterRegions();
            Creature::EntityData entityData(m_player->m_entityData);
            Inventory inventory(m_player->m_inventory);
            Creature::PlayerData playerData(*m_player->m_playerData);
            float ridingStamina = m_player->m_ridingStamina;
            int unused119c = m_player->unused119c;
            for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin();
                 it != m_world.m_creatures.end(); ++it)
                delete it->second;
            m_world.m_creatures.clear();
            m_player = m_world.creatureByID(id);
            if (!m_player) {
                m_player = new Creature(id);
                m_world.m_creatures[id] = m_player;
            }
            m_player->m_entityData = entityData;
            m_player->m_awaitingField=true;
            m_player->m_inventory = inventory;
            if (!m_player->m_playerData)
                m_player->m_playerData = new Creature::PlayerData();
            *m_player->m_playerData = playerData;
            m_player->m_ridingStamina = ridingStamina;
            m_player->unused119c = unused119c;
            m_player->m_shownLevel = m_player->m_entityData.level;
            m_player->m_shownXp = m_player->m_entityData.xp;
            m_world.setLocalPlayer(m_player);
            // The server keeps the missions: clear them in every loaded region and mark the regions and their
            // zones.
            for (int x = 0; x < 0x400; x++) {
                for (int y = 0; y < 0x400; y++) {
                    Region *region = m_world.getRegion(x, y);
                    if (!region)
                        continue;
                    for (int i = 0; i < 8; i++) {
                        for (int j = 0; j < 8; j++) {
                            region->m_records[i * 8 + j].mission = MissionState();
                            region->m_records[i * 8 + j].monster = MonsterState();
                        }
                    }
                    region->m_needsServerUpdate = true;
                    for (int i = 0; i < 64; i++) {
                        for (int j = 0; j < 64; j++) {
                            Zone *zone = region->m_zones[i][j];
                            if (zone)
                                zone->m_needsServerUpdate = true;
                        }
                    }
                }
            }
            m_world.leaveRegions();
        }
        nova::attach(m_socket,0);
        // Canonical connected IPv4 endpoint makes DNS aliases share a chart, while
        // unrelated hosts offering the same seed stay separate.
        sockaddr_in peer{};int peerSize=sizeof(peer);
        m_chartEndpoint=getpeername(m_socket,reinterpret_cast<sockaddr*>(&peer),&peerSize)==0 && peer.sin_family==AF_INET?
            std::to_string(ntohl(peer.sin_addr.s_addr))+"-"+std::to_string(ntohs(peer.sin_port)):entered;
        // Patch 724: a host's own world keeps the map it has when played alone (WorldMap::open).
        if(m_hostingOwn.load())m_chartEndpoint.clear();
        m_hostSendsZoneReceipts=false;
        m_remoteLayoutReady=false;
        m_remoteClockReady=false;
        m_remoteArrivalPending=true;
        m_fieldPresented.store(false);
        playtest::zoneStream("guest-connected");
        m_remoteConnectionLost.store(false);
        clearChatForEntry();
        m_serverAddress=entered;
        if(!m_hostEntry)server_address::remember(m_charactersDatabase,destination); // a friend's code stays in the box
        m_connected = true;
        m_receiveThread = StartThread([this]() {
            // The entity data of every creature before a full list arrives, and the ids of the creatures
            // updated since the last PacketEntitiesEnd.
            std::map<long long, Creature::EntityData> previous;
            bool receivedMapWorld = false;
            bool disconnected = false;
            std::uint64_t lastTick = 0;
            std::set<long long> updated;
            timeBeginPeriod(1);
            while (m_connected && !disconnected) {
                int packetId = 0;
                if (receiveAll(m_socket, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR)
                    break;
                if (packetId == PacketEntitiesEnd) {
                    // The time between two server ticks.
                    static std::uint64_t tickTime;
                    std::uint64_t now = session_clock::milliseconds();
                    m_world.enterRegions();
                    if (lastTick)
                        tickTime = now - lastTick;
                    m_world.leaveRegions();
                    lastTick = now;
                }
                switch (packetId) {
                case PacketSeed:
                case PacketPolishSeed:
                case PacketReliefSeed:
                case PacketConfluenceSeed:
                case PacketFoldedSeed:
                case PacketTradingSeed:
                case PacketHinterlandSeed:
                case PacketRegionalSeed:
                case PacketLivingSeed:
                case PacketCompactSeed:
                case PacketMarketSeed: {
                    const auto layout = packetId == PacketPolishSeed ? LayoutSource::PolishHost :
                                        packetId == PacketReliefSeed ? LayoutSource::ReliefHost :
                                        packetId == PacketConfluenceSeed ? LayoutSource::ConfluenceHost :
                                        packetId == PacketFoldedSeed ? LayoutSource::FoldedHost :
                                        packetId == PacketTradingSeed ? LayoutSource::TradingHost :
                                        packetId == PacketHinterlandSeed ? LayoutSource::HinterlandHost :
                                        packetId == PacketRegionalSeed ? LayoutSource::RegionalHost :
                                        packetId == PacketLivingSeed ? LayoutSource::LivingHost :
                                        packetId == PacketCompactSeed ? LayoutSource::CompactHost :
                                        packetId == PacketMarketSeed ? LayoutSource::MarketHost : LayoutSource::OriginalNovaHost;
                    // The server's world: loaded under the name online_<seed> unless it is already.
                    int seed = 0;
                    if (receiveAll(m_socket, (char *)&seed, sizeof(seed), 0) == SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    int count = 0;
                    if (receiveAll(m_socket, (char *)&count, sizeof(count), 0) == SOCKET_ERROR ||
                        count < -1 || count > TownRecordCount) { disconnected = true; break; }
                    std::vector<int> depths;
                    if (count < 0) depths.push_back(-1);
                    int previous = -1;
                    while (count > 0) {
                        int batch[256];
                        int n = (std::min)(count, 256);
                        if (receiveAll(m_socket, (char *)batch, n * sizeof(int), 0) == SOCKET_ERROR) {
                            disconnected = true;
                            break;
                        }
                        for (int i = 0; i < n; ++i) {
                            if (batch[i] <= previous || batch[i] >= TownRecordCount) { disconnected = true; break; }
                            previous = batch[i];
                        }
                        if (disconnected) break;
                        depths.insert(depths.end(), batch, batch + n);
                        count -= n;
                    }
                    if (disconnected) break;
                    plasma::Vector<3,Fixed> arrival{Fixed(0),Fixed(0),Fixed(0)};
                    if (livingHost(layout) || layout==LayoutSource::CompactHost) {
                        long long raw[3];
                        if (receiveAll(m_socket, reinterpret_cast<char *>(raw), sizeof(raw), 0) == SOCKET_ERROR) {
                            disconnected = true;
                            break;
                        }
                        for (int k=0;k<3;++k) arrival[k]=Fixed(raw[k]);
                    }
                    int legacyRoad=-1;
                    if (layout==LayoutSource::CompactHost && receiveAll(m_socket,reinterpret_cast<char *>(&legacyRoad),sizeof(legacyRoad),0)==SOCKET_ERROR) {
                        disconnected=true;
                        break;
                    }
                    int archivalStories=1; // The host's archival-story choice (revision 7 only).
                    if (layout==LayoutSource::PolishHost && receiveAll(m_socket,reinterpret_cast<char *>(&archivalStories),sizeof(archivalStories),0)==SOCKET_ERROR) {
                        disconnected=true;
                        break;
                    }
                    m_requestedArchival=archivalStories!=0;
                    // 2.2.20 (protocol 0x4e56000d): the host's world difficulty follows (WorldDifficulty.h).
                    int worldDifficulty=difficulty::Normal;
                    if (layout==LayoutSource::PolishHost && receiveAll(m_socket,reinterpret_cast<char *>(&worldDifficulty),sizeof(worldDifficulty),0)==SOCKET_ERROR) {
                        disconnected=true;
                        break;
                    }
                    m_requestedDifficulty=difficulty::clampLevel(worldDifficulty);
                    std::stringstream name;
                    name << "online_" << seed;
                    std::string worldName = name.str();
                    // Patch 724: the host's own world, opened online from the world list, is the world
                    // they play alone: the same name, so the same place to stand and the same map.
                    if (m_hostingOwn.load() && hosting::session().seed == seed && !hosting::session().world.empty())
                        worldName = hosting::session().world;
                    // Patch 743: the same for the world a NovaServer started on its own holds on this PC
                    // (DedicatedWorld.h), whichever way its address was typed: the code, the LAN or 127.0.0.1.
                    bool heldHere = false;
                    if (!m_hostingOwn.load()) {
                        const dedicated::Held held = dedicated::held();
                        if (held.any && held.seed == seed) {
                            worldName = held.name;
                            heldHere = true;
                        }
                    }
                    m_world.enterRegions();
                    if (heldHere) m_chartEndpoint.clear(); // the map it has when played alone (WorldMap::open)
                    joinedHeldWorld().store(heldHere);
                    bool switchWorld = !receivedMapWorld || seed != m_seed || m_worldName != worldName ||
                                       m_requestedLayout != layout || m_requestedTownDepths != depths;
                    if (!receivedMapWorld) {
                        m_refreshTownDepths.store(true);
                        receivedMapWorld=true;
                    }
                    if (switchWorld) {
                        m_remoteLayoutReady=true;
                        m_remoteClockReady=false;
                        m_remoteArrivalPending=livingHost(layout);
                        changeWorld(seed, worldName, layout, depths, arrival, legacyRoad);
                    }
                    m_world.leaveRegions();
                    if (switchWorld) {
                        m_gameScreen->setVisible(!livingHost(layout));
                        m_characterCreationScreen->setVisible(false);
                        m_characterListScreen->setVisible(false);
                        m_worldListScreen->setVisible(false);
                    }
                    break;
                }
                case PacketEntityData: {
                    // One creature's entity data, compressed.
                    BytesIO data;
                    int size = 0;
                    if (receiveAll(m_socket, (char *)&size, sizeof(size), 0) == SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    if (size <= 0) {
                        disconnected = true;
                        break;
                    }
                    data.m_data.resize(size);
                    if (receiveAll(m_socket, data.data(), size, 0) == SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    if(!data.tryDecompress() || data.size()<int(sizeof(long long))) {disconnected=true;break;}
                    long long id = 0;
                    data.read(&id, sizeof(id));
                    m_world.enterRegions();
                    Creature *creature = m_world.creatureByID(id);
                    bool created = false;
                    if (!creature) {
                        creature = new Creature(id);
                        m_world.m_creatures[id] = creature;
                        created = true;
                    }
                    Creature::EntityData &current = creature->m_entityData;
                    Creature::EntityData entityData(current);
                    m_world.leaveRegions();
                    if (readEntityData(data, entityData) == -1) {
                        disconnected = true;
                        break;
                    }
                    updated.insert(id);
                    m_world.enterRegions();
                    if (creature != m_player) {
                        if (!created && sameLivingSpawn(creature->m_entityData, entityData)) {
                            // Go on drawing it from where it is.
                            creature->m_smoothingTime = RemoteSmoothingTime;
                            creature->m_previousDrawnPosition = creature->m_drawnPosition;
                            creature->m_previousDrawnRotation = creature->m_drawnRotation;
                            creature->m_previousDrawnAim = creature->m_drawnAim;
                        } else {
                            creature->m_smoothingTime = 0;
                            creature->m_inventory.m_inventoryTabs.clear();
                            creature->m_drawnPosition = entityData.position;
                            creature->m_drawnRotation = entityData.rotation;
                            creature->m_previousDrawnPosition = creature->m_drawnPosition;
                            creature->m_previousDrawnRotation = creature->m_drawnRotation;
                        }
                        current = entityData;
                        retainRemoteVoxelDeath(*creature);
                    }
                    m_world.leaveRegions();
                    break;
                }
                case PacketEntitiesEnd: {
                    // Remove the creatures the tick did not update.
                    std::list<std::map<long long, Creature *>::iterator> removed;
                    m_world.enterRegions();
                    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin();
                         it != m_world.m_creatures.end(); ++it) {
                        if (it->second && it->second != m_player && updated.find(it->first) == updated.end())
                            removed.push_back(it);
                    }
                    for (std::list<std::map<long long, Creature *>::iterator>::iterator it = removed.begin();
                         it != removed.end(); ++it) {
                        delete (*it)->second;
                        m_world.m_creatures.erase(*it);
                    }
                    m_world.leaveRegions();
                    updated.clear();
                    break;
                }
                case PacketObjects: {
                    // Every world object (airship) near the player; the others are removed.
                    int count;
                    if (receiveAll(m_socket, (char *)&count, sizeof(count), 0) == SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    if(count<0 || count>hull_snapshot::limit) {
                        disconnected=true;
                        break;
                    }
                    std::vector<Zone::AirshipState> objects(count);
                    if (count && receiveAll(m_socket, reinterpret_cast<char *>(objects.data()), count * sizeof(Zone::AirshipState), 0) ==
                        SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    m_world.enterRegions();
                    for (std::map<long long, Zone::Airship *>::iterator it = m_world.m_airships.begin();
                         it != m_world.m_airships.end(); ++it)
                        it->second->id = 0;
                    for (std::vector<Zone::AirshipState>::iterator it = objects.begin(); it != objects.end(); ++it) {
                        Zone::Airship *object = m_world.m_airships[it->id];
                        if (!object) {
                            object = new Zone::Airship();
                            object->currentPosition=it->position;
                            object->currentRotation=it->rotation;
                            m_world.m_airships[it->id] = object;
                        }
                        *(Zone::AirshipState *)object = *it;
                    }
                    std::list<std::map<long long, Zone::Airship *>::iterator> removed;
                    for (std::map<long long, Zone::Airship *>::iterator it = m_world.m_airships.begin();
                         it != m_world.m_airships.end(); ++it) {
                        if (it->second->id == 0)
                            removed.push_back(it);
                    }
                    for (std::list<std::map<long long, Zone::Airship *>::iterator>::iterator it = removed.begin();
                         it != removed.end(); ++it) {
                        delete (*it)->second;
                        m_world.m_airships.erase(*it);
                    }
                    m_world.leaveRegions();
                    break;
                }
                case PacketEntityList: {
                    // The entity data of every creature the player sees: the others are removed.
                    int count;
                    if (receiveAll(m_socket, (char *)&count, sizeof(count), 0) == SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    m_world.enterRegions();
                    previous.clear();
                    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin();
                         it != m_world.m_creatures.end(); ++it) {
                        if (it->second)
                            previous[it->second->m_id] = it->second->m_entityData;
                    }
                    m_world.leaveRegions();
                    std::set<long long> listed;
                    for (int i = 0; i < count; i++) {
                        long long id = 0;
                        if (receiveAll(m_socket, (char *)&id, sizeof(id), 0) == SOCKET_ERROR ||
                            receiveEntityData(m_socket, previous[id]) == SOCKET_ERROR) {
                            disconnected = true;
                            goto next;
                        }
                        listed.insert(id);
                    }
                    listed.insert(m_player->m_id);
                    {
                        std::list<std::map<long long, Creature *>::iterator> removed;
                        m_world.enterRegions();
                        for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin();
                             it != m_world.m_creatures.end(); ++it) {
                            if (it->second && listed.find(it->first) == listed.end())
                                removed.push_back(it);
                        }
                        for (std::list<std::map<long long, Creature *>::iterator>::iterator it = removed.begin();
                             it != removed.end(); ++it) {
                            delete (*it)->second;
                            m_world.m_creatures.erase(*it);
                        }
                        for (std::set<long long>::iterator it = listed.begin(); it != listed.end(); ++it) {
                            Creature *creature = m_world.creatureByID(*it);
                            bool created = false;
                            if (!creature) {
                                creature = new Creature(*it);
                                m_world.m_creatures[*it] = creature;
                                created = true;
                            }
                            if (creature == m_player)
                                continue;
                            Creature::EntityData &entityData = previous[*it];
                            if (!created && sameLivingSpawn(creature->m_entityData, entityData)) {
                                creature->m_smoothingTime = RemoteSmoothingTime;
                                creature->m_previousDrawnPosition = creature->m_drawnPosition;
                                creature->m_previousDrawnRotation = creature->m_drawnRotation;
                                creature->m_previousDrawnAim = creature->m_drawnAim;
                            } else {
                                creature->m_smoothingTime = 0;
                                creature->m_inventory.m_inventoryTabs.clear();
                                creature->m_drawnPosition = entityData.position;
                                creature->m_drawnRotation = entityData.rotation;
                                creature->m_previousDrawnPosition = creature->m_drawnPosition;
                                creature->m_previousDrawnRotation = creature->m_drawnRotation;
                            }
                            creature->m_entityData = entityData;
                            retainRemoteVoxelDeath(*creature);
                        }
                        m_world.leaveRegions();
                    }
                    break;
                }
                case nova::MessagePacket:
                    disconnected=!nova::receiveMessage(m_socket); break;
                case PacketChat: {
                    ChatMessage message;
                    if (receiveAll(m_socket, (char *)&message.creatureId, sizeof(message.creatureId), 0) ==
                        SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    int length;
                    if (receiveAll(m_socket, (char *)&length, sizeof(length), 0) == SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    if (length <= 0)
                        break;
                    message.text.resize(length);
                    if (receiveAll(m_socket, (char *)&message.text[0], length * 2, 0) == SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    m_world.enterRegions();
                    m_chatMessages.push_back(message);
                    m_world.leaveRegions();
                    break;
                }
                case PacketTime: {
                    int day;
                    int time;
                    if (receiveAll(m_socket, (char *)&day, sizeof(day), 0) == SOCKET_ERROR ||
                        receiveAll(m_socket, (char *)&time, sizeof(time), 0) == SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    m_world.enterRegions();
                    m_world.m_day = day;
                    m_world.m_time = time;
                    m_remoteClockReady=m_remoteLayoutReady && !worldChangePending();
                    m_world.leaveRegions();
                    break;
                }
                case PacketWorldUpdate: {
                    // The tick's events, compressed, added to the updates the game applies.
                    int size = 0;
                    if (receiveAll(m_socket, (char *)&size, sizeof(size), 0) == SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    BytesIO data;
                    if(size<=0){disconnected=true;break;}
                    data.m_data.resize(size);
                    if (receiveAll(m_socket, data.data(), size, 0) == SOCKET_ERROR) {
                        disconnected = true;
                        break;
                    }
                    if(!data.tryDecompress()) {disconnected=true;break;}
                    ServerUpdates updates;
                    readList(data, updates.blocks);
                    readList(data, updates.hits);
                    readList(data, updates.particles);
                    readList(data, updates.sounds);
                    readList(data, updates.projectiles);
                    readList(data, updates.objects);
                    int count = 0;
                    data.read(&count, sizeof(count));
                    for (int i = count; i > 0; i--) {
                        ServerUpdates::ItemListPacket packet;
                        data.read(&packet.zone, sizeof(packet.zone));
                        readList(data, packet.items);
                        updates.items.push_back(packet);
                    }
                    count = 0;
                    data.read(&count, sizeof(count));
                    for (int i = count; i > 0; i--) {
                        ServerUpdates::BuildingListPacket record;
                        data.read(&record.zone, sizeof(record.zone));
                        readList(data, record.buildings);
                        updates.buildings.push_back(record);
                    }
                    readList(data, updates.pickedUpItems);
                    readList(data, updates.kills);
                    readList(data, updates.aggro);
                    readList(data, updates.buffs);
                    readList(data, updates.missions);
                    if (data.size()-data.m_offset>=2*int(sizeof(int))) {
                        int tag=0,events=0;
                        data.read(&tag,sizeof(tag)); data.read(&events,sizeof(events));
                        if (tag==ServerUpdates::ScarPassageTag && events>0 &&
                            events<=(data.size()-data.m_offset)/int(sizeof(ServerUpdates::ScarPassage))) {
                            for(int i=0;i<events;++i) {
                                ServerUpdates::ScarPassage passage{};
                                data.read(&passage,sizeof(passage));
                                updates.scarPassages.push_back(passage);
                            }
                        }
                    }
                    if(data.size()-data.m_offset>=2*int(sizeof(int))) {
                        int tag=0,count=0;
                        data.read(&tag,sizeof(tag)); data.read(&count,sizeof(count));
                        if(tag==ServerUpdates::JourneyTag && count>0 && count<=(data.size()-data.m_offset)/int(sizeof(journey::Cue))) {
                            for(int i=0;i<count;++i) {
                                journey::Cue cue; data.read(&cue,sizeof(cue)); updates.journeyCues.push_back(cue);
                            }
                        }
                    }
                    if(data.size()-data.m_offset>=2*int(sizeof(int))) {
                        int tag=0,count=0;
                        data.read(&tag,sizeof(tag)); data.read(&count,sizeof(count));
                        if(tag==ServerUpdates::RodTag && count>0 && count<=(data.size()-data.m_offset)/int(sizeof(angling::RodCue))) {
                            for(int i=0;i<count;++i) {
                                angling::RodCue cue;
                                data.read(&cue,sizeof(cue));
                                updates.rods.push_back(cue);
                            }
                        }
                    }
                    bool offersZoneReceipts=false;
                    if(data.size()-data.m_offset>=2*int(sizeof(int))) {
                        int tag=0,count=0;data.read(&tag,sizeof(tag));data.read(&count,sizeof(count));
                        if(tag==ServerUpdates::ZoneReceiptTag && count>=0 &&
                           count<=(data.size()-data.m_offset)/int(sizeof(ServerUpdates::ZoneReceipt))) {
                            offersZoneReceipts=true;
                            for(int i=0;i<count;++i) {
                                ServerUpdates::ZoneReceipt r{};data.read(&r,sizeof(r));
                                if(r.x>=0 && r.x<65536 && r.y>=0 && r.y<65536 && r.objects>=0)
                                    updates.zonesReady.push_back(r);
                            }
                        }
                    }
                    m_world.enterRegions();
                    if(offersZoneReceipts && !m_hostSendsZoneReceipts)playtest::zoneStream("guest-host-capability");
                    if(offersZoneReceipts)m_hostSendsZoneReceipts=true;
                    if(playtest::tracingZoneStream())for(const auto &receipt:updates.zonesReady)
                        playtest::zoneStream("guest-received",receipt.x,receipt.y,-1,int(updates.items.size()),receipt.objects,int(updates.objects.size()));
                    m_serverUpdates.zonesReady.splice(m_serverUpdates.zonesReady.end(),updates.zonesReady);
                    m_serverUpdates.rods.splice(m_serverUpdates.rods.end(),updates.rods);
                    m_serverUpdates.scarPassages.splice(m_serverUpdates.scarPassages.end(),updates.scarPassages);
                    m_serverUpdates.journeyCues.splice(m_serverUpdates.journeyCues.end(),updates.journeyCues);
                    m_serverUpdates.blocks.insert(m_serverUpdates.blocks.end(), updates.blocks.begin(),
                                                  updates.blocks.end());
                    m_serverUpdates.hits.insert(m_serverUpdates.hits.end(), updates.hits.begin(), updates.hits.end());
                    m_serverUpdates.particles.insert(m_serverUpdates.particles.end(), updates.particles.begin(),
                                                     updates.particles.end());
                    m_serverUpdates.sounds.insert(m_serverUpdates.sounds.end(), updates.sounds.begin(),
                                                  updates.sounds.end());
                    m_serverUpdates.projectiles.insert(m_serverUpdates.projectiles.end(), updates.projectiles.begin(),
                                                       updates.projectiles.end());
                    m_serverUpdates.items.insert(m_serverUpdates.items.end(), updates.items.begin(),
                                                 updates.items.end());
                    m_serverUpdates.objects.insert(m_serverUpdates.objects.end(), updates.objects.begin(),
                                                   updates.objects.end());
                    m_serverUpdates.buildings.insert(m_serverUpdates.buildings.end(), updates.buildings.begin(),
                                                     updates.buildings.end());
                    m_serverUpdates.pickedUpItems.insert(m_serverUpdates.pickedUpItems.end(),
                                                         updates.pickedUpItems.begin(), updates.pickedUpItems.end());
                    m_serverUpdates.kills.insert(m_serverUpdates.kills.end(), updates.kills.begin(),
                                                 updates.kills.end());
                    m_serverUpdates.aggro.insert(m_serverUpdates.aggro.end(), updates.aggro.begin(),
                                                 updates.aggro.end());
                    m_serverUpdates.buffs.insert(m_serverUpdates.buffs.end(), updates.buffs.begin(),
                                                 updates.buffs.end());
                    m_serverUpdates.missions.insert(m_serverUpdates.missions.end(), updates.missions.begin(),
                                                    updates.missions.end());
                    m_world.leaveRegions();
                    break;
                }
                }
            next:;
            }
            playtest::zoneStream("guest-receive-ended",-1,-1,WSAGetLastError());
            if(m_connected) {
                m_remoteConnectionLost.store(true);
                shutdown(m_socket,SD_BOTH);
            }
            timeEndPeriod(1);
        });
        SetThreadPriority(m_receiveThread, THREAD_PRIORITY_BELOW_NORMAL);
        m_sendThread = StartThread([this]() {
            // Every tick: the player's entity data (all of it at first, then what changed), the typed chat
            // line, the interaction and the queued hits, buffs and projectiles; every second the zones the map
            // needs and drops. At most one tick per 20 ms.
            bool full = true;
            bool fieldAnnounced=false;
            Creature::EntityData sent;
            bool failed = false;
            timeBeginPeriod(1);
            auto zoneTime = session_clock::milliseconds()-1001u;
            while (m_connected && !failed) {
                if (!nova::sendMessages(m_socket)) break;
                int packetId = PacketEntityData;
                BytesIO data;
                m_world.enterRegions();
                std::list<HitPacket> hits(m_hits);
                std::list<BuffPacket> buffs(m_buffs);
                std::list<BulletPacket> projectiles(m_projectiles);
                std::wstring chat;
                if (!m_outgoingChatQueue.empty()) {
                    chat = m_outgoingChatQueue.front();
                    m_outgoingChatQueue.pop_front();
                }
                bool interacting = !m_player->m_interactions.empty();
                Interaction interaction;
                if (interacting) {
                    interaction = m_player->m_interactions.front();
                    m_player->m_interactions.pop_front();
                }
                m_hits.clear();
                m_buffs.clear();
                m_projectiles.clear();
                long long id = m_player->m_id;
                Creature::EntityData entityData(m_player->m_entityData);
                if (full) {
                    entityData.binaryToggles.beltGlass=m_player->m_playerData?belt::bottle(m_player->m_inventory,m_player->m_entityData.level,m_player->m_playerData->quickChoice):0;
                    m_player->m_entityData.binaryToggles.beltGlass=entityData.binaryToggles.beltGlass;
                }
                m_world.leaveRegions();

                data.write(&id, sizeof(id));
                writeEntityData(data, sent, entityData, full);
                data.compress();
                int size = data.size();
                if (send(m_socket,reinterpret_cast<const char*>(&packetId),sizeof(packetId),0)!=sizeof(packetId) ||
                    send(m_socket,reinterpret_cast<const char*>(&size),sizeof(size),0)!=sizeof(size))break;
                for(int offset=0;offset<size;) {
                    const int count=send(m_socket,data.data()+offset,size-offset,0);
                    if(count<=0)goto disconnected;
                    offset+=count;
                }
                full = false;
                sent = entityData;
                if(!fieldAnnounced && m_fieldPresented.load()) {
                    packetId=PacketTravelerReady;
                    if(send(m_socket,reinterpret_cast<const char*>(&packetId),sizeof(packetId),0)!=sizeof(packetId))break;
                    fieldAnnounced=true;
                }
                if (chat.size()) {
                    int length = (int)chat.size();
                    packetId = PacketChat;
                    if (send(m_socket, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR)
                        break;
                    if (send(m_socket, (char *)&length, sizeof(length), 0) == SOCKET_ERROR)
                        break;
                    if (send(m_socket, (char *)chat.c_str(), length * 2, 0) == SOCKET_ERROR)
                        break;
                }
                if (interacting) {
                    packetId = PacketInteraction;
                    if (send(m_socket, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR)
                        break;
                    if (send(m_socket, (char *)&interaction, sizeof(interaction), 0) == SOCKET_ERROR)
                        break;
                }
                for (std::list<HitPacket>::iterator it = hits.begin(); it != hits.end();) {
                    packetId = PacketHit;
                    if (send(m_socket, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR)
                        goto disconnected;
                    if (send(m_socket, (char *)&*it, sizeof(HitPacket), 0) == SOCKET_ERROR)
                        goto disconnected;
                    ++it;
                }
                for (std::list<BuffPacket>::iterator it = buffs.begin(); it != buffs.end(); ++it) {
                    packetId = PacketBuff;
                    if (send(m_socket, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR)
                        goto disconnected;
                    if (send(m_socket, (char *)&*it, sizeof(BuffPacket), 0) == SOCKET_ERROR)
                        goto disconnected;
                }
                for (std::list<BulletPacket>::iterator it = projectiles.begin(); it != projectiles.end(); ++it) {
                    packetId = PacketProjectile;
                    if (send(m_socket, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR)
                        goto disconnected;
                    if (send(m_socket, (char *)&*it, sizeof(BulletPacket), 0) == SOCKET_ERROR)
                        goto disconnected;
                }
                {
                    EnterCriticalSection(&m_streamingLock);
                    std::list<plasma::Vector<2, int>> zoneRequests(m_zoneRequests);
                    std::list<plasma::Vector<2, int>> regionRequests(m_regionRequests);
                    LeaveCriticalSection(&m_streamingLock);
                    std::uint64_t now = session_clock::milliseconds();
                    if (now - zoneTime > 1000u) {
                        zoneTime = now;
                        for (std::list<plasma::Vector<2, int>>::iterator it = zoneRequests.begin();
                             it != zoneRequests.end(); ++it) {
                            playtest::zoneStream("guest-request",(*it)[0],(*it)[1]);
                            int requestId = PacketZoneRequest;
                            if (send(m_socket, (char *)&requestId, sizeof(requestId), 0) == SOCKET_ERROR) {
                                failed = true;
                                break;
                            }
                            if (send(m_socket, (char *)&*it, sizeof(plasma::Vector<2, int>), 0) == SOCKET_ERROR) {
                                failed = true;
                                break;
                            }
                        }
                        for (std::list<plasma::Vector<2, int>>::iterator it = regionRequests.begin();
                             it != regionRequests.end(); ++it) {
                            int requestId = PacketRegionRequest;
                            if (send(m_socket, (char *)&requestId, sizeof(requestId), 0) == SOCKET_ERROR) {
                                failed = true;
                                break;
                            }
                            if (send(m_socket, (char *)&*it, sizeof(plasma::Vector<2, int>), 0) == SOCKET_ERROR) {
                                failed = true;
                                break;
                            }
                        }
                    }
                    static std::uint64_t lastTick;
                    if (now - lastTick < 20)
                        Sleep(DWORD(20 - (now - lastTick)));
                    lastTick = now;
                }
            }
        disconnected:
            if(m_connected) {
                m_remoteConnectionLost.store(true);
                shutdown(m_socket,SD_BOTH);
            }
            timeEndPeriod(1);
        });
        SetThreadPriority(m_sendThread, THREAD_PRIORITY_BELOW_NORMAL);
    } else if (packetId == nova::Mismatch) {
        m_connectionErrorNode->setText(pack_identity::mismatch(nova::packFingerprint(),nova::receivePackHint(m_socket)));
        closesocket(m_socket); m_socket=0; m_world.m_client=false; m_connectScreen->setVisible(true);
    } else if (packetId == PacketServerFull) {
        m_world.enterRegions();
        std::wstringstream text;
        text << L"Error: Server is full." << std::endl;
        m_connectionErrorNode->setText(text.str());
        m_world.leaveRegions();
        closesocket(m_socket);
        m_socket = 0;
        m_world.m_client = false;
        m_connectScreen->setVisible(true);
    } else if (packetId == PacketHello) {
        // The server's version (times 100) follows.
        int serverVersion = 0;
        if (receiveAll(m_socket, (char *)&serverVersion, sizeof(serverVersion), 0) == SOCKET_ERROR) {
            m_connectionErrorNode->setText(L"Connection error.");
            closesocket(m_socket);
            m_socket = 0;
            m_world.m_client = false;
            m_connectScreen->setVisible(true);
            return;
        }
        m_world.enterRegions();
        std::wstringstream text;
        text << L"Error: Server has different version (" << serverVersion * 0.01 << L") than client ("
             << ProtocolVersion * 0.01 << L")" << std::endl;
        m_connectionErrorNode->setText(text.str());
        m_world.leaveRegions();
        closesocket(m_socket);
        m_socket = 0;
        m_world.m_client = false;
        m_connectScreen->setVisible(true);
    } else {
        m_connectionErrorNode->setText(L"Connection error");
        // No world lock is held on a rejected handshake.
        closesocket(m_socket);
        m_socket = 0;
        m_world.m_client = false;
        m_connectScreen->setVisible(true);
    }
}

// Makes the crafting formula's item: removes ingredients from the player's inventory, marks the result as crafted, and sometimes produces one to three extra units of a material.
void GameController::craft()
// The chat's warning is red (RGBA, 0..1).
{
    const int pattern=fieldcraft::itemIndex(m_craftingFormula.result);
    fieldcraft::WorkPoint at;
    const auto learnedRecipe = [&]() {
        const Item &result = m_craftingFormula.result;
        if (m_player->knowsFormula(result)) return true;
        // Some bench patterns scale their output. Rebuild from a learned key and
        // verify the entire displayed recipe, including the bound fish or materials.
        if (!m_player->m_playerData) return false;
        for (const Item &key : m_player->m_playerData->knownFormulas) {
            if (key.category != result.category || key.id != result.id ||
                key.level >= result.level || key.level > m_player->m_entityData.level) continue;
            Formula rebuilt;
            if (m_world.findFormula(key, rebuilt) &&
                wollay::sameRecipe(wollay::recipeForBook(rebuilt), m_craftingFormula)) return true;
        }
        return false;
    };
    if (!learnedRecipe() || !fieldcraft::atWork(m_world,*m_player,m_craftingFormula,&at)) {
        m_craftStreak=0;
        return;
    }
    Item result;
    bool extra=false;
    wollay::CraftResult completed=wollay::completeRecipe(m_world,*m_player,m_craftingFormula,result,extra);
    if (completed==wollay::InventoryFull) {
        m_craftStreak=0;
        playSound(SoundHumanVoice01, m_player->m_entityData.position, 1.0f, 1.0f);
        return;
    }
    if (completed!=wollay::Crafted) { m_craftStreak=0; return; }
    m_craftStreak=(std::min)(8u,m_craftStreak+1);
    skill_tree::practice(*m_player, skill_tree::PracticeCraft, skill_tree::pace::Craft + skill_tree::pace::CraftPer5Levels * float((std::min)(10, (std::max)(0, result.level / 5)))); // 2.2.19: crafting is practice (2.2.20: SkillTreeFx.h pace)
    // 2.2.18: Handy and Master Crafter (the skill book): a craft of something that stacks now and then makes one more.
    if (result.category != ItemCategoryNone && result.isStackable() &&
        (float)rand() / float(RAND_MAX) < std::clamp(skill_tree::fx(*m_player, skill_tree::FxCraftExtra), 0.0f, 0.75f) &&
        wollay::addCraftBonus(*m_player,result)) {
        extra = true;
    }
    if(pattern>=fieldcraft::FirstPattern) {
        const int biome=pattern<fieldcraft::Pairs?(pattern-fieldcraft::FirstPattern)/10:(pattern-fieldcraft::Pairs)/5;
        auto *bench=fieldcraft::benchFor(m_world,*m_player,m_craftingFormula.workstationRequired);
        if(bench) {
            m_player->m_fieldWorkFinishedAt=m_world.getClock();
            m_player->m_fieldWorkFinishedStation=bench->type;
            m_player->m_fieldWorkFinishedPosition=at;
            m_player->m_fieldWorkFinishedItem=result;
        }
        const bool served=m_craftingFormula.workstationRequired==WorkstationCampfire;
        playSound(served?int(field_sound::Ladle):field_sound::Stone+biome,at,.36f,1.f);
    } else {
        // 2.2.222 (polish, sound): Alpha's own craft sound at Alpha's level again for the benches; the
        // workshop one-shots (iron, cooper, linen) were hissy (most of their energy above 4 kHz) and
        // repeated every third of a second on a craft streak. Water and the campfire keep their own.
        int sound=SoundCraft;
        float volume=1.f;
        switch(m_craftingFormula.workstationRequired) {
        case WorkstationCampfire:sound=field_sound::Ladle;volume=.46f;break;
        default:break;
        }
        playSound(sound,at,volume,1.f);
    }
    if(m_craftingFormula.workstationRequired==WorkstationWater) {
        for(int i=0;i<4;++i) {
            const float angle=i*1.5707963f+.4f;
            Particle drop{};
            drop.type=ParticleLitCube;drop.age=0;drop.lifetime=260+i*20;
            drop.position=at;drop.velocity={.85f*std::cos(angle),.85f*std::sin(angle),2.3f+.2f*i};
            drop.size=.055f;drop.color={.27f,.64f,.88f,.8f};drop.matrix.identity();
            m_particles.push_front(drop);
        }
    }
    if (extra)
        playSound(SoundCraftProc,at,1.f,1.f); // 2.2.222: Alpha's level
    m_inventoryWidget->updateRows();
    m_inventoryWidget->updateScrollButton();
    updateFormulas();
}

// Breaks a sprite, placed by matrix, into particles of the given type (the release's
// Game::createParticles; render calls it for creatures). Every visible voxel with an empty
// neighbour becomes a particle with even odds, flying away from the sprite's centre with a random
// spin, tinted by the material that drew it. The recorded origin owns the sampled pose.
void GameController::createParticles(Sprite *sprite, const plasma::Matrix<float> &matrix, Fixed originX, Fixed originY,
                                     const plasma::Vector<4, float> &color, int particleType)
{
    if (!sprite || !sprite->m_voxels)
        return;
    plasma::Vector<3, float> center =
        matrix *
        (plasma::Vector<3, float>((float)sprite->sizeX(), (float)sprite->sizeY(), (float)sprite->sizeZ()) * 0.5f);
    const plasma::Vector<3, Fixed> centerWorld(Fixed(center[0]) - originX, Fixed(center[1]) - originY, Fixed(center[2]));
    if (m_player && m_world.ceilingBetween(m_player->sightPosition(), centerWorld)) return;
    for (int x = 0; x < sprite->sizeX(); ++x) {
        for (int y = 0; y < sprite->sizeY(); ++y) {
            for (int z = 0; z < sprite->sizeZ(); ++z) {
                plasma::Vector<3, unsigned char> &voxel = sprite->voxel(x, y, z);
                if (sprite->isEmpty(&voxel, false))
                    continue;
                if (!sprite->isEmpty(&sprite->voxel(x - 1, y, z), false) &&
                    !sprite->isEmpty(&sprite->voxel(x + 1, y, z), false) &&
                    !sprite->isEmpty(&sprite->voxel(x, y - 1, z), false) &&
                    !sprite->isEmpty(&sprite->voxel(x, y + 1, z), false) &&
                    !sprite->isEmpty(&sprite->voxel(x, y, z - 1), false) &&
                    !sprite->isEmpty(&sprite->voxel(x, y, z + 1), false))
                    continue;
                if (rand() % 2 != 0)
                    continue;
                Particle particle;
                particle.type = particleType;
                particle.age = -(rand() % VoxelParticleDelay);
                particle.position = matrix * plasma::Vector<3, float>((float)x, (float)y, (float)z);
                plasma::Vector<3, Fixed> centerPosition(center);
                particle.velocity = (particle.position - centerPosition) * Fixed(2.0f);
                particle.rotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                float spinX = (float)rand() / float(RAND_MAX) - 0.5f;
                float spinY = (float)rand() / float(RAND_MAX) - 0.5f;
                float spinZ = (float)rand() / float(RAND_MAX) - 0.5f;
                particle.spin = plasma::Vector<3, float>(spinX, spinY, spinZ) * 100.0f;
                particle.color =
                    plasma::Vector<4, float>(voxel[0] / 255.0f, voxel[1] / 255.0f, voxel[2] / 255.0f, 1.0f) * color;
                particle.size = 1.0f;
                particle.matrix = matrix;
                particle.matrix[12] = 0.0f;
                particle.matrix[13] = 0.0f;
                particle.matrix[14] = 0.0f;
                particle.collidesWithBlocks = true;
                particle.lifetime = VoxelParticleLifetime;
                particle.position[0] -= originX;
                particle.position[1] -= originY;
                particle.startPosition = particle.position;
                // Insert at the front, before the first element.
                m_particles.push_front(particle);
            }
        }
    }
}

void GameController::disconnect(bool interrupted)
{
    if(!m_connected.exchange(false))return;
    if(m_socket)shutdown(m_socket,SD_BOTH);
    JoinThread(m_receiveThread);
    m_receiveThread=nullptr;
    JoinThread(m_sendThread);
    m_sendThread=nullptr;
    if(m_socket) {
        nova::detach(m_socket);closesocket(m_socket);m_socket=0;
    }
    hosting::stop(false); // a host who leaves closes the world to friends (Hosting.h)
    // Patch 724: the host plays on alone in the same world (its own save, below), once the server has
    // finished writing it.
    if (m_hostingOwn.exchange(false)) hosting::awaitServerEnd(16000);
    // Patch 743: the world of a NovaServer still running on this PC stays that server's to write.
    const bool serverKeepsWorld = joinedHeldWorld().exchange(false) && dedicated::holds(m_world.m_seed, m_world.m_name);
    m_hostCodePending = false;
    // Preserve the last real position before changing layout. A half-joined
    // character still belongs to the last successfully visited world.
    if(m_player && (!interrupted || !m_remoteArrivalPending))saveCharacter(m_selectedCharacter,m_player);
    m_remoteConnectionLost.store(false);
    m_world.m_client=false;
    if(m_player)m_player->m_awaitingField=false;
    m_fieldPresented.store(false);
    m_remoteLayoutReady=false;m_remoteClockReady=false;m_remoteArrivalPending=false;
    if(interrupted) {
        // No local physics may run on a disconnected server-only landscape.
        // The same traveler and server address remain selected for rejoining.
        m_gameScreen->setVisible(false);
        m_mapOpen=false;
        m_startScreen->setVisible(false);
        changeWorld(int(GetTickCount64() & 0x7fffffff),"");
        showConnectScreen();
        m_connectionErrorNode->setText(L"Connection lost. Rejoin to return to the saved place.");
    } else if (serverKeepsWorld) {
        changeWorld(int(GetTickCount64() & 0x7fffffff),""); // the menu's own world; the callers show the start screen
    } else {
        changeWorld(m_world.m_seed,m_world.m_name);
    }
}

// Draw each spirit as a unit cube at its voxel in the item's model, colored by material.
void GameController::drawCubes(const Item *item, const plasma::Matrix<float> &model, const plasma::Matrix<float> &view,
                               const plasma::Matrix<float> &projection, const plasma::Vector<4, float> &color,
                               float glow)
{
    if (item->category != ItemCategoryNone) {
        m_shader->setShininess(item->shininess());
        for (int i = 0; i < item->spiritCount; i++) {
            plasma::Matrix<float> matrix = model;
            matrix.translate(plasma::Vector<3, float>(item->spirits[i].position));
            const auto &placed=item->spirits[i];
            auto cubeColor=inlay::set(placed.material,placed.level)?inlay::tint(placed.level,color):
                materialColor(placed.material,color,glow);
            m_shader->setMaterialColor(cubeColor);
            m_shader->setMatrices(matrix, view, projection);
            m_cubeSprite->draw();
        }
        // A smith's temper shows as one to three small gems set into the piece, on both faces at
        // its middle, each in a dark metal setting and lit in the habitat's temper colour with a
        // slow glint (was: thin coloured bands across the model). It reads the existing temper
        // record, so every peer sees the same mark.
        const int temper = smithy::temper(*item);
        Sprite *piece = temper >= 0 ? m_world.m_spriteManager.itemSprite(item) : nullptr;
        if (piece && piece->sizeZ() > 2) {
            static constexpr float tones[smithy::TemperCount][3] = {
                {.98f, .86f, .52f}, {.70f, .74f, .80f}, {.42f, .78f, .90f}, {.52f, .80f, .40f}, {.96f, .48f, .24f},
                {.62f, .52f, .80f}, {.48f, .82f, .56f}, {.78f, .92f, 1.f}, {.94f, .80f, .54f}, {.86f, .74f, .48f},
                {.72f, .58f, .44f}};
            const float glint = 1.f + .22f * std::sin(float(GetTickCount64() % 6283) * .001f);
            const int gems = smithy::grade(*item);
            const float pitch = (std::min)(1.3f, piece->sizeZ() * .16f);
            for (int k = 0; k < gems; ++k) {
                const float z = piece->sizeZ() * .5f + pitch * (k - (gems - 1) * .5f);
                for (int face = 0; face < 2; ++face) {
                    const float y = face ? piece->sizeY() - .25f : -.35f;
                    plasma::Matrix<float> setting = model;
                    setting.translate(piece->sizeX() * .5f - .45f, y, z - .45f);
                    setting.scale(.9f, .6f, .9f);
                    m_shader->setShininess(.6f);
                    m_shader->setMaterialColor({.30f * color[0], .24f * color[1], .14f * color[2], color[3]});
                    m_shader->setMatrices(setting, view, projection);
                    m_cubeSprite->draw();
                    plasma::Matrix<float> gem = model;
                    gem.translate(piece->sizeX() * .5f - .3f, face ? y + .2f : y - .2f, z - .3f);
                    gem.scale(.6f, .6f, .6f);
                    m_shader->setShininess(1.0f);
                    m_shader->setMaterialColor({(std::min)(1.f, tones[temper][0] * 1.15f) * glint * color[0],
                                                (std::min)(1.f, tones[temper][1] * 1.15f) * glint * color[1],
                                                (std::min)(1.f, tones[temper][2] * 1.15f) * glint * color[2], color[3]});
                    m_shader->setMatrices(gem, view, projection);
                    m_cubeSprite->draw();
                }
            }
        }
        m_shader->setShininess(0.0f);
    }
}

// Three cubes per step along vector from position, circling it in the plane across it, each at its
// own speed and in its own colour (inner, middle, outer), turning with the time. A clipped impact
// stops at the first solid block within 20 steps of the vector and sheds an occasional particle in
// the inner colour. The effect's shape is hand-set: the cubes start a tenth of a step ahead, the
// three helices turn at 0.005, 0.004 and 0.006 half-turns per millisecond with a second circle of
// 0.3 times the angle (half the radius for the middle and outer ones), each a hundredth wider than
// the one inside, the cubes 0.1 to 0.3 of the radius in size; a shed particle rises 5 to 10 blocks
// per second, drifts up to 5 sideways and is 0.05 to 0.055 of the scale in size.
void GameController::drawImpact(const plasma::Vector<3, Fixed> &position, const plasma::Vector<3, float> &vector,
                                const plasma::Vector<3, float> &rotation, const plasma::Vector<4, float> &innerColor,
                                const plasma::Vector<4, float> &middleColor, const plasma::Vector<4, float> &outerColor,
                                int time, const plasma::Matrix<float> &view, const plasma::Matrix<float> &projection,
                                float width, float scale, float frequency, int count, bool clipped)
{
    plasma::Vector<3, float> direction = vector;
    float lengthSquared = direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2];
    // Two vectors across the direction, as long as it: the cubes circle in their plane.
    plasma::Vector<3, float> side = plasma::Vector<3, float>(0.0f, 0.0f, 1.0f).cross(direction);
    if (lengthSquared < 0.00001f)
        side = plasma::Vector<3, float>(0.0f, 1.0f, 0.0f).cross(direction);
    side = side.normalized();
    plasma::Vector<3, float> up = side.cross(direction).normalized();
    float length = sqrt(lengthSquared);
    side = side * length;
    up = up * length;

    float distance = 0.0f;
    plasma::Vector<3, Fixed> point = position;
    plasma::Vector<3, float> step = direction * (1.0f / direction.length());
    if (clipped) {
        for (int i = 0; i < 20; i++) {
            if (m_world.getBlock(point[0], point[1], point[2], 0).isSolid())
                break;
            point = point + plasma::Vector<3, Fixed>(step);
            distance += 1.0f;
        }
        direction = vector * distance;
    }

    for (int i = 0; i < count; i++) {
        float progress = ((float)i + 1.0f + (float)(time % count) / (float)count) / (float)count;
        plasma::Vector<3, float> center = plasma::Vector<3, float>(
            plasma::Vector<3, Fixed>(position[0] + m_drawOriginX, position[1] + m_drawOriginY, position[2]) +
            plasma::Vector<3, Fixed>(direction * progress));
        // Now and then a particle where the step passes a multiple of 200 clock units.
        if (clipped && rand() % ImpactParticleChance == 0 &&
            (m_world.getClock() + m_frameMilliseconds + i * 200 / count) / 200 !=
                (m_world.getClock() + i * 200 / count) / 200) {
            Particle particle;
            particle.type = ParticleGlow;
            particle.position = position + plasma::Vector<3, Fixed>(direction * progress);
            // The draws go to z, y, then x.
            float rise = (float)rand() * 5.0f / float(RAND_MAX) + 5.0f;
            float driftY = 5.0f - (float)rand() * 10.0f / float(RAND_MAX);
            float driftX = 5.0f - (float)rand() * 10.0f / float(RAND_MAX);
            particle.velocity = plasma::Vector<3, float>(driftX, driftY, rise);
            particle.color = innerColor;
            particle.size = ((float)rand() * 0.005f / float(RAND_MAX) + 0.05f) * scale;
            m_particles.push_back(particle);
        }

        progress += 0.1f;
        float radius = progress * width;
        double phase = progress * 3.141592653589793;

        float angle = (float)((phase * 2.0 * length - time * 0.005f * 3.141592653589793) * frequency);
        plasma::Vector<3, float> offset = center + side * radius * cosf(angle) + up * radius * sinf(angle);
        offset = offset + (side * radius * cosf(angle * -0.3f) + up * radius * sinf(angle * -0.3f));
        plasma::Matrix<float> model;
        model.identity();
        model.translate(offset);
        model.rotate(rotation[2], plasma::Vector<3, float>(0.0f, 0.0f, 1.0f));
        progress *= length;
        float spin = progress * 360.0f;
        model.rotateX(spin);
        model.rotateY(spin);
        model.rotateZ(progress * -360.0f);
        float size = (cosf(angle * 0.9f) * 0.1f + 0.2f) * (radius + 0.2f) * scale;
        model.scale(size, size, size);
        model.translate(plasma::Vector<3, float>(-0.5f, -0.5f, -0.5f));
        m_shader->setMatrices(model, view, projection);
        m_shader->setMaterialColor(innerColor);
        m_cubeSprite->draw();

        radius *= 1.01f;
        angle = (float)((phase * 3.0 * length - time * 0.004f * 3.141592653589793) * frequency);
        offset = center + side * radius * cosf(angle) + up * radius * sinf(angle);
        offset = side * radius * 0.5f * cosf(angle * 0.3f) + up * radius * 0.5f * sinf(angle * 0.3f) + offset;
        model.identity();
        model.translate(offset);
        model.rotate(rotation[2], plasma::Vector<3, float>(0.0f, 0.0f, 1.0f));
        model.rotateX(progress * 360.0f * 2.0f);
        model.rotateY(progress * 360.0f * 2.0f);
        model.rotateZ(progress * -360.0f * 2.0f);
        size = (cosf(angle * 0.9f) * 0.1f + 0.2f) * (radius + 0.2f) * scale;
        model.scale(size, size, size);
        model.translate(plasma::Vector<3, float>(-0.5f, -0.5f, -0.5f));
        m_shader->setMatrices(model, view, projection);
        m_shader->setMaterialColor(middleColor);
        m_cubeSprite->draw();

        radius *= 1.01f;
        angle = (float)((phase * 3.0 * length - time * 0.006f * 3.141592653589793) * frequency);
        offset = center + side * radius * cosf(angle) + up * radius * sinf(angle);
        offset = side * radius * 0.5f * cosf(angle * 0.3f) + up * radius * 0.5f * sinf(angle * 0.3f) + offset;
        model.identity();
        model.translate(offset);
        model.rotate(rotation[2], plasma::Vector<3, float>(0.0f, 0.0f, 1.0f));
        model.rotateX(progress * 360.0f * 3.0f);
        model.rotateY(progress * 360.0f * 3.0f);
        model.rotateZ(progress * -360.0f * 3.0f);
        size = (cosf(angle * 0.9f) * 0.1f + 0.2f) * (radius + 0.2f) * scale;
        model.scale(size, size, size);
        model.translate(plasma::Vector<3, float>(-0.5f, -0.5f, -0.5f));
        m_shader->setMatrices(model, view, projection);
        m_shader->setMaterialColor(outerColor);
        m_cubeSprite->draw();
    }
}

// As drawSpriteModel, with the model scaled to its largest dimension (a ring is turned to lie
// flat) and the item's spirit cubes drawn over it. An item without a category shows the unknown
// item's sprite.
void GameController::drawItem(float x, float y, const plasma::Vector<3, float> &rotation, float scale, const Item *item,
                              float depth)
{
    if (!item)
        return;
    Sprite *sprite = m_world.m_spriteManager.itemSprite(item);
    if (item->category == ItemCategoryNone)
        sprite = m_world.m_spriteManager.sprite(SpriteUnknown);
    if (!sprite)
        return;
    m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
    m_device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESS);
    int size = std::max(sprite->sizeY(), sprite->sizeX());
    size = std::max(sprite->sizeZ(), size);
    plasma::Matrix<float> model;
    model.identity();
    model.translate(0.0f, 0.0f, 1.0f);
    model.rotateX(rotation[0]);
    model.rotateY(rotation[1]);
    model.rotateZ(rotation[2]);
    if (item->category == ItemCategoryRing) {
        model.rotateX(90.0f);
        model.rotateZ(-90.0f);
    }
    model.scale(scale, scale, scale);
    model.scale(1.0f / (float)size, 1.0f / (float)size, 1.0f / (float)size);
    model.translate((float)sprite->sizeX() * -0.5f, (float)sprite->sizeY() * -0.5f, (float)sprite->sizeZ() * -0.5f);
    plasma::Matrix<float> view;
    view.identity();

    plasma::Matrix<float> projection;
    projection.setPerspective(0.78539819f, -((float)m_windowWidth / (float)m_windowHeight), 0.1f, 1000.0f);
    plasma::Matrix<float> placement;
    placement.identity();
    placement.translate((x - (float)m_windowWidth * 0.5f) / (float)m_windowWidth * 2.0f,
                        (y - (float)m_windowHeight * 0.5f) / (float)m_windowHeight * -2.0f, depth);
    m_shader->applyInterfaceModel();
    m_shader->setMatrices(model, view, placement * projection);
    m_shader->setAlpha(1.0f);
    const float firstLight=m_itemOpenGlint>0 && m_inventoryNode->isVisible()?
        .18f*std::sin(3.14159265f*m_itemOpenGlint/640.f):0.f;
    m_shader->setWhite(firstLight);
    m_shader->setShininess(item->shininess());
    sprite->draw();
    m_shader->setWhite(0.f);
    drawCubes(item, model, view, placement * projection, plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
}

// The model is turned about its centre one unit behind the origin, seen through a 45 degree
// perspective (mirrored in x, depth 0.1..1000) shifted so that it appears at the window position
// (x, y).
void GameController::drawSpriteModel(float x, float y, const plasma::Vector<3, float> &rotation, float scale,
                                     Sprite *sprite, float depth)
{
    if (!sprite)
        return;
    m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
    m_device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESS);
    plasma::Matrix<float> model;
    model.identity();
    model.translate(0.0f, 0.0f, 1.0f);
    model.rotateX(rotation[0]);
    model.rotateY(rotation[1]);
    model.rotateZ(rotation[2]);
    model.scale(scale, scale, scale);
    model.translate((float)sprite->sizeX() * -0.5f, (float)sprite->sizeY() * -0.5f, (float)sprite->sizeZ() * -0.5f);
    plasma::Matrix<float> view;
    view.identity();

    plasma::Matrix<float> projection;
    projection.setPerspective(0.78539819f, -((float)m_windowWidth / (float)m_windowHeight), 0.1f, 1000.0f);
    plasma::Matrix<float> placement;
    placement.identity();
    placement.translate((x - (float)m_windowWidth * 0.5f) / (float)m_windowWidth * 2.0f,
                        (y - (float)m_windowHeight * 0.5f) / (float)m_windowHeight * -2.0f, depth);
    m_shader->applyInterfaceModel();
    m_shader->setMatrices(model, view, placement * projection);
    m_shader->setAlpha(1.0f);
    m_shader->setShininess(0.0f);
    sprite->draw();
}

void GameController::endUpdate()
{
    LeaveCriticalSection(&m_updateLock2);
    LeaveCriticalSection(&m_mapUpdateLock);
    LeaveCriticalSection(&m_chunkUpdateLock);
}

// A new character's equipment and inventory: four empty inventory tabs of 50 slots, the humble
// home-made weapons of its class (StarterKit.h; worn, and for the warrior a cudgel and shield in
// the bag) and five life potions, and no light (2.2.15); then full health and the formulas of
// level 1. 2.2.11: Alpha's iron swords, shield, daggers, fists and longsword, gold bracelets,
// crossbow, wand, gold and silver rings and iron lamp are no longer given (notes2211/starter-gear.md);
// a lamp is sold at every village's general goods counter.
void GameController::equipNewCharacter()
{
    m_player->m_entityData.equipment = Equipment();
    m_player->m_inventory = Inventory();
    m_player->m_inventory.m_inventoryTabs.resize(InventoryTabCount);
    // The first tab only grows.
    if (m_player->m_inventory.m_inventoryTabs[InventoryTabEquipment].size() < 50)
        m_player->m_inventory.m_inventoryTabs[InventoryTabEquipment].resize(50);
    m_player->m_inventory.m_inventoryTabs[InventoryTabGeneral].resize(50);
    m_player->m_inventory.m_inventoryTabs[InventoryTabMaterials].resize(50);
    m_player->m_inventory.m_inventoryTabs[InventoryTabPets].resize(50);
    if (m_player->m_inventory.m_inventoryTabs[InventoryTabQuest].size() < 50)
        m_player->m_inventory.m_inventoryTabs[InventoryTabQuest].resize(50);
    quest_tab::gather(m_player->m_inventory);
    Equipment &worn = m_player->m_entityData.equipment;
    // 2.2.17 (the player: "Each class has all kinds of weapons they can use, but you only let me start with
    // whatever it has"): the creation screen's Weapon row picks one of the class's loadouts
    // (StarterKit.h: every weapon type the class wields, all level 1 and white); it is worn in place
    // of the old fixed kit, and nothing else is packed.
    {
        const starter::Loadout &kit = starter::loadout(m_player->m_entityData.classType);
        if (kit.right >= 0) worn.weaponRight = starter::piece(kit.right);
        if (kit.left >= 0) worn.weaponLeft = starter::piece(kit.left);
    }
    // Alpha's starting kit: no fishing rod. The split-cane rod is bought from a town's
    // tackle keeper (WollayFishing.cpp) or a general goods vendor.
    Item potion;
    potion.category = ItemCategoryConsumable;
    potion.id = ConsumableLifePotion;
    potion.level = 1;
    for (int i = 0; i < 5; i++)
        m_player->m_inventory.add(potion);
    // 2.2.15 (the player): no light at all to start; a lamp is bought at a general goods counter or crafted.
    m_player->m_entityData.hp = m_player->maxHP();
    m_player->m_playerData->knownFormulas.clear();
    recipe_lore::forgetFresh();
    learnFormulas(1);
}

// The text of a region's mission: the dictionary sentence for its kind, with the generated name of
// its leader (@name), its creature and its scenery as variables; the words of the first dialog
// joined with spaces, except before punctuation and after a hyphen.
std::wstring GameController::missionText(Region::Record *record)
{
    std::vector<Dialog> dialogs;
    Speech::Context context;
    context.variables[L"@name"] = m_world.randomName(record->mission.seed, record->mission.race);
    m_world.addCreature(L"creature", record->mission.race, 0, 0, context);
    m_world.addScenery(L"scenery", record, context);
    switch (record->mission.kind) {
    case MissionMonster:
        m_world.m_speech.generateDialogs(L"objective:monster", &context, dialogs);
        break;
    case MissionVillageMonster:
        m_world.m_speech.generateDialogs(L"objective:villagemonster", &context, dialogs);
        break;
    case MissionInvasion:
        m_world.m_speech.generateDialogs(L"objective:invasion", &context, dialogs);
        break;
    case MissionSceneryInvasion:
        m_world.m_speech.generateDialogs(L"objective:sceneryinvasion", &context, dialogs);
        break;
    case MissionVillageInvasion:
        m_world.m_speech.generateDialogs(L"objective:villageinvasion", &context, dialogs);
        break;
    case MissionCaveInvasion:
        m_world.m_speech.generateDialogs(L"objective:caveinvasion", &context, dialogs);
        break;
    case MissionRiverInvasion:
        m_world.m_speech.generateDialogs(L"objective:riverinvasion", &context, dialogs);
        break;
    case MissionRareBoss:
        m_world.m_speech.generateDialogs(L"objective:rareboss", &context, dialogs);
        break;
    case MissionVillageRareBoss:
        m_world.m_speech.generateDialogs(L"objective:villagerareboss", &context, dialogs);
        break;
    case MissionDungeon:
        m_world.m_speech.generateDialogs(L"objective:dungeon", &context, dialogs);
        break;
    case MissionGang:
        m_world.m_speech.generateDialogs(L"objective:gang", &context, dialogs);
        break;
    case MissionGangBoss:
        m_world.m_speech.generateDialogs(L"objective:gangboss", &context, dialogs);
        break;
    }
    bool noSpace = true;
    std::wstringstream stream;
    if (dialogs.begin() != dialogs.end()) {
        for (std::list<Dialog::Phrase>::iterator phrase = dialogs[0].phrases.begin();
             phrase != dialogs[0].phrases.end(); ++phrase) {
            bool punctuation = phrase->text == L"." || phrase->text == L"-" || phrase->text == L"," ||
                               phrase->text == L";" || phrase->text == L"!" || phrase->text == L"?" ||
                               phrase->text == L":";
            if (!noSpace && !punctuation)
                stream << L" ";
            noSpace = phrase->text == L"-";
            stream << phrase->text;
        }
    }
    return stream.str();
}

// The variables of the skill texts ("details:<skill>" etc.) at a level: every skill's figures are
// written whichever skill is shown (skill is not read). Percentages and seconds are rounded to
// hundredths; the ability figures come from the player's own cooldown, strike time, skill bonus
// and mana cost at that level. The skills' tooltips state the coefficients of the abilities'
// formulas (the bonus scales and bases, times 100 for percentages) and their durations in seconds,
// as  text does.
void GameController::getSkillDetails(int skill, int level, Speech::Context *context)
{
    std::wstringstream stream;
    stream << level;
    context->variables[L"@level"] = stream.str();
    stream.str(L"");

    // The passive skills.
    stream << roundHundredth(skillBonus(level) * 50.0f) << "%";
    context->variables[L"@health"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(ridingSpeed(level) * 100.0f) << "%";
    context->variables[L"@ridingspeed"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(climbingSpeed(level) * 100.0f) << "%";
    context->variables[L"@climbingpower"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(hangGlidingSpeed(level) * 100.0f) << "%";
    context->variables[L"@flyingspeed"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(swimmingSpeed(level) * 100.0f) << "%";
    context->variables[L"@swimmingspeed"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(bonusFromLevel(level) * 100.0f) << "%";
    context->variables[L"@boatspeed"] = stream.str();
    stream.str(L"");

    // Warrior: smash (54), cyclone (86), bulwark (101), war frenzy (102).
    stream << roundHundredth(m_player->cooldown(AbilitySmash, level) / 1000.0f);
    context->variables[L"@smashcooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilityCyclone, level) / 1000.0f);
    context->variables[L"@cyclonecooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->strikeTime(AbilityCyclone) / 1000.0f);
    context->variables[L"@cycloneduration"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilityBulwark, level) / 1000.0f);
    context->variables[L"@bulwarkcooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth((m_player->abilitySkillBonus(AbilityBulwark, level) * 0.3f + 0.25f) * 100.0f) << "%";
    context->variables[L"@bulwarkamount"] = stream.str();
    stream.str(L"");
    stream << L"10";
    context->variables[L"@bulwarkduration"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilityWarFrenzy, level) / 1000.0f);
    context->variables[L"@warfrenzycooldown"] = stream.str();
    stream.str(L"");
    stream << L"10";
    context->variables[L"@warfrenzyduration"] = stream.str();
    stream.str(L"");
    stream << roundHundredth((m_player->abilitySkillBonus(AbilityWarFrenzy, level) * 9.0f + 1.0f) * 100.0f) << "%";
    context->variables[L"@warfrenzyamount"] = stream.str();
    stream.str(L"");

    // Ranger: kick (21), retreat (50), aim (99), swiftness (100).
    stream << roundHundredth(m_player->cooldown(AbilityRangerKick, level) / 1000.0f);
    context->variables[L"@rangerkickcooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(skillBonus(level) * 100.0f) << L"%";
    context->variables[L"@rangerkickknockback"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilityRetreat, level) / 1000.0f);
    context->variables[L"@retreatcooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(skillBonus(level) * 100.0f) << L"%";
    context->variables[L"@retreatdistance"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilityAim, level) / 1000.0f);
    context->variables[L"@aimcooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(skillBonus(level) * 100.0f) << L"%";
    context->variables[L"@aimstealth"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilitySwiftness, level) / 1000.0f);
    context->variables[L"@swiftnesscooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(skillBonus(level) * 100.0f) << L"%";
    context->variables[L"@swiftnessamount"] = stream.str();
    stream.str(L"");
    stream << L"10";
    context->variables[L"@swiftnessduration"] = stream.str();
    stream.str(L"");

    // Mage: fire explosion (88), mana shield (103), teleport (49), healing stream (34).
    stream << roundHundredth(m_player->cooldown(AbilityFireExplosion, level) / 1000.0f);
    context->variables[L"@fireexplosioncooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(skillBonus(level) * 100.0f) << L"%";
    context->variables[L"@fireexplosionknockback"] = stream.str();
    stream.str(L"");
    stream << L"30";
    context->variables[L"@manashieldduration"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilityManaShield, level) / 1000.0f);
    context->variables[L"@manashieldcooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->abilitySkillBonus(AbilityManaShield, level) * 100.0f) << L"%";
    context->variables[L"@manashieldpower"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilityTeleport, level) / 1000.0f);
    context->variables[L"@teleportcooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->manaCost(AbilityHealingStream, level) * 100.0f * 8.0f);
    context->variables[L"@healingstreamcost"] = stream.str();
    stream.str(L"");

    // Rogue: intercept (48), shuriken (96), camouflage (97), sneak (79).
    stream << roundHundredth(m_player->cooldown(AbilityIntercept, level) / 1000.0f);
    context->variables[L"@interceptcooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilityShuriken, level) / 1000.0f);
    context->variables[L"@shurikencooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilityCamouflage, level) / 1000.0f);
    context->variables[L"@camouflagecooldown"] = stream.str();
    stream.str(L"");
    // The player's own camouflage points, not level.
    stream << roundHundredth((m_player->abilitySkillBonus(AbilityCamouflage, -1) * 12000.0f + 8000.0f) / 1000.0f);
    context->variables[L"@camouflageduration"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->cooldown(AbilitySneak, level) / 1000.0f);
    context->variables[L"@sneakcooldown"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->abilitySkillBonus(AbilitySneak, level) * 0.4f * 100.0f) << "%";
    context->variables[L"@sneakspeed"] = stream.str();
    stream.str(L"");
    stream << roundHundredth(m_player->abilitySkillBonus(AbilitySneak, level) * 100.0f) << "%";
    context->variables[L"@sneakstealth"] = stream.str();
}

// One representative inventory slot per usable provision, in bag order.
std::vector<plasma::Vector<2, int>> GameController::collectUsableItems()
{
    return belt::choices(m_player->m_inventory,m_player->m_entityData.level);
}

Item *GameController::getHoveredEquipment()
{
    if (m_equipmentOpen) {
        if (m_equipmentSlots[EquipmentButtonWeaponLeft]->isPointerOver())
            return &m_player->m_entityData.equipment.weaponLeft;
        if (m_equipmentSlots[EquipmentButtonWeaponRight]->isPointerOver())
            return &m_player->m_entityData.equipment.weaponRight;
        if (m_equipmentSlots[EquipmentButtonRingLeft]->isPointerOver())
            return &m_player->m_entityData.equipment.ringLeft;
        if (m_equipmentSlots[EquipmentButtonRingRight]->isPointerOver())
            return &m_player->m_entityData.equipment.ringRight;
        if (m_equipmentSlots[EquipmentButtonNeck]->isPointerOver())
            return &m_player->m_entityData.equipment.neck;
        if (m_equipmentSlots[EquipmentButtonShoulder]->isPointerOver())
            return &m_player->m_entityData.equipment.shoulder;
        if (m_equipmentSlots[EquipmentButtonChest]->isPointerOver())
            return &m_player->m_entityData.equipment.chest;
        if (m_equipmentSlots[EquipmentButtonHands]->isPointerOver())
            return &m_player->m_entityData.equipment.hands;
        if (m_equipmentSlots[EquipmentButtonFeet]->isPointerOver())
            return &m_player->m_entityData.equipment.feet;
        if (m_equipmentSlots[EquipmentButtonLamp]->isPointerOver())
            return &m_player->m_entityData.equipment.lamp;
        if (m_equipmentSlots[EquipmentButtonSpecial]->isPointerOver())
            return &m_player->m_entityData.equipment.special;
        if (m_equipmentSlots[EquipmentButtonPet]->isPointerOver())
            return &m_player->m_entityData.equipment.pet;
        if (m_equipmentSlots[EquipmentButtonHead]->isPointerOver())
            return &m_player->m_entityData.equipment.head;
    }
    return 0;
}

Item *GameController::getHoveredEnchantItem()
{
    if (m_enchantPanel->isVisible()) {
        EnchantWidget *enchant = m_enchantWidget;
        if (enchant->m_inventoryTabIndex >= 0 &&
            enchant->m_inventoryTabIndex < (int)m_player->m_inventory.m_inventoryTabs.size() &&
            enchant->m_inventoryItemIndex >= 0 &&
            enchant->m_inventoryItemIndex <
                (int)m_player->m_inventory.m_inventoryTabs[enchant->m_inventoryTabIndex].size() &&
            m_player->m_inventory.m_inventoryTabs[enchant->m_inventoryTabIndex][enchant->m_inventoryItemIndex]
                    .quantity != 0) {
            // The item's frame: 120 x 120 from the panel's pivot.
            plasma::Vector<2, float> corner =
                m_enchantPanel->m_matrix.transform(m_enchantPanel->transformation()->m_pivot.value());
            plasma::Vector<2, float> pointer = m_engine->getPointer();
            if (pointer[0] >= corner[0] && pointer[1] >= corner[1] && corner[0] + 120.0f > pointer[0] &&
                corner[1] + 120.0f > pointer[1])
                return &m_player->m_inventory
                            .m_inventoryTabs[enchant->m_inventoryTabIndex][enchant->m_inventoryItemIndex]
                            .item;
        }
    }
    return 0;
}

Item *GameController::getHoveredFormula()
{
    if (!m_craftingNode->isVisible())
        return 0;
    int tab = m_craftingWidget->m_hoveredCell[0];
    int cell = m_craftingWidget->m_hoveredCell[1];
    if (tab >= 0 && tab < (int)m_craftingInventory.m_inventoryTabs.size() && cell >= 0 &&
        cell < (int)m_craftingInventory.m_inventoryTabs[tab].size() &&
        m_craftingInventory.m_inventoryTabs[tab][cell].quantity >= 0 &&
        m_craftingInventory.m_inventoryTabs[tab][cell].item.category != ItemCategoryNone)
        return &m_craftingInventory.m_inventoryTabs[tab][cell].item;
    return 0;
}

Item *GameController::getHoveredIngredient()
{
    if (m_blueprintNode->isVisible()) {
        if (m_blueprintPreview->m_hoveredItem.category != ItemCategoryNone)
            return &m_blueprintPreview->m_hoveredItem;
        return 0;
    }
    if (m_voxelPanel->isVisible() && m_voxelWidget->m_hoveredUpgradeIndex >= 0)
        return &m_voxelWidget->m_previewUpgradeItem;
    return 0;
}

plasma::Vector<2, int> GameController::getHoveredSlot()
{
    if (!m_inventoryNode->isVisible())
        return plasma::Vector<2, int>(-1, -1);
    if (m_inventoryWidget->GetHoveredCell()[0] >= 0 &&
        m_inventoryWidget->GetHoveredCell()[0] < (int)m_player->m_inventory.m_inventoryTabs.size() &&
        m_inventoryWidget->GetHoveredCell()[1] >= 0 &&
        m_inventoryWidget->GetHoveredCell()[1] <
            (int)m_player->m_inventory.m_inventoryTabs[m_inventoryWidget->GetHoveredCell()[0]].size() &&
        m_player->m_inventory
                .m_inventoryTabs[m_inventoryWidget->GetHoveredCell()[0]][m_inventoryWidget->GetHoveredCell()[1]]
                .quantity != 0)
        return m_inventoryWidget->GetHoveredCell();
    return plasma::Vector<2, int>(-1, -1);
}

Item *GameController::getHoveredVendorItem()
{
    if (!activeMerchant())
        return 0;
    int tab = m_tradeWidget->m_hoveredCell[0];
    int cell = m_tradeWidget->m_hoveredCell[1];
    if (tab >= 0 && tab < (int)m_tradeInventory.m_inventoryTabs.size() && cell >= 0 &&
        cell < (int)m_tradeInventory.m_inventoryTabs[tab].size())
        return &m_tradeInventory.m_inventoryTabs[tab][cell].item;
    return 0;
}

// The pointer's height when a button went down; the mouse move handler measures from it.
static float s_pressedPointerY;
// Patch 732 (the player, 2026-12-10: "if I click that I'm gonna check it out, it makes me attack"): a press that began
// while the pointer was shown (a dialogue's answer, a button of any menu or card) belongs to that screen. Held on
// after the screen closes it neither attacks nor uses a skill; the button's release ends it.
static bool s_uiPressLeft = false, s_uiPressRight = false;

// A button went down (0 left, 1 right, 2 middle). The left button works the start and game menus,
// the skill screen (spending points, learning or resetting them), the crafting list, the spirit
// cubes, the equipment slots (exchanged with the stack carried by the pointer), the inventory, the
// adaption and the identifier. The right and middle buttons pick a stack for the adaption or
// identifier panel, sell it to a vendor, put it in the voxel editor, or equip or use it; on an
// equipment slot they take the item off (or sell it), and on a vendor's offer they buy it.
void GameController::handleButtonDown(int button)
// The chat's warnings are red (RGBA, 0..1).
{
    if (button == plasma::MOUSE_BUTTON_LEFT) s_uiPressLeft = isCursorVisible();
    else if (button == plasma::MOUSE_BUTTON_RIGHT) s_uiPressRight = isCursorVisible();
    if (guild_board::fieldReading()) {
        if(button==plasma::MOUSE_BUTTON_LEFT) m_dialogueClick=true;
        return;
    }
    // 2.2.8: the guild notice card takes left clicks while it is open (GuildBoardView.inl).
    if (button == plasma::MOUSE_BUTTON_LEFT && guild_board::cardOpen() && guild_board::click(*this)) { m_dialogueClick=true; return; }
    // 2.2.11: the hall's talk menu, the guild journal and the Esc menu's Guild jobs tab (GuildMenuView.inl).
    if (button == plasma::MOUSE_BUTTON_LEFT && guild_board::menuClick(*this)) { m_dialogueClick=true; return; }
    if (button == plasma::MOUSE_BUTTON_LEFT && sea_ships::yardClick(*this)) { m_dialogueClick=true; return; } // 2.2.12: the shipwright's yard
    // 2.2.11: a village cook's give slot (CookGiveView.inl) is modal while open.
    if(legacy::decisionOpen()) {
        if(button==plasma::MOUSE_BUTTON_LEFT){legacy::decisionClick(*this);m_dialogueClick=true;}
        return;
    }
    if(reedwake::isOpen()) {
        if(button==plasma::MOUSE_BUTTON_LEFT){reedwake::click(*this);m_dialogueClick=true;}
        return;
    }
    if(choir::isOpen()) { // patch 726: the Cloud Parrot's take-it-along strip
        if(button==plasma::MOUSE_BUTTON_LEFT){choir::click(*this);m_dialogueClick=true;}
        return;
    }
    if(forge_review::isOpen()) {
        if(button==plasma::MOUSE_BUTTON_LEFT){forge_review::click(*this);m_dialogueClick=true;}
        return;
    }
    if(ware_card::isOpen()) { // patch 736: the card of a ware on display
        if(button==plasma::MOUSE_BUTTON_LEFT){ware_card::click(*this);m_dialogueClick=true;}
        return;
    }
    if(escort_choice::isOpen()){
        if(button==plasma::MOUSE_BUTTON_LEFT){escort_choice::click(*this);m_dialogueClick=true;}
        return;
    }
    if(downed::decisionOpen()) {
        if(button==plasma::MOUSE_BUTTON_LEFT){downed::decisionClick(*this);m_dialogueClick=true;}
        return;
    }
    if (button == plasma::MOUSE_BUTTON_LEFT && cook_give::isOpen() && cook_give::click(*this)) { m_dialogueClick=true; return; }
    if (waystones::isOpen()) { if (button == plasma::MOUSE_BUTTON_LEFT) { waystones::click(*this); m_dialogueClick=true; } return; } // patch 712
    if (arena_view::isOpen()) { if (button == plasma::MOUSE_BUTTON_LEFT) { arena_view::click(*this); m_dialogueClick=true; } return; } // patch 740
    if (cook_pot::isOpen()) { if (button == plasma::MOUSE_BUTTON_LEFT) { cook_pot::click(*this); m_dialogueClick=true; } return; } // 2.2.223
    if (skill_view::click(*this, button)) return; // 2.2.18: the skill book takes presses over it
    // Patch 723 (MapPins.h): on the big map a left press on the open wheel sets or removes a pin (and is not a
    // press on the map under it); a right press is remembered, so its release can tell a click from a drag.
    if (m_mapOpen) {
        auto &pin = map_pins::state();
        const bool live = GetTickCount64() - pin.seenMs < 400;
        if (button == plasma::MOUSE_BUTTON_LEFT && pin.wheel && live) {
            if (pin.hot >= 0 && pin.hot < map_pins::KindCount) {
                if (pin.onPin) m_worldMap.removePin(pin.placeX, pin.placeY, 4);
                m_worldMap.addPin(pin.placeX, pin.placeY, pin.placeZ, pin.hot);
                playSound(SoundDrop, m_player->m_entityData.position, 1.0f, 1.2f);
            } else if (pin.hot == map_pins::Centre && pin.onPin) {
                m_worldMap.removePin(pin.placeX, pin.placeY, 4);
                playSound(SoundDrop, m_player->m_entityData.position, 1.0f, .8f);
            }
            pin.wheel = false;
            m_dialogueClick = true;
            return;
        }
        if (button == plasma::MOUSE_BUTTON_RIGHT) {
            pin.rightDown = true;
            pin.pressX = m_engine->getPointer()[0]; pin.pressY = m_engine->getPointer()[1];
        }
    }
    Controller::handleButtonDown(button);
    if (m_tradePanel && m_tradePanel->isVisible() && !activeMerchant()) {
        closeMerchant();
        return;
    }
    if (m_player && !isCursorVisible()) {
        int key = button == plasma::MOUSE_BUTTON_LEFT ? VK_LBUTTON :
                  button == plasma::MOUSE_BUTTON_RIGHT ? VK_RBUTTON : VK_MBUTTON;
        if ((controls::binding("interact") == key || controls::binding("journal") == key) &&
            nova::fire(nova::Key, 0, {&m_world, m_player, nullptr, this}, {{"key", key}}) != 0)
            return;
    }
    s_pressedPointerY = m_engine->getPointer()[1];
    if (isCursorVisible()) {
        switch (button) {
        case plasma::MOUSE_BUTTON_LEFT:
            m_engine->pointerPressed();
            break;
        case plasma::MOUSE_BUTTON_RIGHT:
            m_engine->rightButtonPressed();
            break;
        }
    }
    // 2.2.17: the options card's own action row (Apply, Controls, OK, Cancel; OptionsWidget::draw).
    if (m_optionsPanel->isVisible() && button == plasma::MOUSE_BUTTON_LEFT && m_optionsWidget->clickAction())
        return;
    if (m_startScreen->isVisible() && m_startMenuNode->isVisible() && button == plasma::MOUSE_BUTTON_LEFT &&
        m_startMenuWidget->m_hoveredButton >= 0) {
        switch (m_startMenuWidget->m_hoveredButton) {
        case StartMenuPlay:
            m_startScreen->setVisible(false);
            m_characterListScreen->setVisible(true);
            break;
        case StartMenuOptions:
            m_helpNode->setVisible(false);
            m_optionsPanel->setVisible(true);
            break;
        case StartMenuExit:
            m_quit = true;
            break;
        case StartMenuUpdate:
            if (!m_quit && m_startMenuWidget->launchUpdate())
                m_quit = true; // Normal Exit path. The updater waits for this process.
            return;
        }
    }
    m_characterListScrollSpeed = 0;
    // The right button on nothing closes the panels. 2.2.16 (the player: "Right click from the bag is
    // supposed to equip and middle mouse equips to off-hand"; the 2.2.15 pass: right-clicking the
    // Plank Shield in the bag did nothing): the reskinned bag, equipment and vendor grids are drawn
    // over their panels without a node of their own under the pointer, so a right click on an item
    // counted as "nothing", closed the bag first, and the equip below found no hovered slot (the bag
    // was no longer visible). An item under the pointer is never "nothing".
    const bool overPanelItem = (m_player && getHoveredSlot()[0] >= 0) ||
                               (m_player && m_equipmentOpen && getHoveredEquipment()) || getHoveredVendorItem();
    if (button == plasma::MOUSE_BUTTON_RIGHT && !m_engine->getPointerNode() && !overPanelItem) {
        m_equipmentOpen = false;
        m_skillsOpen = false;
        m_gameMenuOpen = false;
        m_inventoryNode->setVisible(false);
        m_craftingNode->setVisible(false);
        m_voxelPanel->setVisible(false);
    }
    if (m_gameMenuOpen && button == plasma::MOUSE_BUTTON_LEFT) {
        for (int i = 0; i < (int)m_menuButtons.size(); i++) {
            if (m_menuButtons[i]->widget()->isPointerOver()) {
                switch (i) {
                case GameMenuHelp:
                    m_helpNode->setVisible(!m_helpNode->isVisible());
                    break;
                case GameMenuSkills:
                    toggleSkillWidget();
                    break;
                case GameMenuCrafting:
                    toggleCraftingWidget();
                    break;
                case GameMenuInventory:
                    toggleInventoryWidget();
                    break;
                case GameMenuWorldMap:
                    m_mapOpen = true;
                    break;
                case GameMenuSystem:
                    toggleSystemWidget();
                    break;
                default: // 2.2.12: quest journal, guild jobs, beacon control (NovaMenuBar.h)
                    menu_bar::open(*this, i);
                    break;
                }
            }
        }
    }
    if (m_skillsOpen && !skill_view::replaces(*this)) {
        if (button == plasma::MOUSE_BUTTON_LEFT) {
            for (int i = 0; i < PlayerSpecializationCount; i++) {
                if (m_specializationButtons[i]->widget()->isPointerOver()) {
                    m_skillWidget->m_specialization = i;
                    playSound(SoundMenuSelect, m_cameraPosition, 1.0f, 1.0f);
                }
            }
        }
        // The left button raises a skill while points are left (skills 1, 3, 5, 7, 8 and 9 need five
        // points in the one before them), the right button lowers it (not below what the next one needs).
        for (int i = 0; i < SkillCount; i++) {
            if (m_skillButtons[i]->widget()->isPointerOver()) {
                if (button == plasma::MOUSE_BUTTON_LEFT) {
                    int points = lessons::availablePoints(m_player->m_entityData.level,m_player->m_entityData.manaCubeCount);
                    int spent = 0;
                    for (int j = 0; j < SkillCount; j++)
                        spent += m_skillWidget->m_skillLevels[j];
                    if (spent < points) {
                        // Skills 1, 3, 5, 7, 8 and 9 need five points in the one before them.
                        SkillWidget *skills = m_skillWidget;
                        if ((i != SkillClassAbilitySecond || skills->m_skillLevels[SkillClassAbilityFirst] >= 5) &&
                            (i != SkillClassAbilityThird || skills->m_skillLevels[SkillClassAbilitySecond] >= 5) &&
                            (i != SkillClassAbilityFourth || skills->m_skillLevels[SkillClassAbilitySecond] >= 5) &&
                            (i != SkillPetRiding || skills->m_skillLevels[SkillPetTaming] >= 5) &&
                            (i != SkillHangGliding || skills->m_skillLevels[SkillClimbing] >= 5) &&
                            (i != SkillBoatDriving || skills->m_skillLevels[SkillSwimming] >= 5)) {
                            m_skillWidget->m_skillLevels[i]++;
                            playSound(SoundMenuSelect, m_cameraPosition, 1.0f, 1.0f);
                        }
                    }
                } else {
                    // A skill the next one needs keeps five points.
                    SkillWidget *skills = m_skillWidget;
                    int level = skills->m_skillLevels[i];
                    if (level > 5 ||
                        ((i != SkillClassAbilityFirst || skills->m_skillLevels[SkillClassAbilitySecond] <= 0) &&
                         (i != SkillClassAbilitySecond || skills->m_skillLevels[SkillClassAbilityThird] <= 0) &&
                         (i != SkillClassAbilitySecond || skills->m_skillLevels[SkillClassAbilityFourth] <= 0) &&
                         (i != SkillPetTaming || skills->m_skillLevels[SkillPetRiding] <= 0) &&
                         (i != SkillClimbing || skills->m_skillLevels[SkillHangGliding] <= 0) &&
                         (i != SkillSwimming || skills->m_skillLevels[SkillBoatDriving] <= 0))) {
                        m_skillWidget->m_skillLevels[i] = level - 1;
                        playSound(SoundMenuDropItem, m_cameraPosition, 1.0f, 1.0f);
                        if (m_skillWidget->m_skillLevels[i] < 0)
                            m_skillWidget->m_skillLevels[i] = 0;
                    }
                }
            }
        }
    }

    if (button == plasma::MOUSE_BUTTON_LEFT) {
        // The crafting list shows the formula of the selected item.
        if (m_voxelPanel->isVisible() && m_player && !m_player->m_inventory.m_cursor.item.category) {
            if(bench::showingKit(*m_inventoryWidget,*this)){
                const auto local=m_engine->getPointer()-m_inventoryWidget->getContentPosition();
                const int slot=bench::kitCell(local[0],local[1],skin::state().scale);
                if(slot>=0) {
                    auto *item=bench::wornPieces(m_player->m_entityData.equipment)[slot];
                    if(item && item->category)m_voxelWidget->offer(-1,-1,item);
                    return;
                }
            }
            if(m_voxelWidget->press())return;
            const auto cell=getHoveredSlot();
            if(cell[0]>=0 && cell[1]>=0) {
                m_voxelWidget->offer(cell[0],cell[1],nullptr);
                return;
            }
        }
        if (m_craftingNode->isVisible()) {
            m_craftingWidget->updateSelection(true);
            InventoryWidget *crafting = m_craftingWidget;
            if (crafting->m_selectedCell[0] >= 0 &&
                crafting->m_selectedCell[0] < (int)m_craftingInventory.m_inventoryTabs.size() &&
                crafting->m_selectedCell[1] >= 0 &&
                crafting->m_selectedCell[1] <
                    (int)m_craftingInventory.m_inventoryTabs[crafting->m_selectedCell[0]].size()) {
                Formula formula;
                if (m_world.findFormula(
                        m_craftingInventory
                            .m_inventoryTabs[m_craftingWidget->m_selectedCell[0]][m_craftingWidget->m_selectedCell[1]]
                            .item,
                        formula))
                    m_blueprintPreview->m_formula = wollay::recipeForBook(std::move(formula));
                else
                    m_blueprintPreview->m_formula = Formula();
            } else {
                m_blueprintPreview->m_formula = Formula();
            }
        }
        // 2.2.15 (VoxelWidget): the bench's tabs, buttons, palette and the piece's model.
        if (m_voxelPanel->isVisible() && m_player->m_inventory.m_cursor.item.category && m_voxelWidget->press())return;
        // An equipment slot exchanges its item with the carried stack's when the carried item fits the
        // slot (a two-handed weapon empties the other hand; the pet slot feeds a carried stack of pet
        // food).
        if (m_equipmentOpen) {
            Item *hovered = getHoveredEquipment();
            if (m_player->m_inventory.m_cursor.item.category != ItemCategoryNone &&
                !m_player->canEquipItem(m_player->m_inventory.m_cursor.item) && hovered) {
                playSound(SoundHumanVoice02, m_cameraPosition, 1.0f, 1.0f);
            } else {
                bool swapped = false;
                if (hovered == &m_player->m_entityData.equipment.weaponRight &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryWeapon)) {
                    if (m_player->m_inventory.m_cursor.quantity>0 &&
                        (m_player->m_inventory.m_cursor.item.isTwoHanded() || m_player->m_entityData.equipment.weaponLeft.isTwoHanded()) &&
                        m_player->m_entityData.equipment.weaponLeft.category != ItemCategoryNone) {
                        m_player->m_inventory.stowOne(m_player->m_entityData.equipment.weaponLeft);
                        m_inventoryWidget->updateRows();
                        m_inventoryWidget->updateScrollButton();
                        m_player->m_entityData.equipment.weaponLeft = Item();
                    }
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.weaponLeft) {
                    if (m_player->m_inventory.m_cursor.item.isTwoHanded() &&
                        m_player->m_inventory.m_cursor.item.id != WeaponBow &&
                        m_player->m_inventory.m_cursor.item.id != WeaponCrossbow) {
                        playSound(SoundHumanVoice02, m_cameraPosition, 1.0f, 1.0f);
                    } else if (m_player->m_inventory.m_cursor.quantity == 0 ||
                               m_player->m_inventory.m_cursor.item.category == ItemCategoryWeapon) {
                        if (m_player->m_inventory.m_cursor.quantity > 0 &&
                            (m_player->m_inventory.m_cursor.item.isTwoHanded() ||
                             m_player->m_entityData.equipment.weaponRight.isTwoHanded()) &&
                            m_player->m_entityData.equipment.weaponRight.category != ItemCategoryNone) {
                            m_player->m_inventory.stowOne(m_player->m_entityData.equipment.weaponRight);
                            m_inventoryWidget->updateRows();
                            m_inventoryWidget->updateScrollButton();
                            m_player->m_entityData.equipment.weaponRight = Item();
                        }
                        swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                    }
                }
                if (hovered == &m_player->m_entityData.equipment.pet &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryPet ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryPetFood)) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.head &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                    (m_player->m_inventory.m_cursor.item.category == ItemCategoryHeadgear &&
                    wollay::fitsHead(m_player->m_inventory.m_cursor.item.id,m_player->m_entityData.race)))) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.neck &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryNeck)) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.ringLeft &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryRing)) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.ringRight &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryRing)) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.shoulder &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryShoulder)) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.special &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategorySpecial)) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.lamp &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryLamp)) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.chest &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryChest)) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.hands &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryHands)) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (hovered == &m_player->m_entityData.equipment.feet &&
                    (m_player->m_inventory.m_cursor.quantity == 0 ||
                     m_player->m_inventory.m_cursor.item.category == ItemCategoryFeet)) {
                    swapped = m_player->m_inventory.exchangeEquipment(*hovered);
                }
                if (swapped) {
                    m_inventoryWidget->updateRows();
                    m_inventoryWidget->updateScrollButton();
                    playSound(m_player->m_inventory.m_cursor.quantity ? SoundMenuGrabItem : SoundMenuDropItem,
                              m_cameraPosition, 1.0f, 1.0f);
                }
            }
        }
        // Only the matching bag tab accepts the carried stack.
        if (m_inventoryNode->isVisible()) {
            InventoryWidget *inventory = m_inventoryWidget;
            if (inventory->m_emptyWell >= 0) {
                auto &bag = m_player->m_inventory;
                if (bag.placeInEmptyWell(inventory->m_tabIndex, inventory->m_emptyWell, inventory->m_pageEnd, m_keys[VK_SHIFT] != 0)) {
                    inventory->updateRows();
                    inventory->updateScrollButton();
                    playSound(bag.m_cursor.quantity ? SoundMenuGrabItem : SoundMenuDropItem);
                }
            } else if (inventory->m_hoveredCell[0] >= 0 &&
                inventory->m_hoveredCell[0] < (int)m_player->m_inventory.m_inventoryTabs.size() &&
                inventory->m_hoveredCell[1] >= 0 &&
                inventory->m_hoveredCell[1] <
                    (int)m_player->m_inventory.m_inventoryTabs[inventory->m_hoveredCell[0]].size()) {
                ItemStack &cursor = m_player->m_inventory.m_cursor;
                int carried = cursor.quantity;
                if (carried != 0 && m_player->m_inventory.itemTab(cursor.item) != inventory->m_tabIndex) {
                    playSound(SoundHumanVoice02, m_cameraPosition, 1.0f, 1.0f);
                } else {
                    auto &slot = m_player->m_inventory.m_inventoryTabs[inventory->m_hoveredCell[0]][inventory->m_hoveredCell[1]];
                    if (m_player->m_inventory.clickStack(slot, m_keys[VK_SHIFT] != 0))
                        playSound(cursor.quantity ? SoundMenuGrabItem : SoundMenuDropItem);
                }
            }
        }
        // The adaption panel's upgrade sets the item to the player's level for platinum coins.
        if (m_adaptionPanel->isVisible() && m_adaptionWidget->isPointerOverUpgrade() && m_adaptionWidget->fit()) {
            playSound(SoundDisenchant2, m_player->m_entityData.position, 1.0f, 1.0f);
        }
        if (m_skillsOpen && !skill_view::replaces(*this)) {
            if (m_skillWidget->isPointerOverLearn() &&
                m_skillWidget->getCost() <= m_player->m_inventory.m_copperBalance) {
                m_player->m_inventory.m_copperBalance -= m_skillWidget->getCost();
                for (int i = 0; i < SkillCount; i++)
                    m_player->m_entityData.skillLevels[i] = m_skillWidget->m_skillLevels[i];
                m_player->m_entityData.specialization = m_skillWidget->m_specialization;
            }
            if (m_skillWidget->isPointerOverCancel()) {
                for (int i = 0; i < SkillCount; i++)
                    m_skillWidget->m_skillLevels[i] = m_player->m_entityData.skillLevels[i];
                m_skillWidget->m_specialization = m_player->m_entityData.specialization;
            }
        }
        // The identifier: identifying turns the unidentified item into a random weapon or armour of its
        // level and rarity; otherwise it is broken into five to ten spirit cubes of its material.
        if (m_enchantPanel->isVisible() && m_enchantWidget->isPointerOverIdentify() &&
            m_player->m_inventory.m_copperBalance >= m_enchantWidget->getCost()) {
            EnchantWidget *enchant = m_enchantWidget;
            if (enchant->m_canIdentify == 1 && (!m_inputs[InputKeyShift] || !enchant->getItem() || !enchant->getItem()->material)) {
                if (enchant->m_inventoryTabIndex >= 0 &&
                    enchant->m_inventoryTabIndex < (int)m_player->m_inventory.m_inventoryTabs.size() &&
                    enchant->m_inventoryItemIndex >= 0 &&
                    enchant->m_inventoryItemIndex <
                        (int)m_player->m_inventory.m_inventoryTabs[enchant->m_inventoryTabIndex].size() &&
                    m_player->m_inventory.m_inventoryTabs[enchant->m_inventoryTabIndex][enchant->m_inventoryItemIndex]
                            .quantity != 0 &&
                    enchant->isUnidentifiedItem()) {
                    m_player->m_inventory.m_copperBalance -= m_enchantWidget->getCost();
                    ItemStack &stack = m_player->m_inventory.m_inventoryTabs[m_enchantWidget->m_inventoryTabIndex]
                                                                            [m_enchantWidget->m_inventoryItemIndex];
                    stack.removeOne();
                    Item item = rand() % 2 == 0 ? m_world.randomWeapon(stack.item.level, stack.item.rarity, -1)
                                                : m_world.randomArmor(stack.item.level, stack.item.rarity, -1);
                    m_player->m_inventory.add(item);
                    m_inventoryWidget->updateRows();
                    m_inventoryWidget->updateScrollButton();
                    playSound(SoundDisenchant2, m_player->m_entityData.position, 1.0f, 1.0f);
                }
            } else {
                const int pieces=5+std::rand()%6;
                Item spirit;
                if (wollay::reclaimSpirits(m_player->m_inventory,enchant->m_inventoryTabIndex,
                        enchant->m_inventoryItemIndex,enchant->getCost(),pieces,spirit)) {
                    enchant->SetInventoryItem(-1,-1);
                    m_disenchantSpirits.insert(m_disenchantSpirits.end(),pieces,spirit);
                    m_spiritTimer=0;
                    m_inventoryWidget->updateRows();
                    m_inventoryWidget->updateScrollButton();
                    playSound(SoundDisenchant2,m_player->m_entityData.position,1.0f,1.0f);
                }
            }
        }
    } else if (button == plasma::MOUSE_BUTTON_RIGHT || button == plasma::MOUSE_BUTTON_MIDDLE) {
        if (button == plasma::MOUSE_BUTTON_RIGHT) {
            if (m_buildingMode)
                m_player->m_entityData.interactionState++;
            else if (m_voxelPanel->isVisible())
                m_voxelWidget->cancelUpgrade();
        }
        plasma::Vector<2, int> cell = getHoveredSlot();
        if (cell[0] >= 0 && cell[1] >= 0) {
            if (m_adaptionPanel->isVisible()) {
                m_adaptionWidget->offer(cell[0],cell[1]);
            } else if (m_enchantPanel->isVisible()) {
                m_enchantWidget->SetInventoryItem(cell[0], cell[1]);
            } else if (m_tradePanel->isVisible()) {
                // Sold to the vendor; the last ten sold stay buyable.
                Item item = m_player->m_inventory.m_inventoryTabs[cell[0]][cell[1]].item;
                // A sale only changes the original stack after the entire payment fits.
                const int earned = skill_tree::sellPrice(*m_player, item, item.price());
                if(!Inventory::creditFits(m_player->m_inventory.m_copperBalance,earned)) {
                    playSound(SoundMenuClose2,m_cameraPosition,.25f,.8f);return;
                }
                m_player->m_inventory.m_inventoryTabs[cell[0]][cell[1]].removeOne();
                m_player->m_inventory.m_copperBalance += earned;
                skill_tree::practice(*m_player, skill_tree::PracticeTrade, skill_tree::dealPractice(earned)); // 2.2.19
                playtest::tradeEvent(*this,"sale-bag",item);
                playSound(SoundDropCoin, m_player->m_entityData.position, 0.75f, 1.0f);
                m_player->m_playerData->recentSales.record(m_world.getSeed(),m_returnRealm,m_boundMerchantId,item,earned);
                updateVendor();
            } else if (m_voxelPanel->isVisible()) {
                // 2.2.15: the bench takes the piece or says why not (CustomizationBench.h refusal).
                m_voxelWidget->offer(cell[0], cell[1], nullptr);
            } else {
                ItemStack &stack = m_player->m_inventory.m_inventoryTabs[cell[0]][cell[1]];
                if (button==plasma::MOUSE_BUTTON_RIGHT && stack.quantity>0 && wollay::restoredArtifact(stack.item)) {
                    Item found;
                    if (wollay::openArtifact(m_world,*m_player,cell[0],cell[1],found)) {
                        m_inventoryWidget->updateRows();
                        m_inventoryWidget->updateScrollButton();
                        playSound(SoundCraftProc,m_player->m_entityData.position,1.0f,1.0f);
                    }
                } else if (!m_player->canEquipItem(stack.item)) {
                    playSound(SoundHumanVoice02, m_cameraPosition, 1.0f, 1.0f);
                } else if (stack.quantity != 0) {
                    if (pack_equipment::equip(*m_player,stack,button==plasma::MOUSE_BUTTON_RIGHT)) {
                        m_inventoryWidget->updateRows();
                        m_inventoryWidget->updateScrollButton();
                        playSound(SoundMenuDropItem);
                    } else if (stack.item.category == ItemCategoryMaterial &&
                               stack.item.id == MaterialItemSpirit && stack.quantity>1 &&
                               stack.item.level<(std::numeric_limits<short>::max)()) {
                        Item spirit=stack.item;
                        ++spirit.level;
                        stack.removeOne();
                        stack.removeOne();
                        m_player->m_inventory.add(spirit);
                        m_inventoryWidget->updateRows();
                        m_inventoryWidget->updateScrollButton();
                        playSound(SoundMenuDropItem);
                    } else if (stack.item.category == ItemCategoryConsumable) {
                        m_world.enterRegions();
                        useItem(&stack);
                        m_world.leaveRegions();
                    } else if (stack.item.category == ItemCategoryFormula) {
                        // A formula item teaches the formula of its item.
                        Item formula = stack.item;
                        formula.category = stack.item.formulaCategory;
                        formula.formulaCategory = ItemCategoryNone;
                        if (!m_player->knowsFormula(formula)) {
                            m_player->m_playerData->knownFormulas.push_back(formula);
                            recipe_lore::markFresh(formula);
                            stack.removeOne();
                            playSound(SoundUpgrade2, m_cameraPosition, 1.0f, 1.0f);
                        } else {
                            playSound(SoundHumanVoice01, m_cameraPosition, 1.0f, 1.0f);
                        }
                    }
                }
            }
        } else {
            Item *hovered = getHoveredEquipment();
            if (hovered && hovered->category != ItemCategoryNone) {
                if (m_adaptionPanel->isVisible()) {
                    m_adaptionWidget->offer(-1,-1,hovered);
                } else if (m_tradePanel->isVisible()) {
                    const int earned = skill_tree::sellPrice(*m_player, *hovered, hovered->price());
                    if(!Inventory::creditFits(m_player->m_inventory.m_copperBalance,earned)) {
                        playSound(SoundMenuClose2,m_cameraPosition,.25f,.8f);return;
                    }
                    m_player->m_inventory.m_copperBalance += earned;
                    skill_tree::practice(*m_player, skill_tree::PracticeTrade, skill_tree::dealPractice(earned)); // 2.2.19
                    playtest::tradeEvent(*this,"sale-equipped",*hovered);
                    playSound(SoundDropCoin, m_player->m_entityData.position, 0.75f, 1.0f);
                    m_player->m_playerData->recentSales.record(m_world.getSeed(),m_returnRealm,m_boundMerchantId,*hovered,earned);
                    updateVendor();
                    hovered->category = ItemCategoryNone;
                    hovered->id = 0;
                } else if (m_voxelPanel->isVisible()) {
                    m_voxelWidget->offer(-1, -1, hovered);
                } else {
                    m_player->m_inventory.stowOne(*hovered);
                    hovered->category = ItemCategoryNone;
                    hovered->id = 0;
                    m_inventoryWidget->updateRows();
                    m_inventoryWidget->updateScrollButton();
                    playSound(SoundMenuDropItem, m_cameraPosition, 1.0f, 1.0f);
                }
            } else {
                Item *offer = getHoveredVendorItem();
                if (offer) {
                    if (m_tradeWidget->m_tabIndex == VendorTabBuyback) {
                        auto &book=m_player->m_playerData->recentSales;
                        auto sale=book.find(m_world.getSeed(),m_returnRealm,m_boundMerchantId,m_tradeWidget->m_hoveredCell[1]);
                        if (sale!=book.recent.end() && sale->item==*offer) {
                            const Item item=sale->item;
                            ItemStack returned;
                            returned.item = item;
                            returned.quantity = 1;
                            if (m_player->canStowStack(returned) && m_player->m_inventory.m_copperBalance>=sale->paid) {
                                m_player->m_inventory.stowStack(returned, m_player->m_inventory.itemTab(item));
                                m_player->m_inventory.m_copperBalance-=sale->paid;
                                book.recent.erase(sale);
                                playtest::tradeEvent(*this,"buy-back",item);
                                playSound(SoundDrop,m_player->m_entityData.position,1.0f,1.0f);
                            } else playSound(SoundHumanVoice01,m_player->m_entityData.position,1.0f,1.0f);
                            updateVendor();
                            m_inventoryWidget->updateRows();
                            m_inventoryWidget->updateScrollButton();
                        }
                    } else if (forge_review::open(*this,offer)) {
                        // A smith's forge row: a commission, its collection or an upgrade.
                    } else if (crownshop::order(*this,offer)) {
                        // The signed receipt settles this finite shelf with its actual owner.
                    } else if (m_player->m_inventory.m_copperBalance >= skill_tree::buyPrice(*m_player, offer->price())) {
                        if (!m_player->canTakeItem(*offer)) {
                            playSound(SoundHumanVoice01, m_player->m_entityData.position, 1.0f, 1.0f);
                        } else {
                            // 2.2.18: Haggler and friends (SkillTree.h buyPrice); the ledger keeps it from selling back dearer.
                            const int cost = skill_tree::buyPrice(*m_player, offer->price());
                            skill_tree::noteBought(*m_player, *offer, cost);
                            m_player->m_inventory.add(*offer);
                            m_player->m_inventory.m_copperBalance -= cost;
                            playtest::tradeEvent(*this,"purchase",*offer);
                            playSound(SoundDrop, m_player->m_entityData.position, 1.0f, 1.0f);
                            m_inventoryWidget->updateRows();
                            m_inventoryWidget->updateScrollButton();
                        }
                    }
                }
            }
        }
        updateFormulas();
    }
}

// Releasing a button closes the identifier or adaption panel through its goodbye button; on the
// map, a second click on the selected zone moves the player to the zone's centre; in the system
// menu it picks Options, Start Menu (save, disconnect, reload the characters, the title world) or
// Exit Game.
void GameController::handleButtonUp(int button)
{
    Controller::handleButtonUp(button);
    if (button == plasma::MOUSE_BUTTON_LEFT && s_uiPressLeft) { s_uiPressLeft = false; m_inputs[InputMouseLeft] = false; }
    else if (button == plasma::MOUSE_BUTTON_RIGHT && s_uiPressRight) { s_uiPressRight = false; m_inputs[InputMouseRight] = false; }
    // Patch 723 (MapPins.h): a right click on the big map (pressed and let go in one place) opens the pin
    // wheel there, on the pin under the pointer if there is one; with the wheel open it closes it.
    if (button == plasma::MOUSE_BUTTON_RIGHT) {
        auto &pin = map_pins::state();
        const auto at = m_engine->getPointer();
        const bool click = pin.rightDown && std::fabs(at[0] - pin.pressX) < 6.f && std::fabs(at[1] - pin.pressY) < 6.f;
        pin.rightDown = false;
        if (m_mapOpen && click && GetTickCount64() - pin.seenMs < 400) {
            if (pin.wheel) pin.wheel = false;
            else if (pin.hoverPin || pin.hoverValid) {
                pin.wheel = true; pin.wheelX = at[0]; pin.wheelY = at[1];
                pin.onPin = pin.hoverPin;
                pin.placeX = pin.hoverPin ? pin.hoverPinX : pin.hoverX;
                pin.placeY = pin.hoverPin ? pin.hoverPinY : pin.hoverY;
                pin.placeZ = pin.hoverZ;
            }
        }
    }
    if(button==plasma::MOUSE_BUTTON_LEFT && m_dialogueClick) { m_dialogueClick=false; m_inputs[InputMouseLeft]=false; return; }
    skill_view::release(*this, button); // 2.2.18: ends a drag over the skill trees
    if (isCursorVisible()) {
        switch (button) {
        case plasma::MOUSE_BUTTON_LEFT:
            m_engine->pointerReleased();
            break;
        case plasma::MOUSE_BUTTON_RIGHT:
            m_engine->rightButtonReleased();
            break;
        }
    }
    if (m_enchantPanel->isVisible() && m_enchantWidget->isPointerOverGoodbye()) {
        m_enchantPanel->setVisible(false);
        m_enchantWidget->SetInventoryItem(-1, -1);
    }
    if (m_adaptionPanel->isVisible() && m_adaptionWidget->isPointerOverGoodbye()) {
        m_adaptionPanel->setVisible(false);
        m_adaptionWidget->offer(-1,-1);
    }
    if (button == plasma::MOUSE_BUTTON_LEFT && m_voxelWidget)
        m_voxelWidget->release();
    if (button == plasma::MOUSE_BUTTON_LEFT && m_mapOpen) {
        if (m_worldMap.m_canTeleport && m_worldMap.m_selectedZone != plasma::Vector<2, int>(-1, -1) &&
            m_worldMap.m_selectedZone == m_worldMap.m_hoveredZone) {
            m_world.enterRegions();
            m_world.enterZones();
            m_worldMap.enterZones();
            ZoneTile *tile=m_worldMap.getZoneTile(m_worldMap.m_selectedZone[0],m_worldMap.m_selectedZone[1]);
            if (tile)
                wollay::startRuneTravel(m_world,*m_player,m_pendingRuneZone,m_worldMap.m_selectedZone,
                                        tile->m_cell.kind,tile->isDiscovered());
            m_worldMap.leaveZones();
            m_world.leaveZones();
            m_world.leaveRegions();
            m_worldMap.m_selectedZone = plasma::Vector<2, int>(-1, -1);
            m_worldMap.m_hoveredZone = plasma::Vector<2, int>(-1, -1);
            m_mapOpen = false;
        } else {
            m_worldMap.m_selectedZone = m_worldMap.m_hoveredZone;
        }
    }
    if (m_systemPanel->isVisible() && button == plasma::MOUSE_BUTTON_LEFT && m_systemWidget->m_hoveredButton >= 0) {
        m_systemPanel->setVisible(false);
        m_gameMenuOpen = false;
        switch (m_systemWidget->m_hoveredButton) {
        case SystemMenuOptions:
            m_helpNode->setVisible(false);
            m_optionsPanel->setVisible(true);
            break;
        case SystemMenuStartMenu:
            saveCharacter(m_selectedCharacter, m_player);
            if (m_selectedWorld>=0 && m_selectedWorld<int(m_worlds.size()))
                saveWorldInfo(m_selectedWorld, m_worlds[m_selectedWorld], true);
            disconnect();
            for (int i = 0; i < (int)m_characters.size(); ++i)
                loadCharacter(i, m_characters[i]);
            m_startScreen->setVisible(true);
            changeWorld(int(GetTickCount64() & 0x7fffffff), "");
            m_targetCameraDistance = 0;
            m_cameraDistance = 0;
            m_targetCameraRotation[0] = TitleCameraPitch;
            m_targetCameraRotation[2] = 0;
            break;
        case SystemMenuExit:
            m_quit = true;
            break;
        }
    }
}

// Keys go to the chat line while it is open: Return sends it, handling the commands /name,
// /connect, /disconnect and /namepet here; anything else is sent to the server or, offline, queued
// as a local chat message. Otherwise Return opens the chat line and the other keys toggle the
// game's panels.
void GameController::handleKeyDown(unsigned char key)
// The chat's warnings are red (RGBA, 0..1).
{
    if (m_characterCreationScreen->isVisible() || m_worldCreationScreen->isVisible() ||
        m_characterListScreen->isVisible() || m_connectScreen->isVisible() || m_worldListScreen->isVisible() ||
        m_engine->getFocusWidget())
        return;
    if (cook_give::key(*this,key)) return;
    if (ware_card::key(*this,key)) return; // patch 736: the card of a ware on display (Esc, arrows, Enter)
    if (waystones::key(*this,key)) return; // patch 712: the waystone menu
    if (arena_view::key(*this,key)) return; // patch 740: the colosseum's screen and a traveler's challenge
    if (cook_pot::key(*this,key)) return; // 2.2.223: the cooking pot screen
    if (guild_board::key(*this,key)) return; // 2.2.8: Accept / Esc on the guild notice card
    if (skill_view::key(*this,key)) return; // 2.2.18: the skill book (Esc, 1-4, arrows)
    if (guild_board::menuKey(*this,key)) return; // 2.2.11: the hall's talk menu and the guild journal (K)
    if (rumors::talkKey(*this,key)) return; // 2.2.16: the townsfolk's topics card (Esc, 1-9, Enter, arrows)
    if (sea_ships::yardKey(*this,key)) return; // 2.2.12: the shipwright's yard
    if(escort_choice::key(*this,key) || downed::decisionKey(*this,key) || legacy::decisionKey(*this,key) || forge_review::key(*this,key) || reedwake::key(*this,key) || choir::key(*this,key))return;
    // 2.2.15: the bench's keys (Backspace undoes, the arrows turn the piece, Home resets the view).
    if (m_voxelPanel && m_voxelPanel->isVisible() && !m_chatWidget->m_typeboxActive && m_voxelWidget->key(key)) return;
    if (m_optionsPanel->isVisible()) {
        if (key==VK_ESCAPE) m_optionsWidget->Cancel();
        return;
    }
    if (key==VK_F1 && (m_systemPanel->isVisible() || m_startScreen->isVisible())) return;
    if (!m_chatWidget->m_typeboxActive && nova::fire(nova::Key,0,{&m_world,m_player,nullptr,this},{{"key",key}})!=0) return;
    if (m_chatWidget->m_typeboxActive) {
        if (key == VK_RETURN) {
            m_chatWidget->m_changed = true;
            if (m_chatWidget->m_typeboxText.size() != 0) {
                std::wstringstream stream(m_chatWidget->m_typeboxText);
                std::wstring command;
                stream >> command;
                if (command == L"/name") {
                    std::wstring name;
                    stream >> name;
                    if (name.size() != 0)
                        strncpy_s(m_player->m_entityData.name,narrowString(name).c_str(),_TRUNCATE);
                } else if (command == L"/connect") {
                    std::wstring address;
                    stream >> address;
                    if (!address.empty()) {
                        if (m_connected) {
                            m_chatWidget->printMessage(L"Already connected.\n", plasma::Vector<3, unsigned char>(255, 128, 51));
                        } else {
                            connect(narrowString(address));
                            if (m_connected)
                                m_chatWidget->printMessage(L"Connected.\n", plasma::Vector<3, unsigned char>(255, 128, 51));
                        }
                    }
                } else if (command == L"/code") {
                    // The host's join code again, on the clipboard and in the chat.
                    if (hosting::up()) {
                        const std::wstring code = widenString(hosting::session().invitation.code);
                        clipboard::copy(code);
                        m_chatWidget->printMessage(L"Join code " + code + L" copied.\n", plasma::Vector<3, unsigned char>(255, 128, 51));
                    } else {
                        m_chatWidget->printMessage(L"Only the host has a join code.\n", plasma::Vector<3, unsigned char>(255, 128, 51));
                    }
                } else if (command == L"/disconnect") {
                    if (m_connected && joinedHeldWorld().load() && dedicated::holds(m_world.m_seed, m_world.m_name)) {
                        // Patch 743: playing on alone would open the save the PC's NovaServer still holds.
                        m_chatWidget->printMessage(L"This world is open in NovaServer on this PC. Leave through the Start Menu.\n",
                                                   plasma::Vector<3, unsigned char>(255, 128, 51));
                    } else if (m_connected) {
                        disconnect();
                        m_chatWidget->printMessage(L"Disconnected.\n", plasma::Vector<3, unsigned char>(255, 128, 51));
                    }
                } else if (command == L"/namepet") {
                    std::wstring name;
                    stream >> name;
                    std::wstring::size_type length = name.size();
                    if (length >= PetNameLengthLimit) {
                        m_chatWidget->printMessage(L"Pet name too long\n",
                                                   plasma::Vector<4, float>(1.0f, 0.2f, 0.2f, 1.0f));
                    } else if (m_player->m_entityData.equipment.pet.category == ItemCategoryPet) {
                        // The pet item keeps its name in its spirits' materials.
                        m_world.enterRegions();
                        m_player->m_entityData.equipment.pet.spiritCount = (int)length;
                        for (std::wstring::size_type i = 0; i < length; ++i) {
                            m_player->m_entityData.equipment.pet.spirits[i].material = (unsigned char)name[i];
                            m_player->m_entityData.equipment.pet.spirits[i].position =
                                plasma::Vector<3, signed char>(0, 0, 0);
                        }
                        m_world.leaveRegions();
                    }
                } else if (m_socket) {
                    m_world.enterRegions();
                    m_outgoingChatQueue.push_back(m_chatWidget->m_typeboxText);
                    m_world.leaveRegions();
                } else {
                    ChatMessage message;
                    message.creatureId = m_player->m_id;
                    message.text = m_chatWidget->m_typeboxText;
                    m_chatMessages.push_back(message);
                }
                m_chatWidget->m_typeboxText = L"";
            }
            m_chatWidget->m_typeboxActive = false;
        } else {
            m_chatWidget->handleKeyDown(key);
        }
    } else if (key == VK_RETURN) {
        m_chatWidget->m_typeboxActive = true;
    } else {
        Controller::handleKeyDown(key);
        static plasma::Vector<3, int> unused(0, 0, 0); // never read
        switch (key) {
        case VK_ESCAPE:
            m_mapOpen = false;
            m_gameMenuOpen = !m_gameMenuOpen;
            break;
        case VK_F1:
            m_helpNode->setVisible(!m_helpNode->isVisible());
            break;
        case VK_TAB:
            if(!m_ringMenuOpen && m_player && m_player->m_playerData) {
                const auto slots=collectUsableItems();
                const auto current=belt::find(m_player->m_inventory,m_player->m_entityData.level,m_player->m_playerData->quickChoice);
                const auto at=std::find(slots.begin(),slots.end(),current);
                m_ringMenuSelection=at==slots.end()?0:int(at-slots.begin());
            }
            m_ringMenuOpen = !m_ringMenuOpen;
            break;
        case 'B':
        case 'I':
            toggleInventoryWidget();
            break;
        case 'X':
            toggleSkillWidget();
            break;
        case 'M':
            m_mapOpen = !m_mapOpen;
            break;
        case 'V':
            m_showAllLifeBars = !m_showAllLifeBars;
            break;
        case 'C':
            toggleCraftingWidget();
            break;
        case 'F':
            m_player->m_entityData.setToggles((1 << CreatureToggleLampOn),
                                              !m_player->m_entityData.binaryToggles.lampOn);
            break;
        // G, Alpha's special-item key, is the rebindable "tool" action: gear::specialItemUse
        // runs the glider, boat and every other special item from the sampled key each frame.
        case 'O':
            toggleSystemWidget();
            break;
        }
    }
}

void GameController::handleKeyUp(unsigned char key)
{
    skill_view::keyUp(key);
    if (!m_engine->getFocusWidget())
        Controller::handleKeyUp(key);
}

// Pointer motion. While the character or world list is shown and the left button is held, the
// pointer drags the list (by the smoothed vertical motion; the drag speed feeds the list's scroll
// speed). Otherwise, with the cursor shown, a left drag outside any widget turns the camera and a
// middle drag turns the upgrade preview; with the cursor hidden, the relative motion turns the
// camera. The pitch stays within 0..180 degrees.
void GameController::handleMouseMove(float x, float y)
{
    Controller::handleMouseMove(x, y);
    static std::uint64_t lastTime = session_clock::milliseconds();
    std::uint64_t now = session_clock::milliseconds();
    int milliseconds = int((std::min)(std::uint64_t(2147483647), now - lastTime));
    lastTime = now;
    static float smoothedY;
    float previousY = smoothedY;
    float factor = blendFactor(milliseconds, 0.01f);
    smoothedY = (1.0f - factor) * smoothedY + m_engine->getPointer()[1] * factor;
    float scroll = smoothedY - previousY;
    if (m_characterListScreen->isVisible() && m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT)) {
        m_engine->movePointer(x, y);
        for (std::vector<plasma::Node *>::iterator it = m_characterRows.begin(); it != m_characterRows.end(); it++) {
            plasma::Widget *widget = (*it)->widget();
            widget->moveTo((float)(m_windowWidth / 2) - widget->viewWidth() * 0.5f, widget->viewY() + scroll, true);
        }
        m_characterListScrollSpeed += m_engine->getPointerDelta()[1] * milliseconds * ListDragSpeedGain;
        return;
    }
    if (m_worldListScreen->isVisible() && m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT)) {
        m_engine->movePointer(x, y);
        for (std::vector<plasma::Node *>::iterator it = m_worldRows.begin(); it != m_worldRows.end(); it++) {
            plasma::Widget *widget = (*it)->widget();
            widget->moveTo((float)(m_windowWidth / 2) - widget->viewWidth() * 0.5f, widget->viewY() + scroll, true);
        }
        m_worldListScrollSpeed += m_engine->getPointerDelta()[1] * milliseconds * ListDragSpeedGain;
        return;
    }
    if (isCursorVisible()) {
        m_engine->movePointer(x, y);
        if (!m_engine->getPointerNode() && m_inputs[InputMouseLeft] && !skill_view::holdsPointer(*this)) {
            float turn = m_engine->getPointerDelta()[1] * (m_options.cameraSpeed * 0.005f);
            if (m_options.invertY)
                m_targetCameraRotation[0] -= turn;
            else
                m_targetCameraRotation[0] += turn;
            if (m_targetCameraRotation[0] > 180.0f)
                m_targetCameraRotation[0] = 180.0f;
            if (m_targetCameraRotation[0] < 0.0f)
                m_targetCameraRotation[0] = 0.0f;
            // 2.2.11: on the menu set's creation screens the left-drag orbits the camera round the
            // character too (the player: "can't turn the camera at all"); update clamps the tilt to the
            // set's range. The right-drag below turns the character.
            // 2.2.222f (the player: "You're not supposed to be able to look around with the camera, I meant
            // just SPINNING IT. LIKE THE VANILLA GAME"): on the title screen this turn is all a drag
            // does, as in Alpha (update holds the title camera's tilt).
            m_targetCameraRotation[2] -= m_engine->getPointerDelta()[0] * (m_options.cameraSpeed * 0.005f);
        }
        if (!m_engine->getPointerNode() && m_inputs[InputMouseRight] && !m_inputs[InputMouseLeft] &&
            menu_backdrop::live().load() &&
            (m_characterCreationScreen->isVisible() || m_worldCreationScreen->isVisible())) {
            float &turned = menu_backdrop::turn();
            turned = std::fmod(turned + m_engine->getPointerDelta()[0] * (m_options.cameraSpeed * 0.005f), 360.0f);
        }
        // 2.2.15: the middle button, or the left after a press on the bench's empty view, turns the piece.
        if ((m_inputs[InputMouseMiddle] || (m_inputs[InputMouseLeft] && m_voxelWidget->turning())) && m_voxelPanel->isVisible())
            m_voxelWidget->turn(m_engine->getPointerDelta()[0], m_engine->getPointerDelta()[1]);
    } else {
        m_engine->getPointerNode(); // the result is not used
        if (m_options.invertY)
            m_targetCameraRotation[0] -= m_options.cameraSpeed * 0.005f * y;
        else
            m_targetCameraRotation[0] += m_options.cameraSpeed * 0.005f * y;
        if (m_targetCameraRotation[0] > 180.0f)
            m_targetCameraRotation[0] = 180.0f;
        if (m_targetCameraRotation[0] < 0.0f)
            m_targetCameraRotation[0] = 0.0f;
        m_targetCameraRotation[2] -= m_options.cameraSpeed * 0.005f * x;
    }
}

void GameController::handleMouseWheel(int delta)
{
    if (guild_board::fieldReading()) { guild_board::fieldWheel(*this,delta); return; }
    if(delta) {
        const auto direction=static_cast<unsigned char>(delta>0?VK_UP:VK_DOWN);
        if(escort_choice::key(*this,direction) || downed::decisionKey(*this,direction) || legacy::decisionKey(*this,direction) || forge_review::key(*this,direction) || reedwake::key(*this,direction) || choir::key(*this,direction) ||
           (cook_give::isOpen() && cook_give::key(*this,direction)) ||
           (waystones::isOpen() && waystones::key(*this,direction)) ||
           (arena_view::isOpen() && arena_view::key(*this,direction)) ||
           (sea_ships::yardOpen() && sea_ships::yardKey(*this,direction)) ||
           (rumors::talkOpen() && rumors::talkKey(*this,direction)) ||
           (guild_board::menuOpen() && guild_board::menuKey(*this,direction)))return;
        if(cook_give::isOpen() || waystones::isOpen() || guild_board::cardOpen() || ware_card::isOpen())return;
    }
    if (cook_pot::wheel(*this, delta)) return; // 2.2.223: scrolls the cooking pot's bag
    if (skill_view::wheel(*this, delta)) return; // 2.2.18: zooms the skill trees
    // 2.2.15: the wheel over the bench's view zooms the piece.
    if (!m_mapOpen && m_voxelPanel && m_voxelPanel->isVisible() && m_voxelWidget->wheel(delta))
        return;
    if (m_mapOpen) {
        if (delta < 0)
            m_targetMapZoom *= 0.9f;
        else
            m_targetMapZoom /= 0.9f;
        if (m_targetMapZoom > MaximumMapZoom)
            m_targetMapZoom = MaximumMapZoom;
        if (m_targetMapZoom < 0.01f)
            m_targetMapZoom = 0.01f;
    } else {
        m_cameraDistance -= delta * CameraDistancePerWheelStep;
        if (m_cameraDistance < 0.0f)
            m_cameraDistance = 0.0f;
        if (m_cameraDistance > MaximumCameraDistance)
            m_cameraDistance = MaximumCameraDistance;
    }
}

bool GameController::isClassMasterNearby()
{
    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin(); it != m_world.m_creatures.end();
         ++it) {
        Creature *creature = it->second;
        if(!creature || creature==m_player || creature->m_entityData.hp<=0)continue;
        const auto &teacher=creature->m_entityData;
        const int role=m_player->m_entityData.classType;
        if(teacher.classType!=role && !(role==ClassRunekeeper && teacher.classType==ClassMage))continue;
        const bool master=teacher.appearance.appearanceFlags&(1<<AppearanceFlagClassMaster);
        const bool elder=legacy::memorial(*creature)==legacy::Retired && legacy::livelihood(*creature)==legacy::Mentor;
        const int ward=wollay::wardRole(*creature);
        const int hour=m_world.m_time/wollay::MarketHour;
        const bool practicing=(ward==wollay::Guard || ward==wollay::Scout || ward==wollay::Wayfarer) &&
            hour>=7 && hour<18 && !(wollay::wardActions(*creature)&(wollay::AtSupper|wollay::InDispute));
        if(!master && !elder && !practicing)continue;
        const plasma::Vector<3,float> offset(m_player->m_entityData.position-teacher.position);
        if(offset.squaredLength()<ClassMasterRangeSquared && !m_world.isHostile(m_player,creature) &&
           m_world.inRange(m_player->sightPosition(),creature->sightPosition(),true,4.5f))return true;
    }
    return false;
}

bool GameController::isCursorVisible()
{
    if (controls::editing() || (m_connected && m_remoteArrivalPending)) return true;
    if (escort_choice::isOpen() || downed::decisionOpen() || guild_board::cardOpen() || guild_board::menuOpen() || forge_review::isOpen() || ware_card::isOpen() || reedwake::isOpen() || choir::isOpen() || legacy::decisionOpen() || cook_give::isOpen() || cook_pot::isOpen() || sea_ships::yardOpen() || waystones::isOpen() || arena_view::isOpen()) return true;
    if (m_chatWidget && m_chatWidget->m_typeboxActive)
        return true;
    if (m_mapOpen || m_equipmentOpen || m_skillsOpen)
        return true;
    // A topic dialog (LocalConversation.inl) is answered with the pointer too.
    if (rumors::talkOpen()) return true; // 2.2.16: its glass card (TownRumorsView.inl drawTalk)
    if (m_conversationWidget && m_conversationWidget==m_dialogWidget && !m_dialogWidget->m_choices.empty() &&
        m_dialogWidget->getNode()->isVisible())
        return true;
    if (m_systemPanel->isVisible())
        return true;
    if (m_gameMenuOpen)
        return true;
    if (m_inventoryNode && m_inventoryNode->isVisible())
        return true;
    if (m_tradePanel && m_tradePanel->isVisible())
        return true;
    if (m_enchantPanel && m_enchantPanel->isVisible())
        return true;
    if (m_adaptionPanel && m_adaptionPanel->isVisible())
        return true;
    if (m_voxelPanel && m_voxelPanel->isVisible())
        return true;
    if (m_craftingNode && m_craftingNode->isVisible())
        return true;
    if (m_characterCreationScreen->isVisible() || m_characterListScreen->isVisible() || m_startScreen->isVisible() ||
        m_worldListScreen->isVisible() || m_connectScreen->isVisible() || m_worldCreationScreen->isVisible() ||
        m_optionsPanel->isVisible())
        return true;
    return false;
}

// Whether a box (from minimum to maximum, absolute block positions) is in range of the camera
// (measured flat from its centre) and not wholly outside one of the frustum's planes (tested at
// the corner furthest along the plane's normal).
bool GameController::isBoxVisible(const plasma::Vector<3, Fixed> &minimum, const plasma::Vector<3, Fixed> &maximum,
                                  float range)
{
    float rangeSquared = range * range;
    plasma::Vector<3, Fixed> center = (minimum + maximum) * Fixed(0.5);
    plasma::Vector<2, Fixed> offset;
    offset[0] = m_cameraPosition[0] - center[0];
    offset[1] = m_cameraPosition[1] - center[1];
    Fixed squaredDistance = offset.squaredLength();
    if (squaredDistance > Fixed(rangeSquared))
        return false;
    plasma::Vector<3, Fixed> low = minimum + plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0));
    plasma::Vector<3, float> lowPoint((float)low[0], (float)low[1], (float)low[2]);
    plasma::Vector<3, Fixed> high = maximum + plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0));
    plasma::Vector<3, float> highPoint((float)high[0], (float)high[1], (float)high[2]);
    for (int i = 0; i < 6; i++) {
        float x = m_frustum[i][0] <= 0.0f ? lowPoint[0] : highPoint[0];
        float y = m_frustum[i][1] <= 0.0f ? lowPoint[1] : highPoint[1];
        float z = m_frustum[i][2] <= 0.0f ? lowPoint[2] : highPoint[2];
        if (m_frustum[i][0] * x + m_frustum[i][1] * y + m_frustum[i][2] * z + m_frustum[i][3] < 0.0f)
            return false;
    }
    return true;
}

// Whether a sphere is in range of the camera and not wholly outside one of the frustum's planes.
bool GameController::isSphereVisible(const plasma::Vector<3, Fixed> &position, float radius, float range)
{
    plasma::Vector<3, Fixed> offset = m_cameraPosition - position;
    Fixed squaredDistance = offset.squaredLength();
    if (squaredDistance > Fixed(range * range))
        return false;
    plasma::Vector<3, Fixed> world = position + plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0));
    plasma::Vector<3, float> point((float)world[0], (float)world[1], (float)world[2]);
    for (int i = 0; i < 6; i++) {
        if (m_frustum[i][0] * point[0] + m_frustum[i][1] * point[1] + m_frustum[i][2] * point[2] + m_frustum[i][3] +
                radius <
            0.0f)
            return false;
    }
    return true;
}

bool GameController::hasHoveredTradeItem()
{
    return m_tradePanel->isVisible() && getHoveredSlot()[0] >= 0 && getHoveredSlot()[1] >= 0 &&
           m_player->m_inventory.m_inventoryTabs[getHoveredSlot()[0]][getHoveredSlot()[1]].quantity != 0;
}

// Learns formulas at a level: consumables selected by the level modulo four and five, the class's yarn and basic materials at level one, then a random armor formula for the class material and a weapon formula for the class. New characters and level changes call this function.
void GameController::learnFormulas(int level)
{
    Item item;
    item.level = level;
    item.rarity = ItemRarityWhite;
    item.material = 0;
    if (level % 4 == 1) {
        item.category = ItemCategoryConsumable;
        item.id = ConsumableLifePotion;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
    }
    if (level % 4 == 3) {
        item.category = ItemCategoryConsumable;
        item.id = ConsumableCactusPotion;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
    }
    if (level % 5 == 1) {
        item.category = ItemCategoryConsumable;
        item.id = ConsumableGinsengSoup;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
        item.category = ItemCategoryConsumable;
        item.id = ConsumablePineappleSlice;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
    }
    if (level % 5 == 2) {
        item.category = ItemCategoryConsumable;
        item.id = ConsumablePumpkinMuffin;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
    }
    if (level % 5 == 3) {
        item.category = ItemCategoryConsumable;
        item.id = ConsumableMushroomSpit;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
    }
    if (level % 5 == 4) {
        item.category = ItemCategoryConsumable;
        item.id = ConsumableSnowBerryMash;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
    }
    if (level == 1) {
        item.level = level;
        item.category = ItemCategoryMaterial;
        item.id = MaterialItemWaterFlask;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
        item.category = ItemCategoryMaterial;
        item.id = MaterialItemHeartflower;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
        if (m_player->m_entityData.classType == ClassRogue) {
            item.category = ItemCategoryMaterial;
            item.id = MaterialItemYarn;
            item.material = ItemMaterialCotton;
            item.level = 1;
            if (!m_player->knowsFormula(item))
                m_player->m_playerData->knownFormulas.push_back(item);
        }
        if (m_player->m_entityData.classType == ClassRanger || m_player->m_entityData.classType == ClassRunekeeper) {
            item.category = ItemCategoryMaterial;
            item.id = MaterialItemYarn;
            item.material = ItemMaterialLinen;
            item.level = 1;
            if (!m_player->knowsFormula(item))
                m_player->m_playerData->knownFormulas.push_back(item);
        }
        if (m_player->m_entityData.classType == ClassMage) {
            item.category = ItemCategoryMaterial;
            item.id = MaterialItemYarn;
            item.material = ItemMaterialSilk;
            item.level = 1;
            if (!m_player->knowsFormula(item))
                m_player->m_playerData->knownFormulas.push_back(item);
        }
        if (m_player->m_entityData.classType == ClassMage) {
            item.category = ItemCategoryMaterial;
            item.id = MaterialItemYarn;
            item.material = ItemMaterialSilk;
            item.level = 1;
            if (!m_player->knowsFormula(item))
                m_player->m_playerData->knownFormulas.push_back(item);
        }
        item.category = ItemCategoryMaterial;
        item.id = MaterialItemCube;
        item.material = ItemMaterialIron;
        item.level = 1;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
        item.category = ItemCategoryMaterial;
        item.id = MaterialItemCube;
        item.material = ItemMaterialWood;
        item.level = 1;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
        item.category = ItemCategoryMaterial;
        item.id = MaterialItemCube;
        item.material = ItemMaterialGold;
        item.level = 1;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
        item.category = ItemCategoryMaterial;
        item.id = MaterialItemCube;
        item.material = ItemMaterialSilver;
        item.level = 1;
        if (!m_player->knowsFormula(item))
            m_player->m_playerData->knownFormulas.push_back(item);
    }

    // A piece of armour of the class's material, its slot by the level.
    item.level = level;
    item.id = 0;
    item.modifier = rand() % FormulaModifierCount;
    switch (level % 4) {
    case 1:
        item.category = ItemCategoryChest;
        break;
    case 2:
        item.category = ItemCategoryFeet;
        break;
    case 3:
        item.category = ItemCategoryHands;
        break;
    case 0:
        item.category = ItemCategoryShoulder;
        break;
    }
    switch (m_player->m_entityData.classType) {
    case ClassWarrior:
        item.material = ItemMaterialIron;
        break;
    case ClassRunekeeper:
    case ClassRanger:
        item.material = ItemMaterialLinen;
        break;
    case ClassRogue:
        item.material = ItemMaterialCotton;
        break;
    case ClassMage:
        item.material = ItemMaterialSilk;
        break;
    }
    if (!m_player->knowsFormula(item))
        m_player->m_playerData->knownFormulas.push_back(item);

    // A weapon of the class, its kind by the level.
    item.category = ItemCategoryWeapon;
    item.modifier = rand() % 11;
    switch (m_player->m_entityData.classType) {
    case ClassRunekeeper:
        item.id = level % 2 == 0 ? WeaponMace : WeaponStaff;
        item.material = item.id == WeaponMace ? ItemMaterialIron : ItemMaterialWood;
        break;
    case ClassWarrior:
        item.material = ItemMaterialIron;
        switch (level % 3) {
        case 0:
            item.id = rand() % WarriorWeaponKinds + WeaponGreatsword;
            break;
        case 1:
            item.id = rand() % WarriorWeaponKinds;
            break;
        case 2:
            item.id = WeaponShield;
            break;
        }
        break;
    case ClassRanger:
        item.material = ItemMaterialWood;
        switch (level % 3) {
        case 0:
            item.id = WeaponBow;
            break;
        case 1:
            item.id = WeaponCrossbow;
            break;
        case 2:
            item.id = WeaponBoomerang;
            break;
        }
        break;
    case ClassRogue:
        item.material = ItemMaterialIron;
        switch (level % 3) {
        case 0:
            item.id = WeaponDagger;
            break;
        case 1:
            item.id = WeaponLongsword;
            break;
        case 2:
            item.id = WeaponFist;
            break;
        }
        break;
    case ClassMage:
        switch (level % 3) {
        case 0:
            item.id = WeaponStaff;
            item.material = ItemMaterialWood;
            break;
        case 1:
            item.id = WeaponWand;
            item.material = ItemMaterialWood;
            break;
        case 2:
            item.id = WeaponBracelet;
            item.material = rand() % 2 ? ItemMaterialSilver : ItemMaterialGold;
            break;
        }
        break;
    }
    if (!m_player->knowsFormula(item))
        m_player->m_playerData->knownFormulas.push_back(item);
}

// Reads a character database slot into creature, restores its drawn position and remembers its level and experience.
bool GameController::loadCharacter(int index,Creature *creature)
{
    if (creature == m_player) fresh_pickup::unseen().clear();
    m_world.enterRegions();
    const auto position=creature->m_entityData.position;
    BytesIO bytes;
    EnterCriticalSection(&m_charactersLock);
    const bool read=m_charactersDatabase.read(std::to_string(index),bytes);
    LeaveCriticalSection(&m_charactersLock);
    const bool ok=read && bytes.tryDecompress() && Serializer(&bytes).tryLoadCreature(creature);
    if(ok) {
        creature->m_entityData.position=position;creature->m_drawnPosition=position;
        creature->m_shownXp=creature->m_entityData.xp;creature->m_shownLevel=creature->m_entityData.level;
    }
    if(creature!=m_player) {
        creature->m_slotUnreadable=!ok;
        if(!ok){int expected=index;m_loadedCharacterSlot.compare_exchange_strong(expected,-1);}
    }
    m_world.leaveRegions();
    return ok;
}

// Reads saved world slot index (saveWorldInfo's layout): the name, seed and explored area, and the
// compressed voxels of the preview sprite when it has a size.
void GameController::loadWorldInfo(int index, WorldInfo *world)
{
    BytesIO catalog;
    bool found=false;
    if (!m_worldsDatabase.readOptional(std::to_string(index),catalog,found) || !found) return;
    int length=0;
    catalog.read(&length,sizeof(length));
    if (length<0 || length>catalog.size()-int(sizeof(length)+sizeof(world->m_seed))) return;
    world->m_name.resize(length);
    if (length) catalog.read(&world->m_name[0],length);
    catalog.read(&world->m_seed,sizeof(world->m_seed));
    // 2.2.20: the difficulty after the row's old fields (explored 0, preview size 0,0,0; addWorldInfo).
    world->m_difficulty=difficulty::readCatalog(catalog,int(sizeof(length))+length+int(sizeof(world->m_seed))+16);

    m_world.enterRegions();
    world->m_exploredArea=0;
    world_card::Visit visit;
    const auto owner=chartTraveler();
    const auto path="Save/map_"+world->m_name+".db";
    if (!owner.empty() && GetFileAttributesA(path.c_str())!=INVALID_FILE_ATTRIBUTES) {
        Database map; BytesIO bytes;
        // 2.2.20: only the explored area is read from the traveler's chart now; the one map tile it keeps is
        // no longer shown (the continent below replaces it).
        if (map.open(path) && PersonalMap::readPreview(map,owner,world->m_seed,bytes) && bytes.size()>=4) {
            bytes.read(&world->m_exploredArea,sizeof(world->m_exploredArea));
            visit=world_card::read(bytes);
        }
    }
    m_world.leaveRegions();
    // A host chart carries its own geography. Before charts had a return note,
    // look up an existing local world's generation markers without opening it for play.
    auto layout=world_card::Seas;
    if(visit.valid())layout=static_cast<world_card::Layout>(visit.layout);
    else world_card::savedLayout("Save/world_"+world->m_name+".db",layout);
    constexpr int alphaStart=8396928; // World::setup's original spawn column.
    int centerX=layout==world_card::Original?alphaStart:sea::StartX;
    int centerY=layout==world_card::Original?alphaStart:sea::StartY;
    bool visited=false;
    world->m_visit={};
    if(m_player && m_player->m_playerData) {
        const auto &places=m_player->m_playerData->worldPositions;
        const auto place=places.find({world->m_seed,world->m_name});
        if(place!=places.end()) {
            const auto &pos=place->second;
            const int x=int(pos[0]),y=int(pos[1]);
            if(x>=0 && y>=0 && x<BlocksPerWorld && y<BlocksPerWorld) {
                centerX=x;centerY=y;visited=true;
                if(visit.matches(x,y,int(pos[2])))world->m_visit=visit;
            }
        }
    }
    if(!world->m_preview || world->m_previewX!=centerX || world->m_previewY!=centerY ||
       world->m_previewLayout!=layout || world->m_travelerPin!=visited || world->m_previewSeed!=world->m_seed) {
        delete world->m_preview;
        world->m_preview=continent::build(m_device,world->m_seed,centerX,centerY,layout==world_card::Seas,visited);
        world->m_previewX=centerX;world->m_previewY=centerY;world->m_previewLayout=layout;
        world->m_travelerPin=visited;world->m_previewSeed=world->m_seed;
    }
}

std::string GameController::chartTraveler(bool *oldSlot)
{
    if (oldSlot) *oldSlot=false;
    if (!m_player || !m_player->m_entityData.name[0] || m_selectedCharacter<0 ||
        m_selectedCharacter>=int(m_characters.size())) return {};
    EnterCriticalSection(&m_charactersLock);
    auto owner=traveler::credential(m_charactersDatabase,m_selectedCharacter);
    if (oldSlot && !owner.empty()) {
        *oldSlot=traveler::preChartSlot(m_charactersDatabase,m_selectedCharacter);
    }
    LeaveCriticalSection(&m_charactersLock);
    return owner;
}

void GameController::refreshWorldPreviews()
{
    adoptCatalogRows(*this); // patch 743: worlds NovaServer's console made while the game was open
    for (int i=0;i<int(m_worlds.size());++i) loadWorldInfo(i,m_worlds[i]);
    updateWorldList();
}

void GameController::onBack()
{
    if (menuJobBusy()) return; // 2.2.18 (FREEZE K): a menu's catalog write is in flight
    if (m_worldCreationScreen->isVisible()) {
        m_worldCreationScreen->setVisible(false);
        m_worldListScreen->setVisible(true);
    } else if (m_worldListScreen->isVisible()) {
        m_worldListScreen->setVisible(false);
        m_characterListScreen->setVisible(true);
    } else if (m_characterCreationScreen->isVisible()) {
        m_characterCreationScreen->setVisible(false);
        m_characterListScreen->setVisible(true);
    } else if (m_characterListScreen->isVisible()) {
        m_characterListScreen->setVisible(false);
        m_startScreen->setVisible(true);
    } else if (m_connectScreen->isVisible()) {
        m_connectScreen->setVisible(false);
        m_worldListScreen->setVisible(true);
    }
}

void GameController::onChangeInventoryTab(void *widget)
{
    if (widget == m_tradeWidget)
        updateVendor();
}

void GameController::connectToServer()
{
    std::wstring address = m_serverAddressNode->getText(L"edit", true);
    if (!address.empty()) {
        m_connectScreen->setVisible(false);
        connect(narrowString(address));
    }
}

// Patch 724 (the player: "this is not how I wanted the hosting thing to work. Just make the host game button a
// toggle, and then I can click the world I want. If it's toggled on, it makes it an online lobby, and if
// it's off then it's just a singleplayer game like usual"): the world list's Host game button only
// switches. The world chosen from the list (or made new) opens online while it is on (hostWorld).
void GameController::hostGame()
{
    if (menuJobBusy() || m_connected || !m_worldListScreen->isVisible()) return;
    m_hostToggle = !m_hostToggle;
    m_connectionErrorNode->setText(L"");
    m_hostButton->setText(m_hostToggle ? L"Host game: On" : L"Host game: Off");
}

std::wstring GameController::hostCode()
{
    return m_connected && hosting::up() ? widenString(hosting::session().invitation.code) : std::wstring();
}

// A worker starts this PC's own server on the chosen world and has the home router open its port
// (Hosting.h); then the game joins that server like any guest. The join code is copied, said in the
// chat once the world appears, and shown in the pause menu.
void GameController::hostWorld(int seed, const std::string &name, int difficulty)
{
    if (menuJobBusy() || m_connected) return;
    // The button itself says what is happening while the server loads its world (some seconds to a minute).
    m_connectionErrorNode->setText(L"");
    m_hostButton->setText(L"Opening world...");
    auto error = std::make_shared<std::wstring>();
    startMenuJob([error, seed, name, difficulty] { return hosting::start(*error, seed, name, difficulty); }, [this, error](bool ok) {
        m_hostButton->setText(m_hostToggle ? L"Host game: On" : L"Host game: Off");
        if (!ok) {
            m_connectionErrorNode->setParent(m_worldListScreen);
            m_connectionErrorNode->setText(*error);
            return;
        }
        m_connectionErrorNode->setText(L"");
        m_connectionErrorNode->setParent(m_connectScreen);
        m_worldListScreen->setVisible(false);
        m_hostEntry = true;
        m_hostingOwn.store(true);
        connect("127.0.0.1");
        m_hostEntry = false;
        if (!m_connected) {
            m_hostingOwn.store(false);
            hosting::stop(false);
            return;
        }
        m_unsavedWorldDifficulty = -1; // the server made the world's save
        m_hostCodeCopied = clipboard::copy(widenString(hosting::session().invitation.code));
        m_hostCodePending = true; // said in the chat when the world appears (update)
    });
}

// The character list's Delete button: the selected character goes, the saved count ("num") is
// rewritten, its slot is erased and every later slot moves down by one.
void GameController::onDeleteCharacter()
{
    if (menuJobBusy()) return; // 2.2.18 (FREEZE K)
    if (m_selectedCharacter<0 || m_selectedCharacter>=int(m_characters.size())) return;
    // 2.2.18: the slot moves run on a worker (startMenuJob); the list changes when they are done.
    const int slot=m_selectedCharacter, count=int(m_characters.size());
    Creature *doomed=m_characters[slot];
    startMenuJob([this,slot,count] {
        EnterCriticalSection(&m_charactersLock);
        bool deleted=m_charactersDatabase.characterSlot(slot,count,nullptr);
        if(deleted){m_loadedCharacterSlot=-1;++m_travelerEpoch;}
        LeaveCriticalSection(&m_charactersLock);
        return deleted;
    },[this,doomed](bool deleted) {
        if (!deleted) return;
        auto it=std::find(m_characters.begin(),m_characters.end(),doomed);
        if (it==m_characters.end()) return;
        delete *it;
        m_characters.erase(it);
        refreshCharacterList();
    });
}

void GameController::onDeleteWorld()
{
    if (menuJobBusy()) return; // 2.2.18 (FREEZE K)
    const int index=m_selectedWorld, count=int(m_worlds.size());
    if (index<0 || index>=count) return;
    WorldInfo *doomed=m_worlds[index];
    const auto name=doomed->m_name;
    // Patch 743: a world the PC's own NovaServer has open is not deleted under it.
    if (dedicated::holds(doomed->m_seed,name)) {
        m_connectionErrorNode->setParent(m_worldListScreen);
        m_connectionErrorNode->setText(L"NovaServer has this world open. Stop the server before deleting it.");
        return;
    }
    // Legacy catalogs can contain differently seeded entries backed by the same filename.
    bool shared=false;
    for (int i=0;i<count;++i)
        if (i!=index && _stricmp(m_worlds[i]->m_name.c_str(),name.c_str())==0) shared=true;
    // 2.2.18: the catalog's slot moves and the file deletions run on a worker (startMenuJob).
    startMenuJob([this,index,count,name,shared] {
        if (!m_worldsDatabase.deleteWorldSlot(index,count)) return false;
        if (!shared) {
            DeleteFileA(("Save/world_"+name+".db").c_str());
            DeleteFileA(("Save/map_"+name+".db").c_str());
        }
        return true;
    },[this,doomed](bool ok) {
        if (!ok) return;
        auto it=std::find(m_worlds.begin(),m_worlds.end(),doomed);
        if (it==m_worlds.end()) return;
        const int at=int(it-m_worlds.begin());
        delete *it;
        m_worlds.erase(it);
        m_selectedWorld=(std::min)(at,int(m_worlds.size()));
        updateWorldList();
    });
}

void GameController::showConnectScreen()
{
    m_connectionErrorNode->setParent(m_connectScreen);
    m_connectScreen->setVisible(true);
    m_worldListScreen->setVisible(false);
    const auto remembered=m_serverAddress.empty()?server_address::last(m_charactersDatabase):m_serverAddress;
    m_serverAddressNode->setText(L"edit", widenString(remembered), true);
    m_connectionErrorNode->setText(L"edit", L"", true);
}

// The character creation's Create button: the player creature, named from the edit, becomes a new
// saved character at level 1 (the count "num" and the slot are written), and a copy of it joins
// the character list.
void GameController::onDoneCharacter()
{
    if (menuJobBusy()) return; // 2.2.18 (FREEZE K): a press while the slot is being written
    std::string name = narrowString(m_characterNameNode->getText(L"edit", true));
    strncpy_s(m_player->m_entityData.name,name.c_str(),_TRUNCATE);
    if (m_mortalJourney && m_player->m_playerData) { // 2.2.39: sworn on the creation screen (Lifeways.h)
        auto &life = m_player->m_playerData->lifeways;
        life.oath = lifeway::OathSworn; life.fromFirstDay = 1; life.oathDay = -1;
    }
    m_player->m_entityData.level = 1;
    int slot=int(m_characters.size());
    // 2.2.18 (FREEZE K): the record is made now, as persistCharacter makes it (a copy of the saved parts,
    // serialized and compressed); the new slot (characterSlot: the record, the chart mark and the
    // count in one transaction) is written by a worker while the button reads "Creating character...".
    const unsigned generation=m_travelerEpoch.load();
    auto record=std::make_shared<BytesIO>();
    {
        m_world.enterRegions();
        Creature *saved = new Creature(0);
        saved->m_entityData = m_player->m_entityData;
        if (combo::isMove(saved->m_entityData.currentAbility))
            saved->m_entityData.currentAbility = AbilityNone;
        saved->m_ridingStamina = m_player->m_ridingStamina;
        saved->unused119c = m_player->unused119c;
        saved->m_playerData = new Creature::PlayerData(*m_player->m_playerData);
        saved->m_inventory = m_player->m_inventory;
        m_world.leaveRegions();
        Serializer(record.get()).saveCreature(saved);
        delete saved;
        record->compress();
    }
    // The list's copy, taken at the press (the style panel stays live while the slot is written).
    Creature *character = new Creature(0);
    character->m_entityData = m_player->m_entityData;
    character->m_inventory = m_player->m_inventory;
    character->m_drawnPosition = character->m_entityData.position;
    character->m_playerData = new Creature::PlayerData;
    static_cast<Creature::CharacterStyle &>(*character->m_playerData) = *m_player->m_playerData;
    character->m_playerData->knownFormulas = m_player->m_playerData->knownFormulas;
    character->m_playerData->lifeways = m_player->m_playerData->lifeways; // 2.2.39: the card's oath seal
    m_createCharacterButton->setText(L"Creating character...");
    startMenuJob([this,slot,generation,record] {
        EnterCriticalSection(&m_charactersLock);
        bool ok=generation==m_travelerEpoch.load() && m_charactersDatabase.characterSlot(slot,slot,record.get());
        if (ok) ++m_travelerEpoch;
        LeaveCriticalSection(&m_charactersLock);
        return ok;
    },[this,slot,character](bool ok) {
        m_createCharacterButton->setText(L"Create Character");
        if (!ok) { delete character; return; }
        m_selectedCharacter=slot;
        m_loadedCharacterSlot=slot;
        m_player->m_countryVisit.reset();
        m_player->m_legacySeal={};
        if (m_characterCreationScreen->isVisible()) {
            m_characterCreationScreen->setVisible(false);
            m_worldListScreen->setVisible(true);
        }
        m_characters.push_back(character);
        refreshCharacterList();
        refreshWorldPreviews();
    });
}

void GameController::onDoneWorld()
{
    if (menuJobBusy()) return; // 2.2.18 (FREEZE K): a menu's catalog write is in flight
    m_worldCreationScreen->setVisible(false);
    m_cameraDistance = CreationCameraDistance;
    m_targetCameraDistance = CreationCameraDistance;
    m_targetCameraRotation = plasma::Vector<3, float>(CreationCameraPitch, 0.0f, WorldCreationCameraYaw);
    m_cameraRotation = m_targetCameraRotation;
    std::wstring name = m_worldNameNode->getText(L"edit", true);
    std::wstring seed = m_worldSeedNode->getText(L"edit", true);
    WorldInfo *world = new WorldInfo;
    // 2.2.20: a seed past 2147483647 failed the stream and became 2147483647 itself, so every long seed made the
    // same world (the player's "Testing A world" is 2147483647: the same land, towns and first floor each time). A seed
    // that does not fit is folded (FNV-1a of its digits) into a positive one instead.
    {
        // 2.2.222g: a seed left empty is drawn at random (1 to 999,999,999, as the box would take typed).
        if (seed.empty()) {
            LARGE_INTEGER ticks; QueryPerformanceCounter(&ticks);
            unsigned h=unsigned(ticks.QuadPart)^unsigned(ticks.QuadPart>>32)^unsigned(GetTickCount64())*0x9e3779b1u;
            h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; h*=0x297a2d39u; h^=h>>15;
            seed=std::to_wstring(h%999999999u+1u);
        }
        long long value=0; bool fits=!seed.empty() && seed.size()<=10;
        for (wchar_t c : seed) { if (c<L'0' || c>L'9') { fits=false; break; } if (fits) value=value*10+(c-L'0'); }
        if (fits && value<=2147483647LL) world->m_seed=int(value);
        else {
            unsigned h=2166136261u;
            for (wchar_t c : seed) { h^=unsigned(c); h*=16777619u; }
            world->m_seed=int(h&0x7fffffffu);
        }
    }
    world->m_name = narrowString(name);
    world->m_difficulty = difficulty::clampLevel(m_newWorldDifficulty);
    difficulty::creating().store(world->m_difficulty); // the new world's first setup keeps it (WorldDifficulty.h)
    adoptCatalogRows(*this); // patch 743: after any row NovaServer's console added meanwhile
    if (!addWorldInfo(world)) {
        delete world;
        m_worldCreationScreen->setVisible(true);
        return;
    }
    if (m_hostToggle) {
        // Patch 724: a new world made with the Host game toggle on opens online at once: the list comes
        // back (its Host button says the world is opening) and the server makes the world's first save.
        difficulty::creating().store(-1);
        m_unsavedWorldSeed = world->m_seed;
        m_unsavedWorldName = world->m_name;
        m_unsavedWorldDifficulty = world->m_difficulty;
        updateWorldList();
        m_worldListScreen->setVisible(true);
        hostWorld(world->m_seed, world->m_name, world->m_difficulty);
        return;
    }
    changeWorld(world->m_seed, world->m_name);
    updateWorldList();
}

void GameController::onEditCharacter()
{
    m_deleteCharacterButton->setVisible(true);
}

// 2.2.20: the creation screen's difficulty button: Story, Normal, Hard, Brutal, round again.
void GameController::onWorldDifficulty()
{
    m_newWorldDifficulty = (difficulty::clampLevel(m_newWorldDifficulty) + 1) % difficulty::Count;
    showWorldDifficulty();
}

// 2.2.39: the creation screen's mortal journey (Lifeways.h).
void GameController::onMortalJourney()
{
    m_mortalJourney = !m_mortalJourney;
    playSound(m_mortalJourney ? SoundMenuOpen2 : SoundMenuClose2);
    showMortalJourney();
}

void GameController::showMortalJourney()
{
    if (m_mortalJourneyButton)
        m_mortalJourneyButton->setText(m_mortalJourney ? L"Hardcore: On" : L"Hardcore: Off");
    // 2.2.222: one short line, centred over the 300-pixel toggle, so it never runs off the screen edge.
    if (m_mortalJourneyNote)
        m_mortalJourneyNote->setText(m_mortalJourney ? L"Death is permanent for this character." : L"");
}

void GameController::showWorldDifficulty()
{
    const int level = difficulty::clampLevel(m_newWorldDifficulty);
    if (m_worldDifficultyTitle) m_worldDifficultyTitle->setText(std::wstring(L"Difficulty: ") + difficulty::name(level));
    if (!m_worldDifficultyNode) return;
    m_worldDifficultyNode->setText(difficulty::blurb(level));
    float rgb[3];
    difficulty::color(level, rgb);
    for (plasma::Node *child : m_worldDifficultyNode->m_children) {
        if (!child->getShape() || child->getShape()->getType() != plasma::SHAPE_TEXT) continue;
        auto *ink = static_cast<plasma::TextShape *>(child->getShape());
        ink->m_color = plasma::Vector<4, float>(.35f + .65f * rgb[0], .35f + .65f * rgb[1], .35f + .65f * rgb[2], 1.0f);
        ink->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    layOutWorldDifficulty();
}

void GameController::layOutWorldDifficulty()
{
    if(!m_worldDifficultyButton || !m_worldDifficultyTitle || !m_worldDifficultyNode)return;
    auto *heading=m_worldDifficultyTitle->getShape();
    auto *detail=m_worldDifficultyNode->getShape();
    const auto t0=heading->getMinimum(),t1=heading->getMaximum();
    const auto d0=detail->getMinimum(),d1=detail->getMaximum();
    constexpr float gap=7.f,padY=10.f,padX=15.f;
    const float titleH=t1[1]-t0[1],detailH=d1[1]-d0[1];
    const float height=titleH+gap+detailH+2.f*padY;
    const float width=(std::max)(280.f,(std::max)(t1[0]-t0[0],d1[0]-d0[0])+2.f*padX);
    const float cx=m_windowWidth*.5f,top=float(m_windowHeight-134)-height;
    auto *widget=m_worldDifficultyButton->widget();
    widget->resizeTo(width,height,true); widget->moveTo(cx-width*.5f,top,true);
    auto move=[&](plasma::Node *node,float x,float y){
        auto *pose=node->transformation(); pose->m_translation=plasma::Vector<2,float>(x,y);
        pose->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    };
    move(m_worldDifficultyTitle,cx-(t0[0]+t1[0])*.5f,top+padY-t0[1]);
    move(m_worldDifficultyNode,cx-(d0[0]+d1[0])*.5f,top+padY+titleH+gap-d0[1]);
}

void GameController::onEditWorld()
{
    m_deleteWorldButton->setVisible(true);
}

void GameController::onKeyTyped(char character)
{
    if (!m_engine->getFocusWidget() && m_chatWidget->m_typeboxActive)
        m_chatWidget->typeCharacter(character);
}

// The character list's Select button: a saved character is loaded into the player and the game
// starts; the empty slot opens the character creation with the player reset to a new warrior.
void GameController::onSelectCharacter()
{
    if (menuJobBusy()) return; // 2.2.18 (FREEZE K): a menu's catalog write is in flight
    // 2.2.39: a mortal journey that has ended is remembered on the list, not played (Lifeways.h).
    if (m_selectedCharacter >= 0 && m_selectedCharacter < (int)m_characters.size() &&
        !m_characters[m_selectedCharacter]->m_slotUnreadable && lifeway::ended(*m_characters[m_selectedCharacter])) {
        playSound(SoundMenuClose2);
        return;
    }
    ++m_travelerEpoch;
    m_loadedCharacterSlot=-1;
    const bool existing=m_selectedCharacter>=0 && m_selectedCharacter<int(m_characters.size());
    if(existing) {
        auto *card=m_characters[m_selectedCharacter];
        // Try a previously unreadable card again. Keep the list visible on a busy or incomplete save.
        if(card->m_slotUnreadable && !loadCharacter(m_selectedCharacter,card)) {playSound(SoundMenuClose2);return;}
        if(lifeway::ended(*card))return;
        if(!loadCharacter(m_selectedCharacter,m_player)) {
            card->m_slotUnreadable=true;playSound(SoundMenuClose2);return;
        }
        if(lifeway::ended(*m_player)) {loadCharacter(m_selectedCharacter,card);return;}
        m_loadedCharacterSlot=m_selectedCharacter;
    }
    fireside::reset();
    travel_ui::reset();
    m_characterListScreen->setVisible(false);
    if (existing) {
        refreshWorldPreviews();
        m_worldListScreen->setVisible(true);
    } else {
        // Camera yaw 0 and the reset body (yaw 0, below) face each other (MenuBackdrop.h has the
        // conventions). 2.2.10: on the menu set the camera takes the set's framed shot.
        m_cameraDistance = CreationCameraDistance;
        m_targetCameraDistance = CreationCameraDistance;
        m_targetCameraRotation = plasma::Vector<3, float>(CreationCameraPitch, 0.0f, 0.0f);
        if (menu_backdrop::live().load()) {
            menu_backdrop::turn() = 0.f;
            m_cameraDistance = m_targetCameraDistance = menu_backdrop::FrameDistance;
            m_targetCameraRotation = plasma::Vector<3, float>(float(menu_backdrop::FramePitch), 0.0f, menu_backdrop::viewYaw(m_world));
        }
        m_cameraRotation = m_targetCameraRotation;
        m_characterCreationScreen->setVisible(true);
        m_player->reset();
        m_player->m_entityData.name[0] = 0;
        m_player->m_entityData.hostilityType = HostilityPlayer;
        m_player->m_entityData.rotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        m_player->m_entityData.velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        m_player->m_entityData.flags = 0;
        m_player->m_entityData.multipliers.damage = 1.0f;
        m_player->m_entityData.level = 1;
        m_player->m_entityData.hp = m_player->maxHP();
        m_player->m_entityData.equipment.weaponRight.category = ItemCategoryWeapon;
        m_player->m_entityData.equipment.weaponRight.id = WeaponSword;
        m_player->m_entityData.equipment.weaponRight.material = ItemMaterialIron;
        m_player->m_entityData.equipment.weaponLeft.category = ItemCategoryWeapon;
        m_player->m_entityData.equipment.weaponLeft.id = WeaponSword;
        m_player->m_entityData.equipment.weaponLeft.material = ItemMaterialIron;
        m_player->m_entityData.equipment.chest.material = ItemMaterialIron;
        m_player->m_entityData.hostilityType = HostilityPlayer;
        m_player->m_entityData.classType = ClassWarrior;
        delete m_player->m_playerData;
        m_player->m_playerData = new Creature::PlayerData;
        m_characterNameNode->setText(L"");
        m_characterStyleWidget->reset();
        m_characterStyleWidget->updateCreature(false);
        m_mortalJourney = false; // 2.2.39: every new character starts unsworn
        showMortalJourney();
    }
}

void GameController::onSelectWorld()
{
    if (menuJobBusy()) return; // 2.2.18 (FREEZE K): a menu's catalog write is in flight
    // Patch 743: a world the PC's own NovaServer has open is joined there (as the Host toggle joins the
    // server the game starts), never opened a second time beside it.
    if (m_selectedWorld >= 0 && m_selectedWorld < (int)m_worlds.size() && !m_connected &&
        dedicated::holds(m_worlds[m_selectedWorld]->m_seed, m_worlds[m_selectedWorld]->m_name)) {
        m_connectionErrorNode->setText(L"");
        m_connectionErrorNode->setParent(m_connectScreen);
        m_worldListScreen->setVisible(false);
        m_hostEntry = true; // a friend's code stays in the connect box
        connect("127.0.0.1");
        m_hostEntry = false;
        if (!m_connected)
            m_connectionErrorNode->setText(L"NovaServer on this PC has that world open but is not ready yet. Try again in a moment.");
        return;
    }
    // Patch 724: with the Host game toggle on, a world of the list opens as an online lobby.
    if (m_hostToggle && m_selectedWorld >= 0 && m_selectedWorld < (int)m_worlds.size()) {
        const WorldInfo *picked = m_worlds[m_selectedWorld];
        hostWorld(picked->m_seed, picked->m_name, unsavedDifficulty(picked->m_seed, picked->m_name));
        return;
    }
    // A world this game hosted a moment ago is still being saved by its server: that finishes first.
    if (m_selectedWorld >= 0 && m_selectedWorld < (int)m_worlds.size()) hosting::awaitServerEnd(16000);
    m_worldListScreen->setVisible(false);
    m_cameraDistance = CreationCameraDistance;
    m_targetCameraDistance = CreationCameraDistance;
    m_targetCameraRotation = plasma::Vector<3, float>(CreationCameraPitch, 0.0f, WorldCreationCameraYaw);
    m_cameraRotation = m_targetCameraRotation;
    if (m_selectedWorld >= 0 && m_selectedWorld < (int)m_worlds.size()) {
        WorldInfo *world = m_worlds[m_selectedWorld];
        if (unsavedDifficulty(world->m_seed, world->m_name) >= 0) {
            difficulty::creating().store(m_unsavedWorldDifficulty);
            m_unsavedWorldDifficulty = -1;
        }
        changeWorld(world->m_seed, world->m_name);
    } else {
        m_worldCreationScreen->setVisible(true);
        m_newWorldDifficulty = difficulty::Normal; // 2.2.20: each new world starts at Normal
        showWorldDifficulty();
        // 2.2.10: a loaded character kept its saved facing, often away from the camera. A body
        // faces the camera when its yaw equals the camera's (MenuBackdrop.h), so it takes the
        // camera's yaw: 180 off the set, the set's framed shot on it.
        m_player->m_entityData.rotation[2] = float(WorldCreationCameraYaw);
        if (menu_backdrop::live().load()) {
            m_player->m_entityData.rotation[2] = menu_backdrop::faceYaw(m_world);
            menu_backdrop::turn() = 0.f;
            m_cameraDistance = m_targetCameraDistance = menu_backdrop::FrameDistance;
            m_targetCameraRotation = plasma::Vector<3, float>(float(menu_backdrop::FramePitch), 0.0f, menu_backdrop::viewYaw(m_world));
            m_cameraRotation = m_targetCameraRotation;
        }
    }
}

void GameController::onToggleWorlds()
{
    if (menuJobBusy()) return; // 2.2.18 (FREEZE K): a menu's catalog write is in flight
    m_showMultiplayerWorlds = !m_showMultiplayerWorlds;
    if (m_showMultiplayerWorlds)
        m_worldListButton->setText(L"Singleplayer worlds...");
    else
        m_worldListButton->setText(L"Multiplayer worlds...");
    updateWorldList();
}

// The squared distance of two world positions, in blocks.
static inline float distanceSquared(const plasma::Vector<3, Fixed> &a, const plasma::Vector<3, Fixed> &b)
{
    plasma::Vector<3, float> difference(a - b);
    return difference[0] * difference[0] + difference[1] * difference[1] + difference[2] * difference[2];
}

// Nothing beyond 100 blocks; the volume falls linearly with the distance and the sound is panned
// by the position's x in view space. The file is looked up by name (the path prefix is empty).
void GameController::playSound(int sound, const plasma::Vector<3, Fixed> &position, float volume, float speed)
{
    // 2.2.222d (the player: "it sounds like a blaster and someone hitting something with a hammer. It's out
    // of place"): behind the menus the world is heard only as water (the falls' roar is its own
    // ambience); fights, smithies, voices and birds out in the menu world are silent. Menu clicks
    // (played at the camera) still sound.
    if (menu_backdrop::live().load() && position != m_cameraPosition && sound != SoundWaterSplash01 &&
        sound != SoundWatersplash)
        return;
    const float earDistanceSq = distanceSquared(position, m_cameraPosition);
    if (earDistanceSq > 10000.f) return;
    // Patch 713 (the player: "I still hear ... the shitty bird sound effect"): no bird, owl, crow or cricket of the
    // surface is heard under rock. The town's birds overhead called through into its dungeon wherever the
    // sightline test below found no ceiling between them and the listener.
    if (m_fieldSoundscape.underground && ((sound >= SoundBird1 && sound <= SoundOwl2) || sound == ecology::CrowVoice))
        return;
    if (m_player && position != m_cameraPosition && m_world.ceilingBetween(m_player->sightPosition(), position))
        return;
    volume *= 1.f - std::sqrt(earDistanceSq) / 100.f;
    if(workshop::voice(sound) && m_player) {
        const auto ear=m_player->sightPosition();
        const float distance=std::sqrt(distanceSquared(position,ear));
        const float reach=sound==workshop::Iron?46.f:sound==workshop::Cooper?33.f:12.f;
        if(distance>=reach)return;
        const float fall=1.f-distance/reach;
        volume*=fall*(.52f+.48f*fall);
        // A closed wall softens the source; the listener can still follow the
        // near sound through an open doorway. The final bearing stays spatial.
        // Patch 713: a workshop behind a closed wall is not heard at all (it was a quarter as loud: banging
        // from nowhere in every town street).
        if(distance>3 && !m_world.inRange(ear,position,true,reach))return;
    }
    {
        // Musical and tonal voices are heard only from a source the listener
        // can see close by: within reach and in the open sightline (2.2.5:
        // bells, horns and chords 96/64 -> 32 blocks, the minstrel 40 -> 20).
        // The sky whale's song is retired; it came from a silhouette 320+
        // blocks away. Roost and legend animal calls keep their 40 blocks.
        float reach=0.f;
        switch(sound) {
        case legends::CloudWhaleSong: return;
        case choir::AnswerSong: reach=120.f;break; // patch 726: the whale beside the Whale's Rest
        case omen::WindglassChord: case omen::FerryBell: case redwatch::Horn: case sky::stars::Chime:
        case wollay::LanrisEyeRing: case wollay::FieldReedNote: case SoundMagic0256: reach=32.f;break;
        case lifeway::LuteNote: case lifeway::DrumBeat: reach=36.f;break; // 2.2.39: a set carries across a square
        case wollay::WardBellPeal: reach=48.f;break;
        case local::ReedVoice: reach=20.f;break;
        case ecology::HartVoice: case ecology::MothVoice: case legends::CindertrailCall: reach=40.f;break;
        default:break;
        }
        if(reach>0.f) {
            if(!m_player)return;
            const auto ear=m_player->sightPosition();
            const float distance=std::sqrt(distanceSquared(position,ear));
            if(distance>=reach)return;
            const plasma::Vector<3,float> toward(position-ear);
            // The emitter itself may sit inside its bell frame or crane, so the
            // sightline only has to reach the last couple of blocks.
            if(distance>6.f && m_world.rayLength(ear,toward*(1.f/distance),distance,false,false)<distance-2.5f)return;
        }
    }
    if(sound>=scar_strata::FirstVoice && sound<scar_strata::FirstVoice+scar_strata::VoiceCount) {
        if(!m_player || !m_world.interactionLine(m_player->sightPosition(),position,scar_strata::Hearing))return;
        const float distance=std::sqrt(distanceSquared(position,m_player->sightPosition()));
        volume*=std::clamp((scar_strata::Hearing-distance)/16.f,0.f,1.f);
    }
    // 2.2.222 (the player: "really loud bird chirps in the main menu that feel out of place"): the menu
    // world's birds keep quiet.
    if (menu_backdrop::live().load() && sound>=SoundBird1 && sound<=SoundBird3) return;
    if (m_player && m_player->m_ecoCovered && distanceSquared(position,m_player->m_entityData.position)>16.f &&
        ((sound>=SoundBird1 && sound<=SoundBird3) || sound==SoundStep2 || sound==SoundStepWater)) {
        volume*=.43f; speed*=.9f;
    }
    std::string path;
    int id = 0;
    if (cries::voice(sound)) // 2.2.18: an enemy's own roar or war cry, synthesised once (FoeCries.h)
        id = cries::load(*m_audio, sound);
    else if (spellsound::sound(sound)) // 2.2.19: a mage school's cast or impact (SpellSounds.h)
        id = spellsound::load(*m_audio, sound);
    else
    switch (sound) {
    case SoundHit:
        id = m_audio->soundId(path + "hit.wav");
        break;
    case SoundBlade1:
        id = m_audio->soundId(path + "blade1.wav");
        break;
    case SoundBlade2:
        id = m_audio->soundId(path + "blade2.wav");
        break;
    case SoundHitArrow:
        id = m_audio->soundId(path + "hit-arrow.wav");
        break;
    case field_sound::Stone: case field_sound::Brass: case field_sound::Pool: case field_sound::Root:
    case field_sound::Cinder: case field_sound::Paper: case field_sound::Reed: case field_sound::Rime:
    case field_sound::Sand: case field_sound::Bark: case field_sound::Cork: case field_sound::Ratchet:
    case field_sound::BrokenThread: case field_sound::WingNet: case field_sound::Ladle: case field_sound::Bowl:
    case field_sound::IceFace: case field_sound::Wake:
        id=m_audio->soundId(field_sound::file(sound));
        break;
    case SoundHitArrowCritical:
        id = m_audio->soundId(path + "hit-arrow-critical.wav");
        break;
    case SoundLongBlade1:
        id = m_audio->soundId(path + "long-blade1.wav");
        break;
    case SoundLongBlade2:
        id = m_audio->soundId(path + "long-blade2.wav");
        break;
    case SoundSmash1:
        id = m_audio->soundId(path + "smash1.wav");
        break;
    case SoundHit1:
        id = m_audio->soundId(path + "hit1.wav");
        break;
    case SoundHit2:
        id = m_audio->soundId(path + "hit2.wav");
        break;
    case SoundPunch1:
        id = m_audio->soundId(path + "punch1.wav");
        break;
    case SoundPunch2:
        id = m_audio->soundId(path + "punch2.wav");
        break;
    case SoundPunch282:
        id = m_audio->soundId(path + "punch2.wav");
        break;
    case SoundSlamGround:
        id = m_audio->soundId(path + "slam-ground.wav");
        break;
    case SoundSmashHit2:
        id = m_audio->soundId(path + "smash-hit2.wav");
        break;
    case SoundSmashJump:
        id = m_audio->soundId(path + "smash-jump.wav");
        break;
    case SoundSwordHit03:
        id = m_audio->soundId(path + "sword-hit03.wav");
        break;
    case SoundBlock:
        id = m_audio->soundId(path + "block.wav");
        break;
    case SoundShieldSlam:
        id = m_audio->soundId(path + "shield-slam.wav");
        break;
    case SoundSwing:
        id = m_audio->soundId(path + "swing.wav");
        break;
    case SoundShieldSwing:
        id = m_audio->soundId(path + "shield-swing.wav");
        break;
    case SoundSwingSlow:
        id = m_audio->soundId(path + "swing-slow.wav");
        break;
    case SoundSwingSlow2:
        id = m_audio->soundId(path + "swing-slow2.wav");
        break;
    case SoundSwirl:
        id = m_audio->soundId(path + "swirl.wav");
        break;
    case SoundSalvo2:
        id = m_audio->soundId(path + "salvo2.wav");
        break;
    case SoundRoll:
        id = m_audio->soundId(path + "roll.wav");
        break;
    case SoundDestroy2:
        id = m_audio->soundId(path + "destroy2.wav");
        break;
    case SoundArrowDestroy:
        id = m_audio->soundId(path + "arrow-destroy.wav");
        break;
    case SoundPoweredProjectileHit:
        id = m_audio->soundId(path + "blade1.wav");
        break;
    case SoundPunch221:
        id = m_audio->soundId(path + "punch2.wav");
        break;
    case SoundCry:
        id = m_audio->soundId(path + "cry.wav");
        break;
    case SoundLevelUp2:
        id = m_audio->soundId(path + "levelup2.wav");
        break;
    case SoundMissionComplete:
        id = m_audio->soundId(path + "missioncomplete.wav");
        break;
    case SoundWaterSplash01:
        id = m_audio->soundId(path + "water-splash01.wav");
        break;
    case SoundStep2:
        id = m_audio->soundId(path + "step2.wav");
        break;
    case SoundStepWater:
        id = m_audio->soundId(path + "step-water.wav");
        break;
    case SoundStepWater2:
        id = m_audio->soundId(path + "step-water2.wav");
        break;
    case SoundStepWater3:
        id = m_audio->soundId(path + "step-water3.wav");
        break;
    case SoundChannel2:
        id = m_audio->soundId(path + "channel2.wav");
        break;
    case SoundChannelHit:
        id = m_audio->soundId(path + "channel-hit.wav");
        break;
    case SoundFireball:
        id = m_audio->soundId(path + "fireball.wav");
        break;
    case SoundFireHit:
        id = m_audio->soundId(path + "fire-hit.wav");
        break;
    case SoundAbsorb:
        id = m_audio->soundId(path + "absorb.wav");
        break;
    case SoundManashield:
        id = m_audio->soundId(path + "manashield.wav");
        break;
    case SoundBulwark:
        id = m_audio->soundId(path + "bulwark.wav");
        break;
    case wollay::LanrisEyeRing:
        id=m_audio->soundId("lanris-eye.wav");
        break;
    case SoundMagic02:
        id = m_audio->soundId(path + "magic02.wav");
        break;
    case SoundWatersplash:
        id = m_audio->soundId(path + "watersplash.wav");
        break;
    case SoundWatersplashHit:
        id = m_audio->soundId(path + "watersplash-hit.wav");
        break;
    case SoundExplosion:
        id = m_audio->soundId(path + "Explosion.wav");
        break;
    case SoundLichScream:
        id = m_audio->soundId(path + "lich-scream.wav");
        break;
    case SoundDrink2:
        id = m_audio->soundId(path + "drink2.wav");
        break;
    case SoundPickup:
        id = m_audio->soundId(path + "pickup.wav");
        break;
    case SoundDisenchant2:
        id = m_audio->soundId(path + "disenchant2.wav");
        break;
    case SoundUpgrade2:
        id = m_audio->soundId(path + "upgrade2.wav");
        break;
    case SoundHumanVoice01:
        id = m_audio->soundId(path + "human-voice01.wav");
        break;
    case SoundHumanVoice02:
        id = m_audio->soundId(path + "human-voice02.wav");
        break;
    case SoundGate:
        id = m_audio->soundId(path + "gate.wav");
        break;
    case SoundLever:
        id = m_audio->soundId(path + "lever.wav");
        break;
    case SoundSpikeTrap:
        id = m_audio->soundId(path + "spike-trap.wav");
        break;
    case SoundFireTrap:
        id = m_audio->soundId(path + "fire-trap.wav");
        break;
    case SoundMagic0256:
        id = m_audio->soundId(path + "magic02.wav");
        break;
    case SoundCharge2:
        id = m_audio->soundId(path + "charge2.wav");
        break;
    case SoundDrop:
        id = m_audio->soundId(path + "drop.wav");
        break;
    case SoundDropCoin:
        id = m_audio->soundId(path + "drop-coin.wav");
        break;
    case SoundDropItem:
        id = m_audio->soundId(path + "drop-item.wav");
        break;
    case SoundElfMaleGroan:
        id = m_audio->soundId(path + "male-groan.wav");
        break;
    case SoundElfFemaleGroan:
        id = m_audio->soundId(path + "female-groan.wav");
        break;
    case SoundHumanMaleGroan:
        id = m_audio->soundId(path + "male-groan.wav");
        break;
    case SoundHumanFemaleGroan:
        id = m_audio->soundId(path + "female-groan.wav");
        break;
    case SoundGoblinMaleGroan:
        id = m_audio->soundId(path + "goblin-male-groan.wav");
        break;
    case SoundGoblinFemaleGroan:
        id = m_audio->soundId(path + "goblin-female-groan.wav");
        break;
    case SoundLizardMaleGroan:
        id = m_audio->soundId(path + "lizard-male-groan.wav");
        break;
    case SoundLizardFemaleGroan:
        id = m_audio->soundId(path + "lizard-female-groan.wav");
        break;
    case SoundDwarfMaleGroan:
        id = m_audio->soundId(path + "dwarf-male-groan.wav");
        break;
    case SoundDwarfFemaleGroan:
        id = m_audio->soundId(path + "dwarf-female-groan.wav");
        break;
    case SoundOrcMaleGroan:
        id = m_audio->soundId(path + "orc-male-groan.wav");
        break;
    case SoundOrcFemaleGroan:
        id = m_audio->soundId(path + "orc-female-groan.wav");
        break;
    case SoundUndeadMaleGroan:
        id = m_audio->soundId(path + "undead-male-groan.wav");
        break;
    case SoundUndeadFemaleGroan:
        id = m_audio->soundId(path + "undead-female-groan.wav");
        break;
    case SoundFrogmanMaleGroan:
        id = m_audio->soundId(path + "frogman-male-groan.wav");
        break;
    case SoundFrogmanFemaleGroan:
        id = m_audio->soundId(path + "frogman-female-groan.wav");
        break;
    case SoundMonsterGroan:
        id = m_audio->soundId(path + "monster-groan.wav");
        break;
    case SoundTrollGroan:
        id = m_audio->soundId(path + "troll-groan.wav");
        break;
    case SoundZombieGroan:
        id = m_audio->soundId(path + "zombie-groan.wav");
        break;
    case SoundSlimeGroan:
        id = m_audio->soundId(path + "slime-groan.wav");
        break;
    case SoundMoleGroan:
        id = m_audio->soundId(path + "mole-groan.wav");
        break;
    case SoundMenuOpen2:
        id = m_audio->soundId(path + "menu-open2.wav");
        break;
    case SoundMenuClose2:
        id = m_audio->soundId(path + "menu-close2.wav");
        break;
    case SoundMenuSelect:
        id = m_audio->soundId(path + "menu-select.wav");
        break;
    case SoundMenuTab:
        id = m_audio->soundId(path + "menu-tab.wav");
        break;
    case SoundMenuGrabItem:
        id = m_audio->soundId(path + "menu-grab-item.wav");
        break;
    case SoundMenuDropItem:
        id = m_audio->soundId(path + "menu-drop-item.wav");
        break;
    case SoundCraft:
        id = m_audio->soundId(path + "craft.wav");
        break;
    case SoundCraftProc:
        id = m_audio->soundId(path + "craft-proc.wav");
        break;
    case SoundBird1:
        id = m_audio->soundId(path + "bird1.wav");
        break;
    case SoundBird2:
        id = m_audio->soundId(path + "bird2.wav");
        break;
    case SoundBird3:
        id = m_audio->soundId(path + "bird3.wav");
        break;
    case SoundOwl1:
        id = m_audio->soundId(path + "owl1.wav");
        break;
    case SoundOwl2:
        id = m_audio->soundId(path + "owl2.wav");
        break;
    case SoundCricket1:
        id = m_audio->soundId(path + "cricket1.wav");
        break;
    case heights::FirstNaturalVoice: case heights::FirstNaturalVoice+1:
    case heights::FirstNaturalVoice+2: case heights::FirstNaturalVoice+3:
        id=m_audio->soundId(heights::naturalVoiceFiles[sound-heights::FirstNaturalVoice]);
        break;
    case scar_strata::FirstVoice: case scar_strata::FirstVoice+1: case scar_strata::FirstVoice+2:
    case scar_strata::FirstVoice+3: case scar_strata::FirstVoice+4: case scar_strata::FirstVoice+5:
    case scar_strata::FirstVoice+6: case scar_strata::FirstVoice+7: case scar_strata::FirstVoice+8:
    case scar_strata::FirstVoice+9:
        id=m_audio->soundId(scar_strata::Voice[sound-scar_strata::FirstVoice]);break;
    case basin_craft::firstSound: case basin_craft::firstSound+1:
    case basin_craft::firstSound+3: case basin_craft::firstSound+4: case basin_craft::firstSound+5:
        id=m_audio->soundId(basin_craft::sounds[sound-basin_craft::firstSound]);
        break;
    case wollay::ArchivePaper:
        id=m_audio->soundId("archive-turning-leaves.wav");
        break;
    case local::ReedVoice:
        id=m_audio->soundId("reedwake-reed.wav");break;
    case bellcasting::Bronze:
        id=m_audio->soundId("archive-founders-bell.wav");
        break;
    case remedies::CorkSound:id=m_audio->soundId("herbalist-cork.wav");break;
    case remedies::LinenSound:id=m_audio->soundId("herbalist-linen.wav");break;
    case remedies::CupSound:id=m_audio->soundId("herbalist-cup.wav");break;
    case pitchcourt::Bass:
        id=m_audio->soundId("archive-bass-flue.wav");
        break;
    case pitchcourt::Treble:
        id=m_audio->soundId("archive-treble-flue.wav");
        break;
    case pitchcourt::Release:
        id=m_audio->soundId("archive-reed-backwash.wav");
        break;
    case wollay::FoundryPumpStroke:
        id=m_audio->soundId("reedbed-foundry-pump.wav");
        break;
    case wollay::WardBellPeal:
        id=m_audio->soundId("waybell-peal.wav");
        break;
    case ecology::HartVoice:
        id=m_audio->soundId("lantern-hart-call.wav");
        break;
    case ecology::MothVoice:
        id=m_audio->soundId("briar-moth-wings.wav");
        break;
    case ecology::CrowVoice: // 2.2.9
        id=m_audio->soundId("nova-crow-caw.wav");
        break;
    case sky::stars::Chime:
        id=m_audio->soundId("meridian-vault-chime.wav");
        break;
    case legends::CoilBowwash:
        id=m_audio->soundId("sounding-coil-bowwash.wav");
        break;
    case journey::KnifeTurn: id=m_audio->soundId("nova-ford-turn.wav");break;
    case journey::RiftingStone: id=m_audio->soundId("nova-ford-fault.wav");break;
    case journey::CutRush: id=m_audio->soundId("nova-ford-cut.wav");break;
    case workshop::Cooper:id=m_audio->soundId("nova-coopers-hoop.wav");break;
    case workshop::Iron:id=m_audio->soundId("nova-smiths-face.wav");break;
    case workshop::Linen:id=m_audio->soundId("nova-linen-fold.wav");break;
    case journey::HammerWeight: id=m_audio->soundId("nova-ford-hammer.wav");break;
    case journey::BarkSplit: id=m_audio->soundId("nova-ford-splinter.wav");break;
    case journey::SkippingShaft: id=m_audio->soundId("nova-ford-skip.wav");break;
    case choir::AnswerSong: // patch 726: the sky whale answers the choir bird
    case legends::CloudWhaleSong:
        id=m_audio->soundId("cloud-whale-song.wav");
        break;
    case canvas::CleatSound:
        id=m_audio->soundId("una-canvas-cleat.wav");
        break;
    case legends::DragonDownstroke:
        id=m_audio->soundId("ridge-wing-downstroke.wav");
        break;
    case legends::DragonExhale:
        id=m_audio->soundId("ridge-dragon-exhale.wav");
        break;
    case legends::CindertrailCall:
        id=m_audio->soundId("cindertrail-call.wav");
        break;
    case legacy::SlingCloth:
        id=m_audio->soundId("lifting-the-travel-cloak.wav");
        break;
    case voices::GroveLeafTurn:
        id=m_audio->soundId("knotted-grove-leaf-turn.wav");
        break;
    case redwatch::Horn:
        id=m_audio->soundId("red-watch-horn.wav");
        break;
    case wollay::FieldReedNote:
        id=m_audio->soundId("field-reed-note.wav");
        break;
    case lifeway::LuteNote: // 2.2.39 (Lifeways.h)
        id=m_audio->soundId("nova-lute-pluck.wav");
        break;
    case lifeway::DrumBeat:
        id=m_audio->soundId("nova-hand-drum.wav");
        break;
    case omen::WindglassChord:
        id=m_audio->soundId("windglass-chord.wav");
        break;
    case omen::FerryBell:
        id=m_audio->soundId("soundings-bell.wav");
        break;
    case journey::DawnWhisper: case journey::NightWhisper: {
        float distance=std::sqrt(distanceSquared(position,m_cameraPosition));
        if (distance>=12.f) return;
        volume*=1.f-distance/12.f;
        const bool night=sound==journey::NightWhisper;
        if(night) speed*=.81f;
        id=m_audio->soundId("dawncleft-whisper.wav");
        break;
    }
    case SoundCricket2:
        id = m_audio->soundId(path + "cricket2.wav");
        break;
    }
    const auto relative=position-m_cameraPosition;
    const float pan=fieldsound::bearing(float(relative[0]),float(relative[1]),m_cameraRotation[2]);
    const float gain=float(m_options.soundVolume)*volume*.01f;
    if(sound>=heights::FirstNaturalVoice && sound<heights::FirstNaturalVoice+4) {
        static const wchar_t *const trace=_wgetenv(L"NOVA_FIELD_SURVEY");
        if(trace && *trace && m_player) {
            std::ofstream record(std::filesystem::path(std::wstring(trace)+L".natural-sounds.tsv"),std::ios::app);
            record.seekp(0,std::ios::end);
            if(record.tellp()==0) record<<"tick_ms\tworld_clock\tvoice\tsound_id\temitter_x\temitter_y\temitter_z\thero_x\thero_y\thero_z\tcamera_x\tcamera_y\tcamera_z\trequested_gain\tpan\tpitch\n";
            const auto &hero=m_player->m_entityData.position;
            record<<std::fixed<<GetTickCount64()<<'\t'<<m_world.m_clock<<'\t'
                <<heights::naturalVoiceFiles[sound-heights::FirstNaturalVoice]<<'\t'<<id;
            for(int axis=0;axis<3;++axis)record<<'\t'<<toBlocks(position[axis]);
            for(int axis=0;axis<3;++axis)record<<'\t'<<toBlocks(hero[axis]);
            for(int axis=0;axis<3;++axis)record<<'\t'<<toBlocks(m_cameraPosition[axis]);
            record<<'\t'<<gain<<'\t'<<pan<<'\t'<<speed<<'\n';
        }
    }
    m_audio->play(id,gain,pan,speed,false);
}

void GameController::playSound(int sound)
{
    playSound(sound, m_cameraPosition, 1.0f, 1.0f);
}

plasma::Texture *GameController::loadTexture(const std::string &path, Database *database)
{
    if (database) {
        BytesIO bytes;
        if (database->read(path, bytes)) {
            bytes.descramble();
            return m_engine->loadImageTexture(widenString(path), reinterpret_cast<unsigned char *>(bytes.data()),
                                              bytes.size());
        }
    }
    return m_engine->loadImageTexture(widenString(path));
}

// Receives exactly length bytes; returns length, or recv's result when the connection fails or
// closes first (the server's receiveAll).
int receiveAll(SOCKET socket, char *buffer, int length, int flags)
{
    int originalLength = length;
    while (length > 0) {
        int received = recv(socket, buffer, length, flags);
        if (received <= 0)
            return SOCKET_ERROR;
        length -= received;
        buffer += received;
    }
    return originalLength;
}

void Chunk::reset()
{
    EnterCriticalSection(&lock);
    retireFront=true;
    position = plasma::Vector<2, int>(-1, -1);
    for (std::list<ChunkBuffer *>::iterator it = newChunkBuffers.begin(); it != newChunkBuffers.end(); ++it)
        delete *it;
    newChunkBuffers.clear();
    newPlants.clear();
    vertexCount = 0;
    depthSplit = false;
    meshedDeep = true;
    skyKey = 0;
    LeaveCriticalSection(&lock);
}

float roundHundredth(float value)
{
    if (value < 0.0f) {
        float result = -roundHundredth(-value);
        if (result == 0.0f)
            result = 0.0f;
        return result;
    }
    return (float)(int)(value * 100.0f + 0.5f) * 0.01f;
}

// Saves a character into slot index of the characters database: the position in the current world
// is remembered with the player data, then a copy of the creature's saved parts (entity data, the
// player data and the inventory) is serialized, compressed and written under the slot number.
void GameController::saveCharacter(int index, Creature *creature)
{
    persistCharacter(index,creature,false);
}
bool GameController::persistCharacter(int index,Creature *creature,bool creating,
                                      const std::string &receiptKey,BytesIO *receipt)
{
    const unsigned generation=m_travelerEpoch.load();
    if(!creating && (index<0 || index!=m_loadedCharacterSlot.load() || !creature || !creature->m_playerData ||
                     (creature==m_player && index!=m_selectedCharacter)))return false;
    m_world.enterRegions();
    if(!creating && m_arrivalUnavailable.load() && creature==m_player) {
        m_world.leaveRegions();return false;
    }
    if (!m_world.getName().empty())
        creature->m_playerData->worldPositions[std::make_pair(m_world.getSeed(), m_world.getName())] =
            creature->m_entityData.position;
    const std::string cameraKey=m_cameraBookmarkKey;
    const auto camera=m_fieldCamera;
    const bool keepCamera=!creating && index==m_selectedCharacter && !cameraKey.empty() &&
        m_fieldCameraObserved && !m_arrivalUnavailable.load() && !m_remoteArrivalPending &&
        camera.belongs(creature->m_entityData.position);
    Creature *saved = new Creature(0);
    saved->m_entityData = creature->m_entityData;
    // 2.2.15: a combo move (ability 160-199) is never written; the save keeps Alpha's ability values.
    if (combo::isMove(saved->m_entityData.currentAbility))
        saved->m_entityData.currentAbility = AbilityNone;
    saved->m_ridingStamina = creature->m_ridingStamina;
    saved->unused119c = creature->unused119c;
    saved->m_playerData = new Creature::PlayerData(*creature->m_playerData);
    saved->m_inventory = creature->m_inventory;
    m_world.leaveRegions();
    BytesIO bytes;
    Serializer(&bytes).saveCreature(saved);
    delete saved;
    std::stringstream key;
    key << index;
    bytes.compress();
    EnterCriticalSection(&m_charactersLock);
    bool ok=false;
    if(generation==m_travelerEpoch.load() && (creating || index==m_loadedCharacterSlot.load())) {
        if(receipt && !creating)ok=m_charactersDatabase.writePair(key.str(),bytes,receiptKey,*receipt);
        else ok=creating?m_charactersDatabase.characterSlot(index,index,&bytes):m_charactersDatabase.write(key.str(),bytes);
        if(ok && keepCamera) {
            BytesIO view;view.write(&camera,sizeof(camera));
            m_charactersDatabase.write(cameraKey,view);
        }
        if(creating && ok)++m_travelerEpoch;
    }
    LeaveCriticalSection(&m_charactersLock);
    return ok;
}

bool GameController::addWorldInfo(WorldInfo *world)
{
    const int slot=int(m_worlds.size()), count=slot+1;
    BytesIO record, total;
    const int length=int(world->m_name.size()), zero=0;
    record.write(&length,sizeof(length));
    if (length) record.write(world->m_name.data(),length);
    record.write(&world->m_seed,sizeof(world->m_seed));
    record.write(&zero,sizeof(zero)); // Keep the original world catalog readable by older clients.
    plasma::Vector<3,int> size(0,0,0);
    record.write(&size,sizeof(size));
    difficulty::writeCatalog(record,world->m_difficulty); // 2.2.20: after the old fields (older builds skip it)
    total.write(&count,sizeof(count));
    // 2.2.18 (FREEZE K): queued for the catalog's writer thread instead of a commit on this thread (the
    // 12.5 s hang at "Create World"). The slot row is queued before the count, and the writer keeps the
    // order, so the file holds either the old count (an unread spare row) or both, as the pair did;
    // reads of either row see the queued value at once, and deleteWorldSlot flushes the queue first.
    if (!m_worldsDatabase.isOpen()) return false;
    m_worldsDatabase.writeLater(std::to_string(slot),record);
    m_worldsDatabase.writeLater("num",total);
    m_worlds.push_back(world);
    m_selectedWorld=slot;
    return true;
}

void GameController::saveWorldInfo(int index, WorldInfo *world, bool lockWorld)
{
    if (lockWorld) m_world.enterRegions();
    if (index>=0 && world && world->m_name==m_world.getName() && world->m_seed==m_world.getSeed()) {
        auto &chart=m_worldMap.personalMap();
        auto owner=chartTraveler();
        if (!owner.empty() && chart.owns(owner,world->m_seed)) {
            BytesIO preview;
            world->m_exploredArea=m_worldMap.getDiscovered();
            preview.write(&world->m_exploredArea,sizeof(world->m_exploredArea));
            m_worldMap.enterZones();
            auto *tile=m_worldMap.getZoneTile(int(m_player->m_entityData.position[0])/BlocksPerZone,
                                              int(m_player->m_entityData.position[1])/BlocksPerZone);
            Sprite *sprite=tile && tile->wasVisited() ? tile->m_sprite : nullptr;
            plasma::Vector<3,int> size(0,0,0);
            if (sprite) size=sprite->m_size;
            preview.write(&size,sizeof(size));
            if (sprite && size[0]>0 && size[1]>0 && size[2]>0) {
                std::vector<char> voxels(size_t(size[0])*size[1]*size[2]*3);
                memcpy(voxels.data(),sprite->m_voxels,voxels.size());
                std::vector<char> compressed;
                compress(voxels,compressed);
                const int length=int(compressed.size());
                preview.write(&length,sizeof(length));
                if (length) preview.write(compressed.data(),length);
            }
            m_worldMap.leaveZones();
            if(!m_arrivalUnavailable.load() && !m_remoteArrivalPending) {
                const auto &body=m_player->m_entityData;
                const auto &pos=body.position;
                world_card::Visit visit;
                visit.x=int(pos[0]);visit.y=int(pos[1]);visit.z=int(pos[2]);
                visit.day=m_world.m_day;visit.hour=int(m_world.m_time/World::MillisecondsPerHour);
                visit.layout=!m_world.m_livingGeography?world_card::Original:
                             m_world.m_marketTerritories>=7?world_card::Seas:world_card::Living;
                int townX=0,townY=0,floor=0;
                if(town_depths::locate(m_world,pos,townX,townY,floor)){visit.stop=world_card::Cavern;visit.floor=floor;}
                else if(body.currentAbility==AbilitySailBoat)visit.stop=world_card::Sailing;
                else if(wollay::fireWithin(m_world,pos,5.f,nullptr))visit.stop=world_card::Campfire;
                else if(body.currentAbility==AbilityRidePet)visit.stop=world_card::Riding;
                world_card::append(preview,visit);
            }
            chart.writePreview(m_worldMap.m_database,owner,world->m_seed,preview);
        }
    }
    if (lockWorld) m_world.leaveRegions();
}

Creature *GameController::selectedCharacter()
{
    if (m_selectedCharacter >= 0 && m_selectedCharacter < (int)m_characters.size())
        return m_characters[m_selectedCharacter];
    return 0;
}

// R on a hovered object: the speech bubble already showing the player's words moves on (or reveals
// its text) unless advance is set; otherwise a free bubble (the last one) says "There is nothing
// special." over the player. Doors, windows, chests and the furniture one sits or lies on say
// nothing.
void GameController::useObject(Zone::Object *object, bool advance)
{
    if(hill::heart(object->unused38) || hill::shell(object->unused38))return;
    SpeechWidget *widget = 0;
    int count = (int)m_speechWidgets.size() - 1;
    for (std::vector<SpeechWidget *>::iterator it = m_speechWidgets.begin(); it != m_speechWidgets.end(); ++it) {
        if (*it != m_speechWidgets.back() && (*it)->m_creature == m_player) {
            widget = *it;
            break;
        }
    }
    if (widget && !advance) {
        if (widget->isDialogFinished()) {
            widget->m_dialogIndex++;
            widget->m_readTime = 0;
            widget->m_textUncovered = 0;
        } else {
            widget->m_readTime = widget->getDialogDuration();
        }
        return;
    }
    if (!widget) {
        for (int i = 0; i < count; i++) {
            if (!m_speechWidgets[i]->m_creature)
                widget = m_speechWidgets[i];
        }
        if (!widget)
            return;
    }
    // 2.2.9: a tagged fitting answers through its own system (or is a display with no action);
    // it never adds Alpha's "There is nothing special." bubble.
    if (m_world.m_livingGeography && object->unused38)
        return;
    int type = object->type;
    if (type == StaticObjectDoor || type == StaticObjectBigDoor || type == StaticObjectWindow ||
        type == StaticObjectChest || type == StaticObjectBench || type == StaticObjectStool ||
        type == StaticObjectBed || type == StaticObjectSleepingMat || camp_tents::sleepable(*object))
        return;
    widget->getNode()->setVisible(true);
    widget->m_creature = m_player;
    widget->m_anchorPosition = m_player->m_entityData.position;
    widget->m_dialogs.clear();
    Dialog dialog;
    dialog.write(L"There is nothing special.", plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    widget->m_dialogs.push_back(std::move(dialog));
    widget->m_readTime = 0;
    widget->m_textUncovered = 0;
    widget->m_dialogIndex = 0;
    widget->m_choices.clear();
    widget->m_hoveredChoice = 0;
}

std::wstring GameController::livingRumor(int role, const std::wstring &heard)
{
    if (!m_player || !m_player->m_entityData.name[0] || !m_charactersDatabase.isOpen() ||
        (role != wollay::Scout && role != wollay::Wayfarer && !wollay::roadwitness::notebook(role)))
        return {};
    // Reuse the existing per-character identity used for quest saves. Knowledge stays with the witness.
    auto identityKey = std::string("nova/wollay-quests/traveler/") + std::to_string(m_selectedCharacter);
    unsigned char *raw = nullptr;
    int count = 0;
    if (!m_charactersDatabase.read(identityKey, raw, count))
        return {};
    std::unique_ptr<unsigned char[]> identity(raw);
    if (count != 32)
        return {};
    std::string place = m_connected ? m_serverAddress : m_worldName;
    auto key = std::string("nova/living-world/rumor/") + std::string((char*)identity.get(), count) + "/" +
        m_player->m_entityData.name + "/" + std::to_string(m_world.getSeed()) + "/" +
        (m_connected ? "server/" : "local/") + place + "/" + std::to_string(role);
    raw = nullptr;
    std::wstring previous;
    if (m_charactersDatabase.read(key, raw, count)) {
        std::unique_ptr<unsigned char[]> value(raw);
        if (count > 0 && count <= 1024 && count % sizeof(wchar_t) == 0) {
            previous.resize(count / sizeof(wchar_t));
            memcpy(previous.data(), value.get(), count);
            // Old wagon books contain rendered dialogue rather than a numeric subject.
            if (wollay::roadwitness::notebook(role) &&
                previous.find(L" I saw a sky whale above the trees ") != std::wstring::npos)
                previous.clear();
        }
    }
    if (!heard.empty() && heard != previous && heard.size() <= 512) {
        // 2.2.17 (freezes): queued, not waited for on the frame (a later read sees it at once).
        m_charactersDatabase.writeLater(key, reinterpret_cast<const char*>(heard.data()),
                                        int(heard.size() * sizeof(wchar_t)));
        return heard;
    }
    return previous;
}

void GameController::clearNearbySpeech()
{
    if (!m_speechWidgets.empty()) {
        SpeechWidget *voice = m_speechWidgets.back();
        voice->m_creature = nullptr;
        voice->m_dialogs.clear();
        voice->getNode()->setVisible(false);
    }
    m_livingSpeaker = 0;
    m_livingWitness = -1;
    m_livingLastLine.clear();
    m_livingDeliberate = false;
    m_livingSpeechAtFind = false;
}

#include "StreetTurns.inl"
#include "RoadSignReading.inl"
#include "BarrowReading.inl" // 2.2.18: the Blue Barrow's door
#include "FootTrail.inl"

bool GameController::speakNearby(long long id, const std::wstring &spoken, bool deliberate)
{
    Creature *actor = m_world.creatureByID(id);
    if (!actor || !m_player || actor->m_entityData.hp <= 0 || m_speechWidgets.empty() ||
        spoken.empty() || spoken.size() > 2048 || m_mapOpen || !m_gameScreen->isVisible())
        return false;
    // 2.2.15 (the player: NPCs say "the boss is just ahead" but "I don't know where they're talking about.
    // They should do a point animation in the direction of it ... towards the path to the boss"): a
    // friendly speaker who names a place points along the first leg of the way there, and says which
    // way that leg runs. Underground the way is the floor's own shortest walk (town_depths::pointWay);
    // on the surface a line that gives a compass direction (a rumor's place) points along it.
    struct Pointing { long long id = 0; std::wstring line, said; bool point = false; float yaw = 0.f; };
    static Pointing last;
    if (!(last.id == id && last.line == spoken)) {
        last = Pointing{};
        last.id = id;
        last.line = spoken;
        last.said = spoken;
        if (deliberate && m_world.m_livingGeography && actor->m_entityData.hostilityType == HostilityFriendlyNpc) {
            float yaw = 0.f;
            const wchar_t *way = nullptr;
            if (town_depths::pointWay(m_world, actor->m_entityData.position, spoken, yaw, way)) {
                last.point = true;
                last.yaw = yaw;
                last.said = spoken + L" That way, to the " + std::wstring(way) + L".";
            } else {
                static const struct { const wchar_t *word; float dx, dy; } rose[] = {
                    {L"south-east", .7071f, -.7071f}, {L"south-west", -.7071f, -.7071f}, {L"north-east", .7071f, .7071f},
                    {L"north-west", -.7071f, .7071f}, {L"south", 0.f, -1.f}, {L"north", 0.f, 1.f}, {L"east", 1.f, 0.f},
                    {L"west", -1.f, 0.f}};
                std::wstring lower(spoken);
                for (auto &c : lower) c = wchar_t(std::towlower(c));
                for (const auto &r : rose) {
                    const size_t at = lower.find(r.word);
                    if (at == std::wstring::npos) continue;
                    // Whole words only ("eastern" is a place, "east" a way).
                    const size_t end = at + std::wcslen(r.word);
                    if ((at > 0 && std::iswalpha(lower[at - 1])) || (end < lower.size() && std::iswalpha(lower[end]) && lower[end] != L'e'))
                        continue;
                    last.point = true;
                    last.yaw = std::atan2(-r.dx, r.dy) * 57.29578f;
                    break;
                }
            }
        }
    }
    const std::wstring &line = last.said;
    if (last.point && !(m_livingSpeaker == id && m_livingLastLine == line)) {
        actor->m_pointMs = 1;
        actor->m_pointYaw = last.yaw;
    }
    auto delta = plasma::Vector<3, float>(actor->m_entityData.position - m_player->m_entityData.position);
    const float earshot = auction::voiceReach() > 0.f ? auction::voiceReach() : 12.f; // patch 731: a sale carries
    if (delta.squaredLength() > earshot * earshot)
        return false;
    SpeechWidget *voice = m_speechWidgets.back();
    if (m_livingSpeaker == id && m_livingLastLine == line && (!deliberate || (m_livingDeliberate && voice->m_creature)))
        return true;
    // 2.2.223 (the player: NPCs "keep changing the subject mid sentence"): while the traveler is in a conversation,
    // only the person spoken with talks in the bubble; no bark, passer-by or remark takes it over mid-line.
    const long long partner = rumors::talkOpen() ? rumors::talkSpeaker() : dialog_menu::hearing(m_livingSpeaker) ? m_livingSpeaker : 0;
    if (partner && id != partner && m_livingSpeaker == partner && voice->m_creature)
        return false;
    // An overheard line can begin halfway through the speaker's scheduled turn.
    // Give it time to reveal the final words before the next speaker takes over.
    if (voice->m_creature && !deliberate &&
        (m_livingDeliberate || voice->m_readTime < voice->getDialogDuration() + 750))
        return false;
    for (SpeechWidget *other : m_speechWidgets) {
        if (other != voice && other->m_creature) {
            if (!deliberate || other == m_conversationWidget)
                return false;
        }
    }
    m_livingSpeaker = id;
    m_livingSpeechAtFind = false;
    m_livingLastLine = line;
    m_livingDeliberate = deliberate;
    voice->m_creature = actor;
    voice->m_anchorPosition = actor->m_drawnPosition;
    voice->m_dialogs=streetTurns(line,deliberate);
    if(voice->m_dialogs.empty()){clearNearbySpeech();return false;}
    voice->m_readTime = voice->m_textUncovered = voice->m_dialogIndex = 0;
    voice->m_choices.clear();
    voice->m_hoveredChoice = 0;
    m_livingWitness = -1;
    const int witness = wollay::wardRole(*actor);
    if (witness == wollay::Scout || witness == wollay::Wayfarer) {
        // Greetings never overwrite an actionable route.
        // Whole words only: "search" or "march" is not a route.
        auto names = [&](const wchar_t *word) {
            const std::wstring w(word);
            for (size_t at = line.find(w); at != std::wstring::npos; at = line.find(w, at + 1)) {
                const bool start = at == 0 || !iswalpha(line[at - 1]);
                size_t end = at + w.size();
                if (end < line.size() && line[end] == L's') ++end;
                if (end + 1 < line.size() && line[end - 1] == L'h' && line[end] == L'e' && line[end + 1] == L's') end += 2;
                if (start && (end >= line.size() || !iswalpha(line[end]))) return true;
            }
            return false;
        };
        if (names(L"pier") || names(L"arch") || names(L"split"))
            m_livingWitness = witness;
    }
    return true;
}

namespace {
bool speakRoad(GameController &g,Creature &speaker,bool talking) {
    const int t=speaker.m_entityData.questZone[2];
    const bool face=roadstory::kindOf(t)==roadstory::Wanderer;
    roadstory::Meeting prior;
    if(face) {
        const float reach=talking?6.f:roadstory::hearing(t);
        if(!g.m_player || !g.m_world.interactionLine(g.m_player->sightPosition(),speaker.sightPosition(),reach))return false;
        roadstory::readMeeting(g.m_charactersDatabase,g.m_cameraBookmarkKey,roadstory::auxOf(t)&3,prior);
    }
    const auto words=roadstory::line(g.m_world,speaker,talking,face?&prior:nullptr);
    if(words.empty() || !g.speakNearby(speaker.m_id,words,true))return false;
    if(face && (talking || roadstory::stateOf(t)==roadstory::Rescued))
        roadstory::keepMeeting(g.m_charactersDatabase,g.m_cameraBookmarkKey,speaker,g.m_world.m_day,g.m_player->m_id);
    return true;
}
}
void GameController::updateNearbySpeech(int elapsed)
{
    if (!m_player || m_speechWidgets.empty())
        return;
    const auto *reader=m_boundMerchantId && m_boundMerchantId==m_livingSpeaker?activeMerchant():nullptr;
    const bool hearingSeller=reader && m_world.m_livingGeography && mine_counter::theme(reader->m_entityData.questZone[2])>=0;
    // 2.2.16: the person whose topics card is open speaks above their head while the pointer shows.
    // 2.2.223: and anyone a conversation strip is answering (the guild clerk, a Reedwake resident).
    const bool hearingTalk=(rumors::talkOpen() && (m_livingSpeaker==rumors::talkSpeaker() || !m_livingSpeaker)) ||
                           dialog_menu::hearing(m_livingSpeaker);
    if (!m_gameScreen->isVisible() || m_mapOpen || (isCursorVisible() && !hearingSeller && !hearingTalk) || m_player->m_entityData.hp <= 0) {
        clearNearbySpeech();
        return;
    }
    m_livingSpeechScan -= elapsed;
    auto canHear = [&](const plasma::Vector<3, float> &offset, float distance) {
        auto ear = m_player->m_entityData.position;
        ear[2] += Fixed(1);
        int steps = std::max(1, int(std::ceil(std::sqrt(distance) * 2)));
        for (int i = 1; i < steps; ++i) {
            auto p = ear + plasma::Vector<3, Fixed>(offset * (float(i) / steps));
            if (m_world.getBlock(p[0], p[1], p[2], nullptr).isSolid()) return false;
        }
        return true;
    };
    if (m_livingSpeaker) {
        Creature *actor = m_world.creatureByID(m_livingSpeaker);
        SpeechWidget *voice = m_speechWidgets.back();
        const bool finished = actor && m_livingWitness >= 0 && voice->m_creature == actor &&
                              voice->m_dialogIndex+1==int(voice->m_dialogs.size()) && voice->isDialogFinished() &&
                              voice->m_textUncovered * voice->m_characterTime >= voice->getDialogDuration();
        auto offset = actor ? plasma::Vector<3, float>(actor->m_entityData.position - m_player->m_entityData.position) :
                              plasma::Vector<3, float>(0,0,0);
        float distance = offset.squaredLength();
        // 2.2.224 (the player: "If I run by an npc and it starts talking, as soon as I notice and stop, I moved too far
        // away already and the box disappears"): a line still being said stays up out to 38 blocks, walls or not,
        // until its last page is read; only a new line needs the speaker within 12 blocks and in earshot.
        const bool lineRunning = actor && voice->m_creature == actor && voice->m_dialogIndex < int(voice->m_dialogs.size());
        if (!actor || actor->m_entityData.hp <= 0 || (voice->m_creature && voice->m_creature != actor) ||
            distance > (lineRunning ? 38.0f * 38.0f : hearingTalk ? auction::Earshot * auction::Earshot : 144.0f) ||
            (voice->m_creature && !lineRunning && !hearingTalk && (m_livingSpeechScan <= 0 || finished) && !canHear(offset, distance))) {
            clearNearbySpeech();
        } else if (finished) {
            if (m_livingWitness>=32 && m_livingWitness<32+legends::Count) {
                const auto &pos=m_player->m_entityData.position;
                std::string words=narrowString(m_livingLastLine);
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record","report"},{"layer",m_livingWitness-32},{"rx",m_witnessRangeX},{"ry",m_witnessRangeY},
                     {"words",words.c_str()},{"day",m_world.m_day},{"px",int(pos[0])},{"py",int(pos[1])},{"pz",int(pos[2])}});
            } else if(wollay::roadwitness::notebook(m_livingWitness)) {
                // Date the account when it was heard, so a cold notebook never calls an old event yesterday.
                auto dated=L"On day "+std::to_wstring(std::int64_t(m_witnessRangeY)+1)+L" "+wollay::roadwitness::name(m_livingWitness)+
                    L" told me, \""+wollay::roadwitness::words(m_witnessRangeX)+L"\"";
                if(wollay::roadwitness::known(m_witnessRangeX))livingRumor(m_livingWitness,dated);
            } else {
                livingRumor(m_livingWitness,m_livingLastLine);
                // The same completed line that enters the notes records which ward it concerned.
                // A listener who left early has no hint for this bell.
                const auto &home=actor->m_entityData.questZone;
                std::string heard=narrowString(m_livingLastLine);
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record","ward-bell-direction"},{"rx",home[0]},{"ry",home[1]},{"words",heard.c_str()}});
            }
            m_livingWitness = -1;
        }
    }
    if (m_livingSpeechScan > 0 || hearingSeller || hearingTalk)
        return;
    m_livingSpeechScan = 300;
    // Road ambushes (RoadAmbush.h): the band's shout as it springs, the carter's call for help,
    // a runner's last words. Each speaker is heard once in each phase.
    {
        static std::set<std::pair<long long,int>> shouted;
        for (const auto &entry : m_world.m_creatures) {
            const Creature *bandit = entry.second;
            if (!bandit || bandit->m_entityData.hp <= 0 || !ambush::actor(bandit->m_entityData.questZone[2])) continue;
            const int ambushTag = bandit->m_entityData.questZone[2];
            const wchar_t *cry = ambush::shout(ambushTag);
            const auto key = std::make_pair(entry.first, ambush::phaseOf(ambushTag));
            if (!cry || shouted.count(key) ||
                plasma::Vector<3, float>(bandit->m_entityData.position - m_player->m_entityData.position).squaredLength() > 144.0f)
                continue;
            if (speakNearby(entry.first, cry, true)) {
                if (shouted.size() > 512) shouted.clear();
                shouted.insert(key);
                break;
            }
        }
    }
    // Wild camps (WildCamps.h): a chief raising the camp, a captive whose cage has opened.
    // Each is heard once in each state.
    {
        static std::set<std::pair<long long,int>> heard;
        for (const auto &entry : m_world.m_creatures) {
            const Creature *c = entry.second;
            if (!c || c->m_entityData.hp <= 0 || !wildcamps::actor(c->m_entityData.questZone[2])) continue;
            const int campTag = c->m_entityData.questZone[2];
            const int role = wildcamps::roleOf(campTag), state = wildcamps::stateOf(campTag);
            if (!((role == wildcamps::Chief && state == wildcamps::Alert) || (role == wildcamps::Captive && state == wildcamps::Freed))) continue;
            const wchar_t *words = wildcamps::line(campTag);
            const auto key = std::make_pair(entry.first, state);
            if (!words || heard.count(key) ||
                plasma::Vector<3, float>(c->m_entityData.position - m_player->m_entityData.position).squaredLength() > 400.0f)
                continue;
            if (speakNearby(entry.first, words, true)) {
                if (heard.size() > 512) heard.clear();
                heard.insert(key);
                break;
            }
        }
    }
    // 2.2.39 (WildStories.h): a caravan beset on the road, its master's thanks or despair.
    // Each speaker is heard once in each phase.
    {
        static std::set<std::pair<long long,int>> told;
        for (const auto &entry : m_world.m_creatures) {
            const Creature *c = entry.second;
            if (!c || c->m_entityData.hp <= 0 || !wildstories::actor(c->m_entityData.questZone[2])) continue;
            const int storyTag = c->m_entityData.questZone[2];
            const wchar_t *words = wildstories::line(storyTag);
            const auto key = std::make_pair(entry.first, wildstories::phaseOf(storyTag));
            if (!words || told.count(key) ||
                plasma::Vector<3, float>(c->m_entityData.position - m_player->m_entityData.position).squaredLength() > 400.0f)
                continue;
            if (speakNearby(entry.first, words, true)) {
                if (told.size() > 512) told.clear();
                told.insert(key);
                break;
            }
        }
    }
    // 2.2.39 (RoadStories.h): a drover by a wreck, a rival company, a wanderer, a hollow, a carpenter.
    // Each speaker calls out once in each state. A company hand who walked with the traveler and then
    // parted sends word some minutes later by raven (once each).
    {
        static std::set<std::pair<long long,int>> told;
        static std::map<long long,int> lastRival;
        using RoadLetter=std::pair<ULONGLONG,std::pair<std::wstring,std::wstring>>;
        static std::map<std::string,std::vector<RoadLetter>> waitingLetters;
        auto &letters=waitingLetters[m_cameraBookmarkKey];
        static std::string listener;
        if(listener!=m_cameraBookmarkKey){told.clear();lastRival.clear();listener=m_cameraBookmarkKey;}
        const ULONGLONG now=GetTickCount64();
        for (const auto &entry : m_world.m_creatures) {
            Creature *c = entry.second;
            if (!c || c->m_entityData.hp <= 0 || !roadstory::actor(c->m_entityData.questZone[2])) continue;
            const int storyTag = c->m_entityData.questZone[2];
            if (roadstory::kindOf(storyTag) == roadstory::Rival) {
                int &was = lastRival[entry.first];
                // 2.2.40: only the traveler the hand walked beside gets the letter, not every guest in sight.
                if (was == roadstory::Walking && roadstory::stateOf(storyTag) == roadstory::Parting && letters.size() < 4 &&
                    plasma::Vector<3, float>(c->m_entityData.position - m_player->m_entityData.position).squaredLength() < 24.f * 24.f) {
                    const char *name = c->m_entityData.name;
                    const auto message=roadstory::letter(m_world,*c);
                    if(!message.empty())letters.push_back({now + 240000 + ULONGLONG(entry.first & 0xffff) * 2,
                                       {L"From " + std::wstring(name, name + strnlen(name, sizeof(c->m_entityData.name))), message}});
                }
                was = roadstory::stateOf(storyTag);
                if (lastRival.size() > 256) lastRival.clear();
            }
            if (!roadstory::calls(storyTag)) continue;
            const auto key = std::make_pair(entry.first, roadstory::stateOf(storyTag));
            const float reach = roadstory::hearing(storyTag);
            if (told.count(key) ||
                plasma::Vector<3, float>(c->m_entityData.position - m_player->m_entityData.position).squaredLength() > reach * reach)
                continue;
            if (speakRoad(*this,*c,false)) {
                if (told.size() > 512) told.clear();
                told.insert(key);
                break;
            }
        }
        for (size_t i = 0; i < letters.size();) {
            if (now < letters[i].first) { ++i; continue; }
            if (!letters[i].second.second.empty()) ui_feel::raven(letters[i].second.first, letters[i].second.second);
            letters.erase(letters.begin() + i);
        }
    }
    if (!m_conversationWidget) lifeway::farewell(*this); // 2.2.222g: "Keep safe out there!" on leaving a building
    // Overheard talk stays occasional: one passing remark, then a quiet street
    // for a while, and the same neighbour is not overheard again for minutes.
    static ULONGLONG overheardQuiet=0;
    static std::map<long long,ULONGLONG> overheardAt;
    const ULONGLONG overheardNow=GetTickCount64();
    if (overheardNow<overheardQuiet)
        return;
    // 2.2.39 review (the player: no intrusive UI): now and then a townsperson close by remarks on the traveler's
    // epithet or oath (Lifeways.h greet), overheard in passing like the street's own talk. Never in place of
    // the talk menu: this scan stops while a menu or conversation is open (above, and m_conversationWidget).
    if (!m_conversationWidget) {
        Creature *passer = nullptr;
        float closest = 6.f * 6.f;
        for (const auto &entry : m_world.m_creatures) {
            Creature *c = entry.second;
            if (!c || c->m_entityData.hp <= 0 || c->m_entityData.hostilityType != HostilityFriendlyNpc ||
                street_talk::inTalk(entry.first))
                continue;
            const auto offset = plasma::Vector<3, float>(c->m_entityData.position - m_player->m_entityData.position);
            const float distance = offset.squaredLength();
            if (distance < closest && canHear(offset, distance)) { passer = c; closest = distance; }
        }
        if (passer && lifeway::greet(*this, *passer)) {
            overheardQuiet = overheardNow + 25000;
            return;
        }
    }
    Creature *nearest = nullptr;
    std::wstring heard;
    float range = 144.0f;
    for (const auto &entry : m_world.m_creatures) {
        Creature *actor = entry.second;
        if (!actor || actor->m_entityData.hp <= 0 ||
            (wollay::wardRole(*actor)<0 && !freight::isCrew(actor->m_entityData.questZone[2]) &&
         !sea_ships::wright(actor->m_entityData.questZone[2]) && !sea_ships::sailor(actor->m_entityData.questZone[2])))
            continue;
        const auto before=overheardAt.find(entry.first);
        if (before!=overheardAt.end() && entry.first!=m_livingSpeaker && overheardNow-before->second<240000)
            continue;
        if (street_talk::inTalk(entry.first)) // 2.2.17: busy talking with a neighbour (StreetTalk.h)
            continue;
        auto offset = plasma::Vector<3, float>(actor->m_entityData.position - m_player->m_entityData.position);
        float distance = offset.squaredLength();
        if (distance >= range)
            continue;
        const auto pier=freight::pierWords(m_world,*actor,false);
        const wchar_t *line = pier.empty()?wollay::wardLine(m_world,*actor,false):pier.c_str();
        if (!line)
            continue;
        if (canHear(offset, distance)) {
            nearest = actor;
            heard = line;
            range = distance;
        }
    }
    if (nearest) {
        const bool fresh = m_livingSpeaker != nearest->m_id || m_livingLastLine != heard;
        if (speakNearby(nearest->m_id, heard, false) && fresh) {
            overheardQuiet = overheardNow + 25000;
            if (overheardAt.size() > 256) overheardAt.clear();
            overheardAt[nearest->m_id] = overheardNow;
        }
    }
}

namespace {
bool storyActor(int tag) { return (tag & 0xffff0000) == 0x51540000; }
bool wildlife(const Creature &c)
{
    const int tag = c.m_entityData.questZone[2];
    const int race=c.m_entityData.race;
    if(tag==guild::RavenPerched && race==RaceCrow)return false;
    // Deposits, pottery and harvestable plants use the native creature representation.
    if (race>=RaceBush && race<=RaceVase) return true;
    // Patch 723 (the player, of the sky garden's Cloud Parrot answering "My chicken is adorable!": "Why is this
    // parrot talking to me??"): the friendly birds and tree animals of the islands and the elder trees were
    // people to the talk key and got Alpha's villager lines. They are animals: no prompt, no speech.
    if (race == RaceParrot || race == RaceSquirrel || race == RaceMonkey || race == RaceSeagull) return true;
    return tag==omen::OrchardGuest || (tag & ~255) == angling::FishTag || legends::kind(c) >= 0 ||
           ecology::role(tag) != ecology::None || c.m_entityData.race == RaceOwl ||
           c.m_entityData.race == RaceCrow;
}

const wchar_t *serviceAction(const Creature &npc) {
    if(shopping::takingCover(npc) || wollay::crownCounterClosed(npc.m_entityData.questZone[2]))return nullptr;
    switch (npc.m_entityData.classType) {
    case ClassItemVendor: case ClassArmorVendor: case ClassWeaponVendor: return L"Trade";
    case ClassAnalyzer: return L"Identify";
    case ClassAdapter: return L"Adapt equipment";
    default: return nullptr;
    }
}

// 2.2.224: the living world's innkeeper keeps an inn screen (a room, a meal, the counter) rather than only a counter.
bool innScreen(World &world,const Creature &npc);

// Intersect the viewing ray with the rendered volume, then check the hand
// can reach the hit from this side of the wall. Distances stay relative so
// targets still resolve at the unsigned world's large coordinate values.
float focusHit(World &world,const plasma::Vector<3,Fixed> &camera,const plasma::Vector<3,float> &aim,
               const plasma::Vector<3,Fixed> &person,const plasma::Vector<3,Fixed> &center,
               const plasma::Vector<3,float> &half,float reach,const Zone::Object *subject=nullptr) {
    const plasma::Vector<3,float> rel(center-camera);
    float entryDistance=0,exitDistance=64;
    for (int i=0;i<3;++i) {
        if (std::abs(aim[i])<.00001f) {
            if (std::abs(rel[i])>half[i]) return -1;
            continue;
        }
        float a=(rel[i]-half[i])/aim[i], b=(rel[i]+half[i])/aim[i];
        if (a>b) std::swap(a,b);
        entryDistance=(std::max)(entryDistance,a); exitDistance=(std::min)(exitDistance,b);
        if (entryDistance>exitDistance) return -1;
    }
    const auto hit=camera+plasma::Vector<3,Fixed>(aim*entryDistance);
    if (!world.interactionLine(camera,hit,64.f,subject)) return -1;
    if (!world.interactionLine(person,hit,reach,subject) &&
        (!subject || !world.canTouch(person,*subject,reach)))return -1;
    return entryDistance*entryDistance;
}

// Patch 700 (the player, 2026-12-06: "when there's stuff that's on display for shops (if its a display
// stand, not the table that the shopkeep is sitting at) then make it so I can pay for them right
// there. Like it'll show purchase instead of pick-up and show the cost."): a shop's display-stand
// wares (ShopWares.h ForSale) are bought where they stand. The ware under the crosshair, within a
// hand's reach and in plain sight, is the offer; the pickup key pays for it.
namespace stand_purchase {
struct Offer { bool valid=false; wollay::wares::Spot spot{}; Item item; int cost=0; plasma::Vector<3,Fixed> place{}; };
Offer &aimed() { static Offer offer; return offer; }
Offer find(World &world,Creature &buyer,const plasma::Vector<3,Fixed> &camera,const plasma::Vector<3,float> &aim) {
    Offer best;
    float nearest=1.e9f;
    const auto hand=buyer.sightPosition();
    const int px=int(hand[0]),py=int(hand[1]);
    for(int zx=(std::max)(0,px-6)/256;zx<=(px+6)/256;++zx) for(int zy=(std::max)(0,py-6)/256;zy<=(py+6)/256;++zy) {
        const auto *zone=world.zone(zx,zy);
        if(!zone) continue;
        for(const auto &display:zone->m_guildDisplays) {
            if(!wollay::wares::forSale(display.unused38)) continue;
            if(plasma::Vector<3,float>(display.position-hand).squaredLength()>5.f*5.f) continue;
            const wollay::wares::Spot spot{(long long)display.position[0].raw,(long long)display.position[1].raw,(long long)display.position[2].raw};
            if(wollay::wares::sold(spot,world.m_day)) continue;
            // The drawn ware rests on the surface under where it was laid (renderStaticEntity).
            auto centre=display.position;
            centre[2]+=Fixed(.2f);
            const float hit=focusHit(world,camera,aim,hand,centre,{.5f,.5f,.6f},4.25f);
            if(hit<0.f || hit>=nearest) continue;
            // Patch 736: a keeper's own shelf piece is shown whole (its rarity, make and level ride in occupantId).
            const Item item=wollay::wares::bought(display.unused38,display.occupantId,int(buyer.m_entityData.level));
            const int price=item.price();
            if(price<=0) continue;
            nearest=hit;
            best.valid=true;best.spot=spot;best.item=item;best.cost=skill_tree::buyPrice(buyer,price);best.place=display.position;
        }
    }
    return best;
}
}

#include "TravelWaysClient.inl" // 2.2.40: the towns walked, the carter's wagons, the river boat's spray
#include "InnRental.inl" // 2.2.11: the inn's rooms, client side
#include "LocalConversation.inl"
bool innScreen(World &world,const Creature &npc) {
    return world.m_livingGeography && npc.m_entityData.hostilityType==HostilityFriendlyNpc && innkeeperOf(npc);
}
#include "FiresideTalk.inl"

}
// Test harness only (PlaytestUi.h "ride"; nothing in play calls it): the nearest carter books their nearest road
// for the traveler as their own answer would, whether or not the traveler has seen the far town, and the
// traveler is set down beside the waiting wagon with the fare in their purse. Reports the booked lane.
std::string travelPlaytestRide(GameController &g) {
    if(!g.m_player) return "no-player";
    const auto &p=g.m_player->m_entityData.position;
    const Creature *carter=nullptr; double best=1e18;
    for(const auto &entry:g.m_world.m_creatures) {
        const Creature *c=entry.second;
        if(!c || !travel_ui::carter(g.m_world,*c)) continue;
        const double dx=double(c->m_entityData.position[0])-double(p[0]),dy=double(c->m_entityData.position[1])-double(p[1]);
        if(dx*dx+dy*dy<best){best=dx*dx+dy*dy;carter=c;}
    }
    if(!carter) return "no-carter";
    auto &s=travel_ui::state();
    int x=0,y=0;
    if(travel_ui::townOf(g.m_world,*carter,x,y).empty()) return "no-town";
    s.carter=carter->m_id; s.fromX=x; s.fromY=y; s.offers=travel_ui::roadsFrom(g,x,y,true);
    if(s.offers.empty()) return "no-road";
    if(g.m_player->m_inventory.m_copperBalance<s.offers[0].fare) g.m_player->m_inventory.m_copperBalance=s.offers[0].fare;
    bool booked=false;
    travel_ui::book(g,*carter,0,booked);
    if(!booked) return "not-booked";
    const auto &r=travelways::ride();
    double sx=0,sy=0; float sz=0.f;
    travelways::stepDown(r,*g.m_player,sx,sy,sz);
    travel_ui::placeAt(*g.m_player,sx,sy,sz+.3f);
    char text[256];
    std::snprintf(text,sizeof text,"ride_knots%d_length%d_town%d_far%d_at_%d_%d_%d_heading_%d_%d_knotz%d_%d",int(r.lane.size()),int(r.length),
                  int(r.townMile),r.farMile>1e8f?-1:int(r.farMile),int(r.x),int(r.y),int(r.z),int(std::lround(r.hx*100)),int(std::lround(r.hy*100)),
                  int(r.lane.front().z),int(r.lane.back().z));
    return text;
}
#include "CottageCardView.inl"
#include "EscortChoice.inl"
#include "ForgeReviewView.inl"
#include "WareCardView.inl" // patch 736: the card of a ware on display
#include "ReedwakeCardView.inl"
#include "CloudParrotView.inl" // patch 726: the Cloud Parrot's song, the traveler's side
#include "TownRumorsView.inl" // 2.2.15: the townsfolk's leads, the talk topic and the head markers
#include "AbyssView.inl" // 2.2.39: the Abyss's weight, shrines, caches and wakings, the traveler's side
#include "EndlessTowerView.inl" // 2.2.40: the Endless Tower's pages, its wind, its storms and the spire from afar
#include "ConcordView.inl" // 2.2.40: the co-op concords' sigils (CoopConcord.h)
#include "GratefulWords.inl" // 2.2.225: a helped adventurer's thanks (GratefulAdventurers.h)

// 2.2.223: the hill's keystone where this traveler last heard the heartbeat (HeartHeard). The next
// touch there loosens the stone; until then a touch listens.
static plasma::Vector<3,Fixed> &heardKeystone(){static plasma::Vector<3,Fixed> at{Fixed(-1),Fixed(-1),Fixed(-1)};return at;}

void GameController::talkTo(Creature *creature, bool restart)
{
    if (!creature) return;
    if (m_player && creature != m_player) skill_tree::chatted(*m_player, int(creature->m_id & 0x7fffffff), m_world.getClock()); // 2.2.19: Trade & Social practice
    if(int k=glade::kind(creature->m_entityData.questZone[2]);k>=glade::Pella && k<=glade::Sailor){speakNearby(creature->m_id,glade::greeting(m_world,creature->m_entityData.questZone),true);return;}
    if(shopping::takingCover(*creature)) {
        speakNearby(creature->m_id,creature->m_entityData.binaryToggles.fastMovement?
            L"Inside, quick!":L"Stand back!",true);
        return;
    }
    const int tag=creature->m_entityData.questZone[2];
    // 2.2.224 (the player: "If the npc serves a purpose, just have talking to them open up that purpose menu"): a class
    // master of the traveler's own calling opens the training (the skill window, where a master's presence allows
    // the respec); one of another calling says whom they teach.
    if (m_player && (creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagClassMaster))) {
        const int mine=m_player->m_entityData.classType,theirs=creature->m_entityData.classType;
        if (theirs==mine || (mine==ClassRunekeeper && theirs==ClassMage)) {
            if (!m_skillsOpen) toggleSkillWidget();
            speakNearby(creature->m_id,L"Show me what you've learned, and we'll see what can be sharpened.",true);
        } else {
            const wchar_t *who=theirs==ClassWarrior?L"warriors":theirs==ClassRanger?L"rangers":theirs==ClassMage?L"mages and Runekeepers":
                               theirs==ClassRogue?L"rogues":L"my own calling";
            speakNearby(creature->m_id,std::wstring(L"I train ")+who+L". Your own master will know your craft better than I do.",true);
        }
        return;
    }
    // Patch 731: a grand capital's king or queen answers from the host (QuestScenarios.inl royalAudience): the
    // crown's charge for a proven guild member, how it stands, its pay, or a ruler's welcome.
    if (settlement_voices::monarch(tag) && m_world.m_livingGeography) return;
    if (const wchar_t *words = settlement_voices::line(tag, creature->m_entityData.name, creature->m_id)) {
        speakNearby(creature->m_id, words, true);
        return;
    }
    if(town_depths::expeditionSpeaker(tag)) {
        int look=-1,tier=0;
        if(town_depths::floorMusic(m_world,creature->m_entityData.position,look,tier) && look>=0) {
            const auto role=town_depths::roleOf(tag);
            if(role==town_depths::Surveyor || role==town_depths::LakeGuide) {
                town_depths::JourneyWay route;
                if(town_depths::journeyWay(m_world,creature->m_entityData.position,route)) {
                    const auto &from=creature->m_entityData.position;
                    const int dx=int(route.trail[0]-from[0]),dy=int(route.trail[1]-from[1]);
                    static const wchar_t *const dirs[]={L"south",L"southeast",L"east",L"northeast",L"north",L"northwest",L"west",L"southwest"};
                    const wchar_t *dest=route.cleared?L"the open doors behind the keeper":route.step==route.count?L"the keeper's hollow":L"our next trail lantern";
                    const int sector=legends::bearing(dx,-dy);
                    const std::wstring line=std::wstring(L"I marked our way as far as ")+dest+L". From here I'd head "+dirs[sector&7]+L" first.";
                    speakNearby(creature->m_id,line,true);return;
                }
            }
            // Patch 755 (the player: two adventurers at one fire "both also said the exact same text"): each speaker's
            // own words, by their people and their calling, and never the line of anyone within earshot
            // (DeepwayVoices.h).
            const unsigned round=unsigned(m_world.getClock())/60000u;
            const auto voiceOf=[](const Creature &c) {
                const auto &d=c.m_entityData;
                return deepway_voices::Voice{c.m_id,int(d.race),int(d.classType),
                                             town_depths::roleOf(d.questZone[2])==town_depths::Wounded};
            };
            deepway_voices::Voice camp[deepway_voices::Earshot];
            int heard=0;
            for(const auto &entry:m_world.m_creatures) {
                const Creature *other=entry.second;
                if(!other || other==creature || heard>=deepway_voices::Earshot || other->m_entityData.hp<=0 ||
                   !town_depths::expeditionSpeaker(other->m_entityData.questZone[2]))continue;
                if(plasma::Vector<3,float>(other->m_entityData.position-creature->m_entityData.position).squaredLength()>20.f*20.f)continue;
                camp[heard++]=voiceOf(*other);
            }
            speakNearby(creature->m_id,deepway_voices::greeting(voiceOf(*creature),camp,heard,look,round),true);return;
        }
    }
    if (ambush::actor(tag)) {
        if (const wchar_t *cry = ambush::shout(tag)) speakNearby(creature->m_id, cry, true);
        return;
    }
    if (wildcamps::actor(tag)) {
        if (const wchar_t *words = wildcamps::line(tag)) speakNearby(creature->m_id, words, true);
        return;
    }
    if (wildstories::actor(tag)) {
        if (const wchar_t *words = wildstories::line(tag)) speakNearby(creature->m_id, words, true);
        return;
    }
    if (roadstory::actor(tag)) { // 2.2.39: road stories (RoadStories.h)
        if(openRoadTale(*this,*creature) || openFenceTalk(*this,*creature) || openCompanyTalk(*this,*creature) || openDroverTalk(*this,*creature))return;
        speakRoad(*this,*creature,true);
        return;
    }
    // 2.2.40: a carter (TravelWaysClient.inl) talks over an open counter too; the trade is a topic.
    if (local::resident(tag) || storyActor(tag) || wildlife(*creature) || guild::actor(tag) ||
        (serviceAction(*creature) && !travel_ui::carter(m_world,*creature) && !innScreen(m_world,*creature)))
        return;
    if(freight::isCrew(tag) || sea_ships::wright(tag) || sea_ships::sailor(tag)) {
        speakNearby(creature->m_id,freight::pierWords(m_world,*creature,true),true);return;
    }
    // Wonders foretold, seen and remembered; the keeper's star-vault tune (WonderNights.inl).
    // A townsperson brings it up as news in conversation (LocalConversation.inl).
    closeChatMenu(*this);
    if (rumors::marker(*this,*creature)==1 && !serviceAction(*creature) &&
        !travel_ui::carter(m_world,*creature) && !innScreen(m_world,*creature) &&
        openChatMenu(*this,*creature,L"",L"")) return;
    const auto wonder=wonders::talk(m_world,*creature);
    if(!wonder.empty() && wollay::chatVoice(m_world,*creature).voice<0) {
        speakNearby(creature->m_id,wonder,true);return;
    }
    // 2.2.39 review: the traveler's epithet or oath is remarked on in passing (updateNearbySpeech), never here.
    if (const wchar_t *line=wollay::householdLine(m_world,*creature)) {
        const auto fair=m_world.m_hasMarketWard && creature->m_entityData.classType==ClassInnkeeper?
            local::invitation(m_world,*creature):std::wstring{};
        if(!fair.empty())speakNearby(creature->m_id,fair,true);
        else if(!openChatMenu(*this,*creature,line,wonder))
            speakNearby(creature->m_id,converse(*this,*creature,line,wonder),true);
        return;
    }
    // The host answers this one from its own book of the dead. The reply is
    // attached to the person speaking and also becomes the listener's memory.
    if(m_world.m_livingGeography && wollay::wardRole(*creature)==wollay::Wayfarer &&
       (wollay::wardActions(*creature)&wollay::HasLoad))return;
    if(country::traveller(tag)) {
        if(country::rival(country::job(tag)))askCompany(*this,*creature,country::CompanyAsk,m_world.m_day);
        else speakNearby(creature->m_id,country::line(m_world,*creature),true);
        return;
    }
    if (const wchar_t *line = wollay::wardLine(m_world, *creature, true)) {
        const int source=wollay::roadwitness::speaker(tag);
        const int report=creature->m_entityData.questZone[1];
        if(wollay::roadwitness::notebook(source) && wollay::roadwitness::known(report)) {
            const auto spoken=std::wstring(line)+L" "+wollay::roadwitness::words(report);
            if(speakNearby(creature->m_id,spoken,true)) {
                m_livingWitness=source;
                m_witnessRangeX=report;m_witnessRangeY=m_world.m_day;
            }
        } else {
            const auto fair=wollay::wardRole(*creature)==wollay::Keeper?local::invitation(m_world,*creature):std::wstring{};
            if(!fair.empty())speakNearby(creature->m_id,fair,true);
            else if(!openChatMenu(*this,*creature,line,wonder))
                speakNearby(creature->m_id,converse(*this,*creature,line,wonder),true);
        }
        return;
    }
    if (tag==omen::Spirit) {
        speakNearby(creature->m_id,L"I used to cross this road to the orchard. It was light under the trees, even at night.",true);
        return;
    }
    if (voices::marked(tag) && (tag&0xffff)==(0x8000|voices::Grove)) {
        speakNearby(creature->m_id,voices::keeperLine(),true);
        return;
    }
    if (voices::marked(tag) && (tag&0xffff)==(0x8000|voices::Dwarven)) {
        speakNearby(creature->m_id,L"Touch the old tablet. The marks on its edge match the turns of the stair we sealed.",true);
        return;
    }
    if (creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagHasDialog)) {
        speakNearby(creature->m_id,converse(*this,*creature,villagerSituation(m_world,*creature),wonder),true);
        return;
    }

    SpeechWidget *widget = 0;
    for (std::vector<SpeechWidget *>::iterator it = m_speechWidgets.begin(); it != m_speechWidgets.end(); ++it) {
        if (*it != m_speechWidgets.back() && (*it)->m_creature == creature) {
            widget = *it;
            break;
        }
    }
    if (widget) {
        if (!restart) {
            if (widget->isDialogFinished()) {
                widget->m_dialogIndex++;
                widget->m_readTime = 0;
                widget->m_textUncovered = 0;
            } else {
                widget->m_readTime = widget->getDialogDuration();
            }
            return;
        }
    } else {
        for (int i = 0; i + 1 < (int)m_speechWidgets.size(); i++) {
            if (m_speechWidgets[i]->m_creature == 0)
                widget = m_speechWidgets[i];
        }
        if (!widget)
            return;
    }
    std::vector<Dialog> dialogs;
    plasma::Vector<3, int> location = creature->m_entityData.questZone;
    Region::Record *record =
        m_world.getRecord(location[0] / ZonesPerSceneryRecord, location[1] / ZonesPerSceneryRecord);
    if (record && (record->level > m_player->m_entityData.level + QuestLevelRange ||
                   record->level < m_player->m_entityData.level - QuestLevelRange)) {
        location[0] = -1;
        location[1] = -1;
    }
    location[2] = (int)creature->m_id;
    if (creature->m_entityData.classType == ClassInnkeeper) {
        const auto fair=m_world.m_hasMarketWard?local::invitation(m_world,*creature):std::wstring{};
        if (!fair.empty()) {
            speakNearby(creature->m_id,fair,true);
            return;
        }
        Speech::Context context;
        m_world.m_speech.generateDialogs(L"innkeeper", &context, dialogs);
    } else {
        m_world.m_speech.generateQuest(&m_world, creature->m_entityData.speechExpression, location, dialogs);

    }
    if (dialogs.empty() || dialogs.front().phrases.empty()) {
        speakNearby(creature->m_id,converse(*this,*creature,villagerSituation(m_world,*creature),wonder),true);
        return;
    }
    if (!dialogs.empty() && !dialogs.front().phrases.empty()) {
        widget->getNode()->setVisible(true);
        widget->m_creature = creature;
        widget->m_anchorPosition = creature->m_drawnPosition;
        widget->m_dialogs = dialogs;
        widget->m_readTime = 0;
        widget->m_textUncovered = 0;
        widget->m_dialogIndex = 0;
        widget->m_choices.clear();
        widget->m_hoveredChoice = 0;
    }
}

int GameController::vendorQuote(const Item *item,int index)
{
    if (!item) return 0;
    if (const int fee=smithy::quote(*this,item); fee>=0) return fee;
    Creature *merchant=activeMerchant();
    if (merchant && m_tradeWidget->m_tabIndex==VendorTabBuyback &&
        m_tradeInventory.m_inventoryTabs.size()>VendorTabBuyback) {
        if (index<0) index=m_tradeWidget->m_hoveredCell[1];
        const auto &visible=m_tradeInventory.m_inventoryTabs[VendorTabBuyback];
        if (index>=0 && index<int(visible.size()) && &visible[index].item==item) {
            auto &book=m_player->m_playerData->recentSales;
            auto sale=book.find(m_world.getSeed(),m_returnRealm,merchant->m_id,index);
            if (sale!=book.recent.end()) return sale->paid;
        }
    }
    return m_player ? skill_tree::buyPrice(*m_player, item->price()) : item->price(); // 2.2.18: Haggler
}
Creature *GameController::activeMerchant()
{
    if (!m_boundMerchantId || !m_player || !m_tradePanel->isVisible() || !m_inventoryNode->isVisible())
        return nullptr;
    Creature *seller = m_world.creatureByID(m_boundMerchantId);
    return seller && seller == m_tradeCreature && shopping::canServe(*m_player, *seller) ? seller : nullptr;
}

void GameController::closeMerchant()
{
    if(m_player && (m_boundMerchantId || m_tradePanel->isVisible())) {
        auto &bag=m_player->m_inventory;
        if(bag.m_cursor.quantity>0) {
            const int tab=bag.itemTab(bag.m_cursor.item);
            if(tab>=0) {
                bag.stowStack(bag.m_cursor,tab);
                bag.m_cursor=ItemStack{};
                m_inventoryWidget->updateRows();
                m_inventoryWidget->updateScrollButton();
            }
        }
    }
    m_tradePanel->setVisible(false);
    m_tradeCreature = nullptr;
    m_boundMerchantId = 0;
    m_counterSlide=0.f;
    m_crownShelfSeller=0;m_crownShelfDay=-1;m_crownShelfCounts=0;
    m_nextMerchantHold = 0;
    m_tradeInventory.m_inventoryTabs.clear();
    m_tradeWidget->m_hoveredCell = plasma::Vector<2,int>(-1, -1);
}

void GameController::holdMerchant()
{
    auto now = GetTickCount64();
    if (now >= m_nextMerchantHold) {
        m_player->m_interactions.push_back(shopping::browse(m_boundMerchantId));
        m_nextMerchantHold = now + 650;
    }
}

void GameController::openInteraction()
{
    if (m_tradePanel->isVisible()) {
        if (activeMerchant()) return;
        closeMerchant();
    }
    std::map<long long, Creature *>::iterator found = m_world.m_creatures.find(m_interactionCreatureId);
    Creature *creature = found == m_world.m_creatures.end() ? 0 : found->second;
    if (!creature) return;
    if(shopping::takingCover(*creature))return;
    if (creature->m_entityData.classType == ClassAnalyzer) {
        m_enchantPanel->setVisible(true);
        m_enchantWidget->SetInventoryItem(-1, -1);
        m_enchantWidget->m_canIdentify = 1;
        return;
    }
    if (shopping::canServe(*m_player, *creature)) {
        legacy::stockCounter(*creature,m_world.m_day,m_player);
        night_service::stockIfBare(*creature); // 2.2.17: a stall cook's or road trader's own goods
        wollay::stockPortCounter(*creature,m_world.m_day);
        const int mine=mine_counter::theme(creature->m_entityData.questZone[2]);
        const char *shopName=creature->m_entityData.name;
        if(m_world.m_livingGeography && mine>=0 &&
           (!std::strcmp(shopName,"Provisioner") || !std::strcmp(shopName,"Camp Cook"))) {
            // A returning or remote seller may have an inventory from an older
            // snapshot. The ordinary shop still owns all purchases and sales.
            fieldcraft::stockMineCounter(creature->m_inventory,mine);
            speakNearby(creature->m_id,mine_counter::greeting(mine),true);
        }
        m_returnRealm=m_world.getName();
        if (m_world.m_client && !m_localServer) {
            sockaddr_in peer{}; int length=sizeof(peer);
            if (getpeername(m_socket,reinterpret_cast<sockaddr *>(&peer),&length)==0 && peer.sin_family==AF_INET)
                m_returnRealm+="@"+std::to_string(ntohl(peer.sin_addr.s_addr))+":"+std::to_string(ntohs(peer.sin_port));
            else m_returnRealm.clear();
        }
        m_boundMerchantId = creature->m_id;
        m_tradeCreature = creature;
        m_tradeWidget->m_tabIndex = VendorTabStock;
        m_tradePanel->setVisible(true);
        m_inventoryNode->setVisible(true);
        updateVendor();
        holdMerchant();
        smithy::greet(*this,*creature);
        const auto &plot=creature->m_entityData.questZone;
        if(glade::kind(plot[2])==glade::Miri || glade::kind(plot[2])==glade::Sailor)
            speakNearby(creature->m_id,glade::greeting(m_world,plot),true);
    }
    if (creature->m_entityData.classType == ClassAdapter) {
        m_adaptionWidget->offer(-1,-1);m_adaptionPanel->setVisible(true);
    }
}

// The shape as a smooth mesh, or null when it is none.
static plasma::SmoothMeshShape *smoothMeshShape(plasma::Shape *shape)
{
    if (shape && shape->getType() == plasma::SHAPE_SMOOTH_MESH)
        return (plasma::SmoothMeshShape *)shape;
    return 0;
}

// The shape as a text shape, or null when it is none.
static plasma::TextShape *textShape(plasma::Shape *shape)
{
    if (shape && shape->getType() == plasma::SHAPE_TEXT)
        return (plasma::TextShape *)shape;
    return 0;
}

void GameController::toggleCraftingWidget()
{
    m_craftingNode->setVisible(!m_craftingNode->isVisible());
    updateFormulas();
}

void GameController::toggleInventoryWidget()
{
    m_inventoryNode->setVisible(!m_inventoryNode->isVisible());
    if(m_world.m_hasMarketWard && m_inventoryNode->isVisible()) m_itemOpenGlint=640;
    m_inventoryWidget->updateRows();
    m_inventoryWidget->updateScrollButton();
    if (m_inventoryNode->isVisible())
        m_systemPanel->setVisible(false);
}

void GameController::toggleSkillWidget()
{
    m_skillsOpen = !m_skillsOpen;
    if (m_skillsOpen) {
        for (int i = 0; i < SkillCount; ++i)
            m_skillWidget->m_skillLevels[i] = m_player->m_entityData.skillLevels[i];
        m_skillWidget->m_specialization = m_player->m_entityData.specialization;
        m_craftingNode->setVisible(false);
        m_blueprintNode->setVisible(false);
    }
}

void GameController::toggleSystemWidget()
{
    m_systemPanel->setVisible(!m_systemPanel->isVisible());
    if (m_systemPanel->isVisible()) {
        m_helpNode->setVisible(false);
        m_inventoryNode->setVisible(false);
    }
}

#include "SpecialItemUse.inl"
#include "AirWaysClient.inl" // 2.2.39: streaks, thermal motes, the riders' keys and sounds, the reticle words

// Updates the start menu, world, interface, player input, camera and streaming requests in that order. The region lock stays held until the end of the frame.
void GameController::update(int elapsed)
// The interface is laid out in pixels: the bars', tags' and panels' translations (x, y; insets
// from the window's edges or centre), the skill panel's grid, the previews' offsets from the
// pointer. Colours are RGBA, 0..1 (0..255 for the chat's Vector<3, unsigned char> colours). The
// floating texts (TextFX) have a colour, a duration in milliseconds, an offset and a size in
// pixels and a rise in pixels over their duration; an outline an eighth of the size in a tenth of
// the colour. The temperature shown is -20 + 60 times the world's blended temperature (degrees).
// The lights have a radius in blocks, an RGB colour and a duration.
{
    int milliseconds=int(simulationInterval(static_cast<unsigned>(elapsed)));
    // A lost connection ends the session. The start menu's panel moves between the title screen and
    // the game screen.
    if(m_arrivalUnavailable.load()==1) {
        m_arrivalUnavailable.store(2);
        if(m_connected)disconnect(true);
        else {
            m_gameScreen->setVisible(false);m_startScreen->setVisible(false);m_mapOpen=false;
            changeWorld(int(GetTickCount64() & 0x7fffffff),"");
            m_worldListScreen->setVisible(true);
            m_connectionErrorNode->setParent(m_worldListScreen);
        }
        m_connectionErrorNode->setText(L"No safe approach remains near this town. Choose another world or restore its streets.");
        return;
    }
    if(m_connected && m_remoteConnectionLost.load()) {
        disconnect(true);
        return;
    }
    if (m_startScreen->isVisible()) {
        if (m_optionsPanel->m_parent != m_startScreen)
            m_optionsPanel->setParent(m_startScreen);
        // 2.2.17: Nova's own logo (NovaLogo.h, drawn by the start menu) replaces start.plx's.
        if (m_cubeWorldLogo)
            m_cubeWorldLogo->setVisible(!m_optionsPanel->isVisible() && !nova_logo::ready(m_engine));
        m_startMenuNode->setVisible(!m_optionsPanel->isVisible());
        m_startMenuWidget->place(m_windowWidth, m_windowHeight);
    } else if (m_optionsPanel->m_parent != m_gameScreen) {
        m_optionsPanel->setParent(m_gameScreen);
    }

    // The radius around the camera within which every chunk of the view square has its mesh: the
    // nearest chunk without one (or holding another zone) limits it. It is blended, less the 22.4
    // blocks of fog, and kept tiny while another world than the selected one is loaded.
    field_timing::mark(field_timing::BeforeWorldLock);
    m_world.enterRegions();
    field_timing::mark(field_timing::WorldLock);
    if (m_arrivalCameraYaw>=0 && (m_firstStreet.sight || m_gameScreen->isVisible()) &&
        !worldChangePending() && (!m_returnCamera || !m_remoteArrivalPending)) {
        const auto body=m_player->m_entityData.position;
        auto view=shrine_view::at(body,102.f,float(m_arrivalCameraYaw),11.f);
        if(m_returnCamera) {
            BytesIO bytes;bool found=false;
            EnterCriticalSection(&m_charactersLock);
            bool read=!m_cameraBookmarkKey.empty() && m_charactersDatabase.readOptional(m_cameraBookmarkKey,bytes,found);
            LeaveCriticalSection(&m_charactersLock);
            shrine_view::Bookmark old;
            bool saved=read && found && bytes.size()==sizeof(old);
            if(saved){bytes.read(&old,sizeof(old));saved=old.belongs(body);}
            view=shrine_view::arrival(m_world,body,m_player->sightPosition(),saved?old:view,saved);
        }
        m_cameraDistance=m_targetCameraDistance=view.zoom;
        m_cameraRotation=m_targetCameraRotation=plasma::Vector<3,float>(view.pitch,0.0f,view.yaw);
        m_arrivalCameraYaw=-1;m_returnCamera=false;
    }
    // Acceptance runs use this optional read-only stream to time real walks and
    // correlate player-height captures with the live world and its loaded actors.
    static const wchar_t *surveyPath=_wgetenv(L"NOVA_FIELD_SURVEY");
    if(m_player && m_gameScreen->isVisible() && !worldChangePending()) roads::logWalk(m_world,*m_player,m_cameraRotation[2]);
    if (surveyPath && *surveyPath && m_player && m_player->m_playerData &&
        m_gameScreen->isVisible() && (!m_world.getName().empty() || m_connected) && !worldChangePending()) {
        playtest::observeFrame(elapsed);
        static ULONGLONG lastSurvey=0;
        const auto now=GetTickCount64();
        if (now-lastSurvey>=1000) {
            lastSurvey=now;
            static std::ofstream out(surveyPath,std::ios::app);
            if (out.tellp()==0)
                out<<"tick_ms\tworld\tseed\tday\tclock_ms\tx\ty\tz\tfeet_block\tstanding_block\tsky_block\tland_x\tland_y\tbiome\tregion_margin\tlevel\tcap\tnearby_npcs\tclosest\tloaded_objects\n";
            const auto &e=m_player->m_entityData;
            const int x=int(e.position[0]),y=int(e.position[1]),z=int(e.position[2]);
            if (x>=0 && y>=0 && x<BlocksPerWorld && y<BlocksPerWorld) {
                auto *zone=m_world.zone(x/256,y/256);
                if (zone) {
                    const auto land=wollay::landAt(m_world.m_generationSeed,x,y,m_world.m_compactSettlements,m_world.m_livingGeography);
                    int count=0; float nearestSq=120.f*120.f;
                    const char *nearestName="";
                    for (const auto &entry:m_world.m_creatures) {
                        const auto &actor=entry.second->m_entityData;
                        if (actor.hp<=0 || actor.hostilityType!=HostilityFriendlyNpc) continue;
                        plasma::Vector<3,float> offset(actor.position-e.position);
                        float d=offset.squaredLength();
                        if (d>120.f*120.f) continue;
                        ++count;
                        if (d<nearestSq) { nearestSq=d; nearestName=actor.name; }
                    }
                    int feet=int(e.position[2]-Fixed(e.appearance.size[2]*.5f));
                    auto block=[&](int h) {return int(m_world.getBlock(x,y,h,zone).blockType());};
                    out<<now<<'\t'<<(m_connected ? "remote/"+m_serverAddress : m_world.getName())<<'\t'<<m_world.getSeed()<<'\t'<<m_world.m_day<<'\t'<<m_world.getTime()
                       <<std::fixed<<std::setprecision(3)<<'\t'<<e.position[0].raw/65536.<<'\t'<<e.position[1].raw/65536.
                       <<'\t'<<e.position[2].raw/65536.<<'\t'<<block(feet-1)<<'\t'<<block(feet)<<'\t'<<block(z+2)
                       <<'\t'<<land.x<<'\t'<<land.y<<'\t'<<land.biome<<'\t'<<land.boundary<<'\t'<<e.level<<'\t'
                       <<m_player->m_playerData->explorationCap()<<'\t'<<count<<'\t'<<nearestName<<'\t'<<zone->m_objects.size()<<'\n';
                    out.flush();
                    playtest::observeScene(*this,surveyPath,now);
                    for(const auto &entry:m_world.m_airships) {
                        const auto *ship=entry.second;
                        if(!ship || (ship->unused08!=omen::SpectralHull && ship->unused08!=stillwater::hull))continue;
                        static std::ofstream voyages(std::filesystem::path(std::wstring(surveyPath)+L".ferries.tsv"),std::ios::app);
                        if(voyages.tellp()==0)voyages<<"tick_ms\thome_x\thome_y\touter_x\touter_y\tship_x\tship_y\tship_z\trider\thull_type\n";
                        voyages<<now<<'\t'<<toBlocks(ship->home[0])<<'\t'<<toBlocks(ship->home[1])
                              <<'\t'<<toBlocks(ship->destination[0])<<'\t'<<toBlocks(ship->destination[1])
                              <<std::fixed<<std::setprecision(3)<<'\t'<<toBlocks(ship->currentPosition[0])
                              <<'\t'<<toBlocks(ship->currentPosition[1])<<'\t'<<toBlocks(ship->currentPosition[2])
                              <<'\t'<<ship->riders.count(m_player->m_id)<<'\t'<<int(ship->unused08)<<'\n';
                        voyages.flush();
                    }
                }
            }
        }
    }
    // 2.2.9: the view radius is the render distance's reach (meshReach), inside the chunk square.
    // 2.2.10: the menu world's set is fogged at menu_backdrop::ViewReach.
    m_viewRadius = (std::min)(menu_backdrop::reach(meshReach(m_options.renderDistance)), m_viewDistance * 0.5f * BlocksPerChunk);
    float radiusSquared = m_viewRadius * m_viewRadius;
    for (int x = m_chunkOrigin[0]; x < m_chunkOrigin[0] + m_viewDistance; x++) {
        for (int y = m_chunkOrigin[1]; y < m_chunkOrigin[1] + m_viewDistance; y++) {
            if (x < 0 || y < 0 || x >= ChunksPerWorld || y >= ChunksPerWorld)
                continue;
            Chunk *chunk = &m_chunks[(y % m_viewDistance) * m_viewDistance + x % m_viewDistance];
            const bool ready=chunk->hasPublishedMesh(x,y);
            if (!ready) {
                plasma::Vector<3, Fixed> center((Fixed(x) - Fixed(-0.5)) * Fixed(BlocksPerChunk),
                                                (Fixed(y) - Fixed(-0.5)) * Fixed(BlocksPerChunk), m_cameraPosition[2]);
                plasma::Vector<3, float> offset(center - m_cameraPosition);
                float distanceSquared = offset[0] * offset[0] + offset[1] * offset[1];
                if (distanceSquared < radiusSquared)
                    radiusSquared = distanceSquared;
            }
        }
    }
    float radius = (float)sqrt(radiusSquared) - 22.4f;
    // 2.2.16 (the player: white flashes "just after it unfreezes"): after a long frame the blend factor was
    // about 1, so the meshed radius (the outdoor fog's reach) snapped straight to the nearest unmeshed
    // chunk and the land vanished into the fog for a moment. The step counts at most 50 ms.
    float factor = blendFactor((std::min)(milliseconds, 50), 0.001f);
    m_loadedMeshRadius = (1.0f - factor) * m_loadedMeshRadius + factor * radius;
    if (m_loadedMeshRadius < 0.0001f || worldChangePending())
        m_loadedMeshRadius = 0.0001f;
    if (const wchar_t *probePath = _wgetenv(L"NOVA_PLAYTEST_UI")) {
        static std::uint64_t lastSight = 0;
        const auto nowSight = session_clock::milliseconds();
        if (*probePath && nowSight - lastSight > 2000) {
            lastSight = nowSight;
            const auto &probe = streamingProbe();
            const auto &sight = menu_backdrop::sightProbe();
            if (FILE *f = _wfopen((std::wstring(probePath) + L".sight.txt").c_str(), L"a")) {
                fprintf(f, "%llu mesh_radius %.0f view_radius %.0f used %lld budget %lld waiting %d evicted %d unmeshable %d nearest_waiting_chunks %.1f fog %.0f meshed_sight %.0f country %.0f haze %.2f\n",
                        nowSight, m_loadedMeshRadius, m_viewRadius, probe.used.load(), probe.budget.load(), probe.waiting.load(),
                        probe.evicted.load(), probe.unmeshable.load(), std::sqrt(float(probe.nearestWaiting.load())),
                        sight.fog.load(), sight.meshed.load(), sight.country.load(), sight.haze.load());
                fclose(f);
            }
        }
    }

    // The start menu's screens. "Please wait..." covers a world that is not loaded around the camera
    // yet.
    m_backButton->setVisible(m_characterListScreen->isVisible() || m_characterCreationScreen->isVisible() ||
                             m_worldListScreen->isVisible() || m_worldCreationScreen->isVisible() ||
                             m_connectScreen->isVisible());
    // A local mesh can depict an empty town while the host restores its trade
    // counters and dropped items. Subsequent zone crossings stay continuous.
    const bool joined=m_connected && m_remoteLayoutReady && m_remoteClockReady &&
        !worldChangePending() && m_player && m_world.getName()==m_worldName;
    bool playableView=false;
    if(joined && (!m_sceneMeshReady || m_remoteArrivalPending || m_firstStreet.sight)) {
        const auto &p=m_player->m_entityData.position;
        const int zx=int(p[0])/BlocksPerZone,zy=int(p[1])/BlocksPerZone;
        const Zone *home=m_world.zone(zx,zy);
        auto published=[&](const auto &pos){
            int x=int(pos[0])/BlocksPerChunk,y=int(pos[1])/BlocksPerChunk;
            return m_chunks && m_viewDistance>0 && x>=0 && y>=0 && x<ChunksPerWorld && y<ChunksPerWorld &&
                m_chunks[(y%m_viewDistance)*m_viewDistance+x%m_viewDistance].hasPublishedMesh(x,y);
        };
        playableView=arrivalView.localView(GetTickCount64(),zx,zy,home && home->m_travelCampBase>=0 &&
            published(p) && published(m_cameraPosition) && wollay::currentDeepScar(m_world,*home));
    } else arrivalView={};
    if (joined && m_remoteArrivalPending) {
        const auto &pos=m_player->m_entityData.position;
        const int zx=int(pos[0])/BlocksPerZone,zy=int(pos[1])/BlocksPerZone;
        const Zone *home=m_world.zone(zx,zy);
        if (home && (!home->m_needsServerUpdate || playableView)) {
            m_remoteArrivalPending=false;
            playtest::zoneStream(home->m_needsServerUpdate?"arrival-streaming-props":"guest-arrival-ready",zx,zy);
        }
    }
    const bool waitingForHost=m_connected && m_remoteArrivalPending;
    bool presentingStreet=false;
    if (m_firstStreet.sight && m_player && !worldChangePending()) {
        const auto &feet=m_player->m_entityData.position;
        const bool departed=std::abs(int(feet[0])-m_firstStreet.x)>48 || std::abs(int(feet[1])-m_firstStreet.y)>48;
        const auto now=GetTickCount64();
        if (!m_streetReadySince && m_loadedMeshRadius>=PlayableMeshRadius && !waitingForHost) {
            m_streetReadySince=m_streetAdvancedAt=now;
            m_streetLastRange=m_visibleTerrainSight;
        }
        if(m_streetReadySince && m_visibleTerrainSight>=m_streetLastRange+12.f) {
            m_streetLastRange=m_visibleTerrainSight;
            m_streetAdvancedAt=now;
        }
        // A stuck distant column cannot hold a standable character indefinitely.
        const bool timedOut=m_streetReadySince && (now-m_streetAdvancedAt>=6500 || now-m_streetReadySince>=22500);
        m_previousStreetTarget=m_firstStreet.opticalRange(m_viewRadius-22.4f);
        if (departed || timedOut || playableView || m_streetCameraCovered) {
            m_streetReleaseReason=departed ? 3 : m_streetCameraCovered ? 1 : 2;
            m_firstStreet={};
            m_streetReadySince=0;
        } else presentingStreet=true;
    }
    // The loaded radius measures the nearest unfinished chunk, even behind the traveler.
    // A remesh after arrival must not replace an already displayed scene with a clear frame.
    const bool fieldView=m_player && !m_startScreen->isVisible() && !m_characterCreationScreen->isVisible() &&
        !m_worldCreationScreen->isVisible() && !m_characterListScreen->isVisible() && !m_worldListScreen->isVisible() &&
        !m_connectScreen->isVisible() && !worldChangePending();
    if(fieldView) {
        const auto &position=m_player->m_entityData.position;
        if(m_sceneMeshReady && plasma::Vector<3,float>(position-m_lastScenePosition).squaredLength()>64.f*64.f)
            m_sceneMeshReady=false;
        if((m_loadedMeshRadius>=PlayableMeshRadius || playableView) && !waitingForHost && !presentingStreet)m_sceneMeshReady=true;
        m_lastScenePosition=position;
    } else m_sceneMeshReady=false;
    // 2.2.222f (the player: "now the camera is looking up at the sky, and it had to slowly move down and it
    // was choppy"): the title no longer opens on the sky and tilts down. While the menu world's lookout
    // is being chosen (its map loading, a snow or ash world set aside for the next seed) and the ground
    // under the camera is built, the menu shows "Please wait..." as any loading world does; the view
    // then appears with the camera already in its place. Fifteen seconds at most.
    bool menuHold = false;
    if (menu_backdrop::live().load() && m_player && !worldChangePending()) {
        if (menu_backdrop::rerollWanted().exchange(false)) {
            // A menu world in snow or ash country: the next seed (MenuBackdrop.h reroll).
            menu_backdrop::reroll();
            changeWorld(int(GetTickCount64() & 0x7fffffff), "");
        } else {
            const auto shot = menu_backdrop::titleShot(m_world);
            // 2.2.222g: the lookout's stone circle (MenuStage.h), laid once its zones are here.
            if (menu_stage::builtKey() != menu_backdrop::worldKey(m_world) && menu_backdrop::settled(m_world)) {
                m_world.enterZones();
                const bool laid = menu_stage::build(m_world);
                m_world.leaveZones();
                if (laid) {
                    const auto place = menu_backdrop::site(m_world);
                    const int stamp = session_clock::stamp();
                    for (int cx = (place.x - 26) / BlocksPerChunk; cx <= (place.x + 26) / BlocksPerChunk; ++cx)
                        for (int cy = (place.y - 26) / BlocksPerChunk; cy <= (place.y + 26) / BlocksPerChunk; ++cy) {
                            Chunk &chunk = m_chunks[(cy % m_viewDistance) * m_viewDistance + cx % m_viewDistance];
                            EnterCriticalSection(&chunk.lock);
                            if (chunk.position == plasma::Vector<2, int>(cx, cy)) {
                                chunk.needsRemesh = true;
                                chunk.remeshTime = stamp;
                            }
                            LeaveCriticalSection(&chunk.lock);
                        }
                }
            }
            menu_backdrop::probeNote(m_world, shot);
            static unsigned long long heldWorld = ~0ull, heldSince = 0;
            const unsigned long long world = menu_backdrop::worldKey(m_world), tick = GetTickCount64();
            if (heldWorld != world) {
                heldWorld = world;
                heldSince = tick;
            }
            // The land round the camera is meshed before the view opens (320 blocks: about four
            // seconds more), so it never opens on half-built ground or on the far country's stand-ins
            // (flat crown pads, town outlines) right under the camera.
            menuHold = (!shot.ready || m_loadedMeshRadius < 320.f) && tick - heldSince < 15000 &&
                       (m_startScreen->isVisible() || m_connectScreen->isVisible());
        }
    }
    m_waitNode->setVisible(
        !((((m_sceneMeshReady || m_loadedMeshRadius>=PlayableMeshRadius) && !waitingForHost && !presentingStreet) || m_startScreen->isVisible() ||
           m_characterListScreen->isVisible() || m_connectScreen->isVisible() || m_worldListScreen->isVisible()) &&
          !worldChangePending()) || menuHold);
    // Patch 722 (the player: "Remove the multiplayer worlds button on the top right"): worlds joined online
    // are reached by hosting or by a join code, so the list no longer switches.
    m_worldListButton->setVisible(false);
    m_connectScreenButton->setVisible(m_worldListScreen->isVisible());
    m_hostButton->setVisible(m_worldListScreen->isVisible());
    m_connectButton->setVisible(m_connectScreen->isVisible());
    m_chatWidget->refreshAge();
    if (m_chatWidget->m_typeboxActive)
        m_chatWidget->m_changed = true;
    m_gameScreen->setVisible(!m_characterCreationScreen->isVisible() && !m_characterListScreen->isVisible() &&
                             !m_connectScreen->isVisible() && !m_waitNode->isVisible() &&
                             !m_worldCreationScreen->isVisible());
    if(m_connected && m_player && !m_fieldPresented.load() && m_remoteLayoutReady && m_remoteClockReady &&
       !m_remoteArrivalPending && !m_startScreen->isVisible() && m_gameScreen->isVisible()) {
        m_player->m_awaitingField=false;
        m_fieldPresented.store(true);
        // Patch 724 (the player: "When you first join the world after hosting, it should say in chat what the code
        // is, and then that you can also find the code in the pause menu"): said when the world has
        // appeared (said at the connection, the lines had gone by the time the loading screen lifted).
        if(m_hostCodePending && hosting::up()) {
            m_hostCodePending=false;
            const auto &invite=hosting::session().invitation;
            const plasma::Vector<3, unsigned char> color(255, 128, 51);
            if(!invite.internet)m_chatWidget->printMessage(invite.note + L"\n", color);
            m_chatWidget->printMessage(L"Hosting. Join code: " + widenString(invite.code) + (m_hostCodeCopied ? L" (copied)\n" : L"\n"), color);
            m_chatWidget->printMessage(L"Friends paste it under Connect to server. The code is also in the pause menu.\n", color);
        }
        const auto &p=m_player->m_entityData.position;
        playtest::zoneStream("guest-field-playable",int(p[0])/BlocksPerZone,int(p[1])/BlocksPerZone);
    }
    m_nameError->setVisible(false);

    serviceMenuJob(); // 2.2.18 (FREEZE K): a finished menu catalog write takes effect
    // A new character's name: 2 to 15 characters, and none of the saved characters' names.
    if (m_characterCreationScreen->isVisible()) {
        std::wstring name = m_characterNameNode->getText(L"edit", true);
        // The code walks the name's characters without effect.
        for (std::wstring::iterator it = name.begin(); it != name.end(); ++it) {
        }
        bool valid;
        std::vector<Creature *>::iterator it;
        for (it = m_characters.begin(); it != m_characters.end(); ++it) {
            if (widenString(std::string((*it)->m_entityData.name)) == name)
                break;
        }
        if (it != m_characters.end()) {
            m_nameError->setVisible(true);
            m_nameError->setText(L"There is already a character with that name.");
            valid = false;
        } else {
            valid = name.size() >= 2 && name.size() <= 15;
        }
        // 2.2.222g: the button is always there, greyed (and deaf) until the name will do.
        const bool ready = valid || menuJobBusy();
        m_createCharacterButton->setVisible(true);
        static int wasReady = -1;
        if (wasReady != int(ready)) {
            wasReady = int(ready);
            m_createCharacterButton->widget()->setEnabled(ready);
        }
        skin::greyed(0) = ready ? nullptr : m_createCharacterButton;
    }

    // A new world: a name of two characters or more that no saved world has, and a seed of digits.
    if (m_worldCreationScreen->isVisible()) {
        std::wstring name = m_worldNameNode->getText(L"edit", true);
        // The code walks the name's characters without effect.
        for (std::wstring::iterator it = name.begin(); it != name.end(); ++it) {
        }
        std::wstring seed = m_worldSeedNode->getText(L"edit", true);
        bool badSeed = false;
        for (std::wstring::iterator it = seed.begin(); it != seed.end(); ++it) {
            if (*it < L'0' || *it > L'9')
                badSeed = true;
        }
        bool valid;
        std::vector<WorldInfo *>::iterator it;
        for (it = m_worlds.begin(); it != m_worlds.end(); ++it) {
            if (widenString((*it)->m_name) == name)
                break;
        }
        if (it != m_worlds.end()) {
            m_nameError->setVisible(true);
            m_nameError->setText(L"There is already a world with that name.");
            valid = false;
        } else {
            // 2.2.222g (the player: "if you leave the seed empty, it just makes a random seed"): an empty seed will do.
            valid = !badSeed && name.size() > 1;
        }
        // 2.2.222g: always there, greyed (and deaf) until the entries will do, like Create Character.
        m_createWorldButton->setVisible(true);
        static int worldReady = -1;
        if (worldReady != int(valid)) {
            worldReady = int(valid);
            m_createWorldButton->widget()->setEnabled(valid);
        }
        skin::greyed(1) = valid ? nullptr : m_createWorldButton;
    }

    // Behind the title and connect screens, and the character and world lists, the camera circles the
    // scene.
    if ((m_startScreen->isVisible() || m_connectScreen->isVisible()) && !m_waitNode->isVisible()) {
        if (menu_backdrop::live().load() && m_player) {
            // 2.2.222f: Alpha's title camera (its distance, its ten degrees down, its slow turn, a
            // left-drag turning it), over the lookout's pivot. The turn starts toward the town each
            // time a menu world is first shown; nothing else ever moves or tilts it.
            static unsigned long long shownWorld = ~0ull;
            const unsigned long long world = menu_backdrop::worldKey(m_world);
            m_cameraDistance = m_targetCameraDistance = menu_backdrop::TitleOrbit;
            m_targetCameraRotation[0] = menu_backdrop::TitlePitch;
            m_targetCameraRotation[1] = 0.0f;
            if (shownWorld != world) {
                shownWorld = world;
                m_targetCameraRotation[2] = menu_backdrop::lastShot().yaw;
                m_cameraRotation = m_targetCameraRotation;
                menu_backdrop::probeShown(m_targetCameraRotation[2]);
            }
            m_targetCameraRotation[2] += milliseconds * menu_backdrop::TitleSpin;
            m_cameraRotation[0] = menu_backdrop::TitlePitch;
            m_cameraRotation[1] = 0.0f;
        } else {
            m_cameraDistance = MenuCameraDistance;
            m_targetCameraRotation[0] = MenuCameraPitch;
            m_targetCameraRotation[2] += milliseconds * 0.003f;
        }
        // 2.2.222: the menu world's lookout is real ground; a body placed before its zone was built
        // rises onto it.
        if (menu_backdrop::live().load() && m_player) {
            auto &body = m_player->m_entityData;
            const auto stand = menu_backdrop::lookout(m_world, body.appearance.size[2]);
            const float awayX = float(body.position[0] - stand[0]), awayY = float(body.position[1] - stand[1]);
            // 2.2.222b: the lookout moves once, from the town to the great falls, when the region
            // records round the start have loaded; the body follows it there.
            if (float(body.position[2]) < float(stand[2]) - .3f || awayX * awayX + awayY * awayY > 36.f) {
                body.position = stand;
                body.velocity = plasma::Vector<3, float>(0.f, 0.f, 0.f);
                m_player->m_drawnPosition = stand;
            }
        }
    }
    // The menu world's sky is held (MenuBackdrop.h): 15:30 on a clear summer day of its calendar.
    // The clock found on entry is handed back by changeWorld, so the menu never moves a real
    // world's day or hour.
    if (m_world.getName().empty() && !m_connected && !worldChangePending()) {
        auto &held = menu_backdrop::clock();
        if (!held.held) {
            held.held = true;
            held.savedDay = m_world.m_day;
            held.savedTime = m_world.m_time;
        }
        if (menu_backdrop::live().load()) {
            const unsigned daySeed = unsigned(m_world.m_generationSeed);
            if (held.day < 0 || held.daySeed != daySeed) {
                const auto site = menu_backdrop::site(m_world);
                held.day = menu_backdrop::clearDay(daySeed, site.x, site.y);
                held.daySeed = daySeed;
            }
            m_world.m_day = held.day;
        }
        m_world.m_time = menu_backdrop::LookoutTime;
    }
    // The character and world creation screens open on one framed shot of the set: the camera looks
    // over the dais into the valley and the character faces it. 2.2.11: a left-drag orbits the
    // camera round the character (any yaw, tilt within PitchLow..PitchHigh), a right-drag turns the
    // character (handleMouseMove). The body is held on the dais's centre column, so it stands
    // exactly in the middle of the dais whatever nudged it since it arrived.
    if (menu_backdrop::live().load() && !m_waitNode->isVisible() &&
        (m_characterCreationScreen->isVisible() || m_worldCreationScreen->isVisible())) {
        m_cameraDistance = menu_backdrop::FrameDistance;
        m_targetCameraRotation[0] = (std::max)(float(menu_backdrop::PitchLow),
                                               (std::min)(float(menu_backdrop::PitchHigh), m_targetCameraRotation[0]));
        m_player->m_entityData.rotation[2] = menu_backdrop::faceYaw(m_world) + menu_backdrop::turn();
        auto &body = m_player->m_entityData;
        const auto centre = menu_backdrop::lookout(m_world, body.appearance.size[2]);
        // 2.2.222: the lookout is real ground; a body placed before its zone was built rises onto it.
        if (float(body.position[2]) < float(centre[2]) - .3f) {
            body.position[2] = centre[2];
            body.velocity[2] = 0.f;
            m_player->m_drawnPosition[2] = centre[2];
        }
        if (body.position[0].raw != centre[0].raw || body.position[1].raw != centre[1].raw) {
            body.position[0] = centre[0];
            body.position[1] = centre[1];
            body.velocity[0] = body.velocity[1] = 0.f;
            m_player->m_drawnPosition[0] = centre[0];
            m_player->m_drawnPosition[1] = centre[1];
        }
    }

    // The saved-character rows are centered and blended into position. They scroll by m_characterListScrollSpeed; the row under the pointer is selected and receives its Select or Create, Menu and Delete buttons.
    if (m_characterListScreen->isVisible() && !m_waitNode->isVisible()) {
        m_cameraDistance = MenuCameraDistance;
        m_targetCameraRotation[0] = MenuCameraPitch;
        m_targetCameraRotation[2] += milliseconds * 0.005f;
        if (!m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT) && !m_characterRows.empty()) {
            // The list's layout, in pixels: kept 10 pixels inside the window (20 for both edges), its row
            // buttons 20 pixels inside the row.
            float top = m_characterRows.front()->widget()->viewY();
            float minimumTop = 10.0f;
            float maximumBottom = (float)(m_windowHeight - 10) - m_characterRows.back()->widget()->getViewHeight();
            float height = m_characterRows.back()->widget()->viewY() +
                           m_characterRows.back()->widget()->getViewHeight() -
                           m_characterRows.front()->widget()->viewY();
            if ((int)height < m_windowHeight - 20) {
                minimumTop = (float)(m_windowHeight / 2 - (int)height / 2);
                maximumBottom =
                    (float)((int)height / 2 + m_windowHeight / 2) - m_characterRows.back()->widget()->getViewHeight();
            }
            if (top > minimumTop) {
                blend(top, minimumTop, milliseconds, 0.01f);
                float shift = top - m_characterRows.front()->widget()->viewY();
                for (std::vector<plasma::Node *>::iterator it = m_characterRows.begin(); it != m_characterRows.end();
                     it++) {
                    plasma::Widget *widget = (*it)->widget();
                    widget->moveTo((float)(m_windowWidth / 2) - (*it)->widget()->viewWidth() * 0.5f,
                                   (*it)->widget()->viewY() + shift, true);
                }
            }
            float bottom = m_characterRows.back()->widget()->viewY();
            if (minimumTop > m_characterRows.front()->widget()->viewY() && maximumBottom > bottom) {
                blend(bottom, maximumBottom, milliseconds, 0.01f);
                float shift = bottom - m_characterRows.back()->widget()->viewY();
                for (std::vector<plasma::Node *>::iterator it = m_characterRows.begin(); it != m_characterRows.end();
                     it++) {
                    plasma::Widget *widget = (*it)->widget();
                    widget->moveTo((float)(m_windowWidth / 2) - (*it)->widget()->viewWidth() * 0.5f,
                                   (*it)->widget()->viewY() + shift, true);
                }
            }
            int index = 0;
            for (std::vector<plasma::Node *>::iterator it = m_characterRows.begin(); it != m_characterRows.end();
                 it++) {
                plasma::Widget *widget = (*it)->widget();
                widget->moveTo((float)(m_windowWidth / 2) - (*it)->widget()->viewWidth() * 0.5f,
                               (*it)->widget()->viewY() + m_characterListScrollSpeed * 0.001f * milliseconds, true);
                if ((*it)->widget()->isPointerOver()) {
                    if (index != m_selectedCharacter)
                        m_deleteCharacterButton->setVisible(false);
                    m_selectedCharacter = index;
                }
                index++;
            }
        }
        if (!m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT) && m_selectedCharacter >= 0 &&
            m_selectedCharacter < (int)m_characterRows.size()) {
            float bottom = m_characterRows[m_selectedCharacter]->widget()->viewY() +
                           m_characterRows[m_selectedCharacter]->widget()->getViewHeight();
            float right = m_characterRows[m_selectedCharacter]->widget()->viewX() +
                          m_characterRows[m_selectedCharacter]->widget()->viewWidth();
            m_selectCharacterButton->widget()->moveTo(
                right - m_selectCharacterButton->widget()->viewWidth() - 20.0f,
                bottom - m_selectCharacterButton->widget()->getViewHeight() - 20.0f, true);
            m_selectCharacterButton->setVisible(true);
            right = m_characterRows[m_selectedCharacter]->widget()->viewX() +
                    m_characterRows[m_selectedCharacter]->widget()->viewWidth();
            m_characterMenuButton->widget()->moveTo(right - m_characterMenuButton->widget()->viewWidth() - 20.0f,
                                                    m_characterRows[m_selectedCharacter]->widget()->viewY() + 20.0f,
                                                    true);
            m_characterMenuButton->setVisible(true);
            m_deleteCharacterButton->widget()->moveTo(m_characterRows[m_selectedCharacter]->widget()->viewX() +
                                                          m_characterRows[m_selectedCharacter]->widget()->viewWidth() +
                                                          20.0f,
                                                      m_characterRows[m_selectedCharacter]->widget()->viewY(), true);
        } else {
            m_selectCharacterButton->setVisible(false);
            m_characterMenuButton->setVisible(false);
            m_deleteCharacterButton->setVisible(false);
        }
        // The row after the saved characters creates one.
        if (m_selectedCharacter >= (int)m_characters.size()) {
            m_deleteCharacterButton->setVisible(false);
            m_characterMenuButton->setVisible(false);
            m_selectCharacterButton->setText(L"Create");
        } else {
            // 2.2.39: a fallen or settled mortal is remembered, not played (Lifeways.h).
            m_selectCharacterButton->setText(m_selectedCharacter>=0 && m_characters[m_selectedCharacter]->m_slotUnreadable ?
                                             L"Retry" : m_selectedCharacter >= 0 && lifeway::ended(*m_characters[m_selectedCharacter]) ?
                                             L"At rest" : L"Select");
        }
        blend(m_characterListScrollSpeed, 0.0f, milliseconds, 0.005f);
    } else {
        m_characterListScrollSpeed = 0;
    }

    // The world list, laid out the same way; its rows map to world indices through m_worldRowIndices
    // and back through m_worldRowsByIndex, and the selected world gets m_selectWorldButton (Select or
    // Create), m_worldMenuButton and m_deleteWorldButton.
    if (m_worldListScreen->isVisible() && !m_waitNode->isVisible()) {
        m_cameraDistance = MenuCameraDistance;
        m_targetCameraRotation[0] = MenuCameraPitch;
        m_targetCameraRotation[2] += milliseconds * 0.005f;
        if (!m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT) && !m_worldRows.empty()) {
            float top = m_worldRows.front()->widget()->viewY();
            float minimumTop = 10.0f;
            float maximumBottom = (float)(m_windowHeight - 10) - m_worldRows.back()->widget()->getViewHeight();
            float height = m_worldRows.back()->widget()->viewY() + m_worldRows.back()->widget()->getViewHeight() -
                           m_worldRows.front()->widget()->viewY();
            if ((int)height < m_windowHeight - 20) {
                minimumTop = (float)(m_windowHeight / 2 - (int)height / 2);
                maximumBottom =
                    (float)((int)height / 2 + m_windowHeight / 2) - m_worldRows.back()->widget()->getViewHeight();
            }
            if (top > minimumTop) {
                blend(top, minimumTop, milliseconds, 0.01f);
                float shift = top - m_worldRows.front()->widget()->viewY();
                for (std::vector<plasma::Node *>::iterator it = m_worldRows.begin(); it != m_worldRows.end(); it++) {
                    plasma::Widget *widget = (*it)->widget();
                    widget->moveTo((float)(m_windowWidth / 2) - (*it)->widget()->viewWidth() * 0.5f,
                                   (*it)->widget()->viewY() + shift, true);
                }
            }
            float bottom = m_worldRows.back()->widget()->viewY();
            if (minimumTop > m_worldRows.front()->widget()->viewY() && maximumBottom > bottom) {
                blend(bottom, maximumBottom, milliseconds, 0.01f);
                float shift = bottom - m_worldRows.back()->widget()->viewY();
                for (std::vector<plasma::Node *>::iterator it = m_worldRows.begin(); it != m_worldRows.end(); it++) {
                    plasma::Widget *widget = (*it)->widget();
                    widget->moveTo((float)(m_windowWidth / 2) - (*it)->widget()->viewWidth() * 0.5f,
                                   (*it)->widget()->viewY() + shift, true);
                }
            }
            for (std::vector<plasma::Node *>::iterator it = m_worldRows.begin(); it != m_worldRows.end(); it++) {
                plasma::Widget *widget = (*it)->widget();
                widget->moveTo((float)(m_windowWidth / 2) - (*it)->widget()->viewWidth() * 0.5f,
                               (*it)->widget()->viewY() + m_worldListScrollSpeed * 0.001f * milliseconds, true);
                if ((*it)->widget()->isPointerOver()) {
                    int index = m_worldRowIndices[*it];
                    if (index != m_selectedWorld)
                        m_deleteWorldButton->setVisible(false);
                    m_selectedWorld = index;
                }
            }
        }
        if (!m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT) && m_worldRowsByIndex[m_selectedWorld] != 0) {
            float bottom = m_worldRowsByIndex[m_selectedWorld]->widget()->viewY() +
                           m_worldRowsByIndex[m_selectedWorld]->widget()->getViewHeight();
            float right = m_worldRowsByIndex[m_selectedWorld]->widget()->viewX() +
                          m_worldRowsByIndex[m_selectedWorld]->widget()->viewWidth();
            m_selectWorldButton->widget()->moveTo(right - m_selectWorldButton->widget()->viewWidth() - 20.0f,
                                                  bottom - m_selectWorldButton->widget()->getViewHeight() - 20.0f,
                                                  true);
            m_selectWorldButton->setVisible(true);
            right = m_worldRowsByIndex[m_selectedWorld]->widget()->viewX() +
                    m_worldRowsByIndex[m_selectedWorld]->widget()->viewWidth();
            m_worldMenuButton->widget()->moveTo(right - m_worldMenuButton->widget()->viewWidth() - 20.0f,
                                                m_worldRowsByIndex[m_selectedWorld]->widget()->viewY() + 20.0f, true);
            m_worldMenuButton->setVisible(true);
            m_deleteWorldButton->widget()->moveTo(m_worldRowsByIndex[m_selectedWorld]->widget()->viewX() +
                                                      m_worldRowsByIndex[m_selectedWorld]->widget()->viewWidth() +
                                                      20.0f,
                                                  m_worldRowsByIndex[m_selectedWorld]->widget()->viewY(), true);
        } else {
            m_selectWorldButton->setVisible(false);
            m_worldMenuButton->setVisible(false);
            m_deleteWorldButton->setVisible(false);
        }
        if (m_selectedWorld >= (int)m_worlds.size()) {
            m_deleteWorldButton->setVisible(false);
            m_worldMenuButton->setVisible(false);
            m_selectWorldButton->setText(L"Create");
        } else {
            m_selectWorldButton->setText(L"Select");
        }
        blend(m_worldListScrollSpeed, 0.0f, milliseconds, 0.005f);
    } else {
        m_worldListScrollSpeed = 0;
    }

    // A sound when the pointer appears or goes.
    static bool cursorWasVisible;
    bool cursorVisible;
    if (isCursorVisible() || m_ringMenuOpen) {
        cursorVisible = true;
        if (!cursorWasVisible)
            playSound(SoundMenuOpen2, m_cameraPosition, 1.0f, 1.0f);
    } else {
        cursorVisible = false;
        if (cursorWasVisible)
            playSound(SoundMenuClose2, m_cameraPosition, 1.0f, 1.0f);
    }
    cursorWasVisible = cursorVisible;

    // The audio engine's housekeeping, and every ten seconds the font engine drops the glyphs it has
    // not drawn since.
    std::uint64_t now = session_clock::milliseconds();
    Sprite::frame(session_clock::stamp()); // 2.2.16: also releases the Direct3D buffers worker threads let go of
    m_audio->cleanUp();
    m_audio->update();
    // 2.2.17 (FREEZES F; "the game freezes almost every time I talk to an npc"): every glyph is a texture
    // of its own, rasterised by FreeType (twice for the stroked menu text). Collected every 10 s, the talk
    // card's and the speech bubble's sizes were dropped between two conversations and the next one
    // rebuilt hundreds of glyph textures on the frame. A glyph now stays 5 to 10 minutes after its last use.
    static std::uint64_t lastGlyphCollection;
    if (now - lastGlyphCollection > 300000) {
        m_engine->getFontEngine()->collectUnusedGlyphs();
        lastGlyphCollection = now;
    }

    // The pointer's label: the count of the stack it carries, or the name (and level) of the upgrade
    // item under it.
    m_cursorNode->setText(L"");
    if (isCursorVisible()) {
        if (m_player->m_inventory.m_cursor.quantity != 0) {
            if (m_player->m_inventory.m_cursor.item.isStackable()) {
                std::wstringstream text;
                text << m_player->m_inventory.m_cursor.quantity;
                m_cursorNode->setText(text.str());
            } else {
                m_cursorNode->setText(L"");
            }
        }
        if (m_voxelPanel->isVisible() && m_voxelWidget->m_selectedUpgradeItem.category != ItemCategoryNone) {
            std::wstringstream text;
            text << m_world.createItemName(m_voxelWidget->m_selectedUpgradeItem);
            text << gear_level::tag(m_voxelWidget->m_selectedUpgradeItem);
            m_cursorNode->setText(text.str());
        }
    }

    // The map: "Teleport" over the marked place, and the middle button drags the view (turned with the
    // camera, scaled by the zoom).
    if (m_mapOpen) {
        if (m_worldMap.m_canTeleport && m_worldMap.m_selectedZone != plasma::Vector<2, int>(-1, -1) &&
            m_worldMap.m_selectedZone == m_worldMap.m_hoveredZone)
            m_cursorNode->setText(L"Teleport");
        if (m_inputs[InputMouseMiddle]) {
            plasma::Matrix<float> turn;
            turn.identity();
            turn.rotateZ(m_cameraRotation[2]);
            EnterCriticalSection(&m_streamingLock);
            plasma::Vector<2, float> drag = m_engine->getPointerDelta();
            m_mapOffset +=
                turn.transformDirection(MapDragSpeed / m_mapZoom * plasma::Vector<3, float>(drag[0], -drag[1], 0.0f));
            LeaveCriticalSection(&m_streamingLock);
        }
    } else {
        EnterCriticalSection(&m_streamingLock);
        m_mapOffset = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        LeaveCriticalSection(&m_streamingLock);
        map_pins::state().wheel = false;   // patch 723: the pin wheel closes with the map
    }

    // The skill bar. The crafting screen closes the skill screen.
    if (m_craftingNode->isVisible())
        m_skillsOpen = false;
    for (std::vector<plasma::Node *>::iterator it = m_skillButtons.begin(); it != m_skillButtons.end(); it++)
        (*it)->setVisible(false);
    // The two weapon skills: the wands, bracelets and staffs give two by specialization; other weapons
    // the next attack and a skill of the weapon kind. Then three of the class.
    m_barAbilities.clear();
    Creature::EntityData &player = m_player->m_entityData;
    if (player.equipment.weaponRight.id == WeaponStaff) {
        if (player.specialization == SpecializationWater) {
            m_barAbilities.push_back(AbilityWaterSwirl);
            m_barAbilities.push_back(AbilityWaterVortex);
        } else {
            m_barAbilities.push_back(AbilityFireSwirl);
            m_barAbilities.push_back(AbilityFireVortex);
        }
    } else if (player.equipment.weaponRight.id == WeaponBracelet) {
        if (player.specialization == SpecializationWater) {
            m_barAbilities.push_back(AbilityBraceletWaterDrop);
            m_barAbilities.push_back(AbilityWaterSplash);
        } else {
            m_barAbilities.push_back(AbilityBraceletFirebolt);
            m_barAbilities.push_back(AbilityFireball);
        }
    } else if (player.equipment.weaponRight.id == WeaponWand) {
        if (player.specialization == SpecializationWater) {
            m_barAbilities.push_back(AbilityWandWaterDrop);
            m_barAbilities.push_back(AbilityWaterSalvo);
        } else {
            m_barAbilities.push_back(AbilityWandFirebolt);
            m_barAbilities.push_back(AbilityFireSalvo);
        }
    } else {
        m_barAbilities.push_back(m_player->nextAttackSkill());
        if (player.equipment.weaponRight.id == WeaponLongsword)
            m_barAbilities.push_back(AbilityPerforate);
        else if (player.equipment.weaponRight.id == WeaponDagger)
            m_barAbilities.push_back(AbilityAmbush);
        else if (player.equipment.weaponRight.id == WeaponFist)
            m_barAbilities.push_back(AbilityKick);
        else if (player.equipment.weaponRight.id == WeaponBow || player.equipment.weaponLeft.id == WeaponBow)
            m_barAbilities.push_back(AbilitySalvo);
        else if (player.equipment.weaponRight.id == WeaponCrossbow || player.equipment.weaponLeft.id == WeaponCrossbow)
            m_barAbilities.push_back(AbilityChargedShot);
        else if (player.equipment.weaponRight.id == WeaponBoomerang)
            m_barAbilities.push_back(AbilityChargeBoomerang);
        else if (m_player->hasTwoHandedWeapon())
            m_barAbilities.push_back(AbilityCrush);
        else if (m_player->m_entityData.equipment.weaponLeft.id != WeaponShield)
            m_barAbilities.push_back(AbilitySwirl);
        else
            m_barAbilities.push_back(AbilityBlock);
    }
    // 2.2.18: with a skill book the ability keys 1-4 hold its learned actives, placed or in the book's order
    // (SkillTree.h keys); Alpha's fixed class row is for a character without one.
    if (skill_tree::active(*m_player)) {
        int keys[skill_tree::SlotCount];
        skill_tree::keys(*m_player, keys);
        for (int key : keys)
            m_barAbilities.push_back(key);
    } else {
    if (player.classType == ClassRunekeeper) {
        for (int skill = SkillClassAbilityFirst; skill <= SkillClassAbilityThird; ++skill)
            m_barAbilities.push_back(runekeeperSkill(skill, player.specialization));
    } else if (player.classType == ClassMage) {
        m_barAbilities.push_back(player.specialization == SpecializationWater ? AbilityHealingStream
                                                                              : AbilityFireExplosion);
        m_barAbilities.push_back(AbilityManaShield);
        m_barAbilities.push_back(AbilityTeleport);
    } else if (player.classType == ClassRogue) {
        m_barAbilities.push_back(AbilityIntercept);
        m_barAbilities.push_back(AbilitySneak);
        m_barAbilities.push_back(m_player->m_entityData.specialization == SpecializationAssassin ? AbilityCamouflage
                                                                                                 : AbilityShuriken);
    } else if (player.classType == ClassRanger) {
        m_barAbilities.push_back(AbilityRangerKick);
        m_barAbilities.push_back(AbilityRetreat);
        m_barAbilities.push_back(m_player->m_entityData.specialization == SpecializationScout ? AbilitySwiftness
                                                                                              : AbilityAim);
    } else if (player.classType == ClassWarrior) {
        m_barAbilities.push_back(AbilitySmash);
        m_barAbilities.push_back(AbilityCyclone);
        m_barAbilities.push_back(m_player->m_entityData.specialization == SpecializationBerserker ? AbilityWarFrenzy
                                                                                                  : AbilityBulwark);
    }
    m_barAbilities.push_back(fourthArt(player.classType, player.specialization));
    // The class skills without a skill point stay empty.
    for (int i = AbilityBarKey1; i < (int)m_barAbilities.size(); i++) {
        if (i + BarSkillOffset <= SkillClassAbilityFifth && m_player->m_entityData.skillLevels[i + BarSkillOffset] <= 0)
            m_barAbilities[i] = AbilityNone;
    }
    }

    // The ability buttons: the cooldown cover shrinks with the time left, the icon is the skill's,
    // bright when it can be used.
    const auto bindingsRevision = controls::revision();
    if (m_hotbarBindingRevision != bindingsRevision) {
        const char *actions[] = {"attack", "special", "ability1", "ability2", "ability3", "ability4", "quick"};
        for (size_t i = 0; i < m_abilityButtons.size() && i < _countof(actions); ++i)
            m_abilityButtons[i]->setText(L"info", controls::hotbarLabel(actions[i]), true);
        for (const auto &entry : m_helpLabelTemplates) {
            const std::wstring legend = controls::helpLegend(entry.second);
            if (entry.first->m_string.value() != legend) {
                entry.first->m_string = legend;
                entry.first->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
            }
        }
        m_hotbarBindingRevision = bindingsRevision;
    }
    for (int i = 0; i < (int)m_abilityButtons.size(); i++) {
        bool hasIcon = false;
        if (i < (int)m_barAbilities.size()) {
            if (i < (int)m_cooldowns.size()) {
                if (m_player->m_skillCooldowns[m_barAbilities[i]] != 0 && m_player->cooldown(m_barAbilities[i]) != 0) {
                    m_cooldowns[i]->setVisible(true);
                    m_cooldowns[i]->transformation()->m_deformation.value().identity();
                    float left;
                    if ((float)m_player->m_skillCooldowns[m_barAbilities[i]] /
                            (float)m_player->cooldown(m_barAbilities[i]) <
                        0.0f)
                        left = 0.0f;
                    else
                        left = (float)m_player->m_skillCooldowns[m_barAbilities[i]] /
                               (float)m_player->cooldown(m_barAbilities[i]);
                    m_cooldowns[i]->transformation()->m_deformation.value().scale(1.0f, left);
                    m_cooldowns[i]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
                } else {
                    m_cooldowns[i]->setVisible(false);
                }
            }
            const auto &role=m_player->m_entityData;
            const int icon=schools::iconKey(role.classType,role.specialization,m_barAbilities[i]);
            if (m_abilityIcons[icon]) {
                int texture = m_abilityIcons[icon]->id();
                smoothMeshShape(m_abilityButtons[i]->getShape())->m_texture = texture;
                float saturation = m_player->canUseSkill(m_barAbilities[i]) ? 1.0f : 0.0f;
                smoothMeshShape(m_abilityButtons[i]->getShape())->m_textureSaturation = saturation;
                hasIcon = true;
            }
        }
        if (!hasIcon) {
            int texture = m_abilityIcons[AbilityNone]->id();
            smoothMeshShape(m_abilityButtons[i]->getShape())->m_texture = texture;
        }
        smoothMeshShape(m_abilityButtons[i]->getShape())->updateDrawingTextures();
    }

    // Slow motion: a quarter of the time, at least a millisecond.
    if (m_slowMotion) {
        milliseconds /= 4;
        if (milliseconds < 1) {
            milliseconds = 1;
            Sleep(SlowMotionSleep);
        }
    }

    // The selected world's saved entry keeps the number of zone tiles discovered.
    if (!m_world.getName().empty() && m_selectedWorld >= 0 && m_selectedWorld < (int)m_worlds.size() &&
        m_worlds[m_selectedWorld]->m_seed == m_world.getSeed() &&
        m_worlds[m_selectedWorld]->m_name == m_world.getName())
        m_worlds[m_selectedWorld]->m_exploredArea = m_worldMap.getDiscovered();

    // The creatures that hold aggro on the player (a boss, or one with AppearanceFlagTinted, makes it
    // a boss fight) set the combat music's volume.
    bool bossFight = false;
    bool inCombat = false;
    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin(); it != m_world.m_creatures.end();
         it++) {
        Creature *creature = it->second;
        if (creature && creature->m_entityData.hostilityType != HostilityAttackableObject) {
            for (std::map<long long, float>::iterator aggro = creature->m_aggro.begin();
                 aggro != creature->m_aggro.end(); aggro++) {
                if (aggro->first == m_player->m_id) {
                    if (creature->isBoss() ||
                        (creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagTinted)))
                        bossFight = true;
                    inCombat = true;
                }
            }
        }
    }
    legacy::handshake(*this);
    lifeway::frame(*this, 0); // 2.2.39: epithets, keepsakes and the musician's set (Lifeways.h)
    static bool playerDead;
    if (m_player->m_entityData.hp <= 0.0f) {
        if (!playerDead)
            playerDead = true;
    } else {
        playerDead = false;
    }
    static bool bossMusic;
    static float combatVolume;
    if (inCombat)
        blend(combatVolume, m_options.musicVolume * 0.01f, milliseconds, 0.001f);
    else
        blend(combatVolume, 0.0f, milliseconds, 0.00005f);
    bossMusic = bossFight;
    if (NOVA_ON(Music)) {
        NOVA_SCOPE(Music);
        updateRestMusic(milliseconds,inCombat);
        updateFieldMusic(milliseconds,inCombat);
        updateScore(milliseconds); // 2.2.12: the adaptive soundtrack (WollayCampMusic.cpp)
    }
    updateRainAudio(milliseconds);
    m_audio->setMusicVolume(m_options.musicVolume * 0.01f, combatVolume);

    // Where the player's head shows on the screen (the dialogs are placed by it): projected, kept 100
    // pixels from the top and 250 from the bottom; the screen's centre while behind the camera.
    plasma::Vector<3, float> headOnScreen(
        m_player->m_entityData.position +
        plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(-m_player->m_stepOffset)));
    headOnScreen = m_viewMatrix * headOnScreen;
    if (headOnScreen[2] > 0.0f) {
        m_projectionMatrix.transform(headOnScreen);
        headOnScreen *= (0.5f * plasma::Vector<3, float>((float)m_engine->viewportWidth(),
                                                         (float)-m_engine->viewportHeight(), 1.0f));
        headOnScreen +=
            0.5f * plasma::Vector<3, float>((float)m_engine->viewportWidth(), (float)m_engine->viewportHeight(), 0.0f);
        if (headOnScreen[1] < 100.0f)
            headOnScreen[1] = 100.0f;
        if (headOnScreen[1] > (float)(m_windowHeight - 250))
            headOnScreen[1] = (float)(m_windowHeight - 250);
    } else {
        headOnScreen = plasma::Vector<3, float>((float)(m_windowWidth / 2), (float)(m_windowHeight / 2), 0.0f);
    }

    // The blueprint shows with the crafting screen (the crafting widget's selected cell is read, and
    // not used).
    if (m_blueprintNode && m_craftingNode) {
        bool visible;
        if (m_craftingNode->isVisible()) {
            plasma::Vector<2, int> cell = m_craftingWidget->getSelectedCell();
            visible = true;
        } else {
            visible = false;
        }
        m_blueprintNode->setVisible(visible);
    }

    // The equipment slots show with the inventory, each with the sprite of its item.
    // The menu spread follows the open screens (NovaMenuLayout.h): the character sheet shows with
    // the bag unless another page takes its place; its slots show on its Gear page.
    menus::arrange(*this);
    const bool sheetOpen = m_inventoryNode->isVisible() && menus::sheetShown();
    m_equipmentOpen = sheetOpen && (ui_style::vanilla() || static_cast<CharacterWidget *>(m_characterWidget)->m_page == CharacterWidget::PageGear);
    m_characterWidget->m_node->m_parent->setVisible(sheetOpen && (!ui_style::vanilla() ||
        !(m_tradePanel->isVisible() || m_craftingNode->isVisible() || m_enchantPanel->isVisible() || m_adaptionPanel->isVisible())));
    for (std::vector<plasma::Node *>::iterator it = m_equipmentBoxes.begin(); it != m_equipmentBoxes.end(); it++) {
        (*it)->setVisible(m_equipmentOpen);
        // The native slot text is hidden by Nova's skin hook and restored
        // by Plasma automatically when the player selects Vanilla.
    }
    Equipment &equipment = m_player->m_entityData.equipment;
    SpriteManager &sprites = m_world.m_spriteManager;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonWeaponLeft])->m_sprite =
        sprites.itemSprite(&equipment.weaponLeft);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonWeaponLeft])->m_item =
        &m_player->m_entityData.equipment.weaponLeft;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonWeaponRight])->m_sprite =
        sprites.itemSprite(&equipment.weaponRight);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonWeaponRight])->m_item =
        &m_player->m_entityData.equipment.weaponRight;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonRingLeft])->m_sprite =
        sprites.itemSprite(&equipment.ringLeft);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonRingLeft])->m_item =
        &m_player->m_entityData.equipment.ringLeft;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonRingRight])->m_sprite =
        sprites.itemSprite(&equipment.ringRight);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonRingRight])->m_item =
        &m_player->m_entityData.equipment.ringRight;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonNeck])->m_sprite = sprites.itemSprite(&equipment.neck);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonNeck])->m_item = &m_player->m_entityData.equipment.neck;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonShoulder])->m_sprite =
        sprites.itemSprite(&equipment.shoulder);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonShoulder])->m_item =
        &m_player->m_entityData.equipment.shoulder;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonChest])->m_sprite =
        sprites.itemSprite(&equipment.chest);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonChest])->m_item =
        &m_player->m_entityData.equipment.chest;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonHands])->m_sprite =
        sprites.itemSprite(&equipment.hands);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonHands])->m_item =
        &m_player->m_entityData.equipment.hands;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonFeet])->m_sprite = sprites.itemSprite(&equipment.feet);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonFeet])->m_item = &m_player->m_entityData.equipment.feet;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonLamp])->m_sprite = sprites.itemSprite(&equipment.lamp);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonLamp])->m_item = &m_player->m_entityData.equipment.lamp;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonSpecial])->m_sprite =
        sprites.itemSprite(&equipment.special);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonSpecial])->m_item =
        &m_player->m_entityData.equipment.special;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonPet])->m_sprite = sprites.itemSprite(&equipment.pet);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonPet])->m_item = &m_player->m_entityData.equipment.pet;
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonHead])->m_sprite = sprites.itemSprite(&equipment.head);
    static_cast<SpriteWidget *>(m_equipmentSlots[EquipmentButtonHead])->m_item = &m_player->m_entityData.equipment.head;

    // The pointer node follows the pointer.
    m_cursorNode->setVisible(isCursorVisible());
    m_cursorNode->transformation()->m_translation = m_engine->getPointer();
    m_cursorNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);

    // One received chat line per frame: the speaker's name in cyan, then the text.
    if (!m_chatMessages.empty()) {
        const ChatMessage &message = m_chatMessages.front();
        Creature *speaker = message.creatureId >= 0 ? m_world.creatureByID(message.creatureId) : nullptr;
        // What a player said is shown as they typed it; the game's own lines are in the player's language.
        plasma::lang::Raw typed(speaker != nullptr);
        if (speaker) {
            m_chatWidget->printMessage(widenString(std::string(speaker->m_entityData.name)) + L": ",
                                       plasma::Vector<3, unsigned char>(0, 255, 255));
        }
        m_chatWidget->printMessage(message.text + L"\n", plasma::Vector<3, unsigned char>(255, 255, 255));
        m_chatMessages.pop_front();
    }

    // The paid cubes are already in the bag. Space their original pickup sounds.
    m_spiritTimer += milliseconds;
    if (!m_disenchantSpirits.empty() && m_spiritTimer > 100) {
        m_spiritTimer = 0;
        playSound(SoundPickup, m_player->m_entityData.position, 1.0f, 1.0f);
        m_disenchantSpirits.pop_front();
        m_inventoryWidget->updateRows();
        m_inventoryWidget->updateScrollButton();
    }

    // The frame's updates. The local server's queued hits, buffs and projectiles join them, and the
    // world steps 20 ms at a time.
    field_timing::mark(field_timing::BeforeSimulation);
    ServerUpdates updates;
    // Patch 749 (the player: "The hamstring ability still doesn't do any kind of sword swing. It just does an effect,
    // again, with no sound effect"): what a skill ability's key press makes (its cast sound, its sparks, the blows
    // it lands with their own sounds, and the kills) is written into this frame's list far below, after the
    // frame's sounds, sparks, damage numbers and kills have already been played, and the list ends with the
    // frame: on the caster's own screen none of it was ever heard or shown. Only the look, which the book keeps
    // for itself, appeared. The press's share is kept here and played with the next frame's.
    static ServerUpdates pressed;
    m_frameMilliseconds = milliseconds;
    if (m_player) // 2.2.19: an electric mage's static field shocks on its caster's client (ElementArts.h)
        element_arts::tick(m_world, *m_player, milliseconds, updates);
    if (m_localServer) {
        m_localServer->takeHits(updates.hits);
        m_localServer->takeBuffs(updates.buffs);
        m_localServer->takeBullets(updates.projectiles);
    }
    if (!worldChangePending()) {
        if (m_player) {
            m_inventoryWidget->m_inventory = &m_player->m_inventory;
            const unsigned clock=unsigned(m_world.getClock());
            if (clock<200 || clock/200!=(clock+unsigned(milliseconds))/200)
                m_player->m_entityData.binaryToggles.beltGlass=m_player->m_playerData?belt::bottle(m_player->m_inventory,m_player->m_entityData.level,m_player->m_playerData->quickChoice):0;
        }
        NOVA_SCOPE(WorldUpdate);
        int step = milliseconds;
        while (step > 20) {
            m_world.update(20, &updates, 0);
            step -= 20;
        }
        m_world.update(step, &updates, 0);
    }

    field_timing::mark(field_timing::Simulation);
    // 2.2.18: the skill book's frame (recovery, boons, the map, treasure sense; SkillTreeView.inl).
    if (m_player && m_player->m_playerData && !worldChangePending())
        skill_view::tick(*this, milliseconds, updates);
    NOVA_SPAN(UpdPanels);
    // Scar and Archive rooms live under a remote terrain stream. The local
    // cavern atlas records the walk there. The unrelated surface stays hidden.
    const bool mapReady = m_player && m_gameScreen->isVisible() && !m_startScreen->isVisible() &&
                          !worldChangePending();
    static MissionState shownMission;
    // 2.2.40: the Endless Tower's floors stand far off in their own zones; the map charts none of that land.
    if (mapReady && town_depths::canChartSurface(m_world, m_player->m_entityData.position) &&
        !endless_tower::onFloor(m_world, m_player->m_entityData.position)) {
        {
            NOVA_SCOPE(PanelHorizon);
            m_worldMap.surveyHorizon(*m_player,(std::max)(m_visibleTerrainSight,m_countryView.chartSight),&m_countryView);
        }
        NOVA_SPAN(PanelDiscover);
        // The map discovers the four zones nearest the player (sampled 64 blocks to either side of it).
        for (int x = 0; x < 0x200; x += 0x100) {
            for (int y = 0; y < 0x200; y += 0x100) {
                m_worldMap.discover((int)(m_player->m_entityData.position[0] + x / 2 - 0x40) / BlocksPerZone,
                                    (int)(m_player->m_entityData.position[1] + y / 2 - 0x40) / BlocksPerZone);
            }
        }

        // Only the zone underfoot grants landmark and mission annotations.
        const int chartX=int(m_player->m_entityData.position[0]);
        const int chartY=int(m_player->m_entityData.position[1]);
        if(!m_world.m_livingGeography || m_worldMap.seenOnChart(chartX,chartY))
            m_worldMap.discover(chartX/BlocksPerZone,chartY/BlocksPerZone,true);

        NOVA_SPAN_END(PanelDiscover);
        NOVA_SPAN(PanelRecord);
        // Preserve legacy discovery and let the map show the nearby objective on request.
        Region::Record *record =
            m_world.getRecord((int)m_player->m_entityData.position[0] / BlocksPerZone / ZonesPerSceneryRecord,
                              (int)m_player->m_entityData.position[1] / BlocksPerZone / ZonesPerSceneryRecord);
        if (record) {
            float influence = record->influence(m_player->m_entityData.position[0], m_player->m_entityData.position[1]);
            // Mission type 1 (a monster) fades over 130 blocks around it.
            if (record->mission.kind == MissionMonster) {
                float distance = plasma::Vector<2, float>(
                                     (float)(Fixed(record->monster.zone[0] * BlocksPerZone + BlocksPerZone / 2) -
                                             m_player->m_entityData.position[0]),
                                     (float)(Fixed(record->monster.zone[1] * BlocksPerZone + BlocksPerZone / 2) -
                                             m_player->m_entityData.position[1]))
                                     .squaredLength() /
                                 16900.0f;
                if (distance > 1.0f)
                    distance = 1.0f;
                influence = (1.0f - distance) * (1.0f - distance);
            }
            if (influence > 0.0f) {
                const bool living=m_world.m_livingGeography;
                if (!living && record->mission.kind != MissionNone &&
                    record->mission.progress == MissionInProgress && influence > 0.1f)
                    m_worldMap.discover(record->mission.targetZone[0], record->mission.targetZone[1]);
                const bool readObjective = m_mapOpen && record->mission.kind != MissionNone &&
                    (!living || (m_worldMap.wasVisited(record->mission.targetZone[0], record->mission.targetZone[1]) &&
                        m_worldMap.seenOnChart(record->mission.kind==MissionMonster?record->mission.targetZone[0]*256+128:int(record->center[0]),
                                               record->mission.kind==MissionMonster?record->mission.targetZone[1]*256+128:int(record->center[1]))));
                if (readObjective && record->mission.progress != MissionCompleted && influence > 0.1f) {
                    if (shownMission.kind != record->mission.kind ||
                        shownMission.targetZone != record->mission.targetZone ||
                        shownMission.seed != record->mission.seed ||
                        shownMission.progress != record->mission.progress) {
                        shownMission = record->mission;
                        if (record->mission.progress == MissionInProgress)
                            m_smallQuestTag->setText(L"objective",missionText(record),true);
                    }
                    m_smallQuestTag->setVisible(true);
                    if (record->mission.targetKillCount != 0 && record->mission.killCount != 0) {
                        m_questBar->setVisible(true);
                        m_questBarFill->transformation()->m_deformation.value().identity();
                        m_questBarFill->transformation()->m_deformation.value().scale(
                            (float)record->mission.killCount / (float)record->mission.targetKillCount, 1.0f, 1.0f);
                        m_questBarFill->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
                    } else {
                        m_questBar->setVisible(false);
                    }
                } else if (!readObjective || record->mission.progress == MissionCompleted || influence < 0.05f) {
                    m_smallQuestTag->setVisible(false);
                    m_questBar->setVisible(false);
                }

                // The map tiles of the player's region take the region's cells.
                int regionX = (int)m_player->m_entityData.position[0] / BlocksPerZone / ZonesPerRegion;
                int regionY = (int)m_player->m_entityData.position[1] / BlocksPerZone / ZonesPerRegion;
                Region *region = m_world.getRegion(regionX, regionY);
                for (int x = 0; x < 64; x++) {
                    for (int y = 0; y < 64; y++) {
                        ZoneTile *tile = m_worldMap.getZoneTile(regionX * 64 + x, regionY * 64 + y);
                        if (tile)
                            tile->m_cell = region->m_cells[x * 64 + y];
                    }
                }
            } else {
                m_smallQuestTag->setVisible(false);
                m_questBar->setVisible(false);
                shownMission = MissionState();
            }
        } else {
            m_smallQuestTag->setVisible(false);
            m_questBar->setVisible(false);
            shownMission = MissionState();
        }

        NOVA_SPAN_END(PanelRecord);
        NOVA_SPAN(PanelLandscape);
        // The landscape the player is in shows its name (at most every two seconds it is marked for
        // rebuilding).
        World::RegionRecord *nearest = m_world.nearestRegionRecord((int)m_player->m_entityData.position[0],
                                                                   (int)m_player->m_entityData.position[1]);
        m_worldMap.enterRegions();
        LandscapeTile *landscape = m_worldMap.nearestLandscape((int)m_player->m_entityData.position[0],
                                                               (int)m_player->m_entityData.position[1]);
        if (landscape && nearest && landscape->m_info.column == nearest->column) {
            if (m_world.m_livingGeography) {
                if (!landscape->m_discovered) {
                    landscape->m_discovered=true;
                    landscape->m_needsRebuild=1;
                }
            } else {
                landscape->m_discovered=true;
                static int lastLandscapeRebuild;
                const int clock=m_world.getClock();
                if (clock-lastLandscapeRebuild>2000) {
                    lastLandscapeRebuild=clock;
                    landscape->m_needsRebuild=1;
                }
            }
        }
        m_worldMap.leaveRegions();
    } else if (mapReady) {
        m_smallQuestTag->setVisible(false);
        m_questBar->setVisible(false);
        shownMission = MissionState();
    }

    NOVA_SPAN(PanelReceived);
    // Ordinary drops, furniture and building changes can arrive ahead of a requested
    // full zone. Collect only the pending zones which received an actual item list.
    // Install the page before consuming this packet's object indices, block
    // edits and inventory. The ordinary generated-zone receipt still gates arrival.
    if(m_world.m_client && m_player)for(const auto &sheet:m_serverUpdates.scarPassages) {
        if(sheet.worldSeed!=m_world.getSeed() || sheet.player!=m_player->m_id || sheet.depth<=wollay::ScarSlots)continue;
        const bool allocation=sheet.reply==wollay::ScarAtlasSheet;
        const bool landing=sheet.move && (sheet.reply==int(wollay::ScarReply::Descent) || sheet.reply==int(wollay::ScarReply::Anchor) ||
                                          sheet.reply==wollay::abyss::WokePage); // 2.2.39: carried up to a shrine
        if(allocation || landing) {
            const int x=int(sheet.position[0])/BlocksPerZone,y=int(sheet.position[1])/BlocksPerZone;
            wollay::receiveDeepScar(m_world,x,y,sheet.depth);
        }
    }
    using ReceivedZone=arrival::Receipt;
    // Reused each frame (main thread only): an MSVC std::map allocates its head node on construction.
    static std::map<std::pair<int,int>,ReceivedZone> receivedZones;
    receivedZones.clear();
    for(const auto &packet:m_serverUpdates.items) {
        auto *zone=m_world.zone(packet.zone[0],packet.zone[1]);
        if(zone && zone->m_needsServerUpdate && zone->m_travelCampBase>=0)
            receivedZones.try_emplace({packet.zone[0],packet.zone[1]});
    }
    for(const auto &receipt:m_serverUpdates.zonesReady) {
        auto found=receivedZones.find({receipt.x,receipt.y});
        if(found!=receivedZones.end())found->second.expected=receipt.objects;
        else if(playtest::tracingZoneStream()) {
            const auto *zone=m_world.zone(receipt.x,receipt.y);
            playtest::zoneStream("guest-deferred",receipt.x,receipt.y,zone?zone->m_needsServerUpdate:-1,
                                zone?zone->m_travelCampBase:-1,receipt.objects,zone?int(zone->m_objects.size()):-1);
        }
    }
    if (!m_serverUpdates.items.empty()) {
        for (std::list<ServerUpdates::ItemListPacket>::iterator it = m_serverUpdates.items.begin();
             it != m_serverUpdates.items.end(); it++) {
            Zone *zone = m_world.zone(it->zone[0], it->zone[1]);
            if (zone) {
                zone->m_items.clear();
                zone->m_items.insert(zone->m_items.end(), it->items.begin(), it->items.end());
            }
        }
        updates.items.insert(updates.items.end(), m_serverUpdates.items.begin(), m_serverUpdates.items.end());
    }

    NOVA_SPAN_END(PanelReceived);
    // The item under the pointer: the hovered ground item, or in the ring menu its selected entry.
    Item *hoveredItem = 0;
    if (m_hoveredGroundItem[0] >= 0) {
        Zone::ZoneItem *groundItem = m_world.item(m_hoveredGroundItem);
        if (groundItem)
            hoveredItem = &groundItem->item;
    }
    // The preview widget retains this pointer while the receipt cache refreshes.
    // Copy the portion instead of pointing into served::held(), rebuilt every 200ms.
    static Item mealPreview;
    if(!isCursorVisible() && !m_mapOpen && !m_ringMenuOpen && !supply_view::carrying())
        if(auto *cook=m_world.creatureByID(m_interactionCreatureId))
            if(wollay::cookorders::readyWith(*this,*cook)) {
                mealPreview=*served::heldBy(cook->m_id);
                hoveredItem=&mealPreview;
            }
    bool previewShown = false;
    if (m_ringMenuOpen) {
        std::vector<plasma::Vector<2, int>> usable = collectUsableItems();
        if (!usable.empty()) {
            const auto slot=usable[belt::ring(m_ringMenuSelection,int(usable.size()))];
            hoveredItem = &m_player->m_inventory.m_inventoryTabs[slot[0]][slot[1]].item;
        }
    } else {
        // Otherwise the item under the pointer in the inventory, the equipment, the crafting, trade,
        // preview or identifier panels shows in the preview.
        plasma::Vector<2, int> cell = getHoveredSlot();
        Item *item;
        if (cell[0] >= 0 && cell[1] >= 0) {
            hoveredItem = &m_player->m_inventory.m_inventoryTabs[cell[0]][cell[1]].item;
            previewShown = true;
        } else if ((item = getHoveredEquipment()) != 0 && item->category != ItemCategoryNone) {
            hoveredItem = item;
            previewShown = true;
        } else if ((item = getHoveredFormula()) != 0) {
            hoveredItem = item;
            previewShown = true;
        } else if ((item = getHoveredVendorItem()) != 0) {
            hoveredItem = item;
            previewShown = true;
        } else if ((item = getHoveredIngredient()) != 0) {
            hoveredItem = item;
            previewShown = true;
        } else if ((item = getHoveredEnchantItem()) != 0) {
            hoveredItem = item;
            previewShown = true;
        }
    }
    m_previewNode->setVisible(hoveredItem != 0);
    // The title screen closes the game's panels.
    if (m_startScreen->isVisible()) {
        m_skillsOpen = false;
        m_inventoryNode->setVisible(false);
        m_adaptionPanel->setVisible(false);
        m_voxelPanel->setVisible(false);
    }

    // The skill screen: the two specializations and eleven skill buttons placed on the panel, with
    // their icons; the hovered one shows in the preview with a cyan frame. A skill whose prerequisite
    // has fewer than five points is greyed.
    // 2.2.18: the skill book (SkillTreeView.inl) stands in for Alpha's one-page screen, whose nodes stay hidden.
    const bool skillBook = skill_view::replaces(*this);
    m_skillPanel->setVisible(m_skillsOpen && (!skillBook || ui_style::vanilla()));
    m_previewWidget->m_skill = -1;
    m_previewWidget->m_specialization = -1;
    if (m_skillsOpen && !skillBook) {
        int left = (int)(m_skillPanel->widget()->viewX() + 50.0f);
        int top = (int)(m_skillPanel->widget()->viewY() + 70.0f);
        plasma::Transformation *transformation = m_specializationButtons[SpecializationFirst]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)left, (float)top) - transformation->m_pivot.value();
        m_specializationButtons[SpecializationFirst]->transformation()->attributesChanged(
            plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_specializationButtons[SpecializationSecond]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left + 70), (float)top) - transformation->m_pivot.value();
        m_specializationButtons[SpecializationSecond]->transformation()->attributesChanged(
            plasma::ATTRIBUTES_CHANGED_ALL);
        // The skills: the class's four in a row, then the rest in rows of two.
        int row = top + 80;
        transformation = m_skillButtons[SkillClassAbilityFirst]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left), (float)(row)) - transformation->m_pivot.value();
        m_skillButtons[SkillClassAbilityFirst]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_skillButtons[SkillClassAbilitySecond]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left + 55), (float)(row)) - transformation->m_pivot.value();
        m_skillButtons[SkillClassAbilitySecond]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_skillButtons[SkillClassAbilityThird]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left + 110), (float)(row)) - transformation->m_pivot.value();
        m_skillButtons[SkillClassAbilityThird]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_skillButtons[SkillClassAbilityFourth]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left + 165), (float)(row)) - transformation->m_pivot.value();
        m_skillButtons[SkillClassAbilityFourth]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_skillButtons[SkillPetTaming]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left), (float)(row + 60)) - transformation->m_pivot.value();
        m_skillButtons[SkillPetTaming]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_skillButtons[SkillPetRiding]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left + 55), (float)(row + 60)) - transformation->m_pivot.value();
        m_skillButtons[SkillPetRiding]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_skillButtons[SkillClimbing]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left), (float)(row + 120)) - transformation->m_pivot.value();
        m_skillButtons[SkillClimbing]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_skillButtons[SkillHangGliding]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left + 55), (float)(row + 120)) - transformation->m_pivot.value();
        m_skillButtons[SkillHangGliding]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_skillButtons[SkillSwimming]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left), (float)(row + 180)) - transformation->m_pivot.value();
        m_skillButtons[SkillSwimming]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_skillButtons[SkillBoatDriving]->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(left + 55), (float)(row + 180)) - transformation->m_pivot.value();
        m_skillButtons[SkillBoatDriving]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);

        for (int i = 0; i < PlayerSpecializationCount; i++) {
            m_specializationButtons[i]->setVisible(true);
            if (m_specializationButtons[i]->widget()->isPointerOver()) {
                m_specializationButtons[i]->findNode(L"frame")->display()->setFillColor(
                    plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f));
                m_previewWidget->m_item = 0;
                m_previewWidget->m_specialization = i;
                m_previewNode->setVisible(true);
                previewShown = true;
            } else {
                m_specializationButtons[i]->findNode(L"frame")->display()->setFillColor(
                    plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
            }
            plasma::Texture *icon = m_specializationIcons[std::make_pair((int)m_player->m_entityData.classType, i)];
            if (icon) {
                int texture = icon->id();
                smoothMeshShape(m_specializationButtons[i]->getShape())->m_texture = texture;
                float saturation = i == m_skillWidget->m_specialization ? 1.0f : 0.0f;
                smoothMeshShape(m_specializationButtons[i]->getShape())->m_textureSaturation = saturation;
            } else {
                int texture = -1;
                smoothMeshShape(m_specializationButtons[i]->getShape())->m_texture = texture;
            }
            smoothMeshShape(m_specializationButtons[i]->getShape())->updateDrawingTextures();
        }

        for (int i = 0; i < SkillCount; i++) {
            m_skillButtons[i]->setVisible(i != SkillClassAbilityFifth);
            if (m_skillButtons[i]->widget()->isPointerOver()) {
                m_skillButtons[i]->findNode(L"frame")->display()->setFillColor(
                    plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f));
                m_previewWidget->m_item = 0;
                m_previewWidget->m_skill = i;
                m_previewWidget->m_skillLevel = m_skillWidget->m_skillLevels[i];
                m_previewNode->setVisible(true);
                previewShown = true;
            } else {
                m_skillButtons[i]->findNode(L"frame")->display()->setFillColor(
                    plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
            }
            int level = m_skillWidget->m_skillLevels[i];
            bool locked = false;
            if (i == SkillClassAbilitySecond) {
                if (m_skillWidget->m_skillLevels[SkillClassAbilityFirst] < 5)
                    locked = true;
            } else if (i == SkillClassAbilityThird) {
                if (m_skillWidget->m_skillLevels[SkillClassAbilitySecond] < 5)
                    locked = true;
            } else if (i == SkillClassAbilityFourth) {
                if (m_skillWidget->m_skillLevels[SkillClassAbilitySecond] < 5)
                    locked = true;
            } else if (i == SkillPetRiding) {
                if (m_skillWidget->m_skillLevels[SkillPetTaming] < 5)
                    locked = true;
            } else if (i == SkillHangGliding) {
                if (m_skillWidget->m_skillLevels[SkillClimbing] < 5)
                    locked = true;
            } else if (i == SkillBoatDriving) {
                locked = m_skillWidget->m_skillLevels[SkillSwimming] < 5;
            }
            std::wstringstream text;
            text << level;
            m_skillButtons[i]->setText(text.str());
            // Skills 6 to 8 show their class's ability icons; the others have their own.
            plasma::Texture *icon;
            int classType = m_player->m_entityData.classType;
            switch (i) {
            case SkillClassAbilityFirst:
                switch (classType) {
                case ClassRunekeeper:
                    icon = m_abilityIcons[runekeeperSkill(i, m_skillWidget->m_specialization)];
                    break;
                case ClassWarrior:
                    icon = m_abilityIcons[AbilitySmash];
                    break;
                case ClassRanger:
                    icon = m_abilityIcons[AbilityRangerKick];
                    break;
                case ClassMage:
                    icon =
                        m_abilityIcons[m_skillWidget->m_specialization == SpecializationWater ? AbilityHealingStream
                                                                                              : AbilityFireExplosion];
                    break;
                case ClassRogue:
                    icon = m_abilityIcons[AbilityIntercept];
                    break;
                default:
                    icon = 0;
                    break;
                }
                break;
            case SkillClassAbilitySecond:
                switch (classType) {
                case ClassRunekeeper:
                    icon = m_abilityIcons[runekeeperSkill(i, m_skillWidget->m_specialization)];
                    break;
                case ClassWarrior:
                    icon = m_abilityIcons[AbilityCyclone];
                    break;
                case ClassRanger:
                    icon = m_abilityIcons[AbilityRetreat];
                    break;
                case ClassMage:
                    icon = m_abilityIcons[AbilityManaShield];
                    break;
                case ClassRogue:
                    icon = m_abilityIcons[AbilitySneak];
                    break;
                default:
                    icon = 0;
                    break;
                }
                break;
            case SkillClassAbilityThird:
                switch (classType) {
                case ClassRunekeeper:
                    icon = m_abilityIcons[runekeeperSkill(i, m_skillWidget->m_specialization)];
                    break;
                case ClassWarrior:
                    icon = m_abilityIcons[m_skillWidget->m_specialization == SpecializationBerserker ? AbilityWarFrenzy
                                                                                                     : AbilityBulwark];
                    break;
                case ClassRanger:
                    icon = m_abilityIcons[m_skillWidget->m_specialization == SpecializationScout ? AbilitySwiftness
                                                                                                 : AbilityAim];
                    break;
                case ClassMage:
                    icon = m_abilityIcons[AbilityTeleport];
                    break;
                case ClassRogue:
                    icon = m_abilityIcons[m_skillWidget->m_specialization == SpecializationNinja ? AbilityShuriken
                                                                                                 : AbilityCamouflage];
                    break;
                default:
                    icon = 0;
                    break;
                }
                break;
            case SkillClassAbilityFourth:
                icon = m_abilityIcons[schools::iconKey(player.classType,m_skillWidget->m_specialization,
                    fourthArt(player.classType,m_skillWidget->m_specialization))];
                break;
            default:
                icon = m_skillIcons[i];
                break;
            }
            if (icon) {
                int texture = icon->id();
                smoothMeshShape(m_skillButtons[i]->getShape())->m_texture = texture;
                float saturation = locked ? 0.0f : 1.0f;
                smoothMeshShape(m_skillButtons[i]->getShape())->m_textureSaturation = saturation;
            } else {
                int texture = -1;
                smoothMeshShape(m_skillButtons[i]->getShape())->m_texture = texture;
            }
            smoothMeshShape(m_skillButtons[i]->getShape())->updateDrawingTextures();
        }
    } else {
        for (int i = 0; i < PlayerSpecializationCount; i++)
            m_specializationButtons[i]->setVisible(false);
    }
    m_skillButtons[SkillClassAbilityFourth]->setVisible(m_skillsOpen && !skillBook && fourthArt(player.classType, player.specialization) != AbilityNone);

    if (m_skillsOpen && skillBook && ui_style::vanilla())
        skill_view::prepareAlphaButtons(*this);

    // The game menu's buttons brighten under the pointer. 2.2.12: the bar shows the menus that can
    // open now, centred (NovaMenuBar.h).
    menu_bar::place(*this);
    if (m_gameMenuOpen) {
        for (std::vector<plasma::Node *>::iterator it = m_menuButtons.begin(); it != m_menuButtons.end(); it++) {
            if (!(*it)->isVisible()) continue;
            float brightness = (*it)->widget()->isPointerOver() ? 1.5f : 1.0f;
            smoothMeshShape((*it)->getShape())->m_textureBrightness = brightness;
            smoothMeshShape((*it)->getShape())->updateDrawingTextures();
        }
    }

    // The previews follow the pointer while it shows something, and otherwise wait at the bottom
    // right.
    if (previewShown) {
        // Keep both equipment cards on screen when hovering a slot at either edge.
        auto pointer = m_engine->getPointer();
        // The cards are laid out at the menus' scale (NovaMenuLayout.h) and are as tall as their
        // content (PreviewWidget, NovaSkin.h); keep both, and the taller, on screen.
        const float ui = skin::state().scale;
        const float maxX = (std::max)(0.f, float(m_engine->viewportWidth()) - 305.f * ui);
        const float minX = hoveredItem && wollay::comparesEquipment(*hoveredItem) ? (std::min)(255.f * ui,maxX) : 0.f;
        const float tall = ui * (std::max)(300.f, (std::max)(m_previewWidget->m_cardHeight, m_previewWidget->m_compareHeight));
        const float maxY = (std::max)(0.f, float(m_engine->viewportHeight()) - tall - 5.f);
        plasma::Vector<2,float> corner((std::min)(maxX,(std::max)(minX,pointer[0]+20.f)),
                                      (std::min)(maxY,(std::max)(0.f,pointer[1]+20.f)));
        plasma::Transformation *transformation = m_previewNode->transformation();
        transformation->m_translation = corner - transformation->m_pivot.value();
        m_previewNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_equippedPreviewNode->transformation();
        transformation->m_translation =
            corner - plasma::Vector<2, float>(255.f * ui, 0.f) - transformation->m_pivot.value();
    } else {
        // Patch 733 (the player, of a herb's card in the corner: "the text goes off screen"): the waiting place was
        // 320 pixels in from the right and bottom edges whatever the menus' scale, so at a scale above 1 the
        // card (300 wide and as tall as its content, both times the scale) ran off the screen. It waits a
        // card's own width and height in from the corner now.
        const float ui = skin::state().scale;
        const float cardX = (std::max)(0.f, float(m_engine->viewportWidth()) - 320.f * ui);
        const float tall = ui * (std::max)(300.f, (std::max)(m_previewWidget->m_cardHeight, m_previewWidget->m_compareHeight));
        const float cardY = (std::max)(0.f, float(m_engine->viewportHeight()) - tall - 20.f * ui);
        plasma::Transformation *transformation = m_previewNode->transformation();
        transformation->m_translation = plasma::Vector<2, float>(cardX, cardY) - transformation->m_pivot.value();
        m_previewNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_equippedPreviewNode->transformation();
        transformation->m_translation = plasma::Vector<2, float>((std::max)(0.f, cardX - 255.f * ui), cardY) -
                                        transformation->m_pivot.value();
    }
    m_equippedPreviewNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);

    // The preview shows the hovered item and, to compare, the equipped items of its kind ("Currently
    // equipped").
    m_previewWidget->m_item = hoveredItem;
    m_previewWidget->m_equippedItems.clear();
    if (hoveredItem) {
        Equipment &worn = m_player->m_entityData.equipment;
        if (hoveredItem->category == ItemCategoryHeadgear && hoveredItem != &worn.head &&
            worn.head.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&worn.head);
        if (hoveredItem != &worn.weaponRight && hoveredItem != &worn.weaponLeft &&
            worn.weaponRight.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&m_player->m_entityData.equipment.weaponRight);
        if (hoveredItem != &m_player->m_entityData.equipment.weaponRight &&
            hoveredItem != &m_player->m_entityData.equipment.weaponLeft &&
            m_player->m_entityData.equipment.weaponLeft.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&m_player->m_entityData.equipment.weaponLeft);
        if (hoveredItem != &m_player->m_entityData.equipment.pet &&
            m_player->m_entityData.equipment.pet.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&m_player->m_entityData.equipment.pet);
        if (hoveredItem != &m_player->m_entityData.equipment.shoulder &&
            m_player->m_entityData.equipment.shoulder.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&m_player->m_entityData.equipment.shoulder);
        if (hoveredItem != &m_player->m_entityData.equipment.chest &&
            m_player->m_entityData.equipment.chest.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&m_player->m_entityData.equipment.chest);
        if (hoveredItem != &m_player->m_entityData.equipment.hands &&
            m_player->m_entityData.equipment.hands.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&m_player->m_entityData.equipment.hands);
        if (hoveredItem != &m_player->m_entityData.equipment.feet &&
            m_player->m_entityData.equipment.feet.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&m_player->m_entityData.equipment.feet);
        if (hoveredItem != &m_player->m_entityData.equipment.neck &&
            m_player->m_entityData.equipment.neck.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&m_player->m_entityData.equipment.neck);
        if (hoveredItem != &m_player->m_entityData.equipment.ringRight &&
            hoveredItem != &m_player->m_entityData.equipment.ringLeft &&
            m_player->m_entityData.equipment.ringRight.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&m_player->m_entityData.equipment.ringRight);
        if (hoveredItem != &m_player->m_entityData.equipment.ringRight &&
            hoveredItem != &m_player->m_entityData.equipment.ringLeft &&
            m_player->m_entityData.equipment.ringLeft.category == hoveredItem->category)
            m_previewWidget->m_equippedItems.push_back(&m_player->m_entityData.equipment.ringLeft);
    }
    m_equippedPreviewNode->setVisible(!m_previewWidget->m_equippedItems.empty() && m_previewNode->isVisible());

    // Crafting: holding the left button on the blueprint's craft button starts the formula; after a
    // second the item is made.
    if(m_player)m_player->m_fieldWorkingProgress=-1.f;
    const bool holdingCraft = m_player && m_blueprintNode && m_blueprintNode->isVisible() &&
        m_blueprintPreview->isCraftButtonHovered() && m_inputs[InputMouseLeft];
    if (!holdingCraft && m_craftingProgress<0.f) m_craftStreak=0;
    if (!m_player || !m_blueprintNode || !m_blueprintNode->isVisible() ||
        !wollay::sameRecipe(m_craftingFormula,m_blueprintPreview->m_formula)) {
        m_craftStreak = 0;
        m_craftingProgress = -1.0f;
    }
    if (m_player && m_blueprintNode && m_blueprintNode->isVisible()) {
        if (holdingCraft && m_craftingProgress < 0.0f) {
            m_craftingProgress = 0.0f;
            m_craftingFormula = m_blueprintPreview->m_formula;
        }
        if (m_craftingProgress >= 0.0f) {
            m_craftingProgress += milliseconds * 0.001f * (1.0f + 0.25f * m_craftStreak);
            if(m_craftingFormula.workstationRequired!=WorkstationNone) {
                fieldcraft::WorkPoint origin;
                if(!fieldcraft::atWork(m_world,*m_player,m_craftingFormula,&origin)) {
                    m_craftStreak=0;m_craftingProgress=-1.f;
                } else {
                    m_player->m_fieldWorkingProgress=m_craftingProgress;
                    m_player->m_fieldWorkingStation=int(m_craftingFormula.workstationRequired);
                    const plasma::Vector<3,float> toward(origin-m_player->m_entityData.position);
                    if(toward[0]*toward[0]+toward[1]*toward[1]>.05f)
                        m_player->m_entityData.rotation[2]=std::atan2(-toward[0],toward[1])*57.29578f;
                }
            }
            if (m_craftingProgress >= 1.0f) {
                m_craftingProgress = -1.0f;
                craft();
            }
        }
        m_blueprintPreview->setProgress(m_craftingProgress);
    }

    NOVA_SPAN_END(UpdPanels);
    NOVA_SPAN(UpdReceived);
    // Received block changes: set or removed (a block of type 0 removes), then the plants they no
    // longer carry go; the frame keeps them.
    // 2.2.17 (freezes): while a worker holds the zones (the map thread's tile survey and landscape,
    // the mesher between its yields, a town's depth swap) the changes wait for a later frame, in
    // order, for up to a quarter second, instead of the frame waiting for that hold.
    static std::list<ServerUpdates::BlockPacket> heldBlocks;
    static DWORD heldSince = 0;
    static unsigned heldSeed = 0;
    static std::string heldWorld;
    if (!heldBlocks.empty()) {
        if (heldSeed == unsigned(m_world.getSeed()) && heldWorld == m_world.getName())
            m_serverUpdates.blocks.splice(m_serverUpdates.blocks.begin(), heldBlocks);
        heldBlocks.clear();
    }
    bool receivedZonesHeld = false;
    if (!m_serverUpdates.blocks.empty()) {
        receivedZonesHeld = m_world.tryEnterZones();
        if (!receivedZonesHeld) {
            if (!heldSince)
                heldSince = GetTickCount();
            if (GetTickCount() - heldSince < 250) {
                heldSeed = unsigned(m_world.getSeed());
                heldWorld = m_world.getName();
                heldBlocks.splice(heldBlocks.end(), m_serverUpdates.blocks);
            } else {
                m_world.enterZones();
                receivedZonesHeld = true;
            }
        }
        if (receivedZonesHeld)
            heldSince = 0;
    }
    if (receivedZonesHeld) {
        int minimumX = m_serverUpdates.blocks.front().position[0];
        int minimumY = m_serverUpdates.blocks.front().position[1];
        int maximumX = minimumX;
        int maximumY = minimumY;
        for (std::list<ServerUpdates::BlockPacket>::iterator it = m_serverUpdates.blocks.begin();
             it != m_serverUpdates.blocks.end(); it++) {
            int &y = it->position[1];
            int &x = it->position[0];
            if (it->block.type == BlockAir)
                m_world.destroyBlock(x, y, it->position[2]);
            else
                m_world.setBlock(x, y, it->position[2], it->block, 0);
            // 2.2.6: a guest keeps the host's edits to a town's floors, so they can be laid in
            // again when those floors are carved anew (depth residency).
            if (m_world.m_client)
                if (Zone *edited = m_world.zone(x / BlocksPerZone, y / BlocksPerZone))
                    if (edited->m_depthTownX >= 0)
                        edited->recordBlock(*it);
            if (x < minimumX)
                minimumX = x;
            if (x > maximumX)
                maximumX = x;
            if (y < minimumY)
                minimumY = y;
            if (y > maximumY)
                maximumY = y;
        }
        m_world.removeUnsupportedPlants(minimumX, minimumY, maximumX, maximumY);
        m_world.leaveZones();
        updates.blocks.insert(updates.blocks.end(), m_serverUpdates.blocks.begin(), m_serverUpdates.blocks.end());
    }

    // Received static objects (doors, chests...) replace the zone's.
    if (!m_serverUpdates.objects.empty()) {
        for (std::list<ServerUpdates::ZoneObjectPacket>::iterator it = m_serverUpdates.objects.begin();
             it != m_serverUpdates.objects.end(); it++) {
            Zone *zone = m_world.zone(it->key[0], it->key[1]);
            if (zone) {
                int index = it->key[2];
                if (wollay::isTravelCamp(it->object)) {
                    wollay::receiveCampObject(m_world,*zone,index,it->object);
                } else if (index >= 0 && index < (int)zone->m_objects.size()) {
                    // A host snapshot may replace the locally generated slot
                    // with one from a different eight-block cell. Keep the
                    // navigation and station searches in sync with the mesh.
                    auto &o=zone->m_objects[index];
                    auto cell=[&](const Zone::ObjectState &s) {
                        return m_world.getCellObjects(int(s.position[0])/8,int(s.position[1])/8,zone);
                    };
                    auto *oldCell=cell(o);
                    auto *newCell=cell(it->object);
                    if(oldCell!=newCell) {
                        if(oldCell)oldCell->remove_if([&](const Zone::CellRecord &r){return r.object==&o;});
                        if(newCell)newCell->emplace_back(&o,it->key);
                    }
                    static_cast<Zone::ObjectState &>(o)=it->object;
                }
                if(m_player && index>=0 && index<int(zone->m_objects.size()))
                    rest_seat::confirm(m_world,zone->m_objects[index],it->key,*m_player,unsigned(m_world.getClock()));
                auto found=receivedZones.find({it->key[0],it->key[1]});
                if(found!=receivedZones.end() && index>=0 &&
                   index<int(zone->m_objects.size()) && zone->m_objects[index].unused38==it->object.unused38)
                    found->second.record(index,int(zone->m_objects.size()));
            }
        }
        updates.objects.insert(updates.objects.end(), m_serverUpdates.objects.begin(), m_serverUpdates.objects.end());
    }

    // Received buildings replace the zone's.
    if (!m_serverUpdates.buildings.empty()) {
        m_world.enterZones();
        for (std::list<ServerUpdates::BuildingListPacket>::iterator it = m_serverUpdates.buildings.begin();
             it != m_serverUpdates.buildings.end(); it++) {
            Zone *zone = m_world.zone(it->zone[0], it->zone[1]);
            if (zone) {
                zone->m_buildings.clear();
                for (std::list<Zone::Building>::iterator entry = it->buildings.begin(); entry != it->buildings.end();
                     entry++)
                    zone->m_buildings.push_back(*entry);
            }
        }
        m_world.leaveZones();
        updates.buildings.insert(updates.buildings.end(), m_serverUpdates.buildings.begin(),
                                 m_serverUpdates.buildings.end());
    }

    // Items the server says the player picked up (mana cubes are counted below).
    if (!m_serverUpdates.pickedUpItems.empty()) {
        for (std::list<ServerUpdates::ItemPickupPacket>::iterator it = m_serverUpdates.pickedUpItems.begin();
             it != m_serverUpdates.pickedUpItems.end(); it++) {
            Creature *creature = m_world.creatureByID(it->creatureId);
            if (creature && creature == m_player && it->item.category != ItemCategoryManaCube) {
                creature->m_inventory.add(it->item);
                m_inventoryWidget->updateRows();
                m_inventoryWidget->updateScrollButton();
            }
        }
        updates.pickedUpItems.insert(updates.pickedUpItems.end(), m_serverUpdates.pickedUpItems.begin(),
                                     m_serverUpdates.pickedUpItems.end());
    }

    // Every pickup of the frame: the player's refreshes the crafting screen; a category 13 item of the
    // player's gives ten xp per level; a mana cube raises the count (every fourth gives a skill
    // point); other items are announced.
    for (std::list<ServerUpdates::ItemPickupPacket>::iterator it = updates.pickedUpItems.begin();
         it != updates.pickedUpItems.end(); it++) {
        Creature *creature = m_world.creatureByID(it->creatureId);
        if (creature) {
            if (creature == m_player) {
                fresh_pickup::received(it->item);
                playtest::inventoryEvent(*this,"pickup",int(it->item.category),int(it->item.id),it->item.modifier,0,false);
                updateFormulas();
            }
            if (it->item.category == ItemCategoryPlatinumCoin && it->creatureId == m_player->m_id) {
                // 2.2.19 (the player: "tone down the xp gain a lot"): 4 xp a coin level (Alpha's 10; KillExperience.h Pace).
                // 2.2.20 (the player: "I still leveled up and got xp too fast"): 2 a coin level, times the world's difficulty.
                m_player->m_entityData.xp += kill_xp::scaled(float(it->item.level) * 2.f);
                m_player->applyLevelUps(&m_world);
                // Mission rewards contribute practice only. Class points come from levels.
                skill_tree::practice(*m_player, skill_tree::PracticeTrade, skill_tree::pace::Mission);
            }
            if (creature == m_player && it->item.category == ItemCategoryManaCube) {
                m_player->m_entityData.manaCubeCount++;
                m_player->m_entityData.currentAbility = AbilityPresentItem;
                m_player->m_entityData.timeSinceAbility = 0;
                playSound(SoundMissionComplete, m_cameraPosition, 1.0f, 1.0f);
                if (m_player->m_entityData.manaCubeCount % 4 == 0) {
                    m_manaCubeBar->play(L"manacubes", 0);
                }
            }
        }
    }

    // Kills. A local world (single player) settled its own kills in World::applyHit, which already
    // called onKill once; they are in updates.kills and only float their xp here. A host's kills
    // arrive in m_serverUpdates and are settled here (2.2.9: the xp float was only drawn for those,
    // so single player never showed it).
    std::list<KillPacket> localKills;
    if (!m_world.m_client) localKills = updates.kills;
    if (!m_world.m_client) localKills.insert(localKills.end(), pressed.kills.begin(), pressed.kills.end()); // patch 749
    pressed.kills.clear();
    if (!m_serverUpdates.kills.empty() || !localKills.empty()) {
        const size_t settledHere = m_serverUpdates.kills.size();
        std::list<KillPacket> shown = m_serverUpdates.kills;
        shown.insert(shown.end(), localKills.begin(), localKills.end());
        size_t index = 0;
        for (std::list<KillPacket>::iterator it = shown.begin(); it != shown.end(); it++, index++) {
            // 2.2.8: the player's own kill floats its xp over the fallen enemy, like a damage number
            // (nothing at the exploration cap, where the xp is not kept).
            Creature *fallen = m_world.creatureByID(it->targetId);
            const bool capped = m_world.m_livingGeography && m_player->m_playerData &&
                                m_player->m_entityData.level >= m_player->m_playerData->explorationCap();
            if (it->killerId == m_player->m_id && it->xp > 0 && fallen && !capped &&
                fallen->m_entityData.hostilityType == HostilityEnemy) {
                TextFX gain;
                gain.position = fallen->m_entityData.position;
                gain.position[2] += Fixed(fallen->m_entityData.appearance.size[2] * 0.5f + 1.5f);
                gain.color = plasma::Vector<4, float>(0.78f, 0.62f, 1.0f, 1.0f);
                gain.rise = -60.0f;
                gain.duration = 1500;
                gain.textFlags = 1 << plasma::TEXT_CENTER;
                gain.age = 0;
                gain.offsetX = 0.0f;
                gain.offsetY = 0.0f;
                gain.pixelSize = 20.0f;
                gain.text = L"+" + std::to_wstring(skill_tree::killXp(*m_player, it->xp)) + L" XP"; // 2.2.18: with the book's share
                if (m_textFx.size() >= 48)
                    m_textFx.pop_front();
                m_textFx.push_back(gain);
            }
            // 2.2.15 (the player: "I'm pretty sure I killed the boss, but nothing happened"): a floor keeper's
            // fall near the traveler is told in the chat, floats a line over the body and charts the way
            // it opened (the sealed shaft by the stair heads, or on the last floor the old archive).
            // The host sends the rumble, shimmer, chime and the reward (town_depths::keeperFallen).
            if (fallen && m_world.m_livingGeography && m_player &&
                town_depths::townSentinel(fallen->m_entityData.questZone[2])) {
                const auto &at = fallen->m_entityData.position;
                const auto &me = m_player->m_entityData.position;
                const float dx = float(at[0] - me[0]), dy = float(at[1] - me[1]);
                town_depths::Point way;
                int floor = 0, floors = 0;
                if (dx * dx + dy * dy < 160.f * 160.f &&
                    town_depths::keeperWay(m_world, fallen->m_entityData.questZone, way, floor, floors)) {
                    const bool last = floor + 1 >= floors;
                    const std::wstring name = widenString(std::string(fallen->m_entityData.name));
                    const auto *section=m_world.zone(int(at[0])/256,int(at[1])/256);
                    const bool vault=section && section->m_cavernLandscape;
                    const std::wstring line = !vault ? (last?name+L" falls. The archive by the stair is open.\n":name+L" falls. The stair shaft stands open.\n") : last ?
                        name + L" falls. The doors behind the keeper stir. The last vault holds the expedition chest and the return winch.\n" :
                        name + L" falls. Behind the keeper, two stone doors grind apart. Beyond the chest, the stair descends to the next land.\n";
                    // 2.2.39: the opened way in runes under the screen's top, with the line beneath them
                    // (it was a chat line); the words over the fallen keeper stay.
                    {
                        std::wstring told=line;
                        while(!told.empty() && (told.back()==L'\n' || told.back()==L' '))told.pop_back();
                        const size_t stop=told.find(L". ");
                        ui_feel::runes(last ? L"The depths fall quiet" : vault ? L"The vault doors are moving" : L"The way down stands open",
                                       stop==std::wstring::npos ? told : told.substr(stop+2), ui_feel::ToneDiscovery);
                    }
                    TextFX told;
                    told.position = at;
                    told.position[2] += Fixed(fallen->m_entityData.appearance.size[2] * 0.5f + 3.0f);
                    told.color = plasma::Vector<4, float>(1.0f, 0.84f, 0.48f, 1.0f);
                    told.rise = -24.0f;
                    told.duration = 4200;
                    told.textFlags = 1 << plasma::TEXT_CENTER;
                    told.age = 0;
                    told.offsetX = 0.0f;
                    told.offsetY = 0.0f;
                    told.pixelSize = 26.0f;
                    told.text = last ? L"The depths fall quiet" : vault ? L"The vault doors are moving" : L"The way down stands open";
                    if (m_textFx.size() >= 48)
                        m_textFx.pop_front();
                    m_textFx.push_back(told);
                    wollay::markWay(*this, int(way[0]), int(way[1]), int(std::floor(way[2].raw / 65536.)));
                }
            }
            if (index < settledHere)
                m_world.onKill(*it);
        }
        updates.kills.insert(updates.kills.end(), m_serverUpdates.kills.begin(), m_serverUpdates.kills.end());
    }

    // Aggro between two other creatures.
    if (!m_serverUpdates.aggro.empty()) {
        for (std::list<AggroPacket>::iterator it = m_serverUpdates.aggro.begin(); it != m_serverUpdates.aggro.end();
             it++) {
            if (m_world.creatureByID(it->creatureId) && m_world.creatureByID(it->targetId) &&
                it->creatureId != it->targetId) {
                float value = it->aggro;
                m_world.creatureByID(it->creatureId)->m_aggro[it->targetId] = value;
            }
        }
    }

    // Buffs.
    if (!m_serverUpdates.buffs.empty()) {
        for (std::list<BuffPacket>::iterator it = m_serverUpdates.buffs.begin(); it != m_serverUpdates.buffs.end();
             it++) {
            if (it->buff.type==legacy::Signal) legacy::receive(m_world,*it);
            else if (it->buff.type==downed::Signal) downed::receive(m_world,*it);
            else if (m_world.creatureByID(it->targetId))
                m_world.creatureByID(it->targetId)->setBuff(it->buff);
        }
        updates.buffs.insert(updates.buffs.end(), m_serverUpdates.buffs.begin(), m_serverUpdates.buffs.end());
    }

    // Mission states: the record takes the state and its region is marked changed.
    if (!m_serverUpdates.missions.empty()) {
        for (std::list<ServerUpdates::MissionPacket>::iterator it = m_serverUpdates.missions.begin();
             it != m_serverUpdates.missions.end(); it++) {
            int &y = it->position[1];
            int &x = it->position[0];
            Region::Record *record = m_world.getRecord(x, y);
            if (record)
                record->mission = it->mission;
            Region *region = m_world.getRegion(x / 8, y / 8);
            if (region)
                region->m_needsServerUpdate = false;
        }
    }

    // Hits received for the player: a block (type 1) pushes the character and costs block power,
    // feeding mana and charge; a mana hit (type 5) drains the manashield buffs and reports them; any
    // other, while alive, takes stealth, stun time and hit points.
    for (std::list<HitPacket>::iterator it = m_serverUpdates.hits.begin(); it != m_serverUpdates.hits.end(); it++) {
        if (m_world.creatureByID(it->targetId) != m_player)
            continue;
        if (it->hitType == HitTypeMiss || it->hitType == HitTypeTameness) continue;
        // 2.2.16: a blow the host resolved as a hit while this client's own parry was in its window.
        // The parry reached the host after the blow (network delay); this client saw the swing and its
        // own press together, so it judges the parry itself (CombatMoves.h parriesReceived): no damage,
        // the clang and the flash, the reward, and a notice that lets the host knock a strong blow's
        // attacker down. The received packet becomes the parry's block for the floating text.
        if (m_world.m_client && it->hitType == HitTypeDamage && it->damage > 0.0f) {
            Creature *striker = m_world.creatureByID(it->attackerId);
            if (combat_moves::parriesReceived(m_world, *m_player, striker, *it)) {
                HitPacket parried = combat_moves::landParry(m_world, *m_player, striker, &updates, it->damage);
                const bool strong = parried.powered == combat_moves::ParryStrongMark;
                combat_moves::parryReward(m_world, *m_player, &updates, strong);
                updates.hits.push_back(combat_moves::counterNotice(*m_player, *striker, strong));
                parried.direction = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                *it = parried;
                continue;
            }
        }
        if (it->hitType == HitTypeDodge) {
            m_player->applyDodgeBonus(&updates);
            continue;
        }
        if (it->hitType == HitTypeBlock && it->damage > 0.0f) {
            m_player->m_entityData.velocity = it->direction;
            m_player->m_hitFlash = 1.0f;
        }
        if (it->hitType == HitTypeBlock) {
            // 2.2.15: the host judged a parry or a perfect block (`powered` marks it); a shield's guard
            // pays per hit (combat_moves::guardHit, the host's own rule). The chip that gets through
            // comes as its own small hit.
            if (combat_moves::isParryMark(it->powered)) {
                combat_moves::parryReward(m_world, *m_player, &updates, it->powered == combat_moves::ParryStrongMark);
                continue;
            }
            m_player->m_entityData.velocity = it->direction;
            float damage = it->damage;
            const unsigned char held = m_player->m_entityData.currentAbility;
            const bool guard = held == AbilityBlock || held == AbilityBlockStrike ||
                               (combat_moves::hasShield(*m_player) && held != AbilityCrush && held != AbilitySwirl);
            const float gain = guard ? 0.5f : 1.0f;
            float absorbed = guard ? 0.0f : damage / m_player->blockPower();
            m_player->m_entityData.mp += m_player->m_entityData.blockPower * gain;
            m_player->m_entityData.charge += m_player->m_entityData.blockPower * gain;
            if (guard)
                combat_moves::guardHit(m_world, *m_player, damage, it->powered == combat_moves::PerfectMark);
            if (m_player->m_entityData.mp > 1.0f)
                m_player->m_entityData.mp = 1.0f;
            if (m_player->m_entityData.charge > m_player->m_entityData.mp)
                m_player->m_entityData.charge = m_player->m_entityData.mp;
            m_player->m_entityData.blockPower -= absorbed;
            if (m_player->m_entityData.blockPower < -1.0f)
                m_player->m_entityData.blockPower = -1.0f;
        } else if (it->hitType == HitTypeMana) {
            for (std::list<Creature::Buff>::iterator buff = m_player->m_buffs.begin(); buff != m_player->m_buffs.end();
                 buff++) {
                if (buff->type == BuffManashield) {
                    buff->strength -= it->damage;
                    if (buff->strength <= 0.0f) {
                        buff->strength = 0.0f;
                        buff->timeRemaining = 0;
                    }
                    BuffPacket packet;
                    packet.sourceId = m_player->m_id;
                    packet.targetId = m_player->m_id;
                    packet.buff = *buff;
                    updates.buffs.push_back(packet);
                }
            }
        } else if (m_player->m_entityData.hp > 0.0f) {
            if (it->damage > 0.0f && !smoke_cover::hidden(*m_player)) {
                float loss = it->damage * 0.25f;
                m_player->m_stealth -= loss / pow(2.0f, (m_player->m_entityData.level - 1) * 0.25f);
                if (m_player->m_stealth < 0.0f)
                    m_player->m_stealth = 0.0f;
            }
            if (it->stunTime > 0)
                m_player->m_entityData.stunTime = std::max(it->stunTime, m_player->m_entityData.stunTime);
            const float hpBefore = m_player->m_entityData.hp;
            skill_tree::received(m_world, *m_player, *it, &updates); // 2.2.18: the book's share, Last Stand, shorter stuns
            m_player->m_entityData.hp -= it->damage;
            arena::spare(*m_player); // patch 740: the last blow of a bout on the colosseum's sand leaves one point (ArenaGames.h)
            if (m_player->m_entityData.hp < 0.0f)
                m_player->m_entityData.hp = 0.0f;
            if (m_player->m_entityData.hp > m_player->maxHP())
                m_player->m_entityData.hp = m_player->maxHP();
            nova::damageApplied(m_world, *m_player, *it, hpBefore);
        }
    }

    // Other creatures' projectiles and hits join the world's and the frame's; the received sounds,
    // particles and missions join the frame's. The received lists are then emptied.
    for (std::list<BulletPacket>::iterator it = m_serverUpdates.projectiles.begin();
         it != m_serverUpdates.projectiles.end(); it++) {
        if (m_world.m_client && it->projectileType==ProjectileBoomerang) {
            auto *owner=m_world.creatureByID(it->ownerId);
            if(!owner || owner->m_entityData.hp<=0.f)continue;
            // Earlier hosts echo the request unchanged. That shooter still resolves its own contacts.
            if(it->unused30==boomerang::Requested)it->unused30=boomerang::Legacy;
            if(it->unused30!=boomerang::Flight && it->unused30!=boomerang::Legacy) {
                if(owner==m_player)continue;
                const auto &gear=owner->m_entityData.equipment.weaponRight;
                it->unused38=boomerang::equipped(*owner)?weaponSpriteIndex(gear.id,gear.modifier,gear.rarity,gear.material):SpriteWoodBoomerang1;
                it->unused34=boomerang::nextFlight(owner->m_boomerangSequence);
                it->unused30=boomerang::Legacy;
            }
            if(owner==m_player && owner->m_boomerangFlight!=it->unused34)continue;
            if(std::any_of(m_world.m_projectiles.begin(),m_world.m_projectiles.end(),
                    [&](const BulletPacket &p){return boomerang::same(p,it->ownerId,it->unused34);}))continue;
            owner->m_boomerangSequence=owner->m_boomerangFlight=it->unused34;
            m_world.m_projectiles.push_back(*it);
        } else if (it->ownerId != m_player->m_id || (m_world.m_client && journey::thrownSpear(*it)))
            m_world.m_projectiles.push_back(*it);
    }
    // A healing stream heals only on the host, so its pulses come back with the player as their
    // source. They are shown (never re-sent or re-applied) for a moment after the stream.
    static int streamHealsShown = 0;
    streamHealsShown = m_player->m_entityData.currentAbility == AbilityHealingStream ? 1500
                                                                                      : (std::max)(0, streamHealsShown - milliseconds);
    std::list<HitPacket> shownHeals;
    for (std::list<HitPacket>::iterator it = m_serverUpdates.hits.begin(); it != m_serverUpdates.hits.end(); it++) {
        if (it->attackerId == m_player->m_id && m_world.m_client && streamHealsShown > 0 && it->damage < 0.0f &&
            it->hitType == HitTypeDamage)
            shownHeals.push_back(*it);
        if (it->attackerId != m_player->m_id)
            updates.hits.push_back(*it);
    }
    static const wchar_t *cavernCues=_wgetenv(L"NOVA_VISIBLE_CAVERN_CUES");
    const ServerUpdates::ParticlePacket *firstReceivedGlow=nullptr,*lastReceivedGlow=nullptr;
    auto receivedBegin=updates.particles.insert(updates.particles.end(),m_serverUpdates.particles.begin(),
                                                m_serverUpdates.particles.end());
    if(cavernCues && receivedBegin!=updates.particles.end()) {
        firstReceivedGlow=&*receivedBegin;
        lastReceivedGlow=&updates.particles.back();
    }
    updates.sounds.insert(updates.sounds.end(), m_serverUpdates.sounds.begin(), m_serverUpdates.sounds.end());
    // Patch 749: the last frame's skill ability press is heard and seen with this frame's (`pressed` above).
    updates.particles.splice(updates.particles.end(), pressed.particles);
    updates.sounds.splice(updates.sounds.end(), pressed.sounds);
    updates.missions.insert(updates.missions.end(), m_serverUpdates.missions.begin(), m_serverUpdates.missions.end());
    m_serverUpdates.hits.clear();
    m_serverUpdates.sounds.clear();
    m_serverUpdates.particles.clear();
    m_serverUpdates.blocks.clear();
    m_serverUpdates.projectiles.clear();
    m_serverUpdates.items.clear();
    m_serverUpdates.objects.clear();
    for(const auto &entry:receivedZones) {
        auto *zone=m_world.zone(entry.first.first,entry.first.second);
        if(!zone || (entry.second.expected<0 && m_hostSendsZoneReceipts))continue;
        // An original host has no trailer. Its item list plus every local object
        // in ascending slot order is the equivalent full snapshot.
        const int expected=entry.second.expected>=0 ? entry.second.expected:int(zone->m_objects.size());
        const bool incomplete=expected<zone->m_travelCampBase || int(zone->m_objects.size())<expected || entry.second.prefix<expected;
        playtest::zoneStream(incomplete?"guest-incomplete":"guest-applied",entry.first.first,entry.first.second,
                             int(zone->m_objects.size()),zone->m_travelCampBase,expected,entry.second.prefix);
        if(incomplete || !wollay::currentDeepScar(m_world,*zone))continue;
        zone->m_needsServerUpdate=false;
        playtest::zoneReady(*this,entry.first.first,entry.first.second,expected,entry.second.expected>=0);
    }
    m_serverUpdates.zonesReady.clear();
    m_serverUpdates.buildings.clear();
    m_serverUpdates.pickedUpItems.clear();
    m_serverUpdates.kills.clear();
    m_serverUpdates.aggro.clear();
    m_serverUpdates.buffs.clear();
    m_serverUpdates.missions.clear();
    updates.scarPassages.splice(updates.scarPassages.end(),m_serverUpdates.scarPassages);
    updates.rods.splice(updates.rods.end(),m_serverUpdates.rods);
    if(m_world.m_client) for(const auto &cue:updates.rods) if(cue.worldSeed==m_world.getSeed()) {
        if(auto *angler=m_world.creatureByID(cue.actor)) angling::receiveRod(*angler,cue);
    }
    updates.journeyCues.splice(updates.journeyCues.end(),m_serverUpdates.journeyCues);
    for(const auto &cue:updates.journeyCues) if(cue.worldSeed==m_world.getSeed()) {
        auto *actor=m_world.creatureByID(cue.actor);
        if(cue.art==boomerang::Caught) {
            m_world.m_projectiles.remove_if([&](const BulletPacket &p){return boomerang::same(p,cue.actor,cue.time);});
            if(actor && actor->m_boomerangFlight==cue.time)actor->m_boomerangFlight=0;
            continue;
        }
        if(!actor)continue;
        if(cue.art==journey::SpiritSpeechCue) {
            if(m_player && cue.before<2 && m_world.inRange(m_player->sightPosition(),actor->sightPosition(),true,8.f))
                speakNearby(actor->m_id,cue.before
                    ? L"Nightskein stirs. I remember the dark between the watchfires. Let my edge pass through the line."
                    : L"Dawncleft stirs. I stood at the eastern gate when the first lantern failed. My light still breaks the charge.",true);
            // 2.2.39: a kindred weapon's own words, above its bearer (WeaponSpirits.h).
            else if(m_player && spirits::speechCue(cue.before) && m_world.inRange(m_player->sightPosition(),actor->sightPosition(),true,12.f))
                speakNearby(actor->m_id,spirits::spoken(int((cue.before>>4)&15u),int(cue.before&15u)),true);
        } else if(m_world.m_client)journey::receiveWorldCue(m_world,*actor,cue,actor==m_player);
    }
    if (NOVA_ON(SmithTick)) {
        NOVA_SCOPE(SmithTick);
        crownshop::resume(*this);
        inn_rental::poll(*this);
        wollay::cookorders::pollOrders(*this);
        supply_view::update(*this); // patch 733
        sea_ships::resume(*this); // 2.2.12: a ship order the host has not answered yet
        smithy::tick(*this);
    }
    // The last inscription remembers its place in this traveler's world. Nearby it keeps
    // casting a low ring and a stream of motes toward the current turn in the route.
    struct RuneMemory {
        std::string owner;
        std::vector<std::array<int,3>> cells;
        unsigned long long nextPulse=0;
    };
    static RuneMemory rune;
    const auto &runeOwner=m_cameraBookmarkKey;
    if(rune.owner!=runeOwner) {
        rune=RuneMemory{};
        rune.owner=runeOwner;
        if(!runeOwner.empty()) {
            BytesIO data; bool found=false;
            if(m_charactersDatabase.readOptional(runeOwner+"/guide",data,found) && found &&
               data.size()>0 && data.size()<=24*sizeof(std::array<int,3>) &&
               data.size()%sizeof(std::array<int,3>)==0) {
                rune.cells.resize(data.size()/sizeof(std::array<int,3>));
                data.read(rune.cells.data(),data.size());
            }
        }
    }
    if(!rune.cells.empty() && GetTickCount64()>=rune.nextPulse) {
        rune.nextPulse=GetTickCount64()+640;
        float nearest=72.f*72.f;
        plasma::Vector<3,Fixed> anchor=m_player->m_entityData.position;
        for(const auto &cell:rune.cells) {
            const plasma::Vector<3,Fixed> remembered(Fixed(cell[0])+.5f,Fixed(cell[1])+.5f,Fixed(cell[2]));
            const float distance=plasma::Vector<3,float>(remembered-m_player->m_entityData.position).squaredLength();
            if(distance<nearest) {nearest=distance;anchor=remembered;}
        }
        town_depths::JourneyWay way{};
        if(nearest<72.f*72.f && town_depths::journeyWay(m_world,anchor,way)) {
            auto dir=plasma::Vector<3,float>(way.trail-anchor);
            dir[2]=0.f;
            if(dir.squaredLength()>.01f)dir.normalize();
            else dir={0.f,0.f,0.f};
            // Patch 712: the ring and the line stand in the air and shine (they were falling glow cubes).
            standing::way(*this,anchor,dir,{.35f,.85f,.73f,1.f},1.1f,false);
        }
    }
    bool gainedLand = false;
    for (const auto &e:updates.scarPassages) if (e.player==m_player->m_id && e.worldSeed==m_world.getSeed()) {
        // 2.2.39: an old people's inscription, altar, puzzle station or reliquary answered (AncientLayers.h).
        if(arena::page(e.reply)){arena_view::reply(*this,e);continue;}   // patch 740: the colosseum's bouts and duels
        if(e.reply==cottage_card::Page){cottage_card::reply(*this,e);continue;}
        if(e.reply==grateful::Reply){grateful::hear(*this,e);continue;}   // 2.2.225: thanks over a helped adventurer
        if(e.reply==camp_aid::Reply) {   // patch 755: a camp's adventurer calls out on joining or leaving the traveler's fight
            if(const Creature *helper=m_world.creatureByID(e.anchor))
                speakNearby(helper->m_id,deepway_voices::call(e.move,int(helper->m_entityData.classType),e.layer),false);
            continue;
        }
        if(e.reply==companion_bite::Delivery) {
            const auto gift=companion_bite::unpack(e);
            bool equipped=false;
            const auto save=[&](const std::string &key,BytesIO &entry){
                return persistCharacter(m_selectedCharacter,m_player,false,key,&entry);
            };
            if(companion_bite::receive(m_charactersDatabase,*m_player,gift,save,equipped)) {
                if(equipped) {
                    auto *animal=m_world.creatureByID(gift.animal);
                    if(animal && animal->m_entityData.ownerId==m_player->m_id &&
                       animal->m_entityData.race==gift.race)m_player->m_companionId=animal->m_id;
                }
                auto ack=companion_bite::receipt(gift);
                if(wollay::signHomeAction(*this,ack))m_player->m_interactions.push_back(ack);
            }
            continue;
        }
        if(e.reply==wollay::inns::RoomReply) {
            const auto receipt=inn_rental::reply(*this,e);
            auto &menu=chatMenu();auto *keeper=m_world.creatureByID(e.anchor);
            if(receipt.empty())continue; // Retransmission of an already settled booking.
            if(keeper && menu.open && menu.speaker==keeper->m_id) {
                if(m_livingSpeaker==keeper->m_id)clearNearbySpeech();
                for(auto &choice:menu.choices)if(choice.ask==AskRent) {
                    choice.label=inn_rental::label(*this,*keeper);
                    choice.note.clear();
                }
                rebuildChat(*this,*keeper);
                menu.ui.choicesOnly=false;
                menu.ui.body=receipt;
            } else if(m_player) {
                const bool nearKeeper=keeper && m_world.interactionLine(m_player->sightPosition(),keeper->sightPosition(),7.f);
                speakNearby(nearKeeper?keeper->m_id:m_player->m_id,receipt,true);
            }
            continue;
        }
        if(e.reply==country::CompanyReply){hearCompany(*this,e);continue;}
        if (ancients::reply(e.reply)) {
            if (e.reply==ancients::ReplyBase+ancients::Seated && ancients::takeSeated(*m_player,e.layer,unsigned(e.anchor)) &&
                m_inventoryWidget) {
                m_inventoryWidget->updateRows();
                m_inventoryWidget->updateScrollButton();
            }
            speakNearby(m_player->m_id,ancients::describe(e.reply,e.layer,int(e.discoveries),e.anchor,
                        m_player->m_entityData.position,e.position),true);
            int layer=0,marks=0;
            const char *kind=ancients::chronicleRecord(e.reply,e.layer,int(e.discoveries),layer,marks);
            if (kind && nova::active(nova::FieldRecord)) {
                const auto &p=m_player->m_entityData.position;
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record",kind},{"layer",layer},{"marks",marks},{"day",m_world.m_day},
                     {"px",int(p[0])},{"py",int(p[1])},{"pz",int(p[2])}});
            }
            continue;
        }
        if(e.reply==lifeway::ConcertPage || e.reply==lifeway::HeardSetPage) { lifeway::heardSet(*this,e);continue; }
        if(e.reply==town_depths::ExpeditionNoticePage) {
            using namespace town_depths;
            JourneyWay way{};
            const bool points=journeyWay(m_world,e.position,way);
            if(e.move==TrailDirection || e.move==StoneSounded || e.move==KeeperCalled || e.move==SignalLit) {
                const std::array<int,3> cell={int(e.position[0]),int(e.position[1]),int(e.position[2])};
                rune.nextPulse=0;
                if(std::find(rune.cells.begin(),rune.cells.end(),cell)==rune.cells.end()) {
                    if(rune.cells.size()==24)rune.cells.erase(rune.cells.begin());
                    rune.cells.push_back(cell);
                    if(!runeOwner.empty())m_charactersDatabase.writeLater(runeOwner+"/guide",
                        reinterpret_cast<const char*>(rune.cells.data()),rune.cells.size()*sizeof(cell));
                }
            }
            plasma::Vector<3,float> toward=points?plasma::Vector<3,float>(way.trail-e.position):plasma::Vector<3,float>(0,0,0);
            toward[2]=0;
            if(toward.squaredLength()>.01f) toward.normalize();
            const bool blocked=e.move==DefendersRemain || e.move==VaultSealed || e.move==WorkLocked;
            {
                // Patch 712: a standing, shining answer (StandingGlow.h).
                const plasma::Vector<4,float> tone=blocked?plasma::Vector<4,float>(1.f,.36f,.15f,1.f):plasma::Vector<4,float>(.45f,1.f,.84f,1.f);
                standing::wake(*this,e.position,tone,blocked?5:10,.9f);
                standing::way(*this,e.position,toward,tone,.9f,blocked);
            }
            continue;
        }
        // 2.2.224: a dungeon point of interest's line, spoken after the traveler interacts (DungeonPoi.inl).
        if(e.reply==town_depths::PoiPage) {
            const auto line=town_depths::poiLine(e.layer,e.move,e.archiveDone);
            // Patch 747 (the player, of a dead forager's note shown over his own head beside a slime: "This doesn't make
            // any sense"): words read off a note or a stone stand over that thing, as a signpost's do.
            if(!line.empty() && speakNearby(m_player->m_id,line,true) && e.archiveDone>=0 && e.discoveries>0 && e.discoveries<=80) {
                m_livingFindAnchor=e.position;m_livingFindAnchor[2]+=Fixed(float(e.discoveries)*.1f+.3f);m_livingSpeechAtFind=true;
            }
            continue;
        }
        // Patch 712: a woken waystone's page opens its menu; the arrival sets the traveler down by the stone chosen.
        if(e.reply==town_depths::WaystonePage){waystones::open(*this,e);continue;}
        if(e.reply==town_depths::WaystoneArrive){waystones::arrive(*this,e);continue;}
        if(e.reply==town_depths::ExpeditionReturnPage) {
            m_player->m_entityData.position=e.position;
            m_player->m_entityData.velocity={0.f,0.f,0.f};
            m_player->m_entityData.acceleration={0.f,0.f,0.f};
            m_player->m_fallStartHeight=float(e.position[2]);
            continue;
        }
        if (street_talk::receive(*this,e)) continue;
        if(e.reply==crownentry::HomePage){
            auto &day=m_player->m_gateTraveler.homeInked;
            if(e.archiveDone<0 || day==e.archiveDone || m_player->m_legacySeal==traveler::Seal{} ||
               e.discoveries!=traveler::stamp(m_player->m_legacySeal.data()) || !nova::active(nova::FieldRecord))continue;
            if(nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},{{"record","iria-homecoming"},
                {"day",e.archiveDone},{"px",int(e.position[0])},{"py",int(e.position[1])},{"pz",int(e.position[2])}})>=.5)day=e.archiveDone;
            continue;
        }
        if(e.reply==crownentry::RoadPage){
            if(e.layer<0 || e.layer>4 || e.archiveDone<0 || e.discoveries!=traveler::stamp(m_player->m_legacySeal.data()) ||
               m_player->m_legacySeal==traveler::Seal{})continue;
            if(e.layer<4 && m_world.m_client)m_player->m_gateTraveler.book.day[e.layer]=e.archiveDone;
            if(!nova::active(nova::FieldRecord))continue;
            auto &ink=m_player->m_gateTraveler.inked[e.layer];
            if(ink==e.archiveDone)continue;
            if(nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                {{"record",e.layer==4?"crown-road-book":"crown-road"},{"layer",e.layer},{"day",e.archiveDone},{"px",int(e.position[0])},
                 {"py",int(e.position[1])},{"pz",int(e.position[2])}})>=.5)ink=e.archiveDone;
            continue;
        }
        if(e.reply==crownentry::ArrivalPage){
            if(e.layer>=0 && e.layer<4 && e.archiveDone>=0)
                speakNearby(m_player->m_id,std::wstring(L"That's the ")+crownentry::gateName(e.layer)+L" stamp in my road book.",true);
            continue;
        }
        if (wollay::abyss::receive(*this,e)) continue; // 2.2.39 the Abyss (AbyssView.inl)
        if(e.reply==spirit_folio::Page) {
            if(spirit_folio::addressed(m_world,*m_player,e))
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},{{"record","kindred-voice"},{"layer",e.layer},
                    {"species",int(e.deepest)},{"marks",e.archiveDone},{"reached",e.move},{"day",int(e.depth)},
                    {"px",int(e.position[0])},{"py",int(e.position[1])},{"pz",int(e.position[2])}});
            continue;
        }
        if(e.reply==mineral_book::Page) {
            if(mineral_book::addressed(e,m_world,*m_player))
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},{{"record","worked-vein"},{"layer",e.layer},{"reached",e.move},
                    {"marks",e.archiveDone},{"day",int(e.depth)},{"px",int(e.position[0])},{"py",int(e.position[1])},{"pz",int(e.position[2])}});
            continue;
        }
        if(e.reply==way_keepsakes::Passage) {
            if(e.player==m_player->m_id && e.worldSeed==m_world.getSeed() && e.depth>=0 && e.depth<=INT_MAX &&
               way_keepsakes::name(e.layer) && m_player->m_legacySeal!=traveler::Seal{} &&
               e.discoveries==traveler::stamp(m_player->m_legacySeal.data())) {
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},{{"record","hidden-way"},{"layer",e.layer},
                    {"day",int(e.depth)},{"px",int(e.position[0])},{"py",int(e.position[1])},{"pz",int(e.position[2])}});
            }
            continue;
        }
        if (endless_tower::receive(*this,e)) continue; // 2.2.40 the Endless Tower (EndlessTowerView.inl)
        if (rumors::receive(*this,e.reply,e.deepest,e.position,e.move,e.layer,e.depth,e.discoveries)) continue; // 2.2.15
        if (sea_ships::receive(*this,e.reply,e.anchor,e.depth,e.move,e.layer,e.discoveries)) continue; // 2.2.12
        if (e.reply == country_walk::Receipt) {
            auto *book = m_player->m_playerData;
            if (book && country_walk::eligibleId(e.layer) && book->exploredLands.size() < country_walk::MaxInteriors &&
                m_player->m_legacySeal != traveler::Seal{} && e.discoveries == traveler::stamp(m_player->m_legacySeal.data()))
                gainedLand |= book->exploredLands.emplace(e.worldSeed, e.layer).second;
            continue;
        }
        if(e.reply==legacy::JourneyLifePage || e.reply==legacy::JourneyCompanionPage || e.reply==legacy::JourneyPartingPage) {
            const auto page=legacy::namedPlaceFromPage(e);
            const bool company=e.reply==legacy::JourneyCompanionPage;
            const int species=legacy::companySpecies(e.discoveries);
            const bool unnamed=(e.discoveries&legacy::JourneyUnnamed)!=0;
            if((company && !legacy::validCompanyDetails(e.discoveries)) ||
               (!company && e.discoveries>31))continue;
            if(!page.valid() || e.archiveDone<1 || e.archiveDone>4096 || e.move ||
               e.anchor<0 || e.anchor>legacy::Retired+8*legacy::Trader)continue;
            const int phase=int(e.anchor)%8,work=int(e.anchor)/8;
            if((phase!=legacy::Dead && phase!=legacy::Retired) || (phase==legacy::Dead && work!=legacy::Mentor))continue;
            lifeway::heardPage(*this,e.reply,e.archiveDone);
            const char *record=e.reply==legacy::JourneyLifePage?"shared-journey":
                company?(unnamed?"shared-unnamed":"shared-companion"):"shared-parting";
            nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},{{"record",record},
                {"words",page.name},{"layer",e.archiveDone},{"rx",phase},{"ry",work},{"marks",int(e.discoveries&31)},{"species",species},
                {"px",page.x},{"py",page.y},{"pz",page.z},{"day",page.day}});
            continue;
        }
        if(e.reply==journey::CompanyArtPage) {
            const auto leaf=legacy::namedPlaceFromPage(e);
            const int kind=e.archiveDone;
            if(leaf.valid() && (kind==journey::Fusion || kind==journey::FollowUp || kind==journey::Finisher ||
                                (kind>=journey::ConcordCircle && kind<=journey::ConcordRiposte))) // 2.2.40: concords
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},{{"record","shared-weapon-art"},
                    {"words",leaf.name},{"layer",kind},{"px",leaf.x},{"py",leaf.y},{"pz",leaf.z},{"day",leaf.day}});
            continue;
        }
        if(e.reply==wollay::WorkshopChoicePage) {
            if(e.player!=m_player->m_id || e.worldSeed!=m_world.getSeed())continue;
            auto *worker=m_world.creatureByID(e.anchor);
            if(!worker || (e.layer!=wollay::PitPorter && e.layer!=wollay::Lampwright) ||
               wollay::wardRole(*worker)!=e.layer ||
               !m_world.interactionLine(m_player->sightPosition(),worker->sightPosition(),6.f))continue;
            const wchar_t *words=e.move==1?(e.layer==wollay::PitPorter?L"I'll take the axle to the bench. Your name goes with it.":
                L"I'll see to the inn lamp. Your name goes on the order."):e.move==0?L"Someone already put their name down for this shift.":
                e.move==2?L"The two of us need to be at the forge to settle that.":
                L"The order book won't take the entry just now.";
            speakNearby(worker->m_id,words,true);continue;
        }
        if(e.reply==wollay::WorkshopReturnPage) {
            const auto page=legacy::namedPlaceFromPage(e);
            auto *speaker=m_world.creatureByID(e.anchor);
            if(!speaker || !page.valid() || (e.move!=wollay::Lampwright && e.move!=wollay::PitPorter))continue;
            const int role=wollay::wardRole(*speaker);
            if(role!=wollay::PitPorter && role!=wollay::Lampwright)continue;
            std::wstring name;
            if(e.archiveDone==1)for(const unsigned char ch:page.name) {
                if(!ch)break;
                name.push_back(ch<32?L' ':wchar_t(ch));
            }
            std::wstring line;
            if(e.move==wollay::Lampwright) {
                line=name.empty()?L"The supper lamp is hanging again.":name+L" sent the iron up for the supper lamp.";
                line+=role==wollay::Lampwright?L" I steadied the new hook against the beam. You can see clear to the bottom of your bowl.":L" I saw the new glass from the yard when our shift came home.";
            } else {
                line=name.empty()?L"The pit cart is on its wheels again.":name+L" asked us to mend the pit cart.";
                line+=role==wollay::PitPorter?L" We can take a full load over the gate with the new axle.":L" The porter brought the bent pin back to my bench.";
            }
            speakNearby(e.anchor,line.c_str(),true);
            continue;
        }
        if(e.reply==legacy::VigilPage) {
            const auto page=legacy::namedPlaceFromPage(e);
            auto *speaker=m_world.creatureByID(e.anchor);
            if(!page.valid() || !speaker || wollay::wardRole(*speaker)!=wollay::Wayfarer || e.archiveDone<1 ||
               e.archiveDone>4096 || (e.move!=0 && e.move!=1))continue;
            std::wstring name;
            for(const unsigned char c:page.name) {
                if(!c)break;
                name.push_back(c<32 ? L' ' : wchar_t(c));
            }
            if(!name.empty() && name[0]>=L'a' && name[0]<=L'z')name[0]+=L'A'-L'a';
            const std::wstring words=e.move ? name+L" held the road so someone else could come home. This light is for them." :
                L"I left a place by the fire for "+name+L". I'll keep the lamp here till the last cart comes in.";
            if(speakNearby(e.anchor,words.c_str(),true)) {
                lifeway::heardPage(*this,e.reply,e.archiveDone);
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},{{"record","wayfarer-vigil"},
                    {"words",page.name},{"layer",e.archiveDone},{"px",page.x},{"py",page.y},{"pz",page.z},{"day",page.day}});
            }
            continue;
        }
        if(e.reply==wollay::CampDreamPage) {
            const auto leaf=legacy::namedPlaceFromPage(e);
            if(leaf.valid() && !e.move && e.archiveDone>0 && e.archiveDone<=4096) {
                lifeway::heardPage(*this,e.reply,e.archiveDone);
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},{{"record","two-reed-dream"},
                    {"words",leaf.name},{"layer",e.archiveDone},{"px",leaf.x},{"py",leaf.y},{"pz",leaf.z},{"day",leaf.day}});
            }
            continue;
        }
        if(e.reply==legacy::LastLightPage) {
            const auto page=legacy::lastLightFromPage(e);
            if(page.valid()) {
                lifeway::heardPage(*this,e.reply,page.x,page.y);
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                {{"record","last-light"},{"words",page.name},{"px",page.x},{"py",page.y},{"pz",page.z},{"day",page.day}});
            }
            continue;
        }
        if(e.reply==wollay::ScarAtlasSheet) {
            if(e.move && m_world.m_client) {
                m_player->m_entityData.position=e.position;m_player->m_entityData.velocity={0,0,0};
                m_player->m_entityData.acceleration={0,0,0};
            }
            continue;
        }
        if(e.reply==wollay::cookorders::MealReply){wollay::cookorders::serveReply(*this,e);continue;}
        if(e.reply==ambush::supply::Reply){supply_view::receive(*this,e);continue;} // patch 733
        if(e.reply==crownshop::View || e.reply==crownshop::Result) {crownshop::receive(*this,e);continue;}
        if(e.reply==country::Rubbing && country::relic(e.move)) {
            const auto words=country::oldWords(e.move);
            std::wstring line=words;
            if(e.depth>=0)line+=L" "+country::author(e.discoveries)+L" first took the marks on day "+std::to_wstring(e.depth+1)+L".";
            if(e.layer>=0) {
                line+=L" Your first rubbing is dated day "+std::to_wstring(e.layer+1)+L".";
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},{{"record","road-rubbing"},
                    {"day",e.layer},{"layer",e.move-country::TollBeam},{"px",int(e.position[0])},
                    {"py",int(e.position[1])},{"pz",int(e.position[2])}});
            }
            if(speakNearby(m_player->m_id,line,true)){m_livingFindAnchor=e.position;m_livingFindAnchor[2]+=1.f;m_livingSpeechAtFind=true;}
            continue;
        }
        if(e.reply==country::Receipt) {
            const std::wstring town=m_world.randomName(unsigned(e.deepest),-1),goods=freight::rawName(e.layer);
            std::wstring line=e.move?L"One mushroom for a sample of "+goods+L". Take it from your side of the table.":
                e.depth<0?L"The shelf is empty. The carrier from "+town+L" brings "+goods+L" along this road.":
                L"The load from "+town+L" arrived on day "+std::to_wstring(e.depth+1)+L". "+
                (e.discoveries?std::to_wstring(e.discoveries)+L" lots of "+goods+L" remain. Lay a mushroom beside the scales for one.":L"The last sample has gone.");
            if(!e.move && e.anchor>=0)line+=L" The road survey returned on day "+std::to_wstring(e.anchor+1)+L". The next load has a spare sample when there is room.";
            if(speakNearby(m_player->m_id,line,true)){m_livingFindAnchor=e.position;m_livingFindAnchor[2]+=1.4f;m_livingSpeechAtFind=true;}
            continue;
        }
        if(e.reply==freight::ShippingReply) {
            auto line=freight::words(m_world,e.move,e.layer,int(e.deepest),e.archiveDone,int(e.depth),int(e.discoveries),int(e.anchor));
            if(!line.empty() && speakNearby(m_player->m_id,line.c_str(),true)) {
                m_livingFindAnchor=e.position;m_livingFindAnchor[2]+=Fixed(1.7f);m_livingSpeechAtFind=true;
            }
            continue;
        }
        if(e.reply==roadstory::BraceReply) {
            const wchar_t *line=nullptr;
            switch(e.move) {
                case roadstory::TakingPost:line=L"Here, by this post. Stand beside me and keep it steady.";break;
                case roadstory::AlreadyHelping:line=L"Come in beside me. Two good taps will do it.";break;
                case roadstory::OccupiedPost:line=L"I've a pair of hands on this one already.";break;
                case roadstory::NoPost:line=L"The posts I can reach are set. Thank you all the same.";break;
                case roadstory::SetPost:line=L"There. Feel how firm that sits? That one's ours.";break;
                case roadstory::LeftPost:line=L"We'll leave that one for another pass.";break;
            }
            auto *worker=m_world.creatureByID(e.anchor);
            if(line && worker && m_world.interactionLine(m_player->sightPosition(),worker->sightPosition(),12.f))
                speakNearby(worker->m_id,line,true);
            continue;
        }
        if(e.reply==raids::TownWord) {
            // 2.2.39 (TownRaids.h): a town the traveler saw raided has mended its fence and raised its
            // ranger's cairn; its word comes by raven, once.
            if(e.anchor<0 || e.anchor>0xffffffffll || (e.move!=0 && e.move!=1))continue;
            const auto from=L"From "+m_world.randomName(unsigned(e.anchor),-1);
            if(e.layer!=raids::ReadWord)ui_feel::raven(from,raids::townWord(e.move==1));
            else if(e.depth>=0 && e.depth<=2147483647 && !m_cameraBookmarkKey.empty()) {
                const auto key=m_cameraBookmarkKey+"/repair-letter/"+std::to_string(int(e.position[0]))+"/"+
                    std::to_string(int(e.position[1]))+"/"+std::to_string(e.anchor)+"/"+std::to_string(e.depth);
                if(ui_feel::addressedRaven(*this,key,from,raids::townWord(e.move==1))) {
                    auto ack=raids::receipt(e);if(wollay::signHomeAction(*this,ack))m_player->m_interactions.push_back(ack);
                }
            }
            continue;
        }
        if(e.reply==wollay::CourtWorksReply) {
            const int craft=int(e.discoveries>>2);
            if(e.move>=0 && e.move<=1 && craft>=wollay::yard::SplitOak && craft<=wollay::yard::FiredGlass &&
               speakNearby(e.deepest,wollay::yard::councilWords(craft,e.discoveries&3),true)) {
                m_livingFindAnchor=e.position;m_livingFindAnchor[2]+=Fixed(1.6f);m_livingSpeechAtFind=true;
            }
            continue;
        }
        if(e.reply==wollay::ReadRoadAccord || e.reply==wollay::GateRoadNews) {
            if(e.move<0 || e.move>1 || e.layer<0 || e.layer>3 || e.discoveries>wollay::CourierMask)continue;
            if(e.reply==wollay::GateRoadNews) {
                speakNearby(e.deepest,wollay::gateWords(e.discoveries,e.layer,e.move==1),true);
            } else if(e.layer&(1<<e.move)) {
                if(speakNearby(e.deepest,wollay::accordWords(e.move),true)) {
                    m_livingFindAnchor=e.position;m_livingFindAnchor[2]+=Fixed(1.6f);
                    m_livingSpeechAtFind=true;
                }
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record","road-charter"},{"layer",e.move},{"day",m_world.m_day},{"px",int(e.position[0])},
                     {"py",int(e.position[1])},{"pz",int(e.position[2])}});
            }
            continue;
        }
        if(e.reply==guild::ArchiveEmpty) {
            speakNearby(m_player->m_id,L"The binding is ready, but nobody has signed a page here yet.",true);continue;
        }
        if(e.reply==guild::AtlasRoute) {
            if(e.deepest<0 || e.deepest>=BlocksPerWorld || e.anchor<0 || e.anchor>=BlocksPerWorld ||
               e.layer<Region::Record::SceneryCity || e.layer>Region::Record::SceneryIsland ||
               e.layer==Region::Record::SceneryPortal || e.move<0 || e.archiveDone< -30000 || e.archiveDone>30000)continue;
            const int sx=int(e.deepest),sy=int(e.anchor);
            if(e.layer==Region::Record::SceneryCity)m_worldMap.revealRumor(sx,sy,e.archiveDone,guild::AtlasTowerMark);
            else m_worldMap.revealSite(sx,sy);
            const int paper=m_audio->soundId("guild-folio.wav");
            if(paper)m_audio->play(paper,.24f*m_options.soundVolume*.01f,0,1.f,false);
            nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                {{"record","survey-route"},{"marks",e.layer},{"layer",int(e.depth)},{"total",e.move},{"route_x",sx},{"route_y",sy},
                 {"px",int(e.position[0])},{"py",int(e.position[1])},{"pz",int(e.position[2])}});
            continue;
        }
        if(e.reply==guild::ArchiveLeaf || e.reply==guild::DispatchLeaf) {
            const auto leaf=legacy::namedPlaceFromPage(e);
            const unsigned kind=e.discoveries&7u, theme=(e.discoveries>>3)&7u, floor=(e.discoveries>>6)&15u;
            if(e.move<0 || e.archiveDone<0 || e.archiveDone>e.move || leaf.day<0 ||
               !std::memchr(leaf.name,0,sizeof(leaf.name)) || leaf.x<0 || leaf.x>=BlocksPerWorld ||
               leaf.y<0 || leaf.y>=BlocksPerWorld || leaf.z< -1000000 || leaf.z>1000000 ||
               e.anchor<0 || (e.discoveries>>16) || (e.archiveDone && (kind<1 || kind>6)) ||
               (!e.archiveDone && kind) || theme>6 || floor>14) continue;
            const auto settlement=e.archiveDone?m_world.randomName(int(unsigned(e.anchor)),-1):std::wstring();
            const int len=settlement.empty()?0:WideCharToMultiByte(CP_UTF8,0,settlement.data(),int(settlement.size()),nullptr,0,nullptr,nullptr);
            std::string town(len,'\0');
            if(len)WideCharToMultiByte(CP_UTF8,0,settlement.data(),int(settlement.size()),town.data(),len,nullptr,nullptr);
            const int paper=m_audio->soundId("guild-folio.wav");
            if(paper) m_audio->play(paper,.24f*m_options.soundVolume*.01f,0,(e.archiveDone&1)?1.f:.92f,false);
            nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                {{"record",e.reply==guild::DispatchLeaf?"guild-raven-fold":"regional-register"},{"words",leaf.name},{"town",town.c_str()},{"layer",e.archiveDone},
                 {"district",int(e.anchor>>32)},{"total",e.move},{"marks",int(e.discoveries)},{"day",leaf.day},{"px",leaf.x},{"py",leaf.y},{"pz",leaf.z}});
            continue;
        }
        auto ink=[](const std::wstring &w) {
            const int len=WideCharToMultiByte(CP_UTF8,0,w.data(),int(w.size()),nullptr,0,nullptr,nullptr);
            std::string value(len,'\0');
            if(len)WideCharToMultiByte(CP_UTF8,0,w.data(),int(w.size()),value.data(),len,nullptr,nullptr);
            return value;
        };
        // 2.2.9: a guild expedition puts its dungeon on the traveler's map (WorldMap::revealSite).
        if (e.reply==guild::Reply+guild::RevealSite) { m_worldMap.revealSite(int(e.position[0]),int(e.position[1])); continue; }
        if (guild_board::receive(*this,e)) continue; // 2.2.8 notice board contents
        if (guild::message(e.reply)) {
            const int words=e.reply-guild::Reply;
            const bool silent=words==guild::CarriedOrder || words==guild::EmptyLine;
            if(words==guild::EmptyLine) {
                if(e.depth>=0 && e.depth<5)
                    nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                        {{"record","hall-vacant"},{"layer",int(e.depth)+1},{"day",m_world.m_day}});
                continue;
            }
            // 2.2.11: while the hall's talk menu is open its answers are written in the menu.
            if(words==guild::ScenarioLine && auction::line(e.move)) auction::voiceReach()=auction::Earshot; // patch 731
            const bool speaking=!silent && (guild_board::menuLine(*this,e) || speakNearby(e.deepest,guild::line(e),true));
            auction::voiceReach()=0.f;
            // 2.2.39: guild word whose speaker is nowhere near (word of a crew or a family reaching the
            // traveler on the road) comes by raven instead of being lost; a rise on the roll is written
            // in runes as the clerk says it.
            if(!silent && !speaking && !m_mapOpen && !m_world.creatureByID(e.deepest) && words!=guild::JournalEntry &&
               words!=guild::JournalEnd && words!=guild::Notice && words!=guild::Standing) {
                const std::wstring post=guild::line(e);
                if(!post.empty())ui_feel::raven(L"From the guild hall",post);
            }
            if(speaking && words==guild::RankUp && e.layer>=1 && e.layer<=5)
                ui_feel::runes(std::wstring(guild::rankName(e.layer-1))+L" rank",L"Your name moves up the guild roll",ui_feel::ToneGuild);
            const bool paid=words==guild::Paid || words==guild::FamilyThanks || words==guild::ReturnedCrew ||
                            (words>=guild::PaidStores && words<=guild::PaidSeat);
            const bool heard=words==guild::Offer && speaking;
            if((heard || silent || words==guild::Taken || words==guild::Working || paid) &&
               e.layer>=guild::Cull && e.layer<=guild::Remedy) {
                int x=int(e.position[0]),y=int(e.position[1]),day=int(e.position[2]);
                if((x==0 || y==0) && !silent) {
                    auto *npc=m_world.creatureByID(e.deepest);
                    if(npc && guild::actor(npc->m_entityData.questZone[2])) {
                        x=npc->m_entityData.questZone[0];y=npc->m_entityData.questZone[1];
                        day=m_world.m_day;
                    }
                }
                if(x>0 && y>0 && x<BlocksPerWorld && y<BlocksPerWorld && day>=0) {
                    std::wstring place;
                    if(auto *record=m_world.getRecord(x/2048,y/2048)) {
                        if(record->kind==Region::Record::SceneryCity)place=m_world.m_speech.regionName(&m_world,record);
                    }
                    auto writing=e;
                    writing.reply=guild::Reply+(heard?guild::Offer:guild::Working);
                    const std::string town=ink(place),line=ink(guild::line(writing));
                    nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                        {{"record",heard?"hall-heard":paid?"hall-returned":"hall-signed"},{"words",line.c_str()},
                         {"town",town.c_str()},{"layer",e.layer},{"day",day},{"px",x},{"py",y},{"marks",int(e.anchor)}});
                }
            }
            if(silent)continue;
            if(words==guild::ReadSurvey && e.move>=1 && e.move<=6) {
                if(speaking) {
                    m_livingFindAnchor=e.position;
                    m_livingFindAnchor[2]+=Fixed(guild::surveyFinds[e.move-1].height*.72f);
                    m_livingSpeechAtFind=true;
                }
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record","survey-reading"},{"words",guild::surveyFinds[e.move-1].note},
                     {"layer",e.archiveDone},{"day",m_world.m_day},{"px",int(e.position[0])},
                     {"py",int(e.position[1])},{"pz",int(e.position[2])}});
            }
            if(speaking && (words==guild::PatientRest || words==guild::PatientKnown || words==guild::PatientRecovered)) {
                const auto *patient=m_world.creatureByID(e.deepest);
                if(patient && guild::actor(patient->m_entityData.questZone[2]) &&
                   (patient->m_entityData.questZone[2]&255)==guild::FamilyPatient) {
                    const auto &body=patient->m_entityData;
                    const std::string name(body.name,strnlen_s(body.name,sizeof(body.name)));
                    const auto &place=body.position;
                    nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                        {{"record","guild-family"},{"words",name.c_str()},{"layer",words==guild::PatientRecovered?2:1},
                         {"rx",body.questZone[0]},{"ry",body.questZone[1]},{"day",m_world.m_day},
                         {"px",int(place[0])},{"py",int(place[1])},{"pz",int(place[2])}});
                }
            }
            if(paid) {
                const auto &p=m_player->m_entityData.position;
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record","guild"},{"layer",e.layer},{"marks",int(e.anchor)},{"deepest",0},
                     {"day",m_world.m_day},{"px",int(p[0])},{"py",int(p[1])},{"pz",int(p[2])}});
            }
            continue;
        }
        if(e.reply==angling::LiveMeasure) {
            const int kind=angling::caughtSpecies(e.layer);
            if(e.discoveries!=traveler::stamp(m_player->m_legacySeal.data()) || !angling::validLength(kind,e.deepest))continue;
            Item fish;fish.category=ItemCategoryMaterial;fish.id=static_cast<unsigned char>(e.layer);
            fish.rarity=static_cast<unsigned char>(angler_book::catchGrade(e.anchor));fish.modifier=unsigned(e.deepest);
            speakNearby(m_player->m_id,m_world.createItemName(fish)+L", "+std::to_wstring(e.deepest)+L" cm. Back into the water.",true);
            continue;
        }
        if (e.reply==angler_book::IndexNotice || e.reply==angler_book::ReleaseIndex) {
            const auto key=angler_book::receiptKey(*m_player,e.depth);
            int cursor=0;
            if (e.discoveries==traveler::stamp(m_player->m_legacySeal.data()) &&
                angler_book::readCursor(m_charactersDatabase,key,cursor))
                angler_book::requestNext(*m_player,e.depth,cursor,e.archiveDone,e.reply==angler_book::ReleaseIndex);
            continue;
        }
        if(e.reply==angler_book::ReleasePage) {
            const auto key=angler_book::receiptKey(*m_player,e.depth);
            int cursor=0;
            if(e.depth<=0 || unsigned(e.move)!=traveler::stamp(m_player->m_legacySeal.data()) ||
               !angler_book::readCursor(m_charactersDatabase,key,cursor) || cursor>=e.archiveDone)continue;
            if(e.discoveries!=unsigned(cursor)+1) {angler_book::requestNext(*m_player,e.depth,cursor,e.archiveDone,true);continue;}
            if(!angling::validLength(angling::caughtSpecies(e.layer),e.deepest) || !nova::active(nova::FieldRecord))continue;
            const double ink=nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                {{"record","released-fish"},{"species",e.layer},{"length",int(e.deepest)},{"marks",int(angling::releaseMark(angling::caughtSpecies(e.layer)))},{"grade",angler_book::catchGrade(e.anchor)},
                 {"day",int(e.anchor)},{"px",int(e.position[0])},{"py",int(e.position[1])},{"pz",int(e.position[2])}});
            if(ink<.5)continue;
            const int next=cursor+1;
            if(m_charactersDatabase.write(key,reinterpret_cast<const char*>(&next),sizeof(next)))
                angler_book::requestNext(*m_player,e.depth,next,e.archiveDone,true);
            continue;
        }
        if (e.reply==angling::CatchReceipt) {
            town_work::Measure page(town_work::CatchPage,m_player->m_id);
            const bool dated=e.depth>0;
            const auto key=angler_book::receiptKey(*m_player,e.depth);
            int cursor=0;
            if (dated) {
                if (unsigned(e.move)!=traveler::stamp(m_player->m_legacySeal.data()) ||
                    !angler_book::readCursor(m_charactersDatabase,key,cursor)) continue;
                if (cursor >= e.archiveDone || e.discoveries != unsigned(cursor)+1) {
                    angler_book::requestNext(*m_player,e.depth,cursor,e.archiveDone);
                    continue;
                }
            }
            const int kind=angling::caughtSpecies(e.layer);
            if (!angling::validLength(kind,e.deepest) || !m_player->m_playerData) continue;
            const int cm=static_cast<int>(e.deepest);
            playtest::inventoryEvent(*this,"landed-fish",ItemCategoryMaterial,e.layer,unsigned(cm),0,false);
            Item recipe; recipe.category=ItemCategoryConsumable;
            recipe.id=static_cast<unsigned char>(angling::FirstDish+kind);
            if (!m_player->knowsFormula(recipe)) {
                m_player->m_playerData->knownFormulas.push_back(recipe);
                recipe_lore::markFresh(recipe);
                m_player->m_catchSavePending=true;
            }
            auto &records=m_player->m_playerData->bestFish;
            if (cm>records[kind]) {
                const int experience=angling::recordSpecimen(records,kind,cm);
                if (experience) {
                    m_player->m_entityData.xp+=kill_xp::scaled(float(experience)); // 2.2.20: the world's difficulty
                    m_player->applyLevelUps(&m_world);
                }
                m_player->m_catchSavePending=true;
            }
            if (nova::active(nova::FieldRecord)) {
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record","catch"},{"species",e.layer},{"length",static_cast<int>(e.deepest)},{"grade",angler_book::catchGrade(e.anchor)},
                     {"day",static_cast<int>(e.anchor)},{"px",int(e.position[0])},
                     {"py",int(e.position[1])},{"pz",int(e.position[2])}});
            }
            if (dated) {
                BytesIO read;
                const int next=cursor+1;
                read.write(&next,sizeof(next));
                auto &life=m_player->m_playerData->lifeways;
                const unsigned previous=life.fish;
                if(life.fish!=(std::numeric_limits<unsigned>::max)()) ++life.fish;
                const bool saved=persistCharacter(m_selectedCharacter,m_player,false,key,&read);
                if(!saved) life.fish=previous;
                if (saved) {
                    m_player->m_catchSavePending=false;
                    angler_book::requestNext(*m_player,e.depth,next,e.archiveDone);
                }
            } else if (m_player->m_catchSavePending) {
                m_player->m_catchSavePending=!persistCharacter(m_selectedCharacter,m_player,false);
            }
            continue;
        }
        if (e.move && m_world.m_client) {
            m_player->m_entityData.position=e.position;
            m_player->m_entityData.velocity={0,0,0}; m_player->m_entityData.acceleration={0,0,0};
        }
        if(wollay::campNotice(e.reply)) {
            if(e.reply==wollay::CampSupper) {
                // 2.2.39: a supper shared from the kettle comforts a fireside rest like one's own.
                if(campfire::rest().since) {
                    Item dish; dish.category=ItemCategoryConsumable; dish.id=static_cast<unsigned char>(e.layer);
                    campfire::rest().meal|=campfire::flavorOf(dish);
                }
                if(!wollay::recordCompanionMeal(m_world,*m_player,e.depth,int(e.deepest),e.layer,e.position,int(e.anchor)))
                    m_serverUpdates.scarPassages.push_back(e);
                continue;
            }
            if(e.reply==wollay::CampLift) {
                if(m_world.m_client)wollay::launchFromRack(*m_player);
            } else if(e.reply!=wollay::CampCleared)speakNearby(m_player->m_id,wollay::campNoticeLine(e.reply,e.layer),true);
            continue;
        }
        // These records arrive through the same owner-checked passage as the actual interaction.
        // Snapshot the position before a later interaction or a streamed zone can replace it.
        if (nova::active(nova::FieldRecord)) {
            const char *kind=nullptr;
            if (e.reply==voices::ReplyBase+voices::History) kind="inscription";
            else if (e.reply==voices::ReplyBase+voices::Prayer) kind="crown";
            else if (e.reply==voices::ReplyBase+voices::Chamber) kind="fold";
            else if (!voices::answered(e.reply)) {
                using R=wollay::ScarReply;
                switch (static_cast<R>(e.reply)) {
                case R::Descent: case R::Ledger: case R::Anchor: kind="depth"; break;
                case R::Secret: kind="secret"; break;
                case R::Finished: kind="archive"; break;
                default: break;
                }
            }
            if (kind) {
                const bool secret=e.reply==int(wollay::ScarReply::Secret);
                const bool reached=e.reply==int(wollay::ScarReply::Descent) && e.depth>0 && e.depth==e.deepest;
                const std::string clue=secret?ink(wollay::scarMessage(wollay::ScarReply::Secret,e.depth,e.deepest,e.anchor,
                    e.discoveries,e.layer,e.archiveDone!=0)):std::string();
                const auto &p=m_player->m_entityData.position;
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record",kind},{"layer",e.layer},{"marks",static_cast<int>(e.discoveries)},
                     {"landing",static_cast<long long>(e.depth)},{"reached",int(reached)},{"words",clue.c_str()},
                     {"deepest",static_cast<long long>(e.deepest)},{"day",m_world.m_day},
                     {"abyss",int(wollay::abyss::world(m_world))}, // 2.2.39: the Abyss's layer pages (chronicle.lua)
                     {"px",int(p[0])},{"py",int(p[1])},{"pz",int(p[2])}});
            }
        }
        if(e.reply==legends::MoonwakePage || e.reply==legends::WhaleRestPage) {
            if(e.archiveDone>=0 && e.layer>=0 && e.layer<4 && e.discoveries==traveler::stamp(m_player->m_legacySeal.data()) && nova::active(nova::FieldRecord))
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record",e.reply==legends::MoonwakePage?"moonwake-flight":"moonwake-rest"},{"flightday",e.depth},{"day",e.archiveDone},{"layer",e.layer},{"px",int(e.position[0])},{"py",int(e.position[1])},{"pz",int(e.position[2])}});
            continue;
        }
        if(e.reply==hill::HeartHeard) {
            if(e.archiveDone>=0 && e.discoveries==traveler::stamp(m_player->m_legacySeal.data())) {
                heardKeystone()=e.position;
                speakNearby(m_player->m_id,L"Two beats. A pause. Something enormous is sleeping under this grass.",true);
                if(nova::active(nova::FieldRecord))nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record","hill-heartbeat"},{"day",e.archiveDone},{"px",int(e.position[0])},{"py",int(e.position[1])},{"pz",int(e.position[2])}});
            }
            continue;
        }
        if(e.reply==hill::ShellHeard) {
            if(e.archiveDone>=0 && e.discoveries==traveler::stamp(m_player->m_legacySeal.data()) && nova::active(nova::FieldRecord))
                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record","hill-tide-shell"},{"day",e.archiveDone},{"hx",int(e.depth)},{"hy",int(e.deepest)},
                     {"px",int(e.position[0])},{"py",int(e.position[1])},{"pz",int(e.position[2])}});
            continue;
        }
        if(hill::shell(e.reply)) {
            speakNearby(m_player->m_id,(e.reply&1)?
                L"Three chambers answer, one after another. The last is almost too faint to hear.":
                L"A tide-shell. Sand still fills the smallest chamber. There was a sea here before the hill.",true);
            continue;
        }
        if(e.reply==reedwake::Page){reedwake::reply(*this,e);continue;}
        if(choir::notice(e.reply)){choir::receive(*this,e);continue;} // patch 726
        if (local::reply(e.reply)) {
            m_world.m_alderJournal={m_player->m_id,m_world.getSeed(),int(e.discoveries),traveler::stamp(m_player->m_legacySeal.data())};
            const auto *speaker=m_world.creatureByID(e.deepest);
            std::wstring reply=local::line(e.reply);
            if (e.reply==local::ReplyBase+local::OutOfSeason) {
                const auto fair=local::invitation(m_world,speaker?*speaker:*m_player,true);
                if (!fair.empty())reply=fair;
            }
            speakNearby(speaker?e.deepest:m_player->m_id,reply,true);
            continue;
        }
        if (voices::answered(e.reply)) {
            voices::remember(e.reply,int(e.anchor),e.discoveries);
            speakNearby(m_player->m_id,voices::describe(e.reply,e.layer,e.discoveries,int(e.anchor)),true);
            continue;
        }
        speakNearby(m_player->m_id,wollay::scarMessage(static_cast<wollay::ScarReply>(e.reply),e.depth,
                    e.deepest,e.anchor,e.discoveries,e.layer,e.archiveDone!=0),true);
    }

    if (gainedLand) saveCharacter(m_selectedCharacter, m_player);

    // A snapshot of a completed mission carries no actor. Its map record is
    // already current. Play the completion sound at the creature only for the
    // actual finishing blow witnessed in this loaded scene.
    for (const auto &event : updates.missions) {
        if (event.mission.progress != MissionCompleted || !event.creatureId)
            continue;
        if (Creature *target = m_world.creatureByID(event.creatureId))
            playSound(SoundMissionComplete, target->m_entityData.position, 1.0f, 1.0f);
    }

    NOVA_SPAN_END(UpdReceived);
    NOVA_SPAN(UpdHud);
    // The dialogs' reading clocks run; the objective list is rebuilt below.
    for (std::vector<SpeechWidget *>::iterator it = m_speechWidgets.begin(); it != m_speechWidgets.end(); it++)
        (*it)->m_readTime += milliseconds;
    m_objectiveWidget->unused160.clear();
    m_dialogWidget->m_readTime += milliseconds;

    // The living creatures within 60 blocks of the player, nearest first (their life bars and names
    // are drawn below).
    std::vector<NearbyCreature> nearby;
    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin(); it != m_world.m_creatures.end();
         it++) {
        Creature *&creature = it->second;
        if (creature && (creature->m_entityData.hp > 0.0f || legacy::phase(*creature)==legacy::Wounded ||
                         downed::isDowned(*creature))) {
            float distanceSquared =
                plasma::Vector<3, float>(creature->m_drawnPosition - m_player->m_entityData.position).squaredLength();
            if (distanceSquared <= 3600.0f) {
                NearbyCreature entry;
                entry.creature = creature;
                entry.distanceSquared = distanceSquared;
                entry.labelShown = false;
                nearby.push_back(entry);
            }
        }
    }
    std::sort(nearby.begin(), nearby.end(), NearbyCreature::Nearer());
    // The camera's forward direction: the cursor ray of the picking.
    plasma::Vector<3, float> cursorRay = m_cameraMatrix.transformDirection(plasma::Vector<3, float>(0.0f, 0.0f, 1.0f));
    cursorRay.normalize();
    m_questTag->setVisible(false);

    // The experience bar: "xp/next" and the fill.
    if (m_experienceBar) {
        std::wstringstream text;
        text << m_player->m_entityData.xp << L"/" << m_player->maxExperience();
        m_experienceBar->setText(L"text", text.str(), true);
        text.str(L"");
        plasma::Transformation *transformation = m_experienceBar->transformation();
        transformation->m_translation = plasma::Vector<2, float>(100.0f, 75.0f) - transformation->m_pivot.value();
        m_experienceBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_experienceBarFill->transformation()->m_deformation.value().identity();
        float fill = (float)m_player->m_entityData.xp / (float)m_player->maxExperience() > 1.0f
                         ? 1.0f
                         : (float)m_player->m_entityData.xp / (float)m_player->maxExperience();
        m_experienceBarFill->transformation()->m_deformation.value().scale(fill, 1.0f, 1.0f);
        m_experienceBarFill->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }

    // The mana cubes: one lit per cube towards the next skill point (all four while the bar plays its
    // Animation).
    if (m_manaCubeBar) {
        plasma::Transformation *transformation = m_manaCubeBar->transformation();
        transformation->m_translation = plasma::Vector<2, float>(100.0f, 130.0f) - transformation->m_pivot.value();
        m_manaCubeBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        int lit = m_player->m_entityData.manaCubeCount % 4;
        if (m_manaCubeBar->isPlaying())
            lit = 4;
        for (std::list<plasma::Node *>::iterator it = m_manaCubeBar->m_children.begin();
             it != m_manaCubeBar->m_children.end(); it++) {
            (*it)->setVisible(lit > 0);
            lit--;
        }
    }

    // The player's life bar: "hp/max", the name, the level and class, and the fill.
    if (m_lifeBar) {
        std::wstringstream text;
        text << (int)m_player->m_entityData.hp << L"/" << (int)m_player->maxHP();
        m_lifeBar->setText(L"text", text.str(), true);
        plasma::Transformation *transformation = m_lifeBar->transformation();
        transformation->m_translation = plasma::Vector<2, float>(100.0f, 30.0f) - transformation->m_pivot.value();
        m_lifeBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_lifeBar->setText(L"info", widenString(std::string(m_player->m_entityData.name)), true);
        text.str(L"");
        text << L"LVL " << m_player->m_entityData.level;
        switch (m_player->m_entityData.classType) {
        case ClassWarrior:
            text << " Warrior";
            break;
        case ClassRanger:
            text << " Ranger";
            break;
        case ClassMage:
            text << " Mage";
            break;
        case ClassRunekeeper:
            text << " Runekeeper";
            break;
        case ClassRogue:
            text << " Rogue";
            break;
        }
        m_lifeBar->setText(L"class", text.str(), true);
        m_lifeBarFill->transformation()->m_deformation.value().identity();
        m_lifeBarFill->transformation()->m_deformation.value().scale(m_player->m_entityData.hp / m_player->maxHP(),
                                                                     1.0f, 1.0f);
        m_lifeBarFill->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }

    // The companion's bars: life (name, level and race), its experience, and the riding stamina in
    // five segments.
    Creature *companion = m_world.creatureByID(m_player->m_companionId);
    if (companion) {
        const auto pet=compass::petSeat(m_windowWidth);
        m_companionLifeBar->setVisible(true);
        m_companionExperienceBar->setVisible(true);
        m_ridingBar->setVisible(true);
        std::wstringstream text;
        text << (int)companion->m_entityData.hp << L"/" << (int)companion->maxHP();
        m_companionLifeBar->setText(L"text", text.str(), true);
        plasma::Transformation *transformation = m_companionLifeBar->transformation();
        transformation->m_translation = plasma::Vector<2, float>(float(pet.x+40),float(pet.y-17)) - transformation->m_pivot.value();
        m_companionLifeBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_companionLifeBar->setText(L"info", widenString(std::string(companion->m_entityData.name)), true);
        text.str(L"");
        const auto form=wollay::companionForm(m_world,*companion);
        text << L"LVL " << companion->m_entityData.level << L" ";
        // 2.2.39: a settled trail pet shows its variant (Cinder Wolf); a bonded slime its form.
        if (form!=wollay::SlimeForm::Young) {
            text << wollay::bondedName(form,wollay::slimeRace(companion->m_entityData.race),m_world.speciesName(companion->m_entityData.race));
        } else text << m_world.speciesName(companion->m_entityData.race);
        m_companionLifeBar->setText(L"class", text.str(), true);
        m_companionLifeBarFill->transformation()->m_deformation.value().identity();
        m_companionLifeBarFill->transformation()->m_deformation.value().scale(
            companion->m_entityData.hp / companion->maxHP(), 1.0f, 1.0f);
        m_companionLifeBarFill->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        text.str(L"");
        text << companion->m_entityData.xp << L"/" << companion->maxExperience();
        m_companionExperienceBar->setText(L"text", text.str(), true);
        transformation = m_companionExperienceBar->transformation();
        transformation->m_translation = plasma::Vector<2, float>(float(pet.x+40),float(pet.y+23)) - transformation->m_pivot.value();
        m_companionExperienceBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_companionExperienceBarFill->transformation()->m_deformation.value().identity();
        float fill = (float)companion->m_entityData.xp / (float)companion->maxExperience() > 1.0f
                         ? 1.0f
                         : (float)companion->m_entityData.xp / (float)companion->maxExperience();
        m_companionExperienceBarFill->transformation()->m_deformation.value().scale(fill, 1.0f, 1.0f);
        m_companionExperienceBarFill->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        transformation = m_ridingBar->transformation();
        transformation->m_translation = plasma::Vector<2, float>(float(pet.x+40),float(pet.y+60)) - transformation->m_pivot.value();
        m_ridingBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        int segments = std::min((int)(m_player->m_ridingStamina * 5.0f + 0.9999f), 5);
        for (std::list<plasma::Node *>::iterator it = m_ridingBar->m_children.begin();
             it != m_ridingBar->m_children.end(); it++) {
            (*it)->setVisible(segments > 0);
            segments--;
        }
    } else {
        m_companionLifeBar->setVisible(false);
        m_companionExperienceBar->setVisible(false);
        m_ridingBar->setVisible(false);
    }

    // The party's life bars: the other players, from 310 pixels down.
    for (std::vector<plasma::Node *>::iterator it = m_partyLifeBars.begin(); it != m_partyLifeBars.end(); it++)
        (*it)->setVisible(false);
    int partyIndex = 0;
    for(auto &entry:party_roster::layout(m_world,m_player,m_windowWidth,m_windowHeight)) {
        if(partyIndex>=int(m_partyLifeBars.size()))break;
        auto *member=entry.actor;
        const auto seat=entry.seat;
        const int partyBarX=seat.x+int(40*seat.scale);
        std::wstringstream text;
        text << (int)member->m_entityData.hp << L"/" << (int)member->maxHP();
        m_partyLifeBars[partyIndex]->setVisible(true);
        m_partyLifeBars[partyIndex]->setText(L"text", text.str(), true);
        text.str(L"");
        text << widenString(std::string(member->m_entityData.name));
        m_partyLifeBars[partyIndex]->setText(L"info", text.str(), true);
        text.str(L"");
        text << L"LVL " << member->m_entityData.level;
        switch (member->m_entityData.classType) {
        case ClassWarrior:
            text << " Warrior";
            break;
        case ClassRanger:
            text << " Ranger";
            break;
        case ClassMage:
            text << " Mage";
            break;
        case ClassRunekeeper:
            text << " Runekeeper";
            break;
        case ClassRogue:
            text << " Rogue";
            break;
        }
        m_partyLifeBars[partyIndex]->setText(L"class", text.str(), true);
        plasma::Transformation *transformation = m_partyLifeBars[partyIndex]->transformation();
        transformation->m_deformation.value().identity();
        transformation->m_deformation.value().scale(seat.scale,seat.scale,1.f);
        transformation->m_translation =
            plasma::Vector<2, float>((float)partyBarX, float(seat.y-15*seat.scale)) - transformation->m_pivot.value();
        m_partyLifeBars[partyIndex]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_partyLifeBarFills[partyIndex]->transformation()->m_deformation.value().identity();
        m_partyLifeBarFills[partyIndex]->transformation()->m_deformation.value().scale(
            member->m_entityData.hp / member->maxHP(), 1.0f, 1.0f);
        m_partyLifeBarFills[partyIndex]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        partyIndex++;
    }

    m_itemOpenGlint=(std::max)(0,m_itemOpenGlint-milliseconds);
    if(m_world.m_hasMarketWard && !m_startScreen->isVisible()) {
        const float health=m_player->m_entityData.hp/(std::max)(1.f,m_player->maxHP());
        // 2.2.222: the low-life heartbeat is ui_feel's alone (NovaUiFeel.inl); this one-shot beat played
        // over it out of step. The flag still tints the traveler (GameControllerRender.cpp).
        if(health>0 && health<.18f && !m_travelHeartLow) m_travelHeartLow=true;
        if(health>.32f || health<=0) m_travelHeartLow=false;
    }
    // The quick item: the selected usable item's count on the last ability button and its sprite; Q
    // uses it (sound 50 when its level is above the player's). Without usable items the ring menu
    // closes.
    if (m_ringMenuOpen && belt::find(m_player->m_inventory,m_player->m_entityData.level,Item{})[0]<0)
        m_ringMenuOpen = false;
    bool cursorShown = isCursorVisible();
    const bool acceptsArt=!cursorShown && !m_startScreen->isVisible() && m_world.m_hasMarketWard;
    // The special-item key (SpecialItemUse.inl): rod and boat lines, glider and net, and the
    // cliff hook or votive wing, whose aerial art is the Shift form of the weapon art.
    const gear::UseFrame specialUse=gear::specialItemUse(*this,milliseconds,cursorShown,cursorRay);
    auto &ropeState=m_player->m_journey;
    const bool attached=ropeState.hookViewMs>0;
    const bool secondPress=attached && specialUse.art && !m_journeyPressed;
    hook_swing::releasedMs=(std::max)(0,hook_swing::releasedMs-milliseconds);
    hook_swing::winding=attached && acceptsArt && m_inputs[InputKeySpace];
    if(!attached)hook_swing::rope={};
    const auto &rider=m_player->m_entityData;
    if(attached && (secondPress || rider.hp<=0 || rider.stunTime>0 || rider.rollTime>0 ||
       rider.equipment.special.category!=ItemCategorySpecial || rider.equipment.special.id!=journey::Hook ||
       (acceptsArt && (controls::dashHeld() || m_inputs[InputMouseLeft] || m_inputs[InputMouseRight] ||
        m_inputs[InputMouseMiddle] || m_inputs[InputKey1] ||
        m_inputs[InputKey2] || m_inputs[InputKey3] || m_inputs[InputKey4] || controls::journeyHeld())))) {
        Interaction drop;
        drop.type=InteractionJourneyArt;
        drop.pickupKey=journey::Cancel|hook_swing::Detach;
        m_player->m_interactions.push_back(drop);
        ropeState.hookViewMs=0;
        if(ropeState.pose==journey::Grapple)ropeState.poseMs=0;
        hook_swing::rope={};
        hook_swing::releasedMs=cliff_hook::Rest;
    }
    static bool waitForToolUp=false;
    if(!specialUse.art)waitForToolUp=false;
    else if(secondPress || (attached && !ropeState.hookViewMs))waitForToolUp=true;
    const bool artWanted=acceptsArt && (controls::journeyHeld() || (specialUse.art && !waitForToolUp));
    // 2.2.39 (charge attacks, WollayJourneyRules.h costOf): a grounded charge this traveler cannot pay for
    // (stamina; mana too for the bow's comet and the mage's orb) does not begin. A low, quiet swish says so,
    // once for the press; letting go and pressing again tries again.
    static bool artRefused=false;
    if(!artWanted) artRefused=false;
    else if(!m_journeyPressed && !artRefused && !specialUse.art && !m_inputs[InputKeyShift] &&
            !m_inputs[InputKeyControl] && !combat_moves::airborne(*m_player)) {
        const auto &me=m_player->m_entityData;
        const auto cost=journey::costOf(journey::equippedArt(me.classType,me.equipment.weaponRight,me.equipment.weaponLeft));
        if(m_player->m_stamina+.02f<cost.stamina || me.mp+.001f<cost.mana) {
            artRefused=true;
            playSound(SoundSwingSlow2,me.position,.35f,.6f);
        }
    }
    const bool artPressed=artWanted && !artRefused;
    if(artPressed!=m_journeyPressed) {
        Interaction action;
        action.type=InteractionJourneyArt;
        action.pickupKey=artPressed?journey::Begin:(acceptsArt && !specialUse.artLanded?journey::Release:journey::Cancel);
        if(m_inputs[InputKeyShift] || specialUse.art) action.pickupKey|=4;
        if(m_inputs[InputKeyControl] && !specialUse.art) action.pickupKey|=8;
        // 2.2.39: this jump's air dash already went to the Shift dash (AirArts.inl).
        if(combat_moves::airborne(*m_player) && m_player->m_moves.airDashUsed) action.pickupKey|=journey::SpentDashBit;
        const auto &tool=m_player->m_entityData.equipment.special;
        const bool grappling=specialUse.art && tool.category==ItemCategorySpecial && tool.id==journey::Hook;
        const auto ray=grappling?cliff_hook::sightAim(m_world,*m_player,m_cameraPosition,cursorRay):cursorRay;
        action.position=plasma::Vector<3,int>(ray*1000.f);
        m_player->m_interactions.push_back(action);
        m_journeyPressed=artPressed;
    }
    const bool quickPressed=m_inputs[InputKeyQ] && !m_quickWasDown;
    m_quickWasDown=m_inputs[InputKeyQ];
    m_quickItemWidget->m_sprite=nullptr;
    m_quickItemWidget->m_item=nullptr;
    std::wstring quickQuantity=L" ";
    // 2.2.222: the belt slot keeps its picture and count while a menu is open (it blanked with the bag,
    // the map or any card); only Q waits for the pointer to hide.
    if(m_player->m_playerData) {
        auto &bag=m_player->m_inventory;
        auto &choice=m_player->m_playerData->quickChoice;
        int count=0;
        auto slot=belt::find(bag,m_player->m_entityData.level,choice,&count);
        // 2.2.222g (the player: "i accidentally press the button twice and waste a potion"): while the
        // traveler is still drinking or eating, another press of the key spends nothing.
        const bool consuming=m_player->m_entityData.currentAbility==AbilityDrink ||
                             m_player->m_entityData.currentAbility==AbilityEat;
        if(quickPressed && !cursorShown && !m_ringMenuOpen && !consuming) {
            if(slot[0]>=0) {
                auto &stack=bag.m_inventoryTabs[slot[0]][slot[1]];
                choice=stack.item;
                useItem(&stack);
                // Mod callbacks may grow, remove or reorder inventory stacks.
                slot=belt::find(bag,m_player->m_entityData.level,choice,&count);
            } else if(choice.category==ItemCategoryConsumable)
                playSound(SoundMenuClose2,m_cameraPosition,.25f,.8f);
        }
        if(slot[0]>=0 || choice.category==ItemCategoryConsumable) {
            if(slot[0]>=0) {
                const auto &stack=bag.m_inventoryTabs[slot[0]][slot[1]];
                m_quickDisplay=stack.item;
            } else m_quickDisplay=choice;
            m_quickItemWidget->m_item=&m_quickDisplay;
            quickQuantity=std::to_wstring(count);
        }
    }
    m_abilityButtons.back()->setText(L"count",quickQuantity,true);

    // The ability buttons' frames light red while their input is held (and the pointer hidden).
    plasma::Vector<4, float> held(1.0f, 0.0f, 0.2f, 1.0f);
    plasma::Vector<4, float> idle(1.0f, 1.0f, 1.0f, 1.0f);
    m_abilityButtons[AbilityBarMouseLeft]->findNode(L"frame")->display()->setFillColor(
        !cursorShown && m_inputs[InputMouseLeft] ? plasma::Vector<4, float>(1.0f, 0.0f, 0.2f, 1.0f)
                                                 : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_abilityButtons[AbilityBarMouseRight]->findNode(L"frame")->display()->setFillColor(
        !cursorShown && m_inputs[InputMouseRight] ? plasma::Vector<4, float>(1.0f, 0.0f, 0.2f, 1.0f)
                                                  : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_abilityButtons[AbilityBarKey1]->findNode(L"frame")->display()->setFillColor(
        !cursorShown && m_inputs[InputKey1] ? plasma::Vector<4, float>(1.0f, 0.0f, 0.2f, 1.0f)
                                            : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_abilityButtons[AbilityBarKey2]->findNode(L"frame")->display()->setFillColor(
        !cursorShown && m_inputs[InputKey2] ? plasma::Vector<4, float>(1.0f, 0.0f, 0.2f, 1.0f)
                                            : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_abilityButtons[AbilityBarKey3]->findNode(L"frame")->display()->setFillColor(
        !cursorShown && m_inputs[InputKey3] ? plasma::Vector<4, float>(1.0f, 0.0f, 0.2f, 1.0f)
                                            : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_abilityButtons[AbilityBarKey4]->findNode(L"frame")->display()->setFillColor(
        !cursorShown && m_inputs[InputKey4] ? plasma::Vector<4, float>(1.0f, 0.0f, 0.2f, 1.0f)
                                            : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_abilityButtons.back()->findNode(L"frame")->display()->setFillColor(
        !cursorShown && m_inputs[InputKeyQ] ? plasma::Vector<4, float>(1.0f, 0.0f, 0.2f, 1.0f)
                                            : plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));

    // The ring menu's selector 200 pixels above the centre.
    if (m_selector) {
        plasma::Transformation *transformation = m_selector->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight / 2 - 200)) -
            transformation->m_pivot.value();
        m_selector->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_selector->setVisible(m_ringMenuOpen);
    }

    // The crosshair at the centre while the pointer is hidden; the zoom crosshair while aiming (toggle
    // 0x400).
    if (m_crosshair) {
        // 2.2.16: hidden by Alpha's Shift walk only (the dash moved onto Shift in 2.2.15, but the
        // crosshair still went away whenever Shift was held).
        m_crosshair->setVisible(!isCursorVisible() && !(m_player->m_entityData.binaryToggles.sneaking) &&
                                !(m_inputs[InputKeyShift] && controls::binding("dash") != VK_SHIFT));
        plasma::Transformation *transformation = m_crosshair->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight / 2)) -
            transformation->m_pivot.value();
        m_crosshair->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    if (m_zoomCrosshair) {
        m_zoomCrosshair->setVisible(!isCursorVisible() && (m_player->m_entityData.binaryToggles.sneaking));
        plasma::Transformation *transformation = m_zoomCrosshair->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight / 2)) -
            transformation->m_pivot.value();
        m_zoomCrosshair->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }

    // The mana bar ("mp/100") with the charge, right of the centre at the bottom.
    if (m_manaBar) {
        std::wstringstream text;
        text << (int)(m_player->m_entityData.mp * 100.0f + 0.5f) << L"/100";
        m_manaBar->setText(L"text", text.str(), true);
        plasma::Transformation *transformation = m_manaBar->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth / 2 + 8), (float)(m_windowHeight - 90)) -
            transformation->m_pivot.value();
        m_manaBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_manaBarFill->transformation()->m_deformation.value().identity();
        m_manaBarFill->transformation()->m_deformation.value().scale(m_player->m_entityData.mp, 1.0f, 1.0f);
        m_manaBarFill->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_chargeBar->transformation()->m_deformation.value().identity();
        m_chargeBar->transformation()->m_deformation.value().scale(m_player->m_entityData.charge, 1.0f, 1.0f);
        m_chargeBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }

    // The hit point bar, left of the centre.
    if (m_hpBar) {
        std::wstringstream text;
        text << (int)m_player->m_entityData.hp << L"/" << (int)m_player->maxHP();
        m_hpBar->setText(L"text", text.str(), true);
        plasma::Transformation *transformation = m_hpBar->transformation();
        transformation->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth / 2 - 163), (float)(m_windowHeight - 90)) -
            transformation->m_pivot.value();
        m_hpBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_hpBarFill->transformation()->m_deformation.value().identity();
        m_hpBarFill->transformation()->m_deformation.value().scale(m_player->m_entityData.hp / m_player->maxHP(), 1.0f,
                                                                   1.0f);
        m_hpBarFill->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }

    // The stamina bar while stamina is below full.
    if (m_staminaBar) {
        if (m_player->m_stamina < 1.0f) {
            m_staminaBar->setVisible(true);
            plasma::Transformation *transformation = m_staminaBar->transformation();
            transformation->m_translation =
                plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight - 115)) -
                transformation->m_pivot.value();
            m_staminaBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
            m_staminaBarFill->transformation()->m_deformation.value().identity();
            m_staminaBarFill->transformation()->m_deformation.value().scale(m_player->m_stamina, 1.0f, 1.0f);
            m_staminaBarFill->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        } else {
            m_staminaBar->setVisible(false);
        }
    }

    // The cast bar: stealth (for non-casters), the block power while blocking or recovering, or the
    // anticipation of a named spell. It hides when there is nothing to show.
    if (m_castBar) {
        Creature::EntityData &caster = m_player->m_entityData;
        bool hidden = false;
        const bool artBar = hasArtCastBar(caster.currentAbility) && caster.timeSinceAbility >= 0 &&
            caster.timeSinceAbility < m_player->anticipationTime() + m_player->strikeTime();
        if (!artBar && !(caster.blockPower < 1.0f)) {
            unsigned char ability = caster.currentAbility;
            bool spell =
                ability == AbilityTeleportToCity || ability == AbilityFireSalvo || ability == AbilityWaterSalvo ||
                ability == AbilityWandFirebolt || ability == AbilityFirebolt || ability == AbilityBraceletFirebolt ||
                ability == AbilityFireball || ability == AbilityFireRay || ability == AbilityFireBeam ||
                ability == AbilityExplosion || ability == AbilityLava || ability == AbilitySummon ||
                ability == AbilityWandWaterDrop || ability == AbilityWaterDrop || ability == AbilityBraceletWaterDrop ||
                ability == AbilityWaterSplash || ability == AbilityFireSwirl || ability == AbilityFireVortex ||
                ability == AbilityWaterSwirl || ability == AbilityWaterVortex || ability == AbilityHealingStream ||
                ability == AbilityFireExplosion || ability == AbilityTeleport;
            if ((!spell || m_player->m_entityData.timeSinceAbility > m_player->anticipationTime()) &&
                !(m_player->m_stealth > 0.0f) && !(m_player->m_moves.keySneak && combat_moves::sneaking(*m_player)) &&
                (!m_player->isBlocking() || m_player->m_entityData.blockPower == 0.0f)) {
                m_castBar->setVisible(false);
                hidden = true;
            }
        }
        if (!hidden) {
            m_castBar->setVisible(true);
            plasma::Transformation *transformation = m_castBar->transformation();
            transformation->m_translation =
                plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight - 150)) -
                transformation->m_pivot.value();
            m_castBar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
            m_castBarFill->transformation()->m_deformation.value().identity();
            // Stealth first; only without it the cast or the block power.
            if (artBar) {
                float progress = (float)caster.timeSinceAbility / (m_player->anticipationTime() + m_player->strikeTime());
                m_castBarFill->transformation()->m_deformation.value().scale(1.0f - progress, 1.0f, 1.0f);
                m_castBar->setText(L"name", artName(caster.currentAbility), true);
            } else if (m_player->m_moves.keySneak && combat_moves::sneaking(*m_player)) {
                m_castBarFill->transformation()->m_deformation.value().scale(m_player->m_stealth, 1.f, 1.f);
                m_castBar->setText(L"name", combat_moves::crawling(*m_player) ? L"Crawling" : L"Sneaking", true);
            } else if (!m_player->isCaster() && m_player->m_stealth > 0.0f) {
                m_castBarFill->transformation()->m_deformation.value().scale(m_player->m_stealth, 1.0f, 1.0f);
                m_castBar->setText(L"name", L"Stealth", true);
            } else if (!m_player->isBlocking() && !(1.0f > m_player->m_entityData.blockPower)) {
                m_castBarFill->transformation()->m_deformation.value().scale(
                    (float)m_player->m_entityData.timeSinceAbility / (float)m_player->anticipationTime(), 1.0f, 1.0f);
                switch (m_player->m_entityData.currentAbility) {
                case AbilityFireSwirl:
                    m_castBar->setText(L"name", L"Fire Swirl", true);
                    break;
                case AbilityFireVortex:
                    m_castBar->setText(L"name", L"Fire Vortex", true);
                    break;
                case AbilityWaterSwirl:
                    m_castBar->setText(L"name", L"Water Swirl", true);
                    break;
                case AbilityWaterVortex:
                    m_castBar->setText(L"name", L"Water Vortex", true);
                    break;
                case AbilityHealingStream:
                    m_castBar->setText(L"name", L"Healing Stream", true);
                    break;
                case AbilityFireball:
                    m_castBar->setText(L"name", L"Fireball", true);
                    break;
                case AbilityWandFirebolt:
                case AbilityFirebolt:
                case AbilityBraceletFirebolt:
                    m_castBar->setText(L"name", L"Firebolt", true);
                    break;
                case AbilityWaterDrop:
                case AbilityBraceletWaterDrop:
                case AbilityWandWaterDrop:
                    m_castBar->setText(L"name", L"Water drop", true);
                    break;
                case AbilityWaterSplash:
                    m_castBar->setText(L"name", L"Water splash", true);
                    break;
                case AbilityWaterSalvo:
                    m_castBar->setText(L"name", L"Water Salvo", true);
                    break;
                case AbilityFireSalvo:
                    m_castBar->setText(L"name", L"Fire Salvo", true);
                    break;
                case AbilityTeleport:
                    m_castBar->setText(L"name", L"Teleport", true);
                    break;
                case AbilityExplosion:
                    m_castBar->setText(L"name", L"Explosion", true);
                    break;
                case AbilityFireExplosion:
                    m_castBar->setText(L"name", L"Fire Explosion", true);
                    break;
                case AbilityLava:
                    m_castBar->setText(L"name", L"Lava", true);
                    break;
                case AbilitySummon:
                    m_castBar->setText(L"name", L"Summon", true);
                    break;
                case AbilityFireBeam:
                    m_castBar->setText(L"name", L"Firebeam", true);
                    break;
                case AbilityFireRay:
                    m_castBar->setText(L"name", L"Fireray", true);
                    break;
                case AbilityTeleportToCity:
                    m_castBar->setText(L"name", L"Teleport to City", true);
                    break;
                default:
                    m_castBar->setText(L"name", L"", true);
                    break;
                }
            } else {
                float blockPower = m_player->m_entityData.blockPower;
                if (0.0f > blockPower)
                    blockPower = 0.0f;
                m_castBarFill->transformation()->m_deformation.value().scale(blockPower, 1.0f, 1.0f);
                m_castBar->setText(L"name", L"Block Power", true);
            }
            m_castBarFill->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        }
    }

    // The combo counter: "N HITS", cyan with "!" at the maximum combo, played once per change.
    static unsigned char shownCombo;
    if (m_player->m_entityData.hitCombo != 0 && m_player->m_entityData.hitCombo != shownCombo) {
        std::wstringstream text;
        text << L"     " << m_player->m_entityData.hitCombo
             << (m_player->m_entityData.hitCombo == 1 ? L" HIT" : L" HITS");
        bool maximum = false;
        if (m_player->m_entityData.hitCombo >= m_player->maxCombo()) {
            text << "!";
            maximum = true;
        }
        std::list<plasma::TextShape *> shapes;
        m_comboPoints->collectTextShapes(shapes);
        for (std::list<plasma::TextShape *>::iterator it = shapes.begin(); it != shapes.end(); it++)
            (*it)->m_color = plasma::Vector<4, float>(maximum ? 0.0f : 1.0f, 1.0f, 1.0f, 1.0f);
        m_comboPoints->setText(text.str());
        m_comboPoints->play(L"hit", 0);
    }
    shownCombo = (unsigned char)m_player->m_entityData.hitCombo;

    // Progress is visible on the character sheet. Level-up sound and earned formulas still apply.
    if (m_player->m_entityData.level != m_player->m_shownLevel) {
        // 2.2.39: the new level is written in gold runes at the top of the screen (NovaUiFeel.h).
        if (m_player->m_entityData.level > m_player->m_shownLevel && m_player->m_shownLevel > 0)
            ui_feel::runes(L"Level " + std::to_wstring(m_player->m_entityData.level), L"", ui_feel::ToneLevel);
        playSound(SoundLevelUp2, m_player->m_entityData.position, 1.0f, 1.0f);
        m_player->m_shownLevel = m_player->m_entityData.level;
        m_player->m_shownXp = 0;
        learnFormulas(m_player->m_entityData.level);
        updateFormulas();
    }
    if ((int)m_player->m_shownXp < m_player->m_entityData.xp) {
        m_player->m_shownXp = m_player->m_entityData.xp;
    }
    m_comboPoints->setVisible(m_comboPoints->isPlaying());

    // The place names: the landscape and region at the player, top right, and the name banner that
    // fades in and out over eight seconds when the place changes.
    std::wstring shownPlace,shownDetail;
    int shownWonder=-1;
    auto *physicalZone=m_world.zone(int(player.position[0])/BlocksPerZone,int(player.position[1])/BlocksPerZone);
    const auto impactRoom=physicalZone?sky::fracture::roomAt(physicalZone->m_skyFeature,
        int(player.position[0]),int(player.position[1]),int(player.position[2])):sky::fracture::Room::Outside;
    bool atCouncil=false;
    if(m_world.m_livingGeography && physicalZone && physicalZone->m_roadView>=0 &&
       (physicalZone->m_roadSite==0 || physicalZone->m_roadSite==1)) {
        const int site=physicalZone->m_roadSite;
        const auto plan=wollay::crownPlan(m_world.m_generationSeed,true);
        const int x=int(player.position[0]),y=int(player.position[1]),z=int(player.position[2]);
        const auto local=wollay::crownLocal(plan,x,y);
        const int u=local.u-wollay::siteU(plan,site),v=local.v-40;
        const int stage=physicalZone->m_roadView&7;
        // The growing court occupies one observed zone. The wilderness road and its culvert keep their names.
        if(stage<=5 && u>=wollay::PortWest && u<=wollay::PortEast && v>=wollay::PortFront && v<=wollay::PortBack) {
            const int grade=wollay::pilgrimFloor(plan,x,y);
            atCouncil=z>=grade && z<=grade+22;
            if(atCouncil){shownPlace=wollay::courtPlace(site);shownDetail=wollay::courtRank(stage);}
        }
    }
    if(m_world.m_livingGeography && impactRoom!=sky::fracture::Room::Outside) {
        shownPlace=L"The Glass Fracture";shownDetail=sky::fracture::roomName(impactRoom);
    } else if (!atCouncil && (!m_world.m_livingGeography || (!endless_tower::place(m_world,player.position,shownPlace,shownDetail) &&
        !town_depths::describe(m_world,player.position,shownPlace,shownDetail) &&
        !voices::place(m_world,player.position,shownPlace,shownDetail) &&
        !ancients::place(m_world,player.position,shownPlace,shownDetail) &&
        !landmarks::place(m_world,player.position,shownPlace,shownDetail,&shownWonder) && // 2.2.40: landmarks
        !wildplaces::place(m_world,player.position,shownPlace,shownDetail) && // patch 708: the overworld places
        !heights::reachPlace(m_world,player.position,shownPlace,shownDetail)))) { // 2.2.40: the sky reaches
        shownPlace=m_world.m_speech.landscapeName(&m_world,int(player.position[0]),int(player.position[1]));
        shownDetail=m_world.m_speech.cellName(&m_world,int(player.position[0]),int(player.position[1]));
    }
    // 2.2.40: the first arrival at a world-scale landmark in a session files its Chronicle page (WorldLandmarks.h).
    if(shownWonder>=0 && shownWonder<landmarks::KindCount && !m_world.m_showcase && nova::active(nova::FieldRecord)) {
        static std::string filedOwner;
        static std::set<std::pair<int,int>> filedSites;
        static ULONGLONG lastTry=0;
        if(filedOwner!=m_cameraBookmarkKey){filedOwner=m_cameraBookmarkKey;filedSites.clear();lastTry=0;}
        const auto &at=m_player->m_entityData.position;
        auto *site=m_world.zone(int(at[0])/256,int(at[1])/256);
        if(site && !filedOwner.empty()) {
            const auto key=std::make_pair(site->m_landmarkX,site->m_landmarkY);
            const auto tick=GetTickCount64();
            if(!filedSites.count(key) && tick-lastTry>=1000) {
                lastTry=tick;
                const double saved=nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record","wonder"},{"layer",shownWonder},{"day",m_world.m_day},
                     {"px",int(at[0])},{"py",int(at[1])},{"pz",int(at[2])}});
                if(saved>0)filedSites.insert(key);
            }
        }
    }
    // 2.2.224: the first arrival at a dungeon point of interest in a session files its Field guide line (CavernPoi.inl).
    if(m_world.m_livingGeography && !m_world.m_showcase && nova::active(nova::FieldRecord)) {
        int look=-1,def=-1;const char *key=nullptr,*guide=nullptr;const wchar_t *name=nullptr;
        const auto &at=player.position;
        if(town_depths::poiPlace(m_world,int(at[0]),int(at[1]),int(at[2]),look,def,key,guide,name) && key && guide) {
            static std::string filedOwner;
            static std::set<std::string> filedPlaces;
            static ULONGLONG lastTry=0;
            if(filedOwner!=m_cameraBookmarkKey){filedOwner=m_cameraBookmarkKey;filedPlaces.clear();lastTry=0;}
            const auto tick=GetTickCount64();
            if(!filedOwner.empty() && !filedPlaces.count(key) && tick-lastTry>=1000) {
                lastTry=tick;
                const double saved=nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                    {{"record","deep-place"},{"layer",look},{"marks",def},{"words",guide},{"day",m_world.m_day},
                     {"px",int(at[0])},{"py",int(at[1])},{"pz",int(at[2])}});
                if(saved>0)filedPlaces.insert(key);
            }
        }
    }
    m_shownPlace=shownPlace;
    m_landscapeNode->setText(L"landscape",shownPlace,true);
    m_landscapeNode->setText(L"landscapedetail",shownDetail,true);
    auto *landscapeTransformation=m_landscapeNode->transformation();
    // Patch 722 (the player: "you moved the region text"): the name stands under the compass again, at Alpha's
    // place and size, as before patch 487.
    const auto corner=wollay::roofLabel(m_windowWidth,m_windowHeight);
    plasma::Vector<2,float> label(float(m_windowWidth-260),90.f);
    float scale=1.f;
    if(m_world.m_livingGeography && wollay::underRoof(m_world,int(player.position[0]),int(player.position[1]),int(std::floor(double(player.position[2].raw)/65536.)))) {
        // Fit both native text faces, including long district names, before
        // placing them in the band between the compass and the mapped floor.
        plasma::Vector<2,float> lo{},hi{};
        plasma::Matrix<float> identity;identity.identity();
        const bool measured=m_landscapeNode->getBounds(lo,hi,identity);
        const float width=measured?(std::max)(1.f,hi[0]-lo[0]):1.f;
        scale=(std::min)(corner.scale,float(corner.right-corner.left)/width);
        label={corner.labelX-(measured?(lo[0]+hi[0])*scale*.5f:0.f),corner.labelY};
        if(measured)label[1]=(std::min)(label[1],corner.top-8.f-hi[1]*scale);
    }
    auto &deformation=landscapeTransformation->m_deformation.value();
    deformation.identity();deformation.scale(scale,scale);
    landscapeTransformation->m_translation=label-landscapeTransformation->m_pivot.value();
    landscapeTransformation->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_landNameNode->setVisible(false);
    // 2.2.9: Alpha's information line again, top right above the compass (Alpha's place and text):
    // time of day, temperature and humidity at the player. Patch 03 had hidden it. The climate is
    // read twice a second, or when the player moves to another block column.
    {
        static int infoClock=0,infoX=INT_MIN,infoY=INT_MIN,infoTemperature=0,infoHumidity=0,infoMinute=-1;
        const int px=int(player.position[0]),py=int(player.position[1]);
        infoClock-=milliseconds;
        bool changed=false;
        if(infoClock<=0 || px!=infoX || py!=infoY) {
            infoClock=500;infoX=px;infoY=py;
            const int humidity=int(m_world.blendedHumidity(px,py)*100.0f);
            const int temperature=-20-int(m_world.blendedTemperature(px,py)*-60.0f);
            changed=humidity!=infoHumidity || temperature!=infoTemperature;
            infoHumidity=humidity;infoTemperature=temperature;
        }
        const int minute=int(m_world.getTime()/60000%(24*60));
        if(changed || minute!=infoMinute) {
            infoMinute=minute;
            wchar_t line[96];
            swprintf(line,96,L"TIME %d:%02d  TEMP %d \u00b0C  HUM %d%%",minute/60,minute%60,infoTemperature,infoHumidity);
            m_infoNode->setText(L"info",line,true);
        }
        auto *infoTransformation=m_infoNode->transformation();
        infoTransformation->m_translation=
            plasma::Vector<2,float>(float(m_windowWidth-15),20.f)-infoTransformation->m_pivot.value();
        infoTransformation->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        m_infoNode->setVisible(true);
    }

    // Each creature's damage taken within the last ten seconds (for its life bar).
    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin(); it != m_world.m_creatures.end();
         it++) {
        Creature *&creature = it->second;
        if (creature) {
            creature->m_timeSinceDamageDealt += milliseconds;
            if (creature->m_timeSinceDamageDealt > 10000) {
                creature->m_damageDealtTime = 0;
                creature->m_damageDealt = 0;
            }
            creature->m_damageDealtTime += milliseconds;
        }
    }

    // The frame's hits: damage counts for the attacker's life bar; the player locks onto the first
    // enemy it hits; feeding a pet food to a tamed creature (hit type 6, a buff 7 of the player at
    // full strength) makes it the player's companion; powered hits flash in the weapons' effect
    // colours and critical ones in pale blue.
    // Alpha's floating combat text: the player's hits and the hits on the player float their damage
    // (green for healing, red on the player, yellow when powered; a critical hit rises further in
    // larger type), and a heal on anyone within 40 blocks floats green. A heal gathers its target's
    // further heals for 450 ms and shows from 1 HP, so stepped remedies and stream pulses rise as
    // one number instead of a column of ticks. At most 48 texts float at once.
    const auto healLabel = [](float amount) {
        std::wstringstream label;
        if (amount >= 1.0f)
            label << (int)amount;
        return label.str();
    };
    const auto floatCombatText = [&](const HitPacket &hit) {
        Creature *struck = m_world.creatureByID(hit.targetId);
        if (!struck)
            return;
        Creature *source = m_world.creatureByID(hit.attackerId);
        unsigned char hitType = hit.hitType;
        if (hitType == HitTypeDodge || hitType == HitTypeTameness)
            return;
        if (!(fabs(hit.damage) >= 0.1f) && hitType == HitTypeDamage)
            return;
        const bool heal = hitType == HitTypeDamage && 0.0f > hit.damage;
        if (source != m_player && struck != m_player) {
            if (!heal || plasma::Vector<3, float>(struck->m_entityData.position - m_player->m_entityData.position)
                                 .squaredLength() > 40.0f * 40.0f)
                return;
        }
        if (heal) {
            for (TextFX &shown : m_textFx) {
                if (shown.healTarget != hit.targetId || shown.age >= 450)
                    continue;
                shown.healAmount -= hit.damage;
                shown.text = healLabel(shown.healAmount);
                return;
            }
        }
        TextFX damageText;
        damageText.position = hit.position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 2.0f));
        damageText.position[2] += Fixed(1.0f - struck->m_entityData.appearance.size[2] * 0.5f);
        if (0.0f > hit.damage) {
            damageText.color = plasma::Vector<4, float>(0.4f, 1.0f, 0.5f, 1.0f);
            if (struck == m_player) {
                damageText.rise = 100.0f;
                damageText.position[2] -= Fixed(1);
            } else {
                damageText.rise = -100.0f;
            }
        } else if (struck == m_player) {
            damageText.color = plasma::Vector<4, float>(1.0f, 0.3f, 0.3f, 1.0f);
            damageText.rise = 100.0f;
            damageText.position[2] -= Fixed(1);
        } else {
            damageText.color = plasma::Vector<4, float>(1.0f, 1.0f, hit.powered ? 0.25f : 1.0f, 1.0f);
            damageText.rise = -100.0f;
            if (hit.critical)
                damageText.rise = -200.0f;
        }
        if (venom::tick(hit) && hit.damage > 0.0f) // patch 748: a poison's bite in its own sickly yellow-green
            damageText.color = plasma::Vector<4, float>(0.74f, 0.86f, 0.22f, 1.0f);
        damageText.textFlags = 1 << plasma::TEXT_CENTER;
        damageText.age = 0;
        damageText.offsetX = 0.0f;
        damageText.offsetY = 0.0f;
        damageText.pixelSize = 20.0f;
        if (hit.critical)
            damageText.pixelSize = 60.0f;
        if (heal) {
            damageText.healTarget = hit.targetId;
            damageText.healAmount = -hit.damage;
            damageText.text = healLabel(damageText.healAmount);
        } else {
            std::wstringstream text;
            if (hitType == HitTypeBlock) {
                text << (combat_moves::isParryMark(hit.powered) ? "PARRY" : "BLOCK") << std::endl;
            } else if (hitType == HitTypeMiss) {
                text << "MISS" << std::endl;
            } else if (hitType == HitTypeMana) {
                text << "ABSORB" << std::endl;
            } else {
                float amount = fabs(hit.damage);
                if (1.0f > amount)
                    text << (float)(int)(amount * 10.0f) * 0.1f;
                else
                    text << (int)amount;
            }
            damageText.text = text.str();
        }
        if (m_textFx.size() >= 48)
            m_textFx.pop_front();
        m_textFx.push_back(damageText);
    };
    // Patch 749: the blows of the last frame's skill ability press are shown here with this frame's (their weight,
    // their number over the foe) and then taken out again, so that a connected player's are not sent to the host
    // a second time below (`pressed` above).
    const std::list<HitPacket>::iterator pressedHits =
        updates.hits.insert(updates.hits.end(), pressed.hits.begin(), pressed.hits.end());
    const bool hadPressedHits = !pressed.hits.empty();
    pressed.hits.clear();
    for (std::list<HitPacket>::iterator it = updates.hits.begin(); it != updates.hits.end(); it++) {
        if (!m_world.creatureByID(it->targetId))
            continue;
        // 2.2.16: a client's parry notice is for the host only; a landed parry flashes its parrier
        // white for everyone who sees it (GameControllerRender, combat_moves::parryFlash).
        if (it->powered == combat_moves::CounterMark)
            continue;
        if (it->hitType == HitTypeBlock && combat_moves::isParryMark(it->powered))
            m_world.creatureByID(it->targetId)->m_moves.flashAt = m_world.getClock();
        // Weight of the blow (ImpactFeel.h): hit-stop, shake, class burst, shove. Patch 748: a poison's tick
        // (Venom.h) is no blow: it floats its number and nothing more.
        if (!venom::tick(*it))
        impact::onHit(m_world,m_player,*it,m_particles,m_screenShake,
            [&](int sound,const plasma::Vector<3,Fixed> &at,float volume,float pitch){playSound(sound,at,volume,pitch);});
        if (m_world.creatureByID(it->attackerId) && it->damage > 0.0f) {
            boss_hud::hit(*this,it->attackerId,it->targetId);
            float damage = it->damage;
            m_world.creatureByID(it->attackerId)->m_damageDealt += damage;
            m_world.creatureByID(it->attackerId)->m_timeSinceDamageDealt = 0;
        }
        if (it->attackerId == m_player->m_id &&
            m_world.creatureByID(it->targetId)->m_entityData.hostilityType == HostilityEnemy && !m_target)
            m_target = m_world.creatureByID(it->targetId);
        if (it->targetId == m_player->m_id && it->hitType == HitTypeTameness &&
            m_player->m_entityData.equipment.pet.category == ItemCategoryPetFood) {
            Creature *tamed = m_world.creatureByID(it->attackerId);
            if(!tamed || tamed->m_entityData.race!=m_player->m_entityData.equipment.pet.id)continue;
            for (std::list<Creature::Buff>::iterator buff = tamed->m_buffs.begin(); buff != tamed->m_buffs.end();
                 buff++) {
                if (buff->type == BuffTameness && buff->strength >= 1.0f && buff->sourceId == m_player->m_id) {
                    Item companion;
                    glade::carryBond(companion,m_player->m_entityData.equipment.pet);
                    m_player->m_entityData.equipment.pet = companion;
                    m_player->m_entityData.currentAbility = AbilityNone;
                    m_player->m_companionId = tamed->m_id;
                    m_player->m_entityData.equipment.pet.category = ItemCategoryPet;
                    m_player->m_entityData.equipment.pet.id = (unsigned char)tamed->m_entityData.race;
                    m_player->m_entityData.equipment.pet.level = (short)tamed->m_entityData.level;
                    m_player->m_entityData.equipment.pet.modifier = tamed->m_entityData.xp;
                    saveCharacter(m_selectedCharacter,m_player);
                    break;
                }
            }
        }
        if (it->powered && m_world.creatureByID(it->attackerId)) {
            std::list<Item *> weapons = m_world.creatureByID(it->attackerId)->attackWeapons();
            for (std::list<Item *>::iterator weapon = weapons.begin(); weapon != weapons.end(); weapon++) {
                plasma::Vector<4, float> color = (*weapon)->effectColor();
                if (color[3] > 0.0f) {
                    Light light;
                    light.position = it->position;
                    light.radius = WeaponHitLightRadius;
                    light.color = plasma::Vector<3, float>(color[0], color[1], color[2]);
                    light.color = light.color;
                    light.age = 0;
                    light.duration = HitLightDuration;
                    m_lights.push_back(light);
                }
            }
        }
        if (it->supportRayLight && m_world.creatureByID(it->attackerId)) {
            Light light;
            light.position = it->position;
            light.radius = SupportRayLightRadius;
            light.color = plasma::Vector<3, float>(0.3f, 0.3f, 0.5f);
            light.age = 0;
            light.duration = HitLightDuration;
            m_lights.push_back(light);
        }
        floatCombatText(*it);
    }
    if (hadPressedHits) updates.hits.erase(pressedHits, updates.hits.end()); // patch 749
    for (const HitPacket &heal : shownHeals)
        floatCombatText(heal);

    NOVA_SPAN_END(UpdHud);
    if (NOVA_ON(RainDrops) && m_player && !m_startScreen->isVisible()) {
        NOVA_SCOPE(RainDrops);
        wollay::wardRaindrops(m_world,*m_player,milliseconds,updates);
    }
    if (NOVA_ON(Atmosphere) && m_player && !m_startScreen->isVisible() && m_world.m_hasMarketWard) {
        NOVA_SCOPE(Atmosphere);
        heights::atmosphere(m_world,*m_player,milliseconds,updates);
        voices::soundsAndSigns(m_world,*m_player,milliseconds,updates);
        ancients::signs(m_world,*m_player,milliseconds,updates);
        local::atmosphere(m_world,*m_player,milliseconds,updates);
        airways::frame(*this,milliseconds); // 2.2.39
    }
    if (m_player && !m_startScreen->isVisible() && m_world.m_hasMarketWard)
        travel_ui::frame(*this,milliseconds); // 2.2.40: wagons, the river boat, portage (TravelWaysClient.inl)
    NOVA_SPAN(ParticleBursts);
    if (m_player)
        tell::frame(*this, milliseconds); // 2.2.19: the traveler's daze and blindness (FoeTelegraphFx.h)
    if (m_player)
        concord_view::frame(*this); // 2.2.40: the co-op concords' sigils (ConcordView.inl)
    // The frame's particle bursts: count particles each, spread randomly around the burst's velocity
    // and spinning; type 1 burns in random oranges.
    bool receivedGlow=false;
    const unsigned long long glowTick=cavernCues?GetTickCount64():0;
    for (std::list<ServerUpdates::ParticlePacket>::iterator it = updates.particles.begin();
         it != updates.particles.end(); it++) {
        if(cavernCues && &*it==firstReceivedGlow)receivedGlow=true;
        const bool networkGlow=receivedGlow;
        if(cavernCues && &*it==lastReceivedGlow)receivedGlow=false;
        // Wear is block state. Even the overhead ore we're striking can
        // count as a ceiling for ordinary particles at its center.
        if(it->type==ore_mining::WearPacket) {
            ore_mining::mirror(m_world,*it);
            continue;
        }
        if (m_player && m_world.ceilingBetween(m_player->sightPosition(), it->position)) continue;
        if(tell::receive(*this,*it))continue; // 2.2.18: an enemy's telegraph mark -> ground decal (FoeTelegraphFx.h)
        if(concord_view::receive(*this,*it))continue; // 2.2.40: a co-op concord's sigil (ConcordView.inl)
        if(it->type==angling::HatchWing || it->type==angling::HatchSeed) {
            if(!m_player || it->count!=1 || !std::isfinite(it->acceleration[0]) ||
               plasma::Vector<3,float>(it->position-m_player->m_entityData.position).squaredLength()>38.f*38.f)continue;
            Particle hatch;
            hatch.type=it->type;hatch.position=it->position;hatch.size=.40f;
            hatch.rotation[2]=std::fmod(it->acceleration[0],360.f);
            hatch.lifetime=it->type==angling::HatchWing?2450:4100;
            hatch.motionDisabled=1;
            m_particles.push_front(hatch);continue;
        }
        // Called once per received motion cue. A second rendering pass only reads its age.
        if(journey::fordPart(it->type)) {
            const auto &vector=it->acceleration;
            if(!m_player || it->count!=1 || !(it->size>.001f && it->size<=4.5f) ||
               !(it->spread>=0.f && it->spread<=280.f) ||
               !std::isfinite(vector[0]) || !std::isfinite(vector[1]) || !std::isfinite(vector[2]) ||
               vector.squaredLength()>16.f ||
               plasma::Vector<3,float>(it->position-m_player->m_entityData.position).squaredLength()>100.f*100.f)continue;
            Particle part;
            part.type=it->type;part.position=it->position;part.rotation=vector;part.size=it->size;
            part.color=it->color;part.motionDisabled=1;part.age=-int(it->spread);
            if(part.type==journey::BladeFront)part.lifetime=(std::max)(18,int(1000.f*part.size/32.f));
            else if(part.type==journey::HammerFlash || part.type==journey::BladeFlash)part.lifetime=210;
            else if(part.type==journey::WaterWing)part.lifetime=480;
            else if(journey::risingFault(part.type))part.lifetime=790;
            else if(journey::brokenPlate(part.type))part.lifetime=600;
            else part.lifetime=1800;
            m_particles.push_front(part);continue;
        }
        if(it->type==wildstories::Remains) {
            // 2.2.39: a body lying in the wild (WildStories.h); drawn each frame by legends::drawRemains.
            if(m_player && it->count==1 &&
               plasma::Vector<3,float>(it->position-m_player->m_entityData.position).squaredLength()<170.f*170.f)
                legends::noteRemains(*this,it->position,it->acceleration,it->size);
            continue;
        }
        if (it->type == bomb_burst::Packet) {
            if (!m_player || !(it->size >= 1.f && it->size <= 10.f) ||
                plasma::Vector<3,float>(it->position - m_player->m_entityData.position).squaredLength() > 110.f*110.f) continue;
            const float radius = it->size, size = .70f + radius*.12f;
            using V = plasma::Vector<3,float>;
            auto add = [&](int type, V offset, V velocity, plasma::Vector<4,float> color, float width, int life) {
                Particle p;
                p.type = type;
                p.position = it->position + plasma::Vector<3,Fixed>(offset);
                p.startPosition = p.position;
                p.color = color;
                p.size = width;
                p.velocity = velocity;
                p.lifetime = life;
                p.collidesWithBlocks = type == fx::Shard;
                if (type != fx::Shock) p.spin = {velocity[1]*29.f, 37.f, velocity[0]*22.f};
                m_particles.push_front(p);
            };
            // Hot core, expanding pressure ring, outward dust, tumbling debris and slower rising soot.
            add(fx::Flash,{0,0,.45f},{0,0,1},{1.f,.88f,.53f,2.f},1.7f*size,205);
            add(fx::Shock,{0,0,.08f},{0,0,0},{1.f,.63f,.18f,2.f},radius,410);
            const int count = m_options.particles < 2 ? 9 : (m_options.particles == 2 ? 14 : 21);
            for (int k=0; k<count; ++k) {
                const float a = k*2.39996f, t = float((k*7)%13)/13.f;
                const V radial(std::cos(a),std::sin(a),0.f);
                const V low = radial*(.2f+size*.45f*t) + V(0,0,.18f);
                add(fx::Ember, low, radial*((2.f+t*4.f)*size)+V(0,0,1.4f+t*3.f),
                    {1.f,.4f+.45f*t,.06f,2.f},size*(.45f+.65f*t),260+k%5*58);
                add(fx::Smoke,low,radial*(.4f+t*size)+V(0,0,1.25f+t*2.2f),
                    {.16f+.17f*t,.15f+.14f*t,.16f+.11f*t,1.f},size*(.48f+t*.42f),1450+k%6*190);
                add(fx::Spark,low,radial*(6.f+t*6.f)+V(0,0,5.f+9.f*t),
                    {1.f,.68f,.17f,2.f},.075f+.09f*t,480+k%5*100);
                if (k%2) add(fx::Shard,low,radial*(2.f+5.f*t)+V(0,0,6.f+6.f*t),
                    {.26f,.21f,.18f,1.f},.13f+t*.14f,630+k%4*90);
                else add(fx::Dust,low,radial*(radius*.88f)+V(0,0,.27f),
                    {.51f,.39f,.28f,1.f},size*.85f,800+k%4*60);
            }
            continue;
        }
        if (it->type == smoke_cover::Puff) {
            if (!m_player || plasma::Vector<3,float>(it->position - m_player->m_entityData.position).squaredLength() > 80.f*80.f) continue;
            // A dense perimeter marks the play space. Keep the middle low so attacks remain visible.
            for (int i=0; i<18; ++i) {
                const float a = i*2.39996f + float(m_world.getClock()%5000)*.003f;
                const float r = smoke_cover::Radius * (i < 12 ? .88f : .15f+.1f*(i-12));
                Particle puff;
                puff.type = fx::Smoke;
                puff.color = it->color;
                puff.position = it->position + plasma::Vector<3,Fixed>(plasma::Vector<3,float>(
                    r*std::cos(a), r*std::sin(a), -.74f+.14f*(i%4)));
                puff.velocity = {.09f*std::cos(a),.09f*std::sin(a),i<12 ? .95f : .35f};
                puff.spin = {9.f, 16.f, (i%2 ? 28.f : -28.f)};
                puff.size = i<12 ? .68f : .45f;
                puff.lifetime = std::clamp(int(it->spread)+180, 300, 1300);
                m_particles.push_front(puff);
            }
            continue;
        }
        if(it->type==ParticleFishingRipple || it->type==ParticleCoilWake) {
            const float range=it->type==ParticleCoilWake?104.f:48.f;
            if(!m_player || !(it->size>=.35f && it->size<=1.5f) ||
               plasma::Vector<3,float>(it->position-m_player->m_entityData.position).squaredLength()>range*range)continue;
            Particle wave;
            wave.type=it->type;wave.position=it->position;wave.size=it->size;
            if(it->type==ParticleCoilWake) {
                const auto &bearing=it->acceleration;
                const float length=bearing[0]*bearing[0]+bearing[1]*bearing[1];
                if(!(length>=.99f && length<=1.01f))continue;
                wave.rotation={bearing[0],bearing[1],0};
            }
            wave.lifetime=1250;wave.motionDisabled=1;
            m_particles.push_front(wave);
            continue;
        }
        if (it->type==wollay::groveRayPacket) {
            if ((it->count!=1 && it->count!=2) || it->acceleration.squaredLength()>1600.f ||
                plasma::Vector<3,float>(it->position-m_player->m_entityData.position).squaredLength()>10000.f)continue;
            // A short-lived visual message belongs to the real druid at the packet origin.
            // Its end describes a carved face of the gate; the rendered staff supplies its start.
            Creature *caster=nullptr;float nearest=4.f;
            for(const auto &entry:m_world.m_creatures) {
                auto *who=entry.second;
                if(!who || who->m_entityData.questZone[2]!=wollay::runePortalNode+it->count)continue;
                const float d=plasma::Vector<3,float>(it->position-who->m_entityData.position).squaredLength();
                if(d<nearest){nearest=d;caster=who;}
            }
            if(caster) {
                caster->m_groveStone=it->position+plasma::Vector<3,Fixed>(it->acceleration);
                caster->m_groveReach=(std::min)(1.f,(std::max)(0.f,it->size));
                caster->m_groveRayUntil=GetTickCount64()+520;
            }
            continue;
        }
        if (it->type==town_depths::WakeGlow) {
            // Patch 712: something in the dungeon answered; its effect stands where it is and glows.
            static_assert(standing::Wake==town_depths::WakeGlow,"one packet id");
            if (m_player && it->count>0 && it->count<=64 &&
                plasma::Vector<3,float>(it->position-m_player->m_entityData.position).squaredLength()<=96.f*96.f)
                standing::wake(*this,it->position,it->color,it->count,it->spread);
            continue;
        }
        if (it->type==ParticleFishingLine) {
            if (plasma::Vector<3,float>(it->position-m_player->m_entityData.position).squaredLength()>10000.f) continue;
            const int count=(std::min)(180,1+int(std::sqrt(it->acceleration.squaredLength())/.17f));
            for (int n=0;n<=count;++n) {
                const float t=float(n)/count;
                auto segment=it->acceleration*t;
                segment[2]-=4.f*t*(1.f-t)*it->spread;
                Particle p;
                p.type=ParticleStationary; p.age=0; p.lifetime=205; p.motionDisabled=1;
                p.position=it->position+plasma::Vector<3,Fixed>(segment); p.size=it->size; p.color=it->color;
                p.rotation=p.spin=p.velocity=plasma::Vector<3,float>(0,0,0); p.matrix.identity();
                m_particles.push_front(p);
            }
            continue;
        }
        for (int i = 0; i < it->count; i++) {
            Particle particle;
            particle.type = it->type;
            if(it->type==local::SpringVapor) {
                particle.position=it->position;particle.color=it->color;particle.size=it->size;
                particle.motionDisabled=1;particle.lifetime=1750;
                m_particles.push_front(particle);continue;
            }
            if(it->type==herd_tracks::Hoof) {
                const float yaw=it->acceleration[0],kind=it->acceleration[1],life=it->acceleration[2];
                if(!std::isfinite(yaw) || (kind!=herd_tracks::Deer && kind!=herd_tracks::Horse) ||
                   !(life>=2000.f && life<=20000.f) || !(it->size>=.1f && it->size<=.5f))continue;
                const int x=int(it->position[0]),y=int(it->position[1]),z=int(it->position[2]);
                auto *soil=m_world.zone(x/BlocksPerZone,y/BlocksPerZone);
                if(!soil)continue;
                herd_tracks::remember(soil->m_herdTracks,{x,y,z,int(kind),herd_tracks::bearing(yaw),unsigned(m_world.getClock()),unsigned(life)});
                const float a=yaw*.0174532925f,cs=std::cos(a),sn=std::sin(a);
                auto press=[&](float side,float front,float width,float length,float turn) {
                    Particle hoof{};hoof.type=ParticleStationary;hoof.motionDisabled=1;hoof.lifetime=int(life);
                    hoof.position=it->position+plasma::Vector<3,Fixed>(side*cs-front*sn,side*sn+front*cs,0);
                    hoof.rotation={0,0,yaw+turn};hoof.color=it->color;hoof.size=it->size;
                    hoof.matrix.scale(width,length,.065f);m_particles.push_front(hoof);
                };
                if(kind==herd_tracks::Deer) {
                    press(-.065f,0,.32f,.98f,-11.f);press(.065f,0,.32f,.98f,11.f);
                } else {
                    press(-.10f,0,.26f,.86f,-5.f);press(.10f,0,.26f,.86f,5.f);
                    press(0,.097f,.57f,.28f,0);
                }
                continue;
            }
            if(it->type==voices::GroveHoof) {
                const float yaw=it->acceleration[0]*.0174532925f;
                for(float side:{-1.f,1.f}) {
                    Particle hoof;hoof.type=ParticleStationary;hoof.motionDisabled=1;hoof.lifetime=3750;
                    hoof.position=it->position+plasma::Vector<3,Fixed>(side*.077f*std::cos(yaw),side*.077f*std::sin(yaw),0);
                    hoof.rotation={0,0,it->acceleration[0]-side*12.f};hoof.color=it->color;hoof.size=it->size;
                    hoof.matrix.scale(.33f,1.13f,.08f);m_particles.push_front(hoof);
                }
                continue;
            }
            if(it->type==legends::FoxPaw) {
                const float yaw=it->acceleration[0],angle=yaw*.0174532925f;
                const float cs=std::cos(angle),sn=std::sin(angle);
                const float pads[][3]={{0,-.08f,1.f},{-.13f,.07f,.46f},{0,.15f,.48f},{.13f,.07f,.46f}};
                for(const auto &pad:pads) {
                    Particle toe;toe.type=ParticleStationary;toe.motionDisabled=1;toe.lifetime=4600;
                    toe.position=it->position+plasma::Vector<3,Fixed>(pad[0]*cs-pad[1]*sn,pad[0]*sn+pad[1]*cs,0);
                    toe.rotation={0,0,yaw};toe.color=it->color;toe.size=it->size*pad[2];
                    toe.matrix.scale(.88f,1.2f,.11f);m_particles.push_front(toe);
                }
                continue;
            }
            if (it->type==ecology::Footprint) {
                const float yaw=it->acceleration[0]*.0174532925f;
                const float lateral=it->acceleration[1]*.042f;
                // Separated toe and heel let the direction of a snow or mud
                // trail read even after the traveler has rounded the corner.
                for (int toe=0;toe<=1;++toe) {
                    const float forward=toe?.125f:-.128f;
                    const float outside=toe?lateral:0.f;
                    Particle sole; sole.type=ParticleStationary; sole.motionDisabled=1; sole.lifetime=7500;
                    sole.position=it->position+plasma::Vector<3,Fixed>(
                        outside*std::cos(yaw)-forward*std::sin(yaw),
                        outside*std::sin(yaw)+forward*std::cos(yaw),0);
                    sole.rotation={0,0,it->acceleration[0]}; sole.color=it->color; sole.size=it->size;
                    sole.matrix.scale(toe?.79f:.59f,toe?.72f:.46f,.09f);
                    m_particles.push_front(sole);
                }
                continue;
            }
            if (it->type==ecology::RoadSheen) {
                particle.type=ParticleStationary; particle.motionDisabled=1; particle.lifetime=940;
                particle.position=it->position; particle.color=it->color; particle.size=it->size;
                particle.rotation[2]=it->acceleration[0]*90.f;
                particle.matrix.scale(1.2f,.72f,.018f); m_particles.push_front(particle); continue;
            }
            if (it->type==ecology::Firefly) {
                particle.type=ecology::Firefly; particle.lifetime=2300;
            }
            if (it->type==ecology::Snowflake) {
                particle.type=ParticleLeaf; particle.collidesWithBlocks=true; particle.lifetime=3600;
            }
            if (it->type==ParticleRain) {
                particle.collidesWithBlocks=true;
                particle.lifetime=750;
            }
            particle.age = 0;
            particle.position = it->position;
            // The original draws z, y, x in that order.
            particle.velocity = it->acceleration + it->spread * 2.0f *
                                                       plasma::Vector<3, float>(rand() / float(RAND_MAX) - 0.5f,
                                                                                rand() / float(RAND_MAX) - 0.5f,
                                                                                rand() / float(RAND_MAX) - 0.5f);
            particle.rotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            // The original draws z, y, x in that order.
            particle.spin =
                100.0f * plasma::Vector<3, float>(rand() / float(RAND_MAX) - 0.5f, rand() / float(RAND_MAX) - 0.5f,
                                                  rand() / float(RAND_MAX) - 0.5f);
            particle.color = it->color;
            if (it->type == ParticleFire)
                particle.color = plasma::Vector<4, float>(1.0f, rand() / float(RAND_MAX), 0.0f, 1.0f);
            particle.size = it->size;
            particle.matrix.identity();
            if (it->type==ParticleRain) {
                particle.spin={0,0,0}; particle.rotation={0,8,0};
                particle.matrix.scale(.65f,.65f,3.4f);
            }
            if(it->type>=guardian_substance::First && it->type<guardian_substance::Last) {
                const auto &chip=guardian_substance::shapes[it->type-guardian_substance::First];
                particle.type=chip.glowing?ParticleGlow:chip.mode;
                particle.collidesWithBlocks=true;particle.lifetime=chip.life;
                particle.rotation[2]=std::atan2(it->acceleration[1],it->acceleration[0])*57.29578f;
                particle.matrix.scale(chip.x,chip.y,chip.z);
            } else if(it->type==guardian_substance::Closing || it->type==guardian_substance::Imprint) {
                bool late=it->type==guardian_substance::Closing;
                particle.type=ParticleStationary;particle.motionDisabled=1;
                particle.lifetime=late?240:420;
                particle.rotation[2]=it->acceleration[0];particle.spin={0,0,0};
                particle.matrix.scale(late?1.65f:2.4f,late?.83f:.40f,.16f);
            }
            m_particles.push_front(particle);
            if(cavernCues)playtest::recordCavernGlow(cavernCues,*this,*it,particle,networkGlow,glowTick);
        }
    }

    NOVA_SPAN_END(ParticleBursts);
    NOVA_SPAN(UpdRemesh);
    // The frame's sounds; sounds 81 and 82 shake the camera.
    for (std::list<ServerUpdates::SoundPacket>::iterator it = updates.sounds.begin(); it != updates.sounds.end();
         it++) {
        // 2.2.39: during the player's own set the host's copy of each note is already heard (Lifeways.h).
        if (lifeway::ownEcho(*this, it->sound, it->position[0], it->position[1], it->position[2])) continue;
        // Patch 713: someone's work (PlainSight.h) is heard only from where it can be seen, within 24 blocks.
        if ((it->sound == SoundCraft || it->sound == SoundDropItem || it->sound == SoundMenuDropItem || it->sound == SoundLever ||
             it->sound == SoundDrop) && !plain_sight::heard(*this, plasma::Vector<3, Fixed>(it->position), 24.f))
            continue;
        playSound(it->sound, plasma::Vector<3, Fixed>(it->position), it->volume, it->pitch);
        if ((it->sound == SoundExplosion || it->sound == SoundPunch282) &&
            (!m_player || !m_world.ceilingBetween(m_player->sightPosition(), plasma::Vector<3, Fixed>(it->position))))
            m_screenShake = 1.0f;
    }

    // One changed hill, shutter or bridge can send thousands of blocks. A
    // chunk and its neighbours need one rebuild for the entire update.
    std::set<std::pair<int,int>> dirtyChunks;
    // The local field simulation earlier in this frame produced the same mesh
    // invalidations on single-player and replicated pilgrim council updates.
    dirtyChunks.swap(m_world.m_journey.renderChunks);
    for (const auto &block:updates.blocks) {
        const int x=block.position[0]/BlocksPerChunk,y=block.position[1]/BlocksPerChunk;
        for (int dx=-1;dx<=1;++dx) for (int dy=-1;dy<=1;++dy) {
            const int cx=x+dx,cy=y+dy;
            if(cx>=0 && cy>=0 && cx<ChunksPerWorld && cy<ChunksPerWorld)dirtyChunks.emplace(cx,cy);
        }
    }
    int remeshTime=session_clock::stamp();
    for (const auto &cell:dirtyChunks) {
        const int x=cell.first,y=cell.second;
        Chunk &chunk=m_chunks[(y%m_viewDistance)*m_viewDistance+x%m_viewDistance];
        EnterCriticalSection(&chunk.lock);
        if (chunk.position==plasma::Vector<2,int>(x,y)) {
            chunk.needsRemesh=true;
            chunk.remeshTime=remeshTime;
        }
        LeaveCriticalSection(&chunk.lock);
    }

    NOVA_SPAN_END(UpdRemesh);
    NOVA_SPAN(UpdTextFx);
    // The floating texts are rebuilt as text nodes each frame: a dark outline copy and the text,
    // rising and fading over their duration; expired ones are removed.
    m_textFxNode->destroyChildren();
    std::list<std::list<TextFX>::iterator> expiredTexts;
    for (std::list<TextFX>::iterator it = m_textFx.begin(); it != m_textFx.end(); it++) {
        TextFX &fx = *it;
        plasma::Vector<3, float> view =
            m_viewMatrix *
            plasma::Vector<3, float>(fx.position + plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0)));
        if (view[2] > 0.0f && !fx.text.empty()) {
            m_projectionMatrix.transform(view);
            view *= (0.5f * plasma::Vector<3, float>((float)m_engine->viewportWidth(),
                                                     (float)-m_engine->viewportHeight(), 1.0f));
            view += 0.5f *
                    plasma::Vector<3, float>((float)m_engine->viewportWidth(), (float)m_engine->viewportHeight(), 0.0f);
            float progress = (float)fx.age / (float)fx.duration;
            plasma::TextShape *outline = m_engine->createTextShape(fx.text, L"");
            outline->m_color = fx.color * plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
            outline->m_pixelSize = fx.pixelSize;
            outline->m_strokeColor = fx.color * plasma::Vector<4, float>(0.1f, 0.1f, 0.1f, 1.0f - progress);
            outline->m_strokeRadius = fx.pixelSize * 0.125f;
            outline->m_fontName = L"resource1.dat";
            outline->setFlags(fx.textFlags);
            outline->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
            plasma::Node *node = m_engine->createNode(0, outline, 0, m_textFxNode, L"");
            node->transformation()->m_translation = plasma::Vector<2, float>(view[0], view[1]) +
                                                    plasma::Vector<2, float>(fx.offsetX, fx.offsetY) +
                                                    plasma::Vector<2, float>(0.0f, fx.rise * progress);
            node->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
            plasma::TextShape *shape = m_engine->createTextShape(fx.text, L"");
            shape->m_color = fx.color * plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f - progress);
            shape->m_pixelSize = fx.pixelSize;
            shape->m_fontName = L"resource1.dat";
            shape->setFlags(fx.textFlags);
            shape->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
            node = m_engine->createNode(0, shape, 0, m_textFxNode, L"");
            node->transformation()->m_translation = plasma::Vector<2, float>(view[0], view[1]) +
                                                    plasma::Vector<2, float>(fx.offsetX, fx.offsetY) +
                                                    plasma::Vector<2, float>(0.0f, fx.rise * progress + 0.0f);
            node->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        }
        fx.age += milliseconds;
        if (fx.age > fx.duration)
            expiredTexts.push_back(it);
    }
    for (std::list<std::list<TextFX>::iterator>::iterator it = expiredTexts.begin(); it != expiredTexts.end(); it++)
        m_textFx.erase(*it);

    NOVA_SPAN_END(UpdTextFx);
    NOVA_SPAN(UpdParticles);
    // Footprints land with each foot (FootTrail.inl), not in host-tick batches.
    if (m_world.m_hasMarketWard) foottrail::step(m_world,m_player,m_particles,milliseconds);
    // The particles (at most 5000): they age, fall (type 4 does not), collide with blocks and spin.
    std::list<std::list<Particle>::iterator> expiredParticles;
    if ((int)m_particles.size() > 5000)
        m_particles.resize(5000);
    for (std::list<Particle>::iterator it = m_particles.begin(); it != m_particles.end(); it++) {
        Particle &particle = *it;
        particle.age += milliseconds;
        // Patch 701: an enemy attack's flight, its patch on the ground or its cord moves itself every frame
        // (FoeAttackFx.h), so a thrown thing is as smooth as the frame rate.
        if (tell::afx::mine(particle.type) && tell::afx::step(*this, particle, milliseconds)) {
            expiredParticles.push_back(it);
            continue;
        }
        if (particle.age >= 0 && !particle.motionDisabled && particle.type != ParticleStationary) {
            // 2.2.16: Nova's drifting effects (NovaFxIds.h) keep their own rise; sparks and droplets fall.
            if (particle.type != ParticleLeaf && particle.type!=ecology::Firefly &&
                (!fx::kind(particle.type) || fx::falls(particle.type)))
                particle.velocity[2] -= milliseconds * 0.001f * ParticleGravity;
            float seconds = milliseconds * 0.001f;
            particle.rotation += seconds * particle.spin;
            // Patch 712 (the player: "I killed this massive hornet, but it didn't collapse into the individual voxels, it
            // kept its body shape"): a piece of a body that begins inside the ground, a wall or a tree (a big body
            // overlaps them) could not move along any axis, so it stopped dead where it was and the body stood as a
            // statue of cubes. Such a piece now works its way up and out first, then falls and lands like the rest.
            const bool buried = particle.collidesWithBlocks && particle.type == ParticleLitCube &&
                m_world.getBlock(particle.position[0], particle.position[1], particle.position[2], 0).isSolid();
            if (buried) {
                if (particle.velocity[2] < 5.0f) particle.velocity[2] = 5.0f;
                particle.position += plasma::Vector<3, Fixed>(seconds * particle.velocity);
            } else if (particle.collidesWithBlocks) {
                // Moved in up to ten steps, axis by axis, stopping at solid blocks (leaves pass leaf and tree
                // blocks); landing stops it.
                plasma::Vector<3, float> step = seconds * particle.velocity;
                int steps = std::min((int)step.length() + 1, 10);
                step *= 1.0f / steps; // the frame's motion in parts
                for (int n = steps; n > 0; n--) {
                    for (int axis = 0; axis < 3; axis++) {
                        particle.position[axis] += Fixed(step[axis]);
                        Block block =
                            m_world.getBlock(particle.position[0], particle.position[1], particle.position[2], 0);
                        if (block.isSolid() && (particle.type != ParticleLeaf ||
                                                (block.blockType() != BlockLeaves && block.blockType() != BlockTree))) {
                            // The motion along the axis stops; landing also stops the spin.
                            particle.position[axis] -= Fixed(step[axis]);
                            particle.velocity[axis] = 0.0f;
                            if (axis == 2) {
                                particle.velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                                particle.spin = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                            }
                        }
                    }
                }
            } else {
                const auto next = particle.position + plasma::Vector<3, Fixed>(seconds * particle.velocity);
                if (m_world.m_livingGeography && m_world.m_marketTerritories >= 7 &&
                    toBlock(next[2]) != toBlock(particle.position[2])) {
                    const plasma::Vector<3, float> travel(next - particle.position);
                    const float distance = travel.length();
                    if (distance > .001f &&
                        m_world.rayLength(particle.position, travel / distance, distance, false, false) < distance - .001f) {
                        expiredParticles.push_back(it);
                        continue;
                    }
                }
                particle.position = next;
                particle.rotation += seconds * particle.spin;
            }
        }
        if (particle.age > particle.lifetime)
            expiredParticles.push_back(it);
    }
    for (std::list<std::list<Particle>::iterator>::iterator it = expiredParticles.begin(); it != expiredParticles.end();
         it++)
        m_particles.erase(*it);

    NOVA_SPAN_END(UpdParticles);
    NOVA_SPAN(UpdPrompt);
    // The lights age and expire.
    std::list<std::list<Light>::iterator> expiredLights;
    for (std::list<Light>::iterator it = m_lights.begin(); it != m_lights.end(); it++) {
        it->age += milliseconds;
        if (it->age > it->duration)
            expiredLights.push_back(it);
    }
    for (std::list<std::list<Light>::iterator>::iterator it = expiredLights.begin(); it != expiredLights.end(); it++)
        m_lights.erase(*it);

    // The upgrade and identifier panels keep the inventory open; a closed inventory closes its side
    // panels.
    if (m_enchantPanel->isVisible() || m_adaptionPanel->isVisible())
        m_inventoryNode->setVisible(true);
    if (!m_inventoryNode->isVisible()) {
        coin_drop::panel()={};
        if (m_boundMerchantId) {
            Creature *seller = m_world.creatureByID(m_boundMerchantId);
            const bool finishedVisit = seller && seller == m_tradeCreature && m_player &&
                m_tradePanel->isVisible() && shopping::canServe(*m_player, *seller);
            closeMerchant();
            if (finishedVisit) {
                if (const wchar_t *line = wollay::rememberedCustomer(m_world, *seller)) {
                    // Start the whole remark once the counter no longer covers the speaker.
                    if (m_livingSpeaker == seller->m_id && m_livingLastLine == line)
                        m_livingLastLine.clear();
                    speakNearby(seller->m_id, line, true);
                }
            }
        }
        m_enchantPanel->setVisible(false);
        m_adaptionPanel->setVisible(false);
    }
    if (m_boundMerchantId) {
        if (activeMerchant()) holdMerchant();
        else closeMerchant();
    }

    // The camera's turn, distance and zoom follow their targets; the turn's rate comes from the camera
    // smoothness option.
    blend(m_cameraRotation, m_targetCameraRotation, milliseconds, pow(0.005f, m_options.cameraSmoothness * 0.01f));
    blend(m_targetCameraDistance, m_cameraDistance, milliseconds, 0.004f);
    blend(m_mapZoom, m_targetMapZoom, milliseconds, 0.004f);

    // A click outside the interface with a carried stack drops one item of it.
    static bool clickWasDown;
    if (m_inputs[InputMouseLeft] && !clickWasDown && m_player->m_inventory.m_cursor.quantity != 0 &&
        m_inventoryNode->isVisible() && !m_tradePanel->isVisible() && !m_engine->getPointerNode()) {
        Interaction drop;
        drop.type = InteractionDrop;
        drop.item = m_player->m_inventory.m_cursor.item;
        m_player->m_interactions.push_back(drop);
        m_player->m_inventory.m_cursor.removeOne();
    }
    clickWasDown = m_inputs[InputMouseLeft];
    static int interactionDelay;
    interactionDelay = std::max(interactionDelay - milliseconds, 0);

    updateNearbySpeech(milliseconds);
    rumors::watch(*this); // 2.2.16: the leads being looked into (saved, shown on arrival, their markers)
    street_talk::update(*this, milliseconds); // 2.2.17: townsfolk talking to each other (StreetTalk.h)
    wollay::abyss::view(*this, milliseconds); // 2.2.39: a heavily weighted traveler's motes (AbyssView.inl)
    endless_tower::view(*this, milliseconds); // 2.2.40: the Endless Tower's wind and storms (EndlessTowerView.inl)

    // A speech bubble without choices moves on to its next text three seconds after the text was read;
    // once its texts are done the bubble closes and forgets its speaker.
    for (int i = 0; i < (int)m_speechWidgets.size(); i++) {
        auto *voice=m_speechWidgets[i];
        const bool listening=voice==m_speechWidgets.back() && m_livingDeliberate && voice->m_creature &&
            voice->m_creature!=m_player && voice->m_dialogIndex+1<int(voice->m_dialogs.size());
        if (listening && voice->m_readTime > voice->getDialogDuration()+45000) {
            clearNearbySpeech();
            continue;
        }
        if (!listening && m_speechWidgets[i]->m_choices.empty() &&
            m_speechWidgets[i]->m_readTime > m_speechWidgets[i]->getDialogDuration() + 3000) {
            m_speechWidgets[i]->m_dialogIndex++;
            m_speechWidgets[i]->m_readTime = 0;
            m_speechWidgets[i]->m_textUncovered = 0;
        }
        if (m_speechWidgets[i]->m_dialogIndex >= (int)m_speechWidgets[i]->m_dialogs.size()) {
            m_speechBubbles[i]->setVisible(false);
            m_speechWidgets[i]->m_creature = 0;
        }
    }
    if (m_dialogWidget->m_choices.empty() && m_dialogWidget->m_readTime > m_dialogWidget->getDialogDuration() + 3000) {
        m_dialogWidget->m_dialogIndex++;
        m_dialogWidget->m_readTime = 0;
        m_dialogWidget->m_textUncovered = 0;
    }
    if (m_dialogWidget->m_dialogIndex >= (int)m_dialogWidget->m_dialogs.size()) {
        m_dialogNode->setVisible(false);
        m_dialogWidget->m_creature = 0;
    }

    // The prompt under the crosshair. A dead player revives. A friendly creature selected for
    // interaction talks (R starts the conversation, or closes a finished one); the player's own pet is
    // ridden (ability 106) with the riding skill. Otherwise the hovered object names its use, unless
    // the player occupies it.
    static bool interactWasDown, pickUpWasDown;
    m_crosshair->setText(L"");
    if (m_player->m_entityData.hp <= 0.0f)
        m_crosshair->setText(controls::prompt("interact", L"Revive"));
    Creature *partner = m_world.creatureByID(m_interactionCreatureId);
    auto *campObject=m_world.object(m_hoveredObject);
    // The supply table can serve through its cook, or as a food preparation
    // surface in an unstaffed camp. The shop retains its usual range checks.
    Creature *tableKeeper=nullptr;
    const bool provisions=campObject && campObject->type==StaticObjectCounter &&
        campObject->unused38>=mine_counter::Mark && campObject->unused38<mine_counter::Mark+town_depths::ThemeCount;
    if(provisions)for(const auto &pair:m_world.m_creatures) {
        auto *seller=pair.second;
        if(!seller || mine_counter::theme(seller->m_entityData.questZone[2])!=campObject->unused38-mine_counter::Mark ||
           std::strcmp(seller->m_entityData.name,"Camp Cook") || !shopping::canServe(*m_player,*seller) ||
           plasma::Vector<3,float>(seller->m_entityData.position-campObject->position).squaredLength()>20.f)continue;
        tableKeeper=seller;
        break;
    }
    const bool campProp=campObject && wollay::isTravelCamp(*campObject);
    const int campRole=campProp?wollay::campRole(*campObject):-1;
    // The light itself is quiet once the traveler has fitted its crystal.
    const bool campControl=campProp && campRole!=wollay::Hearth && campRole!=wollay::FirstBed && campRole!=wollay::SecondBed &&
                           (campRole!=wollay::Lamp || !(campObject->occupantId&wollay::ComfortLantern));
    const auto &campTool=m_player->m_entityData.equipment.special;
    // The pipe, the camp roll and the oath token are special items, so they answer the
    // special-item key (specialUse.tap) like the rod, boat and glider. R stays the talk, trade and
    // object key: a keeper can still be spoken to while a pipe or token is carried.
    const bool clearCampAim=!partner && !campObject;
    // 2.2.39: the lute and the hand drum play the pipe's phrase too (Lifeways.h).
    const int instrumentHeld=lifeway::instrument(campTool);
    const bool campPipe=instrumentHeld!=lifeway::NoInstrument;
    const bool campKit=wollay::campTool(campTool,wollay::CampKit);
    const bool campLesson=campPipe && partner && (wollay::wardRole(*partner)==wollay::Keeper || partner->m_entityData.hostilityType==HostilityPlayer);
    std::wstring toolOffer;
    // 2.2.15: a downed traveler's own prompt, or a held revive on a downed ally (PartyDowned.h).
    const bool downedInput=downed::controls(*this,m_inputs[InputKeyR],milliseconds,
        (!cursorShown || downed::decisionOpen()) && !m_mapOpen && !m_ringMenuOpen,m_inputs[InputKeyR] && !interactWasDown);
    const bool legacyInput=!downedInput && !cursorShown && !m_mapOpen && !m_ringMenuOpen &&
        legacy::controls(*this,partner,m_inputs[InputKeyR] && !interactWasDown,specialUse.tap,&toolOffer);
    const bool campReady=!legacyInput && !cursorShown && !m_mapOpen && !m_ringMenuOpen && player.hp>0;
    const bool campInput=campReady && campControl;
    // 2.2.39: where there are listeners the key strikes up a set instead (Lifeways.h).
    const bool setInput=campReady && !campLesson && lifeway::perform(*this,specialUse.tap,clearCampAim,&toolOffer);
    const bool campToolUse=campReady && !setInput && (campLesson || (clearCampAim && (campPipe || campKit)));
    int campGesture=-1;
    if (campToolUse && clearCampAim && (player.flags&(1<<CreatureFlagOnGround)) &&
        !m_inputs[InputKeyW] && !m_inputs[InputKeyA] && !m_inputs[InputKeyS] && !m_inputs[InputKeyD] &&
        std::abs(m_moveStick[0])<.1f && std::abs(m_moveStick[1])<.1f &&
        player.velocity.squaredLength()<.1f && !player.currentAbility) {
        if (campPipe) campGesture=0;
        else if (cursorRay[2]<-.22f) {
            const int lookX=int((cursorRay[0]+1.f)*4.f);
            const int lookY=int((cursorRay[1]+1.f)*4.f);
            campGesture=1+lookX*9+lookY;
        }
    }
    const bool heldToolHint=m_campToolPause.visible(campGesture,GetTickCount64(),[&] {
        return campPipe || wollay::campGroundAtAim(m_world,*m_player,m_cameraFocus,cursorRay);
    });
    if (campToolUse) {
        if (campLesson) toolOffer=controls::prompt("tool",L"Learn tune");
        else if (heldToolHint) toolOffer=controls::prompt("tool",!campPipe?L"Pitch camp":L"Play");
        if (specialUse.tap) {
            if (campLesson) lifeway::lesson(*this,*partner); // 2.2.39: the keeper's regional song joins the repertoire
            Interaction action;
            action.type=static_cast<InteractionType>(campLesson?wollay::CampLesson:campPipe?wollay::CampPlay:wollay::CampPitch);
            if (wollay::signHomeAction(*this,action)) m_player->m_interactions.push_back(action);
        }
    }
    if (campInput) {
        m_livingInteractionHint=wollay::campPrompt(*campObject,stew::clock(m_world.m_day,m_world.m_time));
        // 2.2.223 (the player: "get rid of [the option card] for things that don't need it"): every camp station
        // acts at once; the host takes the nearest fitting item laid by it, or says what it wants.
        // 2.2.223 (one cooking system): the kettle is a cooking pot. R opens the pot screen, except that a stew
        // already simmering in an old kettle is still ladled out, bowl by bowl, through the host as before.
        const bool pressed=m_inputs[InputKeyR] && !interactWasDown && !cook_pot::isOpen();
        const bool ladle=campRole==wollay::Kettle && campObject->occupantId>0 &&
            stew::ready(campObject->occupantId,stew::clock(m_world.m_day,m_world.m_time));
        if (pressed && campRole==wollay::Kettle && !ladle) {
            cook_pot::open(*this,m_hoveredObject);
        } else if (pressed) {
            Interaction action;
            action.type=InteractionUseObject;
            action.position=m_hoveredObject; action.homeRevision=wollay::campRevision(*campObject);
            if (wollay::signHomeAction(*this,action)) m_player->m_interactions.push_back(action);
        }
    }
    const bool campSlime = partner && !cursorShown && !m_mapOpen && m_player->m_entityData.hp > 0 &&
               partner->m_entityData.hostilityType == HostilityPet && partner->m_entityData.hp > 0 &&
               partner->m_entityData.ownerId == m_player->m_id &&
               partner->m_entityData.race == m_player->m_entityData.equipment.pet.id &&
               (wollay::recordsSlime(m_player->m_entityData.equipment.pet) || wollay::trailPet(m_player->m_entityData.equipment.pet)) &&
               wollay::atCompanionFire(m_world, *m_player);
    {
        // Fireside talk and the campfire rest (2.2.39): by a fire at night the companions settle and talk
        // a little about the road actually behind you; below, the rest that leaves you well rested.
        auto &talk=fireside::conversation();
        auto &firesideTurns=talk.turns;
        const auto now=GetTickCount64();
        if (m_world.m_livingGeography) fireside::note(m_world,*m_player,now);
        const int hour=int(m_world.m_time/World::MillisecondsPerHour);
        const int night=hour<5?m_world.m_day-1:m_world.m_day;
        const bool nightNow=hour>=20 || hour<5;
        // 2.2.39 campfire rest (CampfireRest.h): settling by any campfire (sitting, eating there, or asleep on
        // a bedroll or tent beside one) gathers rest while no fight is on; getting up after a while leaves the
        // traveller well rested. The companions settle by the fire with you (CompanionBehavior.cpp), the music
        // softens to the camp context and the crackle swells (NovaFx.inl). On the night it is ready, a trail pet
        // with a deep bond changes beside the fire into its variant.
        auto &rest=campfire::rest();
        static unsigned long long restTick=0;
        const int restStep=int((std::min)(250ULL,restTick && now>restTick?now-restTick:0ULL));
        restTick=now;
        const long long steady=campfire::steadyNow();
        const auto &me=m_player->m_entityData;
        const bool fighting=m_world.m_livingGeography && fireside::travels().fighting;
        const bool sleeping=me.currentAbility==AbilitySleep;
        const bool settled=me.currentAbility==AbilitySit || sleeping || me.currentAbility==AbilityEat || me.currentAbility==AbilityDrink;
        plasma::Vector<3,Fixed> hearth;
        const bool byFire=m_world.m_livingGeography && me.hp>0 && settled &&
                          wollay::fireWithin(m_world,me.position,sleeping?8.f:5.f,&hearth);
        Creature *restPet=m_world.creatureByID(m_player->m_companionId);
        Item &petItem=m_player->m_entityData.equipment.pet;
        if (restPet && (restPet->m_entityData.hostilityType!=HostilityPet || restPet->m_entityData.hp<=0 ||
            restPet->m_entityData.ownerId!=m_player->m_id || restPet->m_entityData.race!=petItem.id || petItem.category!=ItemCategoryPet ||
            !m_world.inRange(restPet->m_entityData.position,me.position,false,9.f) ||
            (byFire && !wollay::sharesHearth(m_world,*restPet,hearth,10.f)))) restPet=nullptr;
        if (me.hp<=0) campfire::clearSession(rest);
        if (byFire) {
            if (rest.since && rest.hearth!=hearth) campfire::finish(steady);
            if (!rest.since) {
                rest.hearth=hearth; rest.since=now; rest.restMs=0; rest.meal=0; rest.lastEatTime=-1; rest.night=false;
                rest.ownCamp=rest.lantern=rest.bedding=false;
                // A travel camp's own hearth: its lantern and pet bed comforts count for this rest.
                Zone *campZone=m_world.zone(int(hearth[0])/256,int(hearth[1])/256);
                if (campZone && campZone->m_travelCampBase>=0 &&
                    int(campZone->m_objects.size())>=campZone->m_travelCampBase+wollay::CampRoles) {
                    const auto &fire=campZone->m_objects[campZone->m_travelCampBase+wollay::Hearth];
                    if (wollay::isTravelCamp(fire) && fire.position==hearth) {
                        rest.ownCamp=true;
                        const int comforts=wollay::campComforts(campZone->m_objects[campZone->m_travelCampBase+wollay::Lamp]);
                        rest.lantern=(comforts&wollay::ComfortLantern)!=0;
                        rest.bedding=(comforts&wollay::ComfortBedding)!=0;
                    }
                }
            }
            campfire::gather(rest,restStep,nightNow,sleeping,restPet?restPet->m_id:0,fighting);
            // What is eaten or drunk by this fire is the rest's supper.
            if ((me.currentAbility==AbilityEat || me.currentAbility==AbilityDrink) && me.timeSinceAbility>=400 &&
                rest.lastEatTime!=int(me.actionItem.id)+1000*int(me.actionItem.category)) {
                rest.lastEatTime=int(me.actionItem.id)+1000*int(me.actionItem.category);
                rest.meal|=campfire::flavorOf(me.actionItem);
            }
            if (me.currentAbility!=AbilityEat && me.currentAbility!=AbilityDrink) rest.lastEatTime=-1;
        } else if (rest.since) {
            // Polish pass: the traveler remarks on getting up only when this rest left them better off
            // than they already were (not after every short sit while still rested).
            const bool wasRested=campfire::active(steady);
            const int tierBefore=rest.tier;
            const unsigned flavorBefore=rest.flavor;
            const bool earned=campfire::finish(steady);
            const bool better=!wasRested || rest.tier>tierBefore || (rest.flavor&~flavorBefore)!=0;
            const wchar_t *rising=campfire::risingLine(rest.tier,rest.flavor,unsigned(now/1000));
            if (earned && better && rising && *rising && me.hp>0 && !fighting)
                speakNearby(m_player->m_id,rising,true);
        }
        rest.seatedNow=byFire && !fighting && now-rest.since>4000;
        {
            const float target=rest.seatedNow?(nightNow?1.f:.6f):0.f;
            rest.swell+=(target-rest.swell)*(std::min)(1.f,restStep/2500.f);
        }
        campfire::apply(*m_player,restStep,fighting,steady);
        if (!firesideTurns.empty()) {
            Creature *guest=m_world.creatureByID(talk.partner);
            if (!byFire || fighting || me.currentAbility!=AbilitySit || !guest || guest->m_entityData.hp<=0 ||
                guest->m_entityData.ownerId!=m_player->m_id || !m_world.inRange(guest->m_entityData.position,me.position,false,9.f))
                firesideTurns.clear();
            else if (now>=talk.next) {
                const auto turn=firesideTurns.front();
                firesideTurns.erase(firesideTurns.begin());
                speakNearby(turn.companion?talk.partner:m_player->m_id,turn.line,true);
                talk.next=now+5200;
            }
        }
        // The bond: a night rested together by a fire (once a night, twice as deep on a soft pet bed).
        if (byFire && !fighting && restPet && nightNow && rest.sharedMs>=30000 && rest.bondNight!=night &&
            wollay::bondRecord(petItem) && wollay::openBond(petItem)) {
            rest.bondNight=night;
            if (petItem.spirits[wollay::BondNightSlot].level!=night+1) {
                petItem.spirits[wollay::BondNightSlot].level=night+1;
                if (!petItem.spirits[wollay::BondFirstNightSlot].level) petItem.spirits[wollay::BondFirstNightSlot].level=night+1;
                wollay::addBond(petItem,rest.bedding && rest.ownCamp?50:25);
            }
        }
        // The change itself: a trail pet ready for its variant takes it here, in its own words.
        if (byFire && !fighting && restPet && nightNow && rest.sharedMs>=35000 && rest.evolvedNight!=night && firesideTurns.empty()) {
            const auto path=wollay::readyVariant(petItem);
            if (path!=wollay::SlimeForm::Young) {
                rest.evolvedNight=night;
                wollay::becomeVariant(petItem,path,m_world.m_day);
                speakNearby(restPet->m_id,wollay::awakeningLine(path),true);
                const plasma::Vector<4,float> glow[]={{1,1,1,1},{.62f,.88f,1.f,1.f},{1.f,.55f,.22f,1.f},
                                                     {.70f,.74f,1.f,1.f},{1.f,.88f,.52f,1.f}};
                for (int i=0;i<14;++i) {
                    const float a=i*.4488f;
                    Particle mote{};
                    mote.type=ParticleGlow; mote.lifetime=1700+60*(i%5); mote.size=i%3?.09f:.13f;
                    mote.position=restPet->m_entityData.position+plasma::Vector<3,Fixed>(plasma::Vector<3,float>(
                        .55f*std::cos(a),.55f*std::sin(a),-.2f+.05f*(i%4)));
                    mote.startPosition=mote.position;
                    mote.velocity=plasma::Vector<3,float>(-.12f*std::cos(a),-.12f*std::sin(a),.34f+.03f*(i%3));
                    mote.color=glow[int(path)]; mote.matrix.identity(); m_particles.push_back(mote);
                }
                playSound(SoundMagic02,restPet->m_entityData.position,.45f,.86f);
                std::wstring species=m_world.speciesName(restPet->m_entityData.race);
                ui_feel::runes(wollay::bondedName(path,false,species),L"Changed beside the fire",ui_feel::ToneDiscovery);
                rest.remarkNight=night; rest.remarks=1; rest.nextRemark=now+50000;
            }
        }
        // The companion's remarks: a night's rest by the fire brings one short line about the day just walked
        // (or what it remembers), and on a long rest perhaps a second about the road behind or the bond.
        if (rest.remarkNight!=night) { rest.remarkNight=night; rest.remarks=0; rest.nextRemark=0; }
        if (byFire && nightNow && !fighting && firesideTurns.empty() && now>=rest.nextRemark && rest.remarks<2 &&
            rest.restMs>=(rest.remarks?60000:15000) && m_player->m_entityData.hp>0) {
            const unsigned salt=wollay::landHash(unsigned(m_world.m_generationSeed)^0x7065746bu,night,rest.remarks);
            bool said=false;
            // A traveler whose companion gave its last light for them still grieves at some fires:
            // on about half the nights the traveler, not a companion, says the first thing.
            if (!rest.remarks && (legacy::memories(*m_player)&legacy::Parted) &&
                wollay::landHash(unsigned(m_world.m_generationSeed)^0x6d6f726eu,night,1)%2u==0) {
                static constexpr const wchar_t *grief[]={L"I still look for that small light at the edge of the fire.",
                    L"It would have liked this fire.",L"Some nights I forget, and save it a place."};
                speakNearby(m_player->m_id,grief[unsigned(night)%3u],true);
                said=true;
            } else if (restPet && rest.sharedMs>=(rest.remarks?30000:15000) && wollay::bondRecord(petItem) && (!rest.remarks || salt%2u==0)) {
                const std::wstring line=fireside::petRemark(m_world,*m_player,petItem,night,rest.remarks,salt);
                if (!line.empty()) { speakNearby(restPet->m_id,line,true); said=true; }
            }
            ++rest.remarks;
            rest.nextRemark=now+(said?45000+salt%25000u:8000);
        }
        // A hired companion sitting out the night with you talks it over: three or four turns about the
        // day actually behind you (FiresideTalk.inl), played below one bubble at a time, once a night.
        if (byFire && nightNow && !fighting && me.currentAbility==AbilitySit && talk.night!=night && firesideTurns.empty() && rest.restMs>=20000 &&
            (now>=rest.nextRemark || rest.nextRemark-now<=35000) && m_player->m_entityData.hp>0) {
            for (const auto &entry:m_world.m_creatures) {
                const Creature *friendNear=entry.second;
                if (!friendNear || friendNear==m_player || friendNear->m_entityData.hp<=0 ||
                    friendNear->m_entityData.ownerId!=m_player->m_id || friendNear->m_id==m_player->m_companionId ||
                    (friendNear->m_entityData.hostilityType==HostilityPet && friendNear->m_id!=m_player->m_paidGuildCompanion) ||
                    !m_world.inRange(friendNear->m_entityData.position,m_player->m_entityData.position,false,9.f)) continue;
                talk.night=night;
                firesideTurns=fireside::exchange(m_world,*m_player,*friendNear,night);
                talk.partner=friendNear->m_id; talk.next=now;
                break;
            }
        }
    }
    auto *conversation=m_speechWidgets.empty()?nullptr:m_speechWidgets.back();
    // R in a conversation: a line still typing out is finished at once; a finished line gives way
    // to the next. The last line is included while it types (2.2.9): before, R on it fell through
    // to Talk, which asked for the next turn and replaced the line before it could be read.
    const bool nextTurn=conversation && partner && m_livingDeliberate && partner==conversation->m_creature &&
                        !cursorShown && !m_mapOpen && m_player->m_entityData.hp>0 &&
                        conversation->m_dialogIndex<int(conversation->m_dialogs.size()) &&
                        (conversation->m_dialogIndex+1<int(conversation->m_dialogs.size()) ||
                         !conversation->isDialogFinished());
    // An open topic dialog takes R for its choices (LocalConversation.inl).
    // 2.2.17 (NightService.h): a counter knocked open (or asked for in conversation) opens its trade
    // window as soon as the host's answer, the seller's vendor class, arrives.
    if (m_player && !m_tradePanel->isVisible())
        if (const long long counterId=night_service::pending(GetTickCount64()))
            if (Creature *seller=m_world.creatureByID(counterId))
                if (shopping::canServe(*m_player,*seller)) {
                    night_service::clearPending();
                    closeChatMenu(*this);
                    m_interactionCreatureId=counterId;
                    openInteraction();
                }
    const bool mealPickup=partner && !campInput && !legacyInput && !downedInput && !cursorShown &&
        !m_mapOpen && !m_ringMenuOpen && !supply_view::carrying() && player.hp>0 && wollay::cookorders::readyWith(*this,*partner);
    const bool kitchenMenu=partner && !campInput && !cursorShown && !m_mapOpen && !m_ringMenuOpen &&
        !shopping::takingCover(*partner) && cook_give::canOffer(*this,*partner);
    if (updateChatMenu(*this,m_inputs[InputKeyR] && !interactWasDown)) {
    } else if (downedInput) {
        m_crosshair->setText(m_livingInteractionHint);
    } else if (legacyInput) {
        m_crosshair->setText(m_livingInteractionHint.empty()?L"":controls::prompt("interact",m_livingInteractionHint.c_str()));
    } else if(mealPickup) {
        m_crosshair->setText(controls::interactionPrompt("pickup",L"Pick up"));
        if(m_inputs[InputKeyE] && !pickUpWasDown)wollay::cookorders::takeMeal(*this,*partner);
    } else if(nextTurn) {
        m_crosshair->setText(controls::prompt("interact",L"Listen"));
        if(m_inputs[InputKeyR] && !interactWasDown) {
            if(!conversation->isDialogFinished())conversation->m_readTime=conversation->getDialogDuration();
            else {
                ++conversation->m_dialogIndex;
                conversation->m_readTime=conversation->m_textUncovered=0;
            }
        }
    } else if (m_player->m_entityData.hp <= 0.0f) {
        // A fallen traveler's R only revives; the Revive prompt above is not replaced by Talk,
        // Ride or an object's use that the same press would also have triggered.
    } else if (!cursorShown && sea_ships::helmPrompt(*this,m_inputs[InputKeyR] && !interactWasDown)) {
        // 2.2.12: at the wheel of one's own ship, R takes it or lets it go (SeaShipsView.inl).
    } else if (!campInput && partner && !cursorShown && supply_view::forCook(*this,*partner)) {
        // Patch 733: the cook's crate in the traveler's arms, and the cook it is for: R hands it over.
        m_crosshair->setText(controls::interactionPrompt("interact",L"Hand over"));
        if(m_inputs[InputKeyR] && !interactWasDown)supply_view::deliver(*this,*partner);
    } else if (kitchenMenu) {
        m_crosshair->setText(controls::interactionPrompt("interact",L"Talk"));
        // Browsing is local to each customer. Only placing or collecting an order
        // needs the counter on the host. Leave the cook free to finish other orders.
        if(m_inputs[InputKeyR] && !interactWasDown) {
            closeChatMenu(*this);
            if(!openChatMenu(*this,*partner,L"",L""))cook_give::open(*this,*partner);
        }
    } else if (!campInput && partner && !cursorShown && local::resident(partner->m_entityData.questZone[2]) &&
               (partner->m_entityData.questZone[2]&255)>=local::Cook && (partner->m_entityData.questZone[2]&255)<=local::WeaverGuest) {
        m_crosshair->setText(controls::interactionPrompt("interact",L"Talk"));
        if(m_inputs[InputKeyR] && !interactWasDown)reedwake::person(*this,*partner);
    } else if (!campInput && partner && !cursorShown && arena_view::master(*partner)) {
        // Patch 740: the colosseum's Arena Master opens the arena's own screen at once (ArenaView.inl).
        m_crosshair->setText(controls::interactionPrompt("interact",L"Fight"));
        if(m_inputs[InputKeyR] && !interactWasDown)arena_view::open(*this,*partner);
    } else if (!campInput && partner && !cursorShown && choir::callable(*partner)) {
        // Patch 726: the Cloud Parrot, while it still has a verse for this traveler (CloudParrotView.inl).
        m_crosshair->setText(controls::interactionPrompt("interact",L"Talk"));
        if(m_inputs[InputKeyR] && !interactWasDown)choir::ask(*this,*partner);
    } else if (!campInput && partner && serviceAction(*partner) && !travel_ui::carter(m_world,*partner) && !innScreen(m_world,*partner) &&
               !guild::actor(partner->m_entityData.questZone[2]) && !storyActor(partner->m_entityData.questZone[2]) && !cursorShown) {
        m_crosshair->setText(controls::interactionPrompt("interact",controls::verbOf(serviceAction(*partner),L"Trade").c_str()));
        // A tackle keeper passes on one piece of angling lore while you browse.
        // Polish pass: once a day per keeper, not every time the counter is opened.
        static long long tipKeeper=0; static int tipDay=-1;
        if (m_world.m_livingGeography && m_inputs[InputKeyR] && !interactWasDown &&
            (tipKeeper!=partner->m_id || tipDay!=m_world.m_day))
            if (const wchar_t *tip=angling::keeperTip(m_world,*partner)) {
                speakNearby(partner->m_id,tip,true);tipKeeper=partner->m_id;tipDay=m_world.m_day;
            }
    } else if (!campInput && partner && (!guild::dispatchRaven(partner->m_entityData.questZone[2]) ||
                partner->m_entityData.questZone[2]==guild::RavenPerched) && !storyActor(partner->m_entityData.questZone[2]) && !wildlife(*partner) && partner->m_entityData.hostilityType == HostilityFriendlyNpc && !cursorShown) {
        const int portTag=partner->m_entityData.questZone[2];
        const bool shuttered=wollay::portResident(portTag) && partner->m_entityData.classType==ClassNone &&
            !wollay::portCounterHours(portTag&255,m_world.m_time/World::MillisecondsPerHour);
        // 2.2.17 (NightService.h; the player: "all of the shops are asleep", "stall keepers you can't shop
        // from"): R on a sleeping keeper knocks and wakes them and the counter opens for you; a road
        // trader (glass cart, wagon inn) trades from the cart.
        // Patch 727 (the player: sellers stop trading from their homes at night): a keeper in bed or at home
        // for the night is not knocked up (NightService.h shutForNight), so these are only a stall cook
        // or road trader by day; a shuttered port counter is talked to and gives its opening hour.
        const bool sleepingSeller=!shuttered && night_service::closed(m_world,*partner) &&
            partner->m_entityData.currentAbility==AbilitySleep;
        const bool roadSeller=!shuttered && night_service::closed(m_world,*partner) && wollay::pilgrim(portTag);
        // 2.2.222: one short verb (the player: "Pick up (E)" or "Read (E)", not "Interact" for everything).
        m_crosshair->setText(controls::interactionPrompt("interact",
            sleepingSeller ? L"Knock" :
            roadSeller ? L"Trade" : L"Talk"));
        if (m_inputs[InputKeyR] && !interactWasDown && openRepairTalk(*this,*partner)) {
            // Opening the discussion leaves the bench unclaimed.
        } else if (m_inputs[InputKeyR] && !interactWasDown && guild_board::openTalk(*this,*partner)) {
            // 2.2.11: a guild hall's clerk or desk keeper opens the hall's talk menu (GuildMenuView.inl).
        } else if (m_inputs[InputKeyR] && !interactWasDown && sea_ships::openYard(*this,*partner)) {
            // 2.2.12: a port's shipwright opens the yard (SeaShipsView.inl).
        } else if (m_inputs[InputKeyR] && !interactWasDown) {
            // The code asks here too, and ignores the answer.
            if (m_conversationWidget)
                m_conversationWidget->isDialogFinished();
            Interaction talk;
            talk.position = partner->m_entityData.spawnSlot;
            talk.type = InteractionTalk;
            const auto &ward=partner->m_entityData.questZone;
            const bool homeGuard=wollay::wardRole(*partner)==wollay::Guard && m_world.m_livingGeography &&
                ward[0]==int(m_world.m_spawnPoint[0]) && ward[1]==int(m_world.m_spawnPoint[1]);
            if(sleepingSeller || roadSeller) {
                m_player->m_interactions.push_back(shopping::browse(partner->m_id));
                night_service::expect(partner->m_id,GetTickCount64()); // opens when the host answers
            }
            if(sleepingSeller || (country::traveller(ward[2]) && country::rival(country::job(ward[2])))) {}
            else if ((!homeGuard && !guild::actor(ward[2]) && !local::resident(ward[2]) && !wollay::pilgrim(ward[2])) || wollay::signHomeAction(*this,talk))
                m_player->m_interactions.push_back(talk);
            if (sleepingSeller) {
                speakNearby(partner->m_id,night_service::rousedLine(*partner),true);
            } else if (m_conversationWidget && m_conversationWidget->isDialogFinished()) {
                m_conversationWidget->m_creature = 0;
                m_conversationWidget->getNode()->setVisible(false);
                m_conversationWidget = 0;
            } else {
                talkTo(partner, false);
            }
        }
    } else if (campSlime) {
        m_crosshair->setText(controls::prompt("interact", L"Recall"));
        if (m_inputs[InputKeyR] && !interactWasDown) {
            const Item &item = m_player->m_entityData.equipment.pet;
            auto path = wollay::slimeForm(item);
            if (path == wollay::SlimeForm::Young) path = wollay::slimeBattle(m_player->m_entityData.equipment);
            const std::wstring question = L"What do you remember of our travels?";
            if (m_livingSpeaker == m_player->m_id && m_livingLastLine == question)
                speakNearby(partner->m_id,wollay::trailPet(item)?wollay::trailTale(item):wollay::slimeStory(item,path),true);
            else
                speakNearby(m_player->m_id, question, true);
        }
    } else if (!cursorShown && !m_mapOpen && mount_travel::canSaddle(m_world,*m_player,partner)) {
        m_crosshair->setText(controls::prompt("interact", L"Ride"));
        if (m_inputs[InputKeyR] && !interactWasDown) {
            m_player->m_entityData.currentAbility = AbilityRidePet;
            m_player->m_entityData.timeSinceAbility = 0;
        }
    } else {
        Zone::Object *object = m_world.object(m_hoveredObject);
        if (object) {
            const int tag=object->unused38;
            bool offered=false;
            if(rest_seat::usable(*object)) {
                std::wstring rented;
                if(object->type==StaticObjectBed && inn_rental::bedPrompt(*this,*object,rented))
                    offered=!rented.empty() && rest_seat::free(*object,*m_player);
                else offered=rest_seat::free(*object,*m_player);
            } else {
                switch(object->type) {
                case StaticObjectDoor:case StaticObjectBigDoor:case StaticObjectWindow:case StaticObjectChest:
                case StaticObjectCampfire:
                    offered=true;break;
                case StaticObjectRuneStone:case StaticObjectFurnace:case StaticObjectAnvil:case StaticObjectSpinningWheel:
                case StaticObjectLoom:case StaticObjectSaw:case StaticObjectWorkbench:case StaticObjectCustomizationBench:
                    offered=object->occupantId!=m_player->m_id;break;
                case StaticObjectTent:break;
                default:offered=!m_world.m_livingGeography || !tag;break;
                }
            }
            if(tag)offered=offered || provisions || town_depths::worksite(tag) || town_depths::expeditionFixture(tag) || town_depths::poiFixture(tag) ||
                tag==wollay::WardBellRope || country::fitting(tag) || freight::fixture(tag) || // patch 725: no atlas desk
                guild_board::fixture(tag) || guild::surveyFind(tag) || local::tagged(tag) || voices::marked(tag) ||
                ancients::marked(tag) || heights::reachMarked(tag) || wollay::roadOffice(tag) || endless_tower::tagged(tag) ||
                wollay::scarTagged(tag) || wollay::isHome(*object) || wollay::wardStation(tag);
            // 2.2.222: the object's own short verb (a tagged fixture's comes from its label's lead word).
            auto objectVerb=[&](const Zone::Object &o)->std::wstring {
                if(provisions)return tableKeeper?L"Trade":L"Cook";
                const int t=o.unused38;
                if(t) {
                    if(town_depths::worksite(t) || town_depths::expeditionFixture(t) || town_depths::poiFixture(t))
                        return controls::verbOf(town_depths::worksitePrompt(m_world,m_hoveredObject[0],m_hoveredObject[1],m_hoveredObject[2]),L"Use");
                    if(t==wollay::WardBellRope)return L"Ring";
                    if(country::fitting(t))return country::relic(t)?L"Read":L"Check";
                    if(freight::fixture(t))return t==freight::Outlet?L"Check":L"Deliver";
                    if(t==wollay::FoundryPump)return L"Turn";
                    if(t==guild::ArchiveDesk)return L"Copy route";
                    if(guild_board::fixture(t))return L"Read";
                    if(guild::surveyFind(t))return controls::verbOf(guild::surveyFinds[guild::surveyTheme(t)].action,L"Examine");
                    if(local::tagged(t))return controls::verbOf(local::label(t),L"Use");
                    if(voices::marked(t))return controls::verbOf(voices::label(t),L"Examine");
                    if(ancients::marked(t))return controls::verbOf(ancients::label(t),L"Examine");
                    if(heights::reachMarked(t))return L"Read";
                    if(wollay::roadOffice(t))return controls::verbOf(wollay::officeLabel(t,o.occupantId),L"Interact");
                    if(endless_tower::tagged(t))return controls::verbOf(endless_tower::label(t),L"Interact");
                    if(wollay::scarTagged(t))return controls::verbOf(wollay::scarLabel(t,m_world.m_livingGeography?player.level:80),L"Examine");
                    if(wollay::isHome(o))return controls::verbOf(wollay::homeLabel(o),L"Interact");
                    if(wollay::wardStation(t))return t==wollay::InnRoadMapDesk?L"Study":L"Cook";
                }
                if(rest_seat::usable(o))return rest_seat::upright(o)?L"Sit":L"Sleep";
                switch(o.type) {
                case StaticObjectDoor:case StaticObjectBigDoor:case StaticObjectWindow:case StaticObjectChest:
                    return o.active?L"Open":L"Close"; // Alpha: an active door or chest is shut
                case StaticObjectCampfire:return L"Cook";
                case StaticObjectRuneStone:return L"Teleport";
                case StaticObjectFurnace:case StaticObjectAnvil:case StaticObjectSpinningWheel:
                case StaticObjectLoom:case StaticObjectSaw:case StaticObjectWorkbench:return L"Craft";
                case StaticObjectCustomizationBench:return L"Customize";
                default:return L"Examine"; // Alpha's own word for anything else
                }
            };
            // Patch 737: a guest room nobody has let to this traveller says so, with no key to press.
            if(inn_rental::lockedRoom(*this,*object))m_crosshair->setText(L"Locked");
            else if(tag==wollay::FoundryPump && object->active==StaticObjectActive)
                m_crosshair->setText(object->transitionTime<2530?L"Draining the inspection bay":L"Inspection bay drained");
            else if(offered || tag==wollay::FoundryPump)m_crosshair->setText(controls::interactionPrompt("interact",objectVerb(*object).c_str()));
        } else if (!cursorShown && player.hp > 0 && m_hoveredGroundItem[0] >= 0) {
            auto *drop = m_world.item(m_hoveredGroundItem);
            if (drop && drop->availableTo(m_player->m_id, player.name))
                m_crosshair->setText(standPickupPrompt(m_world,*m_player,*drop,m_world.m_livingGeography));
        }
    }

    // A cart-road signpost (RoadSignReading.inl): R reads its arms in a bubble above the post.
    // The reading is held here: it stays at least eight seconds and as long as the traveler
    // stays by the post, and is put back if another line took the nearby bubble meanwhile.
    {
        static roadsign::Reading reading;
        const auto now=GetTickCount64();
        if(m_world.m_livingGeography && !partner && !campObject && m_hoveredObject[0]<0 && m_hoveredGroundItem[0]<0 &&
           !legacyInput && !cursorShown && !m_mapOpen && !m_ringMenuOpen && !m_buildingMode && player.hp>0) {
            if(const auto *post=roadsign::facing(m_world,m_player->m_entityData.position,cursorRay)) {
                m_livingInteractionHint=L"Read";
                if(m_inputs[InputKeyR] && !interactWasDown) {
                    reading={true,post->x,post->y,post->z,roadsign::words(m_world,*post),now+8000};
                    if(speakNearby(m_player->m_id,reading.text,true))m_speechWidgets.back()->m_readTime=0;
                }
            }
        }
        if(reading.active) {
            const float dx=float(reading.x)+.5f-float(player.position[0]),dy=float(reading.y)+.5f-float(player.position[1]);
            const bool beside=dx*dx+dy*dy<8.f*8.f;
            if(m_mapOpen || player.hp<=0 || dx*dx+dy*dy>16.f*16.f || (!beside && now>reading.until) || m_speechWidgets.empty()) {
                reading.active=false;
            } else {
                SpeechWidget *voice=m_speechWidgets.back();
                if(voice->m_creature!=m_player || m_livingLastLine!=reading.text) {
                    if(speakNearby(m_player->m_id,reading.text,true))voice->m_readTime=voice->getDialogDuration();
                }
                if(voice->m_creature==m_player && m_livingLastLine==reading.text) {
                    m_livingFindAnchor={Fixed(reading.x)+.5f,Fixed(reading.y)+.5f,Fixed(reading.z+5)};
                    m_livingSpeechAtFind=true;
                    // Hold the last page open while the traveler stays by the post.
                    if(beside && voice->m_dialogIndex+1>=int(voice->m_dialogs.size()) &&
                       voice->m_readTime>voice->getDialogDuration()+2500)
                        voice->m_readTime=voice->getDialogDuration()+2500;
                }
            }
        }
    }

    // 2.2.18 (BarrowReading.inl): the door of a star vault (the Blue Barrow) or a fallen-star vault.
    // Its name is the prompt; R reads the door in a bubble at the lintel, held like a signpost's,
    // and after dark the stones hum their phrase at once for the one who knocked.
    {
        static barrow::Reading reading;
        const auto now=GetTickCount64();
        if(m_world.m_livingGeography && m_livingInteractionHint.empty() && !partner && !campObject &&
           m_hoveredObject[0]<0 && m_hoveredGroundItem[0]<0 && !legacyInput && !cursorShown && !m_mapOpen &&
           !m_ringMenuOpen && !m_buildingMode && player.hp>0) {
            if(const auto *site=barrow::facing(m_world,m_player->m_entityData.position,cursorRay)) {
                m_livingInteractionHint=controls::verbOf(barrow::prompt(m_world,*site),L"Examine");
                if(m_inputs[InputKeyR] && !interactWasDown) {
                    reading.active=true;reading.x=site->x;reading.y=site->y-4;reading.z=site->z;
                    reading.text=barrow::words(m_world,*site);reading.until=now+9000;
                    reading.humStart=0;reading.played=0;
                    if(site->kind==sky::Site::StarVault && barrow::night(m_world) && !barrow::open(m_world,*site)) {
                        reading.humStart=now+700;reading.song=sky::vaultSong(unsigned(m_world.m_generationSeed),*site);
                    }
                    if(speakNearby(m_player->m_id,reading.text,true))m_speechWidgets.back()->m_readTime=0;
                }
            }
        }
        if(reading.humStart && now>=reading.humStart) {
            const int beat=int((now-reading.humStart)/620);
            if(reading.played<4 && beat>=reading.played) {
                const plasma::Vector<3,Fixed> door(Fixed(reading.x)+.5f,Fixed(reading.y)+.5f,Fixed(reading.z+3));
                playSound(wollay::FieldReedNote,door,.3f,barrow::humPitch(reading.song,reading.played));
                ++reading.played;
            }
            if(reading.played>=4)reading.humStart=0;
        }
        if(reading.active) {
            const float dx=float(reading.x)+.5f-float(player.position[0]),dy=float(reading.y)+.5f-float(player.position[1]);
            const bool beside=dx*dx+dy*dy<9.f*9.f;
            if(m_mapOpen || player.hp<=0 || dx*dx+dy*dy>18.f*18.f || (!beside && now>reading.until) || m_speechWidgets.empty()) {
                reading.active=false;reading.humStart=0;
            } else {
                SpeechWidget *voice=m_speechWidgets.back();
                if(voice->m_creature!=m_player || m_livingLastLine!=reading.text) {
                    if(now<=reading.until && speakNearby(m_player->m_id,reading.text,true))voice->m_readTime=voice->getDialogDuration();
                }
                if(voice->m_creature==m_player && m_livingLastLine==reading.text) {
                    m_livingFindAnchor={Fixed(reading.x)+.5f,Fixed(reading.y)+.5f,Fixed(reading.z+6)};
                    m_livingSpeechAtFind=true;
                    if(beside && voice->m_dialogIndex+1>=int(voice->m_dialogs.size()) &&
                       voice->m_readTime>voice->getDialogDuration()+2500)
                        voice->m_readTime=voice->getDialogDuration()+2500;
                }
            }
        }
    }

    if(campObject && hill::shell(campObject->unused38)) {
        const auto *home=m_world.zone(m_hoveredObject[0],m_hoveredObject[1]);
        if(home && home->m_sleepingHill.heart>=0 &&
           (home->m_objects[home->m_sleepingHill.heart].unused38&7)==hill::Fallen)
            m_livingInteractionHint=(campObject->unused38&1)?L"Listen":L"Brush";
        else m_crosshair->setText(L"");
    }
    // 2.2.223 (the player: the option card is for people only): the guild atlas, the surveyors' old marks and
    // the hill's keystone answer the key at once. A tap does the first thing (copy a route, read the
    // marks); holding the key does the second (leaf back through the signed pages, take a rubbing).
    // The keystone listens on a touch; once its heartbeat has been heard there, the next touch loosens it.
    bool tookFixture=false;
    {
        static struct { plasma::Vector<3,int> at{-1,-1,-1}; unsigned long long down=0; bool live=false; } press;
        const int tag=campObject?campObject->unused38:0;
        const bool atlas=false; // patch 725 (the player: "Told you to remove this"): the hall's atlas desk is a plain table
        const bool marks=campObject && country::relic(tag) && !(m_world.m_livingGeography && m_world.m_marketTerritories>=7);
        const bool keystone=campObject && tag==hill::HeartTag;
        const bool ready=(atlas || marks || keystone) && !partner && !cursorShown && !m_mapOpen && !m_ringMenuOpen &&
                         !legacyInput && !downedInput && player.hp>0;
        const bool held=m_inputs[InputKeyR]!=0;
        if(!ready || press.at!=m_hoveredObject)press.live=false;
        if(ready) {
            tookFixture=true;
            auto send=[&](int revision,unsigned stamp) {
                Interaction use;use.type=InteractionUseObject;use.position=m_hoveredObject;use.homeRevision=revision;use.pickupKey=stamp;
                if(wollay::signHomeAction(*this,use))m_player->m_interactions.push_back(use);
            };
            if(keystone) {
                const bool heard=heardKeystone()==campObject->position;
                m_livingInteractionHint=heard?L"Loosen":L"Listen";
                if(held && !interactWasDown)
                    send(heard?hill::LoosenKeystone:hill::ListenAtHeart,
                         hill::keystoneStamp(m_world.getSeed(),m_hoveredObject[0],m_hoveredObject[1],m_hoveredObject[2]));
            } else {
                const auto now=GetTickCount64();
                if(held && !interactWasDown){press.at=m_hoveredObject;press.down=now;press.live=true;}
                if(press.live && held && now-press.down>=450){press.live=false;send(-1,0u);}
                else if(press.live && !held){press.live=false;send(1,0u);}
                m_crosshair->setText(controls::interactionPrompt("interact",atlas?L"Copy route":L"Read")+L"   "+
                                     controls::interactionPrompt("interact",atlas?L"Read pages":L"Rub",true));
            }
        }
    }
    if (!m_livingInteractionHint.empty()) {
        if (!downedInput && !legacyInput && !cursorShown && !m_mapOpen && player.hp > 0)
            m_crosshair->setText(controls::prompt("interact", m_livingInteractionHint.c_str()));
        m_livingInteractionHint.clear();
    }
    bool tookLadder=false,tookTackle=false,tookPrism=false,tookWagon=false;
    stand_purchase::aimed()=stand_purchase::Offer{};
    // Give the reticle to one available action. Established activities keep their own feedback.
    if (!cursorShown && !m_mapOpen && !m_ringMenuOpen && player.hp>0 && !downedInput) {
        std::wstring line=m_crosshair->getText();
        if(line.empty() && !partner && !campObject && !nextTurn && !campInput && !legacyInput && !m_buildingMode) {
            wonders::Prism prism;
            if(wonders::nearPrism(m_world,*m_player,prism) &&
               focusHit(m_world,m_cameraPosition,cursorRay,m_player->sightPosition(),prism.light,{.38f,.38f,.45f},4.25f)>=0.f) {
                line=controls::interactionPrompt("interact",L"Lift");
                if(m_inputs[InputKeyR] && !interactWasDown) {
                    Interaction a;a.type=InteractionUseObject;a.homeRevision=wonders::LiftPrism;
                    a.position=prism.site;a.pickupKey=unsigned(wonders::occurrence(m_world.m_day,m_world.m_time));
                    if(wollay::signHomeAction(*this,a))m_player->m_interactions.push_back(a);
                    tookPrism=true;
                }
            }
        }
        if(line.empty() && !campInput && !legacyInput && !nextTurn && airways::topRung(m_world,*m_player,cursorRay,false)) {
            line=controls::interactionPrompt("interact",L"Climb");
            if(m_inputs[InputKeyR] && !interactWasDown)tookLadder=airways::topRung(m_world,*m_player,cursorRay,true);
        }
        if(line.empty() && m_hoveredGroundItem[0]>=0) {
            const auto *drop=m_world.item(m_hoveredGroundItem);
            if(drop && drop->availableTo(m_player->m_id,player.name))line=standPickupPrompt(m_world,*m_player,*drop,m_world.m_livingGeography);
        }
        // Patch 733: a cook's crate in the arms is set down with the pick-up key.
        if(line.empty() && supply_view::carrying())line=controls::interactionPrompt("pickup",L"Set down");
        // A display stand's ware under the crosshair (stand_purchase). The crate, barrel or table it
        // rests on may be the hovered piece; its plain "Examine" gives way to the sale.
        if(m_world.m_livingGeography && m_hoveredGroundItem[0]<0 && !partner && !campObject && !nextTurn && !legacyInput &&
           !campInput && !m_buildingMode &&
           (line.empty() || line==controls::interactionPrompt("interact",L"Examine"))) {
            auto &offer=stand_purchase::aimed();
            offer=stand_purchase::find(m_world,*m_player,m_cameraPosition,cursorRay);
            if(offer.valid) {
                const std::wstring name=m_world.createItemName(offer.item);   // patch 725: the ware's name
                const std::wstring verb=name.empty()?std::wstring(L"Inspect"):L"Inspect "+name;   // patch 736: the key opens its card
                line=controls::interactionPrompt("pickup",verb.c_str())+L"  "+death_toll::coinText(offer.cost);
            }
        }
        if(line.empty() && !partner && !campObject && !nextTurn && !legacyInput && !campInput &&
           tackle_menu::place(m_world,*m_player,gear::useState().castable,gear::useState().shoal)!=tackle_menu::Away) {
            // 2.2.223: no tackle card; R casts, winds, strikes or nets at once (SpecialItemUse.inl).
            line=tackle_menu::verb(*this);
            if(!line.empty() && line.find(L'(')==std::wstring::npos)line=controls::interactionPrompt("interact",line.c_str());
            const bool winding=angling::showingTackle(*m_player) && !m_inputs[InputKeyShift];
            int &repeat=gear::useState().windRepeatMs;
            repeat=(std::max)(0,repeat-milliseconds);
            if(m_inputs[InputKeyR] && (!interactWasDown || (winding && !repeat))) {
                tookTackle=tackle_menu::act(*this,cursorRay,m_inputs[InputKeyShift]!=0);
                if(tookTackle)repeat=(m_player->m_rodCue.flags&angling::HasFish)?65:gear::LineRepeatMs;
            } else if(m_inputs[InputKeyR] && winding)tookTackle=true;
            else if(!m_inputs[InputKeyR] && interactWasDown && winding && (m_player->m_rodCue.flags&angling::HasFish))
                tookTackle=tackle_menu::act(*this,cursorRay,false,true);
        }
        if(line.empty() && !toolOffer.empty())line=toolOffer;
        if(line.empty())line=airways::prompt(*this);
        if(line.empty() && !legacyInput && !campInput && !m_buildingMode && travelways::active(m_world) &&
           wagon_ticket::offered(m_world,*m_player,travelways::ride())!=wagon_ticket::None) {
            // 2.2.223: no ticket card. The key boards (the fare is paid as you climb on; the carter
            // says if it is short) or, riding, asks the carter to let you down.
            const auto wagon=wagon_ticket::offered(m_world,*m_player,travelways::ride());
            line=controls::interactionPrompt("interact",wagon==wagon_ticket::Alight?L"Get off":L"Board");
            if(m_inputs[InputKeyR] && !interactWasDown) {
                tookWagon=true;
                auto &ride=travelways::ride();
                if(wagon==wagon_ticket::Board)travel_ui::board(*this);
                else if(!travel_ui::getDown(*this,ride))travel_ui::carterSays(*this,L"Let me find a clear bit of verge.");
                else {
                    ride.state=travelways::Halted;ride.speed=0.f;ride.waitMs=ride.stateMs=0;
                    playSound(SoundStep2,m_player->m_entityData.position,.4f,.8f);
                    travel_ui::carterSays(*this,L"I'll wait here a while.");
                }
            }
        }
        const auto fishing=gear::fishingPrompt(*this,line.empty());
        if(!fishing.empty())line=fishing;
        if(line!=m_crosshair->getText())m_crosshair->setText(line);
    }

    // Each speech bubble follows its speaker: its anchor glides towards the speaker's drawn position
    // (less the pending step height), and the bubble is placed on the screen above the speaker's head.
    for (int i = 0; i < (int)m_speechBubbles.size(); i++) {
        if (!m_speechWidgets[i]->m_creature)
            continue;
        SpeechWidget *voice=m_speechWidgets[i];
        const bool atFind=m_livingSpeechAtFind && voice==m_speechWidgets.back();
        float rise=0.f;
        if(atFind) {
            voice->m_anchorPosition=m_livingFindAnchor;
        } else {
            const float factor=blendFactor(milliseconds,0.02f);
            const auto foot=voice->m_creature->m_drawnPosition -
                plasma::Vector<3,Fixed>(0,0,Fixed(voice->m_creature->m_stepOffset));
            voice->m_anchorPosition+=(foot-voice->m_anchorPosition)*Fixed(factor);
            rise=voice->m_creature->m_entityData.appearance.size[2]*.5f+1.f;
        }
        plasma::Vector<3,float> view=m_viewMatrix*plasma::Vector<3,float>(
            voice->m_anchorPosition+plasma::Vector<3,Fixed>(m_drawOriginX,m_drawOriginY,Fixed(rise)));
        const bool speakingAtStall=voice==m_speechWidgets.back() && m_livingDeliberate &&
            m_boundMerchantId==voice->m_creature->m_id && activeMerchant()==voice->m_creature;
        if (view[2] > 0.0f || speakingAtStall) {
            m_speechBubbles[i]->setVisible(true);
            if(speakingAtStall) {
                auto *bag=m_inventoryNode->widget();
                const auto at=speech_frame::merchantOrigin(float(m_engine->viewportWidth()),float(m_engine->viewportHeight()),
                    bag->viewX(),bag->viewY(),bag->viewWidth(),bag->getViewHeight());
                auto *transform=m_speechBubbles[i]->transformation();
                transform->m_translation=plasma::Vector<2,float>(at.x,at.y)-transform->m_pivot.value();
                transform->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
                continue;
            }
            m_projectionMatrix.transform(view);
            view *= 0.5f * plasma::Vector<3, float>((float)m_engine->viewportWidth(),
                                                    (float)-m_engine->viewportHeight(), 1.0f);
            view += 0.5f *
                    plasma::Vector<3, float>((float)m_engine->viewportWidth(), (float)m_engine->viewportHeight(), 0.0f);
            // In a close room the speaker's head can project above the window.
            // Keep the complete reply readable when the player asked to hear it.
            plasma::Vector<2,float> origin(view[0]-speech_frame::tipX,view[1]-speech_frame::tipY);
            if (voice==m_conversationWidget || (voice==m_speechWidgets.back() && m_livingDeliberate)) {
                origin[0]=speech_frame::readableOrigin(view[0],speech_frame::tipX,speech_frame::width,float(m_engine->viewportWidth()));
                origin[1]=speech_frame::readableOrigin(view[1],speech_frame::tipY,speech_frame::height,float(m_engine->viewportHeight()));
            }
            m_speechBubbles[i]->transformation()->m_translation=origin-m_speechBubbles[i]->transformation()->m_pivot.value();
            m_speechBubbles[i]->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        } else {
            m_speechBubbles[i]->setVisible(false);
        }
    }

    // With the map closed, its teleport selection is cleared.
    if (m_pendingRuneZone[0]>=0) {
        m_world.enterZones();
        wollay::finishRuneTravel(m_world,*m_player,m_pendingRuneZone);
        m_world.leaveZones();
    }
    if (!m_mapOpen) {
        m_worldMap.m_canTeleport = false;
        m_worldMap.m_selectedZone = plasma::Vector<2, int>(-1, -1);
    }
    // R (outside the ring menu) revives a dead player at the respawn point with full hit points, or
    // opens the selected creature's interaction and uses the hovered object: a rune stone opens the
    // map to teleport, the customization bench its panel with the inventory, a crafting station
    // toggles the crafting panel on its tab; anything else is used through the world (or closes a
    // finished conversation).
    if (!mealPickup && !kitchenMenu && !rumors::talkOpen() && !tookWagon && !tookPrism && !tookTackle && !tookLadder && !tookFixture && !nextTurn && !downedInput && !downed::blocksRespawn(*this) && !legacyInput && !legacy::immobilized(*m_player) && !campInput && !campSlime &&
        !(partner && storyActor(partner->m_entityData.questZone[2])) && !m_ringMenuOpen && !cook_pot::isOpen() && m_inputs[InputKeyR] && !interactWasDown) {
        if (m_player->m_entityData.hp <= 0.0f) {
            wollay::markDeath(*this);
            m_player->stopActions();
            // 2.2.9: a true death costs a tenth of the purse (DeathToll.h), charged here once, as
            // the traveler gets up and before the move; the purse is the owner's (as with every
            // purchase) and is saved below. The amount floats over the traveler in the "+N XP" style.
            const int lost = death_toll::toll(m_player->m_inventory.m_copperBalance, m_player->m_entityData.level);
            m_player->m_inventory.m_copperBalance -= lost;
            // The nearest angel statue (SurfaceShrines.h revival; a town's depths wake in that town).
            m_player->m_entityData.position = m_world.respawnPosition(m_player->m_entityData.position);
            if(m_world.m_livingGeography) {
                auto &body=m_player->m_entityData;
                // Up beside the statue, turned away from it.
                plasma::Vector<3, Fixed> statue;
                if (surface_shrines::nearestAngel(m_world, body.position, statue, 1)) {
                    const float ax = float(body.position[0]) - float(statue[0]), ay = float(body.position[1]) - float(statue[1]);
                    if (ax * ax + ay * ay < 400.f && ax * ax + ay * ay > .01f)
                        body.rotation[2] = std::atan2(-ax, ay) * 57.29578f;
                }
                const auto old=shrine_view::at(body.position,m_cameraRotation[0],m_cameraRotation[2],m_cameraDistance);
                const auto view=shrine_view::arrival(m_world,body.position,m_player->sightPosition(),old,false);
                m_cameraRotation=m_targetCameraRotation={view.pitch,0.f,view.yaw};
                m_cameraFocus=body.position;m_player->m_drawnPosition=body.position;
                body.velocity={0,0,0};body.acceleration={0,0,0};body.retreat={0,0,0};
            }
            m_player->m_entityData.hp = m_player->maxHP();
            if (lost) {
                TextFX toll;
                toll.position = m_player->m_entityData.position;
                toll.position[2] += Fixed(m_player->m_entityData.appearance.size[2] * 0.5f + 1.5f);
                toll.color = plasma::Vector<4, float>(1.0f, 0.83f, 0.36f, 1.0f);
                toll.rise = -40.0f;
                toll.duration = 3500;
                toll.textFlags = 1 << plasma::TEXT_CENTER;
                toll.age = 0;
                toll.offsetX = 0.0f;
                toll.offsetY = 0.0f;
                toll.pixelSize = 18.0f;
                toll.text = L"Some of your coin was lost (" + death_toll::coinText(lost) + L")";
                if (m_textFx.size() >= 48)
                    m_textFx.pop_front();
                m_textFx.push_back(toll);
                saveCharacter(m_selectedCharacter, m_player);
            }
        } else {
            const bool expeditionUse=campObject && (town_depths::expeditionFixture(campObject->unused38) || town_depths::worksite(campObject->unused38));
            const bool hostedObject=campObject && (local::tagged(campObject->unused38) || wollay::isHome(*campObject));
            // 2.2.224: a living-world innkeeper's R opens the inn screen (LocalConversation.inl), whose Buy or sell opens the counter.
            // Patch 728 (the player: "Talking to the wagon person opens a broken menu. It shows like a shop inventory but
            // then a regular npc pop up"): a carter's R opens the wagon screen alone; its Trade row opens the counter.
            if(!expeditionUse && !hostedObject && !reedwake::isOpen() &&
               !(partner && (innScreen(m_world,*partner) || travel_ui::carter(m_world,*partner))))openInteraction();
            if (m_hoveredObject[0] >= 0) {
                Zone::Object *object = m_world.object(m_hoveredObject);
                if (object) {
                    if(provisions && object==campObject) {
                        if(tableKeeper) {
                            m_interactionCreatureId=tableKeeper->m_id;
                            openInteraction();
                        } else {
                            m_craftingNode->setVisible(true);
                            m_craftingWidget->setTabIndex(CraftingTabCooking);
                            updateFormulas();
                        }
                    } else if (town_depths::expeditionFixture(object->unused38) || town_depths::worksite(object->unused38)) {
                        // Props can borrow a runestone, chest or lamp model. Only the host operates their tagged job.
                        Interaction use{};
                        use.position=m_hoveredObject;use.type=InteractionUseObject;
                        m_player->m_interactions.push_back(use);
                    } else if (local::tagged(object->unused38)) {
                        reedwake::object(*this,m_hoveredObject,*object);
                    } else if (wollay::isHome(*object)) {
                        cottage_card::open(*this,m_hoveredObject,*object);
                    } else if (guild_board::fixture(object->unused38)) {
                        guild_board::use(*this,*object,m_hoveredObject);
                    } else if (object->unused38 == wollay::InnRoadMapDesk) {
                        // 2.2.6: the innkeeper's road map. The country round the town (seven by
                        // seven zones) is copied onto the traveler's own map, which opens.
                        const int before=m_worldMap.getDiscovered();
                        const int zx=int(object->position[0])/BlocksPerZone,zy=int(object->position[1])/BlocksPerZone;
                        for(int dx=-3;dx<=3;++dx) for(int dy=-3;dy<=3;++dy) m_worldMap.discover(zx+dx,zy+dy);
                        if(m_worldMap.getDiscovered()>before)
                            speakNearby(m_player->m_id,L"I'll copy the roads round here onto my own map.",true);
                        m_mapOpen = true;
                    } else if (heights::reachMarked(object->unused38)) {
                        // 2.2.40: a sky reach's inscription (WollayHeights.h) is read where it stands, on this
                        // peer: the words are generated with the zone, so no host answer is needed. A myth
                        // of the meridian astronomers joins the Chronicle (layer 2, myths 6 and 7).
                        int myth=-1;
                        if (m_world.canTouch(m_player->sightPosition(),*object,5.f)) {
                            const wchar_t *words=heights::reachWords(object->unused38,myth);
                            if(myth==7) {
                                Interaction use;use.type=InteractionUseObject;use.position=m_hoveredObject;use.pickupKey=unsigned(m_world.getSeed());
                                if(wollay::signHomeAction(*this,use))m_player->m_interactions.push_back(use);
                            }
                            speakNearby(m_player->m_id,words,true);
                            if (myth>=0 && nova::active(nova::FieldRecord)) {
                                const auto &p=m_player->m_entityData.position;
                                nova::fire(nova::FieldRecord,0,{&m_world,m_player,nullptr,this},
                                    {{"record","myth"},{"layer",2},{"marks",myth},{"day",m_world.m_day},
                                     {"px",int(p[0])},{"py",int(p[1])},{"pz",int(p[2])}});
                            }
                        }
                    } else if (object->type == StaticObjectRuneStone && !hill::heart(object->unused38) && !hill::shell(object->unused38) &&
                               !ancients::marked(object->unused38) && !wollay::scarTagged(object->unused38) && // 2.2.39: not the Abyss's shrines
                               !endless_tower::tagged(object->unused38) && // 2.2.40: nor the Endless Tower's crystals
                               // Patch 712 (the player: "when i interact it opens the map but it doesn't do anything"): nor a
                               // dungeon place's own stone, which only borrows the rune stone's shape.
                               !town_depths::poiFixture(object->unused38) && !town_depths::worksite(object->unused38) &&
                               !town_depths::expeditionFixture(object->unused38)) {
                        m_mapOpen = true;
                        m_worldMap.m_canTeleport = true;
                    } else if (object->type == StaticObjectCustomizationBench) {
                        // 2.2.15: the bench's tag says whether it also adapts (CustomizationBench.h).
                        if (!m_voxelPanel->isVisible()) {
                            m_voxelWidget->open(object->unused38);
                            m_inventoryWidget->setTabIndex(InventoryTabEquipment);
                        }
                        m_voxelWidget->cancelUpgrade();
                        m_voxelPanel->setVisible(!m_voxelPanel->isVisible());
                        m_inventoryNode->setVisible(m_voxelPanel->isVisible());
                    } else if(object->unused38==hill::HeartTag || object->unused38==guild::ArchiveDesk ||
                              (country::relic(object->unused38) && !(m_world.m_livingGeography && m_world.m_marketTerritories>=7))) {
                        // 2.2.223: answered by the tap-or-hold block above (no card).
                    } else if (object->type == StaticObjectCampfire && object->unused38 == wollay::InnStewPot) {
                        // 2.2.223 (the player: "it should just open up the cooking pot screen"): a real cooking pot
                        // (the inn's stew pot; the camp kettle opens it in the camp block) opens the pot screen.
                        // Polish (the player: "All campfires aren't supposed to function the way cooking pots are...
                        // Make campfires just the crafting/cooking station"): a plain campfire falls through
                        // to Alpha's crafting window on its Cooking tab below.
                        m_craftingNode->setVisible(false);
                        cook_pot::open(*this, m_hoveredObject);
                    } else if (!wollay::castingMould(object->unused38) && !ancients::marked(object->unused38) &&
                               (object->type == StaticObjectCampfire ||
                               object->type == StaticObjectFurnace || object->type == StaticObjectAnvil ||
                               object->type == StaticObjectSaw || object->type == StaticObjectWorkbench ||
                               object->type == StaticObjectSpinningWheel || object->type == StaticObjectLoom)) {
                        m_craftingNode->setVisible(!m_craftingNode->isVisible());
                        switch (object->type) {
                        case StaticObjectCampfire:
                            m_craftingWidget->setTabIndex(CraftingTabCooking);
                            break;
                        case StaticObjectFurnace:
                        case StaticObjectSpinningWheel:
                        case StaticObjectSaw:
                            m_craftingWidget->setTabIndex(CraftingTabMaterials);
                            break;
                        }
                        updateFormulas();
                    } else if (inn_rental::lockedRoom(*this, *object)) {
                        // Patch 737 (the player: "make it so you can't go into the rooms unless you buy one"): a guest
                        // room's door stays shut to anyone who has not rented that room for the night.
                        speakNearby(m_player->m_id, L"Locked. The keeper lets rooms at the front desk.", true);
                    } else {
                        // The code asks here too, and ignores the answer.
                        if (m_conversationWidget)
                            m_conversationWidget->isDialogFinished();
                        Interaction use;
                        use.position = m_hoveredObject;
                        use.type = InteractionUseObject;
                        // 2.2.11: the rented room's token with the use of the guest's own bed.
                        if (wollay::inns::bed(object->unused38))
                            use.homeRevision = inn_rental::token(*this, *object);
                        // 2.2.223: at the climbers' wall a further touch reads the next rubbing (EndlessTowerView.inl).
                        if (endless_tower::tagged(object->unused38))
                            endless_tower::shapeUse(*this, object->unused38, m_hoveredObject, use);
                        const bool council=wollay::roadOffice(object->unused38) && (object->unused38&255)==wollay::Council;
                        if ((!council && object->unused38!=wollay::FoundryPump && !wollay::isHome(*object) && !wollay::scarTagged(object->unused38) && !voices::marked(object->unused38) && !ancients::marked(object->unused38) && !local::tagged(object->unused38) && !guild::surveyFind(object->unused38) && !endless_tower::tagged(object->unused38)) ||
                            wollay::signHomeAction(*this,use))
                        {
                            if(m_world.m_client && rest_seat::free(*object,*m_player)) {
                                m_player->m_seatRequest=m_hoveredObject;m_player->m_seatRequestedAt=unsigned(m_world.getClock());
                            }
                            m_player->m_interactions.push_back(use);
                        }
                        if (m_conversationWidget && m_conversationWidget->isDialogFinished()) {
                            m_conversationWidget->m_creature = 0;
                            m_conversationWidget->getNode()->setVisible(false);
                            m_conversationWidget = 0;
                        } else if (object->unused38!=wollay::FoundryPump && object->unused38!=wollay::WardBellRope && !wollay::isHome(*object) && !wollay::roadOffice(object->unused38) && !country::fitting(object->unused38) && !freight::fixture(object->unused38) && !voices::marked(object->unused38) && !ancients::marked(object->unused38) && !local::tagged(object->unused38) && !guild::surveyFind(object->unused38) && object->unused38!=guild::ArchiveDesk) {
                            useObject(object, false);
                        }
                    }
                }
            }
        }
    }
    // E picks up the hovered item if the player can carry it. With the ring menu open E uses the
    // selected item instead, so it no longer also lifts whatever lies at the traveler's feet.
    // Patch 733: with a cook's crate in the arms the key sets it down and lifts or buys nothing else.
    if (mealPickup) {
        m_hoveredGroundItem={-1,-1,0};
    } else if (supply_view::carrying()) {
        if (m_inputs[InputKeyE] && !pickUpWasDown && !m_ringMenuOpen) supply_view::setDown(*this);
        m_hoveredGroundItem = plasma::Vector<3, int>(-1, -1, 0);
        stand_purchase::aimed().valid = false;
    }
    if (m_inputs[InputKeyE] && !pickUpWasDown && !m_ringMenuOpen && !ware_card::busy() && m_hoveredGroundItem[0] >= 0) {
        Zone::ZoneItem *groundItem = m_world.item(m_hoveredGroundItem);
        if (groundItem && groundItem->availableTo(m_player->m_id, player.name)) {
            // A stand's produce is bought where it lies (MarketProduceDisplay.h standPrice), within the same
            // reach the pickup itself needs. Patch 736: the key opens the ware's card (WareCard.h), whose
            // Buy button takes the coins and lifts it; nothing is paid by the key alone.
            const int standCost=m_world.m_livingGeography?wollay::farm::standPrice(*groundItem):0;
            const bool standNear=plasma::Vector<3,float>(groundItem->position-m_player->m_entityData.position).squaredLength()<=16.f;
            if (standCost) {
                if(standNear)ware_card::openGround(*this,m_hoveredGroundItem,*groundItem);
            } else if (m_player->canTakeItem(groundItem->item)) {
                ware_card::lift(*this,m_hoveredGroundItem,*groundItem);
            } else {
                playSound(SoundHumanVoice01, m_player->m_entityData.position, 1.0f, 1.0f);
            }
        }
    }
    // Patch 700: E on a display stand's ware (stand_purchase). Patch 736 (the player: "instead of it being
    // instant purchase with e, it should like open a window with more details on the item with the
    // spinning model"): the key opens the ware's card; its Buy button pays and takes it.
    else if (m_inputs[InputKeyE] && !pickUpWasDown && !m_ringMenuOpen && !ware_card::busy() && !mealPickup && m_hoveredGroundItem[0] < 0 && stand_purchase::aimed().valid) {
        ware_card::open(*this,stand_purchase::aimed());
        stand_purchase::aimed()=stand_purchase::Offer{};
    }
    // T calls the companion.
    static bool callWasDown;
    if (m_inputs[InputKeyT] && !callWasDown) {
        Interaction call;
        call.type = InteractionCallCompanion;
        m_player->m_interactions.push_back(call);
    }

    // Gliding pulls the player forward along its horizontal course and sideways by its bank (rotation
    // y); otherwise there is no extra acceleration.
    if (m_player->isGliding()) {
        plasma::Vector<3, float> course = m_player->m_entityData.velocity;
        course[2] = 0.0f;
        if (course.squaredLength() > 0.0f) {
            course.normalize();
            plasma::Vector<3, float> side = plasma::Vector<3, float>(0.0f, 0.0f, 1.0f).cross(course);
            blend(m_player->m_entityData.acceleration, course * GliderAcceleration, milliseconds, 0.001f);
            m_player->m_entityData.acceleration -= side * m_player->m_entityData.rotation[1] * 0.05f;
        }
    } else {
        m_player->m_entityData.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    }
    // The look stick turns the camera like the mouse (cubed, so small deflections turn slowly).
    if (m_lookStick.squaredLength() != 0)
        handleMouseMove(pow(m_lookStick[0] * (1.0f / 32768.0f), 3.0f) * milliseconds,
                        -(pow(m_lookStick[1] * (1.0f / 32768.0f), 3.0f) * milliseconds));
    // The ring menu acts on a direction only after all were released once since it opened; W or S
    // close it.
    static bool ringMenuReleased;
    if (!m_ringMenuOpen)
        ringMenuReleased = false;
    if (m_inputs[InputKeyW] || m_inputs[InputKeyS])
        m_ringMenuOpen = false;

    // The path-following switch is never set.
    static bool followingPath;
    if (m_buildingMode) {
        // Build mode : R queues a build interaction.
        if (m_inputs[InputKeyR] && !interactWasDown) {
            Interaction build;
            build.type = InteractionBuild;
            m_player->m_interactions.push_back(build);
        }
    } else if (m_ringMenuOpen) {
        // The ring menu: A or the stick's left and D or its right step the selection (sound 85), repeating
        // every 200 ms while held; the selected stack's count and name show; R or E use it, unless its
        // level is above the player's (sound 50).
        static int leftRepeat;
        static int rightRepeat;
        bool left = m_inputs[InputKeyA] || m_moveStick[0] < 0;
        bool right = m_inputs[InputKeyD] || m_moveStick[0] > 0;
        if (!left)
            leftRepeat = 0;
        if (!right)
            rightRepeat = 0;
        if (!left && !right)
            ringMenuReleased = true;
        const int beforeSelection=m_ringMenuSelection;
        if (ringMenuReleased) {
            if (left && leftRepeat <= 0) {
                m_ringMenuSelection--;
                leftRepeat = 200;
                playSound(SoundMenuSelect, m_cameraPosition, 1.0f, 1.0f);
            }
            if (right && rightRepeat <= 0) {
                m_ringMenuSelection++;
                rightRepeat = 200;
                playSound(SoundMenuSelect, m_cameraPosition, 1.0f, 1.0f);
            }
            leftRepeat = std::max(leftRepeat - milliseconds, 0);
            rightRepeat = std::max(rightRepeat - milliseconds, 0);
        }
        std::vector<plasma::Vector<2, int>> menuItems = collectUsableItems();
        if (!menuItems.empty()) {
            const auto slot=menuItems[belt::ring(m_ringMenuSelection,int(menuItems.size()))];
            if(beforeSelection!=m_ringMenuSelection && m_player->m_playerData)
                m_player->m_playerData->quickChoice=m_player->m_inventory.m_inventoryTabs[slot[0]][slot[1]].item;
            std::wstringstream text;
            int stocked=0;
            belt::find(m_player->m_inventory,m_player->m_entityData.level,m_player->m_inventory.m_inventoryTabs[slot[0]][slot[1]].item,&stocked);
            text << stocked;
            m_selector->setText(L"count", text.str(), true);
            text.str(L"");
            text << m_world.createItemName(m_player->m_inventory.m_inventoryTabs[slot[0]][slot[1]].item);
            text << gear_level::tag(m_player->m_inventory.m_inventoryTabs[slot[0]][slot[1]].item);
            m_selector->setText(L"name", text.str(), true);
            if ((m_inputs[InputKeyR] && !interactWasDown) || (m_inputs[InputKeyE] && !pickUpWasDown)) {
                // Patch 752: food and potions are taken at any level (Alpha refused one above the traveler's).
                {
                    auto &stack=m_player->m_inventory.m_inventoryTabs[slot[0]][slot[1]];
                    if(m_player->m_playerData)m_player->m_playerData->quickChoice=stack.item;
                    useItem(&stack);
                    m_ringMenuOpen = false;
                }
            }
        } else {
            m_selector->setText(L"count", L"", true);
        }
    } else if (rumors::talkOpen()) {
        // 2.2.16: the townsfolk's topics card holds the player still as Alpha's choice dialog did; W/S move
        // its highlight (LocalConversation.inl updateChatMenu).
    } else if (m_conversationWidget && m_conversationWidget->getNode()->isVisible() &&
               !m_conversationWidget->m_choices.empty()) {
        // 0x497f27: a conversation with choices holds the player still;
        // once its text is out, A and D (on their press) move the
        // highlight round the choices (sound 54).
        static bool choiceLeftWasDown;
        static bool choiceRightWasDown;
        if (m_conversationWidget->isDialogFinished()) {
            if (m_inputs[InputKeyA] && !choiceLeftWasDown) {
                SpeechWidget *conversation = m_conversationWidget;
                conversation->m_hoveredChoice =
                    (int)((conversation->m_hoveredChoice + conversation->m_choices.size() - 1) %
                          conversation->m_choices.size());
                playSound(SoundLever, m_cameraPosition, 1.0f, 1.0f);
            }
            if (m_inputs[InputKeyD] && !choiceRightWasDown) {
                m_conversationWidget->m_hoveredChoice =
                    (m_conversationWidget->m_hoveredChoice + 1) % m_conversationWidget->m_choices.size();
                playSound(SoundLever, m_cameraPosition, 1.0f, 1.0f);
            }
        }
        choiceLeftWasDown = m_inputs[InputKeyA];
        choiceRightWasDown = m_inputs[InputKeyD];
    } else if (!(m_chatWidget && m_chatWidget->m_typeboxActive) && m_player->m_entityData.stunTime <= 0) {
        // Path following: every 32 ms of the world clock the path search runs up to ten more rounds (until
        // the path is long or reaches its goal), then the player follows it, aiming at the next block's
        // centre.
        if (followingPath) {
            if ((m_world.getClock() - milliseconds) / 32 != m_world.getClock() / 32) {
                m_world.finishPathSearch(m_player);
                for (int i = 0; i < PathSearchRoundsPerUpdate; i++) {
                    if ((int)m_player->m_path.size() > PathSearchLengthLimit)
                        break;
                    if (!m_player->m_path.empty() &&
                        m_player->m_path.back() == plasma::Vector<3, int>(m_player->m_pathGoal))
                        break;
                    m_world.continuePathSearch(m_player);
                    m_world.finishPathSearch(m_player);
                }
            }
            m_player->m_entityData.setToggles((1 << CreatureToggleFaceAim), false);
            if (!m_world.followPath(m_player, milliseconds) && !m_player->m_path.empty()) {
                m_player->m_entityData.setToggles((1 << CreatureToggleFaceAim), true);
                m_player->m_entityData.attackRotation = plasma::Vector<3, float>(
                    plasma::Vector<3, Fixed>(m_player->m_path.back()) +
                    plasma::Vector<3, Fixed>(Fixed(0.5), Fixed(0.5), Fixed(0.5)) - m_player->m_entityData.position);
            }
        } else {
            // Otherwise the keys move the character unless a menu screen is open. Toggle bits: faceAim (4)
            // while an attack lasts, fastMovement (0x40) with Space while gliding with stamina left, else
            // while Shift is up; climbing (1) with Control.
            if (!m_startScreen->isVisible() && !m_characterCreationScreen->isVisible() &&
                !m_worldCreationScreen->isVisible() && !m_characterListScreen->isVisible() &&
                !m_connectScreen->isVisible() && !m_worldListScreen->isVisible() &&
                !downed::holdsStill(*this)) // 2.2.15: a reviver holds still (PartyDowned.h)
                moveCharacter(milliseconds);
            m_player->m_entityData.setToggles((1 << CreatureToggleFaceAim), false);
            if (m_player->m_entityData.binaryToggles.gliding &&
                !(m_player->m_entityData.flags & (1 << CreatureFlagOnGround)))
                m_player->m_entityData.setToggles((1 << CreatureToggleFastMovement),
                                                  m_player->m_stamina > 0.0f ? m_inputs[InputKeySpace] : false);
            // 2.2.15: Shift dashes now (GameControllerMovement.cpp); Alpha's Shift walk (with its heading
            // aim and no crosshair) stays only for a player who moved the dash off Shift.
            // 2.2.16 (the player: "Make ctrl walk and left alt the sneak button. If you hold both left alt and
            // ctrl, you should crawl"): Ctrl walks at Alpha's walking pace, aiming and attacking as
            // usual; a crawl always walks.
            const bool walkHeld = m_inputs[InputKeyShift] && controls::binding("dash") != VK_SHIFT;
            const bool ctrlWalk = !m_player->m_journey.hookViewMs && m_inputs[InputKeyControl] && !(controls::sneakHeld() && skill_tree::canSneak(*m_player)) &&
                                  !cursorShown && !m_buildingMode;
            const bool slowWalk = walkHeld || ctrlWalk || combat_moves::crawling(*m_player);
            if (!(m_player->m_entityData.binaryToggles.gliding &&
                  !(m_player->m_entityData.flags & (1 << CreatureFlagOnGround))))
                m_player->m_entityData.setToggles((1 << CreatureToggleFastMovement), !slowWalk);
            if (!walkHeld) {
                unsigned char ability = m_player->m_entityData.currentAbility;
                if (ability != AbilityPresentItem && ability != AbilitySit && ability != AbilityRidePet &&
                    ability != AbilitySailBoat && ability != AbilityTeleportToCity && ability != AbilityOfferPetFood &&
                    ability != AbilityHealingStream && ability != AbilitySleep && ability != AbilityDrink &&
                    ability != AbilityEat && ability != AbilitySneak && ability != AbilitySwirlStrike) {
                    if (m_player->m_entityData.timeSinceAbility < m_player->attackDuration() + AimHoldTime ||
                        m_player->m_entityData.currentAbility == AbilityChargedShot ||
                        m_player->m_entityData.currentAbility == AbilitySalvo ||
                        m_player->m_entityData.currentAbility == AbilityChargeBoomerang ||
                        m_player->m_entityData.currentAbility == AbilityBlock ||
                        m_player->m_entityData.currentAbility == AbilityChargeFireball ||
                        m_player->m_entityData.currentAbility == AbilityMonsterCharge ||
                        m_player->m_entityData.currentAbility == AbilityCrush ||
                        m_player->m_entityData.currentAbility == AbilitySwirl ||
                        m_player->m_entityData.currentAbility == AbilitySupportRay ||
                        m_player->m_entityData.currentAbility == Ability35) {
                        if (m_player->m_entityData.currentAbility != AbilityFireExplosion &&
                            m_player->m_entityData.currentAbility != AbilityExplosion &&
                            m_player->m_entityData.currentAbility != AbilityLava &&
                            m_player->m_entityData.currentAbility != AbilitySummon)
                            m_player->m_entityData.setToggles((1 << CreatureToggleFaceAim), true);
                        m_player->m_entityData.setToggles((1 << CreatureToggleFastMovement), false);
                    }
                }
            }
            // 2.2.15: the sneak key (AbilitySneak: Alpha's crouch, slower, harder to notice; CombatMoves.h).
            // 2.2.16: Left Alt sneaks and Alt + Ctrl crawls (lower, very slow, quieter; CrawlMark). Let go
            // while standing, the sneak or crawl holds until the player moves without the keys. Ctrl
            // alone walks, and still climbs as in Alpha when pushed into a wall or held at one in the air;
            // walking along a wall does not climb it, nor does a crawl.
            {
                auto &me = m_player->m_entityData;
                // 2.2.18 (the player: "sneaking ... acquired from the skill tree ... just for rogues"): only a rogue who
                // learned Sneak sneaks; Crawl is a later rogue node (SkillTreeFx.h). For anyone else the key does nothing.
                const bool sneakKey = controls::sneakHeld() && !cursorShown && !m_buildingMode && skill_tree::canSneak(*m_player);
                // Not in build mode (Ctrl lowers the piece) nor with the special item (Ctrl + it cuts a line).
                const bool ctrl = !m_player->m_journey.hookViewMs && m_inputs[InputKeyControl] && !cursorShown && !m_buildingMode && !controls::toolHeld();
                const bool atWall = (me.flags & (1 << CreatureFlagAtWall)) != 0;
                const bool grounded = (me.flags & (1 << CreatureFlagOnGround)) != 0;
                const float pushX = me.acceleration[0], pushY = me.acceleration[1];
                const float push = std::sqrt(pushX * pushX + pushY * pushY);
                const bool intoWall = atWall && push > 0.1f &&
                    pushX * m_player->m_wallNormal[0] + pushY * m_player->m_wallNormal[1] < -0.35f * push;
                // 2.2.39: a rider on a rope ladder or a zipline keeps the climbing pose (AirWays.h).
                // Patch 712: a wall just jumped off is out of reach for a moment (WallJump.h).
                const bool climb = (!m_player->m_journey.hookViewMs && m_inputs[InputKeyControl] && !sneakKey && atWall && wall_jump::letGo <= 0 &&
                                   (intoWall || !grounded || me.binaryToggles.climbing)) || airways::hanging(*m_player);
                me.setToggles((1 << CreatureToggleClimbing), climb);
                const bool moving = m_inputs[InputKeyW] || m_inputs[InputKeyS] || m_inputs[InputKeyA] ||
                                    m_inputs[InputKeyD] ||
                                    m_moveStick[0] * m_moveStick[0] + m_moveStick[1] * m_moveStick[1] != 0;
                auto &moves = m_player->m_moves;
                const bool wantCrawl = sneakKey && ctrl && skill_tree::canCrawl(*m_player);
                const bool barred = climb || (me.flags & (1 << CreatureFlagInWater)) || me.binaryToggles.gliding;
                if (sneakKey && !barred && grounded && combat_moves::sneakMayStart(*m_player)) {
                    if (!smoke_cover::hidden(*m_player)) m_player->m_stealth = 0.f;
                    me.currentAbility = AbilitySneak;
                    // Already past its own duration: an attack may start at once, and the rogue's
                    // Sneak skill does not go on cooldown. The crawl's clock sits past CrawlMark.
                    me.timeSinceAbility = wantCrawl ? combat_moves::CrawlMark : 100000;
                    moves.keySneak = true;
                    moves.sneakLatched = false;
                } else if (moves.keySneak && me.currentAbility == AbilitySneak) {
                    if (barred) {
                        me.currentAbility = AbilityNone;
                        me.timeSinceAbility = m_player->attackDuration() + 1;
                        moves.keySneak = false;
                    } else if (sneakKey) {
                        // Held: Alt sneaks, Alt + Ctrl crawls (switching either way at once).
                        moves.sneakLatched = false;
                        if (wantCrawl != combat_moves::crawling(*m_player))
                            me.timeSinceAbility = wantCrawl ? combat_moves::CrawlMark : 100000;
                    } else {
                        // Count actual steps after release, not time spent waiting in cover.
                        if (!moves.sneakLatched) {
                            moves.sneakLatched = true;
                            moves.sneakReleasedMs = 0;
                        } else if (moving) {
                            moves.sneakReleasedMs = (std::min)(100000, moves.sneakReleasedMs + milliseconds);
                        }
                        if (moving && moves.sneakReleasedMs > 1250) {
                            me.currentAbility = AbilityNone;
                            me.timeSinceAbility = m_player->attackDuration() + 1;
                            moves.keySneak = false;
                            moves.sneakLatched = false;
                        }
                    }
                    // A long sneak's clock stays clear of the crawl mark.
                    if (me.currentAbility == AbilitySneak && !combat_moves::crawling(*m_player) &&
                        me.timeSinceAbility > 50000000)
                        me.timeSinceAbility = 100000;
                }
                if (me.currentAbility != AbilitySneak) {
                    moves.keySneak = false;
                    moves.sneakLatched = false;
                }
            }
        }
    }
    // 2.2.10: on the creation screens the body faces the camera. The faceAim toggle set just above
    // (Alpha's aim hold while timeSinceAbility < attackDuration + 200) makes World::update turn the
    // body toward m_drawnAim within a few milliseconds, and the aim (attackRotation = aimPoint -
    // position, below) points along the camera's look, so the menu character always ended up with
    // its back to the camera, whatever yaw the camera or the body were given. Here the aim is off and
    // the yaw is set after it; World::update keeps a still body's yaw (it turns only to aim or motion).
    if (m_characterCreationScreen->isVisible() || m_worldCreationScreen->isVisible()) {
        m_player->m_entityData.setToggles((1 << CreatureToggleFaceAim), false);
        m_player->m_entityData.rotation[2] =
            (menu_backdrop::live().load() ? menu_backdrop::faceYaw(m_world) + menu_backdrop::turn() : m_targetCameraRotation[2]);
    }

    NOVA_SPAN_END(UpdPrompt);
    NOVA_SPAN(UpdPicking);
    // Picking. The aim point is where the cursor ray from the camera's focus meets the terrain (within
    // 60 blocks; 100 blocks out when it meets nothing). The cursor is the screen's centre: whatever
    // box projects onto all four sides of it is under the cursor, the nearest one to the camera wins.
    // Failing that, the nearest creature, object and item within four blocks of the player are picked.
    plasma::Vector<3, Fixed> aimPoint = m_cameraFocus + plasma::Vector<3, Fixed>(cursorRay * 100.0f);
    m_objectiveNode->setVisible(false);
    float rayDistance = m_world.rayLength(m_cameraFocus, cursorRay, 60.0f, false, true);
    if (rayDistance >= 0.0f)
        aimPoint = m_cameraFocus + plasma::Vector<3, Fixed>(rayDistance * cursorRay);
    m_target = 0;
    unused8006d4 = 0;
    m_interactionCreatureId = 0;
    m_hoveredObject = plasma::Vector<3, int>(-1, -1, 0);
    m_hoveredGroundItem = plasma::Vector<3, int>(-1, -1, 0);
    // Only item pickup has a proximity fallback. All R actions use the same named reticle target.
    plasma::Vector<3, int> closeItem(-1, -1, 0);
    // Squared distances; negative while nothing is found.
    wollay::ranger::ReticleHits interactionHits;
    m_creatureBehindPassenger=0;
    float cookDistance=-1.f;
    long long counterCook=0;
    float hoverDistance = -1.0f;     // from the camera, of what is under the cursor
    float hostileDistance = -1.0f;   // from the camera, of a hostile creature under the cursor
    const auto handRangeOrigin=m_player->sightPosition();
    float closeItemDistance = -1.0f; // from the player, of the nearest item
    long long cursorCreatureId = 0;
    float cursorDistance =
        -1.0f; // from the player, of the creature under the cursor Full daylight at noon, none at midnight (the
    // day is 86,400,000 ms).
    float daylight = pow(1.0f - pow((float)m_world.getTime() * 2.0f / 86400000.0f - 1.0f, 4.0f), 5.0f);
    for (std::vector<NearbyCreature>::iterator it = nearby.begin(); it != nearby.end(); it++) {
        if (it->creature == m_player)
            continue;
        // A healing stream passes over enemies.
        if (m_player->m_entityData.currentAbility == AbilityHealingStream &&
            m_player->m_entityData.timeSinceAbility < m_player->attackDuration() &&
            (it->creature->m_entityData.hostilityType == HostilityAttackableObject ||
             it->creature->m_entityData.hostilityType == HostilityEnemy))
            continue;
        const auto &actor=it->creature->m_entityData;
        const bool isPortal=actor.questZone[2]==wollay::runePortalNode;
        if ((!wildlife(*it->creature) || actor.hostilityType==HostilityPet || choir::callable(*it->creature)) &&
            (actor.hostilityType==HostilityFriendlyNpc || actor.hostilityType==HostilityPet ||
             actor.hostilityType==HostilityPlayer || storyActor(actor.questZone[2]) || legends::kind(*it->creature)>=0)) {
            auto center=it->creature->m_drawnPosition;
            center[2]-=Fixed(it->creature->m_stepOffset);
            auto half=actor.appearance.size*.5f+plasma::Vector<3,float>(.10f,.10f,.08f);
            if (isPortal) {
                half={wollay::portalWidth*.5f,wollay::portalDepth*.5f,wollay::portalHeight*.5f};
                center=actor.origin+plasma::Vector<3,Fixed>(0,1,Fixed(half[2]));
            }
            float hit=focusHit(m_world,m_cameraPosition,cursorRay,handRangeOrigin,center,half,
                               storyActor(actor.questZone[2])?6.f:4.f);
            if(actor.questZone[2]==guild::RavenPerched) {
                // The lowered fold is also a physical aim target on the outside face of the rail.
                auto paper=actor.origin;paper[2]+=Fixed(.22f);
                const float edge=focusHit(m_world,m_cameraPosition,cursorRay,handRangeOrigin,paper,
                                          plasma::Vector<3,float>(.32f,.25f,.26f),4.f);
                if(edge>=0 && (hit<0 || edge<hit))hit=edge;
            }
            if(hit>=0 && (cookDistance<0 || hit<cookDistance) &&
               (served::heldBy(it->creature->m_id) || cook_give::canOffer(*this,*it->creature))) {
                cookDistance=hit;counterCook=it->creature->m_id;
            }
            interactionHits.observe(hit,it->creature->m_id);
            if (hit>=0 && (hoverDistance<0 || hit<hoverDistance)) {
                hoverDistance=hit;
                m_interactionCreatureId=it->creature->m_id;
            }
        }
        // In the dark a creature is seen only from nearer (down to a tenth of the range).
        float visibleRange = CreaturePickingRange;
        float light =
            m_world.cubeLight((int)it->creature->m_entityData.position[0], (int)it->creature->m_entityData.position[1],
                              (int)it->creature->m_entityData.position[2], 0, 0) /
            255.0f * daylight;
        if (light < 0.3f)
            visibleRange = light * 0.9f / 0.3f * CreaturePickingRange + 54.f;
        if (!m_world.inRange(m_cameraPosition,
                             it->creature->m_drawnPosition + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                                                                 0.0f, 0.0f, -it->creature->m_stepOffset)),
                             false, visibleRange))
            continue;
        // The corners of the creature's box (its size plus a block, drawn where the creature is shown).
        bool left = false;
        bool below = false;
        bool right = false;
        bool above = false;
        for (int x = 0; x < 2; x++) {
            for (int y = 0; y < 2; y++) {
                for (int z = 0; z < 2; z++) {
                    plasma::Vector<3, Fixed> step(plasma::Vector<3, float>(0.0f, 0.0f, -it->creature->m_stepOffset));
                    float sizeZ = it->creature->m_entityData.appearance.size[2] + 1.0f;
                    float sizeY = it->creature->m_entityData.appearance.size[1] + 1.0f;
                    float sizeX = it->creature->m_entityData.appearance.size[0] + 1.0f;
                    plasma::Vector<3, float> view =
                        m_viewMatrix *
                        plasma::Vector<3, float>(it->creature->m_drawnPosition + step +
                                                 plasma::Vector<3, Fixed>(Fixed(x * sizeX - sizeX * 0.5f),
                                                                          Fixed(y * sizeY - sizeY * 0.5f),
                                                                          Fixed(z * sizeZ - sizeZ * 0.5f)) +
                                                 plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0)));
                    if (view[2] > 0.0f) {
                        m_projectionMatrix.transform(view);
                        if (view[0] < 0.0f)
                            left = true;
                        if (view[1] < 0.0f)
                            below = true;
                        if (view[0] > 0.0f)
                            right = true;
                        if (view[1] > 0.0f)
                            above = true;
                    }
                }
            }
        }
        float playerDistance = (float)(m_player->m_entityData.position - it->creature->m_drawnPosition).squaredLength();

        if (left && below && right && above && m_world.interactionLine(m_cameraPosition,it->creature->m_drawnPosition,visibleRange)) {
            it->labelShown = true;
            float cameraDistance = (float)(m_cameraPosition - it->creature->m_drawnPosition).squaredLength();

            if (m_world.isHostile(m_player, it->creature) &&
                (hostileDistance < 0.0f || hostileDistance > cameraDistance))
                hostileDistance = cameraDistance;
            if (cursorDistance < 0.0f || cursorDistance > playerDistance) {
                cursorDistance = playerDistance;
                cursorCreatureId = it->creature->m_id;
            }
        }
    }
    // Speech bubbles can outlast a turn of the camera.
    // The aim point moves onto a hostile creature under the cursor when it lies ahead of the player
    // (not while teleporting).
    if (hostileDistance >= 0.0f && m_player->m_entityData.currentAbility != AbilityTeleport) {
        plasma::Vector<3, Fixed> onTarget =
            m_cameraPosition + plasma::Vector<3, Fixed>(sqrt(hostileDistance) * cursorRay);
        if (cursorRay.dot(plasma::Vector<3, float>(onTarget - m_player->m_entityData.position)) > 0.0f)
            aimPoint = onTarget;
    }
    // During the windup lock the area to a friendly under the cursor, the aimed terrain,
    // or the caster's feet when holding Shift. The offset travels in attackRotation.
    if (m_player->m_entityData.currentAbility == AbilityHealingStream) {
        if (m_player->m_entityData.timeSinceAbility <= m_player->anticipationTime()) {
            Creature *focused = m_world.creatureByID(cursorCreatureId);
            if (m_inputs[InputKeyShift]) aimPoint = m_player->m_entityData.position;
            else if (focused && !m_world.isHostile(m_player, focused)) aimPoint = focused->m_entityData.position;
            m_player->m_abilityTarget = aimPoint;
        } else aimPoint = m_player->m_abilityTarget;
    }
    if (m_player->m_entityData.currentAbility == AbilityHealingStream && cursorCreatureId != 0 &&
        m_player->m_entityData.timeSinceAbility < m_player->anticipationTime())
        m_player->m_entityData.focusId = cursorCreatureId;
    if (m_inputs[InputKeyShift])
        m_player->m_entityData.focusId = m_player->m_id;
    // Abilities 30 to 33 take the aim point while anticipated and keep it.
    if (m_player->m_entityData.currentAbility == AbilityFireSwirl ||
        m_player->m_entityData.currentAbility == AbilityFireVortex ||
        m_player->m_entityData.currentAbility == AbilityWaterSwirl ||
        m_player->m_entityData.currentAbility == AbilityWaterVortex) {
        if (m_player->m_entityData.timeSinceAbility - milliseconds <= m_player->anticipationTime())
            m_player->m_abilityTarget = aimPoint;
        else
            aimPoint = m_player->m_abilityTarget;
    }

    // Use the same live, rotated boxes as movement, including streamed camp slots.
    static thread_local std::vector<Zone::CellRecord> fittings;
    fixtures::nearby(m_world,m_player->m_entityData.position,12,fittings);
    for(auto it=fittings.begin();it!=fittings.end();++it) {
        // 2.2.6: plain furniture with no use of its own (an untagged barrel, crate, vase,
        // flower box, shelf, cupboard, table, desk, counter, stand, fence or lamp) is not
        // offered: Alpha's "Examine" only said "There is nothing special." Every fitting
        // that does something carries a tag in unused38 and stays reachable.
        if (m_world.m_livingGeography && !it->object->unused38) {
            const int t=it->object->type;
            if (t==StaticObjectBarrel || t==StaticObjectCrate || t==StaticObjectOpenCrate ||
                (t>=StaticObjectVase1 && t<=StaticObjectVase9) ||
                (t>=StaticObjectFlowerBox1 && t<=StaticObjectFlowerBox3) ||
                (t>=StaticObjectShelf1 && t<=StaticObjectSandstoneShelf3) ||
                t==StaticObjectCupboard || t==StaticObjectTable || t==StaticObjectTable14 ||
                t==StaticObjectStoneTable || t==StaticObjectBedTable || t==StaticObjectDesktop ||
                t==StaticObjectCounter || (t>=StaticObjectMarketStand1 && t<=StaticObjectMarketStand3) ||
                (t>=StaticObjectFence1 && t<=StaticObjectFence4) ||
                t==StaticObjectStreetLight || t==StaticObjectFireStreetLight)
                continue;
            // 2.2.9: sacks, shelters and parasols have no use either. 2.2.18: a camp tent is
            // slept in (CampTents.h), so it is offered again.
            if (t==StaticObjectSack || t==StaticObjectShelter ||
                t==StaticObjectBeachUmbrella)
                continue;
        }
        // 2.2.9 (town fixtures): tagged displays that are only looked at are not offered
        // either: a household's laid dish or mended cask, the weigh-house goods counter,
        // the pilgrim road's wrecked cart and spilled freight, and in revision-7 worlds
        // the carrier's table and the roadside workings (CountryReceivers.inl use).
        if (m_world.m_livingGeography && it->object->unused38) {
            const int tag=it->object->unused38;
            if(town_depths::expeditionFixture(tag)) {
                if((tag&255)==12 && it->object->active!=StaticObjectStockedChest)continue;
                if(!town_depths::expeditionCanUse(tag,it->object->active))continue;
            }
            if(town_depths::worksite(tag) || town_depths::poiFixture(tag)) {
                const auto *owner=m_world.zone(it->id[0],it->id[1]);
                if(!owner || !town_depths::offersWorksiteAction(*owner,it->id[2]))continue;
            }
            if (tag==wollay::orders::PantryDish || tag==wollay::orders::WorkshopBarrel ||
                wollay::cargoDisplay(tag) || wollay::wreckFitting(tag) ||
                (m_world.m_marketTerritories>=7 && country::fitting(tag)))
                continue;
        }
        if(rest_seat::usable(*it->object) && it->object->occupantId &&
           !wollay::isHome(*it->object) && !wollay::roadOffice(it->object->unused38))continue;
        auto half=fixtures::bounds(*it->object).span*.5f;
        const auto center=it->object->position+plasma::Vector<3,Fixed>(0,0,Fixed(half[2]));
        const float hit=focusHit(m_world,m_cameraPosition,cursorRay,handRangeOrigin,center,half,4.5f,it->object);
        interactionHits.observe(hit,0);
        if (hit>=0 && (hoverDistance<0 || hit<hoverDistance)) {
            m_interactionCreatureId=0;
            hoverDistance=hit;
            m_hoveredObject=it->id;
        }
    }
    // A dead player picks nothing.
    if (m_player->m_entityData.hp <= 0.0f) {
        m_interactionCreatureId = 0;
        m_hoveredObject = plasma::Vector<3, float>(-1.0f, -1.0f, 0.0f);
    }

    // The items on the ground of the 3 x 3 zones around the camera's zone, within four blocks of the
    // player. Only available pieces compete for focus; their boxes follow the drawn sprites.
    for (int x = m_cameraZone[0] - 1; x <= m_cameraZone[0] + 1; x++) {
        for (int y = m_cameraZone[1] - 1; y <= m_cameraZone[1] + 1; y++) {
            Zone *zone = m_world.zone(x, y);
            if (!zone)
                continue;
            int index = -1;
            for (std::vector<Zone::ZoneItem>::iterator it = zone->m_items.begin(); it != zone->m_items.end(); it++) {
                index++;
                if (it->hiddenTimeRemaining>0 || !it->availableTo(m_player->m_id,m_player->m_entityData.name))
                    continue;
                if (guild_board::herbHidden(*this, *it) || supply_view::carrying()) continue; // Patch 733
                float playerDistance =
                    plasma::Vector<3, float>(m_player->m_entityData.position - it->position).squaredLength();
                // 2.2.18 (ReachableDrops.h): within reach, a thin obstacle in the sight line does not hide it.
                if (playerDistance > 16.0f || !reachable_drops::reachable(m_world,handRangeOrigin,m_player->m_entityData.position,it->position))
                    continue;
                if(playerDistance>ItemPickupRangeSquared || !drop_selection::offer(*m_player,*it))continue;
                float cameraDistance = plasma::Vector<3, float>(m_cameraPosition - it->position).squaredLength();
                if (closeItemDistance < 0.0f || closeItemDistance > playerDistance) {
                    closeItemDistance = playerDistance;
                    closeItem = plasma::Vector<3, int>(x, y, index);
                }
                if (!(hoverDistance < 0.0f || hoverDistance > cameraDistance))
                    continue;
                if (!m_world.interactionLine(m_cameraPosition,it->position+plasma::Vector<3,Fixed>(0,0,.18f),ItemPickingRange))
                    continue;
                Sprite *sprite = m_world.m_spriteManager.itemSprite(&it->item);
                if (!sprite)
                    continue;
                plasma::Matrix<float> model;
                model.identity();
                model.translate((float)(it->position[0] + m_drawOriginX), (float)(it->position[1] + m_drawOriginY),
                                (float)it->position[2]);
                model.scale(it->scale, it->scale, it->scale);
                switch (it->item.category) {
                case ItemCategoryWeapon:
                case ItemCategoryChest:
                    model.rotateZ(it->rotation);
                    // Standing on end (the next case too).
                case ItemCategoryCoin:
                case ItemCategoryPlatinumCoin:
                    model.translate(0.0f, 0.0f, sprite->sizeX() * 0.5f);
                    model.rotateY(90.0f);
                    model.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, sprite->sizeZ() * -0.5f);
                    break;
                default:
                    model.rotateZ(it->rotation);
                    model.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, 0.0f);
                    break;
                }
                bool left = false;
                bool below = false;
                bool right = false;
                bool above = false;
                for (int boxX = 0; boxX < 2; boxX++) {
                    for (int boxY = 0; boxY < 2; boxY++) {
                        for (int boxZ = 0; boxZ < 2; boxZ++) {
                            plasma::Vector<3, float> view =
                                m_viewMatrix * (model * plasma::Vector<3, float>((float)(sprite->sizeX() * boxX),
                                                                                 (float)(sprite->sizeY() * boxY),
                                                                                 (float)(sprite->sizeZ() * boxZ)));
                            if (view[2] > 0.0f) {
                                m_projectionMatrix.transform(view);
                                if (view[0] < 0.0f)
                                    left = true;
                                if (view[1] < 0.0f)
                                    below = true;
                                if (view[0] > 0.0f)
                                    right = true;
                                if (view[1] > 0.0f)
                                    above = true;
                            }
                        }
                    }
                }
                if (left && below && right && above) {
                    hoverDistance = cameraDistance;
                    m_hoveredGroundItem = plasma::Vector<3, int>(x, y, index);
                    m_interactionCreatureId = 0;
                    m_hoveredObject = plasma::Vector<3, int>(-1, -1, 0);
                }
            }
        }
    }
    // A standing customer or pet at the counter can overlap the cook's reticle.
    // Both hits already passed focusHit's range and terrain occlusion checks.
    if(counterCook && m_interactionCreatureId && counterCook!=m_interactionCreatureId)
        if(auto *front=m_world.creatureByID(m_interactionCreatureId)) {
            const auto &e=front->m_entityData;
            if((e.hostilityType==HostilityPlayer && e.hp>0) || e.hostilityType==HostilityPet)
                m_interactionCreatureId=counterCook;
        }
    if(m_interactionCreatureId && m_interactionCreatureId==interactionHits.first)
        m_creatureBehindPassenger=interactionHits.second;
    // Ground pickups have a separate key and remain usable at the player's feet.
    if (m_hoveredGroundItem[0] < 0 && closeItem[0] >= 0)
        m_hoveredGroundItem = closeItem;
    // The locked target takes the aim point when nearer than the hostile creature under the cursor
    // (m_target was cleared above).
    if (hostileDistance >= 0.0f && m_target &&
        hostileDistance * hostileDistance >
            plasma::Vector<3, float>(m_target->m_entityData.position - m_cameraFocus).squaredLength())
        aimPoint = m_cameraFocus +
                   plasma::Vector<3, Fixed>(
                       plasma::Vector<3, float>(m_target->m_entityData.position - m_cameraFocus).length() * cursorRay);

    NOVA_SPAN_END(UpdPicking);
    NOVA_SPAN(UpdLifeBars);
    // The creatures' life bars and names, rebuilt each frame under m_lifeBars, farthest first. A
    // creature is labelled when it is under the cursor (picking above), or with all bars shown (key V)
    // for players, or always for other players. A ridden mount and the player's own mount have none;
    // in the dark only nearer creatures.
    m_lifeBars->destroyChildren();
    // 2.2.9 (the player: "around guilds there's so many health bars and names that it's hard to see what's
    // going on, even ... obstructed by the building"). Chosen nearest first, before the farthest-
    // first drawing below:
    // - townsfolk (friendly NPCs) show only their name, and their bar only when hurt or fighting;
    //   only within 14 blocks of the traveler unless hovered or targeted;
    // - hostile plates fade from 30 blocks and are gone from 48;
    // - a plate whose creature is hidden from the camera by blocks is not drawn; each creature's
    //   line of sight is tested at most four times a second, sixteen tests a frame at most;
    // - at most twelve plates;
    // - the target, the hovered creature and anything fighting the traveler always keep theirs.
    // The plate itself and the 2.2.5 level colours are unchanged.
    std::vector<unsigned char> plateMode(nearby.size(), 0); // 0 none, 1 name only, 2 name and bar
    std::vector<float> plateFade(nearby.size(), 1.f);
    {
        static std::map<long long, std::pair<bool, unsigned long long>> plateSight;
        const unsigned long long plateNow = GetTickCount64();
        if (plateSight.size() > 1024) plateSight.clear();
        int lineBudget = 16, plates = 0;
        for (size_t i = 0; i < nearby.size(); ++i) {
            Creature *c = nearby[i].creature;
            if (!c || c == m_player) continue;
            const auto &d = c->m_entityData;
            if (!nearby[i].labelShown && !m_showAllLifeBars && d.hostilityType != HostilityPlayer) continue;
            const bool fighting = (d.hostilityType == HostilityEnemy && c->m_aggro.count(m_player->m_id)) ||
                                  m_player->m_opponentId == c->m_id;
            const bool keep = c == m_target || fighting || nearby[i].labelShown;
            const float distance = std::sqrt(nearby[i].distanceSquared);
            unsigned char mode = 2;
            float fade = 1.f;
            if (d.hostilityType == HostilityFriendlyNpc) {
                // 2.2.14 (the player: friendly NPCs "have no health bars" and he dislikes it): Alpha's plate
                // again, the name over its bar at full health too. The distance, sight and twelve-
                // plate limits above still apply; name-only mode 1 is no longer chosen.
                if (!keep && distance > 14.f) continue;
            } else if (d.hostilityType == HostilityEnemy && !keep) {
                if (distance >= 48.f) continue;
                if (distance > 30.f) fade = (48.f - distance) / 18.f;
            }
            if (!keep) {
                auto &seen = plateSight[c->m_id];
                if ((!seen.second || plateNow - seen.second > 250) && lineBudget > 0) {
                    --lineBudget;
                    const auto middle = c->m_drawnPosition + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                        0.f, 0.f, d.appearance.size[2] * .5f - c->m_stepOffset));
                    seen.first = m_world.interactionLine(m_cameraPosition, middle, 400.f);
                    seen.second = plateNow;
                }
                // Not yet tested (budget spent this frame): hidden until it is, so no plate flashes
                // through a wall.
                if (!seen.second || !seen.first) continue;
                if (plates >= 12) continue;
                ++plates;
            }
            plateMode[i] = mode;
            plateFade[i] = fade;
        }
    }
    for (std::vector<NearbyCreature>::reverse_iterator it = nearby.rbegin(); it != nearby.rend(); it++) {
        if (it->creature == m_player)
            continue;
        const size_t plateIndex = nearby.size() - 1 - size_t(it - nearby.rbegin());
        if (!plateMode[plateIndex])
            continue;
        const auto &tagged=it->creature->m_entityData;
        // Quest scenery uses actor sockets for the native model and reticle.
        // Its examination prompt identifies it, and it has no biological race or health bar.
        if ((tagged.questZone[2]&0xffff0000)==0x51540000 && tagged.hostilityType!=HostilityEnemy &&
            tagged.appearance.chestModel<0 && tagged.appearance.feetModel<0 && tagged.appearance.handsModel<0)
            continue;
        // Leave an active speaker's bubble clear of the overlapping nameplate.
        bool speaking=false;
        for (size_t i=0;i<m_speechWidgets.size();++i) {
            if (m_speechWidgets[i]->m_creature==it->creature && m_speechBubbles[i]->isVisible()) {
                speaking=true;
                break;
            }
        }
        speaking=speaking || street_talk::speaking(it->creature); // 2.2.17
        if (speaking)
            continue;
        if (m_player->m_entityData.currentAbility == AbilityRidePet &&
            it->creature->m_entityData.ownerId == m_player->m_id)
            continue;
        float visibleRange = (it->labelShown && it->creature->m_entityData.hostilityType == HostilityEnemy)
                                 ? 224.f : float(CreatureLabelRange);
        float light =
            m_world.cubeLight((int)it->creature->m_entityData.position[0], (int)it->creature->m_entityData.position[1],
                              (int)it->creature->m_entityData.position[2], 0, 0) /
            255.0f * daylight;
        if (light < 0.3f)
            visibleRange = light * 0.9f / 0.3f * CreatureLabelRange + 52.0f;
        if (!m_world.inRange(
                m_cameraPosition,
                it->creature->m_drawnPosition +
                    plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                        0.0f, 0.0f, it->creature->m_entityData.appearance.size[2] * 0.5f - it->creature->m_stepOffset)),
                true, visibleRange))
            continue;
        // The bar floats at the middle of the creature's height; a rider's a little higher (and 2 blocks
        // deeper in view space).
        plasma::Vector<3, float> view =
            m_viewMatrix *
            plasma::Vector<3, float>(
                it->creature->m_drawnPosition + plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0)) +
                plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                    0.0f, 0.0f, it->creature->m_entityData.appearance.size[2] * 0.5f - it->creature->m_stepOffset)));
        if (it->creature->m_entityData.currentAbility == AbilitySailBoat ||
            it->creature->m_entityData.currentAbility == AbilityRidePet)
            view[2] += 2.0f;
        if (it->creature->m_entityData.ownerId != 0) {
            Creature *owner = m_world.creatureByID(it->creature->m_entityData.ownerId);
            if (owner && owner->m_entityData.currentAbility == AbilityRidePet)
                continue;
        }
        if (view[2] <= 0.0f)
            continue;
        m_projectionMatrix.transform(view);
        if (!it->labelShown && (view[0] < -1.0f || view[0] > 1.0f || view[1] < -1.0f || view[1] > 1.0f))
            continue;
        view *=
            0.5f * plasma::Vector<3, float>((float)m_engine->viewportWidth(), (float)-m_engine->viewportHeight(), 1.0f);
        view +=
            0.5f * plasma::Vector<3, float>((float)m_engine->viewportWidth(), (float)m_engine->viewportHeight(), 0.0f);
        if (view[1] < 50.0f)
            view[1] = 50.0f;
        // A fallen traveler's journal is read at the stone or the mooring.
        // Its friendly interaction carrier has no health to show above it.
        if (legends::kind(*it->creature)==legends::Whale)continue;
        if (legacy::memorial(*it->creature)==legacy::Dead)
            continue;
        const int wildlifeTag=it->creature->m_entityData.questZone[2];
        if(ecology::mimic(ecology::role(wildlifeTag)) && ecology::state(wildlifeTag)!=ecology::Revealed)continue;
        // The bar template by hostility (an enemy's by whether it is peaceful). An unlabelled creature's
        // bar hides its name, unless all bars are shown.
        plasma::Node *bar;
        if (it->labelShown) {
            if (it->creature->m_entityData.hostilityType == HostilityEnemy)
                bar = (it->creature->isPeaceful() ? m_neutralLifeBarSmall : m_enemyLifeBarSmall)->instance(m_lifeBars);
            else if (it->creature->m_entityData.hostilityType == HostilityAttackableObject)
                bar = m_staticLifeBarSmall->instance(m_lifeBars);
            else
                bar = m_friendLifeBarSmall->instance(m_lifeBars);
        } else {
            if (!m_showAllLifeBars && it->creature->m_entityData.hostilityType != HostilityPlayer)
                continue;
            if (it->creature == m_player)
                continue;
            if (it->creature->m_entityData.hostilityType == HostilityEnemy)
                bar = (it->creature->isPeaceful() ? m_neutralLifeBarSmall : m_enemyLifeBarSmall)->instance(m_lifeBars);
            else if (it->creature->m_entityData.hostilityType == HostilityAttackableObject)
                bar = m_staticLifeBarSmall->instance(m_lifeBars);
            else
                bar = m_friendLifeBarSmall->instance(m_lifeBars);
            if (!m_showAllLifeBars) {
                for (std::list<plasma::Node *>::iterator child = bar->m_children.begin();
                     child != bar->m_children.end(); child++) {
                    if ((*child)->getName() == L"rarename") {
                        (*child)->setDisplay((*child)->display()->clone());
                        (*child)->setVisible(false);
                    }
                }
            } else {
                for (std::list<plasma::Node *>::iterator child = bar->m_children.begin();
                     child != bar->m_children.end(); child++) {
                    if ((*child)->getName() == L"rarename")
                        (*child)->setVisible(true);
                }
            }
        }
        // The instance gets its own transformation, display and texts.
        bar->setTransformation(bar->transformation()->clone());
        bar->setDisplay(bar->display()->clone());
        std::list<plasma::Node *> texts;
        bar->findNodes(texts, L"info");
        bar->findNodes(texts, L"rarename");
        bar->findNodes(texts, L"text");
        for (std::list<plasma::Node *>::iterator text = texts.begin(); text != texts.end(); text++) {
            if ((*text)->getShape())
                (*text)->setShape((*text)->getShape()->clone());
        }
        plasma::Node *fill = bar->findNode(L"bar");
        fill->setTransformation(fill->transformation()->clone());
        plasma::Node *missing = bar->findNode(L"bar2");
        missing->setTransformation(missing->transformation()->clone());
        bar->transformation()->m_translation =
            plasma::Vector<2, float>(view[0], view[1]) - bar->transformation()->m_pivot.value();
        bar->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        // One line carries both the level and the identity that travelers can know.
        const auto &subject=it->creature->m_entityData;
        const int specimen=fieldcraft::kind(subject.questZone);
        const int tag=subject.questZone[2];
        const bool hostile=subject.hostilityType==HostilityEnemy;
        const bool person=subject.hostilityType==HostilityFriendlyNpc &&
            (wollay::wardRole(*it->creature)>=0 || guild::actor(tag) || local::resident(tag) ||
             country::traveller(tag) || storyActor(tag) || wollay::portResident(tag) ||
             freight::isCrew(tag) || sea_ships::wright(tag) || sea_ships::sailor(tag) || wollay::pilgrim(tag) || serviceAction(*it->creature) ||
             settlement_voices::titled(tag));   // patch 731: the court, the watch and the works' people carry their titles
        const bool boss=boss_hud::encounter(*it->creature);
        // 2.2.11: a revision-7 town floor's beasts carry their theme's names (DeepFloors.h).
        const bool depthBeast=hostile && specimen<0 && town_depths::combatActor(tag) &&
            m_world.m_livingGeography && m_world.m_marketTerritories>=7;
        const auto fauna=ecology::role(tag);
        std::wstring given;
        if(boss || (subject.name[0] && (reef::kind(tag)>=0 || person || depthBeast || fauna==ecology::Fawn ||
           ecology::roostSpirit(fauna) || subject.hostilityType==HostilityPet)))
            given=boss_hud::name(m_world,*it->creature,boss);
            if ((tag & ~0xff) == town_depths::SummonMark && !std::strncmp(subject.name, "Puffball Roller", 15))
                given = L"Puffling";
        bar->setText(L"rarename",L"",true);
        std::wstringstream text;
        std::list<plasma::Node *> infos;
        bar->findNodes(infos, L"info");
        plasma::Vector<4, float> color(1.0f, 1.0f, 1.0f, 1.0f);
        if (it->creature->m_entityData.hostilityType == HostilityPlayer)
            color = plasma::Vector<4, float>(0.0f, 0.8f, 1.0f, 1.0f);
        else if (it->creature->m_entityData.hostilityType == HostilityAttackableObject)
            color = plasma::Vector<4, float>(0.8f, 0.8f, 0.8f, 1.0f);
        else if (it->creature->m_entityData.hostilityType == HostilityEnemy)
        {
            const int viewer=(std::max)(1,m_player->m_entityData.level);
            // Red 4+ levels above you, orange 1-3 above, blue your level down to 3 below,
            // white 4 or more below.
            const int difference=(std::max)(1,int(subject.level))-viewer;
            if(difference>=4)color={1.f,.23f,.22f,1.f};
            else if(difference>=1)color={1.f,.65f,.16f,1.f};
            else if(difference>=-3)color={.34f,.69f,1.f,1.f};
            else color={1.f,1.f,1.f,1.f};
        }
        else if (levelBonus((float)it->creature->m_entityData.level) >
                 levelBonus((float)m_player->m_entityData.level) + 0.3f)
            color = plasma::Vector<4, float>(1.0f, 0.2f, 0.2f, 1.0f);
        else if (levelBonus((float)it->creature->m_entityData.level) >
                 levelBonus((float)m_player->m_entityData.level) + 0.1f)
            color = plasma::Vector<4, float>(1.0f, 0.6f, 0.2f, 1.0f);
        else if (levelBonus((float)it->creature->m_entityData.level) >
                 levelBonus((float)m_player->m_entityData.level) - 0.1f)
            color = plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f);
        if(boss) color={.82f,.46f,1.f,1.f};
        for (std::list<plasma::Node *>::iterator info = infos.begin(); info != infos.end(); info++) {
            plasma::TextShape *shape = textShape((*info)->getShape());
            if (shape) {
                shape->m_color = color;
                shape->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
            }
        }
        if (subject.hostilityType==HostilityPlayer && subject.name[0]) {
            text << widenString(std::string(subject.name,strnlen_s(subject.name,sizeof(subject.name))));
        } else {
            if(subject.hostilityType!=HostilityAttackableObject)
                text<<L"Lvl "<<(std::max)(1,subject.level)<<L" ";
            const int sighting=legends::kind(*it->creature);
            const auto form=wollay::companionForm(m_world,*it->creature);
            if(!given.empty())text<<given;
            else if(specimen>=0)text<<widenString(fieldcraft::species[specimen].name);
            else if(sighting>=0 && sighting<legends::Count) {
                static constexpr const wchar_t *families[]={L"Sky whale",L"Castle turtle",L"Spirit fox",
                    L"Mountain dragon",L"Land titan",L"Ocean serpent"};
                text<<families[sighting];
            } else if(form!=wollay::SlimeForm::Young) {
                // 2.2.39: a bonded slime's form, or a trail pet's variant before its kind (Starlit Cat).
                std::wstring kind=m_world.speciesName(subject.race);
                text<<wollay::bondedName(form,wollay::slimeRace(subject.race),kind);
            }
            else if(ecology::mimic(ecology::role(wildlifeTag)))text<<L"Mimic";
            else {
                // 2.2.11 (the player: "butterfly-looking enemies ... have no name"): a race the dictionary
                // does not know (Nova's lumen moth, mammoth calf, cinder hart, mire oracle) shows its
                // own key, which is already its name.
                std::wstring kind=m_world.speciesName(subject.race);
                text<<kind;
            }
        }
        bar->setText(L"info", text.str(), true);
        text.str(L"");
        text << (int)it->creature->m_entityData.hp << L"/" << (int)it->creature->maxHP();
        bar->setText(L"text", text.str(), true);
        // The bar fills with the hit points; bar2 shows the missing part.
        fill->transformation()->m_deformation.value().identity();
        fill->transformation()->m_deformation.value().scale(it->creature->m_entityData.hp / it->creature->maxHP(), 1.0f,
                                                            1.0f);
        fill->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        missing->transformation()->m_deformation.value().identity();
        missing->transformation()->m_deformation.value().scale(
            1.0f - it->creature->m_entityData.hp / it->creature->maxHP(), 1.0f, 1.0f);
        missing->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        // 2.2.9: a townsperson's plate is its name alone; a far hostile's fades (chosen above).
        const unsigned char plateShape = plateMode[plateIndex];
        const float plateAlpha = plateFade[plateIndex];
        if (plateShape == 1 || plateAlpha < .999f) {
            std::vector<plasma::Node *> parts{bar};
            while (!parts.empty()) {
                plasma::Node *part = parts.back();
                parts.pop_back();
                parts.insert(parts.end(), part->m_children.begin(), part->m_children.end());
                if (!part->getShape() || !part->display()) continue;
                plasma::TextShape *words = textShape(part->getShape());
                const std::wstring &partName = part->getName();
                // Only the instance's own (cloned above) texts are changed; the frame and the bars
                // through their own cloned displays. A fill alpha is not inherited, so a hidden frame
                // leaves the name it holds.
                const bool owned = partName == L"info" || partName == L"rarename" || partName == L"text";
                const bool name = words && (partName == L"info" || partName == L"rarename");
                const float keepAlpha = plateShape == 1 && !name ? 0.f : plateAlpha;
                if (keepAlpha >= .999f) continue;
                if (words) {
                    if (!owned) continue;
                    auto ink = words->m_color.value(), edge = words->m_strokeColor.value();
                    ink[3] *= keepAlpha; edge[3] *= keepAlpha;
                    words->m_color = ink; words->m_strokeColor = edge;
                    words->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
                } else {
                    part->setDisplay(part->display()->clone());
                    auto tint = part->display()->fillColor();
                    tint[3] *= keepAlpha;
                    part->display()->setFillColor(tint);
                }
            }
        }
    }

    NOVA_SPAN_END(UpdLifeBars);
    NOVA_SPAN(UpdAbilities);
    // Build mode moves the piece (EntityData::attackRotation) with the movement keys turned by the
    // camera; otherwise the attack direction: along the creature's heading while Shift is held, else
    // towards the aim point.
    if (m_buildingMode) {
        plasma::Matrix<float> yaw;
        yaw.identity();
        yaw.rotateZ(m_cameraRotation[2]);
        if (m_inputs[InputKeyW])
            m_player->m_entityData.attackRotation +=
                milliseconds * 0.005f * yaw.transformDirection(plasma::Vector<3, float>(0.0f, -1.0f, 0.0f));
        if (m_inputs[InputKeyS])
            m_player->m_entityData.attackRotation +=
                milliseconds * 0.005f * yaw.transformDirection(plasma::Vector<3, float>(0.0f, 1.0f, 0.0f));
        if (m_inputs[InputKeyA])
            m_player->m_entityData.attackRotation +=
                milliseconds * 0.005f * yaw.transformDirection(plasma::Vector<3, float>(1.0f, 0.0f, 0.0f));
        if (m_inputs[InputKeyD])
            m_player->m_entityData.attackRotation +=
                milliseconds * 0.005f * yaw.transformDirection(plasma::Vector<3, float>(-1.0f, 0.0f, 0.0f));
        if (m_inputs[InputKeyControl])
            m_player->m_entityData.attackRotation +=
                milliseconds * 0.005f * yaw.transformDirection(plasma::Vector<3, float>(0.0f, 0.0f, -1.0f));
        if (m_inputs[InputKeySpace])
            m_player->m_entityData.attackRotation +=
                milliseconds * 0.005f * yaw.transformDirection(plasma::Vector<3, float>(0.0f, 0.0f, 1.0f));
    } else if (!followingPath) {
        // 2.2.15: only while Shift is still Alpha's walk (the dash moved off it); a dash aims normally.
        if (m_inputs[InputKeyShift] && controls::binding("dash") != VK_SHIFT &&
            m_player->m_entityData.currentAbility != AbilityHealingStream) {
            plasma::Matrix<float> yaw;
            yaw.identity();
            yaw.rotateZ(m_player->m_entityData.rotation[2]);
            m_player->m_entityData.attackRotation = yaw.transformDirection(plasma::Vector<3, float>(0.0f, 1.0f, 0.0f));
        } else {
            m_player->m_entityData.attackRotation =
                plasma::Vector<3, float>(aimPoint - m_player->m_entityData.position);
        }
    }
    interactWasDown = m_inputs[InputKeyR];
    pickUpWasDown = m_inputs[InputKeyE];
    callWasDown = m_inputs[InputKeyT];

    // The attacks and skills (not while the pointer shows, nor in build mode). The teleport input
    // starts Teleport to City on its press. Each bound skill of the bar (the right button, then keys 1
    // to 4) starts while its input is held, and a held skill ends with its release form when let go.
    // Without a skill input the left button attacks.
    // Patch 733: nor with a cook's crate in the arms; it has to be set down first.
    if (!cursorShown && !m_buildingMode && !supply_view::carrying()) {
        bool skillInput = false;
        // 2.2.15: the parry (every class): both mouse buttons pressed within 60 ms (2.2.16: 90 ms) of each other. The
        // first button's attack or skill began a moment earlier and is still in its windup with nothing
        // struck; the parry replaces it. While the parry runs the buttons do nothing else; once it
        // lands or its window passes (2.2.16: a 550 ms stagger; a parry may start again 1 s after the last,
        // 250 ms after a landed one), holding them attacks or blocks as usual.
        // The host judges the hit (World::attackCreature, combat_moves::landParry).
        if(m_dialogueClick || s_uiPressLeft)m_inputs[InputMouseLeft]=false;
        if(s_uiPressRight)m_inputs[InputMouseRight]=false;   // patch 732
        const bool parryLeftHeld = m_inputs[InputMouseLeft], parryRightHeld = m_inputs[InputMouseRight];
        {
            static bool leftWas = false, rightWas = false;
            static int leftAt = -100000, rightAt = -100000;
            const int clock = m_world.getClock();
            const bool leftPress = parryLeftHeld && !leftWas, rightPress = parryRightHeld && !rightWas;
            if (leftPress) leftAt = clock;
            if (rightPress) rightAt = clock;
            leftWas = parryLeftHeld;
            rightWas = parryRightHeld;
            auto &me = m_player->m_entityData;
            // 2.2.16: also out of an attack's follow-through (the part a dash may cut). In 2.2.15 a parry
            // could only start from rest, so a chord pressed between swings of a fight did nothing.
            // 2.2.19 (the player: "Make it so I can also cancel any attack by parrying"): out of any attack at any
            // frame, its windup, its strike, a finisher's lock, a spell's cast, like the dash; canParry still
            // refuses a stun, an action lock, a roll, resting, riding and the parry's own cooldown.
            const bool fresh = true;
            (void)me;
            if (parryLeftHeld && parryRightHeld && (leftPress || rightPress) &&
                std::abs(leftAt - rightAt) <= combat_moves::ParryChordMs && fresh)
                combat_moves::startParry(m_world, *m_player);
            if (combat_moves::parryActive(*m_player))
                m_inputs[InputMouseLeft] = m_inputs[InputMouseRight] = false;
        }
        static bool teleportToCityWasDown;
        if (m_inputs[InputTeleportToCity] && !teleportToCityWasDown &&
            (m_player->m_entityData.currentAbility == AbilityNone ||
             m_player->m_entityData.timeSinceAbility > m_player->attackDuration())) {
            m_player->m_entityData.currentAbility = AbilityTeleportToCity;
            m_player->m_entityData.timeSinceAbility = 0;
        }
        teleportToCityWasDown = m_inputs[InputTeleportToCity];
        for (int i = 1; i < (int)m_barAbilities.size(); i++) {
            if (m_barAbilities[i] == AbilityNone)
                continue;
            if (m_inputs[i]) {
                skillInput = true;
                // The right button's skill only when canCancelAbility allows.
                if (!m_player->canCancelAbility() && i - 1 <= 0)
                    continue;
                if (!m_player->canUseSkill(m_barAbilities[i]))
                    continue;
                // Pet food in the pet slot goes back to the inventory.
                if (m_player->m_entityData.equipment.pet.category == ItemCategoryPetFood) {
                    m_player->m_inventory.add(m_player->m_entityData.equipment.pet, -1);
                    m_player->m_entityData.equipment.pet = Item();
                }
                // 2.2.18: a skill-tree technique (SkillTreeWorld.h) runs at once; it never enters currentAbility.
                // 2.2.19: an earth or electric mage's art (ElementArts.h): cast at once, never in currentAbility;
                // its strength grows with the book's ranks in it.
                // Patch 749: what the press adds to the frame's list from here on is kept for the next frame, where
                // it is heard and shown (`pressed`, at the top of the frame's updates).
                const size_t soundsBefore = updates.sounds.size(), particlesBefore = updates.particles.size(),
                             hitsBefore = updates.hits.size(), killsBefore = updates.kills.size();
                auto keepPressed = [&] {
                    pressed.sounds.insert(pressed.sounds.end(), std::next(updates.sounds.begin(), soundsBefore), updates.sounds.end());
                    pressed.particles.insert(pressed.particles.end(), std::next(updates.particles.begin(), particlesBefore),
                                             updates.particles.end());
                    pressed.hits.insert(pressed.hits.end(), std::next(updates.hits.begin(), hitsBefore), updates.hits.end());
                    pressed.kills.insert(pressed.kills.end(), std::next(updates.kills.begin(), killsBefore), updates.kills.end());
                };
                if (element_arts::isArt(m_barAbilities[i])) {
                    if(skill_tree::strokeHeld(*m_player))continue;
                    float rank = 1.f;
                    if (const skill_tree::Book *book = skill_tree::bookOf(*m_player)) {
                        int count = 0;
                        const skill_tree::Node *all = skill_tree::catalog(count);
                        for (int n = 0; n < count; ++n)
                            if (all[n].ability == m_barAbilities[i] &&
                                skill_tree::belongs(all[n], m_player->m_entityData.classType, m_player->m_entityData.specialization))
                                rank = (std::max)(rank, skill_tree::strength(all[n], book->ranks[all[n].id]));
                    }
                    // Patch 749: the art's pose (ElementArts.h) is drawn by the same rule as a technique's.
                    if (element_arts::use(m_world, *m_player, m_barAbilities[i], 1.0f + 0.2f * float(rank - 1), updates))
                        skill_tree::markPose(*m_player, attack_motion::profile(m_barAbilities[i]).commit());
                    keepPressed();
                    continue;
                }
                if (skill_tree::isTechnique(m_barAbilities[i])) {
                    const skill_tree::CastRay castRay{m_cameraFocus, cursorRay, rayDistance >= 0.f ? rayDistance : 60.f};
                    skill_tree::useTechnique(m_world, *m_player, m_barAbilities[i], updates, &castRay);
                    keepPressed();
                    continue;
                }
                switch (m_barAbilities[i]) {
                case AbilityAssassinate:
                case AbilityEntangle:
                case AbilityArcaneBind:
                case AbilityShadowBind: {
                    Creature *target = m_world.creatureByID(cursorCreatureId);
                    const float reach = m_barAbilities[i] == AbilityAssassinate ? 8.0f : 22.0f;
                    const bool hit=target && m_world.isHostile(m_player,target) && target->m_entityData.hp>0 &&
                        m_world.inRange(m_player->sightPosition(),target->sightPosition(),true,reach);
                    if(!hit && m_barAbilities[i]==AbilityAssassinate)break;
                    m_player->m_entityData.focusId=hit?target->m_id:0;
                    m_player->m_entityData.currentAbility = (unsigned char)m_barAbilities[i];
                    m_player->m_entityData.timeSinceAbility = 0;
                    break;
                }
                case Ability3:
                case Ability4:
                case AbilityChargedShotRelease:
                case AbilityFireVortex:
                case AbilityWaterVortex:
                case AbilityFireball:
                case AbilityWaterSalvo:
                case AbilityFireSalvo:
                case AbilityTwoHandedSpin:
                case AbilityTwoHandedSlam:
                case AbilityFireBeam:
                case AbilityFireRay:
                    m_player->performSpecialAttack();
                    break;
                case AbilityHealingStream:
                    if (m_player->m_entityData.timeSinceAbility >= m_player->attackDuration()) {
                        m_player->m_entityData.currentAbility = AbilityHealingStream;
                        m_player->m_entityData.timeSinceAbility = 0;
                        m_player->m_entityData.focusId = m_player->m_id;
                    }
                    break;
                case AbilityBulwark:
                    m_world.applyBuffSkill(m_player, AbilityBulwark, &updates);
                    playSound(SoundBulwark, m_player->m_entityData.position, 1.0f, 1.0f);
                    break;
                case AbilityWarFrenzy:
                    m_world.applyBuffSkill(m_player, AbilityWarFrenzy, &updates);
                    break;
                case AbilityManaShield:
                    m_world.applyBuffSkill(m_player, AbilityManaShield, &updates);
                    playSound(SoundManashield, m_player->m_entityData.position, 1.0f, 1.0f);
                    break;
                case AbilitySwiftness:
                    m_world.applyBuffSkill(m_player, AbilitySwiftness, &updates);
                    break;
                case AbilityCamouflage:
                    m_world.applyBuffSkill(m_player, AbilityCamouflage, &updates);
                    break;
                case AbilitySmash:
                    // A leap along twice the aim, its duration from the distance (50 blocks a second), at most 50
                    // blocks, 15 up.
                    m_player->m_entityData.currentAbility = (unsigned char)m_barAbilities[i];
                    m_player->m_entityData.velocity = m_player->m_entityData.attackRotation * 2.0f;
                    m_player->m_leapDuration = (int)(m_player->m_entityData.velocity.length() / 50.0f * 1000.0f);
                    if (m_player->m_entityData.velocity.squaredLength() > 2500.0f) {
                        m_player->m_entityData.velocity.normalize();
                        m_player->m_entityData.velocity *= 50.0f;
                    }
                    m_player->m_entityData.velocity[2] = 15.0f;
                    m_player->m_entityData.timeSinceAbility = 0;
                    m_player->m_entityData.rollTime = 0;
                    break;
                case AbilityAmbush:
                    if (m_player->m_entityData.mp > 0.0f) {
                        m_player->m_entityData.currentAbility = AbilityAmbush;
                        m_player->m_entityData.timeSinceAbility = 0;
                        m_player->m_entityData.rollTime = 0;
                    }
                    break;
                case AbilityBlockJab:
                    if (m_player->m_entityData.currentAbility != AbilityBlockJab) {
                        m_player->m_entityData.currentAbility = AbilityBlockJab;
                        m_player->m_entityData.timeSinceAbility = 0;
                        m_player->m_entityData.rollTime = 0;
                    }
                    break;
                case AbilityPerforate:
                    if (m_player->m_entityData.mp > 0.0f) {
                        m_player->m_entityData.currentAbility = AbilityPerforate;
                        m_player->m_entityData.timeSinceAbility = 0;
                        m_player->m_entityData.rollTime = 0;
                    }
                    break;
                case AbilityKick:
                    if (m_player->m_entityData.mp > 0.0f) {
                        m_player->m_entityData.currentAbility = AbilityKick;
                        m_player->m_entityData.timeSinceAbility = 0;
                        m_player->m_entityData.rollTime = 0;
                    }
                    break;
                case AbilitySwirlStrike:
                    m_player->m_entityData.currentAbility = AbilitySwirlStrike;
                    m_player->m_entityData.timeSinceAbility = 0;
                    m_player->m_entityData.rollTime = 0;
                    break;
                case AbilityBlock:
                case AbilityChargedShot:
                case AbilitySalvo:
                case AbilityChargeBoomerang:
                case AbilityCrush:
                case AbilitySwirl:
                case AbilityMonsterCharge:
                    // Held skills start once. 2.2.15: a shield bash out of the block, or a riposte made
                    // with the right button still down, plays out before the held skill comes back.
                    if(m_barAbilities[i]==AbilityChargeBoomerang && m_player->m_boomerangFlight)break;
                    if ((m_barAbilities[i] == AbilityBlock || m_player->m_entityData.currentAbility == combo::Riposte) &&
                        combo::isMove(m_player->m_entityData.currentAbility) &&
                        m_player->m_entityData.timeSinceAbility < m_player->attackDuration())
                        break;
                    if (m_player->m_entityData.currentAbility != m_barAbilities[i]) {
                        m_player->m_entityData.currentAbility = (unsigned char)m_barAbilities[i];
                        m_player->m_entityData.timeSinceAbility = 0;
                        m_player->m_entityData.rollTime = 0;
                    }
                    break;
                case AbilitySupportRay:
                    if (m_player->m_entityData.mp > 0.0f &&
                        m_player->m_entityData.currentAbility != m_barAbilities[i]) {
                        m_player->m_entityData.currentAbility = (unsigned char)m_barAbilities[i];
                        m_player->m_entityData.timeSinceAbility = 0;
                    }
                    break;
                case AbilityIntercept:
                    // A dash along the aim at 50 blocks a second, at most 5 up.
                    m_player->m_entityData.currentAbility = (unsigned char)m_barAbilities[i];
                    m_player->m_entityData.velocity = m_player->m_entityData.attackRotation;
                    m_player->m_leapDuration = (int)(m_player->m_entityData.velocity.length() / 50.0f * 1000.0f);
                    if (m_player->m_entityData.velocity.squaredLength() > 0.0f) {
                        m_player->m_entityData.velocity.normalize();
                        m_player->m_entityData.velocity *= 50.0f;
                        if (m_player->m_entityData.velocity[2] > 5.0f)
                            m_player->m_entityData.velocity[2] = 5.0f;
                    }
                    m_player->m_entityData.timeSinceAbility = 0;
                    m_player->m_entityData.rollTime = 0;
                    break;
                case AbilityRetreat:
                    // A jump back from the aim, faster with the skill.
                    m_player->m_entityData.retreat = -m_player->m_entityData.attackRotation;
                    m_player->m_entityData.retreat[2] = 0.0f;
                    if (m_player->m_entityData.retreat.squaredLength() > 0.0f) {
                        m_player->m_entityData.retreat.normalize();
                        m_player->m_entityData.retreat *=
                            RetreatSpeed + RetreatSkillSpeed * m_player->abilitySkillBonus(AbilityRetreat, -1);
                        m_player->m_entityData.retreat[2] =
                            RetreatRise + RetreatSkillRise * m_player->abilitySkillBonus(AbilityRetreat, -1);
                    }
                    m_player->m_skillCooldowns[AbilityRetreat] = m_player->cooldown(AbilityRetreat, -1);
                    break;
                case AbilityAim:
                    m_player->m_entityData.setToggles((1 << CreatureToggleSneaking), true);
                    m_player->m_skillCooldowns[AbilityAim] = m_player->cooldown(AbilityAim, -1);
                    break;
                case AbilityShuriken:
                    // A roll away from the aim at 30, 20 up, for 600 ms.
                    m_player->m_entityData.currentAbility = AbilityShuriken;
                    m_player->m_entityData.velocity = -m_player->m_entityData.attackRotation;
                    m_player->m_entityData.velocity[2] = 0.0f;
                    if (m_player->m_entityData.velocity.squaredLength() > 0.0f) {
                        m_player->m_entityData.velocity.normalize();
                        m_player->m_entityData.velocity *= 30.0f;
                        m_player->m_entityData.velocity[2] = 20.0f;
                    }
                    m_player->m_entityData.timeSinceAbility = 0;
                    m_player->m_entityData.rollTime = RollDurationMs;
                    break;
                default:
                    if (m_player->m_entityData.mp >= m_player->manaCost(m_barAbilities[i], -1)) {
                        m_player->m_entityData.currentAbility = (unsigned char)m_barAbilities[i];
                        m_player->m_entityData.timeSinceAbility = 0;
                        m_player->m_entityData.rollTime = 0;
                    }
                    break;
                }
            } else if (m_barAbilities[i] == m_player->m_entityData.currentAbility) {
                // The input is released while its held skill runs: the release form.
                switch (m_barAbilities[i]) {
                case AbilityCrush:
                    if (m_player->m_entityData.specialization == SpecializationGuardian) {
                        m_player->m_entityData.currentAbility = AbilityGuardianCrushStrike;
                        m_player->m_entityData.timeSinceAbility = 0;
                    } else {
                        m_player->m_entityData.currentAbility = AbilityCrushStrike;
                        m_player->m_entityData.timeSinceAbility = m_player->anticipationTime();
                    }
                    break;
                case AbilitySwirl:
                    m_player->m_entityData.currentAbility = AbilitySwirlStrike;
                    m_player->m_entityData.timeSinceAbility = m_player->anticipationTime();
                    break;
                case AbilityMonsterCharge:
                    m_player->m_entityData.currentAbility = AbilityMonsterChargeStrike;
                    m_player->m_entityData.timeSinceAbility = m_player->anticipationTime();
                    break;
                case AbilityChargedShot:
                    m_player->m_entityData.currentAbility = AbilityChargedShotRelease;
                    m_player->m_entityData.timeSinceAbility = 0;
                    break;
                case AbilitySalvo:
                    m_player->m_entityData.currentAbility = AbilitySalvoRelease;
                    m_player->m_entityData.timeSinceAbility = 0;
                    break;
                case AbilityChargeBoomerang:
                    m_player->m_entityData.currentAbility = AbilityThrowBoomerang;
                    m_player->m_entityData.timeSinceAbility = 0;
                    break;
                case AbilityChargeFireball:
                    m_player->m_entityData.currentAbility = AbilityFireball;
                    m_player->m_entityData.timeSinceAbility = 0;
                    break;
                case AbilityBlock:
                    m_player->m_entityData.currentAbility = AbilityBlockStrike;
                    m_player->m_entityData.timeSinceAbility = 0;
                    break;
                case Ability35:
                    m_player->m_entityData.currentAbility = AbilityNone;
                    m_player->m_entityData.timeSinceAbility = 0;
                    break;
                case AbilityBlockJab:
                    if (m_player->m_entityData.timeSinceAbility > m_player->attackDuration()) {
                        m_player->m_entityData.currentAbility = Ability3;
                        m_player->m_entityData.timeSinceAbility = m_player->attackDuration();
                    }
                    break;
                }
            }
        }
        // The left button's basic attack (not while intercepting), which also returns pet food from the
        // pet slot. 2.2.15: the weapon's combo chain and its branches (CombatCombos.h) instead of
        // Alpha's performAttack; the driver runs every frame (buffered presses, roll and air state).
        bool closeFoe = false;
        for (const NearbyCreature &close : nearby) {
            if (close.distanceSquared > 49.0f)
                break;
            if (close.creature != m_player && close.creature->m_entityData.hp > 0.0f &&
                m_world.isHostile(m_player, close.creature)) {
                closeFoe = true;
                break;
            }
        }
        // 2.2.16: the movement key held picks the weapon's directional string (CombatCombos.h): back
        // first, then forward, then a pure strafe.
        int comboDirection = combo::DirNone;
        {
            const int stickX = m_moveStick[0], stickY = m_moveStick[1];
            const bool back = m_inputs[InputKeyS] || stickY < -16000;
            const bool ahead = m_inputs[InputKeyW] || stickY > 16000;
            const bool left = m_inputs[InputKeyA] || stickX < -16000;
            const bool right = m_inputs[InputKeyD] || stickX > 16000;
            if (back && !ahead)
                comboDirection = combo::DirBack;
            else if (ahead && !back)
                comboDirection = combo::DirForward;
            else if (left != right)
                comboDirection = left ? combo::DirLeft : combo::DirRight;
        }
        // Patch 749: nor while a skill ability's stroke is being made (Technique::strokeMs): a held left button began
        // the next swing a few frames into the cut, and the swing took the figure back before the blade had moved.
        combo::drive(*m_player, m_world.getClock(), milliseconds, m_inputs[InputMouseLeft] != 0,
                     skillInput || skill_tree::strokeHeld(*m_player) ||
                         (m_player->m_boomerangFlight && boomerang::equipped(*m_player)),closeFoe,comboDirection);
        if (!skillInput && m_player->m_entityData.currentAbility != AbilityIntercept && m_inputs[InputMouseLeft]) {
            if (m_player->m_entityData.equipment.pet.category == ItemCategoryPetFood) {
                m_player->m_inventory.add(m_player->m_entityData.equipment.pet, -1);
                m_player->m_entityData.equipment.pet = Item();
            }
        }
        // A support ray on the right button and ability 29 on the left end with their button.
        if (!m_inputs[InputMouseRight] && m_barAbilities[AbilityBarMouseRight] == AbilitySupportRay &&
            m_player->m_entityData.currentAbility == AbilitySupportRay)
            m_player->m_entityData.currentAbility = AbilityNone;
        if (!m_inputs[InputMouseLeft] && m_barAbilities[AbilityBarMouseLeft] == Ability29 &&
            m_player->m_entityData.currentAbility == Ability29)
            m_player->m_entityData.currentAbility = AbilityNone;
        if (skillInput)
            m_player->m_entityData.setToggles((1 << CreatureToggleClimbing), false);
        m_inputs[InputMouseLeft] = parryLeftHeld; // the parry's mask ends with the attacks
        m_inputs[InputMouseRight] = parryRightHeld;
    }

    // Connected, the player's own hits, buffs and projectiles go to the server; the local server takes
    // the whole frame.
    if (m_socket) {
        for (std::list<HitPacket>::iterator it = updates.hits.begin(); it != updates.hits.end(); it++)
            if (it->attackerId == m_player->m_id)
                m_hits.push_back(*it);
        for (std::list<BuffPacket>::iterator it = updates.buffs.begin(); it != updates.buffs.end(); it++)
            if (it->sourceId == m_player->m_id)
                m_buffs.push_back(*it);
        for (std::list<BulletPacket>::iterator it = updates.projectiles.begin(); it != updates.projectiles.end(); it++)
            if (it->ownerId == m_player->m_id && !journey::thrownSpear(*it))
                m_projectiles.push_back(*it);
    }
    if (m_localServer)
        m_localServer->addServerUpdates(updates);

    // Unless the player sits, sleeps, rides, sneaks, holds a ray or the right button, an ability ends
    // after ten seconds; holding pet food, the player offers it (ability 82) half a second after the
    // attack.
    unsigned char current = m_player->m_entityData.currentAbility;
    if (current != AbilitySit && current != AbilityRidePet && current != AbilitySailBoat &&
        current != AbilityOfferPetFood && current != AbilitySleep && current != AbilityBlock && current != Ability35 &&
        current != AbilitySneak && current != AbilitySupportRay && current != Ability29 &&
        current != AbilityChargeFireball && !m_inputs[InputMouseRight]) {
        if (m_player->m_entityData.equipment.pet.category == ItemCategoryPetFood &&
            m_player->m_entityData.timeSinceAbility > m_player->attackDuration() + 500)
            m_player->m_entityData.currentAbility = AbilityOfferPetFood;
        else if (m_player->m_entityData.timeSinceAbility > 10000)
            m_player->m_entityData.currentAbility = AbilityNone;
    }

    NOVA_SPAN_END(UpdAbilities);
    NOVA_SPAN(UpdCamera);
    // The camera: its focus (m_cameraFocus) snaps to the player beyond 50 blocks and otherwise follows
    // it (in the menus it rests 50 blocks over the spawn point); eight probes around the camera
    // shorten its distance at solid blocks, and a camera left inside the terrain is moved along a ray
    // from the player. Then the matrices, with the shake.
    plasma::Matrix<float> orientation;
    orientation.identity();
    orientation.rotateZ(m_cameraRotation[2]);
    orientation.rotateY(m_cameraRotation[1]);
    orientation.rotateX(m_cameraRotation[0]);
    // The follow point, not last frame's collision pivot, carries the smoothing from frame to frame.
    // Feeding a lowered or shoulder pivot (FollowCamera.h) back into the follow made it decay toward
    // the player and be pushed out again by the next wall: the jitter along cave walls and stairs.
    // Anything else that moves the focus (a shrine arrival) is kept.
    static plasma::Vector<3, Fixed> cameraFollow, cameraPivot;
    static bool cameraFollowKept = false;
    if (cameraFollowKept && m_cameraFocus[0].raw == cameraPivot[0].raw && m_cameraFocus[1].raw == cameraPivot[1].raw &&
        m_cameraFocus[2].raw == cameraPivot[2].raw)
        m_cameraFocus = cameraFollow;
    cameraFollowKept = false;
    if (plasma::Vector<3, float>(m_cameraFocus - m_player->m_entityData.position).squaredLength() > 2500.0f)
        m_cameraFocus = m_player->m_entityData.position;
    if (!m_startScreen->isVisible() && !m_characterListScreen->isVisible() && !m_connectScreen->isVisible() &&
        !m_worldListScreen->isVisible()) {
        float factor = 0.0f;
        blend(factor, 1.0f, milliseconds, 0.025f);
        m_cameraFocus[0] += Fixed(factor) * (m_player->m_entityData.position[0] - m_cameraFocus[0]);
        m_cameraFocus[1] += Fixed(factor) * (m_player->m_entityData.position[1] - m_cameraFocus[1]);
        Fixed height = m_player->m_entityData.position[2] - Fixed(m_player->m_stepOffset);
        if (!m_characterCreationScreen->isVisible() && !m_worldCreationScreen->isVisible()) {
            unsigned char ability = m_player->m_entityData.currentAbility;
            if (ability == AbilitySleep || ability == AbilitySit) {
                height += Fixed(m_player->m_entityData.appearance.size[0] * 0.5f);
            } else {
                height += Fixed(m_player->m_entityData.appearance.size[2] * 0.5f);
                height += Fixed(ability == AbilityRidePet || ability == AbilitySailBoat ? 1.5f : 0.5f);
            }
        }
        // 2.2.16 (the player: "Dashing up too steep of a hill makes the camera big out a bit because of the big
        // steps"): the vertical follow leads with the body's smoothed rate of climb, so a fast climb
        // (a dash up a slope, each block a step-up) no longer leaves the pivot blocks below the head,
        // where the boom's terrain sweep (FollowCamera.h) cut it back to the body and let it go again
        // from step to step. Each step's jump is averaged into the rate; the focus never runs more
        // than a block below, or a little above, the head while climbing. Falling keeps Alpha's follow.
        {
            static float climbRate = 0.0f, lastHeight = 0.0f;
            static bool heightKnown = false;
            const float target = (float)height;
            if (!heightKnown || std::fabs(target - lastHeight) > 6.0f || milliseconds <= 0) {
                climbRate = 0.0f;
            } else {
                const float rate = (std::max)(-40.0f, (std::min)(40.0f, (target - lastHeight) * 1000.0f / (float)milliseconds));
                blend(climbRate, rate, milliseconds, 0.006f);
            }
            lastHeight = target;
            heightKnown = true;
            if (climbRate > 0.5f)
                m_cameraFocus[2] += Fixed(climbRate * 0.8f * (float)milliseconds * 0.001f);
            blend(m_cameraFocus[2], height, milliseconds, climbRate > 0.5f ? 0.008f : 0.005f);
            if (climbRate > 0.5f) {
                if (m_cameraFocus[2] > height + Fixed(0.25f))
                    m_cameraFocus[2] = height + Fixed(0.25f);
                if (m_cameraFocus[2] < height - Fixed(1.0f))
                    m_cameraFocus[2] = height - Fixed(1.0f);
            }
            // 2.2.39: travel the traveler chose (a glider dive, a line, a lift, a ladder) leads downward
            // as a climb leads upward, so a long dive or a ride down the line keeps the pivot at the head
            // instead of trailing blocks above it. An ordinary fall keeps Alpha's follow.
            if (airways::travelling(*m_player) && climbRate < -0.5f) {
                m_cameraFocus[2] += Fixed(climbRate * 0.8f * (float)milliseconds * 0.001f);
                if (m_cameraFocus[2] < height - Fixed(0.25f))
                    m_cameraFocus[2] = height - Fixed(0.25f);
                if (m_cameraFocus[2] > height + Fixed(1.0f))
                    m_cameraFocus[2] = height + Fixed(1.0f);
            }
        }
    } else if (menu_backdrop::live().load()) {
        // 2.2.222c: the menu world's title camera rises behind the lookout (MenuBackdrop.h).
        m_cameraFocus = menu_backdrop::lastShot().focus[2].raw != 0 ? menu_backdrop::lastShot().focus
                                                                     : menu_backdrop::titleShot(m_world).focus;
    } else {
        m_cameraFocus = plasma::Vector<3, Fixed>(m_world.spawnPoint());
        Field *field = m_world.getField((int)m_cameraFocus[0], (int)m_cameraFocus[1]);
        if (field)
            m_cameraFocus[2] = field->m_baseZ + field->m_size;
        m_cameraFocus[2] += Fixed(50);
    }
    m_cameraPosition = m_cameraFocus;
    plasma::Vector<3, float> cameraDirection =
        orientation.transformDirection(plasma::Vector<3, float>(0.0f, 0.0f, 1.0f));
    if (m_world.m_livingGeography && !m_world.getName().empty() && m_gameScreen->isVisible()) {
        if(!m_returnCamera && m_arrivalCameraYaw<0 && !m_remoteArrivalPending && !worldChangePending()) {
            m_fieldCamera=shrine_view::at(m_player->m_entityData.position,m_cameraRotation[0],m_cameraRotation[2],m_cameraDistance);
            m_fieldCameraObserved=true;
        }
        const auto backward=-1.0f*cameraDirection;
        const auto boom=follow_camera::fit(m_world,m_player->m_entityData.position,m_player->sightPosition(),
                                           m_cameraFocus,orientation,backward,
                                           m_boundMerchantId?(std::max)(6.5f,m_targetCameraDistance):m_targetCameraDistance,
                                           m_boundMerchantId,&m_counterSlide,milliseconds);
        cameraFollow=m_cameraFocus;
        m_cameraFocus=boom.focus;
        cameraPivot=m_cameraFocus;cameraFollowKept=true;
        const float distance=boom.distance;
        // Keep the player's desired zoom independent of the collision result.
        // Otherwise the near-plane threshold can pin a fast client at zero zoom.
        if (distance<m_actualCameraDistance)
            m_actualCameraDistance=distance;
        else
            blend(m_actualCameraDistance,distance,milliseconds,.012f);
        m_cameraPosition=m_cameraFocus+plasma::Vector<3,Fixed>(m_actualCameraDistance*backward);
    } else if (menu_backdrop::live().load() && (m_startScreen->isVisible() || m_connectScreen->isVisible())) {
        // 2.2.222c: the title camera turns in place over the lookout, clear of the ground by
        // construction (MenuBackdrop.h titleShot); the terrain probes below made it jump.
        m_targetCameraDistance = m_actualCameraDistance = menu_backdrop::TitleOrbit;
        m_cameraPosition = m_cameraFocus - plasma::Vector<3, Fixed>(menu_backdrop::TitleOrbit * cameraDirection);
    } else {
        m_cameraPosition = m_cameraPosition - plasma::Vector<3, Fixed>(m_targetCameraDistance * cameraDirection);
        // The camera comes nearer while a corner of the half-block cube around it (corners 0.25 blocks
        // out) is in a solid block.
        float cameraDistance = m_targetCameraDistance;
        for (int x = 0; x < 2; x++) {
            for (int y = 0; y < 2; y++) {
                for (int z = 0; z < 2; z++) {
                    plasma::Vector<3, Fixed> probe =
                        m_cameraPosition +
                        plasma::Vector<3, Fixed>(Fixed(x - 0.5), Fixed(y - 0.5), Fixed(z - 0.5)) * Fixed(0.5);
                    if (m_world.getBlock(probe[0], probe[1], probe[2], 0).isSolid()) {
                        float shortened = m_targetCameraDistance -
                                          m_world.rayLength(probe, cameraDirection, m_targetCameraDistance, true, true);
                        if (shortened < cameraDistance)
                            cameraDistance = shortened;
                    }
                }
            }
        }
        m_targetCameraDistance = cameraDistance;
        m_cameraPosition = m_cameraFocus - plasma::Vector<3, Fixed>(cameraDistance * cameraDirection);
        m_actualCameraDistance = m_targetCameraDistance;
        if (m_world.getBlock(m_cameraPosition[0], m_cameraPosition[1], m_cameraPosition[2], 0).isSolid()) {
            plasma::Vector<3, float> fromPlayer(m_cameraPosition - m_player->m_entityData.position);
            if (fromPlayer.squaredLength() > 0.0f) {
                fromPlayer.normalize();
                float length =
                    m_world.rayLength(m_player->m_entityData.position, fromPlayer, CameraEscapeRayLength, true, true);
                if (length >= 0.0f)
                    m_cameraPosition = m_player->m_entityData.position + plasma::Vector<3, Fixed>(length * fromPlayer);
            }
        }
    }
    m_cameraMatrix.identity();
    m_cameraMatrix.translate(plasma::Vector<3, float>(m_cameraPosition));
    m_cameraMatrix.rotateZ(m_cameraRotation[2]);
    m_cameraMatrix.rotateY(m_cameraRotation[1]);
    m_cameraMatrix.rotateX(m_cameraRotation[0]);
    m_worldViewMatrix.identity();
    m_worldViewMatrix.rotateX(-m_cameraRotation[0]);
    m_worldViewMatrix.rotateY(-m_cameraRotation[1]);
    m_worldViewMatrix.rotateZ(-m_cameraRotation[2]);
    m_worldViewMatrix.translate(-plasma::Vector<3, float>(m_cameraPosition));
    // The drawing origin is the camera's focus, not the camera.
    m_drawOriginX = -m_cameraFocus[0];
    m_drawOriginY = -m_cameraFocus[1];
    // The shake: half its amount, along two cosines of the world clock (0.03 and 0.04 radians per
    // millisecond).
    m_viewMatrix.identity();
    float halfShake = m_screenShake * 0.5f;
    m_viewMatrix.translate((float)cos(m_world.getClock() * 0.03f) * halfShake,
                           (float)cos(m_world.getClock() * 0.04f) * halfShake);
    // 2.2.223: a queasy meal from the cooking pot sways the view a few degrees (CookingMeal.h); aim is untouched.
    const float queasyPitch = m_player ? cooking::swayDegrees(*m_player, (long long)GetTickCount64(), 0) : 0.f;
    const float queasyYaw = m_player ? cooking::swayDegrees(*m_player, (long long)GetTickCount64(), 1) : 0.f;
    m_viewMatrix.rotateX(-(m_cameraRotation[0] + queasyPitch));
    m_viewMatrix.rotateY(-m_cameraRotation[1]);
    m_viewMatrix.rotateZ(-(m_cameraRotation[2] + queasyYaw));
    m_viewMatrix.translate(
        plasma::Vector<3, float>(m_cameraPosition + plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0))) *
        -1.0f);
    blend(m_screenShake, 0.0f, milliseconds, 0.005f);

    // The streaming requests for the worker threads: the chunk window around the camera, the camera's
    // block and zone, the zones of the local players (every player with a local server) and those of
    // them, and of their regions, that still have no data (only asked of a server).
    EnterCriticalSection(&m_streamingLock);
    // Convert through float: far from the origin this rounds to whole blocks, whereas an integer conversion of Fixed would truncate.
    m_chunkOrigin =
        plasma::Vector<2, int>(plasma::Vector<2, float>((float)(m_cameraPosition[0] / 32 - m_viewDistance / 2),
                                                        (float)(m_cameraPosition[1] / 32 - m_viewDistance / 2)));
    m_cameraBlock =
        plasma::Vector<2, int>(plasma::Vector<2, float>((float)m_cameraPosition[0], (float)m_cameraPosition[1]));
    m_streamStreet=m_firstStreet;
    m_playerZones.clear();
    if (m_localServer) {
        for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin();
             it != m_world.m_creatures.end(); it++) {
            Creature *creature = it->second;
            if (creature && creature->m_entityData.hostilityType == HostilityPlayer)
                m_playerZones.push_back(
                    plasma::Vector<2, int>((int)creature->m_entityData.position[0] / BlocksPerZone,
                                           (int)creature->m_entityData.position[1] / BlocksPerZone));
        }
    } else {
        m_playerZones.push_back(plasma::Vector<2, int>((int)m_player->m_entityData.position[0] / BlocksPerZone,
                                                       (int)m_player->m_entityData.position[1] / BlocksPerZone));
    }
    m_zoneRequests.clear();
    m_regionRequests.clear();
    // Emit the first generated/ungenerated zone and each subsequent transition even
    // when a request never reaches the sending thread. Ordinary runs only read the opt-in flag.
    if(m_socket && playtest::tracingZoneStream() && !m_playerZones.empty()) {
        const auto &here=m_playerZones.front();
        auto *z=m_world.zone(here[0],here[1]);
        static int oldX=-1,oldY=-1,oldNeed=-2,oldBase=-2;
        const int need=z?z->m_needsServerUpdate:-1,base=z?z->m_travelCampBase:-1;
        if(oldX!=here[0] || oldY!=here[1] || oldNeed!=need || oldBase!=base) {
            playtest::zoneStream("guest-position",here[0],here[1],need,base,z?int(z->m_objects.size()):-1);
            oldX=here[0];oldY=here[1];oldNeed=need;oldBase=base;
        }
    }
    for (std::list<plasma::Vector<2, int>>::iterator it = m_playerZones.begin(); it != m_playerZones.end(); it++) {
        Zone *zone = m_world.zone((*it)[0], (*it)[1]);
        if (zone && zone->m_needsServerUpdate)
            m_zoneRequests.push_back(*it);
        Region *region = m_world.getRegion((*it)[0] / ZonesPerRegion, (*it)[1] / ZonesPerRegion);
        if (region && region->m_needsServerUpdate)
            m_regionRequests.push_back(plasma::Vector<2, int>((*it)[0] / ZonesPerRegion, (*it)[1] / ZonesPerRegion));
    }
    m_cameraZone = plasma::Vector<2, int>(plasma::Vector<2, float>((float)(m_cameraPosition[0] / BlocksPerZone),
                                                                   (float)(m_cameraPosition[1] / BlocksPerZone)));
    if (!m_socket) {
        m_zoneRequests.clear();
        m_regionRequests.clear();
    }
    LeaveCriticalSection(&m_streamingLock);
    m_world.leaveRegions();
    m_engine->advance(milliseconds);
}

// Rebuilds the character list: a preview per saved character and one more, empty, for a new
// character (updateWorldList's counterpart).
void GameController::refreshCharacterList()
// Rows of 600 x 220 pixels, 230 apart from y 50, at x 300.
{
    m_selectCharacterButton->setParent(0);
    m_characterMenuButton->setParent(0);
    m_deleteCharacterButton->setParent(0);
    m_characterListScreen->destroyChildren();
    m_characterRows.clear();
    for (int i = 0; i < (int)m_characters.size() + 1; ++i) {
        plasma::Node *node = m_blackWidget->instance(m_characterListScreen);
        node->setTransformation(node->transformation()->clone());
        node->setDisplay(node->display()->clone());
        node->widget()->resizeTo(600.0f, 220.0f, true);
        plasma::Node *previewNode = m_engine->createNode(0, 0, 0, 0);
        Creature *character = 0;
        if (i < (int)m_characters.size())
            character = m_characters[i];
        CharacterPreviewWidget *preview = new CharacterPreviewWidget(m_engine, previewNode, this);
        preview->m_creature = character;
        node->moveIntoWidget(m_blackWidget->getName(), preview, true);
        node->widget()->moveTo(300.0f, (float)(50 + i * 230), true);
        m_characterRows.push_back(node);
    }
    m_characterListScreen->initializeWidgets();
    m_selectCharacterButton->setParent(m_characterListScreen);
    m_characterMenuButton->setParent(m_characterListScreen);
    m_deleteCharacterButton->setParent(m_characterListScreen);
}

// Whether a block of the type shows its face towards a neighbour: towards the open, and towards
// water unless the block is water itself.
static inline bool isFaceOpen(unsigned char type, int neighbourType)
{
    return neighbourType == BlockAir || (type != BlockWater && neighbourType == BlockWater);
}

void GameController::updateChunk(int x, int y)
{
    if (x < 0 || y < 0 || x * BlocksPerChunk >= BlocksPerWorld || y * BlocksPerChunk >= BlocksPerWorld)
        return;
    Chunk *chunk = &m_chunks[(y % m_viewDistance) * m_viewDistance + x % m_viewDistance];

    // Solid and water geometry retain their own emission order. The two
    // ranges share one upload and use the same quad index template.
    std::vector<std::vector<Vertex>> solidVertices,waterVertices;

    int x0 = x * BlocksPerChunk;
    int y0 = y * BlocksPerChunk;
    // 2.2.14 (the player: "the game freezes a lot more often now"): the mesh is built under the zone lock,
    // which the frame needs too (received blocks, and the regions behind a streaming eviction). At
    // below-normal priority a busy desktop could leave this thread holding it for seconds, so it
    // runs at normal priority while it meshes, and gives the lock up between columns when someone
    // waits (yieldZones).
    ZoneLockPriority urgent;
    m_world.enterZones();
    // Streaming can replace a region between the worker's optimistic test and this snapshot.
    // A missing zone has solid fallback blocks and would generate a permanently blank mesh.
    if (!canMesh(x,y)) {
        m_world.leaveZones();
        return;
    }
    // 2.2.222g: this chunk's columns at hand for the scans and the shading (MeshWindow.h); looked up
    // again whenever the zone lock was lent out.
    mesh_window::Open meshWindow(m_world, x0, y0);
    mesh_window::Window &window = mesh_window::window();
    auto lentZones = [&]() {
        if (!m_world.yieldZones())
            return false;
        window.refill(m_world, x0, y0);
        return true;
    };
    // A chunk at a zone's border relights 16 columns around it, a chunk that needs a remesh 4.
    if (chunk->needsRemesh || x0 % BlocksPerZone == 0 || y0 % BlocksPerZone == 0 ||
        x0 % BlocksPerZone == BlocksPerZone - BlocksPerChunk || y0 % BlocksPerZone == BlocksPerZone - BlocksPerChunk) {
        int margin = chunk->needsRemesh ? 4 : 16;
        m_world.computeLight(x0 - margin, y0 - margin, x0 + BlocksPerChunk + margin, y0 + BlocksPerChunk + margin, 0,
                             0);
    }
    // 2.2.17 (freezes): the relight of a zone-border chunk (a 64 x 64-column window) and the depth and
    // sky scans below held the zones without a break; a waiter (the frame's block edits, the map thread
    // behind which the frame can wait) gets them between these steps too.
    if (lentZones() && !canMesh(x, y)) {
        m_world.leaveZones();
        return;
    }

    // Deep interiors: the sealed floors far under the ground (town mines and Scar floors, every
    // block of them carrying BlockFlagInterior) can hold more faces than the whole surface around
    // them. While the camera is above the chunk's lowest ground they cannot be seen, so they are
    // left out of the mesh, the vertex budget and the frame; they return when the camera goes
    // below that ground (the chunk thread remeshes such chunks when the camera crosses it).
    int depthTop = 1 << 30;
    for (int bx = x0 - 1; bx <= x0 + 32; bx++) {
        for (int by = y0 - 1; by <= y0 + 32; by++) {
            const Field *field = window.field(m_world, bx, by);
            if (!field)
                continue;
            int i = field->m_size - 1;
            while (i >= 0 && !field->m_blocks[i].isSolid())
                --i;
            depthTop = (std::min)(depthTop, field->m_baseZ + i);
        }
    }
    if (depthTop == (1 << 30))
        depthTop = 0;
    const int deepCut = depthTop - Chunk::DeepCut;
    if (lentZones() && !canMesh(x, y)) { // 2.2.17: between the depth scans
        m_world.leaveZones();
        return;
    }
    bool depthSplit = false;
    for (int bx = x0; bx < x0 + 32 && !depthSplit; bx++)
        for (int by = y0; by < y0 + 32 && !depthSplit; by++) {
            const Field *field = window.field(m_world, bx, by);
            depthSplit = field && field->m_baseZ < deepCut;
        }
    const int eye = Chunk::eyeZ().load(std::memory_order_relaxed);
    const bool wasDeep = chunk->position == plasma::Vector<2, int>(x, y) && chunk->meshedDeep;
    const bool meshDeep = !depthSplit || (wasDeep ? eye < depthTop + 6 : eye < depthTop - 2);
    // A block left out: sealed (interior) and below the cut while the camera is above ground.
    // 2.2.6: below ground, deep interiors outside the eye's band (other stacked floors) are left out too.
    const bool banded = meshDeep && depthSplit && eye < depthTop - 2;
    auto sealedDeep = [&](const Block &block, int z) {
        return z < deepCut && (block.type & (1 << BlockFlagInterior)) &&
               (!meshDeep || (banded && (z < eye - Chunk::DeepBand || z > eye + Chunk::DeepUp)));
    };
    // 2.2.12 floor skies (FloorSkyLine.h, FloorSky.inl): while the viewer stands on a sky floor, its rock
    // over the sky line and its open cells' roofs are left out of this chunk's mesh, as air for the faces
    // round them, so the walls end in flat tops and the overhangs become sheer cliffs. Render only: the
    // blocks and collision are unchanged.
    const uint64_t skyHide = Chunk::skyHide().load(std::memory_order_relaxed);
    const uint64_t skyKey = floor_sky_line::covers(skyHide, x, y) ? skyHide : 0;
    // The window reaches the corner shading's three blocks round the chunk (GameControllerShading.cpp),
    // which lights a face bared by the cut as open air (floor_sky_line::meshCut).
    static std::vector<int> skyFrom, skyUntil;
    static std::vector<unsigned char> skyRoof;
    floor_sky_line::MeshCut skyWindow;
    if (skyKey) {
        constexpr int Side = floor_sky_line::MeshCut::Side;
        skyFrom.assign(Side * Side, INT_MAX);
        skyUntil.assign(Side * Side, INT_MIN);
        skyRoof.assign(Side * Side, 0);
        skyWindow.x0 = x0 - floor_sky_line::MeshCut::Margin;
        skyWindow.y0 = y0 - floor_sky_line::MeshCut::Margin;
        if (town_depths::skyHideTable(m_world, floor_sky_line::townX(skyKey), floor_sky_line::townY(skyKey),
                                      floor_sky_line::floorOf(skyKey), skyWindow.x0, skyWindow.y0, Side, Side,
                                      skyFrom.data(), skyUntil.data(), skyRoof.data())) {
            skyWindow.from = skyFrom.data();
            skyWindow.until = skyUntil.data();
            // What hangs from a roof left out (dripstone, crystals, roots: at most six blocks, and never
            // reaching a walker) goes with it; a pillar or a tree that stands on the ground stays.
            for (int j = 0; j < Side; ++j)
                for (int i = 0; i < Side; ++i) {
                    const int k = j * Side + i;
                    if (!skyRoof[k])
                        continue;
                    const int bx = skyWindow.x0 + i, by = skyWindow.y0 + j;
                    int run = 0;
                    while (run < 8 && window.block(m_world, bx, by, skyFrom[k] - 1 - run).isSolid())
                        ++run;
                    if (run > 0 && run <= 7 && window.block(m_world, bx, by, skyFrom[k] - 1 - run).blockType() == BlockAir)
                        skyFrom[k] -= run;
                }
        }
    }
    const bool skyCut = skyWindow.from != nullptr;
    struct SkyShade {   // the shading reads the cut only while this chunk is meshed
        explicit SkyShade(const floor_sky_line::MeshCut *cut) { floor_sky_line::meshCut() = cut; }
        ~SkyShade() { floor_sky_line::meshCut() = nullptr; }
    } skyShade(skyCut ? &skyWindow : nullptr);
    auto hidden = [&](int bx, int by, int z) { return skyCut && skyWindow.hides(bx, by, z); };
    auto typeAt = [&](int bx, int by, int z) -> unsigned char {
        return hidden(bx, by, z) ? (unsigned char)BlockAir : window.block(m_world, bx, by, z).blockType();
    };

    // The lowest and the highest block that shows a face. Where a column lies below its neighbours,
    // the blocks under it show down to the lowest neighbour's base.
    int minZ = 0;
    int maxZ = 0;
    bool first = true;
    // Store only exposed cells and their six faces during the height scan.
    // No world pointers survive a yield, and no masks survive a chunk build.
    struct SurfaceCell { int z; unsigned mask; };
    static thread_local std::vector<SurfaceCell> exposed, rescanned;
    exposed.clear();
    size_t offsets[BlocksPerChunk*BlocksPerChunk+1];
    int freshFrom=x0;
    auto scanColumn=[&](int bx,int by,Field *field,bool measure) {
        auto &cells=measure?exposed:rescanned;
        int low = field->m_baseZ;
        int top = field->m_size + field->m_baseZ;
        if (top < 1)
            top = 1;
        Field *neighbour = window.field(m_world, bx - 1, by);
        if (neighbour)
            low = std::min(neighbour->m_baseZ, low);
        neighbour = window.field(m_world, bx + 1, by);
        if (neighbour)
            low = std::min(neighbour->m_baseZ, low);
        neighbour = window.field(m_world, bx, by - 1);
        if (neighbour)
            low = std::min(neighbour->m_baseZ, low);
        neighbour = window.field(m_world, bx, by + 1);
        if (neighbour)
            low = std::min(neighbour->m_baseZ, low);
        if (measure && neighbour)
            maxZ = std::max(neighbour->m_size + neighbour->m_baseZ, maxZ);
        for (int z = low - 1; z < top; z++) {
            const Block &cell = window.block(m_world, bx, by, z);
            unsigned char type = cell.type & BlockTypeMask;
            if (type == BlockAir || sealedDeep(cell, z) || hidden(bx, by, z))
                continue;
            unsigned mask=0;
            if(isFaceOpen(type, typeAt(bx - 1, by, z)))mask|=1u;
            if(isFaceOpen(type, typeAt(bx + 1, by, z)))mask|=2u;
            if(isFaceOpen(type, typeAt(bx, by - 1, z)))mask|=4u;
            if(isFaceOpen(type, typeAt(bx, by + 1, z)))mask|=8u;
            if(isFaceOpen(type, typeAt(bx, by, z - 1)))mask|=16u;
            if(isFaceOpen(type, typeAt(bx, by, z + 1)))mask|=32u;
            if(!mask)continue;
            cells.push_back({z,mask});
            if(measure) {
                if(first || z<minZ)minZ=z;
                if(first || z>maxZ)maxZ=z;
                first=false;
            }
        }
    };
    for(int bx=x0;bx<x0+BlocksPerChunk;++bx) {
        if(bx>x0 && lentZones()) {
            if(!canMesh(x,y)) {
                m_world.leaveZones();
                return;
            }
            freshFrom=bx;
        }
        for(int by=y0;by<y0+BlocksPerChunk;++by) {
            offsets[(bx-x0)*BlocksPerChunk+(by-y0)]=exposed.size();
            Field *field=window.field(m_world,bx,by);
            if(field)scanColumn(bx,by,field,true);
        }
    }
    offsets[BlocksPerChunk*BlocksPerChunk]=exposed.size();

    // Each resident column has an exposed ground or water surface. An empty scan cannot
    // replace the previous mesh or mark this full-height chunk ready to play.
    if (first) {
        // 2.2.12: a chunk whose every face is under the floor sky's cut keeps its old mesh (the clip
        // plane hides it) and is not asked for again.
        if (skyKey) {
            EnterCriticalSection(&chunk->lock);
            if (chunk->position == plasma::Vector<2, int>(x, y))
                chunk->skyKey = skyKey;
            LeaveCriticalSection(&chunk->lock);
        }
        m_world.leaveZones();
        return;
    }
    int slices = (maxZ - minZ) / 250 + 1;
    solidVertices.resize(slices);
    waterVertices.resize(slices);

    // The faces: for every block of every column, a quad towards each neighbour that leaves it open,
    // each corner shaded.
    typedef plasma::Vector<3, int> Normal;
    Zone *zone = m_world.zone(x0 / BlocksPerZone, y0 / BlocksPerZone);
    for (int bx = x0; bx < x0 + 32; bx++) {
        // 2.2.14: between columns of the chunk, the zone lock goes to a waiting thread. Its zones may
        // have been unloaded meanwhile: then the chunk is left for a later pass.
        if (bx > x0 && lentZones()) {
            freshFrom=x0+BlocksPerChunk;
            if (!canMesh(x, y)) {
                m_world.leaveZones();
                return;
            }
            zone = m_world.zone(x0 / BlocksPerZone, y0 / BlocksPerZone);
        }
        for (int by = y0; by < y0 + 32; by++) {
            Field *field = window.field(m_world, bx, by);
            if (!field)
                continue;
            int localX = bx - x0;
            int localY = by - y0;
            const int column=localX*BlocksPerChunk+localY;
            // Only use results collected since the last lock handoff.
            const bool fresh=bx>=freshFrom;
            if(!fresh) {
                rescanned.clear();
                scanColumn(bx,by,field,false);
            }
            const auto &cells=fresh?exposed:rescanned;
            const size_t end=fresh?offsets[column+1]:cells.size();
            for(size_t n=fresh?offsets[column]:0;n<end;++n) {
                const int z=cells[n].z;
                const unsigned mask=cells[n].mask;
                if(z<minZ || z>maxZ) {
                    // A newly exposed face needs different bounds. Retry on
                    // the next worker pass and leave the current mesh up.
                    m_world.leaveZones();
                    return;
                }
                const int slice=(z-minZ)/250;
                const int sliceBase=slice*250+minZ;
                const Block &block=window.block(m_world,bx,by,z);
                const unsigned char type=block.type & BlockTypeMask;
                plasma::Vector<4, float> color =
                    plasma::Vector<4, float>(block.color[0], block.color[1], block.color[2], 255.0f) / 255.0f;
                // Under the stored column the blocks are not kept: the terrain's colour, blended into the colour
                // of the column's lowest block over the first ten blocks when that one is solid.
                if (z < field->m_baseZ) {
                    float depth = (field->m_baseZ - z) * 0.1f;
                    if (depth > 1.0f)
                        depth = 1.0f;
                    plasma::Vector<3, float> terrain;
                    if (field->getBlock(0).isSolid()) {
                        const Block &bottom = field->getBlock(0);
                        terrain = m_world.rockColor(bx, by, z, zone) * depth / 255.0f +
                                  plasma::Vector<3, float>(bottom.color[0], bottom.color[1], bottom.color[2]) *
                                      (1.0f - depth) / 255.0f;
                    } else {
                        terrain = m_world.rockColor(bx, by, z, zone) / 255.0f;
                    }
                    color = plasma::Vector<4, float>(terrain[0], terrain[1], terrain[2], 1.0f);
                }

                // Water is tinted blue by its blue (from 0.1, 0.2, 1 to 0.3, 0.4, 1, RGBA), and its faces go to
                // the water pass.
                auto &faces = type==BlockWater ? waterVertices[slice] : solidVertices[slice];
                if (type == BlockWater) {
                    color = plasma::Vector<4, float>(0.1f, 0.2f, 1.0f, 1.0f) * (1.0f - color[2]) +
                            plasma::Vector<4, float>(0.3f, 0.4f, 1.0f, 1.0f) * color[2];
                }

                const bool cavernBounce=block.isInterior() && zone && zone->m_cavernLandscape &&
                    zone->m_depthTownX>=0 && m_world.m_livingGeography && m_world.m_marketTerritories>=7;
                const size_t faceStart=faces.size();
                if (mask & 1u) {
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY, z - sliceBase),
                                                     Normal(-1, 0, 0),
                                                     shade(bx, by, z, color, Normal(-1, 0, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY, z - sliceBase + 1),
                                                     Normal(-1, 0, 0),
                                                     shade(bx, by, z + 1, color, Normal(-1, 0, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY + 1, z - sliceBase + 1),
                                                     Normal(-1, 0, 0),
                                                     shade(bx, by + 1, z + 1, color, Normal(-1, 0, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY + 1, z - sliceBase),
                                                     Normal(-1, 0, 0),
                                                     shade(bx, by + 1, z, color, Normal(-1, 0, 0), false,cavernBounce)));
                }
                if (mask & 2u) {
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY, z - sliceBase),
                                                     Normal(1, 0, 0),
                                                     shade(bx + 1, by, z, color, Normal(1, 0, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY + 1, z - sliceBase),
                                                     Normal(1, 0, 0),
                                                     shade(bx + 1, by + 1, z, color, Normal(1, 0, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY + 1, z - sliceBase + 1),
                                                     Normal(1, 0, 0),
                                                     shade(bx + 1, by + 1, z + 1, color, Normal(1, 0, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY, z - sliceBase + 1),
                                                     Normal(1, 0, 0),
                                                     shade(bx + 1, by, z + 1, color, Normal(1, 0, 0), false,cavernBounce)));
                }
                if (mask & 4u) {
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY, z - sliceBase),
                                                     Normal(0, -1, 0),
                                                     shade(bx, by, z, color, Normal(0, -1, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY, z - sliceBase),
                                                     Normal(0, -1, 0),
                                                     shade(bx + 1, by, z, color, Normal(0, -1, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY, z - sliceBase + 1),
                                                     Normal(0, -1, 0),
                                                     shade(bx + 1, by, z + 1, color, Normal(0, -1, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY, z - sliceBase + 1),
                                                     Normal(0, -1, 0),
                                                     shade(bx, by, z + 1, color, Normal(0, -1, 0), false,cavernBounce)));
                }
                if (mask & 8u) {
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY + 1, z - sliceBase),
                                                     Normal(0, 1, 0),
                                                     shade(bx, by + 1, z, color, Normal(0, 1, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY + 1, z - sliceBase + 1),
                                                     Normal(0, 1, 0),
                                                     shade(bx, by + 1, z + 1, color, Normal(0, 1, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY + 1, z - sliceBase + 1),
                                                     Normal(0, 1, 0),
                                                     shade(bx + 1, by + 1, z + 1, color, Normal(0, 1, 0), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY + 1, z - sliceBase),
                                                     Normal(0, 1, 0),
                                                     shade(bx + 1, by + 1, z, color, Normal(0, 1, 0), false,cavernBounce)));
                }
                if (mask & 16u) {
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY, z - sliceBase),
                                                     Normal(0, 0, -1),
                                                     shade(bx, by, z, color, Normal(0, 0, -1), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY + 1, z - sliceBase),
                                                     Normal(0, 0, -1),
                                                     shade(bx, by + 1, z, color, Normal(0, 0, -1), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY + 1, z - sliceBase),
                                                     Normal(0, 0, -1),
                                                     shade(bx + 1, by + 1, z, color, Normal(0, 0, -1), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY, z - sliceBase),
                                                     Normal(0, 0, -1),
                                                     shade(bx + 1, by, z, color, Normal(0, 0, -1), false,cavernBounce)));
                }
                if (mask & 32u) {
                    // Wet ground under the open carries a film of water.
                    if (type == BlockWet && typeAt(bx, by, z + 1) == BlockAir) {
                        waterVertices[slice].push_back(
                            Vertex(plasma::Vector<3, int>(localX, localY, z - sliceBase + 1), Normal(0, 0, 1),
                                   shade(bx, by, z + 1, plasma::Vector<4, float>(0.0f, 0.0f, 1.0f, 1.0f),
                                         Normal(0, 0, 1), false)));
                        waterVertices[slice].push_back(
                            Vertex(plasma::Vector<3, int>(localX + 1, localY, z - sliceBase + 1), Normal(0, 0, 1),
                                   shade(bx + 1, by, z + 1, plasma::Vector<4, float>(0.0f, 0.0f, 1.0f, 1.0f),
                                         Normal(0, 0, 1), false)));
                        waterVertices[slice].push_back(
                            Vertex(plasma::Vector<3, int>(localX + 1, localY + 1, z - sliceBase + 1), Normal(0, 0, 1),
                                   shade(bx + 1, by + 1, z + 1, plasma::Vector<4, float>(0.0f, 0.0f, 1.0f, 1.0f),
                                         Normal(0, 0, 1), false)));
                        waterVertices[slice].push_back(
                            Vertex(plasma::Vector<3, int>(localX, localY + 1, z - sliceBase + 1), Normal(0, 0, 1),
                                   shade(bx, by + 1, z + 1, plasma::Vector<4, float>(0.0f, 0.0f, 1.0f, 1.0f),
                                         Normal(0, 0, 1), false)));
                    }
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY, z - sliceBase + 1),
                                                     Normal(0, 0, 1),
                                                     shade(bx, by, z + 1, color, Normal(0, 0, 1), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY, z - sliceBase + 1),
                                                     Normal(0, 0, 1),
                                                     shade(bx + 1, by, z + 1, color, Normal(0, 0, 1), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX + 1, localY + 1, z - sliceBase + 1),
                                                     Normal(0, 0, 1),
                                                     shade(bx + 1, by + 1, z + 1, color, Normal(0, 0, 1), false,cavernBounce)));
                    faces.push_back(Vertex(plasma::Vector<3, int>(localX, localY + 1, z - sliceBase + 1),
                                                     Normal(0, 0, 1),
                                                     shade(bx, by + 1, z + 1, color, Normal(0, 0, 1), false,cavernBounce)));
                }
                if(type==13 && block.isInterior() && m_world.m_livingGeography && m_world.m_marketTerritories>=7) {
                    // Keep the emitter's own pigment through AO and encode its lit face
                    // in the unused high part of the normal byte. Mesh layout stays identical.
                    const auto pigment=D3DCOLOR_ARGB(255,block.color[0],block.color[1],block.color[2]);
                    for(size_t i=faceStart;i<faces.size();++i) {
                        faces[i].color=pigment;
                        faces[i].normal+=8;
                    }
                }
            }
        }
    }
    m_world.leaveZones();

    plasma::Vector<3, Fixed> boundsMin = plasma::Vector<3, Fixed>(Fixed(x0), Fixed(y0), Fixed(minZ));
    plasma::Vector<3, Fixed> boundsMax(Fixed(x0 + BlocksPerChunk + 1), Fixed(y0 + BlocksPerChunk + 1), Fixed(maxZ + 1));

    // 2.2.17 (freezes): no Direct3D call on this thread. The slices' meshes are kept as CPU copies in
    // their ChunkBuffers and the game thread uploads them when it publishes the chunk (ChunkScan in
    // render, a few per frame). 2.2.15's sampled 13.7 s Present had this thread inside its
    // CreateVertexBuffer/Lock under the device lock; 2.2.16 moved the map thread's uploads, this
    // moves the last worker uploads.

    // The zone's plants in the chunk, lit from their block.
    std::list<Plant> plants;
    m_world.enterZones();
    zone = m_world.zone(x0 / BlocksPerZone, y0 / BlocksPerZone);
    if (zone) {
        for (std::list<Plant>::iterator plant = zone->m_plants.begin(); plant != zone->m_plants.end(); ++plant) {
            if (plasma::Vector<2, int>((int)Fixed((long long)(plant->position[0].raw * 0.03125)),
                                       (int)Fixed((long long)(plant->position[1].raw * 0.03125))) ==
                plasma::Vector<2, int>(x, y)) {
                if((shore_banks::bankPlant(plant->type) || (plant->flags&(1<<PlantFlagRiverRoot))) &&
                   !shore_banks::rooted(m_world,*zone,*plant))
                    continue;
                if ((plant->flags & (1<<PlantFlagNeedsLitBracket)) &&
                    !wollay::lampFitted(m_world,*zone,int(plant->position[0]),int(plant->position[1]),int(plant->position[2])))
                    continue;
                plant->daylight = (float)m_world.cubeLight((int)plant->position[0], (int)plant->position[1],
                                                           (int)plant->position[2], 0, 0);
                // A reed or a bush can grow out of a dark ditch into open light.
                // Sample inside the actual plant height and stop at the first roof.
                if((plant->flags&(1<<PlantFlagSway)) && plant->type<m_plantSprites.size() && m_plantSprites[plant->type]) {
                    auto *art=m_plantSprites[plant->type];
                    const int up=std::clamp(int(art->sizeZ()*plant->scale*.76f),0,12);
                    const int px=int(plant->position[0]),py=int(plant->position[1]),pz=int(plant->position[2]);
                    int crown=int(plant->daylight);
                    for(int dz=1;dz<=up;++dz) {
                        if(m_world.getBlock(px,py,pz+dz,zone).isSolid())break;
                        crown=(std::max)(crown,int(m_world.cubeLight(px,py,pz+dz,zone,0)));
                    }
                    plant->daylight+=.53f*(crown-plant->daylight);
                }
                // The paper and the stew sit below two open, recessed side windows.
                // Sample the real aperture at the sill while this chunk is meshed.
                // The ambient shader still applies the world's sun and weather.
                if (plant->type == PlantInnRoadMap || plant->type == PlantInnStewPot) {
                    const bool map = plant->type == PlantInnRoadMap;
                    const bool turned = plant->rotation == (map ? 180.f : 90.f);
                    const int sill = int(plant->position[2]) + 3;
                    const int fittingX = int(plant->position[0]), fittingY = int(plant->position[1]);
                    const int towardWindow = map ? -2 : 3;
                    for (int step = 1; step <= 5; ++step) {
                        const int side = towardWindow * (std::min)(step, 3) / 3;
                        const int wx = fittingX + (turned ? side : -step);
                        const int wy = fittingY + (turned ? -step : side);
                        Zone *outside = m_world.zone(wx / BlocksPerZone, wy / BlocksPerZone);
                        if (!outside || m_world.getBlock(wx, wy, sill, outside).blockType() != BlockAir)
                            break;
                        if (step == 5) {
                            const float sky = float(m_world.cubeLight(wx, wy, sill, outside, 0));
                            plant->daylight += .62f * (std::max)(0.f, sky - plant->daylight);
                        }
                    }
                }
                plants.push_back(*plant);
            }
        }
    }
    m_world.leaveZones();

    // The slices' CPU meshes (2.2.17), built before the chunk's lock so the frame's ChunkScan never
    // waits for the copies.
    std::list<ChunkBuffer *> built;
    int vertexCount = 0;
    int baseZ = minZ;
    for (int i = 0; i < slices; i++) {
        if (!solidVertices[i].empty() || !waterVertices[i].empty()) {
            ChunkBuffer *buffer = new ChunkBuffer;
            buffer->stage(solidVertices[i], waterVertices[i], baseZ);
            built.push_back(buffer);
            vertexCount += buffer->vertexCount;
        }
        baseZ += 250;
    }
    // The chunk takes the new meshes under its lock; new meshes the frame has not taken yet are
    // deleted (after the lock).
    std::list<ChunkBuffer *> stale;
    EnterCriticalSection(&chunk->lock);
    chunk->nextMin=boundsMin;
    chunk->nextMax=boundsMax;
    chunk->newPlants.swap(plants);
    stale.swap(chunk->newChunkBuffers);
    chunk->newChunkBuffers.swap(built);
    chunk->vertexCount = vertexCount;
    chunk->position = plasma::Vector<2, int>(x, y);
    chunk->needsRemesh = false;
    chunk->depthTop = depthTop;
    chunk->depthSplit = depthSplit;
    chunk->meshedDeep = meshDeep;
    chunk->bandEye = eye;
    chunk->skyKey = skyKey;
    LeaveCriticalSection(&chunk->lock);
    for (ChunkBuffer *buffer : stale)
        delete buffer;
}

// Orders formulas by result level, then rarity, highest first. The key is (level * 6 + rarity) * 1000.
struct FormulaOrder {
    bool operator()(const Formula &a, const Formula &b) const
    {
        return (a.result.level * 6 + a.result.rarity) * 1000 > (b.result.level * 6 + b.result.rarity) * 1000;
    }
};

void GameController::updateFormulas()
{
    const bool inGuildWorld=m_connected || !m_world.getName().empty();
    // 2.2.6 (RecipeLore.h): Nova recipes are learnt from what the traveler holds; whatever this
    // refresh teaches is appended to the list, so the tail past this mark is new.
    const size_t knownBefore=m_player && m_player->m_playerData ? m_player->m_playerData->knownFormulas.size() : 0;
    if (inGuildWorld && m_player) {
        guild::teach(*m_player);
        if(m_world.m_livingGeography) {
            fieldcraft::learn(*m_player);
            sky::learnMeridian(*m_player);
        }
        // Handling either raw supply recalls the two ordinary trail patterns.
        bool hasSupply=false;
        for(const auto &tab:m_player->m_inventory.m_inventoryTabs)for(const auto &stack:tab)
            if(stack.quantity>0 && stack.item.category==ItemCategoryMaterial &&
               (stack.item.id==MaterialItemFiber || stack.item.id==MaterialItemLog))hasSupply=true;
        if(hasSupply)for(int id:{wollay::CampKit,wollay::ReedPipe}) {
            Item pattern;pattern.category=ItemCategorySpecial;pattern.id=static_cast<unsigned char>(id);
            pattern.material=ItemMaterialWood;
            if(!m_player->knowsFormula(pattern))m_player->m_playerData->knownFormulas.push_back(pattern);
        }
        // The glow paste bait: learnt from a shimmer cap in the bag, or from a pot of the paste
        // bought at a tackle stall (was known by everyone from the start).
        bool baitHint=false;
        for(const auto &tab:m_player->m_inventory.m_inventoryTabs)for(const auto &stack:tab)
            if(stack.quantity>0 && stack.item.category==ItemCategoryMaterial &&
               (stack.item.id==MaterialItemShimmerMushroom || stack.item.id==angling::GlowPaste))baitHint=true;
        Item bait; bait.category=ItemCategoryMaterial; bait.id=angling::GlowPaste;
        if (baitHint && !m_player->knowsFormula(bait)) m_player->m_playerData->knownFormulas.push_back(bait);
        // A returning traveler can also learn the recipe by examining a catch already owned.
        for (const auto &tab:m_player->m_inventory.m_inventoryTabs) for (const auto &stack:tab) {
            const int kind=angling::caughtSpecies(stack.item.id);
            if (stack.quantity<=0 || stack.item.category!=ItemCategoryMaterial || kind<0) continue;
            Item recipe; recipe.category=ItemCategoryConsumable;
            recipe.id=static_cast<unsigned char>(angling::FirstDish+kind);
            if (!m_player->knowsFormula(recipe)) m_player->m_playerData->knownFormulas.push_back(recipe);
        }
    }
    // Savanna Hash, Glowcap Broth, Vigor Tonic, Focus Draught and the Restored Artifact were known
    // by every character from the first refresh; each now waits for its key ingredient.
    if (m_player) {recipe_lore::learnHeld(*m_player);glade::teach(*m_player);}
    if (m_player && m_player->m_playerData) {
        // Holding the materials for a found pattern is enough, even before reading its scroll.
        for (const auto &tab : m_player->m_inventory.m_inventoryTabs) for (const auto &stack : tab) {
            if (stack.quantity <= 0 || stack.item.category != ItemCategoryFormula) continue;
            Item result = stack.item;
            result.category = result.formulaCategory;
            result.formulaCategory = ItemCategoryNone;
            if (result.level > m_player->m_entityData.level || m_player->knowsFormula(result) ||
                !result.fitsClass(m_player->m_entityData.classType)) continue;
            Formula f;
            if (m_world.findFormula(result, f) && wollay::batchesInBag(m_player->m_inventory, wollay::recipeForBook(f)) > 0)
                m_player->m_playerData->knownFormulas.push_back(result);
        }
    }
    if (m_player && m_player->m_playerData && m_player->m_playerData->knownFormulas.size() > knownBefore) {
        auto learnt=m_player->m_playerData->knownFormulas.begin();
        std::advance(learnt, knownBefore);
        // Learning is silent (2.2.9, the player: no speech over the traveler on a pickup); the new rows
        // are marked fresh, and the crafting window's highlight is the only cue.
        for (; learnt!=m_player->m_playerData->knownFormulas.end(); ++learnt)
            recipe_lore::markFresh(*learnt);
    }
    // The player's formulas sorted into the crafting window's tabs: weapons, armour, neck and ring
    // items, food, potions and materials.
    std::vector<Formula> weapons;
    std::vector<Formula> armor;
    std::vector<Formula> accessories;
    std::vector<Formula> food;
    std::vector<Formula> potions;
    std::vector<Formula> materials;
    for (std::list<Item>::iterator item = m_player->m_playerData->knownFormulas.begin();
         item != m_player->m_playerData->knownFormulas.end(); ++item) {
        if (!inGuildWorld && guild::crafted(*item)) continue;
        // 2.2.15: a specimen, trophy or mushroom pattern taught before 2.2.15 in another calling's
        // gear stays in the saved list but is not shown; its key part now teaches this calling's
        // kin of it (ClassKin.h).
        if (!item->fitsClass(m_player->m_entityData.classType) &&
            (fieldcraft::itemIndex(*item) >= fieldcraft::FirstPattern || guild::crafted(*item) ||
             mycology::itemIndex(*item) >= mycology::MaterialCount))
            continue;
        Formula formula;
        if (item->level > m_player->m_entityData.level) continue;
        if (m_world.findFormula(*item, formula)) {
            if (formula.result.level > m_player->m_entityData.level) continue;
            if (wollay::poultice(*item)) {
                materials.push_back(formula);
                continue;
            }
            switch (item->category) {
            case ItemCategoryWeapon:
                weapons.push_back(formula);
                break;
            case ItemCategoryChest:
            case ItemCategoryHands:
            case ItemCategoryFeet:
            case ItemCategoryShoulder:
                armor.push_back(formula);
                break;
            case ItemCategoryNeck:
            case ItemCategoryRing:
                accessories.push_back(formula);
                break;
            case ItemCategoryConsumable:
                switch (item->id) {
                case ConsumableManaPotion:
                case ConsumableVigorTonic:
                case ConsumableFocusDraught:
                case ConsumableLifePotion:
                case ConsumableCactusPotion:
                    potions.push_back(formula);
                    break;
                default:
                    food.push_back(formula);
                    break;
                }
                break;
            case ItemCategorySpecial:
                if(wollay::campTool(*item,wollay::CampKit) || wollay::campTool(*item,wollay::ReedPipe))
                    materials.push_back(formula);
                break;
            // 2.2.15: lights (the pitch candle, StarterKit.h, and the Glowcap Lantern, Mycology.h)
            // had no tab, so a known light recipe was never listed.
            case ItemCategoryPetFood:
                if(glade::find(*item)>=0)food.push_back(formula);
                break;
            case ItemCategoryHeadgear:
                if(glade::find(*item)>=0)armor.push_back(formula);
                break;
            case ItemCategoryLamp:
                materials.push_back(formula);
                break;
            case ItemCategoryMaterial:
                materials.push_back(formula);
                break;
            }
        }
    }
    std::sort(weapons.begin(), weapons.end(), FormulaOrder());
    std::sort(armor.begin(), armor.end(), FormulaOrder());
    std::sort(accessories.begin(), accessories.end(), FormulaOrder());
    std::sort(food.begin(), food.end(), FormulaOrder());
    std::sort(potions.begin(), potions.end(), FormulaOrder());
    std::sort(materials.begin(), materials.end(), FormulaOrder());
    updateFormulaTab(CraftingTabWeapons, weapons);
    updateFormulaTab(CraftingTabArmor, armor);
    updateFormulaTab(CraftingTabAmulets, accessories);
    updateFormulaTab(CraftingTabCooking, food);
    updateFormulaTab(CraftingTabAlchemy, potions);
    updateFormulaTab(CraftingTabMaterials, materials);
    m_craftingWidget->updateRows();
    m_craftingWidget->updateScrollButton();
}

void GameController::updateFormulaTab(int tab, const std::vector<Formula> &formulas)
{
    if ((int)m_craftingInventory.m_inventoryTabs.size() < tab + 1)
        m_craftingInventory.m_inventoryTabs.resize(tab + 1);
    m_craftingInventory.m_inventoryTabs[tab].clear();
    int index = 0;
    for (std::vector<Formula>::const_iterator formula = formulas.begin(); formula != formulas.end();
         ++formula, ++index) {
        const Formula recipe=wollay::recipeForBook(*formula);
        ItemStack stack;
        stack.item=recipe.result;
        stack.quantity=wollay::batchesInBag(m_player->m_inventory,recipe);
        m_craftingInventory.m_inventoryTabs[tab].push_back(stack);
        // The selected formula shows in the blueprint panel.
        if (tab == m_craftingWidget->m_selectedCell[0] && index == m_craftingWidget->m_selectedCell[1])
            m_blueprintPreview->m_formula = recipe;
    }
}

void GameController::updateStyle()
{
    plasma::Node *tab = m_gameScreen->findNode(L"tab");
    std::list<plasma::Node *> tabs;
    plasma::Node *tabNode;
    // The class's weapon and armour tabs (the rogue's case precedes the mage's:  case blocks
    // are in this order).
    switch (m_player->m_entityData.classType) {
    case ClassWarrior:
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = m_craftMeleeWeaponsIcon->id();
        tabs.push_back(tabNode);
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = m_craftHeavyArmorIcon->id();
        tabs.push_back(tabNode);
        break;
    case ClassRanger:
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = m_craftRangedWeaponsIcon->id();
        tabs.push_back(tabNode);
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = m_craftMediumArmorIcon->id();
        tabs.push_back(tabNode);
        break;
    case ClassRogue:
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = m_craftRogueWeaponsIcon->id();
        tabs.push_back(tabNode);
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = m_craftRogueArmorIcon->id();
        tabs.push_back(tabNode);
        break;
    case ClassRunekeeper:
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = m_craftMagicWeaponsIcon->id();
        tabs.push_back(tabNode);
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = m_craftMediumArmorIcon->id();
        tabs.push_back(tabNode);
        break;
    case ClassMage:
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = m_craftMagicWeaponsIcon->id();
        tabs.push_back(tabNode);
        tabNode = tab->clone(0);
        smoothMeshShape(tabNode->getShape())->m_texture = m_craftLightArmorIcon->id();
        tabs.push_back(tabNode);
        break;
    }
    // Every class's tabs.
    tabNode = tab->clone(0);
    smoothMeshShape(tabNode->getShape())->m_texture = m_craftAmuletsIcon->id();
    tabs.push_back(tabNode);
    tabNode = tab->clone(0);
    smoothMeshShape(tabNode->getShape())->m_texture = m_craftCookingIcon->id();
    tabs.push_back(tabNode);
    tabNode = tab->clone(0);
    smoothMeshShape(tabNode->getShape())->m_texture = m_craftAlchemyIcon->id();
    tabs.push_back(tabNode);
    tabNode = tab->clone(0);
    smoothMeshShape(tabNode->getShape())->m_texture = m_craftIngredientsIcon->id();
    tabs.push_back(tabNode);
    for (std::list<plasma::Node *>::iterator it = tabs.begin(); it != tabs.end(); ++it)
        smoothMeshShape((*it)->getShape())->updateDrawingTextures();
    m_craftingWidget->setTabNodes(tabs);
}

void GameController::updateVendor()
{
    Creature *seller = activeMerchant();
    if (!seller) {
        closeMerchant();
        return;
    }
    if (m_tradeWidget->m_tabIndex == VendorTabBuyback) {
        m_tradeInventory.m_inventoryTabs.resize(2);
        m_tradeInventory.m_inventoryTabs[VendorTabBuyback].clear();
        for (const auto &sale:m_player->m_playerData->recentSales.recent) {
            if (!sale.at(m_world.getSeed(),m_returnRealm,seller->m_id)) continue;
            ItemStack stack; stack.quantity=1; stack.item=sale.item;
            m_tradeInventory.m_inventoryTabs[VendorTabBuyback].push_back(stack);
        }
    } else {
        m_tradeInventory = seller->m_inventory;
        // Patch 712: the window always has its buy-back tab, so the tab can be opened (InventoryWidget's
        // selectHoveredTab dropped a click on a tab past the shelf's last one).
        if (m_tradeInventory.m_inventoryTabs.size() <= VendorTabBuyback) m_tradeInventory.m_inventoryTabs.resize(VendorTabBuyback + 1);
        if(seller->m_entityData.classType==ClassWeaponVendor)
            smith_stock::commonRack(m_tradeInventory);
        if(m_world.m_livingGeography && m_world.m_marketTerritories>=7)
            shopping::retailStock(m_tradeInventory);
        crownshop::display(*this,*seller);
        // Last: the forge rows keep a pointer into the finished shelf.
        smithy::display(*this,*seller);
        const auto &plot=seller->m_entityData.questZone;
        int resident=glade::kind(plot[2]);
        if(resident==glade::Miri || resident==glade::Sailor){
            m_tradeInventory.m_inventoryTabs[VendorTabStock].clear();
            auto stock=[&](int n){m_tradeInventory.add(glade::good(n),VendorTabStock);};
            if(resident==glade::Miri) {
                stock(glade::Pocket);stock(glade::night(m_world.getTime())?glade::Tart:glade::Soup);
                if(glade::restored(m_world,plot))
                    for(int n:{glade::Flour,glade::Jam,glade::Stew,glade::Biscuit})stock(n);
            } else {
                stock(glade::Rattle);stock(glade::Lure);stock(glade::Ration);
                const int curios[]={glade::Pane,glade::Tear,glade::Cage,glade::Pipe,glade::Chalk};
                stock(curios[glade::hash(m_world.m_day,plot[0],plot[1])%5]);
            }
        }
    }
    m_tradeWidget->updateRows();
    m_tradeWidget->updateScrollButton();
}

void GameController::updateWorldList()
// Rows of 600 x 220 pixels, 230 apart from y 50, at x 300 (as refreshCharacterList).
{
    m_selectWorldButton->setParent(0);
    m_worldMenuButton->setParent(0);
    m_deleteWorldButton->setParent(0);
    m_worldListScreen->destroyChildren();
    m_worldRows.clear();
    m_worldRowIndices.clear();
    m_worldRowsByIndex.clear();
    int row = 0;
    for (int i = 0; i < (int)m_worlds.size() + 1; ++i) {
        WorldInfo *world = 0;
        if (i < (int)m_worlds.size()) {
            world = m_worlds[i];
            bool online = world->m_name.size() >= 7 && world->m_name.substr(0, 7) == "online_";
            if (m_showMultiplayerWorlds != online)
                continue;
        }
        plasma::Node *node = m_blackWidget->instance(m_worldListScreen);
        node->setTransformation(node->transformation()->clone());
        node->setDisplay(node->display()->clone());
        node->widget()->resizeTo(600.0f, 220.0f, true);
        plasma::Node *previewNode = m_engine->createNode(0, 0, 0, 0);
        WorldPreviewWidget *preview = new WorldPreviewWidget(m_engine, previewNode, this);
        preview->m_worldInfo = world;
        node->moveIntoWidget(m_blackWidget->getName(), preview, true);
        node->widget()->moveTo(300.0f, (float)(50 + row * 230), true);
        m_worldRows.push_back(node);
        m_worldRowIndices[node] = i;
        m_worldRowsByIndex[i] = node;
        ++row;
    }
    m_worldListScreen->initializeWidgets();
    m_selectWorldButton->setParent(m_worldListScreen);
    m_worldMenuButton->setParent(m_worldListScreen);
    m_deleteWorldButton->setParent(m_worldListScreen);
}

void GameController::useItem(ItemStack *stack)
{
    if (nova::useItem(this,stack)) return;
    if (stack->item.category == ItemCategoryConsumable && m_player->m_entityData.stunTime <= 0) {
        if (stack->item.id == ConsumableBomb) {
            Interaction interaction;
            interaction.type = InteractionUseConsumable;
            interaction.item = stack->item;
            m_player->m_interactions.push_back(interaction);
        } else {
            m_player->m_entityData.actionItem = stack->item;
            if (remedies::index(stack->item)>=0)
                m_player->m_entityData.currentAbility = AbilityDrink;
            else
                m_player->m_entityData.currentAbility = AbilityEat;
            m_player->m_entityData.timeSinceAbility = 0;
            m_player->m_entityData.rollTime = 0;
        }
        --stack->quantity;
        if (stack->quantity <= 0) {
            stack->item.id = 0;
            stack->item.category = ItemCategoryNone;
            stack->quantity = 0;
        }
    }
}

// Writes an item's description at (x, y), line by line: the name (when showName is set) in the
// item's text colour, the level line (gear: the level it asks, in the level colours against the
// player's), the classes that can use it or "Already known" for a known formula (when
// showClasses is set), a pet's experience and whether it can be ridden, then the statistics
// (damage, HP, armour, resistance, tempo and critical chance as percentages, regeneration) and a
// potion's healing. The last flag is not read.
void GameController::writeItemInfo(
    Item *item, int x, int y, float scale, int width, bool showName, bool showClasses,
    // The tooltip's typography is , in pixels times scale: the text sizes and stroke radii
    // passed to renderText, the line advances, the colours RGBA (0..1). A statistic shows from 0.1
    // (tempo and the percentages from 0.001); a pet's experience is 1000 times its level bonus plus
    // 50.
    bool unusedFlag)
{
    plasma::Vector<2, float> position((float)x, (float)y);
    std::wstringstream text;
    plasma::Vector<4, float> nameColor = item->textColor();
    text.str(L"");
    if (item->category == ItemCategoryPetFood)
        text << "Pet food: ";
    text << m_world.createItemName(*item);
    if (showName) {
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 3.0f, position[0], position[1], scale * 10.0f, 3.0f,
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_WRAP), (float)width, true);
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 3.0f, position[0], position[1], scale * 10.0f, 0.0f,
            nameColor.m_elements, plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_WRAP), (float)width, true);
    }
    text.str(L"");
    position[1] += scale * 30.0f;

    // The level of a pet, the level gear asks (patch 752: in the level colours) or another levelled
    // thing has, the count of the rest.
    plasma::Vector<4, float> color(1.0f, 1.0f, 1.0f, 1.0f);
    if (item->scalesWithLevel()) {
        if (item->category == ItemCategoryPet)
            text << "LVL " << item->level;
        else
            text << gear_level::line(*item);
        const auto tone = gear_level::tone(*item, *m_player);
        color = plasma::Vector<4, float>(tone.r, tone.g, tone.b, 1.0f);
    } else if (item->level > 1) {
        text << (int)item->level << " X";
    }
    // Nova's things carry a line of plain description (what the thing is, never what to do
    // with it), drawn last in the tooltip's white face; see the end of this function.
    std::wstring hookLore;
    std::wstring cookingNote;
    const wchar_t *lore = loot::hint(*item);
    if (wollay::restoredArtifact(*item))
        lore = L"An old clasped case. Something shifts inside when it is tilted.";
    // 2.2.17 (the player: "Oh I got leftovers. There needs to be identifiers in the town."): Alpha's Leftovers
    // (World.cpp: one creature in twenty past white rarity drops them) are a find still to be identified;
    // a town's identifier (settlement::Identifier, ClassAnalyzer) opens them into gear of their level and
    // rarity, or (shift) a great beast's into spirit cubes.
    if (item->category == ItemCategoryLeftovers) {
        static const wchar_t *const spirit[] = {L"fire", L"shadow", L"frost", L"wind"};
        const int element = int(item->material) - ItemMaterialFireSpirit;
        static std::wstring found;
        found = element >= 0 && element < 4 ?
            std::wstring(L"What a great beast could not digest. Something inside hums with ") + spirit[element] +
                L". Identifiers in town open such finds for a fee." :
            L"What a beast could not digest. Something solid is still inside. Identifiers in town open such finds for a fee.";
        lore = found.c_str();
    }
    if (item->category==ItemCategorySpecial) {
        if (item->id==angling::ReedRod) lore=L"A light rod of split cane with a long, fine line.";
        else if (item->id==SpecialItemHangGlider) lore=L"Waxed canvas stretched over a light wooden frame.";
        else if (item->id==SpecialItemBoat) lore=L"A small wooden boat, light enough to carry on one shoulder.";
        else if (item->id==wollay::ReedPipe) lore=L"A cut reed with five worn finger holes. Miners play a note before trusting an unfamiliar stair.";
        else if (item->id==lifeway::LuteItem) lore=L"A round-backed lute with gut strings. Plays best where there are people to hear it.";
        else if (item->id==lifeway::DrumItem) lore=L"A goatskin hand drum, tight as a held breath. Keeps time for a whole square.";
        else if (item->id==wollay::CampKit) lore=L"A bedroll, a tarp and a flint, tied up with cord.";
        else if (item->id==journey::Hook) {
            const auto key=controls::label(controls::binding("tool"));
            const auto jump=controls::label(controls::binding("jump"));
            hookLore=L"Tap "+std::wstring(key.begin(),key.end())+L" to hook or detach. Steer to swing. Hold "+
                     std::wstring(jump.begin(),jump.end())+L" to reel in.";
            lore=hookLore.c_str();
        }
        else if (item->id==journey::Wing) lore=L"A folding wing of stretched hide on a light frame.";
        else if (item->id==legacy::OathItem) lore=L"A folded oath, sealed with a traveler's mark.";
    }
    if (item->category==ItemCategoryMaterial && angling::caughtSpecies(item->id)>=0) {
        const int kind=angling::caughtSpecies(item->id);
        text << item->modifier << L" cm";
        const int record=m_player && m_player->m_playerData?m_player->m_playerData->bestFish[kind]:0;
        if(record)text << (record==int(item->modifier)?L"  |  Personal best":L"  |  Personal best "+std::to_wstring(record)+L" cm");
        cookingNote=L"Camp kettle: "+std::wstring(angling::dishName(kind))+L".";
        lore=cookingNote.c_str();
    }
    if (item->category==ItemCategoryMaterial && item->id==angling::GlowPaste)
        lore = L"A little pot of pale paste that glows softly in the dark.";
    // 2.2.39: a pet's bond, in one plain line: how close it is, and what it remembers of the road.
    static std::wstring petBond;
    if (item->category==ItemCategoryPet) {
        petBond=wollay::bondLore(*item);
        if (!petBond.empty()) lore=petBond.c_str();
    }
    if (wollay::blossomTea(*item))
        lore = L"Pale tea steeped from orchard blossom, sweet and calming.";
    else if (wollay::campTea(*item)) {
        static const wchar_t *const teas[] = {L"A bitter, earthy tea of woodland ginseng.",
            L"A bright, cooling tea of savanna mint.", L"A peppery tea of emberroot that warms the chest.",
            L"A fragrant tea of marsh blossom, faintly floral."};
        lore = teas[(item->id - wollay::FirstTea) % wollay::TeaCount];
    }
    if (item->flags & (1 << ItemFlagAdapted))
        text << L" (adapted)";
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 2.0f, position[0], position[1], scale * 9.0f, 3.0f, color.m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_WRAP), (float)width, true);
    m_engine->getFontEngine()->renderText(
        L"resource1.dat", text.str(), 0.0f, 2.0f, position[0], position[1], scale * 9.0f, 0.0f, color.m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
        plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, (1 << plasma::TEXT_WRAP), (float)width, true);

    if (showClasses) {
        text.str(L"");
        position[1] += scale * 14.0f;
        if (!item->fitsClass(m_player->m_entityData.classType)) {
            text.str(L"");
            if (item->fitsClass(ClassWarrior))
                text << L"Warrior ";
            if (item->fitsClass(ClassRanger))
                text << L"Ranger ";
            if (item->fitsClass(ClassMage))
                text << L"Mage ";
            // 2.2.11: the runekeeper is no longer a class a traveler can choose; it is not named.
            if (item->fitsClass(ClassRogue))
                text << L"Rogue ";
            m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 2.0f, position[0], position[1],
                                                  scale * 9.0f, 3.0f,
                                                  plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                                  plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                                  plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                                  (1 << plasma::TEXT_WRAP), (float)width, true);
            m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 2.0f, position[0], position[1],
                                                  scale * 9.0f, 0.0f,
                                                  plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                                  plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                                  plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                                  (1 << plasma::TEXT_WRAP), (float)width, true);
        } else if (item->category == ItemCategoryFormula) {
            // A formula's result: the item with the formula's category.
            Item result = *item;
            result.category = result.formulaCategory;
            result.formulaCategory = ItemCategoryNone;
            if (m_player->knowsFormula(result)) {
                position[1] += scale * 27.0f;
                std::wstring known(L"Already known");
                m_engine->getFontEngine()->renderText(L"resource1.dat", known, 0.0f, 2.0f, position[0], position[1],
                                                      scale * 9.0f, 3.0f,
                                                      plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                                      plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                                      plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                                      (1 << plasma::TEXT_WRAP), (float)width, true);
                m_engine->getFontEngine()->renderText(L"resource1.dat", known, 0.0f, 2.0f, position[0], position[1],
                                                      scale * 9.0f, 0.0f,
                                                      plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                                      plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                                      plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                                      (1 << plasma::TEXT_WRAP), (float)width, true);
            }
        }
    }
    text.str(L"");
    position[1] += scale * 16.0f;

    // A pet's experience towards its next level, and whether it can be ridden.
    if (item->category == ItemCategoryPet) {
        int experience = (int)(levelBonus(item->level) * 1000.0f + 50.0f);
        text.str(L"");
        text << L"XP " << item->modifier << "/" << experience;
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 2.0f,
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 0.0f,
            plasma::Vector<4, float>(0.5f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        position[1] += scale * 14.0f;
        if (isPet(item->id)) {
            text.str(L"");
            text << L"Ridable";
            m_engine->getFontEngine()->renderText(
                L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 2.0f,
                plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
            m_engine->getFontEngine()->renderText(
                L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 0.0f,
                plasma::Vector<4, float>(0.75f, 0.5f, 1.0f, 1.0f).m_elements,
                plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
            position[1] += scale * 14.0f;
        }
    }
    // A weapon's damage.
    if (item->category == ItemCategoryWeapon) {
        text.str(L"");
        text << "DMG " << roundTenth(item->weaponDamage());
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 2.0f,
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 0.0f,
            plasma::Vector<4, float>(0.75f, 0.5f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        position[1] += scale * 14.0f;
    }
    // Health.
    if (item->hp() >= 0.1f) {
        text.str(L"");
        text << "HP " << roundTenth(item->hp());
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 2.0f,
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 0.0f,
            plasma::Vector<4, float>(0.75f, 0.5f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        position[1] += scale * 14.0f;
    }
    // Armour.
    if (item->armor() >= 0.1f) {
        text.str(L"");
        text << "ARMOR " << roundTenth(item->armor());
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 2.0f,
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 0.0f,
            plasma::Vector<4, float>(0.75f, 0.5f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        position[1] += scale * 16.0f;
    }
    // Resistance.
    if (item->resistance() >= 0.1f) {
        text.str(L"");
        text << "RESI " << roundTenth(item->resistance());
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 2.0f,
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 0.0f,
            plasma::Vector<4, float>(0.75f, 0.5f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        position[1] += scale * 16.0f;
    }
    // Tempo, as a percentage.
    if (item->tempo() >= 0.001f) {
        text.str(L"");
        text << "TEMPO " << roundTenth(item->tempo() * 100.0f) << "%";
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 2.0f,
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 0.0f,
            plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        position[1] += scale * 16.0f;
    }
    // Critical chance, as a percentage.
    if (item->critical() >= 0.001f) {
        text.str(L"");
        text << "CRIT " << roundTenth(item->critical() * 100.0f) << "%";
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 2.0f,
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 0.0f,
            plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        position[1] += scale * 16.0f;
    }
    // Regeneration.
    if (item->regeneration() >= 0.1f) {
        text.str(L"");
        text << "REG " << roundTenth(item->regeneration());
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 2.0f,
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 0.0f,
            plasma::Vector<4, float>(0.0f, 1.0f, 1.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        position[1] += scale * 16.0f;
    }
    // Nova's tooltip lines use Alpha's two passes: a black rim (stroke 2) first, then the
    // fill with no stroke. One pass with a stroke paints the rim over the letters, which
    // left these lines solid black. Wrapped lines advance by their measured height.
    auto ink=[&](const std::wstring &words,float size,const plasma::Vector<4,float> &fill) {
        const plasma::Vector<4,float> rim(0,0,0,1),clear(0,0,0,0);
        auto *fonts=m_engine->getFontEngine();
        fonts->renderText(L"resource1.dat",words,0,2,position[0],position[1],scale*size,2,fill.m_elements,
                          rim.m_elements,clear.m_elements,1<<plasma::TEXT_WRAP,float(width),true);
        fonts->renderText(L"resource1.dat",words,0,2,position[0],position[1],scale*size,0,fill.m_elements,
                          clear.m_elements,clear.m_elements,1<<plasma::TEXT_WRAP,float(width),true);
        float high=scale*size;
        if(plasma::ScalableFont *face=fonts->getFont(L"resource1.dat")) {
            plasma::Matrix<float> flat;flat.identity();
            plasma::Vector<2,float> low,top;
            face->measure(words,flat,scale*size,0.f,0.f,2.f,float(width),low,top,1<<plasma::TEXT_WRAP,true,-1,false);
            high=(std::max)(high,top[1]-low[1]);
        }
        position[1]+=high+scale*4.f;
    };
    const int dose=remedies::index(*item);
    if(dose>=0) {
        const auto &recipe=remedies::doses[dose];
        auto detail=[&](const std::wstring &words){ink(words,8.f,plasma::Vector<4,float>(.78f,.90f,.83f,1));};
        if(recipe.mp || recipe.stamina) {
            std::wstring resources;
            if(recipe.mp)resources=L"MP +"+std::to_wstring(recipe.mp)+L"%";
            if(recipe.stamina)resources+=(resources.empty()?L"":L"   ")+std::wstring(L"Stamina +")+std::to_wstring(recipe.stamina)+L"%";
            detail(resources);
        }
        if(dose==remedies::SporeAntidote) {
            // Patch 748: the Mushroom Woods' antidote is an Antidote in full (TravelRemedies.inl).
            detail(elixir::sorts[elixir::Antidote].effect);
            detail(elixir::sorts[elixir::Antidote].second);
            detail(elixir::lasts(elixir::Antidote));
        } else if(recipe.effects) {
            for(unsigned bit=1;bit<=remedies::Recovery;bit<<=1)
                if(recipe.effects&bit) detail(remedies::benefit(bit));
            detail(L"Lasts "+std::to_wstring(recipe.seconds)+L"s");
        }
        // Patch 748: a brewed potion says what it does and for how long (ElixirItems.h).
        if(const int potion=elixir::kind(*item);potion>=0) {
            detail(elixir::sorts[potion].effect);
            if(elixir::sorts[potion].second)detail(elixir::sorts[potion].second);
            detail(elixir::lasts(potion));
        }
    }
    // 2.2.223: a cooking pot's dish lists what it does (CookingPot.h): effects green, a downside amber.
    {
        cooking::Dish dish;
        if(cooking::unpack(*item,dish)) {
            for(int k=0;k<2;++k) if(dish.effect[k]) ink(cooking::effectLine(dish.effect[k],dish.potency[k]),8.f,plasma::Vector<4,float>(.78f,.90f,.83f,1));
            if(dish.downside) ink(cooking::downsideLine(dish.downside,dish.severity),8.f,plasma::Vector<4,float>(1.f,.70f,.40f,1));
            if(dish.effect[0] || dish.downside) ink(L"Lasts "+cooking::durationText(dish.duration),8.f,plasma::Vector<4,float>(.78f,.90f,.83f,1));
            if(dish.perfect) ink(L"Cooked to perfection",8.f,plasma::Vector<4,float>(1.f,.86f,.42f,1));
        }
    }
    // A smith's forge row or a tempered lamp (gear uses the equipment panel).
    for(const auto &words:smithy::lines(*this,*item)) ink(words,8.f,plasma::Vector<4,float>(1.f,.78f,.45f,1));
    // 2.2.222: a bomb's strength against ore is its rarity (MiningStrike.h).
    if(mining::bomb(*item)) ink(mining::bombReach(*item),8.f,plasma::Vector<4,float>(.82f,.84f,.88f,1));
    // A potion's healing.
    if (item->category == ItemCategoryConsumable && item->effectValue() >= 0.1f) {
        text.str(L"");
        text << "HP +" << int(remedies::healing(*item,m_player?m_player->m_entityData.level:item->level));
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 2.0f,
            plasma::Vector<4, float>(0.25f, 1.0f, 0.25f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        m_engine->getFontEngine()->renderText(
            L"resource1.dat", text.str(), 0.0f, 0.0f, position[0], position[1], scale * 10.0f, 0.0f,
            plasma::Vector<4, float>(0.25f, 1.0f, 0.25f, 1.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
            plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, plasma::TEXT_FLAGS_NONE, -1.0f, true);
        position[1] += scale * 14.0f;
    }
    // The description, in the white of Alpha's tooltip text, a little apart from the numbers.
    if (lore && *lore) {
        position[1] += scale * 4.0f;
        ink(lore, 8.f, plasma::Vector<4, float>(1.f, 1.f, 1.f, 1.f));
    }
}

// Lays the screens out again for the window size (m_windowWidth and m_windowHeight hold the new
// size already): nodes placed by their translation (less their pivot where the code subtracts it)
// and widgets moved, mostly centred or kept at an edge 20 pixels in; the inventory's neighbours
// are placed beside it. Then the pointer is moved to the window's centre.
void GameController::resize(int width, int height)
// The offsets are pixels.
{
    if (m_dialogNode) {
        m_dialogNode->transformation()->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth / 2) - m_dialogWidget->viewWidth() * 0.5f, 300.0f);
        m_dialogNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    if (m_questTag) {
        m_questTag->transformation()->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight - 300)) -
            m_questTag->transformation()->m_pivot.value();
        m_questTag->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    if (m_smallQuestTag) {
        m_smallQuestTag->transformation()->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth - 200), 400.0f) -
            m_smallQuestTag->transformation()->m_pivot.value();
        m_smallQuestTag->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    if (m_cubeWorldLogo) {
        m_cubeWorldLogo->transformation()->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight / 2)) -
            m_cubeWorldLogo->transformation()->m_pivot.value();
        m_cubeWorldLogo->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    plasma::Widget *widget = m_startMenuNode->widget();
    widget->moveTo(((float)m_windowWidth - widget->viewWidth()) * 0.5f, (float)(m_windowHeight / 2 + 50), true);
    if (m_picromaLogo) {
        m_picromaLogo->transformation()->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth - 20), (float)(m_windowHeight - 20)) -
            m_picromaLogo->transformation()->m_pivot.value();
        m_picromaLogo->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    m_comboPoints->transformation()->m_translation =
        plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight - 190)) -
        m_comboPoints->transformation()->m_pivot.value();
    m_comboPoints->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);

    m_waitNode->transformation()->m_translation =
        plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight / 2));
    m_waitNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_nameError->transformation()->m_translation =
        plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight - 200));
    m_nameError->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_connectionErrorNode->transformation()->m_translation =
        plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight / 2 + 100));
    m_connectionErrorNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);

    // The character screens.
    m_characterNameNode->transformation()->m_translation =
        plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight - 50));
    m_characterNameNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    widget = m_createCharacterButton->widget();
    widget->moveTo((float)(m_windowWidth - 20) - widget->viewWidth(),
                   (float)(m_windowHeight - 20) - widget->getViewHeight(), true);
    if (m_mortalJourneyButton && m_mortalJourneyNote) { // 2.2.39: above Create Character
        const float below = widget->getViewHeight() + 30.0f;
        widget = m_mortalJourneyButton->widget();
        widget->moveTo((float)(m_windowWidth - 20) - widget->viewWidth(),
                       (float)m_windowHeight - below - widget->getViewHeight(), true);
        auto *pose = m_mortalJourneyNote->transformation();
        pose->m_translation = plasma::Vector<2, float>((float)(m_windowWidth - 20) - widget->viewWidth() * 0.5f,
                                                       (float)m_windowHeight - below - widget->getViewHeight() - 34.0f);
        pose->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    widget = m_characterStylePanel->widget();
    widget->moveTo(20.0f, (float)(m_windowHeight - 20) - widget->getViewHeight(), true);
    widget = m_optionsPanel->widget();
    widget->moveTo(((float)m_windowWidth - widget->viewWidth()) * 0.5f,
                   ((float)m_windowHeight - widget->getViewHeight()) * 0.5f, true);
    widget = m_systemPanel->widget();
    widget->moveTo(((float)m_windowWidth - widget->viewWidth()) * 0.5f,
                   ((float)m_windowHeight - widget->getViewHeight()) * 0.5f, true);

    // The world screens.
    m_backButton->widget()->moveTo(20.0f, 20.0f, true);
    widget = m_worldListButton->widget();
    widget->moveTo((float)m_windowWidth - widget->viewWidth() - 20.0f, 20.0f, true);
    m_serverAddressNode->transformation()->m_translation =
        plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight / 2 - 100));
    m_serverAddressNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    widget = m_connectScreenButton->widget();
    widget->moveTo((float)m_windowWidth - widget->viewWidth() - 20.0f,
                   (float)m_windowHeight - widget->getViewHeight() - 20.0f, true);
    widget = m_hostButton->widget();
    widget->moveTo((float)m_windowWidth - widget->viewWidth() - 20.0f,
                   (float)m_windowHeight - 2.0f * widget->getViewHeight() - 30.0f, true);
    widget = m_connectButton->widget();
    widget->moveTo(((float)m_windowWidth - widget->viewWidth()) * 0.5f,
                   ((float)m_windowHeight - widget->getViewHeight()) * 0.5f, true);
    m_worldNameNode->transformation()->m_translation =
        plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight - 50));
    m_worldNameNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_worldSeedNode->transformation()->m_translation =
        plasma::Vector<2, float>((float)(m_windowWidth / 2), (float)(m_windowHeight - 100));
    m_worldSeedNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    widget = m_createWorldButton->widget();
    widget->moveTo((float)(m_windowWidth - 20) - widget->viewWidth(),
                   (float)(m_windowHeight - 20) - widget->getViewHeight(), true);
    layOutWorldDifficulty();
    for (std::vector<plasma::Node *>::iterator it = m_characterRows.begin(); it != m_characterRows.end(); ++it) {
        widget = (*it)->widget();
        widget->moveTo((float)(m_windowWidth / 2) - widget->viewWidth() * 0.5f, widget->viewY(), true);
    }

    // The game screen: the ability buttons 48 pixels apart and the menu buttons 60 apart, centred.
    for (int i = 0; i < (int)m_abilityButtons.size(); i++) {
        plasma::Transformation *transformation = m_abilityButtons[i]->transformation();
        const int slot = i == AbilityBarQuickItem ? 0 : i + 1;
        transformation->m_translation =
            plasma::Vector<2, float>((float)(m_windowWidth / 2 + (slot * 2 - int(m_abilityButtons.size())) * 23 + 6),
                                     (float)(m_windowHeight - 50)) -
            transformation->m_pivot.value();
        transformation->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    // 2.2.12: the shown buttons, 60 apart and centred (NovaMenuBar.h; also kept each frame).
    menu_bar::place(*this);
    if (m_inventoryNode) {
        widget = m_inventoryNode->widget();
        widget->moveTo((float)(m_windowWidth - 20) - widget->viewWidth(),
                       (float)m_windowHeight - widget->getViewHeight() - 220.0f, false);
    }
    if (m_landNameNode) {
        m_landNameNode->transformation()->m_translation = plasma::Vector<2, float>((float)(m_windowWidth / 2), 230.0f) -
                                                          m_landNameNode->transformation()->m_pivot.value();
        m_landNameNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    m_chatWidget->moveTo(20.0f, (float)(m_windowHeight - 220), true);
    if (m_voxelPanel) {
        m_voxelPanel->transformation()->m_translation =
            plasma::Vector<2, float>((float)(m_engine->viewportWidth() / 2 - 340),
                                     (float)(m_engine->viewportHeight() / 2 - 250)) -
            m_voxelPanel->transformation()->m_pivot.value();
        m_voxelPanel->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    if (m_objectiveNode) {
        m_objectiveNode->transformation()->m_translation = plasma::Vector<2, float>(20.0f, 170.0f);
        m_objectiveNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    if (m_statisticsNode) {
        m_statisticsNode->transformation()->m_translation = plasma::Vector<2, float>(20.0f, 470.0f);
        m_statisticsNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    }
    // The menu spread (NovaMenuLayout.h): the bag, the character sheet with its equipment slots,
    // and the vendor, crafting, skill, identifier, adapter and voxel pages beside the bag.
    menus::arrange(*this, true);
    const float guideScale=controls::guideScale(m_windowWidth,m_windowHeight);
    auto &guide=m_helpNode->transformation()->m_deformation.value();
    guide.identity();
    guide.scale(guideScale,guideScale,1.f);
    m_helpNode->transformation()->m_translation=plasma::Vector<2,float>(m_windowWidth*.5f-430.f*guideScale,10.f+40.f*guideScale);
    m_helpNode->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    m_engine->movePointer((float)(width / 2), (float)(height / 2));
}

// The skill's text: skills 6 to 8 describe the class's ability (by the specialization chosen on
// the skill screen), the others the skill itself; then its effects at the current level (if any)
// and at the next level.
void GameController::writeSkillInfo(int skill, int level, int x, int y, float scale, int width)
// The text's typography, in pixels: the first dialog 12 high, the others 10; a wrapped line
// advances 4 more than the size, a dialog 18; words are spaced by the size, punctuation by 3, and
// a slash or an opening bracket pulls the next word 9 closer; the stroke radius is 3.
{
    plasma::ScalableFont *font = m_engine->getFontEngine()->getFont(L"resource1.dat");
    if (!font)
        return;
    std::vector<Dialog> dialogs;
    Speech::Context context;
    std::wstring key;
    switch (skill) {
    case SkillClassAbilityFirst:
        switch (m_player->m_entityData.classType) {
        case ClassWarrior:
            key = m_world.abilityKey(AbilitySmash);
            break;
        case ClassRanger:
            key = m_world.abilityKey(AbilityRangerKick);
            break;
        case ClassMage:
            if (m_skillWidget->m_specialization == SpecializationWater)
                key = m_world.abilityKey(AbilityHealingStream);
            else
                key = m_world.abilityKey(AbilityFireExplosion);
            break;
        case ClassRogue:
            key = m_world.abilityKey(AbilityIntercept);
            break;
        }
        break;
    case SkillClassAbilitySecond:
        switch (m_player->m_entityData.classType) {
        case ClassWarrior:
            key = m_world.abilityKey(AbilityCyclone);
            break;
        case ClassRanger:
            key = m_world.abilityKey(AbilityRetreat);
            break;
        case ClassMage:
            key = m_world.abilityKey(AbilityManaShield);
            break;
        case ClassRogue:
            key = m_world.abilityKey(AbilitySneak);
            break;
        }
        break;
    case SkillClassAbilityThird:
        switch (m_player->m_entityData.classType) {
        case ClassWarrior:
            if (m_skillWidget->m_specialization == SpecializationBerserker)
                key = m_world.abilityKey(AbilityWarFrenzy);
            else
                key = m_world.abilityKey(AbilityBulwark);
            break;
        case ClassRanger:
            if (m_skillWidget->m_specialization == SpecializationScout)
                key = m_world.abilityKey(AbilitySwiftness);
            else
                key = m_world.abilityKey(AbilityAim);
            break;
        case ClassMage:
            key = m_world.abilityKey(AbilityTeleport);
            break;
        case ClassRogue:
            if (m_skillWidget->m_specialization == SpecializationNinja)
                key = m_world.abilityKey(AbilityShuriken);
            else
                key = m_world.abilityKey(AbilityCamouflage);
            break;
        }
        break;
    default:
        key = m_world.skillKey(skill);
        break;
    }
    if (m_player->m_entityData.classType == ClassRunekeeper &&
        skill >= SkillClassAbilityFirst && skill <= SkillClassAbilityThird)
        key = m_world.abilityKey(runekeeperSkill(skill, m_skillWidget->m_specialization));
    getSkillDetails(skill, level, &context);
    m_world.m_speech.generateDialogs(std::wstring(L"description:") + key, &context, dialogs);
    if (level > 0) {
        m_world.m_speech.generateDialogs(L"skill:level", &context, dialogs);
        m_world.m_speech.generateDialogs(std::wstring(L"details:") + key, &context, dialogs);
    }
    getSkillDetails(skill, level + 1, &context);
    m_world.m_speech.generateDialogs(L"skill:nextlevel", &context, dialogs);
    m_world.m_speech.generateDialogs(std::wstring(L"details:") + key, &context, dialogs);

    if (skill == SkillClassAbilityFourth) {
        int art = fourthArt(m_player->m_entityData.classType, m_skillWidget->m_specialization);
        dialogs.clear();
        Dialog title;
        const auto ink = plasma::Vector<4,float>(0.4f, 0.86f, 1.0f, 1.0f);
        const int school=schools::school(m_player->m_entityData.classType,m_skillWidget->m_specialization);
        if(school<0)return;
        title.write(schools::lessons[school].name, ink);
        dialogs.push_back(title);
        const wchar_t *words=schools::lessons[school].description;
        std::wistringstream stream(words);
        std::wstring word;
        Dialog detail;
        while (stream >> word) detail.write(word, plasma::Vector<4,float>(1,1,1,1));
        dialogs.push_back(detail);
        if(m_skillWidget->m_skillLevels[SkillClassAbilitySecond]<5) {
            Dialog before;
            std::wistringstream how(L"Learn five ranks in the second combat skill to open this branch. Gain two points per new level or one per four mana cubes.");
            while(how>>word)before.write(word,ink);
            dialogs.push_back(before);
        }
        if(m_world.m_livingGeography && m_player->m_playerData &&
           m_player->m_entityData.level>=m_player->m_playerData->explorationCap()) {
            Dialog route;
            std::wistringstream tip(L"Your present lands are known. Walk deep into a new region to raise this limit by four.");
            while(tip>>word)route.write(word,ink);
            dialogs.push_back(route);
        }
        Dialog cooldown;
        cooldown.write(L"Cooldown " + std::to_wstring(m_player->cooldown(art, std::max(1,level)) / 1000) + L"s", ink);
        dialogs.push_back(cooldown);
    }
    int size = 12;
    for (std::vector<Dialog>::iterator dialog = dialogs.begin(); dialog != dialogs.end(); ++dialog) {
        int lineX = x;
        bool noSpace = true;
        spoken_tongue::inPlayersLanguage(*dialog);
        for (std::list<Dialog::Phrase>::iterator phrase = dialog->phrases.begin(); phrase != dialog->phrases.end();
             ++phrase) {
            if (phrase->glued) noSpace = true;
            plasma::Matrix<float> matrix;
            m_engine->getModelViewMatrix(matrix);
            plasma::Vector<2, float> minimum;
            plasma::Vector<2, float> maximum;
            font->measure(phrase->text, matrix, (float)size, 0.0f, 0.0f, 0.0f, 0.0f, minimum, maximum, 0, true, -1,
                          false);
            int wordWidth = (int)(maximum[0] - minimum[0]);
            // Punctuation follows the previous word closely and never wraps.
            bool punctuation = phrase->text == L"." || phrase->text == L"-" || phrase->text == L"," ||
                               phrase->text == L";" || phrase->text == L"!" || phrase->text == L"?" ||
                               phrase->text == L":" || phrase->text == L"/" || phrase->text == L")";
            if (!noSpace) {
                if (punctuation)
                    lineX += 3;
                else
                    lineX += size;
            }
            noSpace = phrase->text == L"-";
            if (!punctuation && lineX + wordWidth > x + width) {
                lineX = x;
                y += 4 + size;
            }
            font->renderText(phrase->text, (float)lineX, (float)y, (float)size, 3.0f, 0.0f, 0.0f, 0.0f,
                             plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                             plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                             plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, 0, true);
            font->renderText(phrase->text, (float)lineX, (float)y, (float)size, 0.0f, 0.0f, 0.0f, 0.0f,
                             phrase->color.m_elements, plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                             plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, 0, true);
            lineX += wordWidth;
            // A slash or an opening bracket pulls the next word closer.
            if (phrase->text == L"/" || phrase->text == L"(")
                lineX -= 9;
        }
        y += 18;
        size = 10;
    }
}

void GameController::writeSpecializationInfo(int classType, int specialization, int x, int y,
                                             // The typography is writeSkillInfo's.
                                             float scale, int width)
{
    plasma::ScalableFont *font = m_engine->getFontEngine()->getFont(L"resource1.dat");
    if (!font)
        return;
    std::vector<Dialog> dialogs;
    Speech::Context context;
    switch (classType) {
    case ClassRunekeeper: {
        const bool seer = specialization == SpecializationSeer;
        Dialog title;
        title.write(seer ? L"Seer" : L"Warden", plasma::Vector<4,float>(0.5f, 0.9f, 1.0f, 1.0f));
        dialogs.push_back(title);
        std::wistringstream words(seer
            ? L"Focus water through your staff. Every third damaging hit inspires your most wounded nearby ally. Runes recharge in six seconds."
            : L"Every third damaging hit grants a ward worth one tenth of your health. Runes recharge in six seconds. Train at the mage hall.");
        Dialog detail;
        std::wstring word;
        while (words >> word) detail.write(word, plasma::Vector<4,float>(1, 1, 1, 1));
        dialogs.push_back(detail);
        break;
    }
    case ClassWarrior:
        switch (specialization) {
        case SpecializationBerserker:
            m_world.m_speech.generateDialogs(L"specialization:warrior:berserker", &context, dialogs);
            break;
        case SpecializationGuardian:
            m_world.m_speech.generateDialogs(L"specialization:warrior:guardian", &context, dialogs);
            break;
        }
        break;
    case ClassRanger:
        switch (specialization) {
        case SpecializationScout:
            m_world.m_speech.generateDialogs(L"specialization:ranger:scout", &context, dialogs);
            break;
        case SpecializationSniper:
            m_world.m_speech.generateDialogs(L"specialization:ranger:sniper", &context, dialogs);
            break;
        }
        break;
    case ClassMage:
        switch (specialization) {
        case SpecializationFire:
            m_world.m_speech.generateDialogs(L"specialization:mage:fire", &context, dialogs);
            break;
        case SpecializationWater:
            m_world.m_speech.generateDialogs(L"specialization:mage:water", &context, dialogs);
            break;
        }
        break;
    case ClassRogue:
        switch (specialization) {
        case SpecializationAssassin:
            m_world.m_speech.generateDialogs(L"specialization:rogue:assassin", &context, dialogs);
            break;
        case SpecializationNinja:
            m_world.m_speech.generateDialogs(L"specialization:rogue:ninja", &context, dialogs);
            break;
        }
        break;
    }

    int size = 12;
    for (std::vector<Dialog>::iterator dialog = dialogs.begin(); dialog != dialogs.end(); ++dialog) {
        int lineX = x;
        bool noSpace = true;
        spoken_tongue::inPlayersLanguage(*dialog);
        for (std::list<Dialog::Phrase>::iterator phrase = dialog->phrases.begin(); phrase != dialog->phrases.end();
             ++phrase) {
            if (phrase->glued) noSpace = true;
            plasma::Matrix<float> matrix;
            m_engine->getModelViewMatrix(matrix);
            plasma::Vector<2, float> minimum;
            plasma::Vector<2, float> maximum;
            font->measure(phrase->text, matrix, (float)size, 0.0f, 0.0f, 0.0f, 0.0f, minimum, maximum, 0, true, -1,
                          false);
            int wordWidth = (int)(maximum[0] - minimum[0]);
            // Punctuation follows the previous word closely and never wraps.
            bool punctuation = phrase->text == L"." || phrase->text == L"-" || phrase->text == L"," ||
                               phrase->text == L";" || phrase->text == L"!" || phrase->text == L"?" ||
                               phrase->text == L":" || phrase->text == L"/" || phrase->text == L")";
            if (!noSpace) {
                if (punctuation)
                    lineX += 3;
                else
                    lineX += size;
            }
            noSpace = phrase->text == L"-";
            if (!punctuation && lineX + wordWidth > x + width) {
                lineX = x;
                y += 4 + size;
            }
            font->renderText(phrase->text, (float)lineX, (float)y, (float)size, 3.0f, 0.0f, 0.0f, 0.0f,
                             plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                             plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                             plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, 0, true);
            font->renderText(phrase->text, (float)lineX, (float)y, (float)size, 0.0f, 0.0f, 0.0f, 0.0f,
                             phrase->color.m_elements, plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                             plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements, 0, true);
            lineX += wordWidth;
            // A slash or an opening bracket pulls the next word closer.
            if (phrase->text == L"/" || phrase->text == L"(")
                lineX -= 9;
        }
        y += 18;
        size = 10;
    }
}

}
