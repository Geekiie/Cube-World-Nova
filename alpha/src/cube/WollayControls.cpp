#include "cube/WollayControls.h"
#include "cube/Gamepad.h" // 2.2.224: the prompts name the controller's buttons while it is in use
#include "cube/GamepadLayout.h" // patch 717: the editor's Controller page
#include "cube/ControllerPage.h"
#include "cube/GameController.h"
#include "cube/NovaFrame.h"
#include "cube/SkillTreeFx.h" // 2.2.18: sneak and crawl are rogue skills
#include <vector>
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/ScalableFont.h"
#include "plasma/Node.h"
#include <cmath>
#include <windows.h>
#include <d3d9.h>
#include <array>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <fstream>
#include <sstream>
#include <mutex>
#include <utility>

namespace cube {
namespace controls {
namespace {
struct Action { const char *id; const wchar_t *title; int slot; int initial; };
constexpr Action actions[] = {
    {"attack", L"Normal attack", InputMouseLeft, VK_LBUTTON},
    {"special", L"Special attack", InputMouseRight, VK_RBUTTON},
    {"ability1", L"Ability 1", InputKey1, '1'}, {"ability2", L"Ability 2", InputKey2, '2'},
    {"ability3", L"Ability 3", InputKey3, '3'}, {"ability4", L"Ability 4", InputKey4, '4'},
    {"dodge", L"Dodge", InputMouseMiddle, VK_MBUTTON},
    {"forward", L"Move forward", InputKeyW, 'W'}, {"back", L"Move backward", InputKeyS, 'S'},
    {"left", L"Move left", InputKeyA, 'A'}, {"right", L"Move right", InputKeyD, 'D'},
    // Alpha's two keys: R for every world interaction (people, shops, doors, chests, signs, seats,
    // beds, stations, card confirms), E only for picking up items on the ground.
    {"interact", L"Interact", InputKeyR, 'R'}, {"pet", L"Call pet", InputKeyT, 'T'},
    {"pickup", L"Pick up", InputKeyE, 'E'}, {"jump", L"Jump", InputKeySpace, VK_SPACE},
    // 2.2.16: Ctrl walks (Alpha's Shift walk moved here; the id stays "climb" so saved layouts load);
    // pushed against a wall, or in the air at one, it still climbs as in Alpha.
    {"climb", L"Walk / climb", InputKeyControl, VK_CONTROL}, {"journal", L"Quest journal", -1, 'J'},
    // Alpha's own special-slot key (G opened the hang glider and boarded the boat). Every
    // special item answers it: rod, boat, glider and net, reed pipe, camp roll, cliff hook,
    // votive wing and the oath token.
    {"tool", L"Use special item", -1, 'G'},
    {"journey", L"Hold / release weapon art", -1, VK_OEM_5},
    {"quick", L"Quick item", InputKeyQ, 'Q'},
    // 2.2.11: the guild journal (held guild jobs, their places and markers; GuildMenuView.inl).
    {"quests", L"Guild jobs", -1, 'K'},
    // 2.2.15: a dash (CombatMoves.h). Shift's other uses (Shift+R, Shift+special item, the healer's
    // self target) stay on Left Shift whatever this key is.
    {"dash", L"Dash", -1, VK_SHIFT},
    // 2.2.16: Left Alt sneaks; with the walk key it crawls. main.cpp refuses Alt's window-menu loop.
    {"sneak", L"Sneak, rogues (with walk: crawl)", -1, VK_MENU}, // 2.2.18: a rogue skill
    {"pencil", L"Mark underground map", -1, 'P'}
};
constexpr int count = sizeof(actions) / sizeof(actions[0]);
using Layout = std::array<int, count>;
Layout defaults() {
    Layout result{};
    for (int i = 0; i < count; ++i) result[i] = actions[i].initial;
    return result;
}
int index(const std::string &id) {
    for (int i = 0; i < count; ++i) if (id == actions[i].id) return i;
    return -1;
}
bool valid(int key) {
    // Keep system, chat, inventory, skill tree, map and lamp shortcuts available.
    if (key >= 'A' && key <= 'Z') return std::strchr("BCFHILMOVX", key) == nullptr;
    return (key >= '0' && key <= '9') || (key >= VK_F2 && key <= VK_F6) ||
           (key >= VK_F9 && key <= VK_F12) || key == VK_LBUTTON || key == VK_RBUTTON ||
           key == VK_MBUTTON || key == VK_SPACE || key == VK_CONTROL || key == VK_SHIFT || key == VK_MENU || key == VK_OEM_4 ||
           key == VK_OEM_6 || key == VK_OEM_1 || key == VK_OEM_7 || key == VK_OEM_5;
}
Layout readLayout(std::istream &file) {
    Layout result=defaults(),requested{};
    std::string line;
    while(std::getline(file,line)) {
        std::istringstream row(line);
        std::string name,tail;int key=0;
        if(!(row>>name>>key) || !valid(key) || (row>>tail && tail.front()!='#'))continue;
        const int i=index(name);
        if(i>=0)requested[i]=key;
    }
    // A partial old file is equivalent to making these individual swaps in the Controls page.
    // Only one explicit choice can own a key. Later actions still retain their other valid choices.
    std::array<bool,256> claimed{};
    for(int i=0;i<count;++i) {
        const int key=requested[i];
        if(!key || claimed[key])continue;
        auto other=std::find(result.begin(),result.end(),key);
        if(other!=result.end())std::swap(result[i],*other);
        else result[i]=key;
        claimed[key]=true;
    }
    return result;
}
Layout load() {
    std::ifstream file("nova/controls.cfg");
    return readLayout(file);
}
bool writeLayout(const Layout &layout) {
    if(!CreateDirectoryW(L"nova",nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS)return false;
    wchar_t temporary[MAX_PATH]{};
    if(!GetTempFileNameW(L"nova",L"nvc",0,temporary))return false;
    std::ofstream file(temporary,std::ios::trunc);
    for(int i=0;i<count;++i)file<<actions[i].id<<" "<<layout[i]<<"\n";
    file.close();
    if(file && MoveFileExW(temporary,L"nova/controls.cfg",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    DeleteFileW(temporary);return false;
}
Layout &active() { static Layout result = load(); return result; }
// 2.2.17: the retired quest ledger's key ("journal") keeps its saved binding for the scripts but is no
// longer listed in the controls editor or the key guide. Editor rows map to actions through these.
bool listed(int i) { return std::strcmp(actions[i].id, "journal") != 0; }
int shownRows() { int n = 0; for (int i = 0; i < count; ++i) n += listed(i) ? 1 : 0; return n; }
int actionAt(int row) {
    for (int i = 0; i < count; ++i)
        if (listed(i) && row-- == 0) return i;
    return 0;
}
std::mutex layoutMutex;
unsigned int layoutRevision = 1;
Layout draft;
bool opened = false, waiting = false;
int selected = 0, left = 0, top = 0, width = 400, row = 18;
std::wstring status;
bool suppressed[256]{};
constexpr int footerRows = 3;
struct View {
    int first=0,visible=1,step=18;
    void fit(int height,int total,int focus) {
        // Short windows page the list before its key labels shrink below twelve pixels.
        step=(std::clamp)((height-14)/(total+5),16,22);
        visible=(std::clamp)((height-14)/step-5,1,total);
        if(focus>=0 && focus<total) {
            first=(std::min)(first,focus);
            first=(std::max)(first,focus-visible+1);
        }
        first=(std::clamp)(first,0,total-visible);
    }
    int clicked(int offset,int x,int width,int total) const {
        if(offset<0 || x<0 || x>=width || width<=0)return -1;
        const int line=offset/step;
        if(line<visible)return first+line;
        if(line==visible+1)return total+x*3/width;
        return -1;
    }
} view;
int wheelCarry=0;
// Patch 717 (the player: "I went in the controls menu and don't see anything for it"): the editor's second page, the
// controller (GamepadLayout.h). Its rows are the pad's settings, a row for each command's button, then the
// fixed ones for reading. A tab under the title, or Tab (RB on the pad), changes page.
int page = 0; // 0 keyboard and mouse, 1 controller
constexpr int padSettings = 5;
const std::pair<const wchar_t *, const wchar_t *> padFixed[] = {
    {L"Move", L"Left stick"},
    {L"Camera", L"Right stick"},
    {L"Second layer (hold)", L"LB"},
    {L"Zoom", L"LB + right stick"},
    {L"Game menu", L"Menu"},
    {L"Key guide", L"LB + Menu"},
};
constexpr int padFixedRows = sizeof(padFixed) / sizeof(padFixed[0]);
int padRows() { return padSettings + gamepad::layout::commands() + padFixedRows; }
int listRows() { return page == 1 ? padRows() : shownRows(); }
std::wstring padTitle(int which) {
    static const wchar_t *settings[padSettings] = {L"Controller", L"Camera speed", L"Menu pointer speed",
                                                   L"Invert camera up and down", L"Stick dead zone"};
    if (which < padSettings) return settings[which];
    which -= padSettings;
    if (which < gamepad::layout::commands()) return gamepad::layout::title(which);
    which -= gamepad::layout::commands();
    return which < padFixedRows ? padFixed[which].first : L"";
}
std::wstring padValue(int which) {
    const auto &s = gamepad::layout::draft();
    switch (which) {
    case 0: return !s.enabled ? L"Off" : gamepad::layout::connected() ? L"On, connected" : L"On, none found";
    case 1: return std::to_wstring(s.look) + L"%";
    case 2: return std::to_wstring(s.pointer) + L"%";
    case 3: return s.invert ? L"On" : L"Off";
    case 4: return s.deadzone == 0 ? L"Small" : s.deadzone == 2 ? L"Large" : L"Normal";
    }
    which -= padSettings;
    if (which < gamepad::layout::commands()) return gamepad::layout::chord(which);
    which -= gamepad::layout::commands();
    return which < padFixedRows ? padFixed[which].second : L"";
}
// A setting one step on (Enter or a click, going round) or one step either way (Left and Right, stopping
// at the ends).
void padAdjust(int which, int direction, bool wrap) {
    auto &s = gamepad::layout::draft();
    auto step = [&](int &value, int low, int high, int by) {
        value += direction * by;
        if (value > high) value = wrap ? low : high;
        if (value < low) value = wrap ? high : low;
    };
    switch (which) {
    case 0: s.enabled = s.enabled ? 0 : 1; break;
    case 1: step(s.look, 50, 200, 25); break;
    case 2: step(s.pointer, 50, 200, 25); break;
    case 3: s.invert = s.invert ? 0 : 1; break;
    case 4: step(s.deadzone, 0, 2, 1); break;
    }
}
namespace padpic { void reset(); }
void setPage(int next) {
    page = next;
    padpic::reset();
    selected = 0;
    waiting = false;
    gamepad::layout::capture(-1);
    status.clear();
    view = View{};
    wheelCarry = 0;
}
GameController *editorOwner=nullptr;
void closeEditor() {
    opened=false;
    waiting=false;
    gamepad::layout::discard();
    if (editorOwner) editorOwner->m_optionsPanel->setVisible(true);
    editorOwner=nullptr;
}

bool held(int key, const unsigned char *keys, const unsigned char *buttons) {
    if (key == VK_LBUTTON) return buttons[0] != 0;
    if (key == VK_RBUTTON) return buttons[1] != 0;
    if (key == VK_MBUTTON) return buttons[2] != 0;
    UINT scan = MapVirtualKeyW(key == VK_CONTROL ? VK_LCONTROL : key == VK_SHIFT ? VK_LSHIFT :
                               key == VK_MENU ? VK_LMENU : key, MAPVK_VK_TO_VSC_EX);
    unsigned int offset = (scan & 255u) | ((scan >> 8) ? 128u : 0u);
    return scan && offset < 256 && keys[offset] != 0;
}
void acceptKey(int key) {
    if (!valid(key)) { status = L"That key is reserved. Choose another."; return; }
    auto other = std::find(draft.begin(), draft.end(), key);
    if (other != draft.end()) std::swap(*other, draft[actionAt(selected)]);
    else draft[actionAt(selected)] = key;
    waiting = false;
    status.clear();
}
void activate(int which) {
    selected = which;
    status.clear();
    const int rows = listRows();
    if (which < rows && page == 1) {
        // Patch 717: a setting steps on; a command waits for a button of the pad (Gamepad.cpp takes it).
        if (which < padSettings) { padAdjust(which, 1, true); return; }
        const int command = which - padSettings;
        if (command >= gamepad::layout::commands()) { status = L"This one is fixed."; return; }
        waiting = true;
        gamepad::layout::capture(command);
        status = gamepad::layout::connected() ? L"Press a controller button (hold LB for its second layer). Menu cancels."
                                              : L"No controller found. Plug one in, or press Esc.";
        return;
    }
    if (which < rows) { waiting = true; return; }
    if (which == rows) {
        if (page == 1) gamepad::layout::resetDraft();
        else draft = defaults();
        return;
    }
    if (which == rows + 1) {
        // OK keeps both pages.
        if (!writeLayout(draft)) {
            status = L"Could not save controls. Try again."; return;
        }
        {
            std::lock_guard<std::mutex> guard(layoutMutex);
            active() = draft;
            ++layoutRevision;
        }
        if (!gamepad::layout::commit()) {
            status = L"Could not save the controller settings. Try again."; return;
        }
    }
    closeEditor();
}
void text(GameController *game, int x, int y, const std::wstring &value, bool highlight,int size) {
    const float light[] = {1,1,1,1}, cyan[] = {0.3f,1,1,1}, black[] = {0,0,0,1}, clear[] = {0,0,0,0};
    auto *font = game->m_engine->getFontEngine();
    // Rim first, then the fill unstroked (one stroked pass draws the rim over the letters).
    font->renderText(L"resource1.dat", value, 0, 0, (float)x, (float)y, (float)size,
                     1, highlight ? cyan : light, black, clear, 0, -1, true);
    font->renderText(L"resource1.dat", value, 0, 0, (float)x, (float)y, (float)size,
                     0, highlight ? cyan : light, clear, clear, 0, -1, true);
}
int pixels(GameController *game,const std::wstring &s,int size) {
    auto *font=game->m_engine->getFontEngine()->getFont(L"resource1.dat");
    if (!font || s.empty()) return 0;
    plasma::Matrix<float> matrix;
    plasma::Vector<2,float> low,high;
    matrix.identity();
    font->measure(s,matrix,float(size),1.f,0.f,0.f,-1.f,low,high,0,true,-1,false);
    return int(std::ceil(high[0]-(std::min)(0.f,low[0])))+2;
}
void cell(GameController *game,int x,int baseline,const std::wstring &s,bool selected,int size,int available) {
    const int w=pixels(game,s,size);
    if (w>available && available>0) {
        size=(std::max)(1,size*available/w);
        while (size>1 && pixels(game,s,size)>available) --size;
    }
    text(game,x,baseline,s,selected,size);
}
void rect(GameController *game, int x, int y, int w, int h, D3DCOLOR color) {
    D3DRECT r{(LONG)x,(LONG)y,(LONG)(x+w),(LONG)(y+h)};
    game->m_device->Clear(1, &r, D3DCLEAR_TARGET, color, 1, 0);
}
// ---- Patch 727: the Controller page as a picture --------------------------------------------------------------
// The player, 2026-12-09: "can you fix the controller layout thing in the settings. I wanted like a controller graphic to
// show what all of the buttons do and for you to change, not just a list." The page draws the pad as cube art in the
// game's pixel-picture style (NovaPixelArt.h: dark edges, lit from the top left, a soft drop shadow). Every button is
// named on a plate beside it, joined to it by a dotted line: what it does alone, and below that what it does with LB
// held. Clicking a plate's line (or choosing it with the arrows or the D-pad and pressing Enter or A) opens a list of
// the commands; the one chosen goes on that button and layer, and whatever sat there takes the command's old place.
// LB (the second layer), Menu and the two sticks' movement are fixed and shown dimmed. The pad's settings sit under
// the picture, then Defaults, OK and Cancel as on the keyboard page. A button held on the pad lights up.
namespace padpic {
constexpr int GridW = 48, GridH = 29;
const char *const grid[GridH] = {
    ".........kkkkkk..................kkkkkk.........",
    ".........kttttk..................kttttk.........",
    ".........kttttk..................kttttk.........",
    "......kkkllllllkk..............kkllllllkkk......",
    "......klllllllllk..............klllllllllk......",
    "......kkkkkkllllk..............kllllkkkkkk......",
    "............kbbbbkkkkkkkkkkkkkkbbbbk............",
    "..........kkbbbbbbbbbbggggbbbbbbbbyykk..........",
    "........kkbbwwwbbbbbbbbggbbbbbbbbbyyybkk........",
    ".......kbbbwwswwbbbbbbbbbbbbbbbbbbyyybbbk.......",
    "......kbbbwwssswwbbbbmmbbbmmbbbxxxbbbrrrbk......",
    ".....kbbbbwssssswbbbbbbbbbbbbbbxxxbbbrrrbbk.....",
    ".....kbbbbwwssswwbbbbbbbbbbbbbbxxxbbbrrrbbk.....",
    ".....kbbbbbwwswwbbbbbbbbbbbbbbbbbbaaabbbbbk.....",
    "....kbbbbbbbwwwbbppbbbbbbbbbbwwwbbaaabbbbbbk....",
    "....kbbbbbbbbbbbbppbbbbbbbbbwwswwbaaabbbbbbk....",
    "....kbbbbbbbbbbppppppbbbbbbwwssswwbbbbbbbbbk....",
    "...kbbbbbbbbbbbppppppbbbbbbwssssswbbbbbbbbbbk...",
    "...kbbbbbbbbbbbbbppbbbbbbbbwwssswwbbbbbbbbbbk...",
    "...kbbbbbbbbbbbbbppbbbbbbbbbwwswwbbbbbbbbbbbk...",
    "...kbbbbbbbbbbbbbbbbbbbbbbbbbwwwbbbbbbbbbbbbk...",
    "...kdddddddddddddddkkkkkkkkkkdddddddddddddddk...",
    "...kddddddddddddddk..........kddddddddddddddk...",
    "....kddddddddddddk............kddddddddddddk....",
    "....kddddddddddddk............kddddddddddddk....",
    "....kddddddddddddk............kddddddddddddk....",
    ".....kddddddddddk..............kddddddddddk.....",
    "......kddddddddk................kddddddddk......",
    ".......kkkkkkkk..................kkkkkkkk.......",
};
// Parts: the bindable buttons in GamepadLayout.h's order (0 A .. 13 View), then the fixed ones.
enum Part { PA, PB, PX, PY, PRB, PLT, PRT, PL3, PR3, PUp, PDown, PLeft, PRight, PView, PLB, PMenu, PNone = -1 };
int partAt(int x, int y) {
    switch (grid[y][x]) {
    case 'a': return PA;
    case 'r': return PB;
    case 'x': return PX;
    case 'y': return PY;
    case 't': return x < 24 ? PLT : PRT;
    case 'l': return x < 24 ? PLB : PRB;
    case 'w': case 's': return x < 24 ? PL3 : PR3;
    case 'm': return x < 24 ? PView : PMenu;
    case 'p': return y < 16 ? PUp : y > 17 ? PDown : x < 17 ? PLeft : x > 18 ? PRight : PNone;
    default: return PNone;
    }
}
// Where each part's line meets it, in cells.
const float anchor[16][2] = {
    {35.5f, 14.5f}, {38.5f, 11.5f}, {32.5f, 11.5f}, {35.5f, 8.5f}, {36.f, 4.f}, {11.5f, 1.5f}, {35.5f, 1.5f},
    {13.5f, 11.5f}, {30.5f, 17.5f}, {17.5f, 14.5f}, {17.5f, 18.5f}, {15.5f, 16.5f}, {20.5f, 16.5f}, {21.5f, 10.5f},
    {11.f, 4.f}, {26.5f, 10.5f}};
// The plates down each side, top to bottom in the order of their buttons' height.
const int leftPlates[8] = {PLT, PLB, PView, PL3, PUp, PLeft, PRight, PDown};
const int rightPlates[8] = {PRT, PRB, PY, PMenu, PX, PB, PA, PR3};
D3DCOLOR toneOf(char c, float lift, float glow) {
    float r = .5f, g = .5f, b = .5f;
    switch (c) {
    case 'k': r = .02f; g = .028f; b = .045f; break;
    case 'b': r = .58f; g = .63f; b = .72f; break;
    case 'd': r = .47f; g = .51f; b = .60f; break;
    case 'l': r = .38f; g = .42f; b = .50f; break;
    case 't': r = .31f; g = .34f; b = .41f; break;
    case 'w': r = .22f; g = .24f; b = .30f; break;
    case 's': r = .40f; g = .44f; b = .52f; break;
    case 'p': r = .20f; g = .22f; b = .27f; break;
    case 'm': r = .17f; g = .19f; b = .23f; break;
    case 'g': r = .38f; g = .82f; b = .96f; break;
    case 'a': r = .36f; g = .78f; b = .38f; break;
    case 'r': r = .90f; g = .33f; b = .30f; break;
    case 'x': r = .31f; g = .56f; b = .96f; break;
    case 'y': r = .97f; g = .80f; b = .26f; break;
    }
    if (c != 'k') {
        const float m = .84f + .38f * lift;
        r = (std::min)(1.f, r * m); g = (std::min)(1.f, g * m); b = (std::min)(1.f, b * m);
    }
    if (glow > 0.f) { r += (.38f - r) * glow; g += (.92f - g) * glow; b += (1.f - b) * glow; }
    return frame::rgba(r, g, b, 1.f);
}
// What the page can be pointed at: a button's line (alone or with LB), a setting, a footer button, or in the
// list of commands one of them (-1: nothing).
enum Kind { SButton, SSetting, SFooter, SCommand };
struct Slot { Kind kind; int a; bool lb; float x, y, w, h; };
std::vector<Slot> slots, choices;
int focus = 0, choiceFocus = 0;
bool choosing = false;
int chooseButton = 0;
bool chooseLb = false;
float panelX = 0, panelY = 0, panelW = 0, panelH = 0;

void reset() { slots.clear(); choices.clear(); focus = 0; choiceFocus = 0; choosing = false; }
// The slot nearest in that direction (dx, dy) from the one in focus.
int nearest(const std::vector<Slot> &list, int from, int dx, int dy) {
    if (list.empty()) return 0;
    from = (std::clamp)(from, 0, int(list.size()) - 1);
    const float fx = list[from].x + list[from].w * .5f, fy = list[from].y + list[from].h * .5f;
    // First what lies squarely that way (the plate across on the same row), then anything that way at all.
    for (const float cone : {.35f, 1e9f}) {
        int best = -1; float bestScore = 1e30f;
        for (int i = 0; i < int(list.size()); ++i) {
            if (i == from) continue;
            const float cx = list[i].x + list[i].w * .5f, cy = list[i].y + list[i].h * .5f;
            const float along = dx ? (cx - fx) * dx : (cy - fy) * dy, across = dx ? std::fabs(cy - fy) : std::fabs(cx - fx);
            if (along <= 1.f || across > along * cone) continue;
            const float score = along + across * 2.5f;
            if (score < bestScore) { bestScore = score; best = i; }
        }
        if (best >= 0) return best;
    }
    return from;
}
int hit(const std::vector<Slot> &list, int x, int y) {
    for (int i = 0; i < int(list.size()); ++i)
        if (x >= list[i].x && x < list[i].x + list[i].w && y >= list[i].y && y < list[i].y + list[i].h) return i;
    return -1;
}
void openChooser(int button, bool lb) {
    choosing = true; chooseButton = button; chooseLb = lb;
    choiceFocus = gamepad::layout::commandOn(button, lb) + 1; // 0 is "Nothing"
    choices.clear();
    status.clear();
}
void choose(int command) {
    gamepad::layout::place(command, chooseButton, chooseLb);
    const std::wstring where = std::wstring(chooseLb ? L"LB + " : L"") + gamepad::layout::buttonName(chooseButton);
    status = command < 0 ? where + L" now does nothing" + (chooseLb ? L" of its own." : L".")
                         : std::wstring(gamepad::layout::title(command)) + L" is on " + where + L".";
    choosing = false;
}
void activateSlot(int i);
}
// ---- Patch 727: the Controller page's picture, drawn and answered ----------------------------------------------
void tinted(GameController *game, int x, int y, const std::wstring &value, const float *ink, int size) {
    const float black[] = {0,0,0,1}, clear[] = {0,0,0,0};
    auto *font = game->m_engine->getFontEngine();
    font->renderText(L"resource1.dat", value, 0, 0, (float)x, (float)y, (float)size, 1, ink, black, clear, 0, -1, true);
    font->renderText(L"resource1.dat", value, 0, 0, (float)x, (float)y, (float)size, 0, ink, clear, clear, 0, -1, true);
}
// Written to fit the room it has (smaller type rather than a cut word).
void fitted(GameController *game, int x, int baseline, const std::wstring &s, const float *ink, int size, int available) {
    const int w = pixels(game, s, size);
    if (w > available && available > 0) {
        size = (std::max)(1, size * available / w);
        while (size > 1 && pixels(game, s, size) > available) --size;
    }
    tinted(game, x, baseline, s, ink, size);
}
void padpic::activateSlot(int i) {
    if (i < 0 || i >= int(slots.size())) return;
    focus = i;
    const Slot s = slots[i];
    if (s.kind == SButton) openChooser(s.a, s.lb);
    else if (s.kind == SSetting) padAdjust(s.a, 1, true);
    else if (s.kind == SFooter) activate(padRows() + s.a); // Defaults, OK (keeps both pages), Cancel
}
// The arrows, Enter and Esc on the picture page (the D-pad, A and B of the pad arrive as these). False: the editor's
// own handling (Esc closes it, Tab changes page).
bool padKey(int key) {
    using namespace padpic;
    const int dx = key == VK_LEFT ? -1 : key == VK_RIGHT ? 1 : 0, dy = key == VK_UP ? -1 : key == VK_DOWN ? 1 : 0;
    if (choosing) {
        if (key == VK_ESCAPE) choosing = false;
        else if (dx || dy) choiceFocus = nearest(choices, choiceFocus, dx, dy);
        else if (key == VK_RETURN && choiceFocus >= 0 && choiceFocus < int(choices.size())) choose(choices[choiceFocus].a);
        return true;
    }
    if (dx || dy) {
        if (dx && focus >= 0 && focus < int(slots.size()) && slots[focus].kind == SSetting) padAdjust(slots[focus].a, dx, false);
        else focus = nearest(slots, focus, dx, dy);
        status.clear();
        return true;
    }
    if (key == VK_RETURN) { activateSlot(focus); return true; }
    return false;
}
bool padClick(int x, int y) {
    using namespace padpic;
    if (choosing) {
        const int i = hit(choices, x, y);
        if (i >= 0) choose(choices[i].a);
        else if (x < panelX || x >= panelX + panelW || y < panelY || y >= panelY + panelH) choosing = false;
        return true;
    }
    if (x >= left && x < left + width && y >= top + row - 1 && y < top + 2 * row - 4) {
        if (x < left + width / 2) setPage(0);
        return true;
    }
    const int i = hit(slots, x, y);
    if (i >= 0) activateSlot(i);
    return true;
}
std::wstring commandName(int command) { return command < 0 ? std::wstring(L"Nothing") : std::wstring(gamepad::layout::title(command)); }
const wchar_t *capName(int part) {
    static const wchar_t *const names[] = {L"A", L"B", L"X", L"Y", L"RB", L"LT", L"RT", L"L3", L"R3", L"Up",
                                           L"Down", L"Left", L"Right", L"View", L"LB", L"Menu"};
    return part >= 0 && part < 16 ? names[part] : L"";
}
void drawPad(GameController *game) {
    using namespace padpic;
    const float white[] = {1,1,1,1}, cyan[] = {.38f,.92f,1,1}, muted[] = {.66f,.74f,.84f,1}, dim[] = {.50f,.56f,.64f,1},
                gold[] = {1,.83f,.36f,1};
    const int ww = game->m_windowWidth, wh = game->m_windowHeight;
    const int line = (std::clamp)((wh - 70) / 29, 14, 28), size = (std::max)(11, line * 3 / 4), pad = 12;
    row = line;
    const int plateH = 2 * line + 6, gap = (std::max)(4, line / 3), columnH = 8 * plateH + 7 * gap;
    width = (std::min)(ww - 12, line * 62);
    const int plateW = int(float(width) * .29f), lead = line;
    const int c = (std::max)(3, (std::min)((width - 2 * pad - 2 * plateW - 2 * lead) / GridW, (columnH - line) / GridH));
    const int gw = c * GridW, gh = c * GridH;
    const int height = 2 * row + 8 + columnH + line / 2 + 3 * line + line / 2 + line + line / 2 + line + 4 + line + 4;
    left = (ww - width) / 2;
    top = (std::max)(row, (wh - height) / 2);
    const int y0 = top + 2 * row + 8, gx = left + (width - gw) / 2, gy = y0 + (columnH - gh) / 2;
    const int settingsY = y0 + columnH + line / 2, hintY = settingsY + 3 * line + line / 2, footY = hintY + line + line / 2;
    const int capW = pixels(game, L"Right", size) + 16;
    // The slots of this frame (where the mouse and the arrows can go).
    const int keep = focus;
    slots.clear();
    struct Plate { int part; int x, y; bool left; };
    std::vector<Plate> plates;
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < 8; ++i) {
            const int part = side ? rightPlates[i] : leftPlates[i];
            const int px = side ? left + width - pad - plateW : left + pad, py = y0 + i * (plateH + gap);
            plates.push_back({part, px, py, side == 0});
            if (part < PLB)
                for (int layer = 0; layer < 2; ++layer)
                    slots.push_back({SButton, part, layer == 1, float(px + capW + 8), float(py + 3 + layer * (line + 1)),
                                     float(plateW - capW - 12), float(line)});
        }
    const int firstSetting = int(slots.size()), firstFooter = firstSetting + padSettings;
    const int settingW = (width - 2 * pad - 8) / 2;
    for (int i = 0; i < padSettings; ++i)
        slots.push_back({SSetting, i, false, float(left + pad + (i % 2) * (settingW + 8)), float(settingsY + (i / 2) * line),
                         float(settingW), float(line)});
    for (int i = 0; i < 3; ++i)
        slots.push_back({SFooter, i, false, float(left + pad + i * width / 3 - 5), float(footY + 1), float(width / 3 - 2 * pad + 10),
                         float(line - 2)});
    focus = (std::clamp)(keep, 0, int(slots.size()) - 1);
    const Slot &now = slots[focus];
    const int lit = choosing ? chooseButton : now.kind == SButton ? now.a : -1;
    auto glowing = [&](int part) {
        return part >= 0 && (part == lit || (part < PLB && gamepad::layout::held(part)));
    };

    // ---- quads ----
    frame::window(float(left), float(top), float(width), float(height));
    const int titleWidth = pixels(game, L"Controls", size) + 24, ribbonX = left + (width - titleWidth) / 2, ribbonY = top - row / 2;
    frame::ribbon(float(ribbonX), float(ribbonY), float(titleWidth), float(row + 6));
    frame::rule(float(left + pad), float(top + 2 * row - 3), float(width - 2 * pad));
    const int tabY = top + row - 1, tabWidth = (width - 2 * pad - 6) / 2;
    for (int i = 0; i < 2; ++i) frame::keycap(float(left + pad + i * (tabWidth + 6)), float(tabY), float(tabWidth), float(row - 3), i == 1);
    // Plates, their key caps and the focused line.
    for (const auto &p : plates) {
        const bool fixed = p.part >= PLB;
        frame::roundRect(float(p.x), float(p.y), float(plateW), float(plateH), 4, frame::rgba(.05f, .06f, .085f, fixed ? .55f : .85f),
                         frame::rgba(.078f, .09f, .124f, fixed ? .55f : .85f));
        frame::keycap(float(p.x + 4), float(p.y + 4), float(capW), float(plateH - 8), glowing(p.part));
    }
    for (int i = 0; i < int(slots.size()); ++i)
        if (slots[i].kind != SFooter)
            frame::row(slots[i].x, slots[i].y, slots[i].w, slots[i].h, i == focus && !choosing);
    // The pad itself: a drop shadow, then the cells lit from the top left, the pointed-at button aglow.
    for (int y = 0; y < GridH; ++y)
        for (int x = 0; x < GridW; ++x)
            if (grid[y][x] != '.') frame::quad(float(gx + x * c + c * 3 / 5), float(gy + y * c + c * 4 / 5), float(c), float(c), frame::rgba(0, 0, 0, .34f));
    for (int y = 0; y < GridH; ++y)
        for (int x = 0; x < GridW; ++x) {
            const char ch = grid[y][x];
            if (ch == '.') continue;
            const float liftBy = (std::max)(0.f, (std::min)(1.f, 1.f - float(x + y) / 50.f));
            frame::quad(float(gx + x * c), float(gy + y * c), float(c), float(c), toneOf(ch, liftBy, glowing(partAt(x, y)) ? .55f : 0.f));
        }
    // The dotted lines from each plate to its button.
    for (const auto &p : plates) {
        const float sx = float(p.left ? p.x + plateW + 3 : p.x - 3), sy = float(p.y + plateH / 2);
        const float ex = gx + anchor[p.part][0] * c, ey = gy + anchor[p.part][1] * c;
        const float len = std::sqrt((ex - sx) * (ex - sx) + (ey - sy) * (ey - sy));
        const int dots = (std::max)(1, int(len / 6.f));
        const bool on = glowing(p.part);
        const D3DCOLOR ink = on ? frame::rgba(.70f, .96f, 1.f, 1.f) : frame::rgba(.62f, .86f, 1.f, p.part >= PLB ? .40f : .70f);
        for (int d = 0; d <= dots; ++d) {
            const float t = float(d) / float(dots);
            frame::quad(std::floor(sx + (ex - sx) * t) - 1.f, std::floor(sy + (ey - sy) * t) - 1.f, 3.f, 3.f, ink);
        }
        frame::quad(ex - 2.f, ey - 2.f, 4.f, 4.f, ink);
    }
    // Settings, the hint and the footer.
    for (int i = 0; i < padSettings; ++i) {
        const Slot &s = slots[firstSetting + i];
        const std::wstring value = padValue(i);
        const int vw = pixels(game, value, size) + 10;
        frame::keycap(s.x + s.w - vw - 4, s.y + 2, float(vw), s.h - 3, focus == firstSetting + i && !choosing);
    }
    for (int i = 0; i < 3; ++i) {
        const Slot &s = slots[firstFooter + i];
        frame::keycap(s.x, s.y, s.w, s.h, focus == firstFooter + i && !choosing);
    }
    const int entries = gamepad::layout::commands() + 1, listRowsN = (entries + 1) / 2;
    frame::flush(game->m_device);

    // ---- words ----
    text(game, ribbonX + 12, ribbonY + (row + 6 + size * 4 / 5) / 2 + 1, L"Controls", false, size);
    const wchar_t *tabs[] = {L"Keyboard and mouse", L"Controller"};
    for (int i = 0; i < 2; ++i) {
        const int fit = (std::min)(tabWidth - 10, pixels(game, tabs[i], size));
        cell(game, left + pad + i * (tabWidth + 6) + (tabWidth - fit) / 2, tabY + row - 5, tabs[i], i == 1, size, tabWidth - 10);
    }
    for (const auto &p : plates) {
        const int capText = pixels(game, capName(p.part), size - 2);
        fitted(game, p.x + 4 + (std::max)(4, (capW - capText) / 2), p.y + plateH / 2 + (size - 2) * 2 / 5, capName(p.part),
               glowing(p.part) ? white : cyan, size - 2, capW - 8);
        const int tx = p.x + capW + 14, room = plateW - capW - 22, base1 = p.y + 3 + line - 4, base2 = base1 + line + 1;
        if (p.part == PLB) {
            fitted(game, tx, base1, L"Hold for the second layer", dim, size, room);
            fitted(game, tx, base2, L"With the right stick: zoom", dim, size - 2, room);
            continue;
        }
        if (p.part == PMenu) {
            fitted(game, tx, base1, L"Game menu", dim, size, room);
            fitted(game, tx, base2, L"LB + Menu: key guide", dim, size - 2, room);
            continue;
        }
        const int alone = gamepad::layout::commandOn(p.part, false), second = gamepad::layout::commandOn(p.part, true);
        fitted(game, tx, base1, commandName(alone), alone < 0 ? dim : white, size, room);
        const std::wstring lb = L"LB + ";
        const int lbw = pixels(game, lb, size - 2);
        tinted(game, tx, base2, lb, muted, size - 2);
        fitted(game, tx + lbw, base2, second < 0 ? std::wstring(L"same as alone") : commandName(second), second < 0 ? dim : white,
               size - 2, room - lbw);
    }
    for (int i = 0; i < padSettings; ++i) {
        const Slot &s = slots[firstSetting + i];
        const std::wstring value = padValue(i);
        const int vw = pixels(game, value, size) + 10;
        fitted(game, int(s.x) + 8, int(s.y) + line - 4, padTitle(i), white, size, int(s.w) - vw - 20);
        tinted(game, int(s.x + s.w) - vw + 1, int(s.y) + line - 4, value, focus == firstSetting + i ? cyan : white, size);
    }
    const std::wstring hint = L"Left stick: move     Right stick: camera     Choose a line to change that button";
    const int hw = (std::min)(width - 2 * pad, pixels(game, hint, size - 2));
    fitted(game, left + (width - hw) / 2, hintY + line - 4, hint, muted, size - 2, width - 2 * pad);
    const wchar_t *buttons[] = {L"Defaults", L"OK", L"Cancel"};
    for (int i = 0; i < 3; ++i) {
        const int room = width / 3 - 2 * pad, fit = (std::min)(room, pixels(game, buttons[i], size));
        cell(game, left + pad + i * width / 3 + (room - fit) / 2, footY + line - 3, buttons[i], focus == firstFooter + i, size, room);
    }
    if (!status.empty()) fitted(game, left + pad, top + height - 6, status, cyan, size, width - 2 * pad);
    else if (!gamepad::layout::connected()) fitted(game, left + pad, top + height - 6, L"No controller found. You can still set the buttons here.", muted, size, width - 2 * pad);
    if (choosing) {
        // The list of commands for the chosen button goes over the page, which dims: its card first, then its words.
        panelW = float((std::min)(width - 4 * pad, line * 34));
        panelH = float((listRowsN + 4) * line + 8);
        panelX = float(left + (width - int(panelW)) / 2);
        panelY = float((std::max)(top + row, (std::min)(y0 + (columnH - int(panelH)) / 2, top + height - int(panelH) - 4)));
        frame::quad(float(left + 3), float(top + 3), float(width - 6), float(height - 6), frame::rgba(0, 0, 0, .42f));
        frame::window(panelX, panelY, panelW, panelH, frame::Slate);
        frame::rule(panelX + pad, panelY + 2 * line - 2, panelW - 2 * pad);
        choices.clear();
        const float colW = (panelW - 2 * pad - 8) / 2;
        for (int i = 0; i < entries; ++i) {
            const float cx = panelX + pad + float(i / listRowsN) * (colW + 8), cy = panelY + 2 * line + 2 + float(i % listRowsN) * line;
            choices.push_back({SCommand, i - 1, false, cx, cy, colW, float(line)});
        }
        choiceFocus = (std::clamp)(choiceFocus, 0, entries - 1);
        for (int i = 0; i < entries; ++i) frame::row(choices[i].x, choices[i].y, choices[i].w, choices[i].h, i == choiceFocus);
        frame::flush(game->m_device);
        const std::wstring head = std::wstring(gamepad::layout::buttonName(chooseButton)) + (chooseLb ? L" with LB held" : L" alone");
        const int hw2 = pixels(game, head, size);
        tinted(game, int(panelX + (panelW - float(hw2)) / 2), int(panelY) + line + size / 4, head, gold, size);
        const int on = gamepad::layout::commandOn(chooseButton, chooseLb);
        for (int i = 0; i < entries; ++i) {
            const Slot &s = choices[i];
            const int command = i - 1;
            std::wstring where = command < 0 ? std::wstring() : gamepad::layout::chord(command);
            if (where == L"Unassigned") where = L"not set";
            const int whereW = where.empty() ? 0 : pixels(game, where, size - 4) + 6;
            fitted(game, int(s.x) + 8, int(s.y) + line - 4, commandName(command), command == on ? gold : i == choiceFocus ? cyan : white,
                   size - 2, int(s.w) - whereW - 16);
            if (!where.empty()) tinted(game, int(s.x + s.w) - whereW, int(s.y) + line - 5, where, dim, size - 4);
        }
        fitted(game, int(panelX) + pad, int(panelY + panelH) - 8, L"Pick what this button does. What sat here moves to the chosen command's old button.",
               muted, size - 4, int(panelW) - 2 * pad);
    }
}
}
static bool toolKeyHeld=false;
bool toolHeld() { return toolKeyHeld; }
static bool journeyKeyHeld=false;
bool journeyHeld() { return journeyKeyHeld; }
static bool dashKeyHeld=false;
bool dashHeld() { return dashKeyHeld; }
static bool pencilHeld=false,pencilPressed=false;
bool takeMapPencil(){return std::exchange(pencilPressed,false);}
static bool sneakKeyHeld=false;
bool sneakHeld() { return sneakKeyHeld; }
bool editing() { return opened; }
void open(GameController *game) {
    editorOwner=game;
    game->m_optionsPanel->setVisible(false);
    game->m_helpNode->setVisible(false);
    std::lock_guard<std::mutex> guard(layoutMutex);
    draft = active(); opened = true; selected = 0; waiting = false; status.clear();
    gamepad::layout::beginEdit(); page = 0; padpic::reset();
    view=View{};view.fit(game->m_windowHeight,shownRows(),selected);wheelCarry=0;
}
// Patch 717: Options > Controller opens the same editor on its controller page.
void openController(GameController *game) {
    open(game);
    page = 1;
    view = View{};
}
int binding(const char *name) {
    // Scripts written for 2.2.2 may still ask for the retired fishing action.
    int i = index(std::strcmp(name, "angle") == 0 ? "tool" : name);
    std::lock_guard<std::mutex> guard(layoutMutex);
    return i < 0 ? 0 : active()[i];
}
unsigned int revision() {
    std::lock_guard<std::mutex> guard(layoutMutex);
    return layoutRevision;
}
// 2.2.224: the controller's name for a key while the controller is the device in use (not in the
// key editor, which always shows the keyboard), else empty.
static std::wstring padName(int key) {
    if (opened || !gamepad::active()) return {};
    return gamepad::keyName(key);
}
static std::wstring keyboardKeycap(int key);
std::string keyboardLabel(int key);
static std::wstring keycap(int key) {
    if (auto pad = padName(key); !pad.empty()) return pad;
    return keyboardKeycap(key);
}
static std::wstring keyboardKeycap(int key) {
    if (key == VK_LBUTTON) return L"M1";
    if (key == VK_RBUTTON) return L"M2";
    if (key == VK_MBUTTON) return L"M3";
    if (key == VK_CONTROL) return L"Ctrl";
    if (key == VK_SHIFT) return L"Shift";
    if (key == VK_MENU) return L"Alt";
    const auto name = keyboardLabel(key);
    return std::wstring(name.begin(), name.end());
}
std::wstring hotbarLabel(const char *action) {
    return keycap(binding(action));
}

std::wstring helpLegend(const std::wstring &original) {
    if (original.empty()) return original;
    // 2.2.16: Alpha's help named Shift as walk; walking is on the walk key now (Shift dashes).
    {
        std::wstring lower(original);
        for (auto &ch : lower) ch = (wchar_t)towlower(ch);
        if (lower.find(L"walk") != std::wstring::npos && lower.find(L"shift") != std::wstring::npos)
            return L"[" + keycap(binding("climb")) + L"] walk";
    }
    const bool caption = original.front() == L'[';
    const auto end = caption ? original.find(L']') : original.size();
    if (end == std::wstring::npos) return original;
    // The original PLX has both individual caps and compact groups such as
    // [w-A-S-d]. Compare the original key and retain its casing until remapped.
    const auto keys = original.substr(caption ? 1 : 0, end - (caption ? 1 : 0));
    std::wstring legend;
    size_t at = 0;
    // 2.2.224: with the controller in use each key of the legend reads as its button ("[A] jump").
    if (!opened && gamepad::active()) {
        std::wstring lastToken;
        while (at < keys.size()) {
            auto stop = keys.find(L'-', at);
            auto token = keys.substr(at, stop == std::wstring::npos ? stop : stop - at);
            bool mapped = false;
            for (int i = 0; i < count; ++i) {
                if (_wcsicmp(keyboardKeycap(actions[i].initial).c_str(), token.c_str()) == 0 ||
                    (actions[i].initial == VK_LBUTTON && _wcsicmp(token.c_str(), L"M1") == 0) ||
                    (actions[i].initial == VK_RBUTTON && _wcsicmp(token.c_str(), L"M2") == 0) ||
                    (actions[i].initial == VK_MBUTTON && _wcsicmp(token.c_str(), L"M3") == 0)) {
                    if (auto pad = gamepad::keyName(binding(actions[i].id)); !pad.empty()) token = pad;
                    mapped = true;
                    break;
                }
            }
            if (!mapped && token.size() == 1) {
                if (auto pad = gamepad::keyName((int)towupper(token[0])); !pad.empty()) token = pad;
            }
            const bool repeat = !lastToken.empty() && token == lastToken;
            lastToken = token;
            if (!repeat) {
                if (at) legend += L'-';
                legend += token;
            }
            if (stop == std::wstring::npos) break;
            at = stop + 1;
        }
        if (legend == keys) return original;
        return caption ? L"[" + legend + original.substr(end) : legend;
    }
    std::lock_guard<std::mutex> guard(layoutMutex);
    while (at < keys.size()) {
        auto stop = keys.find(L'-', at);
        auto token = keys.substr(at, stop == std::wstring::npos ? stop : stop - at);
        for (int i = 0; i < count; ++i) {
            if (active()[i] != actions[i].initial && _wcsicmp(keyboardKeycap(actions[i].initial).c_str(), token.c_str()) == 0) {
                token = keyboardKeycap(active()[i]);
                break;
            }
        }
        if (at) legend += L'-';
        legend += token;
        if (stop == std::wstring::npos) break;
        at = stop + 1;
    }
    if (legend == keys) return original;
    if (original == L"[m3] dodge/zoom") return L"[" + legend + L"] dodge / wheel zoom";
    return caption ? L"[" + legend + original.substr(end) : legend;
}
std::string label(int key) {
    if (auto pad = padName(key); !pad.empty()) { std::string narrow; for (wchar_t c : pad) narrow += (char)c; return narrow; }
    return keyboardLabel(key);
}
std::string keyboardLabel(int key) {
    if (key == VK_LBUTTON) return "Mouse 1";
    if (key == VK_RBUTTON) return "Mouse 2";
    if (key == VK_MBUTTON) return "Mouse 3";
    if (key == VK_SPACE) return "Space";
    if (key == VK_CONTROL) return "Left Ctrl";
    if (key == VK_SHIFT) return "Left Shift";
    if (key == VK_MENU) return "Left Alt";
    if (key >= VK_F1 && key <= VK_F12) return "F" + std::to_string(key - VK_F1 + 1);
    if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9')) return std::string(1, (char)key);
    if (key == VK_OEM_4) return "[";
    if (key == VK_OEM_5) return "\\";
    if (key == VK_OEM_6) return "]";
    if (key == VK_OEM_1) return ";";
    if (key == VK_OEM_7) return "'";
    return "Unassigned";
}
// 2.2.222 (the player: "It should just say Pick up (E) or Read (E)"): a world prompt is one short verb
// and the bound key, "Talk (R)", "Revive (hold R)", "Pick up (E)". "Interact" only where no
// single verb fits. What the object holds or asks is told after the traveler interacts.
std::wstring interactionPrompt(const char *action,const wchar_t *verb,bool hold,bool shift) {
    const int input=binding(action);
    if(input<=0)return {};
    const auto name=label(input);
    const std::wstring key(name.begin(),name.end());
    const wchar_t *modifier=shift?(!opened && gamepad::active()?L"RB+":L"Shift+"):L"";
    return std::wstring(verb && *verb?verb:L"Interact")+L" ("+(hold?L"hold ":L"")+modifier+key+L")";
}
std::wstring prompt(const char *action, const wchar_t *verb) {
    std::string name = label(binding(action));
    const std::wstring key(name.begin(), name.end());
    return std::wstring(verb && *verb ? verb : L"Interact") + L" (" + key + L")";
}
// The short verb for a fixture whose own label is a phrase ("Read the carved words" -> "Read").
// The label's first word is kept when it is one of the reticle's verbs; otherwise the fallback.
std::wstring verbOf(const std::wstring &label, const wchar_t *fallback) {
    static const struct { const wchar_t *lead, *verb; } phrases[] = {
        {L"Take the long stair", L"Descend"}, {L"Climb to the next", L"Climb"}, {L"Present freight", L"Deliver"},
        {L"Copy a route", L"Copy route"}, {L"Look into", L"Look"}, {L"Look on", L"Look"},
        {L"Consult", L"Read"}, {L"Sound", L"Strike"}, {L"Dress", L"Tend"}, {L"Knock and wake", L"Knock"},
        {L"Turn the", L"Turn"}, {L"Draw water", L"Draw"}, {L"Draw an impression", L"Press"},
        {L"Lift a watermark", L"Lift"}, {L"Pick up", L"Pick up"}, {L"Sit down", L"Sit"},
    };
    for (const auto &p : phrases)
        if (label.compare(0, std::wcslen(p.lead), p.lead) == 0) return p.verb;
    static const wchar_t *const verbs[] = {
        L"Read", L"Open", L"Close", L"Talk", L"Trade", L"Sit", L"Sleep", L"Rest", L"Cook", L"Craft", L"Play",
        L"Listen", L"Pull", L"Ring", L"Strike", L"Touch", L"Attune", L"Climb", L"Cross", L"Return", L"Trace",
        L"Examine", L"Inspect", L"Knock", L"Look", L"Bind", L"Soak", L"Check", L"Collect", L"Recover", L"Claim",
        L"Expand", L"Store", L"Withdraw", L"Park", L"Exhibit", L"Leave", L"Take", L"Study", L"Offer", L"Feed",
        L"Launch", L"Stow", L"Unpack", L"Pack", L"Brush", L"Light", L"Pray", L"Search", L"Ride", L"Board", L"Steer",
        L"Enter", L"Fill", L"Drink", L"Harvest", L"Use", L"Teleport", L"Deliver", L"Ask", L"Wake", L"Turn",
        L"Lift", L"Press", L"Copy", L"Fit", L"Tend", L"Identify", L"Adapt", L"Help", L"Carry", L"Visit", L"Pet", L"Mine",
    };
    const auto space = label.find(L' ');
    const std::wstring first = label.substr(0, space);
    for (const wchar_t *v : verbs)
        if (first == v) return first;
    return fallback && *fallback ? fallback : L"Interact";
}
void keyDown(int key) {
    const int rows = listRows();
    // Patch 727: the Controller page is the pad's picture, walked by where things are on it.
    if (page == 1 && !waiting) {
        if (!padKey(key)) {
            if (key == VK_ESCAPE) closeEditor();
            else if (key == VK_TAB) setPage(0);
        }
        if (key >= 0 && key < 256) suppressed[key] = true;
        return;
    }
    if (key == VK_ESCAPE) {
        if (waiting) { waiting = false; gamepad::layout::capture(-1); status.clear(); }
        else closeEditor();
    } else if (waiting) {
        if (page == 0) acceptKey(key); // the controller page waits for the pad, not for a key
    } else if (key == VK_TAB) {
        setPage(1 - page);
    } else if (key == VK_UP || key == VK_DOWN) {
        selected = (selected + (key == VK_UP ? rows + footerRows - 1 : 1)) % (rows + footerRows);
    } else if (key == VK_PRIOR || key == VK_NEXT) {
        selected=(std::clamp)(selected+(key==VK_NEXT?view.visible:-view.visible),0,rows+footerRows-1);
    } else if (key==VK_HOME || key==VK_END) {
        selected=key==VK_HOME?0:rows+footerRows-1;
    } else if (key==VK_LEFT || key==VK_RIGHT) {
        if(selected>=rows)selected=rows+(selected-rows+(key==VK_LEFT?2:1))%3;
        else if(page==1 && selected<padSettings)padAdjust(selected,key==VK_LEFT?-1:1,false);
    } else if (key == VK_RETURN) {
        activate(selected);
    }
    if (key >= 0 && key < 256) suppressed[key] = true;
}
void wheel(int delta) {
    if(!opened || waiting || page == 1)return;
    wheelCarry+=delta;const int steps=wheelCarry/WHEEL_DELTA;wheelCarry%=WHEEL_DELTA;
    if(!steps || view.visible>=listRows())return;
    const int total=listRows();
    view.first=(std::clamp)(view.first-steps*3,0,total-view.visible);
    if(selected<total)selected=(std::clamp)(selected,view.first,view.first+view.visible-1);
}
void click(int key, int x, int y) {
    if(key<0 || key>=256)return;
    suppressed[key] = true;
    if (waiting) {
        if (page == 0) acceptKey(key);
        else { waiting = false; gamepad::layout::capture(-1); status.clear(); } // a click stops waiting for the pad
        return;
    }
    if (page == 1) { if (key == VK_LBUTTON) padClick(x, y); return; }
    if (key != VK_LBUTTON || x < left || x >= left + width) return;
    // The two tabs under the title (drawn in draw()).
    if (y >= top + row - 1 && y < top + 2 * row - 4) {
        const int tab = x < left + width / 2 ? 0 : 1;
        if (tab != page) setPage(tab);
        return;
    }
    const int item=view.clicked(y-top-row*2,x-left,width,listRows());
    if(item>=0)activate(item);
}
float guideScale(int w,int h) {
    return (std::max)(.15f,(std::min)(1.f,(std::min)((w-16)/864.f,(h-22)/490.f)));
}
bool guideVisible(GameController *game) {
    return !opened && game->m_helpNode && game->m_helpNode->isVisible() &&
        game->m_gameScreen && game->m_gameScreen->isVisible() && !game->m_startScreen->isVisible() &&
        !game->m_optionsPanel->isVisible() && !game->m_systemPanel->isVisible();
}
void draw(GameController *game) {
    if (!opened) {
        if (!guideVisible(game)) return;
        const int w=game->m_windowWidth,h=game->m_windowHeight;
        const float scale=guideScale(w,h);
        const int step=(std::max)(13,int(19.f*scale));
        const int size=step-5, pad=9;
        const std::wstring tool=hotbarLabel("tool"), art=hotbarLabel("journey");
        // 2.2.18: sneaking and crawling are rogue skills from the skill book (SkillTreeFx.h); the guide shows
        // them to a rogue (marked while not yet learned) and leaves them out for every other class.
        const Creature *me=game->m_player;
        const bool rogue=me && me->m_entityData.classType==ClassRogue;
        const bool sneaks=me && skill_tree::canSneak(*me), crawls=me && skill_tree::canCrawl(*me);
        const std::wstring sneakLine=!rogue?L"":sneaks?L"Sneak (holds until you move)":L"Sneak (a rogue skill, not learned yet)";
        const std::wstring crawlLine=!rogue?L"":crawls?L"Crawl: slower, quieter still":L"Crawl (a later rogue skill)";
        std::vector<std::pair<std::wstring,std::wstring>> lines={
            {L"Skills: the skill trees",L"X"},
            {L"Guild jobs",hotbarLabel("quests")},
            {L"Use special item (glider, boat, rod, pipe...)",tool},
            {L"Rod: cast, strike, hold to reel",tool},
            {L"Pay out line",keycap(VK_SHIFT)+L" + "+tool},
            {L"Cut line",hotbarLabel("climb")+L" + "+tool},
            {L"Boat or glider: hold to fish, tap to leave",tool},
            {me && me->m_entityData.currentAbility==AbilitySailBoat?L"River: steer diagonally upstream to cross":L"",
             hotbarLabel("forward")+L" + "+hotbarLabel("left")+L" / "+hotbarLabel("right")},
            {L"Weapon art: hold to charge, release to strike",art}, // 2.2.39: the long charge
            // 2.2.15 combat movement; 2.2.16 walk, sneak and crawl.
            // 2.2.17: the dash cuts any attack; six dashes or four rolls to a full stamina bar.
            {L"Dash: a quick step out of any attack",hotbarLabel("dash")},
            {L"Roll",hotbarLabel("dodge")},
            {L"Walk (at a wall: climb)",hotbarLabel("climb")},
            {sneakLine,hotbarLabel("sneak")},
            {crawlLine,hotbarLabel("sneak")+L" + "+hotbarLabel("climb")},
            {L"Catch a partner's skyfall: arrow or jumping cut",hotbarLabel("attack")},
            {L"Parry: both buttons at once",hotbarLabel("attack")+L" + "+hotbarLabel("special")},
            {L"Melee: one flowing string; hold for a heavy finish",hotbarLabel("attack")},
            {L"Air string: slash, turning cut, overhead cut",hotbarLabel("jump")+L", "+hotbarLabel("attack")},
            {L"Bow or spell + side / back: a stepping shot",hotbarLabel("left")+L" / "+hotbarLabel("back")+L" + "+hotbarLabel("attack")}
        };
        lines.erase(std::remove_if(lines.begin(),lines.end(),[](const std::pair<std::wstring,std::wstring> &l){return l.first.empty();}),lines.end());
        const int rows=int(lines.size());
        int names=0,keys=0;
        for (const auto &line:lines) {
            names=(std::max)(names,pixels(game,line.first,size));
            keys=(std::max)(keys,pixels(game,line.second,size));
        }
        const int panel=(std::min)(w-12,names+keys+4*pad), right=(std::min)(panel/2,keys+pad);
        const int x=(w-panel)/2, y=(std::max)(0,(std::min)(h-rows*step-2*pad-3,int(10+392*scale)));
        // Alpha's pale-rimmed slate panel, each key set on its own plate.
        frame::window(float(x-4),float(y-4),float(panel+8),float(rows*step+2*pad+8),frame::Slate);
        for (int i=0;i<rows;++i) {
            const int baseline=y+pad+(i+1)*step-4, cap=size*4/5;
            const int plate=(std::min)(right,pixels(game,lines[i].second,size))+8;
            frame::keycap(float(x+panel-right-pad-4),float(baseline-cap-3),float(plate),float(cap+7),false);
        }
        frame::flush(game->m_device);
        for (int i=0;i<rows;++i) {
            const int baseline=y+pad+(i+1)*step-4;
            cell(game,x+pad,baseline,lines[i].first,false,size,panel-right-3*pad);
            cell(game,x+panel-right-pad,baseline,lines[i].second,true,size,right);
        }
        return;
    }
    if (page == 1) { drawPad(game); return; } // patch 727: the pad's picture
    // The pad has taken its button (or Menu cancelled): the row stops waiting.
    if (page == 1 && waiting && !gamepad::layout::capturing()) { waiting = false; status.clear(); }
    const int total=listRows();
    view.fit(game->m_windowHeight,total,selected);row=view.step;
    const int shown=view.visible;
    const int size=row-4,pad=12;
    // Patch 717: the open page's rows as name and value. Both pages are measured, so the panel keeps one width
    // whichever tab is open.
    const std::wstring askFor = page == 1 ? L"Press a button" : L"Press a key";
    std::vector<std::wstring> titles(total), labels(total);
    int widest=0,bindingWidth=(std::max)(pixels(game,L"Press a key",size),pixels(game,L"Press a button",size));
    for (int i=0,keyRows=shownRows();i<keyRows;++i) {
        const int a=actionAt(i);
        const std::string name=label(draft[a]);
        const std::wstring value(name.begin(),name.end());
        widest=(std::max)(widest,pixels(game,actions[a].title,size));
        bindingWidth=(std::max)(bindingWidth,pixels(game,value,size));
        if (page == 0) { titles[i]=actions[a].title; labels[i]=value; }
    }
    for (int i=0,rows=padRows();i<rows;++i) {
        const std::wstring title=padTitle(i), value=padValue(i);
        widest=(std::max)(widest,pixels(game,title,size));
        bindingWidth=(std::max)(bindingWidth,pixels(game,value,size));
        if (page == 1) { titles[i]=title; labels[i]=value; }
    }
    width=(std::min)(game->m_windowWidth-12,(std::max)(400,widest+bindingWidth+4*pad));
    const int keyColumn=width-pad-(std::min)(bindingWidth,width/2-pad);
    int height = (shown + 5) * row;
    left = (game->m_windowWidth - width) / 2;
    top = (game->m_windowHeight - height) / 2;
    // A carved panel under a title ribbon: the selected row is lit in brass and
    // every binding and button sits on a key plate. The hit areas in click()
    // are the same rows as before.
    frame::window(float(left),float(top),float(width),float(height));
    const int titleWidth=pixels(game,L"Controls",size)+24, ribbonX=left+(width-titleWidth)/2, ribbonY=top-row/2;
    frame::ribbon(float(ribbonX),float(ribbonY),float(titleWidth),float(row+6));
    frame::rule(float(left+pad),float(top+2*row-3),float(width-2*pad));
    // The two pages' tabs, between the ribbon and the rule (click() reads the same strip).
    const wchar_t *tabs[] = {L"Keyboard and mouse", L"Controller"};
    const int tabY=top+row-1, tabWidth=(width-2*pad-6)/2;
    for (int i = 0; i < 2; ++i)
        frame::keycap(float(left+pad+i*(tabWidth+6)),float(tabY),float(tabWidth),float(row-3),page==i);
    for (int i = 0; i < shown; ++i) {
        const int y = top + (2 + i) * row;
        frame::row(float(left+5),float(y),float(width-10),float(row),i+view.first==selected);
        const int capWidth=pixels(game,waiting && i+view.first==selected?askFor:labels[i+view.first],size);
        frame::keycap(float(left+keyColumn-5),float(y+2),float((std::min)(width-keyColumn-pad+6,capWidth+8)),float(row-3),i+view.first==selected);
    }
    for (int i = 0; i < 3; ++i)
        frame::keycap(float(left+pad+i*width/3-5),float(top+(shown+3)*row+1),float(width/3-2*pad+10),float(row-2),selected==total+i);
    frame::flush(game->m_device);
    text(game,ribbonX+12,ribbonY+(row+6+size*4/5)/2+1,L"Controls",false,size);
    for (int i = 0; i < 2; ++i) {
        const int fit=(std::min)(tabWidth-10,pixels(game,tabs[i],size));
        cell(game,left+pad+i*(tabWidth+6)+(tabWidth-fit)/2,tabY+row-5,tabs[i],page==i,size,tabWidth-10);
    }
    for (int i = 0; i < shown; ++i) {
        int y = top + (2 + i) * row;
        const int line = i+view.first;
        cell(game,left+pad,y+row-3,titles[line],false,size,keyColumn-2*pad);
        cell(game,left+keyColumn,y+row-3,waiting && line==selected?askFor:labels[line],line==selected,size,width-keyColumn-pad);
    }
    const wchar_t *buttons[] = {L"Defaults",L"OK",L"Cancel"};
    for (int i = 0; i < 3; ++i) cell(game,left+pad+i*width/3,top+(shown+4)*row-3,buttons[i],selected==total+i,size,width/3-2*pad);
    if (!status.empty()) cell(game,left+pad,top+height-4,status,true,size,width-2*pad);
    // 2.2.222: a plain word when rows are hidden (it was a raw "1 - 18 / 22" counter), and no second
    // pointer: the game's own cursor is drawn over every interface layer.
    else if(shown<total) {
        const wchar_t *more=view.first+shown<total?(view.first>0?L"More above and below":L"More below"):L"More above";
        cell(game,left+pad,top+height-4,more,false,size,width-2*pad);
    }
}
void sample(bool *inputs, const unsigned char *keys, const unsigned char *buttons, bool cursor) {
    Layout layout;
    {
        std::lock_guard<std::mutex> guard(layoutMutex);
        layout = active();
    }
    for (int key = 1; key < 256; ++key)
        if (suppressed[key] && !held(key,keys,buttons)) suppressed[key] = false;
    for (int i = 0; i < count; ++i) {
        int slot = actions[i].slot;
        if (slot < 0) continue;
        int key = layout[i];
        if (cursor && (slot == InputMouseLeft || slot == InputMouseRight || slot == InputMouseMiddle))
            key = actions[i].initial;
        inputs[slot] = !opened && !suppressed[key] && held(key,keys,buttons);
    }
    const int pencilKey=layout[index("pencil")];
    const bool down=held(pencilKey,keys,buttons);
    pencilPressed=!opened && !suppressed[pencilKey] && down && !pencilHeld;
    pencilHeld=down;
    const int toolKey=layout[index("tool")];
    toolKeyHeld=!opened && !cursor && !suppressed[toolKey] && held(toolKey,keys,buttons);
    const int journeyKey=layout[index("journey")];
    journeyKeyHeld=!opened && !cursor && !suppressed[journeyKey] && held(journeyKey,keys,buttons);
    const int dashKey=layout[index("dash")];
    dashKeyHeld=!opened && !cursor && !suppressed[dashKey] && held(dashKey,keys,buttons);
    const int sneakKey=layout[index("sneak")];
    sneakKeyHeld=!opened && !cursor && !suppressed[sneakKey] && held(sneakKey,keys,buttons);
    if (opened) { inputs[InputKeyShift] = false; inputs[InputKeyShift2] = false; }
}
}
}
