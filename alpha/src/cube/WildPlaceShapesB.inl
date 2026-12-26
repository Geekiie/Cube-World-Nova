// The overworld places that stand on the land (WildPlaces.h; the kit is WildPlaceKit.inl): a ruined
// keep, a hollow giant of a tree or a mushroom, a wrecked ship or airship, a spire of crystal, a village
// in the air, a manor going under, the bones of something vast, a labyrinth. Each is approached from
// the +v side of its site.
namespace wildshape {

inline int groundType(const Theme &t) { return t.flora == Frosty ? Snow : t.flora == Dry ? Sand : t.flora == Ashen ? Rock : Turf; }
inline void disc(Grid &g, int cu, int cv, int h, int r, Rgb c, int type = Stone) {
    for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b) if (round(a, b, r)) g.stone(cu + a, cv + b, h, c, type);
}
// A level round of ground for something that stands on the land, eased into the lie of the land at its edge.
inline void lawn(Grid &g, const Theme &t, int cu, int cv, int r, int h = 0, int clear = 10) {
    const int kind = groundType(t), ease = 4;
    for (int a = -r - ease; a <= r + ease; ++a) for (int b = -r - ease; b <= r + ease; ++b) {
        if (!round(a, b, r + ease)) continue;
        const int u = cu + a, v = cv + b, top = g.g(u, v);
        int want = h;
        if (!round(a, b, r)) { int step = 1; while (step < ease && !round(a, b, r + step)) ++step; want = h + (top - h) * step / (ease + 1); }
        for (int k = (std::min)(top, want); k <= want; ++k) g.stone(u, v, k, k == want ? t.moss : t.rock, k == want ? kind : Rock);
        for (int k = want + 1; k <= (std::max)(top, want) + clear; ++k) g.air(u, v, k, Raw);
    }
}
// A walk of planks from one deck to another, a rail post either side at every other stride.
inline void bridge(Grid &g, int u0, int v0, int h0, int u1, int v1, int h1, Rgb plank, Rgb rail) {
    const int du = u1 - u0, dv = v1 - v0, n = (std::max)((std::max)(mag(du), mag(dv)), 1);
    const bool alongU = mag(du) >= mag(dv);
    for (int i = 0; i <= n; ++i) {
        const int u = u0 + du * i / n, v = v0 + dv * i / n;
        const int h = h0 + (h1 - h0) * i / n - (n > 14 ? int(1.6f * std::sin(3.14159f * float(i) / float(n)) + .5f) : 0);
        for (int s = -2; s <= 2; ++s) {
            const int pu = alongU ? u : u + s, pv = alongU ? v + s : v;
            if (mag(s) <= 1) { g.put(pu, pv, h, (i & 1) ? plank : shade(plank, -14)); for (int k = 1; k <= 3; ++k) g.air(pu, pv, h + k, Raw); }
            else if ((i & 1) == 0 && i > 1 && i < n - 1) g.put(pu, pv, h + 1, rail);
            else if (i > 1 && i < n - 1) g.put(pu, pv, h, rail);
        }
    }
}
// A round hut: a wall four high, a pointed roof, a door toward (doorU, doorV), a lantern under the roof.
inline void hut(Grid &g, int cu, int cv, int h, int r, Rgb wall, Rgb roof, int doorU, int doorV, Rgb glow) {
    for (int a = -r - 1; a <= r + 1; ++a) for (int b = -r - 1; b <= r + 1; ++b) {
        const bool inside = round(a, b, r), shell = inside && !round(a, b, r - 1);
        if (shell) {
            const bool door = (doorU && a * doorU > 0 && mag(b) <= 1) || (doorV && b * doorV > 0 && mag(a) <= 1);
            const bool window = !door && (mag(a) == 0 || mag(b) == 0);
            for (int k = 1; k <= 4; ++k) if (!(door && k <= 3) && !(window && k == 3)) g.stone(cu + a, cv + b, h + k, k == 4 ? shade(wall, -16) : wall);
        } else if (inside) for (int k = 1; k <= 4; ++k) g.air(cu + a, cv + b, h + k, Raw);
        for (int k = 0; k <= r + 1; ++k) if (round(a, b, r + 1 - k) && (r - 1 - k < 0 || !round(a, b, r - 1 - k))) g.stone(cu + a, cv + b, h + 5 + k, (k & 1) ? shade(roof, -14) : roof);
    }
    g.put(cu, cv, h + 5, glow, Glow);
}
// The turn a spiral stair has come to at height h (see spiral).
inline float spiralTurn(float turn0, int h0, int h, int rin, int rout) { return turn0 + float(h - h0) * 2.3f / (float(rin + rout) * .5f); }
// A stair winding up round (cu, cv): one tread a block of height, between the radii rin and rout.
inline void spiral(Grid &g, int cu, int cv, int h0, int h1, int rin, int rout, Rgb c, float turn0, int type = Stone, bool clearOver = false) {
    const float per = 2.3f / (float(rin + rout) * .5f);
    for (int h = h0; h <= h1; ++h) for (float q = 0.f; q < per + .05f; q += .03f) {
        const float a = turn0 + float(h - h0) * per + q;
        for (int r = rin; r <= rout; ++r) {
            const int u = cu + int(std::lround(std::cos(a) * float(r))), v = cv + int(std::lround(std::sin(a) * float(r)));
            if (clearOver) for (int k = 1; k <= 4; ++k) if (g.type(u, v, h + k) != Stone || k > 1) g.air(u, v, h + k, Raw);
            g.put(u, v, h, g.grain(c, u, v, h), type);
        }
    }
}
// Whether the bearing of (a, b) lies within `arc` radians after `from`.
inline bool within(int a, int b, float from, float arc) {
    float d = std::atan2(float(b), float(a)) - from;
    d -= 6.2831853f * std::floor(d / 6.2831853f);
    return d <= arc;
}
// A tent of cloth, its ridge along u.
inline void tent(Grid &g, int cu, int cv, int h, Rgb cloth) {
    for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) {
        const int top = 4 - mag(b);
        if (top < 1) continue;
        g.put(cu + a, cv + b, h + top - 1, ((a + 9) % 3 == 0) ? shade(cloth, -26) : cloth);
        if (a == -3) for (int k = 0; k < top - 1; ++k) g.put(cu + a, cv + b, h + k, shade(cloth, -12));
    }
}

