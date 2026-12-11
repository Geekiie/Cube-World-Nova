// Patch 731: the grand capital's wonders (include/cube/GrandWonders.h lists them and OrganicTown.h finds
// each its ground). The player, 2026-12-09: "Add at least 30 new unique kinds of structures to add to the grand
// cities, think like the grand pillars and colloseum and shit like that. Make sure they all vary wildly in
// size." / "a city this big needs to have A LOT to do. It doesn't feel that alive."
//
// Included by CapitalCastle.inl after GrandLandmarks.inl, and by the offline viewer. As every set piece
// of the capital, each is a pure function of its yard's frame (a across, b toward its front, k over the
// floor) and the yard's hash, drawn in the capital's cream stone under bright roofs. Each keeps people of
// its own. The yard is cleared and flagged before its builder runs.

namespace grand {
constexpr int Lit = 13;   // a block that gives light of its own
const Rgb FireDeep(214, 84, 30), FireGlow(250, 170, 50), FireTip(255, 226, 130), Rune(120, 220, 250), RuneDeep(60, 130, 210),
    Copper(196, 124, 76), Patina(92, 170, 150), Bronze(150, 112, 62), Vermilion(214, 60, 44), Indigo(58, 62, 126),
    Violet(170, 110, 220), SandStone(240, 216, 164), Terracotta(206, 112, 74), Saffron(232, 148, 44), Rope(190, 170, 120),
    Rock(170, 152, 126), Gravel2(206, 196, 170), RedBrick(190, 96, 70), Coal(52, 50, 58), Recess(74, 76, 112);

// A game hook: tame stock that keeps to the yard rectangle a0..a1 x b0..b1 (CapitalCastle.inl; the viewer marks it).
void penned(const Yard &y, int race, int a, int b, int a0, int b0, int a1, int b1);

inline unsigned rnd(const Yard &y, int a, int b, int salt) { return y.c.hash(a, b, salt); }
inline void fire(const Yard &y, int a, int b, int k, float glow = .16f) {
    y.put(a, b, k, FireDeep, Lit); y.put(a, b, k + 1, FireGlow, Lit); y.put(a, b, k + 2, FireTip, Lit);
    y.lantern(a, b, k + 3, glow);
}
// The rim of the disc r at height k.
inline void rim(const Yard &y, int a, int b, int r, int k, Rgb col, int type = BlockBuilding) {
    for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db) {
        if (!inRound(da, db, r)) continue;
        if (inRound(da + 1, db, r) && inRound(da - 1, db, r) && inRound(da, db + 1, r) && inRound(da, db - 1, r)) continue;
        y.put(a + da, b + db, k, col, type);
    }
}
// The disc r less the disc `inner`.
inline void band(const Yard &y, int a, int b, int r, int inner, int k, Rgb col, int type = BlockBuilding) {
    for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db)
        if (inRound(da, db, r) && !inRound(da, db, inner)) y.put(a + da, b + db, k, col, type);
}
// A dome's shell over the disc r from height k: `col`, with `rib` on eight meridians and every fourth course.
inline void dome(const Yard &y, int a, int b, int r, int k, Rgb col, Rgb rib, int type = BlockBuilding, int squash = 100) {
    for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db) for (int dk = 0; dk <= r; ++dk) {
        const int s = da * da + db * db + dk * dk;
        if (s > r * r + r || s <= (r - 1) * (r - 1) + (r - 1)) continue;
        const bool meridian = da == 0 || db == 0 || magnitude(da) == magnitude(db);
        y.put(a + da, b + db, k + dk * squash / 100, meridian || dk % 4 == 3 ? rib : col, type);
    }
}
// A ball, solid or (shell) hollow.
template <class Colour> inline void ball(const Yard &y, int a, int b, int k, int r, int type, bool shell, Colour colour) {
    for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db) for (int dk = -r; dk <= r; ++dk) {
        const int s = da * da + db * db + dk * dk;
        if (s > r * r + r || (shell && s <= (r - 2) * (r - 2))) continue;
        y.put(a + da, b + db, k + dk, colour(da, db, dk), type);
    }
}
// A straight run of blocks from one cell to another.
inline void line(const Yard &y, int a0, int b0, int k0, int a1, int b1, int k1, Rgb col, int type = BlockBuilding) {
    const int n = (std::max)((std::max)(magnitude(a1 - a0), magnitude(b1 - b0)), (std::max)(magnitude(k1 - k0), 1));
    for (int i = 0; i <= n; ++i)
        y.put(a0 + (a1 - a0) * i / n, b0 + (b1 - b0) * i / n, k0 + (k1 - k0) * i / n, col, type);
}
// A winding stair between the radii rIn and rOut about (a, b), a tread a block up, from k0 to k1; it ends
// at the angle it returns.
inline float spiral(const Yard &y, int a, int b, float rIn, float rOut, int k0, int k1, Rgb tread, float start = 1.5708f) {
    const float step = 1.5f / ((rIn + rOut) * .5f);
    const int R = int(rOut) + 1;
    for (int k = k0; k <= k1; ++k) {
        const float at = start + float(k - k0) * step;
        for (int da = -R; da <= R; ++da) for (int db = -R; db <= R; ++db) {
            const float d = std::sqrt(float(da * da + db * db));
            if (d < rIn - .3f || d > rOut + .3f) continue;
            float diff = std::atan2(float(db), float(da)) - at;
            diff -= 6.2831853f * std::floor(diff / 6.2831853f);
            if (diff > step * 1.7f) continue;
            y.put(a + da, b + db, k, tread);
            for (int up = 1; up <= 4; ++up) y.air(a + da, b + db, k + up);
        }
    }
    return start + float(k1 - k0) * step;
}
// A floor over the disc r that leaves the head of a winding stair open (the sector before the angle `at`).
inline void landing(const Yard &y, int a, int b, int r, int k, Rgb col, float rIn, float rOut, float at) {
    for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db) {
        if (!inRound(da, db, r)) continue;
        const float d = std::sqrt(float(da * da + db * db));
        if (d >= rIn - .3f && d <= rOut + .3f) {
            float diff = std::atan2(float(db), float(da)) - at;
            diff -= 6.2831853f * std::floor(diff / 6.2831853f);
            if (diff > 6.2831853f - 1.5f || diff < .5f) continue;
        }
        y.put(a + da, b + db, k, col);
    }
}
inline void column(const Yard &y, int a, int b, int k0, int k1, Rgb shaft, Rgb head) {
    for (int k = k0; k < k1; ++k) y.put(a, b, k, shaft);
    y.put(a, b, k1, head);
}
// A training dummy: a post, its arms and a straw head.
inline void dummy(const Yard &y, int a, int b) {
    for (int k = 1; k <= 3; ++k) y.put(a, b, k, DarkWood);
    y.put(a - 1, b, 3, DarkWood); y.put(a + 1, b, 3, DarkWood); y.put(a, b, 4, Hay);
}
// A market counter's goods: a row of bright heaps.
inline Rgb ware(const Yard &y, int a, int b) {
    static const Rgb wares[] = {Sun, Brick, Rose, Leaf, Azure, Teal, Violet, Saffron, Chalk, Terracotta};
    return wares[rnd(y, a, b, 0x77) % 10u];
}
inline void turfDisc(const Yard &y, int r) {
    for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b) if (inRound(a, b, r)) y.put(a, b, 0, y.grass(a, b), BlockGrass);
}

