#pragma once
// 2.2.224 (the player: "add full controller support to the game"): an XInput controller (Xbox layout, or any pad
// Windows presents as one) plays the whole game. It does not add a second input path through the game:
// each frame WinMain hands the keyboard and mouse state to gamepad::frame, which presses the keys and
// buttons the bound actions use (the same way the keyboard and mouse do, so every feature that reads a
// key reads the pad too), sends the matching key and button messages for the screens that answer
// events, moves the pointer over menus and fills Alpha's own analog sticks (Controller::m_moveStick,
// m_lookStick) for movement and the camera.
//
// Play (pointer hidden)                       Menus (pointer shown)
//   Left stick   move (analog)                  Left stick   pointer
//   Right stick  camera                         Right stick  scroll (wheel)
//   A jump  B dodge  X interact  Y pick up      A click  X right-click  Y confirm (Enter) / middle
//   RT attack  LT special  RB dash              B back (closes the open screen)  Start Esc  View map
//   LB + A/B/X/Y  abilities 1-4                 D-pad  arrow keys   LB  Shift (Shift-click)  RB  Tab
//   LB + RT  hold / release weapon art          LT / RT  scroll down / up    LB + B  Backspace
//   D-pad: up quick item, down inventory, left call pet, right special item
//   LB + D-pad: up guild jobs, down crafting, left item ring, right map pencil
//   L3 walk / climb (toggle)  LB + L3 sneak (toggle)  R3 lamp  LB + R3 life bars
//   LB + right stick up/down: zoom   View map   LB + View skills   Start menu   LB + Start help
//
// Writing (2.2.228): a text field with the caret brings up an on-screen keyboard: point and A, or the D-pad,
// to type; X delete, Y space, LB shift, Menu done, B puts it away.
// In a card walked with the D-pad, A takes the lit line (until the pointer is moved again).
//
// The prompts follow the device in use: while the pad was the last thing touched, "Talk (R)" reads
// "Talk (X)", "Close  Esc" reads "Close  B" and so on (WollayControls label / prompt, gamepad::hint).
#include <string>
// The window handle as windows.h declares it (this header stays free of windows.h; WollayControls.h,
// read by every screen, includes it so each screen can pick its hint).
struct HWND__;
typedef struct HWND__ *HWND;

namespace cube {
class GameController;
namespace gamepad {
// WinMain, every focused frame, before the keys are sampled: keys is DirectInput's keyboard state and
// buttons the mouse buttons (both written into); realInput is true when the keyboard or mouse was used
// this frame (the prompts then go back to the keyboard's names).
void frame(GameController &game, HWND window, unsigned char *keys, unsigned char *buttons, bool realInput,
           bool fullscreen);
// WinMain, after it cleared the sticks: Alpha's movement and camera sticks from the pad.
void sticks(GameController &game);
// The window lost focus: let go of everything the pad holds.
void release(HWND window);
// The pad was the last device used (and is still connected).
bool active();
// 2.2.228: the on-screen keyboard is up (the pad is in use and a text field or the chat line has the caret:
// a character's or world's name, a seed, a server's address). drawKeyboard paints it, with the window's
// drawing begun (nova::hud).
bool keyboardShown();
void drawKeyboard(GameController &game);
// The pad's name for a key the keyboard layout or a fixed shortcut uses ("X", "RB", "D-pad down"), or
// empty when the pad has no button for it.
std::wstring keyName(int virtualKey);
// A menu's hint in the form that fits the device in use: the keyboard's text, or the pad's.
const wchar_t *hint(const wchar_t *keyboard, const wchar_t *pad);
std::wstring hint(const std::wstring &keyboard, const std::wstring &pad);
}
}
