// Patch 740 (the player, 2026-12-10, on the grand capitals' colosseum: "Are you able to do anything in it? Or is it
// just aesthetics?" / "make it so you can make challenges for other players in multiplayer to fight at the
// colosseum"): the colosseum on the traveler's side (ArenaView.h, ArenaGames.h; the host is ArenaGames.cpp).
// Included at the end of GameControllerRender.cpp after WaystoneView.inl, at file scope.
//
// The Arena Master opens this screen at once (no talk menu): the menus' own NovaSkin card, the bouts down the
// left with the travelers standing in the colosseum under them, and on the right what the chosen one is, what
// it costs to enter and what it pays, in copper, silver and gold. Enter sends the choice to the host; the fee
// leaves the purse when the first round begins. A challenge from another traveler arrives as a card of its own
// with the stake on it. Over the sand the banners call the rounds, the count and the outcome. When the last
// blow lands on this traveler (arena::spare) the host is told, and the bout is over.
#include "cube/ArenaView.h"
#include "cube/ArenaGames.h"
#include "cube/NovaSkin.h"
#include "cube/WollayControls.h"
#include "cube/WollayHome.h"
#include "cube/Interaction.h"
#include "cube/GameController.h"
#include "cube/Gamepad.h"
#include "cube/SettlementVoices.h"
#include "cube/SoundIds.h"

