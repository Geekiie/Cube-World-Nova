#pragma once
// 2.2.19 (RENDER C, the player: "White flashes still happen"; "I saw another white flash while walking around
// in the town dungeon"). Four rounds of fixes aimed at causes found by reading code; none was ever seen
// in a frame. This records what a flash frame looks like, so the next report carries data.
//
// cube::flash_trace::state() is the frame's light state. GameController::render fills it every frame
// (cheap: a few copies), main.cpp turns it into the hang watch's frame note (CrashGuard.h note) and calls
// endFrame() before Present.
//
// 2.2.20 (the player: "ALSO WHITE FLASHES STILL FUCKING APPEAR"): the trace is always on, cheap enough to leave
// running, so the player's next session records it without setting anything. Log: <exe>\nova\logs\flash-trace.log
// (kept under 4 MB: a bigger one is moved to flash-trace.old.log when the game starts).
// - Every 3rd frame (NOVA_FLASH_TRACE_EVERY) the finished back buffer (world, bloom and interface: exactly
//   what Present shows) is shrunk on the GPU to 64 x 36 (one StretchRect; a multisampled buffer is resolved
//   first). Its brightness is measured on the GPU too: 7 tiny 64 x 36 passes, each counting with an occlusion
//   query the pixels whose luminance is over a step (.12 .25 .40 .55 .70 .85 .93; the pixel shader is the
//   bloom's bright pass, whose alpha is the luminance over a threshold, with the alpha test). No readback
//   and no wait: the counts are collected 1 to 4 frames later, when the GPU has them. About 30 small API
//   calls a sample; GPU time a few microseconds. 2.2.19's readback stalled the GPU queue on every sample.
// - Mean luminance comes from the counts (the area under the share-over-threshold curve). A rise of more
//   than NOVA_FLASH_TRACE_JUMP (default .15) between two samples, or 20% more of the screen over .93,
//   writes a "FLASH" entry: the sampled frame's number and the frames around it from a 32-frame ring of
//   states (lights, fog and its reach, sky, grade, bloom, shadows, particles, the brightest creature white,
//   the room light, camera, window). At most 400 a run.
// - A "NOTE" line for a frame whose light values were not finite (and were replaced), or a frame over
//   250 ms (at most one every 2 s). A "level" line every 30 s gives the normal values.
// - NOVA_FLASH_TRACE=0 turns it off; =<file path> writes there instead.
#include <windows.h>
#include <d3d9.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include "cube/shaders/BloomBrightPixelShader.h"

