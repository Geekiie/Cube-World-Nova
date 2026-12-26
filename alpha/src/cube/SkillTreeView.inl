// 2.2.18 the skill book: client side of the skill trees (SkillTree.h, SkillTreeWorld.h, SkillTreeView.h).
// Included at the end of GameControllerRender.cpp. Notes: ...\nova-wave\notes2218\skills.md.
//
// The player on 2.2.17: "please make a super expanded upon skill tree like a real rpg. Currently it's just dog
// shit ... I want you to have a huge massive skill tree for every single class."
// The book is one glass card (NovaSkin style 4, like the guild journal): a banner with the points to
// spend; a rail of tabs (the class tree, the two specialization trees, the six character trees); the
// chosen tree as a pannable, zoomable grid of nodes joined by their prerequisite lines and marked by
// tier; the ability keys strip and the actions along the foot; a tooltip with the numbers.
// Each node has its own drawing. The smaller tab and ultimate masks keep
// their original resolution and the same two-pixel border treatment.
// Mouse: click learns a rank (held as a pending change until Learn or closing the book), right-click
// takes back a rank bought this visit, drag pans, the wheel zooms. Keys 1-4 over a learned active put it
// on that ability key; Esc closes; Left / Right change tree.
#include "cube/SkillTree.h"
#include "cube/ElementArtIds.h"
#include "cube/TalentRelay.h"
#include "cube/SkillTreeWorld.h"
#include "cube/KillExperience.h" // 2.2.20: the charting share (kill_xp::Pace, worldPace)
#include "cube/SkillTreeView.h"
#include "SkillArt.h"
#include "cube/CookingMeal.h" // 2.2.223
#include "cube/Elixirs.h"     // patch 748
#include "cube/NovaSkin.h"
#include "cube/NovaPixelArt.h"
#include "cube/NovaDialogMenu.h"
#include "cube/CombatMoves.h"
#include "cube/ClassSchools.h"
#include "cube/WollayControls.h"
#include "cube/TownDepths.h"
#include "cube/widgets/SkillWidget.h"
#include "cube/widgets/ChatWidget.h"
#include "plasma/Texture.h"
#include "cube/SkillBookNavigation.h"
#include <map>
#include <vector>