namespace cube {
namespace arena_view {
namespace {
using Spot = plasma::Vector<3, Fixed>;
constexpr int MaxRows = arena::TrialCount + 6;
struct Row { float x = 0, y = 0, w = 0, h = 0; };
struct Seen {   // the host's Record page
    bool known = false;
    int ladder = 0, season = 0, daysUntil = 0, bill = 0, wins = 0, duelWins = 0, duelLosses = 0;
    bool gauntletToday = false, tourneyDone = false, tourneyOpen = false, busy = false;
    Spot centre;
};
struct Panel {
    bool open = false, waiting = false;
    unsigned long long openedAt = 0, askedAt = 0;
    long long master = 0;
    int selected = 0, stakeTier = 1;
    long long rivals[6]{}; int rivalCount = 0;
    Row rows[MaxRows], go, shut, less, more;
};
struct Card {   // another traveler's challenge
    bool open = false;
    long long from = 0; int stake = 0;
    unsigned long long at = 0;
    Row yes, no;
};
struct Banner { std::wstring title, line; unsigned long long from = 0, until = 0; int tone = 0; float size = 22.f; };
struct Bout {
    int kind = 0;   // 0 none, 1 a bout, 2 a duel
    long long self = 0, rival = 0;
};
Panel panel;
Seen seen;
Card card;
long long refused = 0;                 // whose challenge was last declined: they are not asked about again for a minute
unsigned long long refusedAt = 0;
Banner banner;
Bout bout;

bool inside(GameController &g, const Row &r)
{
    const auto p = g.m_engine->getPointer();
    return r.w > 0 && p[0] >= r.x && p[0] < r.x + r.w && p[1] >= r.y && p[1] < r.y + r.h;
}
std::wstring widen(const char *name)
{
    std::wstring out;
    for (int i = 0; i < 16 && name[i]; ++i) out += static_cast<wchar_t>(static_cast<unsigned char>(name[i]));
    return out;
}
std::wstring nameOf(GameController &g, long long id, const wchar_t *otherwise)
{
    Creature *c = g.m_world.creatureByID(id);
    return c && c->m_entityData.name[0] ? widen(c->m_entityData.name) : std::wstring(otherwise);
}
int purse(GameController &g) { return g.m_player ? g.m_player->m_inventory.m_copperBalance : 0; }
int levelOf(GameController &g) { return g.m_player ? (std::max)(1, int(g.m_player->m_entityData.level)) : 1; }
void send(GameController &g, int action, int arg, long long whom = 0)
{
    if (!g.m_player) return;
    Interaction ask;
    ask.type = InteractionGuildMenu;
    ask.position = plasma::Vector<3, int>(int(unsigned(whom & 0xffffffffll)), int(whom >> 32), 0);
    ask.homeRevision = arena::menuChoice(action, arg);
    if (wollay::signHomeAction(g, ask)) g.m_player->m_interactions.push_back(ask);
}
void say(const std::wstring &title, const std::wstring &line, int tone = 0, unsigned ms = 4200, float size = 22.f)
{
    banner.title = title; banner.line = line; banner.tone = tone; banner.size = size;
    banner.from = GetTickCount64(); banner.until = banner.from + ms;
}
void heal(GameController &g, float share)
{
    if (!g.m_player || g.m_player->m_entityData.hp <= 0.f) return;
    const float full = g.m_player->maxHP();
    g.m_player->m_entityData.hp = (std::min)(full, (std::max)(g.m_player->m_entityData.hp, 0.f) + full * share);
}
void endBout()
{
    if (bout.kind == 2) arena::endDuel(bout.self, bout.rival);
    if (bout.kind) arena::setSpared(bout.self, false);
    bout = Bout{};
}
// The bout a row stands for, as this traveler would enter it now.
struct Offer {
    std::wstring title, under, about, prize, note;
    int fee = 0, pays = 0;
    bool can = true;
};
Offer offerOf(GameController &g, int trial)
{
    Offer o;
    const int level = levelOf(g);
    if (trial == arena::Gauntlet) {
        o.title = L"The Gauntlet";
        o.under = std::wstring(L"Today's bill: ") + arena::billName(seen.bill);
        o.about = L"Five rounds on the sand, each harder than the last, and the day's great beast to finish. You catch your breath between rounds. Yield or step off the sand and the bout is over.";
        o.fee = arena::fee(trial, 0, level); o.pays = arena::purse(trial, 0, level, seen.gauntletToday);
        o.prize = seen.gauntletToday ? L"Coin" : L"Coin, and now and then a prize from the stewards";
        if (seen.gauntletToday) o.note = L"Already won today: the purse is halved until tomorrow.";
    } else if (trial == arena::Champion) {
        const bool held = seen.ladder >= arena::Rungs;
        const int rung = (std::min)(seen.ladder, arena::Rungs - 1);
        const arena::Fighter &f = arena::champion(rung);
        o.title = held ? std::wstring(L"Defend the sand") : std::wstring(f.title);
        o.under = held ? std::wstring(L"You are the champion of the sand") :
                         std::wstring(L"Champion bout ") + std::to_wstring(rung + 1) + L" of " + std::to_wstring(arena::Rungs);
        o.about = held ? std::wstring(L"The great orc wants his sand back. Meet him again whenever you like; nobody dies on this sand, and he will keep coming.")
                       : std::wstring(f.about) + L" A champion yields at the last blow, and so do you.";
        o.fee = arena::fee(trial, rung, level); o.pays = arena::purse(trial, rung, level, held);
        o.prize = held ? L"Coin" : rung >= arena::Rungs - 1 ? L"Coin and a golden prize of your calling" : L"Coin and a prize of your calling";
    } else {
        const arena::Fighter &f = arena::finalist(seen.season);
        o.title = std::wstring(L"The ") + arena::seasonName(seen.season) + L" Tournament";
        o.under = seen.tourneyOpen ? std::wstring(L"Open today") :
                  seen.daysUntil == 1 ? std::wstring(L"Opens tomorrow") : std::wstring(L"Opens in ") + std::to_wstring(seen.daysUntil) + L" days";
        o.about = std::wstring(L"Two champions and the season's finalist, back to back with only a breath between. Held on the last two days of every season. ") + f.about;
        o.fee = arena::fee(trial, 0, level); o.pays = arena::purse(trial, 0, level, false);
        o.prize = L"Coin and one golden prize a season";
        if (!seen.tourneyOpen) { o.can = false; o.note = L"The lists are not open yet."; }
        else if (seen.tourneyDone) { o.can = false; o.note = L"You have taken this season's laurel."; }
    }
    if (o.can && seen.busy) { o.can = false; o.note = L"The sand is taken. Wait for the bout to end."; }
    if (o.can && purse(g) < o.fee) { o.can = false; o.note = L"The entry is more coin than you carry."; }
    return o;
}
void gatherRivals(GameController &g)
{
    panel.rivalCount = 0;
    if (!g.m_player || !g.m_connected) return;
    const Spot &middle = seen.known ? seen.centre : g.m_player->m_entityData.position;
    for (auto &entry : g.m_world.m_creatures) {
        Creature *c = entry.second;
        if (!c || c == g.m_player || c->m_entityData.hostilityType != HostilityPlayer || c->m_entityData.hp <= 0.f) continue;
        const float dx = float(c->m_entityData.position[0] - middle[0]), dy = float(c->m_entityData.position[1] - middle[1]);
        if (dx * dx + dy * dy > arena::Colosseum * arena::Colosseum) continue;
        if (panel.rivalCount < 6) panel.rivals[panel.rivalCount++] = c->m_id;
    }
}
int rowCount() { return arena::TrialCount + panel.rivalCount; }
void activate(GameController &g)
{
    const auto now = GetTickCount64();
    if (now - panel.openedAt < 300 || (panel.waiting && now - panel.askedAt < 3000)) return;
    if (panel.selected < arena::TrialCount) {
        const Offer o = offerOf(g, panel.selected);
        if (!o.can) { g.playSound(SoundMenuClose2); return; }
        send(g, arena::Enter, panel.selected);
    } else {
        const int i = panel.selected - arena::TrialCount;
        if (i >= panel.rivalCount) return;
        if (seen.busy || purse(g) < arena::stake(panel.stakeTier)) { g.playSound(SoundMenuClose2); return; }
        send(g, arena::Challenge, panel.stakeTier, panel.rivals[i]);
    }
    panel.waiting = true; panel.askedAt = now;
    g.playSound(SoundMenuSelect);
}
void answer(GameController &g, bool yes)
{
    if (!card.open) return;
    if (yes && purse(g) < card.stake) { g.playSound(SoundMenuClose2); return; }
    send(g, arena::Answer, yes ? 1 : 0);
    if (!yes) { refused = card.from; refusedAt = GetTickCount64(); }
    card.open = false;
    g.playSound(yes ? SoundMenuSelect : SoundMenuClose2);
}
// A text wrapped by words into a width, in the player's language (plasma/Language.h).
float paragraph(const std::wstring &text, float x, float y, float width, float size, const skin::Color &ink)
{
    const float k = skin::state().k;
    const std::vector<std::wstring> rows = plasma::lang::wrap(plasma::lang::plain(text), width, [&](const std::wstring &row) {
        return skin::textWidth(plasma::lang::unmarked(row), size) + 2.f * k; });
    for (const auto &row : rows) { skin::text(row, x, y, size, ink, 0, true, 2.f); y += (size + 6.f) * k; }
    return y;
}
void drawBanner(GameController &g)
{
    const auto now = GetTickCount64();
    if (now >= banner.until || banner.title.empty()) return;
    auto &st = skin::state();
    const float k = st.k;
    const float in = (std::min)(1.f, float(now - banner.from) / 180.f), out = (std::min)(1.f, float(banner.until - now) / 400.f);
    const float keep = st.alpha;
    st.alpha = keep * (std::min)(in, out);
    const float cx = float(g.m_windowWidth) * .5f, top = float(g.m_windowHeight) * .205f;   // under the points-to-spend line
    const float wide = (std::max)(skin::textWidth(banner.title, banner.size), skin::textWidth(banner.line, 11.f)) + 64.f * k;
    const float tall = (banner.size + (banner.line.empty() ? 20.f : 42.f)) * k;
    skin::rounded(skin::Rect{cx - wide * .5f, top, wide, tall}, skin::kr(6.f), skin::rgba(.03f, .04f, .07f, .58f));
    skin::fill(cx - wide * .5f + 10.f * k, top + tall - 3.f * k, wide - 20.f * k, 1.f * k,
               skin::alpha(banner.tone == 2 ? skin::pal::bad : banner.tone == 1 ? skin::pal::gold : skin::pal::accent, .7f));
    skin::flush(true, true);
    const skin::Color tone = banner.tone == 2 ? skin::pal::bad : banner.tone == 1 ? skin::pal::gold : skin::pal::ink;
    skin::text(banner.title, cx, top + (banner.size + 8.f) * k, banner.size, tone, 1, true, 2.f);
    if (!banner.line.empty()) skin::text(banner.line, cx, top + (banner.size + 30.f) * k, 11.f, skin::pal::muted, 1, true, 2.f);
    st.alpha = keep;
}
void drawCard(GameController &g)
{
    const auto now = GetTickCount64();
    if (now - card.at > 24000 || !g.m_player || g.m_player->m_entityData.hp <= 0.f) { send(g, arena::Answer, 0); card.open = false; return; }
    auto &st = skin::state();
    const float k = st.k;
    const float W = 486.f * k, H = 168.f * k, pad = 14.f * k;
    const float x = std::floor((float(g.m_windowWidth) - W) * .5f), y = std::floor(float(g.m_windowHeight) * .30f);
    skin::card(skin::Rect{x, y, W, H}, skin::HeaderHeight, 0);
    card.no = Row{x + W - pad - 110.f * k, y + H - pad - 26.f * k, 110.f * k, 26.f * k};
    card.yes = Row{card.no.x - 10.f * k - 150.f * k, card.no.y, 150.f * k, 26.f * k};
    const bool can = purse(g) >= card.stake;
    skin::button(skin::Rect{card.yes.x, card.yes.y, card.yes.w, card.yes.h}, can && inside(g, card.yes), false, can);
    skin::button(skin::Rect{card.no.x, card.no.y, card.no.w, card.no.h}, inside(g, card.no), false, false);
    // The time left to answer.
    const float left = 1.f - float(now - card.at) / 24000.f;
    skin::fill(x + pad, y + H - pad - 34.f * k, (W - 2.f * pad) * left, 2.f * k, skin::alpha(skin::pal::accent, .6f));
    skin::flush(true, true);
    skin::text(L"A challenge", x + pad, y + 20.f * k, 12.f, skin::pal::ink, 0, true, 2.f);
    skin::text(nameOf(g, card.from, L"A traveler") + L" asks you for a duel on the sand.", x + pad, y + 58.f * k, 11.f, skin::pal::ink, 0, true, 2.f);
    if (card.stake > 0) {
        skin::text(L"Each puts up", x + pad, y + 82.f * k, 10.f, skin::pal::muted, 0, true, 2.f);
        skin::coins(card.stake, x + W - pad, y + 82.f * k, 10.f, true);
        skin::text(can ? L"The winner takes both stakes. Nobody dies on this sand." : L"That stake is more coin than you carry.",
                   x + pad, y + 102.f * k, 10.f, can ? skin::pal::muted : skin::pal::bad, 0, true, 2.f);
    } else skin::text(L"For honour alone. Nobody dies on this sand.", x + pad, y + 82.f * k, 10.f, skin::pal::muted, 0, true, 2.f);
    skin::text(gamepad::hint(std::wstring(L"Accept  Enter"), std::wstring(L"Accept  A")), card.yes.x + card.yes.w * .5f, card.yes.y + card.yes.h * .5f + 4.f * k,
               10.f, can ? skin::pal::ink : skin::pal::muted, 1, true, 2.f);
    skin::text(gamepad::hint(std::wstring(L"Decline  Esc"), std::wstring(L"Decline  B")), card.no.x + card.no.w * .5f, card.no.y + card.no.h * .5f + 4.f * k,
               10.f, skin::pal::ink, 1, true, 2.f);
}
void drawPanel(GameController &g)
{
    if (!g.m_player || g.m_player->m_entityData.hp <= 0.f) { panel.open = false; return; }
    if (Creature *m = g.m_world.creatureByID(panel.master)) {   // walking away from the Arena Master closes his screen
        const float dx = float(m->m_entityData.position[0] - g.m_player->m_entityData.position[0]),
                    dy = float(m->m_entityData.position[1] - g.m_player->m_entityData.position[1]);
        if (dx * dx + dy * dy > 100.f) { panel.open = false; return; }
    }
    gatherRivals(g);
    if (panel.selected >= rowCount()) panel.selected = rowCount() - 1;
    auto &st = skin::state();
    const float k = st.k;
    const float W = (std::min)(780.f * k, float(g.m_windowWidth) - 24.f), H = (std::min)(470.f * k, float(g.m_windowHeight) - 24.f);
    const float pad = 14.f * k, headerH = float(skin::HeaderHeight) * k, top = headerH + 12.f * k;
    const float x = std::floor((float(g.m_windowWidth) - W) * .5f), y = std::floor((std::max)(8.f, (float(g.m_windowHeight) - H) * .5f));
    skin::card(skin::Rect{x, y, W, H}, skin::HeaderHeight, 0);
    // The list: the bouts, then the travelers in the colosseum.
    const float listW = (std::min)(250.f * k, W * .34f), rowH = 30.f * k;
    const int n = rowCount();
    float ry = y + top + 18.f * k;
    for (int i = 0; i < n; ++i) {
        if (i == arena::TrialCount) ry += 30.f * k;
        Row &r = panel.rows[i];
        r = Row{x + pad, ry, listW, rowH - 3.f * k};
        skin::button(skin::Rect{r.x, r.y, r.w, r.h}, panel.selected == i || inside(g, r), false, panel.selected == i);
        ry += rowH;
    }
    // The pane.
    const float px = x + pad + listW + pad, pw = x + W - pad - px, ptop = y + top;
    const float ph = H - top - pad - 40.f * k;
    skin::rounded(skin::Rect{px, ptop, pw, ph}, skin::kr(4.f), skin::pal::wellTop, skin::pal::wellLow);
    const bool duel = panel.selected >= arena::TrialCount;
    const Offer offer = duel ? Offer{} : offerOf(g, panel.selected);
    const int tierStake = arena::stake(panel.stakeTier);
    const bool canDuel = duel && !seen.busy && purse(g) >= tierStake;
    const bool can = duel ? canDuel : offer.can;
    // Enter and Close.
    panel.shut = Row{x + W - pad - 96.f * k, y + H - pad - 26.f * k, 96.f * k, 26.f * k};
    panel.go = Row{panel.shut.x - 10.f * k - 236.f * k, panel.shut.y, 236.f * k, 26.f * k};   // wide enough for "Send the challenge  Enter"
    skin::button(skin::Rect{panel.go.x, panel.go.y, panel.go.w, panel.go.h}, can && inside(g, panel.go), false, can);
    skin::button(skin::Rect{panel.shut.x, panel.shut.y, panel.shut.w, panel.shut.h}, inside(g, panel.shut), false, false);
    const float fx = px + 16.f * k, fr = px + pw - 16.f * k;
    panel.less = panel.more = Row{};
    const float factsY = ptop + ph - 92.f * k;
    if (duel) {
        panel.less = Row{fr - 150.f * k, factsY - 15.f * k, 22.f * k, 22.f * k};
        panel.more = Row{fr - 22.f * k, factsY - 15.f * k, 22.f * k, 22.f * k};
        skin::button(skin::Rect{panel.less.x, panel.less.y, panel.less.w, panel.less.h}, inside(g, panel.less), false, false);
        skin::button(skin::Rect{panel.more.x, panel.more.y, panel.more.w, panel.more.h}, inside(g, panel.more), false, false);
        skin::arrow(panel.less.x + panel.less.w * .5f, panel.less.y + panel.less.h * .5f, skin::kr(4.f), 2, skin::pal::ink);
        skin::arrow(panel.more.x + panel.more.w * .5f, panel.more.y + panel.more.h * .5f, skin::kr(4.f), 3, skin::pal::ink);
    } else if (panel.selected == arena::Champion) {
        // The ladder: a pip for each champion, gold once beaten, lit for the one who waits.
        for (int i = 0; i < arena::Rungs; ++i) {
            const float bx = fx + float(i) * 17.f * k, by = ptop + 62.f * k, s = 11.f * k;
            skin::fill(bx - 1.f, by - 1.f, s + 2.f, s + 2.f, skin::pal::edge);
            skin::fill(bx, by, s, s, i < seen.ladder ? skin::pal::gold : i == seen.ladder ? skin::alpha(skin::pal::accent, .55f + .35f * skin::pulse()) : skin::pal::buttonLow);
        }
    }
    skin::divider(fx, factsY - 24.f * k, fr - fx);
    skin::flush(true, true);

    const skin::Color white = skin::pal::ink, muted = skin::pal::muted, gold = skin::pal::gold;
    skin::text(L"The Colosseum", x + pad, y + 20.f * k, 12.f, white, 0, true, 2.f);
    skin::text(L"Your purse", x + W - pad - 150.f * k, y + 20.f * k, 10.f, muted, 2, true, 2.f);
    skin::coins(purse(g), x + W - pad, y + 20.f * k, 10.f, true, true);
    skin::text(L"BOUTS", x + pad + 2.f * k, y + top + 10.f * k, 9.f, skin::pal::label, 0, true, 2.f);
    static const wchar_t *const trialNames[arena::TrialCount] = {L"The Gauntlet", L"Champion bout", L"The season's tournament"};
    for (int i = 0; i < n; ++i) {
        const Row &r = panel.rows[i];
        const float base = r.y + r.h * .5f + 4.f * k;
        if (i == arena::TrialCount) skin::text(L"DUELS", x + pad + 2.f * k, r.y - 9.f * k, 9.f, skin::pal::label, 0, true, 2.f);
        if (i < arena::TrialCount) {
            skin::text(trialNames[i], r.x + 10.f * k, base, 10.f, white, 0, true, 2.f);
            if (i == arena::Champion) skin::text(std::to_wstring((std::min)(seen.ladder, arena::Rungs)) + L"/" + std::to_wstring(arena::Rungs), r.x + r.w - 8.f * k, base, 9.f, gold, 2, true, 2.f);
            if (i == arena::Tourney && seen.tourneyOpen) skin::text(L"open", r.x + r.w - 8.f * k, base, 9.f, gold, 2, true, 2.f);
        } else {
            const long long id = panel.rivals[i - arena::TrialCount];
            Creature *c = g.m_world.creatureByID(id);
            skin::text(nameOf(g, id, L"A traveler"), r.x + 10.f * k, base, 10.f, white, 0, true, 2.f);
            if (c) skin::text(std::wstring(L"Lv ") + std::to_wstring(int(c->m_entityData.level)), r.x + r.w - 8.f * k, base, 9.f, muted, 2, true, 2.f);
        }
    }
    if (g.m_connected && !panel.rivalCount)
        skin::text(L"No other traveler is in the colosseum.", x + pad + 2.f * k, panel.rows[arena::TrialCount - 1].y + rowH + 26.f * k, 9.f, muted, 0, true, 2.f);
    // What the chosen one is.
    float ty = ptop + 26.f * k;
    if (duel) {
        const long long id = panel.rivals[panel.selected - arena::TrialCount];
        skin::text(std::wstring(L"Duel ") + nameOf(g, id, L"a traveler"), fx, ty, 13.f, gold, 0, true, 2.f);
        skin::text(L"A challenge to another traveler", fx, ty + 20.f * k, 10.f, muted, 0, true, 2.f);
        paragraph(L"They are asked on their own screen. If they agree, you both step onto the sand and fight after the count of three. The first brought to the last blow yields, and whoever leaves the sand loses. Nobody dies on this sand.",
                  fx, ty + 62.f * k, fr - fx, 10.f, white);
        skin::text(L"Stake, each", fx, factsY, 10.f, muted, 0, true, 2.f);
        if (tierStake > 0) skin::coins(tierStake, panel.more.x - 10.f * k, factsY, 10.f, true);
        else skin::text(L"Honour", panel.more.x - 10.f * k, factsY, 10.f, white, 2, true, 2.f);
        skin::text(L"The winner takes", fx, factsY + 22.f * k, 10.f, muted, 0, true, 2.f);
        if (tierStake > 0) skin::coins(tierStake * 2, fr, factsY + 22.f * k, 10.f, true);
        else skin::text(L"The cheers", fr, factsY + 22.f * k, 10.f, white, 2, true, 2.f);
        const wchar_t *note = seen.busy ? L"The sand is taken. Wait for the bout to end." : purse(g) < tierStake ? L"That stake is more coin than you carry." : L"";
        if (*note) skin::text(note, fx, factsY + 48.f * k, 10.f, skin::pal::ember, 0, true, 2.f);
    } else {
        skin::text(offer.title, fx, ty, 13.f, gold, 0, true, 2.f);
        skin::text(offer.under, fx, ty + 20.f * k, 10.f, muted, 0, true, 2.f);
        paragraph(offer.about, fx, ty + (panel.selected == arena::Champion ? 74.f : 62.f) * k, fr - fx, 10.f, white);
        skin::text(L"Entry", fx, factsY, 10.f, muted, 0, true, 2.f);
        skin::coins(offer.fee, fr, factsY, 10.f, true);
        skin::text(L"Purse", fx, factsY + 22.f * k, 10.f, muted, 0, true, 2.f);
        skin::coins(offer.pays, fr, factsY + 22.f * k, 10.f, true);
        skin::text(offer.prize, fx, factsY + 44.f * k, 10.f, white, 0, true, 2.f);
        if (!offer.note.empty()) skin::text(offer.note, fx, factsY + 66.f * k, 10.f, offer.can ? muted : skin::pal::ember, 0, true, 2.f);
    }
    // The tallies, and the buttons' words.
    if (seen.known) {
        std::wstring tally = std::wstring(L"Bouts won ") + std::to_wstring(seen.wins);
        if (seen.duelWins || seen.duelLosses) tally += L"   Duels " + std::to_wstring(seen.duelWins) + L" won, " + std::to_wstring(seen.duelLosses) + L" lost";
        skin::text(tally, x + pad + 2.f * k, panel.shut.y + panel.shut.h * .5f + 4.f * k, 9.f, muted, 0, true, 2.f);
    }
    const std::wstring go = duel ? gamepad::hint(std::wstring(L"Send the challenge  Enter"), std::wstring(L"Send the challenge  A"))
                                 : gamepad::hint(std::wstring(L"Enter the sand  Enter"), std::wstring(L"Enter the sand  A"));
    skin::text(go, panel.go.x + panel.go.w * .5f, panel.go.y + panel.go.h * .5f + 4.f * k, 10.f, can ? white : muted, 1, true, 2.f);
    skin::text(gamepad::hint(std::wstring(L"Close  Esc"), std::wstring(L"Close  B")), panel.shut.x + panel.shut.w * .5f, panel.shut.y + panel.shut.h * .5f + 4.f * k,
               10.f, white, 1, true, 2.f);
}
}

bool master(const Creature &c)
{
    const int tag = c.m_entityData.questZone[2];
    return c.m_entityData.hostilityType == HostilityFriendlyNpc && (tag & ~255) == settlement_voices::Tag &&
           (tag & 255) == settlement_voices::Courtier && !std::strncmp(c.m_entityData.name, "Arena Master", 15);
}
void open(GameController &g, Creature &who)
{
    if (!g.m_player || bout.kind) return;
    const int kept = panel.stakeTier;
    panel = Panel{};
    panel.open = true; panel.openedAt = GetTickCount64(); panel.master = who.m_id; panel.stakeTier = kept;
    send(g, arena::Ask, 0);
    g.playSound(SoundMenuOpen2);
}
void forget()
{
    endBout();
    panel = Panel{}; card = Card{}; banner = Banner{}; seen = Seen{};
    arena::forget();
}
bool isOpen() { return panel.open || card.open; }
bool key(GameController &g, unsigned char k)
{
    if (card.open) {
        if (k == VK_RETURN) answer(g, true);
        else if (k == VK_ESCAPE) answer(g, false);
        return true;
    }
    if (!panel.open) return false;
    const int n = (std::max)(1, rowCount());
    if (k == VK_ESCAPE) { panel.open = false; g.playSound(SoundMenuClose2); }
    else if (k == VK_DOWN || k == VK_TAB) panel.selected = (panel.selected + 1) % n;
    else if (k == VK_UP) panel.selected = (panel.selected + n - 1) % n;
    else if (k == VK_LEFT) panel.stakeTier = (std::max)(0, panel.stakeTier - 1);
    else if (k == VK_RIGHT) panel.stakeTier = (std::min)(arena::StakeTiers - 1, panel.stakeTier + 1);
    else if (k == VK_RETURN) activate(g);
    return true;
}
bool click(GameController &g)
{
    if (card.open) {
        if (inside(g, card.yes)) answer(g, true);
        else if (inside(g, card.no)) answer(g, false);
        return true;
    }
    if (!panel.open) return false;
    for (int i = 0; i < rowCount(); ++i) if (inside(g, panel.rows[i])) { panel.selected = i; g.playSound(SoundMenuTab); return true; }
    if (inside(g, panel.less)) { panel.stakeTier = (std::max)(0, panel.stakeTier - 1); return true; }
    if (inside(g, panel.more)) { panel.stakeTier = (std::min)(arena::StakeTiers - 1, panel.stakeTier + 1); return true; }
    if (inside(g, panel.go)) { activate(g); return true; }
    if (inside(g, panel.shut)) { panel.open = false; g.playSound(SoundMenuClose2); return true; }
    return true;   // modal while open
}
void reply(GameController &g, const ServerUpdates::ScarPassage &e)
{
    if (!g.m_player) return;
    const int which = e.reply - arena::Reply;
    auto &coins = g.m_player->m_inventory.m_copperBalance;
    const long long self = g.m_player->m_id;
    switch (which) {
    case arena::Record:
        seen.known = true; seen.centre = e.position;
        seen.ladder = int(e.anchor & 15); seen.gauntletToday = (e.anchor & 16) != 0; seen.tourneyDone = (e.anchor & 32) != 0;
        seen.tourneyOpen = (e.anchor & 64) != 0; seen.busy = (e.anchor & 128) != 0;
        seen.season = int((e.anchor >> 8) & 3); seen.daysUntil = int((e.anchor >> 10) & 7); seen.bill = e.move;
        seen.wins = int(e.depth & 0xffff); seen.duelWins = int((e.depth >> 16) & 0xffff); seen.duelLosses = int((e.depth >> 32) & 0xffff);
        break;
    case arena::Called:
        panel.open = false; panel.waiting = false; seen.centre = e.position;
        say(e.move == arena::Gauntlet ? std::wstring(L"The Gauntlet is called") :
            e.move == arena::Champion ? std::wstring(arena::champion(e.layer).title) + L" is called" : std::wstring(L"The tournament is called"),
            L"Step onto the sand to begin", 0, 46000);
        g.playSound(SoundMenuSelect);
        break;
    case arena::Round:
        if (e.move == 1) coins -= int((std::min)(static_cast<long long>(coins), (std::max)(0ll, e.anchor)));
        endBout();
        bout.kind = 1; bout.self = self; bout.rival = e.deepest;
        arena::setSpared(self, true);
        if (e.deepest) say(nameOf(g, e.deepest, L"The champion"), e.layer > 1 ? std::wstring(L"Bout ") + std::to_wstring(e.move) + L" of " + std::to_wstring(e.layer) : std::wstring(L"Fight!"), 1, 3600);
        else say(std::wstring(L"Round ") + std::to_wstring(e.move) + L" of " + std::to_wstring(e.layer), e.move == e.layer ? L"The day's great beast" : L"They come by the far gate", 1, 3600);
        break;
    case arena::Breather:
        heal(g, .35f);
        say(L"Round won", L"Catch your breath. The next comes in a moment.", 0, 4600);
        break;
    case arena::Won:
        endBout(); heal(g, 1.f);
        say(L"Victory", e.depth > 0 ? L"Your purse and your prize lie on the sand" : L"Your purse lies on the sand", 1, 6500, 26.f);
        break;
    case arena::Lost:
        endBout(); heal(g, .5f);
        say(e.move == arena::LeftSand ? L"You left the sand" : e.move == arena::TimeUp ? L"Time is called" : L"You yield",
            L"The bout is over. Nobody dies on this sand.", 2, 5200);
        break;
    case arena::Refused:
        panel.waiting = false;
        if (bout.kind == 1) endBout();
        say(e.move == arena::Busy ? L"The sand is taken" : e.move == arena::Shut ? L"The lists are not open" :
            e.move == arena::Done ? L"You have this season's laurel" : L"The bout is called off", L"", 2, 3200, 18.f);
        break;
    case arena::Asked:
        if (bout.kind || (e.deepest == refused && GetTickCount64() - refusedAt < 60000)) { send(g, arena::Answer, 0); break; }
        card = Card{}; card.open = true; card.from = e.deepest; card.stake = int(e.anchor); card.at = GetTickCount64();
        panel.open = false;
        g.playSound(SoundMenuOpen2);
        break;
    case arena::Sent:
        panel.open = false; panel.waiting = false;
        say(L"Challenge sent", nameOf(g, e.deepest, L"The traveler") + L" is deciding", 0, 5200, 18.f);
        break;
    case arena::Declined:
        panel.waiting = false;
        if (e.move == 3) { card.open = false; break; }
        say(e.move == 2 ? std::wstring(L"The duel is called off") : nameOf(g, e.deepest, L"The traveler") + L" declines", L"", 2, 3600, 18.f);
        break;
    case arena::DuelCalled:
        panel.open = false; card.open = false; seen.centre = e.position;
        say(std::wstring(L"Duel with ") + nameOf(g, e.deepest, L"a traveler"), L"Step onto the sand, both of you", 0, 61000);
        break;
    case arena::Count:
        say(std::to_wstring(e.move), L"", 1, 1000, 44.f);
        g.playSound(SoundMenuTab);
        break;
    case arena::DuelBegin:
        coins -= int((std::min)(static_cast<long long>(coins), (std::max)(0ll, e.anchor)));
        endBout();
        bout.kind = 2; bout.self = self; bout.rival = e.deepest;
        arena::setDuel(self, e.deepest); arena::setSpared(self, true);
        heal(g, 1.f);
        say(L"Fight!", L"", 1, 1800, 34.f);
        break;
    case arena::DuelOver:
        endBout(); heal(g, 1.f);
        if (e.anchor > 0 && Inventory::creditFits(coins, e.anchor)) coins += int(e.anchor);
        say(e.move == 1 ? L"Victory" : e.move == 2 ? L"You yield" : L"A draw",
            e.move == 1 ? nameOf(g, e.deepest, L"Your rival") + L" yields to you" :
            e.move == 2 ? std::wstring(L"The duel goes to ") + nameOf(g, e.deepest, L"your rival") : std::wstring(L"Time is called and the stakes go back"),
            e.move == 2 ? 2 : 1, 6000, 26.f);
        break;
    case arena::Notice: {
        const std::wstring who = nameOf(g, e.deepest, L"A traveler");
        if (e.move == arena::NewsYield) say(who + L" yields", L"", 1, 3000, 20.f);
        else if (e.move == arena::NewsBout) say(who + L" has run the Gauntlet", L"", 0, 4200, 16.f);
        else if (e.move == arena::NewsChampion) say(who + L" has beaten " + arena::champion(int(e.anchor)).title, L"", 0, 4200, 16.f);
        else if (e.move == arena::NewsTourney) say(who + L" takes the season's laurel", L"", 1, 5200, 16.f);
        else if (e.move == arena::NewsDuel) say(who + L" wins the duel", nameOf(g, e.anchor, L"The other") + L" yields", 0, 4200, 16.f);
        break;
    }
    default: break;
    }
}
void draw(GameController &g)
{
    if (!g.m_player) return;
    // The last blow has landed on this traveler: the host hears of it and calls the bout.
    if (bout.kind && arena::takeFallen(bout.self)) send(g, arena::Yield, 0);
    if (bout.kind && g.m_player->m_id != bout.self) endBout();
    if (bout.kind && seen.known) {   // far from the sand no bout holds: the last blow is spared on the sand only
        const float dx = float(g.m_player->m_entityData.position[0] - seen.centre[0]), dy = float(g.m_player->m_entityData.position[1] - seen.centre[1]);
        if (dx * dx + dy * dy > 90.f * 90.f) endBout();
    }
    auto &st = skin::state();
    const float keepAlpha = st.alpha, keepK = st.k;
    skin::useEngine(g.m_engine);
    drawBanner(g);
    if (panel.open) drawPanel(g);
    if (card.open) drawCard(g);
    st.alpha = keepAlpha; st.k = keepK;
}
}
}
