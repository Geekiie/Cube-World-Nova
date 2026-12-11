#include "Thread.h"
#include "cube/CrashGuard.h"

#include <cerrno>
#include <memory>
#include <process.h>
#include <system_error>

namespace {
unsigned __stdcall ThreadProc(void *argument)
{
    std::unique_ptr<std::function<void()>> task(static_cast<std::function<void()> *>(argument));
    // 2.2.17: this worker's own crash report (terminate handler, stack reserve) and its stack in a hang report.
    cube::crash_guard::thread();
    (*task)();
    return 0;
}
}

HANDLE StartThread(const std::function<void()> &function)
{
    auto *task = new std::function<void()>(function);
    const auto handle = _beginthreadex(nullptr, 0, ThreadProc, task, 0, nullptr);
    if (!handle) {
        const int error = errno;
        delete task;
        throw std::system_error(error, std::generic_category(), "Could not start a game worker");
    }
    return reinterpret_cast<HANDLE>(handle);
}

void JoinThread(HANDLE thread)
{
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
}
