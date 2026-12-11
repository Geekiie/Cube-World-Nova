// Disposable test module. Operates on the temporary client's existing local player.
#include <winsock2.h>
#include "cube/GameController.h"
#include "cube/Creature.h"
#include "cube/SpriteManager.h"
#include "lua.hpp"

static int join(lua_State *L)
{
    auto *game = static_cast<cube::GameController *>(lua_touserdata(L, 1));
    game->connect("127.0.0.1");
    lua_pushboolean(L, game->m_connected);
    return 1;
}
static int quit(lua_State *L)
{
    auto *game = static_cast<cube::GameController *>(lua_touserdata(L, 1));
    game->m_quit = true;
    return 0;
}
static int useTestItem(lua_State *L)
{
    auto *game = static_cast<cube::GameController *>(lua_touserdata(L, 1));
    if (game->m_player->maxHP() != 321.0f)
        return luaL_error(L, "stat.max_hp did not reach the engine");
    for (auto &tab : game->m_player->m_inventory.m_inventoryTabs) {
        for (auto &stack : tab) {
            if (stack.quantity && game->m_world.createItemName(stack.item) == L"Test Lantern") {
                if (!game->m_world.m_spriteManager.itemSprite(&stack.item))
                    return luaL_error(L, "missing registered sprite");
                game->useItem(&stack);
                lua_pushboolean(L, game->m_player->m_entityData.sprintTime == 5000);
                return 1;
            }
        }
    }
    lua_pushboolean(L, 0);
    return 1;
}
extern "C" int luaopen_probe(lua_State *L)
{
    luaL_Reg api[] = {{"join", join}, {"quit", quit}, {"use_item", useTestItem}, {nullptr, nullptr}};
    luaL_newlib(L, api);
    return 1;
}
