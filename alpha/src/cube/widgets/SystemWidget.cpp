// SystemWidget draws the system menu.
#include "cube/widgets/SystemWidget.h"

#include "cube/DefaultBlocks.h"
#include "cube/Creature.h"
#include "cube/GameController.h"
#include "cube/NovaSkin.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/ScalableFont.h"
#include "plasma/StringConversion.h"
namespace cube {

SystemWidget::SystemWidget(plasma::Engine *engine, plasma::Node *node, GameController *game)
    : Widget(engine, node),
      m_game(game)
{
    m_hoveredButton = -1;
}

// The pause menu (key O), a centred card of 260 x 262 pixels: the header "Paused"; a GAME section
// with Resume and Options and a LEAVE section with Start Menu and Exit Game, each a full-width
// button 28 pixels high (lit under the pointer; Resume in teal); at the foot the character's name
// and level and the world's name, muted. A click on any entry closes the menu
// (GameController::handleButtonDown), so Resume only closes it.
void SystemWidget::draw()
{
    skin::useEngine(m_engine);
    // Laid out at the menus' scale (NovaMenuLayout.h sizes the card 260 x 262 times it).
    const float k = skin::state().scale;
    const plasma::Vector<2, float> pointer = getPointerOffset();
    const float width = getContentWidth();
    const bool down = m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT);
    m_hoveredButton = -1;
    if (ui_style::vanilla()) {
        const wchar_t *names[] = {L"Options", L"Start Menu", L"Exit Game"};
        const int actions[] = {SystemMenuOptions, SystemMenuStartMenu, SystemMenuExit};
        for (int i=0; i<3; ++i) {
            const float top=(10.f+30.f*i)*k;
            const bool hot=pointer[0]>=0 && pointer[0]<width && pointer[1]>=top && pointer[1]<top+30.f*k;
            if (hot) m_hoveredButton=actions[i];
            skin::text(names[i],width*.5f,top+20.f*k,skin::fitSize(names[i],14.f,width-16.f*k),skin::rgba(hot?.2f:1.f,1,1),1,false,3.f);
        }
        skin::flush(false);
        return;
    }
    skin::text(L"Paused", 14.f * k, 21.f * k, 12.f, skin::rgba(1.f, 1.f, 1.f), 0, false, 2.f);
    struct Entry {
        const wchar_t *label;
        int button;
        float y;
        bool primary;
    };
    const Entry entries[4] = {{L"Resume", SystemMenuResume, 58.f, true},
                              {L"Options", SystemMenuOptions, 92.f, false},
                              {L"Start Menu", SystemMenuStartMenu, 150.f, false},
                              {L"Exit Game", SystemMenuExit, 184.f, false}};
    skin::section(L"GAME", 16.f * k, 49.f * k, width - 32.f * k, false);
    skin::section(L"LEAVE", 16.f * k, 141.f * k, width - 32.f * k, false);
    for (const Entry &entry : entries) {
        const skin::Rect q{16.f * k, entry.y * k, width - 32.f * k, 28.f * k};
        const bool over = pointer[0] >= q.x && pointer[0] < q.r() && pointer[1] >= q.y && pointer[1] < q.b();
        if (over)
            m_hoveredButton = entry.button;
        skin::button(q, over, over && down, entry.primary);
        skin::text(entry.label, q.cx(), q.y + 19.f * k, 11.f, skin::rgba(1.f, 1.f, 1.f), 1, false, 2.f);
    }
    // The foot: who and where.
    if (m_game && m_game->m_player) {
        const auto &data = m_game->m_player->m_entityData;
        std::wstring who = widenString(std::string(data.name));
        who += (who.empty() ? L"Level " : L" - Level ") + std::to_wstring(data.level);
        const std::wstring where = widenString(m_game->m_world.getName());
        skin::divider(16.f * k, 222.f * k, width - 32.f * k, skin::rgba(.60f, .68f, .82f, .50f));
        skin::text(who, width * .5f, 239.f * k, 9.f, skin::pal::ink, 1, false, 2.f);
        if (!where.empty())
            skin::text(where, width * .5f, 253.f * k, 8.f, skin::pal::muted, 1, false, 2.f);
    }
    skin::flush(false);
}
}