namespace cube {
namespace skill_view {
namespace {
using namespace skill_tree;

// ---- icons ----------------------------------------------------------------------------------------
// a: the tree's colour, b: its shade, c: its light; w white, k black, n steel, o wood, y gold, r red.
const char *const *mask(int glyph)
{
    static const char *const masks[GGlyphCount][12] = {
        /* GSword */ {"..........wn", ".........wnn", "........wnn.", ".......wnn..", "......wnn...", "..a..wnn....", "..aawnn.....", "...aan......", "..aoaa......", ".oo..a......", "oo..........", "o..........."},
        /* GShield */ {"..aaaaaaaa..", ".acccccccca.", ".acaaaaaaca.", ".acaayyaaca.", ".acayyyyaca.", ".acaayyaaca.", ".acaayyaaca.", "..caaaaaac..", "..caaaaaac..", "...caaaac...", "....caac....", ".....cc....."},
        /* GHeart */ {"............", "..aa....aa..", ".acaa..aaba.", ".acaaaaaaba.", ".aaaaaaaaba.", ".aaaaaaaaba.", "..aaaaaaba..", "...aaaaba...", "....aaba....", ".....ab.....", "............", "............"},
        /* GBoot */ {"............", "...oooo.....", "...oaao.....", "...oaao.....", "...oaao.....", "...oaao.....", "...oaaao....", "...oaaaaoo..", "..ooaaaaaao.", "..oaaaaaaaao", "..oooooooooo", "............"},
        /* GWing */ {"............", "..........aa", "........aaca", "......aaccab", "....aaccaab.", "..aaccaabb..", ".accaabb....", "acaabb......", "aabb..b.....", "bb...b......", "....b.......", "............"},
        /* GWave */ {"............", "............", "...cc.......", "..caac....cc", ".caaaac..caa", "caabbaaccaab", "abb..baaaab.", "b......bbb..", "...cc.......", "..caac....cc", ".caabaacccab", "cab...baaab."},
        /* GHand */ {"....a.a.....", "..a.a.a.a...", "..a.a.a.a...", "..a.a.a.a...", "..aaaaaaa.a.", "..aaaaaaaaa.", "..aaaaaaaa..", "..aaaaaaaa..", "...aaaaaa...", "...aaaaaa...", "....aaaa....", "............"},
        /* GPick */ {"..nnnnnnn...", ".nwwwwwwwn..", "nn...o...nn.", "n....o....n.", ".....o......", ".....o......", ".....o......", ".....o......", ".....a......", ".....a......", ".....o......", "............"},
        /* GLeaf */ {"..........a.", "........aaa.", "......aacaa.", "....aacaaab.", "...aacaaab..", "..aacaaab...", "..acaaab....", ".acaaab.....", ".aaabb......", ".abb........", "o...........", "............"},
        /* GFish */ {"............", "............", "....aaaa....", "..aacccaa..a", ".awcaaaaaaaa", "akaaaaaaaab.", ".aaaaaaabbaa", "..bbbbbbb..a", "....bbbb....", "............", "............", "............"},
        /* GHammer */ {"..nnnnnn....", "..nwwwwn....", "..nnnnnnn...", "..nnnnnn....", ".....o......", ".....o......", ".....o......", ".....o......", ".....o......", ".....a......", ".....a......", "............"},
        /* GCoin */ {"............", "...yyyyyy...", "..yccccccy..", ".ycyyyyyycy.", ".ycyywwyycy.", ".ycyywyyycy.", ".ycyywyyycy.", ".ycyywwyycy.", ".ycyyyyyycy.", "..yccccccy..", "...yyyyyy...", "............"},
        /* GScales */ {".....n......", "..nnnnnnn...", "..n..n..n...", ".n...n...n..", ".n...n...n..", "aaa..n..aaa.", "bbb..n..bbb.", ".....n......", ".....n......", "...nnnnn....", "..nnnnnnn...", "............"},
        /* GScroll */ {"..oooooooo..", ".owwwwwwwwo.", "..wkkkkkkw..", "..wwwwwwww..", "..wkkkkkkw..", "..wwwwwwww..", "..wkkkkkww..", "..wwwwwwww..", "..wwwwwaaw..", ".owwwwaaaao.", "..oooooaao..", "............"},
        /* GBanner */ {"..o.........", "..oaaaaaaaa.", "..oacccccaa.", "..oaaayyaaa.", "..oaaayyaaa.", "..oaacccaaa.", "..oaaaaaaaa.", "..oaaaa.aaa.", "..oaa....aa.", "..o.........", "..o.........", ".ooo........"},
        /* GEye */ {"............", "............", "...bbbbbb...", "..bwwwwwwb..", ".bwwaaaawwb.", "bwwakkkkawwb", "bwwakkkkawwb", ".bwwaaaawwb.", "..bwwwwwwb..", "...bbbbbb...", "............", "............"},
        /* GMap */ {"............", ".wwwwwwwwww.", ".wwawwwwwww.", ".wwaawwwkww.", ".wwwaawwwww.", ".wwwwaaawww.", ".wkwwwwaaww.", ".wwwwwwwaww.", ".wwwwwwkaaw.", ".wwwwwwwwww.", "............", "............"},
        /* GLamp */ {"....kkkk....", ".....kk.....", "...nnnnnn...", "..nyyyyyyn..", "..nyccccyn..", "..nycwwcyn..", "..nycwwcyn..", "..nyccccyn..", "..nyyyyyyn..", "...nnnnnn...", "....nnnn....", "............"},
        /* GChest */ {"............", "..oooooooo..", ".oaaaaaaaao.", ".oaaaaaaaao.", ".oooooooooo.", ".oaaayyaaao.", ".oaaaykaaao.", ".oaaaaaaaao.", ".oaaaaaaaao.", ".oooooooooo.", "............", "............"},
        /* GCompass */ {"...nnnnnn...", "..nwwwwwwn..", ".nwwwrrwwwn.", "nwwwwrrwwwwn", "nwwwwrrwwwwn", "nwwwwkkwwwwn", "nwwwwkkwwwwn", "nwwwwaawwwwn", "nwwwwaawwwwn", ".nwwwaawwwn.", "..nwwwwwwn..", "...nnnnnn..."},
        /* GBow */ {"............", "..ooo.......", "....oo..w...", ".....o.w....", "......ow....", "..aannnnnnwc", "......ow....", ".....o.w....", "....oo..w...", "..ooo.......", "............", "............"},
        /* GArrow */ {"..........cw", ".........cnc", "........nn.c", ".......nn...", "......nn....", ".....nn.....", "....nn......", "...nn.......", ".aan........", "aa.a........", "a..a........", "............"},
        /* GDagger */ {"..........w.", ".........wn.", "........wn..", ".......wn...", "......wn....", ".....wn.....", "...a.n......", "....aa......", "...aoa......", "..o..a......", ".o..........", "............"},
        /* GFist */ {"............", "...aaaaaa...", "..acacacaa..", "..aaaaaaaab.", "..acacacaab.", "..aaaaaaaab.", "..aaaaaaaab.", "...aaaaaab..", "....aaaab...", "....bbbb....", "............", "............"},
        /* GStaff */ {"........ccc.", ".......cwwc.", ".......cwac.", "........ccc.", "........o...", ".......o....", "......o.....", ".....o......", "....o.......", "...o........", "..o.........", ".o.........."},
        /* GFlame */ {".....a......", "....aa......", "....aca.....", "...acca..a..", "..accca.aa..", "..acccaaca..", ".accwwccca..", ".accwwwcca..", ".acwwwwwca..", "..acwwwca...", "...aaaaa....", "............"},
        /* GDrop */ {".....a......", ".....a......", "....aca.....", "....aca.....", "...acaaa....", "...awaaa....", "..awaaaaa...", "..awaaaab...", "..aaaaaab...", "...aaaab....", "....bbb.....", "............"},
        /* GBolt */ {"......aaa...", ".....aca....", "....aca.....", "...acaaaaa..", "..aaaaaca...", "......ca....", ".....ca.....", "....ca......", "...ca.......", "..ca........", "..a.........", "............"},
        /* GSkull */ {"...wwwwww...", "..wwwwwwww..", ".wwwwwwwwww.", ".waawwwwaaw.", ".waawwwwaaw.", ".wwwwkkwwww.", "..wwwwwwww..", "...wkwwkw...", "...wwwwww...", "....w.w.....", "............", "............"},
        /* GStar */ {".....a......", "....aca.....", "....aca.....", "aaaaacaaaaa.", ".aaccwccaa..", "..aaccccaa..", "..acaaaaca..", ".aca....aca.", ".aa......aa.", "............", "............", "............"},
        /* GClock */ {"...nnnnnn...", "..nwwwwwwn..", ".nwwwkwwwwn.", "nwwwwkwwwwwn", "nwwwwkwwwwwn", "nwwwwkaaawwn", "nwwwwwwwwwwn", "nwwwwwwwwwwn", ".nwwwwwwwwn.", "..nwwwwwwn..", "...nnnnnn...", "............"},
        /* GTarget */ {"...aaaaaa...", "..a......a..", ".a..cccc..a.", "a..c....c..a", "a.c..aa..c.a", "a.c.awwa.c.a", "a.c.awwa.c.a", "a.c..aa..c.a", "a..c....c..a", ".a..cccc..a.", "..a......a..", "...aaaaaa..."},
        /* GMask */ {"............", "............", ".aaaaaaaaaa.", "aaaaaaaaaaaa", "aakkaaaakkaa", "akwkaaaakwka", "aakkaaaakkaa", ".aaaaaaaaaa.", "..aaa..aaa..", "............", "............", "............"},
        /* GMoon */ {"....aaaa....", "..aacca.....", ".acca.......", ".aca........", "acca........", "acca........", "acca........", "acca......a.", ".acca....aa.", ".aacca.aaa..", "..aaaaaaa...", "....aaa....."},
        /* GCrown */ {"............", "............", "y....y....y.", "yy..yyy..yy.", "yyy.yay.yyy.", "yyyyyyyyyyy.", "yyayyyyyayy.", "yyyyyyyyyyy.", "ywwwwwwwwwy.", "yyyyyyyyyyy.", "............", "............"},
        /* GFlask */ {"....nnnn....", "....wkkw....", ".....ww.....", ".....ww.....", "....wwww....", "...waaaaw...", "..waccaaaw..", "..waaaaaaw..", "..waaaaaaw..", "...waaaaw...", "....wwww....", "............"},
        /* GMeat */ {"............", "....aaaa....", "...aacaaa...", "..aacaaaaa..", "..aaaaaaaab.", "..aaaaaaab..", "...aaaaab...", "....bbbw....", "......ww....", ".....wwww...", "......ww....", "............"},
        /* GFeather */ {"..........w.", "........wwa.", ".......waa..", "......waa...", ".....waa....", "....waa.....", "...waa......", "..waa.......", "..wa........", ".wa.........", ".n..........", "n..........."},
        /* GPaw */ {"............", "..aa....aa..", "..aa....aa..", "............", ".aa..aa..aa.", ".aa..aa..aa.", "............", "...aaaaaa...", "..aaaaaaaa..", "..aaaaaaaa..", "...aaaaaa...", "............"},
        /* GAnchor */ {".....nn.....", "....n..n....", ".....nn.....", "..nnnnnnnn..", ".....nn.....", ".....nn.....", ".....nn.....", "n....nn....n", "nn...nn...nn", ".nn..nn..nn.", "..nnnnnnnn..", "............"},
        /* GRune */ {"..aaaaaaaa..", ".abbbbbbbba.", ".abcbbbbcba.", ".abbcbbcbba.", ".abbbccbbba.", ".abbbccbbba.", ".abbcbbcbba.", ".abcbbbbcba.", ".abbbbbbbba.", "..aaaaaaaa..", "............", "............"},
        /* GSwirl */ {"....aaaa....", "..aa....a...", ".a..ccc..a..", "a..c...c..a.", "a.c..a..c.a.", "a.c.a.a.c.a.", "a.c..a.c..a.", "a..c..c..a..", ".a..cc..a...", "..a....a....", "...aaaa.....", "............"},
        /* GHorn */ {"............", "..........aa", "........aaca", "......aacca.", "....aacca...", "..aacaaa....", ".acaaaa.....", "aaaaa.......", "waa.........", "ww..........", "............", "............"},
        /* GPlus */ {"....aaaa....", "....acca....", "....acca....", "aaaaaccaaaaa", "accccwwcccca", "accccwwcccca", "aaaaaccaaaaa", "....acca....", "....acca....", "....aaaa....", "............", "............"},
        /* GAnvil */ {"............", "............", "nnnnnnnnnn..", ".nwwwwwwwnnn", "..nnnnnnnnn.", "....nnnn....", "....nnnn....", "...nnnnnn...", "..nnnnnnnn..", "..nnnnnnnn..", "............", "............"},
        /* GAxe */ {"...aaaa.....", "..acccao....", ".acaaaao....", ".acaaaao....", "..aaaa.o....", ".......o....", ".......o....", ".......o....", ".......o....", ".......o....", ".......oo...", "............"},
        /* GSnow */ {".....c......", "...c.c.c....", "....ccc.....", ".c..ccc..c..", "..c.ccc.c...", "ccccwwwcccc.", "..c.ccc.c...", ".c..ccc..c..", "....ccc.....", "...c.c.c....", ".....c......", "............"},
        /* GFoot */ {"............", ".aa.........", "aaaa........", "aaaa........", ".aa....aa...", "......aaaa..", "......aaaa..", ".a.a...aa...", "......a.a...", "............", "............", "............"},
        /* GBed */ {"............", "............", "............", "o...........", "oww.........", "owwaaaaaaaa.", "oaaaaaaaaaao", "obbbbbbbbbbo", "o..........o", "o..........o", "............", "............"},
        /* GMountain */ {"............", ".....w......", "....waa.....", "...waaaa....", "...aaaaa.a..", "..aaaaaaaaa.", "..aabaaaaaa.", ".aabbaaaabaa", ".abbbaaabbaa", "aabbbbaabbba", "aaaaaaaaaaaa", "............"},
        // 2.2.222 the ultimates (SkillTree.h GUltFirst..): drawn with a gold rim (icon).
        /* GUltFissure */ {"......wn....", ".....wnn....", ".....wnn....", ".....wnn....", "...yyyyyy...", ".....oo.....", ".....oo.....", "..c..aa..c..", ".cac.aa.cac.", "cab.ba.ab.ac", "ab.bb..bb.ba", "aaaaa..aaaaa"},
        /* GUltRampage */ {".aa......aa.", "acaa.nn.aaca", "accaanwnaaca", "accaaonaacca", ".aca.oo.aca.", "..a..oo..a..", ".....oo.....", ".....oo.....", "cc...oo...cc", "..c..oo..c..", "...cc..cc...", "bbbbbbbbbbbb"},
        /* GUltDome */ {"...cccccc...", "..c......c..", ".c........c.", "c..aaaaaa..c", "c.acccccca.c", "c.acayyaca.c", "c.acyyyyca.c", "c.acayyaca.c", "c..acaaca..c", "c...acca...c", "c....aa....c", "bbbbbbbbbbbb"},
        /* GUltHunt */ {"............", "aa........aa", "caa......aac", ".caa.ww.aac.", "..caawwaac..", "...cayyac...", "....aaaa....", "....baab....", "...b.aa.b...", "..b..bb..b..", ".....b.b....", "............"},
        /* GUltComet */ {"cc..........", "caac........", ".caaac......", "..caaac.....", "...caawc....", "....caww....", ".....cwwn...", "......wnn...", ".......nnw.n", "........nnwn", ".........nnn", "........nnnn"},
        /* GUltPhantom */ {"..b...a...c.", "...b...a...c", "....b...a..w", ".....b...a.w", "....b...a..w", "...b...a...c", "..b...a...c.", "............", "bbb.aaa.cccw", "............", "............", "............"},
        /* GUltRift */ {"....aaaa....", "..aa....cc..", ".a..bbbb..c.", "a..b....a..c", "a.b..ww..a.c", "a.b.wyyw.a.a", "c.a.wyyw.b.a", "c.a..ww..b.a", "c..a....b..a", ".c..aaaa..a.", "..cc....aa..", "....aaaa...."},
        /* GUltMeteor */ {"c...........", "ac..c.......", ".aac.c......", "..aaac.c....", "...aaacc....", "....abbbb...", "...abkbbbb..", "...abbbkbbb.", "...abbbbbbb.", "....abkbbb..", ".....abbb...", "............"},
        /* GUltTide */ {"......cccc..", "....ccaaaac.", "...caaawwac.", "..caaw..ccc.", "..caw.......", ".caa........", ".caa....c...", "caaa...cac..", "caaab.caaac.", "aaabbaaaabaa", "abbbbbbbbbbb", "............"},
        /* GUltPeak */ {"...aaaaaa...", "..acacacaa..", "..acacacab..", "..aaaaaaab..", "...aaaaab...", "....aaab....", "....w.......", "...waa..w...", "..waaaa.aa..", ".waaabaaaba.", "waabbbaabbba", "aaaaaaaaaaaa"},
        /* GUltCrown */ {"............", "w....w....w.", "cw..cwc..cw.", "cac.cac.cac.", "caacaaacaac.", "caaaaaaaaac.", "yyyyyyyyyyy.", "yaayaayaay..", "yyyyyyyyyyy.", ".....w......", "....ww......", "...w........"},
        /* GUltLotus */ {".....nn.....", ".....wn.....", "..n..wn..n..", "...w.wn.w...", "....waaw....", "nwwwaccawwwn", "....waaw....", "...w.wn.w...", "..n..wn..n..", ".....wn.....", ".....nn.....", "............"},
        /* GUltExecute */ {"......wn....", "......wn....", "...aaawnaa..", "..aaaawnaaa.", ".aaaaawnaaaa", ".akkaawnkkaa", ".akkaawnkkaa", ".aaaaayyaaaa", "..aaa.oo.aa.", "..a.a.oo.a..", "......oo....", "............"},
        /* GUltTempest */ {".....c......", ".....ac.....", "....aac.....", "....aan..aac", "ccaaaanwaac.", ".caanw.wn...", "...nw.wnaac.", ".caawnaaaacc", "caa..naa....", ".....caa....", ".....ca.....", "......c....."},
        /* GUltSigil */ {"....cccc....", "..cc....cc..", ".c...aa...c.", ".c..a..a..c.", "c..a.ww.a..c", "c.aaawwaaa.c", "c...awwa...c", "c..a.ww.a..c", ".c..a..a..c.", ".c...aa...c.", "..cc....cc..", "....cccc...."},
        /* GUltOath */ {"..a.a.a.....", "..a.a.a.a...", "..aca.aca...", "..acacaca.a.", "..aaaaaaaca.", "..aaaaaaaa..", "...aaaaaa...", "...abbbba...", "...abbbba...", "..oabbbbao..", "oooooooooooo", "bbbbbbbbbbbb"},
        /* GUltProphecy */ {"y....y....y.", ".y..yyy..y..", "yyy..y..yyy.", ".y.......y..", "...bbbbbb...", "..bwwwwwwb..", ".bwwaaaawwb.", "bwwakwwkawwb", "bwwakkkkawwb", ".bwwaaaawwb.", "..bwwwwwwb..", "...bbbbbb..."},
    };
    return masks[(std::max)(0, (std::min)(int(GGlyphCount) - 1, glyph))];
}
void toneRgb(int tone, int which, float out[3])
{
    static const float tones[ToneCount][3][3] = {
        {{.86f, .24f, .24f}, {.59f, .12f, .16f}, {1.f, .71f, .63f}},   // red
        {{.35f, .75f, .31f}, {.20f, .47f, .20f}, {.78f, 1.f, .67f}},   // green
        {{.67f, .43f, .24f}, {.43f, .27f, .16f}, {.94f, .78f, .55f}},  // brown
        {{.94f, .75f, .24f}, {.67f, .47f, .12f}, {1.f, .94f, .67f}},   // gold
        {{.27f, .55f, .90f}, {.16f, .31f, .63f}, {.71f, .86f, 1.f}},   // blue
        {{.67f, .71f, .76f}, {.39f, .43f, .49f}, {.92f, .94f, .98f}},  // steel
        {{1.f, .47f, .16f}, {.75f, .20f, .08f}, {1.f, .86f, .35f}},    // fire
        {{.24f, .63f, .94f}, {.12f, .35f, .71f}, {.67f, .92f, 1.f}},   // water
        {{.55f, .35f, .78f}, {.31f, .20f, .51f}, {.82f, .71f, 1.f}},   // shadow
        {{.43f, .67f, .27f}, {.27f, .43f, .16f}, {.82f, .94f, .55f}},  // nature
        {{.67f, .39f, .94f}, {.39f, .20f, .67f}, {.90f, .78f, 1.f}},   // arcane
        {{.59f, .55f, .49f}, {.37f, .35f, .31f}, {.86f, .82f, .75f}},  // stone
        {{.24f, .78f, .71f}, {.12f, .51f, .47f}, {.71f, 1.f, .94f}},   // teal
        {{.78f, .16f, .20f}, {.47f, .08f, .12f}, {1.f, .55f, .55f}},   // blood
        {{.35f, .39f, .82f}, {.20f, .22f, .55f}, {.71f, .75f, 1.f}},   // indigo
    };
    const int t = (std::max)(0, (std::min)(int(ToneCount) - 1, tone)), w = (std::max)(0, (std::min)(2, which));
    for (int i = 0; i < 3; ++i) out[i] = tones[t][w][i];
}
skin::Color toneColor(int tone, int which = 0, float a = 1.f)
{
    float c[3];
    toneRgb(tone, which, c);
    return skin::rgba(c[0], c[1], c[2], a);
}
void cellRgb(char ch, int tone, float out[3])
{
    switch (ch) {
    case 'a': toneRgb(tone, 0, out); return;
    case 'b': toneRgb(tone, 1, out); return;
    case 'c': toneRgb(tone, 2, out); return;
    case 'w': out[0] = .94f; out[1] = .95f; out[2] = .98f; return;
    case 'k': out[0] = .10f; out[1] = .10f; out[2] = .14f; return;
    case 'n': out[0] = .60f; out[1] = .62f; out[2] = .67f; return;
    case 't': out[0]=.29f; out[1]=.88f; out[2]=.99f; return;
    case 'g': out[0]=.39f; out[1]=.83f; out[2]=.30f; return;
    case 'o': out[0] = .51f; out[1] = .33f; out[2] = .18f; return;
    case 'y': out[0] = .96f; out[1] = .76f; out[2] = .27f; return;
    case 'r': out[0] = .86f; out[1] = .20f; out[2] = .16f; return;
    default: out[0] = out[1] = out[2] = 1.f; return;
    }
}
// The icon texture for a glyph in a tree's colours (made once).
plasma::Texture *icon(GameController &g, int glyph, int tone, int nodeId=-1)
{
    static std::map<int, plasma::Texture *> made;
    const int key = nodeId<0 ? glyph*64+tone : 100000+nodeId;
    auto found = made.find(key);
    if (found != made.end()) return found->second;
    char cell[20][20];
    for(auto &row:cell)for(char &c:row)c='.';
    skill_art::Ink paint;
    const bool bespoke=nodeId>=0 && skill_art::paint(nodeId,paint);
    const int side=bespoke?20:16;
    if(bespoke) {
        for(int y=0;y<16;++y)for(int x=0;x<16;++x)cell[y+2][x+2]=paint.pixels[y][x];
    } else {
        const auto m=mask(glyph);
        for(int y=0;y<12;++y)for(int x=0;x<12 && m[y][x];++x)cell[y+2][x+2]=m[y][x];
    }
    unsigned char pixels[20*20*4]={};
    auto filled = [&](int x, int y) { return x >= 0 && y >= 0 && x < side && y < side && cell[y][x] != '.' && cell[y][x] != '#' && cell[y][x] != '='; };
    for (int y = 0; y < side; ++y)
        for (int x = 0; x < side; ++x) {
            const char ch = cell[y][x];
            if (ch == '.') continue;
            float rgb[3];
            cellRgb(ch, tone, rgb);
            // Alpha's rule: the lower and left faces one shade darker.
            if (ch != 'k' && ch != 'w' && (!filled(x, y + 1) || !filled(x - 1, y)))
                for (float &v : rgb) v *= .72f;
            unsigned char *p = pixels + 4 * (y * side + x);
            p[0] = (unsigned char)(rgb[0] * 255.f); p[1] = (unsigned char)(rgb[1] * 255.f); p[2] = (unsigned char)(rgb[2] * 255.f); p[3] = 255;
        }
    // A one-pixel black edge, then a one-pixel white rim around it.
    for (int y = 0; y < side; ++y)
        for (int x = 0; x < side; ++x)
            if (cell[y][x] == '.' && (filled(x + 1, y) || filled(x - 1, y) || filled(x, y + 1) || filled(x, y - 1))) cell[y][x] = '#';
    for (int y = 0; y < side; ++y)
        for (int x = 0; x < side; ++x) {
            auto edge = [&](int ex, int ey) { return ex >= 0 && ey >= 0 && ex < side && ey < side && cell[ey][ex] == '#'; };
            if (cell[y][x] == '.' && (edge(x + 1, y) || edge(x - 1, y) || edge(x, y + 1) || edge(x, y - 1))) cell[y][x] = '=';
        }
    for (int y = 0; y < side; ++y)
        for (int x = 0; x < side; ++x) {
            unsigned char *p = pixels + 4 * (y * side + x);
            if (cell[y][x] == '#') { p[0] = 16; p[1] = 16; p[2] = 22; p[3] = 255; }
            // 2.2.222: an ultimate's rim is gold (in the book, on the keys, everywhere its icon shows).
            else if (cell[y][x] == '=' && glyph >= GUltFirst) { p[0] = 255; p[1] = 214; p[2] = 90; p[3] = 255; }
            else if (cell[y][x] == '=') { p[0] = 255; p[1] = 255; p[2] = 255; p[3] = 255; }
        }
    plasma::Texture *t = g.m_engine->createTexture(
        side, side, pixels,
        plasma::TextureFormat(plasma::TEXTURE_RGBA, plasma::TEXTURE_FILTER_NEAREST, plasma::TEXTURE_FILTER_NEAREST,
                              plasma::TEXTURE_WRAP_NONE, plasma::TEXTURE_WRAP_NONE),
        L"", false);
    made[key] = t;
    return t;
}
// Ability numbers can be shared by different schools. A node id cannot.
plasma::Texture *nodeIcon(GameController &g,const Node &n,int) {
    return icon(g,n.glyph,n.tone,n.id);
}

// ---- state ----------------------------------------------------------------------------------------
struct Hit { skin::Rect r; int id = 0; };
struct View {
    bool wasOpen = false, iconsMade = false;
    int tab = TreeClass;
    Ranks pending{};
    float zoom = 1.f, panX = 0.f, panY = 0.f;
    bool dragging = false, dragMoved = false;
    float lastX = 0.f, lastY = 0.f;
    int hovered = 0, hoveredTab = -1;
    int focused = 0;
    unsigned char rankKey = 0;
    float focusMouseX = 0.f, focusMouseY = 0.f;
    book_nav::Reader reader;
    std::vector<Hit> nodes;
    skin::Rect box, canvas, tabs[TreeCount], learn, undo, resetTree, resetAll, choose, close, ok, keyRects[SlotCount], kits[2];
    int confirmedCost = -1;
    int confirm = 0; // 1 unlearn the tree, 2 unlearn every tree, 3 change specialization
    unsigned long long confirmAt = 0;
    std::wstring note;
    unsigned long long noteAt = 0;
    bool announced = false;   // the returned-points note was told in the chat this session
    int lastAvailable = -1;   // points to spend last frame (a rise is told in the chat)
    const Creature *lastPlayer = nullptr;
    // 2.2.19 the loadout: a key's picker (the learned abilities to choose from) and dragging an ability
    // from the tree onto a key.
    int picking = -1;                 // the key whose picker is open
    skin::Rect picker, pickAuto, pickClear;
    std::vector<Hit> picks;           // node ids in the picker
    int dragNode = 0, dragSlot = -1;
    bool dragLive = false;
    float pressX = 0.f, pressY = 0.f;
    unsigned castSeen = 0;            // the last of Book::casts drawn
};
View &view() { static View v; return v; }
bool inside(GameController &g, const skin::Rect &r)
{
    if (!r.ok()) return false;
    const auto p = g.m_engine->getPointer();
    return p[0] >= r.x && p[0] < r.r() && p[1] >= r.y && p[1] < r.b();
}
void say(const std::wstring &line) { view().note = line; view().noteAt = GetTickCount64(); }
Book *bookFor(GameController &g) { return g.m_player ? bookOf(*g.m_player) : nullptr; }
bool changed(const Book &b) { return view().pending != b.ranks; }
int treeOf(int tab) { return tab; }
// A tab the class has (the third and fourth specializations are the mage's).
bool tabShown(const Creature &me, int tab) { return treeFor(tab, me.m_entityData.classType); }
int nextTab(const Creature &me, int tab, int step)
{
    for (int i = 0; i < TreeCount; ++i) {
        tab = (tab + step + TreeCount) % TreeCount;
        if (tabShown(me, tab)) return tab;
    }
    return TreeClass;
}

template<class Change>
bool saveLesson(GameController &g, Change change)
{
    if (recordLesson(*g.m_player, change, [&] {
        return g.persistCharacter(g.m_selectedCharacter,g.m_player,false);
    })) return true;
    say(L"The lesson could not be saved. Try again.");
    return false;
}
bool commit(GameController &g, bool quiet)
{
    Book *b = bookFor(g);
    if (!b) return false;
    if (!view().reader.matches(*g.m_player,g.m_selectedCharacter) || !changed(*b)) return true;
    if (!saveLesson(g,[&] { learn(*g.m_player,view().pending); })) return false;
    if (!quiet) {
        g.playSound(SoundUpgrade2, g.m_player->m_entityData.position, .9f, 1.f);
        say(L"Learned.");
    }
    return true;
}
bool assignAbility(GameController &g,int slot,int id)
{
    auto &me = *g.m_player;
    if (!view().reader.matches(me,g.m_selectedCharacter)) return false;
    if(id && id!=0xffff && (!node(id) || !bookOf(me)->ranks[id])) {
        say(L"Click Learn before assigning this ability."); return false;
    }
    return saveLesson(g,[&] { place(me,slot,id); });
}
// The book's spec tree of a tab (TreeSpecA 0 .. TreeSpecD 3; -1 for the others).
int specOfTab(int tab) { return specOfTree(tab); }

// ---- drawing helpers ------------------------------------------------------------------------------
void segment(float x0, float y0, float x1, float y1, float t, const skin::Color &c)
{
    const float x = (std::min)(x0, x1), y = (std::min)(y0, y1);
    const float w = (std::max)(t, std::fabs(x1 - x0) + (x0 == x1 ? 0.f : t)), h = (std::max)(t, std::fabs(y1 - y0) + (y0 == y1 ? 0.f : t));
    skin::fill(x - (x0 == x1 ? t * .5f : 0.f), y - (y0 == y1 ? t * .5f : 0.f), w, h, c);
}
void elbow(float px, float py, float cx, float cy, float t, const skin::Color &c)
{
    if (std::fabs(px - cx) < 1.f) { segment(px, py, cx, cy, t, c); return; }
    const float mid = std::floor((py + cy) * .5f);
    segment(px, py, px, mid, t, c);
    segment(px, mid, cx, mid, t, c);
    segment(cx, mid, cx, cy, t, c);
}
const char *abilityBinding(int slot) {
    static const char *const actions[]={"ability1","ability2","ability3","ability4"};
    return actions[slot];
}
std::wstring keyName(int slot) { return controls::hotbarLabel(abilityBinding(slot)); }
int barIconKey(const Creature &me, int ability)
{
    return schools::iconKey(me.m_entityData.classType, me.m_entityData.specialization, ability);
}
const Node *nodeForAbility(const Creature &me,int ability);
plasma::Texture *abilityTexture(GameController &g, int ability)
{
    if(const auto *n=nodeForAbility(*g.m_player,ability))
        return nodeIcon(g,*n,g.m_player->m_entityData.specialization);
    auto it = g.m_abilityIcons.find(barIconKey(*g.m_player, ability));
    return it != g.m_abilityIcons.end() ? it->second : nullptr;
}
const Node *nodeForAbility(const Creature &me, int ability)
{
    int count = 0;
    const Node *all = catalog(count);
    for (int i = 0; i < count; ++i)
        if (all[i].kind == KindActive && all[i].ability == ability && belongs(all[i], me.m_entityData.classType, me.m_entityData.specialization))
            return &all[i];
    return nullptr;
}

void tooltip(GameController &g, const Node &n, const Ranks &pending, const Book &b, const skin::Rect *anchor=nullptr)
{
    Creature &me = *g.m_player;
    const float k = skin::K();
    const int rank = pending[n.id], committed = b.ranks[n.id];
    const Lock why = blocked(me, pending, n);
    std::vector<std::pair<std::wstring, skin::Color>> lines;
    const float width = 300.f * k, size = 9.f;
    auto add = [&](const std::wstring &text, const skin::Color &c) {
        for (const auto &l : dialog_menu::wrapText(text, size, width - 24.f * k, 6)) lines.push_back({l, c});
    };
    const int shown = (std::max)(1, rank), next = rank + 1;
    const int i = techniqueIndex(n.ability);
    const int jumps = i == TkArcaneMissiles ? int(std::lround(technique(i).width + techMod(me, i, AbExtra))) : 0;
    const int slow = i == TkPetrify ? petrify::tail(int(techMod(me, i, AbSlow)) / petrify::Extra) : 0;
    add(describe(n, shown, next, jumps, slow), skin::pal::ink);
    const auto stats = skin::rgba(.70f, .86f, 1.f);
    if (n.e1 == FxCrawl && next > 1)
        add(L"Sneak +" + rankValue(amount(FxSneak, 25.f * training(shown)), amount(FxSneak, 25.f * training(next))), stats);
    if (n.e1 == FxAbUnlock) {
        // Query real costs, including the equipped character's upgrades. Replace
        // just this rank's contribution without learning it or mutating the book.
        const float bonusPoints = abilityFx(me, n.ability, AbPoints) - n.v2 * strength(n, committed);
        auto points = [&](int r) {
            return n.e2 == FxAbPoints ? (std::max)(1, int(std::lround(bonusPoints + n.v2 * strength(n, r)))) : 1;
        };
        const int currentPoints = points(shown), nextPoints = points(next);
        const int cd = me.cooldown(n.ability, currentPoints);
        std::wstring cost;
        if (cd > 0) {
            const float less = skill_tree::fx(me, FxCooldown) +
                (i >= 0 ? techMod(me, i, AbCooldown) : abilityFx(me, n.ability, AbCooldown));
            auto reduction = [&](int r) {
                const float change = trainsRecovery(n) ? training(r) - training(committed) : 0.f;
                return 1.f - std::clamp(less + change, 0.f, ultimateNode(n) ? .25f : .6f);
            };
            auto seconds = [&](int r, int pts) {
                const int ms = pts == currentPoints ? cd : me.cooldown(n.ability, pts);
                return number(float(ms) * reduction(r) / reduction(committed) * .001f, 1) + L" s";
            };
            cost = L"Cooldown " + rankValue(seconds(shown, currentPoints), seconds(next, nextPoints));
        }
        const float mana = me.manaCost(n.ability, currentPoints);
        if (mana > .001f) {
            const float later = currentPoints == nextPoints ? mana : me.manaCost(n.ability, nextPoints);
            if (!cost.empty()) cost += L"    ";
            cost += L"Mana " + rankValue(amount(FxAbMana, mana), amount(FxAbMana, later));
        }
        if (!cost.empty()) add(cost, stats);
        const float a = strength(n, shown) - 1.f, bNext = strength(n, next) - 1.f;
        if (n.e2 == FxAbPoints) {
            add(L"Skill " + rankValue(std::to_wstring(currentPoints), std::to_wstring(nextPoints)), stats);
        } else if (n.ability == element_arts::GraniteSkin) {
            auto shield = [](float v) { return amount(FxAbWard, .30f * (1.f + .2f * v)); };
            add(L"Shield " + rankValue(shield(a), shield(bNext)) + L" of max health", stats);
        } else if (n.ability == element_arts::Overcharge) {
            auto duration = [](float v) { return number(6.f * (1.f + .15f * v), 1) + L" s"; };
            add(L"Duration " + rankValue(duration(a), duration(bNext)), stats);
        } else if (n.ability >= element_arts::First && n.ability <= element_arts::Last) {
            if (next > 1) add(L"Damage +" + rankValue(amount(FxAbDamage, .2f * a), amount(FxAbDamage, .2f * bNext)), stats);
        } else if (n.e2 == FxAbDamage && next > 1) {
            add(L"Power +" + rankValue(amount(n.e2, n.v2 * a), amount(n.e2, n.v2 * bNext)), stats);
        }
        if (ultimateNode(n))
            add(L"Stuns interrupt the cast and refund half the mana. Bosses resist stuns and take 30% less damage.", skin::pal::muted);
        if (committed > 0 || rank > 0) {
            int keysNow[SlotCount];
            keys(me, keysNow);
            int on = -1;
            for (int s = 0; s < SlotCount; ++s) if (keysNow[s] == n.ability) on = s;
            add(on >= 0 ? L"Bound to " + keyName(on) + L"    Drag to move" :
                          L"Drag to a slot or press its key", skin::rgba(1.f, .88f, .58f));
        }
    }
    if (why != Open) {
        std::wstring need = blockText(why);
        if (why == NeedsLevel) need = L"Requires level " + std::to_wstring(tierLevel(n.row));
        if (why == NeedsTier) {
            const int count = tierNeed(n.tree, n.row);
            need = L"Requires " + std::to_wstring(count) + (count == 1 ? L" point" : L" points") + L" in earlier tiers";
        }
        if (why == NeedsParent) if (const Node *p = node(n.need))
            need = L"Requires " + std::wstring(p->name) + L" rank " + std::to_wstring(needed(n));
        add(need, skin::pal::bad);
    } else {
        const auto action = anchor ? gamepad::hint(L"Enter", L"Y") : gamepad::hint(L"Click", L"A");
        add(std::wstring(action) + (rank ? L" to upgrade" : L" to learn"), skin::pal::good);
    }
    if (rank > committed)
        add(anchor ? gamepad::hint(L"Backspace to undo", L"LB + B to undo") :
                     gamepad::hint(L"Right-click to undo", L"X to undo"), skin::pal::muted);
    const float pad = 12.f * k, head = 40.f * k, lineH = 13.f * k;
    const float H = head + float(lines.size()) * lineH + pad;
    const auto p = g.m_engine->getPointer();
    float x = anchor ? anchor->r()+8.f*k : p[0]+22.f*k;
    float y = anchor ? anchor->y : p[1]+8.f*k;
    if (x + width > float(g.m_windowWidth) - 8.f) x = (anchor?anchor->x:p[0])-width-16.f*k;
    x=(std::max)(4.f,x);
    if (y + H > float(g.m_windowHeight) - 8.f) y = float(g.m_windowHeight) - 8.f - H;
    const skin::Rect q{std::floor(x), std::floor((std::max)(4.f,y)), width, H};
    skin::card(q, 0, 1);
    if (!ui_style::vanilla()) skin::fill(q.x + 6.f * k, q.y + 6.f * k, float(skin::kr(3)), head - 12.f * k, toneColor(n.tone));
    skin::flush(true, true);
    skin::text(n.name, q.x + pad + 4.f * k, q.y + 19.f * k, skin::fitSize(n.name,12.f,width-2*pad-4*k), skin::pal::ink, 0, true, 2.f);
    std::wstring sub = kindName(ultimateNode(n) ? KindUltimateLabel : n.kind);
    sub += rank ? L"   RANK " + std::to_wstring(rank) + L" > " + std::to_wstring(next) : L"   UNLEARNED";
    sub += L"   " + std::to_wstring(price(n)) + (price(n) == 1 ? L" POINT" : L" POINTS");
    skin::text(sub, q.x + pad + 4.f * k, q.y + 32.f * k, skin::fitSize(sub,8.f,width-2*pad-4*k), toneColor(n.tone, 2), 0, true, 2.f);
    float ly = q.y + head + 9.f * k;
    for (const auto &l : lines) {
        skin::text(l.first, q.x + pad, ly, size, l.second, 0, true, 2.f);
        ly += lineH;
    }
}

// ---- 2.2.19: practice (the general trees' points come from doing) -----------------------------------
int available_in(const Creature &me, const Book &b, int tree) { return available(me, b.ranks, tree); }
// Each frame: the way travelled (on foot, climbing, swimming, gliding, riding, sailing) is Movement
// practice, and underground also Exploration; resting is Survival practice, a meal or a drink once each.
void practise(GameController &g, Creature &me, Book &b, int ms)
{
    auto &e = me.m_entityData;
    const plasma::Vector<3, Fixed> now = e.position;
    if (b.placed) {
        plasma::Vector<3, float> moved(now - plasma::Vector<3, Fixed>(Fixed(b.lastX), Fixed(b.lastY), Fixed(b.lastZ)));
        const float flat = std::sqrt(moved[0] * moved[0] + moved[1] * moved[1]);
        const float whole = moved.length();
        // A jump of many blocks in one frame is a teleport or a ride through a door: not travelled.
        if (whole < 30.f && whole > .001f) {
            const auto &t = e.binaryToggles;
            const bool water = (e.flags & (1 << CreatureFlagInWater)) != 0, ground = (e.flags & (1 << CreatureFlagOnGround)) != 0;
            // 2.2.20: per block, SkillTreeFx.h pace (walking, riding and sailing are passive: a fraction of
            // climbing, swimming or gliding), never more than pace::MovePerSecond.
            float xp = 0.f;
            if (e.currentAbility == AbilityRidePet) xp = flat * pace::Ride;
            else if (e.currentAbility == AbilitySailBoat) xp = flat * pace::Sail;
            else if (t.gliding) xp = flat * pace::Glide;
            else if (t.climbing) xp = whole * pace::Climb;
            else if (water) xp = whole * pace::Swim;
            else if (ground) xp = flat * (e.currentAbility == AbilitySneak ? pace::Sneak : pace::Foot);
            practice(me, PracticeMovement, (std::min)(xp, pace::MovePerSecond * float((std::max)(0, ms)) * .001f));
            if (ground && !water && !town_depths::canChartSurface(g.m_world, e.position)) practice(me, PracticeExplore, flat * pace::Underground);
        }
    }
    b.lastX = now[0].raw;
    b.lastY = now[1].raw;
    b.lastZ = now[2].raw;
    b.placed = true;
    const int ability = e.currentAbility;
    if ((ability == AbilitySit || ability == AbilitySleep) && b.combatMs > 6000) practice(me, PracticeSurvival, pace::RestPerSecond * float(ms) * .001f);
    if ((ability == AbilityEat || ability == AbilityDrink) && b.lastAbility != ability) practice(me, PracticeSurvival, pace::Meal);
    b.lastAbility = ability;
}

// ---- 2.2.19: the abilities' looks (client only; Nova's particles, NovaFx.inl) ------------------------
namespace nfx = ::cube::fx;
typedef plasma::Vector<3, float> P3;
typedef plasma::Vector<4, float> C4;
float rnd(float a, float b) { return nfx::g_rng.range(a, b); }
// The top of the ground under a point (up to six blocks down; the point itself when nothing is found).
float groundUnder(GameController &g, const nfx::CastFx &space, const P3 &p)
{
    for (int dz = 0; dz < 7; ++dz) {
        const int z = int(std::floor(p[2])) - dz;
        if (g.m_world.getBlock(space.xCell(p[0]), space.yCell(p[1]), z, nullptr).isSolid()) return float(z + 1);
    }
    return p[2] - .9f;
}
C4 stoneTone(GameController &g, const nfx::CastFx &space, const P3 &p)
{
    const Block under = g.m_world.getBlock(space.xCell(p[0]), space.yCell(p[1]), int(std::floor(groundUnder(g, space, p) - .5f)), nullptr);
    if (!under.isSolid()) return C4(.55f, .50f, .44f, 1.f);
    return C4((std::min)(1.f, under.color[0] / 255.f * .8f + .12f), (std::min)(1.f, under.color[1] / 255.f * .8f + .10f),
              (std::min)(1.f, under.color[2] / 255.f * .8f + .08f), 1.f);
}
#include "TalentMotions.inl"
void spawnLook(GameController &g, const Cast &k, bool remote=false)
{
    if (k.technique < 0 || k.technique >= TechniqueTotal) return;
    const Technique &t = technique(k.technique);
    nfx::CastFx space(g.m_cameraPosition);
    const auto rawAt = [&](long long x, long long y, long long z) {
        return space.at(plasma::Vector<3, Fixed>(Fixed(x), Fixed(y), Fixed(z)));
    };
    const P3 o = rawAt(k.ox, k.oy, k.oz), c = rawAt(k.tx, k.ty, k.tz);
    P3 aim(k.ax, k.ay, 0.f);
    if (aim.squaredLength() < .01f) aim = P3(0.f, 1.f, 0.f);
    aim.normalize();
    const P3 side(-aim[1], aim[0], 0.f);
    const P3 camera = space.at(g.m_cameraPosition);
    if ((c - camera).squaredLength() > 90.f * 90.f && (o - camera).squaredLength() > 90.f * 90.f) return;
    // At least a readable share even on the Original particle setting: an ability must show what it does.
    const float q = remote ? .5f : (std::max)(.5f, nfx::scale(g));
    auto n = [&](float count) { return (std::max)(1, int(count * q)); };
    const C4 hot(t.r, t.g, t.b, 4.f), lit(t.r, t.g, t.b, 1.f);
    const C4 core((std::min)(1.f, t.r * .4f + .6f), (std::min)(1.f, t.g * .4f + .6f), (std::min)(1.f, t.b * .4f + .6f), 4.f);
    const float radius = (std::max)(1.f, k.width), reach = (std::max)(1.f, k.reach);
    const float floorC = groundUnder(g, space, c), floorO = groundUnder(g, space, o);
    const P3 base(c[0], c[1], floorC + .1f);
    auto ringAt = [&](const P3 &at, float r, int type, const C4 &col, float size, int life, float outward, float up) {
        const int count = n(6.f + r * 5.f);
        for (int i = 0; i < count; ++i) {
            const float a = rnd(0.f, 6.2831853f);
            const P3 out(std::cos(a), std::sin(a), 0.f);
            space.add(g, type, at + out * (r * rnd(.85f, 1.05f)), out * outward + P3(0.f, 0.f, up), col, size * rnd(.8f, 1.2f), int(float(life) * rnd(.8f, 1.2f)));
        }
    };
    auto shock = [&](const P3 &at, float r, const C4 &col) {
        space.add(g, nfx::Shock, P3(at[0], at[1], at[2] + .05f), P3(0.f, 0.f, 0.f), col, r, 520);
        nfx::holdStill(g, 0.f, false);
    };
    auto rocks = [&](const P3 &at, float r, int count, float lift) {
        const C4 stone = stoneTone(g, space, at);
        for (int i = 0; i < n(float(count)); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, r);
            space.add(g, nfx::Spark, at + P3(std::cos(a) * d, std::sin(a) * d, .2f),
                     P3(std::cos(a) * rnd(1.f, 4.f), std::sin(a) * rnd(1.f, 4.f), rnd(lift * .6f, lift)), stone, rnd(.16f, .34f),
                     int(rnd(700.f, 1300.f)), true);
        }
        for (int i = 0; i < n(float(count) * .7f); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, r);
            space.add(g, nfx::Dust, at + P3(std::cos(a) * d, std::sin(a) * d, .3f), P3(std::cos(a), std::sin(a), rnd(.3f, 1.f)),
                     stone, rnd(.35f, .6f), int(rnd(700.f, 1200.f)));
        }
    };
    auto embers = [&](const P3 &at, float r, int count, float up, float outward) {
        for (int i = 0; i < n(float(count)); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, r);
            const P3 out(std::cos(a), std::sin(a), 0.f);
            space.add(g, nfx::Ember, at + out * d + P3(0.f, 0.f, rnd(0.f, .6f)), out * rnd(0.f, outward) + P3(0.f, 0.f, rnd(up * .4f, up)),
                     rnd(0.f, 1.f) < .35f ? core : hot, rnd(.08f, .18f), int(rnd(400.f, 900.f)));
        }
    };
    auto smoke = [&](const P3 &at, float r, int count, const C4 &col) {
        for (int i = 0; i < n(float(count)); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, r);
            space.add(g, nfx::Smoke, at + P3(std::cos(a) * d, std::sin(a) * d, rnd(0.f, 1.2f)), P3(rnd(-.3f, .3f), rnd(-.3f, .3f), rnd(.2f, .7f)),
                     col, rnd(.35f, .7f), int(rnd(900.f, 1700.f)));
        }
    };
    auto splash = [&](const P3 &at, float r, int count) {
        for (int i = 0; i < n(float(count)); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, r);
            const P3 out(std::cos(a), std::sin(a), 0.f);
            space.add(g, nfx::Splash, at + out * d + P3(0.f, 0.f, .3f), out * rnd(1.f, 4.f) + P3(0.f, 0.f, rnd(3.f, 7.f)),
                     C4(.80f, .92f, 1.f, 1.f), rnd(.07f, .13f), int(rnd(600.f, 1000.f)), true);
        }
        for (int i = 0; i < n(3.f + r); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, r);
            space.add(g, nfx::Ring, at + P3(std::cos(a) * d, std::sin(a) * d, .05f), P3(0.f, 0.f, 0.f), C4(.85f, .95f, 1.f, 1.f), 1.f, int(rnd(500.f, 900.f)));
            nfx::holdStill(g, 0.f, false);
        }
    };
    auto arcs = [&](const P3 &a, const P3 &b2, int count) {
        const P3 gap = b2 - a;
        for (int i = 0; i < n(float(count)); ++i) {
            const float s = rnd(0.f, 1.f);
            space.add(g, nfx::Arc, a + gap * s + P3(rnd(-.35f, .35f), rnd(-.35f, .35f), rnd(-.35f, .35f)), P3(0.f, 0.f, 0.f),
                     rnd(0.f, 1.f) < .5f ? core : hot, rnd(.25f, .5f), int(rnd(90.f, 220.f)));
        }
    };
    auto motes = [&](const P3 &at, float r, int count, float up, int type) {
        for (int i = 0; i < n(float(count)); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, r);
            space.add(g, type, at + P3(std::cos(a) * d, std::sin(a) * d, rnd(-.6f, 1.2f)), P3(rnd(-.3f, .3f), rnd(-.3f, .3f), rnd(up * .4f, up)),
                     rnd(0.f, 1.f) < .3f ? core : hot, rnd(.08f, .16f), int(rnd(600.f, 1200.f)));
        }
    };
    const P3 chest(o[0], o[1], o[2] + .4f);
    if (!(t.flags & TkUltimate) && talentMotion(g,space,k,o,c,aim,side,base,chest,floorO,radius,reach,hot,core,q)) return;
    // 2.2.222: an ultimate's own flourish, on top of its look below (the player: "Make it super awesome and special"). Nova's
    // cube particles only, coloured by the ability, no self-lit Flash (no white flashes); the lights are flashLight's
    // capped pulses. The camera eases back a block and a half on the wind-up (the zoom drifts home by itself:
    // GameController's blend of m_targetCameraDistance) and Alpha's screen shake rumbles briefly at the strikes.
    if (t.flags & TkUltimate) {
        const bool nearby = (c - camera).squaredLength() < 60.f * 60.f || (o - camera).squaredLength() < 60.f * 60.f;
        auto rumble = [&](float amount) {
            if (!remote && nearby && (!g.m_player || !g.m_world.ceilingBetween(g.m_player->sightPosition(), space.world(c))))
                g.m_screenShake = (std::max)(g.m_screenShake, amount);
        };
        const bool hop = k.pulse && k.reach <= 0.f && k.width <= 0.f; // one leap of a chain (from the last foe to the next)
        const C4 gold(1.f, .84f, .40f, 4.f), steel(.86f, .88f, .95f, 4.f);
        const P3 up(0.f, 0.f, 1.f);
        if (!k.pulse) {
            // Every wind-up: light gathering round the caster, and the camera drawing back while it lasts.
            for (int i = 0; i < n(22.f); ++i) {
                const float a = rnd(0.f, 6.2831853f), d = rnd(1.4f, 2.6f);
                const P3 from = P3(o[0], o[1], floorO + .2f) + P3(std::cos(a) * d, std::sin(a) * d, rnd(0.f, .4f));
                space.add(g, nfx::Mote, from, (chest - from) * rnd(.6f, 1.f) + up * rnd(1.f, 2.5f), rnd(0.f, 1.f) < .3f ? core : hot, rnd(.10f, .18f),
                         int(rnd(600.f, 1000.f)));
            }
            ringAt(P3(o[0], o[1], floorO + .15f), 1.8f, nfx::Mote, hot, .12f, 700, -1.2f, .6f);
            if (!remote && t.delayMs > 0 && g.m_cameraDistance > 1.5f && g.m_targetCameraDistance < g.m_cameraDistance + 1.f)
                g.m_targetCameraDistance += 1.5f;
            // Where a spot-ahead ultimate will land: a faint ring of its colour on the ground (the player's own sign).
            if (t.shape == ShPoint && t.delayMs > 0)
                for (int i = 0; i < 24; ++i) {
                    const float a = float(i) * 6.2831853f / 24.f;
                    P3 at = c + P3(std::cos(a), std::sin(a), 0.f) * radius;
                    at[2] = groundUnder(g, space, at) + .12f;
                    space.add(g, nfx::Mote, at, P3(0.f, 0.f, .25f), hot, .13f, t.delayMs + 200);
                    nfx::holdStill(g, 0.f, false);
                }
        } else if (!hop && t.pulses <= 6) {
            // A long storm of beats (the crown, the dome) only trembles; a single great blow shakes.
            rumble((t.flags & TkHop) && t.shape == ShRing ? .6f : t.pulses > 2 ? .22f : (std::min)(.9f, .35f + radius * .06f));
            space.flashLight(g, c + P3(0.f, 0.f, 1.5f), P3(t.r, t.g, t.b) * .7f, (std::min)(10.f, radius * 1.8f), 420);
        }
        switch (k.technique) {
        case TkUltEarthsplitter: case TkUltAftershock: {
            if (!k.pulse) { motes(chest + up * 1.6f, .5f, 18, 4.f, nfx::Spark); smoke(P3(o[0], o[1], floorO + .2f), 2.2f, 10, C4(.55f, .50f, .44f, 1.f)); break; }
            const bool first = k.technique == TkUltEarthsplitter;
            for (float s2 = 1.f; s2 < reach; s2 += first ? 1.1f : 2.2f) {
                P3 at = o + aim * s2 + side * rnd(-.5f, .5f);
                at[2] = groundUnder(g, space, at) + .05f;
                space.add(g, nfx::Crack, at, P3(0.f, 0.f, 0.f), stoneTone(g, space, at), rnd(.8f, 1.3f), first ? 6000 : 2500);
                nfx::holdStill(g, rnd(0.f, 180.f), false);
                if (first) nfx::later(g, int(s2 * 18.f));
                for (int j = 0; j < (first ? 2 : 1); ++j) {
                    space.add(g, nfx::Shard, at + up * .3f, side * rnd(-3.f, 3.f) + up * rnd(4.f, first ? 10.f : 5.f), stoneTone(g, space, at), rnd(.22f, .4f),
                             int(rnd(700.f, 1100.f)), true);
                    if (first) nfx::later(g, int(s2 * 18.f));
                }
            }
            if (first) shock(P3(o[0], o[1], floorO + .1f), 3.5f, C4(t.r, t.g, t.b, 1.f));
            break;
        }
        case TkUltRampage: case TkUltRampageFinale:
            if (!k.pulse) { embers(P3(o[0], o[1], floorO + .3f), 1.4f, 24, 5.f, 2.f); break; }
            for (int i = 0; i < n(12.f); ++i) {
                const float a = rnd(0.f, 6.2831853f);
                P3 at = c + P3(std::cos(a), std::sin(a), 0.f) * rnd(.5f, radius);
                at[2] = floorC + .05f;
                space.add(g, nfx::Crack, at, P3(0.f, 0.f, 0.f), stoneTone(g, space, at), rnd(.7f, 1.2f), 4000);
                nfx::holdStill(g, rnd(0.f, 180.f), false);
            }
            embers(c, radius * .5f, k.technique == TkUltRampageFinale ? 40 : 18, 5.f, 6.f);
            break;
        case TkUltBulwark: case TkUltBulwarkBreak: {
            if (!k.pulse && k.technique == TkUltBulwark) {
                // The dome: rings of light at rising heights, held where they are for the dome's whole time.
                const float r = 7.f;
                const int life = t.delayMs + t.pulses * t.pulseMs + 200;
                for (int ring = 0; ring < 6; ++ring) {
                    const float el = float(ring) / 6.f * 1.45f, rr = r * std::cos(el), zz = r * std::sin(el) * .75f;
                    const int count = (std::max)(4, int(rr * 3.2f * q));
                    for (int i = 0; i < count; ++i) {
                        const float a = (float(i) + (ring % 2 ? .5f : 0.f)) * 6.2831853f / float(count);
                        space.add(g, nfx::Mote, P3(c[0], c[1], floorC + .2f) + P3(std::cos(a) * rr, std::sin(a) * rr, zz), P3(0.f, 0.f, 0.f),
                                 ring % 2 ? hot : gold, .16f, life);
                        nfx::holdStill(g, 0.f, false);
                    }
                }
                space.add(g, nfx::Mote, P3(c[0], c[1], floorC + .2f + r * .75f), P3(0.f, 0.f, 0.f), gold, .3f, life);
                nfx::holdStill(g, 0.f, false);
                break;
            }
            if (!k.pulse) break;
            ringAt(P3(c[0], c[1], floorC + .3f), radius, nfx::Mote, hot, .16f, 600, 2.f, 1.5f);
            if (k.technique == TkUltBulwarkBreak) {
                ringAt(P3(c[0], c[1], floorC + 1.5f), radius, nfx::Spark, gold, .1f, 700, 9.f, 3.f);
                rocks(base, radius * .8f, 14, 5.f);
            }
            break;
        }
        case TkUltWildHunt:
            if (!k.pulse) { motes(chest + up, 1.6f, 26, 6.f, nfx::Mote); break; }
            if (hop) {
                // A falcon's stoop: a swept streak from the last foe to the next, arcing over.
                const P3 gap = c - o;
                for (int i = 0; i < n(gap.length() * 2.5f + 6.f); ++i) {
                    const float s2 = rnd(0.f, 1.f);
                    const P3 at = o + gap * s2 + up * (1.f + 2.4f * s2 * (1.f - s2) * 4.f);
                    space.add(g, nfx::Mote, at, gap * .4f + up * rnd(-.5f, .5f), rnd(0.f, 1.f) < .5f ? gold : hot, rnd(.09f, .16f), int(rnd(300.f, 520.f)));
                }
                ringAt(c + up * .6f, .5f, nfx::Spark, gold, .08f, 380, 5.f, 2.f);
            }
            break;
        case TkUltComet: case TkUltCometShards:
            if (!k.pulse) {
                // The arrow going up: a thread of light from the bow to the sky.
                for (int i = 0; i < n(30.f); ++i)
                    space.add(g, nfx::Ember, chest + up * rnd(.5f, 2.f), up * rnd(26.f, 34.f) + P3(rnd(-.3f, .3f), rnd(-.3f, .3f), 0.f), rnd(0.f, 1.f) < .5f ? core : hot,
                             rnd(.08f, .14f), int(rnd(500.f, 800.f)));
                // A brighter, larger comet head than a meteor's.
                const float wait = (std::max)(.3f, float(t.delayMs) * .001f);
                const P3 from = c + P3(-aim[0] * 3.f, -aim[1] * 3.f, 26.f);
                const P3 v2 = (c - from) * (1.f / wait);
                for (int i = 0; i < n(18.f); ++i) {
                    space.add(g, nfx::Mote, from + P3(rnd(-.4f, .4f), rnd(-.4f, .4f), rnd(-.4f, .4f)), v2, core, rnd(.35f, .55f), int(wait * 1000.f));
                }
                break;
            }
            if (k.technique == TkUltComet) {
                for (int i = 0; i < n(16.f); ++i) {
                    const float a = rnd(0.f, 6.2831853f);
                    space.add(g, nfx::Shard, base + up * .3f, P3(std::cos(a), std::sin(a), 0.f) * rnd(3.f, 7.f) + up * rnd(5.f, 10.f), hot, rnd(.18f, .3f),
                             int(rnd(900.f, 1400.f)), true);
                }
                ringAt(base, radius, nfx::Ripple, hot, 1.f, 900, 0.f, 0.f);
            } else
                for (int i = 0; i < n(8.f); ++i) {
                    const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, radius);
                    space.add(g, nfx::Ember, base + P3(std::cos(a) * d, std::sin(a) * d, rnd(4.f, 7.f)), P3(aim[0] * 3.f, aim[1] * 3.f, -22.f), hot, rnd(.07f, .11f), 320);
                }
            break;
        case TkUltPhantom: {
            // Afterimages: faint figures of light left standing along each dash.
            const float length = (std::min)(reach, 11.f);
            for (int a = 0; a < 3; ++a) {
                const P3 at = P3(o[0], o[1], floorO) + aim * (length * (float(a) + .5f) / 3.f);
                for (int i = 0; i < n(9.f); ++i)
                    space.add(g, nfx::Mote, at + side * rnd(-.3f, .3f) + up * rnd(.1f, 1.8f), aim * .4f, hot, rnd(.10f, .16f), int(rnd(500.f, 800.f)));
            }
            for (int i = 0; i < n(length * 3.f); ++i)
                space.add(g, nfx::Spark, chest + aim * rnd(0.f, length) + side * rnd(-1.2f, 1.2f), side * rnd(-4.f, 4.f) + up * 2.f, steel, rnd(.05f, .08f),
                         int(rnd(250.f, 420.f)));
            break;
        }
        case TkUltSingularity: case TkUltCollapse:
            if (!k.pulse) break;
            if (k.technique == TkUltSingularity) {
                // Matter drawn in from all round, and the dark heart of the rift.
                for (int i = 0; i < n(26.f); ++i) {
                    const float a = rnd(0.f, 6.2831853f), d = rnd(radius * .7f, radius * 1.4f);
                    const P3 from = base + P3(std::cos(a) * d, std::sin(a) * d, rnd(.3f, 2.f));
                    space.add(g, nfx::Mote, from, (base + up * 1.2f - from) * 1.6f, hot, rnd(.10f, .16f), 600);
                }
                space.add(g, nfx::Mote, base + up * 1.2f, P3(0.f, 0.f, 0.f), C4(.10f, .04f, .18f, 1.f), .9f, 420);
                nfx::holdStill(g, 0.f, false);
            } else {
                ringAt(base + up * 1.f, radius * .3f, nfx::Mote, hot, .2f, 900, 12.f, 2.f);
                ringAt(base + up * .2f, radius * .3f, nfx::Spark, core, .1f, 700, 16.f, 4.f);
                shock(base, radius * 1.4f, hot);
            }
            break;
        case TkUltMeteorFall: case TkUltFirestorm:
            if (!k.pulse) {
                // Two smaller stones falling with the great one, and smoke trailing behind them.
                const float wait = (std::max)(.3f, float(t.delayMs) * .001f);
                for (int m = 0; m < 2; ++m) {
                    const P3 land = c + side * (m ? 4.f : -4.f) + aim * rnd(-2.f, 2.f);
                    const P3 from = land + P3(-aim[0] * 7.f, -aim[1] * 7.f, 20.f);
                    const P3 v2 = (land - from) * (1.f / (wait * .9f));
                    for (int i = 0; i < n(10.f); ++i)
                        space.add(g, nfx::Ember, from + P3(rnd(-.4f, .4f), rnd(-.4f, .4f), rnd(-.4f, .4f)), v2, hot, rnd(.18f, .3f), int(wait * 900.f));
                }
                const P3 from = c + P3(-aim[0] * 6.f, -aim[1] * 6.f, 16.f);
                for (int i = 0; i < n(14.f); ++i)
                    space.add(g, nfx::Ember, from + P3(rnd(-1.f, 1.f), rnd(-1.f, 1.f), rnd(-1.f, 1.f)), (c - from) * (1.f / wait), core, rnd(.5f, .8f), int(wait * 1000.f));
                break;
            }
            if (k.technique == TkUltMeteorFall) {
                for (int i = 0; i < n(18.f); ++i) {
                    const float a = rnd(0.f, 6.2831853f);
                    P3 at = c + P3(std::cos(a), std::sin(a), 0.f) * rnd(.5f, radius * .9f);
                    at[2] = floorC + .05f;
                    space.add(g, nfx::Crack, at, P3(0.f, 0.f, 0.f), C4(.12f, .08f, .06f, 1.f), rnd(.8f, 1.4f), 7000);
                    nfx::holdStill(g, rnd(0.f, 180.f), false);
                }
                rocks(base, radius, 20, 10.f);
                embers(c, radius, 40, 8.f, 9.f);
            } else
                for (int i = 0; i < n(10.f); ++i) {
                    const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, radius);
                    space.add(g, nfx::Haze, base + P3(std::cos(a) * d, std::sin(a) * d, .3f), P3(0.f, 0.f, rnd(.8f, 1.6f)), C4(1.f, .6f, .3f, 1.f), rnd(.4f, .7f), 900);
                }
            break;
        case TkUltTide: case TkUltEbb:
            if (!k.pulse) { splash(P3(o[0], o[1], floorO + .1f), 2.5f, 26); break; }
            if (k.technique == TkUltTide) {
                // The wall of water: a band across the aim rolling out its whole length.
                const float speed = 26.f;
                for (int i = 0; i < n(70.f); ++i) {
                    P3 at = o + side * rnd(-radius, radius) + aim * rnd(0.f, 1.5f);
                    at[2] = groundUnder(g, space, at) + rnd(.2f, 2.8f);
                    space.add(g, rnd(0.f, 1.f) < .5f ? nfx::Droplet : nfx::Splash, at, aim * speed * rnd(.85f, 1.05f) + up * rnd(1.f, 4.f),
                             C4(.70f, .88f, 1.f, 1.f), rnd(.12f, .22f), int(reach / speed * 1000.f * rnd(.8f, 1.f)));
                }
                for (int i = 0; i < n(10.f); ++i) {
                    P3 at = o + aim * rnd(2.f, reach) + side * rnd(-radius, radius);
                    at[2] = groundUnder(g, space, at) + .05f;
                    space.add(g, nfx::Ripple, at, P3(0.f, 0.f, 0.f), C4(.80f, .92f, 1.f, 1.f), 1.2f, 1200);
                    nfx::holdStill(g, 0.f, false);
                    nfx::later(g, int(((at - o).length()) / speed * 1000.f));
                }
            } else {
                ringAt(P3(c[0], c[1], floorC + .1f), radius, nfx::Ripple, C4(.80f, .92f, 1.f, 1.f), 1.f, 900, 0.f, 0.f);
                motes(chest, 1.f, 10, 2.f, nfx::Mote);
            }
            break;
        case TkUltMountain: case TkUltTitanFist:
            if (!k.pulse) {
                for (int i = 0; i < n(10.f); ++i) {
                    const float a = rnd(0.f, 6.2831853f);
                    P3 at = c + P3(std::cos(a), std::sin(a), 0.f) * rnd(0.f, radius);
                    at[2] = groundUnder(g, space, at) + .05f;
                    space.add(g, nfx::Crack, at, P3(0.f, 0.f, 0.f), stoneTone(g, space, at), rnd(.7f, 1.2f), t.delayMs + 2500);
                    nfx::holdStill(g, rnd(0.f, 180.f), false);
                    space.add(g, nfx::Dust, at + up * .3f, P3(0.f, 0.f, .6f), stoneTone(g, space, at), .5f, 900);
                    nfx::later(g, int(rnd(0.f, float(t.delayMs) * .8f)));
                }
                break;
            }
            if (k.technique == TkUltMountain) {
                // The spire: stone stacked into a peak that stands while the fist comes down, then the fist.
                const C4 stone = stoneTone(g, space, c);
                const auto now=nfx::spikeClock();
                const float clear=g.m_world.rayLength(space.world(base),up,16.f,false,true);
                if(nfx::g_fists.size()<6 && clear>3.5f)
                    nfx::g_fists.push_back({space.world(base),now,technique(TkUltMountain).thenMs,clear-3.5f});
                for(int j=0;j<6 && nfx::g_spikes.size()<96;++j) {
                    const float angle=j*1.256637f;
                    const auto top=base+P3(std::cos(angle),std::sin(angle),0.f)*(j?1.56f:0.f);
                    nfx::g_spikes.push_back({space.world(top),stone,(std::min)(clear,j?2.7f:5.65f),
                        j?10.f:0.f,angle*57.29578f,now+j*14,j?1.85f:2.4f,950});
                }
                for (int layer = 0; layer < 7; ++layer) {
                    const float rr = radius * .7f * (1.f - float(layer) / 7.f), zz = float(layer) * .8f;
                    const int count = (std::max)(1, int((3.f + rr * 4.f) * q));
                    for (int i = 0; i < count; ++i) {
                        const float a = rnd(0.f, 6.2831853f), d = rr * std::sqrt(rnd(0.f, 1.f));
                        space.add(g, nfx::Shard, base + P3(std::cos(a) * d, std::sin(a) * d, zz + .3f), P3(0.f, 0.f, 0.f), stone, rnd(.45f, .7f), 1100);
                        nfx::holdStill(g, rnd(0.f, 90.f), false);
                    }
                }
                const float fall = float(technique(TkUltMountain).thenMs) * .001f;
                for (int i = 0; i < n(22.f); ++i) {
                    const P3 at = base + P3(rnd(-1.4f, 1.4f), rnd(-1.4f, 1.4f), 14.f + rnd(-1.f, 1.f));
                    // (thrown down slower than the fall would need: Shards fall with gravity, and stop on the ground.)
                    space.add(g, nfx::Shard, at, P3(0.f, 0.f, -9.f / fall), stoneTone(g, space, c), rnd(.5f, .8f), int(fall * 1000.f) + 300, true);
                }
            } else {
                shock(base, radius * 1.2f, C4(t.r, t.g, t.b, 1.f));
                for (int i = 0; i < n(12.f); ++i) {
                    const float a = rnd(0.f, 6.2831853f);
                    P3 at = c + P3(std::cos(a), std::sin(a), 0.f) * rnd(.5f, radius);
                    at[2] = floorC + .05f;
                    space.add(g, nfx::Crack, at, P3(0.f, 0.f, 0.f), stoneTone(g, space, at), rnd(.9f, 1.4f), 6000);
                    nfx::holdStill(g, rnd(0.f, 180.f), false);
                }
            }
            break;
        case TkUltStormCrown: case TkUltThunderfall:
            if (!k.pulse) { arcs(chest + up * 2.2f + side, chest + up * 2.2f - side, 14); break; }
            if (k.technique == TkUltThunderfall) {
                for (int i = 0; i < 6; ++i) {
                    const float a = rnd(0.f, 6.2831853f), d = rnd(1.f, radius);
                    const P3 at = base + P3(std::cos(a) * d, std::sin(a) * d, 0.f);
                    space.bolt(g, at + P3(rnd(-1.f, 1.f), rnd(-1.f, 1.f), 16.f), at, core, .5f, 320, i * 40);
                }
                break;
            }
            if (hop) { space.bolt(g, o + up * .6f, c + up * .6f, core, .35f, 260); break; }
            // The crown over the caster's head, renewed at every beat.
            for (int i = 0; i < 10; ++i) {
                const float a = float(i) * 6.2831853f / 10.f;
                const auto peak=chest+up*(i%2?2.03f:2.53f)+P3(std::cos(a),std::sin(a),0)*.9f;
                const auto next=chest+up*(i%2?2.53f:2.03f)+P3(std::cos(a+.628319f),std::sin(a+.628319f),0)*.9f;
                space.bolt(g,peak,next,hot,.054f,575);
                space.add(g, nfx::Arc, chest + up * 2.1f + P3(std::cos(a), std::sin(a), 0.f) * .9f, P3(0.f, 0.f, 0.f), i % 2 ? core : hot, rnd(.25f, .4f), 600);
            }
            break;
        case TkUltLotus: case TkUltLotusBloom: {
            if (!k.pulse) { ringAt(chest, .8f, nfx::Spark, steel, .07f, 600, 3.f, 8.f); break; }
            // Eight petals of falling daggers (and a ninth at the heart).
            const float turn = rnd(0.f, .8f);
            for (int petal = 0; petal < 8; ++petal) {
                const float a = turn + float(petal) * 6.2831853f / 8.f;
                for (int i = 0; i < n(3.f); ++i) {
                    const float d = rnd(.3f, 1.f) * radius;
                    space.add(g, nfx::Spark, base + P3(std::cos(a) * d, std::sin(a) * d, rnd(4.f, 6.f)), P3(0.f, 0.f, -18.f), steel, rnd(.06f, .1f), 420, true);
                }
            }
            if (k.technique == TkUltLotusBloom) ringAt(base + up * .4f, radius * .5f, nfx::Mote, hot, .16f, 800, 7.f, 1.f);
            break;
        }
        case TkUltExecution: case TkUltShadowBloom:
            if (!k.pulse) { smoke(P3(o[0], o[1], floorO + .3f), 1.2f, 18, C4(.18f, .14f, .24f, 1.f)); break; }
            if (!hop) break;
            // The shadow rising behind the foe, and its blow: a dark crescent.
            smoke(c, .8f, k.technique == TkUltExecution ? 14 : 6, C4(.16f, .10f, .20f, 1.f));
            for (int i = 0; i < n(k.technique == TkUltExecution ? 26.f : 10.f); ++i) {
                const float s2 = rnd(-1.f, 1.f);
                const P3 at = c + up * (1.f + s2 * 1.1f) + side * ((1.f - s2 * s2) * .9f);
                space.add(g, nfx::Spark, at, side * -3.f + up * (-s2 * 2.f), rnd(0.f, 1.f) < .5f ? hot : C4(.25f, .05f, .10f, 1.f), rnd(.06f, .1f), int(rnd(260.f, 420.f)));
            }
            if (k.technique == TkUltExecution) rumble(.45f);
            break;
        case TkUltTempest: case TkUltKunaiBurst: {
            if (!k.pulse) break;
            // Steel whirling round the caster (each beat a turn of the storm).
            const float r = k.technique == TkUltTempest ? radius * .8f : 1.f;
            for (int i = 0; i < n(14.f); ++i) {
                const float a = rnd(0.f, 6.2831853f), d = r * rnd(.6f, 1.f);
                const P3 out(std::cos(a), std::sin(a), 0.f), round(-std::sin(a), std::cos(a), 0.f);
                space.add(g, nfx::Spark, chest + out * d + up * rnd(-.3f, .8f),
                         k.technique == TkUltTempest ? round * rnd(10.f, 14.f) + up * 1.f : out * rnd(14.f, 18.f) + up * 1.f, steel, rnd(.06f, .1f),
                         int(rnd(200.f, 320.f)));
            }
            break;
        }
        case TkUltSigil: case TkUltSigilSecond: case TkUltSigilThird: {
            if (!k.pulse && k.technique == TkUltSigil) {
                // The sigil inscribed: a circle and a six-pointed star in light, held until it has gone off.
                const int life = t.delayMs + technique(TkUltSigil).thenMs + technique(TkUltSigilSecond).thenMs + 400;
                const float r = radius;
                for (int i = 0; i < 36; ++i) {
                    const float a = float(i) * 6.2831853f / 36.f;
                    space.add(g, nfx::Mote, base + P3(std::cos(a) * r, std::sin(a) * r, .1f), P3(0.f, 0.f, 0.f), hot, .14f, life);
                    nfx::holdStill(g, 0.f, false);
                    nfx::later(g, i * 12);
                }
                for (int tri = 0; tri < 2; ++tri)
                    for (int e2 = 0; e2 < 3; ++e2) {
                        const float a0 = float(tri) * 3.14159265f / 3.f + float(e2) * 2.0943951f, a1 = a0 + 2.0943951f;
                        const P3 p0 = base + P3(std::cos(a0), std::sin(a0), 0.f) * (r * .85f), p1 = base + P3(std::cos(a1), std::sin(a1), 0.f) * (r * .85f);
                        for (int i = 0; i < 8; ++i) {
                            space.add(g, nfx::Mote, p0 + (p1 - p0) * (float(i) / 8.f) + up * .1f, P3(0.f, 0.f, 0.f), core, .12f, life);
                            nfx::holdStill(g, 0.f, false);
                            nfx::later(g, 430 + (tri * 3 + e2) * 60);
                        }
                    }
                break;
            }
            if (!k.pulse) break;
            for (int i = 0; i < n(20.f); ++i) {
                const float a = rnd(0.f, 6.2831853f);
                space.add(g, nfx::Mote, base + P3(std::cos(a), std::sin(a), 0.f) * radius, up * rnd(4.f, 9.f), rnd(0.f, 1.f) < .4f ? core : hot, rnd(.12f, .2f), int(rnd(500.f, 900.f)));
            }
            break;
        }
        case TkUltGrasp: case TkUltGraspCrush: {
            if (!k.pulse) break;
            // Stone hands across the cone: fingers of rock thrust up where the foes stand, and closing on them.
            const float half = (std::min)(70.f, k.width) * 3.14159265f / 180.f, length = (std::max)(2.f, reach);
            const bool crush = k.technique == TkUltGraspCrush;
            for (int h = 0; h < n(9.f); ++h) {
                const float a = rnd(-half, half), d = rnd(2.f, length);
                const P3 dir(aim[0] * std::cos(a) - aim[1] * std::sin(a), aim[0] * std::sin(a) + aim[1] * std::cos(a), 0.f);
                P3 at = o + dir * d;
                at[2] = groundUnder(g, space, at) + .1f;
                const C4 stone = stoneTone(g, space, at);
                for (int f = 0; f < 4; ++f) {
                    const float fa = float(f) * 1.5707963f + rnd(0.f, .4f);
                    const P3 finger = at + P3(std::cos(fa), std::sin(fa), 0.f) * (crush ? .25f : .6f);
                    for (int seg = 0; seg < 3; ++seg) {
                        space.add(g, nfx::Shard, finger + up * (.3f + .45f * float(seg)), crush ? P3(0.f, 0.f, -2.f) : P3(0.f, 0.f, 0.f), stone, .32f,
                                 crush ? 500 : technique(TkUltGrasp).thenMs + 100);
                        if (!crush) nfx::holdStill(g, rnd(0.f, 90.f), false);
                    }
                }
                if (crush) space.add(g, nfx::Dust, at + up * .4f, P3(rnd(-1.f, 1.f), rnd(-1.f, 1.f), .8f), stone, .6f, 900);
            }
            break;
        }
        case TkUltProphecy: case TkUltGreatStar:
            if (!k.pulse) {
                motes(chest, 1.4f, 20, 2.5f, nfx::Mote);
                // The great star, already on its way: seen high over the spot until it lands after the six.
                const Technique &u = technique(TkUltProphecy);
                const int landsAt = u.delayMs + (u.pulses - 1) * u.pulseMs + u.thenMs;
                const float fall = .9f;
                const P3 from = c + P3(-aim[0] * 5.f, -aim[1] * 5.f, 18.f);
                for (int i = 0; i < n(20.f); ++i) {
                    space.add(g, nfx::Mote, from + P3(rnd(-.5f, .5f), rnd(-.5f, .5f), rnd(-.5f, .5f)), (c - from) * (1.f / fall), rnd(0.f, 1.f) < .5f ? core : gold,
                             rnd(.3f, .5f), int(fall * 1000.f));
                    nfx::later(g, (std::max)(0, landsAt - int(fall * 1000.f)));
                }
                break;
            }
            if (k.technique == TkUltProphecy) {
                // A star's last streak and its splash of light.
                const P3 at = c + P3(rnd(-radius, radius) * .5f, rnd(-radius, radius) * .5f, 0.f);
                for (int i = 0; i < n(10.f); ++i)
                    space.add(g, nfx::Mote, at + up * rnd(2.f, 6.f), P3(0.f, 0.f, -20.f), rnd(0.f, 1.f) < .5f ? core : gold, rnd(.1f, .18f), 220);
                ringAt(P3(at[0], at[1], floorC + .3f), 1.2f, nfx::Mote, gold, .14f, 600, 4.f, 2.f);
            }
            break;
        default: break;
        }
    }
    // Draw at the resolved strike cells, including each chain hop. No
    // follow-up looks up a new location from the moving caster or camera.
    if(k.pulse && k.technique==TkPetrify) {
        if(k.reach>0.f || k.width>0.f) return; // only the actual target records
        const auto stone=stoneTone(g,space,c);
        const auto now=nfx::spikeClock();
        for(int n=0;n<5 && nfx::g_spikes.size()<96;++n) {
            const float a=n*1.256637f;
            const auto edge=base+P3(.63f*std::cos(a),.63f*std::sin(a),-.05f);
            nfx::g_spikes.push_back({space.world(edge),stone,1.25f+.31f*(n%3),-9.f,
                a*57.29578f,now+n*27,.43f,1180});
        }
        for(int n=0;n<14;++n) {
            const auto v=P3(std::cos(n*2.4f),std::sin(n*2.4f),0);
            space.add(g,nfx::Shard,c+v*.91f+P3(0,0,.18f*n),v*(-3.1f)+P3(0,0,2.f),stone,.17f,260,true);
        }
        return;
    }
    if(k.pulse && k.technique==TkEarthenWall) {
        const auto now=nfx::spikeClock();
        const float yaw=std::atan2(aim[1],aim[0])*57.29578f;
        const int slabs=(std::max)(3,int(radius*1.1f));
        for(int n=-slabs;n<=slabs;++n) {
            auto low=c+side*(radius*float(n)/slabs);
            low[2]=groundUnder(g,space,low)+.04f;
            if(!g.m_world.getBlock(space.xCell(low[0]),space.yCell(low[1]),int(std::floor(low[2]))-1,nullptr).isSolid())continue;
            const auto root=space.world(low);
            // Refresh the standing slabs over successive hits. Recreating each
            // column every pulse would make it sink and jump back up repeatedly.
            const auto active=std::find_if(nfx::g_spikes.begin(),nfx::g_spikes.end(),[&](const nfx::Spike &old) {
                return old.width==1.6f && P3(old.base-root).squaredLength()<.01f;
            });
            if(active!=nfx::g_spikes.end()) {
                active->life=int(now-active->born)+1070;
            } else if(nfx::g_spikes.size()<96) {
                const auto stone=stoneTone(g,space,low);
                nfx::g_spikes.push_back({root,stone,2.15f+.32f*std::cos(n*2.4f),6.f,
                    yaw+90.f,now+std::abs(n)*26,1.6f,1070});
                rocks(low,.5f,3,4.f);
            }
        }
        return;
    }
    if(k.pulse && k.technique==TkSparkDash) {
        const float d=(std::min)(reach,g.m_world.rayLength(space.world(chest),aim,reach,false,true));
        const P3 dest=chest+aim*d;
        const C4 cold(.52f,.92f,1.f,3.f);
        for(float sign:{-1.f,1.f}) {
            const auto bend=chest+aim*(.48f*d)+side*(sign*.59f)+P3(0,0,.25f*sign);
            space.bolt(g,chest,bend,cold,.062f,160);
            space.bolt(g,bend,dest,hot,.057f,145,45);
        }
        for(int n=1;n<=6;++n) {
            const P3 point=chest+aim*(d*float(n)/6.f);
            space.bolt(g,point+side*.4f,point-side*.4f,cold,.043f,105,26*n);
        }
        return;
    }
    if(k.pulse && k.technique==TkLightningStrike) {
        const P3 up(0,0,1);
        const auto height=g.m_world.rayLength(space.world(base),up,15.f,false,true);
        const auto split=base+up*(height*.37f);
        const C4 white(.90f,.96f,1.f,3.f),blue(.45f,.65f,1.f,3.f);
        space.bolt(g,base+up*height,split,white,.21f,175);
        space.bolt(g,split,base,white,.17f,200);
        space.bolt(g,base,base+up*height,blue,.083f,140,135);
        for(int n=0;n<6;++n) {
            const auto foot=base+P3(std::cos(1.0472f*n),std::sin(1.0472f*n),0)*radius;
            space.bolt(g,split,foot,blue,.06f,120,n*13);
        }
        space.flashLight(g,base+up,P3(.26f,.43f,.70f),5.5f,190);
        space.add(g,nfx::Crack,base,P3(0,0,0),C4(.12f,.12f,.17f,1.f),radius*.7f,2050);
        nfx::holdStill(g,0,false);
        return;
    }
    if (!k.pulse) {
        // The cast: a short flourish on the caster (and a meteor's or a boulder's flight toward its spot).
        switch (t.look) {
        case LkMeteor: {
            const float wait = (std::max)(.3f, float(t.delayMs) * .001f);
            const P3 from = c + P3(-aim[0] * 6.f, -aim[1] * 6.f, 16.f);
            const P3 v = (c - from) * (1.f / wait);
            for (int i = 0; i < n(26.f); ++i)
                space.add(g, nfx::Ember, from + P3(rnd(-.6f, .6f), rnd(-.6f, .6f), rnd(-.6f, .6f)), v, rnd(0.f, 1.f) < .4f ? core : hot,
                         rnd(.25f, .5f), int(wait * 1000.f));
            for (int i = 0; i < n(10.f); ++i)
                space.add(g, nfx::Smoke, from + v * rnd(0.f, wait * .9f), P3(0.f, 0.f, .3f), C4(.30f, .28f, .26f, 1.f), rnd(.4f, .7f), 1300);
            break;
        }
        case LkRocks:
            if (t.delayMs > 0) {
                const float wait = (std::max)(.3f, float(t.delayMs) * .001f);
                const P3 from = chest + aim * 1.f + P3(0.f, 0.f, 1.f);
                // A thrown arc: up, then down onto the spot (the Spark type falls with gravity).
                P3 v = (c - from) * (1.f / wait);
                v[2] += 9.f * wait * .5f * 2.f;
                const C4 stone = stoneTone(g, space, o);
                for (int i = 0; i < n(10.f); ++i)
                    space.add(g, nfx::Spark, from + P3(rnd(-.3f, .3f), rnd(-.3f, .3f), rnd(-.3f, .3f)), v, stone, rnd(.3f, .5f), int(wait * 1000.f));
            } else rocks(P3(o[0], o[1], floorO + .1f), 1.5f, 8, 4.f);
            break;
        case LkWard: case LkBubbles:
            for (int i = 0; i < n(28.f); ++i) {
                const float a = rnd(0.f, 6.2831853f), el = rnd(-1.2f, 1.2f);
                const P3 dir(std::cos(a) * std::cos(el), std::sin(a) * std::cos(el), std::sin(el));
                space.add(g, nfx::Mote, chest + dir * 1.6f, dir * .3f + P3(0.f, 0.f, t.look == LkBubbles ? .8f : .1f),
                         t.look == LkBubbles ? C4(.75f, .92f, 1.f, 4.f) : hot, t.look == LkBubbles ? rnd(.14f, .28f) : rnd(.08f, .14f), int(rnd(700.f, 1400.f)));
            }
            break;
        case LkSmoke:
            smoke(P3(o[0], o[1], floorO + .3f), 1.6f, 14, C4(.42f, .42f, .46f, 1.f));
            break;
        case LkMotes: case LkSpiral: case LkRunes: case LkFlames: case LkBolt:
            motes(chest, 1.2f, 16, 2.5f, t.look == LkFlames ? nfx::Ember : t.look == LkBolt ? nfx::Arc : nfx::Mote);
            break;
        case LkTrail: {
            // A dash or a shot: a streak along the aim.
            const float length = (t.flags & TkLeap) ? reach : (std::min)(reach, 24.f);
            for (int i = 0; i < n(length * 2.f); ++i) {
                const float s = rnd(0.f, length);
                space.add(g, (t.flags & TkLeap) ? nfx::Mote : nfx::Ember, chest + aim * s + side * rnd(-.25f, .25f), aim * rnd(1.f, 3.f), hot,
                         rnd(.06f, .12f), int(rnd(250.f, 550.f)));
            }
            if (t.flags & TkLeap) smoke(P3(o[0], o[1], floorO + .2f), 1.f, 5, C4(.55f, .52f, .48f, 1.f));
            break;
        }
        default: motes(chest, .8f, 8, 1.8f, nfx::Mote); break;
        }
        return;
    }
    // A strike (a pulse): the impact, by look.
    switch (t.look) {
    case LkBurst:
        embers(c, radius * .6f, 30, 4.f, 5.f);
        smoke(c, radius * .5f, 8, C4(.30f, .28f, .26f, 1.f));
        shock(base, radius, hot);
        space.flashLight(g, c, P3(t.r, t.g, t.b) * .7f, radius * 1.6f, 260);
        break;
    case LkShock:
        shock(P3(c[0], c[1], floorC + .1f), radius, hot);
        ringAt(P3(c[0], c[1], floorC + .2f), radius * .8f, nfx::Dust, stoneTone(g, space, c), .45f, 800, 3.f, .5f);
        ringAt(P3(c[0], c[1], c[2]), radius * .5f, nfx::Spark, hot, .08f, 450, 7.f, 2.f);
        break;
    case LkQuake:
        shock(base, radius, C4(t.r, t.g, t.b, 1.f));
        rocks(base, radius * .8f, 18, 6.f);
        space.add(g, nfx::Scorch, base, P3(0.f, 0.f, 0.f), C4(.10f, .08f, .07f, 1.f), (std::min)(3.f, radius * .5f), 5000);
        nfx::holdStill(g, rnd(0.f, 90.f), false);
        break;
    case LkSpikes: {
        // Stone shards erupting along the line (or around a ring).
        const bool line = t.shape == ShLine;
        const int steps = line ? (std::max)(3, int(reach / 1.3f)) : n(10.f);
        for (int i = 0; i < steps; ++i) {
            P3 at;
            if (line) at = o + aim * (1.2f + float(i) * 1.3f) + side * rnd(-.4f, .4f);
            else { const float a = rnd(0.f, 6.2831853f); at = c + P3(std::cos(a), std::sin(a), 0.f) * rnd(.5f, radius); }
            at[2] = groundUnder(g, space, at) + .1f;
            const C4 stone = stoneTone(g, space, at);
            for (int j = 0; j < 3; ++j)
                space.add(g, nfx::Spark, at + P3(rnd(-.2f, .2f), rnd(-.2f, .2f), .2f + .35f * float(j)), P3(rnd(-.5f, .5f), rnd(-.5f, .5f), rnd(5.f, 8.f)),
                         stone, rnd(.28f, .42f), int(rnd(650.f, 950.f)), true);
            space.add(g, nfx::Dust, at + P3(0.f, 0.f, .3f), P3(rnd(-1.f, 1.f), rnd(-1.f, 1.f), .6f), stone, .5f, 900);
        }
        break;
    }
    case LkPillar:
        for (int i = 0; i < n(50.f); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, radius * .55f);
            space.add(g, t.magical && t.tone == ToneIndigo ? nfx::Arc : nfx::Ember, base + P3(std::cos(a) * d, std::sin(a) * d, rnd(0.f, 1.f)),
                     P3(0.f, 0.f, rnd(9.f, 16.f)), rnd(0.f, 1.f) < .4f ? core : hot, rnd(.12f, .24f), int(rnd(350.f, 650.f)));
        }
        if (t.tone == ToneIndigo) arcs(base + P3(0.f, 0.f, 14.f), base, 26);
        space.add(g, nfx::Scorch, base, P3(0.f, 0.f, 0.f), C4(.07f, .06f, .05f, 1.f), (std::min)(2.5f, radius * .6f), 4000);
        nfx::holdStill(g, rnd(0.f, 90.f), false);
        space.flashLight(g, c + P3(0.f, 0.f, 2.f), P3(t.r, t.g, t.b) * .6f, radius * 2.f, 300);
        break;
    case LkBolt:
        if (t.shape == ShChain) arcs(o + P3(0.f, 0.f, .5f), c, 18);
        else
            for (int i = 0; i < 4; ++i) {
                const float a = rnd(0.f, 6.2831853f);
                arcs(c + P3(0.f, 0.f, .4f), c + P3(std::cos(a) * radius, std::sin(a) * radius, rnd(-.3f, .8f)), 6);
            }
        break;
    case LkRain:
        for (int i = 0; i < n(28.f); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, radius);
            const P3 at = base + P3(std::cos(a) * d, std::sin(a) * d, rnd(5.f, 8.f));
            if (t.tone == ToneWater)
                space.add(g, nfx::Splash, at, P3(0.f, 0.f, -9.f), C4(.75f, .90f, 1.f, 1.f), rnd(.06f, .11f), 900, true);
            else
                space.add(g, nfx::Spark, at, P3(aim[0] * 2.f, aim[1] * 2.f, -16.f), C4(.55f, .42f, .28f, 1.f), rnd(.08f, .12f), 500, true);
        }
        if (t.tone == ToneWater) splash(base, radius, 6);
        else ringAt(base, radius * .7f, nfx::Dust, stoneTone(g, space, c), .3f, 600, .5f, .4f);
        break;
    case LkSpiral:
        for (int i = 0; i < n(30.f); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(radius * .4f, radius);
            const P3 out(std::cos(a), std::sin(a), 0.f), round(-std::sin(a), std::cos(a), 0.f);
            space.add(g, t.tone == ToneWater ? nfx::Splash : nfx::Mote, base + out * d + P3(0.f, 0.f, rnd(.2f, 1.2f)),
                     round * rnd(4.f, 7.f) - out * rnd(1.f, 3.f) + P3(0.f, 0.f, t.tone == ToneWater ? 2.f : .3f), t.tone == ToneWater ? C4(.7f, .88f, 1.f, 1.f) : hot,
                     rnd(.09f, .16f), int(rnd(450.f, 800.f)));
        }
        if (t.tone == ToneIndigo) arcs(c + P3(0.f, 0.f, .6f), c + P3(rnd(-radius, radius), rnd(-radius, radius), .3f), 10);
        break;
    case LkWall: {
        // Earth heaving up in a band across the aim (or round you).
        const bool round = t.follow || t.shape == ShRing;
        const int pieces = n(round ? 16.f : 12.f);
        for (int i = 0; i < pieces; ++i) {
            P3 at;
            if (round) { const float a = float(i) * 6.2831853f / float(pieces); at = c + P3(std::cos(a), std::sin(a), 0.f) * radius; }
            else at = c + side * (rnd(-1.f, 1.f) * radius);
            at[2] = groundUnder(g, space, at) + .1f;
            const C4 stone = stoneTone(g, space, at);
            space.add(g, nfx::Spark, at + P3(0.f, 0.f, .2f), P3(rnd(-.3f, .3f), rnd(-.3f, .3f), rnd(4.f, 6.f)), stone, rnd(.35f, .5f), 700, true);
            space.add(g, nfx::Dust, at + P3(0.f, 0.f, .4f), P3(rnd(-.6f, .6f), rnd(-.6f, .6f), .5f), stone, .5f, 900);
        }
        break;
    }
    case LkBreath:
        for (int i = 0; i < n(26.f); ++i) {
            const float spread = std::tan((std::min)(70.f, k.width) * 3.14159265f / 180.f);
            const P3 dir = aim + side * rnd(-spread, spread) + P3(0.f, 0.f, rnd(-.08f, .12f));
            space.add(g, nfx::Ember, chest + aim * .8f, dir * rnd(10.f, 15.f), rnd(0.f, 1.f) < .35f ? core : hot, rnd(.12f, .22f),
                     int(reach / 12.f * 1000.f * rnd(.7f, 1.1f)));
        }
        smoke(chest + aim * (reach * .6f), 1.2f, 3, C4(.30f, .28f, .26f, 1.f));
        break;
    case LkMeteor:
        embers(c, radius * .6f, 40, 6.f, 7.f);
        rocks(base, radius * .7f, 16, 8.f);
        smoke(c, radius * .6f, 12, C4(.26f, .24f, .22f, 1.f));
        shock(base, radius * 1.2f, hot);
        space.add(g, nfx::Scorch, base, P3(0.f, 0.f, 0.f), C4(.06f, .05f, .045f, 1.f), (std::min)(3.5f, radius * .7f), 7000);
        nfx::holdStill(g, rnd(0.f, 90.f), false);
        space.flashLight(g, c + P3(0.f, 0.f, 1.5f), P3(t.r, t.g, t.b) * .8f, radius * 2.2f, 380);
        break;
    case LkMotes:
        motes(c, radius * .6f, 16, 2.f, nfx::Mote);
        break;
    case LkSmoke:
        smoke(base, radius, 16, t.tone == ToneBlood ? C4(.38f, .62f, .30f, 1.f) : C4(.40f, .40f, .44f, 1.f));
        break;
    case LkVines:
        for (int i = 0; i < n(26.f); ++i) {
            const float a = rnd(0.f, 6.2831853f), d = rnd(0.f, radius);
            const P3 out(std::cos(a), std::sin(a), 0.f);
            space.add(g, nfx::Spark, base + out * d + P3(0.f, 0.f, .2f), -out * rnd(.5f, 2.f) + P3(0.f, 0.f, rnd(3.f, 6.f)),
                     C4(t.r * .8f, t.g * .9f, t.b * .6f, 1.f), rnd(.10f, .18f), int(rnd(600.f, 1000.f)), true);
        }
        ringAt(base, radius * .9f, nfx::Dust, stoneTone(g, space, c), .35f, 700, -1.f, .3f);
        break;
    case LkRunes: {
        // A circle of glyph points on the ground, and light rising from it.
        const int points = 14;
        for (int i = 0; i < points; ++i) {
            const float a = float(i) * 6.2831853f / float(points);
            const P3 at = base + P3(std::cos(a), std::sin(a), 0.f) * radius;
            space.add(g, nfx::Mote, at + P3(0.f, 0.f, .2f), P3(0.f, 0.f, rnd(1.f, 2.f)), hot, .16f, 900);
            space.add(g, nfx::Arc, at + P3(0.f, 0.f, .1f), P3(0.f, 0.f, 0.f), core, .3f, 220);
        }
        shock(base, radius, hot);
        motes(base, radius * .7f, 10, 2.5f, nfx::Mote);
        break;
    }
    case LkSplash:
        splash(base, radius * .5f + 1.f, 30);
        motes(c, radius * .5f, 8, 1.5f, nfx::Mote);
        break;
    case LkWave: {
        if (t.shape == ShLine) {
            for (int i = 0; i < n(reach * 2.5f); ++i) {
                const float s = rnd(0.f, reach);
                P3 at = o + aim * s + side * rnd(-radius, radius);
                at[2] = groundUnder(g, space, at) + .2f;
                space.add(g, nfx::Splash, at, aim * rnd(4.f, 8.f) + P3(0.f, 0.f, rnd(2.f, 5.f)), C4(.70f, .88f, 1.f, 1.f), rnd(.08f, .14f),
                         int(rnd(500.f, 900.f)), true);
            }
        } else {
            const float r = t.knock < 0.f ? radius : radius * .4f;
            ringAt(P3(c[0], c[1], floorC + .3f), r, nfx::Splash, C4(.70f, .88f, 1.f, 1.f), .11f, 700, t.knock < 0.f ? -6.f : 8.f, 3.5f);
        }
        splash(base, 1.5f, 8);
        break;
    }
    case LkFlames:
        ringAt(P3(c[0], c[1], floorC + .3f), t.follow ? radius : radius * .5f, nfx::Ember, hot, .18f, 600, t.follow ? 0.f : 10.f, 2.5f);
        smoke(c, radius * .5f, 6, C4(.30f, .28f, .26f, 1.f));
        break;
    case LkRocks:
        rocks(t.shape == ShCone ? o + aim * (reach * .5f) : base, t.shape == ShCone ? reach * .5f : radius * .8f, 20, 6.f);
        if (t.shape != ShCone) shock(base, radius, C4(t.r, t.g, t.b, 1.f));
        break;
    case LkBlades:
        ringAt(P3(c[0], c[1], c[2]), .6f, nfx::Spark, C4(.85f, .88f, .95f, 4.f), .07f, int(radius / 14.f * 1000.f), 14.f, .5f);
        break;
    case LkSlash:
        for (int i = 0; i < n(20.f); ++i) {
            const float s = rnd(-1.f, 1.f);
            const P3 at = chest + aim * (1.4f + (1.f - s * s) * 1.2f) + side * (s * 2.f) + P3(0.f, 0.f, s * .6f);
            space.add(g, nfx::Spark, at, side * (-s * 3.f) + aim * 2.f, rnd(0.f, 1.f) < .5f ? core : hot, rnd(.05f, .09f), int(rnd(200.f, 380.f)));
        }
        break;
    case LkLowCut: {
        // Patch 733: a wide crescent of steel a hand above the ground, swept from the caster's right to
        // their left, and the grit it kicks up.
        const P3 feet(o[0], o[1], floorO + .5f);
        const int count = n(36.f);
        for (int i = 0; i < count; ++i) {
            const float a = (-1.f + 2.f * float(i) / float(count > 1 ? count - 1 : 1)) * 1.15f;
            const P3 dir = aim * std::cos(a) + side * std::sin(a);
            space.add(g, nfx::Spark, feet + dir * (reach * rnd(.5f, .95f)) + P3(0.f, 0.f, rnd(-.15f, .2f)),
                     side * rnd(3.f, 6.f) + dir * 1.5f + P3(0.f, 0.f, rnd(.1f, .8f)), i % 3 ? core : hot, rnd(.07f, .12f),
                     int(rnd(240.f, 440.f)));
        }
        for (int i = 0; i < n(10.f); ++i) {
            const P3 at = feet + aim * rnd(1.f, reach * .8f) + side * rnd(-2.2f, 2.2f) - P3(0.f, 0.f, .3f);
            space.add(g, nfx::Dust, at, P3(rnd(-.5f, .5f), rnd(-.5f, .5f), .6f), stoneTone(g, space, at), .3f, 520);
        }
        break;
    }
    case LkTrail:
        if (t.shape == ShChain) {
            const P3 gap = c - o;
            for (int i = 0; i < n(gap.length() * 2.f); ++i)
                space.add(g, nfx::Mote, o + P3(0.f, 0.f, .5f) + gap * rnd(0.f, 1.f), P3(0.f, 0.f, .2f), hot, rnd(.07f, .12f), int(rnd(300.f, 600.f)));
        }
        ringAt(c, .4f, nfx::Spark, hot, .07f, 350, 4.f, 2.f);
        break;
    default:
        motes(c, radius * .5f, 10, 1.5f, nfx::Mote);
        break;
    }
}
void spawnCasts(GameController &g, Book &b)
{
    View &v = view();
    if (v.castSeen > b.castSerial) v.castSeen = b.castSerial;
    if (b.castSerial - v.castSeen > unsigned(CastCount)) v.castSeen = b.castSerial - unsigned(CastCount);
    while (v.castSeen < b.castSerial) {
        ++v.castSeen;
        const Cast &k = b.casts[(v.castSeen - 1) % CastCount];
        if(k.serial!=v.castSeen)continue;
        spawnLook(g,k);
        if(!g.m_player || k.technique<0 || k.technique>=TechniqueTotal || k.technique==TkArcaneMissiles ||
           g.m_player->m_interactions.size()>=3)continue;
        const bool summary=k.pulse && technique(k.technique).shape==ShChain && (k.width>0.f || k.reach>0.f);
        if(summary && k.technique!=TkUltStormCrown)continue;
        Interaction request{};
        request.type=InteractionTalk;
        request.homeRevision=talent_relay::Request;
        request.pickupKey=unsigned(g.m_world.getSeed());
        request.position={int(k.technique)+(k.pulse?talent_relay::Impact:0),0,0};
        talent_relay::Trace path;
        path.serial=k.serial;
        path.yaw=k.ax*k.ax+k.ay*k.ay<.01f?1.5707963f:std::atan2(k.ay,k.ax);
        path.point[0]={k.ox,k.oy,k.oz};
        path.point[1]={k.tx,k.ty,k.tz};
        if(summary)path.links=0; // crown pulse without a target
        else if(k.pulse && technique(k.technique).shape==ShChain) {
            while(path.links<talent_relay::MaxLinks && v.castSeen<b.castSerial) {
                const Cast &hop=b.casts[v.castSeen%CastCount];
                const auto &end=path.point[path.links];
                if(hop.serial!=v.castSeen+1 || hop.technique!=k.technique || !hop.pulse ||
                   hop.reach>0.f || hop.width>0.f ||
                   hop.ox!=end.x || hop.oy!=end.y || hop.oz!=end.z)break;
                ++v.castSeen;
                spawnLook(g,hop);
                path.point[++path.links]={hop.tx,hop.ty,hop.tz};
            }
        }
        if(!talent_relay::valid(path))continue;
        static_assert(sizeof(path)<=sizeof(request.item.spirits));
        std::memcpy(request.item.spirits,&path,sizeof(path));
        g.m_player->m_interactions.push_back(request);
    }
}
} // namespace

} // namespace skill_view
bool talent_relay::receive(GameController &g,const ServerUpdates::ParticlePacket &p)
{
    if(p.type!=Cue)return false;
    using namespace skill_tree;
    if(!g.m_player || !(p.size>=0.f && p.size<=StaticFieldCue) || !std::isfinite(p.spread) ||
       !(p.acceleration.squaredLength()<=64.f*64.f))return true;
    unsigned long long id=0;
    for(int j=0;j<4;++j) {
        if(!(p.color[j]>=0.f && p.color[j]<=65535.f) || p.color[j]!=std::floor(p.color[j]))return true;
        id|=static_cast<unsigned long long>(p.color[j])<<(16*j);
    }
    if(id==static_cast<unsigned long long>(g.m_player->m_id) ||
       plasma::Vector<3,float>(g.m_cameraPosition-p.position).squaredLength()>65.f*65.f)return true;
    if(p.size==StaticFieldCue) {
        if(p.spread>=0.f && p.spread<4000.f && p.acceleration.squaredLength()==0.f)
            showStaticField(g,static_cast<long long>(id),int(p.spread));
        return true;
    }
    if(p.size!=std::floor(p.size) || std::abs(p.spread)>3.141593f || p.count<0 || p.count>30)return true;
    Cast k;
    k.serial=unsigned(p.count);
    k.technique=short(int(p.size)&255);
    if(k.technique>=TechniqueTotal || k.technique==TkArcaneMissiles)return true;
    k.pulse=int(p.size)>=Impact;
    const auto end=p.position+plasma::Vector<3,Fixed>(p.acceleration);
    k.ox=p.position[0].raw;k.oy=p.position[1].raw;k.oz=p.position[2].raw;
    k.tx=end[0].raw;k.ty=end[1].raw;k.tz=end[2].raw;
    k.ax=std::cos(p.spread);k.ay=std::sin(p.spread);
    const auto &t=technique(k.technique);
    if(p.count==30 && (!k.pulse || k.technique!=TkUltStormCrown))return true;
    if(!k.pulse || t.shape!=ShChain || p.count==30){k.reach=t.range;k.width=t.width;}
    skill_view::spawnLook(g,k,true);
    return true;
}
namespace skill_view {
// ---- the hooks -------------------------------------------------------------------------------------
int assignedIcon(GameController &g,int ability) {
    if(!g.m_player || !g.m_player->m_playerData || ability<=0)return -1;
    const auto *n=nodeForAbility(*g.m_player,ability);
    if(!n)return -1;
    auto *tex=nodeIcon(g,*n,g.m_player->m_entityData.specialization);
    return tex?tex->id():-1;
}
bool replaces(GameController &g) { return g.m_player && g.m_player->m_playerData; }

void opened(GameController &g)
{
    Book *b = bookFor(g);
    if (!b) return;
    ensure(*g.m_player);
    View &v = view();
    v.pending = b->ranks;
    v.reader.remember(*g.m_player,g.m_selectedCharacter);
    if (ui_style::vanilla()) { v.tab = TreeClass; v.zoom = 1.f; v.panX = v.panY = 0.f; }
    v.focused=0;v.rankKey=0;
    v.confirm = 0;
    v.dragging = false;
    v.note.clear();
    v.hovered = 0;
    v.picking = -1;
    v.dragNode = 0; v.dragSlot = -1;
    v.dragLive = false;
}

void tick(GameController &g, int ms, ServerUpdates &out)
{
    if (!g.m_player || !g.m_player->m_playerData) return;
    Creature &me = *g.m_player;
    Book &b = me.m_playerData->skills;
    View &v = view();
    if (!v.reader.matches(me,g.m_selectedCharacter)) {
        v.wasOpen=false;v.focused=0;v.rankKey=0;v.tab=TreeClass;v.panX=v.panY=0.f;
        v.reader.remember(me,g.m_selectedCharacter);
        v.lastPlayer=nullptr;
    } else if(v.reader.seal==traveler::Seal{} && me.m_legacySeal!=traveler::Seal{})v.reader.remember(me,g.m_selectedCharacter);
    if (v.wasOpen && !g.m_skillsOpen) {
        v.dragNode=0; v.dragSlot=-1; v.dragLive=false;
        if (auto *b=bookFor(g)) v.pending=b->ranks;
    }
    if (!v.wasOpen && g.m_skillsOpen) opened(g);
    v.wasOpen = g.m_skillsOpen;
    // Use the same art when a legacy display requests an ability by number.
    if(!v.iconsMade && g.m_engine) {
        int count=0;
        const Node *all=catalog(count);
        for(int i=0;i<count;++i) {
            const auto &n=all[i];
            if(n.kind==KindActive && (isTechnique(n.ability) || (n.ability>=3200 && n.ability<=3239)))
                g.m_abilityIcons[n.ability]=nodeIcon(g,n,0);
        }
        v.iconsMade=true;
    }
    ensure(me);
    addBoons(b, ms);
    cooking::addFx(me, b.fx); // 2.2.223: a cooking pot's meal adds to the same channels (CookingMeal.h)
    elixir::addFx(me, b.fx);  // patch 748: and a Might, Swiftness or Hawkeye Potion (Elixirs.h)
    applyMultipliers(me);
    // Alpha's old skill screen stays hidden; its copy of the levels follows the book so its Learn and
    // Cancel (whose hit strips still exist) can never write older levels back.
    if (g.m_skillWidget) {
        for (int i = 0; i < SkillCount; ++i) g.m_skillWidget->m_skillLevels[i] = me.m_entityData.skillLevels[i];
        g.m_skillWidget->m_specialization = me.m_entityData.specialization;
    }
    auto &e = me.m_entityData;
    // The chat tells of returned points once, and of new points to spend as they come.
    const bool playing = g.m_gameScreen && g.m_gameScreen->isVisible() && g.m_startScreen && !g.m_startScreen->isVisible();
    // 2.2.19: the class trees' points (by level); the general trees earn theirs by practice (below).
    const int available = classEarned(me) - classSpent(b.ranks, e.classType, e.specialization);
    if (v.lastPlayer != &me) {
        v.lastPlayer = &me; v.lastAvailable = -1; v.announced = false;
        for (int &seen : b.pointsSeen) seen = -1;
        v.castSeen = b.castSerial;
    }
    if (playing && g.m_chatWidget) {
        if (b.notice && !v.announced) {
            g.m_chatWidget->printMessage(L"Your skill book was updated: your class points were returned, " +
                                             std::to_wstring((std::max)(0, available)) + L" to spend (X)." + std::wstring(1, wchar_t(10)),
                                         plasma::Vector<3, unsigned char>(255, 214, 120));
            v.announced = true;
        }
        // 2.2.39: told under the level's runes (NovaUiFeel.h) rather than as a chat line.
        if (v.lastAvailable >= 0 && available > v.lastAvailable)
            ui_feel::runesLine(std::wstring(className(e.classType)) + L" points to spend: " + std::to_wstring(available) + L" (X)",
                               ui_feel::ToneLevel);
        v.lastAvailable = available;
        // A general tree earned a point by practice: a word over the head.
        for (int i = 0; i < PracticeCount; ++i) {
            const int now = pointsFromPractice(b.xp[i]);
            if (b.pointsSeen[i] >= 0 && now > b.pointsSeen[i]) {
                const int tree = TreeSurvival + i;
                // 2.2.222: told by the word over the head and the chime alone (a chat line said it a third time).
                TextFX told;
                told.position = e.position;
                told.position[2] += Fixed(e.appearance.size[2] * .5f + 2.6f);
                told.color = plasma::Vector<4, float>(.74f, .90f, 1.f, 1.f);
                told.rise = -34.f;
                told.duration = 2200;
                told.textFlags = 1 << plasma::TEXT_CENTER;
                told.age = 0;
                told.offsetX = 0.f;
                told.offsetY = 0.f;
                told.pixelSize = 16.f;
                told.text = L"+1 " + std::wstring(treeName(tree, e.classType)) + L" point";
                if (g.m_textFx.size() >= 48) g.m_textFx.pop_front();
                g.m_textFx.push_back(told);
                g.playSound(SoundUpgrade2, e.position, .55f, 1.25f);
            }
            b.pointsSeen[i] = now;
        }
    }
    // 2.2.19: the abilities' later strikes (a meteor's fall, a field's beats) and their looks.
    stepFields(g.m_world, me, ms, out);
    spawnCasts(g, b);
    if (!b.primed || b.lastWorldSeed != g.m_world.getSeed()) {
        b.primed = true;
        b.lastWorldSeed = g.m_world.getSeed();
        b.lastDashAt = me.m_moves.dashAt;
        b.lastRollTime = e.rollTime;
        b.lastParriedAt = me.m_moves.parriedAt;
        b.lastStamina = me.m_stamina;
        b.lastHp = e.hp;
        b.chartCount = -1;
        b.placed = false;
        return;
    }
    b.combatMs = (std::min)(600000, b.combatMs + ms);
    if (e.hp <= 0.f) { b.lastHp = e.hp; b.quietMs = 0; b.placed = false; return; }
    // Out-of-combat recovery (Second Breath and friends): after a quiet spell with no damage taken.
    if (e.hp < b.lastHp - .01f) {
        b.quietMs = 0;
        b.combatMs = 0;
        // 2.2.19: blows taken are Survival practice (a whole health bar's worth: 60; 2.2.20: pace::Hurt).
        practice(me, PracticeSurvival, pace::Hurt * (std::min)(1.f, (b.lastHp - e.hp) / (std::max)(1.f, me.maxHP())));
    } else b.quietMs = (std::min)(600000, b.quietMs + ms);
    practise(g, me, b, ms);
    const float regen = skill_tree::fx(me, FxRegen);
    const int wait = int(std::lround((std::max)(1.f, 6.f - skill_tree::fx(me, FxRegenDelay)) * 1000.f));
    const float top = me.maxHP();
    if (regen > 0.f && b.quietMs >= wait && e.hp < top) e.hp = (std::min)(top, e.hp + top * regen * float(ms) * .001f);
    b.lastHp = e.hp;
    // Stamina: a cheaper dash or roll gives part of its cost back as it starts; a landed parry more breath.
    const float spent = b.lastStamina - me.m_stamina;
    // 2.2.19: a dash or a roll in a fight is Combat practice (a dodge); a landed parry more, and Vanguard and
    // Counter Stance take time off every recovery.
    const bool fighting = b.combatMs < 8000;
    if (me.m_moves.dashAt != b.lastDashAt) {
        if (spent > combat_moves::DashStamina * .7f)
            me.m_stamina = (std::min)(1.f, me.m_stamina + combat_moves::DashStamina * std::clamp(skill_tree::fx(me, FxDashCost), 0.f, .8f));
        if (fighting) practice(me, PracticeCombat, pace::Dodge);
        b.lastDashAt = me.m_moves.dashAt;
    }
    if (e.rollTime > b.lastRollTime + 100 && spent > combat_moves::RollStamina * .7f) {
        me.m_stamina = (std::min)(1.f, me.m_stamina + combat_moves::RollStamina * std::clamp(skill_tree::fx(me, FxRollCost), 0.f, .8f));
        if (fighting) practice(me, PracticeCombat, pace::Dodge);
    }
    b.lastRollTime = e.rollTime;
    if (me.m_moves.parriedAt != b.lastParriedAt) {
        const float more = skill_tree::fx(me, FxParryStamina);
        if (more > 0.f) {
            me.m_stamina = (std::min)(1.f, me.m_stamina + .15f * more);
            e.mp = (std::min)(1.f, e.mp + .05f * more);
        }
        practice(me, PracticeCombat, pace::Parry);
        b.combatMs = 0;
        if (const int refresh = int(skill_tree::fx(me, FxParryRefresh)))
            for (auto &cd : me.m_skillCooldowns)
                if (!ultimateAbility(cd.first)) cd.second = (std::max)(0, cd.second - refresh); // 2.2.222: an ultimate keeps its own
        b.lastParriedAt = me.m_moves.parriedAt;
    }
    b.lastStamina = me.m_stamina;
    // The map charts further, and a newly charted zone is worth experience.
    b.chartMs += ms;
    if (b.chartMs >= 500) {
        b.chartMs = 0;
        const int radius = (std::min)(3, int(std::lround(skill_tree::fx(me, FxMapRadius))));
        const bool surface = town_depths::canChartSurface(g.m_world, e.position);
        if (radius > 0 && surface) {
            const int zx = int(e.position[0]) / BlocksPerZone, zy = int(e.position[1]) / BlocksPerZone;
            for (int dx = -radius; dx <= radius; ++dx)
                for (int dy = -radius; dy <= radius; ++dy) g.m_worldMap.discover(zx + dx, zy + dy);
        }
        const int charted = g.m_worldMap.getDiscovered();
        const float worth = skill_tree::fx(me, FxDiscoverXp);
        if (b.chartCount >= 0 && charted > b.chartCount && charted - b.chartCount <= 60 && worth > 0.f && surface) {
            const bool capped = g.m_world.m_livingGeography && e.level >= me.m_playerData->explorationCap();
            // 2.2.19: x .4, the experience pace of every source (KillExperience.h kill_xp::Pace; notes2219\rosters.md).
            // 2.2.20: x .2 (kill_xp::Pace), times the world's difficulty (kill_xp::worldPace).
            const int gain = int(std::lround(float(charted - b.chartCount) * worth * float(me.maxExperience()) * kill_xp::Pace * kill_xp::worldPace()));
            if (gain > 0 && !capped) {
                e.xp += gain;
                me.applyLevelUps(&g.m_world);
                // 2.2.222: the charted experience is told at most once in ten seconds, summed (it used to
                // float a "+N XP  charted" over the head on every new stretch of map, about twice a second).
                static int unshown = 0;
                static unsigned long long toldAt = 0;
                unshown += gain;
                const unsigned long long nowMs = GetTickCount64();
                if (!toldAt || nowMs - toldAt >= 10000ull) {
                toldAt = nowMs;
                TextFX told;
                told.position = e.position;
                told.position[2] += Fixed(e.appearance.size[2] * .5f + 2.f);
                told.color = plasma::Vector<4, float>(.62f, .86f, 1.f, 1.f);
                told.rise = -40.f;
                told.duration = 1800;
                told.textFlags = 1 << plasma::TEXT_CENTER;
                told.age = 0;
                told.offsetX = 0.f;
                told.offsetY = 0.f;
                told.pixelSize = 18.f;
                told.text = L"+" + std::to_wstring(unshown) + L" XP";
                unshown = 0;
                if (g.m_textFx.size() >= 48) g.m_textFx.pop_front();
                g.m_textFx.push_back(told);
                }
            }
        }
        // 2.2.19: newly charted land is Exploration practice (a map's sweep of many zones counts less a zone).
        if (b.chartCount >= 0 && charted > b.chartCount) {
            const int fresh = (std::min)(400, charted - b.chartCount);
            practice(me, PracticeExplore, pace::Zone * float((std::min)(fresh, pace::ChartedFull)) + pace::ZoneMore * float((std::max)(0, fresh - pace::ChartedFull))); // 2.2.20: pace
        }
        b.chartCount = charted;
    }
    // Treasure sense: a closed, stocked chest near enough glints now and then.
    b.senseMs += ms;
    const float sense = skill_tree::fx(me, FxTreasureSense);
    if (sense > 0.f && b.senseMs >= 2600) {
        b.senseMs = 0;
        const int zx = int(e.position[0]) / BlocksPerZone, zy = int(e.position[1]) / BlocksPerZone;
        int shown = 0;
        g.m_world.enterRegions();
        for (int dx = -1; dx <= 1 && shown < 3; ++dx)
            for (int dy = -1; dy <= 1 && shown < 3; ++dy) {
                Zone *z = g.m_world.zone(zx + dx, zy + dy);
                if (!z) continue;
                for (const auto &o : z->m_objects) {
                    if (o.type != StaticObjectChest) continue;
                    bool stocked = o.active == StaticObjectStockedChest;
                    for (const auto &tab : o.inventory.m_inventoryTabs) if (!tab.empty()) stocked = true;
                    if (!stocked) continue;
                    const plasma::Vector<3, float> gap(o.position - e.position);
                    if (gap.squaredLength() > sense * sense) continue;
                    burst(&out, o.position + plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(1.2f)), 1.f, .86f, .36f, 10, .5f, .12f, 2.5f);
                    if (++shown >= 3) break;
                }
            }
        g.m_world.leaveRegions();
    }
}

