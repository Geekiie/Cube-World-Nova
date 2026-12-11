// The grand capital's landmarks (the player, 2026-12-07: "There's no interesting structures or anything.
// It's all just simple houses of different shapes."): the exchange, the arena and the college, each
// on a precinct of its own (WollayLands.h grandPrecinct). Included after GrandCitadel.inl; drawn like
// it in the precinct's frame (a across, b toward the front, k over the town's floor).
namespace grand {
constexpr int ExchangeA = 37, ExchangeB = 47;
constexpr int ArenaA = 35, ArenaB = 34;
constexpr int CollegeA = 30, CollegeB = 32;

// ---- the Grand Exchange -----------------------------------------------------------------------------
// The player, 2026-12-07: "don't add religious stuff into the game" and "This kingdom looks too medieval as
// well. It's all very dark colors and gray." In the cathedral's place stands the city's trading house,
// in the manner of Wollay's own grand cities: three cream storeys round an open court under bright
// roofs, a great archway through each range, white courses and flower boxes, turrets on the corners,
// bunting over the trading floor, and behind it the bell tower, its four star windows eighty over the street
// under a spire. Before it the market forecourt and its striped stalls.
inline void exchange(const Yard &y, Rgb accent) {
    const Rgb roof = accent, roofDark = tint(accent, -26), second = partner(accent), secondDark = tint(second, -26);
    const Rgb tileA(238, 228, 204), tileB(216, 202, 172), bronze(184, 134, 62), carpet(196, 52, 60);
    const int O = 28, F1 = 26, F0 = 18, K1 = -28, K0 = -36, L1 = 8, L2 = 15, Eave = 22;
    const int TC = -36, TS = 58;                       // the tower's middle (b) and the deck its shaft carries
    auto pennant = [&](int i) { const Rgb hues[] = {Brick, Sun, Azure, Chalk, Leaf, Rose}; return hues[((i % 6) + 6) % 6]; };
    auto tile = [&](int a, int b) { return ((a + b) & 1) ? tileA : tileB; };
    auto mod = [](int v, int m) { return ((v % m) + m) % m; };
    auto towerCell = [&](int a, int b) { return magnitude(a) <= 8 && magnitude(b - TC) <= 8; };

    // The forecourt and the walks round the house: pale tiles in place of the town's grey flags.
    for (int a = -ExchangeA; a <= ExchangeA; ++a) for (int b = -ExchangeB; b <= ExchangeB; ++b)
        y.put(a, b, 0, (b > F1 && magnitude(a) <= 2) ? carpet : tile(a, b), BlockRoad);

    // The four ranges.
    for (int a = -O; a <= O; ++a) for (int b = K0; b <= F1; ++b) {
        if (magnitude(a) <= 19 && b >= K1 + 1 && b <= F0 - 1) continue;     // the court
        if (towerCell(a, b)) continue;
        const bool outer = magnitude(a) == O || b == F1 || b == K0;
        const bool inner = !outer && ((magnitude(a) == 20 && b >= K1 && b <= F0) || ((b == F0 || b == K1) && magnitude(a) <= 20));
        const int along = (magnitude(a) == O || (magnitude(a) == 20 && b > K1 && b < F0)) ? b : a;
        // The great archways: the front one two storeys high, one through each side range under its first floor.
        const bool frontArch = b >= F0 && magnitude(a) <= 5, sideArch = magnitude(a) >= 20 && magnitude(b + 5) <= 4;
        int open = 0, jambTop = 0;
        if (frontArch) { if (magnitude(a) <= 4) open = 11 - (std::max)(0, magnitude(a) - 2); else jambTop = L2 - 1; }
        else if (sideArch) { if (magnitude(b + 5) <= 3) open = 7 - (std::max)(0, magnitude(b + 5) - 2); else jambTop = L1 - 1; }
        for (int k = 1; k <= Eave; ++k) {
            if (k <= open) { y.air(a, b, k); continue; }
            if (open && k == open + 1) { y.put(a, b, k, Chalk); continue; }
            if (k <= jambTop) { y.put(a, b, k, (outer || inner) ? Chalk : ashlar(y, a, b, k, Cream)); continue; }
            const int storey = k < L1 ? 0 : k < L2 ? 1 : 2, in = k - (storey == 0 ? 0 : storey == 1 ? L1 : L2);
            const int bay = mod(along, 5);
            const bool overArch = open && k <= open + 4;
            if (outer) {
                const bool light = !overArch && (bay == 2 || bay == 3) && in >= 3 && in <= 5;
                if (light) y.put(a, b, k, Glass);
                else if (k == L1 || k == L2 || k == Eave || ((bay == 2 || bay == 3) && (in == 2 || in == 6))) y.put(a, b, k, Chalk);
                else if (k == 1) y.put(a, b, k, CreamDark);
                else stone(y, a, b, k, Cream);
            } else if (inner) {
                if (storey == 0) {
                    // The arcade on the court: a pier every fourth block, a round head between.
                    const int d = mod(along, 4);
                    if (d == 0) y.put(a, b, k, k == 1 || k == 5 ? Chalk : ashlar(y, a, b, k, Cream));
                    else if (k <= 5 || (k == 6 && d == 2)) y.air(a, b, k);
                    else y.put(a, b, k, Chalk);
                } else {
                    const bool light = !overArch && (bay == 2 || bay == 3) && in >= 3 && in <= 5;
                    if (light) y.put(a, b, k, Glass);
                    else if (k == L1 || k == L2 || k == Eave) y.put(a, b, k, Chalk);
                    else stone(y, a, b, k, Cream);
                }
            } else if (k == L1 || k == L2 || k == Eave) y.put(a, b, k, Plank);
            else y.air(a, b, k);
        }
        // A flower box under every first-floor window that looks on the street.
        if (outer && !frontArch && !sideArch && (mod(along, 5) == 2 || mod(along, 5) == 3)) {
            const int oa = a == O ? 1 : a == -O ? -1 : 0, ob = oa ? 0 : b == F1 ? 1 : -1;
            const unsigned h = y.c.hash(a, b, 0x5b);
            y.put(a + oa, b + ob, L1 + 2, (h & 1u) ? Leaf : (h & 2u) ? Rose : Sun, BlockLeaves);
            if (h % 3u == 0) y.put(a + oa, b + ob, L2 + 2, (h & 4u) ? Leaf : Brick, BlockLeaves);
        }
    }
    gable(y, -O, F0, O, F1, Eave + 1, roof, roofDark, Cream, false);
    gable(y, -O, K0, O, K1, Eave + 1, roof, roofDark, Cream, false);
    gable(y, -O, K0, -20, F1, Eave + 1, roof, roofDark, Cream, true);
    gable(y, 20, K0, O, F1, Eave + 1, roof, roofDark, Cream, true);
    // Gold keystones, the city's banners between the windows of the front, lamps by the arch.
    y.put(0, F1, 12, Gold); y.put(0, F0, 12, Gold);
    for (int sa : {-1, 1}) {
        y.put(sa * O, -5, 10, Gold);
        for (int a : {10, 15, 20, 25}) banner(y, sa * a, F1 + 1, L2 + 5, 6, a % 2 ? second : roof);
        lampPost(y, sa * 7, F1 + 2, 1, 4);
        y.lantern(sa * 4, 22, 8, .12f);
        for (int b : {-20, -5, 10}) { y.lantern(sa * 21, b + 2, 6, .1f); y.lantern(sa * 24, b + 8, L1 + 6, .1f); }
    }
    // The turrets on the four corners, white-crowned under the second colour.
    for (int sa : {-1, 1}) for (int tb : {F1 + 1, K0 - 1}) roundTower(y, sa * (O + 1), tb, 4, 1, 1, 30, Cream, second, true, true);

    // The bell tower (a clock tower until patch 711).
    for (int a = -9; a <= 9; ++a) for (int b = TC - 9; b <= TC + 9; ++b) {
        const int da = magnitude(a), db = magnitude(b - TC), ring = (std::max)(da, db);
        const int along = da == ring && db != ring ? b - TC : a;        // across the face this column stands in
        if (ring == 9) {                                                // the two cornices
            for (int k : {TS - 1, TS, 71}) y.put(a, b, k, Chalk);
            if (((a + b) & 1) == 0) y.put(a, b, TS + 1, Chalk);
            continue;
        }
        if (ring < 8) {
            for (int k = 1; k <= 70; ++k) y.air(a, b, k);
            y.put(a, b, 0, tile(a, b), BlockRoad);
            y.put(a, b, TS, tile(a, b), BlockRoad);
            continue;
        }
        const bool quoin = da >= 7 && db >= 7, passage = db == 8 && da <= 3;
        for (int k = 1; k <= 70; ++k) {
            if (passage && k <= 9 - (std::max)(0, da - 2)) { y.air(a, b, k); continue; }
            if (passage && k == 10 - (std::max)(0, da - 2)) { y.put(a, b, k, da == 0 ? Gold : Chalk); continue; }
            if (k > TS) {
                // The belfry: three tall arches a side over a white sill.
                const int m = magnitude(along);
                const bool arch = k >= 60 && (m <= 1 || (m >= 4 && m <= 6)) && (k <= 66 || (k == 67 && (m == 0 || m == 5)));
                if (arch) y.air(a, b, k); else y.put(a, b, k, quoin ? Cream : Chalk);
                continue;
            }
            const int dk = k - 48;
            if (!quoin && inRound(along, dk, 6)) {
                // Patch 711 (the player: "The clock tower is weird when this is supposed to be a fantasy type rpg"): no
                // clock. A star window on each side: deep blue glass under a gold rim, an eight-pointed gold
                // star across it and a lit stone at its heart.
                const bool rim = !inRound(along, dk, 5);
                const int ma = magnitude(along), mk = magnitude(dk);
                const bool star = (ma == 0 && mk <= 4) || (mk == 0 && ma <= 4) || (ma == mk && ma <= 3);
                y.put(a, b, k, rim ? Gold : (ma == 0 && mk == 0) ? Rgb(110, 226, 240) : star ? Gold : Rgb(46, 66, 138));
                continue;
            }
            const bool slit = !quoin && magnitude(along) == 4 && k < 38 && k > 12 && mod(k, 10) >= 4 && mod(k, 10) <= 6;
            if (slit) y.put(a, b, k, Glass);
            else if (quoin || mod(k, 10) == 0 || k == TS) y.put(a, b, k, Chalk);
            else stone(y, a, b, k, Cream);
        }
    }
    // The stair round the inside of the shaft, from the passage to the deck.
    for (int n = 0; n < TS - 1; ++n) {
        const int i = (4 + n) % 48;
        const int pa = i <= 6 ? i : i <= 18 ? 6 : i <= 30 ? 24 - i : i <= 42 ? -6 : i - 48;
        const int pb = TC + (i <= 6 ? 6 : i <= 18 ? 24 - i - 12 : i <= 30 ? -6 : i <= 42 ? i - 36 : 6);
        for (int ea = -1; ea <= 1; ++ea) for (int eb = -1; eb <= 1; ++eb) {
            const int a = pa + ea, b = pb + eb;
            if ((std::max)(magnitude(a), magnitude(b - TC)) < 6 || (std::max)(magnitude(a), magnitude(b - TC)) > 7) continue;
            y.put(a, b, 1 + n, (n & 1) ? Plank : DarkWood);
            for (int k = 2 + n; k <= 5 + n; ++k) y.air(a, b, k);
        }
        if (n % 9 == 4) {
            const bool side = magnitude(pa) == 6 && magnitude(pb - TC) < 6;
            y.lantern(pa + (side ? (pa > 0 ? 1 : -1) : 0), pb + (side ? 0 : (pb > TC ? 1 : -1)), 4 + n, .1f);
        }
    }
    for (int b : {TC, TC + 1}) for (int k = L1 + 1; k <= L1 + 3; ++k) y.air(8, b, k);       // the door from the first floor on to the stair
    // The spire, the bell that strikes the hours, the gold ball and the city's flag.
    for (int i = 0; i <= 18; ++i) {
        const int half = 9 - i / 2;
        for (int a = -half; a <= half; ++a) for (int b = -half; b <= half; ++b) {
            if (magnitude(a) + magnitude(b) > half + half / 2 + 1) continue;
            const bool skin = i == 18 || (std::max)(magnitude(a), magnitude(b)) >= half - 1 || magnitude(a) + magnitude(b) >= half + half / 2;
            if (skin) y.put(a, TC + b, 72 + i, i % 5 == 4 ? secondDark : second);
        }
    }
    for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) { y.put(a, TC + b, 66, bronze); y.put(a, TC + b, 67, bronze); }
    y.put(0, TC, 68, bronze); y.put(0, TC, 69, bronze); y.put(0, TC, 65, Gold);
    for (int a = -7; a <= 7; ++a) y.put(a, TC, 70, DarkWood);
    plate(y, 0, TC, 1, 91, Gold); plate(y, 0, TC, 1, 92, Gold); y.put(0, TC, 93, Gold);
    standard(y, 0, TC, 94, 7, 1, 0, roof, 5, 3);
    y.lantern(7, TC + 3, TS + 4, .13f); y.lantern(-7, TC - 3, TS + 4, .13f); y.lantern(3, TC - 7, TS + 4, .13f); y.lantern(-3, TC + 7, TS + 4, .13f);

