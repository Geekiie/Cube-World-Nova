// The overworld places that lie under the ground (WildPlaces.h; the kit is WildPlaceKit.inl). Each is
// entered from the +v side of its site and runs toward -v. After Wollay's own preview of his bigger
// dungeons: dark halls on tall pale pillars with shafts of daylight and garden ledges, a corridor of
// spikes, a cavern round a lake of lava crossed on a battlemented causeway with platforms hanging over
// the pit, a cave about a glowing growth, torch-lit vaults over water, pale ledges round a dark well.
namespace wildshape {

// A broken colonnade round the head of a stair, so the way down is seen from far off.
inline void portico(Grid &g, const Theme &t, int u, int v, int tall = 7) {
    const int h = g.g(u, v);
    for (int a = -5; a <= 5; ++a) for (int b = -3; b <= 4; ++b) {
        const int top = g.g(u + a, v + b);
        if (mag(top - h) <= 2) g.put(u + a, v + b, top, g.grain(((a + b) & 1) ? t.floorA : t.floorB, a, b, 0, 3), Paving);
    }
    for (int sa : {-4, 4}) for (int b : {-2, 3}) {
        const int broken = int(g.hash(sa, b, 0x21) % 4u);
        g.pillar(u + sa, v + b, g.g(u + sa, v + b) + 1, g.g(u + sa, v + b) + tall - broken, 0, t.pillar);
    }
    for (int a = -4; a <= 4; ++a) if (g.hash(a, 7, 0x22) % 4u) g.stone(u + a, v + 3, h + tall + 1, t.trim);
    g.brazier(u - 2, v + 5, g.g(u - 2, v + 5) + 1, t, 2); g.brazier(u + 2, v + 5, g.g(u + 2, v + 5) + 1, t, 2);
}
// A doorway's frame in a wall the passage has just pierced: jambs and a lintel of trim round u0..u1 at v.
inline void doorFrame(Grid &g, const Theme &t, int u0, int u1, int v, int floor, int tall) {
    for (int k = floor; k <= floor + tall; ++k) { g.stone(u0 - 1, v, k, t.trim); g.stone(u1 + 1, v, k, t.trim); }
    for (int a = u0 - 1; a <= u1 + 1; ++a) g.stone(a, v, floor + tall, t.trim);
}

// ---- A: the pillared halls ----------------------------------------------------------------------------
inline void halls(Grid &g, const Theme &t) {
    const int F = -18, C = F + 10;
    portico(g, t, 0, 46);
    const int run = g.descent(0, 43, 0, -1, F, 2);
    const int foot = 43 - run;
    g.passage(0, foot, F, 0, 17, F, 2, 6);
    // The great hall: two rows of pillars, a ledge of garden down either wall, daylight through the roof.
    g.carve(-16, -22, F, 16, 16, C, Fine);
    doorFrame(g, t, -2, 2, 17, F, 6);
    for (int sa : {-1, 1}) {
        for (int v = -18; v <= 12; v += 6) g.pillar(sa * 8, v, F, C, 1, t.pillar);
        for (int u = 13; u <= 16; ++u) for (int v = -20; v <= 14; ++v) {
            g.stone(sa * u, v, F, u == 13 ? t.trim : t.wall); g.stone(sa * u, v, F + 1, u == 13 ? t.trim : t.moss, u == 13 ? Stone : Turf);
            if (u > 13) {
                const unsigned q = g.hash(sa * u, v, 0x31) % 100u;
                if (q < 34) g.feature(Plant, sa * u, v, F + 2, q < 9 ? Flower : q < 22 ? Fern : Grass);
            }
        }
        for (int v : {-12, 0, 10}) { for (int u = 11; u <= 12; ++u) g.stone(sa * u, v, F, t.trim); g.feature(Foe, sa * 15, v + 2, F + 2, 2); }
        for (int v : {-15, -3, 9}) g.brazier(sa * 5, v, F, t);
    }
    for (int v : {-13, 1}) {
        g.lightWell(0, v, C + 1, 2, t.trim);
        for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) if (round(a, b, 3)) {
            g.stone(a, v + b, F, round(a, b, 2) ? t.moss : t.trim, round(a, b, 2) ? Turf : Stone);
            if (round(a, b, 2) && (a || b) && g.hash(a, v + b, 0x32) % 3u == 0) g.feature(Plant, a, v + b, F + 1, Flower);
        }
    }
    g.feature(Foe, -4, 6, F, 0); g.feature(Foe, 4, -6, F, 0); g.feature(Foe, 0, -18, F, 1); g.feature(Foe, -6, -9, F, 1);
    // A store either side of the hall.
    for (int sa : {-1, 1}) {
        g.carve(sa > 0 ? 20 : -30, -8, F, sa > 0 ? 30 : -20, 4, F + 5, Built);
        g.passage(sa * 16, -2, F + 2, sa * 20, -2, F, 1, 5);
        g.brazier(sa * 28, 2, F, t);
        if (sa > 0) g.feature(Chest, 28, -4, F, 0); else { g.feature(Foe, -26, -5, F, 0); g.feature(Foe, -24, 1, F, 1); }
    }
    // The corridor of spikes, lit along its floor, and the hall's keeper beyond it.
    g.carve(-2, -41, F, 2, -23, F + 5, Built);
    doorFrame(g, t, -2, 2, -23, F, 6);
    for (int v = -40; v <= -24; ++v) {
        if ((v & 1) == 0) for (int sa : {-2, 2}) { g.put(sa, v, F, shade(t.wallDark, -20)); g.put(sa, v, F + 1, shade(t.trim, 20)); }
        if (((v % 4) + 4) % 4 == 0) for (int sa : {-3, 3}) g.put(sa, v, F, t.accent, Glow);
    }
    g.feature(Foe, 0, -30, F, 2); g.feature(Foe, 0, -37, F, 1);
    g.carve(-10, -55, F, 10, -42, F + 9, Fine);
    doorFrame(g, t, -2, 2, -42, F, 6);
    for (int sa : {-1, 1}) for (int v : {-52, -45}) g.pillar(sa * 7, v, F, F + 9, 1, t.pillar);
    g.lightWell(0, -49, F + 10, 1, t.trim);
    for (int a = -4; a <= 4; ++a) for (int b = -54; b <= -51; ++b) g.stone(a, b, F, t.trim);
    g.feature(Boss, 0, -48, F); g.feature(Chest, 0, -53, F + 1, 2);
    g.brazier(-8, -48, F, t); g.brazier(8, -48, F, t);
    g.skin(t);
}

