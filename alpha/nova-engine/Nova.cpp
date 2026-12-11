#include "Nova.h"
#include "cube/VoxelPayload.h"
#include "NovaIds.h"
#include "ModelSlots.h"
#include "cube/NovaPhysicalPath.h"
#include "cube/World.h"
#include "cube/WorldDimensions.h"
#include "cube/Creature.h"
#include "cube/HitPacket.h"
#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/SpriteIds.h"
#include "cube/WollayArena.h"
#include "cube/ArenaGames.h"
#include "cube/CrashGuard.h"
#ifndef CUBE_SERVER
#include "cube/GameController.h"
#include "cube/Audio.h"
#include "cube/WollayControls.h"
#include "cube/EscortChoice.h"
#include "cube/WollayResidents.h"
#include "cube/WollayWagonWitness.h"
#include "cube/NovaUiFeel.h" // 2.2.39: nova.notice, nova.wisp
#include "plasma/Node.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#endif
#include "lua.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <vector>

namespace nova {
namespace fs = std::filesystem;
#ifdef CUBE_SERVER
constexpr const char *side = "server";
#else
constexpr const char *side = "client";
#endif
#define NOVA_NAME(key, name) name,
const char *const names[] = {NOVA_EVENTS(NOVA_NAME)};
struct Mod {
    std::string id;
    lua_State *state;
};
struct Handler {
    Mod *mod;
    int ref;
    int aborts = 0;   // 2.2.20: times the watchdog stopped it (fire); at 3 it is switched off
    bool off = false;
};
static std::vector<std::unique_ptr<Mod>> mods;
static std::array<std::vector<Handler>, Count> handlers;
static std::map<fs::path, fs::path> assets;
static std::vector<std::string> models;
static std::map<std::string, int> modelIds;
struct ItemDef {
    std::string owner, key;
    std::wstring label;
    int model;
};
static std::map<unsigned, ItemDef> items;
const std::vector<std::string> &modelFiles()
{
    return models;
}
int modelSlot(const std::string &mod, const std::string &file, int fallback)
{
    auto it = modelIds.find(mod + "/" + file);
    return it != modelIds.end() ? it->second : fallback;
}
static unsigned itemKey(const std::string &key)
{
    unsigned hash = 2166136261u;
    for (unsigned char c : key)
        hash = (hash ^ c) * 16777619u;
    return hash;
}
static const ItemDef *definition(const cube::Item &item)
{
    if (item.category != cube::ItemCategoryConsumable || item.id != 255)
        return nullptr;
    auto it = items.find(item.modifier);
    return it == items.end() ? nullptr : &it->second;
}
int itemModel(const cube::Item &item)
{
    auto *d = definition(item);
    return d ? d->model : -1;
}
const std::wstring *itemName(const cube::Item &item)
{
    auto *d = definition(item);
    return d ? &d->label : nullptr;
}
static std::recursive_mutex vm;
static thread_local Context current;
static thread_local Event currentEvent = Ready;
static std::ofstream logFile;
static std::string digest;
static bool registering = true;

static void log(const std::string &message)
{
    logFile << message << std::endl;
    std::cerr << message << std::endl;
}
// 2.2.20 (FREEZE E, the player's 15 s hang in a cavern with the main thread inside nova-lua.dll): every mod
// callback is timed. A count hook on each mod's Lua state looks at the clock every 1000 VM instructions
// while a callback runs; past 200 ms it keeps the Lua traceback, past 2 s it stops the callback with an
// error (logged, the game goes on; a handler stopped 3 times is switched off for the session). Each slow
// callback (200 ms or more, even one whose time went to native code where no hook runs) is written to
// nova\logs\lua-slow.log with its event, mod, thread and traceback. Many short calls of one event that
// add up (a C++ loop firing an event thousands of times) are written there too, as a "burst" line, and
// the main thread's current callback goes into the hang watch's entry (CrashGuard.h luaNow).
namespace watchdog {
// A burst: one event's handlers holding a thread for 200 ms of a 250 ms window (a stall, not a frame's
// usual share); told at most every 10 s per event and thread.
constexpr double SlowMs = 200, AbortMs = 2000, NoteMs = 50, BurstMs = 200, WindowMs = 250, RetellMs = 10000;
constexpr int Instructions = 1000, AbortLimit = 3, LineLimit = 400;
struct Run {
    const char *event;
    const std::string *mod;
    long long start;
    Run *outer;
    bool traced = false, aborted = false;
    double tracedAt = 0, seenAt = 0;
    std::string trace, seen;
};
struct Burst {
    long long start = 0;
    double ms = 0;
    unsigned calls = 0;
    long long told = 0;   // when this event's last burst line was written
};
static thread_local Run *running = nullptr;
static thread_local int depth = 0;
static thread_local std::array<Burst, Count> bursts;
static std::ofstream file;
static int lines = 0;
static long long frequency()
{
    static const long long f = [] {
        LARGE_INTEGER q;
        QueryPerformanceFrequency(&q);
        return q.QuadPart > 0 ? q.QuadPart : 1;
    }();
    return f;
}
static long long now()
{
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    return q.QuadPart;
}
static double since(long long t)
{
    return double(now() - t) * 1000.0 / double(frequency());
}
static bool onMain()
{
    const DWORD main = cube::crash_guard::watchData().main;
    return main && main == GetCurrentThreadId();
}
// Called with the VM lock held (fire), so the file needs no lock of its own.
static void write(const std::string &text)
{
    if (lines >= LineLimit)
        return;
    if (!file.is_open()) {
        std::error_code ignored;
        fs::create_directories("nova/logs", ignored);
        file.open("nova/logs/lua-slow.log", std::ios::app);
        if (!file)
            return;
    }
    SYSTEMTIME t;
    GetLocalTime(&t);
    char stamp[64];
    snprintf(stamp, sizeof(stamp), "%04d-%02d-%02d %02d:%02d:%02d.%03d %s ", t.wYear, t.wMonth, t.wDay, t.wHour,
             t.wMinute, t.wSecond, t.wMilliseconds, side);
    file << stamp << text << '\n';
    if (++lines == LineLimit)
        file << stamp << "(lua-slow.log: " << LineLimit << " entries this session, no more are written)\n";
    file.flush();
}
static std::string threadName()
{
    return onMain() ? std::string("main thread") : "thread " + std::to_string(GetCurrentThreadId());
}
static void hook(lua_State *L, lua_Debug *ar)
{
    Run *r = running;
    if (!r || ar->event != LUA_HOOKCOUNT)
        return;
    const double ms = since(r->start);
    if (ms < NoteMs)
        return;
    if (!r->traced && lua_getinfo(L, "Sl", ar)) {
        r->seen = std::string(ar->short_src) + ":" + std::to_string(ar->currentline);
        r->seenAt = ms;
    }
    if (ms < SlowMs)
        return;
    if (!r->traced) {
        r->traced = true;
        r->tracedAt = ms;
        luaL_traceback(L, L, nullptr, 0);
        const char *text = lua_tostring(L, -1);
        r->trace = text ? text : "";
        lua_pop(L, 1);
    }
    if (ms >= AbortMs) {
        // Raised again on every later hook call, so a mod's own pcall cannot keep the loop going for long.
        r->aborted = true;
        luaL_error(L, "Nova watchdog: %s stopped in %s after %d ms", r->mod->c_str(), r->event, int(ms));
    }
}
static void slow(const Run &r, double ms, bool failed)
{
    std::string text = "slow callback: " + *r.mod + " in " + r.event + " took " + std::to_string(int(ms)) +
                       " ms on the " + threadName();
    if (r.aborted)
        text += " (stopped by the watchdog at " + std::to_string(int(AbortMs)) + " ms)";
    else if (failed)
        text += " (it ended with an error)";
    if (r.traced) {
        text += "\n    Lua traceback at " + std::to_string(int(r.tracedAt)) + " ms:\n    ";
        for (char c : r.trace) {
            text += c;
            if (c == '\n')
                text += "    ";
        }
    } else {
        text += "\n    no Lua instruction ran after " + std::to_string(int(SlowMs)) +
                " ms: the time went to native code called by the handler (a nova.* call or a mod's C module)";
        if (!r.seen.empty())
            text += "; last Lua line seen: " + r.seen + " at " + std::to_string(int(r.seenAt)) + " ms";
    }
    write(text);
}
static void burst(Event event, double ms)
{
    auto &b = bursts[event];
    const long long t = now();
    if (!b.start || double(t - b.start) * 1000.0 / double(frequency()) >= WindowMs) {
        b.start = t;
        b.ms = 0;
        b.calls = 0;
    }
    b.ms += ms;
    ++b.calls;
    if (b.ms < BurstMs || b.calls < 2 || (b.told && double(t - b.told) * 1000.0 / double(frequency()) < RetellMs))
        return;
    b.told = t;
    std::string mods;
    for (const auto &h : handlers[event])
        if (mods.find(h.mod->id) == std::string::npos)
            mods += (mods.empty() ? "" : ", ") + h.mod->id;
    write("burst: " + std::string(names[event]) + " fired " + std::to_string(b.calls) + " times within " +
          std::to_string(int(since(b.start))) + " ms on the " + threadName() + ", " + std::to_string(int(b.ms)) +
          " ms in its handlers (" + mods + ")");
}
}
static Mod &owner(lua_State *L)
{
    return **static_cast<Mod **>(lua_getextraspace(L));
}
static int logLua(lua_State *L)
{
    const char *message = luaL_checkstring(L, 1);
    log(owner(L).id + ": " + message);
    return 0;
}
static int subscribe(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    if (!registering)
        return luaL_error(L, "Register callbacks during mod initialization");
    for (int i = 0; i < Count; ++i)
        if (!strcmp(names[i], name)) {
            lua_pushvalue(L, 2);
            handlers[i].push_back({&owner(L), luaL_ref(L, LUA_REGISTRYINDEX)});
            return 0;
        }
    return luaL_error(L, "Unknown Nova event '%s'", name);
}
static double numeric(lua_State *L, int index, double low, double high)
{
    double v = luaL_checknumber(L, index);
    if (!std::isfinite(v) || v < low || v > high)
        luaL_error(L, "Number outside supported range at argument %d", index);
    return v;
}
static int integer(lua_State *L, int index, int low, int high)
{
    auto v = luaL_checkinteger(L, index);
    if (v < low || v > high)
        luaL_error(L, "Integer outside supported range at argument %d", index);
    return static_cast<int>(v);
}
static cube::Creature *writable(lua_State *L)
{
    if (!current.creature || (currentEvent != Spawn && currentEvent != Step && currentEvent != Use))
        luaL_error(L, "Creature writes require creature.spawn, creature.tick or item.use");
    return current.creature;
}
// Find the nearest generated beacon in the loaded neighbourhood. Use the
// connection's own creature ID when evaluating admission or capture requests.
static int arenaActor(lua_State *L)
{
    auto *world = current.world;
    cube::Creature *player = world ? world->creatureByID(luaL_checkinteger(L,1)) : nullptr;
    if (!player || player->m_entityData.hostilityType != cube::HostilityPlayer) return 0;
    const auto &d = player->m_entityData;
    const int x=(int)d.position[0], y=(int)d.position[1];
    lua_pushlstring(L,d.name,strnlen(d.name,sizeof(d.name)));
    lua_pushnumber(L,d.hp);
    lua_pushinteger(L,x); lua_pushinteger(L,y); lua_pushinteger(L,(int)d.position[2]);
    cube::Zone *best=nullptr;
    const int radius=lua_toboolean(L,2) ? 3 : 0;
    long long least=LLONG_MAX;
    for (int i=-radius;i<=radius;++i) for(int j=-radius;j<=radius;++j) {
        auto *zone=world->zone(x/256+i,y/256+j);
        if (!zone || !zone->m_arenaKind) continue;
        auto site=cube::wollay::arenaSite(*zone);
        long long dx=x-site.x, dy=y-site.y, distance=dx*dx+dy*dy;
        if (distance<least) { best=zone; least=distance; }
    }
    if (!best) return 5;
    auto site=cube::wollay::arenaSite(*best);
    lua_pushinteger(L,site.kind); lua_pushinteger(L,site.x); lua_pushinteger(L,site.y);
    lua_pushinteger(L,site.floor); lua_pushinteger(L,site.halfX); lua_pushinteger(L,site.halfY);
    // Admission and team records use the original absolute site. The two
    // trailing numbers locate the field on the traveler's signed chart.
    lua_pushinteger(L,cube::surveyCoordinate(site.x));
    lua_pushinteger(L,cube::surveyCoordinate(site.y));
    return 13;
}
static int arenaStandings(lua_State *L)
{
    auto *world=current.world;
    if (!world || world->m_client || !world->m_database.isOpen()) return 0;
    const std::string key="wollay-pvp/standings-v1";
    if (lua_gettop(L)>0) {
        size_t length;
        const char *value=luaL_checklstring(L,1,&length);
        luaL_argcheck(L,length<=1024*1024,1,"standings snapshot too large");
        lua_pushboolean(L,world->m_database.write(key,value,(int)length));
    } else {
        unsigned char *bytes=nullptr;
        int length=0;
        if (!world->m_database.read(key,bytes,length)) return 0;
        lua_pushlstring(L,reinterpret_cast<const char *>(bytes),length);
        delete[] bytes;
    }
    return 1;
}
static int setCreature(lua_State *L)
{
    auto &e = writable(L)->m_entityData;
    std::string_view k = luaL_checkstring(L, 1);
    if (k == "hp")
        e.hp = static_cast<float>(numeric(L, 2, -1e8, 1e8));
    else if (k == "mp")
        e.mp = static_cast<float>(numeric(L, 2, -1, 1));
    else if (k == "level")
        e.level = integer(L, 2, 1, 1000);
    else if (k == "xp")
        e.xp = integer(L, 2, 0, 100000000);
    else if (k == "ability") {
        e.currentAbility = integer(L, 2, 0, 255);
        e.timeSinceAbility = 0;
    } else if (k == "stun_ms")
        e.stunTime = integer(L, 2, 0, 3600000);
    else if (k == "sprint_ms")
        e.sprintTime = integer(L, 2, 0, 3600000);
    else if (k == "vz")
        e.velocity[2] = static_cast<float>(numeric(L, 2, -1000, 1000));
    else if (k == "head_model")
        e.appearance.headModel = integer(L, 2, -1, 32767);
    else if (k == "chest_model")
        e.appearance.chestModel = integer(L, 2, -1, 32767);
    else if (k == "head_scale")
        e.appearance.headScale = static_cast<float>(numeric(L, 2, 0, 100));
    else
        return luaL_error(L, "Unknown writable creature field");
    return 0;
}
static int model(lua_State *L)
{
    const char *file = luaL_checkstring(L, 1);
    const std::string &ownId = owner(L).id;
    const bool borrowed = !lua_isnoneornil(L, 2);
    const char *pack = luaL_optstring(L, 2, ownId.c_str());
    auto it = modelIds.find(std::string(pack) + "/" + file);
    if (borrowed && it == modelIds.end()) {
        lua_pushnil(L);
        return 1;
    }
    if (it == modelIds.end())
        return luaL_error(L, "Missing registered .cub model: %s", file);
    lua_pushinteger(L, it->second);
    return 1;
}
static int defineItem(lua_State *L)
{
    if (!registering)
        return luaL_error(L, "Define items during initialization");
    const char *local = luaL_checkstring(L, 1);
    const char *label = luaL_checkstring(L, 2);
    int sprite = integer(L, 3, 0, 32767);
    int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, label, -1, nullptr, 0);
    if (count < 2)
        return luaL_error(L, "Item display name must be valid UTF-8");
    std::string key = owner(L).id + ":" + local;
    unsigned hash = itemKey(key);
    if (items.count(hash)) {
        lua_pushfstring(L, "Duplicate item or item key collision: %s", key.c_str());
        return lua_error(L);
    }
    std::wstring wide(count, 0);
    MultiByteToWideChar(CP_UTF8, 0, label, -1, wide.data(), count);
    wide.resize(count - 1);
    items.emplace(hash, ItemDef {owner(L).id, key, std::move(wide), sprite});
    lua_pushlstring(L, key.data(), key.size());
    return 1;
}
bool makeDefinedItem(const std::string &key, cube::Item &item)
{
    const unsigned hash = itemKey(key);
    auto it = items.find(hash);
    if (it == items.end() || it->second.key != key) return false;
    item.category = cube::ItemCategoryConsumable;
    item.id = 255;
    item.modifier = hash;
    return true;
}