    // The court: the fountain, the auctioneer's dais under the tower, bunting from range to range.
    for (int da = -6; da <= 6; ++da) for (int db = -6; db <= 6; ++db) {
        if (!inRound(da, db, 5)) continue;
        const bool rim = !inRound(da, db, 4);
        y.put(da, 2 + db, 1, rim ? Chalk : Water, rim ? BlockBuilding : BlockWater);
    }
    for (int k = 1; k <= 5; ++k) y.put(0, 2, k, Chalk);
    plate(y, 0, 2, 2, 4, Chalk); plate(y, 0, 2, 1, 5, Water, BlockWater); y.put(0, 2, 5, Chalk); y.put(0, 2, 6, Gold);
    for (int a = -6; a <= 6; ++a) for (int b = -25; b <= -20; ++b) {
        y.put(a, b, 1, magnitude(a) <= 1 ? carpet : Chalk); if (b <= -22) y.put(a, b, 2, magnitude(a) <= 1 ? carpet : Chalk);
    }
    y.object(StaticObjectTable, 0, -22, 3, 2.f, 1.2f, 1.2f, 0, 1);
    y.put(-5, -24, 3, Gold); y.put(5, -24, 3, Gold); y.lantern(-5, -24, 4, .12f); y.lantern(5, -24, 4, .12f);
    for (int b : {-14, -11}) for (int a : {-7, -3, 3, 7}) y.object(StaticObjectBench, a, b, 1, 3.f, 1.f, 1.f, 0, -1);
    for (int line = 0; line < 3; ++line) {
        const int b = -16 + line * 13;
        for (int a = -19; a <= 19; ++a) {
            const int k = 12 + (a * a) / 120;                              // the rope sags to the middle
            if (a & 1) y.put(a, b, k, DarkWood); else { y.put(a, b, k, pennant(a / 2 + line * 2)); y.put(a, b, k - 1, pennant(a / 2 + line * 2)); }
        }
    }
    for (int sa : {-1, 1}) for (int b : {-24, 14}) {
        // A planter in each corner of the court: a white box, a small tree, flowers round it.
        for (int da = -1; da <= 1; ++da) for (int db = -1; db <= 1; ++db) y.put(sa * 16 + da, b + db, 1, (da || db) ? Chalk : Earth);
        tree(y, sa * 16, b, 2, 4, unsigned(b + sa * 3 + 40));
        for (int da = -1; da <= 1; da += 2) y.put(sa * 16 + da, b, 2, da * sa > 0 ? Rose : Sun, BlockLeaves);
    }

