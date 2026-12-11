#pragma once
#include "cube/Database.h"
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>

namespace cube {
// Only the periodic day/time snapshot uses this connection. A merchant sale,
// character record or dungeon clear still commits on its normal authority.
class WorldClockSave {
    Database peer;
    std::mutex lock;
    std::condition_variable changed;
    std::array<int,2> latest{};
    std::uint64_t issued=0;
    bool stopping=false;
    std::thread writer;

    void work() {
        std::unique_lock<std::mutex> guard(lock);
        std::uint64_t written=0;
        while(!stopping) {
            changed.wait(guard,[&]{return stopping || written!=issued;});
            if(stopping)break;
            const auto serial=issued;
            const auto clock=latest;
            guard.unlock();
            const bool ok=peer.write("time",reinterpret_cast<const char*>(clock.data()),2*sizeof(int));
            guard.lock();
            if(ok)written=serial;
            else changed.wait_for(guard,std::chrono::seconds(1),[&]{return stopping || issued!=serial;});
        }
    }
public:
    bool start(const Database &source) {
        if(!peer.openClockPeer(source))return false;
        try {writer=std::thread(&WorldClockSave::work,this);}
        catch(const std::system_error &) {return false;}
        return true;
    }
    void post(int day,int time) {
        {
            std::lock_guard<std::mutex> guard(lock);
            latest={day,time};++issued;
        }
        changed.notify_one();
    }
    ~WorldClockSave() {
        {
            std::lock_guard<std::mutex> guard(lock);
            stopping=true;
        }
        changed.notify_one();
        if(writer.joinable())writer.join();
    }
};
}