static int give(lua_State *L)
{
    auto *creature = writable(L);
    const char *key = luaL_checkstring(L, 1);
    int count = integer(L, 2, 1, 999);
    cube::Item item;
    if (!makeDefinedItem(key,item)) return luaL_error(L, "Unknown item key");
    for (int i = 0; i < count; ++i)
        creature->m_inventory.add(item);
    return 0;
}
static cube::Field &column(lua_State *L, int &x, int &y)
{
    if (!current.zone || currentEvent != Zone)
        luaL_error(L, "Zone operations require zone.generate");
    x = integer(L, 1, 0, 255);
    y = integer(L, 2, 0, 255);
    return current.zone->m_fields[y * 256 + x];
}
static int surface(lua_State *L)
{
    int x, y;
    auto &field = column(L, x, y);
    lua_pushinteger(L, field.m_baseZ + field.size());
    return 1;
}
static int block(lua_State *L)
{
    int x, y;
    auto &field = column(L, x, y);
    int z = integer(L, 3, field.m_baseZ - 1024, field.m_baseZ + field.size() + 1024);
    int type = integer(L, 4, 0, 255);
    int r = integer(L, 5, 0, 255), g = integer(L, 6, 0, 255), b = integer(L, 7, 0, 255);
    field.setBlock(z - field.m_baseZ, cube::Block(plasma::Vector<3, unsigned char>(r, g, b), type));
    return 0;
}
static int spawn(lua_State *L)
{
    int x, y;
    column(L, x, y);
    double z = numeric(L, 3, -100000, 100000);
    int race = integer(L, 4, 0, cube::RaceBlowfish), level = integer(L, 5, 1, 1000);
    size_t size;
    const char *name = luaL_checklstring(L, 6, &size);
    if (size >= sizeof(cube::Creature::EntityData::name))
        return luaL_error(L, "Spawn name exceeds 15 bytes");
    auto *s = new cube::Spawn;
    s->position = {current.zone->m_position[0] * 256 + x, current.zone->m_position[1] * 256 + y, cube::Fixed(z)};
    s->level = level;
    s->race = race;
    memcpy(s->name, name, size);
    s->name[size] = 0;
    current.zone->m_spawns.push_back(s);
    return 0;
}
#ifndef CUBE_SERVER
bool useItem(cube::GameController *game, cube::ItemStack *stack)
{
    auto *d = definition(stack->item);
    if (!d)
        return false;
    if (stack->quantity <= 0 || game->m_player->m_entityData.stunTime > 0)
        return true;
    // A callback may grow the inventory. Consume the original stack before calling it,
    // then restore one through Inventory::add if the mod elects to keep it.
    cube::Item used = stack->item;
    stack->removeOne();
    if (fire(Use, 0, {&game->m_world, game->m_player, nullptr, game}, {{"item", d->key.c_str()}}, &d->owner) == 0)
        game->m_player->m_inventory.add(used);
    return true;
}
static cube::GameController *client(lua_State *L)
{
    if (!current.game)
        luaL_error(L, "Client operation requires input.key or ui.draw");
    return current.game;
}
static int controlBinding(lua_State *L)
{
    int key = cube::controls::binding(luaL_checkstring(L, 1));
    if (!key) return luaL_error(L, "Unknown control");
    lua_pushinteger(L, key);
    lua_pushstring(L, cube::controls::label(key).c_str());
    return 2;
}
static int drawText(lua_State *L)
{
    auto *game = client(L);
    if (currentEvent != Hud)
        return luaL_error(L, "Draw during ui.draw");
    float x = luaL_checknumber(L, 1), y = luaL_checknumber(L, 2);
    const char *text = luaL_checkstring(L, 3);
    float size = static_cast<float>(luaL_optnumber(L, 4, 16));
    const float white[] = {1, 1, 1, 1}, clear[] = {0, 0, 0, 0};
    int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, nullptr, 0);
    if (!count)
        return luaL_error(L, "Expected UTF-8 text");
    std::wstring wide(count, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text, -1, wide.data(), count);
    wide.resize(count - 1);
    // Alpha's HUD lettering: a black stroke pass under the white fill, so mod
    // read-outs stay legible over snow, sky and water alike.
    const float black[] = {0, 0, 0, 0.9f};
    game->m_engine->getFontEngine()->renderText(L"resource1.dat", wide, 0, 3, x, y, size, size >= 11 ? 3.f : 2.f,
                                                clear, black, clear, 0, game->m_windowWidth, true);
    game->m_engine->getFontEngine()->renderText(L"resource1.dat", wide, 0, 3, x, y, size, 0, white, clear, clear, 0,
                                                game->m_windowWidth, true);
    return 0;
}
static std::wstring nearbyWords(lua_State *L, int arg)
{
    size_t size = 0;
    const char *p = luaL_checklstring(L, arg, &size);
    if (size > 512)
        luaL_error(L, "Speech exceeds 512 bytes");
    if (!size)
        return {};
    int chars = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, p, int(size), nullptr, 0);
    if (!chars)
        luaL_error(L, "Expected UTF-8 words");
    std::wstring text(chars, L' ');
    MultiByteToWideChar(CP_UTF8, 0, p, int(size), text.data(), chars);
    return text;
}