    // Under the arcades: the counting tables, the strongboxes, the goods in from the road.
    for (int sa : {-1, 1}) for (int b = -22; b <= 12; b += 6) {
        if (magnitude(b + 5) <= 5) continue;
        if (sa > 0) {
            y.object(StaticObjectTable, 24, b, 1, 2.f, 1.2f, 1.2f, -1, 0);
            y.object(StaticObjectStool, 26, b, 1, 1.f, 1.f, .5f, -1, 0);
            y.put(26, b + 2, 1, Iron); y.put(26, b + 2, 2, Gold);
        } else {
            y.object((b & 2) ? StaticObjectCrate : StaticObjectBarrel, -25, b, 1, 1.5f, 1.5f, 1.6f);
            y.object((b & 2) ? StaticObjectBarrel : StaticObjectCrate, -23, b + 2, 1, 1.4f, 1.4f, 1.6f);
            y.put(-26, b + 1, 1, Hay); y.put(-26, b + 2, 1, Hay); y.put(-26, b + 1, 2, HayDark);
        }
    }
    // The stairs: from the front range to the first floor, from the back range on to the second.
    flight(y, -8, F0 + 2, -1, 0, L1, 1, 2, 1, Plank, DarkWood);
    flight(y, 10, K1 - 3, 1, 0, L2 - L1, L1 + 1, 2, L1 + 1, Plank, DarkWood);
    // The guild's hall over the front range and the counting rooms beside it.
    for (int sa : {-1, 1}) {
        for (int a : {12, 18}) { y.object(StaticObjectTable, sa * a, 23, L1 + 1, 2.4f, 1.4f, 1.2f, 1, 0); y.object(StaticObjectStool, sa * a, 25, L1 + 1, 1.f, 1.f, .5f, 0, -1); }
        chandelier(y, sa * 14, 22, L2); chandelier(y, sa * 24, 4, L2); chandelier(y, sa * 14, -32, L2);
    }

    // The market forecourt: four striped stalls, planters, lamps.
    int stallNo = 0;
    for (int ca : {-27, -14, 14, 27}) {
        const int cb = 38;
        const Rgb cloth = pennant(stallNo * 2 + (stallNo > 1 ? 1 : 0));
        for (int da = -3; da <= 3; ++da) for (int db = -2; db <= 2; ++db) {
            const int top = 4 + (3 - db) / 2;
            if (magnitude(da) == 3 && magnitude(db) == 2) for (int k = 1; k < top; ++k) y.put(ca + da, cb + db, k, DarkWood);
            y.put(ca + da, cb + db, top, mod(da, 2) ? Chalk : cloth);
            if (db == 2 && mod(da, 2) == 0) y.put(ca + da, cb + db, top - 1, cloth);
            if (db == 1 && magnitude(da) <= 2) {
                y.put(ca + da, cb + db, 1, Plank);
                const unsigned h = y.c.hash(ca + da, cb, 0x37 + stallNo);
                if (h % 3u) y.put(ca + da, cb + db, 2, pennant(int(h >> 4) + stallNo), BlockLeaves);
            }
        }
        y.object(StaticObjectCrate, ca - 2, cb - 2, 1, 1.3f, 1.3f, 1.3f);
        courtSpawn(y, Keeper, stallNo == 0 ? RaceGoblinFemale : stallNo == 1 ? RaceHumanMale : stallNo == 2 ? RaceVulpinFemale : RaceDwarfMale, ca, cb - 1, 1, "Trader", true);
        ++stallNo;
    }
    for (int sa : {-1, 1}) {
        for (int a : {8, 20, 33}) {
            for (int da = -1; da <= 1; ++da) for (int db = -1; db <= 1; ++db) y.put(sa * a + da, 45 + db, 1, (da || db) ? Chalk : Earth);
            y.put(sa * a, 45, 2, Leaf, BlockLeaves); y.put(sa * a, 45, 3, (a & 1) ? Rose : Sun, BlockLeaves);
        }
        lampPost(y, sa * 20, 31, 1, 4); lampPost(y, sa * 33, 31, 1, 4);
        tree(y, sa * 34, 6, 1, 5, unsigned(sa + 7)); tree(y, sa * 34, -18, 1, 5, unsigned(sa + 12));
        y.object(StaticObjectBench, sa * 33, -6, 1, 3.f, 1.f, 1.f, sa, 0);
    }

    // Patch 731 (the player, 2026-12-10: the auction "ends at end of day and everyone including the stand guy
    // leaves"): whoever calls the sale is here from nine to five (CapitalAuction.inl runs the sale and sends
    // everyone off at five; they do not stand again until their hours come round).
    // Patch 742 (the player, 2026-12-10: "There shouldn't literally be a bidder or an auctioneer npc. That's stupid.
    // They should just be regular npc's that can go in and out of the auction house and bid whenever. Not set
    // npc's that always go there."): nobody here is called Auctioneer or Bidder. The one who calls the lots has
    // a name of their own, and so has each of sixteen of the city's people who come to the sale: the census's
    // names (WardFamilies.h, "Mina Sedge"), a body of the name's sex, of the peoples a capital holds. Each of
    // the sixteen is made out on the walk beside the house, and only in the hours the host gives them for the
    // day (CapitalAuction.inl: most days they come, at a time of their own, stay a lot or a few and go home),
    // so none stands here until then.
    auto saleHours = [](Spawn *s) { if (s) { s->activeFrom = auction::ArriveAt; s->activeUntil = auction::CloseAt; } };
    const unsigned people = wollay::landHash(unsigned(y.c.w.getSeed()) ^ 0x73616c65u, y.c.t.cx, y.c.t.cy);
    auto person = [&](int kind, int seat, int a, int b, int k, bool still) -> Spawn * {
        static const int peoples[] = {RaceHumanMale, RaceElfMale, RaceDwarfMale, RaceHumanMale, RaceGoblinMale, RaceVulpinMale,
                                      RaceOrcMale, RaceBarkinMale, RaceHumanMale, RaceLizardmanMale, RaceTidekinMale, RaceElfMale,
                                      RacePlumekinMale, RaceFrogmanMale, RaceDwarfMale, RaceEmberkinMale, RaceHumanMale};
        const std::string name = wollay::wardKinName(people, unsigned(seat));
        int race = peoples[((people >> 7) % 17u + unsigned(seat)) % 17u];
        if (kind == Caller) race = RaceHumanMale;
        const bool woman = wollay::census::nameSex(name.c_str()) == 1;
        if (race >= RaceVulpinMale && race <= RacePlumekinFemale) race += woman ? 1 : 0;   // the new folk: his, then hers
        else race = wollay::census::raceForName(race, name.c_str());
        return courtSpawn(y, kind, race, a, b, k, name.c_str(), still);
    };
    saleHours(person(Caller, 0, 0, -24, 3, true));
    for (int n = 0; n < 16; ++n) {
        // Eight to a side, on the walk under the side range's wall (its trees and its bench stand further out),
        // either hand of the archway they come in by.
        static const int along[] = {-15, -12, 2, 5, 8, 11, 14, 17};
        if (Spawn *s = person(Patron, 1 + n, (n & 1 ? -1 : 1) * 31, along[n >> 1], 1, false)) { s->activeFrom = 2; s->activeUntil = 1; }
    }
    courtSpawn(y, Courtier, RaceDwarfFemale, 15, 21, L1 + 1, "Guildmaster", true);
    courtSpawn(y, Courtier, RaceGoblinMale, 24, 5, 1, "Banker", true);
    courtSpawn(y, Courtier, RaceElfFemale, 24, -19, 1, "Moneychanger", true);
    courtSpawn(y, Courtier, RacePlumekinMale, 0, TC - 3, TS + 1, "Bellringer", false);
    courtSpawn(y, Courtier, RaceTidekinMale, 5, 9, 1, "Merchant Prince", false);
    courtSpawn(y, Keeper, RaceOrcMale, -24, 2, 1, "Porter", false);
    courtSpawn(y, RoyalGuard, RaceHumanMale, 7, F1 + 4, 1, "Exchange Guard", true);
    courtSpawn(y, RoyalGuard, RaceHumanFemale, -7, F1 + 4, 1, "Exchange Guard", true);
}

