#pragma once
// Opt-in performance measurement for Nova (2.2.5). Nothing here runs unless the environment asks:
//   NOVA_FRAME_STATS=<path>  once a second appends one TSV row to <path>: frame-time statistics, the
//                            mean of each field_timing phase, draw calls, point lights, zone streaming
//                            and the mean/max/call count of every named scope below. Frames over 50 ms
//                            also go to <path>.hitches.tsv (phase split and the eight largest scopes),
//                            every generated zone to <path>.zones.tsv.
//   NOVA_DISABLE=a,b,c       per-feature kill switches (the killable names in NOVA_PERF_SCOPES; "all"
//                            turns off every killable feature). Read once at start.
// With neither set, a scope is one predictable branch on a global bool and a switch is one array read.
// No allocation happens per frame; text is formatted only in the once-a-second write (and per hitch
// frame / per generated zone).
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <algorithm>
#include <iterator>

// X(identifier, column name, killable by NOVA_DISABLE)
#define NOVA_PERF_SCOPES(X) \
    /* client render (GameControllerRender.cpp render()) */ \
    X(ChunkScan,"chunk_scan",0)             /* Alpha: per-chunk mesh publish + plant lamp/sound scan */ \
    X(ChunkPublish,"chunk_publish",0)       /* Alpha: main-thread swap of finished chunk meshes (zone arrival) */ \
    X(SkyGrade,"sky_grade",0)               /* Nova+Alpha: sky/fog/depth light prelude */ \
    X(RegionLight,"region_light",1)         /* Nova: region_light::survey + gradeSky */ \
    X(MapUpdate,"map_update",0)             /* Nova: wollay::updateMap each frame */ \
    X(SkyDraw,"sky_draw",0)                 /* Alpha+Nova: stars, sun, omen sky */ \
    X(CavernLights,"cavern_lights",1)       /* Nova: mine/depth-town/arena lamps */ \
    X(CreatureLights,"creature_lights",0)   /* Alpha+Nova: creature torches/glows */ \
    X(ObjectLights,"object_lights",0)       /* Alpha+Nova: zone object lamps (flicker, shimmer, cave sites) */ \
    X(Motes,"motes",1)                      /* Nova: region_light::spawnMotes */ \
    X(FloraLights,"flora_lights",1)         /* Nova: region_light::addLights */ \
    X(MeteorSky,"meteor_sky",1)             /* Nova: meteor_sky::spawn */ \
    X(LightAssign,"light_assign",0)         /* Alpha: sort + 16-per-chunk light assignment */ \
    X(LampGlow,"lamp_glow",1)               /* Nova 2.2.11: night lamp shaping + shader glow (LampGlow.h) */ \
    X(Clouds,"clouds",0)                    /* Alpha+Nova: cloud banks */ \
    X(FarTerrain,"far_terrain",1)           /* Nova: country_horizon::draw (incl. tile build slice) */ \
    X(LegendSky,"legend_sky",1)             /* Nova: drawWhales, drawWindglass, drawStarVault */ \
    X(FloorSky,"floor_sky",1)               /* Nova 2.2.12: a themed floor's own sky, light, cut and weather (FloorSky.inl) */ \
    X(TerrainDraw,"terrain_draw",0)         /* Alpha: chunk meshes + near plants */ \
    X(PlantDraw,"plant_draw",0)             /* Alpha: renderPlant (inside terrain_draw) */ \
    X(PlantTint,"plant_tint",1)             /* Nova: region_light::plantColor (inside plant_draw) */ \
    X(GroundObjects,"ground_objects",0)     /* Alpha: ground items + zone objects */ \
    X(CreatureDraw,"creature_draw",0)       /* Alpha: whole creature loop */ \
    X(RainVeil,"rain_veil",1)               /* Nova: rain creature cull (switch off = no cull) */ \
    X(TravelWear,"travel_wear",1)           /* Nova: travel::wear + legends::drawDetails per creature */ \
    X(ParticleDraw,"particle_draw",0)       /* Alpha: particles */ \
    X(ProjectileDraw,"projectile_draw",0)   /* Alpha: projectiles */ \
    X(Shadows,"shadows",0)                  /* Alpha: blob shadows / cloud spots */ \
    X(WeaponTrails,"weapon_trails",0)       /* Alpha */ \
    X(WaterDraw,"water_draw",0)             /* Alpha: water faces */ \
    X(DeferredDraw,"deferred_draw",0)       /* Alpha: faded plants/objects + stealth */ \
    X(Bloom,"bloom",1)                      /* Nova 2.2.9: bloom, light shafts and grade (NovaBloom.inl) */ \
    X(ShadowMaps,"shadow_maps",1)           /* Nova 2.2.16: sun/moon map and fire cube depth passes (NovaShadows.inl) */ \
    X(NovaFx,"nova_fx",1)                   /* Nova 2.2.16: particle effects by the Particle effects option (NovaFx.inl) */ \
    X(UiDress,"ui_dress",1)                 /* Nova: ui_dress::behind + over */ \
    X(UiEngine,"ui_engine",0)               /* Alpha: m_engine->drawWindow */ \
    X(FishingHud,"fishing_hud",1)           /* Nova: drawFishingGauge */ \
    X(LuaHud,"lua_hud",1)                   /* Nova: nova::hud (Lua HUD) */ \
    /* client update (GameController.cpp update()) */ \
    X(WorldUpdate,"world_update",0)         /* Alpha: all World::update steps of the frame */ \
    X(Music,"music",1)                      /* Nova: updateRestMusic + updateFieldMusic */ \
    X(SmithTick,"smith_tick",1)             /* Nova: crownshop::resume + smithy::tick */ \
    X(RainDrops,"rain_drops",1)             /* Nova: wollay::wardRaindrops */ \
    X(Atmosphere,"atmosphere",1)            /* Nova: heights/voices/local atmosphere */ \
    X(ParticleBursts,"particle_bursts",0)   /* Alpha: frame particle packets -> particles */ \
    /* coarse spans covering the rest of update() after the simulation (the "gameplay" phase) */ \
    X(UpdPanels,"upd_panels",0)             /* cavern atlas, pending zones, skill screen, previews, crafting */ \
    X(PanelHorizon,"panel_horizon",0)       /* inside upd_panels: WorldMap::surveyHorizon */ \
    X(PanelDiscover,"panel_discover",0)     /* inside upd_panels: discover + seenOnChart */ \
    X(PanelRecord,"panel_record",0)         /* inside upd_panels: mission record + region cells -> zone tiles */ \
    X(PanelLandscape,"panel_landscape",0)   /* inside upd_panels: landscape name (map region lock) */ \
    X(PanelReceived,"panel_received",0)     /* inside upd_panels: scar sheets, received zones/items */ \
    X(UpdReceived,"upd_received",0)         /* received blocks/objects/items/kills/hits, fishing, smith */ \
    X(UpdHud,"upd_hud",0)                   /* bars, place names, hit texts, rain/atmosphere */ \
    X(UpdRemesh,"upd_remesh",0)             /* sounds + dirty chunk remesh requests */ \
    X(UpdTextFx,"upd_text_fx",0)            /* floating texts */ \
    X(UpdParticles,"upd_particles",0)       /* particle ageing and block collision */ \
    X(UpdPrompt,"upd_prompt",0)             /* lights, panels, camera targets, prompts, speech, keys */ \
    X(UpdPicking,"upd_picking",0)           /* cursor picking */ \
    X(UpdLifeBars,"upd_life_bars",0)        /* life bars and names */ \
    X(UpdAbilities,"upd_abilities",0)       /* attacks, skills, sends */ \
    X(UpdCamera,"upd_camera",0)             /* camera probes, matrices, streaming requests */ \
    /* host step (WorldUpdate.cpp World::update) */ \
    X(HostModTick,"host_mod_tick",0)        /* nova::tick (Lua mods) */ \
    X(HostPlayers,"host_players",0)         /* player pass */ \
    X(HostWorldSites,"host_world_sites",0)  /* omen/ecology/sky sites/lava */ \
    X(HostZoneObjects,"host_zone_objects",0)/* hits, zone items/objects */ \
    X(HostSpawns,"host_spawns",0)           /* spawns (zone arrival on host) */ \
    X(HostCreatures,"host_creatures",0)     /* every creature's step */ \
    X(HostProjectiles,"host_projectiles",0) \
    X(HostJournal,"host_journal",0)         /* changed zones, saves, rest */ \
    X(Omen,"omen",1)                        /* Nova: omen board/tick/particles */ \
    X(Ecology,"ecology",1)                  /* Nova: ecology ambient/step (whisper wood), voices watcher, red watch */ \
    X(SkySites,"sky_sites",1)               /* Nova: pendulum/whale song/moveWeather/weatherParticles */ \
    X(ZoneSites,"zone_sites",1)             /* Nova: alder bath, pilgrims, scar shutters/work, depths retry, hill tick */ \
    X(RoadParties,"road_parties",1)         /* Nova: country::stream */ \
    X(PopulateRegion,"populate_region",0)   /* Alpha: region population on arrival */ \
    X(CreatureLua,"creature_lua",1)         /* Nova: nova::fire(Step) per creature */ \
    X(CreatureNova,"creature_nova",0)       /* Nova: legacy/camp/depths/foundry/fieldcraft/companion per creature */ \
    X(CreatureRoute,"creature_route",0)     /* Nova: greet companion, guild::tick, journey::tick per creature */ \
    X(ResidentAttention,"resident_attention",0) /* Nova: gallery_attention reach test */ \
    X(StreetAlarms,"street_alarms",1)       /* Nova: street_watch::respond */ \
    X(CreatureBehavior,"creature_behavior",0) /* Alpha+Nova: AI Update + ecology::wildRoutine */ \
    X(CreatureEarly,"creature_early",0)     /* patch 731: a creature's step up to its thinking (interactions) */ \
    X(CreatureThink,"creature_think",0)     /* patch 731: thinking, alarms, its path */ \
    X(CreatureAct,"creature_act",0)         /* patch 731: ability timers, attacks, skills, healing */ \
    X(CreatureMove,"creature_move",0)       /* patch 731: speed, stealth, pushing apart */ \
    X(CreatureCollide,"creature_collide",0) /* patch 731: the step against blocks, objects and ships */ \
    X(CreatureAfter,"creature_after",0)     /* patch 731: contact flags, water, ground, the rest of the step */ \
    X(Remedies,"remedies",0)                /* Nova: remedies::advance per creature */ \
    X(AnglingTick,"angling_tick",0)         /* Nova: angling::tick */ \
    /* worker threads (times are their own, not main-thread) */ \
    X(ZoneGen,"zone_gen",0)                 /* zone thread: World::generateZone */ \
    X(ZoneCleanup,"zone_cleanup",0)         /* zone thread: once-a-second unload sweep (region box only) */ \
    X(WorldSetup,"world_setup",0)           /* zone thread: world change setup + arrival (holds the world locks) */ \
    X(ChunkMesh,"chunk_mesh",0)             /* chunk thread: updateChunk (mesh build + buffer upload) */ \
    X(ChunkUpload,"chunk_upload",0)         /* chunk thread: Create*Buffer + Lock/memcpy (D3DCREATE_MULTITHREADED device lock) */ \
    X(MapThread,"map_thread",0)             /* map thread: one pass */ \
    X(MapSheets,"map_sheets",0)             /* map thread: chart sheet loads + flush (moved off the main thread) */ \
    X(CavernGrid,"cavern_grid",0)           /* 2.2.14: any thread: a town floor's land grid built (cache miss, CavernLandscape.inl) */