// ---- the great works ------------------------------------------------------------------------------------

// The Hall of Heroes: a colonnaded hall on a stepped platform, its pediment to the street, a sun of gold in
// it; within, the kingdom's heroes in bronze down both walls and its founder in gold at the far end.
inline void hallOfHeroes(const Yard &y, Rgb accent) {
    for (int i = 0; i < 3; ++i) mass(y, -15 + i, -27 + i, 1 + i, 15 - i, 27 - i, 1 + i, i == 2 ? Cream : CreamDark);
    for (int b = -24; b <= 24; b += 4) for (int s : {-1, 1}) column(y, s * 12, b, 4, 16, Chalk, CreamDark);
    for (int a = -8; a <= 8; a += 4) for (int s : {-1, 1}) column(y, a, s * 24, 4, 16, Chalk, CreamDark);
    for (int a = -13; a <= 13; ++a) for (int b = -25; b <= 25; ++b) {
        const bool ring = magnitude(a) >= 11 || magnitude(b) >= 23;
        if (ring) { stone(y, a, b, 17, Cream); y.put(a, b, 18, ((a + b) & 3) == 0 ? Sun : Chalk); }
        else y.put(a, b, 18, CreamDark);
    }
    shell(y, -8, -20, 8, 20, 4, 17, 1, Cream);
    for (int b = -16; b <= 16; b += 4) for (int s : {-1, 1}) pane(y, s * 8, b, 8, 13, Glass);
    for (int a = -2; a <= 2; ++a) for (int k = 4; k <= 11; ++k) y.air(a, 20, k);
    gable(y, -13, -25, 13, 25, 19, accent, tint(accent, -26), Cream, true);
    for (int da = -3; da <= 3; ++da) for (int dk = -3; dk <= 3; ++dk)
        if (da * da + dk * dk <= 10) { y.put(da, 25, 25 + dk, Gold); y.put(da, -25, 25 + dk, Gold); }
    for (int b = -19; b <= 19; ++b) for (int a = -1; a <= 1; ++a) y.put(a, b, 3, a ? tint(Cloth, -30) : Cloth);
    for (int b = -15; b <= 15; b += 6) { statue(y, -5, b, 4, Bronze); statue(y, 5, b, 4, (b / 6) & 1 ? Bronze : Patina); }
    mass(y, -2, -18, 4, 2, -15, 5, Chalk);
    statue(y, 0, -17, 6, Gold);
    fire(y, -5, -18, 4); fire(y, 5, -18, 4);
    chandelier(y, 0, -8, 18); chandelier(y, 0, 8, 18);
    for (int s : {-1, 1}) { standard(y, s * 14, 26, 2, 14, s, 0, accent); banner(y, s * 4, 25, 16, 8, accent); }
    y.person(RaceHumanMale, 4, 22, 4, "Hall Warden", true);
    y.person(RaceElfFemale, -4, -10, 4, "Chronicler");
    y.person(RaceDwarfMale, 4, 2, 4, "Old Soldier");
    y.person(RaceHumanFemale, -3, 10, 4, "Hero's Daughter");
}

// The Sun Pyramid: seven tiers of sandstone banded in terracotta, a stair up its face, and on its crown
// a pillared house over the fire that is never let die.
inline void sunPyramid(const Yard &y, Rgb accent) {
    (void)accent;
    for (int i = 0; i < 7; ++i) {
        const int h = 24 - 3 * i;
        for (int a = -h; a <= h; ++a) for (int b = -h; b <= h; ++b) for (int k = 1 + 3 * i; k <= 3 + 3 * i; ++k) {
            const bool edge = magnitude(a) == h || magnitude(b) == h;
            if (!edge && k < 3 + 3 * i && magnitude(a) < h - 3 && magnitude(b) < h - 3) continue;   // the next tier covers it
            if (edge && k == 3 + 3 * i) y.put(a, b, k, ((a + b) & 1) ? Terracotta : tint(Terracotta, -18));
            else stone(y, a, b, k, SandStone);
        }
    }
    for (int b = 24; b >= 4; --b) {
        const int k = 25 - b;
        for (int a = -3; a <= 3; ++a) { y.put(a, b, k, Chalk); for (int up = 1; up <= 6; ++up) y.air(a, b, k + up); }
        for (int s : {-4, 4}) { y.put(s, b, k + 1, Teal); if (b % 4 == 0) y.put(s, b, k + 2, Gold); }
    }
    for (int s : {-1, 1}) for (int t : {-1, 1}) {
        column(y, s * 4, t * 4, 22, 27, Chalk, Gold);
        fire(y, s * 23, t * 23, 4); fire(y, s * 14, t * 14, 13);
    }
    for (int a = -5; a <= 5; ++a) for (int b = -5; b <= 5; ++b)
        y.put(a, b, 28, magnitude(a) == 5 || magnitude(b) == 5 ? Sun : Terracotta);
    mass(y, -3, -3, 29, 3, 3, 29, SandStone);
    for (int da = -4; da <= 4; ++da) for (int dk = -4; dk <= 4; ++dk) {
        const int s = da * da + dk * dk;
        if (s <= 10) y.put(da, 0, 35 + dk, Sun, Lit);
        else if (s <= 20 && (da == 0 || dk == 0 || magnitude(da) == magnitude(dk))) y.put(da, 0, 35 + dk, Gold);
    }
    y.put(0, 0, 30, Gold);
    rim(y, 0, 0, 1, 22, Coal);
    fire(y, 0, 0, 22, .3f);
    y.person(RaceEmberkinMale, 3, 2, 22, "Sun Keeper", true);
    y.person(RaceEmberkinFemale, -3, 3, 22, "Flame Tender");
    y.person(RaceHumanFemale, 6, 25, 1, "Pilgrim");
    y.person(RaceLizardmanMale, -7, 25, 1, "Offering Seller");
}

