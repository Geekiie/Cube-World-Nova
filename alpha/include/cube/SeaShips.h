#pragma once
// 2.2.12 sailing ships. The player: "port towns where you can purchase actual huge ships you can walk
// around in, and control them to sail across the ocean biomes."
//
// The mechanism is Alpha's own airship: a Zone::Airship whose model (one voxel = one block) is
// solid to every creature and carries whoever stands on it (World::update, resolveCollisions).
// The stillwater punt already rides on it. A ship is an airship of hull type Sloop, Brig or
// Galleon that floats with its waterline on the sea (z 1) and moves only where the water under
// its whole outline is at least two deep and nothing stands above the water there.
//
// The host owns every ship's pose and steering (SeaShips.inl in WorldUpdate.cpp); the guests get
// it in Alpha's hull snapshot (PacketObjects, four times a second) and run it on between
// snapshots with the velocity and turn rate it carries. Ownership, position and heading are kept
// in the world database (nova/sea-ships/v1/...), so a ship stays where it was left.
//
// AirshipState fields, for a ship:
//   unused08      the hull (Sloop, Brig, Galleon)
//   position      the sprite centre; z puts the waterline on the sea
//   velocity      blocks a second (the host steers it; every copy integrates it)
//   rotation      degrees about z; the bow points along (cos, sin)
//   heading       turn rate in degrees a second (every copy integrates it)
//   home          [0].raw the owner's stamp (traveler::stamp; 0: a ship for show), [1] [2] the port
//   destination   [0] the sails (Throttle), [1] the rudder (-1, 0, 1), [2].raw the helmsman's id
//   state         Moored or Sailing
#include "cube/WorldDimensions.h"
#include "cube/Fixed.h"
#include <cmath>
#include <cstdint>