// World::generateZone passes (WorldGeneration.cpp), one column each in <path>.zones.tsv. A mark
// closes the named pass: the time since the previous mark goes to it.
#define NOVA_GEN_PHASES(X) \
    X(GenRegions,"regions")             /* generateRegion for the 3x3 regions */ \
    X(GenPlans,"plans")                 /* records, town/crown/freight plans */ \
    X(GenWildSurface,"wild_surface")    /* living-geography wild-surface survey for cart roads */ \
    X(GenCorners,"corners")             /* column parameters + 257x257 corner heights */ \
    X(GenColumns,"columns")             /* Alpha column loop + Nova relief */ \
    X(GenLandforms,"landforms")         /* obstacle table, town relief, compact terrain, canyon/peak/rock */ \
    X(GenPaths,"paths")                 /* paved paths */ \
    X(GenRivers,"rivers")               /* rivers */ \
    X(GenDungeons,"dungeons")           /* dungeon/palace, reed and plant lumps */ \
    X(GenCamps,"camps_mounds")          /* start statue, camps, mounds */ \
    X(GenSettlements,"settlements")     /* generateCity / ruins, portal ring */ \
    X(GenTrees,"trees")                 /* tree grid, signpost */ \
    X(GenSpawns,"spawns")               /* record and wild creatures */ \
    X(GenDecoration,"decoration")       /* surface decoration: lamps, reeds, plants, materials */ \
    X(GenCompact,"compact_relief")      /* fauna footprint keep, compact terrain/relief */ \
    X(GenTownRoads,"town_roads")        /* atTown, cart roads, city */ \
    X(GenCaves,"caves_sky_arena")       /* wollay::generateCaves, heights::buildSky, generateArena */ \
    X(GenLua,"lua_zone")                /* nova::fire(Zone) */ \
    X(GenFauna,"fauna")                 /* roost/fauna appends */ \
    X(GenCrown,"crown_heights")         /* ward residents, crown roads, angling, heights, legends */ \
    X(GenHillScar,"hill_scar_sky")      /* hill, journey, scar, sky/omen seeds, pilgrim road, diversion */ \
    X(GenEcology,"voices_ecology")      /* voices, ecology, local, angling waters */ \
    X(GenDepths,"pickups_depths")       /* ground pickups, town depths, fieldcraft, roosts, school */ \
    X(GenSpawnGear,"spawn_gear")        /* keys, spawn looks/gear, item and group records */ \
    X(GenFurnish,"furnish")             /* homes, crown homes, depths, red watch, trade, freight, signs */ \
    X(GenRestore,"restore")             /* saved changes and restores, camps, roosts, shrines, banks, river margin */ \
    X(GenLight,"light")                 /* computeLight */ \
    X(GenFinish,"finish")               /* plant daylight, cell lists, country surface */

