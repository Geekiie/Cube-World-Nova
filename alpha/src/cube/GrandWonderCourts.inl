// Patch 731: the grand capital's lesser wonders (GrandWonders.inl has the great works and the shared
// helpers): the twenty-eight that stand in the pockets inside the city's blocks, from a caravanserai
// twenty-nine blocks across to a crier's rostrum of seven. Same rules: a pure function of the yard's frame
// and hash, the capital's cream stone and bright colours, people of its own in each.

namespace grand {

// A caravanserai: a walled court with an arcade of rooms round it and a tall portal, the caravans' camels
// and horses in the court about its well.
inline void caravanserai(const Yard &y, Rgb accent) {
    shell(y, -13, -11, 13, 11, 1, 7, 1, Peach);
    for (int a = -13; a <= 13; ++a) for (int b = -11; b <= 11; ++b) {
        const bool court = magnitude(a) <= 7 && magnitude(b) <= 5, outer = magnitude(a) == 13 || magnitude(b) == 11;
        if (!court) y.put(a, b, 8, Cream);
        if (outer) y.put(a, b, 9, ((a + b) & 1) ? Terracotta : Cream);
        if (court) y.put(a, b, 0, ((a + b) & 1) ? Sand : tint(Sand, -12), BlockGround);
        const bool inner = (magnitude(a) == 8 && magnitude(b) <= 6) || (magnitude(b) == 6 && magnitude(a) <= 8);
        if (!inner) continue;
        const int along = magnitude(a) == 8 ? b + 6 : a + 8;
        const bool pier = along % 3 == 0;
        for (int k = 1; k <= 7; ++k) if (pier || k >= 6) y.put(a, b, k, pier ? Cream : Peach);
    }
    for (int s : {-1, 1}) mass(y, s > 0 ? 3 : -4, 10, 1, s > 0 ? 4 : -3, 12, 11, Cream);
    mass(y, -4, 10, 10, 4, 12, 11, Cream);
    for (int a = -2; a <= 2; ++a) for (int b = 6; b <= 12; ++b) for (int k = 1; k <= 6; ++k) y.air(a, b, k);
    dome(y, 0, 11, 3, 12, Teal, Chalk); y.put(0, 11, 16, Gold);
    for (int a = -4; a <= 4; a += 2) y.put(a, 12, 9, accent);
    rim(y, 0, 0, 2, 1, Chalk); plate(y, 0, 0, 1, 1, Water, BlockWater);
    for (int a = -11; a <= 11; a += 4) if (magnitude(a) > 3) for (int b = 8; b <= 9; ++b) for (int da = 0; da <= 1; ++da)
        y.put(a + da, b, 0, ((a / 4) & 1) ? Rose : Indigo, BlockRoad);
    y.object(StaticObjectCrate, -5, 3, 1, 1.6f, 1.6f, 1.6f); y.object(StaticObjectBarrel, -6, 2, 1, 1.4f, 1.4f, 1.6f);
    y.object(StaticObjectCrate, 5, -3, 1, 1.6f, 1.6f, 1.6f); y.object(StaticObjectOpenCrate, 6, -2, 1, 1.6f, 1.6f, 1.2f);
    for (int s : {-1, 1}) { y.lantern(s * 9, 0, 5, .1f); y.lantern(0, s * 7, 5, .1f); lampPost(y, s * 5, 13, 1, 4); }
    penned(y, RaceCamel, -4, -2, -6, -4, 6, 4); penned(y, RaceCamel, 4, 2, -6, -4, 6, 4); penned(y, RaceHorse, 3, -3, -6, -4, 6, 4);
    y.person(RaceHumanMale, 2, 3, 1, "Caravan Master", true);
    y.person(RaceGoblinFemale, -5, -3, 1, "Camel Driver");
    y.person(RaceLizardmanMale, 10, -8, 1, "Far Trader");
    y.person(RaceOrcFemale, -10, 8, 1, "Caravan Guard");
}

// A hedge maze: thirty-six cells of clipped hedge, a different maze in every city, a king's statue in a
// court at its heart.
inline void hedgeMaze(const Yard &y, Rgb accent) {
    constexpr int N = 6;
    bool east[N][N], north[N][N], seen[N][N] = {};
    for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) east[i][j] = north[i][j] = true;
    int stack[N * N][2], depth = 0, step = 0;
    stack[depth][0] = 3; stack[depth][1] = 5; ++depth; seen[3][5] = true;
    while (depth) {
        const int i = stack[depth - 1][0], j = stack[depth - 1][1];
        int ways[4], n = 0;
        static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int w = 0; w < 4; ++w) {
            const int ni = i + d[w][0], nj = j + d[w][1];
            if (ni >= 0 && nj >= 0 && ni < N && nj < N && !seen[ni][nj]) ways[n++] = w;
        }
        if (!n) { --depth; continue; }
        const int w = ways[rnd(y, i * 7 + j, ++step, 0x6d) % unsigned(n)];
        const int ni = i + d[w][0], nj = j + d[w][1];
        if (w == 0) east[i][j] = false; else if (w == 1) east[ni][nj] = false; else if (w == 2) north[i][j] = false; else north[ni][nj] = false;
        seen[ni][nj] = true; stack[depth][0] = ni; stack[depth][1] = nj; ++depth;
    }
    east[2][2] = east[2][3] = north[2][2] = north[3][2] = false;   // the court at the heart
    for (int a = -12; a <= 12; ++a) for (int b = -12; b <= 12; ++b) {
        y.put(a, b, 0, ((a + b) & 1) ? Gravel2 : tint(Gravel2, -14), BlockRoad);
        const bool la = (a + 12) % 4 == 0, lb = (b + 12) % 4 == 0;
        if (!la && !lb) continue;
        const int i = (a + 12) / 4, j = (b + 12) / 4;
        bool hedge = la && lb;
        if (la && !lb) hedge = i == 0 || i == N || east[i - 1][j];
        if (lb && !la) hedge = j == 0 || (j == N ? i != 3 : north[i][j - 1]);
        if (!hedge) continue;
        for (int k = 1; k <= 3; ++k) y.put(a, b, k, tint(Hedge, int(rnd(y, a, b, k) % 5u) * 4 - 8), BlockLeaves);
        if (rnd(y, a, b, 0x68) % 17u == 0) y.put(a, b, 4, Rose, BlockLeaves);
    }
    statue(y, 0, 0, 1, Gold);
    y.object(StaticObjectBench, -2, 2, 1, 3.f, 1.f, 1.f, 0, -1); y.lantern(2, 2, 2, .1f);
    for (int s : {-1, 1}) { lampPost(y, s * 3, 13, 1, 4); y.put(s * 2, 12, 4, accent, BlockLeaves); }
    y.person(RaceBarkinMale, 1, 13, 1, "Maze Gardener", true);
    y.person(RaceHumanMale, -10, -10, 1, "Lost Gentleman");
    y.person(RaceGoblinFemale, 10, -6, 1, "Giggling Child");
}

