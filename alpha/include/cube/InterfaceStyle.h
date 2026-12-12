#pragma once
// Patch 757 (the player, 12 December 2026: "add an option in the settings that allows people to switch to the
// original cube world vanilla ui ... remake all the new ui and menus to be as close as possible to the
// original cube world vanilla ui"): the look of the menus, chosen in Options (General > Interface).
// 0 Nova: the slate cards of NovaSkin.h, the default. 1 Vanilla: Alpha's own look on every menu, Nova's
// new screens included: black glass windows inside a white frame with a black outer edge and notched
// corners, white lettering, green for the chosen tab, cyan under the pointer, light edit fields with
// black typing, and none of Nova's small animations (no breathing rims, wobbling icons, sheens).
// options.cfg keeps it as "interfaceStyle"; NOVA_INTERFACE=vanilla (or nova) in the environment
// overrides the file, for test runs that must not touch a player's options.
//
// A small header of its own, so that Options.h (included everywhere) stays untouched.
#include <cstdlib>
#include <cstring>

namespace cube {
namespace ui_style {
enum Look { Nova = 0, Vanilla = 1, LookCount = 2 };
inline int &chosen()
{
    static int look = Nova;
    return look;
}
inline bool vanilla() { return chosen() == Vanilla; }
inline void choose(int look) { chosen() = look == Vanilla ? Vanilla : Nova; }
// The environment's override, if any: -1 when NOVA_INTERFACE is not set.
inline int forced()
{
    const char *v = std::getenv("NOVA_INTERFACE");
    if (!v || !*v) return -1;
    if (!std::strcmp(v, "vanilla") || !std::strcmp(v, "1")) return Vanilla;
    return Nova;
}
inline const wchar_t *name(int look) { return look == Vanilla ? L"Vanilla" : L"Nova"; }

// Vanilla's colour for one of Nova's own. Nova's menus are drawn in cool slate: blue-grey tones of low
// saturation. Under the vanilla look such a tone loses its blue: a dark one becomes Alpha's black glass
// (a little more see-through), a light one Alpha's white. Saturated colours (rarity, gold, health, the
// hover cyan, the warm forge) and colours already neutral are kept as they are. Used for the menus'
// quads and lettering, so the screens that write their own colours follow the look too.
inline void recolour(float &r, float &g, float &b, float &a)
{
    const float mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const float mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    if (mx <= .001f) return;
    const float saturation = (mx - mn) / mx;
    if (saturation < .03f || saturation > .42f) return;
    if (b < r || b + .02f < g) return; // warm or green: not slate
    if (mx < .5f) {
        const float v = (.30f * r + .59f * g + .11f * b) * .45f;
        r = g = b = v;
        a *= .80f;
    } else {
        const float v = .35f + mx * .70f;
        r = g = b = v > 1.f ? 1.f : v;
    }
}
}
}
