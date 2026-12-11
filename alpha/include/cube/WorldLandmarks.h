#pragma once
// 2.2.40 world-scale landmarks (notes2240\landmarks.md).
//
// A handful of extremely rare, purely environmental wonders per revision-7 world, each standing alone
// far out from the starter country in country that suits it, tall enough to be seen from a long way:
//   - The Elder Tree: a tree a hundred blocks tall with a plank stair spiralling round its trunk to the
//     Nest Ring (twig huts, lanterns, owls, parrots, squirrels, a monkey) and on up through the crown to
//     a lookout above the leaves.
//   - The Stair to Nowhere: a straight stone stair rising eighty-odd blocks on ever taller piers and
//     arches to a small landing with a chest and a doorway that opens on the sky.
//   - The Hanging Keep: an abandoned fortress on a rock keel hanging over a valley, its anchor chain
//     snapped; reached by glider from a mooring ledge on the ridge (or a mooring tower where the
//     ridge is low). The last chest lies in its roofless keep.
//   - The Long Span: a colossal old bridge across a great valley on tall piers and arches; its middle
//     has fallen and is crossed by a rope-and-plank walk.
//   - The Bone Field: the half-buried bones of an ancient beast on a plain: a row of great ribs, a
//     horned skull, a tusk, a clawed foot and loose vertebrae.
// No markers: the place name shows when you arrive, the first arrival files a Chronicle page, and
// townsfolk now and then mention one, vaguely, with a direction. Built per zone from hashes after
// every older object and spawn (no rand()); the shapes live in LandmarkShapes.h.
#include "cube/World.h"
#include <string>

namespace cube {
class Zone;
namespace landmarks {

enum Kind { ElderTree, SkyStair, HangingKeep, LongSpan, BoneField, KindCount };

// A landmark in world blocks: the frame's middle, its turn (0: the approach faces -y; as AncientLayers'
// frame), its key and the kind's numbers (base height and two more, see LandmarkShapes.h).
struct Site {
    int kind = -1, x = 0, y = 0, turn = 0, base = 0, a = 0, b = 0;
    unsigned key = 0;
};
constexpr int MaxSites = 6;
struct Layout {
    int seed = 0, count = 0;
    Site sites[MaxSites];
};

// Revision-7 living worlds with the market ward; never the menu backdrop.
inline bool active(const World &w)
{
    return w.m_livingGeography && w.m_hasMarketWard && w.m_marketTerritories >= 7 && (w.m_client || w.shownWorld());
}
// The world's landmarks, chosen once per seed on the zone generation thread when the starter country's
// regions are loaded (null until then).
const Layout *layout(const World &);

// Host and client zone generation: the zone's landmark, if it has one (blocks, lamps, a chest, residents).
void build(World &, Zone &, int level);
// Client: the landmark's name and part at a position (kind set when one matched).
bool place(World &, const plasma::Vector<3, Fixed> &, std::wstring &title, std::wstring &detail, int *kind = nullptr);
// A townsperson's faint word about the nearest landmark, with a direction (empty: nothing heard).
std::wstring hearsay(const World &, int x, int y, unsigned key, unsigned turn);

} // namespace landmarks
} // namespace cube