namespace cube::flash_trace {
struct State {
    unsigned frame = 0;
    float ms = 0.f;
    float front[3] = {}, back[3] = {}, ambient[3] = {}, fog[3] = {};
    float sky0[3] = {}, sky1[3] = {}, sky2[3] = {}, tint[4] = {};
    float daylight = 0.f, buried = 0.f, sight = 0.f, indoor = 0.f, balance = 0.f;
    float bloomDark = 0.f, bloomSettle = 0.f, sunShadow = 0.f, pointShadow = 0.f;
    // 2.2.20: the brightest creature white drawn (setWhite), the room light (roomFill), the fog's reciprocal.
    float white = 0.f, room = 0.f, fogReciprocal = 0.f;
    int lights = 0, pulses = 0, particles = 0, shadowDraws = 0, sanitized = 0;
    int native = 0, published = 0, retired = 0, ground = 0, cover = 0, uncovered = 0;
    bool cavern = false, placeKnown = true, underwater = false, map = false, bloom = false;
    bool foreground = true, minimized = false, waiting = false;
    float camera[3] = {};
};

constexpr int Steps = 7;
constexpr float StepAt[Steps] = {.12f, .25f, .40f, .55f, .70f, .85f, .93f};
constexpr int Probes = 8;
constexpr int Ring = 32;
constexpr UINT TinyW = 64, TinyH = 36;

struct Probe {
    IDirect3DQuery9 *query[Steps] = {};
    unsigned frame = 0;
    bool busy = false;
};

struct Trace {
    bool checked = false, on = false, failed = false;
    int every = 3;
    float jump = .15f;
    FILE *out = nullptr;
    State now, ring[Ring];
    unsigned count = 0;
    IDirect3DDevice9 *device = nullptr;
    IDirect3DSurface9 *full = nullptr, *sink = nullptr, *tinySurface = nullptr;
    IDirect3DTexture9 *tiny = nullptr;
    IDirect3DPixelShader9 *shader = nullptr;
    Probe probes[Probes];
    UINT fullWidth = 0, fullHeight = 0;
    D3DFORMAT fullFormat = D3DFMT_UNKNOWN;
    float lastLuma = -1.f, lastWhite = 0.f;
    unsigned lastSample = 0, flashes = 0;
    unsigned long long lastLevel = 0, lastNote = 0, failedAt = 0;
};
inline Trace &trace() { static Trace t; return t; }
inline State &state() { return trace().now; }

template <class T> void dropAs(T *&p) { if (p) { p->Release(); p = nullptr; } }

inline bool on()
{
    auto &t = trace();
    if (t.checked) return t.on;
    t.checked = true;
    const wchar_t *value = _wgetenv(L"NOVA_FLASH_TRACE");
    if (value && value[0] == L'0' && !value[1]) return false;
    if (const wchar_t *every = _wgetenv(L"NOVA_FLASH_TRACE_EVERY")) t.every = (std::max)(1, _wtoi(every));
    if (const wchar_t *jump = _wgetenv(L"NOVA_FLASH_TRACE_JUMP")) {
        const double j = _wtof(jump);
        if (j > .01 && j < 1.) t.jump = float(j);
    }
    wchar_t path[MAX_PATH] = {};
    const bool named = value && *value && (wcschr(value, L'\\') || wcschr(value, L'/') || wcschr(value, L'.'));
    if (named) {
        wcsncpy_s(path, value, _TRUNCATE);
    } else {
        wchar_t exe[MAX_PATH];
        const DWORD length = GetModuleFileNameW(nullptr, exe, MAX_PATH);
        if (!length || length >= MAX_PATH) return false;
        if (wchar_t *slash = wcsrchr(exe, L'\\')) *slash = 0;
        wchar_t logs[MAX_PATH];
        _snwprintf_s(logs, MAX_PATH, _TRUNCATE, L"%s\\nova", exe);
        CreateDirectoryW(logs, nullptr);
        _snwprintf_s(logs, MAX_PATH, _TRUNCATE, L"%s\\nova\\logs", exe);
        CreateDirectoryW(logs, nullptr);
        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\flash-trace.log", logs);
        // Always on: a log over 4 MB is moved aside (one old copy kept).
        WIN32_FILE_ATTRIBUTE_DATA info;
        if (GetFileAttributesExW(path, GetFileExInfoStandard, &info) &&
            (info.nFileSizeHigh || info.nFileSizeLow > 4u * 1024u * 1024u)) {
            wchar_t old[MAX_PATH];
            _snwprintf_s(old, MAX_PATH, _TRUNCATE, L"%s\\flash-trace.old.log", logs);
            MoveFileExW(path, old, MOVEFILE_REPLACE_EXISTING);
        }
    }
    if (_wfopen_s(&t.out, path, L"ab") || !t.out) { t.out = nullptr; return false; }
    SYSTEMTIME s;
    GetLocalTime(&s);
    std::fprintf(t.out, "==== %04d-%02d-%02d %02d:%02d:%02d flash trace: every %d frames, jump %.2f ====\r\n",
                 s.wYear, s.wMonth, s.wDay, s.wHour, s.wMinute, s.wSecond, t.every, t.jump);
    std::fflush(t.out);
    t.on = true;
    return true;
}

// The device's targets are D3DPOOL_DEFAULT and the queries die with a reset: all released before a Reset
// (main.cpp resetDevice), made again on the next sample.
inline void releaseDevice()
{
    auto &t = trace();
    for (Probe &p : t.probes) {
        for (auto *&q : p.query) dropAs(q);
        p.busy = false;
    }
    dropAs(t.full);
    dropAs(t.sink);
    dropAs(t.tinySurface);
    dropAs(t.tiny);
    dropAs(t.shader);
    t.device = nullptr;
    t.fullWidth = t.fullHeight = 0;
    t.lastLuma = -1.f;
}

inline void writeState(FILE *o, const State &s)
{
    std::fprintf(o,
        "  f%u %.0fms day %.2f bal %.2f bur %.2f in %.2f room %.2f sight %.0f fogr %.5f cav %d known %d uw %d map %d "
        "fg %d min %d | sun %.3f %.3f %.3f back %.3f %.3f %.3f amb %.3f %.3f %.3f fog %.3f %.3f %.3f | "
        "sky0 %.2f %.2f %.2f sky1 %.2f %.2f %.2f sky2 %.2f %.2f %.2f tint %.2f %.2f %.2f %.2f | "
        "bloom %d dark %.2f settle %.2f | shadow sun %.2f point %.2f draws %d | lights %d pulses %d parts %d "
        "white %.2f | fixed %d | cam %.1f %.1f %.1f | waiting %d | terrain native %d published %d retired %d ground %d cover %d missing %d\r\n",
        s.frame, s.ms, s.daylight, s.balance, s.buried, s.indoor, s.room, s.sight, s.fogReciprocal, s.cavern,
        s.placeKnown, s.underwater, s.map, s.foreground, s.minimized, s.front[0], s.front[1], s.front[2], s.back[0],
        s.back[1], s.back[2], s.ambient[0], s.ambient[1], s.ambient[2], s.fog[0], s.fog[1], s.fog[2], s.sky0[0],
        s.sky0[1], s.sky0[2], s.sky1[0], s.sky1[1], s.sky1[2], s.sky2[0], s.sky2[1], s.sky2[2], s.tint[0], s.tint[1],
        s.tint[2], s.tint[3], s.bloom, s.bloomDark, s.bloomSettle, s.sunShadow, s.pointShadow, s.shadowDraws,
        s.lights, s.pulses, s.particles, s.white, s.sanitized, s.camera[0], s.camera[1], s.camera[2],s.waiting,
        s.native,s.published,s.retired,s.ground,s.cover,s.uncovered);
}

// The device state the probe changes, read before it and put back after (as NovaBloom.inl does).
struct Saved {
    IDirect3DSurface9 *target = nullptr, *depth = nullptr;
    D3DVIEWPORT9 viewport{};
    IDirect3DVertexShader9 *vertexShader = nullptr;
    IDirect3DPixelShader9 *pixelShader = nullptr;
    IDirect3DVertexDeclaration9 *declaration = nullptr;
    DWORD fvf = 0;
    IDirect3DBaseTexture9 *texture = nullptr;
    DWORD samplers[6] = {};
    float registers[4][4] = {};
    DWORD renders[16] = {};
};
constexpr D3DSAMPLERSTATETYPE SavedSamplers[6] = {D3DSAMP_MINFILTER, D3DSAMP_MAGFILTER, D3DSAMP_MIPFILTER,
                                                  D3DSAMP_ADDRESSU, D3DSAMP_ADDRESSV, D3DSAMP_SRGBTEXTURE};
constexpr D3DRENDERSTATETYPE SavedRenders[16] = {
    D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_ALPHABLENDENABLE, D3DRS_SEPARATEALPHABLENDENABLE, D3DRS_CULLMODE,
    D3DRS_ALPHATESTENABLE, D3DRS_ALPHAREF, D3DRS_ALPHAFUNC, D3DRS_COLORWRITEENABLE, D3DRS_STENCILENABLE,
    D3DRS_SCISSORTESTENABLE, D3DRS_FOGENABLE, D3DRS_SRGBWRITEENABLE, D3DRS_LIGHTING, D3DRS_CLIPPING,
    D3DRS_FILLMODE};

inline void save(IDirect3DDevice9 *d, Saved &s)
{
    d->GetRenderTarget(0, &s.target);
    d->GetDepthStencilSurface(&s.depth);
    d->GetViewport(&s.viewport);
    d->GetVertexShader(&s.vertexShader);
    d->GetPixelShader(&s.pixelShader);
    d->GetVertexDeclaration(&s.declaration);
    d->GetFVF(&s.fvf);
    d->GetTexture(0, &s.texture);
    for (int k = 0; k < 6; ++k) d->GetSamplerState(0, SavedSamplers[k], &s.samplers[k]);
    d->GetPixelShaderConstantF(24, s.registers[0], 4);
    for (int k = 0; k < 16; ++k) d->GetRenderState(SavedRenders[k], &s.renders[k]);
}

inline void restore(IDirect3DDevice9 *d, Saved &s)
{
    if (s.target) d->SetRenderTarget(0, s.target);
    d->SetDepthStencilSurface(s.depth);
    d->SetViewport(&s.viewport);
    for (int k = 0; k < 16; ++k) d->SetRenderState(SavedRenders[k], s.renders[k]);
    d->SetPixelShaderConstantF(24, s.registers[0], 4);
    d->SetTexture(0, s.texture);
    for (int k = 0; k < 6; ++k) d->SetSamplerState(0, SavedSamplers[k], s.samplers[k]);
    if (s.declaration) d->SetVertexDeclaration(s.declaration);
    else d->SetFVF(s.fvf);
    d->SetVertexShader(s.vertexShader);
    d->SetPixelShader(s.pixelShader);
    dropAs(s.target); dropAs(s.depth); dropAs(s.texture); dropAs(s.declaration); dropAs(s.vertexShader); dropAs(s.pixelShader);
}

// The probe's targets, shader and queries; false (and no retry for 10 s) if the device cannot make them.
inline bool ready(IDirect3DDevice9 *device)
{
    auto &t = trace();
    if (t.device && t.device != device) releaseDevice();
    t.device = device;
    if (t.failed) {
        if (GetTickCount64() - t.failedAt < 10000) return false;
        t.failed = false;
    }
    bool ok = true;
    if (!t.tiny) {
        ok = device->CreateTexture(TinyW, TinyH, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &t.tiny,
                                   nullptr) == D3D_OK &&
             t.tiny->GetSurfaceLevel(0, &t.tinySurface) == D3D_OK;
    }
    if (ok && !t.sink)
        ok = device->CreateRenderTarget(TinyW, TinyH, D3DFMT_A8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &t.sink,
                                        nullptr) == D3D_OK;
    if (ok && !t.shader) ok = device->CreatePixelShader(bloomBrightPixelShader, &t.shader) == D3D_OK;
    for (Probe &p : t.probes)
        for (auto *&q : p.query)
            if (ok && !q) ok = device->CreateQuery(D3DQUERYTYPE_OCCLUSION, &q) == D3D_OK;
    if (!ok) {
        if (t.out) {
            std::fprintf(t.out, "NOTE the probe could not be made on this device (targets, shader or occlusion "
                                "queries); retrying in 10 s\r\n");
            std::fflush(t.out);
        }
        releaseDevice();
        t.device = device;
        t.failed = true;
        t.failedAt = GetTickCount64();
    }
    return ok;
}

// Queues one sample of the finished back buffer into a free probe (no wait).
inline bool issue(IDirect3DDevice9 *device, unsigned frame)
{
    auto &t = trace();
    Probe *probe = nullptr;
    for (Probe &p : t.probes)
        if (!p.busy) { probe = &p; break; }
    if (!probe || !ready(device)) return false;
    IDirect3DSurface9 *back = nullptr;
    if (device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back) != D3D_OK || !back) return false;
    D3DSURFACE_DESC desc;
    bool ok = back->GetDesc(&desc) == D3D_OK;
    IDirect3DSurface9 *source = back;
    if (ok && desc.MultiSampleType != D3DMULTISAMPLE_NONE) {
        // A multisampled back buffer resolves at full size first (StretchRect cannot shrink it).
        if (t.full && (t.fullWidth != desc.Width || t.fullHeight != desc.Height || t.fullFormat != desc.Format))
            dropAs(t.full);
        if (!t.full) {
            ok = device->CreateRenderTarget(desc.Width, desc.Height, desc.Format, D3DMULTISAMPLE_NONE, 0, FALSE,
                                            &t.full, nullptr) == D3D_OK;
            t.fullWidth = desc.Width; t.fullHeight = desc.Height; t.fullFormat = desc.Format;
        }
        ok = ok && device->StretchRect(back, nullptr, t.full, nullptr, D3DTEXF_NONE) == D3D_OK;
        source = t.full;
    }
    // Outside a scene, as NovaBloom.inl's copy.
    ok = ok && device->StretchRect(source, nullptr, t.tinySurface, nullptr, D3DTEXF_LINEAR) == D3D_OK;
    back->Release();
    if (!ok) return false;
    Saved saved;
    save(device, saved);
    if (device->BeginScene() != D3D_OK) { restore(device, saved); return false; }
    if(FAILED(device->SetDepthStencilSurface(nullptr)) || FAILED(device->SetRenderTarget(0,t.sink))) {
        device->EndScene(); restore(device,saved); return false;
    }
    const D3DRENDERSTATETYPE off[] = {D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_ALPHABLENDENABLE,
        D3DRS_SEPARATEALPHABLENDENABLE, D3DRS_STENCILENABLE, D3DRS_SCISSORTESTENABLE, D3DRS_FOGENABLE,
        D3DRS_SRGBWRITEENABLE, D3DRS_LIGHTING};
    for (D3DRENDERSTATETYPE rs : off) device->SetRenderState(rs, FALSE);
    device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    device->SetRenderState(D3DRS_CLIPPING, TRUE);
    device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
    device->SetRenderState(D3DRS_COLORWRITEENABLE, 0);
    device->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    device->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
    device->SetRenderState(D3DRS_ALPHAREF, 0);
    device->SetVertexShader(nullptr);
    device->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
    device->SetPixelShader(t.shader);
    device->SetTexture(0, t.tiny);
    device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    device->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
    struct Vertex { float x, y, z, rhw, u, v; };
    const float x1 = float(TinyW) - .5f, y1 = float(TinyH) - .5f;
    const Vertex quad[4] = {{-.5f, -.5f, 0.f, 1.f, 0.f, 0.f}, {x1, -.5f, 0.f, 1.f, 1.f, 0.f},
                            {x1, y1, 0.f, 1.f, 1.f, 1.f}, {-.5f, y1, 0.f, 1.f, 0.f, 1.f}};
    for (int k = 0; k < Steps; ++k) {
        // BloomBrightPixelShader: the four taps at the texel itself (c24.xy 0), no bloom colour (c25.y 0),
        // and its alpha, the shaft source, is saturate((luma - c26.w) x 5) with no centre fall-off (c26.z 0)
        // and pure luma (c27.z 0): the alpha test passes a pixel whose luminance is over the step.
        const float c[4][4] = {{0.f, 0.f, 0.f, 0.f}, {2.f, 0.f, 0.f, 0.f}, {.5f, .5f, 0.f, StepAt[k]},
                               {1.f, 0.f, 0.f, 0.f}};
        device->SetPixelShaderConstantF(24, c[0], 4);
        probe->query[k]->Issue(D3DISSUE_BEGIN);
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(Vertex));
        probe->query[k]->Issue(D3DISSUE_END);
    }
    device->EndScene();
    restore(device, saved);
    probe->busy = true;
    probe->frame = frame;
    return true;
}

