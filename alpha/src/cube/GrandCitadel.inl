// The capital's citadel (the player, 2026-12-07: "That castle is wimpy as shit and it's super small. I
// wanted a whole ass grand kingdom. Like absolutely massive."). Included after GrandCapitalParts.inl.
//
// It stands on the capital's royal precinct (WollayLands.h grandPrecinct, 153 x 147 where the 37 x 55
// hall lot was) and is drawn in the precinct's frame: a across (-76..76), b toward the street it fronts
// (73 at the street, -73 at the back), k over the town's floor.
//
//   the forecourt and the King's Stair up the mount (ten blocks, rough rock on every side)
//   the outer curtain, 129 x 113, twelve high over the lower ward, with a walk, fifteen round towers
//     under the city's colours and a twin-towered gatehouse
//   the lower ward: barracks, training yard, smithy, stables, storehouse, well, orchard and garden
//   the upper ward, twelve higher again behind its own battlement and gate, with its court and fountain
//   the keep: a great hall thirteen high with the thrones, the council floor, the royal apartments,
//     the leads, four turrets, the map room and the banquet hall in its wings, and the great tower over
//     all of it, its spire a hundred and twenty blocks above the street
namespace grand {
constexpr int CitadelA = 76, CitadelB = 73;
constexpr int Ward = 10, Court = 22, Walk = 22;       // the lower ward, the upper ward, the wall walk
constexpr int RingA = 64, RingF = 50, RingK = -62;    // the outer curtain's outer faces
constexpr int HighA = 46, HighF = 2, HighK = -58;     // the upper ward's platform

inline bool onRing(int a, int b) {
    return magnitude(a) <= RingA && b >= RingK && b <= RingF && (magnitude(a) > RingA - 4 || b > RingF - 4 || b < RingK + 4);
}
inline bool ringEdge(int a, int b) { return magnitude(a) == RingA || b == RingF || b == RingK; }

inline void citadel(const Yard &y, Rgb accent) {
    const int A = CitadelA, B = CitadelB;
    const Rgb pale(252, 238, 202), paleDark(226, 206, 164), rock(186, 168, 134), rockDark(160, 142, 112), moss(104, 158, 78),
        carpet(150, 36, 40), amber(232, 190, 96), blue(70, 110, 210), green(70, 150, 96), rose(190, 60, 80);
    const Rgb roofDark = tint(accent, -18);
    auto flag = [&](int a, int b) { return ((a + b) & 1) ? Flag : FlagDark; };
    auto stained = [&](int i) { const Rgb hues[] = {blue, amber, rose, green, accent}; return hues[((i % 5) + 5) % 5]; };

    // ---- the mount and the wards' ground ----------------------------------------------------------
    for (int a = -A; a <= A; ++a) for (int b = -B; b <= 62; ++b) {
        const bool inside = magnitude(a) <= RingA && b >= RingK && b <= RingF;
        if (inside) {
            for (int k = 1; k <= Ward; ++k) y.put(a, b, k, Foot);
            continue;
        }
        if (b >= 53 && magnitude(a) <= 6) continue;                       // the stair
        const int dw = (std::max)({magnitude(a) - RingA, b - RingF, RingK - b});
        const int n = int(y.c.hash(a / 3, b / 3, 0x6d) % 2u);
        int h = Ward + 1 - dw - n;
        if (h > 0 && (h & 1) && (y.c.hash(a, b, 0x6e) & 1u)) --h;
        if (h <= 0) {
            if (dw >= 9) y.put(a, b, 0, y.grass(a, b), BlockGrass);
            continue;
        }
        for (int k = 1; k <= h; ++k) {
            const bool cap = k == h && y.c.hash(a, b, 0x6f) % 5u != 0;
            y.put(a, b, k, cap ? tint(moss, int(y.c.hash(a, b, 3) % 9u) - 4) : ((a * 3 + b * 5 + k) & 3) ? rock : rockDark, cap ? BlockGrass : BlockRock);
        }
        if (h >= 2 && y.c.hash(a, b, 0x70) % 37u == 0) y.flowers(a, b, h + 1);
    }
    for (int a = -RingA + 4; a <= RingA - 4; ++a) for (int b = RingK + 4; b <= RingF - 4; ++b) y.put(a, b, Ward, y.grass(a, b), BlockGrass);

    // ---- the forecourt and the King's Stair ---------------------------------------------------------
    for (int i = 0; i < 10; ++i) {
        const int b = 62 - i, k = i + 1;
        for (int a = -6; a <= 6; ++a) {
            const bool rail = magnitude(a) == 6;
            for (int kk = 1; kk < k; ++kk) y.put(a, b, kk, Stone);
            y.put(a, b, k, rail ? StoneDark : magnitude(a) <= 1 ? carpet : flag(a, b), rail ? BlockBuilding : BlockRoad);
            if (rail) { y.put(a, b, k + 1, StoneDark); if ((i & 1) == 0) y.put(a, b, k + 2, Stone); }
        }
    }
    for (int sa : {-1, 1}) {
        // Plinths with a lamp at the stair's foot, and the city's standards along the front.
        mass(y, sa * 9 - 1, 63, 1, sa * 9 + 1, 65, 4, Stone);
        y.put(sa * 9, 64, 5, Gold); y.lantern(sa * 9, 64, 6, .12f);
        for (int a : {22, 38, 54, 70}) standard(y, sa * a, 65, 1, 11, sa, 0, accent, 4, 3);
        for (int a = 14; a <= 68; a += 9) lampPost(y, sa * a, 70, 1, 4);
        for (int a = 12; a <= 72; ++a) for (int b = 66; b <= 68; ++b) {
            if ((a - 12) % 20 >= 14) continue;
            const bool rim = b == 66 || b == 68 || (a - 12) % 20 == 0 || (a - 12) % 20 == 13;
            if (rim) y.put(sa * a, b, 1, Hedge, BlockLeaves); else { y.put(sa * a, b, 0, y.grass(sa * a, b), BlockGrass); y.flowers(sa * a, b, 1); }
        }
    }

    // ---- the upper ward's platform --------------------------------------------------------------------
    for (int a = -HighA; a <= HighA; ++a) for (int b = HighK; b <= HighF; ++b) {
        const bool face = magnitude(a) == HighA || b == HighF;
        for (int k = Ward + 1; k < Court; ++k) { if (face) stone(y, a, b, k, Stone); else y.put(a, b, k, Foot); }
        y.put(a, b, Court, flag(a, b), BlockRoad);
        if (!face || (b == HighF && magnitude(a) <= 5)) continue;
        const int along = magnitude(a) == HighA ? b - HighK : a + HighA;
        stone(y, a, b, Court + 1, Stone); stone(y, a, b, Court + 2, Stone);
        if ((along & 3) < 2) stone(y, a, b, Court + 3, Stone);
        // Buttresses down the retaining wall.
        if (along % 8 == 4) {
            const int oa = magnitude(a) == HighA ? (a > 0 ? 1 : -1) : 0, ob = magnitude(a) == HighA ? 0 : 1;
            for (int k = Ward + 1; k <= Court - 2; ++k) y.put(a + oa, b + ob, k, StoneDark);
        }
    }

    // ---- the outer curtain --------------------------------------------------------------------------
    for (int a = -RingA; a <= RingA; ++a) for (int b = RingK; b <= RingF; ++b) {
        if (!onRing(a, b)) continue;
        const bool edge = ringEdge(a, b);
        const int along = magnitude(a) == RingA ? b - RingK : a + RingA;
        for (int k = 1; k <= Walk; ++k) {
            if (edge && (k == Walk - 6 || k == Walk - 5) && along % 8 == 4) y.put(a, b, k, Night);
            else if (edge && k == Walk - 1) y.put(a, b, k, tint(Stone, -26));
            else if (!edge && k == Walk) y.put(a, b, k, StoneDark, BlockRoad);
            else stone(y, a, b, k, Stone);
        }
        if (!edge) continue;
        stone(y, a, b, Walk + 1, Stone); stone(y, a, b, Walk + 2, Stone);
        if ((along & 3) < 2) stone(y, a, b, Walk + 3, Stone);
    }
    // Hanging colours on the front, either side of the gate.
    for (int sa : {-1, 1}) for (int a : {24, 30, 46, 52}) banner(y, sa * a, RingF + 1, Walk - 1, 8, accent);

    // ---- the gatehouse --------------------------------------------------------------------------------
    {
        const int g0 = 45, g1 = 52, top = Walk + 6;
        mass(y, -12, g0, 1, 12, g1, top, Stone);
        for (int a = -3; a <= 3; ++a) for (int b = g0; b <= g1; ++b) {
            y.put(a, b, Ward, magnitude(a) <= 1 ? carpet : flag(a, b), BlockRoad);
            for (int k = Ward + 1; k <= Ward + 8; ++k)
                if (k <= Ward + 6 || (k == Ward + 7 && magnitude(a) <= 2) || (k == Ward + 8 && magnitude(a) <= 1)) y.air(a, b, k);
        }
        for (int a = -3; a <= 3; ++a) for (int k = Ward + 6; k <= Ward + 8; ++k)
            if ((k == Ward + 6) || (k == Ward + 7 && magnitude(a) <= 2) || (k == Ward + 8 && magnitude(a) <= 1)) y.put(a, g1 - 1, k, Iron);   // the raised portcullis
        // The guardroom over the passage, which the wall walk runs through.
        y.clear(-11, g0 + 1, Walk + 1, 11, g1 - 1, Walk + 5);
        for (int a = -11; a <= 11; ++a) for (int b = g0 + 1; b <= g1 - 1; ++b) y.put(a, b, Walk, Plank);
        for (int sa : {-1, 1}) {
            for (int b = RingF - 3; b <= RingF - 1; ++b) for (int k = Walk + 1; k <= Walk + 3; ++k) y.air(sa * 12, b, k);
            for (int a : {4, 8}) for (int k = Walk + 2; k <= Walk + 3; ++k) { y.put(sa * a, g1, k, Night); y.put(sa * a, g0, k, amber); }
            y.object(StaticObjectBarrel, sa * 10, g0 + 1, Walk + 1, 1.3f, 1.3f, 1.6f);
            y.lantern(sa * 6, g0 + 3, Walk + 4, .1f);
            // The city's colours either side of the arch, and a lamp under each.
            for (int k = Ward + 3; k <= Ward + 9; ++k) y.put(sa * 5, g1, k, k == Ward + 9 ? Gold : accent);
            y.put(sa * 4, g1 + 1, Ward + 7, StoneDark); y.lantern(sa * 4, g1 + 1, Ward + 6, .1f);
            y.put(sa * 4, g0 - 1, Ward + 7, StoneDark); y.lantern(sa * 4, g0 - 1, Ward + 6, .1f);
        }
        for (int a = -2; a <= 2; ++a) for (int k = Ward + 10; k <= Ward + 12; ++k)
            y.put(a, g1, k, (a == 0 && k == Ward + 11) ? Gold : (magnitude(a) == 2 || k != Ward + 11) ? accent : Gold);
        battlement(y, -12, g0, 12, g1, top + 1, Stone);
        standard(y, 0, g0 + 3, top + 1, 12, 1, 0, accent, 6, 4);
    }

    // ---- the towers -------------------------------------------------------------------------------------
    struct Tower { int a, b, r, top; };
    const Tower towers[] = {
        {RingA, RingF, 7, Walk + 21}, {-RingA, RingF, 7, Walk + 21}, {RingA, RingK, 7, Walk + 21}, {-RingA, RingK, 7, Walk + 21},
        {RingA, -6, 6, Walk + 14}, {-RingA, -6, 6, Walk + 14}, {0, RingK, 6, Walk + 14},
        {38, RingF, 5, Walk + 14}, {-38, RingF, 5, Walk + 14}, {32, RingK, 5, Walk + 14}, {-32, RingK, 5, Walk + 14},
        {RingA, 22, 5, Walk + 14}, {-RingA, 22, 5, Walk + 14}, {RingA, -34, 5, Walk + 14}, {-RingA, -34, 5, Walk + 14},
        {11, 55, 5, Walk + 14}, {-11, 55, 5, Walk + 14}};
    for (const auto &t : towers) {
        roundTower(y, t.a, t.b, t.r, 1, Walk, t.top, Stone, accent);
        // The walk runs on through the tower's lowest room.
        for (int da = -t.r; da <= t.r; ++da) for (int db = -t.r; db <= t.r; ++db) {
            if (!inRound(da, db, t.r)) continue;
            const int a = t.a + da, b = t.b + db;
            if (!onRing(a, b) || ringEdge(a, b)) continue;
            for (int k = Walk + 1; k <= Walk + 3; ++k) y.air(a, b, k);
        }
        y.lantern(t.a, t.b, Walk + 5, .1f);
    }
    // Stairs up to the walk inside the front wall, either side of the gate.
    for (int sa : {-1, 1}) flight(y, sa * 27, sa > 0 ? 46 : 45, -sa, 0, 12, Ward + 1, 2, Ward + 1, StoneDark, Stone);

    // ---- the lower ward -----------------------------------------------------------------------------------
    for (int b = 15; b <= 44; ++b) for (int a = -4; a <= 4; ++a) y.put(a, b, Ward, magnitude(a) <= 1 ? carpet : flag(a, b), BlockRoad);
    for (int a = -41; a <= 41; ++a) for (int b = 24; b <= 25; ++b) if (magnitude(a) > 4) y.put(a, b, Ward, flag(a, b), BlockRoad);
    for (int sa : {-1, 1}) for (int b : {18, 30, 38}) lampPost(y, sa * 6, b, Ward + 1, 4);
    {
        // The barracks and the training yard.
        lodge(y, -56, 8, -42, 40, Ward, 6, Stone, StoneDark, Slate, 1);
        for (int b = 11; b <= 37; b += 5) y.object(StaticObjectBed, -54, b, Ward + 1, 2.f, 3.f, 1.f, 1, 0);
        y.object(StaticObjectTable, -46, 30, Ward + 1, 2.4f, 1.4f, 1.2f, 1, 0);
        y.object(StaticObjectStool, -46, 28, Ward + 1, 1.f, 1.f, .5f, 0, 1);
        y.lantern(-49, 24, Ward + 6, .1f); y.lantern(-49, 14, Ward + 6, .1f); y.lantern(-49, 34, Ward + 6, .1f);
        for (int a = -38; a <= -10; ++a) for (int b = 28; b <= 43; ++b) {
            const bool rim = a == -38 || a == -10 || b == 28 || b == 43;
            y.put(a, b, Ward, ((a + b) & 1) ? Sand : Rgb(204, 186, 142), BlockSand);
            if (rim && (a + b) % 4 == 0 && !(b == 28 && a >= -26 && a <= -22)) y.put(a, b, Ward + 1, DarkWood);
        }
        for (int a : {-33, -27, -21}) for (int b : {33, 39}) {
            y.put(a, b, Ward + 1, DarkWood); y.put(a, b, Ward + 2, Hay); y.put(a - 1, b, Ward + 2, DarkWood); y.put(a + 1, b, Ward + 2, DarkWood);
            y.put(a, b, Ward + 3, HayDark);
        }
        for (int b : {31, 36, 41}) for (int db = -1; db <= 1; ++db) for (int k = 1; k <= 3; ++k)
            y.put(-12, b + db, Ward + k, (db == 0 && k == 2) ? Cloth : (db == 0 || k == 2) ? White : Hay);
        y.object(StaticObjectCrate, -36, 30, Ward + 1, 1.6f, 1.6f, 1.6f); y.object(StaticObjectBarrel, -36, 32, Ward + 1, 1.3f, 1.3f, 1.6f);
        // The smithy: three stone walls, a slate roof, the forge's stack, open toward the way.
        for (int a = -38; a <= -26; ++a) for (int b = 8; b <= 18; ++b) {
            const bool wall = a == -38 || b == 8 || b == 18;
            y.put(a, b, Ward, Gravel, BlockRoad);
            for (int k = Ward + 1; k <= Ward + 5; ++k) if (wall) stone(y, a, b, k, StoneDark);
            y.put(a, b, Ward + 6 + (a + 38) / 5, Slate);
        }
        for (int k = Ward + 1; k <= Ward + 12; ++k) for (int a = -37; a <= -36; ++a) for (int b = 9; b <= 10; ++b) y.put(a, b, k, k >= Ward + 11 ? Night : StoneDark);
        y.put(-35, 9, Ward + 1, Rgb(230, 120, 40)); y.put(-35, 10, Ward + 1, Rgb(240, 160, 50));
        y.object(StaticObjectAnvil, -31, 12, Ward + 1, 1.6f, 1.f, 1.f, 1, 0);
        y.object(StaticObjectFurnace, -34, 15, Ward + 1, 2.f, 2.f, 2.4f, 1, 0);
        y.object(StaticObjectBarrel, -28, 17, Ward + 1, 1.3f, 1.3f, 1.6f);
        // Patch 744: the Royal Armourer's customization bench, against the back wall between the stack
        // (b 9..10) and the furnace (b 14.5..16.5), turned to the open side: a -36.8..-34.2, b 11.8..13.2.
        smithBench(y, -36, 12, Ward + 1, 1, 0);
        y.lantern(-32, 13, Ward + 5, .1f);
        // The stables: a thatch on posts, stalls open toward the way, hay and a trough.
        for (int a = 42; a <= 56; ++a) for (int b = 8; b <= 40; ++b) {
            y.put(a, b, Ward, ((a + b) & 1) ? Earth : Rgb(114, 96, 66), BlockGround);
            const bool back = a == 56 || b == 8 || b == 40, stall = (b - 8) % 8 == 0 && a >= 48;
            if (back) for (int k = Ward + 1; k <= Ward + 5; ++k) y.put(a, b, k, k % 2 ? Plank : Timber);
            else if (stall) for (int k = Ward + 1; k <= Ward + 2; ++k) y.put(a, b, k, Plank);
            if (a == 42 && (b - 8) % 8 == 0) for (int k = Ward + 1; k <= Ward + 5; ++k) y.put(a, b, k, DarkWood);
            y.put(a, b, Ward + 6 + (std::min)(a - 41, 57 - a) / 3, ((a + b) % 5) ? Thatch : ThatchDark);
        }
        for (int b : {12, 20, 28, 36}) { y.put(55, b, Ward + 1, Hay); y.put(55, b + 1, Ward + 1, HayDark); }
        for (int b = 18; b <= 22; ++b) y.put(40, b, Ward + 1, b == 18 || b == 22 ? DarkWood : Water, b == 18 || b == 22 ? BlockBuilding : BlockWater);
        // The storehouse and the well.
        lodge(y, 24, 6, 38, 18, Ward, 6, Plaster, Timber, Tile, 0);
        y.object(StaticObjectCrate, 26, 16, Ward + 1, 1.6f, 1.6f, 1.6f); y.object(StaticObjectCrate, 28, 16, Ward + 1, 1.6f, 1.6f, 1.6f);
        y.object(StaticObjectBarrel, 36, 8, Ward + 1, 1.3f, 1.3f, 1.6f); y.object(StaticObjectBarrel, 36, 10, Ward + 1, 1.3f, 1.3f, 1.6f);
        y.object(StaticObjectBarrel, 22, 20, Ward + 1, 1.3f, 1.3f, 1.6f); y.object(StaticObjectOpenCrate, 22, 22, Ward + 1, 1.6f, 1.6f, 1.2f);
        plate(y, 24, 34, 5, Ward, Flag, BlockRoad);
        for (int da = -2; da <= 2; ++da) for (int db = -2; db <= 2; ++db) {
            if (!inRound(da, db, 2)) continue;
            const bool rim = !inRound(da + 1, db, 2) || !inRound(da - 1, db, 2) || !inRound(da, db + 1, 2) || !inRound(da, db - 1, 2);
            y.put(24 + da, 34 + db, Ward + 1, rim ? StoneDark : Water, rim ? BlockBuilding : BlockWater);
        }
        for (int sa : {-1, 1}) for (int sb : {-1, 1}) for (int k = Ward + 2; k <= Ward + 4; ++k) y.put(24 + sa * 2, 34 + sb * 2, k, DarkWood);
        pyramid(y, 21, 31, 27, 37, Ward + 5, Slate, Gold);
        // Old trees in the yard's corners.
        tree(y, -52, 44, Ward + 1, 6, 1); tree(y, 52, 44, Ward + 1, 6, 2); tree(y, 14, 38, Ward + 1, 5, 3); tree(y, -18, 16, Ward + 1, 5, 4);
        tree(y, 16, 10, Ward + 1, 5, 5);
    }
    // The belts either side of the upper ward: the orchard and the walled garden.
    for (int b = HighK + 2; b <= HighF - 4; ++b) {
        if ((b - HighK) % 7 == 3) tree(y, -54, b, Ward + 1, 4, unsigned(b));
        const int m = (b - HighK) % 10;
        for (int a = 49; a <= 58; ++a) {
            const bool walk = a == 53 || a == 54, bed = !walk && m >= 2 && m <= 7;
            if (walk) y.put(a, b, Ward, Gravel, BlockRoad);
            else if (bed && (m == 2 || m == 7 || a == 49 || a == 58 || a == 52 || a == 55)) y.put(a, b, Ward + 1, Hedge, BlockLeaves);
            else if (bed) y.flowers(a, b, Ward + 1);
        }
        if (m == 0) { cypress(y, 50, b, Ward + 1, 7); cypress(y, 57, b, Ward + 1, 7); }
    }
    y.object(StaticObjectBench, 52, -20, Ward + 1, 3.f, 1.f, 1.f, 1, 0); y.object(StaticObjectBench, 55, -40, Ward + 1, 3.f, 1.f, 1.f, -1, 0);

    // ---- the upper ward's gate ----------------------------------------------------------------------------
    flight(y, -4, 14, 0, -1, 12, Ward + 1, 9, Ward + 1, Flag, Stone);
    for (int i = 0; i < 12; ++i) {
        for (int a = -1; a <= 1; ++a) y.put(a, 14 - i, Ward + 1 + i, carpet, BlockRoad);
        for (int sa : {-1, 1}) { for (int k = Ward + 1; k <= Ward + 2 + i; ++k) y.put(sa * 5, 14 - i, k, StoneDark); }
    }
    for (int sa : {-1, 1}) {
        mass(y, sa * 6 + (sa > 0 ? 0 : -3), 0, Ward + 1, sa * 6 + (sa > 0 ? 3 : 0), 3, Court + 14, Stone);
        battlement(y, sa * 6 + (sa > 0 ? 0 : -3), 0, sa * 6 + (sa > 0 ? 3 : 0), 3, Court + 15, Stone);
        for (int k = Court + 4; k <= Court + 11; ++k) y.put(sa * 7 + (sa > 0 ? 1 : -1), 4, k, k == Court + 11 ? Gold : accent);
        y.put(sa * 6, 4, Court + 3, StoneDark); y.lantern(sa * 6, 4, Court + 2, .12f);
    }
    for (int a = -5; a <= 5; ++a) for (int b = 1; b <= 2; ++b) for (int k = Court + 9; k <= Court + 12; ++k)
        if (k >= Court + 11 || magnitude(a) >= 5 - (k - Court - 9) * 2) stone(y, a, b, k, Stone);
    for (int a = -5; a <= 5; ++a) if ((a & 1) == 0) for (int b = 1; b <= 2; ++b) y.put(a, b, Court + 13, Stone);
    y.put(0, 3, Court + 11, Gold); y.put(-1, 3, Court + 11, accent); y.put(1, 3, Court + 11, accent);
    for (int sa : {-1, 1}) roundTower(y, sa * HighA, HighF, 5, Ward + 1, Court, Court + 14, Stone, accent);

    // ---- the upper court ----------------------------------------------------------------------------------
    for (int b = -21; b <= 1; ++b) for (int a = -1; a <= 1; ++a) if (inRound(a, b + 10, 6) == false) y.put(a, b, Court, carpet, BlockRoad);
    for (int da = -6; da <= 6; ++da) for (int db = -6; db <= 6; ++db) {
        if (!inRound(da, db, 6)) continue;
        const bool rim = !inRound(da, db, 5), wet = inRound(da, db, 4);
        const int a = da, b = -10 + db;
        y.put(a, b, Court, rim ? paleDark : Flag, BlockRoad);
        if (rim) continue;
        if (!wet) { y.put(a, b, Court + 1, paleDark); continue; }
        y.put(a, b, Court + 1, Water, BlockWater);
    }
    for (int k = Court + 1; k <= Court + 5; ++k) y.put(0, -10, k, pale);
    plate(y, 0, -10, 2, Court + 4, paleDark); plate(y, 0, -10, 1, Court + 5, Water, BlockWater); y.put(0, -10, Court + 5, pale);
    y.put(0, -10, Court + 6, Gold); y.put(0, -10, Court + 7, Gold);
    for (int sa : {-1, 1}) {
        for (int a = 14; a <= 38; ++a) for (int b = -17; b <= -3; ++b) {
            const bool rim = a == 14 || a == 38 || b == -17 || b == -3, cross = a == 26 || b == -10;
            if (rim && !(b == -10 || a == 26)) y.put(sa * a, b, Court + 1, Hedge, BlockLeaves);
            else if (cross || rim) y.put(sa * a, b, Court, Gravel, BlockRoad);
            else { y.put(sa * a, b, Court, y.grass(sa * a, b), BlockGrass); if (((a + b) & 1) == 0 && y.c.hash(sa * a, b, 0x72) % 3u) y.flowers(sa * a, b, Court + 1); }
        }
        for (int a : {17, 35}) for (int b : {-14, -6}) cypress(y, sa * a, b, Court + 1, 6);
        tree(y, sa * 26, -10, Court + 1, 5, unsigned(sa + 7));
        y.object(StaticObjectBench, sa * 12, -6, Court + 1, 3.f, 1.f, 1.f, -sa, 0);
        y.object(StaticObjectBench, sa * 12, -14, Court + 1, 3.f, 1.f, 1.f, -sa, 0);
        for (int b : {-2, -19}) lampPost(y, sa * 8, b, Court + 1, 4);
        lampPost(y, sa * 42, -2, Court + 1, 4);
    }

    // ---- the keep --------------------------------------------------------------------------------------------
    const int K0 = -54, K1 = -22, F0 = Court, F1 = Court + 14, F2 = Court + 24, R = Court + 34;
    shell(y, -20, K0, 20, K1, F0 + 1, R, 2, pale);
    for (int a = -18; a <= 18; ++a) for (int b = K0 + 2; b <= K1 - 2; ++b) {
        y.put(a, b, F0, magnitude(a) <= 1 && b >= K0 + 7 ? carpet : flag(a, b), BlockRoad);
        y.put(a, b, F1, Plank); y.put(a, b, F2, Plank);
    }
    for (int a = -20; a <= 20; ++a) for (int b = K0; b <= K1; ++b) {
        y.put(a, b, R, ((a + b) & 1) ? StoneDark : tint(StoneDark, 10));
        if (magnitude(a) != 20 && b != K0 && b != K1) continue;
        for (int k : {F0 + 1, F0 + 2}) y.put(a, b, k, paleDark);
        y.put(a, b, F1, paleDark); y.put(a, b, F2, paleDark); y.put(a, b, R - 1, paleDark);
    }
    battlement(y, -20, K0, 20, K1, R + 1, pale);
    // Windows: lancets in the hall, pairs on the two floors over it, front and back; the sides over the wings.
    for (int sa : {-1, 1}) {
        for (int a : {7, 12}) for (int b : {K0, K0 + 1, K1 - 1, K1}) {
            pane(y, sa * a, b, F0 + 4, F0 + 10, (b <= K0 + 1) ? amber : blue);
            pane(y, sa * a, b, F1 + 3, F1 + 6, Glass); pane(y, sa * (a + 1), b, F1 + 3, F1 + 6, Glass);
            pane(y, sa * a, b, F2 + 3, F2 + 6, Glass); pane(y, sa * (a + 1), b, F2 + 3, F2 + 6, Glass);
        }
        for (int b = K0 + 6; b <= K1 - 6; b += 6) for (int a : {19, 20}) {
            pane(y, sa * a, b, F1 + 4, F1 + 6, Glass);
            pane(y, sa * a, b, F2 + 3, F2 + 6, Glass); pane(y, sa * a, b + 1, F2 + 3, F2 + 6, Glass);
        }
    }
    // The door and its porch, the great window over it, the city's colours on the front.
    for (int b : {K1 - 1, K1}) for (int a = -2; a <= 2; ++a) for (int k = F0 + 1; k <= F0 + 7; ++k) if (k < F0 + 7 || magnitude(a) <= 1) y.air(a, b, k);
    for (int k = F0 + 1; k <= F0 + 8; ++k) for (int sa : {-1, 1}) { y.put(sa * 3, K1, k, paleDark); y.put(sa * 4, K1 + 2, k, k == F0 + 1 || k == F0 + 8 ? paleDark : White); }
    for (int a = -5; a <= 5; ++a) for (int b = K1 + 1; b <= K1 + 2; ++b) {
        y.put(a, b, F0 + 9, paleDark);
        if (magnitude(a) <= 4) y.put(a, b, F0 + 10, roofDark);
        if (magnitude(a) <= 2) y.put(a, b, F0 + 11, accent);
        if (a == 0) y.put(a, b, F0 + 12, Gold);
    }
    for (int b : {K1 - 1, K1}) for (int a = -3; a <= 3; ++a) for (int k = F1 + 2; k <= F1 + 10; ++k) {
        const int over = k - (F1 + 7);
        if (over > 0 && magnitude(a) > 3 - over) continue;
        y.put(a, b, k, magnitude(a) == 1 && over <= 0 ? pale : stained(a + k));
    }
    for (int sa : {-1, 1}) { banner(y, sa * 10, K1 + 1, F1 + 2, 11, accent); banner(y, sa * 5, K1 + 1, F2 + 8, 7, accent); y.lantern(sa * 4, K1 + 3, F0 + 6, .12f); }
    // The turrets at its corners, solid to the leads, with a room over them.
    for (int sa : {-1, 1}) for (int tb : {K0, K1}) {
        roundTower(y, sa * 20, tb, 5, F0 + 1, R, R + 14, pale, accent);
        for (int da = -5; da <= 5; ++da) for (int db = -5; db <= 5; ++db) {
            const int a = sa * 20 + da, b = tb + db;
            if (!inRound(da, db, 5) || magnitude(a) >= 19 || b <= K0 + 1 || b >= K1 - 1) continue;
            if (inRound(da, db, 3)) continue;
            if (magnitude(da) == magnitude(db)) for (int k = R + 1; k <= R + 3; ++k) y.air(a, b, k);
        }
    }

    // The wings: the map room and the banquet hall.
    for (int sa : {-1, 1}) {
        const int w0 = sa > 0 ? 21 : -40, w1 = sa > 0 ? 40 : -21, outer = sa > 0 ? w1 : w0, wb0 = K0 + 2, wb1 = K1 - 4, top = F0 + 14;
        shell(y, w0, wb0, w1, wb1, F0 + 1, top, 1, pale);
        for (int a = w0 + 1; a <= w1 - 1; ++a) for (int b = wb0 + 1; b <= wb1 - 1; ++b) y.put(a, b, F0, sa < 0 && magnitude(a + 30) <= 1 ? carpet : flag(a, b), BlockRoad);
        gable(y, w0, wb0, w1, wb1, top + 1, roofDark, Gold, pale, true);
        for (int b = wb0 + 3; b <= wb1 - 3; b += 4) pane(y, outer, b, F0 + 4, F0 + 10, Glass);
        const int mid = (w0 + w1) / 2;
        for (int a = mid - 1; a <= mid + 1; ++a) for (int k = F0 + 1; k <= F0 + 4; ++k) y.air(a, wb1, k);          // from the court
        for (int da = -2; da <= 2; ++da) for (int dk = -2; dk <= 2; ++dk) if (inRound(da, dk, 2)) y.put(mid + da, wb1, F0 + 9 + dk, Glass);
        for (int a : {sa * 19, sa * 20, sa * 21}) for (int b = -40; b <= -38; ++b) for (int k = F0 + 1; k <= F0 + 5; ++k) y.air(a, b, k);   // from the hall
        chandelier(y, mid, wb0 + 8, top); chandelier(y, mid, wb1 - 8, top);
        if (sa < 0) {
            // The map room (the player, 2026-12-07: "don't add religious stuff into the game"): the realm
            // painted on the end wall, the great globe, the chart tables, the cartographer.
            for (int a = mid - 6; a <= mid + 6; ++a) for (int k = F0 + 3; k <= F0 + 10; ++k) {
                const unsigned h = y.c.hash(a * 3 + k / 2, k * 5 + a / 2, 0x4d);
                const bool rim = a == mid - 6 || a == mid + 6 || k == F0 + 3 || k == F0 + 10;
                y.put(a, wb0 + 1, k, rim ? Gold : (h % 5u) < 2 ? Rgb(84, 150, 214) : (h % 5u) < 4 ? Rgb(120, 184, 92) : Rgb(226, 204, 140));
            }
            for (int da = -2; da <= 2; ++da) for (int db = -2; db <= 2; ++db) for (int dk = -2; dk <= 2; ++dk) {
                if (da * da + db * db + dk * dk > 5) continue;
                const unsigned h = y.c.hash(mid + da * 3 + dk, wb0 + 9 + db * 3 - dk, 0x4e);
                y.put(mid + da, wb0 + 9 + db, F0 + 4 + dk, (h % 3u) ? Rgb(70, 132, 208) : Rgb(112, 178, 88));
            }
            y.put(mid, wb0 + 9, F0 + 1, Gold); y.put(mid, wb0 + 9, F0 + 7, Gold);
            for (int b = wb0 + 15; b <= wb1 - 4; b += 4) for (int s : {-5, 5}) {
                y.object(StaticObjectDesktop, mid + s, b, F0 + 1, 3.f, 1.5f, 1.2f, 0, -1);
                y.object(StaticObjectStool, mid + s, b + 1, F0 + 1, 1.f, 1.f, .5f, 0, -1);
            }
            courtSpawn(y, Courtier, RaceHumanMale, mid, wb0 + 5, F0 + 1, "Cartographer", true);
        } else {
            // The banquet hall: three long tables, the hearth, the cellarer's corner.
            for (int b = wb0 + 6; b <= wb1 - 6; b += 6) {
                for (int s : {-3, 0, 3}) y.object(StaticObjectTable, mid + s, b, F0 + 1, 2.4f, 1.4f, 1.2f, 1, 0);
                for (int s : {-4, -1, 2, 5}) { y.object(StaticObjectStool, mid + s, b - 2, F0 + 1, 1.f, 1.f, .5f, 0, 1); y.object(StaticObjectStool, mid + s, b + 2, F0 + 1, 1.f, 1.f, .5f, 0, -1); }
            }
            for (int a = mid - 2; a <= mid + 2; ++a) for (int k = F0 + 1; k <= F0 + 4; ++k) y.put(a, wb0 + 1, k, (magnitude(a - mid) <= 1 && k <= F0 + 2) ? Night : StoneDark);
            y.put(mid, wb0 + 2, F0 + 1, Rgb(240, 150, 50)); y.lantern(mid, wb0 + 2, F0 + 2, .12f);
            y.object(StaticObjectBarrel, w1 - 2, wb1 - 2, F0 + 1, 1.3f, 1.3f, 1.6f); y.object(StaticObjectBarrel, w1 - 2, wb1 - 4, F0 + 1, 1.3f, 1.3f, 1.6f);
            y.object(StaticObjectCrate, w1 - 4, wb1 - 2, F0 + 1, 1.6f, 1.6f, 1.6f);
            courtSpawn(y, Courtier, RaceDwarfFemale, mid + 4, wb0 + 4, F0 + 1, "Royal Cook", false);
            courtSpawn(y, Courtier, RaceGoblinMale, mid - 4, wb1 - 5, F0 + 1, "Cellarer", false);
        }
    }

    // The great hall: pillars, the dais and the two thrones under the city's colours, tables, light.
    for (int sa : {-1, 1}) for (int b = K1 - 5; b >= K0 + 9; b -= 6) {
        for (int k = F0 + 1; k < F1; ++k) y.put(sa * 8, b, k, k <= F0 + 2 || k >= F1 - 2 ? paleDark : White);
        for (int k : {F0 + 1, F1 - 1}) { y.put(sa * 8 + 1, b, k, paleDark); y.put(sa * 8 - 1, b, k, paleDark); y.put(sa * 8, b + 1, k, paleDark); y.put(sa * 8, b - 1, k, paleDark); }
        y.lantern(sa * 7, b, F0 + 7, .1f);
        banner(y, sa * 9, b, F1 - 3, 6, accent);
    }
    for (int a = -8; a <= 8; ++a) for (int b = K0 + 2; b <= K0 + 6; ++b) y.put(a, b, F0 + 1, magnitude(a) <= 1 ? carpet : paleDark);
    for (int a = -6; a <= 6; ++a) for (int b = K0 + 2; b <= K0 + 5; ++b) y.put(a, b, F0 + 2, magnitude(a) <= 1 ? carpet : paleDark);
    for (int sa : {-1, 1}) {
        const int ta = sa * 2;
        y.put(ta, K0 + 3, F0 + 3, carpet);                                           // the seat
        for (int k = F0 + 3; k <= F0 + 8; ++k) y.put(ta, K0 + 2, k, k >= F0 + 7 ? Gold : carpet);
        y.put(ta - 1, K0 + 2, F0 + 3, Gold); y.put(ta + 1, K0 + 2, F0 + 3, Gold); y.put(ta - 1, K0 + 2, F0 + 4, Gold); y.put(ta + 1, K0 + 2, F0 + 4, Gold);
        for (int a : {5, 6}) for (int k = F0 + 4; k <= F0 + 12; ++k) y.put(sa * a, K0 + 2, k, k == F0 + 12 ? Gold : accent);
        for (int b : {K1 - 8, K1 - 14, K1 - 20}) {
            y.object(StaticObjectTable, sa * 14, b, F0 + 1, 2.4f, 1.4f, 1.2f, 1, 0);
            y.object(StaticObjectStool, sa * 14, b - 2, F0 + 1, 1.f, 1.f, .5f, 0, 1); y.object(StaticObjectStool, sa * 14, b + 2, F0 + 1, 1.f, 1.f, .5f, 0, -1);
        }
        y.object(StaticObjectVase1 + (sa > 0 ? 2 : 5), sa * 9, K0 + 3, F0 + 2, 1.f, 1.f, 1.4f);
    }
    for (int k = F0 + 9; k <= F0 + 12; ++k) for (int a = -1; a <= 1; ++a) y.put(a, K0 + 2, k, (a == 0 && k < F0 + 12) ? accent : Gold);
    for (int b = K1 - 6; b >= K0 + 10; b -= 8) chandelier(y, 0, b, F1);

    // Stairs: two from the hall up the side walls to the council floor, one on to the royal floor, one to the leads.
    for (int sa : {-1, 1}) flight(y, sa > 0 ? 17 : -18, K1 - 2, 0, -1, 14, F0 + 1, 2, F0 + 1, Plank, paleDark);
    // The council floor: the chamber, and behind it the library and the armoury.
    for (int a = -16; a <= 16; ++a) for (int k = F1 + 1; k < F2; ++k) if (!(magnitude(magnitude(a) - 10) <= 0 && k <= F1 + 3) && !(magnitude(magnitude(a) - 11) <= 0 && k <= F1 + 3)) y.put(a, -38, k, Plaster);
    for (int b = K0 + 2; b <= -39; ++b) for (int k = F1 + 1; k < F2; ++k) if (!(b >= -42 && b <= -41 && k <= F1 + 3)) y.put(0, b, k, Plaster);
    y.object(StaticObjectStoneTable, 0, -30, F1 + 1, 3.f, 1.5f, 1.2f, 1, 0);
    for (int s : {-2, 2}) { y.object(StaticObjectStool, s, -28, F1 + 1, 1.f, 1.f, .5f, 0, 1); y.object(StaticObjectStool, s, -32, F1 + 1, 1.f, 1.f, .5f, 0, -1); }
    y.object(StaticObjectStool, -3, -30, F1 + 1, 1.f, 1.f, .5f, 1, 0); y.object(StaticObjectStool, 3, -30, F1 + 1, 1.f, 1.f, .5f, -1, 0);
    for (int a = -4; a <= 4; ++a) for (int b = -33; b <= -27; ++b) y.put(a, b, F1, carpet);
    chandelier(y, 0, -30, F2); y.lantern(-10, -37, F1 + 5, .1f); y.lantern(10, -37, F1 + 5, .1f);
    for (int a = -15; a <= -3; a += 4) y.object(StaticObjectCastleShelf1 + ((a + 15) / 4) % 3, a, K0 + 2, F1 + 1, 3.f, .8f, 2.4f, 0, 1);
    y.object(StaticObjectDesktop, -8, -45, F1 + 1, 3.f, 1.5f, 1.2f, 0, 1); y.object(StaticObjectStool, -8, -44, F1 + 1, 1.f, 1.f, .5f, 0, -1);
    y.lantern(-9, -46, F1 + 6, .1f); y.lantern(9, -46, F1 + 6, .1f);
    for (int a = 3; a <= 15; a += 3) y.object((a % 2) ? StaticObjectCrate : StaticObjectBarrel, a, K0 + 3, F1 + 1, 1.5f, 1.5f, 1.6f);
    for (int a = 12; a <= 15; ++a) for (int b = -47; b <= -45; ++b) for (int k = F1 + 1; k <= F1 + 1 + (a == 13 || a == 14 ? 1 : 0); ++k) y.put(a, b, k, Gold);   // the crown's gold
    flight(y, -18, -40, 0, -1, 10, F1 + 1, 2, F1 + 1, Plank, paleDark);
    // The royal floor: the bedchamber in front, the solar behind.
    for (int a = -18; a <= 18; ++a) for (int k = F2 + 1; k < R; ++k) if (!(magnitude(a) <= 1 && k <= F2 + 3)) y.put(a, -38, k, Plaster);
    for (int a = -5; a <= 5; ++a) for (int b = -34; b <= -26; ++b) y.put(a, b, F2, carpet);
    y.object(StaticObjectBed, 0, -27, F2 + 1, 2.f, 3.f, 1.f, 0, -1);
    y.object(StaticObjectBedTable, -2, -25, F2 + 1, 1.f, 1.f, 1.f, 0, -1); y.object(StaticObjectBedTable, 2, -25, F2 + 1, 1.f, 1.f, 1.f, 0, -1);
    y.object(StaticObjectCastleShelf1, -12, -36, F2 + 1, 3.f, .8f, 2.4f, 0, 1); y.object(StaticObjectCastleShelf2, 12, -36, F2 + 1, 3.f, .8f, 2.4f, 0, 1);
    y.object(StaticObjectDesktop, -13, -28, F2 + 1, 3.f, 1.5f, 1.2f, 1, 0); y.object(StaticObjectStool, -11, -28, F2 + 1, 1.f, 1.f, .5f, -1, 0);
    y.object(StaticObjectVase1 + 3, 15, -25, F2 + 1, 1.f, 1.f, 1.4f); y.object(StaticObjectVase1 + 7, -15, -25, F2 + 1, 1.f, 1.f, 1.4f);
    y.lantern(-8, -30, F2 + 6, .1f); y.lantern(8, -30, F2 + 6, .1f); y.lantern(0, -45, F2 + 6, .1f);
    y.object(StaticObjectBench, 0, -50, F2 + 1, 3.f, 1.f, 1.f, 0, 1);
    flight(y, 17, -40, 0, -1, 10, F2 + 1, 2, F2 + 1, Plank, paleDark);

    // ---- the great tower ---------------------------------------------------------------------------------------
    const int D0 = -52, D1 = -36, DT = R + 40;
    shell(y, -8, D0, 8, D1, R + 1, DT, 2, pale);
    for (int a = -6; a <= 6; ++a) for (int b = D0 + 2; b <= D1 - 2; ++b) { y.put(a, b, R + 10, Plank); y.put(a, b, R + 20, Plank); y.put(a, b, R + 30, Plank); }
    for (int a = 0; a <= 1; ++a) for (int b : {D1 - 1, D1}) for (int k = R + 1; k <= R + 3; ++k) y.air(a, b, k);
    for (int s = 0; s < 4; ++s) for (int f = 0; f < 4; ++f) for (int o : {-4, 0, 4}) {
        const int k = R + 4 + s * 10;
        const int a = f == 0 ? -8 : f == 1 ? 8 : o, b = f == 2 ? D0 : f == 3 ? D1 : (D0 + D1) / 2 + o;
        const int ia = f == 0 ? -7 : f == 1 ? 7 : o, ib = f == 2 ? D0 + 1 : f == 3 ? D1 - 1 : b;
        for (int kk = k; kk <= k + (s == 3 ? 4 : 2); ++kk) { y.put(a, b, kk, s == 3 ? amber : Glass); y.put(ia, ib, kk, s == 3 ? amber : Glass); }
    }
    // String courses at each floor, quoins up the corners, and the city's colours down the front.
    for (int a = -8; a <= 8; ++a) for (int b = D0; b <= D1; ++b) {
        if (magnitude(a) != 8 && b != D0 && b != D1) continue;
        const bool corner = magnitude(a) == 8 && (b == D0 || b == D1);
        for (int k : {R + 10, R + 20, R + 30}) if (corner || (magnitude(a) % 4 != 0 && (b - (D0 + D1) / 2) % 4 != 0)) y.put(a, b, k, paleDark);
        if (corner) for (int k = R + 1; k <= DT - 3; ++k) if ((k & 3) < 2) y.put(a, b, k, paleDark);
    }
    for (int sa : {-1, 1}) banner(y, sa * 2, D1 + 1, R + 29, 16, accent);
    // Its crown stands a block proud on a corbel table; a turret at each corner.
    for (int a = -9; a <= 9; ++a) for (int b = D0 - 1; b <= D1 + 1; ++b) {
        const bool rim = magnitude(a) == 9 || b == D0 - 1 || b == D1 + 1;
        if (rim) { y.put(a, b, DT - 2, paleDark); stone(y, a, b, DT - 1, pale); }
        y.put(a, b, DT, rim ? paleDark : StoneDark);
    }
    battlement(y, -9, D0 - 1, 9, D1 + 1, DT + 1, pale);
    for (int sa : {-1, 1}) for (int tb : {D0 - 1, D1 + 1}) {
        for (int k = DT - 5; k <= DT + 4; ++k) plate(y, sa * 9, tb, 2, k, k == DT - 5 ? paleDark : pale);
        cone(y, sa * 9, tb, 3, DT + 5, accent, false);
    }
    // The spire, and the royal standard over it.
    for (int i = 0; i < 24; ++i) {
        const int half = 5 - i / 4;
        for (int a = -half; a <= half; ++a) for (int b = -half; b <= half; ++b)
            y.put(a, (D0 + D1) / 2 + b, DT + 1 + i, i % 6 == 5 ? tint(accent, -26) : accent);
    }
    y.put(0, (D0 + D1) / 2, DT + 25, Gold); y.put(0, (D0 + D1) / 2, DT + 26, Gold);
    standard(y, 0, (D0 + D1) / 2, DT + 27, 13, 1, 0, accent, 8, 5);
    flight(y, -6, D1 - 3, 0, -1, 10, R + 1, 2, R + 1, Plank, paleDark);
    flight(y, 6, D0 + 4, 0, 1, 10, R + 11, 2, R + 11, Plank, paleDark);
    flight(y, -6, D1 - 3, 0, -1, 10, R + 21, 2, R + 21, Plank, paleDark);
    flight(y, 6, D0 + 4, 0, 1, 10, R + 31, 2, R + 31, Plank, paleDark);
    y.lantern(0, (D0 + D1) / 2, R + 8, .1f); y.lantern(0, (D0 + D1) / 2, R + 18, .1f); y.lantern(0, (D0 + D1) / 2, R + 28, .1f); y.lantern(0, (D0 + D1) / 2, R + 38, .1f);

    // ---- the court and the household -----------------------------------------------------------------------------
    const bool queenRules = (y.s.seed >> 4) & 1u;
    courtSpawn(y, Monarch, RaceHumanMale, -2, K0 + 4, F0 + 3, "The King", true);
    courtSpawn(y, Monarch, RaceHumanFemale, 2, K0 + 4, F0 + 3, "The Queen", true);
    (void)queenRules;
    courtSpawn(y, Courtier, RaceHumanMale, 5, K0 + 8, F0 + 1, "Lord Steward", true);
    courtSpawn(y, Courtier, RacePlumekinFemale, -5, K0 + 8, F0 + 1, "Court Wizard", true);
    courtSpawn(y, Courtier, RaceElfFemale, 7, K0 + 17, F0 + 1, "Lady-in-Waiting", false);
    courtSpawn(y, Courtier, RaceVulpinMale, -5, K0 + 19, F0 + 1, "Court Jester", false);
    courtSpawn(y, Courtier, RaceHumanMale, 12, K1 - 12, F0 + 1, "Courtier", false);
    courtSpawn(y, Courtier, RaceTidekinFemale, -12, K1 - 16, F0 + 1, "Tide Envoy", false);
    courtSpawn(y, Courtier, RaceDwarfMale, 3, -30, F1 + 1, "Lord Chancellor", true);
    courtSpawn(y, Courtier, RaceElfMale, -10, -47, F1 + 1, "Royal Archivist", true);
    for (int sa : {-1, 1}) {
        for (int b : {K1 - 6, K1 - 14, K1 - 22}) courtSpawn(y, RoyalGuard, (b & 2) ? RaceHumanMale : RaceHumanFemale, sa * 4, b, F0 + 1, "Royal Guard", true);
        courtSpawn(y, RoyalGuard, sa > 0 ? RaceDwarfMale : RaceHumanMale, sa * 4, K1 + 4, F0 + 1, "Royal Guard", true);
        courtSpawn(y, RoyalGuard, sa > 0 ? RaceHumanFemale : RaceElfMale, sa * 7, 6, Ward + 1, "Royal Guard", true);
        courtSpawn(y, RoyalGuard, RaceHumanMale, sa * 5, 43, Ward + 1, "Gate Guard", true);
        courtSpawn(y, RoyalGuard, sa > 0 ? RaceOrcMale : RaceHumanMale, sa * 8, 66, 1, "Gate Guard", true);
        courtSpawn(y, RoyalGuard, RaceHumanMale, sa * 62, 30, Walk + 1, "Sentry", true);
        courtSpawn(y, RoyalGuard, RaceHumanFemale, sa * 30, RingK + 2, Walk + 1, "Sentry", true);
    }
    courtSpawn(y, RoyalGuard, RaceHumanMale, -24, 31, Ward + 1, "Knight Captain", true);
    courtSpawn(y, RoyalGuard, RaceLizardmanMale, -30, 36, Ward + 1, "Man-at-Arms", false);
    courtSpawn(y, RoyalGuard, RaceHumanFemale, -18, 36, Ward + 1, "Squire", false);
    courtSpawn(y, RoyalGuard, RaceElfFemale, -16, 31, Ward + 1, "Royal Archer", true);
    courtSpawn(y, Keeper, RaceDwarfMale, -30, 14, Ward + 1, "Royal Armourer", false);
    courtSpawn(y, Keeper, RaceDwarfMale, 40, 26, Ward + 1, "Stable Master", false);
    courtSpawn(y, Keeper, RaceBarkinFemale, 53, -30, Ward + 1, "Royal Gardener", false);
    courtSpawn(y, Keeper, RaceHumanFemale, 26, 22, Ward + 1, "Quartermaster", false);
    for (int b : {12, 20, 28, 36}) horse(y, 51, b, Ward + 1);
}
} // namespace grand