// ---- B: the lava grotto -------------------------------------------------------------------------------
inline void lavaGrotto(Grid &g, const Theme &t) {
    const int L = -22, D = -13;            // the lava's surface and the height folk walk at
    const Rgb lava = t.glow, crust = rgb(120, 34, 18);
    g.blob(0, 50, g.g(0, 50) - 1, 5, 4, 5, Cave, 3);
    const int run = g.descent(0, 46, 0, -1, D, 2, Cave);
    g.passage(0, 46 - run, D, 0, 22, D, 2, 6, Cave);
    g.blob(0, -4, L, 30, 27, 19, Cave, 1);
    // The lake: glowing, with rafts of dark crust; the shelf the way in comes out on; the far shore.
    for (int u = -32; u <= 32; ++u) for (int v = -32; v <= 26; ++v) {
        if (g.type(u, v, L + 1) != Air) continue;
        const unsigned q = g.hash(u / 2, v / 2, 0x41) % 100u;
        g.put(u, v, L, q < 16 ? crust : shade(lava, int(g.hash(u, v, 0x42) % 25u) - 12), q < 16 ? Rock : Glow);
        const bool shelf = v >= 15 + int(g.hash(u / 5, 1, 0x43) % 3u) || v <= -22 - int(g.hash(u / 5, 2, 0x43) % 3u);
        if (shelf) for (int h = L + 1; h < D; ++h) g.stone(u, v, h, shade(t.rock, -6), Rock);
    }
    // The causeway on its arches, a battlement either side, and the round island it crosses.
    for (int v = -22; v <= 15; ++v) for (int u = -3; u <= 3; ++u) {
        const bool pier = ((v + 24) % 8) < 2;
        for (int h = L + 1; h < D; ++h) {
            const bool arch = h >= D - 3 - (std::min)((v + 24) % 8 - 2, 7 - (v + 24) % 8) && !pier;
            if (pier || arch || h == D - 1) g.stone(u, v, h, h == D - 1 ? t.floorA : t.wall);
        }
        if (mag(u) == 3) { g.stone(u, v, D, t.wall); if ((v & 1) == 0) g.stone(u, v, D + 1, t.trim); }
    }
    for (int a = -8; a <= 8; ++a) for (int b = -8; b <= 8; ++b) if (round(a, b, 7)) {
        for (int h = L + 1; h < D; ++h) if (round(a, b, 7 - (D - 1 - h) / 3)) g.stone(a, -4 + b, h, h == D - 1 ? (((a + b) & 1) ? t.floorA : t.floorB) : t.wall);
        if (!round(a, b, 6) && mag(a) > 3 && mag(b) > 1) { g.stone(a, -4 + b, D, t.wall); if (((a + b) & 1) == 0) g.stone(a, -4 + b, D + 1, t.trim); }
    }
    for (int sa : {-1, 1}) for (int v : {-14, 6}) {
        int top = D; while (top < Grid::Hi - 1 && g.type(sa * 12, v, top + 1) == Air) ++top;
        g.pillar(sa * 12, v, L + 1, top + 1, 2, t.pillar);
    }
    g.brazier(-5, -4, D, t, 2); g.brazier(5, -4, D, t, 2);
    g.feature(Foe, 0, 8, D, 0); g.feature(Foe, 0, -4, D, 1); g.feature(Foe, -2, -16, D, 0); g.feature(Foe, 2, 18, D, 2);
    // Slabs of rock hanging over the pit, a stride apart, out to a hoard in the east wall.
    static const int slabs[5][3] = {{10, -4, 0}, {15, -2, 1}, {20, -5, 1}, {25, -3, 2}, {30, -5, 3}};
    for (const auto &s : slabs) for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) {
        g.stone(s[0] + a, s[1] + b, D - 1 + s[2], ((a + b) & 1) ? t.floorA : t.floorB);
        const int hang = (a == 0 && b == 0) ? 5 : (a == 0 || b == 0) ? 3 : 1;
        for (int k = 1; k <= hang; ++k) g.stone(s[0] + a, s[1] + b, D - 1 + s[2] - k, shade(t.rock, -8), Rock);
    }
    g.blob(37, -5, D + 3, 6, 6, 6, Cave, 5);
    for (int u = 32; u <= 34; ++u) for (int v = -6; v <= -4; ++v) for (int h = D + 3; h <= D + 6; ++h) g.air(u, v, h, Cave);
    g.feature(Chest, 39, -5, D + 3, 1); g.crystal(41, -2, D + 3, 3, t.accent);
    // The dark door in the far shore and the hall behind it.
    g.carve(-9, -46, D, 9, -33, D + 8, Built);
    g.passage(0, -33, D, 0, -24, D, 2, 6, Built);
    doorFrame(g, t, -2, 2, -32, D, 6);
    for (int sa : {-1, 1}) { g.pillar(sa * 6, -36, D, D + 8, 1, t.pillar); g.pillar(sa * 6, -43, D, D + 8, 1, t.pillar); g.brazier(sa * 8, -39, D, t); }
    for (int u = -2; u <= 2; ++u) for (int v = -45; v <= -44; ++v) g.put(u, v, D - 1, lava, Glow);
    g.feature(Boss, 0, -39, D); g.feature(Chest, 0, -42, D, 2);
    g.skin(t);
    g.grow(t, 90);
}

