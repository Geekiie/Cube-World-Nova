#pragma once
// 2.2.17 (the player: "can you replace the cube world logo in the main menu with a cube world nova logo"):
// the title screen's logo. Alpha's "cubeworld" node in start.plx (an encrypted plasma file) keeps its
// picture; Nova hides that node and draws its own picture instead, from zzz-nova-motion's assets:
// ui/nova-logo-1024.png and ui/nova-logo-512.png (1024 x 512 and 512 x 256 RGBA, made by
// notes2217/tools/ui_nova_logo.py: voxel "CUBE WORLD" in Alpha's blue over a gold "NOVA"). The
// smaller file is used while the logo is drawn 520 pixels wide or less, so linear filtering never
// shrinks a texture by more than half. Without the files (an unmodded asset set) Alpha's logo shows.
#include "cube/NovaSkin.h"
#include "Nova.h"
#include "plasma/Engine.h"
#include "plasma/Texture.h"
#include <filesystem>
#include <string>

namespace cube {
namespace nova_logo {

inline plasma::Texture *texture(plasma::Engine *engine, bool large)
{
    static plasma::Texture *loaded[2] = {nullptr, nullptr};
    static bool tried[2] = {false, false};
    const int i = large ? 1 : 0;
    if (!tried[i] && engine) {
        tried[i] = true;
        const std::filesystem::path file = nova::asset(large ? "ui/nova-logo-1024.png" : "ui/nova-logo-512.png");
        std::error_code error;
        if (std::filesystem::is_regular_file(file, error)) {
            loaded[i] = engine->loadImageTexture(file.wstring());
            if (loaded[i])
                loaded[i]->setFormat(plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_LINEAR,
                                                           plasma::TEXTURE_FILTER_LINEAR, plasma::TEXTURE_WRAP_NONE,
                                                           plasma::TEXTURE_WRAP_NONE));
        }
    }
    return loaded[i];
}
// Whether Nova's logo replaces Alpha's.
inline bool ready(plasma::Engine *engine) { return texture(engine, true) || texture(engine, false); }

// The logo's rectangle in window pixels above the start menu whose top is menuTop: centred, 2:1, at
// most 620 pixels wide at the menus' scale and 90% of the window, its foot 8 pixels over the menu.
inline skin::Rect place(int width, int height, float menuTop)
{
    const float k = ui_style::vanilla() ? alpha_layout::logoScale(float(width),float(height)) : skin::state().scale;
    float w = (std::min)(620.f * k, float(width) * .9f);
    const float room = menuTop - 8.f * k - 10.f;
    if (w * .5f > room) w = (std::max)(64.f, room * 2.f);
    return skin::Rect{std::floor((float(width) - w) * .5f), std::floor(menuTop - 8.f * k - w * .5f), w, w * .5f};
}

// Draws the logo (in window pixels); false when the pictures are missing.
inline bool draw(plasma::Engine *engine, int width, int height, float menuTop)
{
    const skin::Rect r = place(width, height, menuTop);
    plasma::Texture *picture = texture(engine, r.w > 520.f);
    if (!picture) picture = texture(engine, r.w <= 520.f);
    if (!picture) return false;
    skin::useEngine(engine);
    skin::image(picture, r.x, r.y, r.w, r.h, 1.f, true);
    return true;
}
}
}
