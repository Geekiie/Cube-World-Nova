// 2.2.16 (the player: "I cant find any enemies in the dungeon, its big but it feels empty. Same for the
// overworld."): roaming wild groups for the open country. Included by WorldGeneration.cpp after
// RareElites.inl (it uses that file's footing, offRoad and kit), inside namespace cube. Revision-7 living
// worlds, host (named) worlds only, no rand() draw.
//
// Where the country stood (notes229\ambushes.md, after 2.2.9-2.2.15): Alpha's 3 x 3 wild grid loses a
// quarter of its cells at random, two thirds of the grass ones to harvestable plants (2.2.9 gave half of
// those back), the bands were cut to a third (2.2.9), wildlife is active 5:00-20:00 only, and much of a
// group is peaceful. That left about 2.7-3.6 fighting animals in a 256 x 256 zone by day, under one in
// view at a time across open country.
//
// Now each open zone also keeps RoamSlots day groups of its country's fighting wildlife (2-4 each, the
// country's level), at seeded dry spots away from roads, towns, camps and the Crown, each member on its
// own footing. They are ordinary wild spawns (no tag), so they wander, sleep, flee and fight with their
// race's style (FoeTactics.inl) like the rest, and appear only out of a traveler's sight (FoeSpawns.h).
// With them a meadow zone holds about 9-12 fighting animals by day: a group or two in view across open
// country, not a crowd. The starter meadow (bands::StarterSafeRadius) keeps gentle level-1 groups only.
//
// Save slots: the groups are appended right after the rare elites and before the base count, like them;
// Zone::m_roamFirst / m_roamCount let a zone saved before 2.2.16 keep its timers (Serializer.cpp).

