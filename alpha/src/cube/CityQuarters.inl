// 2.2.17 (world-content, notes2216/world-content.md): the grand walled cities' quarters, sewers,
// night streets and finds, and wild produce in the open country. Included by WorldGeneration.cpp
// inside namespace cube, after RareElites.inl; World::generateZone calls city_quarters::furnish
// and wild_produce::grow after every fixed object of the zone, so every earlier object, plant and
// spawn keeps its place.
//
// Since the settlement works (SettlementWorks.h) furnish() runs for every revision-7 town: each keeps
// its own few works and its livestock farm (SettlementWorks.inl), a grand city's plain squares and
// gardens take a centrepiece, and the capital its castle (CapitalCastle.inl). The quarters, sewers
// and night streets below stay a grand walled city's alone.
//
// The player: "For grand cities, they should be active and huge, you could probably even find crime in the
// alleys of the cities, as well as enemies like alley rats ... Sewer systems as well depending on
// how well of it is." / "not all towns should have these sewers and things. Its only for large grand
// cities" / "do more than just crime and rats". Everything here is built only in a grand walled city
// (organic::grandCity: revision 7 City or Capital); villages, hamlets and market towns get none.
// Pure functions of the plan (OrganicTown.h fillAlleys: alleys, alley houses and the quarter pieces)
// and of the seed; no rand() draw except the loot of the few chests (World::randomItem), which runs
// after every other generated draw of the zone.