// The menagerie: five railed pens with a shelter in each and a beast from far away in every one, round a
// little painted kiosk.
inline void menagerie(const Yard &y, Rgb accent) {
    static const int pens[5][4] = {{-12, -9, -6, -3}, {-3, -9, 3, -3}, {6, -9, 12, -3}, {-12, 1, -6, 7}, {6, 1, 12, 7}};
    static const int beasts[5] = {RaceMonkey, RaceAlpaca, RacePeacock, RaceTurtle, RaceRaccoon};
    for (int a = -13; a <= 13; ++a) for (int b = -10; b <= 10; ++b) y.put(a, b, 0, ((a + b) & 1) ? Gravel2 : tint(Gravel2, -14), BlockRoad);
    for (int i = 0; i < 5; ++i) {
        const int a0 = pens[i][0], b0 = pens[i][1], a1 = pens[i][2], b1 = pens[i][3];
        for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) {
            const bool edge = a == a0 || a == a1 || b == b0 || b == b1, post = (a == a0 || a == a1) && (b == b0 || b == b1);
            if (!edge) { y.put(a, b, 0, i == 3 ? Sand : y.grass(a, b), i == 3 ? BlockGround : BlockGrass); }
            else { y.put(a, b, 1, CreamDark); for (int k = 2; k <= 4; ++k) if (post || ((a + b) & 1) == 0 || k == 4) y.put(a, b, k, post ? Chalk : k == 4 ? Gold : Bronze); }
            if (b <= b0 + 2 && !edge) y.put(a, b, 5, ((a + b) & 1) ? Teal : tint(Teal, -20));
        }
        if (i == 3) { y.put(a0 + 2, b0 + 4, 0, Water, BlockWater); y.put(a0 + 3, b0 + 4, 0, Water, BlockWater); }
        if (i == 0) { for (int k = 1; k <= 4; ++k) y.put(a0 + 3, b0 + 4, k, DarkWood); y.put(a0 + 2, b0 + 4, 4, DarkWood); y.put(a0 + 4, b0 + 4, 3, DarkWood); }
        penned(y, beasts[i], (a0 + a1) / 2, (b0 + b1) / 2 + 1, a0 + 1, b0 + 1, a1 - 1, b1 - 1);
        if (i < 3 || i == 4) penned(y, beasts[i], (a0 + a1) / 2 + 1, (b0 + b1) / 2 - 1, a0 + 1, b0 + 1, a1 - 1, b1 - 1);
    }
    for (int s : {-1, 1}) for (int t : {-1, 1}) column(y, s * 2, 4 + t * 2, 1, 4, Chalk, Gold);
    plate(y, 0, 4, 3, 5, Rose); plate(y, 0, 4, 2, 6, Chalk); plate(y, 0, 4, 1, 7, Rose); y.put(0, 4, 8, Gold);
    y.put(0, 4, 1, Plank); y.put(0, 4, 2, ware(y, 0, 4));
    for (int a = -4; a <= 4; a += 2) { y.flowers(a, 9, 1); y.put(a, 10, 1, Hedge, BlockLeaves); }
    for (int s : {-1, 1}) { lampPost(y, s * 4, 0, 1, 4); banner(y, s * 2, 2, 4, 3, accent); }
    y.person(RaceOrcMale, 2, 0, 1, "Beast Keeper");
    y.person(RaceGoblinMale, -2, 8, 1, "Delighted Child");
    y.person(RaceHumanFemale, 3, 8, 1, "Sketching Naturalist", true);
}

// The grand fountain: three bowls one over another and a gilded figure, the water falling from each to
// the next and into a wide basin of blue tile.
inline void grandFountain(const Yard &y, Rgb accent) {
    for (int a = -9; a <= 9; ++a) for (int b = -9; b <= 9; ++b) if (inRound(a, b, 9)) {
        y.put(a, b, 0, ((a + b) & 1) ? Teal : Azure);
        y.put(a, b, 1, Water, BlockWater);
    }
    band(y, 0, 0, 10, 9, 1, Chalk); band(y, 0, 0, 10, 9, 0, Chalk);
    for (int k = 1; k <= 4; ++k) plate(y, 0, 0, 2, k, k == 4 ? Chalk : Cream);
    plate(y, 0, 0, 5, 5, Chalk); band(y, 0, 0, 5, 4, 6, Chalk); plate(y, 0, 0, 4, 6, Water, BlockWater);
    for (int k = 6; k <= 8; ++k) plate(y, 0, 0, 1, k, Cream);
    plate(y, 0, 0, 2, 9, Chalk); rim(y, 0, 0, 2, 10, Chalk); plate(y, 0, 0, 1, 10, Water, BlockWater);
    for (int k = 10; k <= 13; ++k) y.put(0, 0, k, Gold);
    y.put(-1, 0, 12, Gold); y.put(1, 0, 12, Gold); y.put(0, 0, 14, accent, Lit);
    static const int falls[8][2] = {{6, 0}, {-6, 0}, {0, 6}, {0, -6}, {4, 4}, {-4, 4}, {4, -4}, {-4, -4}};
    for (const auto &f : falls) for (int k = 2; k <= 5; ++k) y.put(f[0], f[1], k, Water, BlockWater);
    for (int s : {-1, 1}) { for (int k = 7; k <= 9; ++k) { y.put(s * 3, 0, k, Water, BlockWater); y.put(0, s * 3, k, Water, BlockWater); } }
    for (int s : {-1, 1}) for (int t : {-1, 1}) {
        lampPost(y, s * 10, t * 10, 1, 4);
        for (int da = 0; da <= 1; ++da) for (int db = 0; db <= 1; ++db) { y.put(s * (8 + da), t * (8 + db), 0, y.grass(da, db), BlockGrass); y.flowers(s * (8 + da), t * (8 + db), 1); }
    }
    y.object(StaticObjectBench, 0, 11, 1, 3.f, 1.f, 1.f, 0, -1); y.object(StaticObjectBench, 0, -11, 1, 3.f, 1.f, 1.f, 0, 1);
    y.lantern(0, 0, 16, .2f);
    y.person(RaceHumanFemale, 6, 10, 1, "Flower Girl");
    y.person(RaceDwarfMale, -6, 11, 1, "Old Storyteller", true);
    y.person(RaceFrogmanFemale, -10, 3, 1, "Coin Fisher");
}

// The brewhall: a timbered alehouse, three great casks in their cradles beside it, a copper still, hop
// poles along its front and benches under them.
inline void brewhall(const Yard &y, Rgb accent) {
    lodge(y, -10, -8, 3, 5, 0, 6, Peach, DarkWood, accent, 3, true);
    for (int a = -8; a <= -2; ++a) { y.put(a, -4, 1, Plank); if ((a & 1) == 0) y.put(a, -4, 2, Copper); }
    y.object(StaticObjectBarrel, -9, -6, 1, 1.4f, 1.4f, 1.6f); y.object(StaticObjectBarrel, -7, -6, 1, 1.4f, 1.4f, 1.6f);
    y.lantern(-3, 0, 5, .12f);
    for (int bc : {-5, 0, 5}) {
        for (int a = 5; a <= 10; ++a) for (int db = -2; db <= 2; ++db) for (int dk = -2; dk <= 2; ++dk) {
            if (db * db + dk * dk > 5) continue;
            const bool head = a == 5 || a == 10;
            y.put(a, bc + db, 3 + dk, head ? (db == 0 && dk == 0 ? Copper : Cut) : (a == 6 || a == 9) ? Iron : Rgb(150, 104, 60));
        }
        y.put(6, bc - 1, 1, DarkWood); y.put(6, bc + 1, 1, DarkWood); y.put(9, bc - 1, 1, DarkWood); y.put(9, bc + 1, 1, DarkWood);
    }
    drum(y, 7, 8, 1, 1, 4, Copper); y.put(7, 8, 5, Copper); y.put(7, 8, 6, tint(Copper, 30)); y.put(8, 8, 6, Copper); y.put(9, 8, 5, Copper);
    for (int a = -10; a <= 2; a += 3) {
        for (int k = 1; k <= 5; ++k) y.put(a, 8, k, DarkWood);
        for (int k = 2; k <= 5; ++k) y.put(a + ((k & 1) ? 1 : -1), 8, k, tint(Leaf, int(rnd(y, a, k, 1) % 4u) * 6), BlockLeaves);
    }
    y.object(StaticObjectTable, -6, 7, 1, 2.f, 2.f, 1.f); y.object(StaticObjectStool, -8, 7, 1, 1.f, 1.f, 1.f); y.object(StaticObjectStool, -4, 7, 1, 1.f, 1.f, 1.f);
    y.object(StaticObjectTable, 1, 7, 1, 2.f, 2.f, 1.f); y.object(StaticObjectStool, 3, 7, 1, 1.f, 1.f, 1.f);
    banner(y, -3, 6, 6, 3, accent);
    y.person(RaceDwarfMale, -5, -6, 1, "Brewmaster", true);
    y.person(RaceHumanFemale, -1, 7, 1, "Tapster");
    y.person(RaceOrcMale, -6, 9, 1, "Merry Patron");
    y.person(RaceGoblinMale, 2, 9, 1, "Singing Patron");
}

