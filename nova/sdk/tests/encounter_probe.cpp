// Client driver for the disposable encounter test. The installed mods still own
// the encounter, animation, rendering, damage reporting and network decisions.
#include <winsock2.h>
#include <d3d9.h>
#include <cmath>
#include <cstring>
#include <fstream>
#include <memory>
#include <vector>
#include "cube/Creature.h"
#include "cube/Field.h"
#include "cube/GameController.h"
#include "cube/ServerUpdates.h"
#include "plasma/Node.h"
#include "lua.hpp"

using cube::GameController;
using cube::Fixed;
using plasma::Vector;

static GameController *controller(lua_State *L)
{
    return static_cast<GameController *>(lua_touserdata(L, 1));
}

static int join(lua_State *L)
{
    auto *game = controller(L);
    game->connect("127.0.0.1");
    std::wstring error = game->m_connectionErrorNode->getText();
    std::string message;
    for (wchar_t c : error) message += c < 128 ? static_cast<char>(c) : '?';
    lua_pushboolean(L, game->m_connected);
    lua_pushlstring(L, message.data(), message.size());
    lua_pushboolean(L, game->m_connectScreen->isVisible());
    return 3;
}

static int observe(lua_State *L)
{
    auto *game = controller(L);
    auto &world = game->m_world;
    if (!game->m_connected || world.getName().rfind("online_", 0) != 0)
        return 0;
    game->m_startScreen->setVisible(false);
    game->m_connectScreen->setVisible(false);
    game->m_worldListScreen->setVisible(false);
    game->m_characterListScreen->setVisible(false);
    game->m_characterCreationScreen->setVisible(false);
    game->m_worldCreationScreen->setVisible(false);

    auto &spawn = world.spawnPoint();
    int x = static_cast<int>(spawn[0]) + 6;
    int y = static_cast<int>(spawn[1]) + 2;
    auto *field = world.getField(x, y);
    if (!field)
        return 0;
    Vector<3, Fixed> center(x + 0.5, y + 0.5, field->m_baseZ + field->m_size);
    long long warden = 0;
    for (const auto &[id, creature] : world.m_creatures) {
        if (creature && std::strncmp(creature->m_entityData.name, "Lantern Warden",
                                     sizeof(creature->m_entityData.name)) == 0 &&
            creature->m_entityData.hp > 0) {
            center = creature->m_entityData.position;
            warden = id;
            break;
        }
    }

    // Stand off to the side so the observer does not hide the Warden.
    auto *player = game->m_player;
    Vector<3, Fixed> spot = center;
    spot[0] += Fixed(player->m_id % 2 ? 2.5 : -2.5);
    spot[1] += Fixed(1.0);
    spot[2] += Fixed(0.15);
    auto offset = Vector<3, float>(player->m_entityData.position - spot);
    if (offset.squaredLength() > 1.75f && player->m_entityData.hp > 0) {
        player->m_entityData.position = spot;
        player->m_drawnPosition = spot;
        player->m_entityData.velocity = Vector<3, float>(0, 0, 0);
    }
    game->m_cameraFocus = center;
    game->m_cameraFocus[2] += Fixed(1.4);
    game->m_targetCameraRotation = Vector<3, float>(114.0f, 0.0f, 0.0f);
    game->m_cameraRotation = game->m_targetCameraRotation;
    game->m_cameraDistance = 11.0f;
    game->m_targetCameraDistance = 11.0f;
    lua_pushinteger(L, player->m_id);
    lua_pushinteger(L, warden);
    lua_pushboolean(L, !game->m_waitNode->isVisible());
    lua_pushnumber(L, player->m_entityData.hp);
    return 4;
}