// Inclusive detail timers inside generateZone (they overlap the passes above and each other),
// one "d_<name>_ms" column each in <path>.zones.tsv. Only computed calls count (cache hits do not).
#define NOVA_GEN_DETAILS(X) \
    X(DClimate,"climate")               /* humidity/temperature/firelands per column */ \
    X(DTerrain,"terrain_profile")       /* World::terrainProfile, whole */ \
    X(DRelief,"relief_lift")            /* relief::lift in terrainProfile */ \
    X(DBiome,"biome_shape")             /* land biome reshaping in terrainProfile */ \
    X(DTown,"town_height")              /* wollay::townHeight in terrainProfile */ \
    X(DCrown,"crown_grade")             /* Crown road grading in terrainProfile */ \
    X(DWild,"wild_surface_at")          /* World::wildSurfaceAt (Crown survey samples) */ \
    X(DRiver,"river_distance")          /* World::riverDistance (computed) */ \
    X(DRoad,"road_distance")            /* World::roadDistance (computed) */ \
    X(DVegetation,"vegetation")         /* World::vegetationDensity (computed) */ \
    X(DTerrainBlock,"terrain_block")    /* World::terrainBlock */ \
    X(DRockColor,"rock_color")          /* World::rockColor */ \
    X(DGroundColor,"ground_color")      /* World::groundColor */ \
    X(DCliff,"cliffs")                  /* cliff/ledge section of the column loop */ \
    X(DRocks,"rocks_arches")            /* World::buildRock / buildArch */ \
    X(DTrees,"build_tree")              /* World::buildTree */

