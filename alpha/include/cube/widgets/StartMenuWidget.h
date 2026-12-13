// StartMenuWidget displays title and selection screens.
#pragma once
#include "plasma/Widget.h"
namespace cube {
class GameController;
// Entries named by the labels drawn in this widget.
enum StartMenuButton {
    StartMenuPlay = 0,
    StartMenuOptions = 1,
    StartMenuExit = 2,
    StartMenuUpdate = 3
};
class StartMenuWidget : public plasma::Widget {
public:
    StartMenuWidget(plasma::Engine *engine, plasma::Node *node, GameController *game);
    virtual void draw();
    bool launchUpdate();
    bool m_updateFailed = false;
    // 2.2.17: sizes and centres the menu for the window at the menus' scale (GameController::update,
    // while the title screen shows): 2.2.18, Alpha's three entries on panes of frosted glass under
    // Nova's logo (300 x 180 at 1x).
    void place(int windowWidth, int windowHeight);
    int m_hoveredButton; // -1 when no entry is under the pointer
    GameController *m_game;
};
}