// ---- F: the ruined keep -------------------------------------------------------------------------------
inline void ruinedKeep(Grid &g, const Theme &t) {
    const int H = 24, Top = 8, F = -9;
    lawn(g, t, 0, 0, 35);
    // The curtain: two blocks thick with a walk on it, breached where the years got through.
    for (int u = -H; u <= H; ++u) for (int v = -H; v <= H; ++v) {
        const int ring = (std::max)(mag(u), mag(v));
        if (ring < H - 1) continue;
        const bool onU = mag(u) >= H - 1;
        const int along = onU ? v : u, side = onU ? (u > 0 ? 0 : 1) : (v > 0 ? 2 : 3);
        const bool sound = (side == 2 && mag(along) <= 9) || mag(along) >= H - 6;
        const unsigned q = g.hash(along / 5, side, 0x91) % 100u;
        int top = Top;
        if (!sound && q < 36) top = q < 14 ? int(g.hash(u, v, 0x92) % 2u) : 3 + int(q % 4u) - int(g.hash(u, v, 0x92) % 2u);
        if (side == 2 && mag(u) <= 2) { for (int k = 7; k <= Top; ++k) g.stone(u, v, k, t.trim); continue; }
        for (int k = 1; k <= top; ++k) g.stone(u, v, k, k % 4 == 0 ? t.wallDark : t.wall);
        if (top == Top && ring == H && ((along & 1) == 0)) g.stone(u, v, Top + 1, t.trim);
        if (top < 3 && g.hash(u, v, 0x93) % 3u == 0) g.stone(u + (onU ? (u > 0 ? -2 : 2) : 0), v + (onU ? 0 : (v > 0 ? -2 : 2)), 1, t.wallDark);
    }
    // The gate between its two towers, a cloth of the keep's colour down each.
    for (int s : {-1, 1}) for (int a = 3; a <= 7; ++a) for (int b = H - 3; b <= H + 1; ++b) {
        const bool shell = a == 3 || a == 7 || b == H - 3 || b == H + 1;
        for (int k = 1; k <= 13; ++k) { if (shell) g.stone(s * a, b, k, k % 5 == 0 ? t.trim : t.wall); else g.air(s * a, b, k, Raw); }
        if (shell && ((a + b) & 1)) g.stone(s * a, b, 14, t.trim);
        if (a == 5 && b == H + 1) for (int k = 6; k <= 11; ++k) g.put(s * a, b, k, k == 6 ? shade(t.accent, -30) : t.accent);
        if (a == 3 && b == H - 1) for (int k = 1; k <= 3; ++k) g.air(s * a, b, k, Raw);
    }
    // The corner towers: one whole, a stair up it and a fire on its head; three broken.
    auto tower = [&](int cu, int cv, int tall, bool whole) {
        for (int a = -5; a <= 5; ++a) for (int b = -5; b <= 5; ++b) {
            if (!round(a, b, 4)) continue;
            const bool shell = !round(a, b, 3);
            const int rag = whole ? 0 : int(g.hash(cu + a, cv + b, 0x94) % 5u);
            for (int k = 1; k <= tall - rag; ++k) { if (shell) g.stone(cu + a, cv + b, k, k % 5 == 0 ? t.trim : t.wall); else g.air(cu + a, cv + b, k, Raw); }
            if (whole && shell && ((a + b) & 1) == 0) g.stone(cu + a, cv + b, tall + 1, t.trim);
        }
        const int in = cv > 0 ? -1 : 1;
        for (int a = -1; a <= 1; ++a) for (int b = 3; b <= 4; ++b) for (int k = 1; k <= 4; ++k) g.air(cu + a, cv + in * b, k, Raw);
        if (!whole) return;
        const float turn0 = in > 0 ? 1.2f : -1.9f;
        spiral(g, cu, cv, 1, tall - 5, 1, 3, t.floorA, turn0);
        for (int k = 1; k <= tall - 5; ++k) g.stone(cu, cv, k, t.pillar);
        const float end = spiralTurn(turn0, 1, tall - 5, 1, 3);
        for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) if (round(a, b, 3) && !within(a, b, end - 2.2f, 2.0f)) g.stone(cu + a, cv + b, tall - 5, t.floorB);
        for (int k = tall - 4; k <= tall; ++k) if (k != tall - 2) for (int s : {-4, 4}) { g.stone(cu + s, cv, k, t.wall); g.stone(cu, cv + s, k, t.wall); }
        for (int s : {-4, 4}) { g.air(cu + s, cv, tall - 2, Raw); g.air(cu, cv + s, tall - 2, Raw); }
        g.put(cu, cv, tall - 4, t.glow, Glow); g.feature(Lamp, cu, cv, tall - 3, 0, t.glow);
        g.feature(Chest, cu - in, cv + in * 2, tall - 4, 1);
        for (int a = -4; a <= 4; ++a) for (int b = -4; b <= 4; ++b) for (int k = 0; k <= 5; ++k) if (round(a, b, 5 - k) && !round(a, b, 3 - k)) g.stone(cu + a, cv + b, tall + 1 + k, t.accent);
    };
    tower(-H, -H, 27, true); tower(H, -H, 12, false); tower(H, H, 15, false); tower(-H, H, 9, false);
    // The keep: two floors and a vault under them, its north-east corner fallen in.
    auto fallen = [&](int u, int v, int k) { const int c = u + v + 18; return c > 9 && k > 16 - (c - 9) - int(g.hash(u, v, 0x95) % 2u); };
    for (int u = -9; u <= 9; ++u) for (int v = -16; v <= -2; ++v) {
        const bool shell = mag(u) >= 8 || v <= -15 || v >= -3;
        for (int k = 1; k <= 16; ++k) {
            if (fallen(u, v, k)) { g.air(u, v, k, Raw); continue; }
            const bool slit = shell && (k == 11 || k == 12 || k == 4) && ((mag(u) >= 8 ? v + 20 : u + 20) % 4 == 0) && mag(u) < 9 - (mag(u) >= 8 ? 1 : 0) + 1;
            if (shell) { if (slit && (mag(u) == 9 || v == -16 || v == -2 || true)) g.air(u, v, k, Raw); else g.stone(u, v, k, k == 8 || k == 16 ? t.trim : k % 4 == 2 ? t.wallDark : t.wall); }
            else if (k == 8) g.stone(u, v, k, ((u + v) & 1) ? t.floorA : t.floorB);
            else if (k == 16) g.stone(u, v, k, t.wallDark);
            else g.air(u, v, k, Raw);
        }
        if (shell && (mag(u) == 9 || v == -16 || v == -2) && !fallen(u, v, 17) && ((u + v) & 1) == 0) g.stone(u, v, 17, t.trim);
        if (!shell) g.put(u, v, 0, g.grain(((u + v) & 1) ? t.floorA : t.floorB, u, v, 0, 3), Paving);
    }
    for (int a = -1; a <= 1; ++a) for (int b = -3; b <= -2; ++b) for (int k = 1; k <= 5; ++k) g.air(a, b, k, Raw);
    // What fell lies where it fell.
    for (int i = 0; i < 46; ++i) {
        const unsigned q = g.hash(i, 6, 0x96);
        const int u = 2 + int(q % 13u), v = -10 + int((q >> 8) % 13u);
        if (mag(u) < 8 && v > -15 && v < -3 && i % 3) continue;
        const int base = (mag(u) < 8 && v > -15 && v < -3) ? 1 : g.g(u, v) + 1;
        for (int k = 0; k <= int((q >> 16) % 2u); ++k) g.stone(u, v, base + k, (q >> 20) & 1u ? t.wall : t.wallDark);
    }
    // The stair up along the west wall, and the stair down along the east.
    for (int i = 0; i <= 6; ++i) for (int u = -7; u <= -6; ++u) {
        for (int k = 1; k <= 1 + i; ++k) g.stone(u, -5 - i, k, k == 1 + i ? t.floorA : t.wall);
        for (int k = 2 + i; k <= 13; ++k) g.air(u, -5 - i, k, Raw);
    }
    for (int u = -7; u <= -6; ++u) for (int v = -12; v <= -5; ++v) if (v < -11) g.stone(u, v, 8, t.floorA);
    for (int i = 0; i <= 8; ++i) for (int u = 6; u <= 7; ++u) {
        for (int k = F; k <= -1 - i; ++k) g.stone(u, -5 - i, k, k == -1 - i ? t.floorA : t.wall);
        for (int k = -i; k <= (std::min)(-i + 5, 6); ++k) g.air(u, -5 - i, k, Built);
    }
    g.carve(-8, -15, F, 5, -3, F + 5, Fine);
    g.carve(6, -15, F, 8, -14, F + 5, Fine);
    for (int s : {-1, 1}) for (int v : {-12, -6}) g.pillar(-2 + s * 4, v, F, F + 5, 0, t.pillar);
    g.brazier(-7, -4, F, t); g.brazier(-7, -14, F, t); g.brazier(4, -4, F, t);
    g.feature(Boss, -2, -9, F); g.feature(Chest, -7, -9, F, 2);
    // The ward: a well, a fire, the tents of whoever holds the place now.
    for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) if (round(a, b, 2)) {
        if (round(a, b, 1)) { g.put(13 + a, 10 + b, 0, rgb(58, 120, 160), Water); g.stone(13 + a, 10 + b, -1, t.wallDark); }
        else g.stone(13 + a, 10 + b, 1, t.trim);
    }
    for (int s : {-2, 2}) for (int k = 1; k <= 4; ++k) g.stone(13 + s, 10, k, t.wallDark);
    for (int a = -2; a <= 2; ++a) g.stone(13 + a, 10, 5, t.wallDark);
    g.brazier(-8, 9, 1, t, 0);
    for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) if ((a || b) && (a == 0 || b == 0)) g.stone(-8 + a, 9 + b, 1, t.wallDark);
    tent(g, -15, 3, 1, t.accent); tent(g, -14, 16, 1, t.accent); tent(g, 15, -6, 1, shade(t.accent, 24));
    g.brazier(17, 18, 1, t, 2); g.brazier(-18, -8, 1, t, 2); g.brazier(0, 28, 1, t, 2);
    g.feature(Foe, -10, 12, 1, 0); g.feature(Foe, -5, 6, 1, 0); g.feature(Foe, 8, 16, 1, 1); g.feature(Foe, 16, 2, 1, 2); g.feature(Foe, 0, 20, 1, 0);
    g.feature(Foe, -3, -8, 1, 1); g.feature(Foe, 3, -12, 1, 0); g.feature(Foe, -2, -10, 9, 2); g.feature(Foe, -5, -5, 9, 1);
    g.feature(Chest, -6, -14, 9, 1); g.feature(Chest, -16, 8, 1, 0);
    g.brazier(0, -13, 1, t, 2); g.brazier(-4, -4, 9, t, 1);
    g.skin(t);
}

