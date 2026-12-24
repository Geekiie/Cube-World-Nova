#pragma once
// 2.2.11 talk menus in the menus' own style (the player: "proper menus/options, stylized after the game (not
// the generic grey box)"). One component for every talk menu: the guild halls (GuildMenuView.inl) and
// any other person who offers choices (the inns/cooks "give" slot can use the slot well below).
//
// The menu is a slate card (NovaSkin.h card, header strip, outlined text) at the menus' scale, low in
// the middle of the screen: the speaker's name and calling in the header with an optional badge (an
// emblem), what they say wrapped under it, an optional extra panel (drawn by a hook), and the choices
// as a column of skin buttons, numbered, each with an optional item picture and a note on its right.
// An optional item well (a give slot) stands left of the choices.
//
// Input: the arrow keys or the wheel move the highlight, the interact key or Enter picks, 1-9 pick
// directly, Esc closes; the pointer highlights and a left click picks. All of it is client-only.
#include "cube/NovaSkin.h"
#include "cube/NovaPixelArt.h"
#include "cube/CubeShader.h"
#include "cube/GameController.h"
#include "cube/Item.h"
#include <functional>
#include <string>
#include <vector>
#include <windows.h>

namespace cube {
namespace dialog_menu {

struct Choice {
    int id = 0;
    std::wstring label, note;
    bool enabled = true, primary = false;
    Item icon; // drawn in a small well at the row's left when its category is set
    int glyph = -1; // 2.2.16: a pixel picture (NovaPixelArt.h, or the menu's glyphs hook) at the row's left
};

struct Menu {
    bool open = false;
    std::wstring title, subtitle, body;
    std::vector<Choice> choices;
    int hovered = 0, first = 0, shown = 0;
    float pointerX=0.f,pointerY=0.f;
    bool pointerKnown=false;
    skin::Rect previousPage,nextPage;
    // An optional give slot: a well left of the choices with a caption; slotItem is drawn in it.
    bool slot = false;
    Item slotItem;
    std::wstring slotLabel;
    bool slotHover = false;
    // Hooks: a badge beside the title (x, y, size of a square, window pixels), and an extra panel under
    // the body (x, y, width, pass: 0 measures, 1 queues its quads, 2 writes its text; returns the height).
    std::function<void(float, float, float)> badge;
    std::function<float(float, float, float, int)> extra;
    // 2.2.16 (the player: menus "more good looking, not just menus with options", and "slightly transparent
    // like the old inventory looked"): style 4 is the glass card (NovaSkin.h card); banner draws an
    // illustrated band (NovaPixelArt.h banner) in tint with picture at its left in place of the plain
    // header strip, the subtitle under the title; glyphs, when set, draws a choice's glyph (x, y, size)
    // instead of the stock pictures. With choicesOnly the body is not drawn (it is spoken above the
    // speaker's head instead).
    int style = 0;
    bool banner = false, choicesOnly = false;
    skin::Color tint{.20f, .33f, .62f, .86f};
    int picture = -1;
    std::function<void(int, float, float, float)> glyphs;
    // 2.2.223 (the player on the innkeeper's card: "SO MANY options ... so overstimulating"): strip draws the
    // calm way to answer a person instead of the card (drawStrip): no header, badge, numbers or pictures,
    // a few short words low in the middle of the screen. What the person says is in their speech bubble;
    // body, when set, is a small caption over the choices; a choice's note (a price) is written small
    // after its label.
    bool strip = false;
    long long speaker = 0; // the person answered, whose bubble stays up while the strip shows (hearing)
    // Filled by draw(), in window pixels.
    skin::Rect box, slotRect;
    std::vector<skin::Rect> rows;
    unsigned long long openedAt = 0;
};

inline std::vector<std::wstring> wrapText(const std::wstring &all, float size, float width, size_t most)
{
    // 2.2.222: a newline breaks the line (it used to read as a space, running a speaker's name into
    // what they said). The text is wrapped in the player's language (plasma/Language.h): it is
    // translated whole, then cut at spaces, newlines and, in writing without spaces, between letters.
    std::vector<std::wstring> lines = plasma::lang::wrap(
        plasma::lang::plain(all), width, [size](const std::wstring &line) { return skin::textWidth(line, size); });
    if (lines.size() > most) { lines.resize(most); if (most) lines.back() += L"..."; }
    return lines;
}

inline int rowsThatFit(int count,float available,float row,float footer) {
    if(count<=0 || row<=0.f)return 0;
    if(float(count)*row<=available)return count;
    return std::clamp(int(std::floor((available-footer)/row)),1,count);
}
inline void seek(Menu &m,int at,int dir) {
    const int n=int(m.choices.size());if(!n)return;
    at=std::clamp(at,0,n-1);
    for(int i=at;i>=0 && i<n;i+=dir)if(m.choices[i].enabled){m.hovered=i;return;}
    for(int i=at-dir;i>=0 && i<n;i-=dir)if(m.choices[i].enabled){m.hovered=i;return;}
}
inline void reveal(Menu &m,int capacity) {
    const int count=int(m.choices.size());
    m.shown=std::clamp(capacity,0,count);
    m.hovered=std::clamp(m.hovered,0,(std::max)(0,count-1));
    m.first=std::clamp(m.first,0,count-m.shown);
    // 2.2.222: never rest the highlight on a greyed row (a card that opened on one answered nothing).
    if(count && !m.choices[m.hovered].enabled)seek(m,m.hovered,1);
    if(!m.shown){m.first=0;return;}
    if(m.hovered<m.first)m.first=m.hovered;
    if(m.hovered>=m.first+m.shown)m.first=m.hovered-m.shown+1;
}
inline bool movedPointer(Menu &m,float x,float y) {
    const bool moved=m.pointerKnown && (m.pointerX!=x || m.pointerY!=y);
    m.pointerKnown=true;m.pointerX=x;m.pointerY=y;
    return moved;
}
inline int numbered(const Menu &m,int digit) {
    const int i=m.first+digit-1;
    return digit>=1 && digit<=9 && digit<=m.shown && i>=0 && i<int(m.choices.size()) && m.choices[i].enabled?i:-1;
}
inline bool pageKey(Menu &m,unsigned char key) {
    if(key==VK_HOME)seek(m,0,1);
    else if(key==VK_END)seek(m,int(m.choices.size())-1,-1);
    else if(key==VK_PRIOR || key==VK_NEXT) {
        const int dir=key==VK_NEXT?1:-1;
        const int amount=(std::max)(1,m.shown);
        m.first=std::clamp(m.first+dir*amount,0,(std::max)(0,int(m.choices.size())-amount));
        seek(m,m.hovered+dir*amount,dir);
    } else return false;
    return true;
}
template<class Measure>
inline std::wstring fitLine(const std::wstring &text,float width,const Measure &measure) {
    if(text.empty() || width<=0.f)return {};
    if(measure(text)<=width)return text;
    const std::wstring dots=L"...";
    if(measure(dots)>width)return {};
    size_t lo=0,hi=text.size();
    while(lo<hi) {
        const size_t mid=lo+(hi-lo+1)/2;
        if(measure(text.substr(0,mid)+dots)<=width)lo=mid;else hi=mid-1;
    }
    return text.substr(0,lo)+dots;
}
inline std::wstring fitLabel(const std::wstring &text,float size,float width) {
    return fitLine(text,width,[&](const std::wstring &s){return skin::textWidth(s,size);});
}
inline bool pointerIn(GameController &g, const skin::Rect &r)
{
    const auto p = g.m_engine->getPointer();
    return p[0] >= r.x && p[0] < r.r() && p[1] >= r.y && p[1] < r.b();
}

inline bool pageClick(GameController &g,Menu &m) {
    if(m.previousPage.ok() && pointerIn(g,m.previousPage)){pageKey(m,VK_PRIOR);return true;}
    if(m.nextPage.ok() && pointerIn(g,m.nextPage)){pageKey(m,VK_NEXT);return true;}
    return false;
}
// 2.2.223: the person a strip is answering (Menu::speaker), while it is drawn. Their speech bubble stays up
// although the pointer shows, and no other speaker takes the bubble over (GameController speakNearby and
// updateNearbySpeech).
struct Listening { long long speaker = 0; unsigned long long at = 0; };
inline Listening &listening() { static Listening l; return l; }
inline bool hearing(long long id) { const auto &l = listening(); return id && l.speaker == id && GetTickCount64() - l.at < 300; }

// 2.2.223 the choice strip (Menu::strip): a short column of words under the speaker's bubble, each on a
// faint glass pill; the highlighted one lit, with the accent mark at its left. Everything fits (the
// conversations offer three or four choices), so there is no paging.
inline void drawStrip(GameController &g, Menu &m)
{
    auto &st = skin::state();
    const float keepAlpha = st.alpha, keepK = st.k;
    skin::useEngine(g.m_engine);
    st.k=(std::min)(st.k,(std::max)(.55f,(float(g.m_windowHeight)-16.f)/265.f));
    const float k = st.k;
    const int n = int(m.choices.size());
    m.first = 0; m.shown = n; m.previousPage = {}; m.nextPage = {};
    m.hovered = std::clamp(m.hovered, 0, (std::max)(0, n - 1));
    if (n && !m.choices[size_t(m.hovered)].enabled) seek(m, m.hovered, 1);
    const float size = 10.f, noteSize = 9.f, rowH = 20.f * k, gap = 4.f * k, padX = 14.f * k;
    const float noteGap = 10.f * k;
    float widest = 0.f;
    for (const auto &c : m.choices) {
        float w = skin::textWidth(c.label, size);
        if (!c.note.empty()) w += noteGap + skin::textWidth(c.note, noteSize);
        widest = (std::max)(widest, w);
    }
    // Patch 739: 460 (was 380), so "Hire for 1 silver and 10 copper   You have only 30c" is not cut short.
    const float most = (std::min)(460.f * k, float(g.m_windowWidth) - 24.f);
    const float W = std::clamp(widest + 2.f * padX, (std::min)(150.f * k, most), most);
    const auto caption = m.body.empty() ? std::vector<std::wstring>() : wrapText(m.body, 9.f, W + (ui_style::vanilla() ? -10.f : 60.f) * k, 2);
    const float captionH = caption.empty() ? 0.f : float(caption.size()) * 13.f * k + 6.f * k;
    const float H = captionH + float(n) * rowH + float((std::max)(0, n - 1)) * gap;
    const float x = std::floor((float(g.m_windowWidth) - W) * .5f);
    const float y = std::floor(std::clamp(float(g.m_windowHeight) * .64f, 8.f, (std::max)(8.f, float(g.m_windowHeight) - H - 12.f * k)));
    m.box = skin::Rect{x - 8.f * k, y - 6.f * k, W + 16.f * k, H + 12.f * k};
    m.rows.assign(m.choices.size(), skin::Rect{});
    const auto pointer = g.m_engine->getPointer();
    const bool moved = movedPointer(m, float(pointer[0]), float(pointer[1]));
    for (int i = 0; i < n; ++i) {
        const skin::Rect r{x, y + captionH + float(i) * (rowH + gap), W, rowH};
        m.rows[size_t(i)] = r;
        if (moved && pointerIn(g, r) && m.choices[size_t(i)].enabled) m.hovered = i;
    }
    if (ui_style::vanilla()) skin::card(m.box,0,0);
    else for (int i = 0; i < n; ++i) {
        const auto &r = m.rows[size_t(i)];
        if (i == m.hovered && m.choices[size_t(i)].enabled) {
            skin::rounded(r, skin::kr(4), skin::rgba(.12f, .17f, .25f, .70f), skin::rgba(.08f, .11f, .17f, .70f));
            skin::outline(r, skin::kr(4), skin::alpha(skin::pal::accent, .45f));
            skin::fill(r.x + 4.f * k, r.y + 5.f * k, float(skin::kr(2)), r.h - 10.f * k, skin::pal::accent);
        } else {
            skin::rounded(r, skin::kr(4), skin::rgba(.03f, .04f, .07f, .40f));
        }
    }
    skin::flush(true, true);
    for (size_t i = 0; i < caption.size(); ++i)
        skin::text(caption[i], x + W * .5f, y + 10.f * k + float(i) * 13.f * k, 9.f, skin::rgba(1.f, .90f, .66f, .95f), 1, true, 2.f);
    for (int i = 0; i < n; ++i) {
        const auto &c = m.choices[size_t(i)];
        const auto &r = m.rows[size_t(i)];
        const bool lit = i == m.hovered && c.enabled;
        const auto note=fitLabel(c.note,noteSize,(W-2.f*padX)*.45f);
        const float noteW = note.empty() ? 0.f : noteGap + skin::textWidth(note, noteSize);
        // Patch 739: half a pixel of room, or the widest row's own label is cut by rounding ("Bid 14 silv...").
        const auto label = fitLabel(c.label, size, W - 2.f * padX - noteW + .5f);
        const float total = skin::textWidth(label, size) + noteW;
        const float left = r.cx() - total * .5f, base = r.y + r.h * .5f + 4.f * k;
        const skin::Color ink = !c.enabled ? skin::alpha(skin::pal::muted, .45f) :
            ui_style::vanilla() ? (lit ? skin::vanilla::tone::cyan : skin::vanilla::tone::white) :
            lit ? skin::pal::ink : skin::alpha(skin::pal::muted, .80f);
        skin::text(label, left, base, size, ink, 0, true, 2.f);
        if (!note.empty())
            skin::text(note, left + total - noteW + noteGap, base, noteSize,
                       c.enabled ? skin::alpha(skin::pal::gold, lit ? 1.f : .75f) : skin::alpha(skin::pal::muted, .45f), 0, true, 2.f);
    }
    st.alpha = keepAlpha;
    st.k = keepK;
}

inline void draw(GameController &g, Menu &m)
{
    if (!m.open) return;
    if(g.m_windowWidth<=24 || g.m_windowHeight<=16) {
        m.rows.clear();m.box={};m.previousPage={};m.nextPage={};return;
    }
    // 2.2.224: the person a strip or a service screen answers keeps their speech bubble while it shows.
    if (m.speaker) { listening().speaker = m.speaker; listening().at = GetTickCount64(); }
    if (m.strip) { drawStrip(g, m); return; }
    auto &st = skin::state();
    const float keepAlpha = st.alpha, keepK = st.k;
    skin::useEngine(g.m_engine);
    // Keep room for the conversation's own header and actions in a short window.
    st.k=(std::min)(st.k,(std::max)(.55f,(float(g.m_windowHeight)-16.f)/265.f));
    const float k = st.k;
    const bool alpha=ui_style::vanilla();
    float W = (std::min)(520.f * k, float(g.m_windowWidth) - 24.f);
    // Keep plain conversations compact. Embedded panels and item previews
    // keep their full width. Measure the same strings used for the choices.
    if (alpha && !m.slot && !m.extra) {
        float need=(std::max)({300.f*k,skin::textWidth(m.title,12.f)+skin::textWidth(m.subtitle,9.f)+80*k,
                                (std::min)(420*k,skin::textWidth(m.body,10.f)+30*k)});
        for (const auto &c:m.choices)
            need=(std::max)(need,skin::textWidth(c.label,10.f)+skin::textWidth(c.note,9.f)+110*k);
        W=(std::min)(W,need);
    }
    const int headerUnits = m.banner ? 46 : int(skin::HeaderHeight);
    const float pad = 14.f * k, headerH = float(headerUnits) * k;
    const float rowH = (alpha?24.f:26.f) * k, rowGap = (alpha?2.f:6.f) * k, lineStep = 16.f * k;
    const float slotW = m.slot ? 72.f * k : 0.f;
    const auto lines = m.choicesOnly ? std::vector<std::wstring>() : wrapText(m.body, 10.f, W - 2 * pad, 6);
    const float bodyTop = headerH + 12.f * k;
    const float extraTop = bodyTop + lineStep * float(lines.size()) + (lines.empty() ? 0.f : 6.f * k);
    const float extraH = m.extra ? m.extra(0.f, 0.f, W - 2 * pad, 0) : 0.f;
    const float choicesTop = extraTop + extraH + (extraH > 0 ? 8.f * k : 0.f) + 4.f * k;
    const float available=float(g.m_windowHeight)-16.f-choicesTop-pad;
    const float footer=22.f*k;
    reveal(m,rowsThatFit(int(m.choices.size()),available,rowH+rowGap,footer));
    const bool paged=m.shown<int(m.choices.size());
    const float listH=(std::max)(m.slot?92.f*k:0.f,float(m.shown)*(rowH+rowGap));
    const float choicesH=listH+(paged?footer:0.f);
    const float H = choicesTop + choicesH + pad;
    const float x = std::floor((float(g.m_windowWidth) - W) * .5f);
    const float y = std::floor((std::max)(8.f, (std::min)(float(g.m_windowHeight) - H - 150.f * k * .6f,
                                                          (float(g.m_windowHeight) - H) * .62f)));
    m.box = skin::Rect{x, y, W, H};
    skin::card(m.box, m.banner ? 0 : headerUnits, m.style);
    float titleX = x + pad;
    if (m.banner) {
        const float b = float(skin::kr(1.5f));
        if (!alpha) titleX = pixel_art::banner(skin::Rect{x + b, y + b, W - 2 * b, headerH - b}, m.tint, m.picture);
        if (m.badge) m.badge(x + W - pad - (headerH - 16.f * k), y + 8.f * k, headerH - 16.f * k);
    } else if (m.badge) {
        m.badge(x + pad, y + 5.f * k, headerH - 10.f * k);
    }
    // The choices.
    m.rows.assign(m.choices.size(), skin::Rect{});
    const float rowsX = x + pad + (m.slot ? slotW + 10.f * k : 0.f), rowsW = x + W - pad - rowsX;
    const auto pointer=g.m_engine->getPointer();
    const bool moved=movedPointer(m,float(pointer[0]),float(pointer[1]));
    const size_t begin=size_t(m.first),end=begin+size_t(m.shown);
    for (size_t i = begin; i < end; ++i) {
        const skin::Rect r{rowsX, y + choicesTop + float(i-begin) * (rowH + rowGap), rowsW, rowH};
        m.rows[i] = r;
        if (moved && pointerIn(g, r) && m.choices[i].enabled) m.hovered = int(i);
    }
    m.previousPage={};m.nextPage={};
    if(paged) {
        const float top=y+choicesTop+listH,width=36.f*k;
        if(m.first>0) {
            m.previousPage={rowsX,top,width,footer};
            skin::button(m.previousPage,pointerIn(g,m.previousPage),false,false);
        }
        if(end<m.choices.size()) {
            m.nextPage={rowsX+rowsW-width,top,width,footer};
            skin::button(m.nextPage,pointerIn(g,m.nextPage),false,false);
        }
    }
    const float glyphSize = rowH - 8.f * k;
    for (size_t i = begin; i < end; ++i) {
        const auto &c = m.choices[i];
        if (!alpha) skin::button(m.rows[i], int(i) == m.hovered && c.enabled, false, c.primary && c.enabled);
        if (!alpha && int(i) == m.hovered && c.enabled)
            skin::fill(m.rows[i].x + 3.f * k, m.rows[i].y + 5.f * k, float(skin::kr(3)), m.rows[i].h - 10.f * k, skin::pal::accent);
        if (c.icon.category != ItemCategoryNone)
            skin::well(skin::Rect{m.rows[i].x + 8.f * k, m.rows[i].y + 2.f * k, rowH - 4.f * k, rowH - 4.f * k}, false,
                       c.icon.rarity, false);
        else if (c.glyph >= 0) {
            const float gx = m.rows[i].x + 10.f * k, gy = m.rows[i].y + 4.f * k;
            if (m.glyphs) m.glyphs(c.glyph, gx, gy, glyphSize);
            else pixel_art::draw(c.glyph, gx, gy, glyphSize, c.enabled ? 1.f : .5f);
        }
    }
    if (m.slot) {
        m.slotRect = skin::Rect{x + pad, y + choicesTop, slotW, slotW};
        m.slotHover = pointerIn(g, m.slotRect);
        skin::well(m.slotRect, m.slotHover, m.slotItem.rarity, m.slotItem.category == ItemCategoryNone);
    }
    if (m.extra) m.extra(x + pad, y + extraTop, W - 2 * pad, 1);
    if (!lines.empty() || extraH > 0) skin::divider(x + pad, y + choicesTop - 6.f * k, W - 2 * pad);
    skin::flush(true, true);
    // Text.
    if(paged) {
        const float base=y+choicesTop+listH+footer*.5f+3.f*k;
        if(m.previousPage.ok())skin::text(L"<",m.previousPage.cx(),base,10.f,skin::pal::ink,1,true,2.f);
        if(m.nextPage.ok())skin::text(L">",m.nextPage.cx(),base,10.f,skin::pal::ink,1,true,2.f);
        skin::text(std::to_wstring(begin+1)+L" - "+std::to_wstring(end)+L" / "+std::to_wstring(m.choices.size()),
                   rowsX+rowsW*.5f,base,9.f,skin::pal::muted,1,true,2.f);
    }
    const float badgeW = m.banner ? (m.badge ? headerH : 0.f) : (m.badge ? headerH : 0.f);
    std::wstring title = m.title;
    if (m.banner) {
        const float room = x + W - pad - badgeW - titleX;
        float size = 12.f;
        if (skin::textWidth(title, size) > room) size = 10.f;
        title=fitLabel(title,size,room);
        skin::text(title, titleX, y + (m.subtitle.empty() ? 27.f : 21.f) * k, size, skin::pal::ink, 0, true, 2.f);
        if (!m.subtitle.empty()) {
            const auto sub=fitLabel(m.subtitle,9.f,room);
            skin::text(sub, titleX, y + 36.f * k, 9.f, skin::rgba(1.f, .88f, .58f), 0, true, 2.f);
        }
    } else {
        const float room=W-2.f*pad-badgeW;
        const auto subtitle=fitLabel(m.subtitle,9.f,room*.43f);
        const float subW=subtitle.empty()?0.f:skin::textWidth(subtitle,9.f)+12.f*k;
        title=fitLabel(title,12.f,room-subW);
        skin::text(title, x + pad + badgeW, y + 20.f * k, 12.f, skin::pal::ink, 0, true, 2.f);
        if (!subtitle.empty()) skin::text(subtitle, x + W - pad, y + 20.f * k, 9.f, skin::pal::muted, 2, true, 2.f);
    }
    for (size_t i = 0; i < lines.size(); ++i)
        skin::text(lines[i], x + pad, y + bodyTop + lineStep * float(i) + 11.f * k, 10.f, skin::pal::ink, 0, true, 2.f);
    for (size_t i = begin; i < end; ++i) {
        const auto &c = m.choices[i];
        const auto &r = m.rows[i];
        const float textX = r.x + (c.icon.category != ItemCategoryNone || c.glyph >= 0 ? rowH + 10.f * k : 12.f * k);
        std::wstring label = (i-begin < 9 ? std::to_wstring(i-begin + 1) + L"   " : std::wstring()) + c.label;
        const float room=r.r()-textX-10.f*k;
        const auto note=fitLabel(c.note,9.f,room*.43f);
        const float noteW=note.empty()?0.f:skin::textWidth(note,9.f)+12.f*k;
        label=fitLabel(label,10.f,room-noteW);
        skin::text(label, textX, r.y + r.h * .5f + 4.f * k, 10.f, c.enabled ? (alpha && int(i)==m.hovered ? skin::vanilla::tone::cyan : skin::pal::ink) : skin::alpha(skin::pal::muted, .6f), 0, true, 2.f);
        if (!note.empty())
            skin::text(note, r.r() - 10.f * k, r.y + r.h * .5f + 4.f * k, 9.f, c.enabled ? skin::pal::gold : skin::alpha(skin::pal::muted, .6f), 2, true, 2.f);
    }
    if (m.slot && !m.slotLabel.empty())
        skin::text(m.slotLabel, m.slotRect.cx(), m.slotRect.b() + 13.f * k, 9.f, skin::pal::label, 1, true, 2.f);
    if (m.extra) m.extra(x + pad, y + extraTop, W - 2 * pad, 2);
    st.alpha = keepAlpha;
    st.k = keepK;
    // The item pictures, turning slowly, over everything else.
    bool any = m.slot && m.slotItem.category != ItemCategoryNone;
    for(size_t i=begin;i<end;++i)any=any || m.choices[i].icon.category!=ItemCategoryNone;
    if (!any) return;
    g.m_device->Clear(0, 0, D3DCLEAR_ZBUFFER, 0xffffffff, 1.0f, 0);
    g.m_shader->apply();
    g.m_shader->setLight(plasma::Vector<4, float>(1, 1, 1, 1), plasma::Vector<4, float>(.2f, .3f, .4f, 1),
                         plasma::Vector<3, float>(.5f, .4f, -.6f).normalized(), plasma::Vector<4, float>(.4f, .4f, .4f, 1));
    plasma::Vector<4, float> lights[16];
    plasma::Vector<3, float> colours[16];
    for (int i = 0; i < 16; ++i) { lights[i] = {0, 0, 0, 0}; colours[i] = {0, 0, 0}; }
    g.m_shader->setPointLights(lights, colours);
    g.m_shader->setMaterialColor({1, 1, 1, 1});
    const float spin = float(GetTickCount64() % 12000) * .03f;
    for (size_t i = begin; i < end; ++i) {
        if (m.choices[i].icon.category == ItemCategoryNone) continue;
        const auto &r = m.rows[i];
        g.drawItem(r.x + 8.f * k + (rowH - 4.f * k) * .5f, r.y + r.h * .5f, plasma::Vector<3, float>(-110.f, 0.f, spin),
                   .013f * k, &m.choices[i].icon, 0.f);
    }
    if (m.slot && m.slotItem.category != ItemCategoryNone)
        g.drawItem(m.slotRect.cx(), m.slotRect.cy(), plasma::Vector<3, float>(-110.f, 0.f, spin), .036f * k, &m.slotItem, 0.f);
}

// A key: the chosen id, -1 for nothing, -2 to close.
inline int key(Menu &m, unsigned char k, int interactKey)
{
    if (!m.open) return -1;
    if (GetTickCount64() - m.openedAt < 250) return -1; // the press that opened it
    const int n = int(m.choices.size());
    if (k == VK_ESCAPE) return -2;
    if (!n) return -1;
    // 2.2.222: only the arrows (and the wheel) move the highlight; W/S walk and Space jumps, so they
    // stepped the traveler out of the card's reach while choosing.
    if (k == VK_UP) { for (int t = 0; t < n; ++t) { m.hovered = (m.hovered + n - 1) % n; if (m.choices[m.hovered].enabled) break; } return -1; }
    if (k == VK_DOWN) { for (int t = 0; t < n; ++t) { m.hovered = (m.hovered + 1) % n; if (m.choices[m.hovered].enabled) break; } return -1; }
    if(pageKey(m,k))return -1;
    if(!m.strip && k>='1' && k<='9') { // 2.2.223: the strip has no numbers (the digit keys stay the hotbar's)
        const int i=numbered(m,k-'0');if(i<0)return -1;
        m.hovered=i;return m.choices[i].id;
    }
    if (k == VK_RETURN || int(k) == interactKey)
        return m.hovered >= 0 && m.hovered < n && m.choices[m.hovered].enabled ? m.choices[m.hovered].id : -1;
    return -1;
}

// A left click: the chosen id, -1 on the card but no choice, -2 outside the card.
inline int click(GameController &g, Menu &m)
{
    if (!m.open) return -1;
    if(pageClick(g,m))return -1;
    for (size_t i = 0; i < m.rows.size() && i < m.choices.size(); ++i)
        if (pointerIn(g, m.rows[i])) return m.choices[i].enabled ? m.choices[i].id : -1;
    return pointerIn(g, m.box) ? -1 : -2;
}
}
}