// ---- C: the glowing cave ------------------------------------------------------------------------------
inline void glowCave(Grid &g, const Theme &t) {
    const int F = -15;
    g.blob(-28, 46, g.g(-28, 46) - 1, 5, 4, 5, Cave, 2);
    const int run = g.descent(-28, 43, 0, -1, -11, 2, Cave);
    g.blob(-22, 20, -12, 14, 12, 9, Cave, 3);
    g.passage(-28, 43 - run, -11, -24, 26, -12, 2, 6, Cave);
    g.blob(6, -4, F, 25, 21, 14, Cave, 4);
    g.passage(-12, 14, -12, -6, 6, F, 3, 6, Cave);
    g.blob(-30, -28, -13, 13, 12, 8, Cave, 5);
    g.passage(-12, -12, F, -22, -22, -13, 2, 6, Cave);
    g.blob(32, -36, -14, 12, 11, 9, Cave, 6);
    g.passage(20, -18, F, 28, -30, -14, 2, 6, Cave);
    // The growth the cave is named for: pale spars leaning out from one root, taller than a house.
    for (int i = 0; i < 9; ++i) {
        const float turn = float(i) * 0.6981f + float(g.hash(i, 0, 0x51) % 40u) * .01f;
        const int reach = i == 0 ? 0 : 3 + int(g.hash(i, 1, 0x51) % 4u), tall = i == 0 ? 12 : 5 + int(g.hash(i, 2, 0x51) % 5u);
        for (int k = 0; k < tall; ++k) {
            const int u = 6 + int(std::lround(std::cos(turn) * float(reach) * float(k + 2) / float(tall + 2)));
            const int v = -4 + int(std::lround(std::sin(turn) * float(reach) * float(k + 2) / float(tall + 2)));
            g.put(u, v, F + k, k >= tall - 2 ? shade(t.glow, 26) : t.glow, Glow);
            if (k < tall / 2) g.put(u + 1, v, F + k, shade(t.glow, -20), Glow);
        }
    }
    for (int a = -4; a <= 4; ++a) for (int b = -4; b <= 4; ++b) if (round(a, b, 4) && !round(a, b, 2) && g.hash(a, b, 0x52) % 3u == 0) g.put(6 + a, -4 + b, F, shade(t.glow, -30), Glow);
    // A still pool in the west chamber, a shaft of day over the first.
    for (int a = -7; a <= 7; ++a) for (int b = -6; b <= 6; ++b) if (round(a, b, 6)) { g.put(-30 + a, -28 + b, -14, rgb(60, 130, 170), Water); g.stone(-30 + a, -28 + b, -15, shade(t.rock, -20), Rock); }
    g.lightWell(-22, 20, -4, 1, t.rock);
    g.crystal(-36, -24, -13, 4, t.accent); g.crystal(-24, -36, -13, 3, t.accent);
    g.feature(Foe, -20, 16, -12, 0); g.feature(Foe, -2, 4, F, 0); g.feature(Foe, 14, -10, F, 1); g.feature(Foe, 16, 4, F, 2);
    g.feature(Foe, -21, -21, -13, 1); g.feature(Foe, 22, -2, F, 0); g.feature(Chest, -39, -27, -13, 0);
    g.feature(Boss, 32, -36, -14); g.feature(Chest, 38, -40, -14, 2);
    g.crystal(26, -40, -14, 5, t.glow); g.crystal(38, -32, -14, 4, t.glow);
    g.skin(t);
    g.grow(t, 30);
}

