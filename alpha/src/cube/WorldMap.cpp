// WorldMap caches and draws zone and landscape tiles.
#include "cube/WorldMap.h"
#include "cube/VigilLand.h"
#include "cube/ChartTileCache.h"
#include "cube/TownGuild.h"
#include "cube/NovaShopIcons.h"
#include "cube/TravelWays.h"
#include "cube/WorldDimensions.h"
#include "cube/WollayLands.h"
#include "cube/WollayAtlas.h"
#include "cube/MineCorner.h"
#include "cube/MapPins.h"
#include "cube/WollayLandGeneration.h"
#include <memory>

#include <math.h>
#include <cmath>
#include <stdlib.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <set>
#include <sstream>
#include <map>
#include <iostream>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include <zlib.h>
#undef compress

#include "cube/BytesIO.h"
#include "cube/Creature.h"
#include "cube/Spawn.h"
#include "cube/CreatureIds.h"
#include "cube/CubeShader.h"
#include "cube/Sprite.h"
#include "cube/SpriteIds.h"
#include "cube/WorldBlocks.h"
#include "cube/CountryView.h"
#include "cube/NovaPerf.h"

namespace cube {

// Loads the marker and tile sprites; the grids start empty.
namespace {
// WorldMap is embedded by value in the public controller ABI. Attach the chart state
// by instance without moving any existing engine or third-party mod field.
std::mutex chartOwnersMutex;
std::map<WorldMap *, PersonalMap> chartOwners;
// 2.2.9 guild expedition sites per map (drawGuildSites). Its lock is never held while taking
// chartOwnersMutex (clear() takes it inside that lock, so the order is always chart, then sites).
struct GuildSites { bool loaded=false; std::set<long long> at; };
std::mutex guildSitesMutex;
std::map<WorldMap *, GuildSites> guildSites;
// 2.2.15: survey tiles built by loadZone (under the world's zone lock) wait here for their write to
// the chart file until the map thread has let the zones go (flushSurveyWrites). A tile write that
// met a busy, slow disk held every zone reader for seconds (sampled: Database::write < loadZone).
std::mutex deferredSurveyMutex;
std::map<WorldMap *, std::vector<std::pair<std::string, BytesIO>>> deferredSurveys;
// 2.2.15 places townsfolk told the traveler of (TownRumors.h); under guildSitesMutex too.
struct RumorSites { bool loaded=false; std::vector<plasma::Vector<4, int>> at; };
std::map<WorldMap *, RumorSites> rumorSites;
std::map<WorldMap *, RumorSites> pinSites;   // patch 723: the traveler's own pins (MapPins.h); same lock
#include "ChartFootsteps.inl"
#include "BlueChart.inl"
#include "SeenCountry.inl"
#include "LandShape.inl"
const int MarkerSpriteExtent = 4;
enum {
    MapTilePlains = 0
};
enum {
    MapTileVillage = 1
};
enum {
    MapTileForest = 2
};
enum {
    MapTileMountains = 3
};
enum {
    MapTileHills = 4
};
}

WorldMap::WorldMap(IDirect3DDevice9 *device, World *world, CubeShader *shader)
    : m_hoveredZone(-1, -1),
      m_selectedZone(-1, -1),
      m_canTeleport(false),
      m_device(device),
      m_shader(shader),
      m_world(world),
      m_clock(0),
      m_discovered(0),
      m_formatVersion(1)
{
    m_markerSprite = new Sprite(device, false);
    // Marker voxels use a dark gray border and a white center.
    m_markerSprite->resize(MarkerSpriteExtent, MarkerSpriteExtent, MarkerSpriteExtent);
    for (int x = 0; x < MarkerSpriteExtent; x++) {
        for (int y = 0; y < MarkerSpriteExtent; y++) {
            if (x >= 1 && y >= 1 && x <= 2 && y <= 2)
                m_markerSprite->voxel(x, y, 0) = plasma::Vector<3, unsigned char>(255, 255, 255);
            else
                m_markerSprite->voxel(x, y, 0) = plasma::Vector<3, unsigned char>(10, 10, 10);
        }
    }
    m_markerSprite->updateMesh();

    for (int x = 0; x < 1024; x++) {
        for (int y = 0; y < 1024; y++) {
            m_regions[x][y] = 0;
            m_landscape[x][y] = 0;
        }
    }

    m_skullSprite = new Sprite(device, false);
    m_skullSprite->load("skull.cub", 0, true);

    m_tileSprites.push_back(new Sprite(device, false));
    m_tileSprites[MapTilePlains]->load("map-tile-plains.cub", 0, true);
    m_tileSprites.push_back(new Sprite(device, false));
    m_tileSprites[MapTileVillage]->load("map-tile-village.cub", 0, true);
    m_tileSprites.push_back(new Sprite(device, false));
    m_tileSprites[MapTileForest]->load("map-tile-forest.cub", 0, true);
    m_tileSprites.push_back(new Sprite(device, false));
    m_tileSprites[MapTileMountains]->load("map-tile-mountains.cub", 0, true);
    m_tileSprites.push_back(new Sprite(device, false));
    m_tileSprites[MapTileHills]->load("map-tile-hills.cub", 0, true);

    InitializeCriticalSectionAndSpinCount(&m_zoneLock, 0x80000400);
    InitializeCriticalSectionAndSpinCount(&m_regionLock, 0x80000400);
}

ZoneTile::ZoneTile()
    : m_baseZ(0),
      m_sprite(0),
      m_cacheUnavailable(false),
      m_needsRebuild(false),
      m_appearanceTime(0),
      m_flags(0)
{}

WorldMap::~WorldMap()
{
    for (std::vector<Sprite *>::iterator it = m_tileSprites.begin(); it != m_tileSprites.end(); ++it)
        delete *it;
    clear();
    DeleteCriticalSection(&m_zoneLock);
    DeleteCriticalSection(&m_regionLock);
    std::lock_guard<std::mutex> lock(chartOwnersMutex);
    chartOwners.erase(this);
    blueBoards.erase(this);
    land_shape::forget(*this);
}

ZoneTile::~ZoneTile()
{
    if(m_sprite)forgetShape(this);
    delete m_sprite;
}

inline void WorldMap::unloadLandscape(int x, int y)
{
    if (x < 0 || y < 0 || x >= 1024 || y >= 1024)
        return;
    LandscapeTile *tile = m_landscape[x][y];
    if (!tile)
        return;
    saveLandscape(x, y);
    EnterCriticalSection(&m_regionLock);
    EnterCriticalSection(&m_zoneLock);
    m_landscape[x][y] = 0;
    LeaveCriticalSection(&m_zoneLock);
    LeaveCriticalSection(&m_regionLock);
    delete tile;
}

// Opens "Save/map_<world name>.db" for a named world and reads the discovered count from it.
PersonalMap &WorldMap::personalMap()
{
    std::lock_guard<std::mutex> lock(chartOwnersMutex);
    return chartOwners[this];
}

void WorldMap::open()
{
    open({}, {}, false);
}

void WorldMap::open(const std::string &owner,const std::string &endpoint,bool returning)
{
    clear();
    if (!m_world->getName().empty()) {
        std::stringstream path;
        path << "Save/map_" << m_world->getName() << ".db";
        if (!m_database.open(path.str())) return;
        BytesIO data;
        // A host can recreate its save with the same address and seed. The
        // new territory layout can place different towns on that same terrain.
        const bool newRemote=m_world->m_marketTerritories && !endpoint.empty();
        const auto authority=newRemote?endpoint+"/territories-"+std::to_string(m_world->m_marketTerritories):endpoint;
        if (personalMap().bind(m_database,owner,m_world->getSeed(),authority,returning && !newRemote) &&
            personalMap().read(m_database,"discovered",data) && data.size()==sizeof(m_discovered))
            data.read(&m_discovered, sizeof(m_discovered));
        auto &ownerMap=personalMap();
        if(!ownerMap.prefix.empty()) {
            BytesIO format;
            bool exists=false;
            if(m_database.readOptional(ownerMap.prefix+"footsteps-format",format,exists)) {
                char retain=0;
                if(!exists) {
                    retain=m_discovered>0 ? 1:0;
                    if(!m_database.insertIfMissing(ownerMap.prefix+"footsteps-format",&retain,1))retain=0;
                } else if(format.size()==1)format.read(&retain,1);
                std::lock_guard<std::mutex> hold(chartOwnersMutex);
                trailOwners[this].retainEarlierTiles=retain==1;
            }
        }
    }
}

namespace {
const int LoadedZoneRetentionRadius = 10;
const int LoadedLandscapeRetentionRadius = 8;
}

void WorldMap::cleanUp(int x, int y)
{
    // The worker checkpoints each affected region once per cleanup (about one second).
    // A cached terrain sprite can be reused without ever passing through the mesh writer.
    std::set<std::pair<int,int>> changed;
    EnterCriticalSection(&m_zoneLock);
    changed.swap(personalMap().changedRegions);
    LeaveCriticalSection(&m_zoneLock);
    for (const auto &area:changed) saveRegion(area.first,area.second);
    for (int i = 0; i < 1024; i++) {
        for (int j = 0; j < 1024; j++) {
            MapRegion *region = m_regions[i][j];
            if (!region)
                continue;
            for (int tileX = 0; tileX < 64; tileX++) {
                for (int tileY = 0; tileY < 64; tileY++) {
                    // && binds first: a tile without a model is still unloaded when far in y (unloadZone ignores it).
                    if (region->m_tiles[tileX][tileY].m_sprite && abs(i * 64 + tileX - x) > LoadedZoneRetentionRadius ||
                        abs(j * 64 + tileY - y) > LoadedZoneRetentionRadius)
                        unloadZone(i * 64 + tileX, j * 64 + tileY);
                }
            }
        }
    }
    for (int i = 0; i < 1024; i++) {
        for (int j = 0; j < 1024; j++) {
            if (!m_landscape[i][j])
                continue;
            if (abs(i - x / 64) > LoadedLandscapeRetentionRadius || abs(j - y / 64) > LoadedLandscapeRetentionRadius)
                unloadRegion(i, j);
            if (abs(i - x / 64) > LoadedLandscapeRetentionRadius || abs(j - y / 64) > LoadedLandscapeRetentionRadius)
                unloadLandscape(i, j);
        }
    }
}

// The buffer is sized for the worst case (1.1 times the input plus 12 bytes), then cut to the
// deflated size.
void compress(const std::vector<char> &data, std::vector<char> &result)
{
    uLong dataSize = (uLong)data.size();
    uLongf size = (uLongf)(dataSize * 1.1) + 12;
    result.resize(size);
    ::z_compress((Bytef *)&result[0], &size, (const Bytef *)&data[0], dataSize);
    result.resize(size);
}

unsigned long long WorldMap::chartInk(int zx,int zy,bool oldVisit) {
    auto &owner=personalMap();
    std::lock_guard<std::mutex> hold(chartOwnersMutex);
    // Called from the frame (map, overlay, discovery): an unread sheet reads as blank until the
    // map thread has loaded it, instead of a SQLite read that waits on the map thread's writes.
    auto *entry=cachedSheet(trailOwners[this],owner,m_database,zx,zy,oldVisit);
    return entry?entry->ink:0;
}
// Map thread: reads the sheets the frame asked for, outside the chart lock.
namespace {
// 2.2.16: the map thread (loadChartSheets). The saved guild-site and rumour lists are read there;
// the frame (rumour markers, map signs) never reads the chart file itself.
std::atomic<DWORD> chartWorker{0};
bool chartReadAllowed()
{
    const DWORD t = chartWorker.load(std::memory_order_relaxed);
    return !t || t == GetCurrentThreadId();
}
}
void WorldMap::loadChartSheets() {
    NOVA_SCOPE(MapSheets);
    chartWorker.store(GetCurrentThreadId(), std::memory_order_relaxed);
    siteRevealed(-1,-1);         // the saved lists, on first use (2.2.16)
    rumorKnown(-100000,-100000);
    pins();
    auto &owner=personalMap();
    std::map<std::pair<int,int>,bool> wanted;
    bool retain=false;
    {
        std::lock_guard<std::mutex> hold(chartOwnersMutex);
        auto &trail=trailOwners[this];
        wanted.swap(trail.wanted);
        retain=trail.retainEarlierTiles;
    }
    for(const auto &want:wanted) {
        ChartTrail scratch;
        scratch.retainEarlierTiles=retain;
        auto *entry=readSheet(scratch,owner,m_database,want.first.first,want.first.second,want.second);
        if(!entry)continue; // a failed read is asked for again on the next use
        std::lock_guard<std::mutex> hold(chartOwnersMutex);
        trailOwners[this].sheets.emplace(want.first,*entry);
    }
}
void WorldMap::readingScale(bool open,float aspect,float &now,float &target) {
    std::lock_guard<std::mutex> hold(chartOwnersMutex);
    auto &trail=trailOwners[this];
    if(trail.reading==open)return;
    trail.reading=open;
    if(open) {
        trail.mini=now;trail.miniTarget=target;
        if(trail.firstOpen) {
            trail.firstOpen=false;
            // Alpha opens its map at a zoom of 1: the whole local land in view, not a close-up.
            trail.large=trail.largeTarget=1.f;
        }
        now=trail.large;target=trail.largeTarget;
    } else {
        trail.large=now;trail.largeTarget=target;
        now=trail.mini;target=trail.miniTarget;
    }
}
bool WorldMap::seenOnChart(int x,int y){
    if(!m_world->m_livingGeography)return true;
    if(x<0 || y<0)return false;
    const int zx=x/256,zy=y/256,cell=(y%256)/32*8+(x%256)/32;
    return (chartInk(zx,zy,wasVisited(zx,zy))&(1ull<<cell))!=0;
}
void WorldMap::surveyHorizon(Creature &traveler,float visible,const country_view::View *country) {
    if(!m_world->m_livingGeography || wick::standalone())return;
    const auto eye=traveler.sightPosition();
    const int x=int(eye[0]),y=int(eye[1]),z=int(eye[2]);
    if(x<0 || y<0 || x>=BlocksPerWorld || y>=BlocksPerWorld)return;
    const int radius=int(std::clamp(visible,64.f,512.f));
    const auto &offsets=horizonOffsets();
    const unsigned now=GetTickCount();
    size_t first=0;unsigned sweep=0;
    {
        std::lock_guard<std::mutex> hold(chartOwnersMutex);
        auto &s=trailOwners[this];
        const bool moved=s.lastX!=x/32 || s.lastY!=y/32 || s.lastZ!=z/8;
        if(moved){s.horizonCursor=0;s.lastX=x/32;s.lastY=y/32;s.lastZ=z/8;}
        if(!moved && now-s.horizonAt<70)return;
        s.horizonAt=now;first=s.horizonCursor;sweep=s.sweep++;
    }
    if(wollay::underRoof(*m_world,x,y,z))return;
    std::map<std::pair<int,int>,ChartBits> sight;
    // Work outwards over several frames. Newly streamed neighbors can become
    // visible even while the traveler stands on the same ridge.
    VistaSamples samples;
    if(country && country->chartSight>0 && GetTickCount64()-country->paintedAt<450)
        traceDrawnCountry(*m_world,*country,eye,country->chartSight,sweep,samples);
    for(const auto &sheet:samples)sight[sheet.first]=sheet.second.seen;
    size_t next=first;
    int rays=0;
    for(int examined=0;next<offsets.size() && examined<64 && rays<16;++next,++examined) {
        const auto [dx,dy]=offsets[next];
        const int cx=x/32+dx,cy=y/32+dy,px=cx*32+16,py=cy*32+16;
        if(cx<0 || cy<0 || px>=BlocksPerWorld || py>=BlocksPerWorld)continue;
        if((std::abs(dx)>radius/32+1 || std::abs(dy)>radius/32+1) &&
           dx*dx+dy*dy>(radius/32+2)*(radius/32+2)){next=offsets.size();break;}
        const int distance=(x-px)*(x-px)+(y-py)*(y-py);
        if(distance>radius*radius)continue;
        const int zx=px/BlocksPerZone,zy=py/BlocksPerZone;
        const ChartBits bit=1ull<<((cy%8)*8+cx%8);
        if(chartInk(zx,zy,wasVisited(zx,zy))&bit)continue;
        auto *zone=m_world->zone(zx,zy);
        auto *field=zone?m_world->getField(px,py,zone):nullptr;
        if(!field || field->size()==0)continue;
        if(dx || dy) {
            ++rays;
            const auto surface=country_view::readField(*field);
            const plasma::Vector<3,Fixed> at{Fixed(px)+.5f,Fixed(py)+.5f,Fixed(surface.top)+.18f};
            plasma::Vector<3,float> line(at-eye);const float length=line.length();
            if(length>.01f && m_world->rayLength(eye,line/length,length,false,true)<length-2.4f)continue;
        }
        sight[{zx,zy}]|=bit;
    }
    {
        std::lock_guard<std::mutex> hold(chartOwnersMutex);
        trailOwners[this].horizonCursor=next>=offsets.size()?0:next;
    }

    for(const auto &part:sight) {
        const auto zx=part.first.first,zy=part.first.second;
        const bool oldVisit=wasVisited(zx,zy);
        auto &owner=personalMap();
        std::lock_guard<std::mutex> hold(chartOwnersMutex);
        auto &trail=trailOwners[this];
        auto *entry=cachedSheet(trail,owner,m_database,zx,zy,oldVisit);
        if(!entry)continue; // loaded by the map thread; a later sweep marks it
        const auto sampled=samples.find(part.first);
        if(sampled!=samples.end()) {
            const auto &fresh=sampled->second;
            const auto newMarks=fresh.seen&~(entry->vista?entry->vista->seen:0ull);
            if(newMarks) {
                if(!entry->vista)entry->vista=std::make_shared<VistaSheet>();
                for(int i=0;i<64;++i)if(newMarks&(1ull<<i))entry->vista->cells[i]=fresh.cells[i];
                entry->vista->seen|=newMarks;entry->dirty=true;
            }
        }
        const ChartBits gained=part.second&~entry->ink;
        if(gained){
            entry->ink|=gained;entry->dirty=true;
            for(auto it=trail.falls.begin();it!=trail.falls.end();) {
                auto &group=it->second;
                group.erase(std::remove_if(group.begin(),group.end(),[&](const auto &f){
                    return f.shown?now-f.start>=500:now-f.noted>=16000;
                }),group.end());
                if(group.empty())it=trail.falls.erase(it);else ++it;
            }
            trail.falls[part.first].push_back({gained,now,0,false});
        }
        if(entry->dirty && !owner.prefix.empty())trail.pending.insert(part.first);
    }
    // The sheets are written by the map thread (flushChartSheets): a SQLite transaction in the
    // frame stalled it behind the map thread's own writes.
}
void WorldMap::flushChartSheets() {
    NOVA_SCOPE(MapSheets);
    const unsigned now=GetTickCount();
    const auto scope=personalMap().prefix;
    if(scope.empty())return;
    struct Write { std::pair<int,int> key;ChartBits ink,seen;BytesIO bytes; };
    std::vector<Write> batch;
    {
        std::lock_guard<std::mutex> hold(chartOwnersMutex);
        auto &trail=trailOwners[this];
        if(trail.pending.empty() || now-trail.flushed<240)return;
        trail.flushed=now;
        for(const auto &key:trail.pending) {
            const auto &sheet=trail.sheets.at(key);
            batch.push_back({key,sheet.ink,sheet.vista?sheet.vista->seen:0ull,{}});
            encodeSheet(batch.back().bytes,sheet);
            if(batch.size()==10)break;
        }
    }
    const bool saved=m_database.writeAtomically([&] {
        for(auto &row:batch)if(!m_database.write(scope+chartSheetKey(row.key.first,row.key.second),row.bytes))return false;
        return true;
    });
    if(saved && scope==personalMap().prefix) {
        std::lock_guard<std::mutex> hold(chartOwnersMutex);
        auto &trail=trailOwners[this];
        for(const auto &row:batch) {
            auto it=trail.sheets.find(row.key);if(it==trail.sheets.end())continue;
            auto &sheet=it->second;
            if(sheet.ink==row.ink && (sheet.vista?sheet.vista->seen:0ull)==row.seen) {
                sheet.dirty=false;trail.pending.erase(row.key);
            }
        }
    }
}

void WorldMap::discover(int x, int y, bool visited)
{
    EnterCriticalSection(&m_zoneLock);
    ZoneTile *tile = getZoneTile(x, y);
    if (tile) {
        const auto before=tile->m_flags;
        if (!(before & (1 << ZoneTileDiscovered))) {
            tile->m_flags |= 1 << ZoneTileDiscovered;
            ++m_discovered;
        }
        if (visited) tile->m_flags |= 1 << ZoneTileVisited;
        if (before!=tile->m_flags) personalMap().changedRegions.emplace(x/64,y/64);
    }
    LeaveCriticalSection(&m_zoneLock);
}

// A town is known once the traveler has walked into it: the zone of its middle, or any zone
// reaching within 160 blocks of its middle, carries the traveler's visit mark (saved with the
// character's map). Its map sign and name wait for that.
bool WorldMap::settlementKnown(const Region::Record &record)
{
    const int cx = int(record.center[0]), cy = int(record.center[1]);
    if (cx < 0 || cy < 0) return false;
    const int zx = cx / BlocksPerZone, zy = cy / BlocksPerZone;
    for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) {
        const int x = zx + i, y = zy + j;
        const int nx = (std::clamp)(cx, x * BlocksPerZone, x * BlocksPerZone + BlocksPerZone - 1);
        const int ny = (std::clamp)(cy, y * BlocksPerZone, y * BlocksPerZone + BlocksPerZone - 1);
        if ((nx - cx) * (nx - cx) + (ny - cy) * (ny - cy) > 160 * 160) continue;
        if (wasVisited(x, y)) return true;
    }
    return false;
}