// ---- the arena ------------------------------------------------------------------------------------------
// A round amphitheatre sixty-five across: the sand, a podium wall, eleven tiers of stone seats, the
// promenade over them behind three storeys of arches, four gates on the axes (the front one under a
// triumphal arch), the royal box opposite it, the city's colours on masts round the rim.
inline void arena(const Yard &y, Rgb accent) {
    const Rgb seat(232, 218, 188), seatDark(208, 192, 158), sandA(214, 196, 150), sandB(204, 186, 142), carpet(150, 36, 40);
    const int Top = 15, Rim = 23;
    for (int a = -ArenaA; a <= ArenaA; ++a) for (int b = -ArenaB; b <= ArenaB; ++b) {
        const float rf = std::sqrt(float(a * a + b * b));
        const int r = int(rf + .5f);
        if (r > 32) continue;
        const bool gateA = magnitude(a) <= 2, gateB = magnitude(b) <= 2;
        const bool tunnel = (gateA || gateB) && r >= 16;
        const double turn = std::atan2(double(b), double(a)) / 6.28318530718 * 32.0 + 64.0;
        const double bay = turn - std::floor(turn);                       // 0..1 across one of thirty-two bays
        const bool opening = bay > .22 && bay < .78;
        if (r <= 15) {
            y.put(a, b, 0, (r == 9 || r == 10) ? Rgb(190, 170, 126) : ((a + b) & 1) ? sandA : sandB, BlockSand);
            continue;
        }
        if (tunnel) {
            // A gate: through under the seats, five wide and five high, flagged.
            y.put(a, b, 0, ((a + b) & 1) ? Flag : FlagDark, BlockRoad);
            const int over = r <= 16 ? 6 : r <= 27 ? (std::max)(6, 3 + (r - 16)) : Top;
            for (int k = 6; k <= over; ++k) y.put(a, b, k, k == over ? ((r & 1) ? seat : seatDark) : Stone);
            if (r >= 31) { for (int k = 6; k <= Rim; ++k) stone(y, a, b, k, Stone); if ((int(turn * 2) & 1) == 0) stone(y, a, b, Rim + 1, Stone); }
            continue;
        }
        if (r == 16) {            // the podium wall, the city's colour along its top
            for (int k = 1; k <= 4; ++k) y.put(a, b, k, k == 4 ? accent : k == 3 ? Gold : Stone);
            continue;
        }
        if (r <= 27) {            // the tiers
            const int h = 3 + (r - 16);
            const bool aisle = magnitude(magnitude(a) - magnitude(b)) <= 1;
            for (int k = 1; k <= h; ++k) y.put(a, b, k, k < h ? Foot : aisle ? Flag : (r & 1) ? seat : seatDark);
            continue;
        }
        if (r <= 30) {            // the promenade
            for (int k = 1; k <= Top; ++k) y.put(a, b, k, k < Top ? Foot : ((a + b) & 1) ? Flag : FlagDark, k < Top ? BlockBuilding : BlockRoad);
            continue;
        }
        // The outer wall: three arcades and an attic.
        for (int k = 1; k <= Rim; ++k) {
            const int storey = (k - 1) / 7, in = (k - 1) % 7;
            const bool arch = opening && storey <= 2 && in >= 1 && (in <= 4 || (in == 5 && bay > .34 && bay < .66));
            const bool blind = storey < 2 || r == 32;                     // only the top arcade is open, to the promenade
            if (arch && storey == 2 && r == 31) { continue; }
            if (arch && r == 32) { if (!blind || storey == 2) continue; y.put(a, b, k, storey == 1 && in <= 3 && bay > .4 && bay < .6 ? accent : Rgb(168, 148, 116)); continue; }
            if (in == 6 || k == Rim) y.put(a, b, k, tint(Stone, -24)); else stone(y, a, b, k, Stone);
        }
        if (r == 32 && (int(turn * 2) & 1) == 0) stone(y, a, b, Rim + 1, Stone);
    }
    // Masts and colours round the rim, one over every fourth bay.
    for (int i = 0; i < 8; ++i) {
        const double t = (i + .5) * 6.28318530718 / 8;
        const int a = int(std::lround(std::cos(t) * 31.5)), b = int(std::lround(std::sin(t) * 31.5));
        standard(y, a, b, Rim + 1, 9, a > 0 ? 1 : -1, 0, accent, 4, 3);
        const int ha = int(std::lround(std::cos(t) * 33.4)), hb = int(std::lround(std::sin(t) * 33.4));
        banner(y, ha, hb, 13, 8, accent);
    }
    // The triumphal arch before the front gate.
    for (int sa : {-1, 1}) {
        mass(y, sa * 3 + (sa > 0 ? 0 : -3), 30, 1, sa * 3 + (sa > 0 ? 3 : 0), 34, 17, Stone);
        for (int k = 6; k <= 13; ++k) y.put(sa * 5, 35, k, k == 13 ? Gold : accent);
        y.put(sa * 4, 35, 5, StoneDark); y.lantern(sa * 4, 35, 4, .12f);
    }
    for (int a = -2; a <= 2; ++a) for (int b = 30; b <= 34; ++b) for (int k = 7; k <= 17; ++k) if (k >= 9 || magnitude(a) == 2) stone(y, a, b, k, Stone);
    battlement(y, -6, 30, 6, 34, 18, Stone);
    for (int a = -1; a <= 1; ++a) y.put(a, 34, 13, a == 0 ? Gold : accent);
    for (int b = 31; b <= ArenaB; ++b) for (int a = -2; a <= 2; ++a) y.put(a, b, 0, magnitude(a) <= 1 ? carpet : Flag, BlockRoad);
    // The royal box opposite: a deck over the tiers under a canopy, two gold seats.
    for (int a = -5; a <= 5; ++a) for (int b = -24; b <= -18; ++b) {
        for (int k = 4; k <= 10; ++k) y.put(a, b, k, k == 10 ? carpet : Stone);
        for (int k = 11; k <= 15; ++k) y.air(a, b, k);
        const bool post = magnitude(a) == 5 && (b == -24 || b == -18);
        if (post) for (int k = 11; k <= 15; ++k) y.put(a, b, k, Gold);
        y.put(a, b, 16, ((a + b) & 1) ? accent : tint(accent, -20));
        if (b == -18 && !post) y.put(a, b, 11, Gold);
    }
    for (int a : {-1, 1}) { y.put(a, -22, 11, Gold); y.put(a, -23, 11, Gold); y.put(a, -23, 12, Gold); y.put(a, -23, 13, accent); }
    // The sand: posts, a rack of arms, the fighters.
    for (int sa : {-1, 1}) { for (int k = 1; k <= 3; ++k) y.put(sa * 7, 0, k, DarkWood); y.put(sa * 7, 0, 4, Hay); y.object(StaticObjectCrate, sa * 12, -6, 1, 1.6f, 1.6f, 1.6f); y.object(StaticObjectBarrel, sa * 12, 6, 1, 1.3f, 1.3f, 1.6f); }
    courtSpawn(y, PitFighter, RaceOrcMale, 0, -2, 1, "Pit Champion", false);
    courtSpawn(y, PitFighter, RaceHumanMale, 3, 3, 1, "Gladiator", false);
    courtSpawn(y, PitFighter, RaceLizardmanMale, -4, 2, 1, "Gladiator", false);
    courtSpawn(y, PitFighter, RaceDwarfMale, 5, -5, 1, "Gladiator", false);
    courtSpawn(y, PitFighter, RaceOrcFemale, -6, -4, 1, "Gladiator", false);
    courtSpawn(y, Courtier, RaceHumanMale, 0, 27, 1, "Arena Master", true);
    courtSpawn(y, Courtier, RaceGoblinMale, 4, 31, 1, "Bookmaker", true);
    courtSpawn(y, RoyalGuard, RaceHumanMale, -4, 36, 1, "Arena Guard", true);
    const int seats[][2] = {{14, 14}, {-15, 12}, {18, -8}, {-19, -7}, {10, 20}, {-8, 21}, {21, 4}, {-22, 2}, {13, -17}, {-14, -16}};
    for (const auto &s : seats) {
        const int r = int(std::sqrt(float(s[0] * s[0] + s[1] * s[1])) + .5f);
        courtSpawn(y, Keeper, (s[0] + s[1]) & 1 ? RaceHumanFemale : (s[0] & 2) ? RaceElfMale : RaceVulpinFemale, s[0], s[1], 4 + (r - 16), "Spectator", false);
    }
}