bool holdsPointer(GameController &g) { return g.m_skillsOpen && (view().dragging || view().dragNode); }

bool wheel(GameController &g, int delta)
{
    if (!g.m_skillsOpen || !replaces(g)) return false;
    View &v = view();
    if (!inside(g, v.box) && !inside(g,v.canvas)) return false;
    v.focused=0;
    if (!ui_style::vanilla() && inside(g, v.canvas)) {
        const float before = v.zoom;
        v.zoom = std::clamp(v.zoom * (delta > 0 ? 1.1f : 1.f / 1.1f), .6f, 1.6f);
        // Zoom about the pointer: the point under it stays put.
        const auto p = g.m_engine->getPointer();
        const float cx = v.canvas.cx() + v.panX, cy = v.canvas.y + v.panY;
        const float f = v.zoom / before;
        v.panX = (p[0] - (p[0] - cx) * f) - v.canvas.cx();
        v.panY = (p[1] - (p[1] - cy) * f) - v.canvas.y;
    }
    return true;
}

void stageRank(GameController &g,const Node &choice,bool left);
void release(GameController &g, int button)
{
    if (button != plasma::MOUSE_BUTTON_LEFT) return;
    View &v = view();
    v.dragging = false;
    // 2.2.19: an ability dragged from the tree onto a key goes on that key.
    if (v.dragNode && v.dragLive && g.m_skillsOpen && g.m_player && g.m_player->m_playerData) {
        for (int s = 0; s < SlotCount; ++s)
            if (inside(g, v.keyRects[s])) {
                const Node *n = node(v.dragNode);
                if (!n) break;
                if (v.dragSlot>=0) {
                    auto &me=*g.m_player;
                    int current[SlotCount]; keys(me,current);
                    const Node *known[96];
                    int count=knownActives(me,known,96), other=0xffff;
                    for(int i=0;i<count;++i)
                        if(activeAbility(*known[i])==current[s]) other=known[i]->id;
                    if(s==v.dragSlot || current[v.dragSlot]!=activeAbility(*n)) break;
                    if(!saveLesson(g,[&]{ place(me,v.dragSlot,other); place(me,s,n->id); })) break;
                } else if (!assignAbility(g,s,n->id)) break;
                g.playSound(SoundMenuSelect);
                say(std::wstring(n->name) + L" is on ability key " + keyName(s) + L".");
                break;
            }
    } else if (v.dragNode && !v.dragLive && g.m_skillsOpen) {
        if (v.dragSlot>=0) v.picking=v.dragSlot;
        else for (const auto &h : v.nodes) {
            if (h.id == v.dragNode && inside(g,h.r)) {
                if (const Node *n=node(h.id)) stageRank(g,*n,true);
                break;
            }
        }
    }
    v.dragSlot=-1;
    v.dragNode = 0;
    v.dragLive = false;
}