void WorldMap::surveyLandShape()
{
    land_shape::survey(*this);
}

bool WorldMap::wasVisited(int zoneX, int zoneY)
{
    EnterCriticalSection(&m_zoneLock);
    ZoneTile *tile = getZoneTile(zoneX, zoneY);
    const bool visited = tile && tile->wasVisited();
    LeaveCriticalSection(&m_zoneLock);
    return visited;
}

// A creature marker with view depth, sorted farthest first.
struct SignedCreature {
    Creature *creature;
    float depth;
};

struct SignedCreatureDepthLess {
    bool operator()(const SignedCreature &a, const SignedCreature &b) const { return a.depth < b.depth; }
};

// The map in three parts. The terrain: below a zoom of 0.35 the landscape tiles (one per region,
// 32 map units = 256 blocks per unit), otherwise the zone tiles' models (32 units each, one unit =
// 8 blocks) rising into place as they are built (ZoneTile::m_appearanceTime counts down from 250),
// the undiscovered ones darker, and the zones' markers. The full map adds placeholder tiles
// (SpriteMaptile) under missing models, the region's mission and city signs. Then the creatures
// within radius zones: players by their head and hair models, enemies of a mission as skulls,
// vendors (when zoomed in) by their shop signs, each first as a black silhouette.
namespace {
const int PlaceholderHeightOffset = 100;
constexpr int WorldCenterBlockCoordinate = worldBlockCoordinate(0);
// 2.2.17 (the player: the crossed-swords sign is a little big): the mission sign (Alpha's crossed
// swords) on the map and minimap at 82% of the 2.2.9 size; town and creature signs unchanged.
constexpr float MissionSignScale = 0.82f;
// The living minimap's reach in blocks while it draws (0 on the full map): its sites, journal
// pins and creature signs stay within the ground it shows.
float s_miniReach = 0.f;
thread_local std::vector<std::pair<int,int>> missionSites;
bool firstMission(int x,int y)
{
    for(const auto &site:missionSites)
        if(std::abs(x-site.first)<5 && std::abs(y-site.second)<5)return false;
    missionSites.emplace_back(x,y);
    return true;
}
// Patch 756 (the player, 2026-12-12: zoomed all the way in, the minimap "does make the minimap larger,
// but it doesn't look closer in like it should"): past the default zoom (1) the minimap's reach
// narrows as the big map's zoom grows, 380 blocks at 1 times zoom^-0.75 (226 at 2, 114 at 5, about
// 68 at 10), so its land reads closer in, not only bigger.
constexpr float MiniNearReach = 380.f, MiniCloser = 0.75f;
// The shared map zoom a living minimap of this reach was drawn for (1 or less: its default look).
float miniShared(float reach)
{
    return reach > 0.f && reach < MiniNearReach ? std::pow(MiniNearReach / reach, 1.f / MiniCloser) : 1.f;
}
// Shop signs show from this map zoom: on the big map as before, and (patch 756, the player: "Zooming in
// far enough on the big map should also have those map icons show up in the minimap") on the
// minimap from the same shared zoom.
constexpr float ShopSignZoom = 1.6f;
}

WorldMap::MiniView WorldMap::miniView(float mapZoom)
{
    // Alpha's three steps (0.025 below 0.35, 0.8, 1.6 from 2) become one curve: the minimap's
    // half size grows smoothly with the zoom, from 30 view units at 0.35 (the far view keeps that
    // size) through 38 at 1 (Alpha's middle step, unchanged) to about 49 at 3, while the ground it
    // shows narrows (469 blocks at 0.35, 380 at 1, then from patch 756 on to 166 at 3 and about 68
    // at 10), so zooming in also reads closer. Below 0.35 it is the continent: the entered lands' coarse shape within 8640 blocks
    // at 0.35 (Alpha's 0.025), widening as the zoom falls, up to 26000 (the shown regions' box).
    MiniView v{};
    const float z = (std::clamp)(mapZoom, 0.01f, 4.f);
    v.distant = z < 0.35f;
    if (v.distant) {
        v.extent = 30.f;
        v.reach = (std::clamp)(8640.f * std::sqrt(0.35f / z), 8640.f, 26000.f);
    } else {
        const float n = (std::min)(z, 3.f);
        v.extent = 27.f * std::pow(n / 0.35f, 0.2252f);
        // Patch 756: past the default zoom the ground narrows with the zoom up to its last step
        // (10), not only to 3 and by a fifth, so the minimap looks closer in (MiniCloser).
        v.reach = z <= 1.f ? MiniNearReach * std::pow(z, -0.2f) : MiniNearReach * std::pow(z, -MiniCloser);
    }
    v.zoom = 8.f * v.extent / v.reach;
    v.radius = v.distant ? 0 : int(std::ceil(v.reach / 256.f)) + 1;
    return v;
}

// Patch 763 (thin gaps on the zoomed-in minimap's front edge): a zone model is a shell, ground
// faces over walls only where a neighbour is lower, so the clip planes' cut showed open columns
// along the square's sides. Each side gets a wall: for every model column the cut crosses, a face
// from the side's lowest foot up to the column's top in the column's own side colour, drawn
// pre-transformed with the map's depth so the land in front still covers it.
namespace {
void cutWalls(WorldMap &map, const plasma::Vector<3, Fixed> &center, const plasma::Matrix<float> &clip, int width,
              int height, float cut, const std::vector<std::pair<int, int>> &zones)
{
    if (zones.empty() || cut <= 0.f || width <= 0 || height <= 0) return;
    IDirect3DDevice9 *const m_device = map.m_device;
    CubeShader *const m_shader = map.m_shader;
    CRITICAL_SECTION &m_zoneLock = map.m_zoneLock;
    struct Vertex { float x, y, z, rhw; D3DCOLOR color; };
    struct Column { float a0, a1, top, foot; plasma::Vector<3, unsigned char> color; };
    const float c = cut * 0.125f;                       // map units, blocks / 8
    const double cx = double(center[0]) * 0.125, cy = double(center[1]) * 0.125;
    std::vector<Vertex> vertices;
    auto project = [&](float x, float y, float z, D3DCOLOR color) {
        float v[4];
        for (int r = 0; r < 4; ++r) v[r] = clip[r] * x + clip[4 + r] * y + clip[8 + r] * z + clip[12 + r];
        if (v[3] <= 1e-4f) return false;
        const float w = 1.f / v[3];
        vertices.push_back({(v[0] * w + 1.f) * 0.5f * width - 0.5f, (1.f - v[1] * w) * 0.5f * height - 0.5f,
                            v[2] * w, w, color});
        return true;
    };
    EnterCriticalSection(&m_zoneLock);
    for (int side = 0; side < 4; ++side) {
        // Sides 0 and 1 stand at x = +c and -c, 2 and 3 at y = +c and -c; a runs along the side.
        const bool alongY = side < 2;
        const float sign = (side % 2 == 0) ? 1.f : -1.f;
        // The column just inside the cut, in absolute map units.
        const double across = (alongY ? cx : cy) + sign * c - sign * 1e-3;
        const double base = alongY ? cy : cx;
        std::vector<Column> columns;
        float lowest = 1e9f;
        double a = -c;
        while (a < c) {
            const double absA = base + a;
            const int zx = int(std::floor((alongY ? across : absA) / 32.0));
            const int zy = int(std::floor((alongY ? absA : across) / 32.0));
            ZoneTile *tile = nullptr;
            for (const auto &z : zones)
                if (z.first == zx && z.second == zy) { tile = map.getZoneTile(zx, zy); break; }
            const double zoneA = (alongY ? zy : zx) * 32.0;
            Sprite *sprite = tile ? tile->m_sprite : nullptr;
            if (!sprite || sprite->sizeX() <= 0 || sprite->sizeY() <= 0) {
                a = zoneA + 32.0 - base + 1e-4;       // on to the next zone along the side
                continue;
            }
            const double step = 32.0 / sprite->sizeX();
            const int vi = int(std::floor(((alongY ? across : absA) - zx * 32.0) / step));
            const int vj = int(std::floor(((alongY ? absA : across) - zy * 32.0) / step));
            const int along = alongY ? vj : vi;
            const double next = zoneA + (along + 1) * step - base;
            int top = -1, foot = -1;
            for (int k = sprite->sizeZ() - 1; k >= 0; --k)
                if (!sprite->isEmpty(&sprite->voxel(vi, vj, k), false)) { top = k; break; }
            if (top >= 0) {
                foot = top;
                while (foot > 0 && !sprite->isEmpty(&sprite->voxel(vi, vj, foot - 1), false)) --foot;
                const float zb = float(Fixed(tile->m_baseZ) - center[2] * 0.125f);
                Column col{float(a), float((std::min)(next, double(c))), zb + top + 1.f, zb + float(foot), {}};
                const auto &under = sprite->voxel(vi, vj, top > 0 ? top - 1 : top);
                col.color = top > 0 && !sprite->isEmpty(&under, false)
                                ? under
                                : plasma::Vector<3, unsigned char>(plasma::Vector<3, float>(sprite->voxel(vi, vj, top)) * 0.78f);
                lowest = (std::min)(lowest, col.foot);
                columns.push_back(col);
            }
            a = next + 1e-6;
        }
        // A side wall is lit a little below the ground's tops, as the model's own walls are.
        const float shade = alongY ? 0.72f : 0.82f;
        for (const auto &col : columns) {
            const D3DCOLOR color = D3DCOLOR_XRGB(int(col.color[0] * shade), int(col.color[1] * shade), int(col.color[2] * shade));
            const float x0 = alongY ? sign * (c + .018f) : col.a0, x1 = alongY ? sign * (c + .018f) : col.a1;
            const float y0 = alongY ? col.a0 : sign * (c + .018f), y1 = alongY ? col.a1 : sign * (c + .018f);
            const size_t start = vertices.size();
            if (!project(x0, y0, col.top, color) || !project(x1, y1, col.top, color) ||
                !project(x1, y1, (std::max)(lowest,col.top-6.f), color) || !project(x0, y0, (std::max)(lowest,col.top-6.f), color)) {
                vertices.resize(start);
                continue;
            }
            const Vertex q[4] = {vertices[start], vertices[start + 1], vertices[start + 2], vertices[start + 3]};
            vertices.resize(start);
            for (int k : {0, 1, 2, 0, 2, 3}) vertices.push_back(q[k]);
        }
    }
    LeaveCriticalSection(&m_zoneLock);
    if (vertices.empty()) return;
    // Fixed-function states this changes, put back after (the shader's own come back with apply).
    DWORD cull = 0, lighting = 0, blend = 0, colorOp = 0, colorArg = 0, alphaOp = 0, alphaArg = 0, fvf = 0;
    IDirect3DBaseTexture9 *texture = nullptr;
    m_device->GetRenderState(D3DRS_CULLMODE, &cull);
    m_device->GetRenderState(D3DRS_LIGHTING, &lighting);
    m_device->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend);
    m_device->GetTextureStageState(0, D3DTSS_COLOROP, &colorOp);
    m_device->GetTextureStageState(0, D3DTSS_COLORARG1, &colorArg);
    m_device->GetTextureStageState(0, D3DTSS_ALPHAOP, &alphaOp);
    m_device->GetTextureStageState(0, D3DTSS_ALPHAARG1, &alphaArg);
    m_device->GetFVF(&fvf);
    m_device->GetTexture(0, &texture);
    m_device->SetVertexShader(nullptr);
    m_device->SetPixelShader(nullptr);
    m_device->SetTexture(0, nullptr);
    m_device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
    m_device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    m_device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    m_device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    m_device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    m_device->SetRenderState(D3DRS_LIGHTING, FALSE);
    m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    m_device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
    m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, UINT(vertices.size() / 3), vertices.data(), sizeof(Vertex));
    m_device->SetTexture(0, texture);
    if (texture) texture->Release();
    m_device->SetFVF(fvf);
    m_device->SetTextureStageState(0, D3DTSS_COLOROP, colorOp);
    m_device->SetTextureStageState(0, D3DTSS_COLORARG1, colorArg);
    m_device->SetTextureStageState(0, D3DTSS_ALPHAOP, alphaOp);
    m_device->SetTextureStageState(0, D3DTSS_ALPHAARG1, alphaArg);
    m_device->SetRenderState(D3DRS_LIGHTING, lighting);
    m_device->SetRenderState(D3DRS_CULLMODE, cull);
    m_device->SetRenderState(D3DRS_ALPHABLENDENABLE, blend);
    m_shader->apply();
}
}

