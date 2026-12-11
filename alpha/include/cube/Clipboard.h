#pragma once
// The Windows clipboard as text: Ctrl+V into the game's text boxes and chat, and the host's join code out.
// NOVA_CLIPBOARD_FILE names a text file that stands in for the clipboard, so a scripted test on the
// hidden desktop never reads or replaces what the person at the PC has copied.
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace cube::clipboard {
inline const wchar_t *standIn()
{
    static const wchar_t *const file = _wgetenv(L"NOVA_CLIPBOARD_FILE");
    return file && *file ? file : nullptr;
}
inline bool copy(const std::wstring &text)
{
    if (const wchar_t *file = standIn()) {
        FILE *out = nullptr;
        if (_wfopen_s(&out, file, L"wb") != 0 || !out)
            return false;
        for (wchar_t ch : text)
            std::fputc(ch < 127 ? int(ch) : '?', out);
        std::fclose(out);
        return true;
    }
    if (!OpenClipboard(nullptr))
        return false;
    bool done = false;
    const size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    if (HGLOBAL block = GlobalAlloc(GMEM_MOVEABLE, bytes)) {
        if (void *memory = GlobalLock(block)) {
            std::memcpy(memory, text.c_str(), bytes);
            GlobalUnlock(block);
            EmptyClipboard();
            done = SetClipboardData(CF_UNICODETEXT, block) != nullptr;
        }
        if (!done)
            GlobalFree(block);
    }
    CloseClipboard();
    return done;
}

// The clipboard's text as one line: its first line, without control characters, at most `most` long.
inline std::wstring line(size_t most = 128)
{
    std::wstring out;
    if (const wchar_t *file = standIn()) {
        FILE *in = nullptr;
        if (_wfopen_s(&in, file, L"rb") == 0 && in) {
            for (int ch; (ch = std::fgetc(in)) != EOF && ch != '\r' && ch != '\n' && out.size() < most;)
                if (ch >= ' ' && ch < 127)
                    out += wchar_t(ch);
            std::fclose(in);
        }
        return out;
    }
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT) || !OpenClipboard(nullptr))
        return out;
    if (HANDLE block = GetClipboardData(CF_UNICODETEXT)) {
        if (const wchar_t *text = static_cast<const wchar_t *>(GlobalLock(block))) {
            const size_t size = GlobalSize(block) / sizeof(wchar_t);
            size_t at = 0;
            while (at < size && text[at] && (text[at] == L' ' || text[at] == L'\t' || text[at] == L'\r' || text[at] == L'\n'))
                ++at;
            for (; at < size && text[at] && text[at] != L'\r' && text[at] != L'\n' && out.size() < most; ++at)
                if (text[at] >= L' ' && text[at] != 127)
                    out += text[at];
            GlobalUnlock(block);
        }
    }
    CloseClipboard();
    while (!out.empty() && out.back() == L' ')
        out.pop_back();
    return out;
}


// Ctrl+V: the clipboard's first line goes in as if typed, into the text box that has the cursor or
// into the open chat line (a join code or address, a name, a message).
template <class Engine, class Game> void paste(Engine &engine, Game &game)
{
    for (wchar_t ch : line()) {
        engine.characterEntered(int(ch));
        if (ch < 127)
            game.onKeyTyped(char(ch));
    }
}
}