// ---- the college ----------------------------------------------------------------------------------------
// The mages' college: a gatehouse range and two halls round a cloistered lawn, and behind them the
// archmage's tower, round, eighty high, its observatory a block proud under a cone, and over the cone a
// great crystal that hangs in the air with four lesser ones about it.
inline void college(const Yard &y, Rgb accent) {
    const Rgb wall(250, 242, 228), dark(214, 204, 190), tile(140, 92, 204), tileDark(108, 68, 164), glow(120, 230, 240), glowDeep(70, 170, 220),
        amber(232, 190, 96), carpet(96, 48, 130);
    const int TA = 0, TB = -17, TR = 9, TT = 78;
    // The lawn and its cloister walk.
    for (int a = -17; a <= 17; ++a) for (int b = -4; b <= 22; ++b) {
        const bool walk = magnitude(a) >= 15 || b <= -2 || b >= 20 || magnitude(a) <= 1 || (b >= 8 && b <= 10);
        y.put(a, b, 0, walk ? (((a + b) & 1) ? Flag : FlagDark) : y.grass(a, b), walk ? BlockRoad : BlockGrass);
    }
    // A gold armillary on a plinth where the walks cross, and two old trees.
    mass(y, -1, 8, 1, 1, 10, 2, dark);
    for (int i = -3; i <= 3; ++i) for (int j = -3; j <= 3; ++j) {
        const int d = i * i + j * j;
        if (d < 7 || d > 12) continue;
        y.put(i, 9, 6 + j, Gold); y.put(0, 9 + i, 6 + j, Gold);
    }
    y.put(0, 9, 6, glow); y.put(0, 9, 3, dark); y.put(0, 9, 4, dark);
    tree(y, -9, 15, 1, 5, 11); tree(y, 9, 3, 1, 5, 12); tree(y, 9, 15, 1, 4, 13); tree(y, -9, 3, 1, 4, 14);
    for (int sa : {-1, 1}) { y.object(StaticObjectBench, sa * 5, 15, 1, 3.f, 1.f, 1.f, 0, -1); y.object(StaticObjectBench, sa * 5, 3, 1, 3.f, 1.f, 1.f, 0, 1); lampPost(y, sa * 13, 0, 1, 4); lampPost(y, sa * 13, 18, 1, 4); }

    // The two halls: the library and the lecture hall, their cloister arcades on the lawn.
    for (int sa : {-1, 1}) {
        const int a0 = sa > 0 ? 18 : -28, a1 = a0 + 10, inner = sa > 0 ? a0 : a1;
        shell(y, a0, -6, a1, 24, 1, 13, 1, wall);
        for (int a = a0 + 1; a <= a1 - 1; ++a) for (int b = -5; b <= 23; ++b) { y.put(a, b, 0, Plank); y.put(a, b, 7, Plank); }
        gable(y, a0, -6, a1, 24, 14, tile, tileDark, wall, true);
        for (int b = -3; b <= 21; b += 4) for (int a : {a0, a1}) { pane(y, a, b, 3, 5, Glass); pane(y, a, b, 9, 11, a == inner ? amber : Glass); }
        for (int b = 8; b <= 10; ++b) for (int k = 1; k <= 4; ++k) y.air(inner, b, k);
        for (int b = -4; b <= 22; b += 4) { for (int k = 1; k <= 5; ++k) y.put(inner - sa * 3, b, k, k == 5 ? dark : wall); }
        for (int b = -4; b <= 22; ++b) for (int i = 1; i <= 3; ++i) y.put(inner - sa * i, b, 6, (i & 1) ? tile : tileDark);
        for (int b = -3; b <= 21; b += 3) {
            if (b >= 7 && b <= 11) continue;
            if (sa < 0) { y.object(StaticObjectCastleShelf1 + ((b + 3) / 3) % 3, a0 + 1, b, 1, 3.f, .8f, 2.4f, 1, 0); if (b % 2) y.object(StaticObjectDesktop, a0 + 6, b, 1, 3.f, 1.5f, 1.2f, 1, 0); }
            else { y.object(StaticObjectBench, a0 + 4, b, 1, 3.f, 1.f, 1.f, 0, -1); y.object(StaticObjectBench, a0 + 7, b, 1, 3.f, 1.f, 1.f, 0, -1); }
        }
        if (sa > 0) y.object(StaticObjectDesktop, a0 + 5, -4, 1, 3.f, 1.5f, 1.2f, 0, 1);
        chandelier(y, a0 + 5, 2, 7); chandelier(y, a0 + 5, 16, 7);
        flight(y, sa > 0 ? a1 - 2 : a0 + 1, 22, 0, -1, 7, 1, 2, 1, Plank, dark);
        y.lantern(a0 + 5, 9, 12, .1f);
    }
    // The gatehouse range across the front: the arch under a clock gable, a turret at each end.
    shell(y, -28, 25, 28, 31, 1, 11, 1, wall);
    for (int a = -27; a <= 27; ++a) for (int b = 26; b <= 30; ++b) { y.put(a, b, 0, ((a + b) & 1) ? Flag : FlagDark, BlockRoad); y.put(a, b, 6, Plank); }
    gable(y, -28, 25, 28, 31, 12, tile, tileDark, wall, false);
    for (int a = -3; a <= 3; ++a) for (int b = 25; b <= 31; ++b) for (int k = 1; k <= 7; ++k) if (k <= 5 || magnitude(a) <= 7 - k) y.air(a, b, k);
    for (int b : {25, 31}) for (int a = -24; a <= 24; a += 4) { if (magnitude(a) < 6) continue; pane(y, a, b, 2, 4, Glass); pane(y, a, b, 8, 10, b == 31 ? amber : Glass); }
    mass(y, -5, 30, 12, 5, 32, 19, wall);
    for (int a = -5; a <= 5; ++a) for (int b = 30; b <= 32; ++b) for (int k = 20; k <= 25; ++k) if (magnitude(a) <= 25 - k) y.put(a, b, k, k == 25 ? Gold : tile);
    for (int da = -2; da <= 2; ++da) for (int dk = -2; dk <= 2; ++dk) if (inRound(da, dk, 2)) y.put(da, 32, 16 + dk, (da == 0 && dk >= 0) || (dk == 0 && da >= 0 && da <= 1) ? Night : White);
    for (int sa : {-1, 1}) {
        roundTower(y, sa * 28, 31, 3, 1, 1, 22, wall, tile);
        for (int k = 3; k <= 9; ++k) y.put(sa * 5, 32, k, k == 9 ? Gold : accent);
        y.put(sa * 4, 32, 6, dark); y.lantern(sa * 4, 32, 5, .12f);
    }

    // The archmage's tower.
    for (int da = -TR - 2; da <= TR + 2; ++da) for (int db = -TR - 2; db <= TR + 2; ++db) {
        const bool in = inRound(da, db, TR), wide = inRound(da, db, TR + 2);
        if (!wide) continue;
        const bool rim = in && (!inRound(da + 1, db, TR) || !inRound(da - 1, db, TR) || !inRound(da, db + 1, TR) || !inRound(da, db - 1, TR));
        const bool crownRim = !inRound(da + 1, db, TR + 2) || !inRound(da - 1, db, TR + 2) || !inRound(da, db + 1, TR + 2) || !inRound(da, db - 1, TR + 2);
        const int a = TA + da, b = TB + db;
        const int spoke = da == 0 || db == 0 ? 1 : magnitude(da) == magnitude(db) ? 2 : 0;
        for (int k = 1; k <= TT - 14; ++k) {
            if (!in) break;
            if (rim) {
                const int in12 = (k - 1) % 12;
                if (spoke == 1 && in12 >= 5 && in12 <= 8 && k > 12) y.put(a, b, k, (k / 12) & 1 ? glow : amber);
                else if (in12 == 0) y.put(a, b, k, dark);
                else stone(y, a, b, k, wall);
            } else if ((k - 1) % 12 == 0) y.put(a, b, k, k == 1 ? carpet : Plank);
            else y.air(a, b, k);
        }
        // The observatory: two blocks proud on corbels, glazed all round.
        for (int k = TT - 16; k <= TT; ++k) {
            if (k < TT - 13) { if (!in && inRound(da, db, TR + (k - (TT - 17)) / 2 + 0)) y.put(a, b, k, dark); continue; }
            if (crownRim) y.put(a, b, k, (k >= TT - 9 && k <= TT - 4 && spoke != 2 && ((da + db) & 1)) ? glow : (k == TT - 13 || k == TT) ? dark : wall);
            else if (k == TT - 13 || k == TT) y.put(a, b, k, k == TT ? dark : Plank);
            else y.air(a, b, k);
        }
    }
    cone(y, TA, TB, TR + 3, TT + 1, tile, false);
    // The door, the stairs from floor to floor, the archmage's study.
    for (int a = -1; a <= 1; ++a) for (int b = TB + TR - 1; b <= TB + TR; ++b) for (int k = 2; k <= 5; ++k) y.air(a, b, k);
    for (int a = -2; a <= 2; ++a) for (int b = -6; b <= -5; ++b) y.put(a, b, 0, carpet, BlockRoad);
    for (int f = 0; f < 5; ++f) {
        const int k0 = 2 + f * 12;
        if (f & 1) flight(y, 5, TB + 3, -1, 0, 12, k0, 2, k0, Plank, dark); else flight(y, -6, TB - 3, 1, 0, 12, k0, 2, k0, Plank, dark);
        y.lantern(0, TB + 6, k0 + 6, .1f);
        for (int s = 0; s < 3; ++s) y.object(StaticObjectCastleShelf1 + (f + s) % 3, -3 + s * 3, TB - 7, k0, 3.f, .8f, 2.4f, 0, 1);
    }
    y.object(StaticObjectDesktop, 0, TB - 4, TT - 12, 3.f, 1.5f, 1.2f, 0, 1);
    for (int k = TT - 12; k <= TT - 9; ++k) y.put(0, TB + 2, k, k == TT - 9 ? glow : dark);      // the scrying stone on its stand
    chandelier(y, 0, TB, TT);
    // The crystals over the cone.
    const int CK = TT + 40;
    for (int i = -5; i <= 5; ++i) {
        const int half = (5 - magnitude(i)) * 3 / 5;
        for (int da = -half; da <= half; ++da) for (int db = -half; db <= half; ++db) if (magnitude(da) + magnitude(db) <= half) y.put(TA + da, TB + db, CK + i, (da || db || magnitude(i) == 5) ? glow : glowDeep);
    }
    for (int s = 0; s < 4; ++s) {
        const int da = s == 0 ? 7 : s == 1 ? -7 : 0, db = s == 2 ? 7 : s == 3 ? -7 : 0, k = CK - 5 + s * 3;
        for (int i = -2; i <= 2; ++i) y.put(TA + da, TB + db, k + i, magnitude(i) == 2 ? glowDeep : glow);
        y.put(TA + da + 1, TB + db, k, glow); y.put(TA + da - 1, TB + db, k, glow); y.put(TA + da, TB + db + 1, k, glow); y.put(TA + da, TB + db - 1, k, glow);
    }

    courtSpawn(y, Courtier, RacePlumekinMale, 0, TB - 2, TT - 12, "Archmage", true);
    courtSpawn(y, Courtier, RaceElfFemale, 2, TB + 4, 2, "Wizard", false);
    courtSpawn(y, Courtier, RaceGoblinFemale, -3, TB, 14, "Wizard", false);
    courtSpawn(y, Courtier, RaceElfMale, 3, TB, 26, "Wizard", false);
    courtSpawn(y, Courtier, RaceElfMale, -23, 4, 1, "Librarian", true);
    courtSpawn(y, Keeper, RaceHumanFemale, -22, 14, 1, "Scholar", false);
    courtSpawn(y, Keeper, RaceTidekinMale, 22, 0, 1, "Scholar", false);
    courtSpawn(y, Keeper, RaceVulpinFemale, 6, 12, 1, "Scholar", false);
    courtSpawn(y, Keeper, RaceDwarfMale, -6, 6, 1, "Scholar", false);
    courtSpawn(y, Courtier, RaceHumanMale, 23, -4, 1, "Lecturer", true);
    courtSpawn(y, RoyalGuard, RaceHumanMale, 5, 33, 1, "College Porter", true);
}
// ---- the royal gardens ----------------------------------------------------------------------------------
// The lawn between the canal and the arena, laid out for the court: a domed rotunda where the two walks
// cross, a hedge maze to one side and a long pool to the other, rose beds, statues of old kings on their
// plinths, cypresses along the hedge. Open on all four sides.
constexpr int GardensA = 39, GardensB = 30;
inline void statue(const Yard &y, int a, int b, int k, Rgb metal) {
    const Rgb plinth(236, 228, 210);
    for (int da = -1; da <= 1; ++da) for (int db = -1; db <= 1; ++db) y.put(a + da, b + db, k, tint(plinth, -22));
    y.put(a, b, k + 1, plinth); y.put(a, b, k + 2, plinth);
    for (int i = 3; i <= 6; ++i) y.put(a, b, k + i, metal);                 // legs, body, head
    y.put(a - 1, b, k + 5, metal); y.put(a + 1, b, k + 5, metal);          // shoulders
    y.put(a + 1, b, k + 6, metal); y.put(a + 1, b, k + 7, metal);          // an arm raised with its sword
    y.put(a, b, k + 7, Gold);                                              // the crown
}
inline void gardens(const Yard &y, Rgb accent) {
    const Rgb gravel(206, 196, 170), gravelDark(190, 180, 156), marble(232, 228, 216), marbleDark(200, 196, 186), bronze(150, 112, 62),
        rose(214, 60, 84), roseDark(170, 36, 60), lily(240, 236, 220);
    const int A = GardensA, B = GardensB;
    for (int a = -A; a <= A; ++a) for (int b = -B; b <= B; ++b) {
        const int r2 = a * a + b * b;
        const bool walk = magnitude(a) >= A - 3 || magnitude(b) >= B - 3 || magnitude(a) <= 2 || magnitude(b) <= 2 || (r2 >= 12 * 12 && r2 <= 15 * 15);
        if (walk) y.put(a, b, 0, ((a + b) & 1) ? gravel : gravelDark, BlockRoad);
        else y.put(a, b, 0, y.grass(a, b), BlockGrass);
    }
    // The hedge round it, open at the four walks, a lamp either side of each opening; cypresses within.
    for (int a = -A; a <= A; ++a) for (int b = -B; b <= B; ++b) {
        if (magnitude(a) != A && magnitude(b) != B) continue;
        if (magnitude(a) <= 3 || magnitude(b) <= 3) continue;
        y.put(a, b, 1, Hedge, BlockLeaves); y.put(a, b, 2, tint(Hedge, ((a + b) & 1) ? 8 : -6), BlockLeaves);
    }
    for (int s : {-1, 1}) for (int t : {-1, 1}) {
        lampPost(y, s * 5, t * (B - 1), 1, 4); lampPost(y, s * (A - 1), t * 5, 1, 4);
        for (int a = 10; a <= A - 6; a += 8) cypress(y, s * a, t * (B - 5), 1, 7);
    }
    // The rotunda: a round marble floor up three steps, eight columns, a dome of the city's colour.
    const int RK = 3;
    for (int da = -11; da <= 11; ++da) for (int db = -11; db <= 11; ++db) {
        const int r = int(std::sqrt(float(da * da + db * db)) + .5f);
        if (r > 11) continue;
        const int top = r <= 9 ? RK : r == 10 ? 2 : 1;
        for (int k = 1; k <= top; ++k) y.put(da, db, k, k == top ? (((da + db) & 1) ? marble : marbleDark) : marbleDark, k == top ? BlockRoad : BlockBuilding);
    }
    for (int i = 0; i < 8; ++i) {
        const double t = (i + .5) * 6.28318530718 / 8;
        const int ca = int(std::lround(std::cos(t) * 8.0)), cb = int(std::lround(std::sin(t) * 8.0));
        for (int k = RK + 1; k <= RK + 9; ++k) y.put(ca, cb, k, k == RK + 1 || k == RK + 9 ? marbleDark : marble);
    }
    for (int da = -10; da <= 10; ++da) for (int db = -10; db <= 10; ++db) {
        const float r = std::sqrt(float(da * da + db * db));
        if (r > 9.6f) continue;
        if (r > 7.4f) { y.put(da, db, RK + 10, marble); y.put(da, db, RK + 11, marbleDark); }
        const int rise = int(std::sqrt((std::max)(0.f, 9.6f * 9.6f - r * r)) * .8f + .5f);
        if (rise > 0) y.put(da, db, RK + 11 + rise, ((da + db) & 3) == 0 ? tint(accent, -22) : accent);
        if (rise > 1 && r > 7.4f) y.put(da, db, RK + 10 + rise, accent);
    }
    for (int k = RK + 20; k <= RK + 23; ++k) y.put(0, 0, k, Gold);
    // Under the dome, the founder in bronze; benches between the columns.
    statue(y, 0, 0, RK + 1, bronze);
    for (int s : {-1, 1}) { y.object(StaticObjectBench, s * 5, 0, RK + 1, 3.f, 1.f, 1.f, -s, 0); y.lantern(s * 3, 3, RK + 8, .1f); y.lantern(s * 3, -3, RK + 8, .1f); }
    // Rose beds in the four quarters by the ring walk.
    for (int s : {-1, 1}) for (int t : {-1, 1}) for (int da = 0; da <= 8; ++da) for (int db = 0; db <= 8; ++db) {
        const int a = s * (6 + da), b = t * (16 + db);
        if (b * t > B - 5 || a * a + b * b <= 16 * 16) continue;
        const bool rim = da == 0 || da == 8 || db == 0 || db == 8;
        if (rim) y.put(a, b, 1, Hedge, BlockLeaves);
        else if ((da + db) & 1) y.put(a, b, 1, ((da * 3 + db) % 4) ? rose : roseDark, BlockLeaves);
        else y.flowers(a, b, 1);
    }
    // Kings of old along the long walk.
    for (int s : {-1, 1}) for (int a : {18, 28}) for (int t : {-1, 1}) statue(y, s * a, t * 5, 1, (a == 18) ? bronze : marble);
    // The maze, west: square rings of hedge three high, their gaps turn about; a gold sundial at its heart.
    for (int a = -35; a <= -17; ++a) for (int b = 7; b <= 25; ++b) {
        const int da = a + 26, db = b - 16;                       // -9..9 about the maze's middle
        const int ring = (std::max)(magnitude(da), magnitude(db));
        if (ring > 9) continue;
        y.put(a, b, 0, ((a + b) & 1) ? gravel : gravelDark, BlockRoad);
        if (ring % 2 == 0 || ring < 2) continue;                  // hedges on rings 9, 7, 5, 3
        const int side = ring == 9 ? 0 : ring == 7 ? 2 : ring == 5 ? 1 : 3;      // which side each ring opens on
        const bool gap = side == 0 ? (db == -ring && magnitude(da) <= 1) : side == 1 ? (da == ring && magnitude(db) <= 1) :
                         side == 2 ? (db == ring && magnitude(da) <= 1) : (da == -ring && magnitude(db) <= 1);
        if (gap) continue;
        for (int k = 1; k <= 3; ++k) y.put(a, b, k, tint(Hedge, k == 3 ? 10 : ((a + b) & 1) ? 0 : -8), BlockLeaves);
    }
    y.put(-26, 16, 1, marble); y.put(-26, 16, 2, Gold);
    // Its twin, east of the walk on the same side: an orchard of blossom trees in rows.
    for (int a = 18; a <= 34; a += 8) for (int b = 9; b <= 23; b += 7) tree(y, a, b, 1, 4, unsigned(a * 7 + b));
    // The long pool, south side: water in a marble rim, lilies, a jet at each end; its mirror a lawn of beds.
    for (int s : {-1, 1}) {
        for (int a = 17; a <= 35; ++a) for (int b = -25; b <= -7; ++b) {
            const bool rim = a == 17 || a == 35 || b == -25 || b == -7;
            if (s > 0) {
                y.put(s * a, b, 0, marbleDark);
                y.put(s * a, b, 1, rim ? marble : Water, rim ? BlockBuilding : BlockWater);
                if (!rim && (a * 5 + b * 3) % 11 == 0) y.put(s * a, b, 2, lily, BlockLeaves);
            } else if (rim) y.put(s * a, b, 1, Hedge, BlockLeaves);
            else if (((a - 17) / 3 + (b + 25) / 3) & 1) { if ((a + b) & 1) y.flowers(s * a, b, 1); }
            else if (((a + b) & 3) == 0) y.put(s * a, b, 1, ((a + b) & 4) ? rose : accent, BlockLeaves);
        }
        if (s > 0) for (int b : {-22, -10}) { for (int k = 1; k <= 3; ++k) y.put(26, b, k, k == 1 ? marble : Water, k == 1 ? BlockBuilding : BlockWater); }
        y.object(StaticObjectBench, s * 26, -5, 1, 3.f, 1.f, 1.f, 0, -1);
    }
    for (int s : {-1, 1}) for (int t : {-1, 1}) y.object(StaticObjectBench, s * 4, t * 22, 1, 3.f, 1.f, 1.f, -s, 0);

    courtSpawn(y, Keeper, RaceHumanMale, 12, -5, 1, "Royal Gardener", false);
    courtSpawn(y, Courtier, RaceHumanFemale, 3, 6, RK + 1, "Duchess", false);
    courtSpawn(y, Courtier, RaceElfMale, -4, -5, RK + 1, "Court Poet", true);
    courtSpawn(y, Courtier, RaceDwarfMale, 22, -5, 1, "Baron", false);
    courtSpawn(y, Courtier, RaceVulpinFemale, -22, 3, 1, "Baroness", false);
    courtSpawn(y, Keeper, RaceHumanFemale, -26, 5, 1, "Maze Keeper", true);
    courtSpawn(y, RoyalGuard, RaceHumanMale, 5, B + 1, 1, "Garden Guard", true);
    courtSpawn(y, RoyalGuard, RaceHumanFemale, -5, -B - 1, 1, "Garden Guard", true);
}