// ---- D: the sunken cistern ----------------------------------------------------------------------------
inline void cistern(Grid &g, const Theme &t) {
    const int F = -12;
    const Rgb water = rgb(52, 112, 150);
    // The well house over the stair.
    const int top = g.g(0, 46);
    for (int a = -4; a <= 4; ++a) for (int b = -4; b <= 4; ++b) {
        if (!round(a, b, 4)) continue;
        const bool rim = !round(a, b, 3);
        if (rim && !(b < 0 && mag(a) <= 1)) for (int k = 1; k <= 5; ++k) g.stone(a, 50 + b, top + k, k == 5 ? t.trim : t.wall);
        for (int k = 6; k <= 8; ++k) if (round(a, b, 4 - (k - 6) * 2)) g.stone(a, 50 + b, top + k, t.accent);
    }
    const int run = g.descent(0, 45, 0, -1, F, 1);
    // A vaulted way: a walk either side of the channel, a round head over it, torches in the walls.
    auto vault = [&](int u0, int v0, int u1, int v1) {
        const bool alongV = u0 == u1;
        const int n = alongV ? mag(v1 - v0) : mag(u1 - u0), step = (alongV ? v1 - v0 : u1 - u0) < 0 ? -1 : 1;
        for (int i = 0; i <= n; ++i) for (int s = -4; s <= 4; ++s) {
            const int u = alongV ? u0 + s : u0 + i * step, v = alongV ? v0 + i * step : v0 + s;
            const int head = F + (mag(s) <= 1 ? 6 : mag(s) <= 3 ? 5 : 3);
            for (int h = F; h <= head; ++h) g.air(u, v, h, Built);
            if (mag(s) <= 2 && i % 14 >= 2) { g.air(u, v, F - 1, Built); g.put(u, v, F - 2, water, Water); g.stone(u, v, F - 3, t.wallDark); }      // a slab across it every few strides
            if (mag(s) == 4 && i % 9 == 4) g.put(alongV ? u0 + (s > 0 ? 5 : -5) : u, alongV ? v : v0 + (s > 0 ? 5 : -5), F + 3, t.glow, Glow);
        }
    };
    vault(0, 45 - run, 0, -44);
    vault(-44, -6, 44, -6);
    // The great cistern at the crossing: a ring walk round deep water, an island on four pillars, daylight through a grate.
    for (int a = -15; a <= 15; ++a) for (int b = -15; b <= 15; ++b) {
        if (!round(a, b, 14)) continue;
        for (int h = F; h <= F + 11 - (round(a, b, 9) ? 0 : round(a, b, 12) ? 1 : 3); ++h) g.air(a, -6 + b, h, Fine);
        if (round(a, b, 10) && !round(a, b, 3)) { g.air(a, -6 + b, F - 1, Fine); g.put(a, -6 + b, F - 2, water, Water); g.put(a, -6 + b, F - 3, water, Water); g.stone(a, -6 + b, F - 4, t.wallDark); }
        if (round(a, b, 3)) g.put(a, -6 + b, F - 1, ((a + b) & 1) ? t.floorA : t.floorB, Paving);
    }
    for (int s : {-1, 1}) { for (int i = 4; i <= 10; ++i) { g.put(s * i, -6, F - 1, t.floorA, Paving); g.put(0, -6 + s * i, F - 1, t.floorB, Paving); } }
    for (int sa : {-1, 1}) for (int sb : {-1, 1}) g.pillar(sa * 7, -6 + sb * 7, F - 3, F + 10, 1, t.pillar);
    g.lightWell(0, -6, F + 12, 2, t.trim);
    g.brazier(0, -6, F, t, 2);
    // A chamber at the end of each arm.
    static const int ends[3][2] = {{-46, -6}, {46, -6}, {0, -46}};
    for (int i = 0; i < 3; ++i) {
        const int cu = ends[i][0], cv = ends[i][1];
        for (int a = -8; a <= 8; ++a) for (int b = -8; b <= 8; ++b) if (round(a, b, 8)) for (int h = F; h <= F + 7 - (round(a, b, 5) ? 0 : 2); ++h) g.air(cu + a, cv + b, h, Built);
        for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) if (round(a, b, 3)) g.air(cu + a, cv + b, F - 1, Built), g.put(cu + a, cv + b, F - 2, water, Water), g.stone(cu + a, cv + b, F - 3, t.wallDark);
        for (int s : {-6, 6}) { g.put(cu + (i == 2 ? s : 0), cv + (i == 2 ? 0 : s), F + 3, t.glow, Glow); }
    }
    g.feature(Chest, 50, -6, F, 1); g.feature(Foe, 44, -1, F, 1); g.feature(Foe, 42, -11, F, 0);
    g.feature(Foe, -44, -2, F, 0); g.feature(Foe, -48, -9, F, 0); g.feature(Foe, -42, -11, F, 2); g.feature(Chest, -51, -6, F, 0);
    g.feature(Boss, 5, -46, F); g.feature(Chest, 0, -52, F, 2);
    g.feature(Foe, 3, 20, F, 0); g.feature(Foe, -12, -1, F, 1); g.feature(Foe, 12, -3, F, 2); g.feature(Foe, -3, -26, F, 1);
    g.skin(t);
}

