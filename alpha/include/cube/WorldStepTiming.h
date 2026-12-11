#pragma once
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <array>
#include "cube/NovaPerf.h"
namespace cube::field_timing {
class WorldStep {
    static std::ofstream &output() {
        static thread_local std::ofstream out=[]{
            const auto *path=_wgetenv(L"NOVA_FRAME_TIMING");
            if(!path || !*path)return std::ofstream{};
            std::ofstream file(std::filesystem::path(std::wstring(path)+L".step-"+std::to_wstring(GetCurrentThreadId())+L".tsv"));
            if(file)file<<"tick_ms\tworld_clock\tstep_ms\tmod_tick\tplayers_clock\tweather\tserver_ai\tspawns\tcreature_steps\tprojectiles\tjournal\n";
            return file;
        }();
        return out;
    }
    ULONGLONG begin=0,last=0;
    long long perfLast=0; // NOVA_FRAME_STATS host-step phases (QueryPerformanceCounter)
    int clock,step;
    std::array<ULONGLONG,8> ms{};
public:
    WorldStep(int time,int dt):clock(time),step(dt) {
        if(nova_perf::active())perfLast=nova_perf::now();
        if(output().is_open())begin=last=GetTickCount64();
    }
    void mark(unsigned index) {
        if(perfLast && index<8) {
            const long long t=nova_perf::now();
            nova_perf::add(nova_perf::Id(nova_perf::HostModTick+index),t-perfLast);perfLast=t;
        }
        if(!begin)return;
        auto now=GetTickCount64();ms[index]=now-last;last=now;
    }
    ~WorldStep() {
        mark(7);
        if(!begin)return;
        if(last-begin<100)return;
        auto &out=output();out<<begin<<'\t'<<clock<<'\t'<<step;
        for(auto t:ms)out<<'\t'<<t;
        out<<std::endl;
    }
};
}
