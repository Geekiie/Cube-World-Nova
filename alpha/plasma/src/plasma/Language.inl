// Language.inl: the catalogs, the lookup and the fonts for other writing systems (see Language.h).
// Compiled once, as part of ScalableFont.cpp.
#include "plasma/Language.h"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cwctype>
#include <fstream>
#include <map>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include <ft2build.h>
#include FT_FREETYPE_H

namespace plasma {
namespace lang {
namespace {

// English first. The order is saved in options.cfg (language <index>): add new languages at the end.
const Tongue Tongues[] = {
    {L"en", L"English", L"English"},
    {L"es", L"Espa\x00F1ol", L"Spanish"},
    {L"fr", L"Fran\x00E7" L"ais", L"French"},
    {L"de", L"Deutsch", L"German"},
    {L"it", L"Italiano", L"Italian"},
    {L"pt", L"Portugu\x00EAs (Brasil)", L"Portuguese (Brazil)"},
    {L"nl", L"Nederlands", L"Dutch"},
    {L"sv", L"Svenska", L"Swedish"},
    {L"pl", L"Polski", L"Polish"},
    {L"tr", L"T\x00FCrk\x00E7" L"e", L"Turkish"},
    {L"id", L"Bahasa Indonesia", L"Indonesian"},
    {L"vi", L"Ti\x1EBFng Vi\x1EC7t", L"Vietnamese"},
    {L"ru", L"\x0420\x0443\x0441\x0441\x043A\x0438\x0439", L"Russian"},
    {L"uk", L"\x0423\x043A\x0440\x0430\x0457\x043D\x0441\x044C\x043A\x0430", L"Ukrainian"},
    {L"ja", L"\x65E5\x672C\x8A9E", L"Japanese"},
    {L"ko", L"\xD55C\xAD6D\xC5B4", L"Korean"},
    {L"zh-Hans", L"\x7B80\x4F53\x4E2D\x6587", L"Chinese (Simplified)"},
    {L"zh-Hant", L"\x7E41\x9AD4\x4E2D\x6587", L"Chinese (Traditional)"},
};
enum { TongueCount = sizeof(Tongues) / sizeof(Tongues[0]) };

// In a folded key a hole is this character, whatever its number.
constexpr wchar_t Hole = L'\x01';
enum { CacheMost = 24000, MatchBudget = 60000, DeepMost = 4 };

using Forms = std::vector<std::pair<std::wstring, std::wstring>>;
// A translation: the text, the word's class ({=f}: its gender, say) and its other forms
// ({:dative=dem Wald}) for the sentences that ask for one.
struct Entry {
    std::wstring out; // holes written {n}, {n|one|many}, {n~by class}, {n:form}
    std::wstring tag;
    Forms forms;
    std::wstring need; // the inside of a {!...} note
};
enum Need { NeedNothing, NeedKnown, NeedWord, NeedOne };
struct Pattern : Entry {
    int literal = 0; // letters of the key outside its holes
    int holes = 0;
    // {!}: the pattern holds only when every hole is itself found ("shabby {0}" before an item's name);
    // {!w}: only when every hole is one capitalised word that is no key itself ("{0} City" after a
    // made-up name, not "Open City");
    // {!1}: only when at least one hole is found ("{0}'s brilliant {1}": a name and an item).
    Need need = NeedNothing;
};
struct Node {
    std::vector<std::pair<wchar_t, int>> next;
    int pattern = -1;
    int find(wchar_t c) const
    {
        for (const auto &n : next)
            if (n.first == c) return n.second;
        return -1;
    }
};
enum Plural { PluralOne, PluralTwo, PluralFrench, PluralRussian, PluralPolish };
struct Catalog {
    std::unordered_map<std::wstring, Entry> exact; // folded key -> translation
    std::vector<std::wstring> tags;                // @tags m f n: the order {n~a|b|c} lists its forms in
    std::vector<std::wstring> tagLike;             // "mv=m": a class that takes m's form where a list is too short
    std::unordered_map<std::wstring, std::wstring> sounds; // @name: a syllable of the game's made-up names
    size_t soundMost = 0;
    std::vector<Pattern> patterns;
    std::vector<Node> trie;
    Plural plural = PluralTwo;
    bool dottedI = false; // Turkish: i is written with its dot in capitals too
    Fit fit{1.15f, 3.0f, 0.62f};
};
struct FontFile {
    std::wstring tongues; // ",ja,ko," or "*": the languages that look in this font first
    std::wstring path;
    int index = 0;
    float scale = 1.0f, rise = 0.0f;
    FT_Face face = nullptr;
    bool tried = false;
    std::vector<unsigned char> data;
};
enum Outcome { Miss, Neutral, Hit, Partial };
struct Cached {
    std::wstring out;
    Outcome outcome = Miss;
    std::wstring tag;
    Forms forms;
};
struct State {
    std::recursive_mutex lock;
    std::wstring folder;
    int current = 0;
    std::atomic<bool> active{false};
    std::atomic<bool> tracing{false};
    std::atomic<unsigned> epoch{0};
    Catalog catalog;
    std::unordered_map<std::wstring, Cached> cache;
    std::vector<FontFile> fonts;
    std::vector<int> chain; // indices into fonts, in the order the chosen language looks
    std::unordered_map<unsigned, int> glyphFont; // character -> index into fonts, or -1
    bool fontsRead = false;
    FILE *trace = nullptr;
    bool traceTried = false;
    std::unordered_set<std::wstring> traced;
};
State &state()
{
    static State *s = new State; // never destroyed: text is drawn until the process ends
    return *s;
}
thread_local int rawDepth = 0;

std::wstring widen(const std::string &utf8)
{
    if (utf8.empty()) return std::wstring();
    const int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), nullptr, 0);
    std::wstring wide(size_t(n > 0 ? n : 0), L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), &wide[0], n);
    return wide;
}
std::string narrow(const std::wstring &wide)
{
    if (wide.empty()) return std::string();
    const int n = WideCharToMultiByte(CP_UTF8, 0, wide.data(), int(wide.size()), nullptr, 0, nullptr, nullptr);
    std::string utf8(size_t(n > 0 ? n : 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, wide.data(), int(wide.size()), &utf8[0], n, nullptr, nullptr);
    return utf8;
}
// \n, \t and \\ of a catalog line.
std::wstring unescaped(const std::wstring &text)
{
    std::wstring out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == L'\\' && i + 1 < text.size()) {
            const wchar_t c = text[++i];
            out += c == L'n' ? L'\n' : c == L't' ? L'\t' : c;
        } else
            out += text[i];
    }
    return out;
}
std::string escaped(const std::wstring &text)
{
    std::string out;
    for (char c : narrow(text)) {
        if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c == '\\') out += "\\\\";
        else out += c;
    }
    return out;
}
wchar_t lower(wchar_t c)
{
    if (c >= L'A' && c <= L'Z') return wchar_t(c + 32);
    if (c < 0x80) return c;
    if (c == 0x2019 || c == 0x2018) return L'\''; // curly apostrophes read as the plain one
    return wchar_t(std::towlower(c));
}
std::wstring folded(const std::wstring &text)
{
    std::wstring out(text);
    for (wchar_t &c : out) c = lower(c);
    return out;
}
bool blank(wchar_t c) { return c == L' ' || c == L'\t' || c == L'\r'; }
// The text without the spaces at its ends, which are given back in lead and tail.
std::wstring trimmed(const std::wstring &text, std::wstring &lead, std::wstring &tail)
{
    size_t a = 0, b = text.size();
    while (a < b && blank(text[a])) ++a;
    while (b > a && blank(text[b - 1])) --b;
    lead = text.substr(0, a);
    tail = text.substr(b);
    return text.substr(a, b - a);
}
bool lettered(const std::wstring &text)
{
    for (wchar_t c : text)
        if ((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') || (c >= 0xC0 && std::iswalpha(c))) return true;
    return false;
}

// ---------------------------------------------------------------------------------------------
// Catalogs.

// A key's holes ({0}, {1}, ... in order) become Hole; false when the key has none.
bool keyHoles(const std::wstring &key, std::wstring &out, int &holes, int &literal)
{
    out.clear();
    holes = literal = 0;
    for (size_t i = 0; i < key.size(); ++i) {
        if (key[i] == L'{' && i + 2 < key.size() && key[i + 1] >= L'0' && key[i + 1] <= L'9' && key[i + 2] == L'}') {
            // Two holes side by side cannot be told apart: they read as one.
            if (out.empty() || out.back() != Hole) out += Hole;
            ++holes;
            i += 2;
        } else {
            out += lower(key[i]);
            if (!blank(key[i])) ++literal;
        }
    }
    return holes > 0;
}
// Takes the notes off a translation's end: {=class} and {:form=text}.
Entry entryOf(const std::wstring &value)
{
    Entry e;
    size_t cut = std::wstring::npos;
    for (size_t i = 0; i + 2 < value.size(); ++i)
        if (value[i] == L'{' && (value[i + 1] == L'=' || value[i + 1] == L':' ||
                                 (value[i + 1] == L'!' && (value[i + 2] == L'}' || value[i + 2] == L'w' || value[i + 2] == L'1')))) {
            cut = i;
            break;
        }
    if (cut == std::wstring::npos) {
        e.out = value;
        return e;
    }
    e.out = value.substr(0, cut);
    while (!e.out.empty() && blank(e.out.back())) e.out.pop_back();
    size_t i = cut;
    while (i < value.size()) {
        if (value[i] != L'{') {
            ++i;
            continue;
        }
        int depth = 0;
        size_t close = i;
        for (; close < value.size(); ++close) {
            if (value[close] == L'{') ++depth;
            else if (value[close] == L'}' && --depth == 0) break;
        }
        if (close >= value.size()) break;
        const std::wstring inside = value.substr(i + 2, close - i - 2);
        if (value[i + 1] == L'=')
            e.tag = inside;
        else if (value[i + 1] == L'!')
            e.need = L"!" + inside;
        else if (value[i + 1] == L':') {
            const size_t eq = inside.find(L'=');
            if (eq != std::wstring::npos) e.forms.emplace_back(inside.substr(0, eq), inside.substr(eq + 1));
        }
        i = close + 1;
    }
    return e;
}
void addPattern(Catalog &c, const std::wstring &key, const Entry &out, int holes, int literal)
{
    if (c.trie.empty()) c.trie.emplace_back();
    int at = 0;
    for (wchar_t ch : key) {
        int to = c.trie[at].find(ch);
        if (to < 0) {
            to = int(c.trie.size());
            c.trie[at].next.emplace_back(ch, to);
            c.trie.emplace_back();
        }
        at = to;
    }
    if (c.trie[at].pattern >= 0) return; // the first of two equal keys stands
    c.trie[at].pattern = int(c.patterns.size());
    Pattern p;
    static_cast<Entry &>(p) = out;
    p.need = out.need == L"!" ? NeedKnown : out.need == L"!w" ? NeedWord : out.need == L"!1" ? NeedOne : NeedNothing;
    p.holes = holes;
    p.literal = literal;
    c.patterns.push_back(p);
}
Plural pluralOf(const std::wstring &code)
{
    if (code == L"ru" || code == L"uk") return PluralRussian;
    if (code == L"pl") return PluralPolish;
    if (code == L"fr" || code == L"pt") return PluralFrench;
    if (code == L"ja" || code == L"ko" || code == L"zh-Hans" || code == L"zh-Hant" || code == L"vi" ||
        code == L"id" || code == L"tr")
        return PluralOne;
    return PluralTwo;
}
bool readCatalog(const std::wstring &file, const std::wstring &code, Catalog &c)
{
    std::ifstream in(file.c_str(), std::ios::binary);
    if (!in) return false;
    std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (bytes.size() >= 3 && (unsigned char)bytes[0] == 0xEF && (unsigned char)bytes[1] == 0xBB &&
        (unsigned char)bytes[2] == 0xBF)
        bytes.erase(0, 3);
    c = Catalog();
    c.plural = pluralOf(code);
    c.dottedI = code == L"tr";
    c.trie.emplace_back();
    size_t at = 0;
    while (at < bytes.size()) {
        size_t end = bytes.find('\n', at);
        if (end == std::string::npos) end = bytes.size();
        size_t stop = end;
        if (stop > at && bytes[stop - 1] == '\r') --stop;
        const std::string line = bytes.substr(at, stop - at);
        at = end + 1;
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == '@') {
            // @fit <wide> <grow> <least>
            float a = 0, b = 0, d = 0;
            if (std::sscanf(line.c_str(), "@fit %f %f %f", &a, &b, &d) == 3 && a >= 1.f && d > .2f && d <= 1.f)
                c.fit = Fit{a, b, d};
            else if (line.compare(0, 6, "@tags ") == 0) {
                // @tags m f n p
                std::wstring word;
                for (wchar_t ch : widen(line.substr(6)) + L" ")
                    if (blank(ch)) {
                        if (!word.empty()) {
                            const size_t is = word.find(L'=');
                            c.tags.push_back(word.substr(0, is));
                            c.tagLike.push_back(is == std::wstring::npos ? std::wstring() : word.substr(is + 1));
                        }
                        word.clear();
                    } else
                        word += ch;
            } else if (line.compare(0, 6, "@name\t") == 0) {
                // @name <TAB> syllable <TAB> the same in this language's writing
                const size_t second = line.find('\t', 6);
                if (second != std::string::npos && second > 6 && second + 1 < line.size()) {
                    const std::wstring from = folded(widen(line.substr(6, second - 6)));
                    c.sounds.emplace(from, widen(line.substr(second + 1)));
                    c.soundMost = (std::max)(c.soundMost, from.size());
                }
            }
            continue;
        }
        const size_t tab = line.find('\t');
        if (tab == std::string::npos || tab == 0 || tab + 1 >= line.size()) continue;
        std::wstring lead, tail;
        const std::wstring key = trimmed(unescaped(widen(line.substr(0, tab))), lead, tail);
        const std::wstring value = trimmed(unescaped(widen(line.substr(tab + 1))), lead, tail);
        if (key.empty() || value.empty()) continue;
        const Entry out = entryOf(value);
        std::wstring holed;
        int holes = 0, literal = 0;
        if (keyHoles(key, holed, holes, literal)) {
            if (literal >= 1) addPattern(c, holed, out, holes, literal);
        } else
            c.exact.emplace(holed, out);
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// The lookup.

Cached resolve(State &s, const std::wstring &text, int depth);

int pluralForm(Plural rule, long long n, int forms)
{
    if (forms <= 1) return 0;
    if (n < 0) n = -n;
    int form = 0; // 0 one, 1 few (or other), 2 many
    switch (rule) {
    case PluralOne: form = forms - 1; break;
    case PluralTwo: form = n == 1 ? 0 : forms - 1; break;
    case PluralFrench: form = n <= 1 ? 0 : forms - 1; break;
    case PluralRussian:
        form = (n % 10 == 1 && n % 100 != 11) ? 0 : (n % 10 >= 2 && n % 10 <= 4 && !(n % 100 >= 12 && n % 100 <= 14)) ? 1 : 2;
        break;
    case PluralPolish:
        form = n == 1 ? 0 : (n % 10 >= 2 && n % 10 <= 4 && !(n % 100 >= 12 && n % 100 <= 14)) ? 1 : 2;
        break;
    }
    return form >= forms ? forms - 1 : form;
}
// The first whole number written in the text (-1 when it has none).
long long numberIn(const std::wstring &text)
{
    for (size_t i = 0; i < text.size(); ++i)
        if (text[i] >= L'0' && text[i] <= L'9') {
            long long n = 0;
            for (; i < text.size() && ((text[i] >= L'0' && text[i] <= L'9') || text[i] == L','); ++i)
                if (text[i] != L',' && n < 100000000000LL) n = n * 10 + (text[i] - L'0');
            return n;
        }
    return -1;
}
// A pattern's translation with its holes filled:
//   {n}            the hole's own translation
//   {n|a|b|c}      the word form for the number in hole n
//   {n~a|b|c}      the form for the class of the word in hole n, in the order of @tags
//                  (@tags m f p 0 mv=m: 0 is "a word of no class", mv falls back to m's form)
//   {n:form}       the hole's translation in that form (its plain one when it has none)
//   {n:a|b|c#m}    the form named for the number in hole m
struct Fill {
    State &s;
    const std::vector<std::wstring> &holes;
    int depth;
    std::vector<Cached> shownHole;
    std::vector<char> ready;
    const Cached &hole(size_t n)
    {
        if (!ready[n]) {
            shownHole[n] = resolve(s, holes[n], depth + 1);
            ready[n] = 1;
        }
        return shownHole[n];
    }
};
std::vector<std::wstring> barred(const std::wstring &text)
{
    std::vector<std::wstring> forms;
    size_t from = 0;
    for (;;) {
        const size_t bar = text.find(L'|', from);
        forms.push_back(text.substr(from, bar == std::wstring::npos ? std::wstring::npos : bar - from));
        if (bar == std::wstring::npos) break;
        from = bar + 1;
    }
    return forms;
}
std::wstring filled(Fill &f, const std::wstring &t)
{
    std::wstring out;
    for (size_t i = 0; i < t.size(); ++i) {
        if (t[i] == L'{' && i + 2 < t.size() && t[i + 1] >= L'0' && t[i + 1] <= L'9' &&
            (t[i + 2] == L'}' || t[i + 2] == L'|' || t[i + 2] == L'~' || t[i + 2] == L':')) {
            const size_t n = size_t(t[i + 1] - L'0');
            const size_t close = t.find(L'}', i);
            if (close != std::wstring::npos && n < f.holes.size()) {
                const wchar_t kind = t[i + 2];
                std::wstring inside = kind == L'}' ? std::wstring() : t.substr(i + 3, close - i - 3);
                if (kind == L'}')
                    out += f.hole(n).out;
                else if (kind == L'|') {
                    const std::vector<std::wstring> forms = barred(inside);
                    const long long number = numberIn(f.holes[n]);
                    out += forms[size_t(number < 0 ? int(forms.size()) - 1
                                                   : pluralForm(f.s.catalog.plural, number, int(forms.size())))];
                } else if (kind == L'~') {
                    const std::vector<std::wstring> forms = barred(inside);
                    // The form for the hole's class; a class written "mv=m" takes m's form in a list too
                    // short for its own; a word of no class takes the form of the class named 0, if any.
                    std::wstring tag = f.hole(n).tag;
                    if (tag.empty()) tag = L"0";
                    const std::vector<std::wstring> &tags = f.s.catalog.tags;
                    size_t pick = 0;
                    for (int turn = 0; turn < 3; ++turn) {
                        size_t k = 0;
                        while (k < tags.size() && tags[k] != tag) ++k;
                        if (k < forms.size() && k < tags.size()) {
                            pick = k;
                            break;
                        }
                        if (k >= tags.size() || f.s.catalog.tagLike[k].empty()) break;
                        tag = f.s.catalog.tagLike[k];
                    }
                    out += forms[pick];
                } else {
                    size_t by = std::wstring::npos;
                    const size_t hash = inside.rfind(L'#');
                    if (hash != std::wstring::npos && hash + 2 == inside.size() && inside[hash + 1] >= L'0' &&
                        inside[hash + 1] <= L'9') {
                        by = size_t(inside[hash + 1] - L'0');
                        inside.resize(hash);
                    }
                    const std::vector<std::wstring> names = barred(inside);
                    std::wstring name = names[0];
                    if (by != std::wstring::npos && by < f.holes.size()) {
                        const long long number = numberIn(f.holes[by]);
                        name = names[size_t(number < 0 ? int(names.size()) - 1
                                                       : pluralForm(f.s.catalog.plural, number, int(names.size())))];
                    }
                    const Cached &h = f.hole(n);
                    const std::wstring *form = &h.out;
                    for (const auto &have : h.forms)
                        if (have.first == name) form = &have.second;
                    out += *form;
                }
                i = close;
                continue;
            }
        }
        out += t[i];
    }
    return out;
}
Cached filled(State &s, const Pattern &p, const std::vector<std::wstring> &holes, int depth)
{
    Fill f{s, holes, depth, std::vector<Cached>(holes.size()), std::vector<char>(holes.size(), 0)};
    Cached c;
    c.outcome = Hit;
    c.out = filled(f, p.out);
    for (const auto &form : p.forms) c.forms.emplace_back(form.first, filled(f, form.second));
    c.tag = p.tag;
    // A phrase is of the class of the word it is built around: {=1} names the hole, else the first that has one.
    if (c.tag.size() == 1 && c.tag[0] >= L'0' && c.tag[0] <= L'9') {
        const size_t n = size_t(c.tag[0] - L'0');
        c.tag = n < holes.size() ? f.hole(n).tag : std::wstring();
    } else if (c.tag.empty())
        for (size_t n = 0; n < holes.size() && c.tag.empty(); ++n) c.tag = f.hole(n).tag;
    return c;
}
// A hole takes a run of text that does not cross a line or a sentence.
bool holeMayPass(const std::wstring &text, size_t i)
{
    const wchar_t c = text[i];
    if (c == L'\n') return false;
    if ((c == L'.' || c == L'!' || c == L'?') && i + 1 < text.size() && text[i + 1] == L' ') return false;
    return true;
}
struct Match {
    State *state;
    int depth;
    const std::wstring *text;
    const Catalog *catalog;
    std::vector<std::pair<size_t, size_t>> holes, bestHoles;
    int best = -1, bestScore = -1, budget = MatchBudget;
    std::unordered_set<unsigned long long> dead;
};
// Walks the trie from node at position i; holes holds the runs taken so far.
bool walk(Match &m, int node, size_t i, int literal)
{
    if (--m.budget < 0) return false;
    const std::wstring &t = *m.text;
    const Node &n = m.catalog->trie[size_t(node)];
    bool any = false;
    if (i == t.size()) {
        if (n.pattern >= 0) {
            const int score = literal * 8 - int(m.holes.size());
            const Need need = m.catalog->patterns[size_t(n.pattern)].need;
            bool fits = true;
            if (score > m.bestScore && need != NeedNothing) {
                int known = 0;
                for (const auto &h : m.holes) {
                    const std::wstring hole = t.substr(h.first, h.second);
                    if (need == NeedWord)
                        // A made-up name: one capitalised word that the catalog does not know as a word.
                        fits = fits && hole.find(L' ') == std::wstring::npos && !hole.empty() &&
                               std::iswupper(hole[0]) && !m.catalog->exact.count(folded(hole));
                    else {
                        const Outcome found = resolve(*m.state, hole, m.depth + 1).outcome;
                        if (found == Hit) ++known;
                        if (need == NeedKnown) fits = fits && (found == Hit || found == Neutral);
                    }
                }
                if (need == NeedOne) fits = known > 0;
            }
            if (!fits) return false;
            if (score > m.bestScore) {
                m.bestScore = score;
                m.best = n.pattern;
                m.bestHoles = m.holes;
            }
            return true;
        }
        return false;
    }
    const unsigned long long key = (unsigned long long)(unsigned)node << 32 | (unsigned long long)i;
    if (m.dead.count(key)) return false;
    const int direct = n.find(lower(t[i]));
    if (direct >= 0 && walk(m, direct, i + 1, literal + (blank(t[i]) ? 0 : 1))) any = true;
    const int hole = n.find(Hole);
    if (hole >= 0) {
        const Node &after = m.catalog->trie[size_t(hole)];
        for (size_t end = i + 1; end <= t.size(); ++end) {
            if (!holeMayPass(t, end - 1)) break;
            const bool here = end == t.size() ? after.pattern >= 0 : after.find(lower(t[end])) >= 0;
            if (!here) continue;
            // A hole never ends inside a word: "{0}On" (a switch glued to its label) must not read "Sanron"
            // as "Sanr" + "On", nor "{0}Elf" read "Shelf". Text that goes on in small letters is one word.
            if (end < t.size() && std::iswalpha(t[end - 1]) && std::iswlower(t[end])) continue;
            m.holes.emplace_back(i, end - i);
            if (walk(m, hole, end, literal)) any = true;
            m.holes.pop_back();
            if (m.budget < 0) break;
        }
    }
    if (!any) m.dead.insert(key);
    return any;
}
bool matchPattern(State &s, const std::wstring &core, Cached &out, int depth)
{
    const Catalog &c = s.catalog;
    if (c.patterns.empty() || core.size() > 600) return false;
    Match m;
    m.state = &s;
    m.depth = depth;
    m.text = &core;
    m.catalog = &c;
    walk(m, 0, 0, 0);
    if (m.best < 0) return false;
    std::vector<std::wstring> holes;
    for (const auto &h : m.bestHoles) holes.push_back(core.substr(h.first, h.second));
    out = filled(s, c.patterns[size_t(m.best)], holes, depth);
    return true;
}
// The whole text as one catalog entry.
// A made-up name (Lerin, Kroton) in this language's writing: every syllable must be a known one.
bool sounded(const Catalog &c, const std::wstring &core, std::wstring &out)
{
    if (c.sounds.empty() || core.size() < 2 || core.size() > 24) return false;
    if (!(core[0] >= L'A' && core[0] <= L'Z')) return false;
    for (size_t i = 1; i < core.size(); ++i)
        if (!(core[i] >= L'a' && core[i] <= L'z')) return false;
    const std::wstring low = folded(core);
    // best[i]: the fewest syllables that spell low[i..]; -1 when none do.
    std::vector<int> best(low.size() + 1, -1), length(low.size() + 1, 0);
    best[low.size()] = 0;
    for (size_t i = low.size(); i-- > 0;)
        for (size_t n = (std::min)(c.soundMost, low.size() - i); n >= 1; --n) {
            if (best[i + n] < 0 || !c.sounds.count(low.substr(i, n))) continue;
            if (best[i] < 0 || best[i + n] + 1 < best[i]) {
                best[i] = best[i + n] + 1;
                length[i] = int(n);
            }
        }
    if (best[0] < 0 || best[0] > 4) return false;
    out.clear();
    for (size_t i = 0; i < low.size(); i += size_t(length[i])) out += c.sounds.find(low.substr(i, size_t(length[i])))->second;
    // Syllables are written in lower case; a name starts with a capital (Санрон, Lerin).
    if (!out.empty()) {
        wchar_t &first = out[0];
        if ((first >= L'a' && first <= L'z') || (first >= 0x430 && first <= 0x44F)) first = wchar_t(first - 0x20);
        else if (first >= 0x450 && first <= 0x45F) first = wchar_t(first - 0x50);
        else if (first == 0x491) first = 0x490;
    }
    return true;
}
bool whole(State &s, const std::wstring &core, Cached &out, int depth)
{
    const auto exact = s.catalog.exact.find(folded(core));
    if (exact != s.catalog.exact.end()) {
        out.out = exact->second.out;
        out.tag = exact->second.tag;
        out.forms = exact->second.forms;
        return true;
    }
    if (matchPattern(s, core, out, depth)) return true;
    return sounded(s.catalog, core, out.out);
}
struct Cut {
    std::vector<std::wstring> parts, joins; // joins[i] follows parts[i]
};
// Cuts at every sep; keep = how many of sep's first characters stay with the part before it.
bool cutAt(const std::wstring &text, const std::wstring &sep, size_t keep, Cut &cut)
{
    cut.parts.clear();
    cut.joins.clear();
    size_t from = 0;
    for (;;) {
        const size_t at = text.find(sep, from);
        if (at == std::wstring::npos) break;
        cut.parts.push_back(text.substr(from, at + keep - from));
        cut.joins.push_back(sep.substr(keep));
        from = at + sep.size();
    }
    if (cut.parts.empty()) return false;
    cut.parts.push_back(text.substr(from));
    cut.joins.push_back(std::wstring());
    return true;
}
// Sentences: cut after ". ", "! " and "? ".
bool cutSentences(const std::wstring &text, Cut &cut)
{
    cut.parts.clear();
    cut.joins.clear();
    size_t from = 0;
    for (size_t i = 0; i + 1 < text.size(); ++i)
        if ((text[i] == L'.' || text[i] == L'!' || text[i] == L'?') && text[i + 1] == L' ') {
            cut.parts.push_back(text.substr(from, i + 1 - from));
            cut.joins.push_back(L" ");
            from = i + 2;
        }
    if (cut.parts.empty()) return false;
    cut.parts.push_back(text.substr(from));
    cut.joins.push_back(std::wstring());
    return true;
}
// Resolves each part; outcome Hit when every part with letters was found, Partial when some were.
Cached joined(State &s, const Cut &cut, int depth)
{
    Cached result;
    int hits = 0, misses = 0;
    for (size_t i = 0; i < cut.parts.size(); ++i) {
        const Cached part = resolve(s, cut.parts[i], depth + 1);
        if (part.outcome == Hit) ++hits;
        else if (part.outcome == Partial) ++hits, ++misses;
        else if (part.outcome == Miss) ++misses;
        result.out += part.out;
        result.out += cut.joins[i];
    }
    result.outcome = !hits ? Miss : misses ? Partial : Hit;
    return result;
}
Cached resolve(State &s, const std::wstring &text, int depth)
{
    Cached result;
    result.out = text;
    if (!lettered(text)) {
        result.outcome = Neutral;
        return result;
    }
    const auto known = s.cache.find(text);
    if (known != s.cache.end()) return known->second;
    std::wstring lead, tail;
    Cached out;
    const std::wstring core = trimmed(text, lead, tail);
    if (whole(s, core, out, depth)) {
        result = out;
        result.out = lead + out.out + tail;
        result.outcome = Hit;
    } else if (depth < DeepMost) {
        Cut cut;
        Cached best;
        bool have = false;
        auto consider = [&](const Cached &c) {
            if (c.outcome == Hit) {
                best = c;
                have = true;
                return true;
            }
            if (c.outcome == Partial && !have) {
                best = c;
                have = true;
            }
            return false;
        };
        bool done = false;
        // "Quoted" and (bracketed) text: what stands inside.
        if (core.size() > 2 && ((core.front() == L'"' && core.back() == L'"' && core.find(L'"', 1) == core.size() - 1) ||
                                (core.front() == L'(' && core.back() == L')' && core.find(L')') == core.size() - 1))) {
            const Cached inside = resolve(s, core.substr(1, core.size() - 2), depth + 1);
            if (inside.outcome == Hit || inside.outcome == Partial) {
                best = inside;
                best.out = core.front() + inside.out + core.back();
                have = true;
                done = true;
            }
        }
        if (!done && cutAt(core, L"\n", 0, cut)) {
            // Lines stand each for itself: whatever was found is shown.
            best = joined(s, cut, depth);
            have = best.outcome != Miss;
            done = true;
        }
        if (!done && cutSentences(core, cut)) done = consider(joined(s, cut, depth));
        static const struct { const wchar_t *sep; size_t keep; } seps[] = {
            {L" - ", 0}, {L" | ", 0}, {L": ", 1}, {L": ", 0}, {L"; ", 1}, {L", ", 0}, {L" / ", 0}};
        // "Name (note)": the name and the note.
        if (!done && core.size() > 3 && core.back() == L')') {
            const size_t open = core.rfind(L" (");
            if (open != std::wstring::npos && open > 0) {
                cut.parts = {core.substr(0, open), core.substr(open + 2, core.size() - open - 3)};
                cut.joins = {L" (", L")"};
                done = consider(joined(s, cut, depth));
            }
        }
        for (size_t i = 0; !done && i < sizeof(seps) / sizeof(seps[0]); ++i)
            if (cutAt(core, seps[i].sep, seps[i].keep, cut)) done = consider(joined(s, cut, depth));
        // "Armor 1.7", "Haircut 1/20", "0 items", "Cotton Shoulder Armor +7": text the game writes out with
        // its numbers already in. The words are looked up; the numbers around them stay as they are.
        if (!done) {
            auto numeric = [](const std::wstring &w) {
                bool digit = false;
                for (wchar_t c : w) {
                    if (c >= L'0' && c <= L'9') digit = true;
                    else if (!(c == L'+' || c == L'-' || c == L'.' || c == L',' || c == L'/' || c == L':' || c == L'%' ||
                               c == L'x' || c == L'\x00d7' || c == L'\x00b0'))
                        return false;
                }
                return digit;
            };
            size_t a = 0, b = core.size();
            for (;;) {
                const size_t space = core.find(L' ', a);
                if (space == std::wstring::npos || space >= b || !numeric(core.substr(a, space - a))) break;
                a = space;
                while (a < b && core[a] == L' ') ++a;
            }
            while (b > a) {
                const size_t space = core.rfind(L' ', b - 1);
                if (space == std::wstring::npos || space < a || !numeric(core.substr(space + 1, b - space - 1))) break;
                b = space;
                while (b > a && core[b - 1] == L' ') --b;
            }
            if (b > a && (a > 0 || b < core.size())) {
                const Cached words = resolve(s, core.substr(a, b - a), depth + 1);
                if (words.outcome == Hit || words.outcome == Partial) {
                    best = words;
                    best.out = core.substr(0, a) + words.out + core.substr(b);
                    have = true;
                    done = true;
                }
            }
        }
        if (have) {
            result.out = lead + best.out + tail;
            result.outcome = best.outcome;
        }
    }
    if (s.cache.size() < size_t(CacheMost)) s.cache.emplace(text, result);
    return result;
}

void openTrace(State &s)
{
    if (s.traceTried) return;
    s.traceTried = true;
    wchar_t path[1024];
    const DWORD n = GetEnvironmentVariableW(L"NOVA_LANG_TRACE", path, 1024);
    if (!n || n >= 1024) return;
    s.trace = _wfopen(path, L"wb");
    s.tracing = s.trace != nullptr;
}
void trace(State &s, const std::wstring &source, const Cached &c)
{
    if (!s.trace || c.outcome == Neutral || s.traced.size() > 200000 || !s.traced.insert(source).second) return;
    const char mark = !s.active ? 'E' : c.outcome == Hit ? 'H' : c.outcome == Partial ? 'P' : 'M';
    std::fprintf(s.trace, "%c\t%s\t%s\n", mark, escaped(source).c_str(), escaped(c.out).c_str());
    std::fflush(s.trace);
}
// Turkish capitals: i keeps its dot, the dotless letter is the plain capital.
void dotted(std::wstring &text)
{
    for (wchar_t &c : text) {
        if (c == L'i') c = L'\x0130';
        else if (c == L'\x0131') c = L'I';
    }
}

// ---------------------------------------------------------------------------------------------
// Fonts for the letters the game's own font does not have.

std::wstring expanded(const std::wstring &path)
{
    wchar_t out[1024];
    const DWORD n = ExpandEnvironmentStringsW(path.c_str(), out, 1024);
    return n && n < 1024 ? std::wstring(out) : path;
}
void readFonts(State &s)
{
    if (s.fontsRead) return;
    s.fontsRead = true;
    s.fonts.clear();
    std::ifstream in((s.folder + L"\\fonts.txt").c_str(), std::ios::binary);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        // tongues <TAB> file <TAB> face index <TAB> scale <TAB> rise
        std::vector<std::string> cell;
        size_t from = 0;
        for (;;) {
            const size_t tab = line.find('\t', from);
            cell.push_back(line.substr(from, tab == std::string::npos ? std::string::npos : tab - from));
            if (tab == std::string::npos) break;
            from = tab + 1;
        }
        if (cell.size() < 2) continue;
        FontFile f;
        f.tongues = L"," + widen(cell[0]) + L",";
        f.path = expanded(widen(cell[1]));
        if (f.path.find(L':') == std::wstring::npos && f.path.rfind(L"\\\\", 0) != 0) f.path = s.folder + L"\\" + f.path;
        if (cell.size() > 2) f.index = std::atoi(cell[2].c_str());
        if (cell.size() > 3) f.scale = float(std::atof(cell[3].c_str()));
        if (cell.size() > 4) f.rise = float(std::atof(cell[4].c_str()));
        if (f.scale < .2f || f.scale > 4.f) f.scale = 1.f;
        s.fonts.push_back(std::move(f));
    }
}
void orderFonts(State &s)
{
    s.chain.clear();
    s.glyphFont.clear();
    const std::wstring mine = std::wstring(L",") + Tongues[s.current].code + L",";
    for (int pass = 0; pass < 2; ++pass)
        for (size_t i = 0; i < s.fonts.size(); ++i) {
            const bool first = s.fonts[i].tongues == L",*," || s.fonts[i].tongues.find(mine) != std::wstring::npos;
            if (first == (pass == 0)) s.chain.push_back(int(i));
        }
}
FT_Face faceOf(State &s, FT_Library library, FontFile &f)
{
    if (f.tried) return f.face;
    f.tried = true;
    std::ifstream in(f.path.c_str(), std::ios::binary);
    if (!in) return nullptr;
    f.data.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (f.data.empty() || FT_New_Memory_Face(library, f.data.data(), FT_Long(f.data.size()), f.index, &f.face)) {
        f.face = nullptr;
        f.data.clear();
        f.data.shrink_to_fit();
    }
    (void)s;
    return f.face;
}

}

// The font that has a character the game's own font lacks (ScalableFont.cpp); nullptr when none has.
struct Fallback {
    FT_Face face;
    float scale; // of the letter size
    float rise;  // upward shift, in letter sizes
};
bool fallback(FT_Library library, unsigned character, Fallback &out)
{
    State &s = state();
    std::lock_guard<std::recursive_mutex> hold(s.lock);
    if (!s.fontsRead) {
        readFonts(s);
        orderFonts(s);
    }
    int found = -1;
    const auto known = s.glyphFont.find(character);
    if (known != s.glyphFont.end())
        found = known->second;
    else {
        for (int i : s.chain) {
            FT_Face face = faceOf(s, library, s.fonts[size_t(i)]);
            if (face && FT_Get_Char_Index(face, character)) {
                found = i;
                break;
            }
        }
        s.glyphFont.emplace(character, found);
    }
    if (found < 0) return false;
    const FontFile &f = s.fonts[size_t(found)];
    out.face = f.face;
    out.scale = f.scale;
    out.rise = f.rise;
    return true;
}

// ---------------------------------------------------------------------------------------------
// Language.h.

int count() { return TongueCount; }
const Tongue &tongue(int index) { return Tongues[index < 0 || index >= TongueCount ? 0 : index]; }
int current() { return state().current; }
bool active() { return state().active.load(std::memory_order_relaxed); }
bool watching()
{
    const State &s = state();
    return s.active.load(std::memory_order_relaxed) || s.tracing.load(std::memory_order_relaxed);
}
unsigned epoch() { return state().epoch.load(std::memory_order_relaxed); }
Fit fit() { return state().catalog.fit; }

void folder(const std::wstring &path)
{
    State &s = state();
    std::lock_guard<std::recursive_mutex> hold(s.lock);
    if (s.folder == path) return;
    s.folder = path;
    s.fontsRead = false;
    for (FontFile &f : s.fonts)
        if (f.face) FT_Done_Face(f.face);
    s.fonts.clear();
    s.chain.clear();
    s.glyphFont.clear();
}

void select(int index)
{
    State &s = state();
    std::lock_guard<std::recursive_mutex> hold(s.lock);
    openTrace(s);
    if (index < 0 || index >= TongueCount) index = 0;
    // NOVA_LANG (a language code) overrides the saved choice: for checks that must not touch options.cfg.
    wchar_t forced[32];
    const DWORD n = GetEnvironmentVariableW(L"NOVA_LANG", forced, 32);
    if (n && n < 32)
        for (int i = 0; i < TongueCount; ++i)
            if (!_wcsicmp(forced, Tongues[i].code)) index = i;
    s.active = false;
    s.cache.clear();
    s.catalog = Catalog();
    s.current = index;
    if (index > 0 && !s.folder.empty() &&
        readCatalog(s.folder + L"\\" + Tongues[index].code + L".txt", Tongues[index].code, s.catalog))
        s.active = true;
    if (s.trace) {
        // The first thing a trace should say: which language, from where, and whether its catalog was read.
        std::fprintf(s.trace, "#\tselect %s\tfolder %s\t%s\n", escaped(Tongues[index].code).c_str(),
                     escaped(s.folder).c_str(), s.active ? "catalog read" : index ? "no catalog" : "English");
        std::fflush(s.trace);
    }
    if (s.fontsRead) orderFonts(s);
    ++s.epoch;
}

Raw::Raw(bool on) : m_on(on)
{
    if (m_on) ++rawDepth;
}
Raw::~Raw()
{
    if (m_on) --rawDepth;
}

std::wstring unmarked(const std::wstring &text)
{
    if (text.find(Mark) == std::wstring::npos) return text;
    std::wstring out;
    out.reserve(text.size());
    for (wchar_t c : text)
        if (c != Mark) out += c;
    return out;
}

std::wstring shown(const std::wstring &source, bool *changed)
{
    if (changed) *changed = false;
    if (source.find(Mark) != std::wstring::npos) return unmarked(source);
    State &s = state();
    if (rawDepth > 0 || source.empty() || (!s.active && !s.tracing)) return source;
    std::lock_guard<std::recursive_mutex> hold(s.lock);
    if (!s.active) {
        // English, with a trace wanted: every text the game shows, once.
        if (lettered(source)) {
            Cached c;
            c.out = source;
            trace(s, source, c);
        }
        return source;
    }
    if (s.cache.size() >= size_t(CacheMost)) s.cache.clear();
    Cached c = resolve(s, source, 0);
    trace(s, source, c);
    if (c.outcome == Hit || c.outcome == Partial) {
        if (changed) *changed = true;
    }
    if (s.catalog.dottedI) dotted(c.out);
    return c.out;
}

std::wstring plain(const std::wstring &text)
{
    return shown(text, nullptr);
}

std::wstring tr(const std::wstring &text)
{
    if (text.empty()) return text;
    const std::wstring out = shown(text, nullptr);
    return active() ? Mark + out : out;
}

namespace {
bool cjk(wchar_t c)
{
    return (c >= 0x3000 && c <= 0x30FF) || (c >= 0x3400 && c <= 0x9FFF) || (c >= 0xF900 && c <= 0xFAFF) ||
           (c >= 0xFF00 && c <= 0xFF60) || (c >= 0xFFE0 && c <= 0xFFE6);
}
bool among(wchar_t c, const wchar_t *set)
{
    for (; *set; ++set)
        if (*set == c) return true;
    return false;
}
}

bool breakable(wchar_t before, wchar_t after)
{
    if (!cjk(before) && !cjk(after)) return false;
    if (before == L' ' || after == L' ' || before == L'\n' || after == L'\n') return false;
    // Nothing closing starts a line, nothing opening ends one.
    static const wchar_t closing[] = L"\x3001\x3002\xFF0C\xFF0E\xFF1A\xFF1B\xFF01\xFF1F\xFF09\x300D\x300F\x3011\x3009\x300B"
                                     L"\x3015\xFF3D\xFF5D\x30FC\x30FB\x2026\x2025\x3005\x3041\x3043\x3045\x3047\x3049"
                                     L"\x3063\x3083\x3085\x3087\x30A1\x30A3\x30A5\x30A7\x30A9\x30C3\x30E3\x30E5\x30E7"
                                     L",.!?:;)]}%";
    static const wchar_t opening[] = L"\xFF08\x300C\x300E\x3010\x3008\x300A\x3014\xFF3B\xFF5B([{";
    if (among(after, closing) || among(before, opening)) return false;
    return true;
}

bool unspaced(const std::wstring &text)
{
    for (wchar_t c : text)
        if (cjk(c)) return true;
    return false;
}

namespace {
bool tightMark(const std::wstring &word)
{
    return word.size() == 1 && among(word[0], L".-,;!?:");
}
}

void sentence(std::vector<Word> &words)
{
    if (!watching() || words.empty()) return;
    for (const Word &w : words)
        if (w.text.find(Mark) != std::wstring::npos) return; // already in the player's language
    // The sentence as the catalog writes it: words a space apart, marks tight, coloured runs in [ ].
    std::wstring source;
    std::vector<int> runs;
    int style = 0;
    bool bracketed = false, noSpace = true;
    for (const Word &w : words) {
        if (w.text.empty()) continue;
        if (w.text.find_first_of(L"[]") != std::wstring::npos) bracketed = true;
        const bool tight = tightMark(w.text) || w.glued;
        if (w.style != style && style) source += L']';
        if (!noSpace && !tight) source += L' ';
        if (w.style != style && w.style) {
            source += L'[';
            runs.push_back(w.style);
        }
        style = w.style;
        source += w.text;
        noSpace = w.text == L"-";
    }
    if (style) source += L']';
    if (bracketed && !runs.empty()) {
        // Its own brackets cannot be told from the colours': leave it as it is.
        for (Word &w : words)
            if (!tightMark(w.text) && !w.text.empty()) w.text.insert(w.text.begin(), Mark);
        return;
    }
    const std::wstring text = shown(source, nullptr);
    std::vector<Word> out;
    std::wstring word;
    int now = 0;
    size_t run = 0;
    bool spaced = true, wordSpaced = true; // a space (or the start) lies before the next letter / before this word
    auto flush = [&] {
        if (word.empty()) return;
        Word w;
        w.style = now;
        w.glued = !wordSpaced && !tightMark(word);
        w.text = tightMark(word) ? word : Mark + word;
        out.push_back(w);
        word.clear();
    };
    for (size_t i = 0; i < text.size(); ++i) {
        const wchar_t c = text[i];
        if (c == L' ' || c == L'\n' || c == L'\t') {
            flush();
            spaced = true;
            continue;
        }
        if (!runs.empty() && (c == L'[' || c == L']')) {
            flush();
            if (c == L'[') {
                now = runs[(std::min)(run, runs.size() - 1)];
                ++run;
                // [2:text] takes the colour of the English sentence's second coloured run.
                if (i + 2 < text.size() && text[i + 1] >= L'1' && text[i + 1] <= L'9' && text[i + 2] == L':') {
                    const size_t named = size_t(text[i + 1] - L'1');
                    if (named < runs.size()) now = runs[named];
                    i += 2;
                }
            } else
                now = 0;
            continue;
        }
        if (!word.empty() && breakable(word.back(), c)) flush();
        if (word.empty()) wordSpaced = spaced;
        word += c;
        spaced = false;
    }
    flush();
    if (!out.empty()) out.front().glued = false;
    words.swap(out);
}

std::vector<std::wstring> wrap(const std::wstring &all, float width,
                               const std::function<float(const std::wstring &)> &measure, std::size_t most)
{
    const std::wstring text = unmarked(all);
    const bool mark = active();
    std::vector<std::wstring> lines;
    std::wstring line, unit;
    bool spaceBefore = false; // the unit being gathered followed a space
    auto measured = [&](const std::wstring &t) { return measure(mark ? Mark + t : t); };
    auto flush = [&] {
        if (unit.empty()) return;
        const std::wstring trial = line.empty() ? unit : spaceBefore ? line + L" " + unit : line + unit;
        if (!line.empty() && measured(trial) > width) {
            lines.push_back(line);
            line = unit;
        } else
            line = trial;
        unit.clear();
    };
    for (size_t i = 0; i < text.size(); ++i) {
        const wchar_t c = text[i];
        if (c == L' ') {
            flush();
            spaceBefore = true;
        } else if (c == L'\n') {
            flush();
            if (!line.empty()) {
                lines.push_back(line);
                line.clear();
            }
            spaceBefore = false;
        } else {
            if (!unit.empty() && breakable(unit.back(), c)) {
                flush();
                spaceBefore = false;
            }
            unit += c;
        }
    }
    flush();
    if (!line.empty()) lines.push_back(line);
    if (most && lines.size() > most) {
        lines.resize(most);
        lines.back() += L"...";
    }
    if (mark)
        for (std::wstring &l : lines) l.insert(l.begin(), Mark);
    return lines;
}

}
}
