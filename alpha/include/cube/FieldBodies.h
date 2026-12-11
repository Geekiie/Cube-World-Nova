#pragma once
// Field species drawn with their own bodies (LivingWorld tools/field_bodies.py).
//
// Each listed species replaces the parts of its native Alpha rig with its own head, body,
// legs, tail or wings. Every part keeps the canvas size of the rig part it replaces, so the
// rig's pivots, walk swing, attack poses, hit flash and death burst are unchanged. These
// species no longer carry the mounted crest (WollayTravelArt.cpp), which was the earlier
// stand-in for a body of their own. Client drawing only: no save, packet or spawn change.
#include <string>
#include "Nova.h"

namespace cube { namespace field_bodies {
enum Part { Head, Body, Hand, Foot, Tail, Wing, Hair, Shoulder, PartCount };
struct Species { int index; const char *slug; unsigned parts; };
constexpr unsigned H = 1u << Head, B = 1u << Body, N = 1u << Hand, F = 1u << Foot, T = 1u << Tail, W = 1u << Wing,
                   R = 1u << Hair, S = 1u << Shoulder;
inline constexpr Species species[] = {
    // Wetland (habitat 6)
    {60, "rushbill-reedhen", H | B | F | T},
    {61, "bogbell-tortoise", H | B | F},
    {62, "fen-nibbler", B | F},
    {63, "hushwing-bittern", H | B | F},
    {64, "marshlight-hart", H | B | F | N},
    {65, "rushwater-cray", H | B | F | N},
    {66, "fen-needlefly", H | B | F | W},
    {67, "marsh-pipefrog", H | B | F | N},
    {68, "alderback-lynx", H | B | F | N | T},
    {69, "fen-lantern", H | B | F | N},
    // Alpine (habitat 7)
    {70, "rimejaw-grub", H | F},
    {71, "driftbelly-yak", H | B | F | N},
    {72, "cornice-pika", B | F},
    {73, "snowmelt-kite", H | F | W},
    {74, "splitpeak-ibex", H | B | F | N},
    {75, "cloudtail-grouse", H | B | F | W},
    {76, "avalanche-raven", H | B | F | W},
    {77, "frostwell-hare", B | F},
    {78, "blueice-marten", H | B | F | N | T},
    {79, "glacier-knuckler", H | B | F | N | S},
    // Dryland (habitat 8)
    {80, "ochre-dune-borer", H | F},
    {81, "sunplate-scarab", H | F},
    {82, "saltpan-vole", H | B | F | N},
    {83, "thermal-kite", H | B | F | W},
    {84, "mesa-kudu", H | B | F | N},
    {85, "agave-runner", B | F},
    {86, "whistling-locust", H | B | F | W},
    {87, "seepback-lizard", B | F},
    {88, "suncat", H | B | F | N | T},
    {89, "glassdune-warden", H | N},
    // Woodland (habitat 9): the country a new character starts in.
    {90, "bramble-needleback", B | F},
    {91, "moss-ring-badger", H | B | F | N | T},
    {92, "barrow-pika", B | F},
    {93, "moonveil-owl", H | F | W},
    {94, "rowan-crown-hart", H | B | F | N},
    {95, "wild-honey-boar", H | B | F},
    {96, "briar-lacewing", H | B | F | W},
    {97, "foxglove-bellbat", H | B | F | W},
    {98, "midnight-pinecat", H | B | F | N | T},
    {99, "old-stumpwalker", H | N | F},
    // Underground: worked stone, foundry, locks, old forest, kilns, archive (0-59).
    {0, "flintjaw-borer", H | F},
    {1, "glasscoil-limpet", H | B | F},
    {2, "vein-mole", H | B | F | N},
    {3, "chiming-pipistrelle", H | B | F | W},
    {4, "faulthorn-ram", H | B | F | N},
    {5, "saltglass-crawler", H | B | F | N},
    {6, "mirror-cicada", H | B | F | W},
    {7, "quarry-lamprey", B | F},
    {8, "amethyst-prowler", H | B | F | N | T},
    {9, "cathedral-rockling", H | N | F},
    {10, "spindle-weevil", H | F},
    {11, "ratchet-scarab", H | F},
    {12, "copperhead-ferret", H | B | F | N | T},
    {13, "tinwing-swift", H | B | F | W},
    {14, "bellows-ox", H | B | F | N | T},
    {15, "oilwell-slug", B},
    {16, "clockwork-hornet", H | B | F | W},
    {17, "valve-spitter", B | F},
    {18, "latchfang-rat", H | B | F | N},
    {19, "presswork-colossus", H | B | F | N | S},
    {20, "reedjaw-skipper", H | B | F | N},
    {21, "lockpool-terrapin", H | B | F},
    {22, "mudfin-burrower", H | B | F | N},
    {23, "pearlwing-heron", H | B | F | W},
    {24, "floodtusk-boar", H | B | F},
    {25, "silverbank-cray", H | B | F | N},
    {26, "skipping-darner", H | B | F | W},
    {27, "cistern-newt", B | F},
    {28, "ripple-lynx", H | B | F | N | T},
    {29, "weirback-saurian", H | B | F | T},
    {30, "burrjaw-antlion", H | F},
    {31, "hollowbark-toad", H | B | F | N},
    {32, "loam-shrew", H | B | F | N},
    {33, "grafted-nightjar", H | F | W},
    {34, "branchcrown-stag", H | B | F | N},
    {35, "hearth-grub", H | F},
    {36, "canopy-glider", H | B | F | N},
    {37, "brierbell-toad", B | F},
    {38, "thicket-pouncer", H | B | F | N | T},
    {39, "walking-pollard", H | B | F | N},
    {40, "ashbill-piercer", H | F},
    {41, "kilnback-snail", H | B | F},
    {42, "clinker-mole", H | B | F | N},
    {43, "lantern-fruitbat", H | B | F | W},
    {44, "chimney-ram", H | B | F | N | T},
    {45, "morel-belly", B},
    {46, "ashvein-moth", H | B | F | W},
    {47, "corkcap-hopper", H | B | F | N},
    {48, "sulphur-stoat", H | B | F | N},
    {49, "spore-chimney", B | F},
    {50, "quilljaw-scribe", B | F},
    {51, "coffinwood-monitor", H | B | F | N},
    {52, "graven-shrew", H | B | F | N},
    {53, "belfry-vesper", H | B | F | W},
    {54, "obituary-auroch", H | B | F | N | T},
    {55, "parchment-mite", H | F},
    {56, "reliquary-wasp", H | B | F | W},
    {57, "ink-sac-polyp", B},
    {58, "shadowcat", H | B | F | N | T},
    {59, "candle-wight", H | R},
};

inline const Species *find(int index)
{
    for (const auto &s : species)
        if (s.index == index) return &s;
    return nullptr;
}

// Model slot of one part, or -1. Resolved once per species and part.
inline int slot(int index, int part)
{
    static int cache[100][PartCount];
    static bool ready = false;
    if (!ready) {
        for (auto &row : cache)
            for (int &v : row) v = -2;
        ready = true;
    }
    if (index < 0 || index >= 100 || part < 0 || part >= PartCount) return -1;
    int &v = cache[index][part];
    if (v == -2) {
        static const char *const names[PartCount] = {"head", "body", "hand", "foot", "tail", "wing", "hair", "shoulder"};
        const Species *s = find(index);
        v = s && (s->parts & (1u << part))
                ? nova::modelSlot("zz-nova-fieldcraft", std::string("body-") + s->slug + "-" + names[part] + ".cub", -1)
                : -1;
    }
    return v;
}

// Whether this species is drawn with a body of its own (its first part is installed).
inline bool has(int index)
{
    const Species *s = find(index);
    if (!s) return false;
    for (int p = 0; p < PartCount; ++p)
        if (s->parts & (1u << p)) return slot(index, p) >= 0;
    return false;
}

// 2.2.8: where a new part does not reach the native joint, the part is moved onto its body.
// Measured with Animation.cpp's own matrices in the idle, walk and swim poses against the Alpha
// part it replaces (rig audit, notes228/creature-fixes.md): every listed part
// floated 0.8 to 4.3 model units clear of the body (hornet/midge heads, mole, biter, crab and
// frog hands, terrier/cat/bull tails, spitter and fly feet). Offsets are model units in the
// joint's frame; hand and foot x is toward the centre line on both sides. drop lowers the body,
// head and hands so the body sits on its feet instead of the feet being raised off the ground.
struct Seat { int index; float head[3], tail[3], hand[3], foot[3], drop; };
inline constexpr Seat seats[] = {
    {2, {0,-0.16f,-0.47f}, {0,0,0}, {-2.25f,-1.44f,-1.85f}, {0,0,0}, 0},
    {4, {0,0,0}, {0,0,0}, {0,-0.66f,0.75f}, {0,0,0}, 0},
    {5, {0,0,0}, {0,0,0}, {-1.44f,0,-1.39f}, {0,0,0}, 0},
    {6, {0,0.6f,-0.76f}, {0,0,0}, {0,0,0}, {-2.03f,-2.2f,0}, 0.2f},
    {7, {0,0,0}, {0,0,0}, {0,0,0}, {-0.76f,-0.01f,0}, 2.12f},
    {12, {0,0,0}, {0,0.63f,-0.41f}, {0,0,0}, {0,0,0}, 0},
    {16, {0,0.6f,-0.76f}, {0,0,0}, {0,0,0}, {-2.03f,-2.2f,0}, 0.2f},
    {17, {0,0,0}, {0,0,0}, {0,0,0}, {-0.03f,-0.01f,0}, 1.75f},
    {18, {0,0,0}, {0,0,0}, {-2.35f,0.2f,-1.86f}, {0,0,0}, 0},
    {20, {0,0,0}, {0,0,0}, {-1.09f,-1.67f,0}, {0,0,0}, 0},
    {22, {0,-0.16f,-0.47f}, {0,0,0}, {-2.25f,-1.44f,-1.85f}, {0,0,0}, 0},
    {25, {0,0,0}, {0,0,0}, {-1.06f,-0.68f,-0.82f}, {-0.68f,0.23f,0}, 0.7f},
    {26, {0,0,0}, {0,0,0}, {0,0,0}, {-2.f,0.33f,0}, 2.54f},
    {27, {0,0,0}, {0,0,0}, {0,0,0}, {-0.03f,-0.01f,0}, 1.75f},
    {28, {0,0,0}, {0,1.62f,0.65f}, {0,0,0}, {0,0,0}, 0},
    {31, {0,0,0}, {0,0,0}, {-1.61f,0.07f,-0.69f}, {0,0,0}, 0},
    {32, {0,-0.16f,-0.47f}, {0,0,0}, {-2.22f,0.18f,-2.37f}, {0,0,0}, 0},
    {36, {0,0,0}, {0,0,0}, {-1.3f,-1.17f,-0.02f}, {0,0,0}, 0},
    {37, {0,0,0}, {0,0,0}, {0,0,0}, {-0.03f,-0.01f,0}, 1.75f},
    {39, {0,0,0}, {0,0,0}, {-0.73f,0.06f,0.15f}, {0.08f,0.02f,0}, 1.f},
    {42, {0,-0.16f,-0.47f}, {0,0,0}, {-2.25f,-1.44f,-1.85f}, {0,0,0}, 0},
    {44, {0,0,0}, {0,1.61f,1.19f}, {0,0,0}, {0,0,0}, 0},
    {46, {0,0.22f,-1.2f}, {0,0,0}, {0,0,0}, {0,0,0}, 0},
    {47, {0,0,0}, {0,0,0}, {-1.09f,-1.67f,0}, {0,0,0}, 0},
    {48, {0,0,0}, {0,0,0}, {-1.31f,-0.07f,0.73f}, {0,0,0}, 0},
    {52, {0,-0.16f,-0.47f}, {0,0,0}, {-2.22f,0.18f,-2.37f}, {0,0,0}, 0},
    {56, {0,0.6f,-0.76f}, {0,0,0}, {0,0,0}, {-2.03f,-2.2f,0}, 0.2f},
    {60, {0,0,0}, {0,0,0}, {-0.43f,0.02f,0.25f}, {-0.43f,-0.05f,0}, 0.25f},
    {63, {0,0,0}, {0,0,0}, {0,0,0}, {-0.47f,0.14f,0}, 0.1f},
    {65, {0,0,0}, {0,0,0}, {-1.06f,-0.68f,-0.82f}, {-0.68f,0.23f,0}, 0.7f},
    {66, {0,0,0}, {0,0,0}, {0,0,0}, {-1.9f,1.24f,0}, 2.67f},
    {67, {0,0,0}, {0,0,0}, {-1.09f,-1.67f,0}, {0,0,0}, 0},
    {68, {0,0,0}, {0,2.f,0.09f}, {0,0,0}, {0,0,0}, 0},
    {69, {0,0,0}, {0,0,0}, {-0.43f,-0.58f,0.69f}, {0,0,0}, 0},
    {75, {0,0,0}, {0,0,0}, {0,0,0}, {-0.44f,0.21f,0}, 0.87f},
    {82, {0,-0.16f,-0.47f}, {0,0,0}, {-2.22f,0.18f,-2.37f}, {0,0,0}, 0},
    {85, {0,0,0}, {0,0,0}, {0,0,0}, {-0.43f,0.43f,0}, 0.43f},
    {86, {0,0.6f,-0.76f}, {0,0,0}, {0,0,0}, {-2.03f,-2.2f,0}, 0.2f},
    {87, {0,0,0}, {0,0,0}, {0,0,0}, {-0.03f,-0.01f,0}, 1.75f},
    {91, {0,0,0}, {0,1.21f,-1.89f}, {0,0,0}, {0,0,0}, 0},
    {96, {0,0,0}, {0,0,0}, {0,0,0}, {-1.91f,0.57f,0}, 1.51f},
    {98, {0,0,0}, {0,0.45f,-0.21f}, {0,0,0}, {0,0,0}, 0},
};

// The seat of a species drawn with its own body, or null (Alpha parts keep Alpha's joints).
inline const Seat *seat(int index)
{
    if (!has(index)) return nullptr;
    for (const auto &s : seats)
        if (s.index == index) return &s;
    return nullptr;
}

// Swaps in the species' parts where the native rig draws one. A rig whose hands reuse its
// feet model (pig, turtle, duckbill) takes the species' foot for both.
template <class Sprites, class SpriteT>
inline void dress(int index, Sprites &manager, SpriteT *&head, SpriteT *&hair, SpriteT *&chest, SpriteT *&hands,
                  SpriteT *&feet, SpriteT *&tail, SpriteT *&wings, SpriteT *&shoulders)
{
    if (!has(index)) return;
    auto swap = [&](SpriteT *&sprite, int part) {
        const int id = slot(index, part);
        if (sprite && id >= 0)
            if (SpriteT *own = manager.sprite(id)) sprite = own;
    };
    swap(head, Head);
    swap(chest, Body);
    swap(hands, slot(index, Hand) >= 0 ? Hand : Foot);
    swap(feet, Foot);
    swap(tail, Tail);
    swap(wings, Wing);
    swap(hair, Hair);
    swap(shoulders, Shoulder);
}
}}