// ---- G: the hollow giant ------------------------------------------------------------------------------
inline void giantHollow(Grid &g, const Theme &t) {
    const bool cap = t.variant == 1, moat = t.variant == 2;
    const int Tall = cap ? 34 : 38, In = 8;
    const Rgb bark = t.wall, barkDark = t.wallDark, leafA = t.accent, leafB = shade(t.accent, -22), wood = t.floorA;
    lawn(g, t, 0, 0, 24);
    if (moat) for (int a = -20; a <= 20; ++a) for (int b = -20; b <= 20; ++b) if (round(a, b, 19) && !round(a, b, 13) && !(b > 0 && mag(a) <= 2)) {
        g.put(a, b, 0, rgb(52, 110, 96), Water); g.put(a, b, -1, rgb(52, 110, 96), Water); g.stone(a, b, -2, shade(t.rock, -20), Rock);
    }
    auto sector = [](int a, int b) { return int((std::atan2(float(b), float(a)) + 3.14159f) * 16.f / 6.28319f) & 15; };
    // The bole: thick walls, a great room inside, the roots a hill of themselves.
    for (int a = -15; a <= 15; ++a) for (int b = -15; b <= 15; ++b) {
        const int s = sector(a, b), ridge = int(g.hash(s, 0, 0xb1) % 2u);
        for (int h = 1; h <= Tall; ++h) {
            const int out = In + 3 + ridge + (h < 9 ? (10 - h) / 2 : 0) - (h > Tall - 6 && !cap ? 0 : 0);
            if (!round(a, b, out)) continue;
            if (round(a, b, In)) g.air(a, b, h, Raw);
            else g.stone(a, b, h, (s & 1) ? bark : barkDark, cap ? Stone : Trunk);
        }
        if (round(a, b, In)) g.put(a, b, 0, g.grain((a * a + b * b) % 9 < 4 ? wood : shade(wood, -18), a, b, 0, 3), Paving);
    }
    for (int i = 0; i < 7; ++i) {
        const float turn = .25f + float(i) * .897f;
        if (mag(int(std::cos(turn) * 10.f)) <= 3 && std::sin(turn) > 0.f) continue;
        const int len = 6 + int(g.hash(i, 1, 0xb2) % 6u);
        for (int s = 0; s <= len; ++s) {
            const int u = int(std::lround(std::cos(turn) * float(11 + s))), v = int(std::lround(std::sin(turn) * float(11 + s)));
            const int top = (std::max)(1, 5 - s * 5 / len);
            for (int a = 0; a <= 1; ++a) for (int b = 0; b <= 1; ++b) for (int k = (std::min)(1, g.g(u + a, v + b)); k <= top; ++k) g.stone(u + a, v + b, k, barkDark, cap ? Stone : Trunk);
        }
    }
    for (int a = -1; a <= 1; ++a) for (int b = In; b <= In + 8; ++b) for (int k = 1; k <= 5 - (mag(a) == 1 && b > In + 2 ? 1 : 0); ++k) g.air(a, b, k, Raw);
    // The stair round the inside of the wall, lights in the wall beside it, a lantern down the well.
    const float turn0 = 2.1f;
    spiral(g, 0, 0, 1, Tall, In - 2, In, wood, turn0);
    for (int h = 4; h < Tall; h += 5) {
        const float a = spiralTurn(turn0, 1, h, In - 2, In) + .2f;
        g.put(int(std::lround(std::cos(a) * float(In + 1))), int(std::lround(std::sin(a) * float(In + 1))), h + 3, t.glow, Glow);
    }
    for (int h = Tall - 14; h < Tall; ++h) g.put(0, 0, h, (h - Tall + 14) % 4 == 0 ? t.glow : barkDark, (h - Tall + 14) % 4 == 0 ? Glow : Stone);
    g.brazier(0, 0, 1, t, 1);
    // Two boughs at the turns of the stair, a deck at the end of each.
    for (int n = 0; n < 2; ++n) {
        const int h = n ? 26 : 13;
        const float a = spiralTurn(turn0, 1, h, In - 2, In) + .12f, cu = std::cos(a), cv = std::sin(a);
        for (int r = In - 1; r <= In + 18; ++r) for (int s = -1; s <= 1; ++s) {
            const int u = int(std::lround(cu * float(r) - cv * float(s))), v = int(std::lround(cv * float(r) + cu * float(s)));
            if (r > In + 3) { g.stone(u, v, h, cap ? leafA : bark, cap ? Stone : Trunk); g.stone(u, v, h - 1, cap ? leafB : barkDark, cap ? Stone : Trunk); }
            else g.stone(u, v, h, wood);
            for (int k = 1; k <= 4; ++k) g.air(u, v, h + k, Raw);
        }
        const int eu = int(std::lround(cu * float(In + 21))), ev = int(std::lround(cv * float(In + 21)));
        disc(g, eu, ev, h, 5, cap ? leafA : wood);
        disc(g, eu, ev, h - 1, 4, cap ? leafB : barkDark);
        if (cap) { for (int a2 = -3; a2 <= 3; ++a2) for (int b2 = -3; b2 <= 3; ++b2) if (round(a2, b2, 3) && ((a2 + b2) & 1)) g.put(eu + a2, ev + b2, h - 2, t.glow, Glow); }
        else for (int a2 = -8; a2 <= 8; ++a2) for (int b2 = -8; b2 <= 8; ++b2) for (int k = 5; k <= 12; ++k) {
            const float d = float(a2 * a2 + b2 * b2) / 64.f + float((k - 6) * (k - 6)) / 36.f;
            if (d <= 1.f && (d > .45f || k > 9) && g.hash(eu + a2, ev + b2, k + 0xb3) % 9u) g.stone(eu + a2, ev + b2, h + k, ((a2 + b2 + k) & 1) ? leafA : leafB, Leaf);
        }
        g.put(eu, ev, h + (cap ? 1 : 5), t.glow, Glow);
        if (cap) g.feature(Lamp, eu, ev, h + 2, 0, t.glow);
        g.feature(n ? Foe : Chest, eu + 2, ev, h + 1, n ? 2 : 1);
        g.feature(Foe, eu - 2, ev + 1, h + 1, n ? 0 : 1);
        if (n) g.feature(Chest, eu, ev - 3, h + 1, 0);
    }
    // The crown: a floor wider than the bole, under the leaves or the cap.
    const float end = spiralTurn(turn0, 1, Tall, In - 2, In);
    for (int a = -14; a <= 14; ++a) for (int b = -14; b <= 14; ++b) if (round(a, b, 13)) {
        const bool stairwell = round(a, b, In) && !round(a, b, In - 3) && within(a, b, end - 7.f * 2.3f / float(In - 1), 6.6f * 2.3f / float(In - 1));
        if (!stairwell) g.stone(a, b, Tall, round(a, b, In) ? wood : shade(wood, -10));
        if (!round(a, b, 12) && ((a + b) & 1)) g.stone(a, b, Tall + 1, barkDark);
        if (!round(a, b, 11) && round(a, b, 12)) g.stone(a, b, Tall - 1, barkDark);
    }
    if (cap) {
        // The cap: a dome with pale spots over glowing gills.
        for (int a = -30; a <= 30; ++a) for (int b = -30; b <= 30; ++b) {
            const float r = std::sqrt(float(a * a + b * b));
            if (r > 29.f) continue;
            const int top = Tall + 5 + int(13.f * std::sqrt((std::max)(0.f, 1.f - (r / 29.f) * (r / 29.f))) + .5f) - (r > 26.f ? 2 : 0);
            const bool spot = g.hash((a + 40) / 4, (b + 40) / 4, 0xb4) % 5u == 0 && g.hash(a, b, 0xb5) % 5u;
            for (int k = 0; k < 3; ++k) g.stone(a, b, top - k, k == 0 && spot ? t.pillar : k == 2 ? shade(leafA, -30) : leafA);
            if (r > 3.f && (sector(a, b) & 1) && int(r) % 2 == 0) g.put(a, b, top - 3, shade(t.glow, -10), Glow);
        }
        for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) if (round(a, b, 2)) for (int k = Tall + 1; k <= Tall + 15; ++k) g.stone(a, b, k, bark);
    } else {
        // The crown of leaves: a dome with the day coming through it in places, held on four boughs.
        for (int a = -27; a <= 27; ++a) for (int b = -27; b <= 27; ++b) for (int h = Tall + 2; h <= Tall + 23; ++h) {
            const float d2 = float(a * a + b * b);
            const float lump = float(int(g.hash((a + 40) / 5, (b + 40) / 5, 0xb6) % 9u) - 4) * .02f;
            const float outer = d2 / 676.f + float((h - Tall - 6) * (h - Tall - 6)) / 272.f;
            const float inner = d2 / 420.f + float((h - Tall - 4) * (h - Tall - 4)) / 110.f;
            if (outer > 1.f + lump || inner < 1.f) continue;
            if (h < Tall + 6 && d2 < 380.f) continue;
            if (g.hash((a + 40) / 4, (b + 40) / 4, 0xb7) % 8u == 0) continue;
            g.stone(a, b, h, (g.hash(a, b, h + 0xb8) & 1u) ? leafA : leafB, Leaf);
        }
        for (int i = 0; i < 4; ++i) {
            const float a = .785f + float(i) * 1.5708f;
            for (int k = 0; k <= 13; ++k) for (int s = 0; s <= 1; ++s) {
                const float r = 10.f + float(k) * .75f;
                g.stone(int(std::lround(std::cos(a) * r)) + s, int(std::lround(std::sin(a) * r)), Tall + 1 + k, (k & 1) ? bark : barkDark, Trunk);
            }
        }
        for (int i = 0; i < 6; ++i) {
            const float a = float(i) * 1.047f + .3f;
            const int u = int(std::lround(std::cos(a) * 9.f)), v = int(std::lround(std::sin(a) * 9.f));
            int top = Tall + 6; while (top < Grid::Hi && g.type(u, v, top) != Leaf) ++top;
            for (int k = Tall + 6; k < top; ++k) g.put(u, v, k, barkDark);
            g.put(u, v, Tall + 5, t.glow, Glow); g.put(u, v, Tall + 4, shade(t.glow, 20), Glow);
        }
        if (t.variant == 3) for (int i = 0; i < 60; ++i) {
            const unsigned q = g.hash(i, 2, 0xb9);
            const int u = int(q % 49u) - 24, v = int((q >> 8) % 49u) - 24;
            for (int h = Tall + 2; h < Tall + 12; ++h) if (g.type(u, v, h) == Leaf && g.type(u, v, h - 1) != Leaf) { g.feature(Plant, u, v, h - 1, Vine); break; }
        }
    }
    g.feature(Boss, 0, -5, Tall + 1); g.feature(Chest, -9, -6, Tall + 1, 2);
    g.feature(Foe, 6, 5, Tall + 1, 1); g.feature(Foe, -5, 4, Tall + 1, 2);
    g.feature(Foe, 3, -3, 1, 0); g.feature(Foe, -3, 2, 1, 0); g.feature(Foe, 6, 22, 1, 1); g.feature(Foe, -21, -9, 1, 0); g.feature(Foe, 21, -9, 1, 1);
    for (int i = 0; i < 5; ++i) { const float a = 1.f + float(i) * 1.2566f; g.brazier(int(std::cos(a) * 20.f), int(std::sin(a) * 20.f), 1, t, 2); }
}

