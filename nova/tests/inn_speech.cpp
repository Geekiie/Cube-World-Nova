// check_inn_speech.py supplies the native conversation methods. The fixture sets
// up two seated residents, feeds in render feedback, and records calls to save notes.
#include <algorithm>
#if __has_include("cube/SpeechBubbleFrame.h")
#include "cube/SpeechBubbleFrame.h"
#endif
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <sstream>
#include "Nova.h"
#include "cube/Speech.h"
#include "cube/Item.h"
#include "cube/Inventory.h"
#if __has_include("cube/WardFamilies.h")
#include "cube/WardFamilies.h"
#endif
#if __has_include("cube/HouseholdOrders.h")
#include "cube/HouseholdOrders.h"
#endif
#if __has_include("cube/MineCounter.h")
#include "cube/MineCounter.h"
#endif
#include "cube/ItemIds.h"
#include "cube/CreatureIds.h"
#include "cube/SoundIds.h"
#include "cube/WollayWard.h"
#if __has_include("cube/WollayCrown.h")
#include "cube/WollayCrown.h"
#endif
#if __has_include("cube/WollayPilgrims.h")
#include "cube/WollayPilgrims.h"
#if __has_include("cube/WollayWagonWitness.h")
#include "cube/WollayWagonWitness.h"
#endif
#endif
#if __has_include("cube/WollayLegendRoute.h")
#include "cube/WollayLegendRoute.h"
#endif
#if __has_include("cube/TravelerIdentity.h")
#include "cube/TravelerIdentity.h"
#endif
#include "cube/WollayResidents.h"

#include "inn_conversion.inc"

void check(bool passed, const char *condition, int line)
{
    if (!passed) {
        std::fprintf(stderr, "inn_speech.cpp:%d: %s\n", line, condition);
        std::exit(1);
    }
}
#define CHECK(condition) check((condition), #condition, __LINE__)

