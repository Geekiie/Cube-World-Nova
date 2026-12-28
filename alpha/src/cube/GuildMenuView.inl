// 2.2.11 guild hall talk menu, guild journal and rank emblems, client side. Included at the end of
// GameControllerRender.cpp right after GuildBoardView.inl, whose board, standing, card and journal state
// (same unnamed namespace) it uses. See C:\nova-wave\notes2211\guild-quests.md.
//
// The player (2.2.10): "no 'talk to me again to sign'. Give proper menus/options, stylized after the game";
// "cool icons for each guild rank"; "membership/rank transfers between villages"; "no quest menu to see
// accepted quests ... needs a quest journal and markers for every quest".
// - R on a front-desk hall's clerk opens the guild menu (NovaDialogMenu.h card): Join the guild, the hall's
//   quests, your quests (the journal), Hand in work, Rank and standing. R on a job-desk keeper opens the hall's
//   work below ground (2.2.224). Choices go to the host as InteractionGuildMenu (TownGuild.cpp guild::menu); its
//   spoken answers are said in the person's own speech bubble.
// - The guild journal (the "quests" key, K by default, or the Guild jobs icon in the Esc menu bar) lists every
//   held job with its picture, where it is from you, what it asks, progress, reward and time left, and
//   gives one up on a confirmed Abandon. Its markers are on the map and minimap (WorldMap.cpp).
// - The rank emblems (GuildEmblem.h) show in the menus, beside the HUD portrait and on the character sheet.
#include "cube/NovaDialogMenu.h"
#include "TavernDice.h"
#include "cube/GuildEmblem.h"
#include "cube/QuestScenarios.h"
#include "cube/WollayControls.h"
#include "cube/widgets/ChatWidget.h"
#include "cube/WollayEquipment.h" // patch 742: what each piece of a hired hand's gear gives (HireCardView.inl)
#include <iomanip>
#include <sstream>

