#pragma once
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <winsock2.h>
#include <windows.h>

namespace cube::playtest {
// These are observations of the ordinary socket and world queues. Each process
// owns its file. The cap also bounds a long session with a missing region.
inline bool tracingZoneStream() {
    static const bool enabled=[]() {
        const wchar_t *file=_wgetenv(L"NOVA_FIELD_SURVEY");
        return file && *file;
    }();
    return enabled;
}
inline void zoneStream(const char *stage,int x=-1,int y=-1,int peer=-1,
                       int base=-1,int objects=-1,int prefix=-1) {
    if(!tracingZoneStream())return;
    static std::mutex guard;
    const std::lock_guard<std::mutex> hold(guard);
    static unsigned rows=0;
    if(rows>=8192)return;
    static std::ofstream log(std::filesystem::path(std::wstring(_wgetenv(L"NOVA_FIELD_SURVEY"))+
                                                   L".zone-stream.tsv"),std::ios::app);
    if(!log)return;
    if(!rows && log.tellp()==0)log<<"tick_ms\tstage\tzone_x\tzone_y\tpeer\tbase\tobjects\tprefix\n";
    ++rows;
    log<<GetTickCount64()<<'\t'<<stage<<'\t'<<x<<'\t'<<y<<'\t'<<peer<<'\t'
       <<base<<'\t'<<objects<<'\t'<<prefix<<'\n';
    log.flush();
}
}