void stageRank(GameController &g,const Node &choice,bool left) {
    auto &v=view();auto &me=*g.m_player;auto &b=me.m_playerData->skills;auto &e=me.m_entityData;
    const Node *n=&choice;
    if (left) {
        const Lock why = blocked(me, v.pending, *n);
        if (why == Open) {
            v.pending[n->id]++;
            g.playSound(SoundMenuSelect);
        } else {
            say(blockText(why));
            g.playSound(SoundHumanVoice01, e.position, .5f, 1.2f);
        }
    } else if (v.pending[n->id] > b.ranks[n->id]) {
        if (removable(me, v.pending, *n)) { v.pending[n->id]--; g.playSound(SoundMenuDropItem); }
        else say(L"Something learned this visit leans on it.");
    } else if (v.pending[n->id] > 0) say(L"A class master can unlearn what is already learned.");
}
void keyUp(unsigned char key) {
    if(view().rankKey==key)view().rankKey=0;
}

bool key(GameController &g, unsigned char key)
{
    if (!g.m_skillsOpen || !replaces(g)) return false;
    if (g.m_chatWidget && g.m_chatWidget->m_typeboxActive) return false;
    View &v = view();
    Creature &me = *g.m_player;
    if (key == VK_ESCAPE) {
        if (v.picking >= 0 || v.dragNode) { v.picking = -1; v.dragNode = 0; v.dragLive = false; return true; }
        g.m_skillsOpen = false;
        return true;
    }
    if (v.picking>=0 && (key==VK_RETURN || key==VK_BACK || key==VK_TAB || key==VK_UP || key==VK_DOWN))return true;
    if (key==VK_UP || key==VK_DOWN || key==VK_TAB) {
        const bool back=key==VK_UP || (key==VK_TAB && (GetKeyState(VK_SHIFT)&0x8000));
        v.focused=book_nav::next(me.m_entityData.classType,v.tab,v.focused?v.focused:v.hovered,back);
        const auto pointer=g.m_engine->getPointer();v.focusMouseX=pointer[0];v.focusMouseY=pointer[1];
        return true;
    }
    if (v.focused && (key==VK_RETURN || key==VK_BACK)) {
        if(!v.rankKey) {
            v.rankKey=key;
            if(const Node *n=node(v.focused))stageRank(g,*n,key==VK_RETURN);
        }
        return true;
    }
    if (v.focused || v.hovered) {
        const Node *n=node(v.focused?v.focused:v.hovered);
        if(n && n->kind==KindActive && v.pending[n->id]>0 && belongs(*n,me.m_entityData.classType,me.m_entityData.specialization)) {
            for(int slot=0;slot<SlotCount;++slot) {
                if(key!=controls::binding(abilityBinding(slot))) continue;
                if (!assignAbility(g,slot,n->id)) return true;
                g.playSound(SoundMenuSelect);
                say(std::wstring(n->name)+L" is on "+keyName(slot)+L".");
                return true;
            }
        }
    }
    if (key == VK_LEFT || key == VK_RIGHT) {
        v.tab = nextTab(me, v.tab, key == VK_LEFT ? -1 : 1);
        if(v.focused)v.focused=book_nav::next(me.m_entityData.classType,v.tab,0,false);
        v.hovered=0;v.confirm=0;
        v.panX = v.panY = 0.f;
        v.picking = -1;
        g.playSound(SoundMenuTab);
        return true;
    }
    return false;
}