namespace cube {
class World; class Creature; class GameController; struct Interaction; struct ServerUpdates;
class Zone;
namespace sea_ships {

enum Hull : unsigned char { Sloop = 0xc1, Brig = 0xc2, Galleon = 0xc3 };
inline bool hull(unsigned char type) { return type >= Sloop && type <= Galleon; }
inline int kindOf(unsigned char type) { return int(type) - int(Sloop); }

// The models (ship_models.py in notes2212): sizes, the waterline layer, the main deck's top, the
// gangway column, the wheel and where its helmsman stands (sprite voxels, x along the hull).
struct Spec {
    const wchar_t *name;
    const char *model;
    int L, W, H, draft, deckTop, gangway, hullLength, beam;
    float standX, standZ;   // the helmsman's feet (y is the centre line)
    float wheelX, wheelZ;   // the wheel's hub
    float speed, turn;      // blocks a second at full sail, degrees a second at the helm hard over
    int price;              // copper
    int tier;               // the smallest town that builds it (0 hamlet .. 3 city)
};
inline const Spec &spec(int kind)
{
    static const Spec specs[3] = {
        {L"Sloop", "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-ship-sloop.cub", 28, 13, 27, 2, 5, 11, 24, 5,
         7.5f, 5.f, 8.5f, 7.5f, 11.f, 24.f, 3000, 0},
        {L"Brig", "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-ship-brig.cub", 40, 17, 35, 2, 6, 16, 36, 7,
         2.5f, 11.f, 3.5f, 13.5f, 13.f, 16.f, 15000, 2},
        {L"Galleon", "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-ship-galleon.cub", 58, 23, 45, 2, 6, 25, 54, 10,
         2.5f, 12.f, 3.5f, 14.5f, 15.f, 11.f, 40000, 3},
    };
    return specs[kind < 0 ? 0 : kind > 2 ? 2 : kind];
}
// The sprite centre's height that puts the waterline layer on the sea's surface (z 1).
inline float floatHeight(int kind) { const auto &s = spec(kind); return 1.f + float(s.H) * .5f - float(s.draft); }

enum Throttle { Astern = 0, Furled = 1, Reefed = 2, HalfSail = 3, FullSail = 4 };
inline float sailShare(int throttle)
{
    static const float share[5] = {-.25f, 0.f, .35f, .65f, 1.f};
    return share[throttle < 0 ? 1 : throttle > 4 ? 4 : throttle];
}
inline const wchar_t *sailName(int throttle)
{
    static const wchar_t *names[5] = {L"Backing the sails", L"Sails furled", L"Reefed", L"Half sail", L"Full sail"};
    return names[throttle < 0 ? 1 : throttle > 4 ? 4 : throttle];
}
enum State : unsigned char { Moored = 1, Sailing = 2 };

// Ship ids: 0x5348 ("SH") over a running number; ships for show at a port: 0x5344 ("SD").
constexpr long long OwnedMark = 0x5348000000000000ll, ShownMark = 0x5344000000000000ll;
inline bool owned(long long id) { return (id & 0xffff000000000000ll) == OwnedMark; }
inline bool shown(long long id) { return (id & 0xffff000000000000ll) == ShownMark; }

// A seeded name for each ship.
inline const wchar_t *shipName(long long id)
{
    static const wchar_t *names[] = {L"Gull", L"Kestrel Wake", L"Salt Lantern", L"Brineheart", L"Low Tide",
        L"Marrow Wind", L"Stormpetrel", L"Grey Heron", L"Driftwood Crown", L"Morning Reach", L"Tern",
        L"Slate Mariner", L"Wavecutter", L"Old Pennant", L"Sea Lark", L"Harbour Rose", L"Whitecap",
        L"Quiet Fathom", L"Copper Shoal", L"Long Swell", L"Cormorant", L"Saltmarsh", L"North Star",
        L"Little Squall"};
    const unsigned long long h = (unsigned long long)(id) * 0x9e3779b97f4a7c15ull;
    return names[(h >> 40) % (sizeof(names) / sizeof(names[0]))];
}

// A world coordinate in blocks, to the full precision of its fixed point (a float loses whole
// blocks this far from the origin).
inline double coord(const Fixed &f) { return double(f.raw) / 65536.0; }

// Ship-local sprite coordinates (voxels from the sprite's corner) to the world.
template<class V> inline void toWorld(float rotation, const V &centre, int kind, float lx, float ly, float lz,
                                      double &x, double &y, double &z)
{
    const auto &s = spec(kind);
    const float ox = lx - float(s.L) * .5f, oy = ly - float(s.W) * .5f, oz = lz - float(s.H) * .5f;
    const float a = rotation * 0.01745329252f, c = std::cos(a), n = std::sin(a);
    x = coord(centre[0]) + double(ox * c - oy * n);
    y = coord(centre[1]) + double(ox * n + oy * c);
    z = coord(centre[2]) + double(oz);
}

// The shipwright and the sailors at a port (HarborCrew.inl crewQuay): quest tags.
constexpr int WrightTag = 0x48530000, SailorTag = 0x48540000;
inline bool wright(int tag) { return (tag & 0xffff0000) == WrightTag; }
inline bool sailor(int tag) { return (tag & 0xffff0000) == SailorTag; }
inline int wrightTier(int tag) { return tag & 3; }
inline long long wrightId(int x, int y, int hand)
{
    return 0x4853000000000000ll | (static_cast<long long>((x / 2048) & 8191) << 16) |
           (static_cast<long long>((y / 2048) & 8191) << 3) | (hand & 7);
}

// Messages.
constexpr int InteractionHelmType = 25, InteractionShipyardType = 26;
enum HelmAction { HelmTake = 1, HelmLeave = 2, HelmSet = 3 };
inline int helmCode(int action, int throttle, int rudder) { return action | (throttle & 7) << 4 | (rudder + 1) << 8; }
enum YardAction { YardBuy = 1, YardFetch = 2 };
constexpr int Receipt = 0x53484950, YardWords = 0x53484951; // ScarPassage replies

// Host (SeaShips.inl, compiled with WorldUpdate.cpp).
void tick(World &, int milliseconds, ServerUpdates &);                        // the fleet, the helms, the saves
void helm(World &, Creature &, const Interaction &, ServerUpdates &);
void yard(World &, Creature &, const Interaction &, ServerUpdates &);
// A ship for show at a port's pier (RegionalFreight.inl, after the deck): appended to the zone.
void moorShown(World &, Zone &, int kind, int x, int y, float rotation);
// Every copy: a ship's pose step (the guests run the snapshot on).
void drift(World &, void *airship, float seconds);

// Client (SeaShipsView.inl, compiled with GameControllerRender.cpp; declared for both builds so
// GameController.cpp reads the same either way).
bool helmPrompt(GameController &, bool pressed);   // at a wheel: the prompt, and R takes or leaves it
bool steer(GameController &, int milliseconds);     // at the helm: W/S sails, A/D rudder (true: no walking)
bool openYard(GameController &, Creature &speaker);  // R on a shipwright
bool yardOpen();
bool yardKey(GameController &, unsigned char key);
bool yardClick(GameController &);
void draw(GameController &);                         // the yard menu and the helm line
bool receive(GameController &, int reply, long long anchor, long long depth, int move, int layer, unsigned discoveries);
void resume(GameController &);                       // resend a paid order the host has not answered
}}
