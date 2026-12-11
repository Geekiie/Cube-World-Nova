#include "Nova.h"
#include "NovaIds.h"
#include "cube/World.h"
#include "cube/Creature.h"
#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/SpriteIds.h"
#ifndef CUBE_SERVER
#include "cube/GameController.h"
#include "cube/Audio.h"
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
    auto it = modelIds.find(owner(L).id + "/" + file);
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
static int give(lua_State *L)
{
    auto *creature = writable(L);
    const char *key = luaL_checkstring(L, 1);
    int count = integer(L, 2, 1, 999);
    unsigned hash = itemKey(key);
    auto it = items.find(hash);
    if (it == items.end() || it->second.key != key)
        return luaL_error(L, "Unknown item key");
    cube::Item item;
    item.category = cube::ItemCategoryConsumable;
    item.id = 255;
    item.modifier = hash;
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
    game->m_engine->getFontEngine()->renderText(L"resource1.dat", wide, 0, 3, x, y, size, 0, white, clear, clear, 0,
                                                game->m_windowWidth, true);
    return 0;
}
static int sound(lua_State *L)
{
    auto *audio = client(L)->m_audio;
    const char *key = luaL_checkstring(L, 1);
    float volume = static_cast<float>(luaL_optnumber(L, 2, 1));
    int id = audio->soundId(key);
    if (id)
        audio->play(id, volume, 0, 1, false);
    lua_pushboolean(L, id != 0);
    return 1;
}
static int music(lua_State *L)
{
    auto *audio = client(L)->m_audio;
    const char *path = luaL_checkstring(L, 1);
    lua_pushboolean(L, audio->playMusic("mods/" + owner(L).id + "/" + path, "", lua_toboolean(L, 2) != 0));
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
        if (!planFile)
            throw std::runtime_error("Start Cube World with the Nova launcher.");
        std::ifstream plan {fs::path(planFile)};
        if (!std::getline(plan, digest) || digest.size() != 64 ||
            digest.find_first_not_of("0123456789abcdef") != std::string::npos)
            throw std::runtime_error("Invalid launcher plan");
        log(std::string(side) + " pack " + digest);
        std::string id;
        while (std::getline(plan, id)) {
            if (id.empty() || id.size() > IdLimit ||
                id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789._-") != std::string::npos || id == "." ||
                id == "..")
                throw std::runtime_error("Invalid mod directory");
            fs::path dir = fs::path("mods") / id;
            if (fs::exists(dir / "models")) {
                std::vector<fs::path> sorted;
                for (auto &f : fs::recursive_directory_iterator(dir / "models"))
                    if (f.is_regular_file() && f.path().extension() == ".cub")
                        sorted.push_back(f.path());
                std::sort(sorted.begin(), sorted.end());
                for (const auto &path : sorted) {
                    int slot = cube::SpriteCloud02 + 1 + static_cast<int>(models.size());
                    if (slot > 32767)
                        throw std::runtime_error("Model IDs exceed the Alpha appearance field");
                    std::ifstream file(path, std::ios::binary);
                    int dim[3] = {};
                    file.read(reinterpret_cast<char *>(dim), 12);
                    long long voxels = 1;
                    for (int n : dim) {
                        if (n <= 0 || n > 32767 || (voxels *= n) > 32000000)
                            throw std::runtime_error("Invalid .cub dimensions: " + path.string());
                    }
                    if (fs::file_size(path) != 12 + 3 * voxels)
                        throw std::runtime_error("Incorrect .cub size: " + path.string());
                    modelIds.emplace(id + "/" + path.lexically_relative(dir / "models").generic_string(), slot);
                    models.push_back(path.string());
                }
            }
            if (fs::exists(dir / "assets"))
                for (const auto &entry : fs::recursive_directory_iterator(dir / "assets"))
                    if (entry.is_regular_file())
                        assets[entry.path().lexically_relative(dir / "assets").lexically_normal()] = entry.path();
            if (!fs::exists(dir / "main.lua"))
                continue;
            mods.push_back(std::make_unique<Mod>(Mod {id, luaL_newstate()}));
            auto &mod = *mods.back();
            auto *L = mod.state;
            if (!L)
                throw std::bad_alloc();
            *static_cast<Mod **>(lua_getextraspace(L)) = &mod;
            luaL_openlibs(L);
            const luaL_Reg api[] = {{"on", subscribe},    {"log", logLua},  {"set", setCreature},
                                    {"surface", surface}, {"block", block}, {"spawn", spawn},
                                    {"send", sendLua},    {"model", model}, {"define_item", defineItem},
                                    {"give", give},
#ifndef CUBE_SERVER
                                    {"text", drawText},   {"sound", sound}, {"music", music},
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
        registering = false;
        fire(Ready, 0, {});
        return true;
    } catch (const std::exception &e) {
        log(e.what());
        return false;
    }
}
bool active(Event event)
{
    return !handlers[event].empty();
}
double fire(Event event, double value, Context context, std::initializer_list<Field> fields,
            const std::string *recipient, const std::string *payload)
{
    if (!active(event))
        return value;
    std::lock_guard guard(vm);
    Context previous = current;
    Event prior = currentEvent;
    current = context;
    currentEvent = event;
    for (const auto &h : handlers[event]) {
        if (recipient && h.mod->id != *recipient)
            continue;
        auto *L = h.mod->state;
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
        if (lua_pcall(L, 1, 1, 0) != LUA_OK ||
            (!lua_isnil(L, -1) && (lua_type(L, -1) != LUA_TNUMBER || !std::isfinite(lua_tonumber(L, -1))))) {
            const char *msg = lua_tostring(L, -1);
            log(h.mod->id + " in " + names[event] + ": " + (msg ? msg : "expected nil or finite number"));
            ExitProcess(3);
        }
        if (!lua_isnil(L, -1))
            value = lua_tonumber(L, -1);
        lua_pop(L, 1);
    }
    current = previous;
    currentEvent = prior;
    return value;
}
void tick(cube::World *world, int ms)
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
    fire(Tick, ms, {world});
}
#ifndef CUBE_SERVER
void hud(cube::GameController *game)
{
    if (!active(Hud))
        return;
    game->m_engine->beginWindowDrawing();
    fire(Hud, 0, {&game->m_world, game->m_player, nullptr, game},
         {{"device", game->m_device}, {"width", game->m_windowWidth}, {"height", game->m_windowHeight}});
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