// The Grand Bazaar: a striped cloth roof on stone piers over six rows of counters, three roof lanterns
// along its ridge, rugs down the aisle, and every seller calling.
inline void grandBazaar(const Yard &y, Rgb accent) {
    const Rgb second = partner(accent);
    for (int a = -24; a <= 24; a += 6) for (int b : {-16, -5, 5, 16}) {
        column(y, a, b, 1, 8, CreamDark, Cream);
        if (magnitude(b) == 16 && (a / 6) % 2 == 0) y.lantern(a, b > 0 ? b - 1 : b + 1, 6, .1f);
    }
    for (int a = -25; a <= 25; ++a) for (int b = -17; b <= 17; ++b) {
        const int h = 9 + (17 - magnitude(b)) * 7 / 17;
        const bool stripe = ((a + 27) / 3) & 1;
        y.put(a, b, h, stripe ? accent : Chalk);
        if (magnitude(b) == 17 || magnitude(a) == 25) y.put(a, b, 8, ((a + b) & 1) ? second : Chalk);   // the valance
    }
    for (int a : {-16, 0, 16}) {
        for (int s : {-1, 1}) for (int t : {-1, 1}) for (int k = 17; k <= 19; ++k) y.put(a + s * 3, t * 3, k, Chalk);
        dome(y, a, 0, 4, 20, a ? Teal : Sun, Chalk);
        y.put(a, 0, 25, Gold); y.put(a, 0, 26, Gold);
        chandelier(y, a, 0, 16);
    }
    // The aisle's rugs.
    for (int a = -22; a <= 22; ++a) for (int b = -2; b <= 2; ++b) {
        const int run = (a + 24) / 8;
        static const Rgb rugs[] = {Rose, Indigo, Teal, Saffron, Brick, Violet};
        const Rgb rug = rugs[run % 6];
        if ((a + 24) % 8 == 7) continue;
        y.put(a, b, 0, magnitude(b) == 2 || (a + 24) % 8 == 0 || (a + 24) % 8 == 6 ? Gold : ((a + b) & 1) ? rug : tint(rug, -24), BlockRoad);
    }
    // Counters and their goods, and what is stacked behind them.
    for (int row : {-12, -8, 8, 12}) for (int a = -22; a <= 19; a += 6) {
        if (magnitude(a + 1) < 3) continue;
        for (int i = 0; i <= 3; ++i) { y.put(a + i, row, 1, Plank); y.put(a + i, row, 2, ware(y, a + i, row)); }
        const int behind = row + (magnitude(row) == 12 ? (row > 0 ? 2 : -2) : (row > 0 ? -2 : 2));
        if (rnd(y, a, row, 3) % 3u == 0) y.object(StaticObjectCrate, a + 1, behind, 1, 1.6f, 1.6f, 1.6f);
        else if (rnd(y, a, row, 3) % 3u == 1) y.object(StaticObjectBarrel, a + 2, behind, 1, 1.4f, 1.4f, 1.6f);
        else { y.put(a + 1, behind, 1, Cut); y.put(a + 1, behind, 2, ware(y, a, behind)); }
    }
    for (int s : {-1, 1}) for (int a = -18; a <= 18; a += 12) banner(y, a, s * 17, 7, 5, second);
    static const char *names[] = {"Spice Merchant", "Silk Trader", "Fruit Seller", "Carpet Dealer", "Lamp Seller", "Bazaar Porter", "Bead Stringer", "Tea Pourer"};
    static const int races[] = {RaceLizardmanMale, RaceElfFemale, RaceHumanFemale, RaceOrcMale, RaceGoblinMale, RaceDwarfMale, RaceFrogmanFemale, RaceHumanMale};
    for (int i = 0; i < 8; ++i) y.person(races[i], -20 + i * 6 - (i > 3 ? 3 : 0), (i & 1) ? 10 : -10, 1, names[i], i < 6);
}

// The Hanging Gardens: four terraces of arcaded stone, each a garden with its trees and hedges and the
// green hanging down its walls; a spring on the highest falls from terrace to terrace to a basin on the street.
inline void hangingGardens(const Yard &y, Rgb accent) {
    for (int i = 0; i < 4; ++i) {
        const int ha = 23 - 5 * i, hb = 18 - 4 * i, k0 = 1 + 6 * i, k1 = 6 + 6 * i;
        for (int a = -ha; a <= ha; ++a) for (int b = -1 - hb; b <= -1 + hb; ++b) {
            const bool edge = magnitude(a) == ha || magnitude(b + 1) == hb;
            const bool covered = i < 3 && magnitude(a) < ha - 5 && magnitude(b + 1) < hb - 4;
            for (int k = k0; k <= k1; ++k) {
                if (!edge && (k < k1 || covered)) { if (k == k1 || edge) continue; if (magnitude(a) < ha - 1 && magnitude(b + 1) < hb - 1) continue; }
                const int along = magnitude(a) == ha ? b + 40 : a + 40;
                if (edge && k > k0 && k < k1 - 1 && along % 4 >= 1 && along % 4 <= 2) y.put(a, b, k, Recess);
                else if (edge && k == k1) y.put(a, b, k, Chalk);
                else stone(y, a, b, k, Cream);
            }
            if (covered) continue;
            // The terrace: lawn, with a hedge at its lip and green hanging from it.
            y.put(a, b, k1, y.grass(a, b), BlockGrass);
            if (edge) {
                y.put(a, b, k1 + 1, tint(Hedge, int(rnd(y, a, b, i) % 5u) * 4 - 8), BlockLeaves);
                const int hang = int(rnd(y, a, b, 0x51 + i) % 9u) - 4;
                for (int d = 0; d < hang; ++d) y.put(a, b, k1 - d, tint(Leaf, -int(rnd(y, a, b, d) % 4u) * 8), BlockLeaves);
            } else if (rnd(y, a, b, 0x52) % 9u == 0) y.flowers(a, b, k1 + 1);
        }
        for (int s : {-1, 1}) for (int t : {-1, 1}) {
            if (i < 3) tree(y, s * (ha - 2), -1 + t * (hb - 2), k1 + 1, 4 + int(rnd(y, s, t, i) % 3u), rnd(y, s, t, 0x53 + i));
            if (i < 3 && ha > 14) cypress(y, s * (ha - 3), -1, k1 + 1, 6);
        }
        // The water: a rill across the terrace and its fall down the face.
        if (i < 3) for (int a = -1; a <= 1; ++a) {
            for (int b = -1 + hb - 4; b <= -1 + hb; ++b) { y.put(a, b, k1, Water, BlockWater); y.air(a, b, k1 + 1); }
            for (int k = k0; k <= k1; ++k) y.put(a, hb, k, Water, BlockWater);
        }
    }
    // The stairs: cut into the first terrace from the street, then a flight on each terrace's side walk.
    for (int s = 0; s < 6; ++s) for (int a = 20; a <= 21; ++a) { y.put(a, 17 - s, 1 + s, Chalk); for (int up = 2 + s; up <= 9; ++up) y.air(a, 17 - s, up); }
    flight(y, 19, 8, 0, -1, 6, 7, 2, 7, Chalk, Cream);
    flight(y, 14, 0, 0, -1, 6, 13, 2, 13, Chalk, Cream);
    flight(y, 9, 3, 0, -1, 6, 19, 2, 19, Chalk, Cream);
    // The crown: a pillared rotunda over the spring.
    for (int s : {-1, 1}) for (int t : {-1, 1}) column(y, s * 4, -1 + t * 4, 25, 30, Chalk, Gold);
    band(y, 0, -1, 6, 4, 31, Chalk);
    dome(y, 0, -1, 6, 32, accent, Chalk);
    y.put(0, -1, 39, Gold);
    for (int a = -2; a <= 2; ++a) for (int b = -3; b <= 5; ++b) if (magnitude(a) <= 1 || (b >= -2 && b <= 0)) y.put(a, b, 24, Water, BlockWater);
    y.put(0, -1, 25, Rune, Lit); y.lantern(0, -1, 27, .14f);
    // The basin on the street.
    for (int a = -5; a <= 5; ++a) for (int b = 18; b <= 20; ++b) {
        const bool edge = magnitude(a) == 5 || b == 20;
        if (edge) y.put(a, b, 1, Chalk); else y.put(a, b, 1, Water, BlockWater);
        y.put(a, b, 0, Teal);
    }
    for (int s : {-1, 1}) { lampPost(y, s * 7, 20, 1, 4); lampPost(y, s * 16, -1, 13, 3); }
    y.person(RaceBarkinFemale, 16, 5, 13, "Royal Gardener");
    y.person(RaceElfMale, -5, -4, 25, "Court Botanist", true);
    y.person(RaceHumanFemale, -9, 20, 1, "Garden Visitor");
    y.person(RaceFrogmanMale, -20, 10, 7, "Lily Tender");
}

