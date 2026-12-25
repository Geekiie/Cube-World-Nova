#pragma once
#include "cube/Fixed.h"
#include <cmath>

namespace cube {
namespace spellcraft {

// Keep particle work near an integer grid origin. Absolute coordinates in the
// outer regions can be millions of blocks from zero. Converting those to
// float before subtracting the camera quantizes both the caster and terrain.
struct Frame {
    using WorldPoint = plasma::Vector<3,Fixed>;
    using LocalPoint = plasma::Vector<3,float>;

    WorldPoint origin;
    explicit Frame(const WorldPoint &eye)
        : origin(Fixed(int(eye[0])), Fixed(int(eye[1])), Fixed(0)) {}
    LocalPoint at(const WorldPoint &p) const { return LocalPoint(p-origin); }
    WorldPoint world(const LocalPoint &p) const { return origin+WorldPoint(p); }
    int xCell(float x) const { return int(origin[0])+int(std::floor(x)); }
    int yCell(float y) const { return int(origin[1])+int(std::floor(y)); }

    static LocalPoint draw(const WorldPoint &p,Fixed dx,Fixed dy)
    {
        return LocalPoint(float(p[0]+dx),float(p[1]+dy),float(p[2]));
    }
};

} // namespace spellcraft
} // namespace cube
