// 2.2.224: XInput controller support (Gamepad.h has the layout).
#include "cube/Gamepad.h"
#include "cube/GamepadLayout.h" // patch 717: the buttons can be changed, and the pad has settings
#ifndef CUBE_SERVER // the client only (the server has no window and no menus)
#include "cube/GameController.h"
#include "cube/WollayControls.h"
#include "cube/widgets/ChatWidget.h"
#include "cube/EscortChoice.h"
#include "cube/PartyDowned.h"
#include "cube/LegacyChoice.h"
#include "cube/ForgeReview.h"
#include "cube/WareCard.h" // patch 736: the card of a ware on display
#include "cube/ReedwakeCard.h"
#include "cube/ChoirBird.h"
#include "cube/CookGive.h"
#include "cube/WaystoneMenu.h"
#include "cube/ArenaView.h"
#include "cube/CookingPotView.h"
#include "cube/SeaShips.h"
#include "cube/TownRumors.h"
#include "cube/GuildBoardView.h"
#include "cube/NovaSkin.h"
#include "plasma/Engine.h"
#include "plasma/Edit.h"
#include "plasma/Node.h"
#include <xinput.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <set>
#include <vector>

namespace cube {
namespace gamepad {
namespace {

// XInput is loaded at run time, so a Windows without the newest XInput still starts (no pad then).
using GetStateFn = DWORD(WINAPI *)(DWORD, XINPUT_STATE *);
GetStateFn getState = nullptr;
bool loaded = false;
void load() {
    if (loaded) return;
    loaded = true;
    for (const wchar_t *name : {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"}) {
        if (HMODULE module = LoadLibraryW(name)) {
            getState = reinterpret_cast<GetStateFn>(GetProcAddress(module, "XInputGetState"));
            if (getState) return;
            FreeLibrary(module);
        }
    }
}

// The pad's own buttons, plus the two triggers as buttons.
enum Button : unsigned {
    BtnA = XINPUT_GAMEPAD_A, BtnB = XINPUT_GAMEPAD_B, BtnX = XINPUT_GAMEPAD_X, BtnY = XINPUT_GAMEPAD_Y,
    BtnLB = XINPUT_GAMEPAD_LEFT_SHOULDER, BtnRB = XINPUT_GAMEPAD_RIGHT_SHOULDER,
    BtnL3 = XINPUT_GAMEPAD_LEFT_THUMB, BtnR3 = XINPUT_GAMEPAD_RIGHT_THUMB,
    BtnUp = XINPUT_GAMEPAD_DPAD_UP, BtnDown = XINPUT_GAMEPAD_DPAD_DOWN,
    BtnLeft = XINPUT_GAMEPAD_DPAD_LEFT, BtnRight = XINPUT_GAMEPAD_DPAD_RIGHT,
    BtnStart = XINPUT_GAMEPAD_START, BtnView = XINPUT_GAMEPAD_BACK,
    BtnLT = 0x10000, BtnRT = 0x20000,
};
constexpr unsigned AllButtons[] = {BtnA, BtnB, BtnX, BtnY, BtnLB, BtnRB, BtnL3, BtnR3, BtnUp, BtnDown,
                                   BtnLeft, BtnRight, BtnStart, BtnView, BtnLT, BtnRT};

int pad = -1;               // the connected slot in use
DWORD nextScan = 0;         // when to look for a pad again
XINPUT_STATE state{};
unsigned now = 0, before = 0; // buttons held this frame and the last
unsigned stale = 0;           // held through a play/menu switch: ignored until let go
float lx = 0, ly = 0, rx = 0, ry = 0; // sticks after the dead zone, -1..1
bool padActive = false;     // the pad was the last device used
bool menuMode = false;      // the pointer was shown last frame

// What each held pad button stands for since it was pressed (a key or mouse button), so letting go
// of LB first does not change what a held face button means.
std::map<unsigned, int> latched;
// Keys and mouse buttons the pad holds down now (virtual keys; VK_LBUTTON.. for the mouse).
std::set<int> holding;
bool walkToggle = false, sneakToggle = false;
// Repeats: the D-pad arrows in menus, the scrolling sticks and triggers.
DWORD arrowNext = 0;
int arrowKey = 0;
DWORD wheelNext = 0;
float pointerCarryX = 0, pointerCarryY = 0;
bool arrowNav = false; // the D-pad moved a card's light last (A then confirms it, as Enter does)

// A round dead zone, the rest rescaled to 0..1.
void stick(SHORT x, SHORT y, int zone, float &outX, float &outY) {
    const float fx = x / 32767.0f, fy = y / 32767.0f;
    const float length = std::sqrt(fx * fx + fy * fy), dead = zone / 32767.0f;
    if (length <= dead) { outX = outY = 0.0f; return; }
    const float scaled = (std::min)(1.0f, (length - dead) / (1.0f - dead));
    outX = fx / length * scaled;
    outY = fy / length * scaled;
}

// Hidden-desktop tests: NOVA_PLAYTEST_PAD names a file of lines "ms buttons lx ly rx ry lt rt" (ms after the
// first frame; buttons as XInput's hex word; sticks -32768..32767; triggers 0..255). The pad then plays
// that script instead of reading XInput, and stays connected until the script ends.
struct ScriptStep { DWORD at; XINPUT_GAMEPAD pad; };
std::vector<ScriptStep> script;
bool scriptRead = false, scripted = false;
DWORD scriptStart = 0;
bool scriptState(XINPUT_STATE &out) {
    if (!scriptRead) {
        scriptRead = true;
        wchar_t path[MAX_PATH]{};
        if (GetEnvironmentVariableW(L"NOVA_PLAYTEST_PAD", path, MAX_PATH)) {
            if (FILE *f = _wfopen(path, L"r")) {
                char line[256];
                while (fgets(line, sizeof line, f)) {
                    unsigned long at = 0; unsigned buttons = 0; int lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0;
                    if (std::sscanf(line, "%lu %x %d %d %d %d %d %d", &at, &buttons, &lx, &ly, &rx, &ry, &lt, &rt) >= 2) {
                        ScriptStep step{(DWORD)at, {}};
                        step.pad.wButtons = (WORD)buttons;
                        step.pad.sThumbLX = (SHORT)lx; step.pad.sThumbLY = (SHORT)ly;
                        step.pad.sThumbRX = (SHORT)rx; step.pad.sThumbRY = (SHORT)ry;
                        step.pad.bLeftTrigger = (BYTE)lt; step.pad.bRightTrigger = (BYTE)rt;
                        script.push_back(step);
                    }
                }
                std::fclose(f);
                scripted = !script.empty();
            }
        }
    }
    if (!scripted) return false;
    const DWORD tick = GetTickCount();
    if (!scriptStart) scriptStart = tick;
    const DWORD at = tick - scriptStart;
    if (at > script.back().at + 1000) return false; // the script is over: the pad is unplugged
    out = XINPUT_STATE{};
    for (const auto &step : script) if (step.at <= at) out.Gamepad = step.pad;
    return true;
}

// The scripted test's trace: what the pad sent, next to the script (<script>.trace.txt).
void trace(const char *what, int value) {
    if (!scripted) return;
    static FILE *f = [] {
        wchar_t path[MAX_PATH]{};
        GetEnvironmentVariableW(L"NOVA_PLAYTEST_PAD", path, MAX_PATH);
        return _wfopen((std::wstring(path) + L".trace.txt").c_str(), L"w");
    }();
    if (!f) return;
    POINT p{};
    GetCursorPos(&p);
    std::fprintf(f, "%lu %s %d pointer %ld %ld\n", GetTickCount() - scriptStart, what, value, p.x, p.y);
    std::fflush(f);
}

int deadZoneSetting();
bool poll() {
    load();
    if (scriptState(state)) {
        pad = 0;
    } else if (scripted) {
        pad = -1;
        return false;
    } else if (!getState) return false;
    const DWORD tick = GetTickCount();
    if (scripted) goto read;
    if (pad >= 0) {
        if (getState((DWORD)pad, &state) != ERROR_SUCCESS) { pad = -1; nextScan = tick + 1500; }
    }
    // A missing pad is looked for every 1.5 s (asking an empty slot is slow on some drivers).
    if (pad < 0 && tick >= nextScan) {
        for (DWORD slot = 0; slot < XUSER_MAX_COUNT; ++slot)
            if (getState(slot, &state) == ERROR_SUCCESS) { pad = (int)slot; break; }
        if (pad < 0) nextScan = tick + 1500;
    }
    if (pad < 0) return false;
read:
    const auto &g = state.Gamepad;
    unsigned held = g.wButtons;
    if (g.bLeftTrigger > 40) held |= BtnLT;
    if (g.bRightTrigger > 40) held |= BtnRT;
    stale &= held;
    before = now;
    now = held & ~stale;
    // Patch 717: the dead zone setting (small 15 and 17 percent of the throw, normal XInput's own 24 and 27,
    // large 36 and 38).
    const int zone = deadZoneSetting();
    stick(g.sThumbLX, g.sThumbLY, zone == 0 ? 4900 : zone == 2 ? 11800 : XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE, lx, ly);
    stick(g.sThumbRX, g.sThumbRY, zone == 0 ? 5600 : zone == 2 ? 12500 : XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE, rx, ry);
    return true;
}
bool pressed(unsigned b) { return (now & b) && !(before & b); }

bool mouseKey(int key) { return key == VK_LBUTTON || key == VK_RBUTTON || key == VK_MBUTTON; }

// The key message a keyboard would send (sent straight to the window procedure, so it runs now and
// the frame's own pass sees it, and no stray character is typed).
void sendKey(HWND window, int key, bool down) {
    trace(down ? "keydown" : "keyup", key);
    if (key == VK_MENU) return; // Alt is only sampled (a system key message would open nothing useful)
    UINT scan = MapVirtualKeyW(key == VK_CONTROL ? VK_LCONTROL : key == VK_SHIFT ? VK_LSHIFT : key, MAPVK_VK_TO_VSC_EX);
    LPARAM l = 1 | (LPARAM(scan & 255) << 16) | ((scan >> 8) ? (1L << 24) : 0);
    if (!down) l |= (1L << 30) | (1L << 31);
    SendMessageW(window, down ? WM_KEYDOWN : WM_KEYUP, (WPARAM)key, l);
}
LPARAM pointerAt(HWND window) {
    POINT p;
    GetCursorPos(&p);
    ScreenToClient(window, &p);
    return MAKELPARAM((short)p.x, (short)p.y);
}
void sendButton(HWND window, int key, bool down) {
    trace(down ? "buttondown" : "buttonup", key);
    const UINT message = key == VK_LBUTTON ? (down ? WM_LBUTTONDOWN : WM_LBUTTONUP)
                       : key == VK_RBUTTON ? (down ? WM_RBUTTONDOWN : WM_RBUTTONUP)
                                           : (down ? WM_MBUTTONDOWN : WM_MBUTTONUP);
    WPARAM flags = 0;
    if (holding.count(VK_LBUTTON)) flags |= MK_LBUTTON;
    if (holding.count(VK_RBUTTON)) flags |= MK_RBUTTON;
    if (holding.count(VK_MBUTTON)) flags |= MK_MBUTTON;
    SendMessageW(window, message, flags, pointerAt(window));
}
void sendWheel(HWND window, int steps) {
    if (!steps) return;
    trace("wheel", steps);
    POINT p;
    GetCursorPos(&p);
    SendMessageW(window, WM_MOUSEWHEEL, MAKEWPARAM(0, (short)(steps * WHEEL_DELTA)), MAKELPARAM((short)p.x, (short)p.y));
}
void press(HWND window, int key) {
    if (!key || holding.count(key)) return;
    holding.insert(key);
    if (mouseKey(key)) sendButton(window, key, true); else sendKey(window, key, true);
}
void letGo(HWND window, int key) {
    if (!holding.count(key)) return;
    holding.erase(key);
    if (mouseKey(key)) sendButton(window, key, false); else sendKey(window, key, false);
}
// Holds exactly the wanted keys: newly wanted ones go down, the others come up.
void hold(HWND window, const std::set<int> &wanted) {
    std::vector<int> up;
    for (int key : holding) if (!wanted.count(key)) up.push_back(key);
    for (int key : up) letGo(window, key);
    for (int key : wanted) press(window, key);
}
void releaseAll(HWND window) {
    std::vector<int> all(holding.begin(), holding.end());
    for (int key : all) letGo(window, key);
    latched.clear();
    walkToggle = sneakToggle = false;
    arrowKey = 0;
    arrowNav = false;
}

// The DirectInput keyboard offset of a virtual key, as WollayControls reads it.
void injectKey(int key, unsigned char *keys, unsigned char *buttons) {
    if (key == VK_LBUTTON) { buttons[0] = 0x80; return; }
    if (key == VK_RBUTTON) { buttons[1] = 0x80; return; }
    if (key == VK_MBUTTON) { buttons[2] = 0x80; return; }
    UINT scan = MapVirtualKeyW(key == VK_CONTROL ? VK_LCONTROL : key == VK_SHIFT ? VK_LSHIFT :
                               key == VK_MENU ? VK_LMENU : key, MAPVK_VK_TO_VSC_EX);
    const unsigned offset = (scan & 255u) | ((scan >> 8) ? 128u : 0u);
    if (scan && offset < 256) keys[offset] = 0x80;
}

// --- Play: what each button means ---
// Patch 717: a list of commands, each on one button alone or with LB held (GamepadLayout.h). An action's name
// resolves through the player's own key layout, so the pad presses whatever key the action is on; a fixed key is
// one of the game's own shortcuts; walk and sneak are toggles (a pad has no key to hold for them).
enum Kind { KAction, KKey, KWalk, KSneak };
struct Command { const char *id; const wchar_t *title; Kind kind; const char *action; int key; unsigned button; bool lb; };
const Command commandTable[] = {
    {"jump", L"Jump", KAction, "jump", 0, BtnA, false},
    {"dodge", L"Dodge", KAction, "dodge", 0, BtnB, false},
    {"interact", L"Interact", KAction, "interact", 0, BtnX, false},
    {"pickup", L"Pick up", KAction, "pickup", 0, BtnY, false},
    {"attack", L"Normal attack", KAction, "attack", 0, BtnRT, false},
    {"special", L"Special attack", KAction, "special", 0, BtnLT, false},
    {"dash", L"Dash", KAction, "dash", 0, BtnRB, false},
    {"ability1", L"Ability 1", KAction, "ability1", 0, BtnA, true},
    {"ability2", L"Ability 2", KAction, "ability2", 0, BtnB, true},
    {"ability3", L"Ability 3", KAction, "ability3", 0, BtnX, true},
    {"ability4", L"Ability 4", KAction, "ability4", 0, BtnY, true},
    {"journey", L"Hold / release weapon art", KAction, "journey", 0, BtnRT, true},
    {"quick", L"Quick item", KAction, "quick", 0, BtnUp, false},
    {"inventory", L"Inventory", KKey, nullptr, 'I', BtnDown, false},
    {"pet", L"Call pet", KAction, "pet", 0, BtnLeft, false},
    {"tool", L"Use special item", KAction, "tool", 0, BtnRight, false},
    {"quests", L"Guild jobs", KAction, "quests", 0, BtnUp, true},
    {"crafting", L"Crafting", KKey, nullptr, 'C', BtnDown, true},
    {"ring", L"Item ring", KKey, nullptr, VK_TAB, BtnLeft, true},
    {"pencil", L"Mark underground map", KAction, "pencil", 0, BtnRight, true},
    {"map", L"Map", KKey, nullptr, 'M', BtnView, false},
    {"skills", L"Skills", KKey, nullptr, 'X', BtnView, true},
    {"lamp", L"Lamp", KKey, nullptr, 'F', BtnR3, false},
    {"lifebars", L"Life bars", KKey, nullptr, 'V', BtnR3, true},
    {"walk", L"Walk / climb (press to switch)", KWalk, nullptr, 0, BtnL3, false},
    {"sneak", L"Sneak (press to switch)", KSneak, nullptr, 0, BtnL3, true},
};
constexpr int CommandCount = sizeof(commandTable) / sizeof(commandTable[0]);
// The buttons a command can sit on. LB is the second layer and Menu the game menu: both fixed.
struct Bindable { unsigned button; const wchar_t *name; const char *token; };
const Bindable bindable[] = {
    {BtnA, L"A", "A"}, {BtnB, L"B", "B"}, {BtnX, L"X", "X"}, {BtnY, L"Y", "Y"},
    {BtnRB, L"RB", "RB"}, {BtnLT, L"LT", "LT"}, {BtnRT, L"RT", "RT"}, {BtnL3, L"L3", "L3"}, {BtnR3, L"R3", "R3"},
    {BtnUp, L"D-pad up", "UP"}, {BtnDown, L"D-pad down", "DOWN"}, {BtnLeft, L"D-pad left", "LEFT"},
    {BtnRight, L"D-pad right", "RIGHT"}, {BtnView, L"View", "VIEW"},
};
const Bindable *bindableOf(unsigned button) {
    for (const auto &b : bindable) if (b.button == button) return &b;
    return nullptr;
}
struct Chord { unsigned button = 0; bool lb = false; };
struct Config { layout::Settings settings; std::array<Chord, CommandCount> chords{}; };
Config defaultConfig() {
    Config c;
    for (int i = 0; i < CommandCount; ++i) c.chords[i] = Chord{commandTable[i].button, commandTable[i].lb};
    return c;
}
int commandAt(const Config &c, unsigned button, bool lb) {
    for (int i = 0; i < CommandCount; ++i) if (c.chords[i].button == button && c.chords[i].lb == lb) return i;
    return -1;
}
// A command takes a button; whatever sat there takes the command's old one.
void assign(Config &c, int command, unsigned button, bool lb) {
    if (command < 0 || command >= CommandCount) return;
    const int other = commandAt(c, button, lb);
    if (other >= 0 && other != command) c.chords[other] = c.chords[command];
    c.chords[command] = Chord{button, lb};
}
int stepped(int value, int low, int high) { return (std::max)(low, (std::min)(high, value)); }
Config readConfig() {
    Config c = defaultConfig();
    std::ifstream file("nova/controller.cfg");
    std::string line;
    std::array<bool, CommandCount> named{};
    while (std::getline(file, line)) {
        std::istringstream row(line);
        std::string name;
        if (!(row >> name)) continue;
        if (name == "bind") {
            std::string id, token; int lb = 0;
            if (!(row >> id >> token >> lb)) continue;
            int command = -1;
            for (int i = 0; i < CommandCount; ++i) if (id == commandTable[i].id) command = i;
            if (command < 0) continue;
            unsigned button = 0;
            for (const auto &b : bindable) if (token == b.token) button = b.button;
            if (!button) { c.chords[command] = Chord{}; named[command] = true; continue; }
            // One command to a button: a command the file has not named yet gives way (it is unassigned
            // until its own line), a named one keeps its button and this line is dropped.
            const int other = commandAt(c, button, lb != 0);
            if (other >= 0 && other != command) { if (named[other]) continue; c.chords[other] = Chord{}; }
            c.chords[command] = Chord{button, lb != 0};
            named[command] = true;
            continue;
        }
        int value = 0;
        if (!(row >> value)) continue;
        if (name == "enabled") c.settings.enabled = value ? 1 : 0;
        else if (name == "look") c.settings.look = stepped(value, 50, 200);
        else if (name == "pointer") c.settings.pointer = stepped(value, 50, 200);
        else if (name == "invert") c.settings.invert = value ? 1 : 0;
        else if (name == "deadzone") c.settings.deadzone = stepped(value, 0, 2);
    }
    return c;
}
bool writeConfig(const Config &c) {
    if (!CreateDirectoryW(L"nova", nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    wchar_t temporary[MAX_PATH]{};
    if (!GetTempFileNameW(L"nova", L"nvp", 0, temporary)) return false;
    std::ofstream file(temporary, std::ios::trunc);
    file << "enabled " << c.settings.enabled << "\n" << "look " << c.settings.look << "\n" << "pointer " << c.settings.pointer << "\n"
         << "invert " << c.settings.invert << "\n" << "deadzone " << c.settings.deadzone << "\n";
    for (int i = 0; i < CommandCount; ++i) {
        const Bindable *b = bindableOf(c.chords[i].button);
        file << "bind " << commandTable[i].id << " " << (b ? b->token : "NONE") << " " << (c.chords[i].lb ? 1 : 0) << "\n";
    }
    file.close();
    if (file && MoveFileExW(temporary, L"nova/controller.cfg", MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(temporary);
    return false;
}
Config &config() { static Config c = readConfig(); return c; }
Config draftConfig;       // the Controller page's working copy
int captureCommand = -1;  // the page waits for a button for this command
int deadZoneSetting() { return config().settings.deadzone; }
// The key a command presses (none for the two toggles).
int commandKey(const Command &c) { return c.kind == KAction ? controls::binding(c.action) : c.kind == KKey ? c.key : 0; }
std::wstring chordName(const Chord &c, const wchar_t *join) {
    const Bindable *b = bindableOf(c.button);
    if (!b) return {};
    return (c.lb ? std::wstring(L"LB") + join : std::wstring()) + b->name;
}

bool keyboardCard(GameController &g) {
    return escort_choice::isOpen() || downed::decisionOpen() || legacy::decisionOpen() || forge_review::isOpen() || ware_card::isOpen() ||
           reedwake::isOpen() || choir::isOpen() || cook_give::isOpen() || waystones::isOpen() || arena_view::isOpen() || sea_ships::yardOpen() || rumors::talkOpen() ||
           guild_board::menuOpen() || guild_board::cardOpen() || cook_pot::isOpen() || g.m_skillsOpen;
}
// B in a menu closes what is open: a card or the skill book takes Esc, the inventory, crafting and the
// map their own keys (Esc there would open the game menu over them).
int backKey(GameController &g) {
    if (controls::editing() || keyboardCard(g)) return VK_ESCAPE;
    if (g.m_chatWidget && g.m_chatWidget->m_typeboxActive) return VK_ESCAPE;
    if (g.m_inventoryNode && g.m_inventoryNode->isVisible()) return 'I';
    if (g.m_craftingNode && g.m_craftingNode->isVisible()) return 'C';
    if (g.m_mapOpen) return 'M';
    return VK_ESCAPE;
}

void playFrame(GameController &g, HWND window, unsigned char *keys, unsigned char *buttons) {
    const bool lb = (now & BtnLB) != 0;
    const Config &cfg = config();
    for (const auto &b : bindable) {
        if (pressed(b.button)) {
            // With LB held the button's second-layer command, or its own when that layer holds nothing.
            int command = commandAt(cfg, b.button, lb);
            if (command < 0 && lb) command = commandAt(cfg, b.button, false);
            int key = 0;
            if (command >= 0) {
                const Command &c = commandTable[command];
                if (c.kind == KWalk) walkToggle = !walkToggle;
                else if (c.kind == KSneak) sneakToggle = !sneakToggle;
                else key = commandKey(c);
            }
            latched[b.button] = key;
        }
        if (!(now & b.button)) latched.erase(b.button);
    }
    // The Menu button is fixed: the game menu, with LB the key guide.
    if (pressed(BtnStart)) latched[BtnStart] = lb ? VK_F1 : VK_ESCAPE;
    if (!(now & BtnStart)) latched.erase(BtnStart);
    // LB itself is only the second layer; a face button pressed before it keeps its own meaning.
    latched.erase(BtnLB);
    std::set<int> wanted;
    for (const auto &l : latched) if (l.second) wanted.insert(l.second);
    if (walkToggle) wanted.insert(controls::binding("climb"));
    if (sneakToggle) wanted.insert(controls::binding("sneak"));
    wanted.erase(0);
    hold(window, wanted);
    for (int key : holding) injectKey(key, keys, buttons);
    // LB and the right stick's vertical: the camera's zoom (a wheel step every 90-200 ms).
    const DWORD tick = GetTickCount();
    if (lb && std::fabs(ry) > 0.35f) {
        if (tick >= wheelNext) {
            sendWheel(window, ry > 0 ? 1 : -1);
            wheelNext = tick + (DWORD)(200 - 110 * std::fabs(ry));
        }
    } else {
        wheelNext = 0;
    }
    (void)g;
}

// --- The on-screen keyboard (2.2.228) ---
// "Full controller support" has to cover the places the game asks for writing: a character's name, a world's
// name and seed, a server's address, the chat line. While the pad is the device in use and one of those has
// the caret, a keyboard stands on the screen. Its keys are pointed at with the left stick and pressed with A,
// like every other button in the menus, or walked with the D-pad (the pointer goes with the lit key);
// X deletes, Y is the space bar, LB is Shift, Menu (or Done) finishes and B puts the keyboard away. What it
// types goes to the window as characters, the way a keyboard's would, so every text field takes it.
struct Osk {
    bool shown = false, top = false, shift = false;
    int row = 1, col = 0;
    DWORD eraseNext = 0;
};
Osk osk;

constexpr int OskRows = 4, OskCols = 10;
const wchar_t *const oskPlain[OskRows] = {L"1234567890", L"qwertyuiop", L"asdfghjkl'", L"zxcvbnm,.-"};
const wchar_t *const oskShifted[OskRows] = {L"!@#$%^&*()", L"QWERTYUIOP", L"ASDFGHJKL\"", L"ZXCVBNM?:_"};
enum OskKey { OskLetter = 0, OskShiftKey, OskSpace, OskErase, OskDone };
struct OskCell { skin::Rect r; int row, col, special, span; };
struct OskBoard { skin::Rect box, line; float k = 1.f; std::vector<OskCell> cells; };

plasma::Edit *focusedEdit(GameController &g) {
    plasma::Widget *w = g.m_engine ? g.m_engine->getFocusWidget() : nullptr;
    return w && w->m_enabled ? dynamic_cast<plasma::Edit *>(w) : nullptr;
}
bool chatTyping(GameController &g) { return g.m_chatWidget && g.m_chatWidget->m_typeboxActive; }
bool textTarget(GameController &g) { return focusedEdit(g) || chatTyping(g); }
std::wstring typedText(GameController &g) {
    if (auto *edit = focusedEdit(g)) return edit->m_textShape ? edit->m_textShape->m_string.value() : std::wstring();
    if (chatTyping(g)) return g.m_chatWidget->m_typeboxText;
    return {};
}
OskBoard oskLayout(GameController &g) {
    OskBoard b;
    const float W = (float)g.m_windowWidth, H = (float)g.m_windowHeight;
    b.k = (std::max)(.6f, (std::min)((std::min)(2.2f, H / 640.0f), (W - 16.0f) / 404.0f));
    const float k = b.k, pad = 12 * k, key = 34 * k, keyH = 28 * k, gap = 4 * k, lineH = 24 * k;
    const float w = OskCols * key + (OskCols - 1) * gap + 2 * pad;
    const float h = pad + lineH + 8 * k + 5 * keyH + 4 * gap + 20 * k + pad * .75f;
    const float x = std::floor((W - w) * .5f), y = osk.top ? std::floor(10 * k) : std::floor(H - h - 10 * k);
    b.box = skin::Rect{x, y, w, h};
    b.line = skin::Rect{x + pad, y + pad, w - 2 * pad, lineH};
    const float top = y + pad + lineH + 8 * k;
    for (int r = 0; r < OskRows; ++r)
        for (int c = 0; c < OskCols; ++c)
            b.cells.push_back({skin::Rect{x + pad + c * (key + gap), top + r * (keyH + gap), key, keyH}, r, c, OskLetter, 1});
    // The foot: Shift, the space bar, Delete, Done.
    const int span[4] = {2, 4, 2, 2};
    for (int i = 0, c = 0; i < 4; c += span[i], ++i)
        b.cells.push_back({skin::Rect{x + pad + c * (key + gap), top + OskRows * (keyH + gap), span[i] * key + (span[i] - 1) * gap, keyH},
                           OskRows, c, OskShiftKey + i, span[i]});
    return b;
}
POINT clientPointer(HWND window) {
    POINT p;
    GetCursorPos(&p);
    ScreenToClient(window, &p);
    return p;
}
const OskCell *oskCellAt(const OskBoard &b, float px, float py) {
    for (const auto &c : b.cells)
        if (px >= c.r.x && px < c.r.x + c.r.w && py >= c.r.y && py < c.r.y + c.r.h) return &c;
    return nullptr;
}
const OskCell *oskLit(const OskBoard &b) {
    for (const auto &c : b.cells)
        if (c.row == osk.row && osk.col >= c.col && osk.col < c.col + c.span) return &c;
    return nullptr;
}
void typeChar(HWND window, wchar_t ch) {
    trace("char", (int)ch);
    SendMessageW(window, WM_CHAR, (WPARAM)ch, 1);
}
void oskErase(HWND window) {
    trace("erase", 0);
    sendKey(window, VK_BACK, true);
    SendMessageW(window, WM_CHAR, (WPARAM)VK_BACK, 1);
    sendKey(window, VK_BACK, false);
}
void oskDone(HWND window) {
    sendKey(window, VK_RETURN, true);
    sendKey(window, VK_RETURN, false);
}
void oskPress(GameController &g, HWND window, const OskCell &c) {
    osk.row = c.row;
    osk.col = (std::max)(c.col, (std::min)(osk.col, c.col + c.span - 1));
    switch (c.special) {
    case OskShiftKey: osk.shift = !osk.shift; break;
    case OskSpace: typeChar(window, L' '); break;
    case OskErase: oskErase(window); break;
    case OskDone: oskDone(window); break;
    default: {
        const wchar_t ch = (osk.shift ? oskShifted : oskPlain)[c.row][c.col];
        typeChar(window, ch);
        // Shift holds for one letter (a name's capital), as a phone's does.
        if (osk.shift && ((ch >= L'A' && ch <= L'Z') || c.row == 0 || ch == L'"' || ch == L'?' || ch == L':' || ch == L'_')) osk.shift = false;
        break;
    }
    }
    (void)g;
}
// The keyboard's own frame: true while it is up (the menu's own A, X, Y, LB, B, Menu and D-pad are then its).
bool oskFrame(GameController &g, HWND window) {
    const bool want = padActive && textTarget(g);
    if (!want) { osk.shown = false; return false; }
    const POINT p = clientPointer(window);
    if (!osk.shown) {
        // Away from the field that was just clicked: over the top half when the pointer is in the lower one.
        osk = Osk{};
        osk.shown = true;
        osk.top = chatTyping(g) || p.y > g.m_windowHeight / 2;
        osk.shift = typedText(g).empty();
        trace("keyboard", 1);
    }
    const OskBoard board = oskLayout(g);
    const DWORD tick = GetTickCount();
    const float px = (float)p.x, py = (float)p.y;
    const bool over = px >= board.box.x && px < board.box.x + board.box.w && py >= board.box.y && py < board.box.y + board.box.h;
    if (pressed(BtnA)) {
        if (const OskCell *c = oskCellAt(board, px, py)) oskPress(g, window, *c);
        else if (!over) latched[BtnA] = VK_LBUTTON; // a click outside is an ordinary click (another field, a button)
    }
    if (pressed(BtnX)) { oskErase(window); osk.eraseNext = tick + 380; }
    else if ((now & BtnX) && tick >= osk.eraseNext) { oskErase(window); osk.eraseNext = tick + 90; }
    if (pressed(BtnY)) typeChar(window, L' ');
    if (pressed(BtnLB)) osk.shift = !osk.shift;
    if (pressed(BtnStart)) oskDone(window);
    if (pressed(BtnB)) {
        if (focusedEdit(g)) g.m_engine->setFocusWidget(nullptr); // the field keeps what was written
        else latched[BtnB] = VK_ESCAPE;                          // the chat line closes
    }
    if (pressed(BtnRB)) latched[BtnRB] = VK_TAB;
    // The D-pad walks the keys, repeating while held; the pointer goes with the lit key.
    const int arrow = (now & BtnUp) ? VK_UP : (now & BtnDown) ? VK_DOWN : (now & BtnLeft) ? VK_LEFT
                    : (now & BtnRight) ? VK_RIGHT : 0;
    bool step = false;
    if (arrow != arrowKey) { arrowKey = arrow; if (arrow) { step = true; arrowNext = tick + 380; } }
    else if (arrow && tick >= arrowNext) { step = true; arrowNext = tick + 120; }
    if (step) {
        // Start from the key under the pointer, if it is on one.
        if (const OskCell *c = oskCellAt(board, px, py)) {
            osk.row = c->row;
            if (osk.col < c->col || osk.col >= c->col + c->span) osk.col = c->col;
        }
        if (arrow == VK_UP) osk.row = (osk.row + OskRows) % (OskRows + 1);
        else if (arrow == VK_DOWN) osk.row = (osk.row + 1) % (OskRows + 1);
        else {
            const int way = arrow == VK_LEFT ? -1 : 1;
            if (osk.row < OskRows) osk.col = (osk.col + way + OskCols) % OskCols;
            else if (const OskCell *lit = oskLit(board))
                osk.col = way < 0 ? (lit->col + OskCols - 1) % OskCols : (lit->col + lit->span) % OskCols;
        }
        if (const OskCell *lit = oskLit(board)) {
            POINT to{(LONG)(lit->r.x + lit->r.w * .5f), (LONG)(lit->r.y + lit->r.h * .5f)};
            ClientToScreen(window, &to);
            SetCursorPos(to.x, to.y);
        }
    }
    return true;
}

void menuFrame(GameController &g, HWND window, unsigned char *keys, unsigned char *buttons, bool fullscreen) {
    const bool lb = (now & BtnLB) != 0;
    // The pointer: the left stick, eased (small tilts aim, a full tilt crosses the screen in about a second).
    {
        static DWORD last = GetTickCount();
        const DWORD tick = GetTickCount();
        const float seconds = (std::min)(0.05f, (tick - last) / 1000.0f);
        last = tick;
        const float magnitude = std::sqrt(lx * lx + ly * ly);
        if (magnitude > 0.0f) {
            const float speed = (float)(std::max)(480, g.m_windowHeight) * 1.15f * magnitude * magnitude *
                                (config().settings.pointer / 100.0f); // patch 717: the pointer speed setting
            pointerCarryX += lx / magnitude * speed * seconds * magnitude;
            pointerCarryY -= ly / magnitude * speed * seconds * magnitude;
            const int dx = (int)pointerCarryX, dy = (int)pointerCarryY;
            pointerCarryX -= dx;
            pointerCarryY -= dy;
            if (dx || dy) {
                arrowNav = false;
                POINT p;
                GetCursorPos(&p);
                RECT client;
                GetClientRect(window, &client);
                POINT topLeft{0, 0}, bottomRight{client.right - 1, client.bottom - 1};
                ClientToScreen(window, &topLeft);
                ClientToScreen(window, &bottomRight);
                p.x = (std::max)(topLeft.x, (std::min)(bottomRight.x, p.x + dx));
                p.y = (std::max)(topLeft.y, (std::min)(bottomRight.y, p.y + dy));
                SetCursorPos(p.x, p.y);
            }
        } else {
            pointerCarryX = pointerCarryY = 0;
        }
    }
    (void)fullscreen;
    // 2.2.228: while a text field has the caret the on-screen keyboard takes the buttons (oskFrame).
    const bool typing = oskFrame(g, window);
    const bool card = keyboardCard(g) || controls::editing(); // patch 717: the controls editor is walked the same way
    if (!card || typing) arrowNav = false;
    if (!typing) {
        // After the D-pad has moved a card's light, A takes the lit line (as Enter does) and not whatever the
        // pointer happens to rest on; moving the pointer hands A back to it.
        if (pressed(BtnA)) latched[BtnA] = arrowNav ? VK_RETURN : VK_LBUTTON;
        if (pressed(BtnX)) latched[BtnX] = VK_RBUTTON;
        if (pressed(BtnY)) latched[BtnY] = card ? VK_RETURN : VK_MBUTTON;
        if (pressed(BtnB)) latched[BtnB] = lb ? VK_BACK : backKey(g);
        if (pressed(BtnStart)) latched[BtnStart] = backKey(g) == 'M' ? 'M' : VK_ESCAPE;
        if (pressed(BtnRB)) latched[BtnRB] = VK_TAB;
    }
    if (pressed(BtnView) && !typing) latched[BtnView] = 'M';
    for (unsigned b : AllButtons) if (!(now & b)) latched.erase(b);
    std::set<int> wanted;
    for (const auto &l : latched) if (l.second) wanted.insert(l.second);
    if (lb && !typing) wanted.insert(VK_SHIFT);
    hold(window, wanted);
    for (int key : holding) injectKey(key, keys, buttons);
    // The D-pad: arrow keys, repeating while held (first repeat after 380 ms, then every 110 ms).
    const DWORD tick = GetTickCount();
    const int arrow = (now & BtnUp) ? VK_UP : (now & BtnDown) ? VK_DOWN : (now & BtnLeft) ? VK_LEFT
                    : (now & BtnRight) ? VK_RIGHT : 0;
    if (typing) {
        // the keyboard's own (oskFrame)
    } else if (arrow != arrowKey) {
        arrowKey = arrow;
        if (arrow) { sendKey(window, arrow, true); sendKey(window, arrow, false); arrowNext = tick + 380; arrowNav = card; }
    } else if (arrow && tick >= arrowNext) {
        sendKey(window, arrow, true);
        sendKey(window, arrow, false);
        arrowNext = tick + 110;
    }
    // Scrolling: the right stick, or the triggers (RT up, LT down).
    float scroll = std::fabs(ry) > 0.3f ? ry : 0.0f;
    if (now & BtnRT) scroll = 1.0f;
    if (now & BtnLT) scroll = -1.0f;
    if (scroll != 0.0f) {
        if (tick >= wheelNext) {
            sendWheel(window, scroll > 0 ? 1 : -1);
            wheelNext = tick + (DWORD)(220 - 140 * std::fabs(scroll));
        }
    } else {
        wheelNext = 0;
    }
}

} // namespace

void frame(GameController &game, HWND window, unsigned char *keys, unsigned char *buttons, bool realInput,
           bool fullscreen) {
    if (!poll()) {
        if (padActive || !holding.empty()) releaseAll(window);
        padActive = false;
        return;
    }
    // Patch 717: the Controller page waits for a button (GamepadLayout.h capture). The next one pressed goes to
    // the command, with LB held to its second layer; Menu leaves it as it was. Nothing else answers meanwhile.
    if (captureCommand >= 0) {
        if (!holding.empty()) releaseAll(window);
        bool done = pressed(BtnStart);
        if (!done)
            for (const auto &b : bindable)
                if (pressed(b.button)) { assign(draftConfig, captureCommand, b.button, (now & BtnLB) != 0); done = true; break; }
        if (done) {
            trace("captured", captureCommand);
            captureCommand = -1;
            stale |= now; // what is still held does nothing until it is pressed again
            now = before = 0;
        }
        return;
    }
    // Switched off on its page: the pad is left alone.
    if (!config().settings.enabled) {
        if (padActive || !holding.empty()) releaseAll(window);
        padActive = false;
        return;
    }
    const bool touched = now != 0 || lx != 0 || ly != 0 || rx != 0 || ry != 0;
    if (touched) padActive = true;
    else if (realInput) padActive = false;
    const bool menu = game.isCursorVisible();
    if (menu != menuMode) {
        // Switching between play and a menu lets go of everything, so nothing stays pressed underneath.
        releaseAll(window);
        menuMode = menu;
        osk.shown = false;
        trace(menu ? "mode-menu" : "mode-play", 0);
        // A button still held from before the switch does nothing until it is pressed again.
        stale |= now;
        now = before = 0;
        wheelNext = 0;
    }
    if (menu) menuFrame(game, window, keys, buttons, fullscreen);
    else playFrame(game, window, keys, buttons);
}

void sticks(GameController &game) {
    const auto &set = config().settings;
    if (pad < 0 || !set.enabled || captureCommand >= 0 || game.isCursorVisible()) return;
    // The camera turns with the right stick (LB held: its vertical zooms instead).
    const bool lb = (now & BtnLB) != 0;
    if (lx != 0 || ly != 0)
        game.m_moveStick = plasma::Vector<2, int>((int)(lx * 32767.0f), (int)(ly * 32767.0f));
    const float lookY = lb ? 0.0f : set.invert ? -ry : ry;
    if (rx != 0 || lookY != 0) {
        // Alpha cubes the stick (GameController::update); a square root first makes it a gentle square.
        // Patch 717: the camera speed setting scales the turn itself (its cube root goes in before Alpha's cube).
        auto shape = [](float v) { return v < 0 ? -std::sqrt(-v) : std::sqrt(v); };
        const float gain = std::cbrt(set.look / 100.0f);
        game.m_lookStick = plasma::Vector<2, int>((int)(shape(rx) * 32767.0f * gain), (int)(shape(lookY) * 32767.0f * gain));
    }
}

void release(HWND window) {
    releaseAll(window);
    now = before = 0;
}

bool active() { return padActive && pad >= 0; }

std::wstring keyName(int key) {
    if (!key) return {};
    // The command that presses this key: a first-layer button before an LB one, actions before fixed shortcuts.
    const Config &cfg = config();
    for (int layer = 0; layer < 2; ++layer)
        for (int kind : {(int)KAction, (int)KKey})
            for (int i = 0; i < CommandCount; ++i) {
                const Command &c = commandTable[i];
                if ((int)c.kind == kind && cfg.chords[i].button && cfg.chords[i].lb == (layer == 1) && commandKey(c) == key)
                    return chordName(cfg.chords[i], L"+");
            }
    for (const char *move : {"forward", "back", "left", "right"})
        if (key == controls::binding(move)) return L"Left stick";
    for (int i = 0; i < CommandCount; ++i) {
        const Command &c = commandTable[i];
        if ((c.kind == KWalk && key == controls::binding("climb")) || (c.kind == KSneak && key == controls::binding("sneak")))
            return chordName(cfg.chords[i], L"+");
    }
    if (key == VK_ESCAPE) return L"Menu";
    if (key == VK_F1) return L"LB+Menu";
    if (key == VK_RETURN) return L"Y";
    if (key == VK_SHIFT) return L"RB";
    return {};
}

bool keyboardShown() { return osk.shown && menuMode && padActive && pad >= 0; }

// The keyboard itself: a glass card with the line being written at its head, the keys, and what each button
// does along its foot. Called with the window's drawing begun (nova::hud), under the pointer.
void drawKeyboard(GameController &g) {
    if (!keyboardShown() || !menuMode || !textTarget(g)) return;
    const OskBoard board = oskLayout(g);
    auto &st = skin::state();
    const float keepAlpha = st.alpha, keepK = st.k;
    skin::useEngine(g.m_engine);
    st.k = board.k;
    const float k = board.k;
    const auto pointer = g.m_engine->getPointer();
    const float px = pointer[0], py = pointer[1];
    const OskCell *under = oskCellAt(board, px, py);
    skin::card(board.box, 0, 0);
    skin::well(board.line, false, 0, false);
    const bool held = (now & BtnA) != 0;
    for (const auto &c : board.cells) {
        const bool hover = under == &c;
        skin::button(c.r, hover, hover && held, c.special == OskDone || (c.special == OskShiftKey && osk.shift));
    }
    skin::flush(true, true);
    // The line being written, its end kept in view, and a caret.
    {
        std::wstring line = typedText(g);
        const float room = board.line.w - 16 * k;
        while (!line.empty() && skin::textWidth(line, 11.f) > room) line.erase(line.begin());
        const float tx = board.line.x + 8 * k, ty = board.line.y + board.line.h * .5f + 4 * k;
        skin::text(line, tx, ty, 11.f, skin::pal::ink, 0, true, 2.f);
        if ((GetTickCount() / 500) % 2 == 0) {
            skin::fill(tx + skin::textWidth(line, 11.f) + 2 * k, board.line.y + 5 * k, (std::max)(1.f, 1.5f * k), board.line.h - 10 * k, skin::pal::ink);
            skin::flush(true, true);
        }
    }
    for (const auto &c : board.cells) {
        std::wstring label;
        switch (c.special) {
        case OskShiftKey: label = L"Shift"; break;
        case OskSpace: label = L"Space"; break;
        case OskErase: label = L"Delete"; break;
        case OskDone: label = L"Done"; break;
        default: label = std::wstring(1, (osk.shift ? oskShifted : oskPlain)[c.row][c.col]); break;
        }
        skin::text(label, c.r.x + c.r.w * .5f, c.r.y + c.r.h * .5f + 4 * k, c.special ? 9.f : 11.f,
                   c.special == OskShiftKey && osk.shift ? skin::pal::gold : skin::pal::ink, 1, true, 2.f);
    }
    skin::text(L"A type    X delete    Y space    LB shift    Menu done    B close", board.box.x + board.box.w * .5f,
               board.box.y + board.box.h - 9 * k, 8.f, skin::pal::muted, 1, true, 2.f);
    st.alpha = keepAlpha;
    st.k = keepK;
}

const wchar_t *hint(const wchar_t *keyboard, const wchar_t *padText) { return active() ? padText : keyboard; }
std::wstring hint(const std::wstring &keyboard, const std::wstring &padText) { return active() ? padText : keyboard; }

// Patch 717: the Controller page's side of the layout (GamepadLayout.h).
namespace layout {
int commands() { return CommandCount; }
const wchar_t *title(int command) { return command >= 0 && command < CommandCount ? commandTable[command].title : L""; }
void beginEdit() { draftConfig = config(); captureCommand = -1; }
void resetDraft() { draftConfig = defaultConfig(); captureCommand = -1; }
bool commit() {
    captureCommand = -1;
    if (!writeConfig(draftConfig)) return false;
    config() = draftConfig;
    return true;
}
void discard() { captureCommand = -1; }
Settings &draft() { return draftConfig.settings; }
std::wstring chord(int command) {
    if (command < 0 || command >= CommandCount) return {};
    const std::wstring name = chordName(draftConfig.chords[command], L" + ");
    return name.empty() ? L"Unassigned" : name;
}
void capture(int command) { captureCommand = command >= 0 && command < CommandCount ? command : -1; }
bool capturing() { return captureCommand >= 0; }
bool connected() { return pad >= 0; }
// Patch 727: the Controller page's picture (GamepadLayout.h).
int buttons() { return int(sizeof(bindable) / sizeof(bindable[0])); }
const wchar_t *buttonName(int button) { return button >= 0 && button < buttons() ? bindable[button].name : L""; }
int commandOn(int button, bool lb) {
    if (button < 0 || button >= buttons()) return -1;
    return commandAt(draftConfig, bindable[button].button, lb);
}
void place(int command, int button, bool lb) {
    if (button < 0 || button >= buttons()) return;
    captureCommand = -1;
    if (command < 0) {
        const int there = commandAt(draftConfig, bindable[button].button, lb);
        if (there >= 0) draftConfig.chords[there] = Chord{};
        return;
    }
    assign(draftConfig, command, bindable[button].button, lb);
}
bool held(int button) { return pad >= 0 && button >= 0 && button < buttons() && (now & bindable[button].button) != 0; }
}

} // namespace gamepad
} // namespace cube
#endif
