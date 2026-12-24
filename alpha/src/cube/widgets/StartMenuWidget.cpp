// StartMenuWidget manages the title and selection screens.
#include "cube/widgets/StartMenuWidget.h"

#include "cube/DefaultBlocks.h"
#include "cube/GameController.h"
#include "cube/NovaLogo.h"
#include "cube/NovaSkin.h"
#include "cube/TitleUpdate.h"
#include "plasma/Node.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/ScalableFont.h"
#include <cmath>
namespace cube {

StartMenuWidget::StartMenuWidget(plasma::Engine *engine, plasma::Node *node, GameController *game)
    : Widget(engine, node),
      m_game(game)
{
    m_hoveredButton = -1;
    title_update::start();
}

// 2.2.18 (the player on 2.2.17's framed plaques with pictures: "I dont like the new main menu. It looks like
// shit."): Alpha's own start menu, re-skinned in the glass of Nova's cards. Alpha drew three words in
// its font, white over a dark stroke, centred under the logo, lit cyan under the pointer (start.plx
// holds only the logo and Picroma's mark; the entries are this widget's). Nova keeps that: the same
// three entries in Alpha's font, centred under Nova's logo, each on a pane of frosted glass (the see-
// through slate of the 2.2.16 talk and guild cards, NovaSkin.h card style 4) that lets the world behind
// the title show through: a thin dark edge drawn as a ring (never a fill under the glass), a soft drop
// shadow, a lit top line, a faint sheen over the upper half and an inner rim. Under the pointer the
// pane turns a deeper teal, its edge white-cyan with a soft cyan glow around it and the label gold
// (the logo's NOVA); held down the glass turns over and the label sinks a pixel. No pictures. Laid
// out at 1x in a 300 x 180 widget (panes 256 x 40, 54 apart from y 10, labels 17 px with a 3 px
// stroke) times the menus' scale; mocked first in notes2218/menu-mock.png (tools/menu_mock.py uses
// these numbers).
namespace {
enum { MenuWidth = 300, MenuHeight = 180, PaneWidth = 256, PaneHeight = 40, PanePitch = 54, PaneTop = 10 };
constexpr float LabelSize = 17.f, LabelStroke = 3.f;

void pane(const skin::Rect &q, const wchar_t *label, bool hover, bool down, bool window = false)
{
    using skin::rgba;
    const float k = skin::K();
    const int r = skin::kr(8.f), b = skin::kr(1.5f);
    const skin::Color accent = skin::pal::accent;
    // The drop shadow (it shows a little through the glass, which gives the pane its depth).
    skin::rounded(q.x + 2.f * k, q.y + 3.f * k, q.w, q.h, r + 1, rgba(0, 0, 0, .18f), rgba(0, 0, 0, .18f));
    // The glow: rings growing out of the edge, fading as they go.
    if (hover) {
        const int rings = skin::kr(5.f);
        for (int i = rings; i >= 1; --i) {
            const float t = 1.f - float(i - 1) / float(rings);
            skin::outline(q.x - i, q.y - i, q.w + 2.f * i, q.h + 2.f * i, r + i, skin::alpha(accent, .30f * t * t));
        }
    }
    // The edge, a ring b pixels wide.
    const skin::Color edge = hover ? rgba(.86f, .97f, 1.f, .95f) : rgba(.020f, .028f, .045f, .62f);
    for (int i = 0; i < b; ++i)
        skin::outline(q.x + i, q.y + i, q.w - 2.f * i, q.h - 2.f * i, (std::max)(0, r - i), edge);
    // The glass.
    skin::Color top = hover ? rgba(.150f, .270f, .335f, .70f) : rgba(.170f, .205f, .275f, .56f);
    skin::Color low = hover ? rgba(.060f, .120f, .165f, .72f) : rgba(.080f, .096f, .135f, .60f);
    if (down) std::swap(top, low);
    const skin::Rect in = skin::inset(q, float(b));
    const int ri = (std::max)(1, r - b);
    skin::rounded(in, ri, top, low);
    if (!down) {
        const float run = in.w - 2.f * r, line = float(skin::kr(1.f));
        skin::fill(in.x + r, in.y, run, line, hover ? rgba(.90f, .98f, 1.f, .55f) : rgba(.80f, .88f, .98f, .30f));
        const float sheen = hover ? .08f : .05f;
        skin::hquad(in.x + r, in.y + line, run * .5f, in.h * .42f, rgba(1, 1, 1, 0), rgba(1, 1, 1, sheen));
        skin::hquad(in.x + r + run * .5f, in.y + line, run * .5f, in.h * .42f, rgba(1, 1, 1, sheen), rgba(1, 1, 1, 0));
    }
    skin::outline(in.x + 1, in.y + 1, in.w - 2, in.h - 2, (std::max)(0, ri - 1),
                  hover ? skin::alpha(accent, .45f) : rgba(.55f, .64f, .78f, .30f));
    // The label (skin::text flushes the panes first), Alpha's font over its dark stroke.
    const skin::Color ink = hover ? rgba(1.f, .88f, .46f) : rgba(1.f, 1.f, 1.f);
    const float sink = down ? float(skin::kr(1.f)) : 0.f;
    skin::text(label, q.cx(), q.cy() + 6.f * k + sink, LabelSize, ink, 1, window, LabelStroke);
}
}

void StartMenuWidget::place(int windowWidth, int windowHeight)
{
    const float k = skin::state().scale;
    const bool alpha = ui_style::vanilla();
    const float w = std::floor((alpha ? 200.f : MenuWidth)*k), h = std::floor((alpha ? 150.f : MenuHeight)*k);
    if (std::fabs(viewWidth() - w) > .5f || std::fabs(getViewHeight() - h) > .5f)
        resizeTo(w, h, true);
    const float x = std::floor((float(windowWidth) - w) * .5f);
    const float y = std::floor((std::min)(float(windowHeight / 2) + (alpha ? 50.f : 20.f) * k, float(windowHeight) - h - 24.f));
    if (std::fabs(viewX() - x) > .5f || std::fabs(viewY() - y) > .5f)
        moveTo(x, y, true);
}

void StartMenuWidget::draw()
{
    skin::useEngine(m_engine);
    const float k = skin::state().scale;
    // Nova's logo over the menu, in window pixels (Alpha's start.plx logo is hidden meanwhile).
    if (m_game)
        nova_logo::draw(m_engine, m_game->m_windowWidth, m_game->m_windowHeight, getContentPosition()[1]);
    skin::useEngine(m_engine);
    const plasma::Vector<2, float> pointer = getPointerOffset();
    const bool down = m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT);
    struct Entry {
        const wchar_t *label;
        int button;
    };
    const Entry entries[3] = {{L"Start Game", StartMenuPlay}, {L"Options", StartMenuOptions}, {L"Exit", StartMenuExit}};
    m_hoveredButton = -1;
    const float left = std::floor((getContentWidth() - std::floor(PaneWidth * k)) * .5f);
    for (int i = 0; i < 3; ++i) {
        if (ui_style::vanilla()) {
            const float top=(10.f+i*50.f)*k;
            bool hot=std::fabs(pointer[0]-getContentWidth()*.5f)<100.f*k && pointer[1]>=top && pointer[1]<top+30.f*k;
            if(hot) m_hoveredButton=entries[i].button;
            skin::text(entries[i].label,getContentWidth()*.5f,top+20.f*k,18.f,skin::rgba(hot?.2f:1.f,1,1),1,false,4.f);
            continue;
        }
        const skin::Rect q{left, std::floor((PaneTop + i * PanePitch) * k), std::floor(PaneWidth * k), std::floor(PaneHeight * k)};
        const bool over = pointer[0] >= q.x && pointer[0] < q.r() && pointer[1] >= q.y && pointer[1] < q.b();
        if (over)
            m_hoveredButton = entries[i].button;
        pane(q, entries[i].label, over, over && down);
    }
    skin::flush(false);
    if (!m_game || !title_update::available.load() || m_game->m_waitNode->isVisible() ||
        m_game->m_optionsPanel->isVisible()) return;