// Takes in the probes the GPU has answered (oldest first), and writes a FLASH entry for a jump.
inline void collect(unsigned newest)
{
    auto &t = trace();
    for (;;) {
        Probe *oldest = nullptr;
        for (Probe &p : t.probes)
            if (p.busy && (!oldest || p.frame < oldest->frame)) oldest = &p;
        if (!oldest) return;
        DWORD counts[Steps] = {};
        bool done = true, lost = false;
        for (int k = 0; k < Steps && done; ++k) {
            const HRESULT r = oldest->query[k]->GetData(&counts[k], sizeof(DWORD), D3DGETDATA_FLUSH);
            if (r == S_FALSE) done = false;
            else if (r != S_OK) lost = true;
        }
        if (!done) {
            if (newest - oldest->frame > 120) oldest->busy = false; // never answered: give it up
            return;
        }
        oldest->busy = false;
        if (lost) { t.lastLuma = -1.f; continue; }
        const float pixels = float(TinyW * TinyH);
        float share[Steps];
        for (int k = 0; k < Steps; ++k) share[k] = std::clamp(float(counts[k]) / pixels, 0.f, 1.f);
        // The mean: the area under the share-over-threshold curve (1 at 0, 0 at 1, straight between steps).
        float luma = 0.f, at = 0.f, above = 1.f;
        for (int k = 0; k < Steps; ++k) {
            luma += (StepAt[k] - at) * (above + share[k]) * .5f;
            at = StepAt[k];
            above = share[k];
        }
        luma += (1.f - at) * above * .5f;
        const float white = share[Steps - 1];
        const unsigned frame = oldest->frame;
        const bool recent = t.lastLuma >= 0.f && frame > t.lastSample && frame - t.lastSample <= unsigned(3 * t.every + 2);
        const bool flash = recent && (luma - t.lastLuma > t.jump || white - t.lastWhite > .20f);
        if (flash && t.flashes < 400) {
            ++t.flashes;
            SYSTEMTIME c;
            GetLocalTime(&c);
            std::fprintf(t.out,
                "FLASH %u at %02d:%02d:%02d.%03d in frame %u: luminance %.3f -> %.3f, over .93 %.0f%% -> %.0f%% "
                "(over .55 %.0f%%, over .85 %.0f%%); the frames around it, oldest first:\r\n",
                t.flashes, c.wHour, c.wMinute, c.wSecond, c.wMilliseconds, frame, t.lastLuma, luma,
                t.lastWhite * 100.f, white * 100.f, share[3] * 100.f, share[5] * 100.f);
            // The ring holds frames t.count - Ring .. t.count - 1 (state().frame counts with t.count).
            const unsigned first = (std::max)(t.count > unsigned(Ring) ? t.count - unsigned(Ring) : 0u,
                                              frame > 12u ? frame - 12u : 0u);
            for (unsigned i = first; i < t.count && i <= frame + 3; ++i) writeState(t.out, t.ring[i % Ring]);
            std::fflush(t.out);
        }
        const unsigned long long now = GetTickCount64();
        if (now - t.lastLevel >= 30000) {
            t.lastLevel = now;
            std::fprintf(t.out, "level luminance %.3f over .55 %.0f%% over .85 %.0f%% over .93 %.0f%%\r\n", luma,
                         share[3] * 100.f, share[5] * 100.f, white * 100.f);
            writeState(t.out, t.count - frame <= unsigned(Ring) ? t.ring[frame % Ring] : t.now);
            std::fflush(t.out);
        }
        t.lastLuma = luma;
        t.lastWhite = white;
        t.lastSample = frame;
    }
}

