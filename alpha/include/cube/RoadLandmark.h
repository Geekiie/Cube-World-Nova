#pragma once
#include "cube/RoadSignPost.h"
#include "cube/VigilLand.h"
#include <cmath>

// Cartographers use a small red flag for nearby landmarks. It gives a
// straight-line bearing, not the initial bend of a road or a promised trail.
namespace cube::roadsign {
struct Landmark {
    int site = -1;
    float angle = 0;
    int compass = 0, distance = 0;
    std::wstring name() const {
        if (site < 0) return {};
        const std::string label(vigil::sites[site].name);
        return std::wstring(label.begin(), label.end());
    }
};
inline Landmark landmark(const World &w, const Post &post) {
    if (post.guild || !vigil::active(w)) return {};
    constexpr int reach = 2 * BlocksPerSceneryRecord;
    double closest = double(reach) * reach;
    Landmark result;
    for (int i = 0; i < vigil::Count; ++i) {
        const int x = vigil::sites[i].x(), y = vigil::sites[i].y();
        const double dx = double(x) - post.x, dy = double(y) - post.y;
        const double squared = dx*dx + dy*dy;
        if (squared > closest) continue;
        // This uses exactly the terrain builder's veto, including both
        // ends of a paired crossing and regions retained by an older save.
        if (vigil::district(x / BlocksPerZone, y / BlocksPerZone) != i) continue;
        if (std::abs(dx) <= vigil::SiteRadius && std::abs(dy) <= vigil::SiteRadius) return {};
        closest = squared;
        result.site = i;
        result.angle = float(std::atan2(dy, dx));
        result.compass = (8 + int(std::lround(std::atan2(dx, -dy) * 4.0 / 3.141592653589793))) % 8;
        result.distance = int(std::lround(std::sqrt(squared)));
    }
    return result;
}
}