// ---- E: the galleries round the dark well --------------------------------------------------------------
inline void galleries(Grid &g, const Theme &t) {
    const int T = -8, M = -14, B = -20;     // the three walks
    portico(g, t, 0, 46);
    const int run = g.descent(0, 43, 0, -1, T, 2);
    g.passage(0, 43 - run, T, 0, 18, T, 2, 5);
    // The well, open from its floor to its roof, and one shaft of daylight down its middle.
    g.carve(-10, -10, B, 10, 10, T + 6, Fine);
    g.lightWell(0, 0, T + 7, 2, t.trim);
    const int levels[3] = {T, M, B};
    for (int i = 0; i < 3; ++i) {
        const int f = levels[i];
        for (int u = -17; u <= 17; ++u) for (int v = -17; v <= 17; ++v) {
            const int ring = (std::max)(mag(u), mag(v));
            if (ring <= 10) continue;
            for (int h = f; h <= f + 4; ++h) g.air(u, v, h, Built);
            // A pillar every fourth block on the well's edge, a low rail between.
            if (ring == 11) {
                const int along = mag(u) == 11 ? v : u;
                if (((along % 4) + 4) % 4 == 0 || (mag(u) == 11 && mag(v) == 11)) for (int h = f; h <= f + 4; ++h) g.stone(u, v, h, t.pillar);
                else if (i < 2) g.stone(u, v, f, t.trim);
            }
        }
        // Niches in the outer wall, a light in every third.
        for (int s = -14; s <= 14; s += 4) for (int side = 0; side < 4; ++side) {
            const int u = side == 0 ? s : side == 1 ? s : side == 2 ? 18 : -18, v = side == 0 ? 18 : side == 1 ? -18 : s;
            if (i == 0 && side == 0 && mag(s) <= 2) continue;
            for (int h = f; h <= f + 2; ++h) g.air(u, v, h, Built);
            if (((s + 14) / 4 + side + i) % 3 == 0) g.put(u, v, f, t.glow, Glow);
            else if (((s + 14) / 4 + side) % 3 == 1) g.stone(u, v, f, t.trim);
        }
    }
    // The stairs from walk to walk: down the east side, then down the west.
    for (int k = 0; k < 6; ++k) for (int u = 14; u <= 16; ++u) { for (int h = T - k; h <= T + 4; ++h) g.air(u, 6 - k * 2, h, Built), g.air(u, 5 - k * 2, h, Built); }
    for (int k = 0; k < 6; ++k) for (int u = 14; u <= 16; ++u) for (int d = 0; d < 2; ++d) for (int h = M; h < T - k; ++h) g.stone(u, 6 - k * 2 - d, h, t.wall);
    for (int k = 0; k < 6; ++k) for (int u = -16; u <= -14; ++u) { for (int h = M - k; h <= M + 4; ++h) g.air(u, -6 + k * 2, h, Built), g.air(u, -5 + k * 2, h, Built); }
    for (int k = 0; k < 6; ++k) for (int u = -16; u <= -14; ++u) for (int d = 0; d < 2; ++d) for (int h = B; h < M - k; ++h) g.stone(u, -6 + k * 2 + d, h, t.wall);
    // The well's floor: a dais under the daylight, its keeper, what it keeps.
    for (int a = -4; a <= 4; ++a) for (int b = -4; b <= 4; ++b) if (round(a, b, 4)) g.stone(a, b, B, round(a, b, 3) ? t.pillar : t.trim);
    g.feature(Boss, 0, 0, B + 1); g.feature(Chest, 0, -8, B, 2);
    for (int sa : {-1, 1}) for (int sb : {-1, 1}) g.brazier(sa * 8, sb * 8, B, t, 2);
    g.feature(Foe, 14, 14, T, 0); g.feature(Foe, -14, 0, T, 1); g.feature(Foe, 0, -14, T, 0);
    g.feature(Foe, -14, 14, M, 0); g.feature(Foe, 14, -14, M, 2); g.feature(Foe, 0, 14, M, 1); g.feature(Chest, -15, -15, M, 0);
    g.feature(Foe, 15, 12, B, 2); g.feature(Foe, -15, -12, B, 1); g.feature(Foe, 14, -4, B, 0); g.feature(Chest, 15, -15, B, 1);
    g.skin(t);
}

