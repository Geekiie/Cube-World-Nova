// Returning from a worker must leave a valid waitable handle owned by its caller.
#include "Thread.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <vector>

int main()
{
    DWORD before=0, after=0;
    assert(GetProcessHandleCount(GetCurrentProcess(),&before));
    std::atomic<unsigned> returned{0};
    for(int round=0;round<16;++round) {
        std::vector<HANDLE> workers;
        for(int i=0;i<8;++i)
            workers.push_back(StartThread([&returned](){ ++returned; }));
        assert(WaitForMultipleObjects(DWORD(workers.size()),workers.data(),TRUE,5000)==WAIT_OBJECT_0);
        // Reuse windows handles as a second player arrives after the first left.
        HANDLE gate=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        assert(gate);
        HANDLE peer=StartThread([gate](){ assert(WaitForSingleObject(gate,5000)==WAIT_OBJECT_0); });
        for(HANDLE worker:workers) {
            assert(GetThreadId(worker)!=0);
            assert(WaitForSingleObject(worker,0)==WAIT_OBJECT_0);
            JoinThread(worker);
        }
        assert(WaitForSingleObject(peer,0)==WAIT_TIMEOUT);
        assert(SetEvent(gate));
        JoinThread(peer);
        CloseHandle(gate);
    }
    assert(returned==128);
    assert(GetProcessHandleCount(GetCurrentProcess(),&after));
    assert(after<=before+2);
    std::puts("128 exited workers stayed joinable; every subsequent peer retained its open gate.");
}
