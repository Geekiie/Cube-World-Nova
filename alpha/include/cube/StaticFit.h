#pragma once
// Patch 729 (the player: "This table has collision boxes WAY larger than the actual model"): a fixed object is
// drawn at its width (its box's x, GameControllerRender renderStaticEntity: the model scaled so its width
// is size[0]), so its drawn depth and height follow its model's own proportions, while World::isBlocked
// used the box's depth and height as given. Where those were set larger than the model (a table given a
// deep, tall box), the traveler was stopped well short of the furniture. The renderer notes each object's
// drawn depth and height here as it draws it, and the collision test uses the smaller of the box and the
// drawing. Client only (where the local traveler's collision is tested); an object not yet drawn, or one
// whose place or kind has changed since, keeps its box.
#include <unordered_map>
#include "plasma/Vector.h"
#include "cube/Fixed.h"

namespace cube { namespace static_fit {
struct Drawn { int type; long long x, y, z; float depth, height; };
inline std::unordered_map<const void *, Drawn> &drawn()
{
    static std::unordered_map<const void *, Drawn> table;
    return table;
}
inline long long key(const Fixed &f) { return (long long)(float(f) * 16.f); }
template <class Object>
inline void note(const Object &o, float depth, float height)
{
    auto &t = drawn();
    if (t.size() > 200000) t.clear();
    t[&o] = Drawn{int(o.type), key(o.position[0]), key(o.position[1]), key(o.position[2]), depth, height};
}
// The object's box, depth and height no larger than its drawing (plus a little for its outline).
template <class Object>
inline plasma::Vector<3, float> fitted(const Object &o)
{
    plasma::Vector<3, float> size = o.size;
    const auto &t = drawn();
    const auto found = t.find(&o);
    if (found == t.end()) return size;
    const Drawn &d = found->second;
    if (d.type != int(o.type) || d.x != key(o.position[0]) || d.y != key(o.position[1]) || d.z != key(o.position[2]))
        return size;
    if (d.depth > .2f) size[1] = (std::min)(size[1], d.depth + .1f);
    if (d.height > .2f) size[2] = (std::min)(size[2], d.height + .05f);
    return size;
}
} }
