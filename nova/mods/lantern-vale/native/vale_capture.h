// Optional acceptance recording. The game supplies the live device only during the callbacks.
#pragma once
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <string>
#include <wrl/client.h>

namespace vale_capture {
using Frame = cube::NovaPoseFrame;
using Microsoft::WRL::ComPtr;
using FrameKey = std::pair<long long, std::string>;
struct Pixel {
    float x = 0, y = 0;
    bool visible = false;
};
struct Sample {
    std::string phase;
    long long id = 0, seq = 0;
    float progress = 0;
    DWORD color = 0;
    unsigned triangles = 0;
    Pixel head, left, right, origin;
    D3DVIEWPORT9 viewport {};
    bool drawn = false;
};
static std::filesystem::path destination;
static std::set<FrameKey> written;
static std::map<std::string, int> phaseCount;
static std::map<std::string, ULONGLONG> lastNotice;
static Sample pending;

inline int start(lua_State *L)
{
    destination = std::filesystem::u8path(luaL_checkstring(L, 1));
    std::error_code error;
    std::filesystem::create_directories(destination, error);
    if (error) return luaL_error(L, "Cannot create Lantern Vale capture directory");
    return 0;
}

inline void notice(const std::string &reason)
{
    auto &last = lastNotice[reason];
    const auto now = GetTickCount64();
    if (last && now - last < 3000) return;
    last = now;
    std::ofstream out(destination / "capture-diagnostics.log", std::ios::app);
    out << now << ' ' << reason << " phase=" << pending.phase << " seq=" << pending.seq
        << " progress=" << pending.progress << " head=" << pending.head.x << ',' << pending.head.y
        << " origin=" << pending.origin.x << ',' << pending.origin.y << " triangles=" << pending.triangles << '\n';
}

inline Pixel project(const Frame::Matrix &clip, const Frame::Vec &point, const D3DVIEWPORT9 &v)
{
    float w = clip[3] * point[0] + clip[7] * point[1] + clip[11] * point[2] + clip[15];
    if (w <= 0) return {};
    auto ndc = clip * point;
    return {v.X + (ndc[0] + 1) * v.Width * 0.5f, v.Y + (1 - ndc[1]) * v.Height * 0.5f,
            std::abs(ndc[0]) < 0.99f && std::abs(ndc[1]) < 0.99f && ndc[2] >= 0 && ndc[2] <= 1};
}

inline void afterDraw(Frame &frame, cube::Sprite *head, const Frame::Matrix &headMatrix, cube::Sprite *hands,
                      const Frame::Matrix &leftMatrix, const Frame::Matrix &rightMatrix)
{
    if (!head || !hands) {
        notice("missing head or hand model");
        return;
    }
    auto clip = frame.projection * frame.view;
    auto spriteCenter = [](cube::Sprite *s) {
        return Frame::Vec(0.5f * s->sizeX(), 0.5f * s->sizeY(), 0.5f * s->sizeZ());
    };
    pending.head = project(clip, headMatrix * spriteCenter(head), pending.viewport);
    pending.left = project(clip, leftMatrix * spriteCenter(hands), pending.viewport);
    pending.right = project(clip, rightMatrix * spriteCenter(hands), pending.viewport);
    pending.drawn = true;
}

inline void track(Frame &frame, const char *phase, float t, long long id, long long seq, const Frame::Vec &center,
                  DWORD color, unsigned triangles)
{
    if (destination.empty() || phaseCount[phase] >= 3 || written.count({seq, phase})) return;
    if (std::strcmp(phase, "windup") == 0 && (t < 0.67f || t > 0.97f)) return;
    if (std::strcmp(phase, "impact") == 0 && (t < 0.32f || t > 0.83f)) return;
    if (std::strcmp(phase, "cooldown") == 0 && t < 0.5f) return;
    pending = {};
    pending.phase = phase;
    pending.id = id;
    pending.seq = seq;
    pending.progress = t;
    pending.color = color;
    pending.triangles = triangles;
    if (FAILED(frame.device->GetViewport(&pending.viewport))) return;
    pending.origin = project(frame.projection * frame.view, center, pending.viewport);
    frame.afterDraw = afterDraw;
}

inline HRESULT readSurface(IDirect3DDevice9 *device, ComPtr<IDirect3DSurface9> &memory, D3DSURFACE_DESC &desc)
{
    ComPtr<IDirect3DSurface9> target;
    HRESULT hr = device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &target);
    if (FAILED(hr)) return hr;
    hr = target->GetDesc(&desc);
    if (FAILED(hr)) return hr;
    if (desc.Format != D3DFMT_X8R8G8B8 && desc.Format != D3DFMT_A8R8G8B8) return E_NOTIMPL;
    if (desc.MultiSampleType != D3DMULTISAMPLE_NONE) {
        ComPtr<IDirect3DSurface9> resolved;
        hr = device->CreateRenderTarget(desc.Width, desc.Height, desc.Format, D3DMULTISAMPLE_NONE, 0, FALSE,
                                        &resolved, nullptr);
        if (FAILED(hr)) return hr;
        hr = device->StretchRect(target.Get(), nullptr, resolved.Get(), nullptr, D3DTEXF_NONE);
        if (FAILED(hr)) return hr;
        target = resolved;
    }
    hr = device->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &memory, nullptr);
    if (FAILED(hr)) return hr;
    return device->GetRenderTargetData(target.Get(), memory.Get());
}