// ---- T: the old mine ----------------------------------------------------------------------------------
inline void mine(Grid &g, const Theme &t) {
    const int F = -12;
    const Rgb post = rgb(104, 76, 48), beam = rgb(126, 94, 60), rail = rgb(70, 72, 80), tie = rgb(92, 66, 44);
    // The head frame over the adit.
    const int top = g.g(0, 48);
    for (int sa : {-3, 3}) for (int b : {46, 50}) for (int k = 1; k <= 8; ++k) g.put(sa, b, g.g(sa, b) + k, post);
    for (int a = -4; a <= 4; ++a) for (int b = 45; b <= 51; ++b) g.put(a, b, top + 9, (a + b) & 1 ? beam : post);
    g.put(0, 48, top + 8, rail); g.put(0, 48, top + 7, rail);
    g.brazier(-5, 44, g.g(-5, 44) + 1, t, 2);
    const int run = g.descent(0, 44, 0, -1, F, 1, Cave);
    // A drift: three wide, four high, a timber set every fifth block, rails down its middle.
    auto drift = [&](int u0, int v0, int u1, int v1, bool track) {
        const bool alongV = u0 == u1;
        const int n = alongV ? mag(v1 - v0) : mag(u1 - u0), step = (alongV ? v1 - v0 : u1 - u0) < 0 ? -1 : 1;
        for (int i = 0; i <= n; ++i) {
            const int cu = alongV ? u0 : u0 + i * step, cv = alongV ? v0 + i * step : v0;
            for (int s = -1; s <= 1; ++s) for (int h = F; h <= F + 3; ++h) g.air(alongV ? cu + s : cu, alongV ? cv : cv + s, h, Cave);
            if (i % 5 == 2) {
                for (int s : {-1, 1}) for (int h = F; h <= F + 2; ++h) g.put(alongV ? cu + s : cu, alongV ? cv : cv + s, h, post);
                for (int s = -1; s <= 1; ++s) g.put(alongV ? cu + s : cu, alongV ? cv : cv + s, F + 3, beam);
                if (i % 15 == 7) g.put(cu, cv, F + 2, t.glow, Glow);
            }
            if (track) g.put(cu, cv, F - 1, i % 2 ? rail : tie, Paving);
        }
    };
    drift(0, 44 - run, 0, -30, true);
    drift(0, 12, -34, 12, false); drift(0, -8, 36, -8, true); drift(-34, 12, -34, -20, false); drift(36, -8, 36, 22, false); drift(0, -30, -20, -30, false);
    // Seams of ore in the drift walls, and what the miners left.
    for (int i = 0; i < 40; ++i) {
        const unsigned q = g.hash(i, 3, 0x61);
        const int u = int(q % 80u) - 40, v = int((q >> 8) % 80u) - 40, h = F + int((q >> 16) % 3u);
        if (g.type(u, v, h) == Air || g.type(u, v, h) != Keep) continue;
        const bool bare = g.type(u + 1, v, h) == Air || g.type(u - 1, v, h) == Air || g.type(u, v + 1, h) == Air || g.type(u, v - 1, h) == Air;
        if (bare) g.put(u, v, h, (q >> 20) % 3u ? t.accent : rgb(214, 176, 60), (q >> 22) % 4u == 0 ? Glow : Stone);
    }
    // The hoist chamber: a pit with a timber frame and a platform on its rope.
    g.blob(36, 28, F, 9, 8, 9, Cave, 7);
    for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) for (int h = F - 7; h < F; ++h) g.air(36 + a, 28 + b, h, Cave);
    for (int sa : {-3, 3}) for (int sb : {-3, 3}) for (int h = F; h <= F + 6; ++h) g.put(36 + sa, 28 + sb, h, post);
    for (int a = -3; a <= 3; ++a) { g.put(36 + a, 25, F + 6, beam); g.put(36 + a, 31, F + 6, beam); g.put(33, 28 + a, F + 6, beam); g.put(39, 28 + a, F + 6, beam); }
    for (int h = F - 3; h <= F + 5; ++h) g.put(36, 28, h, rgb(150, 130, 90));
    for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) g.put(36 + a, 28 + b, F - 4, beam);
    g.feature(Chest, 37, 29, F - 3, 1);
    g.brazier(30, 24, F, t);
    // The store, and the vein the mine was dug for.
    g.blob(-34, -26, F, 8, 8, 6, Cave, 8);
    g.feature(Chest, -38, -28, F, 0); g.brazier(-30, -30, F, t);
    g.blob(-28, -36, F, 14, 11, 10, Cave, 9);
    g.passage(-20, -30, F, -24, -33, F, 1, 4, Cave);
    for (int i = 0; i < 14; ++i) {
        const unsigned q = g.hash(i, 9, 0x62);
        const int u = -28 + int(q % 23u) - 11, v = -36 + int((q >> 8) % 17u) - 8;
        if (g.type(u, v, F) == Air && g.type(u, v, F + 1) == Air && !round(u + 28, v + 37, 3) && !round(u + 36, v + 40, 1)) g.crystal(u, v, F, 2 + int((q >> 16) % 5u), (q >> 20) & 1u ? t.accent : t.glow);
    }
    g.feature(Boss, -28, -37, F); g.feature(Chest, -36, -40, F, 2);
    g.feature(Foe, 0, 20, F, 0); g.feature(Foe, -16, 12, F, 0); g.feature(Foe, -34, 0, F, 1); g.feature(Foe, 18, -8, F, 0);
    g.feature(Foe, 36, 10, F, 2); g.feature(Foe, 0, -20, F, 1); g.feature(Foe, 30, 31, F, 1); g.feature(Foe, -32, -24, F, 2);
    g.skin(t);
    g.grow(t, 70);
}

// ---- O: the ember foundry -----------------------------------------------------------------------------
inline void foundry(Grid &g, const Theme &t) {
    const int F = -12, C = F + 9;
    const Rgb lava = t.glow, iron = rgb(62, 64, 72), soot = shade(t.wallDark, -24);
    // Three stacks over the hall, the middle one still smoking red, and slag about them.
    for (int i = -1; i <= 1; ++i) {
        const int cu = i * 12, cv = -22 - mag(i) * 2, base = g.g(cu, cv), tall = i == 0 ? 26 : 18;
        for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) {
            for (int k = C + 1; k <= base + tall; ++k) {
                const int r = k > base + tall - 3 ? 3 : k > base + 8 ? 2 : 3;
                if (round(a, b, r) && !round(a, b, r - 1)) g.stone(cu + a, cv + b, k, (k - base) % 6 == 0 ? t.trim : k > base + tall - 3 ? soot : t.wall);
                else if (round(a, b, r - 1)) g.air(cu + a, cv + b, k, Raw);
            }
        }
        if (i == 0) g.put(cu, cv, C + 1, lava, Glow);
    }
    for (int i = 0; i < 26; ++i) {
        const unsigned q = g.hash(i, 5, 0x71);
        const int u = int(q % 60u) - 30, v = -6 - int((q >> 8) % 36u);
        if (round(u, v + 22, 5) || round(u - 12, v + 24, 5) || round(u + 12, v + 24, 5)) continue;
        g.stone(u, v, g.g(u, v) + 1, (q >> 16) & 1u ? soot : rgb(96, 60, 48), Rock);
        if ((q >> 20) % 5u == 0) g.put(u, v, g.g(u, v) + 2, shade(lava, -40), Glow);
    }
    portico(g, t, 0, 46, 6);
    const int run = g.descent(0, 43, 0, -1, F, 2);
    g.passage(0, 43 - run, F, 0, 9, F, 2, 6);
    // The forge hall: channels of molten metal in the floor under iron grates, anvils, the great furnace.
    g.carve(-20, -34, F, 20, 8, C, Built);
    doorFrame(g, t, -2, 2, 9, F, 6);
    for (int v = -30; v <= 4; ++v) for (int sa : {-1, 1}) {
        g.put(sa * 8, v, F - 1, lava, Glow); g.put(sa * 9, v, F - 1, shade(lava, -18), Glow);
        if (((v % 5) + 5) % 5 == 0) { g.put(sa * 8, v, F - 1, iron); g.put(sa * 9, v, F - 1, iron); }
    }
    for (int u = -9; u <= 9; ++u) if (mag(u) >= 2 || true) { g.put(u, -30, F - 1, mag(u) % 4 == 3 ? iron : lava, mag(u) % 4 == 3 ? Stone : Glow); }
    for (int sa : {-1, 1}) for (int v : {-22, -12, -2}) {
        g.put(sa * 4, v, F, iron); g.put(sa * 4, v, F + 1, shade(iron, 26)); g.put(sa * 4 + sa, v, F + 1, shade(iron, 26));
        g.pillar(sa * 14, v + 5, F, C, 1, t.pillar);
        g.put(sa * 20 + sa, v, F + 4, lava, Glow);
    }
    // The furnace in the end wall: a mouth of fire between two buttresses, the stack over it.
    for (int a = -5; a <= 5; ++a) for (int b = -34; b <= -31; ++b) for (int h = F; h <= C; ++h) {
        const bool mouth = mag(a) <= 2 && h <= F + 4 - (mag(a) == 2 ? 1 : 0) && b >= -33;
        if (mouth) g.put(a, b, h, b == -33 ? lava : shade(lava, 20), Glow); else g.stone(a, b, h, mag(a) >= 4 ? t.trim : t.wall);
    }
    // A crucible hung on its chain, brimming.
    for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) if (round(a, b, 2)) {
        g.put(a, -14 + b, F + 4, iron); if (!round(a, b, 1)) g.put(a, -14 + b, F + 5, iron); else g.put(a, -14 + b, F + 5, lava, Glow);
    }
    for (int h = F + 6; h <= C; ++h) g.put(0, -14, h, iron);
    g.carve(8, -44, F, 18, -37, F + 5, Built); g.passage(13, -37, F, 13, -34, F, 1, 4);
    g.feature(Chest, 16, -42, F, 2); g.brazier(10, -42, F, t);
    g.feature(Boss, 0, -24, F); g.feature(Foe, -11, -10, F, 0); g.feature(Foe, 11, -20, F, 0); g.feature(Foe, -11, -26, F, 1);
    g.feature(Foe, 4, 2, F, 1); g.feature(Foe, 17, -1, F, 2); g.feature(Foe, -4, -8, F, 2); g.feature(Chest, -18, -32, F, 0);
    g.skin(t);
}

