#pragma once
#include <algorithm>
#include <windows.h>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <tuple>

namespace plasma::text_audit {
using Tick = unsigned long long;
using Draw = std::tuple<unsigned, int, int, char, unsigned, unsigned, unsigned>;

inline unsigned rgba(const float *color) {
    if (!color) return 0;
    unsigned result = 0;
    for (int i = 0; i < 4; ++i) {
        const float value = color[i];
        const unsigned channel = !(value > 0.f) ? 0 : value >= 1.f ? 255 : unsigned(value * 255.f + .5f);
        result = (result << 8) | channel;
    }
    return result;
}

inline int coordinate(float value) {
    if (!std::isfinite(value)) return 0;
    return int(std::lround((std::max)(-1000000.f, (std::min)(1000000.f, value))));
}

inline std::string escaped(const std::wstring &text) {
    int bytes = WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0, nullptr, nullptr);
    std::string utf8(bytes, '\0'), result;
    WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), utf8.data(), bytes, nullptr, nullptr);
    for (char ch : utf8) {
        if (ch == '\n') result += "\\n";
        else if (ch == '\r') result += "\\r";
        else if (ch == '\t') result += "\\t";
        else if (ch == '\\') result += "\\\\";
        else result += ch;
    }
    return result;
}

class Window {
public:
    Window(const std::filesystem::path &path, unsigned seconds, Tick now, Tick frame)
        : out(path, std::ios::binary), deadline(now + seconds * 1000), lastFlush(now) {
        out << "begin\t" << frame << '\t' << now << '\t' << seconds << '\n';
    }
    bool opened() const { return bool(out); }
    void draw(char face, const std::wstring &text, float x, float y, const float *matrix,
              const float *fill, const float *outline, const float *extrusion = nullptr) {
        const unsigned a = rgba(fill), b = rgba(outline), c = rgba(extrusion);
        if (limited || text.empty() || ((a | b | c) & 255u) == 0) return;
        if (text.size() > 4096 || labels.size() >= 8192 || present.size() >= 4096) {
            limited = true;
            return;
        }
        auto label = labels.try_emplace(text, unsigned(labels.size()) + 1u);
        if (label.second) out << "text\t" << label.first->second << '\t' << escaped(text) << '\n';
        const int px = coordinate(matrix[0] * x + matrix[4] * y + matrix[12]);
        const int py = coordinate(matrix[1] * x + matrix[5] * y + matrix[13]);
        ++present[{label.first->second, px, py, face, a, b, c}];
    }
    bool frame(Tick number, Tick now, bool inGame) {
        out << "frame\t" << number << '\t' << now << '\n';
        for (const auto &draw : previous)
            if (!present.count(draw.first)) change(draw.first, 0);
        for (const auto &draw : present) {
            const auto old = previous.find(draw.first);
            if (old == previous.end() || old->second != draw.second) change(draw.first, draw.second);
        }
        previous.swap(present);
        present.clear();
        const char *reason = !inGame ? "left-game" : limited || changes > 500000 ? "limit" :
                             now >= deadline ? "elapsed" : !out ? "write-error" : nullptr;
        if (reason) {
            out << "end\t" << number << '\t' << now << '\t' << reason << '\n';
            return false;
        }
        if (now - lastFlush >= 1000) {
            out.flush();
            lastFlush = now;
        }
        return true;
    }
private:
    void change(const Draw &key, unsigned count) {
        const auto &[id, x, y, face, fill, outline, extrusion] = key;
        out << "draw\t" << id << '\t' << x << '\t' << y << '\t' << face << '\t' << fill
            << '\t' << outline << '\t' << extrusion << '\t' << count << '\n';
        ++changes;
    }
    std::ofstream out;
    Tick deadline, lastFlush;
    std::map<std::wstring, unsigned> labels;
    std::map<Draw, unsigned> previous, present;
    unsigned changes = 0;
    bool limited = false;
};

// Empty during ordinary play. Only a bounded request on the private native UI
// channel starts a window; no environment polling or text copying occurs here.
inline std::unique_ptr<Window> current;
}