void WorldMap::render(const plasma::Vector<3, Fixed> &center, int centerX, int centerY, int width, int height,
                      const plasma::Vector<3, float> &rotation, float zoom, int milliseconds, int radius, bool full,
                      float reach, bool terrain)
{
    m_clock += milliseconds;
    s_miniReach = !full && reach > 0.f ? reach : 0.f;
    missionSites.clear();

    // A 45 degree perspective moved to (centerX, centerY) of the window.
    float focal = 1.0f / tan(0.39269909f);
    plasma::Matrix<float> projection;
    projection.m_elements[0] = -(focal / ((float)width / (float)height));
    projection.m_elements[1] = 0.0f;
    projection.m_elements[2] = 0.0f;
    projection.m_elements[3] = 0.0f;
    projection.m_elements[4] = 0.0f;
    projection.m_elements[5] = focal;
    projection.m_elements[6] = 0.0f;
    projection.m_elements[7] = 0.0f;
    projection.m_elements[8] = 0.0f;
    projection.m_elements[9] = 0.0f;
    // Perspective depth coefficients: z maps the 0.1 near plane and 1000 far plane into [0, 1].
    projection.m_elements[10] = 1.0001f;
    projection.m_elements[11] = 1.0f;
    projection.m_elements[12] = 0.0f;
    projection.m_elements[13] = 0.0f;
    projection.m_elements[14] = -0.10001f;
    projection.m_elements[15] = 0.0f;
    // A HUD relief has fixed scale. Perspective near the eye can project a
    // mountain across the entire inventory as the camera turns.
    if(!full) {
        projection[10]=.18f;projection[11]=0.f;
        projection[14]=130.f;projection[15]=300.f;
    }
    plasma::Matrix<float> placement;
    placement.identity();
    placement.translate((centerX - width * 0.5f) / width * 2.0f, (centerY - height * 0.5f) / height * 2.0f, -0.1f);
    projection = placement * projection;
    // The markers and signs are drawn 80 units nearer, over the terrain.
    plasma::Matrix<float> signProjection = projection;
    signProjection[14] -= 80.0f;

    plasma::Matrix<float> view;
    view.identity();
    view.translate(0.0f, 0.0f, 300.0f);
    view.scale(zoom, zoom, zoom);
    view.rotateZ(0.0f);
    view.rotateX(rotation[0]);
    view.rotateZ(rotation[2]);
    m_projection=projection;
    m_view=view;
    m_view.scale(.125f,.125f,.125f);

    RECT previousClip{};DWORD previousScissor=FALSE;
    m_device->GetScissorRect(&previousClip);
    m_device->GetRenderState(D3DRS_SCISSORTESTENABLE,&previousScissor);
    // Patch 722: the minimap is a free piece of land again, not cut to a box (patch 487's corner).
    m_device->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE);
    if(!full) {
        const int rx=(std::min)(232,(std::max)(1,width/4)),ry=(std::min)(165,(std::max)(1,height/4));
        RECT clip{(std::max)(0,centerX-rx),(std::max)(0,height-centerY-ry),
                  (std::min)(width,centerX+rx),(std::min)(height,height-centerY+ry)};
        if(clip.left<clip.right && clip.top<clip.bottom) {
            m_device->SetScissorRect(&clip);
            m_device->SetRenderState(D3DRS_SCISSORTESTENABLE,TRUE);
        }
    }
    m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
    m_shader->apply();
    m_shader->setFogScale(1000000.0f);
    plasma::Vector<4, float> lightPositions[16];
    plasma::Vector<3, float> lightColors[16];
    for (int i = 0; i < 16; i++) {
        lightPositions[i] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
        lightColors[i] = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    }
    m_shader->setPointLights(lightPositions, lightColors);

    // Living worlds chart the Alpha regions the traveler has entered, whole, as Alpha does:
    // the zone models of the country already generated, and under every zone without one
    // the coarse shape of the entered regions (LandShape.inl); zoomed out, the entered
    // regions' coarse shape. Regions never entered and placeholder tiles are not drawn.
    const bool living=m_world->m_livingGeography;
    // The authored districts have no undiscovered continent under them.
    // Only chart real relief, never the blue out-of-bounds sea.
    const bool authored=wick::standalone();
    const auto shapes=living&&!authored?land_shape::current(*this):nullptr;
    // The survey also covers the country around a panned chart's centre (LandShape.inl).
    if(terrain && full && living && !authored && int(center[0])>=0 && int(center[1])>=0)
        land_shape::noteChart(*this,int(center[0])/256,int(center[1])/256);
    if(full && living && 0.35f<=zoom)
        radius=(std::min)(radius,(std::max)(2,int(std::ceil(9.f/zoom))+2));
    // The minimap's disc reaches past its own zone and the next one (Alpha passes radius 0 or
    // 1): at 0.8 it spans about 390 blocks each way, at 1.6 about 195, so near a zone edge one
    // saw empty map at the rim. Draw every zone the disc can reach.
    if(!full && living && 0.35f<=zoom && s_miniReach<=0.f)
        radius=(std::max)(radius,zoom>=1.2f?1:2);
    // 2.2.17: the living minimap draws what lies within its reach (whole zones by their centre, as
    // Alpha's minimap is whole zones; coarse pieces reaching into it), so its size follows the zoom.
    // 2.2.18 (the player: "the minimap always has chunks missing. Like the corner chunks"): 2.2.17 kept
    // the zones whose centre lay within the reach, a disc of whole zones, so the block's corner
    // zones dropped out (a diagonal neighbour's centre is 362 blocks off from the middle of a zone
    // and up to 543 near its edge, against a reach of 305-380 blocks at the usual zooms; zoomed in
    // every corner was gone). The minimap is a square block of whole zones that
    // turns with the camera, as Alpha's: a zone (or coarse piece) is drawn when its square meets the
    // minimap's footprint, the square around the traveler with the disc's ground area (half size
    // reach x sqrt(pi)/2), so the block is always whole, corners included, about 3 x 3 zones at the
    // default zoom (4 along an axis near a zone edge). Every zone this footprint meets lies within
    // the loop's radius (miniView: ceil(reach / 256) + 1); loading is not the cause: the map thread
    // builds the models of the 20 x 20 zones around the traveler nearest first, and a zone still
    // without one draws its coarse piece (LandShape.inl surveys those within 16 zones first).
    const double footprint=double(s_miniReach)*0.8862269;
    // Patch 756: zoomed in past the default, whole zones would make the minimap a few hundred view
    // units across, so its land is trimmed to a square round the traveler (world-aligned, turning
    // with the camera like Alpha's block of zones; no screen box). At the default zoom nothing is
    // cut; the trim comes in a zone's width out and closes on the footprint by zoom 1.2 (patch 763,
    // two wheel steps; 756 took it to zoom 2, and in between the minimap swelled on screen while the
    // trim was still wide), so the minimap goes from whole zones to a clean square without a jump
    // and then keeps about one size. miniCut is its half size in blocks (0: none).
    const float miniCut=!full && living && terrain && zoom>=.35f ? float(footprint) : 0.f;
    // Patch 763: the zones whose model this minimap drew, for the cut's walls.
    std::vector<std::pair<int,int>> cutZones;
    DWORD previousPlanes=0;
    float savedPlanes[4][4]={};
    bool planesSet=false;
    if(miniCut>0.f) {
        plasma::Matrix<float> inverse=projection*view;
        if(inverse.invert()) {
            m_device->GetRenderState(D3DRS_CLIPPLANEENABLE,&previousPlanes);
            // Map space is blocks / 8 round the traveler; each plane keeps one side of the square
            // (n . p >= 0), handed to D3D in clip space as n (P V)^-1 (CubeShader::applySkyCut).
            const float c=miniCut*0.125f;
            const float sides[4][4]={{1.f,0.f,0.f,c},{-1.f,0.f,0.f,c},{0.f,1.f,0.f,c},{0.f,-1.f,0.f,c}};
            for(int k=0;k<4;++k) {
                m_device->GetClipPlane(k,savedPlanes[k]);
                float plane[4];
                for(int j=0;j<4;++j)
                    plane[j]=sides[k][0]*inverse[j*4]+sides[k][1]*inverse[j*4+1]+
                             sides[k][2]*inverse[j*4+2]+sides[k][3]*inverse[j*4+3];
                m_device->SetClipPlane(k,plane);
            }
            m_device->SetRenderState(D3DRS_CLIPPLANEENABLE,D3DCLIPPLANE0|D3DCLIPPLANE1|D3DCLIPPLANE2|D3DCLIPPLANE3);
            planesSet=true;
        }
    }
    auto beyondReach=[&](double x0,double y0,double span) {
        if(s_miniReach<=0.f) return false;
        return x0>double(center[0])+footprint || x0+span<double(center[0])-footprint ||
               y0>double(center[1])+footprint || y0+span<double(center[1])-footprint;
    };
    auto drawPiece=[&](const land_shape::Piece &piece,int i,int j,float shade) {
        plasma::Matrix<float> model;
        model.identity();
        plasma::Vector<3, int> zone(center * Fixed(1.0 / 256));
        plasma::Vector<3, Fixed> offset =
            center * scaled(Fixed(32), 1.0 / 256) - plasma::Vector<3, Fixed>(zone) * Fixed(32);
        offset *= Fixed(-1);
        model.translate((float)offset[0], (float)offset[1]);
        model.translate((float)(i * 32), (float)(j * 32), (float)(Fixed(piece.base) - center[2] * 0.125f));
        model.scale(piece.horizontal, piece.horizontal, piece.vertical);
        m_shader->setMatrices(model, view, projection);
        m_shader->setMaterialColor(plasma::Vector<4, float>(shade, shade, shade, 1.0f));
        piece.sprite->draw();
        m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    };
    if(authored && full && zoom<.35f)radius=17;
    if (!terrain) {
        // Signs only (the underground chart draws its own ground).
    } else if (living && !authored && 0.35f > zoom) {
        // Zoomed out: the entered regions whole (the minimap only the country around it).
        // 2.2.17: the minimap's filter counted wide cells in zones (12 zones, about three cells: the
        // "tiny square" the player saw); it now takes every piece reaching into its reach (2.2.18: the
        // square footprint above), drawn at the readable size miniView gives, so the continent shows.
        const int zoneX = int(center[0]) / 256, zoneY = int(center[1]) / 256;
        if (shapes)
            for (const auto &spot : shapes->wide) {
                const auto &piece = *spot.second;
                const int i = piece.zx - zoneX, j = piece.zy - zoneY;
                if (!full && s_miniReach > 0.f) {
                    if (beyondReach(piece.zx * 256.0, piece.zy * 256.0, land_shape::WideZones * 256.0)) continue;
                } else if (!full && (std::abs(i + land_shape::WideZones / 2) > 12 * land_shape::WideZones ||
                                     std::abs(j + land_shape::WideZones / 2) > 12 * land_shape::WideZones)) continue;
                drawPiece(piece, i, j, 0.85f);
            }
    } else if (!authored && 0.35f > zoom) {
        // The landscape tiles of the regions around the center's region.
        int regionX = (int)center[0] / 0x4000;
        if (center[0] < 0)
            regionX--;
        int regionY = (int)center[1] / 0x4000;
        if (center[1] < 0)
            regionY--;
        plasma::Vector<2, int> region = m_world->findNearestRegion((int)center[0], (int)center[1]);
        if (region[0] >= 0) {
            regionX = region[0];
            regionY = region[1];
        }
        // The result is not used.
        m_world->nearestRegionRecord((int)m_world->m_localPlayer->m_entityData.position[0],
                                     (int)m_world->m_localPlayer->m_entityData.position[1]);
        for (int i = -radius; i <= radius; i++) {
            for (int j = -radius; j <= radius; j++) {
                int x = regionX + i;
                int y = regionY + j;
                if (x < 0 || y < 0 || x >= 1024 || y >= 1024)
                    continue;
                LandscapeTile *tile = m_landscape[x][y];
                if (!tile || !tile->m_sprite || !tile->m_discovered)
                    continue;
                EnterCriticalSection(&m_zoneLock);
                if (tile->m_sprite) {
                    plasma::Matrix<float> model;
                    model.identity();
                    model.scale(32.0f, 32.0f, 32.0f);
                    model.translate(0.0f, 0.0f, -1.0f);
                    model.translate((float)scaled(Fixed(tile->m_origin[0] * 256) - center[0], 1.0 / 256),
                                    (float)scaled(Fixed(tile->m_origin[1] * 256) - center[1], 1.0 / 256));
                    if (tile->m_info.height < 0)
                        model.translate(0.0f, 0.0f, -0.5f);
                    else
                        model.scale(1.0f, 1.0f, tile->m_info.height / 256.0f + 1.0f);
                    // Blue, in four shades by the region's place.
                    plasma::Vector<4, float> color = plasma::Vector<4, float>(0.2f, 0.4f, 1.0f, 1.0f);
                    float shade = (x + y * 2) % 4 * 0.1f + 0.8f;
                    if (!tile->m_discovered)
                        shade *= 0.6f;
                    for (int k = 0; k < 3; k++)
                        color[k] *= shade;
                    for (int k = 0; k < 3; k++) {
                        if (color[k] > 1.0f)
                            color[k] = 1.0f;
                    }
                    m_shader->setMaterialColor(color);
                    m_shader->setMatrices(model, view, projection);
                    tile->m_sprite->draw();
                    m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                }
                LeaveCriticalSection(&m_zoneLock);
            }
        }
    } else {
        // The zone tiles around the center's zone; without a radius, its zone and the nearer neighbour on
        // each axis.
        int zoneX = (int)center[0] / 256;
        if (center[0] < 0)
            zoneX--;
        int zoneY = (int)center[1] / 256;
        if (center[1] < 0)
            zoneY--;
        int minimumI = -radius;
        int maximumI = radius;
        int minimumJ = -radius;
        int maximumJ = radius;
        if (radius == 0) {
            if ((int)center[0] % 256 < 128)
                minimumI--;
            else
                maximumI = 1;
            if ((int)center[1] % 256 < 128)
                minimumJ--;
            else
                maximumJ = 1;
        }
        for (int i = minimumI; i <= maximumI; i++) {
            for (int j = minimumJ; j <= maximumJ; j++) {
                int x = zoneX + i;
                int y = zoneY + j;
                if (x < 0 || y < 0 || x >= 0x10000 || y >= 0x10000)
                    continue;
                if (authored && wick::district(x,y)<0)continue;
                if (beyondReach(x * 256.0, y * 256.0, 256.0)) continue; // 2.2.18: the minimap's square footprint
                EnterCriticalSection(&m_zoneLock);
                ZoneTile *tile = getZoneTile(x, y);
                unsigned char flags = 0;
                if (tile)
                    flags = tile->m_flags;
                LandscapeTile *landscape=living?nullptr:nearestLandscape(x*256,y*256);
                if(!living && (!tile || !tile->visibleTerrain(false))) {
                    LeaveCriticalSection(&m_zoneLock);
                    continue;
                }

                // A living chart: the entered region's coarse shape under a zone whose model is
                // missing or still rising, dimmer than the country already seen. A zone of a
                // region not yet entered stays off the chart unless the traveler discovered it.
                // Consistency: a zone whose tile has no drawable model (no model, a model with no
                // mesh, or one still rising) always gets the coarse piece, so a zone of a shown
                // region never draws nothing.
                // 2.2.16: ready() uploads a model the map thread prepared (a few per frame).
                const bool modelDrawable = tile && tile->m_sprite && tile->m_sprite->ready();
                if (living && shapes && !modelDrawable) {
                    auto spot = shapes->fine.find({x, y});
                    if (spot != shapes->fine.end()) drawPiece(*spot->second, i, j, full ? 0.62f : 0.75f);
                }
                if (living && shapes && !(flags & (1 << ZoneTileDiscovered)) && shapes->outside.count({x, y})) {
                    LeaveCriticalSection(&m_zoneLock);
                    continue;
                }

                // A flat tile at the landscape's height under a zone whose model is missing or still rising.
                if (!living && full && (!tile || !tile->m_sprite || tile->m_appearanceTime)) {
                    Sprite *placeholder = m_world->m_spriteManager.sprite(SpriteMaptile);
                    float z = 0.0f;
                    if (landscape)
                        z = (landscape->m_info.height - PlaceholderHeightOffset) * 0.125f;
                    if (tile && tile->m_sprite)
                        z += (tile->m_appearanceTime / 250.0f - 1.0f) * 20.0f;
                    // Fallback zone palette: absent, discovered and undiscovered tile colors.
                    plasma::Vector<4, float> color(0.2f, 0.3f, 1.0f, 1.0f);
                    if (flags) {
                        if (flags & (1 << ZoneTileDiscovered))
                            color = plasma::Vector<4, float>(0.2f, 0.4f, 1.0f, 1.0f);
                        else
                            color = plasma::Vector<4, float>(0.2f, 0.35f, 1.0f, 1.0f);
                    }
                    plasma::Matrix<float> model;
                    model.identity();
                    // The center's place in its zone, in map units.
                    plasma::Vector<3, int> zone(center * Fixed(1.0 / 256));
                    plasma::Vector<3, Fixed> offset =
                        center * scaled(Fixed(32), 1.0 / 256) - plasma::Vector<3, Fixed>(zone) * Fixed(32);
                    offset *= Fixed(-1);
                    model.translate((float)offset[0], (float)offset[1]);
                    model.translate((float)(i * 32), (float)(j * 32), (float)(Fixed(z) - center[2] * 0.125f));
                    model.scale(4.0f, 4.0f, 4.0f);
                    m_shader->setMatrices(model, view, projection);
                    m_shader->setMaterialColor(color);
                    if (placeholder)
                        placeholder->draw();
                    m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                }

                // The zone's model, rising by a tenth of a unit per millisecond left; an undiscovered zone darker
                // unless it is the target of a mission under way.
                if (tile && tile->m_sprite) {
                    if (miniCut > 0.f && modelDrawable) cutZones.push_back({x, y});
                    float z = tile->m_baseZ - (living ? 0.f : tile->m_appearanceTime * .1f);
                    tile->m_appearanceTime -= milliseconds;
                    if (tile->m_appearanceTime < 0)
                        tile->m_appearanceTime = 0;
                    plasma::Vector<4, float> color(1.0f, 1.0f, 1.0f, 1.0f);
                    plasma::Matrix<float> model;
                    model.identity();
                    plasma::Vector<3, int> zone(center * Fixed(1.0 / 256));
                    plasma::Vector<3, Fixed> offset =
                        center * scaled(Fixed(32), 1.0 / 256) - plasma::Vector<3, Fixed>(zone) * Fixed(32);
                    offset *= Fixed(-1);
                    model.translate((float)offset[0], (float)offset[1]);
                    model.translate((float)(i * 32), (float)(j * 32), (float)(Fixed(z) - center[2] * 0.125f));
                    const float horizontal=32.f/tile->m_sprite->sizeX();
                    model.scale(horizontal,horizontal,1.f);
                    m_shader->setMatrices(model, view, projection);
                    // Alpha darkens a zone not yet discovered unless it is the target of a mission under way.
                    bool darker=full && !(flags & (1 << (living ? ZoneTileDiscovered : ZoneTileVisited)));
                    if (darker && living) {
                        Region::Record *record = m_world->getRecord(x / 8, y / 8);
                        if (record && record->mission.kind && record->mission.progress == MissionInProgress &&
                            record->mission.targetZone == plasma::Vector<2, int>(x, y))
                            darker = false;
                    }
                    if (darker) {
                        for (int k = 0; k < 3; k++)
                            color[k] *= 0.6f;
                    }
                    m_shader->setMaterialColor(color);
                    tile->m_sprite->draw();
                    m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                }

                // The zone's border dots, as in Alpha, on every drawn living tile.
                if (m_markerSprite && tile && (living ? tile->m_sprite != 0 : tile->wasVisited())) {
                    // Patch 756: the dots use the sign projection, so the square's clip-space planes
                    // do not fit them; they are kept to the trimmed square by hand.
                    if (planesSet) m_device->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
                    for (std::list<plasma::Vector<3, int>>::iterator it = tile->m_markers.begin();
                         it != tile->m_markers.end(); ++it) {
                        if (miniCut > 0.f && (std::fabs(float(Fixed((*it)[0]) - center[0])) > miniCut ||
                                              std::fabs(float(Fixed((*it)[1]) - center[1])) > miniCut))
                            continue;
                        plasma::Matrix<float> model;
                        model.identity();
                        model.translate(plasma::Vector<3, float>(*it - plasma::Vector<3, int>(center)));
                        model.scale(5.0f, 5.0f, 5.0f);
                        m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                        m_shader->setMatrices(model, m_view, signProjection);
                        m_markerSprite->draw();
                    }
                    if (planesSet)
                        m_device->SetRenderState(D3DRS_CLIPPLANEENABLE,
                                                 D3DCLIPPLANE0 | D3DCLIPPLANE1 | D3DCLIPPLANE2 | D3DCLIPPLANE3);
                }
                LeaveCriticalSection(&m_zoneLock);
            }
        }
    }
    if (planesSet) {
        for (int k = 0; k < 4; ++k) m_device->SetClipPlane(k, savedPlanes[k]);
        m_device->SetRenderState(D3DRS_CLIPPLANEENABLE, previousPlanes);
        cutWalls(*this, center, projection * view, width, height, miniCut, cutZones);
    }

    m_device->Clear(0,nullptr,D3DCLEAR_ZBUFFER,0,1.f,0);
    if (full && terrain) {
        // The missions under way in the center's region, turning, and the cities more than 512 blocks from
        // the player, 100 blocks over the ground; at least 2 and at most 10 times their size.
        Region *region = m_world->regionAtColumn((int)center[0], (int)center[1]);
        // 2.2.9 (the player: map markers are hard to see): a mission or town sign keeps one screen
        // size at every zoom (the view scales by zoom), is drawn with the creature signs' near
        // projection so a hill cannot cover it, and stands on a black silhouette 25% larger.
        auto drawSign=[&](Sprite *sign,plasma::Matrix<float> base) {
            if(!sign) return;
            const float scale=(std::clamp)(9.0f/zoom,0.6f,60.0f)*
                              (sign==m_world->m_spriteManager.sprite(SpriteMission)?MissionSignScale:1.f);
            plasma::Matrix<float> shadow=base;
            shadow.scale(scale*1.25f,scale*1.25f,scale*1.25f);
            shadow.translate(-sign->sizeX()*0.5f,-sign->sizeY()*0.5f,-sign->sizeZ()*0.1f);
            m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
            m_shader->setMatrices(shadow,m_view,signProjection);
            m_shader->setMaterialColor(plasma::Vector<4,float>(0.0f,0.0f,0.0f,1.0f));
            sign->draw();
            m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
            base.scale(scale,scale,scale);
            base.translate(-sign->sizeX()*0.5f,-sign->sizeY()*0.5f,0.0f);
            m_shader->setMatrices(base,m_view,signProjection);
            m_shader->setMaterialColor(plasma::Vector<4,float>(1.0f,1.0f,1.0f,1.0f));
            sign->draw();
        };
        if (region) {
            for (int i = 0; i < 8; i++) {
                for (int j = 0; j < 8; j++) {
                    Region::Record &record = region->m_records[i * 8 + j];
                    if (!record.kind && !record.mission.kind) continue;
                    const bool visitedCenter = wasVisited(int(record.center[0]) / BlocksPerZone,
                                                          int(record.center[1]) / BlocksPerZone);
                    const bool visitedMission = record.mission.kind == MissionMonster
                        ? wasVisited(record.mission.targetZone[0], record.mission.targetZone[1]) : visitedCenter;
                    bool clearedDungeon = record.mission.kind == MissionDungeon && record.mission.progress == MissionCompleted;
                    const int mx=record.mission.kind==MissionMonster?record.mission.targetZone[0]*256+128:int(record.center[0]);
                    const int my=record.mission.kind==MissionMonster?record.mission.targetZone[1]*256+128:int(record.center[1]);
                    // 2.2.9: a dungeon the guild sent the traveler to shows whether or not they have been there.
                    const bool guildSite = record.mission.kind == MissionDungeon && siteRevealed(mx,my);
                    if (((visitedMission && seenOnChart(mx,my)) || guildSite) && record.mission.kind && (record.mission.progress != MissionCompleted || clearedDungeon)) {
                    if(!firstMission(mx,my))continue;
                        Sprite *sign = m_world->m_spriteManager.sprite(clearedDungeon ? SpriteSkull : SpriteMission);
                        plasma::Matrix<float> model;
                        model.identity();
                        if (record.mission.kind == MissionMonster)
                            model.translate((float)(Fixed(record.mission.targetZone[0] * 256 + 128) - center[0]),
                                            (float)(Fixed(record.mission.targetZone[1] * 256 + 128) - center[1]),
                                            (float)(Fixed(record.height) - center[2] + 100));
                        else
                            model.translate((float)(record.center[0] - center[0]),
                                            (float)(record.center[1] - center[1]),
                                            (float)(Fixed(record.height) - center[2] + 100));
                        model.rotateZ(m_clock * 0.02f);
                        drawSign(sign,model);
                    }
                    // A town's sign appears once the traveler has been there (settlementKnown); until
                    // then the roads' signposts are the way to find it.
                    if (record.kind == Region::Record::SceneryCity &&
                        (living ? settlementKnown(record)
                                : visitedCenter && seenOnChart(int(record.center[0]),int(record.center[1])))) {
                        const plasma::Vector<3, Fixed> &position = m_world->m_localPlayer->m_entityData.position;
                        plasma::Vector<2, float> distance(plasma::Vector<2, Fixed>(position[0], position[1]) -
                                                          record.center);
                        if (distance[0] * distance[0] + distance[1] * distance[1] > 262144.0f) {
                            Sprite *sign = m_world->m_spriteManager.sprite(SpriteCity);
                            plasma::Matrix<float> model;
                            model.identity();
                            model.translate((float)(record.center[0] - center[0]),
                                            (float)(record.center[1] - center[1]),
                                            (float)(Fixed(record.height) - center[2] + 100));
                            drawSign(sign,model);
                        }
                    }
                }
            }
        }
    }
    if (terrain) {
        drawGuildMarkers(center,zoom,radius,full,signProjection); // 2.2.11 guild journal
        drawGuildSites(center,zoom,radius,full,signProjection);
        drawRumorSites(center,zoom,radius,full,signProjection); // 2.2.15 places townsfolk told of
        drawPins(center,zoom,radius,full,signProjection);       // patch 723: the traveler's own pins
    }

    // The creatures to sign: players, enemies of a mission, and (zoomed in) vendors, within radius
    // zones (at least one).
    m_shader->apply();
    m_shader->setFogScale(1.0e9f);
    std::vector<SignedCreature> creatures;
    // Patch 756: vendors' shop signs from the same shared zoom on the big map and the minimap.
    const bool shopSigns = s_miniReach > 0.f ? miniShared(s_miniReach) >= ShopSignZoom - 1e-3f : zoom >= ShopSignZoom;
    // Patch 725 (the player, 2026-12-09, of the wagon office: "There's no icon either"): the office's wagon wheel
    // is signed at its door whoever is in and whatever the hour, so its keeper's own sign (which the map
    // only drew during opening hours) is left out.
    travelways::Yard wagonOffice;
    if(terrain && m_world->m_localPlayer)
        travelways::wagonYard(*m_world,int(m_world->m_localPlayer->m_entityData.position[0]),int(m_world->m_localPlayer->m_entityData.position[1]),wagonOffice);
    for (std::map<long long, Creature *>::iterator it = m_world->m_creatures.begin(); it != m_world->m_creatures.end();
         ++it) {
        Creature *creature = it->second;
        if (!creature)
            continue;
        unsigned char hostility = creature->m_entityData.hostilityType;
        // The dungeon chart records its keeper and route itself. Surface shop signs and
        // mission skulls do not identify the objects and creatures of an underground camp.
        if(!terrain && (hostility!=HostilityPlayer || std::abs(float(creature->m_entityData.position[2]-center[2]))>40.f))continue;
        if(hostility!=HostilityPlayer && !seenOnChart(int(creature->m_entityData.position[0]),int(creature->m_entityData.position[1])))continue;
        if (hostility != HostilityPlayer &&
            !wasVisited(int(creature->m_entityData.position[0]) / BlocksPerZone,
                        int(creature->m_entityData.position[1]) / BlocksPerZone)) continue;
        if (hostility != HostilityPlayer &&
            !(hostility == HostilityEnemy &&
              (creature->m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagMissionResident)))) {
            if (!shopSigns)
                continue;
            if(living && m_world->m_marketTerritories>=7 && (creature->m_entityData.questZone[2]&0xffff0000)==wollay::orders::FamilyTag)continue;
            if(living && m_world->m_marketTerritories>=7) {
                const int role=wollay::wardRole(*creature);
                if(role==wollay::Mender || role==wollay::Smith || role==wollay::Keeper ||
                   role==wollay::Baker || role==wollay::Merchant)continue;
            }
            unsigned char classType = creature->m_entityData.classType;
            if (classType != ClassInnkeeper && classType != ClassItemVendor && classType != ClassArmorVendor &&
                classType != ClassWeaponVendor && classType != ClassAnalyzer && classType != ClassSmith &&
                classType != ClassCarpenter && classType != ClassTailor)
                continue;
        }
        // Signs over the underground chart: only this floor's (40 blocks up or down).
        // Patch 756: on a zoomed-in minimap, only over the trimmed square of land.
        int range = s_miniReach > 0.f ? int(miniCut > 0.f ? miniCut : s_miniReach) : (radius < 1 ? 1 : radius) * 256;
        if (fabs((float)(center[0] - creature->m_entityData.position[0])) > range ||
            fabs((float)(center[1] - creature->m_entityData.position[1])) > range)
            continue;
        plasma::Vector<3, float> point = m_view * plasma::Vector<3, float>(creature->m_entityData.position - center);
        SignedCreature signedCreature = {creature, -point[2]};
        creatures.push_back(signedCreature);
    }
    std::sort(creatures.begin(), creatures.end(), SignedCreatureDepthLess());

    const plasma::Vector<3, Fixed> &position = m_world->m_localPlayer->m_entityData.position;
    plasma::Vector<3, float> away((float)(position[0] - Fixed(WorldCenterBlockCoordinate)),
                                  (float)(position[1] - Fixed(WorldCenterBlockCoordinate)), 0.0f);
    if (away.squaredLength() > 0.0f) {
        away.normalize();
        away *= 300.0f;
    }
    m_awayPoint = plasma::Vector<3, float>((float)(Fixed(away[0]) - center[0] + position[0]),
                                           (float)(Fixed(away[1]) - center[1] + position[1]), 0.0f);
    // Creature-sign lighting: white diffuse, blue ambient, normalized (0, 0.5, 1) direction and gray
    // material.
    m_shader->setLight(
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f), plasma::Vector<4, float>(0.2f, 0.3f, 0.4f, 1.0f),
        plasma::Vector<3, float>(0.0f, 0.5f, 1.0f).normalized(), plasma::Vector<4, float>(0.4f, 0.4f, 0.4f, 1.0f));

    SpriteManager &sprites = m_world->m_spriteManager;
    // 2.2.9: creature signs 30% larger (still one screen size at every zoom), with a
    // fuller black rim.
    float outlineScale = 7.0f / zoom;
    float signScale = 5.2f / zoom;
    if(authored && !full){outlineScale*=.72f;signScale*=.72f;}
    // Patch 758 (the player, 2026-12-12: "The map icons don't line up correctly with some of the buildings"): a shop's
    // sign stood at its keeper's feet, on the shop floor under the roof, and the tilted map drew it a roof's
    // height off the building it names, out over the street in front. A vendor's sign (and the wagon office's
    // wheel) now stands on the top of the column it is in, the roof the map draws there (within 48 blocks over).
    auto onRoof = [&](plasma::Vector<3, Fixed> at) {
        const int x = int(std::floor(float(at[0]))), y = int(std::floor(float(at[1]))), z0 = int(std::floor(float(at[2])));
        for (int z = z0 + 48; z > z0 + 1; --z)
            if (m_world->getBlock(x, y, z, nullptr).isSolid()) {
                at[2] = Fixed(z + 1);
                break;
            }
        return at;
    };
    auto signAt = [&](const Creature *c) {
        const auto &e=c->m_entityData;
        if(e.hostilityType!=HostilityFriendlyNpc)return c->m_drawnPosition;
        const auto &slot=e.spawnSlot;
        if(slot[0]>=0 && slot[1]>=0 && slot[2]>=0) {
            const auto *home=m_world->zone(slot[0],slot[1]);
            if(home && size_t(slot[2])<home->m_spawns.size() && home->m_spawns[slot[2]])
                return onRoof(home->m_spawns[slot[2]]->position);
        }
        return onRoof(e.position);
    };
    for (std::vector<SignedCreature>::iterator it = creatures.begin(); it != creatures.end(); ++it) {
        // A black silhouette, larger and without depth writes.
        plasma::Matrix<float> model;
        model.identity();
        model.translate(plasma::Vector<3, float>(signAt(it->creature) - center));
        const bool localHead=full && m_world->m_livingGeography && it->creature==m_world->m_localPlayer;
        const float headFactor=localHead?.49f:1.f;
        if(localHead)model.translate(0,0,22.f/zoom);
        model.scale(outlineScale*headFactor,outlineScale*headFactor,outlineScale*headFactor);
        m_shader->setMaterialColor(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f));
        m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        if (it->creature->m_entityData.hostilityType == HostilityEnemy) {
            Sprite *skull = sprites.sprite(SpriteSkull);
            if (skull) {
                plasma::Matrix<float> turned = model;
                turned.rotateZ(it->creature->m_drawnRotation[2]);
                turned.translate(-skull->sizeX() * 0.5f, -skull->sizeY() * 0.5f, -skull->sizeZ() * 0.5f);
                m_shader->setMatrices(turned, m_view, signProjection);
                skull->draw();
            }
        } else if (it->creature->m_entityData.hostilityType == HostilityFriendlyNpc) {
            // The vendor's shop sign.
            // 2.2.17: each kind of shop its own sign (NovaShopIcons.h), not the bag for every counter.
            Sprite *sign = shop_icons::sprite(sprites, m_shader->getDevice(), shop_icons::kind(*it->creature));
            if (sign) {
                plasma::Matrix<float> turned = model;
                turned.scale(0.5f, 0.5f, 0.5f);
                turned.rotateZ(-rotation[2]);
                turned.translate(-sign->sizeX() * 0.5f, -sign->sizeY() * 0.5f, -sign->sizeZ() * 0.5f);
                m_shader->setMatrices(turned, m_view, signProjection);
                sign->draw();
            }
        } else {
            short head = it->creature->m_entityData.appearance.headModel;
            if (sprites.sprite(head)) {
                plasma::Matrix<float> turned = model;
                turned.rotateZ(it->creature->m_drawnRotation[2]);
                turned.translate(-sprites.sprite(head)->sizeX() * 0.5f, -sprites.sprite(head)->sizeY() * 0.5f,
                                 -sprites.sprite(head)->sizeZ() * 0.5f);
                m_shader->setMatrices(turned, m_view, signProjection);
                sprites.sprite(it->creature->m_entityData.appearance.headModel)->draw();
            }
            short hair = it->creature->m_entityData.appearance.hairModel;
            if (sprites.sprite(hair)) {
                plasma::Matrix<float> turned = model;
                turned.rotateZ(it->creature->m_drawnRotation[2]);
                turned.translate(-sprites.sprite(hair)->sizeX() * 0.5f, -sprites.sprite(hair)->sizeY() * 0.5f,
                                 -sprites.sprite(hair)->sizeZ() * 0.5f);
                m_shader->setMatrices(turned, m_view, signProjection);
                sprites.sprite(it->creature->m_entityData.appearance.hairModel)->draw();
            }
        }

        // The sign itself, in its colours.
        model.identity();
        model.translate(plasma::Vector<3, float>(signAt(it->creature) - center));
        if(localHead)model.translate(0,0,22.f/zoom);
        model.scale(signScale*headFactor,signScale*headFactor,signScale*headFactor);
        m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
        if (it->creature->m_entityData.hostilityType == HostilityEnemy) {
            Sprite *skull = sprites.sprite(SpriteSkull);
            if (skull) {
                plasma::Matrix<float> turned = model;
                turned.rotateZ(it->creature->m_drawnRotation[2]);
                turned.translate(-skull->sizeX() * 0.5f, -skull->sizeY() * 0.5f, -skull->sizeZ() * 0.5f);
                m_shader->setMatrices(turned, m_view, signProjection);
                m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                skull->draw();
            }
        } else if (it->creature->m_entityData.hostilityType == HostilityFriendlyNpc) {
            // The vendor's shop sign.
            // 2.2.17: each kind of shop its own sign (NovaShopIcons.h), not the bag for every counter.
            Sprite *sign = shop_icons::sprite(sprites, m_shader->getDevice(), shop_icons::kind(*it->creature));
            if (sign) {
                plasma::Matrix<float> turned = model;
                turned.scale(0.5f, 0.5f, 0.5f);
                turned.rotateZ(-rotation[2]);
                turned.translate(-sign->sizeX() * 0.5f, -sign->sizeY() * 0.5f, -sign->sizeZ() * 0.5f);
                m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                m_shader->setMatrices(turned, m_view, signProjection);
                sign->draw();
            }
        } else {
            short head = it->creature->m_entityData.appearance.headModel;
            if (sprites.sprite(head)) {
                plasma::Matrix<float> turned = model;
                turned.rotateZ(it->creature->m_drawnRotation[2]);
                turned.translate(-sprites.sprite(head)->sizeX() * 0.5f, -sprites.sprite(head)->sizeY() * 0.5f,
                                 -sprites.sprite(head)->sizeZ() * 0.5f);
                m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
                m_shader->setMatrices(turned, m_view, signProjection);
                sprites.sprite(it->creature->m_entityData.appearance.headModel)->draw();
            }
            short hair = it->creature->m_entityData.appearance.hairModel;
            if (sprites.sprite(hair)) {
                plasma::Matrix<float> turned = model;
                turned.rotateZ(it->creature->m_drawnRotation[2]);
                turned.translate(-sprites.sprite(hair)->sizeX() * 0.5f, -sprites.sprite(hair)->sizeY() * 0.5f,
                                 -sprites.sprite(hair)->sizeZ() * 0.5f);
                plasma::Vector<3, unsigned char> &hairColor = it->creature->m_entityData.appearance.hairColor;
                m_shader->setMaterialColor(plasma::Vector<4, float>(hairColor[0] / 255.0f, hairColor[1] / 255.0f,
                                                                    hairColor[2] / 255.0f, 1.0f));
                m_shader->setMatrices(turned, m_view, signProjection);
                sprites.sprite(it->creature->m_entityData.appearance.hairModel)->draw();
            }
        }
    }
    if(terrain && living && shopSigns) {
        const int range=miniCut>0.f?int(miniCut):(std::max)(1,radius)*256;
        const int x0=int(center[0]),y0=int(center[1]);
        for(int x=(x0-range)/256;x<=(x0+range)/256;++x)
        for(int y=(y0-range)/256;y<=(y0+range)/256;++y) {
            const auto *home=m_world->zone(x,y);
            if(!home || !wasVisited(x,y))continue;
            for(const auto &roof:home->m_shopRoofs) {
                if(std::abs(roof.x-x0)>range || std::abs(roof.y-y0)>range || !seenOnChart(roof.x,roof.y))continue;
                const auto icon=roof.trade<0?shop_icons::alpha(SpriteSmithySign):shop_icons::tradeSign(roof.trade);
                if(!icon.any())continue;
                Sprite *sign=shop_icons::sprite(sprites,m_shader->getDevice(),icon);
                if(!sign)continue;
                const plasma::Vector<3,Fixed> at{Fixed(roof.x)+.5f,Fixed(roof.y)+.5f,Fixed(roof.z)};
                for(int pass=0;pass<2;++pass) {
                    plasma::Matrix<float> model;
                    model.identity();
                    model.translate(plasma::Vector<3, float>(at - center));
                    const float scale=pass?signScale:outlineScale;
                    model.scale(scale,scale,scale);
                    model.scale(0.5f, 0.5f, 0.5f);
                    model.rotateZ(-rotation[2]);
                    model.translate(-sign->sizeX() * 0.5f, -sign->sizeY() * 0.5f, -sign->sizeZ() * 0.5f);
                    m_shader->setMaterialColor(pass?plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f):plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f));
                    m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE, pass?TRUE:FALSE);
                    m_shader->setMatrices(model, m_view, signProjection);
                    sign->draw();
                }
            }
        }
    }
    if(wagonOffice.found && shopSigns) {
        const int ox=int(std::floor(wagonOffice.doorX)),oy=int(std::floor(wagonOffice.doorY));
        const int range = s_miniReach > 0.f ? int(miniCut > 0.f ? miniCut : s_miniReach) : (radius < 1 ? 1 : radius) * 256;
        Sprite *sign = shop_icons::sprite(sprites, m_shader->getDevice(), shop_icons::built(shop_icons::Wheel));
        if(sign && seenOnChart(ox,oy) && wasVisited(ox/BlocksPerZone,oy/BlocksPerZone) &&
           fabs((float)(center[0]-Fixed(ox)))<=range && fabs((float)(center[1]-Fixed(oy)))<=range) {
            const plasma::Vector<3,Fixed> at{Fixed(wagonOffice.doorX),Fixed(wagonOffice.doorY),
                wagonOffice.zKnown?Fixed(double(wagonOffice.z)):m_world->m_localPlayer->m_entityData.position[2]};
            for(int pass=0;pass<2;++pass) {
                plasma::Matrix<float> model;
                model.identity();
                model.translate(plasma::Vector<3, float>(onRoof(at) - center));
                const float scale=pass?signScale:outlineScale;
                model.scale(scale,scale,scale);
                model.scale(0.5f, 0.5f, 0.5f);
                model.rotateZ(-rotation[2]);
                model.translate(-sign->sizeX() * 0.5f, -sign->sizeY() * 0.5f, -sign->sizeZ() * 0.5f);
                m_shader->setMaterialColor(pass?plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f):plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f));
                m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE, pass?TRUE:FALSE);
                m_shader->setMatrices(model, m_view, signProjection);
                sign->draw();
            }
        }
    }
    m_device->SetScissorRect(&previousClip);
    m_device->SetRenderState(D3DRS_SCISSORTESTENABLE,previousScissor);
    if(!full)m_device->Clear(0,nullptr,D3DCLEAR_ZBUFFER,0,1.f,0);
}