namespace nova {
int deliveredReports=0;
int bellDirectionCount=0, bellWardX=0, bellWardY=0;
std::string bellWords;
double fire(Event, double value, Context, std::initializer_list<Field> fields,
            const std::string *, const std::string *) {
    std::string record;
    for (const auto &f:fields)
        if (std::string(f.key)=="record") record=std::get<const char *>(f.value);
    if (record=="report") ++deliveredReports;
    if (record=="ward-bell-direction") {
        ++bellDirectionCount;
        for (const auto &f:fields) {
            const std::string key=f.key;
            if(key=="rx") bellWardX=int(std::get<long long>(f.value));
            if(key=="ry") bellWardY=int(std::get<long long>(f.value));
            if(key=="words") bellWords=std::get<const char *>(f.value);
        }
    }
    return value;
}
}
namespace cube {
using Point = plasma::Vector<3, Fixed>;

struct TestNode {
    bool visible = true;
    bool isVisible() const { return visible; }
    void setVisible(bool value) { visible = value; }
};

struct Creature {
    long long m_id;
    int role;
    struct {
        Point position{0, 0, 0};
        int hp = 1;
        plasma::Vector<3,int> questZone{-1,-1,0};
        char name[16]{};
        int classType=ClassNone;
    } m_entityData;
    Point m_drawnPosition{0, 0, 0};
    Inventory m_inventory;
#if __has_include("cube/TravelerIdentity.h")
    traveler::Seal m_legacySeal{};
#endif
};

struct World {
    static constexpr int MillisecondsPerHour=3600000;
    int m_time = 1180 * 100, m_day=0, m_generationSeed=0;
    bool m_livingGeography=false;
    bool m_spacedRegionalSeats=false,m_compactSettlements=false;
    unsigned char m_marketTerritories=0;
    plasma::Vector<3,float> m_spawnPoint{0,0,0};
    Creature *m_localPlayer=nullptr;
    std::map<long long, Creature *> m_creatures;
    Creature *creatureByID(long long id) {
        auto it = m_creatures.find(id);
        return it == m_creatures.end() ? nullptr : it->second;
    }
    bool wallClosed = false;
    struct Cell { bool solid; bool isSolid() const { return solid; } };
    Cell getBlock(Fixed x, Fixed, Fixed, void *) { return {wallClosed && int(x) == 1}; }
};

namespace freight {
bool isCrew(int tag){return (tag&0xffff0000)==0x48420000;}
std::wstring pierWords(World &,const Creature &c,bool) {
    return isCrew(c.m_entityData.questZone[2])?L"Slack on the spring line.":L"";
}
}
namespace wollay {
constexpr int Hour=MarketHour;
int wardRole(const Creature &actor) { return actor.role; }
int wardActions(const Creature &) { return AtInn; }
}

// Seated inn residents have no dungeon dialogue.
namespace town_depths {
#if __has_include("cube/MineCounter.h")
const wchar_t *dialogue(const Creature &,bool) { return nullptr; }
#else
const wchar_t *dialogue(const Creature &,bool carvedCavern=false) { return nullptr; }
#endif
}

struct SpeechWidget {
    Creature *m_creature = nullptr;
    Point m_anchorPosition;
    std::vector<Dialog> m_dialogs;
    std::vector<std::wstring> m_choices;
    int m_readTime = 0, m_textUncovered = 0, m_characterTime = 40;
    int m_dialogIndex = 0, m_hoveredChoice = 0;
    TestNode node;
    TestNode *getNode() { return &node; }
    int getDialogDuration();
    bool isDialogFinished();
};

struct GameController {
    World m_world;
    Creature *m_player = nullptr;
    std::vector<SpeechWidget *> m_speechWidgets;
    SpeechWidget *m_conversationWidget = nullptr;
    TestNode screen;
    TestNode *m_gameScreen = &screen;
    bool m_mapOpen = false, m_livingDeliberate = false;
    bool m_livingSpeechAtFind = false;
    int m_livingSpeechScan = 0, m_livingWitness = -1;
    int m_witnessRangeX=0, m_witnessRangeY=0;
    long long m_livingSpeaker = 0;
    std::wstring m_livingLastLine;
    std::vector<std::pair<int, std::wstring>> notes;
    bool menuOpen = false;
    long long m_boundMerchantId = 0;
    Creature *activeMerchant() { return menuOpen ? m_world.creatureByID(m_boundMerchantId) : nullptr; }
    bool isCursorVisible() const { return menuOpen; }
    void livingRumor(int role, const std::wstring &line) { notes.emplace_back(role, line); }
    void clearNearbySpeech();
    bool speakNearby(long long id, const std::wstring &line, bool deliberate);
    void updateNearbySpeech(int elapsed);
};

#include "inn_methods.inc"

struct Inn : GameController {
    Creature player{1, -1}, fenn{2, wollay::Wayfarer}, tavi{3, wollay::Scout};
    SpeechWidget ordinary, voice;

    Inn() {
        m_player = &player;
        fenn.m_entityData.position[0] = 2;
        tavi.m_entityData.position[0] = 4;
        m_world.m_creatures = {{fenn.m_id, &fenn}, {tavi.m_id, &tavi}};
        m_speechWidgets = {&ordinary, &voice};
    }