// The Legion Keep: a curtain wall with a round tower at each corner and a twin-towered gate, and within it
// the barracks, the mess, the armoury and the drill yard with its dummies and butts.
inline void legionKeep(const Yard &y, Rgb accent) {
    shell(y, -23, -19, 23, 19, 1, 9, 2, Stone);
    battlement(y, -23, -19, 23, 19, 10, Stone);
    for (int a = -21; a <= 21; ++a) for (int b = -17; b <= 17; ++b) if (magnitude(a) == 21 || magnitude(b) == 17) y.put(a, b, 9, Plank);   // the wall walk
    for (int s : {-1, 1}) for (int t : {-1, 1}) roundTower(y, s * 21, t * 17, 3, 1, 1, 16, Stone, accent);
    for (int s : {-1, 1}) {
        mass(y, s * 4 + (s > 0 ? 0 : -2), 16, 1, s * 4 + (s > 0 ? 2 : 0), 20, 14, Stone);
        battlement(y, s * 4 + (s > 0 ? 0 : -2), 16, s * 4 + (s > 0 ? 2 : 0), 20, 15, Chalk);
        banner(y, s * 5, 20, 13, 7, accent);
        standard(y, s * 5, 18, 17, 9, s, 0, accent, 4, 3);
    }
    for (int a = -2; a <= 2; ++a) for (int b = 17; b <= 20; ++b) {
        for (int k = 1; k <= 6; ++k) y.air(a, b, k);
        if (b >= 18 && b <= 19) for (int k = 7; k <= 12; ++k) stone(y, a, b, k, Stone);
        y.put(a, b, 0, FlagDark, BlockRoad);
    }
    for (int a = -2; a <= 2; a += 2) y.put(a, 19, 6, Iron);
    lodge(y, -19, -16, -2, -9, 0, 6, Cream, StoneDark, accent, 3, true);
    lodge(y, 3, -16, 19, -9, 0, 6, Cream, StoneDark, accent, 3, true);
    lodge(y, -19, -3, -12, 6, 0, 5, Peach, StoneDark, tint(accent, -20), 1);
    for (int a = -8; a <= 18; ++a) for (int b = -5; b <= 13; ++b) y.put(a, b, 0, ((a + b) & 1) ? Sand : tint(Sand, -10), BlockGround);
    for (int a : {-4, 0, 4, 8}) dummy(y, a, 2);
    for (int b : {-2, 4, 10}) for (int db = -1; db <= 1; ++db) for (int dk = 1; dk <= 3; ++dk)
        y.put(17, b + db, dk, db == 0 && dk == 2 ? Cloth : (db == 0 || dk == 2) ? Chalk : Hay);
    for (int a = -6; a <= 0; ++a) { y.put(a, -6, 1, a % 3 ? Steel : DarkWood); y.put(a, -6, 2, a % 3 ? Steel : DarkWood); y.put(a, -6, 3, DarkWood); }
    for (int s : {-1, 1}) { lampPost(y, s * 9, 14, 1, 4); fire(y, s * 14, -6, 1, .12f); }
    courtSpawn(y, Guard, RaceHumanMale, 4, 8, 1, "Legion Commander", true);
    courtSpawn(y, Guard, RaceOrcMale, -2, 4, 1, "Drill Sergeant", false);
    courtSpawn(y, Guard, RaceHumanFemale, -4, 20, 1, "Legionary", true);
    courtSpawn(y, Guard, RaceDwarfMale, 4, 20, 1, "Legionary", true);
    courtSpawn(y, Guard, RaceElfMale, 2, 0, 1, "Legion Recruit", false);
    courtSpawn(y, Guard, RaceLizardmanFemale, 10, 0, 1, "Legion Recruit", false);
    y.person(RaceDwarfFemale, -10, 0, 1, "Quartermaster");
}

// The Grand Theatre: a pillared porch under a pediment, the house under a dome of the city's colour, the
// fly tower behind; within, the stage and its red curtains, the benches and the two galleries.
inline void grandTheatre(const Yard &y, Rgb accent) {
    const Rgb curtain(176, 36, 50), seat(150, 44, 56);
    shell(y, -18, -22, 18, 16, 1, 16, 1, Cream);
    for (int a = -18; a <= 18; ++a) for (int b = -22; b <= 16; ++b) {
        const bool edge = magnitude(a) == 18 || b == -22 || b == 16;
        if (edge) { y.put(a, b, 8, Peach); y.put(a, b, 16, Rose); y.put(a, b, 18, ((a + b) & 1) ? Chalk : Cream); }
        y.put(a, b, 17, CreamDark);
        if (magnitude(a) == 18 && (b + 40) % 5 == 0 && b > -20 && b < 14) { pane(y, a, b, 3, 6, Glass); pane(y, a, b, 10, 13, Glass); }
    }
    for (int a : {-9, -5, -2, 2, 5, 9}) column(y, a, 21, 1, 13, Chalk, Gold);
    mass(y, -10, 17, 13, 10, 22, 13, Cream);
    gable(y, -10, 17, 10, 22, 14, accent, tint(accent, -26), Cream, true);
    for (int a = -1; a <= 1; ++a) for (int k = 1; k <= 6; ++k) y.air(a, 16, k);
    for (int s : {-1, 1}) for (int a = 5; a <= 6; ++a) for (int k = 1; k <= 4; ++k) y.air(s * a, 16, k);
    dome(y, 0, 2, 12, 18, accent, Gold);
    y.put(0, 2, 31, Gold); y.put(0, 2, 32, Gold); y.put(0, 2, 33, Sun, Lit);
    shell(y, -12, -22, 12, -10, 17, 26, 1, Cream);
    pyramid(y, -13, -23, 13, -9, 27, accent, Gold);
    // The stage and its curtains.
    mass(y, -12, -20, 1, 12, -10, 2, Plank);
    for (int a = -12; a <= 12; ++a) for (int k = 3; k <= 14; ++k) y.put(a, -21, k, (a + 40) % 3 ? curtain : tint(curtain, -24));
    for (int s : {-1, 1}) {
        for (int k = 1; k <= 14; ++k) { y.put(s * 13, -9, k, Gold); y.put(s * 12, -9, k, k > 2 ? curtain : Plank); y.put(s * 11, -9, k > 8 ? k : 14, curtain); }
        for (int b = -8; b <= 14; ++b) for (int a = 14; a <= 17; ++a) { y.put(s * a, b, 8, Plank); if (a == 14) y.put(s * a, b, 9, (b & 1) ? Gold : seat); }
    }
    for (int a = -13; a <= 13; ++a) { y.put(a, -9, 15, curtain); y.put(a, -9, 14, (a & 1) ? Gold : curtain); }
    for (int b = -5; b <= 10; b += 3) for (int a = 2; a <= 12; ++a) for (int s : {-1, 1}) y.put(s * a, b, 1, a % 4 == 1 ? DarkWood : seat);
    chandelier(y, 0, 2, 17); chandelier(y, 0, -14, 16);
    for (int s : {-1, 1}) { lampPost(y, s * 12, 23, 1, 4); banner(y, s * 14, 17, 14, 8, accent); }
    y.person(RaceElfFemale, 0, -14, 3, "Prima Donna", true);
    y.person(RaceGoblinMale, -8, -17, 3, "Stage Master");
    y.person(RaceHumanMale, 3, 19, 1, "Usher", true);
    y.person(RaceHumanFemale, -6, 3, 1, "Theatregoer");
    y.person(RaceDwarfMale, 7, 6, 1, "Theatregoer");
    y.person(RacePlumekinMale, 6, -13, 3, "Tenor");
}