// ---- I: the wreck -------------------------------------------------------------------------------------
inline void wreck(Grid &g, const Theme &t) {
    const bool airship = t.variant == 1;
    const Rgb plank = t.wall, dark = t.wallDark, sail = t.accent, iron = t.trim;
    auto halfAt = [](int s) { return s < 6 ? 5 + s / 3 : s < 30 ? 7 : (std::max)(1, 7 - (s - 30) * 6 / 21); };
    // One station of the hull: s from the stern, at v = 26 - s; the bow half lies off to one side and lower.
    auto station = [&](int s, int ou, int oh) {
        const int v = 26 - s, w = halfAt(s), K = -6 + oh, D = 3 + oh;
        for (int a = -w; a <= w; ++a) {
            const int u = ou + a, bottom = K + (a * a * 5) / (w * w > 0 ? w * w : 1);
            const int next = mag(a) == w ? D + 1 : K + ((mag(a) + 1) * (mag(a) + 1) * 5) / (w * w);
            for (int h = bottom; h <= (std::max)(bottom, mag(a) == w ? D + 1 : next - 1); ++h) g.stone(u, v, h, (h + 60) % 3 == 0 ? dark : plank);
            const int shell = (std::max)(bottom, mag(a) == w ? D + 1 : next - 1);
            for (int h = shell + 1; h <= D + 9; ++h) g.air(u, v, h, Raw);
            if (mag(a) < w) {
                for (int h = shell + 1; h <= K + 3; ++h) g.stone(u, v, h, dark);
                g.put(u, v, D, g.grain((s & 1) ? t.floorA : t.floorB, u, v, D, 3));
            }
            if (mag(a) == w && (s & 1) == 0) g.stone(u, v, D + 2, dark);
        }
        if (w <= 1) for (int h = K + 5; h <= D + 3; ++h) g.stone(ou, v, h, dark);
    };
    for (int s = 0; s <= 26; ++s) station(s, 0, 0);
    for (int s = 31; s <= 51; ++s) station(s, 4 + (s - 31) / 4, -2);
    // The stern castle: the master's cabin under a raised deck, lamps in its stern windows.
    const int D = 3;
    for (int s = 0; s <= 11; ++s) {
        const int v = 26 - s, w = halfAt(s);
        for (int a = -w; a <= w; ++a) {
            const bool wallHere = mag(a) == w || s == 0 || s == 11;
            const bool door = s == 11 && mag(a) <= 1;
            for (int h = D + 1; h <= D + 4; ++h) { if (wallHere && !(door && h <= D + 3)) g.stone(a, v, h, h == D + 3 && (s % 3 == 1 || (s == 0 && mag(a) % 2 == 0 && mag(a) < w)) && !door ? rgb(255, 214, 120) : plank, h == D + 3 && (s == 0 && mag(a) % 2 == 0 && mag(a) < w) ? Glow : Stone); else g.air(a, v, h, Raw); }
            g.stone(a, v, D + 5, ((a + s) & 1) ? t.floorA : t.floorB);
            if (mag(a) == w || s == 0) g.stone(a, v, D + 6, dark);
        }
    }
    for (int i = 0; i <= 4; ++i) for (int a = -6; a <= -5; ++a) { for (int h = D + 1; h <= D + 1 + i; ++h) g.stone(a, 26 - (16 - i), h, h == D + 1 + i ? t.floorA : dark); }
    g.air(-6, 14, D + 6, Raw); g.air(-5, 14, D + 6, Raw);
    g.put(0, 21, D + 4, t.glow, Glow); g.feature(Lamp, 0, 21, D + 3, 0, t.glow);
    g.feature(Boss, 0, 20, D + 1); g.feature(Chest, 0, 24, D + 1, 2); g.feature(Foe, 2, 17, D + 1, 2);
    // Down the hatch to the hold: a floor of planks over the bilge, what the ship carried still in it.
    for (int i = 0; i <= 5; ++i) for (int a = 2; a <= 3; ++a) {
        const int v = 26 - (13 + i);
        for (int h = -3; h <= D - 1 - i; ++h) g.stone(a, v, h, h == D - 1 - i ? t.floorA : dark);
        for (int h = D - i; h <= D + 3; ++h) g.air(a, v, h, Raw);
    }
    for (int i = 0; i < 16; ++i) {
        const unsigned q = g.hash(i, 3, 0xc1);
        const int u = int(q % 9u) - 4, v = 26 - (13 + int((q >> 8) % 13u));
        if ((u >= 1 && v >= 6) || mag(u) <= 1 || (u == -3 && v == 9)) continue;
        for (int k = 0; k <= int((q >> 16) % 2u); ++k) g.put(u, v, -2 + k, (q >> 20) & 1u ? shade(plank, 18) : shade(dark, 10));
    }
    g.put(-4, 6, 0, t.glow, Glow); g.put(4, 1, 0, t.glow, Glow); g.feature(Lamp, 0, 4, -1, 0, t.glow);
    g.feature(Chest, -3, 9, -2, 1); g.feature(Foe, 0, 6, -2, 0); g.feature(Foe, -1, 2, -2, 1); g.feature(Foe, 0, 10, -2, 0);
    // The mast that stands, and the one that does not.
    for (int h = D + 1; h <= D + 25; ++h) g.stone(0, 6, h, dark);
    for (int a = -8; a <= 8; ++a) g.stone(a, 6, D + 17, dark);
    for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) if (round(a, b, 2)) { g.stone(a, 6 + b, D + 21, plank); if (!round(a, b, 1)) g.stone(a, 6 + b, D + 22, dark); }
    if (!airship) for (int a = -7; a <= 7; ++a) for (int h = D + 7; h <= D + 16; ++h) {
        const unsigned q = g.hash(a / 2, h / 2, 0xc2) % 100u;
        if (q < 30 || (h < D + 10 && g.hash(a, 0, 0xc3) % 3u == 0)) continue;
        g.put(a, 6 + (h < D + 12 ? 1 : 0), h, (a + 8) % 4 == 0 ? shade(sail, -24) : sail);
    }
    for (int i = 0; i <= 22; ++i) { g.stone(-9 - i, -6 - i / 4, (std::max)(g.g(-9 - i, -6 - i / 4) + 1, 2 - i / 3), dark); if (i == 14) for (int b = -4; b <= 4; ++b) g.stone(-9 - i, -6 - i / 4 + b, g.g(-9 - i, -9 + b) + 1, dark); }
    if (airship) {
        // The frame of the bag she hung from: hoops, a keel of spars, what is left of the cloth.
        const int C = D + 19;
        for (int s = 2; s <= 24; ++s) {
            const int v = 26 - s; const bool hoop = (s - 2) % 6 == 0;
            for (int a = -12; a <= 12; ++a) for (int h = C - 10; h <= C + 10; ++h) {
                const float d = std::sqrt(float(a * a) / 121.f + float((h - C) * (h - C)) / 81.f);
                if (d < .93f || d > 1.07f) continue;
                const float bearing = std::atan2(float(h - C), float(a));
                if (hoop) { if (g.hash(s, int(bearing * 2.f + 8.f), 0xc4) % 5u) g.stone(a, v, h, iron); }
                else if (bearing > .5f && bearing < 2.64f) { if (g.hash(s / 3, int(bearing * 3.f + 9.f), 0xc5) % 100u < 46) g.put(a, v, h, (s & 1) ? sail : shade(sail, -20)); }
                else if (mag(a) >= 11 && h == C) g.stone(a, v, h, iron);
            }
            if (hoop) for (int sa : {-7, 7}) for (int h = D + 3; h <= C - 7; ++h) g.put(sa, v, h, rgb(150, 132, 96));
        }
        for (int b = -4; b <= 4; ++b) { g.stone(0, 28, D - 1 + b, iron); g.stone(b, 28, D - 1, iron); }
        g.stone(0, 27, D - 1, iron);
    } else {
        // The sand has taken one side of her.
        for (int s = 2; s <= 26; ++s) for (int a = 1; a <= 11; ++a) {
            const int u = -halfAt(s) - a, v = 26 - s, top = D - a + int(g.hash(u / 2, v / 2, 0xc6) % 2u);
            for (int h = g.g(u, v) + 1; h <= top; ++h) g.stone(u, v, h, t.moss, groundType(t));
        }
    }
    // The bow, the break between, and what spilled.
    const int bu = 4 + 9 / 4, bh = -2;
    g.put(bu, -10, D + bh + 1, t.glow, Glow); g.feature(Lamp, bu, -10, D + bh + 2, 0, t.glow);
    for (int h = D + bh + 1; h <= D + bh + 8; ++h) g.stone(bu + 1, -14, h, dark);
    g.feature(Chest, bu + 2, -18, D + bh + 1, 0); g.feature(Foe, bu - 1, -9, D + bh + 1, 0); g.feature(Foe, bu + 1, -16, D + bh + 1, 1);
    for (int i = 0; i < 18; ++i) {
        const unsigned q = g.hash(i, 4, 0xc7);
        const int u = int(q % 31u) - 9, v = -9 + int((q >> 8) % 15u);
        if (mag(u) <= 8 && v > -6 && v < 0) { const int base = g.g(u, v) + 1; g.stone(u, v, base, (q >> 16) & 1u ? plank : dark); if ((q >> 18) % 3u == 0) g.stone(u, v, base + 1, plank); }
        else if (mag(u) > 9) { const int base = g.g(u, v) + 1; g.stone(u, v, base, (q >> 16) & 1u ? shade(plank, 14) : dark); }
    }
    g.feature(Foe, -3, 12, D + 1, 0); g.feature(Foe, 3, 3, D + 1, 1); g.feature(Foe, -2, -3, g.g(-2, -3) + 1, 0); g.feature(Foe, 14, 10, g.g(14, 10) + 1, 1); g.feature(Foe, -14, 2, g.g(-14, 2) + 1, 0);
    g.brazier(12, 14, g.g(12, 14) + 1, t, 1); g.brazier(-13, -12, g.g(-13, -12) + 1, t, 1);
}

// ---- J: the spire -------------------------------------------------------------------------------------
inline void spire(Grid &g, const Theme &t) {
    const int Tall = 64;
    const Rgb body = t.wall, deep = t.wallDark, vein = t.glow;
    lawn(g, t, 0, 0, 30);
    if (t.flora == Ashen || t.flora == Frosty) for (int a = -29; a <= 29; ++a) for (int b = -29; b <= 29; ++b) if (round(a, b, 29) && g.hash((a + 40) / 5, (b + 40) / 5, 0xd1) % 6u == 0 && g.hash(a, b, 0xd2) % 4u)
        g.put(a, b, 0, t.flora == Ashen ? shade(vein, int(g.hash(a, b, 0xd3) % 20u) - 10) : shade(t.floorA, int(g.hash(a, b, 0xd3) % 8u)), t.flora == Ashen ? Glow : Paving);
    auto rad = [&](int h) { return 15.f * std::pow((std::max)(0.f, 1.f - float(h) / float(Tall + 2)), .7f); };
    auto sector = [](int a, int b) { return int((std::atan2(float(b), float(a)) + 3.14159f) * 12.f / 6.28319f) % 12; };
    for (int h = 1; h <= Tall; ++h) {
        const float r = rad(h);
        for (int a = -17; a <= 17; ++a) for (int b = -17; b <= 17; ++b) {
            const int s = sector(a, b);
            const float facet = r * (1.f + float(int(g.hash(s, h / 11, 0xd4) % 7u) - 3) * .035f);
            if (float(a * a + b * b) > facet * facet) continue;
            const bool lode = (s * 5 + h) % 17 == 0 || (s * 3 - h + 400) % 23 == 0;
            g.put(a, b, h, lode ? vein : g.grain((h + s * 3) % 9 < 2 ? deep : body, a, b, h, 4), lode ? Glow : Stone);
        }
    }
    for (int k = 0; k < 3; ++k) g.put(0, 0, Tall - k, shade(vein, 30), Glow);
    // The hall in its foot.
    for (int a = -11; a <= 11; ++a) for (int b = -11; b <= 11; ++b) for (int h = 1; h <= 8; ++h) if (round(a, b, h <= 4 ? 10 : h == 5 ? 9 : h == 6 ? 8 : h == 7 ? 6 : 4)) g.air(a, b, h, Raw);
    for (int a = -10; a <= 10; ++a) for (int b = -10; b <= 10; ++b) if (round(a, b, 10)) g.put(a, b, 0, g.grain(round(a, b, 3) ? t.trim : ((a * a + b * b) / 12) % 2 ? t.floorA : t.floorB, a, b, 0, 3), Paving);
    for (int a = -2; a <= 2; ++a) for (int b = 9; b <= 18; ++b) for (int h = 1; h <= 5 - (mag(a) == 2 ? 1 : 0); ++h) g.air(a, b, h, Raw);
    for (int i = 0; i < 6; ++i) { const float a = .52f + float(i) * 1.047f; if (i == 1) continue; g.crystal(int(std::lround(std::cos(a) * 8.f)), int(std::lround(std::sin(a) * 8.f)), 1, 3 + (i & 1), vein); }
    g.feature(Boss, 0, -2, 1); g.feature(Chest, 0, -6, 1, 2); g.feature(Foe, 5, 3, 1, 0); g.feature(Foe, -5, 2, 1, 1);
    g.feature(Lamp, 0, 0, 6, 0, vein);
    // The ledge winding up the outside to the heart.
    const int Heart = 36;
    float turn = 2.3f;
    for (int h = 1; h <= Heart; ++h) {
        const float r = rad(h), per = 2.5f / (r + 2.f);
        for (float q = 0.f; q < per + .04f; q += .025f) for (int k = -1; k <= 3; ++k) {
            const int u = int(std::lround(std::cos(turn + q) * (r + float(k)))), v = int(std::lround(std::sin(turn + q) * (r + float(k))));
            g.put(u, v, h, g.grain(k == 3 ? t.trim : t.floorA, u, v, h, 3));
            for (int c = 1; c <= 4; ++c) if (k >= 1) g.air(u, v, h + c, Raw);
        }
        if (h % 6 == 0) { const int u = int(std::lround(std::cos(turn) * (r + 3.f))), v = int(std::lround(std::sin(turn) * (r + 3.f))); g.put(u, v, h + 1, vein, Glow); }
        turn += per;
    }
    // The heart: a round room high in the spire, a light hanging in it that shows through three slits.
    for (int a = -6; a <= 6; ++a) for (int b = -6; b <= 6; ++b) for (int h = Heart + 1; h <= Heart + 8; ++h) if (round(a, b, h <= Heart + 5 ? 5 : h <= Heart + 7 ? 4 : 2)) g.air(a, b, h, Raw);
    for (int a = -5; a <= 5; ++a) for (int b = -5; b <= 5; ++b) if (round(a, b, 5)) g.put(a, b, Heart, g.grain(((a + b) & 1) ? t.floorA : t.floorB, a, b, Heart, 3), Paving);
    for (int r = 4; r <= 12; ++r) for (int s = -1; s <= 1; ++s) for (int h = Heart + 1; h <= Heart + 4; ++h)
        g.air(int(std::lround(std::cos(turn) * float(r) - std::sin(turn) * float(s))), int(std::lround(std::sin(turn) * float(r) + std::cos(turn) * float(s))), h, Raw);
    for (int i = 1; i <= 3; ++i) {
        const float a = turn + float(i) * 1.5708f;
        for (int r = 5; r <= 12; ++r) for (int h = Heart + 3; h <= Heart + 4; ++h) g.air(int(std::lround(std::cos(a) * float(r))), int(std::lround(std::sin(a) * float(r))), h, Raw);
    }
    for (int h = Heart + 4; h <= Heart + 8; ++h) g.put(0, 0, h, h == Heart + 8 ? deep : shade(vein, 24), h == Heart + 8 ? Stone : Glow);
    g.feature(Lamp, 0, 0, Heart + 3, 0, vein);
    g.feature(Chest, 0, -3, Heart + 1, 1); g.feature(Foe, 2, 2, Heart + 1, 2);
    // The shards round its foot.
    for (int i = 0; i < 8; ++i) {
        const unsigned q = g.hash(i, 5, 0xd5);
        const float a = float(i) * .785f + .2f, lean = .22f + float(q % 20u) * .01f;
        if (std::sin(a) > .8f) continue;
        const int reach = 19 + int((q >> 8) % 8u), tall = 8 + int((q >> 12) % 13u), r0 = 2 + int((q >> 16) % 2u);
        for (int k = 0; k <= tall; ++k) {
            const int cu = int(std::lround(std::cos(a) * (float(reach) + float(k) * lean))), cv = int(std::lround(std::sin(a) * (float(reach) + float(k) * lean)));
            const int r = (r0 * (tall - k) + tall / 2) / tall;
            for (int a2 = -r; a2 <= r; ++a2) for (int b2 = -r; b2 <= r; ++b2) if (round(a2, b2, r)) g.put(cu + a2, cv + b2, 1 + k, k >= tall - 1 ? shade(vein, 20) : g.grain(k % 5 == 4 ? deep : body, cu + a2, cv + b2, k, 4), k >= tall - 1 ? Glow : Stone);
        }
    }
    g.feature(Foe, 14, 20, 1, 0); g.feature(Foe, -16, 18, 1, 0); g.feature(Foe, 22, -4, 1, 1); g.feature(Foe, -20, -13, 1, 1); g.feature(Foe, 13, -20, 1, 0);
    g.feature(Chest, -20, -16, 1, 0);
}