// A stepwell: steps of cream and peach stone down on all four sides to a square of cool water, a little
// domed kiosk at each corner of its rim.
inline void stepwell(const Yard &y, Rgb accent) {
    (void)accent;
    for (int a = -9; a <= 9; ++a) for (int b = -9; b <= 9; ++b) {
        const int d = (std::min)(7, (std::max)(0, (std::min)(9 - magnitude(a), 9 - magnitude(b))));
        if (d == 0) { y.put(a, b, 0, Chalk, BlockRoad); continue; }
        for (int k = -d + 1; k <= 0; ++k) y.air(a, b, k);
        if (d == 7) { y.put(a, b, -8, ((a + b) & 1) ? Teal : Azure); y.put(a, b, -7, Water, BlockWater); y.put(a, b, -6, Water, BlockWater); }
        else y.put(a, b, -d, (d & 1) ? Cream : Peach);
    }
    for (int s : {-1, 1}) for (int t : {-1, 1}) {
        for (int da : {-1, 1}) for (int db : {-1, 1}) for (int k = 1; k <= 3; ++k) y.put(s * 9 + da, t * 9 + db, k, Chalk);
        for (int da = -1; da <= 1; ++da) for (int db = -1; db <= 1; ++db) y.put(s * 9 + da, t * 9 + db, 4, Terracotta);
        y.put(s * 9, t * 9, 5, Teal); y.put(s * 9, t * 9, 6, Gold);
        y.lantern(s * 5, t * 5, -3, .1f);
    }
    y.lantern(0, 0, -4, .16f);
    y.person(RaceHumanFemale, 6, 9, 1, "Water Bearer");
    y.person(RaceTidekinMale, 0, 4, -4, "Well Bather", true);
}

// A mosaic court: a round floor in five colours with a star at its heart, eight free columns about it and
// a crystal burning on a plinth.
inline void mosaicCourt(const Yard &y, Rgb accent) {
    for (int a = -9; a <= 9; ++a) for (int b = -9; b <= 9; ++b) {
        if (!inRound(a, b, 9)) continue;
        const int s = a * a + b * b, m = (std::max)(magnitude(a), magnitude(b)), n = (std::min)(magnitude(a), magnitude(b));
        const int sector = int(std::floor((std::atan2(float(b), float(a)) + 3.1415927f) * 2.5465f));
        Rgb col = ((a + b) & 1) ? Chalk : Cream;
        if (s <= 3) col = Sun; else if (s <= 12) col = Azure;
        else if (n <= 1 && m <= 7) col = Brick;
        else if (magnitude(magnitude(a) - magnitude(b)) <= 1 && m <= 5) col = Teal;
        else if (s >= 58) col = (sector & 1) ? Sun : accent;
        y.put(a, b, 0, col, BlockRoad);
    }
    for (int i = 0; i < 8; ++i) {
        const float t = float(i) * .7853982f + .3926991f;
        const int a = int(std::lround(std::cos(t) * 9.2f)), b = int(std::lround(std::sin(t) * 9.2f));
        column(y, a, b, 1, 7, Chalk, Gold); y.put(a, b, 8, i & 1 ? accent : Sun);
    }
    plate(y, 0, 0, 1, 1, Chalk);
    y.put(0, 0, 2, RuneDeep, Lit); y.put(0, 0, 3, Rune, Lit); y.put(0, 0, 4, Rune, Lit); y.put(0, 0, 5, RuneDeep, Lit);
    y.lantern(0, 0, 6, .18f);
    y.object(StaticObjectBench, 6, 0, 1, 3.f, 1.f, 1.f, -1, 0); y.object(StaticObjectBench, -6, 0, 1, 3.f, 1.f, 1.f, 1, 0);
    y.person(RaceElfFemale, 4, 3, 1, "Mosaic Artist", true);
    y.person(RaceHumanMale, -4, 6, 1, "Sightseer");
}

// A training yard: a roped ring of sand, the dummies and the butts, a rack of blades, and the weapons
// master with whoever came to learn.
inline void trainingYard(const Yard &y, Rgb accent) {
    for (int a = -10; a <= 10; ++a) for (int b = -8; b <= 8; ++b) {
        const float e = float(a * a) / 81.f + float(b * b) / 36.f;
        if (e <= 1.f) y.put(a, b, 0, ((a + b) & 1) ? Sand : tint(Sand, -12), BlockGround);
        if (e > .84f && e <= 1.16f && !(b > 0 && magnitude(a) <= 1)) {
            if (((a * 3 + b) % 3 + 3) % 3 == 0) { y.put(a, b, 1, DarkWood); y.put(a, b, 2, DarkWood); } else y.put(a, b, 2, Cloth);
        }
    }
    dummy(y, -5, 0); dummy(y, 0, -3); dummy(y, 5, 0);
    for (int a = -4; a <= 4; ++a) { y.put(a, -8, 1, a % 2 ? Steel : DarkWood); y.put(a, -8, 2, a % 2 ? Steel : DarkWood); y.put(a, -8, 3, DarkWood); }
    for (int s : {-1, 1}) {
        for (int db = -1; db <= 1; ++db) for (int dk = 1; dk <= 3; ++dk) y.put(s * 10, -6 + db, dk, db == 0 && dk == 2 ? Cloth : (db == 0 || dk == 2) ? Chalk : Hay);
        standard(y, s * 9, 7, 1, 10, -s, 0, accent, 4, 3);
        y.object(StaticObjectBench, s * 8, 8, 1, 3.f, 1.f, 1.f, 0, -1);
    }
    courtSpawn(y, Guard, RaceOrcFemale, 0, 1, 1, "Weapons Master", true);
    courtSpawn(y, Guard, RaceHumanMale, -3, 2, 1, "Sparring Recruit", false);
    courtSpawn(y, Guard, RaceElfFemale, 3, 2, 1, "Sparring Recruit", false);
    y.person(RaceGoblinMale, 6, 8, 1, "Wagering Onlooker");
}