void WorldMap::enterRegions()
{
    EnterCriticalSection(&m_regionLock);
}

LandscapeTile *WorldMap::nearestLandscape(int x, int y)
{
    int minX = (x - 0x4000) / 0x4000;
    int minY = (y - 0x4000) / 0x4000;
    int maxX = (x + 0x4000) / 0x4000;
    int maxY = (y + 0x4000) / 0x4000;
    plasma::Vector<2, float> offset = m_world->landscapeOffset(x, y);
    int positionX = (int)(x + offset[0]);
    int positionY = (int)(y + offset[1]);
    LandscapeTile *nearest = 0;
    int nearestDistance = 0;
    for (int i = minX; i <= maxX; i++) {
        for (int j = minY; j <= maxY; j++) {
            if (i < 0 || j < 0 || i >= 1024 || j >= 1024)
                return 0;
            LandscapeTile *tile = m_landscape[i][j];
            if (!tile || (!m_world->m_livingGeography && !tile->m_sprite))
                return 0;
            int distance = (int)m_world->distanceSquared(tile->m_info.column, positionX, positionY);
            if (!nearest || distance < nearestDistance) {
                nearest = tile;
                nearestDistance = distance;
            }
        }
    }
    return nearest;
}

void WorldMap::leaveRegions()
{
    LeaveCriticalSection(&m_regionLock);
}

