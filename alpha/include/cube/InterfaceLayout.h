#pragma once
#include <algorithm>

namespace cube::alpha_layout {
// Coordinates are in window pixels. Scale only the open spread to the
// seven equipment rows. Dialogs, the title and the book use full height.
inline float menuScale(float w, float h)
{
    return std::clamp((std::min)((w - 24.f) / 936.f, (h - 24.f) / 628.f), .25f, 3.f);
}
constexpr float BagWidth = 400.f, BagHeight = 300.f, SlotPitch = 56.f;
constexpr float EquipmentTop = BagHeight + 10.f;
constexpr float SpreadHeight = EquipmentTop + 7 * SlotPitch;
struct Spread {
    float scale, top, bagX, side;
};
inline Spread spread(float w, float h, float leftWidth, bool nativeWidth = false)
{
    const float bottom = (std::min)(112.f, h * .18f);
    // Cells are stored as integer pixels. Snap the whole spread once so
    // rounding eight separate 40-unit squares cannot cover the scrollbar.
    const float fit = (std::min)({menuScale(w,h), (h - bottom - 8.f) / (48.f + SpreadHeight),
                                (w - 24.f) / (leftWidth + 10.f + BagWidth)});
    const float k = (std::max)(1, int(fit*40.f))/40.f;
    // The identifier and adapter keep their native, unscaled dimensions.
    const float sideWidth = (nativeWidth ? leftWidth : leftWidth*k) + 10.f*k;
    const float x = (std::max)((w - BagWidth*k)*.5f, 12.f + sideWidth);
    const float top = std::clamp(h*.5f - BagHeight*k, 48.f*k, h - bottom - SpreadHeight*k);
    return {k, top, x, x - sideWidth};
}
inline float tierPitch(float height, float k, int rows, bool banner)
{
    // Leave space for a refund/specialization notice, tier badges and the
    // larger ultimate icon. Use this same pitch for clicks and rendering.
    return (std::min)(70.f*k, (height - (banner ? 100.f : 70.f)*k) / (float(rows) - .35f));
}
struct Journal {
    float width, height, detailInset;
};
inline Journal journal(float w, float h, float k, int count, bool compact)
{
    const bool empty = compact && !count;
    const float width = (std::min)((empty ? 460.f : 720.f)*k, w - 24.f);
    const float height = empty ? 208.f*k : 112.f*k + (std::max)(350.f*k, count*52.f*k);
    const float list = (std::min)(250.f*k, width*.38f);
    return {width, (std::min)(h-24.f,height), empty ? 14.f*k : 28.f*k+list};
}
}
