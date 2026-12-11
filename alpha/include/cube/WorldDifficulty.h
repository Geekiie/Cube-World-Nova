#pragma once
// 2.2.20 (the player: "when youre creating a world, you should be able to select a world difficulty, and in
// world selection it'll show the difficulty with a different color border and a tag with an icon").
//
// A world's difficulty is chosen once, on the world creation screen, and kept by the world:
// - the host keeps it in its save (world_<name>.db, key nova/world/difficulty, one byte 0..3) and the
//   world list keeps a copy in the catalog row (worlds.db, after the row's old fields, so older builds still
//   read the row); a world saved before 2.2.20 has no row and is Normal;
// - guests receive it with the host's revision-7 seed packet (after the archival-story choice), so the
//   host decides and every peer knows it.
// Normal is Alpha's balance. The effects (enemies only; players, pets and townsfolk are untouched):
//                 Story  Normal  Hard  Brutal
//   enemy health   .70    1.00   1.30   1.70     Creature::maxHP
//   enemy damage   .60    1.00   1.30   1.65     Creature::attackPower / spellPower
//   telegraphs    1.40    1.00    .72    .50     wind-up and ground-marker time (the telegraph code reads it)
//   notice radius  .80    1.00   1.15   1.30     CombatBehavior target acquisition
//   specials       .70    1.00   1.20   1.45     how fast an enemy's special-skill delay runs down
//   XP             .85    1.00   1.20   1.45     KillExperience.h worldPace (kills, missions, charting, catches)
#include "cube/BytesIO.h"
#include "cube/Database.h"
#include "cube/KillExperience.h"
#include <atomic>

namespace cube { namespace difficulty {

enum Level : int { Story = 0, Normal = 1, Hard = 2, Brutal = 3, Count = 4 };
constexpr const char *Key = "nova/world/difficulty";

inline int clampLevel(int v) { return v >= Story && v < Count ? v : Normal; }

// The running world's difficulty: the host's from its save (World::setup), a guest's from the seed packet.
inline std::atomic<int> &running() { static std::atomic<int> v{Normal}; return v; }
inline int level() { return clampLevel(running().load(std::memory_order_relaxed)); }
// Sets the running difficulty and the experience pace that follows it (KillExperience.h worldPace: kill XP,
// missions, charting and first catches are scaled there, by the xp row below).
inline void set(int l)
{
    running().store(clampLevel(l), std::memory_order_relaxed);
    kill_xp::setDifficulty(clampLevel(l));
}
// The choice of the creation screen for the world being created; its first setup takes it (then -1).
inline std::atomic<int> &creating() { static std::atomic<int> v{-1}; return v; }

struct Effects { float hp, damage, telegraph, aggro, specials, xp; };
inline const Effects &effects(int l)
{
    static const Effects table[Count] = {
        {.70f, .60f, 1.40f, .80f, .70f, .85f},   // Story
        {1.f, 1.f, 1.f, 1.f, 1.f, 1.f},          // Normal
        {1.30f, 1.30f, .72f, 1.15f, 1.20f, 1.20f}, // Hard
        {1.70f, 1.65f, .50f, 1.30f, 1.45f, 1.45f}, // Brutal
    };
    return table[clampLevel(l)];
}
inline float enemyHp() { return effects(level()).hp; }
inline float enemyDamage() { return effects(level()).damage; }
// Multiply an enemy's anticipation / ground-marker / flash-lead time by this (shorter on harder worlds).
inline float telegraphScale() { return effects(level()).telegraph; }
inline float aggroScale() { return effects(level()).aggro; }
inline float specialRate() { return effects(level()).specials; }
inline float xpScale() { return effects(level()).xp; } // = kill_xp::difficultyScale(level())

inline const wchar_t *name(int l)
{
    static const wchar_t *names[Count] = {L"Story", L"Normal", L"Hard", L"Brutal"};
    return names[clampLevel(l)];
}
// One line for the creation screen.
inline const wchar_t *blurb(int l)
{
    static const wchar_t *lines[Count] = {
        L"Gentler foes, longer warnings.\nEarn a little less experience.",
        L"Standard foes and warnings.\nEarn normal experience.",
        L"Tough foes, shorter warnings.\nEarn more experience.",
        L"Fierce foes, brief warnings.\nEarn much more experience.",
    };
    return lines[clampLevel(l)];
}
// The card border and tag colour (0..1).
inline void color(int l, float rgb[3])
{
    static const float tones[Count][3] = {{.42f, .86f, .52f}, {.38f, .72f, .98f}, {1.f, .64f, .24f}, {.96f, .26f, .26f}};
    const int i = clampLevel(l);
    rgb[0] = tones[i][0]; rgb[1] = tones[i][1]; rgb[2] = tones[i][2];
}
// A 9 x 9 pixel icon, row by row from the top ('#' lit): a heart, a sword, a flame, a skull.
inline const char *const *icon(int l)
{
    static const char *const heart[9] = {".........", ".##...##.", "####.####", "#########", "#########",
                                         ".#######.", "..#####..", "...###...", "....#...."};
    static const char *const sword[9] = {".......##", "......###", ".....###.", "#...###..", ".#.###...",
                                         "..###....", "..##.....", ".#..#....", "#........"};
    static const char *const flame[9] = {"....#....", "...##....", "...###...", "..####.#.", ".######..",
                                         ".#######.", "#########", ".#######.", "..#####.."};
    static const char *const skull[9] = {"..#####..", ".#######.", "#########", "##..#..##", "##..#..##",
                                         "#########", ".###.###.", "..#.#.#..", "..#####.."};
    static const char *const *const all[Count] = {heart, sword, flame, skull};
    return all[clampLevel(l)];
}

// Host, World::setup of a local save: the saved difficulty; a world that has never saved its clock is new
// and takes the creation screen's choice (and keeps it); every other world without the row is Normal.
inline int load(Database &db)
{
    BytesIO saved;
    bool found = false;
    if (db.readOptional(Key, saved, found) && found && saved.size() == 1) return clampLevel(saved.data()[0]);
    const int chosen = creating().exchange(-1);
    BytesIO clock;
    bool clocked = false;
    if (chosen < 0 || !db.readOptional("time", clock, clocked) || clocked) return Normal;
    const char value = char(clampLevel(chosen));
    db.writeLater(Key, &value, 1);
    return clampLevel(chosen);
}

// The world list's catalog row: the difficulty follows the row's old fields as a tagged pair, so a row
// written before 2.2.20 (no tag) reads Normal and older builds ignore the extra bytes.
constexpr int CatalogTag = 0x4e444946; // "NDIF"
inline void writeCatalog(BytesIO &row, int l)
{
    const int tag = CatalogTag, value = clampLevel(l);
    row.write(&tag, sizeof(tag));
    row.write(&value, sizeof(value));
}
inline int readCatalog(const BytesIO &row, int offset)
{
    if (offset < 0 || offset + 8 > row.size()) return Normal;
    int tag = 0, value = Normal;
    memcpy(&tag, row.m_data.data() + offset, sizeof(tag));
    memcpy(&value, row.m_data.data() + offset + 4, sizeof(value));
    return tag == CatalogTag ? clampLevel(value) : Normal;
}

}} // namespace cube::difficulty
