// SpokenTongue: speech in the player's language.
//
// The game holds what is spoken as pages of words, each with its colour (Dialog, Speech.h), and draws
// them word by word. A sentence cannot be translated word by word, so before a page is drawn it is
// handed whole to plasma::lang::sentence (plasma/Language.h): the words come back in the player's
// language, the coloured ones still coloured, and for languages written without spaces as pieces a
// line may be broken between (Phrase::glued: no space before this one).
//
// The page's plain colour is white when any of its words is white, else the colour most of its words
// have (a heading spoken all in one colour is a plain sentence of that colour).
#pragma once
#include "cube/Speech.h"
#include "plasma/Language.h"
#include <vector>

namespace cube {
namespace spoken_tongue {

// A mark that stands tight against the word before it (the widgets draw it 3 pixels on, never wrapped).
inline bool tight(const std::wstring &text)
{
    return text.size() == 1 && (text[0] == L'.' || text[0] == L'-' || text[0] == L',' || text[0] == L';' ||
                                text[0] == L'!' || text[0] == L'?' || text[0] == L':');
}

inline void inPlayersLanguage(Dialog &page)
{
    if (page.spoken) return;
    page.spoken = true;
    if (!plasma::lang::watching() || page.phrases.empty()) return;
    typedef plasma::Vector<4, float> Colour;
    auto same = [](const Colour &a, const Colour &b) {
        for (int i = 0; i < 4; ++i)
            if (a.m_elements[i] != b.m_elements[i]) return false;
        return true;
    };
    // The colours of the page, and how many words wear each.
    std::vector<Colour> colours;
    std::vector<int> worn;
    const Colour white(1.0f, 1.0f, 1.0f, 1.0f);
    bool anyWhite = false;
    std::vector<int> colourOf;
    for (const Dialog::Phrase &phrase : page.phrases) {
        int at = -1;
        for (size_t i = 0; i < colours.size(); ++i)
            if (same(colours[i], phrase.color)) at = int(i);
        if (at < 0) {
            at = int(colours.size());
            colours.push_back(phrase.color);
            worn.push_back(0);
        }
        colourOf.push_back(at);
        if (phrase.text.empty() || tight(phrase.text)) continue;
        ++worn[size_t(at)];
        if (same(phrase.color, white)) anyWhite = true;
    }
    int plain = 0;
    for (size_t i = 0; i < colours.size(); ++i) {
        if (anyWhite ? same(colours[i], white) : worn[i] > worn[size_t(plain)]) plain = int(i);
    }
    std::vector<plasma::lang::Word> words;
    size_t n = 0;
    for (const Dialog::Phrase &phrase : page.phrases) {
        const int colour = colourOf[n++];
        if (phrase.text.empty()) continue;
        plasma::lang::Word word;
        word.text = phrase.text;
        // A mark between plain words is plain whatever colour it was written in.
        word.style = colour == plain || tight(phrase.text) ? 0 : colour + 1;
        word.glued = phrase.glued;
        words.push_back(word);
    }
    // A mark inside a coloured run keeps the run whole: "[Lerin Forest]" has none, "[well - known]" does.
    for (size_t i = 1; i + 1 < words.size(); ++i)
        if (tight(words[i].text) && words[i - 1].style && words[i - 1].style == words[i + 1].style)
            words[i].style = words[i - 1].style;
    plasma::lang::sentence(words);
    page.phrases.clear();
    for (const plasma::lang::Word &word : words) {
        Dialog::Phrase phrase(word.text, word.style > 0 && size_t(word.style) <= colours.size()
                                             ? colours[size_t(word.style - 1)]
                                             : colours[size_t(plain)]);
        phrase.glued = word.glued;
        page.phrases.push_back(phrase);
    }
}

}
}