namespace city_quarters {
namespace {
using Rgb = plasma::Vector<3, unsigned char>;
using wollay::organic::Piece;
using wollay::magnitude;

struct Ctx {
    World &w; Zone &z; const wollay::TownPlan &t; int bx, by; unsigned key; int base;
    std::size_t first = 0;   // the zone's spawns before the quarters' own (spawn, dress)
    // Plan (u,v) to world and back, as streetAt.
    int wx(int u, int v) const { return t.cx + (t.turn ? v : u); }
    int wy(int u, int v) const { return t.cy + (t.turn ? u : v); }
    bool owns(int x, int y) const { return x >= bx && y >= by && x < bx + 256 && y < by + 256; }
    // The top of the open ground (street, paving or soil) of a column, or -100000.
    int ground(int x, int y) const {
        Field *f = w.getField(x, y, &z);
        if (!f || f->m_size <= 0) return -100000;
        for (int zz = f->m_baseZ + f->m_size - 1; zz >= f->m_baseZ; --zz) {
            const auto &b = w.getBlock(x, y, zz, &z);
            const int type = b.blockType();
            if (type == BlockAir || type == BlockTree || type == BlockLeaves) continue;
            return zz;
        }
        return -100000;
    }
    // Patch 711: over a town's own depths every column is cut back to its recorded surface base while no
    // traveler is near the tower (DepthResidency.inl), and the floors are carved again under the recorded
    // surface opening. Whatever the quarters dig (a sewer, a vault, the Undercity) is therefore recorded as
    // part of the surface: the base goes down with the lowest block laid and the opening with the lowest
    // air cut, so the cut leaves it alone and the caverns' roofs keep their cover under it.
    void dug(int x, int y, int zz, bool open) const {
        if (z.m_depthBase.empty()) return;
        const std::size_t i = std::size_t(y - by) * 256 + std::size_t(x - bx);
        const short h = short(std::clamp(zz, -32000, 32000));
        if (h < z.m_depthBase[i]) z.m_depthBase[i] = h;
        if (open && i < z.m_depthOpening.size() && h < z.m_depthOpening[i]) z.m_depthOpening[i] = h;
    }
    void put(int x, int y, int zz, Rgb c, int type) const { if (owns(x, y)) { w.setBlock(x, y, zz, Block(c, (unsigned char)type), &z); dug(x, y, zz, false); } }
    void air(int x, int y, int zz) const { if (owns(x, y)) { w.setBlock(x, y, zz, Block(Rgb(0, 0, 0), BlockAir), &z); dug(x, y, zz, true); } }
    unsigned hash(int a, int b, int c = 0) const { return wollay::landHash(key, a * 31 + c, b); }
};

// A house column is never touched: its blocks stand on a lot.
bool onLot(const wollay::TownPlan &t, int u, int v, int pad) {
    for (const auto &l : wollay::organic::lots(t).lots)
        if (u >= l.lo[0] - pad && u <= l.hi[0] + pad && v >= l.lo[1] - pad && v <= l.hi[1] + pad) return true;
    return false;
}

void object(const Ctx &c, int type, int x, int y, int zz, float sx, float sy, float sz, int rotation) {
    if (!c.owns(x, y)) return;
    Zone::Object o;
    o.type = type; o.rotation = rotation & 3;
    o.position = {Fixed(x) + .5f, Fixed(y) + .5f, Fixed(zz)};
    o.size = {sx, sy, sz};
    c.z.m_objects.push_back(o);
}
void ware(const Ctx &c, int category, int id, int x, int y, float zz, float length) {
    if (!c.owns(x, y)) return;
    Zone::ObjectState d;
    d.type = StaticObjectTable; d.unused38 = wollay::wares::encode(category, id, 0);
    d.position = {Fixed(x) + .5f, Fixed(y) + .5f, Fixed(zz)};
    d.rotation = 0; d.size = {length, length, length};
    c.z.m_guildDisplays.push_back(d);
}
void chest(const Ctx &c, int x, int y, int zz, int level, int rarity, bool second) {
    if (!c.owns(x, y)) return;
    Zone::Object o;
    o.type = StaticObjectChest;
    o.position = {Fixed(x) + .5f, Fixed(y) + .5f, Fixed(zz)};
    o.size = {3.f, 2.f, 2.f}; o.rotation = int(c.hash(x, y) % 4u);
    o.active = StaticObjectStockedChest;
    o.inventory.m_inventoryTabs.resize(5);
    o.inventory.add(c.w.randomItem((std::max)(1, level), rarity));
    if (second) o.inventory.add(c.w.randomItem((std::max)(1, level), ItemRarityWhite));
    c.z.m_objects.push_back(o);
}

// ---- spawns ---------------------------------------------------------------------------------------
constexpr int Tag = 0x43510000; // "CQ": questZone[2] of every spawn made here (low byte: the kind)
enum Kind { Rat = 1, Ooze, OozeBoss, Thug, Cutpurse, Smuggler, Wight, Guard, Performer, PitFighter, Fence,
            Informant, Noble, Archivist, Steward, Urchin, Lamplighter,
            // The settlement works and the capital's castle (SettlementWorks.inl, CapitalCastle.inl).
            Keeper, Livestock, Monarch, Courtier, RoyalGuard,
            Posted,     // a keeper who holds one spot: a lookout on his deck, a teacher at her desk
            Veteran,    // patch 731: one of a grand capital's seasoned adventurers, armed and armoured for its level
            // Patch 742: the exchange's sale. Caller: whoever calls the lots. Patron: one of the city's people who
            // come to it and go again through the day (CapitalAuction.inl).
            Caller, Patron };

// Alpha's mole rig wearing the sewer rat's own head, body, legs and paws (cq_models.py).
void ratLook(Creature::Appearance &a) {
    a.headModel = nova::modelSlot("zz-nova-fieldcraft", "body-sewer-rat-head.cub", a.headModel);
    a.chestModel = nova::modelSlot("zz-nova-fieldcraft", "body-sewer-rat-body.cub", a.chestModel);
    a.feetModel = nova::modelSlot("zz-nova-fieldcraft", "body-sewer-rat-foot.cub", a.feetModel);
    a.handsModel = nova::modelSlot("zz-nova-fieldcraft", "body-sewer-rat-hand.cub", a.handsModel);
}

constexpr std::size_t NativeRoom = 248, QuarterRoom = 200;
Spawn *spawn(const Ctx &c, int kind, int race, int x, int y, int zz, int level, int hostility, const char *name) {
    if (!c.owns(x, y)) return nullptr;
    // 2.2.17 (F): a spawn's id packs its index in the zone in one byte (generationKey); past it the id of
    // the next zone's spawn would be reused. Room is kept as FoeDensity does (IndexRoom 248). A zone over
    // the town's dungeon is far past that before the quarters begin (the dungeon's own people, who carry
    // ids of a range of their own), and every square, alley, sewer, work and the whole court of such a
    // zone stood empty: past the native ids the quarters' people take ids of their own range too (dress),
    // up to QuarterRoom of them a zone.
    if (c.z.m_spawns.size() >= NativeRoom && c.z.m_spawns.size() - c.first >= QuarterRoom) return nullptr;
    Spawn *s = new Spawn;
    s->position = {Fixed(x) + Fixed(.5f), Fixed(y) + Fixed(.5f), Fixed(zz)};
    s->race = race; s->level = (std::max)(1, level); s->hostilityType = hostility;
    s->rotation = float(c.hash(x, y, kind) % 360u);
    s->questZone = {c.z.m_position[0], c.z.m_position[1], Tag | kind};
    s->spawnRadius = 200.f;
    if (name) s->setName(name);
    c.z.m_spawns.push_back(s);
    return s;
}
// The hair a keeper or courtier wears: the five new folk (NovaFolk.h) in their own colours, the rest
// in the common browns, blacks, fairs and greys.
Rgb folkHair(int race, unsigned h) {
    static const unsigned char tones[6][3][3] = {
        {{196, 84, 32}, {142, 62, 30}, {236, 232, 224}},      // Vulpine: red, russet, arctic
        {{72, 132, 52}, {112, 150, 60}, {166, 124, 44}},      // Treant: leaf, moss, autumn
        {{40, 124, 132}, {34, 74, 144}, {222, 112, 92}},      // Tideborn: teal, deep blue, coral
        {{44, 38, 38}, {204, 124, 52}, {124, 122, 122}},      // Feline: soot, ginger, ash
        {{152, 112, 72}, {236, 236, 232}, {122, 122, 132}},   // Avian: barn, snowy, grey
        {{62, 42, 26}, {112, 72, 38}, {204, 172, 92}}};       // everyone else
    static const unsigned char more[3][3] = {{32, 28, 26}, {152, 62, 32}, {188, 188, 186}};
    const int kind = race >= RaceVulpinMale && race <= RacePlumekinFemale ? (race - RaceVulpinMale) / 2 : 5;
    const unsigned pick = h % (kind == 5 ? 6u : 3u);
    const unsigned char *t = pick < 3 ? tones[kind][pick] : more[pick - 3];
    return Rgb(t[0], t[1], t[2]);
}
void dress(Zone &z, std::size_t first) {
    static const Creature::PlayerData style = [] { Creature::PlayerData p; p.race = -1; return p; }();
    for (std::size_t i = first; i < z.m_spawns.size(); ++i) {
        Spawn *s = z.m_spawns[i];
        s->creatureId = i < NativeRoom ? generationKey(z.m_position[0], z.m_position[1], int(i))
            : 0x4351000000000000LL + (static_cast<long long>(z.m_position[1]) * 65536 + z.m_position[0]) * 256 + static_cast<long long>(i - first);
        int race = s->race;
        const int kind = s->questZone[2] & 0xff;
        // Patch 767: the alleys' and warrens' bandits and thugs too, so no two of a gang share a face.
        if ((kind >= Keeper && kind != Livestock) || kind == Thug || race == RaceBandit) {
            // The works' keepers and the court each wear their own face and hair, by where they stand.
            Creature::PlayerData own;
            own.race = -1;
            const unsigned h = wollay::landHash(0x666f6c6bu ^ unsigned(race), int(s->position[0]), int(s->position[1]));
            own.face = int(h % 30u); own.haircut = int((h >> 5) % 30u); own.hairColor = folkHair(race, h >> 11);
            fillAppearance(race, s->appearance, &own);
        } else fillAppearance(race, s->appearance, &style);
        s->race = race;
        auto arm = [&](Item &it, int id, int material) {
            it = Item(); it.category = ItemCategoryWeapon; it.id = (unsigned char)id; it.material = (unsigned char)material;
            it.level = (short)s->level;
        };
        switch (kind) {
        case Rat:
            ratLook(s->appearance);
            s->multipliers.hp = .6f; s->multipliers.damage = .7f;
            break;
        case OozeBoss:
            s->appearance.size *= 2.2f; s->appearance.chestScale *= 2.2f;
            s->multipliers.hp = 9.f; s->multipliers.damage = 2.2f; s->rarity = 2;
            break;
        case Thug: s->classType = ClassWarrior; arm(s->equipment.weaponRight, WeaponMace, ItemMaterialWood); break;
        case Cutpurse: s->classType = ClassRogue; arm(s->equipment.weaponRight, WeaponDagger, ItemMaterialIron);
            arm(s->equipment.weaponLeft, WeaponDagger, ItemMaterialIron); s->multipliers.hp = .8f; break;
        case Smuggler: s->classType = ClassRogue; arm(s->equipment.weaponRight, WeaponSword, ItemMaterialIron); break;
        case Guard: s->classType = ClassWarrior; arm(s->equipment.weaponRight, WeaponSword, ItemMaterialIron);
            arm(s->equipment.weaponLeft, WeaponShield, ItemMaterialWood); break;
        case PitFighter: s->classType = ClassWarrior; arm(s->equipment.weaponRight, WeaponAxe, ItemMaterialIron); break;
        case RoyalGuard: s->classType = ClassWarrior; arm(s->equipment.weaponRight, WeaponSword, ItemMaterialIron);
            arm(s->equipment.weaponLeft, WeaponShield, ItemMaterialIron); break;
        case Monarch: {
            // Patch 731 (the player, 2026-12-10: the king and queen "should look royal"): a crown worn over the hair
            // (HatFitting.h), an ermine-trimmed robe or gown as the body (tools/royal_attire.py), and for the
            // king a gold mantle-piece on the shoulders. Nobody fights them down in a blow or two.
            const bool queen = s->race == RaceHumanFemale;
            s->appearance.chestModel = short(nova::modelSlot("zz-nova-fieldcraft", queen ? "royal-queen-gown.cub" : "royal-king-robe.cub", SpriteGoldChest));
            if (!queen) s->appearance.shoulderModel = SpriteGoldShoulder;
            s->equipment.head = Item(); s->equipment.head.category = ItemCategoryHeadgear;
            s->equipment.head.id = (unsigned char)(queen ? wollay::QueenCrown : wollay::KingCrown);
            s->multipliers.hp = 8.f; s->multipliers.damage = 2.f; s->rarity = 4;
            break;
        }
        case Veteran: {
            // By where they stand: a knight, a ranger, a mage or a rogue, in the armour of the calling.
            const unsigned h = wollay::landHash(0x76657473u, int(s->position[0]), int(s->position[1]));
            int cloth = ItemMaterialIron;
            switch (h % 5u) {
            case 0: s->classType = ClassWarrior; arm(s->equipment.weaponRight, WeaponSword, ItemMaterialIron);
                arm(s->equipment.weaponLeft, WeaponShield, ItemMaterialIron); break;
            case 1: s->classType = ClassWarrior; arm(s->equipment.weaponRight, WeaponGreatsword, ItemMaterialIron); break;
            case 2: s->classType = ClassRanger; arm(s->equipment.weaponRight, WeaponBow, ItemMaterialWood); cloth = ItemMaterialLinen; break;
            case 3: s->classType = ClassMage; arm(s->equipment.weaponRight, WeaponStaff, ItemMaterialWood); cloth = ItemMaterialSilk; break;
            default: s->classType = ClassRogue; arm(s->equipment.weaponRight, WeaponDagger, ItemMaterialIron);
                arm(s->equipment.weaponLeft, WeaponDagger, ItemMaterialIron); cloth = ItemMaterialCotton; break;
            }
            auto wear = [&](Item &it, int category) {
                it = Item(); it.category = (unsigned char)category; it.material = (unsigned char)cloth; it.level = (short)s->level;
            };
            wear(s->equipment.chest, ItemCategoryChest); wear(s->equipment.shoulder, ItemCategoryShoulder);
            wear(s->equipment.hands, ItemCategoryHands); wear(s->equipment.feet, ItemCategoryFeet);
            s->multipliers.hp = 2.4f; s->multipliers.damage = 1.6f; s->rarity = 2;
            break;
        }
        default: break;
        }
    }
}

// Patch 731 (the player, 2026-12-09: grand cities "are supposed to be like insanely fucking high level, super strong
// adventurers with strong gear"): every friendly soul the quarters put in a grand capital is of its
// kingdom's level, its watch and its veterans some levels over it, and what they carry is of that level and
// of a rare make. Before `dress`, which arms each by its level; `capitalArms` after it.
bool grandSeat(const wollay::TownPlan &p) { return p.size == wollay::Capital && p.extent >= wollay::GrandExtent; }
void capitalLevels(const Ctx &c, std::size_t first, int level) {
    for (std::size_t i = first; i < c.z.m_spawns.size(); ++i) {
        Spawn *s = c.z.m_spawns[i];
        const int kind = s->questZone[2] & 0xff;
        if (s->hostilityType != HostilityFriendlyNpc || kind == Livestock) continue;
        const unsigned h = wollay::landHash(0x6c76736bu, int(s->position[0]), int(s->position[1]));
        const int over = kind == Veteran ? 5 + int(h % 6u) : kind == Guard || kind == RoyalGuard || kind == PitFighter ? 4 + int(h % 3u)
                       : kind == Monarch ? 12 : int(h % 4u);
        s->level = (std::max)(int(s->level), level + over);
    }
}
void capitalArms(Zone &z, std::size_t first) {
    for (std::size_t i = first; i < z.m_spawns.size(); ++i) {
        Spawn *s = z.m_spawns[i];
        const int kind = s->questZone[2] & 0xff;
        if (s->hostilityType != HostilityFriendlyNpc || kind == Livestock) continue;
        const bool watch = kind == Guard || kind == RoyalGuard;
        int make = kind == Veteran ? ItemRarityPurple : watch ? ItemRarityBlue : ItemRarityWhite;
        if (watch) {
            // (the player, 2026-12-10: the castle's "knights/guards have no armour and vanilla warrior weapons".) The
            // crown's own (royal guards, gate guards, sentries, the captain) stand in gold plate from shoulder
            // to boot with a greatsword, or a sword and shield, of a master's make; its archers carry the bow;
            // the men-at-arms, the squires and the city watch wear full iron of a good make.
            const unsigned h = wollay::landHash(0x61726d73u, int(s->position[0]), int(s->position[1]));
            const bool crown = kind == RoyalGuard && std::strcmp(s->name, "Man-at-Arms") && std::strcmp(s->name, "Squire") &&
                               std::strcmp(s->name, "Exchange Guard");
            const bool captain = !std::strcmp(s->name, "Knight Captain"), archer = !std::strcmp(s->name, "Royal Archer");
            const int metal = crown ? ItemMaterialGold : ItemMaterialIron;
            auto wear = [&](Item &it, int category) {
                it = Item(); it.category = (unsigned char)category; it.material = (unsigned char)metal; it.level = (short)s->level;
                it.modifier = h >> 8;   // which of the make's cuts
            };
            wear(s->equipment.chest, ItemCategoryChest); wear(s->equipment.shoulder, ItemCategoryShoulder);
            wear(s->equipment.feet, ItemCategoryFeet); wear(s->equipment.hands, ItemCategoryHands);
            auto arm = [&](Item &it, int id, int material) {
                it = Item(); it.category = ItemCategoryWeapon; it.id = (unsigned char)id; it.material = (unsigned char)material;
                it.level = (short)s->level; it.modifier = h >> 12;
            };
            if (archer) { s->classType = ClassRanger; arm(s->equipment.weaponRight, WeaponBow, ItemMaterialWood); s->equipment.weaponLeft = Item(); }
            else if (captain || (crown && (h & 1u))) { arm(s->equipment.weaponRight, WeaponGreatsword, ItemMaterialIron); s->equipment.weaponLeft = Item(); }
            else if (kind == Guard && (h & 3u) == 0) { arm(s->equipment.weaponRight, WeaponLongsword, ItemMaterialIron); s->equipment.weaponLeft = Item(); }
            else { arm(s->equipment.weaponRight, WeaponSword, ItemMaterialIron); arm(s->equipment.weaponLeft, WeaponShield, ItemMaterialIron); }
            make = captain ? ItemRarityYellow : crown ? ItemRarityPurple : ItemRarityBlue;
            if (captain) { s->appearance.size *= 1.08f; s->rarity = 3; }
            s->multipliers.hp = (std::max)(s->multipliers.hp, crown ? 2.6f : 1.8f); s->multipliers.damage = (std::max)(s->multipliers.damage, crown ? 1.7f : 1.4f);
        }
        for (Item *it : {&s->equipment.weaponRight, &s->equipment.weaponLeft, &s->equipment.chest, &s->equipment.shoulder,
                         &s->equipment.hands, &s->equipment.feet})
            if (it->category != ItemCategoryNone) { it->level = (short)s->level; if (make) it->rarity = (unsigned char)make; }
    }
}

// ---- the quarter pieces ------------------------------------------------------------------------
// Lays the piece's disc (or square) of paving at each column's own grade, round the houses.
template <class Col> void disc(const Ctx &c, const Piece &q, bool square, Col col) {
    for (int du = -q.r; du <= q.r; ++du) for (int dv = -q.r; dv <= q.r; ++dv) {
        if (!square && du * du + dv * dv > q.r * q.r) continue;
        const int u = q.u + du, v = q.v + dv, x = c.wx(u, v), y = c.wy(u, v);
        if (!c.owns(x, y) || onLot(c.t, u, v, 1)) continue;
        const auto sc = wollay::streetAt(c.t, x, y);
        if (sc.road || sc.channel || sc.wall || sc.crossing) continue;
        const int g = c.ground(x, y);
        if (g < -1000) continue;
        col(du, dv, x, y, g);
    }
}
const Rgb Flag(168, 160, 146), FlagDark(146, 138, 124), Stone(150, 146, 136), StoneDark(118, 114, 108),
    Plaster(226, 216, 196), Timber(110, 80, 52), Plank(150, 116, 78), Iron(54, 56, 62), Water(52, 92, 148),
    Sand(214, 196, 150), Hedge(64, 120, 46), Cloth(196, 44, 40), ClothBlue(48, 84, 176), Gold(220, 176, 60);

int grade_of(const Ctx &c, int u, int v) { return wollay::townPublicFloor(c.t, c.base) + wollay::terraceAt(c.t, u, v) - 1; }
void clearAbove(const Ctx &c, int x, int y, int g, int height) { for (int k = 1; k <= height; ++k) c.air(x, y, g + k); }
void pave(const Ctx &c, int x, int y, int g, int du, int dv) {
    clearAbove(c, x, y, g, 4);
    c.put(x, y, g, ((du + dv) & 1) ? Flag : FlagDark, BlockRoad);
}

// A hall: a stone or plaster building (half sizes a x b), level floor at the centre's grade, walls
// `h` high, a door in its +v side (or -v when the street lies that way), windows, a flat roof with a
// parapet. Returns the floor height (or -100000 when this zone holds none of it).
int hall(const Ctx &c, const Piece &q, int a, int b, int h, Rgb wall, Rgb trim, Rgb glass, int doorSide) {
    const int cx = c.wx(q.u, q.v), cy = c.wy(q.u, q.v);
    int g = c.ground(cx, cy);
    if (g < -1000) {
        // The centre lies in a neighbouring zone: the town ground there (same lattice) is the grade.
        g = wollay::townPublicFloor(c.t, c.base) + wollay::terraceAt(c.t, q.u, q.v) - 1;
    }
    for (int du = -a; du <= a; ++du) for (int dv = -b; dv <= b; ++dv) {
        const int u = q.u + du, v = q.v + dv, x = c.wx(u, v), y = c.wy(u, v);
        if (!c.owns(x, y)) continue;
        const int here = c.ground(x, y);
        if (here > -1000) for (int k = here + 1; k <= g; ++k) c.put(x, y, k, StoneDark, BlockBuilding);
        if (here > g) for (int k = g + 1; k <= here; ++k) c.air(x, y, k);
        const bool edge = magnitude(du) == a || magnitude(dv) == b;
        c.put(x, y, g, edge ? StoneDark : (((du + dv) & 1) ? Flag : FlagDark), BlockBuilding);
        for (int k = 1; k < h; ++k) {
            if (!edge) { c.air(x, y, g + k); continue; }
            const bool door = dv == doorSide * b && magnitude(du) <= 1 && k <= 4;
            const bool window = !door && k >= 2 && k <= 4 && (((magnitude(du) == a) ? dv : du) % 4 == 0);
            if (door) { c.air(x, y, g + k); continue; }
            const bool corner = magnitude(du) == a && magnitude(dv) == b;
            c.put(x, y, g + k, window && !corner ? glass : (k == h - 1 || corner ? trim : wall), BlockBuilding);
        }
        c.put(x, y, g + h, trim, BlockBuilding);
        if (edge && ((du + dv) & 1)) c.put(x, y, g + h + 1, trim, BlockBuilding);
    }
    return g;
}

void market(const Ctx &c, const Piece &q) {
    disc(c, q, true, [&](int du, int dv, int x, int y, int g) {
        pave(c, x, y, g, du, dv);
        if (magnitude(du) % 6 == 3 && magnitude(dv) % 6 == 0 && magnitude(du) < q.r - 1 && magnitude(dv) < q.r - 1) {
            object(c, StaticObjectMarketStand1, x, y, g + 1, 3.f, 2.f, 2.6f, int(c.hash(du, dv) % 4u));
            static const int goods[][2] = {{ItemCategoryMaterial, MaterialItemPumpkin}, {ItemCategoryMaterial, MaterialItemPineapple},
                {ItemCategoryMaterial, wollay::farm::Melon}, {ItemCategoryMaterial, wollay::farm::Cabbage},
                {ItemCategoryConsumable, ConsumablePumpkinMuffin}, {ItemCategoryMaterial, MaterialItemMushroom},
                {ItemCategoryMaterial, wollay::farm::Carrot}, {ItemCategoryMaterial, MaterialItemYarn}};
            const auto &gd = goods[c.hash(du, dv, 7) % 8u];
            ware(c, gd[0], gd[1], x, y, float(g + 2) + .15f, .5f);
        } else if ((c.hash(du, dv, 3) % 41u) == 0 && magnitude(du) < q.r && magnitude(dv) < q.r) {
            static const int props[] = {StaticObjectBarrel, StaticObjectCrate, StaticObjectSack, StaticObjectOpenCrate};
            object(c, props[c.hash(du, dv, 4) % 4u], x, y, g + 1, 1.4f, 1.4f, 1.6f, 0);
        }
    });
}
// `centre`: another centrepiece stands in the fountain's place (SettlementWorks.inl plazaCentre), so
// the fountain is left out and the benches stand a block further off.
void plaza(const Ctx &c, const Piece &q, bool centre = false) {
    const int seat = centre ? 6 : 5;
    disc(c, q, false, [&](int du, int dv, int x, int y, int g) {
        pave(c, x, y, g, du, dv);
        const int d2 = du * du + dv * dv;
        if (d2 <= 10 && !centre) {
            // The fountain. Patch 723 (the player: "it doesn't look liked it's working. It's just a water block on a
            // pillar."): a wider basin, a jet on the gilt column and four pale arcs falling from it.
            const Rgb foam(178, 214, 240);
            const int ax = du == 0 ? magnitude(dv) : dv == 0 ? magnitude(du) : -1;
            c.put(x, y, g + 1, d2 >= 8 ? Stone : Water, d2 >= 8 ? BlockBuilding : BlockWater);
            if (d2 == 0) {
                for (int k = 2; k <= 4; ++k) c.put(x, y, g + k, k == 4 ? Gold : Stone, BlockBuilding);
                c.put(x, y, g + 5, foam, BlockWater);
            } else if (ax == 1) c.put(x, y, g + 4, foam, BlockWater);
            else if (ax == 2) for (int k = 2; k <= 3; ++k) c.put(x, y, g + k, foam, BlockWater);
        }
        if ((magnitude(du) == seat && dv == 0) || (magnitude(dv) == seat && du == 0))
            object(c, StaticObjectBench, x, y, g + 1, 3.f, 1.f, 1.f, du ? (du > 0 ? 1 : 3) : (dv > 0 ? 2 : 0));
        if (magnitude(du) == 7 && magnitude(dv) == 7 && q.r >= 10) object(c, StaticObjectStreetLight, x, y, g + 1, 1.f, 1.f, 5.f, 0);
    });
}
// `centre`: a pond or a glasshouse takes the middle of a public garden (gardenCentre), so the beds
// and benches keep clear of it.
void garden(const Ctx &c, const Piece &q, bool noble, bool centre = false) {
    disc(c, q, noble, [&](int du, int dv, int x, int y, int g) {
        clearAbove(c, x, y, g, 4);
        const bool rim = noble ? (magnitude(du) == q.r || magnitude(dv) == q.r) : du * du + dv * dv > (q.r - 1) * (q.r - 1);
        const bool gate = magnitude(du) <= 1 || magnitude(dv) <= 1;
        if (rim && !gate) {
            // A noble's garden is walled in plaster; a public one hedged.
            for (int k = 1; k <= (noble ? 3 : 1); ++k) c.put(x, y, g + k, noble ? (k == 3 ? Stone : Plaster) : Hedge, noble ? BlockBuilding : BlockLeaves);
            return;
        }
        const bool path = magnitude(du) <= 1 || magnitude(dv) <= 1;
        c.put(x, y, g, path ? Sand : Rgb(70, 150, 52), path ? BlockRoad : BlockGrass);
        const bool middle = centre && magnitude(du) <= 6 && magnitude(dv) <= 6;
        if (!path && !middle && (c.hash(du, dv, 9) % 5u) == 0) {
            Zone::Plant p;
            p.type = (c.hash(du, dv, 10) & 1u) ? PlantFlowers : PlantTulipsColorful;
            p.position = {Fixed(x) + .5f, Fixed(y) + .5f, Fixed(g + 1)};
            p.scale = .1f; p.rotation = 0.f; p.daylight = 255.f; p.flags = 1u << PlantFlagNeedsSupport;
            if (c.owns(x, y)) c.z.m_plants.push_back(p);
        }
        if (du == 0 && dv == 0 && noble) { for (int k = 1; k <= 3; ++k) c.put(x, y, g + k, k == 3 ? Gold : Plaster, BlockBuilding); }
        if (magnitude(du) == (centre ? 5 : 3) && magnitude(dv) == (centre ? 5 : 3)) object(c, StaticObjectBench, x, y, g + 1, 3.f, 1.f, 1.f, du > 0 ? 1 : 3);
    });
}
void dock(const Ctx &c, const Piece &q) {
    // A timber jetty out over the canal: posts to the bed, planks at the street's grade, crates.
    const int cx = c.wx(q.u, q.v), cy = c.wy(q.u, q.v);
    const int g = c.ground(cx, cy);
    if (g < -1000) return;
    for (int along = 0; along <= 8; ++along) for (int across = -1; across <= 1; ++across) {
        const int u = q.u + q.dirU * along + (q.dirU ? 0 : across), v = q.v + q.dirV * along + (q.dirV ? 0 : across);
        const int x = c.wx(u, v), y = c.wy(u, v);
        if (!c.owns(x, y)) continue;
        c.put(x, y, g, (along & 1) ? Plank : Rgb(128, 98, 64), BlockBuilding);
        for (int k = 1; k <= 3; ++k) c.air(x, y, g + k);
        if (magnitude(across) == 1 && along % 3 == 0) {
            for (int k = g - 1; k > g - 7; --k) { if (c.w.getBlock(x, y, k, &c.z).isSolid() && c.w.getBlock(x, y, k, &c.z).blockType() != BlockWater) break; c.put(x, y, k, Timber, BlockBuilding); }
            c.put(x, y, g + 1, Timber, BlockBuilding);
        }
    }
    const int x = c.wx(q.u - q.dirV * 3, q.v - q.dirU * 3), y = c.wy(q.u - q.dirV * 3, q.v - q.dirU * 3);
    object(c, StaticObjectCrate, x, y, g + 1, 1.6f, 1.6f, 1.6f, 0);
    object(c, StaticObjectBarrel, c.wx(q.u + q.dirV * 3, q.v + q.dirU * 3), c.wy(q.u + q.dirV * 3, q.v + q.dirU * 3), g + 1, 1.4f, 1.4f, 1.7f, 0);
}
void arena(const Ctx &c, const Piece &q) {
    // A fighting pit: a sand floor a step down inside a stone ring, stands round it, two gates.
    disc(c, q, false, [&](int du, int dv, int x, int y, int g) {
        clearAbove(c, x, y, g, 5);
        const int d2 = du * du + dv * dv, inner = (q.r - 3) * (q.r - 3);
        if (d2 <= inner) { c.put(x, y, g, Sand, BlockGround); return; }
        if (d2 <= (q.r - 2) * (q.r - 2)) {
            if (magnitude(dv) <= 1) { c.put(x, y, g, Sand, BlockGround); return; } // the gates
            c.put(x, y, g + 1, Stone, BlockBuilding); c.put(x, y, g + 2, StoneDark, BlockBuilding);
            return;
        }
        c.put(x, y, g, FlagDark, BlockRoad);
        if (((du + dv) % 4) == 0 && magnitude(dv) > 1) object(c, StaticObjectBench, x, y, g + 1, 3.f, 1.f, 1.f, 0);
    });
}
void stage(const Ctx &c, const Piece &q) {
    plaza(c, Piece{wollay::organic::PiecePlaza, q.u, q.v + 5, (std::max)(4, q.r - 6), 0, 1});
    // A timber stage with two banner poles and bunting between them.
    for (int du = -4; du <= 4; ++du) for (int dv = -2; dv <= 2; ++dv) {
        const int u = q.u + du, v = q.v - 4 + dv, x = c.wx(u, v), y = c.wy(u, v);
        if (!c.owns(x, y) || onLot(c.t, u, v, 1)) continue;
        const int g = c.ground(x, y);
        if (g < -1000) continue;
        clearAbove(c, x, y, g, 6);
        c.put(x, y, g + 1, (du & 1) ? Plank : Rgb(128, 98, 64), BlockBuilding);
        if (magnitude(du) == 4 && dv == -2) for (int k = 2; k <= 6; ++k) c.put(x, y, g + k, Timber, BlockBuilding);
        if (dv == -2 && magnitude(du) < 4) c.put(x, y, g + 6, (du & 1) ? Cloth : ClothBlue, BlockBuilding);
    }
}
} // namespace

#include "SettlementWorks.inl"
#include "CapitalCastle.inl"

// Lays the sewers under the alleys (every alley of a capital, every other one of a city), each
// running from a grated stair at the alley's far end down to a brick tunnel and on to a cistern,
// with its own find: a rats' nest, a smugglers' den, a flooded vault, an old ruin, or (one per
// capital) the great ooze.
void sewers(const Ctx &c, std::size_t first, int level) {
    const auto &L = wollay::organic::lots(c.t);
    const bool capital = c.t.size == wollay::Capital;
    for (std::size_t i = 0; i < L.alleys.size(); ++i) {
        if (!capital && (i % 2u)) continue;
        const auto &a = L.alleys[i];
        const float len = std::hypot(a.u1 - a.u0, a.v1 - a.v0);
        if (len < 24.f) continue;
        const float du = (a.u1 - a.u0) / len, dv = (a.v1 - a.v0) / len;
        const int street = wollay::townPublicFloor(c.t, c.base);
        auto grade = [&](int u, int v) { return street + wollay::terraceAt(c.t, u, v) - 1; };
        const int floorZ = grade(int(a.u1), int(a.v1)) - 11;
        const unsigned h = c.hash(int(i), 77);
        // 0 rats' nest, 1 smugglers' den, 2 flooded vault, 3 old ruin, 4 the great ooze (capital, alley 0)
        const int find = capital && i == 0 ? 4 : int(h % 4u);
        // The tunnel: five wide, four high, a channel of water down the middle, under the alley.
        for (float s = 6.f; s <= len + 7.f; s += .5f) {
            const int u = int(std::lround(a.u0 + du * s)), v = int(std::lround(a.v0 + dv * s));
            for (int across = -3; across <= 3; ++across) {
                const int pu = u + int(std::lround(-dv * across)), pv = v + int(std::lround(du * across));
                const int x = c.wx(pu, pv), y = c.wy(pu, pv);
                if (!c.owns(x, y)) continue;
                const bool wall = magnitude(across) == 3;
                c.put(x, y, floorZ, StoneDark, BlockBuilding);
                for (int k = 1; k <= 4; ++k) {
                    if (wall) c.put(x, y, floorZ + k, ((k + int(s)) & 1) ? Rgb(132, 92, 74) : Rgb(116, 80, 64), BlockBuilding);
                    else c.air(x, y, floorZ + k);
                }
                c.put(x, y, floorZ + 5, StoneDark, BlockBuilding);
                if (across == 0) c.put(x, y, floorZ, Water, BlockWater);
            }
        }
        // The cistern at the far end: fifteen across, five high.
        const int cu = int(std::lround(a.u1 + du * 10)), cv = int(std::lround(a.v1 + dv * 10));
        for (int pu = -7; pu <= 7; ++pu) for (int pv = -7; pv <= 7; ++pv) {
            const int x = c.wx(cu + pu, cv + pv), y = c.wy(cu + pu, cv + pv);
            if (!c.owns(x, y)) continue;
            const bool wall = magnitude(pu) == 7 || magnitude(pv) == 7;
            c.put(x, y, floorZ, find == 3 ? Rgb(150, 140, 110) : StoneDark, BlockBuilding);
            for (int k = 1; k <= 5; ++k) {
                if (wall) { c.put(x, y, floorZ + k, find == 3 ? Rgb(170, 160, 128) : Rgb(124, 86, 70), BlockBuilding); continue; }
                c.air(x, y, floorZ + k);
                if (find == 2 && k == 1) c.put(x, y, floorZ + 1, Water, BlockWater);         // flooded
                if (find == 3 && magnitude(pu) == 4 && magnitude(pv) == 4) c.put(x, y, floorZ + k, Rgb(186, 176, 140), BlockBuilding); // old pillars
            }
            c.put(x, y, floorZ + 6, StoneDark, BlockBuilding);
        }
        // The stair down from the alley's far end: three wide, a block a step, railed in iron.
        for (int step = 0; step <= 11; ++step) {
            const float s = len - 13.f + float(step);
            const int u = int(std::lround(a.u0 + du * s)), v = int(std::lround(a.v0 + dv * s));
            for (int across = -1; across <= 1; ++across) {
                const int pu = u + int(std::lround(-dv * across)), pv = v + int(std::lround(du * across));
                const int x = c.wx(pu, pv), y = c.wy(pu, pv);
                if (!c.owns(x, y)) continue;
                const int top = grade(pu, pv), tread = top - step - 1;
                for (int k = tread + 1; k <= top; ++k) c.air(x, y, k);
                c.put(x, y, tread, StoneDark, BlockBuilding);
            }
            for (int side : {-2, 2}) {
                const int pu = u + int(std::lround(-dv * side)), pv = v + int(std::lround(du * side));
                const int x = c.wx(pu, pv), y = c.wy(pu, pv);
                if (c.owns(x, y) && step <= 3) c.put(x, y, grade(pu, pv) + 1, Iron, BlockBuilding);
            }
        }
        // Who lives down there, and what lies there.
        const int fz = floorZ + 1;
        for (int k = 0; k < 3 + int(h % 3u); ++k) {
            const float s = 10.f + float(k) * (len - 14.f) / 4.f;
            spawn(c, Rat, RaceMole, c.wx(int(a.u0 + du * s), int(a.v0 + dv * s)) + (k & 1), c.wy(int(a.u0 + du * s), int(a.v0 + dv * s)), fz,
                  level, HostilityEnemy, "Sewer Rat");
        }
        const int x = c.wx(cu, cv), y = c.wy(cu, cv);
        switch (find) {
        case 0:
            for (int k = 0; k < 4; ++k) spawn(c, Rat, RaceMole, x + (k & 1) * 3 - 1, y + (k >> 1) * 3 - 1, fz, level + 1, HostilityEnemy, "Nest Rat");
            chest(c, x + 5, y + 5, fz, level, ItemRarityGreen, false);
            break;
        case 1:
            for (int k = 0; k < 6; ++k) object(c, k & 1 ? StaticObjectCrate : StaticObjectBarrel, x - 5 + k * 2, y - 5, fz, 1.6f, 1.6f, 1.6f, 0);
            spawn(c, Smuggler, RaceBandit, x - 2, y + 2, fz, level + 2, HostilityEnemy, "Smuggler");
            spawn(c, Smuggler, RaceBandit, x + 2, y + 2, fz, level + 2, HostilityEnemy, "Smuggler");
            chest(c, x, y + 5, fz, level + 2, ItemRarityBlue, true);
            break;
        case 2:
            spawn(c, Ooze, RaceGreenSlime, x - 3, y, fz + 1, level + 1, HostilityEnemy, "Cistern Ooze");
            spawn(c, Ooze, RaceBlueSlime, x + 3, y, fz + 1, level + 1, HostilityEnemy, "Cistern Ooze");
            chest(c, x, y + 5, fz + 1, level + 1, ItemRarityBlue, false);
            break;
        case 3:
            spawn(c, Wight, RaceSkeleton, x - 3, y - 3, fz, level + 3, HostilityEnemy, "Old Guardian");
            spawn(c, Wight, RaceSkeleton, x + 3, y + 3, fz, level + 3, HostilityEnemy, "Old Guardian");
            chest(c, x, y, fz, level + 3, ItemRarityBlue + (h >> 9) % 2u, true);
            break;
        default:
            spawn(c, OozeBoss, RaceGreenSlime, x, y, fz, level + 5, HostilityEnemy, "The Undercity Ooze");
            spawn(c, Ooze, RaceYellowSlime, x - 4, y + 4, fz, level + 2, HostilityEnemy, "Ooze Spawn");
            spawn(c, Ooze, RaceYellowSlime, x + 4, y - 4, fz, level + 2, HostilityEnemy, "Ooze Spawn");
            chest(c, x + 5, y, fz, level + 5, 3, true);
            break;
        }
        (void)first;
    }
}

// Night streets: at an alley's dead end, a pair of thugs or a cutpurse after dark (21:00-4:00), and
// alley rats about the bins by day. Not every alley: about one in three has its trouble.
// Patch 711 (the player, 2026-12-07: "more dangerous parts of town"): in a wide capital's Warrens every alley has
// its trouble, and in half of them it does not wait for dark.
void alleys(const Ctx &c, int level) {
    const auto &L = wollay::organic::lots(c.t);
    for (std::size_t i = 0; i < L.alleys.size(); ++i) {
        const auto &a = L.alleys[i];
        const unsigned h = c.hash(int(i), 91);
        const float len = std::hypot(a.u1 - a.u0, a.v1 - a.v0);
        if (len < 16.f) continue;
        const float du = (a.u1 - a.u0) / len, dv = (a.v1 - a.v0) / len;
        const int u = int(std::lround(a.u1 - du * 6)), v = int(std::lround(a.v1 - dv * 6));
        const int x = c.wx(u, v), y = c.wy(u, v);
        if (!c.owns(x, y)) continue;
        const int g = c.ground(x, y);
        if (g < -1000) continue;
        // A dead end's bins.
        object(c, StaticObjectBarrel, c.wx(u + int(dv * 1), v - int(du * 1)), c.wy(u + int(dv * 1), v - int(du * 1)), g + 1, 1.2f, 1.2f, 1.4f, 0);
        const bool warrens = wollay::organic::wardAt(c.t, u, v) == wollay::organic::WardWarrens;
        if (h % 3u == 0 || warrens) {
            const bool cutpurse = (h >> 4) & 1u;
            for (int k = 0; k < (cutpurse && !warrens ? 1 : 2); ++k) {
                Spawn *s = spawn(c, cutpurse ? Cutpurse : Thug, cutpurse ? RaceBandit : (k ? RaceHumanFemale : RaceHumanMale),
                                 x + k, y, g + 1, level + 1, HostilityEnemy,
                                 warrens ? (cutpurse ? "Warren Knife" : "Warren Thug") : cutpurse ? "Cutpurse" : "Alley Thug");
                if (s && !(warrens && ((h >> 6) & 1u))) { s->activeFrom = 21 * 60 * 60000; s->activeUntil = 4 * 60 * 60000; }
            }
        } else if (h % 3u == 1) {
            for (int k = 0; k < 2; ++k) spawn(c, Rat, RaceMole, x - k, y + k, g + 1, (std::max)(1, level - 1), HostilityEnemy, "Alley Rat");
        }
    }
}

// The pieces of this zone: squares, the rarer finds and their people.
void pieces(const Ctx &c, int level) {
    const auto &L = wollay::organic::lots(c.t);
    for (std::size_t n = 0; n < L.pieces.size(); ++n) {
        const auto &q = L.pieces[n];
        const int x = c.wx(q.u, q.v), y = c.wy(q.u, q.v);
        // Only the zones the piece touches do any work.
        if (x + q.r + 12 < c.bx || y + q.r + 12 < c.by || x - q.r - 12 >= c.bx + 256 || y - q.r - 12 >= c.by + 256) continue;
        const int g = c.ground(x, y);
        using namespace wollay::organic;
        switch (q.kind) {
        case PieceMarket: market(c, q);
            if (g > -1000 && (c.hash(int(n), 5) & 1u)) spawn(c, Informant, RaceHumanMale, x + 2, y + 2, g + 1, 1, HostilityFriendlyNpc, "Rumourmonger");
            break;
        case PiecePlaza: {
            static const int centres[] = {0, wollay::works::BeaconTower, wollay::works::Monument, wollay::works::StoneCircle};
            const int centre = plazaCentre(c, q);
            plaza(c, q, centre != 0);
            if (centre) centrepiece(c, q, centres[centre]);
        }
            if (g > -1000 && c.hash(int(n), 6) % 3u == 0) spawn(c, Urchin, RaceHumanFemale, x + 3, y - 3, g + 1, 1, HostilityFriendlyNpc, "Street Urchin");
            break;
        case PieceGarden: {
            const int centre = gardenCentre(c, q);
            garden(c, q, false, centre != 0);
            if (centre) centrepiece(c, q, centre == 1 ? wollay::works::Pond : wollay::works::Greenhouse);
            break;
        }
        case PieceNobleGarden: garden(c, q, true);
            if (g > -1000) spawn(c, Noble, RaceElfFemale, x + 2, y + 2, g + 1, 1, HostilityFriendlyNpc, "Lady of the House");
            break;
        case PieceDock: dock(c, q); break;
        case PieceArena: arena(c, q);
            if (g > -1000) {
                spawn(c, PitFighter, RaceOrcMale, x - 2, y, g + 1, level + 2, HostilityFriendlyNpc, "Pit Champion");
                spawn(c, PitFighter, RaceHumanMale, x + 2, y, g + 1, level + 1, HostilityFriendlyNpc, "Pit Fighter");
            }
            break;
        case PieceStage: stage(c, q);
            if (g > -1000) {
                Spawn *s = spawn(c, Performer, RaceHumanFemale, x, y - 4, g + 2, 1, HostilityFriendlyNpc, "Minstrel");
                if (s) { s->activeFrom = 9 * 60 * 60000; s->activeUntil = 22 * 60 * 60000; }
                s = spawn(c, Performer, RaceGoblinMale, x + 2, y - 4, g + 2, 1, HostilityFriendlyNpc, "Juggler");
                if (s) { s->activeFrom = 10 * 60 * 60000; s->activeUntil = 20 * 60 * 60000; }
            }
            break;
        case PieceLandmark:
            // Patch 711: the spire, a rotunda and a colossus stand in a flagged court of their own; the isle,
            // the bones, the keep and the Undercity's gate keep the ground they were found on.
            if (q.work == LandSpire || q.work == LandRotunda || q.work == LandColossus)
                disc(c, q, true, [&](int du, int dv, int px, int py, int pg) { pave(c, px, py, pg, du, dv); });
            break;
        case PieceMootHall: case PieceLibrary: case PieceFoundersHall: case PieceWatchHouse: {
            const bool cathedral = q.kind == PieceFoundersHall, library = q.kind == PieceLibrary, watch = q.kind == PieceWatchHouse;
            const int a = cathedral ? 8 : watch ? 5 : 6, b = cathedral ? 11 : watch ? 5 : 8, hgt = cathedral ? 11 : 7;
            const Rgb wall = library ? Plaster : Stone, trim = library ? Timber : StoneDark;
            const Rgb glass = Rgb(150, 190, 210);
            const int floor = hall(c, q, a, b, hgt, wall, trim, glass, 1);
            if (floor < -1000) break;
            for (int k = -b + 2; k <= b - 3; k += 2) {
                const int bxw = c.wx(q.u - 2, q.v + k), byw = c.wy(q.u - 2, q.v + k);
                if (library) {
                    object(c, StaticObjectShelf1, c.wx(q.u - a + 1, q.v + k), c.wy(q.u - a + 1, q.v + k), floor + 1, 3.f, .8f, 2.4f, 1);
                    object(c, StaticObjectShelf1, c.wx(q.u + a - 1, q.v + k), c.wy(q.u + a - 1, q.v + k), floor + 1, 3.f, .8f, 2.4f, 3);
                } else if (!watch) {
                    object(c, StaticObjectBench, bxw, byw, floor + 1, 3.f, 1.f, 1.f, 2);
                    object(c, StaticObjectBench, c.wx(q.u + 2, q.v + k), c.wy(q.u + 2, q.v + k), floor + 1, 3.f, 1.f, 1.f, 2);
                }
            }
            const int ax = c.wx(q.u, q.v - b + 2), ay = c.wy(q.u, q.v - b + 2);
            object(c, StaticObjectDesktop, ax, ay, floor + 1, 3.f, 1.5f, 1.2f, 2);
            if (library) spawn(c, Archivist, RaceElfMale, ax, ay + 1, floor + 1, 1, HostilityFriendlyNpc, "Archivist");
            else if (watch) {
                // The watch: a sergeant at the desk and a patrol walking the alleys and the street
                // past the house, round and back.
                spawn(c, Guard, RaceHumanMale, ax + 1, ay + 1, floor + 1, level + 3, HostilityFriendlyNpc, "Watch Sergeant");
                Spawn *p = spawn(c, Guard, RaceHumanMale, c.wx(q.u, q.v + b + 2), c.wy(q.u, q.v + b + 2), floor + 1, level + 3, HostilityFriendlyNpc, "City Watch");
                if (p) {
                    auto *walk = new WalkPathBehavior(3.f);
                    std::vector<plasma::Vector<3, Fixed>> loop;
                    for (const auto &al : L.alleys) {
                        if (loop.size() >= 8) break;
                        const float d = std::hypot(al.u0 - q.u, al.v0 - q.v);
                        if (d > 120.f) continue;
                        for (float f : {0.f, 1.f}) {
                            const int pu = int(al.u0 + (al.u1 - al.u0) * f), pv = int(al.v0 + (al.v1 - al.v0) * f);
                            loop.push_back({Fixed(c.wx(pu, pv)) + .5f, Fixed(c.wy(pu, pv)) + .5f, Fixed(grade_of(c, pu, pv) + 1)});
                        }
                    }
                    if (loop.size() >= 2) {
                        for (const auto &pt : loop) walk->m_path.push_back(pt);
                        for (auto it = loop.rbegin(); it != loop.rend(); ++it) walk->m_path.push_back(*it);
                        auto *seq = new SequentialBehavior;
                        seq->m_behaviors.push_back(new LookAtPlayerBehavior);
                        seq->m_behaviors.push_back(walk);
                        p->m_behavior = seq;
                    } else delete walk;
                }
            } else spawn(c, Steward, RaceHumanMale, ax, ay + 1, floor + 1, 1, HostilityFriendlyNpc, cathedral ? "Hall Warden" : "Moot Steward");
            if (cathedral) {
                // The founders' vault: a stair down behind the desk to the old strongroom and its
                // stone coffers, its keepers restless after dark, and what they still guard.
                const int cz = floor - 8;
                for (int pu = -5; pu <= 5; ++pu) for (int pv = -5; pv <= 5; ++pv) {
                    const int x2 = c.wx(q.u + pu, q.v - 2 + pv), y2 = c.wy(q.u + pu, q.v - 2 + pv);
                    if (!c.owns(x2, y2)) continue;
                    const bool edge = magnitude(pu) == 5 || magnitude(pv) == 5;
                    c.put(x2, y2, cz, StoneDark, BlockBuilding);
                    for (int k = 1; k <= 4; ++k) edge ? c.put(x2, y2, cz + k, Stone, BlockBuilding) : c.air(x2, y2, cz + k);
                    c.put(x2, y2, cz + 5, StoneDark, BlockBuilding);
                    if (!edge && magnitude(pu) == 3 && (pv & 1)) c.put(x2, y2, cz + 1, Rgb(190, 186, 176), BlockBuilding); // coffers
                }
                for (int step = 0; step < 8; ++step) for (int across = 0; across <= 1; ++across) {
                    const int x2 = c.wx(q.u + 6 + across, q.v + 4 - step), y2 = c.wy(q.u + 6 + across, q.v + 4 - step);
                    if (!c.owns(x2, y2)) continue;
                    for (int k = floor - step; k <= floor + 3; ++k) c.air(x2, y2, k);
                    c.put(x2, y2, floor - step - 1, StoneDark, BlockBuilding);
                }
                for (int k = 0; k < 3; ++k) {
                    Spawn *s = spawn(c, Wight, k ? RaceSkeleton : RaceUndeadMale, c.wx(q.u - 2 + k * 2, q.v - 2), c.wy(q.u - 2 + k * 2, q.v - 2), cz + 1,
                                     level + 4, HostilityEnemy, k ? "Vault Bones" : "Restless Founder");
                    if (s) { s->activeFrom = 20 * 60 * 60000; s->activeUntil = 5 * 60 * 60000; }
                }
                chest(c, c.wx(q.u, q.v + 1), c.wy(q.u, q.v + 1), cz + 1, level + 4, ItemRarityBlue + 1, true);
            }
            break;
        }
        case PieceBlackMarket: case PieceHiddenCourt: {
            // A walled court reached through one narrow gap that reads as a doorway in a blank wall;
            // the black market's fence sells what the shops do not, the hidden court keeps a cache.
            const bool marketHere = q.kind == PieceBlackMarket;
            const int r = (std::min)(q.r, 6);
            int floor = -100000;
            for (int du = -r; du <= r; ++du) for (int dv = -r; dv <= r; ++dv) {
                const int u = q.u + du, v = q.v + dv, x2 = c.wx(u, v), y2 = c.wy(u, v);
                if (!c.owns(x2, y2) || onLot(c.t, u, v, 1)) continue;
                const int gg = c.ground(x2, y2);
                if (gg < -1000) continue;
                if (du == 0 && dv == 0) floor = gg;
                clearAbove(c, x2, y2, gg, 5);
                const bool wall = magnitude(du) == r || magnitude(dv) == r;
                const bool gap = dv == r && du == 0;
                if (wall && !gap) for (int k = 1; k <= 5; ++k) c.put(x2, y2, gg + k, k == 5 ? StoneDark : Plaster, BlockBuilding);
                else if (gap) c.put(x2, y2, gg + 4, Timber, BlockBuilding); // a low lintel
                else c.put(x2, y2, gg, ((du + dv) & 1) ? Rgb(120, 110, 98) : Rgb(104, 96, 86), BlockRoad);
            }
            if (floor < -1000) break;
            if (marketHere) {
                Spawn *f = spawn(c, Fence, RaceHumanMale, x, y - 2, floor + 1, level, HostilityFriendlyNpc, "The Fence");
                if (f) {
                    f->classType = ClassItemVendor;
                    for (int k = 0; k < 4; ++k) f->inventory.add(c.w.randomItem(level + 2, k < 2 ? ItemRarityBlue : 3));
                }
                spawn(c, Informant, RaceGoblinMale, x + 2, y + 1, floor + 1, 1, HostilityFriendlyNpc, "Shadow Guild Contact");
                object(c, StaticObjectCrate, x - 3, y + 2, floor + 1, 1.6f, 1.6f, 1.6f, 0);
                object(c, StaticObjectOpenCrate, x - 3, y - 1, floor + 1, 1.6f, 1.6f, 1.2f, 0);
            } else {
                chest(c, x, y - 3, floor + 1, level + 2, ItemRarityBlue + (c.hash(int(n), 9) & 1u), true);
                Zone::Plant p;
                p.type = PlantIvy; p.position = {Fixed(x) + .5f, Fixed(y) + .5f, Fixed(floor + 1)};
                p.scale = .1f; p.rotation = 0.f; p.daylight = 255.f; p.flags = 0;
                if (c.owns(x, y)) c.z.m_plants.push_back(p);
            }
            break;
        }
        default: break;
        }
    }
}

#include "TownGreenery.inl"

void furnish(World &w, Zone &z, const Region::Record &record) {
    if (record.kind != Region::Record::SceneryCity || !w.m_livingGeography || w.m_marketTerritories < 7 || !w.shownWorld()) return;
    const auto plan = wollay::townPlan(record.seed, int(record.center[0]), int(record.center[1]), record.radius, w.m_livingGeography);
    if (!wollay::organic::active(plan)) return;
    const bool grand = wollay::organic::grandCity(plan);   // the quarters: grand walled cities only (the player, 2.2.17)
    const int bx = z.m_position[0] * 256, by = z.m_position[1] * 256;
    const int R = plan.extent + 76;                        // with a walled town's works in the lee of its wall
    if (bx > plan.cx + R || by > plan.cy + R || bx + 256 < plan.cx - R || by + 256 < plan.cy - R) return;
    const Ctx c{w, z, plan, bx, by, wollay::landHash(unsigned(w.m_generationSeed) ^ 0x63697479u, plan.cx, plan.cy), int(record.height), z.m_spawns.size()};
    const std::size_t first = c.first;
    if (grand) {
        const int level = (std::max)(1, wollay::encounterLevel(w.m_generationSeed, plan.cx, plan.cy, 0, true, true));
        pieces(c, level);
        alleys(c, level);
        sewers(c, first, level);
    }
    // The capital's castle and every town's own works and farm, after them.
    castle(c);
    grandWorks(c);     // patch 731 (GrandWonders.h)
    buildWorks(c);
    stableHorses(c);   // patch 725 (SettlementWorks.inl)
    greenery::grow(c); // patch 731 (TownGreenery.inl)
    const bool seat = grandSeat(plan);
    if (seat) capitalLevels(c, first, cityLevel(c));
    dress(z, first);
    if (seat) capitalArms(z, first);
}
} // namespace city_quarters

