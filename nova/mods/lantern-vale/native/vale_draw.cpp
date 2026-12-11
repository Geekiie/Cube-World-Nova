#include <winsock2.h>
#include "cube/NovaPoseFrame.h"
#include "cube/Sprite.h"
#include "lua.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>
#include "vale_capture.h"

namespace {
using Frame = cube::NovaPoseFrame;
struct Vertex {
    float x, y, z;
    DWORD color;
};

D3DMATRIX deviceMatrix(const Frame::Matrix &source)
{
    // Plasma uses column vectors and column-major storage. D3D fixed function uses
    // row vectors and row-major storage, so the same 16 floats already fit.
    D3DMATRIX result;
    std::memcpy(&result, &source[0], sizeof(result));
    return result;
}

void annulus(std::vector<Vertex> &mesh, float radius, float width, float height, DWORD color, bool segmented)
{
    constexpr float step = 6.28318530718f / 64;
    for (int i = 0; i < 64; ++i) {
        if (segmented && i % 8 == 7) continue;
        float a = step * i, b = step * (i + 1);
        auto at = [=](float theta, float r) {
            return Vertex {std::cos(theta) * r, std::sin(theta) * r, height, color};
        };
        auto p = at(a, radius), q = at(b, radius);
        auto s = at(a, radius - width), t = at(b, radius - width);
        mesh.insert(mesh.end(), {p, q, s, s, q, t});
    }
}

unsigned drawTelegraph(Frame &frame, const Frame::Vec &center, float radius, float width,
                       DWORD color, DWORD glow, bool impact, float progress)
{
    if (radius <= width || width <= 0 || radius > 256) return 0;
    std::vector<Vertex> mesh;
    mesh.reserve(1280);
    annulus(mesh, radius, width, 0.10f, color, true);
    annulus(mesh, radius - width, width * 0.8f, 0.10f, glow, true);
    const float wave = radius * (impact ? 0.20f + 0.78f * progress : 0.25f + 0.68f * (1.0f - progress));
    annulus(mesh, wave, std::min(wave * 0.5f, width), 0.12f, color, false);
    for (int i = 0; i < 8; ++i) {
        const float a = 0.7853981634f * i, dx = std::cos(a), dy = std::sin(a);
        const float x = dx * (radius - width), y = dy * (radius - width);
        mesh.push_back({x - dy * width, y + dx * width, 0.12f, color});
        mesh.push_back({x + dy * width, y - dx * width, 0.12f, color});
        mesh.push_back({x - dx * width * 2.5f, y - dy * width * 2.5f, 0.12f, color});
    }

    auto *d = frame.device;
    IDirect3DStateBlock9 *saved = nullptr;
    if (FAILED(d->CreateStateBlock(D3DSBT_ALL, &saved))) return 0;
    const D3DTRANSFORMSTATETYPE slots[] = {D3DTS_WORLD, D3DTS_VIEW, D3DTS_PROJECTION};
    D3DMATRIX previous[3];
    HRESULT read[3];
    for (int i = 0; i < 3; ++i) read[i] = d->GetTransform(slots[i], &previous[i]);
    Frame::Matrix world;
    world.identity();
    world[12] = center[0];
    world[13] = center[1];
    world[14] = center[2];
    D3DMATRIX matrices[] = {deviceMatrix(world), deviceMatrix(frame.view), deviceMatrix(frame.projection)};
    for (int i = 0; i < 3; ++i) d->SetTransform(slots[i], &matrices[i]);
    d->SetVertexShader(nullptr);
    d->SetPixelShader(nullptr);
    d->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    d->SetTexture(0, nullptr);
    d->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    d->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    d->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    d->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    d->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    d->SetRenderState(D3DRS_LIGHTING, FALSE);
    d->SetRenderState(D3DRS_FOGENABLE, FALSE);
    d->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    d->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    d->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    d->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    d->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
    d->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    d->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    d->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    d->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    d->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    unsigned count = static_cast<unsigned>(mesh.size() / 3);
    HRESULT result = d->DrawPrimitiveUP(D3DPT_TRIANGLELIST, count, mesh.data(), sizeof(Vertex));
    saved->Apply();
    saved->Release();
    for (int i = 0; i < 3; ++i)
        if (SUCCEEDED(read[i])) d->SetTransform(slots[i], &previous[i]);
    return SUCCEEDED(result) ? count : 0;
}

int apply(lua_State *L)
{
    auto *frame = static_cast<Frame *>(lua_touserdata(L, 1));
    if (!frame) return luaL_argerror(L, 1, "expected animation.pose frame");
    luaL_checktype(L, 2, LUA_TTABLE);
    std::array<float, 8> channel;
    for (size_t i = 0; i < channel.size(); ++i) {
        lua_rawgeti(L, 2, static_cast<lua_Integer>(i + 1));
        channel[i] = static_cast<float>(luaL_checknumber(L, -1));
        lua_pop(L, 1);
    }
    Frame::Vec center(static_cast<float>(frame->originX + luaL_checknumber(L, 3)),
                      static_cast<float>(frame->originY + luaL_checknumber(L, 4)),
                      static_cast<float>(luaL_checknumber(L, 5)));
    float radius = static_cast<float>(luaL_checknumber(L, 6));
    const char *phase = luaL_checkstring(L, 7);
    float progress = static_cast<float>(luaL_checknumber(L, 8));
    long long id = luaL_checkinteger(L, 9), seq = luaL_checkinteger(L, 10);
    DWORD color = static_cast<DWORD>(luaL_checkinteger(L, 11));
    float width = static_cast<float>(luaL_checknumber(L, 12));
    DWORD glow = static_cast<DWORD>(luaL_checkinteger(L, 13));

    frame->bodyRotation += Frame::Vec(channel[0], 0, channel[1]);
    frame->headRotation[0] += channel[2];
    frame->bodyOffset[2] += channel[3];
    frame->leftOffset += Frame::Vec(-channel[4], channel[5], channel[6]);
    frame->rightOffset += Frame::Vec(channel[4], channel[5], channel[6]);
    frame->leftRotation[0] += channel[7];
    frame->rightRotation[0] += channel[7];
    unsigned triangles = 0;
    if (color)
        triangles = drawTelegraph(*frame, center, radius, width, color, glow, std::strcmp(phase, "impact") == 0, progress);
    vale_capture::track(*frame, phase, progress, id, seq, center, color, triangles);
    return 0;
}
}

extern "C" int luaopen_vale_draw(lua_State *L)
{
    const luaL_Reg api[] = {{"apply", apply}, {"capture_to", vale_capture::start},
                            {"finish_frame", vale_capture::finish}, {nullptr, nullptr}};
    luaL_newlib(L, api);
    return 1;
}
