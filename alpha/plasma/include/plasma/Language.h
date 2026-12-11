// Language: the game's text in the player's language.
//
// The game writes its text in English, in a few thousand places. Nothing there changes: the font
// (ScalableFont::renderText, measure and getCaret) asks this file for the text to show, and this file
// looks the English up in the chosen language's catalog (assets/lang/<code>.txt of a content pack):
// first the whole text, then the catalog's patterns ("Level {0}", whose holes are looked up in their
// turn), then the text's lines and sentences one by one. Text nobody has translated yet stays English.
//
// A catalog line is  key <TAB> translation.  A key is the English text with its changing parts
// written {0}, {1}, ... in the order they appear; the translation places them where its own grammar
// wants them, and {0|one|few|many} picks a word form by the number in hole 0. \n, \t and \\ are
// written out. Lines that begin with # are notes. Keys are matched without regard to letter case or
// to spaces at their ends.
//
// A translation may end with notes about the word: {=f} gives its class (its gender, say; @tags m f n
// at the catalog's head lists the classes) and {:dative=dem Wald} another form of it. A sentence asks
// for them with {0~neuer|neue|neues} (by the class of the word in hole 0) and {0:dative};
// {1:one|few|many#0} asks for the form named by the number in hole 0. A phrase built around a hole
// has that hole's class. "@name <TAB> kro <TAB> ..." lines spell the syllables of the game's made-up
// names in the language's own writing.
//
// Code that cuts text up before drawing it (its own line wrapping, a chat line drawn word by word)
// translates first with tr() or plain(): tr() leads its result with Mark, which tells the font the
// text is already in the player's language, so a translated word is never looked up as English.
#pragma once
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace plasma {
namespace lang {

// Leads (or lies anywhere inside) text that is already in the player's language. Never drawn.
constexpr wchar_t Mark = L'\xE000';

struct Tongue {
    const wchar_t *code;    // the catalog's file name: <code>.txt
    const wchar_t *name;    // in its own writing, for the Options list
    const wchar_t *english; // for notes and logs
};

// The languages, English first; Options::language is an index into them.
int count();
const Tongue &tongue(int index);
int current();
// The folder that holds the catalogs and fonts.txt (Options::load gives it once).
void folder(const std::wstring &path);
// Chooses the language (out-of-range reads as English) and loads its catalog.
void select(int index);
// A language other than English is chosen and its catalog is loaded.
bool active();
// active(), or a trace of the game's text is being written (NOVA_LANG_TRACE): the font asks shown().
bool watching();
// Rises whenever the language changes: text measured earlier has a different width now.
unsigned epoch();

// The text in the player's language, led by Mark (the text itself while English is chosen).
std::wstring tr(const std::wstring &text);
// The same without Mark, for code that counts or cuts characters; mark each piece before drawing it.
std::wstring plain(const std::wstring &text);
inline std::wstring marked(const std::wstring &text) { return active() && !text.empty() ? Mark + text : text; }
// Text without any Mark (what the font draws).
std::wstring unmarked(const std::wstring &text);

// While one lives, text on this thread is shown as it is (what the player types, a player's name).
struct Raw {
    explicit Raw(bool on = true);
    ~Raw();
    Raw(const Raw &) = delete;
    Raw &operator=(const Raw &) = delete;

private:
    bool m_on;
};

// Whether a line may be broken between these two characters without a space (Chinese, Japanese).
bool breakable(wchar_t before, wchar_t after);
// Whether any character of the text allows such a break.
bool unspaced(const std::wstring &text);
// Text (already in the player's language) cut into lines no wider than width, at spaces, at newlines
// and where breakable() allows; measure gives the width of a line. Each line comes back marked.
// most > 0 keeps that many lines and ends the last with "...".
std::vector<std::wstring> wrap(const std::wstring &text, float width,
                               const std::function<float(const std::wstring &)> &measure, std::size_t most = 0);

// A sentence the game holds word by word (speech), some words coloured. sentence() puts it into the
// player's language as a whole: the catalog's key is the sentence with single spaces and each coloured
// run in brackets ("Look at your [map]!"), and so is its translation, whose brackets take the colours
// in the same order ([2:text] names the English sentence's second coloured run). The words come back
// marked and ready to draw; glued ones follow the word before without a space.
struct Word {
    std::wstring text;
    int style = 0; // 0 plain; any other number is the caller's own colour
    bool glued = false;
};
void sentence(std::vector<Word> &words);

// The font's side (ScalableFont.cpp).
// The text to draw for source: its translation, or source without marks. changed is set when the
// result differs from the source text in more than marks.
std::wstring shown(const std::wstring &source, bool *changed = nullptr);
// How far translated text may outgrow the English it replaces before the font narrows its letters:
// allowed width = max(source * wide, source + grow * letter height); never narrower than least.
struct Fit {
    float wide, grow, least;
};
Fit fit();

}
}