inline unsigned countMaterialPixels(const D3DLOCKED_RECT &data, D3DSURFACE_DESC desc, DWORD material)
{
    unsigned count = 0;
    for (UINT y = 0; y < desc.Height; ++y) {
        auto *row = reinterpret_cast<const DWORD *>(static_cast<const BYTE *>(data.pBits) + y * data.Pitch);
        for (UINT x = 0; x < desc.Width; ++x)
            if (((row[x] ^ material) & 0x00ffffff) == 0) ++count;
    }
    return count;
}

inline bool saveBMP(const std::filesystem::path &path, const D3DLOCKED_RECT &pixels, const D3DSURFACE_DESC &desc)
{
    BITMAPINFOHEADER info {};
    info.biSize = sizeof(info);
    info.biWidth = static_cast<LONG>(desc.Width);
    info.biHeight = -static_cast<LONG>(desc.Height);
    info.biPlanes = 1;
    info.biBitCount = 32;
    info.biCompression = BI_RGB;
    info.biSizeImage = 4 * desc.Width * desc.Height;
    BITMAPFILEHEADER file {};
    file.bfType = 0x4d42;
    file.bfOffBits = sizeof(file) + sizeof(info);
    file.bfSize = file.bfOffBits + info.biSizeImage;
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char *>(&file), sizeof(file));
    out.write(reinterpret_cast<const char *>(&info), sizeof(info));
    for (UINT y = 0; y < desc.Height; ++y)
        out.write(static_cast<const char *>(pixels.pBits) + y * pixels.Pitch, desc.Width * 4);
    out.close();
    return static_cast<bool>(out);
}

inline int finish(lua_State *L)
{
    if (!pending.drawn) return 0;
    pending.drawn = false;
    if (!pending.head.visible || !pending.left.visible || !pending.right.visible || !pending.origin.visible ||
        std::abs(pending.head.y - pending.origin.y) < 12) {
        notice("outside capture framing");
        return 0;
    }
    auto *device = static_cast<IDirect3DDevice9 *>(lua_touserdata(L, 1));
    if (!device) return luaL_argerror(L, 1, "expected render.frame_complete device");
    ComPtr<IDirect3DSurface9> memory;
    D3DSURFACE_DESC desc {};
    HRESULT result = readSurface(device, memory, desc);
    D3DLOCKED_RECT pixels {};
    if (SUCCEEDED(result)) result = memory->LockRect(&pixels, nullptr, D3DLOCK_READONLY);
    if (FAILED(result)) {
        notice("readback HRESULT " + std::to_string(static_cast<unsigned long>(result)));
        return 0;
    }
    unsigned count = pending.color ? countMaterialPixels(pixels, desc, pending.color) : 0;
    if (pending.color && (!pending.triangles || count < 8)) {
        memory->UnlockRect();
        notice("no visible telegraph material");
        return 0;
    }
    const std::string file = pending.phase + "-seq" + std::to_string(pending.seq) + "-id" +
                             std::to_string(pending.id) + "-p" + std::to_string(int(100 * pending.progress)) + ".bmp";
    bool saved = saveBMP(destination / file, pixels, desc);
    memory->UnlockRect();
    if (!saved) {
        notice("writing screenshot failed");
        return 0;
    }
    written.insert({pending.seq, pending.phase});
    ++phaseCount[pending.phase];
    auto table = destination / "captures.tsv";
    bool header = !std::filesystem::exists(table);
    std::ofstream out(table, std::ios::app);
    if (header) out << "file\tid\tsequence\tphase\tprogress\twidth\theight\thead_x\thead_y\tleft_x\tleft_y"
                       "\tright_x\tright_y\torigin_x\torigin_y\ttriangles\tmaterial_pixels\n";
    out << file << '\t' << pending.id << '\t' << pending.seq << '\t' << pending.phase << '\t'
        << std::fixed << std::setprecision(3) << pending.progress << '\t' << desc.Width << '\t' << desc.Height
        << '\t' << pending.head.x << '\t' << pending.head.y << '\t' << pending.left.x << '\t' << pending.left.y
        << '\t' << pending.right.x << '\t' << pending.right.y << '\t' << pending.origin.x << '\t'
        << pending.origin.y << '\t' << pending.triangles << '\t' << count << '\n';
    return 0;
}
}