// ---- K: the stepped tomb ------------------------------------------------------------------------------
inline void steppedTomb(Grid &g, const Theme &t) {
    const int S = 4, Tiers = 5, Top = S * Tiers, F = -7;      // each tier steps in as far as it rises, so the stair climbs a block a stride
    g.terrace(-26, -26, 26, 30, 0, t.wallDark, 2);
    for (int u = -26; u <= 26; ++u) for (int v = -26; v <= 30; ++v) g.put(u, v, 0, g.grain(((u + v) & 1) ? t.floorA : t.floorB, u, v, 0, 3), Paving);
    for (int i = 0; i < Tiers; ++i) {
        const int half = 24 - i * S;
        for (int u = -half; u <= half; ++u) for (int v = -half; v <= half; ++v) for (int h = 1 + i * S; h <= (i + 1) * S; ++h) {
            const bool face = mag(u) == half || mag(v) == half;
            g.stone(u, v, h, face && h == (i + 1) * S ? t.trim : face && ((u + v + h) % 7 == 0) ? t.wallDark : t.wall);
        }
    }
    // The stair up the front to the house on the top, a fire in it seen for miles.
    for (int h = 1; h <= Top; ++h) for (int u = -3; u <= 3; ++u) {
        const int v = 24 - (h - 1);
        for (int k = h; k <= h + 5; ++k) for (int d = 0; d <= 2; ++d) if (v + d <= 26) g.air(u, v + d, k, Raw);
        g.stone(u, v, h - 1 < 1 ? 1 : h, mag(u) == 3 ? t.trim : t.floorA); g.stone(u, v + 1, h, mag(u) == 3 ? t.trim : t.floorA);
        if (mag(u) == 3) g.stone(u, v, h + 1, t.trim);
    }
    for (int sa : {-4, 4}) for (int sb : {-4, 4}) g.pillar(sa, sb, Top + 1, Top + 6, 0, t.pillar);
    for (int a = -5; a <= 5; ++a) for (int b = -5; b <= 5; ++b) { g.stone(a, b, Top + 7, t.trim); if (mag(a) <= 3 && mag(b) <= 3) g.stone(a, b, Top + 8, t.accent); if (mag(a) <= 1 && mag(b) <= 1) g.stone(a, b, Top + 9, t.accent); }
    g.brazier(0, 0, Top + 1, t, 2); g.feature(Chest, 0, -3, Top + 1, 0); g.feature(Foe, 2, 2, Top + 1, 1); g.feature(Foe, -2, 3, Top + 1, 1);
    // The way in at the foot of the stair, down to the chamber under the middle.
    g.carve(-8, 8, 1, -5, 26, 5, Built);
    doorFrame(g, t, -8, -5, 24, 1, 5);
    for (int k = 0; k <= 8; ++k) for (int u = -8; u <= -5; ++u) for (int h = 1 - k; h <= 6 - k; ++h) g.air(u, 8 - k, h, Built);
    g.carve(-8, -9, F, 8, 0, F + 6, Fine);
    g.carve(-8, -1, F, -5, 0, F + 5, Built);
    for (int sa : {-1, 1}) for (int sb : {-7, -2}) g.pillar(sa * 5, sb, F, F + 6, 0, t.pillar);
    for (int a = -2; a <= 2; ++a) for (int b = -6; b <= -4; ++b) { g.stone(a, b, F, t.trim); if (mag(a) <= 1) g.stone(a, b, F + 1, b == -5 ? t.accent : t.pillar); }
    g.brazier(-7, -8, F, t); g.brazier(7, -8, F, t); g.brazier(7, -1, F, t);
    g.feature(Boss, 0, -2, F); g.feature(Chest, 0, -8, F, 2);
    // A treasury either side, through a low door.
    for (int sa : {-1, 1}) {
        g.carve(sa > 0 ? 12 : -18, -8, F, sa > 0 ? 18 : -12, -2, F + 4, Built);
        g.passage(sa * 9, -5, F, sa * 12, -5, F, 0, 3);
        for (int i = 0; i < 5; ++i) g.put(sa * (13 + i), -8, F, i % 2 ? rgb(220, 180, 60) : t.accent);
        g.put(sa * 18, -5, F + 2, t.glow, Glow);
        g.feature(sa > 0 ? Chest : Foe, sa * 16, -4, F, sa > 0 ? 1 : 2);
        g.feature(Foe, sa * 14, -6, F, 0);
    }
    g.feature(Foe, -6, 16, 1, 0); g.feature(Foe, 10, 28, 1, 0); g.feature(Foe, -12, 28, 1, 2);
    for (int sa : {-1, 1}) { g.pillar(sa * 8, 28, 1, 7, 0, t.pillar); g.brazier(sa * 8, 28, 8, t, 0); }
    g.skin(t);
}