// The Great Foundry: a brick hall under two green copper roofs, three stacks with fire at their heads, the
// crucible and its run of bright metal within, and a yard of coal, ore and ingots under a crane.
inline void greatFoundry(const Yard &y, Rgb accent) {
    (void)accent;
    shell(y, -20, -16, 8, 10, 1, 13, 1, RedBrick);
    for (int s : {-1, 1}) for (int t : {-1, 1}) for (int k = 1; k <= 13; ++k) y.put(s > 0 ? 8 : -20, t > 0 ? 10 : -16, k, Cream);
    for (int a = -20; a <= 8; ++a) for (int b = -16; b <= 10; ++b)
        if (a == -20 || a == 8 || b == -16 || b == 10) { y.put(a, b, 7, Cream); y.put(a, b, 13, Cream); }
    gable(y, -20, -16, 8, -3, 14, Patina, tint(Patina, -28), RedBrick, false);
    gable(y, -20, -3, 8, 10, 14, Patina, tint(Patina, -28), RedBrick, false);
    for (int a = -9; a <= -3; ++a) for (int k = 1; k <= 8; ++k) if (!(k == 8 && (a == -9 || a == -3))) y.air(a, 10, k);
    for (int a = -17; a <= 5; a += 4) if (a < -10 || a > -2) pane(y, a, 10, 4, 6, Rgb(250, 190, 90));
    // The crucible, the run and the moulds.
    drum(y, -6, -9, 3, 1, 4, Coal);
    plate(y, -6, -9, 2, 4, FireGlow, Lit); y.put(-6, -9, 5, FireTip, Lit);
    for (int b = -5; b <= 3; ++b) y.put(-6, b, 0, b & 1 ? FireGlow : FireDeep, Lit);
    for (int a = -9; a <= -3; a += 3) { y.put(a, 4, 1, Coal); y.put(a, 4, 0, FireDeep, Lit); }
    y.lantern(-6, -9, 8, .3f); y.lantern(-6, 2, 3, .14f);
    y.object(StaticObjectAnvil, 2, -4, 1, 1.4f, 1.f, 1.f); y.object(StaticObjectAnvil, 2, 2, 1, 1.4f, 1.f, 1.f);
    y.object(StaticObjectFurnace, -16, 0, 1, 2.f, 2.f, 2.4f, 1, 0); y.object(StaticObjectFurnace, -16, 6, 1, 2.f, 2.f, 2.4f, 1, 0);
    for (int a : {-17, -10, -3}) {
        for (int k = 1; k <= 42; ++k) {
            const int r = k <= 28 ? 2 : 1;
            for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db) {
                if (magnitude(da) != r && magnitude(db) != r && k < 42) { if (k > 14) y.air(a + da, -13 + db, k); continue; }
                y.put(a + da, -13 + db, k, k % 7 == 0 ? Cream : tint(RedBrick, int(rnd(y, a + da, db, k) % 5u) * 3 - 6));
            }
        }
        for (int da = -2; da <= 2; ++da) for (int db = -2; db <= 2; ++db) if (magnitude(da) == 2 || magnitude(db) == 2) y.put(a + da, -13 + db, 43, Coal);
        y.put(a, -13, 43, FireGlow, Lit); y.put(a, -13, 44, FireTip, Lit);
        y.lantern(a, -13, 46, .22f);
    }
    // The yard.
    for (int a = 10; a <= 21; ++a) for (int b = -16; b <= 10; ++b) {
        if (a == 21 || b == -16 || b == 10) { if (!(b == 10 && a >= 14 && a <= 17)) { y.put(a, b, 1, RedBrick); y.put(a, b, 2, Cream); } }
        else y.put(a, b, 0, ((a + b) & 1) ? Gravel2 : tint(Gravel2, -14), BlockRoad);
    }
    ball(y, 18, -12, 0, 3, BlockBuilding, false, [&](int da, int db, int dk) { return tint(Coal, int(rnd(y, da, db, dk) % 5u) * 3); });
    ball(y, 12, -12, 0, 2, BlockBuilding, false, [&](int da, int db, int dk) { return tint(Copper, int(rnd(y, da, db, dk) % 5u) * 4 - 30); });
    for (int i = 0; i < 4; ++i) for (int k = 1; k <= 2 - i / 2; ++k) { y.put(18 + (i & 1), 3 + i / 2 * 2, k, i & 1 ? Steel : Gold); y.put(18 + (i & 1), 4 + i / 2 * 2, k, i & 1 ? Gold : Steel); }
    for (int k = 1; k <= 18; ++k) y.put(15, -6, k, DarkWood);
    line(y, 15, -6, 18, 15, 3, 18, DarkWood); line(y, 15, -6, 14, 15, -2, 18, DarkWood);
    for (int k = 9; k <= 17; ++k) y.put(15, 3, k, Iron);
    y.put(15, 3, 8, Steel); mass(y, 14, 2, 6, 15, 3, 7, Cut);
    for (int a = 11; a <= 13; ++a) for (int b = 5; b <= 7; ++b) { const bool edge = a != 12 || b != 6; if (edge) y.put(a, b, 1, Chalk); else y.put(a, b, 1, Water, BlockWater); }
    y.person(RaceDwarfMale, -1, 12, 1, "Foundry Master", true);
    y.person(RaceOrcMale, -2, -6, 1, "Smelter");
    y.person(RaceEmberkinFemale, -11, 2, 1, "Smelter");
    y.person(RaceHumanMale, 13, 0, 1, "Ore Carter");
    y.person(RaceDwarfFemale, 3, 5, 1, "Bellfounder");
}

