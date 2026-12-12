#pragma once
// 2.2.16 small pixel pictures for Nova's talk menus (the player: "make guild menus and stuff more good looking,
// not just menus with options"). Each picture is a 12 x 12 cell drawing laid with the menus' own skin
// quads (NovaSkin.h), shaded from the top left and edged dark over a soft drop shadow, the way the rank
// emblems (GuildEmblem.h) are, so they read as the game's cube art at any size. Also the illustrated
// banner the talk menus carry across their header: a tinted band with a faint lattice, a trim rule and a
// picture at its left.
#include "cube/NovaSkin.h"
#include <cmath>
#include <cstring>

namespace cube {
namespace pixel_art {

// 2.2.17: Sword and Gear (the start screen's Start Game and Options buttons).
enum Picture { None = -1, Crest, Quill, Pouch, Scroll, Door, Lens, Chart, Speech, Bed, Coin, Lantern, Sword, Gear, Pictures };

// One letter per cell: '.' empty, 'k' the dark edge; the rest are the picture's tones.
inline const char *const *rows(int p)
{
    static const char *const crest[12] = {"kkkkkkkkkkkk", "kggggggggggk", "kgwbbbbbbwgk", "kgbwbbbbwbgk",
                                          "kgbbwbbwbbgk", "kgbbbwwbbbgk", "kgbbbwwbbbgk", "kgbbwbbwbbgk",
                                          ".kgwbbbbwgk.", ".kgybbbbygk.", "..kggbbggk..", "...kkggkk..."};
    static const char *const quill[12] = {"..........wk", ".........wwk", "........wwk.", ".......wwk..",
                                          "......wwk...", ".....wwk....", "....wwk.....", "...wwk......",
                                          "..yk........", "kkkkk.......", "kiiik.......", "kkkkk......."};
    static const char *const pouch[12] = {"....kkkk....", "...kyyyyk...", "....kbbk....", "...kbbbbk...",
                                          "..kbbbbbbk..", ".kbbbggbbbk.", ".kbbgbbgbbk.", ".kbbbggbbbk.",
                                          ".kbbbbbbbbk.", "..kbbbbbbk..", "...kkkkkk...", "............"};
    static const char *const scroll[12] = {"..kkkkkkkk..", ".kppppppppk.", ".kpllllllpk.", ".kppppppppk.",
                                           ".kpllllllpk.", ".kppppppppk.", ".kplllllppk.", ".kppppppppk.",
                                           ".kpppprrppk.", ".kppprrrrpk.", ".kppppppppk.", "..kkkkkkkk.."};
    static const char *const door[12] = {"...kkkkkk...", "..kbbbbbbk..", ".kbbkbbkbbk.", ".kbbkbbkbbk.",
                                         ".kbbkbbkbbk.", ".kbbkbbkbbk.", ".kbbkbbkyyk.", ".kbbkbbkbbk.",
                                         ".kbbkbbkbbk.", ".kbbkbbkbbk.", ".kkkkkkkkkk.", "ssssssssssss"};
    static const char *const lens[12] = {"...kkkk.....", "..kwccck....", ".kwccccck...", ".kcccccck...",
                                         ".kcccccck...", ".kcccccck...", "..kcccck....", "...kkkkyy...",
                                         ".......yyy..", "........yyy.", ".........yyk", "..........k."};
    static const char *const chart[12] = {"............", "kkkkkkkkkkkk", "kppkppppkppk", "kpgkppgpkgpk",
                                          "kggkpgggkggk", "kpgkpprpkppk", "kppkprrrkppk", "kpgkpprpkgpk",
                                          "kggkppppkggk", "kppkppppkppk", "kkkkkkkkkkkk", "............"};
    static const char *const speech[12] = {"............", ".kkkkkkkkkk.", "kwwwwwwwwwwk", "kwlllllllwwk",
                                           "kwwwwwwwwwwk", "kwllllllwwwk", "kwwwwwwwwwwk", ".kkkwwkkkkk.",
                                           "...kwk......", "...kk.......", "............", "............"};
    static const char *const bed[12] = {"............", "............", "k...........", "kww.........",
                                        "kwwkkkkkkkk.", "kwwrrrrrrrrk", "kbbbbbbbbbbk", "kbbbbbbbbbbk",
                                        "kk........kk", "kk........kk", "............", "............"};
    static const char *const coin[12] = {"............", "...kkkkkk...", "..kggggggk..", ".kggyyyyggk.",
                                         ".kgyggggygk.", ".kgygyygygk.", ".kgygyygygk.", ".kgyggggygk.",
                                         ".kggyyyyggk.", "..kggggggk..", "...kkkkkk...", "............"};
    static const char *const lantern[12] = {"....kkkk....", ".....kk.....", "...kkkkkk...", "..kbyyyybk..",
                                            "..kyyooyyk..", "..kyooooyk..", "..kyooooyk..", "..kyyooyyk..",
                                            "..kbyyyybk..", "...kkkkkk...", "....kbbk....", "............"};
    static const char *const sword[12] = {".........kkk", "........kwwk", ".......kwwk.", "......kwwk..",
                                          ".....kwwk...", "..k.kwwk....", "..kkwwk.....", "...kyk......",
                                          "..kykyk.....", ".kbk.kk.....", "kbk.........", "kk.........."};
    static const char *const gear[12] = {"....kkkk....", ".kk.kssk.kk.", ".kskssssksk.", "..ksskkssk..",
                                         "kkssk..ksskk", "kssk....kssk", "kssk....kssk", "kkssk..ksskk",
                                         "..ksskkssk..", ".kskssssksk.", ".kk.kssk.kk.", "....kkkk...."};
    switch (p) {
    case Sword: return sword;
    case Gear: return gear;
    case Crest: return crest;
    case Quill: return quill;
    case Pouch: return pouch;
    case Scroll: return scroll;
    case Door: return door;
    case Lens: return lens;
    case Chart: return chart;
    case Speech: return speech;
    case Bed: return bed;
    case Coin: return coin;
    case Lantern: return lantern;
    default: return nullptr;
    }
}
inline skin::Color tone(int p, char c)
{
    using skin::rgba;
    switch (c) {
    case 'k': return rgba(.05f, .06f, .09f);
    case 'g': return p == Chart ? rgba(.42f, .66f, .36f) : rgba(.96f, .76f, .28f);
    case 'y': return p == Lens ? rgba(.52f, .34f, .18f) : p == Lantern ? rgba(1.f, .86f, .42f) : rgba(.98f, .82f, .34f);
    case 'b': return p == Crest ? rgba(.20f, .36f, .72f) : p == Door ? rgba(.52f, .33f, .18f)
                   : p == Bed ? rgba(.46f, .30f, .16f) : p == Lantern ? rgba(.30f, .30f, .34f) : rgba(.60f, .40f, .22f);
    case 'w': return p == Quill ? rgba(.96f, .96f, .92f) : rgba(.93f, .95f, 1.f);
    case 'i': return rgba(.16f, .22f, .44f);
    case 'p': return rgba(.93f, .86f, .68f);
    case 'l': return p == Speech ? rgba(.48f, .56f, .70f) : rgba(.52f, .38f, .24f);
    case 'r': return rgba(.78f, .16f, .14f);
    case 's': return p == Gear ? rgba(.70f, .74f, .80f) : rgba(.50f, .52f, .56f);
    case 'c': return rgba(.58f, .86f, 1.f, .85f);
    case 'o': return rgba(1.f, .62f, .22f);
    default: return rgba(1, 1, 1);
    }
}

// Queues the picture with its top-left at (x, y), size pixels square; the caller flushes.
inline void draw(int p, float x, float y, float size, float alpha = 1.f)
{
    const char *const *r = rows(p);
    if (!r || size < 4.f) return;
    const float c = size / 12.f;
    for (int pass = 0; pass < 2; ++pass)
        for (int j = 0; j < 12; ++j) {
            if (std::strlen(r[j]) != 12) continue;
            for (int i = 0; i < 12; ++i) {
                const char ch = r[j][i];
                if (ch == '.') continue;
                const float cx = x + i * c, cy = y + j * c;
                if (pass == 0) { skin::fill(cx + c * .6f, cy + c * .8f, c + .5f, c + .5f, skin::rgba(0, 0, 0, .38f * alpha)); continue; }
                skin::Color t = tone(p, ch);
                if (ch != 'k') {
                    const float lit = (std::max)(0.f, (std::min)(1.f, 1.f - float(i + j) / 20.f));
                    t = skin::mix(skin::mix(t, skin::rgba(0, 0, 0, t.a), .16f), skin::lift(t, 1.22f), lit * .7f);
                }
                t.a *= alpha;
                skin::fill(cx, cy, c + .5f, c + .5f, t);
            }
        }
}

// The illustrated band across a talk menu's header: the tint (guild blue, a townsperson's warm brown,
// a lead's dusk violet) graded down the band, a faint diamond lattice, a lit top line and a gold trim
// along the foot, the picture in a dark roundel at the left. Returns the x where the title may start.
inline float banner(const skin::Rect &q, const skin::Color &tint, int picture, float alpha = 1.f)
{
    using skin::rgba;
    const float k = skin::K();
    // Patch 757: under the vanilla look a title stands on the window's own glass (Alpha drew no coloured
    // header bands); the picture keeps a small white-framed plate.
    if (skin::vanilla::on()) {
        if (picture < 0) return q.x + 14.f * k;
        const float size = q.h - 14.f * k, px = q.x + 10.f * k, py = q.y + 7.f * k;
        skin::vanilla::box(skin::Rect{px - 3.f * k, py - 3.f * k, size + 6.f * k, size + 6.f * k}, rgba(0, 0, 0, .45f * alpha),
                           rgba(1, 1, 1, alpha), 0.f, 1.f);
        draw(picture, px, py, size, alpha);
        return px + size + 12.f * k;
    }
    const int r = skin::kr(5);
    skin::Color top = skin::lift(tint, 1.25f), low = skin::mix(tint, rgba(0, 0, 0, tint.a), .35f);
    top.a *= alpha; low.a *= alpha;
    skin::rounded(q.x, q.y, q.w, q.h, r, top, low, skin::CornersTop);
    // The lattice: small diamonds on a 14 px grid, brighter toward the top.
    const float step = 14.f * k;
    for (float yy = q.y + step * .5f; yy < q.b() - 4.f * k; yy += step)
        for (float xx = q.x + step * (q.h > 0 ? 3.5f : 0.f); xx < q.r() - 4.f * k; xx += step) {
            const float a = .07f * alpha * (1.f - (yy - q.y) / (std::max)(1.f, q.h));
            const float d = 2.f * k;
            skin::fill(xx - d * .5f, yy - d, d, d * 2.f, rgba(1, 1, 1, a));
            skin::fill(xx - d, yy - d * .5f, d * 2.f, d, rgba(1, 1, 1, a));
        }
    skin::fill(q.x + r, q.y, q.w - 2 * r, 1, rgba(1, 1, 1, .28f * alpha));
    const float t = float(skin::kr(2.f));
    skin::hquad(q.x + 1, q.b() - t, q.w * .55f, t, rgba(1.f, .84f, .40f, .95f * alpha), rgba(1.f, .84f, .40f, .45f * alpha));
    skin::hquad(q.x + 1 + q.w * .55f, q.b() - t, q.w * .45f - 2, t, rgba(1.f, .84f, .40f, .45f * alpha), rgba(1.f, .84f, .40f, .05f * alpha));
    skin::fill(q.x + 1, q.b(), q.w - 2, float(skin::kr(1.f)), rgba(0, 0, 0, .40f * alpha));
    if (picture < 0) return q.x + 14.f * k;
    const float size = q.h - 14.f * k, px = q.x + 10.f * k, py = q.y + 7.f * k;
    skin::rounded(skin::Rect{px - 3.f * k, py - 3.f * k, size + 6.f * k, size + 6.f * k}, skin::kr(4), rgba(.02f, .03f, .05f, .45f * alpha));
    skin::outline(skin::Rect{px - 3.f * k, py - 3.f * k, size + 6.f * k, size + 6.f * k}, skin::kr(4), rgba(1.f, .84f, .40f, .55f * alpha));
    draw(picture, px, py, size, alpha);
    return px + size + 12.f * k;
}
}
}