// The spice market: six striped stalls, a different colour to each, bowls of spice and dye heaped on
// every counter and rugs down the aisle between.
inline void spiceMarket(const Yard &y, Rgb accent) {
    static const Rgb cloths[6] = {Brick, Azure, Saffron, Teal, Violet, Rose};
    static const Rgb heaps[6][2] = {{Rgb(226, 70, 40), Sun}, {Indigo, Rgb(120, 190, 240)}, {Saffron, Rgb(250, 220, 110)},
                                    {Leaf, Rgb(180, 214, 90)}, {Violet, Rose}, {Terracotta, Rgb(120, 74, 44)}};
    for (int a = -10; a <= 10; ++a) for (int b = -1; b <= 1; ++b)
        y.put(a, b, 0, (a + 10) % 7 == 6 ? Flag : b == 0 ? (((a + 10) / 7) & 1 ? Rose : Indigo) : Gold, BlockRoad);
    for (int i = 0; i < 6; ++i) {
        const int ca = -7 + (i % 3) * 7, cb = i < 3 ? -5 : 5, face = i < 3 ? 1 : -1;
        const Rgb cloth = i == 0 ? accent : cloths[i];
        for (int s : {-2, 2}) for (int t : {-1, 1}) for (int k = 1; k <= 3; ++k) y.put(ca + s, cb + t, k, DarkWood);
        for (int da = -3; da <= 3; ++da) for (int db = -2; db <= 2; ++db) {
            y.put(ca + da, cb + db, 4, (da & 1) ? cloth : Chalk);
            if (db == face * 2) y.put(ca + da, cb + db, 3, (da & 1) ? cloth : Chalk);
        }
        for (int da = -2; da <= 2; ++da) { y.put(ca + da, cb + face, 1, Plank); if (magnitude(da) < 2) y.put(ca + da, cb + face, 2, heaps[i][da & 1]); }
        y.put(ca - 2, cb - face * 2, 1, Cut); y.put(ca - 2, cb - face * 2, 2, heaps[i][0]); y.put(ca + 2, cb - face * 2, 1, Cut);
        y.lantern(ca, cb, 3, .09f);
    }
    static const char *names[] = {"Spice Seller", "Dye Trader", "Tea Merchant", "Herb Wife", "Perfumer", "Incense Maker"};
    static const int races[] = {RaceLizardmanFemale, RaceHumanMale, RaceElfMale, RaceBarkinFemale, RaceVulpinFemale, RaceGoblinMale};
    for (int i = 0; i < 6; ++i) y.person(races[i], -7 + (i % 3) * 7, i < 3 ? -5 : 5, 1, names[i], true);
}

// The treasury: a squat house of thick stone banded in gold under a gilded dome, a pillared porch, iron
// doors, and the kingdom's coin heaped behind a counter.
inline void treasury(const Yard &y, Rgb accent) {
    (void)accent;
    shell(y, -8, -7, 8, 4, 1, 9, 2, CreamDark);
    for (int a = -8; a <= 8; ++a) for (int b = -7; b <= 4; ++b) {
        const bool edge = magnitude(a) == 8 || b == -7 || b == 4;
        if (edge) { y.put(a, b, 7, Sun); if ((a + b + 40) % 4 == 0 && b < 4) { y.put(a, b, 4, Night); y.put(a, b, 5, Iron); } }
        y.put(a, b, 10, Cream);
    }
    dome(y, 0, -1, 5, 11, Sun, Gold); y.put(0, -1, 17, Gold);
    for (int a : {-6, -2, 2, 6}) column(y, a, 6, 1, 8, Chalk, Gold);
    mass(y, -7, 5, 9, 7, 7, 10, Cream);
    for (int a = -1; a <= 1; ++a) for (int b = 3; b <= 4; ++b) for (int k = 1; k <= 5; ++k) y.air(a, b, k);
    for (int s : {-1, 1}) for (int k = 1; k <= 5; ++k) y.put(s * 2, 5, k, Iron);
    for (int s : {-1, 1}) {
        for (int i = 0; i < 3; ++i) for (int da = 0; da <= 2 - i; ++da) for (int db = 0; db <= 2 - i; ++db) y.put(s * (5 - da), -4 + db, 1 + i, Gold);
        y.put(s * 5, 1, 1, DarkWood); y.put(s * 5, 1, 2, Gold); y.put(s * 4, 1, 1, DarkWood);
    }
    for (int a = -3; a <= 3; ++a) y.put(a, 0, 1, Plank);
    y.put(-2, 0, 2, Gold); y.put(2, 0, 2, Steel);
    y.lantern(0, -2, 8, .14f);
    courtSpawn(y, Guard, RaceHumanMale, -3, 7, 1, "Vault Guard", true);
    courtSpawn(y, Guard, RaceDwarfFemale, 3, 7, 1, "Vault Guard", true);
    y.person(RaceGoblinMale, 0, -2, 1, "Royal Treasurer", true);
    y.person(RaceDwarfMale, -3, -3, 1, "Coin Counter");
}

// The moon shrine: eight white columns round a pool on a raised floor, a pale dome over them and the
// crescent on its head; a light hangs over the water.
inline void moonShrine(const Yard &y, Rgb accent) {
    (void)accent;
    const Rgb moon(182, 200, 240), silver(226, 232, 246);
    plate(y, 0, 0, 9, 0, CreamDark, BlockRoad);
    plate(y, 0, 0, 8, 1, Chalk);
    band(y, 0, 0, 4, 3, 1, Azure); plate(y, 0, 0, 3, 1, Water, BlockWater);
    for (int i = 0; i < 8; ++i) {
        const float t = float(i) * .7853982f + .3926991f;
        column(y, int(std::lround(std::cos(t) * 7.f)), int(std::lround(std::sin(t) * 7.f)), 2, 9, Chalk, silver);
    }
    band(y, 0, 0, 8, 6, 10, Chalk); band(y, 0, 0, 8, 6, 11, silver);
    for (int a = -8; a <= 8; ++a) for (int b = -8; b <= 8; ++b) for (int dk = 0; dk <= 8; ++dk) {
        const int s = a * a + b * b + dk * dk;
        if (s > 72 || s <= 56) continue;
        y.put(a, b, 12 + dk, rnd(y, a, b, dk) % 13u == 0 ? Chalk : tint(moon, int(rnd(y, a, dk, b) % 3u) * 5));
    }
    for (int da = -3; da <= 3; ++da) for (int dk = -3; dk <= 3; ++dk) {
        const int s = da * da + dk * dk, t = (da - 2) * (da - 2) + (dk - 1) * (dk - 1);
        if (s <= 10 && t > 7) y.put(da, 0, 25 + dk, silver, Lit);
    }
    y.put(0, 0, 21, silver);
    ball(y, 0, 0, 5, 1, Lit, false, [&](int, int, int) { return Rune; });
    y.lantern(0, 0, 7, .2f);
    for (int s : {-1, 1}) { y.put(s * 2, 8, 1, CreamDark); y.lantern(s * 5, 5, 3, .08f); }
    y.person(RaceElfFemale, 5, 0, 2, "Moonkeeper", true);
    y.person(RaceHumanMale, -4, 5, 2, "Quiet Pilgrim");
}

// The giant windmill: a stone tower thirty-four blocks tall under a painted cap, a walk round its waist,
// and four sails that sweep over the roofs.
inline void giantWindmill(const Yard &y, Rgb accent) {
    for (int k = 1; k <= 34; ++k) {
        const int r = k <= 8 ? 6 : k <= 22 ? 5 : 4;
        for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b) {
            if (!inRound(a, b, r)) continue;
            const bool edge = !inRound(a + 1, b, r) || !inRound(a - 1, b, r) || !inRound(a, b + 1, r) || !inRound(a, b - 1, r);
            if (edge) stone(y, a, b, k, k == 8 || k == 22 ? CreamDark : Cream); else if (k % 9 == 0) y.put(a, b, k, Plank); else y.air(a, b, k);
        }
    }
    band(y, 0, 0, 8, 5, 9, Plank);
    for (int a = -8; a <= 8; ++a) for (int b = -8; b <= 8; ++b) if (inRound(a, b, 8) && !inRound(a, b, 7) && ((a + b) & 1) == 0) y.put(a, b, 10, DarkWood);
    for (int a = -1; a <= 1; ++a) for (int k = 1; k <= 4; ++k) { y.air(a, 6, k); y.air(a, 5, k); }
    for (int k : {14, 26}) for (int s : {-1, 1}) { y.put(s * (k < 22 ? 5 : 4), 0, k, Night); y.put(s * (k < 22 ? 5 : 4), 0, k + 1, Night); }
    dome(y, 0, 0, 5, 35, accent, tint(accent, -30)); y.put(0, 0, 41, Gold);
    for (int b = 4; b <= 7; ++b) y.put(0, b, 32, DarkWood);
    y.put(0, 7, 32, Gold);
    static const int dirs[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
    for (const auto &d : dirs) for (int i = 1; i <= 10; ++i) {
        y.put(i * d[0], 7, 32 + i * d[1], DarkWood);
        if (i >= 3) for (int w = 1; w <= 2; ++w) y.put(i * d[0] - w * d[1], 7, 32 + i * d[1] + w * d[0], i % 3 == 0 ? Cut : Chalk);
    }
    y.object(StaticObjectCrate, 4, 7, 1, 1.6f, 1.6f, 1.6f); y.put(-4, 7, 1, Cut); y.put(-5, 7, 1, Cut); y.put(-4, 7, 2, Cut);
    y.lantern(0, 0, 7, .12f); y.lantern(2, 7, 4, .09f);
    y.person(RaceHumanMale, 3, 8, 1, "Master Miller");
    y.person(RaceDwarfFemale, -3, 8, 1, "Flour Carter");
}

