#pragma once
// 2.2.12 Esc menu bar (the player on 2.2.11: "add all of the new menus you've made to that list of icons,
// making icons for all of the new lists in the same style so they fit in naturally").
//
// Alpha's bar is six menubutton clones from gui.plx, each textured with a 16x16 icon from data3.db
// (help, skills, crafting, inventory, worldmap, system) and labelled with its key. Nova's own menus
// that the player opens themselves join it as more clones of the same template:
// - Quest journal: the wollay-quests field journal (the "journal" key, J by default);
// - Guild jobs: the guild journal (the "quests" key, K by default; GuildMenuView.inl);
// - Beacon Control: the wollay-pvp arena panel (F7).
// 2.2.17: the quest journal (ledger) and Beacon Control buttons are retired (shown() is false for
// both); only the guild journal joins Alpha's six.
// Their icons are drawn here pixel for pixel in Alpha's menu-icon rule, measured on inventory.png,
// worldmap.png and system.png: flat fills with one darker shade (left and lower faces), a one-pixel
// black edge around the shape and a one-pixel white rim around that, nearest filtering.
// The Esc menu shows an icon only when its menu can open (the mod is running; the guild journal only
// in a living world). The shown icons stay 60 pixels apart and centred, Alpha's spacing, with system
// last as in Alpha. The hovered icon's name is written above it.
// Menus reached from people (the hall's talk menu and its rank page, shops, smiths, cooks) and the
// controls editor (inside Options, under the system icon) stay where they are.
#include "cube/GameController.h"
#include "cube/GuildBoardView.h"
#include "cube/NovaSkin.h"
#include "cube/WollayControls.h"
#include "Nova.h"
#include "plasma/Engine.h"
#include "plasma/Node.h"
#include "plasma/SmoothMeshShape.h"
#include "plasma/Texture.h"
#include "plasma/Transformation.h"
#include "plasma/Widget.h"
#include <string>
#include <windows.h>

