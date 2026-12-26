#include "cube/VigilGoods.h"
#include "cube/VigilRuntime.h"
#include "cube/WollayScar.h"
#include "cube/CavernWorksites.h"
// Serializer reads and writes saved zones, region missions, monsters and client characters in a versioned format.
#include <algorithm>
#include <memory>
#include "cube/DefaultBlocks.h"
#include "cube/GuildSurveyFinds.h"
#include "cube/HamletGateYards.h"
#include "cube/Serializer.h"
#include "cube/QuickBelt.h"
#include "cube/MarketSaleBalance.h"
#include "cube/CropRipening.h"
#include "cube/MarketProduceDisplay.h"
#include "cube/BankCatchLog.h"
#include "cube/ZoneIdentity.h"
#include "cube/RegionalFreight.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/Zone.h"
#include "cube/WollayCrown.h"
#include "cube/Spawn.h"
#include "cube/WorldBlocks.h"
#include "cube/HouseDoors.h"
#include "cube/SkillTree.h"
#include "cube/Lifeways.h"
#include "cube/WollayPower.h"

namespace cube {
// A saved zone keeps the items dropped and the blocks changed in the last SavedZoneDays days (and
// those without a day) (anonymous: this file's own).
namespace {
enum {
    SavedZoneDays = 3,
    FarmCarryTag = 0x3146434e // NCF1, an optional suffix after the original market record
};
}

#include "ZoneIdentity.inl"

Serializer::Serializer(BytesIO *stream)
    : m_stream(stream),
      m_version(1),
      m_loadedVersion(0)
{}

namespace {
// Patch 752: gear goes by its own level, no longer by Alpha's power bands (twenty steps over the levels, each
// taking in more levels than the last). A traveler saved under the bands could wear anything of their own band,
// some of it levels above them, and keeps that: the band's top level is noted once (GLV1, a tagged block after
// the belt and before the lifeway record; a reader that does not know it steps over it by its length) and
// Creature::gearLevel lets them wear up to it. A traveler made since has 0 there.
constexpr unsigned GearLevelTag=0x31564c47; // "GLV1"
void writeGearLevel(BytesIO &stream,int proven) {
    const unsigned length=4;
    stream.write(&GearLevelTag,4);stream.write(&length,4);stream.write(&proven,4);
}
bool readGearLevel(BytesIO &stream,int &proven) {
    if(stream.size()-stream.m_offset<12)return false;
    const int begin=stream.m_offset;unsigned tag=0,length=0;
    stream.read(&tag,4);stream.read(&length,4);
    if(tag!=GearLevelTag || length!=4){stream.m_offset=begin;return false;}
    int value=0;stream.read(&value,4);
    proven=value<0?0:value>32767?32767:value;
    return true;
}
// The top level of the power band a level stood in (WollayPower.h); the last band had no top.
int bandTop(int level) {
    const int band=wollay::powerForLevel(level);
    return band>=20?32767:wollay::firstLevelForPower(band+1)-1;
}
void readCharacterJournal(BytesIO *stream,Creature *creature) {
    wollay::loadAtlas(*stream,creature->m_playerData->atlas);
    // Older characters end here. Reject incomplete trailers as a unit.
    if (stream->size()-stream->m_offset<8) return;
    unsigned signature=0, count=0;
    stream->read(&signature,4);
    stream->read(&count,4);
    if (signature!=0x31444e4c || count>125 || stream->size()-stream->m_offset<int(count)*8) return;
    for (unsigned i=0;i<count;++i) {
        int seed=0,land=0;
        stream->read(&seed,4); stream->read(&land,4);
        creature->m_playerData->exploredLands.emplace(seed,land);
    }
    // Each index refers to the sorted world list in this same character blob.
    // Historical saves end before this optional migration trailer. ARV1 meant
    // "checked" and was emitted even on a failed lookup. Only ARV2 records an
    // actual relocation, so an old failed candidate can be tested again.
    if (stream->size()-stream->m_offset<8) return;
    stream->read(&signature,4); stream->read(&count,4);
    const auto &positions=creature->m_playerData->worldPositions;
    if (signature!=0x32565241 || count>positions.size() || count>unsigned((stream->size()-stream->m_offset)/4)) return;
    auto world=positions.begin(); unsigned index=0;
    std::set<Creature::PlayerData::WorldPositions::key_type> checked;
    for (unsigned i=0;i<count;++i) {
        unsigned wanted=0; stream->read(&wanted,4);
        if (wanted<index || wanted>=positions.size()) return;
        while(index<wanted) {++index; ++world;}
        checked.insert(world->first); ++index; ++world;
    }
    creature->m_playerData->repairedLegacyArrivals.swap(checked);
    // Old characters end at ARV2. Read the entire optional book before
    // publishing any of its lengths, including its first-species XP markers.
    if(stream->size()-stream->m_offset<8) return;
    stream->read(&signature,4); stream->read(&count,4);
    angling::PersonalBests records{};
    if(signature!=angling::CatchBookTag || count!=records.size() ||
       stream->size()-stream->m_offset<int(count*sizeof(records[0]))) return;
    stream->read(records.data(),int(count*sizeof(records[0])));
    for(size_t i=0;i<records.size();++i)
        if(records[i] && !angling::validLength(int(i),records[i])) return;
    creature->m_playerData->bestFish=records;
    creature->m_playerData->recentSales.read(*stream);
    if (skill_tree::read(*stream, creature->m_playerData->skills)) {
        wollay::readPencil(*stream,creature->m_playerData->atlas);
        belt::read(*stream,creature->m_playerData->quickChoice,&creature->m_inventory);
        int proven=0;
        if(readGearLevel(*stream,proven))creature->m_playerData->provenGearLevel=proven;
        lifeway::read(*stream, creature->m_playerData->lifeways);
    }
}
bool completeItem(const Item &item) {
    return item.spiritCount>=0 && item.spiritCount<=Item::SpiritCapacity;
}
bool readCount(BytesIO &b,int &count,size_t stride) {
    return b.take(count) && count>=0 && size_t(count)<=size_t(b.size()-b.m_offset)/stride;
}
bool readName(BytesIO &b,std::string &name) {
    int length=0;
    if(!readCount(b,length,1))return false;
    if(length)name.assign(b.data()+b.m_offset,size_t(length));
    else name.clear();
    b.skip(length);return true;
}
}

void Serializer::loadCreature(Creature *creature) {tryLoadCreature(creature);}

bool Serializer::tryLoadCreature(Creature *creature)
{
    auto &b=*m_stream;
    Creature::EntityData body;
    body.hostilityType=HostilityPlayer;
    float riding=0.f;
    int unknown=0;
    if(!b.take(m_loadedVersion) || !b.take(body.position) || !b.take(body.rotation) || !b.take(body.hp) ||
       !b.take(body.xp) || !b.take(body.level) || !b.take(body.classType) || !b.take(body.specialization) ||
       !b.take(riding) || !b.take(unknown))return false;
    auto &e=body.equipment;
    for(Item *gear:{&e.head,&e.neck,&e.chest,&e.feet,&e.hands,&e.shoulder,&e.weaponLeft,&e.weaponRight,
                    &e.ringLeft,&e.ringRight,&e.lamp,&e.special,&e.pet})
        if(!b.take(*gear) || !completeItem(*gear))return false;
    int length=0;
    if(!readCount(b,length,1))return false;
    const int kept=(std::min)(length,int(sizeof(body.name))-1);
    if(kept)b.read(body.name,kept);
    body.name[kept]=0;b.skip(length-kept);

    auto player=std::make_unique<Creature::PlayerData>();
    if(!b.take(static_cast<Creature::CharacterStyle &>(*player)))return false;
    Inventory inventory;
    int tabs=0;
    if(!readCount(b,tabs,sizeof(int)))return false;
    // Grow as each tab is read. A short file never allocates its claimed total up front.
    for(int i=0;i<tabs;++i) {
        int count=0;
        if(!readCount(b,count,sizeof(ItemStack)))return false;
        inventory.m_inventoryTabs.emplace_back(size_t(count));
        auto &stacks=inventory.m_inventoryTabs.back();
        if(count)b.read(stacks.data(),int(size_t(count)*sizeof(ItemStack)));
        for(const auto &stack:stacks)
            if(stack.quantity<0 || (stack.quantity>0 && !completeItem(stack.item)))return false;
    }
    if(inventory.m_inventoryTabs.size()<InventoryTabCount)inventory.m_inventoryTabs.resize(InventoryTabCount);
    if(!b.take(inventory.m_copperBalance) || !b.take(inventory.m_platinumCoins))return false;
    int formulas=0;
    if(!readCount(b,formulas,sizeof(Item)))return false;
    for(int i=0;i<formulas;++i) {
        Item item;
        if(!b.take(item) || !completeItem(item))return false;
        player->knownFormulas.push_back(item);
    }
    int worlds=0;
    if(!readCount(b,worlds,2*sizeof(int)+sizeof(body.position)))return false;
    for(int i=0;i<worlds;++i) {
        int seed=0;std::string name;decltype(body.position) pos;
        if(!b.take(seed) || !readName(b,name) || !b.take(pos))return false;
        player->worldPositions[{seed,std::move(name)}]=pos;
    }
    int skillCount=0;
    if(!b.take(player->lastWorld.first) || !readName(b,player->lastWorld.second) ||
       !b.take(body.manaCubeCount) || !b.take(skillCount) || skillCount<0)return false;
    if(skillCount==11 && !b.take(body.skillLevels))return false;

    // Publish the base record only after every required field has arrived.
    fillAppearance(body.race,body.appearance,player.get());
    creature->reset();
    delete creature->m_playerData;creature->m_playerData=player.release();
    creature->m_entityData=body;creature->m_ridingStamina=riding;creature->unused119c=unknown;
    creature->m_inventory=std::move(inventory);
    // Patch 752: -1 until the journal's GLV1 block says otherwise, which marks a traveler saved under the bands.
    creature->m_playerData->provenGearLevel=-1;
    readCharacterJournal(&b,creature);
    if(creature->m_playerData->provenGearLevel<0)creature->m_playerData->provenGearLevel=bandTop(creature->m_entityData.level);
    skill_tree::afterLoad(*creature);
    return true;
}

void Serializer::loadMission(MissionState &mission)
{
    m_stream->read(&m_loadedVersion, sizeof(m_loadedVersion));
    m_stream->read(&mission.seed, sizeof(mission.seed));
    m_stream->read(&mission.kind, sizeof(mission.kind));
    m_stream->read(&mission.race, sizeof(mission.race));
    m_stream->read(&mission.level, sizeof(mission.level));
    m_stream->read(&mission.rarity, sizeof(mission.rarity));
    m_stream->read(&mission.progress, sizeof(mission.progress));
    m_stream->read(&mission.killCount, sizeof(mission.killCount));
    m_stream->read(&mission.targetKillCount, sizeof(mission.targetKillCount));
    m_stream->read(&mission.targetZone, sizeof(mission.targetZone));
}

void Serializer::loadMonster(MonsterState &monster)
{
    m_stream->read(&m_loadedVersion, sizeof(m_loadedVersion));
    m_stream->read(&monster.race, sizeof(monster.race));
    m_stream->read(&monster.level, sizeof(monster.level));
    m_stream->read(&monster.rarity, sizeof(monster.rarity));
    m_stream->read(&monster.zone, sizeof(monster.zone));
}

void Serializer::loadZone(World *world, Zone *zone)
{
    bank_catch::readFooter(*m_stream,*zone);
    zone_identity::Saved keyed;
    const bool hasKeys=identifiedZone(*zone) && zone_identity::decode(
        m_stream->m_data.data(),m_stream->m_data.size(),locationKey(*zone),bank_catch::Footer,keyed);
    // Short reads can leave record coordinates and item rotation unset.
    m_stream->read(&m_loadedVersion, sizeof(m_loadedVersion));
    int itemCount = 0;
    m_stream->read(&itemCount, sizeof(itemCount));
    std::vector<Zone::ZoneItem> items;
    std::vector<size_t> carried;
    for (int i = 0; i < itemCount; i++) {
        Zone::ZoneItem item;
        m_stream->read(&item.item, sizeof(item.item));
        m_stream->read(&item.position, sizeof(item.position));
        m_stream->read(&item.rotation, sizeof(item.rotation));
        m_stream->read(&item.scale, sizeof(item.scale));
        m_stream->read(&item.flags, sizeof(item.flags));
        m_stream->read(&item.dropTime, sizeof(item.dropTime));
        m_stream->read(&item.hiddenTimeRemaining, sizeof(item.hiddenTimeRemaining));
        m_stream->read(&item.dropDay, sizeof(item.dropDay));
        if(world->m_livingGeography && item.dropTime>1000 && wollay::farm::atProduceStand(item))item.dropTime=0;
        if(world->m_livingGeography && item.hiddenTimeRemaining>0 && wollay::farm::growingCrop(item))
            wollay::farm::advance(item,*world,0);
        if (item.dropDay >= world->m_day - SavedZoneDays || item.dropDay < 0) {
            // 2.2.22 moves only the old generated backyard harvests. Player drops and wild produce retain their state.
            if(item.flags==(1<<ZoneItemFlagGeneratedMaterial) && item.item.category==ItemCategoryMaterial) {
                const std::array<int,3> old{int(item.position[0]),int(item.position[1]),item.item.id};
                if(std::find(zone->m_oldFarmProduce.begin(),zone->m_oldFarmProduce.end(),old)!=zone->m_oldFarmProduce.end())continue;
            }
            if(item.flags & (1<<ZoneItemFlagCivicCargo))carried.push_back(items.size());
            items.push_back(item);
        }
    }
    for(const auto &crop:zone->m_items)if(crop.flags&(1<<ZoneItemFlagVillageCrop)) {
        const auto saved=std::find_if(items.begin(),items.end(),[&](const Zone::ZoneItem &item) {
            return (item.flags&(1<<ZoneItemFlagVillageCrop)) && item.item.id==crop.item.id &&
                   item.position[0].raw==crop.position[0].raw && item.position[1].raw==crop.position[1].raw;
        });
        if(saved==items.end())items.push_back(crop);
    }
    // A previous save can already own the surface loot list. Preserve those pickups and
    // introduce just the freshly generated floor materials once, upon upgrading that zone.
    if(m_loadedVersion<3 && zone->m_depthItemCount>0) {
        auto first=zone->m_items.begin()+zone->m_depthItemFirst;
        items.insert(items.end(),first,first+zone->m_depthItemCount);
    }
    if (items != zone->m_items) {
        zone->m_modified = true;
        zone->m_items = items;
    }
    int blockCount = 0;
    m_stream->read(&blockCount, sizeof(blockCount));
    for (int i = 0; i < blockCount; i++) {
        Zone::CubeChange change;
        m_stream->read(&change, sizeof(change));
        if ((change.day >= world->m_day - SavedZoneDays || change.day < 0) && zone->recordBlock(change))
            world->setBlock(change.position[0], change.position[1], change.position[2], change.block, zone);
    }
    if (blockCount > 0) {
        std::list<std::list<Zone::Plant>::iterator> unsupported;
        for (std::list<Zone::Plant>::iterator it = zone->m_plants.begin(); it != zone->m_plants.end(); ++it) {
            if ((it->flags & (1 << PlantFlagNeedsSupport)) &&
                !(world->getBlock(it->position[0], it->position[1], it->position[2] - 1, zone).type & BlockTypeMask))
                unsupported.push_back(it);
        }
        for (std::list<std::list<Zone::Plant>::iterator>::iterator it = unsupported.begin(); it != unsupported.end();
             ++it)
            zone->m_plants.erase(*it);
    }
    int spawnCount = 0;
    m_stream->read(&spawnCount, sizeof(spawnCount));
    if (spawnCount < 0 || spawnCount > (m_stream->size() - m_stream->m_offset) / (2 * sizeof(int)))
        return;
    bool oldCrown=m_loadedVersion==1 && zone->m_crownHomeCount>0;
    const int missingCrew=m_loadedVersion<4?zone->m_harborCrewCount:0;
    int generatedSpawns=int(zone->m_spawns.size())-missingCrew-zone->m_redWatch.count-(oldCrown ? zone->m_crownHomeCount : 0);
    // The new gallery and reservoir guards are the last generated spawns.
    // Older saves have the complete previous prefix. Compare it before the
    // other historical gaps so matching counts never shift a roaming pack.
    if(spawnCount<generatedSpawns) {
        int end=int(zone->m_spawns.size());
        while(end>0 && (zone->m_spawns[end-1]->creatureId>>48)==0x4741)--end;
        generatedSpawns-=int(zone->m_spawns.size())-end;
    }
    bool beforeDepths=m_loadedVersion<3 && zone->m_depthFixedCount && spawnCount==generatedSpawns-zone->m_depthFixedCount;
    const bool beforeCove=zone->m_lakeshoreSpawnCount>0 && spawnCount==generatedSpawns-zone->m_lakeshoreSpawnCount;
    // 2.2.10: a zone saved before its rare elites (RareElites.h) were appended to the base spawns.
    const bool beforeElites=!beforeDepths && !beforeCove && zone->m_eliteCount>0 &&
                            spawnCount==generatedSpawns-zone->m_eliteCount;
    // 2.2.16: a zone saved before its roaming wild groups (FoeDensity.inl) or a town floor's added beasts
    // (TownDepths.cpp addPopulation) were appended: the older timers skip that range.
    const bool beforeRoam=!beforeDepths && !beforeCove && !beforeElites && zone->m_roamCount>0 &&
                          spawnCount==generatedSpawns-zone->m_roamCount;
    const bool beforePacks=!beforeDepths && !beforeCove && !beforeElites && !beforeRoam && zone->m_floorPackCount>0 &&
                           spawnCount==generatedSpawns-zone->m_floorPackCount;
    // 2.2.39: a zone saved before its old people's ruin or gate (AncientLayers.h) appended its guardians last;
    // 2.2.40: likewise before a landmark's (WorldLandmarks.h) or the Endless Tower's (EndlessTower.h). Each tail's start is a save boundary.
    bool beforeAncients=false;
    if(!beforeDepths && !beforeCove && !beforeElites && !beforeRoam && !beforePacks)
        for(const int mark:{zone->m_ancientFirstSpawn,zone->m_landmarkFirstSpawn,zone->m_towerFirstSpawn,zone->m_wildPlaceFirstSpawn,zone->m_shoalFirstSpawn})
            if(mark>=0 && mark<int(zone->m_spawns.size()) &&
               spawnCount==generatedSpawns-(int(zone->m_spawns.size())-mark))beforeAncients=true;
    if (!hasKeys && (spawnCount == generatedSpawns || beforeDepths || beforeCove || beforeElites || beforeRoam || beforePacks || beforeAncients ||
        (zone->m_ecology.count && spawnCount==zone->m_ecology.first))) {
        for (int i = 0; i < spawnCount; i++) {
            int fixed=zone->m_baseSpawnCount-missingCrew-zone->m_redWatch.count-(beforeDepths?zone->m_depthFixedCount:beforeCove?zone->m_lakeshoreSpawnCount:0);
            int slot=oldCrown ? wollay::crownOldSpawnSlot(i,fixed,zone->m_crownHomeCount) : i;
            if(beforeElites && slot>=zone->m_eliteFirst) slot+=zone->m_eliteCount;
            if(beforeRoam && slot>=zone->m_roamFirst) slot+=zone->m_roamCount;
            if(beforePacks && slot>=zone->m_floorPackFirst) slot+=zone->m_floorPackCount;
            if(beforeDepths && slot>=zone->m_depthFixedFirst) slot+=zone->m_depthFixedCount;
            else if(beforeCove && slot>=zone->m_depthFixedFirst+zone->m_depthFixedCount-zone->m_lakeshoreSpawnCount)
                slot+=zone->m_lakeshoreSpawnCount;
            if(zone->m_redWatch.count && slot>=zone->m_redWatch.first)slot+=zone->m_redWatch.count;
            if(missingCrew && slot>=zone->m_harborCrewFirst)slot+=missingCrew;
            Spawn *s=zone->m_spawns[slot];
            m_stream->read(&s->respawnTimeRemaining, sizeof(s->respawnTimeRemaining));
            m_stream->read(&s->deathDay, sizeof(s->deathDay));
        }
    } else {
        // A changed depth cast can shift its own suffix. Plain pre-depth town slots
        // still have their original order in version 3/4 and can retain their timers.
        int consumed=0;
        if(!hasKeys && m_loadedVersion>=3 && identifiedZone(*zone))for(;consumed<spawnCount;++consumed) {
            int slot=consumed;
            if(zone->m_redWatch.count && slot>=zone->m_redWatch.first)slot+=zone->m_redWatch.count;
            if(missingCrew && slot>=zone->m_harborCrewFirst)slot+=missingCrew;
            if(slot>=zone->m_depthFixedFirst || slot>=int(zone->m_spawns.size()))break;
            auto *s=zone->m_spawns[slot];
            m_stream->read(&s->respawnTimeRemaining,sizeof(int));m_stream->read(&s->deathDay,sizeof(int));
        }
        m_stream->skip((spawnCount-consumed)*2*sizeof(int));
    }
    int objectCount = 0;
    m_stream->read(&objectCount, sizeof(objectCount));
    if (objectCount < 0 || objectCount > m_stream->size() - m_stream->m_offset) return;
    const int storedObjects=objectCount;
    objectCount=zone->m_shopSlots.currentCount(storedObjects);
    // 2.2.39: an old people's ruin or gate (AncientLayers.h) appends its objects after every older fixed
    // object (and anything appended after it follows): the prefixes below are recognised without that
    // tail, and a zone saved since reads it too.
    // 2.2.40: a landmark's, the sky reaches' and the Endless Tower's objects follow it the same way; a save made between
    // two of these generators (a tail's start) reads too.
    const int objectsNow=int(zone->m_objects.size());
    // A pitched camp follows the fixed world objects and is saved separately. A save made
    // between any two fixed generators has the same prefix whether a tent is up or packed.
    const int fixedEnd=zone->m_travelCampBase<0?objectsNow:std::min(zone->m_travelCampBase,objectsNow);
    // The reservoir follows the gallery fittings and landing finds.
    // Accept saves written before these tails, without shifting earlier slots.
    int beforeGalleries=fixedEnd;
    while(beforeGalleries>0 && zone->m_objects[beforeGalleries-1].unused38==0x52535652)--beforeGalleries;
    while(beforeGalleries>0 && zone->m_objects[beforeGalleries-1].unused38==0x47416c79)--beforeGalleries;
    int beforeLandings=beforeGalleries;
    while(beforeLandings>0 && guild::landingFind(zone->m_objects[beforeLandings-1].unused38))--beforeLandings;
    const int tailMarks[]={beforeGalleries,beforeLandings,zone->m_ancientFirstObject,zone->m_landmarkFirstObject,zone->m_reachFirstObject,zone->m_towerFirstObject,zone->m_wildPlaceFirstObject};
    int fixedAll=fixedEnd;
    bool savedWithTail=false;
    for(const int mark:tailMarks) {
        if(mark<0 || mark>=fixedEnd) continue;
        fixedAll=std::min(fixedAll,mark);
        if(objectCount==mark || objectCount==fixedEnd)savedWithTail=true;
    }
    // 2.2.16: the house doors (HouseDoors.h) are the last fixed objects; every older prefix below is
    // recognised on the objects before them, and a zone saved before the doors reads all but those.
    // 2.2.224: the dungeon points of interest's fixtures (DungeonPoi.inl) follow the expedition's; a save made before
    // them reads its prefix.
    int beforePoi=fixedAll;
    while(beforePoi>0 && town_depths::poiFixture(zone->m_objects[beforePoi-1].unused38))--beforePoi;
    int beforeExpedition=beforePoi;
    while(beforeExpedition>0 && town_depths::expeditionFixture(zone->m_objects[beforeExpedition-1].unused38))--beforeExpedition;
    int beforeWorksites=beforeExpedition;
    while(beforeWorksites>0 && town_depths::worksiteTail(zone->m_objects[beforeWorksites-1].unused38))--beforeWorksites;
    const int doorTail=house_doors::tail(zone->m_objects,beforeWorksites);
    const int fixedCount=beforeWorksites-doorTail;
    const int originalObjects=fixedCount-(oldCrown ? zone->m_crownHomeCount : 0);
    // These furnishings were appended in chronological order after the native
    // and town-dungeon objects. Recognize each exact older fixed prefix.
    int beforeYards=fixedCount;
    while(beforeYards>0 && wollay::gateYardFixture(zone->m_objects[beforeYards-1].unused38)) --beforeYards;
    const int originalBeforeYards=originalObjects-(fixedCount-beforeYards);
    int beforeFreight=beforeYards;
    while(beforeFreight>0 && freight::fixture(zone->m_objects[beforeFreight-1].unused38)) --beforeFreight;
    const int freightCount=beforeYards-beforeFreight;
    const int preCove=beforeFreight-zone->m_lakeshoreFurniture;
    int firstSurvey=preCove;
    while(firstSurvey>0 && guild::surveyFind(zone->m_objects[firstSurvey-1].unused38)) --firstSurvey;
    const int beforeSurvey=originalObjects-(fixedCount-firstSurvey);
    const int beforeFossil=beforeSurvey-(zone->m_sleepingHill.fossil>=0 ? 1 : 0);
    const int beforeHearth=beforeFossil-(zone->m_innHearthSlot>=0 ? 1 : 0);
    const bool beforeDepthsObjects=m_loadedVersion<3 && objectCount==beforeHearth-zone->m_depthObjectCount;
    // 2.2.15: a zone saved before the ward forge's customization bench, the last fixed object.
    const bool beforeBench=!oldCrown && zone->m_benchSlot>=0 && zone->m_benchSlot==fixedCount-1 && objectCount==fixedCount-1;
    const auto *rawFlags=reinterpret_cast<const unsigned char*>(m_stream->m_data.data()+m_stream->m_offset);
    zone_identity::Legacy legacy;
    if(!hasKeys && identifiedZone(*zone) && m_loadedVersion>=3)
        legacy=legacyExpedition(*zone,rawFlags,storedObjects,beforeExpedition,fixedAll);
    if(hasKeys) {
        m_stream->skip(storedObjects);
        restoreIdentities(*zone,keyed);
    } else if(legacy.prefix>=0) {
        // Stored signal bytes belong to their global floor ledger. Never copy them onto a chest or door.
        const int trusted=legacy.exactPrefix?beforeExpedition:std::min(zone->m_depthObjectFirst,beforeExpedition);
        int offset=0;
        zone->m_shopSlots.visit(trusted,[&](int i) {
            if(i>=0 && offset<legacy.prefix)zone->m_objects[i].active=rawFlags[offset];
            ++offset;
        });
        for(int i=beforeExpedition;i<fixedAll;++i){
            auto &o=zone->m_objects[i];const int tag=o.unused38;
            if(town_depths::expeditionFixture(tag) && (tag&255)==12 && legacy.chest[(tag>>8)&15]>=0)
                o.active=static_cast<unsigned char>(legacy.chest[(tag>>8)&15]);
        }
        m_stream->skip(storedObjects);
    } else if (objectCount==originalObjects+doorTail+(beforeExpedition-beforeWorksites) || objectCount==originalObjects+doorTail+(fixedAll-beforeWorksites) ||
        objectCount==originalObjects+doorTail+(beforePoi-beforeWorksites) || objectCount==originalObjects+doorTail || objectCount==originalObjects || beforeBench || objectCount==originalBeforeYards || objectCount==originalBeforeYards-freightCount || objectCount==originalBeforeYards-freightCount-zone->m_lakeshoreFurniture || objectCount==beforeSurvey || objectCount==beforeFossil ||
        objectCount==beforeHearth || beforeDepthsObjects || savedWithTail) {
        int remaining=storedObjects;
        zone->m_shopSlots.visit(objectCount,[&](int i) {
            if(remaining<=0)return;
            if(i>=0)m_stream->read(&zone->m_objects[i].active,sizeof(zone->m_objects[i].active));
            else m_stream->skip(1);
            --remaining;
        });
        if(remaining>0)m_stream->skip(remaining);
    } else {
        // Version 1.0 stores flags by slot without coordinates. District changes
        // can reorder the generated objects. Preserve Alpha's mismatch handling.
        m_stream->skip(storedObjects * sizeof(zone->m_objects[0].active));
    }
    // Saved object flags are positional. An old slot may now hold a
    // different door. Resolve locks from the world ledger before the first
    // zone snapshot goes out to a joining player.
    if(world && world->m_vigil && !world->m_client) {
        for(auto &o:zone->m_objects) {
            if(!vigil::fixture(o.unused38))continue;
            const int k=vigil::slot(o.unused38);
            if(k==vigil::BasinDoor)o.active=!vigil::defeated(*world,2);
            else if(k>=vigil::Gate && k<vigil::Gate+vigil::Roads)
                o.active=!(world->m_vigil->record.gates&vigil::bit(k-vigil::Gate));
        }
    }
    const int beforeMarket=m_stream->m_offset;
    if(wollay::loadMarketStock(*m_stream,zone->m_market)) {
        zone->m_modified=true;
        if(world && !world->m_client && world->m_database.isOpen())
            market_sale::restore(world->m_database,zone->m_position[0],zone->m_position[1],zone->m_market);
    }
    else m_stream->m_offset=beforeMarket; // Empty markets do not write a header.
    if(!carried.empty()) {
        int tag=0,count=0;
        m_stream->read(&tag,sizeof(tag));m_stream->read(&count,sizeof(count));
        bool valid=tag==FarmCarryTag && count==int(carried.size()) &&
                   size_t(m_stream->size()-m_stream->m_offset)/sizeof(unsigned)>=carried.size();
        std::vector<unsigned> keys;
        if(valid) {
            keys.resize(carried.size());
            m_stream->read(keys.data(),int(keys.size()*sizeof(unsigned)));
            valid=std::all_of(keys.begin(),keys.end(),[](unsigned key){return (key&0x80000000u)!=0;});
        }
        for(size_t j=0;j<carried.size();++j) {
            auto &crop=zone->m_items[carried[j]];
            if(valid)crop.spawnKey=keys[j];
            else crop.flags &= ~(1<<ZoneItemFlagCivicCargo); // Keep the original pickup in place.
        }
        zone->m_modified=true;
    }
}

void Serializer::saveCreature(Creature *creature)
{
    m_stream->write(&m_version, sizeof(m_version));
    m_stream->write(&creature->m_entityData.position, sizeof(creature->m_entityData.position));
    m_stream->write(&creature->m_entityData.rotation, sizeof(creature->m_entityData.rotation));
    m_stream->write(&creature->m_entityData.hp, sizeof(creature->m_entityData.hp));
    m_stream->write(&creature->m_entityData.xp, sizeof(creature->m_entityData.xp));
    m_stream->write(&creature->m_entityData.level, sizeof(creature->m_entityData.level));
    m_stream->write(&creature->m_entityData.classType, sizeof(creature->m_entityData.classType));
    m_stream->write(&creature->m_entityData.specialization, sizeof(creature->m_entityData.specialization));
    m_stream->write(&creature->m_ridingStamina, sizeof(creature->m_ridingStamina));
    m_stream->write(&creature->unused119c, sizeof(creature->unused119c));
    m_stream->write(&creature->m_entityData.equipment.head, sizeof(creature->m_entityData.equipment.head));
    m_stream->write(&creature->m_entityData.equipment.neck, sizeof(creature->m_entityData.equipment.neck));
    m_stream->write(&creature->m_entityData.equipment.chest, sizeof(creature->m_entityData.equipment.chest));
    m_stream->write(&creature->m_entityData.equipment.feet, sizeof(creature->m_entityData.equipment.feet));
    m_stream->write(&creature->m_entityData.equipment.hands, sizeof(creature->m_entityData.equipment.hands));
    m_stream->write(&creature->m_entityData.equipment.shoulder, sizeof(creature->m_entityData.equipment.shoulder));
    auto baseLeft=creature->m_entityData.equipment.weaponLeft;
    vigil::goods::unwork(baseLeft);
    m_stream->write(&baseLeft, sizeof(creature->m_entityData.equipment.weaponLeft));
    auto baseRight=creature->m_entityData.equipment.weaponRight;
    vigil::goods::unwork(baseRight);
    m_stream->write(&baseRight,
                    sizeof(creature->m_entityData.equipment.weaponRight));
    m_stream->write(&creature->m_entityData.equipment.ringLeft, sizeof(creature->m_entityData.equipment.ringLeft));
    m_stream->write(&creature->m_entityData.equipment.ringRight, sizeof(creature->m_entityData.equipment.ringRight));
    m_stream->write(&creature->m_entityData.equipment.lamp, sizeof(creature->m_entityData.equipment.lamp));
    m_stream->write(&creature->m_entityData.equipment.special, sizeof(creature->m_entityData.equipment.special));
    m_stream->write(&creature->m_entityData.equipment.pet, sizeof(creature->m_entityData.equipment.pet));

    int nameLength = (int)strnlen(creature->m_entityData.name,sizeof(creature->m_entityData.name)-1);
    m_stream->write(&nameLength, sizeof(nameLength));
    m_stream->write(creature->m_entityData.name, nameLength);
    m_stream->write(static_cast<const Creature::CharacterStyle *>(creature->m_playerData),
                    sizeof(Creature::CharacterStyle));

    const auto &bag=creature->m_inventory;
    const auto &tabs=bag.m_inventoryTabs;
    const int carried=bag.m_cursor.quantity>0 && bag.m_cursor.item.category!=ItemCategoryNone?bag.itemTab(bag.m_cursor.item):-1;
    const int numTabs=(std::max)(int(tabs.size()),carried+1);
    m_stream->write(&numTabs,sizeof(numTabs));
    for(int i=0;i<numTabs;++i) {
        const std::vector<ItemStack> *slots=i<int(tabs.size())?&tabs[i]:nullptr;
        std::vector<ItemStack> snapshot;
        if(i==carried) {
            if(slots)snapshot=*slots;
            auto free=std::find_if(snapshot.begin(),snapshot.end(),[](const ItemStack &s){return s.quantity==0;});
            if(free==snapshot.end())snapshot.push_back(bag.m_cursor);else *free=bag.m_cursor;
            slots=&snapshot;
        }
        if(slots&&std::any_of(slots->begin(),slots->end(),[](const ItemStack &slot){
            return vigil::goods::personal(slot.item)||vigil::goods::worked(slot.item);
        })) {
            if(slots!=&snapshot)snapshot=*slots;
            for(auto &slot:snapshot) {
                if(vigil::goods::personal(slot.item))slot=ItemStack{};
                else vigil::goods::unwork(slot.item);
            }
            slots=&snapshot;
        }
        const int count=slots?int(slots->size()):0;
        m_stream->write(&count,sizeof(count));
        if(count)m_stream->write(slots->data(),count*sizeof(ItemStack));
    }
    m_stream->write(&creature->m_inventory.m_copperBalance, sizeof(creature->m_inventory.m_copperBalance));
    m_stream->write(&creature->m_inventory.m_platinumCoins, sizeof(creature->m_inventory.m_platinumCoins));

    int numFormulas = (int)creature->m_playerData->knownFormulas.size();
    m_stream->write(&numFormulas, sizeof(numFormulas));
    for (std::list<Item>::const_iterator it = creature->m_playerData->knownFormulas.begin();
         it != creature->m_playerData->knownFormulas.end(); ++it)
        m_stream->write(&*it, sizeof(*it));

    int numWorlds = (int)creature->m_playerData->worldPositions.size();
    m_stream->write(&numWorlds, sizeof(numWorlds));
    for (Creature::PlayerData::WorldPositions::const_iterator it = creature->m_playerData->worldPositions.begin();
         it != creature->m_playerData->worldPositions.end(); ++it) {
        int seed = it->first.first;
        std::string name = it->first.second;
        m_stream->write(&seed, sizeof(seed));
        int length = (int)name.size();
        m_stream->write(&length, sizeof(length));
        m_stream->write(name.c_str(), length);
        m_stream->write(&it->second, sizeof(it->second));
    }
    int seed = creature->m_playerData->lastWorld.first;
    std::string name = creature->m_playerData->lastWorld.second;
    m_stream->write(&seed, sizeof(seed));
    int length = (int)name.size();
    m_stream->write(&length, sizeof(length));
    m_stream->write(name.c_str(), length);
    m_stream->write(&creature->m_entityData.manaCubeCount, sizeof(creature->m_entityData.manaCubeCount));
    int skillCount = 11;
    m_stream->write(&skillCount, sizeof(skillCount));
    m_stream->write(creature->m_entityData.skillLevels, sizeof(creature->m_entityData.skillLevels));
    wollay::saveAtlas(*m_stream,creature->m_playerData->atlas);
    const unsigned signature=0x31444e4c, count=unsigned(creature->m_playerData->exploredLands.size());
    m_stream->write(&signature,4); m_stream->write(&count,4);
    for (auto &land : creature->m_playerData->exploredLands) {
        m_stream->write(&land.first,4); m_stream->write(&land.second,4);
    }
    unsigned index=0;
    std::vector<unsigned> checked;
    for (const auto &p:creature->m_playerData->worldPositions) {
        if (creature->m_playerData->repairedLegacyArrivals.count(p.first)) checked.push_back(index);
        ++index;
    }
    const unsigned arrivalTag=0x32565241, repairedCount=unsigned(checked.size());
    m_stream->write(&arrivalTag,4); m_stream->write(&repairedCount,4);
    if(repairedCount) m_stream->write(checked.data(),int(repairedCount)*4);
    const auto &records=creature->m_playerData->bestFish;
    // 2.2.18: a skill book (always present once a character is loaded) needs the two blocks before it,
    // so they are written even when empty (an empty catch book and sales list read back as empty).
    // 2.2.39: the lifeway trailer follows the skill book, so a character with one (a mortal oath sworn on
    // the creation screen) writes the blocks before it too; a level-1 book with no ranks reads back as none.
    const bool lifewayKept=lifeway::worthSaving(creature->m_playerData->lifeways);
    const bool pencilKept=wollay::hasPencil(creature->m_playerData->atlas);
    const bool beltKept=creature->m_playerData->quickChoice.category==ItemCategoryConsumable;
    // Patch 752: the gear level block is written for every loaded or new traveler (it is what tells a traveler
    // of the level rule from one saved under the power bands), so the blocks before it are too.
    const bool gearKept=creature->m_playerData->provenGearLevel>=0;
    const bool book=creature->m_playerData->skills.present || lifewayKept || pencilKept || beltKept || gearKept;
    if (book || !creature->m_playerData->recentSales.recent.empty() || std::any_of(records.begin(),records.end(),[](unsigned short cm){return cm!=0;})) {
        const unsigned tag=angling::CatchBookTag, species=unsigned(records.size());
        m_stream->write(&tag,4); m_stream->write(&species,4);
        m_stream->write(records.data(),int(species*sizeof(records[0])));
    }
    if (book || !creature->m_playerData->recentSales.recent.empty()) creature->m_playerData->recentSales.write(*m_stream);
    if (book) skill_tree::write(*m_stream, creature->m_playerData->skills);
    if (pencilKept) wollay::writePencil(*m_stream,creature->m_playerData->atlas);
    if (beltKept) belt::write(*m_stream,creature->m_playerData->quickChoice);
    if (gearKept) writeGearLevel(*m_stream,creature->m_playerData->provenGearLevel);
    if (lifewayKept) lifeway::write(*m_stream, creature->m_playerData->lifeways);
}

void Serializer::saveMission(const MissionState &mission)
{
    m_stream->write(&m_version, sizeof(m_version));
    m_stream->write(&mission.seed, sizeof(mission.seed));
    m_stream->write(&mission.kind, sizeof(mission.kind));
    m_stream->write(&mission.race, sizeof(mission.race));
    m_stream->write(&mission.level, sizeof(mission.level));
    m_stream->write(&mission.rarity, sizeof(mission.rarity));
    m_stream->write(&mission.progress, sizeof(mission.progress));
    m_stream->write(&mission.killCount, sizeof(mission.killCount));
    m_stream->write(&mission.targetKillCount, sizeof(mission.targetKillCount));
    m_stream->write(&mission.targetZone, sizeof(mission.targetZone));
}

void Serializer::saveMonster(const MonsterState &monster)
{
    m_stream->write(&m_version, sizeof(m_version));
    m_stream->write(&monster.race, sizeof(monster.race));
    m_stream->write(&monster.level, sizeof(monster.level));
    m_stream->write(&monster.rarity, sizeof(monster.rarity));
    m_stream->write(&monster.zone, sizeof(monster.zone));
}

void Serializer::saveZone(const Zone *zone)
{
    std::vector<unsigned> farmKeys;
    int zoneVersion=zone->m_depthTownX>=0 ? 3 : (zone->m_crownHomeCount ? 2 : m_version);
    if(zone->m_harborCrewCount)zoneVersion=4;
    m_stream->write(&zoneVersion,sizeof(zoneVersion));
    if (zone->m_modified) {
        auto underground=[&](const Zone::ZoneItem &it){
            return zone->m_scarInstance && wollay::inDeepScar(*zone,int(it.position[0]),int(it.position[1]),int(it.position[2]));
        };
        int itemCount = int(zone->m_items.size());
        if(zone->m_scarInstance)for(const auto &it:zone->m_items)itemCount-=underground(it);
        m_stream->write(&itemCount, sizeof(itemCount));
        for (std::vector<Zone::ZoneItem>::const_iterator it = zone->m_items.begin(); it != zone->m_items.end(); ++it) {
            if(underground(*it))continue;
            m_stream->write(&it->item, sizeof(it->item));
            m_stream->write(&it->position, sizeof(it->position));
            m_stream->write(&it->rotation, sizeof(it->rotation));
            m_stream->write(&it->scale, sizeof(it->scale));
            m_stream->write(&it->flags, sizeof(it->flags));
            m_stream->write(&it->dropTime, sizeof(it->dropTime));
            m_stream->write(&it->hiddenTimeRemaining, sizeof(it->hiddenTimeRemaining));
            m_stream->write(&it->dropDay, sizeof(it->dropDay));
            if(it->flags & (1<<ZoneItemFlagCivicCargo))farmKeys.push_back(it->spawnKey);
        }
    } else {
        int itemCount = 0;
        m_stream->write(&itemCount, sizeof(itemCount));
    }
    int recordCount = int(zone->m_blockChanges.size());
    if(zone->m_scarInstance) {
        auto buried=[&](const Zone::CubeChange &block){
            return wollay::inDeepScar(*zone,block.position[0],block.position[1],block.position[2]);
        };
        for(const auto &block:zone->m_blockChanges)recordCount-=buried(block);
        m_stream->write(&recordCount,sizeof(recordCount));
        for(const auto &block:zone->m_blockChanges)if(!buried(block))m_stream->write(&block,sizeof(block));
    } else {
        m_stream->write(&recordCount,sizeof(recordCount));
        if(recordCount)m_stream->write(zone->m_blockChanges.data(),recordCount*sizeof(Zone::CubeChange));
    }
    // Night-watch timers live in the settlement ledger. Keep the native roster
    // byte-compatible with worlds made before a watch stood at this gate.
    int spawnCount = (int)zone->m_spawns.size()-zone->m_redWatch.count-zone->m_scarPeopleCount;
    m_stream->write(&spawnCount, sizeof(spawnCount));
    for (int i=0;i<int(zone->m_spawns.size());++i) {
        if(i>=zone->m_scarPeopleFirst && i<zone->m_scarPeopleFirst+zone->m_scarPeopleCount)continue;
        if(i>=zone->m_redWatch.first && i<zone->m_redWatch.first+zone->m_redWatch.count)continue;
        m_stream->write(&zone->m_spawns[i]->respawnTimeRemaining, sizeof(zone->m_spawns[i]->respawnTimeRemaining));
        m_stream->write(&zone->m_spawns[i]->deathDay, sizeof(zone->m_spawns[i]->deathDay));
    }
    int count = zone->m_travelCampBase >= 0 ? zone->m_travelCampBase : int(zone->m_objects.size());
    // The pump and its fittings follow all original persistent fixed slots. Their
    // one changing condition is covered by the signed cave record on restore.
    if(zone->m_countryFirstObject>=0)count=(std::min)(count,zone->m_countryFirstObject);
    if(zone->m_townLifeFirst>=0)count=(std::min)(count,zone->m_townLifeFirst);
    if(zone->m_pumpIndex>=0)count=(std::min)(count,zone->m_pumpIndex);
    const int surface=zone->m_shopSlots.storedCount(count)-zone->m_scarStationsCount;
    m_stream->write(&surface,sizeof(surface));
    zone->m_shopSlots.visit(count,[&](int i) {
        if(i>=0 && i>=zone->m_scarStationsFirst && i<zone->m_scarStationsFirst+zone->m_scarStationsCount)return;
        const unsigned char active=i>=0?zone->m_objects[i].active:static_cast<unsigned char>(StaticObjectActive);
        m_stream->write(&active,sizeof(active));
    });
    wollay::saveMarketStock(*m_stream,zone->m_market);
    if(!farmKeys.empty()) {
        // Actor IDs and their reservations belong to a session. This household key
        // follows the same physical piece of produce across an unload.
        const int tag=FarmCarryTag,count=int(farmKeys.size());
        m_stream->write(&tag,sizeof(tag));m_stream->write(&count,sizeof(count));
        m_stream->write(farmKeys.data(),int(farmKeys.size()*sizeof(unsigned)));
    }
    writeIdentities(*m_stream,*zone,count);
    bank_catch::writeFooter(*m_stream,*zone);
}

}