namespace roam {

constexpr int RoamSlots = 4;

struct Kind { int race; unsigned weight; int fewest, most; };

// The day's fighting wildlife of each country (Alpha's races of that land), weights and group sizes.
inline const Kind *dayRoster(night::Country c, int &count)
{
    static const Kind meadow[] = {{RaceWolf,16,2,3},{RaceGreenSlime,12,2,4},{RaceRadishCreature,10,2,3},
                                  {RaceOnionling,8,2,3},{RacePlantCreature,8,1,2},{RaceLemonBeetle,10,1,3},
                                  {RacePlainRunner,10,1,2},{RaceRaccoon,6,1,2},{RaceSquirrel,6,1,3},
                                  {RacePorcupine,6,1,2},{RaceBarkBeetle,8,1,2}};
    static const Kind desert[] = {{RaceDesertRunner,14,1,2},{RaceDesertOnionling,12,2,3},{RaceFireBeetle,12,1,3},
                                  {RaceYellowSlime,10,2,4},{RaceSandHorror,8,1,1},{RaceSnoutBeetle,8,1,2},
                                  {RaceDevourer,6,1,1},{RaceSpitter,6,1,2}};
    static const Kind jungle[] = {{RacePanther,10,1,2},{RaceLeafRunner,12,1,2},{RaceBiter,10,1,2},
                                  {RaceInsectGuard,10,1,2},{RacePinkSlime,10,2,4},{RaceMonkey,12,2,3},
                                  {RacePlantCreature,8,1,2},{RaceCrocodile,5,1,1},{RaceBarkBeetle,8,1,2}};
    static const Kind cold[] = {{RaceWolf,20,2,3},{RaceSnowRunner,14,1,2},{RaceBlueSlime,12,2,4},
                                {RacePorcupine,6,1,2},{RaceLemonBeetle,6,1,2}};
    static const Kind savanna[] = {{RaceSkullBull,10,1,2},{RacePlainRunner,12,1,2},{RaceWolf,10,2,3},
                                   {RacePanther,8,1,2},{RaceYellowSlime,8,2,3},{RaceFireBeetle,8,1,2},
                                   {RaceRaccoon,6,1,2},{RaceRadishCreature,8,2,3}};
    static const Kind dead[] = {{RaceSkeleton,6,1,2},{RaceBarkBeetle,12,1,3},{RaceSpikeCreature,10,1,2},
                                {RaceInsectGuard,10,1,2},{RaceFireBeetle,10,1,2},{RaceDevourer,8,1,1},
                                {RacePinkSlime,8,2,3}};
    static const Kind marsh[] = {{RaceCrocodile,8,1,1},{RaceGreenSlime,12,2,4},{RacePlantCreature,10,1,2},
                                 {RaceMosquito,8,2,3},{RaceBiter,10,1,2},{RaceLemonBeetle,8,1,2},
                                 {RaceRadishCreature,8,2,3}};
    static const Kind spore[] = {{RacePinkSlime,12,2,4},{RaceOnionling,10,2,3},{RacePlantCreature,12,1,2},
                                 {RaceBiter,8,1,2},{RaceInsectGuard,8,1,2},{RaceRadishCreature,10,2,3}};
    // The starter meadow: Alpha's gentle level-1 fighters (slimes, radishes, onionlings, squirrels).
    static const Kind starter[] = {{RaceGreenSlime,30,2,3},{RaceRadishCreature,24,2,3},{RaceOnionling,18,1,2},
                                   {RaceSquirrel,14,1,2},{RaceLemonBeetle,14,1,2}};
    switch (c) {
    case night::Desert: count = int(sizeof(desert) / sizeof(*desert)); return desert;
    case night::Jungle: count = int(sizeof(jungle) / sizeof(*jungle)); return jungle;
    case night::Cold: count = int(sizeof(cold) / sizeof(*cold)); return cold;
    case night::Savanna: count = int(sizeof(savanna) / sizeof(*savanna)); return savanna;
    case night::Dead: count = int(sizeof(dead) / sizeof(*dead)); return dead;
    case night::Marsh: count = int(sizeof(marsh) / sizeof(*marsh)); return marsh;
    case night::Spore: count = int(sizeof(spore) / sizeof(*spore)); return spore;
    case night::Starter: case night::StarterNight: count = int(sizeof(starter) / sizeof(*starter)); return starter;
    default: count = int(sizeof(meadow) / sizeof(*meadow)); return meadow;
    }
}

inline const Kind &dayPick(night::Country c, unsigned key, int &members)
{
    int count = 0;
    const Kind *row = dayRoster(c, count);
    unsigned total = 0;
    for (int i = 0; i < count; ++i) total += row[i].weight;
    unsigned roll = key % (total ? total : 1u);
    int chosen = count - 1;
    for (int i = 0; i < count; ++i) {
        if (roll < row[i].weight) { chosen = i; break; }
        roll -= row[i].weight;
    }
    const Kind &k = row[chosen];
    members = k.fewest + int((key >> 13) % unsigned(k.most - k.fewest + 1));
    return k;
}

// Appends this zone's roaming groups. `civic` answers whether a column belongs to a town's inhabited
// approach or a council yard; `structures` are the camps and portals placed earlier (kept 24 blocks off).
template <class Civic>
void populate(World &w, Zone &z, bool compact, bool townZone, const std::list<plasma::Vector<3, Fixed>> &structures,
              Civic civic)
{
    if (!w.m_livingGeography || w.m_marketTerritories < 7 || !w.shownWorld() || townZone || z.m_depthTownX >= 0)
        return;
    const int zx = z.m_position[0], zy = z.m_position[1], bx = zx * elites::ZoneBlocks, by = zy * elites::ZoneBlocks;
    {
        const auto crown = wollay::crownPlan(w.m_generationSeed, w.m_livingGeography);
        if (std::abs(crown.cx / elites::ZoneBlocks - zx) <= 2 && std::abs(crown.cy / elites::ZoneBlocks - zy) <= 2)
            return;
    }
    frontier::dressNight(z, unsigned(w.m_generationSeed));
    const unsigned seed = unsigned(w.m_generationSeed) ^ 0x726f616du; // "roam"
    const std::size_t first = z.m_spawns.size();
    // A zone's creature ids are its spawn index under 256 (generationKey): never run past it.
    constexpr std::size_t IndexRoom = 248;
    if (first + 4 > IndexRoom) return;
    static const Creature::PlayerData style = [] { Creature::PlayerData p; p.race = -1; return p; }();
    for (int slot = 0; slot < RoamSlots; ++slot) {
        int px = 0, py = 0, pz = 0;
        bool found = false;
        unsigned key = 0;
        for (int tries = 0; tries < 6 && !found; ++tries) {
            key = wollay::landHash(seed, zx * 16 + slot * 3 + tries * 97, zy);
            // Each slot keeps to its own quarter of the zone, so the groups spread out.
            px = bx + (slot & 1) * 128 + 16 + int(key % 96u);
            py = by + (slot >> 1) * 128 + 16 + int((key >> 8) % 96u);
            int h = 0;
            if (!elites::footing(w, z, px, py, compact, h)) continue;
            if (w.recordInfluence(px, py) > 0.f || wollay::crownCivicGround(px, py) || civic(px, py)) continue;
            if (!elites::offRoad(w, z, px, py, 9)) continue;
            bool crowded = false;
            for (const auto &at : structures) {
                const float dx = float(Fixed(px) - at[0]), dy = float(Fixed(py) - at[1]);
                if (dx * dx + dy * dy < 24.f * 24.f) { crowded = true; break; }
            }
            if (crowded) continue;
            pz = h;
            found = true;
        }
        if (!found) continue;
        Field *column = w.getField(px, py, &z);
        if (!column) continue;
        const bool starter = bands::starterSafe(px, py);
        const auto land = starter ? wollay::Land{} :
            wollay::landAt(w.m_generationSeed, px, py, w.m_compactSettlements, true);
        const night::Country country = starter ? night::Starter :
            night::countryOf(land.biome, w.terrainTemperature(px, py, &z), w.terrainHumidity(px, py, &z), column->firelands);
        const auto trip = starter ? frontier::Passage{} :
            frontier::passage(unsigned(w.m_generationSeed), px, py, key, false);
        const auto *trail = trip.mixed ? &frontier::trail(country, wollay::wildBiome(land), trip.path) : nullptr;
        int members = 1;
        const Kind &kind = dayPick(country, key >> 5, members);
        const int level = (std::max)(1, wollay::encounterLevel(w.m_generationSeed, px, py, key >> 3,
                                                               w.m_compactSettlements, true));
        for (int m = 0; m < members && z.m_spawns.size() < IndexRoom; ++m) {
            int fx = px, fy = py, fz = pz;
            if (m) {
                // Each follower on its own footing about the first, within 3 blocks of its height.
                const float angle = float(m) * 6.2831853f / float(members) + float(key % 360u) * .0174533f;
                const int tx = px + int(std::cos(angle) * 5.f), ty = py + int(std::sin(angle) * 5.f);
                int th = 0;
                if (elites::footing(w, z, tx, ty, compact, th) && std::abs(th - pz) <= 3) { fx = tx; fy = ty; fz = th; }
                else { fx = px + (m & 1 ? 2 : -2); }
            }
            Spawn *s = new Spawn;
            s->position = plasma::Vector<3, Fixed>(Fixed(fx) + Fixed(.5f), Fixed(fy) + Fixed(.5f), Fixed(fz));
            s->race = trail ? frontier::memberRace(*trail, trip, m) : kind.race;
            s->level = level;
            s->hostilityType = HostilityEnemy;
            s->rotation = float((key >> (7 + m)) % 360u);
            s->activeFrom = night::DayFrom;
            s->activeUntil = night::DayUntil;
            s->creatureId = generationKey(zx, zy, int(z.m_spawns.size()));
            fillAppearance(s->race, s->appearance, &style);
            elites::kit(*s);
            frontier::dressDay(*s, trip, trail, m);
            z.m_spawns.push_back(s);
        }
    }
    if (z.m_spawns.size() > first) {
        z.m_roamFirst = int(first);
        z.m_roamCount = int(z.m_spawns.size() - first);
    }
}

} // namespace roam
