#pragma once
// 2.2.15 (the player: "my game just crashed" and Windows kept no report, no dump, nothing in client.log).
// A crash report for the client and the server. install() is called first thing in WinMain/main:
// - SetUnhandledExceptionFilter for every fatal SEH exception (access violation, divide, ...), plus a
//   vectored handler for a stack overflow (which the filter cannot handle on the exhausted stack), and
//   the CRT's terminate, abort, pure-call and invalid-parameter paths;
// - the report is written on a fresh thread (its own stack) into <install>\nova\logs\:
//   crash-<date>-<side>.dmp (MiniDumpWriteDump: the threads' stacks plus memory they point to, small)
//   and crash.log (appended: the exception code and address, the faulting module and offset, the
//   call stack, symbolised when the .pdb sits beside the exe, else module+offset, the last frame
//   stage and the last 200 lines of the side's log).
// Everything the handler needs (paths, buffers) is set up by install(), so a crash allocates little.
// stage(name) marks the frame's current stage (a static string) for the report.
#include <windows.h>
#include <dbghelp.h>
#include <tlhelp32.h>
#include <intrin.h>
#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <csignal>
#include <cstring>
#include <ctime>
#include <exception>
#pragma comment(lib, "dbghelp.lib")

namespace cube::crash_guard {
struct Data {
    wchar_t logs[MAX_PATH] = {};      // <install>\nova\logs
    wchar_t side[16] = {};
    char text[96 * 1024] = {};        // the report is composed here
    char tail[48 * 1024] = {};        // the log's last bytes
    std::atomic<long> taken{0};
    std::atomic<const char *> stage{"start"};
    EXCEPTION_POINTERS *pointers = nullptr;
    EXCEPTION_RECORD record = {};
    CONTEXT context = {};
    DWORD thread = 0;
    const char *reason = "";
};
inline Data &data() { static Data d; return d; }
inline void stage(const char *name) { data().stage.store(name, std::memory_order_relaxed); }

inline void append(size_t &n, const char *format, ...) {
    auto &d = data();
    if (n >= sizeof(d.text) - 1) return;
    va_list args;
    va_start(args, format);
    const int w = _vsnprintf_s(d.text + n, sizeof(d.text) - n, _TRUNCATE, format, args);
    va_end(args);
    n = w < 0 ? sizeof(d.text) - 1 : n + size_t(w);
}
inline const char *codeName(DWORD code) {
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION: return "access violation";
    case EXCEPTION_STACK_OVERFLOW: return "stack overflow";
    case EXCEPTION_INT_DIVIDE_BY_ZERO: return "integer divide by zero";
    case EXCEPTION_ILLEGAL_INSTRUCTION: return "illegal instruction";
    case EXCEPTION_IN_PAGE_ERROR: return "in-page error (the file or disk under mapped memory failed)";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "array bounds exceeded";
    case EXCEPTION_DATATYPE_MISALIGNMENT: return "datatype misalignment";
    case EXCEPTION_PRIV_INSTRUCTION: return "privileged instruction";
    case 0xE06D7363: return "unhandled C++ exception";
    case 0xC0000409: return "stack buffer overrun / fast fail";
    case 0xC0000374: return "heap corruption";
    case 0xC0000017: return "out of memory";
    default: return "exception";
    }
}
// The module holding an address and the offset into it.
inline void where(DWORD64 address, char *out, size_t size) {
    HMODULE module = nullptr;
    char path[MAX_PATH] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(static_cast<uintptr_t>(address)), &module) && module)
        GetModuleFileNameA(module, path, MAX_PATH);
    const char *name = std::strrchr(path, '\\');
    name = name ? name + 1 : path;
    _snprintf_s(out, size, _TRUNCATE, "%s+0x%llx", name,
                module ? (unsigned long long)(address - DWORD64(uintptr_t(module))) : (unsigned long long)address);
}
inline void writeReport() {
    auto &d = data();
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t dump[MAX_PATH], log[MAX_PATH];
    _snwprintf_s(dump, MAX_PATH, _TRUNCATE, L"%s\\crash-%04d%02d%02d-%02d%02d%02d-%s.dmp", d.logs, t.wYear, t.wMonth,
                 t.wDay, t.wHour, t.wMinute, t.wSecond, d.side);
    _snwprintf_s(log, MAX_PATH, _TRUNCATE, L"%s\\crash.log", d.logs);
    CreateDirectoryW(d.logs, nullptr);
    HANDLE process = GetCurrentProcess();
    HANDLE thread = OpenThread(THREAD_ALL_ACCESS, FALSE, d.thread);
    // The minidump first: it is the most useful part when the rest goes wrong.
    HANDLE file = CreateFileW(dump, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    bool dumped = false;
    if (file != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION info{};
        EXCEPTION_POINTERS pointers{&d.record, &d.context};
        info.ThreadId = d.thread;
        info.ExceptionPointers = &pointers;
        info.ClientPointers = FALSE;
        const auto type = MINIDUMP_TYPE(MiniDumpWithIndirectlyReferencedMemory | MiniDumpScanMemory |
                                        MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules);
        dumped = MiniDumpWriteDump(process, GetCurrentProcessId(), file, type, &info, nullptr, nullptr) != FALSE;
        CloseHandle(file);
    }
    size_t n = 0;
    char at[MAX_PATH + 32];
    where(DWORD64(uintptr_t(d.record.ExceptionAddress)), at, sizeof(at));
    append(n, "==== %04d-%02d-%02d %02d:%02d:%02d %ls crash ====\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute,
           t.wSecond, d.side);
    append(n, "reason: %s\r\nexception 0x%08lx (%s) at %s, thread %lu\r\n", d.reason, d.record.ExceptionCode,
           codeName(d.record.ExceptionCode), at, d.thread);
    if (d.record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && d.record.NumberParameters >= 2)
        append(n, "%s address 0x%08llx\r\n",
               d.record.ExceptionInformation[0] == 0 ? "reading" : d.record.ExceptionInformation[0] == 1 ? "writing" : "executing",
               (unsigned long long)d.record.ExceptionInformation[1]);
    append(n, "frame stage: %s\r\ndump: %ls (%s)\r\nstack:\r\n", d.stage.load(), dump, dumped ? "written" : "failed");
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES | SYMOPT_FAIL_CRITICAL_ERRORS);
    const bool symbols = SymInitialize(process, nullptr, TRUE) != FALSE;
    CONTEXT context = d.context;
    STACKFRAME64 frame{};
#if defined(_M_IX86)
    const DWORD machine = IMAGE_FILE_MACHINE_I386;
    frame.AddrPC.Offset = context.Eip; frame.AddrStack.Offset = context.Esp; frame.AddrFrame.Offset = context.Ebp;
#else
    const DWORD machine = IMAGE_FILE_MACHINE_AMD64;
    frame.AddrPC.Offset = context.Rip; frame.AddrStack.Offset = context.Rsp; frame.AddrFrame.Offset = context.Rbp;
#endif
    frame.AddrPC.Mode = frame.AddrStack.Mode = frame.AddrFrame.Mode = AddrModeFlat;
    for (int i = 0; i < 64 && thread; ++i) {
        if (!StackWalk64(machine, process, thread, &frame, &context, nullptr, SymFunctionTableAccess64,
                         SymGetModuleBase64, nullptr) || !frame.AddrPC.Offset)
            break;
        where(frame.AddrPC.Offset, at, sizeof(at));
        char buffer[sizeof(SYMBOL_INFO) + 256] = {};
        auto *symbol = reinterpret_cast<SYMBOL_INFO *>(buffer);
        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        symbol->MaxNameLen = 255;
        DWORD64 displacement = 0;
        IMAGEHLP_LINE64 line{};
        line.SizeOfStruct = sizeof(line);
        DWORD column = 0;
        if (symbols && SymFromAddr(process, frame.AddrPC.Offset, &displacement, symbol)) {
            if (SymGetLineFromAddr64(process, frame.AddrPC.Offset, &column, &line))
                append(n, "  %2d %s  %s  (%s:%lu)\r\n", i, at, symbol->Name, line.FileName, line.LineNumber);
            else
                append(n, "  %2d %s  %s+0x%llx\r\n", i, at, symbol->Name, (unsigned long long)displacement);
        } else
            append(n, "  %2d %s\r\n", i, at);
    }
    if (symbols) SymCleanup(process);
    if (thread) CloseHandle(thread);
    // The side's own log, last 200 lines.
    wchar_t side[MAX_PATH];
    _snwprintf_s(side, MAX_PATH, _TRUNCATE, L"%s\\%s.log", d.logs, d.side);
    HANDLE in = CreateFileW(side, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (in != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER size{};
        GetFileSizeEx(in, &size);
        LARGE_INTEGER from{};
        from.QuadPart = size.QuadPart > LONGLONG(sizeof(d.tail) - 1) ? size.QuadPart - LONGLONG(sizeof(d.tail) - 1) : 0;
        SetFilePointerEx(in, from, nullptr, FILE_BEGIN);
        DWORD got = 0;
        ReadFile(in, d.tail, DWORD(sizeof(d.tail) - 1), &got, nullptr);
        CloseHandle(in);
        d.tail[got] = 0;
        const char *start = d.tail + got;
        for (int lines = 0; start > d.tail; --start)
            if (start[-1] == '\n' && ++lines > 200) break;
        append(n, "last log lines (%ls):\r\n%s\r\n", side, start);
    }
    append(n, "\r\n");
    HANDLE out = CreateFileW(log, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out != INVALID_HANDLE_VALUE) {
        DWORD wrote = 0;
        WriteFile(out, d.text, DWORD(n), &wrote, nullptr);
        FlushFileBuffers(out);
        CloseHandle(out);
    }
}
inline DWORD WINAPI reportThread(void *) { writeReport(); return 0; }
// Patch 704 (the player, 2026-12-07: "I ran it and my game crashed instantly", and crash.log had nothing): a heap
// fault is raised by the thread that holds the heap's lock, and the full report (dbghelp, the minidump) needs
// the heap, so its thread waited for that lock for ever; the crashed thread waited 60 s for the report and the
// window stood frozen with nothing written. The crashed thread now writes a brief entry itself first, using
// no heap: the reason, the stage and its own call stack as module+offset (the .pdb names them afterwards).
inline void briefAdd(char *text, size_t size, size_t &n, const char *format, ...) {
    if (n >= size - 1) return;
    va_list args;
    va_start(args, format);
    const int w = _vsnprintf_s(text + n, size - n, _TRUNCATE, format, args);
    va_end(args);
    n = w < 0 ? size - 1 : n + size_t(w);
}
inline void brief() {
    auto &d = data();
    char text[6000];
    size_t n = 0;
    SYSTEMTIME t;
    GetLocalTime(&t);
    char at[MAX_PATH + 32];
    where(DWORD64(uintptr_t(d.record.ExceptionAddress)), at, sizeof(at));
    briefAdd(text, sizeof(text), n, "==== %04d-%02d-%02d %02d:%02d:%02d %ls crash, brief entry (the full report follows if it can be written) ====\r\n",
             t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, d.side);
    briefAdd(text, sizeof(text), n, "reason: %s\r\nexception 0x%08lx (%s) at %s, thread %lu\r\nframe stage: %s\r\nstack:\r\n", d.reason,
             d.record.ExceptionCode, codeName(d.record.ExceptionCode), at, d.thread, d.stage.load());
#if defined(_M_IX86)
    // The frame chain, each link checked before it is read.
    DWORD pc = d.context.Eip;
    const DWORD *frame = reinterpret_cast<const DWORD *>(uintptr_t(d.context.Ebp));
    for (int i = 0; i < 48 && pc; ++i) {
        where(pc, at, sizeof(at));
        briefAdd(text, sizeof(text), n, "  %2d %s\r\n", i, at);
        MEMORY_BASIC_INFORMATION memory{};
        if (!frame || (uintptr_t(frame) & 3) || !VirtualQuery(frame, &memory, sizeof(memory)) || memory.State != MEM_COMMIT ||
            (memory.Protect & (PAGE_NOACCESS | PAGE_GUARD)) ||
            uintptr_t(frame) + 8 > uintptr_t(memory.BaseAddress) + memory.RegionSize)
            break;
        const DWORD *next = reinterpret_cast<const DWORD *>(uintptr_t(frame[0]));
        pc = frame[1];
        if (next <= frame) break;
        frame = next;
    }
#endif
    briefAdd(text, sizeof(text), n, "\r\n");
    wchar_t log[MAX_PATH];
    _snwprintf_s(log, MAX_PATH, _TRUNCATE, L"%s\\crash.log", d.logs);
    CreateDirectoryW(d.logs, nullptr);
    HANDLE out = CreateFileW(log, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out != INVALID_HANDLE_VALUE) {
        DWORD wrote = 0;
        WriteFile(out, text, DWORD(n), &wrote, nullptr);
        FlushFileBuffers(out);
        CloseHandle(out);
    }
}
// Records the crash once and writes the report on a thread with its own stack; the crashed thread
// waits for it (at most 60 s), then the process ends.
inline void report(EXCEPTION_POINTERS *pointers, const char *reason) {
    auto &d = data();
    if (d.taken.exchange(1)) { Sleep(60000); return; }
    d.reason = reason;
    d.thread = GetCurrentThreadId();
    if (pointers && pointers->ExceptionRecord) d.record = *pointers->ExceptionRecord;
    if (pointers && pointers->ContextRecord) d.context = *pointers->ContextRecord;
    else {
        RtlCaptureContext(&d.context);
        d.record.ExceptionAddress = _ReturnAddress();
    }
    brief();
    // A heap fault's full report cannot take the heap (above): it gets eight seconds, not sixty.
    const DWORD patience = d.record.ExceptionCode == 0xC0000374 ? 8000 : 60000;
    HANDLE worker = CreateThread(nullptr, 256 * 1024, reportThread, nullptr, 0, nullptr);
    if (worker) { WaitForSingleObject(worker, patience); CloseHandle(worker); }
    else writeReport();
}
inline LONG WINAPI unhandled(EXCEPTION_POINTERS *pointers) {
    report(pointers, "unhandled exception");
    TerminateProcess(GetCurrentProcess(), pointers && pointers->ExceptionRecord ? pointers->ExceptionRecord->ExceptionCode : 3);
    return EXCEPTION_EXECUTE_HANDLER;
}
inline LONG WINAPI vectored(EXCEPTION_POINTERS *pointers) {
    // Only what no handler can recover from; everything else goes on to the program's own handlers.
    const DWORD code = pointers->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_STACK_OVERFLOW || code == 0xC0000374 /* heap corruption */) {
        report(pointers, code == EXCEPTION_STACK_OVERFLOW ? "stack overflow" : "heap corruption");
        TerminateProcess(GetCurrentProcess(), code);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
inline void raised(const char *reason) {
    report(nullptr, reason);
    TerminateProcess(GetCurrentProcess(), 3);
}
// ---- 2.2.17 (FREEZES/CRASH F) -----------------------------------------------------------------------
// The player: creating a new world "crashed the game" and nothing was written. The mod loader ended the
// process with ExitProcess(3) after a Lua error (lantern-vale's zone.generate), a path no exception
// handler sees. fatal() is a deliberate stop that still leaves the report (crash.log with the reason,
// the dump), then ends the process with the code.
inline char *reasonText() { static char text[1024] = {}; return text; }
inline void fatal(const char *reason, UINT code = 3) {
    auto &d = data();
    if (!d.logs[0]) wcscpy_s(d.logs, L"nova\\logs");
    if (!d.side[0]) wcscpy_s(d.side, L"process");
    strncpy_s(reasonText(), 1024, reason ? reason : "fatal error", _TRUNCATE);
    report(nullptr, reasonText());
    TerminateProcess(GetCurrentProcess(), code);
}

// The hang watch: the client's message loop beats once a loop; when the main thread has not beaten for
// the limit (it is stuck: Windows shows "not responding" after 5 s), crash.log gets a "hang" entry with
// the frame stage and the call stacks of the main thread and of every worker started through StartThread
// (which one holds what the frame waits for). Nothing is suspended for longer than reading a thread's
// registers, and the game goes on; at most 3 entries a run, one per stuck spell.
struct Watch {
    std::atomic<DWORD> beat{0};
    std::atomic<DWORD> threads[32] = {};
    std::atomic<int> count{0};
    DWORD main = 0;
    DWORD limit = 12000;
    char text[64 * 1024] = {};
    // 2.2.19 (RENDER C): the game window (its state goes into the entry) and the main thread's note of
    // its last frame (main.cpp: what the GPU was given), so a hang inside Present says what preceded it.
    HWND window = nullptr;
    char note[512] = {};
    // 2.2.20 (FREEZE E): the Nova mod callback the main thread is in (nova-engine/Nova.cpp fire): the
    // event and mod names (static for the process) and since when (GetTickCount), or no event.
    std::atomic<const char *> luaEvent{nullptr};
    std::atomic<const char *> luaMod{nullptr};
    std::atomic<DWORD> luaSince{0};
};
inline Watch &watchData() { static Watch w; return w; }
// 2.2.20: sets (or, with a null event, clears) the main thread's current mod callback; since 0 = now.
inline void luaNow(const char *event, const char *mod, DWORD since = 0) {
    auto &w = watchData();
    w.luaMod.store(mod, std::memory_order_relaxed);
    w.luaSince.store(event && !since ? (std::max)(DWORD(1), GetTickCount()) : since, std::memory_order_relaxed);
    w.luaEvent.store(event, std::memory_order_release);
}
inline void registerThread(DWORD id) {
    auto &w = watchData();
    const int i = w.count.fetch_add(1);
    if (i >= 0 && i < 32) w.threads[i].store(id);
}
inline void beat() { watchData().beat.store((std::max)(DWORD(1), GetTickCount()), std::memory_order_relaxed); }
// 2.2.19: the window whose state a hang entry reports, and the main thread's note of the frame it is in.
inline void window(HWND h) { watchData().window = h; }
inline void note(const char *text) { strncpy_s(watchData().note, text ? text : "", _TRUNCATE); }
// Per worker thread (StartThread's thread procedure): the CRT keeps the terminate handler per thread, so a
// worker's unhandled C++ exception went to abort() without the report; the stack-overflow report needs
// the guard reserve on each thread; and the hang watch walks the workers' stacks too.
inline void thread() {
    ULONG reserve = 64 * 1024;
    SetThreadStackGuarantee(&reserve);
    std::set_terminate([] { raised("std::terminate on a worker thread (an unhandled C++ exception)"); });
    registerThread(GetCurrentThreadId());
}
inline void hangStack(HANDLE process, DWORD id, const char *label, size_t &n, int depth = 40) {
    auto &w = watchData();
    auto put = [&](const char *format, auto... args) {
        if (n >= sizeof(w.text) - 1) return;
        const int k = _snprintf_s(w.text + n, sizeof(w.text) - n, _TRUNCATE, format, args...);
        n = k < 0 ? sizeof(w.text) - 1 : n + size_t(k);
    };
    HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, id);
    if (!thread) return;
    CONTEXT context{};
    context.ContextFlags = CONTEXT_FULL;
    bool got = false;
    if (SuspendThread(thread) != DWORD(-1)) {
        got = GetThreadContext(thread, &context) != FALSE;
        ResumeThread(thread);
    }
    put("%s thread %lu:\r\n", label, id);
    if (got) {
        STACKFRAME64 frame{};
#if defined(_M_IX86)
        const DWORD machine = IMAGE_FILE_MACHINE_I386;
        frame.AddrPC.Offset = context.Eip; frame.AddrStack.Offset = context.Esp; frame.AddrFrame.Offset = context.Ebp;
#else
        const DWORD machine = IMAGE_FILE_MACHINE_AMD64;
        frame.AddrPC.Offset = context.Rip; frame.AddrStack.Offset = context.Rsp; frame.AddrFrame.Offset = context.Rbp;
#endif
        frame.AddrPC.Mode = frame.AddrStack.Mode = frame.AddrFrame.Mode = AddrModeFlat;
        char at[MAX_PATH + 32];
        auto line = [&](const char *prefix, int i, DWORD64 address) {
            where(address, at, sizeof(at));
            char buffer[sizeof(SYMBOL_INFO) + 256] = {};
            auto *symbol = reinterpret_cast<SYMBOL_INFO *>(buffer);
            symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
            symbol->MaxNameLen = 255;
            DWORD64 displacement = 0;
            if (SymFromAddr(process, address, &displacement, symbol))
                put("  %s%2d %s  %s+0x%llx\r\n", prefix, i, at, symbol->Name, (unsigned long long)displacement);
            else
                put("  %s%2d %s\r\n", prefix, i, at);
        };
        const DWORD64 top = frame.AddrStack.Offset;
        int walked = 0;
        for (int i = 0; i < depth; ++i) {
            if (!StackWalk64(machine, process, thread, &frame, &context, nullptr, SymFunctionTableAccess64,
                             SymGetModuleBase64, nullptr) || !frame.AddrPC.Offset)
                break;
            line("", i, frame.AddrPC.Offset);
            ++walked;
        }
#if defined(_M_IX86)
        // 2.2.20 (FREEZE E): code without frame pointers (nova-lua.dll, the mods' C modules) ends the walk
        // at its first frame, as in the player's 18:10 entry. Then the thread's stack is scanned for words that
        // look like return addresses (inside a loaded module, just after a call instruction): not a true
        // call stack (stale words appear too), but the game's caller of the stuck code is among them.
        if (walked < 4 && depth > 12 && top) {
            static DWORD words[4096];
            SIZE_T got = 0;
            ReadProcessMemory(process, reinterpret_cast<const void *>(uintptr_t(top)), words, sizeof(words), &got);
            int found = 0;
            for (SIZE_T k = 0; k < got / sizeof(DWORD) && found < 24; ++k) {
                const DWORD value = words[k];
                if (value < 0x10000) continue;
                MEMORY_BASIC_INFORMATION info{};
                if (!VirtualQuery(reinterpret_cast<const void *>(uintptr_t(value)), &info, sizeof(info)) ||
                    info.Type != MEM_IMAGE ||
                    !(info.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) ||
                    value - DWORD(uintptr_t(info.BaseAddress)) < 6)
                    continue;
                unsigned char code[6] = {};
                SIZE_T read = 0;
                if (!ReadProcessMemory(process, reinterpret_cast<const void *>(uintptr_t(value - 6)), code, 6, &read) ||
                    read != 6)
                    continue;
                // call rel32 / call [mem] or [reg+disp32] / call reg / call [reg] / call [reg+disp8]
                const bool call = code[1] == 0xE8 || (code[0] == 0xFF && (code[1] & 0x38) == 0x10) ||
                                  (code[4] == 0xFF && (code[5] & 0x38) == 0x10 && (code[5] & 0xC0) == 0xC0) ||
                                  (code[4] == 0xFF && (code[5] & 0xF8) == 0x10 && (code[5] & 7) != 4 && (code[5] & 7) != 5) ||
                                  (code[3] == 0xFF && (code[4] & 0x38) == 0x10 && (code[4] & 0xC0) == 0x40);
                if (!call) continue;
                if (!found) put("  (frame walk ended; return addresses found on the stack, nearest first:)\r\n");
                line("~", found++, value);
            }
        }
#endif
    }
    CloseHandle(thread);
}
inline void hangReport(DWORD stuck) {
    auto &d = data();
    auto &w = watchData();
    if (d.taken.load()) return; // a crash report is being written
    SYSTEMTIME t;
    GetLocalTime(&t);
    size_t n = 0;
    const int k = _snprintf_s(w.text, sizeof(w.text), _TRUNCATE,
        "==== %04d-%02d-%02d %02d:%02d:%02d %ls hang ====\r\nthe main thread has not come back to the message loop "
        "for %lu ms; frame stage: %s\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, d.side,
        (unsigned long)stuck, d.stage.load());
    n = k < 0 ? 0 : size_t(k);
    auto put = [&](const char *format, auto... args) {
        if (n >= sizeof(w.text) - 1) return;
        const int m = _snprintf_s(w.text + n, sizeof(w.text) - n, _TRUNCATE, format, args...);
        n = m < 0 ? sizeof(w.text) - 1 : n + size_t(m);
    };
    // 2.2.19 (RENDER C): the window's state (a minimized or covered window's Present can wait in the
    // driver until it is shown again) and what the last frame gave the GPU.
    if (w.window) {
        RECT client{};
        GetClientRect(w.window, &client);
        put("window: minimized %d, visible %d, foreground %d, client %ld x %ld\r\n", IsIconic(w.window) ? 1 : 0,
            IsWindowVisible(w.window) ? 1 : 0, GetForegroundWindow() == w.window ? 1 : 0, client.right - client.left,
            client.bottom - client.top);
    }
    if (w.note[0]) put("last frame: %s\r\n", w.note);
    // 2.2.20 (FREEZE E): a main thread inside nova-lua.dll had no readable stack past Lua's own frame (Lua
    // uses EBP as a general register); the callback it is in is named here (nova\logs\lua-slow.log has
    // the traceback once it ends or the watchdog stops it).
    if (const char *event = w.luaEvent.load(std::memory_order_acquire)) {
        const char *mod = w.luaMod.load(std::memory_order_relaxed);
        const DWORD since = w.luaSince.load(std::memory_order_relaxed);
        put("main thread in a Nova mod callback: %s in %s, for %lu ms\r\n", mod ? mod : "?", event,
            since ? (unsigned long)(GetTickCount() - since) : 0ul);
    }
    HANDLE process = GetCurrentProcess();
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_FAIL_CRITICAL_ERRORS);
    const bool symbols = SymInitialize(process, nullptr, TRUE) != FALSE;
    hangStack(process, w.main, "main", n);
    const int count = (std::min)(32, w.count.load());
    for (int i = 0; i < count; ++i)
        if (const DWORD id = w.threads[i].load()) hangStack(process, id, "worker", n);
    // 2.2.19: the process's other threads (the graphics driver's own, audio, the database writers),
    // shorter: a Present that waits in the driver is usually waiting for one of the driver's threads.
    if (HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); snapshot != INVALID_HANDLE_VALUE) {
        THREADENTRY32 entry{};
        entry.dwSize = sizeof(entry);
        int others = 0;
        const DWORD self = GetCurrentThreadId(), pid = GetCurrentProcessId();
        for (BOOL more = Thread32First(snapshot, &entry); more && others < 24; more = Thread32Next(snapshot, &entry)) {
            if (entry.th32OwnerProcessID != pid || entry.th32ThreadID == self || entry.th32ThreadID == w.main) continue;
            bool known = false;
            for (int i = 0; i < count && !known; ++i) known = w.threads[i].load() == entry.th32ThreadID;
            if (known) continue;
            hangStack(process, entry.th32ThreadID, "other", n, 12);
            ++others;
        }
        CloseHandle(snapshot);
    }
    if (symbols) SymCleanup(process);
    if (n + 2 < sizeof(w.text)) { w.text[n++] = '\r'; w.text[n++] = '\n'; }
    wchar_t log[MAX_PATH];
    _snwprintf_s(log, MAX_PATH, _TRUNCATE, L"%s\\crash.log", d.logs);
    CreateDirectoryW(d.logs, nullptr);
    HANDLE out = CreateFileW(log, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out != INVALID_HANDLE_VALUE) {
        DWORD wrote = 0;
        WriteFile(out, w.text, DWORD(n), &wrote, nullptr);
        CloseHandle(out);
    }
}
// 2.2.19 (RENDER C): an entry is written when the stall passes the limit, so every entry read "about
// 12.9 s" (the limit plus up to a second of the watch's step) whatever the stall's real length. When the
// main thread comes back, a line gives the stall's whole length.
inline void hangRecovered(DWORD stuck) {
    auto &d = data();
    if (d.taken.load()) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    char line[256];
    const int k = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "==== %04d-%02d-%02d %02d:%02d:%02d %ls hang ended: the main thread came back after %lu ms ====\r\n\r\n",
        t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, d.side, (unsigned long)stuck);
    if (k <= 0) return;
    wchar_t log[MAX_PATH];
    _snwprintf_s(log, MAX_PATH, _TRUNCATE, L"%s\\crash.log", d.logs);
    HANDLE out = CreateFileW(log, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out != INVALID_HANDLE_VALUE) {
        DWORD wrote = 0;
        WriteFile(out, line, DWORD(k), &wrote, nullptr);
        CloseHandle(out);
    }
}
inline DWORD WINAPI watchThread(void *) {
    auto &w = watchData();
    DWORD reportedBeat = 0;
    bool awaiting = false;   // an entry was written and the main thread has not come back yet
    int reports = 0;
    for (;;) {
        Sleep(1000);
        const DWORD last = w.beat.load(std::memory_order_relaxed);
        if (awaiting && last != reportedBeat) {
            awaiting = false;
            hangRecovered(last - reportedBeat);
        }
        if (!last || last == reportedBeat || reports >= 3) continue;
        const DWORD stuck = GetTickCount() - last;
        if (stuck < w.limit) continue;
        reportedBeat = last;
        ++reports;
        awaiting = true;
        hangReport(stuck);
    }
}
// Client: call once from the thread that runs the message loop, then beat() every loop.
inline void watch(DWORD limitMs) {
    auto &w = watchData();
    w.main = GetCurrentThreadId();
    w.limit = limitMs;
    beat();
    if (HANDLE watcher = CreateThread(nullptr, 256 * 1024, watchThread, nullptr, 0, nullptr)) CloseHandle(watcher);
}

inline void install(const wchar_t *side) {
    auto &d = data();
    wchar_t exe[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, exe, MAX_PATH);
    if (length && length < MAX_PATH) {
        if (wchar_t *slash = wcsrchr(exe, L'\\')) *slash = 0;
        _snwprintf_s(d.logs, MAX_PATH, _TRUNCATE, L"%s\\nova\\logs", exe);
    } else
        wcscpy_s(d.logs, L"nova\\logs");
    wcsncpy_s(d.side, side, _TRUNCATE);
    // The stack-overflow report needs this much stack left on the crashed thread's guard page.
    ULONG reserve = 64 * 1024;
    SetThreadStackGuarantee(&reserve);
    SetUnhandledExceptionFilter(unhandled);
    AddVectoredExceptionHandler(1, vectored);
    std::set_terminate([] { raised("std::terminate (an unhandled C++ exception or a broken noexcept)"); });
    _set_purecall_handler([] { raised("pure virtual call"); });
    _set_invalid_parameter_handler([](const wchar_t *, const wchar_t *, const wchar_t *, unsigned, uintptr_t) {
        raised("CRT invalid parameter");
    });
    std::signal(SIGABRT, [](int) { raised("abort()"); });
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
}
} // namespace cube::crash_guard