// A crystal grotto: dark rock with veins of light in it, and out of it the crystals, blue and violet and
// rose and green, the tallest sixteen blocks, each burning with its own colour.
inline void crystalGrotto(const Yard &y, Rgb accent) {
    (void)accent;
    const Rgb rock(88, 94, 130);
    static const Rgb hues[4][2] = {{Rgb(90, 200, 250), Rgb(190, 240, 255)}, {Rgb(176, 120, 250), Rgb(226, 196, 255)},
                                   {Rgb(250, 130, 196), Rgb(255, 206, 232)}, {Rgb(110, 240, 180), Rgb(200, 255, 226)}};
    for (int a = -9; a <= 9; ++a) for (int b = -9; b <= 9; ++b) if (inRound(a, b, 9)) {
        const unsigned h = rnd(y, a, b, 0x67);
        if (h % 13u == 0) y.put(a, b, 0, Rune, Lit); else y.put(a, b, 0, tint(rock, int(h % 5u) * 4 - 8), BlockRock);
        if (!inRound(a, b, 7) && (h >> 8) % 3u) { y.put(a, b, 1, tint(rock, int(h % 7u) * 3)); if ((h >> 12) % 3u == 0) y.put(a, b, 2, tint(rock, 10)); }
    }
    auto crystal = [&](int a, int b, int h, int la, int lb, int n) {
        for (int i = 0; i <= h; ++i) {
            const int ca = a + i * la / 7, cb = b + i * lb / 7;
            const Rgb col = i >= h - 1 ? hues[n][1] : hues[n][0];
            y.put(ca, cb, 1 + i, col, Lit);
            if (h > 5 && i < h * 2 / 3) { y.put(ca + 1, cb, 1 + i, col, Lit); y.put(ca, cb + 1, 1 + i, hues[n][0], Lit); if (h > 10 && i < h / 3) y.put(ca + 1, cb + 1, 1 + i, col, Lit); }
        }
    };
    crystal(0, 0, 16, 1, 1, 0);
    for (int i = 0; i < 13; ++i) {
        const unsigned h = rnd(y, i, 7, 0x63);
        const float t = float(i) * 2.4f, d = 2.5f + float(h % 5u);
        crystal(int(std::cos(t) * d), int(std::sin(t) * d), 3 + int((h >> 4) % 7u), int((h >> 8) % 5u) - 2, int((h >> 12) % 5u) - 2, (i + 1) % 4);
    }
    for (int a = 3; a <= 5; ++a) for (int b = -5; b <= -3; ++b) if (inRound(a - 4, b + 4, 1)) { y.put(a, b, -1, Rune, Lit); y.put(a, b, 0, Water, BlockWater); }
    y.lantern(0, 0, 19, .24f); y.lantern(-5, 4, 3, .1f); y.lantern(5, -2, 3, .1f);
    y.person(RaceElfFemale, 2, 7, 1, "Crystal Singer", true);
    y.person(RaceDwarfMale, -6, 5, 1, "Gem Cutter");
}

// A chess court: a board sixteen blocks square with its pieces left mid-game, white against the city's colour.
inline void chessCourt(const Yard &y, Rgb accent) {
    const Rgb dark(62, 66, 100);
    for (int a = -8; a <= 7; ++a) for (int b = -8; b <= 7; ++b) y.put(a, b, 0, (((a + 8) / 2 + (b + 8) / 2) & 1) ? Chalk : dark, BlockRoad);
    // p pawn, r rook, n knight, b bishop, q queen, k king; capitals are the city's side.
    static const char *board[8] = {"r.b.k..r", "ppp..ppp", "..n.p...", "...p....", "..B.P.q.", "..N..N..", "PPPP.PPP", "R..QK..R"};
    for (int j = 0; j < 8; ++j) for (int i = 0; i < 8; ++i) {
        const char ch = board[j][i];
        if (ch == '.') continue;
        const bool own = ch >= 'A' && ch <= 'Z';
        const char kind = own ? char(ch + 32) : ch;
        const Rgb body = own ? accent : Chalk, trim = own ? tint(accent, -34) : CreamDark;
        const int a = -8 + 2 * i, b = -8 + 2 * j, face = own ? -1 : 1;
        const int h = kind == 'p' ? 2 : kind == 'r' ? 5 : kind == 'n' ? 4 : kind == 'b' ? 5 : kind == 'q' ? 6 : 7;
        for (int da = 0; da <= 1; ++da) for (int db = 0; db <= 1; ++db) for (int k = 1; k <= h; ++k) y.put(a + da, b + db, k, k == 1 ? trim : body);
        if (kind == 'p') { y.put(a, b, 3, body); y.put(a + 1, b + 1, 3, body); }
        else if (kind == 'r') { y.put(a, b, 6, trim); y.put(a + 1, b + 1, 6, trim); }
        else if (kind == 'n') { const int fb = face > 0 ? b + 1 : b; y.put(a, fb, 5, body); y.put(a + 1, fb, 5, body); y.put(a, fb, 6, body); y.put(a, fb + face, 5, trim); }
        else if (kind == 'b') { y.put(a, b, 6, body); y.put(a, b, 7, Gold); }
        else if (kind == 'q') { y.put(a, b, 7, Gold); y.put(a + 1, b + 1, 7, Gold); }
        else { for (int da = 0; da <= 1; ++da) for (int db = 0; db <= 1; ++db) y.put(a + da, b + db, 8, Gold); y.put(a, b, 9, Gold); }
    }
    y.object(StaticObjectBench, 8, -3, 1, 3.f, 1.f, 1.f, -1, 0);
    y.person(RacePlumekinMale, 8, 0, 1, "Chess Master", true);
    y.person(RaceHumanFemale, 8, 4, 1, "Challenger", true);
}

