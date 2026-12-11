#pragma once
// Patch 717 (the player, 2026-12-08: "Did the controller support get added? I went in the controls menu and don't see
// anything for it. Neither in options."): the controller has played the whole game since 2.2.224 (Gamepad.h) but
// had no page of its own, and its buttons were a fixed table. Its buttons can now be read and changed and it has
// settings, on the Controller page (Options > Controller, or the Controller tab of the Controls page). Kept in
// nova/controller.cfg, next to the keyboard's nova/controls.cfg.
//
// A command sits on one button, alone or with LB held (the second layer). LB itself, the Menu button (the game
// menu; with LB the key guide) and the sticks (move, camera; with LB the right stick zooms) are fixed, so a pad
// can always reach the menu. A button with nothing on its LB layer does there what it does alone.
#include <string>

namespace cube {
namespace gamepad {
namespace layout {
struct Settings {
    int enabled = 1;   // 0: the controller is ignored
    int look = 100;    // the right stick's camera speed, percent (50..200)
    int pointer = 100; // the menu pointer's speed, percent (50..200)
    int invert = 0;    // 1: the right stick's up and down are turned over
    int deadzone = 1;  // 0 small, 1 normal, 2 large
};
// The commands a button can be given, in the page's order.
int commands();
const wchar_t *title(int command);
// The page's draft: taken from the layout in use, changed by the page, then kept (commit, false when the file
// could not be written) or dropped (discard).
void beginEdit();
void resetDraft();
bool commit();
void discard();
Settings &draft();
// The draft's button for a command: "X", "LB + X" or "Unassigned".
std::wstring chord(int command);
// The next button pressed on the pad goes to this command (with LB held: its second layer); the Menu button
// leaves it as it was. -1 stops waiting.
void capture(int command);
bool capturing();
// A controller is plugged in.
bool connected();
// Patch 727 (the player: "I wanted like a controller graphic to show what all of the buttons do and for you to change,
// not just a list"): the page draws the pad and names what each button does. Buttons are counted in this order:
// A, B, X, Y, RB, LT, RT, L3, R3, D-pad up, down, left, right, View.
int buttons();
const wchar_t *buttonName(int button);
// The draft's command on a button, alone or with LB held: -1 for none.
int commandOn(int button, bool lb);
// The command goes on that button and layer, and whatever sat there takes the command's old place; -1 leaves
// the place empty.
void place(int command, int button, bool lb);
// The pad holds this button down just now.
bool held(int button);
}
}
}