bool click(GameController &g, int button)
{
    if (!g.m_skillsOpen || !replaces(g)) return false;
    View &v = view();
    if (!inside(g, v.box) && !inside(g,v.canvas) && !(v.picking>=0 && inside(g,v.picker))) return false;
    v.focused=0;
    Creature &me = *g.m_player;
    Book &b = me.m_playerData->skills;
    auto &e = me.m_entityData;
    const bool left = button == plasma::MOUSE_BUTTON_LEFT, right = button == plasma::MOUSE_BUTTON_RIGHT;
    if (!left && !right) return true;
    const unsigned long long now = GetTickCount64();
    if (v.confirm && now - v.confirmAt > 4000) v.confirm = 0;
    // 2.2.19 the loadout picker: choose what goes on the key (or leave it filling itself, or empty).
    if (v.picking >= 0) {
        const int slot = v.picking;
        auto put = [&](int nodeId, const std::wstring &said) {
            if (!assignAbility(g,slot,nodeId)) return;
            g.playSound(SoundMenuSelect);
            say(said);
            v.picking = -1;
        };
        if (left) {
            for (const auto &h : v.picks)
                if (inside(g, h.r)) {
                    if (const Node *n = node(h.id)) put(n->id, std::wstring(n->name) + L" is on ability key " + keyName(slot) + L".");
                    return true;
                }
            if (inside(g, v.pickAuto)) { put(0, L"Key " + keyName(slot) + L" fills itself with your next learned ability."); return true; }
            if (inside(g, v.pickClear)) { put(0xffff, L"Key " + keyName(slot) + L" is left empty."); return true; }
        }
        const bool onPicker = inside(g, v.picker);
        v.picking = -1;
        if (onPicker) return true;
    }
    // Tabs.
    for (int i = 0; i < TreeCount; ++i)
        if (left && inside(g, v.tabs[i])) {
            if (v.tab != i) { v.tab = i; v.panX = v.panY = 0.f; v.confirm = 0; g.playSound(SoundMenuTab); }
            return true;
        }
    // The notice's OK.
    if (left && b.notice && inside(g, v.ok)) {
        if (!saveLesson(g,[&] { b.notice=false; })) return true;
        g.playSound(SoundMenuSelect);
        return true;
    }
    if(left) for(int kit=0;kit<2;++kit) if(inside(g,v.kits[kit])) {
        if(bool(kit)==b.secondSet) return true;
        if(!canChangeSet(me)) { say(L"Catch your breath before changing sets."); return true; }
        if (!saveLesson(g,[&] { exchangeSets(b); })) return true;
        v.picking=-1;v.dragNode=0;v.dragLive=false;
        g.playSound(SoundMenuSelect);
        return true;
    }
    // Ability keys (2.2.19 the loadout): left opens the key's picker, right leaves the key empty.
    for (int s = 0; s < SlotCount; ++s)
        if (inside(g, v.keyRects[s])) {
            if (right) {
                if (!saveLesson(g,[&] { b.slots[s]=0xffff; })) return true;
                g.playSound(SoundMenuDropItem);
                say(L"Key " + keyName(s) + L" is left empty.");
            } else {
                int current[SlotCount]; keys(me,current);
                const Node *known[96];
                const int count=knownActives(me,known,96);
                for (int i=0;i<count;++i) if(activeAbility(*known[i])==current[s]) {
                    auto p=g.m_engine->getPointer();
                    v.pressX=p[0]; v.pressY=p[1]; v.dragSlot=s;
                    v.dragNode=known[i]->id; v.dragLive=false; break;
                }
                if(!v.dragNode) v.picking=s;
                g.playSound(SoundMenuSelect);
            }
            return true;
        }
    // Nodes.
    for (const auto &h : v.nodes) {
        if (!inside(g, h.r)) continue;
        const Node *n = node(h.id);
        if (!n) return true;
        // A learned ability: pressed to be dragged onto a key (a click without a drag trains the next rank).
        if (left && n->kind == KindActive && v.pending[n->id] > 0 && belongs(*n, e.classType, e.specialization)) {
            const auto p = g.m_engine->getPointer();
            v.dragSlot=-1; v.dragNode = n->id;
            v.dragLive = false;
            v.pressX = p[0];
            v.pressY = p[1];
            return true;
        }
        stageRank(g,*n,left);
        return true;
    }
    if (!left) return true;
    const bool master = g.isClassMasterNearby();
    if (inside(g, v.learn) && changed(b)) { commit(g, false); return true; }
    if (inside(g, v.undo) && changed(b)) { v.pending = b.ranks; g.playSound(SoundMenuDropItem); say(L"This visit's ranks were taken back."); return true; }
    if (inside(g, v.close)) { g.m_skillsOpen = false; return true; }
    auto confirmPrice = [&](int cost, int which, const std::wstring &what) {
        if (cost > 0 && !master) { say(L"A class master or a mentor of your calling can do that."); return false; }
        if (cost > me.m_inventory.m_copperBalance) { say(L"Not enough money."); return false; }
        if (v.confirm != which || v.confirmedCost != cost) { v.confirm = which; v.confirmedCost = cost; v.confirmAt = now; say(what); return false; }
        v.confirm = 0;
        return true;
    };
    if (inside(g, v.resetTree)) {
        const int tree = treeOf(v.tab);
        const int points = treeSpent(b.ranks, tree, e.classType, e.specialization);
        if (!points) { say(L"Nothing in this tree to unlearn."); return true; }
        const int cost = unlearnCost(me, points);
        if (confirmPrice(cost, 1, L"Click again to unlearn this tree.")) {
            if (!saveLesson(g,[&] {
                me.m_inventory.m_copperBalance -= cost;
                unlearn(me, tree);
                ++b.respecs;
            })) return true;
            v.pending = b.ranks;
            g.playSound(SoundDisenchant2, e.position, 1.f, 1.f);
            say(L"Unlearned. " + std::to_wstring(points) + L" points are free again.");
        }
        return true;
    }
    if (inside(g, v.resetAll)) {
        const int points = pointsSpent(b.ranks, e.classType, e.specialization);
        if (!points) { say(L"Nothing learned yet."); return true; }
        const int cost = unlearnCost(me, points);
        if (confirmPrice(cost, 2, L"Click again to unlearn every tree.")) {
            if (!saveLesson(g,[&] {
                me.m_inventory.m_copperBalance -= cost;
                unlearn(me);
                ++b.respecs;
            })) return true;
            v.pending = b.ranks;
            g.playSound(SoundDisenchant2, e.position, 1.f, 1.f);
            say(L"Every point is free again.");
        }
        return true;
    }
    if (inside(g, v.choose)) {
        const int spec = specOfTab(v.tab);
        if (spec < 0 || spec == e.specialization) return true;
        const int cost = specializationCost(me);
        if (confirmPrice(cost, 3, std::wstring(L"Click again to become a ") + specName(e.classType, spec) + L".")) {
            if (!saveLesson(g,[&] {
                me.m_inventory.m_copperBalance -= cost;
                if (e.specialization < specCount(e.classType)) unlearn(me,TreeSpecA + e.specialization);
                e.specialization = (unsigned char)spec;
                cleanAbilitySets(b);
                for (auto *layout : {&b.slots,&b.reserveSlots})
                    for (auto &id : *layout) {
                        const auto *assigned = id && id != 0xffff ? node(id) : nullptr;
                        if (assigned && !belongs(*assigned,e.classType,spec)) id=0;
                    }
                b.touch();
                ensure(me);
            })) return true;
            v.pending = b.ranks;
            g.playSound(SoundLevelUp2, e.position, 1.f, 1.f);
            say(std::wstring(L"You are a ") + specName(e.classType, spec) + L" now.");
        }
        return true;
    }
    // A press on the trees' open ground starts a drag.
    if (!ui_style::vanilla() && inside(g, v.canvas)) {
        v.dragging = true;
        v.dragMoved = false;
        const auto p = g.m_engine->getPointer();
        v.lastX = p[0];
        v.lastY = p[1];
    }
    return true;
}

