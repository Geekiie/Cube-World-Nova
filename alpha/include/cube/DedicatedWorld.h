#pragma once
// Patch 743 (the player: NovaServer "is just going to act as a standalone server so I don't need to be in the
// game to host"). A NovaServer started on its own opens one of the game's own saves (Save/world_<name>.db)
// and keeps it open for as long as it runs. It says which one on a small named page of shared memory, so
// a game on the same PC can tell: the game then joins that server instead of opening the save a second
// time, and keeps the world's own name there, so the traveler stands where they stood alone and has the
// same map (as a host has through the game's Host toggle, Hosting.h). The page goes with the server's
// process, however it ends.
#include <windows.h>
#include <cstring>
#include <string>

namespace cube::dedicated {
struct Held {
    bool any = false; // a server started on its own is running on this PC
    int seed = 0;
    std::string name; // the world's name, as the save's file has it
};

namespace detail {
struct Page {
    unsigned magic;
    unsigned process;
    int seed;
    int length;
    char name[240];
};
inline constexpr unsigned Magic = 0x4e564453u; // "NVDS"
inline constexpr wchar_t PageName[] = L"Local\\NovaServerHeldWorld";
}

// The server: says which world it holds. The handle stays open until the server ends.
inline HANDLE publish(int seed, const std::string &name)
{
    using namespace detail;
    const HANDLE page = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Page), PageName);
    if (!page)
        return nullptr;
    if (void *view = MapViewOfFile(page, FILE_MAP_WRITE, 0, 0, sizeof(Page))) {
        Page filled{};
        filled.magic = Magic;
        filled.process = GetCurrentProcessId();
        filled.seed = seed;
        filled.length = int(name.size() < sizeof(filled.name) ? name.size() : sizeof(filled.name) - 1);
        std::memcpy(filled.name, name.data(), size_t(filled.length));
        std::memcpy(view, &filled, sizeof(filled));
        UnmapViewOfFile(view);
    }
    return page;
}

// The game: the world a server on this PC holds, if one is running.
inline Held held()
{
    using namespace detail;
    Held out;
    const HANDLE page = OpenFileMappingW(FILE_MAP_READ, FALSE, PageName);
    if (!page)
        return out;
    if (const void *view = MapViewOfFile(page, FILE_MAP_READ, 0, 0, sizeof(Page))) {
        Page read{};
        std::memcpy(&read, view, sizeof(read));
        UnmapViewOfFile(view);
        if (read.magic == Magic && read.length > 0 && read.length < int(sizeof(read.name))) {
            out.any = true;
            out.seed = read.seed;
            out.name.assign(read.name, size_t(read.length));
        }
    }
    CloseHandle(page);
    return out;
}
inline bool holds(int seed, const std::string &name)
{
    const Held now = held();
    return now.any && now.seed == seed && _stricmp(now.name.c_str(), name.c_str()) == 0;
}

// The other way round: a game that has a save open to play alone holds a named mark for it, so the
// server's console can ask the player to leave that world before it opens the same save.
namespace detail {
inline std::wstring markName(const std::string &world)
{
    std::wstring name = L"Local\\NovaWorldPlayedAlone-";
    for (unsigned char c : world) {
        static const wchar_t digits[] = L"0123456789abcdef";
        if (c >= 'A' && c <= 'Z')
            c = static_cast<unsigned char>(c - 'A' + 'a');
        name.push_back(digits[c >> 4]);
        name.push_back(digits[c & 15]);
    }
    return name;
}
inline HANDLE &mark()
{
    static HANDLE held = nullptr;
    return held;
}
}
// The game, before it opens a world's save alone (an empty name: no save, as for a guest or the menu).
inline HANDLE claim(const std::string &world)
{
    return world.empty() ? nullptr : CreateMutexW(nullptr, FALSE, detail::markName(world).c_str());
}
// ...and once the world before it is closed: the earlier mark goes.
inline void settle(HANDLE claimed)
{
    if (detail::mark())
        CloseHandle(detail::mark());
    detail::mark() = claimed;
}
// The server: a game on this PC is playing this world alone.
inline bool playedAlone(const std::string &world)
{
    const HANDLE open = world.empty() ? nullptr : OpenMutexW(SYNCHRONIZE, FALSE, detail::markName(world).c_str());
    if (open)
        CloseHandle(open);
    return open != nullptr;
}
}
