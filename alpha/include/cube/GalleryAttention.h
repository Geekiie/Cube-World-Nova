#pragma once
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <algorithm>
namespace cube::gallery_attention {
// The occupied area follows the population and the frame budget. World::update
// beats once per step; the smoothed step period is the host's real frame time.
struct Pace { std::chrono::steady_clock::time_point last{}; float frame=33.f; };
inline thread_local Pace pace;
inline void beat() {
    const auto now=std::chrono::steady_clock::now();
    if(pace.last!=std::chrono::steady_clock::time_point{}) {
        const float ms=std::clamp(std::chrono::duration<float,std::milli>(now-pace.last).count(),0.f,1000.f);
        pace.frame+=(ms-pace.frame)*.04f;
    }
    pace.last=now;
}
// 0 while steps take 45 ms or less, 1 from 120 ms.
inline float load() { return std::clamp((pace.frame-45.f)/75.f,0.f,1.f); }
// Reach (blocks) inside which a settlement's people keep full cadence (32 ms
// thinking); a struggling host draws it in. 2.2.3 widened it to 196/236 blocks
// for towns and cities, which roughly doubled the full-cadence residents of a
// city (each ~8x the behaviour updates of a deferred one). 2.2.4 keeps 2.2.1's
// 164 blocks for every settlement; the radius argument is kept for callers.
inline int occupiedReach(float /*settlementRadius*/) {
    return int(164.f*(1.f-.45f*load()));
}
inline unsigned interval(bool separate,unsigned long long actor) {
    if(!separate)return 32;
    // Stagger independent workers so a simultaneous change of level does
    // not bunch the town's offscreen decisions into one long frame.
    const unsigned spread=196+unsigned((actor^(actor>>13))*2654435761u%101u);
    // Off-screen workers think up to three times less often on a slow host.
    return unsigned(float(spread)*(1.f+2.f*load()));
}
struct Receipt {
    using Clock=std::chrono::steady_clock;
    const wchar_t *path=_wgetenv(L"NOVA_GALLERY_TIMING");
    std::ofstream file;
    Clock::time_point next{};
    unsigned calls[2]{},deferred=0;
    double cost[2]{},worst=0;
    long long slowActor=0;
    void visit(bool remote,double ms,long long actor) {
        ++calls[remote];cost[remote]+=ms;
        if(ms>worst){worst=ms;slowActor=actor;}
    }
    void flush(int clock,int level,int room,int other) {
        const auto now=Clock::now();
        if(now<next)return;
        next=now+std::chrono::seconds(1);
        if(!file.is_open()){
            const std::filesystem::path target(path);
            file.open(target,std::ios::app);
            if(file && file.tellp()==std::streampos(0))
                file<<"world_ms\tvisitor_foot_z\tattached_same_level\tattached_other_level\tordinary_decisions\tseparate_decisions\tdeferred\tordinary_ms\tseparate_ms\tworst_ms\tactor\n";
        }
        if(file)file<<clock<<'\t'<<level<<'\t'<<room<<'\t'<<other<<'\t'<<calls[0]<<'\t'<<calls[1]
            <<'\t'<<deferred<<'\t'<<cost[0]<<'\t'<<cost[1]<<'\t'<<worst<<'\t'<<slowActor<<std::endl;
        calls[0]=calls[1]=deferred=0;cost[0]=cost[1]=worst=0;slowActor=0;
    }
};
}
