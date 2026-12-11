#pragma once
// Patch 733 (the player: "make a quest items category in the inventory so if there are ever any items relating
// to quests that you pick up, that's where they go. Make an icon for it that fits the style of the other
// ones"). The bag's fifth tab holds every quest item (Inventory.h itemTab). Its icon is drawn here the way
// NovaMenuBar.h draws Nova's menu icons, in the tab icons' own style: one object, flat fills with one
// darker shade, a one-pixel black edge and a one-pixel white rim. It is a gold key.
#include "cube/NovaMenuBar.h"
#include "cube/Inventory.h"

namespace cube { namespace quest_tab {
inline plasma::Texture *texture(plasma::Engine *engine)
{
    static const char *const rows[menu_bar::IconSize] = {
        "................",
        ".....WWWWWW.....",
        "....W######W....",
        "...W#GGGGGG#W...",
        "...W#GG##GG#W...",
        "...W#GG##GG#W...",
        "...W#gGGGGg#W...",
        "....W##GG##W....",
        ".....W#GG#WWW...",
        ".....W#GG###W...",
        ".....W#GGGG#W...",
        ".....W#GG##WW...",
        ".....W#GG###W...",
        ".....W#GGgg#W...",
        ".....W######W...",
        "......WWWWWW...."
    };
    unsigned char pixels[menu_bar::IconSize * menu_bar::IconSize * 4];
    for (int y = 0; y < menu_bar::IconSize; ++y)
        for (int x = 0; x < menu_bar::IconSize; ++x)
            menu_bar::colour(rows[y][x], pixels + 4 * (y * menu_bar::IconSize + x));
    return engine->createTexture(menu_bar::IconSize, menu_bar::IconSize, pixels,
                                 plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                       plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_NONE,
                                                       plasma::TEXTURE_WRAP_NONE),
                                 L"", false);
}
// A bag saved before the tab existed keeps its quest items among the other items: they move across once.
inline void gather(Inventory &bag)
{
    if (int(bag.m_inventoryTabs.size()) <= InventoryTabQuest) return;
    for (auto &stack : bag.m_inventoryTabs[InventoryTabGeneral]) {
        if (stack.quantity <= 0 || stack.item.category != ItemCategoryQuestItem) continue;
        bag.stowStack(stack, InventoryTabQuest);
        stack = ItemStack();
    }
}
} }
