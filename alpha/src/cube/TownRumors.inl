// 2.2.15 town rumours, host side (TownRumors.h has the design). Included at the end of
// Fieldcraft.cpp (client and server builds). No rand() is drawn, nothing is spawned, no zone or
// save layout changes. New world-database keys: nova/rumors/told/v1/<seal> (what each traveler has
// been told) and nova/rumors/seen/v1/<x>_<y> (a camp or island cluster seen standing, or refused).
#include "cube/TownRumors.h"
#include "cube/StreetExchanges.h"
#include "cube/DeepwayVoices.h"
#include "cube/TownDepths.h"
#include "cube/RaceIds.h"
#include "cube/TalkHold.h"
#include "cube/FieldSightings.h"
#include "cube/HouseholdOrders.h"
#include "cube/TownGuild.h"
#include "cube/WollayMarket.h"
#include "cube/SkillTreeFx.h" // 2.2.18: Gossip, Well Connected, Folk Hero
#include "cube/CavernRelief.h"
#include "cube/RegionalFreight.h"
#include "cube/ServerUpdates.h"
#include "cube/TravelerIdentity.h"
#include "cube/Waterfalls.h"
#include "cube/WildCamps.h"
#include "cube/WollayDungeonState.h"
#include "cube/WollayHeights.h"
#include "cube/Zone.h"
#include <algorithm>
#include <cmath>
#include <atomic>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <vector>
#include <windows.h>

