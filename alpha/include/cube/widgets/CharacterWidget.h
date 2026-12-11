// CharacterWidget displays the character sheet: the Gear page (the player's figure between the
// equipment slots) and the Stats page (grouped statistics).
#pragma once
#include "plasma/Widget.h"
namespace cube {
class GameController;
class Creature;
class CharacterWidget : public plasma::Widget {
public:
    // The sheet's size in pixels and where its equipment slots stand on it (NovaMenuLayout.h
    // moves the slot boxes there): five armour slots down the left edge, six accessory slots down
    // the right, the two hands under the figure.
    enum { SheetWidth = 420, SheetHeight = 430, SlotInset = 14, SlotTop = 44, SlotPitch = 62 };
    enum Page { PageGear = 0, PageStats = 1 };
    CharacterWidget(plasma::Engine *engine, plasma::Node *node, GameController *game);
    virtual ~CharacterWidget();
    virtual void draw();
    // The top-left corner of equipment slot `index` (an EquipmentButton) on the sheet, for slots
    // of `size` pixels.
    static void slotPlace(int index, float size, float &x, float &y);
    GameController *m_game;
    int m_page = PageGear;

private:
    void drawGear(bool clicked);
    void drawStats();
    void drawFigure(float left, float top, float width, float height);
    bool pageTabs(bool clicked);
    Creature *m_figure = nullptr; // a display copy of the player, never in the world
    float m_figureYaw = 0.f;
    bool m_wasDown = false;
    bool m_turning = false;
};

// Rounds to one decimal by multiplying by ten, adding 0.5 and truncating; handles negative inputs
// recursively.
float roundTenth(float value);
}