// The Elder Tree: a tree older than the city, its trunk eleven blocks through and a room in its foot; a
// stair winds up it to a walk among the boughs, and lanterns hang under a crown sixty blocks up.
inline void elderTree(const Yard &y, Rgb accent) {
    (void)accent;
    const bool blossom = (y.s.seed >> 5) & 1u;
    auto bark = [&](int a, int b, int k) { return tint(Bark, int(rnd(y, a * 3 + (k >> 2), b * 3, 0x62) % 7u) * 4 - 12); };
    auto leaf = [&](int a, int b, int k) {
        const unsigned h = rnd(y, a + k * 5, b - k * 3, 0x6c);
        if (blossom && h % 6u == 0) return Rgb(244, 166 + int(h >> 8) % 30, 196);
        if (!blossom && h % 23u == 0) return Rgb(214, 196, 80);
        const int n = int(h % 6u) * 5;
        return Rgb(46 + n, 118 + n, 44 + n / 2);
    };
    turfDisc(y, 19);
    for (int a = -19; a <= 19; ++a) for (int b = -19; b <= 19; ++b) if (inRound(a, b, 19) && !inRound(a, b, 9) && rnd(y, a, b, 0x66) % 15u == 0) y.flowers(a, b, 1);
    for (int i = 0; i < 8; ++i) {
        const float t = float(i) * .7853982f + .3f, ca = std::cos(t), sa = std::sin(t);
        const int reach = 10 + int(rnd(y, i, 0, 0x72) % 4u);
        for (int d = 5; d <= reach; ++d) for (int w = 0; w <= 1; ++w) {
            const int a = int(std::lround(ca * d - sa * w)), b = int(std::lround(sa * d + ca * w));
            if (i == 2 && d < 9) continue;   // the door's side
            for (int k = 1; k <= (std::max)(1, 3 - (d - 5) / 2); ++k) y.put(a, b, k, bark(a, b, k), BlockTree);
        }
    }
    for (int k = 1; k <= 42; ++k) {
        const int r = k < 4 ? 7 - (k - 1) / 2 : k < 34 ? 5 : 4;
        for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b) if (inRound(a, b, r)) y.put(a, b, k, bark(a, b, k), BlockTree);
    }
    for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) if (inRound(a, b, 3)) for (int k = 1; k <= 5; ++k) y.air(a, b, k);
    for (int a = -1; a <= 1; ++a) for (int b = 3; b <= 8; ++b) for (int k = 1; k <= 4; ++k) y.air(a, b, k);
    y.lantern(0, 0, 5, .12f);
    y.object(StaticObjectTable, -1, -1, 1, 2.f, 2.f, 1.f); y.object(StaticObjectStool, 1, -1, 1, 1.f, 1.f, 1.f);
    const float head = spiral(y, 0, 0, 6.f, 7.6f, 1, 18, Plank, 2.4f);
    (void)head;
    band(y, 0, 0, 10, 5, 19, Plank);
    for (int a = -10; a <= 10; ++a) for (int b = -10; b <= 10; ++b)
        if (inRound(a, b, 10) && !inRound(a, b, 9) && ((a + b) & 1) == 0) y.put(a, b, 20, DarkWood);
    for (int a = -8; a <= 8; ++a) for (int b = -8; b <= 8; ++b) {   // the stair's head comes up through the walk
        const float d = std::sqrt(float(a * a + b * b));
        if (d < 5.7f || d > 7.9f) continue;
        float diff = std::atan2(float(b), float(a)) - head;
        diff -= 6.2831853f * std::floor(diff / 6.2831853f);
        if (diff > 6.2831853f - 1.3f) y.air(a, b, 19);
    }
    for (int i = 0; i < 8; ++i) {
        const float t = float(i) * .7853982f + .4f, ca = std::cos(t), sa = std::sin(t);
        const int rise = 40 + int(rnd(y, i, 1, 0x72) % 5u), out = 12 + int(rnd(y, i, 2, 0x72) % 3u);
        for (int w = 0; w <= 1; ++w) line(y, int(ca * 4), int(sa * 4), 30 + w, int(ca * out), int(sa * out), rise + w, Bark, BlockTree);
        ball(y, int(ca * out), int(sa * out), rise + 3, 6, BlockLeaves, true, leaf);
        y.lantern(int(ca * 9), int(sa * 9), 30, .1f);
        const int va = int(ca * (out - 2)), vb = int(sa * (out - 2));
        for (int d = 0; d < 3 + int(rnd(y, i, 3, 0x72) % 6u); ++d) y.put(va, vb, rise - 4 - d, leaf(va, vb, d), BlockLeaves);
    }
    ball(y, 0, 0, 49, 11, BlockLeaves, true, leaf);
    ball(y, 0, 0, 56, 7, BlockLeaves, true, leaf);
    for (int s : {-1, 1}) { y.object(StaticObjectBench, s * 12, 10, 1, 3.f, 1.f, 1.f, 0, 1); y.lantern(s * 9, 0, 22, .1f); y.lantern(0, s * 9, 22, .1f); }
    y.person(RaceBarkinFemale, 3, 10, 1, "Tree Warden", true);
    y.person(RaceElfMale, 8, 2, 20, "Elder Druid");
    y.person(RaceHumanFemale, -12, 8, 1, "Wanderer");
    y.person(RaceBarkinMale, -1, 0, 1, "Root Hermit", true);
}