namespace cube { namespace rumors {
namespace {
constexpr int Near = 200, Far = 4500, PortFar = 6000;

// ---- what each traveler has been told (per seal, saved) ----
struct Told { int x = 0, y = 0, kind = 0, day = 0; long long teller = 0; };
struct Book { bool loaded = false; std::vector<Told> told; };
struct Proof { int stands = -1, z = 0; };
struct Sent { unsigned hash = 0; int at = 0; int seen = 0; };
struct Cand { Lead lead; int proof = 0; /* 0 sure, 1 camp, 2 sky */ wildcamps::Site camp; int zx = 0, zy = 0; };
struct TownCands { bool complete = false; int tried = 0; int at = 0; std::vector<Cand> c; };
// 2.2.17: the lists are made by the zone generation thread (service) and read by the frame, so they are
// shared, finished lists behind a lock; the frame queues the towns it lacks (at most 16 waiting).
struct TownBook {
    std::mutex lock;
    std::map<long long, std::shared_ptr<const TownCands>> lists;
    struct Want { long long key; int x, y; };
    std::vector<Want> wanted;
};
}

struct Archive {
    std::map<std::string,Book> travelers;
    std::map<long long,Proof> proofs;
    std::map<long long,std::map<long long,Sent>> sent;
    TownBook surveys;
};
std::shared_ptr<Archive> newArchive() { return std::make_shared<Archive>(); }

namespace {
std::string bookKey(const Creature &p) { return traveler::key("nova/rumors/told/v1/", p.m_legacySeal.data()); }
Book *bookOf(World &w, const Creature &p)
{
    const std::string key = bookKey(p);
    if (key.empty() || !w.m_database.isOpen()) return nullptr;
    auto &travelers=w.m_rumors->travelers;
    if(travelers.size()>=256 && !travelers.count(key)) travelers.clear();
    Book &b = travelers[key];
    if (b.loaded) return &b;
    BytesIO data; bool found=false;
    if(!w.m_database.readOptional(key,data,found)) return nullptr;
    if(found) {
        if(data.size()<8) return nullptr;
        int version=0,count=0;
        data.read(&version,4);data.read(&count,4);
        if(version!=1 || count<0 || count>4096 || data.size()!=8+count*int(sizeof(Told))) return nullptr;
        std::vector<Told> rows(count);
        if(count) data.read(rows.data(),count*int(sizeof(Told)));
        for(const auto &row:rows) if(row.x<0 || row.x>=BlocksPerWorld || row.y<0 || row.y>=BlocksPerWorld ||
            row.kind<0 || row.kind>=LeadKinds) return nullptr;
        b.told=std::move(rows);
    }
    b.loaded=true;
    return &b;
}
bool save(World &w, const Creature &p, const Book &b)
{
    BytesIO data;
    const int version = 1, count = int(b.told.size());
    data.write(&version, 4); data.write(&count, 4);
    if (count) data.write(b.told.data(), count * int(sizeof(Told)));
    return w.m_database.write(bookKey(p),data.m_data.data(),data.size());
}
bool told(const Book &b, int x, int y)
{
    for (const auto &t : b.told) if (t.x == x && t.y == y) return true;
    return false;
}
bool toldToday(const Book &b, long long teller, int day)
{
    for (const auto &t : b.told) if (t.teller == teller && t.day == day) return true;
    return false;
}
// 2.2.18: how many leads this teller told the traveler today (the skill book's Gossip lets a teller
// share more than Alpha's one a day; skill_tree::leadsPerDay).
int toldOn(const Book &b, long long teller, int day)
{
    int n = 0;
    for (const auto &t : b.told) if (t.teller == teller && t.day == day) ++n;
    return n;
}

// ---- places that only prove themselves once their zone is built (camps, island clusters) ----
// stands: 1 seen standing (z its height), 0 the ground refused it; unknown until a zone was loaded.
long long placeKey(int x, int y) { return (static_cast<long long>(x) << 32) | unsigned(y); }
std::string proofKey(int x, int y) { return "nova/rumors/seen/v1/" + std::to_string(x) + "_" + std::to_string(y); }
Proof proofOf(World &w, int x, int y)
{
    auto &memory = w.m_rumors->proofs;
    auto it = memory.find(placeKey(x, y));
    if (it != memory.end()) return it->second;
    Proof p;
    BytesIO data; bool found = false;
    if (w.m_database.isOpen() && w.m_database.readOptional(proofKey(x, y), data, found) && found && data.size() == int(sizeof(Proof)))
        data.read(&p, int(sizeof(Proof)));
    if (p.stands != 0 && p.stands != 1) p = Proof{};
    // Only this file writes the key, so after one read the memory is the answer (prove() updates it).
    if (memory.size() > 8192) memory.clear();
    memory[placeKey(x, y)] = p;
    return p;
}
void prove(World &w, int x, int y, bool stands, int z)
{
    Proof now; now.stands = stands ? 1 : 0; now.z = z;
    const Proof was = proofOf(w, x, y);
    if (was.stands == now.stands && was.z == now.z) return;
    w.m_rumors->proofs[placeKey(x, y)] = now;
    if (!w.m_database.isOpen()) return;
    BytesIO data; data.write(&now, int(sizeof(now)));
    w.m_database.writeLater(proofKey(x, y), data); // 2.2.17 (freezes): the memory above is the answer
}
// A camp: its chief's spawn stands in the loaded zone (WildCamps standing()).
Proof campProof(World &w, const wildcamps::Site &s)
{
    const int at = wildcamps::standing(w, s);
    if (at >= 0) {
        const Region::Record *r = w.getRecord(s.x / BlocksPerSceneryRecord, s.y / BlocksPerSceneryRecord);
        prove(w, s.x, s.y, at == 1, r ? int(r->height) : 0);
    }
    return proofOf(w, s.x, s.y);
}
// An island cluster can only stand in a sky cell (WollayHeights buildSky's own pure tests); whether
// its stair found ground is known once the zone is built (Zone::m_skyFloor).
bool skyCandidate(World &w, int zx, int zy)
{
    if (zx < 0 || zy < 0 || !heights::skyZone(w.m_generationSeed, zx, zy)) return false;
    const Region::Cell *cell = w.getCell(zx, zy);
    if (!cell || cell->kind != Region::Cell::StructureNone) return false;
    const unsigned shelf = caverns::hash(unsigned(w.m_generationSeed), zx, zy);
    return shelf % 4u == 0u && (shelf >> 12) % 24u == 0u;
}
constexpr int SkyU = 128, SkyV = 84; // the middle of the five islands (WollayHeights.h islands[])
Proof skyProof(World &w, int zx, int zy)
{
    const int x = zx * BlocksPerZone + SkyU, y = zy * BlocksPerZone + SkyV;
    if (const Zone *z = w.zone(zx, zy)) prove(w, x, y, z->m_skyFloor > 0, z->m_skyFloor > 0 ? z->m_skyFloor + 22 : 0);
    return proofOf(w, x, y);
}

// ---- the places a town's people may know of ----
long long townKey(const World &w, const Region::Record &town)
{
    return placeKey(int(town.center[0]), int(town.center[1])) ^ (static_cast<long long>(unsigned(w.m_generationSeed)) << 20);
}
long long distance2(int ax, int ay, int bx, int by) { const long long dx = ax - bx, dy = ay - by; return dx * dx + dy * dy; }
bool within(int ax, int ay, int bx, int by, int lo, int hi)
{
    const long long d = distance2(ax, ay, bx, by);
    return d >= (long long)lo * lo && d <= (long long)hi * hi;
}
// The places around one town (records within two squares). Complete once every record around it is
// loaded; until then (2.2.16) the loaded ones already count, and the list is gathered again later.
// 2.2.15 waited for all 25: a town near the edge of the loaded regions (the far records are only
// generated when a traveler comes near them) had no lead at all while the traveler stood in it.
bool gather(World &w, const Region::Record &town, TownCands &out)
{
    const int tx = int(town.center[0]), ty = int(town.center[1]);
    const int rx = tx / BlocksPerSceneryRecord, ry = ty / BlocksPerSceneryRecord;
    std::vector<Cand> c;
    bool all = true;
    const bool falls = wollay::falls::active(w);
    for (int dy = -2; dy <= 2; ++dy)
        for (int dx = -2; dx <= 2; ++dx) {
            const Region::Record *loaded = w.getRecord(rx + dx, ry + dy);
            if (!loaded) { all = false; continue; }
            const Region::Record &r = *loaded;
            const int x = int(r.center[0]), y = int(r.center[1]);
            // Alpha's dungeon sites, as the guild's expeditions take them (QuestScenarios.inl).
            if (wollay::hasDungeon(r.kind) && within(x, y, tx, ty, Near, Far)) {
                Cand k; k.lead = {x, y, int(r.height), Dungeon, (r.kind & 255) | ((r.style & 255) << 8)};
                c.push_back(k);
            }
            // A sea port: another town whose sea lies past its gate, with a pier and ships.
            if (r.kind == Region::Record::SceneryCity && (dx || dy) && within(x, y, tx, ty, 300, PortFar)) {
                const freight::Site s = freight::site(w, r);
                if (s.seaPort && (s.port.ux || s.port.uy)) {
                    Cand k; k.lead = {s.port.x, s.port.y, s.port.gateZ, Port, s.tier};
                    c.push_back(k);
                }
            }
            // A great fall (one site per 2048-block cell at most).
            // 2.2.17: a cell is evaluated only with its eight neighbours' records loaded, as zone
            // generation evaluates it (the site cache is shared with the generator now).
            if (falls && !wollay::falls::readable(w, rx + dx, ry + dy)) all = false;
            else if (falls) {
                const auto s = wollay::falls::siteOf(w, rx + dx, ry + dy);
                if (s.valid && within(s.x, s.y, tx, ty, Near, Far)) {
                    Cand k; k.lead = {s.x, s.y, s.top, Falls, s.cave ? 1 : 0};
                    c.push_back(k);
                }
            }
            // A wild camp planned in this land (it proves itself once its zone has been built).
            wildcamps::Site camp;
            if (wildcamps::plan(w, rx + dx, ry + dy, camp) && within(camp.x, camp.y, tx, ty, Near, Far)) {
                Cand k; k.lead = {camp.x, camp.y, 0, Camp, camp.faction}; k.proof = 1; k.camp = camp;
                c.push_back(k);
            }
            // The floating islands over a meadow (one cluster in a few thousand zones).
            for (int zy = 0; zy < ZonesPerSceneryRecord; ++zy)
                for (int zx = 0; zx < ZonesPerSceneryRecord; ++zx) {
                    const int ax = (rx + dx) * ZonesPerSceneryRecord + zx, ay = (ry + dy) * ZonesPerSceneryRecord + zy;
                    if (!skyCandidate(w, ax, ay)) continue;
                    const int x2 = ax * BlocksPerZone + SkyU, y2 = ay * BlocksPerZone + SkyV;
                    if (!within(x2, y2, tx, ty, Near, Far)) continue;
                    Cand k; k.lead = {x2, y2, 0, Sky, 0}; k.proof = 2; k.zx = ax; k.zy = ay;
                    c.push_back(k);
                }
        }
    out.c.swap(c);
    out.complete = all;
    return all || !out.c.empty();
}
std::shared_ptr<const TownCands> gathered(World &w, const Region::Record &town, const TownCands *before)
{
    auto made = std::make_shared<TownCands>();
    made->tried = before ? before->tried + 1 : 1;
    if (made->tried > 1000000) made->tried = 1;
    made->at = w.getClock();
    gather(w, town, *made);
    return made;
}
void store(World &w, long long key, std::shared_ptr<const TownCands> list)
{
    auto &book = w.m_rumors->surveys;
    std::lock_guard<std::mutex> hold(book.lock);
    if (book.lists.size() > 256) book.lists.clear();
    book.lists[key] = std::move(list);
    (void)w;
}
// The town's list as far as it is known (null: nothing yet). A missing list, or a partial one older than
// 10 s, is asked of the generation thread; mayGather lets this call survey inline when no generation
// thread serves (at most one town a step, as before 2.2.17).
std::shared_ptr<const TownCands> townOf(World &w, const Region::Record &town, bool mayGather)
{
    const long long key = townKey(w, town);
    auto &book = w.m_rumors->surveys;
    std::shared_ptr<const TownCands> have;
    {
        std::lock_guard<std::mutex> hold(book.lock);
        auto it = book.lists.find(key);
        if (it != book.lists.end()) have = it->second;
    }
    const bool stale = !have || (!have->complete && unsigned(w.getClock() - have->at) > 10000u);
    if (stale) {
        // 2.2.17 (FREEZES F; the player: "the game freezes almost every time I talk to an npc"): the list is
        // only ever asked of the generation thread (rumors::service, every pass of the client's zone thread
        // and of the dedicated server's). The frame never surveys inline any more: 2.2.16 did when no
        // service call had come for 20 s (a world loading, the zone thread busy with a long region), and
        // that survey (25 records' ports, falls, camps and ~1,600 sky cells) ran inside the talk or the
        // once-a-second step. Until the list arrives the person simply has no lead to tell yet.
        (void)mayGather;
        std::lock_guard<std::mutex> hold(book.lock);
        bool queued = false;
        for (const auto &want : book.wanted) queued = queued || want.key == key;
        if (!queued && book.wanted.size() < 16) book.wanted.push_back({key, int(town.center[0]), int(town.center[1])});
    }
    return have && (have->complete || !have->c.empty()) ? have : nullptr;
}
// The town a resident belongs to: the record of its spawn zone.
const Region::Record *homeTown(World &w, const Creature &c)
{
    const auto &slot = c.m_entityData.spawnSlot;
    int bx = slot[0] * BlocksPerZone, by = slot[1] * BlocksPerZone;
    if (slot[2] < 0 || slot[0] < 0) { bx = int(c.m_entityData.position[0]); by = int(c.m_entityData.position[1]); }
    const Region::Record *r = w.getRecord(bx / BlocksPerSceneryRecord, by / BlocksPerSceneryRecord);
    return r && r->kind == Region::Record::SceneryCity ? r : nullptr;
}
// The kinds a person hears about most: the road watch of camps, travelers of falls and islands, inn
// and market folk of ports.
int leaning(int job, int kind)
{
    switch (job) {
    case wollay::census::Scout: return kind == Camp || kind == Dungeon ? 320 : 0;
    case wollay::census::Guard: return kind == Camp ? 360 : 0;
    case wollay::census::Wayfarer: return kind == Falls || kind == Sky || kind == Dungeon ? 260 : 0;
    case wollay::census::Innkeeper: case wollay::census::Merchant: return kind == Port || kind == Dungeon ? 260 : 0;
    default: return 0;
    }
}
// This person's leads: a stable choice among the town's real places, best first. mayGather lets
// this call build the town's list (at most one town a step, so no step does more than one survey).
bool leadsOf(World &w, const Creature &c, std::vector<Lead> &leads, bool mayGather)
{
    leads.clear();
    const int n = carried(w, c);
    if (!n) return false;
    const Region::Record *town = homeTown(w, c);
    if (!town) return false;
    const auto t = townOf(w, *town, mayGather);
    if (!t) return false;
    const wollay::census::Person person = wollay::townPerson(w, c);
    const unsigned key = personKey(w, c.m_id);
    std::vector<std::pair<int, Lead>> ranked;
    for (const auto &k : t->c) {
        Lead lead = k.lead;
        if (k.proof == 1) {
            const Proof p = campProof(w, k.camp);
            if (p.stands != 1) continue;
            lead.z = p.z;
        } else if (k.proof == 2) {
            const Proof p = skyProof(w, k.zx, k.zy);
            if (p.stands != 1) continue;
            lead.z = p.z;
        } else if (lead.kind == Dungeon) {
            // A dungeon cleared and not yet stirred again has nothing to go to just now.
            const Region::Record *r = w.getRecord(lead.x / BlocksPerSceneryRecord, lead.y / BlocksPerSceneryRecord);
            if (r && r->mission.kind == MissionDungeon && r->mission.progress == MissionCompleted) continue;
        }
        const int score = int(mix(key ^ unsigned(lead.x) * 0x9e3779b9u ^ unsigned(lead.y) * 0x85ebca6bu) % 1000u) -
                          leaning(person.job, lead.kind);
        ranked.push_back({score, lead});
    }
    std::sort(ranked.begin(), ranked.end(), [](const std::pair<int, Lead> &a, const std::pair<int, Lead> &b) {
        return a.first != b.first ? a.first < b.first : a.second.x < b.second.x;
    });
    for (size_t i = 0; i < ranked.size() && int(leads.size()) < n; ++i) leads.push_back(ranked[i].second);
    return !leads.empty();
}

// ---- passages ----
void passage(World &w, const Creature &p, int reply, long long npc, const Lead *lead, int move, int layer, long long depth,
             ServerUpdates &out)
{
    ServerUpdates::ScarPassage e{};
    e.player = p.m_id; e.worldSeed = w.getSeed(); e.reply = reply; e.deepest = npc;
    e.move = move; e.layer = layer; e.depth = depth;
    if (lead) {
        e.position = plasma::Vector<3, Fixed>(Fixed(lead->x), Fixed(lead->y), Fixed(lead->z));
        e.layer = lead->kind; e.discoveries = unsigned(lead->detail);
    }
    out.scarPassages.push_back(e);
}
// What the traveler's client keeps for one bearer: the count, the told-today flag and every lead not
// yet told to them. Resent when it changes, and every 20 s while they stay near.
void mark(World &w, Creature &p, const Creature &npc, const Book &book, bool force, bool mayGather, ServerUpdates &out)
{
    std::vector<Lead> leads;
    if (!leadsOf(w, npc, leads, mayGather)) return;
    const bool today = toldOn(book, npc.m_id, w.m_day) >= skill_tree::leadsPerDay(p);
    unsigned h = 0x811c9dc5u ^ (today ? 0x5bd1e995u : 0u);
    std::vector<const Lead *> untold;
    for (const auto &l : leads)
        if (!told(book, l.x, l.y)) { untold.push_back(&l); h = mix(h ^ unsigned(l.x) * 31u ^ unsigned(l.y) * 131u ^ unsigned(l.kind)); }
    h = h ? h : 1u;
    Sent &s = w.m_rumors->sent[p.m_id][npc.m_id];
    s.seen = w.getClock();
    if (!force && s.hash == h && unsigned(w.getClock() - s.at) < 20000u) return;
    s.hash = h; s.at = w.getClock();
    passage(w, p, RumorMark, npc.m_id, nullptr, today ? 1 : 0, int(leads.size()), int(untold.size()), out);
    for (size_t i = 0; i < untold.size(); ++i) passage(w, p, RumorLead, npc.m_id, untold[i], int(i), 0, 0, out);
}
bool closeBy(const Creature &a, const Creature &b, float reach, float rise)
{
    const auto d = plasma::Vector<3, float>(a.m_entityData.position - b.m_entityData.position);
    return d[0] * d[0] + d[1] * d[1] <= reach * reach && std::fabs(d[2]) <= rise;
}
}

#include "StreetPairs.inl"

void breakExchange(World &w,const Creature &speaker,const std::list<Creature *> &players,ServerUpdates &out)
{
    ServerUpdates::ScarPassage cue{};
    cue.reply=street_exchange::End; cue.worldSeed=w.getSeed(); cue.deepest=speaker.m_id;
    for(const Creature *p:players) if(p && closeBy(*p,speaker,40.f,12.f)) {
        cue.player=p->m_id; out.scarPassages.push_back(cue);
    }
}

void step(World &w, const std::list<Creature *> &players, ServerUpdates &out)
{
    if (w.m_client || !world(w)) return;
    neighbours::step(w, players, out);
    bool mayGather = true; // without a generation thread: at most one town survey a second
    auto &sent = w.m_rumors->sent;
    for (Creature *p : players) {
        if (!p || p->m_entityData.hostilityType != HostilityPlayer || p->m_entityData.hp <= 0 ||
            p->m_legacySeal == traveler::Seal{}) continue;
        Book *book = bookOf(w, *p);
        if (!book) continue;
        // Camps and island clusters around the traveler prove themselves while their zones are built.
        const int px = int(p->m_entityData.position[0]), py = int(p->m_entityData.position[1]);
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                wildcamps::Site camp;
                if (wildcamps::plan(w, px / BlocksPerSceneryRecord + dx, py / BlocksPerSceneryRecord + dy, camp) &&
                    w.zone(camp.zoneX, camp.zoneY)) campProof(w, camp);
                const int zx = px / BlocksPerZone + dx, zy = py / BlocksPerZone + dy;
                if (skyCandidate(w, zx, zy) && w.zone(zx, zy)) skyProof(w, zx, zy);
            }
        for (const auto &entry : w.m_creatures) {
            const Creature *c = entry.second;
            if (!c || c == p || c->m_entityData.hostilityType != HostilityFriendlyNpc || !closeBy(*c, *p, ScanRange, 16.f)) continue;
            if (!carried(w, *c)) continue;
            // A town not surveyed yet is asked of the generation thread (2.2.17); without one it is
            // surveyed by this call, one survey a step.
            const Region::Record *town = homeTown(w, *c);
            const bool known = town && townOf(w, *town, false);
            mark(w, *p, *c, *book, false, mayGather, out);
            if (!known) mayGather = false;
        }
        // Forget bearers left behind, so coming back sends them afresh.
        auto &mine = sent[p->m_id];
        for (auto it = mine.begin(); it != mine.end();)
            it = unsigned(w.getClock() - it->second.seen) > 5000u ? mine.erase(it) : std::next(it);
    }
    if (sent.size() > 64) {
        for (auto it = sent.begin(); it != sent.end();) {
            bool here = false;
            for (const Creature *p : players) if (p && p->m_id == it->first) here = true;
            it = here ? std::next(it) : sent.erase(it);
        }
    }
}

void ask(World &w, Creature &p, const Interaction &in, ServerUpdates &out)
{
    if (w.m_client || !world(w) || p.m_entityData.hostilityType != HostilityPlayer || p.m_entityData.hp <= 0 ||
        p.m_legacySeal == traveler::Seal{} || std::memcmp(p.m_legacySeal.data(),in.homeOwner,p.m_legacySeal.size())) return;
    Creature *npc = nullptr;
    for (auto &entry : w.m_creatures) {
        Creature *c = entry.second;
        if (!c || c == &p || !(c->m_entityData.spawnSlot == in.position) || c->m_entityData.hp <= 0 ||
            c->m_entityData.hostilityType != HostilityFriendlyNpc) continue;
        if (!w.interactionLine(p.sightPosition(), c->sightPosition(), 8.f)) continue;
        npc = c; break;
    }
    if (!npc) return;
    Book *book = bookOf(w, p);
    if (!book) return;
    std::vector<Lead> leads;
    if (!leadsOf(w, *npc, leads, true)) return;
    const int x = in.homeRevision, y = int(in.pickupKey);
    const Lead *lead = nullptr;
    for (const auto &l : leads) if (l.x == x && l.y == y) lead = &l;
    // One lead from one person a day; a lead not theirs, or told before, is only answered with the
    // current state.
    if(lead && told(*book,x,y)) {
        for(const auto &row:book->told) if(row.x==x && row.y==y && row.teller==npc->m_id && row.day==w.m_day) {
            passage(w,p,RumorTold,npc->m_id,lead,0,0,0,out);
            break;
        }
    } else if (lead && toldOn(*book, npc->m_id, w.m_day) < skill_tree::leadsPerDay(p)) {
        Told t; t.x = lead->x; t.y = lead->y; t.kind = lead->kind; t.day = w.m_day; t.teller = npc->m_id;
        Book next=*book;
        next.told.push_back(t);
        if(next.told.size()>4000) next.told.erase(next.told.begin());
        if(!save(w,p,next)) { mark(w,p,*npc,*book,true,false,out); return; }
        *book=std::move(next);
        skill_tree::practice(p,skill_tree::PracticeTrade,skill_tree::pace::Rumour);
        passage(w, p, RumorTold, npc->m_id, lead, 0, 0, 0, out);
    }
    mark(w, p, *npc, *book, true, false, out);
}
// 2.2.17: one town's survey per call, on the zone generation thread (GameController.cpp, server main.cpp).
// The records it reads are only removed by that same thread, so it reads them as zone generation does.
void service(World &w)
{
    auto &book = w.m_rumors->surveys;
    wollay::falls::service(w);
    if (w.m_client || !world(w)) return;
    TownBook::Want want{};
    {
        std::lock_guard<std::mutex> hold(book.lock);
        if (book.wanted.empty()) return;
        want = book.wanted.front();
        book.wanted.erase(book.wanted.begin());
    }
    const Region::Record *town = w.getRecord(want.x / BlocksPerSceneryRecord, want.y / BlocksPerSceneryRecord);
    if (!town || town->kind != Region::Record::SceneryCity || townKey(w, *town) != want.key) return;
    std::shared_ptr<const TownCands> before;
    {
        std::lock_guard<std::mutex> hold(book.lock);
        auto it = book.lists.find(want.key);
        if (it != book.lists.end()) before = it->second;
    }
    store(w, want.key, gathered(w, *town, before.get()));
}
} }