// ---- M: the village in the air ------------------------------------------------------------------------
inline void stiltVillage(Grid &g, const Theme &t) {
    const int kind = t.variant;      // 0 round living trees, 1 on stilts over water, 2 on pinnacles of rock, 3 on the caps of great mushrooms
    struct Deck { int u, v, h, r; };
    static const Deck decks[6] = {{0, -8, 17, 10}, {-27, 12, 11, 6}, {26, 15, 12, 6}, {-24, -30, 14, 6}, {28, -26, 19, 6}, {0, 34, 8, 5}};
    static const int links[6][2] = {{5, 1}, {5, 2}, {1, 0}, {2, 0}, {0, 3}, {0, 4}};
    const Rgb wood = t.floorA, woodDark = t.floorB, post = t.wallDark, thatch = t.accent;
    auto low = [&](int u, int v, int r) { int lo = g.g(u, v); for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) lo = (std::min)(lo, g.g(u + a * r, v + b * r)); return lo; };
    if (kind == 1) for (int a = -44; a <= 44; ++a) for (int b = -44; b <= 44; ++b) {
        const int top = g.g(a, b);
        if (top <= 1 && round(a, b, 43) && g.hash((a + 60) / 7, (b + 60) / 7, 0xe1) % 3u) { for (int k = top; k <= 0; ++k) g.put(a, b, k, rgb(56, 108, 92), Water); g.stone(a, b, (std::min)(top, 0) - 1, shade(t.rock, -18), Rock); }
    }
    for (int i = 0; i < 6; ++i) {
        const Deck &d = decks[i];
        const int foot = low(d.u, d.v, d.r) - 2;
        if (kind == 2) {
            for (int a = -d.r - 7; a <= d.r + 7; ++a) for (int b = -d.r - 7; b <= d.r + 7; ++b) for (int k = foot; k < d.h; ++k) {
                const int r = d.r + (d.h - 1 - k) / 5 + int(g.hash((d.u + a + 80) / 3, (d.v + b + 80) / 3, k / 4 + 0xe2) % 2u);
                if (round(a, b, r)) g.stone(d.u + a, d.v + b, k, (k + 90) % 7 == 0 ? shade(t.rock, -14) : t.rock, Rock);
            }
        } else if (kind == 3) {
            for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) for (int k = foot; k < d.h - 1; ++k) if (round(a, b, k < foot + 5 ? 3 : 2)) g.stone(d.u + a, d.v + b, k, t.pillar);
            for (int a = -d.r - 1; a <= d.r + 1; ++a) for (int b = -d.r - 1; b <= d.r + 1; ++b) if (round(a, b, d.r + 1)) {
                g.stone(d.u + a, d.v + b, d.h - 1, shade(thatch, -24));
                if (!round(a, b, d.r - 1)) g.stone(d.u + a, d.v + b, d.h - 2, shade(thatch, -10));
                else if (((a + b) & 1) && !round(a, b, 3)) g.put(d.u + a, d.v + b, d.h - 2, t.glow, Glow);
            }
        } else if (kind == 0) {
            for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) for (int k = foot; k <= d.h + 15; ++k) if (round(a, b, k < foot + 4 ? 3 : i == 0 ? 2 : 1)) g.stone(d.u + a, d.v + b, k, (a + b) & 1 ? t.wall : post, Trunk);
            for (int a = -11; a <= 11; ++a) for (int b = -11; b <= 11; ++b) for (int k = 9; k <= 19; ++k) {
                const float e = float(a * a + b * b) / 110.f + float((k - 13) * (k - 13)) / 36.f;
                if (e <= 1.f && (e > .5f || k > 14) && g.hash(d.u + a, d.v + b, k + 0xe3) % 8u) g.stone(d.u + a, d.v + b, d.h + k, ((a + b + k) & 1) ? t.moss : shade(t.moss, -20), Leaf);
            }
        } else {
            const int n = i == 0 ? 8 : 4;
            for (int p = 0; p < n; ++p) {
                const float a = .785f + float(p) * 6.28319f / float(n);
                const int u = d.u + int(std::lround(std::cos(a) * float(d.r - 1))), v = d.v + int(std::lround(std::sin(a) * float(d.r - 1)));
                for (int k = g.g(u, v) - 2; k < d.h; ++k) g.stone(u, v, k, post);
            }
        }
        // The deck and its rail.
        for (int a = -d.r; a <= d.r; ++a) for (int b = -d.r; b <= d.r; ++b) if (round(a, b, d.r)) {
            g.put(d.u + a, d.v + b, d.h, kind == 3 ? g.grain(g.hash((a + 20) / 3, (b + 20) / 3, 0xe4 + i) % 5u == 0 ? t.pillar : thatch, a, b, 0, 4) : kind == 2 ? g.grain(((a + b) & 1) ? t.floorA : t.floorB, a, b, 0, 3) : g.grain((a & 1) ? wood : woodDark, a, b, 0, 3));
            for (int k = 1; k <= 7; ++k) if (g.type(d.u + a, d.v + b, d.h + k) != Trunk) g.air(d.u + a, d.v + b, d.h + k, Raw);
            if (!round(a, b, d.r - 1) && ((a + b) & 1) == 0 && kind != 3) g.stone(d.u + a, d.v + b, d.h + 1, kind == 2 ? t.rock : post);
        }
    }
    // The way up: a stair round a post to the lowest deck.
    {
        const Deck &d = decks[5];
        const int foot = low(d.u, d.v, 5);
        const float per = 2.3f / 3.f, turn0 = 3.14159f - float(d.h - foot) * per;
        for (int k = foot - 2; k <= d.h + 4; ++k) g.stone(d.u, d.v, k, post);
        for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) for (int k = foot - 2; k <= d.h; ++k) if (a == 0 || b == 0) g.stone(d.u + a, d.v + b, k, post);
        for (int a = -5; a <= 5; ++a) for (int b = -5; b <= 5; ++b) if (round(a, b, 5) && !round(a, b, 1) && within(a, b, 3.14159f - 2.6f, 2.5f)) { g.air(d.u + a, d.v + b, d.h, Raw); g.air(d.u + a, d.v + b, d.h + 1, Raw); }
        spiral(g, d.u, d.v, foot, d.h, 2, 4, wood, turn0, Stone, true);
        g.put(d.u, d.v, d.h + 5, t.glow, Glow);
    }
    for (const auto &l : links) {
        const Deck &a = decks[l[0]], &b = decks[l[1]];
        const float du = float(b.u - a.u), dv = float(b.v - a.v), len = std::sqrt(du * du + dv * dv);
        bridge(g, a.u + int(du / len * float(a.r - 1)), a.v + int(dv / len * float(a.r - 1)), a.h, b.u - int(du / len * float(b.r - 1)), b.v - int(dv / len * float(b.r - 1)), b.h, wood, post);
    }
    // The houses: four small, and the chief's hall open on every side.
    for (int i = 1; i <= 4; ++i) {
        const Deck &d = decks[i];
        if (kind == 2) {
            for (int a = -4; a <= 4; ++a) for (int b = -4; b <= 4; ++b) if (round(a, b, 4) && !round(a, b, 2) && g.hash(d.u + a, d.v + b, 0xe5) % 5u) { g.stone(d.u + a, d.v + b, d.h + 1, woodDark); if (!round(a, b, 3) && g.hash(d.u + a, d.v + b, 0xe6) % 2u) g.stone(d.u + a, d.v + b, d.h + 2, wood); }
            g.put(d.u, d.v, d.h + 1, t.pillar); g.put(d.u + 1, d.v, d.h + 1, t.pillar); g.put(d.u, d.v + 1, d.h + 1, t.glow, Glow);
        } else hut(g, d.u, d.v, d.h, 3, kind == 3 ? t.pillar : t.wall, thatch, 0, d.v > -8 ? -1 : 1, t.glow);
        if (kind == 0 && (i == 1 || i == 2)) {
            // The two goblins on the front decks cover the fire between the bridges.
            // Use their old roster slots. Open a firing notch on the inner lip.
            const int u = d.u + (i == 1 ? d.r : -d.r);
            g.carve(u, d.v, d.h + 1, u, d.v + 2, d.h + 3, Raw);
            g.feature(Foe, u, d.v + 1, d.h + 1, i & 1);
            g.features.back().perch = true;
        } else g.feature(Foe, d.u + (kind == 2 ? 5 : 4), d.v + (kind == 2 ? 0 : d.v > -8 ? -2 : 2), d.h + 1, i & 1);
        if (i == 2 || i == 3) g.feature(Chest, d.u - 1, d.v + (kind == 2 ? -1 : 0), d.h + 1, i == 3 ? 1 : 0);
        if (i == 1 || i == 4) g.feature(Foe, d.u - (kind == 2 ? 5 : 4), d.v + (kind == 2 ? 0 : d.v > -8 ? -3 : 3), d.h + 1, 2);
    }
    {
        const Deck &d = decks[0];
        for (int p = 0; p < 8; ++p) {
            const float a = .39f + float(p) * .785f;
            const int u = d.u + int(std::lround(std::cos(a) * 7.f)), v = d.v + int(std::lround(std::sin(a) * 7.f));
            for (int k = 1; k <= 6; ++k) g.stone(u, v, d.h + k, kind == 2 ? t.pillar : post);
        }
        if (kind != 0) for (int a = -9; a <= 9; ++a) for (int b = -9; b <= 9; ++b) for (int k = 0; k <= 8; ++k)
            if (round(a, b, 8 - k) && (7 - k < 0 || !round(a, b, 6 - k))) g.stone(d.u + a, d.v + b, d.h + 7 + k, kind == 2 ? ((k & 1) ? woodDark : wood) : (k & 1) ? shade(thatch, -14) : thatch);
        for (int a = -2; a <= 2; ++a) for (int b = -4; b <= -3; ++b) g.stone(d.u + a, d.v + b - 2, d.h + 1, kind == 2 ? t.pillar : woodDark);
        g.brazier(d.u - 5, d.v + 3, d.h + 1, t, 1); g.brazier(d.u + 5, d.v + 3, d.h + 1, t, 1);
        g.feature(Boss, d.u, d.v + 5, d.h + 1); g.feature(Chest, d.u, d.v - 6, d.h + 2, 2);
        g.feature(Foe, d.u - 5, d.v - 1, d.h + 1, 2); g.feature(Foe, d.u + 5, d.v - 1, d.h + 1, 1);
    }
    // Below: a fire, a few of them about it.
    g.brazier(0, 14, g.g(0, 14) + 1, t, 0); g.brazier(-14, -10, g.g(-14, -10) + 1, t, 2); g.brazier(15, -4, g.g(15, -4) + 1, t, 2);
    g.feature(Foe, 3, 16, g.g(3, 16) + 1, 0); g.feature(Foe, -3, 12, g.g(-3, 12) + 1, 0); g.feature(Foe, 20, 14, g.g(20, 14) + 1, 1);
}