    void advance(int elapsed) {
        m_world.m_time += elapsed * 10;
        voice.m_readTime += elapsed;
        updateNearbySpeech(elapsed);
    }
};

void lateArrival(int characterTime)
{
    Inn inn;
    const int directionsBefore=nova::bellDirectionCount;
    auto &voice = inn.voice;
    voice.m_characterTime = characterTime;
    inn.advance(0); // Enter during the last tenth of a second of Fenn's turn.
    CHECK(voice.m_creature == &inn.fenn);
    const std::wstring fennLine = inn.m_livingLastLine;
    const int duration = voice.getDialogDuration();
    inn.advance(1400); // Tavi's next scheduled turn begins at phase 1320.
    const wchar_t *taviLine = wollay::wardLine(inn.m_world, inn.tavi, false);
    CHECK(taviLine && voice.m_creature == &inn.fenn && voice.m_readTime == 1400);
    CHECK(inn.speakNearby(inn.fenn.m_id, fennLine, false));
    CHECK(voice.m_readTime == 1400 && inn.notes.empty());

    // A ready clock and a draw missing the last character still cannot save the clue.
    voice.m_textUncovered = duration / characterTime - 1;
    inn.advance(duration - voice.m_readTime);
    CHECK(voice.isDialogFinished() && inn.notes.empty());
    voice.m_textUncovered++; // The renderer reports that the whole dialog was drawn.
    inn.fenn.m_entityData.questZone={8340608,8389760,0};
    inn.advance(450);
    inn.fenn.m_entityData.questZone={-1,-1,0};
    inn.advance(299);
    CHECK(inn.notes.size() == 1 && inn.notes.front().first == wollay::Wayfarer);
    CHECK(inn.notes.front().second == fennLine && voice.m_creature == &inn.fenn);
#ifdef FIXTURE_HAS_BELL_DIRECTION
    CHECK(nova::bellDirectionCount==directionsBefore+1 && nova::bellWardX==8340608 && nova::bellWardY==8389760);
    CHECK(nova::bellWords==narrowString(fennLine));
#endif
    CHECK(!inn.speakNearby(inn.tavi.m_id, taviLine, false));
    inn.advance(1); // The proximity scan now picks Tavi without a player action.
    CHECK(voice.m_creature == &inn.tavi && inn.m_livingLastLine == taviLine);
    CHECK(voice.m_readTime == 0 && voice.m_textUncovered == 0 && inn.notes.size() == 1);
}

void interruptAndLeave()
{
    Inn inn;
    const int directionsBefore=nova::bellDirectionCount;
    inn.ordinary.m_creature = &inn.player;
    inn.m_conversationWidget = &inn.ordinary;
    inn.advance(0);
    CHECK(!inn.voice.m_creature); // An ordinary conversation owns the screen.
    inn.ordinary.m_creature = nullptr;
    inn.m_conversationWidget = nullptr;
    inn.m_world.m_time = 1150 * 100;
    inn.advance(300);
    CHECK(inn.voice.m_creature == &inn.fenn);
    const wchar_t *reply = wollay::wardLine(inn.m_world, inn.tavi, true);
    CHECK(reply && inn.speakNearby(inn.tavi.m_id, reply, true));
    CHECK(inn.voice.m_creature == &inn.tavi && inn.notes.empty());

    inn.advance(inn.voice.getDialogDuration() + 750);
    CHECK(!inn.speakNearby(inn.fenn.m_id, L"Excuse me.", false));
    inn.player.m_entityData.position[0] = 30; // Leave before the renderer finishes.
    inn.advance(300);
    CHECK(!inn.voice.m_creature && inn.notes.empty());

    inn.player.m_entityData.position[0] = 0;
    CHECK(inn.speakNearby(inn.tavi.m_id, reply, true));
    inn.advance(240);
    inn.voice.m_textUncovered = 6;
    inn.player.m_entityData.position[0] = 30;
    inn.advance(300);
    CHECK(!inn.voice.m_creature && inn.notes.empty());
    CHECK(nova::bellDirectionCount==directionsBefore);
}
}