static int damage(lua_State *L)
{
    auto *game = controller(L);
    auto *target = game->m_player;
    // A near-defeated disposable character makes an overkill hit distinguish
    // the packet's requested damage from actual health removed.
    target->m_entityData.hp = static_cast<float>(luaL_checknumber(L, 3));
    cube::HitPacket hit;
    hit.attackerId = 0;
    hit.targetId = target->m_id;
    hit.damage = static_cast<float>(luaL_checknumber(L, 2));
    hit.position = target->m_entityData.position;
    cube::ServerUpdates updates;
    std::set<cube::Zone *> changedZones;
    auto before = target->m_entityData.hp;
    game->m_world.applyHit(hit, &updates, &changedZones);
    lua_pushnumber(L, before);
    lua_pushnumber(L, target->m_entityData.hp);
    return 2;
}

static int status(lua_State *L)
{
    auto *g = controller(L);
    lua_pushstring(L, g->m_world.getName().c_str());
    lua_pushnumber(L, g->m_loadedMeshRadius);
    lua_pushinteger(L, g->m_world.m_creatures.size());
    lua_pushinteger(L, g->m_player->m_entityData.position[0].raw / 65536);
    lua_pushinteger(L, g->m_player->m_entityData.position[1].raw / 65536);
    lua_pushinteger(L, g->m_player->m_entityData.position[2].raw / 65536);
    return 6;
}

struct ReleaseSurface {
    void operator()(IDirect3DSurface9 *surface) const { if (surface) surface->Release(); }
};

// Capture only this game's render target. The disposable installation
// explicitly uses a non-multisampled 32-bit windowed backbuffer.
static int capture(lua_State *L)
{
    auto *device = controller(L)->m_device;
    const char *path = luaL_checkstring(L, 2);
    IDirect3DSurface9 *render = nullptr;
    if (FAILED(device->GetRenderTarget(0, &render)))
        return luaL_error(L, "Cannot read game render target");
    std::unique_ptr<IDirect3DSurface9, ReleaseSurface> source(render);
    D3DSURFACE_DESC desc{};
    if (FAILED(render->GetDesc(&desc)) ||
        (desc.Format != D3DFMT_X8R8G8B8 && desc.Format != D3DFMT_A8R8G8B8)) {
        lua_pushnil(L);
        lua_pushliteral(L, "Unsupported capture format");
        return 2;
    }
    IDirect3DSurface9 *backing = nullptr;
    auto hr = device->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format,
                                                   D3DPOOL_SYSTEMMEM, &backing, nullptr);
    std::unique_ptr<IDirect3DSurface9, ReleaseSurface> pixels(backing);
    if (SUCCEEDED(hr)) hr = device->GetRenderTargetData(render, backing);
    D3DLOCKED_RECT lock{};
    if (SUCCEEDED(hr)) hr = backing->LockRect(&lock, nullptr, D3DLOCK_READONLY);
    if (FAILED(hr)) {
        lua_pushnil(L);
        lua_pushinteger(L, hr);
        return 2;
    }
    std::ofstream file(path, std::ios::binary);
    file << "P6\n" << desc.Width << ' ' << desc.Height << "\n255\n";
    std::vector<char> row(desc.Width * 3);
    for (unsigned y = 0; y < desc.Height; ++y) {
        auto *bgr = static_cast<const unsigned char *>(lock.pBits) + y * lock.Pitch;
        for (unsigned x = 0; x < desc.Width; ++x) {
            row[3*x] = bgr[4*x+2];
            row[3*x+1] = bgr[4*x+1];
            row[3*x+2] = bgr[4*x];
        }
        file.write(row.data(), row.size());
    }
    backing->UnlockRect();
    file.close();
    lua_pushboolean(L, !file.fail());
    return 1;
}

static int quit(lua_State *L)
{
    controller(L)->m_quit = true;
    return 0;
}

extern "C" int luaopen_encounter_probe(lua_State *L)
{
    luaL_Reg api[] = {{"join", join}, {"observe", observe}, {"damage", damage},
                      {"capture", capture}, {"status", status}, {"quit", quit}, {nullptr, nullptr}};
    luaL_newlib(L, api);
    return 1;
}