namespace cube { namespace nova_perf {

enum Id : unsigned {
#define NOVA_PERF_ENUM(id,name,kill) id,
    NOVA_PERF_SCOPES(NOVA_PERF_ENUM)
#undef NOVA_PERF_ENUM
    ScopeCount
};

// The field_timing phases (FieldFrameTiming.h order).
enum { PhaseCount=10 };
inline const char *const phaseNames[PhaseCount]={"before_world_lock","world_lock_wait","before_simulation",
    "simulation","gameplay","before_render_lock","render_lock_wait","draw","native_capture","present"};

struct ScopeInfo { const char *name; bool killable; };
inline const ScopeInfo scopeInfo[ScopeCount]={
#define NOVA_PERF_INFO(id,name,kill) {name,kill!=0},
    NOVA_PERF_SCOPES(NOVA_PERF_INFO)
#undef NOVA_PERF_INFO
};

inline long long now() { LARGE_INTEGER v; QueryPerformanceCounter(&v); return v.QuadPart; }

enum GenPhase : unsigned {
#define NOVA_GEN_ENUM(id,name) id,
    NOVA_GEN_PHASES(NOVA_GEN_ENUM)
#undef NOVA_GEN_ENUM
    GenCount
};
inline const char *const genNames[GenCount]={
#define NOVA_GEN_NAME(id,name) name,
    NOVA_GEN_PHASES(NOVA_GEN_NAME)
#undef NOVA_GEN_NAME
};
// Per generating thread (the client's zone thread, a host's generation callers).
enum GenDetail : unsigned {
#define NOVA_GEN_DETAIL_ENUM(id,name) id,
    NOVA_GEN_DETAILS(NOVA_GEN_DETAIL_ENUM)
#undef NOVA_GEN_DETAIL_ENUM
    GenDetailCount
};
inline const char *const genDetailNames[GenDetailCount]={
#define NOVA_GEN_DETAIL_NAME(id,name) name,
    NOVA_GEN_DETAILS(NOVA_GEN_DETAIL_NAME)
#undef NOVA_GEN_DETAIL_NAME
};
struct GenClock { long long last=0; long long ticks[GenCount]={}; long long detail[GenDetailCount]={};
                  unsigned calls[GenDetailCount]={}; };
inline thread_local GenClock genClock;

struct State {
    bool active=false;              // NOVA_FRAME_STATS set and the file opened
    bool off[ScopeCount]={};        // NOVA_DISABLE
    double toMs=0;
    std::FILE *out=nullptr,*hitches=nullptr,*zones=nullptr;
    // Cross-thread accumulators (relaxed atomics; folded by the main thread at each frame end).
    std::atomic<long long> frameTicks[ScopeCount];
    std::atomic<unsigned> calls[ScopeCount];
    std::atomic<unsigned> zonesGenerated{0},chunkMeshes{0};
    std::atomic<long long> zoneGenTicks{0},zoneGenMax{0};
    // Main-thread state.
    unsigned draws=0,pointLights=0,chunkPublishes=0;
    long long frameStart=0,phaseMark=0,secondStart=0,lastBegin=0;
    long long phase[PhaseCount]={};
    // Per-second sums.
    enum { MaxFrames=4096 };
    float frameMs[MaxFrames]; float sorted[MaxFrames];
    unsigned frames=0;
    double workMs=0,lastWork=0;
    double phaseSum[PhaseCount]={};
    long long scopeSum[ScopeCount]={},scopeMax[ScopeCount]={};
    unsigned scopeCalls[ScopeCount]={};
    unsigned long long drawSum=0,lightSum=0,publishSum=0;
    long long frameScope[ScopeCount]={};   // the frame just folded (for the hitch log)

