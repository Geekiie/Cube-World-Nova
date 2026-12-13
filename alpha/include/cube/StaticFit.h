#pragma once
// Patch 729 (the player: "This table has collision boxes WAY larger than the actual model"): a fixed object is
// drawn at its width (its box's x, GameControllerRender renderStaticEntity: the model scaled so its width
// is size[0]), so its drawn depth and height follow its model's own proportions, while World::isBlocked
// used the box's depth and height as given. Where those were set larger than the model (a table given a
// deep, tall box), the traveler was stopped well short of the furniture. The renderer notes each object's
// drawn depth and height here as it draws it, and the collision test uses the smaller of the box and the
// drawing. Client only (where the local traveler's collision is tested); an object not yet drawn, or one
// whose place or kind has changed since, keeps its box.
// Patch 758 (the player, 2026-12-12: "The wood workbench in the workshop doesn't have the right collision"): the other
// way round. A workbench is drawn a third again as deep as it is wide (its model is 9 x 12), and every place that
// stands one gave it a box shallower than that (1.6 wide, 1.4 deep: drawn 2.1 deep), so the traveler walked into
// its far half. A craft station (workbench, saw horse, anvil, loom, spinning wheel) now collides as deep as its
// model draws, measured over the model's occupied voxels (FurnitureModels.h). An object the traveler already
// stands in is passed through as before (Creature::m_overlappedObjects), so nobody is caught inside one.
#include <algorithm>
#include <unordered_map>
#include "plasma/Vector.h"
#include "cube/Fixed.h"
#include "cube/FurnitureModels.h"

namespace cube { namespace static_fit {
struct Drawn { int type; long long x, y, z; float depth, height; };
inline std::unordered_map<const void *, Drawn> &drawn()
{
    static std::unordered_map<const void *, Drawn> table;
    return table;
}
inline long long key(const Fixed &f) { return (long long)(float(f) * 16.f); }
// A craft station's drawn depth over its drawn width (the model's depth over its width), or 0 for any other object.
inline float station(int type)
{
    if (type != StaticObjectWorkbench && type != StaticObjectSaw && type != StaticObjectAnvil &&
        type != StaticObjectLoom && type != StaticObjectSpinningWheel) return 0.f;
    const furniture::Model *m = furniture::model(type);
    return m && m->w > 0 ? float(m->d) / float(m->w) : 0.f;
}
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
    // Use the Alpha mesh on both sides of a connection, even before the first draw.
    // A tagged exhibit can substitute a completely different model.
    if(!o.unused38 && size[0]>.05f) {
        switch(o.type) {
        case StaticObjectTable:case StaticObjectStoneTable:case StaticObjectTable14:
            return {size[0],size[0],size[0]/3.f};
        case StaticObjectTent:return {size[0]*17.f/19.f,size[0]*18.f/19.f,size[0]*11.f/19.f};
        case StaticObjectSleepingMat:return {size[0],size[0]*25.f/13.f,size[0]*.15f};
        case StaticObjectCounter:case StaticObjectDesktop:case StaticObjectBedTable:
        case StaticObjectBench:case StaticObjectStool:case StaticObjectCupboard:
        case StaticObjectMarketStand1:case StaticObjectMarketStand2:case StaticObjectMarketStand3:
        case StaticObjectAnvil:case StaticObjectWorkbench:case StaticObjectSpinningWheel:
        case StaticObjectLoom:case StaticObjectSaw:case StaticObjectCustomizationBench:
        case StaticObjectFurnace:case StaticObjectCampfire:
            if(const auto *m=furniture::model(o.type)) {
                const float scale=size[0]/m->w;
                return {scale*(m->x1-m->x0+1),scale*(m->y1-m->y0+1),
                        scale*(o.type==StaticObjectCampfire?9:m->h)};
            }
        }
    }
    const auto &t = drawn();
    const auto found = t.find(&o);
    if (found == t.end()) return size;
    const Drawn &d = found->second;
    if (d.type != int(o.type) || d.x != key(o.position[0]) || d.y != key(o.position[1]) || d.z != key(o.position[2]))
        return size;
    if (d.depth > .2f) size[1] = (std::min)(size[1], d.depth + .1f);
    if (d.depth > .2f && station(int(o.type))) {
        const float wide = o.size[0] > .1f ? o.size[0] : 1.f;
        const float deep = 2.f * furniture::halfDepth(int(o.type), wide) * (d.depth / (wide * station(int(o.type))));
        size[1] = (std::max)(size[1], deep);
    }
    if (d.height > .2f) size[2] = (std::min)(size[2], d.height + .05f);
    return size;
}
} }
