#pragma once
#include <string>
#include "cube/Gamepad.h" // 2.2.224: gamepad::hint for the screens' key hints

namespace cube {
class GameController;
namespace controls {
bool editing();
// The special-item key ("tool", default G) is held this frame with the pointer hidden.
bool toolHeld();
bool takeMapPencil();
bool journeyHeld();
// 2.2.15: the dash key (default Left Shift) is held this frame with the pointer hidden.
bool dashHeld();
// 2.2.16: the sneak key (default Left Alt) is held this frame with the pointer hidden.
bool sneakHeld();
void open(GameController *game);
float guideScale(int width,int height);
bool guideVisible(GameController *game);
void keyDown(int key);
void click(int key, int x, int y);
void wheel(int delta);
void draw(GameController *game);
void sample(bool *inputs, const unsigned char *keys, const unsigned char *buttons, bool cursor);
int binding(const char *name);
unsigned int revision();
std::wstring hotbarLabel(const char *action);
std::wstring helpLegend(const std::wstring &original);
std::string label(int key);
// World prompts: a short verb and the bound key, "Talk (R)", "Pick up (E)", "Revive (hold R)" (empty when unbound).
std::wstring interactionPrompt(const char *action,const wchar_t *verb=L"Interact",bool hold=false,bool shift=false);
// The same, always shown (an unbound key reads "Unassigned").
std::wstring prompt(const char *action, const wchar_t *verb);
// The short reticle verb for a fixture's phrase label ("Read the carved words" -> "Read"), or fallback.
std::wstring verbOf(const std::wstring &label, const wchar_t *fallback = L"Interact");
}
}
