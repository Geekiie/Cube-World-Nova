#include "cube/SessionClock.h"
#include "cube/CrownTrail.h"
#include "cube/RoadLandmark.h"
#include "cube/VigilRuntime.h"
#include "cube/VigilInventory.h"
#include "cube/VigilReach.h"
#include "cube/VigilPresence.h"
#include "cube/VigilLand.h"
#include "plasma/SmoothMeshShape.h"
#include "cube/widgets/SpeechWidget.h" // 2.2.224: whether a person's bubble is up (role signs give way)
#include "cube/LanternHanger.h"
#include "cube/FallingStars.h"
#include "cube/LegacyChoice.h"
#include "cube/TowerCrystal.h"
#include "cube/MineCorner.h"
#include "cube/StillwaterFerry.h"
#include "cube/HouseDoors.h"
#include "cube/SeaShips.h"
#include "cube/StarterKit.h"
#include "cube/LampGlow.h"
#include "cube/OreMining.h"
#include "cube/CrackedWalls.h"
#include "cube/NovaSkin.h"
#include "cube/NovaUiFeel.h" // 2.2.39: runes, the raven, the wisp and the low-life atmosphere (NovaUiFeel.inl)
#include "cube/GuildBoardView.h"
#include "cube/SkillTreeView.h" // 2.2.18 the skill book (SkillTreeView.inl, below)
#include "cube/SkillTreeFx.h"
#include "cube/AbilityForms.h"
#include "cube/VigilRosterArt.h"
#include "cube/CookGive.h"
#include "cube/SupplyRunView.h" // patch 733
#include "cube/WaystoneMenu.h" // patch 712: the waystone menu and the teleport
#include "cube/ArenaView.h"    // patch 740: the colosseum's screen
#include "cube/CookingPotView.h" // 2.2.223
#include "cube/TravelSnow.h"
#include "cube/ForgeReview.h"
#include "cube/WareCard.h" // patch 736: the card of a ware on display
#include "cube/ReedwakeCard.h"
#include "cube/ChoirBird.h"
#include "cube/SmithTempers.h"
#include "cube/SurfaceShrines.h"
#include "cube/WollayCaves.h"
#include "cube/Reservoir.h"
#include "cube/WollayHeights.h"
#include "cube/RedWatch.h"
#include "cube/TravelCamp.h"
#include "cube/CampfireRest.h" // 2.2.39: the fireside swell of the crackle (NovaFx.inl)
#include "cube/TradingCargo.h"
#include "cube/WollayOldVoices.h"
#include "cube/SleepingHill.h"
#include "cube/CombatCombos.h"
#include "cube/BoomerangFlight.h"
#include "cube/CombatMoves.h"
#include "cube/AirWays.h" // 2.2.39 (AirWaysDraw.inl)
#include "cube/TravelWays.h" // 2.2.40 (TravelWaysDraw.inl)
#include "cube/RoadStories.h"
#include "Nova.h"
#include <windows.h>
#include <mmsystem.h>
#include "cube/WorldDimensions.h"
#include "cube/RegionalFreight.h"
#include "cube/HouseholdOrders.h"
#include "cube/SettlementTier.h"
#include "cube/FieldBench.h"
#include "cube/WollayCrown.h"
#include "cube/WollayHome.h"
#include <memory>
// Renders the world, creatures, effects and interface, with helpers for smoothing and cube effects.
#include <algorithm>
#include "cube/GameController.h"
#include "cube/FoeContrast.h"   // 2.2.225
#include "cube/MenuBackdrop.h"
#include "cube/NovaMenuBar.h"
#include "cube/ImpactFeel.h"
#include "cube/GuildContracts.h"
#include "cube/FieldSky.h"
#include "cube/StormWeather.h"
#include "cube/Audio.h"
#include "cube/FieldSound.h"  // 2.2.14: thunder pans by the camera (StormSky.inl)
#include "cube/WonderNights.h"   // 2.2.39: weather magic and sky wonders (WonderSky.inl)
#include "cube/AshCountry.h"
#include "cube/RegionPalette.h"
#include "cube/ShoreBanks.h"
#include "cube/MorningMist.h"
#include "cube/WollayLocal.h"
#include "cube/ShoreSurface.h"
#include "cube/WaterSeam.h"
#include "WaterFacets.inl"
#include "cube/CoilBreach.h"
#include "cube/TravelingCanvas.h"
#include "cube/TownRumors.h" // 2.2.15: the townsfolk's lead markers
#include "cube/EscortChoice.h"
#include "cube/CustomizationBench.h"
#include "cube/PartyDowned.h" // 2.2.15: the downed and their revive ring
#include "cube/Lifeways.h" // 2.2.39: the musician's beat ring
#include "cube/FoeBolt.h"
#include "cube/FoeTelegraphFx.h" // 2.2.18: enemy wind-up outline pulse and telegraph decals
#include <filesystem>
#include <map>
#include <chrono>
#include <future>
#include <unordered_map>   // 2.2.16: NovaFx.inl, the indoor lamp cache
#include "cube/NovaFxIds.h" // 2.2.16: here, outside namespace cube (NovaFx.inl extends cube::fx)
#include "cube/StandingGlow.h" // patch 712: a woken dungeon part's steady light
#include "cube/ElementArtIds.h"
#include "cube/TalentRelay.h"
#include "cube/StaticFieldView.h"
#include "cube/SpellFrame.h"
#include "cube/Fieldstone.h"
#include "cube/SpellCraft.h" // 2.2.18: spell kinds (their look, NovaFx.inl's impacts, the short beam)
#include "cube/WeaponSpirits.h" // 2.2.39: kindred weapons' night glow and aura (WeaponGlow.inl)
#include "cube/MageSchools.h" // 2.2.19: the four mage schools' colours
#include "cube/SpellSounds.h" // 2.2.19: NovaFx.inl's splash patter
#include "cube/FlashTrace.h" // 2.2.19: the frame's light state for NOVA_FLASH_TRACE and the hang note
#include "cube/NovaShadows.h"
#include <fstream>
#include <array>
#include <iomanip>
#include <chrono>
#include "cube/FieldFrameTiming.h"
#include "cube/WollayResidents.h"
#include "cube/WollayWard.h"
#include "cube/InnRooms.h"   // 2.2.222: the inn's front desk, key cabinet and boot mats
#include "cube/RoleIcons.h"  // 2.2.222: the signs over the people who keep a place
#include "cube/DungeonBossRuntime.h"
#include "cube/TownDepths.h"
#include "cube/KeeperView.h"
#include "cube/FoeSpawns.h" // 2.2.222: the drawn creature range, for the host's spawns
#include "cube/CavernWorksites.h"
#include "cube/StaticFit.h"   // patch 729
#include "cube/CaveLife.h"
#include "cube/DeepFloors.h"       // 2.2.12: the floor skies (FloorSky.inl)
#include "cube/TownMineCountry.h"
#include "cube/WollayLandGeneration.h"
#include "TowerArchitecture.h"
#include "RealmPlan.h"
#include "RealmLand.h"
#include <optional>
#include "cube/CavernRelief.h"   // 2.2.15: the stair veil (caverns::grand_stair)
#include "cube/FloorSkyLine.h"
#include "cube/UnderlandLight.h"
#include "cube/CavernPools.h"
#include "cube/MineCounter.h"
#include "cube/CavernHitLight.h"
#include "cube/CavernVisibility.h"
#include "cube/WollayGrovePortal.h"
#include "cube/GuildHearth.h"
#include "cube/WollayFortressWraith.h"
#include "cube/SchoolWater.h"
#include "cube/WollayScar.h"
#include "cube/Abyss.h"
#include "cube/EndlessTower.h" // 2.2.40: the spire on the skyline (EndlessTowerView.inl drawFar)
#include "cube/WollayLegends.h"
#include "cube/StarVault.h"
#include "cube/WollayArena.h"
#include "cube/WollayTravelArt.h"
#include "cube/LivingCompanions.h"
#include "cube/WorldBlocks.h"
#include "cube/Chunk.h"
#include "StreamMesh.inl"
#include "cube/Petrify.h"
#include "cube/CubeShader.h"
#include "cube/Noise.h"
#include "cube/Sprite.h"
#include "cube/RaceIds.h"
#include "cube/SoundIds.h"
#include "cube/Waterfalls.h"
#include "cube/RiverMotion.h"
#include "cube/BoatMooring.h"
#include "cube/SpriteManager.h"
#include "cube/Vertex.h"
#include "plasma/Engine.h"
#include "plasma/Node.h"

#include "cube/SpriteIds.h"
#include "cube/GuildSurveyFinds.h"
#include "cube/DragonFlight.h"
#include "cube/PartyRoster.h"
#include "CompanyRows.h"
#include "cube/TravelRemedies.h"
#include "cube/CookingMeal.h"
#include "cube/Elixirs.h"
#include "cube/Fieldcraft.h"
#include "LinePressure.h"
#include "cube/InterfaceStyle.h"
#include "cube/TownGuild.h"
#include "cube/QuestScenarios.h"
#include "cube/RareElites.h"
#include "cube/ShopWares.h"
#include "cube/ImpactGallery.h"
#include "cube/CrownbackFooting.h"
#include "cube/MimicTells.h"
#include "MoonGoods.h"
#include "MoonFerry.h"
#include "cube/Spawn.h"
#include "cube/WindowRuns.h"
#include "cube/WindowPane.h"   // patch 732 (out here: it opens namespace cube itself)

namespace cube {
#include "KeeperDraw.inl"
namespace compass { void draw(GameController &g); }
#include "MoonPrint.inl"
namespace boss_hud { Creature *opponent(GameController &); std::wstring name(World &,Creature &,bool); }
namespace {
#include "CountryHorizon.inl"
#include "GrapnelDraw.inl"
#include "AirWaysDraw.inl" // 2.2.39: rope ladders, old lifts, ziplines and the air-dash streak
#include "SpiritGlow.inl"
#include "CofferDraw.inl"
#include "MawDraw.inl"
#include "RestraintDraw.inl"
#include "TravelingCanvasDraw.inl"
#include "TravelWaysDraw.inl" // 2.2.40: the carter's wagon, a portaged boat
#include "WardBarrowView.inl"
#include "FishingHud.inl"
#include "BuffHud.inl"
#include "RoadSignModel.inl"
#include "ShopSignModel.inl"
#include "WindowFrames.inl"   // patch 732: the lattice windows of buildings
void drawFishingTackle(CubeShader *shader,Sprite *cube,const plasma::Matrix<float> &view,
                    const plasma::Matrix<float> &projection,const angling::RodCue &cue,
                    const angling::RodVector &wrist,const angling::RodVector &water,
                    const plasma::Vector<4,float> &tint,float bodyYaw,bool mooring=false)
{
    using V=angling::RodVector;
    using Color=plasma::Vector<4,float>;
    auto section=[&](V start,V end,float width,const Color &color) {
        const V d=end-start;
        const float length=d.length();
        if(length<.001f) return;
        plasma::Matrix<float> model;
        model.identity();
        model.translate(start);
        model.rotateZ(std::atan2(-d[0],d[1])*57.2957795f);
        model.rotateX(std::atan2(d[2],std::hypot(d[0],d[1]))*57.2957795f);
        model.scale(width,length,width);
        model.translate(-.5f,0.f,-.5f);
        shader->setMatrices(model,view,projection);
        shader->setMaterialColor(color*tint);
        cube->draw();
    };
    if(mooring) {
        const V forward=angling::bearing({0,0,0},bodyYaw),up(0,0,1);
        const V cleat=wrist-forward*1.45f+up*.25f;
        const V rim=cleat-forward*.45f-up*.18f;
        const V sag=(rim+water)*.5f-forward*.28f;
        const Color rope(.65f,.46f,.25f,1),hemp(.77f,.61f,.39f,1),stone(.31f,.34f,.36f,1);
        section(cleat+up*.10f,rim,.075f,hemp);
        section(rim,sag,.06f,rope); section(sag,water+up*.22f,.06f,rope);
        section(water-forward*.20f+up*.16f,water+forward*.20f+up*.16f,.31f,stone);
        section(water+up*.03f,water+up*.36f,.085f,hemp);
        return;
    }
    if(cue.flags&angling::ShowingNet) {
        // A reed hoop beneath the wing carries a tapered eight-gore hemp bag.
        // Alternating knots on the two rings make real open diamond meshes.
        const V forward=angling::bearing(cue.aim,bodyYaw),side(forward[1],-forward[0],0),up(0,0,1);
        const float tuck=(std::clamp)(cue.strain,0.f,1.f);
        const float open=1.f-.67f*tuck;
        const float tug=cue.flags&angling::MeshTug?.11f*std::sin(cue.age*.027f):0.f;
        const Color willow(.68f,.47f,.27f,1),hemp(.83f,.76f,.56f,1),binding(.26f,.49f,.46f,1);
        const V tip=water-forward*(1.28f-.42f*tuck)+up*(-.60f+tug);
        V hoop[8],knots[8];
        for(int i=0;i<8;++i) {
            const float a=i*.78539816f,b=a+.39269908f;
            hoop[i]=water+side*(1.33f*open*std::cos(a))+up*(.84f*open*std::sin(a)+tug);
            knots[i]=water*.5f+tip*.5f+side*(.88f*std::cos(b))+up*(.56f*std::sin(b)+tug);
        }
        section(wrist-side*.55f+up*.55f,hoop[4],.060f,hemp);
        section(wrist+side*.55f+up*.55f,hoop[0],.060f,hemp);
        for(int i=0;i<8;++i) {
            const int next=(i+1)%8;
            section(hoop[i],hoop[next],.084f,willow);
            section(hoop[i],hoop[i]+(hoop[next]-hoop[i])*.17f,.102f,binding);
            section(hoop[i],knots[i],.042f,hemp);
            section(hoop[next],knots[i],.042f,hemp);
            section(knots[i],tip,.043f,hemp);
        }
        section(tip,tip+up*.12f,.16f,binding);
        return;
    }
    const auto rod=angling::rodShape(wrist,cue,bodyYaw);
    const Color binding(.32f,.20f,.13f,1),brass(.83f,.68f,.37f,1);
    const V reel=rod.grip+V(0,0,-.115f);
    section(rod.butt,rod.grip+(rod.ferrule-rod.grip)*.18f,.105f,binding);
    section(rod.grip+(rod.ferrule-rod.grip)*.18f,rod.ferrule,.077f,{.57f,.39f,.21f,1});
    section(rod.ferrule,rod.tip,.047f,{.76f,.59f,.32f,1});
    section(rod.ferrule,rod.ferrule+(rod.tip-rod.ferrule)*.065f,.082f,brass);
    section(reel-rod.side*.10f,reel+rod.side*.12f,.19f,brass);
    section(reel-rod.side*.065f,reel+rod.side*.075f,.20f,{.31f,.36f,.33f,1});
    const Color twine(.66f,.67f,.59f,1);
    V floatPoint=water+V(0,0,angling::corkLift(cue));
    if(cue.flags&angling::SurfaceCork) {
        // The cork rides a slow swell; with a bite it is tugged under and bobs back in quick jerks
        // (2.2.3: a fixed 0.25-block step that was easy to miss).
        const float t=float(GetTickCount64()%600000ull)*.001f;
        if(cue.flags&angling::DippedCork) floatPoint[2]-=.08f+.11f*std::abs(std::sin(t*9.5f));
        else floatPoint[2]+=.025f*std::sin(t*2.1f+water[0]);
    }
    V previous=rod.tip;
    for(int i=1;i<=8;++i) {
        const V next=angling::lineAt(rod,floatPoint,cue,i/8.f);
        section(previous,next,(cue.flags&angling::HasFish)?.045f:.034f,twine);
        previous=next;
    }
    if(cue.flags&angling::HasFish)return;
    const V side=rod.side,up(0,0,1);
    if(cue.flags&angling::SurfaceCork) {
        section(floatPoint,water,.022f,{.41f,.46f,.42f,1});
        section(floatPoint,floatPoint+up*.17f,.15f,{.90f,.80f,.59f,1});
        section(floatPoint+up*.17f,floatPoint+up*.33f,.13f,{.79f,.28f,.13f,1});
    }
    if(cue.flags&angling::GlowBait) {
        // Three crumbs of glow paste pressed around a dark curved hook.
        section(water-side*.067f,water+side*.062f,.108f,{.51f,.73f,.48f,1});
        section(water+up*.025f,water+up*.098f,.084f,{.79f,.92f,.65f,1});
    } else {
        section(water-side*.049f,water+side*.046f,.077f,{.66f,.52f,.35f,1});
    }
    section(water-up*.025f,water-up*.13f,.029f,{.34f,.36f,.30f,1});
    section(water-up*.13f,water-up*.093f+side*.048f,.026f,{.45f,.44f,.34f,1});
}
}
// The frame's tuning values (anonymous: this file's own); distances in blocks.
namespace {
enum {
    FullMapZoneRadius = 16
}; // the world map draws the zones within it
enum {
    LightTimerPeriod = 100
}; // milliseconds
enum {
    AirshipVisibilityRadius = 64
};
enum {
    GroundSearchDepth = 100
}; // blocks a mark or a shadow looks down for the ground
// Patch 756 (the player: players found the game "unbelievably laggy"): a town draws some 11,000 near plants a
// frame, one Direct3D draw each, and the calls around each draw cost more than the draw. A chunk's near
// plants are drawn as a run, sorted by model: while the run lasts, a plant whose model is the one just
// drawn keeps the bound buffers, and an alpha already at one is not set again. Near plants are opaque
// and depth tested, so the order they are drawn in does not change the picture.
struct PlantRun {
    bool active = false;
    const Sprite *bound = nullptr; // the model whose buffers the run's last draw left bound
    bool alphaOne = false;         // the run set the alpha to one and nothing has changed it since
};
PlantRun g_plantRun;
struct NearPlant {
    const Plant *plant;
    const Sprite *model;
    float distanceSquared;
    int index;
};
}

template<> void blend(float &value, const float &target, int steps, float rate)
{
    float factor = blendFactor(steps, rate);
    value = value * (1.0f - factor) + target * factor;
}

// A light gathered for the frame.
static bool burningPlantLamp(const World &world,const Plant &plant) {
    const bool ward=plant.type==PlantLantern02 && plant.color[0]==.68f && plant.color[1]==.48f && plant.color[2]==.28f;
    return !ward || glade::localSun(world.m_time,world.m_livingGeography,world.m_generationSeed,
        int(plant.position[0]),int(plant.position[1])).light<.57f ||
        wollay::wardRaining(world.m_generationSeed,world.m_day,world.m_time,int(plant.position[0]),int(plant.position[1]));
}
// 2.2.18: what lies 2..9 blocks over a light (leaves and trunks aside): 0 open sky, 1 a roof of rock or
// earth, 2 a building's roof (BlockBuilding), 3 a building's eave over open air (the light's block keeps
// at least 200 of the sky's 255: a bracket on an outside wall under the overhang). The 2.2.16 indoors
// rule, for the plant lamps and the carried lights; looked up once per block every 4 s.
// 2.2.20 (the player: "The insides of buildings are still super dim"): 2..20 blocks up (was 2..9). The guild
// hall's lanterns hang 9 blocks over its floor under a roof 12 blocks higher still (a tie beam 1 block over
// each, which the scan starts above), so they read as open-air lamps and faded to 10% at noon; a torch or
// lamp carried through the hall did the same.
static int lampRoof(World &w,const plasma::Vector<3,Fixed> &at) {
    static std::unordered_map<long long,std::pair<int,int>> known;
    static int sweptAt=0;
    if(w.m_clock-sweptAt>60000 || w.m_clock<sweptAt) { known.clear(); sweptAt=w.m_clock; }
    const int x=int(at[0]),y=int(at[1]),z=int(at[2]);
    const long long key=((long long)(x&0xfffffff)<<36)^((long long)(y&0xfffffff)<<8)^(long long)(z&0xff);
    auto found=known.find(key);
    if(found!=known.end() && w.m_clock-found->second.first<4000 && w.m_clock>=found->second.first)
        return found->second.second;
    int roof=0;
    // Below the land's own ground (a cave, a mine, a dungeon hall, the town depths) counts as rock overhead
    // however high the vault.
    if(const Field *column=w.getField(x,y)) if(z<column->m_groundZ-4) roof=1;
    for(int dz=2;dz<=20 && !roof;++dz) {
        const Block b=w.getBlock(x,y,z+dz,nullptr);
        if(b.isSolid() && b.blockType()!=BlockLeaves && b.blockType()!=BlockTree)
            roof=b.blockType()==BlockBuilding?2:1;
    }
    if(roof==2 && w.cubeLight(x,y,z,nullptr,0)>=200) roof=3;
    known[key]={w.m_clock,roof};
    return roof;
}
// 2.2.20: a carried torch's or lamp's day strength (8% at noon in the open, full under a roof or below
// ground), eased per carrier over about 0.4 s, so stepping under a beam, an eave or a doorway fades the
// pool instead of switching it. key: the carrier's id x 2 (+1 for the lamp).
static float carriedDayShare(World &w,long long key,const plasma::Vector<3,Fixed> &at,float daylight,int frameMs) {
    struct Eased { float share=1.f; int seen=0; };
    static std::unordered_map<long long,Eased> eased;
    static int sweptAt=0;
    if(w.m_clock-sweptAt>10000 || w.m_clock<sweptAt) {
        for(auto it=eased.begin();it!=eased.end();) {
            if(w.m_clock-it->second.seen>5000 || w.m_clock<it->second.seen) it=eased.erase(it); else ++it;
        }
        sweptAt=w.m_clock;
    }
    const float target=lampRoof(w,at)%3==0?1.f-.92f*std::clamp(daylight,0.f,1.f):1.f;
    auto found=eased.find(key);
    if(found==eased.end() || w.m_clock-found->second.seen>1000) {
        Eased fresh; fresh.share=target; fresh.seen=w.m_clock;
        eased[key]=fresh;
        return target;
    }
    Eased &e=found->second;
    const float ms=(std::min)(50.f,(std::max)(0.f,float(frameMs)));
    e.share+=(target-e.share)*(1.f-std::exp(-ms/400.f));
    e.seen=w.m_clock;
    return e.share;
}
// 2.2.20 (white flashes): a creature drawn white (a hit's flash, a parry's .95, a heavy art's tell) fills
// the screen when the camera is close to it: the traveler in a tight room or cave with the camera pulled in,
// a big body at arm's length. Fade the cue on approach and restore it at 3.5 body lengths.
static float screenSafeWhite(float white,const Creature &creature,const plasma::Vector<3,Fixed> &camera) {
    if(!(white>0.f)) return 0.f;
    white=(std::min)(white,1.f);
    const auto &size=creature.m_entityData.appearance.size;
    const float body=(std::max)(.6f,(std::max)({size[0],size[1],size[2]}));
    const plasma::Vector<3,float> offset(creature.m_drawnPosition-camera);
    const float distance=std::sqrt(offset.squaredLength());
    // When the camera boom is forced inside a large body, a whole white face
    // can fill the viewport. Its cue returns as the body fits in the frame.
    const float visible=std::clamp((distance/body-.70f)/2.8f,0.f,1.f);
    white*=visible*visible*(3.f-2.f*visible)*std::clamp((76.f-distance)/48.f,0.f,1.f);
    flash_trace::state().white=(std::max)(flash_trace::state().white,white);
    return white;
}
#include "WindowLight.inl"
#include "DragonFlight.inl"
struct FrameLight {
    plasma::Vector<3, Fixed> position;
    float radius;
    plasma::Vector<3, float> color;
    float distanceSquared; // from the camera
    bool shoreLamp=false;
    // 2.2.14: a passing flash (a magic bolt, a charged hit, a blast): never widened or brightened by
    // the lamp glow, which turned each one into a burst over the whole cave (with the bloom on top).
    bool flash=false;
    // 2.2.16: a fire or lamp that stays put (campfire, fire lamp, street lamp, hearth): the one that may
    // cast point shadows (NovaShadows.inl).
    bool steady=false;
    bool cavernPool=false; // fitted to the terrain, already shaped and spaced
};
// 2.2.17 (the player: "hard to see whats going on. Especially fighting green enemies and my character is also
// green"): a faint rim on the faces a creature turns away from the eye (WorldVertexShader c103), warm
// on an enemy and cool on the traveler, so the two read apart and against the grass. Living worlds
// only; townsfolk, wildlife and the previews have none. on false (or no creature) clears it.
static void creatureRim(IDirect3DDevice9 *device,const Creature *creature,const Creature *player,float daylight,bool on)
{
    float rim[4]={0.f,0.f,0.f,0.f};
    if(on && creature && creature->m_entityData.hp>0.f && !(creature->m_stealth>0.f)) {
        const float day=.45f+.55f*(std::min)(1.f,(std::max)(0.f,daylight));
        if(creature==player) { rim[0]=.07f*day; rim[1]=.11f*day; rim[2]=.16f*day; rim[3]=1.f; }
        else if(creature->m_entityData.hostilityType==HostilityEnemy) {
            rim[0]=.26f*day; rim[1]=.09f*day; rim[2]=.05f*day; rim[3]=1.f;

        }
    }
    device->SetVertexShaderConstantF(103,rim,1);
}
#include "NovaBloom.inl"
#include "RegionLight.inl"
#include "MeteorSky.inl"
#include "StormSky.inl"
#include "WaterfallAir.inl"
#include "FloorSky.inl"   // 2.2.12: a themed town floor under its own sky
#include "WonderSky.inl"  // 2.2.39: charged storms, fog nights, great falls, aurora curtains, phantom places
#include "NovaShadows.inl" // 2.2.16: the sun/moon and fire shadow maps (Options::shadows)
#include "RopeSway.inl"    // 2.2.17b: rope bridges sway as they are drawn (VS c84-c102)
#include "NovaFx.inl"      // 2.2.16: particle effects (Options::particles) and the campfire crackle
#include "WeaponGlow.inl"  // 2.2.39: a kindred weapon's faint light after dark, its aura when unfolded

// A plant or zone object beyond its fade distance: render collects them (16 bytes; the constructor
// zeroes both pointers) and draws them translucent after the rest, farthest first.
struct DeferredSprite {
    DeferredSprite()
        : plant(0),
          object(0)
    {}
    const Plant *plant;
    Zone::ObjectState *object;
    float distanceSquared;
    int index; // the plant's in its chunk
    float reach = 1.f; // patch 731: the share of the fade distance a small furnishing is drawn to
};

// A creature with its squared distance from the camera (12 bytes), for drawing them farthest
// first.
float releaseCue(Creature &c, World &world)
{
    const auto &e = c.m_entityData;
    if (e.hp > 0.f && e.stunTime <= 0 && ecology::mimic(ecology::role(e.questZone[2])) &&
        ecology::mawCue(e.questZone[2]) == ecology::MawBraces) {
        const unsigned age = ecology::mawAge(world.m_day,world.m_time,e.buildingModel,e.interactionState);
        return .7f*tell::flashEnvelope(int(age)-(ecology::MawWindupMs-tell::FlashLeadMs));
    }
    // 2.2.39: a maw's big special flashes the same way just before its slam (MimicTells.h).
    if (e.hp > 0.f && e.stunTime <= 0 && ecology::mimic(ecology::role(e.questZone[2])) &&
        ecology::mawCue(e.questZone[2]) == ecology::MawRears) {
        const unsigned age = ecology::mawAge(world.m_day,world.m_time,e.buildingModel,e.interactionState);
        return .7f*tell::flashEnvelope(int(age)-(ecology::MawSpecialMs-tell::FlashLeadMs));
    }
    return tell::releaseWhite(c);
}
float keeperFlash(const Creature &creature,const plasma::Vector<3,Fixed> &camera) {
    const auto &data=creature.m_entityData;
    const int tag=data.questZone[2];
    if(creature.m_hitFlash<=0 || !(town_depths::townSentinel(tag) || tag==wollay::ScarGuardian || tag==wollay::ScarBoss))
        return creature.m_hitFlash;
    const auto &body=data.appearance.size;
    const plasma::Vector<3,float> offset(creature.m_drawnPosition-camera);
    return guardian_light::flash(creature.m_hitFlash,(std::max)({body[0],body[1],body[2]}),std::sqrt(offset.squaredLength()));
}
void recordMineAir(CubeShader &shader,int theme,bool scar,float loaded,const plasma::Vector<3,Fixed> &eye) {
    static const wchar_t *survey=_wgetenv(L"NOVA_VISIBLE_CAVERN_CUES");
    if(!survey || !*survey)return;
    static ULONGLONG previous=0;
    const auto now=GetTickCount64();
    if(now-previous<1000)return;
    previous=now;
    static std::ofstream out(std::filesystem::path(std::wstring(survey)+L".air.tsv"),std::ios::app);
    if(!out)return;
    if(out.tellp()==0)out<<"tick_ms\tscar\ttheme\tloaded_blocks\tvertex_fog_reciprocal\teye_x\teye_y\teye_z\n";
    out<<std::setprecision(12)<<now<<'\t'<<int(scar)<<'\t'<<theme<<'\t'<<loaded<<'\t'<<shader.fogReciprocal()
       <<'\t'<<eye[0].raw/65536.<<'\t'<<eye[1].raw/65536.<<'\t'<<eye[2].raw/65536.<<'\n';
    out.flush();
}

struct CreatureDistance {
    Creature *creature;
    float distanceSquared;
    bool unused08; // false when collected; nothing reads it
};

// The night sky's vertices (FVF XYZ | DIFFUSE, 16 bytes) and the sun's (FVF XYZ | DIFFUSE | TEX1,
// 24 bytes).
struct StarVertex {
    plasma::Vector<3, float> position;
    D3DCOLOR color;
};
#include "HighTowers.inl"
struct SunVertex {
    plasma::Vector<3, float> position;
    D3DCOLOR color;
    plasma::Vector<2, float> uv;
};

#include "RiverCurrents.inl"

// Emit one batch after the native water faces. Test the lake cells and depth
// buffer so an ice rim, bank, bridge or roof can interrupt the reflected light.
static void drawShoreSurface(IDirect3DDevice9 *device,World &world,
    const plasma::Vector<3,Fixed> &camera,Fixed originX,Fixed originY,
    const plasma::Matrix<float> &view,const plasma::Matrix<float> &projection,
    const std::vector<const Particle*> &ripples,const std::vector<FrameLight> &lights,float daylight,int riverFloor)
{
    using shore::Point;
    using V=plasma::Vector<3,float>;
    const double ox=toBlocks(originX),oy=toBlocks(originY);
    const Point eye={toBlocks(camera[0]),toBlocks(camera[1])};
    const double eyeZ=toBlocks(camera[2]);
    auto water=[&](int x,int y,int z) {
        return world.getBlock(x,y,z-1,nullptr).blockType()==BlockWater &&
               world.getBlock(x,y,z,nullptr).blockType()==BlockAir;
    };
    // On opted-in playthroughs record the same projected facet locations
    // submitted to Direct3D. The samples never drive the simulation or paint.
    static const wchar_t *survey=_wgetenv(L"NOVA_FIELD_SURVEY");
    static ULONGLONG lastSample=0;
    static int sampleRows=0;
    const ULONGLONG now=survey?GetTickCount64():0;
    const bool observe=survey && *survey && sampleRows<20000 &&
        now-lastSample>=(ripples.empty()?1200:110);
    static std::ofstream samples;
    D3DVIEWPORT9 viewport{};
    if(observe) {
        if(!samples.is_open())samples.open(std::filesystem::path(std::wstring(survey)+L".water-surface.tsv"),std::ios::app);
        device->GetViewport(&viewport);
        if(samples && samples.tellp()==0)
            samples<<"tick_ms\tevent\teye_x\teye_y\teye_z\tsource_x\tsource_y\tsource_z\twater_x\twater_y\twater_z\tpixel_x\tpixel_y\ttriangles\tdaylight\n";
        lastSample=now;
    }
    auto sample=[&](const char *event,Point source,double sourceZ,Point waterPoint,double waterZ,size_t triangles) {
        if(!observe || !samples)return;
        const V clip=projection*(view*V(float(waterPoint.x+ox),float(waterPoint.y+oy),float(waterZ+.025)));
        samples<<std::fixed<<std::setprecision(3)<<now<<'\t'<<event<<'\t'<<eye.x<<'\t'<<eye.y<<'\t'<<eyeZ
            <<'\t'<<source.x<<'\t'<<source.y<<'\t'<<sourceZ<<'\t'<<waterPoint.x<<'\t'<<waterPoint.y
            <<'\t'<<waterZ<<'\t'<<viewport.X+(1.f+clip[0])*.5f*viewport.Width
            <<'\t'<<viewport.Y+(1.f-clip[1])*.5f*viewport.Height<<'\t'<<triangles<<'\t'<<daylight<<'\n';
        ++sampleRows;
    };
    std::vector<StarVertex> vertices;
    river::drawCurrents(world,camera,ox,oy,riverFloor,daylight,vertices);
    auto stripe=[&](const Point (&quad)[4],int z,D3DCOLOR color) {
        water_seam::drape(quad,z,riverFloor<0,[&](int x,int y){return water(x,y,z);},
            [&](int x,int y){return open_water::surface(world.getField(x,y))+1;},
            [&](Point p,double dz) {
                vertices.push_back({V(float(p.x+ox),float(p.y+oy),float(z+.025+dz)),color});
            });
    };
    for(const Particle *p:ripples) {
        const Point center={toBlocks(p->position[0]),toBlocks(p->position[1])};
        const int z=toBlock(p->position[2]);
        const auto before=vertices.size();
        if(p->type==ParticleCoilWake) {
            legends::sounding::splitWake(center,{p->rotation[0],p->rotation[1]},double(p->age)/p->lifetime,
                [&](const Point (&quad)[4],double fade) {
                    const int opacity=int((158+daylight*71)*fade);
                    Point scaled[4];
                    for(int i=0;i<4;++i)scaled[i]=center+(quad[i]-center)*p->size;
                    if(opacity>1)stripe(scaled,z,D3DCOLOR_ARGB(opacity,203,231,227));
                });
            if(observe)sample("coil-wake",center,z,center,z,(vertices.size()-before)/3);
            continue;
        }
        shore::ring(center,double(p->age)/p->lifetime,p->size,[&](const Point (&quad)[4],double fade) {
            const int alpha=int((100+daylight*92)*fade);
            if(alpha>1)stripe(quad,z,D3DCOLOR_ARGB(alpha,182,221,224));
        },eyeZ-z,std::hypot(center.x-eye.x,center.y-eye.y));
        if(observe)sample("ripple",center,z,center,z,(vertices.size()-before)/3);
    }
    int examined=0, reflected=0;
    for(const auto &light:lights) {
        // Dry inland lights cannot spend the budget for three visible water lights.
        if(light.distanceSquared>40.f*40.f || examined==12 || reflected==3)break;
        if(!light.shoreLamp)continue;
        const auto &tint=light.color;
        const float intensity=(std::max)({tint[0],tint[1],tint[2]})*(1.f-.85f*daylight);
        if(intensity<.12f)continue;
        ++examined;
        const Point lamp={toBlocks(light.position[0]),toBlocks(light.position[1])};
        const double lampZ=toBlocks(light.position[2]);
        const int top=int(std::floor((std::min)(eyeZ,lampZ)-.08));
        bool foundWater=false,painted=false;
        for(int z=top;z>=lampZ-16.;--z) {
            Point center;
            if(!shore::reflectedPoint(eye,eyeZ,lamp,lampZ,z,center) ||
               !water(int(std::floor(center.x)),int(std::floor(center.y)),z))continue;
            plasma::Vector<3,Fixed> surface(Fixed(center.x),Fixed(center.y),Fixed(z)+.06f);
            foundWater=true;
            const V ray(light.position-surface);
            const float length=ray.length();
            // A lamp across a narrow channel can be reflected beyond its pool
            // of diffuse light. The intervening bank still casts its real shadow.
            const float reach=(std::min)(28.f,light.radius*1.8f);
            if(length>reach || (length>.5f &&
                world.rayLength(surface,ray/length,length-.45f,false,false)<length-.46f))continue;
            const Point delta=lamp-eye;
            const double span=std::hypot(delta.x,delta.y);
            const Point along=span>.01?delta*(1./span):Point{0.,1.};
            const Point across={along.y,-along.x};
            const double phase=double(world.getClock()%60000)*.0021+double(int(lamp.x)%23);
            const auto before=vertices.size();
            const float transmission=(std::min)(1.f,intensity)/(1.+.60*length/reach);
            const auto channel=[&](int k){return int(35+220*(std::min)(1.f,tint[k]));};
            shore::glassGlints(center,along,across,phase,[&](const Point (&face)[4],double shine) {
                const int alpha=int(225*transmission*shine);
                if(alpha>2)stripe(face,z,D3DCOLOR_ARGB(alpha,channel(0),channel(1),channel(2)));
            });
            if(vertices.size()>before) {
                ++reflected;painted=true;
                if(observe)sample("lamp",lamp,lampZ,center,z,(vertices.size()-before)/3);
            }
            break;
        }
        if(observe && !painted)sample(foundWater?"shaded":"dry",lamp,lampZ,lamp,lampZ,0);
    }
    if(observe && samples)samples.flush();
    if(vertices.empty())return;
    plasma::Matrix<float> identity;identity.identity();
    device->SetVertexShader(nullptr);
    device->SetPixelShader(nullptr);
    device->SetFVF(D3DFVF_XYZ|D3DFVF_DIFFUSE);
    device->SetTexture(0,nullptr);
    const D3DTEXTURESTAGESTATETYPE selectors[]={D3DTSS_COLOROP,D3DTSS_COLORARG1,D3DTSS_ALPHAOP,D3DTSS_ALPHAARG1};
    const DWORD diffuse[]={D3DTOP_SELECTARG1,D3DTA_DIFFUSE,D3DTOP_SELECTARG1,D3DTA_DIFFUSE};
    DWORD previous[4]{};
    for(int i=0;i<4;++i) {
        device->GetTextureStageState(0,selectors[i],&previous[i]);
        device->SetTextureStageState(0,selectors[i],diffuse[i]);
    }
    device->SetTransform(D3DTS_WORLD,(const D3DMATRIX*)&identity);
    device->SetTransform(D3DTS_VIEW,(const D3DMATRIX*)&view);
    device->SetTransform(D3DTS_PROJECTION,(const D3DMATRIX*)&projection);
    device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
    device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,UINT(vertices.size()/3),vertices.data(),sizeof(StarVertex));
    for(int i=0;i<4;++i)device->SetTextureStageState(0,selectors[i],previous[i]);
}

// The period of a calling plant (crickets, frogs) in which a position calls: its coordinates (y
// shifted by 333) shift the clock, so neighbours call out of step.
static int callPeriod(const plasma::Vector<3, Fixed> &position, int time, int period)
{
    return ((int)position[0] % period + (int)(position[1] + Fixed(333)) % period + time) / period;
}

void GameController::drawVoxelDeath(const VoxelDeath &death,float range)
{
    if(!isSphereVisible(death.center,death.radius,range))return;
    for(const auto &part:death.pose.parts) {
        if(part.sprite==death.hiddenHair)continue;
        auto color=part.material;
        color[3]=1.f; // The living material's alpha is its local light value.
        createParticles(part.sprite,part.transform,death.pose.originX,death.pose.originY,color,ParticleLitCube);
    }
    if(death.bomb) {
        Light flash;
        flash.position=death.position;
        flash.radius=16.f;
        flash.color=plasma::Vector<3,float>(1.f,.8f,.5f);
        flash.age=0;
        flash.duration=800;
        m_lights.push_back(flash);
    }
}

void talent_relay::showStaticField(GameController &g,long long caster,int elapsed)
{
    auto *actor=g.m_world.creatureByID(caster);
    if(!actor || actor==g.m_player || actor->m_entityData.hostilityType!=HostilityPlayer ||
       actor->m_entityData.hp<=0.f || !mage::electric(actor->m_entityData))return;
    static_field_view::clockState().receive(caster,unsigned(g.m_world.getClock()),elapsed);
}

void static_field_view::resetDraws()
{
    clockState()={};
    fx::g_spikes.clear();
    fx::g_fists.clear();
}

// Renders one frame after update: swaps in completed chunk meshes, gathers visible chunks and lights, draws the sky or map or waiting screen, then clouds, chunks, creatures, objects, effects, water and interface. Light radii are in blocks; colors are RGB or RGBA in the range zero to one. Model turning rates use degrees per millisecond, and interface positions use pixels. The normal sky clear color is opaque blue; player-only screenshots use white.
void GameController::render()
{
    vigil::drawingCampaign=bool(m_world.m_vigil);
    crown_footing::View crownGround(m_drawPlayerOnly?nullptr:&m_world);
    const int startTime = session_clock::stamp();
    // The cloud sprite is tinted the sky's blue.
    Sprite *cloud = m_world.m_spriteManager.sprite(SpriteCloud02);
    if (cloud)
        cloud->m_tint = plasma::Vector<3, unsigned char>(0, 100, 200);
    auto &traceFrame=flash_trace::state();
    traceFrame.native=traceFrame.published=traceFrame.retired=traceFrame.ground=traceFrame.cover=traceFrame.uncovered=0;
    traceFrame.map=m_mapOpen; traceFrame.waiting=m_waitNode->isVisible();
    traceFrame.ms=float(m_frameMilliseconds);
    for(int axis=0;axis<3;++axis)traceFrame.camera[axis]=float(m_cameraPosition[axis]);
    m_device->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, m_drawPlayerOnly ? 0xffffffff : 0xff0070ff, 1.0f, 0);
    m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
    m_device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    field_timing::mark(field_timing::BeforeRenderLock);
    m_world.enterRegions();
    field_timing::mark(field_timing::RenderLock);
    if(!m_drawPlayerOnly && (m_mapOpen || m_waitNode->isVisible() || !m_gameScreen->isVisible()))
        m_remoteVoxelDeaths.clear();
    m_device->BeginScene();
    // The eye height for the chunk thread's deep-interior meshing (Chunk::wantsDeep): the lower
    // of the camera and the player, so a camera lagging above a descending player still counts.
    // Under the open sky (no solid block anywhere above the camera's column) no sealed floor can
    // be in view, so a valley below a hill town does not pull in the mines under it.
    {
        int eye=int(m_cameraPosition[2]);
        if(m_player)eye=(std::min)(eye,int(m_player->m_entityData.position[2]));
        const int cx=int(m_cameraPosition[0]),cy=int(m_cameraPosition[1]),cz=int(m_cameraPosition[2]);
        bool covered=true;
        if(const Field *column=m_world.getField(cx,cy)) {
            covered=cz+1<column->m_baseZ;
            for(int i=(std::max)(0,cz+1-column->m_baseZ);i<column->m_size && !covered;++i)
                covered=column->m_blocks[i].isSolid();
        }
        Chunk::eyeZ().store(covered?eye:(1<<30),std::memory_order_relaxed);
    }

    std::vector<Chunk *> visibleChunks;
    std::vector<FrameLight> lights;
    // 1 at noon, 0 at midnight.
    const auto solar = glade::localSun(m_world.m_time, m_world.m_livingGeography, m_world.m_generationSeed,
                                        int(m_cameraPosition[0]), int(m_cameraPosition[1]));
    float daylight = solar.light;

    // Lamps and chunks are culled before the sky is drawn. Use *this* camera
    // and draw origin, and unit plane normals so a radius is in blocks even
    // at 30-degree FOV. D3D's near half-space is clip.z >= 0.
    const float fieldOfView = (m_player->m_entityData.binaryToggles.sneaking ? 30.f : 50.f) * .01745329252f;
    const float aspect = -float(m_windowWidth) / float((std::max)(1, m_windowHeight));
    const float countryReach = float(country_view::sight(m_options.renderDistance));
    plasma::Matrix<float> skyProjection;
    skyProjection.setPerspective(fieldOfView, aspect, .1f, (std::max)(2000.f, countryReach + 420.f));
    const auto clip = skyProjection * m_viewMatrix;
    for (int i = 0; i < 4; ++i) {
        m_frustum[0][i] = clip(3,i) + clip(0,i);
        m_frustum[1][i] = clip(3,i) - clip(0,i);
        m_frustum[2][i] = clip(3,i) + clip(1,i);
        m_frustum[3][i] = clip(3,i) - clip(1,i);
        m_frustum[4][i] = clip(2,i);
        m_frustum[5][i] = clip(3,i) - clip(2,i);
    }
    for (auto &plane : m_frustum) {
        const float length = std::sqrt(plane[0]*plane[0] + plane[1]*plane[1] + plane[2]*plane[2]);
        if (length > 0.f) plane /= length;
    }

    // The chunks whose new meshes are complete: a remesh shares its time stamp with the other chunks
    // of the same pass, and a pass is shown only when none of its chunks is still waiting.
    auto &retired=terrain_screen::retired();
    retired.drain();
    std::map<int, int> pending;
    const bool walkingView=m_world.m_livingGeography && !m_world.getName().empty() && !m_mapOpen &&
        !m_drawPlayerOnly && !m_startScreen->isVisible() && !worldChangePending();
    const auto cone=stream_sight::View::camera(m_cameraRotation[2],m_cameraRotation[0],m_cameraRotation[1],
        float(m_windowWidth)/(std::max)(1,m_windowHeight),BlocksPerChunk*.5f);
    const float maximum=(std::max)(.0001f, m_viewRadius-22.4f);
    float visibleSquared=maximum*maximum;
    const float baseX=float(Fixed(m_chunkOrigin[0]*BlocksPerChunk+BlocksPerChunk/2)-m_cameraPosition[0]);
    const float baseY=float(Fixed(m_chunkOrigin[1]*BlocksPerChunk+BlocksPerChunk/2)-m_cameraPosition[1]);
    // Reuse the existing frame-cohort scan. Each wrapped slot is queried once.
    // This runs after camera input, including a turn or teleport in this frame.
    int rowIndex=stream_sight::wrappedSlot(m_chunkOrigin[1],m_viewDistance);
    const int firstColumn=stream_sight::wrappedSlot(m_chunkOrigin[0],m_viewDistance);
    for (int y=m_chunkOrigin[1];y<m_chunkOrigin[1]+m_viewDistance;++y) {
        int column=firstColumn;
        Chunk *row=m_chunks+rowIndex*m_viewDistance;
        const float dy=baseY+(y-m_chunkOrigin[1])*BlocksPerChunk;
        if (++rowIndex==m_viewDistance) rowIndex=0;
        for (int x=m_chunkOrigin[0];x<m_chunkOrigin[0]+m_viewDistance;++x) {
            Chunk &chunk=row[column];
            if (++column==m_viewDistance) column=0;
            EnterCriticalSection(&chunk.lock);
            if(chunk.retireFront) {
                if(!chunk.chunkBuffers.empty())++traceFrame.retired;
                retired.take(chunk.chunkBuffers,chunk.plants);
                chunk.lampPlants=0;
                chunk.drawPosition={-1,-1};
                chunk.publishedMesh.store(0,std::memory_order_relaxed);
                chunk.retireFront=false;
            }
            // Keep each edit atomic, including large town floor swaps. Stage
            // uploads over several frames, then publish the whole ready set.
            if(chunk.remeshTime) {
                if(chunk.needsRemesh)++pending[chunk.remeshTime];
                else for(const auto *fresh:chunk.newChunkBuffers)
                    if(!fresh->uploaded()){++pending[chunk.remeshTime];break;}
            }
            LeaveCriticalSection(&chunk.lock);
            if (!walkingView || visibleSquared<=0.f || x<0 || y<0 || x>=ChunksPerWorld || y>=ChunksPerWorld ||
                chunk.hasPublishedMesh(x,y)) continue;
            const float dx=baseX+(x-m_chunkOrigin[0])*BlocksPerChunk;
            const float edgeSquared=stream_sight::nearEdgeSquared(dx,dy,BlocksPerChunk*.5f);
            if (edgeSquared<visibleSquared && cone.sees(dx,dy,edgeSquared)) visibleSquared=edgeSquared;
        }
    }
    const float ready=(std::max)(.0001f,std::sqrt(visibleSquared));
    if (!walkingView) m_visibleTerrainSight=m_loadedMeshRadius;
    else if (m_waitNode->isVisible() || ready<=m_visibleTerrainSight) m_visibleTerrainSight=ready;
    else m_visibleTerrainSight+=(ready-m_visibleTerrainSight)*(1.f-std::exp(-.004f*m_frameMilliseconds));
    if (m_firstStreet.sight) {
        const bool atApproach=std::abs(int(m_cameraPosition[0])-m_firstStreet.x)<=40 &&
                              std::abs(int(m_cameraPosition[1])-m_firstStreet.y)<=40;
        const bool facingGate=cone.forwardX*m_firstStreet.dx+cone.forwardY*m_firstStreet.dy>.985f;
        m_streetCameraCovered=walkingView && atApproach && facingGate && m_visibleTerrainSight>=m_firstStreet.opticalRange(maximum);
    }
    // 2.2.17 (the player: the gate's lights "flash breifly", "The staircase light is still there with no
    // source"): a window's daylight switched on and off with each 450 ms study (WindowLight.inl, which
    // now also counts only real windows); it now fades in over about half a second and out over a
    // third, each opening followed within 3 blocks.
    {
        struct ShownWindow { plasma::Vector<3,Fixed> sill, targetSill; float strength=0.f,target=0.f; };
        static std::vector<ShownWindow> shownWindows;
        static const World *windowWorld=nullptr;
        if(windowWorld!=&m_world || m_mapOpen || m_drawPlayerOnly) { shownWindows.clear(); windowWorld=&m_world; }
        for(auto &shown:shownWindows) shown.target=0.f;
        if(walkingView && m_player && daylight>.025f) {
            for(const auto &opening:readRoomWindows(m_world,*m_player)) {
                if(opening.strength<=0)continue;
                ShownWindow *match=nullptr;
                for(auto &shown:shownWindows)
                    if(plasma::Vector<3,float>(shown.sill-opening.sill).squaredLength()<9.f) { match=&shown; break; }
                if(!match) {
                    if(shownWindows.size()>=6)continue;
                    shownWindows.push_back(ShownWindow{});
                    match=&shownWindows.back();
                    match->sill=match->targetSill=opening.sill;
                }
                if(opening.strength>match->target) { match->target=opening.strength; match->targetSill=opening.sill; }
            }
        }
        const float windowMs=(std::min)(50.f,(std::max)(0.f,float(m_frameMilliseconds)));
        const float rise=1.f-std::exp(-windowMs/450.f),fall=1.f-std::exp(-windowMs/300.f);
        for(auto &shown:shownWindows) {
            shown.strength+=(shown.target-shown.strength)*(shown.target>shown.strength?rise:fall);
            // Following a neighbouring window sample must not teleport the
            // light pool two blocks along the ceiling.
            for(int axis=0;axis<3;++axis) shown.sill[axis]+=(shown.targetSill[axis]-shown.sill[axis])*rise;
        }
        shownWindows.erase(std::remove_if(shownWindows.begin(),shownWindows.end(),
            [](const ShownWindow &shown){return shown.target<=0.f && shown.strength<.01f;}),shownWindows.end());
        for(const auto &shown:shownWindows) {
            FrameLight window;
            window.position=shown.sill;
            // 2.2.18 (the player: "The insides of houses are super dark now"): a window's daylight is a little wider
            // and brighter (14 blocks at .80/.84/.90, was 12.5 at .69/.74/.83), still the sky's cool white.
            window.radius=14.f;
            window.color=plasma::Vector<3,float>(.80f,.84f,.90f)*(shown.strength*daylight);
            window.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-window.position).squaredLength();
            lights.push_back(window);
        }
    }
    // 2.2.17 (white flashes "when stuff is generating"): outdoors() says no while the camera's column is
    // not loaded, and for that moment the far country, the outdoor fog and the plant and creature
    // ranges all switched to the indoor ones (the horizon gone, the fog to the nearest unmeshed chunk).
    // An unloaded column keeps the last answer.
    // The menu world's title view (2.2.222f): its sky is kept clear and no cloud stands beside its camera.
    const bool menuVista=menu_backdrop::live().load(std::memory_order_relaxed) && m_world.m_livingGeography &&
        m_world.getName().empty() && !m_mapOpen && !m_drawPlayerOnly && !worldChangePending();
    bool surfaceView=walkingView && country_horizon::outdoors(m_world,m_cameraPosition);
    {
        static bool lastSurface=false;
        if(walkingView && !m_world.getField(int(m_cameraPosition[0]),int(m_cameraPosition[1]))) surfaceView=lastSurface;
        lastSurface=surfaceView;
    }
    // A missing mesh to one side no longer hides complete buildings elsewhere.
    // Keep the measured contiguous surround for arrival and personal map sight.
    const float range=(walkingView?m_viewRadius:m_visibleTerrainSight)+22.4f;
    // The ash country is quieter: songbirds call about a third as often, fading
    // in with the same border blend that changes its sky.
    const float ashHush=m_world.m_livingGeography?wollay::ashHorizon(m_world.m_generationSeed,
        int(m_cameraPosition[0]),int(m_cameraPosition[1]),m_world.m_compactSettlements,true):0.f;
    const int birdOdds=10+int(22.f*ashHush);
    // 2.2.9: the plant voices follow the sky. Crickets need real darkness (insectNight, 0 above
    // daylight .45, 1 below .12, smoothstep between); songbirds fade out into dusk and owls fade out
    // toward dawn, instead of switching at 21:00 and 6:00. Below ground (a living world's caves,
    // mines and town depths) no surface plant is heard; under a roof the crickets are muffled like
    // the birds (playSound).
    const bool plantsUnderground=m_world.m_livingGeography && !m_world.getName().empty() &&
        !country_horizon::outdoors(m_world,m_cameraPosition);
    const auto smoothRamp=[](float t){t=(std::min)(1.f,(std::max)(0.f,t));return t*t*(3.f-2.f*t);};
    const float insectNight=plantsUnderground?0.f:smoothRamp((.45f-daylight)/.33f);
    const float insectVolume=(m_player && m_player->m_ecoCovered)?.43f:1.f;
    const float birdVolume=plantsUnderground?0.f:smoothRamp(daylight/.3f);
    const float owlVolume=plantsUnderground?0.f:smoothRamp((.45f-daylight)/.3f);
    waterfall_air::tick(*this); // great falls: spray, mist and roar (WaterfallAir.inl)
    // Budget upload time as well as vertex count. Always allow the first
    // upload, even when a single dense chunk exceeds the entire budget.
    using UploadClock=std::chrono::steady_clock;
    UploadClock::duration timeUploading{};
    int chunkUploadVertices = 0, chunkUploads = 0;
    NOVA_SPAN(ChunkScan);
    for (int x = m_chunkOrigin[0]; x < m_chunkOrigin[0] + m_viewDistance; x++) {
        for (int y = m_chunkOrigin[1]; y < m_chunkOrigin[1] + m_viewDistance; y++) {
            if (x < 0 || y < 0 || x >= ChunksPerWorld || y >= ChunksPerWorld)
                continue;
            Chunk *chunk = &m_chunks[(y % m_viewDistance) * m_viewDistance + x % m_viewDistance];
            EnterCriticalSection(&chunk->lock);
            if (!chunk->retireFront && chunk->position==plasma::Vector<2,int>(x,y) && !chunk->needsRemesh) {
                bool uploadable = !chunk->remeshTime || pending.find(chunk->remeshTime)==pending.end();
                if (chunk->newChunkBuffers.size() != 0) {
                    int waiting = 0;
                    for (const ChunkBuffer *fresh : chunk->newChunkBuffers)
                        if (!fresh->uploaded()) waiting += fresh->vertexCount;
                    if (waiting && chunkUploads && (chunkUploads>=10 || chunkUploadVertices+waiting>160000 ||
                                                    timeUploading>=std::chrono::microseconds(1400)))
                        uploadable = false; // next frame; the old mesh keeps drawing meanwhile
                    else if (waiting) {
                        NOVA_SCOPE(ChunkUpload);
                        const auto startUpload=UploadClock::now();
                        ++chunkUploads;
                        chunkUploadVertices += waiting;
                        bool ok = true;
                        for (ChunkBuffer *fresh : chunk->newChunkBuffers)
                            ok = fresh->upload(m_device) && ok;
                        timeUploading+=UploadClock::now()-startUpload;
                        if (!ok) {
                            // A failed buffer (device lost, out of memory): drop the mesh and
                            // mesh the chunk again later, as a failed upload on the chunk thread did.
                            for (auto *failed : chunk->newChunkBuffers) delete failed;
                            chunk->newChunkBuffers.clear();
                            chunk->needsRemesh = true;
                            uploadable = false;
                        }
                    }
                }
                if (uploadable && chunk->newChunkBuffers.size() != 0) {
                    NOVA_SCOPE(ChunkPublish);
                    ::cube::nova_perf::countPublish();
                    chunk->chunkBuffers.swap(chunk->newChunkBuffers);
                    ++traceFrame.published;
                    chunk->drawPosition=chunk->position;
                    chunk->boundsMin=chunk->nextMin; chunk->boundsMax=chunk->nextMax;
                    chunk->center=(chunk->boundsMin+chunk->boundsMax)*Fixed(.5);
                    chunk->radius=plasma::Vector<3,float>(chunk->center-chunk->boundsMax).length()*1.5f;
                    chunk->remeshTime=0;
                    chunk->plants.swap(chunk->newPlants);
                    retired.take(chunk->newChunkBuffers,chunk->newPlants);
                    chunk->lampPlants=0;
                    for (const Plant &grown : chunk->plants)
                        if (grown.flags & (1 << PlantFlagEmissive)) ++chunk->lampPlants;
                    chunk->publishedMesh.store(Chunk::meshKey(chunk->position[0],chunk->position[1]),
                                               std::memory_order_relaxed);
                }
            }
            if (chunk->drawPosition!=plasma::Vector<2,int>(x,y)) {
                LeaveCriticalSection(&chunk->lock);
                continue;
            }
            {
                plasma::Vector<3, Fixed> offset = chunk->center - m_cameraPosition;
                chunk->squaredCameraDistance = (float)offset.dot(offset);
            }
            if (!chunk->chunkBuffers.empty() &&
                isBoxVisible(chunk->boundsMin, chunk->boundsMax, range + BlocksPerChunk))
                visibleChunks.push_back(chunk);
            // The player, 2026-12-06: "The new render distance is perfect, but now the game is running at a
            // lower framerate." At the full reach this pass walked every plant of 4,356 chunks each
            // frame, looking for lamps to light and for the birds and crickets within 64 blocks. A
            // chunk with no lamp that is further off than that has neither, so its list is not walked.
            if (chunk->lampPlants == 0 && chunk->squaredCameraDistance >= (64.0f + BlocksPerChunk) * (64.0f + BlocksPerChunk)) {
                LeaveCriticalSection(&chunk->lock);
                continue;
            }
            // Patch 731 (the player, 2026-12-09: "the frame rate in grand cities is absolutely garbage"): a capital hangs
            // thousands of lamps, and every one in view out to the horizon was given a pool of light each frame
            // (up to 4,600 of them, each weighed against every chunk). A lamp's 15-block pool is a few pixels
            // across at 300 blocks, so past that it casts none (its own glow is still drawn), and from 240 the
            // pool dims away so that none is seen to go out.
            const float lampReach = 300.f, lampDim = 240.f;
            if (chunk->squaredCameraDistance >= (lampReach + 17.f + BlocksPerChunk) * (lampReach + 17.f + BlocksPerChunk)) {
                LeaveCriticalSection(&chunk->lock);
                continue;
            }
            int phase = 0;
            for (std::list<Plant>::iterator plant = chunk->plants.begin(); plant != chunk->plants.end(); ++plant) {
                // The lamps light their surroundings, flickering (the radius 15 +- 0.5 blocks, 0.01 radians per
                // millisecond, each lamp 33 radians on).
                const bool lit=(plant->flags & (1 << PlantFlagEmissive)) && burningPlantLamp(m_world,*plant);
                const bool beam=plant->flags&(1<<PlantFlagNeedsLitBracket);
                auto wick=plant->position;
                if(lit && beam) wick[2]+=Fixed(8.5f*plant->scale);
                else if(lit && plant->type==PlantLantern02 && m_plantSprites[PlantLantern02]) {
                    auto *lantern=m_plantSprites[PlantLantern02];
                    wick[2]+=Fixed(shore::lanternGlassHeight(lantern->sizeZ(),plant->scale));
                }
                // Cull around the wick, including the maximum night expansion
                // of the 15.5-block pool. The floor anchor can be out of view.
                if (lit && isSphereVisible(wick, 17.f, (std::min)(range, lampReach) + 17.f)) {
                    phase += 33;
                    FrameLight light;
                    light.position=wick;
                    // 2.2.17: in a living world each lamp's flicker phase is its own place's, not its
                    // order among the lamps in view (a lamp leaving the view shifted every later one).
                    const float flickerPhase=m_world.m_livingGeography?
                        float((unsigned(int(plant->position[0]))*73856093u^unsigned(int(plant->position[1]))*19349663u)%6283u)*.001f:
                        (float)phase;
                    light.radius = cos((float)m_world.m_clock * 0.01f + flickerPhase) * 0.5f + 15.0f;
                    plasma::Vector<3, Fixed> offset = m_cameraPosition - light.position;
                    light.distanceSquared = (float)offset.dot(offset);
                    light.color = plant->color;
                    light.shoreLamp=plant->type==PlantLantern02;
                    if(light.shoreLamp && m_world.m_livingGeography && !(plant->flags&(1<<PlantFlagUndergroundLamp)))
                        light.radius*=.81f;
                    if (plant->type==PlantLantern02 && !(plant->flags&(1<<PlantFlagUndergroundLamp)))
                        light.color*=1.f-daylight*.5f;
                    if(beam) {
                        light.radius=10.5f;
                        light.color=plasma::Vector<3,float>(.82f,.52f,.26f)*(1.f-daylight*.26f);
                    }
                    // 2.2.16 (the player: "lanterns are also way too bright"): a lantern lights a smaller,
                    // softer pool in a living world (x.82 radius, x.80 colour); it may cast the fire
                    // shadows (NovaShadows.inl).
                    // 2.2.17 (the player: "most light sources are still too bright"): x.74 radius, x.66 colour.
                    // 2.2.18 (the player: "Its mid day and I dont like how it feels like theres a yellow filter
                    // everything, especially when I'm in the village"; "outside and campfires are really good-
                    // they could maybe be a bit brighter"; "The lights are too dim inside"): out in the open a
                    // lantern (or one under an eave) is x.78 radius and x.73 colour, but by day its warm pool
                    // fades to 30% at noon (the village's wall brackets and lanterns laid an orange wash over
                    // the street in sunlight); inside under a house roof it keeps its light by day and is
                    // x.80 radius, x.84 colour; under rock (caves, the depths) as 2.2.17.
                    if(m_world.m_livingGeography) {
                        const int roof=(plant->flags&(1<<PlantFlagUndergroundLamp))?1:lampRoof(m_world,light.position);
                        if(roof==0 || roof==3) {
                            const float before=beam?1.f-daylight*.26f:plant->type==PlantLantern02?1.f-daylight*.5f:1.f;
                            // 2.2.19 (the sun "still way too yellow"): 10% at noon (2.2.18 30%).
                            light.radius*=.78f; light.color*=.73f*(1.f-.90f*daylight)/(std::max)(.05f,before);
                        } else if(roof==2 && !beam) {
                            // 2.2.20 (the player: "The insides of buildings are still super dim"): a lantern
                            // under a house roof lights its room: its full 15-block reach (it hangs high in
                            // a hall: 9 blocks over the guild's floor, where x.80 of the shore lamps' x.81
                            // left nothing on the tables), x.84 colour at night and 60% of that at noon (the
                            // room's daylight carries the day: WorldVertexShader roomFill), and none of the
                            // shore lamp's day fade (x(1 - .5 x daylight)).
                            const float before=plant->type==PlantLantern02?1.f-daylight*.5f:1.f;
                            if(light.shoreLamp) light.radius/=.81f;
                            light.radius*=.98f;
                            light.color*=.84f*(1.f-.40f*daylight)/(std::max)(.05f,before);
                        } else {
                            light.radius*=roof==2?.80f:.74f; light.color*=roof==2?.84f:.66f;
                        }
                    }
                    light.steady=true;
                    if (light.distanceSquared > lampDim * lampDim)
                        light.color *= std::clamp((lampReach - std::sqrt(light.distanceSquared)) / (lampReach - lampDim), 0.f, 1.f);
                    lights.push_back(light);
                }
                // The plants within 64 blocks call: birds in types 61..63 by day, owls in type 61 at night,
                // crickets in types 0..4 from noon to midnight: a bird or owl each second with a chance of one in
                // ten, at volume 0.1 and pitch 0.9..1.1 (owls 0.5..0.7), a cricket every five seconds with one in
                // 70, at volume 0.05.
                // Patch 712: the birds, owls and crickets of trees and grass keep quiet while the listener is
                // under rock (a dungeon's groves carried the surface trees' bird calls into the cave).
                if (4096.0f > chunk->squaredCameraDistance && !m_fieldSoundscape.underground) {
                    int clock = m_world.m_clock;
                    if (solar.light >= .45f) {
                        if (plant->type == PlantBirdAndOwlEmitter) {
                            if (callPeriod(plant->position, clock, 1000) !=
                                    callPeriod(plant->position, clock + m_frameMilliseconds, 1000) &&
                                rand() % birdOdds == 0 && !mawHush(m_world, plant->position))
                                playSound(SoundBird1, plant->position, 0.1f * birdVolume, rand() * 0.2f / float(RAND_MAX) + 0.9f);
                            continue;
                        }
                        if (plant->type == PlantBird2Emitter) {
                            if (callPeriod(plant->position, clock, 1000) !=
                                    callPeriod(plant->position, clock + m_frameMilliseconds, 1000) &&
                                rand() % birdOdds == 0 && !mawHush(m_world, plant->position))
                                playSound(SoundBird2, plant->position, 0.1f * birdVolume, rand() * 0.2f / float(RAND_MAX) + 0.9f);
                            continue;
                        }
                        if (plant->type == PlantBird3Emitter) {
                            if (callPeriod(plant->position, clock, 1000) !=
                                    callPeriod(plant->position, clock + m_frameMilliseconds, 1000) &&
                                rand() % birdOdds == 0 && !mawHush(m_world, plant->position))
                                playSound(SoundBird3, plant->position, 0.1f * birdVolume, rand() * 0.2f / float(RAND_MAX) + 0.9f);
                            continue;
                        }
                    } else if (plant->type == PlantBirdAndOwlEmitter) {
                        if (callPeriod(plant->position, clock, 1000) !=
                                callPeriod(plant->position, clock + m_frameMilliseconds, 1000) &&
                            rand() % 10 == 0 && !mawHush(m_world, plant->position)) {
                            float speed = rand() * 0.2f / float(RAND_MAX) + 0.5f;
                            playSound(rand() % 2 + SoundOwl1, plant->position, 0.1f * owlVolume, speed);
                        }
                        continue;
                    }
                    // 2.2.9: Alpha let the crickets call from noon to midnight, so they sang through the
                    // whole afternoon. They now follow the sky's darkness (insectNight): silent while the
                    // daylight is above .45 (until about 19:30, from about 6:30), rising to full chorus by
                    // .12 (about 21:15 to 4:45). Both how many call and how loud fade together. A call
                    // period's own hash decides whether a cricket joins, so the chorus thins evenly.
                    if (insectNight > 0.f && (plant->type == PlantGrass || plant->type == PlantGrass2 ||
                        plant->type == PlantGrass3 || plant->type == PlantFlowers2 || plant->type == PlantFlowers)) {
                        const int period = callPeriod(plant->position, clock + m_frameMilliseconds, 5000);
                        if (callPeriod(plant->position, clock, 5000) != period) {
                            const unsigned join = (unsigned(int(plant->position[0])) * 73856093u) ^
                                                  (unsigned(int(plant->position[1])) * 19349663u) ^
                                                  (unsigned(period) * 83492791u);
                            if (float((join >> 8) % 1000u) < insectNight * 1000.f && rand() % 70 == 0) {
                                const bool grass = plant->type == PlantGrass || plant->type == PlantGrass2 ||
                                                   plant->type == PlantGrass3;
                                playSound(grass ? SoundCricket1 : SoundCricket2, plant->position, 0.05f * insectVolume,
                                          rand() * 0.2f / float(RAND_MAX) + 0.9f);
                            }
                        }
                    }
                }
            }
            LeaveCriticalSection(&chunk->lock);
        }
    }
    NOVA_SPAN_END(ChunkScan);

    // While "Please wait..." shows, only the interface is drawn, without the start menu's screens.
    if (m_waitNode->isVisible()) {
        bool startScreenVisible = m_startScreen->isVisible();
        bool characterCreationScreenVisible = m_characterCreationScreen->isVisible();
        bool characterListScreenVisible = m_characterListScreen->isVisible();
        bool worldListScreenVisible = m_worldListScreen->isVisible();
        bool worldCreationScreenVisible = m_worldCreationScreen->isVisible();
        m_startScreen->setVisible(false);
        m_characterCreationScreen->setVisible(false);
        m_characterListScreen->setVisible(false);
        m_worldListScreen->setVisible(false);
        m_worldCreationScreen->setVisible(false);
        m_gameScreen->setVisible(false);
        m_engine->drawWindow();
        nova::hud(this);
        m_startScreen->setVisible(startScreenVisible);
        m_characterCreationScreen->setVisible(characterCreationScreenVisible);
        m_characterListScreen->setVisible(characterListScreenVisible);
        m_worldListScreen->setVisible(worldListScreenVisible);
        m_worldCreationScreen->setVisible(worldCreationScreenVisible);
        m_device->EndScene();
        m_world.leaveRegions();
        return;
    }

    // The sky and the light: bluish under water.
    plasma::Vector<4, float> tint(1.0f, 1.0f, 1.0f, daylight);
    bool underwater =
        m_world.getBlock(m_cameraPosition[0], m_cameraPosition[1], m_cameraPosition[2], 0).blockType() == BlockWater;
    if (underwater)
        tint = plasma::Vector<4, float>(.63f, .86f, .92f, daylight);
    // 2.2.14 (the player: "walking down the dungeon stairs, the bottom of the steps was bright blue until it
    // loaded. It should be a dark black shadow that slowly fades into view as you descend"): below the
    // ground under rock (at least five solid blocks over the camera, trees aside, and the camera under
    // its column's ground) the space with no mesh yet is not the sky. buried rises from 0 three blocks
    // under the ground to 1 ten blocks further down, eased over about half a second; it darkens the
    // sky and the fog towards black and draws no sun, moon, stars, clouds or far country. The town
    // floors' own palette (cavernAir) and the floor skies are unchanged.
    float buried=0.f;
    {
        static float eased=0.f;
        // 2.2.17 (the player: "The white flashes still appear when stuff is generating"): while the camera's
        // column or zone is not loaded yet (generating, or streamed back in) nothing here can be known,
        // and 2.2.16 then wanted 0, so under rock the sky and fog eased toward the day's (and the lamps
        // toward day size) until the zone arrived. The last known depth is now held instead.
        static float heldWanted=0.f;
        float wanted=0.f;
        const bool columnKnown=m_world.getField(int(m_cameraPosition[0]),int(m_cameraPosition[1]))!=nullptr &&
            m_world.zone(int(m_cameraPosition[0])/BlocksPerZone,int(m_cameraPosition[1])/BlocksPerZone)!=nullptr;
        if(!m_drawPlayerOnly && !m_mapOpen && !underwater && !columnKnown) {
            wanted=heldWanted;
        } else if(!m_drawPlayerOnly && !m_mapOpen && !underwater) {
            const float camZ=float(m_cameraPosition[2].raw)/65536.f;
            const int cz=int(std::floor(camZ));
            if(const Field *column=m_world.getField(int(m_cameraPosition[0]),int(m_cameraPosition[1]))) {
                int solid=(std::max)(0,column->m_baseZ-(cz+1));
                for(int i=(std::max)(0,cz+1-column->m_baseZ);i<column->m_size && solid<3;++i) {
                    const Block &b=column->m_blocks[i];
                    if(b.isSolid() && b.blockType()!=BlockLeaves && b.blockType()!=BlockTree)++solid;
                }
                const float depth=float(column->m_groundZ-3)-camZ;
                if(solid>=3 && depth>0.f)wanted=(std::min)(1.f,depth/10.f);
            }
            // 2.2.16 (the player: "I can see the blue light on the stairs if I look up from the bottom"): the
            // tower stair is a cut open to the sky, so no rock lies over a camera on its treads and the
            // sky kept its day blue. Down the stair's lane the sky darkens with the depth under the
            // grade: from 3 blocks down to fully dark 17 blocks down (the stair veil below darkens the
            // view down; this, and the shaft cover after the shadows, the view up).
            const int zoneX=int(m_cameraPosition[0])/BlocksPerZone,zoneY=int(m_cameraPosition[1])/BlocksPerZone;
            if(const Zone *lane=m_world.zone(zoneX,zoneY)) {
                if(lane->m_cavernLandscape && lane->m_depthTownX>=0 && lane->m_depthPlan.count>0) {
                    namespace S=caverns::grand_stair;
                    const bool north=mine_country::northernTown(lane->m_depthTownY);
                    const float camX=float(m_cameraPosition[0]-Fixed(lane->m_depthTownX));
                    const float camY=float(m_cameraPosition[1]-Fixed(lane->m_depthTownY));
                    const float along=north?camY:-camY;
                    const float under=float(lane->m_depthGrade-3)-camZ;
                    if(std::fabs(camX)<=40.f && along>=float(S::Head-30) && along<=float(S::Foot+S::Reach) && under>0.f)
                        wanted=(std::max)(wanted,(std::min)(1.f,under/14.f));
                }
            }
        }
        if(columnKnown || m_drawPlayerOnly || m_mapOpen || underwater) heldWanted=wanted;
        // 2.2.16: a frame after a freeze counts at most 50 ms (no jump).
        const float step=(std::min)(1.f,(std::max)(0.f,(std::min)(50.f,float(m_frameMilliseconds)))/500.f);
        eased+=(wanted-eased)*step;
        if(std::fabs(eased-wanted)<.002f)eased=wanted;
        buried=eased;
    }
    shadows::off(m_device);   // 2.2.16: no shadow terms until the world pass's shadows::prepare
    rope_sway::off(m_device); // 2.2.17b: nor any rope sway until rope_sway::set
    fx::begin();              // 2.2.16: the frame's fires, gathered by the object lights below
    m_shader->setWhite(0.0f);
    m_shader->setMaterialColor(tint);
    m_shader->setAlpha(1.0f);
    plasma::Vector<4, float> skyColor0;
    plasma::Vector<4, float> skyColor1;
    plasma::Vector<4, float> skyColor2;
    plasma::Vector<4, float> frontLight;
    plasma::Vector<4, float> backLight;
    plasma::Vector<4, float> fogColor;
    NOVA_SPAN(SkyGrade);
    m_world.lighting(m_cameraPosition, skyColor0, skyColor1, skyColor2, frontLight, backLight, fogColor);
    if (m_player && wollay::campDream(m_world,*m_player)) {
        skyColor0=plasma::Vector<4,float>(.07f,.09f,.22f,1.f);
        skyColor1=plasma::Vector<4,float>(.16f,.32f,.41f,1.f);
        skyColor2=plasma::Vector<4,float>(.47f,.43f,.64f,1.f);
        fogColor=skyColor1; backLight=skyColor2;
    }
    const auto skyState=m_world.m_hasMarketWard ? sky::at(m_world.m_generationSeed,m_world.m_day,m_world.m_time) : sky::Sky{};
    const int weatherX=int(m_cameraPosition[0]),weatherY=int(m_cameraPosition[1]);
    const bool openCountry=m_world.m_livingGeography && !underwater && !m_mapOpen &&
        !m_drawPlayerOnly && !(m_player && wollay::campDream(m_world,*m_player));
    const int realmFloor=walkingView && openCountry?wollay::realms::atZone(m_world,weatherX/256,weatherY/256):0;
    const float ashAir=openCountry && !realmFloor?wollay::ashHorizon(m_world.m_generationSeed,weatherX,weatherY,
        m_world.m_compactSettlements,true):0.f;
    auto lightWash=[&](plasma::Vector<4,float> &original,float strength,
                       plasma::Vector<3,float> noon,plasma::Vector<3,float> midnight) {
        for(int k=0;k<3;++k) {
            const float target=midnight[k]+(noon[k]-midnight[k])*daylight;
            original[k]+=(target-original[k])*strength;
        }
    };
    if(ashAir>0.f) {
        const float rim=4.f*daylight*(1.f-daylight);
        lightWash(skyColor0,ashAir,{.43f,.40f,.49f},{.070f,.096f,.178f});
        lightWash(skyColor1,ashAir,{.30f,.31f,.40f},{.041f,.058f,.125f});
        lightWash(skyColor2,ashAir,{.59f,.51f,.49f},{.073f,.085f,.141f});
        skyColor2[0]+=.14f*rim*ashAir;
        lightWash(frontLight,ashAir*.82f,{.73f,.66f,.67f},{.12f,.16f,.27f});
        lightWash(backLight,ashAir*.80f,{.42f,.42f,.53f},{.08f,.12f,.22f});
        lightWash(fogColor,ashAir*.90f,{.45f,.41f,.49f},{.077f,.099f,.17f});
    }
    // 2.2.9: the weather clock counts whole game minutes (six real seconds each), so the rain and the
    // cloud bank changed in steps: every six seconds each cloud jumped in height and width (the
    // overcast lowers and widens them) and the rain fog moved. The renderer now blends this minute's
    // value into the next one's by the minute's elapsed fraction. The server's shelter and market
    // thresholds still read the whole-minute values.
    const int nextTime=m_world.m_time+60000;
    const auto nextSky=m_world.m_hasMarketWard ? (nextTime>=24*World::MillisecondsPerHour ?
        sky::at(m_world.m_generationSeed,m_world.m_day+1,nextTime-24*World::MillisecondsPerHour) :
        sky::at(m_world.m_generationSeed,m_world.m_day,nextTime)) : sky::Sky{};
    const float minuteFraction=float(((m_world.m_time%60000)+60000)%60000)/60000.f;
    const bool sealedVault=(m_world.m_vigil && m_player && vigil::vault(vigil::where(m_player->m_entityData.position)));
    // The local chart is a translucent overlay over the same sky.
    const int ashLand=m_world.m_vigil&&m_player&&!m_drawPlayerOnly?vigil::where(m_player->m_entityData.position):-1;
    const bool authoredWeather=vigil::valid(ashLand);
    if(authoredWeather) {
        daylight=ashLand==9||ashLand==10||ashLand==17?.12f:ashLand==1||sealedVault?.31f:
            ashLand==2||ashLand==18?.86f:ashLand==29?.52f:.63f;
    }
    const float drizzleNow=!sealedVault && !underwater && !m_mapOpen && m_world.m_hasMarketWard?
        sky::rainfall(skyState,m_world.m_generationSeed,weatherX,weatherY):0.f;
    const float drizzleNext=!sealedVault && !underwater && !m_mapOpen && m_world.m_hasMarketWard?
        sky::rainfall(nextSky,m_world.m_generationSeed,weatherX,weatherY):0.f;
    const float drizzle=authoredWeather?
        vigil::weather(*m_world.m_vigil,ashLand):
        drizzleNow+(drizzleNext-drizzleNow)*minuteFraction;
    // 2.2.222f: without a market ward (the menu world) there is no weather calendar, and the cloud
    // bank was read from an empty one (day 0, midnight): by the seed, some menu worlds stood under a
    // full grey overcast. No calendar, no front.
    const float cloudBank=authoredWeather?(ashLand==2?.37f:ashLand==0?.66f:ashLand==19?.92f:
        ashLand==1||sealedVault||ashLand==9||ashLand==10?.01f:ashLand==21||ashLand==29?.75f:.46f):
        openCountry && m_world.m_hasMarketWard?
        sky::cloudBank(skyState,m_world.m_generationSeed,weatherX,weatherY,drizzleNow)*(1.f-minuteFraction)+
        sky::cloudBank(nextSky,m_world.m_generationSeed,weatherX,weatherY,drizzleNext)*minuteFraction:0.f;
    // Each land family and region mood grades the clear sky; an overcast below still greys it.
    {
        NOVA_SCOPE(RegionLight);
        // NOVA_DISABLE=region_light surveys as closed air: the grade, haze and plant tint stay neutral.
        // 2.2.222f: the title view keeps the clear neutral air (no land's haze shortens its sight).
        region_light::survey(*this,daylight,NOVA_ON(RegionLight) && openCountry && !menuVista,drizzle);
        region_light::gradeSky(daylight,m_world.m_time<12*World::MillisecondsPerHour,
                               skyColor0,skyColor1,skyColor2,frontLight,backLight,fogColor);
    }
    // 2.2.19 (the player: "The light cast by the sun is still way too yellow"): 2.2.18's white balance ran only
    // from about 08:15 to 15:45 (full) and was gone by 07:20 and 16:40, while Alpha's day light blends
    // toward its yellow dusk sun (1, .9, .6) all through the morning and afternoon and the 2.2.16 rose
    // twilight only takes over from about 06:35 and 17:25: three game hours a day of plainly yellow sun,
    // about a third of the daylight. The balance now runs here, before the twilight, so it covers the
    // whole day down to the twilight's own colours (full while Alpha's day curve is at .78 or more, about
    // 07:35 to 16:25, gone at .66, where the twilight is nearly full); the twilight then blends from a
    // white day light into its rose and violet instead of from the yellow. The targets are neutral: the
    // sun (1, 1, .985), the sky's ambient (Alpha's fogColor, which becomes the terrain ambient and the
    // clouds' fill) a sky-cool (.975, 1, 1.03), the back light (.93, .99, 1.07). Each keeps its
    // brightness. Not in the ash country, the fire lands or a red moon; caverns and floors set their own.
    float dayBalance=0.f;
    if(openCountry && !underwater) {
        const float worldDay=solar.light;
        const float clear=std::clamp((worldDay-.66f)/.12f,0.f,1.f);
        const float fire=std::clamp(m_world.blendedFirelands(weatherX,weatherY),0.f,1.f);
        const float redMoon=skyState.weather==sky::Weather::RedMoon?std::clamp(skyState.intensity,0.f,1.f):0.f;
        dayBalance=clear*clear*(3.f-2.f*clear)*(1.f-buried)*(1.f-ashAir)*(1.f-fire)*(1.f-redMoon);
        auto whiten=[&](plasma::Vector<4,float> &c,const float *hue,float amount,bool warmOnly) {
            const float level=.30f*c[0]+.55f*c[1]+.15f*c[2];
            if(!(level>.0001f) || amount<=0.f) return;
            float t=amount;
            if(warmOnly) t*=std::clamp(((c[0]-c[2])/level-(hue[0]-hue[2]))/.08f,0.f,1.f);
            for(int k=0;k<3;++k) c[k]+=(level*hue[k]-c[k])*t;
        };
        if(dayBalance>0.f) {
            static const float sunWhite[3]={1.f,1.f,.985f},skyWhite[3]={.975f,1.f,1.03f},backWhite[3]={.93f,.99f,1.07f};
            whiten(frontLight,sunWhite,dayBalance,true);
            whiten(fogColor,skyWhite,dayBalance,true);
            whiten(backLight,backWhite,dayBalance,false);
        }
    }
    // 2.2.16 (the player: "I don't like the colors of the sunrise and sunset, it turns everything too yellow
    // and weirdly globally illuminated. They should have the same cool effect that the night time has
    // but fading into more reds, purples, and stuff until it finally hits the blue of night time"):
    // Alpha's sunset palette (World::lighting) fogs the whole land toward a pale cream (1, .9, .8),
    // lights it with a yellow-white sun (1, .9, .6) and a yellow ambient. Between day and night the sky,
    // fog and light now pass through a deep rose dusk, then violet, into the night's blue, dimmer as
    // they go, so twilight reads like an early night. Keyed on World::lighting's own day curve, so day
    // and night themselves are unchanged; the overcast, storms and the floors below still apply after.
    if(openCountry && !underwater) {
        const float worldDay=solar.light;
        const float s=std::clamp((.80f-worldDay)/.68f,0.f,1.f);
        const float rise=std::clamp(s/.18f,0.f,1.f),fall=std::clamp((1.f-s)/.18f,0.f,1.f);
        const float weight=rise*rise*(3.f-2.f*rise)*fall*fall*(3.f-2.f*fall);
        if(weight>0.f) {
            struct Key { float sky0[3],sky1[3],sky2[3],front[3],back[3],air[3]; };
            static const Key rose={{.95f,.42f,.30f},{.28f,.16f,.46f},{.60f,.32f,.34f},{.84f,.50f,.44f},{.42f,.30f,.52f},{.28f,.20f,.25f}};
            static const Key violet={{.55f,.22f,.45f},{.13f,.08f,.32f},{.30f,.16f,.34f},{.42f,.30f,.55f},{.22f,.17f,.40f},{.15f,.12f,.24f}};
            const float m=std::clamp((s-.30f)/.32f,0.f,1.f);
            auto toward=[&](plasma::Vector<4,float> &c,const float *a,const float *b) {
                for(int k=0;k<3;++k) c[k]+=(a[k]+(b[k]-a[k])*m-c[k])*weight;
            };
            toward(skyColor0,rose.sky0,violet.sky0);
            toward(skyColor1,rose.sky1,violet.sky1);
            toward(skyColor2,rose.sky2,violet.sky2);
            toward(frontLight,rose.front,violet.front);
            toward(backLight,rose.back,violet.back);
            toward(fogColor,rose.air,violet.air);
        }
    }
    // Keep the weather and eclipse passes above the glade's local horizon.
    const auto glades=openCountry?glade::at(m_world.m_generationSeed,weatherX,weatherY):glade::Country{};
    if(glades.mix>0.f && !authoredWeather && skyState.weather!=sky::Weather::RedMoon) {
        const float weight=glades.mix*(.52f+.23f*(1.f-daylight));
        lightWash(skyColor0,weight,{.29f,.66f,.80f},{.055f,.053f,.18f});
        lightWash(skyColor1,weight,{.49f,.71f,.90f},{.085f,.12f,.28f});
        lightWash(skyColor2,weight,{.84f,.80f,.96f},{.26f,.22f,.44f});
        lightWash(frontLight,weight*.65f,{.99f,.91f,.84f},{.30f,.39f,.50f});
        lightWash(backLight,weight*.7f,{.39f,.53f,.65f},{.14f,.18f,.34f});
        lightWash(fogColor,weight*.75f,{.58f,.72f,.82f},{.12f,.16f,.31f});
    }
    if(cloudBank>0.f) {
        // A full ceiling leaves about half the clear-noon light on turf, walls and actors.
        // 2.2.6: the overcast is a neutral grey (it was a dark blue-grey) and settles sooner.
        lightWash(skyColor0,cloudBank,{.34f,.35f,.37f},{.055f,.068f,.098f});
        lightWash(skyColor1,cloudBank,{.27f,.28f,.30f},{.035f,.045f,.072f});
        lightWash(skyColor2,cloudBank,{.46f,.47f,.48f},{.080f,.092f,.120f});
        lightWash(frontLight,.95f*cloudBank,{.42f,.43f,.46f},{.094f,.122f,.18f});
        lightWash(backLight,.95f*cloudBank,{.32f,.33f,.37f},{.069f,.090f,.150f});
        lightWash(fogColor,.92f*cloudBank,{.38f,.39f,.41f},{.063f,.080f,.128f});
    }
    storm_sky::bind(*this);
    if(openCountry && buried<.5f && !underwater) storm_sky::flash(skyColor0,skyColor1,skyColor2,frontLight,backLight,fogColor,
        skyState.weather==sky::Weather::Thunder?skyState.intensity:0.f);
    if(!underwater && skyState.weather!=sky::Weather::Mist)
        sky::light(skyState,skyColor0,skyColor1,skyColor2,fogColor,frontLight);
    wonder_sky::grade(*this,skyState,daylight,underwater,skyColor0,skyColor1,skyColor2,frontLight,fogColor); // 2.2.39
    const auto omenSky=m_world.m_hasMarketWard?omen::window(m_world.m_generationSeed,m_world.m_day,m_world.m_time):omen::Window{};
    if (omenSky.kind==omen::Eclipse) {
        float dim=1.f-.8f*omenSky.strength;
        for (int c=0;c<3;c++) {
            skyColor0[c]*=dim;skyColor1[c]*=dim;skyColor2[c]*=dim;
            frontLight[c]*=dim;fogColor[c]*=dim;
        }
    } else if (omenSky.kind==omen::Hollow || omenSky.kind==omen::Veil) {
        skyColor1[2]+=.16f*omenSky.strength;backLight[1]+=.075f*omenSky.strength;
    }
    float depthHaze=m_mapOpen?1.f:town_depths::light(m_world,m_cameraPosition,frontLight,backLight,fogColor);
    const auto &viewer=m_player?m_player->m_entityData.position:m_cameraPosition;
    auto *viewerZone=m_world.zone(int(viewer[0])/BlocksPerZone,int(viewer[1])/BlocksPerZone);
    int mineX=0,mineY=0,mineFloor=0;
    const bool mineAir=!m_mapOpen && viewerZone && viewerZone->m_cavernRelief &&
        town_depths::locate(m_world,viewer,mineX,mineY,mineFloor);
    const bool basinAir=!m_mapOpen && viewerZone && viewerZone->m_scarBasin>0 &&
        town_depths::inScarChamber(viewerZone,viewer);
    if(mineAir || basinAir || (!m_mapOpen && depthHaze>=.999f && viewerZone && viewerZone->m_scarBasin<0))
        depthHaze=town_depths::light(m_world,viewer,frontLight,backLight,fogColor);
    const bool archiveAir=!m_mapOpen && depthHaze<.999f && viewerZone && viewerZone->m_scarBasin<0;
    if(!m_mapOpen && depthHaze>=.999f)
        depthHaze=voices::chamberLight(m_world,viewer,frontLight,backLight,fogColor);
    // Orbiting over the barrow roof must not expose the gallery to the night sky.
    const auto impactRoom=viewerZone?sky::fracture::roomAt(viewerZone->m_skyFeature,
        int(viewer[0]),int(viewer[1]),int(viewer[2])):sky::fracture::Room::Outside;
    const bool impactAir=!m_mapOpen && impactRoom!=sky::fracture::Room::Outside;
    if(impactAir) {
        const auto &site=viewerZone->m_skyFeature;
        depthHaze=sky::fracture::exposure((int(viewer[1])-site.y)*sky::fracture::sign(site.y),frontLight,backLight,fogColor);
    }
    const auto *starSite=viewerZone && m_world.m_livingGeography && !m_mapOpen &&
        viewerZone->m_skyFeature.kind==sky::Site::StarVault?&viewerZone->m_skyFeature:nullptr;
    const bool starAir=starSite && sky::stars::chamber(int(viewer[0])-starSite->x,
        int(viewer[1])-starSite->y,int(viewer[2])-starSite->z);
    if(starAir) {
        // The opened opal settings reflect a little soft light onto the bronze and sod.
        depthHaze=.94f;
        const bool lit=m_world.getBlock(starSite->x-3,starSite->y+1,starSite->z+2,viewerZone).blockType()==13;
        const float bounced=lit?1.f:.56f;
        const float stone[3]={.60f,.69f,.64f},shadow[3]={.33f,.42f,.43f};
        for(int i=0;i<3;++i) {
            frontLight[i]=(std::max)(frontLight[i],stone[i]*bounced);
            backLight[i]=(std::max)(backLight[i],shadow[i]*bounced);
            fogColor[i]=shadow[i]*.42f*bounced;
        }
    }
    // 2.2.17 (white flashes "when stuff is generating"): while the viewer's zone or the camera's is not
    // loaded (being generated, or streamed back in after a stall), none of the surveys above can find the
    // place, so a cave, a town floor or a chamber read as open air at noon: the sky, the sun, the fog
    // and the light of the surface, until the zone arrived. The place's depth haze (cavernAir) is now
    // held from the last frame that knew it, and the light below holds its colours.
    const bool placeKnown=m_mapOpen || m_drawPlayerOnly || (viewerZone && m_world.zone(int(m_cameraPosition[0])/BlocksPerZone,
                                                                                    int(m_cameraPosition[1])/BlocksPerZone));
    {
        static float knownHaze=1.f;
        if(placeKnown) knownHaze=depthHaze;
        else depthHaze=knownHaze;
    }
    const bool cavernAir=depthHaze<.999f && !m_mapOpen;
    // 2.2.9: the moon's phase (sky::phaseDay, the red moon's calendar: 0 new, 4 full) for the night
    // that began on the evening before a morning hour; moonLit is the lit share of its face.
    const int moonPhase=m_world.m_hasMarketWard?sky::phaseDay(m_world.m_generationSeed,
        m_world.m_time<12*World::MillisecondsPerHour?m_world.m_day-1:m_world.m_day):4;
    const float moonLit=float(moonPhase<=4?moonPhase:8-moonPhase)/4.f;
    plasma::Vector<4,float> moonBounce(0,0,0,0);
    float bankMist=0.f;
    if(!underwater && !cavernAir && !m_mapOpen && skyState.weather==sky::Weather::Mist) {
        bankMist=sky::morningMist(skyState,m_world.m_generationSeed,m_world.m_time,
            m_cameraPosition[0].raw/65536.,m_cameraPosition[1].raw/65536.);
        auto localSky=skyState;localSky.intensity=bankMist;
        sky::light(localSky,skyColor0,skyColor1,skyColor2,fogColor,frontLight);
    }
    if(mineAir || basinAir)
        region_light::depthAir(mineAir?viewerZone->m_depthPlan.themes[mineFloor]:viewerZone->m_scarBiome,
                               m_world.m_clock,frontLight,backLight,fogColor);
    // Read the same deal as the generator, including the seed salt of
    // already explored worlds. Hold the style across streaming zone seams.
    int floorLook=-1;
    if(mineAir && viewerZone->m_cavernLandscape && viewerZone->m_depthTownX>=0) {
        const auto &p=viewerZone->m_depthPlan;
        const auto key=deep_floors::townKey(viewerZone->m_depthTownX,viewerZone->m_depthTownY,town_depths::dealSalt(p));
        struct Deal {unsigned key=0; int count=0,floor=-1,look=-1;};
        static Deal last;
        if(last.key!=key || last.count!=p.count || last.floor!=mineFloor)
            last={key,p.count,mineFloor,deep_floors::themeOf(key,mineFloor,p.count)};
        floorLook=last.look;
    }
    const auto &gallery=cavern_pools::style(floorLook,mineAir?viewerZone->m_depthPlan.themes[mineFloor]:
        basinAir?viewerZone->m_scarBiome:0);
    const bool galleryAir=cavernAir && (mineAir || basinAir) && !m_drawPlayerOnly;
    if(galleryAir) {
        const float gloom=underland_light::contrast(floorLook).dark;
        for(int c=0;c<3;++c) {
            // Make stone facing the key read against its unlit returns.
            frontLight[c]*=gallery.key;
            backLight[c]*=.79f-.17f*gloom;
        }
    }
    // The vertex shader multiplies both directional and ambient light by material alpha.
    // Preserve skylight on exposed surfaces at midnight. Vertex occlusion still shades
    // covered faces, and local lamps keep their native radius and falloff.
    plasma::Vector<4,float> terrainAmbient=fogColor;
    if(archiveAir || impactAir || mineAir || basinAir || starAir) for(int i=0;i<3;++i)
        terrainAmbient[i]+=(mineAir?.39f:basinAir?.56f:.52f)*backLight[i];
    if (cavernAir) {
        tint[3]=1.f; // The underground palette comes from the gallery, independent of the surface sun.
    } else if (m_world.m_livingGeography && !underwater && !m_mapOpen) {
        const float stars=(1.f-daylight)*(1.f-daylight);
        const float cloudCover=1.f-.26f*cloudBank;
        tint[3]=daylight+.56f*stars*cloudCover;
        // The horizon stays blue as turf and pale masonry retain separate values.
        // Rain reduces the moon's reach. A red moon returns a little copper from the road.
        const float red=skyState.weather==sky::Weather::RedMoon?skyState.intensity:0.f;
        const float veil=omenSky.kind==omen::Eclipse?1.f-.80f*omenSky.strength:1.f;
        // 2.2.9: the moon's phase scales its light: a new moon leaves 80% of this night light, a
        // full moon 115% (moonLit, also used to draw the moon below).
        const float phaseLight=.80f+.35f*moonLit;
        moonBounce={.115f+.07f*red,.196f-.06f*red,.315f-.13f*red,stars*cloudCover*veil*phaseLight};
        const float moon[3]={.095f*phaseLight,.162f*phaseLight,.30f*phaseLight};
        for (int channel=0;channel<3;++channel)
            terrainAmbient[channel]+=stars*(moon[channel]*cloudCover-terrainAmbient[channel]);
    }
    if(!cavernAir && glades.mix>0.f && !authoredWeather && skyState.weather!=sky::Weather::RedMoon) {
        const float glow=glades.mix*(1.f-daylight)*(1.f-.55f*cloudBank);
        terrainAmbient[0]+=.046f*glow;terrainAmbient[1]+=.065f*glow;terrainAmbient[2]+=.049f*glow;
    }
    const float regionHaze=!cavernAir && !underwater && !m_mapOpen?
        region_light::finish(tint,moonBounce,terrainAmbient,daylight):region_light::closed();
    if (cavernAir) {
        // Distant terrain blends into the underground air using the same palette as near stone.
        // The sky shader also supplies the terrain's horizon gradient.
        for (int channel=0;channel<3;++channel) {
            skyColor0[channel]=fogColor[channel]*1.25f+backLight[channel]*.16f;
            skyColor1[channel]=fogColor[channel]*1.06f+backLight[channel]*.08f;
            skyColor2[channel]=fogColor[channel]*.82f;
        }
    }
    // On the pale tower the usual cobalt horizon overwhelms the stone
    // relief. Blend into the regional air on the way out of the orchards.
    if(openCountry && !cavernAir && buried<.5f && !underwater) {
        const int distance=(std::max)(std::abs(weatherX-wollay::WorldMidpoint),std::abs(weatherY-wollay::WorldMidpoint));
        const float court=std::clamp((990.f-distance)/370.f,0.f,1.f);
        const float clear=court*std::clamp((daylight-.42f)*2.45f,0.f,1.f);
        if(clear>0.f) {
            lightWash(skyColor2,clear*.95f,{.78f,.835f,.86f},{.12f,.17f,.22f});
            lightWash(skyColor1,clear*.94f,{.48f,.71f,.91f},{.09f,.12f,.19f});
            lightWash(skyColor0,clear*.78f,{.19f,.48f,.82f},{.05f,.08f,.14f});
            lightWash(frontLight,clear*.43f,{1.18f,1.10f,.95f},{.14f,.20f,.32f});
            lightWash(backLight,clear*.6f,{.74f,.78f,.82f},{.11f,.15f,.25f});
            lightWash(terrainAmbient,clear*.54f,{.70f,.71f,.68f},{.09f,.14f,.25f});
            lightWash(fogColor,clear*.54f,{.71f,.76f,.81f},{.12f,.18f,.26f});
        }
    }
    NOVA_SPAN_END(SkyGrade);
    // The sun turns about the x axis once a day.
    float sunAngle = solar.hour * (6.2831853f / 24.f);
    plasma::Vector<3, float> lightDirection(0.0f, -sin(sunAngle), -cos(sunAngle));
    {
        // 2.2.17: an unloaded place keeps the last known light direction too (placeKnown above).
        static bool caveLight=false;
        if(placeKnown) caveLight=archiveAir || impactAir || mineAir || basinAir;
        static plasma::Vector<3,float> direction(.38f,-.55f,.74f);
        if(placeKnown && galleryAir) {
            const float angle=gallery.azimuth*.017453293f;
            direction={.71f*std::cos(angle),.71f*std::sin(angle),.7042f};
        } else if(placeKnown)direction={.38f,-.55f,.74f};
        if(caveLight)lightDirection=direction;
    }
    // 2.2.12: a themed town floor under its own sky takes its dome, air and light (FloorSky.inl).
    const auto floorSky=floor_sky::survey(*this,viewerZone,mineAir && cavernAir,mineFloor,underwater);
    if(floorSky.active)
        floor_sky::grade(floorSky,skyColor0,skyColor1,skyColor2,frontLight,backLight,fogColor,terrainAmbient,lightDirection);

    if(cavernAir && !underwater && !floorSky.active) {
        // Keep distant masonry visible as a silhouette in the local air.
        // Matching the clear colour to the fog also hides streaming edges.
        const float peak=(std::max)({.045f,fogColor[0],fogColor[1],fogColor[2]});
        const float amount=galleryAir?gallery.haze:.045f;
        for(int c=0;c<3;++c) {
            const float air=fogColor[c]/peak;
            const float tint=galleryAir?.78f*air+.22f*cavern_pools::channel(gallery.accent,c):air;
            skyColor0[c]=skyColor1[c]=skyColor2[c]=fogColor[c]=amount*tint;
        }
    }
    bool castleRoom=false;
    if(viewerZone && !m_mapOpen && !cavernAir && !underwater) {
        const int x=int(viewer[0]),y=int(viewer[1]),z=int(viewer[2]);
        const auto *place=m_world.getRecord(x/2048,y/2048);
        if(place && place->kind==Region::Record::SceneryCastle)
            for(int h=3;h<=56;++h)
                if(m_world.getBlock(x,y,z+h,viewerZone).isSolid()) {castleRoom=true;break;}
    }
    if(castleRoom)for(int c=0;c<3;++c) {
        terrainAmbient[c]*=.44f;frontLight[c]*=.48f;backLight[c]*=.47f;
    }
    if(underwater && m_world.m_livingGeography && !cavernAir && !m_mapOpen) {
        const float depth=std::clamp(-float(m_cameraPosition[2])/64.f,0.f,1.f);
        const float light=.48f+.52f*daylight;
        const plasma::Vector<4,float> waterAir((.085f-.05f*depth)*light,(.43f-.25f*depth)*light,
                                               (.47f-.17f*depth)*light,1.f);
        fogColor=waterAir;skyColor0=waterAir;skyColor1=waterAir;skyColor2=waterAir;
        terrainAmbient={.27f-.11f*depth,.48f-.16f*depth,.51f-.13f*depth,1.f};
    }
    // Patch 712: every linked floor's Landing keeps the first one's dusk (was the first floor's alone).
    const auto landingFrame=mineAir && viewerZone->m_cavernLandscape?town_depths::floorFrame(*viewerZone,mineFloor):town_depths::FloorFrame{};
    const bool atLanding=mineAir && viewerZone->m_cavernLandscape && (mineFloor==0 || landingFrame.linked);
    if(atLanding) {
        const int footY=viewerZone->m_depthTownY+landingFrame.origin+caverns::grand_stair::yAt(
            landingFrame.north,caverns::grand_stair::Foot+17);
        const float dx=float(viewer[0]-Fixed(viewerZone->m_depthTownX)),dy=float(viewer[1]-Fixed(footY));
        float blend=std::clamp((52.f-std::hypot(dx,dy))/28.f,0.f,1.f);
        blend*=blend*(3.f-2.f*blend);
        for(int c=0;c<3;++c) {
            terrainAmbient[c]*=1.f-.42f*blend;
            frontLight[c]*=1.f-.46f*blend;
            backLight[c]*=1.f-.32f*blend;
        }
    }
    floor_sky::publishHide(*this,floorSky);   // the chunk mesher leaves its overhangs and the rock above out
    // 2.2.14: under the ground (buried, above) the sky and the fog go to black.
    if(buried>0.f && !cavernAir && !floorSky.active) {
        const float shade[3]={.010f,.010f,.014f};
        for(int c=0;c<3;++c) {
            skyColor0[c]+=(shade[c]-skyColor0[c])*buried;
            skyColor1[c]+=(shade[c]-skyColor1[c])*buried;
            skyColor2[c]+=(shade[c]-skyColor2[c])*buried;
        }
    }
    // 2.2.17 (the player: "The game overall is super bright during the day. its hard to see whats going on.
    // Especially fighting green enemies and my character is also green"): Alpha's noon lights an upper
    // face with the sun (1.1, 1.1, .9) plus the ambient (.6, .6, .4), 1.7 in all, which the shader caps
    // at 1.2, so every sunlit top (most of the view) sat clipped at the cap: no difference between sun
    // and shade on the tops, the greens all one flat bright value, and the bloom spreading it. In open
    // living country by day the sun is now .58 of that, the ambient .76 and the back light .85: an upper
    // face takes about 1.1 (just under the cap, a little below Alpha's), a wall in shade .46 (Alpha .6),
    // so light and shade and the colours separate again. It fades out toward dusk, under an overcast
    // (which already halves the light) and below ground; nights, caverns and the floors are unchanged.
    // 2.2.18 (the player: "Its mid day and I dont like how it feels like theres a yellow filter everything,
    // especially when I'm in the village. All of hte whites are like a dull yellow. It ruins the vibrancy
    // of the environment and feels more dim and ugly"): Alpha's day light is yellow in both halves, a
    // (1.1, 1.1, .9) sun and a (.6, .6, .4) ambient, and only the cap hid it: the sum (1.7, 1.7, 1.3)
    // clipped to a neutral (1.2, 1.2, 1.2) on every top. 2.2.17's dimming took the tops under the cap, so
    // the yellow came through: a top lit (1.09, 1.09, .83), a wall in shade (.46, .46, .30), a white
    // wall reading dull cream (blue at 74% and 61% of red). By day the light is now white-balanced
    // before the dimming: the sun toward a barely warm white (1.019, 1, .972), the ambient toward a
    // barely cool sky white (.98, 1, 1.03) (only when they are warmer than that; a frost land's blue
    // air stays), the back light toward (.94, 1, 1.05) (Alpha's (.5, .6, .8) balanced the yellow
    // ambient), each keeping its brightness; and the warm part of the land's material grade (savanna,
    // dunes, a golden mood) is mostly taken back. The sun is then x.533 and the ambient x.93 (2.2.17
    // .58 and .76): a top takes (1.10, 1.10, 1.10), under the cap as in 2.2.17, and a wall in shade
    // (.52, .53, .55), so whites read white in sun and in shade, and the shade is brighter than 2.2.17's.
    // The balance is full from about 08:15 to 15:45 and gone by 07:20 and 16:40, so the golden hours
    // and the 2.2.16 twilight are untouched; not in the ash country, the fire lands or a red moon.
    if(m_world.m_livingGeography && openCountry && !cavernAir && !floorSky.active && !underwater) {
        const float rise=std::clamp((daylight-.45f)/.45f,0.f,1.f);
        const float dayShare=rise*rise*(3.f-2.f*rise)*(1.f-.6f*std::clamp(cloudBank,0.f,1.f))*(1.f-buried);
        // 2.2.19: the lights were white-balanced above (dayBalance, before the twilight). Here only the
        // land's grade on the materials: its warm cast is taken back at noon (Mushroom's violet, Frost's and
        // Silver's cool grades are not warm and stay), now wholly (2.2.18 80%), and the materials take a
        // faint cool (.99, 1, 1.02): Alpha's whitewash and plaster are cream (221, 205, 164), and under a
        // neutral light below the cap they read as the "yellow" whites; this brings them to an off-white.
        const float balance=dayBalance;
        if(balance>0.f) {
            const float level=(tint[0]+tint[1]+tint[2])/3.f;
            const float warm=std::clamp((tint[0]-tint[2])/.03f,0.f,1.f)*balance;
            for(int k=0;k<3;++k) tint[k]+=(level-tint[k])*warm;
            static const float cool[3]={.99f,1.f,1.02f};
            for(int k=0;k<3;++k) tint[k]*=1.f+(cool[k]-1.f)*balance;
        }
        if(dayShare>0.f) for(int c=0;c<3;++c) {
            frontLight[c]*=1.f-.467f*dayShare;
            terrainAmbient[c]*=1.f-.07f*dayShare;
            backLight[c]*=1.f-.15f*dayShare;
        }
    }
    // 2.2.18 (the player: "The insides of houses are super dark now"; "the insides of buildings aren't lit
    // enough"): inside a building's room the eye adapts. A room's surfaces take the sky light only as far
    // as its baked light lets it in (the vertex light, often under half), and 2.2.17's dimmer ambient made
    // that darker still. While the traveler stands in a room (WindowLight.inl indoorCover: roofed and
    // walled, dim), the sun, ambient and back light are up to x1.45, easing in over about 0.7 s and out
    // over 0.5 s: a room's floor in daylight then reads about as bright as 2.2.16's and neutral, its walls
    // brighter, and the street seen through the door is bright as it should be from a dim room. The
    // lamps (point lights) are not scaled. Living worlds only; not below ground or under water.
    // 2.2.20 (the player: "The insides of buildings are still super dim"; the guild hall at 12:54, dark floor and
    // tables): two causes. (1) The room test failed in big halls (WindowLight.inl studyRoom), so nothing here
    // ran. (2) Even where it ran, a room's surfaces take the sky light only through their baked light, which
    // falls 15% a block from the openings and stops after 16 blocks: the guild hall's floor sits at about .10
    // of the sky's light (a top face lit (.11, .11, .11) at noon, wood reading (.07, .06, .04)), and x1.45 of
    // that is still dark. So a room now also has its own light, the daylight that windows and doors scatter
    // round it (and at night the lamps' bounce): roomFill (WorldVertexShader c104), a floor under the vertex
    // shader's sky term, (.66, .68, .70) on an upper face by day, (.34, .30, .25) at night, less on walls and
    // ceilings so the faces stay apart. It follows the room (cover, x(.4 + .6 x dim)), easing in over about
    // 0.7 s and out over 0.5 s. Surfaces the sky already lights brighter (by the windows, the street through
    // the door) are unchanged.
    if(realmFloor && !cavernAir && !floorSky.active)
        high_towers::grade(realmFloor,daylight,cloudBank,drizzle,solar.hour,
                           skyColor0,skyColor1,skyColor2,frontLight,backLight,fogColor,terrainAmbient,tint);
    float roomFill[4]={0.f,0.f,0.f,0.f};
    {
        static float indoorEye=0.f,roomEye=0.f;
        float wanted=0.f,room=0.f;
        if(walkingView && m_player && !cavernAir && !floorSky.active && !underwater) {
            // Sample the traveler's room. Camera collision against an eave or
            // an adjacent unstreamed zone cannot switch off that room's fill.
            if (m_world.getField(int(viewer[0]),int(viewer[1]))) {
                const RoomStudy study=studyRoom(m_world,*m_player);
                wanted=study.cover*study.dim;
                room=study.cover*(.4f+.6f*study.dim);
            } else {
                wanted=indoorEye; room=roomEye;
            }
        }
        const float ms=(std::min)(50.f,(std::max)(0.f,float(m_frameMilliseconds)));
        if(m_mapOpen || m_drawPlayerOnly) indoorEye=roomEye=0.f;
        else {
            indoorEye+=(wanted-indoorEye)*(1.f-std::exp(-ms/(wanted>indoorEye?700.f:500.f)));
            roomEye+=(room-roomEye)*(1.f-std::exp(-ms/(room>roomEye?700.f:500.f)));
            if(!std::isfinite(indoorEye)) indoorEye=0.f;
            if(!std::isfinite(roomEye)) roomEye=0.f;
        }
        // 2.2.20: x1.20 at most (2.2.18 x1.45). The room's own light below carries the room now; the stronger
        // exposure mostly overexposed the street seen through the door and the windows (the sun on it went
        // to the lighting cap), and stepping out of a bright-exposed room read as a white pop.
        if(indoorEye>.002f) {
            const float exposure=1.f+.20f*indoorEye;
            for(int c=0;c<3;++c) { frontLight[c]*=exposure; terrainAmbient[c]*=exposure; backLight[c]*=exposure; }
        }
        if(roomEye>.002f) {
            const float t=std::clamp((daylight-.12f)/.50f,0.f,1.f);
            const float day=t*t*(3.f-2.f*t)*(1.f-.25f*std::clamp(cloudBank,0.f,1.f));
            static const float noon[3]={.66f,.68f,.70f},night[3]={.34f,.30f,.25f};
            for(int c=0;c<3;++c) roomFill[c]=roomEye*(night[c]+(noon[c]-night[c])*day);
            roomFill[3]=1.f;
        }
        flash_trace::state().indoor=indoorEye;
        flash_trace::state().room=roomEye;
    }
    #include "VigilLight.inl"
    // 2.2.16 (the player: "white flashes still appear, usually when I walk towards towns as things render,
    // and just after a freeze"): the frame's sky, fog and light were chosen afresh every frame, so a
    // frame whose surveys flipped (a town's depth zone or floor palette answering before its plan was
    // ready, a zone arriving after a stall) lit the whole screen in another place's light for a frame
    // or a few, and the bloom spread it. Now they follow their targets over time: brightening slowly
    // (about 0.3 s), darkening sooner (about 0.1 s), with a frame after a freeze counted as 50 ms. A
    // new world takes its own initial grade. Map and portrait passes do not edit the field history.
    if(!m_mapOpen && !m_drawPlayerOnly) {
        struct Held { bool known=false; int seed=0; float v[8][4]{}; };
        static Held held;
        plasma::Vector<4,float> *now[8]={&skyColor0,&skyColor1,&skyColor2,&frontLight,&backLight,&fogColor,&terrainAmbient,&moonBounce};
        const bool jumped=!held.known || held.seed!=m_world.getSeed();
        held.seed=m_world.getSeed();
        const float ms=(std::min)(50.f,(std::max)(0.f,float(m_frameMilliseconds)));
        const float up=1.f-std::exp(-ms/300.f),down=1.f-std::exp(-ms/110.f);
        // 2.2.17: while the place is not loaded (placeKnown above) the light holds where it was.
        const bool hold=!jumped && !placeKnown;
        for(int i=0;i<8;++i) for(int k=0;k<4;++k) {
            float &h=held.v[i][k];
            float target=(*now[i])[k];
            // 2.2.19 (RENDER C, white flashes): a light value that is not a number (a 0/0 or a log of 0
            // somewhere in the grades) reaches the vertex shader's min(lighting, 1.2), which on the GPU
            // returns the cap for a NaN: the whole frame lit to full white. It would also stay in this
            // smoother until the next jump. Such a value, or a runaway one, keeps the last good light.
            if(!std::isfinite(target) || target<-.01f || target>6.f) {
                target=std::isfinite(h)?h:0.f;
                ++flash_trace::state().sanitized;
            }
            if(!std::isfinite(h)) h=target;
            if(jumped) h=target;
            else if(!hold) h+=(target-h)*(target>h?up:down);
            (*now[i])[k]=h;
        }
        held.known=true;
        static float heldTint=-1.f;
        if(!std::isfinite(tint[3]) || tint[3]<0.f || tint[3]>4.f) {
            tint[3]=heldTint>=0.f?heldTint:1.f;
            ++flash_trace::state().sanitized;
        }
        for(int k=0;k<3;++k) if(!std::isfinite(tint[k]) || tint[k]<0.f || tint[k]>4.f) {
            tint[k]=1.f;
            ++flash_trace::state().sanitized;
        }
        // 2.2.222 (polish, white flashes): the flash trace's surfacing frames (camera bobbing at the
        // waterline) showed the colour tint jumping from the water's (.40, .50, 1) to about (1, 1, 1) in
        // one frame, every material twice as bright at once, while the sky and fog above were already
        // eased. The tint's colour now follows the same brighten-slow, darken-fast smoothing.
        static float heldRgb[3]={-1.f,-1.f,-1.f};
        const bool rgbJump=jumped || heldTint<0.f || !std::isfinite(heldTint);
        for(int k=0;k<3;++k) {
            if(rgbJump || heldRgb[k]<0.f || !std::isfinite(heldRgb[k])) heldRgb[k]=tint[k];
            else if(!hold) heldRgb[k]+=(tint[k]-heldRgb[k])*(tint[k]>heldRgb[k]?up:down);
            tint[k]=heldRgb[k];
        }
        if(jumped || heldTint<0.f || !std::isfinite(heldTint)) heldTint=tint[3];
        else if(!hold) heldTint+=(tint[3]-heldTint)*(tint[3]>heldTint?up:down);
        tint[3]=heldTint;
    }
    const bool skyHidden=cavernAir || buried>=.5f;
    m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    m_shader->setCameraPosition(
        plasma::Vector<3, float>(m_cameraPosition + plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0))));
    m_shader->setLight(frontLight, backLight, lightDirection, backLight);
    m_shader->setDarknessColor(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f));
    m_shader->setShininess(0.0f);
    m_shader->setSky(skyColor0, skyColor1, skyColor2);
    // The distances in blocks at which the plants fade out and up to which the creatures are drawn.
    const bool countryAir=surfaceView && !underwater && !skyHidden;
    const float plantFadeEnd=countryAir?(std::min)(m_viewRadius*.68f,countryReach*.23f):m_viewRadius*.20f;
    const float creatureRange=countryAir?(std::min)(m_viewRadius*.47f,countryReach*.17f):m_viewRadius*.30f;
    // 2.2.222: the host makes its wide spawns just beyond these ranges, out of sight (FoeSpawns.h).
    foe_spawn::publishSight((std::min)(m_viewRadius*.47f,countryReach*.17f),m_viewRadius*.30f);
    const float haze=(1.f-.70f*bankMist)*regionHaze*wonder_sky::fogHaze(cavernAir || underwater); // 2.2.39: fog nights
    const float rainCurtain=cavernAir?1.f:1.f-.34f*drizzle;
    const int fogTheme=mineAir?viewerZone->m_depthPlan.themes[mineFloor]:basinAir?viewerZone->m_scarBiome:-1;
    const bool openCavern=(mineAir && viewerZone->m_cavernLandscape) || (basinAir && viewerZone->m_scarLandscape);
    // 2.2.6: outdoors the fog ends at the meshed radius again, as in Alpha (fog scale =
    // m_loadedMeshRadius, at most ~618 blocks of the 40-chunk square). Up to 2.2.5 it ended at the
    // far-terrain reach (1,696 blocks at default), so the coarse stand-in tiles beyond the real
    // chunks (8-block skyline covers, 32/128-block ground lattice) were drawn almost unfogged.
    // The stand-ins still cover any missing chunk inside the fog (see-through fix of 2.2.5).
    float meshedSight=(std::max)(.0001f,(std::min)(countryReach,m_loadedMeshRadius));
    // 2.2.222g (the player: "This new rendering looks terrible. The fog is fine, I don't want to see the
    // glitchy terrain pop in"): the fog ends where the full-detail chunks end again, as before 2.2.222e,
    // so nothing unbuilt and no low-detail stand-in shows through it; the view grows as the chunks mesh.
    // 2.2.16 (white flashes walking toward towns): a town's heavy chunks mesh late, so the nearest
    // unmeshed chunk came close and the fog's reach (the meshed radius) closed in on the traveler: for a
    // moment the land faded into the pale fog and the bloom washed the screen. Outdoors the far country's
    // stand-in tiles already cover a missing chunk, so the fog now closes at most 60 blocks a second and
    // never nearer than 96 blocks (or the country's reach); it opens again as fast as the chunks mesh.
    {
        static float shown=-1.f;
        if(countryAir && !worldChangePending() && !m_waitNode->isVisible()) {
            const float ms=(std::min)(50.f,(std::max)(0.f,float(m_frameMilliseconds)));
            const float floorSight=(std::min)(countryReach,96.f);
            float target=(std::max)(meshedSight,floorSight);
            if(shown>0.f && target<shown) target=(std::max)(target,shown-60.f*ms*.001f);
            shown=target;
            meshedSight=target;
        } else shown=-1.f;
    }
    const float caveSight=walkingView && openCavern?m_visibleTerrainSight:m_loadedMeshRadius;
    const float openSight=floorSky.active?floor_sky::sight(floorSky,caveSight):cavern_air::drawDistance(cavernAir?caveSight:countryAir?meshedSight:m_visibleTerrainSight,m_mapOpen?1.f:haze*depthHaze*rainCurtain,fogTheme,basinAir,openCavern);
    // 2.2.14: under the ground (buried) the view closes in to a cave's reach, so what meshes below
    // comes up out of the dark rather than out of a far fog.
    const float realmSight=realmFloor && !cavernAir && !floorSky.active?
        meshedSight*(.94f-.19f*drizzle-.11f*cloudBank):0.f;
    float worldSight=buried>0.f && !cavernAir && !floorSky.active?
        openSight+((std::min)(openSight,180.f)-openSight)*buried:openSight;
    worldSight=(std::max)(worldSight,realmSight*(1.f-buried));
    // 2.2.17 (white flashes "when stuff is generating"): 2.2.16 slowed the fog's closing in the open
    // country only. Under a roof, a gate or an arch, in a town's streets between houses, in a cave or
    // on a town floor the fog still closed in one frame to the nearest chunk not meshed yet (a town's
    // heavy chunks, a remesh after an edit, a zone arriving), and the land faded into the pale fog with
    // the bloom on top. Every fog now closes over about half a second (and opens as soon as it can);
    // the map, the character screen, a world change and the loading screen take it at once.
    {
        if(m_world.m_vigil&&!m_mapOpen&&!underwater&&!m_drawPlayerOnly) {
            constexpr float veil[]={188.f,135.f,220.f,189.f,151.f,178.f,109.f,103.f,140.f,212.f,210.f,87.f,129.f,124.f,250.f,236.f,151.f,99.f,265.f,138.f,214.f,137.f,185.f,118.f,176.f,138.f,234.f,176.f,145.f,242.f};
            const int i=vigil::where(viewer);
            if(vigil::valid(i)) {
                float horizon=veil[i];
                const auto &area=vigil::sites[i];
                const float y=float(viewer[1]-Fixed(area.y())),x=float(viewer[0]-Fixed(area.x()));
                if(i==0)horizon=254.f-115.f*std::clamp((y-110.f)/72.f,0.f,1.f);
                if(i==1)horizon=111.f+139.f*std::clamp((std::hypot(x,y-14.f)-100.f)/55.f,0.f,1.f);
                if(i==2||i==3||i==9||i==10||i==14||i==15||i==18||i==26||i==29)
                    horizon=veil[i]+88.f*std::clamp((float(viewer[2])-area.z+12.f)/50.f,0.f,1.f);
                if(i==19 && vigil::phase(m_world.m_vigil->viewPhases,19))horizon=72.f;
                if(i==3 && vigil::brokenCourt(*m_world.m_vigil) && float(viewer[2])<vigil::sites[3].z-10)horizon=81.f;
                worldSight=(std::min)(worldSight,horizon);
            }
        }
        static float shownSight=-1.f;
        const float sightMs=(std::min)(50.f,(std::max)(0.f,float(m_frameMilliseconds)));
        if(shownSight<0.f || m_mapOpen || m_drawPlayerOnly || worldChangePending() || m_waitNode->isVisible())
            shownSight=worldSight;
        else if(worldSight<shownSight) shownSight=(std::max)(worldSight,shownSight*std::exp(-sightMs/450.f));
        else shownSight+=(worldSight-shownSight)*(1.f-std::exp(-sightMs/240.f));
        worldSight=shownSight;
    }
    if(cavernAir && !underwater)
        worldSight=(std::min)(worldSight,(std::max)(36.f,.78f*(std::min)(caveSight,meshedSight)));
    m_shader->setFogScale(worldSight);
    {
        auto &probe = menu_backdrop::sightProbe();
        probe.fog = worldSight; probe.meshed = meshedSight; probe.country = countryReach; probe.haze = haze*depthHaze*rainCurtain;
    }
    m_shader->setFogGradientTranslation(m_mapOpen ? 90.0f : m_cameraRotation[0]);
    plasma::Vector<4, float> pointLightPositions[16];
    plasma::Vector<3, float> pointLightColors[16];
    for (int i = 0; i < 16; i++) {
        pointLightPositions[i] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
        pointLightColors[i] = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    }
    m_shader->setPointLights(pointLightPositions, pointLightColors);

    // The background: a quad over the whole screen at the far plane.
    plasma::Matrix<float> screen;
    screen.identity();
    screen[0] = 2.0f;
    screen[5] = 2.0f;
    // Depth terms of a 0.1.. 10000 block range.
    screen[10] = 1.0f / (10000.0f - 0.1f);
    screen[11] = -0.1f / (10000.0f - 0.1f);
    m_device->SetRenderState(D3DRS_ZENABLE, FALSE);
    // The sky's quad lies at depth 100.
    Vertex background[4] = {
        Vertex(plasma::Vector<3, int>(0, 0, 100), plasma::Vector<3, int>(0, 0, 1),
               plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f)),
        Vertex(plasma::Vector<3, int>(0, 2, 100), plasma::Vector<3, int>(0, 0, 1),
               plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f)),
        Vertex(plasma::Vector<3, int>(2, 2, 100), plasma::Vector<3, int>(0, 0, 1),
               plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f)),
        Vertex(plasma::Vector<3, int>(2, 0, 100), plasma::Vector<3, int>(0, 0, 1),
               plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f)),
    };
    plasma::Matrix<float> identity;
    identity.identity();
    plasma::Matrix<float> model;
    model.identity();
    model.translate(-1.0f, -1.0f, 0.0f);
    m_shader->setMatrices(model, identity, screen);
    m_shader->applySky();
    if (!m_drawPlayerOnly)
        m_device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, background, sizeof(Vertex));

    // A discovered underground floor is overlaid on the actual chamber.
    NOVA_SPAN(MapUpdate);
    bool caveMap=wollay::updateMap(*this);
    NOVA_SPAN_END(MapUpdate);
    // 2.2.11 (the player: after dying in the dungeon the minimap was zoomed far out for good): the big
    // map's zoom is swapped out of the minimap's whenever the big map is open, the cave chart's
    // too. 2.2.10 swapped only for the surface map, so the wheel on the cave chart wrote straight
    // into the minimap's zoom (down to 0.01, the farthest step), and in a living world nothing
    // can set the minimap's zoom back. (2.2.11 also held the closed minimap's zoom in its middle
    // step; 2.2.14 drops both the swap and that hold.)
    // 2.2.14 (the player: "The minimap is supposed to change size depending on how far the big map is
    // zoomed in or out"): living worlds share one zoom again, as Alpha does. The big map, the cave
    // chart and both minimaps read m_mapZoom; the minimap takes Alpha's three steps from it (far
    // region view below 0.35, close-up from 2). The only guard left is the cave-chart leak: the
    // cave chart's scale stops at m_mapZoom*4 = 1.25..10 px, so while it is open the zoom is held
    // to 0.3125..2.5, and the wheel can no longer run the shared zoom off where nothing shows it.
    if((m_world.m_livingGeography || m_world.m_vigil) && m_mapOpen && caveMap) {
        m_mapZoom=(std::clamp)(m_mapZoom,.3125f,2.5f);
        m_targetMapZoom=(std::clamp)(m_targetMapZoom,.3125f,2.5f);
    }
    if (m_mapOpen && !caveMap) {
        // It is tilted at least 110 degrees; its light comes from (0, 0.5, -1), with the back and ambient
        // colours (0.2, 0.3, 0.4) and 0.4.
        if(m_world.m_livingGeography)wollay::paintChartGround(*this);
        float tilt = std::min(-m_cameraRotation[0], -110.0f);
        plasma::Vector<3, float> rotation(tilt, 0.0f, -m_cameraRotation[2]);
        m_worldMap.render(m_player->m_entityData.position + plasma::Vector<3, Fixed>(m_mapOffset),
                          (int)(m_windowWidth * 0.5f), (int)(m_windowHeight * 0.5f), m_windowWidth, m_windowHeight,
                          rotation, m_mapZoom, m_frameMilliseconds, FullMapZoneRadius, true);
        m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        plasma::Vector<3, float> direction(0.0f, 0.5f, -1.0f);
        direction *=
            1.0f / sqrt(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]);
        m_shader->setLight(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f),
                           plasma::Vector<4, float>(0.2f, 0.3f, 0.4f, 1.0f), direction,
                           plasma::Vector<4, float>(0.4f, 0.4f, 0.4f, 1.0f));
        m_device->Clear(0, 0, D3DCLEAR_ZBUFFER, 0xff6464ff, 1.0f, 0);
        // The compass in the top right corner.
        if (ui_style::vanilla()) {
            drawSpriteModel((float)(m_windowWidth - 60), 40.0f,
                            plasma::Vector<3, float>(-120.0f, 0.0f, -m_cameraRotation[2]), 0.003f,
                            m_world.m_spriteManager.sprite(SpriteCompass2), 0.0f);
        }
        m_gameScreen->setVisible(false);
        m_mapScreen->setVisible(true);
        skin::mapFrame(*this);
        m_engine->drawWindow();
        if (!ui_style::vanilla() && m_engine->root()->isVisible()) compass::draw(*this);
        wollay::paintGrave(*this,true);
        nova::hud(this);
        m_device->EndScene();
        m_world.leaveRegions();
        return;
    }

    // Shows this node while no start-menu screen is open.
    m_gameScreen->setVisible(!m_startScreen->isVisible() && !m_characterCreationScreen->isVisible() &&
                             !m_characterListScreen->isVisible() && !m_connectScreen->isVisible() &&
                             !m_worldListScreen->isVisible() && !m_worldCreationScreen->isVisible() &&
                             !m_waitNode->isVisible());
    m_mapScreen->setVisible(false);

    // The night sky with the fixed-function pipeline: the stars and the sun in view space, the
    // camera's rotation without its translation.
    NOVA_SPAN(SkyDraw);
    m_device->SetRenderState(D3DRS_LIGHTING, FALSE);
    m_device->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    m_device->SetVertexShader(0);
    m_device->SetPixelShader(0);
    plasma::Matrix<float> skyView = m_worldViewMatrix;
    skyView.translate(plasma::Vector<3, float>(m_cameraPosition));
    skyProjection.setPerspective(fieldOfView, aspect, .1f, countryAir ? countryReach + 420.f : 2000.f);
    m_device->SetTexture(0, 0);
    m_device->SetTransform(D3DTS_WORLD, (const D3DMATRIX *)&identity);
    m_device->SetTransform(D3DTS_VIEW, (const D3DMATRIX *)&identity);
    m_device->SetTransform(D3DTS_PROJECTION, (const D3DMATRIX *)&skyProjection);
    // The stars (x, y, z, size each) at night above water: a fan bright in the middle and transparent
    // at the corners.
    if (0.5f > daylight && !underwater && !skyHidden && cloudBank<.7f) {
        const auto &eye=m_player->m_entityData.position;
        auto bell=m_world.m_hasMarketWard?stars::bell(m_world.m_generationSeed,m_world.m_day,m_world.m_time,
                         int(eye[0]),int(eye[1]),m_world.m_livingGeography):stars::Pattern{};
        const int stock=int(m_stars.size());
        for (int i=0;i<stock+(bell.visible?5:0);++i) {
            auto dir=i<stock ? plasma::Vector<3,float>(m_stars[i][0],m_stars[i][1],m_stars[i][2]) : stars::point(bell,i-stock);
            auto center=skyView*dir;
            float size=i<stock?m_stars[i][3]:.83f;
            StarVertex fan[6];
            fan[0].position = center;
            fan[0].color = 0xffffffff;
            fan[1].position = center + plasma::Vector<3, float>(-1.0f, -1.0f, 0.0f) * size;
            fan[1].color = 0xffffff;
            fan[2].position = center + plasma::Vector<3, float>(1.0f, -1.0f, 0.0f) * size;
            fan[2].color = 0xffffff;
            fan[3].position = center + plasma::Vector<3, float>(1.0f, 1.0f, 0.0f) * size;
            fan[3].color = 0xffffff;
            fan[4].position = center + plasma::Vector<3, float>(-1.0f, 1.0f, 0.0f) * size;
            fan[4].color = 0xffffff;
            fan[5] = fan[1];
            m_device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 4, fan, sizeof(StarVertex));
        }
    }
    // The sun: a textured quad 100 blocks along the light, yellower by day.
    m_device->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    m_device->SetTexture(0, m_sunTexture);
    m_device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_BORDER);
    m_device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_BORDER);
    // The sun: 100 blocks along the light, a quad 40 blocks to each side; its green 50 + 250 times the
    // daylight (at most 255), its blue 200 times the daylight squared.
    plasma::Vector<3, float> sun = skyView * (100.0f * lightDirection);
    D3DCOLOR sunColor =
        D3DCOLOR_XRGB(int(255*(1.f-.92f*(std::min)(1.f,cloudBank*1.1f))),int((std::min)(daylight*250.f+50.f,255.f)*(1.f-.92f*(std::min)(1.f,cloudBank*1.1f))),
                      int(daylight*200.f*daylight*(1.f-.90f*(std::min)(1.f,cloudBank*1.1f))));
    SunVertex sunQuad[4] = {
        {sun + plasma::Vector<3, float>(-1.0f, -1.0f, 0.0f) * 40.0f, sunColor, plasma::Vector<2, float>(0.0f, 0.0f)},
        {sun + plasma::Vector<3, float>(1.0f, -1.0f, 0.0f) * 40.0f, sunColor, plasma::Vector<2, float>(1.0f, 0.0f)},
        {sun + plasma::Vector<3, float>(1.0f, 1.0f, 0.0f) * 40.0f, sunColor, plasma::Vector<2, float>(1.0f, 1.0f)},
        {sun + plasma::Vector<3, float>(-1.0f, 1.0f, 0.0f) * 40.0f, sunColor, plasma::Vector<2, float>(0.0f, 1.0f)},
    };
    const int ashSky=m_world.m_vigil&&!m_drawPlayerOnly?vigil::where(viewer):-1;
    const bool dyingSun=ashSky==14||ashSky==15||ashSky==16||ashSky==20||ashSky==24||ashSky==25;
    const bool fixedSky=vigil::valid(ashSky);
    const plasma::Vector<3,float> vigilDisc(18.f,-92.f,36.f);
    if (!skyHidden && !fixedSky && cloudBank<.88f) m_device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, sunQuad, sizeof(SunVertex));
    // 2.2.9: the ordinary moon, opposite the sun (up from dusk to dawn), in Alpha's stepped-corner
    // disc like the red moon's: a faint halo, the pale face, and the night's shadow disc slid across
    // it by the phase (waxing lit on the right, waning on the left; none at new moon). It fades in
    // with the dark and out under cloud and rain like the sun, and is never drawn below ground or
    // under water. Red moon, hollow and eclipse nights keep their own discs below.
    const bool namedMoon=omenSky.kind==omen::Hollow || omenSky.kind==omen::Eclipse ||
                         skyState.weather==sky::Weather::RedMoon;
    const float moonUp=(std::min)(1.f,(std::max)(0.f,(.62f-daylight)/.40f));
    const float moonClear=1.f-(std::min)(1.f,cloudBank*1.15f+.6f*drizzle);
    if (!skyHidden && !underwater && !m_mapOpen && !fixedSky && !namedMoon && moonPhase!=0 && moonUp*moonClear>.01f) {
        auto center=skyView*(-100.f*lightDirection);
        if (center[2]>0) {
            m_device->SetTexture(0,nullptr);
            m_device->SetFVF(D3DFVF_XYZ|D3DFVF_DIFFUSE);
            auto disc=[&](plasma::Vector<3,float> at,float radius,D3DCOLOR color) {
                constexpr float u[]={-.42f,.42f,1.f,1.f,.42f,-.42f,-1.f,-1.f,-.42f};
                constexpr float v[]={-1.f,-1.f,-.42f,.42f,1.f,1.f,.42f,-.42f,-1.f};
                StarVertex body[10]{};body[0]={at,color};
                for(int i=0;i<9;++i) body[i+1]={at+plasma::Vector<3,float>(radius*u[i],radius*v[i],0),color};
                m_device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,8,body,sizeof(StarVertex));
            };
            const float a=moonUp*moonClear;
            disc(center,9.5f,D3DCOLOR_ARGB(int(34*a*(.5f+.5f*moonLit)),170,196,235)); // halo
            disc(center,6.6f,D3DCOLOR_ARGB(int(46*a*(.5f+.5f*moonLit)),190,210,240));
            const D3DCOLOR face=D3DCOLOR_ARGB(int(240*a),226,232,242);
            const float side=moonPhase<=4?1.f:-1.f;
            StarVertex faceStrip[18]{};
            for(int i=0;i<=8;++i) {
                const float y=(i-4)*.25f;
                const float halfWidth=std::sqrt((std::max)(0.f,1.f-y*y));
                faceStrip[2*i]={center+plasma::Vector<3,float>(4.4f*side*halfWidth,4.4f*y,0),face};
                faceStrip[2*i+1]={center+plasma::Vector<3,float>(4.4f*side*halfWidth*(1.f-2.f*moonLit),4.4f*y,0),face};
            }
            m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,16,faceStrip,sizeof(StarVertex));
        }
    }
    const bool moonValley=ashSky==9||ashSky==10;
    if (!skyHidden && !underwater && (dyingSun||moonValley||(!fixedSky&&
        (omenSky.kind==omen::Hollow || omenSky.kind==omen::Eclipse || skyState.weather==sky::Weather::RedMoon)))) {
        const bool eclipse=dyingSun||(!moonValley&&omenSky.kind==omen::Eclipse);
        const bool blood=!fixedSky && skyState.weather==sky::Weather::RedMoon;
        float t=fixedSky?1.f:blood?skyState.intensity:omenSky.strength;
        auto center=fixedSky?skyView*vigilDisc:eclipse?sun:skyView*(-100.f*lightDirection);
        // Four stepped corners keep the moon readable in Alpha's angular sky.
        // The dark circular center crosses the sun as the eclipse gathers.
        center[0]+=eclipse?(1.f-t)*16.f:0.f;
        if (center[2]>0) {
            m_device->SetTexture(0,nullptr);
            m_device->SetFVF(D3DFVF_XYZ|D3DFVF_DIFFUSE);
            auto disc=[&](float radius,D3DCOLOR color) {
                constexpr float u[]={-.42f,.42f,1.f,1.f,.42f,-.42f,-1.f,-1.f,-.42f};
                constexpr float v[]={-1.f,-1.f,-.42f,.42f,1.f,1.f,.42f,-.42f,-1.f};
                StarVertex body[10]{};body[0]={center,color};
                for(int i=0;i<9;++i) body[i+1]={center+plasma::Vector<3,float>(radius*u[i],radius*v[i],0),color};
                m_device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,8,body,sizeof(StarVertex));
            };
            int opacity=int(245*t);
            if(dyingSun) {
                float fade=1.f;
                const auto source=center;
                const float size=ashSky==20?9.5f:6.8f;
                for(int j=1;j<=20;++j) {
                    center=source+plasma::Vector<3,float>(.15f*std::sin(.7f*j),-size-j*.76f,0);
                    disc(.47f-.015f*j,D3DCOLOR_ARGB(int((240-j*10)*fade),241,57,25));
                }
                center=source;
                disc(size*2.4f,D3DCOLOR_ARGB(int(24*fade),255,84,20));
                disc(size*1.55f,D3DCOLOR_ARGB(int(64*fade),228,54,12));
                disc(size+1.15f,D3DCOLOR_ARGB(int(175*fade),252,52,13));
                disc(size+.46f,D3DCOLOR_ARGB(int(255*fade),255,191,85));
                disc(size,D3DCOLOR_ARGB(255,12,7,15));
            } else if(moonValley) {
                disc(15.f,D3DCOLOR_ARGB(30,111,173,255));
                disc(10.f,D3DCOLOR_ARGB(53,154,202,255));
                disc(5.f,D3DCOLOR_ARGB(246,219,240,255));
            } else {
                if (!eclipse) disc(5.8f,blood?D3DCOLOR_ARGB(opacity,185,67,46):D3DCOLOR_ARGB(opacity,157,219,211));
                disc(eclipse?10.5f:blood?3.9f:4.25f,D3DCOLOR_ARGB(opacity,blood?111:27,blood?41:38,blood?37:57));
            }
        }
    }
    // 2.2.39: an aurora's curtains over the northern sky (WonderSky.inl).
    if (!skyHidden && !underwater && !m_mapOpen && !floorSky.active)
        wonder_sky::drawCurtains(*this,m_device,skyView,skyState,daylight,cloudBank);
    // 2.2.12: a themed floor's own dome: stars, aurora, planets, its light, clouds and far silhouettes.
    if (floorSky.active && !m_drawPlayerOnly) floor_sky::drawDome(*this,m_device,floorSky,skyView);

    NOVA_SPAN_END(SkyDraw);
    m_shader->apply();
    m_shader->setSky(skyColor0, skyColor1, skyColor2);
    m_projectionMatrix = skyProjection;
    plasma::Matrix<float> view = m_viewMatrix;
    m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
    m_device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    m_device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

    // The lights of the frame: the magic projectiles
    for (std::list<BulletPacket>::iterator it = m_world.m_projectiles.begin(); it != m_world.m_projectiles.end();
         ++it) {
        if (it->projectileType != ProjectileMagic)
            continue;
        FrameLight light;
        light.distanceSquared = (float)(m_cameraPosition - it->position).squaredLength();
        plasma::Vector<4,float> core,body,edge;
        mage::palette(foe::bolt::visualElement(*it),core,body,edge);
        foe::bolt::tint(it->unused38,core,body,edge);
        if(spellcraft::kindOf(*it)==combo::SpellArcane)body=plasma::Vector<4,float>(.66f,.35f,1.f,1.f)*spellcraft::orbitFade(*it);
        light.color = plasma::Vector<3,float>(body[0],body[1],body[2])*(.5f * it->sizeInBlocks);
        light.position = it->position;
        light.radius = 16.0f;
        light.flash = true;
        lights.push_back(light);
    }
    NOVA_SPAN(CavernLights);
    const int mineLamps=!NOVA_ON(CavernLights)?0:mineAir && viewerZone->m_depthPlan.themes[mineFloor]!=2?9:7;
    if(mineAir) for(int side=0;side<mineLamps;++side) {
        // The landmark beacons are already in the floor survey below.
        // Keep just the stair and crossing lamps on these floors.
        if(viewerZone->m_cavernLandscape && (viewerZone->m_depthPlan.themes[mineFloor]==2?
           side>=4:(side==2 || side==3 || side>=6)))continue;
        const auto lamp=town_depths::crossingLamp(*viewerZone,mineFloor,side);
        if(!isSphereVisible(lamp.position,lamp.radius,range))continue;
        FrameLight spill;
        spill.position=lamp.position;spill.radius=lamp.radius;
        // Crystal shimmer, brass flicker, caustics, root pulse, embers or the vault's slow breath.
        spill.color=lamp.color*(.55f+.45f*palette::depthBreath(viewerZone->m_depthPlan.themes[mineFloor],
            unsigned(side*2654435761u),m_world.m_clock));
        spill.shoreLamp=true;
        spill.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-spill.position).squaredLength();
        lights.push_back(spill);
    }
    if(m_world.m_vigil && !m_mapOpen && !m_drawPlayerOnly) {
        int i=vigil::where(viewer);
        if(vigil::valid(i)) {
            const auto &s=vigil::sites[i];
            auto glow=[&](int x,int y,int z,float radius,plasma::Vector<3,float> color) {
                FrameLight f;f.shoreLamp=true;
                f.position={Fixed(s.x()+x)+.5f,Fixed(s.y()+y)+.5f,Fixed(s.z+z)};
                f.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-f.position).squaredLength();
                if(f.distanceSquared>130*130 || !isSphereVisible(f.position,radius,range))return;
                f.radius=radius;f.color=color;lights.push_back(f);
            };
            float flicker=.9f+.1f*std::sin(float(m_world.getClock()%60000)*.013f);
            const auto firePad=vigil::campPad(i);
            const int flameZ=vigil::ground(s.x()+firePad.x,s.y()+firePad.y)-s.z+2;
            if(vigil::lit(m_world.m_vigil->record,i))
                glow(firePad.x,firePad.y,flameZ,16,{1.f,.49f*flicker,.14f});
            if(i==0) {
                for(int side:{-1,1})glow(8*side,-77,5,17,{1.f,.46f*flicker,.12f});
                // Cold light through the slit in the west cliff, with a
                // narrow reflected band along the line of the stream.
                glow(-240,317,14,24,{.28f,.33f,.43f});
                glow(-217,281,18,31,{.18f,.24f,.34f});
                glow(-170,229,23,42,{.24f,.29f,.35f});
                glow(-76,205,18,30,{.22f,.28f,.36f});
                glow(-186,100,46,24,{.32f,.27f,.23f});
                glow(-188,289,16,21,{.16f,.27f,.36f});
                glow(-112,314,9,22,{.21f,.42f,.77f});
            }
            if(i==1) {
                glow(-4,56,9,29,{.35f,.42f,.55f});
                glow(5,49,5,13,{.23f,.21f,.20f});
                glow(-4,21,5,24,{.39f,.33f,.28f});
                glow(-4,19,19,25,{.51f,.39f,.28f});
                glow(-17,30,13,12,{.66f,.42f*flicker,.24f});
                glow(-38,22,18,17,{.37f,.31f,.27f});
                glow(-2,-69,13,17,{.84f,.49f*flicker,.19f});
                glow(-36,-94,16,18,{.51f,.38f*flicker,.22f});
                glow(-45,-122,21,17,{.55f,.39f*flicker,.26f});
                glow(-41,-105,29,35,{.24f,.29f,.36f});
                glow(0,-77,12,13,{1.f,.36f*flicker,.09f});
                glow(20,-13,8,12,{.88f,.52f*flicker,.26f});
                glow(-4,17,6,12,{.64f,.40f*flicker,.23f});
                glow(-4,3,8,11,{.62f,.38f*flicker,.19f});
                glow(-4,88,13,19,{.57f,.36f*flicker,.22f});
                for(int d:{-1,1}) {
                    for(int y:{-30,-5,26,49}) {
                        int height=vigil::ground(s.x()+16*d,s.y()+y)-s.z;
                        glow(16*d,y,height+3,12,{.73f,.42f*flicker,.18f});
                    }
                    glow(8*d,76,4,16,{.65f,.49f,.32f});
                }
                for(int n=0;n<4;++n) {
                    auto seat=vigil::throne(n);
                    const bool returned=(m_world.m_vigil->record.quests&vigil::bit(28+n))!=0;
                    const int gx=n==2?seat.x+5:seat.x;
                    const int gy=n==2?seat.y:seat.y-3;
                    if(returned)glow(gx,gy,vigil::throneRise(n)+6,11,{1.f,.44f*flicker,.13f});
                    else glow(gx,gy,vigil::throneRise(n)+4,11,{.52f,.37f*flicker,.20f});
                }
            }
            // Light entering through the cell grille, the patches of open
            // canopy on the Road, and the small lamps in occupied alcoves.
            if(i==2) {
                glow(-146,106,1,14,{.73f,.46f*flicker,.25f});
                glow(-272,162,21,16,{.58f,.36f*flicker,.19f});
                glow(-262,165,21,19,{.65f,.42f*flicker,.21f});
                glow(-250,153,20,18,{.46f,.30f*flicker,.16f});
                glow(-236,152,24,24,{.24f,.31f,.37f});
                for(int side:{-1,1})glow(11*side,-76,8,18,{.94f,.53f*flicker,.21f});
                glow(0,-39,18,40,{.34f,.47f,.65f});
            }
            if(i==3)glow(260,-118,-9,18,{.48f,.43f,.38f});
            if(i==4) {
                glow(-286,-155,10,33,{.39f,.42f,.39f});
                glow(-252,-167,15,39,{.34f,.37f,.42f});
                glow(-180,-103,24,27,{.40f,.43f,.37f});
                glow(156,96,8,28,{.48f,.48f,.36f});
                glow(-98,200,10,34,{.27f,.33f,.40f});
            }
            if(i==6) {
                glow(-285,260,8,24,{.17f,.24f,.29f});
                glow(-72,171,6,28,{.21f,.28f,.34f});
                glow(95,-124,16,19,{.39f,.33f,.21f});
                glow(21,-105,4,19,{.43f,.31f*flicker,.18f});
            }
            if(i==7) {
                glow(-85,136,5,14,{.60f,.42f*flicker,.26f});
                glow(132,157,-9,15,{.46f,.30f*flicker,.17f});
                glow(-147,-78,18,16,{.53f,.33f*flicker,.17f});
                glow(-136,44,2,15,{.47f,.28f*flicker,.12f});
                for(int side:{-1,1})glow(17*side,-50,2,21,{.28f,.18f*flicker,.08f});
            }
            // The buried halls have little sky. Bounce the lake's magma
            // along the surviving brickwork, with a cooler shaft through the
            // first row of cells and one at the bottom of the great hoist.
            if(i==8) {
                glow(238,-279,13,23,{.66f,.31f*flicker,.14f});
                glow(229,-253,15,24,{.39f,.20f,.11f});
                glow(227,-232,11,26,{.55f,.27f*flicker,.13f});
                glow(-170,37,11,18,{.65f,.35f*flicker,.18f});
                glow(151,-269,22,18,{.59f,.32f*flicker,.18f});
                glow(168,-284,24,17,{.38f,.32f,.28f});
                glow(-106,172,19,16,{.57f,.34f*flicker,.17f});
            }
            if(i==9)glow(-144,74,27,14,{.52f,.41f*flicker,.24f});
            if(i==9)glow(84,161,-13,15,{.46f,.36f*flicker,.25f});
            if(i==11) {
                glow(-311,215,8,26,{.26f,.34f,.42f});
                glow(-288,227,15,23,{.17f,.25f,.34f});
                glow(-271,236,16,18,{.21f,.27f,.34f});
            }
            #include "VigilLandLateLights.inl"
            if(i==28)glow(-284,161,17,25,{.13f,.17f,.29f});
            if(i==12)glow(90,177,7,16,{.67f,.45f*flicker,.23f});
            if(i==13)glow(-3,-2,4,15,{.56f,.39f*flicker,.26f});
            if(i==17) {
                glow(284,141,flameZ+3,28,{.17f,.19f,.27f});
                glow(-7,-44,7,25,{.20f,.23f,.36f});
                glow(11,-36,4,19,{.11f,.14f,.23f});
            }
            if(i==24)glow(38,-14,-2,23,{.56f,.32f*flicker,.21f});
            if(vigil::lit(m_world.m_vigil->record,i+vigil::Count)) {
                const auto fire=vigil::bossFire(i);
                glow(fire.x,fire.y,2-(i==3?vigil::OrchardDrop:0),14,{1.f,.52f*flicker,.16f});
            }
            for(int k=0;k<vigil::outposts(i);++k) {
                if(!vigil::lit(m_world.m_vigil->record,i+(2+k)*vigil::Count))continue;
                auto pt=vigil::outpost(i,k);
                glow(pt.x,pt.y,vigil::ground(s.x()+pt.x,s.y()+pt.y)-s.z+2,13,{1.f,.51f*flicker,.19f});
            }
            if(i==3&&vigil::brokenCourt(*m_world.m_vigil)) {
                for(int side:{-1,1})glow(17*side,-67,2-vigil::OrchardDrop,17,{1.f,.50f*flicker,.21f});
                glow(0,-48,11-vigil::OrchardDrop,32,{.31f,.46f,.68f});
            }
            if(i==9)for(int side:{-1,1}) {
                glow(12*side,-43,4,13,{.98f,.53f*flicker,.26f});
                glow(9*side,-68,12,22,{.66f,.78f,1.f});
            }
            if(i==23) {
                const auto &scene=*m_world.m_vigil;
                const int phase=vigil::phase(scene.viewPhases,i);
                glow(0,-68,7,22,{1.f,.6f*flicker,.4f});
                glow(30,-126,5,18,{.35f,.36f,.42f});
                if(phase>=2) {
                    const float fire=phase==2?1.f:.62f;
                    for(int side:{-1,1}) {
                        glow(16*side,-63,4,31,{fire,fire*.34f*flicker,.08f});
                        glow(21*side,-39,2,26,{fire,fire*.28f*flicker,.10f});
                        if(phase==3)glow(6*side,-48,4,19,{.31f,.17f,.57f*flicker});
                    }
                }
            }
            if(i==6)for(int j=0;j<3;++j) {
                auto pt=vigil::brazier(j);
                if(!(m_world.m_vigil->record.story&(vigil::Brazier<<j)))glow(pt.x,pt.y,3,21,{1.f,.59f*flicker,.13f});
            }
            if(vigil::vault(i)) {
                // Reflected light down the keel of the nave and in the
                // galleries, leaving the recesses between ribs in shadow.
                for(int y:{44,16,-9,-33,-54})
                    glow(0,y,6,27,{.42f,.61f,.68f});
                for(int flank:{-1,1})for(int y:{-30,30})
                    glow(flank*45,y,5,25,{.35f,.44f,.54f});
            }
            bool cold=i==9||i==10||i==11||i==17||i==21||i==22||i==28;
            for(int a:{-1,1}) {
                glow(a*60,-a*32,3,8,{.7f,.62f,.48f});
                for(int b:{-1,1})glow(a*22,-48+b*22,5,15,
                    cold?plasma::Vector<3,float>(.25f,.56f,.9f):plasma::Vector<3,float>(.85f,.38f,.14f));
            }
        }
    }
    if(NOVA_ON(CavernLights) && !m_mapOpen && viewerZone && viewerZone->m_cavernRelief && viewerZone->m_depthTownX>=0) {
        const int cx=viewerZone->m_depthTownX,cy=viewerZone->m_depthTownY,grade=viewerZone->m_depthGrade;
        if(std::abs(int(viewer[0])-cx)<50 && std::abs(int(viewer[1])-cy)<50) {
            constexpr int lamps[][3]={{5,-12,5},{6,-8,4},{18,-5,-14}};
            for(const auto &socket:lamps) {
                const int x=cx+socket[0],y=cy+socket[1],z=grade+socket[2];
                if(m_world.getBlock(x,y,z,nullptr).blockType()!=13)continue;
                FrameLight wick;
                wick.position={Fixed(x)+.5f,Fixed(y)-.15f,Fixed(z)+.6f};
                wick.color={.91f,.63f,.31f};wick.radius=socket[2]<0?12.f:8.5f;
                wick.shoreLamp=true;
                wick.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-wick.position).squaredLength();
                if(isSphereVisible(wick.position,wick.radius,range))lights.push_back(wick);
            }
        }
    }
    if(NOVA_ON(CavernLights) && !m_mapOpen && viewerZone && viewerZone->m_arenaKind) {
        const auto pitch=wollay::arenaSite(*viewerZone);
        for(int side : {-1,1})for(int flank : {-2,2})for(int end : {-3,3}) {
            const int x=pitch.x+side*(pitch.halfX-4)+flank;
            const int y=pitch.y+end,z=pitch.floor+3;
            const auto cap=m_world.getBlock(x,y,z,viewerZone);
            if(cap.blockType()!=13)continue;
            FrameLight spill;
            spill.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)+1.1f};
            spill.radius=5.2f;
            spill.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-spill.position).squaredLength();
            if(spill.distanceSquared>44.f*44.f || !isSphereVisible(spill.position,spill.radius,range))continue;
            spill.color={cap.color[0]/336.f,cap.color[1]/336.f,cap.color[2]/336.f};
            lights.push_back(spill);
        }
    }
    if(starSite) {
        const int inlays[][3]={{-2,-4,5},{2,-4,5},{-3,1,2},{3,1,2},{-3,3,2},{3,3,2}};
        for(const auto &seat:inlays) {
            const int x=starSite->x+seat[0],y=starSite->y+seat[1],z=starSite->z+seat[2];
            const auto block=m_world.getBlock(x,y,z,viewerZone);
            if(block.blockType()!=13)continue;
            FrameLight spill;
            spill.position={Fixed(x)+.5f,Fixed(y)-.16f,Fixed(z)+.5f};
            spill.radius=seat[1]<0?6.5f:5.2f;
            if(!isSphereVisible(spill.position,spill.radius,range))continue;
            spill.color={block.color[0]/302.f,block.color[1]/302.f,block.color[2]/302.f};
            spill.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-spill.position).squaredLength();
            lights.push_back(spill);
        }
    }
    if(impactAir) {
        const auto &site=viewerZone->m_skyFeature;
        const int sx=sky::fracture::sign(site.x),sy=sky::fracture::sign(site.y);
        for(const auto &facet:sky::fracture::lamps) {
            FrameLight spill;
            spill.position={Fixed(site.x+sx*facet.u)+.5f,Fixed(site.y+sy*facet.v)+.5f,
                            Fixed(site.z+sky::fracture::lampHeight(facet))+.35f};
            spill.radius=float(facet.radius);
            spill.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-spill.position).squaredLength();
            spill.color={facet.red/360.f,facet.green/360.f,facet.blue/360.f};
            lights.push_back(spill);
        }
    }
    for(const auto &entry:m_world.m_airships) {
        const auto *ship=entry.second;
        if(!ship || !isSphereVisible(ship->currentPosition,24.f,range))continue;
        if(ship->unused08==stillwater::hull) {
            FrameLight lantern;
            lantern.position=ship->currentPosition+plasma::Vector<3,Fixed>(Fixed(2),Fixed(3),Fixed(2));
            lantern.radius=13.f;
            lantern.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-lantern.position).squaredLength();
            lantern.color={.93f,.68f,.32f};
            lantern.shoreLamp=true;
            lights.push_back(lantern);
            continue;
        }
        if(sea_ships::hull(ship->unused08)) {
            // 2.2.12: a sailing ship's stern lantern (the frame at the transom, SeaShips.h).
            const int kind=sea_ships::kindOf(ship->unused08);
            const auto &s=sea_ships::spec(kind);
            double lx,ly,lz;
            sea_ships::toWorld(ship->currentRotation,ship->currentPosition,kind,-.6f,float(s.W/2)+.5f,
                               float(s.standZ)+3.5f,lx,ly,lz);
            FrameLight lantern;
            lantern.position=plasma::Vector<3,Fixed>(Fixed(lx),Fixed(ly),Fixed(lz));
            lantern.radius=15.f;
            lantern.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-lantern.position).squaredLength();
            lantern.color={.95f,.72f,.36f};
            lantern.shoreLamp=true;
            lights.push_back(lantern);
            continue;
        }
        if(ship->unused08!=omen::SpectralHull)continue;
        plasma::Matrix<float> heading;heading.identity();heading.rotateZ(ship->currentRotation);
        // The two glass panes in the stern railing illuminate the gangway and the water below.
        for(float side:{-2.f,2.f}) {
            FrameLight wick;
            const auto offset=heading*plasma::Vector<3,float>(side,-7.f,-1.5f);
            wick.position=ship->currentPosition+plasma::Vector<3,Fixed>(offset);
            wick.radius=13.f;
            wick.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-wick.position).squaredLength();
            float pulse=.94f+.06f*std::cos(m_world.getClock()*.003f+side);
            wick.color=plasma::Vector<3,float>(.34f,.95f,.73f)*pulse;
            wick.shoreLamp=true;
            lights.push_back(wick);
        }
    }
    NOVA_SPAN_END(CavernLights);
    // The game's flashes, fading with their age
    for (std::list<Light>::iterator it = m_lights.begin(); it != m_lights.end(); ++it) {
        FrameLight light;
        light.distanceSquared = (float)(m_cameraPosition - it->position).squaredLength();
        light.color = it->color * std::max(0.0f, 1.0f - (float)it->age / (float)it->duration);
        light.position = it->position;
        light.radius = it->radius;
        light.flash = true;
        lights.push_back(light);
    }
    // And the creatures' torches, lamps, buffs, glowing races and spells.
    NOVA_SPAN(CreatureLights);
    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin(); it != m_world.m_creatures.end();
         ++it) {
        Creature *creature = it->second;
        if (!creature || !(creature->m_entityData.hp > 0.0f))
            continue;
        Creature::EntityData &data = creature->m_entityData;
        if(wollay::pilgrim(data.questZone[2]) && (data.questZone[2]&255)==wollay::WagonHost &&
           solar.light<.57f) {
            FrameLight wick;
            wick.position=creature->m_drawnPosition+plasma::Vector<3,Fixed>(canvas::Frame(data).world(
                .20f,-1.10f,2.22f-.5f*data.appearance.size[2]));
            wick.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-wick.position).squaredLength();
            if(wick.distanceSquared<2304.f) {
                wick.radius=5.1f;wick.color={.73f,.42f,.14f};lights.push_back(wick);
            }
        }
        if(angling::showingRod(*creature) && (creature->m_rodCue.flags&(angling::GlowBait|angling::HasFish))==angling::GlowBait) {
            FrameLight paste;
            paste.position=creature->m_rodCue.lure;
            paste.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-paste.position).squaredLength();
            if(paste.distanceSquared<32.f*32.f) {
                paste.radius=1.6f;paste.color={.19f,.40f,.24f};lights.push_back(paste);
            }
        }
        const auto &clasp=creature->m_bindHold;
        if(clasp.visible(unsigned(m_world.getClock())) && (clasp.kind==schools::CinderBind || clasp.kind==schools::RimeBind)) {
            const float age=float(unsigned(m_world.getClock())-clasp.start);
            const float flash=binding::clamp01(1.f-std::abs(age-260.f)/255.f);
            if(flash>0.f) {
                FrameLight light;light.position=data.position;light.radius=1.6f+2.f*flash;
                light.color=(clasp.kind==schools::CinderBind?plasma::Vector<3,float>(.80f,.28f,.06f):plasma::Vector<3,float>(.18f,.42f,.53f))*flash;
                light.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-light.position).squaredLength();
                if(light.distanceSquared<48.f*48.f)lights.push_back(light);
            }
        }
        if(data.questZone[2]==wollay::fortressWraith &&
           plasma::Vector<3,float>(m_cameraPosition-creature->m_drawnPosition).squaredLength()<2304.f) {
            const float angle=creature->m_drawnRotation[2]*.017453293f;
            for(float side:{-.47f,.47f}) {
                FrameLight pupil;
                pupil.position=creature->m_drawnPosition+plasma::Vector<3,Fixed>(
                    Fixed(side*std::cos(angle)-.97f*std::sin(angle)),Fixed(side*std::sin(angle)+.97f*std::cos(angle)),Fixed(.58f));
                if(m_world.getBlock(toBlock(pupil.position[0]),toBlock(pupil.position[1]),toBlock(pupil.position[2]),nullptr).isSolid())continue;
                pupil.radius=2.6f;pupil.color={.11f,.41f,.15f};
                pupil.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-pupil.position).squaredLength();
                lights.push_back(pupil);
            }
        }
        if(wollay::groveCaster(data.questZone[2]) && creature->m_groveRayUntil>GetTickCount64()) {
            FrameLight engraving;
            engraving.position=creature->m_groveStone;
            engraving.radius=3.6f+2.2f*creature->m_groveReach;
            engraving.color={.11f,.52f,.56f};
            engraving.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-engraving.position).squaredLength();
            lights.push_back(engraving);
        }
        if (data.questZone[2]==wollay::runePortalNode &&
            (data.appearance.appearanceFlags&wollay::runePortalLit)) {
            // Both faces spill light onto the stones and the passing traveler.
            for (int side : {-1,1}) {
                FrameLight light;
                light.position=data.origin+plasma::Vector<3,Fixed>(0,1+side*2,4);
                light.radius=13.f;
                light.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-light.position).squaredLength();
                light.color=plasma::Vector<3,float>(.10f,.58f,.83f);
                lights.push_back(light);
            }
        }
        if(legacy::memorial(*creature)==legacy::Dead && (data.questZone[1]&legacy::FloatingMarker) &&
            solar.light<.5f) {
            FrameLight wick;
            // The wick occupies the brass cage above the starboard timber.
            wick.position=creature->m_drawnPosition+plasma::Vector<3,Fixed>(.08f,.20f,.56f);
            wick.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-wick.position).squaredLength();
            if(wick.distanceSquared<64.f*64.f) {
                wick.radius=4.2f+.12f*std::sin(m_world.m_clock*.006f);
                wick.color={.75f,.50f,.20f};lights.push_back(wick);
            }
        }
        if(data.questZone[2]==0x51540704 || data.questZone[2]==0x51540706) {
            // Only the actual returned eye lights the surface carving. Its buried
            // counterpart gives a small, warm point of orientation beneath the roof.
            static const auto stem=std::string(102,'z')+"-lanris-";
            static const int restored=nova::modelSlot("zz-nova-fieldcraft",stem+"restored.cub",-1);
            static const int buried=nova::modelSlot("zz-nova-fieldcraft",stem+"effigy.cub",-1);
            const bool shrine=data.questZone[2]==0x51540704;
            const int expected=shrine?restored:buried;
            if(expected>=0 && data.appearance.headModel==expected) {
                FrameLight eye;
                eye.position=data.origin+plasma::Vector<3,Fixed>(0,0,Fixed(shrine?1.7f:.9f));
                eye.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-eye.position).squaredLength();
                if(eye.distanceSquared<36.f*36.f) {
                    eye.radius=shrine?6.5f:4.5f;
                    eye.color=shrine?plasma::Vector<3,float>(.24f,.55f,.30f):
                                     plasma::Vector<3,float>(.50f,.33f,.13f);
                    lights.push_back(eye);
                }
            }
        }
        const auto wildVisitor=ecology::role(data.questZone[2]);
        if(ecology::roostSpirit(wildVisitor)) {
            const bool hart=wildVisitor==ecology::LanternHart;
            FrameLight glint;
            glint.position=creature->m_drawnPosition;
            glint.position[2]+=Fixed(hart?1.f:.25f);
            glint.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-glint.position).squaredLength();
            if(glint.distanceSquared<55.f*55.f) {
                glint.radius=(hart?5.f:3.5f)+.36f*std::sin(m_world.m_clock*.002f);
                glint.color=hart?plasma::Vector<3,float>(.77f,.54f,.15f):plasma::Vector<3,float>(.49f,.32f,.58f);
                lights.push_back(glint);
            }
        }
        // A torch in either hand.
        if (data.equipment.weaponRight.id == WeaponTorch || data.equipment.weaponLeft.id == WeaponTorch) {
            plasma::Matrix<float> turn;
            turn.identity();
            turn.rotateZ(data.rotation[2]);
            FrameLight light;
            light.position =
                creature->m_drawnPosition +
                plasma::Vector<3, Fixed>(turn * plasma::Vector<3, float>(0.5f, 1.0f, data.appearance.size[2] * 0.3f));
            light.radius = 32.0f;
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            light.color = plasma::Vector<3, float>(1.2f, 1.0f, 0.5f);
            // 2.2.16 (the player: walking down into the dungeon "I became the center of a huge light source"):
            // a carried torch lit 32 blocks round at 1.2, and after dark the lamp glow made that 41
            // blocks at more than full white. In a living world it is a warm 18-block pool.
            if (m_world.m_livingGeography) {
                // 2.2.17 (the player: "most light sources are still too bright"): 15 blocks at .78/.56/.27.
                light.radius = 15.0f;
                light.color = plasma::Vector<3, float>(.78f, .56f, .27f);
                // 2.2.18 (the village's noon yellow): a torch carried in the open by day (a guard's, a
                // walker's) is 40% as strong at noon; under a roof or below ground it keeps its light.
                // 2.2.19: 8% at noon (the warm pools round every walker in a village street by day).
                // 2.2.20 (white flashes): eased per carrier (carriedDayShare): the roof test is per block, so
                // a torch carried along a hall's tie beams or in and out of a doorway jumped between 8% and
                // full strength from one block to the next, a warm 15-block flash each time.
                if (daylight > 0.0f) light.color *= carriedDayShare(m_world, creature->m_id * 2, light.position, daylight,
                                                                    m_frameMilliseconds);
            }
            lights.push_back(light);
        }
        // The lamp, lit (key F), brighter and wider by its rarity.
        if (data.binaryToggles.lampOn && data.equipment.lamp.category == ItemCategoryLamp) {
            plasma::Matrix<float> turn;
            turn.identity();
            turn.rotateZ(data.rotation[2]);
            FrameLight light;
            light.position =
                creature->m_drawnPosition +
                plasma::Vector<3, Fixed>(turn * plasma::Vector<3, float>(0.5f, 1.0f, data.appearance.size[2] * 0.3f));
            light.radius = (float)(data.equipment.lamp.rarity * 8 + 10) + smithy::lampReach(data.equipment);
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            light.color = plasma::Vector<3, float>(0.6f, 0.5f, 0.4f) * (data.equipment.lamp.rarity * 0.25f + 0.75f);
            // 2.2.11: a new traveler's tallow stub (StarterKit.h) is a smaller, dimmer, warmer glow.
            if (starter::stub(data.equipment.lamp)) {
                light.radius = starter::StubRadius + smithy::lampReach(data.equipment);
                light.color = plasma::Vector<3, float>(starter::stubColor[0], starter::stubColor[1], starter::stubColor[2]);
            }
            // 2.2.16: a carried lamp lights the traveler's surroundings, not the whole hall: at most
            // 22 blocks and a soft colour (see the torch above).
            if (m_world.m_livingGeography) {
                // 2.2.17: at most 18 blocks, the brightest channel .64.
                light.radius = (std::min)(light.radius, 18.0f);
                // 2.2.18: Lamplighter and Night Lantern (the skill book) carry the light further.
                if (creature == m_player)
                    light.radius *= 1.0f + (std::max)(0.0f, (std::min)(0.6f, skill_tree::fx(*creature, skill_tree::FxLampRadius)));
                const float peak = (std::max)(light.color[0], (std::max)(light.color[1], light.color[2]));
                if (peak > .64f) light.color *= .64f / peak;
                // 2.2.18: in the open by day, as the torch above (2.2.19: 8% at noon; 2.2.20 eased).
                if (daylight > 0.0f) light.color *= carriedDayShare(m_world, creature->m_id * 2 + 1, light.position, daylight,
                                                                    m_frameMilliseconds);
            }
            lights.push_back(light);
        }
        // Buff 9 (a fire spell's).
        if (const auto *instant=creature->findBuff(BuffInstantFire)) {
            plasma::Matrix<float> turn;
            turn.identity();
            turn.rotateZ(creature->m_entityData.rotation[2]);
            FrameLight light;
            light.position =
                creature->m_drawnPosition +
                plasma::Vector<3, Fixed>(turn * plasma::Vector<3, float>(0.5f, 1.0f, data.appearance.size[2] * 0.3f));
            light.radius = 16.0f;
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            light.color = instant->visualId==element_arts::Overcharge ? plasma::Vector<3,float>(.23f,.42f,.68f) :
                          plasma::Vector<3,float>(.6f,.4f,0.f);
            lights.push_back(light);
        }
        // The lich and the deposits glow.
        if (data.race == RaceLich) {
            FrameLight light;
            light.position = creature->m_drawnPosition;
            light.radius = 16.0f;
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            light.color = plasma::Vector<3, float>(0.0f, 0.4f, 0.8f);
            lights.push_back(light);
        }
        if (data.race == RaceEmeraldDeposit) {
            FrameLight light;
            light.position = data.position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 1.5f));
            light.radius = 16.0f;
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            light.color = plasma::Vector<3, float>(0.1f, 0.5f, 0.1f);
            lights.push_back(light);
        }
        const auto bond=wollay::companionForm(m_world,*creature);
        if (bond!=wollay::SlimeForm::Young) {
            const auto &crest=wollay::slimeCrest(bond);
            FrameLight light;
            light.position=data.position+plasma::Vector<3,Fixed>(0,0,Fixed(data.appearance.size[2]*.64f));
            light.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-light.position).squaredLength();
            if (light.distanceSquared<32.f*32.f) {
                light.radius=3.2f;
                light.color=crest.light;
                lights.push_back(light);
            }
        }
        if (data.race == RaceSapphireDeposit) {
            FrameLight light;
            light.position = data.position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 1.5f));
            light.radius = 16.0f;
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            light.color = plasma::Vector<3, float>(0.1f, 0.1f, 0.5f);
            lights.push_back(light);
        }
        if (data.race == RaceRubyDeposit) {
            FrameLight light;
            light.position = data.position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 1.5f));
            light.radius = 16.0f;
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            light.color = plasma::Vector<3, float>(0.5f, 0.1f, 0.2f);
            lights.push_back(light);
        }
        if (data.race == RaceDiamondDeposit) {
            FrameLight light;
            light.position = data.position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 1.5f));
            light.radius = 16.0f;
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            light.color = plasma::Vector<3, float>(0.8f, 0.8f, 0.6f);
            lights.push_back(light);
        }
        // 2.2.11: a night creature's eyes glow, a small light at its head (NightRoster.h eyes).
        {
            float yr, yg, yb;
            if (night::eyes(data.questZone[2], data.race, yr, yg, yb)) {
                FrameLight eye;
                eye.position = creature->m_drawnPosition;
                eye.position[2] += Fixed(data.appearance.size[2] * .36f);
                if (data.appearance.appearanceFlags & (1 << AppearanceFlagHeadAimOrigin)) {
                    // A beast's head is ahead of its body (Creature::sightPosition).
                    const float yaw = data.rotation[2] * .0174533f, ahead = data.appearance.size[1] * .45f;
                    eye.position[0] += Fixed(-std::sin(yaw) * ahead);
                    eye.position[1] += Fixed(std::cos(yaw) * ahead);
                }
                eye.distanceSquared = (float)(m_cameraPosition - eye.position).squaredLength();
                if (eye.distanceSquared < 56.f * 56.f) {
                    eye.radius = 2.4f + .25f * data.appearance.size[0];
                    eye.color = plasma::Vector<3, float>(yr, yg, yb) * (.85f + .15f * std::sin(m_world.getClock() * .003f));
                    lights.push_back(eye);
                }
            }
        }
        // 2.2.10: a legendary beast's faint aura in its colour (RareElites.h).
        if (elites::legend(data.questZone[2]) && data.hp > 0.0f) {
            float er = 1.0f, eg = 1.0f, eb = 1.0f;
            elites::tint(data.questZone[2], er, eg, eb);
            FrameLight light;
            light.position = creature->m_drawnPosition;
            light.radius = 14.0f + data.appearance.size[0];
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            light.color = plasma::Vector<3, float>(er, eg, eb) * 0.35f;
            lights.push_back(light);
        }
        // AppearanceFlagTinted: the creature's own colour.
        if (data.appearance.appearanceFlags & (1 << AppearanceFlagTinted)) {
            FrameLight light;
            light.position = creature->m_drawnPosition;
            light.radius = 16.0f;
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            plasma::Vector<4, float> color = creature->color();
            light.color = plasma::Vector<3, float>(color[0], color[1], color[2]) * 0.5f;
            lights.push_back(light);
        }
        // The spells light the hands: abilities 28, 94, 95 and 36 always, 87..89, 92, 37, 38, 43 and 44
        // while they are prepared.
        int ability = data.currentAbility;
        if (ability == AbilitySupportRay || ability == AbilityFireRay || ability == AbilityFireBeam ||
            ability == AbilityChargeFireball ||
            ((ability == AbilityExplosion || ability == AbilityFireExplosion || ability == AbilityLava ||
              ability == AbilitySummon || ability == AbilityFireball || ability == AbilityWandFirebolt ||
              ability == AbilityWaterSplash || ability == AbilityWandWaterDrop) &&
             data.timeSinceAbility < creature->anticipationTime())) {
            plasma::Matrix<float> turn;
            turn.identity();
            turn.rotateZ(creature->m_drawnRotation[2]);
            FrameLight light;
            light.position =
                creature->m_drawnPosition +
                plasma::Vector<3, Fixed>(turn.transformDirection(plasma::Vector<3, float>(0.0f, 1.0f, 0.0f)));
            light.radius = 20.0f;
            light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
            const int material=foe::bolt::source(m_world,*creature);
            plasma::Vector<4,float> core,pigment,edge;
            const int school=mage::elementOf(data);
            mage::palette(school?school:foe::bolt::waterCast(ability)?ElementWater:ElementFire,core,pigment,edge);
            foe::bolt::tint(material,core,pigment,edge);
            light.color=plasma::Vector<3,float>(pigment[0],pigment[1],pigment[2]) *
                        (.3f+.03f*std::cos(data.timeSinceAbility*.01f));
            lights.push_back(light);
        }
        // With a hit combo, the equipment that has an effect colour glows in it: the weapons at the start
        // of their trails, the shoulder and chest pieces at the creature.
        float combo = (float)data.hitCombo / (float)creature->maxCombo();
        if (combo == 0.0f)
            continue;
        Creature::AnimationState &animation = creature->m_animationState;
        if (data.equipment.weaponRight.category == ItemCategoryWeapon) {
            plasma::Vector<4, float> effect = data.equipment.weaponRight.effectColor();
            if (effect[3] > 0.0f) {
                FrameLight light;
                light.position = plasma::Vector<3, Fixed>(-animation.m_originX, -animation.m_originY, Fixed(0)) +
                                 plasma::Vector<3, Fixed>(animation.m_trails[0][0]);
                light.radius = 10.0f;
                light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
                plasma::Vector<3, float> glow(effect[0], effect[1], effect[2]);
                light.color = combo * glow * 0.3f;
                lights.push_back(light);
            }
        }
        if (data.equipment.weaponLeft.category == ItemCategoryWeapon) {
            plasma::Vector<4, float> effect = data.equipment.weaponLeft.effectColor();
            if (effect[3] > 0.0f) {
                FrameLight light;
                light.position = plasma::Vector<3, Fixed>(-animation.m_originX, -animation.m_originY, Fixed(0)) +
                                 plasma::Vector<3, Fixed>(animation.m_trails[2][0]);
                light.radius = 10.0f;
                light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
                plasma::Vector<3, float> glow(effect[0], effect[1], effect[2]);
                light.color = combo * glow * 0.5f;
                lights.push_back(light);
            }
        }
        if (data.equipment.shoulder.category != ItemCategoryNone) {
            plasma::Vector<4, float> effect = data.equipment.shoulder.effectColor();
            if (effect[3] > 0.0f) {
                FrameLight light;
                light.position = data.position;
                light.radius = 10.0f;
                light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
                plasma::Vector<3, float> glow(effect[0], effect[1], effect[2]);
                light.color = combo * glow * 0.1f;
                lights.push_back(light);
            }
        }
        if (data.equipment.chest.category != ItemCategoryNone) {
            plasma::Vector<4, float> effect = data.equipment.chest.effectColor();
            if (effect[3] > 0.0f) {
                FrameLight light;
                light.position = data.position;
                light.radius = 10.0f;
                light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
                plasma::Vector<3, float> glow(effect[0], effect[1], effect[2]);
                light.color = combo * glow * 0.1f;
                lights.push_back(light);
            }
        }
    }
    NOVA_SPAN_END(CreatureLights);

    // The objects and items of the zones around the player that shine.
    NOVA_SPAN(ObjectLights);
    static int s_lightTimer = 0;
    float effectRange = range * 0.2f;
    int impactLights=0;
    for(const Particle &part:m_particles) {
        if(part.age<0 || (part.type!=journey::BladeFront && part.type!=journey::HammerFlash && part.type!=journey::BladeFlash))continue;
        if(!isSphereVisible(part.position,7.f,effectRange))continue;
        FrameLight pulse;pulse.position=part.position;
        const bool beam=part.type==journey::BladeFront;
        if(beam)pulse.position+=plasma::Vector<3,Fixed>(part.rotation*((std::min)(part.size,part.age*.032f)));
        else pulse.position[2]+=Fixed(.4f);
        const float fade=std::clamp(1.f-float(part.age)/part.lifetime,0.f,1.f);
        pulse.radius=beam?3.8f:3.f+4.f*fade;
        pulse.color=(part.type==journey::HammerFlash?plasma::Vector<3,float>(1.6f,.86f,.22f):
                     plasma::Vector<3,float>(.22f,1.02f,1.40f))*(beam?.78f:fade);
        pulse.distanceSquared=plasma::Vector<3,float>(pulse.position-m_cameraPosition).squaredLength();
        lights.push_back(pulse);
        if(++impactLights>=4)break;
    }
    float entityFadeEnd = range * 0.3f;
    float entityFadeStart = entityFadeEnd * 0.9f;
    float plantFadeStart = plantFadeEnd * 0.9f;
    s_lightTimer += m_frameMilliseconds;
    if (s_lightTimer > LightTimerPeriod)
        s_lightTimer = 0;
    auto lampColor=[&](const Zone::ObjectState &o) {
        if (!m_world.m_hasMarketWard) return o.type==StaticObjectStreetLight ? plasma::Vector<3,float>(1.2f,1.f,.8f):plasma::Vector<3,float>(1.2f,.8f,.4f);
        auto land=wollay::landAt(m_world.m_generationSeed,int(o.position[0]),int(o.position[1]),m_world.m_compactSettlements,m_world.m_livingGeography);
        auto glow=ecology::glow(ecology::lightStyle(land.biome,land.country));
        return plasma::Vector<3,float>(glow.r/220.f,glow.g/220.f,glow.b/220.f);
    };
    // 2.2.16 (the player: "there's one [campfire] in an inn and the entire building is glowing orange"): a
    // fire or lamp with a roof over it (a solid block 2..9 above, leaves aside) is indoors: its light
    // stops at about a room's size and is softer, so it lights its room, not the whole building and
    // the street. Looked up once per lamp place every 4 s.
    auto indoors=[&](const plasma::Vector<3,Fixed> &at) {
        static std::unordered_map<long long,std::pair<int,bool>> known;
        static int sweptAt=0;
        if(m_world.m_clock-sweptAt>60000 || m_world.m_clock<sweptAt) { known.clear(); sweptAt=m_world.m_clock; }
        const int x=int(at[0]),y=int(at[1]),z=int(at[2]);
        const long long key=((long long)(x&0xfffffff)<<36)^((long long)(y&0xfffffff)<<8)^(long long)(z&0xff);
        auto found=known.find(key);
        if(found!=known.end() && m_world.m_clock-found->second.first<4000 && m_world.m_clock>=found->second.first)
            return found->second.second;
        bool roof=false;
        // 2.2.20: 2..16 blocks up (was 2..9): a hall's hearth or brazier under a high roof is indoors too.
        for(int dz=2;dz<=16 && !roof;++dz) {
            const Block b=m_world.getBlock(x,y,z+dz,nullptr);
            roof=b.isSolid() && b.blockType()!=BlockLeaves && b.blockType()!=BlockTree;
        }
        known[key]={m_world.m_clock,roof};
        return roof;
    };
    auto settle=[&](FrameLight &light,float outdoorRadius,float indoorRadius) {
        light.steady=true;
        if(!m_world.m_livingGeography) return;
        // 2.2.18 (the player: "The lights are too dim inside, but outside and campfires are really good- they could
        // maybe be a bit brighter"): under a roof x.85 (was x.62) over a slightly larger room (the call
        // sites' indoor radii); in the open 10% brighter.
        if(indoors(light.position)) { light.radius=indoorRadius; light.color*=.85f; }
        else { light.radius=outdoorRadius; light.color*=1.10f; }
    };
    const plasma::Vector<3, Fixed> &center = m_player->m_entityData.position;
    int zoneX0 = (int)(((float)(int)center[0] - range) * (1.0f / float(BlocksPerZone)));
    int zoneX1 = (int)(((float)(int)center[0] + range) * (1.0f / float(BlocksPerZone)));
    int zoneY0 = (int)(((float)(int)center[1] - range) * (1.0f / float(BlocksPerZone)));
    int zoneY1 = (int)(((float)(int)center[1] + range) * (1.0f / float(BlocksPerZone)));
    for (int x = zoneX0; x <= zoneX1; x++) {
        for (int y = zoneY0; y <= zoneY1; y++) {
            Zone *zone = m_world.zone(x, y);
            if (!zone)
                continue;
            if(m_world.m_livingGeography && zone->m_pumpAxisY>=0 &&
               std::abs(int(center[0])/256-x)<=1 && std::abs(int(center[1])/256-y)<=1) {
                const auto site=wollay::caveSite(m_world,*zone);
                auto lit=[&](int wx,int wy,int height,float radius,plasma::Vector<3,float> color) {
                    plasma::Vector<3,Fixed> lamp{Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(height)+.4f};
                    const float d=plasma::Vector<3,float>(lamp-m_cameraPosition).squaredLength();
                    if(d>(50+radius)*(50+radius) || !isSphereVisible(lamp,radius,range))return;
                    FrameLight source;source.position=lamp;source.radius=radius;
                    source.distanceSquared=d;source.color=color;lights.push_back(source);
                };
                if(site.valid) {
                    const int ox=x*256,cy=site.blastY+56;
                    // A wedge entering between the original oak limbs fades
                    // with the actual outdoor day. The old worked bed and the
                    // mineral growths have their own much smaller pools.
                    if(site.hasTree && daylight>.02f)lit(site.treeX+1,site.treeY+2,site.treeZ-3,11.f,
                        plasma::Vector<3,float>(.58f,.61f,.44f)*daylight);
                    lit(ox+175,site.blastY-3,site.floorZ-3,7.f,{.58f,.24f,.075f});
                    lit(ox+187,site.blastY+4,site.floorZ-3,7.f,{.51f,.20f,.06f});
                    auto shelf=[&](int u,int v,int dz,float radius,plasma::Vector<3,float> tint) {
                        lit(ox+u,cy+v,heights::tunnelFloor(site.floorZ,u)+dz,radius,tint);
                    };
                    shelf(163,10,8,8.f,{.29f,.39f,.68f});
                    shelf(143,-10,4,6.f,{.23f,.32f,.47f});
                    for(int sign:{-1,1}) {
                        int u=heights::rooms[heights::Lake]+sign*8;
                        shelf(u,sign*(heights::roomWidth(u)-1),2,8.f,{.24f,.43f,.46f});
                    }
                    for(int u:{61,75})shelf(u,-4,3,6.f,{.70f,.45f,.21f});
                    const int bed=zone->m_pumpBed;
                    const int pump=zone->m_pumpIndex;
                    lit(ox+69,cy+5,bed+6,11.f,{.68f,.42f,.19f});
                    const bool open=pump>=0 && pump<int(zone->m_objects.size()) &&
                                    zone->m_objects[pump].active==StaticObjectActive;
                    lit(ox+69,cy-6,bed+1,open?11.f:6.f,open?plasma::Vector<3,float>(.19f,.76f,.74f):
                                                              plasma::Vector<3,float>(.17f,.24f,.31f));
                    lit(ox+65,cy-16,bed,6.f,{.65f,.39f,.15f});
                    if(float(m_cameraPosition[2])<bed+6) {
                        auto lamp=[&](int x,int d,int h,float radius,plasma::Vector<3,float> tint) {
                            lit(ox+69+x,cy-d,bed+h,radius,tint);
                        };
                        for(int d:{24,38,48})lamp(0,d,reservoir::grade(d)+3,11.f,{.18f,.58f,.60f});
                        for(auto p:reservoir::caches)lamp(p.x,p.d,-28,21.f,{.92f,.50f,.16f});
                        for(auto p:reservoir::groves)lamp(p.x,p.d,-32,22.f,{.13f,.67f,.71f});
                        for(auto p:reservoir::pipes)lamp(p.x-4,p.d,-20,22.f,{.28f,.35f,.68f});
                        lamp(40,79,-27,18.f,{.29f,.60f,.58f});
                        lamp(71,107,-30,16.f,{.17f,.35f,.57f});
                    }
                }
            }
            if(zone->m_redWatch.count && redwatch::lit(m_world,*zone)) {
                const auto &a=zone->m_redWatch;
                plasma::Vector<3,Fixed> pos{Fixed(a.x)+.5f,Fixed(a.y)+.5f,Fixed(a.z)+3.6f};
                if(isSphereVisible(pos,19.f,range)) {
                    FrameLight glow;glow.position=pos;glow.radius=19.f;
                    glow.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-pos).squaredLength();
                    glow.color=plasma::Vector<3,float>(1.25f,.73f,.29f)*(1.f-daylight);
                    lights.push_back(glow);
                }
            }
            for (std::vector<Zone::Object>::iterator object = zone->m_objects.begin(); object != zone->m_objects.end();
                 object++) {
                if(m_world.m_vigil&&vigil::absent(*m_world.m_vigil,object->unused38))continue;
                if(m_world.m_vigil&&vigil::fixture(object->unused38)) {
                    const int k=vigil::slot(object->unused38);
                    if(!vigil::represented(vigil::area(object->unused38),k))continue;
                }
                if(m_world.m_livingGeography && surface_shrines::roadStatue(*object)) {
                    constexpr float offsets[][2]={{0,-.84f},{.84f,0},{0,.84f},{-.84f,0}};
                    auto &step=offsets[object->rotation&3];
                    const auto jewel=object->position+plasma::Vector<3,Fixed>(step[0],step[1],2.74f);
                    const float d=plasma::Vector<3,float>(m_cameraPosition-jewel).squaredLength();
                    if(d<900 && isSphereVisible(jewel,2.6f,range)) {
                        FrameLight glow;glow.position=jewel;glow.radius=2.6f;
                        glow.distanceSquared=d;glow.color={.34f,.18f,.47f};lights.push_back(glow);
                    }
                }
                if(hill::shell(object->unused38)) {
                    const auto lip=object->position+plasma::Vector<3,Fixed>(0,2,2);
                    if(std::abs(float(m_cameraPosition[2]-lip[2]))<13.f && isSphereVisible(lip,14.f,range)) {
                        FrameLight glow;
                        glow.position=lip;
                        glow.radius=12.f;
                        glow.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-lip).squaredLength();
                        const float shine=(object->unused38&1)?1.f:.74f;
                        glow.color=plasma::Vector<3,float>(.98f,.73f,.40f)*shine;
                        lights.push_back(glow);
                    }
                }
                if(guild::surveyFind(object->unused38) && guild::surveyTheme(object->unused38)==0 &&
                   zone->m_depthTownX>=0 && std::abs(float(object->position[2]-center[2]))<8.f) {
                    // The back wall has the witness cut; its nearby fork sits
                    // on a separate one-course assay table, in front of it.
                    auto mark=object->position+plasma::Vector<3,Fixed>(0,5,.3f);
                    if(isSphereVisible(mark,7.f,range)) {
                        FrameLight light;light.position=mark;light.radius=6.f;
                        light.distanceSquared=plasma::Vector<3,float>(mark-m_cameraPosition).squaredLength();
                        light.color={.30f,.36f,.53f};lights.push_back(light);
                    }
                }
                if(wollay::isHome(*object) && wollay::homeRole(*object)==wollay::Deed &&
                   (wollay::homeTier(*object)==1 || wollay::homeTier(*object)==2)) {
                    const auto ember=object->position+plasma::Vector<3,Fixed>(wollay::HearthX,10+wollay::HearthY,wollay::HearthHeight-1);
                    const auto lit=ember+plasma::Vector<3,Fixed>(0,-.7f,.7f);
                    if(isSphereVisible(lit,8.f,range)) {
                        const auto &fuel=m_world.getBlock(int(ember[0]),int(ember[1]),int(ember[2]),zone);
                        if(fuel.blockType()==BlockBuilding && fuel.color==wollay::cottageEmbers()) {
                            FrameLight glow;glow.position=lit;glow.radius=8.f;
                            glow.distanceSquared=plasma::Vector<3,float>(m_cameraPosition-lit).squaredLength();
                            glow.color=plasma::Vector<3,float>(.84f,.40f,.17f);
                            // 2.2.16: a hearth's embers glow over the hearth, not the cottage.
                            glow.color=plasma::Vector<3,float>(.62f,.30f,.13f);glow.radius=6.5f;glow.steady=true;
                            // 2.2.17 (the player: "Campfires and most light sources are still too bright"): .50/.24/.10, 5.5 blocks.
                            glow.color=plasma::Vector<3,float>(.50f,.24f,.10f);glow.radius=5.5f;
                            // 2.2.18 (the player: "The lights are too dim inside"): .58/.28/.12 over 6.5 blocks.
                            glow.color=plasma::Vector<3,float>(.58f,.28f,.12f);glow.radius=6.5f;
                            lights.push_back(glow);
                        }
                    }
                }
                // Type 50 lights at its top at night.
                if (object->type == StaticObjectStreetLight &&
                    isSphereVisible(object->position +
                                        plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, object->size[2])),
                                    20.0f, range)) {
                    FrameLight light;
                    light.position = object->position +
                                     plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, object->size[2]));
                    light.radius = 20.0f;
                    light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
                    if(m_world.m_livingGeography)light.radius=14.f;
                    light.color = lampColor(*object) * (1.0f - daylight);
                    if(m_world.m_livingGeography)
                        light.color*=palette::glassShimmer(unsigned(int(object->position[0])*31+int(object->position[1])),m_world.m_clock);
                    light.shoreLamp=true;
                    // 2.2.16 (the player: "lanterns are also way too bright"): a street lamp is 80% as bright,
                    // 12 blocks round (8 under a roof).
                    // 2.2.17 (the player: "Campfires and most light sources are still too bright, and the shadows they
                    // cast are really hard to see"): 66%, 10 blocks round (7 under a roof).
                    if(m_world.m_livingGeography) light.color*=.66f;
                    // 2.2.18: 11 blocks in the open (x1.10 in settle), 8.5 under a roof (x.85).
                    settle(light,11.f,8.5f);
                    lights.push_back(light);
                }
                #include "VigilHearth.inl"
                // Types 51 and 65, warmer.
                // 2.2.16: the frame's fires, for their embers, smoke and crackle (NovaFx.inl), seen or not.
                if ((object->type == StaticObjectFireStreetLight || object->type == StaticObjectCampfire) &&
                    burning && !wollay::wardStation(object->unused38) && m_world.m_livingGeography)
                    fx::noteFire(*this, object->position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                        0.0f, 0.0f, object->type == StaticObjectCampfire ? object->size[2] * .35f : object->size[2])),
                        object->type == StaticObjectCampfire);
                if ((object->type == StaticObjectFireStreetLight || object->type == StaticObjectCampfire) &&
                    burning && !wollay::wardStation(object->unused38) &&
                    isSphereVisible(object->position, 32.0f, range)) {
                    FrameLight light;
                    light.position = object->position +
                                     plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, object->size[2]));
                    light.radius = 20.0f;
                    light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
                    if(hearth)light.color={1.15f,.57f,.19f};
                    else light.color=(object->type==StaticObjectFireStreetLight?lampColor(*object):plasma::Vector<3,float>(1.2f,.8f,.4f))*(1.f-daylight);
                    // Open flames flicker a little, each out of step with its neighbours.
                    if(m_world.m_livingGeography)
                        light.color*=palette::flicker(unsigned(int(object->position[0])*31+int(object->position[1])),m_world.m_clock);
                    light.shoreLamp=object->type==StaticObjectFireStreetLight && !hearth;
                    if(light.shoreLamp && m_world.m_livingGeography)light.radius=14.f;
                    // 2.2.16 (the player: "campfires are WAY too bright"): a campfire was a 20-block light at
                    // 1.2/.8/.4 (and the night's lamp glow made it 26 blocks at more than full white). It
                    // is now a 13-block warm pool (9 under a roof), a fire lamp 11 (7 indoors).
                    if(m_world.m_livingGeography) {
                        // 2.2.17 (the player: "Campfires and most light sources are still too bright"): a campfire is
                        // .62/.41/.21 (was .78/.52/.26) over 11 blocks (8 under a roof), a fire lamp x.64 over 9 (6).
                        if(object->type==StaticObjectCampfire) light.color=light.color*(.62f/1.2f);
                        else light.color*=.64f;
                    }
                    // 2.2.18: a campfire 12 blocks in the open at .68/.45/.23 (settle's x1.10), 9.5 under a roof
                    // at .53/.35/.18; a fire lamp 10 (7.5).
                    if(object->type==StaticObjectCampfire) settle(light,12.f,9.5f);
                    else settle(light,10.f,7.5f);
                    lights.push_back(light);
                }
            }
            // The items on the ground that shine (and are not hidden).
            for (std::vector<Zone::ZoneItem>::iterator item = zone->m_items.begin(); item != zone->m_items.end();
                 item++) {
                if (item->hiddenTimeRemaining != 0 || !(item->item.lightColor().squaredLength() > 0.0f))
                    continue;
                plasma::Vector<3, Fixed> position(item->position[0], item->position[1], item->position[2] + 3);
                if (!isSphereVisible(position + plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(0)), 16.0f,
                                     plantFadeEnd))
                    continue;
                FrameLight light;
                light.position = position;
                light.radius = 16.0f;
                light.distanceSquared = (float)(m_cameraPosition - light.position).squaredLength();
                light.color = item->item.lightColor();
                lights.push_back(light);
            }
        }
    }
    // Regional motes, glowing flowers, wisps and the animated landmark pools below town.
    NOVA_SPAN_END(ObjectLights);
    if(NOVA_ON(Motes)) {
        NOVA_SCOPE(Motes);
        region_light::spawnMotes(*this,daylight,viewerZone,mineAir?mineFloor:-1,cavernAir,underwater);
        // Patch 754: a cracked wall sheds a grain of its own stone now and then (CrackedWalls.h); it falls and is gone.
        if(cavernAir && !underwater && m_player && !m_mapOpen)
            cracked_walls::dust(m_world,m_player->sightPosition(),m_world.getClock(),
                [&](float x,float y,float z,float r,float g,float b){
                    Particle grain;
                    grain.type=ParticleLitCube;grain.lifetime=1100;grain.size=.07f;
                    grain.position=plasma::Vector<3,Fixed>(Fixed(x),Fixed(y),Fixed(z));grain.startPosition=grain.position;
                    grain.velocity={0.f,0.f,-.4f};grain.color={r*.92f+.06f,g*.92f+.06f,b*.92f+.05f,1.f};
                    m_particles.push_front(grain);});
    }
    if(NOVA_ON(FloraLights)) {
        NOVA_SCOPE(FloraLights);
        region_light::addLights(*this,lights,range);
    }
    if(NOVA_ON(CavernLights) && !m_drawPlayerOnly && !m_mapOpen) {
        NOVA_SCOPE(CavernLights);
        const bool scarPools=basinAir && viewerZone->m_scarLandscape;
        const bool active=galleryAir && (mineAir || scarPools);
        // Preserve the Abyss layer's progressively dimmer lighting.
        float gain=1.f;
        if(scarPools && wollay::abyss::world(m_world)) {
            const auto depth=viewerZone->m_scarInstance?viewerZone->m_scarInstance:viewerZone->m_scarBasin;
            if(depth>=wollay::abyss::Start)
                gain=wollay::abyss::layers[wollay::abyss::layerOf(depth)].dim*
                     wollay::abyss::stageDim(wollay::abyss::viewStage());
        }
        region_light::floorLights(*this,lights,range,active?viewerZone:nullptr,mineAir?mineFloor:-1,gallery,gain);
    }
    if(NOVA_ON(MeteorSky)) {
        NOVA_SCOPE(MeteorSky);
        meteor_sky::spawn(*this,skyHidden,underwater);
    }
    storm_sky::spawn(*this,skyHidden,underwater);
    wonder_sky::spawn(*this,skyHidden,underwater); // 2.2.39: great falls, aurora and Veil paths, fog banks
    {
        // 2.2.16: the particle effects (Options::particles) and the campfire crackle (NovaFx.inl).
        fx::Context air;
        air.daylight=daylight; air.drizzle=drizzle;
        air.cavern=cavernAir; air.underwater=underwater; air.skyHidden=skyHidden;
        fx::tick(*this,air);
        spirit_glow::tick(*this,daylight,cavernAir); // 2.2.39 (WeaponGlow.inl)
    }
    floor_sky::weather(*this,floorSky);   // 2.2.12: the floor sky's ash, snow, spores, bubbles or motes
    ::cube::nova_perf::countLights(lights.size());
    NOVA_SPAN(LightAssign);
    // 2.2.11: after dark every light is shaped to pool on the ground and walls (LampGlow.h).
    // 2.2.12: under a floor's own sky the lamps glow as its light is dark (a day-lit land's barely).
    // 2.2.16 (the player: going down the dungeon stair "I became the center of a huge light source ... when I
    // went further it stopped"): the lamp darkness jumped from the stair's day (0) to the cavern's 1 in
    // one frame at the Landing, so every lamp, the carried one first, widened and brightened at once.
    // It now eases (about 0.6 s, a frame after a freeze counted as 50 ms), and the stair's own depth
    // (buried) counts as dark, so the change happens gradually on the way down.
    float lampDark=NOVA_ON(LampGlow)?(floorSky.active?floor_sky::darkness(floorSky):
                                            lamp_glow::darkness(daylight,cavernAir,underwater)):0.f;
    if(NOVA_ON(LampGlow) && !floorSky.active) lampDark=(std::max)(lampDark,buried);
    {
        static float easedDark=-1.f;
        const float ms=(std::min)(50.f,(std::max)(0.f,float(m_frameMilliseconds)));
        if(easedDark<0.f || m_mapOpen || m_drawPlayerOnly) easedDark=lampDark;
        else easedDark+=(lampDark-easedDark)*(1.f-std::exp(-ms/600.f));
        lampDark=easedDark;
    }
    if(lampDark>0.f) {
        NOVA_SCOPE(LampGlow);
        for(auto &light:lights) if(!light.flash && !light.cavernPool) lamp_glow::shape(&light.color[0],light.radius,
            mineAir && cavernAir ? lampDark*.32f : lampDark);
    }
    // 2.2.19 (RENDER C, white flashes): a point light whose colour or reach is not a number lights every
    // surface of its chunk (and, among the nearest sixteen, every creature) to the cap for the frame; a
    // runaway one (an effect's pulse stacked on the lamp glow) floods its walls to white. Such lights are
    // dropped, and a colour is held to 2.5 a channel, a reach to 128 blocks.
    {
        const bool firstLanding=atLanding && viewerZone;   // patch 712: any linked floor's Landing
        const int landingY=firstLanding?viewerZone->m_depthTownY+landingFrame.origin+caverns::grand_stair::yAt(
            landingFrame.north,caverns::grand_stair::Foot+17):0;
        size_t kept=0;
        for(size_t i=0;i<lights.size();++i) {
            FrameLight &light=lights[i];
            const bool finite=std::isfinite(light.radius) && std::isfinite(light.color[0]) && std::isfinite(light.color[1]) &&
                std::isfinite(light.color[2]) && std::isfinite(light.distanceSquared);
            if(!finite || !(light.radius>0.f)) { if(!finite) ++flash_trace::state().sanitized; continue; }
            if(firstLanding && !light.flash && !light.cavernPool) {
                const float x=float(light.position[0]-Fixed(viewerZone->m_depthTownX));
                const float y=float(light.position[1]-Fixed(landingY));
                const float blend=std::clamp((39.f-std::hypot(x,y))/15.f,0.f,1.f);
                light.color*=1.f-.65f*blend;
                light.radius*=1.f-.28f*blend;
            }
            for(int k=0;k<3;++k) light.color[k]=std::clamp(light.color[k],0.f,2.5f);
            light.radius=(std::min)(light.radius,128.f);
        if(castleRoom && !light.flash)light.color*=.66f;
            if(light.cavernPool) {
                // The survey already separates pools. Apply only a safety
                // ceiling here; a flash must never extinguish a stationary lamp.
                light.radius=(std::min)(26.f,light.radius);
                const float peak=(std::max)({light.color[0],light.color[1],light.color[2]});
                if(peak>1.46f)light.color*=1.46f/peak;
            } else if(mineAir && cavernAir) {
                // Limit both the footprint and the total energy near a lamp.
                // Preserve hue and fade the contribution of overlapping sources.
                light.radius=(std::min)(light.radius,light.flash?9.f:15.f);
                float energy=0.f;
                const float peak=(std::max)({light.color[0],light.color[1],light.color[2]});
                for(size_t j=0;j<kept && energy<2.f;++j) {
                    const auto &other=lights[j];
                    if(other.cavernPool)continue;
                    const float d2=plasma::Vector<3,float>(light.position-other.position).squaredLength();
                    if(d2>=other.radius*other.radius)continue;
                    const float w=1.f-std::sqrt(d2)/other.radius;
                    energy+=w*w*(std::max)({other.color[0],other.color[1],other.color[2]});
                }
                const float ceiling=(light.flash?.74f:.62f)/(1.f+energy*1.35f);
                if(peak>ceiling)light.color*=ceiling/peak;
            }
            if(kept!=i) lights[kept]=light;
            ++kept;
        }
        lights.resize(kept);
    }

    // Nearest first; each light goes to the chunks it reaches, sixteen a chunk at most, and the
    // nearest sixteen light everything else.
    std::sort(lights.begin(), lights.end(),
              [this](const FrameLight &a, const FrameLight &b) { return a.distanceSquared < b.distanceSquared; });
    // Only the render thread populates these slots. Keep the count across
    // mesh retirement until the old values have been cleared, including
    // when the ring reuses the chunk for a different part of the world.
    const size_t chunks = size_t(m_viewDistance) * size_t(m_viewDistance);
    static std::vector<size_t> litSlots;
    for(size_t i:litSlots) {
        if(i>=chunks) continue;
        Chunk &chunk=m_chunks[i];
        for(int j=0;j<chunk.lightCount;++j) {
            chunk.lightPositions[j]={0.f,0.f,0.f,0.f};
            chunk.lightColors[j]={0.f,0.f,0.f};
        }
        chunk.lightCount=0;
    }
    litSlots.clear();
    // 2.2.17 (the player: "Walking through the town gate made lights at the gate flash breifly"): a chunk kept
    // the sixteen lights nearest the camera that reached it, so where more than sixteen reach one
    // chunk (a gate with its lamps, the windows, the walkers' lamps and eyes) the set changed with
    // every step of the camera and a lamp's pool on that chunk went out and came back. A chunk now
    // keeps the sixteen that light it most (brightness by reach over the chunk's nearest point),
    // which does not depend on where the camera is.
    static std::vector<std::array<uint64_t,16>> previousLights, nextLights;
    static std::vector<unsigned char> previousCounts, nextCounts;
    previousLights.resize(chunks);
    nextLights.resize(chunks);
    previousCounts.resize(chunks);
    nextCounts.assign(chunks,0);
    static std::vector<float> slotScore;
    slotScore.resize(chunks*16); // Scores are read only after all 16 slots were written.
    // A discarded light must fade out at the nearest edge of the first
    // chunk that cannot hold it, on every side of that edge.
    static std::vector<size_t> slotLight;
    slotLight.resize(chunks*16);
    auto trimAt=[&](size_t n,int x,int y) {
        auto &source=lights[n];
        const float half=.5f*BlocksPerChunk;
        const float dx=(std::max)(0.f,std::abs(float(source.position[0]-Fixed(x*BlocksPerChunk))-half)-half);
        const float dy=(std::max)(0.f,std::abs(float(source.position[1]-Fixed(y*BlocksPerChunk))-half)-half);
        source.radius=(std::min)(source.radius,std::sqrt(dx*dx+dy*dy));
    };
    for (std::vector<FrameLight>::iterator light = lights.begin(); light != lights.end(); light++) {
        int x0 = (int)(light->position[0] - light->radius) / BlocksPerChunk;
        int y0 = (int)(light->position[1] - light->radius) / BlocksPerChunk;
        int x1 = (int)(light->position[0] + light->radius) / BlocksPerChunk;
        int y1 = (int)(light->position[1] + light->radius) / BlocksPerChunk;
        uint64_t lampId = 0;
        if (light->steady) {
            // Fixed positions survive a camera-origin change. Moving lights
            // keep their ordinary instantaneous ranking.
            lampId = 14695981039346656037ull;
            for (int axis=0; axis<3; ++axis)
                lampId = (lampId ^ uint64_t(light->position[axis].raw)) * 1099511628211ull;
            lampId |= 1;
        }
        const float reachSquared = (std::max)(.01f, light->radius * light->radius);
        const float peak = (std::max)(light->color[0], (std::max)(light->color[1], light->color[2]));
        for (int x = x0; x <= x1; x++) {
            for (int y = y0; y <= y1; y++) {
                if (x < m_chunkOrigin[0] || y < m_chunkOrigin[1] || x >= m_chunkOrigin[0] + m_viewDistance ||
                    y >= m_chunkOrigin[1] + m_viewDistance || x < 0 || y < 0 || x >= ChunksPerWorld ||
                    y >= ChunksPerWorld)
                    continue;
                const int index = (y % m_viewDistance) * m_viewDistance + x % m_viewDistance;
                Chunk *chunk = &m_chunks[index];
                const float cx = float(light->position[0] - Fixed(x * BlocksPerChunk + BlocksPerChunk / 2));
                const float cy = float(light->position[1] - Fixed(y * BlocksPerChunk + BlocksPerChunk / 2));
                const float dx = (std::max)(0.f, std::fabs(cx) - BlocksPerChunk * .5f);
                const float dy = (std::max)(0.f, std::fabs(cy) - BlocksPerChunk * .5f);
                const float reach = 1.f - (dx * dx + dy * dy) / reachSquared;
                if (reach <= 0.f || peak <= 0.f) continue;
                // Inside a chunk, every lamp used to score its peak alone.
                // Weight room coverage and hold a stationary pool across its
                // small flame cycle when sixteen or more lights compete.
                const float coverage = .75f + .25f * reachSquared / (reachSquared + cx*cx + cy*cy);
                const auto &oldSlots = previousLights[index];
                const auto oldEnd = oldSlots.begin()+previousCounts[index];
                const bool held = lampId && std::find(oldSlots.begin(),oldEnd,lampId)!=oldEnd;
                const float score = peak * reach * reach * coverage * (held ? 1.23f : 1.f);
                float *scores = &slotScore[size_t(index) * 16];
                int slot;
                if (chunk->lightCount < 16) {
                    if(!chunk->lightCount)litSlots.push_back(index);
                    slot = chunk->lightCount++;
                } else {
                    slot = 0;
                    for (int j = 1; j < 16; j++)
                        if (scores[j] < scores[slot]) slot = j;
                    if (scores[slot]>=score) {
                        trimAt(size_t(light-lights.begin()),x,y);
                        continue;
                    }
                    trimAt(slotLight[size_t(index)*16+slot],x,y);
                }
                slotLight[size_t(index)*16+slot]=size_t(light-lights.begin());
                scores[slot]=score;
                nextLights[index][slot] = lampId;
                plasma::Vector<3, float> position(light->position +
                                                  plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0)));
                chunk->lightPositions[slot] =
                    plasma::Vector<4, float>(position[0], position[1], position[2], light->radius);
                chunk->lightColors[slot] = light->color;
            }
        }
    }
    for(size_t k:litSlots) {
        nextCounts[k]=static_cast<unsigned char>(m_chunks[k].lightCount);
        for(int j=0;j<m_chunks[k].lightCount;++j)
            m_chunks[k].lightPositions[j][3]=lights[slotLight[k*16+j]].radius;
    }
    previousLights.swap(nextLights);
    previousCounts.swap(nextCounts);
    // 2.2.17: the sixteen that light the creatures and objects are those reaching the traveler most
    // (distance over radius from the traveler), not the nearest to the camera, for the same reason.
    std::vector<int> nearest(lights.size());
    for (size_t i = 0; i < lights.size(); i++) nearest[i] = int(i);
    int lightCount = std::min((int)lights.size(), 16);
    {
        const plasma::Vector<3, Fixed> &focus = m_player ? m_player->m_entityData.position : m_cameraPosition;
        std::vector<float> key(lights.size());
        for (size_t i = 0; i < lights.size(); i++)
            key[i] = plasma::Vector<3, float>(lights[i].position - focus).squaredLength() /
                     (std::max)(1.0f, lights[i].radius * lights[i].radius);
        std::partial_sort(nearest.begin(), nearest.begin() + lightCount, nearest.end(),
                          [&key](int a, int b) { return key[a] < key[b] || (key[a] == key[b] && a < b); });
    }
    for (int i = 0; i < lightCount; i++) {
        FrameLight &light = lights[nearest[i]];
        plasma::Vector<3, float> position(light.position +
                                          plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0)));
        pointLightPositions[i] = plasma::Vector<4, float>(position[0], position[1], position[2], light.radius);
        pointLightColors[i] = light.color;
    }

    NOVA_SPAN_END(LightAssign);
    // Cloud banks gather over both dry and humid regions under the approaching front.
    const auto skyline=walkingView && !skyHidden && !underwater && !floorSky.active && !m_drawPlayerOnly?
        high_towers::locate(*this,realmFloor):high_towers::Landmark{};
    NOVA_SPAN(Clouds);
    plasma::Vector<4, float> darkness = .5f*(skyColor0+skyColor1);
    darkness[3]=daylight;
    m_shader->applyCloud();
    m_shader->setDarknessColor(darkness);
    // Alpha: clouds at 1.5x the terrain fog. 2.2.9: at most 1,050 blocks, so with the longer render
    // reach a cloud is still all sky colour before it leaves the 13 x 13 ring (>= ~1,160 blocks out).
    m_shader->setFogScale((std::min)(1050.f,(countryAir?meshedSight:m_visibleTerrainSight)*1.5f));
    const plasma::Vector<4,float> cloudColor(1.f-.42f*cloudBank,1.f-.41f*cloudBank,
        1.f-.38f*cloudBank,daylight+.24f*(1.f-daylight)*cloudBank);
    m_shader->setMaterialColor(cloudColor);
    // Rain clouds lose Alpha's sky-blue tint and turn grey with the front.
    if(cloud) cloud->m_tint=plasma::Vector<3,unsigned char>((unsigned char)(120.f*cloudBank),
        (unsigned char)(100.f+24.f*cloudBank),(unsigned char)(200.f-68.f*cloudBank));
    m_shader->setLight(frontLight,backLight,lightDirection,fogColor);
    if(cloud && !m_drawPlayerOnly && !underwater && !skyHidden &&
       (realmFloor || cloudBank>.02f || ashAir>.2f || (m_world.blendedHumidity(weatherX,weatherY)>.01f &&
        m_world.blendedFirelands(weatherX,weatherY)<.01f))) {
        const plasma::Vector<3, Fixed> &camera = m_cameraPosition;
        // 2.2.8: one cloud per 200-block cell, kept inside its cell. The 2.2.6
        // overcast stretched every cloud up to 2.4x across and gave each its own
        // drift phase, so neighbours swept through one another and their faces
        // cut in and out. Now the front only widens a cloud until its footprint
        // fills 186 of the cell's 200 blocks (never smaller than Alpha's), the
        // whole sky drifts as one, and the clouds draw farthest first so their
        // translucent night and dusk faces blend instead of clipping each other.
        struct CloudDraw { plasma::Matrix<float> model; float distance; float appear; };
        CloudDraw draws[169];
        int drawCount=0;
        const float footprint=float((std::max)(1,(std::max)(cloud->sizeX(),cloud->sizeY())));
        // A cloud may drift over the spire from a neighbouring cell. Raise
        // the bank over the central wards, following the actual city datum.
        // The blend is in world space so panning does not move the clouds.
        const float clearBase=skyline?float(skyline.base+architecture::CrownTop+148):0.f;
        std::optional<wollay::realms::Plan> cloudPlan;
        if(realmFloor)cloudPlan.emplace(m_world.m_generationSeed,realmFloor);
        const float drift=float(m_world.m_time)*(6.2831853f/86400000.f);
        const plasma::Vector<3,float> driftOffset(42.f*std::sin(drift),18.f*std::cos(drift),0.f);
        for (int i = -6; i <= 6; i++) {
            for (int j = -6; j <= 6; j++) {
                int cellX = (int)camera[0] / 200 + i;
                int cellY = (int)camera[1] / 200 + j;
                float chance = (noise((double)cellX, (double)cellY) + 1.0f) * 0.5f;
                plasma::Vector<3, Fixed> position(Fixed(cellX*200),Fixed((cellX%2+cellY*2)*100),Fixed(0));
                float wet;
                if(cloudPlan) {
                    const auto q=wollay::realms::country::ground(*cloudPlan,int(position[0])-cloudPlan->origin.x*256-128,
                        int(position[1])-cloudPlan->origin.y*256-128);
                    wet=.43f+.19f*q.wet;
                    position[2]=Fixed((std::max)(q.top,q.water)+std::clamp(12+int(12.f*q.wet),0,24));
                } else wet=m_world.blendedHumidity(int(position[0]),int(position[1]));
                float density=(std::max)(ashAir*.29f,(std::max)((std::min)(1.f,1.12f*cloudBank),wet>.3f?wet*.8f:0.f));
                if(chance>=density)continue;
                // 2.2.9: a cloud that the gathering or clearing front adds or takes away thins in
                // and out over the last .05 of density instead of popping (alpha below).
                const float appear=(std::min)(1.f,(density-chance)/.05f);
                if(!cloudPlan) {
                    const float lift = m_world.vegetationDensity((int)position[0], (int)position[1], 0);
                    position[2] = Fixed(m_world.terrainHeight((int)position[0], (int)position[1], 0) + lift * 100.0f);
                    if (position[2] < 0)position[2] = Fixed(0);
                }
                // The first coordinate uses the cell's x twice; the second uses its y.
                position[2] += Fixed(noise((double)(cellX * 16 + cellX), (double)(cellY * 19)) * 50.0f + 170.0f);
                // Follow the clock shared between travelers. The motion is continuous across midnight.
                position+=plasma::Vector<3,Fixed>(driftOffset);
                position[2]-=Fixed(53.f*cloudBank+14.f*ashAir);
                if(skyline) {
                    const float dx=std::abs(float(position[0]-Fixed(skyline.x)));
                    const float dy=std::abs(float(position[1]-Fixed(skyline.y)));
                    // The central ribs need a clear gap, while the outskirts
                    // still get low cloud on the horizon above the curtain wall.
                    constexpr float full=architecture::CrownRadius+182.f;
                    const float t=std::clamp((full+190.f-std::max(dx,dy))/190.f,0.f,1.f);
                    const float base=float(position[2]);
                    const float raised=clearBase+.28f*std::max(0.f,base-110.f);
                    position[2]+=Fixed(std::max(0.f,raised-base)*t*t*(3.f-2.f*t));
                }
                // A cell sampled on the sea can drift across a tall district.
                // Keep its whole footprint above the adjoining skyline, not
                // just above the ground at the cloud's remote centre.
                if(ashSky>=0) {
                    int ceiling=0;
                    for(const auto &s:vigil::sites) {
                        const int dx=std::abs(cellX*200-s.x()),dy=std::abs((cellX%2+cellY*2)*100-s.y());
                        if(dx<=544 && dy<=526)ceiling=(std::max)(ceiling,int(s.z)+136);
                    }
                    if(position[2]<Fixed(ceiling))position[2]=Fixed(ceiling);
                }
                float scale = noise((double)(cellX * 16 - cellX), (double)(cellY * 23)) * 2.0f + 7.0f;
                const float room=(std::max)(1.f,186.f/(scale*footprint));
                const float wide=(std::min)(1.f+1.42f*cloudBank+.35f*ashAir,room);
                const float deep=(std::min)(1.f+.69f*cloudBank,room);
                plasma::Matrix<float> cloudModel;
                cloudModel.identity();
                cloudModel.translate(plasma::Vector<3, float>(
                    position + plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0))));
                cloudModel.scale(scale*wide,scale*deep,scale*(1.f-.49f*cloudBank));
                cloudModel.rotateZ((float)((cellY + cellX) * 90));
                cloudModel.translate(cloud->sizeX() * -0.5f, cloud->sizeY() * -0.5f, 0.0f);
                const plasma::Vector<3,float> gap(position-camera);
                float shown=appear;
                if(skyline) {
                    // A bank already lost in the terrain haze must not leave
                    // a sky-coloured rectangle over the distant stonework.
                    const float fogRange=(std::min)(1050.f,(countryAir?meshedSight:m_visibleTerrainSight)*1.5f);
                    const float edge=std::sqrt(gap.squaredLength())-93.f;
                    if(edge>=fogRange)continue;
                    shown*=std::clamp((fogRange-edge)/110.f,0.f,1.f);
                }
                if(ashSky>=0) {
                    // Keep an ascending cage or glider out of an opaque cloud.
                    const float dx=(std::max)(0.f,std::abs(gap[0])-93.f);
                    const float dy=(std::max)(0.f,std::abs(gap[1])-93.f);
                    const float dz=(std::max)(0.f,std::abs(gap[2])-scale*float(cloud->sizeZ()));
                    const float clear=std::sqrt(dx*dx+dy*dy+dz*dz);
                    if(clear<9.f)continue;
                    shown*=std::clamp((clear-9.f)/21.f,0.f,1.f);
                    // Clouds are drawn after the sky. Let a bank thin as its
                    // outer edge crosses the corona or its falling ember.
                    // Use the world bearing so turning the camera cannot
                    // bring a cloud bank in and out of existence.
                    if(dyingSun) {
                        const float span=std::sqrt(vigilDisc[0]*vigilDisc[0]+92.f*92.f);
                        const float ux=vigilDisc[0]/span,uy=92.f/span;
                        const float along=ux*gap[0]-uy*gap[1];
                        const float cross=std::abs(uy*gap[0]+ux*gap[1]);
                        const float reach=.5f*scale*footprint;
                        const float halfDepth=reach*(ux*wide+uy*deep);
                        const float halfSide=reach*(uy*wide+ux*deep);
                        if(along+halfDepth>0.f) {
                            const float slope=vigilDisc[2]/span;
                            const float rim=(ashSky==20?14.f:11.f)/span;
                            const float tail=rim+15.f/span;
                            const float sideGap=cross-halfSide-rim*(along+halfDepth);
                            const float lower=(slope-tail)*(along-(slope>tail?halfDepth:-halfDepth));
                            const float upper=(slope+rim)*(along+halfDepth);
                            const float lowGap=lower-gap[2]-scale*float(cloud->sizeZ());
                            const float highGap=gap[2]-upper;
                            const float edge=(std::max)(sideGap,(std::max)(lowGap,highGap));
                            if(edge<=0.f)continue;
                            const float k=std::clamp(edge/48.f,0.f,1.f);
                            shown*=k*k*(3.f-2.f*k);
                        }
                    }
                }
                if(menuVista) {
                    // 2.2.222f: the title camera hangs about as high as the cloud base. No cloud
                    // stands within 360 blocks of it (thinning in over the next 90), so the view
                    // never opens beside or inside one.
                    const float clear=(std::sqrt(gap[0]*gap[0]+gap[1]*gap[1])-360.f)/90.f;
                    if(clear<=0.f) continue;
                    shown=(std::min)(shown,clear);
                }
                draws[drawCount].model=cloudModel;
                draws[drawCount].distance=gap.squaredLength();
                draws[drawCount].appear=shown;
                ++drawCount;
            }
        }
        std::sort(draws,draws+drawCount,[](const CloudDraw &l,const CloudDraw &r){return l.distance>r.distance;});
        for (int n=0;n<drawCount;++n) {
            plasma::Vector<4,float> color=cloudColor;
            color[3]*=draws[n].appear;
            m_shader->setMaterialColor(color);
            m_shader->setMatrices(draws[n].model, view, m_projectionMatrix);
            cloud->draw();
        }
        m_shader->setMaterialColor(cloudColor);
    }

    NOVA_SPAN_END(Clouds);
    // The distant, fully fogged land must leave the drawn sky intact.
    // Set this after the clouds and restore the solid material before UI.
    const float backdrop[4]={fixedSky && !underwater && !skyHidden && !m_drawPlayerOnly ? 1.f : 0.f,0,0,0};
    m_device->SetPixelShaderConstantF(14,backdrop,1);
    // The chunks, nearest first, each with the point lights that reach it.
    m_shader->apply();
    m_shader->setLight(frontLight, backLight, lightDirection, terrainAmbient);
    m_shader->setDarknessColor(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f));
    // 2.2.16: the shadow maps (Options::shadows, NovaShadows.inl) for this world pass; off() after it.
    shadows::Cast shadowCast;
    {
        shadows::Frame shadowFrame;
        shadowFrame.lightDirection=lightDirection;
        shadowFrame.frontLight=frontLight; shadowFrame.backLight=backLight;
        shadowFrame.daylight=daylight; shadowFrame.cloudBank=cloudBank; shadowFrame.moonLit=moonLit;
        shadowFrame.cavern=cavernAir; shadowFrame.underwater=underwater; shadowFrame.skyHidden=skyHidden;
        shadowFrame.lights=&lights; shadowFrame.frameMilliseconds=float(m_frameMilliseconds);
        // 2.2.17b: the rope bridges near the camera sway for the casters and the world pass alike.
        rope_sway::set(*this);
        shadowCast=shadows::prepare(*this,shadowFrame);
    }
    NOVA_SPAN(FarTerrain);
    traceFrame.native=int(visibleChunks.size());
    if(countryAir && NOVA_ON(FarTerrain)) {
        country_horizon::draw(*this,view,visibleChunks,tint,moonBounce,worldSight);
        traceFrame.ground=int(m_countryView.terrainTiles);traceFrame.cover=int(m_countryView.voxelTiles);
    }
    else {
        m_countryView.drawnReach=m_countryView.chartSight=0;
        m_countryView.terrainTiles=m_countryView.voxelTiles=m_countryView.outlinedTowns=0;
    }
    NOVA_SPAN_END(FarTerrain);
    NOVA_SPAN(LegendSky);
    if(!cavernAir && NOVA_ON(LegendSky))legends::drawWhales(*this,view);
    if(!cavernAir && NOVA_ON(LegendSky))legends::drawBirds(*this,view);
    // 2.2.40: the Endless Tower on the skyline, past the drawn country (EndlessTowerView.inl).
    if(!cavernAir && NOVA_ON(LegendSky))endless_tower::drawFar(*this,view);
    NOVA_SPAN_END(LegendSky);
    // Clouds and the whale use a separate horizon. Restore the terrain's
    // own air before drawing the chunks, props and remaining creatures.
    m_shader->setFogScale(worldSight);
    if(fogTheme>=0) recordMineAir(*m_shader,fogTheme,basinAir,m_loadedMeshRadius,m_cameraPosition);
    if(NOVA_ON(LegendSky)) {
        NOVA_SCOPE(LegendSky);
        legends::drawWindglass(*this,view);
        if(starSite)legends::drawStarVault(*this,*viewerZone,view);
        legends::drawRemains(*this,view); // 2.2.39: bodies left in the wild (WildStories.h)
        heights::drawReachLife(*this,view); // 2.2.40: cloud rays round a sky cluster's upper reaches
    }
    // 2.2.20: the room's own light (see roomFill above) for the chunks, props and creatures of this world
    // pass; shadows::off clears it (NovaShadows.inl zero) for the bloom, the interface and its models.
    if(roomFill[3]>0.f && !m_drawPlayerOnly) m_device->SetVertexShaderConstantF(104,roomFill,1);
    if (m_drawPlayerOnly)
        visibleChunks.clear();
    std::sort(visibleChunks.begin(), visibleChunks.end(),
              [this](Chunk *a, Chunk *b) { return a->squaredCameraDistance < b->squaredCameraDistance; });
    m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    m_shader->setMoonBounce(moonBounce);
    {
        plasma::Vector<4,float> lampResponse;
        lamp_glow::response(lampDark,&lampResponse[0]);
        m_shader->setLampResponse(lampResponse);
    }
    float rainFilm=0.f;
    if(openCountry && !cavernAir && !sealedVault && !authoredWeather) {
        // Roads and roofs stay dark for about four and a half real minutes after the drops stop.
        int minutes=skyState.minute-45,day=skyState.day;
        if(minutes<0){minutes+=1440;--day;}
        auto earlier=sky::at(m_world.m_generationSeed,day,minutes*60000);
        rainFilm=(std::max)(drizzle,.48f*sky::rainfall(earlier,m_world.m_generationSeed,weatherX,weatherY));
        // Snowfall leaves no wet sheen (StormWeather.h snowShare).
        if(auto *weatherField=m_world.getField(weatherX,weatherY))
            rainFilm*=1.f-storm::snowShare(weatherField->temperature);
    }
    if(authoredWeather)rainFilm=ashLand==6?.46f:ashLand==0?.26f:drizzle;
    auto creatureSkyLight=[&](Creature &creature) {
        const auto &p=creature.m_entityData.position;
        // Reflected crypt light must also reach the rig beneath a solid
        // vaulted roof. Leave the ordinary sky contribution above this floor.
        const int bounce=sealedVault && vigil::vault(vigil::where(p))?142:ashLand==1?164:ashLand==0?184:authoredWeather?133:0;
        const int base=(std::max)(bounce,int(m_world.cubeLight(int(p[0]),int(p[1]),int(p[2]-.1f),nullptr,0)));
        if(moonBounce[3]<.002f)return base/255.f;
        const auto eye=creature.sightPosition();
        const int upper=m_world.cubeLight(int(eye[0]),int(eye[1]),int(eye[2]),nullptr,0);
        return (base+.72f*moonBounce[3]*(std::max)(0,upper-base))/255.f;
    };
    // The plants and objects beyond their fade distance, drawn translucent after everything else,
    // farthest first.
    std::vector<DeferredSprite> deferred;
    // 2.2.12: under a floor's own sky nothing above its sky line is drawn, from here to the end of the
    // world pass (FloorSky.inl, CubeShader::SkyCut); the blocks and collision are unchanged.
    const bool skyCut=floorSky.active && !m_drawPlayerOnly;
    if(skyCut) m_shader->setSkyCut(floor_sky::cut(*this,floorSky,m_projectionMatrix,view));
    // Build the view only from opaque terrain in the current draw. No
    // queries, GPU readbacks, cached visibility or simulation-side flags.
    terrain_screen::View screening;
    const bool collectPanels=walkingView && !skyCut;
    int savedSlices=0, savedPlants=0, savedItems=0, savedObjects=0, savedBodies=0;
    auto screened=[&](const plasma::Vector<3,Fixed> &at,float radius,int &saved) {
        if(!collectPanels)return false;
        const auto d=at-m_cameraPosition;
        if(!screening.hidden(float(d[0]),float(d[1]),float(d[2]),radius))return false;
        ++saved;return true;
    };
    auto inView=[&](const Chunk &chunk,const terrain_screen::Mesh &mesh,bool water) {
        // The full chunk can span the surface and several floors. Test
        // the selected solid or water range independently in draw space.
        const auto &bounds=water?mesh.liquid:mesh.rock;
        if(bounds.hi<bounds.lo)return true;
        const float x=float(Fixed(chunk.drawPosition[0]*32)+m_drawOriginX);
        const float y=float(Fixed(chunk.drawPosition[1]*32)+m_drawOriginY);
        for(const auto &plane:m_frustum) {
            float z=float(mesh.baseZ+(plane[2]<0.f?bounds.lo:bounds.hi));
            if(plane[0]*(x+(plane[0]<0.f?0.f:32.f))+plane[1]*(y+(plane[1]<0.f?0.f:32.f))+
               plane[2]*z+plane[3]<-1.5f) {++savedSlices;return false;}
        }
        return true;
    };
    NOVA_SPAN(TerrainDraw);
    // Patch 700 (the player: "The new render distance is perfect, but now the game is running at a lower
    // framerate"): most of the chunks the longer reach added are far ones that hold no lamp and draw
    // no plants. Each used to upload its sixteen (empty) point lights, the tint and the alpha again.
    // A chunk with no light that follows one which also had none and drew only its terrain now keeps
    // the state already set.
    bool plainTerrain=false;
    for (std::vector<Chunk *>::iterator it = visibleChunks.begin(); it != visibleChunks.end(); it++) {
        Chunk *chunk = *it;
        EnterCriticalSection(&chunk->lock);
        if (!chunk->chunkBuffers.empty()) {
            const bool unlit=chunk->lightCount==0;
            if(!(unlit && plainTerrain)) {
                m_shader->setMaterialColor(tint);
                shadowCast.matchLights(m_device,chunk->lightPositions);
                m_shader->setPointLights(chunk->lightPositions, chunk->lightColors);
                m_shader->setAlpha(1.0f);
            }
            plainTerrain=unlit;
            if(rainFilm>.005f)m_shader->setRainFilm({rainFilm,daylight,0,0});
            for (std::list<ChunkBuffer *>::iterator buffer = chunk->chunkBuffers.begin();
                 buffer != chunk->chunkBuffers.end(); buffer++) {
                if (!(*buffer)->solidCount)
                    continue;
                const auto *mesh=static_cast<const terrain_screen::Mesh *>(*buffer);
                if(!inView(*chunk,*mesh,false))continue;
                // The chunk's origin is its coordinates times BlocksPerChunk (shifted by 5).
                plasma::Matrix<float> chunkModel;
                chunkModel.identity();
                chunkModel.translate((float)(Fixed(chunk->drawPosition[0] << 5) + m_drawOriginX),
                                     (float)(Fixed(chunk->drawPosition[1] << 5) + m_drawOriginY), (float)(*buffer)->baseZ);
                m_shader->setMatrices(chunkModel, view, m_projectionMatrix);
                (*buffer)->draw(m_device,false,[]{ ::cube::nova_perf::countDraw(); });
                if(collectPanels && !mesh->panels.empty()) {
                    const float origin[]={float(Fixed(chunk->drawPosition[0]*32)-m_cameraPosition[0]),
                                          float(Fixed(chunk->drawPosition[1]*32)-m_cameraPosition[1]),
                                          float(Fixed(mesh->baseZ)-m_cameraPosition[2])};
                    if(std::abs(origin[0]+16.f)<108.f && std::abs(origin[1]+16.f)<108.f &&
                       origin[2]<92.f && origin[2]>-346.f)
                        for(const auto &wall:mesh->panels)screening.offer(wall,origin);
                }
            }
            if(rainFilm>.005f)m_shader->setRainFilm({0,0,0,0});
            // The chunk's plants, near enough.
            plasma::Vector<3, float> offset(chunk->center - m_cameraPosition);
            float limit = plantFadeEnd + BlocksPerChunk;
            if (!(offset.squaredLength() > limit * limit)) {
                plainTerrain=false;   // its plants set their own colours and lights
                int index = 0;
                static std::vector<NearPlant> nearPlants; // the game thread's; reused chunk to chunk
                nearPlants.clear();
                for (std::list<Plant>::iterator plant = chunk->plants.begin(); plant != chunk->plants.end(); ++plant) {
                    index++;
                    if (plant->type==PlantMeadowBell || plant->type==PlantMeadowPoppy) {
                        const int bx=int(plant->position[0]);
                        if (omenSky.kind!=omen::Flowers || omenSky.strength<.18f ||
                            std::abs(bx-omen::flowerFront(omenSky,bx/1024))>=65) continue;
                    }
                    // The canopy emitter sheds a coloured leaf now and then.
                    if (plant->type == PlantLeafEmitter) {
                        if ((m_world.getClock() + m_frameMilliseconds) / 1000 != m_world.getClock() / 1000 &&
                            rand() % (m_world.m_hasMarketWard && skyState.season==sky::Season::Autumn?6:16) == 0) {
                            Particle mote;
                            mote.age = 0;
                            mote.position = plant->position;
                            // The original draws y, x in that order.
                            mote.velocity = 4.0f * plasma::Vector<3, float>(rand() / float(RAND_MAX) - 0.5f,
                                                                            rand() / float(RAND_MAX) - 0.5f, -0.5f);
                            mote.rotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                            // The original draws z, y, x in that order.
                            mote.spin = 10.0f * plasma::Vector<3, float>(rand() / float(RAND_MAX) - 0.5f,
                                                                         rand() / float(RAND_MAX) - 0.5f,
                                                                         rand() / float(RAND_MAX) - 0.5f);
                            mote.color =
                                plasma::Vector<4, float>(plant->color[0], plant->color[1], plant->color[2], 1.0f);
                            if (m_world.m_hasMarketWard && skyState.season==sky::Season::Autumn) {
                                mote.color={.69f,.31f+.11f*(index&1),.105f,1.f};
                                mote.size=.37f;
                            } else mote.size=0.5f;
                            if(m_world.m_hasMarketWard) {
                                const int x=int(plant->position[0]),y=int(plant->position[1]);
                                const auto wind=ecology::prevailing(m_world.m_generationSeed,x,y);
                                const float gust=ecology::wind(m_world.m_generationSeed,x,y,m_world.m_clock);
                                mote.velocity[0]=mote.velocity[0]*.38f+wind.x*gust*2.3f;
                                mote.velocity[1]=mote.velocity[1]*.38f+wind.y*gust*2.3f;
                            }
                            mote.type = ParticleLeaf;
                            mote.matrix.identity();
                            mote.lifetime = 20000;
                            mote.collidesWithBlocks = true;
                            m_particles.push_front(mote);
                        }
                        continue;
                    }
                    if (plant->type < 0 || plant->type >= (int)m_plantSprites.size() || plant->type == 18)
                        continue;
                    Sprite *sprite = m_plantSprites[shore_banks::bankPlant(plant->type)
                    ?shore_banks::appearance(plant->type,sky::at(m_world.m_generationSeed,m_world.m_day,m_world.m_time).season):plant->type];
                    if (!sprite)
                        continue;
                    float radius =
                        (float)(sprite->sizeX() > sprite->sizeZ() ? sprite->sizeX() : sprite->sizeZ()) * plant->scale;
                    if (!isSphereVisible(plant->position +
                                             plasma::Vector<3, Fixed>(Fixed(0), Fixed(0),
                                                                      Fixed(sprite->sizeZ() * 0.5f * plant->scale)),
                                         radius, plantFadeEnd))
                        continue;
                    const float breadth=(std::max)(radius,float(sprite->sizeY())*plant->scale);
                    if(screened(plant->position+plasma::Vector<3,Fixed>(Fixed(0),Fixed(0),Fixed(sprite->sizeZ()*.5f*plant->scale)),
                                breadth+.5f,savedPlants))continue;
                    float distanceSquared =
                        plasma::Vector<3, float>(
                            plant->position +
                            plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(sprite->sizeZ() * 0.5f * plant->scale)) -
                            m_cameraPosition)
                            .squaredLength();
                    if (distanceSquared > plantFadeStart * plantFadeStart) {
                        DeferredSprite later;
                        later.plant = &*plant;
                        later.distanceSquared = distanceSquared;
                        later.index = index;
                        deferred.push_back(later);
                        continue;
                    }
                    nearPlants.push_back({&*plant, sprite, distanceSquared, index});
                }
                // Patch 756: the chunk's near plants as one run, grouped by model.
                std::stable_sort(nearPlants.begin(), nearPlants.end(),
                                 [](const NearPlant &a, const NearPlant &b) { return a.model < b.model; });
                g_plantRun = PlantRun();
                g_plantRun.active = true;
                for (const NearPlant &near_ : nearPlants)
                    renderPlant(*near_.plant, near_.distanceSquared, plantFadeEnd, plantFadeStart, near_.index, view,
                                m_projectionMatrix, tint);
                g_plantRun = PlantRun();
                nearPlants.clear();
            }
        }
        LeaveCriticalSection(&chunk->lock);
    }
    if(skyline)
        high_towers::draw(*this,skyline,worldSight,countryAir?countryReach+420.f:2000.f,tint);
    shadowCast.matchLights(m_device,pointLightPositions);
    m_shader->setPointLights(pointLightPositions, pointLightColors);

    NOVA_SPAN_END(TerrainDraw);
    // The items on the ground and the objects of the zones around the player.
    NOVA_SPAN(GroundObjects);
    if(!m_drawPlayerOnly)glade::impressions(*this,view,drizzle);
    if (!m_drawPlayerOnly) {
        for (int x = zoneX0; x <= zoneX1; x++) {
            for (int y = zoneY0; y <= zoneY1; y++) {
                // Patch 731 (the player, 2026-12-09: "the frame rate in grand cities is absolutely garbage"): nothing here
                // is drawn past the fade's end, yet every object of every zone in the view range was weighed (some
                // eighty zones, thousands of objects each in a capital). A zone wholly beyond the fade is passed by.
                {
                    const double cx = double(m_cameraPosition[0]), cy = double(m_cameraPosition[1]);
                    const double x0 = double(x) * BlocksPerZone, y0 = double(y) * BlocksPerZone;
                    const double dx = cx < x0 ? x0 - cx : cx > x0 + BlocksPerZone ? cx - (x0 + BlocksPerZone) : 0.;
                    const double dy = cy < y0 ? y0 - cy : cy > y0 + BlocksPerZone ? cy - (y0 + BlocksPerZone) : 0.;
                    const double reach = double(entityFadeEnd) + 32.;
                    if (dx * dx + dy * dy > reach * reach)
                        continue;
                }
                Zone *zone = m_world.zone(x, y);
                if (!zone)
                    continue;
                // Keep identical visibility radii. A display outside the
                // horizontal range cannot pass the later 3D sphere test.
                // Reject it before item sprite lookup and the shop rules.
                const auto &camera=m_cameraPosition;
                const long long limit=Fixed(entityFadeEnd+1.f).raw;
                auto distant=[&](const auto &p) {
                    return std::abs(p[0].raw-camera[0].raw)>limit || std::abs(p[1].raw-camera[1].raw)>limit;
                };
                int index = -1;
                for (std::vector<Zone::ZoneItem>::iterator item = zone->m_items.begin(); item != zone->m_items.end();
                     item++) {
                    index++;
                    if (item->hiddenTimeRemaining != 0 || distant(item->position))
                        continue;
                    if (guild_board::herbHidden(*this, *item)) continue; // Patch 733
                    if(item->flags&(1<<ZoneItemFlagCivicCargo)) {
                        auto *carrier=m_world.creatureByID(item->reservedId);
                        if(carrier && wollay::orders::fieldLoad(carrier->m_entityData.questZone[2])==item->item.id)
                            continue; // The original item is already visible at its carrier's detached hand.
                    }
                    Sprite *sprite = m_world.m_spriteManager.itemSprite(&item->item);
                    if (!sprite)
                        continue;
                    float radius = (float)sprite->sizeX() * 0.7f * item->scale;
                    plasma::Vector<3, Fixed> position = item->position;
                    // A dropped item bounces once.
                    if (item->dropTime > 0) {
                        const float t = std::clamp(item->dropTime / 500.f, 0.f, 1.f);
                        // The random part of dropTime staggers the release. Never draw below the floor.
                        position[2] += Fixed(1.6f * t * (2.f - t));
                    }
                    if (!m_player->canUseFormula(item->item))
                        continue;
                    if (!isSphereVisible(position + plasma::Vector<3, Fixed>(
                                                        Fixed(0), Fixed(0), Fixed(sprite->sizeZ() * 0.5 * item->scale)),
                                         radius, entityFadeEnd))
                        continue;
                    const float itemExtent=float((std::max)({sprite->sizeX(),sprite->sizeY(),sprite->sizeZ()}))*item->scale;
                    if(screened(position,itemExtent*1.5f+1.f,savedItems))continue;
                    plasma::Matrix<float> itemModel;
                    itemModel.identity();
                    itemModel.translate((float)(position[0] + m_drawOriginX), (float)(position[1] + m_drawOriginY),
                                        (float)position[2]);
                    itemModel.scale(item->scale, item->scale, item->scale);
                    if((item->flags&(1<<ZoneItemFlagGeneratedMaterial)) && glade::find(item->item)==glade::Nectar) {
                        float turn=glade::ease((m_world.m_time/3600000.f-(glade::Sunset-.6f)-.001f*(int(position[0])%256))*1.6f);
                        if(m_world.m_time<glade::Sunrise*glade::Hour)turn=1.f;
                        float r=.76f+.33f*turn;
                        itemModel.scale(r,r,.75f+.4f*turn);
                        itemModel.rotateX(18.f*(1.f-turn)+3.f*std::sin(m_world.m_clock*.003f+int(position[1])%256));
                    }
                    // In the light of its block.
                    plasma::Vector<4, float> color(1.0f, 1.0f, 1.0f,
                                                   m_world.cubeLight((int)item->position[0], (int)item->position[1],
                                                                     (int)item->position[2], 0, 0) /
                                                       255.0f * tint[3]);
                    if ((item->item.category == ItemCategoryMaterial && item->item.id == MaterialItemShimmerMushroom) ||
                        item->item.category == ItemCategoryCandle)
                        color[3] = 1.0f;
                    switch (item->item.category) {
                    case ItemCategoryManaCube:
                        // Turning and tilted on a corner.
                        itemModel.rotateZ(m_world.getClock() * 0.02f);
                        itemModel.translate(0.0f, 0.0f, (float)sprite->sizeZ());
                        itemModel.rotateX(45.0f);
                        itemModel.rotateY(45.0f);
                        itemModel.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, sprite->sizeZ() * -0.5f);
                        break;
                    case ItemCategoryWeapon:
                    case ItemCategoryChest:
                        // Standing on end.
                        itemModel.rotateZ(item->rotation);
                        itemModel.translate(0.0f, 0.0f, sprite->sizeX() * 0.5f);
                        itemModel.rotateY(90.0f);
                        itemModel.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, sprite->sizeZ() * -0.5f);
                        break;
                    case ItemCategoryCoin:
                    case ItemCategoryPlatinumCoin: {
                        // Pulsing and turning, standing on end.
                        float pulse =
                            cos((float)(m_world.getClock() * 2 * 0.2f * 3.141592653589793 / 180.0)) * 0.5f + 0.5f;
                        color *= pulse * pulse + 1.0f;
                        itemModel.rotateZ(m_world.getClock() * 0.2f + item->rotation);
                        itemModel.translate(0.0f, 0.0f, sprite->sizeX() * 0.5f);
                        itemModel.rotateY(90.0f);
                        itemModel.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, sprite->sizeZ() * -0.5f);
                        break;
                    }
                    default:
                        // Lying flat.
                        itemModel.rotateZ(item->rotation);
                        itemModel.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, 0.0f);
                        break;
                    }
                    // Tumbling while it bounces.
                    if (item->dropTime != 0) {
                        itemModel.translate(sprite->sizeX() * 0.5f, sprite->sizeY() * 0.5f, sprite->sizeZ() * 0.5f);
                        itemModel.rotateX((float)item->dropTime);
                        itemModel.rotateY(item->dropTime * 0.7f);
                        itemModel.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, sprite->sizeZ() * -0.5f);
                    }
                    // The item under the pointer is lighter.
                    plasma::Vector<4, float> itemColor = color;
                    if (plasma::Vector<3, int>(x, y, index) == m_hoveredGroundItem)
                        itemColor += plasma::Vector<4, float>(0.25f, 0.25f, 0.25f, 0.25f);
                    m_shader->setMatrices(itemModel, view, m_projectionMatrix);
                    m_shader->setMaterialColor(itemColor);
                    sprite->draw();
                    drawCubes(&item->item, itemModel, view, m_projectionMatrix, itemColor, 0.0f);
                }

                window_frames::draw(*this,*zone,entityFadeStart,entityFadeEnd,view,m_projectionMatrix,tint);   // patch 732
                #include "VigilFurnishingsDraw.inl"
                for(auto &desk:zone->m_guildDisplays) {
                    const float extent=desk.unused38==wollay::BrokenAxleDisplay?5.f:3.f;
                    if(!isSphereVisible(desk.position,extent,entityFadeEnd))continue;
                    if(desk.unused38==guild_hearth::Tag)
                        drawRisingCubeRing(desk.position + plasma::Vector<3,Fixed>{Fixed(0),Fixed(0),Fixed(.65f)},
                                           {1.f,.23f,.04f,1.f},{1.f,.73f,.18f,1.f},m_world.getClock(),view,
                                           m_projectionMatrix,.48f,.16f,18);
                    const float distance=plasma::Vector<3,float>(desk.position-m_cameraPosition).squaredLength();
                    if(distance>entityFadeStart*entityFadeStart) {
                        DeferredSprite later;later.object=&desk;later.distanceSquared=distance;
                        deferred.push_back(later);
                    } else renderStaticEntity(desk,distance,entityFadeEnd,entityFadeStart,view,m_projectionMatrix,tint);
                }
                index = -1;
                for (std::vector<Zone::Object>::iterator object = zone->m_objects.begin();
                     object != zone->m_objects.end(); object++) {
                    index++;
                    if(distant(object->position))continue;
                    if(m_world.m_vigil&&vigil::absent(*m_world.m_vigil,object->unused38))continue;
                    if(m_world.m_vigil&&vigil::fixture(object->unused38)) {
                        const int k=vigil::slot(object->unused38);
                        if(!vigil::represented(vigil::area(object->unused38),k))continue;
                    }
                    if (object->type < 0 || object->type >= (int)m_staticEntitySprites.size())
                        continue;
                    float extent = object->size[0];
                    if (object->size[1] > extent)
                        extent = object->size[1];
                    if (object->size[2] > extent)
                        extent = object->size[2];
                    // The driven flywheel is on the same axle behind the smaller interactable crank.
                    if(object->unused38==wollay::FoundryPump)extent=9.f;
                    // Patch 733 (the player: "the town bell occasionally disappears based on player and camera positioning"):
                    // the bell's object is its rope at the foot of the frame (0.65 x 2.8 blocks), and the fifteen-block
                    // casting drawn from it was culled whenever the rope's own small sphere left the view. The whole
                    // frame is tested instead.
                    const bool wardBell=object->unused38==wollay::WardBellRope;
                    if(wardBell)extent=10.f;
                    // Patch 731 (the player, 2026-12-09: "the frame rate in grand cities is absolutely garbage"): a capital
                    // sets out thousands of stools, vases, crates and wares, and each was drawn as far off as a
                    // house-high fitting. A furnishing under a block and a third across fades out at half the
                    // distance, one under two and a half at seven tenths; taller things keep the whole of it.
                    const float reach = extent < 1.3f ? .5f : extent < 2.5f ? .7f : 1.f;
                    const float objectFadeEnd = entityFadeEnd * reach, objectFadeStart = entityFadeStart * reach;
                    if (!isSphereVisible(object->position +
                                             plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(wardBell ? 7.5 : object->size[2] * 0.5)),
                                         extent + 1.0f, objectFadeEnd))
                        continue;
                    // Animated machinery, interactables with large attachments
                    // and active traps can reach far beyond a base footprint.
                    if(!object->active && !object->unused38 && extent<5.f &&
                       object->type!=StaticObjectFireTrap && object->type!=StaticObjectCampfire &&
                       screened(object->position+plasma::Vector<3,Fixed>(Fixed(0),Fixed(0),Fixed(object->size[2]*.5f)),
                                extent+1.5f,savedObjects))continue;
                    // A burning fire trap spits flames to its front.
                    if (object->type == StaticObjectFireTrap && object->active) {
                        plasma::Vector<3, float> flame(8.0f, 0.0f, 0.0f);
                        switch (object->rotation) {
                        case 1:
                            flame = plasma::Vector<3, float>(0.0f, 8.0f, 0.0f);
                            break;
                        case 2:
                            flame = plasma::Vector<3, float>(-8.0f, 0.0f, 0.0f);
                            break;
                        case 3:
                            flame = plasma::Vector<3, float>(0.0f, -8.0f, 0.0f);
                            break;
                        }
                        m_shader->setAlpha(1.0f);
                        drawImpact(object->position - plasma::Vector<3, Fixed>(0.5f * flame), flame,
                                   plasma::Vector<3, float>(0.0f, 0.0f, 0.0f),
                                   plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f),
                                   plasma::Vector<4, float>(1.0f, 0.25f, 0.0f, 1.0f),
                                   plasma::Vector<4, float>(1.0f, 0.5f, 0.0f, 1.0f), m_world.getClock(), view,
                                   m_projectionMatrix, 0.2f, 4.0f, 2.0f, 40, false);
                    }
                    float distanceSquared =
                        plasma::Vector<3, float>(object->position - m_cameraPosition).squaredLength();
                    #include "VigilOfferings.inl"
                    if (distanceSquared > objectFadeStart * objectFadeStart) {
                        DeferredSprite later;
                        later.object = &*object;
                        later.distanceSquared = distanceSquared;
                        later.reach = reach;
                        deferred.push_back(later);
                        continue;
                    }
                    // The object under the pointer is lighter.
                    plasma::Vector<4, float> objectColor = tint;
                    if (plasma::Vector<3, int>(x, y, index) == m_hoveredObject)
                        objectColor += plasma::Vector<4, float>(0.1f, 0.1f, 0.1f, 0.1f);
                    renderStaticEntity(*object, distanceSquared, objectFadeEnd, objectFadeStart, view,
                                       m_projectionMatrix, objectColor);
                    // Type 65 is ringed by rising fire.
                    if (object->type == StaticObjectCampfire && !wollay::wardStation(object->unused38))
                        drawRisingCubeRing(object->position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                                                                  0.0f, 0.0f, object->size[2] * 0.5f)),
                                           plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f),
                                           plasma::Vector<4, float>(1.0f, 1.0f, 0.0f, 1.0f), m_world.getClock(), view,
                                           m_projectionMatrix, 0.8f, 0.2f, 20);
                }
            }
        }
    }
    NOVA_SPAN_END(GroundObjects);
    // Cart-road signposts with their lettered arms (RoadSignModel.inl).
    if (!m_drawPlayerOnly) roadsign_model::draw(*this, view, m_projectionMatrix, tint);
    m_shader->setAlpha(1.0f);
    std::sort(deferred.begin(), deferred.end(), [this](const DeferredSprite &a, const DeferredSprite &b) {
        return a.distanceSquared > b.distanceSquared;
    });

    // The building mode : the selected building piece at the block the player aims at, pulsing.
    if (m_buildingMode) {
        Sprite *piece = m_world.buildingSprite(m_player->m_entityData.buildingModel);
        if (piece) {
            plasma::Vector<3, int> block(m_player->m_entityData.position +
                                         plasma::Vector<3, Fixed>(m_player->m_entityData.attackRotation) +
                                         plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.5f, 0.5f, 0.5f)));
            plasma::Matrix<float> pieceModel;
            pieceModel.identity();
            pieceModel.translate(plasma::Vector<3, float>(
                plasma::Vector<3, Fixed>(block) +
                plasma::Vector<3, Fixed>(m_drawOriginX + 0.01f, m_drawOriginY + 0.01f, Fixed(0.01f))));
            pieceModel.rotateZ((signed char)m_player->m_entityData.interactionState * 90.0f);
            pieceModel.translate((float)-(piece->sizeX() / 2), (float)-(piece->sizeY() / 2), 0.0f);
            m_shader->setMatrices(pieceModel, view, m_projectionMatrix);
            m_shader->setMaterialColor(
                plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, (cos(m_world.getClock() * 0.005f) + 1.0f) * 0.25f + 0.5f));
            piece->draw();
        }
    }

    // The airships.
    for (std::map<long long, Zone::Airship *>::iterator it = m_world.m_airships.begin(); it != m_world.m_airships.end();
         ++it) {
        Zone::Airship *airship = it->second;
        if (!airship || !isSphereVisible(airship->position, AirshipVisibilityRadius, range))
            continue;
        Sprite *sprite = m_world.m_spriteManager.sprite(omen::shipSprite(airship->unused08));
        if (!sprite)
            continue;
        plasma::Matrix<float> airshipModel;
        airshipModel.identity();
        airshipModel.translate((float)(airship->currentPosition[0] + m_drawOriginX),
                               (float)(airship->currentPosition[1] + m_drawOriginY),
                               (float)airship->currentPosition[2]);
        airshipModel.rotateZ(airship->currentRotation);
        airshipModel.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, sprite->sizeZ() * -0.5f);
        const bool phantom=airship->unused08==omen::SpectralHull;
        if(phantom) {
            const plasma::Vector<4,float> silver(.30f,.38f,.44f,0.f);
            m_shader->setLight(frontLight+silver*.45f,backLight+silver*.30f,lightDirection,terrainAmbient+silver);
        }
        m_shader->setMaterialColor(phantom ? plasma::Vector<4,float>(.88f,1.f,1.f,1.f) : tint);
        m_shader->setMatrices(airshipModel, view, m_projectionMatrix);
        sprite->draw();
        if(phantom)m_shader->setLight(frontLight,backLight,lightDirection,terrainAmbient);
    }

    // The creatures, farthest first (none behind the start menu's screens).
    // Stone casts use the same rigid mineral body while forming, in flight and
    // in a staff's vortex. Broken faces turn together around one local pivot.
    const auto drawStone = [&](const plasma::Matrix<float> &body, fieldstone::Shape shape, float light) {
        for (int i=0; i<shape.count; ++i) {
            const auto &f=shape.pieces[i];
            plasma::Matrix<float> model=body;
            model.translate(f.x,f.y,f.z);
            model.scale(f.w,f.d,f.h);
            model.translate(-.5f,-.5f,-.5f);
            m_shader->setMaterialColor(tint*plasma::Vector<4,float>(
                shape.red*f.shade,shape.green*f.shade,shape.blue*f.shade,light));
            m_shader->setMatrices(model,view,m_projectionMatrix);
            m_cubeSprite->draw();
        }
        m_shader->setMaterialColor(tint);
    };
    const auto drawBoulder = [&](const plasma::Vector<3,float> &center,float diameter,float roll,
                                 unsigned variant,float light) {
        plasma::Matrix<float> body;
        body.identity();
        body.translate(center);
        body.rotateZ(roll*.45f+variant%5u*47.f);
        body.rotateX(roll);
        body.scale(diameter,diameter,diameter);
        drawStone(body,fieldstone::boulder(variant),light);
    };
    // Endpoints stay in draw space, with bends sampled continuously between
    // them. A travelling arc never rotates or jitters its own source or target.
    using ArcPoint=plasma::Vector<3,float>;
    const auto drawArc = [&](ArcPoint a,ArcPoint b,float phase,float width,int links=4) {
        const auto d=b-a;
        if(d.squaredLength()<.00001f) return;
        const auto u=d.normalized();
        const auto side=u.cross(std::fabs(u[2])>.94f?ArcPoint(1,0,0):ArcPoint(0,0,1)).normalized();
        const auto up=u.cross(side);
        const float drift=(std::min)(.26f,d.length()*.13f);
        ArcPoint from=a;
        for(int n=1;n<=links;++n) {
            const float k=float(n)/links;
            const auto end=n==links ? b : a+d*k+
                (side*std::sin(phase+n*2.7f)+up*std::cos(phase*.7f+n*3.4f))*drift;
            const auto ray=end-from;
            plasma::Matrix<float> part;
            part.identity();
            part.translate(from);
            part.rotateTowards(ArcPoint(0,1,0),ray);
            part.scale(width,ray.length()+.01f,width);
            part.translate(-.5f,0,-.5f);
            const bool hot=n%2;
            m_shader->setMaterialColor(plasma::Vector<4,float>(hot?.84f:.45f,hot?.97f:.70f,1.f,3.f));
            m_shader->setMatrices(part,view,m_projectionMatrix);
            m_cubeSprite->draw();
            from=end;
        }
        m_shader->setMaterialColor(tint);
    };
    const auto corona = [&](const ArcPoint &center,float radius,float pitch,float angle,float width,int steps) {
        const auto point=[&](int n) {
            const float a=n*(6.2831853f/steps)+angle;
            return center+ArcPoint(radius*std::cos(a),radius*std::sin(a),pitch*std::sin(a*3.f+angle));
        };
        for(int n=0;n<steps;++n)
            drawArc(point(n),point(n+1),angle*3.f+n,width,2);
    };
    NOVA_SPAN(CreatureDraw);
    if(!m_drawPlayerOnly && !m_remoteVoxelDeaths.empty()) {
        const DWORD now=GetTickCount();
        for(const auto &death:m_remoteVoxelDeaths)
            if(now-death.received<=3000u)drawVoxelDeath(death,creatureRange);
        m_remoteVoxelDeaths.clear();
    }
    std::vector<CreatureDistance> creatures;
    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin(); it != m_world.m_creatures.end();
         ++it) {
        if (!it->second)
            continue;
        // 2026-12-06 (the player, at character creation: "why are there alpacas"): the menu world's
        // wildlife keeps clear of the stone circle the menu's character stands in.
        if (menu_backdrop::live().load(std::memory_order_relaxed) && m_world.getName().empty() && m_player && it->second != m_player &&
            plasma::Vector<3, float>(it->second->m_drawnPosition - m_player->m_drawnPosition).squaredLength() < 34.f * 34.f)
            continue;
        CreatureDistance entry;
        if(it->second->m_legacyPassenger)legacy::carriesPatient(m_world,*it->second);
        entry.creature = it->second;
        entry.distanceSquared =
            plasma::Vector<3, float>(it->second->m_drawnPosition - m_cameraPosition).squaredLength();
        entry.unused08 = false;
        creatures.push_back(entry);
    }
    if (m_startScreen->isVisible() || m_characterListScreen->isVisible() || m_connectScreen->isVisible() ||
        m_worldListScreen->isVisible())
        creatures.clear();
    std::sort(creatures.begin(), creatures.end(), [](const CreatureDistance &a, const CreatureDistance &b) {
        return a.distanceSquared > b.distanceSquared;
    });
    // Set the material for the model draw only. All constituent sprites,
    // including armour, share the same moving mineral boundary.
    struct StoneSurface {
        IDirect3DDevice9 *device=nullptr;
        StoneSurface(IDirect3DDevice9 *d,const Creature &actor,Fixed ox,Fixed oy) {
            const float amount=petrify::cover(actor);
            if(amount<=0.f)return;
            const auto &at=actor.m_drawnPosition;
            const auto &size=actor.m_entityData.appearance.size;
            const float erosion=std::clamp((490.f-petrify::remaining(actor))/250.f,0.f,1.f);
            const float values[2][4]={{float(at[0]+ox),float(at[1]+oy),float(at[2]),amount},
                                       {1.f/(std::max)(.25f,size[2]),erosion,0.f,0.f}};
            device=d;device->SetVertexShaderConstantF(105,values[0],2);
        }
        ~StoneSurface(){
            if(device){const float clear[4]={};device->SetVertexShaderConstantF(105,clear,1);}
        }
    };
    // HUD-free photographs only on the isolated file-driven survey desktop.
    static const bool surveyPhoto=GetEnvironmentVariableW(L"NOVA_VIGIL_QA",nullptr,0)>0 &&
        GetEnvironmentVariableW(L"NOVA_VIGIL_TOWER_PHOTO",nullptr,0)>0;
    const bool photograph=surveyPhoto && !m_drawPlayerOnly && m_gameScreen->isVisible() && m_player;
    std::list<Creature *> stealthyCreatures;
    for (std::vector<CreatureDistance>::iterator it = creatures.begin(); it != creatures.end(); it++) {
        Creature *creature = it->creature;
        if(photograph && creature==m_player)continue;
        creatureRim(m_device,nullptr,nullptr,0.f,false);   // 2.2.17: no rim left from the creature before
        if (legends::kind(*creature)==legends::Whale && !m_drawPlayerOnly) continue;
        // 2.2.11: the time since this client first had the creature (its fade-in below).
        if (creature->m_shownMs < 4000)
            creature->m_shownMs = creature->m_shownMs < 0 ? 0 : creature->m_shownMs + m_frameMilliseconds;
        Creature::EntityData &data = creature->m_entityData;
        Creature::AnimationState &animation = creature->m_animationState;
        // A creature that died bursts into particles once (when it was drawn and is in view); a bomb
        // flashes.
        if (!(data.hp > 0.0f) && legacy::phase(*creature)!=legacy::Wounded && !downed::isDowned(*creature)) {
            if(legacy::phase(*creature)!=legacy::Retired && !m_drawPlayerOnly && !animation.m_bodyVoxels.parts.empty())
                drawVoxelDeath(VoxelDeath(*creature),creatureRange);
            if(!m_drawPlayerOnly)animation.m_bodyVoxels.parts.clear();
            animation.m_hasSpriteUpdate = false;
            continue;
        }
        const float vigilOpacity=m_world.m_vigil && m_player && creature!=m_player && !m_drawPlayerOnly &&
                                 m_gameScreen->isVisible()
            ?vigil::head::foreground(m_cameraPosition,*m_player,*creature):1.f;
        if(!m_drawPlayerOnly)animation.m_bodyVoxels.parts.clear();
        animation.m_hasSpriteUpdate = false;

        // The abilities 30..33: a spiral of cubes around the point aimed at, which widens while the
        // ability lasts; a second, wider one for 31 and 33. Red to yellow, or blue for specialization 1.
        if ((data.currentAbility == AbilityFireSwirl || data.currentAbility == AbilityFireVortex ||
             data.currentAbility == AbilityWaterSwirl || data.currentAbility == AbilityWaterVortex) &&
            data.timeSinceAbility < creature->attackDuration() &&
            isSphereVisible(data.position + plasma::Vector<3, Fixed>(creature->m_drawnAim), 4.0f, creatureRange)) {
            float turns = (float)data.timeSinceAbility / (float)creature->anticipationTime() * 0.1f;
            float radius = (float)data.timeSinceAbility * 2.0f / (float)creature->attackDuration();
            int count = 43;
            if (data.timeSinceAbility > creature->anticipationTime()) {
                turns *= 2.0f;
                radius *= 2.0f;
                count = 86;
            }
            plasma::Vector<4, float> startColor(1.0f, 0.0f, 0.0f, 1.0f);
            plasma::Vector<4, float> endColor(1.0f, 1.0f, 0.0f, 1.0f);
            // 2.2.19: the school's colours (MageSchools.h): a dust devil for earth, a crackling one for electric.
            const int swirlSchool=!mage::elementOf(data) && foe::bolt::waterCast(data.currentAbility)?ElementWater:
                                  mage::elementOfSpec(data.classType,data.specialization);
            mage::swirlColors(swirlSchool,startColor,endColor);
            const int material=foe::bolt::source(m_world,*creature);
            if(foe::bolt::colored(material)) {startColor=foe::bolt::tone(material);endColor=foe::bolt::tone(material,.72f,.22f);}
            if (m_cubeSprite && swirlSchool==ElementEarth && !foe::bolt::colored(material)) {
                // Loose stone climbs a pair of staggered arcs. No change of phase
                // or abrupt jump in radius at anticipation -> contact.
                const bool great=data.currentAbility==AbilityFireVortex || data.currentAbility==AbilityWaterVortex;
                const auto center=spellcraft::Frame::draw(creature->m_drawnPosition,m_drawOriginX,m_drawOriginY)
                                  +creature->m_drawnAim;
                const float lift=std::clamp(float(data.timeSinceAbility)/(std::max)(1,creature->anticipationTime()),0.f,1.f);
                const float settle=std::clamp(float(creature->attackDuration()-data.timeSinceAbility)/230.f,0.f,1.f);
                const float spread=(.12f+.88f*lift)*settle;
                const int rocks=great?13:8;
                for(int n=0;n<rocks;++n) {
                    const float f=float(n)/rocks;
                    const float a=f*6.2831853f+data.timeSinceAbility*.0065f;
                    const float r=(great?3.9f:2.25f)*(.74f+.26f*std::sin(7.f*a+f))*spread;
                    const float z=(great?3.4f:2.f)*float(n*5%rocks)/rocks*spread;
                    drawBoulder(center+plasma::Vector<3,float>(r*std::cos(a),r*std::sin(a),z-.45f),
                                (.22f+.09f*(n%4))*spread,data.timeSinceAbility*.18f+f*99.f,unsigned(n),.83f);
                }
            } else if(m_cubeSprite && swirlSchool==ElementElectric && !foe::bolt::colored(material)) {
                const auto center=spellcraft::Frame::draw(creature->m_drawnPosition,m_drawOriginX,m_drawOriginY)
                                  +creature->m_drawnAim;
                const float a=data.timeSinceAbility*.0055f;
                const float r=(data.currentAbility==AbilityFireVortex?4.6f:2.5f)*
                    std::clamp(float(data.timeSinceAbility)/(std::max)(1,creature->anticipationTime()),.05f,1.f);
                corona(center,r,.24f,a,.052f,12);
                for(int n=0;n<5;++n) {
                    const float phase=a+n*1.25664f;
                    drawArc(center+ArcPoint(r*std::cos(phase),r*std::sin(phase),-.3f),
                            center+ArcPoint(.55f*std::cos(phase+.78f),.55f*std::sin(phase+.78f),2.f),phase,.08f,6);
                }
            } else {
                drawExpandingCubeSpiral(
                    data.position - plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, radius * 0.5f)) +
                        plasma::Vector<3, Fixed>(creature->m_drawnAim),
                    startColor, endColor, data.timeSinceAbility, view, m_projectionMatrix, radius,
                    (float)data.timeSinceAbility * 0.4f / (float)creature->attackDuration(), turns, count);
                if (data.currentAbility == AbilityFireVortex || data.currentAbility == AbilityWaterVortex)
                    drawExpandingCubeSpiral(
                        data.position - plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, radius)) +
                            plasma::Vector<3, Fixed>(creature->m_drawnAim),
                        startColor, endColor, data.timeSinceAbility, view, m_projectionMatrix, radius * 2.0f,
                        (float)data.timeSinceAbility * 0.4f / (float)creature->attackDuration(), turns * 0.5f, count * 2);
            }
        }

        int fieldAge=-1;
        if(creature==m_player) {
            if(creature==m_world.m_staticField.caster)fieldAge=m_world.m_staticField.elapsed;
        } else if(data.hostilityType==HostilityPlayer && data.hp>0.f && mage::electric(data)) {
            fieldAge=static_field_view::clockState().age(creature->m_id,unsigned(m_world.getClock()));
        }
        if(m_cubeSprite && fieldAge>=0) {
            const auto feet=spellcraft::Frame::draw(creature->m_drawnPosition,m_drawOriginX,m_drawOriginY)
                            -ArcPoint(0,0,.5f*data.appearance.size[2]-.20f);
            const int age=fieldAge;
            const float pulse=float(age%500)/500.f;
            corona(feet,5.5f,.12f,age*.00055f,.031f,18);
            if(pulse<.76f)corona(feet,5.5f*(.1f+1.18f*pulse),.23f,-age*.0022f,.049f,12);
        }
        // 2.2.15: the revive ring over a downed traveler or companion (PartyDowned.h).
        if (creature->m_downState == downed::Down &&
            isSphereVisible(creature->m_drawnPosition, data.appearance.size[2] + 2.0f, creatureRange))
            downed::draw(*this, *creature, view);

        // 2.2.39: the beat ring over the local player's head during a set (Lifeways.h).
        if (creature == m_player && lifeway::performing(*this))
            lifeway::draw(*this, *creature, view);

        // Ability 34 (the heal beam) rings its target with rising cubes.
        if (data.focusId != 0 && data.currentAbility == AbilityHealingStream &&
            data.timeSinceAbility < creature->attackDuration()) {
            Creature *target = m_world.creatureByID(data.focusId);
            if (target &&
                isSphereVisible(target->m_drawnPosition, target->m_entityData.appearance.size[2], creatureRange))
                drawRisingCubeRing(target->m_drawnPosition, plasma::Vector<4, float>(0.0f, 0.0f, 1.0f, 1.0f),
                                   plasma::Vector<4, float>(0.25f, 0.75f, 1.0f, 1.0f), data.timeSinceAbility, view,
                                   m_projectionMatrix, target->m_entityData.appearance.size[0], 0.1f, 20);
        }

        // The rays (ability 28 with mana, 94 and 95 while they last), once the anticipation is over and
        // unless the creature is stunned: a stretched cube from the head (AppearanceFlagHeadAimOrigin) or
        // the right hand to where the ray along the aim ends.
        if (((data.currentAbility == AbilitySupportRay && data.mp > 0.0f) ||
             ((data.currentAbility == AbilityFireRay || data.currentAbility == AbilityFireBeam) &&
              data.timeSinceAbility < creature->attackDuration())) &&
            data.timeSinceAbility >= creature->anticipationTime() && data.stunTime <= 0 &&
            isSphereVisible(data.position, 200.0f, creatureRange)) {
            plasma::Vector<3, float> direction = creature->m_drawnAim.normalized();
            plasma::Vector<3, Fixed> eye = creature->sightPosition();
            float reach = m_world.rayLength(eye, direction, 100.0f, false, true);
            if (spellcraft::shortBeam(*creature)) // 2.2.18: the bangles' short beam
                reach = (std::min)(reach, spellcraft::BeamReach);
            plasma::Vector<3, Fixed> target = eye + plasma::Vector<3, Fixed>(reach * direction);
            plasma::Vector<3, Fixed> origin;
            if ((data.appearance.appearanceFlags & (1 << AppearanceFlagHeadAimOrigin)) && animation.m_headSprite) {
                Sprite *head = animation.m_headSprite;
                origin = plasma::Vector<3, Fixed>(-animation.m_originX, -animation.m_originY, Fixed(0)) +
                         plasma::Vector<3, Fixed>(
                             animation.m_headMatrix *
                             (0.5f * plasma::Vector<3, float>((float)head->sizeX(), (float)head->sizeY(),
                                                              (float)head->sizeZ())));
            } else if (animation.m_handsSprite) {
                Sprite *hands = animation.m_handsSprite;
                origin = plasma::Vector<3, Fixed>(-animation.m_originX, -animation.m_originY, Fixed(0)) +
                         plasma::Vector<3, Fixed>(
                             animation.m_rightHandMatrix *
                             (0.5f * plasma::Vector<3, float>((float)hands->sizeX(), (float)hands->sizeY(),
                                                              (float)hands->sizeZ())));
            } else {
                origin =
                    plasma::Vector<3, Fixed>(-animation.m_originX, -animation.m_originY, Fixed(0)) +
                    plasma::Vector<3, Fixed>(animation.m_rightHandMatrix * plasma::Vector<3, float>(0.0f, 0.0f, 0.0f));
            }
            // A newly streamed actor may still have its previous draw-origin hand matrix.
            // A spell starts at the caster even on the first frame of its new animation.
            const float handOffset=plasma::Vector<3,float>(origin-eye).squaredLength();
            if(!std::isfinite(handOffset) || handOffset>144.f)origin=eye;
            plasma::Matrix<float> rayModel;
            rayModel.identity();
            rayModel.translate((float)(origin[0] + m_drawOriginX), (float)(origin[1] + m_drawOriginY),
                               (float)origin[2]);
            // The ray's +Y axis turned onto the line to the target.
            rayModel.rotateTowards(plasma::Vector<3, float>(0.0f, 1.0f, 0.0f),
                                   plasma::Vector<3, float>(target - origin));
            float width = 0.1f;
            if (data.currentAbility == AbilityFireRay)
                width = 0.25f;
            // The ray grows out over a tenth of a second.
            float growth;
            if (1.0f > (data.timeSinceAbility - creature->anticipationTime()) * 0.01f)
                growth = (data.timeSinceAbility - creature->anticipationTime()) * 0.01f;
            else
                growth = 1.0f;
            float length = plasma::Vector<3, float>(target - origin).length();
            rayModel.scale(width, length * growth, width);
            rayModel.translate(-0.5f, 0.0f, -0.5f);
            m_shader->setMatrices(rayModel, view, m_projectionMatrix);
            // Pulsing in the colour of the specialization.
            float red;
            float green;
            float blue;
            // 2.2.19: an earth mage shares the witches' number 2; its ray is its own (MageSchools.h).
            const int raySpec = data.classType == ClassMage && data.specialization >= SpecializationEarth
                                    ? (data.specialization == SpecializationEarth ? 100 : 101)
                                    : data.specialization;
            switch (raySpec) {
            case 100:
                red = 0.62f + cos(m_world.getClock() * 0.01f) * 0.1f;
                green = 0.52f;
                blue = 0.34f;
                break;
            case 101:
                red = 0.75f + cos(m_world.getClock() * 0.05f) * 0.25f;
                green = 0.85f + cos(m_world.getClock() * 0.05f) * 0.15f;
                blue = 1.0f;
                break;
            case SpecializationWater:
                blue = 1.0f;
                green = cos(m_world.getClock() * 0.01f) * 0.3f + 0.3f;
                red = cos(m_world.getClock() * 0.01f) * 0.3f + 0.4f;
                break;
            case Specialization2:
                blue = cos(m_world.getClock() * 0.01f) * 0.3f + 0.4f;
                green = 1.0f;
                red = cos(m_world.getClock() * 0.01f) * 0.3f + 0.3f;
                break;
            default:
                blue = 0.4f;
                green = (float)(cos(m_world.getClock() * 0.03f) * 0.3f + 0.7);
                red = 1.0f;
                break;
            }
            const int material=foe::bolt::source(m_world,*creature);
            const auto rayColor=foe::bolt::colored(material)?foe::bolt::tone(material,.88f+.1f*std::cos(m_world.getClock()*.012f)):
                                  plasma::Vector<4,float>(red,green,blue,1.f);
            m_shader->setMaterialColor(rayColor);
            m_cubeSprite->draw();
        } else if (data.questZone[2] == wollay::runePortalNode) {
            if (!isSphereVisible(data.origin, wollay::runePortalVisibilityRadius, creatureRange))
                continue;
        } else if (!isSphereVisible(data.position, data.race==RaceDragon?
            (std::max)(data.appearance.size[2],3.1f*data.appearance.size[0]):data.appearance.size[2],creatureRange)) {
            // Nothing more for a creature out of view.
            continue;
        }
        if (data.questZone[2]==sky::MistWalker) {
            const float perch=sky::morningMist(skyState,m_world.m_generationSeed,m_world.m_time,
                data.position[0].raw/65536.,data.position[1].raw/65536.);
            const float reach=sky::mistOwlSight(perch,bankMist);
            if (!sky::present(sky::MistWalker,skyState) ||
                plasma::Vector<3,float>(data.position-m_cameraPosition).squaredLength()>reach*reach) continue;
        }
        if (wonder_sky::hidden(*this,*creature)) continue; // 2.2.39: a fog stalker thinned into the fog
        // Rain no longer hides creatures past a fixed 46-block curtain (it read as
        // pop-in). The shower's own fog (rainCurtain above) fades them like the land.
        // With m_drawPlayerOnly set only the player is drawn.
        if (m_drawPlayerOnly && creature != m_player)
            continue;

        // At a wall or under an upward-looking camera the near plane can sit
        // inside the traveler's helmet, shoulders or carried gear.
        if (creature==m_player && !m_drawPlayerOnly && m_gameScreen->isVisible()) {
            const plasma::Vector<3,float> eye(m_cameraPosition-creature->m_drawnPosition);
            const auto &size=data.appearance.size;
            const float shoulder=(std::max)(1.5f,(std::max)(size[0],size[1])*.65f+.55f);
            if (m_actualCameraDistance<1.f ||
                (eye[0]*eye[0]+eye[1]*eye[1]<shoulder*shoulder &&
                 eye[2]>-size[2]*.55f-.45f && eye[2]<size[2]*.70f+1.15f))
                continue;
        }

        // The animation of the ability in progress, in the light of the block below the creature.
        const float light=creatureSkyLight(*creature);
        animation.m_animationTime = data.timeSinceAbility;
        switch (data.currentAbility) {
        case AbilityAssassinate: case AbilityRockFist: case AbilityHeroicShout:
        case AbilityEntangle: case AbilityShadowBind: case AbilityArcaneBind:
            // Nova's six extra class arts use the networked ability clock.
            animation.m_animation = data.currentAbility;
            break;
        case AbilityRightSlash:
            animation.m_animation = AnimationRightSlash;
            break;
        case AbilityLeftSlash:
            animation.m_animation = AnimationLeftSlash;
            break;
        case Ability3:
        case AbilityShieldAttack:
        case AbilityRightDaggerPierce:
        case Ability62:
            animation.m_animation = AnimationLeftBackhand;
            break;
        case Ability4:
        case AbilityLeftDaggerPierce:
            animation.m_animation = AnimationRightBackhand;
            break;
        case AbilityPerforate:
            animation.m_animation = AnimationPerforate;
            break;
        case AbilityRightStab:
            animation.m_animation = AnimationRightStab;
            break;
        case AbilityLeftStab:
            animation.m_animation = AnimationLeftStab;
            break;
        case AbilityBlock:
            animation.m_animation = AnimationBlock;
            break;
        case AbilityBlockJab:
            animation.m_animation = AnimationBlockJab;
            break;
        case AbilitySwirlStrike:
            animation.m_animation = AnimationSwirlStrike;
            break;
        case AbilityCrossedWeaponSweep:
            animation.m_animation = AnimationCrossedWeaponSweep;
            break;
        case AbilityLeftSweep:
            animation.m_animation = AnimationLeftSweep;
            break;
        case AbilityRightSweep:
            animation.m_animation = AnimationRightSweep;
            break;
        case AbilityOverheadChop:
            animation.m_animation = AnimationOverheadChop;
            break;
        case AbilityMonsterChargeStrike:
        case AbilityAmbush:
            animation.m_animation = AnimationAmbush;
            break;
        case AbilityKick:
        case AbilityRangerKick:
            animation.m_animation = AnimationKick;
            break;
        case AbilityShoot:
        case AbilityChargedShotRelease:
            animation.m_animation = AnimationDrawBow;
            break;
        case AbilityChargedShot:
        case AbilitySalvo:
        case AbilityRetreat:
        case AbilitySalvoRelease:
            animation.m_animation = AnimationShoot;
            break;
        case AbilityThrowBoomerang:
            animation.m_animation = AnimationThrowBoomerang;
            break;
        case AbilityChargeBoomerang:
            animation.m_animation = AnimationChargedBoomerang;
            break;
        case AbilitySupportRay:
            animation.m_animation = AnimationSupportRay;
            break;
        case AbilityFireSwirl:
        case AbilityFireVortex:
        case AbilityWaterSwirl:
        case AbilityWaterVortex:
        case AbilityHealingStream:
        case AbilityTeleport:
        case AbilityExplosion:
        case AbilityFireExplosion:
        case AbilityLava:
        case AbilityWaterCloud:
        case AbilitySummon:
        case AbilityTeleportToCity:
            animation.m_animation = AnimationCastSpell;
            break;
        case Ability35:
            animation.m_animation = AnimationHealingStream;
            break;
        case AbilityChargeFireball:
            animation.m_animation = AnimationFireballCharge;
            break;
        case AbilityFireball:
        case AbilityWaterSplash:
            animation.m_animation = AnimationFireball;
            break;
        case AbilityWandFirebolt:
        case AbilityWandWaterDrop:
        case AbilityWaterSalvo:
        case AbilityFireSalvo:
        case AbilityFireBeam:
        case AbilityFireRay:
            animation.m_animation = AnimationFirebolt;
            break;
        case AbilityFirebolt:
        case AbilityWaterDrop:
            animation.m_animation = AnimationLeftCast;
            break;
        case AbilityBraceletFirebolt:
        case AbilityBraceletWaterDrop:
            animation.m_animation = AnimationRightCast;
            break;
        case Ability47:
        case AbilitySmash:
            animation.m_animation = AnimationSmash;
            break;
        case AbilityIntercept:
            // The bow with arrows (right weapon ids 6 and 7), a weapon in the left hand (id 13 apart), or
            // none.
            if (data.equipment.weaponRight.category == ItemCategoryWeapon &&
                (data.equipment.weaponRight.id == WeaponBow || data.equipment.weaponRight.id == WeaponCrossbow))
                animation.m_animation = AnimationShoot;
            else if (data.equipment.weaponLeft.category == ItemCategoryWeapon &&
                     data.equipment.weaponLeft.id == WeaponShield)
                animation.m_animation = AnimationBlock;
            else if (data.equipment.weaponLeft.category == ItemCategoryWeapon)
                animation.m_animation = AnimationAmbush;
            else
                animation.m_animation = AnimationIntercept;
            break;
        case AbilityForwardRoll:
            animation.m_animation = AnimationDiveBite;
            break;
        case AbilityTwoHandedSweep:
        case AbilityCrushStrike:
            animation.m_animation = AnimationTwoHandedSweep;
            break;
        case AbilityTwoHandedThrust:
            animation.m_animation = AnimationTwoHandedThrust;
            break;
        case AbilityCrush:
            animation.m_animation = AnimationCrush;
            break;
        case AbilityGuardianCrushStrike:
        case AbilityTwoHandedSlam:
            animation.m_animation = AnimationGuardianCrushStrike;
            break;
        case AbilitySwirl:
            animation.m_animation = AnimationSwirl;
            break;
        case AbilityMonsterCharge:
            animation.m_animation = AnimationMonsterCharge;
            break;
        case AbilityTwoHandedSpin:
            animation.m_animation = AnimationTwoHandedSpin;
            break;
        case AbilityTwoHandedSwing:
            animation.m_animation = AnimationTwoHandedSwing;
            break;
        case AbilityHeadbutt:
            animation.m_animation = AnimationHeadbutt;
            break;
        case AbilityHornCharge:
            animation.m_animation = AnimationHornCharge;
            break;
        case AbilityTailStrike:
            animation.m_animation = AnimationTailStrike;
            break;
        case AbilityShellBlock:
        case AbilityShellSpin:
            animation.m_animation = AnimationShell;
            break;
        case AbilityScream:
            animation.m_animation = AnimationScream;
            break;
        case AbilityStomp:
            animation.m_animation = AnimationStomp;
            break;
        case AbilityBite:
            animation.m_animation = AnimationClawStrike;
            break;
        case AbilityDashForward:
            animation.m_animation = AnimationDashForward;
            break;
        case AbilityDashLeft:
            animation.m_animation = AnimationDashLeft;
            break;
        case AbilityDashRight:
            animation.m_animation = AnimationDashRight;
            break;
        case AbilitySneak:
            animation.m_animation = AnimationSneak;
            break;
        case AbilityDrink:
            animation.m_animation = AnimationDrink;
            break;
        case AbilityEat:
            animation.m_animation = AnimationEat;
            break;
        case AbilityOfferPetFood:
            animation.m_animation = AnimationOfferPetFood;
            break;
        case AbilitySit:
            animation.m_animation = AnimationSit;
            break;
        case AbilitySleep:
            animation.m_animation = AnimationSleep;
            break;
        case AbilityCyclone:
            animation.m_animation = AnimationCyclone;
            break;
        case AbilityQuake:
            animation.m_animation = AnimationQuake;
            break;
        case Ability93:
            animation.m_animation =
                data.equipment.weaponLeft.category == ItemCategoryNone ? AnimationGuardianCrushStrike : AnimationAmbush;
            break;
        case AbilityShuriken:
            animation.m_animation = AnimationThrow;
            break;
        case AbilityParry:
            animation.m_animation = AnimationParry;
            break;
        case AbilityBulwark:
        case AbilityManaShield:
            animation.m_animation = AnimationBulwark;
            break;
        case AbilityBlockStrike:
            animation.m_animation = AnimationBlockStrike;
            break;
        case AbilityRidePet:
            animation.m_animation = AnimationRide;
            break;
        case AbilitySailBoat:
            animation.m_animation = AnimationSailBoat;
            break;
        case AbilityThrowRock:
            animation.m_animation = AnimationThrowRock;
            break;
        case AbilityPresentItem:
            animation.m_animation = AnimationPresentItem;
            break;
        case AbilityPetFood:
            animation.m_animation = AnimationEatPetFood;
            break;
        default:
            // 2.2.15: a combo move's pose (CombatCombos.h; AnimationNone for anything else).
            animation.m_animation = combo::pose(data);
            combo::flurryBeat(*creature, animation.m_animation, animation.m_animationTime); // patch 760
            break;
        }
        const int legend=legends::kind(*creature);
        if((legend==legends::Titan && data.questZone[2]!=hill::BossTag && !legends::stirs(m_world.m_time)) ||
           (legend==legends::Dragon && !legends::night(m_world.m_time))) animation.m_animation=AnimationSleep;
        if(legend==legends::Dragon && animation.m_animation==AnimationSleep)
            animation.m_animationTime=m_world.getClock()%5200;
        // 2.2.20 (the player: "A lot of npc's still do animations in place for no reason"): the guild hall
        // guard's shield raise and the scout's held-out hand every eight seconds (2.2.9), and the class
        // masters' weapon drill at the air every ten (2.2.9), are gone: they were loops at nothing.
        // Guard and scout keep their watch (HallRoutine: stations and facing); the masters stand by
        // the gear of their craft and turn to a traveler.
        const int job=wollay::wardRole(*creature);
        const int activity=wollay::wardActions(*creature);
        if (job>=0 && data.currentAbility==AbilityNone) {
            // 2.2.21 (the player: NPCs on a set timer all animate at once): each worker keeps a beat of their
            // own: a hashed phase and a round of 70-130% of the trade's (2.24-4.16 s for the strike).
            unsigned own=unsigned(creature->m_id)^unsigned(creature->m_id>>32)^0x77617264u;
            own^=own>>16;own*=0x7feb352du;own^=own>>15;own*=0x846ca68bu;own^=own>>16;
            const unsigned wardClock=unsigned(m_world.getClock())+(own>>8);
            const int beat=int(wardClock%(3200u*(70u+own%61u)/100u));
            if(job==wollay::Hauler && (activity&wollay::Sheltered) && (activity&wollay::AtWork)) {
                animation.m_animation=AnimationPresentItem;
                animation.m_animationTime=int(wardClock%1350u);
            }
            if (job==wollay::Keeper && (activity&wollay::AtInn) && (activity&(wollay::AtWork|wollay::CarryingBowl))) {
                animation.m_animation=AnimationPresentItem;
                animation.m_animationTime=int(wardClock%6100u);
            }
            // 2.2.11 (CookOrders.inl): Mara turning a skewer over her grill for a traveler.
            if (job==wollay::Merchant && (activity&wollay::AtWork) && (activity&wollay::CarryingBowl)) {
                animation.m_animation=AnimationPresentItem;
                animation.m_animationTime=int(wardClock%4200u);
            }
            if (job==wollay::Apprentice && (activity&wollay::AtWork) && beat<1250 &&
                m_world.m_time>=5*3600000 && m_world.m_time<9*3600000) {
                // 2.2.14: a standing stroke (AnimationWorkStroke), not the smash's leap.
                animation.m_animation=AnimationWorkStroke;animation.m_animationTime=beat;
            }
            // 2.2.11: the hamlet's young hand forking a garden row (WollayResidents AtWork|HasStock).
            if (job==wollay::Apprentice && (activity&wollay::AtWork) && (activity&wollay::HasStock) &&
                data.velocity.squaredLength()<.11f) {
                const int stroke=int(wardClock%(3400u*(70u+(own>>4)%61u)/100u));
                if (stroke<1250) {animation.m_animation=AnimationWorkStroke;animation.m_animationTime=stroke;}
            }
            if ((activity&wollay::AtWork) && beat<(job==wollay::Baker?700:1250) &&
                (job==wollay::Smith || job==wollay::Mender || job==wollay::Baker)) {
                animation.m_animation=job==wollay::Baker ? AnimationPresentItem : AnimationWorkStroke;
                animation.m_animationTime=beat;
            }
        }
        const int postTag=creature->m_entityData.questZone[2];
        if(roadstory::actor(postTag) && roadstory::kindOf(postTag)==roadstory::Carpenter &&
           roadstory::stateOf(postTag)==roadstory::Bracing && creature->m_entityData.timeSinceAbility<1250) {
            animation.m_animation=AnimationWorkStroke;
            animation.m_animationTime=creature->m_entityData.timeSinceAbility;
        }
        // 2.2.11 (the player: "Give npc's things to do"): a revision-7 household at its work plays the
        // stroke of its trade on each reach the host marks (HouseholdWalk: DoorReach/StallReach, the
        // last 1.25 s of every work beat): the gardener's fork in the rows, the cooper's and the
        // smith's mallet, the ostler's hay fork, the timber trader's mallet; the weaver, the baker,
        // the farm stall, the grocer and the inn hold their goods out. Seated keepers stay seated.
        {
            const int homeTag=data.questZone[2];
            const int act=(homeTag>>8)&255,trade=homeTag&255;
            const bool reach=m_world.m_livingGeography && m_world.m_marketTerritories>=7 &&
                (homeTag&0xffff0000)==wollay::orders::FamilyTag &&
                (act==wollay::orders::DoorReach || act==wollay::orders::StallReach) &&
                data.currentAbility==AbilityNone && !creature->m_opponentId && data.velocity.squaredLength()<.11f;
            creature->m_workBeatMs=reach?creature->m_workBeatMs+m_frameMilliseconds:0;
            int stroke=AnimationNone;
            // 2.2.20: goods are held out to someone passing (the traveler within 14 blocks), not to an
            // empty street; the tools strike at the work itself (rows, hoops, hay, the anvil).
            const bool passerBy=m_player && plasma::Vector<3,float>(m_player->m_entityData.position-data.position).squaredLength()<14.f*14.f;
            if(reach) switch(trade) {
                case wollay::orders::GardenTrade: case wollay::orders::CooperTrade: case wollay::orders::StableTrade:
                case wollay::settlement::Weaponsmith: case wollay::settlement::Armourer: case wollay::settlement::Materials:
                    stroke=AnimationWorkStroke; break; // 2.2.14: was AnimationSmash, a leap (the "dive")
                case wollay::orders::LinenTrade: case wollay::orders::OvenTrade: case wollay::settlement::FarmStall:
                case wollay::settlement::Grocer: case wollay::settlement::Innhouse:
                    if(passerBy) stroke=AnimationPresentItem;
                    break;
                // 2.2.16 swept the step on the reach for every other trade: an empty-handed stroke at a
                // doorstep (no broom), one of the in-place loops. 2.2.20: none.
                default: break;
            }
            if(stroke!=AnimationNone && creature->m_workBeatMs<1250) {
                animation.m_animation=stroke;
                animation.m_animationTime=stroke==AnimationPresentItem?300+creature->m_workBeatMs/2:creature->m_workBeatMs;
            }
        }
        if(creature->m_journey.poseMs>0) {
            animation.m_animation=journey::animation(creature->m_journey.pose);
            animation.m_animationTime=creature->m_journey.poseLength-creature->m_journey.poseMs;
            // 2.2.39: a bow's comet is charged at full draw, a mage's great orb in the casting hands.
            const auto &cast=creature->m_journey;
            if(cast.pose==journey::Windup && (cast.windupArt==journey::CometShot || cast.windupArt==journey::GreatOrb)) {
                animation.m_animation=cast.windupArt==journey::CometShot?AnimationDrawBow:AnimationFireballCharge;
                animation.m_animationTime=(std::min)(animation.m_animationTime,700);
            }
        }
        // 2.2.15: a speaker pointing the way to a place it named (GameController::speakNearby), about 2 s.
        if(creature->m_pointMs>0) {
            if(data.currentAbility!=AbilityNone || creature->m_opponentId || creature->m_pointMs>=2000)creature->m_pointMs=0;
            else {
                animation.m_animation=AnimationPointWay;animation.m_animationTime=creature->m_pointMs;
                creature->m_pointMs+=std::max(1,m_frameMilliseconds);
            }
        }
        // A deliberate cast takes priority over idle work, pointing and travel poses.
        skill_view::pose(*this,*creature,animation.m_animation,animation.m_animationTime,&animation.m_skillPoseLength);
        if (data.actionLockTime > 0)
            animation.m_animation = AnimationActionLocked;
        // 2.2.15 (test only): NOVA_NPC_TRACE=<file> logs each friendly NPC within 40 blocks twice a second:
        // its tags, what it is doing and the animation drawn, to identify routines in a playtest.
        {
            static const wchar_t *npcTrace=_wgetenv(L"NOVA_NPC_TRACE");
            if(npcTrace && *npcTrace && m_player && creature!=m_player && data.hostilityType==HostilityFriendlyNpc) {
                const auto gap=plasma::Vector<3,float>(data.position-m_player->m_entityData.position);
                static std::map<long long,unsigned long long> lastLogged;
                const auto now=GetTickCount64();
                auto &last=lastLogged[creature->m_id];
                if(gap.squaredLength()<40.f*40.f && now-last>=500) {
                    last=now;
                    static std::ofstream out{std::filesystem::path(npcTrace),std::ios::app};
                    if(out.tellp()==0)out<<"tick\tid\tname\tx\ty\tz\tspeed\tyaw\tability\tanimation\tanim_ms\ttag\tward_role\tward_act\twork_beat\tclass\thour\tdist\topponent\n";
                    out<<now<<'\t'<<creature->m_id<<'\t'<<std::string(data.name,strnlen(data.name,16))<<'\t'<<std::fixed<<std::setprecision(1)
                       <<float(data.position[0])<<'\t'<<float(data.position[1])<<'\t'<<float(data.position[2])<<'\t'
                       <<std::sqrt(data.velocity.squaredLength())<<'\t'<<data.rotation[2]<<'\t'<<int(data.currentAbility)<<'\t'
                       <<animation.m_animation<<'\t'<<animation.m_animationTime<<'\t'<<std::hex<<data.questZone[2]<<std::dec<<'\t'
                       <<job<<'\t'<<activity<<'\t'<<creature->m_workBeatMs<<'\t'<<int(data.classType)<<'\t'
                       <<float(m_world.m_time)/3600000.f<<'\t'<<std::sqrt(gap.squaredLength())<<'\t'<<creature->m_opponentId<<'\n';
                    out.flush();
                }
            }
        }
        // Anticipation, hit-stop, hit flash and shove (ImpactFeel.h).
        const auto impactPose=impact::pose(*creature,animation.m_animationTime,creature==m_player);
        if (creature==m_player && impact::gathers(*creature)) impact::gather(*creature,m_particles);
        bool hideHead = creature == m_player && isCameraAtFocus();

        // The creature's colour: its light, blue while slowed and tinted by its buffs.
        plasma::Vector<4, float> color(1.0f, 1.0f, 1.0f, light);
        if (data.slowedTime > 0 && !petrify::remaining(*creature))
            color *= plasma::Vector<4, float>(0.5f, 0.5f, 1.5f, 1.0f);
        for (std::list<Creature::Buff>::iterator buff = creature->m_buffs.begin(); buff != creature->m_buffs.end();
             ++buff) {
            if (buff->type == BuffBulwark || buff->type == BuffWarFrenzy)
                color *= plasma::Vector<4, float>(1.0f, 0.5f, 0.5f, 1.0f);
            // Poison: green, with a ring of rising cubes.
            if (buff->type == BuffPoisoned) {
                color *= plasma::Vector<4, float>(0.5f, 1.5f, 0.5f, 1.0f);
                drawRisingCubeRing(creature->m_drawnPosition - plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                                                                   0.0f, 0.0f, creature->m_stepOffset)),
                                   plasma::Vector<4, float>(0.0f, 1.0f, 0.0f, 1.0f),
                                   plasma::Vector<4, float>(0.5f, 1.0f, 0.0f, 1.0f), 100000 - buff->timeRemaining, view,
                                   m_projectionMatrix, m_player->m_entityData.appearance.size[0], 0.1f, 8);
            }
            // Buffs 7 and 8: a sign over the head, sized by the buff.
            if (buff->type == BuffTameness) {
                Sprite *sign = m_world.m_spriteManager.sprite(SpriteHeart);
                m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                plasma::Matrix<float> signModel;
                signModel.identity();
                signModel.translate(
                    (float)(data.position[0] + m_drawOriginX), (float)(data.position[1] + m_drawOriginY),
                    (float)(data.position[2] + data.appearance.size[2] * 0.5f + 0.25f - creature->m_stepOffset));
                signModel.scale(buff->strength * 0.1f + 0.02f, buff->strength * 0.1f + 0.02f,
                                buff->strength * 0.1f + 0.02f);
                signModel.rotateZ(cos(m_world.getClock() * 0.001f) * 40.0f + (m_cameraRotation[2] + 180.0f));
                signModel.translate(sign->sizeX() * -0.5f, sign->sizeY() * -0.5f, 0.0f);
                m_shader->setMatrices(signModel, view, m_projectionMatrix);
                sign->draw();
            }
            if (buff->type == BuffTamingAnger) {
                Sprite *sign = m_world.m_spriteManager.sprite(SpriteAngry);
                m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                plasma::Matrix<float> signModel;
                signModel.identity();
                signModel.translate(
                    (float)(data.position[0] + m_drawOriginX), (float)(data.position[1] + m_drawOriginY),
                    (float)(data.position[2] + data.appearance.size[2] * 0.5f + 0.25f - creature->m_stepOffset));
                float pulse = cos(m_world.getClock() * 0.005f) * 0.1f + 1.0f;
                float scale = pulse * (data.appearance.size[0] * 0.07f);
                signModel.scale(scale, scale, scale);
                signModel.rotateZ(m_world.getClock() * 0.02f);
                signModel.translate(sign->sizeX() * -0.5f, sign->sizeY() * -0.5f, 0.0f);
                m_shader->setMatrices(signModel, view, m_projectionMatrix);
                sign->draw();
            }
        }
        plasma::Vector<4, float> drawColor = color * tint;
        if (ecology::state(data.questZone[2])==ecology::Blighted) { drawColor[0]*=.72f; drawColor[1]*=.52f; }
        // 2.2.9: a guild scenario's named boss or creature in its own colour (QuestScenarios.h).
        { float qr,qg,qb; if (quests::tint(data.questZone[2],qr,qg,qb)) { drawColor[0]*=qr; drawColor[1]*=qg; drawColor[2]*=qb; } }
        // 2.2.11: a themed town floor's beasts and keeper in their theme's colour (DeepFloors.h).
        // Patch 712: the accent is no longer a wash over the whole body; the hide alone is repainted in it (FoeSkin.h).
        int foeSkin=-1;
        { float dr,dg,db; if (!dungeon_bosses::bodyOf(data.questZone,data.race,data.name) && town_depths::foeTint(m_world,data.questZone,data.race,dr,dg,db,&foeSkin)) { drawColor[0]*=dr; drawColor[1]*=dg; drawColor[2]*=db; } }
        // 2.2.225: a dungeon roster creature's own accent, well away from its floor's walls (FoeContrast.h).
        { float cr,cg,cb; if (foe_contrast::tint(dungeon_bosses::bodyOf(data.questZone,data.race,data.name),creature->m_id,cr,cg,cb,&foeSkin)) { drawColor[0]*=cr; drawColor[1]*=cg; drawColor[2]*=cb; } }
        creature->m_animationState.m_foeSkin=foeSkin;
        // 2.2.10: rare elites, legendary beasts and night hunters in their own colour (RareElites.h).
        { float er,eg,eb; if (elites::tint(data.questZone[2],er,eg,eb)) { drawColor[0]*=er; drawColor[1]*=eg; drawColor[2]*=eb; } }
        // 2.2.11: the night's groups, the dead pale and cold, the hunters night blue (NightRoster.h).
        { float nr,ng,nb; if (night::tint(data.questZone[2],data.race,nr,ng,nb)) { drawColor[0]*=nr; drawColor[1]*=ng; drawColor[2]*=nb; } }
        // 2.2.39: a trail pet settled into its variant wears its coat (a light shade over Alpha's own palette).
        if (data.hostilityType==HostilityPet && !wollay::slimeRace(data.race)) {
            float br,bg,bb;
            if (wollay::bondTint(wollay::companionForm(m_world,*creature),br,bg,bb)) { drawColor[0]*=br; drawColor[1]*=bg; drawColor[2]*=bb; }
        }
        // AppearanceFlagTinted: lighter in the creature's own colour.
        if (data.appearance.appearanceFlags & (1 << AppearanceFlagTinted))
            drawColor *= 0.5f * (plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f) + creature->color());
        if(creature==m_player && m_world.m_hasMarketWard && m_travelHeartLow) {
            const float breath=.045f*(1.f+std::cos(m_world.getClock()*.004f));
            drawColor[1]*=1.f-breath; drawColor[2]*=1.f-breath;
        }
        // 2.2.16: a landed parry flashes the parrier white (combat_moves::parryFlash).
        // 2.2.20: held down when the body is near the camera (screenSafeWhite).
        m_shader->setWhite(screenSafeWhite((std::max)({releaseCue(*creature,m_world),keeperFlash(*creature,m_cameraPosition),impactPose.flash,
            night::spectral(data.questZone[2],data.race,m_world.getClock(),creature->m_id),
            combat_moves::parryFlash(m_world,*creature)}),*creature,m_cameraPosition));
        creatureRim(m_device,creature,m_player,daylight,m_world.m_livingGeography && !m_drawPlayerOnly);
        // After-images behind a fast creature: the rogue's dashes, abilities 48 and 93, and buffs 12 and
        // 3, fading out over five copies.
        if ((data.classType == ClassRogue && data.specialization == SpecializationNinja &&
             data.timeSinceAbility < creature->attackDuration() &&
             (data.currentAbility == AbilityAmbush || data.currentAbility == AbilityPerforate ||
              data.currentAbility == AbilityKick)) ||
            data.currentAbility == AbilityIntercept || data.currentAbility == Ability93 ||
            creature->findBuff(BuffTempoBoost) || creature->findBuff(BuffCamouflage)) {
            m_device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
            for (int i = 0; i < 5; i++) {
                float distance = 1.0f - i / 5.0f;
                m_shader->setAlpha((1.0f - distance) * 0.5f);
                plasma::Matrix<float> trailView = view;
                trailView.translate(-distance * data.velocity * 0.07f);
                if(!drawWaysideMaw(m_world,*creature,m_shader,m_cubeSprite,trailView,m_projectionMatrix,m_drawOriginX,m_drawOriginY,drawColor) &&
                   !drawRidgeDragon(*this,*creature,trailView,drawColor,hideHead))
                    animation.addSprites(m_shader, trailView, m_projectionMatrix, &m_world.m_spriteManager, 0, drawColor,
                                     m_drawOriginX, m_drawOriginY, hideHead,
                                     m_world.creatureByID(creature->m_companionId));
            }
            m_shader->setAlpha(1.0f);
            m_device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
        }
        // 2.2.11 (the player: "They visibly pop-in. They shouldn't."): a townsperson is drawn
        // translucent, with the creatures in stealth, while it fades in over its first 0.9 s on this
        // client and across the last 40 blocks before 262 (or the creature range, if nearer), so
        // nobody appears or vanishes at the edge of sight. The host makes census residents at 260
        // blocks and lets them go at 280 (WollayResidents.cpp CensusSpawnRadius).
        creature->m_drawFade = 1.f;
        if (data.hostilityType == HostilityFriendlyNpc && creature != m_player && !m_drawPlayerOnly) {
            const float arrived = std::clamp(float(creature->m_shownMs) / 900.f, 0.f, 1.f);
            const float edge = (std::min)(creatureRange, 262.f);
            const float within = std::clamp((edge - std::sqrt(it->distanceSquared)) / 40.f, 0.f, 1.f);
            creature->m_drawFade = (std::min)(arrived, within);
        }
        // 2.2.16 (the player: "You also shouldnt be able to just see ANYTHING just spawn in front of you"): wild
        // creatures and enemies fade in the same way, over their first second on this client and across the
        // last 30 blocks of the creature range, so a newly made or newly sent one never pops (the host also
        // holds a wild spawn back while a traveler is looking at its spot: FoeSpawns.h). Living worlds only.
        else if (data.hostilityType == HostilityEnemy && m_world.m_livingGeography && creature != m_player &&
                 !m_drawPlayerOnly && data.hp > 0.f) {
            const float arrived = std::clamp(float(creature->m_shownMs) / 1000.f, 0.f, 1.f);
            const float within = std::clamp((creatureRange - std::sqrt(it->distanceSquared)) / 30.f, 0.f, 1.f);
            creature->m_drawFade = (std::min)(arrived, within);
        }
        if(vigilOpacity<1.f)creature->m_drawFade=(std::min)(creature->m_drawFade,vigilOpacity);
        // Only skip the body submission. Work beats, ability clocks, lights,
        // long-reach effects, HUD markers and world simulation stay independent.
        const auto &bodySize=data.appearance.size;
        const float breadth=(std::max)({bodySize[0],bodySize[1],bodySize[2]});
        if(creature!=m_player && data.hp>0.f && data.currentAbility==AbilityNone &&
           data.questZone[2]!=wollay::runePortalNode && data.race!=RaceDragon &&
           breadth<4.f && !creature->m_opponentId && !angling::showingTackle(*creature) &&
           !petrify::remaining(*creature) &&
           screened(creature->m_drawnPosition,1.6f*breadth+2.f,savedBodies)) {
            creatureRim(m_device,nullptr,nullptr,0.f,false);
        } else if (creature->m_stealth > 0.0f || creature->m_drawFade < .995f) {
            if (creature->m_drawFade > .02f)
                stealthyCreatures.push_back(creature);
            creatureRim(m_device,nullptr,nullptr,0.f,false);   // 2.2.17: drawn (with its rim) later
        } else {
            plasma::Matrix<float> poseView=view;
            impact::apply(poseView,impactPose,float(creature->m_drawnPosition[0]+m_drawOriginX),
                          float(creature->m_drawnPosition[1]+m_drawOriginY),
                          float(creature->m_drawnPosition[2])-data.appearance.size[2]*.5f);
            if (data.questZone[2]==hill::BossTag) {
                Zone *birth=m_world.zone(data.questZone[0],data.questZone[1]);
                if (birth && birth->m_sleepingHill.heart>=0) {
                    const auto &anchor=birth->m_objects[birth->m_sleepingHill.heart];
                    if ((anchor.unused38&7)==hill::Rising) {
                        float t=(std::min)(1.f,anchor.transitionTime/float(hill::RiseMs));
                        t=t*t*(3.f-2.f*t);
                        float x=float(creature->m_drawnPosition[0]+m_drawOriginX);
                        float y=float(creature->m_drawnPosition[1]+m_drawOriginY);
                        float z=float(creature->m_drawnPosition[2])-data.appearance.size[2]*.5f;
                        poseView.translate(x,y,z);
                        // The packed hill first lifts from its planted, tucked feet.
                        // Turning a fully upright golem 74 degrees sent most of it behind the camera.
                        poseView.translate(0.f,0.f,-.45f*(1.f-t));
                        poseView.scale(1.f+.06f*(1.f-t),1.f+.04f*(1.f-t),.56f+.44f*t);
                        poseView.translate(-x,-y,-z);
                    }
                }
            }
            BodyVoxelPose::Capture capture(m_drawPlayerOnly?nullptr:&animation.m_bodyVoxels,
                                           m_drawOriginX,m_drawOriginY,drawColor);
            StoneSurface stone(m_device,*creature,m_drawOriginX,m_drawOriginY);
            if(!drawWaysideMaw(m_world,*creature,m_shader,m_cubeSprite,poseView,m_projectionMatrix,m_drawOriginX,m_drawOriginY,drawColor) &&
               legend!=legends::Serpent && !drawRidgeDragon(*this,*creature,poseView,drawColor,hideHead))
                animation.addSprites(m_shader, poseView, m_projectionMatrix, &m_world.m_spriteManager,
                                     impactPose.hold ? 0 : m_frameMilliseconds,
                                     drawColor, m_drawOriginX, m_drawOriginY, hideHead,
                                     m_world.creatureByID(creature->m_companionId));
        }
        // Chips climb in as the stone sets and fall from the receding edge
        // on release. Actor-relative time makes late arrivals see the same phase.
        if(const int left=petrify::remaining(*creature); left>0 && creature->m_drawFade>=.995f &&
           creature->m_stealth<=0.f && !m_drawPlayerOnly && (left<370 || left>petrify::Hold-240)) {
            const bool release=left<370;
            const float phase=release?1.f-left/370.f:(petrify::Hold-left)/240.f;
            const auto &body=creature->m_drawnPosition;
            const float height=bodySize[2],radius=(std::max)(bodySize[0],bodySize[1])*.56f;
            for(int chip=0;chip<16;++chip) {
                float t=std::clamp(phase*1.42f-.14f*(chip%4),0.f,1.f);
                if(t<=0 || t>=1)continue;
                const float angle=2.4f*chip+float(creature->m_id&7);
                const float h=release?(.42f-.14f*(chip%4)-.66f*t*t):(-.53f+.8f*t+.06f*(chip%4));
                const float distance=radius*(release?.74f+.88f*t:1.55f-.92f*t);
                const float width=(.066f+.013f*(chip%3))*4.f*t*(1.f-t);
                plasma::Matrix<float> flake;flake.identity();
                flake.translate(float(body[0]+m_drawOriginX)+distance*std::cos(angle),
                                float(body[1]+m_drawOriginY)+distance*std::sin(angle),
                                float(body[2])+height*(std::max)(-.49f,h));
                flake.rotateZ(81.f*chip+t*113.f);flake.rotateX(190.f*t);
                flake.scale(width,width*.79f,width*1.36f);flake.translate(-.5f,-.5f,-.5f);
                m_shader->setMatrices(flake,view,m_projectionMatrix);
                const float v=.46f+.13f*(chip%3);
                m_shader->setMaterialColor({v,v*.95f,v*.84f,light});
                m_cubeSprite->draw();
            }
            m_shader->setMaterialColor(drawColor);
        }
        if(wollay::groveCaster(data.questZone[2]) && creature->m_groveRayUntil>GetTickCount64() &&
           animation.m_rightWeaponSprite && animation.m_hasSpriteUpdate && !m_drawPlayerOnly) {
            auto *staff=animation.m_rightWeaponSprite;
            const auto tip=animation.m_rightWeaponMatrix*plasma::Vector<3,float>(
                staff->sizeX()*.5f,staff->sizeY()*.5f,float(staff->sizeZ())-.45f);
            const auto end=plasma::Vector<3,float>(creature->m_groveStone+
                plasma::Vector<3,Fixed>(m_drawOriginX,m_drawOriginY,0));
            const auto axis=end-tip;
            const float length=std::sqrt(axis.squaredLength());
            if(length>.01f && length<40.f) {
                const auto middle=tip+axis*(.5f*creature->m_groveReach);
                plasma::Matrix<float> beam;beam.identity();
                beam.translate(middle[0],middle[1],middle[2]);
                beam.rotateZ(std::atan2(-axis[0],axis[1])*57.2957795f);
                beam.rotateX(std::asin((std::max)(-1.f,(std::min)(1.f,axis[2]/length)))*57.2957795f);
                beam.scale(.064f,length*creature->m_groveReach,.064f);beam.translate(-.5f,-.5f,-.5f);
                m_shader->setMatrices(beam,view,m_projectionMatrix);
                m_shader->setMaterialColor({.47f,.94f,.86f,1.f});m_cubeSprite->draw();
                m_shader->setMaterialColor(drawColor);
            }
        }
        if(creature->m_entityData.currentAbility==AbilitySailBoat && creature->m_entityData.binaryToggles.moored &&
           creature->m_stealth<=0.f && animation.m_hasSpriteUpdate) {
            const auto &boat=creature->m_entityData.position;
            const int drop=angling::anchorDrop(m_world,boat);
            if(drop>0) {
                const plasma::Vector<3,Fixed> origin(m_drawOriginX,m_drawOriginY,Fixed(0));
                const angling::RodVector hull(creature->m_drawnPosition+origin);
                auto floor=hull; floor[2]=float(toBlock(boat[2])-drop+1);
                drawFishingTackle(m_shader,m_cubeSprite,view,m_projectionMatrix,{},hull,floor,drawColor,creature->m_drawnRotation[2],true);
            }
        }
        if(creature->m_stealth<=0.f && !m_drawPlayerOnly && data.hp>0.f) {
            for(const auto *pose:{&creature->m_bindHold,&creature->m_bindCast})if(pose->duration)
                school_draw::draw(m_world,*creature,*pose,m_cubeSprite,m_shader,view,m_projectionMatrix,m_drawOriginX,m_drawOriginY,drawColor);
        }
        if(creature->m_journey.wardViewMs && creature->m_stealth<=0.f && !m_drawPlayerOnly)
            drawLastWard(*creature,m_cubeSprite,m_shader,view,m_projectionMatrix,m_drawOriginX,m_drawOriginY,drawColor);
        if(creature->m_journey.hookViewMs && creature->m_stealth<=0.f && !m_drawPlayerOnly)
            drawCliffHook(*creature,m_world.m_spriteManager,m_cubeSprite,m_shader,view,m_projectionMatrix,
                          m_drawOriginX,m_drawOriginY,drawColor);
        if(angling::showingTackle(*creature) && creature->m_stealth<=0.f && animation.m_hasSpriteUpdate) {
            const auto &cue=creature->m_rodCue;
            const plasma::Vector<3,Fixed> origin(m_drawOriginX,m_drawOriginY,Fixed(0));
            const angling::RodVector attachment=(cue.flags&angling::ShowingNet)?
                    angling::RodVector(creature->m_drawnPosition+origin)+angling::RodVector(0,0,.4f):creature->m_rodWrist;
            drawFishingTackle(m_shader,m_cubeSprite,view,m_projectionMatrix,cue,attachment,
                           angling::RodVector(drawnLure(*creature)+origin),drawColor,creature->m_drawnRotation[2]);
        }
        // Polish pass: the boot-scuff slabs are gone (an opaque box on each toe that also stayed
        // visible over a sneaking body). Snow flecks are drawn only with the opaque body.
        if(data.hp>0 && creature->m_ecoSnow>=.2f && animation.m_hasSpriteUpdate && !m_drawPlayerOnly &&
           creature->m_stealth<=0.f && creature->m_drawFade>=.995f &&
           it->distanceSquared<400.f && data.hostilityType==HostilityPlayer) {
            const bool mantle=data.equipment.shoulder.category==ItemCategoryShoulder && animation.m_shoulderArmorSprite;
            Sprite *cloth=mantle?animation.m_shoulderArmorSprite:data.equipment.chest.category==ItemCategoryChest?animation.m_chestSprite:nullptr;
            if(cloth) {
                const auto &basis=mantle?animation.m_shoulderArmorMatrix:animation.m_chestMatrix;
                plasma::Vector<3,int> places[4];int count=0;
                for(int i=0;i<4 && creature->m_ecoSnow>=.2f+i*.21f;++i) {
                    plasma::Vector<3,int> at;
                    if(!travel_snow::top(*cloth,i,at) || std::find(places,places+count,at)!=places+count)continue;
                    places[count++]=at;
                    auto fleck=basis;fleck.translate(at[0]+.06f,at[1]+.06f,at[2]+1.015f);
                    fleck.scale(.82f,.76f,.12f+.1f*creature->m_ecoSnow);
                    m_shader->setMatrices(fleck,view,m_projectionMatrix);
                    m_shader->setMaterialColor({drawColor[0]*.86f,drawColor[1]*.91f,drawColor[2]*.95f,drawColor[3]});
                    m_cubeSprite->draw();
                }
                m_shader->setMaterialColor(drawColor);
            }
        }
        const bool springSong=local::holdingVerse(data.questZone[2]);
        if(data.hp>0 && (springSong || (creature->m_reedGestureMs>0 && wollay::campTool(data.equipment.special,wollay::ReedPipe))) &&
           animation.m_headSprite && animation.m_hasSpriteUpdate && creature->m_stealth<=0.f && creature->m_drawFade>=.995f &&
           it->distanceSquared<60.f*60.f) {
            static const int reedSlot=nova::modelSlot("zz-nova-fieldcraft",std::string(34,'z')+"-trail-pipe.cub",-1);
            Sprite *reed=springSong && reedSlot>=0?m_world.m_spriteManager.sprite(reedSlot):
                m_world.m_spriteManager.itemSprite(&data.equipment.special);
            if(reed && reed->sizeX()>0) {
                auto mouth=animation.m_headMatrix;auto *head=animation.m_headSprite;
                mouth.translate(head->sizeX()*.52f,head->sizeY()*.92f,head->sizeZ()*.30f);
                mouth.rotateZ(18.f);mouth.rotateY(13.f);
                const float scale=head->sizeX()*.90f/reed->sizeX();mouth.scale(scale,scale,scale);
                mouth.translate(-reed->sizeX()*.12f,-reed->sizeY()*.5f,-reed->sizeZ()*.5f);
                m_shader->setMaterialColor(drawColor);m_shader->setMatrices(mouth,view,m_projectionMatrix);
                reed->draw();
            }
        }
        if(guild::dispatchRaven(data.questZone[2]) && data.questZone[2]!=guild::RavenGone &&
           animation.m_feetSprite && it->distanceSquared<48.f*48.f) {
            static const int slot=nova::modelSlot("zz-nova-fieldcraft",std::string(110,'z')+"-the-ravens-signed-fold.cub",-1);
            Sprite *slip=slot>=0?m_world.m_spriteManager.sprite(slot):nullptr;
            if(slip) {
                plasma::Matrix<float> mount;
                if(data.questZone[2]==guild::RavenPerched || data.questZone[2]==guild::RavenDeparting) {
                    const auto &paper=data.origin;
                    mount.identity();
                    mount.translate(float(m_drawOriginX+paper[0]),float(m_drawOriginY+paper[1]),float(paper[2]));
                    // A bird settles facing the office, so the seal faces out across the pedestrian approach.
                    // A double-sided wax and a diagonal fold are visible on either town rotation.
                    mount.rotateZ(135.f);
                    mount.scale(.047f,.047f,.047f);
                    mount.translate(-6.f,-3.5f,0.f);
                } else {
                    mount=animation.m_rightFootMatrix;
                    mount.translate(animation.m_feetSprite->sizeX()*.55f,animation.m_feetSprite->sizeY()*.55f,
                                    animation.m_feetSprite->sizeZ()*.62f);
                    mount.scale(.73f,.73f,.73f);
                    mount.translate(-6.f,-3.5f,-9.f);
                }
                m_shader->setMatrices(mount,view,m_projectionMatrix);m_shader->setMaterialColor(drawColor);slip->draw();
            }
        }
        const bool quayLoad=wollay::crownDockLoad(data.questZone[2]);
        const int consignment=wollay::orders::carried(data.questZone[2]);
        const bool oreLoad=(job==wollay::PitPorter || job==wollay::Apprentice) && (activity&wollay::HasLoad);
        const bool atSeam=job==wollay::Apprentice && (activity&wollay::AtWork) &&
                          m_world.m_time>=5*3600000 && m_world.m_time<9*3600000;
        const bool gardenFork=job==wollay::Apprentice && (activity&wollay::AtWork) && (activity&wollay::HasStock);
        const bool innBowl=job==wollay::Keeper && ((activity&wollay::CarryingBowl) ||
            ((activity&(wollay::AtWork|wollay::AtInn))==(wollay::AtWork|wollay::AtInn)));
        const int farmLoad=wollay::orders::fieldLoad(data.questZone[2]);
        const bool charcoal=country::traveller(data.questZone[2]) && country::job(data.questZone[2])==country::Reader && country::watch(data.questZone[2])==country::AtRemains;
        const bool crossingLoad=wollay::crossingHand(data.questZone[2]);
        const bool roadBundle=country::loaded(data.questZone[2]);
        const int familyTrade=data.questZone[2]&255;
        const bool stoop=wollay::orders::tendingDoor(data.questZone[2]);
        if ((quayLoad || innBowl || consignment || oreLoad || atSeam || gardenFork || farmLoad || stoop || roadBundle || charcoal || crossingLoad) && animation.m_handsSprite &&
            it->distanceSquared<32.f*32.f && (data.currentAbility==AbilityNone || data.currentAbility==AbilitySit)) {
            int model=innBowl?nova::modelSlot("zzz-nova-motion","36-keepers-bowl.cub",SpriteSoupGinseng):SpriteSoupGinseng;
            float toolSpan=0.f; // 2.2.11: a work tool's length in the hand (0: the goods' own span)
            if (consignment==1)model=SpriteMushroom;
            if (consignment==2)model=nova::modelSlot("zz-nova-fieldcraft",std::string(61,'z')+"-coopers-offcuts.cub",SpriteWoodCube);
            if (consignment==3)model=SpriteMushroomSpit;
            if (consignment==4)model=nova::modelSlot("zz-nova-fieldcraft",std::string(61,'z')+"-coopers-hoop.cub",SpriteSilverRing1Random1);
            if(stoop) {
                const int benchTools[]={SpriteMushroom,SpriteCotton,SpriteWoodCube,SpritePumpkinMuffin,SpriteCarrot};
                if(familyTrade<5)model=benchTools[familyTrade];
                // Tiered town counters (settlement::Shop 5..13) hold a piece of their own stock.
                const int counterGoods[]={SpritePumpkin,SpriteFlask,SpriteGinsengRoot,SpriteLifePotion,SpriteIronNugget,
                                          SpriteIronNugget,SpriteCotton,SpriteWoodCube,SpriteSilverRing1Random1};
                if(familyTrade>=5 && familyTrade<14)model=counterGoods[familyTrade-5];
                if(familyTrade==wollay::orders::CooperTrade)
                    model=nova::modelSlot("zz-nova-fieldcraft",std::string(61,'z')+"-coopers-hoop.cub",SpriteSilverRing1Random1);
                // 2.2.11, revision 7: the tool of the stroke the household works with (above).
                if(m_world.m_livingGeography && m_world.m_marketTerritories>=7) {
                    if(familyTrade==wollay::orders::GardenTrade || familyTrade==wollay::orders::StableTrade) {
                        model=SpritePitchfork;toolSpan=12.f;
                    } else if(familyTrade==wollay::orders::CooperTrade || familyTrade==wollay::settlement::Weaponsmith ||
                              familyTrade==wollay::settlement::Armourer || familyTrade==wollay::settlement::Materials) {
                        model=nova::modelSlot("zz-nova-fieldcraft",std::string(42,'z')+"-beech-mallet.cub",SpriteWoodCube);
                        toolSpan=7.f;
                    }
                }
            }
            if(farmLoad)model=farmLoad==MaterialItemPumpkin?SpritePumpkin:SpritePineapple;
            if(charcoal)model=nova::modelSlot("zzz-nova-motion","35-paper-and-charcoal.cub",SpriteSack);
            if(crossingLoad) {
                const int goods[]={SpriteIronNugget,SpriteCotton,SpritePumpkin,SpriteMushroom,SpriteWoodCube};
                const int k=(data.questZone[2]>>8)&255;if(k<5)model=goods[k];
                if((data.questZone[2]&4) && (k==0 || k==4))model=nova::modelSlot("zz-nova-fieldcraft",
                    std::string(42,'z')+(k==0?"-dressing-pick.cub":"-beech-mallet.cub"),SpriteWoodCube);
            }
            if(roadBundle)model=nova::modelSlot("zzz-nova-motion","30-market-wrap.cub",SpriteSack);
            if(quayLoad)model=SpriteSack;
            if(oreLoad)model=SpriteIronNugget;
            if(atSeam)model=SpriteIronPickaxe;
            if(gardenFork && !atSeam) {model=SpritePitchfork;toolSpan=12.f;}
            Sprite *load=m_world.m_spriteManager.sprite(model);
            if (load && load->sizeX()>0) {
                auto hand=animation.m_rightHandMatrix;
                hand.translate(animation.m_handsSprite->sizeX()*.5f,animation.m_handsSprite->sizeY()*.5f,
                               float(animation.m_handsSprite->sizeZ()));
                const float span=toolSpan>0.f && !farmLoad && !crossingLoad?toolSpan:atSeam?9.f:quayLoad?8.f:(consignment==2 || consignment==4 || oreLoad)?7.f:5.f;
                float scale=innBowl?5.f/load->sizeX():(charcoal?5.f:farmLoad || roadBundle || crossingLoad?8.f:span)/float((std::max)({load->sizeX(),load->sizeY(),load->sizeZ()}));
                // The right palm is a mirrored left hand. Animation restores
                // normal culling after drawing it, so undo the reflection at
                // the grip before attaching the actual goods and tools.
                hand.scale(-scale,scale,scale);
                hand.translate(-load->sizeX()*.5f,-load->sizeY()*.5f,0);
                m_shader->setMatrices(hand,view,m_projectionMatrix);
                m_shader->setMaterialColor(drawColor);
                load->draw();
            }
        }
        // The spirit cubes of the equipment, brighter with the combo.
        float combo = (float)data.hitCombo / (float)creature->maxCombo();
        if (animation.m_rightWeaponSprite)
            drawCubes(&data.equipment.weaponRight, animation.m_rightWeaponMatrix, view, m_projectionMatrix, drawColor,
                      combo);
        if (animation.m_leftWeaponSprite)
            drawCubes(&data.equipment.weaponLeft, animation.m_leftWeaponMatrix, view, m_projectionMatrix, drawColor,
                      combo);
        if (animation.m_chestSprite)
            drawCubes(&data.equipment.chest, animation.m_chestMatrix, view, m_projectionMatrix, drawColor, combo);
        if (animation.m_shoulderArmorSprite)
            drawCubes(&data.equipment.shoulder, animation.m_shoulderArmorMatrix, view, m_projectionMatrix, drawColor,
                      combo);
        m_shader->setWhite(0.0f);
        creatureRim(m_device,nullptr,nullptr,0.f,false);

        if (NOVA_ON(TravelWear)) {
            NOVA_SCOPE(TravelWear);
            // 2.2.18 (the player: "my compass, backpack, and that potion doesn't disappear when I sneak, and
            // neither does my belt"): a creature drawn in the translucent pass (stealth, or fading in)
            // wears its travel things there, at the body's alpha.
            if (creature->m_stealth <= 0.0f && creature->m_drawFade >= .995f) {
                BodyVoxelPose::Capture capture(m_drawPlayerOnly?nullptr:&animation.m_bodyVoxels,
                                               m_drawOriginX,m_drawOriginY,drawColor);
                travel::wear(*this,*creature,animation,view,hideHead);
            }
            if (legend>=0) {
                BodyVoxelPose::Capture capture(m_drawPlayerOnly?nullptr:&animation.m_bodyVoxels,
                                               m_drawOriginX,m_drawOriginY,drawColor);
                legends::drawDetails(*this,*creature,view,drawColor);
            }
        }
        // A handcart follows Orrin's replicated position, heading and cargo.
        // The open crate, sack and barrel ends are original Alpha voxel models.
        const int pilgrimCart=wollay::pilgrim(data.questZone[2])?(data.questZone[2]&255):0;
        const int cartFacts=(data.questZone[2]>>8)&255;
        const bool bramsCart=pilgrimCart==wollay::LostDriver && (cartFacts&3)==3;
        const bool packhorse=pilgrimCart==wollay::FreightHorse;
        if(pilgrimCart==wollay::WagonHost && data.hp>0.f) {
            drawTravelingCanvas(m_world,*creature,m_shader,m_cubeSprite,view,m_projectionMatrix,m_drawOriginX,m_drawOriginY,drawColor);
        }
        #include "VigilCarriage.inl"
        travel_draw::rider(*this,*creature,view,drawColor); // 2.2.40: a passenger's wagon, a portaged boat
        // Patch 733: a cook's crate of ingredients in the arms of whoever carries it (SupplyRunView.h).
        if(supply_view::carriedBy(creature->m_id) && data.hp>0.f) {
            Sprite *s=m_world.m_spriteManager.sprite(SpriteCrate);
            if(s && s->sizeX() && s->sizeY() && s->sizeZ()) {
                const float side=(std::max)(.8f,data.appearance.size[0]*.85f);
                plasma::Matrix<float> box;box.identity();
                box.translate(float(creature->m_drawnPosition[0]+m_drawOriginX),float(creature->m_drawnPosition[1]+m_drawOriginY),
                              float(creature->m_drawnPosition[2])-data.appearance.size[2]*.5f);
                box.rotateZ(creature->m_drawnRotation[2]);
                box.translate(0.f,data.appearance.size[1]*.5f+side*.5f+.05f,data.appearance.size[2]*.5f);
                box.scale(side/s->sizeX(),side/s->sizeY(),side*.8f/s->sizeZ());
                box.translate(-s->sizeX()*.5f,-s->sizeY()*.5f,-s->sizeZ()*.5f);
                m_shader->setMatrices(box,view,m_projectionMatrix);
                m_shader->setMaterialColor(drawColor);
                s->draw();
            }
        }
        const bool modernHauler=job==wollay::Hauler && m_world.m_livingGeography && m_world.m_marketTerritories>=7;
        // Patch 725: the empty handcart no longer stands with the hauler at the depot by the dungeon stair hall
        // (the player: "this thing outside the dungeon"); the cart is out only while there is a load on it.
        if(modernHauler && (activity&wollay::AtWork) && (activity&wollay::HasLoad)) {
            plasma::Matrix<float> cart;cart.identity();
            cart.translate(float(creature->m_drawnPosition[0]+m_drawOriginX),float(creature->m_drawnPosition[1]+m_drawOriginY),
                           float(creature->m_drawnPosition[2])-data.appearance.size[2]*.5f);
            cart.rotateZ(creature->m_drawnRotation[2]);cart.translate(0.f,2.3f,0.f);
            const int cargo=(activity&wollay::HasLoad)==0?-1:(activity&wollay::CarryingBowl)?SpriteCrate:
                            (activity&wollay::InDispute)?SpriteWoodLog:wardBarrowProduce(activity);
            drawWardBarrow(m_world,m_shader,cart,view,m_projectionMatrix,drawColor,creature->m_walkPhase*57.29578f,cargo);
        }
        if (packhorse || bramsCart || pilgrimCart==wollay::GlassTrader || (job==wollay::Hauler && !modernHauler) || (job==wollay::Merchant && (activity&wollay::HasLoad))) {
            plasma::Matrix<float> cart;
            cart.identity();
            cart.translate(float(creature->m_drawnPosition[0]+m_drawOriginX),
                float(creature->m_drawnPosition[1]+m_drawOriginY),
                float(creature->m_drawnPosition[2])-data.appearance.size[2]*.5f);
            cart.rotateZ(creature->m_drawnRotation[2]);
            if (!packhorse) cart.translate(0,2.5f,0);
            auto part=[&](int id,float x,float y,float z,float sx,float sy,float sz,bool wheel) {
                Sprite *s=m_world.m_spriteManager.sprite(id);
                if (!s || !s->sizeX() || !s->sizeY() || !s->sizeZ()) return;
                auto model=cart; model.translate(x,y,z);
                if (wheel) {
                    model.rotateY(90.f);
                    model.rotateZ(creature->m_walkPhase*57.29578f);
                }
                model.scale(sx/s->sizeX(),sy/s->sizeY(),sz/s->sizeZ());
                model.translate(-s->sizeX()*.5f,-s->sizeY()*.5f,-s->sizeZ()*.5f);
                m_shader->setMatrices(model,view,m_projectionMatrix);
                m_shader->setMaterialColor(drawColor);
                s->draw();
            };
            if (packhorse) {
                const float height=data.appearance.size[2], width=data.appearance.size[0];
                part(SpriteBed,0,0,height*.74f,width*.84f,.79f,.14f,false);
                const bool loaded=(cartFacts&128)==0;
                for(int side:{-1,1})
                    part(SpriteSack,side*width*.41f,0,height*.61f,loaded?.43f:.24f,.65f,loaded?.79f:.43f,false);
            } else {
            part(SpriteOpenCrate,0,0,.85f,1.9f,2.2f,.72f,false);
            part(SpriteBarrel,-1,0,.48f,.94f,.94f,.22f,true);
            part(SpriteBarrel, 1,0,.48f,.94f,.94f,.22f,true);
            part(SpriteBench,-.55f,-1.38f,.76f,.13f,1.5f,.17f,false);
            part(SpriteBench, .55f,-1.38f,.76f,.13f,1.5f,.17f,false);
            if (bramsCart) {
                if (!(cartFacts&128)) {
                    // Bram shifts the first case down the wagon's offside before the counter opens.
                    const float lift=(data.questZone[1]&0xffff0000)==wollay::ConvoyHandling ?
                        float(data.questZone[1]&15)/8.f : 0.f;
                    const float offside=1.16f*lift, lower=.92f*lift*lift;
                    part(SpriteCrate,offside,.23f,1.43f-lower,1.54f,1.28f,.74f,false);
                    part(SpriteLifePotion,offside,.23f,2.05f-lower,.43f,.43f,.69f,false);
                }
                part(SpriteBarrel,-.70f,-.80f,.83f,.34f,.38f,.78f,false);
            }
            if ((activity&wollay::HasLoad) || (pilgrimCart==wollay::GlassTrader && (data.questZone[2]&1024)))
                part(SpriteSack,0,0,1.39f,1.0f,1.2f,.95f,false);
            }
        }
        // The stars over a stunned creature's head (sprite 2549), or the sleeper's sign (2551).
        if (data.stunTime > -3000) {
            Sprite *stars = m_world.m_spriteManager.sprite(SpriteStars);
            m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
            plasma::Matrix<float> starsModel;
            starsModel.identity();
            starsModel.translate((float)(data.position[0] + m_drawOriginX), (float)(data.position[1] + m_drawOriginY),
                                 (float)(data.position[2] + data.appearance.size[2] * 0.5f));
            starsModel.scale(data.appearance.size[0] * 0.1f, data.appearance.size[0] * 0.1f,
                             data.appearance.size[0] * 0.1f);
            starsModel.rotateZ((startTime % 360000) * 0.2f);
            starsModel.translate(stars->sizeX() * -0.5f, stars->sizeY() * -0.5f, 0.0f);
            m_shader->setMatrices(starsModel, view, m_projectionMatrix);
            stars->draw();
        } else if (data.currentAbility == AbilitySleep && !downed::isDowned(*creature)) {
            Sprite *sleep = m_world.m_spriteManager.sprite(SpriteZzz);
            m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
            plasma::Matrix<float> sleepModel;
            sleepModel.identity();
            sleepModel.translate((float)(data.position[0] + m_drawOriginX), (float)(data.position[1] + m_drawOriginY),
                                 (float)(data.position[2] + data.appearance.size[2] * 0.1f));
            float pulse = cos(data.timeSinceAbility * 0.005f) * 0.1f + 1.0f;
            float scale = pulse * (data.appearance.size[0] * 0.07f);
            sleepModel.scale(scale, scale, scale);
            sleepModel.rotateZ(m_cameraRotation[2] + 180.0f + cos(data.timeSinceAbility * 0.001f) * 40.0f);
            m_shader->setMatrices(sleepModel, view, m_projectionMatrix);
            sleep->draw();
        }

        if (data.stunTime <= 0) {
            // The spells 37, 38, 43 and 44 while they are prepared: a spiral of cubes from the head
            // (AppearanceFlagHeadAimOrigin), the left hand (the right weapon id 12 on an odd combo count) or
            // the right hand along the attack direction, growing with the anticipation. Red, or blue for
            // Specialization 1.
            if ((data.currentAbility == AbilityFireball || data.currentAbility == AbilityWandFirebolt ||
                 data.currentAbility == AbilityWaterSplash || data.currentAbility == AbilityWandWaterDrop) &&
                data.timeSinceAbility < creature->anticipationTime()) {
                plasma::Vector<4, float> innerColor(1.0f, 0.0f, 0.0f, 1.0f);
                plasma::Vector<4, float> middleColor(1.0f, 0.25f, 0.0f, 1.0f);
                plasma::Vector<4, float> outerColor(1.0f, 0.5f, 0.0f, 1.0f);
                // 2.2.19: by the school (MageSchools.h).
                mage::palette(data.classType==ClassMage || data.classType==ClassRunekeeper ?
                              mage::elementOf(data) : foe::bolt::waterCast(data.currentAbility)?ElementWater:ElementFire,
                              innerColor,middleColor,outerColor);
                foe::bolt::tint(foe::bolt::source(m_world,*creature),innerColor,middleColor,outerColor);
                float growth = (float)data.timeSinceAbility / (float)creature->anticipationTime();
                if (data.currentAbility == AbilityWandFirebolt)
                    growth *= 0.5f;
                plasma::Vector<3, Fixed> origin = creature->sightPosition();
                if ((data.appearance.appearanceFlags & (1 << AppearanceFlagHeadAimOrigin)) && animation.m_headSprite) {
                    Sprite *head = animation.m_headSprite;
                    origin = plasma::Vector<3, Fixed>(-animation.m_originX, -animation.m_originY, Fixed(0)) +
                             plasma::Vector<3, Fixed>(
                                 animation.m_headMatrix *
                                 (0.5f * plasma::Vector<3, float>((float)head->sizeX(), (float)head->sizeY(),
                                                                  (float)head->sizeZ())));
                } else if (data.equipment.weaponRight.id == WeaponBracelet && data.hitCombo % 2 != 0) {
                    if (animation.m_handsSprite) {
                        Sprite *hands = animation.m_handsSprite;
                        origin = plasma::Vector<3, Fixed>(-animation.m_originX, -animation.m_originY, Fixed(0)) +
                                 plasma::Vector<3, Fixed>(
                                     animation.m_leftHandMatrix *
                                     (0.5f * plasma::Vector<3, float>((float)hands->sizeX(), (float)hands->sizeY(),
                                                                      (float)hands->sizeZ())));
                    } else {
                        origin = plasma::Vector<3, Fixed>(-animation.m_originX, -animation.m_originY, Fixed(0)) +
                                 plasma::Vector<3, Fixed>(animation.m_leftHandMatrix *
                                                          plasma::Vector<3, float>(0.0f, 0.0f, 0.0f));
                    }
                } else if (animation.m_handsSprite) {
                    Sprite *hands = animation.m_handsSprite;
                    origin = plasma::Vector<3, Fixed>(-animation.m_originX, -animation.m_originY, Fixed(0)) +
                             plasma::Vector<3, Fixed>(
                                 animation.m_rightHandMatrix *
                                 (0.5f * plasma::Vector<3, float>((float)hands->sizeX(), (float)hands->sizeY(),
                                                                  (float)hands->sizeZ())));
                }
                if (m_cubeSprite && mage::elementOf(data)==ElementEarth &&
                    !foe::bolt::colored(foe::bolt::source(m_world,*creature))) {
                    const float offset=plasma::Vector<3,float>(origin-creature->sightPosition()).squaredLength();
                    if(!std::isfinite(offset) || offset>144.f) origin=creature->sightPosition();
                    const auto center=spellcraft::Frame::draw(origin,m_drawOriginX,m_drawOriginY);
                    const float t=std::clamp(float(data.timeSinceAbility)/(std::max)(1,creature->anticipationTime()),0.f,1.f);
                    const auto point=center+creature->m_drawnAim*(.25f+.30f*t);
                    drawBoulder(point,.13f+.34f*t,t*135.f,unsigned(creature->m_id),.91f);
                    for(int n=0;n<3;++n) {
                        const float a=2.094395f*n+t*4.7f;
                        const float r=(1.f-t)*.51f+.08f;
                        drawBoulder(point+plasma::Vector<3,float>(std::cos(a)*r,std::sin(a)*r,-r*.62f),
                                    .12f,t*210.f+n*45.f,unsigned(n),.76f);
                    }
                } else if (m_cubeSprite && mage::elementOf(data)==ElementElectric &&
                           !foe::bolt::colored(foe::bolt::source(m_world,*creature))) {
                    const float offset=ArcPoint(origin-creature->sightPosition()).squaredLength();
                    if(!std::isfinite(offset) || offset>144.f)origin=creature->sightPosition();
                    const auto hand=spellcraft::Frame::draw(origin,m_drawOriginX,m_drawOriginY);
                    const auto tip=hand+creature->m_drawnAim*.56f;
                    const float t=data.timeSinceAbility*.009f;
                    corona(tip,.09f+.28f*growth,.095f,t,.036f,7);
                    drawArc(hand,tip,t,.055f);
                } else {
                    drawImpact(origin, data.attackRotation.normalized() * growth, data.rotation, innerColor, middleColor,
                               outerColor, data.timeSinceAbility, view, m_projectionMatrix, 1.0f, growth, 1.0f, 80, false);
                }
            }

            // Scale to the wearer, including remote characters. Build in camera-relative
            // space before converting from Fixed so strafing never quantizes the effect.
            const float width=(std::max)(.25f,data.appearance.size[0]);
            const float height=(std::max)(.45f,data.appearance.size[2]);
            plasma::Matrix<float> frame;
            bool painted=false;
            const auto paint=[&](float x,float y,float z,float w,float d,float h,
                                 float yaw,float tilt,unsigned rgb) {
                if(!m_cubeSprite || w<.004f || h<.004f || d<.004f)return;
                if(!painted) {
                    frame.identity();
                    const auto &p=creature->m_drawnPosition;
                    frame.translate(float(p[0]+m_drawOriginX),float(p[1]+m_drawOriginY),float(p[2])-creature->m_stepOffset);
                    frame.rotateZ(creature->m_drawnRotation[2]);
                    painted=true;
                }
                auto model=frame;
                model.translate(x*width,y*width,z*height);
                if(yaw)model.rotateZ(yaw);
                if(tilt)model.rotateY(tilt);
                model.scale(w*width,d*width,h*height);
                model.translate(-.5f,-.5f,-.5f);
                m_shader->setMatrices(model,view,m_projectionMatrix);
                m_shader->setMaterialColor(drawColor*plasma::Vector<4,float>(
                    float((rgb>>16)&255)/255.f,float((rgb>>8)&255)/255.f,float(rgb&255)/255.f,1.f));
                m_cubeSprite->draw();
            };
            const float seconds=float(startTime%600000)*.001f;
            if(data.hp>0 && data.currentAbility!=AbilityNone && data.timeSinceAbility>=0 &&
               (creature->m_stealth<=0.f || creature==m_player)) {
                const int duration=(std::max)(1,int(creature->attackDuration()));
                if(data.timeSinceAbility<duration)
                    ability_forms::cast(data.currentAbility,float(data.timeSinceAbility)/float(duration),seconds,paint);
            }

            for (std::list<Creature::Buff>::iterator buff = creature->m_buffs.begin(); buff != creature->m_buffs.end();
                 ++buff) {
                plasma::Vector<3, Fixed> feet =
                    creature->m_drawnPosition -
                    plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, creature->m_stepOffset));
                if(data.hp<=0 || buff->timeRemaining<=0)continue;
                const float integrity=buff->visualId==element_arts::GraniteSkin ?
                    buff->strength/(std::max)(1.f,creature->maxHP()*.30f):1.f;
                if(ability_forms::status(buff->type,buff->visualId,integrity,buff->timeRemaining,seconds,paint))continue;
                switch (buff->type) {
                case BuffManashield:
                    drawArcingCubeShell(feet, plasma::Vector<4, float>(0.2f, 0.2f, 1.0f, 1.0f),
                                        plasma::Vector<4, float>(0.2f, 0.75f, 1.0f, 1.0f), startTime, view,
                                        m_projectionMatrix, width + 0.5f, 0.05f,
                                        40);
                    break;
                case BuffInstantFire:
                    if(m_cubeSprite && buff->visualId==element_arts::Overcharge) {
                        const auto center=spellcraft::Frame::draw(creature->m_drawnPosition,m_drawOriginX,m_drawOriginY);
                        const float a=startTime*.008f;
                        for(float sign:{-1.f,1.f}) {
                            const ArcPoint point(.78f*sign,.07f*std::cos(a),.28f+.18f*std::sin(a*sign));
                            drawArc(center+point,center+ArcPoint(.46f*sign,.15f,-.68f),a*sign,.043f,5);
                            drawArc(center+point,center+ArcPoint(.37f*sign,.04f,.62f),a,.037f,3);
                        }
                        break;
                    }
                    drawRisingCubeRing(feet, plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f),
                                       plasma::Vector<4, float>(1.0f, 1.0f, 0.0f, 1.0f), startTime, view,
                                       m_projectionMatrix, width, 0.1f, 20);
                    break;
                }
            }
            if(painted)m_shader->setMaterialColor(drawColor);

            // A charged shot: a short pale spiral one block along the attack direction, as wide as
            // half the charge.
            if (data.currentAbility == AbilityChargedShot)
                drawImpact(data.position + plasma::Vector<3, Fixed>(data.attackRotation.normalized()),
                           data.attackRotation.normalized(), data.rotation,
                           plasma::Vector<4, float>(0.5f, 0.5f, 1.0f, 1.0f),
                           plasma::Vector<4, float>(0.75f, 0.75f, 1.0f, 1.0f),
                           plasma::Vector<4, float>(0.9f, 0.9f, 1.0f, 1.0f), data.timeSinceAbility, view,
                           m_projectionMatrix, data.charge * 0.5f, data.charge * 0.5f, 1.0f, 20, false);

            // The abilities 87 and 88: four rings in fire colours over the creature, which rise and widen
            // during the anticipation and close again right after it.
            if ((data.currentAbility == AbilityExplosion || data.currentAbility == AbilityFireExplosion) &&
                data.timeSinceAbility < creature->attackDuration()) {
                float rise = (float)data.timeSinceAbility / (float)creature->anticipationTime();
                if (rise > 1.0f) {
                    rise = 20.0f - rise * 19.0f;
                    if (0.0f > rise)
                        rise = 0.0f;
                }
                float height = rise * 4.0f;
                float scale = rise * 0.5f;
                int ring = 0;
                for (int count = 20; count < 72; count += 13) {
                    drawRisingCubeRing(data.position - plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                                                           0.0f, 0.0f, creature->m_stepOffset + 1.0f + height)),
                                       plasma::Vector<4, float>(1.0f, 0.0f, 0.0f, 1.0f),
                                       plasma::Vector<4, float>(1.0f, 1.0f, 0.0f, 1.0f), startTime, view,
                                       m_projectionMatrix, ring * 2.0f * height + 1.0f, scale, count);
                    ring++;
                }
            }
        }

        // Ability 101 (a shield, sprite 1067) grows in and out over 0.2 s at the creature's middle.
        if (data.currentAbility == AbilityBulwark && data.timeSinceAbility < creature->attackDuration()) {
            Sprite *shield = m_world.m_spriteManager.sprite(SpriteIronShield04);
            if (shield) {
                plasma::Matrix<float> shieldModel;
                shieldModel.identity();
                shieldModel.translate(plasma::Vector<3, float>(
                    data.position +
                    plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY,
                                             Fixed(data.appearance.size[2] * 0.5f + 0.25f - creature->m_stepOffset))));
                shieldModel.rotate(data.rotation[2], 0.0f, 0.0f, 1.0f);
                float scale = 0.8f / (float)shield->sizeX();
                if (data.timeSinceAbility < 200)
                    scale = data.timeSinceAbility / 200.0f * scale;
                if (data.timeSinceAbility > creature->attackDuration() - 200)
                    scale = (creature->attackDuration() - data.timeSinceAbility) / 200.0f * scale;
                shieldModel.scale(scale, scale, scale);
                shieldModel.translate(shield->sizeX() * -0.5f, shield->sizeY() * -0.5f, 0.0f);
                m_shader->setMatrices(shieldModel, view, m_projectionMatrix);
                m_shader->setMaterialColor(drawColor);
                shield->draw();
            }
        }

        // 2.2.15 (the player: "quest markers above npc's that have information on overworld dungeons and
        // stuff you can go to"): a small voxel sign over a townsperson who knows of a real place out
        // there (TownRumors.h): gold "!" with something new to tell, grey "?" when they told you
        // something today and know more. Within 40 blocks, turned to the camera, bobbing gently; drawn
        // with the creatures, so walls and roofs hide it as they hide the person.
        // 2.2.222 (the player: the inn keeper and the guild receptionist "just look like regular npc's" under the
        // "!"): someone who keeps a place, at their post and awake, wears its sign instead (RoleIcons.h):
        // steady, turned to the camera, about 0.7 blocks wide. News they carry shows as a small gold "!"
        // beside it; their grey "?" is left out. Alpha's own class sign below is not drawn over them.
        bool roleShown = false;
        if (data.hostilityType == HostilityFriendlyNpc && m_player && creature != m_player && creature->m_drawFade > .5f) {
            const auto gap = plasma::Vector<3, float>(data.position - m_player->m_entityData.position);
            const bool inRange = gap.squaredLength() < rumors::MarkerRange * rumors::MarkerRange;
            const int state = inRange ? rumors::marker(*this, *creature) : 0;
            const auto role = inRange && ecology::role(data.questZone[2]) == ecology::None && legacy::memorial(*creature) == legacy::Regular
                ? role_icons::of(m_world, *creature) : role_icons::Icon();
            Sprite *roleSign = role.any() ? role_icons::sprite(m_world.m_spriteManager, m_shader->getDevice(), role) : nullptr;
            roleShown = roleSign && roleSign->sizeX() > 0;
            const auto toCamera = plasma::Vector<3, float>(m_cameraPosition - data.position);
            const float yaw = std::atan2(toCamera[0], -toCamera[1]) * 57.29578f;
            const float bob = 0.12f * std::sin(float(m_world.getClock() % 100000) * 0.0026f + float(creature->m_id % 97));
            auto drawMark = [&](Sprite *mark, float voxel, float lift, float aside) {
                plasma::Matrix<float> markModel;
                markModel.identity();
                markModel.translate(plasma::Vector<3, float>(
                    data.position +
                    plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY,
                                             Fixed(data.appearance.size[2] * 0.5f + lift - creature->m_stepOffset))));
                markModel.rotateZ(yaw);
                markModel.translate(aside, 0.0f, 0.0f);
                markModel.scale(voxel, voxel, voxel);
                markModel.translate(mark->sizeX() * -0.5f, mark->sizeY() * -0.5f, 0.0f);
                m_shader->setMatrices(markModel, view, m_projectionMatrix);
                m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                mark->draw();
            };
            // 2.2.224 (the player, screenshot: the role sign sat over the speech bubble's tail): while this person's
            // bubble is up, their sign and marks give way to it (Alpha's class sign stays hidden too).
            bool talking = false;
            for (const SpeechWidget *voice : m_speechWidgets)
                if (voice && voice->m_creature == creature && voice->m_dialogIndex < int(voice->m_dialogs.size())) { talking = true; break; }
            if (m_dialogWidget && m_dialogWidget->m_creature == creature) talking = true;
            if (talking) {
            } else if (roleShown) {
                // Patch 733 (the player: "Why does the inn keeper have 2 icons? The bed one and the exclamation mark. I talk to
                // him and he doesn't have any quests"): someone who keeps a place opens that place's screen when spoken
                // to, so a lead they know is never told there; the small gold "!" beside the role sign is gone.
                drawMark(roleSign, role_icons::Width / float(roleSign->sizeX()), .8f, 0.f);
            } else if (Sprite *mark = state ? rumors::glyph(*this, state) : nullptr)
                drawMark(mark, 0.15f, 0.95f + bob, 0.f);
        }

        // The sign over a friendly creature's head (hostility type 3): by its class (0x80..0x82, 0x83,
        // 0x89), or the quest mark (sprite 2315) when the region of its home zone holds a mission near the
        // player's level, green until the zone is discovered.
        if (data.hostilityType == HostilityFriendlyNpc && !roleShown && ecology::role(data.questZone[2])==ecology::None && legacy::memorial(*creature)==legacy::Regular) {
            plasma::Vector<4, float> signColor(1.0f, 1.0f, 1.0f, 1.0f);
            Sprite *sign = 0;
            if (data.classType == ClassItemVendor || data.classType == ClassWeaponVendor ||
                data.classType == ClassArmorVendor)
                sign = m_world.m_spriteManager.sprite(SpriteIconVendor);
            if (data.classType == ClassAnalyzer)
                sign = m_world.m_spriteManager.sprite(SpriteIconAnalyze);
            if (data.classType == ClassAdapter)
                sign = m_world.m_spriteManager.sprite(SpriteMission);
            plasma::Vector<3, int> &home = data.questZone;
            // Mod actors use this field for identity. Only real, visited quest destinations get a speech sign.
            if (m_player && home[2]==0 && home[0]>=0 && m_worldMap.wasVisited(home[0],home[1])) {
                ZoneTile *tile = m_worldMap.getZoneTile(home[0], home[1]);
                int level = m_player->m_entityData.level;
                Region::Cell *cell = m_world.getCell(home[0], home[1]);
                if (cell && cell->kind && cell->level >= level - QuestLevelRange &&
                    cell->level <= level + QuestLevelRange) {
                    sign = m_world.m_spriteManager.sprite(SpriteIconTalk);
                } else {
                    Region::Record *record =
                        m_world.getRecord(home[0] / ZonesPerSceneryRecord, home[1] / ZonesPerSceneryRecord);
                    if (record && record->kind && record->level >= level - QuestLevelRange &&
                        record->level <= level + QuestLevelRange)
                        sign = m_world.m_spriteManager.sprite(SpriteIconTalk);
                }
                if (!sign)
                    continue;
                if (tile && tile->isDiscovered())
                    signColor = plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f);
                else
                    signColor = plasma::Vector<4, float>(0.25f, 1.0f, 0.25f, 1.0f);
            }
            if (sign) {
                plasma::Matrix<float> signModel;
                signModel.identity();
                signModel.translate(plasma::Vector<3, float>(
                    data.position +
                    plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY,
                                             Fixed(data.appearance.size[2] * 0.5f + 0.25f - creature->m_stepOffset))));
                signModel.rotate(data.rotation[2], 0.0f, 0.0f, 1.0f);
                float scale = 0.8f / (float)sign->sizeX();
                signModel.scale(scale, scale, scale);
                signModel.translate(sign->sizeX() * -0.5f, sign->sizeY() * -0.5f, 0.0f);
                m_shader->setMatrices(signModel, view, m_projectionMatrix);
                m_shader->setMaterialColor(signColor);
                sign->draw();
            }
        }
    }

    NOVA_SPAN_END(CreatureDraw);
    // A debugging overlay (m_showPathSearch, never set by the code read so far): every creature's path
    // search as small cubes, blue for the discovered blocks, red for the path, yellow at the goal and
    // green at the start.
    if (m_showPathSearch) {
        for (std::vector<CreatureDistance>::iterator it = creatures.begin(); it != creatures.end(); it++) {
            Creature *creature = it->creature;
            for (auto node = creature->m_pathNodes.begin();
                 node != creature->m_pathNodes.end(); ++node) {
                Sprite *cube = m_cubeSprite;
                m_shader->setMaterialColor(plasma::Vector<4, float>(0.2f, 0.7f, 1.0f, 1.0f));
                plasma::Matrix<float> nodeModel;
                nodeModel.identity();
                const auto &block = node->first;
                nodeModel.translate((float)(Fixed(block[0]) + 0.5f + m_drawOriginX),
                                    (float)(Fixed(block[1]) + 0.5f + m_drawOriginY), (float)block[2]);
                nodeModel.scale(0.2f, 0.2f, 0.2f);
                nodeModel.translate(cube->sizeX() * -0.5f, cube->sizeY() * -0.5f, 0.0f);
                m_shader->setMatrices(nodeModel, view, m_projectionMatrix);
                cube->draw();
            }
            for (std::list<plasma::Vector<3, int>>::iterator block = creature->m_path.begin();
                 block != creature->m_path.end(); ++block) {
                Sprite *cube = m_cubeSprite;
                m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 0.1f, 0.15f, 1.0f));
                plasma::Matrix<float> blockModel;
                blockModel.identity();
                blockModel.translate((float)(Fixed((*block)[0]) + 0.5f + m_drawOriginX),
                                     (float)(Fixed((*block)[1]) + 0.5f + m_drawOriginY), (float)(*block)[2]);
                blockModel.scale(0.25f, 0.25f, 0.25f);
                blockModel.translate(cube->sizeX() * -0.5f, cube->sizeY() * -0.5f, 0.0f);
                m_shader->setMatrices(blockModel, view, m_projectionMatrix);
                cube->draw();
            }
            if (!creature->m_path.empty()) {
                Sprite *cube = m_cubeSprite;
                m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 0.15f, 1.0f));
                plasma::Matrix<float> goalModel;
                goalModel.identity();
                goalModel.translate((float)(Fixed(toBlock(creature->m_pathGoal[0])) + 0.5f + m_drawOriginX),
                                    (float)(Fixed(toBlock(creature->m_pathGoal[1])) + 0.5f + m_drawOriginY),
                                    (float)toBlock(creature->m_pathGoal[2]));
                goalModel.scale(0.25f, 0.25f, 0.25f);
                goalModel.translate(cube->sizeX() * -0.5f, cube->sizeY() * -0.5f, 0.0f);
                m_shader->setMatrices(goalModel, view, m_projectionMatrix);
                cube->draw();
                m_shader->setMaterialColor(plasma::Vector<4, float>(0.15f, 1.0f, 0.15f, 1.0f));
                plasma::Matrix<float> startModel;
                startModel.identity();
                startModel.translate((float)(Fixed(toBlock(creature->m_pathStart[0])) + 0.5f + m_drawOriginX),
                                     (float)(Fixed(toBlock(creature->m_pathStart[1])) + 0.5f + m_drawOriginY),
                                     (float)toBlock(creature->m_pathStart[2]));
                startModel.scale(0.25f, 0.25f, 0.25f);
                startModel.translate(cube->sizeX() * -0.5f, cube->sizeY() * -0.5f, 0.0f);
                m_shader->setMatrices(startModel, view, m_projectionMatrix);
                cube->draw();
            }
        }
    }

    // The particles: each a cube, turned, sized and transformed by its matrix; types 0 and 4 take the
    // light of their block (at least 0.2) and fade, the others are opaque.
    m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    if(m_player && m_world.m_livingGeography)
        town_depths::shutter::draw(*this,view,tint);
    #include "OreFaces.inl"
    NOVA_SPAN(ParticleDraw);
    std::vector<const Particle*> fishingRipples;
    std::vector<std::pair<float,const Particle*>> translucentAir;
    for (std::list<Particle>::iterator particle = m_particles.begin(); particle != m_particles.end(); ++particle) {
        if(journey::fordPart(particle->type)) {
            if(particle->age<0 || !isSphereVisible(particle->position,5.f,effectRange))continue;
            const int kind=particle->type;
            const float t=std::clamp(float(particle->age)/float(particle->lifetime),0.f,1.f);
            const auto &d=particle->rotation;
            const float yaw=std::atan2(-d[0],d[1])*57.29578f;
            plasma::Matrix<float> base;
            base.identity();
            base.translate(float(m_drawOriginX+particle->position[0]),float(m_drawOriginY+particle->position[1]),float(particle->position[2]));
            const bool flashing=kind==journey::HammerFlash || kind==journey::BladeFlash;
            if(flashing || kind==journey::WaterWing) {
                base.rotateZ(yaw);
                auto chip=[&](float x,float y,float z,float sx,float sy,float sz,float tilt,const plasma::Vector<4,float> &color){
                    auto m=base;m.translate(x,y,z);m.rotateX(tilt);m.scale(sx,sy,sz);m.translate(-.5f,-.5f,-.5f);
                    m_shader->setMaterialColor(color*tint);m_shader->setMatrices(m,view,m_projectionMatrix);m_cubeSprite->draw();
                };
                if(kind==journey::WaterWing) {
                    const float rise=std::sin(3.14159f*t)*particle->size;
                    for(int side:{-1,1})for(int rib=0;rib<4;++rib) {
                        const float u=rib/3.f,h=rise*(1.f-.58f*u);
                        const float x=side*(.11f+(.30f+.68f*t)*u);
                        const float y=.32f+t*.8f-u*.95f;
                        chip(x,y,h*.32f,.17f,.22f,.10f+h*.52f,-22.f,{.29f,.69f,.89f,1});
                        chip(x,y,h*.60f,.14f,.18f,.07f+h*.15f,-22.f,{.78f,.93f,.98f,1});
                    }
                } else {
                    const float hot=(1.f-t)*(1.f-t);
                    const float size=kind==journey::HammerFlash?.42f:.25f;
                    chip(0,0,size*hot,size*(1.f+hot),size*(1.f+hot),size*(.3f+hot),15.f,{1.f,.97f,.79f,1});
                    for(int i=0;i<5;++i) {
                        const float theta=1.25664f*i;
                        chip(std::cos(theta)*t*.80f,std::sin(theta)*t*.80f,.20f+t*(.3f+.16f*i),
                             .035f+hot*.05f,.06f,.08f+.36f*hot*(1+.15f*i),24.f-12.f*i,particle->color);
                    }
                }
                m_shader->setMaterialColor({1,1,1,1});continue;
            }
            if(journey::risingFault(kind)) {
                static const int stone[]={nova::modelSlot("zzz-nova-motion","10-turf-fault.cub",-1),
                    nova::modelSlot("zzz-nova-motion","11-shale-fault.cub",-1),
                    nova::modelSlot("zzz-nova-motion","12-snow-fault.cub",-1),
                    nova::modelSlot("zzz-nova-motion","13-sandstone-fault.cub",-1)};
                const int slot=stone[kind-journey::TurfFault];
                auto *tooth=slot<0?nullptr:m_world.m_spriteManager.sprite(slot);
                if(!tooth)continue;
                const float rise=std::clamp(t/.16f,0.f,1.f);
                const float sink=std::clamp((t-.48f)/.52f,0.f,1.f);
                const float height=(1.f-(1.f-rise)*(1.f-rise))*(1.f-sink*sink);
                const float h=particle->size;
                base.rotateZ(yaw);
                base.scale(.127f*(.64f+h*.105f),.14f*(.65f+h*.11f),h*height/tooth->sizeZ());
                base.translate(-.50f*tooth->sizeX(),-.48f*tooth->sizeY(),-.08f);
                const auto &c=particle->color;
                m_shader->setMaterialColor(plasma::Vector<4,float>(.70f+.32f*c[0],.70f+.32f*c[1],.70f+.32f*c[2],1)*tint);
                m_shader->setMatrices(base,view,m_projectionMatrix);tooth->draw();
                m_shader->setMaterialColor({1,1,1,1});continue;
            }
            static const int custom[]={nova::modelSlot("zzz-nova-motion","01-cutting-front.cub",-1),
                nova::modelSlot("zzz-nova-motion","03-sod-plate.cub",-1),nova::modelSlot("zzz-nova-motion","04-shale-plate.cub",-1),
                nova::modelSlot("zzz-nova-motion","05-frost-plate.cub",-1),nova::modelSlot("zzz-nova-motion","06-sand-plate.cub",-1)};
            const bool front=kind==journey::BladeFront,plate=journey::brokenPlate(kind);
            static const int shaft=nova::modelSlot("zzz-nova-motion","02-reed-spear.cub",-1);
            const int id=front || plate ? custom[kind-journey::BladeFront] : kind==journey::StuckArrow?int(SpriteArrow):shaft;
            Sprite *model=id>=0?m_world.m_spriteManager.sprite(id):nullptr;
            if(!model)continue;
            if(front) {
                const float travel=(std::min)(particle->size,float(particle->age)*.032f);
                base.translate(d[0]*travel,d[1]*travel,d[2]*travel);
                base.rotateZ(yaw);base.rotateX(std::asin(std::clamp(d[2],-1.f,1.f))*57.29578f);
                base.scale(.095f,.118f,.091f);
                m_shader->setMaterialColor(particle->color*tint);
            } else if(plate) {
                const float lift=4.f*t*(1.f-t)*d[2],stride=particle->size;
                base.translate(d[0]*t*.34f,d[1]*t*.34f,lift-.09f);
                base.rotateZ(yaw);
                base.rotateX(35.f*std::sin(t*3.14159f));
                base.scale(.13f*stride,.12f*stride,.11f*stride);
                const float light=std::clamp(m_world.cubeLight(int(particle->position[0]),int(particle->position[1]),
                    int(particle->position[2])+1,nullptr,0)/255.f,.2f,1.f);
                plasma::Vector<4,float> soil{light*(.63f+.37f*particle->color[0]),light*(.63f+.37f*particle->color[1]),light*(.63f+.37f*particle->color[2]),1};
                m_shader->setMaterialColor(soil*tint);
                m_shader->setAlpha(std::clamp((1.f-t)*10.f,0.f,1.f));
            } else {
                const float length=kind==journey::StuckSpear?2.6f:1.26f;
                base.translate(-d[0]*length*.48f,-d[1]*length*.48f,-d[2]*length*.48f);
                base.rotateZ(yaw);base.rotateX(std::asin(std::clamp(d[2],-1.f,1.f))*57.29578f+
                    std::sin(t*64.f)*4.f*std::exp(-t*11.f));
                const float unit=length/float((std::max)(1,model->sizeY()));
                base.scale(unit,unit,unit);
                m_shader->setMaterialColor(tint);
                m_shader->setAlpha(std::clamp((1.f-t)*9.f,0.f,1.f));
            }
            base.translate(-.5f*model->sizeX(),-.5f*model->sizeY(),-.5f*model->sizeZ());
            m_shader->setMatrices(base,view,m_projectionMatrix);model->draw();
            m_shader->setAlpha(1.f);m_shader->setMaterialColor({1,1,1,1});continue;
        }
        if(particle->type==ParticleFishingRipple || particle->type==ParticleCoilWake) {
            if(particle->age<0) continue;
            const bool coil=particle->type==ParticleCoilWake;
            if(fishingRipples.size()<(coil?24u:16u) && isSphereVisible(particle->position,coil?8.f:particle->size*1.8f,coil?104.f:48.f))
                fishingRipples.push_back(&*particle);
            continue;
        }
        if (!isSphereVisible(particle->position, particle->size, effectRange))
            continue;
        if (airways_draw::drawParticle(*this, *particle, view, tint)) // 2.2.39: an air dash's streak
            continue;
        // Water writes its surface depth later. A translucent puff cannot own
        // that depth or the player will see the lake bed through the smoke.
        if(particle->type==fx::Smoke || particle->type==fx::Haze || particle->type==fx::Breath ||
           particle->type==fx::Dust || particle->type==fx::Ember) {
            if(particle->age>=0)translucentAir.emplace_back(
                plasma::Vector<3,float>(particle->position-m_cameraPosition).squaredLength(),&*particle);
            continue;
        }
        if (fx::draw(*this, *particle, view, tint)) // 2.2.16: Nova's effects (NovaFx.inl)
            continue;
        if (tell::drawDecal(*this, *particle, view, tint)) // 2.2.18: enemy telegraph decals (FoeTelegraphFx.h)
            continue;
        if(particle->type==angling::HatchWing || particle->type==angling::HatchSeed) {
            const bool fly=particle->type==angling::HatchWing;
            const float t=float(particle->age)/float(particle->lifetime);
            const float hover=fly?.18f+.11f*std::sin(t*13.f):.06f*(1.f-t);
            const float turn=particle->rotation[2]+(fly?std::sin(t*7.f)*35.f:t*51.f);
            const float x=float(m_drawOriginX+particle->position[0])+.16f*std::sin(t*7.f);
            const float y=float(m_drawOriginY+particle->position[1])+.11f*t;
            const float z=float(particle->position[2])+hover;
            const float light=(std::clamp)(m_world.cubeLight(int(particle->position[0]),int(particle->position[1]),int(z),nullptr,0)/255.f,.32f,1.f);
            auto part=[&](float u,float v,float h,float yaw,float roll,float length,float width,float depth,
                          plasma::Vector<4,float> color) {
                plasma::Matrix<float> model;model.identity();model.translate(x,y,z);model.rotateZ(turn);
                model.translate(u,v,h);model.rotateZ(yaw);model.rotateX(roll);
                model.scale(length,width,depth);model.translate(-.5f,-.5f,-.5f);
                color[0]*=light;color[1]*=light;color[2]*=light;
                m_shader->setMaterialColor(color*tint);m_shader->setMatrices(model,view,m_projectionMatrix);m_cubeSprite->draw();
            };
            m_shader->setAlpha((std::min)(1.f,(1.f-t)*8.f));
            if(fly) {
                part(0,0,0,0,0,.23f,.047f,.045f,{.30f,.23f,.11f,1.f});
                for(int side:{-1,1}) {
                    part(.015f,.07f*side,.045f,side*27.f,side*(24.f+23.f*std::sin(t*66.f)),.16f,.10f,.022f,{.88f,.83f,.62f,1.f});
                    part(-.14f,.031f*side,0,side*-17.f,0,.13f,.017f,.017f,{.65f,.52f,.32f,1.f});
                }
            } else {
                part(0,0,.012f,0,0,.08f,.067f,.04f,{.38f,.24f,.10f,1.f});
                for(int side:{-1,1})part(.07f,.067f*side,.022f,side*38.f,side*9.f,.18f,.066f,.018f,{.77f,.48f,.20f,1.f});
            }
            m_shader->setAlpha(1.f);continue;
        }
        if (particle->type == local::SpringVapor) {
            const float t=float(particle->age)/float(particle->lifetime);
            const float opacity=.44f*std::sin(t*3.14159265f);
            const float width=particle->size*(.38f+.85f*t);
            const float bend=std::sin(t*5.f)*width*.45f;
            m_shader->setAlpha(opacity);
            m_shader->setMaterialColor(particle->color*tint);
            for (int part=0;part<2;++part) {
                plasma::Matrix<float> wisp;
                wisp.identity();
                wisp.translate(float(m_drawOriginX+particle->position[0])+bend+part*width*.34f,
                    float(m_drawOriginY+particle->position[1])+t*.18f,
                    float(particle->position[2])+.14f+t*.95f+part*.10f);
                wisp.rotateZ(20.f+t*42.f);wisp.scale(width,width*.42f,width*.14f);
                wisp.translate(-.5f,-.5f,-.5f);
                m_shader->setMatrices(wisp,view,m_projectionMatrix);m_cubeSprite->draw();
            }
            m_shader->setAlpha(1.f);
            continue;
        }
        float brightness = 1.0f;
        if (particle->type == ParticleLitCube || particle->type == ParticleLeaf) {
            brightness = m_world.cubeLight((int)particle->position[0], (int)particle->position[1],
                                           (int)particle->position[2], 0, 0) /
                         255.0f;
            if (0.2f > brightness)
                brightness = 0.2f;
        }
        plasma::Vector<4, float> particleColor =
            particle->color * plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, brightness) * tint;
        if (particle->type != ParticleLitCube && particle->type != ParticleLeaf)
            particleColor[3] = 1.0f;
        if (particle->type==ecology::Firefly) particleColor[3]=region_light::moteGlow(*particle,daylight,cavernAir);
        // A footprint (FootTrail.inl) holds, then fades out over the last 45% of its life.
        const bool print=particle->type==ecology::Footprint;
        float opacity=1.f;
        if(print) {
            const float t=std::clamp((float(particle->age)/float(particle->lifetime)-.55f)/.45f,0.f,1.f);
            opacity=1.f-t*t*(3.f-2.f*t);
        } else {
            const float radius=(std::max)(.08f,particle->size);
            const float d=plasma::Vector<3,float>(particle->position-m_cameraPosition).length();
            opacity=std::clamp((d-radius*.9f-.16f)/(radius*1.8f+.35f),0.f,1.f);
        }
        if(opacity<.005f)continue;
        if(opacity<1.f)m_shader->setAlpha(opacity);
        m_shader->setMaterialColor(particleColor);
        plasma::Matrix<float> particleModel;
        particleModel.identity();
        particleModel.translate(plasma::Vector<3, float>(
            particle->position + plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0))));
        particleModel.rotate(particle->rotation[2], 0.0f, 0.0f, 1.0f);
        particleModel.rotate(particle->rotation[1], 0.0f, 1.0f, 0.0f);
        particleModel.rotate(particle->rotation[0], 1.0f, 0.0f, 0.0f);
        float moteSize=particle->size;
        if (particle->type==ecology::Firefly)
            moteSize*=(.64f+.36f*std::sin(particle->age*.006f))*std::sqrt(region_light::moteEnvelope(*particle));
        particleModel.scale(moteSize,moteSize,moteSize);
        particleModel *= particle->matrix;
        particleModel.translate(-0.5f, -0.5f, -0.5f);
        m_shader->setMatrices(particleModel, view, m_projectionMatrix);
        m_cubeSprite->draw();
        if(opacity<1.f)m_shader->setAlpha(1.f);
    }
    airways_draw::draw(*this,view,tint); // 2.2.39: the old ways (AirWaysDraw.inl)
    travel_draw::world(*this,view,tint); // 2.2.40: a wagon waiting on the road (TravelWaysDraw.inl)
    storm_sky::drawBolts(*this,view,worldSight);
    wonder_sky::drawPhantoms(*this,view,worldSight); // 2.2.39: the aurora's stones, the Veil's hamlet
    m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);

    NOVA_SPAN_END(ParticleDraw);
    // The projectiles: a sprite by type, turned along the flight, and the effects of the types that
    // have some.
    NOVA_SPAN(ProjectileDraw);
    #include "VigilFlightDraw.inl"
    for (std::list<BulletPacket>::iterator projectile = m_world.m_projectiles.begin();
         projectile != m_world.m_projectiles.end(); ++projectile) {
        if (!isSphereVisible(projectile->position, projectile->sizeInBlocks, plantFadeEnd))
            continue;
        Sprite *sprite;
        switch (projectile->projectileType) {
        case ProjectileArrow:
            // Barbs and droplets keep native arrow flight, including
            // gravity, water and the single-hit rule. The packed pigment
            // travels with the shot even after its owner leaves view.
            if(m_cubeSprite && foe::bolt::colored(projectile->unused38) &&
               projectile->velocity.squaredLength()>.0001f) {
                const int pigment=projectile->unused38;
                const bool wet=foe::bolt::surface(pigment)==foe::bolt::Liquid;
                const auto axis=projectile->velocity.normalized();
                const float size=projectile->sizeInBlocks;
                for(int piece=0;piece<3;++piece) {
                    plasma::Matrix<float> barb;
                    barb.identity();
                    barb.translate(plasma::Vector<3,float>(projectile->position+
                        plasma::Vector<3,Fixed>(m_drawOriginX,m_drawOriginY,Fixed(0))));
                    barb.translate(axis*(size*(wet?-.54f*piece:.79f*(1-piece))));
                    barb.rotateTowards(plasma::Vector<3,float>(0,1,0),axis);
                    barb.rotateY(float(projectile->currentTime)*.34f);
                    const float width=size*(wet?1.f-.31f*piece:piece==1?.67f:.36f);
                    barb.scale(width,size*(wet?1.2f-.22f*piece:.91f),width);
                    barb.translate(-.5f,-.5f,-.5f);
                    m_shader->setMaterialColor(tint*foe::bolt::tone(pigment,1.f-.16f*piece,piece?0.f:.13f));
                    m_shader->setMatrices(barb,view,m_projectionMatrix);
                    m_cubeSprite->draw();
                }
                m_shader->setMaterialColor(tint);
                continue;
            }
            if(journey::thrownSpear(*projectile)) {
                static const int spearSlot=nova::modelSlot("zzz-nova-motion","02-reed-spear.cub",SpriteArrow);
                sprite=m_world.m_spriteManager.sprite(spearSlot);
            } else sprite=m_world.m_spriteManager.sprite(SpriteArrow);
            // A pale spiral behind an arrow with knockback.
            if (projectile->knockback != 0.0f)
                drawImpact(projectile->position + plasma::Vector<3, Fixed>(projectile->velocity.normalized()),
                           projectile->velocity.normalized(), plasma::Vector<3, float>(0.0f, 0.0f, 0.0f),
                           plasma::Vector<4, float>(0.5f, 0.5f, 1.0f, 1.0f),
                           plasma::Vector<4, float>(0.75f, 0.75f, 1.0f, 1.0f),
                           plasma::Vector<4, float>(0.9f, 0.9f, 1.0f, 1.0f), projectile->currentTime, view,
                           m_projectionMatrix, projectile->knockback * 0.5f, projectile->knockback, 1.0f, 20, false);
            // A charged shot parts the air in two trailing streaks; a thrown spear
            // sheds two short fins of displaced air as it leaves the hand.
            if (m_cubeSprite && (projectile->powered || journey::thrownSpear(*projectile)) &&
                projectile->velocity.squaredLength() > .01f) {
                const bool spear = journey::thrownSpear(*projectile);
                const float age = float(projectile->currentTime);
                const float fade = spear ? 1.f - std::clamp(age / 260.f, 0.f, 1.f) : 1.f;
                if (fade > 0.f) {
                    const auto along = projectile->velocity.normalized();
                    auto across = plasma::Vector<3, float>(0.f, 0.f, 1.f).cross(along);
                    if (across.squaredLength() < .0001f) across = plasma::Vector<3, float>(1.f, 0.f, 0.f);
                    across = across.normalized();
                    const float yawWake = std::atan2(-along[0], along[1]) * 57.29578f;
                    const float tiltWake = std::atan2(along[2], std::hypot(along[0], along[1])) * 57.29578f;
                    m_shader->setMaterialColor(spear ? plasma::Vector<4, float>(.84f, .90f, .86f, 1.f) * tint
                                                     : plasma::Vector<4, float>(.80f, .87f, 1.f, 1.f) * tint);
                    for (int sideOfWake : {-1, 1}) for (int i = 0; i < 4; ++i) {
                        const float back = spear ? .55f + i * .32f : 1.1f + i * .6f;
                        const float spread = spear ? (.16f + .14f * i) * (.6f + .4f * fade) : .09f + .08f * i;
                        const float thick = (spear ? .085f : .065f) * (1.f - .2f * i) * fade;
                        const auto at = plasma::Vector<3, float>(projectile->position +
                                        plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0))) -
                                        along * back + across * (float(sideOfWake) * spread);
                        plasma::Matrix<float> streak;
                        streak.identity();
                        streak.translate(at);
                        streak.rotateZ(yawWake + (spear ? float(sideOfWake) * 24.f : 0.f));
                        streak.rotateX(tiltWake);
                        streak.scale(thick, thick * (spear ? 3.2f : 5.f), thick);
                        streak.translate(-.5f, -.5f, -.5f);
                        m_shader->setMatrices(streak, view, m_projectionMatrix);
                        m_cubeSprite->draw();
                    }
                }
            }
            break;
        case ProjectileBoomerang: {
            // The thrown model belongs to this flight, even if the owner changes equipment in midair.
            sprite=m_world.m_spriteManager.sprite(projectile->unused38);
            if(!sprite)sprite=m_world.m_spriteManager.sprite(SpriteWoodBoomerang1);
            break;
        }
        case ProjectileRock:
            sprite = m_world.m_spriteManager.sprite(SpriteIronDeposit);
            break;
        case ProjectileMagic: {
            // A spiral six times its size along the flight, in fire colours or, for an owner of specialization
            // 1, in blue; no sprite.
            const auto along = projectile->velocity.squaredLength() > 1.e-8f ?
                projectile->velocity.normalized() * projectile->visualSize * 6.0f : plasma::Vector<3,float>(0.f,0.f,0.f);
            plasma::Vector<4, float> innerColor(1.0f, 0.0f, 0.0f, 1.0f);
            plasma::Vector<4, float> middleColor(1.0f, 0.25f, 0.0f, 1.0f);
            plasma::Vector<4, float> outerColor(1.0f, 0.5f, 0.0f, 1.0f);
            const int material=projectile->unused38;
            // 2.2.19: the projectile's own element when it carries one (MageSchools.h): the earth and electric
            // schools' colours, and fire or water whoever owns it.
            mage::palette(foe::bolt::visualElement(*projectile),innerColor,middleColor,outerColor);
            // An art's strike waiting its turn in the sky is not drawn yet (ElementArts.h).
            if (projectile->currentTime < 0)
                continue;
            // 2.2.18: by the spell's kind (SpellCraft.h): a ring blast is only its burst (NovaFx.inl); a
            // chain crackles violet (icy for water); an orb or a charged burst glows white-hot at its heart.
            {
                const int spellKind = spellcraft::kindOf(*projectile);
                if (spellKind == combo::SpellRing || projectile->velocity.squaredLength() < 0.0001f)
                    continue;
                if(m_cubeSprite && spellKind==combo::SpellArcane) {
                    using Color=plasma::Vector<4,float>;
                    const auto center=spellcraft::Frame::draw(projectile->position,m_drawOriginX,m_drawOriginY);
                    const auto dir=projectile->velocity.normalized();
                    const auto side=dir.cross(std::fabs(dir[2])>.95f?ArcPoint(1,0,0):ArcPoint(0,0,1)).normalized();
                    const auto up=dir.cross(side);
                    // A pearl core and two braided, tapering streams. Clamp the
                    // length at launch so the tails never reach behind the wand.
                    const float time=float(projectile->currentTime);
                    const bool orbit=spellcraft::orbiting(*projectile);
                    const float fade=spellcraft::orbitFade(*projectile);
                    const float length=orbit?.61f*fade:(std::min)(1.34f,time*.029f);
                    for(int n=0;n<9;++n) {
                        const float t=.125f*n;
                        const float turn=.024f*time-3.9f*t+(n%2?3.14159f:0.f);
                        const float r=n?(.19f-.12f*t)*(orbit?.7f*fade:1.f):0.f;
                        plasma::Matrix<float> gem;
                        gem.identity();
                        gem.translate(center-dir*(length*t)+(side*std::cos(turn)+up*std::sin(turn))*r);
                        gem.rotateTowards(ArcPoint(0.f,1.f,0.f),dir);
                        gem.rotate(45.f+time*.32f,0.f,1.f,0.f);
                        const float k=(n?.16f-.095f*t:.23f)*(orbit?.82f*fade:1.f);
                        gem.scale(k,k*1.75f,k);gem.translate(-.5f,-.5f,-.5f);
                        m_shader->setMaterialColor(tint*(!n?Color(1.f,.91f,1.f,2.f):
                            n%2?Color(.69f,.28f,1.f,2.f):Color(.35f,.84f,1.f,2.f)));
                        m_shader->setMatrices(gem,view,m_projectionMatrix);
                        m_cubeSprite->draw();
                    }
                    m_shader->setMaterialColor(tint);
                    continue;
                }
                const bool water = projectile->element == ElementWater ||
                                   (projectile->element == 0 && innerColor[2] > 0.5f);
                // 2.2.19: an earth spell is a tumbling rock in a dust spiral; an electric one a white-hot core
                // crackling with short strokes (drawn here, its dust and sparks are NovaFx.inl's).
                const bool physical=foe::bolt::colored(material) && foe::bolt::surface(material)!=foe::bolt::Magic;
                if (m_cubeSprite && projectile->element==ElementEarth && !foe::bolt::colored(material)) {
                    const auto center=spellcraft::Frame::draw(projectile->position,m_drawOriginX,m_drawOriginY);
                    const float light=(std::max)(.36f,m_world.cubeLight(int(projectile->position[0]),
                        int(projectile->position[1]),int(projectile->position[2]),0,0)/255.f);
                    const float diameter=std::clamp(projectile->visualSize*.77f,.44f,2.1f);
                    const unsigned variant=unsigned(projectile->ownerId)+unsigned(spellKind);
                    drawBoulder(center,diameter,projectile->currentTime*.29f,variant,light);
                    continue; // trails and broken chips come from the particle system
                }
                if (m_cubeSprite && physical && spellKind != combo::SpellSpike) {
                    const float rock = (std::max)(0.35f, projectile->visualSize * 0.42f);
                    for (int piece = 0; piece < 3; ++piece) {
                        plasma::Matrix<float> stone;
                        stone.identity();
                        stone.translate(plasma::Vector<3, float>(projectile->position +
                                        plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0))));
                        const float k = piece ? 0.62f - 0.12f * piece : 1.0f;
                        if (foe::bolt::surface(material)==foe::bolt::Liquid) {
                            const auto flight=projectile->velocity.normalized();
                            stone.translate(flight*(-piece*rock*.72f));
                            stone.rotateTowards(plasma::Vector<3,float>(0.f,1.f,0.f),flight);
                            stone.scale(rock*k*.86f,rock*k*(1.24f+.08f*std::sin(projectile->currentTime*.012f)),rock*k*.86f);
                        } else {
                            stone.rotate(projectile->currentTime * (0.35f + 0.1f * piece), 0.3f + piece * 0.4f, 1.0f, 0.2f * piece);
                            stone.translate(piece ? rock * 0.32f * (piece == 1 ? 1.f : -1.f) : 0.f, 0.f, piece ? rock * 0.2f : 0.f);
                            stone.scale(rock * k, rock * k * 0.86f, rock * k * 0.78f);
                        }
                        stone.translate(-0.5f, -0.5f, -0.5f);
                        const float lightHere = m_world.cubeLight((int)projectile->position[0], (int)projectile->position[1],
                                                                  (int)projectile->position[2], 0, 0) / 255.0f;
                        const float illumination=(std::max)(.35f,lightHere);
                        const auto paint=foe::bolt::tone(material,piece==2?.72f:1.f,0.f,illumination);
                        m_shader->setMaterialColor(tint*paint);
                        m_shader->setMatrices(stone, view, m_projectionMatrix);
                        m_cubeSprite->draw();
                    }
                    m_shader->setMaterialColor(tint);
                    continue;
                }
                if (!foe::bolt::colored(material) && m_cubeSprite && projectile->element == ElementElectric) {
                    const auto center=spellcraft::Frame::draw(projectile->position,m_drawOriginX,m_drawOriginY);
                    const float a=projectile->currentTime*.017f;
                    if(spellKind==combo::SpellBall) {
                        const float radius=.68f+.057f*std::sin(a*.52f);
                        corona(center,radius,.35f,a*.41f,.061f,9);
                        corona(center,radius*.83f,.56f,-a*.32f,.046f,7);
                        for(int n=0;n<4;++n) {
                            const float phase=a*.41f+1.5708f*n;
                            drawArc(center,center+ArcPoint(radius*std::cos(phase),radius*std::sin(phase),
                                .27f*std::cos(phase*2.f)),phase,.085f);
                        }
                    } else {
                        const auto dir=projectile->velocity.normalized();
                        const bool fork=spellKind==combo::SpellChain || spellKind==combo::SpellJump;
                        const float extent=spellKind==combo::SpellStrike?5.5f:fork?2.9f:1.65f;
                        const float travel=float(projectile->currentTime)*projectile->velocity.length()*.001f;
                        const auto trail=center-dir*(std::min)(travel+.22f,extent);
                        drawArc(trail,center,a,fork?.083f:.10f,5);
                        if(fork || spellKind==combo::SpellStrike) {
                            const auto branch=dir.cross(std::fabs(dir[2])>.95f?ArcPoint(1,0,0):ArcPoint(0,0,1)).normalized();
                            for(float sign:{-1.f,1.f})
                                drawArc((trail+center)*.5f,trail+branch*(.47f*sign),a+sign,.044f,3);
                        }
                    }
                    continue;
                }
                const bool ownSchool = projectile->element == ElementEarth || projectile->element == ElementElectric;
                if (!ownSchool && (spellKind == combo::SpellChain || spellKind == combo::SpellJump)) {
                    innerColor = water ? plasma::Vector<4, float>(0.85f, 1.0f, 1.0f, 1.0f)
                                       : plasma::Vector<4, float>(1.0f, 0.9f, 1.0f, 1.0f);
                    middleColor = water ? plasma::Vector<4, float>(0.35f, 0.85f, 1.0f, 1.0f)
                                        : plasma::Vector<4, float>(0.72f, 0.45f, 1.0f, 1.0f);
                    outerColor = water ? plasma::Vector<4, float>(0.2f, 0.55f, 1.0f, 1.0f)
                                       : plasma::Vector<4, float>(0.45f, 0.25f, 0.95f, 1.0f);
                } else if (!ownSchool && (spellKind == combo::SpellOrb || spellKind == combo::SpellEruption ||
                                          spellKind == combo::SpellBurst)) {
                    innerColor = water ? plasma::Vector<4, float>(0.75f, 0.95f, 1.0f, 1.0f)
                                       : plasma::Vector<4, float>(1.0f, 0.92f, 0.55f, 1.0f);
                }
            }
            foe::bolt::tint(material,innerColor,middleColor,outerColor);
            drawImpact(projectile->position - plasma::Vector<3, Fixed>(along * 0.5f), along,
                       plasma::Vector<3, float>(0.0f, 0.0f, 0.0f), innerColor, middleColor, outerColor,
                       projectile->currentTime, view, m_projectionMatrix, 0.1f, projectile->visualSize * 5.0f, 0.75f,
                       20, false);
            continue;
        }
        default:
            continue;
        }
        if (!sprite)
            continue;
        // Magic glows; the others take the light of their block.
        float light = 1.0f;
        if (projectile->projectileType != ProjectileMagic)
            light = m_world.cubeLight((int)projectile->position[0], (int)projectile->position[1],
                                      (int)projectile->position[2], 0, 0) /
                    255.0f;
        m_shader->setMaterialColor(tint * plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, light));
        plasma::Matrix<float> projectileModel;
        projectileModel.identity();
        projectileModel.translate(plasma::Vector<3, float>(
            projectile->position + plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, Fixed(0))));
        // The boomerang spins flat, type 4 rolls across its flight, and the others turn their +Y axis onto
        // the direction they fly.
        if (projectile->projectileType == ProjectileBoomerang) {
            float tilt = projectile->currentTime * 0.5f;
            if (tilt > 90.0f)
                tilt = 90.0f;
            projectileModel.rotateY(tilt);
            projectileModel.rotateX(-projectile->currentTime * 1.5f);
        } else if (projectile->projectileType == ProjectileRock) {
            projectileModel.rotate(projectile->currentTime * 0.5f,
                                   projectile->velocity.cross(plasma::Vector<3, float>(0.0f, 0.0f, 1.0f)));
        } else if (projectile->velocity.squaredLength() > 0.0f) {
            projectileModel.rotateTowards(plasma::Vector<3, float>(0.0f, 1.0f, 0.0f),
                                          projectile->velocity.normalized());
        }
        // Lengthen the native iron-tipped shaft along its direction of flight.
        if (journey::thrownSpear(*projectile)) projectileModel.scale(.91f,.91f,.91f);
        projectileModel.scale(projectile->visualSize / 14.0f, projectile->visualSize / 14.0f,
                              projectile->visualSize / 14.0f);
        projectileModel.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, sprite->sizeZ() * -0.5f);
        m_shader->setMatrices(projectileModel, view, m_projectionMatrix);
        sprite->draw();
    }

    if(m_cubeSprite && !fx::g_fists.empty()) {
        const auto now=fx::spikeClock();
        for(size_t n=0;n<fx::g_fists.size();) {
            const auto &f=fx::g_fists[n];
            const int age=int(now-f.born);
            if(age>f.fall+200) {
                fx::g_fists[n]=fx::g_fists.back();
                fx::g_fists.pop_back();
                continue;
            }
            ++n;
            const float t=std::clamp(float(age)/(std::max)(1,f.fall),0.f,1.f);
            const float size=3.45f*std::clamp(1.f-(age-f.fall)*.005f,0.f,1.f);
            plasma::Matrix<float> body;
            body.identity();
            body.translate(spellcraft::Frame::draw(f.base,m_drawOriginX,m_drawOriginY));
            body.translate(0,0,f.height*(1.f-t*t));
            body.rotateZ(52.f*(1.f-t));
            body.scale(size,size,size);
            drawStone(body,fieldstone::fist(),.85f);
        }
    }
    // Stone spikes left by earth spikes (NovaFx.inl): a tapering stack of rock driven up out of the ground.
    if (m_cubeSprite && !fx::g_spikes.empty()) {
        const long long now = fx::spikeClock();
        for (size_t n = 0; n < fx::g_spikes.size();) {
            const fx::Spike &spike = fx::g_spikes[n];
            const float age = float(now - spike.born);
            if (age > spike.life) { fx::g_spikes[n] = fx::g_spikes.back(); fx::g_spikes.pop_back(); continue; }
            ++n;
            if(age<0.f || !isSphereVisible(spike.base,4.f,entityFadeEnd))continue;
            // Up in a tenth of a second with a small overshoot, standing, then sinking back.
            float out = age < 110.0f ? age / 110.0f * 1.08f : age < 190.0f ? 1.08f - 0.08f * (age - 110.0f) / 80.0f : 1.0f;
            const float sink=(std::min)(400.f,.34f*spike.life);
            if (age > spike.life-sink) out = (spike.life-age)/sink;
            const float H = spike.height;
            const float lightHere = (std::max)(0.35f, m_world.cubeLight((int)spike.base[0], (int)spike.base[1],
                                                                       (int)spike.base[2], 0, 0) / 255.0f);
            const auto anchor=spellcraft::Frame::draw(spike.base,m_drawOriginX,m_drawOriginY);
            plasma::Matrix<float> body;
            body.identity();
            body.translate(anchor);
            body.translate(0.f,0.f,(out-1.f)*H-.02f);
            body.rotateZ(spike.turn);
            body.rotateY(spike.lean);
            body.scale(spike.width,spike.width,H);
            auto face=fieldstone::crag();
            face.red=face.red*.66f+spike.tone[0]*.34f;
            face.green=face.green*.66f+spike.tone[1]*.34f;
            face.blue=face.blue*.66f+spike.tone[2]*.34f;
            drawStone(body,face,lightHere);
        }
        m_shader->setMaterialColor(tint);
    }
    NOVA_SPAN_END(ProjectileDraw);
    NOVA_SPAN(Shadows);
    // Draws cloud spots and round creature shadows through the fixed-function pipeline, placing a textured quad on the first solid block below each column.
    m_shader->setMaterialColor(tint);
    m_device->SetPixelShader(0);
    m_device->SetVertexShader(0);
    if(skyCut) m_shader->skyCutFixed();   // 2.2.12: the sky line in draw space for these passes
    m_device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    m_device->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    m_device->SetTransform(D3DTS_PROJECTION, (const D3DMATRIX *)&m_projectionMatrix);
    m_device->SetTransform(D3DTS_VIEW, (const D3DMATRIX *)&view);
    m_device->SetTexture(0, m_shadowTexture);
    m_device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_BORDER);
    m_device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_BORDER);
    for (std::list<BulletPacket>::iterator projectile = m_world.m_projectiles.begin();
         projectile != m_world.m_projectiles.end(); ++projectile) {
        if (projectile->projectileType != ProjectileCloud ||
            !isSphereVisible(projectile->position, projectile->sizeInBlocks, entityFadeEnd))
            continue;
        plasma::Vector<3, int> center(projectile->position);
        float size = projectile->sizeInBlocks;
        float step = 1.0f / (size * 2.0f);
        int pulse = (int)(cos(projectile->currentTime * 0.01f) * -50.0f);
        D3DCOLOR markColor = D3DCOLOR_ARGB(255, 0, 150 - pulse, 255);
        if (projectile->element == ElementFire)
            markColor = D3DCOLOR_ARGB(255, 255, 50 - pulse, 0);
        if(foe::bolt::colored(projectile->unused38)) {
            const auto color=foe::bolt::rgb(projectile->unused38)*float(210-pulse/2);
            markColor=D3DCOLOR_ARGB(255,int(color[0]),int(color[1]),int(color[2]));
        }
        int extent = (int)(size + 1.0f);
        for (int x = -extent; x <= extent; x++) {
            for (int y = -extent; y <= extent; y++) {
                int z = center[2];
                int depth = 0;
                bool found = true;
                while (!m_world.getBlock(center[0] + x, center[1] + y, z, 0).isSolid()) {
                    depth++;
                    z--;
                    if (depth > GroundSearchDepth) {
                        found = false;
                        break;
                    }
                }
                if (!found)
                    continue;
                z++;
                float u = ((float)x + size - (float)(projectile->position[0] - center[0])) * step;
                float v = ((float)y + size - (float)(projectile->position[1] - center[1])) * step;
                SunVertex quad[4] = {
                    {plasma::Vector<3, float>((float)x, (float)y, (float)z), markColor, plasma::Vector<2, float>(u, v)},
                    {plasma::Vector<3, float>((float)(x + 1), (float)y, (float)z), markColor,
                     plasma::Vector<2, float>(u + step, v)},
                    {plasma::Vector<3, float>((float)(x + 1), (float)(y + 1), (float)z), markColor,
                     plasma::Vector<2, float>(u + step, v + step)},
                    {plasma::Vector<3, float>((float)x, (float)(y + 1), (float)z), markColor,
                     plasma::Vector<2, float>(u, v + step)},
                };
                plasma::Matrix<float> markModel;
                markModel.identity();
                markModel.translate((float)(Fixed(center[0]) + m_drawOriginX),
                                    (float)(Fixed(center[1]) + m_drawOriginY), 0.01f);
                m_device->SetTransform(D3DTS_WORLD, (const D3DMATRIX *)&markModel);
                m_device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(SunVertex));
            }
        }
    }
    if (!m_startScreen->isVisible() && !m_characterListScreen->isVisible() && !m_worldListScreen->isVisible() &&
        !m_connectScreen->isVisible()) {
        // Patch 715: the round shadow's strength rides in the quad's colour (shadows::roundShadow below).
        const D3DTEXTURESTAGESTATETYPE roundStates[] = {D3DTSS_ALPHAOP, D3DTSS_ALPHAARG1, D3DTSS_ALPHAARG2};
        const DWORD roundBlend[] = {D3DTOP_MODULATE, D3DTA_TEXTURE, D3DTA_DIFFUSE};
        DWORD roundKept[3]{};
        for (int i = 0; i < 3; ++i) {
            m_device->GetTextureStageState(0, roundStates[i], &roundKept[i]);
            m_device->SetTextureStageState(0, roundStates[i], roundBlend[i]);
        }
        for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin();
             it != m_world.m_creatures.end(); ++it) {
            Creature *creature = it->second;
            if (!creature || !(creature->m_entityData.hp > 0.0f) ||
                !isSphereVisible(creature->m_drawnPosition, creature->m_entityData.appearance.size[2],
                                 creatureRange * 0.5f))
                continue;
            if ((m_drawPlayerOnly && creature != m_player) || (photograph && creature==m_player))
                continue;
            // 2.2.16: inside the sun map's square the creature casts a real shadow (NovaShadows.inl);
            // Alpha's blob stays for the creatures beyond it, by night with no moon, and underground.
            // Patch 715 (the player: "shadows don't stack"): and for a creature standing in something else's shade,
            // where its cast shadow has nothing left to darken (shadows::roundShadow).
            float round = 1.f;
            if (shadowCast.sun && m_player &&
                plasma::Vector<3, float>(creature->m_drawnPosition - m_player->m_entityData.position).squaredLength() <
                    48.0f * 48.0f) {
                round = shadows::roundShadow(m_world, *creature, float(m_frameMilliseconds));
                if (round < .03f)
                    continue;
            }
            const D3DCOLOR roundInk = D3DCOLOR_ARGB(int(255.f * (std::min)(1.f, round)), 0, 0, 0);
            plasma::Matrix<float> turn;
            turn.identity();
            turn.rotateZ(creature->m_entityData.rotation[2]);
            plasma::Vector<3, float> offset = turn.transformDirection(creature->m_animationState.m_creatureOffset);
            plasma::Vector<3, int> center(creature->m_drawnPosition + plasma::Vector<3, Fixed>(offset));
            for (int x = -2; x <= 2; x++) {
                for (int y = -2; y <= 2; y++) {
                    int z = center[2];
                    int depth = 0;
                    bool found = true;
                    while (!m_world.getBlock(center[0] + x, center[1] + y, z, 0).isSolid()) {
                        depth++;
                        z--;
                        if (depth > GroundSearchDepth) {
                            found = false;
                            break;
                        }
                    }
                    if (!found)
                        continue;
                    z++;
                    float u = ((float)x + 1.5f - (float)(creature->m_drawnPosition[0] + offset[0] - center[0])) *
                              (1.0f / 3.0f);
                    float v = ((float)y + 1.5f - (float)(creature->m_drawnPosition[1] + offset[1] - center[1])) *
                              (1.0f / 3.0f);
                    SunVertex quad[4] = {
                        {plasma::Vector<3, float>((float)x, (float)y, (float)z), roundInk,
                         plasma::Vector<2, float>(u, v)},
                        {plasma::Vector<3, float>((float)(x + 1), (float)y, (float)z), roundInk,
                         plasma::Vector<2, float>(u + 1.0f / 3.0f, v)},
                        {plasma::Vector<3, float>((float)(x + 1), (float)(y + 1), (float)z), roundInk,
                         plasma::Vector<2, float>(u + 1.0f / 3.0f, v + 1.0f / 3.0f)},
                        {plasma::Vector<3, float>((float)x, (float)(y + 1), (float)z), roundInk,
                         plasma::Vector<2, float>(u, v + 1.0f / 3.0f)},
                    };
                    plasma::Matrix<float> shadowModel;
                    shadowModel.identity();
                    shadowModel.translate((float)(Fixed(center[0]) + m_drawOriginX),
                                          (float)(Fixed(center[1]) + m_drawOriginY), 0.02f);
                    m_device->SetTransform(D3DTS_WORLD, (const D3DMATRIX *)&shadowModel);
                    m_device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(SunVertex));
                }
            }
        }
        for (int i = 0; i < 3; ++i)
            m_device->SetTextureStageState(0, roundStates[i], roundKept[i]);
    }

    NOVA_SPAN_END(Shadows);
    NOVA_SPAN(WeaponTrails);
    // The weapon trails of the creatures attacking in melee: a strip between two of the animation's
    // trail point rows, brightest in the middle of its length.
    m_device->SetTexture(0, 0);
    m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    m_device->SetRenderState(D3DRS_LIGHTING, FALSE);
    m_device->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    // 2.2.15 (the player: "looking down at the stairs before going down is still bright blue until I start
    // walking down"; "it's not a foggy dark thing at all"): the tower stair's shaft darkens with depth
    // like a fog of shadow. Over the stair's lane (GrandStair.inl), every two blocks below the camera's
    // eye a thin black veil (4% near the grade to 13% at the Landing, depth-tested, not written) lies across the lane where the treads
    // are below it, so each tread is seen through as many veils as it is deeper than the eye: about 45%
    // dark 20 blocks down, 97% at the Landing. An opaque black sheet half a block under the Landing's
    // floor (lane and clearing) stands in for any chunk not meshed yet, so the bottom is darkness,
    // never the sky behind it. Seen from the stair, the veils only lie below the eye, so looking back
    // up the stair is unchanged, and they thin out to nothing as the traveler reaches the Landing.
    if(viewerZone && viewerZone->m_cavernLandscape && viewerZone->m_depthTownX>=0 && viewerZone->m_depthPlan.count>0 &&
       !m_mapOpen && !m_drawPlayerOnly) {
        namespace S=caverns::grand_stair;
        const int tx=viewerZone->m_depthTownX,ty=viewerZone->m_depthTownY,G=viewerZone->m_depthGrade;
        const bool north=mine_country::northernTown(ty);
        const float camX=float(m_cameraPosition[0]-Fixed(tx)),camY=float(m_cameraPosition[1]-Fixed(ty));
        const float camZ=float(m_cameraPosition[2].raw)/65536.f;
        const float along=north?camY:-camY;   // the camera's v
        const int bed=G-caverns::landToe;
        if(std::fabs(camX)<=40.f && along>=float(S::Head-30) && along<=float(S::Foot+S::Reach) &&
           camZ<float(G+48) && camZ>float(bed)+2.5f) {
            plasma::Matrix<float> veilModel;
            veilModel.identity();
            veilModel.translate((float)(Fixed(tx)+m_drawOriginX),(float)(Fixed(ty)+m_drawOriginY),0.0f);
            m_device->SetTransform(D3DTS_VIEW,(const D3DMATRIX *)&view);
            m_device->SetTransform(D3DTS_WORLD,(const D3DMATRIX *)&veilModel);
            m_device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
            // A lane rectangle across |a| <= half, rows v0..v1 (v toward the land), at height z.
            auto sheet=[&](float half,int v0,int v1,float z,D3DCOLOR color) {
                const float y0=north?float(v0):float(-v1-1),y1=north?float(v1+1):float(-v0);
                StarVertex quad[4]={{plasma::Vector<3,float>(-half,y0,z),color},{plasma::Vector<3,float>(half+1.f,y0,z),color},
                                    {plasma::Vector<3,float>(half+1.f,y1,z),color},{plasma::Vector<3,float>(-half,y1,z),color}};
                m_device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,2,quad,sizeof(StarVertex));
            };
            const int eyeDepth=(std::max)(1,int(std::ceil(float(G)-camZ))+2);   // the first veil, under the eye
            for(int d=eyeDepth;d<caverns::landToe;d+=2) {
                int v0=S::Head;
                while(v0<S::Foot && S::depth(v0)<d)++v0;      // the rows whose treads lie below this veil
                // The first veils under the eye come in gently, so no edge shows where they begin.
                // Thin near the grade and denser with depth, so the first treads keep their light.
                const float ramp=(std::min)(1.f,float(d-eyeDepth+2)/10.f);
                const float shade=10.f+24.f*(std::min)(1.f,float(d)/48.f);
                sheet(float(S::Half+1),v0,S::Foot,float(G-d)+.5f,D3DCOLOR_ARGB(int(shade*ramp),0,0,0));
            }
            if(camZ>float(bed)+12.f) {
                sheet(float(S::Half+1),S::Head,S::Foot,float(bed)+.5f,D3DCOLOR_ARGB(255,0,0,0));
                sheet(float(S::Spread),S::Foot+1,S::Foot+S::Reach,float(bed)+.5f,D3DCOLOR_ARGB(255,0,0,0));
            }
        }
        // 2.2.16 (the player: "I can see the blue light on the stairs if I look up from the bottom"): looking
        // back up the cut, the sky (and, at the Landing, the cavern air's palette in the sky's place)
        // showed through the opening at the grade. A dark cover now lies across the cut's mouth at the
        // grade, seen from below: clear while the eye is within 4 blocks of the grade, 92% dark 20 blocks
        // down and deeper. The treads between the eye and the mouth stay in front of it.
        if(std::fabs(camX)<=40.f && along>=float(S::Head-30) && along<=float(S::Foot+S::Reach) &&
           camZ<float(G-4) && camZ>float(bed)-8.f) {
            plasma::Matrix<float> coverModel;
            coverModel.identity();
            coverModel.translate((float)(Fixed(tx)+m_drawOriginX),(float)(Fixed(ty)+m_drawOriginY),0.0f);
            m_device->SetTransform(D3DTS_VIEW,(const D3DMATRIX *)&view);
            m_device->SetTransform(D3DTS_WORLD,(const D3DMATRIX *)&coverModel);
            m_device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
            const float shade=(std::min)(1.f,(float(G-4)-camZ)/16.f);
            const int a=int(235.f*shade*shade*(3.f-2.f*shade));
            const float half=float(S::Half+3);
            const int v0=S::Head-3,v1=S::Foot+2;
            const float z=float(G)+.5f;
            const float y0=north?float(v0):float(-v1-1),y1=north?float(v1+1):float(-v0);
            const D3DCOLOR color=D3DCOLOR_ARGB(a,2,2,4);
            StarVertex quad[4]={{plasma::Vector<3,float>(-half,y0,z),color},{plasma::Vector<3,float>(half+1.f,y0,z),color},
                                {plasma::Vector<3,float>(half+1.f,y1,z),color},{plasma::Vector<3,float>(-half,y1,z),color}};
            if(a>0) m_device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,2,quad,sizeof(StarVertex));
        }
        // Patch 712 (the player: "You didn't do the dark shadow lower upper thing like you did on the main staircase going
        // down into the first floor for going down to the other floors"): the same veils lie over each linked
        // floor's own stair, from the turning hall half a floor up (GrandStair.inl link_stair) down to that floor's
        // Landing, with the black sheet under the Landing for chunks not meshed yet. Half as many treads, so each
        // veil is a little denser: about 95% dark at the foot, seen from the turning hall.
        for(int f=1;f<viewerZone->m_depthPlan.count;++f) {
            const auto frame=town_depths::floorFrame(*viewerZone,f);
            if(!frame.linked)break;
            namespace K=caverns::link_stair;
            const int Gf=G-f*caverns::landPitch,bedF=Gf-caverns::landToe;
            const float alongF=frame.north?camY-float(frame.origin):float(frame.origin)-camY;
            if(std::fabs(camX)>40.f || alongF<float(K::TurnFar-12) || alongF>float(S::Foot+S::Reach) ||
               camZ>=float(Gf-K::LegLevel+16) || camZ<=float(bedF)+2.5f)continue;
            plasma::Matrix<float> veilModel;
            veilModel.identity();
            veilModel.translate((float)(Fixed(tx)+m_drawOriginX),(float)(Fixed(ty+frame.origin)+m_drawOriginY),0.0f);
            m_device->SetTransform(D3DTS_VIEW,(const D3DMATRIX *)&view);
            m_device->SetTransform(D3DTS_WORLD,(const D3DMATRIX *)&veilModel);
            m_device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
            auto sheet=[&](float half,int v0,int v1,float z,D3DCOLOR color) {
                const float y0=frame.north?float(v0):float(-v1-1),y1=frame.north?float(v1+1):float(-v0);
                StarVertex quad[4]={{plasma::Vector<3,float>(-half,y0,z),color},{plasma::Vector<3,float>(half+1.f,y0,z),color},
                                    {plasma::Vector<3,float>(half+1.f,y1,z),color},{plasma::Vector<3,float>(-half,y1,z),color}};
                m_device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,2,quad,sizeof(StarVertex));
            };
            const int eyeDepth=(std::max)(K::LegLevel+1,int(std::ceil(float(Gf)-camZ))+2);
            for(int d=eyeDepth;d<caverns::landToe;d+=2) {
                int v0=K::LegStart;
                while(v0<S::Foot && S::depth(v0)<d)++v0;
                const float ramp=(std::min)(1.f,float(d-eyeDepth+2)/10.f);
                const float shade=14.f+30.f*(std::min)(1.f,float(d-K::LegLevel)/24.f);
                sheet(float(S::Half+1),v0,S::Foot,float(Gf-d)+.5f,D3DCOLOR_ARGB(int(shade*ramp),0,0,0));
            }
            if(camZ>float(bedF)+12.f) {
                sheet(float(S::Half+1),K::LegStart,S::Foot,float(bedF)+.5f,D3DCOLOR_ARGB(255,0,0,0));
                sheet(float(S::Spread),S::Foot+1,S::Foot+S::Reach,float(bedF)+.5f,D3DCOLOR_ARGB(255,0,0,0));
            }
        }
    }
    for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin(); it != m_world.m_creatures.end();
         ++it) {
        Creature *creature = it->second;
        if (!creature || !(creature->m_entityData.hp > 0.0f) ||
            !isSphereVisible(creature->m_drawnPosition, creature->m_entityData.appearance.size[1], creatureRange) ||
            creature->isAttackingFromRange() || creature->m_entityData.timeSinceAbility > creature->attackDuration())
            continue;
        plasma::Matrix<float> trailModel;
        trailModel.identity();
        m_device->SetTransform(D3DTS_VIEW, (const D3DMATRIX *)&view);
        m_device->SetTransform(D3DTS_WORLD, (const D3DMATRIX *)&trailModel);
        StarVertex strip[32];
        plasma::Vector<3, float> shift((float)(-creature->m_drawnPosition[0] - m_drawOriginX),
                                       (float)(-creature->m_drawnPosition[1] - m_drawOriginY), 0.0f);
        // The colours by the combo (both replaced by white afterwards).
        float glow = creature->m_entityData.hitCombo * 0.1f;
        if (glow > 1.0f)
            glow = 1.0f;
        float rest = 1.0f - glow;
        plasma::Vector<3, unsigned char> innerColor(glow * plasma::Vector<3, float>(200.0f, 100.0f, 255.0f) +
                                                    rest * plasma::Vector<3, float>(100.0f, 255.0f, 255.0f));
        plasma::Vector<3, unsigned char> outerColor(glow * plasma::Vector<3, float>(255.0f, 50.0f, 100.0f) +
                                                    rest * plasma::Vector<3, float>(255.0f, 255.0f, 255.0f));
        outerColor = plasma::Vector<3, unsigned char>(plasma::Vector<3, float>(255.0f, 255.0f, 255.0f));
        innerColor = plasma::Vector<3, unsigned char>(plasma::Vector<3, float>(255.0f, 255.0f, 255.0f));
        Creature::AnimationState &animation = creature->m_animationState;
        // Trails store local X/Y but absolute height. Unposed or stale samples
        // (often Z=0) otherwise stretch a white ribbon straight down from a new arrival.
        const float trailReach=std::max(8.f,4.f*float(creature->m_entityData.appearance.size[2]));
        auto validTrail=[&](int first) {
            const float z=float(creature->m_drawnPosition[2]);
            for(int row=first;row<first+2;++row)for(const auto &v:animation.m_trails[row]) {
                const float dz=v[2]-z;
                const float r2=v[0]*v[0]+v[1]*v[1]+dz*dz;
                if(!(r2<=trailReach*trailReach))return false;
            }
            return true;
        };
        for (int i = 0; i < 16; i++) {
            float along = 1.0f - i / 15.0f;
            float middle = (along - 0.5f) * 2.0f;
            float alpha = (1.0f - middle * middle) * (1.0f - middle * middle);
            strip[i * 2].position = animation.m_trails[1][i] - shift;
            strip[i * 2].color = D3DCOLOR_ARGB((int)(alpha * 50.0f), innerColor[0], innerColor[1], innerColor[2]);
            strip[i * 2 + 1].position = animation.m_trails[0][i] - shift;
            strip[i * 2 + 1].color = D3DCOLOR_ARGB((int)(alpha * 200.0f), outerColor[0], outerColor[1], outerColor[2]);
        }
        if(validTrail(0))m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 30, strip, sizeof(StarVertex));
        // The second weapon's trail.
        if (creature->m_entityData.equipment.weaponLeft.category == ItemCategoryWeapon && validTrail(2)) {
            for (int i = 0; i < 16; i++) {
                float along = 1.0f - i / 15.0f;
                float middle = (along - 0.5f) * 2.0f;
                float alpha = (1.0f - middle * middle) * (1.0f - middle * middle);
                strip[i * 2].position = animation.m_trails[3][i] - shift;
                strip[i * 2].color = D3DCOLOR_ARGB((int)(alpha * 50.0f), innerColor[0], innerColor[1], innerColor[2]);
                strip[i * 2 + 1].position = animation.m_trails[2][i] - shift;
                strip[i * 2 + 1].color =
                    D3DCOLOR_ARGB((int)(alpha * 255.0f), outerColor[0], outerColor[1], outerColor[2]);
            }
            m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 30, strip, sizeof(StarVertex));
        }
    }

    NOVA_SPAN_END(WeaponTrails);
    // The water faces of the chunks, farthest first.
    NOVA_SPAN(WaterDraw);
    m_shader->setAlpha(1.0f);
    m_shader->applyWater();
    m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
    m_device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    m_shader->setMaterialColor(tint);
    bool visibleWater=false, plainWater=false;
    for (std::vector<Chunk *>::reverse_iterator it = visibleChunks.rbegin(); it != visibleChunks.rend(); it++) {
        Chunk *chunk = *it;
        EnterCriticalSection(&chunk->lock);
        bool boundWaterLights=false;
        for (std::list<ChunkBuffer *>::iterator buffer = chunk->chunkBuffers.begin();
             buffer != chunk->chunkBuffers.end(); buffer++) {
            if ((*buffer)->solidCount==(*buffer)->vertexCount)
                continue;
            if(!inView(*chunk,*static_cast<const terrain_screen::Mesh *>(*buffer),true))continue;
            visibleWater=true;
            plasma::Matrix<float> waterModel;
            waterModel.identity();
            waterModel.translate((float)(Fixed(chunk->drawPosition[0] << 5) + m_drawOriginX),
                                 (float)(Fixed(chunk->drawPosition[1] << 5) + m_drawOriginY), (float)(*buffer)->baseZ);
            if(!boundWaterLights) {
                const bool unlit=chunk->lightCount==0;
                if(!(unlit && plainWater)) {
                    shadowCast.matchLights(m_device,chunk->lightPositions);
                    m_shader->setPointLights(chunk->lightPositions, chunk->lightColors);
                }
                plainWater=unlit;
                boundWaterLights=true;
            }
            m_shader->setMatrices(waterModel, view, m_projectionMatrix);
            (*buffer)->draw(m_device,true,[]{ ::cube::nova_perf::countDraw(); });
        }
        LeaveCriticalSection(&chunk->lock);
    }
    if(skyCut) m_shader->skyCutFixed();   // 2.2.12: the shore film is fixed-function too
    static const wchar_t *visibilityReport=_wgetenv(L"NOVA_VISIBILITY_REPORT");
    if(visibilityReport && *visibilityReport && walkingView) {
        static std::ofstream log(std::filesystem::path(visibilityReport),std::ios::app);
        if(log)log<<GetTickCount64()<<'\t'<<savedSlices<<'\t'<<savedPlants<<'\t'<<savedItems<<'\t'<<savedObjects<<'\t'<<savedBodies<<'\n';
    }
    if(visibleWater && !underwater && !m_drawPlayerOnly)
        drawShoreSurface(m_device,m_world,m_cameraPosition,m_drawOriginX,m_drawOriginY,
                         view,m_projectionMatrix,fishingRipples,lights,cavernAir?.06f:daylight,mineAir && cavernAir?mineFloor:cavernAir?-2:-1);
    m_device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    m_shader->apply();

    NOVA_SPAN_END(WaterDraw);
    if(!translucentAir.empty()) {
        std::stable_sort(translucentAir.begin(),translucentAir.end(),[](const auto &a,const auto &b){return a.first>b.first;});
        m_device->SetRenderState(D3DRS_ZENABLE,TRUE);
        m_device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
        m_device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
        for(const auto &p:translucentAir)fx::draw(*this,*p.second,view,tint);
        m_device->SetRenderState(D3DRS_CULLMODE,D3DCULL_CW);
        m_device->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
        m_shader->setAlpha(1.f);
        m_shader->setMaterialColor(tint);
    }
    // The plants and objects beyond their fade distance, farthest first.
    NOVA_SPAN(DeferredDraw);
    for (std::vector<DeferredSprite>::iterator it = deferred.begin(); it != deferred.end(); it++) {
        if (it->plant)
            renderPlant(*it->plant, it->distanceSquared, plantFadeEnd, plantFadeStart, it->index, view,
                        m_projectionMatrix, tint);
        if (it->object)
            renderStaticEntity(*it->object, it->distanceSquared, entityFadeEnd * it->reach, entityFadeStart * it->reach, view,
                               m_projectionMatrix, tint);
    }

    // The creatures in stealth: their depth first, then translucent by how hidden they are.
    for (std::list<Creature *>::iterator it = stealthyCreatures.begin(); it != stealthyCreatures.end(); ++it) {
        Creature *creature = *it;
        Creature::EntityData &data = creature->m_entityData;
        const float light=creatureSkyLight(*creature);
        bool hideHead = creature == m_player && isCameraAtFocus();
        plasma::Vector<4, float> color(1.0f, 1.0f, 1.0f, light);
        if (data.slowedTime > 0 && !petrify::remaining(*creature))
            color *= plasma::Vector<4, float>(0.5f, 0.5f, 1.5f, 1.0f);
        for (std::list<Creature::Buff>::iterator buff = creature->m_buffs.begin(); buff != creature->m_buffs.end();
             ++buff) {
            if (buff->type == BuffBulwark)
                color *= plasma::Vector<4, float>(1.0f, 0.5f, 0.5f, 1.0f);
        }
        plasma::Vector<4, float> drawColor = color * tint;
        if (data.appearance.appearanceFlags & (1 << AppearanceFlagTinted))
            drawColor *= 0.5f * (plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f) + creature->color());
        m_shader->setWhite(screenSafeWhite((std::max)(releaseCue(*creature,m_world),keeperFlash(*creature,m_cameraPosition)),*creature,m_cameraPosition));
        creatureRim(m_device,creature,m_player,daylight,m_world.m_livingGeography && !m_drawPlayerOnly);
        if (creature->m_stealth > 0.0f || creature->m_drawFade < .995f) {
            StoneSurface stone(m_device,*creature,m_drawOriginX,m_drawOriginY);
            m_device->SetRenderState(D3DRS_COLORWRITEENABLE, 0);
            if(!drawWaysideMaw(m_world,*creature,m_shader,m_cubeSprite,view,m_projectionMatrix,m_drawOriginX,m_drawOriginY,drawColor) &&
               !drawRidgeDragon(*this,*creature,view,drawColor,hideHead))
                creature->m_animationState.addSprites(m_shader, view, m_projectionMatrix, &m_world.m_spriteManager,
                                                  m_frameMilliseconds, drawColor, m_drawOriginX, m_drawOriginY,
                                                  hideHead, m_world.creatureByID(creature->m_companionId));
            // 2.2.18: the pack, compass, belt and hip item in the depth pass too, so the translucent
            // body and its gear hide each other like one figure.
            if (NOVA_ON(TravelWear)) {
                m_shader->setMaterialColor(drawColor);
                travel::wear(*this,*creature,creature->m_animationState,view,hideHead);
            }
            m_device->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN |
                                                                 D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA);
            m_shader->setAlpha((std::min)(1.0f - creature->m_stealth * 0.75f, creature->m_drawFade));
            {
                BodyVoxelPose::Capture capture(m_drawPlayerOnly?nullptr:&creature->m_animationState.m_bodyVoxels,
                                               m_drawOriginX,m_drawOriginY,drawColor);
                if(!drawWaysideMaw(m_world,*creature,m_shader,m_cubeSprite,view,m_projectionMatrix,m_drawOriginX,m_drawOriginY,drawColor) &&
                   legends::kind(*creature)!=legends::Serpent && !drawRidgeDragon(*this,*creature,view,drawColor,hideHead))
                    creature->m_animationState.addSprites(m_shader,view,m_projectionMatrix,&m_world.m_spriteManager,0,
                        drawColor,m_drawOriginX,m_drawOriginY,hideHead,m_world.creatureByID(creature->m_companionId));
            }
            // 2.2.18: the travel things fade with the body (the alpha set above).
            if (NOVA_ON(TravelWear)) {
                NOVA_SCOPE(TravelWear);
                BodyVoxelPose::Capture capture(m_drawPlayerOnly?nullptr:&creature->m_animationState.m_bodyVoxels,
                                               m_drawOriginX,m_drawOriginY,drawColor);
                m_shader->setMaterialColor(drawColor);
                travel::wear(*this,*creature,creature->m_animationState,view,hideHead);
            }
            if(!m_drawPlayerOnly && data.hp>0.f) {
                for(const auto *pose:{&creature->m_bindHold,&creature->m_bindCast})if(pose->duration)
                    school_draw::draw(m_world,*creature,*pose,m_cubeSprite,m_shader,view,m_projectionMatrix,m_drawOriginX,m_drawOriginY,drawColor);
            }
            if(creature->m_journey.wardViewMs && !m_drawPlayerOnly)
                drawLastWard(*creature,m_cubeSprite,m_shader,view,m_projectionMatrix,m_drawOriginX,m_drawOriginY,drawColor);
            if(creature->m_journey.hookViewMs && !m_drawPlayerOnly)
                drawCliffHook(*creature,m_world.m_spriteManager,m_cubeSprite,m_shader,view,m_projectionMatrix,
                              m_drawOriginX,m_drawOriginY,drawColor);
            if(angling::showingTackle(*creature)) {
                const auto &cue=creature->m_rodCue;
                const plasma::Vector<3,Fixed> origin(m_drawOriginX,m_drawOriginY,Fixed(0));
                const angling::RodVector attachment=(cue.flags&angling::ShowingNet)?
                    angling::RodVector(creature->m_drawnPosition+origin)+angling::RodVector(0,0,.4f):creature->m_rodWrist;
                drawFishingTackle(m_shader,m_cubeSprite,view,m_projectionMatrix,cue,attachment,
                               angling::RodVector(drawnLure(*creature)+origin),drawColor,creature->m_drawnRotation[2]);
            }
            m_shader->setAlpha(1.0f);
        }
    }
    m_shader->setWhite(0.0f);
    creatureRim(m_device,nullptr,nullptr,0.f,false);
    m_shader->apply();
    m_shader->setAlpha(1.0f);
    m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));

    m_shader->setMoonBounce({0,0,0,0});
    m_shader->setLampResponse({0,0,0,0});
    shadows::off(m_device);   // 2.2.16: the bloom, the interface and its models cast nothing
    rope_sway::off(m_device); // 2.2.17b: and nothing of theirs sways
    if(skyCut) m_shader->setSkyCut(nullptr);   // 2.2.12: the interface, minimap and models draw whole
    if(backdrop[0]>0.f) {
        const float opaque[4]={};
        m_device->SetPixelShaderConstantF(14,opaque,1);
    }
    NOVA_SPAN_END(DeferredDraw);
    // 2.2.9: the bloom, light shafts and grade over the finished world, before the minimap, ring
    // menu and interface (NovaBloom.inl). Not over the white character-creation backdrop.
    if (m_options.bloom && !m_drawPlayerOnly && NOVA_ON(Bloom)) {
        NOVA_SCOPE(Bloom);
        bloom::Frame frame;
        frame.daylight=daylight; frame.cavern=cavernAir; frame.underwater=underwater;
        frame.cloudBank=cloudBank; frame.drizzle=drizzle;
        frame.fogColor=fogColor; frame.backLight=backLight;
        frame.sunView=sun; frame.skyProjection=&skyProjection;
        const plasma::Matrix<float> worldClip=m_projectionMatrix*m_viewMatrix;
        frame.worldClip=&worldClip; frame.lights=&lights;
        frame.drawOrigin=plasma::Vector<3,Fixed>(m_drawOriginX,m_drawOriginY,Fixed(0));
        frame.frameMilliseconds=float(m_frameMilliseconds);
        // 2.2.16: High effects give the sun's and the lamps' rays (god rays) a third more strength.
        frame.shaftGain=m_options.particles>=3?1.35f:1.f;
        // 2.2.12: a floor under its own sky blooms as open air of its own day, its shafts from its body.
        float floorSun[3]={};
        const plasma::Vector<3,float> floorBody=skyView*(100.f*floorSky.body);
        if(floorSky.active) {
            frame.cavern=false; frame.daylight=floorSky.day; frame.cloudBank=0.f; frame.drizzle=0.f;
            frame.sunView=floorBody; frame.sunShaft=floor_sky::shaft(floorSky,floorSun); frame.sunTint=floorSun;
        }
        frame.edgeGrey=ui_feel::edgeGrey(); // 2.2.39: low life greys the screen's edges
        bloom::apply(m_device,frame);
    }
    // 2.2.19 (RENDER C): the frame's light state, for NOVA_FLASH_TRACE (FlashTrace.h) and the hang note.
    {
        auto &s=flash_trace::state();
        s.ms=float(m_frameMilliseconds);
        for(int k=0;k<3;++k) {
            s.front[k]=frontLight[k]; s.back[k]=backLight[k]; s.ambient[k]=terrainAmbient[k]; s.fog[k]=fogColor[k];
            s.sky0[k]=skyColor0[k]; s.sky1[k]=skyColor1[k]; s.sky2[k]=skyColor2[k]; s.tint[k]=tint[k];
        }
        s.tint[3]=tint[3];
        s.daylight=daylight; s.buried=buried; s.sight=worldSight; s.balance=dayBalance;
        s.fogReciprocal=m_shader->fogReciprocal();
        s.cavern=cavernAir; s.placeKnown=placeKnown; s.underwater=underwater; s.map=m_mapOpen;
        s.bloom=m_options.bloom && !m_drawPlayerOnly && NOVA_ON(Bloom);
        s.bloomDark=bloom::g_dark; s.bloomSettle=bloom::g_settle;
        s.sunShadow=shadows::sunStrength(); s.pointShadow=shadows::pointStrength(); s.shadowDraws=shadows::drawnSlices();
        s.lights=int(lights.size()); s.pulses=int(m_lights.size()); s.particles=int(m_particles.size());
        s.camera[0]=float(m_cameraPosition[0]); s.camera[1]=float(m_cameraPosition[1]); s.camera[2]=float(m_cameraPosition[2]);
    }
    // Crossing the threshold and settling at a destination must keep
    // running when the ordinary HUD is hidden, including camera surveys.
    if(m_gameScreen->isVisible() && !m_drawPlayerOnly && (photograph || !m_engine->root()->isVisible())) {
        m_device->Clear(0,0,D3DCLEAR_ZBUFFER,0xffffffff,1.f,0);
        waystones::draw(*this);
    }
    if(photograph) {
        m_minimapNode->destroyChildren();
        m_device->EndScene();
        if(nova::active(nova::FrameComplete))
            nova::fire(nova::FrameComplete,0,{&m_world,m_player,nullptr,this},{{"device",m_device}});
        m_world.leaveRegions();
        return;
    }
    // The interface: the minimap and the ring menu under the game screen's nodes, then the nodes, then
    // the portraits over them.
    m_minimapNode->destroyChildren();
    m_device->Clear(0, 0, D3DCLEAR_ZBUFFER, 0xffffffff, 1.0f, 0);
    if (m_gameScreen->isVisible() && m_engine->root()->isVisible()) {
        if(caveMap)wollay::paintMap(*this,m_mapOpen);
        // Draw both charts behind the HUD. The full cave chart also stays behind its compass.
        int width = m_windowWidth;
        int height = m_windowHeight;
        // Patch 722 (the player: "It's stuck in a box now, you moved the region text, and shrunk the compass"):
        // the minimap, the compass and the region's name stand where Alpha has them again, as before
        // patch 487 boxed them in.
        // Zoom varies the amount of world inside a fixed HUD footprint.
        // Both the cave chart and the living terrain use WorldMap::miniView.
        // Other worlds still select one of Alpha's three zoom levels.
        if (!caveMap && m_world.m_livingGeography) {
            const WorldMap::MiniView mini = WorldMap::miniView(m_mapZoom); // patch 722: follows the big map's zoom again
            m_worldMap.render(m_player->m_entityData.position, width - 240, height - 170, width, height,
                              plasma::Vector<3, float>(-120.0f, 0.0f, -m_cameraRotation[2]), mini.zoom,
                              m_frameMilliseconds, mini.radius, false, mini.reach);
        } else if (!caveMap && 0.35f > m_mapZoom)
            m_worldMap.render(m_player->m_entityData.position, width - 240, height - 170, width, height,
                              plasma::Vector<3, float>(-120.0f, 0.0f, -m_cameraRotation[2]), 0.025f,
                              m_frameMilliseconds, 0, false);
        else if (!caveMap && m_mapZoom >= 2.0f)
            m_worldMap.render(m_player->m_entityData.position, width - 240, height - 170, width, height,
                              plasma::Vector<3, float>(-120.0f, 0.0f, -m_cameraRotation[2]), 1.6f, m_frameMilliseconds,
                              0, false);
        else if (!caveMap)
            m_worldMap.render(m_player->m_entityData.position, width - 240, height - 170, width, height,
                              plasma::Vector<3, float>(-120.0f, 0.0f, -m_cameraRotation[2]), 0.8f, m_frameMilliseconds,
                              1, false);
        m_shader->setLight(
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f), plasma::Vector<4, float>(0.2f, 0.3f, 0.4f, 1.0f),
            plasma::Vector<3, float>(0.5f, 0.4f, -0.6f).normalized(), plasma::Vector<4, float>(0.4f, 0.4f, 0.4f, 1.0f));
        // The ring menu (the usable items, inventory tab and slot each) on a circle around the middle of
        // the window, opening to a radius of 200 and turning to the selected entry.
        std::vector<plasma::Vector<2, int>> usable = collectUsableItems();
        if (m_ringMenuOpen && !usable.empty()) {
            blend(m_ringRadius, 200.0f, m_frameMilliseconds, 0.01f);
            int count = (int)usable.size();
            blend(m_ringRotation, m_ringMenuSelection * -360.0f / count, m_frameMilliseconds, 0.01f);
            m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
            m_shader->apply();
            plasma::Vector<4, float> menuLightPositions[16];
            plasma::Vector<3, float> menuLightColors[16];
            for (int i = 0; i < 16; i++) {
                menuLightPositions[i] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
                menuLightColors[i] = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            }
            m_shader->setPointLights(menuLightPositions, menuLightColors);
            m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
            m_shader->setAlpha(1.0f);
            m_shader->setShininess(0.0f);
            for (int i = 0; i < count; i++) {
                float angle = (float)(i * 6.283185307179586 / count + m_ringRotation * 3.141592653589793 / 180.0 -
                                      1.5707963267948966);
                plasma::Vector<2, float> position(cos(angle) * m_ringRadius + m_windowWidth * 0.5f,
                                                  sin(angle) * m_ringRadius + m_windowHeight * 0.5f);
                ItemStack &stack = m_player->m_inventory.m_inventoryTabs[usable[i][0]][usable[i][1]];
                drawItem(position[0], position[1], m_previewRotation, 0.09f, &stack.item, 0.0f);
            }
        } else {
            m_ringRadius = 0.0f;
        }
        m_device->SetTransform(D3DTS_WORLD, (const D3DMATRIX *)&identity);
    }
    // Nova's interface skin draws inside drawWindow, in place of gui.plx's shapes (NovaSkin.h);
    // this only advances its clock and reads the pointer.
    if (NOVA_ON(UiDress)) { NOVA_SCOPE(UiDress); skin::beginFrame(*this); }
    // 2.2.39: the low-life veil and a rumor's wisp, under every interface layer (NovaUiFeel.inl).
    ui_feel::atmosphere(*this);
    // 2.2.14 (the player: in the guild talk menu "the mouse cursor is drawn behind the pop-up"): the
    // pointer node is one of gui's nodes, drawn inside drawWindow, and Nova's own panels (the guild
    // talk menu and journal, NovaDialogMenu, the cook's give slot, the shipwright's yard, the map
    // and grave pages, the Lua HUD) are drawn after it. It is left out of drawWindow and drawn
    // alone at the very end of the frame, over every layer.
    const bool pointerOnTop = m_cursorNode && m_cursorNode->isVisible();
    if (pointerOnTop) m_cursorNode->setVisible(false);
    {
        NOVA_SCOPE(UiEngine);
        m_engine->drawWindow();
    }
    if (pointerOnTop) m_cursorNode->setVisible(true);
    // The line-tension gauge above the crosshair, only while the local angler has a fish on.
    if (NOVA_ON(FishingHud) && m_gameScreen->isVisible() && m_engine->root()->isVisible() &&
        !isCursorVisible()) {
        NOVA_SCOPE(FishingHud);
        drawFishingGauge(*this);
    }
    if (m_gameScreen->isVisible() && m_engine->root()->isVisible()) {
        m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
        m_shader->apply();
        m_device->Clear(0, 0, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
        // The player's head in the top left corner, swaying.
        plasma::Vector<3, float> sway(cos((float)(m_engine->getCaretClock() * 0.0005)) * 20.0f, 0.0f,
                                      sin((float)(m_engine->getCaretClock() * 0.001)) * 20.0f);
        m_shader->setLight(
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f), plasma::Vector<4, float>(0.2f, 0.3f, 0.4f, 1.0f),
            plasma::Vector<3, float>(0.0f, 0.5f, -1.0f).normalized(), plasma::Vector<4, float>(0.4f, 0.4f, 0.4f, 1.0f));
        plasma::Vector<4, float> portraitLightPositions[16];
        plasma::Vector<3, float> portraitLightColors[16];
        for (int i = 0; i < 16; i++) {
            portraitLightPositions[i] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
            portraitLightColors[i] = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        }
        m_shader->setPointLights(portraitLightPositions, portraitLightColors);
        m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        Creature::Appearance &appearance = m_player->m_entityData.appearance;
        drawSpriteModel(50.0f, 60.0f, plasma::Vector<3, float>(-120.0f, 0.0f, 20.0f) + sway, 0.0035f,
                        m_world.m_spriteManager.sprite(appearance.headModel), 0.0f);
        m_shader->setMaterialColor(plasma::Vector<4, float>(appearance.hairColor[0] / 255.0f,
                                                            appearance.hairColor[1] / 255.0f,
                                                            appearance.hairColor[2] / 255.0f, 1.0f));
        drawSpriteModel(50.0f, 60.0f, plasma::Vector<3, float>(-120.0f, 0.0f, 20.0f) + sway, 0.0035f,
                        m_world.m_spriteManager.sprite(appearance.hairModel), 0.0f);
        // The companion's head (or its body) below it.
        Creature *companion = m_world.creatureByID(m_player->m_companionId);
        if (companion) {
            const auto pet=compass::petSeat(m_windowWidth);
            m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
            if (companion->m_entityData.appearance.headModel >= 0)
                drawSpriteModel(float(pet.x), float(pet.y), plasma::Vector<3, float>(-140.0f, 0.0f, 20.0f) + sway, 0.0027f,
                                m_world.m_spriteManager.sprite(companion->m_entityData.appearance.headModel), 0.0f);
            else if (companion->m_entityData.appearance.chestModel >= 0)
                drawSpriteModel(float(pet.x), float(pet.y), plasma::Vector<3, float>(-140.0f, 0.0f, 20.0f) + sway, 0.0027f,
                                m_world.m_spriteManager.sprite(companion->m_entityData.appearance.chestModel), 0.0f);
        }
        if (ui_style::vanilla()) {
            // The compass in the top right corner.
            m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
            drawSpriteModel((float)(m_windowWidth - 60), 40.0f,
                            plasma::Vector<3, float>(-120.0f, 0.0f, -m_cameraRotation[2]), 0.003f,
                            m_world.m_spriteManager.sprite(SpriteCompass2), 0.0f);
        }
        // The other players' heads along the top, by the party's life bars, each swaying out of step.
        int buffTop=companion ? (std::max)(135,compass::petSeat(m_windowWidth).y+compass::PetBottom) : 135;
        int member = 0;
        int phase = 0;
        for(auto &entry:party_roster::layout(m_world,m_player,m_windowWidth,m_windowHeight)) {
            if(member>=int(m_partyLifeBars.size()))break;
            auto *creature=entry.actor;
            const auto seat=entry.seat;
            buffTop=(std::max)(buffTop,seat.y+int(42*seat.scale)+7);
            const int x=seat.x;
            const float y=float(seat.y);
            plasma::Vector<3, float> memberSway(cos((float)(m_engine->getCaretClock() * 0.0005 + phase)) * 20.0f, 0.0f,
                                                sin((float)(m_engine->getCaretClock() * 0.001 + phase)) * 20.0f);
            m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
            Creature::Appearance &look = creature->m_entityData.appearance;
            if(look.headModel>=0 || look.chestModel>=0)drawSpriteModel((float)x, y, plasma::Vector<3, float>(-120.0f, 0.0f, 20.0f) + memberSway, 0.0025f*seat.scale,
                            m_world.m_spriteManager.sprite(look.headModel>=0?look.headModel:look.chestModel), 0.0f);
            m_shader->setMaterialColor(plasma::Vector<4, float>(look.hairColor[0] / 255.0f, look.hairColor[1] / 255.0f,
                                                                look.hairColor[2] / 255.0f, 1.0f));
            if(look.hairModel>=0)drawSpriteModel((float)x, y, plasma::Vector<3, float>(-120.0f, 0.0f, 20.0f) + memberSway, 0.0025f*seat.scale,
                            m_world.m_spriteManager.sprite(look.hairModel), 0.0f);
            member++;
            phase += 43;
        }
        m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        // The previews of the inventory screens turn.
        if(!m_mapOpen && !m_drawPlayerOnly)buff_hud::draw(*this,buffTop);
        m_previewRotation[0] = 225.0f;
        m_previewRotation[1] = 0.0f;
        m_previewRotation[2] += m_frameMilliseconds * 0.002f * 5.0f * 3.0f;
    }

    if (m_gameScreen->isVisible() && m_engine->root()->isVisible()) {
        if (!caveMap) wollay::paintGrave(*this,false);
        if (m_mapOpen || !isCursorVisible()) compass::draw(*this);
        guild_board::drawMenus(*this); // 2.2.11: the hall talk menu, the guild journal, the rank emblem
        skill_view::draw(*this); // 2.2.18: the skill book, while open (SkillTreeView.inl)
        guild_board::drawCard(*this); // 2.2.8: the guild notice card, while open
        rumors::drawTalk(*this); // 2.2.16: the townsfolk's topics card and a lead's offer (TownRumorsView.inl)
        escort_choice::draw(*this);downed::drawDecision(*this);forge_review::draw(*this);reedwake::draw(*this);choir::draw(*this);
        ware_card::draw(*this); // patch 736: the card of a ware on display (WareCardView.inl), while open
        legacy::drawDecision(*this);
        cook_give::draw(*this); // 2.2.11: a village cook's give slot (CookGiveView.inl), while open
        waystones::draw(*this); // patch 712: the waystone menu, and the teleport's light and white-out (WaystoneView.inl)
        arena_view::draw(*this); // patch 740: the colosseum's screen, a traveler's challenge and the bout's banners (ArenaView.inl)
        cook_pot::draw(*this); // 2.2.223: the cooking pot screen (CookingPotView.inl), while open
        sea_ships::draw(*this); // 2.2.12: the shipwright's yard and the helm line (SeaShipsView.inl)
        if(m_world.m_vigil)vigil::panelDraw(*this);
        if (m_gameMenuOpen) {
            // The portraits restore 3D depth testing. A text-only overlay
            // has no panel triangles to disable it before the outlined glyphs.
            m_engine->beginWindowDrawing();
            menu_bar::drawName(*this);
            m_engine->endWindowDrawing();
        }
    }
    ui_feel::draw(*this); // 2.2.39: the runes and the raven's letter over the menus; the heartbeat and the muffle
    if (NOVA_ON(LuaHud)) {
        NOVA_SCOPE(LuaHud);
        nova::hud(this);
    }
    // 2.2.14: the pointer last, over every interface layer (left out of drawWindow above).
    if (pointerOnTop && m_engine->root()->isVisible()) {
        // The vendor panel is a sibling of the bag and may draw after it.
        // Draw the held stack once, above both panels, outside their clips.
        if(m_player && m_inventoryNode && m_inventoryNode->isVisible() &&
           m_player->m_inventory.m_cursor.quantity>0) {
            DWORD clip=FALSE;
            m_device->GetRenderState(D3DRS_SCISSORTESTENABLE,&clip);
            m_device->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE);
            m_device->Clear(0,nullptr,D3DCLEAR_ZBUFFER,0,1.f,0);
            const auto pointer=m_engine->getPointer();
            drawItem(pointer[0],pointer[1],m_previewRotation,.05f*skin::scaleOf(nullptr),
                     &m_player->m_inventory.m_cursor.item,0.f);
            m_device->SetRenderState(D3DRS_SCISSORTESTENABLE,clip);
        }
        m_device->SetRenderState(D3DRS_ZENABLE, FALSE);
        m_engine->beginWindowDrawing();
        m_cursorNode->draw(1 << plasma::NODE_RENDER_CULL_SCREEN);
        m_engine->endWindowDrawing();
    }
    m_device->EndScene();
    if (nova::active(nova::FrameComplete))
        nova::fire(nova::FrameComplete, 0, {&m_world, m_player, nullptr, this}, {{"device", m_device}});
    m_world.leaveRegions();
}

// The cube effects' shapes are hand-set: each cube's two-second cycle starts 443 milliseconds
// after the previous one's; it pulses (13 radians apart, half a second a cycle), ten cubes go
// round a turn, which takes ten seconds, and the cube tumbles 40, 30 and 10 degrees about x, y and
// z over its cycle.
void GameController::drawRisingCubeRing(const plasma::Vector<3, Fixed> &position,
                                        const plasma::Vector<4, float> &startColor,
                                        const plasma::Vector<4, float> &endColor, int time,
                                        const plasma::Matrix<float> &view, const plasma::Matrix<float> &projection,
                                        float radius, float scale, int count)
{
    for (int i = 0; i < count; i++) {
        float progress = (float)((time + i * 443) % 2000) / 2000.0f;
        float fade = (progress - 0.5f) * 2.0f;
        float pulse = cos((float)(i * 13 + (float)(time % 500) / 500.0f * 2.0f * 3.141592653589793));
        float size = (pulse * 0.5f + 1.0f) * scale * (1.0f - fade * fade);
        float angle = (float)(((float)i / 10.0f + (float)(time % 10000) * 0.0001f) * 2.0f * 3.141592653589793);
        m_shader->setMaterialColor(startColor * (1.0f - progress) + endColor * progress);

        plasma::Matrix<float> model;
        model.identity();
        model.translate(plasma::Vector<3, float>(cos(angle) * radius, sin(angle) * radius, progress * radius * 2.0f));
        model.translate((float)(position[0] + m_drawOriginX), (float)(position[1] + m_drawOriginY), (float)position[2]);
        model.rotateX(progress * 40.0f);
        model.rotateY(progress * 30.0f);
        model.rotateZ(progress * 10.0f);
        model.scale(size, size, size);
        model.translate((float)m_cubeSprite->sizeX() * -0.5f, (float)m_cubeSprite->sizeY() * -0.5f,
                        (float)m_cubeSprite->sizeZ() * -0.5f);
        m_shader->setMatrices(model, view, projection);
        m_cubeSprite->draw();
    }
}

// The shape is drawRisingCubeRing's, the cubes spiralling out (two turns).
void GameController::drawExpandingCubeSpiral(const plasma::Vector<3, Fixed> &position,
                                             const plasma::Vector<4, float> &startColor,
                                             const plasma::Vector<4, float> &endColor, int time,
                                             const plasma::Matrix<float> &view, const plasma::Matrix<float> &projection,
                                             float radius, float scale, float turns, int count)
{
    for (int i = 0; i < count; i++) {
        float progress = (float)((time + i * 443) % 2000) / 2000.0f;
        float fade = (progress - 0.5f) * 2.0f;
        float pulse = cos((float)(i * 13 + (float)(time % 500) / 500.0f * 2.0f * 3.141592653589793));
        float size = (pulse * 0.5f + 1.0f) * scale * (1.0f - fade * fade);
        float angle = (float)(progress * progress * 4.0f * 3.141592653589793 * turns +
                              ((float)i / 10.0f + (float)(time % 10000) * 0.0001f) * 2.0f * 3.141592653589793);
        m_shader->setMaterialColor(startColor * (1.0f - progress) + endColor * progress);

        float distance = progress * radius;
        plasma::Matrix<float> model;
        model.identity();
        model.translate(plasma::Vector<3, float>(cos(angle) * distance, sin(angle) * distance, distance * 2.0f));
        model.translate((float)(m_drawOriginX + position[0]), (float)(m_drawOriginY + position[1]), (float)position[2]);
        model.rotateX(progress * 40.0f);
        model.rotateY(progress * 30.0f);
        model.rotateZ(progress * 10.0f);
        model.scale(size, size, size);
        model.translate((float)m_cubeSprite->sizeX() * -0.5f, (float)m_cubeSprite->sizeY() * -0.5f,
                        (float)m_cubeSprite->sizeZ() * -0.5f);
        m_shader->setMatrices(model, view, projection);
        m_cubeSprite->draw();
    }
}

// The sway is hand-set: two cosines per axis of the world clock (0.004 and 0.0027 radians per
// millisecond, 84 and 93 radians on, 30 per plant).
void GameController::renderPlant(const Plant &plant, float distanceSquared, float fadeEnd, float fadeStart, int index,
                                 const plasma::Matrix<float> &view, const plasma::Matrix<float> &projection,
                                 const plasma::Vector<4, float> &tint)
{
    NOVA_SCOPE(PlantDraw);
    Sprite *sprite = m_plantSprites[shore_banks::bankPlant(plant.type)
                    ?shore_banks::appearance(plant.type,sky::at(m_world.m_generationSeed,m_world.m_day,m_world.m_time).season):plant.type];
    const bool beam=plant.flags&(1<<PlantFlagNeedsLitBracket);
    if(beam) {
        const int slot=nova::modelSlot("zzz-nova-motion","37-beam-lantern.cub",-1);
        if(slot>=0)if(auto *complete=m_world.m_spriteManager.sprite(slot))sprite=complete;
    }
    // 2.2.222 (the player: "place a lot more boots depending on the amount of people in the inn at that point
    // in time"): a revision-7 inn's boots plant marks the boot mats inside its front wall (InnRooms.h
    // BootRow). One pair is laid per person inside the inn (players and townsfolk, both storeys; at
    // least two, at most ten), five to a row along the wall, counted once a second. The rows run along
    // the frame's x through the ward plan, so they follow the wall in a turned town too.
    if (sprite && plant.type == PlantInnRoadBoots && m_world.m_livingGeography) {
        namespace inns = wollay::inns;
        struct Mats { int clock=0, found=0, pairs=2; float ex[2]={0,0}, ey[2]={0,0}; };
        static std::map<long long, Mats> mats;
        const int px = int(plant.position[0]), py = int(plant.position[1]);
        auto &m = mats[(static_cast<long long>(px) << 32) ^ static_cast<unsigned>(py)];
        const int now = int(m_world.getClock());
        if (m.found <= 0 && (m.found == 0 || now - m.clock > 10000 || now < m.clock)) {
            // Which town's inn: the scenery city record whose plan puts the boots here.
            m.found = -1;
            for (int rx = px / 2048 - 1; rx <= px / 2048 + 1 && m.found < 0; ++rx)
                for (int ry = py / 2048 - 1; ry <= py / 2048 + 1 && m.found < 0; ++ry) {
                    auto *record = m_world.getRecord(rx, ry);
                    if (!record || record->kind != Region::Record::SceneryCity) continue;
                    const auto town = wollay::townPlan(record->seed, int(record->center[0]), int(record->center[1]), record->radius);
                    if (!inns::applies(town)) continue;
                    const auto a = inns::at(inns::BootRowX, inns::BootRowY), b = inns::at(inns::BootRowX + 1, inns::BootRowY),
                               c = inns::at(inns::BootRowX, inns::BootRowY - 1);
                    if (wollay::wardX(town, a) != px || wollay::wardY(town, a) != py) continue;
                    m.ex[0] = float(wollay::wardX(town, b) - px); m.ex[1] = float(wollay::wardY(town, b) - py);
                    m.ey[0] = float(wollay::wardX(town, c) - px); m.ey[1] = float(wollay::wardY(town, c) - py);
                    const bool unit = std::abs(m.ex[0]) + std::abs(m.ex[1]) == 1.f && std::abs(m.ey[0]) + std::abs(m.ey[1]) == 1.f &&
                                      m.ex[0] * m.ey[0] + m.ex[1] * m.ey[1] == 0.f;
                    if (unit) m.found = 1;
                }
            m.clock = now - 1001;
        }
        if (m.found > 0) {
            if (now - m.clock > 1000 || now < m.clock) {
                m.clock = now;
                int people = 0;
                for (const auto &entry : m_world.m_creatures) {
                    const Creature *c = entry.second;
                    if (!c || !(c->m_entityData.hp > 0.f)) continue;
                    const int hostility = c->m_entityData.hostilityType;
                    if (hostility != HostilityPlayer && hostility != HostilityFriendlyNpc) continue;
                    const plasma::Vector<3, float> d(c->m_entityData.position - plant.position);
                    if (d[2] < -1.f || d[2] > 15.f) continue;
                    const float fx = float(inns::BootRowX) + d[0] * m.ex[0] + d[1] * m.ex[1];
                    const float fy = float(inns::BootRowY) - (d[0] * m.ey[0] + d[1] * m.ey[1]);
                    if (inns::insideInn(fx, fy)) ++people;
                }
                m.pairs = (std::max)(2, (std::min)(inns::BootPairs, people));
            }
            m_shader->setAlpha(distanceSquared > fadeStart * fadeStart
                                   ? 1.0f - (sqrt(distanceSquared) - fadeStart) / (fadeEnd - fadeStart)
                                   : 1.0f);
            plasma::Vector<4, float> color = tint;
            color[3] = plant.daylight / 255.0f * tint[3];
            m_shader->setMaterialColor(color);
            const float yaw = std::atan2(m.ex[1], m.ex[0]) * 57.29578f;
            for (int n = 0; n < m.pairs; ++n) {
                float bx, by;
                inns::bootSpot(n, bx, by);
                const float along = bx - float(inns::BootRowX), in = float(inns::BootRowY) - by;
                plasma::Matrix<float> model;
                model.identity();
                model.translate((float)(m_drawOriginX + plant.position[0]) + along * m.ex[0] + in * m.ey[0],
                                (float)(m_drawOriginY + plant.position[1]) + along * m.ex[1] + in * m.ey[1],
                                (float)plant.position[2]);
                model.scale(plant.scale, plant.scale, plant.scale);
                // Every other pair turned half round, so the row is not one boot cloned.
                model.rotateZ(yaw + ((n * 7 + n / inns::BootsPerRow) % 3 == 1 ? 180.f : 0.f));
                model.translate((float)sprite->sizeX() * -0.5f, (float)sprite->sizeY() * -0.5f, 0.0f);
                m_shader->setMatrices(model, view, projection);
                sprite->draw();
            }
            g_plantRun.bound = nullptr;
            g_plantRun.alphaOne = false;
            return;
        }
    }
    if (sprite) {
        plasma::Matrix<float> model;
        model.identity();
        model.translate((float)(m_drawOriginX + plant.position[0]), (float)(m_drawOriginY + plant.position[1]),
                        (float)plant.position[2]);
        model.scale(plant.scale, plant.scale, plant.scale);
        // Flag 4: the top sways with the clock (a shear applied to a model a tenth of a block high), each
        // plant a little out of step.
        if (plant.flags & (1 << PlantFlagSway)) {
            float flat = 0.1f / ((float)sprite->sizeZ() * plant.scale);
            ecology::Breeze bias{0.f,0.f};
            if (m_world.m_hasMarketWard) {
                const int x=int(plant.position[0]),y=int(plant.position[1]);
                flat*=ecology::wind(m_world.m_generationSeed,x,y,m_world.m_clock);
                bias=ecology::prevailing(m_world.m_generationSeed,x,y);
                if(shore_banks::bankPlant(plant.type)) {
                    const auto weather=sky::at(m_world.m_generationSeed,m_world.m_day,m_world.m_time);
                    const float rain=sky::rainfall(weather,m_world.m_generationSeed,x,y);
                    const float lean=plant.type==PlantFloweringSedge?.76f:1.18f;
                    flat*=lean*(1.f+.48f*rain);
                    bias.x*=1.f+1.3f*rain;bias.y*=1.f+1.3f*rain;
                }
            }
            model.rotateY(-90.0f);
            plasma::Matrix<float> shearX;
            shearX.identity();
            shearX[1] =
                (cos(m_world.m_clock * 0.004f + (float)(index * 30) + 84.0f) + cos(m_world.m_clock * 0.0027f + 93.0f)+bias.x) *
                flat;
            model *= shearX;
            model.rotateY(90.0f);
            model.rotateX(-90.0f);
            plasma::Matrix<float> shearY;
            shearY.identity();
            shearY[4] =
                (cos(m_world.m_clock * 0.005f + (float)(index * 30)) + cos(m_world.m_clock * 0.003f)+bias.y) * (flat * 0.8f);
            model *= shearY;
            model.rotateX(90.0f);
        }
        model.rotateZ(plant.rotation);
        model.translate((float)sprite->sizeX() * -0.5f, (float)sprite->sizeY() * -0.5f, 0.0f);

        const float alpha = distanceSquared > fadeStart * fadeStart
                                ? 1.0f - (sqrt(distanceSquared) - fadeStart) / (fadeEnd - fadeStart)
                                : 1.0f;
        if (!(g_plantRun.active && g_plantRun.alphaOne && alpha == 1.0f))
            m_shader->setAlpha(alpha);
        g_plantRun.alphaOne = g_plantRun.active && alpha == 1.0f;
        m_shader->setMatrices(model, view, projection);
        // Flag 1: it shines; otherwise it takes the light stored with it.
        plasma::Vector<4, float> color = tint;
        if (plant.flags & (1 << PlantFlagEmissive))
            color[3] = 1.0f;
        else
            color[3] = plant.daylight / 255.0f * tint[3];
        if (NOVA_ON(PlantTint)) { NOVA_SCOPE(PlantTint); color=region_light::plantColor(plant,color); }
        if(m_world.m_vigil && vigil::district(int(plant.position[0])/256,int(plant.position[1])/256)>=0 && (plant.type>=PlantCaveGrowth || plant.type==PlantStone || plant.type==PlantStone2))
            for(int c=0;c<3;++c)color[c]*=plant.color[c];
        m_shader->setMaterialColor(color);
        const bool glass=plant.type==PlantLantern02 && m_world.m_livingGeography &&
            (plant.flags&(1<<PlantFlagEmissive)) && burningPlantLamp(m_world,plant);
        if(glass)m_shader->setLampGlass({.92f,.46f,beam?4.f:2.f,beam?12.f:5.f});
        if (g_plantRun.active)
            g_plantRun.bound = sprite->drawRun(g_plantRun.bound == sprite) ? sprite : nullptr;
        else
            sprite->draw();
        if(glass)m_shader->setLampGlass({0,0,0,0});
        const int roof=lantern_hanger::rise(plant.flags);
        if(roof && plant.type==PlantLantern02 && m_cubeSprite) {
            const float top=float(plant.position[2])+sprite->sizeZ()*plant.scale;
            const float ceiling=float(int(plant.position[2])+roof);
            if(ceiling>top+.015f) {
                plasma::Matrix<float> hook;hook.identity();
                hook.translate(float(m_drawOriginX+plant.position[0]),float(m_drawOriginY+plant.position[1]),top-.03f);
                hook.scale(.10f/m_cubeSprite->sizeX(),.10f/m_cubeSprite->sizeY(),(ceiling-top+.05f)/m_cubeSprite->sizeZ());
                hook.translate(-.5f*m_cubeSprite->sizeX(),-.5f*m_cubeSprite->sizeY(),0.f);
                m_shader->setMaterialColor({.32f,.26f,.19f,color[3]});
                m_shader->setMatrices(hook,view,projection);m_cubeSprite->draw();
                g_plantRun.bound = nullptr;
            }
        }
    }
}

// How far a static entity that opens (a door, a gate, a chest's lid) is open, 0..1: it closes at
// closingRate per millisecond while active is set and opens at 0.001 while it is clear (openness).
static float openness(const Zone::ObjectState &entity, float closingRate)
{
    if (entity.active)
        return std::max(0.0f, 1.0f - entity.transitionTime * closingRate);
    return std::min(1.0f, entity.transitionTime * 0.001f);
}

// The objects open at the rates given to openness (per millisecond: a gate and a chest 0.001, a
// trap 0.01); the chest's lid turns about a hinge 9 sprite units up and 1 back.
void GameController::renderStaticEntity(const Zone::ObjectState &entity, float distanceSquared, float fadeEnd,
                                        float fadeStart, const plasma::Matrix<float> &view,
                                        const plasma::Matrix<float> &projection, const plasma::Vector<4, float> &tint)
{
    if(entity.unused38==(wollay::ScarMark|wollay::realms::Crossing))return;
    if(m_world.m_vigil && entity.type==StaticObjectGate && vigil::fixture(entity.unused38) && m_cubeSprite) {
        // The receiver is closed above the lintel. Draw only the portion
        // below it, including split cross braces as they enter the slot.
        const float high=entity.size[2],span=entity.size[0];
        float a=openness(entity,.001f);
        const float shift=(high+1.f)*a*a*(3.f-2.f*a);
        if(shift>=high)return;
        const float length=high-shift;
        const bool doubleLeaf=vigil::slot(entity.unused38)==vigil::BasinDoor;
        plasma::Matrix<float> frame;
        frame.identity();
        frame.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),float(entity.position[2])+shift);
        frame.rotateZ(90.f*entity.rotation);
        using C=plasma::Vector<4,float>;
        const C steel(.28f,.3f,.36f,1.f),black(.14f,.155f,.2f,1.f),brass(.65f,.435f,.22f,1.f);
        auto bar=[&](float x,float y,float z,float w,float d,float h,const C &color) {
            h=(std::min)(h,length-z);
            if(h<=.001f)return;
            auto model=frame;
            model.translate(x-w*.5f,y-d*.5f,z);
            model.scale(w,d,h);
            m_shader->setMatrices(model,view,projection);
            m_shader->setMaterialColor(color*tint);
            m_cubeSprite->draw();
        };
        m_shader->setAlpha(distanceSquared<=fadeStart*fadeStart?1.f:
            std::clamp((fadeEnd-std::sqrt(distanceSquared))/(std::max)(.01f,fadeEnd-fadeStart),0.f,1.f));
        const int columns=doubleLeaf?18:13;
        const float pitch=span/columns;
        for(int n=0;n<columns;++n) {
            float x=(n+.5f-columns*.5f)*pitch;
            bool rim=n==0||n==columns-1||(doubleLeaf&&(n==8||n==9));
            if(doubleLeaf)bar(x,0.f,0.f,pitch,.53f,high,n%2?C(.22f,.15f,.135f,1.f):C(.3f,.21f,.17f,1.f));
            bar(x,0.f,.47f,rim?.49f:.29f,rim?.73f:.6f,high-.47f,rim?black:steel);
            bar(x,0.f,.21f,.20f,.34f,.26f,steel);
            bar(x,0.f,0.f,.09f,.15f,.21f,black);
            if(distanceSquared<85.f*85.f) {
                bar(x,0.f,1.27f,.445f,.74f,.42f,n%3==0?brass:black);
                bar(x,0.f,high*.54f,.43f,.76f,.33f,brass);
            }
        }
        for(float z:{.84f,high*.5f,high*.77f,high-.66f})bar(0.f,0.f,z,span,.69f,.39f,black);
        m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
        m_shader->setAlpha(1.f);
        return;
    }
    if(entity.unused38==wollay::ParkedBarrow) {
        return; // patch 725: the parked handcart is gone (WollayWard.cpp furnish); one in an older zone is not drawn
        const auto &peg=m_world.getBlock(int(entity.position[0]),int(entity.position[1]),int(entity.position[2])-1,nullptr);
        if(peg.blockType()==BlockRoad && peg.color[0]==wollay::CartSurfaceR && peg.color[1]==wollay::CartSurfaceG && peg.color[2]==wollay::CartSurfaceB)return;
        plasma::Matrix<float> cart;cart.identity();
        cart.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),float(entity.position[2]));
        cart.rotateZ(float(entity.rotation*90));
        m_shader->setAlpha(distanceSquared<=fadeStart*fadeStart?1.f:std::clamp((fadeEnd-std::sqrt(distanceSquared))/(fadeEnd-fadeStart),0.f,1.f));
        drawWardBarrow(m_world,m_shader,cart,view,projection,tint,0.f,-1);return;
    }
    if(house_doors::is(entity) && (entity.unused38&house_doors::CompactPair)) {
        for(bool outer:{false,true})
            renderStaticEntity(house_doors::compactLeaf(entity,outer),distanceSquared,fadeEnd,fadeStart,view,projection,tint);
        return;
    }
    // 2.2.8: guild notice papers and fingerposts (GuildBoardView.inl).
    if(guild_board::drawFixture(*this,entity,distanceSquared,fadeEnd,fadeStart,view,projection,tint)) return;
    // The inn's road map and stew pot are drawn as their models; the station object is unseen.
    if(wollay::wardStation(entity.unused38)) return;
    // 2.2.9: a counter's lettered trade board under its bracket (ShopSignModel.inl).
    if(shopsign_model::draw(*this,entity,distanceSquared,fadeEnd,fadeStart,view,projection,tint)) return;
    // 2.2.8 (ShopWares.h): a shop's wares on its counter, display table, shelf or rack, drawn as
    // the real item model laid flat, its longest side entity.size[0] blocks.
    if(wollay::wares::is(entity.unused38)) {
        // Patch 700: a display-stand ware the traveler bought today is gone until the restock.
        if(wollay::wares::forSale(entity.unused38) &&
           wollay::wares::sold({(long long)entity.position[0].raw,(long long)entity.position[1].raw,(long long)entity.position[2].raw},m_world.m_day)) return;
        // Patch 736: a keeper's own shelf piece is drawn as itself (its rarity and make ride in occupantId).
        const Item ware=wollay::wares::whole(entity.unused38,entity.occupantId);
        auto *model=m_world.m_spriteManager.itemSprite(&ware);
        if(!model || model->sizeX()<=0 || model->sizeY()<=0 || model->sizeZ()<=0) return;
        const float longest=float((std::max)({model->sizeX(),model->sizeY(),model->sizeZ()}));
        // 2.2.16 (the player: "Display objects still float above tables in shops"): the ware rests on the
        // surface actually drawn under its middle, found once per display: the highest block top or
        // furniture model voxel (each piece draws at size[0] / its model's width, so its top is the
        // model's, not size[2]) from 1.25 below to 0.45 above where it was laid, with open space over it.
        static std::map<std::array<long long,3>,float> seats;
        const std::array<long long,3> spot{(long long)entity.position[0].raw,(long long)entity.position[1].raw,(long long)entity.position[2].raw};
        auto rest=seats.find(spot);
        if(rest==seats.end()) {
            if(seats.size()>20000) seats.clear();
            const float pz=float(entity.position[2]);
            const float top=pz+.45f,bottom=pz-1.25f;
            float best=-1e9f;
            const int bx=int(entity.position[0]),by=int(entity.position[1]);
            for(int z=int(std::floor(top))-1;z>=int(std::floor(bottom))-1;--z) {
                if(float(z+1)>top) continue;
                if(m_world.getBlock(bx,by,z,0).isSolid() && !m_world.getBlock(bx,by,z+1,0).isSolid()) { best=float(z+1); break; }
            }
            for(int gx=bx/8-1;gx<=bx/8+1;++gx) for(int gy=by/8-1;gy<=by/8+1;++gy) {
                auto *cell=m_world.getCellObjects(gx,gy);
                if(!cell) continue;
                for(const auto &record:*cell) {
                    const Zone::Object *o=record.object;
                    if(!o || o->type<0 || o->type>=int(m_staticEntitySprites.size()) || house_doors::is(*o) || wollay::wardStation(o->unused38)) continue;
                    Sprite *piece=m_staticEntitySprites[size_t(o->type)];
                    if(!piece || !piece->m_voxels || piece->sizeX()<=0 || piece->sizeY()<=0 || o->size[0]<=0.f) continue;
                    const float s=o->size[0]/float(piece->sizeX());
                    const float dx=float(entity.position[0]-o->position[0])/s,dy=float(entity.position[1]-o->position[1])/s;
                    float mx,my;   // into the model's own axes (it is drawn turned by rotation*90)
                    switch(o->rotation&3) { case 0: mx=dx;my=dy;break; case 1: mx=dy;my=-dx;break; case 2: mx=-dx;my=-dy;break; default: mx=-dy;my=dx;break; }
                    const int ix=int(std::floor(mx+piece->sizeX()*.5f)),iy=int(std::floor(my+piece->sizeY()*.5f));
                    if(ix<0 || iy<0 || ix>=piece->sizeX() || iy>=piece->sizeY()) continue;
                    // A surface with a third of a block open over it (a shelf's board, not a cubby's lip).
                    const int room=(std::max)(1,int(std::ceil(.34f/s)));
                    for(int k=piece->sizeZ()-1;k>=0;--k) {
                        if(piece->isEmpty(&piece->voxel(ix,iy,k),false)) continue;
                        const float t=float(o->position[2])+float(k+1)*s;
                        if(t>top) continue;
                        bool open=true;
                        for(int j=k+1;j<=k+room && j<piece->sizeZ() && open;++j) open=piece->isEmpty(&piece->voxel(ix,iy,j),false);
                        if(!open) continue;
                        if(t>best) best=t;
                        break;
                    }
                }
            }
            rest=seats.emplace(spot,best>bottom ? best : pz).first;
        }
        const int light=m_world.cubeLight(int(entity.position[0]),int(entity.position[1]),int(rest->second),nullptr,0);
        plasma::Matrix<float> pose;pose.identity();
        pose.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),rest->second);
        // Each ware lies a little askew. Patch 736 (the player: "the armor on display isn't facing the right
        // way"): a piece with a front (OrganicFrontage.inl showing) keeps to within four degrees of it.
        const int askew=int(unsigned(entity.position[0].raw^entity.position[1].raw)%23u)-11;
        pose.rotateZ(float(entity.rotation*90)+float(wollay::wares::fronted(ware.category)?askew*4/11:askew));
        // 2.2.9: seat the model's lowest solid voxel on the surface (the player: "display items float
        // above the table"); an item model's box often has empty layers under the item.
        static std::map<const Sprite*,int> lowest;
        auto seat=lowest.find(model);
        if(seat==lowest.end()) {
            int low=0;bool found=!model->m_voxels;
            for(int z=0;z<model->sizeZ() && !found;++z) {
                for(int y=0;y<model->sizeY() && !found;++y) for(int x=0;x<model->sizeX() && !found;++x)
                    if(!model->isEmpty(&model->voxel(x,y,z),false)) found=true;
                if(!found) ++low;
            }
            seat=lowest.emplace(model,found?low:0).first;
        }
        const float fit=entity.size[0]/longest;
        pose.scale(fit,fit,fit);pose.translate(-model->sizeX()*.5f,-model->sizeY()*.5f,-float(seat->second));
        m_shader->setAlpha(distanceSquared>fadeStart*fadeStart?1.f-(std::sqrt(distanceSquared)-fadeStart)/(fadeEnd-fadeStart):1.f);
        m_shader->setMaterialColor({tint[0],tint[1],tint[2],(std::max)(60,light)/255.f*tint[3]});
        m_shader->setMatrices(pose,view,projection);model->draw();
        return;
    }
    if(wollay::wreckFitting(entity.unused38)) {
        const bool cart=entity.unused38==wollay::BrokenAxleDisplay;
        if(entity.occupantId>=(cart?wollay::CartMoved:wollay::OldSkid))return;
        static const int axle=nova::modelSlot("zzz-nova-motion","54-brams-broken-axle.cub",-1);
        static const int spill=nova::modelSlot("zzz-nova-motion","55-brams-spilled-freight.cub",-1);
        auto *fitting=m_world.m_spriteManager.sprite(cart?axle:spill);
        if(!fitting || fitting->sizeX()<=0)return;
        const int light=m_world.cubeLight(int(entity.position[0]),int(entity.position[1]),int(entity.position[2])+2,nullptr,0);
        plasma::Matrix<float> pose;pose.identity();
        pose.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),float(entity.position[2]));
        pose.rotateZ(float(entity.rotation*90));
        if(!cart)pose.rotateZ(entity.occupantId==wollay::CartMoved?49.f:-16.f);
        const float fit=entity.size[0]/fitting->sizeX();
        pose.scale(fit,fit,fit);pose.translate(-fitting->sizeX()*.5f,-fitting->sizeY()*.5f,0.f);
        m_shader->setAlpha(distanceSquared>fadeStart*fadeStart?1.f-(std::sqrt(distanceSquared)-fadeStart)/(fadeEnd-fadeStart):1.f);
        m_shader->setMaterialColor({tint[0],tint[1],tint[2],light/255.f*tint[3]});
        m_shader->setMatrices(pose,view,projection);fitting->draw();return;
    }
    const bool groveStone=m_world.m_livingGeography && (entity.unused38&~255)==(voices::Mark|(voices::Grove<<8));
    const int groveRole=entity.unused38&255;
    if(groveStone && (groveRole==voices::Watcher || (groveRole>=voices::RootArch && groveRole<=voices::ShadeArch))) {
        const bool owl=groveRole==voices::Watcher;
        static const int owlSlot=nova::modelSlot("zzz-nova-motion","52-grove-watching-owl.cub",-1);
        static const int tread=nova::modelSlot("zzz-nova-motion","53-grove-threshold-tread.cub",-1);
        if(auto *carving=m_world.m_spriteManager.sprite(owl?owlSlot:tread)) {
            const float scale=owl?.18f:.25f;
            plasma::Matrix<float> pose;pose.identity();
            pose.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),
                           float(entity.position[2]));
            pose.rotateZ(float(entity.rotation*90+(owl?180:0)));pose.scale(scale,scale,scale);
            pose.translate(-.5f*carving->sizeX(),-.5f*carving->sizeY(),0.f);
            const auto value=m_world.cubeLight(int(entity.position[0]),int(entity.position[1]),int(entity.position[2])+2,nullptr,0);
            m_shader->setAlpha(distanceSquared>fadeStart*fadeStart?1.f-(std::sqrt(distanceSquared)-fadeStart)/(fadeEnd-fadeStart):1.f);
            m_shader->setMaterialColor({tint[0],tint[1],tint[2],tint[3]*value/255.f});
            m_shader->setMatrices(pose,view,projection);carving->draw();return;
        }
    }
    if(entity.unused38==(wollay::ScarMark|int(wollay::ScarStation::Counterweight))) {
        static const int id=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-typefounders-casting.cub",-1);
        auto *weight=m_world.m_spriteManager.sprite(id);
        if(!weight)return;
        const int stage=int(entity.active)-1;
        const float descent=foundry::drop(stage,entity.transitionTime);
        const float time=float(entity.transitionTime);
        const float shimmy=stage==foundry::Warning?.15f*std::sin(time*.037f):0.f;
        const float x=float(m_drawOriginX+entity.position[0]),y=float(m_drawOriginY+entity.position[1]);
        const float h=float(entity.position[2])+9.f-7.f*descent;
        plasma::Matrix<float> model;model.identity();model.translate(x+shimmy,y,h);
        model.rotateZ(float(entity.rotation*90));model.scale(.38f,.38f,.38f);
        model.translate(-weight->sizeX()*.5f,-weight->sizeY()*.5f,0.f);
        const int light=m_world.cubeLight(int(entity.position[0]),int(entity.position[1]),int(h)+1,0,0);
        const float forge=(std::max)(.72f,light/255.f);
        m_shader->setAlpha(distanceSquared>fadeStart*fadeStart ? 1.f-(std::sqrt(distanceSquared)-fadeStart)/(fadeEnd-fadeStart):1.f);
        m_shader->setMaterialColor({tint[0],tint[1],tint[2],forge*tint[3]});
        m_shader->setMatrices(model,view,projection);weight->draw();
        static const int eyeId=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-typefounders-chain.cub",-1);
        if(auto *eye=m_world.m_spriteManager.sprite(eyeId)) {
            const float bottom=h+weight->sizeZ()*.38f-.2f,top=float(entity.position[2])+13.25f;
            const int count=(std::max)(1,int(std::ceil((top-bottom)/1.45f)));
            const float pitch=(top-bottom)/count;
            for(int i=0;i<count;++i) {
                plasma::Matrix<float> link;link.identity();link.translate(x,y,bottom+pitch*i);
                link.rotateZ(float((i+entity.rotation)%2)*90.f);
                link.scale(.25f,.25f,(pitch+.13f)/eye->sizeZ());
                link.translate(-eye->sizeX()*.5f,-eye->sizeY()*.5f,0.f);
                m_shader->setMatrices(link,view,projection);eye->draw();
            }
        }
        return;
    }
    if(entity.unused38==wollay::FoundryPump) {
        // The small handwheel and its flywheel turn on the same cast shaft.
        static const int smallId=nova::modelSlot("zz-nova-fieldcraft",std::string(100,'z')+"-pump-handwheel.cub",-1);
        static const int largeId=nova::modelSlot("zz-nova-fieldcraft",std::string(100,'z')+"-pump-flywheel.cub",-1);
        const float t=entity.active==StaticObjectActive?(std::clamp)(entity.transitionTime/float(wollay::PumpRunMs),0.f,1.f):0.f;
        const float travel=t*t*(3.f-2.f*t);
        const int light=m_world.cubeLight(int(entity.position[0]),int(entity.position[1]),int(entity.position[2])+1,0,0);
        m_shader->setAlpha(distanceSquared>fadeStart*fadeStart?1.f-(std::sqrt(distanceSquared)-fadeStart)/(fadeEnd-fadeStart):1.f);
        m_shader->setMaterialColor({tint[0],tint[1],tint[2],light/255.f*tint[3]});
        auto wheel=[&](int slot,float span,float behind) {
            if(slot<0)return;
            auto *casting=m_world.m_spriteManager.sprite(slot);
            if(!casting || casting->sizeX()<=0)return;
            const float scale=span/casting->sizeX();
            plasma::Matrix<float> model;model.identity();
            model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1])+behind,
                            float(entity.position[2])+1.75f);
            model.rotateY(travel*563.f);model.scale(scale,scale,scale);
            model.translate(-casting->sizeX()*.5f,-casting->sizeY()*.5f,-casting->sizeZ()*.5f);
            m_shader->setMatrices(model,view,projection);casting->draw();
        };
        wheel(largeId,10.8f,5.75f);wheel(smallId,3.5f,0.f);
        return;
    }

    if (entity.unused38==wollay::WardBellRope) {
        auto *bell=m_world.m_spriteManager.sprite(nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-waybell.cub",SpriteRunestone));
        if (!bell || bell->sizeZ()<=0) return;
        // The headstock is fixed at sixteen blocks. The rope, clapper and casting swing
        // from that pivot on a strike, then settle under their own weight.
        const float height=15.f, scale=height/float(bell->sizeZ());
        const float time=float(entity.transitionTime);
        const float lean=entity.active==StaticObjectActive && time>=0 && time<3400 ?
            std::sin(time*.009f)*std::exp(-time*.0013f)*8.f : 0.f;
        plasma::Matrix<float> model;
        model.identity();
        model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),float(entity.position[2])+height);
        model.rotateZ(float(entity.rotation*90));model.rotateY(lean);model.scale(scale,scale,scale);
        model.translate(-bell->sizeX()*.5f,-bell->sizeY()*.5f,-float(bell->sizeZ()));
        const int light=m_world.cubeLight(int(entity.position[0]),int(entity.position[1]),int(entity.position[2])+10,0,0);
        m_shader->setAlpha(distanceSquared>fadeStart*fadeStart ? 1.f-(std::sqrt(distanceSquared)-fadeStart)/(fadeEnd-fadeStart) : 1.f);
        m_shader->setMaterialColor({tint[0],tint[1],tint[2],light/255.f*tint[3]});
        m_shader->setMatrices(model,view,projection);bell->draw();return;
    }
    int mine=-1;
    if(entity.type==StaticObjectCounter && entity.unused38>=mine_counter::Mark &&
       entity.unused38<mine_counter::Mark+town_depths::ThemeCount)
        mine=entity.unused38-mine_counter::Mark;
    else if(entity.type==StaticObjectSack && !entity.unused38 && m_world.m_livingGeography)
        mine=town_depths::savedCounterTheme(m_world,entity.position);
    Sprite *sprite=m_staticEntitySprites[mine>=0?StaticObjectCounter:entity.type];
    if(entity.unused38==guild_hearth::Tag) {
        static const int slot=nova::modelSlot("zz-nova-fieldcraft",std::string(113,'z')+"-guild-fireplace.cub",-1);
        if(slot>=0)sprite=m_world.m_spriteManager.sprite(slot);
    }
    // 2.2.222 (InnRooms.h, TownGuild.h): the inn's reception counter and key cabinet and the guild
    // hall's front desk, drawn from their own models (tools/inn_reception.py) at their objects' width.
    if(entity.unused38==wollay::inns::DeskTag || entity.unused38==wollay::inns::KeyRackTag || entity.unused38==guild::FrontDeskCounter) {
        static const int desk=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzz-inn-reception-desk.cub",-1);
        static const int rack=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzz-inn-key-cabinet.cub",-1);
        static const int front=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzz-guild-front-desk.cub",-1);
        const int slot=entity.unused38==wollay::inns::DeskTag?desk:entity.unused38==wollay::inns::KeyRackTag?rack:front;
        if(slot>=0)if(Sprite *own=m_world.m_spriteManager.sprite(slot))if(own->sizeX()>0)sprite=own;
    }
    if(m_world.m_livingGeography && m_roadGoddess && surface_shrines::roadStatue(entity))
        sprite=m_roadGoddess;
    if(entity.unused38==(local::Marker|local::Weaver)) {
        const auto stage=local::fairWork(m_world.m_generationSeed,m_world.m_day,m_world.m_time);
        if(stage!=local::FairWork::Rest) {
            static const int winding=nova::modelSlot("wollay-items","reedwake-winding.cub",-1);
            static const int dressed=nova::modelSlot("wollay-items","reedwake-pennants.cub",-1);
            static const int clearing=nova::modelSlot("wollay-items","reedwake-clearing.cub",-1);
            const auto plan=wollay::crownPlan(m_world.m_generationSeed,m_world.m_livingGeography);
            const auto west=local::spot(plan,-4,-7);
            const int id=stage==local::FairWork::Winding?winding:stage==local::FairWork::Open?dressed:clearing;
            auto *cloth=id>=0?m_world.m_spriteManager.sprite(id):nullptr;
            if (cloth && cloth->sizeX()>0) {
                const int base=int(entity.position[2])-1;
                const float fit=16.f/(cloth->sizeX()-1);
                const auto when=sky::at(m_world.m_generationSeed,m_world.m_day,m_world.m_time);
                const float rain=sky::rainfall(when,m_world.m_generationSeed,west.u,west.v);
                const float seconds=(m_world.m_clock%60000)*.001f;
                plasma::Matrix<float> model;model.identity();
                model.translate(float(m_drawOriginX+Fixed(west.u)+Fixed(.5f)),float(m_drawOriginY+Fixed(west.v)+Fixed(.5f)),base+6.7f);
                model.rotateZ(std::atan2(float(plan.uy),float(plan.ux))*57.29578f);
                model.rotateX(std::sin(seconds*2.3f+(plan.key%17))*(1.9f+rain*3.5f));
                model.scale(fit,fit,fit);model.translate(-.5f,-4.5f,-29.f);
                const int light=m_world.cubeLight(west.u,west.v,base+6,0,0);
                m_shader->setMaterialColor({tint[0],tint[1],tint[2],light/255.f*tint[3]});
                m_shader->setAlpha(distanceSquared>fadeStart*fadeStart?1.f-(std::sqrt(distanceSquared)-fadeStart)/(fadeEnd-fadeStart):1.f);
                m_shader->setMatrices(model,view,projection);cloth->draw();
            }
        }
    }
    const bool reedRack = entity.unused38 == (local::Marker | local::ReedPipe);
    if (reedRack) {
        static const auto name=std::string(69,'z')+"-dipper-reed-rack.cub";
        const int slot=nova::modelSlot("zz-nova-fieldcraft",name,-1);
        if (slot>=0) sprite=m_world.m_spriteManager.sprite(slot);
    }
    if(wollay::isTravelCamp(entity)) {
        const int role=wollay::campRole(entity);
        if(role==wollay::FirstBed || role==wollay::SecondBed || role==wollay::Store) {
            // These six appended slots have the same collision and station roles as the old roll.
            static const auto provisionSlots=[] {
                const char *names[]={"ground-wool","guest-wool","hamper-0","hamper-1","hamper-2","hamper-3"};
                std::array<int,6> slots{};
                for(size_t i=0;i<slots.size();++i)
                    slots[i]=nova::modelSlot("zz-nova-fieldcraft",std::string(103,'z')+"-trail-"+names[i]+".cub",-1);
                return slots;
            }();
            int piece=role==wollay::SecondBed?1:0;
            if(role==wollay::Store) {
                const int stored=int(std::clamp<long long>(entity.occupantId,0,6));
                piece=2+(stored+1)/2;
            }
            if(provisionSlots[piece]>=0)
                if(auto *packed=m_world.m_spriteManager.sprite(provisionSlots[piece]))sprite=packed;
        }
        const char *furniture=nullptr;
        switch(wollay::campRole(entity)) {
            case wollay::LaunchRack: furniture=entity.occupantId?"wing-fitted":"wing-folded"; break;
            case wollay::Kettle: furniture="kettle"; break;
            case wollay::PetMat: furniture="pet-bed"; break;
            case wollay::Keepsake:
                switch(entity.type) {
                    case StaticObjectFlowerBox1: furniture="keepsake-woodland"; break;
                    case StaticObjectBeachUmbrella: furniture="keepsake-savanna"; break;
                    case StaticObjectStoneTable: furniture="keepsake-cinder"; break;
                    case StaticObjectVase2: furniture="keepsake-marsh"; break;
                    default: furniture="keepsake-bare"; break;
                }
                break;
        }
        if(furniture) {
            const std::string model=std::string("zzzzzzzzzzzzzz-camp-")+furniture+".cub";
            if(auto *custom=m_world.m_spriteManager.sprite(nova::modelSlot("zz-nova-fieldcraft",model,-1)))
                sprite=custom;
        }
    }
    if(country::fitting(entity.unused38)) {
        static const int slots[]={nova::modelSlot("zzz-nova-motion","31-receiving-weighboard.cub",SpriteTable),
            nova::modelSlot("zzz-nova-motion","32-ferry-ring-beam.cub",SpriteTable),
            nova::modelSlot("zzz-nova-motion","33-sled-rope-stone.cub",SpriteTable),
            nova::modelSlot("zzz-nova-motion","34-colliers-fire-mouth.cub",SpriteTable)};
        const int slot=slots[entity.unused38-country::Receiver];
        if(auto *fit=m_world.m_spriteManager.sprite(slot))sprite=fit;
    }
    // Patch 725: the guild's atlas desk is gone; a table still tagged as one draws as the plain table it is.
    // The hall's loft customization bench (CustomizationBench.h HallFlag) keeps the fletcher's bench's look.
    if(entity.type==StaticObjectCustomizationBench && bench::is(entity.unused38) && (entity.unused38&bench::HallFlag)) {
        static const int slot=nova::modelSlot("zzz-nova-motion","45-guild-fletchers-bench.cub",SpriteTable);
        if(auto *fit=m_world.m_spriteManager.sprite(slot))sprite=fit;
    }
    if(guild::isDeskDisplay(entity.unused38)) {
        static const int slots[]={
            nova::modelSlot("zz-nova-fieldcraft",std::string(47,'z')+"-guild-warden.cub",-1),
            nova::modelSlot("zz-nova-fieldcraft",std::string(47,'z')+"-guild-factor.cub",-1),
            nova::modelSlot("zz-nova-fieldcraft",std::string(47,'z')+"-guild-herbalist.cub",-1),
            nova::modelSlot("zz-nova-fieldcraft",std::string(47,'z')+"-guild-cartographer.cub",-1),
            nova::modelSlot("zz-nova-fieldcraft",std::string(60,'z')+"-herbalists-cot.cub",-1),
            nova::modelSlot("zz-nova-fieldcraft",std::string(112,'z')+"-nova-civic-dispatch-cradle.cub",-1),
            nova::modelSlot("zz-nova-fieldcraft",std::string(112,'z')+"-nova-civic-dispatch-stand.cub",-1),
            nova::modelSlot("zzz-nova-motion","44-guild-shield-horse.cub",SpriteWoodShield01),
            nova::modelSlot("zzz-nova-motion","45-guild-fletchers-bench.cub",SpriteTable)
        };
        sprite=m_world.m_spriteManager.sprite(slots[entity.unused38-guild::DeskDisplay]);
    }
    if(guild::surveyFind(entity.unused38)) {
        const char *model=guild::surveyFinds[guild::surveyTheme(entity.unused38)].model;
        sprite=m_world.m_spriteManager.sprite(nova::modelSlot("zz-nova-fieldcraft",model,SpriteRunestone));
    }
    if(hill::shell(entity.unused38)) {
        const char *model=(entity.unused38&1)?"zzzzzzzzzzzz-tide-shell-brushed.cub":"zzzzzzzzzzzz-tide-shell-buried.cub";
        sprite=m_world.m_spriteManager.sprite(nova::modelSlot("zz-nova-fieldcraft",model,SpriteRunestone));
    }
    const bool expedition=town_depths::expeditionFixture(entity.unused38);
    const bool surveyHearth=town_depths::surveyFire(entity.unused38);
    const bool counterweight=expedition && (entity.unused38&255)==34;
    if(surveyHearth || counterweight) {
        static const int models[]={
            nova::modelSlot("zz-nova-fieldcraft","expedition-hearth.cub",SpriteCampfire),
            nova::modelSlot("zz-nova-fieldcraft","expedition-coals.cub",SpriteCampfire),
            nova::modelSlot("zz-nova-fieldcraft","expedition-winch.cub",SpriteLever),
            nova::modelSlot("zz-nova-fieldcraft","expedition-winch-set.cub",SpriteLever)};
        const int state=entity.active;
        const bool raised=town_depths::fieldKitUsed(state) || ((state>>1)&15)>2 || (state&127)>=96;
        sprite=m_world.m_spriteManager.sprite(models[counterweight?(raised?3:2):int(town_depths::fireBurning(entity.unused38,state))]);
    }
    // Patch 712: a dungeon place's tread plate (CavernPoi.inl FixPlate), and any of its parts once woken.
    const bool poiThing=town_depths::poiFixture(entity.unused38) && entity.type!=StaticObjectChest;
    const bool poiWoken=poiThing && entity.active==StaticObjectActive;
    if(poiThing && entity.type==StaticObjectStoneStool) {
        static const int plates[]={
            nova::modelSlot("zz-nova-fieldcraft","poi-plate.cub",SpriteStoneStool),
            nova::modelSlot("zz-nova-fieldcraft","poi-plate-lit.cub",SpriteStoneStool)};
        sprite=m_world.m_spriteManager.sprite(plates[poiWoken?1:0]);
    }
    // Patch 712: a linked floor's waystone, asleep or lit (models712.py); a lit one sheds a mote now and then.
    const bool waystone=(expedition && (entity.unused38&255)==town_depths::Waystone) ||
        entity.unused38==(wollay::ScarMark|wollay::realms::Stone);
    if(waystone) {
        static const int stones[]={
            nova::modelSlot("zz-nova-fieldcraft","waystone-dormant.cub",SpriteRunestone),
            nova::modelSlot("zz-nova-fieldcraft","waystone-lit.cub",SpriteRunestone)};
        sprite=m_world.m_spriteManager.sprite(stones[entity.active?1:0]);
        if(entity.active && plasma::Vector<3,float>(m_cameraPosition-entity.position).squaredLength()<52.f*52.f)
            waystones::idle(*this,entity.position);
    }
    bool regionalLamp=!expedition && m_world.m_hasMarketWard && (entity.type==StaticObjectStreetLight || entity.type==StaticObjectFireStreetLight);
    if (regionalLamp) {
        const auto land=wollay::landAt(m_world.m_generationSeed,int(entity.position[0]),int(entity.position[1]),m_world.m_compactSettlements,m_world.m_livingGeography);
        sprite=m_regionLamps[ecology::lightStyle(land.biome,land.country)];
    }
    // Named dungeon floors use a pair of cached parts, hinged at the
    // physical back edge. Keep the normal interaction and server clock.
    if(entity.type==StaticObjectChest) {
        if(const auto *casework=coffer::at(m_world,entity.position,sprite)) {
            const float scale=entity.size[0]/coffer::W;
            static_fit::note(entity,scale*coffer::D,scale*(coffer::H+coffer::L));
            plasma::Matrix<float> box;
            box.identity();
            box.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),float(entity.position[2]));
            box.rotateZ(float(entity.rotation*90));
            box.scale(scale,scale,scale);
            box.translate(-coffer::W*.5f,-coffer::D*.5f,0.f);
            int light=m_world.cubeLight(int(entity.position[0]),int(entity.position[1]),int(entity.position[2]),0,0);
            if(light<24)light=(std::max)(light,m_world.cubeLight(int(entity.position[0]),int(entity.position[1]),int(entity.position[2])+1,0,0));
            m_shader->setMaterialColor(plasma::Vector<4,float>(tint[0],tint[1],tint[2],light/255.f*tint[3]));
            m_shader->setMatrices(box,view,projection);
            casework->chest->draw();
            box.translate(0.f,coffer::D,coffer::H);
            box.rotateX(-openness(entity,.001f)*80.f);
            box.translate(0.f,-coffer::D,0.f);
            m_shader->setMatrices(box,view,projection);
            casework->skull->draw();
            return;
        }
    }
    // A chest (type 10): the body, then sprite 11 as the lid (below).
    if (entity.type == StaticObjectChest) {
        if (!sprite || sprite->sizeX() <= 0)
            return;
        float scale = entity.size[0] / (float)sprite->sizeX();
        plasma::Matrix<float> model;
        model.identity();
        model.translate((float)(m_drawOriginX + entity.position[0]), (float)(m_drawOriginY + entity.position[1]),
                        (float)entity.position[2]);
        model.scale(scale, scale, scale);
        model.rotateZ((float)(entity.rotation * 90));
        model.translate((float)sprite->sizeX() * -0.5f, (float)sprite->sizeY() * -0.5f, 0.0f);
        // The light where the entity stands (the red channel).
        int light = m_world.cubeLight((int)entity.position[0], (int)entity.position[1], (int)entity.position[2], 0, 0);
        plasma::Vector<4, float> color(tint[0], tint[1], tint[2], light / 255.0f * tint[3]);
        m_shader->setMatrices(model, view, projection);
        m_shader->setMaterialColor(color);
        sprite->draw();
        sprite = m_staticEntitySprites[StaticObjectChestLid];
    }
    if (!sprite || (regionalLamp ? sprite->sizeZ() : sprite->sizeX()) <= 0)
        return;
    float scale = regionalLamp ? (std::max)(2.4f,entity.size[2])/sprite->sizeZ() : (mine>=0 && entity.type==StaticObjectSack?3.4f:entity.size[0])/float(sprite->sizeX());
    plasma::Matrix<float> model;
    model.identity();
    // What rises and sinks when used: the gate (5) by 0.8 of its height, the spike trap (7) downwards
    // by its height and one block, the stomp trap (8) by its height.
    if (entity.type == StaticObjectGate)
        model.translate(0.0f, 0.0f, entity.size[2] * 0.8f * openness(entity, 0.001f));
    if (entity.type == StaticObjectSpikeTrap)
        model.translate(0.0f, 0.0f, -(entity.size[2] * openness(entity, 0.01f)) - 1.0f);
    if (entity.type == StaticObjectStompTrap)
        model.translate(0.0f, 0.0f, entity.size[2] * openness(entity, 0.01f));
    model.translate((float)(m_drawOriginX + entity.position[0]), (float)(m_drawOriginY + entity.position[1]),
                    (float)entity.position[2]);
    if (house_doors::is(entity)) {
        // 2.2.16 (HouseDoors.h): a town door fills its doorway (its width and height, one block thick)
        // and turns into the room about the hinge at its jamb; the second leaf of a pair is hinged at
        // its far end and turns the other way.
        // 2.2.17: the hinge is the panel's corner on the jamb's inner face (house_doors::swing; was
        // the panel's centre line, so half the panel turned into the jamb), and a far-end leaf is
        // drawn half round so its latch meets the other leaf's (house_doors::drawnPoint).
        // 2.2.18: a pair's leaves are the Nova pair leaf (door.cub's own 6 x 3 x 9 grid, so the same scale
        // and pivot): its window planked and a centre batten on the meeting edge, so a closed pair is one
        // solid double door (notes2218/tools/door_models.py). Single leaves keep Alpha's door.
        if (entity.unused38 & house_doors::Paired) {
            static const int pairLeaf = nova::modelSlot("zz-nova-fieldcraft", "door-pair-leaf.cub", -1);
            Sprite *leaf = pairLeaf >= 0 ? m_world.m_spriteManager.sprite(pairLeaf) : nullptr;
            if (leaf && leaf->sizeX() == sprite->sizeX() && leaf->sizeY() == sprite->sizeY() && leaf->sizeZ() == sprite->sizeZ())
                sprite = leaf;
        }
        house_doors::transform(model,entity,sprite->sizeX(),sprite->sizeY(),sprite->sizeZ(),openness(entity,.001f));
    } else {
    // Patch 729: the drawn depth and height, for the collision test (StaticFit.h).
    if (!regionalLamp)
        static_fit::note(entity, (float)sprite->sizeY() * scale, (float)sprite->sizeZ() * scale);
    model.scale(scale, scale, scale);
    model.rotateZ((float)(entity.rotation * 90));
    model.translate((float)sprite->sizeX() * -0.5f, (float)sprite->sizeY() * -0.5f, 0.0f);
    // The doors (1..3) turn up to 90 degrees about the vertical edge at the middle of their depth.
    if (entity.type == StaticObjectDoor || entity.type == StaticObjectBigDoor || entity.type == StaticObjectWindow) {
        float open = openness(entity, 0.001f);
        model.translate(0.0f, (float)sprite->sizeY() * 0.5f, 0.0f);
        model.rotateZ(open * 90.0f);
        model.translate(0.0f, (float)sprite->sizeY() * -0.5f, 0.0f);
    }
    }
    // The chest's lid tips up to 80 degrees about its back edge.
    if (entity.type == StaticObjectChest) {
        float open = openness(entity, 0.001f);
        model.translate(0.0f, 0.0f, 9.0f);
        model.rotateX(open * 80.0f);
        model.translate(0.0f, 0.0f, -1.0f);
    }
    // The lever (9) tips from -30 to 30 degrees about its middle.
    if (entity.type == StaticObjectLever && !reedRack && !counterweight) {
        float open = openness(entity, 0.001f);
        model.translate(0.0f, (float)sprite->sizeY() * 0.5f, -0.5f);
        model.rotateX(open * 60.0f - 30.0f);
        model.translate(0.0f, (float)sprite->sizeY() * -0.5f, 0.0f);
    }
    // The light where the entity stands (the red channel).
    int light = m_world.cubeLight((int)entity.position[0], (int)entity.position[1], (int)entity.position[2], 0, 0);
    // The player, 2026-12-06: chests "turning black". A piece whose own block is filled (a chest seated
    // against a ledge, a fitting sunk in a floor) read that block's light, which is none. It takes
    // the light of the open air over or beside it instead.
    if (light < 24 && m_world.getBlock((int)entity.position[0], (int)entity.position[1], (int)entity.position[2], nullptr).isSolid()) {
        static constexpr int beside[][3] = {{0,0,1},{0,0,2},{1,0,1},{-1,0,1},{0,1,1},{0,-1,1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
        for (const auto &d : beside)
            light = (std::max)(light, m_world.cubeLight((int)entity.position[0] + d[0], (int)entity.position[1] + d[1],
                                                        (int)entity.position[2] + d[2], 0, 0));
    }
    plasma::Vector<4, float> color(tint[0], tint[1], tint[2], light / 255.0f * tint[3]);
    // The lamps (50, 51) are drawn at full light.
    if ((entity.type == StaticObjectStreetLight || entity.type == StaticObjectFireStreetLight) &&
        (!surveyHearth || town_depths::fireBurning(entity.unused38,entity.active)))
        color[3] = 1.0f;
    if (waystone && entity.active) color[3] = 1.0f; // a lit waystone shows its own light
    // Patch 712 (the player: "the rune shape in the stone doesn't even light up at all either to show it's activated"):
    // a dungeon place's woken part shines in its floor's vein colour, breathes motes and lights the ground round it.
    if (poiWoken) {
        // The floor's theme (town_depths::lookOf's deal), remembered for the last floor asked.
        struct Seen { int x = -1, y = 0, salt = 0, count = 0, floor = -1, look = 0; };
        static Seen seen;
        const int floor = (entity.unused38 >> 12) & 15;
        if (Zone *home = m_world.zone(int(entity.position[0]) / BlocksPerZone, int(entity.position[1]) / BlocksPerZone)) {
            const int dealt = town_depths::dealSalt(home->m_depthPlan);
            if (home->m_depthTownX >= 0 && (seen.x != home->m_depthTownX || seen.y != home->m_depthTownY || seen.salt != dealt ||
                                            seen.count != home->m_depthPlan.count || seen.floor != floor)) {
                seen.x = home->m_depthTownX; seen.y = home->m_depthTownY; seen.salt = dealt;
                seen.count = home->m_depthPlan.count; seen.floor = floor;
                seen.look = deep_floors::themeOf(deep_floors::townKey(seen.x, seen.y, seen.salt), floor, seen.count);
            }
        }
        const auto &theme = deep_floors::themes[std::clamp(seen.look, 0, deep_floors::Count - 1)];
        const plasma::Vector<4, float> vein(theme.vein[0] / 255.f, theme.vein[1] / 255.f, theme.vein[2] / 255.f, 1.f);
        color = plasma::Vector<4, float>((std::min)(1.6f, .55f + vein[0] * 1.2f), (std::min)(1.6f, .55f + vein[1] * 1.2f),
                                         (std::min)(1.6f, .55f + vein[2] * 1.2f), 1.0f);
        if (distanceSquared < 56.f * 56.f)
            standing::idle(*this, entity.position, vein, (std::max)(1.2f, float(entity.size[2])), m_frameMilliseconds);
    }
    m_shader->setAlpha(distanceSquared > fadeStart * fadeStart
                           ? 1.0f - (sqrt(distanceSquared) - fadeStart) / (fadeEnd - fadeStart)
                           : 1.0f);
    m_shader->setMatrices(model, view, projection);
    m_shader->setMaterialColor(color);
    // Only the four regional lamps' panes or gills use these bright albedos.
    const float strength=regionalLamp?std::clamp((1.f-tint[3])*2.4f,0.f,1.f):0.f;
    if(strength>0.f)m_shader->setLampGlass({strength,.66f,8.f,23.f});
    sprite->draw();
    if(strength>0.f)m_shader->setLampGlass({0,0,0,0});
    if(wollay::isTravelCamp(entity) && wollay::campRole(entity)==wollay::Kettle && stew::portions(entity.occupantId) &&
       distanceSquared<36.f*36.f && m_cubeSprite && sprite->sizeX()==24 && sprite->sizeY()==24 && sprite->sizeZ()==14) {
        // Follow the existing lid and the two one-voxel-deep enamel cups on its serving board.
        auto voxel=[&](float x,float y,float z,float sx,float sy,float sz) {
            auto piece=model;piece.translate(x,y,z);
            piece.scale(sx/m_cubeSprite->sizeX(),sy/m_cubeSprite->sizeY(),sz/m_cubeSprite->sizeZ());
            m_shader->setMatrices(piece,view,projection);m_cubeSprite->draw();
        };
        if(stew::ready(entity.occupantId,stew::clock(m_world.m_day,m_world.m_time))) {
            const bool onion=(entity.occupantId&3)==stew::Onion;
            m_shader->setMaterialColor({onion?.86f:.64f,onion?.48f:.39f,.15f,color[3]});
            for(int i=0;i<stew::portions(entity.occupantId);++i)voxel(12.f+i*6.f,19.f,4.02f,2.f,1.f,.18f);
        } else {
            m_shader->setMaterialColor({.68f,.69f,.66f,color[3]});
            const float phase=float(static_cast<unsigned>(m_world.getClock())%1600u)/1600.f;
            for(int i=0;i<2;++i) {
                const float t=std::fmod(phase+.5f*i,1.f);
                const float width=.12f+std::sin(t*3.14159f)*1.05f;
                voxel(11.f+t*1.7f,10.f,13.4f+t*5.f,width,width,width*.74f);
            }
        }
        m_shader->setMaterialColor(color);
    }
    if(m_player && plasma::Vector<3,float>(entity.position-m_player->m_entityData.position).squaredLength()<16.f) {
        const Item *piece=nullptr;
        float work=0.f;
        if(m_player->m_fieldWorkingProgress>=0.f && m_player->m_fieldWorkingProgress<1.f &&
           entity.type==fieldcraft::benchType(m_craftingFormula.workstationRequired) && !m_craftingFormula.ingredients.empty()) {
            auto *bench=fieldcraft::benchFor(m_world,*m_player,m_craftingFormula.workstationRequired);
            if(bench && bench->position[0].raw==entity.position[0].raw && bench->position[1].raw==entity.position[1].raw &&
               bench->position[2].raw==entity.position[2].raw) {
                work=m_player->m_fieldWorkingProgress;
                piece=&m_craftingFormula.ingredients.front().item;
            }
        }
        const auto &last=m_player->m_fieldWorkFinishedPosition;
        if(!piece && entity.type==m_player->m_fieldWorkFinishedStation && m_player->m_fieldWorkFinishedAt!=-1 &&
           static_cast<unsigned>(m_world.getClock())-static_cast<unsigned>(m_player->m_fieldWorkFinishedAt)<1150u &&
           last[0].raw==entity.position[0].raw && last[1].raw==entity.position[1].raw && last[2].raw==entity.position[2].raw)
            piece=&m_player->m_fieldWorkFinishedItem;
        auto *part=piece?m_world.m_spriteManager.itemSprite(piece):nullptr;
        if(part && part->sizeX() && part->sizeY() && part->sizeZ()) {
            plasma::Matrix<float> placement;
            placement.identity();
            placement.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),
                                float(entity.position[2])+entity.size[2]+.035f);
            placement.rotateZ(float(entity.rotation*90)+8.f*std::sin(work*3.14159265f));
            const float size=.72f/float((std::max)({part->sizeX(),part->sizeY(),part->sizeZ()}));
            placement.scale(size,size,size);
            placement.translate(-part->sizeX()*.5f,-part->sizeY()*.5f,0.f);
            m_shader->setMatrices(placement,view,projection);
            part->draw();
        }
    }
    if(wollay::isTravelCamp(entity) && wollay::campRole(entity)==wollay::Tent && entity.occupantId) {
        struct Tie {int bit;const char *file;float x,y,width,turn;};
        static const Tie ties[]={
            {wollay::Snowshoes,"snowshoes",-1.45f,-1.35f,.93f,-18.f},
            {wollay::ShadeCloth,"waterskin",1.46f,1.28f,.85f,21.f},
            {wollay::SpareLead,"lead",1.46f,-1.35f,.64f,-8.f},
            {wollay::GuidePennant,"pennant",-1.47f,1.36f,.93f,-15.f}
        };
        static const std::array<int,4> slots=[] {
            std::array<int,4> found{};
            for(int i=0;i<4;++i)found[i]=nova::modelSlot("zz-nova-fieldcraft",std::string(98,'z')+"-camp-"+ties[i].file+".cub",-1);
            return found;
        }();
        for(int i=0;i<4;++i) {
            if(!(entity.occupantId&ties[i].bit) || slots[i]<0)continue;
            auto *piece=m_world.m_spriteManager.sprite(slots[i]);
            if(!piece || piece->sizeX()<=0)continue;
            const float fit=ties[i].width/piece->sizeX();
            model.identity();
            model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),float(entity.position[2]));
            model.rotateZ(float(entity.rotation*90));
            model.translate(ties[i].x,ties[i].y,0.f);model.rotateZ(ties[i].turn);
            model.scale(fit,fit,fit);model.translate(-piece->sizeX()*.5f,-piece->sizeY()*.5f,0.f);
            m_shader->setMatrices(model,view,projection);piece->draw();
        }
        return;
    }
    if(mine>=0) {
        // A cutting sample, the dish cooked with it and a clipped bundle of its
        // herb. These are the same item sprites the shopper receives in hand.
        const float top=float(entity.position[2])+scale*sprite->sizeZ();
        constexpr float positions[][2]={{-1.32f,.07f},{-.06f,-.13f},{1.28f,.07f}};
        constexpr float widths[]={.89f,.73f,.91f};
        for(int sample=0;sample<=mine_counter::Meal;++sample) {
            auto actual=fieldcraft::catalogItem(mine_counter::item(mine,sample));
            auto *goods=m_world.m_spriteManager.itemSprite(&actual);
            if(!goods || !goods->sizeX() || !goods->sizeY() || !goods->sizeZ())continue;
            const float fit=widths[sample]/float((std::max)({goods->sizeX(),goods->sizeY(),goods->sizeZ()}));
            model.identity();model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),top);
            model.rotateZ(float(entity.rotation*90));model.translate(positions[sample][0],positions[sample][1],0.f);
            model.rotateZ(sample==0?-19.f:sample==1?11.f:0.f);
            model.scale(fit,fit,fit);model.translate(-goods->sizeX()*.5f,-goods->sizeY()*.5f,0.f);
            m_shader->setMatrices(model,view,projection);goods->draw();
        }
        return;
    }
    if(wollay::roadOffice(entity.unused38) && (entity.unused38&255)==wollay::Wayhouse &&
       entity.occupantId>=1 && entity.occupantId<=5) {
        const int site=(entity.unused38>>8)&1;
        auto drawOnShelf=[&](Sprite *piece,float across,float length) {
            if(!piece || !piece->sizeX() || !piece->sizeY() || !piece->sizeZ())return;
            model.identity();model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),
                float(entity.position[2])+scale*sprite->sizeZ());
            model.rotateZ(float(entity.rotation*90));model.translate(across,0,0);
            float fit=length/float((std::max)({piece->sizeX(),piece->sizeY(),piece->sizeZ()}));
            model.scale(fit,fit,fit);model.translate(-piece->sizeX()*.5f,-piece->sizeY()*.5f,0);
            m_shader->setMatrices(model,view,projection);piece->draw();
        };
        Item seal;seal.category=ItemCategoryMaterial;seal.id=MaterialItemOrb;seal.modifier=wollay::CargoMark|(site<<4)|wollay::Seal;
        drawOnShelf(m_world.m_spriteManager.itemSprite(&seal),-.88f,.70f);
        auto *food=m_world.m_spriteManager.sprite(site?SpritePumpkinMuffin:SpriteSoupGinseng);
        for(int i=0;i<int(entity.occupantId)-1;++i)drawOnShelf(food,-.30f+i*.41f,.43f);
    }
    if(entity.unused38==(wollay::RoadOfficeTag|wollay::CargoCache) && !entity.occupantId) {
        const auto plan=wollay::crownPlan(m_world.m_generationSeed,m_world.m_livingGeography);
        Item load;load.category=ItemCategoryMaterial;
        load.id=static_cast<unsigned char>(wollay::roadParcels[wollay::Freight-1].item);
        load.modifier=wollay::stampedCargo(plan,0,wollay::Freight);
        if(auto *casework=m_world.m_spriteManager.itemSprite(&load)) {
            if(casework->sizeX()>0) {
                const float fit=1.36f/casework->sizeX();
                model.identity();
                model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),
                                float(entity.position[2])+scale*sprite->sizeZ()*.76f);
                model.rotateZ(float(entity.rotation*90+8));model.scale(fit,fit,fit);
                model.translate(-casework->sizeX()*.5f,-casework->sizeY()*.5f,0.f);
                m_shader->setMatrices(model,view,projection);casework->draw();
            }
        }
    }
    if(entity.unused38==(wollay::RoadOfficeTag|wollay::Supply) && entity.occupantId>=1 && entity.occupantId<=4) {
        auto *bottle=m_world.m_spriteManager.sprite(SpriteLifePotion);
        if(bottle && bottle->sizeX()>0 && bottle->sizeY()>0 && bottle->sizeZ()>0) {
            const float fit=.65f/float((std::max)({bottle->sizeX(),bottle->sizeY(),bottle->sizeZ()}));
            for(int i=0;i<int(entity.occupantId)-1;++i) {
                model.identity();
                model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),
                    float(entity.position[2])+scale*sprite->sizeZ()*.86f);
                model.rotateZ(float(entity.rotation*90));model.translate((i-1)*.51f,.06f,0);
                model.scale(fit,fit,fit);model.translate(-bottle->sizeX()*.5f,-bottle->sizeY()*.5f,0);
                m_shader->setMatrices(model,view,projection);bottle->draw();
            }
        }
    }
    if(wollay::roadOffice(entity.unused38) && (entity.unused38&255)==wollay::Council && (entity.occupantId&7)==5) {
        const float surface=float(entity.position[2])+scale*sprite->sizeZ();
        for(int origin=0;origin<2;++origin) {
            Item seal;seal.category=ItemCategoryMaterial;seal.id=MaterialItemOrb;
            seal.modifier=wollay::CargoMark|(origin<<4)|wollay::Seal;
            auto *paper=m_world.m_spriteManager.itemSprite(&seal);
            if(!paper || paper->sizeX()<=0 || paper->sizeY()<=0 || paper->sizeZ()<=0)continue;
            model.identity();model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),surface);
            model.rotateZ(float(entity.rotation*90));model.translate(origin?.38f:-.38f,origin?.08f:-.08f,0.f);
            const float fit=.72f/(std::max)({paper->sizeX(),paper->sizeY(),paper->sizeZ()});
            model.scale(fit,fit,fit);model.rotateZ(origin?9.f:-12.f);model.translate(-paper->sizeX()*.5f,-paper->sizeY()*.5f,0.f);
            m_shader->setMatrices(model,view,projection);paper->draw();
        }
        return;
    }
    if(entity.unused38==wollay::orders::PantryDish || entity.unused38==wollay::orders::WorkshopBarrel) {
        const bool cask=entity.unused38==wollay::orders::WorkshopBarrel;
        auto *goods=m_world.m_spriteManager.sprite(cask?SpriteBarrel:SpriteMushroomSpit);
        if(goods && goods->sizeX()) {
            model.identity();model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),
                                             float(entity.position[2])+scale*sprite->sizeZ());
            model.rotateZ(float(entity.rotation*90)+(cask?8.f:-23.f));model.translate(-.23f,.1f,0.f);
            const float fit=(cask?1.04f:.73f)/float((std::max)({goods->sizeX(),goods->sizeY(),goods->sizeZ()}));
            model.scale(fit,fit,fit);model.translate(-goods->sizeX()*.5f,-goods->sizeY()*.5f,0);
            m_shader->setMatrices(model,view,projection);goods->draw();
        }
        return;
    }
    if(entity.unused38==country::Receiver && entity.occupantId>0) {
        auto *wrap=m_world.m_spriteManager.sprite(nova::modelSlot("zzz-nova-motion","30-market-wrap.cub",SpriteSack));
        if(wrap && wrap->sizeX()>0)for(int i=0;i<(std::min)(3,int(entity.occupantId));++i) {
            model.identity();model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),float(entity.position[2]));
            model.rotateZ(float(entity.rotation*90));model.translate(-.81f+.50f*(i%2),-.20f+.33f*(i/2),scale*12);
            model.rotateZ(float(5-12*i));const float f=.47f/wrap->sizeX();model.scale(f,f,f);
            model.translate(-wrap->sizeX()*.5f,-wrap->sizeY()*.5f,0);m_shader->setMatrices(model,view,projection);wrap->draw();
        }
        return;
    }
    if(freight::fixture(entity.unused38)) {
        const float top=float(entity.position[2])+scale*sprite->sizeZ();
        const auto show=[&](Sprite *asset,float x,float y,float size,float turn) {
            if(!asset || asset->sizeX()<=0 || asset->sizeY()<=0 || asset->sizeZ()<=0)return;
            model.identity();model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),top);
            model.rotateZ(float(entity.rotation*90));model.translate(x,y,0.f);
            const float fit=size/float((std::max)({asset->sizeX(),asset->sizeY(),asset->sizeZ()}));
            model.scale(fit,fit,fit);model.rotateZ(turn);model.translate(-asset->sizeX()*.5f,-asset->sizeY()*.5f,0.f);
            m_shader->setMatrices(model,view,projection);asset->draw();
        };
        static const std::string scales=std::string(50,'z')+"-freight-scales.cub";
        const int axis=nova::modelSlot("zz-nova-fieldcraft",scales,-1);
        if(axis>=0)show(m_world.m_spriteManager.sprite(axis),-.64f,0,.93f,0);
        const int signature=int(entity.occupantId);
        if(!signature && entity.unused38!=freight::Outlet)return;
        const int family=signature>0?(signature-1)&7:int(wollay::landAt(m_world.m_generationSeed,int(entity.position[0]),int(entity.position[1]),true,true).biome);
        const int stacks=signature>0?std::clamp((signature-1)/8,1,3):1;
        const auto lot=wollay::tradingCargo(wollay::Biome(family<=4?family:0))[2];
        Item cargo;cargo.category=ItemCategoryMaterial;cargo.id=static_cast<unsigned char>(lot.item);cargo.material=static_cast<unsigned char>(lot.material);
        cargo.modifier=freight::stamp(0,0);cargo.formulaCategory=family+1;
        auto *goods=m_world.m_spriteManager.itemSprite(&cargo);
        for(int i=0;i<stacks;++i)show(goods,.17f+float(i%2)*.55f,float(i/2)*.32f-.14f,.51f,float(9-i*11));
        return;
    }
    if(wollay::cargoDisplay(entity.unused38)) {
        const auto manifest=wollay::tradingCargo(wollay::Biome(entity.unused38&7));
        const float surface=float(entity.position[2])+scale*sprite->sizeZ();
        for(int i=0;i<3;++i) {
            const auto &lot=manifest[2+i];
            Item sample;sample.category=ItemCategoryMaterial;sample.id=static_cast<unsigned char>(lot.item);
            sample.material=static_cast<unsigned char>(lot.material);
            auto *goods=m_world.m_spriteManager.itemSprite(&sample);
            if(!goods || goods->sizeX()<=0 || goods->sizeY()<=0 || goods->sizeZ()<=0)continue;
            model.identity();model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),surface);
            model.rotateZ(float(entity.rotation*90));model.translate(float(i-1)*.94f,0.f,0.f);
            const float fit=.78f/float((std::max)({goods->sizeX(),goods->sizeY(),goods->sizeZ()}));
            model.scale(fit,fit,fit);model.rotateZ(float(i*16-12));model.translate(-goods->sizeX()*.5f,-goods->sizeY()*.5f,0.f);
            m_shader->setMatrices(model,view,projection);goods->draw();
        }
        return;
    }
    if(wollay::isTravelCamp(entity) && wollay::campRole(entity)==wollay::Keepsake) {
        Item specimen;
        if(!wollay::campSpecimen(entity,specimen))return;
        auto *find=m_world.m_spriteManager.itemSprite(&specimen);
        if(!find || find->sizeX()<=0 || find->sizeY()<=0 || find->sizeZ()<=0)return;
        // Mount the very item the owner deposited, using the seat height and
        // opening of the regional fitting. The original item remains in the
        // host's camp inventory; the full model derives from its display bits.
        float deck=12.f,room=.63f;
        switch(entity.type) {
            case StaticObjectFlowerBox1:deck=9.f;room=.59f;break;
            case StaticObjectBeachUmbrella:deck=6.f;room=.56f;break;
            case StaticObjectStoneTable:deck=5.f;room=.50f;break;
            case StaticObjectVase2:deck=6.f;room=.61f;break;
        }
        int baseVoxel=0;
        for(;baseVoxel<find->sizeZ();++baseVoxel) {
            bool occupied=false;
            for(int y=0;y<find->sizeY() && !occupied;++y)for(int x=0;x<find->sizeX();++x) {
                if(!find->isEmpty(&find->voxel(x,y,baseVoxel),find->m_showMarkers)){occupied=true;break;}
            }
            if(occupied)break;
        }
        if(baseVoxel==find->sizeZ())return;
        model.identity();
        model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),
                        float(entity.position[2])+scale*deck);
        model.rotateZ(float(entity.rotation*90)-9.f);
        const int span=(std::max)(find->sizeX(),find->sizeY());
        const float fit=(std::min)(entity.size[0]*room/float(span),
                                   entity.size[0]*.76f/float(find->sizeZ()-baseVoxel));
        model.scale(fit,fit,fit);
        model.translate(-find->sizeX()*.5f,-find->sizeY()*.5f,-float(baseVoxel));
        m_shader->setMatrices(model,view,projection);
        find->draw();
        return;
    }
    if (!wollay::isHome(entity) || wollay::homeTier(entity)!=2 || !wollay::occupiedDisplay(entity)) return;
    if (wollay::homeRole(entity)==wollay::Trophy) {
        Item display;
        display.category=ItemCategoryMaterial;
        display.id=MaterialItemSpirit;
        display.material=static_cast<unsigned char>(wollay::exhibited(entity));
        Sprite *spirit=m_world.m_spriteManager.itemSprite(&display);
        if (!spirit || !spirit->sizeX()) return;
        model.identity();
        model.translate(float(m_drawOriginX+entity.position[0]),float(m_drawOriginY+entity.position[1]),
                        float(entity.position[2])+entity.size[0]*sprite->sizeZ()/sprite->sizeX()+0.1f);
        float itemScale=1.f/spirit->sizeX();
        model.scale(itemScale,itemScale,itemScale);
        model.translate(-spirit->sizeX()*0.5f,-spirit->sizeY()*0.5f,0.f);
        m_shader->setMatrices(model,view,projection);
        spirit->draw();
    } else if (wollay::homeRole(entity)==wollay::Berth) {
        int race=wollay::exhibited(entity);
        // Alpha's isPet table covers rideable pets. A berth can also hold
        // non-riding companions such as eggs, fish and the luminous moth.
        if (race>RaceBlowfish && race!=RaceMammothCalf && race!=RaceLumenMoth) return;
        static std::unique_ptr<Creature> display;
        if (!display || display->m_entityData.race!=race) {
            display.reset(new Creature(-52088));
            display->m_entityData.race=race;
            fillAppearance(display->m_entityData.race,display->m_entityData.appearance,nullptr);
        }
        display->m_entityData.position=entity.position;
        display->m_entityData.position[1]=entity.position[1]-2.f;
        display->m_entityData.position[2]=entity.position[2]+display->m_entityData.appearance.size[2]*0.5f;
        display->m_drawnPosition=display->m_entityData.position;
        display->m_drawnRotation=plasma::Vector<3,float>(0.f,0.f,160.f);
        display->m_animationState.addSprites(m_shader,view,projection,&m_world.m_spriteManager,m_frameMilliseconds,
                                            color,m_drawOriginX,m_drawOriginY,0,nullptr);
    }
}

// The shape is drawRisingCubeRing's, the cubes arcing over (the pulse eight times slower).
void GameController::drawArcingCubeShell(const plasma::Vector<3, Fixed> &position,
                                         const plasma::Vector<4, float> &startColor,
                                         const plasma::Vector<4, float> &endColor, int time,
                                         const plasma::Matrix<float> &view, const plasma::Matrix<float> &projection,
                                         float radius, float scale, int count)
{
    for (int i = 0; i < count; i++) {
        float progress = (float)((time + i * 443) % 2000) / 2000.0f;
        float arc = (float)(progress * 3.141592653589793);
        float height = cos(arc) * radius;
        float distance = sin(arc) * radius;
        float fade = (progress - 0.5f) * 2.0f;
        float pulse = cos((float)(i * 13 + (float)(time / 8 % 500) / 500.0f * 2.0f * 3.141592653589793));
        float size = (pulse * 0.5f + 1.0f) * scale * (1.0f - fade * fade);
        float angle = (float)(((float)i / 10.0f + (float)(time % 10000) * 0.0001f) * 2.0f * 3.141592653589793);
        m_shader->setMaterialColor(startColor * (1.0f - progress) + endColor * progress);

        plasma::Matrix<float> model;
        model.identity();
        model.translate(plasma::Vector<3, float>(cos(angle) * distance, sin(angle) * distance, height));
        model.translate((float)(m_drawOriginX + position[0]), (float)(m_drawOriginY + position[1]), (float)position[2]);
        model.rotateX(progress * 40.0f);
        model.rotateY(progress * 30.0f);
        model.rotateZ(progress * 10.0f);
        model.scale(size, size, size);
        model.translate((float)m_cubeSprite->sizeX() * -0.5f, (float)m_cubeSprite->sizeY() * -0.5f,
                        (float)m_cubeSprite->sizeZ() * -0.5f);
        m_shader->setMatrices(model, view, projection);
        m_cubeSprite->draw();
    }
}

bool GameController::isCameraAtFocus()
{
    // Wheel zoom and obstruction recovery interpolate in floating point. The
    // player can be well inside their own face without ever reaching exact zero.
    return m_actualCameraDistance <= .48f;
}

}

#include "GuildBoardView.inl"
#include "GuildMenuView.inl" // 2.2.11
#include "CompassBand.inl"
#include "SkillTreeView.inl" // 2.2.18: the skill book (key X) and its per-frame work
// What the retired camp card (CampActionMenu.inl) brought in for the views below.
#include "cube/NovaDialogMenu.h"
#include "cube/WollayControls.h"
#include "cube/FieldSightings.h"
#include "cube/CountryCircuits.h"
#include "cube/ScarThreshold.h"
#include "cube/widgets/InventoryWidget.h"
#include "CookGiveView.inl" // 2.2.11: a village cook's give slot
#include "VigilObjects.inl"
#include "VigilPanels.inl"
#include "WaystoneView.inl" // patch 712: the waystone menu and the teleport
#include "ArenaView.inl" // patch 740: the colosseum's screen, challenge card and banners
#include "CookingPotView.inl" // 2.2.223: the cooking pot screen
#include "SeaShipsView.inl" // 2.2.12: ship wheels, the helm line and the shipwright's yard
#include "NovaUiFeel.inl" // 2.2.39: the fantasy notices and the low-life atmosphere
