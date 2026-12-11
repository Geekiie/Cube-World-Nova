// Bridge to Alpha's saved world, generated NPCs and network-owned player entities.
// Lua owns the encounter rules, version migration and network protocol.
#include <winsock2.h>
#include "cube/World.h"
#include "cube/Behavior.h"
#include "cube/CreatureIds.h"
#include "cube/Spawn.h"
#include "cube/WollayLands.h"
#if __has_include("cube/NovaPostDamage.h")
#include "cube/NovaPostDamage.h"
#include "cube/HitPacket.h"
#endif
#include "lua.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

namespace {
const std::string saveKey("nova/lantern-vale/encounter");

cube::World *world(lua_State *L) {
    return static_cast<cube::World *>(lua_touserdata(L, 1));
}

int identity(lua_State *L) {
    auto *w = world(L);
    if (w->m_client || w->getName().empty() || !w->m_database.isOpen()) return 0;
    lua_pushstring(L, w->getName().c_str());
    return 1;
}

int landmark(lua_State *L) {
    auto *w = world(L);
    if (w->m_livingGeography) {
        const unsigned site=cube::wollay::landHash(w->m_generationSeed,61,83);
        lua_pushinteger(L,cube::wollay::StarterX + ((site&1) ? 19 : -19));
        lua_pushinteger(L,cube::wollay::StarterY - 340 - int(site%64));
        return 2;
    }
    auto &spawn = w->spawnPoint();
    lua_pushinteger(L, static_cast<int>(spawn[0]) + 6);
    lua_pushinteger(L, static_cast<int>(spawn[1]) + 2);
    return 2;
}

class KeepWatch final : public cube::Behavior {
public:
    bool Update(cube::Creature *creature, cube::World *, int, cube::ServerUpdates *) override {
        auto &e = creature->m_entityData;
        e.acceleration[0] = e.acceleration[1] = 0;
        e.velocity[0] = e.velocity[1] = 0;
        e.position[0] = e.origin[0];
        e.position[1] = e.origin[1];
        return true;
    }
    cube::Behavior *clone() override { return new KeepWatch; }
};

int guard(lua_State *L) {
    auto *zone = static_cast<cube::Zone *>(lua_touserdata(L, 1));
    if (zone->m_spawns.empty()) return luaL_error(L, "missing Warden spawn");
    auto *spawn = zone->m_spawns.back();
    if (strcmp(spawn->name, "Lantern Warden") != 0 || spawn->m_behavior)
        return luaL_error(L, "unexpected Warden spawn");
    spawn->position[0] += 0.5f;
    spawn->position[1] += 0.5f;
    spawn->spawnRadius = 256;
    spawn->questZone[2] = 0x56414c45;
    spawn->m_behavior = new KeepWatch;
    return 0;
}

int load(lua_State *L) {
    auto *w = world(L);
    if (w->m_client || w->getName().empty() || !w->m_database.isOpen())
        return luaL_error(L, "world save unavailable");
    unsigned char *data = nullptr;
    int size = 0;
    if (!w->m_database.read(saveKey, data, size)) return 0;
    std::unique_ptr<unsigned char[]> copy(data);
    lua_pushlstring(L, reinterpret_cast<const char *>(data), size);
    return 1;
}

int save(lua_State *L) {
    auto *w = world(L);
    size_t size = 0;
    const char *record = luaL_checklstring(L, 2, &size);
    if (w->m_client || w->getName().empty() || !w->m_database.isOpen() || size > 4096 ||
        !w->m_database.write(saveKey, record, static_cast<int>(size)))
        return luaL_error(L, "encounter checkpoint write failed");
    unsigned char *data = nullptr;
    int bytes = 0;
    const bool found = w->m_database.read(saveKey, data, bytes);
    bool matches = found && static_cast<size_t>(bytes) == size && memcmp(data, record, size) == 0;
    delete[] data;
    if (!matches) return luaL_error(L, "encounter checkpoint readback failed");
    return 0;
}

double blocks(cube::Fixed coordinate) { return coordinate.raw / 65536.0; }

int warden(lua_State *L) {
    auto *w = world(L);
    if (w->m_client) return 0;
    const auto isWarden = [](cube::Creature *c) {
        return c && c->m_entityData.hostilityType == cube::HostilityEnemy &&
               c->m_entityData.hp > 0 && !strncmp(c->m_entityData.name, "Lantern Warden", 16);
    };
    auto *c = w->creatureByID(luaL_optinteger(L, 2, 0));
    if (!isWarden(c)) {
        c = nullptr;
        for (const auto &entry : w->m_creatures)
            if (isWarden(entry.second)) { c = entry.second; break; }
    }
    if (!c) return 0;
    lua_pushinteger(L, c->m_id);
    for (int i = 0; i < 3; ++i) lua_pushnumber(L, blocks(c->m_entityData.origin[i]));
    return 4;
}

// A cylinder matches the ground marker. The vertical limit excludes unrelated floors.
int targets(lua_State *L) {
    auto *w = world(L);
    if (w->m_client) return luaL_error(L, "encounter authority required");
    double x = luaL_checknumber(L, 2), y = luaL_checknumber(L, 3), z = luaL_checknumber(L, 4);
    double radius = luaL_checknumber(L, 5);
    lua_newtable(L);
    int index = 0;
    for (const auto &[id, c] : w->m_creatures) {
        if (!c || c->m_entityData.hostilityType != cube::HostilityPlayer || !(c->m_entityData.hp > 0)) continue;
        auto &p = c->m_entityData.position;
        double dx = blocks(p[0]) - x, dy = blocks(p[1]) - y;
        if (dx * dx + dy * dy > radius * radius || std::abs(blocks(p[2]) - z) > 5.0) continue;
        lua_pushinteger(L, id);
        lua_rawseti(L, -2, ++index);
    }
    return 1;
}

void applyStrikeHealth(cube::World &world, cube::Creature &target, float hpAfter, long long attacker) {
    const float before = target.m_entityData.hp;
    target.m_entityData.hp = hpAfter;
#if __has_include("cube/NovaPostDamage.h")
    if (before > hpAfter) {
        cube::HitPacket hit;
        hit.attackerId = attacker;
        hit.targetId = target.m_id;
        hit.position = target.m_entityData.position;
        hit.damage = before - hpAfter;
        nova::damageApplied(world, target, hit, before);
    }
#endif
}

int strike(lua_State *L) {
    auto *w = world(L);
    auto *target = w->creatureByID(luaL_checkinteger(L, 2));
    float amount = static_cast<float>(luaL_checknumber(L, 3));
    const long long attacker = luaL_checkinteger(L, 4);
    if (w->m_client || !target || target->m_entityData.hostilityType != cube::HostilityPlayer ||
        !(target->m_entityData.hp > 0) || !(amount >= 0)) return 0;
    const float hp = std::max(0.0f, target->m_entityData.hp - amount);
    applyStrikeHealth(*w, *target, hp, attacker);
    lua_pushnumber(L, hp);
    return 1;
}

int receiveHealth(lua_State *L) {
    auto *w = world(L);
    auto *player = w->m_localPlayer;
    if (w->m_client && player && player->m_id == luaL_checkinteger(L, 2)) {
        double hp = luaL_checknumber(L, 3);
        const long long attacker = luaL_checkinteger(L, 4);
        if (std::isfinite(hp) && hp >= 0) {
            applyStrikeHealth(*w, *player, static_cast<float>(hp), attacker);
            lua_pushboolean(L, true);
            return 1;
        }
    }
    return 0;
}

int capHealth(lua_State *L) {
    auto *w = world(L);
    auto *c = w->creatureByID(luaL_checkinteger(L, 2));
    const float hp = static_cast<float>(luaL_checknumber(L, 3));
    if (!w->m_client && c && c->m_entityData.hostilityType == cube::HostilityPlayer)
        c->m_entityData.hp = std::min(c->m_entityData.hp, hp);
    return 0;
}
}

#ifdef CUBE_SERVER
extern "C" __declspec(dllexport) int luaopen_vale_server(lua_State *L) {
#else
extern "C" __declspec(dllexport) int luaopen_vale_client(lua_State *L) {
#endif
    const luaL_Reg api[] = {{"identity", identity}, {"landmark", landmark}, {"guard", guard},
        {"load", load}, {"save", save}, {"warden", warden}, {"targets", targets}, {"strike", strike},
        {"receive_health", receiveHealth}, {"cap_health", capHealth}, {nullptr, nullptr}};
    luaL_newlib(L, api);
    return 1;
}
