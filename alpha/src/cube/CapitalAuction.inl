// Patch 731: the day's auction at a grand capital's exchange, on the host. Included by QuestScenarios.inl
// inside namespace cube::guild (its includes are at the head of that file). include/cube/CapitalAuction.h has
// the lots, the hours and what a line carries; GrandLandmarks.inl lays the court: the auctioneer's dais with
// its table, and two rows of four benches facing it.
//
// The player, 2026-12-10: "people in the chairs actually bidding and talking like an event, items on display, NPCs
// bid, one wins and collects the item, auction ends at end of day and everyone including the stand guy leaves
// (he was still there at 18:07)"; the traveler bids by sitting on a bench.
//
//  * Whoever calls the sale stands at the dais from nine to five (Spawn::activeFrom). Patch 742 (the player,
//    2026-12-10: "There shouldn't literally be a bidder or an auctioneer npc ... They should just be regular
//    npc's that can go in and out of the auction house and bid whenever. Not set npc's that always go there"):
//    the caller and the people on the benches are named people of the city (GrandLandmarks.inl), and the
//    benches fill and empty through the day. Each of sixteen of the city's people has a visit of their own for
//    the day (visitOf: most days they come, some for the opening, the rest at any hour; they stay an hour or
//    three); the spawner makes them on the walk outside at that hour (when no traveler stands by to see
//    it), they come in by the side archway, take a free bench (three are left for travelers; with none free
//    they stand behind the back row until one is), bid when the lot is called, and at their own hour get up
//    and walk out by the archway and away along the walk. A buyer often goes home with what they bought.
//    They have no house in the city to go home to yet: they are made and unmade on the walk outside.
//  * From ten each lot is laid on the table (a real item, held for the auctioneer so nobody lifts it), called,
//    bid up from the benches, knocked down, and its buyer walks to the dais and takes it away.
//  * A traveler sitting on one of the benches is asked for each bid on a strip of choices with its price
//    ("Bid 14 silver" / "Sit this one out", MenuBid). The bidders answer up to what the lot is worth to them.
//    A lot knocked down to the traveler is paid from their own purse (patch 739: copper, silver and gold; the
//    prices are whole silver) and held on the table in their name.
//  * At five the auctioneer calls the last lot, and he and the bidders walk off and are gone until morning.
//
// Nothing here is saved: the sale is the host's alone and starts again where the day stands.
namespace auction_host {
class Still final : public Behavior {   // a seated bidder stays seated
public:
    Behavior *clone() override { return new Still(); }
    bool Update(Creature *c, World *, int, ServerUpdates *) override { c->m_entityData.acceleration = {0, 0, 0}; return true; }
};
enum Phase { Gathering, Bidding, GoingOnce, GoingTwice, Collecting, Pausing, Leaving, Shut };
enum Doing { Loose, ToBench, Seated, ToDais, Away, Arriving };
struct Bidder {
    long long id = 0; int bench = -1, doing = Loose, since = 0;
    int stand = -1;                          // patch 742: with no bench free, a place behind the back row
    int leave = 0;                           // patch 742: the hour they go home
    Point route[6]; int legs = 0, leg = 0;   // the way in, and the way out
};
struct Court {
    long long auctioneer = 0;
    Point origin;                       // the auctioneer's place on the dais
    int ux = 0, uy = 0, floorZ = 0;     // the way the benches lie from the dais, and the court's floor
    std::vector<rest_seat::Address> benches;
    Bidder bidders[10]; int count = 0;
    std::set<long long> gone;           // patch 742: those who have been and gone today
    int goneDay = -1;
    Bidder host;                        // the auctioneer on his way out
    int phase = Gathering, sec = 0, quiet = 0;
    int number = 0, lot = -1, price = 0, step = 5, ceiling = 0, bidsLeft = 0, day = -1;
    long long leader = 0;               // the high bidder: one of the bidders or a traveler
    bool opened = false;
    unsigned itemKey = 0; int itemZoneX = 0, itemZoneY = 0;
    std::set<long long> passed;         // travelers sitting this lot out
};
std::map<long long, Court> &courts() { static std::map<long long, Court> all; return all; }

bool courtFolk(const Creature &c, int kind) {
    const int tag = c.m_entityData.questZone[2];
    return (tag & ~255) == settlement_voices::Tag && (tag & 255) == kind;
}
// Patch 742: one of the city's people's day at the sale, by the day and who they are: whether they come, the
// hour they walk in and the hour they go home.
struct Visit { bool comes = false; int arrive = 0, leave = 0; };
Visit visitOf(const World &w, const Town &t, long long id) {
    const unsigned h = wollay::landHash(t.key ^ unsigned(w.getSeed()) ^ 0x76697374u, w.m_day, int(unsigned(id) ^ unsigned(id >> 32)));
    const int minute = auction::Hour / 60;
    Visit v;
    v.comes = h % 100u < 84u;
    // One in four is there for the opening; the rest come at any hour up to half past three.
    v.arrive = auction::ArriveAt + ((h >> 7) % 4u == 0 ? 10 + int((h >> 9) % 45u) : 20 + int((h >> 9) % 370u)) * minute;
    v.leave = (std::min)(auction::CloseAt, v.arrive + (70 + int((h >> 19) % 140u)) * minute);
    return v;
}
// The spawner makes each of them in the hours of today's visit and at no other time.
void keepHours(World &w, Court &c, const Town &t) {
    if (c.goneDay != w.m_day) { c.goneDay = w.m_day; c.gone.clear(); }
    const int ox = int(c.origin[0]), oy = int(c.origin[1]);
    for (int zx = (ox - 64) / 256; zx <= (ox + 64) / 256; ++zx) for (int zy = (oy - 64) / 256; zy <= (oy + 64) / 256; ++zy) {
        Zone *z = w.zone(zx, zy);
        if (!z) continue;
        for (Spawn *s : z->m_spawns) {
            if (!s || (s->questZone[2] & ~255) != settlement_voices::Tag || (s->questZone[2] & 255) != settlement_voices::Patron) continue;
            const float dx = float(s->position[0] - c.origin[0]), dy = float(s->position[1] - c.origin[1]);
            if (dx * dx + dy * dy > 64.f * 64.f) continue;
            const Visit v = visitOf(w, t, s->creatureId);
            // Nobody is made on the walk while a traveler stands there to see it: they are a little late instead.
            if (v.comes && !c.gone.count(s->creatureId) && WalkPathBehavior::unseen(&w, s->position, 14.f)) { s->activeFrom = v.arrive; s->activeUntil = v.leave; }
            else { s->activeFrom = 2; s->activeUntil = 1; }
        }
    }
}
Zone::Object *benchAt(World &w, const rest_seat::Address &at) {
    Zone *z = w.zone(at[0], at[1]);
    return z && at[2] >= 0 && at[2] < int(z->m_objects.size()) && z->m_objects[size_t(at[2])].type == StaticObjectBench ? &z->m_objects[size_t(at[2])] : nullptr;
}
void walk(Creature &c, const Point &to, float radius) {
    c.clearPath(); c.m_entityData.currentAbility = AbilityNone;
    delete c.m_behavior;
    auto *b = new WalkPathBehavior(radius);
    b->m_timer = 0; b->m_path.push_back(to);
    c.m_behavior = b;
}
void rise(World &w, Court &c, Bidder &b, ServerUpdates &out) {
    if (b.bench < 0 || b.bench >= int(c.benches.size())) {   // patch 742: one who stood at the back
        if (b.doing == Seated) if (auto *who = w.creatureByID(b.id)) who->m_entityData.currentAbility = AbilityNone;
        return;
    }
    if (auto *o = benchAt(w, c.benches[size_t(b.bench)])) if (o->occupantId == b.id) {
        o->occupantId = 0;
        out.objects.push_back(ServerUpdates::ZoneObjectPacket(c.benches[size_t(b.bench)], *o));
    }
    if (auto *who = w.creatureByID(b.id)) who->m_entityData.currentAbility = AbilityNone;
}
bool beside(const Point &p, const Point &q, float r) {   // on the plan: the dais stands three over the floor
    const float dx = float(p[0] - q[0]), dy = float(p[1] - q[1]);
    return dx * dx + dy * dy < r * r;
}
// The way out of the court at closing: clear of the benches and the fountain, to the archway through the
// nearer side range and out by it, where the walls hide the leaving.
void sendOff(World &w, const Court &c, Bidder &b) {
    Creature *who = w.creatureByID(b.id);
    b.doing = Away; b.since = 0; b.leg = 0; b.legs = 0;
    if (!who) return;
    const int ax = -c.uy, ay = c.ux;   // across the court
    const float dx = float(who->m_entityData.position[0] - c.origin[0]), dy = float(who->m_entityData.position[1] - c.origin[1]);
    const float across = dx * float(ax) + dy * float(ay), along = dx * float(c.ux) + dy * float(c.uy);
    const float side = across > .5f ? 1.f : across < -.5f ? -1.f : (b.id & 1) ? 1.f : -1.f;
    auto at = [&](float pa, float pb) {
        return Point(c.origin[0] + Fixed(float(ax) * pa + float(c.ux) * pb), c.origin[1] + Fixed(float(ay) * pa + float(c.uy) * pb),
                     Fixed(c.floorZ + 1));
    };
    if (along < 6.f) b.route[b.legs++] = at(side * 3.5f, 2.f);              // off the dais, beside the table
    // Before the front row of benches, or behind the back one.
    b.route[b.legs++] = at(side * 11.f, along < 6.f ? 6.5f : along < 11.5f ? 7.5f : 15.5f);
    b.route[b.legs++] = at(side * 18.f, 19.f);
    b.route[b.legs++] = at(side * 30.5f, 19.f);   // patch 742: out of the archway, short of the bench on the walk,
    b.route[b.legs++] = at(side * 31.f, 33.f);    // and away along the walk under the wall
    walk(*who, b.route[0], 1.6f);
}
// The lot on the table: laid, kept in the auctioneer's name while it stands, and taken away.
Zone::ZoneItem *lotItem(World &w, Court &c, Zone **zone = nullptr) {
    if (!c.itemKey) return nullptr;
    Zone *z = w.zone(c.itemZoneX, c.itemZoneY);
    if (zone) *zone = z;
    if (z) for (auto &it : z->m_items) if (it.spawnKey == c.itemKey) return &it;
    return nullptr;
}
void clearLot(World &w, Court &c, ServerUpdates &out) {
    Zone *z = nullptr;
    if (lotItem(w, c, &z)) {
        for (auto it = z->m_items.begin(); it != z->m_items.end(); ++it) if (it->spawnKey == c.itemKey) { z->m_items.erase(it); break; }
        z->m_modified = true; out.items.emplace_back(*z);
    }
    c.itemKey = 0;
}
Point tableTop(const Court &c) {
    return Point(c.origin[0] + Fixed(c.ux * 2), c.origin[1] + Fixed(c.uy * 2), Fixed(c.floorZ) + Fixed(3.7f));
}
void layLot(World &w, Court &c, Creature &auctioneer, int level, ServerUpdates &out) {
    clearLot(w, c, out);
    const Point at = tableTop(c);
    Zone *z = w.zone(int(at[0]) / 256, int(at[1]) / 256);
    if (!z) return;
    Zone::ZoneItem drop;
    drop.spawnKey = freshPickupKey();
    drop.item = auction::item(c.lot, level, unsigned(c.number * 131 + c.day * 7));
    drop.position = at; drop.rotation = 0.f; drop.scale *= 1.7f; drop.dropTime = 0; drop.dropDay = w.m_day;
    drop.reservedId = auctioneer.m_id; drop.reservationMs = 60000;
    strncpy_s(drop.reservedName, auctioneer.m_entityData.name, _TRUNCATE);
    z->m_items.push_back(drop); z->m_modified = true;
    out.items.emplace_back(*z);
    c.itemKey = drop.spawnKey; c.itemZoneX = z->m_position[0]; c.itemZoneY = z->m_position[1];
}
// One line of the sale, to every traveler in the court (or to one).
void call(World &w, const Court &c, const Town &t, long long who, int beat, int price, long long depth,
          const std::list<Creature *> &players, ServerUpdates &out, const Creature *only = nullptr, const Creature *skip = nullptr) {
    for (auto *p : players) {
        if (!p || p->m_entityData.hp <= 0 || (only && p != only) || p == skip) continue;
        if (!withinReach(p->m_entityData.position, c.origin, 46.f)) continue;
        ServerUpdates::ScarPassage e{}; e.player = p->m_id; e.worldSeed = w.getSeed(); e.reply = Reply + ScenarioLine; e.deepest = who;
        e.position = Point(Fixed(t.x), Fixed(t.y), Fixed(w.m_day));
        e.layer = Layer; e.discoveries = auction::pack(c.lot, c.number); e.depth = depth; e.anchor = price; e.archiveDone = t.level; e.move = beat;
        out.scarPassages.push_back(e);
    }
}
int nextPrice(const Court &c) { return c.leader ? c.price + c.step : c.price; }
// The travelers on the court's benches.
void seatedTravelers(World &w, const Court &c, std::vector<Creature *> &out) {
    for (const auto &at : c.benches) if (auto *o = benchAt(w, at)) if (o->occupantId)
        if (auto *p = w.creatureByID(o->occupantId)) if (p->m_entityData.hostilityType == HostilityPlayer && p->m_entityData.hp > 0) out.push_back(p);
}
void offer(World &w, Court &c, const Town &t, const std::list<Creature *> &players, ServerUpdates &out) {
    std::vector<Creature *> seated; seatedTravelers(w, c, seated);
    for (auto *p : seated) {
        if (p->m_id == c.leader || c.passed.count(p->m_id)) continue;
        call(w, c, t, c.auctioneer, auction::Offer, nextPrice(c), 0, players, out, p); // their own screen knows their purse
    }
}
bool findCourt(World &w, const Town &t, Court &c) {
    Creature *found = nullptr;
    for (auto &entry : w.m_creatures) {
        auto *who = entry.second;
        if (!who || who->m_entityData.hp <= 0 || !courtFolk(*who, settlement_voices::Caller)) continue;
        const float dx = float(int(who->m_entityData.position[0]) - t.x), dy = float(int(who->m_entityData.position[1]) - t.y);
        if (dx * dx + dy * dy < float(t.radius) * float(t.radius)) { found = who; break; }
    }
    if (!found) return false;
    c = Court{};
    c.auctioneer = found->m_id; c.origin = found->m_entityData.origin;
    // The benches: the eight within sixteen blocks of the dais, a floor or two below it.
    const int ox = int(c.origin[0]), oy = int(c.origin[1]);
    long long sx = 0, sy = 0, sz = 0;
    for (int zx = (ox - 16) / 256; zx <= (ox + 16) / 256; ++zx) for (int zy = (oy - 16) / 256; zy <= (oy + 16) / 256; ++zy) {
        Zone *z = w.zone(zx, zy);
        if (!z) continue;
        for (size_t i = 0; i < z->m_objects.size(); ++i) {
            const auto &o = z->m_objects[i];
            if (o.type != StaticObjectBench) continue;
            const int bx = int(o.position[0]) - ox, by = int(o.position[1]) - oy, bz = int(o.position[2]) - int(c.origin[2]);
            if (bx * bx + by * by > 16 * 16 || bx * bx + by * by < 36 || bz > 1 || bz < -6) continue;
            c.benches.emplace_back(zx, zy, int(i));
            sx += bx; sy += by; sz += int(o.position[2]);
        }
    }
    if (c.benches.size() < 4) { c.auctioneer = 0; return false; }   // the court is not loaded yet
    if (std::llabs(sx) >= std::llabs(sy)) c.ux = sx > 0 ? 1 : -1; else c.uy = sy > 0 ? 1 : -1;
    c.floorZ = int(sz / static_cast<long long>(c.benches.size())) - 1;
    return true;
}
// A lot left on the table by a sale that was cut short (the host closed) is nobody's to pick up.
void sweepTable(World &w, Court &c, ServerUpdates &out) {
    const Point at = tableTop(c);
    Zone *z = w.zone(int(at[0]) / 256, int(at[1]) / 256);
    if (!z) return;
    bool changed = false;
    for (auto it = z->m_items.begin(); it != z->m_items.end();) {
        const float dx = float(it->position[0] - at[0]), dy = float(it->position[1] - at[1]), dz = float(it->position[2] - at[2]);
        if (dx * dx + dy * dy < 4.f && dz * dz < 4.f && it->scale > 1.5f / 14.f && it->spawnKey && it->spawnKey != c.itemKey) { it = z->m_items.erase(it); changed = true; }
        else ++it;
    }
    if (changed) { z->m_modified = true; out.items.emplace_back(*z); }
}
// A point of the court: across it from the dais's middle, and along it from the dais toward the benches.
Point courtAt(const Court &c, float across, float along) {
    const int ax = -c.uy, ay = c.ux;
    return Point(c.origin[0] + Fixed(float(ax) * across + float(c.ux) * along), c.origin[1] + Fixed(float(ay) * across + float(c.uy) * along),
                 Fixed(c.floorZ + 1));
}
// Where someone with no bench stands: behind the back row, either side of the aisle.
Point standAt(const Court &c, int stand) { return courtAt(c, (stand & 1 ? -1.f : 1.f) * (5.f + 4.f * float(stand / 2)), 17.5f); }
// Patch 742: the way in from the walk outside: to the mouth of the nearer side archway, through it, and round
// the rows to the side of their own bench (before the front row, or behind the back one).
void comeIn(World &w, const Court &c, Bidder &b) {
    Creature *who = w.creatureByID(b.id);
    b.doing = Arriving; b.since = 0; b.leg = 0; b.legs = 0;
    if (!who) return;
    const int ax = -c.uy, ay = c.ux;
    const float across = float(who->m_entityData.position[0] - c.origin[0]) * float(ax) + float(who->m_entityData.position[1] - c.origin[1]) * float(ay);
    const float side = across >= 0.f ? 1.f : -1.f;
    float row = 15.5f;
    if (b.bench >= 0) if (auto *o = benchAt(w, c.benches[size_t(b.bench)])) {
        const float along = float(o->position[0] - c.origin[0]) * float(c.ux) + float(o->position[1] - c.origin[1]) * float(c.uy);
        if (along < 11.5f) row = 7.5f;
    }
    b.route[b.legs++] = courtAt(c, side * 30.5f, 19.f);
    b.route[b.legs++] = courtAt(c, side * 18.f, 19.f);
    b.route[b.legs++] = courtAt(c, side * 11.f, row);
    walk(*who, b.route[0], 1.6f);
}
// A bench for one of the city's people: three are left for travelers; with none free they stand at the back.
void place(World &w, Court &c, Bidder &b) {
    const int n = int(c.benches.size());
    b.bench = -1; b.stand = -1;
    for (int k = 0; k < n && b.bench < 0; ++k) {
        const int at = (int(unsigned(b.id) % 7u) + k * 3) % n;
        bool taken = n >= 8 && (at == 2 || at == 5 || at == 7);
        for (int i = 0; i < c.count; ++i) taken = taken || (c.bidders[i].id != b.id && c.bidders[i].bench == at);
        auto *o = benchAt(w, c.benches[size_t(at)]);
        if (!taken && o && (!o->occupantId || o->occupantId == b.id)) b.bench = at;
    }
    if (b.bench >= 0) return;
    for (int k = 0; k < 6 && b.stand < 0; ++k) {
        bool taken = false;
        for (int i = 0; i < c.count; ++i) taken = taken || (c.bidders[i].id != b.id && c.bidders[i].stand == k);
        if (!taken) b.stand = k;
    }
}
void gather(World &w, Court &c, const Town &t) {
    for (auto &entry : w.m_creatures) {
        auto *who = entry.second;
        if (c.count >= 10) break;
        if (!who || who->m_entityData.hp <= 0 || !courtFolk(*who, settlement_voices::Patron) ||
            !withinReach(who->m_entityData.position, c.origin, 64.f)) continue;
        bool known = false;
        for (int i = 0; i < c.count; ++i) known = known || c.bidders[i].id == who->m_id;
        if (known) continue;
        if (c.gone.count(who->m_id)) { who->m_despawnDistance = -20.f; continue; }   // been and gone today
        Bidder b; b.id = who->m_id;
        const Visit v = visitOf(w, t, b.id);
        // (Someone here out of their hours, made before the day's visits were known, goes straight home.)
        b.leave = v.comes && w.m_time < v.leave ? v.leave : w.m_time;
        place(w, c, b);
        if (b.bench < 0 && b.stand < 0) continue;
        // Someone whose hour came a while ago, met by a traveler only now, is in the court already.
        Point seat = b.stand >= 0 ? standAt(c, b.stand) : Point();
        if (b.bench >= 0) if (auto *o = benchAt(w, c.benches[size_t(b.bench)])) seat = o->position;
        if (w.m_time - v.arrive > 6 * (auction::Hour / 60) && WalkPathBehavior::unseen(&w, seat, 48.f)) {
            who->clearPath(); who->m_entityData.position = seat; who->m_entityData.velocity = {0, 0, 0};
            b.doing = Loose;
        } else comeIn(w, c, b);
        c.bidders[c.count++] = b;
    }
}
// Keeps each of them on the way in, on the way to their place, at it, about the errand they were sent on,
// or on the way home.
void tendBidders(World &w, Court &c, ServerUpdates &out) {
    const int time = w.m_time;
    for (int i = 0; i < c.count; ++i) {
        Bidder &b = c.bidders[i];
        Creature *who = w.creatureByID(b.id);
        if (!who || who->m_entityData.hp <= 0) { rise(w, c, b, out); c.bidders[i] = c.bidders[--c.count]; --i; continue; }
        ++b.since;
        // Their hour to go home: up, and out by the archway (never while the lot is theirs to win or to fetch).
        if (b.leave < auction::CloseAt && time >= b.leave && b.id != c.leader && b.doing != Away && b.doing != ToDais) {
            rise(w, c, b, out);
            sendOff(w, c, b);
            c.gone.insert(b.id);
            continue;
        }
        if (b.doing == Arriving || b.doing == Away) {
            // (The first leg in is the long one: down the walk to the mouth of the archway.)
            const int patience = b.doing == Arriving && b.leg == 0 ? 28 : 14;
            if (b.leg < b.legs && !beside(who->m_entityData.position, b.route[b.leg], 2.4f) && b.since <= patience) continue;
            if (b.leg + 1 < b.legs) { b.since = 0; walk(*who, b.route[++b.leg], 1.6f); continue; }
            if (b.doing == Arriving) { b.doing = Loose; b.since = 0; continue; }
            // Out on the walk: gone once no traveler is close enough to watch them go.
            if (!WalkPathBehavior::unseen(&w, who->m_entityData.position, 14.f) && b.since <= 45) continue;
            who->m_despawnDistance = -20.f;
            c.bidders[i] = c.bidders[--c.count]; --i;
            continue;
        }
        if (b.bench < 0) {
            // Standing behind the back row.
            if (b.stand < 0) { place(w, c, b); if (b.bench < 0 && b.stand < 0) continue; }
            if (b.bench < 0) {
                const Point at = standAt(c, b.stand);
                if (b.doing == Loose) { walk(*who, at, 1.2f); b.doing = ToBench; b.since = 0; }
                else if (b.doing == ToBench && (withinReach(who->m_entityData.position, at, 1.8f) || b.since > 22)) {
                    who->clearPath(); who->m_entityData.acceleration = {0, 0, 0}; who->m_entityData.velocity = {0, 0, 0};
                    delete who->m_behavior; who->m_behavior = new Still();
                    const float dx = float(c.origin[0] - who->m_entityData.position[0]), dy = float(c.origin[1] - who->m_entityData.position[1]);
                    who->m_entityData.rotation[2] = std::atan2(-dx, dy) * 57.29578f;   // toward the dais
                    b.doing = Seated; b.since = 0;
                } else if (b.doing == Seated && b.since % 12 == 0) {
                    // A bench has come free: they take it.
                    Bidder seat = b; place(w, c, seat);
                    if (seat.bench >= 0) { b = seat; b.doing = Loose; b.since = 0; }
                }
                continue;
            }
        }
        auto *o = benchAt(w, c.benches[size_t(b.bench)]);
        if (!o) continue;
        switch (b.doing) {
        case Loose:
            walk(*who, o->position, 1.4f); b.doing = ToBench; b.since = 0; break;
        case ToBench:
            if (o->occupantId && o->occupantId != b.id) { place(w, c, b); b.doing = Loose; break; }   // a traveler took it
            if (withinReach(who->m_entityData.position, o->position, 2.6f) || b.since > 22) {
                who->clearPath(); who->m_entityData.acceleration = {0, 0, 0}; who->m_entityData.velocity = {0, 0, 0};
                delete who->m_behavior; who->m_behavior = new Still();
                o->occupantId = b.id;
                rest_seat::settle(w, *o, c.benches[size_t(b.bench)], *who);
                out.objects.push_back(ServerUpdates::ZoneObjectPacket(c.benches[size_t(b.bench)], *o));
                b.doing = Seated; b.since = 0;
            }
            break;
        case Seated:
            if (o->occupantId != b.id) { b.doing = Loose; }   // unseated by something else: back to the bench
            break;
        default: break;
        }
    }
}
Bidder *bidderOf(Court &c, long long id) {
    for (int i = 0; i < c.count; ++i) if (c.bidders[i].id == id) return &c.bidders[i];
    return nullptr;
}
int seatedBidders(const Court &c) { int n = 0; for (int i = 0; i < c.count; ++i) n += c.bidders[i].doing == Seated; return n; }

void step(World &w, const Town &t, const std::list<Creature *> &players, ServerUpdates &out, unsigned beat) {
    if (beat % 2) return;   // once a second
    auto &all = courts();
    if (all.size() > 16) all.clear();
    Court &c = all[townKey(t.x, t.y)];
    Creature *auctioneer = c.auctioneer ? w.creatureByID(c.auctioneer) : nullptr;
    if (!auctioneer) {
        if (c.auctioneer) { clearLot(w, c, out); c = Court{}; }
        if (beat % 8 || !findCourt(w, t, c)) return;
        auctioneer = w.creatureByID(c.auctioneer);
        if (!auctioneer) return;
        sweepTable(w, c, out);
        keepHours(w, c, t);
    }
    float nearest = 1e9f;
    for (auto *p : players) if (p && p->m_entityData.hp > 0) {
        const float dx = float(p->m_entityData.position[0] - c.origin[0]), dy = float(p->m_entityData.position[1] - c.origin[1]);
        nearest = (std::min)(nearest, dx * dx + dy * dy);
    }
    const int time = w.m_time;
    const bool selling = time >= auction::OpenAt && time < auction::CloseAt;
    ++c.sec;
    if (c.sec % 5 == 1) keepHours(w, c, t);   // patch 742: today's visits, for the spawner
    if (auto *lot = lotItem(w, c)) if (lot->reservedId == c.auctioneer) lot->reservationMs = 60000;
    if (c.phase == Shut) return;
    const bool afterHours = time >= auction::CloseAt || time < auction::ArriveAt;
    // Nobody in the court: the table is cleared and the sale waits. After hours they have simply gone home.
    if (nearest > 70.f * 70.f && c.phase != Leaving) {
        if (c.phase != Gathering) { clearLot(w, c, out); c.phase = Gathering; c.sec = 0; c.leader = 0; }
        if (afterHours) {
            gather(w, c, t);
            for (int i = 0; i < c.count; ++i) { rise(w, c, c.bidders[i], out); if (auto *who = w.creatureByID(c.bidders[i].id)) who->m_despawnDistance = -20.f; }
            auctioneer->m_despawnDistance = -20.f;
            c.phase = Shut;
        } else if (nearest < 240.f * 240.f) {
            // Patch 742: the city's people come and go whether or not a traveler is in the court to see it.
            if (c.sec % 5 == 1 && c.count < 10) gather(w, c, t);
            tendBidders(w, c, out);
        }
        return;
    }
    if (c.phase == Leaving) {
        // Each walks out by the side archway and is gone from beyond it until their hours come round again.
        // (The auctioneer is the court's handle here, so he is let go last.)
        bool walking = false;
        auto tend = [&](Bidder &b, bool last) {
            Creature *who = w.creatureByID(b.id);
            if (!who || b.leg >= b.legs) return;
            ++b.since;
            if (beside(who->m_entityData.position, b.route[b.leg], 2.4f) || b.since > 12) {
                b.since = 0;
                if (++b.leg >= b.legs) { if (!last) who->m_despawnDistance = -20.f; return; }
                walk(*who, b.route[b.leg], 1.6f);
            }
            walking = true;
        };
        for (int i = 0; i < c.count; ++i) tend(c.bidders[i], false);
        tend(c.host, true);
        if (!walking || c.sec >= 60) {
            for (int i = 0; i < c.count; ++i) if (auto *who = w.creatureByID(c.bidders[i].id)) who->m_despawnDistance = -20.f;
            auctioneer->m_despawnDistance = -20.f;
            c.phase = Shut;
        }
        return;
    }
    if (afterHours && (c.phase == Gathering || c.phase == Pausing)) {
        clearLot(w, c, out);
        gather(w, c, t);
        if (c.opened || nearest < 46.f * 46.f) call(w, c, t, c.auctioneer, auction::Close, 0, 0, players, out);
        for (int i = 0; i < c.count; ++i) {
            rise(w, c, c.bidders[i], out);
            sendOff(w, c, c.bidders[i]);
        }
        c.host = Bidder{}; c.host.id = c.auctioneer;
        sendOff(w, c, c.host);
        c.phase = Leaving; c.sec = 0;
        return;
    }
    if (c.sec % 5 == 1 && c.count < 10) gather(w, c, t);
    tendBidders(w, c, out);
    auto hash = [&](int salt) { return wollay::landHash(t.key ^ unsigned(w.getSeed()), w.m_day * 64 + c.number, salt); };
    switch (c.phase) {
    case Gathering: {
        if (!selling || seatedBidders(c) < 1 || c.sec < 4) break;   // patch 742: a sale wants one of them in the court
        if (c.day != w.m_day) { c.day = w.m_day; c.number = 0; c.opened = false; }
        if (!c.opened) { c.opened = true; call(w, c, t, c.auctioneer, auction::Open, 0, 0, players, out); c.sec = 0; c.phase = Pausing; c.quiet = 5; break; }
        int n = 0; const auction::Lot *lots_ = auction::lots(n);
        ++c.number;
        int lot = int(hash(0x4c4f54) % unsigned(n));
        if (lot == c.lot) lot = (lot + 1) % n;
        c.lot = lot;
        // Patch 739: copper, in whole silver. A lot opens at its table price in silver (4 to 12), raised by the
        // land's band in the far capitals, and goes up by a silver or a few at a time.
        const int silver = (std::max)(1, (coin(lots_[lot].price * (4 + t.band) / 4) + 50) / 100);
        c.price = silver * 100;
        c.step = (std::max)(1, silver / 8) * 100;
        c.ceiling = c.price * int(150 + hash(0x43454c) % 90u) / 100;
        c.bidsLeft = 2 + int(hash(0x424944) % 4u);
        c.leader = 0; c.passed.clear();
        layLot(w, c, *auctioneer, t.level, out);
        std::vector<Creature *> seated; seatedTravelers(w, c, seated);
        for (auto *p : players) {   // those on the benches are asked; everyone else hears the lot called
            bool sits = false; for (auto *q : seated) sits = sits || q == p;
            if (!sits) call(w, c, t, c.auctioneer, auction::Present, c.price, hash(1) % 3u, players, out, p);
        }
        offer(w, c, t, players, out);
        c.phase = Bidding; c.sec = 0; c.quiet = 0;
        break;
    }
    case Bidding: {
        ++c.quiet;
        if (c.bidsLeft > 0 && c.quiet >= 4) {
            // One of the seated bidders who does not hold the lot raises it.
            Bidder *pick = nullptr; int seen = 0;
            const unsigned roll = hash(0x100 + c.bidsLeft * 7 + c.price);
            for (int i = 0; i < c.count; ++i) {
                Bidder &b = c.bidders[i];
                if (b.doing != Seated || b.id == c.leader) continue;
                if (roll % unsigned(++seen) == 0) pick = &b;
            }
            if (!pick) { c.bidsLeft = 0; break; }
            c.price = nextPrice(c); c.leader = pick->id; --c.bidsLeft; c.quiet = 0;
            if (c.price + c.step > c.ceiling) c.bidsLeft = 0;
            call(w, c, t, pick->id, auction::Bid, c.price, roll >> 8 & 3u, players, out);
        } else if (c.quiet == 2 && c.leader) {
            // The auctioneer has the bid: those on the benches are asked for the next, the rest hear it stand.
            std::vector<Creature *> seated; seatedTravelers(w, c, seated);
            for (auto *p : players) {
                bool asked = false;
                for (auto *q : seated) asked = asked || (q == p && p->m_id != c.leader && !c.passed.count(p->m_id));
                if (!asked) call(w, c, t, c.auctioneer, auction::Standing, c.price, nextPrice(c), players, out, p);
            }
            offer(w, c, t, players, out);
        } else if (c.bidsLeft <= 0 && c.quiet >= 7) {
            call(w, c, t, c.auctioneer, auction::Once, c.price, 0, players, out); c.phase = GoingOnce; c.quiet = 0;
        }
        break;
    }
    case GoingOnce:
        if (++c.quiet >= 4) { call(w, c, t, c.auctioneer, auction::Twice, c.price, 0, players, out); c.phase = GoingTwice; c.quiet = 0; }
        break;
    case GoingTwice: {
        if (++c.quiet < 4) break;
        Creature *buyer = c.leader ? w.creatureByID(c.leader) : nullptr;
        c.phase = Pausing; c.quiet = 7; c.sec = 0;
        if (buyer && buyer->m_entityData.hostilityType == HostilityPlayer) {
            auto *lot = lotItem(w, c);
            if (lot) {
                {
                    // Theirs: held on the table in their name, at a level they can use.
                    lot->item.level = short((std::min)(int(lot->item.level), (std::max)(1, int(buyer->m_entityData.level))));
                    lot->reservedId = buyer->m_id; lot->reservationMs = 180000;
                    strncpy_s(lot->reservedName, buyer->m_entityData.name, _TRUNCATE);
                    if (Zone *z = w.zone(c.itemZoneX, c.itemZoneY)) { z->m_modified = true; out.items.emplace_back(*z); }
                    c.itemKey = 0;   // no longer the court's to clear
                    call(w, c, t, c.auctioneer, auction::TravelerWon, c.price, 0, players, out);
                    coinPassage(w, *buyer, CoinCharged, c.price, out);
                    sound(out, buyer->m_entityData.position, SoundLevelUp2, 1.1f, .35f);
                    break;
                }
            }
            clearLot(w, c, out);
            break;
        }
        Bidder *won = bidderOf(c, c.leader);
        if (!won || !buyer) { clearLot(w, c, out); break; }
        call(w, c, t, c.auctioneer, auction::Sold, c.price, hash(2) % 3u, players, out);
        rise(w, c, *won, out);
        walk(*buyer, Point(c.origin[0] + Fixed(c.ux * 5), c.origin[1] + Fixed(c.uy * 5), Fixed(c.floorZ + 1)), 1.6f);
        won->doing = ToDais; won->since = 0;
        c.phase = Collecting; c.quiet = 0;
        break;
    }
    case Collecting: {
        Bidder *won = bidderOf(c, c.leader);
        Creature *buyer = won ? w.creatureByID(won->id) : nullptr;
        ++c.quiet;
        const Point foot(c.origin[0] + Fixed(c.ux * 5), c.origin[1] + Fixed(c.uy * 5), Fixed(c.floorZ + 1));
        if (!won || !buyer || c.quiet >= 14 || withinReach(buyer->m_entityData.position, foot, 3.f)) {
            clearLot(w, c, out);
            if (won && buyer) {
                call(w, c, t, won->id, auction::Collected, c.price, hash(3) % 4u, players, out);
                sound(out, buyer->m_entityData.position, SoundPickup, .9f, .3f);
                won->doing = Loose;   // and back to the bench,
                if (hash(4) % 5u < 3u) won->leave = time;   // or, three times in five, home with it (patch 742)
            }
            c.phase = Pausing; c.quiet = 6;
        }
        break;
    }
    case Pausing:
        if (--c.quiet <= 0) { c.phase = Gathering; c.sec = 4; }
        break;
    default: break;
    }
}
// A traveler's answer to the auctioneer's offer: a bid at the price asked, or sitting the lot out.
void bid(World &w, Creature &p, int answer, ServerUpdates &out) {
    if (w.m_client || p.m_entityData.hostilityType != HostilityPlayer || p.m_entityData.hp <= 0) return;
    for (auto &entry : courts()) {
        Court &c = entry.second;
        if (!c.auctioneer || !withinReach(p.m_entityData.position, c.origin, 30.f)) continue;
        if (c.phase != Bidding && c.phase != GoingOnce && c.phase != GoingTwice) return;
        std::vector<Creature *> seated; seatedTravelers(w, c, seated);
        bool sits = false; for (auto *q : seated) sits = sits || q == &p;
        if (!sits || p.m_id == c.leader) return;
        if (!answer) { c.passed.insert(p.m_id); return; }
        const Town &t = town(w, int(entry.first >> 32), int(unsigned(entry.first & 0xffffffffu)));
        c.price = nextPrice(c); c.leader = p.m_id; c.phase = Bidding; c.quiet = 0;
        // The benches answer for as long as the lot is worth it to them.
        c.bidsLeft = c.price + c.step <= c.ceiling ? (std::max)(c.bidsLeft, 1) : 0;
        std::list<Creature *> near_;
        for (auto &other : w.m_creatures) if (other.second && other.second->m_entityData.hostilityType == HostilityPlayer) near_.push_back(other.second);
        call(w, c, t, c.auctioneer, auction::TravelerBid, c.price, 0, near_, out);
        return;
    }
}
} // namespace auction_host