// Locks zones while the generation thread accesses them.
void WorldMap::enterZones()
{
    EnterCriticalSection(&m_zoneLock);
}

void WorldMap::leaveZones()
{
    LeaveCriticalSection(&m_zoneLock);
}

void WorldMap::clear()
{
    std::vector<std::pair<int,int>> regions,landscapes;
    for (int x=0;x<1024;++x) {
        for (int y=0;y<1024;++y) {
            if (m_regions[x][y]) regions.emplace_back(x,y);
            if (m_landscape[x][y]) landscapes.emplace_back(x,y);
        }
    }
    auto &chart=personalMap();
    if (m_database.isOpen() && !chart.prefix.empty()) {
        // One durable commit for the retiring chart. Reuse the ordinary encoders and
        // store its aggregate only after every eligible region and landscape succeeds.
        std::vector<std::pair<std::pair<int,int>,ChartEntry>> pending;
        {
            std::lock_guard<std::mutex> lock(chartOwnersMutex);
            for(const auto &row:trailOwners[this].sheets)
                if(row.second.dirty)pending.emplace_back(row.first,row.second);
        }
        auto snapshot=[&] {
            for(const auto &row:pending) {
                BytesIO bits;
                encodeSheet(bits,row.second);
                if(!chart.write(m_database,chartSheetKey(row.first.first,row.first.second),bits))return false;
            }
            for (const auto &p:regions) if (!writeRegion(p.first,p.second,false)) return false;
            for (const auto &p:landscapes) if (!writeLandscape(p.first,p.second)) return false;
            BytesIO count;
            count.write(&m_discovered,sizeof(m_discovered));
            return chart.write(m_database,"discovered",count);
        };
        if (!m_database.writeAtomically(snapshot)) {
            Sleep(50);
            if (!m_database.writeAtomically(snapshot))
                std::cerr<<"Could not save the final chart. Its previous checkpoint was retained."<<std::endl;
        }
    }
    for (const auto &p:regions) {
        delete m_regions[p.first][p.second];
        m_regions[p.first][p.second]=nullptr;
    }
    for (const auto &p:landscapes) {
        delete m_landscape[p.first][p.second];
        m_landscape[p.first][p.second]=nullptr;
    }
    if (m_database.isOpen())
        m_database.close();
    m_discovered=0;
    personalMap()={};
    std::lock_guard<std::mutex> lock(chartOwnersMutex);
    trailOwners.erase(this);blueBoards.erase(this);
    { std::lock_guard<std::mutex> sites(guildSitesMutex); guildSites.erase(this); rumorSites.erase(this); pinSites.erase(this); }
    land_shape::forget(*this);
}

void WorldMap::unloadRegion(int x, int y)
{
    if (x < 0 || y < 0 || x >= 1024 || y >= 1024)
        return;
    MapRegion *region = m_regions[x][y];
    if (!region)
        return;
    saveRegion(x, y);
    EnterCriticalSection(&m_regionLock);
    EnterCriticalSection(&m_zoneLock);
    m_regions[x][y] = 0;
    LeaveCriticalSection(&m_zoneLock);
    LeaveCriticalSection(&m_regionLock);
    delete region;
}

void WorldMap::unloadZone(int x, int y)
{
    if (x < 0 || y < 0 || x >= 0x10000 || y >= 0x10000)
        return;
    MapRegion *region = m_regions[x / 64][y / 64];
    if (!region)
        return;
    ZoneTile *tile = &region->m_tiles[x % 64][y % 64];
    Sprite *sprite = tile->m_sprite;
    if (!sprite)
        return;
    EnterCriticalSection(&m_regionLock);
    EnterCriticalSection(&m_zoneLock);
    tile->m_sprite = 0;
    tile->m_markers.clear();
    LeaveCriticalSection(&m_zoneLock);
    LeaveCriticalSection(&m_regionLock);
    delete sprite;
}

Region::Record *WorldMap::getRecord(int x, int y)
{
    if (x < 0 || y < 0 || x >= 0x2000 || y >= 0x2000)
        return 0;
    MapRegion *region = m_regions[x * 8 / 64][y * 8 / 64];
    if (!region)
        return 0;
    return &region->m_records[x % 8][y % 8];
}

ZoneTile *WorldMap::getZoneTile(int x, int y)
{
    if (x < 0 || y < 0 || x >= 0x10000 || y >= 0x10000)
        return 0;
    MapRegion *region = m_regions[x / 64][y / 64];
    if (!region)
        return 0;
    return &region->m_tiles[x % 64][y % 64];
}

// Loads the landscape tile (x, y) from the database "land<x>_<y>" when it is not cached, then
// rebuilds its model (when new or marked) from the world: it takes the world's cells and records
// into the loaded map region, and, once the world has the records of the 3 x 3 regions around it,
// it draws every zone nearer to this region's column than to its neighbours' as a voxel: white
// when discovered, light grey when seen, grey otherwise.
namespace {
void copyMapRecords(World &world,MapRegion &region,int x,int y)
{
    for (int i=0;i<64;++i) for (int j=0;j<64;++j) {
        if (auto *cell=world.getCell(x*64+i,y*64+j)) region.m_tiles[i][j].m_cell=*cell;
    }
    for (int i=0;i<8;++i) for (int j=0;j<8;++j) {
        if (auto *entry=world.getRecord(x*8+i,y*8+j)) region.m_records[i][j]=*entry;
    }
}
}

// Creates a living landscape tile from its region record and the personal discovery bit
// saved for the land the player entered; loadLandscape then builds its Alpha region model.
void WorldMap::loadSurveyLandscape(int x,int y)
{
    auto *tile=m_landscape[x][y];
    if (tile) {
        EnterCriticalSection(&m_regionLock);
        bool dirty=tile->m_needsRebuild!=0;
        if (dirty) tile->m_needsRebuild=0;
        LeaveCriticalSection(&m_regionLock);
        if (dirty && !writeLandscape(x,y)) {
            EnterCriticalSection(&m_regionLock);
            tile->m_needsRebuild=1;
            LeaveCriticalSection(&m_regionLock);
        }
        return;
    }
    auto *record=m_world->getRegionRecord(x,y);
    if (!record) return;
    EnterCriticalSection(&m_zoneLock);
    if (auto *region=m_regions[x][y]) copyMapRecords(*m_world,*region,x,y);
    LeaveCriticalSection(&m_zoneLock);
    auto *next=new LandscapeTile;
    next->m_info=*record;
    next->m_origin={x*64,y*64};
    const auto key="land"+std::to_string(x)+"_"+std::to_string(y);
    BytesIO saved;
    if (personalMap().read(m_database,key,saved)) {
        // Both a historical sprite and a survey-only record use the Alpha v1 header.
        // Its compressed mesh is unnecessary here; the live world provides the region info.
        int version=0;
        saved.read(&version,sizeof(version));
        if (version==m_formatVersion && saved.size()>=int(sizeof(version)+sizeof(next->m_origin)+1)) {
            saved.read(&next->m_origin,sizeof(next->m_origin));
            unsigned char discovered=0;
            saved.read(&discovered,1);
            next->m_discovered=discovered==1;
        }
    }
    EnterCriticalSection(&m_regionLock);
    m_landscape[x][y]=next;
    LeaveCriticalSection(&m_regionLock);
}

namespace {
Sprite *cachedSprite(IDirect3DDevice9 *device,const chart_cache::Model &model) {
    if(model.voxels.empty())return nullptr;
    const auto &size=model.size;
    auto sprite=std::make_unique<Sprite>(device,false);
    sprite->resize(size[0],size[1],size[2]);
    std::memcpy(sprite->m_voxels,model.voxels.data(),model.voxels.size());
    sprite->prepareMesh();
    return sprite.release();
}
}