// ---- the tourney field ----------------------------------------------------------------------------------
// East of the basin on the south bank: the lists with their tilt barrier, a roofed grandstand along one
// side, six striped pavilions along the other, the butts, the quintain, horses and knights.
constexpr int TourneyA = 42, TourneyB = 27;
inline void pavilion(const Yard &y, int a, int b, Rgb cloth, int doorB) {
    const Rgb pale(238, 232, 214);
    for (int da = -5; da <= 5; ++da) for (int db = -5; db <= 5; ++db) {
        const float r = std::sqrt(float(da * da + db * db));
        if (r > 5.3f) continue;
        const bool wall = r > 3.6f && r <= 4.6f;
        const bool stripe = ((int(std::floor(std::atan2(float(db), float(da)) * 2.55f + 16.f))) & 1) != 0;
        if (r <= 4.6f) y.put(a + da, b + db, 0, Plank);
        if (wall && !(db == doorB * 4 && magnitude(da) <= 1)) for (int k = 1; k <= 4; ++k) y.put(a + da, b + db, k, stripe ? cloth : pale);
        const int rise = int((5.3f - r) * 1.5f);
        y.put(a + da, b + db, 5 + rise, stripe ? cloth : pale);
        if (r <= 4.6f && rise > 0) y.put(a + da, b + db, 4 + rise, stripe ? cloth : pale);
    }
    for (int k = 1; k <= 15; ++k) y.put(a, b, k, k >= 13 ? Gold : DarkWood);
    for (int i = 1; i <= 3; ++i) { y.put(a + i, b, 15, cloth); y.put(a + i, b, 14, cloth); }
    y.lantern(a, b - doorB, 4, .1f);
}
inline void tourney(const Yard &y, Rgb accent) {
    const Rgb sandA(214, 196, 150), sandB(204, 186, 142), pale(238, 232, 214), red(196, 44, 40), blue(48, 84, 176), green(52, 128, 70), purple(120, 64, 160), gold(214, 170, 50);
    const int A = TourneyA, B = TourneyB;
    for (int a = -A; a <= A; ++a) for (int b = -B; b <= B; ++b) {
        const bool lists = magnitude(a) <= 32 && magnitude(b) <= 5;
        const bool walk = magnitude(a) >= A - 2 || magnitude(b) >= B - 2 || (magnitude(b) >= 7 && magnitude(b) <= 9 && magnitude(a) <= 36) || magnitude(a) <= 1;
        if (lists) y.put(a, b, 0, ((a + b) & 1) ? sandA : sandB, BlockSand);
        else if (walk) y.put(a, b, 0, ((a + b) & 1) ? Flag : FlagDark, BlockRoad);
        else y.put(a, b, 0, y.grass(a, b), BlockGrass);
    }
    // The tilt: a cloth barrier down the middle of the lists, a rail round them, a mast at each end.
    for (int a = -26; a <= 26; ++a) { y.put(a, 0, 1, (a / 2) & 1 ? accent : pale); y.put(a, 0, 2, (a / 2) & 1 ? pale : accent); if (a % 13 == 0) y.put(a, 0, 3, Gold); }
    for (int a = -32; a <= 32; ++a) for (int t : {-1, 1}) {
        if (magnitude(a) <= 2) continue;
        if (a % 4 == 0) { y.put(a, t * 6, 1, Timber); y.put(a, t * 6, 2, Timber); } else y.put(a, t * 6, 2, Plank);
    }
    for (int s : {-1, 1}) { standard(y, s * 33, 0, 1, 12, -s, 0, accent, 5, 4); for (int b = -5; b <= 5; ++b) if (magnitude(b) >= 3) y.put(s * 33, b, 2, Plank); }
    // The grandstand: five tiers under a striped awning, the royal box in the middle of it.
    for (int a = -24; a <= 24; ++a) for (int b = -22; b <= -11; ++b) {
        const int tier = (std::min)(5, (-11 - b) / 2 + 1), top = tier * 2 - 1;
        const bool box = magnitude(a) <= 4;
        for (int k = 1; k <= top; ++k) y.put(a, b, k, k == top ? (box ? red : ((a + b) & 1) ? Plank : Cut) : Timber);
        const bool post = (magnitude(a) == 24 || magnitude(a) == 12 || magnitude(a) == 5) && (b == -22 || b == -11);
        if (post) for (int k = top + 1; k <= 15; ++k) y.put(a, b, k, box ? Gold : DarkWood);
        y.put(a, b, 16 + (b + 22) / 6, box ? gold : ((a + 24) / 3) & 1 ? accent : pale);
        if (b == -22) for (int k = 10; k <= 15; ++k) y.put(a, b - 1, k, ((a + 24) / 3) & 1 ? accent : pale);
        if (b == -11 && !post) y.put(a, b + 1, 1, Timber);
    }
    for (int s : {-1, 1}) { y.put(s * 2, -18, 8, Gold); y.put(s * 2, -19, 8, Gold); y.put(s * 2, -19, 9, Gold); y.put(s * 2, -19, 10, accent); }
    for (int s : {-1, 1}) flight(y, s * 25, -12, 0, -1, 9, 1, 2, 1, Plank, Timber);
    // The pavilions across the lists from it.
    const Rgb cloths[6] = {red, blue, gold, green, purple, accent};
    for (int i = 0; i < 6; ++i) pavilion(y, -35 + i * 14, 17, cloths[i], -1);
    // The butts at one end, the quintain at the other; racks and stores by the pavilions.
    for (int b : {-18, -12}) for (int da = 0; da <= 1; ++da) for (int k = 1; k <= 3; ++k) y.put(36 + da, b, k, da == 0 && k == 2 ? red : k == 3 ? HayDark : Hay);
    for (int b : {-18, -12}) for (int k = 1; k <= 3; ++k) { y.put(36, b - 1, k, k == 2 ? pale : Hay); y.put(36, b + 1, k, k == 2 ? pale : Hay); }
    for (int k = 1; k <= 4; ++k) y.put(-37, -15, k, DarkWood);
    for (int da = -2; da <= 2; ++da) y.put(-37 + da, -15, 5, da == -2 ? red : da == 2 ? Hay : DarkWood);
    for (int i = 0; i < 5; ++i) { y.object(i & 1 ? StaticObjectBarrel : StaticObjectCrate, -28 + i * 14, 10, 1, 1.4f, 1.4f, 1.5f); }
    for (int s : {-1, 1}) { lampPost(y, s * 3, B - 1, 1, 4); lampPost(y, s * 3, -B + 1, 1, 4); lampPost(y, s * 36, 8, 1, 4); }
    horse(y, -22, 3, 1); horse(y, 22, -3, 1); horse(y, -30, 11, 1); horse(y, 30, 11, 1);

    courtSpawn(y, Courtier, RaceHumanMale, 0, -8, 1, "Herald", true);
    courtSpawn(y, Courtier, RaceDwarfMale, 8, 8, 1, "Tourney Marshal", true);
    courtSpawn(y, RoyalGuard, RaceHumanMale, -19, 3, 1, "Tourney Knight", true);
    courtSpawn(y, RoyalGuard, RaceOrcMale, 19, -3, 1, "Tourney Knight", true);
    courtSpawn(y, RoyalGuard, RaceElfFemale, -27, 11, 1, "Tourney Knight", false);
    courtSpawn(y, RoyalGuard, RaceLizardmanMale, 27, 11, 1, "Tourney Knight", false);
    courtSpawn(y, Keeper, RaceGoblinMale, -14, 11, 1, "Squire", false);
    courtSpawn(y, Keeper, RaceHumanFemale, 33, -15, 1, "Fletcher", true);
    const int seats[][2] = {{-18, -14}, {-10, -16}, {9, -14}, {17, -18}, {-21, -20}, {13, -20}, {-7, -12}, {21, -12}};
    for (const auto &s : seats) courtSpawn(y, Keeper, (s[0] & 1) ? RaceHumanFemale : (s[0] & 2) ? RaceDwarfFemale : RacePlumekinMale, s[0], s[1], ((std::min)(5, (-11 - s[1]) / 2 + 1)) * 2, "Spectator", false);
}
} // namespace grand
