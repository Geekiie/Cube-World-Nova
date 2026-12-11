// The grand capital's masonry (GrandCitadel.inl, GrandLandmarks.inl): the player, 2026-12-07, "The capital
// grand city needs to be like a kingdom ... That castle is wimpy as shit and it's super small. I wanted
// a whole ass grand kingdom. Like absolutely massive." Included by CityQuarters.inl inside namespace
// city_quarters, after SettlementWorks.inl (everything is drawn with its Yard), and by the offline
// viewer (.nova-work/kingdom-preview), which draws the same source into a voxel box.
//
// Every shape is a pure function of its yard's frame (a across, b toward the front, k over the town's
// floor) and the yard's hash, so the zones a precinct straddles agree. No rand() draw.

namespace grand {
// The player, 2026-12-07: "This kingdom looks too medieval as well. It's all very dark colors and gray."
// Wollay's own grand cities are cream and white under bright roofs, with banners and flowers; every
// set piece of the capital takes its masonry and its trim from these.
const Rgb Cream(252, 238, 202), CreamDark(232, 210, 166), Chalk(252, 248, 236), Peach(244, 200, 160), Brick(216, 88, 62),
    Azure(62, 118, 216), Teal(46, 160, 148), Sun(242, 196, 70), Rose(228, 98, 124), Leaf(92, 172, 76);
// The town's grey stone and flags, as the grand capital cuts them: every set piece below reads these
// in place of the quarter's own.
const Rgb Stone(234, 224, 200), StoneDark(208, 194, 164), Flag(238, 228, 204), FlagDark(216, 202, 172);
// A second roof colour that sets off the city's own.
inline Rgb partner(Rgb c) { return c[2] > c[0] && c[2] > c[1] ? Brick : c[0] > c[1] && int(c[0]) > int(c[2]) + 60 ? Azure : c[1] >= c[0] ? Sun : Azure; }
inline Rgb tint(Rgb c, int d) {
    return Rgb((std::min)(255, (std::max)(0, int(c[0]) + d)), (std::min)(255, (std::max)(0, int(c[1]) + d)),
               (std::min)(255, (std::max)(0, int(c[2]) + d)));
}
inline Rgb blend(Rgb a, Rgb b, int share, int of) {
    return Rgb((int(a[0]) * (of - share) + int(b[0]) * share) / of, (int(a[1]) * (of - share) + int(b[1]) * share) / of,
               (int(a[2]) * (of - share) + int(b[2]) * share) / of);
}
// Dressed stone: every fourth course a touch darker, a seeded mottle, the odd weathered block. A big
// wall in one flat colour reads as a slab; this reads as masonry from near and far.
inline Rgb ashlar(const Yard &y, int a, int b, int k, Rgb base) {
    const unsigned h = y.c.hash(a * 7 + k * 13, b * 5 - k * 3, 0x71);
    int d = int(h % 7u) - 3;
    if (((k % 4) + 4) % 4 == 0) d -= 8;
    if ((h >> 8) % 23u == 0) d -= 11;
    return tint(base, d);
}
inline void stone(const Yard &y, int a, int b, int k, Rgb base) { y.put(a, b, k, ashlar(y, a, b, k, base)); }
// A solid block of masonry.
inline void mass(const Yard &y, int a0, int b0, int k0, int a1, int b1, int k1, Rgb base) {
    for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) for (int k = k0; k <= k1; ++k) stone(y, a, b, k, base);
}
// Four masonry walls `thick` deep round a0..a1 x b0..b1, nothing inside.
inline void shell(const Yard &y, int a0, int b0, int a1, int b1, int k0, int k1, int thick, Rgb base) {
    for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) {
        if (a - a0 >= thick && a1 - a >= thick && b - b0 >= thick && b1 - b >= thick) continue;
        for (int k = k0; k <= k1; ++k) stone(y, a, b, k, base);
    }
}
// A battlement on the edge of a0..a1 x b0..b1: a parapet two high from k and a merlon on every other pair.
inline void battlement(const Yard &y, int a0, int b0, int a1, int b1, int k, Rgb base) {
    for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) {
        if (a != a0 && a != a1 && b != b0 && b != b1) continue;
        stone(y, a, b, k, base); stone(y, a, b, k + 1, base);
        const int along = (a == a0 || a == a1) ? b - b0 : a - a0;
        if ((along & 3) < 2) stone(y, a, b, k + 2, base);
    }
}
// A lit window of the house: glass with a warm cast, so the great walls are not blind.
inline void pane(const Yard &y, int a, int b, int k0, int k1, Rgb glass) { for (int k = k0; k <= k1; ++k) y.put(a, b, k, glass); }

