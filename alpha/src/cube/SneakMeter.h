#pragma once
#include <algorithm>
#include <cmath>
namespace cube::sneak_meter {
// A full bar lasts at least 12 seconds walking in the open. Shadow and a
// low stance let you advance without losing all the cover you built.
inline float advance(float value, float skill, bool crawl, float light, float vx, float vy, int ms) {
    const float lit = std::clamp(light, 0.f, 1.f);
    const float pace = std::clamp(std::hypot(vx, vy) / (crawl ? 3.f : 5.f), 0.f, 1.f);
    const float still = (.36f + .19f * skill) * (1.f - .56f * lit);
    const float step = (.052f + .025f * skill) * (1.f - lit)
                     - .08f * lit * (1.f - skill) * (crawl ? .22f : 1.f);
    return std::clamp(value + (still + (step - still) * pace) * (ms * .001f), 0.f, 1.f);
}
}
