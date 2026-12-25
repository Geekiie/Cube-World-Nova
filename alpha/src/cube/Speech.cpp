#include "cube/WollayCrown.h"
#include "cube/WorldDimensions.h"
#include "cube/WollayLands.h"
#include "cube/SettlementTier.h"
// Speech generates dialogs from dictionary text and world context.
#include "cube/Speech.h"
#include "cube/DefaultBlocks.h"
#include "cube/World.h"
#include "cube/BytesIO.h"
#include "cube/Item.h"
#include "cube/RaceIds.h"
#include <cstdlib>
#define PUGIXML_WCHAR_MODE
#include <pugixml.hpp>
#include <sstream>

#include "MoonGoods.h"
#include "cube/Spawn.h"
namespace cube {
// The random dialogs' choices (anonymous: this file's own): five vendor wares, eleven monsters,
// the dialogs random:1.. random:30; and the influence below which a scenery record does not name
// the landscape.
namespace {
enum {
    VendorItemChoices = 5
};
enum {
    RandomMonsterChoices = 11
};
enum {
    RandomDialogCount = 30
};
}

Speech::Speech()
{
    pugi::xml_document document;
    Database database;
    database.openArchive("data4.db");
    BytesIO bytes;
    database.read("dict_en.xml", bytes);
    bytes.descramble();
    if (bytes.size() > 0) {
        if (document.load_buffer(bytes.m_data.empty() ? 0 : &bytes.m_data[0], bytes.size())) {
            pugi::xml_node root = document.first_child();
            for (pugi::xml_node_iterator element = root.begin(); element != root.end(); element++) {
                std::wstring name = element->name();
                std::wstring key = element->attribute(L"key").value();
                if (!key.empty()) {
                    if (name == L"name") {
                        Name entry;
                        for (pugi::xml_node_iterator child = element->begin(); child != element->end(); child++) {
                            if (child->name() && child->child_value()) {
                                entry.forms[child->name()] = child->child_value();
                            }
                        }
                        if (element->attribute(L"tags")) {
                            std::wstringstream tags(element->attribute(L"tags").value());
                            while (tags.good()) {
                                std::wstring tag;
                                tags >> tag;
                                if (!tag.empty())
                                    entry.tags.push_back(tag);
                            }
                        }
                        m_names[key] = entry;
                    }
                    if (name == L"sentence")
                        m_sentences[key] = element->child_value();
                    if (name == L"landscape") {
                        m_landscapeNormal[key] = element->child(L"normal").child_value();
                        m_landscapeIn[key] = element->child(L"in").child_value();
                        m_landscapeTo[key] = element->child(L"to").child_value();
                        m_landscapeThe[key] = element->child(L"the").child_value();
                    }
                    if (name == L"quest") {
                        Quest *quest = new Quest();
                        m_quests[key] = quest;
                        for (pugi::xml_node_iterator child = element->begin(); child != element->end(); child++) {
                            if (child->name() && child->child_value())
                                quest->texts[child->name()].parse(child->child_value());
                        }
                    }
                    if (name == L"speech") {
                        m_speech[key] = new QuestText();
                        m_speech[key]->parse(element->child_value());
                    }
                }
            }
        }
    }
    m_expressionKeys[TalkTest1] = L"talk:test:1";
    m_expressionKeys[TalkTest2] = L"talk:test:2";
    m_expressionKeys[PetFood] = L"talk:test:3";
    m_expressionKeys[Explored] = L"talk:test:4";
    m_expressionKeys[KillTest] = L"kill:test";
    m_expressionKeys[CreatureStrong] = L"creature:strong";
    m_expressionKeys[CreatureStupid] = L"creature:stupid";
    m_expressionKeys[CreatureClever] = L"creature:clever";
    m_expressionKeys[TakeCare1] = L"takecare:1";
    m_expressionKeys[TakeCare2] = L"takecare:2";
    m_expressionKeys[TakeCare3] = L"takecare:3";
    m_expressionKeys[TakeCare4] = L"takecare:4";
}

Speech::~Speech()
{
    for (std::map<std::wstring, Quest *>::iterator it = m_quests.begin(); it != m_quests.end(); ++it) {
        delete it->second;
    }
    for (std::map<std::wstring, QuestText *>::iterator it = m_speech.begin(); it != m_speech.end(); ++it) {
        delete it->second;
    }
}

// The styles' colours are RGBA.
bool Speech::generate(std::vector<Dialog> &dialogs, QuestText *text, QuestTextNode *node,
                      const std::set<std::wstring> &tags, const std::map<std::wstring, std::wstring> &variables)
{
    if (!node)
        return true;

    // The alpha searches the accumulated conditions but does not use the results.
    if (!node->allConditions.empty()) {
        for (std::set<std::wstring>::iterator it = node->allConditions.begin(); it != node->allConditions.end(); ++it) {
            tags.find(*it);
        }
    }
    bool conditional = false;
    if (!node->conditions.empty()) {
        bool met = false;
        for (std::set<std::wstring>::iterator it = node->conditions.begin(); it != node->conditions.end(); ++it) {
            if (tags.find(*it) != tags.end())
                met = true;
        }
        if (!met)
            return true;
        conditional = true;
    }

    if (!node->word.empty()) {
        if (node->word == L"%") {
            dialogs.push_back(Dialog());
        } else {
            plasma::Vector<4, float> color(1.0f, 1.0f, 1.0f, 1.0f);
            if (node->parent) {
                for (std::set<std::wstring>::iterator it = node->parent->styles.begin();
                     it != node->parent->styles.end(); ++it) {
                    if (*it == L"$creature")
                        color = plasma::Vector<4, float>(1.0f, 0.3f, 0.3f, 1.0f);
                    if (*it == L"$name")
                        color = plasma::Vector<4, float>(0.6f, 0.3f, 1.0f, 1.0f);
                    if (*it == L"$item")
                        color = plasma::Vector<4, float>(0.3f, 0.3f, 1.0f, 1.0f);
                    if (*it == L"$object")
                        color = plasma::Vector<4, float>(1.0f, 0.5f, 0.3f, 1.0f);
                    if (*it == L"$zone")
                        color = plasma::Vector<4, float>(0.3f, 1.0f, 0.3f, 1.0f);
                    if (*it == L"$stress")
                        color = plasma::Vector<4, float>(0.6f, 0.3f, 1.0f, 1.0f);
                    if (*it == L"$number")
                        color = plasma::Vector<4, float>(0.3f, 1.0f, 0.3f, 1.0f);
                }
            }
            if (node->word[0] == L'@') {
                std::map<std::wstring, std::wstring>::const_iterator it = variables.find(node->word);
                if (it != variables.end())
                    dialogs.back().write(it->second, color);
            } else {
                dialogs.back().write(node->word, color);
            }
        }
    }
    for (std::list<QuestTextNode *>::iterator it = node->children.begin(); it != node->children.end(); ++it) {
        if (!generate(dialogs, text, *it, tags, variables))
            break;
    }
    return !conditional;
}

void Speech::generateDialogs(const std::wstring &key, const Context *context, std::vector<Dialog> &dialogs)
{
    std::set<std::wstring> tags;
    std::map<std::wstring, std::wstring> variables;
    if (context) {
        tags = context->tags;
        variables = context->variables;
    }
    QuestText *text = m_speech[key];
    if (text) {
        if (dialogs.empty())
            dialogs.push_back(Dialog());
        generate(dialogs, text, text->m_root, tags, variables);
    }
}

void Speech::generateQuest(World *world, int expression, const plasma::Vector<3, int> &location,
                           std::vector<Dialog> &dialogs)
{
    srand(location[2]);
    Region::Record *scenery =
        world->getRecord(location[0] / ZonesPerSceneryRecord, location[1] / ZonesPerSceneryRecord);
    if (expression == Explored && scenery && scenery->kind != Region::Record::SceneryNone) {
        Context context;
        world->addScenery(L"scenery", scenery, context);
        generateDialogs(L"explored", &context, dialogs);
    } else if (expression == PetFood) {
        // The code divides by zero if the world's race table is empty.
        int race = world->m_petFoodRaces[rand() % world->m_petFoodRaces.size()];
        Context context;
        world->addCreature(L"creature", race, 0, 0, context);
        Item food;
        food.category = ItemCategoryPetFood;
        food.id = race;
        world->addItem(L"food", food, context);
        generateDialogs(L"petfood", &context, dialogs);
    } else {
        Context context;
        switch (rand() % VendorItemChoices) {
        case 0: {
            Item item;
            item.category = ItemCategoryMaterial;
            item.id = MaterialItemFlask;
            world->addItem(L"itemvendoritem", item, context);
            break;
        }
        case 1: {
            Item item;
            item.category = ItemCategoryLamp;
            item.material = ItemMaterialIron;
            world->addItem(L"itemvendoritem", item, context);
            break;
        }
        case 2: {
            Item item;
            item.category = ItemCategorySpecial;
            item.id = SpecialItemHangGlider;
            world->addItem(L"itemvendoritem", item, context);
            break;
        }
        case 3: {
            Item item;
            item.category = ItemCategorySpecial;
            item.id = SpecialItemBoat;
            world->addItem(L"itemvendoritem", item, context);
            break;
        }
        case 4: {
            Item item;
            item.category = ItemCategoryConsumable;
            item.id = ConsumableBomb;
            world->addItem(L"itemvendoritem", item, context);
            break;
        }
        }
        int race = world->m_petFoodRaces[rand() % world->m_petFoodRaces.size()];
        world->addCreature(L"pet", race, 0, 0, context);
        int monster = RaceTroll;
        switch (rand() % RandomMonsterChoices) {
        case 0:
            monster = RaceTroll;
            break;
        case 1:
            monster = RaceDarkTroll;
            break;
        case 2:
            monster = RaceYeti;
            break;
        case 3:
            monster = RaceCyclops;
            break;
        case 4:
            monster = RaceSaurian;
            break;
        case 5:
            monster = RaceGolem;
            break;
        case 6:
            monster = RaceSnowGolem;
            break;
        case 7:
            monster = RaceEmberGolem;
            break;
        case 8:
            monster = RaceMammoth;
            break;
        case 9:
            monster = RaceHellDemon;
            break;
        case 10:
            monster = RaceLich;
            break;
        }
        world->addCreature(L"monster", monster, 0, 0, context);
        std::wstringstream key;
        key << L"random:" << (rand() % RandomDialogCount + 1);
        generateDialogs(key.str(), &context, dialogs);
    }
}

namespace {
bool inTownStreet(World *world,Region::Record *record,int x,int y,wollay::StreetColumn &street,int *ward=nullptr)
{
    if (!world->m_compactSettlements || !record || record->kind!=Region::Record::SceneryCity)
        return false;
    const auto town=wollay::townPlan(record->seed,int(record->center[0]),int(record->center[1]),record->radius);
    if (!town.compact) return false;
    street=wollay::streetAt(town,x,y);
    // (Patch 711: the ward of a wide capital the column stands in.)
    if (ward) *ward=street.within ? wollay::organic::wardAt(town,street.u,street.v) : 0;
    return street.within;
}

const wchar_t *townStreetName(const wollay::StreetColumn &street)
{
    using namespace wollay;
    const WardPoint p{street.u,street.v};
    if (magnitude(p.u)<=10 && magnitude(p.v)<=10) return L"Tower Square";
    if (magnitude(p.u-townGuildU)<=9 && magnitude(p.v-townGuildV)<=8) return L"Adventurers' Guild";
    // 2.2.9: the revision-7 hall's west wing and south side (WollayLands.h guildHall*).
    if (townRevision()>=7 && p.u>=townGuildU+guildHallWest(Village) && p.u<=townGuildU+guildHallEast &&
        p.v>=townGuildV+guildHallSouth && p.v<=townGuildV+guildHallNorth) return L"Adventurers' Guild";
    if (wardQuarter(p)) {
        if (wardBetween(p.u,63,88) && wardBetween(p.v,32,58)) return L"Forge Lane";
        if (wardBetween(p.u,62,86) && wardBetween(p.v,7,24)) return L"Market Stalls";
        if (wardBetween(p.u,32,56) && wardBetween(p.v,32,58)) return L"Inn Yard";
        if (wardBetween(p.u,36,55) && wardBetween(p.v,7,20)) return L"Bakehouse";
        if (wardBetween(p.u,89,108) && wardBetween(p.v,32,58)) return L"Stable Yard";
        return L"Market Street";
    }
    if (street.crossing) return street.river ? L"River Bridge" : L"Canal Bridge";
    return L"";
}
}

std::wstring Speech::landscapeName(World *world, int x, int y)
{
    if (world->m_hasMarketWard && !world->getName().empty()) {
        auto q=wollay::crownLocal(wollay::crownPlan(world->m_generationSeed,world->m_livingGeography),x,y);
        if (wollay::largest(wollay::magnitude(q.u),wollay::magnitude(q.v))<=
            (world->m_livingGeography?wollay::CrownWallRadius:68))
            return L"The Crown Capital";
    }
    Region::Record *scenery =
        world->getRecord(x / BlocksPerZone / ZonesPerSceneryRecord, y / BlocksPerZone / ZonesPerSceneryRecord);
    wollay::StreetColumn street{};
    if (inTownStreet(world,scenery,x,y,street)) return regionName(world,scenery);
    if (scenery && scenery->kind != Region::Record::SceneryNone && scenery->kind != Region::Record::SceneryPortal &&
        !(scenery->influence(Fixed(x), Fixed(y)) < 0.2f))
        return regionName(world, scenery);
    if(world->m_livingGeography) {
        const auto moon=glade::at(world->m_generationSeed,x,y);
        if(moon){
            auto *z=world->zone(x/256,y/256);
            if(z)for(auto *s:z->m_lateSpawns){
                if(!s || glade::kind(s->questZone[2])<0)continue;
                const int u=x-s->questZone[0],v=y-s->questZone[1];
                if(std::abs(u)>48 || std::abs(v)>48)continue;
                int place=glade::landmark(s->questZone[2]);
                if(place>=0)return glade::title[place];
            }
            return std::wstring(L"Moonlit Glades - ")+glade::district[moon.kind];
        }
    }
    World::RegionRecord *region = world->nearestRegionRecord(x, y);
    if (!region)
        return L"";
    if (region->height >= 0 && !region->firelands) {
        wollay::Land land = wollay::landAt(world->m_generationSeed,x,y,world->m_compactSettlements,world->m_livingGeography);
        if (const auto wild = wollay::wildBiome(land); wild != wollay::NoWildBiome)
            return world->randomName(int(land.country & 0x3fffffffu), -1) + L" " + wollay::wildLook(land.mixWild[0]).name;
        std::wstring name = world->randomName(int(land.key & 0x3fffffffu), -1);
        if (land.biome != wollay::Native) return name + L" " + wollay::biomeName(land.biome);
        float local=world->m_compactSettlements ? world->terrainTemperature(x,y,nullptr) : region->temperature;
        if (local > 0.3f && local < 0.8f) {
            const wchar_t *features[] = { L" Plains", L" Hills", L" Woods", L" Highlands" };
            return name + features[(land.key >> 5) & 3];
        }
    }
    std::wstring text = m_landscapeNormal[L"Lands of"];
    if (region->height < 0)
        text = m_landscapeNormal[L"Ocean"];
    if (text.empty())
        return L"";
    size_t marker = text.find(L'@');
    if (marker == std::wstring::npos)
        return L"";
    text.replace(marker, 1, world->randomName(region->seed, -1));
    return text;
}

std::wstring Speech::regionName(World *world, Region::Record *region)
{
    if (region->kind == Region::Record::SceneryCity) {
        auto tier = wollay::townSize(region->radius);
        if (world->m_compactSettlements) {
            const bool starter=int(region->center[0])==int(world->m_spawnPoint[0]) &&
                               int(region->center[1])==int(world->m_spawnPoint[1]);
            if(world->m_marketTerritories>=3 && !starter) {
                const wchar_t *name=tier==wollay::Capital ? L" City" : tier==wollay::City ? L" Fortified Town" :
                    tier==wollay::TradingVillage ? L" Trading Village" : L" Hamlet";
                // Tiered worlds split the small market places into hamlets and villages.
                auto plan=wollay::townPlan(region->seed,int(region->center[0]),int(region->center[1]),region->radius);
                plan.revision=world->m_livingGeography ? world->m_marketTerritories : 0;
                if(tier==wollay::Village && wollay::settlement::tiered(plan) &&
                   wollay::settlement::tierOf(plan)==wollay::settlement::VillageTier)name=L" Village";
                return world->randomName(region->seed,-1)+name;
            }
            const wchar_t *suffix = tier==wollay::Capital ? L" Capital" : tier==wollay::City ? L" Town" :
                (region->seed&1) ? L" Hamlet" : L" Village";
            return world->randomName(region->seed,-1)+suffix;
        }
        if (tier == wollay::Capital && world->m_hasMarketWard)
            return world->randomName(region->seed,-1) + L" City";
        if (tier != wollay::City)
            return world->randomName(region->seed,-1) + (tier == wollay::Capital ? L" Capital" : L" Village");
    }
    std::wstring text = m_names[world->settlementKey(region->kind, region->style)].forms[L"singular"];
    if (text.empty())
        return L"";
    size_t marker = text.find_first_of(L'@');
    if (marker != std::wstring::npos)
        text.replace(marker, 1, world->randomName(region->seed, -1));
    return text;
}

void Dialog::write(std::wstring text, const plasma::Vector<4, float> &color)
{
    std::wstringstream words(text);
    // A failed extraction may append an empty final phrase.
    while (words.good()) {
        std::wstring word;
        words >> word;
        phrases.push_back(Phrase(word, color));
    }
}

std::wstring Speech::cellName(World *world, Region::Cell *cell, int x, int y)
{
    std::wstring key = world->cellKey(cell);
    if (key.empty())
        return L"";
    std::wstring text = m_names[key].forms[L"singular"];
    if (text.empty())
        return L"";
    size_t marker = text.find(L'@');
    if (marker != std::wstring::npos) {
        if (cell->seed && cell->kind)
            text.replace(marker, 1, world->randomName(cell->seed, -1));
        else
            text.replace(marker, 1, world->generateCoordinateName(x, y));
    }
    return text;
}

std::wstring Speech::cellName(World *world, int x, int y)
{
    if (world->m_hasMarketWard && world->m_livingGeography && !world->getName().empty()) {
        const int u=surveyCoordinate(x),v=surveyCoordinate(y);
        const int radius=wollay::largest(wollay::magnitude(u),wollay::magnitude(v));
        if (radius<=68) return L"Spire Court";
        if (radius<=wollay::CrownWallRadius) {
            if (wollay::magnitude(v-wollay::canalBank(u))<=13) return L"The Timber Quay";
            constexpr const wchar_t *wards[]={L"Foundry Ward",L"Hearth Ward",L"Shipwrights' Ward",L"Archive Ward"};
            return wards[(u>=0?1:0)+(v>=0?2:0)];
        }
    }
    wollay::StreetColumn street{};
    if (world->m_compactSettlements) {
        auto *record=world->getRecord(x/BlocksPerSceneryRecord,y/BlocksPerSceneryRecord);
        int ward=0;
        if (inTownStreet(world,record,x,y,street,&ward)) {
            // Patch 711: where a street has no name of its own, a wide capital's ward is the name.
            const wchar_t *name=townStreetName(street);
            return *name || !ward ? name : wollay::organic::wardName(ward);
        }
    }
    Region::Cell *cell = world->getCell(x / BlocksPerZone, y / BlocksPerZone);
    if (!cell)
        return L"";
    return cellName(world, cell, x, y);
}

}
