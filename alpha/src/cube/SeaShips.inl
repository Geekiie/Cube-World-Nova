// 2.2.12 sailing ships, host side and the pose step every copy runs. Included by WorldUpdate.cpp.
// See include/cube/SeaShips.h for the design and C:\nova-wave\notes2212\oceans-ships.md.
//
// The fleet: every bought ship has a row in the world database (owner seal, hull, place, heading,
// home port) and an index of the rows. The host keeps the rows in memory, gives a ship an Alpha
// airship entry while a traveler is within 512 blocks (the hull snapshot then reaches everyone
// near it) and writes a row back when the ship has moved and come to rest, every few seconds
// while it sails, and when its helm is let go.
//
// Steering: the owner at the wheel sends the sails (W/S: backing, furled, reefed, half, full) and
// the rudder (A/D held) as InteractionHelm. The host eases the speed to the sails (about eight
// seconds to full way, five to stop) and the turn rate to the rudder (it bites harder with way
// on), and moves the ship only where its whole outline stays on water at least two deep with
// nothing above the water: a beach, rocks, a pier or a bridge stops it with a knock.
#include "cube/SeaShips.h"
#include "cube/SeaCountry.h"
#include "cube/TravelerIdentity.h"
#include "cube/RegionalFreight.h"
#include <cstring>
#include <chrono>
#include <map>
#include <string>
#include <vector>