// A balloon field: a painted balloon riding at its tethers over a launching stage, its basket twenty
// blocks up, the burner lit.
inline void balloonField(const Yard &y, Rgb accent) {
    const Rgb second = partner(accent);
    turfDisc(y, 8);
    mass(y, -2, -2, 1, 2, 2, 1, Plank);
    for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) { y.put(a, b, 20, Cut); if (a || b) y.put(a, b, 21, ((a + b) & 1) ? Hay : Cut); }
    for (int s : {-1, 1}) for (int t : {-1, 1}) {
        line(y, s, t, 22, s * 3, t * 3, 27, Rope);
        line(y, s, t, 20, s * 7, t * 7, 1, Rope);
        y.put(s * 7, t * 7, 1, DarkWood); y.put(s * 7, t * 7, 2, s * t > 0 ? accent : second);
    }
    y.put(0, 0, 24, FireGlow, Lit); y.put(0, 0, 25, FireTip, Lit);
    for (int dk = 0; dk <= 18; ++dk) {
        const float rr = dk < 9 ? 3.f + 5.f * float(dk) / 9.f : 8.f * std::sqrt((std::max)(0.f, 1.f - float((dk - 9) * (dk - 9)) / 90.f));
        const int R = int(rr + .5f);
        for (int a = -R; a <= R; ++a) for (int b = -R; b <= R; ++b) {
            const float d = std::sqrt(float(a * a + b * b));
            if (d > rr + .4f || (d < rr - 1.2f && dk < 17)) continue;
            const int gore = int(std::floor((std::atan2(float(b), float(a)) + 3.1415927f) * 1.9099f));
            y.put(a, b, 27 + dk, dk >= 17 ? Gold : dk == 9 ? Chalk : gore % 3 == 0 ? accent : gore % 3 == 1 ? Sun : second);
        }
    }
    y.lantern(0, 0, 23, .22f);
    y.object(StaticObjectCrate, 4, -3, 1, 1.6f, 1.6f, 1.6f); y.put(-4, -3, 1, Cut); y.put(-4, -4, 1, Cut);
    y.person(RaceGoblinFemale, 3, 3, 1, "Balloonist");
    y.person(RaceHumanMale, -4, 5, 1, "Ground Crew");
}

// The Great Beacon: a tower fifty blocks tall painted in a winding stripe, a stair within, a railed walk
// at its head and the lamp room over it, seen from every street.
inline void greatBeacon(const Yard &y, Rgb accent) {
    drum(y, 0, 0, 6, 1, 6, CreamDark);
    band(y, 0, 0, 6, 4, 7, CreamDark);
    for (int k = 7; k <= 40; ++k) for (int a = -4; a <= 4; ++a) for (int b = -4; b <= 4; ++b) {
        if (!inRound(a, b, 4)) continue;
        const bool edge = !inRound(a + 1, b, 4) || !inRound(a - 1, b, 4) || !inRound(a, b + 1, 4) || !inRound(a, b - 1, 4);
        if (!edge) { y.air(a, b, k); continue; }
        const int sector = int(std::floor((std::atan2(float(b), float(a)) + 3.1415927f) * 1.2732f));
        y.put(a, b, k, ((k / 3 + sector) % 4 + 4) % 4 < 2 ? accent : Chalk);
    }
    for (int a = -1; a <= 1; ++a) for (int b = 4; b <= 7; ++b) for (int k = 1; k <= 4; ++k) y.air(a, b, k);
    for (int k = 1; k <= 41; ++k) y.put(0, 0, k, Chalk);
    const float head = spiral(y, 0, 0, 1.2f, 3.2f, 1, 40, Plank);
    landing(y, 0, 0, 3, 41, Plank, 1.2f, 3.2f, head);
    band(y, 0, 0, 6, 3, 41, CreamDark);
    for (int a = -6; a <= 6; ++a) for (int b = -6; b <= 6; ++b) if (inRound(a, b, 6) && !inRound(a, b, 5)) { y.put(a, b, 42, Iron); if (((a + b) & 1) == 0) y.put(a, b, 43, Iron); }
    for (int k = 42; k <= 46; ++k) rim(y, 0, 0, 3, k, k == 46 ? Chalk : Glass);
    for (int k = 42; k <= 45; ++k) y.put(0, 0, k, k == 42 ? Iron : k == 45 ? FireTip : FireGlow, k == 42 ? BlockBuilding : Lit);
    for (int k = 42; k <= 44; ++k) y.air(0, 3, k);
    cone(y, 0, 0, 4, 47, accent);
    y.lantern(0, 0, 46, .4f);
    for (int s : {-1, 1}) lampPost(y, s * 3, 7, 1, 3);
    y.person(RaceHumanMale, 3, 6, 1, "Beacon Keeper");
}

// A raven roost: a slim tower with a timbered loft jutting over it, a door for every bird, where the
// city's messages come and go.
inline void ravenRoost(const Yard &y, Rgb accent) {
    shell(y, -2, -2, 2, 2, 1, 14, 1, Cream);
    for (int k = 1; k <= 3; ++k) y.air(0, 2, k);
    for (int k : {6, 11}) { y.put(0, 2, k, Night); y.put(2, 0, k, Night); y.put(-2, 0, k, Night); }
    mass(y, -3, -3, 15, 3, 3, 15, Plank);
    for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) {
        if (magnitude(a) != 3 && magnitude(b) != 3) continue;
        const bool post = (magnitude(a) == 3 && magnitude(b) == 3) || a == 0 || b == 0;
        for (int k = 16; k <= 19; ++k) y.put(a, b, k, post ? DarkWood : ((k + a + b) & 1) && k < 19 ? Night : Plaster);
    }
    pyramid(y, -4, -4, 4, 4, 20, accent, Gold);
    for (int s : {-1, 1}) { y.put(s * 4, 0, 17, DarkWood); y.put(0, s * 4, 17, DarkWood); }
    y.lantern(0, 3, 5, .09f);
    y.animal(RaceCrow, 3, 4); y.animal(RaceCrow, -3, 4);
    y.person(RacePlumekinMale, 2, 4, 1, "Raven Master");
}

// A cistern: a tank of green copper on four stone legs, its pipe down to a trough the ward drinks from.
inline void cistern(const Yard &y, Rgb accent) {
    for (int s : {-1, 1}) for (int t : {-1, 1}) mass(y, s > 0 ? 3 : -4, t > 0 ? 3 : -4, 1, s > 0 ? 4 : -3, t > 0 ? 4 : -3, 13, Cream);
    for (int a = -4; a <= 4; ++a) for (int b = -4; b <= 4; ++b) if (magnitude(a) >= 3 || magnitude(b) >= 3) for (int k = 11; k <= 13; ++k)
        if (k == 13 || magnitude(a) >= 3 + (13 - k) / 2 || magnitude(b) >= 3 + (13 - k) / 2) stone(y, a, b, k, Cream);
    plate(y, 0, 0, 6, 14, DarkWood);
    for (int k = 15; k <= 23; ++k) rim(y, 0, 0, 6, k, k == 15 || k == 19 || k == 23 ? Copper : tint(Patina, int(rnd(y, k, 0, 1) % 3u) * 5));
    plate(y, 0, 0, 5, 22, Water, BlockWater);
    cone(y, 0, 0, 6, 24, accent, false);
    for (int k = 1; k <= 13; ++k) y.put(0, 0, k, Iron);
    for (int k = 1; k <= 14; ++k) y.put(5, 0, k, (k & 1) ? DarkWood : Plank);
    for (int a = -1; a <= 1; ++a) for (int b = 1; b <= 3; ++b) { if (a == 0 && b == 2) y.put(a, b, 1, Water, BlockWater); else y.put(a, b, 1, Chalk); }
    y.lantern(0, 5, 4, .1f);
    y.person(RaceTidekinMale, 2, 5, 1, "Water Warden");
}

// A banner walk: a red carpet between two rows of the city's standards.
inline void bannerWalk(const Yard &y, Rgb accent) {
    const Rgb second = partner(accent);
    for (int a = -9; a <= 9; ++a) for (int b = -1; b <= 1; ++b) y.put(a, b, 0, b ? Sun : ((a & 1) ? Cloth : tint(Cloth, -24)), BlockRoad);
    for (int a = -8; a <= 8; a += 4) for (int s : {-1, 1}) {
        y.put(a, s * 3, 1, Chalk);
        standard(y, a, s * 3, 2, 12, 1, 0, ((a / 4) & 1) ? second : accent, 3, 4);
    }
    for (int s : {-1, 1}) for (int t : {-1, 1}) lampPost(y, s * 9, t * 2, 1, 4);
    courtSpawn(y, Guard, RaceHumanMale, 0, 2, 1, "Standard Bearer", true);
}

