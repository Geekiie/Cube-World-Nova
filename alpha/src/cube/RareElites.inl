// Rare out-of-band enemies (RareElites.h): generation, the host's growl and aura, and the long
// rest after a kill. Included by WorldGeneration.cpp inside namespace cube; the spawns are made
// in World::generateZone after the base spawns' looks and gear, without a rand() draw.
// WorldGeneration.cpp includes RareElites.h, WanderingBands.h and WollayCrown.h at its top.

namespace elites {

namespace {

constexpr int ZoneBlocks = 256;

bool dryNatural(int t) { return t == BlockGrass || t == BlockGround || t == BlockSand || t == BlockSnow || t == BlockRock; }

// The standing height of a column of this zone, or false for water, a paved or built surface,
// a column outside the zone or a compact-terrain basin.
bool footing(World &w, Zone &z, int x, int y, bool compact, int &height)
{
    const int bx = z.m_position[0] * ZoneBlocks, by = z.m_position[1] * ZoneBlocks;
    if (x < bx + 2 || y < by + 2 || x >= bx + ZoneBlocks - 2 || y >= by + ZoneBlocks - 2) return false;
    Field *column = w.getField(x, y, &z);
    if (!column) return false;
    int h = column->m_groundZ;
    for (int step = 0; step < 64 && w.getBlock(x, y, h, &z).isSolid(); ++step) h++;
    if (compact && h < 0) return false;
    if (w.getBlock(x, y, h, &z).blockType() == BlockWater || w.getBlock(x, y, h + 1, &z).blockType() == BlockWater)
        return false;
    if (!dryNatural(w.getBlock(x, y, h - 1, &z).blockType())) return false;
    height = h;
    return true;
}

// No road or built surface within `clear` blocks (rings every 3 blocks, eight directions).
bool offRoad(World &w, Zone &z, int x, int y, int clear)
{
    static const int dirs[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
    const int bx = z.m_position[0] * ZoneBlocks, by = z.m_position[1] * ZoneBlocks;
    for (int r = 0; r <= clear; r += 3) {
        for (int d = 0; d < (r ? 8 : 1); ++d) {
            const int sx = x + dirs[d][0] * r, sy = y + dirs[d][1] * r;
            if (sx < bx || sy < by || sx >= bx + ZoneBlocks || sy >= by + ZoneBlocks) continue;
            Field *column = w.getField(sx, sy, &z);
            if (!column) continue;
            int h = column->m_groundZ;
            for (int step = 0; step < 64 && w.getBlock(sx, sy, h, &z).isSolid(); ++step) h++;
            const int t = w.getBlock(sx, sy, h - 1, &z).blockType();
            if (t == BlockRoad || t == BlockBuilding) return false;
        }
    }
    return true;
}

struct Site { int x = 0, y = 0, z = 0, country = night::Meadow, top = 1; };

template <class Civic>
bool site(World &w, Zone &z, int x, int y, bool compact, int clear, Civic &civic, Site &out)
{
    int h = 0;
    if (!footing(w, z, x, y, compact, h)) return false;
    if (w.recordInfluence(x, y) > 0.f || wollay::crownCivicGround(x, y) || civic(x, y)) return false;
    const int top = wollay::encounterLevel(w.m_generationSeed, x, y, 3u, w.m_compactSettlements, true);
    // The starter meadow keeps its gentle start while its band is below level 5.
    if (bands::starterSafe(x, y) && top < 5) return false;
    if (!offRoad(w, z, x, y, clear)) return false;
    Field *column = w.getField(x, y, &z);
    out.x = x; out.y = y; out.z = h; out.top = top;
    out.country = night::countryOf(wollay::landAt(w.m_generationSeed, x, y, w.m_compactSettlements, true).biome,
                                   w.terrainTemperature(x, y, &z), w.terrainHumidity(x, y, &z), column->firelands);
    return true;
}

Spawn *place(Zone &z, const Site &s, int race, int level, int tag, float rotation)
{
    Spawn *spawn = new Spawn;
    spawn->position = plasma::Vector<3, Fixed>(Fixed(s.x) + Fixed(.5f), Fixed(s.y) + Fixed(.5f), Fixed(s.z));
    spawn->race = race;
    spawn->level = (std::max)(1, level);
    spawn->hostilityType = HostilityEnemy;
    spawn->rotation = rotation;
    spawn->questZone = plasma::Vector<3, int>(z.m_position[0], z.m_position[1], tag);
    z.m_spawns.push_back(spawn);
    return spawn;
}

// Followers round a leader, each on its own dry footing (or beside the leader).
void ring(World &w, Zone &z, const Site &s, bool compact, int race, int level, int members, int tag, unsigned key,
          std::vector<Spawn *> &out)
{
    for (int m = 1; m < members; ++m) {
        const float angle = float(m) * 6.2831853f / float(members) + float(key % 360u) * .0174533f;
        Site at = s;
        int h = 0;
        const int fx = s.x + int(std::cos(angle) * 4.5f), fy = s.y + int(std::sin(angle) * 4.5f);
        if (footing(w, z, fx, fy, compact, h) && std::abs(h - s.z) <= 3) { at.x = fx; at.y = fy; at.z = h; }
        else { at.x = s.x + (m & 1 ? 2 : -2); }
        out.push_back(place(z, at, race, level - (m & 1), tag | (m & 15), float((key >> (m + 3)) % 360u)));
    }
}

// Alpha's kit and stat multipliers of each race (World::equip), set without its rand() draws.
void kit(Spawn &s)
{
    auto arm = [&](Item &it, int id, int material) {
        it = Item(); it.category = ItemCategoryWeapon; it.id = (unsigned char)id; it.material = (unsigned char)material;
        it.level = (short)s.level;
    };
    auto &m = s.multipliers;
    switch (s.race) {
    case RaceTroll: case RaceYeti:
        s.specialSkills.push_back(AbilityQuake); s.specialSkills.push_back(Ability93);
        arm(s.equipment.weaponRight, WeaponGreatmace, ItemMaterialWood);
        m.hp = 2500.f; m.damage = 6.f; m.armor = 5.f; m.resistance = 5.f; m.attackSpeed = .75f;
        break;
    case RaceCyclops:
        s.specialSkills.push_back(AbilityCyclone); s.specialSkills.push_back(Ability93);
        arm(s.equipment.weaponRight, WeaponFist, ItemMaterialIron); arm(s.equipment.weaponLeft, WeaponFist, ItemMaterialIron);
        m.hp = 2500.f; m.damage = 6.f; m.armor = 5.f; m.resistance = 5.f; m.attackSpeed = .5f;
        break;
    case RaceDarkTroll:
        s.specialSkills.push_back(AbilityCyclone); s.specialSkills.push_back(Ability93); s.specialSkills.push_back(AbilityQuake);
        arm(s.equipment.weaponRight, WeaponMace, ItemMaterialBone); arm(s.equipment.weaponLeft, WeaponMace, ItemMaterialBone);
        m.hp = 2500.f; m.damage = 6.f; m.armor = 5.f; m.resistance = 5.f; m.attackSpeed = .5f;
        break;
    case RaceSnowGolem: case RaceEmberGolem:
        m.hp = 2500.f; m.damage = 6.f; m.armor = 5.f; m.resistance = 5.f; m.attackSpeed = .5f;
        break;
    case RaceLich:
        s.specialSkills.push_back(AbilitySummon);
        s.summonAppearanceMode = SummonSelectedRace;
        s.summonRaces.push_back(RaceSkeleton); s.summonRaces.push_back(RaceZombie);
        m.hp = 2500.f; m.damage = 5.f; m.armor = 4.f; m.resistance = 5.f;
        break;
    case RaceMinotaur:
        arm(s.equipment.weaponRight, WeaponSword, ItemMaterialIron); arm(s.equipment.weaponLeft, WeaponSword, ItemMaterialIron);
        m.hp = 250.f; m.armor = 3.f; m.resistance = 3.f;
        s.specialSkills.push_back(AbilityCyclone);
        break;
    case RaceRockling:
        m.attackSpeed *= .5f; m.hp = 250.f; m.damage = 3.f; m.armor = 3.f; m.resistance = 3.f;
        break;
    case RaceSkullBull:
        m.hp = 250.f; m.damage = 2.f; m.armor = 3.f; m.resistance = 3.f;
        s.specialSkills.push_back(AbilityHornCharge);
        break;
    case RaceSkeleton: case RaceWerewolf:
        m.hp = 400.f; m.damage = 1.5f; m.armor = 3.f; m.resistance = 3.f;
        s.specialSkills.push_back(Ability93);
        break;
    default:
        break;
    }
}

// A weapon or armour piece of the given level and quality, chosen by the key.
Item reward(unsigned key, int level, int rarity)
{
    Item it;
    it.level = (short)(std::max)(1, level);
    it.rarity = (unsigned char)rarity;
    it.modifier = key >> 3;
    static const int weapons[][2] = {{WeaponSword, ItemMaterialIron}, {WeaponAxe, ItemMaterialIron}, {WeaponMace, ItemMaterialIron},
                                     {WeaponGreatsword, ItemMaterialIron}, {WeaponGreataxe, ItemMaterialIron},
                                     {WeaponGreatmace, ItemMaterialIron}, {WeaponDagger, ItemMaterialIron},
                                     {WeaponLongsword, ItemMaterialIron}, {WeaponBow, ItemMaterialWood},
                                     {WeaponCrossbow, ItemMaterialWood}, {WeaponStaff, ItemMaterialWood},
                                     {WeaponWand, ItemMaterialWood}, {WeaponShield, ItemMaterialIron}};
    static const int cloth[] = {ItemMaterialIron, ItemMaterialLinen, ItemMaterialSilk, ItemMaterialCotton};
    static const int pieces[] = {ItemCategoryChest, ItemCategoryShoulder, ItemCategoryHands, ItemCategoryFeet};
    if ((key >> 1) & 1) {
        const auto &w = weapons[(key >> 5) % 13u];
        it.category = ItemCategoryWeapon; it.id = (unsigned char)w[0]; it.material = (unsigned char)w[1];
    } else {
        it.category = (unsigned char)pieces[(key >> 5) % 4u]; it.id = 0; it.material = (unsigned char)cloth[(key >> 9) % 4u];
    }
    return it;
}

void coins(Spawn &s, int material, int amount)
{
    if (amount <= 0) return;
    Item coin;
    coin.category = ItemCategoryCoin; coin.id = CoinCoin; coin.material = (unsigned char)material; coin.level = (short)amount;
    s.inventory.add(coin);
}

// 2.2.15 (CustomizationBench.h): a spirit cube for the customization bench, as Alpha's tinted elites
// carry one (WorldGeneration's elite coin); its element from the beast's key, its level the
// beast's own. No rand().
void spirit(Spawn &s, unsigned key, int level)
{
    Item cube;
    cube.category = ItemCategoryMaterial; cube.id = MaterialItemSpirit;
    cube.material = (unsigned char)(ItemMaterialFireSpirit + int((key >> 7) % 4u));
    cube.level = (short)(std::max)(1, level); cube.rarity = ItemRarityBlue;
    s.inventory.add(cube);
}

// A beast's or leader's size: small bodies grow most.
float grow(const Spawn &s, float small, float middle, float large)
{
    const float width = s.appearance.size[0];
    return width < 3.f ? small : width < 5.f ? middle : large;
}

void scaleBody(Spawn &s, float f) { s.appearance.size *= f; }

} // namespace

// Revision-7 living worlds: appends this zone's elite group, legendary beast and night hunter.
// `civic` answers whether a column belongs to a town's inhabited approach or a council yard.
// A town's zones and the Crown's are left alone: their later actors (crown homes, town depths,
// the red watch) are appended after the base spawns, so nothing here may shift their slots.
template <class Civic>
void populate(World &w, Zone &z, bool compact, bool townZone, Civic civic)
{
    if (!w.m_livingGeography || w.m_marketTerritories < 7 || w.m_name.empty() || townZone || z.m_depthTownX >= 0) return;
    const unsigned seed = unsigned(w.m_generationSeed);
    const int zx = z.m_position[0], zy = z.m_position[1], bx = zx * ZoneBlocks, by = zy * ZoneBlocks;
    {
        const auto crown = wollay::crownPlan(w.m_generationSeed, w.m_livingGeography);
        if (std::abs(crown.cx / ZoneBlocks - zx) <= 3 && std::abs(crown.cy / ZoneBlocks - zy) <= 3) return;
    }
    const std::size_t first = z.m_spawns.size();
    struct Made { Spawn *s; int role; unsigned key; };  // role 0 elite, 1 legend, 2 hunter
    std::vector<Made> made;

    // Elite group.
    const unsigned key = zoneKey(seed, zx, zy);
    if (eliteRoll(key) < 1.f / 28.f) {
        Site s;
        bool found = false;
        for (int i = 0; i < 12 && !found; ++i) {
            const unsigned h = wollay::landHash(key, i, 0x51);
            found = site(w, z, bx + 24 + int(h % 208u), by + 24 + int((h >> 8) % 208u), compact, EliteRoadClear, civic, s);
        }
        if (found && eliteZone(key, s.country)) {
            int count = 0, members = 1;
            const Kind *row = eliteKinds(s.country, count);
            const Kind &kind = pickKind(row, count, pickKey(key), members);
            const int level = s.top + eliteOffset(key);
            const int tag = Tag | EliteMark | (s.country << 4);
            Spawn *lead = place(z, s, kind.race, level, tag | LeaderBit, float(key % 360u));
            char name[48];
            eliteName(name, key >> 3, kind.noun, false);
            lead->setName(name);
            made.push_back({lead, 0, key});
            std::vector<Spawn *> group;
            ring(w, z, s, compact, kind.race, level, members, tag, key, group);
            for (Spawn *f : group) made.push_back({f, 0, key ^ unsigned(f->questZone[2])});
        }
    }

    // Legendary beast, in the lair zone of a region that keeps one.
    int lairX = 0, lairY = 0;
    const int rx = zx / RegionZones, ry = zy / RegionZones;
    if (legendRegion(seed, rx, ry, lairX, lairY) && lairX == zx && lairY == zy) {
        const unsigned h = legendKey(seed, rx, ry);
        Site s;
        bool found = false;
        for (int i = 0; i < 24 && !found; ++i) {
            const unsigned p = wollay::landHash(h, i, 0x6c);
            found = site(w, z, bx + 32 + int(p % 192u), by + 32 + int((p >> 8) % 192u), compact, EliteRoadClear, civic, s);
        }
        if (found) {
            const int variant = int((h >> 20) & 1u);
            const Beast &b = beast(s.country, variant);
            Spawn *spawn = place(z, s, b.race, s.top + legendOffset(h), Tag | LegendMark | (s.country << 4) | variant,
                                 float((h >> 2) % 360u));
            char name[48];
            legendName(name, h);
            spawn->setName(name);
            // Its territory: a loop through its home zone, on dry ground away from roads and towns.
            auto *sequence = new SequentialBehavior;
            sequence->m_behaviors.push_back(new CombatBehavior(26.0f));
            sequence->m_behaviors.push_back(new LookAtPlayerBehavior);
            auto *walk = new WalkPathBehavior(6.0f);
            for (int k = 0; k < 32 && walk->m_path.size() < 10; ++k) {
                const unsigned p = wollay::landHash(h ^ 0x74657272u, k, zx ^ zy);
                const int px = bx + 20 + int(p % 216u), py = by + 20 + int((p >> 8) % 216u);
                int ph = 0;
                if (!footing(w, z, px, py, compact, ph) || w.recordInfluence(px, py) > 0.f ||
                    wollay::crownCivicGround(px, py) || civic(px, py) || !offRoad(w, z, px, py, 9))
                    continue;
                walk->m_path.push_back(plasma::Vector<3, Fixed>(Fixed(px) + Fixed(.5f), Fixed(py) + Fixed(.5f), Fixed(ph)));
            }
            if (walk->m_path.size() >= 3) sequence->m_behaviors.push_back(walk);
            else delete walk;
            sequence->m_behaviors.push_back(new RandomWalkBehavior);
            spawn->m_behavior = sequence;
            spawn->specialSkills.push_back(b.ability);
            made.push_back({spawn, 1, h});
        }
    }

    // Night hunter.
    const unsigned hk = hunterKey(seed, zx, zy);
    if (hunterZone(hk)) {
        Site s;
        bool found = false;
        for (int i = 0; i < 10 && !found; ++i) {
            const unsigned p = wollay::landHash(hk, i, 0x48);
            found = site(w, z, bx + 24 + int(p % 208u), by + 24 + int((p >> 8) % 208u), compact, HunterRoadClear, civic, s);
        }
        if (found) {
            int count = 0, members = 1;
            const Kind *row = hunterKinds(s.country, count);
            const Kind &kind = pickKind(row, count, pickKey(hk), members);
            const int level = s.top + hunterOffset(hk);
            Spawn *lead = place(z, s, kind.race, level, Hunter | LeaderBit, float(hk % 360u));
            char name[48];
            eliteName(name, hk >> 5, kind.noun, true);
            lead->setName(name);
            made.push_back({lead, 2, hk});
            std::vector<Spawn *> pair;
            ring(w, z, s, compact, kind.race, level, members, Hunter, hk, pair);
            for (Spawn *f : pair) { f->questZone[2] = Hunter; made.push_back({f, 2, hk ^ 0x9e37u}); }
            const bool dusk = (hk >> 15) & 1u;
            for (const Made &m : made)
                if (m.role == 2) {
                    m.s->activeFrom = dusk ? night::DuskFrom : night::DeepFrom;
                    m.s->activeUntil = dusk ? night::DuskUntil : night::DeepUntil;
                }
        }
    }

    if (z.m_spawns.size() > first) {
        z.m_eliteFirst = int(first);
        z.m_eliteCount = int(z.m_spawns.size() - first);
    }
    // Looks, kit and rewards, after fillAppearance as the base spawns had them; no rand() draw:
    // a fixed style (race -1 keeps the creature's race) stands in for the random one.
    static const Creature::PlayerData style = [] { Creature::PlayerData p; p.race = -1; return p; }();
    for (std::size_t i = first; i < z.m_spawns.size(); ++i) {
        Spawn *s = z.m_spawns[i];
        s->creatureId = generationKey(zx, zy, int(i));
        int race = s->race;
        fillAppearance(race, s->appearance, &style);
        s->race = race;
        kit(*s);
        s->equipment.weaponRight.rarity = s->equipment.weaponLeft.rarity = (unsigned char)ItemRarityBlue;
    }
    for (const Made &m : made) {
        Spawn &s = *m.s;
        auto &mult = s.multipliers;
        const int t = s.questZone[2];
        if (m.role == 1) {
            scaleBody(s, grow(s, 2.0f, 1.6f, 1.3f));
            s.rarity = 2;
            mult.hp = (std::min)(8000.f, (std::max)(600.f, mult.hp * 3.f));
            mult.damage *= 1.5f; mult.armor += 1.5f; mult.resistance += 1.5f;
            s.equipment.weaponRight.rarity = s.equipment.weaponLeft.rarity = (unsigned char)ItemRarityPurple;
            const int top = s.level - legendOffset(m.key);
            s.inventory.add(reward(m.key ^ 0x5eedu, top + 4, ItemRarityYellow));
            coins(s, ItemMaterialGold, 2 + top / 10);
            coins(s, ItemMaterialSilver, 40 + int(m.key % 50u));
            spirit(s, m.key ^ 0x5b1du, top);
            spirit(s, m.key ^ 0x5b2eu, top);
        } else if (m.role == 0) {
            const bool lead = leader(t);
            scaleBody(s, lead ? grow(s, 1.35f, 1.2f, 1.1f) : grow(s, 1.15f, 1.1f, 1.05f));
            s.rarity = 1;
            mult.hp = (std::min)(5000.f, mult.hp * (lead ? 1.8f : 1.5f));
            mult.damage *= lead ? 1.25f : 1.15f;
            if (lead) {
                const int top = s.level - eliteOffset(m.key);
                s.inventory.add(reward(m.key ^ 0xe1u, top + 2, (m.key >> 17) & 1u ? ItemRarityPurple : ItemRarityBlue));
                coins(s, ItemMaterialSilver, 1 + top / 3);
                spirit(s, m.key ^ 0x5b3fu, top);
            }
        } else {
            const bool lead = leader(t);
            scaleBody(s, lead ? grow(s, 1.25f, 1.15f, 1.05f) : 1.1f);
            mult.hp *= 1.3f; mult.damage *= 1.1f;
            if (lead) {
                const int top = s.level - hunterOffset(m.key);
                if ((m.key >> 19) % 3u == 0) s.inventory.add(reward(m.key ^ 0x6eu, top + 1, ItemRarityBlue));
                coins(s, ItemMaterialSilver, 1 + top / 5);
            }
        }
    }
}

// The host's telegraph: a beast's aura when a traveler comes near (2.2.14: the growls of
// beasts, elites and hunter leaders are gone). Called every 500 ms (wonders::step).
void tick(World &w, const std::list<Creature *> &players, ServerUpdates &out)
{
    if (w.m_client || !w.m_livingGeography || w.m_marketTerritories < 7 || players.empty()) return;
    const int clock = w.getClock();
    static int lastScan = 0;
    if (clock - lastScan < 1000 && clock >= lastScan) return;
    lastScan = clock;
    for (auto &entry : w.m_creatures) {
        Creature *c = entry.second;
        if (!c || c->m_entityData.hp <= 0.f) continue;
        const int t = c->m_entityData.questZone[2];
        if (!marked(t)) continue;
        const bool beast = legend(t);
        if (!beast && !leader(t)) continue;
        float nearest = -1.f;
        for (Creature *p : players) {
            if (!p || p->m_entityData.hp <= 0.f) continue;
            const float d = plasma::Vector<3, float>(p->m_entityData.position - c->m_entityData.position).squaredLength();
            if (nearest < 0.f || d < nearest) nearest = d;
        }
        if (nearest < 0.f) continue;
        const auto &e = c->m_entityData;
        if (beast && nearest < 96.f * 96.f && (clock / 1000) % 2 == 0) {
            float r = 1, g = 1, b = 1;
            tint(t, r, g, b);
            ServerUpdates::ParticlePacket glow;
            glow.type = ParticleGlow; glow.count = 3; glow.size = .3f; glow.spread = e.appearance.size[0] * .6f;
            glow.position = e.position + plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(e.appearance.size[2] * .2f));
            glow.color = {r * .8f, g * .8f, b * .8f, .55f};
            glow.acceleration = {0, 0, .5f};
            out.particles.push_back(glow);
        }
        // 2.2.14: no growl. Alpha's creatures make no idle calls; the pitched troll or
        // monster groan sounded foreign (FEEDBACK 11). The aura is the telegraph.
    }
}

// A killed elite rests for days, a legendary beast for forty (the spawn check holds a spawn with a
// nonzero timer while its death day is today or later). World::hitCreature calls this on a kill.
void rest(World &w, Zone &z, Spawn &s)
{
    const int t = s.questZone[2];
    if (!marked(t)) return;
    s.respawnTimeRemaining = 2000000000;
    s.deathDay = w.m_day + (legend(t) ? LegendRestDays : elite(t) ? EliteRestDays : HunterRestDays);
    z.m_modified = true;
}

} // namespace elites