// Wild produce in open country (FarmPlots.h wildProduce): about one zone in five keeps a small patch,
// two or three on the ground, growing back after it is picked. Never in a town or on a road.
namespace wild_produce {
void grow(World &w, Zone &z, bool townZone) {
    if (!w.m_livingGeography || w.m_marketTerritories < 7 || !w.shownWorld() || townZone) return;
    const int zx = z.m_position[0], zy = z.m_position[1];
    const unsigned key = wollay::landHash(unsigned(w.m_generationSeed) ^ 0x70726f64u, zx, zy);
    if (key % 5u) return;
    for (int attempt = 0; attempt < 10; ++attempt) {
        const unsigned h = wollay::landHash(key, attempt, 0x31);
        const int x = zx * 256 + 24 + int(h % 208u), y = zy * 256 + 24 + int((h >> 8) % 208u);
        if (w.recordInfluence(x, y) > 0.f || wollay::crownCivicGround(x, y)) continue;
        Field *f = w.getField(x, y, &z);
        if (!f || f->m_size <= 0) continue;
        int top = f->m_baseZ + f->m_size - 1;
        while (top > f->m_baseZ && w.getBlock(x, y, top, &z).blockType() == BlockAir) --top;
        const int t = w.getBlock(x, y, top, &z).blockType();
        if (top < 1 || (t != BlockGrass && t != BlockGround && t != BlockSnow && t != BlockSand)) continue;
        if (w.getBlock(x, y, top + 1, &z).isSolid()) continue;
        const int id = wollay::farm::wildProduce(w.terrainTemperature(x, y, &z), w.terrainHumidity(x, y, &z),
                                                 w.vegetationDensity(x, y, &z), h >> 16);
        const int count = 2 + int((h >> 20) % 2u);
        for (int k = 0; k < count; ++k) {
            const int px = x + int((h >> (k * 3)) % 5u) - 2, py = y + int((h >> (k * 3 + 9)) % 5u) - 2;
            if (px / 256 != zx || py / 256 != zy) continue;
            Field *g = w.getField(px, py, &z);
            if (!g || g->m_size <= 0) continue;
            int pz = g->m_baseZ + g->m_size - 1;
            while (pz > g->m_baseZ && w.getBlock(px, py, pz, &z).blockType() == BlockAir) --pz;
            const int pt = w.getBlock(px, py, pz, &z).blockType();
            if (pt != BlockGrass && pt != BlockGround && pt != BlockSnow && pt != BlockSand) continue;
            Zone::ZoneItem item;
            item.item.category = ItemCategoryMaterial; item.item.id = static_cast<unsigned char>(id); item.item.level = 1;
            item.position = {Fixed(px) + .5f, Fixed(py) + .5f, Fixed(pz + 1)};
            item.rotation = float((h >> k) % 360u); item.scale = .1f;
            item.flags = 1 << ZoneItemFlagGeneratedMaterial;
            z.m_items.push_back(item);
        }
        return;
    }
}
} // namespace wild_produce