void WorldMap::loadLandscape(int x, int y)
{
    if (m_world->getName().empty())
        return;
    if (x < 0 || y < 0 || x >= 1024 || y >= 1024)
        return;
    LandscapeTile *tile = m_landscape[x][y];
    if (m_world->m_livingGeography) {
        // A living landscape takes its saved discovery from the survey record, then
        // builds the Alpha region model once its neighbours' records exist (it stays
        // marked until then), and again only when its discovery changes.
        if (!tile) {
            loadSurveyLandscape(x,y);
            tile = m_landscape[x][y];
            if (!tile)
                return;
            EnterCriticalSection(&m_regionLock);
            tile->m_needsRebuild = 1;
            LeaveCriticalSection(&m_regionLock);
        } else if (!tile->m_needsRebuild) {
            return;
        }
    } else if (tile) {
        if (!tile->m_needsRebuild)
            return;
    } else {
        std::stringstream key;
        key << "land" << x << "_" << y;
        BytesIO data;
        int version=0;unsigned char discovery=0;
        plasma::Vector<2,int> origin{0,0};
        if(personalMap().read(m_database,key.str(),data) && data.take(version) && version==m_formatVersion &&
           data.take(origin) && data.take(discovery) && discovery<=1) {
            auto next=std::make_unique<LandscapeTile>();
            next->m_origin=origin;next->m_discovered=(discovery==1);
            chart_cache::Model shape;
            if(chart_cache::model(data,shape) && data.take(next->m_info))
                next->m_sprite=cachedSprite(m_device,shape);
            else {
                next->m_info={};
                next->m_needsRebuild=1;
            }
            EnterCriticalSection(&m_regionLock);
            tile=next.release();m_landscape[x][y]=tile;
            LeaveCriticalSection(&m_regionLock);
        }
    }

    World::RegionRecord *record = m_world->getRegionRecord(x, y);
    if (!record)
        return;
    MapRegion *region = m_regions[x][y];
    if (region) {
        EnterCriticalSection(&m_zoneLock);
        copyMapRecords(*m_world,*region,x,y);
        LeaveCriticalSection(&m_zoneLock);
    }

    for (int i = x - 1; i <= x + 1; i++) {
        for (int j = y - 1; j <= y + 1; j++) {
            if (!m_world->getRegionRecord(i, j))
                return;
        }
    }
    if (!tile) {
        tile = new LandscapeTile;
        m_landscape[x][y] = tile;
    }
    tile->m_info = *record;

    // 2.2.17 (FREEZES F): the two passes below (about 37,000 zone columns, each against 8 neighbours'
    // columns), the mesh and the chart write ran with the world's zones held (the caller takes them for
    // the record lookups), so the mesher, the zone thread's cleanup and, behind them, the frame waited.
    // The 3 x 3 records are copied here (they are only removed by the zone thread, under the zones) and
    // the rest runs with the zones let go; they are taken again before returning to the caller.
    World::RegionRecord nearRecords[3][3];
    bool nearKnown[3][3] = {};
    for (int di = -1; di <= 1; di++)
        for (int dj = -1; dj <= 1; dj++)
            if (World::RegionRecord *other = m_world->getRegionRecord(x + di, y + dj)) {
                nearRecords[di + 1][dj + 1] = *other;
                nearKnown[di + 1][dj + 1] = true;
            }
    const World::RegionRecord own = *record;
    struct ZonesReleased {
        World *world;
        explicit ZonesReleased(World *w) : world(w) { world->leaveZones(); }
        ~ZonesReleased() { world->enterZones(); }
    } released(m_world);
    auto neighbour = [&](int di, int dj) -> const World::RegionRecord * {
        return nearKnown[di + 1][dj + 1] ? &nearRecords[di + 1][dj + 1] : nullptr;
    };

    // The zones of this region and the next one around it that lie nearer to this region's column than
    // to any neighbour's.
    bool empty = true;
    plasma::Vector<2, int> maximum;
    plasma::Vector<2, int> minimum;
    for (int i = x * 64 - 64; i <= (x + 2) * 64; i++) {
        for (int j = y * 64 - 64; j <= (y + 2) * 64; j++) {
            plasma::Vector<2, float> offset = m_world->landscapeOffset(i * 256, j * 256);
            int blockX = (int)(i * 256 + offset[0]);
            int blockY = (int)(j * 256 + offset[1]);
            int distance = (int)m_world->distanceSquared(own.column, blockX, blockY);
            for (int di = -1; di <= 1; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    if (di == 0 && dj == 0)
                        continue;
                    const World::RegionRecord *other = neighbour(di, dj);
                    // Bounds require every neighbor to be available.
                    if (!other || distance > m_world->distanceSquared(other->column, blockX, blockY))
                        goto notNearest;
                }
            }
            if (empty) {
                minimum = plasma::Vector<2, int>(i, j);
                maximum = plasma::Vector<2, int>(i, j);
                empty = false;
            } else {
                if (i < minimum[0])
                    minimum[0] = i;
                if (j < minimum[1])
                    minimum[1] = j;
                if (i > maximum[0])
                    maximum[0] = i;
                if (j > maximum[1])
                    maximum[1] = j;
            }
        notNearest:;
        }
    }
    if (empty) {
        // Nothing of this region is nearest its column; do not survey it again every pass.
        tile->m_needsRebuild = 0;
        return;
    }

    tile->m_needsRebuild = 0;
    Sprite *sprite = new Sprite(m_device, false);
    // 2.2.16: built on the CPU here; the game thread uploads it (Sprite::ready).
    sprite->resize(maximum[0] - minimum[0] + 1, maximum[1] - minimum[1] + 1, 1);
    for (int i = x * 64 - 64; i < (x + 2) * 64; i++) {
        for (int j = y * 64 - 64; j < (y + 2) * 64; j++) {
            plasma::Vector<2, float> offset = m_world->landscapeOffset(i * 256, j * 256);
            int blockX = (int)(i * 256 + offset[0]);
            int blockY = (int)(j * 256 + offset[1]);
            int distance = (int)m_world->distanceSquared(own.column, blockX, blockY);
            for (int di = -1; di <= 1; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    if (di == 0 && dj == 0)
                        continue;
                    const World::RegionRecord *other = neighbour(di, dj);
                    // The draw pass compares only available neighbors.
                    if (other && distance > m_world->distanceSquared(other->column, blockX, blockY))
                        goto notDrawn;
                }
            }
            {
                ZoneTile *zoneTile = getZoneTile(i, j);
                if (zoneTile && zoneTile->m_flags) {
                    if (zoneTile->m_flags & (1 << ZoneTileDiscovered))
                        sprite->voxel(i - minimum[0], j - minimum[1], 0) =
                            plasma::Vector<3, unsigned char>(255, 255, 255);
                    else
                        sprite->voxel(i - minimum[0], j - minimum[1], 0) =
                            plasma::Vector<3, unsigned char>(220, 220, 220);
                } else {
                    sprite->voxel(i - minimum[0], j - minimum[1], 0) = plasma::Vector<3, unsigned char>(200, 200, 200);
                }
            }
        notDrawn:;
        }
    }
    sprite->prepareMesh();
    EnterCriticalSection(&m_zoneLock);
    tile->m_origin = minimum;
    delete tile->m_sprite;
    tile->m_sprite = sprite;
    LeaveCriticalSection(&m_zoneLock);
    saveLandscape(x, y);
}

void WorldMap::loadRegion(int x, int y)
{
    if (m_world->getName().empty())
        return;
    if (x < 0 || y < 0 || x >= 1024 || y >= 1024)
        return;
    if (m_regions[x][y])
        return;
    MapRegion *region = new MapRegion;
    std::stringstream key;
    key << "reg" << x << "_" << y;
    BytesIO data;
    if (personalMap().read(m_database,key.str(),data)) {
        int version;
        data.read(&version, sizeof(version));
        for (int i = 0; i < 64; i++) {
            for (int j = 0; j < 64; j++) {
                ZoneTile &tile = region->m_tiles[i][j];
                data.read(&tile.m_flags, sizeof(tile.m_flags));
                data.read(&tile.m_cell.kind, sizeof(tile.m_cell.kind));
                data.read(&tile.m_cell.style, sizeof(tile.m_cell.style));
                data.read(&tile.m_cell.unused02, sizeof(tile.m_cell.unused02));
                data.read(&tile.m_cell.unused03, sizeof(tile.m_cell.unused03));
                data.read(&tile.m_cell.seed, sizeof(tile.m_cell.seed));
                data.read(&tile.m_cell.level, sizeof(tile.m_cell.level));
                data.read(&tile.m_cell.rarity, sizeof(tile.m_cell.rarity));
            }
        }
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                Region::Record &record = region->m_records[i][j];
                data.read(&record.kind, sizeof(record.kind));
                data.read(&record.style, sizeof(record.style));
                data.read(&record.seed, sizeof(record.seed));
                data.read(&record.level, sizeof(record.level));
                data.read(&record.rarity, sizeof(record.rarity));
                data.read(&record.height, sizeof(record.height));
                data.read(&record.center, sizeof(record.center));
                data.read(&record.radius, sizeof(record.radius));
            }
        }
    }
    // 2.2.14 (freezes): the map thread reads and saves the chart database without the world's zone
    // lock (a slow disk held it, and the frame behind it, for seconds); only the copy of the world's
    // records takes it, before the chart's own lock as everywhere else.
    m_world->enterZones();
    EnterCriticalSection(&m_zoneLock);
    m_regions[x][y] = region;
    copyMapRecords(*m_world,*region,x,y);
    LeaveCriticalSection(&m_zoneLock);
    m_world->leaveZones();
    saveRegion(x, y);
}

// Loads a cached tile, or downsamples the live zone into 8-block voxels.
namespace {
const int MinimumGroundSearchSentinel = 10000000;
const int RegionBorderMarkerSamplingStride = 4;

using MapColor=plasma::Vector<3,unsigned char>;
using ColorSum=plasma::Vector<3,int>;
enum SurfaceKind { Land, Water, Paving, Roof, SurfaceKinds };
struct SurfaceMean {
    int count=0, height=0;
    ColorSum color{0,0,0};
    // 2.2.9: columns whose top is a thin layer over open air (a bridge deck, a floating
    // island, an arch, a broad cap): the layer's underside, the ground below and its colour.
    int gaps=0, under=0, ground=0;
    ColorSum groundColor{0,0,0};
    void add(int z,const MapColor &rgb) { ++count; height+=z; color+=ColorSum(rgb); }
};
// under/ground: the slab's lowest map step and the ground's top step, or -1 for a solid column.
struct MapCap { int top; MapColor color; int under=-1, ground=-1; MapColor groundColor{0,0,0}; };
// A layer at most this thick over at least this much open (non-interior) air is drawn apart.
constexpr int SlabDepth=24, SlabGap=10;
constexpr int SurfaceStride=4, TileColumns=256/SurfaceStride;
void surveyColumn(World &world,Zone &zone,int x,int y,SurfaceMean (&group)[SurfaceKinds]) {
    Field &field=zone.m_fields[x+y*256];
    if(!field.m_blocks || field.m_size<=0) {
        const int wx=zone.m_position[0]*256+x,wy=zone.m_position[1]*256+y;
        const float surface=world.wildSurfaceAt(wx,wy);
        if(surface<=0.f)group[Water].add(0,{80,100,255});
        else group[Land].add(int(surface),MapColor(world.rockColor(wx,wy,int(surface),&zone)));
        return;
    }
    int read=field.m_size-1;
    while(read>=0 && field.getBlock(read).blockType()==BlockAir) --read;
    const int height=field.m_baseZ+read;
    // Alpha's map water: the fixed blue (80, 100, 255).
    if(height<0) { group[Water].add(0,{80,100,255}); return; }
    // A column with no stored block (all air above its base) is rock at its base; reading
    // block -1 gave a black voxel, which the map draws as a hole.
    if(read<0) {
        group[Land].add(height,MapColor(world.rockColor(zone.m_position[0]*256+x,zone.m_position[1]*256+y,height,&zone)));
        return;
    }
    const Block &block=field.getBlock(read);
    const int type=block.blockType();
    const auto kind=type==BlockRoad?Paving:type==BlockBuilding?Roof:
                    type==BlockWater || type==BlockWet?Water:Land;
    MapColor color=block.color;
    if(kind==Water) color=(wick::standalone())?MapColor(41,51,70):MapColor(80,100,255);
    else if(type==BlockSolid) color=MapColor(world.rockColor(zone.m_position[0]*256+x,zone.m_position[1]*256+y,height,&zone));
    group[kind].add(height,color);
    if(kind==Water) return;
    // The layer: at most SlabDepth solid blocks, then open sky-lit air (cave, house and
    // cellar air carries BlockFlagInterior and keeps the column solid), then ground.
    int k=read;
    while(k>=0 && read-k<=SlabDepth && field.getBlock(k).blockType()!=BlockAir) --k;
    if(k<0 || read-k>SlabDepth) return;
    const int underside=k+1;
    while(k>=0 && field.getBlock(k).blockType()==BlockAir && !field.getBlock(k).isInterior()) --k;
    if(k<0 || underside-1-k<SlabGap || field.getBlock(k).blockType()==BlockAir) return;
    const Block &floor=field.getBlock(k);
    const int floorType=floor.blockType();
    MapColor below=floor.color;
    if(floorType==BlockWater || floorType==BlockWet) below={80,100,255};
    else if(floorType==BlockSolid) below=MapColor(world.rockColor(zone.m_position[0]*256+x,zone.m_position[1]*256+y,field.m_baseZ+k,&zone));
    auto &g=group[kind];
    ++g.gaps; g.under+=field.m_baseZ+underside; g.ground+=field.m_baseZ+k; g.groundColor+=ColorSum(below);
}
void surveyZone(World &world,Zone &zone,Sprite &sprite,int &datum,std::list<plasma::Vector<3,int>> &markers) {
    std::vector<MapCap> caps(TileColumns*TileColumns);
    const int district=world.m_vigil?vigil::district(zone.m_position[0],zone.m_position[1]):-1;
    // The authored sky bridges end high above the outer sea. Show the
    // playable relief down to the bottom of the court, without a full-height
    // artificial rock column reaching the ocean beneath each precipice.
    const int valleySite=world.m_wick?wick::district(zone.m_position[0],zone.m_position[1]):-1;
    const int bottomOfRelief=valleySite>=0?(std::max)(1,(wick::sites[valleySite].z-48)/8):district<0?0:(std::max)(1,(vigil::sites[district].z-48)/8);
    int low=1000000,high=0;
    for(int j=0;j<TileColumns;++j) for(int i=0;i<TileColumns;++i) {
        SurfaceMean group[SurfaceKinds];
        for(int dy=0;dy<SurfaceStride;++dy) for(int dx=0;dx<SurfaceStride;++dx)
            surveyColumn(world,zone,i*SurfaceStride+dx,j*SurfaceStride+dy,group);
        // A cart road can occupy half of each of two cells. Its deck and a
        // bank far beneath it must never be averaged into an imaginary hillside.
        SurfaceKind chosen=Land;
        if(group[Water].count>group[chosen].count) chosen=Water;
        if(group[Roof].count>=4 || group[Roof].count>group[chosen].count) chosen=Roof;
        if(group[Paving].count>=4 || group[Paving].count>group[chosen].count) chosen=Paving;
        const auto &g=group[chosen];
        auto &c=caps[i+j*TileColumns];
        c.top=(g.height+4*g.count)/(8*g.count);
        c.color=MapColor(g.color/g.count);
        // 2.2.9: most of the cell is a layer over open air. Keep at least one empty map
        // step between the layer and the ground, or draw the cell solid as before.
        if(g.gaps*2>=g.count) {
            const int under=(std::max)(0,(g.under+4*g.gaps)/(8*g.gaps));
            const int ground=(std::max)(0,(g.ground+4*g.gaps)/(8*g.gaps));
            if(ground+2<=under && under<=c.top) {
                c.under=under;c.ground=ground;c.groundColor=MapColor(g.groundColor/g.gaps);
                if(c.groundColor==MapColor(0,0,0)) c.groundColor[0]=1;
            }
        }
        // Black (and the sprite's pure marker colours) count as empty voxels: never a hole.
        if(c.color==MapColor(0,0,0) || c.color==MapColor(255,0,0) || c.color==MapColor(0,255,0) || c.color==MapColor(0,0,255))
            c.color[0]=(unsigned char)(c.color[0]==255?254:c.color[0]+1);
        low=(std::min)(low,c.ground>=0?c.ground:c.top); high=(std::max)(high,c.top);
        if(district>=0 || i%8 || j%8) continue;
        const int x=zone.m_position[0]*256+i*SurfaceStride,y=zone.m_position[1]*256+j*SurfaceStride;
        auto land=[&](int bx,int by){return wollay::landAt(world.m_generationSeed,bx,by,world.m_compactSettlements,true);};
        const auto a=land(x,y),b=land(x+32,y),n=land(x,y+32);
        if(!wollay::sameCountry(a,b) || !wollay::sameCountry(a,n))
            markers.emplace_back(x,y,c.top*8);
    }
    // The zone's outer cells reach down to the neighbouring zone's ground just outside
    // (or four units below this zone's lowest cap when that zone is not loaded), so a
    // lower neighbour, even below a cliff at the border, meets a wall instead of a slit.
    auto outside=[&](int i,int j,int dx,int dy) {
        const int wx=zone.m_position[0]*256+i*SurfaceStride+SurfaceStride/2+dx*SurfaceStride;
        const int wy=zone.m_position[1]*256+j*SurfaceStride+SurfaceStride/2+dy*SurfaceStride;
        Field *f=wx>=0 && wy>=0 ? world.getField(wx,wy) : nullptr;
        if(!f || f->m_size<=0) return low-4;
        int read=f->m_size-1;
        while(read>=0 && f->getBlock(read).blockType()==BlockAir) --read;
        return (std::max)(0,f->m_baseZ+read)/8;
    };
    std::vector<int> feet(TileColumns*TileColumns);
    int bottom=low-1;
    for(int j=0;j<TileColumns;++j) for(int i=0;i<TileColumns;++i) {
        // A layered cell's own column is its ground; walls reach down to a neighbour's ground.
        auto floorOf=[&](const MapCap &m){return m.ground>=0?m.ground:m.top;};
        int foot=floorOf(caps[i+j*TileColumns])-1;
        for(const auto &offset:{std::pair<int,int>{0,1},{0,-1},{1,0},{-1,0}}) {
            const int x=i+offset.first,y=j+offset.second;
            if(x>=0 && y>=0 && x<TileColumns && y<TileColumns) foot=(std::min)(foot,floorOf(caps[x+y*TileColumns]));
            else foot=(std::min)(foot,(std::min)(low-1,outside(i,j,offset.first,offset.second)));
        }
        feet[i+j*TileColumns]=foot;
        bottom=(std::min)(bottom,foot);
    }
    datum=(std::max)(0,bottom);
    sprite.resize(TileColumns,TileColumns,high-datum+1);
    for(int j=0;j<TileColumns;++j) for(int i=0;i<TileColumns;++i) {
        const auto &c=caps[i+j*TileColumns];
        if(district>=0 && c.top<bottomOfRelief)continue;
        const int foot=(std::max)(feet[i+j*TileColumns],bottomOfRelief);
        sprite.voxel(i,j,c.top-datum)=c.color;
        const auto side=MapColor(plasma::Vector<3,float>(c.color)*.78f);
        if(c.ground>=0) {
            // The layer from its underside to its top, open air, then the ground beneath.
            for(int k=(std::max)(c.under,datum);k<c.top;++k) sprite.voxel(i,j,k-datum)=side;
            if(c.ground>=datum && c.ground>=bottomOfRelief) sprite.voxel(i,j,c.ground-datum)=c.groundColor;
            const auto bank=MapColor(plasma::Vector<3,float>(c.groundColor)*.78f);
            for(int k=(std::max)(foot,datum);k<c.ground;++k) sprite.voxel(i,j,k-datum)=bank;
            continue;
        }
        for(int k=(std::max)(foot,datum);k<c.top;++k) sprite.voxel(i,j,k-datum)=side;
    }
}
}

void flushSurveyWrites(WorldMap &map)
{
    std::vector<std::pair<std::string, BytesIO>> rows;
    {
        std::lock_guard<std::mutex> hold(deferredSurveyMutex);
        auto found = deferredSurveys.find(&map);
        if (found == deferredSurveys.end()) return;
        rows.swap(found->second);
    }
    for (auto &row : rows) map.m_database.write(row.first, row.second);
}

