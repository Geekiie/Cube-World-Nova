// Runs a callable on a new Windows thread.
#pragma once
#include <windows.h>
#include <functional>

// The caller owns a joinable handle. JoinThread waits and closes it.
HANDLE StartThread(const std::function<void()> &function);
void JoinThread(HANDLE thread);
