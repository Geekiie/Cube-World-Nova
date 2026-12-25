#pragma once
#include <cstdlib>
#include "cube/WildHabitat.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <tuple>
#include <utility>
#include <vector>

namespace cube {
namespace wollay {

enum Biome { Native, Savanna, DeadLands, Swamp, Mushroom };
struct Land {
    int x, y;
    int centerX, centerY;
    unsigned key;
    Biome biome;
    int power;
    int boundary;   // blocks to the square land's edge (towns, the walk ledger)
    // The biome country at this column (BiomeCountries.inl; revision 7 living worlds). In older
    // worlds these repeat the square land: country==key, edge==boundary, one mix entry.
    bool organic = false;
    WildForm mixWild[3] = {}; // same order and border weights as mixBiome
    unsigned country = 0;   // key of the country underfoot: its climate, ash beds, moods, lamps
    int edge = 0;           // blocks to the nearest country of another biome kind
    int mixCount = 1;       // the nearest countries within biome_country::Reach of their border
    Biome mixBiome[3] = {Native, Native, Native};
    unsigned mixKey[3] = {0, 0, 0};
    int mixGap[3] = {0, 0, 0}; // blocks past the border with the nearest country (0 for it)
};

inline unsigned landHash(unsigned seed, int x, int y)
{
    unsigned h = seed ^ (unsigned(x) * 0x9e3779b9u) ^ (unsigned(y) * 0x85ebca6bu);
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    return h ^ (h >> 16);
}

inline int wave(unsigned t)
{
    int phase = int(t & 2047u);
    return phase < 1024 ? phase - 512 : 1535 - phase;
}

inline int floorLand(int block, int width = 20 * 256)
{
    return block >= 0 ? block / width : -1 - ((-1 - block) / width);
}

inline unsigned char &townRevision();

// Revision 7: every new living world begins in temperate meadow, whatever its seed.
// The starter land and the eight lands around it keep Alpha's ordinary country
// (no savanna, ash, swamp or mushroom woods), and the climate within about 2.1 km
// of the first town is drawn into a mild green band (no snow, sand, red rock, jungle
// or autumn woods). The band fades back to the seeded climate by 2.9 km, about where
// that ring of ordinary lands ends, so the land past it keeps its own variety and every
// border blends exactly as before. Pure functions of position, identical on client and host.
constexpr int MeadowFullReach = 2100, MeadowEdgeReach = 2900;
inline bool meadowRing(int landX, int landY)
{
    const int dx = landX - StarterX / BlocksPerSceneryRecord, dy = landY - StarterY / BlocksPerSceneryRecord;
    return dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1;
}
// 1 near the first town, easing to 0 at MeadowEdgeReach. The caller gates on the revision.
inline float starterMeadow(int x, int y)
{
    const float dx = float(x - StarterX), dy = float(y - StarterY);
    const float d = std::sqrt(dx * dx + dy * dy);
    if (d <= float(MeadowFullReach)) return 1.f;
    if (d >= float(MeadowEdgeReach)) return 0.f;
    const float t = (float(MeadowEdgeReach) - d) / float(MeadowEdgeReach - MeadowFullReach);
    return t * t * (3.f - 2.f * t);
}
// Maps a seeded climate value into the temperate meadow band, keeping its order so
// neighbouring lands still differ a little. Heat 0.56..0.68 keeps Alpha's leaves green
// (greenChance = (t-0.5)*10), clear of snow (<0.3), hot rock (>0.75) and jungle (>0.8);
// humidity 0.42..0.58 keeps grass and woods, clear of dunes (<0.4) and jungle air (>0.6).
inline float meadowClimate(float value, float weight, bool heat)
{
    if (!(weight > 0.f)) return value;
    const float v = value < 0.f ? 0.f : value > 1.f ? 1.f : value;
    const float band = heat ? .56f + .12f * v : .42f + .16f * v;
    return value + (band - value) * weight;
}

#include "BiomeCountries.inl"

inline WildBiome wildBiome(const Land &land) { return wildLook(land.mixWild[0]).kind; }

// The share of each mixed country at this column over a belt of `half` blocks either side
// of a border (normalised; the nearest country has the largest share). Returns the count.
inline int countryWeights(const Land &land, float half, float w[3])
{
    float total = 0.f;
    for (int i = 0; i < land.mixCount; ++i) {
        float s = float(land.mixGap[i]) / half;
        s = s < 0.f ? 0.f : s;
        w[i] = s >= 1.f ? 0.f : 1.f - s * s * (3.f - 2.f * s);
        total += w[i];
    }
    for (int i = 0; i < land.mixCount; ++i) w[i] = total > 0.f ? w[i] / total : (i == 0 ? 1.f : 0.f);
    return land.mixCount;
}
// A biome kind drawn by share inside the border belt (trees, plants): 0..1023 picks.
inline int scatterCountry(const Land &land, unsigned pick, float half = 120.f)
{
    if (!land.organic || land.mixCount < 2) return 0;
    float w[3];
    countryWeights(land, half, w);
    float r = float(pick & 1023u) / 1024.f;
    for (int i = 0; i < land.mixCount; ++i) { if (r < w[i]) return i; r -= w[i]; }
    return 0;
}
inline Biome scatterBiome(const Land &land, unsigned pick, float half = 120.f)
{
    return land.organic ? land.mixBiome[scatterCountry(land,pick,half)] : land.biome;
}
// The share of one biome kind at this column over a belt of `half` blocks.
inline float biomeShare(const Land &land, Biome kind, float half)
{
    if (!land.organic) return land.biome == kind ? 1.f : 0.f;
    float w[3], share = 0.f;
    countryWeights(land, half, w);
    for (int i = 0; i < land.mixCount; ++i) if (land.mixBiome[i] == kind) share += w[i];
    return share;
}

// Two columns of one biome country (revision 7), or of one square land in older worlds.
// The chart's border markers follow it.
inline bool sameCountry(const Land &a, const Land &b)
{
    return a.organic ? a.country == b.country : a.x == b.x && a.y == b.y;
}

// The climate grid is independent of the 64-zone save container. A bounded warp
// softens the borders while keeping a single unambiguous town site in each land.
inline Land landAt(int seed, int blockX, int blockY, bool compact = false, bool living = false)
{
    Land land;
    const int width = living ? BlocksPerSceneryRecord : compact ? 12 * 256 : 20 * 256;
    int warpedX = blockX + wave(unsigned(blockY / 4) + unsigned(seed)) / 2;
    int warpedY = blockY + wave(unsigned(blockX / 4) + unsigned(seed) * 11u) / 2;
    land.x = floorLand(warpedX,width);
    land.y = floorLand(warpedY,width);
    int dx = warpedX - land.x * width, dy = warpedY - land.y * width;
    if (dx > (width/2)) dx = width - dx;
    if (dy > (width/2)) dy = width - dy;
    land.boundary = dx < dy ? dx : dy;
    land.key = landHash(unsigned(seed), land.x, land.y);
    int candidateX = land.x * width + (width/2) + (int(land.key % 9) - 4) * 128;
    int candidateY = land.y * width + (width/2) + (int((land.key >> 8) % 9) - 4) * 128;
    land.centerX = (candidateX / 2048) * 2048 + 1024;
    land.centerY = (candidateY / 2048) * 2048 + 1024;
    unsigned slot = (land.key >> 20) & 7u;
    land.biome = slot < 4 ? Biome(slot + 1) : Native;
    land.power = 1 + int((land.key >> 10) % 20);
    if (living && land.x == StarterX / width && land.y == StarterY / width) {
        land.biome = Native;
        land.power = 1;
    }
    land.country = land.key;
    land.edge = land.boundary;
    land.mixBiome[0] = land.biome;
    land.mixKey[0] = land.key;
    if (living && townRevision() >= 7) {
        // Revision 7: the biome is the large country of irregular outline (BiomeCountries.inl),
        // two or three to an Alpha region; the first town's countries are ordinary (meadow).
        const biome_country::Near n = biome_country::nearest(unsigned(seed), blockX, blockY);
        land.organic = true;
        land.biome = n.biome[0];
        land.country = n.key[0];
        land.mixCount = n.count;
        land.edge = 1 << 16;
        for (int i = 0; i < n.count; ++i) {
            land.mixBiome[i] = n.biome[i]; land.mixKey[i] = n.key[i]; land.mixGap[i] = n.gap[i];
            land.mixWild[i] = n.wild[i];
            if (i && (n.biome[i] != n.biome[0] || n.wild[i] != n.wild[0]) && n.gap[i] < land.edge)
                land.edge = n.gap[i];
        }
    }
    return land;
}


// Use the same regional grid as the climate and the map. A river's strength
// crosses both axes at a four-land junction and stays constant between two swamps.
inline float marshDrainage(int seed,int x,int y,bool compact,bool living)
{
    const Land here=landAt(seed,x,y,compact,living);
    if(here.organic) return 1.f-.62f*biomeShare(here,Swamp,144.f);
    constexpr int width=BlocksPerSceneryRecord, transition=144;
    const float local=here.biome==Swamp ? 1.f : 0.f;
    if(!living || here.boundary>=transition) return local ? .38f : 1.f;
    const int dx=x+wave(unsigned(y/4)+unsigned(seed))/2-here.x*width;
    const int dy=y+wave(unsigned(x/4)+unsigned(seed)*11u)/2-here.y*width;
    const int east=dx<width/2 ? -1 : 1, north=dy<width/2 ? -1 : 1;
    auto neighborWeight=[transition](int margin) {
        if(margin>=transition) return 0.f;
        const float t=float(margin)/float(transition);
        return .5f*(1.f-t*t*(3.f-2.f*t));
    };
    const float wx=neighborWeight(east<0 ? dx : width-dx);
    const float wy=neighborWeight(north<0 ? dy : width-dy);
    auto marsh=[&](int col,int row) {
        // The bounded grid warp cannot move a region midpoint across an edge.
        return landAt(seed,col*width+width/2,row*width+width/2,compact,living).biome==Swamp ? 1.f : 0.f;
    };
    const float westEast=wx>0 ? local+(marsh(here.x+east,here.y)-local)*wx : local;
    float wet=westEast;
    if(wy>0) {
        const float neighbor=marsh(here.x,here.y+north);
        const float other=wx>0 ? neighbor+(marsh(here.x+east,here.y+north)-neighbor)*wx : neighbor;
        wet+=(other-westEast)*wy;
    }
    return 1.f-.62f*wet;
}

// Pick one regional seat from each consecutive group of three lands. A sea-only
// candidate stays water. The other settlements in that group remain rural or trading towns.
inline bool regionalSeat(unsigned seed,const Land &land)
{
    const int group=floorLand(land.x,3);
    return land.x-group*3==int(landHash(seed^0xa31c47u,group,land.y)%3u);
}

// Neighboring market territories meet between seats. On successive bands the
// seat advances one or two lands, so two grand cities cannot share a border.
// Each band still gives exactly one of every three regions a seat before water.
inline int seatIndex(unsigned seed,const Land &land,int &across)
{
    const unsigned orientation=landHash(seed,319,821);
    const int along=orientation&1?land.y:land.x;
    across=orientation&1?land.x:land.y;
    const int pitch=31+int((orientation>>8)%23);
    const int rise=8+int((orientation>>17)%17);
    int phase=across+floorLand(across*rise+int(orientation%97),pitch);
    if(orientation&2)phase=-phase;
    return along-phase-int((orientation>>4)%3);
}
inline bool spacedRegionalSeat(unsigned seed,const Land &land)
{
    int across;
    const int index=seatIndex(seed,land,across);
    return index-floorLand(index,3)*3==0;
}

inline float localClimate(const Land &land,float broad,bool heat)
{
    // Regional species, surface materials and tree selection consume the same physical climate.
    if (land.organic) {
        // Revision 7: the country's own climate, blended across its border belt (160 blocks).
        float w[3], local = 0.f;
        countryWeights(land, 160.f, w);
        for (int i = 0; i < land.mixCount; ++i) local += w[i] * biome_country::climate(land.mixBiome[i], land.mixKey[i], heat);
        return local;
    }
    const float heatBands[]={0.f,.87f,.42f,.66f,.51f};
    const float wetBands[]={0.f,.13f,.21f,.93f,.78f};
    unsigned pick=heat ? land.key>>14 : land.key;
    float local=land.biome==Native ? float(pick%101)/100.f :
        (heat ? heatBands[land.biome] : wetBands[land.biome]) + (int(pick%11)-5)*.01f;
    float t=land.boundary<192 ? land.boundary/192.f : 1.f;
    t=t*t*(3.f-2.f*t);
    return broad+(local-broad)*t;
}

inline const wchar_t *biomeName(Biome biome)
{
    const wchar_t *names[] = { L"", L"Savanna", L"Dead Lands", L"Swamp", L"Mushroom Woods" };
    return names[biome];
}

enum TownSize { Village, City, Capital, TradingVillage };
inline bool openMarketTown(TownSize size) { return size==Village || size==TradingVillage; }
// The regional seat and old fortified-town draws keep their exact locations.
// A separate charter bit selects wholesale villages among the smaller markets.
inline float marketRadius(bool fortified,unsigned charter,unsigned version) {
    if(fortified)return 400.f;
    return version>=3 && (charter>>8)%3==0 ? 300.f : 180.f;
}

inline TownSize townSize(float radius)
{
    if(radius==300.f)return TradingVillage;
    return radius >= 700 ? Capital : radius >= 395 ? City : Village;
}

struct TownPlan {
    int cx, cy, extent, spacing;
    unsigned key;
    TownSize size;
    bool turn;
    bool compact;
    Biome workshopLand=Native;
    bool houseLanes=false;
    unsigned territory=0; // identity::territory of a living market world's town, 0 when unassigned
    unsigned char revision=0; // townRevision() of the running world (m_marketTerritories in living worlds, else 0)
    // Patch 731: the country the town stands in (roadsurf::Ground: meadow 0, forest, snow, desert, swamp,
    // mountain, ash, savanna, spore, jungle), set by the house builder, which reads it at the town's centre.
    unsigned char country=0;
};

// The running world's town revision. World::setup sets it on every exit (m_marketTerritories
// in a living world, 0 otherwise) before any zone generates, so every townPlan() caller -
// streets, terrain, ward, residents, roads, freight, map - builds the same plan and agrees on
// floors. Client and dedicated server each set it from their own World.
inline unsigned char &townRevision() { static unsigned char revision=0; return revision; }

constexpr int GrandExtent = 800;   // a grand capital's frame: 800 to 820 blocks from its square to its wall
// The one switch for the wide capital (frame, pool, the seat record's reach): off, a seat is as patch 707 left it.
// Patch 710 turns it on in play. The hidden test harness can still ask for the patch 707 capital, to compare
// (NOVA_PLAYTEST_UI with NOVA_GRAND_NARROW).
constexpr bool GrandWide = true;
inline bool grandWide()
{
    static const bool on = GrandWide && !(std::getenv("NOVA_PLAYTEST_UI") && std::getenv("NOVA_GRAND_NARROW"));
    return on && townRevision() >= 7;
}
inline TownPlan townPlan(int seed, int cx, int cy, float radius,bool living=false)
{
    TownSize size = townSize(radius);
    unsigned key = landHash(unsigned(seed), cx / 256, cy / 256);
    int extent = size == Capital ? 490 : size == City ? 290 : 115;
    int spacing = size == Capital ? 192 : 112;
    // These radius values identify records from the compact generator on disk and on the wire.
    const bool compact = radius == 180.f || radius == 300.f || radius == 400.f || radius == 704.f;
    if (compact) {
        extent = size == Capital ? 257+int(key%36) : size == City ? 164+int(key%25) :
                 size == TradingVillage ? 141+int(key%15) : 118+int(key%12);
        spacing = size == Capital ? 103+int((key>>7)%12) : size == City ? 80+int((key>>7)%9) :
                  size == TradingVillage ? 76+int((key>>7)%6) : 70+int((key>>7)%7);
    }
    // Patch 709 (the player, 2026-12-07: "This grand city is still way too small. You could make it at least 10
    // times bigger if this is supposed to be a grand capital huge ass high level city."): a revision-7
    // seat's frame is three times as wide, about ten times the ground. That is as much as its 2048-block
    // square of the world holds: the seat stands 128 past the square's middle, so the short side has 896
    // blocks, and the town's ground needs a skirt to ease into the country. Its street spacing (the square,
    // the civic lots, the river's line) is unchanged; OrganicStreets.inl lays the ring avenues, avenues and
    // lanes that fill the ground between the old city and the wall.
    if (compact && size == Capital && grandWide()) extent = GrandExtent + int(key % 21);
    TownPlan plan = {cx, cy, extent, spacing, key, size, (key & 1u) != 0, compact};
    plan.houseLanes=living && compact;
    plan.revision=townRevision();
    return plan;
}

// The frame a seat had before patch 709 widened it. What was placed by the old wall and should stay where
// it was keeps to this: the traveller's own home, and how deep the town's cellars go.
// Test harness only: a number of the wide capital's layout, tried from the environment without a rebuild.
inline int grandTune(const char *name, int fallback)
{
    if (!std::getenv("NOVA_PLAYTEST_UI")) return fallback;
    const char *given = std::getenv(name);
    return given && *given ? std::atoi(given) : fallback;
}
// Patch 731 (the player, 2026-12-09: "the further you get towards the center, the higher in elevation everything
// is. So it feels more huge and grand"): a wide capital's old city stands on a height, this many blocks over
// the ground at its outer wall, and the wards between step down to the wall in two terraces
// (OrganicStreets.inl buildGround). Its record's height is raised by as much (WorldGeneration.cpp).
inline int grandRise()
{
    static const int rise = grandTune("NOVA_GRAND_RISE", 34);
    return rise;
}
// Patch 731 (the player: "The world should be generated first, and then the town on top of that area ... Not adding
// in a river just because there's a city there"): a wide capital makes no water of its own. The country's
// rivers are kept out of its heart only (GrandDryCore blocks from the square, fading over GrandDryFade), and
// a seat is founded only where no river of the country runs within GrandClearReach (GrandSeats.h); past
// that the rivers run where the land sends them and the city's wall stops short of them (grandShape).
constexpr int GrandDryCore = 450, GrandDryFade = 80, GrandClearReach = 560;
inline int innerExtent(const TownPlan &p)
{
    return p.compact && p.size == Capital && p.extent >= GrandExtent ? 257 + int(p.key % 36) : p.extent;
}

struct StreetColumn {
    int u, v, extent, waterOffset, waterRadius, bridge, wall, gate;
    bool within, road, plaza, garden, crossing, channel;
    int basinRun=-1, basinLift=0;
    bool householdPath=false;
    bool river=false;   // patch 707: the water here is a grand capital's river (TownRiver.inl), not a canal
    bool oldWall=false; // patch 709: this wall is the old city's, inside a wide capital (organic::oldWallGap)
};

inline int magnitude(int n) { return n < 0 ? -n : n; }
inline bool avenueLamp(const StreetColumn &column,bool livingGeography) {
    const int u=magnitude(column.u),v=magnitude(column.v);
    return (!livingGeography || !column.channel) &&
           ((u%48==12 && v==8) || (v%48==12 && u==8));
}
inline int largest(int a, int b) { return a > b ? a : b; }

constexpr int townGuildU=-32, townGuildV=-21;
inline int townPublicFloor(const TownPlan &,int recordHeight) { return recordHeight<10 ? 10 : recordHeight; }
// 2.2.9 (the player: "The guild is SUPER small"): a revision-7 guild hall's walls in its own frame
// (i = u - townGuildU, j = v - townGuildV): east wall i 10 and street wall j 8 as before, the west
// wall at i -21 (i -10 in a trading village, whose trading yard lies west of it) and the south
// wall at j -13, so 32 x 22 (21 x 22). TownGuildHall.cpp builds it; the guild lot below, the
// civic lot (OrganicStreets.inl civicLot) and the street parcel claim (WorldGeneration.cpp)
// reserve it with a block of margin, and road carving keeps out of it (townInterior).
constexpr int guildHallEast=10, guildHallNorth=8, guildHallSouth=-13;
inline int guildHallWest(TownSize size) { return size==TradingVillage ? -10 : -21; }
inline bool townPublicPlot(int u,int v)
{
    if (magnitude(u)<=13 && magnitude(v)<=13) return true;
    if (townRevision()>=7)
        return u>=townGuildU-22 && u<=-5 && v>=townGuildV+guildHallSouth-1 && v<=townGuildV+9;
    return u>=townGuildU-10 && u<=-5 && v>=townGuildV-9 && v<=townGuildV+9;
}
inline bool guildHallColumn(const TownPlan &p,int u,int v,int margin)
{
    return p.revision>=7 && u>=townGuildU+guildHallWest(p.size)-margin && u<=townGuildU+guildHallEast+margin &&
           v>=townGuildV+guildHallSouth-margin && v<=townGuildV+guildHallNorth+margin;
}
inline bool tradingYard(const TownPlan &p,int u,int v) {
    return p.size==TradingVillage && u>=-71 && u<=-43 && v>=-29 && v<=-7;
}
inline int avenueDistance(int axis,int spacing)
{
    const int a=magnitude(axis), b=magnitude(a-spacing), c=magnitude(a-spacing*2);
    return a<b ? (a<c ? a:c) : (b<c ? b:c);
}

// Patch 705 (the player, 2026-12-07: "The capital grand city needs to be like a kingdom ... That castle is
// wimpy as shit and it's super small. I wanted a whole ass grand kingdom. Like absolutely massive." /
// "There's no interesting structures or anything. It's all just simple houses of different shapes."):
// a revision-7 capital's grand precincts, in plan (u,v). The citadel's takes the old 37 x 55 hall lot
// and the whole quarter behind it (153 x 147, north of the west street); the exchange's lies north
// of the ward quarter, the arena's south-west beyond the canal and its basins, the college's in the
// north-east. Every plan of the town keeps them clear exactly as it kept the hall lot (civicHallPlot,
// organic::civicLot, the town's outline and its level ground), and CityQuarters.inl raises the
// buildings (GrandCitadel.inl, GrandLandmarks.inl). All four fit inside the smallest capital's wall
// (extent 257) and clear the canal of the widest (spacing 114).
struct Precinct { int u0, v0, u1, v1; };
enum { PrecinctCitadel, PrecinctExchange, PrecinctArena, PrecinctCollege, PrecinctGardens, PrecinctTourney, PrecinctCount };
inline bool grandCapital(const TownPlan &p) { return p.compact && p.revision >= 7 && p.size == Capital; }
inline Precinct grandPrecinct(int which)
{
    static const Precinct lots[PrecinctCount] = {{-186, 8, -34, 154}, {36, 74, 110, 168}, {-106, -210, -36, -142}, {126, 76, 190, 136},
        // The south bank's lawns: the royal gardens between the canal and the arena, the tourney field east of the basin.
        {-110, -136, -32, -76}, {112, -150, 196, -96}};
    return lots[which];
}
inline int grandPrecinctAt(const TownPlan &p, int u, int v, int margin = 0)
{
    if (!grandCapital(p)) return -1;
    for (int i = 0; i < PrecinctCount; ++i) {
        const Precinct q = grandPrecinct(i);
        if (u >= q.u0 - margin && u <= q.u1 + margin && v >= q.v0 - margin && v <= q.v1 + margin) return i;
    }
    return -1;
}

inline bool civicHallPlot(const TownPlan &town, int u, int v)
{
    if (grandCapital(town)) return grandPrecinctAt(town, u, v) >= 0;
    return town.size == Capital && magnitude(u+48) <= 18 && v >= 0 && v <= 54;
}

inline bool startingCapital(const TownPlan &p) { return (p.compact && p.cx==StarterX && p.cy==StarterY) || (p.cx == 8397824 && p.cy == 8397824 && p.size == Capital) || (p.compact && p.cx == 8397952 && p.cy == 8397952); }

inline int terrace(const TownPlan &plan,int v);
inline int cityBasinRun(const TownPlan &plan,int u,int v) {
    if (!plan.compact || plan.size!=Capital)return -1;
    if (grandCapital(plan)) return -1;   // patch 707: a grand capital has a river and one lake, no basins
    const int side=u<0 ? magnitude(v) : magnitude(v+plan.spacing);
    if(side>(u<0 ? 7 : 3))return -1;
    const int au=magnitude(u);
    return (au<plan.spacing-au ? au : plan.spacing-au)-24;
}
inline int cityBasinLift(const TownPlan &plan,int v,int run) {
    return terrace(plan,v)+(run>=8?4:run/2);
}

// Patch 711: the running world's seed-only wild surface (the bare land before any town or record), for
// what a town's plan must know of its landscape before a single zone is made: whether a river would lie
// in the land there. World::publishCrownGround sets it; it answers false until a living revision-7 world
// is set up (WorldGeneration.cpp worldWild).
using WildSurface = bool (*)(int x, int y, float &height);
inline std::atomic<WildSurface> &wildSurface() { static std::atomic<WildSurface> f{nullptr}; return f; }
// Counts the worlds whose ground has been published: what was read from one world's ground is read again
// for the next.
inline std::atomic<unsigned> &wildEpoch() { static std::atomic<unsigned> n{0}; return n; }
#include "TownRiver.inl"
// Where a town's waterside lantern and its angling pool stand (plan v at u 8 and 10): beside the canal, or
// on a grand capital's river bank and in its channel.
inline int watersideLanternV(const TownPlan &p) { return townriver::flows(p) ? -38 : -p.spacing/2+14; }
inline int watersidePoolV(const TownPlan &p) { return townriver::flows(p) ? -56 : -p.spacing/2; }
#include "TownHouseLanes.inl"
#include "OrganicStreets.inl"

inline StreetColumn streetAt(const TownPlan &plan, int bx, int by)
{
    StreetColumn c = {};
    c.u = plan.turn ? by - plan.cy : bx - plan.cx;
    c.v = plan.turn ? bx - plan.cx : by - plan.cy;
    int au = magnitude(c.u), av = magnitude(c.v);
    // The offsets produce a stepped perimeter while leaving an open gate at each avenue.
    c.extent = plan.extent - (av > plan.extent * 2 / 3 ? 32 : 0);
    c.within = au <= c.extent + 9 && av <= plan.extent + 9;
    int lateral = magnitude(au - plan.spacing);
    int avenue = au < lateral ? au : lateral;
    c.bridge = c.u < -plan.spacing / 2 ? 0 : c.u > plan.spacing / 2 ? 2 : 1;
    // Straight stretches under the crossings tie the bridge approaches exactly to both banks.
    int wiggle = avenue > 16 ? (avenue - 16) / 4 : 0;
    if (wiggle > 12) wiggle = 12;
    c.waterOffset = c.v + plan.spacing / 2 + (c.u < 0 ? -wiggle : wiggle);
    c.waterRadius = c.bridge == 2 ? 18 : c.bridge == 1 ? 10 : 14;
    const bool river = townriver::flows(plan);
    c.river = river;
    if (river) {
        // Patch 707: a grand capital's water is its river (TownRiver.inl); the river pass digs and fills it.
        const townriver::Section s = townriver::section(plan, c.u);
        c.waterOffset = int(std::lround(float(c.v) - s.centre));
        c.waterRadius = int(std::lround(s.core)) + townriver::Bank;
    }
    // Patch 711: a wide capital the land gave no river has no water at all (TownRiver.inl dry).
    const bool dry = !river && townriver::dry(plan);
    if (dry) { c.waterOffset = 4096; c.waterRadius = 0; }
    c.channel = magnitude(c.waterOffset) <= c.waterRadius;
    if (plan.size == Capital && avenue > 28 && !river && !dry) {
        // Separate basins follow opposite bends in the canal. Both spillways stay clear of bridge abutments.
        int dx = au - plan.spacing/2;
        int dy = c.waterOffset - (c.u < 0 ? 27 : -30);
        int rx = c.u < 0 ? 53 : 42;
        int ry = c.u < 0 ? 35 : 39;
        if (magnitude(dx) <= rx && magnitude(dy) <= ry)
            c.channel |= dx*dx*ry*ry + dy*dy*rx*rx <= rx*rx*ry*ry;
    }
    if (organic::active(plan)) {
        // Revision 7: the streets are the town's own curving network (OrganicStreets.inl),
        // not rows and avenues. Only a real road crosses the canal, on a bridge.
        c.road = organic::net(plan).nearest(c.u,c.v) <= 0.f;
        // 2.2.17: a grand city's back alleys are streets too (City and Capital only).
        if (!c.road && (plan.size == City || plan.size == Capital) && organic::alleyAt(plan,c.u,c.v)) c.road = true;
        c.plaza = au <= 27 && av <= 25;
        c.garden = magnitude(c.u + plan.spacing / 2) < 22 && magnitude(c.v - plan.spacing / 2) < 26;
        // Patch 705: a capital's old turf plot lies inside the citadel's precinct now.
        if (c.garden && grandPrecinctAt(plan, c.u, c.v) >= 0) c.garden = false;
        c.crossing = c.road && (c.channel || magnitude(c.waterOffset) <= c.waterRadius + 9);
        // The wall follows the town's own outline (organic::outline), not its square frame;
        // a gate opens wherever a main street runs out through it (one per road direction).
        const float out=organic::outside(plan,c.u,c.v);
        if (std::fabs(out) <= 2.f) c.wall = au > av ? 2 : 1;
        else if (out < -40.f && organic::oldWallGap(plan,c.u,c.v) <= 1.6f) { c.wall = au > av ? 2 : 1; c.oldWall = true; }
        {
            float along=0,across=0;int half=4;
            c.gate = organic::nearGate(plan,c.u,c.v,along,across,half) && std::fabs(along)<=6.f ?
                int(across)-half+6 : 99;
            if (c.gate < 0) c.gate = 0;
        }
        if (!openMarketTown(plan.size)) {
            // A walled town keeps its outer lane just outside the wall.
            const bool belt=std::fabs(out-7.f)<=2.f;
            c.road=c.road || belt;
            // 2.2.9 (the player, FEEDBACK 61: "there's a road that goes around that broke the river"):
            // where the outer lane meets the canal it crosses on a deck (the crossing branch of
            // buildTownStreets) and the water runs on beneath; it used to fill the channel.
            if (c.road && !c.crossing && belt) c.crossing=c.channel;
        } else {
            c.wall=0;
            c.channel=false;
            c.crossing=false;
        }
        if (townPublicPlot(c.u,c.v) || tradingYard(plan,c.u,c.v)) {
            c.channel=false;
            c.crossing=false;
            c.plaza=true;
        }
        const int basinRun=cityBasinRun(plan,c.u,c.v);
        if(basinRun>=0 && c.road && c.crossing) {
            c.basinRun=basinRun;
            c.basinLift=cityBasinLift(plan,c.v,basinRun);
        }
        return c;
    }
    c.crossing = avenue <= 6 && magnitude(c.waterOffset) <= c.waterRadius + 9;
    c.plaza = au <= 27 && av <= 25;
    c.garden = magnitude(c.u + plan.spacing / 2) < 22 && magnitude(c.v - plan.spacing / 2) < 26;
    c.road = avenue <= (au < plan.spacing / 2 ? 7 : 4) || av <= 7 ||
             magnitude(av - plan.spacing) <= 3 || magnitude(au - plan.spacing * 2) <= 2 ||
             magnitude(av - plan.spacing * 2) <= 2;
    if(plan.houseLanes && c.within) {
        const int row=(av+plan.spacing/2)/plan.spacing;
        if(row>0 && row<=2 && magnitude(av-row*plan.spacing)<=10) {
            const int settled=(c.v<0?-1:1)*row*plan.spacing;
            const int bend=houseRowCenter(plan,c.u,settled);
            c.road=avenue<=(au<plan.spacing/2?7:4) || magnitude(au-plan.spacing*2)<=2 ||
                   magnitude(c.v-bend)<=(row==1?3:2);
        }
        const int court=streetBay(c.v,plan.spacing);
        if(!c.road && (!c.channel || openMarketTown(plan.size)) && !c.plaza && !c.garden &&
           magnitude(c.v-court*plan.spacing-plan.spacing/2)<=12) {
            const auto lane=householdLane(plan,c.u,court);
            c.householdPath=lane.open && lane.distance(c.u,c.v)<=2;
            c.road|=c.householdPath;
        }
    }
    if (au <= c.extent && magnitude(av - plan.extent) <= 2)
        c.wall = 1;
    if (av <= plan.extent && magnitude(au - c.extent) <= 2)
        c.wall = 2;
    if (magnitude(av - (plan.extent * 2 / 3)) <= 2 && au >= plan.extent - 32 && au <= plan.extent)
        c.wall = 1;
    c.gate = plan.compact ? avenueDistance(c.wall == 1 ? c.u : c.v,plan.spacing) : (c.wall == 1 ? avenue : av);
    if (plan.compact) {
        // A walkable outer lane collects irregular country paths and turns them
        // toward the avenue gates, including where the perimeter steps inwards.
        const int setback=plan.extent*2/3;
        bool belt=(magnitude(au-c.extent-6)<=2 && av<=plan.extent+8) ||
                  (magnitude(av-plan.extent-6)<=2 && au<=c.extent+8) ||
                  (magnitude(av-setback-5)<=2 && au>=plan.extent-27 && au<=plan.extent+8);
        if (belt && magnitude(av-setback-5)<=2 && au<=plan.extent+8) c.within=true;
        c.road=c.road || belt;
        if (c.road && !c.crossing && belt) c.channel=false;
    }
    if (plan.compact && openMarketTown(plan.size)) {
        c.wall=0;
        c.channel=false;
        c.crossing=false;
    }
    if (plan.compact && (townPublicPlot(c.u,c.v) || tradingYard(plan,c.u,c.v))) {
        c.channel=false;
        c.crossing=false;
        c.plaza=true;
    }
    // The two broad city basins reach streets running across the original
    // canal avenues. Carry each carriageway over its own basin, with a dry
    // abutment before the first wet column on both sides of the bend.
    const int basinRun=cityBasinRun(plan,c.u,c.v);
    if(basinRun>=0) {
        c.crossing=true;c.basinRun=basinRun;
        c.basinLift=cityBasinLift(plan,c.v,basinRun);
    }
    return c;
}

// A gentle grade resolves into individual one-block steps along the same path
// used by actors and by the map. The watercourse sits on the lowest terrace.
inline int terrace(const TownPlan &plan, int v)
{
    // Revision 7 reads the town ground; callers that know u use terraceAt().
    if (organic::active(plan)) return organic::lift(plan,0,v);
    if (plan.compact && plan.revision>=6) {
        // Revision 6: the town lies in a valley. The square, ward quarter, guild and (in
        // fortified towns and seats) the canal, bridges and basins keep the level floor; beyond
        // it each side climbs one block every few blocks of street - steeper on the town's
        // seeded uphill side - to a cap set by its size. Rows along u stay level; the avenues
        // and side walls climb in single walkable steps.
        int low=-32;
        if(!openMarketTown(plan.size))low=plan.size==Capital ? -(plan.spacing+40) : -(plan.spacing/2+40);
        if(v>=low && v<=58)return 0;
        const bool up=v>58, steep=up==(((plan.key>>13)&1u)!=0);
        const int base=plan.size==Capital?8:plan.size==City?9:plan.size==TradingVillage?10:11;
        const int cap=plan.size==Capital?12:plan.size==City?10:plan.size==TradingVillage?8:6;
        const int rise=(up?v-58:low-v)/(steep?base:2*base);
        return rise<cap?rise:cap;
    }
    if (plan.compact && v>=-32 && v<=58) return 0;
    int distance = plan.compact ? (v<0 ? -v-32 : v-58) : magnitude(v + plan.spacing / 2) - 32;
    return distance > 0 ? distance / 26 : 0;
}

// The street level above the town's public floor at plan (u,v): revision 7 follows the
// real hillside (OrganicStreets.inl); older towns keep their terraces along v.
inline int terraceAt(const TownPlan &plan,int u,int v)
{
    return organic::active(plan) ? organic::lift(plan,u,v) : terrace(plan,v);
}

inline int bridgeLift(const StreetColumn &column)
{
    if(column.basinRun>=0)return column.basinLift;
    if (!column.crossing || column.bridge != 1) return 0;
    int rise = (column.waterRadius + 9 - magnitude(column.waterOffset)) / 2;
    return rise > 4 ? 4 : rise;
}

}
}