void WorldMap::loadZone(int x, int y)
{
    if (m_world->getName().empty())
        return;
    if (x < 0 || y < 0 || x >= 0x10000 || y >= 0x10000)
        return;
    MapRegion *region = m_regions[x / 64][y / 64];
    if (!region)
        return;
    ZoneTile *tile = &region->m_tiles[x % 64][y % 64];
    // A living chart draws every zone the world has generated, as Alpha does.
    if(!m_world->m_livingGeography && !tile->visibleTerrain(false))return;
    Region::Cell *cell = m_world->getCell(x, y);
    if (cell) {
        EnterCriticalSection(&m_zoneLock);
        tile->m_cell = *cell;
        LeaveCriticalSection(&m_zoneLock);
    }
    Region::Record *record = m_world->getRecord(x / 8, y / 8);
    if (record)
        region->m_records[(x / 8) % 8][(y / 8) % 8] = *record;
    Zone *zone = m_world->zone(x, y);
    if (tile->m_sprite && (!tile->m_needsRebuild || !zone))
        return;
    std::stringstream key;
    if(m_world->m_livingGeography) key<<"novaSurvey2_"<<m_world->m_generationSeed<<"_";
    else key<<"wollay1tile";
    key<<x<<"_"<<y;
    BytesIO data;
    bool found=false;
    // A living zone that is loaded now is surveyed from its live columns, never from the cache:
    // a cached tile can predate the zone's current ground (an older build's town or road
    // layout, a survey from before its neighbours existed), and a cached tile is not rebuilt
    // again unless the zone is regenerated.
    const bool liveZone = m_world->m_livingGeography && zone;
    // 2.2.16 (freezes): the chart file is read without the world's zones (the caller holds them once;
    // the mesher and the frame's block edits waited behind a read on the slow drive). The zone is
    // looked up again after.
    auto readUnlocked = [&](const std::string &name) {
        m_world->leaveZones();
        const bool ok = m_database.readOptional(name, data, found) && found;
        m_world->enterZones();
        zone = m_world->zone(x, y);
        return ok;
    };
    bool cached = !tile->m_sprite && !liveZone && readUnlocked(key.str());
    if (!cached && !tile->m_sprite && !zone) {
        // Keep previously explored Alpha terrain visible in the distance. On the next
        // visit rebuild it from actual new voxels, retaining the existing discovery flags.
        std::stringstream legacy;
        legacy << (m_world->m_livingGeography?"wollay1tile":"tile") << x << "_" << y;
        cached = readUnlocked(legacy.str());
        if (cached) tile->m_needsRebuild = true;
    }
    if(cached) {
        chart_cache::Sheet saved;
        if(chart_cache::sheet(data,m_formatVersion,saved)) {
            Sprite *sprite=cachedSprite(m_device,saved.shape);
            EnterCriticalSection(&m_zoneLock);
            tile->m_baseZ=saved.datum;
            tile->m_markers.swap(saved.marks);
            if(sprite) {
                tile->m_flags |= (1 << ZoneTileBuilt);
                tile->m_sprite=sprite;tile->m_appearanceTime=250;
            } else {tile->m_needsRebuild=true;tile->m_cacheUnavailable=true;}
            const bool ready=!tile->m_needsRebuild;
            LeaveCriticalSection(&m_zoneLock);
            if(ready)return;
        } else {
            // The personal visibility flags live separately. A damaged terrain cache can be rebuilt in place.
            EnterCriticalSection(&m_zoneLock);
            tile->m_needsRebuild=true;tile->m_cacheUnavailable=true;
            LeaveCriticalSection(&m_zoneLock);
        }
    }
    if(!zone) {
        if(!cached) {
            EnterCriticalSection(&m_zoneLock);
            tile->m_cacheUnavailable=true;
            LeaveCriticalSection(&m_zoneLock);
        }
        return;
    }

    Sprite *sprite = new Sprite(m_device, false);
    // A living tile's new height and markers go in with its new model (below): the old model,
    // still drawn while this one is built, must keep its own datum or it jumps up or down and
    // opens a gap against its neighbours.
    const bool living=m_world->m_livingGeography;
    int livingDatum=0;
    std::list<plasma::Vector<3,int>> livingMarkers;
    if(living) {
        // Cleared before the survey: a rebuild asked for while it runs (a neighbour generated,
        // so this tile's border walls must reach its ground) is kept for the next pass.
        EnterCriticalSection(&m_zoneLock);
        tile->m_needsRebuild=false;
        LeaveCriticalSection(&m_zoneLock);
        surveyZone(*m_world,*zone,*sprite,livingDatum,livingMarkers);
    } else {
    int minimum = zone->m_fields[0].m_groundZ;
    int maximum = zone->m_fields[0].m_groundZ;
    for (int i = 0; i < 256; i++) {
        for (int j = 0; j < 256; j++) {
            Field &field = zone->m_fields[i + j * 256];
            if (field.m_groundZ - 1 < minimum)
                minimum = field.m_groundZ - 1;
            if (field.m_baseZ + field.m_size > maximum)
                maximum = field.m_baseZ + field.m_size;
        }
    }
    if (minimum < 0)
        minimum = 0;
    if (maximum < 0)
        maximum = 0;
    int height = (maximum - minimum) / 8 + 1;
    tile->m_baseZ = minimum / 8;
    tile->m_needsRebuild = false;
    sprite->resize(32, 32, height);
    EnterCriticalSection(&m_zoneLock);
    tile->m_markers.clear();
    LeaveCriticalSection(&m_zoneLock);

    // The code accumulates four quadrant colours but does not consume them.
    plasma::Vector<3, float> quadrantColors[2][2];
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 2; j++)
            quadrantColors[i][j] = plasma::Vector<3, float>(0, 0, 0);
    for (int i = 0; i < 32; i++) {
        for (int j = 0; j < 32; j++) {
            plasma::Vector<3, float> color(0, 0, 0);
            float surfaceZ = 0;
            int lowest = MinimumGroundSearchSentinel;
            for (int dx = 0; dx < 8; dx++) {
                for (int dy = 0; dy < 8; dy++) {
                    Field &field = zone->m_fields[i * 8 + dx + (j * 8 + dy) * 256];
                    if (field.m_groundZ < lowest)
                        lowest = field.m_groundZ;
                    if (field.m_baseZ + field.m_size <= 0) {
                        int type = waterCube.type & ~BlockFlagMask;
                        // Map water and wet blocks use the fixed blue RGB (80, 100, 255).
                        color += type == BlockWater || type == BlockWet ? plasma::Vector<3, float>(80, 100, 255)
                                                                        : plasma::Vector<3, float>(waterCube.color);
                    } else {
                        int z = field.m_size - 1;
                        for (; z >= 0; z--) {
                            if (field.getBlock(z).type & ~BlockFlagMask) {
                                const Block &block = field.getBlock(z);
                                int type = block.type & ~BlockFlagMask;
                                color += type == BlockWater || type == BlockWet ? plasma::Vector<3, float>(80, 100, 255)
                                                                                : plasma::Vector<3, float>(block.color);
                                break;
                            }
                            if (field.m_baseZ + z == field.m_groundZ - 1) {
                                color +=
                                    m_world->rockColor((zone->m_position[0] * 32 + i) * 8 + dx,
                                                       (zone->m_position[1] * 32 + j) * 8 + dy, field.m_groundZ, zone);
                                break;
                            }
                        }
                        if (z < 0) {
                            color += m_world->rockColor((zone->m_position[0] * 32 + i) * 8 + dx,
                                                        (zone->m_position[1] * 32 + j) * 8 + dy, field.m_groundZ, zone);
                        }
                        surfaceZ += field.m_baseZ + z;
                    }
                }
            }
            int top = -tile->m_baseZ - (int)(surfaceZ * (-1.0f / 64)) / 8;
            color *= 1.0f / 64;
            if (i % RegionBorderMarkerSamplingStride == 0 && j % RegionBorderMarkerSamplingStride == 0) {
                int bx = x*256+i*8, by = y*256+j*8;
                int stride = RegionBorderMarkerSamplingStride*8;
                const int seed = m_world->m_generationSeed;
                auto land = wollay::landAt(seed,bx,by,m_world->m_compactSettlements,m_world->m_livingGeography);
                auto east = wollay::landAt(seed,bx+stride,by,m_world->m_compactSettlements,m_world->m_livingGeography);
                auto north = wollay::landAt(seed,bx,by+stride,m_world->m_compactSettlements,m_world->m_livingGeography);
                if (!wollay::sameCountry(land, east) || !wollay::sameCountry(land, north)) {
                    EnterCriticalSection(&m_zoneLock);
                    int z = zone->m_fields[i * 8 + j * 8 * 256].m_groundZ;
                    if (z < 0)
                        z = 0;
                    plasma::Vector<3, int> marker(x * 256 + i * 8, y * 256 + j * 8, z);
                    tile->m_markers.push_back(marker);
                    LeaveCriticalSection(&m_zoneLock);
                }
            }
            if (top >= 0 && top < height)
                sprite->voxel(i, j, top) = plasma::Vector<3, unsigned char>(color);
            quadrantColors[i / 16][j / 16] += color;
            int bottom = lowest / 8 - tile->m_baseZ - 1;
            if (bottom < 0)
                bottom = 0;
            for (int z = bottom; z < top; z++) {
                plasma::Vector<3, float> sum(0, 0, 0);
                int count = 0;
                for (int dx = 0; dx < 8; dx++) {
                    for (int dy = 0; dy < 8; dy++) {
                        for (int dz = 0; dz < 8; dz++) {
                            const Block &block = m_world->getBlock(x * 256 + i * 8 + dx, y * 256 + j * 8 + dy,
                                                                   (tile->m_baseZ + z) * 8 + dz, 0);
                            int type = block.type & ~BlockFlagMask;
                            if (type) {
                                count++;
                                if (type == BlockSolid)
                                    sum += m_world->rockColor(zone->m_position[0] * 256 + i * 8 + dx,
                                                              zone->m_position[1] * 256 + j * 8 + dy,
                                                              (tile->m_baseZ + z) * 8 + dz, zone);
                                else
                                    sum += type == BlockWater || type == BlockWet
                                               ? plasma::Vector<3, float>(80, 100, 255)
                                               : plasma::Vector<3, float>(block.color);
                            }
                        }
                    }
                }
                if (count)
                    sprite->voxel(i, j, z) = plasma::Vector<3, unsigned char>((1.0f / count) * sum);
            }
        }
    }
    }
    // 2.2.16 (freezes): the columns are read; the mesh is built on the CPU without the world's zones
    // (the caller holds them once) and without the device: the game thread uploads it (Sprite::ready).
    // Before, the map thread held the zones and then the device lock for the whole build and upload,
    // and Present, the mesher and the frame waited behind it (2.2.15 pass: 13.7 s).
    m_world->leaveZones();
    sprite->prepareMesh();
    m_world->enterZones();
    BytesIO output;
    output.write(&m_formatVersion, sizeof(m_formatVersion));
    output.write(living ? &livingDatum : &tile->m_baseZ, sizeof(tile->m_baseZ));
    plasma::Vector<3, int> size = sprite->m_size;
    output.write(&size, sizeof(size));
    if (size[0] > 0 && size[1] > 0 && size[2] > 0) {
        std::vector<char> voxels;
        voxels.resize(size[0] * size[1] * size[2] * 3);
        memcpy(&voxels[0], sprite->m_voxels, voxels.size());
        std::vector<char> compressed;
        compress(voxels, compressed);
        int compressedSize = (int)compressed.size();
        output.write(&compressedSize, sizeof(compressedSize));
        output.write(&compressed[0], compressedSize);
    }
    std::list<plasma::Vector<3, int>> &markerList = living ? livingMarkers : tile->m_markers;
    int markerCount = (int)markerList.size();
    output.write(&markerCount, sizeof(markerCount));
    for (std::list<plasma::Vector<3, int>>::iterator it = markerList.begin(); it != markerList.end(); it++)
        output.write(&*it, sizeof(*it));
    {
        std::lock_guard<std::mutex> hold(deferredSurveyMutex);
        deferredSurveys[this].emplace_back(key.str(), std::move(output));
    }
    EnterCriticalSection(&m_zoneLock);
    if (living) {
        tile->m_baseZ = livingDatum;
        tile->m_markers.swap(livingMarkers);
    }
    tile->m_cacheUnavailable=false;
    forgetShape(tile);
    if (tile->m_sprite)
        delete tile->m_sprite;
    else
        tile->m_appearanceTime = 250;
    tile->m_flags |= (1 << ZoneTileBuilt);
    tile->m_sprite = sprite;
    LeaveCriticalSection(&m_zoneLock);

}

// Writes the landscape tile (x, y) to the database under "land<x>_<y>": the format version, the
// origin, m_discovered, the model's size, its voxels deflated (when not empty) and the tile's
// info.
void WorldMap::saveLandscape(int x, int y)
{
    if (m_database.isOpen()) writeLandscape(x,y);
}

bool WorldMap::writeLandscape(int x,int y)
{
    LandscapeTile *tile = m_landscape[x][y];
    if (!tile || !tile->m_discovered) return true;
    std::stringstream key;
    key << "land" << x << "_" << y;
    BytesIO data;
    data.write(&m_formatVersion, sizeof(m_formatVersion));
    data.write(&tile->m_origin, sizeof(tile->m_origin));
    data.write(&tile->m_discovered, sizeof(tile->m_discovered));
    plasma::Vector<3,int> size(0,0,0);
    if (tile->m_sprite) size=tile->m_sprite->m_size;
    data.write(&size, sizeof(size));
    if (size[0] > 0 && size[1] > 0 && size[2] > 0) {
        std::vector<char> voxels(size[0] * size[1] * size[2] * 3);
        memcpy(&voxels[0], tile->m_sprite->m_voxels, voxels.size());
        std::vector<char> compressed;
        compress(voxels, compressed);
        int compressedSize = (int)compressed.size();
        data.write(&compressedSize, sizeof(compressedSize));
        data.write(&compressed[0], compressedSize);
    }
    data.write(&tile->m_info, sizeof(tile->m_info));
    return personalMap().write(m_database,key.str(),data);
}

// Writes the region (x, y) to the database under "reg<x>_<y>": the format version, then per zone
// tile its flags and cell, then the 8 x 8 records.
void WorldMap::saveRegion(int x, int y)
{
    if (!m_database.isOpen() || personalMap().prefix.empty()) return;
    if (!writeRegion(x,y,true)) {
        EnterCriticalSection(&m_zoneLock);
        personalMap().changedRegions.emplace(x,y);
        LeaveCriticalSection(&m_zoneLock);
    }
}

bool WorldMap::writeRegion(int x,int y,bool checkpointCount)
{
    auto &chart=personalMap();
    EnterCriticalSection(&m_zoneLock);
    auto *region=m_regions[x][y];
    if (!region) {
        LeaveCriticalSection(&m_zoneLock);
        return true;
    }
    bool explored=false;
    for (const auto &row:region->m_tiles) {
        for (const auto &tile:row) if (tile.m_flags&((1<<ZoneTileDiscovered)|(1<<ZoneTileVisited))) { explored=true;break; }
        if (explored) break;
    }
    if (!explored) {
        LeaveCriticalSection(&m_zoneLock);
        return true;
    }
    std::stringstream key;
    key << "reg" << x << "_" << y;
    BytesIO data;
    data.write(&m_formatVersion, sizeof(m_formatVersion));
    for (int i = 0; i < 64; i++) {
        for (int j = 0; j < 64; j++) {
            ZoneTile &tile = m_regions[x][y]->m_tiles[i][j];
            data.write(&tile.m_flags, sizeof(tile.m_flags));
            data.write(&tile.m_cell.kind, sizeof(tile.m_cell.kind));
            data.write(&tile.m_cell.style, sizeof(tile.m_cell.style));
            data.write(&tile.m_cell.unused02, sizeof(tile.m_cell.unused02));
            data.write(&tile.m_cell.unused03, sizeof(tile.m_cell.unused03));
            data.write(&tile.m_cell.seed, sizeof(tile.m_cell.seed));
            data.write(&tile.m_cell.level, sizeof(tile.m_cell.level));
            data.write(&tile.m_cell.rarity, sizeof(tile.m_cell.rarity));
        }
    }
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Region::Record &record = m_regions[x][y]->m_records[i][j];
            data.write(&record.kind, sizeof(record.kind));
            data.write(&record.style, sizeof(record.style));
            data.write(&record.seed, sizeof(record.seed));
            data.write(&record.level, sizeof(record.level));
            data.write(&record.rarity, sizeof(record.rarity));
            data.write(&record.height, sizeof(record.height));
            data.write(&record.center, sizeof(record.center));
            data.write(&record.radius, sizeof(record.radius));
        }
    }
    BytesIO count;
    count.write(&m_discovered,sizeof(m_discovered));
    LeaveCriticalSection(&m_zoneLock);
    if (!checkpointCount) return chart.write(m_database,key.str(),data);
    return m_database.writePair(chart.prefix+key.str(),data,chart.prefix+"discovered",count);
}

}

