#pragma once
// 2.2.39 ancient civilization layers (notes2239\ancients.md).
//
// The four old peoples of the Crown procession (WollayOldVoices.h: the relay builders, the caern
// bearers, the meridian astronomers and the dwarven sealwrights) built far more than their courts on
// the road. In revision-7 worlds their ruins stand, rarely, in country that suits each people:
//   - Ruin: a relay house of brass wheels in the dry country, a giant's stair and bones in the
//     highlands, a star court with floating stones on the heights, a delving hall dug under hills.
//     Each keeps an inscription (a myth for the Chronicle), sometimes one relic, and its guardians.
//   - Gate: four colossal sealed gates per world, one per people, a few thousand blocks around the
//     starter country. Each needs the people's three relics seated in its altar and a small puzzle
//     at its forecourt (the gate's own tablet says how its people opened it); behind the door lies a
//     grand hidden hall with a unique reward. Three keystone ruins of each people (one per relic)
//     are placed around its gate; ordinary ruins may hold a relic too.
// No markers: the tablets point the way in words, townsfolk mention what they have heard, and a
// carried relic hums near its gate. Gate state (seated relics, opened) is per world (world database
// and saved block changes); the reward is once per traveler.
//
// Host: build (zone generation, after every older object and spawn), operate (InteractionUseObject).
// Client: label, describe, relicName, signs, place, music, hearsay, takeSeated.
#include "cube/World.h"
#include "cube/WollayOldVoices.h"
#include <string>

namespace cube {
class Creature; struct Interaction; struct ServerUpdates; struct Item;
namespace ancients {

// Object tags: Mark | culture << 8 | role.
constexpr int Mark = 0x41430000;
// Relic modifier: RelicMark | piece << 3 | culture. Reward modifier: HoardMark | culture.
constexpr unsigned RelicMark = 0x41520000u, HoardMark = 0x41540000u;
// ScarPassage replies (host to one traveler): ReplyBase + Reply.
constexpr int ReplyBase = 0x41430100;
enum Role { Inscription = 1, Seal, PuzzleA, PuzzleB, PuzzleC, GateTablet, Reliquary, HallTablet };
enum Reply { Read = 1, Seated, Sockets, Unready, Step, Wrong, Opened, Still, Daylight, Hoard, HoardTaken, Inner };
enum Kind { NoSite, RuinSite, KeystoneSite, GateSite };
constexpr int Myths = 6; // per people: three relic myths, a history, the gate's rule, the hall's

inline bool marked(int tag) { return (tag & 0xffff0000) == Mark; }
inline bool reply(int r) { return r > ReplyBase && r <= ReplyBase + Inner; }
inline bool relic(const Item &item)
{
    return item.category == ItemCategoryMaterial && (item.modifier & 0xffff0000u) == RelicMark &&
           (item.modifier & 7u) < 4u && ((item.modifier >> 3) & 3u) < 3u;
}
inline int relicCulture(const Item &item) { return int(item.modifier & 7u); }
inline int relicPiece(const Item &item) { return int((item.modifier >> 3) & 3u); }
// Revision-7 living worlds with the Crown procession; never the menu backdrop.
inline bool active(const World &w)
{
    return w.m_livingGeography && w.m_hasMarketWard && w.m_marketTerritories >= 7 &&
           (w.m_client || w.shownWorld());
}

// A site in world blocks: the frame's middle, its turn (0: the approach faces south, 1 west, 2
// north, 3 east) and floor height (0 until the zone is built).
struct Site {
    int kind = NoSite, culture = 0, piece = -1, x = 0, y = 0, turn = 0;
    unsigned key = 0;
};
// The world's gates and keystone ruins, chosen once per seed on the zone generation thread when the
// starter country's regions are loaded (null until then). gates[k] has kind GateSite when found.
struct Layout {
    int seed = 0;
    Site gates[4];
    Site keystones[4][3];
};
const Layout *layout(const World &);

// Host.
void build(World &, Zone &, int level);
void operate(World &, Zone &, Creature &, const Interaction &, ServerUpdates &);
// Client.
const wchar_t *label(int tag);
const wchar_t *relicName(const Item &);
// The relic model file for the item sprite (zz-nova-fieldcraft), or null.
const char *relicModel(const Item &);
std::wstring describe(int reply, int culture, int index, long long anchor, const plasma::Vector<3, Fixed> &from,
                      const plasma::Vector<3, Fixed> &to);
// The Chronicle record for a passage ("myth" or "gatehall"), or null; index is the myth or culture.
const char *chronicleRecord(int reply, int culture, int index, int &layer, int &marks);
// The local traveler seated relics at a gate: one of each piece in mask leaves the bag.
bool takeSeated(Creature &player, int culture, unsigned mask);
void signs(World &, Creature &, int ms, ServerUpdates &);
bool place(World &, const plasma::Vector<3, Fixed> &, std::wstring &title, std::wstring &detail);
// The music theme inside an opened hall or a delving hall ("ancient-relay" ...): deep/theme/<theme>.
bool music(World &, const plasma::Vector<3, Fixed> &, std::string &theme);
// A townsperson's word about the nearest gate or keystone ruin (empty: nothing heard).
std::wstring hearsay(const World &, int x, int y, unsigned key, unsigned turn);

} // namespace ancients
} // namespace cube
