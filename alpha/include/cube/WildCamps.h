#pragma once
// Hostile settlements in the wild (2.2.9, the player: "Make like goblin camps and other kinds of enemy
// settlements that you can find in the wilderness"). notes229/enemy-camps.md has the design.
//
// Revision-7 living worlds only. About one land (2,048-block scenery square) in five holds a
// camp of one faction that fits its country, in one zone of its inner six-by-six, never in the
// first meadow ring, within 3,400 blocks of the first town, near a town's ground, a road or its
// verge, water, a dungeon or anything already built. The camp is laid by zone generation from
// voxels and Alpha's own objects (tents, campfire, barrels, crates, sacks, chest), so client and
// host build the same thing and nothing new is saved: the zone delta keeps the chest's opened
// state, the spawns' timers and the cage door.
//
// A camp's people are ordinary zone spawns appended after every other actor (save ordinals
// keep their meaning), at the region's level band (WollayDifficulty.h encounterLevel): members
// band+0..2, the chief band+3 (rarity 2, about 2.5x health, bigger, carries a blue piece and a
// purse). The whole camp takes up a fight together. A killed member rests two days, the chief
// five. Some camps keep a captive in a cage; the door opens when the chief falls, and the captive
// gives the rescuer what was hidden from the camp.
//
// Creature tag (questZone[2], synchronized):
//   0x5743 0000 | faction << 12 | role << 8 | state << 4 | aux (the captive's door side 0..3)
#include <list>

namespace cube {
class World;
class Zone;
struct Spawn;

namespace wildcamps {

constexpr int Tag = 0x57430000; // 'WC'
enum Faction { Goblin, Orc, Gnoll, Lizard, Undead, Troll, Frost, Desert, Hive, FactionCount };
enum Role { Member, Sitter, Guard, Lookout, Chief, Captive };
enum State { Calm, Alert, Freed, Thanked };

inline bool actor(int t) { return (t & 0xffff0000) == Tag; }
inline int factionOf(int t) { return (t >> 12) & 15; }
inline int roleOf(int t) { return (t >> 8) & 15; }
inline int stateOf(int t) { return (t >> 4) & 15; }
inline int auxOf(int t) { return t & 15; }
inline int tag(int faction, int role, int state, int aux)
{
    return Tag | ((faction & 15) << 12) | ((role & 15) << 8) | ((state & 15) << 4) | (aux & 15);
}
inline int restate(int t, int state) { return (t & ~0xf0) | ((state & 15) << 4); }
// A captive is nobody's enemy (World::areEnemies): its captors leave it in the cage.
inline bool spared(int a, int b)
{
    return (actor(a) && ((a >> 8) & 15) == Captive) || (actor(b) && ((b >> 8) & 15) == Captive);
}

// What kind of place a faction keeps, for text ("a goblin camp"), and what its people say when
// a traveler talks to them or the chief raises the camp. Both describe; neither instructs.
const wchar_t *placeName(int faction);
const wchar_t *line(int tag);

// ---- Lookup for other systems (quest-scenarios: guild jobs that point at a camp) ----
// A planned camp: its land, its zone, the zone's centre (the camp stands within ~90 blocks of
// it), faction and the level band of its members (the chief is band+3).
struct Site {
    int landX = 0, landY = 0, zoneX = 0, zoneY = 0, x = 0, y = 0, faction = -1, level = 1;
};
// The camp planned for one land (landX = block x / 2048), or false. Pure: the seed, the
// region records and cells of that land and its eight neighbours (their regions must be loaded;
// false when not). Client and host agree.
bool plan(World &, int landX, int landY, Site &);
// The nearest planned camp of a faction (-1 any) whose zone centre lies within reach blocks of
// x, y. Searches the lands in a square of side 2*reach; keep reach under ~6,000.
bool nearest(World &, int x, int y, int faction, int reach, Site &);
// Whether the planned camp really stands: 1 when its zone is loaded and holds its people,
// 0 when the zone is loaded but the ground refused it, -1 when the zone is not loaded.
// cleared (optional) is set when the chief is dead and resting.
int standing(World &, const Site &, bool *cleared = nullptr);

// ---- Hooks ----
// WorldGeneration.cpp, after every other actor of the zone (the end of generateZone's actor
// passes): lays the camp and appends its spawns and objects.
void build(World &, Zone &);
// WorldGeneration.cpp, the spawns' look and gear loop, after the other dress calls.
void dress(World &, Spawn &);
// World.cpp, where a killed spawn's respawn timer is set: camp people rest for days.
void rest(World &, Zone &, Spawn &);

} }