// ---- 2.2.9 guild expedition sites (QuestScenarios.inl reveals them through a RevealSite passage) ----
namespace cube {
namespace {
long long siteKey(int x,int y){return (static_cast<long long>(x/64)<<32)|unsigned(y/64);}
}
static bool knownGuildSite(WorldMap &map,int x,int y,bool beforeWrite)
{
    {
        std::lock_guard<std::mutex> hold(guildSitesMutex);
        auto &sites=guildSites[&map];
        if(sites.loaded)return sites.at.count(siteKey(x,y))!=0;
    }
    if(!beforeWrite && !chartReadAllowed())return false; // the map thread reads it (loadChartSheets)
    // First use on this map: read the saved list outside the lock (personalMap takes the chart lock).
    BytesIO data;
    std::set<long long> saved;
    if(map.personalMap().read(map.m_database,"guild-sites",data) && data.size()%8==0)
        for(int i=0;i+8<=data.size();i+=8){long long k;std::memcpy(&k,data.data()+i,8);saved.insert(k);}
    std::lock_guard<std::mutex> hold(guildSitesMutex);
    auto &sites=guildSites[&map];
    sites.loaded=true;sites.at.insert(saved.begin(),saved.end());
    return sites.at.count(siteKey(x,y))!=0;
}
bool WorldMap::siteRevealed(int x,int y)
{
    return knownGuildSite(*this,x,y,false);
}
void WorldMap::revealSite(int x,int y)
{
    // A first pin can arrive before the map worker reads the saved pins. Merge them before saving.
    if(x<0 || y<0 || knownGuildSite(*this,x,y,true))return;
    BytesIO data;
    {
        std::lock_guard<std::mutex> hold(guildSitesMutex);
        auto &sites=guildSites[this];
        sites.at.insert(siteKey(x,y));
        for(long long k:sites.at)data.write(&k,sizeof(k));
    }
    personalMap().writeLater(m_database,"guild-sites",data); // 2.2.17: off the frame
    // The site's zone is known on the chart from now on (not visited: its terrain still waits).
    discover(x/BlocksPerZone,y/BlocksPerZone,false);
}
// A revealed site whose dungeon has no mission sign yet (its region not yet populated), and every
// revealed site on the minimap: a turning mission sign at the site.
void WorldMap::drawGuildSites(const plasma::Vector<3, Fixed> &center,float zoom,int radius,bool full,const plasma::Matrix<float> &signProjection)
{
    std::vector<long long> keys;
    siteRevealed(-1,-1); // reads the saved list on first use
    {
        std::lock_guard<std::mutex> hold(guildSitesMutex);
        auto it=guildSites.find(this);
        if(it==guildSites.end())return;
        keys.assign(it->second.at.begin(),it->second.at.end());
    }
    Sprite *sign=m_world->m_spriteManager.sprite(SpriteMission);
    if(!sign || keys.empty())return;
    // Patch 715: on the living minimap, the ground it draws (render's square footprint), not its wider reach.
    const float reach=s_miniReach>0.f?s_miniReach*0.8862269f:float((radius<1?1:radius)*256+128);
    for(long long k:keys) {
        const int x=int(k>>32)*64+32,y=int(unsigned(k))*64+32;
        Region::Record *record=m_world->getRecord(x/2048,y/2048);
        if(!record || std::abs(int(record->center[0])-x)>64 || std::abs(int(record->center[1])-y)>64)continue;
        if(record->mission.kind==MissionDungeon && record->mission.progress==MissionCompleted)continue;
        if(full && record->mission.kind==MissionDungeon)continue; // the full map's own sign shows it
        if(!full && (std::fabs(float(record->center[0]-center[0]))>reach || std::fabs(float(record->center[1]-center[1]))>reach))continue;
        if(!firstMission(int(record->center[0]),int(record->center[1])))continue;
        plasma::Matrix<float> model;
        model.identity();
        model.translate((float)(record->center[0]-center[0]),(float)(record->center[1]-center[1]),
                        (float)(Fixed(record->height)-center[2]+100));
        model.rotateZ(m_clock*0.02f);
        const float scale=(std::clamp)(9.0f/zoom,0.6f,60.0f)*MissionSignScale;
        plasma::Matrix<float> shadow=model;
        shadow.scale(scale*1.25f,scale*1.25f,scale*1.25f);
        shadow.translate(-sign->sizeX()*0.5f,-sign->sizeY()*0.5f,-sign->sizeZ()*0.1f);
        m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
        m_shader->setMatrices(shadow,m_view,signProjection);
        m_shader->setMaterialColor(plasma::Vector<4,float>(0.0f,0.0f,0.0f,1.0f));
        sign->draw();
        m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
        model.scale(scale,scale,scale);
        model.translate(-sign->sizeX()*0.5f,-sign->sizeY()*0.5f,0.0f);
        m_shader->setMatrices(model,m_view,signProjection);
        m_shader->setMaterialColor(plasma::Vector<4,float>(1.0f,1.0f,1.0f,1.0f));
        sign->draw();
    }
}
}
// ---- 2.2.15 places townsfolk told of (TownRumorsView.inl reveals them from a RumorTold passage) ----
namespace cube {
static bool knownSurveyPoint(WorldMap &map,int x,int y,bool beforeWrite)
{
    {
        std::lock_guard<std::mutex> hold(guildSitesMutex);
        auto &sites=rumorSites[&map];
        if(sites.loaded) {
            for(const auto &s:sites.at)if(std::abs(s[0]-x)<=32 && std::abs(s[1]-y)<=32)return true;
            return false;
        }
    }
    if(!beforeWrite && !chartReadAllowed())return false; // the map thread reads it (loadChartSheets)
    // First use on this map: read the saved list outside the lock (personalMap takes the chart lock).
    BytesIO data;
    std::vector<plasma::Vector<4, int>> saved;
    if(map.personalMap().read(map.m_database,"rumors",data) && data.size()%16==0)
        for(int i=0;i+16<=data.size();i+=16){int v[4];std::memcpy(v,data.data()+i,16);saved.push_back({v[0],v[1],v[2],v[3]});}
    std::lock_guard<std::mutex> hold(guildSitesMutex);
    auto &sites=rumorSites[&map];
    if(!sites.loaded){sites.loaded=true;sites.at=saved;}
    for(const auto &s:sites.at)if(std::abs(s[0]-x)<=32 && std::abs(s[1]-y)<=32)return true;
    return false;
}
bool WorldMap::rumorKnown(int x,int y)
{
    return knownSurveyPoint(*this,x,y,false);
}
void WorldMap::revealRumor(int x,int y,int z,int kind)
{
    // A first pin can arrive before the map worker reads the saved pins. Merge them before saving.
    if(x<0 || y<0 || knownSurveyPoint(*this,x,y,true))return;
    BytesIO data;
    {
        std::lock_guard<std::mutex> hold(guildSitesMutex);
        auto &sites=rumorSites[this];
        if(sites.at.size()>=4096)sites.at.erase(sites.at.begin());
        sites.at.push_back({x,y,z,kind});
        for(const auto &s:sites.at){const int v[4]={s[0],s[1],s[2],s[3]};data.write(v,16);}
    }
    personalMap().writeLater(m_database,"rumors",data); // 2.2.17: off the frame
    discover(x/BlocksPerZone,y/BlocksPerZone,false);
}
// A turning sign at each told place: the city sign for a port, the mission sign tinted by kind for
// the rest (camp ember red, fall water blue, island pale gold). On the minimap only within its reach.
void WorldMap::drawRumorSites(const plasma::Vector<3, Fixed> &center,float zoom,int radius,bool full,const plasma::Matrix<float> &signProjection)
{
    rumorKnown(-100000,-100000); // reads the saved list on first use
    std::vector<plasma::Vector<4, int>> sites;
    {
        std::lock_guard<std::mutex> hold(guildSitesMutex);
        auto it=rumorSites.find(this);
        if(it!=rumorSites.end())sites=it->second.at;
    }
    // Nearby waymarks use the ordinary mission sign. Panning into fog
    // never reveals a place across the world. Saved chart hints are left
    // alone so opening a different world cannot import a landmark.
    if(m_world->m_vigil && m_world->m_localPlayer) {
        const auto &pos=m_world->m_localPlayer->m_entityData.position;
        if(m_world->m_wick && wick::placed()) {
            const auto &orchard=wick::sites[0];
            const float dx=float(Fixed(orchard.x())-pos[0]),dy=float(Fixed(orchard.y())-pos[1]);
            if(dx*dx+dy*dy<4096.f*4096.f)sites.push_back({orchard.x(),orchard.y(),orchard.z,4});
        }
        for(int i=0;i<vigil::Count;++i) {
            const auto &s=vigil::sites[i];
            const float x=float(Fixed(s.x())-pos[0]),y=float(Fixed(s.y())-pos[1]);
            if(x*x+y*y>4096.f*4096.f || vigil::district(s.x()/256,s.y()/256)!=i)continue;
            sites.push_back({s.x(),s.y(),s.z,i==1?3:4});
        }
    }
    const float reach=s_miniReach>0.f?s_miniReach*0.8862269f:zoom<0.35f?2600.f:float((radius<1?1:radius)*256+128); // patch 715: as drawGuildSites
    for(const auto &s:sites) {
        const float dx=float(Fixed(s[0])-center[0]),dy=float(Fixed(s[1])-center[1]);
        if(!full && (std::fabs(dx)>reach || std::fabs(dy)>reach))continue;
        Sprite *sign=m_world->m_spriteManager.sprite(s[3]==3?SpriteCity:SpriteMission);
        if(!sign)continue;
        if(s[3]!=3 && !firstMission(s[0],s[1]))continue;
        float ground=float(s[2]);
        if(s[2]<=0) {
            const Region::Record *record=m_world->getRecord(s[0]/2048,s[1]/2048);
            ground=record?float(record->height):float(center[2]);
        }
        plasma::Vector<4,float> tint(1.f,1.f,1.f,1.f);
        if(s[3]==1)tint={1.f,.52f,.40f,1.f};
        else if(s[3]==2)tint={.58f,.84f,1.f,1.f};
        else if(s[3]==4)tint={1.f,.94f,.66f,1.f};
        else if(s[3]==guild::AtlasTowerMark)tint={.41f,.83f,.84f,1.f};
        plasma::Matrix<float> model;
        model.identity();
        model.translate(dx,dy,ground-float(center[2])+(s[3]==guild::AtlasTowerMark?134.f:100.f));
        if(s[3]!=3)model.rotateZ(m_clock*0.02f);
        const float scale=(std::clamp)(9.0f/zoom,0.6f,60.0f)*(s[3]!=3?MissionSignScale:1.f);
        plasma::Matrix<float> shadow=model;
        shadow.scale(scale*1.25f,scale*1.25f,scale*1.25f);
        shadow.translate(-sign->sizeX()*0.5f,-sign->sizeY()*0.5f,-sign->sizeZ()*0.1f);
        m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
        m_shader->setMatrices(shadow,m_view,signProjection);
        m_shader->setMaterialColor(plasma::Vector<4,float>(0.0f,0.0f,0.0f,1.0f));
        sign->draw();
        m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
        model.scale(scale,scale,scale);
        model.translate(-sign->sizeX()*0.5f,-sign->sizeY()*0.5f,0.0f);
        m_shader->setMatrices(model,m_view,signProjection);
        m_shader->setMaterialColor(tint);
        sign->draw();
    }
    m_shader->setMaterialColor(plasma::Vector<4,float>(1.0f,1.0f,1.0f,1.0f));
}
}
// ---- Patch 723: the traveler's own pins (MapPins.h) ----
namespace cube {
// Reads the saved pins on first use: on the map thread, or from the frame just before a pin is written.
static bool pinsLoaded(WorldMap &map,bool beforeWrite)
{
    {
        std::lock_guard<std::mutex> hold(guildSitesMutex);
        if(pinSites[&map].loaded)return true;
    }
    if(!beforeWrite && !chartReadAllowed())return false;
    BytesIO data;
    std::vector<plasma::Vector<4, int>> saved;
    if(map.personalMap().read(map.m_database,"pins",data) && data.size()%16==0)
        for(int i=0;i+16<=data.size();i+=16){int v[4];std::memcpy(v,data.data()+i,16);saved.push_back({v[0],v[1],v[2],v[3]});}
    std::lock_guard<std::mutex> hold(guildSitesMutex);
    auto &sites=pinSites[&map];
    if(!sites.loaded){sites.loaded=true;sites.at=saved;}
    return true;
}
std::vector<plasma::Vector<4, int>> WorldMap::pins()
{
    if(!pinsLoaded(*this,false))return {};
    std::lock_guard<std::mutex> hold(guildSitesMutex);
    return pinSites[this].at;
}
void WorldMap::addPin(int x,int y,int z,int kind)
{
    if(x<0 || y<0 || !pinsLoaded(*this,true))return;
    BytesIO data;
    {
        std::lock_guard<std::mutex> hold(guildSitesMutex);
        auto &sites=pinSites[this];
        if(sites.at.size()>=512)sites.at.erase(sites.at.begin());
        sites.at.push_back({x,y,z,kind});
        for(const auto &s:sites.at){const int v[4]={s[0],s[1],s[2],s[3]};data.write(v,16);}
    }
    personalMap().writeLater(m_database,"pins",data);
}
bool WorldMap::removePin(int x,int y,int reach)
{
    if(!pinsLoaded(*this,true))return false;
    BytesIO data;
    {
        std::lock_guard<std::mutex> hold(guildSitesMutex);
        auto &at=pinSites[this].at;
        long long best=(long long)reach*reach+1;
        int which=-1;
        for(int i=0;i<int(at.size());++i) {
            const long long dx=at[i][0]-x,dy=at[i][1]-y,d=dx*dx+dy*dy;
            if(d<best){best=d;which=i;}
        }
        if(which<0)return false;
        at.erase(at.begin()+which);
        for(const auto &s:at){const int v[4]={s[0],s[1],s[2],s[3]};data.write(v,16);}
    }
    personalMap().writeLater(m_database,"pins",data);
    return true;
}
// A turning sign in the pin's colour at each pinned place. On the minimap only within its reach.
void WorldMap::drawPins(const plasma::Vector<3, Fixed> &center,float zoom,int radius,bool full,const plasma::Matrix<float> &signProjection)
{
    const auto sites=pins();
    if(sites.empty())return;
    Sprite *sign=m_world->m_spriteManager.sprite(SpriteMission);
    if(!sign)return;
    const float reach=s_miniReach>0.f?s_miniReach*0.8862269f:zoom<0.35f?2600.f:float((radius<1?1:radius)*256+128);
    for(const auto &s:sites) {
        const float dx=float(Fixed(s[0])-center[0]),dy=float(Fixed(s[1])-center[1]);
        if(!full && (std::fabs(dx)>reach || std::fabs(dy)>reach))continue;
        const auto &kind=map_pins::kinds[(std::clamp)(s[3],0,map_pins::KindCount-1)];
        plasma::Matrix<float> model;
        model.identity();
        model.translate(dx,dy,float(s[2])-float(center[2])+100.f);
        model.rotateZ(m_clock*0.02f);   // turning, as every sign of this map does (a still one is seen edge on)
        const float scale=(std::clamp)(9.0f/zoom,0.6f,60.0f)*MissionSignScale*.9f;
        plasma::Matrix<float> shadow=model;
        shadow.scale(scale*1.25f,scale*1.25f,scale*1.25f);
        shadow.translate(-sign->sizeX()*0.5f,-sign->sizeY()*0.5f,-sign->sizeZ()*0.1f);
        m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
        m_shader->setMatrices(shadow,m_view,signProjection);
        m_shader->setMaterialColor(plasma::Vector<4,float>(0.0f,0.0f,0.0f,1.0f));
        sign->draw();
        m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
        model.scale(scale,scale,scale);
        model.translate(-sign->sizeX()*0.5f,-sign->sizeY()*0.5f,0.0f);
        m_shader->setMatrices(model,m_view,signProjection);
        m_shader->setMaterialColor(plasma::Vector<4,float>(kind.r,kind.g,kind.b,1.f));
        sign->draw();
    }
    m_shader->setMaterialColor(plasma::Vector<4,float>(1.0f,1.0f,1.0f,1.0f));
}
}
// ---- 2.2.11 guild journal markers (GuildMenuView.inl sets them from the host's journal) ----
namespace cube {
namespace {
std::mutex guildMarkersMutex;
std::map<WorldMap *, std::vector<plasma::Vector<4, int>>> guildMarkers;
}
void WorldMap::setGuildMarkers(const std::vector<plasma::Vector<4, int>> &markers)
{
    std::lock_guard<std::mutex> hold(guildMarkersMutex);
    guildMarkers[this] = markers;
}
// Each held job's sign at its real site, gold while the work is under way and green once it is ready to
// hand in (at the hall's door).
// Patch 715 (the player: "quest icons appear on the mini map even if they're no where near where we are on the
// minimap. Fix that."): 2.2.11 pinned a site beyond the minimap's reach to its rim, in its true direction and a
// little smaller, so a job a region away always showed on it. Now a job's sign is on the minimap only while its
// site lies on the ground the minimap draws (render's square footprint); the full map shows every sign as before.
void WorldMap::drawGuildMarkers(const plasma::Vector<3, Fixed> &center,float zoom,int radius,bool full,const plasma::Matrix<float> &signProjection)
{
    std::vector<plasma::Vector<4, int>> markers;
    {
        std::lock_guard<std::mutex> hold(guildMarkersMutex);
        auto it = guildMarkers.find(this);
        if (it == guildMarkers.end() || it->second.empty()) return;
        markers = it->second;
    }
    Sprite *sign = m_world->m_spriteManager.sprite(SpriteMission);
    if (!sign) return;
    const float reach = s_miniReach > 0.f ? s_miniReach * 0.8862269f : zoom < 0.35f ? 2600.f : float((radius < 1 ? 1 : radius) * 256 + 128);
    for (const auto &m : markers) {
        const float dx = float(Fixed(m[0]) - center[0]), dy = float(Fixed(m[1]) - center[1]);
        const float shrink = 1.f;
        if (!full && (std::fabs(dx) > reach || std::fabs(dy) > reach)) continue;
        if(!firstMission(m[0],m[1]))continue;
        float ground = float(m[2]);
        if (m[2] < -30000) {
            const Region::Record *record = m_world->getRecord(m[0] / 2048, m[1] / 2048);
            ground = record ? float(record->height) : float(center[2]);
        }
        plasma::Matrix<float> model;
        model.identity();
        model.translate(dx, dy, ground - float(center[2]) + 100.f);
        model.rotateZ(m_clock * 0.02f);
        const float scale = (std::clamp)(9.0f / zoom, 0.6f, 60.0f) * shrink * MissionSignScale;
        plasma::Matrix<float> shadow = model;
        shadow.scale(scale * 1.25f, scale * 1.25f, scale * 1.25f);
        shadow.translate(-sign->sizeX() * 0.5f, -sign->sizeY() * 0.5f, -sign->sizeZ() * 0.1f);
        m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        m_shader->setMatrices(shadow, m_view, signProjection);
        m_shader->setMaterialColor(plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f));
        sign->draw();
        m_shader->getDevice()->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
        model.scale(scale, scale, scale);
        model.translate(-sign->sizeX() * 0.5f, -sign->sizeY() * 0.5f, 0.0f);
        m_shader->setMatrices(model, m_view, signProjection);
        m_shader->setMaterialColor(m[3] == 1 ? plasma::Vector<4, float>(0.55f, 1.0f, 0.60f, 1.0f)
                                             : plasma::Vector<4, float>(1.0f, 0.82f, 0.36f, 1.0f));
        sign->draw();
    }
    m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
}
}