namespace cube {
namespace guild_board {
namespace {
// 2.2.224 (the player: "I wanted talking to the front desk lady to basically be like the guild menu where you see all the
// quests, guild info, other stuff ... these other quest receptionists, they should be more for like quests relating
// to the dungeon"): the clerk's screen is the guild menu (standing, the hall's quests, the traveler's own, hand in,
// rank); a job desk's is the listing of the hall's work below ground (PageDepths). Both open straight away.
// Patch 725 (the player: "I told you not to have any kind of interaction this way where I just have to talk to the npc
// again ... It's supposed to give me a pop-up where I can accept or whatever and pay her for the thing"): PageOffer
// is the answer to a guard or scout for hire who has named the fee (patch 742: the hire card, HireCardView.inl) and to
// a challenger (Fight, Not yet): a strip of choices under their words. PageParty is the clerk's page for sending a hired hand home.
enum TalkPage { PageMain, PageBoard, PageStanding, PageDepths, PageOffer, PageParty };
enum TalkChoice { ChoiceJoin = 1, ChoiceBoard, ChoiceHandIn, ChoiceStanding, ChoiceLeave, ChoiceBack, ChoiceWork, ChoiceJournal,
                  ChoiceAgree, ChoiceParty, ChoicePart, ChoiceDepths, ChoiceRoll, ChoiceBank, ChoiceAgain, ChoicePaper = 100 };
struct Talk {
    bool runner=false,diceHost=false;
    tavern::Dice match;
    dialog_menu::Menu ui;
    long long speaker = 0;
    plasma::Vector<3, int> slot{-1, -1, -1};
    int townX = 0, townY = 0, role = 0, page = PageMain;
    int home = PageMain, back = PageBoard; // the page the person opens with; the page a notice card returns to
    bool reopenBoard = false;
    int offer = 0, fee = 0; // PageOffer: 1 a hire (its fee in copper, patch 739), 2 a duel
    unsigned long long lineAt = 0;
    std::wstring said; // the host's words, spoken in the person's own bubble (several in one answer read on)
};
Talk talk;
struct Book {
    bool open = false, confirm = false;
    int selected = 0;
    unsigned long long openedAt = 0, askedAt = 0, confirmAt = 0;
    skin::Rect box, abandon, close, field, past, previousList, nextList;
    guild::journal_page::Mark drawn, consent;
    guild::journal_page::Slice slice;
    dialog_menu::Menu story;
    int storyAt=0,storyCount=0;
    unsigned storyEpoch=0;
    bool hasFieldGuide = false, fieldActive = false;
    unsigned long long checkFieldAt = 0;
    std::vector<skin::Rect> rows;
};
Book book;

void sendMenu(GameController &g, int action, int arg, const plasma::Vector<3, int> &at,unsigned stamp=0) {
    if (!g.m_player) return;
    Interaction ask;
    ask.type = InteractionGuildMenu;
    ask.position = at;ask.pickupKey=stamp;
    ask.homeRevision = guild::menuChoice(action, arg);
    if (wollay::signHomeAction(g, ask)) g.m_player->m_interactions.push_back(ask);
}
void holdSpeaker(GameController &g) {
    if (!g.m_player) return;
    Interaction hold;
    hold.type = InteractionTalkHold;
    hold.position = talk.slot;
    g.m_player->m_interactions.push_back(hold);
}
const wchar_t *calling(int role) {
    switch (role) {
    case guild::Clerk: return L"Keeper of the roll";
    case guild::Warden: return L"Warden's desk";
    case guild::Factor: return L"Factor's desk";
    case guild::Herbalist: return L"Herbalist's desk";
    case guild::Cartographer: return L"Cartographer's desk";
    case guild::Messenger: return L"Messenger";
    default: return L"Adventurers' Guild";
    }
}
bool member() { return mine.known && mine.rank >= 0; }
int journalSlot(const ServerUpdates::ScarPassage &e) { return int((static_cast<unsigned long long>(e.anchor) >> 48) & 255); }
int daysLeft(const ServerUpdates::ScarPassage &e) { return int((static_cast<unsigned long long>(e.anchor) >> 56) & 255); }
int remaining(const ServerUpdates::ScarPassage &e) { return int(e.depth & 0xffffffff); }
// Where a point is from the traveler, in steps and a compass word.
std::wstring fromYou(GameController &g, int x, int y, int z = -100000) {
    const auto &p = g.m_player->m_entityData.position;
    const double dx = double(x) - double(p[0]), dy = double(y) - double(p[1]);
    const double dz = z < -30000 ? 0. : double(z) - double(p[2]);
    const double d = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (z >= -30000 && d < 50) {
        if (d < 4) return L"Right here";
        return std::to_wstring(int(d + .5)) + L" steps" + (dz > 5 ? L", above you" : dz < -5 ? L", below you" : L" away");
    }
    if (d < 24) return L"Right here";
    static const wchar_t *const compass[] = {L"south", L"southeast", L"east", L"northeast", L"north", L"northwest", L"west", L"southwest"};
    const int way = int(std::lround(std::atan2(dx, -dy) * 4. / 3.14159265358979) + 8) & 7;
    const int steps = d < 1000 ? int((d + 25) / 50) * 50 : int((d + 250) / 500) * 500;
    return L"About " + std::to_wstring((std::max)(50, steps)) + L" steps " + compass[way] + L" of you";
}

// ---- the talk menu ---------------------------------------------------------------------------------
void closeTalk() {
    talk.ui.open = false;
    talk.reopenBoard = false;
    talk.speaker = 0;
}
// belowGround (GuildBoardView.inl): the depths' and dungeons' papers, listed by the job desks.
void openJournal(GameController &g);
// Patch 712: a job of this hall that can be handed in now: done, or wanting goods the pack holds (they are
// handed over from the pack with the button, GuildBoardView.inl's handOver).
bool dueHere(GameController &g, const ServerUpdates::ScarPassage &j) {
    if (int(j.position[0]) != talk.townX || int(j.position[1]) != talk.townY) return false;
    if (state(j) & guild::NoticeReady) return true;
    return j.layer != guild::ScenarioLayer && daysLeft(j) == 255 && guild::noticeMaterial(j) >= 0 && remaining(j) > 0 &&
           carried(g, j) >= remaining(j);
}
// Patch 725: the guard or scout travelling on the traveler's coin (a guild contract's id, kept as a pet is).
Creature *hiredHand(GameController &g) {
    if (!g.m_player) return nullptr;
    for (const auto &entry : g.m_world.m_creatures) {
        Creature *c = entry.second;
        if (c && guild::contractedId(c->m_id) && c->m_entityData.hostilityType == HostilityPet &&
            c->m_entityData.ownerId == g.m_player->m_id) return c;
    }
    return nullptr;
}
void rebuild(GameController &g) {
    auto &ui = talk.ui;
    const long long town = townKey(talk.townX, talk.townY);
    ui.choices.clear();
    ui.extra = nullptr;
    ui.badge = nullptr;
    ui.strip = false;
    ui.speaker = talk.speaker;
    ui.glyphs = [](int glyph, float x, float y, float size) {
        if (glyph == 100) guild_emblem::draw(x, y, size, member() ? mine.rank : 0, member() ? 1.f : .5f);
        else pixel_art::draw(glyph, x, y, size);
    };
    if (member()) {
        const int r = mine.rank;
        ui.badge = [r](float x, float y, float size) { guild_emblem::draw(x, y, size, r); };
    }
    int notices = 0, deep = 0, ready = 0;
    auto it = boards.find(town);
    if (it != boards.end())
        for (const auto &p : it->second.papers) if (p.valid && p.e.layer) { ++notices; if (belowGround(p.e)) ++deep; }
    for (const auto &j : journal)
        if (dueHere(g, j)) ++ready;
    const int held = int(journal.size()) + int(rumors::investigations().size());
    auto add = [&](int id, const std::wstring &label, const std::wstring &note, bool primary = false, bool enabled = true) {
        dialog_menu::Choice c;
        c.id = id; c.label = label; c.note = note; c.primary = primary; c.enabled = enabled;
        ui.choices.push_back(c);
        return &ui.choices.back();
    };
    if (talk.page == PageOffer) {
        ui.strip = true;
        ui.body.clear();
        const int purse = g.m_player ? g.m_player->m_inventory.m_copperBalance : 0; // patch 739: the traveler's own coin
        if (talk.offer == 1) {
            const bool can = purse >= talk.fee;
            add(ChoiceAgree, L"Hire for " + guild::coinWords(talk.fee),
                (can ? L"You have " : L"You have only ") + guild::coinLabel(purse), true, can);
            add(ChoiceLeave, L"Not now", L"");
        } else if (talk.offer == 4) { // patch 731: the auctioneer asks the traveler on the bench for the next bid
            const bool can = purse >= talk.fee;
            add(ChoiceAgree, L"Bid " + guild::coinWords(talk.fee),
                (can ? L"You have " : L"You have only ") + guild::coinLabel(purse), true, can);
            add(ChoiceLeave, L"Sit this one out", L"");
        } else if (talk.offer == 3) { // patch 731: the crown's charge, offered from the throne
            add(ChoiceAgree, L"Accept the charge", guild::coinLabel(talk.fee) + L" from the treasury", true);
            add(ChoiceLeave, L"Not now", L"");
        } else {
            add(ChoiceAgree, L"Fight", L"", true);
            add(ChoiceLeave, L"Not yet", L"");
        }
        return;
    }
    auto paper = [&](int n, const Paper &p) {
        const unsigned s = state(p.e);
        std::wstring note = guild::coinLabel(guild::coin(reward(p.e)));
        if (s & guild::NoticeYours) note = (s & guild::NoticeReady) ? L"Ready" : L"Yours";
        else if (s & (guild::NoticeDoneToday | 64)) note = L"Seen to";
        else if (s & (guild::NoticeLocked | guild::NoticeUnsigned)) note = L"Closed";
        auto *c = add(ChoicePaper + n, guild::noticeTitle(p.e), note);
        c->icon = guild::noticePicture(p.e);
    };
#include "TavernChoices.inl"
    if (talk.page == PageBoard || talk.page == PageDepths) {
        const bool depths = talk.page == PageDepths;
        for (int n = 0; it != boards.end() && n < guild::NoticeCount; ++n) {
            const Paper &p = it->second.papers[n];
            if (!p.valid || !p.e.layer || (depths && !belowGround(p.e))) continue;
            paper(n, p);
        }
        if (depths) {
            ui.body = it == boards.end() ? L"" : deep ? L"" : L"Nothing wanted below ground today. The work out in the country hangs on the board.";
            if (ready) add(ChoiceHandIn, L"Hand in work", std::to_wstring(ready) + L" ready", true)->glyph = pixel_art::Pouch;
            add(ChoiceLeave, L"Close", L"")->glyph = pixel_art::Door;
        } else {
            ui.body = it == boards.end() ? L"" : notices ? L"" : L"Nothing posted at this hall today. The papers change at dawn.";
            add(ChoiceBack, L"Back", L"")->glyph = pixel_art::Door;
        }
        return;
    }
    ui.body.clear();
    if (talk.page == PageParty) {
        if (Creature *hand = hiredHand(g)) {
            const std::wstring name = widenString(std::string(hand->m_entityData.name));
            ui.body = name + L" travels on your coin. Send them back to their hall? The fee is not returned.";
            add(ChoicePart, L"Send " + name + L" home", L"")->glyph = pixel_art::Door;
            add(ChoiceBack, L"Keep them with you", L"", true)->glyph = pixel_art::Sword;
            return;
        }
        talk.page = talk.home;
    }
    if (talk.page == PageStanding) {
        ui.extra = [](float x, float y, float w, int pass) -> float {
            const float k = skin::K();
            const float H = 92.f * k;
            if (pass == 0) return H;
            const float cell = w / 5.f, size = 34.f * k;
            const int at = member() ? mine.rank : -1;
            for (int r = 0; r < 5; ++r) {
                const float cx = x + cell * (float(r) + .5f);
                if (pass == 1) {
                    if (r == at) skin::rounded(cx - size * .5f - 6.f * k, y, size + 12.f * k, size + 12.f * k, skin::kr(4),
                                               skin::rgba(.38f, .82f, .96f, .22f), skin::rgba(.38f, .82f, .96f, .10f));
                    guild_emblem::draw(cx - size * .5f, y + 6.f * k, size, r, r <= at || at < 0 ? 1.f : .45f);
                } else {
                    skin::text(guild_emblem::name(r), cx, y + size + 26.f * k, 9.f,
                               r == at ? skin::pal::gold : skin::pal::muted, 1, true, 2.f);
                    static const int at_[] = {0, 3, 8, 16, 30};
                    // Patch 725: the ranks this hall cannot give are marked (guild::rankCeiling).
                    const bool beyond = r > guild::rankCeiling(talk.townX, talk.townY) && r > at;
                    skin::text(beyond ? std::wstring(L"harder halls") : std::to_wstring(at_[r]) + L" jobs", cx, y + size + 39.f * k, 8.f,
                               skin::pal::label, 1, true, 2.f);
                }
            }
            // The way to the next rank.
            if (at >= 0 && at < 4) {
                const int lo = at == 0 ? 0 : guild::nextRankAt(at - 1), to = guild::nextRankAt(at);
                const float t = to > lo ? std::clamp(float(mine.done - lo) / float(to - lo), 0.f, 1.f) : 1.f;
                const skin::Rect bar{x + 8.f * k, y + H - 8.f * k, w - 16.f * k, 5.f * k};
                if (pass == 1) {
                    skin::rounded(bar, skin::kr(2), skin::rgba(.05f, .06f, .09f, .9f));
                    skin::rounded(skin::Rect{bar.x, bar.y, bar.w * t, bar.h}, skin::kr(2), skin::pal::gold, skin::rgba(.85f, .62f, .2f));
                }
            }
            return H;
        };
        add(ChoiceBack, L"Back", L"")->glyph = pixel_art::Door;
        return;
    }
    // The guild menu: the traveler's standing (emblem, rank, the way to the next one, the work in hand), then the
    // hall's quests, the traveler's own, handing in, the ranks.
    ui.extra = [held, ready](float x, float y, float w, int pass) -> float {
        const float k = skin::K();
        const float H = 46.f * k;
        if (pass == 0) return H;
        const int at = member() ? mine.rank : -1;
        const float size = 34.f * k;
        if (pass == 1) {
            skin::rounded(skin::Rect{x, y, w, H}, skin::kr(4), skin::rgba(.02f, .03f, .05f, .32f));
            skin::outline(skin::Rect{x, y, w, H}, skin::kr(4), skin::rgba(.55f, .70f, .90f, .22f));
            if (at >= 0) guild_emblem::draw(x + 8.f * k, y + 6.f * k, size, at);
            else pixel_art::draw(pixel_art::Crest, x + 8.f * k, y + 6.f * k, size, .55f);
            if (at >= 0 && at < 4) {
                const int lo = at == 0 ? 0 : guild::nextRankAt(at - 1), to = guild::nextRankAt(at);
                const float t = to > lo ? std::clamp(float(mine.done - lo) / float(to - lo), 0.f, 1.f) : 1.f;
                const skin::Rect bar{x + size + 18.f * k, y + H - 13.f * k, w * .42f, 5.f * k};
                skin::rounded(bar, skin::kr(2), skin::rgba(.05f, .06f, .09f, .8f));
                skin::rounded(skin::Rect{bar.x, bar.y, bar.w * t, bar.h}, skin::kr(2), skin::pal::gold, skin::rgba(.85f, .62f, .2f));
            }
        } else {
            const float tx = x + size + 18.f * k;
            if (at >= 0) {
                skin::text(std::wstring(guild_emblem::name(at)) + L" rank", tx, y + 17.f * k, 10.f, skin::pal::gold, 0, true, 2.f);
                // Patch 725: at the hall's ceiling the line says so in place of a count that will not move here.
                const bool capped = at < 4 && at >= guild::rankCeiling(talk.townX, talk.townY);
                const std::wstring done = capped ? std::wstring(L"The highest rank this hall can give") :
                    std::to_wstring(mine.done) + (mine.done == 1 ? L" job done" : L" jobs done") +
                    (at < 4 ? L", " + std::to_wstring((std::max)(0, guild::nextRankAt(at) - mine.done)) + L" to " + guild_emblem::name(at + 1) : L"");
                skin::text(done, tx, y + 29.f * k, 8.f, skin::pal::muted, 0, true, 2.f);
            } else {
                skin::text(L"Not on the guild roll", tx, y + 20.f * k, 10.f, skin::pal::muted, 0, true, 2.f);
                skin::text(L"Five ranks, from Copper to Mithril", tx, y + 33.f * k, 8.f, skin::pal::label, 0, true, 2.f);
            }
            const std::wstring hand = held ? std::to_wstring(held) + (held == 1 ? L" job in hand" : L" jobs in hand") : L"No work in hand";
            skin::text(hand, x + w - 10.f * k, y + 19.f * k, 9.f, skin::pal::ink, 2, true, 2.f);
            if (ready) skin::text(std::to_wstring(ready) + L" ready to hand in", x + w - 10.f * k, y + 33.f * k, 9.f, skin::pal::good, 2, true, 2.f);
        }
        return H;
    };
    if (!member()) add(ChoiceJoin, L"Join the guild", L"No fee", true)->glyph = pixel_art::Quill;
    add(ChoiceBoard, L"Quests at this hall", notices ? std::to_wstring(notices) + L" posted" : L"")->glyph = pixel_art::Scroll;
    add(ChoiceDepths, L"Dungeon quests", deep ? std::to_wstring(deep) + L" posted" : L"")->glyph = pixel_art::Lantern;
    add(ChoiceJournal, L"Your quests", held ? std::to_wstring(held) + L" in hand" : L"None yet")->glyph = pixel_art::Chart;
    add(ChoiceHandIn, L"Hand in work", ready ? std::to_wstring(ready) + L" ready" : L"", ready > 0)->glyph = pixel_art::Pouch;
    add(ChoiceStanding, L"Rank and standing", member() ? std::wstring(guild_emblem::name(mine.rank)) : L"Not on the roll")->glyph = 100;
    if (Creature *hand = hiredHand(g))
        add(ChoiceParty, L"Your hired hand", widenString(std::string(hand->m_entityData.name)))->glyph = pixel_art::Sword;
    add(ChoiceLeave, L"Close", L"")->glyph = pixel_art::Door;
}
void choose(GameController &g, int id) {
    holdSpeaker(g);
    switch (id) {
    case ChoiceRoll:
    case ChoiceBank:
        if(talk.diceHost && !talk.match.side)talk.match.move(id==ChoiceBank,GetTickCount64());
        break;
    case ChoiceAgain:
        if(talk.diceHost && talk.match.winner>=0) {
            talk.match.start(talk.match.state^unsigned(GetTickCount64()));
            talk.ui.hovered=0;
        }
        break;
    case ChoiceAgree: // patch 725: the answer goes to the one who made the offer
        sendMenu(g, talk.offer == 1 ? guild::MenuHire : talk.offer == 3 ? guild::MenuRoyal : talk.offer == 4 ? guild::MenuBid : guild::MenuDuel, 1, talk.slot);
        closeTalk();
        break;
    case ChoiceParty: talk.page = PageParty; talk.ui.hovered = 1; break;
    case ChoicePart: sendMenu(g, guild::MenuDismiss, 0, talk.slot); talk.page = talk.home; talk.ui.hovered = 0; break;
    case ChoiceWork: sendMenu(g, member() ? guild::MenuHandIn : guild::MenuJoin, 0, talk.slot); break; // old id, unused
    case ChoiceJoin: sendMenu(g, guild::MenuJoin, 0, talk.slot); break;
    case ChoiceDepths: sendMenu(g, guild::MenuBoard, 0, talk.slot); talk.page = PageDepths; talk.ui.hovered = 0; wall.hovered = -1; break;
    case ChoiceBoard: sendMenu(g, guild::MenuBoard, 0, talk.slot); talk.page = PageBoard; talk.ui.hovered = 0; wall.hovered = -1; break;
    case ChoiceJournal: closeTalk(); openJournal(g); break;
    case ChoiceHandIn:
        // Patch 712: goods the hall's jobs still want go over from the pack first, then the pay is asked for.
        for (const auto &j : journal)
            if (dueHere(g, j) && !(state(j) & guild::NoticeReady)) handOver(g, j);
        sendMenu(g, guild::MenuHandIn, 0, talk.slot);
        break;
    case ChoiceStanding: sendMenu(g, guild::MenuStanding, 0, talk.slot); talk.page = PageStanding; talk.ui.hovered = 0; break;
    case ChoiceBack: talk.page = talk.home; talk.ui.hovered = 0; break;
    case ChoiceLeave:
        if (talk.page == PageOffer && talk.offer == 4) sendMenu(g, guild::MenuBid, 0, talk.slot); // patch 731: sitting the lot out
        closeTalk(); break;
    default:
        if (id >= ChoicePaper && id < ChoicePaper + guild::NoticeCount && g.m_player) {
            card.open = true; card.id = {-1, -1, -1}; card.town = townKey(talk.townX, talk.townY);
            card.slot = id - ChoicePaper; card.at = g.m_player->m_entityData.position; card.openedAt = GetTickCount64();
            card.viaMenu = true; card.speaker = talk.slot; card.offer = false; card.fromWall = false;
            talk.ui.open = false; talk.reopenBoard = true; talk.back = talk.page;
        }
        break;
    }
}

// ---- the quest wall (2.2.226) ----------------------------------------------------------------------
// The player: the quest list "should be a full inventory-sized job-poster-wall pop-up with an icon and name per quest";
// "clicking a quest shows full details"; "the same window serves the poster board, the guild receptionist and the
// guild keeper". Every paper is a poster pinned to a corkboard under the hall's banner: the subject's model, the
// job's name, its difficulty and what it pays (or that it is yours, seen to or closed). A poster opens its notice
// card (drawCard); the card's Back returns here. Source 0 is the board out in the street (wall.open), 1 the clerk's
// list of the hall's quests (PageBoard), 2 a job desk's work below ground (PageDepths).
int wallSource() {
    if (wall.open) return 0;
    if (talk.ui.open && (talk.page == PageBoard || talk.page == PageDepths)) return talk.page == PageDepths ? 2 : 1;
    return -1;
}
bool wallShows(int source, const Paper &p) {
    if (!p.valid || !p.e.layer) return false;
    if (source == 0) return onBoard(&p);
    if (source == 2) return belowGround(p.e);
    return true;
}
int wallReady(GameController &g) {
    int ready = 0;
    for (const auto &j : journal)
        if (dueHere(g, j)) ++ready;
    return ready;
}
void wallClose(GameController &g, int source) {
    if (source == 0) wall.open = false;
    else if (talk.home == PageMain) choose(g, ChoiceBack);
    else closeTalk();
}
void wallPick(GameController &g, int source, int slot) {
    if (source == 0) openFromWall(slot);
    else choose(g, ChoicePaper + slot);
}
void drawWall(GameController &g, int source) {
    const long long town = source == 0 ? wall.town : townKey(talk.townX, talk.townY);
    auto it = boards.find(town);
    wall.count = 0;
    for (int n = 0; it != boards.end() && n < guild::NoticeCount; ++n)
        if (wallShows(source, it->second.papers[n])) wall.slots[wall.count++] = n;
    bool lit = false;
    for (int i = 0; i < wall.count; ++i) lit = lit || wall.slots[i] == wall.hovered;
    if (!lit) wall.hovered = wall.count ? wall.slots[0] : -1;
    if (talk.ui.speaker && source) { dialog_menu::listening().speaker = talk.ui.speaker; dialog_menu::listening().at = GetTickCount64(); }
    auto &st = skin::state();
    const float keepAlpha = st.alpha, keepK = st.k;
    skin::useEngine(g.m_engine);
    st.k = (std::min)(st.k, (std::max)(.55f, (float(g.m_windowHeight) - 16.f) / 500.f));
    const float k = st.k;
    const float W = (std::min)(700.f * k, float(g.m_windowWidth) - 24.f);
    const float pad = 16.f * k, headerH = 46.f * k, gap = 14.f * k, footH = 30.f * k;
    constexpr int Columns = 3, Rows = 2;
    const float corkIn = 14.f * k;
    const float cellW = std::floor((W - 2 * pad - 2 * corkIn - gap * float(Columns - 1)) / float(Columns));
    const float cellH = std::floor(cellW * .80f);
    const float corkH = 2 * corkIn + cellH * float(Rows) + gap * float(Rows - 1);
    const float H = headerH + 12.f * k + corkH + 12.f * k + footH + pad;
    const float x = std::floor((float(g.m_windowWidth) - W) * .5f), y = std::floor((std::max)(8.f, (float(g.m_windowHeight) - H) * .45f));
    wall.box = skin::Rect{x, y, W, H};
    skin::card(wall.box, 0, 4);
    // The banner: the street board's weathered wood, the clerk's guild blue with the crest, a job desk's violet.
    const float b = float(skin::kr(1.5f));
    const skin::Color tint = source == 0 ? skin::rgba(.42f, .28f, .15f, .84f) : source == 1 ? skin::rgba(.16f, .30f, .62f, .84f) : skin::rgba(.30f, .18f, .46f, .84f);
    const float titleX = pixel_art::banner(skin::Rect{x + b, y + b, W - 2 * b, headerH - b}, tint,
                                           source == 0 ? pixel_art::Scroll : source == 1 ? pixel_art::Crest : pixel_art::Lantern);
    if (member()) guild_emblem::draw(x + W - pad - (headerH - 16.f * k), y + 8.f * k, headerH - 16.f * k, mine.rank);
    // The corkboard.
    const skin::Rect cork{x + pad, y + headerH + 12.f * k, W - 2 * pad, corkH};
    skin::rounded(cork, skin::kr(4), skin::rgba(.46f, .32f, .19f, .40f), skin::rgba(.34f, .23f, .13f, .40f));
    skin::outline(cork, skin::kr(4), skin::rgba(.80f, .62f, .40f, .30f));
    // The pointer lights the poster under it once it moves (the keys move the light otherwise).
    const auto pointer = g.m_engine->getPointer();
    const bool moved = std::fabs(float(pointer[0]) - wall.pointerX) > .5f || std::fabs(float(pointer[1]) - wall.pointerY) > .5f;
    wall.pointerX = float(pointer[0]); wall.pointerY = float(pointer[1]);
    const auto now = GetTickCount64();
    struct Poster { skin::Rect r; const Paper *p; int slot; bool lit; };
    std::vector<Poster> posters;
    for (int i = 0; i < Columns * Rows; ++i) {
        const int col = i % Columns, row = i / Columns;
        skin::Rect r{cork.x + corkIn + float(col) * (cellW + gap), cork.y + corkIn + float(row) * (cellH + gap), cellW, cellH};
        if (i >= wall.count) {
            // An empty place: the paler patch and pinhole an old paper left.
            skin::rounded(r, skin::kr(3), skin::rgba(.62f, .48f, .32f, .16f));
            skin::rounded(r.cx() - 2.f * k, r.y + 5.f * k, 4.f * k, 4.f * k, skin::kr(2), skin::rgba(.10f, .07f, .04f, .40f));
            if (i < guild::NoticeCount) wall.cells[i] = skin::Rect{};
            continue;
        }
        wall.cells[i] = r;
        const Paper &p = it->second.papers[wall.slots[i]];
        if (moved && inside(g, r.x, r.y, r.w, r.h)) wall.hovered = wall.slots[i];
        posters.push_back({r, &p, wall.slots[i], false});
    }
    for (auto &q : posters) {
        q.lit = q.slot == wall.hovered;
        const unsigned s = state(q.p->e);
        // Each paper hangs a little off true, by its slot; the lit one lifts toward the reader.
        const float sway = (float(int((q.slot * 7 + 3) % 5)) - 2.f) * 1.5f * k;
        skin::Rect r = q.r;
        r.y += sway - (q.lit ? 4.f * k : 0.f);
        q.r = r;
        const bool yours = (s & guild::NoticeYours) != 0, spent = (s & (guild::NoticeDoneToday | 64)) != 0;
        skin::Color top = skin::rgba(.94f, .89f, .75f, .92f), low = skin::rgba(.86f, .79f, .62f, .92f);
        if (yours) { top = skin::rgba(.88f, .93f, .80f, .92f); low = skin::rgba(.78f, .85f, .68f, .92f); }
        else if (spent) { top = skin::rgba(.74f, .71f, .64f, .82f); low = skin::rgba(.64f, .61f, .55f, .82f); }
        skin::rounded(r.x + 2.f * k, r.y + 4.f * k, r.w, r.h, skin::kr(3), skin::rgba(0, 0, 0, q.lit ? .34f : .24f));
        skin::rounded(r, skin::kr(3), top, low);
        skin::outline(r, skin::kr(3), q.lit ? skin::rgba(.86f, .97f, 1.f) : skin::rgba(.30f, .20f, .10f, .55f));
        if (q.lit) skin::outline(skin::grow(r, 1.f * k), skin::kr(4), skin::rgba(.38f, .82f, .96f, .55f));
        // The pin: brass, red for hard work.
        const bool hard = (s & guild::NoticeHard) != 0;
        skin::rounded(r.cx() - 4.f * k, r.y - 3.f * k, 8.f * k, 8.f * k, skin::kr(4),
                      hard ? skin::rgba(.90f, .30f, .24f) : skin::rgba(.95f, .78f, .36f), hard ? skin::rgba(.62f, .14f, .12f) : skin::rgba(.70f, .50f, .20f));
        // The picture's frame, a rule under the name, the difficulty marks at the foot.
        const skin::Rect frame{r.x + 10.f * k, r.y + 10.f * k, r.w - 20.f * k, r.h * .50f};
        skin::rounded(frame, skin::kr(3), skin::rgba(.30f, .22f, .14f, .14f));
        const int marks = difficulty(q.p->e);
        for (int m = 0; m < 3; ++m)
            skin::rounded(r.x + 10.f * k + float(m) * 12.f * k, r.b() - 17.f * k, 8.f * k, 8.f * k, skin::kr(2),
                          m < marks ? skin::rgba(.80f, .30f, .20f) : skin::rgba(.40f, .32f, .24f, .35f));
        // A taken paper carries the guild's red seal; finished work a gold one.
        if (yours) {
            const bool ready = (s & guild::NoticeReady) != 0;
            skin::rounded(r.x + r.w - 26.f * k, r.y + 8.f * k, 16.f * k, 16.f * k, skin::kr(8),
                          ready ? skin::rgba(.96f, .80f, .30f) : skin::rgba(.78f, .16f, .14f), ready ? skin::rgba(.80f, .58f, .16f) : skin::rgba(.56f, .08f, .08f));
        }
    }
    // The foot: the count or why the wall is bare, and the buttons.
    const float footY = cork.b() + 12.f * k;
    const int ready = source == 2 ? wallReady(g) : 0;
    wall.close = skin::Rect{x + W - pad - 100.f * k, footY, 100.f * k, footH};
    wall.hand = ready ? skin::Rect{wall.close.x - 10.f * k - 132.f * k, footY, 132.f * k, footH} : skin::Rect{};
    skin::button(wall.close, inside(g, wall.close.x, wall.close.y, wall.close.w, wall.close.h), false, false);
    if (ready) skin::button(wall.hand, inside(g, wall.hand.x, wall.hand.y, wall.hand.w, wall.hand.h), false, true);
    skin::flush(true, true);
    // Text.
    {
        std::wstring title, under;
        const std::wstring townWords = townName(g, town);
        if (source == 0) { title = L"Notice Board"; under = townWords.empty() ? L"Hall and dungeon quests" : townWords; }
        else if (source == 1) { title = L"Quests at this hall"; under = talk.ui.subtitle; }
        else { title = L"Dungeon quests"; under = talk.ui.subtitle; }
        skin::text(title, titleX, y + 21.f * k, 12.f, skin::pal::ink, 0, true, 2.f);
        if (!under.empty()) skin::text(under, titleX, y + 36.f * k, 9.f, skin::rgba(1.f, .88f, .58f), 0, true, 2.f);
    }
    const skin::Color ink = skin::rgba(.20f, .13f, .08f), faint = skin::rgba(.36f, .27f, .18f);
    for (const auto &q : posters) {
        const unsigned s = state(q.p->e);
        const auto name = dialog_menu::wrapText(guild::noticeTitle(q.p->e), 10.f, q.r.w - 16.f * k, 2);
        const float nameTop = q.r.y + 10.f * k + q.r.h * .50f + 15.f * k;
        for (size_t i = 0; i < name.size(); ++i) skin::text(name[i], q.r.cx(), nameTop + float(i) * 13.f * k, 10.f, ink, 1, true, 0.f);
        std::wstring note = guild::coinLabel(guild::coin(reward(q.p->e)));
        skin::Color noteInk = skin::rgba(.55f, .36f, .06f);
        if (s & guild::NoticeYours) { note = (s & guild::NoticeReady) ? L"Ready" : L"Yours"; noteInk = skin::rgba(.16f, .42f, .14f); }
        else if (s & (guild::NoticeDoneToday | 64)) { note = L"Seen to"; noteInk = faint; }
        else if (s & (guild::NoticeLocked | guild::NoticeUnsigned)) { note = L"Closed"; noteInk = skin::rgba(.58f, .14f, .10f); }
        skin::text(note, q.r.x + q.r.w - 10.f * k, q.r.b() - 9.f * k, 9.f, noteInk, 2, true, 0.f);
    }
    if (!wall.count) {
        const wchar_t *bare = it == boards.end() ? L"Reading the papers..." :
                              source == 2 ? L"Nothing wanted below ground today. The work out in the country hangs on the board." :
                              L"Nothing posted today. The papers change at dawn.";
        skin::text(bare, cork.cx(), cork.cy() + 4.f * k, 10.f, skin::pal::muted, 1, true, 2.f);
    } else {
        skin::text(std::to_wstring(wall.count) + (wall.count == 1 ? L" job posted" : L" jobs posted"), x + pad, footY + 12.f * k, 10.f, skin::pal::ink, 0, true, 2.f);
        skin::text(L"Pick a poster to read it in full", x + pad, footY + 26.f * k, 8.f, skin::pal::muted, 0, true, 2.f);
    }
    const wchar_t *closeWord = source && talk.home == PageMain ? L"Back" : L"Close";
    skin::text(gamepad::hint(std::wstring(closeWord) + L"  Esc", std::wstring(closeWord) + L"  B"), wall.close.cx(), wall.close.cy() + 4.f * k, 10.f, skin::pal::ink, 1, true, 2.f);
    if (ready) skin::text(L"Hand in work (" + std::to_wstring(ready) + L")", wall.hand.cx(), wall.hand.cy() + 4.f * k, 10.f, skin::pal::ink, 1, true, 2.f);
    st.alpha = keepAlpha; st.k = keepK;
    // The subjects' own models, in their frames; the lit one turns.
    bool cleared = false;
    for (const auto &q : posters) {
        // 2.2.228: a poster about a creature (a bounty's quarry, a named foe, someone to bring home) shows it.
        {
            const float frameH = q.r.h * .50f;
            if (drawSubject(g, q.p->e, q.r.x + 10.f * k, q.r.y + 10.f * k, q.r.w - 20.f * k, frameH,
                            q.lit ? subjectYaw(now) : 20.f)) { cleared = false; continue; }
        }
        const Item picture = guild::noticePicture(q.p->e);
        if (picture.category == ItemCategoryNone) continue;
        if (!cleared) {
            cleared = true;
            g.m_device->Clear(0, 0, D3DCLEAR_ZBUFFER, 0xffffffff, 1.0f, 0);
            g.m_shader->apply();
            g.m_shader->setLight(plasma::Vector<4, float>(1, 1, 1, 1), plasma::Vector<4, float>(.2f, .3f, .4f, 1),
                                 plasma::Vector<3, float>(.5f, .4f, -.6f).normalized(), plasma::Vector<4, float>(.4f, .4f, .4f, 1));
            plasma::Vector<4, float> lights[16]; plasma::Vector<3, float> colours[16];
            for (int i = 0; i < 16; ++i) { lights[i] = {0, 0, 0, 0}; colours[i] = {0, 0, 0}; }
            g.m_shader->setPointLights(lights, colours);
            g.m_shader->setMaterialColor({1, 1, 1, 1});
        }
        const float frameH = q.r.h * .50f;
        const float spin = q.lit ? float(now % 12000) * .03f : 20.f;
        g.drawItem(q.r.cx(), q.r.y + 10.f * k + frameH * .5f, plasma::Vector<3, float>(-110.f, 0.f, spin), .036f * k * (frameH / (64.f * k)) * .85f, &picture, 0.f);
    }
}
// Keys on the wall: the arrows walk the posters, Enter or the interact key reads the lit one, Esc goes back.
bool wallKey(GameController &g, int source, unsigned char k) {
    const unsigned long long opened = source == 0 ? wall.openedAt : talk.ui.openedAt;
    if (GetTickCount64() - opened < 250) return true;
    if (k == VK_ESCAPE) { wallClose(g, source); return true; }
    if (!wall.count) return true;
    int at = 0;
    for (int i = 0; i < wall.count; ++i) if (wall.slots[i] == wall.hovered) at = i;
    if (k == VK_LEFT) at = (at + wall.count - 1) % wall.count;
    else if (k == VK_RIGHT) at = (at + 1) % wall.count;
    else if (k == VK_UP) at = at >= 3 ? at - 3 : at;
    else if (k == VK_DOWN) at = at + 3 < wall.count ? at + 3 : at;
    else if (k >= '1' && k <= '0' + guild::NoticeCount) { const int i = k - '1'; if (i < wall.count) wallPick(g, source, wall.slots[i]); return true; }
    else if (k == VK_RETURN || int(k) == controls::binding("interact")) { wallPick(g, source, wall.slots[at]); return true; }
    wall.hovered = wall.slots[at];
    return true;
}
bool wallClick(GameController &g, int source) {
    for (int i = 0; i < wall.count && i < guild::NoticeCount; ++i) {
        const auto &r = wall.cells[i];
        if (r.ok() && inside(g, r.x, r.y, r.w, r.h)) { wallPick(g, source, wall.slots[i]); return true; }
    }
    if (inside(g, wall.close.x, wall.close.y, wall.close.w, wall.close.h)) { wallClose(g, source); return true; }
    if (wall.hand.ok() && inside(g, wall.hand.x, wall.hand.y, wall.hand.w, wall.hand.h)) { choose(g, ChoiceHandIn); return true; }
    if (!inside(g, wall.box.x, wall.box.y, wall.box.w, wall.box.h)) { if (source == 1) closeTalk(); else wallClose(g, source); }
    return true;
}

// ---- the journal -----------------------------------------------------------------------------------
int journalCount();
bool fieldGuideEvent(GameController &g,const char *action) {
    return g.m_player && nova::fire(nova::FieldRecord,0,{&g.m_world,g.m_player,nullptr,&g},{{"record",action}})!=0;
}
bool enterFieldGuide(GameController &g) {
    if (!fieldGuideEvent(g,"field-guide-open")) return false;
    book.fieldActive=true;
    book.checkFieldAt=GetTickCount64()+500;
    book.open=false;
    return true;
}
void openJournal(GameController &g) {
    book.fieldActive=false;book.story={};book.storyCount=0;book.past={};
    book.storyEpoch=g.m_travelerEpoch.load();
    rumors::followedCount(g,book.storyCount);
    fieldGuideEvent(g,"field-guide-close");
    // Patch 724 (the player: "Remove the field guide, Idk why you added that back in"): the quest pack offers its
    // field guide wherever a server keeps the traveler's records, which a hosted game (patch 722) is, so the
    // journal grew its "Field guide" button and Tab key again there. The journal no longer offers it.
    book.hasFieldGuide=false;
    book.open = true; book.confirm = false; book.openedAt = book.askedAt = GetTickCount64();
    if (book.selected >= journalCount()) book.selected = 0;
    sendMenu(g, guild::MenuJournal, 0, plasma::Vector<3, int>(-1, -1, -1));
}
// 2.2.16: the journal lists the guild's work (the host's passages) and then the leads the traveler chose to
// look into (TownRumorsView.inl). It is the glass card under the guild banner; its fields stand on a grid
// (labels in one column, values in the next) and wrap instead of being cut short.
int journalCount() { return int(journal.size() + rumors::investigations().size()); }
const rumors::Investigation *leadAt(int i) {
    const auto &all = rumors::investigations();
    const int at = i - int(journal.size());
    return at >= 0 && at < int(all.size()) ? &all[size_t(at)] : nullptr;
}
guild::journal_page::Mark journalMark(int i) {
    if(i>=0 && i<int(journal.size()))return guild::journal_page::notice(journal[size_t(i)]);
    if(const auto *l=leadAt(i))return {{l->x,l->y,l->day},0x524d0000u|unsigned(l->kind)};
    return {};
}
void readStory(GameController &g,int index,bool place) {
    if(book.storyEpoch!=g.m_travelerEpoch.load() || index<0 || index>=book.storyCount)return;
    rumors::Followed page;
    auto &m=book.story;m={};m.open=true;m.openedAt=GetTickCount64();m.style=4;m.banner=true;
    m.picture=pixel_art::Scroll;m.tint=skin::rgba(.16f,.30f,.62f,.84f);book.storyAt=index;
    auto choice=[&](int id,const std::wstring &label,bool enabled=true) {
        dialog_menu::Choice row;row.id=id;row.label=label;row.enabled=enabled;m.choices.push_back(std::move(row));
    };
    if(!rumors::followedAt(g,index,page)) {
        m.title=L"Followed stories";m.body=L"This page could not be read.";
    } else {
        const auto &lead=page.lead;
        m.title=lead.title.empty()?L"A story from the road":lead.title;
        m.subtitle=L"Followed stories   "+std::to_wstring(index+1)+L" / "+std::to_wstring(book.storyCount);
        const auto teller=lead.from.empty()?std::wstring(L"A townsperson"):lead.from;
        if(place) {
            m.body=L"Heard on day "+std::to_wstring(lead.day)+L". Found on day "+std::to_wstring(page.arrived)+L". "+
                   fromYou(g,page.landmark[0],page.landmark[1])+L".";
            choice(3,L"Read the original story");
        } else {
            m.body=teller+L"\n"+lead.told;
            choice(4,L"Where I found it");
        }
    }
    if(index>0)choice(1,L"Previous story");
    if(index+1<book.storyCount)choice(2,L"Next story");
    choice(5,L"Back to the journal");
}
void storyChoice(GameController &g,int choice) {
    if(choice==-1)return;
    if(book.storyEpoch!=g.m_travelerEpoch.load() || choice==-2 || choice==5){book.story={};return;}
    if(choice==1 || choice==2)readStory(g,book.storyAt+(choice==1?-1:1),false);
    if(choice==3 || choice==4)readStory(g,book.storyAt,choice==4);
}
void drawJournal(GameController &g) {
    if(book.storyEpoch!=g.m_travelerEpoch.load()){book.open=false;book.story={};return;}
    if(book.story.open){dialog_menu::draw(g,book.story);return;}
    const auto now = GetTickCount64();
    if (now - book.askedAt > 5000) { book.askedAt = now; sendMenu(g, guild::MenuJournal, 0, plasma::Vector<3, int>(-1, -1, -1)); }
    if (book.confirm && now - book.confirmAt > 4000) book.confirm = false;
    auto &st = skin::state();
    const float keepAlpha = st.alpha, keepK = st.k;
    skin::useEngine(g.m_engine);
    const float k = st.k;
    const int n = journalCount();
    const auto panel = alpha_layout::journal(float(g.m_windowWidth),float(g.m_windowHeight),k,n,ui_style::vanilla());
    const float W = panel.width, H = panel.height;
    const float pad = 14.f * k, headerH = 46.f * k, rowH = 46.f * k;
    const float listW = (std::min)(250.f * k, W * .38f);
    const float x = std::floor((float(g.m_windowWidth) - W) * .5f), y = std::floor((std::max)(12.f, (float(g.m_windowHeight) - H) * .45f));
    book.box = skin::Rect{x, y, W, H};
    skin::card(book.box, 0, 4);
    const float b = float(skin::kr(1.5f));
    const float titleX = pixel_art::banner(skin::Rect{x + b, y + b, W - 2 * b, headerH - b}, skin::rgba(.16f, .30f, .62f, .84f), pixel_art::Scroll);
    if (member()) guild_emblem::draw(x + W - pad - (headerH - 16.f * k), y + 8.f * k, headerH - 16.f * k, mine.rank);
    const float badge=member()?headerH:0.f;
    book.past={};
    if(book.storyCount>0 && W>320.f*k) {
        book.past={x+W-pad-badge-96.f*k,y+8.f*k,96.f*k,headerH-16.f*k};
        skin::button(book.past,inside(g,book.past.x,book.past.y,book.past.w,book.past.h),false,false);
    }
    if (book.selected >= n) book.selected = n ? n - 1 : 0;
    book.rows.assign(size_t(n), skin::Rect{});
    const float listTop = y + headerH + 12.f * k;
    const float listBottom=y+H-pad-48.f*k,navH=25.f*k;
    book.slice=guild::journal_page::fit(n,book.selected,listBottom-listTop,rowH+6.f*k,navH);
    book.previousList={};book.nextList={};
    if(book.slice.paged) {
        const float navW=(listW-6.f*k)*.5f;
        book.previousList={x+pad,listBottom-navH,navW,navH};
        book.nextList={x+pad+navW+6.f*k,listBottom-navH,navW,navH};
        skin::button(book.previousList,book.slice.first>0 && inside(g,book.previousList.x,book.previousList.y,navW,navH),false,false);
        skin::button(book.nextList,book.slice.end<n && inside(g,book.nextList.x,book.nextList.y,navW,navH),false,false);
    }
    book.drawn=journalMark(book.selected);
    if(book.confirm && !(book.consent==book.drawn))book.confirm=false;
    for (int i=book.slice.first;i<book.slice.end;++i) {
        const skin::Rect r{x + pad, listTop + float(i-book.slice.first) * (rowH + 6.f * k), listW, rowH};
        book.rows[size_t(i)] = r;
        const bool over = inside(g, r.x, r.y, r.w, r.h);
        skin::button(r, over || i == book.selected, false, false);
        if (i == book.selected) skin::fill(r.x + 3.f * k, r.y + 6.f * k, float(skin::kr(3)), r.h - 12.f * k, skin::pal::accent);
        const skin::Rect w{r.x + 9.f * k, r.y + 5.f * k, rowH - 10.f * k, rowH - 10.f * k};
        skin::well(w, false, 0, false);
        if (leadAt(i)) pixel_art::draw(pixel_art::Lens, w.x + 5.f * k, w.y + 5.f * k, w.w - 10.f * k);
    }
    const float detailX = x + panel.detailInset, detailW = x + W - pad - detailX;
    const float well = 64.f * k;
    const bool any = n > 0;
    const ServerUpdates::ScarPassage *sel = any && book.selected < int(journal.size()) ? &journal[size_t(book.selected)] : nullptr;
    const rumors::Investigation *lead = any ? leadAt(book.selected) : nullptr;
    const skin::Rect pictureWell{detailX, listTop, well, well};
    if (sel || lead) skin::well(pictureWell, false, 0, false);
    if (lead) pixel_art::draw(pixel_art::Lens, pictureWell.x + 10.f * k, pictureWell.y + 10.f * k, well - 20.f * k);
    // Buttons.
    const float bh = 26.f * k;
    book.close = skin::Rect{x + W - pad - 96.f * k, y + H - pad - bh, 96.f * k, bh};
    book.abandon = (sel || lead) ? skin::Rect{book.close.x - 10.f * k - 150.f * k, book.close.y, 150.f * k, bh} : skin::Rect{};
    const float room=(book.abandon.ok()?book.abandon.x:book.close.x)-(x+pad)-6.f*k;
    book.field = book.hasFieldGuide && room>=78.f*k ?
        skin::Rect{x+pad,book.close.y,(std::min)(116.f*k,room),bh} : skin::Rect{};
    if(book.field.ok()) skin::button(book.field,inside(g,book.field.x,book.field.y,book.field.w,book.field.h),false,false);
    skin::button(book.close, inside(g, book.close.x, book.close.y, book.close.w, book.close.h), false, false);
    if (sel || lead) {
        const bool over = inside(g, book.abandon.x, book.abandon.y, book.abandon.w, book.abandon.h);
        skin::button(book.abandon, over, false, false);
        if (book.confirm) skin::rounded(skin::inset(book.abandon, 2.f * k), skin::kr(3), skin::rgba(.70f, .18f, .14f, .55f), skin::rgba(.50f, .10f, .08f, .55f));
    }
    skin::divider(x + pad, y + H - pad - bh - 10.f * k, W - 2 * pad);
    skin::flush(true, true);
    // Text.
    if(book.past.ok())skin::text(L"Past leads",book.past.cx(),book.past.cy()+4.f*k,9.f,skin::pal::ink,1,true,2.f);
    skin::text(L"Guild jobs", titleX, y + 21.f * k, 12.f, skin::pal::ink, 0, true, 2.f); // 2.2.222: named as on the menu bar and in Controls
    std::wstring standingLine = member() ? std::wstring(guild_emblem::name(mine.rank)) + L" rank, " + std::to_wstring(mine.done) +
                                               (mine.done == 1 ? L" job done" : L" jobs done") : L"Not on the guild roll";
    const float titleRoom = (book.past.ok() ? book.past.x : x + W - pad - badge) - titleX - 8.f*k;
    skin::text(standingLine, titleX, y + 36.f * k, skin::fitSize(standingLine,9.f,titleRoom), member() ? skin::rgba(1.f, .88f, .58f) : skin::pal::muted, 0, true, 2.f);
    if(book.slice.paged) {
        skin::text(L"Previous",book.previousList.cx(),book.previousList.cy()+3.f*k,8.f,skin::pal::muted,1,true,2.f);
        skin::text(L"Next",book.nextList.cx(),book.nextList.cy()+3.f*k,8.f,skin::pal::muted,1,true,2.f);
    }
    for (int i=book.slice.first;i<book.slice.end;++i) {
        const auto &r = book.rows[size_t(i)];
        const float tx = r.x + rowH + 2.f * k;
        std::wstring t, sub;
        skin::Color subColour = skin::pal::muted;
        if (const auto *l = leadAt(i)) {
            t = l->title;
            sub = L"A lead: " + l->from;
            subColour = skin::rgba(.80f, .72f, 1.f);
        } else {
            const auto &e = journal[size_t(i)];
            const unsigned s = state(e);
            t = guild::noticeTitle(e);
            const int need = needed(e), left = remaining(e);
            // Patch 750: a goods job counts what the pack holds ("1 of 2 gathered"), green once it holds enough.
            const bool goods = guild::noticeMaterial(e) >= 0;
            sub = (s & guild::NoticeReady) ? L"Ready to hand in" : goods ? gatheredWords(g, e) :
                  std::to_wstring((std::max)(0, need - left)) + L" of " + std::to_wstring(need) + L" done";
            if ((s & guild::NoticeReady) || (goods && left > 0 && carried(g, e) >= left)) subColour = skin::pal::good;
        }
        // Two lines for a long title rather than a cut one.
        const auto titleLines = dialog_menu::wrapText(t, 10.f, r.r() - tx - 8.f * k, 2);
        if (titleLines.size() > 1) {
            skin::text(titleLines[0], tx, r.y + 14.f * k, 9.f, skin::pal::ink, 0, true, 2.f);
            skin::text(titleLines[1], tx, r.y + 26.f * k, 9.f, skin::pal::ink, 0, true, 2.f);
            skin::text(sub, tx, r.y + 39.f * k, 8.f, subColour, 0, true, 2.f);
        } else {
            skin::text(titleLines.empty() ? t : titleLines[0], tx, r.y + 18.f * k, 10.f, skin::pal::ink, 0, true, 2.f);
            skin::text(sub, tx, r.y + 34.f * k, 9.f, subColour, 0, true, 2.f);
        }
    }
    // The detail: labels in their column, values wrapping in the next.
    const float labelW = (std::max)({skin::textWidth(L"PROGRESS", 9.f), skin::textWidth(L"REWARD", 9.f), skin::textWidth(L"BRING TO", 9.f)}) + 16.f * k;
    const float valueX = detailX + labelW, valueW = x + W - pad - valueX;
    float row = listTop + well + 24.f * k;
    auto field = [&](const wchar_t *name, const std::wstring &value, const skin::Color &c) {
        const auto lines = dialog_menu::wrapText(value, 10.f, valueW, 3);
        if (name && *name) skin::text(name, detailX, row, 9.f, skin::pal::label, 0, true, 2.f);
        for (size_t i = 0; i < lines.size(); ++i) skin::text(lines[i], valueX, row + float(i) * 14.f * k, 10.f, c, 0, true, 2.f);
        row += float((std::max)(size_t(1), lines.size())) * 14.f * k + 7.f * k;
    };
    auto heading = [&](const std::wstring &title, const std::wstring &under) {
        const float tx = detailX + well + 12.f * k, tw = x + W - pad - tx;
        const auto lines = dialog_menu::wrapText(title, 12.f, tw, 2);
        for (size_t i = 0; i < lines.size(); ++i) skin::text(lines[i], tx, listTop + 18.f * k + float(i) * 16.f * k, 12.f, skin::pal::ink, 0, true, 2.f);
        const auto sub=dialog_menu::wrapText(under,9.f,tw,2);
        for(size_t i=0;i<sub.size();++i)
            skin::text(sub[i],tx,listTop+(22.f+float(lines.size())*16.f+float(i)*12.f)*k,9.f,skin::pal::muted,0,true,2.f);
    };
    if (!sel && !lead) {
        const float baseline = listTop + (ui_style::vanilla() ? 32.f : 60.f)*k;
        auto line = [&](const std::wstring &t,float dy,float size,skin::Color ink) {
            skin::text(t, detailX + detailW*.5f, baseline + dy*k, skin::fitSize(t,size,detailW-12.f*k), ink, 1, true, 2.f);
        };
        line(L"Nothing in hand.",0.f,11.f,skin::pal::ink);
        line(L"Notices hang on the board in every guild hall,",20.f,9.f,skin::pal::muted);
        line(L"and townsfolk hear of things out in the country.",34.f,9.f,skin::pal::muted);
    } else if (lead) {
        heading(lead->title, L"Heard from " + lead->from);
        field(L"WHERE", fromYou(g, lead->x, lead->y), skin::pal::ink);
        field(L"ASKS", L"Go and see what is out there", skin::pal::ink);
        field(L"REWARD", L"Whatever waits there", skin::pal::gold);
        field(L"TIME", L"No hurry; it has waited this long", skin::pal::muted);
        const auto story = dialog_menu::wrapText(L"\"" + lead->told + L"\"", 9.f, x + W - pad - detailX, 5);
        for (size_t i = 0; i < story.size(); ++i)
            skin::text(story[i], detailX, row + 4.f * k + float(i) * 14.f * k, 9.f, skin::pal::muted, 0, true, 2.f);
    } else {
        const auto &e = *sel;
        const unsigned s = state(e);
        const int mx = int(e.deepest >> 32), my = int(e.deepest & 0xffffffff);
        const long long town = townKey(int(e.position[0]), int(e.position[1]));
        const std::wstring hall = townName(g, town);
        // Patch 712 (the player: "this was supposed to be a private quest given by this npc, not the guild"): work asked
        // face to face (the messenger's own plea, the book's slot 4) names its asker, and is finished with them.
        const bool plea = e.layer != guild::ScenarioLayer && int((e.anchor >> 48) & 255) == 4 && daysLeft(e) == 255;
        const auto source=guild::noticeGathered(e)?guild::noticeWhere(e):std::wstring();
        heading(guild::noticeTitle(e), !source.empty() ? L"Gather in "+source : plea ? L"Asked of you face to face" + (hall.empty() ? std::wstring() : L" in " + hall)
                                            : hall.empty() ? L"Adventurers' Guild" : L"Posted at " + hall);
        // What it asks, as the notice put it (without the "yours" state), and how far along it is.
        auto asked = e; asked.anchor &= ~(static_cast<long long>(guild::NoticeYours | guild::NoticeReady) << 32);
        asked.depth = needed(e);
        const int need = needed(e), left = remaining(e);
        const bool goods = guild::noticeMaterial(e) >= 0;
        const int inPack = goods && left > 0 ? carried(g, e) : 0;
        // Patch 750 (the player: "It's a collect quest, but it still tells you the steps to find the materials"): goods
        // to be found in the wild name only who they are for; the way back there is given once the pack holds them.
        const bool wild = guild::noticeGathered(e);
        const bool inHand = goods && left > 0 && inPack >= left;
        const std::wstring handIn = (plea ? std::wstring(L"The one who asked") : std::wstring(L"The guild hall")) +
                                    (hall.empty() ? std::wstring() : L" in " + hall);
        const auto way = guild::journalWay(e.depth);
        const bool due = (s & guild::NoticeReady) || inHand;
        std::wstring next;
        if ((!wild || due) && mx > 0 && my > 0) {
            if (*wayLabel(way)) next = std::wstring(wayLabel(way)) + L", ";
            next += fromYou(g, mx, my, waypointZ(e));
        }
        if (wild || due) field(L"BRING TO", next.empty() ? handIn : handIn + L". " + next, skin::pal::ink);
        else {
            const auto where = guild::noticeWhere(e);
            field(L"WHERE", next.empty() ? where : where.empty() ? next : next + L". " + where, skin::pal::ink);
        }
        field(L"ASKS", way == guild::JournalWay::Search ? L"Search this floor for both scouts" : guild::noticeAsk(asked), skin::pal::ink);
        std::wstring progress = (s & guild::NoticeReady) ? (plea ? L"Done; speak to the one who asked" : L"Done; paid at the hall that posted it")
                                                         : std::to_wstring((std::max)(0, need - left)) + L" of " + std::to_wstring(need);
        if (!(s & guild::NoticeReady) && goods) {
            // What has been found so far, in the pack or already handed over.
            progress = gatheredWords(g, e);
            if (need - left > 0) progress += L" (" + std::to_wstring(need - left) + L" already handed over)";
            if (inHand) progress += plea ? L". Take them back to the one who asked" : L". Take them back to the hall";
        }
        field(L"PROGRESS", progress, (s & guild::NoticeReady) || (goods && inPack >= left) ? skin::pal::good : skin::pal::ink);
        field(L"REWARD", guild::coinWords(guild::coin(reward(e))), skin::pal::gold);
        std::wstring when;
        const int days = daysLeft(e);
        if (days == 255) when = (s & guild::NoticeReady) ? L"Paid whenever you call" : L"Yours until it is done";
        else if (days == 0) when = L"The last day";
        else when = std::to_wstring(days) + (days == 1 ? L" day left" : L" days left");
        if (e.layer == guild::ScenarioLayer && !(s & guild::NoticeReady))
            if (const auto *sc = quests::scenario(int(e.discoveries & 255)))
                when += sc->when == quests::Night ? L"; after dark" : sc->when == quests::Dusk ? L"; at dusk" : L"";
        field(L"TIME", when, skin::pal::muted);
        // The notice's own words, as many lines as the card has room for.
        auto words = e;
        words.reply = guild::Reply + guild::Notice;
        const float roomLeft = (y + H - pad - bh - 16.f * k) - row;
        const size_t most = size_t((std::max)(1.f, roomLeft / (14.f * k)));
        const auto story = dialog_menu::wrapText(guild::line(words), 9.f, x + W - pad - detailX, (std::min)(size_t(5), most));
        for (size_t i = 0; i < story.size(); ++i)
            skin::text(story[i], detailX, row + 4.f * k + float(i) * 14.f * k, 9.f, skin::pal::muted, 0, true, 2.f);
    }
    auto action = [&](const skin::Rect &r, const std::wstring &label, skin::Color color) {
        if (r.ok()) skin::text(label,r.cx(),r.cy()+4.f*k,skin::fitSize(label,10.f,r.w-10.f*k),color,1,true,2.f);
    };
    if (sel || lead)
        action(book.abandon,book.confirm ? L"Give it up for good?" : (lead ? L"Forget it" : L"Abandon"),
               book.confirm ? skin::rgba(1.f,.80f,.74f) : skin::pal::ink);
    const std::string keyName = controls::label(controls::binding("quests"));
    action(book.field,book.field.w>=108.f*k ? gamepad::hint(L"Field guide  Tab",L"Field guide  RB") : L"Field guide",skin::pal::ink);
    action(book.close,L"Close  " + std::wstring(keyName.begin(),keyName.end()),skin::pal::ink);
    st.alpha = keepAlpha;
    st.k = keepK;
    // Pictures.
    g.m_device->Clear(0, 0, D3DCLEAR_ZBUFFER, 0xffffffff, 1.0f, 0);
    g.m_shader->apply();
    g.m_shader->setLight(plasma::Vector<4, float>(1, 1, 1, 1), plasma::Vector<4, float>(.2f, .3f, .4f, 1),
                         plasma::Vector<3, float>(.5f, .4f, -.6f).normalized(), plasma::Vector<4, float>(.4f, .4f, .4f, 1));
    plasma::Vector<4, float> lights[16];
    plasma::Vector<3, float> colours[16];
    for (int i = 0; i < 16; ++i) { lights[i] = {0, 0, 0, 0}; colours[i] = {0, 0, 0}; }
    g.m_shader->setPointLights(lights, colours);
    g.m_shader->setMaterialColor({1, 1, 1, 1});
    const float spin = float(GetTickCount64() % 12000) * .03f;
    for (int i=book.slice.first;i<int(journal.size()) && i<book.slice.end;++i) {
        const Item picture = guild::noticePicture(journal[size_t(i)]);
        if (picture.category == ItemCategoryNone) continue;
        const auto &r = book.rows[size_t(i)];
        g.drawItem(r.x + 9.f * k + (rowH - 10.f * k) * .5f, r.y + r.h * .5f, plasma::Vector<3, float>(-110.f, 0.f, 20.f), .02f * k, &picture, 0.f);
    }
    if (sel) {
        const Item picture = guild::noticePicture(*sel);
        if (drawSubject(g, *sel, pictureWell.x + 2.f * k, pictureWell.y + 2.f * k, pictureWell.w - 4.f * k, pictureWell.h - 4.f * k, subjectYaw(GetTickCount64()))) {
        } else if (picture.category != ItemCategoryNone)
            g.drawItem(pictureWell.cx(), pictureWell.cy(), plasma::Vector<3, float>(-110.f, 0.f, spin), .036f * k, &picture, 0.f);
    }
}
// 2.2.16 (the player: "I had somebody say their scouts went down and didnt come back, but when I talked to them
// again instead of giving me a quest pop-up, it just makes me talk to the guild info lady"): the hall's
// messenger who pleads for help (TownGuildHall.cpp, Distress) offers that very work when spoken to: their
// own paper (the board's slot 4) opens as a quest card with Accept and Decline, not the hall's menu. The
// board is asked for first; the card opens as soon as the paper is known.
struct Plea {
    bool waiting = false;
    long long speaker = 0;
    plasma::Vector<3, int> slot{-1, -1, -1};
    int townX = 0, townY = 0;
    unsigned long long at = 0;
};
Plea plea;
void openPlea(GameController &g) {
    const long long town = townKey(plea.townX, plea.townY);
    const auto *p = paperFor(town, 4);
    if (!p || !p->e.layer) return;
    card = Card{};
    card.open = true; card.id = {-1, -1, -1}; card.town = town; card.slot = 4;
    card.at = g.m_player->m_entityData.position; card.openedAt = GetTickCount64();
    card.viaMenu = true; card.speaker = plea.slot; card.offer = true;
    plea.waiting = false;
}
void watchPlea(GameController &g) {
    if (!plea.waiting) return;
    Creature *s = g.m_world.creatureByID(plea.speaker);
    if (!s || s->m_entityData.hp <= 0 || !g.m_player || g.m_player->m_entityData.hp <= 0 ||
        plasma::Vector<3, float>(s->m_entityData.position - g.m_player->m_entityData.position).squaredLength() > 7.5f * 7.5f) {
        plea.waiting = false;
        return;
    }
    if (const auto *p = paperFor(townKey(plea.townX, plea.townY), 4); p && p->e.layer) { openPlea(g); return; }
    if (GetTickCount64() - plea.at > 2500) {
        plea.waiting = false;
        g.speakNearby(plea.speaker, L"Nothing's come in that needs a hand today. The hall's own work hangs on the board inside.", true);
    }
}
}

// ---- the hooks (GuildBoardView.h) --------------------------------------------------------------------
// Patch 733 (the player, of marsh saffron and birch polypore lying round every town: "I'm finding these items
// scattered all over the place and it feels really out of place. Don't have items like these just laying on
// the floor for no reason"). The six order herbs still grow where patch 725 planted them, so a supply order
// can always be filled, but a traveler sees and picks one only while it is asked of them: by a held guild
// order for that herb, or by a pattern they know that is made with it. A herb someone laid down is a
// plain drop and always shows.
bool herbHidden(GameController &g, const Zone::ZoneItem &d) {
    if (!(d.flags & (1 << ZoneItemFlagGeneratedMaterial)) || d.item.category != ItemCategoryMaterial ||
        d.item.id < guild::FirstGather || d.item.id >= guild::FirstGather + guild::SurfaceGatherCount) return false;
    static unsigned wanted = 0, epoch = ~0u;
    static unsigned long long checkedAt = 0, askedAt = 0;
    const auto now = GetTickCount64();
    if (epoch != g.m_travelerEpoch.load()) { epoch = g.m_travelerEpoch.load(); wanted = 0; checkedAt = 0; askedAt = 0; }
    // The held work is asked for once per traveler (and again each minute), without the journal open.
    if (g.m_player && (!askedAt || now - askedAt > 60000)) {
        askedAt = now;
        sendMenu(g, guild::MenuJournal, 0, plasma::Vector<3, int>(-1, -1, -1));
    }
    if (!checkedAt || now - checkedAt > 1000) {
        checkedAt = now; wanted = 0;
        for (const auto &j : journal) {
            const int m = guild::noticeMaterial(j);
            if (m >= guild::FirstGather && m < guild::FirstGather + guild::SurfaceGatherCount) wanted |= 1u << (m - guild::FirstGather);
        }
        if (g.m_player && g.m_player->m_playerData)
            for (const auto &known : g.m_player->m_playerData->knownFormulas) {
                Formula f;
                if (!guild::recipe(known, f)) continue;
                for (const auto &part : f.ingredients)
                    if (part.item.category == ItemCategoryMaterial && part.item.id >= guild::FirstGather &&
                        part.item.id < guild::FirstGather + guild::SurfaceGatherCount) wanted |= 1u << (part.item.id - guild::FirstGather);
            }
    }
    return !(wanted & (1u << (d.item.id - guild::FirstGather)));
}
// Patch 750 (the player, of a fever herb a quest asked for lying among the ingredients: "they don't go into the quest
// inventory"): a material a held job still wants is a quest item for as long as the job wants it. The pack's own
// rule sends it to the quest items tab when it is picked up (Inventory.h questGoodsTab), and twice a second what
// the pack already holds is put right: wanted materials into the quest items, and materials no job wants any
// more (the job was finished or given up) back among the ingredients. Only the traveler's own pack is touched.
namespace {
struct QuestGoods {
    std::atomic<const Inventory *> bag{nullptr};
    int wanted[16] = {}, count = 0;
    unsigned epoch = ~0u, inHand = 0;
    unsigned long long askedAt = 0, checkedAt = 0;
};
QuestGoods questGoods;
bool questGoodsWanted(const Inventory &bag, const Item &item) {
    const auto &q = questGoods;
    if (&bag != q.bag.load(std::memory_order_relaxed) || !q.count) return false;
    Item one = item;
    if (one.level < 1) one.level = 1;
    const int subject = guild::materialSubject(one);
    if (subject < 0) return false;
    for (int i = 0; i < q.count; ++i) if (q.wanted[i] == subject) return true;
    return false;
}
}
void questGoodsTick(GameController &g) {
    auto &q = questGoods;
    if (!g.m_player) { q.bag = nullptr; return; }
    const auto now = GetTickCount64();
    if (q.epoch != g.m_travelerEpoch.load()) { // another traveler: their work is asked for afresh
        q.epoch = g.m_travelerEpoch.load(); q.count = 0; q.inHand = 0; q.askedAt = q.checkedAt = 0;
        journal.clear(); journalIncoming.clear(); journalKnown = false;
        destinations.clear();
        searching=false; searchUntil=0;
        g.m_worldMap.setGuildMarkers({});
    }
    Inventory &bag = g.m_player->m_inventory;
    q.bag = &bag;
    questGoodsTab = &questGoodsWanted;
    if (!g.m_world.m_livingGeography) return;
    if (!journalKnown) {
        if (!q.askedAt || now - q.askedAt > 5000) { q.askedAt = now; sendMenu(g, guild::MenuJournal, 0, plasma::Vector<3, int>(-1, -1, -1)); }
        return;
    }
    if (now - q.checkedAt < 500) return;
    q.checkedAt = now;
    int count = 0;
    unsigned inHand = 0, bit = 1;
    for (const auto &j : journal) {
        const unsigned flag = bit; bit <<= 1;
        if (!guild::noticeGathered(j) || remaining(j) <= 0 || (state(j) & guild::NoticeReady)) continue;
        if (count < 16) q.wanted[count++] = guild::noticeMaterial(j);
        if (oldSubject(j) && count < 16) q.wanted[count++] = oldSubject(j);
        if (carried(g, j) >= remaining(j)) inHand |= flag;
    }
    q.count = count;
    bool moved = false;
    if (int(bag.m_inventoryTabs.size()) > InventoryTabQuest)
        for (const int from : {int(InventoryTabMaterials), int(InventoryTabQuest)}) {
            const int to = from == InventoryTabMaterials ? InventoryTabQuest : InventoryTabMaterials;
            for (size_t i = 0; i < bag.m_inventoryTabs[size_t(from)].size(); ++i) {
                const ItemStack stack = bag.m_inventoryTabs[size_t(from)][i];
                if (stack.quantity <= 0 || stack.item.category != ItemCategoryMaterial ||
                    questGoodsWanted(bag, stack.item) != (to == InventoryTabQuest)) continue;
                bag.m_inventoryTabs[size_t(from)][i] = ItemStack();
                bag.stowStack(stack, to);
                moved = true;
            }
        }
    if (moved && g.m_inventoryWidget) { g.m_inventoryWidget->updateRows(); g.m_inventoryWidget->updateScrollButton(); }
    // The sign where the goods are to be brought appears once the pack holds them (GuildBoardView.inl refreshMarkers).
    if (inHand != q.inHand) { q.inHand = inHand; refreshMarkers(g); }
}
int rank() { return member() ? mine.rank : -1; }
int jobsDone() { return mine.done; }
bool fieldReading() { return book.fieldActive; }
bool menuOpen() { return talk.ui.open || book.open || book.fieldActive || wall.open; }
void fieldWheel(GameController &g,int delta) {
    if(delta) fieldGuideEvent(g,delta>0?"field-guide-previous":"field-guide-next");
}

#include "HireCardView.inl" // patch 742: the card a guard or scout for hire is answered on

bool openTalk(GameController &g, Creature &speaker) {
    if (!g.m_world.m_livingGeography || !g.m_player || g.m_player->m_entityData.hp <= 0) return false;
    const int tag = speaker.m_entityData.questZone[2];
    if (!guild::actor(tag) || guild::dispatchRaven(tag)) return false;
    const int role = tag & 255;
    const bool guest=(static_cast<unsigned long long>(speaker.m_id)>>48)==0x4352;
    const bool diceHost=guest && role==guild::FirstIdler && (speaker.m_id&255)==9;
    const bool runner=guest && role==guild::Clerk && (speaker.m_id&255)==8;
    if (!diceHost && role != guild::Clerk && !(role >= guild::Warden && role <= guild::Cartographer) && role != guild::Messenger) return false;
    const int x = speaker.m_entityData.questZone[0], y = speaker.m_entityData.questZone[1];
    if (!guild::frontDesk(g.m_world, x, y)) return false;
    book.open = false;
    wall = Wall{};
    if (role == guild::Messenger) {
        closeTalk();
        plea = Plea{};
        plea.waiting = true; plea.speaker = speaker.m_id; plea.slot = speaker.m_entityData.spawnSlot;
        plea.townX = x; plea.townY = y; plea.at = GetTickCount64();
        talk.slot = plea.slot;
        holdSpeaker(g);
        sendMenu(g, guild::MenuBoard, 0, plea.slot); // the board (with the messenger's own paper), no welcome
        if (const auto *p = paperFor(townKey(x, y), 4); p && p->e.layer) openPlea(g);
        return true;
    }
    talk = Talk{};
    talk.speaker = speaker.m_id; talk.slot = speaker.m_entityData.spawnSlot;
    talk.townX = x; talk.townY = y; talk.role = role;
    talk.ui.open = true; talk.ui.openedAt = GetTickCount64();
    talk.ui.title = widenString(std::string(speaker.m_entityData.name));
    if (talk.ui.title.empty()) talk.ui.title = calling(role);
    const std::wstring town = townName(g, townKey(x, y));
    // 2.2.16 glass card under an illustrated banner; 2.2.224: opened at once, no conversation first. The clerk's
    // is the guild's blue with the crest; a job desk's the deep violet of the work below ground, with a lantern.
    talk.ui.style = 4; talk.ui.banner = true; talk.ui.strip = false; talk.ui.speaker = speaker.m_id;
    talk.ui.body.clear();
    holdSpeaker(g);
    if(diceHost || runner) {
        talk.diceHost=diceHost;talk.runner=runner;
        talk.ui.picture=diceHost?pixel_art::Lantern:pixel_art::Scroll;
        talk.ui.tint=skin::rgba(.21f,.32f,.28f,.87f);
        talk.ui.subtitle=diceHost?L"Lantern Dice":L"Guild runner";
        if(diceHost)talk.match.start(unsigned(speaker.m_id)^unsigned(GetTickCount64()));
        else sendMenu(g,guild::MenuBoard,0,talk.slot);
        return true;
    }
    if (role == guild::Clerk) {
        talk.page = talk.home = PageMain;
        talk.ui.picture = pixel_art::Crest;
        talk.ui.tint = skin::rgba(.16f, .30f, .62f, .84f);
        talk.ui.subtitle = std::wstring(calling(role)) + (town.empty() ? L"" : L", " + town);
        sendMenu(g, guild::MenuBoard, 1, talk.slot); // the welcome (said in the clerk's bubble), the board and the standing
    } else {
        talk.page = talk.home = PageDepths;
        talk.ui.picture = pixel_art::Lantern;
        talk.ui.tint = skin::rgba(.30f, .18f, .46f, .84f);
        talk.ui.subtitle = std::wstring(L"Work below ground") + (town.empty() ? L"" : L", " + town);
        sendMenu(g, guild::MenuBoard, 0, talk.slot); // the board, quietly
        static const wchar_t *const hello[] = {L"Here's what's wanted down below.", L"Work in the depths, if you've the nerve for it.",
                                               L"The deep work's on my list. Have a look."};
        g.speakNearby(speaker.m_id, hello[unsigned(speaker.m_id ^ (speaker.m_id >> 17)) % 3u], true);
    }
    return true;
}
// Patch 725: a fee named by a guard or scout for hire, or a challenger's challenge, is said in their bubble and
// answered on a strip of choices under it.
bool offered(GameController &g, const ServerUpdates::ScarPassage &e) {
    const int words = e.reply - guild::Reply;
    const bool hire = words == guild::Quote, duel = words == guild::ScenarioLine && e.move == 13; // 13: the challenge
    const bool royal = words == guild::ScenarioLine && e.move == 23; // patch 731: the king's or queen's charge
    const bool lot = words == guild::ScenarioLine && e.move == auction::Offer; // patch 731: the auctioneer's ask
    // The sale moves on: an ask left unanswered goes when the lot is knocked down or the day's sale closes.
    if (words == guild::ScenarioLine && talk.ui.open && talk.page == PageOffer && talk.offer == 4 &&
        (e.move == auction::Sold || e.move == auction::TravelerWon || e.move == auction::Close || e.move == auction::TravelerBid)) closeTalk();
    if (!hire && !duel && !royal && !lot) return false;
    Creature *s = g.m_world.creatureByID(e.deepest);
    if (!s || !g.m_player || g.m_player->m_entityData.hp <= 0 || cardOpen() || g.m_mapOpen) return false;
    const std::wstring said = guild::line(e);
    if (said.empty()) return false;
    book.open = false;
    wall = Wall{};
    talk = Talk{};
    talk.speaker = s->m_id; talk.slot = s->m_entityData.spawnSlot;
    talk.townX = int(e.position[0]); talk.townY = int(e.position[1]);
    talk.page = talk.home = PageOffer;
    talk.offer = hire ? 1 : royal ? 3 : lot ? 4 : 2;
    talk.fee = lot ? int(e.anchor) : hire || royal ? guild::coin(e.anchor & 0xffffffffll) : 0; // patch 739: copper
    talk.ui.open = true; talk.ui.openedAt = GetTickCount64();
    talk.ui.strip = true; talk.ui.speaker = s->m_id;
    holdSpeaker(g);
    g.speakNearby(s->m_id, said, true);
    return true;
}
bool menuLine(GameController &g, const ServerUpdates::ScarPassage &e) {
    if (offered(g, e)) return true;
    // Patch 731: the auction's calls are each said by whoever calls them, never written into an open menu.
    if (e.reply - guild::Reply == guild::ScenarioLine && auction::line(e.move)) return false;
    if (!talk.ui.open && !talk.reopenBoard) return false;
    if (int(e.position[0]) != talk.townX || int(e.position[1]) != talk.townY) return false;
    const int words = e.reply - guild::Reply;
    if (words == guild::Notice || words == guild::Standing || words == guild::JournalEntry || words == guild::JournalEnd ||
        words == guild::CarriedOrder || words == guild::EmptyLine) return false;
    const std::wstring said = guild::line(e);
    if (said.empty()) return false;
    const auto now = GetTickCount64();
    // Several lines in one answer (paid, then a new rank) read on together, in the person's own bubble.
    if (now - talk.lineAt < 400 && !talk.said.empty()) talk.said += L" " + said;
    else talk.said = said;
    talk.lineAt = now;
    g.speakNearby(talk.speaker, talk.said, true);
    return true;
}

bool menuKey(GameController &g, unsigned char k) {
    if (!g.m_player || !g.m_gameScreen->isVisible() || cardOpen() || g.m_optionsPanel->isVisible() ||
        g.m_systemPanel->isVisible()) return false;
    if (g.m_chatWidget && g.m_chatWidget->m_typeboxActive) return false;
    const int journalKey = controls::binding("quests");
    if (book.fieldActive) {
        // The reader gets letters before game bindings, including a rebound journal key.
        nova::fire(nova::Key,0,{&g.m_world,g.m_player,nullptr,&g},{{"key",int(k)}});
        if(!fieldGuideEvent(g,"field-guide-visible")) openJournal(g);
        return true;
    }
    if (const int source = wallSource(); source >= 0) return wallKey(g, source, k); // 2.2.226
    if (hireOpen()) return hireKey(g, k); // patch 742
    if (talk.ui.open) {
        const int id = dialog_menu::key(talk.ui, k, controls::binding("interact"));
        if (id == -2) { if (talk.page != talk.home) { talk.page = talk.home; talk.ui.hovered = 0; } else closeTalk(); }
        else if (id >= 0) choose(g, id);
        return true;
    }
    if (book.open) {
        if(book.story.open) {
            if(int(k)==journalKey){book.story={};book.open=false;}
            else storyChoice(g,dialog_menu::key(book.story,k,controls::binding("interact")));
            return true;
        }
        if(k=='H' && int(k)!=journalKey && book.storyCount>0){readStory(g,book.storyCount-1,false);return true;}
        const int n = journalCount();
        if (k == VK_TAB && book.hasFieldGuide) enterFieldGuide(g);
        else if (k == VK_ESCAPE || int(k) == journalKey) book.open = false;
        else if(n && (k==VK_PRIOR || k==VK_NEXT || k==VK_HOME || k==VK_END)) {
            if(k==VK_HOME)book.selected=0;
            else if(k==VK_END)book.selected=n-1;
            else book.selected=std::clamp(book.selected+(k==VK_NEXT?1:-1)*book.slice.capacity,0,n-1);
            book.confirm=false;
        }
        else if (n && k == VK_UP) { book.selected = (book.selected + n - 1) % n; book.confirm = false; }
        else if (n && k == VK_DOWN) { book.selected = (book.selected + 1) % n; book.confirm = false; }
        return true;
    }
    if (int(k) == journalKey && journalKey > 0 && !g.m_mapOpen && g.m_world.m_livingGeography) {
        openJournal(g);
        return true;
    }
    return false;
}

bool menuClick(GameController &g) {
    if (const int source = wallSource(); source >= 0) return wallClick(g, source); // 2.2.226
    if (hireOpen()) return hireClick(g); // patch 742
    if (talk.ui.open) {
        const int id = dialog_menu::click(g, talk.ui);
        if (id == -2) closeTalk();
        else if (id >= 0) choose(g, id);
        return true;
    }
    if (book.open) {
        if(book.story.open){if(!book.story.rows.empty())storyChoice(g,dialog_menu::click(g,book.story));return true;}
        if(book.past.ok() && inside(g,book.past.x,book.past.y,book.past.w,book.past.h)) {
            readStory(g,book.storyCount-1,false);return true;
        }
        if(book.slice.paged) {
            const auto &prev=book.previousList,&next=book.nextList;
            if(book.slice.first>0 && prev.ok() && inside(g,prev.x,prev.y,prev.w,prev.h)){
                book.selected=(std::max)(0,book.selected-book.slice.capacity);book.confirm=false;return true;
            }
            if(book.slice.end<journalCount() && next.ok() && inside(g,next.x,next.y,next.w,next.h)){
                book.selected=(std::min)(journalCount()-1,book.selected+book.slice.capacity);book.confirm=false;return true;
            }
        }
        for (int i=book.slice.first;i<book.slice.end && i<int(book.rows.size());++i) {
            const auto &r = book.rows[size_t(i)];
            if (inside(g, r.x, r.y, r.w, r.h)) { if (book.selected != i) book.confirm = false; book.selected = i; return true; }
        }
        if (book.field.ok() && inside(g,book.field.x,book.field.y,book.field.w,book.field.h)) {
            enterFieldGuide(g);
            return true;
        }
        if (inside(g, book.close.x, book.close.y, book.close.w, book.close.h)) { book.open = false; return true; }
        if (book.abandon.ok() && inside(g, book.abandon.x, book.abandon.y, book.abandon.w, book.abandon.h) &&
            book.selected < journalCount()) {
            const auto chosen=journalMark(book.selected);
            if(!chosen.stamp || !(book.drawn==chosen)){book.confirm=false;return true;}
            if (!book.confirm || !(book.consent==chosen)) {book.consent=chosen;book.confirm=true;book.confirmAt=GetTickCount64();}
            else {
                if (book.selected < int(journal.size()))
                    sendMenu(g,guild::MenuAbandon,journalSlot(journal[size_t(book.selected)]),chosen.place,chosen.stamp);
                else rumors::forget(g, book.selected - int(journal.size())); // 2.2.16: a lead given up
                book.confirm = false;
            }
            return true;
        }
        if (!inside(g, book.box.x, book.box.y, book.box.w, book.box.h)) book.open = false;
        return true;
    }
    return false;
}
void openJournalMenu(GameController &g) {
    if (!g.m_player || g.m_player->m_entityData.hp <= 0 || !g.m_world.m_livingGeography || talk.ui.open || cardOpen()) return;
    g.m_mapOpen = false;
    openJournal(g);
}

void drawMenus(GameController &g) {
    questGoodsTick(g); // patch 750: quest goods are kept with the quest items
    if (!g.m_player) return;
    if(book.fieldActive) {
        const auto now=GetTickCount64();
        if (g.m_mapOpen || g.m_player->m_entityData.hp<=0) {
            fieldGuideEvent(g,"field-guide-close");
            book.fieldActive=false;
        } else if (now>=book.checkFieldAt) {
            book.checkFieldAt=now+500;
            book.fieldActive=fieldGuideEvent(g,"field-guide-visible");
        }
        if(book.fieldActive) return;
    }
    watchPlea(g); // 2.2.16: the messenger's own quest card, once their paper is known
    if (talk.ui.open || talk.reopenBoard) {
        Creature *s = g.m_world.creatureByID(talk.speaker);
        // Patch 731: the auctioneer's ask is answered from a bench across the court.
        const float within = talk.page == PageOffer && talk.offer == 4 ? auction::Earshot : 7.5f;
        if (!s || s->m_entityData.hp <= 0 || g.m_player->m_entityData.hp <= 0 || g.m_mapOpen ||
            plasma::Vector<3, float>(s->m_entityData.position - g.m_player->m_entityData.position).squaredLength() > within * within)
            closeTalk();
    }
    if (talk.reopenBoard && !card.open) { talk.reopenBoard = false; talk.ui.open = true; talk.page = talk.back; }
    if (book.open && (g.m_mapOpen || g.m_player->m_entityData.hp <= 0)) book.open = false;
    // 2.2.226: the street board's quest wall comes back when its notice card closes; it closes on its own when the
    // traveler walks off, opens the map or falls.
    if (wall.reopen && !card.open) { wall.reopen = false; wall.open = true; wall.openedAt = GetTickCount64(); }
    if (wall.open && (g.m_mapOpen || g.m_player->m_entityData.hp <= 0 ||
        plasma::Vector<3, float>(g.m_player->m_entityData.position - wall.at).squaredLength() > 7.5f * 7.5f)) wall.open = false;
    if (talk.ui.open) {
        rebuild(g);
        if (hireOpen()) drawHire(g); // patch 742: the hire card in place of the strip
        else if (wallSource() > 0) drawWall(g, wallSource());
        else dialog_menu::draw(g, talk.ui);
    }
    if (wall.open) drawWall(g, 0);
    if (book.open) drawJournal(g);
    // 2.2.12: the Esc menu's Guild jobs tab became an icon in the menu bar (NovaMenuBar.h).
    // The rank emblem by the HUD portrait (top left), while nothing covers the screen.
    if (member() && !g.m_mapOpen && !talk.ui.open && !book.open && !wall.open && !cardOpen()) {
        auto &st = skin::state();
        const float keepAlpha = st.alpha, keepK = st.k;
        skin::useEngine(g.m_engine);
        guild_emblem::draw(74.f, 76.f, 24.f, mine.rank);
        skin::flush(true, true);
        st.alpha = keepAlpha;
        st.k = keepK;
    }
}
}
}
