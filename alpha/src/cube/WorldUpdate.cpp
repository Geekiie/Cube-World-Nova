#include "cube/ChargeTravel.h"
#include "HookSwing.h"
#include "cube/NearbyFixtures.h"
#include "cube/CoinDrop.h"
#include "cube/WollayGrovePortal.h"
#include "cube/StaticFit.h"   // patch 729
#include "cube/WollayLegends.h"
#include "cube/PlaytestSlay.h"
#include "cube/FallingStars.h"
#include "cube/CaravanEscort.h"
#include "cube/CavernWorksites.h"
#include "cube/DragonFlight.h"
#include "cube/ReefResidents.h"
#include "cube/FoeBolt.h"
#include "cube/FoeSpawns.h"
#include "cube/FoeRest.h" // 2.2.222: a traveler's kills stay down a day and until the traveler leaves
#include "cube/BodyReach.h"
#include "cube/BodyFit.h" // patch 753: a big body's round, fitted footprint
#include "cube/MountTravel.h"
#include "cube/BoomerangFlight.h"
#include "cube/GalleryAttention.h"
#include "cube/TownWorkTiming.h"
#include "cube/StillwaterFerry.h"
#include "cube/AnglersBook.h"
#include "cube/RedWatch.h"
#include "cube/ParticleIds.h"
#include "cube/Fieldcraft.h"
#include "cube/Mycology.h"
#include "MoonGoods.h"
#include "SneakMeter.h"
#include "MoonFerry.h"
#include "cube/WollaySky.h"
#include "cube/QuestScenarios.h"
#include "cube/TravelRemedies.h"
#include "cube/CookingMeal.h" // 2.2.223
#include "cube/Venom.h"       // patch 748: poison that hurts, and the brewed potions (Elixirs.h)
#include "cube/WollayLands.h"
#include "cube/WollayCrown.h"
#include "cube/TownGuild.h"
#include "cube/ArenaGames.h"
#include "cube/SettlementVoices.h" // patch 731: an audience with a capital's king or queen
#include "cube/GuildSurveyFinds.h"
#include "cube/WollayOldVoices.h"
#include "cube/AncientLayers.h"
#include "cube/TravelCamp.h"
#include "cube/TravelerIdentity.h"
#include "cube/RegionalFreight.h"
#include "Nova.h"
#include "cube/LivingCompanions.h"
#include "cube/BankAndHearth.h" // 2.2.39: the pet mat's supper deepens the bond
#include "cube/CoopConcord.h" // 2.2.40: co-op concords
#include "cube/LivingLegacy.h"
#include "cube/PartyDowned.h"
#include "cube/Lifeways.h"
#include <filesystem>
#include <fstream>
#include "cube/CompanionBite.h"
#include "cube/RaidPost.h"
#include "cube/WollayEcology.h"
#include "cube/WollayPilgrims.h"
#include "cube/TravelingCanvas.h"
#include "cube/WollayResidents.h"
#include "cube/WollayWard.h"
#include "cube/WollayLandGeneration.h"
#include "cube/TownDepths.h"
#include "cube/VigilRuntime.h"
#include "cube/VigilCombat.h"
#include "cube/VigilCombatPlan.h"
#include "cube/VigilReach.h"
#include "cube/VigilDelivery.h"
#include "cube/VigilSip.h"
#include "cube/VigilRoster.h"
#include "DepthRun.h"
#include "cube/WollayScar.h"
#include "RealmPlan.h"
#include "cube/Abyss.h" // 2.2.39 the Abyss
#include "cube/EndlessTower.h" // 2.2.40 the Endless Tower
#include "cube/WollayHeights.h"
#include "cube/ChoirBird.h"
#include "cube/IslandRookery.h"
#include "cube/AirWays.h"
#include "cube/WollayHome.h"
#include "cube/WorldDimensions.h"
#include "cube/WollayFishArt.h"
#include "cube/GroundItemSurvey.h"
#include "cube/WonderNights.h"
#include "cube/NightRoster.h"
#include "cube/NightTrace.h"
#include "cube/WorldStepTiming.h"
#include "cube/Field.h"
// Per-tick world simulation moves creatures and projectiles and handles collisions with terrain and zone objects.
#include "cube/WorldBlocks.h"
#include "cube/WollayCaves.h"
#include "cube/CinderCrossing.h"
#include "cube/WollayDungeonState.h"
#include "cube/Animation.h"
#include "cube/Noise.h"
#include "cube/BuffPacket.h"
#include "cube/SmokeCover.h"
#include "BombBurst.h"
#include "BroodEgg.h"
#include "cube/BytesIO.h"
#include "cube/CampTents.h"
#include "cube/FurnitureModels.h"
#include "cube/CombatBehavior.h"
#include "cube/CompanionBehavior.h"
#include "cube/LookAtPlayerBehavior.h"
#include "cube/MeadowFeeding.h"
#include "cube/RandomWalkBehavior.h"
#include "cube/RaceIds.h"
#include "cube/SequentialBehavior.h"
#include "cube/HitPacket.h"
#include "cube/Interaction.h"
#include "cube/TalkHold.h"
#include "cube/TownRumors.h" // 2.2.15
#include "cube/ShoreSense.h"
#include "cube/MerchantBrowse.h"
#include "CrossingStock.h"
#include "cube/NightService.h"
#include "cube/IdleWatch.h" // 2.2.18
#include "cube/RestSeat.h"
#include "cube/DropSelection.h"
#include "cube/ReachableDrops.h" // 2.2.18
#include "cube/SpellCraft.h" // 2.2.18
#include "cube/SkillTreeWorld.h"
#include "cube/MageSchools.h" // 2.2.19
#include "cube/SpellSounds.h"
#include "cube/CrownShop.h"
#include "cube/Region.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include "cube/StatCurves.h"
#include "cube/ImpactFracture.h"
#include "cube/Spawn.h"
#include "cube/Zone.h"
#include "cube/Creature.h"
#include "cube/CombatCombos.h"
#include "cube/Sprite.h"
#include "cube/SpriteIds.h"
#include <math.h>
#include <chrono>

#include "cube/CountryLedger.h"
#include "CountrySurvey.inl"
#include "StreetWatch.inl"
#include "cube/SmithTempers.h"
#include "cube/StormWeather.h"
#include "cube/BombScenery.h"   // patch 712: a bomb clears trees, rocks and a layer of ground
#include "cube/OreMining.h"
#include "cube/CrackedWalls.h"
#include "cube/SpiritFolio.h"
#include "cube/InnRegister.h"
#include "cube/CavernRefrain.h"
#include "cube/HouseDoors.h"
#include "cube/WindowPane.h"   // patch 732: lattice windows stop bodies and shots
#include "cube/WindowRuns.h"
#include "cube/WindowRule.h"   // patch 737: what counts as a window (WindowPanes.inl)
#include "cube/NpcCalm.h"      // patch 732: a townsperson who cannot get through stands instead of shuffling
#include "cube/CookOrders.h"
#include "cube/SupplyRuns.h"
#include "cube/KitchenSlip.h"
#include "cube/CombatMoves.h"
#include "cube/SkillTreeFx.h" // 2.2.18 skill trees
#include "cube/FarmPlots.h"
#include "cube/CropRipening.h"
#include "cube/FoeTactics.h"   // 2.2.18: foe::pendingStagger for the telegraphed strikes
#include "cube/FoeTelegraph.h"
#include "cube/FoeCries.h"
#include "cube/PackCall.h"
#include "cube/TalentRelay.h"
#include "cube/CrabStrike.h"
#include "cube/FoeSpeed.h"     // 2.2.18b: each enemy's own pace
#include "cube/FleePace.h"     // patch 714: what runs away runs slower than a traveler walks
#include "cube/TravelWays.h"   // 2.2.40: river boats, portage, wagon rides, hidden ways
#include "cube/StreamPush.h"   // patch 766: a river's flow carries what swims or wades in it
#include "SeaShips.inl"

namespace cube {
#include "SmokeCover.inl"
namespace petrify {
static void send(Creature &foe,const Creature::Buff &effect,ServerUpdates &out) {
    BuffPacket p{};
    p.sourceId=p.targetId=foe.m_id;
    p.buff=effect;
    out.buffs.push_back(p);
}

void impact(World &w,Creature &caster,Creature &foe,int rank,int hop,ServerUpdates &out) {
    if(foe.m_entityData.hostilityType!=HostilityEnemy)return;
    if(w.m_client) {
        // Report every landed link, including a lethal one. Only the host
        // can validate a fallen enemy as a point along this cast.
        BuffPacket p{};
        p.sourceId=p.buff.sourceId=caster.m_id;
        p.targetId=foe.m_id;
        p.buff.type=Cast;
        p.buff.visualId=static_cast<unsigned short>(hop);
        p.buff.timeRemaining=rank;
        out.buffs.push_back(p);
        return;
    }
    if(foe.m_entityData.hp<=0.f)return;
    const auto b=effect<Creature::Buff>(caster.m_id,rank,foe.isBoss() || foe.m_foe.markedBoss);
    foe.setBuff(b);
    if(b.visualId){foe.clearPath();stop(foe);}
    send(foe,b,out);
}

// A local host takes guests' requests from out, a dedicated server from
// incoming. Never forward the raw request to a client or put it on a foe.
static void receive(World &w,ServerUpdates &packets,ServerUpdates &out) {
    for(auto i=packets.buffs.begin();i!=packets.buffs.end();) {
        if(i->buff.type!=Cast){++i;continue;}
        const auto msg=*i;
        i=packets.buffs.erase(i);
        auto *caster=w.creatureByID(msg.sourceId);
        auto *foe=w.creatureByID(msg.targetId);
        const int hop=msg.buff.visualId,rank=msg.buff.timeRemaining;
        if(!caster || caster->m_id!=msg.buff.sourceId || caster->m_downState ||
           caster->m_entityData.hostilityType!=HostilityPlayer || caster->m_entityData.hp<=0.f ||
           caster->m_entityData.classType!=ClassMage || caster->m_entityData.specialization!=skill_tree::SpecEarth ||
           rank<0 || rank>2 || hop>rank)continue;
        const auto now=unsigned(w.getClock());
        const bool alive=foe && foe->m_entityData.hp>0.f;
        auto at=caster->sightPosition();
        if(alive) {
            if(foe->m_entityData.hostilityType!=HostilityEnemy || !skill_tree::foeOf(w,*caster,foe))continue;
            at=foe->sightPosition();
        } else if(!caster->m_petrifyTrail || !caster->m_petrifyTrail->recent(msg.targetId,now,at))continue;
        auto &gate=caster->m_skillCooldowns[skill_tree::tid(skill_tree::TkPetrify)];
        auto line=[&](const auto &a,const auto &b,float reach){return w.inRange(a,b,true,reach);};
        if(!path(caster->m_petrifyTrail).advance(msg.targetId,now,hop,rank,gate,
                                               caster->sightPosition(),at,line))continue;
        if(alive)impact(w,*caster,*foe,rank,hop,out);
    }
}
} // namespace petrify
plasma::Vector<2,float> World::riverCurrent(const plasma::Vector<3,Fixed> &position) {
    const int wx=int(position[0]),wy=int(position[1]);
    auto *waterZone=zone(wx/256,wy/256);
    if(!m_livingGeography || !waterZone)return {0.f,0.f};
    float dx=0.f,dy=0.f;int tx,ty,floor;
    if(waterZone->m_cavernLandscape && town_depths::locate(*this,position,tx,ty,floor)) {
        const auto water=town_depths::environmentAt(*waterZone,floor,wx,wy);
        if(water.flow) {dx=water.currentX;dy=water.currentY;}
    } else if(waterZone->riverWater(wx,wy)) {
        auto grade=[&](int x,int y){auto *f=getField(x,y);return f?float(f->m_groundZ):float(position[2]);};
        dx=grade(wx-5,wy)-grade(wx+5,wy);dy=grade(wx,wy-5)-grade(wx,wy+5);
        // Follow the long axis of the wet footprint. A steep bank can
        // dominate the raw terrain gradient and push a swimmer ashore.
        float xx=0.f,xy=0.f,yy=0.f;
        for(int b=-9;b<=9;b+=3)for(int a=-9;a<=9;a+=3) {
            auto *bankZone=zone((wx+a)/256,(wy+b)/256);
            if(!bankZone || !bankZone->riverWater(wx+a,wy+b))continue;
            xx+=a*a;xy+=a*b;yy+=b*b;
        }
        if(std::fabs(xx-yy)+std::fabs(xy)>1.f) {
            const float angle=.5f*std::atan2(2.f*xy,xx-yy);
            float tx=std::cos(angle),ty=std::sin(angle);
            if(dx*tx+dy*ty<0.f){tx=-tx;ty=-ty;}
            dx=tx;dy=ty;
        } else {
            const float length=std::hypot(dx,dy);
            if(length>.01f){dx/=length;dy/=length;}
        }
    }
    return {dx,dy};
}

#include "WindowPanes.inl"   // patch 732: finds the window openings of loaded zones
#include "CookingMeal.inl" // 2.2.223: the cooking pot's meal (before the remedies, which read its bits)
#include "Elixirs.inl"        // patch 748: the brewed potions at work (before the remedies, which grant them)
#include "TravelRemedies.inl"
#include "FoeTelegraph.inl" // 2.2.18: enemy telegraphs, strikes and stun windows (host)
namespace wollay {
bool atCompanionFire(World &world, const Creature &owner)
{
    return fireWithin(world,owner.m_entityData.position,5.f,nullptr);
}
bool fireWithin(World &world, const plasma::Vector<3,Fixed> &p, float radius, plasma::Vector<3,Fixed> *fire)
{
    const int cx = int(p[0]) / 8, cy = int(p[1]) / 8, reach = int(radius) / 8 + 1;
    float nearest = radius * radius + .01f;
    bool found = false;
    for (int x = cx - reach; x <= cx + reach; ++x)
        for (int y = cy - reach; y <= cy + reach; ++y)
            if (auto *objects = world.getCellObjects(x, y))
                for (const auto &entry : *objects) {
                    if (!entry.object || entry.object->type != StaticObjectCampfire) continue;
                    const float d = plasma::Vector<3,float>(entry.object->position - p).squaredLength();
                    if (d < nearest && world.canTouch(p,*entry.object,radius+.1f)) { nearest = d; found = true; if (fire) *fire = entry.object->position; }
                }
    return found;
}
bool sharesHearth(World &world,Creature &guest,const plasma::Vector<3,Fixed> &where,float reach) {
    auto *objects=world.getCellObjects(int(where[0])/8,int(where[1])/8);
    if(!objects)return false;
    for(const auto &entry:*objects)
        if(entry.object && entry.object->type==StaticObjectCampfire && entry.object->position==where)
            return world.canTouch(guest.sightPosition(),*entry.object,reach);
    return false;
}
bool companionFire(World &world, const Creature &owner, plasma::Vector<3,Fixed> &fire)
{
    return fireWithin(world, owner.m_entityData.position, 5.f, &fire);
}

// 2.2.39: where the companion is walking now, for its bond's tallies and its memory of places.
// The same tests as a slime's journey (a real hollow under rock, the firelands or a lava rim, rain
// in the open, a night ridge), plus the country itself. Sampled every five seconds, never more.
static SlimeForm trailPlace(World &world, Creature &pet, int &places, bool sailing)
{
    places = 0;
    const auto &p = pet.m_entityData.position;
    const int x = int(p[0]), y = int(p[1]), z = int(p[2]);
    Field *field = world.getField(x, y);
    if (!field) return SlimeForm::Young;
    const float surface = world.terrainHeight(x, y, nullptr);
    const auto land = landAt(world.m_generationSeed, x, y, world.m_compactSettlements, world.m_livingGeography);
    const int country = int(night::countryOf(int(land.biome), field->temperature, field->humidity, field->firelands));
    static const int seen[] = {SeenMeadow, SeenDesert, SeenJungle, SeenCold, SeenSavanna, SeenDeadlands, SeenMarsh, SeenSpores};
    if (country >= 0 && country < 8 && z + 5 >= surface) places |= seen[country];
    if (sailing) places |= SeenSea;
    if (z + 5 < surface && world.getBlock(x, y, z, nullptr).blockType() == BlockAir) {
        for (int dz = 1; dz <= 40; ++dz) {
            const int roof = world.getBlock(x, y, z + dz, nullptr).blockType();
            if (roof == BlockAir) continue;
            if (roof == BlockRock || roof == BlockGround || roof == BlockSolid || roof == BlockGrass ||
                roof == BlockSand || roof == BlockSnow) { places |= SeenDeep; return SlimeForm::Crystal; }
            break;
        }
        return SlimeForm::Young;
    }
    if (field->firelands > .4f) { places |= SeenFirelands; return SlimeForm::Volcanic; }
    const bool night = world.getTime() >= 20 * MarketHour || world.getTime() < 5 * MarketHour;
    const bool open = !ecology::sheltered(world, x, y, z) && !wagonCover(world, p);
    if (open && wardRaining(world.m_generationSeed, world.m_day, world.getTime(), x, y)) return SlimeForm::Storm;
    if (open && night && z >= 56) {
        constexpr int bearings[][2] = {{48,0},{0,48},{-48,0},{0,-48},{34,34},{-34,-34}};
        int lower = 0;
        for (const auto &d : bearings)
            if (z - world.terrainHeight(x + d[0], y + d[1], nullptr) >= 12.f && ++lower >= 3) {
                places |= SeenRidge; return SlimeForm::Celestial;
            }
    }
    // The country's own weather and ground lean a little too: snow and ice toward geode,
    // desert and ash toward cinder, the open grass and the marsh toward storm.
    if (country == night::Cold) return SlimeForm::Crystal;
    if (country == night::Desert || country == night::Dead) return SlimeForm::Volcanic;
    if (country == night::Savanna || country == night::Marsh) return SlimeForm::Storm;
    return SlimeForm::Young;
}

static void observeJourney(World &world, Creature &pet, Item &item)
{
    const auto &p = pet.m_entityData.position;
    const int x = int(p[0]), y = int(p[1]), z = int(p[2]);
    Field *field = world.getField(x, y);
    if (!field) return;
    const float surface = world.terrainHeight(x, y, nullptr);
    const bool below=z+5<surface;
    if(below && !(item.formulaCategory & memoryBit(SlimeForm::Crystal,SlimeMemory::Journey)) &&
       world.getBlock(x,y,z,nullptr).blockType()==BlockAir) {
        // A hollow beneath rock or soil counts. A shop cellar and a roofed
        // town counter do not teach the same memory.
        for(int dz=1;dz<=40;++dz) {
            const int roof=world.getBlock(x,y,z+dz,nullptr).blockType();
            if(roof==BlockAir)continue;
            if(roof==BlockRock || roof==BlockGround || roof==BlockSolid || roof==BlockGrass ||
               roof==BlockSand || roof==BlockSnow)
                rememberSlime(item,SlimeForm::Crystal,SlimeMemory::Journey);
            break;
        }
    }
    if(!(item.formulaCategory & memoryBit(SlimeForm::Volcanic,SlimeMemory::Journey))) {
        bool hot=field->firelands>.4f;
        if(below && !hot) {
            // A pet can learn at the dry rim of a real lava pool. Scan the
            // bank at paw height, keeping decorative walls and buried ore out.
            constexpr int bearings[][2]={{0,0},{2,0},{0,2},{-2,0},{0,-2}};
            for(const auto &d:bearings) {
                for(int dz=-2;dz<=0;++dz) {
                    const int sx=x+d[0],sy=y+d[1],sz=z+dz;
                    if(isCaveLava(world.getBlock(sx,sy,sz,nullptr)) &&
                       world.getBlock(sx,sy,sz+1,nullptr).blockType()==BlockAir &&
                       world.interactionLine(pet.sightPosition(),{Fixed(sx)+.5f,Fixed(sy)+.5f,Fixed(sz)+1.16f},5.f)){
                        hot=true;break;
                    }
                }
                if(hot)break;
            }
        }
        if(hot)rememberSlime(item,SlimeForm::Volcanic,SlimeMemory::Journey);
    }
    if(z+3<surface) return;
    const bool stormMissing=!(item.formulaCategory&memoryBit(SlimeForm::Storm,SlimeMemory::Journey));
    const bool night=world.getTime()>=20*MarketHour || world.getTime()<5*MarketHour;
    const bool starsMissing=night && !(item.formulaCategory&memoryBit(SlimeForm::Celestial,SlimeMemory::Journey));
    const bool wet=stormMissing && wardRaining(world.m_generationSeed,world.m_day,world.getTime(),x,y);
    if((!wet && !starsMissing) || ecology::sheltered(world,x,y,z) || wagonCover(world,p)) return;
    if(wet) rememberSlime(item,SlimeForm::Storm,SlimeMemory::Journey);
    if(!starsMissing || z<56) return;

    // A ridge overlooks land to either side. Check several bearings so an
    // open valley at a high world Z isn't mistaken for a hilltop. A sky
    // island above the natural landscape shares the same unobstructed view.
    constexpr int bearings[][2]={{48,0},{34,34},{0,48},{-34,34},{-48,0},{-34,-34},{0,-48},{34,-34}};
    int lower=0;
    for(const auto &d:bearings) {
        if(z-world.terrainHeight(x+d[0],y+d[1],nullptr)>=12.f && ++lower>=3) {
            rememberSlime(item,SlimeForm::Celestial,SlimeMemory::Journey);
            break;
        }
    }
}

// The original body, face and bounce are retained. These are Alpha sprite IDs,
// identical in the client and headless server catalogues.
static int fittedCrest(SlimeForm form)
{
    static const int crests[]={-1,
        nova::modelSlot("wollay-quests","zz-travel-facet.cub",SpriteIceCrystal),
        nova::modelSlot("wollay-quests","zz-travel-coal.cub",SpriteGolemEmberHand),
        nova::modelSlot("wollay-quests","zz-travel-storm.cub",SpriteCloud02),
        nova::modelSlot("wollay-quests","zz-travel-star.cub",SpriteStars)};
    return crests[int(form)];
}

SlimeForm fittedSlimeForm(const Creature &pet)
{
    const auto &animal=pet.m_entityData;
    if(animal.hostilityType!=HostilityPet || !animal.ownerId || !slimeRace(animal.race))return SlimeForm::Young;
    for(int i=1;i<=int(SlimeForm::Celestial);++i)
        if(animal.appearance.tailModel==fittedCrest(SlimeForm(i)))return SlimeForm(i);
    return SlimeForm::Young;
}

static void dressSlime(Creature &pet, SlimeForm form)
{
    auto &look=pet.m_entityData.appearance;
    look.tailModel=fittedCrest(form);
    if (form!=SlimeForm::Young) {
        const auto &crest=slimeCrest(form);
        look.tailScale=crest.scale;
        look.tailPosition={0.f,crest.forward,crest.height};
        look.tailRotation=pet.m_bondReturning?-14.f:0.f;
    }
}

SlimeForm companionForm(World &world,const Creature &pet) {
    const auto &animal=pet.m_entityData;
    if (animal.hostilityType!=HostilityPet) return SlimeForm::Young;
    if (!slimeRace(animal.race)) {
        // 2.2.39: a trail pet's variant lives only in its owner's replicated pet item.
        const auto *keeper=world.creatureByID(animal.ownerId);
        if (!keeper || keeper->m_companionId!=pet.m_id) return SlimeForm::Young;
        const auto &item=keeper->m_entityData.equipment.pet;
        return item.id==animal.race ? trailVariant(item) : SlimeForm::Young;
    }
    const auto *owner=world.creatureByID(animal.ownerId);
    // During streaming a guest can receive the fitted pet before its owner.
    // Its replicated crest suffices to light the model, never to grant a buff.
    if (!owner || owner->m_companionId!=pet.m_id)
        return world.m_client?fittedSlimeForm(pet):SlimeForm::Young;
    const auto &item=owner->m_entityData.equipment.pet;
    return item.id==animal.race ? slimeForm(item) : SlimeForm::Young;
}

// Both partners must have engaged the same nearby enemy. The existing hit and
// buff paths deliver the effects to both clients on a dedicated world.
static void showBond(World &world,Creature &owner, Creature &pet, Creature &foe, SlimeForm form, ServerUpdates &out)
{
    using Point=plasma::Vector<3,Fixed>;
    using Vec=plasma::Vector<3,float>;
    using Color=plasma::Vector<4,float>;
    const Color colors[]={Color(.86f,.71f,.41f,.9f),Color(.49f,.85f,.97f,1),Color(1,.39f,.12f,1),
                          Color(.63f,.63f,1,1),Color(.95f,.83f,.47f,1)};
    const Color tint=colors[int(form)];
    const Point start=pet.sightPosition();
    auto emit=[&](Point position,int type,float size,Color color,Vec drift,int count){
        ServerUpdates::ParticlePacket p;
        p.position=position;p.type=type;p.size=size;p.spread=.09f;p.count=count;
        p.color=color;p.acceleration=drift;out.particles.push_back(p);
    };
    Vec toward(foe.sightPosition()-start);toward[2]=0;
    toward=toward.squaredLength()>.01f?toward/toward.length():Vec(0,1,0);
    const Vec side(-toward[1],toward[0],0);
    if(form==SlimeForm::Crystal || form==SlimeForm::Young) {
        // Facets close on the threatened side of the two bodies. A trained
        // ordinary pet gives its shield to the owner only.
        for(Creature *ally:{&owner,&pet}) {
            if(ally==&pet && form==SlimeForm::Young)continue;
            for(int i=-1;i<=1;++i) {
                const Vec rib=toward*(i==0?.84f:.55f)+side*(i*.55f);
                emit(ally->sightPosition()+Point(rib),ParticleLitCube,i==0?.22f:.15f,
                     tint,rib*.35f+Vec(0,0,.9f),3);
            }
        }
    } else if(form==SlimeForm::Volcanic) {
        const Point impact=foe.sightPosition();
        const Vec path(impact-start);
        for(int i=0;i<6;++i) {
            const float t=i/6.f;
            emit(start+Point(path*t+Vec(0,0,1.8f*4*t*(1-t))),ParticleFire,.10f+.11f*t,tint,{0,0,.6f},2);
        }
        emit(impact,ParticleFire,.27f,tint,toward*1.3f+Vec(0,0,1.4f),6);
        emit(impact,ParticleLitCube,.13f,{.24f,.13f,.10f,1},side*.8f+Vec(0,0,1.1f),5);
    } else if(form==SlimeForm::Storm) {
        for(Creature *ally:{&owner,&pet}) {
            const Point finish=ally->m_entityData.position+Point(0,0,.26f);
            const Vec path(finish-start);
            for(int i=1;i<=4;++i) {
                const float kick=(i==4?0.f:(i%2?.56f:-.29f));
                emit(start+Point(path*(i*.25f)+side*kick),ParticleGlow,i==4?.17f:.11f,
                     tint,toward*(i==4?2.f:.25f),2);
            }
            emit(finish+Point(side*.42f),ParticleGlow,.085f,{.81f,.88f,1,1},toward*-1.6f,3);
        }
    } else if(form==SlimeForm::Celestial) {
        for(Creature *ally:{&owner,&pet}) {
            if(ally->m_entityData.hp>=ally->maxHP())continue;
            const Point crown=ally->sightPosition();
            for(const Vec &ray:{side,side*-1.f,toward,toward*-1.f})
                emit(crown+Point(ray*.62f+Vec(0,0,.65f)),ParticleGlow,.13f,tint,
                     ray*-.58f+Vec(0,0,-.75f),2);
            emit(crown,ParticleLitCube,.085f,{1,.91f,.65f,1},{0,0,.52f},4);
        }
    }
    // A real ford can answer a crest, but a foot on dry rock cannot splash.
    // Crystal leaves fragments, ember steams, storm gives the wet edge a
    // brief fork, and starlight settles over its healed companion.
    if(form!=SlimeForm::Young) {
        const Point foot=pet.m_entityData.position-Point(0,0,pet.m_entityData.appearance.size[2]*.5f);
        const auto b=toBlock(foot);
        for(int down=-1;down<=3;++down) {
            const int height=b[2]-down;
            const auto &ground=world.getBlock(b[0],b[1],height,nullptr);
            if(ground.blockType()==BlockAir)continue;
            if(world.getBlock(b[0],b[1],height+1,nullptr).blockType()!=BlockAir)break;
            const bool wet=ground.blockType()==BlockWater;
            ServerUpdates::ParticlePacket effect;
            effect.position={Fixed(b[0])+.5f,Fixed(b[1])+.5f,Fixed(height)+1.08f};
            effect.color=tint;effect.count=4;effect.spread=.50f;effect.size=.11f;
            effect.type=ParticleLitCube;effect.acceleration={.08f,0,1.22f};
            if(form==SlimeForm::Volcanic) {
                effect.type=wet?ParticleLeaf:ParticleFire;
                if(wet)effect.color={.76f,.78f,.75f,.66f};
                effect.acceleration={.12f,.06f,1.3f};effect.count=6;
            } else if(form==SlimeForm::Storm || form==SlimeForm::Celestial) {
                effect.type=ParticleGlow;effect.size=.075f;
                effect.acceleration={.03f,0,form==SlimeForm::Celestial?.38f:1.05f};
            }
            out.particles.push_back(effect);
            if(wet) {
                auto circle=effect;circle.type=ParticleFishingRipple;circle.count=1;
                circle.spread=0;circle.size=form==SlimeForm::Crystal?.86f:.56f;
                circle.acceleration={0,0,0};circle.color={.63f,.83f,.87f,.72f};
                out.particles.push_back(circle);
            }
            break;
        }
    }
    ServerUpdates::SoundPacket call;
    call.position=Vec(start); call.sound=form==SlimeForm::Volcanic?SoundFireball:
        form==SlimeForm::Young?SoundShieldSwing:form==SlimeForm::Crystal?SoundManashield:
        form==SlimeForm::Storm?SoundChannelHit:SoundMagic02;
    call.pitch=form==SlimeForm::Crystal?1.48f:form==SlimeForm::Storm?1.28f:form==SlimeForm::Volcanic?.76f:1.f;
    call.volume=.33f; out.sounds.push_back(call);
}
static Creature *sharedOpponent(World &world,Creature &owner,Creature &pet)
{
    if(calledPet(pet) || pet.m_bondReturning || pet.m_entityData.hp<pet.maxHP()*.28f || owner.m_entityData.currentAbility==AbilityRidePet ||
       legacy::phase(owner)==legacy::Wounded)return nullptr;
    auto eligible=[&](long long id)->Creature* {
        auto *foe=id?world.creatureByID(id):nullptr;
        if(!foe || foe->m_entityData.hostilityType!=HostilityEnemy || foe->m_entityData.hp<=0 ||
           !world.isHostile(&owner,foe))return nullptr;
        const bool foughtOwner=foe->m_aggro.count(owner.m_id) ||
            (foe->m_opponentId==owner.m_id && owner.m_aggro.count(id));
        if(!foughtOwner || !world.interactionLine(pet.sightPosition(),foe->sightPosition(),8.f))return nullptr;
        return foe;
    };
    if(auto *foe=eligible(pet.m_opponentId))return foe;
    // A pet which has just reached the fight has no prior contact of its own.
    if(auto *foe=eligible(owner.m_opponentId))return foe;
    for(const auto &contact:owner.m_hitCounts)
        if(auto *foe=eligible(contact.first))return foe;
    for(const auto &contact:owner.m_aggro)
        if(auto *foe=eligible(contact.first))return foe;
    return nullptr;
}

static void observeBond(World &world, Creature &owner, Creature &pet, Creature *foe, SlimeForm form,
                        float ownerBefore,float petBefore,float foeBefore)
{
    static const wchar_t *path=_wgetenv(L"NOVA_FIELD_SURVEY");
    static unsigned rows=0;
    if(!path || !*path || rows>=12000)return;
    static std::ofstream log;
    if(!log.is_open()) {
        log.open(std::filesystem::path(std::wstring(path)+L".companion-actions.tsv"),std::ios::app);
        if(!log)return;
        log.seekp(0,std::ios::end);
        if(log.tellp()==0)log<<"tick_ms\tsim_ms\tform\towner\tpet\tfoe\towner_before\towner_after\tpet_before\tpet_after\tfoe_before\tfoe_after\towner_tempo\tpet_tempo\towner_ward\tpet_ward\n";
    }
    auto active=[&](Creature &actor,int type) {
        const auto *buff=actor.findBuff(type);
        return buff && buff->sourceId==pet.m_id && buff->timeRemaining>0?buff->timeRemaining:0;
    };
    log<<GetTickCount64()<<'\t'<<world.getClock()<<'\t'<<int(form)<<'\t'<<owner.m_id<<'\t'<<pet.m_id
       <<'\t'<<(foe?foe->m_id:0)<<'\t'<<ownerBefore<<'\t'<<owner.m_entityData.hp<<'\t'<<petBefore
       <<'\t'<<pet.m_entityData.hp<<'\t'<<foeBefore<<'\t'<<(foe?foe->m_entityData.hp:0)
       <<'\t'<<active(owner,BuffTempoBoost)<<'\t'<<active(pet,BuffTempoBoost)
       <<'\t'<<active(owner,BuffBulwark)<<'\t'<<active(pet,BuffBulwark)<<'\n';
    log.flush();
    ++rows;
}

static void bondedAction(World &world, Creature &owner, Creature &pet, SlimeForm form,
                         ServerUpdates *out, std::set<Zone *> &changed)
{
    Creature *foe=sharedOpponent(world,owner,pet);
    const float ownerBefore=owner.m_entityData.hp,petBefore=pet.m_entityData.hp;
    if(!foe || (form==SlimeForm::Celestial && ownerBefore>=owner.maxHP() && petBefore>=pet.maxHP())) {
        observeBond(world,owner,pet,nullptr,form,ownerBefore,petBefore,0);
        return;
    }
    const float foeBefore=foe->m_entityData.hp;
    if(out) showBond(world,owner,pet,*foe,form,*out);
    if (form == SlimeForm::Crystal || form == SlimeForm::Storm) {
        Creature::Buff buff;
        buff.sourceId = pet.m_id;
        buff.type = form == SlimeForm::Crystal ? BuffBulwark : BuffTempoBoost;
        buff.strength = form == SlimeForm::Crystal ? .75f : 1.25f;
        buff.timeRemaining = 2400;
        world.applyBuff(&owner, buff, out);
        world.applyBuff(&pet, buff, out);
    } else {
        HitPacket hit;
        hit.attackerId = pet.m_id;
        if (form == SlimeForm::Volcanic) {
            hit.targetId = foe->m_id;
            hit.position = foe->m_entityData.position;
            hit.damage = (std::max)(1.f, pet.attackPower() * .7f);
            world.applyHit(hit, out, &changed);
        } else if (form == SlimeForm::Celestial) {
            for (Creature *ally : {&pet, &owner}) {
                if (ally->m_entityData.hp >= ally->maxHP()) continue;
                hit.targetId = ally->m_id;
                hit.position = ally->m_entityData.position;
                hit.damage = -ally->maxHP() * .045f;
                world.applyHit(hit, out, &changed);
            }
        }
    }
    observeBond(world,owner,pet,foe,form,ownerBefore,petBefore,foeBefore);
}

// Character equipment is written by its owning client. The server supplies the
// meal, day and animal at the kettle; the original hearth uses this same path.
// False means that the realm handshake is still in flight and can be retried.
bool recordCompanionMeal(World &world,Creature &owner,long long animal,int race,int food,
                         const plasma::Vector<3,Fixed> &feet,int day)
{
    if (&owner!=world.m_localPlayer || owner.m_companionId!=animal || !animal) return true;
    auto &item=owner.m_entityData.equipment.pet;
    if (item.id!=race || (!trailPet(item) && !recordsSlime(item))) return true;
    // 2.2.39: a supper shared at the fire deepens the bond (once a night counts in full) and
    // the dish leans a trail pet toward the matching way of life.
    {
        const bool first=openBond(item) && item.spirits[BondMealSlot].level!=day+1;
        if(first) item.spirits[BondMealSlot].level=day+1;
        if(first) {
            addBond(item,15);
            if(trailPet(item) && trailVariant(item)==SlimeForm::Young) tallyPath(item,slimeMeal(food),12);
        }
    }
    if (trailPet(item)) {item.formulaCategory|=TrailMark|SharedMeal;return true;}
    const int history=item.formulaCategory;
    const auto oldForm=slimeForm(item);
    rememberSlime(item, slimeMeal(food), SlimeMemory::Meal);
#ifndef CUBE_SERVER
    if (oldForm==SlimeForm::Young && slimeForm(item)!=oldForm && nova::active(nova::FieldRecord)) {
        // Wait for the owning character's world handshake before stamping a new bond.
        // The owning client can retry a delivered kettle portion when its seal is ready.
        unsigned realm[4]{},traveler[4]{};
        bool bound=true;
        // Nova's callback result is numeric. A 32-bit word plus one fits
        // exactly; zero means the character/world handshake is outstanding.
        for (int part=0;part<8 && bound;++part) {
            double word=nova::fire(nova::FieldRecord,0,{&world,&owner,nullptr,nullptr},
                {{"record","bond-origin"},{"layer",part}});
            bound=word>=1.0 && word<=4294967296.0 && word==std::floor(word);
            if (bound) (part<4?realm:traveler)[part%4]=static_cast<unsigned>(word-1.0);
        }

        if (!bound) {
            item.formulaCategory=history;
            return false;
        }
        if (!rememberOrigin(item,realm,traveler,int(feet[0]),int(feet[1]),int(feet[2]),day))
            item.formulaCategory=history;
    }
#endif
    return true;
}

void updateCompanionBond(World &world, Creature &pet, int elapsed, ServerUpdates *out, std::set<Zone *> &changed)
{
    if (pet.m_entityData.hostilityType != HostilityPet ||
        pet.m_entityData.hp <= 0 || elapsed <= 0) return;
    Creature *owner = world.creatureByID(pet.m_entityData.ownerId);
    if (!owner || owner->m_companionId != pet.m_id || owner->m_entityData.hp <= 0) return;
    Item &item = owner->m_entityData.equipment.pet;
    if ((!recordsSlime(item) && !trailPet(item)) || item.id != pet.m_entityData.race) return;
    const int clock = world.getClock();
    const float distance = plasma::Vector<3,float>(pet.m_entityData.position - owner->m_entityData.position).squaredLength();
    // 2.2.39: the bond grows with plain time spent together on the road (a point every half
    // minute in company), a pet-mat supper, and records the country the two have seen. Only the
    // owner's client writes its own pet item; the rare replicated changes follow its equipment.
    if (owner == world.m_localPlayer && distance <= 144.f) {
        if (clock / 30000 != (clock - elapsed) / 30000 && owner->m_entityData.currentAbility != AbilitySleep)
            addBond(item, 1);
        if (clock / 5000 != (clock - elapsed) / 5000) {
            int places = 0;
            const SlimeForm path = trailPlace(world, pet, places, owner->m_entityData.currentAbility == AbilitySailBoat);
            notePlace(item, places);
            if (trailPet(item) && trailVariant(item) == SlimeForm::Young) tallyPath(item, path, 1);
        }
        static long long matPet = 0;
        static int matClock = 0;
        for (const auto &buff : pet.m_buffs)
            if (buff.type == EatingAtMat && buff.timeRemaining > MatMealMs - 700 &&
                (matPet != pet.m_id || clock - matClock > 6000 || clock < matClock)) {
                matPet = pet.m_id; matClock = clock;
                addBond(item, 10);
            }
    }
    if(trailPet(item)) {
        if(owner==world.m_localPlayer && distance<=144.f && clock/500!=(clock-elapsed)/500) {
            const auto &p=pet.m_entityData.position;
            followTracks(item,int(p[0]),int(p[1]));
            const auto &a=owner->m_entityData;
            if(distance<=16.f && a.currentAbility==AbilityEat && a.timeSinceAbility>=400 &&
               a.actionItem.category==ItemCategoryConsumable && atCompanionFire(world,*owner))
                recordCompanionMeal(world,*owner,pet.m_id,pet.m_entityData.race,a.actionItem.id,pet.m_entityData.position,world.m_day);
        }
        // 2.2.39: a settled variant has its own small part in a shared fight, the same four
        // gifts a bonded slime gives (facets close, an ember nip, quick steps, starlight mending).
        const SlimeForm variant=trailVariant(item);
        if(!world.m_client && variant!=SlimeForm::Young) {
            if(distance<=144.f && clock/7000!=(clock-elapsed)/7000)
                bondedAction(world,*owner,pet,variant,out,changed);
            return;
        }
        if(!world.m_client && learnedGuard(item) && !calledPet(pet) && !pet.m_bondReturning && pet.m_entityData.hp>=pet.maxHP()*.28f &&
           legacy::phase(*owner)!=legacy::Wounded && distance<=64.f && clock/7500!=(clock-elapsed)/7500) {
            auto *enemy=world.creatureByID(pet.m_opponentId);
            if(enemy && enemy->m_entityData.hp>0 && enemy->m_entityData.hostilityType==HostilityEnemy &&
               enemy->m_aggro.count(owner->m_id) && world.isHostile(owner,enemy) &&
               world.interactionLine(pet.sightPosition(),enemy->sightPosition(),8.f)) {
                Creature::Buff guard;
                guard.type=BuffBulwark; guard.sourceId=pet.m_id; guard.strength=(item.formulaCategory&GreatBeast)?.85f:.65f;
                guard.timeRemaining=(item.formulaCategory&GreatBeast)?2600:1800;
                world.applyBuff(owner,guard,out);
                if(out) showBond(world,*owner,pet,*enemy,SlimeForm::Young,*out);
            }
        }
        return;
    }
    // Alpha keeps each character's equipped and bagged pets in its character
    // save. Only their owner records observations. Normal equipment replication
    // gives the authority the same item when handling party abilities.
    if (owner == world.m_localPlayer && distance <= 144.f && clock / 500 != (clock - elapsed) / 500) {
        observeJourney(world, pet, item);
        const auto &data = owner->m_entityData;
        if (distance <= 16.f && data.currentAbility == AbilityEat && data.timeSinceAbility >= 400 &&
            data.actionItem.category == ItemCategoryConsumable && atCompanionFire(world, *owner)) {
            recordCompanionMeal(world,*owner,pet.m_id,pet.m_entityData.race,data.actionItem.id,
                                pet.m_entityData.position,world.m_day);
        }
    }
    if (!world.m_client) {
        const auto form = slimeForm(item);
        dressSlime(pet, form);
        if (form != SlimeForm::Young && distance <= 144.f && clock / 7000 != (clock - elapsed) / 7000)
            bondedAction(world, *owner, pet, form, out, changed);
    }
}
} // namespace wollay




// A zone's buildings for the clients: its coordinates and a copy of its building list.
ServerUpdates::BuildingListPacket::BuildingListPacket(const Zone &zone)
    : zone(zone.m_position),
      buildings(zone.m_buildings.begin(), zone.m_buildings.end())
{}

// Walks a box of the creature's size from `from` towards `to` in steps of at most one block (at
// most 50 blocks in all), each step one axis at a time: a step into the terrain or into a zone
// object is taken back, except that a horizontal step into the terrain may climb onto it when the
// space above is free. The way is straight when the box comes within `width` of `to` (and within
// the creature's height plus `width` vertically); otherwise the result is whether the box moved
// more than 25 blocks in all.
bool World::canWalkStraight(Creature *creature, const plasma::Vector<3, Fixed> &from,
                            const plasma::Vector<3, Fixed> &to, float width)
{
    plasma::Vector<2, float> offset(from[0] - to[0], from[1] - to[1]);
    if (offset.squaredLength() < width * width &&
        fabs((float)(from[2] - to[2])) < creature->m_entityData.appearance.size[2] + width)
        return true;

    plasma::Vector<3, Fixed> position = from;
    plasma::Vector<3, float> direction(to[0] - position[0], to[1] - position[1], 0.0f);
    if (direction.squaredLength() > 2500.0f) {
        direction.normalize();
        direction *= 50.0f;
    }
    // The number of steps: the length with a vertical part of 0.75, plus one.
    int steps = (int)(plasma::Vector<3, float>(direction[0], direction[1], 0.75f).length() + 1.0f);
    for (int i = 0; i < steps; i++) {
        // Arrived: within width horizontally (this time inclusive).
        plasma::Vector<2, float> remaining(plasma::Vector<2, Fixed>((position - to)[0], (position - to)[1]));
        if (remaining.squaredLength() <= width * width &&
            fabs((float)(position[2] - to[2])) < creature->m_entityData.appearance.size[2] + width)
            return true;

        // One block towards the target, and down.
        plasma::Vector<2, float> flat(plasma::Vector<2, Fixed>((to - position)[0], (to - position)[1]));
        plasma::Vector<3, float> step(flat[0], flat[1], 0.0f);
        if (step.squaredLength() > 0.0f)
            step.normalize();
        step[2] = -0.71f;

        for (int axis = 0; axis < 3; axis++) {
            Fixed move(step[axis]);
            position[axis] += move;
            bool climb = true;
            bool blocked = isBlocked(position, creature->m_entityData.appearance.size, false);
            if (!blocked || axis == 2) {
                // The objects of the 3 x 3 cells around the position.
                int cellX = (int)position[0] / BlocksPerObjectCell;
                int cellY = (int)position[1] / BlocksPerObjectCell;
                for (int x = cellX - 1; x <= cellX + 1; x++) {
                    for (int y = cellY - 1; y <= cellY + 1; y++) {
                        std::list<Zone::CellRecord> *objects = getCellObjects(x, y);
                        if (objects) {
                            for (std::list<Zone::CellRecord>::iterator it = objects->begin(); it != objects->end();
                                 ++it) {
                                Zone::Object *object = it->object;
                                int type = object->type;
                                if (type == StaticObjectSpikeTrap || type == StaticObjectFireTrap ||
                                    type == StaticObjectLever)
                                    continue;
                                if (creature->m_overlappedObjects.find(object) != creature->m_overlappedObjects.end())
                                    continue;
                                if ((type == StaticObjectDoor || type == StaticObjectStompTrap ||
                                     type == StaticObjectBigDoor || type == StaticObjectWindow ||
                                     type == StaticObjectGate) &&
                                    !object->active)
                                    continue;
                                // Patch 729: no deeper or taller than it is drawn (StaticFit.h).
                                plasma::Vector<3, float> size =
                                    static_fit::fitted(*static_cast<const Zone::ObjectState *>(object));
                                if (object->rotation % 2 != 0) {
                                    float swap = size[0];
                                    size[0] = size[1];
                                    size[1] = swap;
                                }
                                // Only objects ahead along the axis.
                                if ((position[axis] - object->position[axis]) * step[axis] >= 0.0f)
                                    continue;
                                const plasma::Vector<3, float> &own = creature->m_entityData.appearance.size;
                                if (position[0] + Fixed(own[0] * 0.5f) < object->position[0] - Fixed(size[0] * 0.5f) ||
                                    position[0] - Fixed(own[0] * 0.5f) >= object->position[0] + Fixed(size[0] * 0.5f))
                                    continue;
                                if (position[1] + Fixed(own[1] * 0.5f) < object->position[1] - Fixed(size[1] * 0.5f) ||
                                    position[1] - Fixed(own[1] * 0.5f) >= object->position[1] + Fixed(size[1] * 0.5f))
                                    continue;
                                if (position[2] + Fixed(own[2] * 0.5f) < object->position[2])
                                    continue;
                                if (position[2] - Fixed(own[2] * 0.5f) < object->position[2] + Fixed(size[2])) {
                                    blocked = true;
                                    break;
                                }
                            }
                        }
                        if (blocked)
                            break;
                    }
                    if (blocked)
                        break;
                }
                climb = false;
            }
            if (!blocked)
                continue;
            if (axis != 2 && climb &&
                !(creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagFish))) {
                // Climb when the box raised by 1.01 blocks is free.
                plasma::Vector<3, float> size = creature->m_entityData.appearance.size;
                plasma::Vector<3, int> low =
                    toBlock(position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 1.01f)) -
                            plasma::Vector<3, Fixed>(0.5f * size));
                plasma::Vector<3, int> high =
                    toBlock(position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 1.01f)) +
                            plasma::Vector<3, Fixed>(0.5f * size));
                bool solid = false;
                for (int x = low[0]; x <= high[0] && !solid; x++) {
                    for (int y = low[1]; y <= high[1] && !solid; y++) {
                        for (int z = low[2]; z <= high[2]; z++) {
                            if (getBlock(x, y, z, 0).isSolid())
                                solid = true;
                        }
                    }
                }
                if (!solid) {
                    Fixed halfHeight(creature->m_entityData.appearance.size[2] * 0.5f);
                    Fixed bottom = position[2] - halfHeight;
                    if (bottom.raw < 0)
                        bottom -= Fixed(1);
                    position[2] = Fixed((int)bottom) - Fixed(-1.01) + halfHeight;
                    position[2] += Fixed(1.01f);
                    continue;
                }
            }
            position[axis] -= move;
        }
    }
    plasma::Vector<3, float> moved(position - from);
    return moved.squaredLength() > 625.0f;
}

bool World::chargeMeetsHostile(Creature &attacker)
{
    const auto &body=attacker.m_entityData;
    for(const auto &entry:m_creatures) {
        Creature *other=entry.second;
        if(!other || other==&attacker || !(other->m_entityData.hp>0.f))continue;
        const auto &target=other->m_entityData;
        // Positions are body centers. Keep the original one-block allowance so
        // feet on the next stair and low-flying bodies remain within reach.
        const auto delta=target.position-body.position;
        const float verticalReach=.5f*(target.appearance.size[2]+body.appearance.size[2])+1.f;
        if(std::abs(float(delta[2]))>=verticalReach)continue;
        const float lateralReach=target.appearance.size[0]*.7f+body.appearance.size[0]+1.f;
        // Subtract in fixed-point at world coordinates, square only the local
        // difference. A faraway peer can otherwise overflow a fixed product.
        const float dx=float(delta[0]),dy=float(delta[1]);
        if(dx*dx+dy*dy<lateralReach*lateralReach && isHostile(&attacker,other))return true;
    }
    return false;
}

void World::resolveCollisions(Creature *creature)
{
    if (creature->m_entityData.hp < 0.0f)
        return;

    // A creature inside the terrain is lifted onto the block its bottom is in (plus 1.1 blocks).
    for (int attempt = 0; attempt < 1; attempt++) {
        plasma::Vector<3, float> size = creature->m_entityData.appearance.size;
        plasma::Vector<3, Fixed> position = creature->m_entityData.position;
        plasma::Vector<3, int> low = toBlock(position - plasma::Vector<3, Fixed>(0.5f * size));
        plasma::Vector<3, int> high = toBlock(position + plasma::Vector<3, Fixed>(0.5f * size));
        bool solid = false;
        for (int x = low[0]; x <= high[0]; x++) {
            for (int y = low[1]; y <= high[1]; y++) {
                for (int z = low[2]; z <= high[2]; z++) {
                    // Only loaded zones count (missing terrain would be solid).
                    if (this->zone(x / BlocksPerZone, y / BlocksPerZone) && getBlock(x, y, z, 0).isSolid())
                        solid = true;
                }
                if (solid)
                    break;
            }
            if (solid)
                break;
        }
        if (!solid)
            break;
        // A keeper knocked into the gate or a pier must not climb through
        // the ceiling. Try the same horizontal spot on its home floor, then
        // its surveyed stand, checking the entire body against live voxels.
        auto &actor=creature->m_entityData;
        if(actor.questZone[2]==wollay::ScarGuardian && actor.questZone[0]>0) {
            const auto *home=zone(actor.spawnSlot[0],actor.spawnSlot[1]);
            if(home && home->m_scarLandscape && !home->m_scarInstance &&
               home->m_scarBasin==actor.questZone[0] && home->m_scarBasin<=wollay::realms::Count) {
                for(int trial=0;trial!=2;++trial) {
                    auto stand=trial?actor.origin:position;
                    stand[2]=actor.origin[2]+Fixed(size[2]*.5f+.1f);
                    if(!getBlock(int(stand[0]),int(stand[1]),toBlock(actor.origin[2])-1,nullptr).isSolid() ||
                       isBlocked(stand,size,true))continue;
                    actor.position=stand;actor.velocity[2]=0;actor.retreat[2]=0;
                    creature->m_stepOffset=0;
                    break;
                }
                break;
            }
        }
        // Stacked mine floors have a solid ceiling. A tall sentinel embedded in
        // its flank must return to open rock below that ceiling rather than rise through it.
        if(m_livingGeography && town_depths::confinedGuardian(creature->m_entityData.questZone)) {
            plasma::Vector<3,Fixed> settled;
            if(town_depths::sentinelLanding(*this,creature->m_entityData.questZone,size,position,settled)) {
                creature->m_entityData.position=settled;creature->m_stepOffset=0;
                creature->m_entityData.velocity[2]=0;creature->m_entityData.retreat[2]=0;
            }
            break;
        }
        Fixed halfHeight(creature->m_entityData.appearance.size[2] * 0.5f);
        creature->m_entityData.position[2] =
            Fixed(toBlock(creature->m_entityData.position[2] - halfHeight)) + halfHeight;
        creature->m_entityData.position[2] += Fixed(1.1f);
        creature->m_stepOffset = 0;
    }

    // The airships: the creature's box in the airship sprite's voxels.
    for (std::map<long long, Zone::Airship *>::iterator it = m_airships.begin(); it != m_airships.end(); ++it) {
        Zone::Airship *&airship = it->second;
        if (!airship)
            continue;
        plasma::Vector<3, Fixed> position = creature->m_entityData.position;
        if (plasma::Vector<3, float>(position - airship->currentPosition).squaredLength() > 4096.0f)
            continue;
        Sprite *sprite = m_spriteManager.sprite(omen::shipSprite(airship->unused08));
        if (!sprite)
            continue;

        // From the world into the sprite: turned back about the airship's position, which is the sprite's
        // centre.
        plasma::Matrix<float> toSprite;
        toSprite.identity();
        toSprite.translate(sprite->sizeX() * 0.5f, sprite->sizeY() * 0.5f, sprite->sizeZ() * 0.5f);
        toSprite.rotateZ(-airship->currentRotation);
        toSprite.translate(plasma::Vector<3, float>(position - airship->currentPosition));
        plasma::Vector<3, float> local = toSprite * plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);

        plasma::Vector<3, float> size = creature->m_entityData.appearance.size;
        plasma::Vector<3, int> low = toBlock(plasma::Vector<3, Fixed>(local - 0.5f * size));
        plasma::Vector<3, int> high = toBlock(plasma::Vector<3, Fixed>(local + 0.5f * size));
        bool overlaps = false;
        for (int x = low[0]; x <= high[0]; x++) {
            for (int y = low[1]; y <= high[1]; y++) {
                for (int z = low[2]; z <= high[2]; z++) {
                    if (sprite->voxel(x, y, z) != plasma::Vector<3, unsigned char>(0, 0, 0))
                        overlaps = true;
                }
                if (overlaps)
                    break;
            }
            if (overlaps)
                break;
        }
        if (!overlaps)
            continue;

        // The nearest of the four places one voxel aside (+x, -x, +y, -y) where the box is free, 0.05
        // voxels clear of the voxels it overlaps.
        float nearest = -1.0f;
        plasma::Vector<3, float> target;
        bool free = true;
        for (int x = low[0] + 1; x <= high[0] + 1; x++) {
            for (int y = low[1]; y <= high[1]; y++) {
                for (int z = low[2]; z <= high[2]; z++) {
                    if (sprite->voxel(x, y, z) != plasma::Vector<3, unsigned char>(0, 0, 0))
                        free = false;
                }
                if (!free)
                    break;
            }
            if (!free)
                break;
        }
        if (free) {
            plasma::Vector<3, float> place(low[0] + 1.05f + size[0] * 0.5f, local[1], local[2]);
            float distance = (place - local).squaredLength();
            if (nearest < 0.0f || distance < nearest) {
                target = place;
                nearest = distance;
            }
        }
        free = true;
        for (int x = low[0] - 1; x <= high[0] - 1; x++) {
            for (int y = low[1]; y <= high[1]; y++) {
                for (int z = low[2]; z <= high[2]; z++) {
                    if (sprite->voxel(x, y, z) != plasma::Vector<3, unsigned char>(0, 0, 0))
                        free = false;
                }
                if (!free)
                    break;
            }
            if (!free)
                break;
        }
        if (free) {
            plasma::Vector<3, float> place(high[0] - 0.05f - size[0] * 0.5f, local[1], local[2]);
            float distance = (place - local).squaredLength();
            if (nearest < 0.0f || distance < nearest) {
                target = place;
                nearest = distance;
            }
        }
        free = true;
        for (int x = low[0]; x <= high[0]; x++) {
            for (int y = low[1] + 1; y <= high[1] + 1; y++) {
                for (int z = low[2]; z <= high[2]; z++) {
                    if (sprite->voxel(x, y, z) != plasma::Vector<3, unsigned char>(0, 0, 0))
                        free = false;
                }
                if (!free)
                    break;
            }
            if (!free)
                break;
        }
        if (free) {
            plasma::Vector<3, float> place(local[0], low[1] + 1.05f + size[1] * 0.5f, local[2]);
            float distance = (place - local).squaredLength();
            if (nearest < 0.0f || distance < nearest) {
                target = place;
                nearest = distance;
            }
        }
        free = true;
        for (int x = low[0]; x <= high[0]; x++) {
            for (int y = low[1] - 1; y <= high[1] - 1; y++) {
                for (int z = low[2]; z <= high[2]; z++) {
                    if (sprite->voxel(x, y, z) != plasma::Vector<3, unsigned char>(0, 0, 0))
                        free = false;
                }
                if (!free)
                    break;
            }
            if (!free)
                break;
        }
        if (free) {
            plasma::Vector<3, float> place(local[0], high[1] - 0.05f - size[1] * 0.5f, local[2]);
            float distance = (place - local).squaredLength();
            if (nearest < 0.0f || distance < nearest) {
                target = place;
                nearest = distance;
            }
        }
        if (nearest < 0.0f)
            continue;

        // The move, turned back into the world.
        plasma::Matrix<float> toWorld;
        toWorld.identity();
        toWorld.rotateZ(airship->currentRotation);
        creature->m_entityData.position += plasma::Vector<3, Fixed>(toWorld.transformDirection(target - local));
    }
}

// Advances the world by elapsed milliseconds: updates clocks, incoming hits and buffs, nearby zone objects and items, spawn schedules, despawning, companions, deaths, spawning, creatures and projectiles. Queues outgoing events for clients.
namespace {
enum {
    DismissedPetDeathAgeMs = 5000
};
enum {
    BlockDebrisParticleCount = 3
};
enum {
    LightRecomputeMargin = 8
};
enum {
    BombCriticalChanceDenominator = 4
};
enum {
    DungeonLootFirstRarityChanceDenominator = 20
};
enum {
    DungeonLootSecondRarityChanceDenominator = 100
};
enum {
    SpellChannelSoundPeriodMs = 200
};
enum {
    ShockwaveParticleCount = 80
};
enum {
    CloseSpellParticleCount = 20
};
enum {
    HeadbuttHitStartDivisor = 3
};
enum {
    Ability93HitStartDivisor = 5
};
enum {
    SwirlStrikeAndPerforateHitsPerStrike = 3
};
enum {
    CloseSwirlHitsPerStrike = 6
};
enum {
    VortexHitsPerStrike = 12
};
enum {
    MeleeTerrainBreakRadiusCap = 8
};
enum {
    InstantFireBuffDurationMs = 30000
};
enum {
    ManaBonusChanceDenominator = 8
};
enum {
    TeleportSearchHorizontalRadius = 4
};
enum {
    TeleportSearchMaximumHeight = 6
};
enum {
    RayMissParticleCount = 5
};
enum {
    TamenessBuffDurationMs = 5000
};
enum {
    ConsumptionSoundPeriodMs = 400
};
enum {
    RetreatRushDurationMs = 500
};
enum {
    RetreatBackpedalExemptionMs = 1000
};
enum {
    WaterSplashParticleCount = 15
};
enum {
    RollSoundRemainingTimeMs = 500
};
enum {
    BoomerangDamageStartMs = 300
};
enum {
    BoomerangSwingSoundPeriodMs = 200
};
enum {
    ArrowDustParticleCount = 4
};
enum {
    UnpoweredWaterCloudInitialAgeMs = 3000
};
enum {
    QuakePulseMs = 1000
};
enum {
    DefaultRepeatingStrikePulseMs = 250
};
enum {
    ForwardLeapStrikeWindowNumerator = 3
};
enum {
    ForwardLeapStrikeWindowDenominator = 4
};
enum {
    SleepClockAcceleration = 100
};
enum {
    // 2.2.9: Alpha's 10 made a day last 2.4 real hours; 24 makes it one real hour.
    WorldClockRate = NormalWorldClockRate
};
}

void World::releaseUnwornPet(Creature &creature) {
    if(creature.m_entityData.hostilityType!=HostilityPet)return;
    const Creature *owner=creatureByID(creature.m_entityData.ownerId);
    if(!owner || owner->m_companionId==creature.m_id ||
       (owner->m_paidGuildCompanion!=0 && owner->m_paidGuildCompanion==creature.m_id))return;
    creature.reset();
    creature.m_entityData.hp=0.f;
    creature.m_entityData.hostilityType=HostilityFriendlyNpc;
    creature.m_entityData.timeSinceAbility=DismissedPetDeathAgeMs;
    creature.m_entityData.ownerId=0;
}

// 2.2.9: the client plays Alpha's step and landing sounds for every creature it moves. Nova towns
// hold many residents behind walls and floors, and a remote walker pressed into a wall (or held by a
// server correction) kept its walking velocity, so steps sounded where nobody was seen walking; on
// approach the resident stopped to face the traveler and the steps stopped. Another creature's step
// is heard only from a body that is drawn (a head, chest or feet model), on loaded ground, within 48
// blocks of the local player, and (for the walk cycle) only while it really covers ground.
static bool audibleStep(World &w, const Creature *creature, const Creature *listener)
{
    if (!creature || !listener || creature == listener)
        return true;
    const auto &look = creature->m_entityData.appearance;
    if (look.headModel < 0 && look.chestModel < 0 && look.feetModel < 0)
        return false;
    const auto &at = creature->m_entityData.position;
    if (!w.zone(int(at[0]) / BlocksPerZone, int(at[1]) / BlocksPerZone))
        return false;
    const plasma::Vector<3, float> gap(at - listener->m_entityData.position);
    return gap.squaredLength() < 48.0f * 48.0f;
}

#include "MoonLife.inl"

void World::update(int milliseconds, ServerUpdates *outgoing, ServerUpdates *incoming)
{
    field_timing::WorldStep timing(m_clock,milliseconds);
    nova::tick(this,milliseconds,outgoing);
    timing.mark(0);
    // Sleeping players regenerate 5 % of their maximum hp per second; while anyone sleeps the time of
    // day runs ten times faster.
    bool sleeping = false;
    for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); ++it) {
        if (it->second && it->second->m_entityData.hostilityType == HostilityPlayer &&
            it->second->m_entityData.currentAbility == AbilitySleep && it->second->m_entityData.hp > 0.0f) {
            if (it->second == m_localPlayer) {
                // 2.2.18: Deep Sleeper heals faster (SkillTreeFx.h).
                m_localPlayer->m_entityData.hp += m_localPlayer->maxHP() * ((float)milliseconds * 0.001f * 0.05f) *
                                                  (1.0f + (std::max)(0.0f, skill_tree::fx(*m_localPlayer, skill_tree::FxSleep)));
                if (m_localPlayer->m_entityData.hp > m_localPlayer->maxHP())
                    m_localPlayer->m_entityData.hp = m_localPlayer->maxHP();
            }
            sleeping = true;
        }
    }
    // 2.2.40: while a traveler rides a carter's wagon the day runs twice as fast (TravelWays.h).
    const bool wagonDay = !sleeping && m_hasMarketWard && travelways::hastenClock(*this);
    const int weatherDay=m_day,weatherTime=m_time;
    m_clock += milliseconds;
    m_time += sleeping ? milliseconds * SleepClockAcceleration : milliseconds * WorldClockRate * (wagonDay ? 2 : 1);
    // A world without a name (the start menu's) stays at nine in the morning.
    if (m_name.size() == 0)
        m_time = 9 * MillisecondsPerHour;
    while (m_time > 24 * MillisecondsPerHour) {
        m_day++;
        m_time -= 24 * MillisecondsPerHour;
        clearRegionPopulationState(outgoing);
    }
    // Every ten seconds of the clock the day and the time are saved.
    if((m_clock-milliseconds)/10000!=m_clock/10000)saveClock(false);

    float elapsed = (float)milliseconds;
    float seconds = elapsed * 0.001f;
    std::list<Creature *> players;
    std::vector<long long> huntingAnimals;
    m_fieldTravelers.clear();
    std::set<Zone *> playerZones;
    // A level-2 pet egg (pet item 24) hatches (25).
    if (m_localPlayer && m_localPlayer->m_entityData.equipment.pet.category == ItemCategoryPet &&
        m_localPlayer->m_entityData.equipment.pet.id == PetItemEgg &&
        m_localPlayer->m_entityData.equipment.pet.level > 1)
        m_localPlayer->m_entityData.equipment.pet.id = PetItemTurtle;

    for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); ++it) {
        if (!it->second)
            continue;
        const auto &animal=it->second->m_entityData;
        if(m_livingGeography && !m_client && animal.hp>0 &&
           ecology::fieldHunter(animal.race,animal.hostilityType,animal.questZone[2]))
            huntingAnimals.push_back(it->first);
        // A friendly character with an empty inventory takes its spawn's (spawnSlot: zone x, zone y and
        // spawn index).
        if (it->second->m_entityData.hostilityType == HostilityFriendlyNpc &&
            it->second->m_inventory.m_inventoryTabs.empty()) {
            plasma::Vector<3, int> &home = it->second->m_entityData.spawnSlot;
            Zone *zone = this->zone(home[0], home[1]);
            if (zone && home[2] >= 0 && home[2] < (int)zone->m_spawns.size())
                it->second->m_inventory = zone->m_spawns[home[2]]->inventory;
        }
        Creature *&creature = it->second;
        if (m_livingGeography && creature->m_entityData.hostilityType==HostilityPlayer &&
            creature->m_entityData.level<crownentry::Rank) {
            auto &e=creature->m_entityData;
            const int x=surveyCoordinate(int(e.position[0]));
            const int y=surveyCoordinate(int(e.position[1]));
            if (std::max(std::abs(x),std::abs(y))<wollay::CrownWallRadius+crownentry::Rear) {
                // The interlocked grilles handle ordinary passage. An airborne crossing
                // or an old save inside the wall returns to the inhabited entrance.
                const int face=crownentry::edge(x,y);
                const int rim=((face&1)?-1:1)*(wollay::CrownWallRadius+8);
                const int lane=face==0 || face==3?5:-5;
                const auto plan=wollay::crownPlan(m_generationSeed,true);
                const auto post=wollay::crownWorld(plan,face<2?rim:lane,face<2?lane:rim);
                e.position={Fixed(post.u)+.5f,Fixed(post.v)+.5f,
                    Fixed(wollay::crownGrade(plan,post.u,post.v)+1)+Fixed(e.appearance.size[2]*.5f)};
                e.velocity[0]=e.velocity[1]=0;e.acceleration[0]=e.acceleration[1]=0;
            }
        }
        if (!m_client && m_livingGeography && outgoing && creature->m_entityData.hostilityType == HostilityPlayer &&
            (m_clock - milliseconds) / 200 != m_clock / 200)
            country_walk::sample(*this, *creature, *outgoing);
        if (!m_client && outgoing && creature->m_entityData.hostilityType==HostilityPlayer &&
            creature->m_legacySeal!=traveler::Seal{} && m_clock/30000!=(m_clock-milliseconds)/30000) {
            mineral_book::restore(*this,*creature,*outgoing);
            spirit_folio::restore(*this,*creature,*outgoing);
            angler_book::offerOnJoin(*this,*creature,*outgoing);
            legends::restoreMoonwake(*this,*creature,*outgoing);
            heights::restoreChoir(*this,*creature,*outgoing); // patch 726
            companion_bite::remind(*this,*creature,*outgoing);
            wollay::replayCampRoll(*this,*creature,*outgoing);
        }
        // A mission resident dies when nobody fights it and its mission (the zone square's record) is
        // completed.
        unsigned int residentFlags = creature->m_entityData.appearance.appearanceFlags;
        bool missionResident = (residentFlags & (1 << AppearanceFlagMissionResident)) != 0;
        bool dungeonFighter = creature->m_entityData.hostilityType == HostilityEnemy &&
                              (residentFlags & (1 << AppearanceFlagMissionLevel));
        if (dungeonFighter || (missionResident && creature->m_aggro.empty())) {
            Region::Record *record = getRecord(creature->m_entityData.spawnSlot[0] / ZonesPerSceneryRecord,
                                               creature->m_entityData.spawnSlot[1] / ZonesPerSceneryRecord);
            if (record && record->mission.kind != MissionNone && record->mission.progress == MissionCompleted &&
                (missionResident || record->mission.kind == MissionDungeon) && creature->m_entityData.hp > 0) {
                creature->m_entityData.hp = 0.0f;
                creature->m_entityData.timeSinceAbility = 0;
            }
        }
        if (creature->m_entityData.hostilityType != HostilityPlayer)
            continue;
        players.push_back(creature);
        m_fieldTravelers.push_back(creature->m_id);
        // The zones around each player stay active.
        int zoneX = (int)creature->m_entityData.position[0] / BlocksPerZone;
        int zoneY = (int)creature->m_entityData.position[1] / BlocksPerZone;
        for (int x = zoneX - 1; x <= zoneX + 1; x++) {
            for (int y = zoneY - 1; y <= zoneY + 1; y++) {
                Zone *zone = this->zone(x, y);
                if (zone)
                    playerZones.insert(zone);
            }
        }
        if (m_client)
            continue;
        // The player's region is populated once; a mission of the player's zone square starts when the
        // player comes within its influence.
        plasma::Vector<2, int> region =
            findNearestRegion((int)creature->m_entityData.position[0], (int)creature->m_entityData.position[1]);
        Region *loaded = getRegion(region[0], region[1]);
        if (loaded && !loaded->m_populated) {
            NOVA_SCOPE(PopulateRegion);
            populateRegion(region[0], region[1], outgoing);
        }
        if (!populationQueue().empty()) {
            NOVA_SCOPE(PopulateRegion);
            continuePopulation(); // 2.2.17: the region's zones, a few a step
        }
        plasma::Vector<2, int> square((int)creature->m_entityData.position[0] / BlocksPerZone / 8,
                                      (int)creature->m_entityData.position[1] / BlocksPerZone / 8);
        Region::Record *record = getRecord(square[0], square[1]);
        if (record && record->mission.kind != MissionNone && record->mission.progress == MissionNotStarted &&
            record->influence(creature->m_entityData.position[0], creature->m_entityData.position[1]) > 0.0f) {
            record->mission.progress = MissionInProgress;
            ServerUpdates::MissionPacket packet;
            packet.position = square;
            packet.mission = record->mission;
            outgoing->missions.push_back(packet);
        }
    }

    timing.mark(1);
    town_depths::watchDepths(*this,players);
    window_panes::tend(*this,players);   // patch 732
    if (!m_client) npc_calm::clock() += milliseconds;   // patch 732 (NpcCalm.h)
    // The clients' hits and buffs. While the world saves nothing (a client's copy) the outgoing lists
    // are cleared first and last.
    std::set<Zone *> changedZones;
    if(!m_client && m_livingGeography && !m_name.empty())
        town_depths::updateRuns(*this,players,*outgoing,changedZones);
    if(m_vigil && !m_client && outgoing) {
        vigil::tick(*this,players,milliseconds,*outgoing,changedZones);
        vigil::hazards(*this,players,milliseconds,*outgoing,changedZones);
    }
    if (!m_client && m_clock/5000 != (m_clock-milliseconds)/5000) {
        for (auto *zone : playerZones)
            if (zone->m_homeRestorePending) wollay::restoreHome(*this, *zone, outgoing);
    }
    if (!m_client && m_livingGeography && m_clock/105 != (m_clock-milliseconds)/105)
        wollay::moveCrownGates(*this,players,playerZones,*outgoing);
    const auto sign=m_hasMarketWard?omen::window(m_generationSeed,m_day,m_time):omen::Window{};
    if (NOVA_ON(Omen) && m_hasMarketWard && m_clock/500!=(m_clock-milliseconds)/500) {
        NOVA_SCOPE(Omen);
        for (auto *zone:playerZones) {
            const auto &f=zone->m_omen;
            if (f.kind==omen::Quiet) continue;
            bool inside=false,nearbyOmen=false,returning=false;
            for (auto *p:players) {
                const auto &pos=p->m_entityData.position;
                inside|=omen::inside(f,pos);
                if(!m_client && f.kind==omen::Fracture) {
                    if(omen::keepWindglassExit(*this,f,sign,*p))returning=true;
                }
                nearbyOmen|=(std::abs(int(pos[0])-f.x)<260 && std::abs(int(pos[1])-f.y)<260);
            }
            omen::board(*this,*zone,sign,nearbyOmen);
            if (!m_client) {
                omen::tick(*this,*zone,sign,inside,outgoing,returning);
                if (nearbyOmen) omen::particles(*zone,sign,m_clock,*outgoing);
            }
        }
    }
    const auto skyState=m_hasMarketWard ? sky::at(m_generationSeed,m_day,m_time) : sky::Sky{};
    // Rare wonders: their walkers, hearts, site keepsakes and the star-vault hum (WonderNights.inl).
    if (!m_client && m_hasMarketWard && m_clock/500!=(m_clock-milliseconds)/500)
        wonders::step(*this,players,playerZones,sign,skyState,*outgoing);
    // 2.2.9 guild scenarios: the sites, creatures and captives of posted work near travelers (QuestScenarios.inl).
    if (!m_client && m_livingGeography && m_clock/500!=(m_clock-milliseconds)/500)
        guild::scenarioStep(*this,players,*outgoing);
    // Patch 740: the colosseum's bouts and duels (ArenaGames.cpp).
    if (!m_client && m_livingGeography && m_clock/500!=(m_clock-milliseconds)/500)
        arena::step(*this,players,*outgoing);
    // 2.2.15: townspeople who know of real places out there, and their markers (TownRumors.inl).
    if (!m_client && m_livingGeography && m_clock/1000!=(m_clock-milliseconds)/1000)
        rumors::step(*this,players,*outgoing);
    // 2.2.17 (freezes): Scar lifts waiting for the zone thread to build their destination (WollayScar.cpp).
    if (!m_client)
        wollay::serviceScarPassages(*this,*outgoing);
    // 2.2.39 the Abyss: the weight below the Hush and a fallen traveler's waking (AbyssRules.inl).
    if (!m_client && m_clock/1000!=(m_clock-milliseconds)/1000)
        wollay::abyss::step(*this,players,*outgoing);
    // 2.2.40: the Endless Tower's stairs waiting for the zone thread to build their floor (EndlessTower.cpp).
    if (!m_client)
        endless_tower::step(*this,players,*outgoing);
    // 2.2.40: the hidden ways under their own skies, and the old boats on river banks (TravelWays.h).
    if (!m_client && m_hasMarketWard && m_clock/1000!=(m_clock-milliseconds)/1000)
        travelways::host(*this,players,*outgoing);
    if(!m_client && m_refrains && outgoing)town_depths::soundRefrains(*this,*outgoing);
    if (NOVA_ON(Ecology) && m_hasMarketWard && m_clock/500!=(m_clock-milliseconds)/500) {
        NOVA_SCOPE(Ecology);
        for (auto *walker:players) ecology::ambient(*this,*walker,skyState,500,*outgoing);
        if (!m_client) for (auto *z:playerZones) {
            ecology::step(*this,*z,players,skyState,*outgoing);
            if(z->m_voiceWatcher>=0)voices::turnWatcher(*this,*z,players,*outgoing);
            if(z->m_redWatch.count)redwatch::tick(*this,*z,players,skyState,*outgoing);
        }
        // 2.2.39: the deep floors' false hoards and false stairs (DepthMimics.inl).
        if (!m_client) ecology::depthMimics(*this,players,skyState,*outgoing);
    }
    if (NOVA_ON(SkySites) && !m_client && m_hasMarketWard && m_clock/500!=(m_clock-milliseconds)/500) {
        NOVA_SCOPE(SkySites);
        for (auto *siteZone:playerZones) {
            const auto &site=siteZone->m_skyFeature;
            if (site.kind==sky::Site::None) continue;
            bool occupied=false,nearby=false;
            for (const auto *traveler:players) {
                const auto &p=traveler->m_entityData.position;
                int dx=std::abs(int(p[0])-site.x),dy=int(p[1])-site.y,dz=int(p[2])-site.z;
                if (sky::nearFallVault(p,site)) {
                    nearby=true;
                    if (sky::pendulum(*this,site,skyState,*traveler,*outgoing)) occupied=true;
                    if (sky::songOpens(*this,site,skyState,*traveler,*outgoing)) occupied=true;
                }
                if(site.fracture && sky::fracture::occupies(site,int(p[0]),int(p[1]),int(p[2])))occupied=true;
                if ((site.kind==sky::Site::StarVault || site.kind==sky::Site::FallVault) &&
                    dx<=3 && dy>=-3 && dy<=2 && dz>=1 && dz<=5 && site.last>=0 && (site.last&1))occupied=true;
            }
            sky::moveWeather(*this,*siteZone,skyState,outgoing,occupied);
            if (nearby) sky::weatherParticles(*this,*siteZone,skyState,m_time,m_clock,*outgoing);
        }
    }
    if (!m_client && m_clock / 500 != (m_clock - milliseconds) / 500) {
        for (Creature *walker : players) {
            const auto &position = walker->m_entityData.position;
            int x = (int)position[0], y = (int)position[1];
            const Fixed sole=position[2]-Fixed(.5f*walker->m_entityData.appearance.size[2]);
            const int support=toBlock(sole-Fixed(.18f));
            auto &cooldowns=walker->m_skillCooldowns;
            auto previous=cooldowns.find(cinder_crossing::heatMemory);
            if (!wollay::isCaveLava(getBlock(x,y,support,nullptr))) {
                if(previous!=cooldowns.end())cooldowns.erase(previous);
                continue;
            }
            const bool scorching=previous!=cooldowns.end() && previous->second>0;
            cooldowns[cinder_crossing::heatMemory]=1200;
            HitPacket burn;
            burn.attackerId = 0;
            burn.targetId = walker->m_id;
            burn.position = position;
            // The first solid contact hisses. Remaining on the same hot bed
            // burns at the sustained rate until the traveler gets onto rock.
            burn.damage = walker->maxHP() * (scorching?.195f:.10f) * (remedies::active(*walker,remedies::Ember)?.65f:1.f) *
                          smithy::burn(walker->m_entityData.equipment) * elixir::groundWard(*walker); // patch 748
            applyHit(burn, outgoing, &changedZones);
            ServerUpdates::ParticlePacket sparks;
            sparks.position=position;
            sparks.position[2]=sole+Fixed(.10f);
            sparks.acceleration={0.f,0.f,2.8f};
            sparks.color={1.f,.42f,.075f,.85f};
            sparks.count=3;
            sparks.size=.14f;
            sparks.spread=.75f;
            outgoing->particles.push_back(sparks);
            if(m_clock/1500!=(m_clock-milliseconds)/1500) {
                ServerUpdates::SoundPacket sizzle;
                sizzle.position=sparks.position;
                sizzle.sound=SoundFireHit;
                sizzle.volume=.29f;
                sizzle.pitch=1.23f;
                outgoing->sounds.push_back(sizzle);
            }
        }
    }
    // Rare thunderstorm strikes (StormWeather.h); the clients draw them from the same schedule.
    if (!m_client && !sleeping) sky::lightning(*this,weatherDay,weatherTime,players,&changedZones,*outgoing);
    timing.mark(2);
    // The zones whose buildings changed (the build interaction).
    std::set<Zone *> buildingZones;
    // 2.2.9: the host's ore strikes (OreMining.h): a guest's queued by the local server among
    // this frame's hits, or a dedicated server's received ones, are resolved and taken out.
    if (!m_client) {
        smoke_cover::step(*this, milliseconds, *outgoing, incoming);
        petrify::receive(*this,*outgoing,*outgoing);
        if(incoming && incoming!=outgoing)petrify::receive(*this,*incoming,*outgoing);
        ore_mining::take(*this, outgoing->hits, *outgoing);
        if (incoming) ore_mining::take(*this, incoming->hits, *outgoing);
        // Patch 754: and the blows on cracked walls (CrackedWalls.h).
        cracked_walls::take(*this, outgoing->hits, *outgoing);
        if (incoming) cracked_walls::take(*this, incoming->hits, *outgoing);
    }
    // (Test harness only, PlaytestSlay.h: the blows a route test asked for. Empty in play.)
    if (!m_client)
        for (const HitPacket &asked : playtest_slay::take()) {
            if(!vigil::contact(*this,asked))outgoing->hits.push_back(asked);
            applyHit(asked, outgoing, &changedZones);
        }
    if (incoming) {
        if (!incoming->hits.empty()) {
            if (m_client)
                outgoing->hits.clear();
            for (std::list<HitPacket>::iterator hit = incoming->hits.begin(); hit != incoming->hits.end(); hit++) {
                if(!m_client && m_vigil && hit->supportRayLight>=128) {
                    const int ability=vigil::affinity::takeHand(*hit);
                    const vigil::affinity::Origin incomingHand(creatureByID(hit->attackerId),
                        creatureByID(hit->targetId),-1,ability);
                    applyHit(*hit,outgoing,&changedZones);
                } else applyHit(*hit, outgoing, &changedZones);
            }
        }
        std::list<BuffPacket> &buffs = incoming->buffs;
        if (!buffs.empty()) {
            for (std::list<BuffPacket>::iterator buff = buffs.begin(); buff != buffs.end(); buff++) {
                if (buff->buff.type==legacy::Signal || (!m_client && buff->buff.type==wollay::CalledToHeel)) continue;
                auto *recipient=creatureByID(buff->targetId);
                if(!recipient)continue;
                if(!m_client && m_vigil && buff->buff.type==BuffPoisoned &&
                   vigil::marked(recipient->m_entityData.questZone[2])) {
                    auto *source=creatureByID(buff->sourceId);
                    if(!source || buff->buff.sourceId!=buff->sourceId ||
                       !vigil::affinity::acceptsVenom(*recipient,source) ||
                       vigil::wound(*this,*recipient,source,1.f)<=0.f)continue;
                }
                recipient->setBuff(buff->buff);
            }
            if (m_client)
                outgoing->buffs.clear();
        }
    }
    // 2.2.40: the co-op concords this step's blows and parries found, and the beats of those running (CoopConcord.h).
    if (!m_client && outgoing)
        concord::step(*this, milliseconds, *outgoing, changedZones);

    // The items and objects of the zones around the players.
    for (std::set<Zone *>::iterator it = playerZones.begin(); it != playerZones.end(); it++) {
        std::list<std::vector<Zone::ZoneItem>::iterator> removedItems;
        Zone *zone = *it;
        if (NOVA_ON(ZoneSites)) {
            NOVA_SCOPE(ZoneSites);
            if (zone->m_alderBath) { local::updateSite(*this,*zone); local::tune(*this,*zone,*outgoing); }
            wollay::updatePilgrimZone(*this,*zone,*outgoing);
            wollay::turnScarShutters(*this,*zone,outgoing);
        }
        if(NOVA_ON(RoadParties) && !m_client && !zone->m_countryRoads.empty() && m_clock/900!=(m_clock-milliseconds)/900) {
            NOVA_SCOPE(RoadParties);
            country::stream(*this,*zone,outgoing);
        }
        if (NOVA_ON(ZoneSites)) {
            NOVA_SCOPE(ZoneSites);
            if(zone->m_scarVoiceFitted)wollay::soundScarWork(*this,*zone,milliseconds,*outgoing);
            town_depths::retry(*this,*zone,*outgoing);
            hill::tick(*this,*zone,milliseconds,*outgoing,changedZones);
        }
        for (std::vector<Zone::ZoneItem>::iterator item = zone->m_items.begin(); item != zone->m_items.end(); item++) {
            Zone::ZoneItem &dropped = *item;
            if (!m_client && dropped.reservationMs > 0) {
                Creature *owner=creatureByID(dropped.reservedId);
                if (!owner || strncmp(owner->m_entityData.name,dropped.reservedName,sizeof(dropped.reservedName)) ||
                    (dropped.reservationMs-=milliseconds)<=0) {
                    dropped.reservationMs=0; dropped.reservedId=0; dropped.reservedName[0]=0;
                    changedZones.insert(zone);
                }
            }
            // A wall item (category 16) clings to the first solid block beside it and faces away from it.
            if (dropped.item.category == ItemCategoryPainting) {
                plasma::Vector<3, Fixed> &position = dropped.position;
                Fixed &z = position[2];
                Fixed &y = position[1];
                Fixed &x = position[0];
                if (getBlock(x, y - 1, z, 0).isSolid()) {
                    y = Fixed((int)y) + 0.2f;
                    dropped.rotation = 180.0f;
                }
                if (getBlock(x, y + 1, z, 0).isSolid()) {
                    y = Fixed((int)y + 1) - 0.2f;
                    dropped.rotation = 0.0f;
                }
                if (getBlock(x - 1, y, z, 0).isSolid()) {
                    x = Fixed((int)x) + 0.2f;
                    dropped.rotation = 90.0f;
                }
                if (getBlock(x + 1, y, z, 0).isSolid()) {
                    x = Fixed((int)x + 1) - 0.2f;
                    dropped.rotation = 270.0f;
                }
            }
            if(dropped.hiddenTimeRemaining>0 && m_livingGeography && wollay::farm::growingCrop(dropped)) {
                const bool legacy=dropped.dropDay>=-1;
                wollay::farm::advance(dropped,*this,milliseconds);
                if(!m_client && ((legacy && dropped.dropDay< -1) || !dropped.hiddenTimeRemaining)){zone->m_modified=true;changedZones.insert(zone);}
            } else if (dropped.hiddenTimeRemaining > 0) {
                dropped.hiddenTimeRemaining -= milliseconds;
                if (dropped.hiddenTimeRemaining < 0)
                    dropped.hiddenTimeRemaining = 0;
            }
            // The item can be picked up again: a sound tells so.
            if (dropped.dropTime > 0) {
                dropped.dropTime -= milliseconds;
                if (dropped.dropTime <= 0) {
                    dropped.dropTime = 0;
                    if (!m_client) {
                        ServerUpdates::SoundPacket sound;
                        sound.position = dropped.position;
                        sound.volume = 1.0f;
                        sound.pitch = (float)rand() * 0.1f / float(RAND_MAX) + 1.0f;
                        sound.sound = dropped.item.category == ItemCategoryCoin ? SoundDropCoin : SoundDropItem;
                        outgoing->sounds.push_back(sound);
                    }
                }
            }
        }
        for (std::list<std::vector<Zone::ZoneItem>::iterator>::reverse_iterator removed = removedItems.rbegin();
             removed != removedItems.rend(); removed++)
            zone->m_items.erase(*removed);

        int index = 0;
        for (std::vector<Zone::Object>::iterator it2 = zone->m_objects.begin(); it2 != zone->m_objects.end();
             index++, it2++) {
            Zone::Object &object = *it2;
            if(object.unused38==wollay::FoundryPump) {
                if(object.transitionTime<wollay::PumpRunMs)
                    object.transitionTime=(std::min)(wollay::PumpRunMs,object.transitionTime+milliseconds);
                if(!m_client && outgoing)wollay::stepFoundryPump(*this,*zone,object,*outgoing);
                continue;
            }
            object.transitionTime += milliseconds;
            if (object.occupantId && rest_seat::usable(object) && !wollay::isHome(object) && !wollay::roadOffice(object.unused38)) {
                const rest_seat::Address address(zone->m_position[0],zone->m_position[1],index);
                Creature *occupant=creatureByID(object.occupantId);
                const bool release=!rest_seat::staying(*this,object,address,occupant);
                if (!release) {
                    rest_seat::settle(*this,object,address,*occupant);
                    // 2.2.11 (InnRooms.h): a guest who lies down in the room they rented sleeps the
                    // night out. After a few seconds in the bed the clock moves on to seven in the
                    // morning (the next day's, unless it is already early morning) and the guest
                    // wakes rested, at full health. Between seven and ten (just woken) it only rests.
                    const bool waiting=(object.unused38&wollay::inns::WaitingForParty)!=0;
                    if (!m_client && outgoing && wollay::inns::resting(object.unused38) && object.transitionTime >= 3200 &&
                        (!waiting || object.transitionTime/500!=(object.transitionTime-milliseconds)/500)) {
                        const int hour = m_time / MillisecondsPerHour;
                        const bool night=hour<7 || hour>=10;
                        const bool morning=!night || wollay::inns::allSettled(*this);
                        if (night && morning) {
                            if (hour >= 7) m_day++;
                            m_time = 7 * MillisecondsPerHour;
                            clearRegionPopulationState(outgoing);
                            saveClock(false);
                        }
                        if(!waiting || morning) {
                            if(!waiting)occupant->m_entityData.hp=occupant->maxHP();
                            if(morning) {
                                ServerUpdates::SoundPacket waking;
                                waking.sound=SoundLevelUp2;waking.pitch=1.f;waking.position=occupant->m_entityData.position;
                                waking.volume=.55f;outgoing->sounds.push_back(waking);
                                object.unused38&=~(wollay::inns::Resting|wollay::inns::WaitingForParty);
                            } else object.unused38|=wollay::inns::WaitingForParty;
                            outgoing->objects.push_back(ServerUpdates::ZoneObjectPacket(
                                plasma::Vector<3,int>(zone->m_position[0],zone->m_position[1],index),object));
                        }
                    }
                } else {
                    if(occupant && occupant->m_seatAddress==address)occupant->m_seatAddress={-1,-1,-1};
                    if (m_client)continue;
                    object.occupantId = 0;
                    if (wollay::inns::guestBed(object.unused38)) object.unused38 &= ~(wollay::inns::Resting|wollay::inns::WaitingForParty);
                    outgoing->objects.push_back(ServerUpdates::ZoneObjectPacket(
                        plasma::Vector<3, int>(zone->m_position[0], zone->m_position[1], index), object));
                }
            }
            if (m_client)
                continue;
            // 2.2.16 (HouseDoors.h): a town door opens for the townsfolk coming through it and closes
            // behind them, looked at every quarter second of the clock.
            if (house_doors::is(object)) {
                if (outgoing && (m_clock + milliseconds) / 250 != m_clock / 250)
                    house_doors::tend(*this, *zone, index, *outgoing);
                continue;
            }
            int type = object.type;
            if (type != StaticObjectFireTrap && type != StaticObjectSpikeTrap && type != StaticObjectStompTrap)
                continue;
            // A door opens when a player comes within 30 blocks and closes two seconds after it last changed.
            if ((type == StaticObjectFireTrap || type == StaticObjectStompTrap || type == StaticObjectSpikeTrap) &&
                object.transitionTime > 2000) {
                if (object.active) {
                    setObjectActive(&*it2, outgoing, false);
                    outgoing->objects.push_back(ServerUpdates::ZoneObjectPacket(
                        plasma::Vector<3, int>(zone->m_position[0], zone->m_position[1], index), object));
                } else {
                    for (std::map<long long, Creature *>::iterator player = m_creatures.begin();
                         player != m_creatures.end(); ++player) {
                        Creature *creature = player->second;
                        if (creature && creature->m_entityData.hostilityType == HostilityPlayer &&
                            (object.position - creature->m_entityData.position).squaredLength() < 900) {
                            setObjectActive(&*it2, outgoing, !object.active);
                            outgoing->objects.push_back(ServerUpdates::ZoneObjectPacket(
                                plasma::Vector<3, int>(zone->m_position[0], zone->m_position[1], index), object));
                            break;
                        }
                    }
                }
            }
            // An open trap hurts every creature but enemies within five blocks: doors and gates every 200 ms
            // of the clock, a type-8 trap once when it opens, five times as hard and twice as far.
            if (object.active && (((object.type == StaticObjectFireTrap || object.type == StaticObjectSpikeTrap) &&
                                   (m_clock + milliseconds) / 200 != m_clock / 200) ||
                                  (object.type == StaticObjectStompTrap && object.transitionTime == 0))) {
                for (std::map<long long, Creature *>::iterator victim = m_creatures.begin();
                     victim != m_creatures.end(); victim++) {
                    Creature *&creature = victim->second;
                    if (!creature)
                        continue;
                    plasma::Vector<3, Fixed> &position = object.position;
                    if (!((position - creature->m_entityData.position).squaredLength() < 25) ||
                        creature->m_entityData.hostilityType == HostilityEnemy)
                        continue;
                    plasma::Vector<3, float> push(creature->m_entityData.position - position);
                    float &up = push[2];
                    up = 0.0f;
                    if (push.squaredLength() > 0.0f)
                        push.normalize();
                    push *= 20.0f;
                    up = 5.0f;
                    if (object.type == StaticObjectStompTrap)
                        push *= 2.0f;
                    // powf here and below is VC11's out-of-line (float)pow((double)x, (double)y).
                    float damage = powf(2.0f, (float)(levelAt(position[0], position[1]) - 1) * 0.25f) * 10.0f;
                    if (object.type == StaticObjectStompTrap)
                        damage *= 5.0f;
                    attackCreature(creature, 0, damage, false, false, 0.0f, position, push, outgoing, &changedZones,
                                   object.type == StaticObjectFireTrap, 0, 0, true);
                }
            }
        }
    }

    if (m_client) {
        // A client's copy only links each pet to its owner.
        for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); it++) {
            if (it->second && it->second->m_entityData.hostilityType == HostilityPet &&
                !guild::contractedId(it->second->m_id) && creatureByID(it->second->m_entityData.ownerId))
                creatureByID(it->second->m_entityData.ownerId)->m_companionId = it->second->m_id;
        }
    } else {
        // The spawns of the active zones move to the latest place of their daily schedule that is due.
        for (std::set<Zone *>::iterator it = playerZones.begin(); it != playerZones.end(); it++) {
            for (int i = 0; i < (int)(*it)->m_spawns.size(); i++) {
                Spawn *spawn = (*it)->m_spawns[i];
                std::vector<Creature::ScheduleEntry> &schedule = spawn->schedule;
                for (int j = 0; j < (int)schedule.size(); j++) {
                    if (getTime() >= schedule[j].time)
                        spawn->position = schedule[j].position;
                }
                if (!foe_rest::sealed(*spawn)) // 2.2.222: a sealed rest is a date, not a timer (FoeRest.h)
                    spawn->respawnTimeRemaining -= milliseconds;
            }
        }

        // Creatures that are neither players nor pets despawn beyond their despawn distance
        // (m_despawnDistance) plus 20 blocks from every player, unless they fight a player within 512
        // blocks of their origin.
        std::list<std::map<long long, Creature *>::iterator> despawned;
        for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); it++) {
            Creature *&creature = it->second;
            if (!creature || creature->m_entityData.hostilityType == HostilityPlayer ||
                creature->m_entityData.hostilityType == HostilityPet || !(creature->m_entityData.hp > 0.0f))
                continue;
            bool fighting = false;
            for (std::map<long long, float>::iterator aggro = creature->m_aggro.begin();
                 aggro != creature->m_aggro.end(); aggro++) {
                if (aggro->first != 0 && creatureByID(aggro->first) &&
                    creatureByID(aggro->first)->m_entityData.hostilityType == HostilityPlayer && aggro->second > 0.0f &&
                    plasma::Vector<3, float>(creature->m_entityData.position - creature->m_entityData.origin)
                            .squaredLength() < 262144.0f) {
                    fighting = true;
                    break;
                }
            }
            int tag=creature->m_entityData.questZone[2];
            bool ended=m_hasMarketWard && (!sky::mineralPresent(*this,tag,int(creature->m_entityData.position[0]),int(creature->m_entityData.position[1]),skyState) || !omen::actors(tag,sign.kind));
            if (m_hasMarketWard && m_clock/800!=(m_clock-milliseconds)/800 &&
                !angling::stay(*this,*creature)) ended=true;
            if(tag==guild::RavenGone)ended=true;
            if(tag==(legends::Tag|legends::Whale)) {
                const auto &home=creature->m_entityData.questZone;
                ended=ended || !legends::whalePassage(legends::whaleTrack(m_generationSeed,home[0],home[1]),m_day,m_time).present();
            }
            if (ecology::roostSpirit(ecology::role(tag))) {
                const auto &home=creature->m_entityData.questZone;
                auto *wood=zone(home[0],home[1]);
                if(!wood || !ecology::present(*this,*wood,tag))ended=true;
            }
            if (redwatch::role(tag)>=0 && creature->m_entityData.hp>0) {
                const auto &home=creature->m_entityData.questZone;
                auto *post=zone(home[0],home[1]);
                if(post && !post->m_redWatch.open)ended=true;
            }
            if (fighting && !ended)
                continue;
            float nearest = -1.0f;
            for (std::list<Creature *>::iterator player = players.begin(); player != players.end(); player++) {
                float distance =
                    plasma::Vector<3, float>(creature->m_entityData.position - (*player)->m_entityData.position)
                        .squaredLength();
                if (nearest < 0.0f || distance < nearest)
                    nearest = distance;
            }
            if (ended || nearest > (creature->m_despawnDistance + 20.0f) * (creature->m_despawnDistance + 20.0f)) {
                despawned.push_back(it);
                for (std::map<long long, Creature *>::iterator other = m_creatures.begin(); other != m_creatures.end();
                     other++) {
                    if (other->second)
                        other->second->m_aggro.erase(creature->m_id);
                }
            }
        }
        for (std::list<std::map<long long, Creature *>::iterator>::iterator it = despawned.begin();
             it != despawned.end(); it++) {
            std::map<long long, Creature *>::iterator &entry = *it;
            if (entry->second)
                delete entry->second;
            m_creatures.erase(entry);
        }

        // A player's equipped pet item (category 19) keeps a companion creature of its race, level,
        // experience and name; the companion is rebuilt when the item or the player's first skill changes.
        if (!m_name.empty()) {
            for (std::list<Creature *>::iterator it = players.begin(); it != players.end(); it++) {
                Creature *&player = *it;
                if (legacy::phase(*player)==legacy::Dead || legacy::phase(*player)==legacy::Retired) {
                    // The journal supplies one free-roaming witness at the memorial.
                    // Retain the original item and let the ordinary orphan cleanup dismiss its duplicate.
                    player->m_companionId=0;
                    continue;
                }
                if (player->m_entityData.equipment.pet.category == ItemCategoryPet) {
                    if (player->m_companionId == 0 || !creatureByID(player->m_companionId)) {
                        player->m_companionId = 0;
                        for (std::map<long long, Creature *>::iterator pet = m_creatures.begin();
                             pet != m_creatures.end(); pet++) {
                            if (pet->second && pet->second->m_entityData.hostilityType == HostilityPet &&
                                !guild::contractedId(pet->second->m_id) && pet->second->m_entityData.ownerId == player->m_id) {
                                player->m_companionId = pet->second->m_id;
                                break;
                            }
                        }
                    }
                    // Discoveries change the same item's history without dismissing and healing its actor.
                    const Item &worn = player->m_entityData.equipment.pet;
                    if (((wollay::recordsSlime(worn) && wollay::recordsSlime(player->m_lastPetItem)) ||
                         (wollay::trailPet(worn) && wollay::trailPet(player->m_lastPetItem))) &&
                        worn.id == player->m_lastPetItem.id)
                        player->m_lastPetItem.formulaCategory = worn.formulaCategory;
                    bool rebuilt = false;
                    Creature *companion;
                    if (player->m_companionId != 0 && (companion = creatureByID(player->m_companionId)) != 0 &&
                        (player->m_lastPetSkillLevel != player->m_entityData.skillLevels[SkillPetTaming] ||
                         player->m_entityData.equipment.pet != player->m_lastPetItem)) {
                        rebuilt = true;
                        companion->reset();
                        int &race = companion->m_entityData.race;
                        race = player->m_entityData.equipment.pet.id;
                        companion->m_entityData.level = player->m_entityData.equipment.pet.level;
                        companion->m_entityData.xp = player->m_entityData.equipment.pet.modifier;
                        // The pet's name is kept in its item's spirit materials.
                        if (player->m_entityData.equipment.pet.spiritCount >= 0 && player->m_entityData.equipment.pet.spiritCount < 16) {
                            for (int i = 0; i < player->m_entityData.equipment.pet.spiritCount; i++)
                                companion->m_entityData.name[i] =
                                    player->m_entityData.equipment.pet.spirits[i].material;
                            companion->m_entityData.name[player->m_entityData.equipment.pet.spiritCount] = 0;
                        }
                        Creature::Appearance &appearance = companion->m_entityData.appearance;
                        companion->m_entityData.ownerId = player->m_id;
                        appearance = Creature::Appearance();
                        fillAppearance(race, appearance, 0);
                        initCompanion(player->m_id, companion);
                        glade::restore(*companion,player->m_entityData.equipment.pet);
                    }
                    player->m_lastPetSkillLevel = player->m_entityData.skillLevels[SkillPetTaming];
                    player->m_lastPetItem = player->m_entityData.equipment.pet;
                    if (rebuilt || player->m_companionId != 0 || (player->m_entityData.binaryToggles.gliding))
                        continue;
                    // A new companion takes the id below the lowest one.
                    long long id = 0;
                    for (std::map<long long, Creature *>::iterator other = m_creatures.begin();
                         other != m_creatures.end(); other++) {
                        if (other->second && other->first < id)
                            id = other->first;
                    }
                    id--;
                    player->m_companionId = id;
                    Creature *pet = new Creature(id);
                    m_creatures[id] = pet;
                    pet->reset();
                    pet->m_entityData.ownerId = player->m_id;
                    pet->m_entityData.hostilityType = HostilityPet;
                    pet->m_entityData.race = player->m_entityData.equipment.pet.id;
                    pet->m_entityData.level = player->m_entityData.equipment.pet.level;
                    pet->m_entityData.xp = player->m_entityData.equipment.pet.modifier;
                    pet->m_entityData.position = player->m_entityData.position;
                    pet->m_entityData.hp = pet->maxHP();
                    if (player->m_entityData.equipment.pet.spiritCount >= 0 && player->m_entityData.equipment.pet.spiritCount < 16) {
                        for (int i = 0; i < player->m_entityData.equipment.pet.spiritCount; i++)
                            pet->m_entityData.name[i] = player->m_entityData.equipment.pet.spirits[i].material;
                        pet->m_entityData.name[player->m_entityData.equipment.pet.spiritCount] = 0;
                    }
                    fillAppearance(pet->m_entityData.race, pet->m_entityData.appearance, 0);
                    initCompanion(player->m_id, pet);
                    glade::restore(*pet,player->m_entityData.equipment.pet);
                } else {
                    // Without a pet item the companion dies, unless a type-7 buff holds it.
                    Creature *companion = creatureByID(player->m_companionId);
                    bool held = false;
                    if (companion) {
                        for (std::list<Creature::Buff>::iterator buff = companion->m_buffs.begin();
                             buff != companion->m_buffs.end(); buff++) {
                            if (buff->type == BuffTameness) {
                                held = true;
                                break;
                            }
                        }
                    }
                    if (held)
                        continue;
                    player->m_companionId = 0;
                    if (companion)
                        companion->m_entityData.hp = 0.0f;
                }
            }
        }

        // The local player's pet item follows its companion's level and experience; a pet its owner no
        // longer keeps turns into an ordinary dead character.
        for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); it++) {
            Creature *&creature = it->second;
            if (!creature)
                continue;
            Creature *companion = creatureByID(creature->m_companionId);
            if (creature == m_localPlayer && companion &&
                m_localPlayer->m_entityData.equipment.pet.category == ItemCategoryPet) {
                creature->m_entityData.equipment.pet.level = (short)companion->m_entityData.level;
                creature->m_entityData.equipment.pet.modifier = companion->m_entityData.xp;
            }
            releaseUnwornPet(*creature);
        }
        despawned.clear();

        // The dead: a bomb (race 144) explodes the moment it dies; dead pets come back to their owners
        // after 20 seconds; other dead creatures are removed after a second.
        for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); it++) {
            Creature *&entry = it->second;
            Creature *dead = entry;
            if (!dead || !(0.0f >= dead->m_entityData.hp) || dead->m_entityData.hostilityType == HostilityPlayer)
                continue;
            if (dead->m_entityData.timeSinceAbility == 0 && dead->m_entityData.race == RaceBomb) {
                mycology::burstBomb(*this,*dead,*outgoing,changedZones); // a spore bomb's cloud (Mycology.h)
                plasma::Vector<3, Fixed> &center = dead->m_entityData.position;
                bomb_burst::emit(outgoing, center, 8.f);
                bool exploded = false;
                std::vector<ore_mining::Blasted> blastedOre; // 2.2.9: ore blocks it takes out (OreMining.h)
                std::vector<ore_mining::Blasted> heldOre;    // 2.2.222: ore too hard for this bomb (MiningStrike.h)
                const int bombTier = mining::litBombTier(dead->m_id);
                for (int x = -8; x <= 8; x++) {
                    for (int y = -8; y <= 8; y++) {
                        for (int z = -8; z <= 8; z++) {
                            plasma::Vector<3, Fixed> position =
                                center + plasma::Vector<3, Fixed>(plasma::Vector<3, int>(x, y, z));
                            if (!(plasma::Vector<3, float>(position - center).squaredLength() < 64.0f))
                                continue;
                            Fixed &blockZ = position[2];
                            Fixed &blockY = position[1];
                            Fixed &blockX = position[0];
                            const Block &block = getBlock(blockX, blockY, blockZ, 0);
                            if (!block.isDestructible() || window_panes::pane(block))
                                continue;
                            const int ore = ore_blocks::kind(block);
                            if (ore >= 0 && !mining::bombBreaks(bombTier, ore_blocks::race(ore))) {
                                heldOre.push_back({(int)blockX, (int)blockY, toBlock(blockZ), ore});
                                continue;
                            }
                            ServerUpdates::ParticlePacket debris;
                            debris.position = position;
                            debris.size = 0.5f;
                            debris.color = plasma::Vector<4, float>(block.color[0] / 255.0f, block.color[1] / 255.0f,
                                                                    block.color[2] / 255.0f, 1.0f);
                            debris.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 10.0f);
                            debris.count = BlockDebrisParticleCount;
                            outgoing->particles.push_back(debris);
                            const bool openedCave = wollay::isCaveSeal(block) || cracked_walls::is(block);
                            const bool drySecret = openedCave && block.isInterior();
                            if (ore >= 0)
                                blastedOre.push_back({(int)blockX, (int)blockY, toBlock(blockZ), ore});
                            ServerUpdates::BlockPacket change;
                            change.position = toBlock(position);
                            change.day = openedCave ? -1 : m_day;
                            change.block = drySecret ? Block(airCube.color,BlockAir|(1<<BlockFlagInterior)) : airCube;
                            if(drySecret)
                                setBlock(change.position[0],change.position[1],change.position[2],change.block,nullptr);
                            else destroyBlock(change.position[0],change.position[1],change.position[2]);
                            outgoing->blocks.push_back(change);
                            exploded = true;
                        }
                    }
                }
                // Patch 712: trees, loose rock and the top layer of natural ground go too (BombScenery.h).
                if (bomb_scenery::clear(*this, toBlock(center), *outgoing, m_day, airCube)) exploded = true;
                if (!blastedOre.empty()) ore_mining::blastYields(*this, blastedOre, &changedZones);
                if (!heldOre.empty()) ore_mining::blastHeld(*this, heldOre, *outgoing);
                if (exploded) {
                    ServerUpdates::SoundPacket sound;
                    sound.position = center;
                    sound.sound = SoundExplosion;
                    sound.pitch = (float)rand() * 0.4f / float(RAND_MAX) + 0.5f;
                    outgoing->sounds.push_back(sound);
                    if (!m_localPlayer) {
                        Fixed &y = center[1];
                        Fixed &x = center[0];
                        computeLight((int)(x - LightRecomputeMargin), (int)(y - LightRecomputeMargin),
                                     (int)(x + LightRecomputeMargin), (int)(y + LightRecomputeMargin),
                                     LightRecomputeMargin, 0);
                    }
                    enterZones();
                    Fixed &y = center[1];
                    Fixed &x = center[0];
                    removeUnsupportedPlants((int)(x - 8), (int)(y - 8), (int)(x + 8), (int)(y + 8));
                    leaveZones();
                }
                // The blast hits every living hostile creature within eight blocks of its edge, once.
                plasma::Vector<3, Fixed> origin = center;
                for (std::map<long long, Creature *>::iterator it2 = m_creatures.begin(); it2 != m_creatures.end();
                     it2++) {
                    Creature *victim = it2->second;
                    if (!victim || victim == dead || !isHostile(dead, victim) || victim->m_id == dead->m_petId ||
                        0.0f >= victim->m_entityData.hp || victim->m_entityData.rollTime != 0 ||
                        dead->m_struckCreatures.find(victim->m_id) != dead->m_struckCreatures.end())
                        continue;
                    plasma::Vector<3, float> &size = victim->m_entityData.appearance.size;
                    float reach = size[0] * 0.7f + 8.0f;
                    plasma::Vector<3, Fixed> &position = victim->m_entityData.position;
                    plasma::Vector<3, Fixed> offset = position - origin;
                    if (!(plasma::Vector<2, Fixed>(offset[0], offset[1]).squaredLength() < reach * reach))
                        continue;
                    float height = fabsf((float)(position[2] - origin[2]));
                    if (!(size[2] * 0.5f + dead->m_entityData.appearance.size[2] + 8.0f > height))
                        continue;
                    plasma::Vector<3, float> push(position - center);
                    float &up = push[2];
                    up = 0.0f;
                    if (push.squaredLength() > 0.01f)
                        push.normalize();
                    up = 0.25f;
                    bool critical = rand() % BombCriticalChanceDenominator == 0;
                    push *= 10.0f;
                    float damage = dead->attackPower() * 25.0f;
                    if (critical)
                        damage *= 2.0f;
                    dead->m_struckCreatures.insert(victim->m_id);
                    attackCreature(victim, dead, damage, critical, true, 0.0f, center, push, outgoing, &changedZones,
                                   true, 0, 0, true);
                }
                mining::spendBomb(dead->m_id); // its strength is no longer needed (MiningStrike.h)
            }
            // 2.2.15: a downed animal or hired companion waits for its revive (PartyDowned.h); the
            // native 20 s return starts only once the bleed has run out.
            if (!downed::isDowned(*dead))
                dead->m_entityData.timeSinceAbility += milliseconds;
            if (dead->m_entityData.hostilityType == HostilityPet) {
                long long &ownerId = dead->m_entityData.ownerId;
                if (creatureByID(ownerId) && dead->m_entityData.timeSinceAbility >= 20000 &&
                    creatureByID(ownerId)->m_entityData.hp >= 0.0f) {
                    dead->m_entityData.hp = dead->maxHP();
                    dead->m_entityData.position = creatureByID(ownerId)->m_entityData.position;
                    dead->m_opponentId = 0;
                    dead->m_aggro.clear();
                    creatureByID(ownerId)->m_hitCounts.clear();
                }
            } else if (dead->m_entityData.timeSinceAbility >= 1000) {
                despawned.push_back(it);
                for (std::map<long long, Creature *>::iterator other = m_creatures.begin(); other != m_creatures.end();
                     other++) {
                    Creature *&creature = other->second;
                    if (creature) {
                        creature->m_aggro.erase(entry->m_id);
                        creature->m_hitCounts.erase(entry->m_id);
                    }
                }
            }
        }
        for (std::list<std::map<long long, Creature *>::iterator>::iterator it = despawned.begin();
             it != despawned.end(); it++) {
            std::map<long long, Creature *>::iterator &entry = *it;
            if (entry->second)
                delete entry->second;
            m_creatures.erase(entry);
        }

        // The m_airships records further than 512 blocks from every player are dropped.
        std::list<std::map<long long, Zone::Airship *>::iterator> farRecords;
        for (std::map<long long, Zone::Airship *>::iterator it = m_airships.begin(); it != m_airships.end(); it++) {
            Zone::Airship *&record = it->second;
            if (!record)
                continue;
            bool nearby = false;
            for (std::list<Creature *>::iterator player = players.begin(); player != players.end(); player++) {
                if (plasma::Vector<3, float>(record->position - (*player)->m_entityData.position).squaredLength() <
                    262144.0f) {
                    nearby = true;
                    break;
                }
            }
            if (!nearby)
                farRecords.push_back(it);
        }
        for (std::list<std::map<long long, Zone::Airship *>::iterator>::iterator it = farRecords.begin();
             it != farRecords.end(); it++) {
            std::map<long long, Zone::Airship *>::iterator &entry = *it;
            if (entry->second)
                delete entry->second;
            m_airships.erase(entry);
        }
    }

    timing.mark(3);
    // A named world's server side brings the zones around the players to life: their moving objects
    // get a world entry, and their spawns whose hours have come and that a player is near create their
    // creatures.
    if (!m_client && shownWorld()) { // 2.2.222: the menu world's living backdrop is peopled too
        // 2.2.222: who just arrived, and the area each traveler is in (FoeSpawns.h, FoeRest.h); past the 3 x 3
        // zones around each traveler, the zones within the drawn creature range hold only wide spawns.
        foe_spawn::watch(*this, players);
        foe_rest::watch(*this, players);
        std::vector<Zone *> spawnZones(playerZones.begin(), playerZones.end());
        const size_t innerZones = spawnZones.size();
        foe_spawn::outerZones(*this, players, playerZones, spawnZones);
        for (size_t zoneAt = 0; zoneAt < spawnZones.size(); zoneAt++) {
            Zone *const &zone = spawnZones[zoneAt];
            const bool outerZone = zoneAt >= innerZones;
            if (!outerZone && m_clock/1000!=(m_clock-milliseconds)/1000) legacy::stream(*this,*zone);
            for (int i = 0; !outerZone && i < (int)zone->m_airships.size(); i++) {
                Zone::Airship *record = zone->m_airships[i];
                if (m_airships.find(record->id) != m_airships.end())
                    continue;
                for (std::list<Creature *>::iterator player = players.begin(); player != players.end(); player++) {
                    if (plasma::Vector<3, float>(record->position - (*player)->m_entityData.position).squaredLength() <
                        262144.0f) {
                        Zone::Airship *entry = new Zone::Airship(*record);
                        m_airships[entry->id] = entry;
                        entry->currentPosition = entry->position;
                        entry->currentRotation = entry->rotation;
                        break;
                    }
                }
            }
            Region::Record *square = getRecord(zone->m_position[0] / 8, zone->m_position[1] / 8);
            for (int index = 0; index < (int)zone->m_spawns.size(); index++) {
                Spawn *spawn = zone->m_spawns[index];
                // 2.2.222 (FoeSpawns.h): the wide spawns, the open country's wild and night creatures and a
                // dungeon floor's beasts, are made out to the drawn creature range; only they are looked at
                // in the outer zones.
                const int wideTag = spawn->questZone[2];
                const bool localPost=(m_vigil && vigil::marked(wideTag));
                if(localPost) {
                    if(vigil::slain(*this,wideTag))continue;
                    spawn->respawnTimeRemaining=0;
                }
                const bool floorFoe = town_depths::combatActor(wideTag) && town_depths::roleOf(wideTag) == town_depths::Wanderer;
                const bool wide = m_livingGeography && spawn->hostilityType == HostilityEnemy && spawn->spawnRadius >= 24.f &&
                                  (floorFoe || ((wideTag == 0 || night::actor(wideTag)) &&
                                                !(spawn->appearance.appearanceFlags & (1 << AppearanceFlagMissionLevel)) &&
                                                foe_spawn::openAir(*this, *spawn)));
                if (outerZone && !wide)
                    continue;
                const int watchMember=redwatch::role(spawn->questZone[2]);
                if(watchMember>=0 && !redwatch::called(zone->m_redWatch,watchMember))continue;
                if (ecology::role(spawn->questZone[2])!=ecology::None && !ecology::present(*this,*zone,spawn->questZone[2])) continue;
                if (wollay::pilgrim(spawn->questZone[2]) && !wollay::preparePilgrimSpawn(*this,*zone,*spawn)) continue;
                if (square && square->mission.kind == MissionDungeon && square->mission.progress == MissionCompleted &&
                    spawn->hostilityType == HostilityEnemy &&
                    (spawn->missionResident || (spawn->appearance.appearanceFlags & (1 << AppearanceFlagMissionLevel))))
                    continue;
                if (spawn->activeFrom != spawn->activeUntil &&
                    (getTime() < spawn->activeFrom || getTime() > spawn->activeUntil))
                    continue;
                if (m_hasMarketWard && (!sky::mineralPresent(*this,spawn->questZone[2],int(spawn->position[0]),int(spawn->position[1]),skyState) || !omen::actors(spawn->questZone[2],sign.kind))) continue;
                if (creatureByID(spawn->creatureId))
                    continue;
                if (!hill::allowed(*zone,*spawn)) continue;
                // A killed spawn waits for its timer, or for the next day. A rest
                // dated to a later day (a landed leviathan) also covers that day.
                if (spawn->respawnTimeRemaining < 0)
                    spawn->respawnTimeRemaining = 0;
                if (spawn->respawnTimeRemaining != 0 && spawn->deathDay >= m_day)
                    continue;
                // 2.2.222: a traveler's kill stands again only after a full day and once a traveler has left its
                // biome or floor since (FoeRest.h).
                if (!localPost && foe_rest::sealed(*spawn) && !foe_rest::release(*this, *zone, *spawn))
                    continue;
                if((spawn->questZone[2]==(legends::Tag|legends::Dragon) || spawn->questZone[2]==(legends::Tag|legends::Castle) ||
                    spawn->questZone[2]==(legends::Tag|legends::Fox) || spawn->questZone[2]==(legends::Tag|legends::Whale)) && !legends::presentWalker(*this,*spawn))continue;
                bool nearby = false;
                // 2.2.11: a starter-meadow night hostile (NightRoster.h) waits while any traveler
                // below level 3 is within its spawn radius.
                const bool starterNight = night::starterHostile(spawn->questZone[2]);
                bool heldBack = false;
                float nearestTraveler = -1.f;
                const float wideReach = wide ? foe_spawn::reach(*spawn, floorFoe) : spawn->spawnRadius;
                for (std::list<Creature *>::iterator player = players.begin(); player != players.end(); player++) {
                    if (!town_depths::allowed(*zone,*spawn,(*player)->m_entityData.position)) continue;
                    float radius = wideReach;
                    const float gap =
                        plasma::Vector<3, float>((*player)->m_entityData.position - spawn->position).squaredLength();
                    if (radius * radius > gap) {
                        if (starterNight && (*player)->m_entityData.level < night::StarterNightLevel) {
                            heldBack = true;
                            continue;
                        }
                        nearby = true;
                        nearestTraveler = std::sqrt(gap);
                        if (!starterNight) break;
                    }
                }
                if (heldBack) {
                    if (night::tracing() && m_clock/5000!=(m_clock-milliseconds)/5000)
                        night::trace("held\t%d\t%d\t%lld\t%d", m_day, getTime(), spawn->creatureId, spawn->race);
                    continue;
                }
                if (!nearby)
                    continue;
                // 2.2.16: a wild creature never appears where a traveler could watch it (FoeSpawns.h). 2.2.222:
                // a wide one of the open country is made only beyond every traveler's drawn creature range (it
                // is simply there when they come near), and a tick makes only a few beyond the old radius.
                if (wide ? (!floorFoe && foe_spawn::heldInSight(*this, players, *spawn))
                         : foe_spawn::heldInView(*this, players, *spawn))
                    continue;
                if (wide && !(nearestTraveler >= 0.f && nearestTraveler < spawn->spawnRadius) && !foe_spawn::spendFar(*this))
                    continue;
                if (m_hasMarketWard && !angling::admit(*this,*spawn)) {
                    spawn->respawnTimeRemaining=1800;
                    spawn->deathDay=m_day;
                    continue;
                }
                const auto habitatHome=spawn->position;
                const int depthMark=spawn->questZone[2];
                const bool cavernPatrol=zone->m_cavernLandscape && town_depths::marked(depthMark) &&
                                        town_depths::roleOf(depthMark)==town_depths::Wanderer;
                if(!localPost && (!town_depths::rollPosition(*this,*zone,*spawn) || (!cavernPatrol && shore::drowned(*this,*spawn)))) {
                    spawn->deathDay=m_day;spawn->respawnTimeRemaining=1900;continue;
                }
                // 2.2.16: on walkable open ground, never in a tree, a wall or mid-air (FoeSpawns.h).
                if(!localPost && !cavernPatrol)foe_spawn::seat(*this, *spawn);
                if (guild::contractedId(spawn->creatureId) && guild::onPayroll(*this,spawn->creatureId)) {
                    spawn->deathDay=m_day;spawn->respawnTimeRemaining=30000;
                    continue;
                }
                // The residents of a square with a mission of kind 5 take the mission's level and equipment
                // rarity.
                if (square && square->mission.kind == MissionDungeon &&
                    (spawn->appearance.appearanceFlags & (1 << AppearanceFlagMissionLevel))) {
                    if (spawn->hostilityType != HostilityAttackableObject) {
                        spawn->level = square->mission.level;
                        spawn->rarity = square->mission.rarity;
                    }
                    srand(square->mission.seed + (int)spawn->creatureId);
                    equip(spawn, true);
                    if (spawn->appearance.appearanceFlags & (1 << AppearanceFlagTinted)) {
                        if (spawn->missionResident)
                            spawn->appearance.appearanceFlags |= (1 << AppearanceFlagMissionResident);
                    } else {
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
                    std::vector<std::vector<ItemStack>> &tabs = spawn->inventory.m_inventoryTabs;
                    for (std::vector<std::vector<ItemStack>>::iterator tab = tabs.begin(); tab != tabs.end(); tab++) {
                        std::vector<ItemStack> &stacks = *tab;
                        for (std::vector<ItemStack>::iterator stack = stacks.begin(); stack != stacks.end(); stack++) {
                            ItemStack &entry = *stack;
                            if (entry.quantity == 0 || !entry.item.scalesWithLevel())
                                continue;
                            entry.item.level = (short)square->mission.level;
                            unsigned char category = entry.item.category;
                            if (category == ItemCategoryWeapon || category == ItemCategoryShoulder ||
                                category == ItemCategoryHands || category == ItemCategoryChest ||
                                category == ItemCategoryFeet || category == ItemCategoryNeck ||
                                category == ItemCategoryRing) {
                                entry.item.rarity = square->mission.rarity + 1;
                                if (rand() % DungeonLootFirstRarityChanceDenominator == 0)
                                    entry.item.rarity++;
                                if (rand() % DungeonLootSecondRarityChanceDenominator == 0)
                                    entry.item.rarity++;
                                if (entry.item.rarity > ItemRarityYellow)
                                    entry.item.rarity = ItemRarityYellow;
                            }
                        }
                    }
                }
                if (night::actor(spawn->questZone[2]) && night::tracing())
                    night::trace("spawn\t%d\t%d\t%lld\t%d\t%d\t0x%08x\t%.1f\t%.1f\t%.1f\t%.1f", m_day, getTime(),
                                 spawn->creatureId, spawn->race, spawn->level, unsigned(spawn->questZone[2]),
                                 float(spawn->position[0]), float(spawn->position[1]), float(spawn->position[2]), nearestTraveler);
                Creature *creature = new Creature(spawn->creatureId);
                m_creatures[spawn->creatureId] = creature;
                creature->m_entityData.position = spawn->position;
                creature->m_entityData.rotation[2] = spawn->rotation;
                creature->m_entityData.level = spawn->level;
                creature->m_entityData.hostilityType = (unsigned char)spawn->hostilityType;
                creature->m_entityData.race = spawn->race;
                creature->m_entityData.classType = spawn->classType;
                creature->m_entityData.specialization = spawn->specialization;
                creature->m_entityData.rarity = spawn->rarity;
                creature->m_entityData.appearance = spawn->appearance;
                creature->m_entityData.equipment = spawn->equipment;
                creature->m_entityData.multipliers = spawn->multipliers;
                creature->m_entityData.origin = spawn->position;
                if(cavernPatrol)spawn->position=habitatHome; // Regenerating the slot returns to the same territory.
                creature->m_entityData.setToggles((1 << CreatureToggle3), spawn->unknown050 != 0);
                creature->m_entityData.spawnSlot =
                    plasma::Vector<3, int>(zone->m_position[0], zone->m_position[1], index);
                creature->m_streetDuty=street_watch::duty(*spawn,square);
                creature->m_foe.frontierDuty=spawn->frontierDuty;
                creature->m_entityData.speechExpression = spawn->speechExpression;
                creature->m_entityData.questZone = spawn->questZone;
                if(m_vigil && vigil::boss(wideTag)) {
                    // The first full snapshot can precede an AI tick.
                    // Do not flash an inactive group on joining a district.
                    const int district=vigil::area(wideTag);
                    const bool idle=!vigil::awakened(m_vigil->record,district);
                    const bool hidden=vigil::subordinate(wideTag) || (idle && district!=0);
                    if(district==0 && idle && !hidden) {
                        auto &body=creature->m_entityData;
                        body.speechExpression=0;body.interactionState=0;
                        body.xp=vigil::fight::Rise;body.rotation[2]=0.f;
                        body.attackRotation={0.f,1.f,0.f};
                    }
                    if(hidden || idle)creature->m_entityData.buildingModel=static_cast<unsigned char>(
                        hidden?vigil::Pose::Dormant:vigil::Pose::Waken);
                }
                angling::dressSchool(*creature);
                angling::dressSpectral(*creature,m_livingGeography &&
                    omen::window(unsigned(m_generationSeed),m_day,m_time).kind==omen::Veil);
                wollay::restoreWardCart(*this,*creature,*zone,*spawn);
                creature->m_entityData.extraAttackers = 0;
                strncpy_s(creature->m_entityData.name,spawn->name,_TRUNCATE);
                std::vector<Creature::ScheduleEntry> &schedule = spawn->schedule;
                creature->m_schedule = schedule;
                creature->m_despawnDistance = wideReach; // 2.2.222: a wide one goes 20 blocks past its reach, unseen
                creature->generationKey = spawn->generationKey;
                creature->m_dungeonMissionTarget = spawn->missionResident;
                for (int entry = 0; entry < (int)schedule.size(); entry++) {
                    if (getTime() >= schedule[entry].time)
                        creature->m_scheduleReached = entry;
                }
                creature->m_scheduleEntry = creature->m_scheduleReached;
                // Its behaviour: the spawn's own, or fighting, looking at players and, unless it is an object, a
                // trader or flag 0x40 holds it, walking about.
                if (spawn->m_behavior) {
                    creature->m_behavior = spawn->m_behavior->clone();
                } else if (spawn->hostilityType != HostilityAttackableObject) {
                    SequentialBehavior *behavior = new SequentialBehavior();
                    Behavior *combat = new CombatBehavior(20.0f);
                    behavior->m_behaviors.push_back(combat);
                    Behavior *look = new LookAtPlayerBehavior();
                    behavior->m_behaviors.push_back(look);
                    unsigned char classType = creature->m_entityData.classType;
                    if (creature->m_entityData.hostilityType != HostilityAttackableObject &&
                        classType != ClassInnkeeper && classType != ClassAnalyzer && classType != ClassItemVendor &&
                        classType != ClassArmorVendor && classType != ClassWeaponVendor && classType != ClassSmith &&
                        classType != ClassCarpenter && classType != ClassTailor &&
                        !(creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagClassMaster))) {
                        Behavior *walk = new RandomWalkBehavior();
                        behavior->m_behaviors.push_back(walk);
                    }
                    creature->m_behavior = behavior;
                }
                creature->m_specialSkills = spawn->specialSkills;
                creature->m_summonAppearanceMode = spawn->summonAppearanceMode;
                creature->m_summonRaces = spawn->summonRaces;
                creature->m_inventory = spawn->inventory;
                reef::dress(creature->m_entityData);
                creature->m_entityData.hp = creature->maxHP();
                if (spawn->questZone[2]==hill::BossTag)
                    creature->m_entityData.hp*=zone->m_sleepingHill.hpPermille/1000.f;
                nova::fire(nova::Spawn,0,{this,creature});
                if (spawn->appearance.appearanceFlags & (1 << AppearanceFlagTinted))
                    creature->m_entityData.appearance.size *= 2.0f;
                if ((spawn->questZone[2]&~255)!=angling::FishTag && spawn->questZone[2]!=(legends::Tag|legends::Whale))
                    creature->m_entityData.position[2] += Fixed(creature->m_entityData.appearance.size[2] * 0.5f + 0.1f);
            }
        }
    }

    timing.mark(4);
    static thread_local gallery_attention::Receipt galleryReport;
    if(!m_client)gallery_attention::beat();
    int visibleLevel=0,otherLevel=0;
    // Patch 731 (the player, 2026-12-09: "the frame rate in grand cities is absolutely garbage"): to push apart,
    // every creature opened every other one, some seventy thousand cold reads a tick in a capital's crowd.
    // The bodies' places are gathered once here, in the same order, and only those within reach are opened.
    struct PushBody { long long id; float x, y, reach; };
    static thread_local std::vector<PushBody> pushBodies;
    pushBodies.clear();
    const auto ghost=[&](const Creature &c) {
        if(!m_vigil)return false;
        const int k=vigil::kind(c.m_entityData.questZone[2]);
        // A linked rider has one collision body. A dormant participant
        // must never push someone out of a dodge or block a doorway.
        return k==169 || k==170 || vigil::concealed(c);
    };
    for (const auto &entry : m_creatures) {
        if (!entry.second || ghost(*entry.second)) continue;
        const auto &body = entry.second->m_entityData;
        pushBodies.push_back({entry.first, float(body.position[0]), float(body.position[1]),
                              (std::max)(body.appearance.size[0], body.appearance.size[1]) * .5f + 1.f});
    }
    // Every creature's step.
    for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); it++) {
        Creature *creature = it->second;
        if (!creature)
            continue;
        // Age stone even on a sleeping floor. Its snapshots are sent with
        // the actual time left, so a late guest sees only the remaining hold.
        if(!creature->m_buffs.empty()) {
            for(auto it=creature->m_buffs.begin();it!=creature->m_buffs.end();++it) {
                if(it->type!=petrify::Stone)continue;
                const int prior=it->timeRemaining;
                it->timeRemaining-=milliseconds;
                if(it->timeRemaining<=0 || creature->m_entityData.hp<=0.f ||
                   creature->m_entityData.hostilityType!=HostilityEnemy)creature->m_buffs.erase(it);
                else if(!m_client && prior/600!=it->timeRemaining/600)petrify::send(*creature,*it,*outgoing);
                break;
            }
        }
        const bool stoneHeld=petrify::remaining(*creature)>0;
        if(stoneHeld)petrify::stop(*creature);
        // Keep the same creature, health and encounter when the party descends.
        // A surface traveler in co-op immediately keeps that side of the fight active.
        const auto &layerBody = creature->m_entityData;
        if (m_livingGeography && m_marketTerritories >= 7 && layerBody.hp > 0.f &&
            (layerBody.hostilityType == HostilityEnemy ||
             (layerBody.hostilityType == HostilityFriendlyNpc && !creature->m_aggro.empty()))) {
            creature->m_combatLayerMs -= milliseconds;
            if (creature->m_combatLayerMs <= 0) {
                creature->m_combatLayerMs = 230 + int(unsigned(creature->m_id) % 97u);
                creature->m_combatAboveTravelers = fightAboveTravelers(*creature, players);
                if(creature->m_combatAboveTravelers && vigil::head::wyvern(*this,*creature))
                    for(auto *p:players)if(p && p->m_entityData.hp>0.f &&
                       vigil::head::visible(*this,*creature,p->sightPosition())) {
                        creature->m_combatAboveTravelers=false;break;
                    }
            }
            if (creature->m_combatAboveTravelers) continue;
        } else {
            creature->m_combatAboveTravelers = false;
            creature->m_combatLayerMs = 0;
        }
        if (NOVA_ON(CreatureLua)) {
            NOVA_SCOPE(CreatureLua);
            // Frame rate (the player, 2026-12-06): the content packs' step hook ran for every creature on
            // every tick, about a tenth of the frame at the full render distance. A creature more
            // than 96 blocks from every player is now stepped about every 60 ms with the whole time
            // that passed, so nothing it counts by the clock changes; near ones step as before.
            int stepMs = milliseconds + creature->m_farStepMs;
            creature->m_farStepMs = 0;
            if (stepMs < 60 && creature->m_entityData.hostilityType != HostilityPlayer) {
                float nearest = 1e30f;
                for (const Creature *traveler : players)
                    nearest = (std::min)(nearest, plasma::Vector<3, float>(traveler->m_entityData.position -
                                                                         creature->m_entityData.position).squaredLength());
                if (nearest > 96.f * 96.f) {
                    creature->m_farStepMs = stepMs;
                    stepMs = 0;
                }
            }
            if (stepMs > 0)
                nova::fire(nova::Step,stepMs,{this,creature});
        }
        // Borin works at a fixed anvil. The usual look-at behavior turns a
        // vendor toward the nearest visitor at AI cadence, fighting his
        // hammer pose. Keep both feet planted on the replicated forge pad,
        // even as players pass either side of him or open a conversation.
        if (m_vigil && layerBody.hostilityType==HostilityFriendlyNpc &&
            layerBody.questZone[2]==vigil::tag(1,vigil::Borin) && layerBody.hp>0.f) {
            auto &smith=creature->m_entityData;
            if (!m_client && creature->m_talkHoldMs>0)
                talkhold::tick(*this,*creature,milliseconds);
            smith.position=smith.origin;
            smith.position[2]+=Fixed(.5f*smith.appearance.size[2]);
            smith.velocity=smith.acceleration=smith.retreat={0,0,0};
            smith.flags|=1u<<CreatureFlagOnGround;
            smith.binaryToggles.faceAim=false;
            smith.headRotation=0.f;
            smith.rotation={0.f,0.f,30.f};
            creature->m_drawnPosition=smith.position;
            creature->m_drawnRotation=smith.rotation;
            creature->m_walkAmplitude=creature->m_stepOffset=0.f;
            continue;
        }
        // Story scenery occupies spawn slots for dialogue and replication, but
        // must never participate in NPC steering, gravity or separation.
        if(wollay::groveScenery(creature->m_entityData.questZone[2])) {
            auto &e=creature->m_entityData;
            e.position=e.origin;
            e.position[2]+=Fixed(.5f*e.appearance.size[2]);
            e.velocity=e.acceleration=e.retreat={0,0,0};
            creature->m_drawnPosition=e.position;
            creature->m_drawnRotation=e.rotation;
            continue;
        }
        if(legacy::memorial(*creature)==legacy::Dead) {
            // Human bones carry the model, but current, gravity, swimmers and
            // passing creatures must never push the stone down the bank.
            auto &e=creature->m_entityData;
            if(!m_client)e.position=e.origin;
            creature->m_hitFlash=0.f; // patch 715: this branch never reaches the flash's fade below
            e.velocity={0,0,0};e.acceleration={0,0,0};
            creature->m_drawnPosition=e.position;creature->m_drawnRotation=e.rotation;
            if(e.questZone[1]&legacy::FloatingMarker) {
                const float wave=m_clock*.00155f+float(creature->m_id&15);
                creature->m_drawnPosition[2]+=Fixed(.07f*std::sin(wave));
                creature->m_drawnRotation[0]+=.9f*std::sin(wave*.8f);
            }
            continue;
        }
        NOVA_SPAN(CreatureNova);
        // 2.2.15: down and revive first, so a sworn traveler with a party goes down before the oath wounds.
        // A remote body's snapshot also carries its descent through the
        // OldRoot slab. The normal downed verdict carries no coordinates,
        // and would pin an observer's copy to the previous floor.
        if (m_vigil && m_client && creature!=m_localPlayer && downed::isDowned(*creature) &&
            vigil::where(creature->m_entityData.position)==3)
            creature->m_downAnchor=creature->m_entityData.position;
        downed::tick(*this,*creature,milliseconds,*outgoing);
        legacy::tick(*this,*creature,milliseconds,*outgoing);
        wollay::campTick(*this, *creature, milliseconds, *outgoing);
        lifeway::tick(*this, *creature, milliseconds, *outgoing); // 2.2.39: a musician's set (Lifeways.h)
        town_depths::step(*this,*creature,milliseconds,*outgoing,changedZones);
        if(creature->m_entityData.questZone[0]==foundry::sector)
            wollay::foundryStep(*this,*creature,milliseconds,*outgoing,changedZones);
        const int archiveSector=creature->m_entityData.questZone[0];
        const bool committedToCourt=(archiveSector==pitchcourt::Sector &&
            wollay::pipeCourtStep(*this,*creature,milliseconds,*outgoing,changedZones)) ||
            (archiveSector==bellcasting::Sector &&
            wollay::bellCourtStep(*this,*creature,milliseconds,*outgoing,changedZones)) ||
            (archiveSector==-ash::Rooms && wollay::witnessStep(*this,*creature,milliseconds,*outgoing));
        if(!stoneHeld && !(committedToCourt && archiveSector==-ash::Rooms))
            fieldcraft::encounter(*this,*creature,milliseconds,*outgoing,changedZones);
        mycology::step(*this,*creature,milliseconds,*outgoing,changedZones);
        glade::step(*this,*creature,milliseconds,*outgoing,changedZones);
        glade::travel(*this,*creature,milliseconds,*outgoing);
        wollay::updateCompanionBond(*this, *creature, milliseconds, outgoing, changedZones);
        NOVA_SPAN_END(CreatureNova);
        NOVA_SPAN(CreatureEarly);
        // The moth's glow pulse travels through the existing healing hit protocol. Only
        // the authority creates a pulse, including for player-owned pets on a server.
        if (!m_client && creature->m_entityData.race == RaceLumenMoth &&
            creature->m_entityData.hostilityType == HostilityPet && creature->m_entityData.hp > 0 &&
            m_clock / 4000 != (m_clock - milliseconds) / 4000) {
            Creature *owner = creatureByID(creature->m_entityData.ownerId);
            if (owner && owner->m_entityData.hp > 0 && owner->m_entityData.hp < owner->maxHP() &&
                (owner->m_entityData.position-creature->m_entityData.position).squaredLength() < 144.f) {
                HitPacket pulse;
                pulse.attackerId = creature->m_id;
                pulse.targetId = owner->m_id;
                pulse.position = owner->m_entityData.position;
                pulse.damage = -owner->maxHP() * 0.045f;
                applyHit(pulse,outgoing,&changedZones);
            }
        }
        // The interactions the creature asked for since the last step.
        for (std::list<Interaction>::iterator it2 = creature->m_interactions.begin();
             it2 != creature->m_interactions.end(); it2++) {
            Interaction &interaction = *it2;
            // Handle a prepaid purse drop before dialogue/action locks can
            // discard it. Placement always comes from the host, never the packet.
            if(interaction.type==InteractionDrop &&
               (vigil::goods::personal(interaction.item)||vigil::goods::worked(interaction.item)))continue;
            if(interaction.type==InteractionDrop && (interaction.item.category==ItemCategoryCoin ||
               interaction.item.category==ItemCategoryPlatinumCoin || interaction.homeRevision==coin_drop::Payment)) {
                Item coins;
                if(m_client || creature->m_entityData.hostilityType!=HostilityPlayer ||
                   !coin_drop::decode(interaction,coins))continue;
                const auto &e=creature->m_entityData;
                auto landing=e.position;
                landing[2]=Fixed(int(std::floor(float(landing[2])-.5f*e.appearance.size[2]+.35f)));
                reachable_drops::settle(*this,landing);
                if(!reachable_drops::openFloor(*this,landing) || reachable_drops::inChest(*this,landing,.1f) ||
                   !reachable_drops::reachable(*this,creature->sightPosition(),e.position,landing)) {
                    ServerUpdates::ItemPickupPacket refund;
                    refund.creatureId=creature->m_id;
                    refund.item=coins;
                    outgoing->pickedUpItems.push_back(refund);
                    if(creature==m_localPlayer)creature->m_inventory.add(coins);
                } else {
                    dropReservedItem(coins,landing,0.f,1.f,&changedZones,nullptr,false);
                }
                continue;
            }
            if (!m_client && creature->m_entityData.hostilityType==HostilityPlayer) {
                traveler::Seal seal{};
                std::memcpy(seal.data(),interaction.homeOwner,seal.size());
                if (seal!=traveler::Seal{}) {
                    if(creature->m_legacySeal!=traveler::Seal{} && creature->m_legacySeal!=seal)continue;
                    const bool first=creature->m_legacySeal==traveler::Seal{};
                    creature->m_legacySeal=seal;
                    if (first) {
                        mineral_book::restore(*this,*creature,*outgoing);
                        spirit_folio::restore(*this,*creature,*outgoing);
                        angler_book::offerOnJoin(*this,*creature,*outgoing);
                        legends::restoreMoonwake(*this,*creature,*outgoing);
                        heights::restoreChoir(*this,*creature,*outgoing); // patch 726
                        companion_bite::remind(*this,*creature,*outgoing);
                        wollay::replayCampRoll(*this,*creature,*outgoing);
                    }
                }
            }
            if (m_vigil && (interaction.homeRevision & 0xffff0000)==vigil::Request) {
                if (!m_client && outgoing) vigil::interact(*this,*creature,interaction,*outgoing,changedZones);
                continue;
            }
            if (interaction.type==static_cast<InteractionType>(downed::ReviveHold) ||
                interaction.type==static_cast<InteractionType>(downed::GiveIn)) {
                // 2.2.15: a held revive, or a downed traveler giving in (PartyDowned.h).
                if (!m_client && creature->m_entityData.hostilityType==HostilityPlayer)
                    downed::command(*this,*creature,interaction,*outgoing);
                continue;
            }
            if (interaction.type>=legacy::Sync && interaction.type<=legacy::Yield) {
                legacy::command(*this,*creature,interaction,*outgoing);
                continue;
            }
            if (interaction.type==static_cast<InteractionType>(lifeway::PerformBegin) ||
                interaction.type==static_cast<InteractionType>(lifeway::PerformEnd)) {
                // 2.2.39: a set played for townsfolk (Lifeways.h).
                if (!m_client && creature->m_entityData.hostilityType==HostilityPlayer)
                    lifeway::command(*this,*creature,interaction,*outgoing);
                continue;
            }
            if(interaction.type==InteractionTalk && interaction.homeRevision==talent_relay::Request) {
                if(!m_client && outgoing)talent_relay::forward(*this,*creature,interaction,*outgoing);
                continue;
            }
            if(interaction.type==InteractionUseObject && interaction.homeRevision==ecology::OpenMaw) {
                if(!m_client && outgoing && interaction.pickupKey==unsigned(getSeed())) {
                    long long id=0;
                    std::memcpy(&id,&interaction.position[0],sizeof(id));
                    auto *maw=creatureByID(id);
                    if(maw && int(ecology::role(maw->m_entityData.questZone[2]))==interaction.position[2] &&
                       ecology::canOpenMaw(*this,*creature,*maw))
                        ecology::wakeMaw(*this,*maw,*creature,true,*outgoing,changedZones);
                }
                continue;
            }
            if(interaction.type==InteractionTalk && interaction.homeRevision==raids::ReadWord) {
                if(!m_client)raids::receive(*this,*creature,interaction);
                continue;
            }
            if(interaction.type==InteractionTalk && interaction.homeRevision==wollay::camp_roll::Paid) {
                if(!m_client)wollay::acknowledgeCampRoll(*this,*creature,interaction);
                continue;
            }
            if(interaction.type==InteractionTalk && interaction.homeRevision==companion_bite::Received) {
                if(!m_client)companion_bite::acceptReceipt(*this,*creature,interaction);
                continue;
            }
            if(interaction.type==InteractionUseObject && interaction.homeRevision==wonders::LiftPrism) {
                if(!m_client)wonders::touchPrism(*this,*creature,interaction,*outgoing,changedZones);
                continue;
            }
            if(interaction.type==InteractionTalk && interaction.homeRevision==wollay::inns::RequestRoom) {
                if(!m_client)wollay::inns::request(*this,*creature,interaction,*outgoing);
                continue;
            }
            if(interaction.type==InteractionTalk && (interaction.homeRevision==country::CompanyAsk || interaction.homeRevision==country::CompanyAccept)) {
                if(!m_client)country::companyTalk(*this,*creature,interaction,*outgoing);
                continue;
            }
            if(interaction.type==InteractionTalk && interaction.homeRevision==roadstory::BraceOffer) {
                if(!m_client)roadstory::offerBrace(*this,*creature,interaction,*outgoing);
                continue;
            }
            if (interaction.type==InteractionTalk && interaction.homeRevision==roadstory::CompanyOffer) {
                if(!m_client)roadstory::answerCompany(*this,*creature,interaction);
                continue;
            }
            if (interaction.type==InteractionTalk && interaction.homeRevision==roadstory::EscortOffer) {
                if(!m_client)roadstory::acceptWalk(*this,*creature,interaction);
                continue;
            }
            if (interaction.type==InteractionTalkHold) {
                // A chosen topic in a conversation: the townsperson keeps facing the traveler.
                if (!m_client && creature->m_entityData.hostilityType==HostilityPlayer)
                    for (auto &entry:m_creatures) {
                        Creature *npc=entry.second;
                        if (npc && npc->m_entityData.spawnSlot==interaction.position &&
                            interactionLine(creature->sightPosition(),npc->sightPosition(),8.f)) {
                            talkhold::begin(*npc,*creature,true);break;
                        }
                    }
                continue;
            }
            if (interaction.type==rumors::InteractionRumor) {
                // 2.2.15: "Heard of anything out there?" asked of a townsperson (TownRumors.inl).
                if (!m_client && creature->m_entityData.hostilityType==HostilityPlayer)
                    rumors::ask(*this,*creature,interaction,*outgoing);
                continue;
            }
            if (interaction.type==InteractionGuildMenu) {
                // 2.2.11: a choice in a guild hall's talk menu or the guild journal (TownGuild.cpp).
                // Patch 740: the colosseum's choices travel the same way under their own code (ArenaGames.cpp).
                if (!m_client && creature->m_entityData.hostilityType==HostilityPlayer &&
                    !arena::menu(*this,*creature,interaction,*outgoing))
                    guild::menu(*this,*creature,interaction,*outgoing);
                continue;
            }
            if (interaction.type==static_cast<InteractionType>(sea_ships::InteractionHelmType) ||
                interaction.type==static_cast<InteractionType>(sea_ships::InteractionShipyardType)) {
                // 2.2.12 (SeaShips.inl): the wheel of a traveler's ship, and the shipwright's yard.
                if (!m_client && creature->m_entityData.hostilityType==HostilityPlayer) {
                    if (interaction.type==static_cast<InteractionType>(sea_ships::InteractionHelmType))
                        sea_ships::helm(*this,*creature,interaction,*outgoing);
                    else sea_ships::yard(*this,*creature,interaction,*outgoing);
                }
                continue;
            }
            if (interaction.type==InteractionGiveItem) {
                // Patch 733 (SupplyRuns.h): a cook's supply run (asked, taken on, the crate set down or handed in).
                if(interaction.item.modifier==ambush::supply::RequestMark) {
                    if(!m_client) ambush::supply::request(*this,*creature,interaction,*outgoing);
                    continue;
                }
                if(interaction.homeRevision>0) {
                    wollay::cookorders::receiveOrder(*this,*creature,interaction,*outgoing);continue;
                }
                // 2.2.11 (CookOrders.inl): an ingredient handed to a village cook through the give slot.
                if (!m_client && creature->m_entityData.hostilityType==HostilityPlayer)
                    for (auto &entry:m_creatures) {
                        Creature *npc=entry.second;
                        if (npc && npc->m_entityData.spawnSlot==interaction.position &&
                            interactionLine(creature->sightPosition(),npc->sightPosition(),8.f)) {
                            wollay::cookorders::take(*this,*creature,*npc,interaction.item,*outgoing);break;
                        }
                    }
                continue;
            }
            if (interaction.type==InteractionReadCatch) {
                if (!m_client && creature->m_entityData.hostilityType==HostilityPlayer)
                    angler_book::sendPage(*this,*creature,interaction,*outgoing);
                continue;
            }
            if (legacy::immobilized(*creature)) continue;
            switch (interaction.type) {
            case static_cast<InteractionType>(wollay::CampPitch):
            case static_cast<InteractionType>(wollay::CampPlay):
            case static_cast<InteractionType>(wollay::CampLesson):
                wollay::operateCamp(*this,*creature,interaction,*outgoing,changedZones);
                break;
            case InteractionCrownOrder:
                crownshop::fulfill(*this,*creature,interaction,*outgoing);
                break;
            case InteractionBrowseShop: {
                if (!m_client) {
                    Creature *seller = creatureByID(shopping::sellerId(interaction));
                    if(seller && !interactionLine(creature->sightPosition(),seller->sightPosition(),6.f))break;
                    // Patch 727 (NightService.h shutForNight): a seller at home for the night keeps it shut.
                    if(seller && night_service::shutForNight(*this,*seller))break;
                    // 2.2.17 (NightService.h): a closed seller (at supper, a stall cook) opens the counter for the customer.
                    if(seller && night_service::serve(*this,*seller,*creature,*outgoing))break;
                    if(seller && wollay::knockPortCounter(*this,*creature,*seller,*outgoing))break;
                    if (seller && shopping::canServe(*creature, *seller) && !seller->m_opponentId) {
                        wollay::crossings::finishLots(seller->m_inventory,seller->m_entityData.questZone[2],seller->m_entityData.level);
                        seller->m_shopServiceMs = 1600;
                        crownshop::view(*this,*creature,*seller,*outgoing);
                    }
                }
                break;
            }
            case InteractionTalk:
                // An innkeeper lets the player sleep from six in the evening to seven in the morning of the next
                // day.
                if (m_client)
                    break;
                for (std::map<long long, Creature *>::iterator other = m_creatures.begin(); other != m_creatures.end();
                     other++) {
                    Creature *npc = other->second;
                    if (!npc || !(npc->m_entityData.spawnSlot == interaction.position))continue;
                    if(!interactionLine(creature->sightPosition(),npc->sightPosition(),6.f))continue;
                    // Patch 726: the Cloud Parrot's song (ChoirBird.h). Every other island bird is an animal.
                    if (choir::request(interaction.homeRevision) &&
                        choir::bird(npc->m_entityData.race,npc->m_entityData.questZone[2],npc->m_entityData.hostilityType,npc->m_entityData.name)) {
                        heights::choirTalk(*this,*creature,interaction,*outgoing);
                        break;
                    }
                    // A walker stops, turns and stays for the conversation (TalkHold.h).
                    // 2.2.17: a sleeper spoken to gets out of bed and turns to the traveler (NightService.h).
                    if(creature->m_entityData.hostilityType==HostilityPlayer)night_service::wake(*this,*npc,*creature,*outgoing);
                    if(creature->m_entityData.hostilityType==HostilityPlayer)talkhold::begin(*npc,*creature);
                    if(npc->m_entityData.questZone[2]==wollay::CrownTravelerTag && wollay::greetIria(*this,*creature,*npc,*outgoing))break;
                    if (quests::actor(npc->m_entityData.questZone[2])) {
                        guild::scenarioTalk(*this,*creature,*npc,*outgoing);
                        break;
                    }
                    // Patch 731: the king or queen of a grand capital (QuestScenarios.inl royalAudience).
                    if (settlement_voices::monarch(npc->m_entityData.questZone[2]) &&
                        guild::royalAudience(*this,*creature,*npc,*outgoing))
                        break;
                    if (guild::actor(npc->m_entityData.questZone[2])) {
                        guild::talk(*this,*creature,*npc,*outgoing);
                        break;
                    }
                    // Scripted quest people and props have their own validated verbs.
                    if ((npc->m_entityData.questZone[2] & 0xffff0000) == 0x51540000) break;
                    if (local::resident(npc->m_entityData.questZone[2])) {
                        local::talk(*this,*creature,*npc,interaction,*outgoing);
                        break;
                    }
                    if (wollay::pilgrim(npc->m_entityData.questZone[2])) {
                        wollay::meetPilgrim(*this,*creature,*npc,*outgoing);
                        break;
                    }
                    const int wardJob=wollay::wardRole(*npc);
                    if(wardJob==wollay::Wayfarer && wollay::hearWayfarersVigil(*this,*creature,*npc,*outgoing))break;
                    if(wardJob==wollay::Guard && wollay::greetRoadGuard(*this,*creature,*npc,*outgoing))break;
                    if (wardJob==wollay::PitPorter || wardJob==wollay::Lampwright) {
                        wollay::settleWardDispute(*this,*creature,*npc,*outgoing,interaction);
                        break;
                    }
                    if (wardJob==wollay::Merchant || wardJob==wollay::Baker || wardJob==wollay::Keeper) {
                        // Guests can use the furnished bed to sleep. Talking over supper leaves the clock alone.
                        wollay::wardBarter(*this,*creature,*npc,*outgoing);
                        break;
                    }
                    // 2.2.11: no instant pay-to-make-it-day in new worlds; a night is a rented room's
                    // bed (InnRooms.h).
                    if (npc->m_entityData.classType == ClassInnkeeper && !(m_livingGeography && m_marketTerritories >= 7) &&
                        (m_time >= 18 * MillisecondsPerHour || m_time <= 6 * MillisecondsPerHour)) {
                        m_day++;
                        m_time = 7 * MillisecondsPerHour;
                        ServerUpdates::SoundPacket sound;
                        sound.sound = SoundLevelUp2;
                        sound.position = creature->m_entityData.position;
                        sound.volume = 0.75f;
                        outgoing->sounds.push_back(sound);
                        resetCreatures();
                        clearRegionPopulationState(outgoing);
                        break;
                    }
                    if (npc->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagHasDialog))
                        break;
                }
                break;
            case InteractionCallCompanion:
                if(!m_client)wollay::callPet(*this,*creature,*outgoing);
                break;
            case InteractionPickUp: {
                // A dropped item of the zone within four blocks.
                if (m_client)
                    break;
                plasma::Vector<3, int> &id = interaction.position;
                Zone *zone = this->zone(id[0], id[1]);
                if (!zone)
                    break;
                const int index=drop_selection::resolve(*zone,interaction);
                if (index < 0)
                    break;
                const auto dropped = zone->m_items[index];
                if (dropped.hiddenTimeRemaining>0 ||
                    !dropped.availableTo(creature->m_id, creature->m_entityData.name))
                    break;
                // 2.2.18 (ReachableDrops.h): within reach, a thin obstacle in the sight line does not refuse it.
                if(!reachable_drops::reachable(*this,creature->sightPosition(),creature->m_entityData.position,dropped.position))break;
                const bool homeDelivery = (dropped.flags & wollay::HomeDeliveryFlag) != 0;
                if (!creature->canUseFormula(dropped.item) || (creature==m_localPlayer && !creature->canTakeItem(dropped.item)) ||
                    (homeDelivery && (interaction.homeRevision != int(dropped.rotation) ||
                                      !wollay::privateDelivery(*this,interaction))) ||
                    (!homeDelivery && interaction.homeRevision != 0) ||
                    !(16.0f >=
                      plasma::Vector<3, float>(dropped.position - creature->m_entityData.position).squaredLength()))
                    break;
                // Patch 733 (SupplyRuns.h): a crate of ingredients is lifted into the arms, never put in the bag.
                if (ambush::supply::crate(dropped.item)) {
                    if (ambush::supply::lift(*this,*creature,*zone,index,*outgoing)) changedZones.insert(zone);
                    break;
                }
                if (dropped.flags&(1<<ZoneItemFlagGeneratedMaterial))
                    voices::takeGuardedRelic(*this,interaction,int(dropped.position[0]),int(dropped.position[1]),*outgoing);
                const bool treasury=(dropped.flags&town_depths::CacheFlag)!=0;
                if(!bank_catch::collect(m_database,*zone,dropped))break;
                if(homeDelivery && !wollay::takeHomeDelivery(*this,*zone,index))break;
                // The town's single cache receipt is the last check before the grant,
                // so a refused pickup leaves the cache claimable on a retry.
                if(treasury && !town_depths::claimCache(*this,*zone,creature->m_entityData.position)) break;
                changedZones.insert(zone);
                ServerUpdates::ItemPickupPacket pickup;
                pickup.creatureId = creature->m_id;
                pickup.item = dropped.item;
                outgoing->pickedUpItems.push_back(pickup);
                playtest::acceptedGroundItem(*this,*creature,*zone,index,dropped);
                if (creature == m_localPlayer && dropped.item.category != ItemCategoryManaCube)
                    creature->m_inventory.add(dropped.item, -1);
                // 2.2.19: a picked plant or mineral is Crafting & Gathering practice (SkillTreeFx.h).
                if (guild::renewable(dropped) && dropped.item.category == ItemCategoryMaterial)
                    skill_tree::practice(*creature, skill_tree::PracticeCraft, skill_tree::pace::Gather); // 2.2.20: pace
                // 2.2.18: Forager and Bountiful (SkillTreeFx.h): a picked plant or mineral now and then gives one more.
                if (guild::renewable(dropped) && dropped.item.category == ItemCategoryMaterial &&
                    (float)rand() / float(RAND_MAX) < std::clamp(skill_tree::fx(*creature, skill_tree::FxForage), 0.f, .9f)) {
                    const bool room=interaction.unused12a>=0 && (creature!=m_localPlayer || creature->canTakeItem(dropped.item));
                    if(room) {
                        outgoing->pickedUpItems.push_back(pickup);
                        if(creature==m_localPlayer)creature->m_inventory.add(dropped.item,-1);
                    } else {
                        dropReservedItem(dropped.item,dropped.position,dropped.rotation,1.f,&changedZones,creature);
                    }
                }
                ServerUpdates::SoundPacket sound;
                sound.sound = SoundPickup;
                sound.pitch = (float)rand() * 0.1f / float(RAND_MAX) + 1.0f;
                sound.position = creature->m_entityData.position;
                outgoing->sounds.push_back(sound);
                if (guild::renewable(dropped) || treasury) {
                    // Picking a plant sheds a few leaves, a mineral a little grit, and an
                    // opened cache a short glint of coin. Kept to one small burst.
                    const int g=dropped.item.category==ItemCategoryMaterial?dropped.item.id-guild::FirstGather:-1;
                    const bool mineral=g==6 || g==9 || g==10 || g==15 || g==17;
                    ServerUpdates::ParticlePacket burst;
                    burst.position=dropped.position+plasma::Vector<3,Fixed>(0,0,.25f);
                    burst.type=treasury || mineral?ParticleGlow:ParticleLeaf;
                    burst.color=treasury?plasma::Vector<4,float>(1.f,.84f,.42f,.9f):
                                mineral?plasma::Vector<4,float>(.84f,.82f,.78f,.8f):plasma::Vector<4,float>(.52f,.76f,.40f,1.f);
                    burst.count=treasury?7:4;burst.size=treasury?.09f:.1f;burst.spread=.3f;
                    burst.acceleration={0,0,treasury?1.1f:.55f};
                    outgoing->particles.push_back(burst);
                }
                if (!homeDelivery) {
                    // 2.2.17: field and wild produce ripens again a third of a day later (FarmPlots.h).
                    if(m_livingGeography && wollay::farm::growingCrop(dropped)) {
                        wollay::farm::harvest(zone->m_items[index],*this);zone->m_modified=true;
                    } else if(guild::renewable(dropped) ||
                          (zone->m_cavernLandscape && zone->m_depthTownX>=0 &&
                           dropped.flags==(1<<ZoneItemFlagGeneratedMaterial) &&
                           dropped.position[2]<Fixed(zone->m_depthGrade-8) &&
                           dropped.item.category==ItemCategoryMaterial &&
                           (dropped.item.id==MaterialItemHeartflower || dropped.item.id==MaterialItemMushroom)))
                    zone->m_items[index].hiddenTimeRemaining=wollay::farm::produce(dropped)?wollay::farm::RegrowMs:300000;
                    else zone->m_items.erase(zone->m_items.begin() + index);
                }
                glade::found(*this,*creature,dropped,*outgoing,changedZones);
                if (treasury) {
                    zone->m_modified = true;
                    saveZone(zone);
                }
                break;
            }
            case InteractionUseObject: {
                // Using an object ends stealth (ability 79).
                if (creature->m_entityData.currentAbility == AbilitySneak) {
                    creature->m_entityData.currentAbility = AbilityNone;
                    creature->m_stealth = 0.0f;
                }
                plasma::Vector<3, int> &id = interaction.position;
                Zone *zone = this->zone(id[0], id[1]);
                if (!zone || id[2] < 0)
                    break;
                std::vector<Zone::Object> &objects = zone->m_objects;
                if (id[2] >= (int)objects.size())
                    break;
                Zone::Object &object = objects[id[2]];
                if((m_vigil && vigil::fixture(object.unused38)))break;
                if(creature->m_entityData.hostilityType==HostilityPlayer && !wollay::scarTagged(object.unused38) &&
                   !canTouch(creature->sightPosition(),object,5.f))break;
                // Patch 712: the traveler's choice at a woken waystone (Waystones.inl).
                if (interaction.homeRevision==town_depths::WaystoneTravel && town_depths::expeditionFixture(object.unused38)) {
                    if (!m_client) town_depths::waystoneTravel(*this,*zone,*creature,id[2],int(interaction.pickupKey),*outgoing);
                    break;
                }
                if (town_depths::worksite(object.unused38) || town_depths::expeditionFixture(object.unused38) ||
                    town_depths::poiFixture(object.unused38)) {
                    if (m_client || town_depths::operateWorksite(*this,*zone,*creature,id[2],*outgoing,changedZones))break;
                    zone->m_modified=true; // unlocked chest proceeds through the native loot transaction
                    changedZones.insert(zone);
                }
                if (object.unused38==wollay::FoundryPump) {
                    wollay::useFoundryPump(*this,*zone,*creature,interaction,*outgoing);
                    break;
                }
                if (object.unused38==wollay::WardBellRope) {
                    auto hand=object.position;
                    hand[2]+=Fixed(1);
                    auto ear=creature->m_entityData.position;
                    ear[2]+=Fixed(1);
                    if (m_client || creature->m_entityData.hp<=0 || !inRange(ear,hand,false,5.f) ||
                        (object.active==StaticObjectActive && object.transitionTime<1900)) break;
                    object.active=StaticObjectActive;
                    object.transitionTime=0;
                    outgoing->objects.push_back(ServerUpdates::ZoneObjectPacket(id,object));
                    ServerUpdates::SoundPacket toll;
                    toll.sound=wollay::WardBellPeal;toll.position=object.position;toll.position[2]+=10.f;
                    toll.pitch=1.f;toll.volume=.88f;outgoing->sounds.push_back(toll);
                    break;
                }
                if(country::fitting(object.unused38)) {
                    country::use(*this,*zone,*creature,interaction.position[2],interaction.homeRevision<0,*outgoing);
                    break;
                }
                if(freight::fixture(object.unused38)) {
                    if(!m_client)freight::operate(*this,*zone,*creature,interaction,*outgoing);
                    break;
                }
                if(object.unused38==guild::ArchiveDesk)break; // patch 725: the atlas desk answers nothing now
                if(guild::notice(object.unused38) || guild::guildPost(object.unused38)) {
                    // 2.2.8: a notice taken from the guild board (the card's Accept).
                    if(!m_client && guild::notice(object.unused38))
                        guild::readNotice(*this,*creature,object,interaction.homeRevision,*outgoing);
                    break;
                }
                if (guild::surveyFind(object.unused38)) {
                    if(!m_client)guild::inspectSurvey(*this,*zone,*creature,object,*outgoing);
                    break;
                }
                if(heights::reachMarked(object.unused38)) {
                    if(!m_client && (object.unused38&0xffff)==heights::BoneWords)legends::readWhaleRest(*this,*zone,*creature,interaction,*outgoing);
                    break;
                }
                if (hill::heart(object.unused38) || hill::shell(object.unused38)) {
                    if (!m_client) hill::use(*this,*zone,*creature,interaction,*outgoing);
                    break;
                }
                if (local::tagged(object.unused38)) {
                    if (!m_client) local::use(*this,*zone,*creature,interaction,*outgoing);
                    break;
                }
                if (voices::marked(object.unused38)) {
                    if (!m_client) voices::operate(*this,*zone,*creature,interaction,*outgoing);
                    break;
                }
                if (ancients::marked(object.unused38)) {
                    if (!m_client) ancients::operate(*this,*zone,*creature,interaction,*outgoing);
                    break;
                }
                if (wollay::roadOffice(object.unused38)) {
                    if (!m_client) wollay::useRoadOffice(*this,*zone,*creature,interaction,*outgoing);
                    break;
                }
                // 2.2.40: the Endless Tower's stairs and crystals (EndlessTower.h).
                if (endless_tower::tagged(object.unused38)) {
                    if (!m_client) endless_tower::operate(*this,*zone,*creature,interaction,*outgoing,&changedZones);
                    break;
                }
                if (wollay::scarTagged(object.unused38)) {
                    if (!m_client) wollay::operateScar(*this,*zone,*creature,interaction,*outgoing);
                    break;
                }
                if (wollay::isTravelCamp(object) && wollay::campRole(object)!=wollay::Hearth &&
                    wollay::campRole(object)!=wollay::FirstBed && wollay::campRole(object)!=wollay::SecondBed) {
                    wollay::operateCamp(*this,*creature,interaction,*outgoing,changedZones);
                    break;
                }
                if (wollay::isHome(object)) {
                    if (!m_client)
                        wollay::operateHome(*this,*zone,*creature,interaction,*outgoing,changedZones);
                    break;
                }
                if (object.type == StaticObjectRuneStone) {
                    // A rune stone takes the local player to the stone it is linked with (linkedObjectIndex) in the
                    // nearest object's zone.
                    if (creature != m_localPlayer)
                        break;
                    plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
                    plasma::Vector<3, int> nearest = nearestObject(position);
                    Zone *target = this->zone(nearest[0], nearest[1]);
                    if (!target || object.linkedObjectIndex < 0 ||
                        object.linkedObjectIndex >= (int)target->m_objects.size())
                        break;
                    ServerUpdates::SoundPacket sound;
                    sound.sound = SoundUpgrade2;
                    sound.pitch = 1.0f;
                    sound.position = position;
                    outgoing->sounds.push_back(sound);
                    position = target->m_objects[object.linkedObjectIndex].position +
                               plasma::Vector<3, Fixed>(Fixed(2), Fixed(0), Fixed(0));
                    break;
                }
                // 2.2.11 (InnRooms.h): an inn's guest bed is only for the traveler who rented that room
                // (the client proves it with the room's token); the keeper's own bed is not offered.
                // A guest who lies down there sleeps the night out (the seat loop above).
                if (object.type == StaticObjectBed && wollay::inns::bed(object.unused38)) {
                    const int room = wollay::inns::room(object.unused38);
                    if (!room || object.occupantId != 0 || (!m_client && !wollay::inns::admitted(*this,*creature,object)) ||
                        interaction.homeRevision != (wollay::inns::RentToken | room) ||
                        creature->m_entityData.hostilityType != HostilityPlayer)
                        break;
                    if (!m_client) {
                        object.unused38 |= wollay::inns::Resting;
                        object.transitionTime = 0;
                    }
                }
                if (rest_seat::free(object,*creature)) {
                    // Sitting down or lying down on it.
                    if (!m_client) {
                        object.occupantId = creature->m_id;
                        // Each mat starts its own shared-rest clock on the host.
                        // The seat update sends the same elapsed time to every guest.
                        if (object.type==StaticObjectSleepingMat && wollay::isTravelCamp(object))
                            object.transitionTime=0;
                        rest_seat::settle(*this,object,id,*creature);
                        outgoing->objects.push_back(ServerUpdates::ZoneObjectPacket(id, object));
                    }
                    creature->m_entityData.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                    break;
                }
                if (m_client)
                    break;
                // A stocked chest (state 2) spills its inventory on first use.
                if (object.type == StaticObjectChest && object.active == StaticObjectStockedChest) {
                    zone->m_modified = true; // A spill can land in a neighboring zone.
                    // 2.2.17 (the player: "opened a chest and couldn't pick up the item it dropped"): Alpha
                    // scattered the stock up to two blocks round the chest's foot at the chest's height.
                    // Against a house wall, in a camp tent, a falls cave or a cave pocket, pieces landed
                    // inside the wall or the rock, where the pickup's sight line (interactionLine, host
                    // and client) never reaches them, or past the four-block pickup reach. Each piece
                    // now lands on open floor on the opener's side of the chest, outside the chest's
                    // box, within reach and in sight of the opener; failing every spot, at the
                    // opener's feet. The same three rand() draws are taken per piece.
                    const auto &opener = creature->m_entityData;
                    const plasma::Vector<3, Fixed> openerEye = creature->sightPosition();
                    plasma::Vector<3, float> chestHalf = object.size * 0.5f;
                    if (object.rotation % 2 != 0)
                        std::swap(chestHalf[0], chestHalf[1]);
                    float towardX = (float)(opener.position[0] - object.position[0]);
                    float towardY = (float)(opener.position[1] - object.position[1]);
                    const float towardLength = std::sqrt(towardX * towardX + towardY * towardY);
                    if (towardLength > 0.05f) {
                        towardX /= towardLength;
                        towardY /= towardLength;
                    } else {
                        towardX = 0.0f;
                        towardY = -1.0f;
                    }
                    const int chestFloor = toBlock(object.position[2]);
                    auto openCell = [&](int bx, int by, int bz) { return !getBlock(bx, by, bz, 0).isSolid(); };
                    auto spillSpot = [&](float jitterTurn, float jitterReach, plasma::Vector<3, Fixed> &spot) {
                        static const float turns[] = {0.0f, 28.0f, -28.0f, 55.0f, -55.0f, 85.0f, -85.0f, 120.0f, -120.0f};
                        static const float reaches[] = {1.3f, 1.8f, 0.9f, 2.4f};
                        for (float reach : reaches) {
                            for (float turn : turns) {
                                const float angle = (turn + jitterTurn) * 0.0174533f;
                                const float dx = towardX * std::cos(angle) - towardY * std::sin(angle);
                                const float dy = towardX * std::sin(angle) + towardY * std::cos(angle);
                                const float r = reach + jitterReach;
                                const float sx = (float)object.position[0] + dx * (chestHalf[0] + r);
                                const float sy = (float)object.position[1] + dy * (chestHalf[1] + r);
                                const int bx = (int)std::floor(sx), by = (int)std::floor(sy);
                                if (bx < 0 || by < 0 || !this->zone(bx / BlocksPerZone, by / BlocksPerZone))
                                    continue;
                                int floor = chestFloor - 4;
                                for (int z = chestFloor + 1; z >= chestFloor - 3; --z) {
                                    if (!getBlock(bx, by, z - 1, 0).isSolid() || !openCell(bx, by, z) ||
                                        !openCell(bx, by, z + 1))
                                        continue;
                                    floor = z;
                                    break;
                                }
                                if (floor < chestFloor - 3)
                                    continue;
                                // Off the chest's own box (and its lid), with a little room.
                                const float ox = sx - (float)object.position[0], oy = sy - (float)object.position[1];
                                if (std::fabs(ox) < chestHalf[0] + 0.35f && std::fabs(oy) < chestHalf[1] + 0.35f)
                                    continue;
                                const plasma::Vector<3, Fixed> floorAt =
                                    plasma::Vector<3, Fixed>(Fixed(sx), Fixed(sy), Fixed(floor));
                                if (plasma::Vector<3, float>(floorAt - opener.position).squaredLength() > 14.5f)
                                    continue;
                                if (!interactionLine(openerEye, floorAt + plasma::Vector<3, Fixed>(0, 0, .18f), 5.f))
                                    continue;
                                spot = floorAt;
                                return true;
                            }
                        }
                        return false;
                    };
                    std::vector<std::vector<ItemStack>> &tabs = object.inventory.m_inventoryTabs;
                    for (int tab = 0; tab < (int)tabs.size(); tab++) {
                        for (std::vector<ItemStack>::iterator stack = tabs[tab].begin(); stack != tabs[tab].end();
                             stack++) {
                            ItemStack &entry = *stack;
                            while (entry.quantity != 0) {
                                // The original draws y, x (the offset is built first), then the rotation.
                                plasma::Vector<3, Fixed> offset(
                                    plasma::Vector<3, float>(2.0f - (float)rand() * 4.0f / float(RAND_MAX),
                                                             2.0f - (float)rand() * 4.0f / float(RAND_MAX), 0.0f));
                                const float spin = (float)rand() * 360.0f / float(RAND_MAX);
                                // The old offset (-2..2 a side) only spreads the pieces: up to 20 degrees
                                // round and a quarter block out along the chosen spot.
                                plasma::Vector<3, Fixed> landing;
                                // 2.2.18 (ReachableDrops.h): a spot the opener's body fits on, near and in
                                // reach; else straight into the traveller's bag; else on their own footing.
                                if (reachable_drops::applies(*this)) {
                                    if (reachable_drops::spill(*this, object, *creature, (float)offset[0] * 10.0f,
                                                               ((float)offset[1] + 2.0f) * 0.0625f, landing)) {
                                        dropItem(entry.item, landing, spin, 1.0f, &changedZones);
                                    } else if (creature->m_entityData.hostilityType == HostilityPlayer &&
                                               entry.item.category != ItemCategoryManaCube && creature->canTakeItem(entry.item)) {
                                        ServerUpdates::ItemPickupPacket straight;
                                        straight.creatureId = creature->m_id;
                                        straight.item = entry.item;
                                        outgoing->pickedUpItems.push_back(straight);
                                        if (creature == m_localPlayer)
                                            creature->m_inventory.add(entry.item, -1);
                                    } else {
                                        landing = plasma::Vector<3, Fixed>(
                                            opener.position[0], opener.position[1],
                                            opener.position[2] - Fixed(opener.appearance.size[2] * 0.5f));
                                        dropReservedItem(entry.item, landing, spin, 1.0f, &changedZones, nullptr, false);
                                    }
                                    entry.removeOne();
                                    continue;
                                }
                                if (!spillSpot((float)offset[0] * 10.0f, ((float)offset[1] + 2.0f) * 0.0625f, landing))
                                    landing = plasma::Vector<3, Fixed>(
                                        opener.position[0], opener.position[1],
                                        opener.position[2] - Fixed(opener.appearance.size[2] * 0.5f));
                                dropItem(entry.item, landing, spin, 1.0f, &changedZones);
                                entry.removeOne();
                            }
                        }
                    }
                }
                // Doors, windows, levers and chests toggle.
                // Patch 737 (InnRegister.h lockedTo): an inn's guest room door opens only for the guest who rented
                // the room (or for anyone letting themselves out of it).
                if (!m_client && object.type == StaticObjectDoor && (object.unused38 & house_doors::GuestRoom) &&
                    house_doors::is(object) && creature->m_entityData.hostilityType == HostilityPlayer &&
                    wollay::inns::lockedTo(*this, *creature, object))
                    break;
                if (object.type == StaticObjectLever || object.type == StaticObjectDoor ||
                    object.type == StaticObjectBigDoor || object.type == StaticObjectWindow ||
                    object.type == StaticObjectChest) {
                    setObjectActive(&object, outgoing, object.active == StaticObjectInactive);
                    outgoing->objects.push_back(ServerUpdates::ZoneObjectPacket(id, object));
                    // 2.2.16: a town door keeps what the traveller did with it; a pair moves together.
                    if (house_doors::is(object) && creature->m_entityData.hostilityType == HostilityPlayer)
                        house_doors::used(*this, *zone, id[2], *outgoing);
                }
                // A lever sets its linked object (linkedObjectIndex) to its own state; the packet sent is the
                // lever's.
                if (object.type == StaticObjectLever) {
                    int linked = object.linkedObjectIndex;
                    if (linked < 0 || linked >= (int)objects.size())
                        break;
                    setObjectActive(&objects[linked], outgoing, object.active != StaticObjectInactive);
                    outgoing->objects.push_back(ServerUpdates::ZoneObjectPacket(id, object));
                }
                break;
            }
            case InteractionUseConsumable:
                if (m_client)
                    break;
                // Drinking is timed by the visible action; a button packet alone cannot give a second dose.
                if(remedies::index(interaction.item)>=0)break;
                if (interaction.item.category == ItemCategoryConsumable && interaction.item.id == ConsumableBomb) {
                    // A bomb: a creature of race 144 at the player's place, with the item's level.
                    long long id = 0;
                    for (std::map<long long, Creature *>::iterator other = m_creatures.begin();
                         other != m_creatures.end(); other++) {
                        if (other->second && other->first < id)
                            id = other->first;
                    }
                    id--;
                    Creature *bomb = new Creature(id);
                    m_creatures[id] = bomb;
                    bomb->m_entityData.position = creature->m_entityData.position;
                    bomb->m_entityData.level = interaction.item.level;
                    int &race = bomb->m_entityData.race;
                    race = RaceBomb;
                    if (mycology::sporeBomb(interaction.item)) mycology::armBomb(*bomb, *creature);
                    mining::lightBomb(id, interaction.item); // 2.2.222: its strength against ore (MiningStrike.h)
                    bomb->m_entityData.hostilityType = HostilityAttackableObject;
                    fillAppearance(race, bomb->m_entityData.appearance, 0);
                } else {
                    // Food and potions heal by their effect value.
                    float healing = interaction.item.effectValue();
                    creature->m_entityData.hp += healing;
                    ServerUpdates::SoundPacket sound;
                    plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
                    sound.position = position;
                    sound.pitch = 1.0f;
                    sound.sound = SoundDrink2;
                    outgoing->sounds.push_back(sound);
                    HitPacket heal;
                    heal.position = position;
                    heal.targetId = creature->m_id;
                    heal.attackerId = 0;
                    heal.damage = -healing;
                    heal.critical = 0;
                    outgoing->hits.push_back(heal);
                }
                break;
            case InteractionBuild: {
                // A building model (buildingModel) placed in front of the creature, turned by rotation quarter
                // turns: its voxels become blocks, empty voxels between its lowest and highest voxel inside air.
                if (m_client)
                    break;
                Sprite *model = buildingSprite(creature->m_entityData.buildingModel);
                if (!model)
                    break;
                plasma::Vector<3, int> base = buildingPosition(plasma::Vector<3, int>(
                    creature->m_entityData.position + plasma::Vector<3, Fixed>(creature->m_entityData.attackRotation) +
                    plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.5f, 0.5f, 0.5f))));
                plasma::Matrix<float> placement;
                placement.identity();
                placement.rotateZ((float)(signed char)creature->m_entityData.interactionState * 90.0f);
                placement.translate((float)model->sizeX() * -0.5f, (float)model->sizeY() * -0.5f, 0.0f);
                enterZones();
                for (int x = 0; x < model->sizeX(); x++) {
                    for (int y = 0; y < model->sizeY(); y++) {
                        int lowest = model->sizeZ();
                        int highest = 0;
                        for (int z = 0; z < model->sizeZ(); z++) {
                            if (model->voxel(x, y, z) != Sprite::s_emptyVoxel) {
                                if (z < lowest)
                                    lowest = z;
                                if (z > highest)
                                    highest = z;
                            }
                        }
                        for (int z = 0; z < model->sizeZ(); z++) {
                            plasma::Vector<3, unsigned char> color;
                            color = model->voxel(x, y, z);
                            plasma::Vector<3, int> block(
                                plasma::Vector<3, Fixed>(base) +
                                plasma::Vector<3, Fixed>(placement *
                                                         (plasma::Vector<3, float>((float)x, (float)y, (float)z) +
                                                          plasma::Vector<3, float>(0.5f, 0.5f, 0.5f))));
                            if (color == Sprite::s_emptyVoxel) {
                                if (z > lowest && z < highest)
                                    setBlock(block[0], block[1], block[2], Block(color, (1 << BlockFlagInterior)), 0);
                            } else if (!(getBlock(block[0], block[1], block[2], 0).type & (1 << BlockFlagInterior))) {
                                setBlock(block[0], block[1], block[2],
                                         Block(color, (1 << BlockFlagInterior) | BlockBuilding), 0);
                                ServerUpdates::BlockPacket change;
                                change.block = Block(color, (1 << BlockFlagInterior) | BlockBuilding);
                                change.day = m_day;
                                change.position = plasma::Vector<3, int>(block[0], block[1], block[2]);
                                outgoing->blocks.push_back(change);
                            }
                        }
                    }
                }
                if (!m_localPlayer) {
                    float baseY = (float)base[1];
                    float baseX = (float)base[0];
                    computeLight(
                        (int)(baseX - (float)model->sizeX() * 0.5f), (int)(baseY - (float)model->sizeY() * 0.5f),
                        (int)((float)model->sizeY() * 0.5f + baseX), (int)((float)model->sizeZ() * 0.5f + baseY), 8, 0);
                }
                int &baseX = base[0];
                int &baseY = base[1];
                removeUnsupportedPlants(baseX, baseY, baseX + model->sizeX(), baseY + model->sizeY());
                Zone *zone = this->zone(baseX / BlocksPerZone, baseY / BlocksPerZone);
                if (zone) {
                    Zone::Building building;
                    building.position = base;
                    building.model = creature->m_entityData.buildingModel;
                    zone->m_buildings.push_back(building);
                    buildingZones.insert(zone);
                }
                leaveZones();
                break;
            }
            case InteractionJourneyArt:
                journey::input(*this,*creature,interaction,*outgoing,changedZones);
                break;
            case InteractionFish:
                if (!m_client) angling::input(*this,*creature,interaction,*outgoing,changedZones);
                break;
            case InteractionDrop:
                // Dropping the interaction's item at the creature's feet.
                if (m_client)
                    break;
                {
                    Item remainder=interaction.item;
                    const int used=guild::consignUnits(*this,*creature,remainder);
                    if(!used){dropItem(remainder,creature->m_entityData.position,0.f,1.f,&changedZones);glade::offer(*this,*creature,remainder,*outgoing,changedZones);}
                    else if(remainder.category==ItemCategoryMaterial && remainder.level>used) {
                        remainder.level-=static_cast<short>(used);
                        dropItem(remainder,creature->m_entityData.position,0.f,1.f,&changedZones);
                    }
                }
                {
                    ServerUpdates::SoundPacket sound;
                    sound.sound = SoundDrop;
                    sound.position = creature->m_entityData.position;
                    outgoing->sounds.push_back(sound);
                }
                break;
            }
        }
        if (!m_client) {
            creature->m_interactions.clear();
        }
        if (creature->m_entityData.hp > creature->maxHP())
            creature->m_entityData.hp = creature->maxHP();
        {
            NOVA_SCOPE(CreatureRoute);
            wollay::greetRoadCompanion(*this,*creature,milliseconds);
            guild::tick(*this,*creature,milliseconds,*outgoing);
            journey::tick(*this,*creature,milliseconds,*outgoing,changedZones);
        }
        if (0.0f >= creature->m_entityData.hp)
            continue;
        NOVA_SPAN_END(CreatureEarly);
        NOVA_SPAN(CreatureThink);
        // A computer-controlled creature thinks every 32 ms (not while stunned).
        if (creature->m_entityData.hostilityType != HostilityPlayer && !m_client) {
            if (creature->m_shoalFedMs>0)
                creature->m_shoalFedMs=(std::max)(0,creature->m_shoalFedMs-milliseconds);
            if (creature->m_shopServiceMs > 0) {
                creature->m_shopServiceMs = (std::max)(0, creature->m_shopServiceMs - milliseconds);
                creature->m_entityData.acceleration[0] = creature->m_entityData.acceleration[1] = 0.f;
                creature->m_entityData.velocity[0] = creature->m_entityData.velocity[1] = 0.f;
                // 2.2.17 (NightService.h): a counter opened out of hours for one customer closes again.
                if (creature->m_shopServiceMs == 0 && creature->m_serveRestore >= 0) {
                    creature->m_entityData.classType = static_cast<unsigned char>(creature->m_serveRestore);
                    creature->m_serveRestore = -1;
                }
            }
            if (creature->m_awakeMs > 0)
                creature->m_awakeMs = (std::max)(0, creature->m_awakeMs - milliseconds);
            if (creature->m_travelCalmMs > 0) {
                creature->m_travelCalmMs=(std::max)(0,creature->m_travelCalmMs-milliseconds);
                creature->m_entityData.acceleration=plasma::Vector<3,float>(0.f,0.f,0.f);
            }
            creature->m_behaviorTime += milliseconds;
            const bool midExchange=creature->m_talkWithNeighbour && creature->m_talkHoldMs>900;
            const bool heldInTalk=talkhold::tick(*this,*creature,milliseconds);
            if(midExchange && !heldInTalk) rumors::breakExchange(*this,*creature,players,*outgoing);
            if (committedToCourt)creature->m_behaviorTime=0;
            const auto &self=creature->m_entityData;
            bool separate=false;
            if(m_livingGeography && self.hostilityType==HostilityFriendlyNpc && creature->m_behavior &&
               !creature->m_opponentId && creature->m_aggro.empty() && !creature->m_shopServiceMs &&
               !creature->m_streetActive && self.currentAbility==AbilityNone && !players.empty()) {
                NOVA_SCOPE(ResidentAttention);
                // A second traveler in the same district or floor keeps its residents at
                // full cadence. Distant and vertically separated workers still simulate.
                const int sx=int(self.position[0]),sy=int(self.position[1]);
                bool inReach=false,nearbyOnPlan=false;
                const auto *home=getRecord(self.questZone[0]/BlocksPerSceneryRecord,self.questZone[1]/BlocksPerSceneryRecord);
                const int reach=gallery_attention::occupiedReach(
                    home && home->kind==Region::Record::SceneryCity ? home->radius : 0.f);
                for(const auto *traveler:players) {
                    const auto &at=traveler->m_entityData.position;
                    const int dx=int(at[0])-sx,dy=int(at[1])-sy;
                    if(std::abs(dx)>reach || std::abs(dy)>reach)continue;
                    nearbyOnPlan=true;
                    if(std::abs(float(at[2]-self.position[2]))<32.f){inReach=true;break;}
                }
                separate=!inReach;
                if(inReach)++visibleLevel;else if(nearbyOnPlan)++otherLevel;
            }
            // 2.2.222: a fighting creature with nobody to fight, 128 blocks or more from every traveler (the
            // wide spawns now stand out to the drawn range), thinks at the off-screen cadence (FoeSpawns.h).
            const bool idleFar=!m_client && m_livingGeography && self.hostilityType==HostilityEnemy && self.hp>0.f &&
                !creature->m_opponentId && creature->m_aggro.empty() && foe_spawn::beyond(self.position,players,128.f);
            const unsigned frequency=gallery_attention::interval(separate || idleFar,creature->m_id);
            if(galleryReport.path && separate && creature->m_behaviorTime>=32 && creature->m_behaviorTime<frequency)
                ++galleryReport.deferred;
            if (!stoneHeld && !committedToCourt && creature->m_entityData.stunTime <= 0 && creature->m_behaviorTime >=frequency) {
                if(!m_client && !creature->m_streetDuty && self.hostilityType==HostilityFriendlyNpc &&
                   street_watch::civicFamily(self.questZone[2]))
                    creature->m_streetDuty=street_watch::classify(self.classType);
                NOVA_SPAN(StreetAlarms);
                const bool reacting=NOVA_ON(StreetAlarms) && !m_client && creature->m_streetDuty &&
                    self.hostilityType==HostilityFriendlyNpc &&
                    !creature->m_travelCalmMs && street_watch::respond(*this,*creature,creature->m_behaviorTime,*outgoing);
                NOVA_SPAN_END(StreetAlarms);
                if(reacting && heldInTalk)talkhold::release(*creature);
                if (!reacting && !heldInTalk && creature->m_travelCalmMs==0 && creature->m_shopServiceMs==0) {
                    NOVA_SCOPE(CreatureBehavior);
                    gallery_attention::Receipt::Clock::time_point began;
                    if(galleryReport.path)began=gallery_attention::Receipt::Clock::now();
                    bool tending=m_livingGeography &&
                        ecology::wildRoutine(*this,*creature,players,skyState,creature->m_behaviorTime,*outgoing,&huntingAnimals);
                    // 2.2.18 (IdleWatch.h): a townsperson left on one spot takes a few steps and comes back.
                    const bool idling=!tending && idle_watch::drive(*this,*creature,players,creature->m_behaviorTime,outgoing);
                    // 2.2.39: a townsperson listening to a traveler's set stands round them (Lifeways.h).
                    const bool listening=!tending && !idling && creature->m_listenTo &&
                        lifeway::listen(*this,*creature,creature->m_behaviorTime,outgoing);
                    if (!tending && !idling && !listening && creature->m_behavior)
                        creature->m_behavior->Update(creature,this,creature->m_behaviorTime,outgoing);
                    if (creature->m_awakeMs > 0) night_service::stayAwake(*this,*creature); // 2.2.17
                    if(galleryReport.path)galleryReport.visit(separate,std::chrono::duration<double,std::milli>(
                        gallery_attention::Receipt::Clock::now()-began).count(),creature->m_id);
                }
                creature->m_behaviorTime = 0;
            }
            if (creature->m_entityData.stunTime > 0)
                creature->m_entityData.setToggles((1 << CreatureToggleDodge), false);
        }
        // A bomb's fuse burns down its hp (2.5 % of a second's worth).
        if (creature->m_entityData.race == RaceBomb && !m_client) {
            creature->m_entityData.hp -= elapsed * 0.025f;
            if (0.0f > creature->m_entityData.hp)
                creature->m_entityData.hp = 0.0f;
        }
        // Following the path found for it, aiming at its last block.
        if (!m_client) {
            Creature::EntityData &entity = creature->m_entityData;
            entity.setToggles((1 << CreatureToggleDodge), false);
            if (!stoneHeld && !creature->m_path.empty() && entity.stunTime <= 0 && creature->m_shopServiceMs==0 && creature->m_talkHoldMs<=0) {
                entity.setToggles((1 << CreatureToggleFaceAim), false);
                if (followPath(creature, milliseconds)) {
                    finishPathSearch(creature);
                } else {
                    if (!creature->m_path.empty()) {
                        entity.setToggles((1 << CreatureToggleFaceAim), true);
                        entity.attackRotation = plasma::Vector<3, float>(
                            plasma::Vector<3, Fixed>(creature->m_path.back()) +
                            plasma::Vector<3, Fixed>(Fixed(0.5), Fixed(0.5), Fixed(0.5)) - entity.position);
                    }
                    entity.setToggles((1 << CreatureToggleDodge), true);
                }
            }
            // 2.2.20 (the player: NPCs "do animations in place for no reason", "wandering into walls"): a friendly
            // NPC pushing along its path without getting anywhere for 1.6 s (a walk cycle on the spot
            // against a wall, a post, a table or a closed door) stops there and searches afresh from where
            // it stands; stopped three times in 20 s on one walk, it gives the goal up (WalkPathBehavior::
            // blocked, 40 s), so its routine picks another place instead of walking on the spot.
            if (m_livingGeography && entity.hostilityType == HostilityFriendlyNpc && entity.hp > 0 &&
                !creature->m_opponentId && creature->m_aggro.empty()) {
                const unsigned now = unsigned(getClock());
                const bool pushing = !creature->m_path.empty() &&
                    entity.acceleration[0] * entity.acceleration[0] + entity.acceleration[1] * entity.acceleration[1] > 0.0f;
                const plasma::Vector<3, float> moved(entity.position - creature->m_pressAt);
                if (!pushing || moved.squaredLength() > 0.35f * 0.35f) {
                    creature->m_pressAt = entity.position;
                    creature->m_pressSince = now;
                } else if (now - creature->m_pressSince > 1600u) {
                    creature->clearPath();
                    entity.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                    entity.velocity[0] = entity.velocity[1] = 0.0f;
                    if (now - creature->m_pressStopAt > 20000u) creature->m_pressCount = 0;
                    creature->m_pressStopAt = now;
                    creature->m_pressSince = now;
                    if (++creature->m_pressCount >= 3) {
                        creature->m_pressCount = 0;
                        if (now - creature->m_walkLast < 3000u) {
                            creature->m_walkBlocked = creature->m_walkGoal;
                            creature->m_walkBlockedUntil = now + 40000u;
                            ++creature->m_walkGiveUps;
                        }
                    }
                }
            }
            shore::hold(*this, *creature); // land creatures stop at the shore (ShoreSense.h)
        }
        NOVA_SPAN_END(CreatureThink);
        NOVA_SPAN(CreatureAct);
        // The ability timers.
        creature->m_entityData.actionLockTime -= milliseconds;
        if (creature->m_entityData.actionLockTime > 0)
            creature->m_entityData.timeSinceAbility = creature->attackDuration() + 1;
        if (creature->m_entityData.actionLockTime < 0)
            creature->m_entityData.actionLockTime = 0;
        creature->m_entityData.slowedTime -= milliseconds;
        if (creature->m_entityData.slowedTime < 0)
            creature->m_entityData.slowedTime = 0;
        creature->m_entityData.sprintTime -= milliseconds;
        if (creature->m_entityData.sprintTime < 0)
            creature->m_entityData.sprintTime = 0;
        float &recovery = creature->m_entityData.revivalPenalty;
        if (0.0f > recovery) {
            recovery += seconds / 180.0f;
            if (recovery > 0.0f)
                recovery = 0.0f;
        }

        if(stoneHeld)petrify::stop(*creature);
        else updateCombatArt(creature, milliseconds, outgoing, &changedZones);
        // 2.2.18: an enemy's wind-up is shown (glint, ground mark, charge glow, flash), its strikes and stun
        // windows run (FoeTelegraph.inl).
        if (!stoneHeld && !m_client && m_livingGeography && outgoing && creature->m_entityData.hostilityType == HostilityEnemy)
            tell::native(*this, *creature, milliseconds, outgoing);
        // The ability in progress.
        switch (creature->m_entityData.currentAbility) {
        case AbilityTeleportToCity:
            // The local player is carried to the town square (a record of kind 1) of its region when the
            // anticipation ends.
            if (creature == m_localPlayer && creature->m_entityData.timeSinceAbility <= creature->anticipationTime() &&
                creature->m_entityData.timeSinceAbility + milliseconds > creature->anticipationTime()) {
                Region *region = regionAtColumn((int)m_localPlayer->m_entityData.position[0],
                                                (int)m_localPlayer->m_entityData.position[1]);
                if (region) {
                    Region::Record *record = region->m_records;
                    for (int x = 8; x != 0; x--) {
                        for (int y = 8; y != 0; y--, record++) {
                            if (record->kind != Region::Record::SceneryCity)
                                continue;
                            plasma::Vector<2, Fixed> &center = record->center;
                            plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
                            position[0] = center[0];
                            position[1] = center[1];
                            position[2] = 0;
                        }
                    }
                }
            }
            break;
        case Ability47:
        case AbilityIntercept:
            // A sound as the ability starts.
            if (creature->m_entityData.timeSinceAbility <= 0 &&
                creature->m_entityData.timeSinceAbility + milliseconds > 0) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.sound = SoundSmashJump;
                sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                outgoing->sounds.push_back(sound);
            }
            break;
        case AbilityBlock:
            // Charging: a sound when the anticipation ends, then one every 200 ms, higher with the charge.
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            if (creature->m_entityData.timeSinceAbility <= creature->anticipationTime() &&
                creature->m_entityData.timeSinceAbility + milliseconds > creature->anticipationTime()) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.sound = SoundShieldSwing;
                sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                outgoing->sounds.push_back(sound);
            }
            if ((creature->m_entityData.timeSinceAbility + milliseconds) / 200 !=
                creature->m_entityData.timeSinceAbility / 200) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.sound = SoundCharge2;
                sound.pitch = creature->m_entityData.charge * 0.5f + 1.0f;
                outgoing->sounds.push_back(sound);
            }
            break;
        // 2.2.15: the combo moves (CombatCombos.h) strike through this block like Alpha's slashes.
        NOVA_COMBO_CASES:
        case AbilityRightSlash:
        case AbilityLeftSlash:
        case Ability3:
        case Ability4:
        case AbilityPerforate:
        case AbilityRightStab:
        case AbilityLeftStab:
        case AbilityShieldAttack:
        case AbilityBlockJab:
        case AbilitySwirlStrike:
        case AbilityCrossedWeaponSweep:
        case AbilityLeftSweep:
        case AbilityRightSweep:
        case AbilityOverheadChop:
        case AbilityMonsterChargeStrike:
        case AbilityAmbush:
        case AbilityLeftDaggerPierce:
        case AbilityRightDaggerPierce:
        case AbilityKick:
        case AbilityRangerKick:
        case AbilityFireSwirl:
        case AbilityFireVortex:
        case AbilityWaterSwirl:
        case AbilityWaterVortex:
        case AbilityForwardRoll:
        case AbilitySmash:
        case AbilityTwoHandedSweep:
        case AbilityTwoHandedThrust:
        case AbilityCrushStrike:
        case AbilityGuardianCrushStrike:
        case Ability62:
        case AbilityTwoHandedSpin:
        case AbilityTwoHandedSlam:
        case AbilityTwoHandedSwing:
        case AbilityHeadbutt:
        case AbilityHornCharge:
        case AbilityTailStrike:
        case AbilityShellSpin:
        case AbilityStomp:
        case AbilityBite:
        case AbilityDashForward:
        case AbilityDashLeft:
        case AbilityDashRight:
        case AbilityCyclone:
        case AbilityExplosion:
        case AbilityFireExplosion:
        case AbilityQuake:
        case Ability93:
        case AbilityBlockStrike: {
            // The melee attacks and close spells. A remote player's attack is its own client's business.
            if (!m_client && creature->m_entityData.hostilityType == HostilityPlayer && creature != m_localPlayer)
                break;
            int &time = creature->m_entityData.timeSinceAbility;
            // A ninja rolls into some attacks.
            int ability = creature->m_entityData.currentAbility;
            if (creature->m_entityData.classType == ClassRogue &&
                creature->m_entityData.specialization == SpecializationNinja &&
                (ability == AbilityAmbush || ability == AbilityPerforate || ability == AbilityKick) && time == 0)
                creature->m_entityData.rollTime = RollDurationMs;
            int anticipation = creature->anticipationTime();
            ability = creature->m_entityData.currentAbility;
            if (ability == AbilityExplosion || ability == AbilityFireExplosion) {
                // A shockwave: a rumble while gathering, a burst when it goes off.
                if (time < creature->anticipationTime() &&
                    (time + milliseconds) / SpellChannelSoundPeriodMs != time / SpellChannelSoundPeriodMs) {
                    ServerUpdates::SoundPacket sound;
                    sound.position = creature->m_entityData.position;
                    sound.sound = SoundChannel2;
                    sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                    outgoing->sounds.push_back(sound);
                }
                if (time - milliseconds < creature->anticipationTime() && time >= creature->anticipationTime()) {
                    ServerUpdates::ParticlePacket wave;
                    wave.position = creature->m_entityData.position;
                    wave.size = 0.25f;
                    wave.type = ParticleFire;
                    wave.spread = 20.0f;
                    wave.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 2.0f);
                    wave.count = ShockwaveParticleCount;
                    ServerUpdates::SoundPacket sound;
                    sound.position = creature->m_entityData.position;
                    sound.pitch = 1.0f;
                    sound.sound = SoundExplosion;
                    outgoing->sounds.push_back(sound);
                    outgoing->particles.push_back(wave);
                }
            } else if (ability == AbilityFireSwirl || ability == AbilityFireVortex || ability == AbilityWaterSwirl ||
                       ability == AbilityWaterVortex) {
                // A close spell: a rumble while gathering, then a burst of fire or (water mages) water at the aim.
                if (time < creature->anticipationTime() && (time + milliseconds) / 200 != time / 200) {
                    ServerUpdates::SoundPacket sound;
                    sound.position = creature->m_entityData.position;
                    sound.sound = SoundChannel2;
                    sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                    outgoing->sounds.push_back(sound);
                }
                if (time < creature->anticipationTime() && time + milliseconds >= creature->anticipationTime()) {
                    ServerUpdates::ParticlePacket burst;
                    burst.position = creature->m_entityData.position +
                                     plasma::Vector<3, Fixed>(creature->m_entityData.attackRotation);
                    burst.size = 0.25f;
                    // Particle RGBA palette for this effect; channels and alpha stay together.
                    if (creature->m_entityData.specialization == SpecializationWater) {
                        burst.color = plasma::Vector<4, float>(0.0f, 0.2f, 1.0f, 1.0f);
                        burst.type = ParticleGlow;
                    } else if (mage::earth(creature->m_entityData)) { // 2.2.19: grit, or sparks
                        burst.color = plasma::Vector<4, float>(0.55f, 0.43f, 0.28f, 1.0f);
                        burst.type = ParticleLitCube;
                    } else if (mage::electric(creature->m_entityData)) {
                        burst.color = plasma::Vector<4, float>(0.7f, 0.82f, 1.0f, 1.0f);
                        burst.type = ParticleGlow;
                    } else {
                        burst.type = ParticleFire;
                    }
                    burst.spread = 8.0f;
                    burst.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 2.0f);
                    burst.count = CloseSpellParticleCount;
                    ServerUpdates::SoundPacket sound;
                    sound.position = creature->m_entityData.position;
                    sound.sound =
                        creature->m_entityData.specialization == SpecializationWater ? SoundWatersplash : SoundFireball;
                    if (const int own = spellsound::castOf(mage::elementOf(creature->m_entityData)))
                        sound.sound = own; // 2.2.19
                    sound.pitch = 1.0f;
                    outgoing->sounds.push_back(sound);
                    outgoing->particles.push_back(burst);
                }
            } else if (time == 0 && creature->hasTwoHandedWeapon() &&
                       creature->m_entityData.currentAbility != AbilityQuake) {
                // Lifting a two-handed weapon.
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.pitch = (float)rand() * 0.1f / float(RAND_MAX) + 1.0f;
                sound.sound = SoundSwingSlow;
                outgoing->sounds.push_back(sound);
            }
            // The swing sound as the strike begins.
            if (time <= anticipation && time + milliseconds > anticipation &&
                creature->m_entityData.currentAbility != AbilityQuake) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.pitch = (float)rand() * 0.2f / float(RAND_MAX) + 0.9f;
                int swingAbility = creature->m_entityData.currentAbility;
                if (swingAbility == AbilityBlockJab) {
                    sound.sound = SoundShieldSwing;
                } else if (swingAbility == AbilitySwirlStrike) {
                    sound.sound = SoundSwirl;
                } else if (swingAbility == AbilitySmash) {
                    sound.sound = SoundSmashJump;
                } else {
                    float pitch = sound.pitch * 1.5f;
                    sound.pitch = pitch;
                    int heavySwingAbility = creature->m_entityData.currentAbility;
                    if (creature->hasTwoHandedWeapon() || heavySwingAbility == AbilityHeadbutt ||
                        heavySwingAbility == Ability93 || heavySwingAbility == AbilityHornCharge)
                        sound.pitch = pitch * 0.5f;
                    sound.sound = SoundSwing;
                }
                outgoing->sounds.push_back(sound);
            }
            ability = creature->m_entityData.currentAbility;
            if ((ability == AbilityTwoHandedSweep || ability == AbilityCrushStrike ||
                 ability == AbilityTwoHandedThrust || ability == AbilityStomp) &&
                time < creature->anticipationTime() + creature->strikeTime() / 2 &&
                time + milliseconds >= creature->anticipationTime() + creature->strikeTime() / 2) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.sound = SoundSlamGround;
                sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                outgoing->sounds.push_back(sound);
            }
            // The hit window: the 100 ms before the middle of the strike, within it; a few attacks hit in
            // periods all through it.
            int windowStart = creature->strikeTime() / 2 - 100 + creature->anticipationTime();
            int windowEnd = creature->anticipationTime() + creature->strikeTime() / 2;
            if(combo::greatCut(creature->m_entityData.currentAbility)) {
                windowStart=windowEnd-26;
                windowEnd+=53;
            }
            if (windowStart < creature->anticipationTime())
                windowStart = creature->anticipationTime();
            if (windowEnd >= creature->anticipationTime() + creature->strikeTime())
                windowEnd = creature->anticipationTime() - 1 + creature->strikeTime();
            ability = creature->m_entityData.currentAbility;
            if (ability == AbilityHeadbutt || ability == AbilityHornCharge)
                windowStart = creature->strikeTime() / HeadbuttHitStartDivisor + creature->anticipationTime();
            if (creature->m_entityData.currentAbility == Ability93) {
                windowStart = creature->strikeTime() / Ability93HitStartDivisor + creature->anticipationTime();
                windowEnd = creature->anticipationTime() + creature->strikeTime();
            }
            bool newPeriod = false;
            ability = creature->m_entityData.currentAbility;
            if (ability == AbilityShellSpin || ability == AbilityCyclone || ability == AbilityFireSwirl ||
                ability == AbilityFireVortex || ability == AbilityWaterSwirl || ability == AbilityWaterVortex ||
                ability == AbilitySwirlStrike || ability == AbilityPerforate || ability == AbilityQuake ||
                combo::hits(ability) > 1) {
                if (time >= creature->anticipationTime() &&
                    time < creature->anticipationTime() + creature->strikeTime()) {
                    int period = creature->m_entityData.currentAbility == AbilityQuake ? QuakePulseMs
                                                                                       : DefaultRepeatingStrikePulseMs;
                    if (creature->m_entityData.currentAbility == AbilitySwirlStrike)
                        period = creature->strikeTime() / SwirlStrikeAndPerforateHitsPerStrike;
                    if (creature->m_entityData.currentAbility == AbilityPerforate)
                        period = creature->strikeTime() / 3;
                    if (combo::hits(creature->m_entityData.currentAbility) > 1)
                        period = (std::max)(1, creature->strikeTime() / combo::hits(creature->m_entityData.currentAbility));
                    ability = creature->m_entityData.currentAbility;
                    if (ability == AbilityFireSwirl || ability == AbilityWaterSwirl)
                        period = creature->strikeTime() / CloseSwirlHitsPerStrike;
                    ability = creature->m_entityData.currentAbility;
                    if (ability == AbilityFireVortex || ability == AbilityWaterVortex)
                        period = creature->strikeTime() / VortexHitsPerStrike;
                    windowStart =
                        (time - creature->anticipationTime()) / period * period + creature->anticipationTime();
                    windowEnd = windowStart + 100;
                    int next = (time + milliseconds - creature->anticipationTime()) / period * period +
                               creature->anticipationTime();
                    if (next != windowStart && next < creature->anticipationTime() + creature->strikeTime()) {
                        creature->m_swingCount = creature->m_entityData.hitCombo;
                        newPeriod = true;
                        creature->m_struckCreatures.clear();
                        creature->m_dodgingCreatures.clear();
                    }
                    if (time + milliseconds > windowEnd)
                        newPeriod = true;
                    if (creature->m_entityData.currentAbility != AbilityPerforate &&
                        (time - milliseconds < creature->anticipationTime() ||
                         (time + milliseconds - creature->anticipationTime()) / period !=
                             (time - creature->anticipationTime()) / period)) {
                        ServerUpdates::SoundPacket sound;
                        sound.position = creature->m_entityData.position;
                        sound.sound = SoundSwing;
                        sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                        outgoing->sounds.push_back(sound);
                        if (creature->m_entityData.currentAbility == AbilityQuake) {
                            ServerUpdates::SoundPacket roar;
                            roar.position = creature->m_entityData.position;
                            roar.sound = SoundPunch282;
                            roar.pitch = (float)rand() * 0.1f / float(RAND_MAX) + 0.5f;
                            outgoing->sounds.push_back(roar);
                        }
                    }
                } else {
                    windowStart = creature->anticipationTime();
                    windowEnd = windowStart;
                }
            }
            // Until the strike: the dodges of the last attack are settled and the struck set starts empty.
            if (time <= creature->anticipationTime()) {
                creature->m_swingCount = creature->m_entityData.hitCombo;
                for (std::set<long long>::iterator dodger = creature->m_dodgingCreatures.begin();
                     dodger != creature->m_dodgingCreatures.end(); dodger++) {
                    if (creature->m_struckCreatures.find(*dodger) != creature->m_struckCreatures.end())
                        continue;
                    Creature *target = creatureByID(*dodger);
                    if (!target)
                        continue;
                    target->applyDodgeBonus(outgoing);
                    HitPacket hit;
                    hit.damage = 0.0f;
                    hit.attackerId = creature->m_id;
                    hit.targetId = target->m_id;
                    hit.hitType = HitTypeDodge;
                    hit.critical = 0;
                    hit.position = target->m_entityData.position;
                    outgoing->hits.push_back(hit);
                }
                creature->m_struckCreatures.clear();
                creature->m_dodgingCreatures.clear();
                creature->m_strikeLanded = 0;
            }
            if (creature->m_entityData.currentAbility == AbilityStomp &&
                time < creature->strikeTime() / 2 + creature->anticipationTime() &&
                time + milliseconds >= creature->strikeTime() / 2 + creature->anticipationTime()) {
                ServerUpdates::SoundPacket roar;
                roar.position = creature->m_entityData.position;
                roar.sound = SoundPunch282;
                roar.pitch = (float)rand() * 0.1f / float(RAND_MAX) + 0.5f;
                outgoing->sounds.push_back(roar);
            }
            // After the window the dodges count.
            if (time >= windowEnd) {
                for (std::set<long long>::iterator dodger = creature->m_dodgingCreatures.begin();
                     dodger != creature->m_dodgingCreatures.end(); dodger++) {
                    if (creature->m_struckCreatures.find(*dodger) != creature->m_struckCreatures.end())
                        continue;
                    Creature *target = creatureByID(*dodger);
                    if (!target)
                        continue;
                    target->applyDodgeBonus(outgoing);
                    HitPacket hit;
                    hit.damage = 0.0f;
                    hit.attackerId = creature->m_id;
                    hit.targetId = target->m_id;
                    hit.hitType = HitTypeDodge;
                    hit.critical = 0;
                    hit.position = target->m_entityData.position;
                    outgoing->hits.push_back(hit);
                }
                creature->m_dodgingCreatures.clear();
            }
            // A strike that hit nothing ends the combo and the attack.
            if (!creature->m_strikeLanded &&
                time + milliseconds >= creature->anticipationTime() + creature->strikeTime() &&
                time < creature->attackDuration() && creature->m_entityData.rollTime == 0) {
                float tempo = creature->tempo();
                creature->m_entityData.hitCombo = 0;
                time = (int)(tempo / creature->tempo() * (float)time);
            }
            // The attack's power (m_attackPower): its mana cost, a spender's whole mana, a dive's or
            // shockwave's 1, or the charge.
            ability = creature->m_entityData.currentAbility;
            float &mana = creature->m_entityData.mp;
            float &power = creature->m_attackPower;
            if (ability == AbilityFireVortex || ability == AbilityWaterVortex) {
                if (time <= creature->anticipationTime() && time + milliseconds > creature->anticipationTime()) {
                    power = 0.1f;
                    mana -= creature->manaCost(creature->m_entityData.currentAbility, -1);
                    if (0.0f > mana)
                        mana = 0.0f;
                }
            } else if (time == 0) {
                creature->m_criticalStrike = 0;
                power = 0.0f;
                if (creature->manaCost(creature->m_entityData.currentAbility, -1) > 0.0f) {
                    power = creature->manaCost(creature->m_entityData.currentAbility, -1);
                    mana -= power;
                } else {
                    int manaSpendingAbility = creature->m_entityData.currentAbility;
                    if (manaSpendingAbility == AbilityAmbush || manaSpendingAbility == AbilityKick ||
                        manaSpendingAbility == AbilityPerforate) {
                        power = mana;
                        mana = 0.0f;
                        // Buff 11 makes it a critical hit, once.
                        if (creature->findBuff(BuffGuaranteedCritical)) {
                            Creature::Buff buff;
                            buff.type = BuffGuaranteedCritical;
                            buff.timeRemaining = 0;
                            creature->setBuff(buff);
                            BuffPacket packet;
                            packet.sourceId = creature->m_id;
                            packet.targetId = creature->m_id;
                            packet.buff = buff;
                            outgoing->buffs.push_back(packet);
                            creature->m_criticalStrike = 1;
                        }
                    } else if (manaSpendingAbility == AbilitySmash || manaSpendingAbility == AbilityRangerKick ||
                               manaSpendingAbility == AbilityExplosion || manaSpendingAbility == AbilityFireExplosion) {
                        power = 1.0f;
                    }
                }
            }
            float &charge = creature->m_entityData.charge;
            if (charge > 0.0f) {
                power = charge;
                mana -= charge;
                creature->m_strikeLanded = 0;
                int chargedAbility = creature->m_entityData.currentAbility;
                if (chargedAbility == AbilitySwirlStrike || chargedAbility == AbilityPerforate)
                    power *= 0.5f;
            }
            charge = 0.0f;
            if (0.0f > mana)
                mana = 0.0f;
            bool powered = power > 0.0f || creature->m_entityData.currentAbility == AbilitySwirlStrike;
            const bool crabJab=crab_strike::large(creature->m_entityData) &&
                crab_strike::jab(creature->m_entityData.currentAbility);
            // Catch a short claw window even if the next server tick would
            // skip over it. The normal hit and dodge ledgers remain in charge.
            if (!(time > windowStart && time <= windowEnd) &&
                !(crabJab && time<=windowStart && time+milliseconds>windowEnd))
                break;

            // The strike: where it lands and how far it reaches.
            plasma::Matrix<float> turning;
            turning.identity();
            turning.rotateZ(creature->m_entityData.rotation[2]);
            float forwardShare = 1.5f;
            float &width = creature->m_entityData.appearance.size[0];
            float reach = width * 1.5f;
            int strikeAbility = creature->m_entityData.currentAbility;
            if (strikeAbility == AbilityLeftSweep || strikeAbility == AbilityRightSweep ||
                strikeAbility == AbilityLeftSlash || strikeAbility == AbilityRightSlash ||
                strikeAbility == AbilityShieldAttack || strikeAbility == Ability4 || strikeAbility == Ability3 ||
                strikeAbility == AbilityLeftStab || strikeAbility == AbilityRightStab ||
                strikeAbility == AbilityLeftDaggerPierce || strikeAbility == AbilityRightDaggerPierce) {
                forwardShare = 1.0f;
                reach = width * 2.0f;
            }
            // Patch 712 (the player: "the tortoise's basic attack has a really large hitbox, I wasn't super close to him,
            // but he still hit me"): Alpha's strike grows with the striker's width on both counts, how far ahead it
            // lands and how wide it is, so a beast two blocks wide struck everything out to seven blocks ahead. A
            // wide beast's strike is now drawn in to about its own body and a short lunge (foe_strike::trim; the
            // same figure shapes its warning, FoeTelegraph.inl).
            {
                const float trim = foe_strike::trim(creature->m_entityData.hostilityType, width);
                reach *= trim;
                forwardShare *= trim;
            }
            if (strikeAbility == AbilityKick || strikeAbility == AbilityRangerKick)
                reach *= 2.0f;
            if (strikeAbility == AbilityHeadbutt || strikeAbility == AbilityTailStrike)
                forwardShare = 0.0f;
            if (strikeAbility == AbilityCyclone || strikeAbility == Ability93 || strikeAbility == AbilityBlockStrike) {
                reach *= 2.0f;
                forwardShare = 0.0f;
            }
            if (strikeAbility == AbilityExplosion || strikeAbility == AbilityFireExplosion) {
                reach = 8.0f;
                forwardShare = 0.0f;
            }
            if (strikeAbility == AbilityFireSwirl || strikeAbility == AbilityWaterSwirl) {
                reach = 3.0f;
                forwardShare = 0.0f;
            }
            if (strikeAbility == AbilityFireVortex || strikeAbility == AbilityWaterVortex) {
                reach = 5.0f;
                forwardShare = 0.0f;
            }
            if (strikeAbility == AbilityQuake || strikeAbility == AbilityStomp) {
                reach = 20.0f;
                forwardShare = 0.0f;
            }
            if (strikeAbility == AbilityShellSpin || strikeAbility == AbilityDashRight ||
                strikeAbility == AbilityDashLeft || strikeAbility == AbilityDashForward) {
                reach *= 1.2f;
                forwardShare = 0.0f;
            }
            combo::strikeShape(*creature, width, reach, forwardShare);
            plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
            plasma::Vector<3, Fixed> center =
                position + plasma::Vector<3, Fixed>(
                               turning.transformDirection(plasma::Vector<3, float>(0.0f, width * forwardShare, 0.0f)));
            strikeAbility = creature->m_entityData.currentAbility;
            if (strikeAbility == AbilityFireSwirl || strikeAbility == AbilityFireVortex ||
                strikeAbility == AbilityWaterSwirl || strikeAbility == AbilityWaterVortex)
                center = position + plasma::Vector<3, Fixed>(creature->m_entityData.attackRotation);
            strikeAbility = creature->m_entityData.currentAbility;
            if (strikeAbility == AbilityBite || strikeAbility == AbilityHornCharge)
                center[2] -= Fixed((creature->m_entityData.appearance.size[2] - width) * 0.5f);
            strikeAbility = creature->m_entityData.currentAbility;
            if (strikeAbility == AbilitySwirlStrike || strikeAbility == AbilityGuardianCrushStrike ||
                strikeAbility == AbilitySmash) {
                center = position;
                reach *= 3.0f;
            }
            crab_strike::Claw claw{};
            if (crabJab) {
                claw=crab_strike::contact(creature->m_entityData,strikeAbility);
                const auto forward=turning.transformDirection(plasma::Vector<3,float>(0.f,1.f,0.f));
                center=position+plasma::Vector<3,Fixed>(Fixed(claw.dx(forward[0],forward[1])),
                    Fixed(claw.dy(forward[0],forward[1])),Fixed(claw.z));
                reach=claw.radius;
            }
            // A pinch closes on the target, leaving intervening cover intact.
            strikeAbility = creature->m_entityData.currentAbility;
            if (!crabJab && !m_client && width > 4.0f && strikeAbility != AbilityExplosion && strikeAbility != AbilityQuake &&
                strikeAbility != AbilityStomp) {
                bool smashed = false;
                int radius = (int)reach;
                if (radius > MeleeTerrainBreakRadiusCap)
                    radius = MeleeTerrainBreakRadiusCap;
                for (int x = -radius; x <= radius; x++) {
                    for (int y = -radius; y <= radius; y++) {
                        for (int z = -radius; z <= radius; z++) {
                            plasma::Vector<3, Fixed> spot =
                                center + plasma::Vector<3, Fixed>(plasma::Vector<3, int>(x, y, z));
                            if (!((float)(radius * radius) > plasma::Vector<3, float>(spot - center).squaredLength()))
                                continue;
                            Fixed &spotZ = spot[2];
                            Fixed &spotY = spot[1];
                            Fixed &spotX = spot[0];
                            const Block &block = getBlock(spotX, spotY, spotZ, 0);
                            if (!block.isDestructible() || window_panes::pane(block) || wollay::isCaveSeal(block) || ore_blocks::kind(block) >= 0 ||
                                cracked_walls::is(block))
                                continue;
                            ServerUpdates::ParticlePacket debris;
                            debris.position = spot;
                            debris.size = 0.5f;
                            debris.color = plasma::Vector<4, float>(block.color[0] / 255.0f, block.color[1] / 255.0f,
                                                                    block.color[2] / 255.0f, 1.0f);
                            debris.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 10.0f);
                            debris.count = 3;
                            outgoing->particles.push_back(debris);
                            destroyBlock((int)spotX, (int)spotY, (int)spotZ);
                            ServerUpdates::BlockPacket change;
                            change.position = plasma::Vector<3, int>(spot);
                            change.day = m_day;
                            change.block = airCube;
                            outgoing->blocks.push_back(change);
                            smashed = true;
                        }
                    }
                }
                if (smashed) {
                    ServerUpdates::SoundPacket sound;
                    sound.position = creature->m_entityData.position;
                    sound.sound = SoundBlade2;
                    sound.pitch = (float)rand() * 0.4f / float(RAND_MAX) + 0.5f;
                    outgoing->sounds.push_back(sound);
                    Fixed &centerY = center[1];
                    Fixed &centerX = center[0];
                    if (!m_localPlayer)
                        computeLight((int)(centerX - reach), (int)(centerY - reach), (int)(centerX + reach),
                                     (int)(centerY + reach), 8, 0);
                    removeUnsupportedPlants((int)(centerX - reach), (int)(centerY - reach), (int)(centerX + reach),
                                            (int)(centerY + reach));
                }
            }
            // Bashes and spins hurt by their power only.
            float bonus = 1.0f;
            strikeAbility = creature->m_entityData.currentAbility;
            if (strikeAbility == AbilityCrushStrike || strikeAbility == AbilitySwirlStrike ||
                strikeAbility == Ability62)
                bonus = 0.0f;
            bool hitAny = false;
            // A fire spell (31) uses up buff 9.
            if (creature->m_entityData.currentAbility == AbilityFireVortex && time >= creature->anticipationTime() &&
                creature->findBuff(BuffInstantFire)) {
                Creature::Buff buff;
                buff.type = BuffInstantFire;
                buff.timeRemaining = 0;
                creature->setBuff(buff);
                BuffPacket packet;
                packet.sourceId = creature->m_id;
                packet.targetId = creature->m_id;
                packet.buff = buff;
                outgoing->buffs.push_back(packet);
            }
            for (std::map<long long, Creature *>::iterator other = m_creatures.begin(); other != m_creatures.end();
                 other++) {
                Creature *target = other->second;
                if (!target || 0.0f >= target->m_entityData.hp)
                    continue;
                long long &targetId = target->m_id;
                if (creature->m_struckCreatures.find(targetId) != creature->m_struckCreatures.end())
                    continue;
                plasma::Vector<3, float> &targetSize = target->m_entityData.appearance.size;
                float limit = targetSize[0] * 0.7f + reach;
                plasma::Vector<3, Fixed> origin = creature->m_entityData.position;
                strikeAbility = creature->m_entityData.currentAbility;
                if (strikeAbility == AbilityFireSwirl || strikeAbility == AbilityFireVortex ||
                    strikeAbility == AbilityWaterSwirl || strikeAbility == AbilityWaterVortex)
                    origin = center + plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(reach));
                plasma::Vector<3, Fixed> &targetPosition = target->m_entityData.position;
                plasma::Vector<3, Fixed> offset = center - targetPosition;
                if (!(plasma::Vector<2, Fixed>(offset[0], offset[1]).squaredLength() < limit * limit))
                    continue;
                float height = fabsf((float)(center[2] - targetPosition[2]));
                if (!(targetSize[2] * 0.5f + creature->m_entityData.appearance.size[2] + reach > height))
                    continue;
                if (crabJab) {
                    // A high ray from the shell could clear a wall at claw height.
                    if (!crab_strike::clear(*this,claw,origin,targetPosition,targetSize[2],200.f))continue;
                } else if (!inRange(origin, targetPosition, true, 200.0f)) {
                    // Patch 753: a tall body's middle is far over the head of a striker standing against it (six
                    // blocks up on a keeper twelve tall), and a ledge or a low roof between cut the blow off. The
                    // blow lands with a clear line to the body at the striker's own height instead.
                    if (!(targetSize[2] > 4.0f))
                        continue;
                    plasma::Vector<3, Fixed> level = targetPosition;
                    const float half = targetSize[2] * 0.5f;
                    level[2] += Fixed(std::clamp((float)(origin[2] - targetPosition[2]), -half, half));
                    if (!inRange(origin, level, true, 200.0f))
                        continue;
                }
                if (isHostile(creature, target)) {
                    if (target->m_entityData.rollTime != 0) {
                        creature->m_dodgingCreatures.insert(targetId);
                        continue;
                    }
                    plasma::Vector<3, float> push(targetPosition - creature->m_entityData.position);
                    float &up = push[2];
                    up = 0.0f;
                    if (push.squaredLength() > 0.01f)
                        push.normalize();
                    up = 0.25f;
                    bool critical = creature->m_criticalStrike || creature->rollCritical() ||
                                    combo::forcedCritical(*creature, *target);
                    float knockback = creature->knockback(creature->m_entityData.currentAbility);
                    push *= sqrtf(width / targetSize[0]);
                    push *= knockback;
                    // 2.2.17: a sweep throws the foe the way it travels; a foe in the air is juggled or
                    // spiked (CombatCombos.h airLift; the launch as before).
                    combo::airPush(*creature, *target, width, targetSize[0], push);
                    float damage;
                    float variance = 0.0f;
                    strikeAbility = creature->m_entityData.currentAbility;
                    if (strikeAbility != AbilityExplosion && strikeAbility != AbilityFireExplosion &&
                        strikeAbility != AbilityFireSwirl && strikeAbility != AbilityFireVortex &&
                        strikeAbility != AbilityWaterSwirl && strikeAbility != AbilityWaterVortex) {
                        float strength = power;
                        damage = creature->damageScale(creature->m_entityData.currentAbility) *
                                 creature->attackPower() * (strength * strength * 5.0f + bonus);
                        damage = (1.25f - (float)rand() * 0.5f / float(RAND_MAX) + variance) * damage;
                    } else {
                        damage = creature->damageScale(creature->m_entityData.currentAbility) * creature->spellPower();
                        damage = (1.25f - (float)rand() * 0.5f / float(RAND_MAX)) * damage * (variance + 1.0f);
                    }
                    // 2.2.15: a player's backstab, chain follow-up or spell step (CombatCombos.h).
                    damage *= combo::strikeFactor(*creature, *target);
                    if (critical)
                        damage *= 2.0f;
                    bool firstHit = creature->m_struckCreatures.empty() && creature->m_entityData.stunTime <= 0;
                    creature->m_struckCreatures.insert(targetId);
                    creature->m_strikeLanded = 1;
                    strikeAbility = creature->m_entityData.currentAbility;
                    bool magical = strikeAbility == AbilityFireSwirl || strikeAbility == AbilityFireVortex ||
                                   strikeAbility == AbilityWaterSwirl || strikeAbility == AbilityWaterVortex;
                    if (attackCreature(target, creature, damage, critical, powered, combo::stunChance(*creature, power),
                                       creature->m_entityData.position, push, outgoing, &changedZones, magical,
                                       creature->m_entityData.currentAbility, 0, true)) {
                        if (combo::greatCut(strikeAbility)) {
                            const bool breaker = strikeAbility == combo::GreatBreaker || strikeAbility == combo::GreatWheel;
                            const bool water = target->m_entityData.flags & (1 << CreatureFlagInWater);
                            ServerUpdates::ParticlePacket spark{};
                            spark.position = target->m_entityData.position;
                            spark.position[2] += Fixed(.45f * targetSize[2]);
                            spark.type = ParticleGlow;
                            spark.color = water ? plasma::Vector<4,float>(.48f,.83f,1.f,1.f) :
                                          breaker ? plasma::Vector<4,float>(1.f,.69f,.28f,1.f) :
                                                    plasma::Vector<4,float>(.83f,.91f,1.f,1.f);
                            spark.spread = breaker ? 2.2f : .9f;
                            spark.size = breaker ? .14f : .09f;
                            spark.count = breaker ? 13 : 6;
                            spark.acceleration = plasma::Vector<3,float>(0.f,0.f,strikeAbility == combo::GreatReturn ? 5.f : -3.f);
                            outgoing->particles.push_back(spark);
                        }
                        // A fire mage's fire spell (30) may give buff 9.
                        if (creature->m_entityData.currentAbility == AbilityFireSwirl &&
                            creature->hasRandomChance(0.25f) &&
                            creature->m_entityData.specialization == SpecializationFire) {
                            Creature::Buff buff;
                            buff.type = BuffInstantFire;
                            buff.timeRemaining = InstantFireBuffDurationMs;
                            creature->setBuff(buff);
                            BuffPacket packet;
                            packet.sourceId = creature->m_id;
                            packet.targetId = creature->m_id;
                            packet.buff = buff;
                            outgoing->buffs.push_back(packet);
                            ServerUpdates::SoundPacket sound;
                            sound.sound = SoundUpgrade2;
                            sound.position = creature->m_entityData.position;
                            outgoing->sounds.push_back(sound);
                        }
                        if (firstHit) {
                            creature->m_entityData.hitCombo++;
                            creature->onHit();
                            creature->m_entityData.timeSinceHit = 0;
                        }
                        // An assassin's powered hit builds stealth.
                        if (powered && creature->m_entityData.classType == ClassRogue &&
                            creature->m_entityData.specialization == SpecializationAssassin) {
                            creature->m_stealth += power;
                            if (creature->m_stealth > 1.0f)
                                creature->m_stealth = 1.0f;
                        }
                        // The first unpowered hit gives mana.
                        strikeAbility = creature->m_entityData.currentAbility;
                        if ((!m_client || creature == m_localPlayer) && !hitAny && !powered &&
                            strikeAbility != AbilityFireSwirl && strikeAbility != AbilityWaterSwirl) {
                            float gain = (1.0f - (float)rand() * 2.0f / float(RAND_MAX)) * 0.05f + 0.1f;
                            gain = (float)creature->attackDuration() / 500.0f * gain;
                            gain *= combo::manaScale(*creature); // 2.2.15: shorter combo swings, same mana a second
                            if (rand() % ManaBonusChanceDenominator == 0)
                                gain *= 1.5f;
                            mana += gain;
                            if (mana > 1.0f)
                                mana = 1.0f;
                        }
                        hitAny = true;
                    }
                }
                // A water mage's water spell (32, 33) heals its allies in each new period.
                strikeAbility = creature->m_entityData.currentAbility;
                if ((strikeAbility == AbilityWaterVortex || strikeAbility == AbilityWaterSwirl) && newPeriod &&
                    !isHostile(creature, target) && creature->m_entityData.specialization == SpecializationWater) {
                    HitPacket heal;
                    heal.position = targetPosition;
                    float variance2 = 0.0f;
                    float roll = 1.25f - (float)rand() * 0.5f / float(RAND_MAX);
                    heal.damage = creature->spellPower() * roll * (variance2 + 1.0f) * -0.1f * spellcraft::mend(creature);
                    heal.critical = creature->rollCritical();
                    heal.attackerId = creature->m_id;
                    heal.targetId = targetId;
                    outgoing->hits.push_back(heal);
                    ServerUpdates::SoundPacket sound;
                    sound.position = creature->m_entityData.position;
                    sound.pitch = 1.0f;
                    sound.sound = SoundWatersplashHit;
                    outgoing->sounds.push_back(sound);
                    if (!m_client || (creature == m_localPlayer && target == m_localPlayer))
                        applyHit(heal, outgoing, &changedZones);
                }
            }
            // 2.2.9: a swing that struck no creature may strike ore (OreMining.h); the striker's own
            // process finds the voxel, the host resolves it.
            if (!hitAny && creature == m_localPlayer)
                ore_mining::swing(*this, *creature, center, reach, *outgoing);
            // Patch 754: or a cracked wall of the floors below a town (CrackedWalls.h).
            if (!hitAny && creature == m_localPlayer)
                cracked_walls::swing(*this, *creature, center, reach, powered, *outgoing);
            if (!hitAny)
                break;
            // (the code reads the attack duration here and ignores it.)
            if (creature->m_entityData.equipment.weaponLeft.id != WeaponShield &&
                (creature->m_entityData.equipment.weaponRight.category == ItemCategoryNone ||
                 creature->m_entityData.equipment.weaponLeft.category == ItemCategoryWeapon))
                creature->attackDuration();
            break;
        }
        case AbilityHealingStream: {
            if (creature->m_entityData.hostilityType == HostilityPlayer) break;
            // NPCs use the original focus-based beam.
            // A healing beam: a rumble while gathering, then eight heals of the focused creature (or itself)
            // over the strike, each costing mana.
            int &time = creature->m_entityData.timeSinceAbility;
            if (time < creature->anticipationTime() && (time + milliseconds) / 200 != time / 200) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.sound = SoundChannel2;
                sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                outgoing->sounds.push_back(sound);
            }
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            if (time <= creature->anticipationTime() || time > creature->anticipationTime() + creature->strikeTime())
                break;
            int period = (int)((float)creature->strikeTime() * 0.125f);
            if ((time + milliseconds - creature->anticipationTime()) / period ==
                (time - creature->anticipationTime()) / period)
                break;
            if (creature->m_entityData.mp < creature->manaCost(creature->m_entityData.currentAbility, -1))
                break;
            creature->m_entityData.mp -= creature->manaCost(creature->m_entityData.currentAbility, -1);
            Creature *target = creatureByID(creature->m_entityData.focusId);
            if (!target)
                target = creature;
            HitPacket heal;
            heal.position = target->m_entityData.position;
            float roll = 1.25f - (float)rand() * 0.5f / float(RAND_MAX);
            heal.damage = creature->spellPower() * -2.0f * roll;
            heal.critical = creature->rollCritical();
            heal.attackerId = creature->m_id;
            heal.targetId = target->m_id;
            outgoing->hits.push_back(heal);
            ServerUpdates::SoundPacket sound;
            sound.position = creature->m_entityData.position;
            sound.pitch = 1.0f;
            sound.sound = SoundWatersplash;
            outgoing->sounds.push_back(sound);
            if (!m_client || (creature == m_localPlayer && target == m_localPlayer))
                applyHit(heal, outgoing, &changedZones);
            break;
        }
        case AbilityBulwark: {
            // Bulwark: ten seconds of buff 1, which ends a stun.
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            if (creature->m_entityData.timeSinceAbility != 0)
                break;
            ServerUpdates::SoundPacket sound;
            sound.position = creature->m_entityData.position;
            sound.pitch = 1.0f;
            sound.sound = SoundShieldSlam;
            outgoing->sounds.push_back(sound);
            Creature::Buff buff;
            buff.timeRemaining = 10000;
            buff.type = BuffBulwark;
            creature->setBuff(buff);
            if (creature->m_entityData.stunTime > 0)
                creature->m_entityData.stunTime = 0;
            BuffPacket packet;
            packet.sourceId = creature->m_id;
            packet.targetId = creature->m_id;
            packet.buff = buff;
            outgoing->buffs.push_back(packet);
            break;
        }
        case AbilityManaShield: {
            // Mana shield: thirty seconds of buff 6, absorbing four times the spell damage.
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            if (creature->m_entityData.timeSinceAbility != 0)
                break;
            ServerUpdates::SoundPacket sound;
            sound.position = creature->m_entityData.position;
            sound.pitch = 1.0f;
            sound.sound = SoundShieldSlam;
            outgoing->sounds.push_back(sound);
            Creature::Buff buff;
            buff.timeRemaining = 30000;
            buff.strength = creature->spellPower() * 4.0f;
            buff.type = BuffManashield;
            creature->setBuff(buff);
            if (creature->m_entityData.stunTime > 0)
                creature->m_entityData.stunTime = 0;
            BuffPacket packet;
            packet.sourceId = creature->m_id;
            packet.targetId = creature->m_id;
            packet.buff = buff;
            outgoing->buffs.push_back(packet);
            break;
        }
        case AbilityLava:
        case AbilityWaterCloud: {
            // A lingering spell: a cloud projectile of fire (89) or water (90) where the caster stands, eight
            // blocks wide.
            int &time = creature->m_entityData.timeSinceAbility;
            if (time < creature->anticipationTime() && (time + milliseconds) / 200 != time / 200) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.sound = SoundChannel2;
                sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                outgoing->sounds.push_back(sound);
            }
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            if (time > creature->anticipationTime() || time + milliseconds <= creature->anticipationTime())
                break;
            plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
            ServerUpdates::SoundPacket sound;
            sound.position = position;
            sound.sound = SoundFireball;
            sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
            outgoing->sounds.push_back(sound);
            BulletPacket cloud;
            cloud.projectileType = ProjectileCloud;
            cloud.powered = 0;
            cloud.knockback = 0.0f;
            cloud.strength = 0.0f;
            cloud.damage = creature->damageScale(creature->m_entityData.currentAbility) * creature->spellPower() * 2.0f;
            cloud.ownerId = creature->m_id;
            cloud.element = creature->m_entityData.currentAbility == AbilityWaterCloud ? ElementWater : ElementFire;
            cloud.unused38 = foe::bolt::source(*this,*creature);
            cloud.position = position;
            cloud.sizeInBlocks = 8.0f;
            cloud.visualSize = 1.0f;
            cloud.currentTime = 0;
            cloud.velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            m_projectiles.push_back(cloud);
            outgoing->projectiles.push_back(cloud);
            break;
        }
        case AbilityTeleport: {
            // A blink: to the free place nearest the aim within 20 blocks, then down to the ground (not into
            // water).
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            int &time = creature->m_entityData.timeSinceAbility;
            if (time > creature->anticipationTime() || time + milliseconds <= creature->anticipationTime())
                break;
            plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
            plasma::Vector<3, Fixed> aim = position + plasma::Vector<3, Fixed>(creature->m_entityData.attackRotation);
            if(m_livingGeography && town_depths::confinedGuardian(creature->m_entityData.questZone)) {
                // The Notary folds across its own floor. A player above the roof or
                // on the next stair cannot draw it onto the street or into another fight.
                plasma::Vector<3,Fixed> settled;
                if(town_depths::sentinelLanding(*this,creature->m_entityData.questZone,
                                               creature->m_entityData.appearance.size,aim,settled)) {
                    position=settled;creature->m_fallStartHeight=float(settled[2]);
                }
                break;
            }
            float nearest = 400.0f;
            plasma::Vector<3, Fixed> best = aim;
            plasma::Vector<3, float> &size = creature->m_entityData.appearance.size;
            for (int x = -TeleportSearchHorizontalRadius; x <= TeleportSearchHorizontalRadius; x++) {
                for (int y = -TeleportSearchHorizontalRadius; y <= TeleportSearchHorizontalRadius; y++) {
                    for (int z = -2; z <= TeleportSearchMaximumHeight; z++) {
                        plasma::Vector<3, Fixed> spot = aim + plasma::Vector<3, Fixed>(Fixed(x), Fixed(y), Fixed(z));
                        if (isBlocked(spot, size, false))
                            continue;
                        float distance = plasma::Vector<3, float>(spot - aim).squaredLength();
                        if (nearest > distance) {
                            nearest = distance;
                            best = spot;
                        }
                    }
                }
            }
            if (!(400.0f > nearest))
                break;
            position = best;
            while (!isBlocked(position - plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(1)), size, false)) {
                Fixed &height = position[2];
                if (getBlock(position[0], position[1], height - size[2] * 0.5f - 1, 0).blockType() == BlockWater)
                    break;
                height -= Fixed(1);
            }
            creature->m_fallStartHeight = (float)position[2];
            break;
        }
        case AbilitySummon: {
            // A summon (at most three at a time): a creature of one of the summoner's summon races, looking
            // like a random monster (mode 0), like the summoner (1) or like its target (2), that fights for
            // it.
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            int &time = creature->m_entityData.timeSinceAbility;
            if (time > creature->anticipationTime() || time + milliseconds <= creature->anticipationTime())
                break;
            int summons = 0;
            long long id = 0;
            for (std::map<long long, Creature *>::iterator other = m_creatures.begin(); other != m_creatures.end();
                 other++) {
                if (!other->second)
                    continue;
                if (other->second->m_entityData.ownerId == creature->m_id)
                    summons++;
                if (other->first < id)
                    id = other->first;
            }
            if (summons > 2)
                break;
            id--;
            Creature *summon = new Creature(id);
            summon->m_entityData.hostilityType =
                creature->m_entityData.hostilityType == HostilityPlayer ? HostilityFriendlyNpc : HostilityEnemy;
            std::vector<int> &races = creature->m_summonRaces;
            int race = !races.empty() ? races[rand() % races.size()] : RaceGreenSlime;
            switch (creature->m_summonAppearanceMode) {
            case SummonCopySummoner:
                summon->m_entityData.race = creature->m_entityData.race;
                summon->m_entityData.equipment = creature->m_entityData.equipment;
                summon->m_entityData.appearance = creature->m_entityData.appearance;
                break;
            case SummonCopyOpponent: {
                Creature *model = creatureByID(creature->m_opponentId);
                if (!model)
                    model = creature;
                summon->m_entityData.race = model->m_entityData.race;
                summon->m_entityData.equipment = model->m_entityData.equipment;
                summon->m_entityData.appearance = model->m_entityData.appearance;
                break;
            }
            default:
                summon->m_entityData.race = race;
                fillAppearance(summon->m_entityData.race, summon->m_entityData.appearance, 0);
                break;
            }
            summon->m_entityData.appearance.appearanceFlags =
                (summon->m_entityData.appearance.appearanceFlags & ~(1 << AppearanceFlagTinted)) |
                (1 << AppearanceFlagSummoned);
            summon->m_entityData.level = creature->m_entityData.level;
            summon->m_entityData.hp = creature->maxHP();
            summon->m_entityData.position = creature->m_entityData.position;
            SequentialBehavior *behavior = new SequentialBehavior();
            Behavior *combat = new CombatBehavior(20.0f);
            behavior->m_behaviors.push_back(combat);
            CompanionBehavior *follow = new CompanionBehavior();
            follow->m_ownerId = creature->m_id;
            Behavior *companion = follow;
            behavior->m_behaviors.push_back(companion);
            Behavior *walk = new RandomWalkBehavior();
            behavior->m_behaviors.push_back(walk);
            summon->m_behavior = behavior;
            summon->m_entityData.ownerId = creature->m_id;
            m_creatures[id] = summon;
            break;
        }
        case AbilityChargedShot:
        case AbilitySalvo:
        case AbilityChargeBoomerang:
        case AbilityChargeFireball:
        case AbilityCrush:
        case AbilitySwirl:
        case AbilityMonsterCharge:
            // Charged abilities: a sound every 200 ms, higher with the charge.
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            if ((creature->m_entityData.timeSinceAbility + milliseconds) / 200 !=
                creature->m_entityData.timeSinceAbility / 200) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.sound = SoundCharge2;
                sound.pitch = creature->m_entityData.charge * 0.5f + 1.0f;
                outgoing->sounds.push_back(sound);
            }
            break;
        case AbilitySupportRay:
        case AbilityFireBeam:
        case AbilityFireRay: {
            // The rays: a continuous ray (28, costing mana while held), a short burst (94) and a stunning ray
            // (95). The ray goes up to 200 blocks to the first obstacle; every creature within a block of its
            // path is hit once per pulse.
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            int &time = creature->m_entityData.timeSinceAbility;
            float &mana = creature->m_entityData.mp;
            int ability = creature->m_entityData.currentAbility;
            if (ability == AbilityBlockStrike) {
                // (the code tests ability 104 here too: it never gets this far with it.)
                if (time == 0) {
                    mana -= creature->m_entityData.charge;
                    if (0.0f > mana)
                        mana = 0.0f;
                    creature->m_attackPower = creature->m_entityData.charge;
                    creature->m_entityData.charge = 0.0f;
                }
            } else {
                if (ability == AbilitySupportRay) {
                    mana -= elapsed * 0.0002f;
                } else if (time <= creature->anticipationTime() && time + milliseconds > creature->anticipationTime()) {
                    mana -= creature->manaCost(creature->m_entityData.currentAbility, -1);
                    // 2.2.18: the bangles' short beam is a basic step; it leaves the buff for a skill.
                    if (creature->findBuff(BuffInstantFire) && !spellcraft::shortBeam(*creature)) {
                        Creature::Buff buff;
                        buff.type = BuffInstantFire;
                        buff.timeRemaining = 0;
                        creature->setBuff(buff);
                        BuffPacket packet;
                        packet.sourceId = creature->m_id;
                        packet.targetId = creature->m_id;
                        packet.buff = buff;
                        outgoing->buffs.push_back(packet);
                    }
                }
                // Without mana the ray does nothing this tick.
                if (0.0f > mana) {
                    mana = 0.0f;
                    break;
                }
            }
            if (time + milliseconds < creature->anticipationTime() ||
                time >= creature->anticipationTime() + creature->strikeTime())
                break;
            if (time > creature->anticipationTime() || time + milliseconds <= creature->anticipationTime()) {
                // After the first pulse only the held rays pulse, every 200 ms.
                int heldRayAbility = creature->m_entityData.currentAbility;
                if (heldRayAbility != AbilityFireRay && heldRayAbility != AbilitySupportRay)
                    break;
                if ((time + milliseconds - creature->anticipationTime()) / 200 ==
                    (time - creature->anticipationTime()) / 200)
                    break;
                if (time + milliseconds <= creature->anticipationTime())
                    break;
            }
            plasma::Vector<3, float> &aim = creature->m_entityData.attackRotation;
            plasma::Vector<3, float> direction = aim;
            if (direction.squaredLength() > 0.0f)
                direction.normalize();
            plasma::Vector<3, Fixed> origin = creature->sightPosition();
            float length = rayLength(origin, aim.normalized(), 200.0f, false, true);
            if (creature->m_entityData.currentAbility == AbilityBlockStrike)
                length = 10.0f;
            if (spellcraft::shortBeam(*creature)) // 2.2.18: the bangles' short beam
                length = (std::min)(length, spellcraft::BeamReach);
            std::set<long long> &struck = creature->m_struckCreatures;
            struck.clear();
            creature->m_dodgingCreatures.clear();
            bool hitAny = false;
            // A water mage's ray leaves a healing cloud where it ends.
            if (creature->m_entityData.classType == ClassMage &&
                creature->m_entityData.specialization == SpecializationWater && time <= creature->anticipationTime() &&
                time + milliseconds > creature->anticipationTime()) {
                BulletPacket cloud;
                cloud.projectileType = ProjectileCloud;
                cloud.powered = 0;
                cloud.knockback = 0.0f;
                cloud.strength = 0.0f;
                cloud.damage = creature->spellPower() * 0.1f;
                cloud.ownerId = creature->m_id;
                cloud.sizeInBlocks = 4.0f;
                cloud.element = ElementWater;
                cloud.unused38 = foe::bolt::source(*this,*creature);
                cloud.position = origin + plasma::Vector<3, Fixed>(length * aim.normalized());
                cloud.visualSize = 1.0f;
                cloud.currentTime = 0;
                cloud.velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                m_projectiles.push_back(cloud);
                outgoing->projectiles.push_back(cloud);
            }
            if (length > 0.0f) {
                float travelled = 0.0f;
                for (int i = 0; length > (float)i; travelled = (float)++i) {
                    for (std::map<long long, Creature *>::iterator other = m_creatures.begin();
                         other != m_creatures.end(); other++) {
                        Creature *target = other->second;
                        if (!target || target == creature)
                            continue;
                        long long &targetId = target->m_id;
                        if (targetId == creature->m_petId || 0.0f >= target->m_entityData.hp ||
                            struck.find(targetId) != struck.end() || target->m_entityData.rollTime != 0)
                            continue;
                        float radius = target->m_entityData.appearance.size[0] * 0.5f + 1.0f;
                        if (creature->m_entityData.currentAbility == AbilityBlockStrike)
                            radius += travelled;
                        plasma::Vector<3, Fixed> offset = origin - target->m_entityData.position;
                        if (!(plasma::Vector<2, Fixed>(offset[0], offset[1]).squaredLength() < radius * radius))
                            continue;
                        float height = fabsf((float)(origin[2] - target->m_entityData.position[2]));
                        if (!(target->m_entityData.appearance.size[2] * 0.5f + 1.0f > height))
                            continue;
                        struck.insert(targetId);
                        bool critical = creature->rollCritical();
                        plasma::Vector<3, float> away(target->m_entityData.position - creature->m_entityData.position);
                        float &up = away[2];
                        up = 0.0f;
                        if (away.squaredLength() > 0.01f)
                            away.normalize();
                        up = 0.25f;
                        float roll = (float)rand() * 0.05f / float(RAND_MAX) + 1.0f;
                        float damage = creature->spellPower() * 1.5f * roll;
                        if (spellcraft::shortBeam(*creature))
                            damage *= combo::shotFactor(*creature); // 2.2.18: the bangles' beam step
                        if (creature->m_entityData.currentAbility == AbilityBlockStrike) {
                            float strength = creature->m_attackPower;
                            float variance = 0.0f;
                            damage = creature->damageScale(AbilityBlockStrike) * creature->attackPower() *
                                     (strength * strength * 10.0f);
                            damage = (1.25f - (float)rand() * 0.5f / float(RAND_MAX) + variance) * damage;
                        }
                        if (critical)
                            damage *= 2.0f;
                        if (!isHostile(creature, target))
                            continue;
                        plasma::Vector<3, float> knock(0.0f, 0.0f, 0.0f);
                        float stun = 0.0f;
                        if (creature->m_entityData.currentAbility == AbilityFireRay)
                            stun = 0.1f;
                        if (creature->m_entityData.currentAbility == AbilityBlockStrike) {
                            stun = creature->m_attackPower;
                            knock = aim.normalized() * 10.0f;
                            knock[2] = 5.0f;
                        }
                        int kind = creature->m_entityData.currentAbility;
                        bool magical = kind == AbilityFireRay || kind == AbilityFireBeam || kind == AbilitySupportRay;
                        bool powered = kind == AbilityFireRay || kind == AbilityBlockStrike;
                        if (attackCreature(target, creature, damage, critical, powered, stun, origin, knock, outgoing,
                                           &changedZones, magical, 0, 0, true) &&
                            creature->m_entityData.specialization == Specialization2 &&
                            creature->m_entityData.classType != ClassMage) { // 2.2.19: an earth mage is 2 too
                            // Specialization 2 drains the damage as hp.
                            HitPacket drain;
                            drain.position = creature->m_entityData.position;
                            drain.critical = critical;
                            drain.attackerId = creature->m_id;
                            drain.targetId = creature->m_id;
                            damage = -damage;
                            drain.damage = damage;
                            outgoing->hits.push_back(drain);
                            if (!m_client) {
                                creature->m_entityData.hp -= damage;
                                if (creature->m_entityData.hp > creature->maxHP())
                                    creature->m_entityData.hp = creature->maxHP();
                            }
                        }
                        // A water mage's ray heals where it hits.
                        if (creature->m_entityData.classType == ClassMage &&
                            creature->m_entityData.specialization == SpecializationWater &&
                            time <= creature->anticipationTime() &&
                            time + milliseconds > creature->anticipationTime()) {
                            BulletPacket cloud;
                            cloud.projectileType = ProjectileCloud;
                            cloud.powered = 0;
                            cloud.knockback = 0.0f;
                            cloud.strength = 0.0f;
                            cloud.damage = creature->spellPower() * 0.1f;
                            cloud.ownerId = creature->m_id;
                            cloud.sizeInBlocks = 4.0f;
                            cloud.element = ElementWater;
                            cloud.unused38 = foe::bolt::source(*this,*creature);
                            cloud.position = origin;
                            cloud.visualSize = 1.0f;
                            cloud.currentTime = 0;
                            cloud.velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                            m_projectiles.push_back(cloud);
                            outgoing->projectiles.push_back(cloud);
                        }
                        hitAny = true;
                    }
                    origin += plasma::Vector<3, Fixed>(direction);
                }
                if (hitAny) {
                    creature->m_entityData.hitCombo++;
                    creature->onHit();
                    creature->m_entityData.timeSinceHit = 0;
                }
            }
            // A miss: a spark where the ray ends; the combo ends.
            if (struck.empty() && creature->m_entityData.currentAbility != AbilityBlockStrike) {
                ServerUpdates::ParticlePacket spark;
                spark.position = creature->m_entityData.position + plasma::Vector<3, Fixed>(length * aim.normalized());
                spark.count = RayMissParticleCount;
                spark.size = 0.1f;
                // Particle RGBA palette for this effect; channels and alpha stay together.
                const int pigment=foe::bolt::source(*this,*creature);
                if (foe::bolt::colored(pigment)) {
                    spark.type=foe::bolt::surface(pigment)==foe::bolt::Magic ? ParticleGlow : ParticleLitCube;
                    spark.color=foe::bolt::tone(pigment);
                } else {
                    plasma::Vector<4,float> core,edge;
                    const auto &caster=creature->m_entityData;
                    mage::palette(mage::elementOfSpec(caster.classType,caster.specialization),core,spark.color,edge);
                    spark.type=ParticleGlow;
                }
                spark.acceleration = -direction;
                outgoing->particles.push_back(spark);
                float tempo = creature->tempo();
                creature->m_entityData.hitCombo = 0;
                time = (int)(tempo / creature->tempo() * (float)time);
            }
            if (creature->m_entityData.currentAbility == AbilityFireBeam && time <= creature->anticipationTime() &&
                time + milliseconds > creature->anticipationTime()) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.sound = SoundMagic02;
                sound.pitch = (float)rand() * 0.1f / float(RAND_MAX) + 1.0f;
                outgoing->sounds.push_back(sound);
                break;
            }
            if (creature->m_entityData.currentAbility == AbilityBlockStrike && time <= creature->anticipationTime() &&
                time + milliseconds > creature->anticipationTime()) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                sound.sound = hitAny ? SoundHit1 : SoundShieldSwing;
                outgoing->sounds.push_back(sound);
                break;
            }
            if (creature->m_entityData.currentAbility == AbilityFireBeam)
                break;
            if ((time + milliseconds) / 200 == time / 200)
                break;
            ServerUpdates::SoundPacket sound;
            sound.position = creature->m_entityData.position;
            sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
            sound.sound = hitAny ? SoundChannelHit : SoundChannel2;
            outgoing->sounds.push_back(sound);
            break;
        }
        case AbilityScream:
            // A scream as the anticipation ends.
            if (m_client)
                break;
            if (creature->m_entityData.timeSinceAbility >= creature->anticipationTime() ||
                creature->m_entityData.timeSinceAbility + milliseconds < creature->anticipationTime())
                break;
            {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.sound = SoundLichScream;
                sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 0.6f;
                // 2.2.18 (the player: "Make sure that roar sound effect is only used for REALLY big monster enemies"):
                // the big roar for giants, trolls, dragons and huge bosses; every other kind its own cry
                // (FoeCries.h). The rand() draw above stays.
                if (m_livingGeography && creature->m_entityData.hostilityType == HostilityEnemy)
                    sound.sound = cries::roarOf(*creature, sound.pitch);
                if(sound.sound==cries::WolfHowl) {
                    auto *target=creatureByID(creature->maxAggroTarget());
                    if(!target || !pack_hunt::call(*this,*creature,*target,outgoing))break;
                }
                outgoing->sounds.push_back(sound);
            }
            break;
        case AbilityPetFood: {
            // Eating offered pet food: when the creature it follows holds pet food for its race, each bite
            // adds a fifth to its buff 7; at full strength it becomes that creature's pet.
            if (m_client)
                break;
            if (creature->m_entityData.timeSinceAbility >= creature->anticipationTime() ||
                creature->m_entityData.timeSinceAbility + milliseconds < creature->anticipationTime())
                break;
            Creature *feeder = creatureByID(creature->m_opponentId);
            if (!feeder || !companion_bite::inReach(*this,*creature,*feeder))break;
            const int bites=companion_bite::nextBite(*creature,*feeder);
            const bool registered=companion_bite::registered(*this,*feeder);
            if(bites==5 && registered && !companion_bite::promise(*this,*feeder,*creature,*outgoing))break;
            ServerUpdates::SoundPacket sound;
            sound.position = creature->m_entityData.position;
            sound.sound = SoundDrink2;
            sound.pitch = (float)rand() * 0.2f / float(RAND_MAX) + 0.9f;
            outgoing->sounds.push_back(sound);
            HitPacket bite;
            bite.attackerId = creature->m_id;
            bite.targetId = feeder->m_id;
            bite.damage = 0.0f;
            bite.hitType = HitTypeTameness;
            bite.critical = 0;
            bite.position = creature->m_entityData.position;
            // Hearts follow the buff. Unsigned Alpha sessions use the final hit to exchange the food.
            if(!registered && bites==5)outgoing->hits.push_back(bite);
            const float tameness=bites*.2f;
            creature->m_entityData.hitCombo=bites;
            creature->m_entityData.timeSinceHit = 0;
            if (bites==5) {
                creature->m_entityData.hostilityType = HostilityPet;
                initCompanion(feeder->m_id, creature);
            }
            Creature::Buff buff;
            buff.type = BuffTameness;
            buff.timeRemaining = TamenessBuffDurationMs;
            buff.strength = tameness;
            buff.sourceId = feeder->m_id;
            applyBuff(creature, buff, outgoing);
            break;
        }
        case AbilityShoot:
        case AbilityChargedShotRelease:
        case AbilityThrowBoomerang: {
            // Shots: an arrow (22, 23) or the thrown weapon (26, a boomerang), as the anticipation ends. The
            // charge is spent at release. Each boomerang stays away until the returning model reaches its owner.
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            const bool throwing=creature->m_entityData.currentAbility==AbilityThrowBoomerang;
            if(throwing && (creature->m_boomerangFlight || !boomerang::equipped(*creature)))break;
            int &time = creature->m_entityData.timeSinceAbility;
            float &mana = creature->m_entityData.mp;
            if (time <= creature->anticipationTime() && time + milliseconds > creature->anticipationTime()) {
                if (creature->manaCost(creature->m_entityData.currentAbility, -1) > 0.0f)
                    mana -= creature->manaCost(creature->m_entityData.currentAbility, -1);
                else
                    mana -= creature->m_entityData.charge;
                if (0.0f > mana)
                    mana = 0.0f;
                creature->m_attackPower = creature->m_entityData.charge;
                creature->m_entityData.charge = 0.0f;
            }
            if (time > creature->anticipationTime() || time + milliseconds <= creature->anticipationTime())break;
            BulletPacket shot;
            shot.velocity = 100.0f * creature->m_entityData.attackRotation.normalized();
            shot.currentTime = 0;
            shot.sizeInBlocks = 0.5f;
            if (creature->m_entityData.currentAbility == AbilityThrowBoomerang) {
                float strength = creature->m_attackPower;
                shot.knockback = strength * 0.2f;
                shot.sizeInBlocks = strength * 2.0f + 2.0f;
            } else {
                shot.knockback = creature->m_attackPower;
            }
            if (creature->manaCost(creature->m_entityData.currentAbility, -1) > 0.0f)
                shot.knockback = creature->manaCost(creature->m_entityData.currentAbility, -1);
            shot.strength = shot.knockback;
            shot.powered =
                creature->m_attackPower > 0.0f || creature->m_entityData.currentAbility == AbilityChargedShotRelease;
            plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
            shot.position = position;
            shot.ownerId = creature->m_id;
            shot.home = creature->m_entityData.spawnSlot;
            // A powered shot uses up buff 10.
            if (shot.powered && creature->findBuff(BuffInstantShoot)) {
                Creature::Buff buff;
                buff.type = BuffInstantShoot;
                buff.timeRemaining = 0;
                creature->setBuff(buff);
                BuffPacket packet;
                packet.sourceId = creature->m_id;
                packet.targetId = creature->m_id;
                packet.buff = buff;
                outgoing->buffs.push_back(packet);
            }
            if (creature->m_entityData.currentAbility == AbilityThrowBoomerang) {
                shot.projectileType = ProjectileBoomerang;
                shot.visualSize = creature->m_entityData.appearance.weaponScale;
            } else {
                shot.projectileType = ProjectileArrow;
            }
            float growth = 5.0f;
            float base = 1.0f;
            if (creature->m_entityData.currentAbility == AbilityThrowBoomerang)
                growth = 1.0f;
            if (shot.knockback > 0.0f)
                base = 0.1f;
            if (creature->m_entityData.currentAbility == AbilityChargedShotRelease)
                base = 0.0f;
            float charge = creature->m_attackPower;
            float damage = creature->damageScale(creature->m_entityData.currentAbility) * creature->attackPower() *
                           (charge * charge * growth + base);
            float variance = 0.0f;
            shot.damage = (1.25f - (float)rand() * 0.5f / float(RAND_MAX) + variance) * damage;
            shot.damage *= combo::shotFactor(*creature); // 2.2.15: a chain's quick draw, a follow-up
            if(throwing) {
                creature->m_boomerangSequence=boomerang::nextFlight(creature->m_boomerangSequence);
                boomerang::launch(shot,*creature,creature->m_boomerangSequence);
                if(m_client)shot.unused30=boomerang::Requested;
            }
            // A guest waits for its host to admit the throw. Only that flight may deal damage.
            if(!throwing || !m_client)m_projectiles.push_back(shot);
            outgoing->projectiles.push_back(shot);
            ServerUpdates::SoundPacket sound;
            sound.position = position;
            int ability = creature->m_entityData.currentAbility;
            if (ability == AbilityShoot || ability == AbilityChargedShotRelease) {
                float roll = (float)rand() * 0.5f / float(RAND_MAX);
                if (shot.powered) {
                    sound.pitch = roll + 1.0f;
                    sound.sound = SoundSalvo2;
                } else {
                    sound.pitch = roll + 2.0f;
                    sound.sound = SoundSwing;
                }
            } else if (ability == AbilityThrowBoomerang) {
                sound.pitch = (float)((double)rand() * 0.51 / double(RAND_MAX) + 0.7f);
                sound.sound = SoundSwing;
            } else {
                sound.sound = SoundSalvo2;
                sound.pitch = (float)rand() * 0.5f / float(RAND_MAX) + 1.0f;
            }
            outgoing->sounds.push_back(sound);
            break;
        }
        case AbilityRetreat:
        case AbilitySalvoRelease:
        case AbilityShuriken: {
            // A volley: four powered arrows over the strike, the charge spent as the anticipation ends.
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            if (creature->m_entityData.timeSinceAbility <= creature->anticipationTime() &&
                creature->m_entityData.timeSinceAbility + milliseconds > creature->anticipationTime()) {
                creature->m_attackPower = creature->m_entityData.charge;
                creature->m_entityData.mp -= creature->m_entityData.charge;
                creature->m_entityData.charge = 0.0f;
                if (creature->findBuff(BuffInstantShoot)) {
                    Creature::Buff buff;
                    buff.type = BuffInstantShoot;
                    buff.timeRemaining = 0;
                    creature->setBuff(buff);
                    BuffPacket packet;
                    packet.sourceId = creature->m_id;
                    packet.targetId = creature->m_id;
                    packet.buff = buff;
                    outgoing->buffs.push_back(packet);
                }
            }
            int period = creature->strikeTime() / 4;
            if (creature->m_entityData.timeSinceAbility < creature->anticipationTime())
                break;
            int time = creature->m_entityData.timeSinceAbility;
            if (time >= creature->anticipationTime() + creature->strikeTime() ||
                (time + milliseconds) / period == time / period)
                break;
            plasma::Vector<3, float> &aim = creature->m_entityData.attackRotation;
            if (!(aim.squaredLength() > 0.0f))
                break;
            plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
            ServerUpdates::SoundPacket sound;
            sound.position = position;
            sound.sound = SoundSalvo2;
            sound.pitch = (float)rand() * 0.5f / float(RAND_MAX) + 1.0f;
            outgoing->sounds.push_back(sound);
            BulletPacket arrow;
            arrow.velocity = 150.0f * aim.normalized();
            arrow.currentTime = 0;
            arrow.sizeInBlocks = 0.5f;
            arrow.knockback = creature->m_attackPower * 0.25f;
            arrow.strength = 0.0f;
            arrow.powered = 1;
            arrow.position = position;
            arrow.ownerId = creature->m_id;
            arrow.home = creature->m_entityData.spawnSlot;
            arrow.projectileType = ProjectileArrow;
            float base = 1.0f;
            if (creature->m_entityData.currentAbility == AbilitySalvoRelease)
                base = 0.1f;
            float charge = creature->m_attackPower;
            float damage = creature->damageScale(creature->m_entityData.currentAbility) * creature->attackPower() *
                           (charge * charge * 5.0f + base);
            float variance = 0.0f;
            arrow.damage = (1.25f - (float)rand() * 0.5f / float(RAND_MAX) + variance) * damage;
            m_projectiles.push_back(arrow);
            outgoing->projectiles.push_back(arrow);
            break;
        }
        case AbilityFireball:
        case AbilityWandFirebolt:
        case AbilityFirebolt:
        case AbilityBraceletFirebolt:
        case AbilityWaterDrop:
        case AbilityBraceletWaterDrop:
        case AbilityWaterSplash:
        case AbilityWandWaterDrop:
        case AbilityWaterSalvo:
        case AbilityFireSalvo:
        case AbilityThrowRock: {
            // Spells: a magic projectile (fire or water by the mage's specialization) as the anticipation
            // ends; 45 and 46 cast three over the strike, 108 throws a heavier projectile of type 4. The
            // charge widens the projectile and is spent with it.
            if ((m_client || creature->m_entityData.hostilityType == HostilityPlayer) && creature != m_localPlayer)
                break;
            int time = creature->m_entityData.timeSinceAbility;
            if (time <= creature->anticipationTime() - 200 && (time + milliseconds) / 200 != time / 200) {
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.sound = SoundChannel2;
                sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                outgoing->sounds.push_back(sound);
            }
            int castAt = creature->anticipationTime();
            if (creature->m_entityData.currentAbility == AbilityFireSalvo ||
                creature->m_entityData.currentAbility == AbilityWaterSalvo) {
                int third = creature->strikeTime() / 3;
                castAt =
                    third * ((creature->m_entityData.timeSinceAbility + milliseconds - creature->anticipationTime()) /
                             third) +
                    creature->anticipationTime();
                if (castAt < creature->anticipationTime())
                    castAt = creature->anticipationTime();
            }
            plasma::Vector<3, float> &aim = creature->m_entityData.attackRotation;
            float &mana = creature->m_entityData.mp;
            if (creature->m_entityData.timeSinceAbility <= creature->anticipationTime() &&
                creature->m_entityData.timeSinceAbility + milliseconds > creature->anticipationTime() &&
                aim.squaredLength() > 0.0f) {
                mana -= creature->manaCost(creature->m_entityData.currentAbility, -1);
                if (0.0f > mana)
                    mana = 0.0f;
            }
            time = creature->m_entityData.timeSinceAbility;
            if (time >= creature->anticipationTime() + creature->strikeTime() || time > castAt ||
                time + milliseconds <= castAt)
                break;
            if (!(aim.squaredLength() > 0.0f))
                break;
            BulletPacket spell;
            // A bracelet casts twice as fast as other weapons.
            if (creature->m_entityData.equipment.weaponRight.id == WeaponBracelet)
                spell.velocity = 100.0f * aim.normalized();
            else
                spell.velocity = 50.0f * aim.normalized();
            spell.currentTime = 0;
            float &charge = creature->m_entityData.charge;
            spell.sizeInBlocks = charge * 4.0f + 0.5f;
            plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
            spell.position = position;
            // Charge widens the bolt and increases its push.
            spell.knockback = charge;
            spell.visualSize = charge + 0.5f;
            if(creature->m_entityData.race==RaceDragon && !(m_vigil && vigil::foe(creature->m_entityData.questZone[2])))
                spell.position=ridge_dragon::castPoint(*this,*creature);
            spell.ownerId = creature->m_id;
            spell.home = creature->m_entityData.spawnSlot;
            float variance = 0.0f;
            if (creature->m_entityData.currentAbility == AbilityThrowRock) {
                spell.projectileType = ProjectileRock;
                float damage = creature->damageScale(creature->m_entityData.currentAbility) * creature->attackPower();
                spell.visualSize = 4.0f;
                spell.knockback = 1.0f;
                spell.powered = 1;
                spell.damage = (1.25f - (float)rand() * 0.5f / float(RAND_MAX)) * damage * (variance + 1.0f) * 5.0f;
                spell.velocity = 100.0f * aim.normalized();
            } else {
                spell.projectileType = ProjectileMagic;
                int ability = creature->m_entityData.currentAbility;
                if (ability == AbilityWandFirebolt || ability == AbilityFirebolt ||
                    ability == AbilityBraceletFirebolt || ability == AbilityWandWaterDrop ||
                    ability == AbilityWaterDrop || ability == AbilityBraceletWaterDrop) {
                    float damage =
                        creature->damageScale(creature->m_entityData.currentAbility) * creature->spellPower();
                    spell.damage = (1.25f - (float)rand() * 0.5f / float(RAND_MAX)) * damage * (variance + 1.0f);
                } else if (ability == AbilityFireSalvo || ability == AbilityWaterSalvo) {
                    float damage =
                        creature->damageScale(creature->m_entityData.currentAbility) * creature->spellPower();
                    spell.knockback = 0.25f;
                    spell.damage = (1.25f - (float)rand() * 0.5f / float(RAND_MAX)) * damage * (variance + 1.0f);
                    spell.visualSize += 0.5f;
                } else {
                    float damage =
                        creature->damageScale(creature->m_entityData.currentAbility) * creature->spellPower();
                    spell.knockback = 1.0f;
                    spell.damage = (1.25f - (float)rand() * 0.5f / float(RAND_MAX)) * damage * (variance + 1.0f);
                    spell.visualSize += 1.0f;
                }
            }
            spell.damage *= combo::shotFactor(*creature); // 2.2.15: a spell chain's step
            // 2.2.19: the caster's school (MageSchools.h): fire, water, earth or electric.
            if (creature->m_entityData.classType == ClassMage || creature->m_entityData.classType == ClassRunekeeper)
                spell.element = (unsigned char)mage::elementOf(creature->m_entityData);
            int ability = creature->m_entityData.currentAbility;
            spell.powered = ability == AbilityFireSalvo || ability == AbilityWaterSalvo || ability == AbilityFireball ||
                            ability == AbilityWaterSplash;
            // 2.2.18: a caster step's own kind of spell (SpellCraft.h): its flight, burst and look; the
            // bangles' spread casts two more pellets beside it.
            if (spell.projectileType == ProjectileMagic && creature->m_entityData.hostilityType == HostilityEnemy) {
                spell.unused38 = foe::bolt::source(*this,*creature);
                // Alpha leaves non-mage spell damage untyped. Carry the cast's
                // colours separately so water-looking species keep their damage rules.
                if (!spell.unused38 && !spell.element)
                    spell.unused38 = foe::bolt::NativeSchool | (foe::bolt::waterCast(ability) ? ElementWater : ElementFire);
            }
            BulletPacket spread[2];
            const int spreadCount = spellcraft::shapeCast(*creature, spell, spread);
            if(spell.projectileType==ProjectileMagic && spell.powered && !spellcraft::falls(spell)) {
                spell.velocity*=.84f;
                spell.velocity[2]+=4.8f;
            }
            if(spell.element==ElementElectric) spell.visualSize*=.59f;
            const bool leftBracelet=m_vigil && vigil::affinity::leftCast(ability) &&
                                    vigil::affinity::bracelets(*creature);
            for (int i = 0; i < spreadCount; ++i) {
                m_projectiles.push_back(spread[i]);
                if(leftBracelet)vigil::affinity::markLeft(m_projectiles.back());
                outgoing->projectiles.push_back(spread[i]);
            }
            m_projectiles.push_back(spell);
            if(leftBracelet)vigil::affinity::markLeft(m_projectiles.back());
            if (charge > 0.0f) {
                mana -= charge;
                if (0.0f > mana)
                    mana = 0.0f;
                charge = 0.0f;
            }
            // A powered spell uses up buff 9 (2.2.18: not a basic step's own orb or burst).
            if (spell.powered && !spellcraft::kindOf(spell) && creature->findBuff(BuffInstantFire)) {
                Creature::Buff buff;
                buff.type = BuffInstantFire;
                buff.timeRemaining = 0;
                creature->setBuff(buff);
                BuffPacket packet;
                packet.sourceId = creature->m_id;
                packet.targetId = creature->m_id;
                packet.buff = buff;
                outgoing->buffs.push_back(packet);
            }
            outgoing->projectiles.push_back(spell);
            ServerUpdates::SoundPacket sound;
            sound.position = position;
            sound.pitch = 1.0f;
            sound.volume = 0.9f;
            ability = creature->m_entityData.currentAbility;
            if (foe::bolt::colored(spell.unused38)) {
                const auto body=foe::bolt::surface(spell.unused38);
                sound.sound=body==foe::bolt::Mineral?SoundArrowDestroy:body==foe::bolt::Liquid?SoundDrop:SoundMagic02;
                sound.pitch=body==foe::bolt::Mineral?.78f:body==foe::bolt::Liquid?.70f:1.05f;
            } else if (foe::bolt::visualElement(spell) == ElementWater) {
                sound.sound = SoundWatersplash;
                if (ability == AbilityWandWaterDrop || ability == AbilityWaterDrop ||
                    ability == AbilityBraceletWaterDrop)
                    sound.pitch = 1.25f;
            } else if (spell.element == ElementEarth || spell.element == ElementElectric) {
                // 2.2.19: a stone scrape, a crackle (SpellSounds.h); the light bolts higher and shorter.
                sound.sound = spellsound::castOf(spell.element);
                if (ability == AbilityWandFirebolt || ability == AbilityFirebolt || ability == AbilityBraceletFirebolt)
                    sound.pitch = 1.6f;
            } else {
                sound.sound = SoundFireball;
                if (ability == AbilityWandFirebolt || ability == AbilityFirebolt || ability == AbilityBraceletFirebolt)
                    sound.pitch = 2.0f;
            }
            outgoing->sounds.push_back(sound);
            break;
        }
        default:
            break;
        }

        // Four seconds after the last hit the combo ends, the attack is rescaled and held cooldowns
        // restart; free cooldowns run down.
        if (!m_client || creature == m_localPlayer) {
            creature->m_entityData.timeSinceHit += milliseconds;
            if (creature->m_entityData.timeSinceHit > 4000) {
                float tempo = creature->tempo();
                creature->m_entityData.hitCombo = 0;
                creature->m_entityData.timeSinceAbility =
                    (int)(tempo / creature->tempo() * (float)creature->m_entityData.timeSinceAbility);
                for (std::map<int, int>::iterator cooldown = creature->m_skillCooldowns.begin();
                     cooldown != creature->m_skillCooldowns.end(); cooldown++) {
                    if (creature->holdsCooldown(cooldown->first))
                        cooldown->second = creature->cooldown(cooldown->first, -1);
                }
            }
        }
        for (std::map<int, int>::iterator cooldown = creature->m_skillCooldowns.begin();
             cooldown != creature->m_skillCooldowns.end(); cooldown++) {
            if (!creature->holdsCooldown(cooldown->first)) {
                cooldown->second -= milliseconds;
                if (cooldown->second < 0)
                    cooldown->second = 0;
            }
        }
        // The buffs run out; a bulwark ends a stun, poison hurts every 800 ms (Venom.h).
        std::list<std::list<Creature::Buff>::iterator> expired;
        for (std::list<Creature::Buff>::iterator it2 = creature->m_buffs.begin(); it2 != creature->m_buffs.end();
             it2++) {
            Creature::Buff &buff = *it2;
            if(buff.type==petrify::Stone)continue; // already advanced before layer culling
            buff.timeRemaining -= milliseconds;
            if (buff.timeRemaining <= 0) {
                if (buff.type == smoke_cover::Veil) creature->m_stealth = 0.f;
                expired.push_back(it2);
                continue;
            }
            switch (buff.type) {
            case BuffBulwark:
                if (creature->m_entityData.stunTime > 0)
                    creature->m_entityData.stunTime = 0;
                break;
            case BuffInspired: {
                // Keep healing authoritative even when the beneficiary is a remote player.
                int pulses = (buff.timeRemaining + milliseconds) / 1000 - buff.timeRemaining / 1000;
                Creature *source = creatureByID(buff.sourceId);
                if (!m_client && source && pulses && creature->m_entityData.hp < creature->maxHP()) {
                    HitPacket heal;
                    heal.attackerId = buff.sourceId;
                    heal.targetId = creature->m_id;
                    heal.position = creature->m_entityData.position;
                    heal.damage = -buff.strength * pulses;
                    if (m_localPlayer || creature->m_entityData.hostilityType != HostilityPlayer)
                        outgoing->hits.push_back(heal);
                    applyHit(heal, outgoing, &changedZones);
                }
                break;
            }
            case BuffPoisoned:
                // Patch 748 (Venom.h): a tick is a hit of its own, so no armour, resistance, block or roll
                // stands between the poison and the health it eats (it went through attackCreature as its
                // source's magical blow, and a tick that small always came to nothing). The Antidote ends it.
                if (venom::immune(*creature) ||
                    (m_vigil && !vigil::affinity::acceptsVenom(*creature,creatureByID(buff.sourceId)))) {
                    buff.timeRemaining = 0;
                    expired.push_back(it2);
                    break;
                }
                if (!m_client && creature->m_entityData.hp > 0.0f &&
                    m_clock / venom::TickMs != (m_clock - milliseconds) / venom::TickMs) {
                    Creature *source = creatureByID(buff.sourceId);
                    if (source && source->m_entityData.hp <= 0.0f)
                        source = 0;
                    const HitPacket sting = venom::sting(*creature, buff, source);
                    // A remote traveler's health is its own client's: applyHit passes the hit on.
                    if ((creature == m_localPlayer || creature->m_entityData.hostilityType != HostilityPlayer) &&
                        !vigil::contact(*this,sting))
                        outgoing->hits.push_back(sting);
                    applyHit(sting, outgoing, &changedZones);
                }
                break;
            }
        }
        for (std::list<std::list<Creature::Buff>::iterator>::iterator it2 = expired.begin(); it2 != expired.end();
             it2++)
            creature->m_buffs.erase(*it2);

        // A stun interrupts the ability.
        creature->m_entityData.stunTime -= milliseconds;
        if (creature->m_entityData.stunTime > 0) {
            creature->m_entityData.timeSinceAbility = 0;
            creature->m_entityData.currentAbility = AbilityNone;
        }
        // The ability's clock; its cooldown starts with it. A dive (54) strikes downwards.
        if (creature->m_entityData.hostilityType != HostilityAttackableObject &&
            (creature->m_entityData.timeSinceAbility >= 0 || creature->m_entityData.currentAbility == AbilityNone)) {
            if (creature->m_entityData.timeSinceAbility == 0) {
                int ability = creature->m_entityData.currentAbility;
                creature->m_skillCooldowns[ability] = creature->cooldown(ability, -1);
            }
            creature->m_entityData.timeSinceAbility += milliseconds;
            if (creature->m_entityData.currentAbility == AbilitySmash &&
                creature->m_entityData.timeSinceAbility > creature->anticipationTime() &&
                creature->m_entityData.timeSinceAbility < creature->attackDuration() &&
                creature->m_entityData.timeSinceAbility < creature->anticipationTime() + creature->strikeTime()) {
                // 2.2.20 (the player: "I also dont want attacks that pull you to the ground really fast"): a player's
                // smash eases down to at most 10 blocks a second (a gentle descent) and never
                // speeds up a faster natural fall; enemies keep Alpha's 60 blocks a second slam.
                if (creature->m_entityData.hostilityType == HostilityPlayer) {
                    float &fall = creature->m_entityData.velocity[2];
                    if (fall > -10.0f)
                        fall = (std::max)(-10.0f, fall - 0.05f * (float)milliseconds);
                } else {
                    creature->m_entityData.velocity[2] = -60.0f;
                }
            }
        }
        // 2.2.15: the dash cooldown, the air dash and a parry that caught nothing (CombatMoves.h).
        combat_moves::tick(*this, *creature, milliseconds);
        // When an attack is over, the creatures that dodged it without being struck get their reward and a
        // dodge hit.
        if (creature->m_entityData.currentAbility == AbilityNone) {
            for (std::set<long long>::iterator dodger = creature->m_dodgingCreatures.begin();
                 dodger != creature->m_dodgingCreatures.end(); dodger++) {
                if (creature->m_struckCreatures.find(*dodger) != creature->m_struckCreatures.end())
                    continue;
                Creature *target = creatureByID(*dodger);
                if (!target)
                    continue;
                target->applyDodgeBonus(outgoing);
                HitPacket hit;
                hit.damage = 0.0f;
                hit.attackerId = creature->m_id;
                hit.targetId = target->m_id;
                hit.hitType = HitTypeDodge;
                hit.critical = 0;
                hit.position = target->m_entityData.position;
                outgoing->hits.push_back(hit);
            }
            creature->m_struckCreatures.clear();
            creature->m_dodgingCreatures.clear();
        }

        // Mana: a caster's grows except while casting, the others' drains except while charging or
        // blocking.
        int ability = creature->m_entityData.currentAbility;
        float &mana = creature->m_entityData.mp;
        if (creature->isCaster()) {
            if (ability != AbilitySupportRay &&
                !((ability == AbilityFireRay || ability == AbilityFireball || ability == AbilityFireSalvo ||
                   ability == AbilityWaterSalvo || ability == AbilityFireVortex || ability == AbilityWaterVortex ||
                   ability == AbilityWaterSplash || ability == AbilityHealingStream) &&
                  creature->m_entityData.timeSinceAbility < creature->attackDuration()))
                mana += elapsed * 0.0001f;
        } else if (ability != AbilityChargedShot && ability != AbilitySalvo && ability != AbilityChargeBoomerang &&
                   ability != AbilityCrush && ability != AbilitySwirl && ability != AbilityMonsterCharge &&
                   ability != AbilityBlock) {
            mana -= elapsed * 5e-05f;
        }
        if (0.0f > mana)
            mana = 0.0f;
        if (mana > 1.0f)
            mana = 1.0f;
        float &blockPower = creature->m_entityData.blockPower;
        if (combat_moves::guardRest(*this, *creature, elapsed, creature->isBlocking())) {
        } else if (creature->isBlocking()) {
            if (blockPower > 0.0f) {
                Item &shield = creature->m_entityData.equipment.weaponLeft;
                const float steady = (remedies::active(*creature, remedies::Guard) ? 0.65f : 1.0f) *
                                     smithy::guard(creature->m_entityData.equipment);
                const bool shieldRaised = shield.category == ItemCategoryWeapon && shield.id == WeaponShield;
                const float holdMs = combat_moves::guarding(*creature) ? (shieldRaised ? 8000.f : 5500.f)
                                                                       : (shieldRaised ? 1200.f : 600.f);
                blockPower -= elapsed * steady / holdMs;
                if (0.0f > blockPower)
                    blockPower = 0.0f;
            }
        } else {
            blockPower += elapsed / 2000.0f;
        }
        if (blockPower > 1.0f)
            blockPower = 1.0f;
        if (creature->m_entityData.currentAbility != AbilityNone)
            creature->m_entityData.setToggles((1 << CreatureToggleGliding), false);
        if (creature->m_entityData.acceleration.squaredLength() > 0.0f)
            creature->m_entityData.setToggles((1 << CreatureToggleSneaking), false);
        // Moving gets one up from a seat or a bed.
        if ((creature->m_entityData.currentAbility == AbilitySit ||
             creature->m_entityData.currentAbility == AbilitySleep) &&
            creature->m_entityData.acceleration.squaredLength() > 0.0f)
            creature->m_entityData.currentAbility = AbilityNone;
        {
            NOVA_SCOPE(Remedies);
            elixir::advance(*this,*creature,milliseconds,*outgoing); // patch 748 (before the remedies restore)
            remedies::advance(*this,*creature,milliseconds,*outgoing);
            cooking::advanceMeal(*this,*creature,milliseconds,*outgoing); // 2.2.223
        }
        // Drinking or eating heals and regenerates in 200 ms steps over the item's cooldown (half as much
        // for computer creatures).
        if (((!m_client && creature->m_entityData.hostilityType != HostilityPlayer) || creature == m_localPlayer) &&
            (creature->m_entityData.currentAbility == AbilityDrink ||
             creature->m_entityData.currentAbility == AbilityEat)) {
            Item &item = creature->m_entityData.actionItem;
            int time = creature->m_entityData.timeSinceAbility;
            int before = time - milliseconds;
            const bool flaskAction = m_vigil && (vigil::flask(item,false) || vigil::flask(item,true));
            // A replicated bottle animates on all peers. Only the owner has a
            // receipt and can apply its dose through the ordinary potion path.
            const bool authorized = !flaskAction || (creature == m_localPlayer &&
                vigil::advanceSip(creature->m_entityData,m_vigil->sip,m_vigil->sipId,before));
            if (authorized && before < item.cooldown() && before / 200 != time / 200) {
                const int completed=(std::min)(item.cooldown(),time)/200;
                const int earlier=(std::max)(0,before)/200;
                float share = 200.f*(completed-earlier)/float(item.cooldown());
                if (creature->m_entityData.hostilityType != HostilityPlayer)
                    share *= 0.5f;
                const int dose=remedies::index(item);
                const float missing=(std::max)(0.f,creature->maxHP()-creature->m_entityData.hp);
                // 2.2.18: Iron Gut, Field Medic, Camp Cook (SkillTreeFx.h): drinks and food do more.
                const float potency=1.f+(std::max)(0.f,skill_tree::fx(*creature,creature->m_entityData.currentAbility==AbilityDrink?skill_tree::FxPotion:skill_tree::FxFood));
                const auto flask = flaskAction ? vigil::flaskDose(m_vigil->sipId==vigil::goods::Azure,
                    m_vigil->carried.bag.strength,creature->maxHP()) : vigil::FlaskDose{};
                const float hp = flaskAction ? flask.hp : remedies::healing(item,creature->m_entityData.level);
                const float healing=(std::min)(missing,hp*share*potency);
                if(dose>=0) {
                    const auto &recipe=remedies::doses[dose];
                    const float mp = flaskAction ? flask.mp : recipe.mp*.01f;
                    creature->m_entityData.mp=(std::min)(1.f,creature->m_entityData.mp+mp*share*potency);
                    creature->m_stamina=(std::min)(1.f,creature->m_stamina+recipe.stamina*.01f*share*potency);
                    // A remedy shows what it restores: a few motes rising round the drinker,
                    // blue for mana, amber for breath, green for mending, every 400 ms.
                    if(time/400!=before/400) {
                        ServerUpdates::ParticlePacket motes;
                        motes.position=creature->m_entityData.position;
                        motes.color=recipe.mp>=recipe.stamina && recipe.mp>0?plasma::Vector<4,float>(.46f,.66f,1.f,.85f):
                                    recipe.stamina>0?plasma::Vector<4,float>(1.f,.78f,.38f,.85f):
                                    plasma::Vector<4,float>(.58f,.92f,.52f,.85f);
                        // Patch 748: a brewed potion's motes are the colour of its draught (ElixirItems.h).
                        if(const int potion=elixir::kind(item);potion>=0)
                            motes.color={elixir::sorts[potion].r,elixir::sorts[potion].g,elixir::sorts[potion].b,.85f};
                        motes.acceleration={0,0,.9f};motes.count=2;motes.size=.075f;
                        motes.spread=creature->m_entityData.appearance.size[0]*.35f;motes.type=ParticleGlow;
                        outgoing->particles.push_back(motes);
                    }
                }
                if (healing > 0.0f) {
                    HitPacket heal;
                    heal.position = creature->m_entityData.position;
                    heal.targetId = creature->m_id;
                    heal.attackerId = -1;
                    heal.damage = -healing;
                    heal.critical = 0;
                    outgoing->hits.push_back(heal);
                    creature->m_entityData.hp += healing;
                    if (creature->m_entityData.hp > creature->maxHP())
                        creature->m_entityData.hp = creature->maxHP();
                }
                float regeneration =
                    item.regenerationValue() / powf(2.0f, (float)creature->m_entityData.level * 0.25f) * share * potency;
                float &recovering = creature->m_entityData.revivalPenalty;
                recovering += regeneration;
                if (recovering >= 0.0f) {
                    if (0.0f > recovering - regeneration) {
                        ServerUpdates::SoundPacket sound;
                        sound.sound = SoundUpgrade2;
                        sound.position = creature->m_entityData.position;
                        outgoing->sounds.push_back(sound);
                    }
                    recovering = 0.0f;
                }
                if (dose!=25 && before / ConsumptionSoundPeriodMs != time / ConsumptionSoundPeriodMs) {
                    ServerUpdates::SoundPacket sound;
                    sound.position = creature->m_entityData.position;
                    sound.pitch = 1.0f;
                    sound.sound = SoundDrink2;
                    outgoing->sounds.push_back(sound);
                }
            }
        }

        // Aggro fades (to at least 0.01 for a living target); targets that died, and spent aggro, are
        // forgotten. Hit counts fade likewise.
        std::list<std::map<long long, float>::iterator> forgotten;
        float fade = elapsed * 0.00025f;
        for (std::map<long long, float>::iterator aggro = creature->m_aggro.begin(); aggro != creature->m_aggro.end();
             aggro++) {
            float weight = aggro->second - fade;
            aggro->second = weight;
            Creature *target = creatureByID(aggro->first);
            if (!target)
                continue;
            if (target->m_entityData.hp > 0.0f && 0.01f > weight)
                aggro->second = 0.01f;
            if (0.0f >= aggro->second || (aggro->first != 0 && 0.0f >= target->m_entityData.hp))
                forgotten.push_back(aggro);
        }
        for (std::list<std::map<long long, float>::iterator>::iterator it2 = forgotten.begin(); it2 != forgotten.end();
             it2++)
            creature->m_aggro.erase(*it2);
        std::list<std::map<long long, float>::iterator> faded;
        float none = 0.0f;
        for (std::map<long long, float>::iterator count = creature->m_hitCounts.begin();
             count != creature->m_hitCounts.end(); count++) {
            blend(count->second, none, milliseconds, 0.001f);
            Creature *target = creatureByID(count->first);
            if (!target || 0.0f >= target->m_entityData.hp)
                faded.push_back(count);
        }
        for (std::list<std::map<long long, float>::iterator>::iterator it2 = faded.begin(); it2 != faded.end(); it2++)
            creature->m_hitCounts.erase(*it2);
        // An enemy nobody fights is healed at once. 2.2.18 (the player: "If an enemy loses aggro, instead of instantly
        // getting full health, it should start slowly regenerating health"): in a living world it mends 2 % a
        // second after 5 s out of combat (tell::mend); a shrinking co-op pool keeps its share; the hill keeps
        // its wounds as before.
        if (!m_client && m_livingGeography && creature->m_entityData.hostilityType == HostilityEnemy &&
            creature->m_entityData.hp > 0.0f) {
            auto &body=creature->m_entityData;
            // Patch 722 (the player: "this shouldn't go away if it loses aggro on your friend, the added max
            // health buff is permanent for that enemy"): the party's share of a foe's health and the
            // travelers who earned it stay for the foe's whole life (they went when nobody held its eye).
            if (body.questZone[2]!=hill::BossTag && !(m_vigil && vigil::boss(body.questZone[2])))
                tell::mend(*creature, milliseconds);
        } else if (!m_client && creature->m_entityData.hostilityType == HostilityEnemy && creature->m_entityData.hp > 0.0f &&
            creature->m_aggro.empty()) {
            // The hill retains its wounds after a party falls or leaves; any other foe is whole again.
            auto &body=creature->m_entityData;
            if (body.questZone[2]!=hill::BossTag)
                body.hp=creature->maxHP();
        }

        NOVA_SPAN_END(CreatureAct);
        if(stoneHeld) {
            // Keep poison, cooldowns and aggro ticking above, but no steering,
            // gravity, attack travel or collision pushes until the stone breaks.
            petrify::stop(*creature);
            creature->m_hitFlash*=std::exp(-.0075f*milliseconds);
            continue;
        }
        NOVA_SPAN(CreatureMove);
        // Movement: this step's share of the acceleration, none while stunned, no rising under
        // CreatureFlagPartlyAboveWater unless climbing.
        bool canStepUp = true;
        plasma::Vector<3, float> step = seconds * creature->m_entityData.acceleration;
        if (creature->m_entityData.stunTime > 0)
            step = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        // Patch 732 (NpcCalm.h): a townsperson pushing against something without getting anywhere rests.
        if (!m_client && creature->m_entityData.hostilityType == HostilityFriendlyNpc && creature->m_entityData.hp > 0.0f &&
            creature->m_aggro.empty() && !creature->m_entityData.binaryToggles.climbing) {
            const auto &push = creature->m_entityData.acceleration;
            if (npc_calm::rests(creature->m_id, float(creature->m_entityData.position[0]),
                                float(creature->m_entityData.position[1]),
                                push[0] * push[0] + push[1] * push[1] > 0.04f, npc_calm::clock())) {
                step[0] = 0.0f;
                step[1] = 0.0f;
                creature->m_entityData.velocity[0] = 0.0f;
                creature->m_entityData.velocity[1] = 0.0f;
            }
        }
        if (!creature->m_entityData.binaryToggles.climbing &&
            (creature->m_entityData.flags & (1 << CreatureFlagPartlyAboveWater))) {
            float &rise = step[2];
            if (rise > 0.0f)
                rise = 0.0f;
        }
        // Leaning into turns: half the angle between the velocity and the push, in degrees (more for small
        // creatures, much more gliding).
        plasma::Vector<2, float> push(step[0], step[1]);
        float lean = 0.0f;
        if ((double)push.squaredLength() > 0.01) {
            plasma::Vector<2, float> heading(creature->m_entityData.velocity[0], creature->m_entityData.velocity[1]);
            if (heading.squaredLength() > 0.01f) {
                push.normalize();
                heading.normalize();
                float cross = heading[1] * push[0] - heading[0] * push[1];
                if (-1.0f > cross)
                    cross = -1.0f;
                else if (cross > 1.0f)
                    cross = 1.0f;
                lean = (float)(asinf(cross) / 3.141592653589793 * 180.0 * 0.5);
            }
        }
        plasma::Vector<3, float> &size = creature->m_entityData.appearance.size;
        float &width = size[0];
        if (width > 2.0f)
            lean *= 2.0f / width;
        float &roll = creature->m_entityData.rotation[1];
        if (creature->isGliding()) {
            lean *= 40.0f;
            if (lean > 90.0f)
                lean = 90.0f;
            else if (-90.0f > lean)
                lean = -90.0f;
            blend(roll, lean, milliseconds, 0.001f);
        } else {
            blend(roll, lean, milliseconds, 0.005f);
        }
        plasma::Vector<2, float> velocity(creature->m_entityData.velocity[0], creature->m_entityData.velocity[1]);

        // The speed: 6 blocks per second, 8 for bosses and tinted enemies, 12 for pets, scaled by the
        // skills for swimming (and its ability 107), riding, hang gliding and climbing.
        float speed = 6.0f;
        if (creature->isBoss() || (creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagTinted)))
            speed = 8.0f;
        if (creature->m_entityData.hostilityType == HostilityPet)
            speed = 12.0f;
        // 2.2.18b (the player: "give every single enemy in the game a different speed stat ... a wolf is gonna be faster
        // than a crab"): a hostile creature walks at its own kind's pace, a touch quicker with level up to a
        // ceiling (FoeSpeed.h; synced data only, so the host and the clients agree).
        if (creature->m_entityData.hostilityType == HostilityEnemy && foe_speed::applies())
            speed = foe_speed::walk(*creature, speed);
        const auto &sail=creature->m_entityData;
        // A mage can keep a weapon drawn for ten seconds after the cast.
        // Reduce pace through the cast itself, including its recovery, on both peers.
        if(sail.classType==ClassMage && sail.hostilityType==HostilityPlayer &&
           (sail.currentAbility==AbilityFireSwirl || sail.currentAbility==AbilityWaterSwirl ||
            sail.currentAbility==AbilityFireVortex || sail.currentAbility==AbilityWaterVortex ||
            sail.currentAbility==AbilityFireball || sail.currentAbility==AbilityWaterSplash ||
            sail.currentAbility==AbilityFireSalvo || sail.currentAbility==AbilityWaterSalvo ||
            sail.currentAbility==AbilityWandFirebolt || sail.currentAbility==AbilityWandWaterDrop ||
            sail.currentAbility==AbilityBraceletFirebolt || sail.currentAbility==AbilityBraceletWaterDrop) &&
           sail.timeSinceAbility<creature->attackDuration()) speed*=.80f;
        // 2.2.39 (charge attacks): a traveler gathering a grounded weapon art's charge walks at half pace (the
        // synced windup cue, so every client moves the charger alike).
        if(sail.hostilityType==HostilityPlayer && creature->m_journey.pose==journey::Windup && creature->m_journey.poseMs>0 &&
           creature->m_journey.windupArt!=journey::None) speed*=.5f;
        if(remedies::active(*creature,remedies::Stride) && (sail.flags&(1<<CreatureFlagOnGround)) &&
           !(sail.flags&(1<<CreatureFlagInWater)) && !sail.binaryToggles.gliding &&
           sail.currentAbility!=AbilityRidePet && sail.currentAbility!=AbilitySailBoat) speed*=1.12f;
        if((sail.flags&(1<<CreatureFlagOnGround)) && !(sail.flags&(1<<CreatureFlagInWater)) && !sail.binaryToggles.gliding &&
           sail.currentAbility!=AbilityRidePet && sail.currentAbility!=AbilitySailBoat) {
            speed*=smithy::stride(sail.equipment);
            speed*=(std::max)(.4f,1.f+skill_tree::fx(*creature,skill_tree::FxRunSpeed)); // 2.2.18: Fleet Foot, Wayfarer's Pace...
            if(creature==m_localPlayer && travelways::portaging(*creature)) speed*=.86f; // 2.2.40: a boat on the shoulders
        }
        const bool afloat=sail.currentAbility==AbilitySailBoat && (sail.flags&(1<<CreatureFlagInWater));
        const bool anchored=afloat && m_hasMarketWard && sail.binaryToggles.moored;
        const bool looseHelm=afloat && !anchored && m_hasMarketWard &&
            std::hypot(sail.acceleration[0],sail.acceleration[1])<.1f &&
            getBlock(int(sail.position[0]),int(sail.position[1]),-10,nullptr).blockType()==BlockWater;
        if (creature->m_entityData.currentAbility == AbilitySailBoat) {
            if (afloat) {
                speed *= anchored?0.f:bonusFromLevel(sail.skillLevels[SkillBoatDriving]);
                speed *= 1.f+(std::max)(0.f,skill_tree::fx(*creature,skill_tree::FxBoatSpeed)); // 2.2.18
                // An untrained helmsman cannot propel the boat. A loose hull
                // retains its actual current velocity through the speed cap.
                if(looseHelm) speed=(std::max)(speed,.8f);
                // 2.2.40: a river's current runs past the helm's own pace, trained or not (TravelWays.h).
                if(creature==m_localPlayer) speed=travelways::riverCap(*creature,speed);
            }
        } else if (creature->m_entityData.flags & (1 << CreatureFlagInWater)) {
            speed *= swimmingSpeed(creature->m_entityData.skillLevels[SkillSwimming]);
            if(remedies::active(*creature,remedies::Swim))speed*=1.25f;
            speed*=smithy::swim(creature->m_entityData.equipment);
            speed*=1.f+(std::max)(0.f,skill_tree::fx(*creature,skill_tree::FxSwimSpeed)); // 2.2.18: Strong Stroke
        }
        if (creature == m_localPlayer) {
            if (creature->m_entityData.currentAbility == AbilitySailBoat &&
                (creature->m_entityData.flags & (1 << CreatureFlagOnGround)) &&
                !(creature->m_entityData.flags & (1 << CreatureFlagInWater)))
                creature->m_entityData.currentAbility = AbilityNone;
            // Riding the companion (ability 106) needs a living pet and the riding skill, and costs riding
            // stamina while moving.
            if (creature == m_localPlayer && creature->m_entityData.currentAbility == AbilityRidePet) {
                const float riding=ridingSpeed(creature->m_entityData.skillLevels[SkillPetRiding]);
                if(!mount_travel::mount(*creature,creatureByID(creature->m_companionId)) || riding<=0.f ||
                   creature->m_ridingStamina<=0.f || creature->m_entityData.binaryToggles.climbing) {
                    creature->m_entityData.currentAbility=AbilityNone;
                } else {
                    speed*=riding*(1.f+(std::max)(0.f,skill_tree::fx(*creature,skill_tree::FxRideSpeed)));
                }
            }
        }
        // A debugging switch of the world (m_debugFlags bit 0) makes the local player fast.
        if (creature == m_localPlayer && (m_debugFlags & (1 << WorldDebugFastMovement)))
            speed = 20.0f;
        if (creature->m_entityData.binaryToggles.gliding) {
            int skill=creature->m_entityData.skillLevels[SkillHangGliding];
            if(creature->m_campLaunchMs>0 && skill<1)skill=1;
            float gliding = hangGlidingSpeed(skill);
            if (gliding > 0.0f) {
                if (!(creature->m_entityData.flags & (1 << CreatureFlagOnGround)))
                    speed *= gliding * smithy::glide(creature->m_entityData.equipment) *
                             (1.f + (std::max)(0.f, skill_tree::fx(*creature,skill_tree::FxGlideSpeed))); // 2.2.18: Updraft, Sky Sailor
            } else {
                creature->m_entityData.binaryToggles.gliding = 0;
            }
        }
        // Climbing costs stamina by the lack of climbing skill; at 1 % the creature lets go.
        if (creature->m_entityData.binaryToggles.climbing &&
            creature->m_entityData.acceleration.squaredLength() > 0.0f && !airways::hanging(*creature)) { // 2.2.39: a rope ladder or a line costs none
            float climbing = climbingSpeed(creature->m_entityData.skillLevels[SkillClimbing]);
            if (climbing > 0.0f) {
                if (!creature->m_entityData.binaryToggles.gliding &&
                    (creature->m_entityData.flags & (1 << CreatureFlagAtWall)) &&
                    !(creature->m_entityData.flags & (1 << CreatureFlagOnGround))) {
                    creature->m_stamina -= (1.0f - climbing) * 0.0005f * elapsed * (remedies::active(*creature,remedies::Grip)?.55f:1.f) *
                                         smithy::climbCost(creature->m_entityData.equipment) *
                                         (1.f - std::clamp(skill_tree::fx(*creature,skill_tree::FxClimbCost), 0.f, .8f)); // 2.2.18: Strong Grip
                    if (0.0f > creature->m_stamina)
                        creature->m_stamina = 0.0f;
                    if (0.01f > creature->m_stamina)
                        creature->m_entityData.binaryToggles.climbing = 0;
                }
            } else {
                creature->m_entityData.binaryToggles.climbing = 0;
            }
        }
        // Stealth (ability 79, the stealth factor m_stealth): slower, and lost by light (the zone's
        // lights, street lights and lamps lying about within 16 blocks, lit lamps within 10), by day and
        // by moving; sneaking (toggle bit 10) builds it, anything else loses it.
        float &stealth = creature->m_stealth;
        if (creature->m_entityData.currentAbility == AbilitySneak) {
            // 2.2.15: every class sneaks (the sneak key); the skill is the class's and the level's,
            // a rogue's Sneak skill points included (combat_moves::sneakSkill).
            const float sneakBonus = combat_moves::sneakSkill(*creature);
            // 2.2.16: the crawl (Alt + Ctrl, always at the walking pace) is very slow: about 2.5-3.4
            // blocks a second against the sneak's 6-10.
            const bool crawl = combat_moves::crawling(*creature);
            speed *= crawl ? sneakBonus * 0.14f + 0.42f : sneakBonus * 0.4f + 0.5f;
            speed *= 1.f + (std::max)(0.f, skill_tree::fx(*creature,skill_tree::FxSneakSpeed)); // 2.2.18: Silent Step
            const auto &position = creature->m_entityData.position;
            const float sun = glade::localSun(getTime(), m_livingGeography, m_generationSeed,
                                              int(position[0]), int(position[1])).light;
            float light = lightLevel(position) * sun;
            for (std::set<Zone *>::iterator it2 = playerZones.begin(); it2 != playerZones.end(); it2++) {
                Zone *const &zone = *it2;
                for (std::list<Zone::Plant>::iterator source = zone->m_plants.begin(); source != zone->m_plants.end();
                     source++) {
                    if (!(source->flags & (1 << PlantFlagEmissive)) ||
                        ((source->flags & (1<<PlantFlagNeedsLitBracket)) &&
                         !wollay::lampFitted(*this,*zone,int(source->position[0]),int(source->position[1]),int(source->position[2]))))
                        continue;
                    float distance = plasma::Vector<3, float>(source->position - position).squaredLength();
                    if (256.0f > distance)
                        light += (1.0f - distance * 0.00390625f) * (1.0f - distance * 0.00390625f) * 0.5f;
                }
                for (std::vector<Zone::Object>::iterator object = zone->m_objects.begin();
                     object != zone->m_objects.end(); object++) {
                    if (object->type != StaticObjectStreetLight)
                        continue;
                    float distance = plasma::Vector<3, float>(object->position - position).squaredLength();
                    if (256.0f > distance)
                        light += (1.0f - distance * 0.00390625f) * (1.0f - distance * 0.00390625f) * 0.5f;
                }
                for (std::vector<Zone::ZoneItem>::iterator item = zone->m_items.begin(); item != zone->m_items.end();
                     item++) {
                    if (item->item.category != ItemCategoryCandle)
                        continue;
                    float distance = plasma::Vector<3, float>(item->position - position).squaredLength();
                    if (256.0f > distance)
                        light += (1.0f - distance * 0.00390625f) * (1.0f - distance * 0.00390625f) * 0.5f;
                }
            }
            if (light > 1.0f)
                light = 1.0f;
            for (std::map<long long, Creature *>::iterator other = m_creatures.begin(); other != m_creatures.end();
                 other++) {
                Creature *carrier = other->second;
                if (!carrier || !carrier->m_entityData.binaryToggles.lampOn)
                    continue;
                float distance = plasma::Vector<3, float>(carrier->m_entityData.position - position).squaredLength();
                if (100.0f > distance)
                    light += (1.0f - distance / 100.0f) * (1.0f - distance / 100.0f);
            }
            const auto &motion = creature->m_entityData.velocity;
            stealth = sneak_meter::advance(stealth, sneakBonus, crawl, light, motion[0], motion[1], elapsed);
        } else if (creature->m_entityData.binaryToggles.sneaking) {
            stealth += (creature->abilitySkillBonus(AbilityAim, -1) * 0.0005f + 1e-05f) * elapsed;
            if (stealth > 1.0f)
                stealth = 1.0f;
        } else {
            stealth -= elapsed * 0.0005f;
            if (0.0f > stealth)
                stealth = 0.0f;
        }
        // Buff 3 keeps it full; mana grows with it.
        if (creature->findBuff(BuffCamouflage) || smoke_cover::hidden(*creature))
            stealth = 1.0f;
        creature->m_entityData.mp += elapsed * 0.00025f * stealth;
        if (creature->m_entityData.mp > 1.0f)
            creature->m_entityData.mp = 1.0f;
        // Stamina: fast gliding spends it, it recovers except while gliding or climbing.
        Creature::BinaryToggles &toggles = creature->m_entityData.binaryToggles;
        unsigned int flags = creature->m_entityData.flags;
        if (toggles.gliding && !(flags & (1 << CreatureFlagOnGround))) {
            if (toggles.fastMovement)
                creature->m_stamina -= elapsed * 0.0002f * (1.f - std::clamp(skill_tree::fx(*creature,skill_tree::FxGlideCost), 0.f, .8f)); // 2.2.18
        } else if (!(toggles.climbing && !toggles.gliding && (flags & (1 << CreatureFlagAtWall)) &&
                     !(flags & (1 << CreatureFlagOnGround)))) {
            creature->m_stamina += elapsed * 0.0001f * (1.f + (std::max)(0.f, skill_tree::fx(*creature,skill_tree::FxStaminaRegen))); // 2.2.18: Second Wind
        }
        if (0.0f > creature->m_stamina)
            creature->m_stamina = 0.0f;
        if (creature->m_stamina > 1.0f)
            creature->m_stamina = 1.0f;
        // Fast movement doubles the speed, except climbing or in the air.
        if (toggles.fastMovement && !(toggles.climbing && (flags & (1 << CreatureFlagAtWall))) &&
            !(toggles.gliding && !(flags & (1 << CreatureFlagOnGround))))
            speed = (float)(speed * 2.0);
        // Patch 714 (the player: "make them just a tiny bit slower so I can at least catch up to them"): an animal or
        // a coward running away keeps under a traveler's walking pace.
        speed = flee_pace::cap(*creature, speed);
        if (creature->findBuff(BuffTempoBoost))
            speed *= creature->abilitySkillBonus(AbilitySwiftness, -1) + 1.0f;
        // Charges and dashes rush at 40 blocks per second.
        int currentMovementAbility = creature->m_entityData.currentAbility;
        if (currentMovementAbility == AbilityIntercept ||
            (currentMovementAbility == AbilitySmash &&
             creature->m_entityData.timeSinceAbility < creature->anticipationTime() + creature->strikeTime()) ||
            ((currentMovementAbility == AbilityRetreat || currentMovementAbility == AbilityShuriken) &&
             creature->m_entityData.timeSinceAbility < RetreatRushDurationMs))
            speed = 40.0f;
        // The first 200 ms of a melee attack (and all of a charge) carry the attacker forward, until it
        // meets a hostile creature or after half a second.
        bool blocked = false;
        bool lunging =
            currentMovementAbility == AbilityIntercept ||
            ((currentMovementAbility == AbilityTwoHandedThrust || currentMovementAbility == AbilityTwoHandedSpin ||
              currentMovementAbility == AbilityTwoHandedSlam || currentMovementAbility == AbilityTwoHandedSwing ||
              currentMovementAbility == AbilityCrossedWeaponSweep ||
              currentMovementAbility == AbilityMonsterChargeStrike || currentMovementAbility == Ability3 ||
              currentMovementAbility == Ability62 || currentMovementAbility == AbilitySwirlStrike ||
              currentMovementAbility == Ability4 || currentMovementAbility == AbilityRightSlash ||
              currentMovementAbility == AbilityShieldAttack || currentMovementAbility == AbilityLeftSlash ||
              currentMovementAbility == AbilityRightStab || currentMovementAbility == AbilityLeftStab ||
              currentMovementAbility == AbilityRightSweep || currentMovementAbility == AbilityLeftSweep ||
              currentMovementAbility == AbilityOverheadChop || currentMovementAbility == AbilityKick ||
              currentMovementAbility == AbilityRightDaggerPierce || currentMovementAbility == AbilityLeftDaggerPierce ||
              currentMovementAbility == AbilityAmbush || currentMovementAbility == AbilityPerforate ||
              currentMovementAbility == AbilityBlockJab) &&
             creature->m_entityData.timeSinceAbility < 200) ||
            combo::lunging(*creature);
        // Patch 712 (the player: "when you swing the pickaxe, it doesn't pull you forward ... I try to stand
        // in place and swing at the ore, but it keeps moving me forward"): a swing with the pickaxe
        // in hand keeps its feet where they are.
        if (lunging && currentMovementAbility != AbilityIntercept &&
            mining::pick(creature->m_entityData.equipment.weaponRight))
            lunging = false;
        if (currentMovementAbility == AbilityRockFist && creature->m_art.active &&
            creature->m_art.elapsed >= creature->anticipationTime() &&
            creature->m_art.elapsed < creature->anticipationTime() + creature->strikeTime() &&
            (creature == m_localPlayer || !m_client)) {
            // Feed the ordinary swept collision integrator to stop the charge at walls.
            creature->m_entityData.retreat = 34.0f * creature->m_art.forward;
        }
        if ((creature == m_localPlayer || !m_client) && lunging) {
            blocked=chargeMeetsHostile(*creature);
            if (blocked || creature->m_entityData.timeSinceAbility > 500) {
                // A charge ends in the weapon's follow-up attack.
                if (creature->m_entityData.currentAbility == AbilityIntercept) {
                    creature->m_attackPower = 0;
                    creature->m_entityData.mp = 1.0f;
                    creature->m_entityData.currentAbility = AbilityNone;
                    creature->m_entityData.timeSinceAbility = 0;
                    Item &weapon = creature->m_entityData.equipment.weaponRight;
                    if (weapon.category == ItemCategoryWeapon) {
                        if (weapon.id == WeaponLongsword)
                            creature->m_entityData.currentAbility = AbilityPerforate;
                        else
                            creature->m_entityData.currentAbility =
                                weapon.id == WeaponDagger ? AbilityAmbush : AbilityKick;
                    }
                }
                if (creature->m_entityData.currentAbility == Ability47) {
                    creature->m_attackPower = 0;
                    creature->m_entityData.currentAbility = AbilitySmash;
                }
            }
            if (!blocked) {
                plasma::Matrix<float> turning;
                turning.identity();
                turning.rotateZ(creature->m_entityData.rotation[2]);
                step += turning.transformDirection(plasma::Vector<3, float>(0.0f, speed * 2.0f, 0.0f));
            }
        }
        // Eating ends sitting; until then the eater stands still.
        if (creature->m_entityData.currentAbility == AbilityEat) {
            if (creature->m_entityData.timeSinceAbility > creature->m_entityData.actionItem.cooldown())
                creature->m_entityData.currentAbility = AbilitySit;
            else
                speed = 0.0f;
        }
        // Rolling interrupts the ability (a ninja keeps a few attacks).
        if (creature->m_entityData.rollTime != 0 &&
            !((creature->m_entityData.currentAbility == AbilityRetreat ||
               creature->m_entityData.currentAbility == AbilityShuriken) &&
              creature->m_entityData.timeSinceAbility <= creature->attackDuration())) {
            if (creature->m_entityData.classType == ClassRogue &&
                creature->m_entityData.specialization == SpecializationNinja) {
                int rollingAbility = creature->m_entityData.currentAbility;
                if (rollingAbility != AbilityPerforate && rollingAbility != AbilityKick &&
                    rollingAbility != AbilityAmbush)
                    creature->m_entityData.currentAbility = AbilityNone;
            } else {
                creature->m_entityData.currentAbility = AbilityNone;
                creature->m_entityData.charge = 0.0f;
            }
        }
        // Abilities that drive the movement themselves.
        bool driven = false;
        int movementPhaseAbility = creature->m_entityData.currentAbility;
        int &time = creature->m_entityData.timeSinceAbility;
        float &turn = creature->m_entityData.rotation[2];
        if ((movementPhaseAbility == AbilityHeadbutt || movementPhaseAbility == Ability93 ||
             movementPhaseAbility == AbilityHornCharge) &&
            time <= creature->anticipationTime())
            speed = 0.0f;
        if ((movementPhaseAbility == AbilityHeadbutt || movementPhaseAbility == Ability93 ||
             movementPhaseAbility == AbilityHornCharge) &&
            time > creature->anticipationTime() &&
            time < creature->anticipationTime() +
                       creature->strikeTime() * ForwardLeapStrikeWindowNumerator / ForwardLeapStrikeWindowDenominator) {
            // A forward leap.
            plasma::Matrix<float> turning;
            turning.identity();
            turning.rotateZ(turn);
            step = 20.0f * turning.transformDirection(plasma::Vector<3, float>(0.0f, 1.0f, 0.0f));
            speed = 50.0f;
            driven = true;
        }
        if (creature->m_entityData.currentAbility == AbilityDashLeft && time > creature->anticipationTime() &&
            time < creature->anticipationTime() + creature->strikeTime()) {
            // A dodge to the left.
            plasma::Matrix<float> turning;
            turning.identity();
            turning.rotateZ(turn);
            step = 20.0f * turning.transformDirection(plasma::Vector<3, float>(-1.0f, 0.0f, 0.0f));
            speed = 60.0f;
            driven = true;
        }
        if (creature->m_entityData.currentAbility == AbilityDashRight && time > creature->anticipationTime() &&
            time < creature->anticipationTime() + creature->strikeTime()) {
            // To the right.
            plasma::Matrix<float> turning;
            turning.identity();
            turning.rotateZ(turn);
            step = 20.0f * turning.transformDirection(plasma::Vector<3, float>(1.0f, 0.0f, 0.0f));
            speed = 60.0f;
            driven = true;
        }
        if (creature->m_entityData.currentAbility == AbilityDashForward && time > creature->anticipationTime() &&
            time < creature->anticipationTime() + creature->strikeTime()) {
            // Forwards.
            plasma::Matrix<float> turning;
            turning.identity();
            turning.rotateZ(turn);
            step = 20.0f * turning.transformDirection(plasma::Vector<3, float>(0.0f, 1.0f, 0.0f));
            speed = 60.0f;
            driven = true;
        }
        if (creature->m_entityData.currentAbility == AbilityShellBlock && time < creature->attackDuration()) {
            speed = 0.0f;
            driven = true;
        }
        if (creature->m_entityData.currentAbility == AbilityShellSpin && time < creature->attackDuration()) {
            // A spin: two turns a second.
            turn += seconds * 720.0f;
            driven = true;
            speed = 12.0f;
        }
        movementPhaseAbility = creature->m_entityData.currentAbility;
        if ((movementPhaseAbility == AbilityHeadbutt || movementPhaseAbility == Ability93 ||
             movementPhaseAbility == AbilityHornCharge) &&
            time > creature->anticipationTime() && time < creature->attackDuration())
            driven = true;
        if (creature->m_entityData.hostilityType == HostilityType4)
            speed = 30.0f;
        movementPhaseAbility = creature->m_entityData.currentAbility;
        if ((movementPhaseAbility == AbilityTwoHandedSweep || movementPhaseAbility == AbilityStomp) &&
            time < creature->attackDuration() && time >= creature->anticipationTime() &&
            time >= creature->anticipationTime()) {
            speed = 0.1f;
            driven = true;
        }
        // Charging builds the charge (to at most the mana): with the tempo, a sniper's with its combo,
        // buff 2 with skill 102; buff 10 fills it.
        float &charge = creature->m_entityData.charge;
        if (creature->m_entityData.currentAbility == AbilityChargeFireball)
            charge += creature->tempo() * (elapsed * 0.0005f);
        movementPhaseAbility = creature->m_entityData.currentAbility;
        if ((movementPhaseAbility == AbilityChargedShot || movementPhaseAbility == AbilitySalvo ||
             movementPhaseAbility == AbilityChargeBoomerang || movementPhaseAbility == AbilityBlock ||
             movementPhaseAbility == AbilityCrush || movementPhaseAbility == AbilitySwirl ||
             movementPhaseAbility == AbilityMonsterCharge) &&
            time >= creature->anticipationTime()) {
            float gain = creature->tempo() * (elapsed * 0.00075f);
            if (creature->m_entityData.classType == ClassRanger &&
                creature->m_entityData.specialization == SpecializationSniper)
                gain *= std::min(4.0f, (float)creature->m_entityData.hitCombo / (float)creature->maxCombo()) + 1.0f;
            if (creature->findBuff(BuffWarFrenzy))
                charge += (creature->abilitySkillBonus(AbilityWarFrenzy, -1) * 9.0f + 1.0f) * gain;
            else
                charge += gain;
            if (creature->findBuff(BuffInstantShoot))
                charge = creature->m_entityData.mp;
        }
        if (charge > creature->m_entityData.mp)
            charge = creature->m_entityData.mp;
        if (creature->m_entityData.slowedTime != 0)
            speed *= 0.5f;
        else if(!creature->m_buffs.empty())
            speed*=petrify::pace(*creature);
        if (creature->m_entityData.sprintTime != 0)
            speed *= 1.5f;
        // Moving against the aim is up to half as fast.
        if (creature->m_entityData.binaryToggles.faceAim && creature->m_entityData.rollTime == 0 &&
            !((creature->m_entityData.currentAbility == AbilityRetreat ||
               creature->m_entityData.currentAbility == AbilityShuriken) &&
              time <= RetreatBackpedalExemptionMs)) {
            plasma::Vector<3, float> &aim = creature->m_entityData.attackRotation;
            plasma::Vector<3, float> &moving = creature->m_entityData.velocity;
            if (0.0f > plasma::Vector<2, float>(aim[0], aim[1]).dot(plasma::Vector<2, float>(moving[0], moving[1]))) {
                plasma::Vector<2, float> facing(aim[0], aim[1]);
                plasma::Vector<2, float> going(moving[0], moving[1]);
                facing.normalize();
                going.normalize();
                speed *= facing.dot(going) * 0.5f + 1.0f;
            }
        }
        if(creature->m_entityData.questZone[0]==foundry::sector &&
           wollay::foundryMotion(*this,*creature,step,speed,turn))driven=true;
        // The push accelerates; the horizontal speed is capped.
        plasma::Vector<3, float> &motion = creature->m_entityData.velocity;
        const bool swinging=creature==m_localPlayer && creature->m_journey.hookViewMs>0 &&
            creature->m_entityData.rollTime<=0 && creature->m_entityData.stunTime<=0;
        if(swinging) {
            const float steering=step.length();
            const float limit=seconds*13.f;
            if(steering>limit && steering>0.f)step*=limit/steering;
            speed=(std::max)(speed,32.f);
        }
        motion += step;
        if (plasma::Vector<2, float>(motion[0], motion[1]).squaredLength() > speed * speed) {
            plasma::Vector<2, float> capped(motion[0], motion[1]);
            capped.normalize();
            capped *= speed;
            motion[0] = capped[0];
            motion[1] = capped[1];
        }
        // 2.2.15: a dash drives the horizontal speed only; the fall below keeps its arc.
        if (creature == m_localPlayer || !m_client)
            combat_moves::drive(*this, *creature, motion, milliseconds);
        // Falling: climbers hold on, floating creatures and gliders fall at a tenth of the gravity (30
        // blocks per second squared); the height where the fall began is kept (m_fallStartHeight).
        float &fall = motion[2];
        const auto &flightBody=creature->m_entityData;
        const bool islandBird=rookery::resident(flightBody.race,flightBody.questZone[2],flightBody.hostilityType);
        const bool guidedBird=guild::dispatchRaven(flightBody.questZone[2]) || islandBird;
        const bool lightFall=((creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagFlying)) &&
                              creature->m_entityData.stunTime <= 0) || creature->isGliding();
        if (toggles.climbing && !toggles.gliding && (creature->m_entityData.flags & (1 << CreatureFlagAtWall))) {
            blend(motion, plasma::Vector<3, float>(0.0f, 0.0f, 0.0f), milliseconds, 0.0025f);
            if (fall > -10.0f)
                creature->m_fallStartHeight = (float)creature->m_entityData.position[2];
        } else if (guidedBird) {
            creature->m_fallStartHeight = float(creature->m_entityData.position[2]);
        } else if (lightFall) {
            fall -= seconds * 0.1f * 30.0f;
            creature->m_fallStartHeight = (float)creature->m_entityData.position[2];
        } else {
            if (fall >= 0.0f)
                creature->m_fallStartHeight = (float)creature->m_entityData.position[2];
            fall -= seconds * 30.0f;
        }
        if (m_hasMarketWard && creature->m_entityData.hostilityType==HostilityPlayer &&
            (sign.kind==omen::Fracture || !(creature->m_entityData.flags & (1<<CreatureFlagOnGround)))) {
            float lift=omen::draft(*this,*creature,sign);
            if(lift>0.f) {
                fall=std::clamp(fall+lift*seconds,-4.5f,6.8f);
                creature->m_fallStartHeight=float(creature->m_entityData.position[2]);
            } else if(lift<0.f && fall<0.f) {
                fall=(std::max)(lift,fall);
                creature->m_fallStartHeight=float(creature->m_entityData.position[2]);
            }
        }
        heights::IslandAir islandAir;
        if(creature==m_localPlayer && !(creature->m_entityData.flags & (1<<CreatureFlagOnGround))) {
            islandAir=heights::airAt(*this,*creature);
            if(islandAir.lee && fall<0.f) {
                fall=(std::max)(fall,-6.f);
                creature->m_fallStartHeight=float(creature->m_entityData.position[2]);
            }
        }
        // The local player's glider: water ends it; hitting a wall fast or landing tilted stuns.
        if (creature == m_localPlayer && creature->m_entityData.binaryToggles.gliding) {
            unsigned int state = creature->m_entityData.flags;
            if (state & (1 << CreatureFlagInWater)) {
                creature->m_entityData.setToggles((1 << CreatureToggleGliding), false);
            } else if (!(state & (1 << CreatureFlagOnGround))) {
                if ((state & (1 << CreatureFlagAtWall)) && motion.squaredLength() > 64.0f &&
                    -4.0f > creature->m_wallNormal.dot(motion)) {
                    creature->m_entityData.stunTime = creature->maxStunTime();
                    creature->m_entityData.setToggles((1 << CreatureToggleGliding), false);
                    ServerUpdates::SoundPacket sound;
                    sound.position = creature->m_entityData.position;
                    sound.pitch = 1.0f;
                    sound.sound = SoundSwordHit03;
                    outgoing->sounds.push_back(sound);
                }
                if (creature->m_entityData.binaryToggles.fastMovement && 0.0f > fall)
                    fall += seconds * 30.0f;
                motion += seconds * wind(creature->m_entityData.position, motion);
                if(islandAir.lift>0.f) {
                    fall=(std::max)(fall,(std::min)(islandAir.ceiling,fall+seconds*islandAir.lift));
                    const auto &steer=creature->m_entityData.acceleration;
                    if(islandAir.steady && steer[0]*steer[0]+steer[1]*steer[1]<.01f) {
                        motion[0]+=seconds*std::clamp(1.7f*islandAir.toCenterX-2.9f*motion[0],-14.f,14.f);
                        motion[1]+=seconds*std::clamp(1.7f*islandAir.toCenterY-2.9f*motion[1],-14.f,14.f);
                    }
                }
                // 2.2.39: ridge lift at cliff faces and island rims, sun thermals over open plains (AirWays.h).
                airways::glide(*this,*creature,motion,seconds);
                // 2.2.39: the air a passing Moonwake whale drags behind it carries a glider along (WollayLegends.h).
                if(m_hasMarketWard) {
                    const float wake=legends::whaleWake(*this,*creature);
                    if(wake>0.f) {
                        fall=(std::max)(fall,(std::min)(7.5f,fall+seconds*wake));
                        creature->m_fallStartHeight=float(creature->m_entityData.position[2]);
                    }
                }
            } else if (fabsf(roll) > 40.0f) {
                creature->m_entityData.stunTime = creature->maxStunTime();
                creature->m_entityData.setToggles((1 << CreatureToggleGliding), false);
                ServerUpdates::SoundPacket sound;
                sound.position = creature->m_entityData.position;
                sound.pitch = 1.0f;
                sound.sound = SoundSwordHit03;
                outgoing->sounds.push_back(sound);
            }
        }
        if (creature->m_entityData.stunTime > 0) {
            creature->m_entityData.setToggles((1 << CreatureToggleGliding), false);
            creature->m_entityData.setToggles((1 << CreatureToggleClimbing), false);
            creature->m_entityData.charge = 0.0f;
        }
        if (creature->m_entityData.currentAbility != AbilityNone &&
            creature->m_entityData.timeSinceAbility < creature->attackDuration()) {
            creature->m_entityData.setToggles((1 << CreatureToggleGliding), false);
            creature->m_entityData.setToggles((1 << CreatureToggleClimbing), false);
        }
        // 2.2.39: the local traveler on a rope ladder, an old lift's platform or a zipline (AirWays.h).
        if (creature == m_localPlayer)
            airways::carry(*this, *creature, motion, milliseconds);
        // 2.2.40: the local traveler seated on a carter's wagon (TravelWays.h).
        if (creature == m_localPlayer)
            travelways::carry(*this, *creature, motion, milliseconds);
        plasma::Vector<3, float> &retreat = creature->m_entityData.retreat;
        if(swinging)hook_swing::rope.constrain(plasma::Vector<3,float>(creature->m_journey.visibleHook-creature->sightPosition()),
                                                motion,seconds,hook_swing::winding);
        step = seconds * (motion + retreat);
        if(creature==m_localPlayer)attack_motion::advanceCharge(*creature,milliseconds,step);
        // Patch 766 (StreamPush.h): in a river the water's own flow is added past the swim cap and drag.
        if (creature->m_entityData.flags & (1 << CreatureFlagInWater)) {
            const auto drift = stream_push::carry(*this, *creature);
            step[0] += seconds * drift[0];
            step[1] += seconds * drift[1];
        }

        // A bolted lintel and a pegged tent cannot be shoved across their foundation.
        // Once revealed, their usual combat movement and collision immediately return.
        const int disguise=creature->m_entityData.questZone[2];
        const bool rootedMimic=ecology::mimic(ecology::role(disguise)) && ecology::state(disguise)!=ecology::Revealed;
        // Creatures push each other apart (a player only enemies and objects), the smaller one the more.
        if (!rootedMimic && !ghost(*creature) && creature->m_entityData.hostilityType != HostilityAttackableObject &&
            creature->m_entityData.currentAbility != AbilitySit &&
            creature->m_entityData.currentAbility != AbilitySleep) {
            // (Patch 731: six blocks of room for what either body moved since the places were gathered.)
            const float pushX = float(creature->m_entityData.position[0]), pushY = float(creature->m_entityData.position[1]);
            const float pushReach = (std::max)(width, size[1]) * .5f + 6.f;
            for (const PushBody &body : pushBodies) {
                if (std::fabs(body.x - pushX) > body.reach + pushReach || std::fabs(body.y - pushY) > body.reach + pushReach)
                    continue;
                const auto other = m_creatures.find(body.id);
                if (other == m_creatures.end())
                    continue;
                Creature *obstacle = other->second;
                if (!obstacle || obstacle == creature)
                    continue;
                if (creature->m_entityData.hostilityType == HostilityPlayer &&
                    obstacle->m_entityData.hostilityType != HostilityEnemy &&
                    obstacle->m_entityData.hostilityType != HostilityAttackableObject)
                    continue;
                if (0.0f >= obstacle->m_entityData.hp)
                    continue;
                plasma::Vector<3, float> extent = obstacle->m_entityData.appearance.size;
                if (obstacle->m_entityData.hostilityType != HostilityAttackableObject)
                    extent += plasma::Vector<3, float>(plasma::Vector<3, int>(1, 1, 0));
                plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
                plasma::Vector<3, Fixed> &theirs = obstacle->m_entityData.position;
                // Half-open boxes, as for the zone objects.
                if (!(position[0] + width * 0.5f >= theirs[0] - extent[0] * 0.5f) ||
                    !(position[0] - width * 0.5f < theirs[0] + extent[0] * 0.5f) ||
                    !(position[1] + size[1] * 0.5f >= theirs[1] - extent[1] * 0.5f) ||
                    !(position[1] - size[1] * 0.5f < theirs[1] + extent[1] * 0.5f) ||
                    !(position[2] + size[2] * 0.5f >= theirs[2] - extent[2] * 0.5f) ||
                    !(position[2] - size[2] * 0.5f < theirs[2] + extent[2] * 0.5f))
                    continue;
                plasma::Vector<3, float> away(position - theirs);
                away[2] = 0.0f;
                if (!(away.squaredLength() > 0.0f))
                    continue;
                // Patch 753 (BodyFit.h): a big body holds a smaller one off with a round footprint fitted to what
                // is drawn, and the push takes it back out to that footprint and no further.
                if (const float round = body_fit::footprint(*obstacle, width)) {
                    const float depth = round + (std::max)(width, size[1]) * 0.5f - away.length();
                    if (!(depth > 0.0f))
                        continue;
                    away.normalize();
                    step += body_fit::pushOut(depth, seconds, obstacle->m_entityData.appearance.size[0], width,
                                              creature->m_entityData.stunTime > 0) * away;
                    continue;
                }
                away.normalize();
                if (creature->m_entityData.stunTime > 0)
                    away *= 0.1f;
                step += seconds * 5.0f * obstacle->m_entityData.appearance.size[0] / width * away;
            }
        }
        NOVA_SPAN_END(CreatureMove);
        NOVA_SPAN(CreatureCollide);
        // The step is taken in parts of at most a block.
        int parts = (int)(step.length() + 1.0f);
        step *= 1.0f / (float)parts;
        plasma::Vector<3, Fixed> start = creature->m_entityData.position;
        bool landed = false;
        bool hitWall = false;
        bool onShip = false;
        // The quest fortress wraith follows an authoritative, wall-passing flight path.
        const bool questWraith = creature->m_entityData.questZone[2] == 0x51540106;
        // A tagged school's behaviour already advances its swept, submerged hull
        // (or its open-air hull in a thermal). Land gravity and unstick must not
        // independently advance it again or lift it onto a quay.
        const bool school=angling::schoolKind(creature->m_entityData.questZone[2])>=0;
        if (questWraith || school || guidedBird) parts = 0;
        if (!questWraith && !school && !guidedBird && (!m_client || creature == m_localPlayer) &&
            creature->m_entityData.hostilityType != HostilityAttackableObject)
            resolveCollisions(creature);
        // Each part moves along the axes in turn against the blocks, the zone objects and the airships.
        plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
        const auto *roadInn=creature->m_entityData.hostilityType==HostilityPlayer?
            wollay::nearWagon(*this,position):nullptr;
        static thread_local std::vector<fixtures::Box> nearbySolids;
        const bool checkPlayer=creature==m_localPlayer;
        if(checkPlayer && parts>0) {
            fixtures::collect(*this,position,10+parts,nearbySolids);
            for(const auto &body:pushBodies) {
                if(std::abs(body.x-float(position[0]))>12+parts || std::abs(body.y-float(position[1]))>12+parts)continue;
                auto *other=creatureByID(body.id);
                if(!other)continue;
                const auto &e=other->m_entityData;
                const int tag=e.questZone[2];
                if(!wollay::groveScenery(tag))continue;
                if(tag==wollay::runePortalNode) {
                    // The arch is a single carved model. Keep its middle open
                    // only after the ritual and never push the traveler back.
                    const auto center=e.origin+fixtures::Point{0,1,0};
                    for(float offset:{-4.65f,4.65f})
                        nearbySolids.push_back({center+fixtures::Point{offset,0,0},{1.5f,1.5f,8.6f}});
                    nearbySolids.push_back({center+fixtures::Point{0,0,8.6f},{11.4f,1.5f,1.f}});
                    if(!(e.appearance.appearanceFlags&wollay::runePortalLit))
                        nearbySolids.push_back({center,{8.f,.35f,8.6f}});
                } else {
                    const bool thorn=tag==wollay::runePortalNode-3;
                    nearbySolids.push_back({e.origin,thorn?fixtures::Size{1.5f,1.3f,3.8f}:fixtures::Size{1.28f,.9f,2.f}});
                }
            }
        }
        for (int part = 0; part < parts; part++) {
            Fixed shipBase(0);
            for (int axis = 0; axis < 3; axis++) {
                float &move = step[axis];
                Fixed &coordinate = position[axis];
                coordinate += Fixed(move);
                bool colliding = false;
                bool respond = false;
                plasma::Vector<3, int> low = toBlock(position - plasma::Vector<3, Fixed>(0.5f * size));
                plasma::Vector<3, int> high = toBlock(position + plasma::Vector<3, Fixed>(0.5f * size));
                // Patch 732 (WindowPane.h): a lattice window stops a body coming into its cell (one that already
                // held the cell before this move is let out).
                int paneLow, paneHigh;
                {
                    auto before = position;
                    before[axis] -= Fixed(move);
                    paneLow = toBlock(before - plasma::Vector<3, Fixed>(0.5f * size))[axis];
                    paneHigh = toBlock(before + plasma::Vector<3, Fixed>(0.5f * size))[axis];
                }
                // A swimmer (AppearanceFlagFish) collides with all but water.
                for (int x = low[0]; x <= high[0] && !colliding; x++) {
                    for (int y = low[1]; y <= high[1] && !colliding; y++) {
                        for (int z = low[2]; z <= high[2]; z++) {
                            if (getBlock(x, y, z, 0).isSolid() ||
                                (move != 0.f && window_panes::pane(getBlock(x, y, z, 0)) &&
                                 window_panes::entering(axis == 0 ? x : axis == 1 ? y : z, paneLow, paneHigh)) ||
                                ((creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagFish)) &&
                                 getBlock(x, y, z, 0).blockType() != BlockWater))
                                colliding = true;
                        }
                    }
                }
                if(!colliding && roadInn && move!=0.f) {
                    auto before=position;before[axis]-=Fixed(move);
                    if(wollay::wagonBodyBlocks(*roadInn,before,position,size)) {
                        if(axis==2 && move<0.f)landed=true;
                        hitWall=true;canStepUp=false;colliding=true;respond=true;
                    }
                }
                if (colliding && (axis != 2 || landed))
                    respond = true;
                if(!respond && checkPlayer) {
                    for(const auto &box:nearbySolids)if(fixtures::enters(box,position,size,axis,move)) {
                        if(axis==2 && move<0.f)landed=true;
                        hitWall=true;
                        canStepUp=false;
                        respond=true;
                        break;
                    }
                    if(colliding)respond=true;
                }
                if (!respond && !checkPlayer) {
                    // The objects of the 3 x 3 column cells: open doors and windows, traps, levers and the objects it
                    // is leaving let it pass, as does moving away from one.
                    int cellX = (int)position[0] / BlocksPerObjectCell;
                    int cellY = (int)position[1] / BlocksPerObjectCell;
                    for (int x = cellX - 1; x <= cellX + 1 && !respond; x++) {
                        for (int y = cellY - 1; y <= cellY + 1 && !respond; y++) {
                            std::list<Zone::CellRecord> *objects = getCellObjects(x, y, 0);
                            if (objects) {
                                for (std::list<Zone::CellRecord>::iterator it2 = objects->begin();
                                     it2 != objects->end(); it2++) {
                                    Zone::CellRecord &cell = *it2;
                                    int type = cell.object->type;
                                    if (m_vigil && type!=StaticObjectGate && vigil::fixture(cell.object->unused38))
                                        continue;
                                    if (type == StaticObjectSpikeTrap || type == StaticObjectFireTrap ||
                                        type == StaticObjectLever)
                                        continue;
                                    if (creature->m_overlappedObjects.find(cell.object) !=
                                        creature->m_overlappedObjects.end())
                                        continue;
                                    type = cell.object->type;
                                    // These pass while inactive.
                                    if ((type == StaticObjectDoor || type == StaticObjectStompTrap ||
                                         type == StaticObjectBigDoor || type == StaticObjectWindow ||
                                         type == StaticObjectGate) &&
                                        !cell.object->active)
                                        continue;
                                    plasma::Vector<3, float> extent = static_fit::fitted(*cell.object);
                                    if (cell.object->rotation % 2 != 0)
                                        std::swap(extent[0], extent[1]);
                                    if ((coordinate - cell.object->position[axis]) * move >= 0.0f)
                                        continue;
                                    // Overlap of half-open boxes: the far sides are compared strictly.
                                    plasma::Vector<3, Fixed> &place = cell.object->position;
                                    if (!(position[0] + width * 0.5f >= place[0] - extent[0] * 0.5f) ||
                                        !(position[0] - width * 0.5f < place[0] + extent[0] * 0.5f) ||
                                        !(position[1] + size[1] * 0.5f >= place[1] - extent[1] * 0.5f) ||
                                        !(position[1] - size[1] * 0.5f < place[1] + extent[1] * 0.5f) ||
                                        !(position[2] + size[2] * 0.5f >= place[2]) ||
                                        !(position[2] - size[2] * 0.5f < place[2] + extent[2]))
                                        continue;
                                    if (axis == 2 && 0.0f > fall)
                                        landed = true;
                                    hitWall = true;
                                    canStepUp = false;
                                    respond = true;
                                    break;
                                }
                            }
                            if (colliding)
                                respond = true;
                        }
                    }
                }
                if (!respond) {
                    // The airships within 64 blocks: their model's voxels (turned and placed like the ship) are solid;
                    // touching one makes the creature a rider.
                    for (std::map<long long, Zone::Airship *>::iterator it2 = m_airships.begin();
                         it2 != m_airships.end(); it2++) {
                        Zone::Airship *&ship = it2->second;
                        if (!ship || plasma::Vector<3, float>(position - ship->currentPosition).squaredLength() > 4096.0f)
                            continue;
                        Sprite *model = m_spriteManager.sprite(omen::shipSprite(ship->unused08));
                        if (!model)
                            continue;
                        plasma::Matrix<float> local;
                        local.identity();
                        local.translate((float)model->sizeX() * 0.5f, (float)model->sizeY() * 0.5f,
                                        (float)model->sizeZ() * 0.5f);
                        local.rotateZ(-ship->currentRotation);
                        local.translate(plasma::Vector<3, float>(position - ship->currentPosition));
                        plasma::Vector<3, int> first = toBlock(
                            plasma::Vector<3, Fixed>(local * plasma::Vector<3, float>(0.0f, 0.0f, 0.0f) - 0.5f * size));
                        plasma::Vector<3, int> last = toBlock(
                            plasma::Vector<3, Fixed>(local * plasma::Vector<3, float>(0.0f, 0.0f, 0.0f) + 0.5f * size));
                        for (int x = first[0]; x <= last[0]; x++) {
                            for (int y = first[1]; y <= last[1]; y++) {
                                for (int z = first[2]; z <= last[2]; z++) {
                                    if (!(model->voxel(x, y, z) != plasma::Vector<3, unsigned char>(0, 0, 0)))
                                        continue;
                                    if (axis == 2)
                                        onShip = true;
                                    colliding = true;
                                    shipBase = ship->currentPosition[2] - (float)model->sizeZ() * 0.5f;
                                    ship->riders.insert(creature->m_id);
                                }
                            }
                        }
                    }
                    if (!colliding)
                        continue;
                }
                if (axis == 2) {
                    // Landing: a thud from 2 blocks per second; the local player falling more than 20 blocks at more
                    // than 5 blocks per second takes half its hp per 20 blocks beyond and is stunned.
                    if (m_localPlayer && -2.0f > fall && audibleStep(*this, creature, m_localPlayer)) {
                        ServerUpdates::SoundPacket sound;
                        sound.sound = SoundStep2;
                        sound.pitch = (float)rand() * 0.2f / float(RAND_MAX) + 1.0f;
                        sound.position = position;
                        sound.volume = 0.5f;
                        outgoing->sounds.push_back(sound);
                    }
                    Fixed &height = position[2];
                    // 2.2.18: Sure-Footed and Featherfall (SkillTreeFx.h): more height before a fall hurts, less hurt.
                    const float spared = (std::max)(0.0f, skill_tree::fx(*creature, skill_tree::FxFallHeight));
                    if (!(creature->m_entityData.flags & (1 << CreatureFlagInWater)) && -5.0f > fall &&
                        (float)(creature->m_fallStartHeight - height) - spared > 20.0f && creature == m_localPlayer) {
                        float damage =
                            (((float)(creature->m_fallStartHeight - height) - spared) / 20.0f - 1.0f) * creature->maxHP() * 0.5f *
                            (1.0f - std::clamp(skill_tree::fx(*creature, skill_tree::FxFallDamage), 0.0f, 0.9f));
                        const float hpBefore = creature->m_entityData.hp;
                        creature->m_entityData.hp -= damage;
                        int stun = creature->m_entityData.stunTime;
                        if (!(stun > creature->maxStunTime()))
                            stun = creature->maxStunTime();
                        creature->m_entityData.stunTime = stun;
                        creature->m_entityData.setToggles((1 << CreatureToggleClimbing), false);
                        ServerUpdates::SoundPacket sound;
                        sound.position = creature->m_entityData.position;
                        sound.pitch = 1.0f;
                        sound.sound = SoundSwordHit03;
                        outgoing->sounds.push_back(sound);
                        if (0.0f > creature->m_entityData.hp)
                            creature->m_entityData.hp = 0.0f;
                        HitPacket hit;
                        hit.targetId = creature->m_id;
                        hit.attackerId = 0;
                        hit.damage = damage;
                        hit.position = creature->m_entityData.position;
                        hit.critical = 0;
                        nova::damageApplied(*this, *creature, hit, hpBefore);
                        outgoing->hits.push_back(hit);
                    }
                    height -= Fixed(move);
                    fall = 0.0f;
                    retreat[2] = 0.0f;
                    creature->m_fallStartHeight = (float)height;
                    continue;
                }
                if (!canStepUp || (creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagFish))) {
                    coordinate -= Fixed(move);
                    continue;
                }
                // A step up: the box one block higher must be free of blocks and airship voxels.
                bool raisedBlocked = false;
                low = toBlock(position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 1.01f)) -
                              plasma::Vector<3, Fixed>(0.5f * size));
                high = toBlock(position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 1.01f)) +
                               plasma::Vector<3, Fixed>(0.5f * size));
                for (int x = low[0]; x <= high[0] && !raisedBlocked; x++) {
                    for (int y = low[1]; y <= high[1] && !raisedBlocked; y++) {
                        for (int z = low[2]; z <= high[2]; z++) {
                            if (getBlock(x, y, z, 0).isSolid() || window_panes::pane(getBlock(x, y, z, 0))) {
                                raisedBlocked = true;
                                break;
                            }
                        }
                    }
                }
                for (std::map<long long, Zone::Airship *>::iterator it2 = m_airships.begin();
                     !raisedBlocked && it2 != m_airships.end(); it2++) {
                    Zone::Airship *&ship = it2->second;
                    if (!ship || plasma::Vector<3, float>(position - ship->currentPosition).squaredLength() > 4096.0f)
                        continue;
                    Sprite *model = m_spriteManager.sprite(omen::shipSprite(ship->unused08));
                    if (!model)
                        continue;
                    plasma::Matrix<float> local;
                    local.identity();
                    local.translate((float)model->sizeX() * 0.5f, (float)model->sizeY() * 0.5f,
                                    (float)model->sizeZ() * 0.5f);
                    local.rotateZ(-ship->currentRotation);
                    local.translate(plasma::Vector<3, float>(position - ship->currentPosition));
                    plasma::Vector<3, int> first = toBlock(
                        plasma::Vector<3, Fixed>(local * plasma::Vector<3, float>(0.0f, 0.0f, 1.01f) - 0.5f * size));
                    plasma::Vector<3, int> last = toBlock(
                        plasma::Vector<3, Fixed>(local * plasma::Vector<3, float>(0.0f, 0.0f, 1.01f) + 0.5f * size));
                    for (int x = first[0]; x <= last[0] && !raisedBlocked; x++) {
                        for (int y = first[1]; y <= last[1] && !raisedBlocked; y++) {
                            for (int z = first[2]; z <= last[2]; z++) {
                                if (model->voxel(x, y, z) != plasma::Vector<3, unsigned char>(0, 0, 0)) {
                                    ship->riders.insert(creature->m_id);
                                    raisedBlocked = true;
                                    break;
                                }
                            }
                        }
                    }
                }
                if (raisedBlocked) {
                    coordinate -= Fixed(move);
                    continue;
                }
                // Up onto the next block, drawn smoothly (m_stepOffset).
                Fixed &height = position[2];
                height -= shipBase;
                Fixed before = height;
                float half = size[2] * 0.5f;
                height = Fixed(toBlock(before - half)) + half + 1.01;
                creature->m_stepOffset = (float)(height - (before - creature->m_stepOffset));
                height += shipBase;
            }
        }
        NOVA_SPAN_END(CreatureCollide);
        NOVA_SPAN(CreatureAfter);
        // The new state flags.
        unsigned int before = creature->m_entityData.flags;
        bool wasInWater = (before >> CreatureFlagInWater) & 1;
        bool wasOnGround = before & (1 << CreatureFlagOnGround);
        bool wasAtWall = (before >> CreatureFlagAtWall) & 1;
        plasma::Vector<3, float> wallBefore = creature->m_wallNormal;
        // Locally simulated contact flags are rebuilt each tick. A remote rider's
        // bench belongs to the owning client, including during a roadside halt.
        creature->m_entityData.flags = creature!=m_localPlayer && travelways::wagonSeated(*creature)
            ? travelways::WagonPassenger : 0u;
        creature->m_pathSearchTime += milliseconds;
        // Stuck (CreatureFlagMovementBlocked): pushing and moving fast but going nowhere.
        if (creature->m_entityData.stunTime <= 0 &&
            plasma::Vector<2, float>(motion[0], motion[1]).squaredLength() > 16.0f &&
            creature->m_entityData.acceleration.squaredLength() > 16.0f &&
            step.squaredLength() * 0.01f > plasma::Vector<3, float>(start - position).squaredLength())
            creature->m_entityData.flags |= (1 << CreatureFlagMovementBlocked);
        if (hitWall)
            creature->m_entityData.flags |= (1 << CreatureFlagHitObject);
        plasma::Vector<3, int> low = toBlock(position - plasma::Vector<3, Fixed>(0.5f * size));
        plasma::Vector<3, int> high = toBlock(position + plasma::Vector<3, Fixed>(0.5f * size));
        // CreatureFlagPartlyAboveWater: not all of the box is in water.
        for (int x = low[0]; x <= high[0] && !(creature->m_entityData.flags & (1 << CreatureFlagPartlyAboveWater));
             x++) {
            for (int y = low[1]; y <= high[1] && !(creature->m_entityData.flags & (1 << CreatureFlagPartlyAboveWater));
                 y++) {
                for (int z = low[2]; z <= high[2]; z++) {
                    if (getBlock(x, y, z, 0).blockType() != BlockWater) {
                        creature->m_entityData.flags |= (1 << CreatureFlagPartlyAboveWater);
                        break;
                    }
                }
            }
        }
        // In water the creature floats up by how deep it is (ability 107 more so).
        if(creature==m_localPlayer && m_livingGeography && !onShip && fall<=.1f &&
           creature->m_entityData.currentAbility!=AbilitySailBoat) {
            auto deck=glade::passage(*this,int(position[0]),int(position[1]));
            if(deck.site!=glade::Wild) {
                auto prev=deck;
                prev.move(m_time-NormalWorldClockRate*std::clamp(milliseconds,0,120));
                const float foot=float(position[2]-Fixed(deck.floor))-.5f*size[2];
                const float before=float(start[2]-Fixed(deck.floor))-.5f*size[2];
                if(before>=prev.h-.16f && foot<=deck.h+.16f && foot>=deck.h-2.f &&
                   std::abs(float(position[0]-Fixed(deck.x))-prev.u-.5f)<deck.halfX+.08f &&
                   std::abs(float(position[1]-Fixed(deck.y))-prev.v-.5f)<deck.halfY+.08f) {
                    auto ride=position;
                    ride[0]+=Fixed(deck.u-prev.u);ride[1]+=Fixed(deck.v-prev.v);
                    ride[2]=Fixed(deck.floor)+Fixed(deck.h+.5f*size[2]+.01f);
                    bool clear=true;
                    for(int x=int(ride[0]-.48f*width);clear && x<=int(ride[0]+.48f*width);++x)
                    for(int y=int(ride[1]-.48f*size[1]);clear && y<=int(ride[1]+.48f*size[1]);++y)
                    for(int z=int(ride[2]-.5f*size[2]);z<=int(ride[2]+.5f*size[2]);++z)
                        if(getBlock(x,y,z,nullptr).isSolid()){clear=false;break;}
                    if(clear){
                        position=ride;fall=0;onShip=true;
                        creature->m_entityData.flags|=1<<CreatureFlagOnGround;
                        creature->m_fallStartHeight=float(position[2]);
                    }
                }
            }
        }
        bool wet = false;
        if (creature->m_entityData.hostilityType != HostilityAttackableObject) {
            int surface = low[2];
            for (int x = low[0]; x <= high[0]; x++) {
                for (int y = low[1]; y <= high[1]; y++) {
                    for (int z = low[2]; z <= high[2]; z++) {
                        if (getBlock(x, y, z, 0).blockType() == BlockWater) {
                            if (z + 1 > surface)
                                surface = z + 1;
                            wet = true;
                            creature->m_entityData.flags |= (1 << CreatureFlagInWater);
                        }
                    }
                }
            }
            if (creature->m_entityData.flags & (1 << CreatureFlagInWater)) {
                float depth = (float)(Fixed(surface) - position[2]) / (size[2] * 0.5f);
                float lift = 0.0f;
                if (depth > 0.0f) {
                    if (1.0f > depth)
                        lift = depth + 1.0f;
                    else
                        lift = 1.0f;
                    if (creature->m_entityData.currentAbility == AbilitySailBoat)
                        lift = depth + 1.0f;
                }
                const auto &swimmer=creature->m_entityData;
                // (Patch 766: the river's push moved to the step, StreamPush.h; this one settled at 0.6
                // blocks a second against the water's drag and was hardly felt.)
                if(legacy::witness(swimmer.questZone[2]) && (swimmer.questZone[1]&legacy::FloatingMarker)) {
                    // At full immersion Alpha's passive buoyancy only cancels gravity.
                    // A living witness actively treads beside its anchored journal.
                    // The journal and its witness share a replicated anchor above the saved waterline.
                    const float below=float(swimmer.origin[2]-position[2])-legacy::FloatingJournalHeight-.10f*size[2];
                    const float weight=lightFall?.1f:1.f;
                    lift=std::clamp(weight+.48f*below-.16f*fall,0.f,weight+.80f);
                }
                fall += seconds * 30.0f * lift;
            }
        }
        // Friction: slower while pushing.
        float friction = 0.005f;
        if (creature->m_entityData.acceleration.squaredLength() > 0.0f)
            friction = 0.0025f;
        // On the ground: a solid block 0.2 below the feet (block type 3 there counts as wet).
        if (!(creature->m_entityData.flags & (1 << CreatureFlagInWater))) {
            int footZ = toBlock(position[2] - size[2] * 0.5f - 0.2f);
            for (int x = low[0]; x <= high[0] && !(creature->m_entityData.flags & (1 << CreatureFlagOnGround)); x++) {
                for (int y = low[1]; y <= high[1]; y++) {
                    if (getBlock(x, y, footZ, 0).isSolid())
                        creature->m_entityData.flags |= (1 << CreatureFlagOnGround);
                    if (getBlock(x, y, footZ, 0).blockType() == BlockWet)
                        wet = true;
                }
            }
        }
        if(creature==m_localPlayer && creature->m_entityData.currentAbility==AbilityRidePet &&
           creature->m_entityData.acceleration.squaredLength()>0.f) {
            const float cost=mount_travel::strideCost(start,position,seconds,speed,
                skill_tree::fx(*creature,skill_tree::FxRideStamina));
            creature->m_ridingStamina=(std::max)(0.f,creature->m_ridingStamina-cost);
            if(creature->m_ridingStamina<=0.f)creature->m_entityData.currentAbility=AbilityNone;
        }
        if(creature->m_entityData.hostilityType==HostilityPet) {
            if(auto *owner=creatureByID(creature->m_entityData.ownerId))
                mount_travel::recover(*this,*owner,*creature,wet,milliseconds,outgoing);
        }
        // Walking off a ledge of at most a block keeps the creature on the ground, drawn smoothly down.
        if (!school && !guidedBird && wasOnGround && canStepUp && plasma::Vector<2, float>(step[0], step[1]).squaredLength() > 0.0f &&
            !(creature->m_entityData.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater))) &&
            0.0f >= step[2]) {
            Fixed &height = position[2];
            float &tall = size[2];
            int below = toBlock(height - tall * 0.5f - 1.2f);
            for (int x = low[0]; x <= high[0] && !(creature->m_entityData.flags & (1 << CreatureFlagOnGround)); x++) {
                for (int y = low[1]; y <= high[1]; y++) {
                    if (!getBlock(x, y, below, 0).isSolid())
                        continue;
                    creature->m_entityData.flags |= (1 << CreatureFlagOnGround);
                    Fixed drawn = height - creature->m_stepOffset;
                    height = Fixed(below) + 1.01f + tall * 0.5f;
                    creature->m_stepOffset = (float)(height - drawn);
                    break;
                }
            }
        }
        if (landed || onShip || (islandBird && flightBody.questZone[2]==rookery::Perched))
            creature->m_entityData.flags |= (1 << CreatureFlagOnGround);
        // Swimming (ability 107) brakes slowly; the ground brakes, except charges, dives and the first
        // part of some attacks.
        if (creature->m_entityData.currentAbility == AbilitySailBoat &&
            (creature->m_entityData.flags & (1 << CreatureFlagInWater))) {
            // Releasing the helm leaves a slow current over genuinely deep water.
            // The owner applies the current. Other peers retain the reported speed
            // through their normal extrapolation and friction between snapshots.
            if(looseHelm && creature==m_localPlayer && !travelways::riverRun().river) { // a river's own current rules there
                float dx=.72f,dy=.31f;
                blend(motion[0],dx,milliseconds,.001f); blend(motion[1],dy,milliseconds,.001f);
            }
            // 2.2.40: on a river the current carries the hull downstream; rapids kick and can roll it (TravelWays.h).
            if(creature==m_localPlayer && m_hasMarketWard)
                travelways::riverBoat(*this,*creature,motion,milliseconds);
            if(creature==m_localPlayer && !anchored && glade::has(*creature,glade::Rudder)){
                const float x=sail.acceleration[0],y=sail.acceleration[1];
                const float mag=std::hypot(x,y),v=std::hypot(motion[0],motion[1]);
                if(mag>.1f && v>.25f){
                    float angle=std::atan2(motion[1],motion[0]);
                    const float maxTurn=.0024f*milliseconds;
                    angle+=std::clamp(std::atan2(motion[0]*y-motion[1]*x,motion[0]*x+motion[1]*y),
                                      -maxTurn,maxTurn);
                    motion[0]=v*std::cos(angle);motion[1]=v*std::sin(angle);
                }
            }
            float drag = friction * 0.1f;
            float zero = 0.0f;
            blend(motion[0], zero, milliseconds, drag);
            float none = 0.0f;
            blend(motion[1], none, milliseconds, drag);
            float still = 0.0f;
            blend(fall, still, milliseconds, friction);
        }
        int brakingAbility = creature->m_entityData.currentAbility;
        if ((creature->m_entityData.flags & (1 << CreatureFlagOnGround)) && brakingAbility != AbilityIntercept &&
            !(brakingAbility == AbilitySmash && time <= creature->anticipationTime() + creature->strikeTime()) &&
            !((brakingAbility == AbilityRightStab || brakingAbility == AbilityLeftStab ||
               brakingAbility == AbilityKick || brakingAbility == AbilityRightDaggerPierce ||
               brakingAbility == AbilityLeftDaggerPierce || brakingAbility == AbilityAmbush ||
               brakingAbility == AbilityBlockJab) &&
              time < creature->anticipationTime()))
            blend(motion, plasma::Vector<3, float>(0.0f, 0.0f, 0.0f), milliseconds, friction);
        if ((creature->m_entityData.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater))) ||
            creature->m_entityData.binaryToggles.gliding || !creature->m_path.empty())
            blend(retreat, plasma::Vector<3, float>(0.0f, 0.0f, 0.0f), milliseconds, friction);

        // Walls: a solid block just beside the box on each side (0.2 blocks out for players), else at the
        // corners away from the facing.
        plasma::Matrix<float> facing;
        facing.identity();
        facing.rotateZ(turn);
        plasma::Vector<3, float> forward = facing.transformDirection(plasma::Vector<3, float>(0.0f, 1.0f, 0.0f));
        creature->m_wallNormal = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        bool player = creature->m_entityData.hostilityType == HostilityPlayer;
        Fixed &px = position[0];
        Fixed &py = position[1];
        float halfX = width * 0.5f;
        float halfY = size[1] * 0.5f;
        int minusX = player ? (int)(px - halfX - 0.2f) : (int)(px - (int)(halfX + 0.5f) - 0.5f - 0.05f);
        int plusX = player ? (int)(px + halfX + 0.2f) : (int)(px + (int)(halfX + 0.5f) + 0.5f + 0.05f);
        int minusY = player ? (int)(py - halfY - 0.2f) : (int)(py - (int)(halfY + 0.5f) - 0.5f - 0.05f);
        int plusY = player ? (int)(py + halfY + 0.2f) : (int)(py + (int)(halfY + 0.5f) + 0.5f + 0.05f);
        // Each side is tested on its own : a creature in a corner touches two walls and gets both normals.
        bool wallMinusY = false;
        for (int x = low[0]; x <= high[0] && !wallMinusY; x++) {
            for (int z = low[2]; z <= high[2]; z++) {
                if (getBlock(x, minusY, z, 0).isSolid()) {
                    creature->m_entityData.flags |= (1 << CreatureFlagAtWall);
                    creature->m_wallNormal[1] = 1.0f;
                    wallMinusY = true;
                    break;
                }
            }
        }
        bool wallPlusY = false;
        for (int x = low[0]; x <= high[0] && !wallPlusY; x++) {
            for (int z = low[2]; z <= high[2]; z++) {
                if (getBlock(x, plusY, z, 0).isSolid()) {
                    creature->m_entityData.flags |= (1 << CreatureFlagAtWall);
                    creature->m_wallNormal[1] = -1.0f;
                    wallPlusY = true;
                    break;
                }
            }
        }
        bool wallMinusX = false;
        for (int y = low[1]; y <= high[1] && !wallMinusX; y++) {
            for (int z = low[2]; z <= high[2]; z++) {
                if (getBlock(minusX, y, z, 0).isSolid()) {
                    creature->m_entityData.flags |= (1 << CreatureFlagAtWall);
                    creature->m_wallNormal[0] = 1.0f;
                    wallMinusX = true;
                    break;
                }
            }
        }
        bool wallPlusX = false;
        for (int y = low[1]; y <= high[1] && !wallPlusX; y++) {
            for (int z = low[2]; z <= high[2]; z++) {
                if (getBlock(plusX, y, z, 0).isSolid()) {
                    creature->m_entityData.flags |= (1 << CreatureFlagAtWall);
                    creature->m_wallNormal[0] = -1.0f;
                    wallPlusX = true;
                    break;
                }
            }
        }
        if (!(creature->m_entityData.flags & (1 << CreatureFlagAtWall)) &&
            0.1f >= forward.dot(plasma::Vector<3, float>(0.7f, 0.7f, 0.0f))) {
            for (int z = low[2]; z <= high[2]; z++) {
                if (getBlock(minusX, minusY, z, 0).isSolid()) {
                    creature->m_entityData.flags |= (1 << CreatureFlagAtWall);
                    creature->m_wallNormal[0] = 1.0f;
                    creature->m_wallNormal[1] = 1.0f;
                    break;
                }
            }
        }
        if (!(creature->m_entityData.flags & (1 << CreatureFlagAtWall)) &&
            0.1f >= forward.dot(plasma::Vector<3, float>(-0.7f, 0.7f, 0.0f))) {
            for (int z = low[2]; z <= high[2]; z++) {
                if (getBlock(plusX, minusY, z, 0).isSolid()) {
                    creature->m_entityData.flags |= (1 << CreatureFlagAtWall);
                    creature->m_wallNormal[0] = -1.0f;
                    creature->m_wallNormal[1] = 1.0f;
                    break;
                }
            }
        }
        if (!(creature->m_entityData.flags & (1 << CreatureFlagAtWall)) &&
            0.1f >= forward.dot(plasma::Vector<3, float>(0.7f, -0.7f, 0.0f))) {
            for (int z = low[2]; z <= high[2]; z++) {
                if (getBlock(minusX, plusY, z, 0).isSolid()) {
                    creature->m_entityData.flags |= (1 << CreatureFlagAtWall);
                    creature->m_wallNormal[0] = 1.0f;
                    creature->m_wallNormal[1] = -1.0f;
                    break;
                }
            }
        }
        if (!(creature->m_entityData.flags & (1 << CreatureFlagAtWall)) &&
            0.1f >= forward.dot(plasma::Vector<3, float>(-0.7f, -0.7f, 0.0f))) {
            for (int z = low[2]; z <= high[2]; z++) {
                if (getBlock(plusX, plusY, z, 0).isSolid()) {
                    creature->m_entityData.flags |= (1 << CreatureFlagAtWall);
                    creature->m_wallNormal[0] = -1.0f;
                    creature->m_wallNormal[1] = -1.0f;
                    break;
                }
            }
        }
        // 2.2.39: a rider keeps the climbing pose on a ladder or a line; a lift's platform is ground.
        if (creature == m_localPlayer)
            airways::settle(*this, *creature);
        if (creature == m_localPlayer)
            travelways::settle(*this, *creature); // 2.2.40: on the wagon's bench
        // In water (not swimming with ability 107) the creature slows and, unless it is an object or
        // AppearanceFlagQuadruped holds it, tilts forward; diving in fast splashes.
        float &pitch = creature->m_entityData.rotation[0];
        if ((creature->m_entityData.flags & (1 << CreatureFlagInWater)) &&
            creature->m_entityData.currentAbility != AbilitySailBoat) {
            blend(motion, plasma::Vector<3, float>(0.0f, 0.0f, 0.0f), milliseconds, 0.005f);
            if (creature->m_entityData.hostilityType != HostilityAttackableObject &&
                !(creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagQuadruped))) {
                // 2.2.8: hulking bodies (golems, trolls, giants, ogres; 2+ blocks wide) wade upright.
                // Their heads sit in a socket in the chest; tilted 60 degrees with the head kept
                // level, the head stood out of the body at an angle (the Foundry Warden).
                float tilt = creature->m_entityData.appearance.size[0] >= 2.0f ? 0.0f : -60.0f;
                blend(pitch, tilt, milliseconds, 0.01f);
            }
            if (!wasInWater && -3.0f > fall) {
                ServerUpdates::ParticlePacket splash;
                splash.position = position;
                // Water-entry splash RGBA palette.
                splash.size = 0.4f;
                splash.color = plasma::Vector<4, float>(0.2f, 0.7f, 1.0f, 1.0f);
                splash.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 10.0f);
                splash.count = WaterSplashParticleCount;
                outgoing->particles.push_back(splash);
                ServerUpdates::SoundPacket sound;
                sound.sound = SoundWaterSplash01;
                sound.pitch = (float)rand() / float(RAND_MAX) + 0.9f;
                sound.position = position;
                sound.volume = 1.0f;
                outgoing->sounds.push_back(sound);
            }
        } else {
            float level = 0.0f;
            blend(pitch, level, milliseconds, 0.01f);
        }
        // The local player climbing over the top of a wall it faces is pushed onto it.
        if (creature == m_localPlayer && 0.0f >= forward.dot(wallBefore) && toggles.climbing && !toggles.gliding &&
            wasAtWall && !(creature->m_entityData.flags & (1 << CreatureFlagAtWall)) &&
            plasma::Vector<2, float>(creature->m_entityData.acceleration[0], creature->m_entityData.acceleration[1])
                    .squaredLength() > 0.0f)
            motion = -5.0f * wallBefore;
        // Race 101 rears up during the first second of ability 51.
        if (creature->m_entityData.race == RaceDragon && !(m_vigil && vigil::foe(creature->m_entityData.questZone[2]))) {
            if(!m_client && outgoing && creature->m_entityData.hp>0 &&
               ridge_dragon::crosses(m_time,creature->m_id,unsigned(milliseconds),3440,860)) {
                const auto &dragon=creature->m_entityData;
                const auto flight=ridge_dragon::pose(*this,*creature,dragon.position,dragon.rotation[2],dragon.attackRotation);
                if(flight.air>.42f) {
                    ServerUpdates::SoundPacket stroke;
                    stroke.position=plasma::Vector<3,float>(flight.world(flight.body(0,1.1f,.64f)));
                    stroke.sound=legends::DragonDownstroke;stroke.volume=.29f*flight.air;
                    stroke.pitch=(std::clamp)(1.14f-.27f*flight.scale,.63f,1.1f);
                    outgoing->sounds.push_back(stroke);
                }
            }
            float rear = creature->m_entityData.currentAbility == AbilityForwardRoll && time < 1000 ? 60.0f : 0.0f;
            blend(pitch, rear, milliseconds, 0.01f);
        }
        // Riding a living pet: on top of it, leaning forward, moving with its walk cycle.
        long long &petId = creature->m_petId;
        Creature *mount = creatureByID(petId);
        bool riding = false;
        if (mount) {
            if (0.0f >= mount->m_entityData.hp) {
                petId = 0;
            } else if (creature->m_entityData.hostilityType != HostilityPet) {
                creature->m_entityData.position =
                    mount->m_entityData.position +
                    plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, 1.5f - mount->m_stepOffset));
                motion = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                creature->m_entityData.rotation =
                    mount->m_entityData.rotation + plasma::Vector<3, float>(20.0f, 0.0f, 0.0f);
                creature->m_entityData.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                creature->m_walkAmplitude = mount->m_walkAmplitude * 0.5f;
                creature->m_walkPhase = mount->m_walkPhase;
                riding = true;
            }
        }
#ifndef CUBE_SERVER
        if ((flightBody.race==RaceCrow || islandBird) && flightBody.hp>0.f) {
            auto &bird = creature->m_entityData;
            auto &pose = creature->m_animationState.m_crowFlight;
            const bool onGround = (bird.flags & (1 << CreatureFlagOnGround)) != 0;
            pose.untilFloorSample -= elapsed;
            if (pose.untilFloorSample <= 0) {
                pose.untilFloorSample = 80 + int(unsigned(creature->m_id) % 19);
                const float foot = float(bird.position[2]) - bird.appearance.size[2] * .5f;
                const int top = int(std::floor(foot + .10f));
                const int bx = toBlock(bird.position[0]), by = toBlock(bird.position[1]);
                const Field *ground = getField(bx, by);
                pose.floorDistance = ground ? 5.f : (onGround ? 0.f : 5.f);
                if (ground) {
                    for (int z = top; z >= top - 5; --z) {
                        const int index = z - ground->m_baseZ;
                        if (index < 0 || index >= ground->m_size || !ground->m_blocks[index].isSolid()) continue;
                        pose.floorDistance = (std::max)(0.f, foot - float(z + 1));
                        break;
                    }
                }
            }
            const int tag = bird.questZone[2];
            const bool flying = islandBird ? tag==rookery::Flying : guild::dispatchRaven(tag) ? guild::airborneDispatch(tag) :
                bird.currentAbility != AbilitySleep &&
                (pose.floorDistance > .38f || (!onGround && bird.velocity[2] > .6f));
            const float pace = std::hypot(bird.velocity[0], bird.velocity[1]);
            pose.update(unsigned(creature->m_id), flying, pace, bird.velocity[2], bird.rotation[2], elapsed);
        }
#endif
        // The walk cycle: its phase advances with the speed (a footstep sound every half turn for the
        // local player), its weight grows while moving and resets in the air.
        float stride = sqrtf(0.8f / width);
        if (!riding) {
            unsigned int now = creature->m_entityData.flags;
            bool grounded = (now & (1 << CreatureFlagOnGround)) ||
                            (creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagFlying)) ||
                            (toggles.climbing && (now & (1 << CreatureFlagAtWall))) ||
                            (now & (1 << CreatureFlagInWater));
            if (grounded && motion.squaredLength() > 0.5f && creature->m_entityData.currentAbility != AbilitySailBoat) {
                if (toggles.climbing && (creature->m_entityData.flags & (1 << CreatureFlagAtWall))) {
                    creature->m_walkPhase += stride * (motion.length() * seconds * 6.0f);
                    creature->m_walkAmplitude += seconds * 0.2f;
                } else {
                    float phase = creature->m_walkPhase;
                    float pace = plasma::Vector<2, float>(motion[0], motion[1]).length();
                    if (creature->m_entityData.flags & (1 << CreatureFlagOnGround)) {
                        int movingAbility = creature->m_entityData.currentAbility;
                        if (movingAbility == AbilityIntercept ||
                            (movingAbility == AbilitySmash && time < creature->attackDuration()) ||
                            ((movingAbility == AbilityRightStab || movingAbility == AbilityLeftStab ||
                              movingAbility == AbilityKick || movingAbility == AbilityRightDaggerPierce ||
                              movingAbility == AbilityLeftDaggerPierce || movingAbility == AbilityAmbush ||
                              movingAbility == AbilityBlockJab) &&
                             time < creature->anticipationTime()))
                            creature->m_walkPhase += stride * (elapsed * (0.001f * 0.1f) * pace * 1.5f);
                        else if (creature->m_entityData.currentAbility == AbilitySneak)
                            creature->m_walkPhase += stride * (pace * seconds * 1.5f) * 2.0f;
                        else
                            creature->m_walkPhase += stride * (pace * seconds * 1.5f);
                        creature->m_walkAmplitude += seconds;
                        // 2.2.9: another creature's step needs real ground covered this update (at least
                        // 40% of its walking speed), not only a walking velocity (audibleStep above).
                        const plasma::Vector<3, float> covered(position - start);
                        const float meant = pace * seconds * 0.4f;
                        if (m_localPlayer && creature->m_entityData.rollTime == 0 &&
                            !(creature->m_entityData.flags & (1 << CreatureFlagInWater)) && pace > 5.0f &&
                            (int)(phase / 3.141592653589793) < (int)(creature->m_walkPhase / 3.141592653589793) &&
                            (creature == m_localPlayer ||
                             (covered[0] * covered[0] + covered[1] * covered[1] >= meant * meant &&
                              audibleStep(*this, creature, m_localPlayer)))) {
                            ServerUpdates::SoundPacket sound;
                            Fixed &x = position[0];
                            Fixed &y = position[1];
                            if (getBlock(x, y, position[2] - size[2] * 0.5f - 0.5f, 0).blockType() == BlockWet) {
                                sound.sound = SoundStepWater + rand() % (SoundStepWater3 - SoundStepWater + 1);
                                sound.pitch = 1.0f;
                            } else {
                                sound.sound = SoundStep2;
                                sound.pitch = (float)rand() * 0.2f / float(RAND_MAX) + 1.0f;
                            }
                            sound.position = position;
                            sound.volume = 1.0f;
                            outgoing->sounds.push_back(sound);
                        }
                    } else {
                        creature->m_walkPhase += stride * (elapsed * 0.002f * pace * 1.5f);
                        creature->m_walkAmplitude += seconds;
                    }
                }
            } else if (!(now & (1 << CreatureFlagOnGround)) && !(now & (1 << CreatureFlagInWater)) &&
                       !(toggles.climbing && (now & (1 << CreatureFlagAtWall)))) {
                creature->m_walkPhase = 0.0f;
                creature->m_walkAmplitude += stride * seconds;
            }
        }
        // Gliding needs the hang glider (special item 23/0), the lamp a lamp.
        Item &special = creature->m_entityData.equipment.special;
        if (!(special.category == ItemCategorySpecial && special.id == SpecialItemHangGlider))
            creature->m_entityData.binaryToggles.gliding = 0;
        if (creature->m_entityData.equipment.lamp.category != ItemCategoryLamp)
            creature->m_entityData.binaryToggles.lampOn = 0;
        float &weight = creature->m_walkAmplitude;
        if (weight > 1.0f)
            weight = 1.0f;
        float rest = 0.0f;
        blend(weight, rest, milliseconds, 0.005f);
        float &lift = creature->m_stepOffset;
        if (0.0f > lift) {
            float ground = 0.0f;
            blend(lift, ground, milliseconds, 0.01f);
        } else {
            float ground = 0.0f;
            blend(lift, ground, milliseconds, 0.02f);
        }
        float unlit = 0.0f;
        blend(creature->m_hitFlash, unlit, milliseconds, 0.0075f);

        // Facing: a climber faces the wall and looks up; otherwise the head levels, and the body turns to
        // the aim (toggle faceAim) or to the way it walks.
        float &head = creature->m_entityData.headRotation;
        const bool vigilEnemy=m_vigil && creature->m_entityData.hostilityType==HostilityEnemy &&
                              vigil::foe(creature->m_entityData.questZone[2]);
        if (toggles.climbing && (creature->m_entityData.flags & (1 << CreatureFlagAtWall)) && !toggles.gliding) {
            float up = 45.0f;
            blend(head, up, milliseconds, 0.005f);
            plasma::Vector<3, float> into = -creature->m_wallNormal;
            into.normalize();
            float &along = into[1];
            if (along > 1.0f)
                along = 1.0f;
            if (-1.0f > along)
                along = -1.0f;
            float heading;
            if (into[0] > 0.0f)
                heading = (float)(-acosf(along) / 3.141592653589793 * 180.0);
            else
                heading = (float)(acosf(along) / 3.141592653589793 * 180.0);
            blend(turn, interpolateAngle(turn, heading, 1.0f), milliseconds, 0.005f);
        } else {
            head *= expf(elapsed * -0.01f);
            if (creature->m_entityData.binaryToggles.faceAim && creature->m_entityData.stunTime <= 0) {
                plasma::Vector<3, float> &aim = creature->m_drawnAim;
                plasma::Vector<2, float> flat(aim[0], aim[1]);
                if (flat.squaredLength() > 0.0f && !driven) {
                    flat.normalize();
                    float &along = flat[1];
                    if (along > 1.0f)
                        along = 1.0f;
                    if (-1.0f > along)
                        along = -1.0f;
                    float heading;
                    if (flat[0] > 0.0f)
                        heading = (float)(-acosf(along) / 3.141592653589793 * 180.0);
                    else
                        heading = (float)(acosf(along) / 3.141592653589793 * 180.0);
                    if(vigilEnemy)turn=vigil::fight::faceYaw(turn,heading,milliseconds,false);
                    else blend(turn, interpolateAngle(turn, heading, 1.0f), milliseconds, 0.1f);
                }
                plasma::Vector<3, float> look = aim;
                if (look.squaredLength() > 0.0f) {
                    look.normalize();
                    float tilt = (float)(asinf(look[2]) / 3.141592653589793 * 180.0);
                    blend(head, interpolateAngle(head, tilt, 1.0f), milliseconds, 0.005f);
                }
            } else if (creature->m_entityData.rollTime == 0 &&
                       plasma::Vector<2, float>(motion[0], motion[1]).squaredLength() > 0.02f &&
                       motion.dot(creature->m_entityData.acceleration) > 0.0f && !driven) {
                plasma::Vector<2, float> flat(motion[0], motion[1]);
                flat.normalize();
                float &along = flat[1];
                if (along > 1.0f)
                    along = 1.0f;
                if (-1.0f > along)
                    along = -1.0f;
                if (flat[0] > 0.0f)
                    turn = (float)(-acosf(along) / 3.141592653589793 * 180.0);
                else
                    turn = (float)(acosf(along) / 3.141592653589793 * 180.0);
            }
        }
        // The roll: a sound as the local player's roll nears its end.
        if (m_localPlayer && creature->m_entityData.rollTime > RollSoundRemainingTimeMs &&
            creature->m_entityData.rollTime - milliseconds <= RollSoundRemainingTimeMs) {
            ServerUpdates::SoundPacket sound;
            sound.position = creature->m_entityData.position;
            sound.pitch = 1.0f;
            sound.sound = SoundRoll;
            outgoing->sounds.push_back(sound);
        }
        creature->m_rollTime = creature->m_entityData.rollTime;
        if (creature->m_entityData.rollTime != 0)
            creature->m_entityData.rollTime -= milliseconds;
        if (creature->m_entityData.rollTime < 0)
            creature->m_entityData.rollTime = 0;
        // An airship's crew (generationKey: the ship's id) stands at the model's position list 0 and faces
        // the ship's way.
        if (!m_client) {
            long long &shipId = creature->generationKey;
            if (shipId != 0 && m_airships.find(shipId) != m_airships.end()) {
                Sprite *model = m_spriteManager.sprite(SpriteAirship);
                plasma::Matrix<float> placement;
                placement.identity();
                placement.rotateZ(m_airships[shipId]->currentRotation);
                placement.translate((float)model->sizeX() * -0.5f, (float)model->sizeY() * -0.5f,
                                    (float)model->sizeZ() * -0.5f);
                if (!model->m_positionLists[SpritePositionListAirshipCrew].empty()) {
                    plasma::Vector<3, Fixed> up(plasma::Vector<3, float>(0.0f, 0.0f, size[2] * 0.5f + 0.001f));
                    plasma::Vector<3, Fixed> spot(
                        placement *
                        plasma::Vector<3, float>(model->m_positionLists[SpritePositionListAirshipCrew].front()));
                    plasma::Vector<3, Fixed> post = m_airships[shipId]->currentPosition + spot + up;
                    if (plasma::Vector<3, float>(position - post).squaredLength() > 1.0f)
                        position = post;
                }
                turn = m_airships[shipId]->currentRotation;
            }
        }
        // A pet carrying its owner (ability 106) stays under it; otherwise the drawn place and turn follow
        // smoothly (while m_smoothingTime is set) or at once.
        long long &ownerId = creature->m_entityData.ownerId;
        if (mount_travel::carries(creatureByID(ownerId),*creature)) {
            Creature *owner = creatureByID(ownerId);
            float &tall = size[2];
            float &ownerTall = owner->m_entityData.appearance.size[2];
            creature->m_drawnPosition =
                owner->m_drawnPosition +
                plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, tall * 0.5f - ownerTall * 0.5f + 0.01f));
            creature->m_drawnRotation = owner->m_drawnRotation;
            position =
                owner->m_entityData.position +
                plasma::Vector<3, Fixed>(plasma::Vector<3, float>(0.0f, 0.0f, tall * 0.5f - ownerTall * 0.5f + 0.01f));
            creature->m_entityData.rotation = owner->m_entityData.rotation;
            creature->m_stepOffset = owner->m_stepOffset;
            creature->m_walkAmplitude = owner->m_walkAmplitude;
            creature->m_walkPhase = owner->m_walkPhase;
            motion = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            creature->m_entityData.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        } else if ((flightBody.race==RaceCrow || islandBird) && creature != m_localPlayer) {
            auto &drawn = creature->m_drawnPosition;
            auto &facing = creature->m_drawnRotation;
            const auto &rotation = creature->m_entityData.rotation;
            const plasma::Vector<3,float> displacement(position - drawn);
            if (displacement.squaredLength() > 144.f) {
                drawn = position;
                facing = rotation;
            } else {
                const float follow = 1.f - std::exp(-milliseconds * .013f);
                drawn += (position - drawn) * Fixed(follow);
                for (int axis=0; axis<3; ++axis)
                    facing[axis] += std::remainder(rotation[axis] - facing[axis], 360.f) * follow;
            }
            creature->m_stepOffset = 0.f;
        } else if ((creature->m_smoothingTime > 0 || !m_client) && creature != m_localPlayer &&
                   angling::schoolKind(creature->m_entityData.questZone[2]) >= 0) {
            // A school fish moves in server swim steps about every 150-350 ms with no velocity
            // to carry it between them. The single 0.015 follow below reached each step in
            // ~150 ms and stopped, so fish lurched and flicked their heads. Two eased stages
            // (about 0.2 s of lag) turn the steps into a continuous glide.
            // 2.2.17 (the player: "fish swimming is still choppy"): the glide only ran on a guest. In a
            // local game the world is the host's own (m_client false, no m_smoothingTime), so the
            // drawn fish took every 150 ms swim step at once and snapped its heading; now the host
            // draws its fish through the same glide.
            plasma::Vector<3, Fixed> &drawn = creature->m_drawnPosition;
            plasma::Vector<3, Fixed> &glide = creature->m_fishGlide;
            if (plasma::Vector<3, float>(position - drawn).squaredLength() > 36.0f)
                glide = drawn = position;  // carried off or respawned: no six-block glide
            else if (!creature->m_fishGlideSet)
                glide = drawn;
            creature->m_fishGlideSet = true;
            float ease = 0.0f, whole = 1.0f, swing = 0.0f, once = 1.0f;
            blend(ease, whole, milliseconds, 0.0095f);
            blend(swing, once, milliseconds, 0.006f);
            glide += (position - glide) * Fixed(ease);
            drawn += (glide - drawn) * Fixed(ease);
            plasma::Vector<3, float> &drawnTurn = creature->m_drawnRotation;
            drawnTurn[0] = interpolateAngle(drawnTurn[0], creature->m_entityData.rotation[0], swing);
            drawnTurn[1] = interpolateAngle(drawnTurn[1], roll, swing);
            drawnTurn[2] = interpolateAngle(drawnTurn[2], turn, swing);
            creature->m_stepOffset = 0.0f;
        } else if (creature->m_smoothingTime > 0) {
            creature->m_fishGlideSet = false;
            float follow = 0.0f;
            float all = 1.0f;
            blend(follow, all, milliseconds, 0.015f);
            plasma::Vector<3, Fixed> &drawn = creature->m_drawnPosition;
            drawn += (position - drawn) * Fixed(follow);
            drawn[2] += (position[2] - drawn[2]) * follow;
            plasma::Vector<3, float> &drawnTurn = creature->m_drawnRotation;
            drawnTurn[0] = interpolateAngle(drawnTurn[0], creature->m_entityData.rotation[0], follow);
            drawnTurn[1] = interpolateAngle(drawnTurn[1], roll, follow);
            if(vigilEnemy)drawnTurn[2]=vigil::fight::faceYaw(drawnTurn[2],turn,milliseconds,true);
            else if (creature->m_entityData.hostilityType != HostilityFriendlyNpc || creature == m_localPlayer)
                drawnTurn[2] = interpolateAngle(drawnTurn[2], turn, follow);
            else {
                // 2.2.14 (the player: NPCs "turning to follow the player look very choppy"): the host turns
                // a townsperson in steps on its behaviour ticks (0.3 s for households, every update
                // for a keeper facing a traveler), and the 0.015 follow reached each step in about
                // 0.1 s and waited for the next; past 90 degrees Alpha's asin rule also turned slowly
                // first and then lurched. The drawn yaw now eases the shortest way (about 0.2 s
                // behind) at most 360 degrees a second, so the steps join into one turn.
                float gap = std::fmod(turn - drawnTurn[2], 360.0f);
                if (gap > 180.0f) gap -= 360.0f;
                if (gap < -180.0f) gap += 360.0f;
                float ease = 0.0f, whole = 1.0f;
                blend(ease, whole, milliseconds, 0.005f);
                float step = gap * ease;
                const float cap = 0.36f * float(milliseconds);
                if (step > cap) step = cap;
                if (step < -cap) step = -cap;
                if (std::fabs(gap) < 0.05f) step = gap;
                drawnTurn[2] = std::fmod(drawnTurn[2] + step + 540.0f, 360.0f) - 180.0f;
            }
            creature->m_stepOffset = 0.0f;
        } else {
            creature->m_fishGlideSet = false;
            creature->m_drawnPosition = position;
            creature->m_drawnRotation = creature->m_entityData.rotation;
        }
        // The drawn aim follows the attack direction, and takes it between attacks.
        float share = 0.0f;
        float whole = 1.0f;
        blend(share, whole, milliseconds, 0.025f);
        creature->m_drawnAim += (creature->m_entityData.attackRotation - creature->m_drawnAim) * share;
        if (creature->m_entityData.currentAbility == AbilityNone || time == 0 || time > creature->attackDuration())
            creature->m_drawnAim = creature->m_entityData.attackRotation;
    }

    for (std::map<long long, Zone::Airship *>::iterator it = m_airships.begin(); it != m_airships.end(); it++) {
    }
    // Every input for this step has been consumed. Compare the final positions
    // of all live lines before any free swimmer turns or a cork or mesh takes it.
    if(!m_client && m_hasMarketWard) {
        NOVA_SCOPE(AnglingTick);
        angling::tick(*this,players,milliseconds,*outgoing,changedZones);
    }
    // 2.2.12: the host steers the sailing ships (SeaShips.inl) before every copy moves them.
    if(!m_client && outgoing)sea_ships::tick(*this,milliseconds,*outgoing);
    // The airships fly their rounds (the server's copy steers them, every copy moves them); their
    // drawn place and turn follow, carrying their riders.
    for (std::map<long long, Zone::Airship *>::iterator it = m_airships.begin(); it != m_airships.end(); it++) {
        Zone::Airship *&ship = it->second;
        if (!ship)
            continue;
        plasma::Vector<3, Fixed> drawnPosition = ship->currentPosition;
        float drawnRotation = ship->currentRotation;
        if(ship->unused08==stillwater::hull) {
            // 2.2.8: the timetable follows the crossing's length (a lake route on a land is long).
            const plasma::Vector<3,float> course(ship->destination-ship->home);
            const float reach=std::sqrt(course[0]*course[0]+course[1]*course[1]);
            const auto table=stillwater::timing(reach);
            const float cx=reach>.01f?course[0]/reach:1.f,cy=reach>.01f?course[1]/reach:0.f;
            const int old=int(ship->heading)%table.circuit,phase=stillwater::advance(old,milliseconds,table);
            ship->heading=float(phase);
            ship->position=ship->home+(ship->destination-ship->home)*Fixed(stillwater::run(phase,table));
            ship->velocity={0,0,0};
            const bool departing=old%table.half<table.wait && phase%table.half>=table.wait;
            const bool arriving=old/table.half!=phase/table.half;
            const bool hauling=phase%table.half>=table.wait;
            if(!m_client && outgoing && (departing || arriving || (hauling && old/620!=phase/620))) {
                for(const Creature *witness:players) {
                    const auto offset=plasma::Vector<3,float>(witness->m_entityData.position-ship->position);
                    if(std::abs(offset[2])>14.f || offset.squaredLength()>3600.f)continue;
                    if(departing || arriving) {
                        ServerUpdates::SoundPacket knock;
                        knock.position=ship->position;knock.sound=departing?SoundCraft:SoundStepWater3;
                        knock.pitch=departing?.71f:.83f;knock.volume=departing?.41f:.43f;
                        outgoing->sounds.push_back(knock);
                    } else {
                        const float stern=phase<table.half?-5.f:5.f;
                        for(float side:{-2.5f,2.5f}) {
                            ServerUpdates::ParticlePacket wash;
                            const float wx=cx*stern-cy*side,wy=cy*stern+cx*side;
                            wash.position=ship->position+plasma::Vector<3,Fixed>(Fixed(wx),Fixed(wy),Fixed(.53f));
                            wash.color={.45f,.73f,.70f,.62f};
                            wash.acceleration={cx*stern*.06f-cy*side*.12f,cy*stern*.06f+cx*side*.12f,-.28f};
                            wash.size=.12f;wash.spread=.18f;wash.count=2;wash.type=ParticleLitCube;
                            outgoing->particles.push_back(wash);
                        }
                    }
                    break;
                }
            }
        } else if (sea_ships::hull(ship->unused08)) {
            // A sailing ship: the host set its way and turn (sea_ships::tick); every copy runs them on.
            sea_ships::drift(*this,ship,seconds);
        } else if (ship->unused08==omen::SpectralHull) {
            if(sign.kind==omen::Phantom) {
                ship->position=ship->home+(ship->destination-ship->home)*Fixed(omen::shipRun(sign));
            } else {
                // If the weather turns, sail back with the passengers aboard.
                const auto remaining=ship->home-ship->position;
                const float distance=plasma::Vector<3,float>(remaining).length();
                ship->position+=remaining*Fixed(distance>.01f?(std::min)(1.f,seconds*1.7f/distance):1.f);
            }
            ship->velocity={0,0,0};
        } else if (!m_client) {
            if (ship->state == AirshipReturnHome) {
                // Home, slowing down within ten blocks.
                plasma::Vector<3, float> course(ship->home - ship->position);
                float distance = course.squaredLength();
                if (distance < 0.001f) {
                    ship->velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                    ship->state = AirshipFlyAheadOfHome;
                } else {
                    if (distance > 100.0f) {
                        course.normalize();
                        course *= 10.0f;
                    }
                    ship->velocity = course;
                }
                blend(ship->rotation, interpolateAngle(ship->rotation, ship->heading, 1.0f), milliseconds, 0.005f);
            } else if (ship->state == AirshipFlyBehindHome) {
                // To the point 50 blocks behind home along the heading, 20 blocks up.
                float angle = (float)(-ship->heading * 3.141592653589793 / 180.0);
                plasma::Vector<3, Fixed> target = ship->home + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                                                                   sinf(angle) * -50.0f, cosf(angle) * -50.0f, 20.0f));
                plasma::Vector<3, float> course(target - ship->position);
                if (course.squaredLength() < 0.001f) {
                    ship->velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                    ship->state = AirshipReturnHome;
                } else {
                    course.normalize();
                    course *= 10.0f;
                    ship->velocity = course;
                }
                blend(ship->rotation, interpolateAngle(ship->rotation, ship->heading, 1.0f), milliseconds, 0.005f);
            } else if (ship->state == AirshipFlyAheadOfHome) {
                // The same, 50 blocks ahead of home.
                float angle = (float)(-ship->heading * 3.141592653589793 / 180.0);
                plasma::Vector<3, Fixed> target =
                    ship->home +
                    plasma::Vector<3, Fixed>(plasma::Vector<3, float>(sinf(angle) * 50.0f, cosf(angle) * 50.0f, 20.0f));
                plasma::Vector<3, float> course(target - ship->position);
                if (course.squaredLength() < 0.001f) {
                    ship->velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                    ship->state = AirshipFlyToDestination;
                } else {
                    course.normalize();
                    course *= 10.0f;
                    ship->velocity = course;
                }
                blend(ship->rotation, interpolateAngle(ship->rotation, ship->heading, 1.0f), milliseconds, 0.005f);
            } else if (ship->state == AirshipFlyToDestination) {
                // To the destination at up to 30 blocks per second, between 100 and 150 blocks above the ground,
                // facing the way.
                plasma::Vector<3, float> course(ship->destination - ship->position);
                float &courseZ = course[2];
                courseZ = 0.0f;
                float distance = course.squaredLength();
                if (distance < 0.001f) {
                    ship->velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
                    ship->state = AirshipFlyBehindHome;
                } else {
                    if (distance > 900.0f) {
                        course.normalize();
                        course *= 30.0f;
                    }
                    blend(ship->velocity[0], course[0], milliseconds, 0.001f);
                    blend(ship->velocity[1], course[1], milliseconds, 0.001f);
                }
                plasma::Vector<3, Fixed> &position = ship->position;
                Field *field = getField((int)position[0], (int)position[1], 0);
                int ground = 0;
                if (field) {
                    ground = field->m_baseZ + field->m_size;
                    if (ground < 0)
                        ground = 0;
                }
                Fixed &height = position[2];
                float climb;
                if (height < ground + 100)
                    climb = 10.0f;
                else if (height > ground + 150)
                    climb = -10.0f;
                else
                    climb = 0.0f;
                blend(ship->velocity[2], climb, milliseconds, 0.001f);
                course = ship->velocity;
                courseZ = 0.0f;
                if (course.squaredLength() > 0.0f) {
                    course.normalize();
                    float &forward = course[1];
                    if (forward > 1.0f)
                        forward = 1.0f;
                    if (-1.0f > forward)
                        forward = -1.0f;
                    float heading;
                    if (course[0] > 0.0f)
                        heading = (float)(-acosf(forward) / 3.141592653589793 * 180.0);
                    else
                        heading = (float)(acosf(forward) / 3.141592653589793 * 180.0);
                    blend(ship->rotation, interpolateAngle(ship->rotation, heading, 1.0f), milliseconds, 0.001f);
                }
            }
        }
        ship->position += plasma::Vector<3, Fixed>(seconds * ship->velocity);
        float follow = 0.0f;
        blend(follow, 1.0f, milliseconds, 0.01f);
        ship->currentPosition += (ship->position - ship->currentPosition) * Fixed(follow);
        blend(ship->currentRotation, interpolateAngle(ship->currentRotation, ship->rotation, 1.0f), milliseconds,
              0.01f);

        // Riders within 64 blocks move and turn with the ship; the others get off.
        std::list<std::set<long long>::iterator> gone;
        for (std::set<long long>::iterator rider = ship->riders.begin(); rider != ship->riders.end(); rider++) {
            Creature *creature = creatureByID(*rider);
            if (!creature ||
                plasma::Vector<3, float>(creature->m_entityData.position - ship->position).squaredLength() > 4096.0f) {
                gone.push_back(rider);
                continue;
            }
            if(ship->unused08==omen::SpectralHull || ship->unused08==stillwater::hull || sea_ships::hull(ship->unused08)) {
                auto *hull=m_spriteManager.sprite(omen::shipSprite(ship->unused08));
                if(!hull){gone.push_back(rider);continue;}
                plasma::Matrix<float> align;
                align.identity();align.rotateZ(-drawnRotation);
                const auto offset=align*plasma::Vector<3,float>(creature->m_entityData.position-drawnPosition);
                const int x=int(std::floor(offset[0]+hull->sizeX()*.5f));
                const int y=int(std::floor(offset[1]+hull->sizeY()*.5f));
                const int feet=int(std::floor(offset[2]+hull->sizeZ()*.5f-creature->m_entityData.appearance.size[2]*.5f+.08f));
                bool aboard=false;
                for(int below=0;below<=4;++below)if(hull->voxel(x,y,feet-below)!=plasma::Vector<3,unsigned char>(0,0,0)){aboard=true;break;}
                if(!aboard){gone.push_back(rider);continue;}
            }
            plasma::Matrix<float> turning;
            turning.identity();
            turning.rotateZ(ship->currentRotation - drawnRotation);
            creature->m_drawnPosition =
                ship->currentPosition +
                plasma::Vector<3, Fixed>(turning * plasma::Vector<3, float>(creature->m_drawnPosition - drawnPosition));
            creature->m_drawnRotation[2] += ship->currentRotation - drawnRotation;
            creature->m_entityData.position =
                ship->currentPosition +
                plasma::Vector<3, Fixed>(turning *
                                         plasma::Vector<3, float>(creature->m_entityData.position - drawnPosition));
            creature->m_entityData.rotation[2] += ship->currentRotation - drawnRotation;
        }
        for (std::list<std::set<long long>::iterator>::iterator rider = gone.begin(); rider != gone.end(); rider++)
            ship->riders.erase(*rider);
    }

    timing.mark(5);
    if(!m_client)town_work::flush(m_clock);
    if(galleryReport.path && !m_client && !players.empty())
        galleryReport.flush(m_clock,int(players.front()->m_entityData.position[2]),visibleLevel,otherLevel);
    // The projectiles: arrows (type 0) and spells (1, 4) fall, the boomerang (2) flies out and back to
    // its owner, a lingering cloud (3) stays. Each moves in steps of at most half a block and hits the
    // hostile creatures whose box it touches.
    std::list<std::list<BulletPacket>::iterator> spent;
    for (std::list<BulletPacket>::iterator it = m_projectiles.begin(); it != m_projectiles.end(); it++) {
        BulletPacket &projectile = *it;
        if(spellcraft::kindOf(projectile)==combo::SpellArcane) {
            if(skill_tree::missiles::advance(*this,projectile,milliseconds,*outgoing)) {
                m_missileFlights.erase(&projectile);
                spent.push_back(it);
            }
            continue;
        }
        // 2.2.19: an art's strike from the sky waits its turn (ElementArts.h: a negative age) before it falls.
        if (projectile.projectileType == ProjectileMagic && projectile.currentTime < 0 && spellcraft::kindOf(projectile)) {
            projectile.currentTime += milliseconds;
            if (projectile.currentTime > 0)
                projectile.currentTime = 0;
            continue;
        }
        if (projectile.projectileType == ProjectileMagic) {
            if (spellcraft::falls(projectile)) // 2.2.18: the staff's lobbed eruption falls
                projectile.velocity[2] -= seconds * 22.0f;
            else if(projectile.powered) {
                // A placed fissure waits on its sampled cell. Ball Lightning drifts
                // at its original height, rather than sinking during its long fuse.
                const auto kind=spellcraft::kindOf(projectile);
                if(kind==combo::SpellSpike || kind==combo::SpellRing)
                    projectile.velocity=plasma::Vector<3,float>(0.f,0.f,0.f);
                else if(kind!=combo::SpellBall)
                    projectile.velocity[2]-=seconds*16.f;
            }
        } else if (projectile.projectileType == ProjectileBoomerang) {
            Creature *owner = creatureByID(projectile.ownerId);
            const bool ownerLost=!owner || owner->m_entityData.hp<=0.f || owner->m_boomerangFlight!=projectile.unused34;
            if (ownerLost || (projectile.currentTime>=boomerang::TurnMs &&
                              boomerang::recall(projectile,owner->m_entityData.position,seconds))) {
                if(owner && owner->m_boomerangFlight==projectile.unused34 &&
                   (!m_client || owner!=m_localPlayer || projectile.unused30==boomerang::Legacy || ownerLost))
                    owner->m_boomerangFlight=0;
                if(!m_client && projectile.unused30==boomerang::Flight)
                    outgoing->journeyCues.push_back(boomerang::receipt(projectile.ownerId,projectile.unused34,getSeed()));
                spent.push_back(it);
                continue;
            }
            if (projectile.currentTime<boomerang::TurnMs) {
                plasma::Vector<3, Fixed> aim =
                    owner->m_entityData.position + plasma::Vector<3, Fixed>(owner->m_entityData.attackRotation);
                blend(projectile.velocity, plasma::Vector<3, float>(aim - projectile.position) * 5.0f, milliseconds,
                      0.05f);
            }
        } else {
            projectile.velocity[2] -= seconds * 30.0f * 0.25f;
        }
        plasma::Vector<3, float> step = seconds * projectile.velocity;
        projectile.currentTime += milliseconds;
        const bool spear=journey::thrownSpear(projectile);
        if (spear && projectile.currentTime>journey::SpearLifeMs) { spent.push_back(it); continue; }
        // After five seconds it is gone; the owner's attack ends with it.
        if (projectile.projectileType != ProjectileBoomerang && projectile.currentTime > 5000) {
            if (projectile.projectileType != ProjectileCloud && creatureByID(projectile.ownerId)) {
                float tempo = creatureByID(projectile.ownerId)->tempo();
                creatureByID(projectile.ownerId)->m_entityData.hitCombo = 0;
                int &time = creatureByID(projectile.ownerId)->m_entityData.timeSinceAbility;
                time = (int)(tempo / creatureByID(projectile.ownerId)->tempo() * (float)time);
            }
            spent.push_back(it);
            continue;
        }

        Creature *owner = 0;
        if (creatureByID(projectile.ownerId))
            owner = creatureByID(projectile.ownerId);
        const bool returning=projectile.projectileType==ProjectileBoomerang && projectile.currentTime-milliseconds>=boomerang::TurnMs;
        const float samples=step.length()*2.f+1.f;
        int steps=int(returning?(std::min)(128.f,samples):samples);
        plasma::Vector<3, float> stride = step / (float)steps;
        // 2.2.18 (SpellCraft.h): a spell whose fuse is out goes off where it is (the ring blast at its
        // caster), or fizzles (a spread's pellet, a chain's arc that found nothing); its burst's reach is
        // its kind's (Alpha: five blocks).
        const bool fuse = spellcraft::fused(projectile);
        const float burstReach = spellcraft::burstRadius(projectile);
        if (fuse) {
            steps = 1;
            stride = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        }
        plasma::Vector<3, float> push = projectile.velocity;
        if (push.squaredLength() > 0.0f)
            push.normalize();
        push *= projectile.knockback * 5.0f;
        push[2] = projectile.knockback * 3.0f;
        Creature *attacker = creatureByID(projectile.ownerId);
        // 2.2.19 (SpellCraft.h): a spike bursts on its own turn, not as a foe steps on it; ball lightning drifts
        // through foes, zapping every one within four blocks each quarter second on its caster's client, and
        // bursts at the end of its fuse or on a wall.
        const int spellKind = spellcraft::kindOf(projectile);
        std::set<long long> sweptTargets;
        const bool visualBoomerang=projectile.projectileType==ProjectileBoomerang &&
            (projectile.unused30==boomerang::Legacy?(!m_client || attacker!=m_localPlayer):m_client);
        const bool waiting = visualBoomerang || ((spellKind == combo::SpellSpike || spellKind == combo::SpellBall) && !fuse);
        if (spellKind == combo::SpellBall && attacker && attacker == m_localPlayer &&
            (projectile.currentTime - milliseconds) / 250 != projectile.currentTime / 250) {
            for (std::map<long long, Creature *>::iterator other = m_creatures.begin(); other != m_creatures.end(); other++) {
                Creature *target = other->second;
                if (!target || target == attacker || 0.0f >= target->m_entityData.hp || !isHostile(attacker, target) ||
                    target->m_id == attacker->m_petId)
                    continue;
                plasma::Vector<3, float> off(target->m_entityData.position - projectile.position);
                if (off.squaredLength() > 16.0f && !vigil::head::contact(*this,*target,projectile.position,4.f))
                    continue;
                plasma::Vector<3, float> zapPush = off;
                zapPush[2] = 0.0f;
                if (zapPush.squaredLength() > 0.01f)
                    zapPush.normalize();
                zapPush *= 2.0f;
                const bool critical = attacker->rollCritical();
                attackCreature(target, attacker, projectile.damage * (critical ? 0.7f : 0.35f), critical, true, 0.05f,
                               target->m_entityData.position, zapPush, outgoing, &changedZones, true, 0, &*it, true);
            }
        }
        for (int i = 0; i < steps; i++) {
            bool finished = false;
            bool hit = false;
            // A recalled weapon can cross the obstruction that turned it. It strikes only in open air.
            const bool insideReturn=returning && getBlock(projectile.position[0],projectile.position[1],projectile.position[2],nullptr).isSolid();
            if (!m_client && !waiting && !insideReturn && attacker && projectile.projectileType != ProjectileCloud)
                foe::arts::eggShot(*this, *attacker, projectile);
            for (std::map<long long, Creature *>::iterator other = m_creatures.begin(); !waiting && !insideReturn && other != m_creatures.end();
                 other++) {
                Creature *target = other->second;
                if (!target || 0.0f >= target->m_entityData.hp || spellcraft::arcSource(projectile,target->m_id))
                    continue;
                // A water (healing) cloud touches everyone; anything else only the attacker's enemies.
                if (!(projectile.projectileType == ProjectileCloud && projectile.element == ElementWater) && attacker &&
                    (target == attacker || !isHostile(attacker, target) || target->m_id == attacker->m_petId))
                    continue;
                plasma::Vector<3, Fixed> &position = target->m_entityData.position;
                // Half-open boxes; long and posed bodies by their drawn extent (BodyReach.h).
                const bool custom=vigil::head::specialRig(*this,*target);
                const bool torso=custom?vigil::head::torso(*target,projectile.position,projectile.sizeInBlocks,m_client):
                    body_reach::touches(*target,projectile.position,projectile.sizeInBlocks);
                if (!(torso && inRange(projectile.position,custom?vigil::head::center(*target,m_client):position,true,200.f)) &&
                    !(custom && vigil::head::contact(*this,*target,projectile.position,projectile.sizeInBlocks)))
                    continue;
#ifdef CUBE_SERVER
                if(auto *t=vigil::head::watch; t && vigil::head::wyvern(*this,*target) && projectile.projectileType==ProjectileMagic &&
                   t->source==projectile.ownerId && t->target==target->m_id) {
                    t->impact=projectile.position;t->ms=projectile.currentTime;t->body=torso;
                    t->skull=vigil::head::contact(*this,*target,projectile.position,projectile.sizeInBlocks);
                }
#endif
                // A rolling target dodges.
                if (target->m_entityData.rollTime != 0) {
                    if (attacker)
                        attacker->m_dodgingCreatures.insert(target->m_id);
                    continue;
                }
                // Unpowered arrows and spells hit at once, the cloud once a second, the returning boomerang every
                // 100 ms.
                int type = projectile.projectileType;
                bool hits = (type == ProjectileArrow && !projectile.powered) ||
                            ((type == ProjectileMagic || type == ProjectileRock) && !projectile.powered) ||
                            (type == ProjectileCloud &&
                             (projectile.currentTime - milliseconds) / 1000 != projectile.currentTime / 1000) ||
                            (projectile.currentTime > BoomerangDamageStartMs && type == ProjectileBoomerang &&
                             (projectile.currentTime - milliseconds) / 100 != projectile.currentTime / 100);
                if (spear) {
                    if (!m_client && attacker) journey::spearContact(*this,*attacker,*target,projectile,*outgoing,changedZones);
                    finished=true;
                    break;
                }
                if (hits) {
                    if(type==ProjectileBoomerang && !sweptTargets.insert(target->m_id).second)continue;
                    if (type != ProjectileCloud && type != ProjectileBoomerang)
                        finished = true;
                    // An unpowered arrow or boomerang gives its shooter mana.
                    if (!projectile.powered && type != ProjectileCloud && type != ProjectileMagic &&
                        type != ProjectileRock && attacker) {
                        float gain = (1.0f - (float)rand() * 2.0f / float(RAND_MAX)) * 0.05f + 0.1f;
                        if (projectile.projectileType == ProjectileBoomerang)
                            gain *= 0.2f;
                        gain = (float)attacker->attackDuration() / 300.0f * gain;
                        if (rand() % 8 == 0)
                            gain *= 2.0f;
                        if (!m_client || attacker == m_localPlayer) {
                            attacker->m_entityData.mp += gain;
                            if (attacker->m_entityData.mp > 1.0f)
                                attacker->m_entityData.mp = 1.0f;
                        }
                    }
                    bool critical = false;
                    if (attacker)
                        critical = attacker->rollCritical();
                    float damage = projectile.damage;
                    if (critical)
                        damage *= 2.0f;
                    // A scout's arrow may give it buff 10 for 30 seconds.
                    if (owner &&
                        (owner == m_localPlayer ||
                         (!m_client && owner->m_entityData.hostilityType != HostilityPlayer)) &&
                        owner->hasRandomChance(0.15f) && !projectile.powered &&
                        owner->m_entityData.classType == ClassRanger &&
                        owner->m_entityData.specialization == SpecializationScout) {
                        Creature::Buff buff;
                        buff.type = BuffInstantShoot;
                        buff.timeRemaining = 30000;
                        owner->setBuff(buff);
                        BuffPacket packet;
                        packet.sourceId = owner->m_id;
                        packet.targetId = owner->m_id;
                        packet.buff = buff;
                        outgoing->buffs.push_back(packet);
                        ServerUpdates::SoundPacket sound;
                        sound.sound = SoundUpgrade2;
                        sound.position = owner->m_entityData.position;
                        outgoing->sounds.push_back(sound);
                    }
                    if (0.0f > damage)
                        damage = 0.0f;
                    if (projectile.element == ElementWater) {
                        // A water projectile heals its owner's allies.
                        if (owner && !areEnemies(owner, target) &&
                            target->m_entityData.hostilityType != HostilityAttackableObject) {
                            HitPacket heal;
                            heal.position = target->m_entityData.position;
                            heal.damage = -damage * spellcraft::mend(owner); // 2.2.19: weak at first
                            if (owner->m_entityData.hostilityType == HostilityEnemy)
                                heal.damage *= 0.5f;
                            heal.critical = critical;
                            heal.attackerId = projectile.ownerId;
                            heal.targetId = target->m_id;
                            outgoing->hits.push_back(heal);
                            if (!m_client || (owner == m_localPlayer && target == m_localPlayer))
                                applyHit(heal, outgoing, &changedZones);
                        }
                    } else {
                        hit |= attackCreature(target, attacker, damage, critical, projectile.powered != 0,
                                              (std::max)(projectile.knockback, spellcraft::stagger(projectile)),
                                              projectile.position, push, outgoing, &changedZones,
                                              projectile.projectileType == ProjectileMagic,
                                              town_depths::keeperBoltAbility(projectile.unused38), &*it, true);
                        // 2.2.19: an electric spell's direct hit now and then arcs on to another foe (its caster's
                        // client; the arc travels as any projectile).
                        BulletPacket spark;
                        if (attacker && attacker == m_localPlayer && projectile.element == ElementElectric &&
                            isHostile(attacker, target) && (float)rand() / float(RAND_MAX) < spellcraft::arcChance(projectile) &&
                            spellcraft::arcOn(*this, projectile, *target, attacker, spark, 0.5f)) {
                            m_projectiles.push_back(spark);
                            if(m_vigil && vigil::affinity::fromLeft(projectile))vigil::affinity::markLeft(m_projectiles.back());
                            outgoing->projectiles.push_back(spark);
                        }
                    }
                    // 2.2.18: the wand's chain arcs on to the nearest other foe, on its caster's own client
                    // (the arc travels to the others as any projectile does).
                    BulletPacket arc;
                    if (attacker && attacker == m_localPlayer && isHostile(attacker, target) &&
                        spellcraft::chainOn(*this, projectile, *target, attacker, arc)) {
                        m_projectiles.push_back(arc);
                        if(m_vigil && vigil::affinity::fromLeft(projectile))vigil::affinity::markLeft(m_projectiles.back());
                        outgoing->projectiles.push_back(arc);
                    }
                    if (projectile.slowedTime > target->m_entityData.slowedTime)
                        target->m_entityData.slowedTime = projectile.slowedTime;
                }
                if (projectile.projectileType == ProjectileArrow || projectile.projectileType == ProjectileMagic ||
                    projectile.projectileType == ProjectileRock) {
                    finished = true;
                    break;
                }
                if (finished)
                    break;
            }
            if (projectile.projectileType == ProjectileCloud)
                continue;
            if (i==0 && !m_client && projectile.projectileType == ProjectileBoomerang &&
                (projectile.currentTime - milliseconds) / BoomerangSwingSoundPeriodMs !=
                    projectile.currentTime / BoomerangSwingSoundPeriodMs) {
                ServerUpdates::SoundPacket sound;
                sound.position = projectile.position;
                sound.sound = SoundSwing;
                sound.pitch = (float)rand() * 0.25f / float(RAND_MAX) + 1.0f;
                outgoing->sounds.push_back(sound);
            }
            plasma::Vector<3, Fixed> &position = projectile.position;
            position += plasma::Vector<3, Fixed>(stride);
            float size = projectile.sizeInBlocks;
            plasma::Vector<3, Fixed> lower =
                position - plasma::Vector<3, Fixed>(plasma::Vector<3, float>(size, size, size));
            plasma::Vector<3, Fixed> upper =
                position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(size, size, size));
            // It stops at a solid block (an arrow raising dust of the block's colour) or at an obstacle on the
            // way back.
            bool blocked = false;
            Fixed &z = position[2];
            Fixed &y = position[1];
            Fixed &x = position[0];
            const int contactMaterial=getBlock(x,y,z,nullptr).blockType();
            if(!finished && !m_client && projectile.projectileType==ProjectileArrow && contactMaterial==BlockWater) {
                const auto last=position-plasma::Vector<3,Fixed>(stride);
                if(getBlock(last[0],last[1],last[2],nullptr).blockType()!=BlockWater) {
                    auto surface=position;
                    const int top=toBlock(z)+1;
                    if(getBlock(x,y,Fixed(top),nullptr).blockType()==BlockAir) {
                        surface[2]=Fixed(top)+.04f;
                        journey::fordArrowContact(*this,projectile,surface,BlockWater,*outgoing);
                    }
                }
            }
#ifdef CUBE_SERVER
            auto *trace=vigil::head::watch;
            if(trace && (finished || trace->source!=projectile.ownerId || projectile.projectileType!=ProjectileMagic))
                trace=nullptr;
#endif
            if (!returning && (getBlock(x, y, z, 0).isSolid() || window_panes::pane(getBlock(x, y, z, 0)))) {
#ifdef CUBE_SERVER
                if(trace)trace->solid=getBlock(x,y,z,nullptr).isSolid();
#endif
                if(!finished && !m_client && projectile.projectileType==ProjectileArrow) {
                    const auto prior=position-plasma::Vector<3,Fixed>(stride);
                    const float dist=stride.length();
                    const auto spot=dist>.001f?prior+plasma::Vector<3,Fixed>(stride*(rayLength(prior,stride/dist,dist,false,true)/dist)):position;
                    journey::fordArrowContact(*this,projectile,spot,contactMaterial,*outgoing);
                }
                position -= plasma::Vector<3, Fixed>(stride);
                blocked = true;
            } else if(!returning && projectile.velocity.squaredLength()>.000001f) {
                // The ray ends at the start of this substep. A full frame's
                // reverse ray on a rising bolt can reach dirt behind the wand.
                const float frameDistance=projectile.velocity.length()*seconds;
                const bool flying=m_vigil && projectile.projectileType==ProjectileMagic && !fuse &&
                                  !waiting && stride.squaredLength()>0.f;
                const float travel=flying?stride.length():frameDistance;
                const auto reverse=-projectile.velocity.normalized();
                const float back=rayLength(position,reverse,travel,false,true);
#ifdef CUBE_SERVER
                if(trace && ++trace->samples==1) {
                    trace->firstStride=plasma::Vector<3,float>(plasma::Vector<3,Fixed>(stride)).length();
                    trace->firstSweep=travel;trace->firstBack=back;
                    trace->legacyRange=frameDistance;
                    trace->legacyBack=rayLength(position,reverse,frameDistance,false,true);
                }
#endif
                if (travel > back) {
                    if(!finished && !m_client && projectile.projectileType==ProjectileArrow) {
                        const auto last=position+plasma::Vector<3,Fixed>(reverse*(back+.035f));
                        const auto forward=-reverse;
                        const auto prior=position+plasma::Vector<3,Fixed>(reverse*travel);
                        const auto entry=prior+plasma::Vector<3,Fixed>(forward*rayLength(prior,forward,travel,false,true));
                        journey::fordArrowContact(*this,projectile,entry,getBlock(last[0],last[1],last[2],nullptr).blockType(),*outgoing);
                    }
                    blocked = true;
                    position -= plasma::Vector<3, Fixed>(stride);
                }
            }
#ifdef CUBE_SERVER
            if(trace && blocked)trace->blockedMs=projectile.currentTime;
#endif
            // Patch 754: the traveler's own shot stopping against a cracked wall is a blow on it (CrackedWalls.h).
            if (blocked && !finished && attacker && attacker == m_localPlayer)
                cracked_walls::shot(*this, *attacker, position, stride, projectile.powered != 0,
                                    projectile.projectileType == ProjectileMagic || projectile.powered != 0, *outgoing);
            if (fuse)
                blocked = true; // 2.2.18: it goes off here (SpellCraft.h)
            // A blocked shot ends the shooter's attack (2.2.18: not a spell going off on its fuse).
            if (!spear && !finished && blocked && !fuse && projectile.projectileType != ProjectileCloud && attacker) {
                float tempo = attacker->tempo();
                attacker->m_entityData.hitCombo = 0;
                attacker->m_entityData.timeSinceAbility =
                    (int)(tempo / attacker->tempo() * (float)attacker->m_entityData.timeSinceAbility);
            }
            if (projectile.projectileType == ProjectileBoomerang) {
                if (hit && attacker) {
                    attacker->m_entityData.hitCombo++;
                    attacker->onHit();
                    attacker->m_entityData.timeSinceHit = 0;
                }
                if (blocked) {
                    projectile.currentTime=(std::max)(projectile.currentTime,boomerang::TurnMs);
                    break;
                }
                continue;
            }
            if (!finished && !blocked)
                continue;
#ifndef CUBE_SERVER
            // This contact can predate the very first draw, especially for a
            // ground slam or a chain hop. Snapshot it before water turns to cloud.
            if (m_localPlayer && projectile.projectileType==ProjectileMagic &&
                m_spellImpacts.size()<128 && !(fuse && burstReach<=0.f))
                m_spellImpacts.push_back(projectile);
#endif
            // A spell or a powered shot bursts: a sound, then it hits every hostile creature within five
            // blocks.
            if (projectile.projectileType == ProjectileMagic || projectile.powered) {
                if (!finished && !(fuse && burstReach <= 0.0f)) { // 2.2.18: a fizzling pellet is silent
                    ServerUpdates::SoundPacket sound;
                    sound.position = projectile.position;
                    sound.pitch = (float)rand() * 0.4f / float(RAND_MAX) + 1.0f;
                    if (projectile.projectileType == ProjectileMagic)
                        sound.sound = foe::bolt::visualElement(projectile) == ElementWater ? SoundWatersplashHit : SoundFireHit;
                    else
                        sound.sound = SoundPoweredProjectileHit;
                    // 2.2.19: each school sounds its own (SpellSounds.h): earth crunches and rumbles, electric zaps
                    // and thunders; a water or fire blast adds its slosh or whoomp to Alpha's.
                    const bool bigBurst = spellcraft::blast(projectile) || burstReach >= 5.0f;
                    if (projectile.projectileType == ProjectileMagic && foe::bolt::colored(projectile.unused38)) {
                        const auto body=foe::bolt::surface(projectile.unused38);
                        sound.sound=body==foe::bolt::Mineral?SoundDestroy2:body==foe::bolt::Liquid?SoundStepWater2:SoundChannelHit;
                        sound.pitch*=body==foe::bolt::Liquid?.63f:.83f;
                    } else if (projectile.projectileType == ProjectileMagic) {
                        const int own = spellsound::impactOf(foe::bolt::visualElement(projectile), bigBurst);
                        if (projectile.element == ElementEarth || projectile.element == ElementElectric) {
                            sound.sound = own;
                        } else if (own) {
                            ServerUpdates::SoundPacket extra = sound;
                            extra.sound = own;
                            outgoing->sounds.push_back(extra);
                        }
                    }
                    outgoing->sounds.push_back(sound);
                }
                bool powered = projectile.powered != 0;
                // 2.2.18: the burst's reach by the spell's kind (Alpha's five blocks untagged; none for a
                // spread's pellet).
                for (std::map<long long, Creature *>::iterator other = m_creatures.begin();
                     burstReach > 0.0f && other != m_creatures.end(); other++) {
                    Creature *target = other->second;
                    if (!target)
                        continue;
                    if (owner && !m_client && owner->m_entityData.hostilityType == HostilityPlayer &&
                        owner != m_localPlayer)
                        break;
                    if (attacker && (target == attacker || !isHostile(attacker, target) ||
                                     target->m_id == attacker->m_petId || 0.0f >= target->m_entityData.hp))
                        continue;
                    plasma::Vector<3, float> &size = target->m_entityData.appearance.size;
                    plasma::Vector<3, Fixed> &position = target->m_entityData.position;
                    // Half-open boxes.
                    if ((!(projectile.position[0] + burstReach >= position[0] - size[0] * 0.5f) ||
                        !(projectile.position[1] + burstReach >= position[1] - size[1] * 0.5f) ||
                        !(projectile.position[2] + burstReach >= position[2] - size[2] * 0.5f) ||
                        !(projectile.position[0] - burstReach < position[0] + size[0] * 0.5f) ||
                        !(projectile.position[1] - burstReach < position[1] + size[1] * 0.5f) ||
                        !(projectile.position[2] - burstReach < position[2] + size[2] * 0.5f) ||
                        !inRange(projectile.position, position, true, 200.0f)) &&
                        !vigil::head::contact(*this,*target,projectile.position,burstReach))
                        continue;
                    if (target->m_entityData.rollTime != 0 && attacker) {
                        attacker->m_dodgingCreatures.insert(target->m_id);
                        continue;
                    }
                    bool critical = false;
                    if (owner && owner->rollCritical())
                        critical = true;
                    float damage = projectile.damage;
                    if (critical)
                        damage *= 2.0f;
                    // A fire spell may give its caster buff 9.
                    if (owner &&
                        (owner == m_localPlayer ||
                         (!m_client && owner->m_entityData.hostilityType != HostilityPlayer)) &&
                        owner->hasRandomChance(0.25f) && !powered && projectile.projectileType == ProjectileMagic &&
                        projectile.element == ElementFire) {
                        Creature::Buff buff;
                        buff.type = BuffInstantFire;
                        buff.timeRemaining = 30000;
                        owner->setBuff(buff);
                        BuffPacket packet;
                        packet.sourceId = owner->m_id;
                        packet.targetId = owner->m_id;
                        packet.buff = buff;
                        outgoing->buffs.push_back(packet);
                        ServerUpdates::SoundPacket sound;
                        sound.sound = SoundUpgrade2;
                        sound.position = owner->m_entityData.position;
                        outgoing->sounds.push_back(sound);
                    }
                    // 2.2.18: a blast (the ring, the burst, the orb, the eruption) throws each foe away from
                    // where it went off, not along the flight.
                    plasma::Vector<3, float> thrown = push;
                    if (spellcraft::blast(projectile)) {
                        plasma::Vector<3, float> away(position - projectile.position);
                        away[2] = 0.0f;
                        if (away.squaredLength() > 0.01f)
                            away.normalize();
                        thrown = away * (projectile.knockback * 5.0f);
                        thrown[2] = projectile.knockback * 3.0f;
                    }
                    hit |= attackCreature(target, attacker, damage, critical, powered,
                                          (std::max)(projectile.knockback, spellcraft::stagger(projectile)),
                                          projectile.position, thrown, outgoing, &changedZones,
                                          projectile.projectileType == ProjectileMagic, 0, &*it, true);
                    if (projectile.slowedTime > target->m_entityData.slowedTime) // 2.2.19: the tremor slows
                        target->m_entityData.slowedTime = projectile.slowedTime;
                }
            }
            if (hit && projectile.projectileType != ProjectileCloud && attacker) {
                attacker->m_entityData.hitCombo++;
                attacker->onHit();
                attacker->m_entityData.timeSinceHit = 0;
            }
            // A water spell becomes a lingering healing cloud (2.2.19: not the light bolts of a bar; every
            // water heal, a bolt's or a cloud's, is scaled by the caster's mend where it heals: weak at first).
            if (projectile.projectileType == ProjectileMagic && projectile.element == ElementWater &&
                spellcraft::clouds(projectile)) {
                projectile.projectileType = ProjectileCloud;
                projectile.currentTime = projectile.powered ? 0 : UnpoweredWaterCloudInitialAgeMs;
                projectile.damage *= 0.05f; // (its heal is scaled by mend where it heals)
                projectile.sizeInBlocks = projectile.knockback * 5.0f + 5.0f;
                projectile.knockback = 0.0f;
                projectile.powered = 0;
            } else {
                spent.push_back(it);
            }
            break;
        }
    }
    for (std::list<std::list<BulletPacket>::iterator>::iterator it = spent.begin(); it != spent.end(); it++)
        m_projectiles.erase(*it);

    // A pet carrying its owner (ability 106) stays under it.
    for (std::map<long long, Creature *>::iterator it = m_creatures.begin(); it != m_creatures.end(); it++) {
        Creature *&creature = it->second;
        if (!creature)
            continue;
        long long &target = creature->m_opponentId;
        if (creatureByID(target) && 0.0f >= creatureByID(target)->m_entityData.hp)
            target = 0;
        Creature *pet = creature;
        if (pet->m_entityData.hostilityType != HostilityPet)
            continue;
        long long &ownerId = pet->m_entityData.ownerId;
        if (!mount_travel::carries(creatureByID(ownerId),*pet))
            continue;
        Creature *owner = creatureByID(ownerId);
        float &petHeight = pet->m_entityData.appearance.size[2];
        float &ownerHeight = owner->m_entityData.appearance.size[2];
        pet->m_drawnPosition = owner->m_drawnPosition + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                                                            0.0f, 0.0f, petHeight * 0.5f - ownerHeight * 0.5f + 0.01f));
        pet->m_drawnRotation = owner->m_drawnRotation;
        pet->m_entityData.position =
            owner->m_entityData.position + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(
                                               0.0f, 0.0f, petHeight * 0.5f - ownerHeight * 0.5f + 0.01f));
        pet->m_entityData.rotation = owner->m_entityData.rotation;
        pet->m_stepOffset = owner->m_stepOffset;
        pet->m_walkAmplitude = owner->m_walkAmplitude;
        pet->m_walkPhase = owner->m_walkPhase;
        pet->m_entityData.velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        pet->m_entityData.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    }

    timing.mark(6);
    // The zones whose items changed are saved and sent; the zones of the object and block changes take
    // note.
    for (std::set<Zone *>::iterator it = changedZones.begin(); it != changedZones.end(); it++) {
        (*it)->m_modified = true;
        outgoing->items.push_back(ServerUpdates::ItemListPacket(**it));
    }
    std::list<ServerUpdates::ZoneObjectPacket> &objects = outgoing->objects;
    for (std::list<ServerUpdates::ZoneObjectPacket>::iterator it = objects.begin(); it != objects.end(); it++) {
        ServerUpdates::ZoneObjectPacket &packet = *it;
        Zone *zone = this->zone(packet.key[0], packet.key[1]);
        if (zone)
            zone->m_objectsChanged = true;
    }
    for (std::set<Zone *>::iterator it = buildingZones.begin(); it != buildingZones.end(); it++)
        outgoing->buildings.push_back(ServerUpdates::BuildingListPacket(**it));
    std::list<ServerUpdates::BlockPacket> &blocks = outgoing->blocks;
    for (std::list<ServerUpdates::BlockPacket>::iterator it = blocks.begin(); it != blocks.end(); it++) {
        ServerUpdates::BlockPacket &change = *it;
        Zone *zone = this->zone(change.position[0] / BlocksPerZone, change.position[1] / BlocksPerZone);
        if (!zone) continue;
        if (sky::belongs(*zone,change.position[0],change.position[1],change.position[2]) ||
            omen::heldCell(*zone,change.position[0],change.position[1],change.position[2])) {
            auto prior=std::find_if(zone->m_blockChanges.begin(),zone->m_blockChanges.end(),
                [&](const Zone::CubeChange &v){return v.position==change.position;});
            if (prior!=zone->m_blockChanges.end()) { *prior=change;continue; }
        }
        zone->recordBlock(change);
    }
}

}
