#pragma once
// Framing for Nova's own native screens (controls editor, key guide), drawn in
// the menus' slate-card language (NovaSkin.h, 2.2.6). Quads are batched as pre-transformed
// coloured vertices; call flush() before drawing text over them.
#include <d3d9.h>
#include "cube/InterfaceStyle.h" // patch 757: the vanilla look
#include <algorithm>
#include <cmath>
#include <vector>

namespace cube {
namespace frame {
struct Vertex { float x, y, z, rhw; D3DCOLOR color; };
inline std::vector<Vertex> &batch() { static std::vector<Vertex> vertices; return vertices; }
// Patch 757: under the vanilla look Nova's slate tones become Alpha's black and white (InterfaceStyle.h).
inline D3DCOLOR rgba(float r, float g, float b, float a = 1.f)
{
    if (ui_style::vanilla()) ui_style::recolour(r, g, b, a);
    return D3DCOLOR_COLORVALUE(r, g, b, a);
}

inline void flush(IDirect3DDevice9 *device)
{
    auto &vertices = batch();
    if (vertices.empty() || !device) { vertices.clear(); return; }
    IDirect3DStateBlock9 *prior = nullptr;
    if (SUCCEEDED(device->CreateStateBlock(D3DSBT_ALL, &prior))) {
        device->SetVertexShader(nullptr);
        device->SetPixelShader(nullptr);
        device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
        device->SetTexture(0, nullptr);
        device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        device->SetRenderState(D3DRS_ZENABLE, FALSE);
        device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
        device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        device->SetRenderState(D3DRS_FOGENABLE, FALSE);
        device->SetRenderState(D3DRS_LIGHTING, FALSE);
        device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        device->SetRenderState(D3DRS_COLORWRITEENABLE, 15);
        device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, UINT(vertices.size() / 3), vertices.data(), sizeof(Vertex));
        prior->Apply();
        prior->Release();
    }
    vertices.clear();
}

// A vertical blend from top to low.
inline void quad(float x, float y, float w, float h, D3DCOLOR top, D3DCOLOR low)
{
    if (w <= 0 || h <= 0) return;
    x -= .5f; y -= .5f;
    const Vertex a{x, y, 0, 1, top}, b{x + w, y, 0, 1, top}, c{x + w, y + h, 0, 1, low}, d{x, y + h, 0, 1, low};
    batch().insert(batch().end(), {a, b, c, a, c, d});
}
inline void quad(float x, float y, float w, float h, D3DCOLOR color) { quad(x, y, w, h, color, color); }

// Alpha's 2-pixel chamfered rectangle.
inline void chamfer(float x, float y, float w, float h, D3DCOLOR color)
{
    quad(x + 2, y, w - 4, 1, color); quad(x + 1, y + 1, w - 2, 1, color);
    quad(x, y + 2, w, h - 4, color);
    quad(x + 1, y + h - 2, w - 2, 1, color); quad(x + 2, y + h - 1, w - 4, 1, color);
}

inline void shadow(float x, float y, float w, float h)
{
    const float alpha[] = {.20f, .12f, .07f};
    for (int i = 0; i < 3; ++i) {
        const float o = 2.f * (i + 1);
        quad(x + o, y + h, w - 2, o, rgba(0, 0, 0, alpha[i]));
        quad(x + w, y + o, o, h - o, rgba(0, 0, 0, alpha[i]));
    }
}

enum Style { Wood, Slate };
// A shape with its corners notched in `cut` one-pixel steps, blended top to low (the menu skin's
// panel shape, NovaSkin.h).
inline void notch(float x, float y, float w, float h, int cut, D3DCOLOR top, D3DCOLOR low)
{
    cut = (std::min)(cut, (int)(std::min)(w * .5f - 1.f, h * .5f));
    if (cut <= 0) { quad(x, y, w, h, top, low); return; }
    for (int i = 0; i < cut; ++i) {
        const float inset = float(cut - i);
        quad(x + inset, y + i, w - 2 * inset, 1, top);
        quad(x + inset, y + h - 1 - i, w - 2 * inset, 1, low);
    }
    quad(x, y + cut, w, h - 2 * cut, top, low);
}
inline void stud(float cx, float cy, int n, D3DCOLOR edge, D3DCOLOR face)
{
    for (int k = 0; k < 2; ++k) {
        const int m = n + 1 - k;
        for (int i = -m; i <= m; ++i) {
            const int half = m - (i < 0 ? -i : i);
            quad(cx - half, cy + i, float(half * 2 + 1), 1, k ? face : edge);
        }
    }
}
// Nova's slate card (the menu look of NovaSkin.h, 2.2.6): a soft shadow, a dark edge, the cool
// slate body with pixel-rounded corners, a faint lit top line and an inner rim. Both styles draw
// the same card (Slate a little more transparent, for panels over the playing view).
inline void roundRect(float x, float y, float w, float h, int r, D3DCOLOR top, D3DCOLOR low)
{
    r = (std::min)(r, (int)(std::min)(w * .5f, h * .5f));
    for (int i = 0; i < r; ++i) {
        const float d = float(r - i);
        const float in = std::ceil(float(r) - std::sqrt((std::max)(0.f, float(r * r) - d * d)) - 1e-3f);
        quad(x + in, y + i, w - 2 * in, 1, top);
        quad(x + in, y + h - 1 - i, w - 2 * in, 1, low);
    }
    quad(x, y + r, w, h - 2 * r, top, low);
}
// Patch 757: Alpha's window under the vanilla look: a black edge three pixels wide, a white frame two
// wide and black glass, the corners notched.
inline void band(float x, float y, float w, float h, float t, D3DCOLOR c)
{
    quad(x + 2, y, w - 4, t, c);
    quad(x + 2, y + h - t, w - 4, t, c);
    quad(x, y + 2, t, h - 4, c);
    quad(x + w - t, y + 2, t, h - 4, c);
}
inline void vanillaWindow(float x, float y, float w, float h)
{
    band(x, y, w, h, 3, D3DCOLOR_COLORVALUE(0, 0, 0, .90f));
    band(x + 3, y + 3, w - 6, h - 6, 2, D3DCOLOR_COLORVALUE(1, 1, 1, 1));
    quad(x + 5, y + 5, w - 10, h - 10, D3DCOLOR_COLORVALUE(0, 0, 0, .64f));
}
inline void window(float x, float y, float w, float h, Style style = Wood)
{
    if (ui_style::vanilla() && w >= 16 && h >= 16) { vanillaWindow(x, y, w, h); return; }
    const float a = style == Slate ? .90f : .95f;
    if (w < 16 || h < 16) { quad(x, y, w, h, rgba(.10f, .11f, .15f, a)); return; }
    roundRect(x + 2, y + 3, w, h, 6, rgba(0, 0, 0, .22f), rgba(0, 0, 0, .22f));
    roundRect(x + 4, y + 7, w, h, 7, rgba(0, 0, 0, .10f), rgba(0, 0, 0, .10f));
    roundRect(x, y, w, h, 5, rgba(.02f, .028f, .045f, .92f), rgba(.02f, .028f, .045f, .92f));
    roundRect(x + 1, y + 1, w - 2, h - 2, 4, rgba(.150f, .172f, .224f, a), rgba(.098f, .110f, .150f, a));
    quad(x + 6, y + 1, w - 12, 1, rgba(.72f, .80f, .92f, .26f));
    const D3DCOLOR rim = rgba(.40f, .48f, .60f, .26f);
    quad(x + 6, y + 2, w - 12, 1, rim); quad(x + 6, y + h - 3, w - 12, 1, rim);
    quad(x + 2, y + 6, 1, h - 12, rim); quad(x + w - 3, y + 6, 1, h - 12, rim);
}

// A title tab behind a title; the caller sets the text inside x..x+w: a small slate card with a
// cyan rule along its foot.
inline void ribbon(float x, float y, float w, float h)
{
    if (ui_style::vanilla()) { vanillaWindow(x - 7, y - 1, w + 14, h + 2); return; } // patch 757
    roundRect(x - 6, y + 1, w + 12, h, 4, rgba(0, 0, 0, .25f), rgba(0, 0, 0, .25f));
    roundRect(x - 7, y - 1, w + 14, h + 2, 4, rgba(.02f, .028f, .045f, .95f), rgba(.02f, .028f, .045f, .95f));
    roundRect(x - 6, y, w + 12, h, 3, rgba(.222f, .262f, .345f, .98f), rgba(.180f, .212f, .283f, .98f));
    quad(x - 2, y + h - 3, w + 4, 1, rgba(.38f, .82f, .96f, .85f));
    quad(x - 2, y, w + 4, 1, rgba(1, 1, 1, .14f));
}

// A rule fading at both ends (cyan by default).
inline void rule(float x, float y, float w, float r = .38f, float g = .82f, float b = .96f)
{
    if (w < 6) return;
    const float edge = (std::max)(1.f, float(int(w / 10)));
    const float fade[] = {.10f, .25f, .45f};
    for (int i = 0; i < 3; ++i) {
        quad(x + i * edge, y, edge, 1, rgba(r, g, b, fade[i]));
        quad(x + w - (i + 1) * edge, y, edge, 1, rgba(r, g, b, fade[i]));
    }
    quad(x + 3 * edge, y, w - 6 * edge, 1, rgba(r, g, b, .60f));
    quad(x + edge, y + 1, w - 2 * edge, 1, rgba(0, 0, 0, .3f));
}

// A list row, lit in cyan when selected.
inline void row(float x, float y, float w, float h, bool selected)
{
    if (selected) {
        quad(x, y, w, h, rgba(.30f, .50f, .62f, .45f), rgba(.20f, .34f, .44f, .45f));
        quad(x, y, w, 1, rgba(.70f, .92f, 1.f, .35f));
        quad(x, y + h - 1, w, 1, rgba(0, 0, 0, .35f));
        quad(x, y, 2, h, rgba(.38f, .82f, .96f));
    } else {
        quad(x + 4, y + h - 1, w - 8, 1, rgba(.70f, .80f, .95f, .07f));
    }
}

// A key plate; the caller writes the key's name inside x..x+w.
inline void keycap(float x, float y, float w, float h, bool lit)
{
    chamfer(x, y, w, h, rgba(.02f, .028f, .045f, .95f));
    if (lit) quad(x + 1, y + 1, w - 2, h - 2, rgba(.215f, .540f, .520f), rgba(.140f, .385f, .375f));
    else quad(x + 1, y + 1, w - 2, h - 2, rgba(.275f, .325f, .425f), rgba(.200f, .240f, .320f));
    quad(x + 2, y + 1, w - 4, 1, rgba(1, 1, 1, .18f));
    quad(x + 2, y + h - 2, w - 4, 1, rgba(0, 0, 0, .40f));
}
}
}
