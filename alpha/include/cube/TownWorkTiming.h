#pragma once
#include <array>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string>

namespace cube::town_work {
enum Task {PathExpand,PathFollow,PathRebuild,WardRoutine,HouseholdRoutine,Purchase,HouseStorage,CatchLanding,CatchStorage,CatchPage,Count};
using Clock=std::chrono::steady_clock;
struct Reading {unsigned long long calls=0;double total=0.,worst=0.;long long actor=0;};
struct Record {
    std::filesystem::path path;
    std::ofstream file;
    std::array<Reading,Count> tasks{};
    Clock::time_point next{};
    Record() {
        const auto *prefix=_wgetenv(L"NOVA_GALLERY_TIMING");
        if(!prefix || !*prefix)prefix=_wgetenv(L"NOVA_FIELD_SURVEY");
        if(prefix && *prefix)path=std::wstring(prefix)+L".town-work.tsv";
    }
};
inline thread_local Record record;
struct Measure {
    Task task;
    long long actor;
    Clock::time_point start{};
    Measure(Task kind,long long id):task(kind),actor(id) {
        if(!record.path.empty())start=Clock::now();
    }
    ~Measure() {
        if(record.path.empty())return;
        const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        auto &r=record.tasks[task];
        ++r.calls;r.total+=ms;
        if(ms>r.worst){r.worst=ms;r.actor=actor;}
    }
};
inline void flush(int worldMs) {
    if(record.path.empty())return;
    const auto now=Clock::now();
    if(now<record.next)return;
    record.next=now+std::chrono::seconds(1);
    if(!record.file.is_open()) {
        record.file.open(record.path,std::ios::app);
        if(record.file && record.file.tellp()==std::streampos(0))
            record.file<<"world_ms\toperation\tcalls\ttotal_ms\tworst_ms\tworst_actor\n";
    }
    const char *names[]={"expand-route","follow-route","rebuild-route","ward-decision","household-decision","counter-purchase","home-storage","catch-landing","catch-storage","catch-page"};
    if(record.file) {
        for(int i=0;i<Count;++i) {
            auto &r=record.tasks[i];
            if(r.calls)record.file<<worldMs<<'\t'<<names[i]<<'\t'<<r.calls<<'\t'<<std::fixed<<std::setprecision(3)
                <<r.total<<'\t'<<r.worst<<'\t'<<r.actor<<'\n';
        }
        record.file.flush();
    }
    record.tasks={};
}
}
