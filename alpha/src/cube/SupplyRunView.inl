// Patch 733: a cook's supply run, client side (SupplyRunView.h). Included by CookGiveView.inl at file scope.
#include "cube/SupplyRunView.h"
#include "cube/SupplyRuns.h"
#include "cube/GameController.h"
#include "cube/WollayHome.h"
#include "cube/WollayResidents.h"
#include "cube/GuildBoardView.h"

namespace cube {
namespace supply_view {
namespace {
using namespace ambush::supply;
struct View {
    int stage = Idle, kind = NoKind;
    unsigned flags = 0, epoch = ~0u;
    plasma::Vector<3, int> spot{-1, -1, -1};
    plasma::Vector<3, Fixed> at{};
    long long holder = 0, me = 0;
    unsigned long long nextPoll = 0;
    Answer answer;
};
View &view() { static View v; return v; }
bool active(int stage) { return stage == Fetch || stage == Carried || stage == Dropped || stage == Taken; }
void send(GameController &g, int verb, const plasma::Vector<3, int> &spot)
{
    if (!g.m_player) return;
    Interaction a;
    a.type = InteractionGiveItem; a.position = spot; a.unused12a = static_cast<short>(verb);
    a.item.category = ItemCategoryMaterial; a.item.modifier = RequestMark;
    if (wollay::signHomeAction(g, a)) g.m_player->m_interactions.push_back(a);
}
Creature *cookOf(GameController &g)
{
    const View &v = view();
    for (const auto &entry : g.m_world.m_creatures) {
        Creature *c = entry.second;
        if (c && c->m_entityData.hp > 0 && c->m_entityData.spawnSlot == v.spot && wollay::wardRole(*c) > 0) return c;
    }
    return nullptr;
}
// "about 340 steps north-east" from the traveler to a place.
std::wstring wayTo(GameController &g, const plasma::Vector<3, Fixed> &to)
{
    if (!g.m_player) return L"";
    const double dx = double(to[0]) - double(g.m_player->m_entityData.position[0]);
    const double dy = double(to[1]) - double(g.m_player->m_entityData.position[1]);
    static const wchar_t *const compass[] = {L"south", L"south-east", L"east", L"north-east", L"north", L"north-west", L"west", L"south-west"};
    const int way = int(std::lround(std::atan2(dx, -dy) * 4. / 3.14159265358979) + 8) & 7;
    const int steps = (std::max)(10, int((std::sqrt(dx * dx + dy * dy) + 5) / 10) * 10);
    return L"about " + std::to_wstring(steps) + L" steps " + compass[way];
}
}

bool carrying() { const View &v = view(); return v.stage == Carried && v.holder && v.holder == v.me; }
void close() { view() = View{}; arms().clear(); }
const Answer &answer() { return view().answer; }
void ask(GameController &g, const Creature &cook)
{
    view().answer = Answer{};
    send(g, Ask, cook.m_entityData.spawnSlot);
}
void accept(GameController &g, const Creature &cook)
{
    send(g, Accept, cook.m_entityData.spawnSlot);
    view().nextPoll = GetTickCount64() + 400;
    g.speakNearby(cook.m_id, L"Bless you. Carry it carefully, and come straight back to me.", true);
}
void abandon(GameController &g)
{
    View &v = view();
    if (!active(v.stage)) return;
    if (Creature *cook = cookOf(g)) g.speakNearby(cook->m_id, L"I understand. I'll manage somehow.", true);
    send(g, Abandon, v.spot);
    v.stage = Idle; v.kind = NoKind; v.holder = 0; arms().clear();
    guild_board::refreshMarkers(g);
}
void setDown(GameController &g)
{
    if (carrying()) send(g, SetDown, view().spot);
}
bool forCook(GameController &g, const Creature &c)
{
    return carrying() && g.m_player && c.m_entityData.spawnSlot == view().spot && wollay::wardRole(c) > 0 &&
           g.m_world.interactionLine(g.m_player->sightPosition(), const_cast<Creature &>(c).sightPosition(), 6.f);
}
void deliver(GameController &g, const Creature &cook) { send(g, Deliver, cook.m_entityData.spawnSlot); }

void receive(GameController &g, const ServerUpdates::ScarPassage &e)
{
    if (!g.m_player || e.player != g.m_player->m_id || e.worldSeed != g.m_world.getSeed()) return;
    View &v = view();
    const plasma::Vector<3, int> spot(int(e.anchor >> 32), int(e.anchor & 0xffffffff), int(e.depth));
    if (e.discoveries & Asked) {
        v.answer.given = true; v.answer.stage = e.move; v.answer.kind = e.layer; v.answer.flags = e.discoveries; v.answer.at = e.position;
        if (e.move == Offered || e.move == Idle) return; // an offer is not a run yet
    }
    if (e.move == Done) {
        v.stage = Idle; v.kind = NoKind; v.holder = 0; arms().clear();
        g.playSound(SoundMissionComplete, g.m_player->m_entityData.position, .6f, 1.f);
        for (const auto &entry : g.m_world.m_creatures) {
            Creature *c = entry.second;
            if (c && c->m_entityData.hp > 0 && c->m_entityData.spawnSlot == spot && wollay::wardRole(*c) > 0) {
                g.speakNearby(c->m_id, L"You found it! Thank you. Here, a meal on the house, and something for your trouble.", true);
                break;
            }
        }
        g.m_inventoryWidget->updateRows(); g.m_inventoryWidget->updateScrollButton();
        guild_board::refreshMarkers(g);
        return;
    }
    const int before = v.stage;
    v.stage = e.move; v.kind = e.layer; v.at = e.position; v.holder = e.deepest; v.spot = spot; v.flags = e.discoveries;
    if (!active(v.stage)) { v.stage = Idle; v.holder = 0; }
    if (before != v.stage && v.stage == Taken) g.playSound(SoundDropItem, g.m_player->m_entityData.position, .7f, .8f);
    if (before != v.stage || v.stage == Taken) guild_board::refreshMarkers(g);
}

void update(GameController &g)
{
    View &v = view();
    if (!g.m_player) return;
    if (v.epoch != g.m_travelerEpoch.load()) { v = View{}; arms().clear(); v.epoch = g.m_travelerEpoch.load(); }
    v.me = g.m_player->m_id;
    const auto now = GetTickCount64();
    // Asked once on arriving (a run taken on in an earlier session), then every two seconds while one is held.
    if (now >= v.nextPoll) {
        v.nextPoll = now + (active(v.stage) ? 2000 : 600000);
        send(g, Poll, plasma::Vector<3, int>(-1, -1, -1));
    }
    arms().clear();
    if ((v.stage == Carried || v.stage == Taken) && v.holder) arms()[v.holder] = true;
}

std::vector<plasma::Vector<4, int>> markers()
{
    std::vector<plasma::Vector<4, int>> out;
    const View &v = view();
    if (!active(v.stage)) return out;
    const int x = int(v.at[0]), y = int(v.at[1]);
    if (x > 0 && y > 0) out.push_back({x, y, -100000, v.stage == Carried ? 1 : 0});
    return out;
}

std::wstring plea(GameController &g, const Creature &cook, const Answer &a)
{
    const int role = wollay::wardRole(cook);
    const wchar_t *fire = role == wollay::Baker ? L"oven" : role == wollay::Keeper ? L"pot" : L"grill";
    const std::wstring way = wayTo(g, a.at);
    switch (a.kind) {
    case Stolen:
        return std::wstring(L"I've nothing to put on the ") + fire + L" today. Bandits took my last shipment of ingredients on the road, "
               L"and word is they're camped " + way + L" of here. Please bring my crate back to me. There's a meal on the house in it "
               L"for you, and coin besides.";
    case PickupFar:
        return std::wstring(L"The ") + fire + L"'s cold, I'm afraid. My ingredients are sitting at the market in the next town, " + way +
               L", and no carter is coming this week. Please fetch the crate and carry it back to me. Mind the road home: "
               L"thieves watch for carried goods. A meal on the house and good coin when you're back.";
    default:
        return std::wstring(L"I can't cook a thing until my delivery's in. The crate is waiting ") +
               (role == wollay::Merchant ? L"at the carters' depot by the gate" : L"at the market stalls") + L", " + way +
               L", and I can't leave the " + fire + L". Please pick it up and carry it here. A meal on the house for your trouble.";
    }
}
std::wstring status(GameController &g)
{
    const View &v = view();
    switch (v.stage) {
    case Fetch:
        return v.kind == Stolen ? L"Any sign of my crate? The bandits' camp should be " + wayTo(g, v.at) + L"."
                                : L"My crate should still be waiting, " + wayTo(g, v.at) + L".";
    case Dropped: return L"You left my crate lying out there? It's " + wayTo(g, v.at) + L". Please bring it in.";
    case Taken: return L"A thief has my crate? After them, please, " + wayTo(g, v.at) + L"!";
    default: return L"Is that my crate? Bring it here!";
    }
}
}
}