// ---- N: the manor going under -------------------------------------------------------------------------
inline void sunkenManor(Grid &g, const Theme &t) {
    const Rgb water = rgb(62, 112, 96), wood = rgb(134, 96, 58), woodDark = rgb(104, 72, 44), tile = t.accent;
    lawn(g, t, 0, 4, 37);
    auto holed = [&](int u, int v) { return round(u - 6, v + 4, 5) || g.hash((u + 40) / 4, (v + 40) / 4, 0xf1) % 6u == 0; };
    // The house: two floors of plaster and timber, a roof the weather has opened.
    for (int u = -13; u <= 13; ++u) for (int v = -12; v <= 4; ++v) {
        const bool shell = mag(u) == 13 || v == -12 || v == 4;
        const bool stud = shell && ((mag(u) == 13 ? v + 12 : u + 13) % 5 == 0 || (mag(u) == 13 && (v == -12 || v == 4)));
        const bool bay = shell && !stud && ((mag(u) == 13 ? v + 12 : u + 13) % 5 == 2 || (mag(u) == 13 ? v + 12 : u + 13) % 5 == 3);
        for (int k = 1; k <= 14; ++k) {
            if (shell) { if (bay && (k == 3 || k == 4 || k == 10 || k == 11)) g.air(u, v, k, Raw); else g.stone(u, v, k, stud || k == 7 || k == 14 || k == 1 ? t.trim : t.wall); }
            else if (k == 7) { if (!(mag(u) <= 2 && v >= -10 && v <= -4) && !(round(u + 7, v - 0, 1)) && !(round(u - 9, v + 8, 1))) g.stone(u, v, k, (u & 1) ? wood : woodDark); else g.air(u, v, k, Raw); }
            else g.air(u, v, k, Raw);
        }
        if (!shell) g.put(u, v, 0, g.grain(((u + v) & 1) ? t.floorA : t.floorB, u, v, 0, 3), Paving);
    }
    for (int k = 0; k <= 7; ++k) for (int u = -14 + k; u <= 14 - k; ++u) for (int v = -13 + k; v <= 5 - k; ++v) {
        const bool edge = u == -14 + k || u == 14 - k || v == -13 + k || v == 5 - k;
        if (edge && !holed(u, v)) g.stone(u, v, 14 + k, (k & 1) ? shade(tile, -16) : tile);
    }
    for (int a = -1; a <= 1; ++a) for (int k = 1; k <= 5; ++k) g.air(a, 4, k, Raw);
    for (int k = 1; k <= 6; ++k) for (int s : {-2, 2}) g.stone(s, 5, k, t.trim);
    for (int a = -2; a <= 2; ++a) g.stone(a, 5, 6, t.trim);
    // The great stair to the ballroom.
    for (int i = 0; i <= 6; ++i) for (int u = -2; u <= 2; ++u) for (int k = 1; k <= 1 + i; ++k) g.stone(u, -4 - i, k, k == 1 + i ? (mag(u) == 2 ? t.trim : wood) : woodDark);
    for (int u = -2; u <= 2; ++u) g.stone(u, -11, 7, wood);
    for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) { g.put(6 + a, -4 + b, 12, t.glow, Glow); if (a == 0 && b == 0) { g.put(6, -4, 13, woodDark); g.put(6, -4, 11, shade(t.glow, 20), Glow); } }
    g.feature(Lamp, 6, -4, 10, 0, t.glow);
    g.brazier(-11, 2, 1, t, 2); g.brazier(11, 2, 1, t, 2); g.brazier(-11, -10, 8, t, 1); g.brazier(11, 2, 8, t, 1); g.brazier(-11, 2, 8, t, 1);
    g.feature(Boss, 5, -3, 8); g.feature(Chest, 11, -10, 8, 2); g.feature(Foe, -6, -2, 8, 2); g.feature(Foe, -8, -8, 8, 1);
    g.feature(Foe, -6, 0, 1, 0); g.feature(Foe, 6, -2, 1, 0); g.feature(Foe, 8, -9, 1, 1);
    // The glass house on the west, gone to garden.
    for (int u = -25; u <= -14; ++u) for (int v = -8; v <= 2; ++v) {
        const bool edge = u == -25 || v == -8 || v == 2;
        const bool rib = (u + 25) % 3 == 0 || ((v + 8) % 5 == 0 && edge);
        if (edge && ((u == -25 && (v + 8) % 3 == 0) || (u != -25 && (u + 25) % 3 == 0))) for (int k = 1; k <= 7; ++k) g.stone(u, v, k, t.trim);
        else if (edge) { g.stone(u, v, 1, t.trim); g.stone(u, v, 7, t.trim); }
        const int arch = 8 + (4 - mag(v + 3) * 4 / 5);
        if (rib && !edge) g.stone(u, v, arch, t.trim); else if (edge && u != -25) g.stone(u, v, 8, t.trim);
        if (!edge) {
            g.put(u, v, 0, g.grain(t.moss, u, v, 0, 6), Turf);
            const unsigned q = g.hash(u, v, 0xf2) % 100u;
            if (q < 40) g.feature(Plant, u, v, 1, q < 10 ? Flower : q < 24 ? Fern : Grass);
            else if (q < 44) { g.put(u, v, 1, rgb(70, 130, 60), Leaf); g.put(u, v, 2, t.glow, Glow); }
        }
    }
    for (int k = 1; k <= 5; ++k) for (int b = -4; b <= -2; ++b) g.air(-13, b, k, Raw);
    g.feature(Foe, -20, -3, 1, 1); g.feature(Foe, -17, 0, 1, 0); g.feature(Chest, -23, -6, 1, 0);
    // The east wing has gone down a floor into the water; a board walk crosses it.
    for (int u = 14; u <= 26; ++u) for (int v = -9; v <= 3; ++v) {
        const bool shell = u == 26 || v == -9 || v == 3;
        const int lean = (u - 14) / 4;
        for (int k = -3; k <= 5 - lean; ++k) { if (shell) g.stone(u, v, k, k == 5 - lean ? t.trim : ((u + v + k) % 9 == 0 ? t.wallDark : t.wall)); else g.air(u, v, k, Raw); }
        if (shell) continue;
        g.stone(u, v, -4, t.wallDark);
        const bool walk = (v >= -4 && v <= -2) || (u >= 22 && u <= 24);
        g.put(u, v, -3, walk ? g.grain((u & 1) ? wood : woodDark, u, v, 0, 3) : water, walk ? Stone : Water);
        if (!walk && g.hash(u, v, 0xf3) % 9u == 0) g.feature(Plant, u, v, -2, Lily);
        if ((u - 14) % 4 == 2 && (v == -8 || v == 2)) g.stone(u, v, 5 - lean, t.trim);
    }
    for (int i = 0; i <= 3; ++i) for (int b = -4; b <= -2; ++b) { for (int k = 1 - i; k <= 5; ++k) g.air(13 + i, b, k, Raw); for (int k = -3; k <= -i; ++k) g.stone(13 + i, b, k, k == -i ? wood : woodDark); }
    g.brazier(23, 0, -2, t, 1); g.brazier(23, -7, -2, t, 1);
    g.feature(Chest, 23, 1, -2, 1); g.feature(Foe, 20, -3, -2, 2); g.feature(Foe, 23, -5, -2, 0);
    // The tower at the corner, a room at its head.
    for (int u = 10; u <= 16; ++u) for (int v = 5; v <= 11; ++v) {
        const bool shell = u == 10 || u == 16 || v == 5 || v == 11;
        for (int k = 1; k <= 23; ++k) { if (shell) { if ((k == 19 || k == 20) && (u == 13 || v == 8)) g.air(u, v, k, Raw); else g.stone(u, v, k, k % 6 == 1 ? t.trim : t.wall); } else g.air(u, v, k, Raw); }
        for (int k = 0; k <= 5; ++k) if (u >= 9 + k && u <= 17 - k && v >= 4 + k && v <= 12 - k && (u == 9 + k || u == 17 - k || v == 4 + k || v == 12 - k || k == 5)) g.stone(u, v, 24 + k, (k & 1) ? shade(tile, -16) : tile);
    }
    for (int u = 9; u <= 17; ++u) for (int v = 4; v <= 12; ++v) if (u == 9 || u == 17 || v == 4 || v == 12) g.stone(u, v, 24, tile);
    for (int k = 1; k <= 4; ++k) for (int b = 7; b <= 9; ++b) g.air(10, b, k, Raw);
    {
        const float turn0 = 2.6f;
        spiral(g, 13, 8, 1, 17, 1, 2, wood, turn0);
        for (int k = 1; k <= 17; ++k) g.stone(13, 8, k, woodDark);
        const float end = spiralTurn(turn0, 1, 17, 1, 2);
        for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) if (!within(a, b, end - 2.6f, 2.4f) || (a == 0 && b == 0)) g.stone(13 + a, 8 + b, 17, wood);
        g.put(13, 8, 22, t.glow, Glow); g.feature(Lamp, 13, 8, 21, 0, t.glow);
        g.feature(Chest, 11, 7, 18, 1);
    }
    // The cellar, part under water.
    for (int i = 0; i <= 7; ++i) for (int u = -11; u <= -10; ++u) {
        for (int k = -8; k <= -1 - i; ++k) g.stone(u, -1 - i, k, k == -1 - i ? wood : t.wallDark);
        for (int k = -i; k <= (std::min)(-i + 5, 5); ++k) g.air(u, -1 - i, k, Built);
    }
    g.carve(-12, -11, -8, 6, 2, -4, Built);
    for (int u = -12; u <= -4; ++u) for (int v = -11; v <= -9; ++v) { g.put(u, v, -9, water, Water); g.stone(u, v, -10, t.wallDark); }
    for (int i = 0; i < 9; ++i) { const int u = -2 + i, v = (i % 3 == 2) ? 1 : 2; for (int k = -8; k <= -7; ++k) g.put(u, v, k, k == -7 && i % 2 ? woodDark : wood); }
    for (int s : {-6, 0}) g.pillar(s, -5, -8, -4, 0, t.pillar);
    g.brazier(4, -9, -8, t, 1); g.brazier(-8, 0, -8, t, 1);
    g.feature(Chest, 5, -6, -8, 1); g.feature(Foe, 0, -2, -8, 0); g.feature(Foe, -4, -7, -8, 1); g.feature(Foe, 3, 0, -8, 2);
    // The garden before the door: a wall half down, a fountain that still runs, beds gone wild.
    for (int u = -20; u <= 20; ++u) for (int v = 6; v <= 30; ++v) {
        const bool edge = mag(u) == 20 || v == 30;
        if (edge && !(v == 30 && mag(u) <= 2)) { const int top = 1 + int(g.hash(u / 3, v / 3, 0xf4) % 3u); for (int k = 1; k <= top; ++k) g.stone(u, v, k, t.wall); }
        else if (mag(u) <= 1 && v > 4) g.put(u, v, 0, g.grain(t.floorB, u, v, 0, 4), Paving);
        else if (!edge && (mag(u) == 6 || mag(u) == 15) && v >= 9 && v <= 26 && v != 17 && v != 18 && !(u >= 9 && v <= 12)) { g.stone(u, v, 1, rgb(64, 124, 58), Leaf); if (g.hash(u, v, 0xf5) % 3u) g.stone(u, v, 2, rgb(74, 136, 64), Leaf); }
        else if (!edge && mag(u) > 6 && mag(u) < 15 && g.hash(u, v, 0xf6) % 100u < 22 && !(u >= 8 && v <= 13)) g.feature(Plant, u, v, 1, g.hash(u, v, 0xf7) % 3u ? Flower : Grass);
    }
    for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) if (round(a, b, 3)) {
        if (round(a, b, 2)) { g.stone(a, 18 + b, 0, t.trim); g.put(a, 18 + b, 1, rgb(72, 150, 170), Water); } else g.stone(a, 18 + b, 1, t.trim);
    }
    for (int k = 1; k <= 4; ++k) g.stone(0, 18, k, t.trim);
    g.put(0, 18, 5, t.glow, Glow); g.feature(Lamp, 0, 18, 6, 0, t.glow);
    for (int s : {-3, 3}) { for (int k = 1; k <= 4; ++k) g.stone(s, 30, k, t.trim); g.put(s, 30, 5, t.glow, Glow); }
    g.feature(Foe, -10, 14, 1, 0); g.feature(Foe, 10, 22, 1, 0); g.feature(Foe, -4, 24, 1, 1);
    g.skin(t);
}