#ifdef FIXTURE_HAS_KITCHEN
// The service uses the real role, station geometry, opening hours and dropped-item
// transaction. Model only the two neighboring zone rows and the save outcome.
namespace cube::kitchen {
using namespace wollay;
constexpr int Hour = MarketHour;
struct Item { int category{}, id{}, level{}; };
struct Offering {
    int dropDay{}, flags{}; Item item; Point position;
    long long reservedId=0;
    const char *reservedName="";
    bool availableTo(long long id,const char *name) const {
        return !reservedId || (id==reservedId && std::string(name)==reservedName);
    }
};
struct Zone {
    MarketStock m_market;
    bool m_modified = false;
    std::vector<Offering> m_items;
};
struct Creature {
    struct {
        int hostilityType = HostilityPlayer, hp = 5;
        char name[16]="Fia";
        Point position{0,0,0};
        plasma::Vector<3,int> questZone{0,0,0};
    } m_entityData;
    long long m_id=22;
    int job = -1, action = 0;
};
struct World {
    bool m_client = false, saved = true;
    int m_time = 12*Hour, m_day = 1, m_generationSeed = 17;
    Region::Record record;
    int stockX=0, stockY=0;
    std::map<std::pair<int,int>,Zone> rows;
    Region::Record *getRecord(int,int) { return &record; }
    Zone *zone(int x,int y) {
        auto found=rows.find({x,y});
        return found==rows.end() ? nullptr : &found->second;
    }
};
struct ServerUpdates { std::vector<Zone> items; int sounds=0; };
int wardRole(const Creature &c) { return c.job; }
int wardActions(const Creature &c) { return c.action; }
Zone *stockZone(World &w,const TownPlan &) { return w.zone(w.stockX,w.stockY); }
bool commit(World &w,Zone &) { return w.saved; }
void workSound(ServerUpdates &out,const Creature &,int,float) { ++out.sounds; }
#include "inn_service.inc"

void serviceCase(WardRole role,int action,WardPoint counter,int ingredient,int dish) {
    World world;
    auto &record=world.record;
    record.kind=Region::Record::SceneryCity;
    record.seed=17; record.radius=320; record.height=42;
    // Choose a city center with the counter exactly on a chunk boundary.
    auto first=townPlan(record.seed,384,384,record.radius);
    record.center={512-(wardX(first,counter)-first.cx),512-(wardY(first,counter)-first.cy)};
    auto town=townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius);
    auto station=place(town,42,counter);
    for (int i=0;i<40 && wardRaining(world.m_generationSeed,world.m_day,world.m_time,town.cx,town.cy);++i) ++world.m_day;
    CHECK(!wardRaining(world.m_generationSeed,world.m_day,world.m_time,town.cx,town.cy));
    Creature buyer,worker;
    worker.job=role; worker.action=action;
    buyer.m_entityData.position=worker.m_entityData.position=station;
    world.stockX=int(station[0])/256; world.stockY=int(station[1])/256;
    auto &stock=world.rows[{world.stockX,world.stockY}];
    stock.m_market.units=2;
    auto offerPos=station;
    if (role!=Merchant) offerPos[0]-=Fixed(1);
    auto &offers=world.rows[{int(offerPos[0])/256,int(offerPos[1])/256}];
    if (role!=Merchant) CHECK(&stock!=&offers);
    offers.m_items.push_back({0,0,{ItemCategoryMaterial,ingredient,2},offerPos});
    ServerUpdates out;
    auto talk=[&](){wardBarter(world,buyer,worker,out);};
    auto &item=offers.m_items.front().item;
    world.m_time=3*Hour;talk();
    CHECK(item.category==ItemCategoryMaterial && stock.m_market.units==2 && out.items.empty());
    world.m_time=12*Hour;
    world.saved=false;talk();
    CHECK(item.id==ingredient && item.level==2 && item.category==ItemCategoryMaterial);
    CHECK(stock.m_market.units==2 && !offers.m_modified && out.items.empty() && out.sounds==0);
    world.saved=true;
    auto &offering=offers.m_items.front();
    offering.reservedId=buyer.m_id; offering.reservedName="Sol";
    talk(); // A recycled connection ID cannot offer the previous angler's ingredients.
    CHECK(item.id==ingredient && stock.m_market.units==2 && !offers.m_modified && out.items.empty());
    offering.reservedName=buyer.m_entityData.name;
    talk();talk();
    CHECK(item.category==ItemCategoryConsumable && item.id==dish && item.level==1);
    CHECK(offers.m_modified && out.items.size()==1 && out.sounds==1);
    CHECK(stock.m_market.units==(role==Merchant ? 1 : 2));
}
}
#endif

