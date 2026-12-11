#pragma once
// 2.2.11: an opt-in trace of the night population (NightRoster.h), for the lead's in-game check.
//   NOVA_NIGHT_TRACE=<path>  appends TSV lines to <path> (host side only):
//     gen     a night slot of a generated zone: placed (race, members, level, window, place) or
//             the gate that dropped it (record, town, field, water, floor);
//     spawn   a night creature created by the spawn loop (WorldUpdate.cpp), with the game time and
//             the nearest traveler's distance;
//     held    a starter-meadow night hostile held back because a traveler below level 3 is near;
//     census  every 5 s (RoadAmbush.inl ambush::tick): living night creatures, how many within
//             100 blocks of a traveler, the nearest one's distance and race;
//     depart  a night creature told to leave at dawn.
// Nothing runs unless the variable is set: one cached pointer test per call.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <mutex>

namespace cube { namespace night {

inline std::FILE *traceFile()
{
    static std::FILE *file = [] () -> std::FILE * {
        const wchar_t *path = _wgetenv(L"NOVA_NIGHT_TRACE");
        if (!path || !*path) return nullptr;
        std::FILE *f = nullptr;
        if (_wfopen_s(&f, path, L"a") != 0) return nullptr;
        return f;
    }();
    return file;
}
inline bool tracing() { return traceFile() != nullptr; }
inline void trace(const char *format, ...)
{
    std::FILE *f = traceFile();
    if (!f) return;
    static std::mutex lock;
    std::lock_guard<std::mutex> guard(lock);
    va_list args;
    va_start(args, format);
    std::vfprintf(f, format, args);
    va_end(args);
    std::fputc('\n', f);
    std::fflush(f);
}

} }