// Titan's Gate: an arch of triumph over the street's side, thirty blocks high: a great bay and two lesser,
// a storey of gold-set stone over them, bronze heroes and a fire on its head.
inline void titansGate(const Yard &y, Rgb accent) {
    for (int s : {-1, 1}) mass(y, s > 0 ? 8 : -19, -6, 1, s > 0 ? 19 : -8, 6, 22, Cream);
    for (int k = 15; k <= 22; ++k) {
        const int open = int(std::sqrt(float((std::max)(0, 49 - (k - 15) * (k - 15)))) + .5f);
        for (int a = -7; a <= 7; ++a) if (magnitude(a) > open) for (int b = -6; b <= 6; ++b) stone(y, a, b, k, magnitude(a) == open + 1 ? Chalk : Cream);
    }
    mass(y, -19, -6, 23, 19, 6, 28, Cream);
    for (int a = -20; a <= 20; ++a) for (int b = -7; b <= 7; ++b) { y.put(a, b, 29, CreamDark); if (magnitude(a) == 20 || magnitude(b) == 7) y.put(a, b, 23, Chalk); }
    for (int s : {-1, 1}) {
        for (int a = 12; a <= 15; ++a) for (int b = -6; b <= 6; ++b) for (int k = 1; k <= 8; ++k)
            if (!(k == 8 && (a == 12 || a == 15))) y.air(s * a, b, k);
        for (int t : {-1, 1}) {
            for (int a : {8, 19}) column(y, s * a, t * 7, 1, 22, Chalk, Gold);
            banner(y, s * 10, t * 7, 21, 10, accent); banner(y, s * 17, t * 7, 21, 10, accent);
            for (int a = -18; a <= 18; a += 2) y.put(a, t * 6, 27, Gold);
            for (int a = -6; a <= 6; ++a) for (int k = 24; k <= 26; ++k) y.put(a, t * 7, k, magnitude(a) == 6 || k == 24 || k == 26 ? Gold : accent);
        }
        statue(y, s * 16, 0, 30, Bronze); statue(y, s * 9, 0, 30, Patina);
        standard(y, s * 19, 0, 30, 11, -s, 0, accent, 4, 3);
    }
    mass(y, -3, -2, 30, 3, 2, 31, Gold);
    fire(y, 0, 0, 32, .34f);
    y.person(RaceHumanMale, -10, 7, 1, "Gate Herald", true);
    courtSpawn(y, Guard, RaceHumanFemale, -5, 7, 1, "Honour Guard", true);
    courtSpawn(y, Guard, RaceOrcMale, 5, 7, 1, "Honour Guard", true);
}

// The Great Aviary: a round house of glass under a glass dome, with its trees, its pool and its perches,
// and the kingdom's bright birds loose in it.
inline void greatAviary(const Yard &y, Rgb accent) {
    turfDisc(y, 15);
    for (int a = -15; a <= 15; ++a) for (int b = -15; b <= 15; ++b) {
        const int s = a * a + b * b;
        if (s >= 90 && s <= 132) y.put(a, b, 0, ((a + b) & 1) ? Gravel2 : tint(Gravel2, -14), BlockRoad);
        else if (inRound(a, b, 14) && rnd(y, a, b, 0x66) % 7u == 0) y.flowers(a, b, 1);
    }
    for (int k = 1; k <= 11; ++k) rim(y, 0, 0, 16, k, k <= 2 ? Chalk : Glass);
    for (int a = -16; a <= 16; ++a) for (int b = -16; b <= 16; ++b) {
        if (!inRound(a, b, 16) || (inRound(a + 1, b, 16) && inRound(a - 1, b, 16) && inRound(a, b + 1, 16) && inRound(a, b - 1, 16))) continue;
        if (((a + b) & 3) == 0) for (int k = 3; k <= 11; ++k) y.put(a, b, k, White);
        y.put(a, b, 7, White); y.put(a, b, 11, accent);
    }
    dome(y, 0, 0, 16, 12, Glass, White);
    y.put(0, 0, 29, Gold); y.put(0, 0, 30, Gold);
    for (int a = -1; a <= 1; ++a) for (int b = 15; b <= 17; ++b) for (int k = 1; k <= 4; ++k) y.air(a, b, k);
    for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) if (inRound(a, b, 3)) y.put(-6 + a, -5 + b, 0, Water, BlockWater);
    static const int trees[5][2] = {{7, -6}, {-8, 6}, {8, 7}, {0, -11}, {-3, 2}};
    for (int i = 0; i < 5; ++i) tree(y, trees[i][0], trees[i][1], 1, 5 + i % 3, rnd(y, i, 0, 0x74));
    for (int i = 0; i < 4; ++i) {
        const int a = i & 1 ? 4 : -11, b = i & 2 ? 9 : -2;
        for (int k = 1; k <= 5; ++k) y.put(a, b, k, DarkWood);
        y.put(a - 1, b, 5, DarkWood); y.put(a + 1, b, 5, DarkWood); y.put(a, b - 1, 4, DarkWood);
    }
    y.lantern(0, 0, 26, .24f); y.lantern(-10, 0, 9, .12f); y.lantern(10, 0, 9, .12f);
    for (int i = 0; i < 4; ++i) penned(y, RaceParrot, i & 1 ? 5 : -4, i & 2 ? 4 : -8, -10, -10, 10, 10);
    penned(y, RacePeacock, 2, 8, -10, -10, 10, 10); penned(y, RacePeacock, -9, -1, -10, -10, 10, 10);
    penned(y, RaceOwl, 9, -3, -10, -10, 10, 10);
    y.person(RacePlumekinFemale, 3, 12, 1, "Aviary Keeper");
    y.person(RaceHumanMale, -8, 9, 1, "Bird Painter", true);
    y.person(RaceGoblinFemale, 6, 0, 1, "Feather Collector");
}

// The Orrery Hall: a round hall under a night-blue dome set with stars, and over the dome the heavens
// themselves in gold: three great rings about a burning sun, and the wandering stars on them.
inline void orreryHall(const Yard &y, Rgb accent) {
    (void)accent;
    drum(y, 0, 0, 13, 1, 11, Chalk);
    rim(y, 0, 0, 13, 6, Azure); rim(y, 0, 0, 13, 11, Azure);
    for (int i = 0; i < 8; ++i) {
        const float t = float(i) * .7853982f + .3926991f;
        const int a = int(std::lround(std::cos(t) * 14.2f)), b = int(std::lround(std::sin(t) * 14.2f));
        column(y, a, b, 1, 12, Chalk, Gold); y.put(a, b, 13, Rune, Lit);
        const int wa = int(std::lround(std::cos(t + .3926991f) * 13.f)), wb = int(std::lround(std::sin(t + .3926991f) * 13.f));
        if (i != 1) { pane(y, wa, wb, 3, 5, Rune); pane(y, wa, wb, 8, 10, Rune); }
    }
    for (int a = -1; a <= 1; ++a) for (int b = 12; b <= 14; ++b) for (int k = 1; k <= 5; ++k) y.air(a, b, k);
    for (int a = -13; a <= 13; ++a) for (int b = -13; b <= 13; ++b) for (int dk = 0; dk <= 13; ++dk) {
        const int s = a * a + b * b + dk * dk;
        if (s > 13 * 13 + 13 || s <= 12 * 12 + 12) continue;
        y.put(a, b, 12 + dk, rnd(y, a, b, dk) % 19u == 0 ? Gold : tint(Indigo, int(rnd(y, a, dk, b) % 3u) * 5));
    }
    for (int a = -12; a <= 12; ++a) for (int b = -12; b <= 12; ++b) {
        if (!inRound(a, b, 12)) continue;
        const int m = (std::max)(magnitude(a), magnitude(b)), n = (std::min)(magnitude(a), magnitude(b));
        y.put(a, b, 0, (n <= 1 && m <= 10) ? Sun : (magnitude(magnitude(a) - magnitude(b)) <= 1 && m <= 7) ? Azure : ((a + b) & 1) ? Chalk : tint(Indigo, 60), BlockRoad);
    }
    for (int k = 26; k <= 29; ++k) y.put(0, 0, k, k & 1 ? Gold : Chalk);
    constexpr int C = 39;
    for (int i = 0; i < 72; ++i) {
        const float t = float(i) * .0872665f, c = std::cos(t) * 9.4f, s = std::sin(t) * 9.4f;
        y.put(int(std::lround(c)), 0, C + int(std::lround(s)), Gold);
        y.put(0, int(std::lround(c)), C + int(std::lround(s)), Gold);
        y.put(int(std::lround(c)), int(std::lround(s)), C, Gold);
        y.put(int(std::lround(c * .72f)), int(std::lround(s)), C + int(std::lround(c * .7f)), Bronze);
    }
    ball(y, 0, 0, C, 2, Lit, false, [&](int, int, int dk) { return dk > 0 ? FireTip : FireGlow; });
    y.lantern(0, 0, C + 4, .34f);
    static const int stars[5][3] = {{9, 0, 0}, {0, -9, 0}, {-7, 6, 0}, {0, 6, 7}, {-6, 0, -7}};
    static const Rgb hues[5] = {Azure, Rose, Teal, Violet, Brick};
    for (int i = 0; i < 5; ++i) ball(y, stars[i][0], stars[i][1], C + stars[i][2], 1, Lit, false, [&](int, int, int) { return hues[i]; });
    y.put(0, 0, 1, Chalk); y.put(0, 0, 2, Gold); y.put(0, 0, 3, Rune, Lit);
    y.object(StaticObjectDesktop, -6, -6, 1, 3.f, 1.5f, 1.2f, 0, 1);
    y.object(StaticObjectShelf1, -10, 0, 1, 3.f, .8f, 2.4f, 1, 0); y.object(StaticObjectShelf1, 10, 0, 1, 3.f, .8f, 2.4f, -1, 0);
    y.lantern(0, 0, 9, .14f);
    y.person(RaceElfMale, 3, -2, 1, "Astronomer Royal", true);
    y.person(RacePlumekinFemale, -5, 5, 1, "Star Reader");
    y.person(RaceGoblinMale, 4, 15, 1, "Star Apprentice");
}

