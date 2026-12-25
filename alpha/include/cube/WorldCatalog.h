#pragma once
// Patch 743: the world list (Save/worlds.db) as a program without the game's screens reads and extends it:
// the standalone NovaServer's console lists the same worlds the game lists and adds the ones made there.
// The row layout is GameController::addWorldInfo's (name, seed, four old fields, the difficulty pair).
#include "cube/BytesIO.h"
#include "cube/Database.h"
#include "cube/WorldDifficulty.h"
#include <windows.h>
#include <cstring>
#include <string>
#include <vector>

namespace cube::world_catalog {
struct Row {
    std::string name;
    int seed = 0;
    int difficulty = difficulty::Normal;
};

inline bool readRow(Database &db, int slot, Row &row)
{
    BytesIO bytes;
    bool found = false;
    if (!db.readOptional(std::to_string(slot), bytes, found) || !found)
        return false;
    int length = 0;
    if (!bytes.take(length) || length < 0 || length > bytes.size() - int(sizeof(length) + sizeof(row.seed)))
        return false;
    row.name.resize(size_t(length));
    if (length)
        bytes.read(&row.name[0], length);
    if (!bytes.take(row.seed))
        return false;
    row.difficulty = difficulty::readCatalog(bytes, int(sizeof(length)) + length + int(sizeof(row.seed)) + 16);
    return true;
}
inline int count(Database &db)
{
    BytesIO bytes;
    bool found = false;
    int rows = 0;
    if (!db.readOptional("num", bytes, found) || !found || !bytes.take(rows))
        return 0;
    return rows < 0 ? 0 : rows > 4096 ? 4096 : rows;
}
// Every readable row, in the list's order.
inline std::vector<Row> read(Database &db)
{
    std::vector<Row> rows;
    const int total = count(db);
    for (int slot = 0; slot < total; ++slot) {
        Row row;
        if (readRow(db, slot, row))
            rows.push_back(row);
    }
    return rows;
}
// A new row after the last, and the new count, in one transaction. The count is read again here, so a
// world the game added a moment ago keeps its row.
inline bool append(Database &db, const Row &row)
{
    const int slot = count(db), total = slot + 1, length = int(row.name.size()), zero = 0;
    BytesIO record, counted;
    record.write(&length, sizeof(length));
    if (length)
        record.write(row.name.data(), length);
    record.write(&row.seed, sizeof(row.seed));
    record.write(&zero, sizeof(zero));
    const int size[3] = {0, 0, 0};
    record.write(size, sizeof(size));
    difficulty::writeCatalog(record, row.difficulty);
    counted.write(&total, sizeof(total));
    return db.writePair(std::to_string(slot), record, "num", counted);
}

// The seed a typed text stands for, exactly as the game's world creation screen reads it
// (GameController::onDoneWorld): a number up to 2147483647 is itself; anything else is folded into one.
inline int seedOf(const std::string &text)
{
    long long value = 0;
    bool fits = !text.empty() && text.size() <= 10;
    for (const char c : text) {
        if (c < '0' || c > '9') {
            fits = false;
            break;
        }
        value = value * 10 + (c - '0');
    }
    if (fits && value <= 2147483647LL)
        return int(value);
    unsigned h = 2166136261u;
    for (const unsigned char c : text) {
        h ^= unsigned(c);
        h *= 16777619u;
    }
    return int(h & 0x7fffffffu);
}
// A seed for a box left empty: 1 to 999,999,999, as the game draws it.
inline int randomSeed()
{
    LARGE_INTEGER ticks;
    QueryPerformanceCounter(&ticks);
    unsigned h = unsigned(ticks.QuadPart) ^ unsigned(ticks.QuadPart >> 32) ^ unsigned(GetTickCount64()) * 0x9e3779b1u ^
                 GetCurrentProcessId() * 0x85ebca6bu;
    h ^= h >> 15;
    h *= 0x2c1b3c6du;
    h ^= h >> 12;
    h *= 0x297a2d39u;
    h ^= h >> 15;
    return int(h % 999999999u + 1u);
}

enum { NameLimit = 32 };
// Why a typed name cannot be a world's name (its save is the file Save/world_<name>.db), or null.
inline const char *nameFault(const std::string &name)
{
    if (name.empty())
        return "A world needs a name.";
    if (name.size() > NameLimit)
        return "That name is too long (32 characters at most).";
    for (const unsigned char c : name)
        if (c < 32 || c > 126 || std::strchr("\\/:*?\"<>|", c))
            return "A name can hold letters, digits, spaces and simple marks, but none of \\ / : * ? \" < > |";
    if (name.back() == '.')
        return "A name cannot end with a dot.";
    return nullptr;
}
inline std::string trimmed(const std::string &text)
{
    const auto first = text.find_first_not_of(" \t\r\n"), last = text.find_last_not_of(" \t\r\n");
    return first == std::string::npos ? std::string() : text.substr(first, last - first + 1);
}
inline std::string saveFile(const std::string &name) { return "Save/world_" + name + ".db"; }
inline bool saved(const std::string &name) { return GetFileAttributesA(saveFile(name).c_str()) != INVALID_FILE_ATTRIBUTES; }

// Leave retired rows in their original slots so personal charts, world
// previews, and later catalog writes continue to use the same indices.
bool retiredFile(const std::string &path);
inline bool retiredSlot(int seed,const std::string &name) {
    if(seed>=0)return false;
    const auto number=std::to_string(seed),guest="online_"+number;
    if(name==guest+"_valley")return true;
    if(seed!=-1475701067)return false;
    if(name=="server_"+number || name==guest)return false;
    return name.size()!=guest.size()+9 || name.compare(0,guest.size()+1,guest+"_")!=0 ||
        name.find_first_not_of("0123456789abcdef",guest.size()+1)!=std::string::npos;
}
inline bool retired(int seed,const std::string &name) {
    return seed<0 && (retiredSlot(seed,name) || (saved(name) && retiredFile(saveFile(name))));
}
}
