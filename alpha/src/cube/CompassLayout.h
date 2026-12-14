#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace cube::compass {
constexpr float span = 150.f; // degrees visible across the strip
constexpr float half = span * .5f;

inline float wrap(float degrees) {
    return degrees - 360.f * std::floor((degrees + 180.f) / 360.f);
}
// The camera looks down -Y at yaw zero. Alpha names +Y north and +X east.
inline float heading(float yaw) { return wrap(180.f - yaw); }
inline float bearing(float east, float north) {
    return std::atan2(east, north) * 57.29577951f;
}
inline int width(int screen) {
    return (std::min)((std::max)(180, screen - 504), (std::clamp)(screen * 27 / 100, 284, 760)) & ~1;
}
struct Position { int x, y; };
// Portrait and health bar use one placement. Keep the middle of row one clear.
// Rows below the compass can use the rest of the space left of the minimap.
inline Position party(int screen, int member, int columns, bool vanilla) {
    const int space = (screen - width(screen)) / 2;
    const int first = vanilla ? columns : (std::clamp)((space - 244) / 220, 0, columns);
    if (member < first) return {270 + member * 220, 45};
    const int rowWidth = vanilla ? columns : (std::max)(1, (screen - 640) / 220);
    const int next = member - first;
    const int below = vanilla ? 125 : screen < 684 ? 248 : 39 + (std::clamp)(screen / 15, 111, 185);
    return {270 + next % rowWidth * 220, below + next / rowWidth * 80};
}

constexpr int layerCount=5;
struct Health { int left; float fill; };
inline Health layers(float hp,float maximum) {
    if(!(hp>0.f) || !(maximum>0.f) || !std::isfinite(hp) || !std::isfinite(maximum))return {};
    const float units=(std::min)(1.f,hp/maximum)*layerCount;
    const int left=(std::max)(1,int(std::ceil(units)));
    return {left,units-(left-1)};
}

enum class Kind { Quest, Ready, Player, Ally, Down };
struct Pin {
    Kind kind;
    float angle, distance;
    int source;
    int group = 1;
    bool party() const {return kind != Kind::Quest && kind != Kind::Ready;}
    int edge() const {return angle < -half ? -1 : angle > half ? 1 : 0;}
    float offset(float reach) const {
        return edge() ? float(edge()) * reach : angle / half * (reach - 17.f);
    }
};
// Sort before merging so headings near the cursor and the closest targets
// are retained. Keep party and journal marks in separate vertical lanes.
inline void arrange(std::vector<Pin> &pins, float reach, float size) {
    std::stable_sort(pins.begin(),pins.end(),[](const Pin &a,const Pin &b) {
        if (a.edge() != 0 && b.edge() == 0) return false;
        if (b.edge() != 0 && a.edge() == 0) return true;
        if ((a.kind == Kind::Down) != (b.kind == Kind::Down)) return a.kind == Kind::Down;
        if (std::abs(a.angle) != std::abs(b.angle)) return std::abs(a.angle) < std::abs(b.angle);
        return a.distance < b.distance;
    });
    size_t n = 0;
    for (const Pin &pin : pins) {
        size_t i = 0;
        for (; i < n; ++i) {
            auto &prior = pins[i];
            if (prior.party() != pin.party() || prior.edge() != pin.edge()) continue;
            if (std::abs(prior.offset(reach) - pin.offset(reach)) >= size) continue;
            ++prior.group;
            break;
        }
        if (i == n) pins[n++] = pin;
    }
    pins.resize(n);
}
}