// The Sky Harbour: a mooring tower with a winding stair to its deck, and an airship riding at the mast,
// its gondola under a striped hull of gas, a gangway out to it.
inline void skyHarbour(const Yard &y, Rgb accent) {
    const Rgb second = partner(accent);
    mass(y, -9, -9, 1, 9, 9, 2, CreamDark);
    mass(y, -2, 10, 1, 2, 11, 1, CreamDark);
    drum(y, 0, 0, 6, 3, 44, Cream);
    for (int k = 3; k <= 44; ++k) { if (k % 10 == 3) rim(y, 0, 0, 6, k, Azure); else if (k % 10 == 4) rim(y, 0, 0, 6, k, Chalk); }
    for (int k = 12; k <= 40; k += 9) for (int s : {-1, 1}) { pane(y, s * 6, 0, k, k + 2, Glass); pane(y, 0, s * 6, k, k + 2, Glass); }
    for (int a = -1; a <= 1; ++a) for (int b = 5; b <= 9; ++b) for (int k = 3; k <= 7; ++k) y.air(a, b, k);
    for (int k = 3; k <= 60; ++k) y.put(0, 0, k, k > 45 ? DarkWood : Chalk);
    const float head = spiral(y, 0, 0, 1.6f, 4.6f, 3, 44, Plank);
    landing(y, 0, 0, 5, 45, Plank, 1.6f, 4.6f, head);
    band(y, 0, 0, 11, 5, 45, Plank);
    for (int i = 0; i < 8; ++i) {
        const float t = float(i) * .7853982f;
        line(y, int(std::cos(t) * 6.4f), int(std::sin(t) * 6.4f), 38, int(std::cos(t) * 10.f), int(std::sin(t) * 10.f), 44, DarkWood);
    }
    for (int a = -11; a <= 11; ++a) for (int b = -11; b <= 11; ++b) {
        if (!inRound(a, b, 11) || inRound(a, b, 10) || (a > 8 && magnitude(b) <= 1)) continue;
        y.put(a, b, 46, DarkWood); if (((a + b) & 1) == 0) y.put(a, b, 47, DarkWood);
    }
    plate(y, 0, 0, 2, 56, Plank); rim(y, 0, 0, 2, 57, DarkWood);
    standard(y, 0, 0, 58, 8, 1, 0, accent, 5, 3);
    y.lantern(0, 0, 54, .3f); y.lantern(-8, 0, 48, .12f); y.lantern(0, 8, 48, .12f); y.lantern(0, -8, 48, .12f);
    // The airship.
    constexpr int SA = 25;
    for (int da = -10; da <= 10; ++da) {
        const int w = int(3.4f * std::sqrt((std::max)(0.f, 1.f - float(da * da) / 110.f)) + .5f);
        for (int db = -w; db <= w; ++db) {
            if (magnitude(db) < w || w == 0) y.put(SA + da, db, 46, tint(Cut, -30));
            const bool side = magnitude(db) == w || magnitude(da) == 10;
            if (side) { y.put(SA + da, db, 47, Cut); y.put(SA + da, db, 48, DarkWood); } else y.put(SA + da, db, 47, Plank);
        }
    }
    for (int da = -13; da <= 13; ++da) for (int db = -6; db <= 6; ++db) for (int dk = -6; dk <= 6; ++dk) {
        const float s = float(da * da) / 169.f + float(db * db) / 36.f + float(dk * dk) / 36.f;
        if (s > 1.08f || s < .62f) continue;
        const int gore = int(std::floor((std::atan2(float(dk), float(db)) + 3.1415927f) * 1.9099f));
        y.put(SA + da, db, 60 + dk, magnitude(da) >= 12 ? Gold : (gore & 1) ? accent : (gore % 4 == 0 ? Chalk : second));
    }
    for (int s : {-1, 1}) for (int da : {-7, 0, 7}) line(y, SA + da, s * 3, 49, SA + da, s * 4, 55, Rope);
    for (int dk = -5; dk <= 5; ++dk) for (int da = 0; da <= 4 - magnitude(dk) / 2; ++da) y.put(SA + 13 + da, 0, 60 + dk, accent);
    for (int db = -4; db <= 4; ++db) for (int da = 0; da <= 3 - magnitude(db) / 2; ++da) y.put(SA + 13 + da, db, 60, second);
    line(y, 0, 0, 57, SA - 13, 0, 60, Rope);
    for (int a = 11; a <= SA - 10; ++a) { y.put(a, 0, 46, Plank); y.put(a, -1, 46, Plank); y.put(a, 1, 46, Plank); }
    y.lantern(SA, 0, 50, .14f);
    y.person(RaceHumanFemale, 4, 12, 1, "Harbour Master", true);
    y.person(RaceGoblinMale, 8, 4, 46, "Deckhand");
    y.person(RacePlumekinMale, SA, 0, 48, "Sky Captain", true);
    y.person(RaceDwarfMale, -4, 11, 1, "Aeronaut");
}
} // namespace grand