// A cone roof over a round tower: radius r at k, to a point, banded, with a gold finial and a pennant.
inline void cone(const Yard &y, int a, int b, int r, int k, Rgb roof, bool pennant = true) {
    const int H = 2 * r + 2;
    for (int i = 0; i <= H; ++i) {
        const int rr = (r * (H - i) + H / 2) / H;
        plate(y, a, b, rr, k + i, i % 4 == 3 ? tint(roof, -22) : (i == 0 ? tint(roof, -34) : roof));
    }
    y.put(a, b, k + H + 1, Gold); y.put(a, b, k + H + 2, Gold);
    if (!pennant) return;
    for (int i = 3; i <= 7; ++i) y.put(a, b, k + H + i, DarkWood);
    for (int i = 1; i <= 3; ++i) { y.put(a + i, b, k + H + 7, roof); if (i < 3) y.put(a + i, b, k + H + 6, roof); }
}
// A round tower from k0 (solid to kSolid, the floor of its lowest room) to its fighting deck at kTop:
// floors every seven, loops on four sides, a corbelled crown with merlons, and a cone over it (or, with
// no roof, the open deck).
inline void roundTower(const Yard &y, int ta, int tb, int r, int k0, int kSolid, int kTop, Rgb base, Rgb roof, bool roofed = true, bool whiteCrown = false) {
    const Rgb crown = whiteCrown ? Chalk : base;
    for (int da = -r - 1; da <= r + 1; ++da) for (int db = -r - 1; db <= r + 1; ++db) {
        const bool in = inRound(da, db, r), wide = inRound(da, db, r + 1);
        if (!wide) continue;
        const bool rim = in && (!inRound(da + 1, db, r) || !inRound(da - 1, db, r) || !inRound(da, db + 1, r) || !inRound(da, db - 1, r));
        const bool lip = !in || rim;   // the crown stands a block proud of the shaft
        const int a = ta + da, b = tb + db;
        if (in) for (int k = k0; k <= kTop; ++k) {
            if (rim || k <= kSolid) stone(y, a, b, k, base);
            else if ((kTop - k) % 7 == 0) y.put(a, b, k, k == kTop ? StoneDark : Plank);
            else y.air(a, b, k);
        }
        if (lip) {
            const bool outer = !inRound(da + 1, db, r + 1) || !inRound(da - 1, db, r + 1) || !inRound(da, db + 1, r + 1) || !inRound(da, db - 1, r + 1);
            for (int k = kTop - 2; k <= kTop; ++k) if (!in) stone(y, a, b, k, k == kTop - 2 ? tint(crown, -26) : crown);
            if (outer) {
                stone(y, a, b, kTop + 1, crown);
                if (((da + db) & 1) == 0 && !roofed) stone(y, a, b, kTop + 2, crown);
            }
        }
    }
    // Loops: a dark slit in each storey on the four axes; the top room's are lit.
    for (int k = kTop - 4; k > kSolid + 1; k -= 7) for (int s = 0; s < 4; ++s) {
        const int da = s == 0 ? r : s == 1 ? -r : 0, db = s == 2 ? r : s == 3 ? -r : 0;
        const Rgb lit = k == kTop - 4 ? Rgb(232, 190, 96) : Night;
        y.put(ta + da, tb + db, k, lit); y.put(ta + da, tb + db, k + 1, lit);
    }
    if (roofed) cone(y, ta, tb, r + 1, kTop + 1, roof);
}
// A straight flight: n treads from (a,b) stepping (da,db), each one higher, `wide` across to the right
// of the climb, solid beneath to kFoot, four clear over every tread.
inline void flight(const Yard &y, int a, int b, int da, int db, int n, int k, int wide, int kFoot, Rgb tread, Rgb under) {
    for (int i = 0; i < n; ++i) for (int w = 0; w < wide; ++w) {
        const int pa = a + da * i - db * w, pb = b + db * i + da * w;
        for (int kk = kFoot; kk < k + i; ++kk) y.put(pa, pb, kk, under);
        y.put(pa, pb, k + i, tread);
        for (int kk = k + i + 1; kk <= k + i + 4; ++kk) y.air(pa, pb, kk);
    }
}
// A broadleaf: trunk and a rounded crown.
inline void tree(const Yard &y, int a, int b, int k, int height, unsigned seed) {
    const int r = 2 + int(seed % 2u);
    for (int i = 0; i < height; ++i) y.put(a, b, k + i, Bark, BlockTree);
    const int top = k + height;
    for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db) for (int dk = -1; dk <= r; ++dk) {
        const int d = da * da + db * db + dk * dk * 2;
        if (d > r * r + 1) continue;
        if (d >= r * r && (y.c.hash(a + da, b + db, dk + 9) & 1u)) continue;
        const int n = int(y.c.hash(a + da * 3, b + db * 3, dk) % 5u) * 5;
        y.put(a + da, b + db, top + dk, Rgb(52 + n, 112 + n, 44 + n / 2), BlockLeaves);
    }
}
// A tall slim cypress for the formal walks.
inline void cypress(const Yard &y, int a, int b, int k, int height) {
    y.put(a, b, k, Bark, BlockTree);
    for (int i = 1; i <= height; ++i) {
        const int n = int(y.c.hash(a, b, i) % 4u) * 4;
        const Rgb leaf(34 + n, 88 + n, 44 + n);
        y.put(a, b, k + i, leaf, BlockLeaves);
        if (i > 1 && i < height - 1) { y.put(a + 1, b, k + i, leaf, BlockLeaves); y.put(a - 1, b, k + i, leaf, BlockLeaves); y.put(a, b + 1, k + i, leaf, BlockLeaves); y.put(a, b - 1, k + i, leaf, BlockLeaves); }
    }
}
// A lamp on an iron post, `post` blocks tall.
inline void lampPost(const Yard &y, int a, int b, int k, int post = 3) {
    y.put(a, b, k, StoneDark);
    for (int i = 1; i < post; ++i) y.put(a, b, k + i, Iron);
    y.lantern(a, b, k + post, .11f);
}
// A standard on a pole against the sky: the city's colour with a gold bar.
inline void standard(const Yard &y, int a, int b, int k, int pole, int da, int db, Rgb cloth, int fly = 5, int hoist = 4) {
    for (int i = 0; i < pole; ++i) y.put(a, b, k + i, i == pole - 1 ? Gold : DarkWood);
    for (int i = 1; i <= fly; ++i) for (int j = 0; j < hoist; ++j)
        y.put(a + da * i, b + db * i, k + pole - 2 - j, (j == hoist / 2 && i > 1 && i < fly) ? Gold : cloth);
}
// A hanging banner on a wall face: the cloth, a gold head and a swallow tail.
inline void banner(const Yard &y, int a, int b, int kTop, int length, Rgb cloth) {
    y.put(a, b, kTop, Gold);
    for (int i = 1; i <= length; ++i) y.put(a, b, kTop - i, i == length / 2 ? Gold : cloth);
}
// A plain building: masonry or plaster walls, glazed windows every third block, a plank floor, a
// pitched roof with its ridge along its longer side, and a door `doorSide` (0 -a, 1 +a, 2 -b, 3 +b).
inline void lodge(const Yard &y, int a0, int b0, int a1, int b1, int k, int height, Rgb wall, Rgb trim, Rgb roof, int doorSide, bool upper = false) {
    for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) {
        const bool edge = a == a0 || a == a1 || b == b0 || b == b1;
        const bool post = (a == a0 || a == a1) && (b == b0 || b == b1);
        y.put(a, b, k, edge ? StoneDark : Plank);
        for (int kk = k + 1; kk <= k + height; ++kk) {
            if (!edge) { y.air(a, b, kk); continue; }
            const int along = (a == a0 || a == a1) ? b - b0 : a - a0;
            const int storey = (kk - k - 1) % 5;
            const bool window = !post && along % 3 == 2 && (storey == 1 || storey == 2) && (upper || kk - k <= 5);
            if (post) y.put(a, b, kk, trim);
            else if (window) y.put(a, b, kk, Glass);
            else stone(y, a, b, kk, wall);
        }
        if (upper && !edge) y.put(a, b, k + 5, Plank);
    }
    const bool alongB = (b1 - b0) > (a1 - a0);
    gable(y, a0, b0, a1, b1, k + height + 1, roof, tint(roof, -24), wall, alongB);
    const int ma = (a0 + a1) / 2, mb = (b0 + b1) / 2;
    for (int w = 0; w <= 1; ++w) for (int kk = k + 1; kk <= k + 3; ++kk) {
        if (doorSide == 0) y.air(a0, mb + w, kk); else if (doorSide == 1) y.air(a1, mb + w, kk);
        else if (doorSide == 2) y.air(ma + w, b0, kk); else y.air(ma + w, b1, kk);
    }
}
} // namespace grand