#include "AlphaSkillPages.inl"

void draw(GameController &g)
{
    if (!g.m_skillsOpen || !replaces(g) || !g.m_engine) return;
    Creature &me = *g.m_player;
    Book &b = me.m_playerData->skills;
    auto &e = me.m_entityData;
    ensure(me);
    View &v = view();
    if (!v.wasOpen) { opened(g); v.wasOpen = true; }
    const unsigned long long now = GetTickCount64();
    if (v.confirm && now - v.confirmAt > 4000) v.confirm = 0;
    auto &st = skin::state();
    const float keepAlpha = st.alpha, keepK = st.k;
    skin::useEngine(g.m_engine);
    const bool alpha=ui_style::vanilla();
    const auto &sheet=st.alphaBook;
    if(alpha) st.k=sheet.k;
    const float k = st.k;
    const auto pointer = g.m_engine->getPointer();
    if(v.focused && (std::abs(pointer[0]-v.focusMouseX)>2.f || std::abs(pointer[1]-v.focusMouseY)>2.f))v.focused=0;
    // Drag panning.
    // (The press went to the book, not the engine, so the release() hook ends it.)
    if (v.dragging) {
        v.panX += pointer[0] - v.lastX;
        v.panY += pointer[1] - v.lastY;
        v.lastX = pointer[0];
        v.lastY = pointer[1];
    }
    // ---- layout ----
    const float W = (std::min)(1020.f * k, float(g.m_windowWidth) - 24.f);
    const float H = (std::min)(680.f * k, float(g.m_windowHeight) - 24.f);
    const float x = std::floor((float(g.m_windowWidth) - W) * .5f), y = std::floor((float(g.m_windowHeight) - H) * .5f);
    v.box = skin::Rect{x, y, W, H};
    const float pad = 14.f * k, headerH = 52.f * k, footH = 78.f * k, railW = (std::min)(200.f * k, W * .24f);
    const skin::Rect rail{x + pad, y + headerH + 10.f * k, railW, H - headerH - footH - 20.f * k};
    v.canvas = skin::Rect{rail.r() + 10.f * k, rail.y, x + W - pad - rail.r() - 10.f * k, rail.h};
    const int cls = e.classType, spec = e.specialization;
    if (!tabShown(me, v.tab)) v.tab = TreeClass;
    const int tree = treeOf(v.tab);
    const int tabSpec = specOfTab(v.tab);
    const bool otherSpec = tabSpec >= 0 && tabSpec != spec;
    // 2.2.19: the pool of the tree shown (the class trees share the level points; a general tree has its own).
    const bool generalTab = general(tree);
    const int earned = generalTab ? generalEarned(me, tree) : classEarned(me);
    const int spentNow = generalTab ? treeSpent(v.pending, tree, cls, spec) : classSpent(v.pending, cls, spec);
    const int available = earned - spentNow;
    // A learned ability pressed in the tree becomes a drag once the pointer moves.
    if (v.dragNode && !v.dragLive && std::fabs(pointer[0] - v.pressX) + std::fabs(pointer[1] - v.pressY) > 6.f) v.dragLive = true;
    auto label = [&](const skin::Rect &r, const std::wstring &t, bool on) {
        skin::text(t, r.cx(), r.y + r.h * .5f + 4.f * k, skin::fitSize(t,9.f,r.w-8.f*k), on ? skin::pal::ink : skin::rgba(.55f, .60f, .68f), 1, true, 2.f);
    };
    const Node *hoveredNode = nullptr;
    skin::Rect focusRect;
    if (alpha) {
        drawAlphaBook(g, me, b, v, sheet, hoveredNode, focusRect);
    } else {
    // ---- card, banner ----
    skin::card(v.box, 0, 4);
    const float bw = float(skin::kr(1.5f));
    const float titleX = pixel_art::banner(skin::Rect{x + bw, y + bw, W - 2 * bw, headerH - bw},
                                           toneColor(treeTone(TreeClass, cls), 1, .86f), pixel_art::Scroll);
    // Rail.
    skin::rounded(rail, skin::kr(4), skin::rgba(.04f, .05f, .08f, .45f));
    int tabsShown = 0;
    for (int i = 0; i < TreeCount; ++i) if (tabShown(me, i)) ++tabsShown;
    const float tabH = (std::min)(38.f * k, (rail.h - 44.f * k) / float((std::max)(1, tabsShown)));
    float ty = rail.y + 20.f * k;
    v.hoveredTab = -1;
    for (int i = 0; i < TreeCount; ++i) {
        if (!tabShown(me, i)) { v.tabs[i] = skin::Rect{}; continue; }
        if (i == TreeSurvival) ty += 18.f * k;
        const skin::Rect r{rail.x + 4.f * k, ty, rail.w - 8.f * k, tabH - 4.f * k};
        v.tabs[i] = r;
        const bool over = inside(g, r), sel = v.tab == i;
        if (over) v.hoveredTab = i;
        skin::button(r, over || sel, false, false);
        if (sel) skin::fill(r.x + 3.f * k, r.y + 5.f * k, float(skin::kr(3)), r.h - 10.f * k, toneColor(treeTone(i, cls), 0));
        ty += tabH;
    }
    // Canvas ground.
    skin::rounded(v.canvas, skin::kr(5), skin::rgba(.03f, .04f, .07f, .52f), skin::rgba(.05f, .06f, .10f, .40f));
    skin::outline(v.canvas, skin::kr(5), skin::rgba(.45f, .55f, .70f, .25f));
    skin::flush(true, true);
    // Rail texts and icons.
    skin::text(L"CLASS", rail.x + 8.f * k, rail.y + 13.f * k, 8.f, skin::pal::label, 0, true, 2.f);
    skin::text(L"CHARACTER", rail.x + 8.f * k, v.tabs[TreeSurvival].y - 6.f * k, 8.f, skin::pal::label, 0, true, 2.f);
    for (int i = 0; i < TreeCount; ++i) {
        const skin::Rect &r = v.tabs[i];
        if (!r.ok()) continue;
        const float is = r.h - 10.f * k;
        const int ts = specOfTab(i);
        auto *image = icon(g, treeGlyph(i, cls), treeTone(i, cls));
        skin::image(image, r.x + 9.f * k, r.y + 5.f * k, is, is, 1.f);
        const bool dim = ts >= 0 && ts != spec;
        const std::wstring name = treeName(i, cls);
        skin::text(name, r.x + 14.f * k + is, r.y + r.h * .5f + 4.f * k, skin::fitSize(name,9.f,r.w-is-54.f*k), dim ? skin::rgba(.62f, .66f, .74f) : skin::pal::ink, 0, true, 2.f);
        const int pts = dim ? 0 : treeSpent(v.pending, i, cls, spec);
        // 2.2.19: a general tree with a point to spend shows it ("+2"); its practice fills a thin bar below.
        const int spare = general(i) ? generalEarned(me, i) - pts : 0;
        if (spare > 0) skin::text(L"+" + std::to_wstring(spare), r.r() - 8.f * k, r.y + r.h * .5f + 4.f * k, 9.f, skin::rgba(.62f, .88f, 1.f), 2, true, 2.f);
        else if (pts > 0) skin::text(std::to_wstring(pts), r.r() - 8.f * k, r.y + r.h * .5f + 4.f * k, 9.f, skin::pal::gold, 2, true, 2.f);
        else if (dim) skin::text(L"-", r.r() - 8.f * k, r.y + r.h * .5f + 4.f * k, 9.f, skin::pal::muted, 2, true, 2.f);
    }
    for (int i = TreeSurvival; i <= TreeCombat; ++i) {
        const skin::Rect &r = v.tabs[i];
        if (!r.ok()) continue;
        const float share = practiceProgress(b.xp[i - TreeSurvival]);
        const float bx0 = r.x + 14.f * k + (r.h - 10.f * k), bwid = r.r() - 10.f * k - bx0;
        skin::fill(bx0, r.b() - 5.f * k, bwid, (std::max)(1.f, 2.f * k), skin::rgba(.10f, .12f, .18f, .8f));
        if (share > 0.f) skin::fill(bx0, r.b() - 5.f * k, std::floor(bwid * share), (std::max)(1.f, 2.f * k), toneColor(treeTone(i, cls), 2, .9f));
    }
    // ---- the tree ----
    const float z = v.zoom;
    // At zoom 1 the whole tree fits the canvas (seven tiers and the keystones below them; 2.2.222: a class or
    // specialization tree's eighth, the ultimate, below those).
    const int rows = tierRows(tree);
    const float fitY = (std::min)(70.f*k, (v.canvas.h - (b.notice || otherSpec ? 100.f : 70.f)*k) / (float(rows) - .35f));
    const float sx = (std::min)(104.f * k, v.canvas.w / 5.4f) * z, sy = fitY * z, s = 44.f * k * (fitY / (70.f * k)) * z;
    const float labelW = 70.f * k;
    const float gridW = 4.f * sx;
    const float span = float(rows - 1) * sy + s + 60.f * k * z;
    if(const Node *n=node(v.focused)) {
        const float cx=v.canvas.x+labelW+(v.canvas.w-labelW-gridW)*.5f+v.panX+n->col*sx;
        const float cy=v.canvas.y+34.f*k*z+v.panY+(b.notice || otherSpec?30.f*k:0.f)+n->row*sy+s*.5f;
        v.panX+=book_nav::reveal(cx,s*.6f+3.f,v.canvas.x+3.f,v.canvas.r()-3.f);
        v.panY+=book_nav::reveal(cy,s*.6f+3.f,v.canvas.y+3.f,v.canvas.b()-3.f);
    }
    // Keep the grid in reach.
    v.panX = std::clamp(v.panX, -v.canvas.w * .5f, v.canvas.w * .5f);
    v.panY = std::clamp(v.panY, (std::min)(0.f, v.canvas.h - span) - 40.f * k, 60.f * k);
    const float x0 = std::floor(v.canvas.x + labelW + (v.canvas.w - labelW - gridW) * .5f + v.panX);
    const float y0 = std::floor(v.canvas.y + 34.f * k * z + v.panY + (b.notice || otherSpec ? 30.f * k : 0.f));
    auto centre = [&](const Node &n, float &cx, float &cy) { cx = x0 + float(n.col) * sx; cy = y0 + float(n.row) * sy + s * .5f; };
    auto within = [&](const skin::Rect &r) { return r.x >= v.canvas.x + 2 && r.y >= v.canvas.y + 2 && r.r() <= v.canvas.r() - 2 && r.b() <= v.canvas.b() - 2; };
    int count = 0;
    const Node *all = catalog(count);
    // Tier rows.
    for (int row = 0; row < rows; ++row) {
        const float ry = y0 + float(row) * sy + s * .5f;
        if (ry < v.canvas.y + 8.f * k || ry > v.canvas.b() - 8.f * k) continue;
        const bool open = otherSpec ? false : treeSpent(v.pending, tree, cls, spec, row) >= tierNeed(tree, row) && (generalTab || e.level >= tierLevel(row));
        if (row > 0) {
            const float ly = ry - sy * .5f;
            if (ly > v.canvas.y + 4.f * k) skin::divider(v.canvas.x + 10.f * k, ly, v.canvas.w - 20.f * k, skin::rgba(.45f, .55f, .70f, open ? .22f : .12f));
        }
    }
    // Lines.
    const float lt = (std::max)(2.f, std::floor(3.f * k * z));
    for (int i = 0; i < count; ++i) {
        const Node &n = all[i];
        if (n.tree != tree || !shown(n, cls) || !n.need) continue;
        const Node *p = node(n.need);
        if (!p) continue;
        float pcx, pcy, ccx, ccy;
        centre(*p, pcx, pcy);
        centre(n, ccx, ccy);
        const skin::Rect pr{pcx - s * .5f, pcy - s * .5f, s, s}, cr{ccx - s * .5f, ccy - s * .5f, s, s};
        if (!within(pr) || !within(cr)) continue;
        const bool lit = !otherSpec && v.pending[p->id] >= needed(n);
        const bool learned = !otherSpec && v.pending[n.id] > 0;
        const skin::Color dark = skin::rgba(0, 0, 0, .55f);
        const skin::Color c = learned ? toneColor(n.tone, 2, .95f) : lit ? toneColor(n.tone, 0, .75f) : skin::rgba(.45f, .50f, .58f, .35f);
        elbow(pcx + 1.f, pcy + s * .5f + 1.f, ccx + 1.f, ccy - s * .5f + 1.f, lt + 2.f, dark);
        elbow(pcx, pcy + s * .5f, ccx, ccy - s * .5f, lt, c);
    }
    // Nodes.
    v.nodes.clear();
    v.hovered = 0;
    struct Drawn { const Node *n; skin::Rect r; float alpha; };
    std::vector<Drawn> icons;
    std::vector<std::pair<skin::Rect, std::wstring>> badges;
    for (int i = 0; i < count; ++i) {
        const Node &n = all[i];
        if (n.tree != tree || !shown(n, cls)) continue;
        float cx, cy;
        centre(n, cx, cy);
        float size = s;
        if (n.kind == KindUpgrade) size = s * .84f;
        if (n.kind == KindKeystone) size = s * 1.12f;
        const bool ultimateHere = ultimateNode(n); // 2.2.222: the ultimate, larger, in a gold double frame
        if (ultimateHere) size = s * 1.24f;
        const skin::Rect q{std::floor(cx - size * .5f), std::floor(cy - size * .5f), std::floor(size), std::floor(size)};
        if (!within(q)) continue;
        v.nodes.push_back(Hit{q, n.id});
        const int rank = otherSpec ? 0 : v.pending[n.id];
        const int committed = otherSpec ? 0 : b.ranks[n.id];
        const Lock why = blocked(me, v.pending, n);
        const bool open = why == Open;
        const bool over = (v.focused?v.focused==n.id:inside(g, q)) && !v.dragging;
        if(v.focused==n.id)focusRect=q;
        if (over) { v.hovered = n.id; hoveredNode = &n; }
        {
            const int r = skin::kr(n.kind == KindKeystone ? 8 : n.kind == KindActive ? 7 : 5);
            // The plate: the tree's colour once learned, a quiet pulse while it can be learned.
            skin::Color rim = rank > 0 ? (rank >= n.ranks ? skin::pal::gold : toneColor(n.tone, 2)) :
                              open ? skin::mix(skin::rgba(.55f, .62f, .74f), skin::pal::accent, .35f + .35f * skin::pulse(3.f)) :
                                     skin::rgba(.28f, .31f, .38f);
            if (over) rim = skin::rgba(.90f, .98f, 1.f);
            if (n.kind == KindKeystone) skin::rounded(skin::grow(q, 4.f * k), r + 3, skin::rgba(1.f, .84f, .40f, rank > 0 ? .55f : .22f));
            if (ultimateHere) {
                // A halo of the tree's own colour (a slow breath while it can be learned) inside a gold band.
                const float breath = rank > 0 ? .55f : open ? .30f + .25f * skin::pulse(1.6f) : .14f;
                skin::rounded(skin::grow(q, 7.f * k), r + 6, toneColor(n.tone, 0, breath));
                skin::rounded(skin::grow(q, 4.f * k), r + 3, skin::rgba(1.f, .84f, .40f, rank > 0 ? .85f : .40f));
            }
            skin::rounded(skin::grow(q, 1.f), r + 1, skin::alpha(skin::pal::edge, .95f));
            skin::rounded(q, r, rim);
            const skin::Rect in = skin::inset(q, float(skin::kr(2)));
            const skin::Color fillTop = rank > 0 ? skin::mix(toneColor(n.tone, 1, .96f), skin::rgba(.05f, .06f, .09f, .96f), .45f) : skin::rgba(.07f, .08f, .11f, .94f);
            const skin::Color fillLow = rank > 0 ? skin::mix(toneColor(n.tone, 1, .96f), skin::rgba(.02f, .03f, .05f, .96f), .70f) : skin::rgba(.04f, .05f, .07f, .94f);
            skin::rounded(in, (std::max)(1, r - 2), fillTop, fillLow);
            if (n.kind == KindActive) skin::outline(skin::inset(q, float(skin::kr(3))), (std::max)(1, r - 3), skin::rgba(1.f, .84f, .40f, rank > 0 ? .85f : .35f));
            if (rank > committed) skin::rounded(in, (std::max)(1, r - 2), skin::rgba(.45f, .90f, 1.f, .16f), skin::rgba(.45f, .90f, 1.f, .05f));
        }
        if (n.kind == KindUpgrade) {
            const float t = std::floor(7.f * k * z);
            skin::fill(q.x - 2.f * k, q.y - 2.f * k, t + 4.f * k, t + 4.f * k, skin::alpha(skin::pal::edge, .9f));
            skin::fill(q.x, q.y + t * .5f - 1.f * k, t, 2.f * k, toneColor(n.tone, 2));
            skin::fill(q.x + t * .5f - 1.f * k, q.y, 2.f * k, t, toneColor(n.tone, 2));
        }
        const float ia = rank > 0 ? 1.f : open ? .85f : .38f;
        const float pad2 = std::floor(size * .16f);
        icons.push_back(Drawn{&n, skin::Rect{q.x + pad2, q.y + pad2, q.w - 2.f * pad2, q.h - 2.f * pad2}, ia});
        if (n.ranks > 1 || rank > 0) {
            const std::wstring t = std::to_wstring(rank);
            const float bwid = skin::textWidth(t, 7.f) + 6.f * k, bh = 11.f * k;
            const skin::Rect br{q.r() - bwid + 3.f * k, q.b() - bh + 3.f * k, bwid, bh};
            skin::rounded(br, skin::kr(3), skin::rgba(.02f, .03f, .05f, .92f));
            skin::outline(br, skin::kr(3), rank >= n.ranks ? skin::pal::gold : skin::rgba(.55f, .62f, .74f, .7f));
            badges.push_back({br, t});
        }
    }
    // The notice for a returned book, or the other specialization's note.
    v.ok = skin::Rect{};
    v.choose = skin::Rect{};
    skin::Rect strip{v.canvas.x + 8.f * k, v.canvas.y + 8.f * k, v.canvas.w - 16.f * k, 26.f * k};
    if (b.notice) {
        skin::rounded(strip, skin::kr(4), skin::rgba(.30f, .22f, .08f, .80f), skin::rgba(.22f, .16f, .06f, .80f));
        skin::outline(strip, skin::kr(4), skin::rgba(1.f, .84f, .40f, .65f));
        v.ok = skin::Rect{strip.r() - 64.f * k, strip.y + 3.f * k, 58.f * k, strip.h - 6.f * k};
        skin::button(v.ok, inside(g, v.ok), false, true);
    } else if (otherSpec) {
        skin::rounded(strip, skin::kr(4), skin::rgba(.10f, .12f, .18f, .82f));
        skin::outline(strip, skin::kr(4), skin::rgba(.55f, .65f, .80f, .45f));
        v.choose = skin::Rect{strip.r() - 210.f * k, strip.y + 3.f * k, 204.f * k, strip.h - 6.f * k};
        skin::button(v.choose, inside(g, v.choose) || v.confirm == 3, false, v.confirm == 3);
    }
    // ---- foot: ability keys and actions ----
    const float footY = y + H - footH;
    skin::divider(x + pad, footY - 2.f * k, W - 2 * pad);
    const float well = 40.f * k;
    int keysNow[SlotCount];
    keys(me, keysNow);
    for (int sIdx = 0; sIdx < SlotCount; ++sIdx) {
        const skin::Rect r{x + pad + 4.f * k + float(sIdx) * (well + 10.f * k), footY + 26.f * k, well, well};
        v.keyRects[sIdx] = r;
        // 2.2.19: the key a drag would land on, and the key whose picker is open, are lit.
        const bool target = (v.dragLive && inside(g, r)) || v.picking == sIdx;
        skin::well(r, inside(g, r) || target, 0, keysNow[sIdx] == AbilityNone);
        if (target) skin::outline(skin::grow(r, 2.f * k), skin::kr(4), skin::rgba(1.f, .84f, .40f, .9f));
    }
    for(int kit=0;kit<2;++kit) {
        const skin::Rect r{x+pad+4.f*k+kit*74.f*k,footY+3.f*k,70.f*k,19.f*k};
        v.kits[kit]=r;
        skin::button(r,inside(g,r),false,kit==int(b.secondSet));
    }
    const float bh = 28.f * k, by = footY + 32.f * k;
    float bx = x + W - pad;
    auto slotButton = [&](skin::Rect &r, float w) { bx -= w; r = skin::Rect{bx, by, w, bh}; bx -= 8.f * k; };
    slotButton(v.close, 86.f * k);
    slotButton(v.resetAll, 128.f * k);
    slotButton(v.resetTree, 128.f * k);
    slotButton(v.undo, 86.f * k);
    slotButton(v.learn, 116.f * k);
    const bool pendingNow = changed(b);
    skin::button(v.close, inside(g, v.close), false, false);
    skin::button(v.resetAll, inside(g, v.resetAll) || v.confirm == 2, false, false);
    skin::button(v.resetTree, inside(g, v.resetTree) || v.confirm == 1, false, false);
    if (v.confirm == 1 || v.confirm == 2) skin::rounded(skin::inset(v.confirm == 1 ? v.resetTree : v.resetAll, 2.f * k), skin::kr(3), skin::rgba(.70f, .18f, .14f, .55f), skin::rgba(.50f, .10f, .08f, .55f));
    // 2.2.39: Undo and Learn press in under a held button and spring back (NovaSkin.h pressSpring).
    skin::button(v.undo, pendingNow && inside(g, v.undo), pendingNow && inside(g, v.undo) && skin::state().pressed, false);
    skin::button(v.learn, pendingNow && inside(g, v.learn), pendingNow && inside(g, v.learn) && skin::state().pressed, pendingNow);
    skin::flush(true, true);
    // ---- images and texts ----
    // 2.2.39: the hovered node's icon pops a little and wobbles once before it settles.
    for (const auto &d : icons) {
        const bool over = d.n == hoveredNode;
        const float held = skin::hoverFor(&v, int(d.n->id), over);
        auto *picture = nodeIcon(g, *d.n, tabSpec >= 0 ? tabSpec : spec);
        if (!over) { skin::image(picture, d.r.x, d.r.y, d.r.w, d.r.h, d.alpha); continue; }
        const float grow = 1.f + .10f * skin::wobblePop(held);
        skin::imageTilted(picture, d.r.cx(), d.r.cy(), d.r.w * grow, d.r.h * grow, skin::wobbleTilt(held), d.alpha);
    }
    for (const auto &bd : badges) skin::text(bd.second, bd.first.cx(), bd.first.b() - 3.f * k, 7.f, skin::pal::ink, 1, true, 1.5f);
    for (int sIdx = 0; sIdx < SlotCount; ++sIdx) {
        const skin::Rect &r = v.keyRects[sIdx];
        if (keysNow[sIdx] != AbilityNone)
            if (plasma::Texture *t = abilityTexture(g, keysNow[sIdx])) skin::image(t, r.x + 5.f * k, r.y + 5.f * k, r.w - 10.f * k, r.h - 10.f * k, 1.f);
        skin::text(keyName(sIdx), r.x + 4.f * k, r.y + 11.f * k, 8.f, skin::pal::gold, 0, true, 2.f);
    }
    for(int kit=0;kit<2;++kit) {
        const auto &r=v.kits[kit];
        skin::text(kit?L"Set II":L"Set I",r.cx(),r.cy()+3.f*k,8.f,
                   kit==int(b.secondSet)?skin::pal::gold:skin::pal::ink,1,true,1.5f);
    }
    const float hintX=v.keyRects[SlotCount-1].r()+10.f*k;
    if(v.learn.x-hintX>skin::textWidth(L"Click or drag to assign",8.f)+4.f*k) {
        skin::text(gamepad::hint(L"Click or drag to assign",L"A or hold A to assign"),hintX,footY+41.f*k,8.f,skin::pal::muted,0,true,2.f);
        skin::text(gamepad::hint(L"Tab to browse skills",L"RB to browse skills"),hintX,footY+55.f*k,8.f,skin::pal::muted,0,true,2.f);
    }

    const bool master = g.isClassMasterNearby();
    label(v.learn, pendingNow ? L"Learn (" + std::to_wstring(pointsSpent(v.pending, cls, spec) - pointsSpent(b.ranks, cls, spec)) + L")" : L"Learn", pendingNow);
    label(v.undo, L"Undo", pendingNow);
    label(v.resetTree, L"Unlearn tree", master);
    label(v.resetAll, L"Unlearn all", master);
    label(v.close, L"Close", true);
    // Costs under the unlearn buttons.
    {
        const int treePts = treeSpent(b.ranks, tree, cls, spec), allPts = pointsSpent(b.ranks, cls, spec);
        if (treePts) skin::coins(unlearnCost(me, treePts), v.resetTree.r() - 4.f * k, v.resetTree.b() + 12.f * k, 8.f, true);
        if (allPts) skin::coins(unlearnCost(me, allPts), v.resetAll.r() - 4.f * k, v.resetAll.b() + 12.f * k, 8.f, true);
        if (!master && (treePts || allPts))
            skin::text(L"at a class master", v.resetTree.x, by - 6.f * k, 8.f, skin::pal::muted, 0, true, 2.f);
    }
    // Banner texts.
    skin::text(L"Skills", titleX, y + 23.f * k, 13.f, skin::pal::ink, 0, true, 2.f);
    std::wstring sub = std::wstring(className(cls)) + L"  -  " + specName(cls, spec) + L"  -  Level " + std::to_wstring(e.level);
    if (g.m_world.m_livingGeography && me.m_playerData) sub += L" of " + std::to_wstring(me.m_playerData->explorationCap());
    skin::text(sub, titleX, y + 40.f * k, 9.f, skin::rgba(1.f, .90f, .66f), 0, true, 2.f);
    skin::text(std::to_wstring((std::max)(0, available)), x + W - pad - 4.f * k, y + 30.f * k, 18.f, available > 0 ? skin::pal::gold : skin::pal::muted, 2, true, 2.5f);
    const float numW = skin::textWidth(std::to_wstring((std::max)(0, available)), 18.f);
    // 2.2.19: whose points: the class trees' (by level) or this general tree's (by practice).
    if (generalTab) {
        const float share = practiceProgress(b.xp[tree - TreeSurvival]);
        skin::text(std::wstring(treeName(tree, cls)) + (available == 1 ? L" point to spend" : L" points to spend"), x + W - pad - numW - 12.f * k,
                   y + 24.f * k, 9.f, skin::pal::ink, 2, true, 2.f);
        skin::text(std::to_wstring(earned) + L" earned by practice  -  " + std::to_wstring(int(share * 100.f)) + L"% to the next",
                   x + W - pad - numW - 12.f * k, y + 38.f * k, 8.f, skin::rgba(.62f, .86f, 1.f), 2, true, 2.f);
    } else {
        skin::text(std::wstring(className(cls)) + (available == 1 ? L" point to spend" : L" points to spend"), x + W - pad - numW - 12.f * k,
                   y + 24.f * k, 9.f, skin::pal::ink, 2, true, 2.f);
        skin::text(std::to_wstring(earned) + L" earned   -   " + std::to_wstring(ClassPointsPerLevel) + L" per level gained",
                   x + W - pad - numW - 12.f * k, y + 38.f * k, 8.f, skin::pal::muted, 2, true, 2.f);
    }
    // Tier labels.
    for (int row = 0; row < rows; ++row) {
        const float ry = y0 + float(row) * sy + s * .5f;
        if (ry < v.canvas.y + 12.f * k || ry > v.canvas.b() - 12.f * k) continue;
        const bool open = !otherSpec && treeSpent(v.pending, tree, cls, spec, row) >= tierNeed(tree, row) && (generalTab || e.level >= tierLevel(row));
        const skin::Color c = open ? skin::pal::label : skin::rgba(.50f, .55f, .64f);
        // 2.2.222: the ultimate's tier is named in gold.
        if (row >= UltimateRow) skin::text(L"ULTIMATE", v.canvas.x + 12.f * k, ry - 1.f * k, 8.f, open ? skin::pal::gold : skin::rgba(.62f, .56f, .40f), 0, true, 2.f);
        else skin::text(L"TIER " + std::to_wstring(row + 1), v.canvas.x + 12.f * k, ry - 1.f * k, 8.f, c, 0, true, 2.f);
        if (row > 0)
            skin::text(std::to_wstring(tierNeed(tree, row)) + (generalTab ? std::wstring(L" pts") : L" pts  Lv " + std::to_wstring(tierLevel(row))), v.canvas.x + 12.f * k, ry + 11.f * k, 7.f,
                       open ? skin::pal::muted : skin::rgba(.45f, .50f, .58f), 0, true, 1.5f);
    }
    // Tree title in the canvas corner.
    {
        std::wstring t = treeName(tree, cls);
        const int pts = otherSpec ? 0 : treeSpent(v.pending, tree, cls, spec);
        skin::text(t, v.canvas.r() - 12.f * k, v.canvas.b() - 12.f * k, 11.f, toneColor(treeTone(tree, cls), 2, .85f), 2, true, 2.f);
        if (!otherSpec) skin::text(std::to_wstring(pts) + L" points in this tree", v.canvas.r() - 12.f * k, v.canvas.b() - 26.f * k, 8.f, skin::pal::muted, 2, true, 2.f);
    }
    if (b.notice) {
        const auto note = L"Class points returned. " + std::to_wstring((std::max)(0, classEarned(me) - classSpent(v.pending, cls, spec))) +
                          L" to spend. Character skills grow with practice.";
        skin::text(note, strip.x + 10.f*k, strip.y + 17.f*k, skin::fitSize(note,9.f,v.ok.x-strip.x-18.f*k),
                   skin::rgba(1.f,.92f,.70f), 0, true, 2.f);
        label(v.ok, L"OK", true);
    } else if (otherSpec) {
        const int cost = specializationCost(me);
        const auto note = std::wstring(L"You are a ") + specName(cls,spec) + L". Switch to spend points here.";
        skin::text(note, strip.x + 10.f*k, strip.y + 17.f*k, skin::fitSize(note,9.f,v.choose.x-strip.x-18.f*k),
                   skin::pal::muted, 0, true, 2.f);
        label(v.choose, v.confirm == 3 ? L"Click again to confirm" : std::wstring(L"Become a ") + specName(cls, tabSpec), cost == 0 || master);
        if (cost > 0) skin::coins(cost, v.choose.r() - 4.f * k, v.choose.b() + 13.f * k, 8.f, true);
    }
    // A passing word (what a click did, or why it could not).
    if (!v.note.empty() && now - v.noteAt < 3500)
        // 2.2.222: above the corner's tree title and point count (a long word ran into the title).
        skin::text(dialog_menu::fitLabel(v.note, 9.f, v.canvas.w - 24.f * k), v.canvas.cx(), v.canvas.b() - 44.f * k, 9.f,
                   skin::rgba(1.f, .92f, .70f), 1, true, 2.f);
    }
    // 2.2.19 the loadout picker: the learned abilities as a grid of icons above the key, with "Auto" and "Empty".
    v.picks.clear();
    v.picker = v.pickAuto = v.pickClear = skin::Rect{};
    const Node *pickHover = nullptr;
    if (v.picking >= 0 && v.picking < SlotCount) {
        const Node *known[96];
        const int learned = knownActives(me, known, 96);
        const float cell = 40.f * k, gap = 6.f * k, padP = 10.f * k;
        const int cols = (std::max)(1, (std::min)(8, learned));
        const int rows = learned > 0 ? (learned + cols - 1) / cols : 0;
        const float pw = (std::max)(250.f * k, float(cols) * (cell + gap) - gap + 2.f * padP);
        const float ph = 30.f * k + float(rows) * (cell + gap) + 34.f * k + (learned ? 0.f : 18.f * k);
        const skin::Rect key = v.keyRects[v.picking];
        float px = std::clamp(key.x - 8.f * k, 4.f, (std::max)(4.f, float(g.m_windowWidth)-4.f-pw));
        const float py = alpha && key.y-ph-10.f*k<v.box.y ?
            (std::min)(key.b()+8.f*k,(std::max)(4.f,float(g.m_windowHeight)-ph-4.f)) :
            (std::max)(v.box.y+8.f*k,key.y-ph-10.f*k);
        v.picker = skin::Rect{px, py, pw, ph};
        skin::card(v.picker, 0, 1);
        int keysNow2[SlotCount];
        keys(me, keysNow2);
        for (int i = 0; i < learned; ++i) {
            const skin::Rect r{px + padP + float(i % cols) * (cell + gap), py + 26.f * k + float(i / cols) * (cell + gap), cell, cell};
            v.picks.push_back(Hit{r, known[i]->id});
            const bool on = keysNow2[v.picking] == activeAbility(*known[i]);
            skin::well(r, inside(g, r) || on, 0, false);
            if (on) skin::outline(skin::grow(r, 1.f * k), skin::kr(4), skin::pal::gold);
            if (inside(g, r)) pickHover = known[i];
        }
        const float by2 = py + ph - 30.f * k;
        v.pickAuto = skin::Rect{px + padP, by2, (pw - 2.f * padP - gap) * .5f, 24.f * k};
        v.pickClear = skin::Rect{v.pickAuto.r() + gap, by2, v.pickAuto.w, 24.f * k};
        skin::button(v.pickAuto, inside(g, v.pickAuto), false, false);
        skin::button(v.pickClear, inside(g, v.pickClear), false, false);
        skin::flush(true, true);
        skin::text(L"KEY " + keyName(v.picking) + L"  -  choose an ability", px + padP, py + 17.f * k, 8.f, skin::pal::label, 0, true, 2.f);
        for (const auto &h : v.picks)
            if (const Node *n = node(h.id)) {
                const int ab = activeAbility(*n);
                plasma::Texture *tex = abilityTexture(g, ab);
                if (!tex) tex = nodeIcon(g, *n, spec);
                if (tex) skin::image(tex, h.r.x + 5.f * k, h.r.y + 5.f * k, h.r.w - 10.f * k, h.r.h - 10.f * k, 1.f);
            }
        if (!learned) skin::text(L"No abilities learned yet: learn one in your class trees.", px + padP, py + 40.f * k, 8.f, skin::pal::muted, 0, true, 2.f);
        label(v.pickAuto, L"Auto", true);
        label(v.pickClear, L"Empty", true);
    }
    // 2.2.19 an ability being dragged onto a key: its icon under the pointer.
    if (v.dragNode && v.dragLive)
        if (const Node *n = node(v.dragNode)) {
            plasma::Texture *tex = abilityTexture(g, activeAbility(*n));
            if (!tex) tex = nodeIcon(g, *n, spec);
            const float is = 34.f * k;
            if (tex) skin::image(tex, pointer[0] - is * .5f, pointer[1] - is * .5f, is, is, .9f);
        }
    // Tooltip last.
    if (pickHover) tooltip(g, *pickHover, v.pending, b);
    else if (v.picking>=0 || (v.dragNode && v.dragLive)) {}
    else if (hoveredNode) tooltip(g, *hoveredNode, otherSpec && !general(hoveredNode->tree) ? Ranks{} : v.pending, b, v.focused?&focusRect:nullptr);
    else if (v.hoveredTab >= 0) {
        const int i = v.hoveredTab;
        std::wstring what;
        switch (i) {
        case TreeClass: what = L"Your class's abilities: points come with your level."; break;
        case TreeSpecA: case TreeSpecB: case TreeSpecC: case TreeSpecD:
            what = specOfTab(i) == spec ? L"Your specialization's abilities." : L"Another specialization (a class master changes it)."; break;
        case TreeSurvival: what = L"Health, armour, recovery, falls, food and drink. Grows as you take blows, rest and eat."; break;
        case TreeMovement: what = L"Climbing, swimming, gliding, sailing, pets and stamina. Grows as you travel."; break;
        case TreeCraft: what = L"Ore, plants, fishing, crafting and the smith's fees. Grows as you gather and craft."; break;
        case TreeTrade: what = L"Prices, rumours, the guild and class masters. Grows as you trade, talk and finish jobs."; break;
        case TreeExplore: what = L"The map, your lamp, treasure and experience. Grows as you chart new land."; break;
        default: what = L"Parrying, critical hits, speed and damage. Grows as you fight, parry and dodge."; break;
        }
        const skin::Rect r = v.tabs[i];
        const float w=(std::min)({skin::textWidth(what,9.f)+20.f*k,340.f*k,float(g.m_windowWidth)-12.f});
        const auto lines=dialog_menu::wrapText(what,9.f,w-20.f*k,6);
        const float h=(10.f+14.f*lines.size())*k;
        const float qx=r.r()+w+12.f*k<g.m_windowWidth?r.r()+8.f*k:(std::max)(6.f,r.x-w-8.f*k);
        const skin::Rect q{qx,(std::min)(r.y,float(g.m_windowHeight)-h-6.f),w,h};
        skin::card(q,0,1);
        skin::flush(true,true);
        for(size_t j=0;j<lines.size();++j)
            skin::text(lines[j],q.x+10.f*k,q.y+(16.f+14.f*j)*k,9.f,skin::pal::ink,0,true,2.f);
    }
    skin::flush(true, true);
    st.alpha = keepAlpha;
    st.k = keepK;
}

// 2.2.19: the caster's pose while a skill ability goes off (only when no Alpha ability or combo move runs).
void pose(GameController &g, const Creature &c, int &animation, int &animationTime, int *length)
{
    if (length) *length = 0;
    if (&c != g.m_player || !c.m_playerData) return;
    const Book &b = c.m_playerData->skills;
    // Patch 749 (the player: "The hamstring ability still doesn't do any kind of sword swing"): this asked for no
    // current ability at all, and an ordinary attack stays the current ability for ten seconds after its swing,
    // so in a fight no skill ability's pose was ever drawn. skill_tree::poseShows draws it over a swing, a shot
    // or a cast (running or over) until an ability begun after it takes the figure back.
    if (!skill_tree::poseShows(c, b)) return;
    if (c.m_entityData.hp <= 0.f || c.m_entityData.binaryToggles.gliding) return;
    animation = b.poseAnimation;
    animationTime = b.poseMs;
    if (length) *length = b.poseLength; // patch 730: the pose's own timing (Creature.h m_skillPoseMs)
}
} // namespace skill_view
} // namespace cube