namespace cube { namespace sea_ships {
namespace {
struct Row {
    int version = 1, kind = 0;
    unsigned char owner[16]{};
    double x = 0, y = 0;
    float rotation = 0;
    int portX = 0, portY = 0;
    long long id = 0;
};
struct Live {
    Row row;
    long long helmsman = 0;
    int throttle = Furled, rudder = 0;
    float speed = 0, turn = 0;
    int sinceSave = 0, sinceWake = 0, sinceKnock = 100000;
    bool retrySave = false;
    double savedX = 0, savedY = 0;
    float savedRotation = 0;
};
struct Ticket { int version = 1, accepted = 0; long long ship = 0; };
struct Fleet {
    const World *world = nullptr;
    std::string name;
    int seed = -1;
    bool loaded = false;
    std::chrono::steady_clock::time_point retryAt{};
    long long next = 1;
    std::map<long long, Live> ships;
};
Fleet &fleet() { static Fleet f; return f; }

const char *IndexKey = "nova/sea-ships/v1/index";
const char *NextKey = "nova/sea-ships/v1/next";
std::string rowKey(long long id) { return "nova/sea-ships/v1/ship/" + std::to_string(id); }

bool living(const World &w) { return w.m_livingGeography && w.m_marketTerritories >= 7 && w.shownWorld(); }

bool storeRow(World &w, const Row &row) {
    return w.m_database.write(rowKey(row.id), reinterpret_cast<const char *>(&row), sizeof(row));
}
void saved(Live &ship) {
    ship.savedX = ship.row.x; ship.savedY = ship.row.y; ship.savedRotation = ship.row.rotation;
    ship.sinceSave = 0; ship.retrySave = false;
}
bool launch(World &w, Fleet &f, const Row &row, const std::string &key, const Ticket &ticket) {
    BytesIO index;
    const int count = int(f.ships.size()) + 1;
    index.write(&count, sizeof(count));
    for (const auto &entry : f.ships) index.write(&entry.first, sizeof(entry.first));
    index.write(&row.id, sizeof(row.id));
    const long long next = f.next + 1;
    if (!w.m_database.writeAtomically([&]() {
        return storeRow(w, row) && w.m_database.write(IndexKey, index) &&
            w.m_database.write(NextKey, reinterpret_cast<const char *>(&next), sizeof(next)) &&
            w.m_database.write(key, reinterpret_cast<const char *>(&ticket), sizeof(ticket));
    })) return false;
    auto &ship = f.ships[row.id];
    ship.row = row; saved(ship); f.next = next;
    return true;
}
bool readRegister(World &w, Fleet &reading) {
    BytesIO next, index;
    bool found = false;
    if (!w.m_database.readOptional(NextKey, next, found)) return false;
    if (found) {
        if (next.size() != sizeof(reading.next)) return false;
        next.read(&reading.next, sizeof(reading.next));
        if (reading.next < 1 || reading.next > 0x100000000ll) return false;
    }
    if (!w.m_database.readOptional(IndexKey, index, found)) return false;
    if (!found) return reading.next == 1;
    int count = 0;
    if (index.size() < sizeof(count)) return false;
    index.read(&count, sizeof(count));
    if (count < 0 || count > 4096 || index.size() != sizeof(count) + sizeof(long long)*count) return false;
    for (int i = 0; i < count; ++i) {
        long long id = 0;
        index.read(&id, sizeof(id));
        BytesIO bytes;
        if (!owned(id) || reading.ships.count(id) || !w.m_database.read(rowKey(id), bytes) || bytes.size() != sizeof(Row)) return false;
        Live ship;
        bytes.read(&ship.row, sizeof(Row));
        if (ship.row.version != 1 || ship.row.id != id || ship.row.kind < 0 || ship.row.kind > 2 ||
            !std::isfinite(ship.row.x) || !std::isfinite(ship.row.y) || !std::isfinite(ship.row.rotation)) return false;
        saved(ship);
        reading.ships.emplace(id, ship);
        reading.next = (std::max)(reading.next, (id & 0xffffffffll) + 1);
    }
    return true;
}
Fleet &load(World &w) {
    auto &f = fleet();
    if (f.world != &w || f.name != w.m_name || f.seed != w.getSeed()) {
        f = Fleet{}; f.world = &w; f.name = w.m_name; f.seed = w.getSeed();
    }
    const auto now = std::chrono::steady_clock::now();
    if (f.loaded || now < f.retryAt) return f;
    Fleet reading;
    if (readRegister(w, reading)) {
        f.ships.swap(reading.ships); f.next = reading.next; f.loaded = true;
    } else f.retryAt = now + std::chrono::seconds(2);
    return f;
}

// The hull's half width at length index x (as ship_models.py draws it at deck height).
float halfBeam(const Spec &s, float x) {
    const float t = x / float(s.hullLength - 1);
    float f = 1.f;
    if (t < .12f) f = .80f + .2f * (t / .12f);
    else if (t > .62f) f = (std::max)(0.f, 1.f - std::pow((t - .62f) / .38f, 1.6f));
    return float(s.beam) * f;
}
bool navigable(World &w, int x, int y) {
    // Ground the host has not built yet reads solid (World::getBlock): the ship waits for it, as a
    // walker does at the edge of the streamed world.
    if (w.getBlock(x, y, 0, nullptr).blockType() != BlockWater) return false;
    if (w.getBlock(x, y, -1, nullptr).blockType() != BlockWater) return false;
    for (int z = 1; z <= 4; ++z) if (w.getBlock(x, y, z, nullptr).isSolid()) return false;
    return true;
}
// Is the whole outline of a hull of this kind, centred there with that heading, on open water?
template<class V> bool clear(World &w, int kind, const V &centre, float rotation) {
    const auto &s = spec(kind);
    const float cy = float(s.W / 2) + .5f;
    for (float x = .5f; x < float(s.hullLength); x += 3.f) {
        const float b = halfBeam(s, x);
        for (float side : {-1.f, 1.f}) {
            double wx, wy, wz;
            toWorld(rotation, centre, kind, x, cy + side * (b + .5f), 0.f, wx, wy, wz);
            if (!navigable(w, int(std::floor(wx)), int(std::floor(wy)))) return false;
        }
    }
    double wx, wy, wz;
    toWorld(rotation, centre, kind, float(s.L) - .5f, cy, 0.f, wx, wy, wz); // the bowsprit's tip
    if (!navigable(w, int(std::floor(wx)), int(std::floor(wy)))) return false;
    toWorld(rotation, centre, kind, float(s.hullLength) * .5f, cy, 0.f, wx, wy, wz);
    return navigable(w, int(std::floor(wx)), int(std::floor(wy)));
}
template<class V> void standPoint(const Zone::Airship &a, V &out) {
    const int kind = kindOf(a.unused08);
    const auto &s = spec(kind);
    double x, y, z;
    toWorld(a.currentRotation, a.currentPosition, kind, s.standX, float(s.W / 2) + .5f, s.standZ, x, y, z);
    out = V(Fixed(x), Fixed(y), Fixed(z));
}
bool atWheel(const Zone::Airship &a, const Creature &c) {
    plasma::Vector<3, Fixed> stand;
    standPoint(a, stand);
    const auto d = plasma::Vector<3, float>(c.m_entityData.position - stand);
    const float feet = d[2] - c.m_entityData.appearance.size[2] * .5f;
    return d[0] * d[0] + d[1] * d[1] < 3.2f * 3.2f && std::fabs(feet) < 2.5f;
}
void dress(Zone::Airship &a, const Live &ship) {
    a.unused08 = static_cast<unsigned char>(Sloop + ship.row.kind);
    Fixed stamp; stamp.raw = (long long)traveler::stamp(ship.row.owner);
    a.home = plasma::Vector<3, Fixed>(stamp, Fixed(ship.row.portX), Fixed(ship.row.portY));
    Fixed helm; helm.raw = ship.helmsman;
    a.destination = plasma::Vector<3, Fixed>(Fixed(ship.throttle), Fixed(ship.rudder), helm);
    a.state = std::fabs(ship.speed) > .05f || std::fabs(ship.turn) > .2f ? Sailing : Moored;
}
Zone::Airship *raise(World &w, Live &ship) {
    auto *a = new Zone::Airship;
    a->id = ship.row.id;
    a->position = a->currentPosition = plasma::Vector<3, Fixed>(Fixed(ship.row.x), Fixed(ship.row.y), Fixed(floatHeight(ship.row.kind)));
    a->rotation = a->currentRotation = ship.row.rotation;
    a->velocity = {0, 0, 0};
    a->heading = 0;
    dress(*a, ship);
    w.m_airships[a->id] = a;
    return a;
}
// A free berth along a port's pier for a ship of this kind: alongside the dredged (left) side of
// the deck with a gap of two, sliding out along the pier until the whole hull is on open water and
// clear of the other ships. The bow points out to sea.
bool berth(World &w, const freight::Landing &p, int kind, long long except, double &x, double &y, float &rotation) {
    if ((!p.ux && !p.uy) || p.water != 0) return false;
    const auto &s = spec(kind);
    rotation = float(std::atan2(double(p.uy), double(p.ux)) * 57.29577951308232);
    for (int sideSign : {1, -1}) {
        const double v = sideSign * (4.0 + 2.0 + double(s.beam) + 1.0);
        for (int u = p.span / 2; u <= p.span + 110; u += 3) {
            const double cx = p.x + .5 + p.ux * u - p.uy * v, cy = p.y + .5 + p.uy * u + p.ux * v;
            bool apart = true;
            for (const auto &other : fleet().ships) {
                if (other.first == except) continue;
                const auto &o = spec(other.second.row.kind);
                const double dx = other.second.row.x - cx, dy = other.second.row.y - cy;
                const double reach = (o.L + s.L) * .5 + 2.0;
                if (dx * dx + dy * dy < reach * reach) { apart = false; break; }
            }
            for (const auto &other : w.m_airships) {
                if (!apart) break;
                if (!other.second || other.first == except || !hull(other.second->unused08) || fleet().ships.count(other.first)) continue;
                const auto &o = spec(kindOf(other.second->unused08));
                const double dx = coord(other.second->position[0]) - cx, dy = coord(other.second->position[1]) - cy;
                const double reach = (o.L + s.L) * .5 + 2.0;
                if (dx * dx + dy * dy < reach * reach) apart = false;
            }
            if (!apart) continue;
            const plasma::Vector<3, Fixed> centre(Fixed(cx), Fixed(cy), Fixed(floatHeight(kind)));
            if (!clear(w, kind, centre, rotation)) continue;
            x = cx; y = cy;
            return true;
        }
    }
    return false;
}
bool sealOf(const Creature &c, unsigned char out[16]) {
    if (c.m_legacySeal == traveler::Seal{}) return false;
    std::memcpy(out, c.m_legacySeal.data(), 16);
    return true;
}
void sound(ServerUpdates &out, const plasma::Vector<3, Fixed> &at, int id, float pitch, float volume) {
    ServerUpdates::SoundPacket s;
    s.position = plasma::Vector<3, float>(at);
    s.sound = id; s.pitch = pitch; s.volume = volume;
    out.sounds.push_back(s);
}
void reply(World &w, const Creature &to, int what, long long anchor, long long depth, int move, int layer, unsigned discoveries,
           ServerUpdates &out) {
    ServerUpdates::ScarPassage e{};
    e.player = to.m_id; e.worldSeed = w.getSeed(); e.reply = what;
    e.anchor = anchor; e.depth = depth; e.move = move; e.layer = layer; e.discoveries = discoveries;
    out.scarPassages.push_back(e);
}
Creature *wrightAt(World &w, Creature &buyer, const plasma::Vector<3, int> &slot) {
    for (auto &entry : w.m_creatures) {
        Creature *npc = entry.second;
        if (npc && npc->m_entityData.hp > 0 && npc->m_entityData.spawnSlot == slot && wright(npc->m_entityData.questZone[2]) &&
            w.interactionLine(buyer.sightPosition(), npc->sightPosition(), 8.f))
            return npc;
    }
    return nullptr;
}
freight::Landing portOf(World &w, const Creature &wrightNpc) {
    const int x = wrightNpc.m_entityData.questZone[0], y = wrightNpc.m_entityData.questZone[1];
    Region::Record *record = w.getRecord(x / BlocksPerSceneryRecord, y / BlocksPerSceneryRecord);
    if (!record || record->kind != Region::Record::SceneryCity) return {};
    return freight::site(w, *record).port;
}
} // namespace

void drift(World &w, void *airship, float seconds) {
    auto &a = *static_cast<Zone::Airship *>(airship);
    a.rotation += a.heading * seconds;
    if (a.rotation > 360.f) a.rotation -= 360.f;
    if (a.rotation < -360.f) a.rotation += 360.f;
    a.position[2] = Fixed(floatHeight(kindOf(a.unused08)));
    (void)w;
}

void tick(World &w, int milliseconds, ServerUpdates &out) {
    if (w.m_client || !living(w)) return;
    auto &f = load(w);
    if (!f.loaded) return;
    if (f.ships.empty()) return;
    const float seconds = float(milliseconds) * .001f;
    std::vector<Creature *> players;
    for (auto &entry : w.m_creatures)
        if (entry.second && entry.second->m_entityData.hostilityType == HostilityPlayer) players.push_back(entry.second);
    for (auto &entry : f.ships) {
        Live &ship = entry.second;
        const auto &s = spec(ship.row.kind);
        auto found = w.m_airships.find(entry.first);
        Zone::Airship *a = found != w.m_airships.end() ? found->second : nullptr;
        if (!a) {
            bool close = false;
            for (auto *p : players) {
                const double dx = coord(p->m_entityData.position[0]) - ship.row.x, dy = coord(p->m_entityData.position[1]) - ship.row.y;
                if (dx * dx + dy * dy < 500.0 * 500.0) { close = true; break; }
            }
            ship.helmsman = 0; ship.speed = 0; ship.turn = 0; ship.throttle = Furled; ship.rudder = 0;
            if (!close) continue;
            a = raise(w, ship);
        }
        // The helm holds while its owner stands at the wheel.
        if (ship.helmsman) {
            Creature *c = w.creatureByID(ship.helmsman);
            if (!c || c->m_entityData.hp <= 0 || !atWheel(*a, *c)) { ship.helmsman = 0; ship.throttle = Furled; ship.rudder = 0; }
        }
        // Way and turn ease to the sails and the rudder.
        const float target = sailShare(ship.throttle) * s.speed;
        const float gain = target - ship.speed;
        ship.speed += std::clamp(gain, -seconds * s.speed / 5.f, seconds * s.speed / 8.f);
        const float bite = .3f + .7f * (std::min)(1.f, std::fabs(ship.speed) / s.speed);
        const float wanted = float(ship.rudder) * s.turn * bite * (ship.speed < -.1f ? -1.f : 1.f);
        ship.turn += (wanted - ship.turn) * (std::min)(1.f, seconds * 1.8f);
        if (std::fabs(ship.turn) < .02f && !ship.rudder) ship.turn = 0;
        if (std::fabs(ship.speed) < .02f && target == 0.f) ship.speed = 0;
        const float nextRotation = a->rotation + ship.turn * seconds;
        const float rad = nextRotation * 0.01745329252f;
        plasma::Vector<3, float> velocity(std::cos(rad) * ship.speed, std::sin(rad) * ship.speed, 0.f);
        ship.sinceKnock = (std::min)(10000, ship.sinceKnock + milliseconds);
        if (ship.speed != 0.f || ship.turn != 0.f) {
            const plasma::Vector<3, Fixed> next = a->position + plasma::Vector<3, Fixed>(velocity * seconds);
            if (!clear(w, ship.row.kind, next, nextRotation)) {
                const bool turnOnly = ship.turn != 0.f && clear(w, ship.row.kind, a->position, nextRotation);
                if (std::fabs(ship.speed) > 1.f && ship.sinceKnock > 1500) {
                    double bx, by, bz;
                    toWorld(a->rotation, a->position, ship.row.kind, ship.speed > 0 ? float(s.hullLength) : 0.f,
                            float(s.W / 2), float(s.draft), bx, by, bz);
                    sound(out, plasma::Vector<3, Fixed>(Fixed(bx), Fixed(by), Fixed(bz)), SoundStep2, .45f, .9f);
                    ship.sinceKnock = 0;
                }
                velocity = {0, 0, 0};
                ship.speed = 0;
                if (!turnOnly) ship.turn = 0;
            }
        }
        a->velocity = velocity;
        a->heading = ship.turn;
        dress(*a, ship);
        // The wake, while she makes way and a traveler is near.
        ship.sinceWake = (std::min)(10000, ship.sinceWake + milliseconds);
        if (std::fabs(ship.speed) > 2.f && ship.sinceWake > 380) {
            ship.sinceWake = 0;
            for (auto *p : players) {
                if (plasma::Vector<3, float>(p->m_entityData.position - a->position).squaredLength() > 160.f * 160.f) continue;
                for (float side : {-1.f, 1.f}) {
                    double wx, wy, wz;
                    toWorld(a->rotation, a->position, ship.row.kind, float(s.hullLength) * .8f, float(s.W / 2) + .5f + side * (float(s.beam) + .8f),
                            float(s.draft) + .3f, wx, wy, wz);
                    ServerUpdates::ParticlePacket wash;
                    wash.position = plasma::Vector<3, Fixed>(Fixed(wx), Fixed(wy), Fixed(wz));
                    wash.color = {.86f, .93f, .96f, .7f};
                    const float c = std::cos(rad), n = std::sin(rad);
                    wash.acceleration = {-c * 1.2f - n * side * .8f, -n * 1.2f + c * side * .8f, .4f};
                    wash.size = .22f; wash.spread = .5f; wash.count = 3; wash.type = ParticleLitCube;
                    out.particles.push_back(wash);
                }
                break;
            }
        }
        // Keep the row with the ship; write it when she rests or every five seconds under way.
        ship.row.x = coord(a->position[0]); ship.row.y = coord(a->position[1]); ship.row.rotation = a->rotation;
        ship.sinceSave = (std::min)(10000, ship.sinceSave + milliseconds);
        const double moved = (ship.row.x - ship.savedX) * (ship.row.x - ship.savedX) + (ship.row.y - ship.savedY) * (ship.row.y - ship.savedY);
        const bool changed = moved > 4.0 || std::fabs(ship.row.rotation - ship.savedRotation) > 3.f;
        if (changed && (ship.sinceSave > 5000 || (!ship.retrySave && ship.speed == 0.f && ship.turn == 0.f))) {
            if (storeRow(w, ship.row)) saved(ship);
            else { ship.sinceSave = 0; ship.retrySave = true; }
        }
    }
}

void helm(World &w, Creature &c, const Interaction &use, ServerUpdates &out) {
    if (w.m_client || !living(w) || c.m_entityData.hostilityType != HostilityPlayer) return;
    auto &f = load(w);
    if (!f.loaded) return;
    const long long id = OwnedMark | (long long)use.pickupKey;
    auto it = f.ships.find(id);
    if (it == f.ships.end()) return;
    Live &ship = it->second;
    unsigned char seal[16];
    if (!sealOf(c, seal) || std::memcmp(seal, ship.row.owner, 16) != 0) return;
    auto found = w.m_airships.find(id);
    if (found == w.m_airships.end() || !found->second) return;
    Zone::Airship &a = *found->second;
    const int action = use.homeRevision & 15, throttle = (use.homeRevision >> 4) & 7, rudder = ((use.homeRevision >> 8) & 3) - 1;
    if (action == HelmLeave) {
        if (ship.helmsman == c.m_id) { ship.helmsman = 0; ship.throttle = Furled; ship.rudder = 0; }
    } else if (!atWheel(a, c)) {
        return;
    } else if (action == HelmTake) {
        Creature *holder = ship.helmsman ? w.creatureByID(ship.helmsman) : nullptr;
        if (!holder || holder == &c || !atWheel(a, *holder)) {
            if (ship.helmsman != c.m_id) sound(out, c.m_entityData.position, SoundCraft, .62f, .35f);
            ship.helmsman = c.m_id;
        }
    } else if (action == HelmSet && ship.helmsman == c.m_id) {
        const int sails = std::clamp(throttle, int(Astern), int(FullSail));
        if (sails != ship.throttle) sound(out, a.position + plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(6)), SoundCraft, sails > ship.throttle ? .52f : .44f, .45f);
        ship.throttle = sails;
        ship.rudder = std::clamp(rudder, -1, 1);
    }
    dress(a, ship);
}

void yard(World &w, Creature &c, const Interaction &use, ServerUpdates &out) {
    if (w.m_client || !living(w) || c.m_entityData.hostilityType != HostilityPlayer) return;
    auto &f = load(w);
    if (!f.loaded) return;
    unsigned char seal[16];
    if (!sealOf(c, seal) || std::memcmp(use.homeOwner, seal, 16) != 0) return;
    const int action = int(use.pickupKey & 15), kind = int((use.pickupKey >> 4) & 3);
    Creature *npc = wrightAt(w, c, use.position);
    if (action == YardBuy) {
        const auto sealHex = traveler::hex(seal);
        const std::string ticketKey = "nova/sea-ships/v1/slip/" + sealHex + "/" + std::to_string(use.item.modifier) + "/" +
                                      std::to_string(use.homeRevision);
        Ticket ticket;
        BytesIO held;
        bool present = false;
        if (!w.m_database.readOptional(ticketKey, held, present)) return;
        if (present) {
            if (held.size() != sizeof(ticket)) return;
            held.read(&ticket, sizeof(ticket));
            if (ticket.version != 1 || ticket.accepted < 0 || ticket.accepted > 2 ||
                (ticket.accepted == 1 && !owned(ticket.ship))) return;
        }
        else {
            ticket = Ticket{};
            int fleetOfOwner = 0;
            for (const auto &entry : f.ships) if (!std::memcmp(entry.second.row.owner, seal, 16)) ++fleetOfOwner;
            double x = 0, y = 0;
            float rotation = 0;
            if (npc && kind >= 0 && kind <= 2 && spec(kind).tier <= wrightTier(npc->m_entityData.questZone[2]) && fleetOfOwner < 3 && f.ships.size() < 4096 && f.next <= 0xffffffffll) {
                const auto port = portOf(w, *npc);
                if (berth(w, port, kind, 0, x, y, rotation)) {
                    Live ship;
                    ship.row.kind = kind;
                    std::memcpy(ship.row.owner, seal, 16);
                    ship.row.x = x; ship.row.y = y; ship.row.rotation = rotation;
                    ship.row.portX = npc->m_entityData.questZone[0]; ship.row.portY = npc->m_entityData.questZone[1];
                    ship.row.id = OwnedMark | f.next;
                    ticket.accepted = 1;
                    ticket.ship = ship.row.id;
                    if (!launch(w, f, ship.row, ticketKey, ticket)) return;
                    sound(out, c.m_entityData.position, SoundCraft, .8f, .6f);
                } else ticket.accepted = 0;
            } else ticket.accepted = fleetOfOwner >= 3 ? 2 : 0;
            if (ticket.accepted != 1)
                if (!w.m_database.write(ticketKey, reinterpret_cast<const char *>(&ticket), sizeof(ticket))) return;
        }
        reply(w, c, Receipt, ticket.ship, use.homeRevision, ticket.accepted, kind, unsigned(use.item.modifier), out);
        return;
    }
    if (action == YardFetch && npc) {
        const auto port = portOf(w, *npc);
        int moved = 0, aboard = 0, here = 0, waiting = 0;
        long long firstMoved = 0, firstOccupied = 0;
        for (auto &entry : f.ships) {
            Live &ship = entry.second;
            if (std::memcmp(ship.row.owner, seal, 16)) continue;
            auto found = w.m_airships.find(entry.first);
            Zone::Airship *a = found != w.m_airships.end() ? found->second : nullptr;
            if (ship.helmsman || (a && !a->riders.empty())) { ++aboard; if (!firstOccupied) firstOccupied = entry.first; continue; }
            double x, y;
            float rotation;
            // Already at this pier: leave her be.
            const double dx = ship.row.x - port.x, dy = ship.row.y - port.y;
            if (dx * dx + dy * dy < 150.0 * 150.0) { ++here; continue; }
            if (!berth(w, port, ship.row.kind, entry.first, x, y, rotation)) { ++waiting; continue; }
            Row destination = ship.row;
            destination.x = x; destination.y = y; destination.rotation = rotation;
            destination.portX = npc->m_entityData.questZone[0]; destination.portY = npc->m_entityData.questZone[1];
            if (!storeRow(w, destination)) { ++waiting; continue; }
            ship.row = destination; saved(ship);
            if (!firstMoved) firstMoved = entry.first;
            ship.speed = ship.turn = 0;
            if (a) {
                a->position = a->currentPosition = plasma::Vector<3, Fixed>(Fixed(x), Fixed(y), Fixed(floatHeight(ship.row.kind)));
                a->rotation = a->currentRotation = rotation;
                a->velocity = {0, 0, 0}; a->heading = 0;
                dress(*a, ship);
            }
            ++moved;
        }
        reply(w, c, YardWords, firstMoved, firstOccupied, moved, aboard, unsigned(here | (waiting << 8)), out);
    }
}

void moorShown(World &w, Zone &z, int kind, int x, int y, float rotation) {
    // A ship for show at a port, built with the town (no owner: nobody takes her wheel). Her
    // outline must lie over the open sea of the bare terrain (a pure test, the same in every zone).
    const auto &s = spec(kind);
    const plasma::Vector<3, Fixed> centre(Fixed(x) + .5f, Fixed(y) + .5f, Fixed(floatHeight(kind)));
    if (int(x) / 256 != z.m_position[0] || int(y) / 256 != z.m_position[1]) return;
    const float cy = float(s.W / 2) + .5f;
    for (float lx = .5f; lx < float(s.L); lx += 4.f)
        for (float side : {-1.f, 0.f, 1.f}) {
            double wx, wy, wz;
            toWorld(rotation, centre, kind, lx, cy + side * (halfBeam(s, (std::min)(lx, float(s.hullLength - 1))) + .5f), 0.f, wx, wy, wz);
            // The harbour basin (QuayChannel.h) is dredged wherever the bare ground lies under 6.
            if (w.terrainHeight(int(std::floor(wx)), int(std::floor(wy)), nullptr) >= 6.f) return;
        }
    const long long id = ShownMark | (static_cast<long long>(x & 0xffffff) << 24) | static_cast<long long>(y & 0xffffff);
    for (const auto *held : z.m_airships) if (held && held->id == id) return;
    auto *a = new Zone::Airship;
    a->id = id;
    a->unused08 = static_cast<unsigned char>(Sloop + kind);
    a->position = a->currentPosition = centre;
    a->rotation = a->currentRotation = rotation;
    a->velocity = {0, 0, 0};
    a->heading = 0;
    a->home = plasma::Vector<3, Fixed>(Fixed(0), Fixed(x), Fixed(y));
    a->destination = plasma::Vector<3, Fixed>(Fixed(int(Furled)), Fixed(0), Fixed(0));
    a->state = Moored;
    z.m_airships.push_back(a);
}
}}
