// 2.2.12 sailing ships, client side: the wheel, the helm line and the shipwright's yard. Included
// at the end of GameControllerRender.cpp after CookGiveView.inl. See include/cube/SeaShips.h and
// C:\nova-wave\notes2212\oceans-ships.md.
//
// - Standing at the wheel of your own ship, R takes it ("Take the wheel") and R again lets it go.
//   At the wheel the walking keys sail: W sets more sail and S less, one step a press (backing,
//   furled, reefed, half, full); A and D hold the rudder over. The host steers by them.
// - A thin line low on the screen names the ship and her sails while you hold the wheel.
// - R on a port's shipwright opens the yard (NovaDialogMenu.h): the hulls this town builds with
//   their prices, "Bring my ships here", and Leave. A purchase is paid at once and written to the
//   character with a slip (as the Crown shops do); the host answers with a receipt, and a refused
//   order (no clear water at the pier, three ships already) is refunded.
#ifndef CUBE_SERVER
#include "cube/SeaShips.h"
#include "cube/NovaDialogMenu.h"
#include "cube/TravelerIdentity.h"
#include "cube/WollayHome.h"
#include "cube/WollayControls.h"
#include "cube/Database.h"
#include "cube/widgets/InventoryWidget.h"
#include <random>

namespace cube { namespace sea_ships {
namespace {
struct Helm {
    bool active = false;
    long long ship = 0;
    int throttle = Furled, rudder = 0, sentThrottle = -1, sentRudder = 9;
    bool wasW = false, wasS = false;
    unsigned long long since = 0, sentAt = 0, soundedAt = 0;
    std::wstring sounding;
    bool soundedAstern = false;
};
Helm helmState;

struct Slip { int version = 1, serial = 0; unsigned book = 0; int kind = -1, price = 0; plasma::Vector<3, int> slot{-1, -1, -1}; };
struct Yard {
    dialog_menu::Menu ui;
    long long speaker = 0;
    plasma::Vector<3, int> slot{-1, -1, -1};
    int tier = 0, page = 0, picked = 0;
    unsigned long long lineAt = 0;
};
Yard yardState;
unsigned long long resumeAt = 0;
// 2.2.14 (freezes): the purse whose slip is known to hold no order, so resume() stops reading the
// character database on the game thread every 2.5 s (a slow disk or a save in progress stalled it).
std::string idlePurse;
enum { ChoiceShip = 10, ChoiceBuy = 20, ChoiceFetch = 30, ChoiceBack = 40, ChoiceLeave = 50 };

std::string purse(GameController &g) {
    return "nova/sea-ships/v1/purse/" + traveler::hex(g.m_player->m_legacySeal.data()) + "/" +
           std::to_string(g.m_world.getSeed()) + "/" + g.m_world.getName();
}
bool readSlip(GameController &g, Slip &s) {
    BytesIO bytes;
    bool found = false;
    if (!g.m_charactersDatabase.readOptional(purse(g), bytes, found)) return false;
    if (!found) { s = Slip{}; return true; }
    if (bytes.size() != int(sizeof(Slip))) return false;
    bytes.read(&s, sizeof(s));
    if (s.version != 1 || s.serial < 0 || s.kind < -1 || s.kind > 2) return false;
    return s.kind < 0 || (s.serial > 0 && s.book && s.price == spec(s.kind).price);
}
bool commitSlip(GameController &g, const Slip &s) {
    BytesIO slip;
    slip.write(&s, sizeof(s));
    idlePurse.clear();
    return g.persistCharacter(g.m_selectedCharacter, g.m_player, false, purse(g), &slip);
}
unsigned myStamp(GameController &g) {
    if (!g.m_player || g.m_player->m_legacySeal == traveler::Seal{}) return 0;
    return traveler::stamp(g.m_player->m_legacySeal.data());
}
std::wstring coins(int copper) {
    const int gold = copper / 10000, silver = copper / 100 % 100;
    std::wstring s;
    if (gold) s = std::to_wstring(gold) + L" gold";
    if (silver) s += (s.empty() ? L"" : L" ") + std::to_wstring(silver) + L" silver";
    const int loose = copper % 100;
    if (loose || s.empty()) s += (s.empty() ? L"" : L" ") + std::to_wstring(loose) + L" copper";
    return s;
}
// The ship whose wheel the traveler stands at (null for none), and whether it is theirs.
Zone::Airship *wheelHere(GameController &g, bool &mine) {
    mine = false;
    if (!g.m_player) return nullptr;
    const auto &me = g.m_player->m_entityData;
    const unsigned stamp = myStamp(g);
    for (auto &entry : g.m_world.m_airships) {
        Zone::Airship *a = entry.second;
        if (!a || !hull(a->unused08)) continue;
        if (plasma::Vector<3, float>(me.position - a->currentPosition).squaredLength() > 64.f * 64.f) continue;
        const int kind = kindOf(a->unused08);
        const auto &s = spec(kind);
        double x, y, z;
        toWorld(a->currentRotation, a->currentPosition, kind, s.standX, float(s.W / 2) + .5f, s.standZ, x, y, z);
        const double dx = coord(me.position[0]) - x, dy = coord(me.position[1]) - y;
        const double feet = coord(me.position[2]) - double(me.appearance.size[2]) * .5 - z;
        if (dx * dx + dy * dy > 2.4 * 2.4 || std::fabs(feet) > 1.8) continue;
        mine = stamp && a->home[0].raw == (long long)stamp;
        return a;
    }
    return nullptr;
}
Zone::Airship *shipOf(GameController &g, long long id) {
    auto it = g.m_world.m_airships.find(id);
    return it == g.m_world.m_airships.end() ? nullptr : it->second;
}
void sendHelm(GameController &g, long long id, int action, int throttle, int rudder) {
    Interaction act;
    act.type = static_cast<InteractionType>(InteractionHelmType);
    act.pickupKey = unsigned(id & 0xffffffffll);
    act.homeRevision = helmCode(action, throttle, rudder);
    if (wollay::signHomeAction(g, act)) g.m_player->m_interactions.push_back(act);
    helmState.sentThrottle = throttle; helmState.sentRudder = rudder; helmState.sentAt = GetTickCount64();
}
void sendYard(GameController &g, int action, int kind, unsigned book, int serial, const plasma::Vector<3, int> &slot) {
    Interaction ask;
    ask.type = static_cast<InteractionType>(InteractionShipyardType);
    ask.pickupKey = unsigned(action | (kind & 3) << 4);
    ask.item.modifier = book;
    ask.homeRevision = serial;
    ask.position = slot;
    if (wollay::signHomeAction(g, ask)) g.m_player->m_interactions.push_back(ask);
}
void leaveHelm(GameController &g) {
    if (helmState.active && g.m_player) sendHelm(g, helmState.ship, HelmLeave, Furled, 0);
    helmState = Helm{};
}

// ---- the yard menu ------------------------------------------------------------------------------
const wchar_t *about(int kind) {
    switch (kind) {
    case 0: return L"A single-masted sloop with a deckhouse aft. She turns quickly and goes where the water is shallow.";
    case 1: return L"A two-masted brig with a forecastle, a captain's cabin under the quarterdeck, and room for a crew.";
    default: return L"A three-masted galleon with a high stern castle and a great cabin. Slow to turn, fast in open water.";
    }
}
void rebuild(GameController &g) {
    auto &ui = yardState.ui;
    ui.choices.clear();
    auto add = [&](int id, const std::wstring &label, const std::wstring &note, bool primary = false, bool enabled = true) {
        dialog_menu::Choice c;
        c.id = id; c.label = label; c.note = note; c.primary = primary; c.enabled = enabled;
        ui.choices.push_back(c);
    };
    const int money = g.m_player ? g.m_player->m_inventory.m_copperBalance : 0;
    if (yardState.page == 1) {
        const auto &s = spec(yardState.picked);
        add(ChoiceBuy, L"Buy the " + std::wstring(s.name), coins(s.price), true, money >= s.price);
        add(ChoiceBack, L"Back", L"");
        return;
    }
    for (int k = 0; k < 3; ++k) {
        const auto &s = spec(k);
        if (s.tier > yardState.tier) continue;
        add(ChoiceShip + k, s.name, coins(s.price), false, true);
    }
    add(ChoiceFetch, L"Bring my ships to this pier", L"");
    add(ChoiceLeave, L"Close", L"");
}
void say(const std::wstring &line) {
    const auto now = GetTickCount64();
    yardState.ui.body = line;
    yardState.lineAt = now;
}
void buy(GameController &g) {
    const int kind = yardState.picked;
    const auto &s = spec(kind);
    Slip old;
    Interaction proof;
    if (!wollay::signHomeAction(g, proof)) return;
    if (!readSlip(g, old)) { say(L"Give me a moment to check the harbor roll."); return; }
    if (old.kind >= 0) { say(L"I'm still writing up your last one."); return; }
    if (g.m_player->m_inventory.m_copperBalance < s.price) { say(L"That's more coin than you carry."); return; }
    Slip slip;
    const bool freshBook = old.serial == 0x7fffffff;
    slip.serial = freshBook ? 1 : old.serial + 1; slip.book = freshBook ? 0 : old.book;
    if (!slip.book) { std::random_device entropy; do { slip.book = entropy(); } while (!slip.book || (freshBook && slip.book == old.book)); }
    slip.kind = kind; slip.price = s.price; slip.slot = yardState.slot;
    g.m_player->m_inventory.m_copperBalance -= s.price;
    if (!commitSlip(g, slip)) { g.m_player->m_inventory.m_copperBalance += s.price; return; }
    sendYard(g, YardBuy, kind, slip.book, slip.serial, yardState.slot);
    resumeAt = GetTickCount64() + 2500;
    g.m_inventoryWidget->updateRows(); g.m_inventoryWidget->updateScrollButton();
    say(L"Done, then. My lads will warp her in alongside the pier.");
    yardState.page = 0;
}
void choose(GameController &g, int id) {
    if (id >= ChoiceShip && id < ChoiceShip + 3) {
        yardState.picked = id - ChoiceShip; yardState.page = 1; yardState.ui.hovered = 0;
        const bool cannotPay = !g.m_player || g.m_player->m_inventory.m_copperBalance < spec(yardState.picked).price;
        // 2.2.222: say why Buy is greyed when the purse is short.
        say(std::wstring(about(yardState.picked)) + L" " + coins(spec(yardState.picked).price) + L"." +
            (cannotPay ? L" That's more coin than you carry, mind." : L""));
    } else if (id == ChoiceBuy) buy(g);
    else if (id == ChoiceFetch) { sendYard(g, YardFetch, 0, 0, 0, yardState.slot); say(L"Let me send word along the coast."); }
    else if (id == ChoiceBack) { yardState.page = 0; yardState.ui.hovered = 0; say(L"Have a look along the pier."); }
    else if (id == ChoiceLeave) yardState.ui.open = false;
}
} // namespace

bool helmPrompt(GameController &g, bool pressed) {
    if (!g.m_player || !g.m_world.m_livingGeography || g.m_player->m_entityData.hp <= 0) {
        if (helmState.active) helmState = Helm{};
        return false;
    }
    if (helmState.active) {
        Zone::Airship *a = shipOf(g, helmState.ship);
        bool mine = false;
        Zone::Airship *here = wheelHere(g, mine);
        if (!a || here != a) { leaveHelm(g); return false; }
        g.m_crosshair->setText(controls::prompt("interact", L"Let go"));
        if (pressed) leaveHelm(g);
        return true;
    }
    bool mine = false;
    Zone::Airship *a = wheelHere(g, mine);
    if (!a || !mine) return false;
    const Creature *holder = a->destination[2].raw ? g.m_world.creatureByID(a->destination[2].raw) : nullptr;
    if (holder && holder != g.m_player) return false;
    g.m_crosshair->setText(controls::prompt("interact", L"Steer"));
    if (pressed) {
        helmState = Helm{};
        helmState.active = true; helmState.ship = a->id; helmState.since = GetTickCount64();
        helmState.throttle = std::clamp(int(a->destination[0]), int(Astern), int(FullSail));
        sendHelm(g, a->id, HelmTake, helmState.throttle, 0);
    }
    return true;
}

bool steer(GameController &g, int) {
    if (!helmState.active || !g.m_player) return false;
    Zone::Airship *a = shipOf(g, helmState.ship);
    if (!a) { helmState = Helm{}; return false; }
    const auto now = GetTickCount64();
    // The host names the helmsman in the snapshot; without it after a few seconds, let go.
    if (a->destination[2].raw != g.m_player->m_id && now - helmState.since > 3000) { helmState = Helm{}; return false; }
    if (a->destination[2].raw == g.m_player->m_id) helmState.since = now;
    // 2.2.224: the controller's left stick sets the sails and the rudder as W/S and A/D do.
    const bool w = g.m_inputs[InputKeyW] || g.m_moveStick[1] > 20000, s = g.m_inputs[InputKeyS] || g.m_moveStick[1] < -20000;
    if (w && !helmState.wasW) helmState.throttle = (std::min)(int(FullSail), helmState.throttle + 1);
    if (s && !helmState.wasS) helmState.throttle = (std::max)(int(Astern), helmState.throttle - 1);
    helmState.wasW = w; helmState.wasS = s;
    helmState.rudder = (g.m_inputs[InputKeyA] || g.m_moveStick[0] < -16000 ? 1 : 0) - (g.m_inputs[InputKeyD] || g.m_moveStick[0] > 16000 ? 1 : 0);
    if (helmState.throttle != helmState.sentThrottle || helmState.rudder != helmState.sentRudder ||
        now - helmState.sentAt > 2000)
        sendHelm(g, helmState.ship, HelmSet, helmState.throttle, helmState.rudder);
    // The helmsman stands to the wheel; the ship carries them.
    auto &me = g.m_player->m_entityData;
    me.acceleration[0] = me.acceleration[1] = 0.f;
    return true;
}

bool openYard(GameController &g, Creature &speaker) {
    if (!g.m_world.m_livingGeography || !g.m_player || g.m_player->m_entityData.hp <= 0) return false;
    const int tag = speaker.m_entityData.questZone[2];
    if (!wright(tag)) return false;
    yardState = Yard{};
    yardState.speaker = speaker.m_id;
    yardState.slot = speaker.m_entityData.spawnSlot;
    yardState.tier = wrightTier(tag);
    auto &ui = yardState.ui;
    ui.open = true; ui.openedAt = GetTickCount64();
    std::wstring name;
    for (size_t i = 0; i < sizeof(speaker.m_entityData.name) && speaker.m_entityData.name[i]; ++i)
        name += wchar_t((unsigned char)speaker.m_entityData.name[i]);
    ui.title = name.empty() ? L"Shipwright" : name;
    ui.subtitle = L"Shipwright";
    // 2.2.224 (the player: an NPC with a purpose opens its screen): the shipyard opens at once, the glass card under a
    // sea-blue banner, the hulls with their prices; a greeting is said in the shipwright's bubble.
    ui.strip = false; ui.speaker = speaker.m_id; ui.style = 4; ui.banner = true; ui.picture = pixel_art::Chart;
    ui.tint = skin::rgba(.12f, .30f, .48f, .84f);
    g.speakNearby(speaker.m_id, L"Looking for a hull? Have a look along the pier.", true);
    ui.body = yardState.tier >= 3 ? L"Galleons for the long crossings, brigs for the coast, sloops for anyone with an itch to sail."
            : yardState.tier >= 2 ? L"I build brigs and sloops here. For a galleon you'd want a city yard."
            : L"A sloop's what this pier can float. Bigger hulls come from the town yards.";
    return true;
}
bool yardOpen() { return yardState.ui.open; }
bool yardKey(GameController &g, unsigned char key) {
    if (!yardState.ui.open || !g.m_player) return false;
    const int id = dialog_menu::key(yardState.ui, key, controls::binding("interact"));
    if (id == -2) { if (yardState.page) { yardState.page = 0; yardState.ui.hovered = 0; } else yardState.ui.open = false; }
    else if (id >= 0) choose(g, id);
    return true;
}
bool yardClick(GameController &g) {
    if (!yardState.ui.open) return false;
    const int id = dialog_menu::click(g, yardState.ui);
    if (id == -2) yardState.ui.open = false;
    else if (id >= 0) choose(g, id);
    return true;
}

const wchar_t *pilotHeading(float rotation) {
    static const wchar_t *names[] = {L"E", L"SE", L"S", L"SW", L"W", L"NW", L"N", L"NE"};
    const int sector = int(std::floor(std::remainder(rotation, 360.f) / 45.f + .5f));
    return names[(sector + 8) % 8];
}
// The lead is cast off the leading end, with a cast to either side of the keel.
// Only read fields already on the client's chart. The host still decides collisions.
std::wstring pilotSounding(World &w, const Zone::Airship &a, bool astern) {
    const int kind = kindOf(a.unused08);
    const auto &s = spec(kind);
    const float way = std::hypot(a.velocity[0], a.velocity[1]);
    const float reach = 3.f + way * 1.8f;
    const float end = astern ? -reach : float(s.L) + reach;
    const float mid = float(s.W / 2) + .5f;
    int least = 12;
    bool missing = false, obstacle = false;
    for (int offset : {-1, 0, 1}) {
        double px, py, pz;
        toWorld(a.rotation, a.position, kind, end, mid + float(offset * s.beam), 0.f, px, py, pz);
        const int x = int(std::floor(px)), y = int(std::floor(py));
        if (x < 0 || y < 0 || x >= (1<<24) || y >= (1<<24)) { missing = true; continue; }
        auto *zone = w.zone(x / 256, y / 256);
        auto *field = zone ? w.getField(x, y, zone) : nullptr;
        if (!field || !field->m_size) { missing = true; continue; }
        int depth = 0;
        while (depth < 12 && w.getBlock(x, y, -depth, zone).blockType() == BlockWater) ++depth;
        least = (std::min)(least, depth);
        for (int z = 1; z <= 4; ++z) obstacle |= w.getBlock(x, y, z, zone).isSolid();
    }
    const std::wstring side = astern ? L" astern" : L" ahead";
    if (obstacle || least < 2) return L"Obstruction" + side;
    if (least <= 3) return L"Shoal" + side + L" (" + std::to_wstring(least) + L")";
    if (missing) return L"Uncharted" + side;
    if (least == 12) return L"Deep water" + side;
    return std::to_wstring(least) + L" blocks of water" + side;
}

void draw(GameController &g) {
    if (!g.m_player) return;
    if (yardState.ui.open) {
        Creature *s = g.m_world.creatureByID(yardState.speaker);
        if (!s || s->m_entityData.hp <= 0 || g.m_player->m_entityData.hp <= 0 || g.m_mapOpen ||
            plasma::Vector<3, float>(s->m_entityData.position - g.m_player->m_entityData.position).squaredLength() > 8.f * 8.f)
            yardState.ui.open = false;
    }
    if (yardState.ui.open) {
        rebuild(g);
        if (yardState.ui.strip && !yardState.ui.body.empty()) {
            g.speakNearby(yardState.speaker, yardState.ui.body, true);
            yardState.ui.body.clear();
        }
        dialog_menu::draw(g, yardState.ui);
    }
    // The helm line: the ship's name and her sails, low in the middle of the screen.
    if (helmState.active && !g.m_mapOpen) {
        Zone::Airship *a = shipOf(g, helmState.ship);
        if (!a) return;
        auto &st = skin::state();
        const float keepAlpha = st.alpha, keepK = st.k;
        skin::useEngine(g.m_engine);
        const float k = st.k;
        const float angle = a->rotation * .01745329252f;
        const float headway = a->velocity[0]*std::cos(angle) + a->velocity[1]*std::sin(angle);
        const bool astern = headway < -.1f || (std::abs(headway) <= .1f && int(a->destination[0]) == Astern);
        const auto now = GetTickCount64();
        if (helmState.sounding.empty() || now - helmState.soundedAt >= 450 || astern != helmState.soundedAstern) {
            helmState.sounding = pilotSounding(g.m_world, *a, astern);
            helmState.soundedAt = now; helmState.soundedAstern = astern;
        }
        const std::wstring course = std::wstring(pilotHeading(a->rotation)) + L"   " + sailName(int(a->destination[0]));
        const std::wstring wheel = a->destination[1].raw > 0 ? L"   Port" : a->destination[1].raw < 0 ? L"   Starboard" : L"";
        std::wstring line = std::wstring(shipName(a->id)) + L"   " + course + wheel + L"   " + helmState.sounding;
        const float available = float(g.m_windowWidth) - 50.f*k;
        if (skin::textWidth(line,10.f) > available) line = course + L"   " + helmState.sounding;
        if (skin::textWidth(line,10.f) > available) line = std::wstring(pilotHeading(a->rotation)) + L"   " + helmState.sounding;
        const float w = skin::textWidth(line, 10.f) + 40.f * k, h = 24.f * k;
        const skin::Rect r{std::floor(float(g.m_windowWidth) * .5f - w * .5f), float(g.m_windowHeight) - 196.f * k, w, h};
        skin::rounded(r, skin::kr(4), skin::rgba(.05f, .06f, .09f, .62f), skin::rgba(.05f, .06f, .09f, .50f));
        skin::flush(true, true);
        skin::text(line, r.cx(), r.cy() + 4.f * k, 10.f, skin::pal::ink, 1, true, 2.f);
        st.alpha = keepAlpha;
        st.k = keepK;
    }
}

bool receive(GameController &g, int reply, long long anchor, long long depth, int move, int layer, unsigned discoveries) {
    if (reply == YardWords) {
        if (yardState.ui.open) {
            std::wstring news;
            auto tell = [&](const std::wstring &part) { if (!news.empty()) news += L" "; news += part; };
            if (move == 1 && owned(anchor)) tell(L"The " + std::wstring(shipName(anchor)) + L" is alongside.");
            else if (move > 0) tell(std::to_wstring(move) + L" ships came alongside.");
            if (layer == 1 && owned(depth)) tell(L"The " + std::wstring(shipName(depth)) + L" still has people aboard.");
            else if (layer > 0) tell(std::to_wstring(layer) + L" ships still have people aboard.");
            const unsigned here = discoveries & 255, waiting = discoveries >> 8;
            if (here) tell(here == 1 ? L"One was already here." : std::to_wstring(here) + L" were already here.");
            if (waiting) tell(waiting == 1 ? L"One could not be brought to this berth." : std::to_wstring(waiting) + L" could not be berthed.");
            say(news.empty() ? L"I have no ships under your name." : news);
        }
        return true;
    }
    if (reply != Receipt || !g.m_player) return false;
    Slip slip;
    if (!readSlip(g, slip) || slip.kind < 0 || slip.book != discoveries || slip.serial != int(depth) || slip.kind != layer) return true;
    auto &bag = g.m_player->m_inventory;
    const Inventory before = bag;
    if (move != 1) bag.m_copperBalance += slip.price;
    Slip cleared;
    cleared.serial = slip.serial; cleared.book = slip.book;
    if (!commitSlip(g, cleared)) { bag = before; return true; }
    g.m_inventoryWidget->updateRows(); g.m_inventoryWidget->updateScrollButton();
    if (yardState.ui.open) {
        if (move == 1) say(L"There she is: the " + std::wstring(shipName(anchor)) + L", alongside the pier. Take care of her.");
        else if (move == 2) say(L"Three hulls on one name is as many as the harbour rolls allow. Your coin's back in your purse.");
        else say(L"There's no clear water at the pier for her today. Your coin's back in your purse.");
    }
    return true;
}

void resume(GameController &g) {
    if (!g.m_world.m_livingGeography || !g.m_player || g.m_selectedCharacter < 0 || g.m_world.getName().empty() ||
        g.m_player->m_legacySeal == traveler::Seal{})
        return;
    const auto now = GetTickCount64();
    if (now < resumeAt) return;
    resumeAt = now + 2500;
    const std::string key = purse(g);
    if (key == idlePurse) return;
    Slip slip;
    if (!readSlip(g, slip)) return;
    if (slip.kind < 0) { idlePurse = key; return; }
    sendYard(g, YardBuy, slip.kind, slip.book, slip.serial, slip.slot);
}
}}
#endif