// ---- R: the bones -------------------------------------------------------------------------------------
inline void boneDen(Grid &g, const Theme &t) {
    const Rgb bone = t.pillar, boneDark = shade(t.pillar, -24), hide = t.accent;
    const int F = -13;
    auto spineH = [&](int v) {
        const float x = float(22 - v) / 56.f;
        return g.g(0, v) + (std::max)(1, int(4.f + 13.f * std::sin(3.14159f * (.12f + x * .88f)) * (1.f - x * .45f) - (x > .75f ? (x - .75f) * 14.f : 0.f) + .5f));
    };
    // The den under it, dug before the bones are laid so its skylights come up between the ribs.
    g.blob(0, 0, F, 24, 19, 10, Cave, 3);
    g.blob(-30, -8, F, 10, 9, 7, Cave, 4); g.blob(30, 6, F, 10, 9, 7, Cave, 5);
    g.passage(-18, -4, F, -24, -7, F, 2, 5, Cave); g.passage(18, 3, F, 24, 5, F, 2, 5, Cave);
    for (int i = 0; i < 5; ++i) { static const int w[5][2] = {{-8, 11}, {9, 5}, {-10, -7}, {8, -13}, {0, -1}}; g.lightWell(w[i][0], w[i][1], F + 6, 1, bone); }
    // The backbone and the ribs.
    for (int v = 22; v >= -34; --v) {
        const int h = spineH(v);
        for (int a = -1; a <= 1; ++a) for (int k = h - 1; k <= h; ++k) g.stone(a, v, k, (v + 60) % 5 < 2 ? boneDark : bone);
        if ((v + 60) % 5 == 0) { for (int a = -2; a <= 2; ++a) for (int k = h - 2; k <= h + 1; ++k) if (mag(a) < 2 || k < h + 1) g.stone(a, v, k, bone); for (int k = h + 2; k <= h + 4; ++k) g.stone(0, v, k, boneDark); }
    }
    for (int i = 0; i < 7; ++i) {
        const int v = 18 - i * 6, top = spineH(v);
        const int span = 10 + int(4.5f * std::sin(3.14159f * (float(i) + .8f) / 7.6f));
        for (int s : {-1, 1}) {
            const bool snapped = (i == 3 && s > 0) || (i == 5 && s < 0);
            for (float q = 0.f; q <= 1.6f; q += .02f) {
                if (snapped && q > .7f) break;
                const int u = s * int(std::lround(float(span) * std::sin(q)));
                const int ground = g.g(u, v);
                const int h = ground + int(std::lround(float(top - ground) * std::pow((std::max)(0.f, std::cos(q)), .8f)));
                for (int b = 0; b <= 1; ++b) for (int k = 0; k <= 1; ++k) g.stone(u, v + b, h - k, k ? boneDark : bone);
            }
            if (snapped) for (int a = 3; a <= span; ++a) g.stone(s * (a + 2), v + 3 + a / 4, g.g(s * (a + 2), v + 3 + a / 4) + 1, a % 4 == 0 ? boneDark : bone);
        }
    }
    for (int i = 1; i <= 12; ++i) { const int u = i, v = -34 - i / 3 + (i > 8 ? (i - 8) : 0); g.stone(u, v, g.g(u, v) + 1, bone); if (i < 6) g.stone(u, v, g.g(u, v) + 2, boneDark); }
    // The skull: you go in at the jaw and down through the back of it.
    const int sv = 37;
    for (int a = -10; a <= 10; ++a) for (int b = -11; b <= 13; ++b) for (int k = 1; k <= 13; ++k) {
        const float nose = b > 0 ? 1.f + float(b) * .035f : 1.f;
        const float outer = float(a * a) / (81.f / nose) + float(b * b) / (b > 0 ? 156.f : 100.f) + float(k * k) / (144.f / nose);
        const float inner = float(a * a) / (49.f / nose) + float(b * b) / (b > 0 ? 110.f : 64.f) + float(k * k) / (100.f / nose);
        if (outer > 1.f) continue;
        const int h = g.g(a, sv + b) + k;
        if (inner > 1.f) g.stone(a, sv + b, h, (a + b + k) % 11 == 0 ? boneDark : bone); else g.air(a, sv + b, h, Raw);
    }
    for (int a = -3; a <= 3; ++a) for (int b = 8; b <= 13; ++b) for (int k = 1; k <= 5; ++k) g.air(a, sv + b, g.g(a, sv + b) + k, Raw);
    for (int a : {-3, -1, 1, 3}) { g.stone(a, sv + 11, g.g(a, sv + 11) + 5, bone); g.stone(a, sv + 11, g.g(a, sv + 11) + 4, bone); if (mag(a) == 3) g.stone(a, sv + 11, g.g(a, sv + 11) + 1, bone); }
    for (int s : {-1, 1}) {
        for (int a = 3; a <= 5; ++a) for (int b = 3; b <= 6; ++b) for (int k = 7; k <= 9; ++k) g.air(s * a, sv + b, g.g(0, sv) + k, Raw);
        g.put(s * 4, sv + 4, g.g(0, sv) + 6, t.glow, Glow); g.put(s * 4, sv + 3, g.g(0, sv) + 7, shade(t.glow, 20), Glow);
        for (int i = 0; i <= 9; ++i) { const int u = s * (8 + i * 2 / 3), v = sv - 6 - i / 2, h = g.g(0, sv) + 8 + i; for (int a = 0; a <= (i < 6 ? 1 : 0); ++a) for (int k = 0; k <= (i < 4 ? 1 : 0); ++k) g.stone(u + s * a, v, h + k, i > 7 ? boneDark : bone); }
    }
    {
        const int run = g.descent(0, sv - 2, 0, -1, F, 2, Cave);
        g.passage(0, sv - 2 - run, F, 0, 17, F, 2, 6, Cave);
    }
    // The camp under the ribs.
    g.brazier(0, 7, g.g(0, 7) + 1, t, 0);
    tent(g, -6, 13, g.g(-6, 13) + 1, hide); tent(g, 7, -3, g.g(7, -3) + 1, hide); tent(g, -6, -15, g.g(-6, -15) + 1, shade(hide, 20));
    for (int i = 0; i < 4; ++i) {
        static const int p[4][2] = {{-15, 20}, {15, 16}, {-16, -12}, {15, -18}};
        const int base = g.g(p[i][0], p[i][1]);
        for (int k = 1; k <= 4; ++k) g.stone(p[i][0], p[i][1], base + k, k == 3 ? boneDark : bone);
        g.stone(p[i][0] - 1, p[i][1], base + 4, bone); g.stone(p[i][0] + 1, p[i][1], base + 4, bone);
        g.put(p[i][0], p[i][1], base + 5, t.glow, Glow);
    }
    g.feature(Foe, 3, 10, g.g(3, 10) + 1, 0); g.feature(Foe, -4, 4, g.g(-4, 4) + 1, 0); g.feature(Foe, 5, -8, g.g(5, -8) + 1, 1); g.feature(Foe, -3, -20, g.g(-3, -20) + 1, 1);
    g.feature(Foe, 0, sv + 2, g.g(0, sv + 2) + 1, 2);
    // Down in the den.
    for (int i = 0; i < 14; ++i) {
        const unsigned q = g.hash(i, 7, 0x101);
        const int u = int(q % 39u) - 19, v = int((q >> 8) % 29u) - 14;
        if (g.type(u, v, F) != Air || round(u, v + 2, 4)) continue;
        for (int k = 0; k <= int((q >> 16) % 2u); ++k) g.stone(u, v, F + k, (q >> 20) & 1u ? bone : boneDark);
    }
    g.brazier(-10, 2, F, t, 1); g.brazier(11, -4, F, t, 1); g.brazier(0, -12, F, t, 1); g.brazier(0, 12, F, t, 1);
    g.feature(Boss, 0, -4, F); g.feature(Chest, 0, -14, F, 2);
    g.feature(Foe, -8, 6, F, 0); g.feature(Foe, 9, 6, F, 1); g.feature(Foe, -12, -6, F, 2); g.feature(Foe, 12, -8, F, 0);
    g.feature(Chest, -32, -9, F, 1); g.feature(Foe, -29, -6, F, 1); g.feature(Chest, 33, 7, F, 0); g.feature(Foe, 29, 4, F, 2);
    g.skin(t);
    g.grow(t, 40);
}

