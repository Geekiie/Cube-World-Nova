#pragma once
#include <windows.h>
#include <array>
#include <fstream>
#include "cube/NovaPerf.h"

namespace cube { namespace field_timing {
enum Phase { BeforeWorldLock,WorldLock,BeforeSimulation,Simulation,Gameplay,
             BeforeRenderLock,RenderLock,Draw,Capture,Present,Count };
struct Sample {
    std::ofstream output;
    bool active=false;
    ULONGLONG start=0,previous=0,end=0,gap=0;
    std::array<ULONGLONG,Count> elapsed{};
    Sample() {
        wchar_t path[32768];
        const DWORD n=GetEnvironmentVariableW(L"NOVA_FRAME_TIMING",path,32768);
        if (!n || n>=32768) return;
        output.open(path,std::ios::out);
        if (output) {
            active=true;
            output<<"start_tick\tend_tick\tbetween_frames\tbefore_world_lock\tworld_lock_wait\tbefore_simulation"
                "\tsimulation\tgameplay\tbefore_render_lock\trender_lock_wait\tdraw\tnative_capture\tpresent\n";
        }
    }
};
inline Sample &sample() { static Sample value; return value; }
inline void begin() {
    nova_perf::frameBegin();
    auto &s=sample(); if (!s.active) return;
    s.start=GetTickCount64(); s.gap=s.end?s.start-s.end:0; s.previous=s.start; s.elapsed.fill(0);
}
inline void mark(Phase phase) {
    nova_perf::phase(unsigned(phase));
    auto &s=sample(); if (!s.active || !s.start) return;
    auto now=GetTickCount64();s.elapsed[phase]+=now-s.previous;s.previous=now;
}
inline void finish() {
    auto &s=sample();
    if (!s.active) { nova_perf::phase(Present); nova_perf::frameEnd(); return; }
    mark(Present);s.end=s.previous;
    if (s.gap+s.end-s.start>=120) {
        s.output<<s.start<<'\t'<<s.end<<'\t'<<s.gap;
        for (auto t:s.elapsed) s.output<<'\t'<<t;
        s.output<<'\n';s.output.flush();
    }
    s.start=0;
    nova_perf::frameEnd();
}
}}