// Before Present: keeps the frame's state, collects the answered probes and, every few frames, queues one.
inline void endFrame(IDirect3DDevice9 *device)
{
    auto &t = trace();
    State &s = t.now;
    s.frame = t.count;
    t.ring[t.count % Ring] = s;
    ++t.count;
    if (on() && device) {
        const unsigned long long now = GetTickCount64();
        if ((s.sanitized || s.ms > 250.f) && (s.sanitized || now - t.lastNote >= 2000)) {
            t.lastNote = now;
            std::fprintf(t.out, "NOTE %s\r\n", s.sanitized ? "non-finite or runaway light values replaced" : "long frame");
            writeState(t.out, s);
            std::fflush(t.out);
        }
        collect(s.frame);
        if (s.minimized) {
            t.lastLuma = -1.f;
        } else if (s.frame % unsigned(t.every) == 0) {
            issue(device, s.frame);
        }
    }
    s.sanitized = 0;
    s.shadowDraws = 0;
    s.white = 0.f;
}

// The hang watch's note for this frame (CrashGuard.h): what the GPU was given.
inline void describe(char *out, size_t size)
{
    const State &s = trace().now;
    _snprintf_s(out, size, _TRUNCATE,
                "frame %u, %.0f ms, cavern %d, lights %d, pulses %d, particles %d, shadow draws %d (sun %.2f, point %.2f), "
                "bloom %d, minimized %d, foreground %d, camera %.0f %.0f %.0f",
                s.frame, s.ms, s.cavern, s.lights, s.pulses, s.particles, s.shadowDraws, s.sunShadow, s.pointShadow,
                s.bloom, s.minimized, s.foreground, s.camera[0], s.camera[1], s.camera[2]);
}
} // namespace cube::flash_trace