namespace cube {
namespace menu_bar {
constexpr int IconSize = 16;
// One icon: 16 rows of 16 palette letters ('.' clear).
struct Icon {
    const char *rows[IconSize];
};
inline const Icon &icon(int button)
{
    static const Icon journal = {{
        // A bound journal: red boards on a dark spine, a gilt clasp, the page block below.
        "................",
        "...WWWWWWWWWW...",
        "..W##########W..",
        ".W#DRRRRRRRRR#W.",
        ".W#DRLLRRRRRR#W.",
        ".W#DRRGGGGGRR#W.",
        ".W#DRRGDDDgRR#W.",
        ".W#DRRgggggRR#W.",
        ".W#DRRRRRRRRR#W.",
        ".W#DDDDDDDDDD#W.",
        ".W#D##########W.",
        ".W#DPPPPPPPPP#W.",
        ".W#DDDDDDDDDD#W.",
        "..W##########W..",
        "...WWWWWWWWWW...",
        "................",
    }};
    static const Icon guildJobs = {{
        // A guild notice: a written sheet with the hall's red wax seal.
        "....WWWWWWWW....",
        "...W########W...",
        "..W#pPPPPPPP#W..",
        "..W#pPPPPPPP#W..",
        "..W#pPkkkkkP#W..",
        "..W#pPPPPPPP#W..",
        "..W#pPkkkkPP#W..",
        "..W#pPPPPP###W..",
        "..W#pPkkk#rrr#W.",
        "..W#pPPP#shhrr#W",
        "..W#pPkk#srrrr#W",
        "..W#pppp#srrrs#W",
        "...W######sss#W.",
        "....WWWWWW###W..",
        "..........WWW...",
        "................",
    }};
    static const Icon beacon = {{
        // A team banner on its pole and stone foot, the beacon's gold square on the cloth.
        "....WW..........",
        "...W##WWWWWWWW..",
        "..W#Yy########W.",
        "..W#oOBBBBBBBb#W",
        "..W#oOBBBBBBBb#W",
        "..W#oOBBYYBBb#W.",
        "..W#oOBBYyBBb#W.",
        "..W#oOBBBBBBBb#W",
        "..W#oObbbbbbbb#W",
        "..W#oO########W.",
        "..W#oO#WWWWWWW..",
        ".W#SSSS#W.......",
        "W#TTTTTT#W......",
        ".W######W.......",
        "..WWWWWW........",
        "................",
    }};
    switch (button) {
    case GameMenuGuildJobs: return guildJobs;
    case GameMenuBeaconControl: return beacon;
    default: return journal;
    }
}
// The palette, from Alpha's own icons where they have the colour (gold and orange from crafting.png,
// greys from crafting.png and inventory.png, blues from worldmap.png, parchment from skills.png).
inline void colour(char c, unsigned char *out)
{
    unsigned char r = 0, g = 0, b = 0, a = 255;
    switch (c) {
    case 'W': r = g = b = 255; break;
    case '#': break;
    case 'R': r = 200; g = 44; b = 36; break;    // journal boards
    case 'D': r = 146; g = 26; b = 22; break;    // their shade and the spine
    case 'L': r = 236; g = 92; b = 74; break;    // the boards' sheen
    case 'P': r = 253; g = 225; b = 189; break;  // paper
    case 'p': r = 223; g = 182; b = 134; break;  // paper's shade
    case 'G': case 'Y': r = 255; g = 193; b = 74; break; // gold
    case 'g': case 'y': r = 255; g = 152; b = 74; break; // gold's shade
    case 'k': case 'S': r = g = b = 118; break;  // ink lines, stone
    case 'T': r = g = b = 99; break;             // stone's shade
    case 'o': r = g = b = 133; break;            // pole
    case 'O': r = g = b = 102; break;            // pole's shade
    case 'r': r = 214; g = 38; b = 30; break;    // wax
    case 's': r = 150; g = 20; b = 16; break;    // wax's shade
    case 'h': r = 255; g = 123; b = 74; break;   // wax's light
    case 'B': r = 0; g = 144; b = 255; break;    // banner
    case 'b': r = 0; g = 90; b = 255; break;     // banner's shade
    default: a = 0; break;
    }
    out[0] = r; out[1] = g; out[2] = b; out[3] = a;
}
// The icon as a texture with Alpha's menu-icon format (RGBA, nearest, no wrap).
inline plasma::Texture *texture(plasma::Engine *engine, int button)
{
    const Icon &art = icon(button);
    unsigned char pixels[IconSize * IconSize * 4];
    for (int y = 0; y < IconSize; ++y)
        for (int x = 0; x < IconSize; ++x)
            colour(art.rows[y][x], pixels + 4 * (y * IconSize + x));
    return engine->createTexture(IconSize, IconSize, pixels,
                                 plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST,
                                                       plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_WRAP_NONE,
                                                       plasma::TEXTURE_WRAP_NONE),
                                 L"", false);
}

inline const char *journalMod() { return "wollay-quests"; }
inline const char *beaconMod() { return "wollay-pvp"; }
constexpr int BeaconKey = VK_F7; // wollay-pvp/main.lua's panel key

inline const wchar_t *name(int button)
{
    switch (button) {
    case GameMenuHelp: return L"Help";
    case GameMenuSkills: return L"Skills";
    case GameMenuCrafting: return L"Crafting";
    case GameMenuInventory: return L"Inventory";
    case GameMenuWorldMap: return L"World map";
    case GameMenuSystem: return L"System";
    case GameMenuQuestJournal: return L"Quest journal";
    case GameMenuGuildJobs: return L"Guild jobs";
    case GameMenuBeaconControl: return L"Beacon Control";
    default: return L"";
    }
}
// The key written on a button (Alpha's six keep their gui.plx letters).
inline std::wstring keyLabel(int button)
{
    std::string key;
    switch (button) {
    case GameMenuQuestJournal: key = controls::label(controls::binding("journal")); break;
    case GameMenuGuildJobs: key = controls::label(controls::binding("quests")); break;
    case GameMenuBeaconControl: key = "F7"; break;
    default: break;
    }
    if (key == "Unassigned") key.clear();
    return std::wstring(key.begin(), key.end());
}
// Whether the bar shows this button: Alpha's always, Nova's while their menu can open.
inline bool shown(GameController &g, int button)
{
    switch (button) {
    // 2.2.17 (the player: "the quest ledger looks sloppy, as well as the chronicle. I dont even think
    // theyre needed since quests are shown in the journal"): the wollay-quests ledger and its
    // Chronicle are retired (their Lua no longer opens them); the guild journal (K) stays.
    case GameMenuQuestJournal: return false;
    case GameMenuGuildJobs: return g.m_world.m_livingGeography;
    // 2.2.17 (the player: "What is beacon control? ... You can probably remove it. ... We dont need pvp
    // anything."): the arena panel is retired. The button is never shown and Nova.cpp no longer
    // hands wollay-pvp its F7/F8 keys, so no match can be joined; its packets and saved standings
    // are left as they were.
    case GameMenuBeaconControl: return false;
    default: return button >= 0 && button < GameMenuButtonCount;
    }
}
// Left to right: Alpha's help .. world map, Nova's menus, then Alpha's system last.
constexpr int order[GameMenuButtonCount] = {GameMenuHelp,         GameMenuSkills,    GameMenuCrafting,
                                            GameMenuInventory,    GameMenuWorldMap,  GameMenuQuestJournal,
                                            GameMenuGuildJobs,    GameMenuBeaconControl, GameMenuSystem};
constexpr int Spacing = 60;   // Alpha's: 60 pixels between the buttons' centres
constexpr int RowAbove = 140; // the row's centre, above the window's bottom edge

// Clones Nova's buttons from Alpha's menubutton template (after Alpha's six, in GameMenuButton order).
inline void create(GameController &g, plasma::Node *menuButton, plasma::Node *parent)
{
    for (int button = GameMenuQuestJournal; button < GameMenuButtonCount; ++button) {
        plasma::Node *node = menuButton->clone(parent);
        g.m_menuButtons.push_back(node);
        node->setText(keyLabel(button));
        plasma::Shape *shape = node->getShape();
        if (!shape || shape->getType() != plasma::SHAPE_SMOOTH_MESH) continue;
        auto *mesh = static_cast<plasma::SmoothMeshShape *>(shape);
        plasma::Texture *art = texture(g.m_engine, button);
        mesh->m_texture = art ? art->id() : -1;
        mesh->updateDrawingTextures();
    }
}
// Shows the bar's buttons while the Esc menu is open and lays the shown ones out centred; keeps
// Nova's key letters on their bindings.
inline void place(GameController &g)
{
    static unsigned int labelled = 0;
    const unsigned int revision = controls::revision() + 1;
    const bool relabel = labelled != revision;
    labelled = revision;
    int count = 0;
    for (int button : order)
        if (button < int(g.m_menuButtons.size()) && shown(g, button)) ++count;
    int slot = 0;
    for (int button : order) {
        if (button >= int(g.m_menuButtons.size())) continue;
        plasma::Node *node = g.m_menuButtons[size_t(button)];
        if (relabel && button >= GameMenuQuestJournal) node->setText(keyLabel(button));
        const bool visible = g.m_gameMenuOpen && shown(g, button);
        node->setVisible(visible);
        if (!shown(g, button)) continue;
        plasma::Transformation *t = node->transformation();
        t->m_translation = plasma::Vector<2, float>(float(g.m_windowWidth / 2 + (slot * 2 - count + 1) * (Spacing / 2)),
                                                    float(g.m_windowHeight - RowAbove)) -
                           t->m_pivot.value();
        t->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        ++slot;
    }
}
// The hovered button, or -1.
inline int hovered(GameController &g)
{
    if (!g.m_gameMenuOpen) return -1;
    for (int button = 0; button < int(g.m_menuButtons.size()); ++button) {
        plasma::Node *node = g.m_menuButtons[size_t(button)];
        if (node->isVisible() && node->widget() && node->widget()->isPointerOver()) return button;
    }
    return -1;
}
// Opens one of Nova's menus from its button (the Esc menu closes first, as the guild tab did).
inline bool open(GameController &g, int button)
{
    if (button < GameMenuQuestJournal || !g.m_player || !shown(g, button)) return false;
    g.m_gameMenuOpen = false;
    g.m_mapOpen = false;
    const nova::Context context{&g.m_world, g.m_player, nullptr, &g};
    if (button == GameMenuGuildJobs) {
        guild_board::openJournalMenu(g);
    } else if (button == GameMenuQuestJournal) {
        // The field journal opens on its own key (main.lua "input.key"); only its mod hears this one.
        const std::string mod = journalMod();
        nova::fire(nova::Key, 0, context, {{"key", controls::binding("journal")}}, &mod);
    } else if (button == GameMenuBeaconControl) {
        const std::string mod = beaconMod();
        nova::fire(nova::Key, 0, context, {{"key", BeaconKey}}, &mod);
    }
    return true;
}
// The hovered button's name above it, in the menus' outlined text.
inline void drawName(GameController &g)
{
    const int button = hovered(g);
    if (button < 0) return;
    auto &st = skin::state();
    const float keepAlpha = st.alpha, keepK = st.k;
    skin::useEngine(g.m_engine);
    plasma::Node *node = g.m_menuButtons[size_t(button)];
    plasma::Transformation *t = node->transformation();
    const float x = t->m_translation.value()[0] + t->m_pivot.value()[0];
    const float y = float(g.m_windowHeight - RowAbove) - 34.f;
    skin::text(name(button), x, y, 11.f, skin::pal::ink, 1, true, 2.f);
    st.alpha = keepAlpha;
    st.k = keepK;
}
}
}