// 2.2.39 (NovaUiFeel.h): nova.notice("raven", from, words) sends a raven with a short letter;
// nova.notice("runes", title, line) writes runes at the top of the screen; nova.wisp(x, y) lets a
// wisp drift toward world block x, y. All three drop repeats themselves.
static int notice(lua_State *L)
{
    client(L);
    const char *kind = luaL_checkstring(L, 1);
    const bool letter = !std::strcmp(kind, "raven");
    if (!letter && std::strcmp(kind, "runes")) // checked before any string is held (luaL_error does not unwind)
        return luaL_error(L, "Unknown notice kind");
    const std::wstring title = nearbyWords(L, 2);
    const std::wstring words = lua_isnoneornil(L, 3) ? std::wstring() : nearbyWords(L, 3);
    if (title.empty() && words.empty())
        return 0;
    if (letter)
        cube::ui_feel::raven(title, words);
    else
        cube::ui_feel::runes(title, words, cube::ui_feel::ToneDiscovery);
    return 0;
}
static int wispTo(lua_State *L)
{
    client(L);
    cube::ui_feel::wisp(integer(L, 1, 0, cube::BlocksPerWorld - 1), integer(L, 2, 0, cube::BlocksPerWorld - 1));
    return 0;
}

static int heardRumors(lua_State *L)
{
    auto *game = client(L);
    lua_newtable(L);
    int n = 0;
    for (int role : {int(cube::wollay::Scout), int(cube::wollay::Wayfarer),
                     cube::wollay::roadwitness::GlassNotes,cube::wollay::roadwitness::WagonNotes}) {
        std::wstring line = game->livingRumor(role);
        if (line.empty()) continue;
        int len = WideCharToMultiByte(CP_UTF8, 0, line.data(), int(line.size()), nullptr, 0, nullptr, nullptr);
        if (len <= 0) continue;
        std::string utf8(len, ' ');
        WideCharToMultiByte(CP_UTF8, 0, line.data(), int(line.size()), utf8.data(), len, nullptr, nullptr);
        lua_pushlstring(L, utf8.data(), utf8.size());
        lua_rawseti(L, -2, ++n);
    }
    return 1;
}