    State() {
        for(auto &t:frameTicks)t.store(0,std::memory_order_relaxed);
        for(auto &c:calls)c.store(0,std::memory_order_relaxed);
        readDisable();
        wchar_t path[1024];
        const DWORD n=GetEnvironmentVariableW(L"NOVA_FRAME_STATS",path,1024);
        if(!n || n>=1000)return;
        LARGE_INTEGER f; QueryPerformanceFrequency(&f); toMs=1000.0/double(f.QuadPart);
        if(_wfopen_s(&out,path,L"ab"))out=nullptr;
        if(!out)return;
        wchar_t extra[1100];
        swprintf(extra,1100,L"%ls.hitches.tsv",path); if(_wfopen_s(&hitches,extra,L"ab"))hitches=nullptr;
        swprintf(extra,1100,L"%ls.zones.tsv",path); if(_wfopen_s(&zones,extra,L"ab"))zones=nullptr;
        std::fputs("tick\tframes\tmean_ms\tp50_ms\tp95_ms\tmax_ms\tover25\tover50\twork_ms",out);
        for(auto *p:phaseNames)std::fprintf(out,"\t%s_ms",p);
        std::fputs("\tdraws\tpoint_lights\tchunk_publishes\tchunk_meshes\tzones_generated\tzone_gen_mean_ms\tzone_gen_max_ms",out);
        for(const auto &s:scopeInfo)std::fprintf(out,"\t%s_us\t%s_max_us\t%s_calls",s.name,s.name,s.name);
        std::fputs("\tdisabled\n",out); std::fflush(out);
        if(hitches) {
            std::fputs("tick\tframe_ms\twork_ms",hitches);
            for(auto *p:phaseNames)std::fprintf(hitches,"\t%s_ms",p);
            std::fputs("\ttop_scopes_us\n",hitches); std::fflush(hitches);
        }
        if(zones) {
            std::fputs("tick\tzone_x\tzone_y\tgen_ms",zones);
            for(auto *p:genNames)std::fprintf(zones,"\t%s_ms",p);
            for(auto *p:genDetailNames)std::fprintf(zones,"\td_%s_ms",p);
            for(auto *p:genDetailNames)std::fprintf(zones,"\tn_%s",p);
            std::fputs("\n",zones); std::fflush(zones);
        }
        active=true;
    }
    void readDisable() {
        char list[2048];
        const DWORD n=GetEnvironmentVariableA("NOVA_DISABLE",list,sizeof list);
        if(!n || n>=sizeof list)return;
        for(char *c=list;*c;++c)if(*c>='A' && *c<='Z')*c=char(*c-'A'+'a');
        char *context=nullptr;
        for(char *word=strtok_s(list,", ;",&context);word;word=strtok_s(nullptr,", ;",&context)) {
            const bool all=!std::strcmp(word,"all");
            for(unsigned i=0;i<ScopeCount;++i)
                if(scopeInfo[i].killable && (all || !std::strcmp(word,scopeInfo[i].name)))off[i]=true;
        }
    }
};
inline State g;

// A feature's kill switch: false when NOVA_DISABLE names it.
inline bool on(Id id) { return !g.off[id]; }
inline bool active() { return g.active; }

// RAII scope timer; stop() ends it early (for spans that cannot be wrapped in braces).
class Timer {
    long long start;
    Id id;
public:
    explicit Timer(Id which):start(g.active?now():0),id(which) {}
    void stop() {
        if(!start)return;
        g.frameTicks[id].fetch_add(now()-start,std::memory_order_relaxed);
        g.calls[id].fetch_add(1,std::memory_order_relaxed);
        start=0;
    }
    ~Timer() { stop(); }
    Timer(const Timer &)=delete; Timer &operator=(const Timer &)=delete;
};
// Adds measured ticks without a timer object (used by the host-step phase marks).
inline void add(Id id,long long ticks) {
    g.frameTicks[id].fetch_add(ticks,std::memory_order_relaxed);
    g.calls[id].fetch_add(1,std::memory_order_relaxed);
}

inline void countDraw() { if(g.active)++g.draws; }
inline void countLights(size_t n) { if(g.active)g.pointLights+=unsigned(n); }
inline void countPublish() { if(g.active)++g.chunkPublishes; }
inline void countMesh() { if(g.active)g.chunkMeshes.fetch_add(1,std::memory_order_relaxed); }

// World::generateZone: start, and the end of each pass (no-ops unless NOVA_FRAME_STATS is set).
inline void zoneBegin() {
    if(!g.active)return;
    auto &c=genClock; c.last=now(); std::fill(std::begin(c.ticks),std::end(c.ticks),0LL);
    std::fill(std::begin(c.detail),std::end(c.detail),0LL);
    std::fill(std::begin(c.calls),std::end(c.calls),0u);
}
// Detail timer for a generation helper; costs one global-bool test when stats are off.
class GenSpan {
    long long start;
    GenDetail id;
public:
    explicit GenSpan(GenDetail which):start(g.active && genClock.last?now():0),id(which) {}
    ~GenSpan() { if(start){genClock.detail[id]+=now()-start;++genClock.calls[id];} }
    GenSpan(const GenSpan &)=delete; GenSpan &operator=(const GenSpan &)=delete;
};
inline void zoneMark(GenPhase pass) {
    auto &c=genClock; if(!c.last)return;
    const long long t=now(); c.ticks[pass]+=t-c.last; c.last=t;
}
// Zone thread: one generated zone (with the passes this thread just measured).
inline void zoneGenerated(int x,int y,long long ticks) {
    if(!g.active)return;
    g.zonesGenerated.fetch_add(1,std::memory_order_relaxed);
    g.zoneGenTicks.fetch_add(ticks,std::memory_order_relaxed);
    long long seen=g.zoneGenMax.load(std::memory_order_relaxed);
    while(ticks>seen && !g.zoneGenMax.compare_exchange_weak(seen,ticks,std::memory_order_relaxed)) {}
    if(g.zones) {
        auto &c=genClock;
        std::fprintf(g.zones,"%llu\t%d\t%d\t%.3f",GetTickCount64(),x,y,ticks*g.toMs);
        for(long long t:c.ticks)std::fprintf(g.zones,"\t%.3f",t*g.toMs);
        for(long long t:c.detail)std::fprintf(g.zones,"\t%.3f",t*g.toMs);
        for(unsigned n:c.calls)std::fprintf(g.zones,"\t%u",n);
        std::fputc('\n',g.zones); std::fflush(g.zones);
        c.last=0;
    }
}

// Frame hooks (called from field_timing::begin / mark / finish, main thread).
inline void phase(unsigned which) {
    if(!g.active || !g.frameStart || which>=PhaseCount)return;
    const long long t=now(); g.phase[which]+=t-g.phaseMark; g.phaseMark=t;
}
inline void writeSecond(long long t) {
    const unsigned frames=g.frames,stored=(std::min)(frames,unsigned(State::MaxFrames));
    double mean=0,peak=0; unsigned over25=0,over50=0;
    for(unsigned i=0;i<stored;++i) {
        const float ms=g.frameMs[i]; mean+=ms; peak=(std::max)(peak,double(ms));
        over25+=ms>25.f; over50+=ms>50.f; g.sorted[i]=ms;
    }
    float p50=0,p95=0;
    if(stored) {
        mean/=stored;
        std::nth_element(g.sorted,g.sorted+stored/2,g.sorted+stored); p50=g.sorted[stored/2];
        const unsigned k=(std::min)(stored-1,unsigned(stored*.95f));
        std::nth_element(g.sorted,g.sorted+k,g.sorted+stored); p95=g.sorted[k];
    }
    const double per=frames?1.0/frames:0.0;
    std::FILE *o=g.out;
    std::fprintf(o,"%llu\t%u\t%.3f\t%.3f\t%.3f\t%.3f\t%u\t%u\t%.3f",GetTickCount64(),frames,mean,p50,p95,peak,
                 over25,over50,g.workMs*per);
    for(double s:g.phaseSum)std::fprintf(o,"\t%.3f",s*g.toMs*per);
    const unsigned zonesMade=g.zonesGenerated.exchange(0,std::memory_order_relaxed);
    const long long zoneTicks=g.zoneGenTicks.exchange(0,std::memory_order_relaxed);
    const long long zoneMax=g.zoneGenMax.exchange(0,std::memory_order_relaxed);
    std::fprintf(o,"\t%.1f\t%.1f\t%llu\t%u\t%u\t%.3f\t%.3f",g.drawSum*per,g.lightSum*per,g.publishSum,
                 g.chunkMeshes.exchange(0,std::memory_order_relaxed),zonesMade,
                 zonesMade?zoneTicks*g.toMs/zonesMade:0.0,zoneMax*g.toMs);
    const double us=g.toMs*1000.0;
    for(unsigned i=0;i<ScopeCount;++i)
        std::fprintf(o,"\t%.1f\t%.1f\t%u",g.scopeSum[i]*us*per,g.scopeMax[i]*us,g.scopeCalls[i]);
    std::fputc('\t',o);
    bool any=false;
    for(unsigned i=0;i<ScopeCount;++i)if(g.off[i]){std::fprintf(o,any?",%s":"%s",scopeInfo[i].name);any=true;}
    if(!any)std::fputc('-',o);
    std::fputc('\n',o); std::fflush(o);
    g.frames=0; g.workMs=0; g.drawSum=g.lightSum=g.publishSum=0;
    std::fill(std::begin(g.phaseSum),std::end(g.phaseSum),0.0);
    std::fill(std::begin(g.scopeSum),std::end(g.scopeSum),0LL);
    std::fill(std::begin(g.scopeMax),std::end(g.scopeMax),0LL);
    std::fill(std::begin(g.scopeCalls),std::end(g.scopeCalls),0u);
    g.secondStart=t;
}
inline void writeHitch(double frameMs,double workMs) {
    std::FILE *o=g.hitches;
    std::fprintf(o,"%llu\t%.2f\t%.2f",GetTickCount64(),frameMs,workMs);
    for(long long p:g.phase)std::fprintf(o,"\t%.2f",p*g.toMs);
    std::fputc('\t',o);
    // The eight largest scopes of this frame, by a small selection without allocation.
    bool used[ScopeCount]={};
    for(int rank=0;rank<8;++rank) {
        unsigned best=ScopeCount;
        for(unsigned i=0;i<ScopeCount;++i)
            if(!used[i] && g.frameScope[i]>0 && (best==ScopeCount || g.frameScope[i]>g.frameScope[best]))best=i;
        if(best==ScopeCount)break;
        used[best]=true;
        std::fprintf(o,rank?" %s=%.0f":"%s=%.0f",scopeInfo[best].name,g.frameScope[best]*g.toMs*1000.0);
    }
    std::fputc('\n',o); std::fflush(o);
}
inline void frameBegin() {
    if(!g.active)return;
    const long long t=now();
    if(g.lastBegin) {
        // The previous frame's length, begin to begin, as the player feels it. A long one is
        // logged with that frame's phase and scope split (still held in phase / frameScope).
        const float ms=float((t-g.lastBegin)*g.toMs);
        if(g.frames<State::MaxFrames)g.frameMs[g.frames]=ms;
        ++g.frames;
        if(g.hitches && ms>50.f)writeHitch(ms,g.lastWork);
    }
    if(!g.secondStart)g.secondStart=t;
    g.lastBegin=g.frameStart=g.phaseMark=t;
    std::fill(std::begin(g.phase),std::end(g.phase),0LL);
}
inline void frameEnd() {
    if(!g.active || !g.frameStart)return;
    const long long t=now();
    const double work=(t-g.frameStart)*g.toMs;
    g.workMs+=work;
    for(unsigned i=0;i<PhaseCount;++i)g.phaseSum[i]+=double(g.phase[i]);
    for(unsigned i=0;i<ScopeCount;++i) {
        const long long v=g.frameTicks[i].exchange(0,std::memory_order_relaxed);
        g.frameScope[i]=v; g.scopeSum[i]+=v;
        if(v>g.scopeMax[i])g.scopeMax[i]=v;
        g.scopeCalls[i]+=g.calls[i].exchange(0,std::memory_order_relaxed);
    }
    g.drawSum+=g.draws; g.lightSum+=g.pointLights; g.publishSum+=g.chunkPublishes;
    g.draws=g.pointLights=g.chunkPublishes=0;
    g.lastWork=work;
    g.frameStart=0;
    if((t-g.secondStart)*g.toMs>=1000.0)writeSecond(t);
}

}}

#define NOVA_PERF_CAT2(a,b) a##b
#define NOVA_PERF_CAT(a,b) NOVA_PERF_CAT2(a,b)
// Times the rest of the enclosing block.
#define NOVA_SCOPE(id) ::cube::nova_perf::Timer NOVA_PERF_CAT(novaScope_,__LINE__)(::cube::nova_perf::id)
// Times from here to NOVA_SPAN_END(id) (or the end of the block, whichever comes first).
#define NOVA_SPAN(id) ::cube::nova_perf::Timer novaSpan_##id(::cube::nova_perf::id)
#define NOVA_SPAN_END(id) novaSpan_##id.stop()
// A kill switch: true unless NOVA_DISABLE names the feature.
#define NOVA_ON(id) (::cube::nova_perf::on(::cube::nova_perf::id))
// Times the rest of the enclosing block as a generateZone detail (NOVA_GEN_DETAILS).
#define NOVA_GEN_SPAN(id) ::cube::nova_perf::GenSpan NOVA_PERF_CAT(novaGen_,__LINE__)(::cube::nova_perf::id)