// A flower market: three barrows heaped with flowers under striped parasols, and pots in rows before them.
inline void flowerMarket(const Yard &y, Rgb accent) {
    static const Rgb shades[3] = {Rose, Sun, Azure};
    for (int i = 0; i < 3; ++i) {
        const int ca = -4 + i * 4;
        for (int da = -1; da <= 1; ++da) for (int db = -3; db <= -2; ++db) {
            y.put(ca + da, db, 2, Cut); y.flowers(ca + da, db, 3);
            if (magnitude(da) == 1) y.put(ca + da, db, 1, DarkWood);
        }
        for (int k = 3; k <= 6; ++k) y.put(ca, -4, k, DarkWood);
        for (int da = -2; da <= 2; ++da) for (int db = -2; db <= 2; ++db) if (inRound(da, db, 2)) y.put(ca + da, -3 + db, 7, ((da + db) & 1) ? (i == 1 ? accent : shades[i]) : Chalk);
        y.put(ca, -3, 8, Gold);
    }
    for (int a = -5; a <= 5; a += 2) for (int b : {1, 3}) { y.put(a, b, 1, Terracotta); y.flowers(a, b, 2); }
    y.lantern(-6, 0, 3, .09f); y.lantern(6, 0, 3, .09f);
    y.person(RaceHumanFemale, -2, 0, 1, "Flower Seller");
    y.person(RaceBarkinFemale, 3, 0, 1, "Petal Girl");
}

// A spirit gate: two red pillars and a double beam with upturned ends over a paved way, a stone lamp
// burning blue at each foot.
inline void spiritGate(const Yard &y, Rgb accent) {
    (void)accent;
    const Rgb cap(54, 50, 64);
    for (int b = -3; b <= 3; ++b) for (int a = -2; a <= 2; ++a) y.put(a, b, 0, ((a + b) & 1) ? Chalk : Cream, BlockRoad);
    for (int s : {-1, 1}) {
        for (int da = -1; da <= 1; ++da) for (int db = -1; db <= 1; ++db) y.put(s * 4 + da, db, 1, StoneDark);
        for (int k = 2; k <= 10; ++k) y.put(s * 4, 0, k, Vermilion);
        y.put(s * 6, 0, 12, cap);
        for (int t : {-1, 1}) { y.put(s * 4, t * 3, 1, StoneDark); y.put(s * 4, t * 3, 2, StoneDark); y.put(s * 4, t * 3, 3, Rune, Lit); y.put(s * 4, t * 3, 4, cap); }
    }
    for (int a = -5; a <= 5; ++a) y.put(a, 0, 8, Vermilion);
    for (int a = -6; a <= 6; ++a) { y.put(a, 0, 10, Vermilion); y.put(a, 0, 11, cap); }
    y.put(0, 0, 9, Gold);
    for (int a = -3; a <= 3; ++a) y.put(a, 0, 7, (a & 1) ? Gold : Rope);
    y.lantern(0, 0, 6, .1f);
    y.person(RaceVulpinFemale, 2, 3, 1, "Gate Tender");
}

// A hero's statue: a rider in bronze on a white plinth, lance and pennant raised.
inline void heroStatue(const Yard &y, Rgb accent) {
    const Rgb metal = (y.s.seed >> 4) & 1u ? Bronze : Patina, deep = tint(metal, -26);
    mass(y, -2, -3, 1, 2, 3, 3, Chalk);
    for (int a = -1; a <= 1; ++a) y.put(a, 3, 2, Gold);
    for (int s : {-1, 1}) for (int b : {-2, 2}) { y.put(s, b, 4, deep); y.put(s, b, 5, deep); }
    mass(y, -1, -2, 6, 1, 2, 7, metal);
    y.put(0, -3, 7, deep); y.put(0, -3, 6, deep);
    y.put(0, 2, 8, metal); y.put(0, 3, 8, metal); y.put(0, 3, 9, metal); y.put(0, 4, 9, metal); y.put(0, 3, 10, deep);
    for (int k = 8; k <= 10; ++k) { y.put(0, 0, k, metal); y.put(0, -1, k, deep); }
    y.put(0, 0, 11, metal); y.put(0, 0, 12, Gold);
    y.put(1, 0, 10, metal); y.put(1, 0, 11, metal);
    for (int k = 12; k <= 16; ++k) y.put(1, 0, k, Steel);
    y.put(2, 0, 16, accent); y.put(3, 0, 16, accent); y.put(2, 0, 15, accent);
    for (int s : {-1, 1}) for (int t : {-1, 1}) { y.put(s * 4, t * 4, 1, Iron); y.flowers(s * 3, t * 4, 1); }
    y.lantern(0, 4, 2, .09f);
    y.person(RaceDwarfMale, 3, 4, 1, "Old Veteran");
}

// A compass rose: the eight winds laid in the paving, and a lodestone on a pillar at its heart.
inline void compassRose(const Yard &y, Rgb accent) {
    for (int a = -5; a <= 5; ++a) for (int b = -5; b <= 5; ++b) {
        if (!inRound(a, b, 5)) continue;
        const int m = (std::max)(magnitude(a), magnitude(b)), n = (std::min)(magnitude(a), magnitude(b));
        Rgb col = ((a + b) & 1) ? Chalk : Cream;
        if (n == 0) col = Azure; else if (n == 1 && m <= 2) col = Azure;
        else if (magnitude(a) == magnitude(b) && m <= 3) col = Brick;
        else if (!inRound(a, b, 4)) col = Sun;
        y.put(a, b, 0, col, BlockRoad);
    }
    for (int s : {-1, 1}) { y.put(s * 5, 0, 1, Chalk); y.put(0, s * 5, 1, s > 0 ? accent : Chalk); y.put(0, s * 5, 2, Gold); }
    for (int k = 1; k <= 3; ++k) y.put(0, 0, k, Iron);
    y.put(0, 0, 4, Rune, Lit);
    for (int a = -2; a <= 2; ++a) if (a) y.put(a, 0, 4, a > 0 ? Vermilion : Steel);
    y.lantern(0, 0, 5, .12f);
    y.person(RaceTidekinMale, 3, 3, 1, "Old Navigator", true);
}

// A wishing well under a little painted roof, flowers about it and the glint of coin on its rim.
inline void wishingWell(const Yard &y, Rgb accent) {
    turfDisc(y, 4);
    for (int k = 1; k <= 2; ++k) band(y, 0, 0, 2, 1, k, Cream);
    plate(y, 0, 0, 1, 1, Water, BlockWater);
    y.put(2, 1, 2, Sun); y.put(-1, -2, 2, Sun);
    for (int s : {-1, 1}) for (int k = 3; k <= 5; ++k) y.put(s * 2, 0, k, DarkWood);
    for (int a = -2; a <= 2; ++a) y.put(a, 0, 5, DarkWood);
    y.put(0, 0, 4, Rope); y.put(0, 0, 3, Cut);
    plate(y, 0, 0, 3, 6, accent); plate(y, 0, 0, 2, 7, tint(accent, -20)); plate(y, 0, 0, 1, 8, accent); y.put(0, 0, 9, Gold);
    for (int a = -4; a <= 4; ++a) for (int b = -4; b <= 4; ++b) if (inRound(a, b, 4) && !inRound(a, b, 2) && rnd(y, a, b, 0x66) % 3u == 0) y.flowers(a, b, 1);
    y.person(RaceGoblinMale, 3, 3, 1, "Hopeful Lad");
}