static int nearbySpeech(lua_State *L)
{
    auto *game = client(L);
    lua_pushboolean(L, game->speakNearby(luaL_checkinteger(L,1), nearbyWords(L,2), lua_toboolean(L,3)!=0));
    return 1;
}

static int interactionFocus(lua_State *L)
{
    auto *game = client(L);
    if (game->isCursorVisible() || game->m_mapOpen || !game->m_gameScreen->isVisible()) {
        lua_pushboolean(L, false);
    } else if (game->m_world.creatureByID(game->m_interactionCreatureId)) {
        lua_pushinteger(L, game->m_interactionCreatureId);
    } else if (game->m_hoveredObject[0] >= 0) {
        lua_pushboolean(L, false);
    } else {
        lua_pushnil(L);
    }
    return 1;
}

static int escortChoice(lua_State *L) {
    auto *g=client(L);
    const char *action=luaL_checkstring(L,1);
    if(!std::strcmp(action,"close")){cube::escort_choice::close();return 0;}
    const auto patient=luaL_checkinteger(L,2);
    if(!std::strcmp(action,"open"))lua_pushboolean(L,cube::escort_choice::open(*g,patient));
    else if(!std::strcmp(action,"read"))lua_pushinteger(L,cube::escort_choice::read(*g,patient));
    else return luaL_error(L,"Unknown escort choice");
    return 1;
}
static int interactionHint(lua_State *L)
{
    client(L)->m_livingInteractionHint = nearbyWords(L,1);
    return 0;
}
static int sound(lua_State *L)
{
    auto *audio = client(L)->m_audio;
    const char *key = luaL_checkstring(L, 1);
    float volume = static_cast<float>(luaL_optnumber(L, 2, 1));
    // A script plays its sound at the listener with no source in the world, so
    // it may not use the musical voices that the engine only lets a visible,
    // nearby musician, bell or horn sound (GameController::playSound).
    static const char *const sourcedOnly[] = {
        "camp-rain-string.wav", "camp-wind-reed.wav", "cloud-whale-song.wav", "windglass-chord.wav",
        "soundings-bell.wav",   "red-watch-horn.wav", "meridian-vault-chime.wav", "waybell-peal.wav",
        "archive-founders-bell.wav", "archive-bass-flue.wav", "archive-treble-flue.wav", "reedwake-reed.wav",
        "field-reed-note.wav",  "lanris-eye.wav",     "lantern-hart-call.wav", "cindertrail-call.wav",
        "dawncleft-whisper.wav", "cry.wav"};
    for (const char *blocked : sourcedOnly)
        if (_stricmp(key, blocked) == 0) {
            lua_pushboolean(L, false);
            return 1;
        }
    int id = audio->soundId(key);
    if (id)
        audio->play(id, volume, 0, 1, false);
    lua_pushboolean(L, id != 0);
    return 1;
}
static int music(lua_State *L)
{
    // nova.music stays in the API for old scripts but never starts a stream:
    // Nova plays no background music (XAudio2Engine::playMusic refuses too).
    luaL_checkstring(L, 1);
    lua_pushboolean(L, false);
    return 1;
}
#endif