// ---- S: the labyrinth ---------------------------------------------------------------------------------
inline void labyrinth(Grid &g, const Theme &t) {
    enum { N = 9, P = 6, O = -28 };
    const bool fungal = t.variant == 1;
    lawn(g, t, 0, 0, 41);
    bool east[N][N] = {}, north[N][N] = {}, seen[N][N] = {};
    auto court = [](int i, int j) { return i >= 3 && i <= 5 && j >= 3 && j <= 5; };
    for (int i = 3; i <= 5; ++i) for (int j = 3; j <= 5; ++j) { seen[i][j] = true; if (i < 5) east[i][j] = true; if (j < 5) north[i][j] = true; }
    static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int stack[N * N][2], n = 0;
    stack[n][0] = 4; stack[n][1] = 8; ++n; seen[4][8] = true;
    while (n) {
        const int i = stack[n - 1][0], j = stack[n - 1][1];
        int opts[4], count = 0;
        for (int k = 0; k < 4; ++k) { const int ni = i + d[k][0], nj = j + d[k][1]; if (ni >= 0 && ni < N && nj >= 0 && nj < N && !seen[ni][nj]) opts[count++] = k; }
        if (!count) { --n; continue; }
        const int k = opts[g.hash(i * 16 + j, n, 0xa1) % unsigned(count)], ni = i + d[k][0], nj = j + d[k][1];
        if (k == 0) east[i][j] = true; else if (k == 1) east[ni][j] = true; else if (k == 2) north[i][j] = true; else north[i][nj] = true;
        seen[ni][nj] = true; stack[n][0] = ni; stack[n][1] = nj; ++n;
    }
    north[4][2] = true; east[2][4] = true;
    for (int e = 0; e < 9; ++e) {
        const unsigned q = g.hash(e, 1, 0xa2);
        const int i = int(q % unsigned(N - 1)), j = int((q >> 8) % unsigned(N));
        if (!court(i, j) && !court(i + 1, j)) east[i][j] = true;
        const int i2 = int((q >> 16) % unsigned(N)), j2 = int((q >> 24) % unsigned(N - 1));
        if (!court(i2, j2) && !court(i2, j2 + 1)) north[i2][j2] = true;
    }
    const int End = O + N * P + 1;
    for (int u = O; u <= End; ++u) for (int v = O; v <= End; ++v) {
        const int iu = (u - O) / P, ru = (u - O) % P, jv = (v - O) / P, rv = (v - O) % P;
        bool wall = false;
        if (ru < 2 && rv < 2) wall = !(iu >= 4 && iu <= 5 && jv >= 4 && jv <= 5);
        else if (ru < 2) wall = !(iu >= 1 && iu < N && jv < N && east[iu - 1][jv]);
        else if (rv < 2) wall = !(jv >= 1 && jv < N && iu < N && north[iu][jv - 1]) && !(jv == N && iu == 4);
        if (!wall) { g.put(u, v, 0, g.grain(((u + v) & 1) ? t.floorA : t.floorB, u, v, 0, 4), Paving); continue; }
        const int top = 5 + int(g.hash(u / 2, v / 2, 0xa3) % 2u);
        for (int k = 1; k <= top; ++k) g.stone(u, v, k, fungal ? (k == top ? t.accent : (g.hash(u, v, k) & 3u) ? t.wall : t.wallDark) : (g.hash(u, v, k + 0xa4) % 3u ? t.wall : t.wallDark), Leaf);
        if (fungal && g.hash(u, v, 0xa5) % 7u == 0) g.put(u, v, top + 1, t.glow, Glow);
        else if (!fungal && g.hash(u, v, 0xa5) % 13u == 0) g.put(u, v, top, t.accent, Leaf);
    }
    // The gate.
    for (int s : {-3, 2}) for (int v = End - 1; v <= End; ++v) for (int k = 1; k <= 8; ++k) g.stone(s, v, k, t.trim);
    for (int a = -3; a <= 2; ++a) for (int v = End - 1; v <= End; ++v) for (int k = 7; k <= 8; ++k) g.stone(a, v, k + (a == -1 || a == 0 ? 1 : 0), t.trim);
    g.brazier(-5, End + 2, 1, t, 2); g.brazier(4, End + 2, 1, t, 2);
    // The court at the heart: a fountain, flower beds, what the maze is kept for.
    for (int a = -8; a <= 7; ++a) for (int b = -8; b <= 7; ++b) {
        g.put(a, b, 0, g.grain(round(a, b, 5) ? (((a * a + b * b) / 6) % 2 ? t.trim : t.floorA) : ((a + b) & 1) ? t.floorA : t.floorB, a, b, 0, 3), Paving);
        if ((a == -8 || a == 7 || b == -8 || b == 7) && !(mag(a) <= 2 || mag(b) <= 2)) { g.put(a, b, 0, g.grain(t.moss, a, b, 0, 5), Turf); if (g.hash(a, b, 0xa6) % 3u) g.feature(Plant, a, b, 1, fungal ? Shroom : Flower); }
    }
    for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) if (round(a, b, 3)) { if (round(a, b, 2)) g.put(a, b, 1, rgb(70, 150, 176), Water); else g.stone(a, b, 1, t.trim); }
    for (int k = 1; k <= 4; ++k) g.stone(0, 0, k, t.trim);
    g.put(0, 0, 5, t.glow, Glow); g.put(0, 0, 6, shade(t.glow, 24), Glow); g.feature(Lamp, 0, 0, 7, 0, t.glow);
    for (int sa : {-7, 6}) for (int sb : {-7, 6}) g.brazier(sa, sb, 1, t, 2);
    g.feature(Boss, 0, -5, 1); g.feature(Chest, 0, 6, 1, 2); g.feature(Foe, -5, 3, 1, 2); g.feature(Foe, 5, 3, 1, 2);
    // The dead ends keep something each; a light at every few turnings.
    int ends = 0;
    for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) {
        if (court(i, j)) continue;
        const int cu = O + P * i + 3, cv = O + P * j + 3;
        const int ways = (i < N - 1 && east[i][j]) + (i > 0 && east[i - 1][j]) + (j < N - 1 && north[i][j]) + (j > 0 && north[i][j - 1]) + (i == 4 && j == N - 1);
        if (ways == 1) {
            const int what = ends++ % 3;
            if (what == 0) g.feature(Chest, cu, cv, 1, ends % 2);
            else if (what == 1) g.feature(Foe, cu, cv, 1, ends % 3);
            g.brazier(cu + 1, cv + 1, 1, t, 2);
        } else if ((i * 3 + j * 5) % 7 == 0) g.brazier(cu - 1, cv - 1, 1, t, 2);
        else if (g.hash(i, j, 0xa7) % 5u == 0 && !(i == 4 && j >= 7)) g.feature(Foe, cu, cv, 1, int(g.hash(i, j, 0xa8) % 2u));
    }
}
} // namespace wildshape