// An obelisk on a stepped foot, twenty blocks of white stone under a point of gold, a band of runes
// alight in it.
inline void obeliskCourt(const Yard &y, Rgb accent) {
    (void)accent;
    mass(y, -3, -3, 1, 3, 3, 1, CreamDark); mass(y, -2, -2, 2, 2, 2, 2, Cream);
    for (int k = 3; k <= 12; ++k) for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) {
        const bool rune = k == 8 && (a == 0 || b == 0) && (a || b);
        y.put(a, b, k, rune ? Rune : ashlar(y, a, b, k, Chalk), rune ? Lit : BlockBuilding);
    }
    for (int k = 13; k <= 20; ++k) y.put(0, 0, k, Chalk);
    y.put(0, 0, 21, Gold); y.put(0, 0, 22, Gold);
    for (int s : {-1, 1}) for (int t : {-1, 1}) { y.put(s * 4, t * 4, 1, CreamDark); y.put(s * 4, t * 4, 2, CreamDark); y.put(s * 4, t * 4, 3, Gold); }
    y.lantern(0, 2, 4, .1f);
    y.person(RaceElfMale, 3, 4, 1, "Wandering Scholar", true);
}

// The Everflame: an iron bowl on a pillar and the fire in it that the city has never let go out.
inline void everflame(const Yard &y, Rgb accent) {
    (void)accent;
    plate(y, 0, 0, 3, 1, CreamDark); plate(y, 0, 0, 2, 2, Cream);
    for (int k = 3; k <= 5; ++k) y.put(0, 0, k, Chalk);
    plate(y, 0, 0, 2, 6, Coal); rim(y, 0, 0, 2, 7, Coal);
    plate(y, 0, 0, 1, 7, FireDeep, Lit);
    y.put(0, 0, 8, FireGlow, Lit); y.put(1, 0, 8, FireDeep, Lit); y.put(-1, 0, 8, FireDeep, Lit); y.put(0, 1, 8, FireDeep, Lit); y.put(0, -1, 8, FireDeep, Lit);
    y.put(0, 0, 9, FireGlow, Lit); y.put(0, 0, 10, FireTip, Lit);
    y.lantern(0, 0, 11, .32f);
    y.person(RaceEmberkinFemale, 2, 3, 1, "Flamekeeper", true);
}

// A crier's rostrum: a stone stand with a lectern between two of the city's flags.
inline void rostrum(const Yard &y, Rgb accent) {
    mass(y, -2, -2, 1, 2, 1, 2, Cream);
    y.put(-3, -1, 1, CreamDark); y.put(-3, 0, 1, CreamDark);
    y.put(0, 1, 3, DarkWood); y.put(0, 1, 4, Gold);
    for (int s : {-1, 1}) { y.put(s * 2, 1, 3, Chalk); standard(y, s * 2, -2, 3, 8, s, 0, accent, 3, 3); }
    y.person(RaceHumanMale, 0, 0, 3, "Town Crier", true);
    y.person(RaceGoblinFemale, 1, 3, 1, "Idle Listener");
}

// An eagle roost: a crag of raw rock left standing in the Warrens, thirty blocks high, nests of straw on
// its ledges and its head.
inline void eagleRoost(const Yard &y, Rgb accent) {
    (void)accent;
    for (int k = 1; k <= 28; ++k) {
        const float r = 5.4f - float(k) * .15f + float(rnd(y, k, 0, 0x65) % 3u) * .4f;
        const int oa = int(rnd(y, k / 4, 1, 0x65) % 3u) - 1, ob = int(rnd(y, k / 4, 2, 0x65) % 3u) - 1, R = int(r) + 1;
        for (int a = -R; a <= R; ++a) for (int b = -R; b <= R; ++b) {
            if (float(a * a + b * b) > r * r + float(rnd(y, a, b, k / 2) % 5u)) continue;
            y.put(oa + a, ob + b, k, tint(Rock, int(rnd(y, a + k, b, 0x67) % 7u) * 4 - 14 - (k % 5 == 0 ? 10 : 0)), BlockRock);
        }
    }
    for (int n = 0; n < 3; ++n) {
        const int k = n == 0 ? 29 : n == 1 ? 19 : 11, ca = n == 0 ? 0 : n == 1 ? 4 : -5, cb = n == 0 ? 0 : n == 1 ? 2 : -1;
        plate(y, ca, cb, n ? 2 : 3, k - 1, tint(Rock, -10), BlockRock);
        rim(y, ca, cb, n ? 2 : 3, k, Hay); plate(y, ca, cb, n ? 1 : 2, k, tint(Hay, -24));
        y.put(ca, cb, k + 1, Chalk); if (!n) y.put(ca + 1, cb, k + 1, Chalk);
    }
    for (int a = 5; a <= 7; ++a) y.put(a, 0, 23, DarkWood);
    y.put(6, 5, 1, Chalk); y.put(7, 5, 1, Chalk); y.put(-6, 4, 1, Chalk);
    y.animal(RaceCrow, 6, 6); y.animal(RaceOwl, -6, 6);
    y.person(RaceHumanFemale, 4, 7, 1, "Roost Climber");
}

// One wonder, by its kind (GrandWonders.h).
inline void wonder(int kind, const Yard &y, Rgb accent) {
    using namespace wollay::grandworks;
    switch (kind) {
    case HallOfHeroes: hallOfHeroes(y, accent); break;
    case SunPyramid: sunPyramid(y, accent); break;
    case GrandBazaar: grandBazaar(y, accent); break;
    case HangingGardens: hangingGardens(y, accent); break;
    case LegionKeep: legionKeep(y, accent); break;
    case GrandTheatre: grandTheatre(y, accent); break;
    case GreatFoundry: greatFoundry(y, accent); break;
    case ElderTree: elderTree(y, accent); break;
    case TitansGate: titansGate(y, accent); break;
    case GreatAviary: greatAviary(y, accent); break;
    case OrreryHall: orreryHall(y, accent); break;
    case SkyHarbour: skyHarbour(y, accent); break;
    case Caravanserai: caravanserai(y, accent); break;
    case HedgeMaze: hedgeMaze(y, accent); break;
    case Menagerie: menagerie(y, accent); break;
    case GrandFountain: grandFountain(y, accent); break;
    case Brewhall: brewhall(y, accent); break;
    case Stepwell: stepwell(y, accent); break;
    case MosaicCourt: mosaicCourt(y, accent); break;
    case TrainingYard: trainingYard(y, accent); break;
    case SpiceMarket: spiceMarket(y, accent); break;
    case Treasury: treasury(y, accent); break;
    case MoonShrine: moonShrine(y, accent); break;
    case GiantWindmill: giantWindmill(y, accent); break;
    case CrystalGrotto: crystalGrotto(y, accent); break;
    case ChessCourt: chessCourt(y, accent); break;
    case BalloonField: balloonField(y, accent); break;
    case GreatBeacon: greatBeacon(y, accent); break;
    case RavenRoost: ravenRoost(y, accent); break;
    case Cistern: cistern(y, accent); break;
    case BannerWalk: bannerWalk(y, accent); break;
    case FlowerMarket: flowerMarket(y, accent); break;
    case SpiritGate: spiritGate(y, accent); break;
    case HeroStatue: heroStatue(y, accent); break;
    case CompassRose: compassRose(y, accent); break;
    case WishingWell: wishingWell(y, accent); break;
    case ObeliskCourt: obeliskCourt(y, accent); break;
    case Everflame: everflame(y, accent); break;
    case Rostrum: rostrum(y, accent); break;
    case EagleRoost: eagleRoost(y, accent); break;
    default: break;
    }
}
} // namespace grand