struct Wire {
    std::string mod, body;
};
struct Link {
    long long peer;
    std::deque<Wire> incoming, outgoing;
};
static std::map<SOCKET, Link> links;
static std::mutex linksLock;
constexpr size_t QueueLimit = 128, BodyLimit = 8192, IdLimit = 64;
void attach(SOCKET socket, long long peer)
{
    std::lock_guard guard(linksLock);
    links[socket] = Link {peer};
}
void detach(SOCKET socket)
{
    std::lock_guard guard(linksLock);
    links.erase(socket);
}
static bool transfer(SOCKET s, char *p, int n, bool writing)
{
    while (n > 0) {
        int done = writing ? send(s, p, n, 0) : recv(s, p, n, 0);
        if (done <= 0)
            return false;
        p += done;
        n -= done;
    }
    return true;
}
const std::string &packFingerprint(){return digest;}
void sendPackHint(SOCKET socket)
{
    if(digest.size()==64)transfer(socket,digest.data(),12,true);
}
std::string receivePackHint(SOCKET socket)
{
    // Older hosts close immediately after the rejection.
    DWORD timeout=650;
    if(setsockopt(socket,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char*>(&timeout),sizeof(timeout))!=0)return {};
    char hint[12];
    return transfer(socket,hint,sizeof(hint),false)?std::string(hint,sizeof(hint)):std::string{};
}
bool sendFingerprint(SOCKET socket)
{
    return transfer(socket, digest.data(), 64, true);
}
bool matchesFingerprint(SOCKET socket)
{
    char received[64];
    DWORD timeout = 5000;
    setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<char *>(&timeout), sizeof(timeout));
    bool ok = transfer(socket, received, sizeof(received), false) && !memcmp(received, digest.data(), 64);
    timeout = 0;
    setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<char *>(&timeout), sizeof(timeout));
    if (!ok) {
        std::lock_guard guard(vm);
        log("Rejected connection: Nova pack mismatch or incomplete handshake");
    }
    return ok;
}
bool receiveMessage(SOCKET socket)
{
    unsigned short sizes[2];
    if (!transfer(socket, reinterpret_cast<char *>(sizes), sizeof(sizes), false) || sizes[0] == 0 ||
        sizes[0] > IdLimit || sizes[1] > BodyLimit)
        return false;
    Wire msg {std::string(sizes[0], 0), std::string(sizes[1], 0)};
    if (!transfer(socket, msg.mod.data(), sizes[0], false) || !transfer(socket, msg.body.data(), sizes[1], false))
        return false;
    std::lock_guard guard(linksLock);
    auto it = links.find(socket);
    if (it == links.end() || it->second.incoming.size() >= QueueLimit)
        return false;
    it->second.incoming.push_back(std::move(msg));
    return true;
}
bool sendMessages(SOCKET socket)
{
    std::deque<Wire> batch;
    {
        std::lock_guard guard(linksLock);
        auto it = links.find(socket);
        if (it == links.end())
            return false;
        batch.swap(it->second.outgoing);
    }
    for (auto &msg : batch) {
        int packet = MessagePacket;
        unsigned short sizes[] = {static_cast<unsigned short>(msg.mod.size()),
                                  static_cast<unsigned short>(msg.body.size())};
        if (!transfer(socket, reinterpret_cast<char *>(&packet), 4, true) ||
            !transfer(socket, reinterpret_cast<char *>(sizes), 4, true) ||
            !transfer(socket, msg.mod.data(), sizes[0], true) || !transfer(socket, msg.body.data(), sizes[1], true))
            return false;
    }
    return true;
}
static int sendLua(lua_State *L)
{
    size_t n;
    const char *body = luaL_checklstring(L, 1, &n);
    if (n > BodyLimit)
        return luaL_error(L, "Payload exceeds 8192 bytes");
    auto peer = luaL_optinteger(L, 2, 0);
    int queued = 0;
    {
        std::lock_guard guard(linksLock);
        for (auto &[socket, link] : links)
            if ((peer == -1 || link.peer == peer) && link.outgoing.size() < QueueLimit) {
                link.outgoing.push_back({owner(L).id, std::string(body, n)});
                ++queued;
            }
    }
    lua_pushinteger(L, queued);
    return 1;
}
// 2026-12-06 (the player: "I just want 1 exe file thats just NovaCube.exe and the NovaServer.exe ... make it
// so it doesn't need to show that terminal as it opens"): the game's content packs live in
// nova/content (an older install keeps them in mods), and a program started on its own runs the
// planner (nova/bin/NovaPlan.exe, the former launcher) itself, with no window, to resolve the packs
// and their fingerprint. A failure is shown in a message box and written to nova/logs/planner.log.
static const char *contentRoot()
{
    static const std::string root = fs::exists(physicalPath(fs::path("nova") / "content")) ? "nova/content" : "mods";
    return root.c_str();
}
static bool selfPlanned = false;
static std::wstring ownPlan()
{
    std::vector<wchar_t> exe(32768);
    GetModuleFileNameW(nullptr, exe.data(), DWORD(exe.size()));
    const fs::path home = fs::path(exe.data()).parent_path();
    SetCurrentDirectoryW(home.c_str());
    const fs::path planner = home / "nova" / "bin" / "NovaPlan.exe";
    if (!fs::exists(planner))
        throw std::runtime_error("Missing nova/bin/NovaPlan.exe. Reinstall Cube World Nova.");
    fs::create_directories(home / "nova" / "state");
    fs::create_directories(home / "nova" / "logs");
    const fs::path plan = home / "nova" / "state" / ("plan-" + std::to_string(GetCurrentProcessId()) + ".txt");
    const fs::path report = home / "nova" / "logs" / "planner.log";
    std::wstring command = L"\"" + planner.wstring() + L"\" --plan \"" + plan.wstring() + L"\"";
    SECURITY_ATTRIBUTES inherit {sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE out = CreateFileW(report.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    STARTUPINFOW si {};
    si.cb = sizeof(si);
    if (out != INVALID_HANDLE_VALUE) {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = out;
        si.hStdError = out;
    }
    PROCESS_INFORMATION pi {};
    const BOOL made = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, home.c_str(), &si, &pi);
    DWORD code = 1;
    if (made) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
    if (!made) throw std::runtime_error("Could not start nova/bin/NovaPlan.exe.");
    if (code != 0) {
        std::ifstream text(report);
        std::string why((std::istreambuf_iterator<char>(text)), std::istreambuf_iterator<char>());
        throw std::runtime_error(why.empty() ? "The planner failed." : why);
    }
    selfPlanned = true;
    return plan.wstring();
}
bool checking()
{
    return std::getenv("NOVA_CHECK") != nullptr;
}
bool start()
{
    try {
        fs::create_directories("nova/logs");
        logFile.open(std::string("nova/logs/") + side + ".log", std::ios::app);
        const wchar_t *planFile = _wgetenv(L"NOVA_PLAN");
        std::wstring ownedPlan;
        if (!planFile) {
            ownedPlan = ownPlan();
            planFile = ownedPlan.c_str();
        }
        std::ifstream plan {physicalPath(fs::path(planFile))};
        if (!std::getline(plan, digest) || digest.size() != 64 ||
            digest.find_first_not_of("0123456789abcdef") != std::string::npos)
            throw std::runtime_error("Invalid launcher plan");
        log(std::string(side) + " pack " + digest);
        std::string id;
        std::vector<std::string> activeOwners;
        while (std::getline(plan, id)) {
            if (id.empty() || id.size() > IdLimit ||
                id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789._-") != std::string::npos || id == "." ||
                id == "..")
                throw std::runtime_error("Invalid mod directory");
            activeOwners.push_back(id);
        }
        if (!ownedPlan.empty()) {
            plan.close();
            DeleteFileW(ownedPlan.c_str());
        }
        const int firstModel=cube::SpriteCloud02+1;
        ModelSlots permanent(firstModel);
        const std::string publicRegister="zz-nova-fieldcraft";
        for (const auto &owner:activeOwners) {
            const auto file=physicalPath(fs::path(contentRoot())/owner/"model-slots.tsv");
            if (!fs::exists(file) && owner!=publicRegister) continue;
            std::ifstream input(file);
            if (!input) throw std::runtime_error("Cannot read model-slots.tsv for "+owner);
            permanent.read(input,owner==publicRegister ? std::string() : owner);
        }
        if (std::find(activeOwners.begin(),activeOwners.end(),publicRegister)!=activeOwners.end() && !permanent.size())
            throw std::runtime_error("Empty public model slot register");
        models.resize(permanent.size());
        for (const auto &id:activeOwners) {
            fs::path dir = fs::path(contentRoot()) / id;
            const fs::path diskDir=physicalPath(dir);
            if (fs::exists(diskDir / "models")) {
                std::vector<fs::path> sorted;
                for (auto &f : fs::recursive_directory_iterator(diskDir / "models"))
                    if (f.is_regular_file() && f.path().extension() == ".cub")
                        sorted.push_back(f.path());
                std::sort(sorted.begin(), sorted.end());
                for (const auto &path : sorted) {
                    const auto logical=path.lexically_relative(diskDir/"models").generic_u8string();
                    const int slot=permanent.size() ? permanent.bind(id,logical) : firstModel+static_cast<int>(models.size());
                    if (slot > 32767)
                        throw std::runtime_error("Model IDs exceed the Alpha appearance field");
                    // 2.2.222 (the player: the game "takes forever to open"): the ~4,800 variant-body parts
                    // (vb-*.cub) load when first drawn (VariantBodies.h), so their headers are no longer
                    // opened here at every start, which on a hard drive cost one seek each.
                    const auto leaf=path.filename().u8string();
                    if (leaf.compare(0,3,"vb-")!=0) {
                        std::ifstream file(path, std::ios::binary);
                        int dim[3] = {};
                        file.read(reinterpret_cast<char *>(dim), 12);
                        if(!file || !cube::voxel_payload::matches(dim[0],dim[1],dim[2],fs::file_size(path)))
                            throw std::runtime_error("Incorrect .cub dimensions or payload: " + path.string());
                    }
                    modelIds.emplace(id + "/" + logical, slot);
                    if (permanent.size()) models[slot-firstModel]=path.u8string();
                    else models.push_back(path.u8string());
                }
            }
            if (fs::exists(diskDir / "assets"))
                for (const auto &entry : fs::recursive_directory_iterator(diskDir / "assets"))
                    if (entry.is_regular_file())
                        assets[entry.path().lexically_relative(diskDir / "assets").lexically_normal()] = entry.path();
            if (!fs::exists(diskDir / "main.lua"))
                continue;
            mods.push_back(std::make_unique<Mod>(Mod {id, luaL_newstate()}));
            auto &mod = *mods.back();
            auto *L = mod.state;
            if (!L)
                throw std::bad_alloc();
            *static_cast<Mod **>(lua_getextraspace(L)) = &mod;
            luaL_openlibs(L);
            // 2.2.20 (FREEZE E): the callback watchdog (watchdog::hook does nothing outside a callback).
            lua_sethook(L, watchdog::hook, LUA_MASKCOUNT, watchdog::Instructions);
            const luaL_Reg api[] = {{"on", subscribe},    {"log", logLua},  {"set", setCreature},
                                    {"surface", surface}, {"block", block}, {"spawn", spawn},
                                    {"send", sendLua},    {"model", model}, {"define_item", defineItem},
                                    {"give", give}, {"arena_actor", arenaActor}, {"arena_standings", arenaStandings},
#ifndef CUBE_SERVER
                                    {"speak", nearbySpeech}, {"heard_rumors", heardRumors}, {"interaction_focus", interactionFocus}, {"interaction_hint", interactionHint}, {"escort_choice", escortChoice},
                                    {"binding", controlBinding}, {"text", drawText},   {"sound", sound}, {"music", music},
                                    {"notice", notice}, {"wisp", wispTo},
#endif
                                    {nullptr, nullptr}};
            luaL_newlib(L, api);
            if (luaL_dostring(L, NovaIds) != LUA_OK)
                throw std::runtime_error("Failed to load Alpha IDs");
            lua_setfield(L, -2, "ids");
            lua_pushstring(L, side);
            lua_setfield(L, -2, "side");
            lua_pushstring(L, id.c_str());
            lua_setfield(L, -2, "id");
            lua_pushstring(L, dir.generic_string().c_str());
            lua_setfield(L, -2, "root");
            auto storage = fs::path("nova") / "state" / side / id;
            fs::create_directories(storage);
            lua_pushstring(L, storage.generic_string().c_str());
            lua_setfield(L, -2, "storage");
            lua_pushboolean(L, checking());
            lua_setfield(L, -2, "checking");
            lua_setglobal(L, "nova");
            lua_getglobal(L, "package");
            lua_pushstring(L, (dir.generic_string() + "/?.lua;" + dir.generic_string() + "/?/init.lua").c_str());
            lua_setfield(L, -2, "path");
            lua_pushstring(L, (dir.generic_string() + "/?.dll").c_str());
            lua_setfield(L, -2, "cpath");
            lua_pop(L, 1);
            if (luaL_dofile(L, (dir / "main.lua").string().c_str()) != LUA_OK) {
                const char *error = lua_tostring(L, -1);
                throw std::runtime_error(id + ": " + (error ? error : "Lua initialization failed"));
            }
        }
        permanent.finish(activeOwners);
        registering = false;
        fire(Ready, 0, {});
        return true;
    } catch (const std::exception &e) {
        log(e.what());
#ifndef CUBE_SERVER
        // Started on its own, there is no launcher window to read the reason from.
        if (!_wgetenv(L"NOVA_PLAN") && !_wgetenv(L"NOVA_PLAYTEST_UI"))
            MessageBoxA(nullptr, e.what(), "Cube World Nova", MB_OK | MB_ICONERROR);
#else
        if (!_wgetenv(L"NOVA_PLAN")) fprintf(stderr, "Nova: %s\n", e.what());
#endif
        return false;
    }
}
bool active(Event event)
{
    return !handlers[event].empty();
}
bool loaded(const std::string &id)
{
    for (const auto &mod : mods)
        if (mod && mod->id == id)
            return true;
    return false;
}
double fire(Event event, double value, Context context, std::initializer_list<Field> fields,
            const std::string *recipient, const std::string *payload)
{
    if (!active(event))
        return value;
    // 2.2.17 (FREEZES F): one lock guards every mod's Lua state, and the zone generation thread holds it
    // through each zone's zone.generate handlers (a quest site's searches take tens of milliseconds). The
    // frame's creature.tick, fired for every creature, then waited. Every creature.tick handler refreshes
    // state that the next tick refreshes again (who the players are, a dynamic appearance, a pending
    // grant), so while another thread is in Lua that creature's tick is skipped for this frame instead.
    std::unique_lock<std::recursive_mutex> guard(vm, std::defer_lock);
    if (event == Step) {
        if (!guard.try_lock())
            return value;
    } else
        guard.lock();
    Context previous = current;
    Event prior = currentEvent;
    current = context;
    currentEvent = event;
    // 2.2.20 (FREEZE E): the whole fire is timed for the burst count; the main thread's hang entry names
    // the callback it is in (restored for a callback fired from inside another).
    const bool outermost = watchdog::depth++ == 0;
    const long long fired = watchdog::now();
    const bool mainThread = watchdog::onMain();
    auto &hang = cube::crash_guard::watchData();
    const char *hangEvent = mainThread ? hang.luaEvent.load() : nullptr;
    const char *hangMod = mainThread ? hang.luaMod.load() : nullptr;
    const DWORD hangSince = mainThread ? hang.luaSince.load() : 0;
    for (auto &h : handlers[event]) {
        if (h.off || (recipient && h.mod->id != *recipient))
            continue;
        // 2.2.17 (the player: "We dont need pvp anything"): the wollay-pvp arena panel is retired. Its
        // only key handler (F7 the Beacon Control panel, F8 join or leave a match) never hears a key,
        // so no player joins a match; its team relation, messages and saved standings stay intact.
        if (event == Key && h.mod->id == "wollay-pvp")
            continue;
        auto *L = h.mod->state;
        // 2.2.222 (polish, freezes): the hang watch names the callback from here, before its argument
        // table is built: the 2026-11-28 15 s hang stood in nova-lua.dll with no callback named, so the
        // time went to Lua outside lua_pcall (the allocations below run the collector's steps).
        if (mainThread)
            cube::crash_guard::luaNow(names[event], h.mod->id.c_str());
        lua_rawgeti(L, LUA_REGISTRYINDEX, h.ref);
        lua_createtable(L, 0, 20);
        auto set = [&](const Field &f) {
            if (auto i = std::get_if<long long>(&f.value))
                lua_pushinteger(L, *i);
            else if (auto d = std::get_if<double>(&f.value))
                lua_pushnumber(L, *d);
            else if (auto s = std::get_if<const char *>(&f.value))
                lua_pushstring(L, *s);
            else
                lua_pushlightuserdata(L, std::get<void *>(f.value));
            lua_setfield(L, -2, f.key);
        };
        set({"value", value});
        if (context.world) {
            set({"world", context.world});
            set({"seed", context.world->getSeed()});
            if (event==Tick) set({"world_name", context.world->getName().c_str()});
            set({"remote", int(context.world->m_client)});
        }
        if (context.zone)
            set({"zone", context.zone});
        if (context.game)
            set({"game", context.game});
        if (context.creature) {
            auto &c = *context.creature;
            auto &e = c.m_entityData;
            set({"creature", &c});
            set({"id", c.m_id});
            set({"race", e.race});
            set({"level", e.level});
            set({"hostility", e.hostilityType});
            set({"class", e.classType});
            set({"ability", e.currentAbility});
            set({"hp", e.hp});
            set({"mp", e.mp});
            set({"x", e.position[0].raw / 65536.0});
            set({"y", e.position[1].raw / 65536.0});
            set({"z", e.position[2].raw / 65536.0});
            lua_pushlstring(L, e.name, strnlen(e.name, sizeof(e.name)));
            lua_setfield(L, -2, "name");
            if (context.world)
                set({"local_player", int(context.world->m_localPlayer == &c)});
        }
        for (const auto &f : fields)
            set(f);
        if (payload) {
            lua_pushlstring(L, payload->data(), payload->size());
            lua_setfield(L, -2, "payload");
        }
        watchdog::Run run {names[event], &h.mod->id, watchdog::now(), watchdog::running};
        watchdog::running = &run;
        const int status = lua_pcall(L, 1, 1, 0);
        watchdog::running = run.outer;
        if (mainThread)
            cube::crash_guard::luaNow(hangEvent, hangMod, hangSince);
        const double took = watchdog::since(run.start);
        if (took >= watchdog::SlowMs)
            watchdog::slow(run, took, status != LUA_OK);
        if (status != LUA_OK && run.aborted) {
            // The watchdog's own error: the callback is abandoned (its result ignored) and the game goes on.
            const char *msg = lua_tostring(L, -1);
            log(h.mod->id + " in " + names[event] + ": " + (msg ? msg : "stopped by the watchdog"));
            lua_pop(L, 1);
            if (++h.aborts >= watchdog::AbortLimit) {
                h.off = true;
                const std::string what = h.mod->id + "'s " + names[event] + " handler was stopped " +
                                         std::to_string(h.aborts) + " times and is off for the rest of the session";
                log(what);
                watchdog::write(what);
            }
            continue;
        }
        if (status != LUA_OK ||
            (!lua_isnil(L, -1) && (lua_type(L, -1) != LUA_TNUMBER || !std::isfinite(lua_tonumber(L, -1))))) {
            const char *msg = lua_tostring(L, -1);
            const std::string what = h.mod->id + " in " + names[event] + ": " + (msg ? msg : "expected nil or finite number");
            log(what);
            // 2.2.17 (the player: "I tried to create a new world and my game crashed"; client.log ended with
            // lantern-vale's zone.generate error and nothing else): a zone generator's error leaves that
            // zone without the mod's additions and generation goes on (the error is logged above; the Lua
            // state is intact after lua_pcall). Any other event still stops the game, as the mod loader
            // always did (a mod's rules or protocol may be half applied), but now with the report in
            // nova\logs\crash.log and a dump instead of a silent ExitProcess(3).
            if (event == Zone) {
                lua_pop(L, 1);
                continue;
            }
            cube::crash_guard::fatal(("Nova mod error, the game was closed: " + what).c_str(), 3);
        }
        if (event != DamageApplied && !lua_isnil(L, -1))
            value = lua_tonumber(L, -1);
        lua_pop(L, 1);
    }
    --watchdog::depth;
    if (outermost)
        watchdog::burst(event, watchdog::since(fired));
    current = previous;
    currentEvent = prior;
    return value;
}
int teamRelation(cube::World &world, cube::Creature *a, cube::Creature *b)
{
    if (!a || !b || a==b || a->m_entityData.hostilityType!=cube::HostilityPlayer ||
        b->m_entityData.hostilityType!=cube::HostilityPlayer) return -1;
    if (cube::arena::dueling(a->m_id, b->m_id)) return 1; // patch 740: two travelers in a duel on the colosseum's sand
    if (!active(TeamRelation)) return -1;
    return int(fire(TeamRelation,-1,{&world},{{"first",a->m_id},{"second",b->m_id}}));
}
void damageApplied(cube::World &world, cube::Creature &target, const cube::HitPacket &hit, float hpBefore)
{
    const float hpAfter = target.m_entityData.hp;
    if (!active(DamageApplied) || !(hit.damage > 0 && hpBefore > hpAfter))
        return;

    const double lost = static_cast<double>(hpBefore) - hpAfter;
    fire(DamageApplied, lost, {&world, &target},
         {{"hp_before", hpBefore}, {"hp_after", hpAfter}, {"attacker", hit.attackerId},
          {"local_attacker", int(world.m_localPlayer && world.m_localPlayer->m_id == hit.attackerId)},
          {"hit_type", int(hit.hitType)}, {"critical", int(hit.critical)}});
}

void tick(cube::World *world, int ms, cube::ServerUpdates *outgoing)
{
    std::vector<std::pair<long long, Wire>> work;
    {
        std::lock_guard guard(linksLock);
        for (auto &[s, link] : links) {
            while (!link.incoming.empty()) {
                work.emplace_back(link.peer, std::move(link.incoming.front()));
                link.incoming.pop_front();
            }
        }
    }
    for (auto &[peer, msg] : work)
        fire(Message, 0, {world}, {{"peer", peer}}, &msg.mod, &msg.body);
    fire(Tick, ms, {world}, {{"updates", static_cast<void *>(outgoing)}});
}
#ifndef CUBE_SERVER
void hud(cube::GameController *game)
{
    if (!active(Hud) && !cube::controls::editing() && !cube::controls::guideVisible(game) && !cube::gamepad::keyboardShown())
        return;
    game->m_engine->beginWindowDrawing();
    fire(Hud, 0, {&game->m_world, game->m_player, nullptr, game},
         {{"device", game->m_device}, {"width", game->m_windowWidth}, {"height", game->m_windowHeight},
          {"skills_open",game->m_skillsOpen && !game->m_gameMenuOpen ? 1 : 0}});
    cube::controls::draw(game);
    cube::gamepad::drawKeyboard(*game); // 2.2.228: the controller's on-screen keyboard (Gamepad.h)
    game->m_engine->endWindowDrawing();
}
#endif
fs::path asset(const fs::path &name)
{
    auto it = assets.find(name.lexically_normal());
    return it == assets.end() ? name : it->second;
}
bool databaseAsset(const char *db, const std::string &key, unsigned char *&data, int &size)
{
    if (!db || assets.empty())
        return false;
    auto name = fs::path(db).filename();
    if (name != "data1.db" && name != "data2.db" && name != "data3.db" && name != "data4.db")
        return false;
    auto it = assets.find(fs::path("db") / name / key);
    if (it == assets.end())
        return false;
    std::ifstream in(it->second, std::ios::binary | std::ios::ate);
    auto n = in.tellg();
    if (n <= 0 || n > 64 * 1024 * 1024)
        return false;
    auto bytes = std::make_unique<unsigned char[]>(static_cast<size_t>(n));
    in.seekg(0);
    if (!in.read(reinterpret_cast<char *>(bytes.get()), n))
        return false;
    data = bytes.release();
    size = static_cast<int>(n);
    return true;
}
}
