#pragma once
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include <algorithm>
#include <cmath>

// Where a flying projectile meets a creature's drawn body (WorldUpdate's projectile pass).
//
// Alpha bodies are square in plan (size x == size y) and their mesh is measured against
// appearance.size, so Alpha's axis-aligned box is kept for them exactly. Two kinds of large
// body outgrew that box and let arrows and bolts fly through what the player sees:
//  - long bodies (size x != size y: the hill titan 16 x 23, the whale 11 x 33, the serpent,
//    the cindertrail fox) are authored along their own heading, while the box always lay
//    along the world's north axis; a titan turned east was hit only through a 16-wide strip;
//  - the ridge dragon is posed by ridge_dragon::pose at size x / 2.8, its chest standing
//    2.2 scales above its feet, its neck and head reaching 6.3 scales ahead and its tail 7.3
//    behind, while its box was a 2.8 cube round the legs. Its torso-and-head and tail
//    volumes are added to the box.
namespace cube::body_reach {

// Projectile cube centre `at`, half-size `radius`, against the creature's body.
inline bool touches(const Creature &creature, const plasma::Vector<3, Fixed> &at, float radius)
{
    const auto &e = creature.m_entityData;
    const plasma::Vector<3, float> &size = e.appearance.size;
    const plasma::Vector<3, float> d(at - e.position);
    // Alpha's half-open box (the original test, unchanged for square bodies).
    const bool vertical = d[2] + radius >= -size[2] * 0.5f && d[2] - radius < size[2] * 0.5f;
    if (size[0] == size[1]) {
        if (vertical && d[0] + radius >= -size[0] * 0.5f && d[0] - radius < size[0] * 0.5f &&
            d[1] + radius >= -size[1] * 0.5f && d[1] - radius < size[1] * 0.5f)
            return true;
        if (e.race != RaceDragon)
            return false;
    }
    // The body's own frame: forward (y) is (-sin, cos) of the heading, right (x) is (cos, sin).
    const float yaw = e.rotation[2] * 0.01745329252f;
    const float c = std::cos(yaw), s = std::sin(yaw);
    const float side = d[0] * c + d[1] * s;
    const float ahead = -d[0] * s + d[1] * c;
    if (size[0] != size[1] && vertical && std::fabs(side) - radius < size[0] * 0.5f &&
        std::fabs(ahead) - radius < size[1] * 0.5f)
        return true;
    if (e.race != RaceDragon)
        return false;
    // The ridge dragon's posed volumes, measured from its feet in pose scales.
    const float scale = (std::max)(0.18f, size[0] / 2.8f);
    const float up = (d[2] + size[2] * 0.5f) / scale, r = radius / scale;
    const float x = side / scale, y = ahead / scale;
    auto inside = [&](float halfWidth, float back, float front, float low, float high) {
        return std::fabs(x) - r < halfWidth && y + r >= back && y - r < front && up + r >= low && up - r < high;
    };
    // Torso, collar, neck and head (the chest piece is 3.38 x 5.62 round 2.21 high, the skull
    // 3.46 long past a 2.15 collar); then the jointed tail down to its tip.
    return inside(1.8f, -2.9f, 6.5f, 0.f, 4.3f) || inside(0.9f, -7.6f, -2.9f, 0.4f, 3.4f);
}

} // namespace cube::body_reach