    // The central widget doesn't cover the corner. Use the same window
    // coordinate space as the logo for both the label and its hit target.
    const auto p = title_update::place(m_game->m_windowWidth, m_game->m_windowHeight, k);
    if (p.scale <= 0.f) return;
    const auto mouse = m_engine->getPointer();
    const bool over = p.contains(mouse[0], mouse[1]);
    if (over) m_hoveredButton = StartMenuUpdate;
    auto &state = skin::state();
    const float savedScale = state.k;
    state.k = p.scale;
    const skin::Rect update{p.x, p.y, p.w, p.h};
    skin::text(m_updateFailed ? L"Updater unavailable" : L"Update available",
               update.cx(), p.y - 10.f * p.scale, m_updateFailed ? 10.f : 12.f,
               m_updateFailed ? skin::pal::bad : skin::pal::gold, 1, true, 2.f);
    pane(update, m_updateFailed ? L"Retry" : L"Update", over, over && down, true);
    state.k = savedScale;
}

bool StartMenuWidget::launchUpdate()
{
    if (!m_game || !title_update::available.load() || m_game->m_waitNode->isVisible() ||
        m_game->m_optionsPanel->isVisible()) return false;
    const auto mouse = m_engine->getPointer();
    if (!title_update::place(m_game->m_windowWidth, m_game->m_windowHeight, skin::state().scale)
            .contains(mouse[0], mouse[1])) return false;
    m_updateFailed = !title_update::launch();
    return !m_updateFailed;
}
}