int main()
{
#if __has_include("cube/MineCounter.h")
    {
        cube::Inn quarry;
        quarry.m_world.m_livingGeography=true;
        quarry.fenn.m_entityData.questZone[2]=cube::town_depths::ActorMark|cube::town_depths::Quartermaster;
        quarry.m_boundMerchantId=quarry.fenn.m_id;
        CHECK(quarry.speakNearby(quarry.fenn.m_id,cube::mine_counter::greeting(0),true));
        quarry.menuOpen=true;
        quarry.advance(50);
        CHECK(quarry.voice.m_creature==&quarry.fenn);
        quarry.m_boundMerchantId=quarry.tavi.m_id;
        quarry.advance(50);
        CHECK(quarry.voice.m_creature==nullptr);
    }
#endif
#if __has_include("cube/SpeechBubbleFrame.h")
    using namespace cube::speech_frame;
    // The actual top-clipped look at the inn, a right-edge reply and the
    // ordinary untouched central tail placement at supported display sizes.
    for(float screen:{480.f,720.f,1009.f,1440.f}) {
        CHECK(readableOrigin(12.f,tipY,height,screen)==6.f);
        CHECK(readableOrigin(screen-1.f,tipY,height,screen)+height<=screen-6.f);
        CHECK(readableOrigin(250.f,tipY,height,screen)==250.f-tipY);
    }
    CHECK(readableOrigin(1919.f,tipX,width,1920.f)==1664.f);
    CHECK(readableOrigin(100.f,tipY,height,height)==0.f);
#ifdef NOVA_WORLD_SPEECH_PAGES
    {
        int x=0,y=0,lines=1;
        for(int word=0;word<21;++word) {
            const int prior=y;
            CHECK(placeWord(x,y,64,222,false,word==0,true));
            x+=64;
            if(prior!=y)++lines;
        }
        CHECK(lines==7 && y==108);
        CHECK(!placeWord(x,y,64,222,false,false,true));
        x=0;y=0;
        CHECK(placeWord(x,y,64,222,false,true,true) && x==0 && y==0);
        x=100;
        CHECK(placeWord(x,y,5,222,true,false,true) && x==103);
    }
#endif
#endif
#if __has_include("cube/PilgrimHours.h")
    {
        using namespace cube;
        using namespace cube::wollay;
        Inn quiet;
        auto &seller=quiet.tavi.m_entityData;
        for(int job=0;job<6;++job)for(int hour=0;hour<24;++hour) {
            CHECK(portCounterHours(job,hour)==(job==0 || (hour>=6 && hour<20)));
        }
        for(int site:{0,1})for(int job=1;job<6;++job) {
            seller.questZone={site,site?13:5,PortResidentTag|job};
            quiet.m_world.m_time=2*World::MillisecondsPerHour;
            seller.classType=ClassNone;
            CHECK(std::wstring(wardLine(quiet.m_world,quiet.tavi,true))==shutteredPortLine(job,site!=0));
            quiet.m_world.m_time=6*World::MillisecondsPerHour;
            seller.classType=ClassItemVendor;
            CHECK(std::wstring(wardLine(quiet.m_world,quiet.tavi,true))==portLine(seller.questZone[2],seller.questZone[1]));
        }
    }
#endif
#if __has_include("cube/WardFamilies.h")
    {
        using namespace cube;
        using namespace cube::wollay;
        Inn family;
        family.m_world.m_generationSeed=6618;
        family.m_world.m_compactSettlements=family.m_world.m_livingGeography=true;
        family.m_world.m_spacedRegionalSeats=true;
        family.m_world.m_marketTerritories=3;
        family.m_world.m_time=8*MarketHour;
        family.m_world.m_spawnPoint={8340608,8389760,0};
        family.tavi.role=Apprentice;
        family.tavi.m_entityData.questZone={8420480,8383616,0};
        const auto key=wardKinKey(6618,8420480,8383616);
        std::set<std::string> names;
        for(unsigned job=0;job<12;++job)CHECK(names.insert(wardKinName(key,job)).second);
        for(int row=-2;row<=2;++row)for(int side:{-1,1})for(int lot=-13;lot<=13;++lot) {
            const auto name=wardKinName(key,familySeat(row,side,lot));
            CHECK(name.size()<16 && names.insert(name).second);
        }
        const auto baker=wardKinName(key,Baker,true);
        std::wstring line=wardLine(family.m_world,family.tavi,true);
        CHECK(line.find(std::wstring(baker.begin(),baker.end()))==0 && line.find(L"Elsa")==std::wstring::npos);
        family.tavi.m_entityData.questZone={8340608,8389760,0};
        CHECK(std::wstring(wardLine(family.m_world,family.tavi,true)).find(L"Elsa")==0);
        family.tavi.m_entityData.questZone={8420480,8383616,0};
        family.m_world.m_spacedRegionalSeats=false;family.m_world.m_marketTerritories=0;
        CHECK(std::wstring(wardLine(family.m_world,family.tavi,true)).find(L"Elsa")==0);
    }
#endif
#if __has_include("cube/HouseholdOrders.h")
    {
        using namespace cube::wollay;
        cube::Inn market;
        auto &seller = market.tavi;
        seller.m_entityData.questZone[2] = orders::rememberedTag(1, true);
        CHECK(counterTalk(market.m_world, seller, Smith, AtInn) == nullptr);
        std::wstring greeting = counterTalk(market.m_world, seller, Smith, AtWork);
        CHECK(greeting.find(L"Oren Reed is back most mornings.") == 0);
        seller.m_entityData.questZone[2] = 0;
        CHECK(counterTalk(market.m_world, seller, Smith, AtWork) == nullptr);
    }
#endif
#ifdef FIXTURE_HAS_FREIGHT
    {
        using namespace cube;
        using namespace cube::wollay;
        Inn charter;
        auto &world=charter.m_world;
        world.m_generationSeed=6618;
        world.m_livingGeography=world.m_compactSettlements=true;
        world.m_marketTerritories=3;
        world.m_time=12*MarketHour;
        constexpr int x=8387712,y=8385664;
        charter.tavi.role=-1;
        charter.tavi.m_entityData.questZone={x,y,FreightMark|1};
        auto factor=wardKinName(wardKinKey(world.m_generationSeed,x,y),FactorSeat,true);
        std::wstring outgoing=wardLine(world,charter.tavi,true);
        CHECK(outgoing.find(std::wstring(factor.begin(),factor.end())+L" weighs the load. I take it along the square to the depot.")==0);
#ifdef NOVA_REGIONAL_FREIGHT
        CHECK(outgoing.find(L"dispatch scales")!=std::wstring::npos && outgoing.find(L"waybill names the city")!=std::wstring::npos);
#endif
        charter.tavi.m_entityData.questZone[2]=FreightMark;
        const wchar_t *localWords[]={L"timber",L"cotton",L"Silver",L"roots",L"Shimmer"};
        const auto biome=landAt(world.m_generationSeed,x,y,true,true).biome;
        std::wstring goods=wardLine(world,charter.tavi,true);
        CHECK(goods.find(localWords[biome])!=std::wstring::npos);
        world.m_time=21*MarketHour;
        CHECK(std::wstring(wardLine(world,charter.tavi,true)).find(L"scales are stowed")!=std::wstring::npos);
        world.m_time=100*600;
        CHECK(wardLine(world,charter.tavi,false)==nullptr);
        charter.tavi.m_entityData.questZone[2]=0;
        CHECK(wardLine(world,charter.tavi,true)==nullptr);
    }
#endif
#ifdef FIXTURE_HAS_KITCHEN
    using namespace cube;
    using namespace cube::wollay;
    auto town=townPlan(2015,8397824,8397824,750.f);
    for (int u=89; u<=94; ++u) CHECK(wardVoxel(town,{u,38},2)==WardMaterial::Wood);
    for (int u=91; u<=92; ++u) CHECK(wardVoxel(town,{u,37},1)==WardMaterial::Air);
    for (auto place : {wardBakerSeat,wardSmithSeat,wardPotSide,wardTableSide})
        for (int z : {1,2}) CHECK(wardVoxel(town,place,z)==WardMaterial::Air);
    kitchen::serviceCase(Baker,AtWork,wardOven,MaterialItemPumpkin,ConsumablePumpkinMuffin);
    kitchen::serviceCase(Keeper,AtInn,wardPotSide,MaterialItemGinsengRoot,ConsumableGinsengSoup);
    kitchen::serviceCase(Keeper,AtInn|CarryingBowl,wardTableSide,MaterialItemGinsengRoot,ConsumableGinsengSoup);
    kitchen::serviceCase(Merchant,HasStock,wardMarket,MaterialItemMushroom,ConsumableMushroomSpit);
#endif
    cube::lateArrival(40);
    cube::lateArrival(55);
    cube::interruptAndLeave();
#ifdef FIXTURE_HAS_FIND_ANCHOR
    {
        cube::Inn inn;
        inn.m_livingSpeechAtFind=true;
        inn.advance(0);
        CHECK(inn.voice.m_creature==&inn.fenn && !inn.m_livingSpeechAtFind);
        inn.m_livingSpeechAtFind=true;
        inn.clearNearbySpeech();
        CHECK(!inn.voice.m_creature && !inn.m_livingSpeechAtFind);
    }
#endif
#ifdef FIXTURE_HAS_AUDIBILITY
    {
        cube::Inn inn;
        inn.advance(0);
        CHECK(inn.voice.m_creature == &inn.fenn);
        inn.m_world.wallClosed = true;
        inn.voice.m_textUncovered = 1000;
        inn.advance(inn.voice.getDialogDuration() + 800);
        CHECK(!inn.voice.m_creature && inn.notes.empty());
        inn.m_world.wallClosed = false;
        inn.m_world.m_time = 1150 * 100;
        inn.advance(300);
        CHECK(inn.voice.m_creature == &inn.fenn);
        inn.menuOpen = true;
        inn.advance(1);
        CHECK(!inn.voice.m_creature && inn.notes.empty());
    }
#endif
#ifdef FIXTURE_HAS_REPORTS
    cube::Inn inn;
    inn.advance(0);
    inn.m_livingWitness=32;
    inn.advance(inn.voice.getDialogDuration()+2);
    CHECK(nova::deliveredReports==0);
    inn.voice.m_textUncovered=inn.voice.getDialogDuration()/inn.voice.m_characterTime;
    inn.advance(20); inn.advance(20);
    CHECK(nova::deliveredReports==1);
#endif
#if __has_include("cube/WollayWagonWitness.h")
    {
        namespace log = cube::wollay::roadwitness;
        cube::Inn audience;
        audience.advance(0);
        audience.m_livingWitness=log::WagonNotes;
        audience.m_witnessRangeX=log::tell({4*1440+510,log::RedAxle,log::Culvert},5*1440+900);
        audience.m_witnessRangeY=5;
        audience.advance(audience.voice.getDialogDuration()+2);
        CHECK(audience.notes.empty());
        audience.voice.m_textUncovered=audience.voice.getDialogDuration()/audience.voice.m_characterTime;
        audience.advance(20);
        CHECK(audience.notes.size()==1 && audience.notes[0].first==log::WagonNotes);
        CHECK(audience.notes[0].second.find(L"On day 6 Una Rollaway")!=std::wstring::npos);
        CHECK(audience.notes[0].second.find(L"Yesterday in the morning I saw Red Axle")!=std::wstring::npos);
        audience.advance(20);
        CHECK(audience.notes.size()==1);
    }
#endif
#if defined(NOVA_CROWN_HOUSE_SHIFTS)
    {
        using namespace cube::wollay;
        const int bakerTag=CrownTravelerTag|38;
        const auto closed=bakerTag|(int(HouseDuty::BankedHearth)<<8);
        CHECK(houseDuty(8,2,1,299,false)==HouseDuty::BankedHearth);
        CHECK(houseDuty(8,2,1,300,false)==HouseDuty::AtCounter);
        CHECK(houseDuty(8,2,1,300,true)==HouseDuty::DryCounter);
        CHECK(crownCounterClosed(closed));
        CHECK(std::wstring(houseDutyLine(closed)).find(L"five")!=std::wstring::npos);
        CHECK(!crownCounterClosed(CrownTravelerTag|35|(int(houseDuty(5,2,1,20,false))<<8)));
        CHECK(crownDockLoad(CrownTravelerTag|53|(int(CarryCase)<<8)));
        CHECK(!crownCounterClosed(CrownTravelerTag|53|(int(OffWatch)<<8)));
    }
#endif
    std::puts("PASS native inn speech, interruptions, visible witness notes and available kitchen cases");
}