// ---- L: the sinkhole ----------------------------------------------------------------------------------
inline void sinkhole(Grid &g, const Theme &t) {
    const int F = -24, Rim = 19, Walk = 4;
    const Rgb water = rgb(50, 140, 170);
    const float pitch = 16.f;               // the ledge's fall in one turn of the wall
    for (int u = -Rim - 1; u <= Rim + 1; ++u) for (int v = -Rim - 1; v <= Rim + 1; ++v) {
        const float r = std::sqrt(float(u * u + v * v));
        const float wobble = float(int(g.hash(u / 3, v / 3, 0x81) % 5u)) * .4f;
        if (r > float(Rim) + wobble - 1.f) continue;
        const int top = g.g(u, v);
        float turn = std::atan2(float(v), float(u)) / 6.2831853f; if (turn < 0.f) turn += 1.f;
        for (int h = F; h <= top + 4; ++h) {
            bool ledge = false;
            if (r >= float(Rim - Walk)) for (int k = 0; k < 2 && !ledge; ++k) {
                const float walk = -1.f - (turn + float(k)) * pitch;
                ledge = float(h) <= walk && float(h) >= walk - 2.f && walk > float(F);
            }
            if (ledge) { if (h > top) continue; g.stone(u, v, h, t.rock, Rock); }
            else g.air(u, v, h, Cave);
        }
    }
    // Where the ledge leaves the rim, a few steps cut down to it from the grass.
    for (int i = 0; i < 7; ++i) for (int s = -1; s <= 1; ++s) { const int u = Rim + 5 - i, v = 1 + s; for (int h = (std::min)(g.g(u, v), -i / 2) ; h <= g.g(u, v) + 3; ++h) if (h > -1 - i / 2) g.air(u, v, h, Cave); }
    // The floor: a pool with an island, the hollows under the wall.
    for (int a = -10; a <= 10; ++a) for (int b = -10; b <= 10; ++b) if (round(a, b, 9) && !round(a, b, 3)) { g.put(a, b, F - 1, water, Water); g.stone(a, b, F - 2, shade(t.rock, -18), Rock); }
    g.crystal(0, 0, F, 5, t.glow);
    g.blob(-24, 0, F, 9, 8, 7, Cave, 2); g.blob(4, -25, F, 10, 8, 7, Cave, 3);
    g.feature(Boss, 4, -24, F); g.feature(Chest, 8, -29, F, 2); g.crystal(-2, -28, F, 3, t.accent);
    g.feature(Chest, -28, 2, F, 1); g.feature(Foe, -22, -2, F, 0); g.feature(Foe, -12, 6, F, 1); g.feature(Foe, 12, 4, F, 0);
    g.feature(Foe, 10, -12, F, 2); g.feature(Foe, -6, -14, F, 1);
    // A hollow off the ledge half way down, something bright in it.
    {
        const float turn = .62f, walk = -1.f - turn * pitch;
        const int h = int(std::floor(walk)) + 1, cu = int(std::cos(turn * 6.2831853f) * 25.f), cv = int(std::sin(turn * 6.2831853f) * 25.f);
        g.blob(cu, cv, h, 7, 6, 5, Cave, 4);
        g.feature(Chest, cu, cv, h, 0); g.crystal(cu - 2, cv - 2, h, 3, t.accent); g.feature(Foe, cu + 2, cv + 1, h, 2);
    }
    g.skin(t);
    g.grow(t, 60);
    // Vines down the wall under the rim.
    for (int i = 0; i < 40; ++i) {
        const float a = float(i) * .157f;
        const int u = int(std::cos(a) * float(Rim - 1)), v = int(std::sin(a) * float(Rim - 1));
        if (t.flora != Frosty && t.flora != Ashen && g.type(u, v, -3) == Air && g.hash(i, 4, 0x82) % 2u) g.feature(Plant, u, v, -2 - int(g.hash(i, 5, 0x82) % 4u), Vine);
    }
}
} // namespace wildshape
